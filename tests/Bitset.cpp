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
 * @brief   Tests the `ZyanBitset` implementation.
 */

#include <gtest/gtest.h>
#include <Zycore/Bitset.h>
#include <Zycore/Types.h>

/* ============================================================================================== */
/* Tests                                                                                          */
/* ============================================================================================== */

/* ---------------------------------------------------------------------------------------------- */
/* Last byte                                                                                      */
/* ---------------------------------------------------------------------------------------------- */

TEST(BitsetTest, PartialLastByteHasStorage)
{
    ZyanBitset bitset;

    ASSERT_EQ(ZyanBitsetInit(&bitset, 10), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanBitsetSet(&bitset, 9), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanBitsetTest(&bitset, 9), ZYAN_STATUS_TRUE);
    EXPECT_EQ(ZyanBitsetDestroy(&bitset), ZYAN_STATUS_SUCCESS);
}

TEST(BitsetTest, FullLastByteCountsEachBit)
{
    ZyanBitset bitset;

    ASSERT_EQ(ZyanBitsetInit(&bitset, 8), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanBitsetSet(&bitset, 4), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanBitsetAny(&bitset), ZYAN_STATUS_TRUE);
    EXPECT_EQ(ZyanBitsetNone(&bitset), ZYAN_STATUS_FALSE);

    ASSERT_EQ(ZyanBitsetSetAll(&bitset), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanBitsetReset(&bitset, 4), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanBitsetAll(&bitset), ZYAN_STATUS_FALSE);

    EXPECT_EQ(ZyanBitsetDestroy(&bitset), ZYAN_STATUS_SUCCESS);
}

TEST(BitsetTest, PaddingBitsAreNoMembers)
{
    ZyanBitset bitset;

    ASSERT_EQ(ZyanBitsetInit(&bitset, 12), ZYAN_STATUS_SUCCESS);
    // Sets the four padding bits as well
    ASSERT_EQ(ZyanBitsetSetAll(&bitset), ZYAN_STATUS_SUCCESS);

    for (ZyanUSize i = 0; i < 4; ++i)
    {
        ASSERT_EQ(ZyanBitsetReset(&bitset, i), ZYAN_STATUS_SUCCESS);
    }
    ZyanUSize count;
    ASSERT_EQ(ZyanBitsetCount(&bitset, &count), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(count, static_cast<ZyanUSize>(8));

    for (ZyanUSize i = 4; i < 12; ++i)
    {
        ASSERT_EQ(ZyanBitsetReset(&bitset, i), ZYAN_STATUS_SUCCESS);
    }
    EXPECT_EQ(ZyanBitsetAny(&bitset), ZYAN_STATUS_FALSE);
    EXPECT_EQ(ZyanBitsetNone(&bitset), ZYAN_STATUS_TRUE);

    EXPECT_EQ(ZyanBitsetDestroy(&bitset), ZYAN_STATUS_SUCCESS);
}

TEST(BitsetTest, AllIgnoresPaddingBits)
{
    ZyanBitset bitset;

    ASSERT_EQ(ZyanBitsetInit(&bitset, 12), ZYAN_STATUS_SUCCESS);
    for (ZyanUSize i = 0; i < 12; ++i)
    {
        ASSERT_EQ(ZyanBitsetSet(&bitset, i), ZYAN_STATUS_SUCCESS);
    }
    EXPECT_EQ(ZyanBitsetAll(&bitset), ZYAN_STATUS_TRUE);
    EXPECT_EQ(ZyanBitsetDestroy(&bitset), ZYAN_STATUS_SUCCESS);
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
