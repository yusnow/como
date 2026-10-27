//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//=========================================================================

#include "como.io.CDirectByteBuffer.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IByteOrder.h"
#include "como.io.ICharBuffer.h"
#include "como.io.IDoubleBuffer.h"
#include "como.io.IFloatBuffer.h"
#include "como.io.IIntegerBuffer.h"
#include "como.io.ILongBuffer.h"
#include "como.io.IShortBuffer.h"
#include <como/io/ByteBuffer.h>
#include <como/io/ByteBufferFactory.h>
#include <como/io/ByteOrder.h>
#include <comosp.h>
#include <gtest/gtest.h>

#include <string.h>

using namespace como;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::io::ByteBufferFactory;
using como::io::ByteOrder;
using como::io::CDirectByteBuffer;
using como::io::E_BUFFER_OVERFLOW_EXCEPTION;
using como::io::E_BUFFER_UNDERFLOW_EXCEPTION;
using como::io::E_READ_ONLY_BUFFER_EXCEPTION;
using como::io::IBuffer;
using como::io::IByteBuffer;
using como::io::IByteOrder;
using como::io::ICharBuffer;
using como::io::IDoubleBuffer;
using como::io::IFloatBuffer;
using como::io::IID_IByteBuffer;
using como::io::IIntegerBuffer;
using como::io::ILongBuffer;
using como::io::IShortBuffer;

/**
 * The memory a direct buffer is made over. The buffer copies nothing and frees
 * nothing, so the block has to outlive it, and it is given back here.
 */
class MemoryBlock
{
public:
    explicit MemoryBlock(
        Integer size)
        : mMemory(::malloc(size < 1 ? 1 : size))
        , mSize(size)
    {
        if (mMemory != nullptr) {
            ::memset(mMemory, 0, size < 1 ? 1 : size);
        }
    }

    ~MemoryBlock()
    {
        ::free(mMemory);
    }

    HANDLE Address() const
    {
        return reinterpret_cast<HANDLE>(mMemory);
    }

    Boolean IsNull() const
    {
        return mMemory == nullptr;
    }

    Byte At(
        Integer index) const
    {
        return ((Byte*)mMemory)[index];
    }

    void Set(
        Integer index,
        Byte b)
    {
        ((Byte*)mMemory)[index] = b;
    }

    Integer GetSize() const
    {
        return mSize;
    }

private:
    void* mMemory;
    Integer mSize;
};

static AutoPtr<IByteBuffer> MakeHeapBuffer(
    Integer capacity)
{
    IByteBuffer* buffer = nullptr;
    // A buffer is made with the factory that the library shows outside itself:
    // it is the face of the class that makes one, and it is the only one of the
    // two that is answered in a release build of the library.
    if (FAILED(ByteBufferFactory::Allocate(capacity, &buffer))) {
        return nullptr;
    }
    return AutoPtr<IByteBuffer>(buffer);
}

static AutoPtr<IByteBuffer> MakeDirectBuffer(
    MemoryBlock& block,
    Boolean readOnly = false)
{
    AutoPtr<IByteBuffer> buffer;
    if (FAILED(CDirectByteBuffer::New(
            block.GetSize(), block.Address(), nullptr, readOnly,
            IID_IByteBuffer, (IInterface**)&buffer))) {
        return nullptr;
    }
    return buffer;
}

/**
 * Every view behaves the same over a buffer the library owns and over one this
 * test owns, so each of these is asked twice, once of each kind. The kind is
 * handed to what is asked: whether there is an array behind the buffer or not
 * is the one thing in which the two do differ.
 */
static void WithEachKindOfBuffer(
    Integer capacity,
    Boolean readOnly,
    const std::function<void(IByteBuffer*, Boolean)>& body)
{
    AutoPtr<IByteBuffer> heap = MakeHeapBuffer(capacity);
    ASSERT_TRUE(heap != nullptr);
    if (readOnly) {
        AutoPtr<IByteBuffer> readOnlyHeap;
        ASSERT_TRUE(SUCCEEDED(heap->AsReadOnlyBuffer(readOnlyHeap)));
        ASSERT_TRUE(readOnlyHeap != nullptr);
        body(readOnlyHeap, false);
    }
    else {
        body(heap, false);
    }

    MemoryBlock block(capacity);
    ASSERT_FALSE(block.IsNull());
    AutoPtr<IByteBuffer> direct = MakeDirectBuffer(block, readOnly);
    ASSERT_TRUE(direct != nullptr);
    body(direct, true);
}

static AutoPtr<IBuffer> AsBuffer(
    IInterface* buffer)
{
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer);
    EXPECT_TRUE(asBuffer != nullptr);
    return asBuffer;
}

static Integer CapacityOf(
    IBuffer* buffer)
{
    Integer capacity = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetCapacity(capacity)));
    return capacity;
}

static Integer PositionOf(
    IBuffer* buffer)
{
    Integer position = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetPosition(position)));
    return position;
}

static Integer LimitOf(
    IBuffer* buffer)
{
    Integer limit = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetLimit(limit)));
    return limit;
}

static Integer RemainingOf(
    IBuffer* buffer)
{
    Integer remaining = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->Remaining(remaining)));
    return remaining;
}

/**
 * A view of every kind, over the same buffer, with the place each of them
 * starts at: the place the buffer itself is at, and as many values as what is
 * left of it holds.
 */
class Views
{
public:
    Views(
        IByteBuffer* buffer)
    {
        EXPECT_TRUE(SUCCEEDED(buffer->AsShortBuffer(mShorts)));
        EXPECT_TRUE(SUCCEEDED(buffer->AsIntegerBuffer(mIntegers)));
        EXPECT_TRUE(SUCCEEDED(buffer->AsLongBuffer(mLongs)));
        EXPECT_TRUE(SUCCEEDED(buffer->AsFloatBuffer(mFloats)));
        EXPECT_TRUE(SUCCEEDED(buffer->AsDoubleBuffer(mDoubles)));
        EXPECT_TRUE(SUCCEEDED(buffer->AsCharBuffer(mChars)));

        mShortBuffer = AsBuffer(mShorts);
        mIntegerBuffer = AsBuffer(mIntegers);
        mLongBuffer = AsBuffer(mLongs);
        mFloatBuffer = AsBuffer(mFloats);
        mDoubleBuffer = AsBuffer(mDoubles);
        mCharBuffer = AsBuffer(mChars);
    }

    void ExpectCapacitiesOf(
        Integer remaining) const
    {
        EXPECT_EQ(remaining / 2, CapacityOf(mShortBuffer));
        EXPECT_EQ(remaining / 4, CapacityOf(mIntegerBuffer));
        EXPECT_EQ(remaining / 8, CapacityOf(mLongBuffer));
        EXPECT_EQ(remaining / 4, CapacityOf(mFloatBuffer));
        EXPECT_EQ(remaining / 8, CapacityOf(mDoubleBuffer));
        // A Char is four bytes wide, so what is left of the buffer holds a
        // quarter as many of them as it does bytes.
        EXPECT_EQ(remaining / 4, CapacityOf(mCharBuffer));
    }

    void ExpectAllStartAtTheBeginning() const
    {
        EXPECT_EQ(0, PositionOf(mShortBuffer));
        EXPECT_EQ(0, PositionOf(mIntegerBuffer));
        EXPECT_EQ(0, PositionOf(mLongBuffer));
        EXPECT_EQ(0, PositionOf(mFloatBuffer));
        EXPECT_EQ(0, PositionOf(mDoubleBuffer));
        EXPECT_EQ(0, PositionOf(mCharBuffer));

        EXPECT_EQ(CapacityOf(mShortBuffer), LimitOf(mShortBuffer));
        EXPECT_EQ(CapacityOf(mIntegerBuffer), LimitOf(mIntegerBuffer));
        EXPECT_EQ(CapacityOf(mLongBuffer), LimitOf(mLongBuffer));
        EXPECT_EQ(CapacityOf(mFloatBuffer), LimitOf(mFloatBuffer));
        EXPECT_EQ(CapacityOf(mDoubleBuffer), LimitOf(mDoubleBuffer));
        EXPECT_EQ(CapacityOf(mCharBuffer), LimitOf(mCharBuffer));
    }

    AutoPtr<IShortBuffer> mShorts;
    AutoPtr<IIntegerBuffer> mIntegers;
    AutoPtr<ILongBuffer> mLongs;
    AutoPtr<IFloatBuffer> mFloats;
    AutoPtr<IDoubleBuffer> mDoubles;
    AutoPtr<ICharBuffer> mChars;

    AutoPtr<IBuffer> mShortBuffer;
    AutoPtr<IBuffer> mIntegerBuffer;
    AutoPtr<IBuffer> mLongBuffer;
    AutoPtr<IBuffer> mFloatBuffer;
    AutoPtr<IBuffer> mDoubleBuffer;
    AutoPtr<IBuffer> mCharBuffer;
};

/**
 * A view is cut out of what is left of the buffer at the moment it is made:
 * as many values as what is left holds, and no more.
 */
TEST(ByteBufferViews, AViewIsAsWideAsWhatIsLeftInTheBuffer)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(24, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
        ASSERT_TRUE(asBuffer != nullptr);
        ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(8)));

        Views views(buffer);
        views.ExpectCapacitiesOf(16);
        views.ExpectAllStartAtTheBeginning();

        // Making a view does not move the buffer it is made of.
        EXPECT_EQ(8, PositionOf(asBuffer));
        EXPECT_EQ(24, LimitOf(asBuffer));
        EXPECT_EQ(24, CapacityOf(asBuffer));

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * The limit is what a view is cut to, not the capacity: narrowing the buffer
 * afterwards leaves the view as wide as it was made.
 */
TEST(ByteBufferViews, AViewIsCutFromWhatIsLeftWhenItIsMade)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(16, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
        ASSERT_TRUE(asBuffer != nullptr);
        ASSERT_TRUE(SUCCEEDED(asBuffer->SetPosition(4)));
        ASSERT_TRUE(SUCCEEDED(asBuffer->SetLimit(12)));

        Views views(buffer);
        views.ExpectCapacitiesOf(8);

        // Cut out of what was left, it does not follow the buffer about.
        ASSERT_TRUE(SUCCEEDED(asBuffer->SetLimit(16)));
        EXPECT_EQ(4, CapacityOf(views.mShortBuffer));

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * A view is a way of looking at the bytes, not a copy of them: what is put in
 * through the view is in the buffer, in the order of the buffer.
 */
TEST(ByteBufferViews, WhatGoesInThroughTheViewIsInTheBuffer)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(8, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        AutoPtr<IShortBuffer> shorts;
        ASSERT_TRUE(SUCCEEDED(buffer->AsShortBuffer(shorts)));
        ASSERT_TRUE(SUCCEEDED(shorts->Put(1, (Short)0x0102)));

        // Big endian is the order a new buffer has, so the high byte is first.
        Byte b = 0;
        ASSERT_TRUE(SUCCEEDED(buffer->Get(2, b)));
        EXPECT_EQ(0x01, (Integer)(b & 0xff));
        ASSERT_TRUE(SUCCEEDED(buffer->Get(3, b)));
        EXPECT_EQ(0x02, (Integer)(b & 0xff));

        // And what is put in the buffer is what is read out of the view.
        ASSERT_TRUE(SUCCEEDED(buffer->Put(4, (Byte)0x03)));
        ASSERT_TRUE(SUCCEEDED(buffer->Put(5, (Byte)0x04)));
        Short s = 0;
        ASSERT_TRUE(SUCCEEDED(shorts->Get(2, s)));
        EXPECT_EQ(0x0304, (Integer)s);

        // Writing through the view does not move the buffer, nor does reading.
        EXPECT_EQ(0, PositionOf(AsBuffer(buffer)));

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * What a view holds is what it stops at: reading past the end of it asks for
 * bytes that are not there, and writing past it would put them nowhere.
 */
TEST(ByteBufferViews, AViewStopsWhereItEnds)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(8, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        AutoPtr<IShortBuffer> shorts;
        ASSERT_TRUE(SUCCEEDED(buffer->AsShortBuffer(shorts)));
        AutoPtr<IBuffer> shortBuffer = AsBuffer(shorts);
        ASSERT_EQ(4, CapacityOf(shortBuffer));

        ASSERT_TRUE(SUCCEEDED(shorts->Put((Short)1)));
        ASSERT_TRUE(SUCCEEDED(shorts->Put((Short)2)));
        ASSERT_TRUE(SUCCEEDED(shorts->Put((Short)3)));
        ASSERT_TRUE(SUCCEEDED(shorts->Put((Short)4)));
        EXPECT_EQ(4, PositionOf(shortBuffer));
        EXPECT_NE(NOERROR, shorts->Put((Short)5));
        EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, shorts->Put((Short)5));

        // Back to the beginning, and everything that was written comes out.
        ASSERT_TRUE(SUCCEEDED(shortBuffer->Rewind()));
        Short s = 0;
        ASSERT_TRUE(SUCCEEDED(shorts->Get(s)));
        EXPECT_EQ(1, (Integer)s);
        ASSERT_TRUE(SUCCEEDED(shorts->Get(s)));
        EXPECT_EQ(2, (Integer)s);
        ASSERT_TRUE(SUCCEEDED(shorts->Get(s)));
        EXPECT_EQ(3, (Integer)s);
        ASSERT_TRUE(SUCCEEDED(shorts->Get(s)));
        EXPECT_EQ(4, (Integer)s);

        EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, shorts->Get(s));

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * A place that is not in the view is not written in and not read out of, not
 * the one before the first, not the one at the end, not the one past it.
 */
TEST(ByteBufferViews, AnIndexOutsideTheViewIsRefused)
{
    static const Integer OUTSIDE[] = { -1, 4, 5 };

    Integer kinds = 0;
    WithEachKindOfBuffer(8, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        AutoPtr<IShortBuffer> shorts;
        ASSERT_TRUE(SUCCEEDED(buffer->AsShortBuffer(shorts)));

        Short s = 0;
        for (Integer i = 0;  i < (Integer)(sizeof(OUTSIDE) / sizeof(OUTSIDE[0]));  i++) {
            EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, shorts->Put(OUTSIDE[i], (Short)7))
                    << OUTSIDE[i];
            EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, shorts->Get(OUTSIDE[i], s))
                    << OUTSIDE[i];
        }

        // The last place in it is in it, and the one before the first too.
        EXPECT_EQ(NOERROR, shorts->Put(3, (Short)7));
        EXPECT_EQ(NOERROR, shorts->Put(0, (Short)8));
        EXPECT_EQ(NOERROR, shorts->Get(3, s));
        EXPECT_EQ(7, (Integer)s);

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * A run of values is taken out of the view as a whole, and the run asked for
 * has to be one there is room for, both in the view and in what it is read
 * into.
 */
TEST(ByteBufferViews, ARunOfValuesThatDoesNotFitIsRefused)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(8, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        AutoPtr<IShortBuffer> shorts;
        ASSERT_TRUE(SUCCEEDED(buffer->AsShortBuffer(shorts)));

        Array<Short> four(4);

        // Filled as far as it goes, and no further.
        ASSERT_TRUE(SUCCEEDED(shorts->Put(four)));
        EXPECT_EQ(4, PositionOf(AsBuffer(shorts)));

        Array<Short> one(1);
        EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, shorts->Put(one));

        // What is asked out of it has to be in it, and so does what is asked
        // about the array it goes into.
        ASSERT_TRUE(SUCCEEDED(AsBuffer(shorts)->Rewind()));
        EXPECT_EQ(NOERROR, shorts->Get(four));

        ASSERT_TRUE(SUCCEEDED(AsBuffer(shorts)->Rewind()));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, shorts->Get(four, 0, 5));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, shorts->Get(four, -1, 2));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, shorts->Get(four, 3, 2));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, shorts->Get(four, 0, -1));

        // Nothing of it is taken out when the run is refused: the view is
        // still at the beginning.
        EXPECT_EQ(0, PositionOf(AsBuffer(shorts)));

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * A view is not a way around a buffer that will not be written in: what is
 * refused of the buffer is refused of every view of it.
 */
TEST(ByteBufferViews, AViewOfAReadOnlyBufferRefusesWriting)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(8, true, [&](IByteBuffer* buffer, Boolean isDirect) {
        Views views(buffer);

        EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, views.mShorts->Put((Short)1));
        EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, views.mShorts->Put(0, (Short)1));
        EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, views.mIntegers->Put(1));
        EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, views.mLongs->Put(1LL));
        EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, views.mFloats->Put(1.0f));
        EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, views.mDoubles->Put(1.0));
        EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, views.mChars->Put((Char)1));

        // A view of a buffer that will not be written in is one that will not
        // be written in either.
        AutoPtr<IShortBuffer> readOnlyView;
        ASSERT_TRUE(SUCCEEDED(views.mShorts->AsReadOnlyBuffer(readOnlyView)));
        EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, readOnlyView->Put((Short)1));

        // Reading is not writing, and is answered with what is in the bytes.
        Short s = -1;
        EXPECT_EQ(NOERROR, views.mShorts->Get(0, s));
        EXPECT_EQ(0, (Integer)s);

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * What is left of the buffer that does not make a whole value is left alone:
 * a view of it is not made wider by the remainder.
 */
TEST(ByteBufferViews, WhatDoesNotMakeAWholeValueIsLeftAlone)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(5, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        for (Integer i = 0;  i < 5;  i++) {
            ASSERT_TRUE(SUCCEEDED(buffer->Put(i, (Byte)0xAA)));
        }

        AutoPtr<IShortBuffer> shorts;
        ASSERT_TRUE(SUCCEEDED(buffer->AsShortBuffer(shorts)));
        AutoPtr<IBuffer> shortBuffer = AsBuffer(shorts);

        // Five bytes hold two shorts, and the fifth is not one of them.
        EXPECT_EQ(2, CapacityOf(shortBuffer));
        ASSERT_TRUE(SUCCEEDED(shorts->Put(0, (Short)0x0102)));
        ASSERT_TRUE(SUCCEEDED(shorts->Put(1, (Short)0x0304)));

        Byte b = 0;
        ASSERT_TRUE(SUCCEEDED(buffer->Get(4, b)));
        EXPECT_EQ(0xAA, (Integer)(b & 0xff));

        // Nor is the buffer moved by any of it: what was written was written
        // into places, and the place the buffer is at is where it was.
        EXPECT_EQ(5, RemainingOf(AsBuffer(buffer)));
        EXPECT_EQ(0, PositionOf(AsBuffer(buffer)));

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * The order of the buffer is the order of its views: it is asked of one and
 * answered by the other.
 */
TEST(ByteBufferViews, TheViewAndTheBufferAgreeOnTheOrder)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(4, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        AutoPtr<IByteOrder> bigEndian = ByteOrder::GetBIG_ENDIAN();
        AutoPtr<IByteOrder> littleEndian = ByteOrder::GetLITTLE_ENDIAN();
        ASSERT_TRUE(bigEndian != nullptr);
        ASSERT_TRUE(littleEndian != nullptr);

        AutoPtr<IByteOrder> order;
        ASSERT_TRUE(SUCCEEDED(buffer->GetOrder(order)));
        AutoPtr<IShortBuffer> shorts;
        ASSERT_TRUE(SUCCEEDED(buffer->AsShortBuffer(shorts)));
        AutoPtr<IByteOrder> viewOrder;
        ASSERT_TRUE(SUCCEEDED(shorts->GetOrder(viewOrder)));

        // The same one, whichever of them is asked: what the buffer says is
        // what the view made of it says.
        String asText, viewAsText;
        ASSERT_TRUE(SUCCEEDED(order->ToString(asText)));
        ASSERT_TRUE(SUCCEEDED(viewOrder->ToString(viewAsText)));
        EXPECT_STREQ(asText.string(), viewAsText.string());

        // A view keeps the order the buffer had when it was made: asked the
        // other way about first, the view made after that writes that way.
        ASSERT_TRUE(SUCCEEDED(buffer->SetOrder(littleEndian)));
        AutoPtr<IShortBuffer> littleView;
        ASSERT_TRUE(SUCCEEDED(buffer->AsShortBuffer(littleView)));
        ASSERT_TRUE(SUCCEEDED(littleView->Put(0, (Short)0x0102)));
        Byte b = 0;
        ASSERT_TRUE(SUCCEEDED(buffer->Get(0, b)));
        EXPECT_EQ(0x02, (Integer)(b & 0xff));
        ASSERT_TRUE(SUCCEEDED(buffer->Get(1, b)));
        EXPECT_EQ(0x01, (Integer)(b & 0xff));

        // And the one made while the buffer was asked to write as it does at
        // first still writes that way, whatever is asked of the buffer after.
        ASSERT_TRUE(SUCCEEDED(buffer->SetOrder(bigEndian)));
        ASSERT_TRUE(SUCCEEDED(shorts->Put(1, (Short)0x0102)));
        ASSERT_TRUE(SUCCEEDED(buffer->Get(2, b)));
        EXPECT_EQ(0x01, (Integer)(b & 0xff));
        ASSERT_TRUE(SUCCEEDED(buffer->Get(3, b)));
        EXPECT_EQ(0x02, (Integer)(b & 0xff));

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * A buffer that holds nothing gives a view that holds nothing, and there is no
 * reading or writing in a view of nothing.
 */
TEST(ByteBufferViews, AViewOfNothingHoldsNothing)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(0, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        Views views(buffer);
        views.ExpectCapacitiesOf(0);
        views.ExpectAllStartAtTheBeginning();

        Short s = 0;
        EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, views.mShorts->Put((Short)1));
        EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, views.mShorts->Get(s));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, views.mShorts->Get(0, s));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, views.mShorts->Put(0, (Short)1));

        Integer i = 0;
        EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, views.mIntegers->Get(i));
        Long l = 0;
        EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, views.mLongs->Get(l));
        Float f = 0.0f;
        EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, views.mFloats->Get(f));
        Double d = 0.0;
        EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, views.mDoubles->Get(d));
        Char c = 0;
        EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, views.mChars->Get(c));

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * A view is not an array of its own: what is behind it is the buffer, and the
 * buffer does not hand its array out through a view of it, whether there is
 * one behind it or not.
 */
TEST(ByteBufferViews, AViewIsNotBackedByAnArrayOfItsOwn)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(8, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        AutoPtr<IShortBuffer> shorts;
        ASSERT_TRUE(SUCCEEDED(buffer->AsShortBuffer(shorts)));

        Boolean hasArray = true;
        ASSERT_TRUE(SUCCEEDED(shorts->HasArray(hasArray)));
        EXPECT_FALSE(hasArray) << (isDirect ? "direct" : "heap");

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * A slice of a view starts where the view is, and a duplicate of it looks at
 * the same values from its own place.
 */
TEST(ByteBufferViews, ASliceAndADuplicateOfAView)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(16, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        AutoPtr<IShortBuffer> shorts;
        ASSERT_TRUE(SUCCEEDED(buffer->AsShortBuffer(shorts)));
        AutoPtr<IBuffer> shortBuffer = AsBuffer(shorts);
        ASSERT_EQ(8, CapacityOf(shortBuffer));

        for (Short i = 1;  i <= 8;  i++) {
            ASSERT_TRUE(SUCCEEDED(shorts->Put(i)));
        }
        ASSERT_TRUE(SUCCEEDED(shortBuffer->SetPosition(2)));

        // Sliced where it is: as wide as what is left of it, and starting at
        // the beginning of that.
        AutoPtr<IShortBuffer> slice;
        ASSERT_TRUE(SUCCEEDED(shorts->Slice(slice)));
        AutoPtr<IBuffer> sliceBuffer = AsBuffer(slice);
        EXPECT_EQ(6, CapacityOf(sliceBuffer));
        EXPECT_EQ(0, PositionOf(sliceBuffer));
        Short s = 0;
        ASSERT_TRUE(SUCCEEDED(slice->Get(0, s)));
        EXPECT_EQ(3, (Integer)s);

        // Written in one, it is in the other: they are the same values.
        ASSERT_TRUE(SUCCEEDED(slice->Put(0, (Short)33)));
        ASSERT_TRUE(SUCCEEDED(shorts->Get(2, s)));
        EXPECT_EQ(33, (Integer)s);

        // Duplicated, it is the same view with a place of its own.
        AutoPtr<IShortBuffer> duplicate;
        ASSERT_TRUE(SUCCEEDED(shorts->Duplicate(duplicate)));
        AutoPtr<IBuffer> duplicateBuffer = AsBuffer(duplicate);
        EXPECT_EQ(CapacityOf(shortBuffer), CapacityOf(duplicateBuffer));
        EXPECT_EQ(8, CapacityOf(duplicateBuffer));
        ASSERT_TRUE(SUCCEEDED(shortBuffer->SetPosition(5)));
        EXPECT_EQ(2, PositionOf(duplicateBuffer));
        ASSERT_TRUE(SUCCEEDED(duplicate->Get(1, s)));
        EXPECT_EQ(2, (Integer)s);

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * Compacted, what is left of a view is moved to the front of it, and the view
 * is left where the rest of it can be written.
 */
TEST(ByteBufferViews, ACompactedViewMovesWhatIsLeftForward)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(16, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        AutoPtr<IShortBuffer> shorts;
        ASSERT_TRUE(SUCCEEDED(buffer->AsShortBuffer(shorts)));
        AutoPtr<IBuffer> shortBuffer = AsBuffer(shorts);

        for (Short i = 1;  i <= 6;  i++) {
            ASSERT_TRUE(SUCCEEDED(shorts->Put(i)));
        }
        ASSERT_TRUE(SUCCEEDED(shortBuffer->SetLimit(6)));
        ASSERT_TRUE(SUCCEEDED(shortBuffer->SetPosition(4)));

        ASSERT_TRUE(SUCCEEDED(shorts->Compact()));

        // What had not been read out of it is at the front, and the view is
        // left right after it, with the whole of it to write into.
        EXPECT_EQ(2, PositionOf(shortBuffer));
        EXPECT_EQ(8, LimitOf(shortBuffer));
        Short s = 0;
        ASSERT_TRUE(SUCCEEDED(shorts->Get(0, s)));
        EXPECT_EQ(5, (Integer)s);
        ASSERT_TRUE(SUCCEEDED(shorts->Get(1, s)));
        EXPECT_EQ(6, (Integer)s);

        ASSERT_TRUE(SUCCEEDED(shorts->Put((Short)7)));
        ASSERT_TRUE(SUCCEEDED(shorts->Get(2, s)));
        EXPECT_EQ(7, (Integer)s);

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * A view of every kind gives back what was put in it, whichever of them it is
 * put in through.
 */
TEST(ByteBufferViews, EveryKindOfViewGivesBackWhatWasPutInIt)
{
    Integer kinds = 0;
    WithEachKindOfBuffer(32, false, [&](IByteBuffer* buffer, Boolean isDirect) {
        Views views(buffer);

        Short s = 0;
        ASSERT_TRUE(SUCCEEDED(views.mShorts->Put((Short)-257)));
        ASSERT_TRUE(SUCCEEDED(AsBuffer(views.mShorts)->Flip()));
        ASSERT_TRUE(SUCCEEDED(views.mShorts->Get(s)));
        EXPECT_EQ(-257, (Integer)s);

        Integer i = 0;
        ASSERT_TRUE(SUCCEEDED(views.mIntegers->Put(0x01020304)));
        ASSERT_TRUE(SUCCEEDED(AsBuffer(views.mIntegers)->Flip()));
        ASSERT_TRUE(SUCCEEDED(views.mIntegers->Get(i)));
        EXPECT_EQ(0x01020304, i);

        Long l = 0;
        ASSERT_TRUE(SUCCEEDED(views.mLongs->Put(0x0102030405060708LL)));
        ASSERT_TRUE(SUCCEEDED(AsBuffer(views.mLongs)->Flip()));
        ASSERT_TRUE(SUCCEEDED(views.mLongs->Get(l)));
        EXPECT_EQ(0x0102030405060708LL, l);

        Float f = 0.0f;
        ASSERT_TRUE(SUCCEEDED(views.mFloats->Put(1.5f)));
        ASSERT_TRUE(SUCCEEDED(AsBuffer(views.mFloats)->Flip()));
        ASSERT_TRUE(SUCCEEDED(views.mFloats->Get(f)));
        EXPECT_FLOAT_EQ(1.5f, f);

        Double d = 0.0;
        ASSERT_TRUE(SUCCEEDED(views.mDoubles->Put(1.0 / 3.0)));
        ASSERT_TRUE(SUCCEEDED(AsBuffer(views.mDoubles)->Flip()));
        ASSERT_TRUE(SUCCEEDED(views.mDoubles->Get(d)));
        EXPECT_DOUBLE_EQ(1.0 / 3.0, d);

        Char c = 0;
        ASSERT_TRUE(SUCCEEDED(views.mChars->Put((Char)0x4E2D)));
        ASSERT_TRUE(SUCCEEDED(AsBuffer(views.mChars)->Flip()));
        ASSERT_TRUE(SUCCEEDED(views.mChars->Get(c)));
        EXPECT_EQ(0x4E2D, (Integer)c);

        kinds++;
    });
    EXPECT_EQ(2, kinds);
}

/**
 * A view is not filled out of itself: what is asked of it has to be somewhere
 * else.
 */
TEST(ByteBufferViews, AViewIsNotFilledOutOfItself)
{
    // A view is not filled out of itself: what is asked of it has to be
    // somewhere else.
    AutoPtr<IByteBuffer> from = MakeHeapBuffer(8);
    AutoPtr<IByteBuffer> to = MakeHeapBuffer(8);
    ASSERT_TRUE(from != nullptr);
    ASSERT_TRUE(to != nullptr);

    AutoPtr<IShortBuffer> source;
    AutoPtr<IShortBuffer> destination;
    ASSERT_TRUE(SUCCEEDED(from->AsShortBuffer(source)));
    ASSERT_TRUE(SUCCEEDED(to->AsShortBuffer(destination)));

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, source->Put(source));

    ASSERT_TRUE(SUCCEEDED(source->Put((Short)11)));
    ASSERT_TRUE(SUCCEEDED(source->Put((Short)22)));
    ASSERT_TRUE(SUCCEEDED(AsBuffer(source)->Flip()));

    ASSERT_TRUE(SUCCEEDED(destination->Put(source)));

    // What is read out of the one is not in it any more, and is in the other:
    // written into it, the view is left right after what was written.
    EXPECT_EQ(0, RemainingOf(AsBuffer(source)));
    EXPECT_EQ(2, PositionOf(AsBuffer(destination)));

    Short s = 0;
    ASSERT_TRUE(SUCCEEDED(destination->Get(0, s)));
    EXPECT_EQ(11, (Integer)s);
    ASSERT_TRUE(SUCCEEDED(destination->Get(1, s)));
    EXPECT_EQ(22, (Integer)s);

    // There is only so much room in the one it goes into: two values do not
    // go into a view that holds one, and are not taken out of the other.
    AutoPtr<IByteBuffer> narrow = MakeHeapBuffer(2);
    ASSERT_TRUE(narrow != nullptr);
    AutoPtr<IShortBuffer> narrowView;
    ASSERT_TRUE(SUCCEEDED(narrow->AsShortBuffer(narrowView)));
    ASSERT_TRUE(SUCCEEDED(AsBuffer(source)->Rewind()));
    EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, narrowView->Put(source));
    EXPECT_EQ(2, RemainingOf(AsBuffer(source)));

    // One value does go in, and only that one is taken out of the other.
    ASSERT_TRUE(SUCCEEDED(AsBuffer(source)->SetLimit(PositionOf(AsBuffer(source)) + 1)));
    EXPECT_EQ(NOERROR, narrowView->Put(source));
    EXPECT_EQ(0, RemainingOf(AsBuffer(source)));

    Short got = 0;
    ASSERT_TRUE(SUCCEEDED(AsBuffer(narrowView)->Flip()));
    ASSERT_TRUE(SUCCEEDED(narrowView->Get(got)));
    EXPECT_EQ(11, (Integer)got);
    EXPECT_EQ(0, RemainingOf(AsBuffer(narrowView)));
}




TEST(ByteBufferViews, ACharTakesFourBytesHereBecauseACharIsACodePoint)
{
    // java.util.ByteBuffer takes two bytes for a char, a UTF-16 unit; a Char
    // here is a whole code point, so it takes four - the same four the char
    // buffers count when one of these is seen as a CharBuffer.
    AutoPtr<IByteBuffer> buffer;
    ASSERT_EQ(NOERROR, como::io::ByteBuffer::Allocate(4, (IByteBuffer**)&buffer));
    ASSERT_EQ(NOERROR, buffer->PutInteger(1));
    ASSERT_EQ(NOERROR, IBuffer::Probe(buffer.Get())->Flip());

    Char one = 0;
    EXPECT_EQ(NOERROR, buffer->GetChar(one));
    EXPECT_EQ(1, (Integer)one);

    Integer left = -1;
    EXPECT_EQ(NOERROR, IBuffer::Probe(buffer.Get())->Remaining(left));
    EXPECT_EQ(0, left);
}

//---- What java answers to a scripted run over a byte buffer ----

using como::io::ByteBuffer;
using como::io::E_INVALID_MARK_EXCEPTION;

/** The name java gives to what a call was refused with. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::io::E_BUFFER_UNDERFLOW_EXCEPTION) {
        return String("BufferUnderflowException");
    }
    if (ec == como::io::E_BUFFER_OVERFLOW_EXCEPTION) {
        return String("BufferOverflowException");
    }
    if (ec == como::io::E_INVALID_MARK_EXCEPTION) {
        return String("InvalidMarkException");
    }
    if (ec == como::io::E_READ_ONLY_BUFFER_EXCEPTION) {
        return String("ReadOnlyBufferException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    return String::Format("%d", ec);
}

static void AppendAnswer(
    /* [in, out] */ String& out,
    /* [in] */ const String& answer)
{
    if (out.GetLength() > 0) {
        out += String("|");
    }
    out += answer;
}

static void AppendDone(
    /* [in, out] */ String& out)
{
    AppendAnswer(out, String("-"));
}

static void AppendNumber(
    /* [in, out] */ String& out,
    /* [in] */ Long value)
{
    AppendAnswer(out, String::Format("%lld", value));
}

static void AppendOutcome(
    /* [in, out] */ String& out,
    /* [in] */ ECode ec)
{
    AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec) : String("-"));
}

/**
 * One scripted run over a byte buffer, answered the way the java probe answers
 * it.
 */
static String AskOfAByteBuffer(
    /* [in] */ const char* row)
{
    AutoPtr<IByteBuffer> buffer;
    AutoPtr<IByteBuffer> made;
    String out;

    String all(row);
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        Integer colon = step.IndexOf(":");
        String op = (colon < 0) ? step : step.Substring(0, colon);
        String rest = (colon < 0) ? String("")
                                  : step.Substring(colon + 1, step.GetLength());

        if (op.Equals("al")) {
            buffer = nullptr;
            made = nullptr;
            ECode ec = ByteBuffer::Allocate(atoi(rest.string()), (IByteBuffer**)&buffer);
            AppendOutcome(out, ec);
            continue;
        }
        if (op.Equals("b0")) {
            buffer = made;
            AppendDone(out);
            continue;
        }

        if (nullptr == buffer.Get()) {
            AppendAnswer(out, String("!NullPointerException"));
            continue;
        }
        AutoPtr<IBuffer> asBuffer = IBuffer::Probe(buffer.Get());

        if (op.Equals("p")) {
            AppendOutcome(out, buffer->Put((Byte)atoi(rest.string())));
        }
        else if (op.Equals("pi")) {
            AppendOutcome(out, buffer->PutInteger(atoi(rest.string())));
        }
        else if (op.Equals("pl")) {
            AppendOutcome(out, buffer->PutLong((Long)atoll(rest.string())));
        }
        else if (op.Equals("ps")) {
            AppendOutcome(out, buffer->PutShort((Short)atoi(rest.string())));
        }
        else if (op.Equals("pc")) {
            AppendOutcome(out, buffer->PutChar((Char)atoi(rest.string())));
        }
        else if (op.Equals("g")) {
            Byte one = 0;
            ECode ec = buffer->Get(one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", (Integer)one));
        }
        else if (op.Equals("gi")) {
            Integer one = 0;
            ECode ec = buffer->GetInteger(one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", one));
        }
        else if (op.Equals("gl")) {
            Long one = 0;
            ECode ec = buffer->GetLong(one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%lld", one));
        }
        else if (op.Equals("gs")) {
            Short one = 0;
            ECode ec = buffer->GetShort(one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", (Integer)one));
        }
        else if (op.Equals("gc")) {
            Char one = 0;
            ECode ec = buffer->GetChar(one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", (Integer)one));
        }
        else if (op.Equals("pos")) {
            if (rest.GetLength() == 0) {
                Integer at = -1;
                ECode ec = asBuffer->GetPosition(at);
                AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                             : String::Format("%d", at));
            }
            else {
                AppendOutcome(out, asBuffer->SetPosition(atoi(rest.string())));
            }
        }
        else if (op.Equals("lim")) {
            if (rest.GetLength() == 0) {
                Integer at = -1;
                ECode ec = asBuffer->GetLimit(at);
                AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                             : String::Format("%d", at));
            }
            else {
                AppendOutcome(out, asBuffer->SetLimit(atoi(rest.string())));
            }
        }
        else if (op.Equals("cap")) {
            Integer size = -1;
            ECode ec = asBuffer->GetCapacity(size);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", size));
        }
        else if (op.Equals("rem")) {
            Integer size = -1;
            ECode ec = asBuffer->Remaining(size);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", size));
        }
        else if (op.Equals("hr")) {
            Boolean more = false;
            ECode ec = asBuffer->HasRemaining(more);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : (more ? String("true") : String("false")));
        }
        else if (op.Equals("fl")) {
            AppendOutcome(out, asBuffer->Flip());
        }
        else if (op.Equals("rw")) {
            AppendOutcome(out, asBuffer->Rewind());
        }
        else if (op.Equals("cl")) {
            AppendOutcome(out, asBuffer->Clear());
        }
        else if (op.Equals("mk")) {
            AppendOutcome(out, asBuffer->Mark());
        }
        else if (op.Equals("rs")) {
            AppendOutcome(out, asBuffer->Reset());
        }
        else if (op.Equals("cp")) {
            AppendOutcome(out, buffer->Compact());
        }
        else if (op.Equals("dp") || op.Equals("ro")) {
            AutoPtr<IByteBuffer> next;
            ECode ec = op.Equals("dp") ? buffer->Duplicate(next)
                                       : buffer->AsReadOnlyBuffer(next);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                made = buffer;
                buffer = next;
                AppendDone(out);
            }
        }
        else {
            AppendAnswer(out, String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfAByteBuffer {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfAByteBuffer JAVA_ANSWERED_OF_A_BYTE_BUFFER[] = {
    { "al:4;cap;pos;lim;rem;hr;fl;pos;lim;rem;hr", "-|4|0|4|4|true|-|0|0|0|false" },
    { "al:4;p:65;p:66;pos;fl;pos;lim;rem;g;g;g", "-|-|-|2|-|0|2|2|65|66|!BufferUnderflowException" },
    { "al:4;pi:16909060;fl;gi", "-|-|-|16909060" },
    { "al:4;pi:1;fl;gs", "-|-|-|0" },
    { "al:8;pl:4294967296;fl;gi;gi", "-|-|-|1|0" },
    { "al:4;mk;pos:2;pos;rs;pos", "-|-|-|2|-|0" },
    { "al:4;rs", "-|!InvalidMarkException" },
    { "al:2;lim:1;p:1;p:2", "-|-|-|!BufferOverflowException" },
    { "al:2;fl;g", "-|-|!BufferUnderflowException" },
    { "al:4;p:1;p:2;fl;g;rem;pos", "-|-|-|-|1|1|1" },
    { "al:4;p:1;p:2;p:3;p:4;rw;pos;p:9;fl;g", "-|-|-|-|-|-|0|-|-|9" },
    { "al:4;p:1;p:2;p:3;fl;g;cp;pos;lim;rem;p:4;fl;g;g", "-|-|-|-|-|1|-|2|4|2|-|-|2|3" },
    { "al:4;p:1;dp;pos;lim;p:2;b0;fl;g;g", "-|-|-|1|4|-|-|-|1|!BufferUnderflowException" },
    { "al:4;p:1;dp;cl;fl;g;b0;fl;g", "-|-|-|-|-|!BufferUnderflowException|-|-|1" },
    { "al:4;p:1;p:2;fl;ro;g;pos;lim;cap;p:9", "-|-|-|-|-|1|1|2|4|!ReadOnlyBufferException" },
    { "al:4;pos:5", "-|!IllegalArgumentException" },
    { "al:4;lim:5", "-|!IllegalArgumentException" },
    { "al:4;lim:-1", "-|!IllegalArgumentException" },
    { "al:0;cap;lim;rem;hr;fl;pos", "-|0|0|0|false|-|0" },
    { "al:4;pc:65;fl;gc;rem", "-|-|-|65|0" },
    { "al:8;pi:1;pi:2;fl;gi;gi", "-|-|-|-|1|2" },
    { "al:2;ps:1;fl;gs", "-|-|-|1" },
    { "al:10;pos:3;lim:7;rem;cap;pos;lim", "-|-|-|4|10|3|7" },
    { "al:4;p:1;p:2;p:3;fl;g;g;rem;pos;lim", "-|-|-|-|-|1|2|1|2|3" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_A_BYTE_BUFFER \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_BYTE_BUFFER) / \
               sizeof(JAVA_ANSWERED_OF_A_BYTE_BUFFER[0])))

TEST(ByteBufferViews, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_A_BYTE_BUFFER;  i++) {
        String got = AskOfAByteBuffer(JAVA_ANSWERED_OF_A_BYTE_BUFFER[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_BYTE_BUFFER[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_BYTE_BUFFER[i].spec;
    }
}



//---- What java answers to a scripted run over a typed view ----

using como::io::ICharBuffer;
using como::io::IIntegerBuffer;
using como::io::ILongBuffer;
using como::io::IShortBuffer;

/**
 * One scripted run over a typed view of a byte buffer, answered the way the
 * java probe answers it.
 */
static String AskOfATypedView(
    /* [in] */ const char* row)
{
    AutoPtr<IByteBuffer> bytes;
    AutoPtr<IIntegerBuffer> ints;
    AutoPtr<IShortBuffer> shorts;
    AutoPtr<ILongBuffer> longs;
    AutoPtr<ICharBuffer> chars;
    Integer kind = (Integer)'b';
    String out;

    auto current = [&]() -> AutoPtr<IBuffer> {
        switch (kind) {
            case 'i': {
                return IBuffer::Probe(ints.Get());
            }
            case 's': {
                return IBuffer::Probe(shorts.Get());
            }
            case 'l': {
                return IBuffer::Probe(longs.Get());
            }
            case 'c': {
                return IBuffer::Probe(chars.Get());
            }
            default: {
                return IBuffer::Probe(bytes.Get());
            }
        }
    };

    String all(row);
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        Integer colon = step.IndexOf(":");
        String op = (colon < 0) ? step : step.Substring(0, colon);
        String rest = (colon < 0) ? String("")
                                  : step.Substring(colon + 1, step.GetLength());

        if (op.Equals("al")) {
            bytes = nullptr;
            ECode ec = ByteBuffer::Allocate(atoi(rest.string()), (IByteBuffer**)&bytes);
            ints = nullptr;
            shorts = nullptr;
            longs = nullptr;
            chars = nullptr;
            kind = (Integer)'b';
            AppendOutcome(out, ec);
            continue;
        }
        if (op.Equals("b0")) {
            kind = (Integer)'b';
            AppendDone(out);
            continue;
        }

        if (nullptr == bytes.Get()) {
            AppendAnswer(out, String("!NullPointerException"));
            continue;
        }

        if (op.Equals("vi") || op.Equals("vs") || op.Equals("vl") || op.Equals("vc")) {
            ECode ec = NOERROR;
            if (op.Equals("vi")) {
                ec = bytes->AsIntegerBuffer(ints);
                kind = (Integer)'i';
            }
            else if (op.Equals("vs")) {
                ec = bytes->AsShortBuffer(shorts);
                kind = (Integer)'s';
            }
            else if (op.Equals("vl")) {
                ec = bytes->AsLongBuffer(longs);
                kind = (Integer)'l';
            }
            else {
                ec = bytes->AsCharBuffer(chars);
                kind = (Integer)'c';
            }
            AppendOutcome(out, ec);
            continue;
        }
        if (op.Equals("ro")) {
            ECode ec = NOERROR;
            if (kind == (Integer)'b') {
                AutoPtr<IByteBuffer> copy;
                ec = bytes->AsReadOnlyBuffer(copy);
                if (SUCCEEDED(ec)) {
                    bytes = copy;
                }
            }
            else if (kind == (Integer)'i') {
                AutoPtr<IIntegerBuffer> copy;
                ec = ints->AsReadOnlyBuffer(copy);
                if (SUCCEEDED(ec)) {
                    ints = copy;
                }
            }
            else if (kind == (Integer)'s') {
                AutoPtr<IShortBuffer> copy;
                ec = shorts->AsReadOnlyBuffer(copy);
                if (SUCCEEDED(ec)) {
                    shorts = copy;
                }
            }
            else if (kind == (Integer)'l') {
                AutoPtr<ILongBuffer> copy;
                ec = longs->AsReadOnlyBuffer(copy);
                if (SUCCEEDED(ec)) {
                    longs = copy;
                }
            }
            else {
                AutoPtr<ICharBuffer> copy;
                ec = chars->AsReadOnlyBuffer(copy);
                if (SUCCEEDED(ec)) {
                    chars = copy;
                }
            }
            AppendOutcome(out, ec);
            continue;
        }

        if (op.Equals("pv")) {
            ECode ec = NOERROR;
            if (kind == (Integer)'b') {
                ec = bytes->Put((Byte)atoi(rest.string()));
            }
            else if (kind == (Integer)'i') {
                ec = ints->Put(atoi(rest.string()));
            }
            else if (kind == (Integer)'s') {
                ec = shorts->Put((Short)atoi(rest.string()));
            }
            else if (kind == (Integer)'l') {
                ec = longs->Put((Long)atoll(rest.string()));
            }
            else {
                ec = chars->Put((Char)atoi(rest.string()));
            }
            AppendOutcome(out, ec);
        }
        else if (op.Equals("gv")) {
            ECode ec = NOERROR;
            String answer;
            if (kind == (Integer)'b') {
                Byte one = 0;
                ec = bytes->Get(one);
                answer = String::Format("%d", (Integer)one);
            }
            else if (kind == (Integer)'i') {
                Integer one = 0;
                ec = ints->Get(one);
                answer = String::Format("%d", one);
            }
            else if (kind == (Integer)'s') {
                Short one = 0;
                ec = shorts->Get(one);
                answer = String::Format("%d", (Integer)one);
            }
            else if (kind == (Integer)'l') {
                Long one = 0;
                ec = longs->Get(one);
                answer = String::Format("%lld", one);
            }
            else {
                Char one = 0;
                ec = chars->Get(one);
                answer = String::Format("%d", (Integer)one);
            }
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec) : answer);
        }
        else if (op.Equals("pi")) {
            AppendOutcome(out, bytes->PutInteger(atoi(rest.string())));
        }
        else if (op.Equals("pl")) {
            AppendOutcome(out, bytes->PutLong((Long)atoll(rest.string())));
        }
        else if (op.Equals("ps")) {
            AppendOutcome(out, bytes->PutShort((Short)atoi(rest.string())));
        }
        else if (op.Equals("pc")) {
            AppendOutcome(out, bytes->PutChar((Char)atoi(rest.string())));
        }
        else if (op.Equals("g")) {
            Byte one = 0;
            ECode ec = bytes->Get(one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", (Integer)one));
        }
        else if (op.Equals("gi")) {
            Integer one = 0;
            ECode ec = bytes->GetInteger(one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", one));
        }
        else if (op.Equals("gl")) {
            Long one = 0;
            ECode ec = bytes->GetLong(one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%lld", one));
        }
        else if (op.Equals("gs")) {
            Short one = 0;
            ECode ec = bytes->GetShort(one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", (Integer)one));
        }
        else if (op.Equals("gc")) {
            Char one = 0;
            ECode ec = bytes->GetChar(one);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", (Integer)one));
        }
        else if (op.Equals("cap")) {
            Integer size = -1;
            ECode ec = current()->GetCapacity(size);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", size));
        }
        else if (op.Equals("pos")) {
            if (rest.GetLength() == 0) {
                Integer at = -1;
                ECode ec = current()->GetPosition(at);
                AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                             : String::Format("%d", at));
            }
            else {
                AppendOutcome(out, current()->SetPosition(atoi(rest.string())));
            }
        }
        else if (op.Equals("lim")) {
            if (rest.GetLength() == 0) {
                Integer at = -1;
                ECode ec = current()->GetLimit(at);
                AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                             : String::Format("%d", at));
            }
            else {
                AppendOutcome(out, current()->SetLimit(atoi(rest.string())));
            }
        }
        else if (op.Equals("rem")) {
            Integer size = -1;
            ECode ec = current()->Remaining(size);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", size));
        }
        else if (op.Equals("hr")) {
            Boolean more = false;
            ECode ec = current()->HasRemaining(more);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : (more ? String("true") : String("false")));
        }
        else if (op.Equals("fl")) {
            AppendOutcome(out, current()->Flip());
        }
        else if (op.Equals("rw")) {
            AppendOutcome(out, current()->Rewind());
        }
        else if (op.Equals("cl")) {
            AppendOutcome(out, current()->Clear());
        }
        else {
            AppendAnswer(out, String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfATypedView {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfATypedView JAVA_ANSWERED_OF_A_TYPED_VIEW[] = {
    { "al:8;vi;cap;pos;lim;rem", "-|-|2|0|2|2" },
    { "al:8;pos:4;vi;cap;lim;rem", "-|-|-|1|1|1" },
    { "al:8;pi:1;pi:2;fl;vi;cap;lim;gv;gv", "-|-|-|-|-|2|2|1|2" },
    { "al:8;vi;pv:7;b0;pos:0;gi", "-|-|-|-|-|7" },
    { "al:8;vi;pv:7;pv:8;cap;pos;rem;b0;pos:0;gi;gi", "-|-|-|-|2|2|0|-|-|7|8" },
    { "al:8;vs;pv:1;pv:2;b0;pos:0;gi", "-|-|-|-|-|-|65538" },
    { "al:8;vs;cap;lim;rem", "-|-|4|4|4" },
    { "al:8;vl;pv:4294967296;b0;pos:0;gl", "-|-|-|-|-|4294967296" },
    { "al:8;vl;cap;lim", "-|-|1|1" },
    { "al:8;vc;pv:65;b0;pos:0;gc", "-|-|-|-|-|65" },
    { "al:8;vi;pos:1;rem;cap;gv", "-|-|-|1|2|0" },
    { "al:8;vi;lim:1;pos;lim;rem", "-|-|-|0|1|1" },
    { "al:8;vi;lim:3", "-|-|!IllegalArgumentException" },
    { "al:8;vi;pv:1;pv:2;pv:3", "-|-|-|-|!BufferOverflowException" },
    { "al:8;vi;lim:0;gv", "-|-|-|!BufferUnderflowException" },
    { "al:8;vi;ro;pv:1", "-|-|-|!ReadOnlyBufferException" },
    { "al:8;ro;vi;gv", "-|-|-|0" },
    { "al:8;vi;pv:1;b0;pos:0;gi", "-|-|-|-|-|1" },
    { "al:8;pi:5;vi;gv;b0;pos:0;gi", "-|-|-|0|-|-|5" },
    { "al:8;vi;fl;pos;lim;rem", "-|-|-|0|0|0" },
    { "al:8;vi;pv:1;pv:2;fl;gv;rem;pos", "-|-|-|-|-|1|1|1" },
    { "al:8;vi;cl;pos;lim;rem", "-|-|-|0|2|2" },
    { "al:8;pos:2;lim:6;vi;cap;lim", "-|-|-|-|1|1" },
    { "al:9;vi;cap;lim", "-|-|2|2" },
    { "al:8;ro;vi;pv:1;cap;lim", "-|-|-|!ReadOnlyBufferException|2|2" },
    { "al:8;ro;vs;pv:1", "-|-|-|!ReadOnlyBufferException" },
    { "al:8;ro;vl;pv:1", "-|-|-|!ReadOnlyBufferException" },
    { "al:4;ro;vi;gv", "-|-|-|0" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_A_TYPED_VIEW \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_TYPED_VIEW) / \
               sizeof(JAVA_ANSWERED_OF_A_TYPED_VIEW[0])))

TEST(ByteBufferViews, WhatJavaAnswersToEachOfTheseRunsOverATypedView)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_A_TYPED_VIEW;  i++) {
        String got = AskOfATypedView(JAVA_ANSWERED_OF_A_TYPED_VIEW[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_TYPED_VIEW[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_TYPED_VIEW[i].spec;
    }
}
