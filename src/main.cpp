#include "word_count.h"

#include <cstdio>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        std::fputs("Usage: word-count TEXT\n", stderr);
        return 2;
    }

    std::printf("%zu\n", count_words(argv[1]));
    return 0;
}
