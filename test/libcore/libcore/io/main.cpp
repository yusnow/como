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

#include "como.core.IAutoCloseable.h"
#include "libcore.io.CBufferIterator.h"
#include "libcore.io.CMemoryMappedFile.h"
#include "libcore.io.IBufferIterator.h"
#include "libcore.io.IMemoryMappedFile.h"
#include "libcore/io/MemoryMappedFile.h"
#include "libcore/io/NioBufferIterator.h"
#include <gtest/gtest.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cstdlib>
#include <cstring>

using como::Array;
using como::AutoPtr;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::HANDLE;
using como::IInterface;
using como::String;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IAutoCloseable;
using libcore::io::CBufferIterator;
using libcore::io::CMemoryMappedFile;
using libcore::io::IBufferIterator;
using libcore::io::IID_IBufferIterator;
using libcore::io::IID_IMemoryMappedFile;
using libcore::io::IMemoryMappedFile;
using libcore::io::MemoryMappedFile;
using libcore::io::NioBufferIterator;

namespace {

/**
 * How many bytes a body of bytes made for one of these cases holds.
 */
constexpr Integer BODY_LENGTH = 32;

/**
 * A body of bytes kept by the system, which is what a file that has been
 * mapped is: the page its bytes begin at and the number of them. It is made
 * with mmap(2) rather than handed a row from the heap, because a body of bytes
 * belongs to the system and asking the system to take it back is a thing this
 * class does.
 *
 * Byte n of a body is first + n, so every byte, and every number of two or
 * four bytes standing at any place of it, is a value of its own: a reading that
 * begins at the wrong place, or that takes the places of a number the other way
 * round, answers a number it was never given.
 *
 * A body made with a first byte of 0x10 is the one the cases read, and one made
 * with 0x40 stands beside it so that a reading that has come to be over the
 * wrong body is answered with a number that says so.
 */
class Body
{
public:
    explicit Body(
        /* [in] */ Byte first = 0x10)
        : mFirst(first)
    {
        void* address = mmap(nullptr, BODY_LENGTH, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (MAP_FAILED == address) {
            return;
        }
        mAddress = (HANDLE)address;
        for (Integer i = 0; i < BODY_LENGTH; ++i) {
            ((Byte*)mAddress)[i] = WhatStandsAt(i);
        }
    }

    ~Body()
    {
        if (0 != mAddress) {
            munmap((void*)mAddress, BODY_LENGTH);
        }
    }

    Boolean IsMade() const
    {
        return 0 != mAddress;
    }

    HANDLE Address() const
    {
        return mAddress;
    }

    Integer Length() const
    {
        return BODY_LENGTH;
    }

    Byte WhatStandsAt(
        /* [in] */ Integer place) const
    {
        return (Byte)(mFirst + place);
    }

    /**
     * The body has gone back to the system, so there is nothing left for this
     * class to give back.
     */
    void LetGo()
    {
        mAddress = 0;
    }

private:
    HANDLE mAddress = 0;
    Byte mFirst;
};

/**
 * Makes a body of bytes of the given length over the given address, the way a
 * caller makes one over a file it has just mapped.
 */
static AutoPtr<IMemoryMappedFile> AFileOver(
    /* [in] */ HANDLE address,
    /* [in] */ Long length)
{
    AutoPtr<IMemoryMappedFile> file;
    EXPECT_EQ(NOERROR,
            CMemoryMappedFile::New(address, length, IID_IMemoryMappedFile,
                    (IInterface**)&file));
    EXPECT_FALSE(file == nullptr);
    return file;
}

/**
 * Asks a body of bytes for a reading over its whole self, either with the
 * greater place of a number first or with its lesser one first.
 */
static AutoPtr<IBufferIterator> AReadingOf(
    /* [in] */ IMemoryMappedFile* file,
    /* [in] */ Boolean greaterPlaceFirst)
{
    AutoPtr<IBufferIterator> reading;
    ECode ec = (greaterPlaceFirst ? file->BigEndianIterator(&reading)
                                  : file->LittleEndianIterator(&reading));
    EXPECT_EQ(NOERROR, ec);
    EXPECT_FALSE(reading == nullptr);
    return reading;
}

/**
 * The whole number standing at the given place of a body, taken with the
 * greater place of it first. The places are worked out here rather than asked
 * of the class being tested, so that a reading that has taken them the other
 * way round is answered with a number that is not this one.
 */
static Integer GreaterPlaceFirstIntegerAt(
    /* [in] */ Integer place)
{
    return ((Integer)(0x10 + place) << 24) | ((Integer)(0x10 + place + 1) << 16)
            | ((Integer)(0x10 + place + 2) << 8) | (Integer)(0x10 + place + 3);
}

/**
 * The same with the lesser place of it first.
 */
static Integer LesserPlaceFirstIntegerAt(
    /* [in] */ Integer place)
{
    return ((Integer)(0x10 + place + 3) << 24) | ((Integer)(0x10 + place + 2) << 16)
            | ((Integer)(0x10 + place + 1) << 8) | (Integer)(0x10 + place);
}

} // namespace

/**
 * A reading takes the numbers standing in a body of bytes in the order the
 * reading was handed out to take them in: one made by bigEndianIterator takes
 * the greater place of a number first, one made by littleEndianIterator takes
 * its lesser place first - whatever the places lie as in memory. Each reading
 * takes what stands at the place it is at and moves on by what it took.
 */
TEST(NioBufferIteratorTest, TestWhatEachReadingAnswersInEachOrder)
{
    Body body;
    ASSERT_TRUE(body.IsMade());
    AutoPtr<IMemoryMappedFile> file = AFileOver(body.Address(), body.Length());
    ASSERT_FALSE(file == nullptr);

    AutoPtr<IBufferIterator> greaterFirst = AReadingOf(file, true);
    ASSERT_FALSE(greaterFirst == nullptr);

    Byte byte = 0;
    EXPECT_EQ(NOERROR, greaterFirst->ReadByte(&byte));
    EXPECT_EQ(body.WhatStandsAt(0), byte);

    Short shortNumber = 0;
    EXPECT_EQ(NOERROR, greaterFirst->ReadShort(&shortNumber));
    EXPECT_EQ((Short)0x1112, shortNumber);

    Integer integer = 0;
    EXPECT_EQ(NOERROR, greaterFirst->ReadInteger(&integer));
    EXPECT_EQ(GreaterPlaceFirstIntegerAt(3), integer);

    Integer place = -1;
    EXPECT_EQ(NOERROR, greaterFirst->Pos(&place));
    EXPECT_EQ(7, place);

    AutoPtr<IBufferIterator> lesserFirst = AReadingOf(file, false);
    ASSERT_FALSE(lesserFirst == nullptr);

    EXPECT_EQ(NOERROR, lesserFirst->ReadByte(&byte));
    EXPECT_EQ(body.WhatStandsAt(0), byte);

    EXPECT_EQ(NOERROR, lesserFirst->ReadShort(&shortNumber));
    EXPECT_EQ((Short)0x1211, shortNumber);

    EXPECT_EQ(NOERROR, lesserFirst->ReadInteger(&integer));
    EXPECT_EQ(LesserPlaceFirstIntegerAt(3), integer);

    EXPECT_EQ(NOERROR, lesserFirst->Pos(&place));
    EXPECT_EQ(7, place);
}

/**
 * A row of bytes and a row of whole numbers are read in one call, each at the
 * place in the row the caller says, and the reading moves on by as many bytes
 * as the row took - not by as many numbers as it holds.
 */
TEST(NioBufferIteratorTest, TestAWholeRowIsReadAtOnce)
{
    Body body;
    ASSERT_TRUE(body.IsMade());
    AutoPtr<IMemoryMappedFile> file = AFileOver(body.Address(), body.Length());
    ASSERT_FALSE(file == nullptr);
    AutoPtr<IBufferIterator> reading = AReadingOf(file, true);
    ASSERT_FALSE(reading == nullptr);

    Array<Byte> bytes(8);
    for (Integer i = 0; i < bytes.GetLength(); ++i) {
        bytes.Set(i, (Byte)0x7F);
    }

    EXPECT_EQ(NOERROR, reading->ReadByteArray(bytes, 2, 4));
    // The places the caller did not name are left as they were.
    EXPECT_EQ((Byte)0x7F, bytes[0]);
    EXPECT_EQ((Byte)0x7F, bytes[1]);
    EXPECT_EQ(body.WhatStandsAt(0), bytes[2]);
    EXPECT_EQ(body.WhatStandsAt(1), bytes[3]);
    EXPECT_EQ(body.WhatStandsAt(2), bytes[4]);
    EXPECT_EQ(body.WhatStandsAt(3), bytes[5]);
    EXPECT_EQ((Byte)0x7F, bytes[6]);

    Array<Integer> integers(3);
    for (Integer i = 0; i < integers.GetLength(); ++i) {
        integers.Set(i, (Integer)0x7F7F7F7F);
    }

    EXPECT_EQ(NOERROR, reading->ReadIntegerArray(integers, 1, 2));
    EXPECT_EQ((Integer)0x7F7F7F7F, integers[0]);
    EXPECT_EQ(GreaterPlaceFirstIntegerAt(4), integers[1]);
    EXPECT_EQ(GreaterPlaceFirstIntegerAt(8), integers[2]);

    Integer place = -1;
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(12, place);
}

/**
 * Where a reading stands is answered, and it is moved by a seek to a place
 * counted from the beginning of the body and by a skip counted from where it
 * stands; a skip of a negative number moves it back.
 */
TEST(NioBufferIteratorTest, TestWhereTheReadingStands)
{
    Body body;
    ASSERT_TRUE(body.IsMade());
    AutoPtr<IMemoryMappedFile> file = AFileOver(body.Address(), body.Length());
    ASSERT_FALSE(file == nullptr);
    AutoPtr<IBufferIterator> reading = AReadingOf(file, false);
    ASSERT_FALSE(reading == nullptr);

    Integer place = -1;
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(0, place);

    EXPECT_EQ(NOERROR, reading->Seek(4));
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(4, place);

    Byte byte = 0;
    EXPECT_EQ(NOERROR, reading->ReadByte(&byte));
    EXPECT_EQ(body.WhatStandsAt(4), byte);

    EXPECT_EQ(NOERROR, reading->Skip(3));
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(8, place);
    EXPECT_EQ(NOERROR, reading->ReadByte(&byte));
    EXPECT_EQ(body.WhatStandsAt(8), byte);

    // Back by five places, which is where the reading was before.
    EXPECT_EQ(NOERROR, reading->Skip(-5));
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(4, place);
    EXPECT_EQ(NOERROR, reading->ReadByte(&byte));
    EXPECT_EQ(body.WhatStandsAt(4), byte);
}

/**
 * A reading that would take what stands outside the body is refused, and the
 * place it stands at is left where it was: a caller that is told nothing was
 * read may read again from the same place. The last whole number the body does
 * hold is still read as its own, so it is the bytes that are not there that are
 * refused, not the last byte of the body.
 */
TEST(NioBufferIteratorTest, TestAReadingOutsideTheBodyIsRefused)
{
    Body body;
    ASSERT_TRUE(body.IsMade());
    AutoPtr<IMemoryMappedFile> file = AFileOver(body.Address(), body.Length());
    ASSERT_FALSE(file == nullptr);
    AutoPtr<IBufferIterator> reading = AReadingOf(file, true);
    ASSERT_FALSE(reading == nullptr);

    EXPECT_EQ(NOERROR, reading->Seek(body.Length() - 4));
    Integer integer = 0;
    EXPECT_EQ(NOERROR, reading->ReadInteger(&integer));
    EXPECT_EQ(GreaterPlaceFirstIntegerAt(body.Length() - 4), integer);

    // At the end of the body there is nothing left to read.
    Byte byte = 0x55;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByte(&byte));
    EXPECT_EQ((Byte)0x55, byte);

    Integer place = -1;
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(body.Length(), place);

    Short shortNumber = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadShort(&shortNumber));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadInteger(&integer));
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(body.Length(), place);

    // A whole number of four bytes with one byte of the body left.
    EXPECT_EQ(NOERROR, reading->Seek(body.Length() - 1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadInteger(&integer));
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(body.Length() - 1, place);

    // Beginning before the first byte.
    EXPECT_EQ(NOERROR, reading->Seek(-1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByte(&byte));

    // Moved past the end by a skip.
    EXPECT_EQ(NOERROR, reading->Seek(0));
    EXPECT_EQ(NOERROR, reading->Skip(body.Length() + 1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByte(&byte));

    // A row and a row of numbers that would be read from outside the body.
    Array<Byte> bytes(4);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByteArray(bytes, 0, 1));
    Array<Integer> integers(2);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadIntegerArray(integers, 0, 1));
}

/**
 * The row a reading is asked to fill has to have the room that is asked for:
 * a place in it before its first element, a place past its last one, or a count
 * that is not a count is refused. Nothing is read and nothing is written when
 * it is refused, and a call that asks for no byte at all asks nothing of the
 * row.
 */
TEST(NioBufferIteratorTest, TestARowThatIsTooShortIsRefused)
{
    Body body;
    ASSERT_TRUE(body.IsMade());
    AutoPtr<IMemoryMappedFile> file = AFileOver(body.Address(), body.Length());
    ASSERT_FALSE(file == nullptr);
    AutoPtr<IBufferIterator> reading = AReadingOf(file, true);
    ASSERT_FALSE(reading == nullptr);

    Array<Byte> bytes(4);
    for (Integer i = 0; i < bytes.GetLength(); ++i) {
        bytes.Set(i, (Byte)0x7F);
    }

    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByteArray(bytes, 3, 2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByteArray(bytes, -1, 1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByteArray(bytes, 0, -1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByteArray(bytes, 5, 0));

    Integer place = -1;
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(0, place);
    for (Integer i = 0; i < bytes.GetLength(); ++i) {
        EXPECT_EQ((Byte)0x7F, bytes[i]);
    }

    // Nothing asked for is nothing refused, wherever the place in the row is.
    EXPECT_EQ(NOERROR, reading->ReadByteArray(bytes, 4, 0));
    EXPECT_EQ(NOERROR, reading->ReadByteArray(bytes, 0, 4));
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(4, place);

    Array<Integer> integers(2);
    for (Integer i = 0; i < integers.GetLength(); ++i) {
        integers.Set(i, (Integer)0x7F7F7F7F);
    }
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadIntegerArray(integers, 2, 1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadIntegerArray(integers, -1, 1));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadIntegerArray(integers, 0, -1));
    EXPECT_EQ((Integer)0x7F7F7F7F, integers[0]);
    EXPECT_EQ((Integer)0x7F7F7F7F, integers[1]);
    EXPECT_EQ(NOERROR, reading->ReadIntegerArray(integers, 2, 0));
    EXPECT_EQ(NOERROR, reading->ReadIntegerArray(integers, 0, 2));
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(12, place);
}

/**
 * A body of no bytes is a body all the same: it answers its size, it hands out
 * readings, and every reading is refused because there is not one byte in it.
 */
TEST(NioBufferIteratorTest, TestAReadingOfNothing)
{
    Body body;
    ASSERT_TRUE(body.IsMade());
    AutoPtr<IMemoryMappedFile> file = AFileOver(body.Address(), 0);
    ASSERT_FALSE(file == nullptr);

    Integer size = -1;
    EXPECT_EQ(NOERROR, file->GetSize(&size));
    EXPECT_EQ(0, size);

    AutoPtr<IBufferIterator> reading = AReadingOf(file, true);
    ASSERT_FALSE(reading == nullptr);

    Integer place = -1;
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(0, place);

    Byte byte = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByte(&byte));
    Short shortNumber = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadShort(&shortNumber));
    Integer integer = 0;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadInteger(&integer));

    // It may still be moved about; every reading is still refused.
    EXPECT_EQ(NOERROR, reading->Seek(4));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByte(&byte));
    EXPECT_EQ(NOERROR, reading->Skip(-2));
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByte(&byte));
}

/**
 * Every reading asks the body it is over whether that body is still there, so a
 * reading over no body at all has nothing to ask: what Java answers from it is
 * NullPointerException, there being no object to ask. Here the call that made
 * the reading is answered instead of the reading - and a call that is refused
 * leaves the reading it was given as it was, so a caller that has one reading
 * already and asks for another over nothing has not lost the first.
 */
TEST(NioBufferIteratorTest, TestAReadingMustBeOverABodyThatIsThere)
{
    Body body;
    ASSERT_TRUE(body.IsMade());

    AutoPtr<IBufferIterator> reading;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            CBufferIterator::New(nullptr, body.Address(), body.Length(), false,
                    IID_IBufferIterator, (IInterface**)&reading));

    AutoPtr<IMemoryMappedFile> file = AFileOver(body.Address(), body.Length());
    ASSERT_FALSE(file == nullptr);
    AutoPtr<IBufferIterator> kept = AReadingOf(file, true);
    ASSERT_FALSE(kept == nullptr);

    NioBufferIterator* keptReading = static_cast<NioBufferIterator*>(kept.Get());
    ASSERT_FALSE(keptReading == nullptr);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            keptReading->Constructor(nullptr, body.Address(), body.Length(), false));

    Byte byte = 0;
    EXPECT_EQ(NOERROR, kept->ReadByte(&byte));
    EXPECT_EQ(body.WhatStandsAt(0), byte);
}

/**
 * What a reading is made over is a number of bytes that is a number of them and
 * an address whose last byte is still inside the address space: a length that
 * is not one, or an address whose bytes would run past the end of the address
 * space, is refused, as Java refuses it.
 */
TEST(NioBufferIteratorTest, TestABodyMustBeALengthThatLeavesRoomForItsAddress)
{
    Body body;
    ASSERT_TRUE(body.IsMade());
    AutoPtr<IMemoryMappedFile> file = AFileOver(body.Address(), body.Length());
    ASSERT_FALSE(file == nullptr);

    AutoPtr<IBufferIterator> reading;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CBufferIterator::New(file.Get(), body.Address(), -1, false,
                    IID_IBufferIterator, (IInterface**)&reading));
    // Three bytes short of the end of the address space, with eight bytes to
    // read: the last five of them are past 2^64 - 1.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CBufferIterator::New(file.Get(), (HANDLE)(-3), 8, false,
                    IID_IBufferIterator, (IInterface**)&reading));

    AutoPtr<IBufferIterator> kept = AReadingOf(file, true);
    ASSERT_FALSE(kept == nullptr);
    NioBufferIterator* keptReading = static_cast<NioBufferIterator*>(kept.Get());
    ASSERT_FALSE(keptReading == nullptr);

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            keptReading->Constructor(file.Get(), body.Address(), -1, false));
    Byte byte = 0;
    EXPECT_EQ(NOERROR, kept->ReadByte(&byte));
    EXPECT_EQ(body.WhatStandsAt(0), byte);
}

/**
 * A body of bytes answers how many there are in it and whether it has gone back
 * to the system; closing it takes its bytes back, and closing it again is not
 * an error and takes nothing back a second time.
 */
TEST(NioBufferIteratorTest, TestAFileAnswersItsSizeAndWhetherItIsClosed)
{
    Body body;
    ASSERT_TRUE(body.IsMade());
    AutoPtr<IMemoryMappedFile> file = AFileOver(body.Address(), body.Length());
    ASSERT_FALSE(file == nullptr);

    Integer size = -1;
    EXPECT_EQ(NOERROR, file->GetSize(&size));
    EXPECT_EQ(body.Length(), size);

    Boolean closed = true;
    EXPECT_EQ(NOERROR, file->IsClosed(&closed));
    EXPECT_FALSE(closed);

    AutoPtr<IAutoCloseable> closeable = IAutoCloseable::Probe(file.Get());
    ASSERT_FALSE(closeable == nullptr);
    EXPECT_EQ(NOERROR, closeable->Close());
    body.LetGo();

    EXPECT_EQ(NOERROR, file->IsClosed(&closed));
    EXPECT_TRUE(closed);
    EXPECT_EQ(NOERROR, closeable->Close());
    EXPECT_EQ(NOERROR, file->IsClosed(&closed));
    EXPECT_TRUE(closed);
}

/**
 * Once a body has gone back to the system, its bytes are not there to read: the
 * reading is refused as being over a body that has gone, and the row it was
 * asked to fill is looked at first, so a row that is too short is refused as
 * such rather than as a body that has gone. Where the reading stands is still
 * answered - asking that touches no byte - and the body hands out no more
 * readings and no longer answers its size.
 */
TEST(NioBufferIteratorTest, TestAClosedBodyAnswersNothing)
{
    Body body;
    ASSERT_TRUE(body.IsMade());
    AutoPtr<IMemoryMappedFile> file = AFileOver(body.Address(), body.Length());
    ASSERT_FALSE(file == nullptr);

    AutoPtr<IBufferIterator> reading = AReadingOf(file, true);
    ASSERT_FALSE(reading == nullptr);
    Byte byte = 0;
    EXPECT_EQ(NOERROR, reading->ReadByte(&byte));
    EXPECT_EQ(body.WhatStandsAt(0), byte);

    AutoPtr<IAutoCloseable> closeable = IAutoCloseable::Probe(file.Get());
    ASSERT_FALSE(closeable == nullptr);
    ASSERT_EQ(NOERROR, closeable->Close());
    body.LetGo();

    Integer place = -1;
    EXPECT_EQ(NOERROR, reading->Pos(&place));
    EXPECT_EQ(1, place);

    byte = 0x55;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, reading->ReadByte(&byte));
    EXPECT_EQ((Byte)0x55, byte);
    Short shortNumber = 0;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, reading->ReadShort(&shortNumber));
    Integer integer = 0;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, reading->ReadInteger(&integer));

    Array<Byte> bytes(4);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByteArray(bytes, 3, 2));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, reading->ReadByteArray(bytes, 0, 1));

    Array<Integer> integers(1);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadIntegerArray(integers, 1, 1));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, reading->ReadIntegerArray(integers, 0, 1));

    AutoPtr<IBufferIterator> another;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, file->BigEndianIterator(&another));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, file->LittleEndianIterator(&another));

    Integer size = -1;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, file->GetSize(&size));
}

/**
 * A reading is one over bytes the body keeps alive, so a reading is not made
 * over a body that has gone: Java's NioBufferIterator asks the body whether it
 * has been closed before it is made, and answers IllegalStateException when it
 * has. Here the call was taken in all the same, and what came back was a
 * reading whose every question was then answered with that body having gone.
 */
TEST(NioBufferIteratorTest, TestAReadingIsNotMadeOverABodyThatHasGone)
{
    Body body;
    ASSERT_TRUE(body.IsMade());
    AutoPtr<IMemoryMappedFile> file = AFileOver(body.Address(), body.Length());
    ASSERT_FALSE(file == nullptr);

    AutoPtr<IAutoCloseable> closeable = IAutoCloseable::Probe(file.Get());
    ASSERT_FALSE(closeable == nullptr);
    ASSERT_EQ(NOERROR, closeable->Close());
    body.LetGo();

    AutoPtr<IBufferIterator> reading;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION,
            CBufferIterator::New(file.Get(), body.Address(), 8, false,
                    IID_IBufferIterator, (IInterface**)&reading));
}

/**
 * A body of bytes is a number of bytes and where they begin, and a call that
 * says it is some other number of them is refused - leaving the body it was
 * given as it was, since what a body is was settled when it was made. A body
 * that has come to begin somewhere else is not a body any more: its bytes are
 * not the ones it was made over.
 */
TEST(NioBufferIteratorTest, TestACallThatIsRefusedLeavesTheFileAsItWas)
{
    Body first(0x10);
    Body second(0x40);
    ASSERT_TRUE(first.IsMade());
    ASSERT_TRUE(second.IsMade());
    AutoPtr<IMemoryMappedFile> file = AFileOver(first.Address(), 8);
    ASSERT_FALSE(file == nullptr);

    MemoryMappedFile* keptFile = MemoryMappedFile::From(file.Get());
    ASSERT_FALSE(keptFile == nullptr);

    // A size that is not a size of anything, and a size past what a body of
    // bytes may be.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, keptFile->Constructor(second.Address(), -1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            keptFile->Constructor(second.Address(), (Long)2147483648LL));

    Integer size = -1;
    EXPECT_EQ(NOERROR, file->GetSize(&size));
    EXPECT_EQ(8, size);

    AutoPtr<IBufferIterator> reading = AReadingOf(file, true);
    ASSERT_FALSE(reading == nullptr);
    Byte byte = 0;
    EXPECT_EQ(NOERROR, reading->ReadByte(&byte));
    EXPECT_EQ(first.WhatStandsAt(0), byte);
    EXPECT_EQ(NOERROR, reading->ReadByte(&byte));
    EXPECT_EQ(first.WhatStandsAt(1), byte);
}

/**
 * A file of bytes on the disk is mapped read-only, and what is read through the
 * reading is what stands in the file: eight bytes written there are the two
 * whole numbers 0x01020304 and 0x05060708 taken with the greater place first.
 * A file that is not there, and a file that holds nothing, is refused rather
 * than mapped.
 */
TEST(NioBufferIteratorTest, TestABodyOfBytesMappedFromTheDisk)
{
    char path[] = "/tmp/comoNioBufferIteratorXXXXXX";
    int fd = mkstemp(path);
    ASSERT_GE(fd, 0);
    const Byte written[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
    ASSERT_EQ((ssize_t)sizeof(written), write(fd, written, sizeof(written)));
    ASSERT_EQ(0, close(fd));

    AutoPtr<IMemoryMappedFile> file;
    ECode ec = MemoryMappedFile::MmapRO(String(path), &file);
    // The bytes are mapped, so the name they were written under may go.
    unlink(path);
    ASSERT_EQ(NOERROR, ec);
    ASSERT_FALSE(file == nullptr);

    Integer size = -1;
    EXPECT_EQ(NOERROR, file->GetSize(&size));
    EXPECT_EQ(8, size);

    AutoPtr<IBufferIterator> reading = AReadingOf(file, true);
    ASSERT_FALSE(reading == nullptr);

    Integer integer = 0;
    EXPECT_EQ(NOERROR, reading->ReadInteger(&integer));
    EXPECT_EQ((Integer)0x01020304, integer);
    EXPECT_EQ(NOERROR, reading->ReadInteger(&integer));
    EXPECT_EQ((Integer)0x05060708, integer);

    Byte byte = 0x55;
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, reading->ReadByte(&byte));

    AutoPtr<IAutoCloseable> closeable = IAutoCloseable::Probe(file.Get());
    ASSERT_FALSE(closeable == nullptr);
    EXPECT_EQ(NOERROR, closeable->Close());
}

/**
 * A file that is not there is not mapped, and neither is one that holds
 * nothing: there is nothing to map in a file of no bytes.
 */
TEST(NioBufferIteratorTest, TestAFileThatIsNotThereOrHoldsNothingIsRefused)
{
    AutoPtr<IMemoryMappedFile> file;
    ECode ec = MemoryMappedFile::MmapRO(
            String("/tmp/como-no-such-file-for-a-reading"), &file);
    EXPECT_NE(NOERROR, ec);
    EXPECT_TRUE(file == nullptr);

    char path[] = "/tmp/comoNioBufferIteratorEmptyXXXXXX";
    int fd = mkstemp(path);
    ASSERT_GE(fd, 0);
    ASSERT_EQ(0, close(fd));

    ec = MemoryMappedFile::MmapRO(String(path), &file);
    unlink(path);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ec);
    EXPECT_TRUE(file == nullptr);
}
