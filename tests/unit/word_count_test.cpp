#include "word_count.h"

#include <gtest/gtest.h>

TEST(WordCount, EmptyInputHasNoWords) { EXPECT_EQ(0u, count_words("")); }

TEST(WordCount, AsciiWhitespaceOnlyHasNoWords) { EXPECT_EQ(0u, count_words(" \t\n\v\f\r")); }

TEST(WordCount, SingleWordNeedsNoSeparator) { EXPECT_EQ(1u, count_words("one")); }

TEST(WordCount, MixedAsciiWhitespaceSeparatesWords) {
    EXPECT_EQ(3u, count_words("  one\t\n two\rthree  "));
}

TEST(WordCount, Utf8NonBreakingSpaceDoesNotSeparateWords) {
    EXPECT_EQ(1u, count_words("one\xC2\xA0two"));
}
