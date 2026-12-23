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
#include <Zycore/Atomic.h>
#include <Zycore/Defines.h>
#include <Zycore/List.h>
#include <Zycore/String.h>
#include <Zycore/Types.h>
#include <Zycore/Vector.h>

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

TEST(MacrosTest, UnreachableIsOneStatement)
{
    bool flag = false;
    int value = 0;

    if (flag)
        ZYAN_UNREACHABLE;
    else
        value = 1;

    EXPECT_EQ(value, 1);
}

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

// No test reads these two objects. The compiler rejects an initializer that is no valid C++.
[[maybe_unused]] static ZyanList   g_list   = ZYAN_LIST_INITIALIZER;
[[maybe_unused]] static ZyanString g_string = ZYAN_STRING_INITIALIZER;

TEST(MacrosTest, StaticStringViewReadsBack)
{
    static const ZyanStringView view = ZYAN_DEFINE_STRING_VIEW("abc");

    ZyanUSize size;
    ASSERT_EQ(ZyanStringViewGetSize(&view, &size), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(size, 3u);

    const char* data;
    ASSERT_EQ(ZyanStringViewGetData(&view, &data), ZYAN_STATUS_SUCCESS);
    EXPECT_STREQ(data, "abc");
}

TEST(MacrosTest, MutableLoopChangesElements)
{
    ZyanVector vector = ZYAN_VECTOR_INITIALIZER;
    ASSERT_EQ(ZyanVectorInit(&vector, sizeof(ZyanU32), 3, nullptr), ZYAN_STATUS_SUCCESS);
    for (const ZyanU32 value : { 1u, 2u, 3u })
    {
        ASSERT_EQ(ZyanVectorPushBack(&vector, &value), ZYAN_STATUS_SUCCESS);
    }

    ZYAN_VECTOR_FOREACH_MUTABLE(ZyanU32, &vector, item,
    {
        *item += 10;
    })

    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU32, &vector, 0), 11u);
    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU32, &vector, 1), 12u);
    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU32, &vector, 2), 13u);

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

// GCC and Clang can call an atomic runtime for these operations on a 32-bit target, and neither
// build file links one
#if defined(ZYAN_MSVC) || ZYAN_ARCHITECTURE_WIDTH == 64

TEST(MacrosTest, AtomicCounter64CrossesHalves)
{
    ZyanU64 counter = 0xFFFFFFFF;

    EXPECT_EQ(ZYAN_ATOMIC_INCREMENT64(counter), 0x100000000u);
    EXPECT_EQ(counter, 0x100000000u);

    EXPECT_EQ(ZYAN_ATOMIC_DECREMENT64(counter), 0xFFFFFFFFu);
    EXPECT_EQ(counter, 0xFFFFFFFFu);
}

#endif

TEST(MacrosTest, AtomicCounter32ReachesZeroInCondition)
{
    ZyanU32 counter = 1;
    EXPECT_EQ(ZYAN_ATOMIC_INCREMENT32(counter), 2u);

    counter = 1;
    bool reached_zero = false;
    if (ZYAN_ATOMIC_DECREMENT32(counter) == 0)
    {
        reached_zero = true;
    }
    EXPECT_TRUE(reached_zero);
}

TEST(MacrosTest, AtomicCounterPointerSized)
{
    ZyanUPointer counter = 1;

    EXPECT_EQ(ZYAN_ATOMIC_INCREMENT(counter), 2u);
    EXPECT_EQ(ZYAN_ATOMIC_DECREMENT(counter), 1u);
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
