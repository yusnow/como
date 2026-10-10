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

// Bug hunting on the buffers: the runs of bytes the channels read into and
// write from. A ByteBuffer, the views of every element size over the same
// bytes, and the two kinds of memory behind them - the array the library
// owns, and a block this test owns.
//
// What is asked of them here is what a caller can do to them: a capacity
// that is nothing or less than nothing, an index that is not in them, a
// length that runs past their end or past the end of what it is read into,
// a position and a limit that do not agree, and every one of those in
// whatever order they come, several thousand times over.
//
// A buffer that is asked for what it cannot do says so with its ECode. It
// does not write one byte more than it was given - the bytes either side of
// the block a direct buffer is made over are watched for that - and it does
// not read one byte more than it holds.

#include "como.core.IComparable.h"
#include "como.io.CBufferedWriter.h"
#include "como.io.CByteArrayInputStream.h"
#include "como.io.CCharArrayReader.h"
#include "como.io.CDirectByteBuffer.h"
#include "como.io.CStringWriter.h"
#include "como.io.CPushbackInputStream.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IByteOrder.h"
#include "como.io.IInputStream.h"
#include "como.io.IPushbackInputStream.h"
#include "como.io.IReader.h"
#include "como.io.IWriter.h"
#include "como.io.ICharBuffer.h"
#include "como.io.IDoubleBuffer.h"
#include "como.io.IFloatBuffer.h"
#include "como.io.IIntegerBuffer.h"
#include "como.io.ILongBuffer.h"
#include "como.io.IShortBuffer.h"
#include <como/io/ByteBufferFactory.h>
#include <como/io/ByteOrder.h>
#include <como/io/CharBuffer.h>
#include <como/io/charset/Charset.h>
#include "como.io.charset.ICoderResult.h"
#include "como.io.charset.ICharset.h"
#include "como.io.charset.ICharsetEncoder.h"
#include <comosp.h>
#include <gtest/gtest.h>

#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

using namespace como;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::io::ByteBufferFactory;
using como::io::ByteOrder;
using como::io::CharBuffer;
using como::io::charset::Charset;
using como::io::charset::ICoderResult;
using como::io::charset::ICharset;
using como::io::charset::ICharsetEncoder;
using como::io::CDirectByteBuffer;
using como::io::E_BUFFER_OVERFLOW_EXCEPTION;
using como::io::E_BUFFER_UNDERFLOW_EXCEPTION;
using como::io::E_INVALID_MARK_EXCEPTION;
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
using como::core::IComparable;

namespace {

// The memory a direct buffer is made over, with bytes either side of it that
// nothing but this test knows the value of: a write past either end of the
// block leaves its mark on them.
// A guard byte, held as the Byte it is written and read as. A Byte is a
// signed one in this library, so 0xCD written into one and 0xCD asked of it
// are the same Byte, and neither of them is the 205 an int would make of it.
const Byte GUARD = (Byte)0xCD;

class GuardedBlock
{
public:
    explicit GuardedBlock(
        /* [in] */ Integer size)
        : mMemory(nullptr)
        , mSize(size)
        , mGuards(8)
    {
        mMemory = ::malloc((size_t)size + 2 * mGuards);
        if (nullptr != mMemory) {
            Byte* bytes = static_cast<Byte*>(mMemory);
            ::memset(bytes, (int)(unsigned char)GUARD, mGuards);
            ::memset(bytes + mGuards, 0x00, (size_t)size);
            ::memset(bytes + mGuards + size, (int)(unsigned char)GUARD, mGuards);
        }
    }

    ~GuardedBlock()
    {
        if (nullptr != mMemory) {
            ::free(mMemory);
            mMemory = nullptr;
        }
    }

    Boolean IsNull() const
    {
        return nullptr == mMemory;
    }

    HANDLE Address() const
    {
        return reinterpret_cast<HANDLE>(static_cast<Byte*>(mMemory) + mGuards);
    }

    Integer GetSize() const
    {
        return mSize;
    }

    // Whether the bytes either side of the block are still what they were.
    Boolean GuardsAreWhole() const
    {
        if (nullptr == mMemory) {
            return false;
        }

        Byte* bytes = static_cast<Byte*>(mMemory);
        for (Integer i = 0; i < mGuards; i++) {
            if (GUARD != bytes[i]) {
                return false;
            }
            if (GUARD != bytes[mGuards + mSize + i]) {
                return false;
            }
        }
        return true;
    }

private:
    void*       mMemory;
    Integer     mSize;
    const Integer mGuards;
};

AutoPtr<IByteBuffer> MakeHeapBuffer(
    /* [in] */ Integer capacity)
{
    IByteBuffer* buffer = nullptr;
    if (FAILED(ByteBufferFactory::Allocate(capacity, &buffer))) {
        return nullptr;
    }
    return AutoPtr<IByteBuffer>(buffer);
}

AutoPtr<IByteBuffer> MakeDirectBuffer(
    /* [in] */ GuardedBlock& block,
    /* [in] */ Boolean readOnly = false)
{
    AutoPtr<IByteBuffer> buffer;
    if (FAILED(CDirectByteBuffer::New(
            block.GetSize(), block.Address(), nullptr, readOnly,
            IID_IByteBuffer, (IInterface**)&buffer))) {
        return nullptr;
    }
    return buffer;
}

AutoPtr<IBuffer> AsBuffer(
    /* [in] */ IInterface* buffer)
{
    return IBuffer::Probe(buffer);
}

Integer CapacityOf(
    /* [in] */ IBuffer* buffer)
{
    Integer capacity = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetCapacity(capacity)));
    return capacity;
}

Integer PositionOf(
    /* [in] */ IBuffer* buffer)
{
    Integer position = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetPosition(position)));
    return position;
}

Integer LimitOf(
    /* [in] */ IBuffer* buffer)
{
    Integer limit = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->GetLimit(limit)));
    return limit;
}

Integer RemainingOf(
    /* [in] */ IBuffer* buffer)
{
    Integer remaining = -1;
    EXPECT_TRUE(SUCCEEDED(buffer->Remaining(remaining)));
    return remaining;
}

// What every buffer holds to, whatever has been done to it: a place that is
// in it, and no more asked of it than there is.
void ExpectWhole(
    /* [in] */ IBuffer* buffer)
{
    Integer capacity = 0, position = 0, limit = 0;
    ASSERT_TRUE(SUCCEEDED(buffer->GetCapacity(capacity)));
    ASSERT_TRUE(SUCCEEDED(buffer->GetPosition(position)));
    ASSERT_TRUE(SUCCEEDED(buffer->GetLimit(limit)));

    EXPECT_LE(0, capacity);
    EXPECT_LE(0, position);
    EXPECT_LE(position, limit);
    EXPECT_LE(limit, capacity);
}

// Both kinds of memory, so that what is asked is asked of the array the
// library owns and of the block this test owns.
void WithEachKindOfBuffer(
    /* [in] */ Integer capacity,
    /* [in] */ const std::function<void(IByteBuffer*, Boolean)>& body)
{
    AutoPtr<IByteBuffer> heap = MakeHeapBuffer(capacity);
    ASSERT_TRUE(heap != nullptr);
    body(heap, false);

    GuardedBlock block(capacity);
    ASSERT_FALSE(block.IsNull());
    AutoPtr<IByteBuffer> direct = MakeDirectBuffer(block);
    ASSERT_TRUE(direct != nullptr);
    body(direct, true);
    EXPECT_TRUE(block.GuardsAreWhole()) << "the bytes either side of the"
                                        << " block were written to";
}

//-------------------------------------------------------------------------

/**
 * A capacity that is nothing, or less than nothing, or one: what is made is
 * what was asked for, or nothing is made and it says so.
 */
TEST(NioBoundary, CapacitiesAtTheirEdges)
{
    const Integer CAPACITIES[] = { -1, 0, 1, 2, 7, 8, 4096 };

    for (Integer cap : CAPACITIES) {
        AutoPtr<IByteBuffer> buffer = MakeHeapBuffer(cap);
        if (nullptr == buffer) {
            // Refused: a capacity there is no buffer of is answered as such,
            // and this is one of those for everything but the negatives.
            EXPECT_GE(0, cap) << "a capacity of " << (long long)cap
                              << " was refused";
            continue;
        }

        Integer capacity = CapacityOf(AsBuffer(buffer));
        EXPECT_EQ(cap, capacity);
        EXPECT_LE(0, capacity);

        Integer limit = LimitOf(AsBuffer(buffer));
        Integer position = PositionOf(AsBuffer(buffer));
        EXPECT_EQ(0, position);
        EXPECT_LE(position, limit);
        EXPECT_LE(limit, capacity);
    }

    // Less than nothing is not a capacity at all.
    EXPECT_TRUE(nullptr == MakeHeapBuffer(INT_MIN));

    // A direct buffer over no bytes at all, and over one.
    for (Integer cap : { (Integer)0, (Integer)1 }) {
        GuardedBlock block(cap);
        ASSERT_FALSE(block.IsNull());
        AutoPtr<IByteBuffer> direct = MakeDirectBuffer(block);
        ASSERT_TRUE(direct != nullptr);
        EXPECT_TRUE(block.GuardsAreWhole());
        Byte one = 0x7F;
        if (0 == cap) {
            EXPECT_TRUE(FAILED(direct->Put(one)));
        }
        else {
            EXPECT_EQ(NOERROR, direct->Put(one));
            EXPECT_TRUE(block.GuardsAreWhole());
        }
    }
}

/**
 * An index that is not in the buffer: none of them is read, none of them is
 * written, and what is in the buffer is still what was put in it.
 */
TEST(NioBoundary, AnIndexThatIsNotInTheBuffer)
{
    const Integer CAP = 8;
    const Integer INDICES[] = { -1, INT_MIN, INT_MAX, INT_MAX - 1, CAP,
                                CAP + 1, CAP * 2, 100 };

    WithEachKindOfBuffer(CAP, [&](IByteBuffer* buffer, Boolean /*direct*/) {
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, buffer->Put(i, (Byte)(0x10 + i)));
        }

        for (Integer index : INDICES) {
            Byte value = 0x5A;
            ECode ec = buffer->Get(index, value);
            EXPECT_TRUE(FAILED(ec)) << "index " << (long long)index
                                    << " was read as " << (int)value;
            EXPECT_EQ(0x5A, value) << "index " << (long long)index
                                   << " was written to";

            ec = buffer->Put(index, (Byte)0x00);
            EXPECT_TRUE(FAILED(ec)) << "index " << (long long)index
                                    << " was written";

            Char c = 0;
            EXPECT_TRUE(FAILED(buffer->GetChar(index, c)));
            EXPECT_TRUE(FAILED(buffer->PutChar(index, (Char)0)));
            Short s = 0;
            EXPECT_TRUE(FAILED(buffer->GetShort(index, s)));
            Integer v = 0;
            EXPECT_TRUE(FAILED(buffer->GetInteger(index, v)));
            EXPECT_TRUE(FAILED(buffer->PutInteger(index, 0)));
            Long l = 0;
            EXPECT_TRUE(FAILED(buffer->GetLong(index, l)));
            Float f = 0.0f;
            EXPECT_TRUE(FAILED(buffer->GetFloat(index, f)));
            Double d = 0.0;
            EXPECT_TRUE(FAILED(buffer->GetDouble(index, d)));
        }

        // What was put in is still there, byte for byte.
        for (Integer i = 0; i < CAP; i++) {
            Byte value = 0;
            ASSERT_EQ(NOERROR, buffer->Get(i, value)) << i;
            EXPECT_EQ((Byte)(0x10 + i), value) << i;
        }
    });
}

/**
 * A length that does not fit - in the buffer, or in what it is read into or
 * written out of - is not read and not written, and nothing else moves.
 */
TEST(NioBoundary, LengthsThatDoNotFit)
{
    const Integer CAP = 8;

    struct Case
    {
        Integer offset;
        Integer length;
    };

    const Case CASES[] = {
        { 0, -1 }, { -1, 0 }, { -1, -1 }, { -1, 1 }, { 1, -1 },
        { 0, 5 }, { 4, 1 }, { 5, 0 }, { 4, 0 }, { 0, 4 },
        { INT_MAX, 1 }, { 1, INT_MAX }, { INT_MAX, INT_MAX },
        { INT_MIN, 0 }, { 0, INT_MIN }, { INT_MAX - 1, 2 },
        { 2, INT_MAX - 1 }
    };

    WithEachKindOfBuffer(CAP, [&](IByteBuffer* buffer, Boolean /*direct*/) {
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, buffer->Put(i, (Byte)(0x30 + i)));
        }

        for (const Case& one : CASES) {
            // Reading into an array of four.
            Array<Byte> dst(4);
            for (Integer i = 0; i < 4; i++) {
                dst[i] = (Byte)0xEE;
            }

            Integer remainingBefore = RemainingOf(AsBuffer(buffer));
            ECode ec = buffer->Get(dst, one.offset, one.length);
            if (SUCCEEDED(ec)) {
                // It was read, so it fitted in both: in the array and in what
                // was left of the buffer.
                EXPECT_LE(0, one.offset);
                EXPECT_LE(0, one.length);
                EXPECT_GE((Long)4, (Long)one.offset + (Long)one.length);
                EXPECT_GE(remainingBefore, one.length);
            }
            else {
                // It was not read, so nothing in the array moved.
                for (Integer i = 0; i < 4; i++) {
                    EXPECT_EQ((Byte)0xEE, dst[i])
                              << "offset " << (long long)one.offset
                              << " length " << (long long)one.length;
                }
            }

            // Writing out of an array of four.
            Array<Byte> src(4);
            for (Integer i = 0; i < 4; i++) {
                src[i] = (Byte)(0x90 + i);
            }

            Integer positionBefore = PositionOf(AsBuffer(buffer));
            ec = buffer->Put(src, one.offset, one.length);
            if (FAILED(ec)) {
                EXPECT_EQ(positionBefore, PositionOf(AsBuffer(buffer)))
                          << "the position moved on a write that was refused";
            }

            // Whatever was written, the buffer still holds to what it holds to.
            ExpectWhole(AsBuffer(buffer));
        }

        for (Integer i = 0; i < CAP; i++) {
            Byte value = 0;
            ASSERT_EQ(NOERROR, buffer->Get(i, value)) << i;
            EXPECT_TRUE((value == (Byte)(0x30 + i)) ||
                        ((value >= (Byte)0x90) && (value <= (Byte)0x93))) << i;
        }
    });
}

/**
 * A view of an element size that the bytes left do not divide into: what is
 * left over is not an element, and is not read as one.
 */
TEST(NioBoundary, ViewsOverBytesThatAreNotAWholeElement)
{
    const Integer CAP = 7;

    WithEachKindOfBuffer(CAP, [&](IByteBuffer* buffer, Boolean /*direct*/) {
        AutoPtr<IIntegerBuffer> ints;
        AutoPtr<ILongBuffer> longs;
        AutoPtr<ICharBuffer> chars;
        AutoPtr<IShortBuffer> shorts;
        AutoPtr<IFloatBuffer> floats;
        AutoPtr<IDoubleBuffer> doubles;

        ASSERT_EQ(NOERROR, buffer->AsIntegerBuffer(ints));
        ASSERT_EQ(NOERROR, buffer->AsLongBuffer(longs));
        ASSERT_EQ(NOERROR, buffer->AsCharBuffer(chars));
        ASSERT_EQ(NOERROR, buffer->AsShortBuffer(shorts));
        ASSERT_EQ(NOERROR, buffer->AsFloatBuffer(floats));
        ASSERT_EQ(NOERROR, buffer->AsDoubleBuffer(doubles));

        ASSERT_TRUE(ints != nullptr);
        ASSERT_TRUE(longs != nullptr);
        ASSERT_TRUE(chars != nullptr);
        ASSERT_TRUE(shorts != nullptr);

        // Seven bytes, and an element of the size each view is of: one
        // Integer, no Long, one Char, three Shorts, one Float, no Double.
        EXPECT_EQ(CAP / (Integer)sizeof(Integer), CapacityOf(AsBuffer(ints)));
        EXPECT_EQ(CAP / (Integer)sizeof(Long), CapacityOf(AsBuffer(longs)));
        EXPECT_EQ(CAP / (Integer)sizeof(Char), CapacityOf(AsBuffer(chars)));
        EXPECT_EQ(CAP / (Integer)sizeof(Short), CapacityOf(AsBuffer(shorts)));
        EXPECT_EQ(CAP / (Integer)sizeof(Float), CapacityOf(AsBuffer(floats)));
        EXPECT_EQ(CAP / (Integer)sizeof(Double), CapacityOf(AsBuffer(doubles)));

        // The one element there is, and the one there is not.
        Integer value = 0;
        EXPECT_EQ(NOERROR, ints->Get(0, value));
        EXPECT_TRUE(FAILED(ints->Get(1, value)));
        EXPECT_TRUE(FAILED(ints->Get(-1, value)));
        EXPECT_TRUE(FAILED(ints->Get(INT_MAX, value)));
        EXPECT_TRUE(FAILED(ints->Get((Integer)0, value)) == false);

        // Nothing at all to read out of a view that holds no element.
        Long l = 0;
        EXPECT_TRUE(FAILED(longs->Get(l)));
        EXPECT_TRUE(FAILED(longs->Get(0, l)));

        // A view made where the bytes left do divide into its element size.
        ASSERT_EQ(NOERROR, AsBuffer(buffer)->SetPosition(3));
        AutoPtr<IIntegerBuffer> oneInt;
        ASSERT_EQ(NOERROR, buffer->AsIntegerBuffer(oneInt));
        ASSERT_TRUE(oneInt != nullptr);
        EXPECT_EQ(1, CapacityOf(AsBuffer(oneInt)));
        EXPECT_EQ(1, RemainingOf(AsBuffer(oneInt)));

        AutoPtr<ILongBuffer> noLong;
        ASSERT_EQ(NOERROR, buffer->AsLongBuffer(noLong));
        EXPECT_EQ(0, CapacityOf(AsBuffer(noLong)));
    });
}

/**
 * A position and a limit that do not agree with the buffer, or with each
 * other: neither is taken, and the buffer keeps the ones it had.
 */
TEST(NioBoundary, APositionAndALimitThatDoNotAgree)
{
    const Integer CAP = 8;

    WithEachKindOfBuffer(CAP, [&](IByteBuffer* buffer, Boolean /*direct*/) {
        AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);

        const Integer POSITIONS[] = { -1, INT_MIN, INT_MAX, CAP + 1, CAP * 4 };
        for (Integer position : POSITIONS) {
            Integer before = PositionOf(asBuffer);
            EXPECT_TRUE(FAILED(asBuffer->SetPosition(position)))
                      << "a position of " << (long long)position << " was taken";
            EXPECT_EQ(before, PositionOf(asBuffer));
        }

        const Integer LIMITS[] = { -1, INT_MIN, INT_MAX, CAP + 1, CAP * 4 };
        for (Integer limit : LIMITS) {
            Integer before = LimitOf(asBuffer);
            EXPECT_TRUE(FAILED(asBuffer->SetLimit(limit)))
                      << "a limit of " << (long long)limit << " was taken";
            EXPECT_EQ(before, LimitOf(asBuffer));
        }

        // A limit of nothing leaves nothing to read, and a limit of the whole
        // of it leaves nothing to write.
        ASSERT_EQ(NOERROR, asBuffer->SetLimit(0));
        EXPECT_EQ(0, RemainingOf(asBuffer));
        Byte value = 0;
        EXPECT_EQ(E_BUFFER_UNDERFLOW_EXCEPTION, buffer->Get(value));

        ASSERT_EQ(NOERROR, asBuffer->SetLimit(CAP));
        ASSERT_EQ(NOERROR, asBuffer->SetPosition(CAP));
        EXPECT_EQ(E_BUFFER_OVERFLOW_EXCEPTION, buffer->Put((Byte)0x11));

        // A mark that was never made is not gone back to.
        ASSERT_EQ(NOERROR, asBuffer->Clear());
        EXPECT_EQ(E_INVALID_MARK_EXCEPTION, asBuffer->Reset());

        // A mark that is ahead of the position is dropped when the position
        // is moved behind it, and not when the position moves on ahead of it.
        ASSERT_EQ(NOERROR, asBuffer->SetPosition(2));
        ASSERT_EQ(NOERROR, asBuffer->Mark());
        ASSERT_EQ(NOERROR, asBuffer->SetPosition(5));
        ASSERT_EQ(NOERROR, asBuffer->Reset());
        EXPECT_EQ(2, PositionOf(asBuffer));

        ASSERT_EQ(NOERROR, asBuffer->SetPosition(2));
        ASSERT_EQ(NOERROR, asBuffer->Mark());
        ASSERT_EQ(NOERROR, asBuffer->SetPosition(1));
        EXPECT_TRUE(FAILED(asBuffer->Reset()));
        EXPECT_EQ(1, PositionOf(asBuffer));

        ExpectWhole(asBuffer);
    });
}

/**
 * What is put in comes back out of it, and nothing either side of where it
 * was put changes.
 */
TEST(NioProperty, WhatIsPutComesBackAndNothingElseChanges)
{
    const Integer CAP = 16;

    WithEachKindOfBuffer(CAP, [&](IByteBuffer* buffer, Boolean /*direct*/) {
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, buffer->Put(i, (Byte)(0xA0 + i)));
        }

        ASSERT_EQ(NOERROR, AsBuffer(buffer)->SetPosition(0));
        for (Integer i = 0; i < CAP; i++) {
            Byte value = 0;
            ASSERT_EQ(NOERROR, buffer->Get(value)) << i;
            EXPECT_EQ((Byte)(0xA0 + i), value) << i;
        }
        EXPECT_EQ(CAP, PositionOf(AsBuffer(buffer)));

        // Four bytes out of the middle, into the middle of an array.
        ASSERT_EQ(NOERROR, AsBuffer(buffer)->SetPosition(4));
        Array<Byte> dst(8);
        for (Integer i = 0; i < 8; i++) {
            dst[i] = (Byte)0xEE;
        }
        ASSERT_EQ(NOERROR, buffer->Get(dst, 2, 4));
        for (Integer i = 0; i < 8; i++) {
            if ((2 <= i) && (i < 6)) {
                EXPECT_EQ((Byte)(0xA0 + 4 + (i - 2)), dst[i]) << i;
            }
            else {
                EXPECT_EQ((Byte)0xEE, dst[i]) << i;
            }
        }
        EXPECT_EQ(8, PositionOf(AsBuffer(buffer)));

        // The byte order of the buffer is what the typed values are read in.
        Integer big = 0;
        ASSERT_EQ(NOERROR, AsBuffer(buffer)->SetPosition(4));
        ASSERT_EQ(NOERROR, buffer->SetOrder(ByteOrder::GetBIG_ENDIAN()));
        ASSERT_EQ(NOERROR, buffer->GetInteger(big));

        ASSERT_EQ(NOERROR, AsBuffer(buffer)->SetPosition(4));
        Integer little = 0;
        ASSERT_EQ(NOERROR, buffer->SetOrder(ByteOrder::GetLITTLE_ENDIAN()));
        ASSERT_EQ(NOERROR, buffer->GetInteger(little));

        Byte b0 = 0, b1 = 0, b2 = 0, b3 = 0;
        ASSERT_EQ(NOERROR, buffer->Get(4, b0));
        ASSERT_EQ(NOERROR, buffer->Get(5, b1));
        ASSERT_EQ(NOERROR, buffer->Get(6, b2));
        ASSERT_EQ(NOERROR, buffer->Get(7, b3));

        // What is read is an Integer, and an Integer is a signed one: the
        // bytes are the same in either order, and the number they make is
        // the one an Integer makes of them.
        unsigned bigPattern = ((unsigned)(b0 & 0xFF) << 24) |
                              ((unsigned)(b1 & 0xFF) << 16) |
                              ((unsigned)(b2 & 0xFF) << 8) |
                               (unsigned)(b3 & 0xFF);
        unsigned littlePattern = ((unsigned)(b3 & 0xFF) << 24) |
                                 ((unsigned)(b2 & 0xFF) << 16) |
                                 ((unsigned)(b1 & 0xFF) << 8) |
                                  (unsigned)(b0 & 0xFF);

        EXPECT_EQ((Long)(Integer)bigPattern, (Long)big);
        EXPECT_EQ((Long)(Integer)littlePattern, (Long)little);
    });
}

/**
 * A slice, a duplicate and a read only buffer: they see the bytes of the
 * buffer they came from, they walk them on their own, and the one that
 * refuses writes refuses every one of them.
 */
TEST(NioProperty, WhatSharesTheBytesAndWhatRefusesTheWrites)
{
    const Integer CAP = 8;

    WithEachKindOfBuffer(CAP, [&](IByteBuffer* buffer, Boolean /*direct*/) {
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, buffer->Put(i, (Byte)(0x50 + i)));
        }

        // A slice starts where the buffer is and runs to its limit, and it
        // does not move the buffer it came from.
        ASSERT_EQ(NOERROR, AsBuffer(buffer)->SetPosition(2));
        AutoPtr<IByteBuffer> slice;
        ASSERT_EQ(NOERROR, buffer->Slice(slice));
        ASSERT_TRUE(slice != nullptr);
        EXPECT_EQ(CAP - 2, CapacityOf(AsBuffer(slice)));
        EXPECT_EQ(0, PositionOf(AsBuffer(slice)));
        EXPECT_EQ(2, PositionOf(AsBuffer(buffer)));

        ASSERT_EQ(NOERROR, slice->Put(0, (Byte)0x01));
        Byte value = 0;
        ASSERT_EQ(NOERROR, buffer->Get(2, value));
        EXPECT_EQ((Byte)0x01, value);
        EXPECT_EQ(2, PositionOf(AsBuffer(buffer)));

        // A duplicate has the whole of the buffer, and it starts where the
        // buffer it came from is; from there it walks on its own.
        AutoPtr<IByteBuffer> duplicate;
        ASSERT_EQ(NOERROR, buffer->Duplicate(duplicate));
        ASSERT_TRUE(duplicate != nullptr);
        EXPECT_EQ(CAP, CapacityOf(AsBuffer(duplicate)));
        EXPECT_EQ(PositionOf(AsBuffer(buffer)), PositionOf(AsBuffer(duplicate)));
        ASSERT_EQ(NOERROR, AsBuffer(duplicate)->SetPosition(6));
        ASSERT_EQ(NOERROR, duplicate->Put((Byte)0x02));
        ASSERT_EQ(NOERROR, buffer->Get(6, value));
        EXPECT_EQ((Byte)0x02, value);
        EXPECT_EQ(2, PositionOf(AsBuffer(buffer)));
        EXPECT_EQ(7, PositionOf(AsBuffer(duplicate)));

        // What refuses writes refuses all of them, and hands out nothing
        // that allows them either.
        AutoPtr<IByteBuffer> readOnly;
        ASSERT_EQ(NOERROR, buffer->AsReadOnlyBuffer(readOnly));
        ASSERT_TRUE(readOnly != nullptr);
        Boolean isReadOnly = false;
        ASSERT_EQ(NOERROR, AsBuffer(readOnly)->IsReadOnly(isReadOnly));
        EXPECT_TRUE(isReadOnly);

        EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, readOnly->Put((Byte)0x03));
        EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, readOnly->Put(0, (Byte)0x03));

        AutoPtr<IByteBuffer> readOnlySlice;
        ASSERT_EQ(NOERROR, readOnly->Slice(readOnlySlice));
        ASSERT_TRUE(readOnlySlice != nullptr);
        EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION,
                                        readOnlySlice->Put((Byte)0x04));

        AutoPtr<IIntegerBuffer> readOnlyInts;
        ASSERT_EQ(NOERROR, readOnly->AsIntegerBuffer(readOnlyInts));
        if (readOnlyInts != nullptr) {
            EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION,
                                            readOnlyInts->Put(0, 1));
        }

        // What was written through the slice and the duplicate is seen, and
        // nothing was written through the read only one.
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, buffer->Get(i, value)) << i;
            if (2 == i) {
                EXPECT_EQ((Byte)0x01, value);
            }
            else if (6 == i) {
                EXPECT_EQ((Byte)0x02, value);
            }
            else {
                EXPECT_EQ((Byte)(0x50 + i), value) << i;
            }
        }
    });
}

/**
 * A buffer put into a buffer over the same bytes: what is copied is what
 * memmove would have copied, and not what memcpy makes of two runs of bytes
 * that overlap.
 */
TEST(NioProperty, ABufferPutIntoWhatSharesItsBytes)
{
    const Integer CAP = 16;

    std::vector<Byte> expected(CAP);
    for (Integer i = 0; i < CAP; i++) {
        expected[i] = (Byte)(0x20 + i);
    }
    ::memmove(&expected[2], &expected[0], 8);

    WithEachKindOfBuffer(CAP, [&](IByteBuffer* buffer, Boolean /*direct*/) {
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, buffer->Put(i, (Byte)(0x20 + i)));
        }

        // Itself is refused.
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, buffer->Put(buffer));
        ExpectWhole(AsBuffer(buffer));

        // Its own slice is not: the two runs of bytes overlap.
        AutoPtr<IByteBuffer> slice;
        ASSERT_EQ(NOERROR, buffer->Slice(slice));
        ASSERT_TRUE(slice != nullptr);
        ASSERT_EQ(NOERROR, AsBuffer(slice)->SetLimit(8));
        ASSERT_EQ(NOERROR, AsBuffer(buffer)->SetPosition(2));

        ASSERT_EQ(NOERROR, buffer->Put(slice));

        for (Integer i = 0; i < CAP; i++) {
            Byte value = 0;
            ASSERT_EQ(NOERROR, buffer->Get(i, value)) << i;
            EXPECT_EQ(expected[i], value) << "byte " << (long long)i;
        }

        // What was copied out of is at its end, and what was copied into
        // moved on by as much as was copied.
        EXPECT_EQ(8, PositionOf(AsBuffer(slice)));
        EXPECT_EQ(10, PositionOf(AsBuffer(buffer)));
    });
}

/**
 * Compact: what is left moves to the front, whatever the position was, and
 * what is left over is left alone.
 */
TEST(NioProperty, CompactAtItsEdges)
{
    const Integer CAP = 8;

    WithEachKindOfBuffer(CAP, [&](IByteBuffer* buffer, Boolean /*direct*/) {
        AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, buffer->Put(i, (Byte)(0x60 + i)));
        }

        // Nothing read: nothing moves.
        ASSERT_EQ(NOERROR, asBuffer->SetPosition(0));
        ASSERT_EQ(NOERROR, buffer->Compact());
        EXPECT_EQ(CAP, PositionOf(asBuffer));
        EXPECT_EQ(CAP, LimitOf(asBuffer));
        for (Integer i = 0; i < CAP; i++) {
            Byte value = 0;
            ASSERT_EQ(NOERROR, buffer->Get(i, value)) << i;
            EXPECT_EQ((Byte)(0x60 + i), value) << i;
        }

        // Everything read: there is nothing left to move, and the whole of
        // the buffer is there to be written again.
        ASSERT_EQ(NOERROR, asBuffer->SetPosition(CAP));
        ASSERT_EQ(NOERROR, buffer->Compact());
        EXPECT_EQ(0, PositionOf(asBuffer));
        EXPECT_EQ(CAP, LimitOf(asBuffer));

        // Half read: the second half moves to the front.
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, buffer->Put(i, (Byte)(0x60 + i)));
        }
        ASSERT_EQ(NOERROR, asBuffer->SetPosition(4));
        ASSERT_EQ(NOERROR, buffer->Compact());
        EXPECT_EQ(4, PositionOf(asBuffer));
        EXPECT_EQ(CAP, LimitOf(asBuffer));
        for (Integer i = 0; i < 4; i++) {
            Byte value = 0;
            ASSERT_EQ(NOERROR, buffer->Get(i, value)) << i;
            EXPECT_EQ((Byte)(0x60 + 4 + i), value) << i;
        }

        ExpectWhole(asBuffer);
    });
}

/**
 * Whatever order the calls come in, and whatever they are given: a buffer
 * holds to what it holds to, and answers either way.
 */
TEST(NioState, WhateverOrderTheCallsComeIn)
{
    std::mt19937 random(20260925);

    for (Integer round = 0; round < 200; round++) {
        const Integer CAP = 8;
        AutoPtr<IByteBuffer> buffer = MakeHeapBuffer(CAP);
        ASSERT_TRUE(buffer != nullptr);
        AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
        ASSERT_TRUE(asBuffer != nullptr);

        for (Integer step = 0; step < 60; step++) {
            Integer which = (Integer)(random() % 16);
            Integer where = (Integer)(random() % (CAP + 2)) - 1;
            if (0 == (random() % 8)) {
                where = (0 == (random() % 2)) ? INT_MAX : INT_MIN;
            }

            switch (which) {
                case 0: {
                    Byte value = 0;
                    (void)buffer->Get(value);
                    break;
                }
                case 1: {
                    Byte value = 0;
                    (void)buffer->Get(where, value);
                    break;
                }
                case 2:
                    (void)buffer->Put((Byte)where);
                    break;
                case 3:
                    (void)buffer->Put(where, (Byte)0x77);
                    break;
                case 4:
                    (void)asBuffer->SetPosition(where);
                    break;
                case 5:
                    (void)asBuffer->SetLimit(where);
                    break;
                case 6:
                    (void)asBuffer->Clear();
                    break;
                case 7:
                    (void)asBuffer->Flip();
                    break;
                case 8:
                    (void)asBuffer->Rewind();
                    break;
                case 9:
                    (void)asBuffer->Mark();
                    break;
                case 10:
                    (void)asBuffer->Reset();
                    break;
                case 11:
                    (void)buffer->Compact();
                    break;
                case 12: {
                    Array<Byte> bytes(4);
                    for (Integer i = 0; i < 4; i++) {
                        bytes[i] = (Byte)i;
                    }
                    (void)buffer->Get(bytes, where, where);
                    (void)buffer->Put(bytes, where, where);
                    break;
                }
                case 13: {
                    Integer value = 0;
                    (void)buffer->GetInteger(value);
                    (void)buffer->PutInteger(where, 1);
                    break;
                }
                case 14: {
                    AutoPtr<IByteBuffer> slice;
                    if (SUCCEEDED(buffer->Slice(slice)) &&
                                                    (nullptr != slice)) {
                        Byte value = 0;
                        (void)slice->Get(where, value);
                        (void)slice->Put(where, (Byte)0x66);
                    }
                    break;
                }
                default: {
                    AutoPtr<IIntegerBuffer> ints;
                    if (SUCCEEDED(buffer->AsIntegerBuffer(ints)) &&
                                                    (nullptr != ints)) {
                        Integer value = 0;
                        (void)ints->Get(value);
                        (void)ints->Get(where, value);
                        (void)ints->Put(where, 1);
                    }
                    break;
                }
            }

            ExpectWhole(asBuffer);
            Integer capacity = CapacityOf(asBuffer);
            EXPECT_EQ(CAP, capacity) << "round " << (long long)round
                                     << " step " << (long long)step;
        }
    }
}

/**
 * The two kinds of memory behind a buffer answer the same way: the same
 * ECode, and the same bytes, whether there is an array behind it or a block
 * this test owns.
 */
TEST(NioDifferential, TheTwoKindsOfMemoryAnswerTheSame)
{
    const Integer CAP = 12;

    struct Step
    {
        const char* what;
        Integer index;
        Byte value;
    };

    const Step STEPS[] = {
        { "put", 0, 0x11 }, { "put", 1, 0x22 }, { "putAt", 3, 0x33 },
        { "get", -1, 0 }, { "getAt", 0, 0 }, { "getAt", 3, 0 },
        { "getAt", CAP, 0 }, { "getAt", -1, 0 },
        { "position", 2, 0 }, { "get", -1, 0 },
        { "limit", 4, 0 }, { "get", -1, 0 }, { "get", -1, 0 },
        { "get", -1, 0 },
        { "clear", -1, 0 }, { "flip", -1, 0 }, { "rewind", -1, 0 },
        { "compact", -1, 0 }, { "mark", -1, 0 }, { "reset", -1, 0 }
    };

    std::vector<std::string> heapAnswers, directAnswers;

    for (int kind = 0; kind < 2; kind++) {
        AutoPtr<IByteBuffer> buffer;
        GuardedBlock block(CAP);
        if (0 == kind) {
            buffer = MakeHeapBuffer(CAP);
        }
        else {
            ASSERT_FALSE(block.IsNull());
            buffer = MakeDirectBuffer(block);
        }
        ASSERT_TRUE(buffer != nullptr);

        std::vector<std::string>& answers =
                                (0 == kind) ? heapAnswers : directAnswers;

        for (const Step& step : STEPS) {
            std::string what(step.what);
            if (0 == what.compare("put")) {
                answers.push_back(what + ":" +
                        std::to_string((int)buffer->Put(step.value)));
            }
            else if (0 == what.compare("putAt")) {
                answers.push_back(what + ":" +
                        std::to_string((int)buffer->Put(step.index,
                                                        step.value)));
            }
            else if (0 == what.compare("get")) {
                Byte value = 0;
                ECode ec = buffer->Get(value);
                answers.push_back(what + ":" + std::to_string((int)ec) + ":" +
                                  std::to_string((int)value));
            }
            else if (0 == what.compare("getAt")) {
                Byte value = 0;
                ECode ec = buffer->Get(step.index, value);
                answers.push_back(what + ":" + std::to_string((int)ec) + ":" +
                                  std::to_string((int)value));
            }
            else {
                AutoPtr<IBuffer> asBuffer = AsBuffer(buffer);
                ECode ec = NOERROR;
                if (0 == what.compare("position")) {
                    ec = asBuffer->SetPosition(step.index);
                }
                else if (0 == what.compare("limit")) {
                    ec = asBuffer->SetLimit(step.index);
                }
                else if (0 == what.compare("clear")) {
                    ec = asBuffer->Clear();
                }
                else if (0 == what.compare("flip")) {
                    ec = asBuffer->Flip();
                }
                else if (0 == what.compare("rewind")) {
                    ec = asBuffer->Rewind();
                }
                else if (0 == what.compare("compact")) {
                    ec = buffer->Compact();
                }
                else if (0 == what.compare("mark")) {
                    ec = asBuffer->Mark();
                }
                else if (0 == what.compare("reset")) {
                    ec = asBuffer->Reset();
                }
                answers.push_back(what + ":" + std::to_string((int)ec) + ":" +
                                  std::to_string(PositionOf(asBuffer)) + ":" +
                                  std::to_string(LimitOf(asBuffer)));
            }
        }

        // The bytes themselves, at the end of it all.
        std::string bytes;
        for (Integer i = 0; i < CAP; i++) {
            Byte value = 0;
            ECode ec = buffer->Get(i, value);
            bytes += std::to_string((int)ec) + "/" + std::to_string((int)value) + " ";
        }
        answers.push_back("bytes:" + bytes);

        if (1 == kind) {
            EXPECT_TRUE(block.GuardsAreWhole());
        }
    }

    ASSERT_EQ(heapAnswers.size(), directAnswers.size());
    for (size_t i = 0; i < heapAnswers.size(); i++) {
        EXPECT_EQ(heapAnswers[i], directAnswers[i]) << "step " << (long long)i;
    }
}

/**
 * Equals and CompareTo: they answer about what is left in the two buffers,
 * and they leave both of them where they were.
 */
TEST(NioProperty, EqualsAndCompareToLeaveTheBuffersWhereTheyWere)
{
    const Integer CAP = 8;

    WithEachKindOfBuffer(CAP, [&](IByteBuffer* buffer, Boolean /*direct*/) {
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, buffer->Put(i, (Byte)(0x70 + i)));
        }

        AutoPtr<IByteBuffer> same = MakeHeapBuffer(CAP);
        ASSERT_TRUE(same != nullptr);
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, same->Put(i, (Byte)(0x70 + i)));
        }
        AutoPtr<IByteBuffer> other = MakeHeapBuffer(CAP);
        ASSERT_TRUE(other != nullptr);
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, other->Put(i, (Byte)(0x70 + i)));
        }
        ASSERT_EQ(NOERROR, other->Put(3, (Byte)0x00));

        ASSERT_EQ(NOERROR, AsBuffer(buffer)->SetPosition(2));
        ASSERT_EQ(NOERROR, AsBuffer(same)->SetPosition(2));
        ASSERT_EQ(NOERROR, AsBuffer(other)->SetPosition(2));

        AutoPtr<IComparable> comparable = IComparable::Probe(buffer);
        ASSERT_TRUE(comparable != nullptr);
        AutoPtr<IObject> object = IObject::Probe(buffer);
        ASSERT_TRUE(object != nullptr);

        Boolean isSame = false;
        ASSERT_EQ(NOERROR, object->Equals(same, isSame));
        EXPECT_TRUE(isSame);

        ASSERT_EQ(NOERROR, object->Equals(other, isSame));
        EXPECT_FALSE(isSame);

        // What is not a buffer of bytes at all is not equal to one, and is
        // not something to walk either.
        AutoPtr<ICharBuffer> chars;
        ASSERT_EQ(NOERROR, buffer->AsCharBuffer(chars));
        ASSERT_TRUE(chars != nullptr);
        ASSERT_EQ(NOERROR, object->Equals(chars, isSame));
        EXPECT_FALSE(isSame);

        Integer compared = 0;
        EXPECT_EQ(NOERROR, comparable->CompareTo(same, compared));
        EXPECT_EQ(0, compared);

        EXPECT_EQ(NOERROR, comparable->CompareTo(other, compared));
        EXPECT_TRUE(compared != 0);
        EXPECT_TRUE(FAILED(comparable->CompareTo(chars, compared)));

        // Neither of them moved.
        EXPECT_EQ(2, PositionOf(AsBuffer(buffer)));
        EXPECT_EQ(2, PositionOf(AsBuffer(same)));
        EXPECT_EQ(CAP, LimitOf(AsBuffer(buffer)));
        ExpectWhole(AsBuffer(buffer));

        // A part of one is not the whole of it, and the part is what is
        // answered about.
        AutoPtr<IByteBuffer> shorter = MakeHeapBuffer(CAP);
        ASSERT_TRUE(shorter != nullptr);
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, shorter->Put(i, (Byte)(0x70 + i)));
        }
        ASSERT_EQ(NOERROR, AsBuffer(shorter)->SetPosition(2));
        ASSERT_EQ(NOERROR, AsBuffer(shorter)->SetLimit(4));

        ASSERT_EQ(NOERROR, object->Equals(shorter, isSame));
        EXPECT_FALSE(isSame) << "two of what is left were answered as the"
                             << " whole of them";
    });
}

/**
 * A place in the array that is not in it: the offset a read is asked to
 * start at is the one that is checked, and not the place the buffer itself
 * starts at in the array it is made over. What was checked was the second,
 * so an offset before the array was taken, and the copy wrote on one side
 * of what it was given.
 */
TEST(NioRegression, AnOffsetThatIsNotInTheArrayIsRefused)
{
    const Integer CAP = 8;

    WithEachKindOfBuffer(CAP, [&](IByteBuffer* buffer, Boolean /*direct*/) {
        for (Integer i = 0; i < CAP; i++) {
            ASSERT_EQ(NOERROR, buffer->Put(i, (Byte)(0x40 + i)));
        }
        ASSERT_EQ(NOERROR, AsBuffer(buffer)->SetPosition(0));

        const Integer OFFSETS[] = { -1, -4, -8, 4, 5, 100 };

        for (Integer offset : OFFSETS) {
            Array<Byte> dst(4);
            for (Integer i = 0; i < 4; i++) {
                dst[i] = (Byte)0xEE;
            }

            EXPECT_TRUE(FAILED(buffer->Get(dst, offset, 1)))
                      << "an offset of " << (long long)offset << " was taken";

            for (Integer i = 0; i < 4; i++) {
                EXPECT_EQ((Byte)0xEE, dst[i])
                          << "an offset of " << (long long)offset
                          << " wrote into the array";
            }
        }

        // Where it does fit, it is read: from the place it was asked for.
        ASSERT_EQ(NOERROR, AsBuffer(buffer)->SetPosition(2));
        Array<Byte> dst(4);
        for (Integer i = 0; i < 4; i++) {
            dst[i] = (Byte)0xEE;
        }
        ASSERT_EQ(NOERROR, buffer->Get(dst, 1, 2));
        EXPECT_EQ((Byte)0xEE, dst[0]);
        EXPECT_EQ((Byte)0x42, dst[1]);
        EXPECT_EQ((Byte)0x43, dst[2]);
        EXPECT_EQ((Byte)0xEE, dst[3]);
        EXPECT_EQ(4, PositionOf(AsBuffer(buffer)));
    });
}

/**
 * A length that is asked for in an Integer and does not fit in one: what is
 * refused is refused without an overflow on the way to refusing it. The sum
 * of an offset and a length was worked out in an Integer, and an Integer in
 * which the sum does not fit is not an answer - it is undefined behaviour.
 */
TEST(NioRegression, ALengthThatDoesNotFitInAnIntegerIsRefused)
{
    const Integer CAP = 8;

    struct Case
    {
        Integer offset;
        Integer length;
    };

    const Case CASES[] = {
        { INT_MAX, 1 }, { 1, INT_MAX }, { INT_MAX, INT_MAX },
        { INT_MAX - 1, 2 }, { 2, INT_MAX - 1 }, { INT_MIN, 0 },
        { 0, INT_MIN }, { INT_MIN, INT_MIN }, { INT_MIN, 1 }
    };

    WithEachKindOfBuffer(CAP, [&](IByteBuffer* buffer, Boolean /*direct*/) {
        for (const Case& one : CASES) {
            Array<Byte> dst(4);
            for (Integer i = 0; i < 4; i++) {
                dst[i] = (Byte)0xEE;
            }

            EXPECT_TRUE(FAILED(buffer->Get(dst, one.offset, one.length)))
                      << "offset " << (long long)one.offset << " length "
                      << (long long)one.length << " was taken";
            EXPECT_TRUE(FAILED(buffer->Put(dst, one.offset, one.length)))
                      << "offset " << (long long)one.offset << " length "
                      << (long long)one.length << " was taken";

            for (Integer i = 0; i < 4; i++) {
                EXPECT_EQ((Byte)0xEE, dst[i])
                          << "offset " << (long long)one.offset << " length "
                          << (long long)one.length << " wrote into the array";
            }

            ExpectWhole(AsBuffer(buffer));
        }
    });
}

}  // namespace

/**
 * Written through what is not there. What a buffered writer writes through
 * is what it writes to, and it is also the thing it locks: it asks for both,
 * and asking about a writer that is not there used to be answered with a
 * writer whose lock is not there - which is not found out until something is
 * written through it.
 */
TEST(StreamBoundary, WrittenThroughWhatIsNotThere)
{
    AutoPtr<como::io::IWriter> none;
    EXPECT_NE(NOERROR, como::io::CBufferedWriter::New(
            nullptr, como::io::IID_IWriter, (IInterface**)&none));
    EXPECT_EQ(nullptr, none.Get());

    // Room that is no room at all is answered as well, and what is not there
    // is not a writer either way.
    AutoPtr<como::io::IWriter> refused;
    EXPECT_NE(NOERROR, como::io::CBufferedWriter::New(
            nullptr, 0, como::io::IID_IWriter, (IInterface**)&refused));
    EXPECT_EQ(nullptr, refused.Get());
}

/**
 * Read into a place that is not in it, asked in the widest numbers there are.
 * The place and the number are added together before the sum is compared
 * with the length of the buffer, and the sum of the two widest there is does
 * not fit in a signed one: what comes out of adding them is a negative
 * number, which answers that the place is within the buffer.
 */
TEST(StreamBoundary, ReadIntoAPlaceThatIsNotInIt)
{
    AutoPtr<como::io::IInputStream> source;
    ASSERT_EQ(NOERROR, como::io::CByteArrayInputStream::New(
            Array<Byte>(0), como::io::IID_IInputStream, (IInterface**)&source));
    ASSERT_NE(nullptr, source.Get());

    AutoPtr<como::io::IPushbackInputStream> stream;
    ASSERT_EQ(NOERROR, como::io::CPushbackInputStream::New(
            source, como::io::IID_IPushbackInputStream, (IInterface**)&stream));
    ASSERT_NE(nullptr, stream.Get());

    AutoPtr<como::io::IInputStream> asStream = como::io::IInputStream::Probe(stream);
    ASSERT_NE(nullptr, asStream.Get());

    Array<Byte> buffer(10);
    Integer number = -1;
    EXPECT_NE(NOERROR, asStream->Read(buffer, 9, INT32_MAX, number));
    EXPECT_NE(NOERROR, asStream->Read(buffer, INT32_MAX, 1, number));
    EXPECT_NE(NOERROR, asStream->Read(buffer, INT32_MAX, INT32_MAX, number));
}

/**
 * Written from a place that is not in it, asked in the widest numbers there
 * are. The place it starts at and the number of chars to take are added
 * together before the sum is compared with the length of the buffer, and the
 * sum of the two widest there is does not fit in a signed one: what comes out
 * of adding them is a negative number, which answers that the place is within
 * the buffer.
 */
TEST(StreamBoundary, WrittenFromAPlaceThatIsNotInIt)
{
    Array<Char> what(10);
    for (Integer i = 0;  i < 10;  i++) {
        what.Set(i, (Char)('a' + i));
    }

    AutoPtr<como::io::IWriter> writer;
    ASSERT_EQ(NOERROR, como::io::CStringWriter::New(
            como::io::IID_IWriter, (IInterface**)&writer));
    ASSERT_NE(nullptr, writer.Get());
    EXPECT_NE(NOERROR, writer->Write(what, 9, INT32_MAX));

    // The same question put to a writer that writes through another one.
    AutoPtr<como::io::IWriter> buffered;
    ASSERT_EQ(NOERROR, como::io::CBufferedWriter::New(
            writer, como::io::IID_IWriter, (IInterface**)&buffered));
    ASSERT_NE(nullptr, buffered.Get());
    EXPECT_NE(NOERROR, buffered->Write(what, 9, INT32_MAX));
}

/**
 * A reader over an array, asked for more than there is. The contract says
 * two things of `offset + length`, and they are not one thing: running past
 * the end of the array is not refused - what may be read out of it is then
 * the chars up to the end, fewer than were asked for - while not fitting in
 * an Integer at all is refused. Neither could be asked of a signed sum while
 * it was asked: whether a wrapped sum came out negative is not a question
 * that survives -O2.
 */
TEST(StreamBoundary, ReadOverAnArrayAskedForMoreThanThereIs)
{
    Array<Char> what(100);
    for (Integer i = 0;  i < 100;  i++) {
        what.Set(i, (Char)('a' + i % 26));
    }

    // Runs past the end, and is clamped rather than refused: fifty chars
    // were left of it, and fifty is what it gives.
    AutoPtr<como::io::IReader> clamped;
    ASSERT_EQ(NOERROR, como::io::CCharArrayReader::New(
            what, 50, 1000, como::io::IID_IReader, (IInterface**)&clamped));
    ASSERT_NE(nullptr, clamped.Get());

    Integer given = 0;
    Integer c = 0;
    while (NOERROR == clamped->Read(c) && -1 != c && given < 200) {
        given++;
    }
    EXPECT_EQ(50, given);

    // Does not fit in an Integer at all: refused, and nothing handed back.
    AutoPtr<como::io::IReader> refused;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, como::io::CCharArrayReader::New(
            what, 50, INT32_MAX, como::io::IID_IReader, (IInterface**)&refused));
    EXPECT_EQ(nullptr, refused.Get());

    // What fits is taken as it is, and the whole array is still readable.
    AutoPtr<como::io::IReader> whole;
    ASSERT_EQ(NOERROR, como::io::CCharArrayReader::New(
            what, 0, 100, como::io::IID_IReader, (IInterface**)&whole));
    ASSERT_NE(nullptr, whole.Get());
    given = 0;
    while (NOERROR == whole->Read(c) && -1 != c && given < 200) {
        given++;
    }
    EXPECT_EQ(100, given);
}


/**
 * Where encoded bytes land, and where the buffer is then left saying they are.
 *
 * An encoder is given the buffer to write into, and it writes at that buffer's
 * own position - not at the front of the array standing behind it. What the
 * native side answers back with has to be read the way the reader here reads
 * it: the place in the array it reached, not how far it travelled. Ordinarily
 * the two are the same number, because a buffer usually begins where its array
 * does; a slice is the case where it does not, and only one of the two readings
 * then puts the position where the bytes actually went.
 */
TEST(CharsetBoundary, WhatIsEncodedLandsWhereTheBufferSaysItIs)
{
    AutoPtr<ICharset> utf8;
    ASSERT_EQ(NOERROR, Charset::ForName(String("UTF-8"), utf8));
    ASSERT_TRUE(nullptr != utf8.Get());

    AutoPtr<ICharsetEncoder> encoder;
    ASSERT_EQ(NOERROR, utf8->NewEncoder(encoder));
    ASSERT_TRUE(nullptr != encoder.Get());

    // "eA": in UTF-8 the first of these is two bytes and the second is one,
    // so three bytes come of the two of them.
    Array<Char> letters = Array<Char>{(Char)0x00E9, (Char)0x0041};
    ICharBuffer* lettersBuf = nullptr;
    ASSERT_EQ(NOERROR, CharBuffer::Wrap(letters, 0, letters.GetLength(),
                                        &lettersBuf));
    ASSERT_TRUE(nullptr != lettersBuf);

    const Integer GAP = 3;
    Array<Byte> backing = Array<Byte>(GAP + 16);
    for (Integer i = 0; i < backing.GetLength(); i++) {
        backing[i] = 0x7F;   // a value nothing here is going to write
    }

    IByteBuffer* wholeBuf = nullptr;
    ASSERT_EQ(NOERROR, ByteBufferFactory::Wrap(backing, 0, backing.GetLength(),
                                               &wholeBuf));
    ASSERT_TRUE(nullptr != wholeBuf);
    AutoPtr<IByteBuffer> whole(wholeBuf);
    ASSERT_EQ(NOERROR, AsBuffer(whole)->SetPosition(GAP));

    AutoPtr<IByteBuffer> room;
    ASSERT_EQ(NOERROR, whole->Slice(room));
    ASSERT_TRUE(nullptr != room.Get());

    // What makes this worth asking: the buffer really does begin somewhere
    // other than where its array does.
    Integer offset = -1;
    ASSERT_EQ(NOERROR, AsBuffer(room)->GetArrayOffset(offset));
    ASSERT_EQ(GAP, offset);
    ASSERT_EQ(0, PositionOf(AsBuffer(room)));

    AutoPtr<ICoderResult> result;
    ASSERT_EQ(NOERROR, encoder->Encode(lettersBuf, room.Get(), true, result));
    ASSERT_TRUE(nullptr != result.Get());

    Boolean overflow = true, underflow = false;
    result->IsOverflow(overflow);
    result->IsUnderflow(underflow);
    ASSERT_FALSE(overflow);
    ASSERT_TRUE(underflow);

    // Three bytes were made of it. The position counts from where the buffer
    // begins, not from where its array does, so it has to read three - while
    // the bytes themselves are three bytes further into the array than that.
    const Integer ENCODED = 3;
    EXPECT_EQ(ENCODED, PositionOf(AsBuffer(room)));

    EXPECT_EQ((Byte)0xC3, backing[GAP]);
    EXPECT_EQ((Byte)0xA9, backing[GAP + 1]);
    EXPECT_EQ((Byte)0x41, backing[GAP + 2]);

    // And nothing either side of them was touched.
    for (Integer i = 0; i < backing.GetLength(); i++) {
        if ((i >= GAP) && (i < GAP + ENCODED)) {
            continue;
        }
        EXPECT_EQ(0x7F, backing[i]) << "byte " << (long long)i;
    }
}
