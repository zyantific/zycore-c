/***************************************************************************************************

  Zyan Core Library (Zycore-C)

  Original Author : Florian Bernd

 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.

***************************************************************************************************/

/**
 * @file
 * @brief   Tests the `ZyanString` implementation.
 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <Zycore/Allocator.h>
#include <Zycore/Defines.h>
#include <Zycore/Format.h>
#include <Zycore/LibC.h>
#include <Zycore/String.h>
#include <Zycore/Types.h>

/* ============================================================================================== */
/* Enums and types                                                                                */
/* ============================================================================================== */



/* ============================================================================================== */
/* Helper functions                                                                               */
/* ============================================================================================== */

/* ---------------------------------------------------------------------------------------------- */
/* Custom allocator                                                                               */
/* ---------------------------------------------------------------------------------------------- */

static ZyanStatus AllocatorAllocate(
    ZyanAllocator* allocator, void** p, ZyanUSize element_size, ZyanUSize n) {
    ZYAN_ASSERT(allocator);
    ZYAN_ASSERT(p);
    ZYAN_ASSERT(element_size);
    ZYAN_ASSERT(n);

    ZYAN_UNUSED(allocator);

    *p = ZYAN_MALLOC(element_size * n);
    if (!*p) {
        return ZYAN_STATUS_NOT_ENOUGH_MEMORY;
    }

    return ZYAN_STATUS_SUCCESS;
}

static ZyanStatus AllocatorReallocate(
    ZyanAllocator* allocator, void** p, ZyanUSize element_size, ZyanUSize n) {
    ZYAN_ASSERT(allocator);
    ZYAN_ASSERT(p);
    ZYAN_ASSERT(element_size);
    ZYAN_ASSERT(n);

    ZYAN_UNUSED(allocator);

    void* const x = ZYAN_REALLOC(*p, element_size * n);
    if (!x) {
        return ZYAN_STATUS_NOT_ENOUGH_MEMORY;
    }
    *p = x;

    return ZYAN_STATUS_SUCCESS;
}

static ZyanStatus AllocatorDeallocate(
    ZyanAllocator* allocator, void* p, ZyanUSize element_size, ZyanUSize n) {
    ZYAN_ASSERT(allocator);
    ZYAN_ASSERT(p);
    ZYAN_ASSERT(element_size);
    ZYAN_ASSERT(n);

    ZYAN_UNUSED(allocator);
    ZYAN_UNUSED(element_size);
    ZYAN_UNUSED(n);

    ZYAN_FREE(p);

    return ZYAN_STATUS_SUCCESS;
}

/* ---------------------------------------------------------------------------------------------- */
/* Strings and views                                                                              */
/* ---------------------------------------------------------------------------------------------- */

// A zeroed view that `ZyanStringViewInsideBuffer` fills
static ZyanStringView ViewOf(const char* text)
{
    ZyanStringView view = {};
    EXPECT_EQ(ZyanStringViewInsideBuffer(&view, text), ZYAN_STATUS_SUCCESS);

    return view;
}

// A zeroed view that `ZyanStringViewInsideBufferEx` fills
static ZyanStringView ViewOf(const char* buffer, ZyanUSize length)
{
    ZyanStringView view = {};
    EXPECT_EQ(ZyanStringViewInsideBufferEx(&view, buffer, length), ZYAN_STATUS_SUCCESS);

    return view;
}

// A string with the content `text` that `ZyanStringDuplicateCustomBuffer` creates in the `buffer`
// of the caller
template <std::size_t N>
static ZyanString FixedString(char (&buffer)[N], const char* text)
{
    ZyanString string = {};
    const ZyanStringView view = ViewOf(text);
    EXPECT_EQ(ZyanStringDuplicateCustomBuffer(&string, &view, buffer, N), ZYAN_STATUS_SUCCESS);

    return string;
}

// The characters up to the size of the string. Expects the character at the size to be the
// terminator, so a text that goes on behind the size fails the test
static std::string TextOf(const ZyanString& string)
{
    const char* data = nullptr;
    EXPECT_EQ(ZyanStringGetData(&string, &data), ZYAN_STATUS_SUCCESS);
    ZyanUSize size = 0;
    EXPECT_EQ(ZyanStringGetSize(&string, &size), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(data[size], '\0');

    return std::string(data, size);
}

/* ---------------------------------------------------------------------------------------------- */
/* Searching                                                                                      */
/* ---------------------------------------------------------------------------------------------- */

using SearchResult = std::pair<ZyanStatus, ZyanISize>;

static const SearchResult NOT_FOUND(ZYAN_STATUS_FALSE, -1);

// ZYAN_STATUS_TRUE with `index`
static SearchResult FoundAt(ZyanISize index)
{
    return SearchResult(ZYAN_STATUS_TRUE, index);
}

// The status and the found index of a call of `search`
static SearchResult Search(decltype(&ZyanStringLPos) search, const ZyanStringView& haystack,
    const ZyanStringView& needle)
{
    // No search gives -2, so a call that leaves the index unwritten fails the test
    ZyanISize found_index = -2;
    const ZyanStatus status = search(&haystack, &needle, &found_index);

    return SearchResult(status, found_index);
}

static SearchResult SearchRange(decltype(&ZyanStringLPosEx) search, const ZyanStringView& haystack,
    const ZyanStringView& needle, ZyanUSize index, ZyanUSize count)
{
    ZyanISize found_index = -2;
    const ZyanStatus status = search(&haystack, &needle, &found_index, index, count);

    return SearchResult(status, found_index);
}

/* ---------------------------------------------------------------------------------------------- */
/* Comparing                                                                                      */
/* ---------------------------------------------------------------------------------------------- */

using Comparison = std::pair<ZyanStatus, ZyanI32>;

static const Comparison EQUAL(ZYAN_STATUS_TRUE, 0);
static const Comparison GREATER(ZYAN_STATUS_FALSE, 1);
static const Comparison LOWER(ZYAN_STATUS_FALSE, -1);

// The status and the result of a call of `compare`
static Comparison Compare(decltype(&ZyanStringCompare) compare, const ZyanStringView& s1,
    const ZyanStringView& s2)
{
    // No comparison gives 2, so a call that leaves the result unwritten fails the test
    ZyanI32 result = 2;
    const ZyanStatus status = compare(&s1, &s2, &result);

    return Comparison(status, result);
}

/* ============================================================================================== */
/* Tests                                                                                          */
/* ============================================================================================== */

TEST(StringTest, InitDynamic)
{
    ZyanString string;

    ASSERT_EQ(ZyanStringInit(&string, 0), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(string.vector.allocator, ZyanAllocatorDefault());
    EXPECT_EQ(string.vector.growth_factor, ZYAN_STRING_DEFAULT_GROWTH_FACTOR);
    EXPECT_EQ(string.vector.shrink_threshold, ZYAN_STRING_DEFAULT_SHRINK_THRESHOLD);
    EXPECT_EQ(string.vector.size, static_cast<ZyanUSize>(1));
    EXPECT_EQ(string.vector.capacity, static_cast<ZyanUSize>(ZYAN_STRING_MIN_CAPACITY + 1));
    EXPECT_EQ(string.vector.element_size, sizeof(char));
    EXPECT_NE(string.vector.data, ZYAN_NULL);
    EXPECT_EQ(ZyanStringDestroy(&string), ZYAN_STATUS_SUCCESS);
}

TEST(StringTest, InitStatic)
{
    ZyanString string;

    static char buffer[32];
    EXPECT_EQ(ZyanStringInitCustomBuffer(&string, buffer, 0), ZYAN_STATUS_INVALID_ARGUMENT);
    ASSERT_EQ(ZyanStringInitCustomBuffer(&string, buffer, ZYAN_ARRAY_LENGTH(buffer)),
        ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(string.vector.allocator, ZYAN_NULL);
    EXPECT_EQ(string.vector.growth_factor, 1);
    EXPECT_EQ(string.vector.shrink_threshold, 0);
    EXPECT_EQ(string.vector.size, static_cast<ZyanUSize>(1));
    EXPECT_EQ(string.vector.capacity, ZYAN_ARRAY_LENGTH(buffer));
    EXPECT_EQ(string.vector.element_size, sizeof(char));
    EXPECT_EQ(string.vector.data, &buffer);
    EXPECT_EQ(ZyanStringDestroy(&string), ZYAN_STATUS_SUCCESS);
}

TEST(StringTest, InitAdvanced)
{
    ZyanString string;
    ZyanAllocator allocator;

    ASSERT_EQ(
        ZyanAllocatorInit(&allocator, AllocatorAllocate, AllocatorReallocate, AllocatorDeallocate),
        ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanStringInitEx(&string, 0, &allocator, 1, 0), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(string.vector.allocator, &allocator);
    EXPECT_EQ(string.vector.growth_factor, 1);
    EXPECT_EQ(string.vector.shrink_threshold, 0);
    EXPECT_EQ(string.vector.size, static_cast<ZyanUSize>(1));
    EXPECT_EQ(string.vector.capacity, static_cast<ZyanUSize>(ZYAN_STRING_MIN_CAPACITY + 1));
    EXPECT_EQ(string.vector.element_size, sizeof(char));
    EXPECT_NE(string.vector.data, ZYAN_NULL);
    EXPECT_EQ(ZyanStringDestroy(&string), ZYAN_STATUS_SUCCESS);
}

/* ---------------------------------------------------------------------------------------------- */
/* Formatting                                                                                     */
/* ---------------------------------------------------------------------------------------------- */

TEST(StringTest, AppendFormatGrows)
{
    ZyanString string;

    ASSERT_EQ(ZyanStringInit(&string, 0), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanStringAppendFormat(&string, "%s-%d-%s", "first-argument-is-long-enough", 42,
        "third"), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(TextOf(string), "first-argument-is-long-enough-42-third");
    EXPECT_EQ(ZyanStringDestroy(&string), ZYAN_STATUS_SUCCESS);
}

TEST(StringTest, AppendFormatGrowsWithoutSpareCapacity)
{
    ZyanString string;

    ASSERT_EQ(ZyanStringInitEx(&string, 0, ZyanAllocatorDefault(), 1, 0), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanStringAppendFormat(&string, "0123456789012345678901234567890123456789"),
        ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(TextOf(string), "0123456789012345678901234567890123456789");
    EXPECT_EQ(ZyanStringDestroy(&string), ZYAN_STATUS_SUCCESS);
}

TEST(StringTest, AppendFormatKeepsTheTextOfAFullBuffer)
{
    char buffer_fits[8];
    ZyanString fits = FixedString(buffer_fits, "ab");
    EXPECT_EQ(ZyanStringAppendFormat(&fits, "%s", "cdefg"), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(TextOf(fits), "abcdefg");

    char buffer_full[8];
    ZyanString full = FixedString(buffer_full, "ab");
    EXPECT_EQ(ZyanStringAppendFormat(&full, "%s", "cdefgh"),
        ZYAN_STATUS_INSUFFICIENT_BUFFER_SIZE);
    EXPECT_EQ(TextOf(full), "ab");
}

/* ---------------------------------------------------------------------------------------------- */
/* Views and character access                                                                     */
/* ---------------------------------------------------------------------------------------------- */

TEST(StringTest, ViewInsideViewExHoldsCountCharacters)
{
    const ZyanStringView source = ViewOf("hello world");

    ZyanStringView view = {};
    ASSERT_EQ(ZyanStringViewInsideViewEx(&view, &source, 6, 5), ZYAN_STATUS_SUCCESS);
    const char* data = nullptr;
    EXPECT_EQ(ZyanStringViewGetData(&view, &data), ZYAN_STATUS_SUCCESS);
    ZyanUSize size = 0;
    EXPECT_EQ(ZyanStringViewGetSize(&view, &size), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(std::string(data, size), "world");
}

TEST(StringTest, ViewInsideBufferExTakesLengthZero)
{
    ZyanStringView view = {};
    ASSERT_EQ(ZyanStringViewInsideBufferEx(&view, "abc", 0), ZYAN_STATUS_SUCCESS);
    ZyanUSize size = 1;
    EXPECT_EQ(ZyanStringViewGetSize(&view, &size), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(size, static_cast<ZyanUSize>(0));
}

TEST(StringTest, GetCharOfAView)
{
    const ZyanStringView view = ViewOf("hello");

    char value = '\0';
    EXPECT_EQ(ZyanStringGetChar(&view, 1, &value), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(value, 'e');
    EXPECT_EQ(ZyanStringGetChar(&view, 4, &value), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(value, 'o');
    EXPECT_EQ(ZyanStringGetChar(&view, 5, &value), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanStringGetChar(&view, SIZE_MAX, &value), ZYAN_STATUS_OUT_OF_RANGE);
}

/* ---------------------------------------------------------------------------------------------- */
/* Searching                                                                                      */
/* ---------------------------------------------------------------------------------------------- */

TEST(StringTest, LPosTakesTheLengthOfTheNeedle)
{
    const ZyanStringView haystack = ViewOf("zab");

    EXPECT_EQ(Search(ZyanStringLPos, haystack, ViewOf("abX", 2)), FoundAt(1));
    EXPECT_EQ(Search(ZyanStringLPosI, haystack, ViewOf("ABX", 2)), FoundAt(1));
    EXPECT_EQ(Search(ZyanStringLPos, haystack, ViewOf("")), NOT_FOUND);
}

TEST(StringTest, LPosFindsAWholeMatchInsideTheRange)
{
    // No byte follows the characters, so the address sanitizer reports a read behind them
    const std::vector<char> buffer = { 'a', 'b', 'c', 'a', 'b', 'c' };
    const ZyanStringView haystack = ViewOf(buffer.data(), buffer.size());

    EXPECT_EQ(Search(ZyanStringLPos, haystack, ViewOf("bcd")), NOT_FOUND);
    EXPECT_EQ(SearchRange(ZyanStringLPosEx, haystack, ViewOf("bc"), 0, 3), FoundAt(1));
    EXPECT_EQ(SearchRange(ZyanStringLPosEx, haystack, ViewOf("bc"), 0, 2), NOT_FOUND);
    EXPECT_EQ(SearchRange(ZyanStringLPosEx, haystack, ViewOf("bc"), 0, 1), NOT_FOUND);
    EXPECT_EQ(SearchRange(ZyanStringLPosEx, haystack, ViewOf("bc"), 4, 2), FoundAt(4));

    EXPECT_EQ(Search(ZyanStringLPosI, haystack, ViewOf("BCD")), NOT_FOUND);
    EXPECT_EQ(SearchRange(ZyanStringLPosIEx, haystack, ViewOf("BC"), 0, 3), FoundAt(1));
    EXPECT_EQ(SearchRange(ZyanStringLPosIEx, haystack, ViewOf("BC"), 0, 2), NOT_FOUND);
    EXPECT_EQ(SearchRange(ZyanStringLPosIEx, haystack, ViewOf("BC"), 0, 1), NOT_FOUND);
    EXPECT_EQ(SearchRange(ZyanStringLPosIEx, haystack, ViewOf("BC"), 4, 2), FoundAt(4));
}

TEST(StringTest, PosIIgnoresTheCaseOfLettersAlone)
{
    const ZyanStringView brackets = ViewOf("a[0]");
    EXPECT_EQ(Search(ZyanStringLPosI, brackets, ViewOf("{")), NOT_FOUND);
    EXPECT_EQ(Search(ZyanStringRPosI, brackets, ViewOf("{")), NOT_FOUND);
    EXPECT_EQ(Search(ZyanStringRPosI, brackets, ViewOf("{0")), NOT_FOUND);

    const ZyanStringView letters = ViewOf("aXb");
    EXPECT_EQ(Search(ZyanStringLPos, letters, ViewOf("x")), NOT_FOUND);
    EXPECT_EQ(Search(ZyanStringLPosI, letters, ViewOf("x")), FoundAt(1));
    EXPECT_EQ(Search(ZyanStringRPosI, letters, ViewOf("x")), FoundAt(1));
}

/* ---------------------------------------------------------------------------------------------- */
/* Comparing                                                                                      */
/* ---------------------------------------------------------------------------------------------- */

TEST(StringTest, CompareStopsAtTheEndOfAView)
{
    EXPECT_EQ(Compare(ZyanStringCompare, ViewOf("abcX", 3), ViewOf("abcY", 3)), EQUAL);
    EXPECT_EQ(Compare(ZyanStringCompareI, ViewOf("abcX", 3), ViewOf("ABCY", 3)), EQUAL);
}

TEST(StringTest, CompareOrdersByTheFirstDifference)
{
    EXPECT_EQ(Compare(ZyanStringCompare, ViewOf("b"), ViewOf("aa")), GREATER);
    EXPECT_EQ(Compare(ZyanStringCompare, ViewOf("aa"), ViewOf("b")), LOWER);
    EXPECT_EQ(Compare(ZyanStringCompare, ViewOf("ab"), ViewOf("abc")), LOWER);

    EXPECT_EQ(Compare(ZyanStringCompareI, ViewOf("B"), ViewOf("aa")), GREATER);
    EXPECT_EQ(Compare(ZyanStringCompareI, ViewOf("AB"), ViewOf("abc")), LOWER);
}

TEST(StringTest, CompareOrdersByUnsignedCharacters)
{
    EXPECT_EQ(Compare(ZyanStringCompare, ViewOf("a"), ViewOf("B")), GREATER);
    EXPECT_EQ(Compare(ZyanStringCompare, ViewOf("A"), ViewOf("a")), LOWER);
    EXPECT_EQ(Compare(ZyanStringCompare, ViewOf("a"), ViewOf("A")), GREATER);
    EXPECT_EQ(Compare(ZyanStringCompare, ViewOf("\x80"), ViewOf("a")), GREATER);
}

TEST(StringTest, CompareIIgnoresTheCaseOfLettersAlone)
{
    EXPECT_EQ(Compare(ZyanStringCompareI, ViewOf("["), ViewOf("{")), LOWER);
    EXPECT_EQ(Compare(ZyanStringCompareI, ViewOf("aBz"), ViewOf("AbZ")), EQUAL);
}

/* ---------------------------------------------------------------------------------------------- */
/* Memory management                                                                              */
/* ---------------------------------------------------------------------------------------------- */

TEST(StringTest, ReserveCountsTheTerminator)
{
    char buffer[101];
    ZyanString string = FixedString(buffer, "");

    EXPECT_EQ(ZyanStringReserve(&string, 100), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanStringReserve(&string, 101), ZYAN_STATUS_INSUFFICIENT_BUFFER_SIZE);
    EXPECT_EQ(ZyanStringReserve(&string, SIZE_MAX), ZYAN_STATUS_INSUFFICIENT_BUFFER_SIZE);
}

/* ---------------------------------------------------------------------------------------------- */
/* Ranges and sizes                                                                               */
/* ---------------------------------------------------------------------------------------------- */

TEST(StringTest, ViewInsideViewExRejectsARangeBehindTheEnd)
{
    const ZyanStringView source = ViewOf("hello world");

    ZyanStringView view = {};
    EXPECT_EQ(ZyanStringViewInsideViewEx(&view, &source, 6, 6), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanStringViewInsideViewEx(&view, &source, 1, SIZE_MAX), ZYAN_STATUS_OUT_OF_RANGE);
}

TEST(StringTest, InsertExRejectsARangeBehindTheEnd)
{
    char buffer[16];
    ZyanString string = FixedString(buffer, "hello");
    const ZyanStringView source = ViewOf("world");

    EXPECT_EQ(ZyanStringInsertEx(&string, 1, &source, 1, 5), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanStringInsertEx(&string, 1, &source, 1, SIZE_MAX), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(TextOf(string), "hello");

    EXPECT_EQ(ZyanStringInsertEx(&string, 1, &source, 1, 4), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(TextOf(string), "horldello");
}

TEST(StringTest, AppendExRejectsARangeBehindTheEnd)
{
    char buffer[16];
    ZyanString string = FixedString(buffer, "hello");
    const ZyanStringView source = ViewOf("world");

    EXPECT_EQ(ZyanStringAppendEx(&string, &source, 1, 5), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanStringAppendEx(&string, &source, 1, SIZE_MAX), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(TextOf(string), "hello");

    EXPECT_EQ(ZyanStringAppendEx(&string, &source, 1, 4), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(TextOf(string), "helloorld");
}

TEST(StringTest, DeleteRejectsARangeBehindTheEnd)
{
    char buffer[16];
    ZyanString string = FixedString(buffer, "hello");

    EXPECT_EQ(ZyanStringDelete(&string, 2, 4), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanStringDelete(&string, 2, SIZE_MAX), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(TextOf(string), "hello");

    EXPECT_EQ(ZyanStringDelete(&string, 2, 3), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(TextOf(string), "he");
}

TEST(StringTest, LPosExRejectsARangeBehindTheEnd)
{
    const ZyanStringView haystack = ViewOf("hello");
    const ZyanStringView needle = ViewOf("l");

    EXPECT_EQ(SearchRange(ZyanStringLPosEx, haystack, needle, 1, 5).first,
        ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(SearchRange(ZyanStringLPosEx, haystack, needle, 1, SIZE_MAX).first,
        ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(SearchRange(ZyanStringLPosEx, haystack, needle, SIZE_MAX - 1, 3).first,
        ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(SearchRange(ZyanStringLPosEx, haystack, needle, 0, 5), FoundAt(2));

    EXPECT_EQ(SearchRange(ZyanStringLPosIEx, haystack, needle, 1, 5).first,
        ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(SearchRange(ZyanStringLPosIEx, haystack, needle, 1, SIZE_MAX).first,
        ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(SearchRange(ZyanStringLPosIEx, haystack, needle, SIZE_MAX - 1, 3).first,
        ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(SearchRange(ZyanStringLPosIEx, haystack, needle, 0, 5), FoundAt(2));
}

TEST(StringTest, ResizeRejectsTheLargestSize)
{
    char buffer[16];
    ZyanString string = FixedString(buffer, "hello");

    EXPECT_EQ(ZyanStringResize(&string, SIZE_MAX), ZYAN_STATUS_NOT_ENOUGH_MEMORY);
    EXPECT_EQ(TextOf(string), "hello");
}

/* ---------------------------------------------------------------------------------------------- */

/* ============================================================================================== */
/* Entry point                                                                                    */
/* ============================================================================================== */

int main(int argc, char **argv)
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

/* ============================================================================================== */
