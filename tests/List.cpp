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

#include <vector>
#include <gtest/gtest.h>
#include <Zycore/List.h>
#include <Zycore/Types.h>

/* ============================================================================================== */
/* Fixtures                                                                                       */
/* ============================================================================================== */

/**
 * @brief   Implements a fixture-class that provides an initialized `ZyanList` instance for `int`
 *          values and counts the calls of its destructor and of the `deallocate()` function of its
 *          allocator.
 */
class ListTestCounting : public ::testing::Test
{
protected:
    // Static, because the callbacks receive no pointer to the fixture
    static ZyanUSize m_destructor_calls;
    static ZyanUSize m_deallocate_calls;
    ZyanAllocator    m_allocator;
    ZyanList         m_list;
protected:
    void SetUp() override
    {
        m_destructor_calls = 0;
        m_deallocate_calls = 0;

        ASSERT_EQ(ZyanAllocatorInit(&m_allocator, ZyanAllocatorDefault()->allocate,
            ZyanAllocatorDefault()->reallocate, &CountDeallocate), ZYAN_STATUS_SUCCESS);
        ASSERT_EQ(ZyanListInitEx(&m_list, sizeof(int), &CountDestructorCall, &m_allocator),
            ZYAN_STATUS_SUCCESS);
    }

    void TearDown() override
    {
        EXPECT_EQ(ZyanListDestroy(&m_list), ZYAN_STATUS_SUCCESS);
    }
private:
    static void CountDestructorCall(void*)
    {
        ++m_destructor_calls;
    }

    static ZyanStatus CountDeallocate(ZyanAllocator*, void* p, ZyanUSize element_size, ZyanUSize n)
    {
        ++m_deallocate_calls;
        return ZyanAllocatorDefault()->deallocate(ZyanAllocatorDefault(), p, element_size, n);
    }
};

ZyanUSize ListTestCounting::m_destructor_calls = 0;
ZyanUSize ListTestCounting::m_deallocate_calls = 0;

/* ============================================================================================== */
/* Helper functions                                                                               */
/* ============================================================================================== */

/**
 * @brief   A constructor that fails.
 *
 * @return  `ZYAN_STATUS_FAILED`.
 */
static ZyanStatus FailConstructor(void*)
{
    return ZYAN_STATUS_FAILED;
}

/**
 * @brief   Returns the node at the given `index`.
 *
 * @param   list    A pointer to the `ZyanList` instance.
 * @param   index   The index of the node, counted from the head.
 *
 * @return  A pointer to the `ZyanListNode` struct.
 */
static const ZyanListNode* GetNode(const ZyanList* list, ZyanUSize index)
{
    const ZyanListNode* node = nullptr;
    EXPECT_EQ(ZyanListGetHeadNode(list, &node), ZYAN_STATUS_SUCCESS);
    for (ZyanUSize i = 0; i < index; ++i)
    {
        EXPECT_EQ(ZyanListGetNextNode(&node), ZYAN_STATUS_SUCCESS);
    }
    return node;
}

/**
 * @brief   Returns the size of the given `list`.
 *
 * @param   list    A pointer to the `ZyanList` instance.
 *
 * @return  The size of the list.
 */
static ZyanUSize GetSize(const ZyanList* list)
{
    ZyanUSize size = 0;
    EXPECT_EQ(ZyanListGetSize(list, &size), ZYAN_STATUS_SUCCESS);
    return size;
}

/**
 * @brief   Adds the given `items` to the end of the list.
 *
 * @param   list    A pointer to the `ZyanList` instance.
 * @param   items   The items to add.
 */
static void PushItems(ZyanList* list, const std::vector<int>& items)
{
    for (const int item : items)
    {
        ASSERT_EQ(ZyanListPushBack(list, &item), ZYAN_STATUS_SUCCESS);
    }
}

/**
 * @brief   Reads the items of the list from the tail to the head.
 *
 * @param   list    A pointer to the `ZyanList` instance.
 *
 * @return  The items of the list.
 */
static std::vector<int> ReadBackward(const ZyanList* list)
{
    std::vector<int> items;
    const ZyanListNode* node = nullptr;
    EXPECT_EQ(ZyanListGetTailNode(list, &node), ZYAN_STATUS_SUCCESS);
    while (node)
    {
        items.push_back(ZYAN_LIST_GET(int, node));
        EXPECT_EQ(ZyanListGetPrevNode(&node), ZYAN_STATUS_SUCCESS);
    }
    return items;
}

/**
 * @brief   Reads the items of the list from the head to the tail.
 *
 * @param   list    A pointer to the `ZyanList` instance.
 *
 * @return  The items of the list.
 */
static std::vector<int> ReadForward(const ZyanList* list)
{
    std::vector<int> items;
    const ZyanListNode* node = nullptr;
    EXPECT_EQ(ZyanListGetHeadNode(list, &node), ZYAN_STATUS_SUCCESS);
    while (node)
    {
        items.push_back(ZYAN_LIST_GET(int, node));
        EXPECT_EQ(ZyanListGetNextNode(&node), ZYAN_STATUS_SUCCESS);
    }
    return items;
}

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

TEST(ListTest, RemovedNodeFreesCustomBuffer)
{
    // The stride of a node is three pointers, so three nodes fill the buffer
    ZyanList list;
    void* buffer[9];
    ASSERT_EQ(ZyanListInitCustomBuffer(&list, sizeof(int), nullptr, buffer, sizeof(buffer)),
        ZYAN_STATUS_SUCCESS);
    PushItems(&list, { 1, 2, 3 });
    const ZyanListNode* const tail = GetNode(&list, 2);

    EXPECT_EQ(ZyanListRemove(&list, GetNode(&list, 1)), ZYAN_STATUS_SUCCESS);

    const int item = 4;
    EXPECT_EQ(ZyanListPushBack(&list, &item), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZYAN_LIST_GET(int, tail), 3);
}

/* ---------------------------------------------------------------------------------------------- */
/* Insertion                                                                                      */
/* ---------------------------------------------------------------------------------------------- */

TEST_F(ListTestCounting, EmplaceBackReturnsConstructorStatus)
{
    PushItems(&m_list, { 1 });

    void* item;
    EXPECT_EQ(ZyanListEmplaceBack(&m_list, &item, &FailConstructor), ZYAN_STATUS_FAILED);
    EXPECT_EQ(GetSize(&m_list), static_cast<ZyanUSize>(1));
    EXPECT_EQ(m_deallocate_calls, static_cast<ZyanUSize>(1));
}

TEST_F(ListTestCounting, EmplaceFrontReturnsConstructorStatus)
{
    PushItems(&m_list, { 1 });

    void* item;
    EXPECT_EQ(ZyanListEmplaceFront(&m_list, &item, &FailConstructor), ZYAN_STATUS_FAILED);
    EXPECT_EQ(GetSize(&m_list), static_cast<ZyanUSize>(1));
    EXPECT_EQ(m_deallocate_calls, static_cast<ZyanUSize>(1));
}

/* ---------------------------------------------------------------------------------------------- */
/* Deletion                                                                                       */
/* ---------------------------------------------------------------------------------------------- */

TEST_F(ListTestCounting, RemoveHeadNode)
{
    PushItems(&m_list, { 1, 2, 3 });

    EXPECT_EQ(ZyanListRemove(&m_list, GetNode(&m_list, 0)), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ReadForward(&m_list), (std::vector<int>{ 2, 3 }));
}

TEST_F(ListTestCounting, RemoveMiddleNode)
{
    PushItems(&m_list, { 1, 2, 3 });

    EXPECT_EQ(ZyanListRemove(&m_list, GetNode(&m_list, 1)), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(GetSize(&m_list), static_cast<ZyanUSize>(2));
    EXPECT_EQ(ReadForward(&m_list), (std::vector<int>{ 1, 3 }));
    EXPECT_EQ(ReadBackward(&m_list), (std::vector<int>{ 3, 1 }));
    EXPECT_EQ(m_destructor_calls, static_cast<ZyanUSize>(1));
    EXPECT_EQ(m_deallocate_calls, static_cast<ZyanUSize>(1));
}

TEST_F(ListTestCounting, RemoveTailNode)
{
    PushItems(&m_list, { 1, 2, 3 });

    EXPECT_EQ(ZyanListRemove(&m_list, GetNode(&m_list, 2)), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ReadBackward(&m_list), (std::vector<int>{ 2, 1 }));
}

TEST_F(ListTestCounting, RemoveFullRange)
{
    PushItems(&m_list, { 1, 2, 3 });

    EXPECT_EQ(ZyanListRemoveRange(&m_list, GetNode(&m_list, 0), GetNode(&m_list, 2)),
        ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(GetSize(&m_list), static_cast<ZyanUSize>(0));

    const ZyanListNode* node;
    ASSERT_EQ(ZyanListGetHeadNode(&m_list, &node), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(node, nullptr);
    ASSERT_EQ(ZyanListGetTailNode(&m_list, &node), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(node, nullptr);

    PushItems(&m_list, { 4 });
    EXPECT_EQ(ReadForward(&m_list), (std::vector<int>{ 4 }));
    EXPECT_EQ(ReadBackward(&m_list), (std::vector<int>{ 4 }));
}

TEST_F(ListTestCounting, RemoveInnerRange)
{
    PushItems(&m_list, { 1, 2, 3, 4, 5 });

    EXPECT_EQ(ZyanListRemoveRange(&m_list, GetNode(&m_list, 1), GetNode(&m_list, 3)),
        ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(GetSize(&m_list), static_cast<ZyanUSize>(2));
    EXPECT_EQ(ReadForward(&m_list), (std::vector<int>{ 1, 5 }));
    EXPECT_EQ(ReadBackward(&m_list), (std::vector<int>{ 5, 1 }));
    EXPECT_EQ(m_destructor_calls, static_cast<ZyanUSize>(3));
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
