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
 * @brief   Tests the fallback routines of `LibC.h`.
 */

#include <gtest/gtest.h>

// Selects the fallback routines for this source alone. The library keeps the mode of its build.
#define ZYAN_NO_LIBC
#include <Zycore/LibC.h>

/* ============================================================================================== */
/* Enums and types                                                                                */
/* ============================================================================================== */



/* ============================================================================================== */
/* Helper functions                                                                               */
/* ============================================================================================== */



/* ============================================================================================== */
/* Tests                                                                                          */
/* ============================================================================================== */

TEST(LibCTest, StrncmpStopsAtTerminator)
{
    const char s1[] = {'a', 'b', 0, 'X'};
    const char s2[] = {'a', 'b', 0, 'Y'};

    EXPECT_EQ(ZYAN_STRNCMP(s1, s2, 4), 0);
}

TEST(LibCTest, StrncmpComparesTerminator)
{
    EXPECT_LT(ZYAN_STRNCMP("ab", "abc", 3), 0);
}

TEST(LibCTest, StrncmpStopsAtCount)
{
    EXPECT_EQ(ZYAN_STRNCMP("abX", "abY", 2), 0);
    EXPECT_EQ(ZYAN_STRNCMP("abcX", "abcY", 2), 0);
}

TEST(LibCTest, StrstrFindsEmptyNeedleInEmptyHaystack)
{
    const char haystack[] = "";

    EXPECT_EQ(ZYAN_STRSTR(haystack, ""), haystack);
}

TEST(LibCTest, StrstrFindsNeedleBehindFirstPlace)
{
    const char haystack[] = "abc";

    EXPECT_EQ(ZYAN_STRSTR(haystack, "bc"), haystack + 1);
    EXPECT_EQ(ZYAN_STRSTR(haystack, "bd"), nullptr);
}

TEST(LibCTest, StrcollOrdersStrings)
{
    EXPECT_LT(ZYAN_STRCOLL("a", "b"), 0);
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
