#ifndef WORD_COUNT_H
#define WORD_COUNT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Count words separated by ASCII whitespace in a NUL-terminated string. */
size_t count_words(const char *text);

#ifdef __cplusplus
}
#endif

#endif
