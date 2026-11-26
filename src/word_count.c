#include "word_count.h"

#include <stdbool.h>

size_t count_words(const char *text) {
    size_t count = 0;
    bool in_word = false;
    for (; *text != '\0'; ++text) {
        const char byte = *text;
        const bool is_word_byte = byte != ' ' && (byte < '\t' || byte > '\r');
        if (is_word_byte && !in_word) {
            ++count;
        }
        in_word = is_word_byte;
    }
    return count;
}
