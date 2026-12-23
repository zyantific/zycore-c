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
 * @brief   Tests the functions of the headers in `Zycore/API/`.
 */

#include <thread>

#include <gtest/gtest.h>
#include <Zycore/API/Memory.h>
#include <Zycore/API/Process.h>
#include <Zycore/API/Terminal.h>
#include <Zycore/API/Thread.h>

/* ============================================================================================== */
/* Tests                                                                                          */
/* ============================================================================================== */

/* ---------------------------------------------------------------------------------------------- */
/* Memory                                                                                         */
/* ---------------------------------------------------------------------------------------------- */

TEST(MemoryTest, AllocationGranularityIsMultipleOfPageSize)
{
    EXPECT_EQ(ZyanMemoryGetSystemAllocationGranularity() % ZyanMemoryGetSystemPageSize(), 0u);
}

/* ---------------------------------------------------------------------------------------------- */
/* Process                                                                                        */
/* ---------------------------------------------------------------------------------------------- */

TEST(ProcessTest, FlushAcceptsAddressInsidePage)
{
    // At most one of two neighboring bytes starts a page
    ZyanU8 buffer[2] = { 0, 0 };

    EXPECT_EQ(ZyanProcessFlushInstructionCache(&buffer[0], 1), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanProcessFlushInstructionCache(&buffer[1], 1), ZYAN_STATUS_SUCCESS);
}

/* ---------------------------------------------------------------------------------------------- */
/* Terminal                                                                                       */
/* ---------------------------------------------------------------------------------------------- */

TEST(TerminalTest, IsTTYRejectsUnknownStream)
{
    const auto stream = static_cast<ZyanStandardStream>(ZYAN_STDSTREAM_ERR + 1);

    EXPECT_EQ(ZyanTerminalIsTTY(stream), ZYAN_STATUS_INVALID_ARGUMENT);
}

/* ---------------------------------------------------------------------------------------------- */
/* Thread                                                                                         */
/* ---------------------------------------------------------------------------------------------- */

TEST(ThreadTest, LiveThreadsHaveDistinctIds)
{
    ZyanThreadId id_main = 0;
    ZyanThreadId id_a = 0;
    ZyanThreadId id_b = 0;

    ZyanThreadGetCurrentThreadId(&id_main);

    // The outer thread joins the inner one, so all three threads live at the same time
    std::thread a([&id_a, &id_b]
    {
        ZyanThreadGetCurrentThreadId(&id_a);
        std::thread b([&id_b] { ZyanThreadGetCurrentThreadId(&id_b); });
        b.join();
    });
    a.join();

    EXPECT_NE(id_main, id_a);
    EXPECT_NE(id_main, id_b);
    EXPECT_NE(id_a, id_b);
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
