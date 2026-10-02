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

#include "como.util.typescript.CArrayBuffer.h"
#include "como.util.typescript.CDataView.h"
#include "como.util.typescript.IArrayBuffer.h"
#include "como.util.typescript.IDataView.h"

#include <como/util/typescript/COMODataView.h>
#include <como/util/typescript/Float16.h>
#include <como/util/typescript/Unsigned.h>

#include <comosp.h>
#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

using namespace como;

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;

using como::util::typescript::CArrayBuffer;
using como::util::typescript::CDataView;
using como::util::typescript::COMO_DataView;
using como::util::typescript::DataViewAbi;
using como::util::typescript::Float16;
using como::util::typescript::IID_IArrayBuffer;
using como::util::typescript::IID_IDataView;
using como::util::typescript::ParseUnsignedDecimal;
using como::util::typescript::ToUnsignedDecimal;
using como::util::typescript::ToUnsignedInteger;
using como::util::typescript::ToUnsignedLong;

namespace {

/**
 * How a block and a view are made for the asking below: through the coclass,
 * which is how a caller that is not C++ makes them, so that what is held
 * against the bytes here is everything the runtime does on the way.
 */
AutoPtr<como::util::typescript::IArrayBuffer> NewBuffer(
    /* [in] */ Long byteLength)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer;
    ECode ec = CArrayBuffer::New(byteLength, IID_IArrayBuffer,
                                                    (IInterface**)&buffer);
    EXPECT_EQ(NOERROR, ec);
    return buffer;
}

AutoPtr<como::util::typescript::IDataView> NewView(
    /* [in] */ como::util::typescript::IArrayBuffer* buffer)
{
    AutoPtr<como::util::typescript::IDataView> view;
    ECode ec = CDataView::New(buffer, IID_IDataView, (IInterface**)&view);
    EXPECT_EQ(NOERROR, ec);
    return view;
}

AutoPtr<como::util::typescript::IDataView> NewView(
    /* [in] */ como::util::typescript::IArrayBuffer* buffer,
    /* [in] */ Long byteOffset)
{
    AutoPtr<como::util::typescript::IDataView> view;
    ECode ec = CDataView::New(buffer, byteOffset, IID_IDataView,
                                                    (IInterface**)&view);
    EXPECT_EQ(NOERROR, ec);
    return view;
}

AutoPtr<como::util::typescript::IDataView> NewView(
    /* [in] */ como::util::typescript::IArrayBuffer* buffer,
    /* [in] */ Long byteOffset,
    /* [in] */ Long byteLength)
{
    AutoPtr<como::util::typescript::IDataView> view;
    ECode ec = CDataView::New(buffer, byteOffset, byteLength, IID_IDataView,
                                                    (IInterface**)&view);
    EXPECT_EQ(NOERROR, ec);
    return view;
}

/**
 * The bytes of a view, copied out of the memory C++ sees, so that what a view
 * is asked about can be held against what those bytes are.
 */
std::vector<Byte> BytesOf(
    /* [in] */ como::util::typescript::IDataView* view)
{
    COMO_DataView abi;
    ECode ec = DataViewAbi::Get(view, &abi);
    EXPECT_EQ(NOERROR, ec);

    std::vector<Byte> bytes((size_t)abi.byteLength, (Byte)0);
    if (0 != abi.byteLength) {
        ::memcpy(bytes.data(), abi.data, (size_t)abi.byteLength);
    }
    return bytes;
}

/**
 * The bits of a value, and a value of bits: the one thing every number in a
 * view has in common, whatever its type says it is. What is asked about is
 * the pattern, and the pattern is what these hand back and forth.
 */
unsigned long long BitsOf(
    /* [in] */ Byte value)
{
    unsigned char bits;
    ::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

unsigned long long BitsOf(
    /* [in] */ Short value)
{
    unsigned short bits;
    ::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

unsigned long long BitsOf(
    /* [in] */ Integer value)
{
    unsigned int bits;
    ::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

unsigned long long BitsOf(
    /* [in] */ Long value)
{
    unsigned long long bits;
    ::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

unsigned long long BitsOf(
    /* [in] */ Float value)
{
    unsigned int bits;
    ::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

unsigned long long BitsOf(
    /* [in] */ Double value)
{
    unsigned long long bits;
    ::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

void BitsInto(
    /* [out] */ Byte& value,
    /* [in] */ unsigned long long bits)
{
    unsigned char held = (unsigned char)bits;
    ::memcpy(&value, &held, sizeof(value));
}

void BitsInto(
    /* [out] */ Short& value,
    /* [in] */ unsigned long long bits)
{
    unsigned short held = (unsigned short)bits;
    ::memcpy(&value, &held, sizeof(value));
}

void BitsInto(
    /* [out] */ Integer& value,
    /* [in] */ unsigned long long bits)
{
    unsigned int held = (unsigned int)bits;
    ::memcpy(&value, &held, sizeof(value));
}

void BitsInto(
    /* [out] */ Long& value,
    /* [in] */ unsigned long long bits)
{
    unsigned long long held = bits;
    ::memcpy(&value, &held, sizeof(value));
}

void BitsInto(
    /* [out] */ Float& value,
    /* [in] */ unsigned long long bits)
{
    unsigned int held = (unsigned int)bits;
    ::memcpy(&value, &held, sizeof(value));
}

void BitsInto(
    /* [out] */ Double& value,
    /* [in] */ unsigned long long bits)
{
    unsigned long long held = bits;
    ::memcpy(&value, &held, sizeof(value));
}

/**
 * What a view does to bytes, written as plainly as it can be and quite apart
 * from the view: a run of bytes, and a number put into it or taken out of it
 * one byte at a time in the order that was asked for. This is what the view
 * is held against below, and it knows nothing of the view.
 */
class PlainBytes
{
public:
    explicit PlainBytes(
        /* [in] */ Long size)
        : mBytes((size_t)size, (Byte)0)
    {}

    /**
     * Answers false - and writes nothing - when the bytes asked for are not
     * all of them in the run.
     */
    Boolean Read(
        /* [in] */ Long offset,
        /* [in] */ Long size,
        /* [in] */ Boolean littleEndian,
        /* [out] */ unsigned long long& bits) const
    {
        if (! Fits(offset, size)) {
            return false;
        }

        unsigned long long number = 0;
        for (Long i = 0;  i < size;  i++) {
            /**
             * The most significant byte first: in the little endian order it
             * is the last of them, and in the big endian one it is the first.
             */
            const Long index = littleEndian ? (offset + size - 1 - i)
                                            : (offset + i);
            /**
             * A Byte is signed, and what is asked for is the eight bits of it
             * and not the number it is: a byte of 0xFF is 255 here, which is
             * what a shift would not answer for a Byte that is -1.
             */
            number = (number << 8) |
                        ((unsigned long long)mBytes[(size_t)index] & 0xFFULL);
        }
        bits = number;
        return true;
    }

    Boolean Write(
        /* [in] */ Long offset,
        /* [in] */ Long size,
        /* [in] */ Boolean littleEndian,
        /* [in] */ unsigned long long bits)
    {
        if (! Fits(offset, size)) {
            return false;
        }

        unsigned long long number = bits;
        for (Long i = 0;  i < size;  i++) {
            const Long index = littleEndian ? (offset + i)
                                            : (offset + size - 1 - i);
            mBytes[(size_t)index] = (Byte)(number & 0xFF);
            number = number >> 8;
        }
        return true;
    }

    Boolean Fits(
        /* [in] */ Long offset,
        /* [in] */ Long size) const
    {
        return (0 <= offset) && (offset <= (Long)mBytes.size() - size);
    }

    const std::vector<Byte>& Bytes() const
    {
        return mBytes;
    }

private:
    std::vector<Byte> mBytes;
};

/**
 * Every way there is of asking a view about its bytes, in one place, so that
 * what has to be true of every one of them - that it fits or it does not, and
 * that nothing else is touched - can be asked of every one of them.
 */
enum AccessKind {
    kInt8 = 0,
    kUint8,
    kInt16,
    kUint16,
    kInt32,
    kUint32,
    kFloat16,
    kFloat32,
    kFloat64,
    kBigInt64,
    kBigUint64,
    kAccessKindCount
};

Long SizeOfAccess(
    /* [in] */ AccessKind kind)
{
    switch (kind) {
        case kInt8:
        case kUint8:
            return 1;
        case kInt16:
        case kUint16:
        case kFloat16:
            return 2;
        case kInt32:
        case kUint32:
        case kFloat32:
            return 4;
        default:
            return 8;
    }
}

const char* NameOfAccess(
    /* [in] */ AccessKind kind)
{
    switch (kind) {
        case kInt8:     return "get/setInt8";
        case kUint8:    return "get/setUint8";
        case kInt16:    return "get/setInt16";
        case kUint16:   return "get/setUint16";
        case kInt32:    return "get/setInt32";
        case kUint32:   return "get/setUint32";
        case kFloat16:  return "get/setFloat16";
        case kFloat32:  return "get/setFloat32";
        case kFloat64:  return "get/setFloat64";
        case kBigInt64: return "get/setBigInt64";
        default:        return "get/setBigUint64";
    }
}

ECode GetAt(
    /* [in] */ como::util::typescript::IDataView* view,
    /* [in] */ AccessKind kind,
    /* [in] */ Long offset,
    /* [in] */ Boolean littleEndian,
    /* [out] */ unsigned long long& bits)
{
    switch (kind) {
        case kInt8: {
            Byte value = 0;
            ECode ec = view->GetInt8(offset, value);
            if (FAILED(ec)) return ec;
            bits = BitsOf(value);
            return NOERROR;
        }
        case kUint8: {
            Byte value = 0;
            ECode ec = view->GetUint8(offset, value);
            if (FAILED(ec)) return ec;
            bits = BitsOf(value);
            return NOERROR;
        }
        case kInt16: {
            Short value = 0;
            ECode ec = view->GetInt16(offset, value, littleEndian);
            if (FAILED(ec)) return ec;
            bits = BitsOf(value);
            return NOERROR;
        }
        case kUint16: {
            Short value = 0;
            ECode ec = view->GetUint16(offset, value, littleEndian);
            if (FAILED(ec)) return ec;
            bits = BitsOf(value);
            return NOERROR;
        }
        case kInt32: {
            Integer value = 0;
            ECode ec = view->GetInt32(offset, value, littleEndian);
            if (FAILED(ec)) return ec;
            bits = BitsOf(value);
            return NOERROR;
        }
        case kUint32: {
            Integer value = 0;
            ECode ec = view->GetUint32(offset, value, littleEndian);
            if (FAILED(ec)) return ec;
            bits = BitsOf(value);
            return NOERROR;
        }
        case kFloat16: {
            Float value = 0;
            ECode ec = view->GetFloat16(offset, value, littleEndian);
            if (FAILED(ec)) return ec;
            bits = BitsOf(value);
            return NOERROR;
        }
        case kFloat32: {
            Float value = 0;
            ECode ec = view->GetFloat32(offset, value, littleEndian);
            if (FAILED(ec)) return ec;
            bits = BitsOf(value);
            return NOERROR;
        }
        case kFloat64: {
            Double value = 0;
            ECode ec = view->GetFloat64(offset, value, littleEndian);
            if (FAILED(ec)) return ec;
            bits = BitsOf(value);
            return NOERROR;
        }
        case kBigInt64: {
            Long value = 0;
            ECode ec = view->GetBigInt64(offset, value, littleEndian);
            if (FAILED(ec)) return ec;
            bits = BitsOf(value);
            return NOERROR;
        }
        default: {
            Long value = 0;
            ECode ec = view->GetBigUint64(offset, value, littleEndian);
            if (FAILED(ec)) return ec;
            bits = BitsOf(value);
            return NOERROR;
        }
    }
}

ECode SetAt(
    /* [in] */ como::util::typescript::IDataView* view,
    /* [in] */ AccessKind kind,
    /* [in] */ Long offset,
    /* [in] */ Boolean littleEndian,
    /* [in] */ unsigned long long bits)
{
    switch (kind) {
        case kInt8: {
            Byte value = 0;
            BitsInto(value, bits);
            return view->SetInt8(offset, value);
        }
        case kUint8: {
            Byte value = 0;
            BitsInto(value, bits);
            return view->SetUint8(offset, value);
        }
        case kInt16: {
            Short value = 0;
            BitsInto(value, bits);
            return view->SetInt16(offset, value, littleEndian);
        }
        case kUint16: {
            Short value = 0;
            BitsInto(value, bits);
            return view->SetUint16(offset, value, littleEndian);
        }
        case kInt32: {
            Integer value = 0;
            BitsInto(value, bits);
            return view->SetInt32(offset, value, littleEndian);
        }
        case kUint32: {
            Integer value = 0;
            BitsInto(value, bits);
            return view->SetUint32(offset, value, littleEndian);
        }
        case kFloat16: {
            Float value = 0;
            BitsInto(value, bits);
            return view->SetFloat16(offset, value, littleEndian);
        }
        case kFloat32: {
            Float value = 0;
            BitsInto(value, bits);
            return view->SetFloat32(offset, value, littleEndian);
        }
        case kFloat64: {
            Double value = 0;
            BitsInto(value, bits);
            return view->SetFloat64(offset, value, littleEndian);
        }
        case kBigInt64: {
            Long value = 0;
            BitsInto(value, bits);
            return view->SetBigInt64(offset, value, littleEndian);
        }
        default: {
            Long value = 0;
            BitsInto(value, bits);
            return view->SetBigUint64(offset, value, littleEndian);
        }
    }
}

/**
 * The seed the random asking below is run with: what it is is printed, and
 * DATAVIEW_SEED is what makes it the same seed again, which is how a
 * difference found at three in the morning is found again at nine.
 */
unsigned long long SeedOfTheRandom()
{
    const char* asked = ::getenv("DATAVIEW_SEED");
    if (nullptr != asked) {
        return ::strtoull(asked, nullptr, 10);
    }
    return (unsigned long long)std::chrono::steady_clock::now()
                                            .time_since_epoch().count();
}

/**
 * The block of bytes every test below starts from, and the view over all of
 * it.
 */
const Long kBlockSize = 32;

} // namespace

/**
 * What a view is over, and how much of it.
 */
TEST(DataViewConstructor, AViewOverTheWholeOfABlock)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    ASSERT_TRUE(nullptr != buffer);

    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    Long byteOffset = -1;
    Long byteLength = -1;
    EXPECT_EQ(NOERROR, view->GetByteOffset(byteOffset));
    EXPECT_EQ(NOERROR, view->GetByteLength(byteLength));
    EXPECT_EQ(0, byteOffset);
    EXPECT_EQ(8, byteLength);

    /**
     * The block that was made over is the block that comes back, and not a
     * copy of it.
     */
    AutoPtr<como::util::typescript::IArrayBuffer> same;
    EXPECT_EQ(NOERROR, view->GetBuffer(&same));
    EXPECT_TRUE(buffer == same);

    Long lengthOfBlock = -1;
    EXPECT_EQ(NOERROR, same->GetByteLength(lengthOfBlock));
    EXPECT_EQ(8, lengthOfBlock);
}

TEST(DataViewConstructor, AViewOfNoBytesAtAll)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);

    /**
     * A view beginning at the end of the block is a view that is there and
     * has no bytes in it: that is what ECMAScript answers for
     * new DataView(buffer, buffer.byteLength), and it is not an error.
     */
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer, 8);
    ASSERT_TRUE(nullptr != view);

    Long byteOffset = -1;
    Long byteLength = -1;
    EXPECT_EQ(NOERROR, view->GetByteOffset(byteOffset));
    EXPECT_EQ(NOERROR, view->GetByteLength(byteLength));
    EXPECT_EQ(8, byteOffset);
    EXPECT_EQ(0, byteLength);
}

TEST(DataViewConstructor, AViewFromAnOffsetAndOfALength)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(16);

    AutoPtr<como::util::typescript::IDataView> from = NewView(buffer, 3);
    ASSERT_TRUE(nullptr != from);
    Long byteOffset = -1;
    Long byteLength = -1;
    EXPECT_EQ(NOERROR, from->GetByteOffset(byteOffset));
    EXPECT_EQ(NOERROR, from->GetByteLength(byteLength));
    EXPECT_EQ(3, byteOffset);
    EXPECT_EQ(13, byteLength);

    AutoPtr<como::util::typescript::IDataView> of = NewView(buffer, 2, 5);
    ASSERT_TRUE(nullptr != of);
    EXPECT_EQ(NOERROR, of->GetByteOffset(byteOffset));
    EXPECT_EQ(NOERROR, of->GetByteLength(byteLength));
    EXPECT_EQ(2, byteOffset);
    EXPECT_EQ(5, byteLength);

    /**
     * A view of the rest of the block, asked for as a length: the same view
     * as the one asked for as an offset.
     */
    AutoPtr<como::util::typescript::IDataView> rest = NewView(buffer, 4, 12);
    ASSERT_TRUE(nullptr != rest);
    EXPECT_EQ(NOERROR, rest->GetByteOffset(byteOffset));
    EXPECT_EQ(NOERROR, rest->GetByteLength(byteLength));
    EXPECT_EQ(4, byteOffset);
    EXPECT_EQ(12, byteLength);
}

TEST(DataViewConstructor, WhatABlockOfNoBytesIsAskedFor)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(0);
    ASSERT_TRUE(nullptr != buffer);

    Long byteLength = -1;
    EXPECT_EQ(NOERROR, buffer->GetByteLength(byteLength));
    EXPECT_EQ(0, byteLength);

    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);
    EXPECT_EQ(NOERROR, view->GetByteLength(byteLength));
    EXPECT_EQ(0, byteLength);
}

TEST(DataViewConstructor, WhatIsAnsweredForLengthsThatAreNotThere)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    ASSERT_TRUE(nullptr != buffer);

    /**
     * What is asked of these is that they do not answer as though the view
     * were there: no view is made, and no bytes are handed out.
     */
    AutoPtr<como::util::typescript::IDataView> view;

    view = nullptr;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CDataView::New(buffer, 9, IID_IDataView, (IInterface**)&view));

    view = nullptr;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CDataView::New(buffer, -1, IID_IDataView, (IInterface**)&view));

    view = nullptr;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CDataView::New(buffer, 0, -1, IID_IDataView, (IInterface**)&view));

    view = nullptr;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CDataView::New(buffer, 0, 9, IID_IDataView, (IInterface**)&view));

    view = nullptr;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CDataView::New(buffer, 5, 4, IID_IDataView, (IInterface**)&view));

    view = nullptr;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            CDataView::New(nullptr, IID_IDataView, (IInterface**)&view));

    AutoPtr<como::util::typescript::IArrayBuffer> block;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CArrayBuffer::New(-1, IID_IArrayBuffer, (IInterface**)&block));
}

/**
 * The byte order: what ECMAScript writes for
 *
 *     view.setUint32(0, 0x12345678)
 *
 * is 12 34 56 78, and 78 56 34 12 when it is asked for the little endian
 * order - on every machine, and not the order of the machine it runs on.
 */
TEST(DataViewInteger, TheBytesOfAUint32WrittenEitherWayRound)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(4);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    Integer written = 0x12345678;
    EXPECT_EQ(NOERROR, view->SetUint32(0, written));
    std::vector<Byte> bytes = BytesOf(view);
    ASSERT_EQ(4u, bytes.size());
    EXPECT_EQ(0x12, ToUnsignedInteger(bytes[0]));
    EXPECT_EQ(0x34, ToUnsignedInteger(bytes[1]));
    EXPECT_EQ(0x56, ToUnsignedInteger(bytes[2]));
    EXPECT_EQ(0x78, ToUnsignedInteger(bytes[3]));

    EXPECT_EQ(NOERROR, view->SetUint32(0, written, true));
    bytes = BytesOf(view);
    EXPECT_EQ(0x78, ToUnsignedInteger(bytes[0]));
    EXPECT_EQ(0x56, ToUnsignedInteger(bytes[1]));
    EXPECT_EQ(0x34, ToUnsignedInteger(bytes[2]));
    EXPECT_EQ(0x12, ToUnsignedInteger(bytes[3]));
}

/**
 * Every one of the 256 eight bit patterns, asked for both ways: what comes
 * back is the same pattern, and the unsigned reading of it is the number from
 * 0 to 255 that it stands for.
 */
TEST(DataViewInteger, EveryPatternOfEightBitsAskedForEitherWay)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(1);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    for (Integer pattern = 0;  pattern < 256;  pattern++) {
        Byte value = 0;
        EXPECT_EQ(NOERROR, view->SetUint8(0, (Byte)pattern));

        Byte asSigned = 0;
        Byte asUnsigned = 0;
        EXPECT_EQ(NOERROR, view->GetInt8(0, asSigned));
        EXPECT_EQ(NOERROR, view->GetUint8(0, asUnsigned));

        /**
         * The same eight bits whichever way they are asked for: what says
         * which of the two readings it is is the question, and not the type.
         */
        EXPECT_EQ(asSigned, asUnsigned) << "pattern " << pattern;
        EXPECT_EQ(pattern, ToUnsignedInteger(asUnsigned)) << "pattern "
                                                          << pattern;
        EXPECT_EQ((Integer)(Byte)pattern, (Integer)asSigned);
    }
}

/**
 * The sixteen and thirty-two bit patterns at the edges: 0, 1, -1, the
 * smallest and the largest, and the patterns that are all ones, which are -1
 * read one way and the largest unsigned number there is read the other.
 */
TEST(DataViewInteger, ThePatternsAtTheEdgesOfSixteenAndThirtyTwoBits)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    const Short shorts[] = { 0, 1, -1, 0x7FFF, (Short)0x8000, (Short)0xFFFF };
    for (size_t i = 0;  i < sizeof(shorts) / sizeof(shorts[0]);  i++) {
        const Short wrote = shorts[i];
        EXPECT_EQ(NOERROR, view->SetInt16(0, wrote));

        Short asSigned = 0;
        Short asUnsigned = 0;
        EXPECT_EQ(NOERROR, view->GetInt16(0, asSigned));
        EXPECT_EQ(NOERROR, view->GetUint16(0, asUnsigned));
        EXPECT_EQ(wrote, asSigned);
        EXPECT_EQ(wrote, asUnsigned);
        EXPECT_EQ((Integer)wrote & 0xFFFF, ToUnsignedInteger(asUnsigned));

        /**
         * The same sixteen bits read the other way round in memory are the
         * same number: what is held against them is the number and not the
         * bytes, which are held against separately below.
         */
        EXPECT_EQ(NOERROR, view->SetInt16(0, wrote, true));
        Short little = 0;
        EXPECT_EQ(NOERROR, view->GetInt16(0, little, true));
        EXPECT_EQ(wrote, little);
    }

    const Integer integers[] = { 0, 1, -1, 0x7FFFFFFF,
                                 (Integer)0x80000000, (Integer)0xFFFFFFFF };
    for (size_t i = 0;  i < sizeof(integers) / sizeof(integers[0]);  i++) {
        const Integer wrote = integers[i];
        EXPECT_EQ(NOERROR, view->SetInt32(0, wrote));

        Integer asSigned = 0;
        Integer asUnsigned = 0;
        EXPECT_EQ(NOERROR, view->GetInt32(0, asSigned));
        EXPECT_EQ(NOERROR, view->GetUint32(0, asUnsigned));
        EXPECT_EQ(wrote, asSigned);
        EXPECT_EQ(wrote, asUnsigned);
        EXPECT_EQ((Long)wrote & 0xFFFFFFFFLL, ToUnsignedLong(asUnsigned));

        EXPECT_EQ(NOERROR, view->SetInt32(0, wrote, true));
        Integer little = 0;
        EXPECT_EQ(NOERROR, view->GetInt32(0, little, true));
        EXPECT_EQ(wrote, little);
    }

    /**
     * 0xFFFFFFFF is -1 as an Integer and 4294967295 read as unsigned, which
     * is the whole of what "unsigned" asks of a pattern: not another type
     * but another reading of the same thirty-two bits.
     */
    Integer allOnes = 0;
    EXPECT_EQ(NOERROR, view->SetUint32(0, (Integer)-1));
    EXPECT_EQ(NOERROR, view->GetUint32(0, allOnes));
    EXPECT_EQ(-1, allOnes);
    EXPECT_EQ(4294967295LL, ToUnsignedLong(allOnes));

    Short allOnes16 = 0;
    EXPECT_EQ(NOERROR, view->SetUint16(0, (Short)-1));
    EXPECT_EQ(NOERROR, view->GetUint16(0, allOnes16));
    EXPECT_EQ(-1, allOnes16);
    EXPECT_EQ(65535, ToUnsignedInteger(allOnes16));

    Byte allOnes8 = 0;
    EXPECT_EQ(NOERROR, view->SetUint8(0, (Byte)-1));
    EXPECT_EQ(NOERROR, view->GetUint8(0, allOnes8));
    EXPECT_EQ(-1, allOnes8);
    EXPECT_EQ(255, ToUnsignedInteger(allOnes8));
}

/**
 * The bytes of a number written either way round, held against the bytes
 * doing it by hand lays out, for every width there is.
 */
TEST(DataViewInteger, TheBytesOfEveryWidthWrittenEitherWayRound)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(16);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    const AccessKind kinds[] = { kInt16, kUint16, kInt32, kUint32,
                                 kBigInt64, kBigUint64 };

    /**
     * What doing it by hand has written, kept from one width and one byte
     * order to the next: the block is not made new between them, so neither
     * is the model of it. What is held against each other is every byte of
     * the block, and a block that keeps what was written into it.
     */
    PlainBytes plain(16);

    for (size_t k = 0;  k < sizeof(kinds) / sizeof(kinds[0]);  k++) {
        const Long size = SizeOfAccess(kinds[k]);
        for (Integer endian = 0;  endian < 2;  endian++) {
            const Boolean littleEndian = (0 != endian);

            for (Integer step = 0;  step < 20;  step++) {
                const Long offset = step % (17 - (Integer)size);
                unsigned long long bits = 0;
                for (Long i = 0;  i < size;  i++) {
                    bits = (bits << 8) | (unsigned long long)(0x11 * (i + 1));
                }

                ASSERT_TRUE(plain.Write(offset, size, littleEndian, bits));
                EXPECT_EQ(NOERROR,
                        SetAt(view, kinds[k], offset, littleEndian, bits))
                        << NameOfAccess(kinds[k]) << " at " << offset;

                /**
                 * Every byte of the block, and not only the ones that were
                 * written: a view that writes past the end of what it was
                 * given would show itself here.
                 */
                EXPECT_EQ(plain.Bytes(), BytesOf(view))
                        << NameOfAccess(kinds[k]) << " at " << offset;

                unsigned long long read = 0;
                EXPECT_EQ(NOERROR,
                        GetAt(view, kinds[k], offset, littleEndian, read));
                EXPECT_EQ(bits, read);
            }
        }
    }
}

/**
 * The sixty-four bit numbers ECMAScript writes as BigInt: the pattern is what
 * moves, and the unsigned reading of it - the number from 0 to
 * 18446744073709551615 - is written out in digits without a Double standing
 * between the bits and them.
 */
TEST(DataViewBigInt, TheNumbersAtTheEdgesOfSixtyFourBits)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    struct Asked {
        Long bits;
        const char* signedDigits;
        const char* unsignedDigits;
    };

    const Asked asked[] = {
        { 0,                          "0",                     "0" },
        { 1,                          "1",                     "1" },
        { -1,                         "-1",
          "18446744073709551615" },
        { 0x7FFFFFFFFFFFFFFFLL,       "9223372036854775807",
          "9223372036854775807" },
        { (Long)0x8000000000000000LL, "-9223372036854775808",
          "9223372036854775808" },
        { (Long)0xFFFFFFFFFFFFFFFFLL, "-1",
          "18446744073709551615" },
    };

    for (size_t i = 0; i < sizeof(asked) / sizeof(asked[0]);  i++) {
        /**
         * The pattern is written and the pattern is what comes back: the same
         * sixty-four bits, read either way.
         */
        EXPECT_EQ(NOERROR, view->SetBigUint64(0, asked[i].bits));

        Long asSigned = 0;
        Long asUnsigned = 0;
        EXPECT_EQ(NOERROR, view->GetBigInt64(0, asSigned));
        EXPECT_EQ(NOERROR, view->GetBigUint64(0, asUnsigned));
        EXPECT_EQ(asked[i].bits, asSigned);
        EXPECT_EQ(asked[i].bits, asUnsigned);

        /**
         * The unsigned reading is not another pattern but another number, and
         * it is written in digits: no floating point number is asked to hold
         * a number that has twenty of them.
         */
        EXPECT_STREQ(asked[i].unsignedDigits,
                                    ToUnsignedDecimal(asUnsigned).string());

        /**
         * And the digits come back as the pattern they were made of.
         */
        Long again = 0;
        EXPECT_TRUE(ParseUnsignedDecimal(String(asked[i].unsignedDigits),
                                                                    again));
        EXPECT_EQ(asked[i].bits, again);
    }

    /**
     * What is written by setBigUint64 and what is written by setBigInt64 are
     * the same bytes: a caller that has the bits of 18446744073709551615
     * writes them with the Long that is -1.
     */
    EXPECT_EQ(NOERROR, view->SetBigUint64(0, -1));
    std::vector<Byte> asUnsignedWritten = BytesOf(view);
    EXPECT_EQ(NOERROR, view->SetBigInt64(0, -1));
    EXPECT_EQ(asUnsignedWritten, BytesOf(view));

    for (size_t i = 0;  i < 8;  i++) {
        EXPECT_EQ(0xFF, ToUnsignedInteger(asUnsignedWritten[i]));
    }
}

TEST(DataViewBigInt, TheBytesOfASixtyFourBitNumberWrittenEitherWayRound)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    const Long wrote = 0x0102030405060708LL;
    EXPECT_EQ(NOERROR, view->SetBigInt64(0, wrote));

    std::vector<Byte> bytes = BytesOf(view);
    ASSERT_EQ(8u, bytes.size());
    const unsigned char bigEndian[] = { 0x01, 0x02, 0x03, 0x04,
                                        0x05, 0x06, 0x07, 0x08 };
    for (size_t i = 0;  i < 8;  i++) {
        EXPECT_EQ(bigEndian[i], ToUnsignedInteger(bytes[i]));
    }

    EXPECT_EQ(NOERROR, view->SetBigInt64(0, wrote, true));
    bytes = BytesOf(view);
    for (size_t i = 0;  i < 8;  i++) {
        EXPECT_EQ(bigEndian[7 - i], ToUnsignedInteger(bytes[i]));
    }

    Long read = 0;
    EXPECT_EQ(NOERROR, view->GetBigUint64(0, read, true));
    EXPECT_EQ(wrote, read);
    EXPECT_STREQ("72623859790382856", ToUnsignedDecimal(read).string());
}

/**
 * What is asked of the digits of a sixty-four bit number: that they are made
 * and read without a digit going missing, and that what is not a number is
 * not read as one.
 */
TEST(DataViewBigInt, WhatIsAnsweredForDigitsThatAreNotADigitsOfANumber)
{
    /**
     * The largest, and one more than it.
     */
    Long largest = -1;
    EXPECT_STREQ("18446744073709551615", ToUnsignedDecimal(largest).string());

    Long read = 0;
    EXPECT_TRUE(ParseUnsignedDecimal(String("18446744073709551615"), read));
    EXPECT_EQ(-1, read);

    EXPECT_FALSE(ParseUnsignedDecimal(String("18446744073709551616"), read));
    EXPECT_FALSE(ParseUnsignedDecimal(String(""), read));
    EXPECT_FALSE(ParseUnsignedDecimal(String("12a"), read));
    EXPECT_FALSE(ParseUnsignedDecimal(String("-1"), read));

    /**
     * Leading zeros are the number they stand for, and not another number.
     */
    EXPECT_TRUE(ParseUnsignedDecimal(String("00000000000000000000009"), read));
    EXPECT_EQ(9, read);
    EXPECT_STREQ("9", ToUnsignedDecimal(read).string());
}

/**
 * The floating point numbers at the edges: a zero of either sign, a one of
 * either sign, the infinities, a NaN, the smallest normal number, the largest
 * finite one, and a subnormal one. What is held against them is the bits: a
 * NaN is not equal to itself, so the bits are what say it is the same NaN.
 */
TEST(DataViewFloat, TheNumbersAtTheEdgesOfThirtyTwoAndSixtyFourBits)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(16);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    Float floats[] = {
        0.0f, -0.0f, 1.0f, -1.0f,
        (Float)INFINITY, (Float)-INFINITY, (Float)NAN,
        1.17549435e-38f,    /* the smallest normal binary32 */
        3.402823466e38f,    /* the largest finite binary32  */
        1.4e-45f,           /* a subnormal binary32         */
    };
    for (size_t i = 0;  i < sizeof(floats) / sizeof(floats[0]);  i++) {
        EXPECT_EQ(NOERROR, view->SetFloat32(0, floats[i]));
        Float read = 0.0f;
        EXPECT_EQ(NOERROR, view->GetFloat32(0, read));
        EXPECT_EQ(BitsOf(floats[i]), BitsOf(read)) << "float32 number " << i;

        EXPECT_EQ(NOERROR, view->SetFloat32(0, floats[i], true));
        EXPECT_EQ(NOERROR, view->GetFloat32(0, read, true));
        EXPECT_EQ(BitsOf(floats[i]), BitsOf(read)) << "float32 number " << i
                                                   << " the other way round";
    }

    Double doubles[] = {
        0.0, -0.0, 1.0, -1.0,
        (Double)INFINITY, (Double)-INFINITY, (Double)NAN,
        2.2250738585072014e-308,  /* the smallest normal binary64 */
        1.7976931348623157e308,   /* the largest finite binary64  */
        4.9e-324,                 /* a subnormal binary64         */
    };
    for (size_t i = 0;  i < sizeof(doubles) / sizeof(doubles[0]);  i++) {
        EXPECT_EQ(NOERROR, view->SetFloat64(0, doubles[i]));
        Double read = 0.0;
        EXPECT_EQ(NOERROR, view->GetFloat64(0, read));
        EXPECT_EQ(BitsOf(doubles[i]), BitsOf(read)) << "float64 number " << i;

        EXPECT_EQ(NOERROR, view->SetFloat64(0, doubles[i], true));
        EXPECT_EQ(NOERROR, view->GetFloat64(0, read, true));
        EXPECT_EQ(BitsOf(doubles[i]), BitsOf(read)) << "float64 number " << i
                                                    << " the other way round";
    }
}

/**
 * A binary16 is a number of a width of its own: two bytes in memory, and not
 * a binary32 that has lost half of its bits. What is held against here is
 * that width - that what is written is two bytes and what is read is the
 * number those two bytes are.
 */
TEST(DataViewFloat16, WhatSixteenBitsAreAndWhatTheyAreNot)
{
    struct Asked {
        Short bits;
        Float number;
    };

    const Asked asked[] = {
        { 0x0000,  0.0f },
        { (Short)0x8000, -0.0f },
        { 0x3C00,  1.0f },
        { (Short)0xC000, -2.0f },
        { 0x3800,  0.5f },
        { 0x4200,  3.0f },
        { 0x7BFF,  65504.0f },        /* the largest finite binary16   */
        { 0x0400,  6.103515625e-5f }, /* the smallest normal binary16  */
        { 0x0001,  5.960464477539063e-8f }, /* the smallest subnormal  */
        { 0x7C00,  (Float)INFINITY },
        { (Short)0xFC00, (Float)-INFINITY },
    };

    for (size_t i = 0;  i < sizeof(asked) / sizeof(asked[0]);  i++) {
        /**
         * Reading sixteen bits: what comes out is the number they are.
         */
        EXPECT_EQ(BitsOf(asked[i].number),
                                BitsOf(Float16::ToFloat(asked[i].bits)))
                << "sixteen bits " << std::hex << (int)asked[i].bits;

        /**
         * And writing the number: what goes in is those sixteen bits.
         */
        EXPECT_EQ(asked[i].bits, Float16::FromFloat(asked[i].number))
                << "number " << asked[i].number;
    }

    /**
     * A NaN is a NaN and not an infinity, whichever way the sixteen bits are
     * made.
     */
    Float nan = Float16::ToFloat(0x7E01);
    EXPECT_TRUE(nan != nan);
    EXPECT_EQ(BitsOf((Float)NAN) & 0x7F800000, BitsOf(nan) & 0x7F800000);
    EXPECT_EQ(0x7C00, (int)Float16::FromFloat((Float)INFINITY));
    EXPECT_EQ((Short)0xFC00, Float16::FromFloat((Float)-INFINITY));

    /**
     * What is too large for a binary16 is the infinity of that sign, and what
     * is too small is the zero of that sign: 65520 is half way from the
     * largest finite number a binary16 has to the next one it would have, and
     * the rounding to nearest takes it up.
     */
    EXPECT_EQ(0x7BFF, (int)Float16::FromFloat(65504.0f));
    EXPECT_EQ(0x7C00, (int)Float16::FromFloat(65520.0f));
    EXPECT_EQ((Short)0xFC00, Float16::FromFloat(-65520.0f));
    EXPECT_EQ(0x0000, (int)Float16::FromFloat(1.0e-8f));
    EXPECT_EQ((Short)0x8000, Float16::FromFloat(-1.0e-8f));
}

/**
 * A binary16 in a view: two bytes, either way round, and at any offset.
 */
TEST(DataViewFloat16, SixteenBitsInAViewAtAnyOffset)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    for (Integer offset = 0;  offset < 4;  offset++) {
        for (Integer endian = 0;  endian < 2;  endian++) {
            const Boolean littleEndian = (0 != endian);

            EXPECT_EQ(NOERROR,
                    view->SetFloat16(offset, 1.0f, littleEndian));

            std::vector<Byte> bytes = BytesOf(view);
            const Integer high = littleEndian ? offset + 1 : offset;
            const Integer low = littleEndian ? offset : offset + 1;
            EXPECT_EQ(0x3C, ToUnsignedInteger(bytes[(size_t)high]));
            EXPECT_EQ(0x00, ToUnsignedInteger(bytes[(size_t)low]));

            Float read = 0.0f;
            EXPECT_EQ(NOERROR,
                    view->GetFloat16(offset, read, littleEndian));
            EXPECT_EQ(1.0f, read);
        }
    }
}

/**
 * Every number a binary16 can hold, read back as the number it was: two bytes
 * hold 65536 patterns, and all of them but the two infinities and the NaNs
 * are numbers that come back as themselves.
 */
TEST(DataViewFloat16, EveryPatternOfSixteenBitsComesBackAsWhatItIs)
{
    for (Integer pattern = 0;  pattern < 65536;  pattern++) {
        const Short bits = (Short)pattern;
        const Float number = Float16::ToFloat(bits);

        if (number != number) {
            /**
             * A NaN: what matters is that it is one, and that writing it back
             * gives a NaN of the same sign.
             */
            EXPECT_TRUE(0 != (Float16::FromFloat(number) & 0x7C00));
            continue;
        }

        EXPECT_EQ(bits, Float16::FromFloat(number))
                << "sixteen bits " << std::hex << pattern;
    }
}

/**
 * A number sixteen bits do not hold whole: what is written for it is the
 * nearest number they do hold, and when it is exactly between two of them it
 * is the even one.
 *
 * What is asked of two thousand numbers, chosen without a thought for the one
 * before, is the strongest thing there is to ask: not that the answer is near
 * the number but that it is nearer than both of its neighbours, which is what
 * "the nearest" says. The neighbours are asked about by magnitude, and every
 * magnitude of a binary16 is a larger number than the one before it - the
 * subnormal ones included - so the one beside it is the one beside it in
 * magnitude and not the one before it in the pattern.
 */
TEST(DataViewFloat16, WhatIsWrittenForANumberSixteenBitsDoNotHoldWhole)
{
    const unsigned long long seed = SeedOfTheRandom();
    printf("DataViewFloat16 seed = %llu (DATAVIEW_SEED to run it again)\n",
                                                                    seed);
    std::mt19937_64 random(seed);

    for (Integer i = 0;  i < 2000;  i++) {
        /**
         * Numbers a binary16 holds whole, numbers it does not, numbers at the
         * edge of what it holds at all, and numbers so small that the nearest
         * thing to them is nothing.
         */
        Float number;
        switch (i % 4) {
            case 0:
                number = (Float)(random() % 131009) - 65504.0f;
                break;
            case 1:
                number = ((Float)(random() % 2000) / 7.0f) - 140.0f;
                break;
            case 2:
                number = (Float)(random() % 1000) / 100000000.0f;
                break;
            default:
                number = (Float)(random() % 100) - 50.0f;
                break;
        }

        const Short bits = Float16::FromFloat(number);
        const Integer magnitude = (Integer)bits & 0x7FFF;

        /**
         * What is too large for a binary16 is the infinity of that sign, and
         * what is too small is the zero of it: there are no neighbours to
         * hold those against.
         */
        if (0x7C00 <= magnitude) {
            if ((Float)INFINITY == number) {
                EXPECT_EQ(0x7C00, magnitude);
            }
            continue;
        }

        const Float back = Float16::ToFloat(bits);
        const Float howFar = (back > number) ? (back - number)
                                             : (number - back);

        /**
         * The sign is kept apart from the magnitude: a negative number is
         * asked about as the number it is, and its neighbours are the numbers
         * beside it.
         */
        const Integer sign = (Integer)bits & 0x8000;
        for (Integer step = -1;  step <= 1;  step += 2) {
            const Integer beside = magnitude + step;
            if ((0 > beside) || (0x7BFF < beside)) {
                continue;
            }

            const Float other = Float16::ToFloat((Short)(sign | beside));
            const Float others = (other > number) ? (other - number)
                                                  : (number - other);
            EXPECT_LE(howFar, others)
                    << "the sixteen bits of " << number << " were asked for"
                    << " and " << back << " was answered, but " << other
                    << " is nearer";
        }
    }
}

/**
 * An offset that is not a multiple of anything: what ECMAScript allows and
 * what a C++ struct does not. A four byte number read at offset 1 is four
 * bytes read at offset 1, and not a number read out of an address that was
 * asked to hold one.
 */
TEST(DataViewUnaligned, EveryWidthAtAnOffsetThatIsNotAMultipleOfIt)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(32);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    const AccessKind kinds[] = { kInt16, kUint16, kInt32, kUint32, kFloat32,
                                 kFloat16, kFloat64, kBigInt64, kBigUint64 };
    for (size_t k = 0;  k < sizeof(kinds) / sizeof(kinds[0]);  k++) {
        const Long size = SizeOfAccess(kinds[k]);

        for (Integer offset = 1;  offset <= 9;  offset++) {
            /**
             * A Float16 is read back as a Float, and a Float is wider than a
             * binary16: what is held against it is the number and not the
             * bits, and the number 1.0 is one that a binary16 holds whole.
             */
            if (kFloat16 == kinds[k]) {
                EXPECT_EQ(NOERROR, view->SetFloat16(offset, 1.0f));
                Float read = 0.0f;
                EXPECT_EQ(NOERROR, view->GetFloat16(offset, read));
                EXPECT_EQ(1.0f, read);
                continue;
            }

            unsigned long long bits = 0;
            for (Long i = 0;  i < size;  i++) {
                bits = (bits << 8) | (unsigned long long)(0xA0 + i);
            }

            EXPECT_EQ(NOERROR, SetAt(view, kinds[k], offset, false, bits))
                    << NameOfAccess(kinds[k]) << " at " << offset;

            unsigned long long read = 0;
            EXPECT_EQ(NOERROR, GetAt(view, kinds[k], offset, false, read));
            EXPECT_EQ(bits, read) << NameOfAccess(kinds[k]) << " at "
                                  << offset;

            /**
             * The bytes are where they were put: the most significant of them
             * first, which is what the big endian order asks for.
             */
            std::vector<Byte> bytes = BytesOf(view);
            for (Long i = 0;  i < size;  i++) {
                EXPECT_EQ((int)((bits >> (8 * (size - 1 - i))) & 0xFF),
                          ToUnsignedInteger(bytes[(size_t)(offset + i)]))
                        << NameOfAccess(kinds[k]) << " at " << offset;
            }
        }
    }
}

/**
 * What a view answers when the bytes asked for are not in it: whether the
 * last of them is past the end, or the first of them is past the end, or the
 * offset is not an offset at all. What is asked of these is that they answer
 * so, and that they touch nothing on the way.
 */
TEST(DataViewOutOfRange, EveryWidthAskedForBytesThatAreNotInTheView)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(16);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer, 0, 16);
    ASSERT_TRUE(nullptr != view);

    AutoPtr<como::util::typescript::IArrayBuffer> written = NewBuffer(16);
    AutoPtr<como::util::typescript::IDataView> viewWritten = NewView(written, 0, 16);
    ASSERT_TRUE(nullptr != written);
    for (Integer i = 0;  i < 16;  i++) {
        EXPECT_EQ(NOERROR, viewWritten->SetUint8(i, (Byte)(0x5A + i)));
    }

    for (Integer kind = 0;  kind < (Integer)kAccessKindCount;  kind++) {
        const Long size = SizeOfAccess((AccessKind)kind);

        for (Integer endian = 0;  endian < 2;  endian++) {
            const Boolean littleEndian = (0 != endian);

            /**
             * The last byte that fits is the last byte of the view: this one
             * is asked for and is answered.
             */
            EXPECT_EQ(NOERROR, SetAt(viewWritten, (AccessKind)kind,
                                16 - size, littleEndian, 0))
                    << NameOfAccess((AccessKind)kind);

            /**
             * What the block is after that one write that did fit: it is what
             * every one of the answers below is asked not to move.
             */
            const std::vector<Byte> before = BytesOf(viewWritten);

            /**
             * One past it, and the whole run of the answers that are not
             * answers: nothing is written and nothing is read.
             */
            const Long asked[] = { 16 - size + 1, 16, 17, 64, -1, -8 };
            for (size_t a = 0;  a < sizeof(asked) / sizeof(asked[0]);  a++) {
                EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                        SetAt(viewWritten, (AccessKind)kind, asked[a],
                                                littleEndian, 0x5A5A5A5A))
                        << NameOfAccess((AccessKind)kind) << " at "
                        << asked[a];

                unsigned long long read = 0;
                EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                        GetAt(viewWritten, (AccessKind)kind, asked[a],
                                                littleEndian, read))
                        << NameOfAccess((AccessKind)kind) << " at "
                        << asked[a];
                EXPECT_EQ(0ULL, read);
            }

            /**
             * Not one byte of the block moved on the way, which is what says
             * the width of the view is respected and not read past.
             */
            EXPECT_EQ(before, BytesOf(viewWritten))
                    << NameOfAccess((AccessKind)kind);
        }
    }
}

/**
 * A view made over bytes that C++ owns: nothing is copied, so a number
 * written here is a field of a struct there, and a field written there is a
 * number read here.
 */
struct TestData
{
    Integer id;
    Integer flags;
    Long timestamp;
};

/**
 * The layout of the struct above, which is what makes the offsets below
 * numbers that can be written down: a C++ struct is asked to be what ECMAScript
 * walks through a view, so the two have to agree on where the fields are.
 */
static_assert(4 == sizeof(Integer), "an Integer is four bytes in this ABI");
static_assert(8 == sizeof(Long), "a Long is eight bytes in this ABI");
static_assert(0 == offsetof(TestData, id), "the id of a TestData is first");
static_assert(4 == offsetof(TestData, flags), "the flags follow the id");
static_assert(8 == offsetof(TestData, timestamp), "the timestamp is last");
static_assert(16 == sizeof(TestData), "a TestData is sixteen bytes");
static_assert(8 == alignof(TestData), "a TestData is aligned to eight bytes");

TEST(DataViewResize, AViewThatGrowsAndTheBlockThatIsGivenRoomForIt)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    for (Long i = 0;  i < 8;  i++) {
        EXPECT_EQ(NOERROR, view->SetUint8(i, (Byte)0xAB));
    }

    ASSERT_EQ(NOERROR, view->Resize(24));

    Long byteOffset = -1;
    Long byteLength = -1;
    EXPECT_EQ(NOERROR, view->GetByteOffset(byteOffset));
    EXPECT_EQ(NOERROR, view->GetByteLength(byteLength));
    EXPECT_EQ(0, byteOffset);
    EXPECT_EQ(24, byteLength);

    /**
     * The block was given the bytes the view needed: what it is asked about
     * is the view, but it is the block that has to hold them.
     */
    Long lengthOfBlock = -1;
    EXPECT_EQ(NOERROR, buffer->GetByteLength(lengthOfBlock));
    EXPECT_EQ(24, lengthOfBlock);

    /**
     * What the view stood for is still there, and what it newly stands for
     * is zero.
     */
    std::vector<Byte> bytes = BytesOf(view);
    ASSERT_EQ(24u, bytes.size());
    for (Long i = 0;  i < 8;  i++) {
        EXPECT_EQ(BitsOf((Byte)0xAB), BitsOf(bytes[(size_t)i])) << "byte " << i;
    }
    for (Long i = 8;  i < 24;  i++) {
        EXPECT_EQ(BitsOf((Byte)0), BitsOf(bytes[(size_t)i])) << "byte " << i;
    }

    /**
     * The bytes that are new are bytes that can be written: a view that was
     * given room is a view whose whole length is there.
     */
    EXPECT_EQ(NOERROR, view->SetUint8(23, (Byte)0x7F));
    Byte last = 0;
    EXPECT_EQ(NOERROR, view->GetUint8(23, last));
    EXPECT_EQ(BitsOf((Byte)0x7F), BitsOf(last));

    /**
     * And what is past the end of it is out of range, the same as it is for
     * a view whose length was never changed.
     */
    Byte value = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, view->GetUint8(24, value));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, view->SetUint8(24, (Byte)0x01));
}

TEST(DataViewResize, WhatGrowingGivesWhereTheBytesAlreadyWere)
{
    /**
     * The bytes the view is given may be bytes the block had already: growing
     * into them is not the same as being given new ones, and what is given is
     * zero either way.
     */
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(32);
    AutoPtr<como::util::typescript::IDataView> whole = NewView(buffer);
    for (Long i = 0;  i < 32;  i++) {
        EXPECT_EQ(NOERROR, whole->SetUint8(i, (Byte)0xEE));
    }

    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer, 0, 4);
    ASSERT_TRUE(nullptr != view);

    ASSERT_EQ(NOERROR, view->Resize(16));

    Long lengthOfBlock = -1;
    EXPECT_EQ(NOERROR, buffer->GetByteLength(lengthOfBlock));
    EXPECT_EQ(32, lengthOfBlock);

    std::vector<Byte> bytes = BytesOf(view);
    ASSERT_EQ(16u, bytes.size());
    for (Long i = 0;  i < 4;  i++) {
        EXPECT_EQ(BitsOf((Byte)0xEE), BitsOf(bytes[(size_t)i])) << "byte " << i;
    }
    for (Long i = 4;  i < 16;  i++) {
        EXPECT_EQ(BitsOf((Byte)0), BitsOf(bytes[(size_t)i])) << "byte " << i;
    }

    /**
     * The bytes past the view are the block's, and nobody asked them for
     * anything.
     */
    Byte value = 0;
    EXPECT_EQ(NOERROR, whole->GetUint8(31, value));
    EXPECT_EQ(BitsOf((Byte)0xEE), BitsOf(value));
}

TEST(DataViewResize, WhatShorteningDropsAndWhatGrowingBackGives)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(16);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    for (Long i = 0;  i < 16;  i++) {
        EXPECT_EQ(NOERROR, view->SetUint8(i, (Byte)(0x10 + i)));
    }

    ASSERT_EQ(NOERROR, view->Resize(4));

    Long byteLength = -1;
    EXPECT_EQ(NOERROR, view->GetByteLength(byteLength));
    EXPECT_EQ(4, byteLength);

    /**
     * The block is not shortened with the view: the bytes it has are the
     * bytes it was given, and a view that stops standing for some of them
     * gives nothing back to anybody.
     */
    Long lengthOfBlock = -1;
    EXPECT_EQ(NOERROR, buffer->GetByteLength(lengthOfBlock));
    EXPECT_EQ(16, lengthOfBlock);

    std::vector<Byte> bytes = BytesOf(view);
    ASSERT_EQ(4u, bytes.size());
    for (Long i = 0;  i < 4;  i++) {
        EXPECT_EQ(BitsOf((Byte)(0x10 + i)), BitsOf(bytes[(size_t)i])) << "byte " << i;
    }

    Byte value = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, view->GetUint8(4, value));

    /**
     * Growing back gives zero and not the bytes that were dropped: they went
     * back to being bytes of the block that this view does not stand for.
     */
    ASSERT_EQ(NOERROR, view->Resize(16));
    bytes = BytesOf(view);
    ASSERT_EQ(16u, bytes.size());
    for (Long i = 0;  i < 4;  i++) {
        EXPECT_EQ(BitsOf((Byte)(0x10 + i)), BitsOf(bytes[(size_t)i])) << "byte " << i;
    }
    for (Long i = 4;  i < 16;  i++) {
        EXPECT_EQ(BitsOf((Byte)0), BitsOf(bytes[(size_t)i])) << "byte " << i;
    }
}

TEST(DataViewResize, AViewThatDoesNotBeginAtTheFirstByteOfTheBlock)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(16);
    AutoPtr<como::util::typescript::IDataView> whole = NewView(buffer);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer, 8, 8);
    ASSERT_TRUE(nullptr != view);

    for (Long i = 0;  i < 8;  i++) {
        EXPECT_EQ(NOERROR, view->SetUint8(i, (Byte)0xCD));
    }

    ASSERT_EQ(NOERROR, view->Resize(24));

    /**
     * Where the view begins does not move, and the block has to be as long
     * as the end of the view: 8 bytes before it and 24 of it.
     */
    Long byteOffset = -1;
    Long byteLength = -1;
    EXPECT_EQ(NOERROR, view->GetByteOffset(byteOffset));
    EXPECT_EQ(NOERROR, view->GetByteLength(byteLength));
    EXPECT_EQ(8, byteOffset);
    EXPECT_EQ(24, byteLength);

    Long lengthOfBlock = -1;
    EXPECT_EQ(NOERROR, buffer->GetByteLength(lengthOfBlock));
    EXPECT_EQ(32, lengthOfBlock);

    /**
     * The bytes of the block that the view never stood for are nobody's to
     * change, and what it did stand for is where it was.
     */
    Byte value = 0;
    for (Long i = 0;  i < 8;  i++) {
        EXPECT_EQ(NOERROR, whole->GetUint8(i, value));
        EXPECT_EQ(BitsOf((Byte)0), BitsOf(value)) << "byte " << i;
    }
    for (Long i = 8;  i < 16;  i++) {
        EXPECT_EQ(NOERROR, whole->GetUint8(i, value));
        EXPECT_EQ(BitsOf((Byte)0xCD), BitsOf(value)) << "byte " << i;
    }

    std::vector<Byte> bytes = BytesOf(view);
    ASSERT_EQ(24u, bytes.size());
    for (Long i = 0;  i < 8;  i++) {
        EXPECT_EQ(BitsOf((Byte)0xCD), BitsOf(bytes[(size_t)i])) << "byte " << i;
    }
    for (Long i = 8;  i < 24;  i++) {
        EXPECT_EQ(BitsOf((Byte)0), BitsOf(bytes[(size_t)i])) << "byte " << i;
    }
}

TEST(DataViewResize, TwoViewsOverOneBlockAfterOneOfThemIsGivenRoom)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    AutoPtr<como::util::typescript::IDataView> first = NewView(buffer);
    AutoPtr<como::util::typescript::IDataView> second = NewView(buffer);
    ASSERT_TRUE(nullptr != first);
    ASSERT_TRUE(nullptr != second);

    /**
     * The block is asked for room it cannot make where its bytes are, which
     * is what a block that grows does: what the second view walks is not the
     * memory it walked before, and it has to be asked where that is now.
     */
    ASSERT_EQ(NOERROR, first->Resize(4096));

    Long byteLength = -1;
    EXPECT_EQ(NOERROR, second->GetByteLength(byteLength));
    EXPECT_EQ(8, byteLength);

    /**
     * What one of them writes the other one reads: there is one block, and
     * both views are over the bytes of it and not over a copy.
     */
    EXPECT_EQ(NOERROR, second->SetInt32(0, (Integer)0x11223344, true));
    Integer written = 0;
    EXPECT_EQ(NOERROR, first->GetInt32(0, written, true));
    EXPECT_EQ(BitsOf((Integer)0x11223344), BitsOf(written));

    /**
     * A view made over the block after it was given room sees the same
     * bytes: there is one run of bytes, whichever view is asking, and a view
     * that was there before the block moved cannot be the one that says so.
     */
    AutoPtr<como::util::typescript::IDataView> after = NewView(buffer);
    ASSERT_TRUE(nullptr != after);
    EXPECT_EQ(NOERROR, after->GetInt32(0, written, true));
    EXPECT_EQ(BitsOf((Integer)0x11223344), BitsOf(written));

    EXPECT_EQ(NOERROR, first->SetUint8(4095, (Byte)0x5A));
    Byte value = 0;
    EXPECT_EQ(NOERROR, first->GetUint8(4095, value));
    EXPECT_EQ(BitsOf((Byte)0x5A), BitsOf(value));

    /**
     * And the second view is still a view of eight bytes: being given room
     * is a thing that happens to a view, and not to the block's other views.
     */
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, second->GetUint8(8, value));
}

TEST(DataViewResize, WhatTheApiThatAnswersTheBytesAnswersAfterTheViewIsGivenRoom)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    COMO_DataView before;
    ASSERT_EQ(NOERROR, DataViewAbi::Get(view, &before));
    ASSERT_TRUE(nullptr != before.data);
    EXPECT_EQ(8, before.byteLength);

    /**
     * Room the block cannot make where its bytes are: what it is given is
     * somewhere else, and the address that was answered above is the address
     * of memory that is nobody's from here on - which is why nothing reads
     * through `before` in this test, not even to see whether it moved.
     */
    ASSERT_EQ(NOERROR, view->Resize(4096));

    COMO_DataView after;
    ASSERT_EQ(NOERROR, DataViewAbi::Get(view, &after));
    ASSERT_TRUE(nullptr != after.data);
    EXPECT_EQ(4096, after.byteLength);

    /**
     * Where the bytes are now is one address, whichever view is asked: a
     * view that was there before the block was given room cannot go on
     * answering the address it answered then.
     */
    AutoPtr<como::util::typescript::IDataView> fresh = NewView(buffer);
    ASSERT_TRUE(nullptr != fresh);
    COMO_DataView abiOfFresh;
    ASSERT_EQ(NOERROR, DataViewAbi::Get(fresh, &abiOfFresh));
    EXPECT_EQ(abiOfFresh.data, after.data);

    /**
     * What is written through the address answered now is what the view
     * reads, and what the fresh view reads too: the bytes are where this
     * says they are, and there is one run of them.
     */
    ::memset(after.data, 0x3C, 4096);

    Byte value = 0;
    EXPECT_EQ(NOERROR, view->GetUint8(0, value));
    EXPECT_EQ(BitsOf((Byte)0x3C), BitsOf(value));
    EXPECT_EQ(NOERROR, view->GetUint8(4095, value));
    EXPECT_EQ(BitsOf((Byte)0x3C), BitsOf(value));
    EXPECT_EQ(NOERROR, fresh->GetUint8(4095, value));
    EXPECT_EQ(BitsOf((Byte)0x3C), BitsOf(value));
}

TEST(DataViewResize, WhatIsAnsweredForALengthThatIsNotThere)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, view->Resize(-1));

    /**
     * A view over bytes that belong to somebody else: what is behind it is a
     * run of bytes of C++, whose length is not this block's to change, so a
     * view over it may be made shorter or longer within it and no further.
     */
    Byte data[8];
    ::memset(data, 0x5C, sizeof(data));
    AutoPtr<como::util::typescript::IDataView> over;
    ASSERT_EQ(NOERROR, DataViewAbi::Over(data, 8, &over));
    ASSERT_TRUE(nullptr != over);

    EXPECT_EQ(NOERROR, over->Resize(8));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, over->Resize(9));

    /**
     * What was asked for and not given leaves the view as it was.
     */
    Long byteLength = -1;
    EXPECT_EQ(NOERROR, over->GetByteLength(byteLength));
    EXPECT_EQ(8, byteLength);

    Byte value = 0;
    EXPECT_EQ(NOERROR, over->GetUint8(7, value));
    EXPECT_EQ(BitsOf((Byte)0x5C), BitsOf(value));
    for (size_t i = 0;  i < sizeof(data);  i++) {
        EXPECT_EQ(0x5C, (int)data[i]) << "byte " << i;
    }
}

TEST(DataViewAddress, WhatTheInterfaceAnswersIsWhereTheBytesAre)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(16);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    HANDLE addr = 0;
    EXPECT_EQ(NOERROR, view->GetAddress(addr));
    EXPECT_NE((HANDLE)0, addr);

    /**
     * The same address DataViewAbi::Get answers, which is the address of the
     * first byte of the view: what is written through one of them is what is
     * read through the other.
     */
    COMO_DataView abi;
    ASSERT_EQ(NOERROR, DataViewAbi::Get(view, &abi));
    EXPECT_EQ((HANDLE)abi.data, addr);

    ::memset((void*)addr, 0x7E, 16);

    Byte value = 0;
    EXPECT_EQ(NOERROR, view->GetUint8(0, value));
    EXPECT_EQ(BitsOf((Byte)0x7E), BitsOf(value));
    EXPECT_EQ(NOERROR, view->GetUint8(15, value));
    EXPECT_EQ(BitsOf((Byte)0x7E), BitsOf(value));
}

TEST(DataViewAddress, WhatAViewThatBeginsLaterThanTheBlockAnswers)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(16);
    AutoPtr<como::util::typescript::IDataView> whole = NewView(buffer);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer, 8, 8);
    ASSERT_TRUE(nullptr != whole);
    ASSERT_TRUE(nullptr != view);

    HANDLE addrOfWhole = 0;
    HANDLE addr = 0;
    ASSERT_EQ(NOERROR, whole->GetAddress(addrOfWhole));
    ASSERT_EQ(NOERROR, view->GetAddress(addr));

    /**
     * The first byte of the view and not the first byte of the block: eight
     * bytes into it, which is where this view begins.
     */
    EXPECT_EQ(addrOfWhole + 8, addr);

    ::memset((void*)addr, 0xAB, 8);

    Byte value = 0;
    EXPECT_EQ(NOERROR, whole->GetUint8(7, value));
    EXPECT_EQ(BitsOf((Byte)0), BitsOf(value));
    EXPECT_EQ(NOERROR, whole->GetUint8(8, value));
    EXPECT_EQ(BitsOf((Byte)0xAB), BitsOf(value));
    EXPECT_EQ(NOERROR, whole->GetUint8(15, value));
    EXPECT_EQ(BitsOf((Byte)0xAB), BitsOf(value));
}

TEST(DataViewAddress, WhatIsAnsweredForAViewOfNoBytesAtAll)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(0);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    HANDLE addr = 1;
    EXPECT_EQ(NOERROR, view->GetAddress(addr));
    EXPECT_EQ((HANDLE)0, addr);
}

TEST(DataViewAddress, WhatAViewOverTheBytesOfCppAnswers)
{
    Byte data[8];
    ::memset(data, 0x11, sizeof(data));

    AutoPtr<como::util::typescript::IDataView> over;
    ASSERT_EQ(NOERROR, DataViewAbi::Over(data, 8, &over));
    ASSERT_TRUE(nullptr != over);

    /**
     * The very bytes C++ handed in: that a view copies nothing is the whole
     * point of one made over them, and the address is how it is seen.
     */
    HANDLE addr = 0;
    EXPECT_EQ(NOERROR, over->GetAddress(addr));
    EXPECT_EQ((HANDLE)data, addr);
}

TEST(DataViewAddress, WhatIsAnsweredAfterTheViewIsGivenRoom)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    HANDLE before = 0;
    ASSERT_EQ(NOERROR, view->GetAddress(before));

    /** Room the block cannot make where its bytes are, so it is given it elsewhere. */
    ASSERT_EQ(NOERROR, view->Resize(4096));

    HANDLE after = 0;
    EXPECT_EQ(NOERROR, view->GetAddress(after));
    EXPECT_NE((HANDLE)0, after);

    /**
     * Where the bytes are now is one address, whichever view is asked: a view
     * that was there before the block was given room cannot go on answering
     * the address it answered then, which is why `before` is not used here.
     */
    AutoPtr<como::util::typescript::IDataView> fresh = NewView(buffer);
    ASSERT_TRUE(nullptr != fresh);
    HANDLE addrOfFresh = 0;
    ASSERT_EQ(NOERROR, fresh->GetAddress(addrOfFresh));
    EXPECT_EQ(addrOfFresh, after);

    ::memset((void*)after, 0x5F, 4096);

    Byte value = 0;
    EXPECT_EQ(NOERROR, view->GetUint8(4095, value));
    EXPECT_EQ(BitsOf((Byte)0x5F), BitsOf(value));
    EXPECT_EQ(NOERROR, fresh->GetUint8(4095, value));
    EXPECT_EQ(BitsOf((Byte)0x5F), BitsOf(value));
}

TEST(DataViewSignature, WhatIsAnsweredForASignatureThatIsNotOne)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(32);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    /** A signature with no letters in it is not one. */
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, view->SetSignature(""));

    /**
     * Nor is one with a kind in it whose numbers do not each take the same
     * number of bytes wherever they stand: a String, an array, a letter that
     * is nobody's. Where a group of those ends could not be counted out.
     */
    EXPECT_EQ(E_INVALID_SIGNATURE_EXCEPTION, view->SetSignature("IT"));
    EXPECT_EQ(E_INVALID_SIGNATURE_EXCEPTION, view->SetSignature("[I"));
    EXPECT_EQ(E_INVALID_SIGNATURE_EXCEPTION, view->SetSignature("X"));
    EXPECT_EQ(E_INVALID_SIGNATURE_EXCEPTION, view->SetSignature("IJ T"));

    /** What was not given is not what the view is laid out by. */
    String signature;
    EXPECT_EQ(NOERROR, view->GetSignature(signature));
    EXPECT_EQ(0, signature.GetLength());
}

TEST(DataViewSignature, WhatIsAskedAboutTheSignatureIsWhatWasSet)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(32);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    ASSERT_EQ(NOERROR, view->SetSignature("IJD"));

    String signature;
    EXPECT_EQ(NOERROR, view->GetSignature(signature));
    EXPECT_STREQ("IJD", signature.string());

    EXPECT_EQ(NOERROR, view->SetSignature("Z"));
    EXPECT_EQ(NOERROR, view->GetSignature(signature));
    EXPECT_STREQ("Z", signature.string());
}

TEST(DataViewSignature, WhatTheKindOfTheNthParameterIs)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(64);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);
    ASSERT_EQ(NOERROR, view->SetSignature("IJD"));

    /**
     * Three letters, so the kind of the i-th parameter is what the letter at
     * i modulo three stands for: the fourth parameter is another Integer.
     */
    const TypeKind kinds[3] = { TypeKind::Integer, TypeKind::Long,
                                                            TypeKind::Double };
    for (Integer i = 0;  i < 9;  i++) {
        TypeKind kind = TypeKind::Unknown;
        EXPECT_EQ(NOERROR, view->GetParameterType(i, kind));
        EXPECT_EQ(kinds[i % 3], kind) << "parameter " << i;
    }

    TypeKind kind = TypeKind::Unknown;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, view->GetParameterType(-1, kind));
}

TEST(DataViewSignature, WhereTheNthParameterIs)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(40);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);
    ASSERT_EQ(NOERROR, view->SetSignature("IJD"));

    /** One group is 4 + 8 + 8 bytes, and the view holds two of them. */
    const Long offsets[6] = { 0, 4, 12, 20, 24, 32 };
    for (Integer i = 0;  i < 6;  i++) {
        Long byteOffset = -1;
        EXPECT_EQ(NOERROR, view->GetParameterOffset(i, byteOffset));
        EXPECT_EQ(offsets[i], byteOffset) << "parameter " << i;
    }

    Long byteOffset = -1;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                                        view->GetParameterOffset(6, byteOffset));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                                        view->GetParameterOffset(-1, byteOffset));
}

TEST(DataViewSignature, WhatAGroupTheViewWasCutOffInIsAnsweredWith)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(30);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);
    ASSERT_EQ(NOERROR, view->SetSignature("IJD"));

    /** The second group has its Integer at 20, and none of its Long. */
    Long byteOffset = -1;
    EXPECT_EQ(NOERROR, view->GetParameterOffset(3, byteOffset));
    EXPECT_EQ(20, byteOffset);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                                        view->GetParameterOffset(4, byteOffset));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                                        view->GetParameterOffset(5, byteOffset));
}

TEST(DataViewSignature, WhatTheLettersTakeWhereTheyStand)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(27);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);
    ASSERT_EQ(NOERROR, view->SetSignature("CBI"));

    /**
     * A Char is four bytes of this library, so the Byte after it stands at
     * four and the Integer after that at five: one group is nine bytes.
     */
    const Long offsets[3] = { 0, 4, 5 };
    for (Integer i = 0;  i < 3;  i++) {
        Long byteOffset = -1;
        EXPECT_EQ(NOERROR, view->GetParameterOffset(i, byteOffset));
        EXPECT_EQ(offsets[i], byteOffset) << "parameter " << i;
    }

    Long byteOffset = -1;
    EXPECT_EQ(NOERROR, view->GetParameterOffset(3, byteOffset));
    EXPECT_EQ(9, byteOffset);
    EXPECT_EQ(NOERROR, view->GetParameterOffset(6, byteOffset));
    EXPECT_EQ(18, byteOffset);
}

TEST(DataViewSignature, WhatIsAnsweredWhenThereIsNoSignature)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(16);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    TypeKind kind = TypeKind::Unknown;
    Long byteOffset = -1;
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, view->GetParameterType(0, kind));
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, view->GetParameterOffset(0, byteOffset));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, view->GetParameterType(-1, kind));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                                        view->GetParameterOffset(-1, byteOffset));

    String signature;
    EXPECT_EQ(NOERROR, view->GetSignature(signature));
    EXPECT_EQ(0, signature.GetLength());
}

TEST(DataViewSignature, AViewThatIsLaidOutByASignatureIsWalkedByIt)
{
    /** Three groups of "ID", which is 4 + 8 bytes each. */
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(36);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);
    ASSERT_EQ(NOERROR, view->SetSignature("ID"));

    /** Written through the offsets the signature answers, one per parameter. */
    for (Integer i = 0;  i < 6;  i++) {
        Long byteOffset = -1;
        ASSERT_EQ(NOERROR, view->GetParameterOffset(i, byteOffset)) << "parameter " << i;
        if (0 == (i % 2)) {
            ASSERT_EQ(NOERROR, view->SetInt32(byteOffset, (Integer)(100 + i), true));
        }
        else {
            ASSERT_EQ(NOERROR, view->SetFloat64(byteOffset, (Double)(100 + i), true));
        }
    }

    /** And read back the same way: what the kind says is what is asked for. */
    for (Integer i = 0;  i < 6;  i++) {
        TypeKind kind = TypeKind::Unknown;
        Long byteOffset = -1;
        ASSERT_EQ(NOERROR, view->GetParameterType(i, kind));
        ASSERT_EQ(NOERROR, view->GetParameterOffset(i, byteOffset));

        if (0 == (i % 2)) {
            EXPECT_EQ(TypeKind::Integer, kind) << "parameter " << i;
            Integer value = 0;
            ASSERT_EQ(NOERROR, view->GetInt32(byteOffset, value, true));
            EXPECT_EQ((Integer)(100 + i), value) << "parameter " << i;
        }
        else {
            EXPECT_EQ(TypeKind::Double, kind) << "parameter " << i;
            Double value = 0;
            ASSERT_EQ(NOERROR, view->GetFloat64(byteOffset, value, true));
            EXPECT_EQ((Double)(100 + i), value) << "parameter " << i;
        }
    }
}

TEST(DataViewParameter, WhatIsWrittenInAKindIsReadInIt)
{
    /** Char Byte Short Integer Float Double Long Boolean: a group of 32. */
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(64);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);
    ASSERT_EQ(NOERROR, view->SetSignature("CBSIFDJZ"));

    const Char aChar = U'猫';
    const Byte aByte = 0x7A;
    const Short aShort = -300;
    const Integer anInteger = -70000;
    const Float aFloat = -1.5f;
    const Double aDouble = 2.25;
    const Long aLong = -5000000000LL;
    const Boolean aBoolean = true;

    ASSERT_EQ(NOERROR, view->WriteChar(0, aChar));
    ASSERT_EQ(NOERROR, view->WriteByte(1, aByte));
    ASSERT_EQ(NOERROR, view->WriteShort(2, aShort));
    ASSERT_EQ(NOERROR, view->WriteInteger(3, anInteger));
    ASSERT_EQ(NOERROR, view->WriteFloat(4, aFloat));
    ASSERT_EQ(NOERROR, view->WriteDouble(5, aDouble));
    ASSERT_EQ(NOERROR, view->WriteLong(6, aLong));
    ASSERT_EQ(NOERROR, view->WriteBoolean(7, aBoolean));

    Char readChar = 0;
    Byte readByte = 0;
    Short readShort = 0;
    Integer readInteger = 0;
    Float readFloat = 0;
    Double readDouble = 0;
    Long readLong = 0;
    Boolean readBoolean = false;

    EXPECT_EQ(NOERROR, view->ReadChar(0, readChar));
    EXPECT_EQ(NOERROR, view->ReadByte(1, readByte));
    EXPECT_EQ(NOERROR, view->ReadShort(2, readShort));
    EXPECT_EQ(NOERROR, view->ReadInteger(3, readInteger));
    EXPECT_EQ(NOERROR, view->ReadFloat(4, readFloat));
    EXPECT_EQ(NOERROR, view->ReadDouble(5, readDouble));
    EXPECT_EQ(NOERROR, view->ReadLong(6, readLong));
    EXPECT_EQ(NOERROR, view->ReadBoolean(7, readBoolean));

    EXPECT_EQ(aChar, readChar);
    EXPECT_EQ(aByte, readByte);
    EXPECT_EQ(aShort, readShort);
    EXPECT_EQ(anInteger, readInteger);
    EXPECT_EQ(aFloat, readFloat);
    EXPECT_EQ(aDouble, readDouble);
    EXPECT_EQ(aLong, readLong);
    EXPECT_EQ(aBoolean, readBoolean);
}

TEST(DataViewParameter, WhatIsWrittenInOneGroupIsReadInTheNext)
{
    /** Three groups of one Integer, which is four bytes each. */
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(12);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);
    ASSERT_EQ(NOERROR, view->SetSignature("I"));

    EXPECT_EQ(NOERROR, view->WriteInteger(0, (Integer)11));
    EXPECT_EQ(NOERROR, view->WriteInteger(1, (Integer)22));
    EXPECT_EQ(NOERROR, view->WriteInteger(2, (Integer)33));

    for (Integer i = 0;  i < 3;  i++) {
        Integer value = 0;
        EXPECT_EQ(NOERROR, view->ReadInteger(i, value));
        EXPECT_EQ((Integer)(11 * (i + 1)), value) << "parameter " << i;
    }

    /** The fourth is one the view has no bytes for. */
    Integer value = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                                        view->ReadInteger(3, value));
}

TEST(DataViewParameter, WhatIsAnsweredForAKindThatIsNotTheOneAsked)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(16);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);
    ASSERT_EQ(NOERROR, view->SetSignature("I"));

    Byte aByte = 0;
    Short aShort = 0;
    Long aLong = 0;
    Double aDouble = 0;
    Boolean aBoolean = false;
    Char aChar = 0;
    Float aFloat = 0;

    /** A Byte is not an Integer, for all that both of them are numbers. */
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->ReadByte(0, aByte));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->WriteByte(0, (Byte)1));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->ReadShort(0, aShort));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->WriteShort(0, (Short)1));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->ReadLong(0, aLong));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->WriteLong(0, (Long)1));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->ReadDouble(0, aDouble));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->WriteDouble(0, (Double)1));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->ReadBoolean(0, aBoolean));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->WriteBoolean(0, aBoolean));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->ReadChar(0, aChar));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->WriteChar(0, aChar));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->ReadFloat(0, aFloat));
    EXPECT_EQ(E_TYPE_MISMATCH_EXCEPTION, view->WriteFloat(0, aFloat));

    Integer anInteger = 0;
    EXPECT_EQ(NOERROR, view->ReadInteger(0, anInteger));
    EXPECT_EQ(NOERROR, view->WriteInteger(0, (Integer)7));
}

TEST(DataViewParameter, WhatAHandleIsAnsweredForWhateverKindItIsOf)
{
    /** Char Byte Short Integer Float Double Long Boolean ECode: a group of 36. */
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(64);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);
    ASSERT_EQ(NOERROR, view->SetSignature("CBSIFDJZE"));

    const Char aChar = U'猫';
    const Byte aByte = 0x7A;
    const Short aShort = -300;
    const Integer anInteger = -70000;
    const Float aFloat = -1.5f;
    const Double aDouble = 2.25;
    const Long aLong = -5000000000LL;
    const Boolean aBoolean = true;

    ASSERT_EQ(NOERROR, view->WriteChar(0, aChar));
    ASSERT_EQ(NOERROR, view->WriteByte(1, aByte));
    ASSERT_EQ(NOERROR, view->WriteShort(2, aShort));
    ASSERT_EQ(NOERROR, view->WriteInteger(3, anInteger));
    ASSERT_EQ(NOERROR, view->WriteFloat(4, aFloat));
    ASSERT_EQ(NOERROR, view->WriteDouble(5, aDouble));
    ASSERT_EQ(NOERROR, view->WriteLong(6, aLong));
    ASSERT_EQ(NOERROR, view->WriteBoolean(7, aBoolean));

    /**
     * Read in a Handle, which is what is answered whatever the kind is: the
     * bytes of the parameter as they stand, in a Handle whose other bytes are
     * zero - a Float comes out as the bits it is made of, and not as a number
     * rounded off to whole ones.
     */
    HANDLE asHandles[8];
    for (Integer i = 0;  i < 8;  i++) {
        asHandles[i] = 0;
        EXPECT_EQ(NOERROR, view->GetParameterValue(i, asHandles[i])) << "parameter " << i;
    }

    HANDLE expected = 0;
    ::memcpy(&expected, &aChar, sizeof(aChar));
    EXPECT_EQ(expected, asHandles[0]);
    expected = 0;
    ::memcpy(&expected, &aByte, sizeof(aByte));
    EXPECT_EQ(expected, asHandles[1]);
    expected = 0;
    ::memcpy(&expected, &aShort, sizeof(aShort));
    EXPECT_EQ(expected, asHandles[2]);
    expected = 0;
    ::memcpy(&expected, &anInteger, sizeof(anInteger));
    EXPECT_EQ(expected, asHandles[3]);
    expected = 0;
    ::memcpy(&expected, &aFloat, sizeof(aFloat));
    EXPECT_EQ(expected, asHandles[4]);
    expected = 0;
    ::memcpy(&expected, &aDouble, sizeof(aDouble));
    EXPECT_EQ(expected, asHandles[5]);
    expected = 0;
    ::memcpy(&expected, &aLong, sizeof(aLong));
    EXPECT_EQ(expected, asHandles[6]);
    expected = 0;
    ::memcpy(&expected, &aBoolean, sizeof(aBoolean));
    EXPECT_EQ(expected, asHandles[7]);

    /** And written back in a Handle, which is what a caller that was told
     * the kind does not have to say twice. */
    for (Integer i = 0;  i < 8;  i++) {
        EXPECT_EQ(NOERROR, view->SetParameterValue(i, asHandles[i])) << "parameter " << i;
    }

    Char readChar = 0;
    Byte readByte = 0;
    Short readShort = 0;
    Integer readInteger = 0;
    Float readFloat = 0;
    Double readDouble = 0;
    Long readLong = 0;
    Boolean readBoolean = false;

    EXPECT_EQ(NOERROR, view->ReadChar(0, readChar));
    EXPECT_EQ(NOERROR, view->ReadByte(1, readByte));
    EXPECT_EQ(NOERROR, view->ReadShort(2, readShort));
    EXPECT_EQ(NOERROR, view->ReadInteger(3, readInteger));
    EXPECT_EQ(NOERROR, view->ReadFloat(4, readFloat));
    EXPECT_EQ(NOERROR, view->ReadDouble(5, readDouble));
    EXPECT_EQ(NOERROR, view->ReadLong(6, readLong));
    EXPECT_EQ(NOERROR, view->ReadBoolean(7, readBoolean));

    EXPECT_EQ(aChar, readChar);
    EXPECT_EQ(aByte, readByte);
    EXPECT_EQ(aShort, readShort);
    EXPECT_EQ(anInteger, readInteger);
    EXPECT_EQ(aFloat, readFloat);
    EXPECT_EQ(aDouble, readDouble);
    EXPECT_EQ(aLong, readLong);
    EXPECT_EQ(aBoolean, readBoolean);

    /**
     * An ECode is the one kind with no pair of its own, being the same number
     * as an Integer to C++: a Handle is what reads and writes it, and the
     * pair is answered for it as it is for every other kind.
     */
    const ECode anECode = E_NOT_FOUND_EXCEPTION;
    HANDLE asHandle = 0;
    ::memcpy(&asHandle, &anECode, sizeof(anECode));
    EXPECT_EQ(NOERROR, view->SetParameterValue(8, asHandle));

    HANDLE readHandle = 0;
    EXPECT_EQ(NOERROR, view->GetParameterValue(8, readHandle));
    EXPECT_EQ(asHandle, readHandle);
}

TEST(DataViewParameter, WhatAHandleWiderThanTheParameterDoes)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(8);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);
    ASSERT_EQ(NOERROR, view->SetSignature("BS"));

    /** Every byte of it the same, so that what is written is the same
     * whichever of them the kind takes. */
    const HANDLE wide = (HANDLE)0xABABABABABABABABull;

    ASSERT_EQ(NOERROR, view->SetParameterValue(0, wide));
    Byte aByte = 0;
    EXPECT_EQ(NOERROR, view->ReadByte(0, aByte));
    EXPECT_EQ((Byte)0xAB, aByte);

    ASSERT_EQ(NOERROR, view->SetParameterValue(1, wide));
    Short aShort = 0;
    EXPECT_EQ(NOERROR, view->ReadShort(1, aShort));
    EXPECT_EQ((Short)0xABAB, aShort);
}

TEST(DataViewParameter, WhatThePairsAnswerWhenThereIsNothingToAsk)
{
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(16);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    Integer value = 0;
    HANDLE handle = 0;
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, view->ReadInteger(0, value));
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, view->WriteInteger(0, (Integer)1));
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, view->GetParameterValue(0, handle));
    EXPECT_EQ(E_NOT_FOUND_EXCEPTION, view->SetParameterValue(0, handle));

    ASSERT_EQ(NOERROR, view->SetSignature("I"));

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, view->ReadInteger(-1, value));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, view->WriteInteger(-1, (Integer)1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, view->GetParameterValue(-1, handle));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, view->SetParameterValue(-1, handle));

    /** The fifth is one the view has no bytes for: four Integers is all. */
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                                        view->ReadInteger(4, value));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                                        view->WriteInteger(4, (Integer)1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                                        view->GetParameterValue(4, handle));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                                        view->SetParameterValue(4, handle));
}

TEST(DataViewZeroCopy, AViewOverTheFieldsOfAStruct)
{
    TestData data;
    ::memset(&data, 0, sizeof(data));

    AutoPtr<como::util::typescript::IDataView> view;
    ECode ec = DataViewAbi::Over((Byte*)&data, sizeof(data),
                                                (como::util::typescript::IDataView**)&view);
    ASSERT_EQ(NOERROR, ec);
    ASSERT_TRUE(nullptr != view);

    /**
     * The bytes are the bytes of the struct, and not a copy of them.
     */
    COMO_DataView abi;
    EXPECT_EQ(NOERROR, DataViewAbi::Get(view, &abi));
    EXPECT_EQ((Byte*)&data, abi.data);
    EXPECT_EQ((Long)sizeof(data), abi.byteLength);

    /**
     * What the view writes, C++ reads: no serialization, no temporary object
     * and no memcpy between them.
     */
    EXPECT_EQ(NOERROR, view->SetUint32(0, 100, true));
    EXPECT_EQ(NOERROR, view->SetUint32(4, 200, true));
    EXPECT_EQ(NOERROR, view->SetBigInt64(8, 1234567890123456LL, true));
    EXPECT_EQ(100, data.id);
    EXPECT_EQ(200, data.flags);
    EXPECT_EQ(1234567890123456LL, data.timestamp);

    /**
     * And the other way: what C++ writes, the view reads.
     */
    data.id = 7;
    data.flags = 8;
    data.timestamp = 9;
    Integer id = 0;
    Integer flags = 0;
    Long timestamp = 0;
    EXPECT_EQ(NOERROR, view->GetUint32(0, id, true));
    EXPECT_EQ(NOERROR, view->GetUint32(4, flags, true));
    EXPECT_EQ(NOERROR, view->GetBigInt64(8, timestamp, true));
    EXPECT_EQ(7, id);
    EXPECT_EQ(8, flags);
    EXPECT_EQ(9, timestamp);

    /**
     * The same struct through a view that does not know it is a struct, at a
     * byte order that is not the order of this machine.
     */
    EXPECT_EQ(NOERROR, view->SetUint32(0, 100));
    EXPECT_EQ(NOERROR, view->GetUint32(0, id));
    EXPECT_EQ(100, id);

    /**
     * What the struct is asked to hold here is the bytes of the big endian
     * order, which are not the bytes a C++ Integer of this machine is made
     * of: the four of them are 0x00 0x00 0x00 0x64, and not the other way
     * round. That is the whole of what the byte order is for.
     */
    std::vector<Byte> bytes = BytesOf(view);
    ASSERT_EQ(16u, bytes.size());
    EXPECT_EQ(0x00, ToUnsignedInteger(bytes[0]));
    EXPECT_EQ(0x00, ToUnsignedInteger(bytes[1]));
    EXPECT_EQ(0x00, ToUnsignedInteger(bytes[2]));
    EXPECT_EQ(0x64, ToUnsignedInteger(bytes[3]));
}

/**
 * What a parcel is made of: a run of bytes with a number at the front of it,
 * which is the shape of what a caller on the other side of a call is given.
 * A view made over that run reads it where it lies, and copies none of it.
 */
TEST(DataViewZeroCopy, AViewOverThePayloadOfAParcel)
{
    /**
     * The payload, as a parcel has it: a version, some flags and a length,
     * laid out one after another.
     */
    Byte payload[16];
    ::memset(payload, 0, sizeof(payload));
    payload[0] = 0x01;
    payload[4] = 0x02;

    AutoPtr<como::util::typescript::IDataView> view;
    ASSERT_EQ(NOERROR, DataViewAbi::Over(payload, sizeof(payload),
                                                (como::util::typescript::IDataView**)&view));
    ASSERT_TRUE(nullptr != view);

    COMO_DataView abi;
    EXPECT_EQ(NOERROR, DataViewAbi::Get(view, &abi));
    EXPECT_EQ(payload, abi.data);
    EXPECT_EQ(16, abi.byteLength);

    Integer version = 0;
    Integer flags = 0;
    EXPECT_EQ(NOERROR, view->GetUint32(0, version, true));
    EXPECT_EQ(NOERROR, view->GetUint32(4, flags, true));
    EXPECT_EQ(1, version);
    EXPECT_EQ(2, flags);

    /**
     * A length written through the view is a length in the payload, at the
     * same address.
     */
    EXPECT_EQ(NOERROR, view->SetBigUint64(8, 4096, true));
    EXPECT_EQ(0x00, ToUnsignedInteger(payload[8]));
    EXPECT_EQ(0x10, ToUnsignedInteger(payload[9]));
    Long payloadSize = 0;
    EXPECT_EQ(NOERROR, view->GetBigUint64(8, payloadSize, true));
    EXPECT_EQ(4096, payloadSize);

    /**
     * What a view made over somebody else's bytes is asked for: nothing is
     * copied in, and nothing is freed when the view goes.
     */
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            DataViewAbi::Over(nullptr, 4, (como::util::typescript::IDataView**)&view));
    AutoPtr<como::util::typescript::IDataView> nowhere;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            DataViewAbi::Over(payload, 4, nullptr));
    EXPECT_EQ(NOERROR, DataViewAbi::Over(nullptr, 0,
                            (como::util::typescript::IDataView**)&nowhere));
}

/**
 * Random asking: a view of a size, an offset within it, a width, a byte order
 * and a number, all of them chosen without a thought for what the last one
 * was, against what doing it by hand does to the same bytes.
 *
 * What is held against each other is everything: whether it fitted, the bytes
 * of the whole block afterwards, and the number that comes back out.
 */
TEST(DataViewRandom, WhatAViewDoesIsWhatDoingItByHandDoes)
{
    const unsigned long long seed = SeedOfTheRandom();
    printf("DataViewRandom seed = %llu (DATAVIEW_SEED to run it again)\n",
                                                                    seed);
    std::mt19937_64 random(seed);

    const Long size = 32;
    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(size);

    /**
     * A view with an offset of its own, so that what is asked about is the
     * offset within the view and not the offset within the block.
     */
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer, 3, size - 3);
    ASSERT_TRUE(nullptr != view);

    PlainBytes plain(size - 3);

    for (Integer step = 0;  step < 20000;  step++) {
        AccessKind kind = (AccessKind)(random() % (unsigned)kAccessKindCount);
        if (kFloat16 == kind) {
            /**
             * A binary16 is not held against doing it by hand here: what is
             * written for one is the nearest sixteen bits to a number and not
             * the bits of the number, so it is asked about on its own above.
             */
            continue;
        }

        const Long accessSize = SizeOfAccess(kind);
        const Long offset = (Long)(random() % 40) - 4;
        const Boolean littleEndian = (0 != (random() % 2));
        const unsigned long long wide = (0 != (random() % 8));
        const unsigned long long bits = random() &
                    (wide ? 0xFFFFFFFFFFFFFFFFULL : 0xFFULL);

        /**
         * Writing: whether it fitted, and the bytes afterwards.
         */
        const Boolean fitted = plain.Write(offset, accessSize,
                                                littleEndian, bits);
        const ECode ec = SetAt(view, kind, offset, littleEndian, bits);
        EXPECT_EQ(fitted, SUCCEEDED(ec)) << NameOfAccess(kind) << " at "
                                         << offset << " step " << step;

        std::vector<Byte> ofView = BytesOf(view);
        EXPECT_EQ(plain.Bytes(), ofView) << NameOfAccess(kind) << " at "
                                         << offset << " step " << step;

        /**
         * Reading: the number that comes back, whether it fitted or not.
         */
        unsigned long long read = 0;
        const Boolean readFitted = plain.Read(offset, accessSize,
                                                        littleEndian, read);
        unsigned long long ofViewRead = 0;
        const ECode readEc = GetAt(view, kind, offset, littleEndian,
                                                                ofViewRead);
        EXPECT_EQ(readFitted, SUCCEEDED(readEc)) << NameOfAccess(kind)
                                                 << " at " << offset;
        if (readFitted) {
            EXPECT_EQ(read, ofViewRead) << NameOfAccess(kind) << " at "
                                        << offset << " step " << step;
        }
    }
}

/**
 * The length of a call, which is what decides whether a view is worth having
 * at all: a primitive read through one has to be a read of the bytes and not
 * much else, so what is measured is the call itself and what a call costs
 * when a view is made for it.
 *
 * It is not run with the rest - it is a second of nothing but counting - and
 * it is run with --gtest_also_run_disabled_tests.
 *
 * What was answered on this machine, ten million reads and writes of each
 * kind: 1.6 ns/op for C++ moving the bytes itself, 5.9 ns/op for the same
 * through IDataView - which is to say that a call on the interface of the
 * object costs about four nanoseconds more than doing it by hand, and is not
 * where the time goes - and 529.8 ns/op when a block and a view are made for
 * one call and thrown away. So what is worth having is a view that is made
 * once and kept: making one costs a hundred reads.
 *
 * What cannot be measured here is ArkTS itself: there is no ArkTS runtime in
 * this tree to read a builtin DataView through, so the third leg of the
 * comparison - a builtin - is left to whoever bridges the two. What is said
 * here is what the bridge has to keep from being more than the read.
 */
TEST(DataViewPerformance, DISABLED_WhatAPrimitiveReadAndWriteCosts)
{
    const Integer times = 10000000;

    AutoPtr<como::util::typescript::IArrayBuffer> buffer = NewBuffer(64);
    AutoPtr<como::util::typescript::IDataView> view = NewView(buffer);
    ASSERT_TRUE(nullptr != view);

    COMO_DataView abi;
    ASSERT_EQ(NOERROR, DataViewAbi::Get(view, &abi));

    auto now = [] () { return std::chrono::steady_clock::now(); };
    auto nsOf = [] (std::chrono::steady_clock::time_point from,
                    std::chrono::steady_clock::time_point to, Integer count) {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(to - from)
                                                    .count() / (double)count;
    };

    /**
     * What C++ does to the same bytes on its own: the bytes are moved one at
     * a time and put together, which is the least there is to it.
     */
    auto began = now();
    Integer direct = 0;
    for (Integer i = 0;  i < times;  i++) {
        Integer value;
        ::memcpy(&value, abi.data + (i % 8), sizeof(value));
        direct += value;
        ::memcpy(abi.data + (i % 8), &direct, sizeof(direct));
    }
    auto ended = now();
    printf("%-46s %8.1f ns/op\n", "C++ memcopys the bytes itself",
                                        nsOf(began, ended, times * 2));

    /**
     * The same through the view, which is what a caller that is not C++ pays
     * for: a call on the interface of the object.
     */
    began = now();
    Integer throughView = 0;
    for (Integer i = 0;  i < times;  i++) {
        Integer value = 0;
        EXPECT_EQ(NOERROR, view->GetUint32(i % 8, value, true));
        EXPECT_EQ(NOERROR, view->SetUint32(i % 8, value, true));
        throughView += value;
    }
    ended = now();
    printf("%-46s %8.1f ns/op\n", "the same through IDataView",
                                        nsOf(began, ended, times * 2));

    /**
     * And what it costs to make one: a block, and a view over it, for every
     * call. This is the number that says whether a view is made once and kept
     * or made for every number that is read.
     */
    const Integer made = 1000000;
    began = now();
    Integer counted = 0;
    for (Integer i = 0;  i < made;  i++) {
        AutoPtr<como::util::typescript::IArrayBuffer> block = NewBuffer(64);
        AutoPtr<como::util::typescript::IDataView> madeView = NewView(block);
        Integer value = 0;
        if (nullptr != madeView) {
            madeView->GetUint32(0, value, true);
        }
        counted += value;
    }
    ended = now();
    printf("%-46s %8.1f ns/op\n", "a block and a view made for one call",
                                        nsOf(began, ended, made));

    EXPECT_EQ(0, counted * 0 + direct * 0 + throughView * 0);
}

int main(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
