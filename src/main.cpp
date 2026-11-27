#include "word_count.h"

#include <cstdio>
#include <cstring>

int main(int argc, char *argv[]) {
    const int text_index = argc > 1 && std::strcmp(argv[1], "--") == 0 ? 2 : 1;
    if (argc != text_index + 1) {
        std::fputs("Usage: word-count [--] TEXT\n"
                   "       word-count --version\n",
                   stderr);
        return 2;
    }

    if (text_index == 1 && std::strcmp(argv[1], "--version") == 0) {
        std::puts("word-count " WORD_COUNT_VERSION);
        return 0;
    }

    std::printf("%zu\n", count_words(argv[text_index]));
    return 0;
}
