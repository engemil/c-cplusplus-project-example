.DEFAULT_GOAL := release

CC := gcc
CXX := g++
WARNINGS := -Wall -Wextra -Wpedantic
SANITIZERS := -fsanitize=address,undefined
GTEST_LIBS := -lgtest_main -lgtest -pthread
MEMCHECK := valgrind --quiet --leak-check=full --show-leak-kinds=definite,possible \
            --errors-for-leak-kinds=definite,possible --error-exitcode=99

BUILD := build
TOOLCHAIN := $(BUILD)/.toolchain
RELEASE := $(BUILD)/release
DEBUG := $(BUILD)/debug
SANITIZED := $(BUILD)/sanitize
COVERED := $(BUILD)/coverage
FUZZ := $(BUILD)/fuzz
APPS := $(addsuffix /word-count,$(RELEASE) $(DEBUG) $(SANITIZED) $(COVERED))
UNIT_TESTS := $(addsuffix /word_count_test,$(DEBUG) $(SANITIZED) $(COVERED))
CLI_TESTS := $(addsuffix /word_count_cli_test,$(DEBUG) $(SANITIZED) $(COVERED))

.PHONY: release debug run-release run-debug rebuild rebuild-release rebuild-debug build-tests test \
        analyze-sanitize analyze-valgrind analyze-static analyze-gcc analyze-cppcheck \
        analyze-clang-tidy coverage fuzz format format-check clean check-toolchain

release: $(RELEASE)/word-count

debug: $(DEBUG)/word-count

# Export the literal value so Make and the shell don't interpret the input as code.
TEXT ?= one two
unexport TEXT
run-release run-debug: private export WORD_COUNT_TEXT := $(value TEXT)

run-release: $(RELEASE)/word-count
	@./$< "$$WORD_COUNT_TEXT"

run-debug: $(DEBUG)/word-count
	@./$< "$$WORD_COUNT_TEXT"

rebuild: rebuild-release

rebuild-release:
	$(MAKE) -B release

rebuild-debug:
	$(MAKE) -B debug

build-tests: $(DEBUG)/word_count_test $(DEBUG)/word_count_cli_test

test: build-tests
	$(DEBUG)/word_count_test
	WORD_COUNT_BIN="$(DEBUG)/word-count" $(DEBUG)/word_count_cli_test

analyze-sanitize: $(SANITIZED)/word_count_test $(SANITIZED)/word_count_cli_test
	$(SANITIZED)/word_count_test
	WORD_COUNT_BIN="$(SANITIZED)/word-count" $(SANITIZED)/word_count_cli_test

analyze-valgrind: build-tests
	$(MEMCHECK) $(DEBUG)/word_count_test
	WORD_COUNT_BIN="$(DEBUG)/word-count" \
	    $(MEMCHECK) --trace-children=yes --log-fd=3 $(DEBUG)/word_count_cli_test 3>&2

analyze-static: analyze-gcc analyze-cppcheck analyze-clang-tidy

analyze-gcc:
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c17 $(WARNINGS) -Werror -fanalyzer -c word_count.c -o /dev/null

analyze-cppcheck:
	cppcheck --std=c17 --std=c++17 --enable=warning,performance,portability \
	    --error-exitcode=1 --template=gcc -I. word_count.c main.cpp

analyze-clang-tidy:
	clang-tidy-19 --config-file=../.clang-tidy word_count.c -- -std=c17 $(CPPFLAGS)
	clang-tidy-19 --config-file=../.clang-tidy main.cpp -- -std=c++17 $(CPPFLAGS)

coverage: $(COVERED)/word_count_test $(COVERED)/word_count_cli_test
	rm -f $(COVERED)/*.gcda
	$(COVERED)/word_count_test
	WORD_COUNT_BIN="$(COVERED)/word-count" $(COVERED)/word_count_cli_test
	lcov --capture --directory "$(COVERED)" --include "$(CURDIR)/*" \
	    --branch-coverage --output-file "$(COVERED)/lcov.info"
	genhtml --branch-coverage --output-directory "$(COVERED)/html" "$(COVERED)/lcov.info"

# Opt-in only: no default, test, or CI target depends on this build.
fuzz: $(FUZZ)/word_count_fuzz
	AFL_AUTORESUME=1 afl-fuzz -i ../tests/fuzz/corpus -o $(FUZZ)/findings -- $<

format format-check:
	sh ../scripts/format.sh $@

clean:
	rm -rf $(BUILD)

$(RELEASE)/%.o: MODE_FLAGS := -O2 -DNDEBUG
$(DEBUG)/%.o: MODE_FLAGS := -O0 -g -Werror
$(SANITIZED)/%.o: MODE_FLAGS := -O1 -g $(SANITIZERS) -fno-omit-frame-pointer -fno-sanitize-recover=all
$(SANITIZED)/word-count $(SANITIZED)/word_count_test $(SANITIZED)/word_count_cli_test: MODE_LDFLAGS := $(SANITIZERS)
$(COVERED)/main.o $(COVERED)/word_count.o: MODE_FLAGS := -O0 -g --coverage -fprofile-abs-path
$(COVERED)/word-count $(COVERED)/word_count_test: MODE_LDFLAGS := --coverage

$(APPS): $(BUILD)/%/word-count: $(BUILD)/%/main.o $(BUILD)/%/word_count.o
	$(CXX) $(LDFLAGS) $(MODE_LDFLAGS) $^ $(LDLIBS) -o $@

$(UNIT_TESTS): $(BUILD)/%/word_count_test: $(BUILD)/%/word_count_test.o $(BUILD)/%/word_count.o
	$(CXX) $(LDFLAGS) $(MODE_LDFLAGS) $^ $(GTEST_LIBS) $(LDLIBS) -o $@

$(CLI_TESTS): $(BUILD)/%/word_count_cli_test: $(BUILD)/%/word_count_cli_test.o | $(BUILD)/%/word-count
	$(CXX) $(LDFLAGS) $(MODE_LDFLAGS) $^ $(GTEST_LIBS) $(LDLIBS) -o $@

# The host and dev containers share build/, but their compilers and checkout paths can differ.
$(TOOLCHAIN): check-toolchain
	@mkdir -p $(@D)
	@set -e; stamp=$$(mktemp "$@.XXXXXX"); \
	    trap 'rm -f "$$stamp"' EXIT; \
	    { printf '%s\n' "$(CURDIR)" "$(CC)" "$(CXX)"; $(CC) --version; $(CXX) --version; } > "$$stamp"; \
	    if ! cmp -s "$$stamp" "$@"; then mv -f "$$stamp" "$@"; fi

$(BUILD)/%/main.o: main.cpp word_count.h Makefile $(TOOLCHAIN)
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $(WARNINGS) $(MODE_FLAGS) -c $< -o $@

$(BUILD)/%/word_count.o: word_count.c word_count.h Makefile $(TOOLCHAIN)
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c17 $(WARNINGS) $(MODE_FLAGS) -c $< -o $@

$(BUILD)/%/word_count_test.o: ../tests/unit/word_count_test.cpp word_count.h Makefile $(TOOLCHAIN)
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -I. -std=c++17 $(WARNINGS) $(MODE_FLAGS) -pthread -c $< -o $@

$(BUILD)/%/word_count_cli_test.o: ../tests/integration/word_count_cli_test.cpp Makefile $(TOOLCHAIN)
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $(WARNINGS) $(MODE_FLAGS) -pthread -c $< -o $@

$(FUZZ)/word_count_fuzz: ../tests/fuzz/word_count_fuzz.c word_count.c word_count.h Makefile $(TOOLCHAIN)
	@mkdir -p $(@D)
	afl-clang-fast $(CPPFLAGS) $(CFLAGS) -std=c17 $(WARNINGS) -O2 -g -I. \
	    $(LDFLAGS) $(filter %.c,$^) $(LDLIBS) -o $@
