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
 * @brief   Tests the macros of the public headers.
 */

#include <atomic>

#include <gtest/gtest.h>
#include <Zycore/Defines.h>
#include <Zycore/Types.h>

/* ============================================================================================== */
/* Enums and types                                                                                */
/* ============================================================================================== */



/* ============================================================================================== */
/* Helper functions                                                                               */
/* ============================================================================================== */

// Increments `calls` and returns 0x1234
static ZyanU32 CountEvaluation(int& calls)
{
    ++calls;
    return 0x1234;
}

/* ============================================================================================== */
/* Tests                                                                                          */
/* ============================================================================================== */

TEST(MacrosTest, AlignDownKeepsAlignedValue)
{
    EXPECT_EQ(ZYAN_ALIGN_DOWN(0x2000, 0x1000), 0x2000);
}

TEST(MacrosTest, AlignDownKeepsUpperHalf)
{
    const ZyanU64 value = 0x7fff12345678;
    const ZyanU32 alignment = 0x1000;

    EXPECT_EQ(ZYAN_ALIGN_DOWN(value, alignment), 0x7fff12345000u);
}

TEST(MacrosTest, AlignUpKeepsUpperHalf)
{
    const ZyanU64 value = 0x7fff12345678;
    const ZyanU32 alignment = 0x1000;

    EXPECT_EQ(ZYAN_ALIGN_UP(value, alignment), 0x7fff12346000u);
}

TEST(MacrosTest, AlignEvaluatesValueOnce)
{
    int calls = 0;
    EXPECT_EQ(ZYAN_ALIGN_DOWN(CountEvaluation(calls), 0x1000u), 0x1000u);
    EXPECT_EQ(calls, 1);

    calls = 0;
    EXPECT_EQ(ZYAN_ALIGN_UP(CountEvaluation(calls), 0x1000u), 0x2000u);
    EXPECT_EQ(calls, 1);
}

TEST(MacrosTest, AlignAcceptsAtomicOperand)
{
    const std::atomic<ZyanU32> value{0x1234};

    EXPECT_EQ(ZYAN_ALIGN_DOWN(value, 0x1000u), 0x1000u);
    EXPECT_EQ(ZYAN_ALIGN_UP(value, 0x1000u), 0x2000u);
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
