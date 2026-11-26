#include "word_count.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char text[4096 + 1];
    const size_t length = fread(text, 1, sizeof text - 1, stdin);
    if (ferror(stdin)) {
        return EXIT_FAILURE;
    }
    text[length] = '\0';

    const size_t actual = count_words(text);
    const char *separators = " \t\n\v\f\r";
    size_t expected = 0;
    // Tokenize in place after testing the original NUL-terminated input.
    for (char *word = strtok(text, separators); word != NULL; word = strtok(NULL, separators)) {
        ++expected;
    }
    if (actual != expected) {
        abort();
    }
    return EXIT_SUCCESS;
}
