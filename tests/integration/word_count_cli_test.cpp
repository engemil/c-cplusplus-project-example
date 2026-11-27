#include <gtest/gtest.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>

#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {

struct CliResult {
    int exit_code;
    std::string out;
    std::string err;
};

struct CloseFile {
    void operator()(std::FILE *file) const { std::fclose(file); }
};

using TempFile = std::unique_ptr<std::FILE, CloseFile>;

void CheckError(int error, const char *operation) {
    if (error != 0) {
        throw std::system_error(error, std::generic_category(), operation);
    }
}

TempFile OpenCapture() {
    TempFile file(std::tmpfile());
    if (!file) {
        CheckError(errno, "tmpfile");
    }
    return file;
}

std::string ReadCapture(std::FILE *file) {
    if (std::fseek(file, 0, SEEK_SET) != 0) {
        CheckError(errno, "fseek");
    }
    std::string output;
    char buffer[256];
    while (const auto n = std::fread(buffer, 1, sizeof buffer, file)) {
        output.append(buffer, n);
    }
    if (std::ferror(file)) {
        CheckError(errno, "fread");
    }
    return output;
}

template <typename... Args> CliResult RunWordCount(Args... args) {
    const char *program = std::getenv("WORD_COUNT_BIN");
    if (!program || *program == '\0') {
        throw std::runtime_error("Set WORD_COUNT_BIN to the word-count executable");
    }
    char *argv[] = {const_cast<char *>(program), const_cast<char *>(args)..., nullptr};
    auto out = OpenCapture();
    auto err = OpenCapture();

    const int out_fd = fileno(out.get());
    const int err_fd = fileno(err.get());
    posix_spawn_file_actions_t actions;
    CheckError(posix_spawn_file_actions_init(&actions), "posix_spawn_file_actions_init");
    // POSIX spawn returns an error number directly, not through errno.
    int error = posix_spawn_file_actions_adddup2(&actions, out_fd, STDOUT_FILENO);
    if (error == 0) {
        error = posix_spawn_file_actions_adddup2(&actions, err_fd, STDERR_FILENO);
    }
    if (error == 0) {
        error = posix_spawn_file_actions_addclose(&actions, out_fd);
    }
    if (error == 0) {
        error = posix_spawn_file_actions_addclose(&actions, err_fd);
    }
    if (error != 0) {
        posix_spawn_file_actions_destroy(&actions);
        CheckError(error, "redirect child stdout/stderr");
    }

    pid_t child;
    error = posix_spawn(&child, program, &actions, nullptr, argv, environ);
    posix_spawn_file_actions_destroy(&actions);
    CheckError(error, "launch word-count");

    int status;
    pid_t waited;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited == -1 && errno == EINTR);
    if (waited == -1) {
        CheckError(errno, "waitpid");
    }
    if (!WIFEXITED(status)) {
        throw std::runtime_error("word-count terminated by signal " +
                                 std::to_string(WTERMSIG(status)) + "\n" + ReadCapture(err.get()));
    }
    return {WEXITSTATUS(status), ReadCapture(out.get()), ReadCapture(err.get())};
}

TEST(WordCountCli, PrintsTheCount) {
    const auto result = RunWordCount("one two");
    EXPECT_EQ(result.exit_code, 0);
    EXPECT_EQ(result.out, "2\n");
    EXPECT_EQ(result.err, "");
}

TEST(WordCountCli, PrintsVersion) {
    const auto result = RunWordCount("--version");
    EXPECT_EQ(result.exit_code, 0);
    EXPECT_EQ(result.out, "word-count " WORD_COUNT_VERSION "\n");
    EXPECT_EQ(result.err, "");
}

TEST(WordCountCli, CountsVersionOptionAsLiteralText) {
    const auto result = RunWordCount("--", "--version");
    EXPECT_EQ(result.exit_code, 0);
    EXPECT_EQ(result.out, "1\n");
    EXPECT_EQ(result.err, "");
}

TEST(WordCountCli, RejectsMissingText) {
    const auto result = RunWordCount();
    EXPECT_EQ(result.exit_code, 2);
    EXPECT_EQ(result.out, "");
    EXPECT_FALSE(result.err.empty());
}

TEST(WordCountCli, RejectsMissingTextAfterEndOfOptions) {
    const auto result = RunWordCount("--");
    EXPECT_EQ(result.exit_code, 2);
    EXPECT_EQ(result.out, "");
    EXPECT_FALSE(result.err.empty());
}

TEST(WordCountCli, RejectsExtraArguments) {
    const auto result = RunWordCount("one", "two");
    EXPECT_EQ(result.exit_code, 2);
    EXPECT_EQ(result.out, "");
    EXPECT_FALSE(result.err.empty());
}

} // namespace
