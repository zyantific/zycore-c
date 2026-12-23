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
 * @brief   Tests the `ZyanVector` implementation.
 */

#include <iterator>
#include <map>
#include <stdint.h>
#include <stdlib.h>
#include <gtest/gtest.h>
#include <Zycore/Comparison.h>
#include <Zycore/Vector.h>

/* ============================================================================================== */
/* Fixtures                                                                                       */
/* ============================================================================================== */

/* ---------------------------------------------------------------------------------------------- */
/* VectorTestBase                                                                                 */
/* ---------------------------------------------------------------------------------------------- */

/**
 * @brief   Implements a fixture-class that provides an initialized `ZyanVector` instance for
 *          `ZyanU64` values.
 */
class VectorTestBase : public ::testing::TestWithParam<bool>
{
protected:
    static const ZyanUSize m_test_size = 100;
    ZyanBool               m_has_fixed_capacity;
    ZyanVector             m_vector;
    std::vector<ZyanU64>   m_buffer;
protected:
    void SetUp() override
    {
        m_has_fixed_capacity = GetParam();

        if (!m_has_fixed_capacity)
        {
            ASSERT_EQ(ZyanVectorInit(&m_vector, sizeof(ZyanU64), m_test_size, 
                reinterpret_cast<ZyanMemberProcedure>(ZYAN_NULL)), ZYAN_STATUS_SUCCESS);
        } else
        {
            m_buffer.resize(m_test_size);
            ASSERT_EQ(ZyanVectorInitCustomBuffer(&m_vector, sizeof(ZyanU64), m_buffer.data(),
                m_test_size, reinterpret_cast<ZyanMemberProcedure>(ZYAN_NULL)), 
                ZYAN_STATUS_SUCCESS);
        }
    }

    void TearDown() override
    {
        EXPECT_EQ(ZyanVectorDestroy(&m_vector), ZYAN_STATUS_SUCCESS);
    }
};

/* ---------------------------------------------------------------------------------------------- */
/* VectorTestFilled                                                                               */
/* ---------------------------------------------------------------------------------------------- */

/**
 * @brief   Implements a fixture-class that provides an initialized `ZyanVector` instance which
 *          is filled with `ZyanU64` values from 0..100.
 */
class VectorTestFilled : public VectorTestBase
{
protected:
    void SetUp() override
    {
        VectorTestBase::SetUp();

        for (ZyanU64 i = 0; i < m_test_size; ++i)
        {
            ASSERT_EQ(ZyanVectorPushBack(&m_vector, &i), ZYAN_STATUS_SUCCESS);
        }
    }
};

/* ---------------------------------------------------------------------------------------------- */

/* ============================================================================================== */
/* Helper functions                                                                               */
/* ============================================================================================== */

/**
 * @brief   A dummy constructor for `ZyanU64` objects.
 *
 * @param   object  A pointer to the object.
 *
 * @return  A zyan status code.
 */
static ZyanStatus InitZyanU64(ZyanU64* object)
{
    *object = 1337;
    return ZYAN_STATUS_SUCCESS;
}

/**
 * @brief   A dummy destructor for `ZyanU16` objects.
 *
 * @param   object  A pointer to the object.
 *
 * @return  A zyan status code.
 */
static void FreeZyanU16(ZyanU16* object)
{
    *object = 0;
}

/**
 * @brief   A destructor for objects that point to a `ZyanUSize` counter. Increments the counter.
 *
 * @param   object  A pointer to the object.
 */
static void CountDestructorCall(void* object)
{
    ++**static_cast<ZyanUSize**>(object);
}

/**
 * @brief   A constructor for `ZyanU64` objects that changes the object and fails.
 *
 * @param   object  A pointer to the object.
 *
 * @return  `ZYAN_STATUS_FAILED`.
 */
static ZyanStatus FailConstructor(void* object)
{
    *static_cast<ZyanU64*>(object) = 0xDEAD;
    return ZYAN_STATUS_FAILED;
}

/**
 * @brief   A `reallocate()` function that fails.
 *
 * @return  `ZYAN_STATUS_NOT_ENOUGH_MEMORY`.
 */
static ZyanStatus FailReallocate(ZyanAllocator*, void**, ZyanUSize, ZyanUSize)
{
    return ZYAN_STATUS_NOT_ENOUGH_MEMORY;
}

/**
 * @brief   An allocator without memory that keeps the capacity of the last `reallocate()` request.
 */
struct RecordingAllocator
{
    ZyanAllocator base;
    ZyanUSize requested;
};

/**
 * @brief   The `allocate()` function of the `RecordingAllocator`.
 *
 * @param   allocator   A pointer to the `ZyanAllocator` instance.
 * @param   p           Receives `allocator`, a pointer without memory for the elements.
 *
 * @return  A zyan status code.
 */
static ZyanStatus AllocateNothing(ZyanAllocator* allocator, void** p, ZyanUSize, ZyanUSize)
{
    *p = allocator;
    return ZYAN_STATUS_SUCCESS;
}

/**
 * @brief   The `reallocate()` function of the `RecordingAllocator`. Records the request and fails.
 *
 * @param   allocator   A pointer to the `ZyanAllocator` instance.
 * @param   n           The requested capacity.
 *
 * @return  `ZYAN_STATUS_NOT_ENOUGH_MEMORY`.
 */
static ZyanStatus RecordReallocate(ZyanAllocator* allocator, void**, ZyanUSize, ZyanUSize n)
{
    reinterpret_cast<RecordingAllocator*>(allocator)->requested = n;
    return ZYAN_STATUS_NOT_ENOUGH_MEMORY;
}

/* ============================================================================================== */
/* Tests                                                                                          */
/* ============================================================================================== */

TEST(VectorTest, InitBasic)
{
    ZyanVector vector;

    ASSERT_EQ(ZyanVectorInit(&vector, sizeof(ZyanU64), 0, 
        reinterpret_cast<ZyanMemberProcedure>(ZYAN_NULL)), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(vector.allocator, ZyanAllocatorDefault());
    EXPECT_EQ(vector.growth_factor, ZYAN_VECTOR_DEFAULT_GROWTH_FACTOR);
    EXPECT_EQ(vector.shrink_threshold, ZYAN_VECTOR_DEFAULT_SHRINK_THRESHOLD);
    EXPECT_EQ(vector.size, static_cast<ZyanUSize>(0));
    EXPECT_EQ(vector.capacity, static_cast<ZyanUSize>(ZYAN_VECTOR_MIN_CAPACITY));
    EXPECT_EQ(vector.element_size, sizeof(ZyanU64));
    EXPECT_NE(vector.data, ZYAN_NULL);
    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);

    // Custom capacity
    EXPECT_EQ(ZyanVectorInit(&vector, sizeof(ZyanU16), 10, 
        reinterpret_cast<ZyanMemberProcedure>(ZYAN_NULL)), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(vector.capacity, static_cast<ZyanUSize>(ZYAN_MAX(ZYAN_VECTOR_MIN_CAPACITY, 10)));
    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, InitAdvanced)
{
    ZyanVector vector;

    ASSERT_EQ(ZyanVectorInitEx(&vector, sizeof(ZyanU16), 0, 
        reinterpret_cast<ZyanMemberProcedure>(ZYAN_NULL), ZyanAllocatorDefault(), 1, 0),
        ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(vector.allocator, ZyanAllocatorDefault());
    EXPECT_EQ(vector.growth_factor, 1);
    EXPECT_EQ(vector.shrink_threshold, 0);
    EXPECT_EQ(vector.size, static_cast<ZyanUSize>(0));
    EXPECT_EQ(vector.capacity, static_cast<ZyanUSize>(ZYAN_VECTOR_MIN_CAPACITY));
    EXPECT_EQ(vector.element_size, sizeof(ZyanU16));
    EXPECT_NE(vector.data, ZYAN_NULL);
    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);

    // Custom capacity
    EXPECT_EQ(ZyanVectorInitEx(&vector, sizeof(ZyanU16), 10, 
        reinterpret_cast<ZyanMemberProcedure>(ZYAN_NULL), ZyanAllocatorDefault(), 1, 0),
        ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(vector.capacity, static_cast<ZyanUSize>(ZYAN_MAX(ZYAN_VECTOR_MIN_CAPACITY, 10)));
    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, InitCustomBuffer)
{
    ZyanVector vector;

    ZyanU16 buffer[32];
    EXPECT_EQ(ZyanVectorInitCustomBuffer(&vector, sizeof(ZyanU16), &buffer, 0, 
        reinterpret_cast<ZyanMemberProcedure>(ZYAN_NULL)), ZYAN_STATUS_INVALID_ARGUMENT);
    ASSERT_EQ(ZyanVectorInitCustomBuffer(&vector, sizeof(ZyanU16), &buffer,
        ZYAN_ARRAY_LENGTH(buffer), reinterpret_cast<ZyanMemberProcedure>(ZYAN_NULL)), 
        ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(vector.allocator, ZYAN_NULL);
    EXPECT_EQ(vector.growth_factor, 1);
    EXPECT_EQ(vector.shrink_threshold, 0);
    EXPECT_EQ(vector.size, static_cast<ZyanUSize>(0));
    EXPECT_EQ(vector.capacity, ZYAN_ARRAY_LENGTH(buffer));
    EXPECT_EQ(vector.element_size, sizeof(ZyanU16));
    EXPECT_EQ(vector.data, &buffer);
    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, Destructor)
{
    ZyanVector vector;

    ZyanU16 buffer[16];
    ASSERT_EQ(ZyanVectorInitCustomBuffer(&vector, sizeof(ZyanU16), &buffer,
        ZYAN_ARRAY_LENGTH(buffer), reinterpret_cast<ZyanMemberProcedure>(&FreeZyanU16)), 
        ZYAN_STATUS_SUCCESS);
    
    for (ZyanU16 i = 0; i < ZYAN_ARRAY_LENGTH(buffer); ++i)
    {
        const ZyanU16 element = i + 0;
        ASSERT_EQ(ZyanVectorPushBack(&vector, &element), ZYAN_STATUS_SUCCESS);
        ASSERT_EQ(buffer[i], element);
    }

    ASSERT_EQ(ZyanVectorPopBack(&vector), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(buffer[15], 0);

    ASSERT_EQ(ZyanVectorDeleteRange(&vector, 12, 3), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(buffer[12], 0);
    ASSERT_EQ(buffer[13], 0);
    ASSERT_EQ(buffer[14], 0);

    ASSERT_EQ(ZyanVectorClear(&vector), ZYAN_STATUS_SUCCESS);
    for (auto i : buffer)
    {
        ASSERT_EQ(i, 0);
    }

    for (ZyanU16 i = 0; i < ZYAN_ARRAY_LENGTH(buffer); ++i)
    {
        const ZyanU16 element = i + 1;
        ASSERT_EQ(ZyanVectorPushBack(&vector, &element), ZYAN_STATUS_SUCCESS);
        ASSERT_EQ(buffer[i], element);
    }

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
    for (ZyanUSize i : buffer)
    {
        ASSERT_EQ(i, 0);
    }
}

TEST(VectorTest, TestGrowingAndShrinking)
{
    ZyanVector vector;

    ASSERT_EQ(ZyanVectorInit(&vector, sizeof(ZyanU64), 0,
        reinterpret_cast<ZyanMemberProcedure>(ZYAN_NULL)), ZYAN_STATUS_SUCCESS);

    // The capacity while the vector grows, by the smallest size that has it
    const std::map<ZyanUSize, ZyanUSize> growing =
    {
        { 1, 1 }, { 2, 4 }, { 5, 10 }, { 11, 22 }, { 23, 46 }, { 47, 94 }, { 95, 190 }
    };
    for (ZyanUSize size = 1; size <= 100; ++size)
    {
        const ZyanU64 element = size;
        ASSERT_EQ(ZyanVectorPushBack(&vector, &element), ZYAN_STATUS_SUCCESS);

        ZyanUSize capacity;
        ASSERT_EQ(ZyanVectorGetCapacity(&vector, &capacity), ZYAN_STATUS_SUCCESS);
        ASSERT_EQ(capacity, std::prev(growing.upper_bound(size))->second) << "size " << size;
    }

    // The capacity while the vector shrinks, by the largest size that has it
    const std::map<ZyanUSize, ZyanUSize> shrinking =
    {
        { 0, 1 }, { 2, 4 }, { 5, 10 }, { 11, 22 }, { 23, 46 }, { 47, 94 }, { 99, 190 }
    };
    for (ZyanUSize size = 100; size-- > 0;)
    {
        ASSERT_EQ(ZyanVectorDelete(&vector, size), ZYAN_STATUS_SUCCESS);

        ZyanUSize capacity;
        ASSERT_EQ(ZyanVectorGetCapacity(&vector, &capacity), ZYAN_STATUS_SUCCESS);
        ASSERT_EQ(capacity, shrinking.lower_bound(size)->second) << "size " << size;
    }

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, FailedGrowthKeepsCapacity)
{
    ZyanAllocator allocator;
    ASSERT_EQ(ZyanAllocatorInit(&allocator, ZyanAllocatorDefault()->allocate, &FailReallocate,
        ZyanAllocatorDefault()->deallocate), ZYAN_STATUS_SUCCESS);

    ZyanVector vector;
    ASSERT_EQ(ZyanVectorInitEx(&vector, sizeof(ZyanU64), 2, nullptr, &allocator, 2, 4),
        ZYAN_STATUS_SUCCESS);

    const ZyanU64 element = 1337;
    ASSERT_EQ(ZyanVectorPushBack(&vector, &element), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanVectorPushBack(&vector, &element), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanVectorPushBack(&vector, &element), ZYAN_STATUS_NOT_ENOUGH_MEMORY);

    ZyanUSize capacity;
    ASSERT_EQ(ZyanVectorGetCapacity(&vector, &capacity), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(capacity, static_cast<ZyanUSize>(2));

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, FailedShrinkDestroysElementsOnce)
{
    ZyanAllocator allocator;
    ASSERT_EQ(ZyanAllocatorInit(&allocator, ZyanAllocatorDefault()->allocate, &FailReallocate,
        ZyanAllocatorDefault()->deallocate), ZYAN_STATUS_SUCCESS);

    ZyanVector vector;
    ASSERT_EQ(ZyanVectorInitEx(&vector, sizeof(ZyanUSize*), 16, &CountDestructorCall, &allocator,
        2, 4), ZYAN_STATUS_SUCCESS);

    ZyanUSize count = 0;
    ZyanUSize* const element = &count;
    ASSERT_EQ(ZyanVectorResizeEx(&vector, 8, &element), ZYAN_STATUS_SUCCESS);

    EXPECT_EQ(ZyanVectorClear(&vector), ZYAN_STATUS_NOT_ENOUGH_MEMORY);
    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(count, static_cast<ZyanUSize>(8));
}

TEST(VectorTest, ReserveRejectsWrappedSize)
{
    static const ZyanU64 elements[2] =
    {
        1, 2
    };

    ZyanVector vector;
    ASSERT_EQ(ZyanVectorInit(&vector, sizeof(ZyanU64), 2, nullptr), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanVectorInsertRange(&vector, 0, &elements, ZYAN_ARRAY_LENGTH(elements)),
        ZYAN_STATUS_SUCCESS);

    EXPECT_EQ(ZyanVectorReserve(&vector, SIZE_MAX / 8 + 2), ZYAN_STATUS_NOT_ENOUGH_MEMORY);

    ZyanUSize capacity;
    ASSERT_EQ(ZyanVectorGetCapacity(&vector, &capacity), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(capacity, static_cast<ZyanUSize>(2));
    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &vector, 0), 1);
    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &vector, 1), 2);

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, InitRejectsWrappedSize)
{
    ZyanVector vector;
    EXPECT_EQ(ZyanVectorInit(&vector, sizeof(ZyanU64), SIZE_MAX / 8 + 2, nullptr),
        ZYAN_STATUS_NOT_ENOUGH_MEMORY);
}

TEST(VectorTest, ResizeRejectsWrappedCapacity)
{
    ZyanVector vector;
    ASSERT_EQ(ZyanVectorInit(&vector, sizeof(ZyanU32), 0, nullptr), ZYAN_STATUS_SUCCESS);

    EXPECT_EQ(ZyanVectorResize(&vector, SIZE_MAX / 2 + 1), ZYAN_STATUS_NOT_ENOUGH_MEMORY);

    ZyanUSize size;
    ASSERT_EQ(ZyanVectorGetSize(&vector, &size), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(size, static_cast<ZyanUSize>(0));

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, DeleteRangeRejectsWrappedRange)
{
    static const ZyanU64 elements[4] =
    {
        1, 2, 3, 4
    };

    ZyanVector vector;
    ASSERT_EQ(ZyanVectorInit(&vector, sizeof(ZyanU64), 8, nullptr), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanVectorInsertRange(&vector, 0, &elements, ZYAN_ARRAY_LENGTH(elements)),
        ZYAN_STATUS_SUCCESS);

    EXPECT_EQ(ZyanVectorDeleteRange(&vector, 2, SIZE_MAX), ZYAN_STATUS_OUT_OF_RANGE);

    ZyanUSize size;
    ASSERT_EQ(ZyanVectorGetSize(&vector, &size), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(size, static_cast<ZyanUSize>(4));

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, SearchRejectsWrappedRange)
{
    static const ZyanU64 elements[4] =
    {
        1, 2, 3, 4
    };

    ZyanVector vector;
    ASSERT_EQ(ZyanVectorInit(&vector, sizeof(ZyanU64), 4, nullptr), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanVectorInsertRange(&vector, 0, &elements, ZYAN_ARRAY_LENGTH(elements)),
        ZYAN_STATUS_SUCCESS);

    ZyanISize index_find;
    EXPECT_EQ(ZyanVectorFindEx(&vector, &elements[2], &index_find,
        reinterpret_cast<ZyanEqualityComparison>(&ZyanEqualsNumeric64), 2, SIZE_MAX),
        ZYAN_STATUS_OUT_OF_RANGE);
    ZyanUSize index_search;
    EXPECT_EQ(ZyanVectorBinarySearchEx(&vector, &elements[2], &index_search,
        reinterpret_cast<ZyanComparison>(&ZyanCompareNumeric64), 2, SIZE_MAX),
        ZYAN_STATUS_OUT_OF_RANGE);

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, FailedShrinkKeepsSizeWithoutDestructor)
{
    ZyanAllocator allocator;
    ASSERT_EQ(ZyanAllocatorInit(&allocator, ZyanAllocatorDefault()->allocate, &FailReallocate,
        ZyanAllocatorDefault()->deallocate), ZYAN_STATUS_SUCCESS);

    ZyanVector vector;
    ASSERT_EQ(ZyanVectorInitEx(&vector, sizeof(ZyanU64), 16, nullptr, &allocator, 2, 4),
        ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanVectorResize(&vector, 8), ZYAN_STATUS_SUCCESS);

    EXPECT_EQ(ZyanVectorClear(&vector), ZYAN_STATUS_NOT_ENOUGH_MEMORY);

    ZyanUSize size;
    ASSERT_EQ(ZyanVectorGetSize(&vector, &size), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(size, static_cast<ZyanUSize>(8));

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, WrappedGrowthRequestsRoomForElements)
{
    RecordingAllocator allocator;
    ASSERT_EQ(ZyanAllocatorInit(&allocator.base, &AllocateNothing, &RecordReallocate,
        ZyanAllocatorDefault()->deallocate), ZYAN_STATUS_SUCCESS);

    // The largest size whose product with the growth factor 255 does not wrap
    const ZyanUSize limit = SIZE_MAX / 255;

    ZyanVector vector;
    ASSERT_EQ(ZyanVectorInitEx(&vector, sizeof(ZyanU8), limit + 3, nullptr, &allocator.base,
        255, 1), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanVectorResize(&vector, limit + 3), ZYAN_STATUS_SUCCESS);

    const ZyanU8 element = 0;
    EXPECT_EQ(ZyanVectorPushBack(&vector, &element), ZYAN_STATUS_NOT_ENOUGH_MEMORY);
    EXPECT_EQ(allocator.requested, limit + 4);

    EXPECT_EQ(ZyanVectorInsertRange(&vector, limit + 3, &element, 1),
        ZYAN_STATUS_NOT_ENOUGH_MEMORY);
    EXPECT_EQ(allocator.requested, limit + 4);

    void* element_new;
    EXPECT_EQ(ZyanVectorEmplace(&vector, &element_new, nullptr), ZYAN_STATUS_NOT_ENOUGH_MEMORY);
    EXPECT_EQ(allocator.requested, limit + 4);

    EXPECT_EQ(ZyanVectorPopBack(&vector), ZYAN_STATUS_NOT_ENOUGH_MEMORY);
    EXPECT_EQ(allocator.requested, limit + 2);

    EXPECT_EQ(ZyanVectorDelete(&vector, limit + 1), ZYAN_STATUS_NOT_ENOUGH_MEMORY);
    EXPECT_EQ(allocator.requested, limit + 1);

    // The vector is not destroyed, because its data pointer does not come from the heap
}

TEST(VectorTest, FindInEmptyVector)
{
    ZyanVector vector;
    ASSERT_EQ(ZyanVectorInit(&vector, sizeof(ZyanU64), 0, nullptr), ZYAN_STATUS_SUCCESS);

    const ZyanU64 element = 1337;
    ZyanISize index = 0;
    EXPECT_EQ(ZyanVectorFind(&vector, &element, &index,
        reinterpret_cast<ZyanEqualityComparison>(&ZyanEqualsNumeric64)), ZYAN_STATUS_FALSE);
    EXPECT_EQ(index, -1);

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, EmptyRangeChangesNothing)
{
    static const ZyanU64 elements[4] =
    {
        1, 2, 3, 4
    };

    ZyanVector vector;
    ASSERT_EQ(ZyanVectorInit(&vector, sizeof(ZyanU64), 8, nullptr), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanVectorInsertRange(&vector, 0, &elements, ZYAN_ARRAY_LENGTH(elements)),
        ZYAN_STATUS_SUCCESS);

    EXPECT_EQ(ZyanVectorDeleteRange(&vector, 2, 0), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(ZyanVectorInsertRange(&vector, 2, &elements, 0), ZYAN_STATUS_SUCCESS);

    ZyanUSize size;
    ASSERT_EQ(ZyanVectorGetSize(&vector, &size), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(size, static_cast<ZyanUSize>(4));

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST(VectorTest, FailedConstructorRestoresElements)
{
    static const ZyanU64 elements[3] =
    {
        1, 2, 3
    };

    ZyanU64 buffer[4];
    ZyanVector vector;
    ASSERT_EQ(ZyanVectorInitCustomBuffer(&vector, sizeof(ZyanU64), &buffer,
        ZYAN_ARRAY_LENGTH(buffer), nullptr), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanVectorInsertRange(&vector, 0, &elements, ZYAN_ARRAY_LENGTH(elements)),
        ZYAN_STATUS_SUCCESS);

    void* element_new;
    EXPECT_EQ(ZyanVectorEmplaceEx(&vector, 0, &element_new, &FailConstructor),
        ZYAN_STATUS_FAILED);

    ZyanUSize size;
    ASSERT_EQ(ZyanVectorGetSize(&vector, &size), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(size, static_cast<ZyanUSize>(3));
    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &vector, 0), 1);
    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &vector, 1), 2);
    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &vector, 2), 3);

    EXPECT_EQ(ZyanVectorDestroy(&vector), ZYAN_STATUS_SUCCESS);
}

TEST_P(VectorTestFilled, ElementAccess)
{
    static const ZyanU64 element_in = 1337;
    const ZyanU64* element_dummy;
    ZyanU64* element_out_mut;

    EXPECT_EQ(ZyanVectorSet(&m_vector, m_vector.size, &element_in),
        ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanVectorSet(&m_vector, m_vector.size - 1, &element_in),
        ZYAN_STATUS_SUCCESS);

    EXPECT_EQ(ZyanVectorGetPointer(&m_vector, m_vector.size,
        reinterpret_cast<const void**>(&element_dummy)), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &m_vector, m_vector.size - 1), element_in);

    EXPECT_EQ(ZyanVectorGetPointerMutable(&m_vector, m_vector.size,
        reinterpret_cast<void**>(&element_out_mut)), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanVectorGetPointerMutable(&m_vector, m_vector.size - 1,
        reinterpret_cast<void**>(&element_out_mut)), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(*element_out_mut, element_in);
    *element_out_mut = 42;
    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &m_vector, m_vector.size - 1), 42);

    if (m_has_fixed_capacity)
    {
        EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &m_vector, m_vector.size - 1),
            m_buffer[m_vector.size - 1]);
    }
}

TEST_P(VectorTestFilled, PushPop)
{
    static const ZyanU64 element_in = 1337;
    const ZyanUSize size = m_vector.size;

    if (!m_has_fixed_capacity)
    {
        EXPECT_EQ(ZyanVectorPushBack(&m_vector, &element_in), ZYAN_STATUS_SUCCESS);
        EXPECT_EQ(m_vector.size, size + 1);
        EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &m_vector, size), element_in);
        EXPECT_EQ(ZyanVectorPopBack(&m_vector), ZYAN_STATUS_SUCCESS);
        EXPECT_EQ(m_vector.size, size);
    } else
    {
        EXPECT_EQ(ZyanVectorPushBack(&m_vector, &element_in), ZYAN_STATUS_INSUFFICIENT_BUFFER_SIZE);
        EXPECT_EQ(m_vector.size, size);
        EXPECT_EQ(ZyanVectorPopBack(&m_vector), ZYAN_STATUS_SUCCESS);
        EXPECT_EQ(m_vector.size, size - 1);
        EXPECT_EQ(ZyanVectorPushBack(&m_vector, &element_in), ZYAN_STATUS_SUCCESS);
        EXPECT_EQ(m_vector.size, size);
        EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &m_vector, size - 1), element_in);
    }
}

TEST_P(VectorTestFilled, Insert)
{
    static const ZyanU64 elements[4] =
    {
        1337, 1338, 1339, 1340
    };
    const ZyanUSize count = ZYAN_ARRAY_LENGTH(elements);

    if (m_has_fixed_capacity)
    {
        const ZyanUSize size_temp = m_vector.size;
        EXPECT_EQ(ZyanVectorInsertRange(&m_vector, size_temp / 2, &elements, count),
            ZYAN_STATUS_INSUFFICIENT_BUFFER_SIZE);
        EXPECT_EQ(ZyanVectorResize(&m_vector, size_temp - count), ZYAN_STATUS_SUCCESS);
        EXPECT_EQ(m_vector.size, size_temp - count);
    }

    const ZyanUSize size = m_vector.size;
    const ZyanUSize half = (size / 2);

    EXPECT_EQ(ZyanVectorInsertRange(&m_vector, half, &elements, ZYAN_ARRAY_LENGTH(elements)),
        ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(m_vector.size, size + count);
    for (ZyanUSize i = 0; i < m_vector.size; ++i)
    {
        const ZyanU64 element_out = ZYAN_VECTOR_GET(ZyanU64, &m_vector, i);

        if ((i >= half) && (i < half + count))
        {
            EXPECT_EQ(element_out, elements[i - half]);
        } else
        if (i < half)
        {
            EXPECT_EQ(element_out, i);
        } else
        {
            EXPECT_EQ(element_out, i - count);
        }
    }
}

TEST_P(VectorTestFilled, Delete)
{
    EXPECT_EQ(ZyanVectorDeleteRange(&m_vector, m_vector.size, 1), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanVectorDeleteRange(&m_vector, 1, m_vector.size), ZYAN_STATUS_OUT_OF_RANGE);

    const ZyanUSize size = m_vector.size;
    const ZyanUSize half = (size / 2);
    const ZyanUSize count = (half / 2);

    EXPECT_EQ(ZyanVectorDeleteRange(&m_vector, half, count), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(m_vector.size, size - count);
    for (ZyanUSize i = 0; i < m_vector.size; ++i)
    {
        const ZyanU64 element_out = ZYAN_VECTOR_GET(ZyanU64, &m_vector, i);

        if (i < half)
        {
            EXPECT_EQ(element_out, i);
        } else
        {
            EXPECT_EQ(element_out, i + count);
        }
    }
}

TEST_P(VectorTestFilled, Find)
{
    ZyanISize index;
    ZyanU64 element_in = m_vector.size / 2;
    EXPECT_EQ(ZyanVectorFind(&m_vector, &element_in, &index,
        reinterpret_cast<ZyanEqualityComparison>(&ZyanEqualsNumeric64)), ZYAN_STATUS_TRUE);
    EXPECT_EQ(static_cast<ZyanU64>(index), element_in);

    element_in = 1337;
    EXPECT_EQ(ZyanVectorFind(&m_vector, &element_in, &index,
        reinterpret_cast<ZyanEqualityComparison>(&ZyanEqualsNumeric64)), ZYAN_STATUS_FALSE);
    EXPECT_EQ(index, -1);

    // Edge cases
    EXPECT_EQ(ZyanVectorFindEx(&m_vector, &element_in, &index,
        reinterpret_cast<ZyanEqualityComparison>(&ZyanEqualsNumeric64), 0, 0),
        ZYAN_STATUS_FALSE);
    EXPECT_EQ(ZyanVectorFindEx(&m_vector, &element_in, &index,
        reinterpret_cast<ZyanEqualityComparison>(&ZyanEqualsNumeric64), 0, m_vector.size + 1),
        ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanVectorFindEx(&m_vector, &element_in, &index,
        reinterpret_cast<ZyanEqualityComparison>(&ZyanEqualsNumeric64), 1, m_vector.size),
        ZYAN_STATUS_OUT_OF_RANGE);
}

TEST_P(VectorTestBase, BinarySearch)
{
    EXPECT_EQ(ZyanVectorReserve(&m_vector, 100), ZYAN_STATUS_SUCCESS);
    for (ZyanUSize i = 0; i < 100; ++i)
    {
        const ZyanU64 element = rand() % 100;

        ZyanUSize index;
        const ZyanStatus status = ZyanVectorBinarySearch(&m_vector, &element, &index,
            reinterpret_cast<ZyanComparison>(&ZyanCompareNumeric64));
        EXPECT_EQ(ZYAN_SUCCESS(status), ZYAN_TRUE);
        EXPECT_EQ(ZyanVectorInsert(&m_vector, index, &element), ZYAN_STATUS_SUCCESS);
    }
    EXPECT_EQ(m_vector.size, static_cast<ZyanUSize>(100));

    ZyanU64 element_out = ZYAN_VECTOR_GET(ZyanU64, &m_vector, 0);
    for (ZyanUSize i = 1; i < m_vector.size; ++i)
    {
        const ZyanU64 value = element_out;
        element_out = ZYAN_VECTOR_GET(ZyanU64, &m_vector, i);
        EXPECT_GE(element_out, value);
    }

    // Edge cases
    const ZyanU64 element_in = 1337;
    ZyanUSize index;
    EXPECT_EQ(ZyanVectorBinarySearchEx(&m_vector, &element_in, &index,
        reinterpret_cast<ZyanComparison>(&ZyanCompareNumeric64), 0, 101),
        ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanVectorBinarySearchEx(&m_vector, &element_in, &index,
        reinterpret_cast<ZyanComparison>(&ZyanCompareNumeric64), 1, 100),
        ZYAN_STATUS_OUT_OF_RANGE);

    static const ZyanU64 elements[4] =
    {
        10, 20, 30, 40
    };
    ASSERT_EQ(ZyanVectorClear(&m_vector), ZYAN_STATUS_SUCCESS);
    ASSERT_EQ(ZyanVectorInsertRange(&m_vector, 0, &elements, ZYAN_ARRAY_LENGTH(elements)),
        ZYAN_STATUS_SUCCESS);
    const ZyanU64 element_found = 30;
    EXPECT_EQ(ZyanVectorBinarySearch(&m_vector, &element_found, &index,
        reinterpret_cast<ZyanComparison>(&ZyanCompareNumeric64)), ZYAN_STATUS_TRUE);
    EXPECT_EQ(index, static_cast<ZyanUSize>(2));
    const ZyanU64 element_missing = 25;
    EXPECT_EQ(ZyanVectorBinarySearch(&m_vector, &element_missing, &index,
        reinterpret_cast<ZyanComparison>(&ZyanCompareNumeric64)), ZYAN_STATUS_FALSE);
    EXPECT_EQ(index, static_cast<ZyanUSize>(2));
}

TEST_P(VectorTestBase, Emplace)
{
    ZyanU64* element_new;

    for (ZyanUSize i = 0; i < 10; ++i)
    {
        EXPECT_EQ(ZyanVectorEmplace(&m_vector, reinterpret_cast<void**>(&element_new), 
            reinterpret_cast<ZyanMemberFunction>(ZYAN_NULL)), ZYAN_STATUS_SUCCESS);
        *element_new = i;
    }
    EXPECT_EQ(m_vector.size, static_cast<ZyanUSize>(10));

    for (ZyanUSize i = 0; i < m_vector.size; ++i)
    {
        EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &m_vector, i), i);
    }

    EXPECT_EQ(ZyanVectorEmplaceEx(&m_vector, 5, reinterpret_cast<void**>(&element_new),
        reinterpret_cast<ZyanMemberFunction>(&InitZyanU64)), ZYAN_STATUS_SUCCESS);
    EXPECT_EQ(*element_new, 1337);
    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &m_vector, 5), 1337);
    EXPECT_EQ(ZYAN_VECTOR_GET(ZyanU64, &m_vector, 6), 5);
    EXPECT_EQ(m_vector.size, static_cast<ZyanUSize>(11));
}

TEST_P(VectorTestFilled, SwapElements)
{
    EXPECT_EQ(m_vector.capacity, m_vector.size);

    // Edge cases
    EXPECT_EQ(ZyanVectorSwapElements(&m_vector, 0, m_vector.size), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanVectorSwapElements(&m_vector, m_vector.size, 0), ZYAN_STATUS_OUT_OF_RANGE);
    EXPECT_EQ(ZyanVectorSwapElements(&m_vector, 0, m_vector.size - 1),
        ZYAN_STATUS_INSUFFICIENT_BUFFER_SIZE);

    // Free space for the temporary element
    EXPECT_EQ(ZyanVectorPopBack(&m_vector), ZYAN_STATUS_SUCCESS);

    // Retrieve element pointers
    const ZyanU64* element_first;
    EXPECT_EQ(ZyanVectorGetPointer(&m_vector, 0, reinterpret_cast<const void**>(&element_first)),
        ZYAN_STATUS_SUCCESS);
    const ZyanU64* element_second;
    EXPECT_EQ(ZyanVectorGetPointer(&m_vector, m_vector.size - 1, 
        reinterpret_cast<const void**>(&element_second)), ZYAN_STATUS_SUCCESS);

    const ZyanU64 values_before[2] = { *element_first, *element_second };
    EXPECT_EQ(ZyanVectorSwapElements(&m_vector, 0, m_vector.size - 1), ZYAN_STATUS_SUCCESS);
    const ZyanU64 values_after [2] = { *element_first, *element_second };

    EXPECT_EQ(values_before[0], values_after[1]);
    EXPECT_EQ(values_before[1], values_after[0]);
}

INSTANTIATE_TEST_SUITE_P(Param, VectorTestBase, ::testing::Values(false, true));
INSTANTIATE_TEST_SUITE_P(Param, VectorTestFilled, ::testing::Values(false, true));

/* ---------------------------------------------------------------------------------------------- */

/* ============================================================================================== */
/* Entry point                                                                                    */
/* ============================================================================================== */

int main(int argc, char **argv)
{
    // A constant seed repeats the elements of `BinarySearch` in each run
    srand(1337);

    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/* ============================================================================================== */
