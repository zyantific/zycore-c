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
 * @brief   Tests the `ZyanList` implementation.
 */

#include <gtest/gtest.h>
#include <Zycore/List.h>
#include <Zycore/Types.h>

/* ============================================================================================== */
/* Tests                                                                                          */
/* ============================================================================================== */

/* ---------------------------------------------------------------------------------------------- */
/* Custom buffer                                                                                  */
/* ---------------------------------------------------------------------------------------------- */

TEST(ListTest, CustomBufferCapacity)
{
    ZyanList list;
    void* buffer[12];
    const ZyanU8 element = 0xAB;

    // The stride of a node is three pointers, and the fourth node ends one byte behind the 11th
    // pointer
    ASSERT_EQ(ZyanListInitCustomBuffer(&list, sizeof(ZyanU8),
        reinterpret_cast<ZyanMemberProcedure>(ZYAN_NULL), buffer, 11 * sizeof(void*) + 1),
        ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanListPushBack(&list, &element), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanListPushBack(&list, &element), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanListPushBack(&list, &element), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanListPushBack(&list, &element), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanListPushBack(&list, &element), ZYAN_STATUS_INSUFFICIENT_BUFFER_SIZE);
}

TEST(ListTest, CustomBufferAlignsNodes)
{
    ZyanList list;
    void* buffer[9];
    const ZyanU8 element = 0xAB;

    ASSERT_EQ(ZyanListInitCustomBuffer(&list, sizeof(ZyanU8),
        reinterpret_cast<ZyanMemberProcedure>(ZYAN_NULL), buffer, sizeof(buffer)),
        ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanListPushBack(&list, &element), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanListPushBack(&list, &element), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanListPushBack(&list, &element), ZYAN_STATUS_SUCCESS);

    const ZyanListNode* node;
    ASSERT_EQ(ZyanListGetHeadNode(&list, &node), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanListGetNextNode(&node), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(reinterpret_cast<ZyanUPointer>(node) % sizeof(void*), static_cast<ZyanUSize>(0));
    ASSERT_EQ(ZyanListGetNextNode(&node), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(reinterpret_cast<ZyanUPointer>(node) % sizeof(void*), static_cast<ZyanUSize>(0));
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
