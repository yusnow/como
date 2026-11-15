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

// The channel side of the file package, asked for the first time: what goes
// over a channel, where its own position stands, and what it refuses. The
// truth of every answer is JDK 17 (probe /home/xilong/hd8t/tmp/gb140/
// FC140.java and FC140b.java, run 2026-11-01), which the implementation
// follows through pread and pwrite.

#include "como.io.CFileChannel.h"
#include "como.io.CFileDescriptor.h"
#include "como/io/ByteBufferFactory.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IMappedByteBuffer.h"
#include "como.io.channels.IFileLock.h"
#include "como.io.IFileDescriptor.h"
#include "como.io.channels.IFileChannel.h"
#include <gtest/gtest.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::E_UNSUPPORTED_OPERATION_EXCEPTION;
using como::io::CFileChannel;
using como::io::CFileDescriptor;
using como::io::ByteBufferFactory;
using como::io::IBuffer;
using como::io::IByteBuffer;
using como::io::IMappedByteBuffer;
using como::io::channels::IFileLock;
using como::io::IFileDescriptor;
using como::io::IID_IFileDescriptor;
using como::io::channels::IFileChannel;
using como::io::channels::IID_IFileChannel;
using como::io::E_IO_EXCEPTION;
using como::io::E_READ_ONLY_BUFFER_EXCEPTION;

/** A file of the test's own, with its name remembered so that it can be
 * unlinked when the holder is done with it. */
class AFile
{
public:
    ~AFile()
    {
        if (mFd >= 0) {
            close(mFd);
            unlink(mName);
        }
    }

    Boolean Make()
    {
        /**
         * Where a temporary file may stand is the machine's business: it is
         * asked for, and the directory the test runs in is the answer when
         * nothing says otherwise. A path written into the source makes the
         * test one machine's.
         */
        const char* room = getenv("TMPDIR");
        if ((nullptr == room) || ('\0' == room[0])) {
            room = ".";
        }
        snprintf(mName, sizeof(mName), "%s/fcXXXXXX", room);
        mFd = mkstemp(mName);
        return mFd >= 0;
    }

    /** The bytes of the file, read from the disk, not from any channel. */
    std::string WhatTheDiskHolds()
    {
        // Rewind is not needed: the test reads the whole file each time.
        Byte room[256] = {0};
        ssize_t n = pread(mFd, room, sizeof(room), 0);
        return (n <= 0) ? std::string() : std::string((char*)room, (size_t)n);
    }

    int mFd = -1;

private:
    char mName[128] = {0};
};

static AutoPtr<IFileChannel> AChannelOver(
    /* [in] */ AFile& f,
    /* [in] */ Boolean readable,
    /* [in] */ Boolean writable,
    /* [in] */ Boolean append = false)
{
    AutoPtr<IFileDescriptor> fd;
    if (FAILED(CFileDescriptor::New(f.mFd, IID_IFileDescriptor, (IInterface**)&fd))) {
        return nullptr;
    }
    AutoPtr<IFileChannel> channel;
    if (FAILED(CFileChannel::New(
            fd, readable, writable, append, IID_IFileChannel, (IInterface**)&channel))) {
        return nullptr;
    }
    return channel;
}

/** A buffer of the capacity given. */
static ECode ABufferOfCapacity(Integer capacity, AutoPtr<IByteBuffer>& buffer)
{
    IByteBuffer* b = nullptr;
    ECode ec = ByteBufferFactory::Allocate(capacity, &b);
    if (FAILED(ec)) {
        return ec;
    }
    buffer = b;
    b->Release();
    return NOERROR;
}

/** A buffer holding the text given, at the start. */
static AutoPtr<IByteBuffer> ABufferOf(const char* text)
{
    AutoPtr<IByteBuffer> buffer;
    if (FAILED(ABufferOfCapacity(8, buffer))) {
        return nullptr;
    }
    Integer filled = 0;
    for (; text[filled] != '\0'; filled++) {
        if (FAILED(buffer->Put((Byte)text[filled]))) {
            return nullptr;
        }
    }
    if (FAILED(IBuffer::Probe(buffer)->SetLimit(filled)) ||
            FAILED(IBuffer::Probe(buffer)->SetPosition(0))) {
        return nullptr;
    }
    return buffer;
}

/** The bytes of a buffer from its start to its position. */
static std::string WrittenIn(IByteBuffer* buffer)
{
    Integer pos = 0;
    if (FAILED(IBuffer::Probe(buffer)->GetPosition(pos))) {
        return "<no position>";
    }
    std::string out;
    for (Integer i = 0; i < pos; i++) {
        Byte b = 0;
        if (FAILED(buffer->Get(i, b))) {
            return "<no byte>";
        }
        out += (char)b;
    }
    return out;
}

TEST(FileChannelTest, WhatGoesOverMovesTheChannelAndWhatComesBack)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);

    Long pos = -1;
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    EXPECT_EQ(0, pos);

    Integer n = -1;
    ASSERT_EQ(NOERROR, ch->Write(ABufferOf("hello").Get(), n));
    EXPECT_EQ(5, n);
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    EXPECT_EQ(5, pos);
    Long size = -1;
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    EXPECT_EQ(5, size);

    // A second descriptor over the same file answers what was written,
    // which is what Force promised to put on the disk.
    ASSERT_EQ(NOERROR, ch->Force());
    EXPECT_STREQ("hello", f.WhatTheDiskHolds().c_str());

    ASSERT_EQ(NOERROR, ch->SetPosition(0));
    AutoPtr<IByteBuffer> dst;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(5, dst));
    ASSERT_EQ(NOERROR, ch->Read(dst.Get(), n));
    EXPECT_EQ(5, n);
    EXPECT_STREQ("hello", WrittenIn(dst).c_str());
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    EXPECT_EQ(5, pos);

    // The end of the file is answered as -1 rather than as 0, when there is
    // room to answer it in.
    AutoPtr<IByteBuffer> roomy;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(4, roomy));
    ASSERT_EQ(NOERROR, ch->Read(roomy.Get(), n));
    EXPECT_EQ(-1, n);

    // A buffer with no room in it is answered as 0 without reading, and a
    // buffer with nothing in it as 0 without writing.
    AutoPtr<IByteBuffer> full;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(3, full));
    ASSERT_EQ(NOERROR, IBuffer::Probe(full)->SetPosition(3));
    ASSERT_EQ(NOERROR, ch->Read(full.Get(), n));
    EXPECT_EQ(0, n);
    ASSERT_EQ(NOERROR, ch->Write(full.Get(), n));
    EXPECT_EQ(0, n);
}

TEST(FileChannelTest, ThePositionalQuestionsDoNotMoveTheChannel)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);
    Integer n = -1;
    ASSERT_EQ(NOERROR, ch->Write(ABufferOf("hello").Get(), n));
    ASSERT_EQ(NOERROR, ch->SetPosition(5));

    AutoPtr<IByteBuffer> dst;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(4, dst));
    ASSERT_EQ(NOERROR, ch->Read(dst.Get(), 1, n));
    EXPECT_EQ(4, n);
    EXPECT_STREQ("ello", WrittenIn(dst).c_str());
    Long pos = -1;
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    EXPECT_EQ(5, pos);

    ASSERT_EQ(NOERROR, ch->Write(ABufferOf("XY").Get(), 2, n));
    EXPECT_EQ(2, n);
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    EXPECT_EQ(5, pos);
    Long size = -1;
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    EXPECT_EQ(5, size);
    EXPECT_STREQ("heXYo", f.WhatTheDiskHolds().c_str());

    // Writing past the end grows the file.
    ASSERT_EQ(NOERROR, ch->Write(ABufferOf("Z").Get(), 9, n));
    EXPECT_EQ(1, n);
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    EXPECT_EQ(10, size);

    // A negative position is refused by both of the positional questions.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ch->Read(dst.Get(), -1, n));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ch->Write(ABufferOf("X").Get(), -1, n));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ch->SetPosition(-1));
}

TEST(FileChannelTest, TruncateTakesTheTailOffAndClampsThePlace)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);
    Integer n = -1;
    ASSERT_EQ(NOERROR, ch->Write(ABufferOf("hello").Get(), n));

    ASSERT_EQ(NOERROR, ch->SetPosition(4));
    ASSERT_EQ(NOERROR, ch->Truncate(3));
    Long size = -1, pos = -1;
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    EXPECT_EQ(3, size);
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    EXPECT_EQ(3, pos);
    EXPECT_STREQ("hel", f.WhatTheDiskHolds().c_str());

    // A size that is not smaller than what it holds leaves it alone.
    ASSERT_EQ(NOERROR, ch->Truncate(9));
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    EXPECT_EQ(3, size);
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ch->Truncate(-1));
}

TEST(FileChannelTest, AChannelMadeForAppendingWritesAtTheEnd)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    // The file starts as "heX", as the truth probe leaves it.
    ASSERT_EQ(3, write(f.mFd, "heX", 3));

    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, true);
    ASSERT_TRUE(ch != nullptr);
    // Whatever the position says, an appending channel writes at the end.
    ASSERT_EQ(NOERROR, ch->SetPosition(0));
    Integer n = -1;
    ASSERT_EQ(NOERROR, ch->Write(ABufferOf("AB").Get(), n));
    EXPECT_EQ(2, n);
    Long pos = -1;
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    EXPECT_EQ(5, pos);
    EXPECT_STREQ("heXAB", f.WhatTheDiskHolds().c_str());
}

TEST(FileChannelTest, AChannelRefusesWhatItWasNotMadeForAndWhatIsNotThere)
{
    AFile f;
    ASSERT_TRUE(f.Make());

    AutoPtr<IFileChannel> ro = AChannelOver(f, true, false, false);
    ASSERT_TRUE(ro != nullptr);
    Integer n = -1;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, ro->Write(ABufferOf("x").Get(), n));

    AutoPtr<IFileChannel> wo = AChannelOver(f, false, true, false);
    ASSERT_TRUE(wo != nullptr);
    AutoPtr<IByteBuffer> dst;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(2, dst));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, wo->Read(dst.Get(), n));

    // What is not there is refused before anything is read or written.
    AutoPtr<IFileChannel> rw = AChannelOver(f, true, true, false);
    ASSERT_TRUE(rw != nullptr);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, rw->Read(nullptr, n));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, rw->Write(nullptr, n));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, rw->Read(nullptr, 0, n));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, rw->Write(nullptr, 0, n));

    // The constructor takes no descriptor that is not there.
    AutoPtr<IFileChannel> none;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CFileChannel::New(
            nullptr, true, true, false, IID_IFileChannel, (IInterface**)&none));
}

TEST(FileChannelTest, ClosingAnswersAndEverythingAfterIsRefused)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);
    Boolean open = false;
    ASSERT_EQ(NOERROR, ch->IsOpen(open));
    EXPECT_TRUE(open);
    Integer n = -1;
    ASSERT_EQ(NOERROR, ch->Write(ABufferOf("hi").Get(), n));

    ASSERT_EQ(NOERROR, ch->Close());
    // A second time has no effect.
    ASSERT_EQ(NOERROR, ch->Close());
    // What is open is asked rather than refused: false, not an exception.
    ASSERT_EQ(NOERROR, ch->IsOpen(open));
    EXPECT_FALSE(open);

    AutoPtr<IByteBuffer> dst;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(2, dst));
    Long pos = -1;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->Read(dst.Get(), n));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->Write(ABufferOf("x").Get(), n));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->GetPosition(pos));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->SetPosition(0));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->Truncate(0));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->Force());
}

/**
 * The place moves on every kind of channel, whether or not that kind may
 * write, and the size counts the file rather than the channel; a channel
 * opened on an empty file answers 0 before anything is written. android's
 * own test_position_ReadOnly / test_position_WriteOnly / test_size_Init.
 */
TEST(FileChannelTest, ThePlaceMovesOnEveryKindOfChannelAndSizeCountsTheFile)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    ASSERT_EQ(4, write(f.mFd, "abcd", 4));
    // The channel starts where the descriptor stands, so the seed is
    // written and the descriptor put back before the channel is made.
    ASSERT_EQ(0, (long)lseek(f.mFd, 0, SEEK_SET));

    AutoPtr<IFileChannel> ro = AChannelOver(f, true, false, false);
    ASSERT_TRUE(ro != nullptr);
    Long pos = -1, size = -1;
    ASSERT_EQ(NOERROR, ro->GetPosition(pos));
    EXPECT_EQ(0, pos);
    ASSERT_EQ(NOERROR, ro->GetSize(size));
    EXPECT_EQ(4, size);
    // A channel made only for reading still has a place that may be set.
    ASSERT_EQ(NOERROR, ro->SetPosition(2));
    ASSERT_EQ(NOERROR, ro->GetPosition(pos));
    EXPECT_EQ(2, pos);
    AutoPtr<IByteBuffer> dst;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(2, dst));
    Integer n = -1;
    ASSERT_EQ(NOERROR, ro->Read(dst.Get(), n));
    EXPECT_EQ(2, n);
    EXPECT_STREQ("cd", WrittenIn(dst).c_str());
    ASSERT_EQ(NOERROR, ro->GetPosition(pos));
    EXPECT_EQ(4, pos);

    // A channel made only for writing answers the same questions, and its
    // place is set the same way.
    AutoPtr<IByteBuffer> nothing;
    AutoPtr<IFileChannel> wo = AChannelOver(f, false, true, false);
    ASSERT_TRUE(wo != nullptr);
    ASSERT_EQ(NOERROR, wo->GetPosition(pos));
    EXPECT_EQ(0, pos);
    ASSERT_EQ(NOERROR, wo->GetSize(size));
    EXPECT_EQ(4, size);
    ASSERT_EQ(NOERROR, wo->SetPosition(1));
    ASSERT_EQ(NOERROR, wo->GetPosition(pos));
    EXPECT_EQ(1, pos);

    // A channel over an empty file answers 0 before anything is written,
    // and one opened on a file whose descriptor already stands somewhere
    // starts where the descriptor stands.
    AFile empty;
    ASSERT_TRUE(empty.Make());
    AutoPtr<IFileChannel> fresh = AChannelOver(empty, true, true, false);
    ASSERT_TRUE(fresh != nullptr);
    ASSERT_EQ(NOERROR, fresh->GetSize(size));
    EXPECT_EQ(0, size);
    ASSERT_EQ(NOERROR, fresh->GetPosition(pos));
    EXPECT_EQ(0, pos);
}

/**
 * Only the room there is is filled, the end of the file answers -1, and a
 * write past the end grows the file without moving the place when it is the
 * positional question. android's test_readLByteBuffer_LimitedCapacity,
 * test_readLByteBufferJ_Position_BeyondFileLimit and the write past the end.
 */
TEST(FileChannelTest, OnlyTheRoomThereIsIsFilledAndWhatIsPastTheEndAnswersMinusOne)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    ASSERT_EQ(5, write(f.mFd, "abcde", 5));
    ASSERT_EQ(0, (long)lseek(f.mFd, 0, SEEK_SET));

    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);
    // Two bytes of room over a file of five: two bytes are read, and the
    // place moves by what was read rather than by what was asked for.
    AutoPtr<IByteBuffer> two;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(2, two));
    Integer n = -1;
    ASSERT_EQ(NOERROR, ch->Read(two.Get(), n));
    EXPECT_EQ(2, n);
    EXPECT_STREQ("ab", WrittenIn(two).c_str());
    Long pos = -1;
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    EXPECT_EQ(2, pos);
    // And the rest of the room, nine bytes of it, only finds three.
    AutoPtr<IByteBuffer> rest;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(9, rest));
    ASSERT_EQ(NOERROR, ch->Read(rest.Get(), n));
    EXPECT_EQ(3, n);
    EXPECT_STREQ("cde", WrittenIn(rest).c_str());

    // The positional read past the end answers -1 and leaves the place.
    AutoPtr<IByteBuffer> roomy;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(4, roomy));
    ASSERT_EQ(NOERROR, ch->Read(roomy.Get(), 99, n));
    EXPECT_EQ(-1, n);
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    EXPECT_EQ(5, pos);

    // A positional write past the end grows the file and leaves the place.
    ASSERT_EQ(NOERROR, ch->Write(ABufferOf("Z").Get(), 8, n));
    EXPECT_EQ(1, n);
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    EXPECT_EQ(5, pos);
    Long size = -1;
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    EXPECT_EQ(9, size);

    // A place set past the end and then written through grows the file to
    // the place plus what was written.
    ASSERT_EQ(NOERROR, ch->SetPosition(11));
    ASSERT_EQ(NOERROR, ch->Write(ABufferOf("Q").Get(), n));
    EXPECT_EQ(1, n);
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    EXPECT_EQ(12, size);
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    EXPECT_EQ(12, pos);
}

/**
 * What the system is holding is written through whatever the channel was
 * made for: java's force says nothing about writing, and a channel made only
 * for reading answers it as well (probe FC141.java: roForce=ok).
 */
TEST(FileChannelTest, ForceAsksTheSystemOnAChannelMadeOnlyForReading)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    ASSERT_EQ(3, write(f.mFd, "abc", 3));
    ASSERT_EQ(0, (long)lseek(f.mFd, 0, SEEK_SET));

    AutoPtr<IFileChannel> ro = AChannelOver(f, true, false, false);
    ASSERT_TRUE(ro != nullptr);
    EXPECT_EQ(NOERROR, ro->Force());

    AutoPtr<IFileChannel> wo = AChannelOver(f, false, true, false);
    ASSERT_TRUE(wo != nullptr);
    EXPECT_EQ(NOERROR, wo->Force());
}

//-------------------------------------------------------------------------
// test_map_* of harmony's FileChannelTest: a run of the file laid out in
// memory. The three kinds are java's MapMode in the order it names them:
// 0 read only, 1 read and write, 2 a private copy.
//-------------------------------------------------------------------------

TEST(FileChannelTest, WhatIsMappedIsTheFileItself)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);
    Integer n = -1;
    ASSERT_EQ(NOERROR, ch->Write(ABufferOf("hello").Get(), n));

    AutoPtr<IMappedByteBuffer> mapped;
    ASSERT_EQ(NOERROR, ch->Map(1, 0, 5, mapped));
    ASSERT_TRUE(mapped != nullptr);
    // The three questions of a mapping are on IMappedByteBuffer; the bytes
    // themselves are read and written through IByteBuffer, which the same
    // object answers.
    AutoPtr<IByteBuffer> bytes = IByteBuffer::Probe(mapped.Get());
    ASSERT_TRUE(bytes != nullptr);
    AutoPtr<IBuffer> asBuffer = IBuffer::Probe(mapped.Get());
    Integer capacity = 0;
    ASSERT_EQ(NOERROR, asBuffer->GetCapacity(capacity));
    EXPECT_EQ(5, capacity);

    // Reading the buffer reads the file.
    std::string what;
    for (Integer i = 0; i < 5; i++) {
        Byte b = 0;
        ASSERT_EQ(NOERROR, bytes->Get(i, b));
        what += (char)b;
    }
    EXPECT_STREQ("hello", what.c_str());

    // Writing the buffer writes the file.
    ASSERT_EQ(NOERROR, bytes->Put(1, (Byte)'E'));
    ASSERT_EQ(NOERROR, mapped->Force());
    EXPECT_STREQ("hEllo", f.WhatTheDiskHolds().c_str());
}

TEST(FileChannelTest, AMappingOfAnotherPlaceStartsThere)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    ASSERT_EQ(5, write(f.mFd, "abcde", 5));
    ASSERT_EQ(0, (long)lseek(f.mFd, 0, SEEK_SET));
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);

    AutoPtr<IMappedByteBuffer> mapped;
    ASSERT_EQ(NOERROR, ch->Map(1, 2, 3, mapped));
    ASSERT_TRUE(mapped != nullptr);
    AutoPtr<IByteBuffer> bytes = IByteBuffer::Probe(mapped.Get());
    ASSERT_TRUE(bytes != nullptr);
    std::string what;
    for (Integer i = 0; i < 3; i++) {
        Byte b = 0;
        ASSERT_EQ(NOERROR, bytes->Get(i, b));
        what += (char)b;
    }
    EXPECT_STREQ("cde", what.c_str());
}

TEST(FileChannelTest, AReadOnlyMappingRefusesWritingAndWhatCannotIsRefusedAtTheMapping)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    ASSERT_EQ(3, write(f.mFd, "abc", 3));
    ASSERT_EQ(0, (long)lseek(f.mFd, 0, SEEK_SET));

    AutoPtr<IFileChannel> rw = AChannelOver(f, true, true, false);
    ASSERT_TRUE(rw != nullptr);
    AutoPtr<IMappedByteBuffer> readOnly;
    ASSERT_EQ(NOERROR, rw->Map(0, 0, 3, readOnly));
    ASSERT_TRUE(readOnly != nullptr);
    AutoPtr<IByteBuffer> asBytes = IByteBuffer::Probe(readOnly.Get());
    ASSERT_TRUE(asBytes != nullptr);
    Byte b = 0;
    ASSERT_EQ(NOERROR, asBytes->Get(0, b));
    EXPECT_EQ((Byte)'a', b);
    EXPECT_EQ(E_READ_ONLY_BUFFER_EXCEPTION, asBytes->Put(0, (Byte)'X'));

    // A kind that writes needs a channel that may write, and a kind that
    // reads needs one that may read (java's NonWritable/NonReadableChannel).
    AutoPtr<IFileChannel> ro = AChannelOver(f, true, false, false);
    ASSERT_TRUE(ro != nullptr);
    AutoPtr<IMappedByteBuffer> none;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, ro->Map(1, 0, 3, none));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, ro->Map(2, 0, 3, none));
    AutoPtr<IFileChannel> wo = AChannelOver(f, false, true, false);
    ASSERT_TRUE(wo != nullptr);
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, wo->Map(0, 0, 3, none));
    EXPECT_TRUE(none == nullptr);
}

TEST(FileChannelTest, APrivateMappingChangesWithoutTouchingTheFile)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    ASSERT_EQ(3, write(f.mFd, "abc", 3));
    ASSERT_EQ(0, (long)lseek(f.mFd, 0, SEEK_SET));
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);

    AutoPtr<IMappedByteBuffer> mapped;
    ASSERT_EQ(NOERROR, ch->Map(2, 0, 3, mapped));
    ASSERT_TRUE(mapped != nullptr);
    AutoPtr<IByteBuffer> bytes = IByteBuffer::Probe(mapped.Get());
    ASSERT_TRUE(bytes != nullptr);
    ASSERT_EQ(NOERROR, bytes->Put(0, (Byte)'X'));
    Byte b = 0;
    ASSERT_EQ(NOERROR, bytes->Get(0, b));
    EXPECT_EQ((Byte)'X', b);
    ASSERT_EQ(NOERROR, mapped->Force());
    // What was written is seen by this mapping alone.
    EXPECT_STREQ("abc", f.WhatTheDiskHolds().c_str());
}

TEST(FileChannelTest, WhatIsNotAMappingIsRefused)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);
    AutoPtr<IMappedByteBuffer> mapped;
    // A mode that is not one of the three.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ch->Map(3, 0, 1, mapped));
    // A place or a run of nothing.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ch->Map(1, -1, 1, mapped));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ch->Map(1, 0, -1, mapped));
    // A run more than a buffer can hold.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ch->Map(1, 0, 0x80000000L, mapped));
    EXPECT_TRUE(mapped == nullptr);

    ASSERT_EQ(NOERROR, ch->Close());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->Map(1, 0, 1, mapped));
}

//-------------------------------------------------------------------------
// test_lock* / test_lockJJZ_* of harmony's FileChannelTest, and what
// FileLockTest asks of the lock itself: a run of the file held against other
// callers, answered with where it stands, whether it is shared and whether it
// still stands. java's OverlappingFileLockException is answered here with
// E_ILLEGAL_STATE_EXCEPTION, as every closed-state refusal of this interface is.
//-------------------------------------------------------------------------

TEST(FileChannelTest, ALockStandsUntilItIsLetGoOf)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);

    AutoPtr<IFileLock> lock;
    ASSERT_EQ(NOERROR, ch->Lock(lock));
    ASSERT_TRUE(lock != nullptr);
    Boolean valid = false, shared = true;
    ASSERT_EQ(NOERROR, lock->IsValid(valid));
    EXPECT_TRUE(valid);
    ASSERT_EQ(NOERROR, lock->IsShared(shared));
    EXPECT_FALSE(shared);
    // A lock of the whole file begins at nothing and reaches as far as a Long
    // reaches, which is what java answers as well.
    Long position = -1, size = -1;
    ASSERT_EQ(NOERROR, lock->GetPosition(position));
    EXPECT_EQ(0, position);
    ASSERT_EQ(NOERROR, lock->GetSize(size));
    EXPECT_EQ((Long)0x7FFFFFFFFFFFFFFF, size);

    ASSERT_EQ(NOERROR, lock->Unlock());
    ASSERT_EQ(NOERROR, lock->IsValid(valid));
    EXPECT_FALSE(valid);
    // Letting go a second time has no effect.
    EXPECT_EQ(NOERROR, lock->Unlock());
}

TEST(FileChannelTest, ARunLockedIsTheRunAsked)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);

    AutoPtr<IFileLock> lock;
    ASSERT_EQ(NOERROR, ch->Lock(2, 3, false, lock));
    ASSERT_TRUE(lock != nullptr);
    Long position = -1, size = -1;
    ASSERT_EQ(NOERROR, lock->GetPosition(position));
    EXPECT_EQ(2, position);
    ASSERT_EQ(NOERROR, lock->GetSize(size));
    EXPECT_EQ(3, size);

    // What stands over the run and what does not.
    Boolean overlaps = true;
    ASSERT_EQ(NOERROR, lock->Overlaps(0, 2, overlaps));
    EXPECT_FALSE(overlaps);
    ASSERT_EQ(NOERROR, lock->Overlaps(1, 2, overlaps));
    EXPECT_TRUE(overlaps);
    ASSERT_EQ(NOERROR, lock->Overlaps(4, 1, overlaps));
    EXPECT_TRUE(overlaps);
    ASSERT_EQ(NOERROR, lock->Overlaps(5, 1, overlaps));
    EXPECT_FALSE(overlaps);
    ASSERT_EQ(NOERROR, lock->Overlaps(0, 100, overlaps));
    EXPECT_TRUE(overlaps);
    ASSERT_EQ(NOERROR, lock->Unlock());
}

TEST(FileChannelTest, TwoLocksOfOneRunCannotBothStand)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);

    AutoPtr<IFileLock> first;
    ASSERT_EQ(NOERROR, ch->Lock(0, 5, false, first));
    ASSERT_TRUE(first != nullptr);

    // The same run, a run standing over it, and the whole file: all refused
    // while the first stands (java's OverlappingFileLockException).
    AutoPtr<IFileLock> second;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->Lock(0, 5, false, second));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->Lock(3, 2, false, second));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->Lock(second));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->TryLock(0, 5, false, second));
    EXPECT_TRUE(second == nullptr);

    // A run that does not stand over it is taken, and once the first is let
    // go of, the run it held is free again.
    ASSERT_EQ(NOERROR, ch->Lock(6, 2, false, second));
    ASSERT_EQ(NOERROR, second->Unlock());
    ASSERT_EQ(NOERROR, first->Unlock());
    ASSERT_EQ(NOERROR, ch->Lock(0, 5, false, second));
    ASSERT_EQ(NOERROR, second->Unlock());
}

TEST(FileChannelTest, TwoSharedLocksOfOneRunCanBothStand)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);

    AutoPtr<IFileLock> one;
    ASSERT_EQ(NOERROR, ch->Lock(0, 9, true, one));
    ASSERT_TRUE(one != nullptr);
    Boolean shared = false;
    ASSERT_EQ(NOERROR, one->IsShared(shared));
    EXPECT_TRUE(shared);
    // A second shared lock over the same run stands as well; an exclusive one
    // does not.
    AutoPtr<IFileLock> two;
    ASSERT_EQ(NOERROR, ch->Lock(0, 9, true, two));
    ASSERT_TRUE(two != nullptr);
    AutoPtr<IFileLock> three;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->Lock(0, 9, false, three));
    ASSERT_EQ(NOERROR, one->Unlock());
    ASSERT_EQ(NOERROR, two->Unlock());
}

TEST(FileChannelTest, WhatIsNotALockIsRefusedAndClosingLetsGoOfIt)
{
    AFile f;
    ASSERT_TRUE(f.Make());
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true, false);
    ASSERT_TRUE(ch != nullptr);
    AutoPtr<IFileLock> lock;
    // A place or a run of nothing.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ch->Lock(-1, 1, false, lock));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, ch->Lock(0, -1, false, lock));
    EXPECT_TRUE(lock == nullptr);

    // Closing the channel lets go of the locks it stands behind.
    ASSERT_EQ(NOERROR, ch->Lock(0, 4, false, lock));
    ASSERT_TRUE(lock != nullptr);
    ASSERT_EQ(NOERROR, ch->Close());
    Boolean valid = true;
    ASSERT_EQ(NOERROR, lock->IsValid(valid));
    EXPECT_FALSE(valid);

    // And a closed channel takes no new lock.
    AutoPtr<IFileLock> none;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->Lock(0, 4, false, none));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, ch->Lock(none));
}

//-------------------------------------------------------------------------
// test_transferTo* / test_transferFrom* of harmony's FileChannelTest. This
// tree has one kind of channel, so what a run is handed to is a channel over
// another file; the place of the channel a run comes from moves, the place of
// the one it goes to is the one asked (docs §6.155).
//-------------------------------------------------------------------------

TEST(FileChannelTest, ARunIsWrittenToAnotherFileAtItsPlace)
{
    AFile from, to;
    ASSERT_TRUE(from.Make());
    ASSERT_TRUE(to.Make());
    AutoPtr<IFileChannel> source = AChannelOver(from, true, true, false);
    AutoPtr<IFileChannel> target = AChannelOver(to, true, true, false);
    ASSERT_TRUE(source != nullptr);
    ASSERT_TRUE(target != nullptr);
    Integer n = -1;
    ASSERT_EQ(NOERROR, source->Write(ABufferOf("hello").Get(), n));

    Long moved = -1;
    ASSERT_EQ(NOERROR, source->TransferTo(0, 5, target.Get(), moved));
    EXPECT_EQ(5, moved);
    // This channel's place does not move; the target's does, by what went in.
    Long pos = -1;
    ASSERT_EQ(NOERROR, source->GetPosition(pos));
    EXPECT_EQ(5, pos);
    ASSERT_EQ(NOERROR, target->GetPosition(pos));
    EXPECT_EQ(5, pos);
    EXPECT_STREQ("hello", to.WhatTheDiskHolds().c_str());

    // What is written goes in at the target's own place, wherever that
    // stands: from place 1, two bytes of "he" land over "el".
    ASSERT_EQ(NOERROR, target->SetPosition(1));
    ASSERT_EQ(NOERROR, source->TransferTo(0, 2, target.Get(), moved));
    EXPECT_EQ(2, moved);
    ASSERT_EQ(NOERROR, target->GetPosition(pos));
    EXPECT_EQ(3, pos);
    EXPECT_STREQ("hhelo", to.WhatTheDiskHolds().c_str());

    // Reading past the end moves only what there is, and nothing at all is
    // answered as 0.
    ASSERT_EQ(NOERROR, source->TransferTo(3, 10, target.Get(), moved));
    EXPECT_EQ(2, moved);
    ASSERT_EQ(NOERROR, source->TransferTo(9, 4, target.Get(), moved));
    EXPECT_EQ(0, moved);
}

TEST(FileChannelTest, ARunIsReadFromAnotherFileAtItsPlace)
{
    AFile from, to;
    ASSERT_TRUE(from.Make());
    ASSERT_TRUE(to.Make());
    ASSERT_EQ(5, write(from.mFd, "abcde", 5));
    ASSERT_EQ(0, (long)lseek(from.mFd, 0, SEEK_SET));
    AutoPtr<IFileChannel> source = AChannelOver(from, true, false, false);
    AutoPtr<IFileChannel> target = AChannelOver(to, true, true, false);
    ASSERT_TRUE(source != nullptr);
    ASSERT_TRUE(target != nullptr);

    // What comes out begins where the source channel's place stands, which is
    // what java's transferFrom does with a channel over a file.
    ASSERT_EQ(NOERROR, source->SetPosition(2));
    Long moved = -1;
    ASSERT_EQ(NOERROR, target->TransferFrom(source.Get(), 0, 3, moved));
    EXPECT_EQ(3, moved);
    EXPECT_STREQ("cde", to.WhatTheDiskHolds().c_str());
    // The source's place moved by what came out; the target's did not.
    Long pos = -1;
    ASSERT_EQ(NOERROR, source->GetPosition(pos));
    EXPECT_EQ(5, pos);
    ASSERT_EQ(NOERROR, target->GetPosition(pos));
    EXPECT_EQ(0, pos);
}

TEST(FileChannelTest, WhatCannotBeTransferredIsRefused)
{
    AFile from, to;
    ASSERT_TRUE(from.Make());
    ASSERT_TRUE(to.Make());
    AutoPtr<IFileChannel> source = AChannelOver(from, true, true, false);
    AutoPtr<IFileChannel> target = AChannelOver(to, true, true, false);
    ASSERT_TRUE(source != nullptr);
    ASSERT_TRUE(target != nullptr);
    Long moved = -1;

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, source->TransferTo(0, 1, nullptr, moved));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, target->TransferFrom(nullptr, 0, 1, moved));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, source->TransferTo(-1, 1, target.Get(), moved));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, source->TransferTo(0, -1, target.Get(), moved));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, target->TransferFrom(source.Get(), -1, 1, moved));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, target->TransferFrom(source.Get(), 0, -1, moved));

    // A channel that may not read cannot give a run, and one that may not
    // write cannot take it (java's NonReadable/NonWritableChannel).
    AutoPtr<IFileChannel> wo = AChannelOver(from, false, true, false);
    ASSERT_TRUE(wo != nullptr);
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, wo->TransferTo(0, 1, target.Get(), moved));
    AutoPtr<IFileChannel> ro = AChannelOver(to, true, false, false);
    ASSERT_TRUE(ro != nullptr);
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, ro->TransferFrom(source.Get(), 0, 1, moved));

    // A channel that is closed on either side is refused.
    ASSERT_EQ(NOERROR, target->Close());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, source->TransferTo(0, 1, target.Get(), moved));
    AutoPtr<IFileChannel> other = AChannelOver(to, true, true, false);
    ASSERT_TRUE(other != nullptr);
    ASSERT_EQ(NOERROR, source->Close());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, other->TransferFrom(source.Get(), 0, 1, moved));
}

TEST(FileChannelTest, ACountOfNothingMovesNothing)
{
    AFile from, to;
    ASSERT_TRUE(from.Make());
    ASSERT_TRUE(to.Make());
    ASSERT_EQ(3, write(from.mFd, "abc", 3));
    ASSERT_EQ(0, (long)lseek(from.mFd, 0, SEEK_SET));
    AutoPtr<IFileChannel> source = AChannelOver(from, true, true, false);
    AutoPtr<IFileChannel> target = AChannelOver(to, true, true, false);
    ASSERT_TRUE(source != nullptr);
    ASSERT_TRUE(target != nullptr);
    Long moved = -1;
    ASSERT_EQ(NOERROR, source->TransferTo(0, 0, target.Get(), moved));
    EXPECT_EQ(0, moved);
    ASSERT_EQ(NOERROR, target->TransferFrom(source.Get(), 0, 0, moved));
    EXPECT_EQ(0, moved);
    EXPECT_STREQ("", to.WhatTheDiskHolds().c_str());
}

//---- what java answers about positions, windows and the end of a file ------
//
// Fifteen questions put to java.nio.channels.FileChannel over the same file
// (a probe in /home/xilong/hd8t/tmp/jprobe/fc/F.java), answered here one by one.
// What java's ClosedChannelException is answered as E_ILLEGAL_STATE_EXCEPTION
// is the tree's way of saying it: there is no closed-channel code of its own.

namespace {

/** The bytes on the disk behind the file, as hex, read without any channel. */
std::string HexOf(AFile& f)
{
    static const char* DIGITS = "0123456789abcdef";
    std::string bytes = f.WhatTheDiskHolds();
    std::string out;
    for (size_t i = 0; i < bytes.size(); i++) {
        unsigned char b = (unsigned char)bytes[i];
        out.push_back(DIGITS[b >> 4]);
        out.push_back(DIGITS[b & 0xF]);
    }
    return out;
}

/** The bytes the file was made to hold: written behind the channel's back. */
void Fill(AFile& f, const char* text)
{
    size_t n = strlen(text);
    (void)!pwrite(f.mFd, text, n, 0);
    (void)ftruncate(f.mFd, (off_t)n);
}

/** What is in the buffer, from its start to where it is. */
std::string TakenOut(IByteBuffer* buffer)
{
    IBuffer* b = IBuffer::Probe(buffer);
    Integer pos = 0;
    b->GetPosition(pos);
    std::string out;
    Byte one = 0;
    for (Integer i = 0; i < pos; i++) {
        if (FAILED(buffer->Get(i, one))) {
            return std::string("?");
        }
        out.push_back((char)one);
    }
    return out;
}

String NameOfCode(ECode ec)
{
    switch (ec) {
        case E_ILLEGAL_ARGUMENT_EXCEPTION: return String("!E_ILLEGAL_ARGUMENT_EXCEPTION");
        case E_ILLEGAL_STATE_EXCEPTION:    return String("!E_ILLEGAL_STATE_EXCEPTION");
        default: break;
    }
    return String::Format("!0x%x", (Integer)ec);
}

}  // namespace

TEST(FileChannelTest, WhatJavaAnswersAboutPositionsWindowsAndTheEndOfAFile)
{
    AFile f;
    ASSERT_TRUE(f.Make());

    std::vector<String> said;
    auto say = [&said](const String& line) { said.push_back(line); };

    // 1, 2: what the channel says of itself at the start.
    Fill(f, "hello world");
    AutoPtr<IFileChannel> ch = AChannelOver(f, true, true);
    ASSERT_TRUE(ch != nullptr);

    Long size = -1;
    Long pos = -1;
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    say(String::Format("size=%lld", size));
    say(String::Format("pos=%lld", pos));

    // 3, 4: eight bytes read, and where the position stands afterwards.
    AutoPtr<IByteBuffer> b;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(8, b));
    Integer got = -1;
    ASSERT_EQ(NOERROR, ch->Read(b, got));
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    say(String::Format("read8=%d:%s", got, TakenOut(b).c_str()));
    say(String::Format("pos=%lld", pos));

    // 5: a read at the end of the file.
    ASSERT_EQ(NOERROR, ch->SetPosition(size));
    ASSERT_EQ(NOERROR, ABufferOfCapacity(8, b));
    ASSERT_EQ(NOERROR, ch->Read(b, got));
    say(String::Format("eof=%d", got));

    // 6: a buffer with no room.
    ASSERT_EQ(NOERROR, ch->SetPosition(0));
    AutoPtr<IByteBuffer> none;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(0, none));
    ASSERT_EQ(NOERROR, ch->Read(none, got));
    say(String::Format("noroom=%d", got));

    // 7: a read at a place does not move the position.
    ASSERT_EQ(NOERROR, ch->SetPosition(1));
    ASSERT_EQ(NOERROR, ABufferOfCapacity(8, b));
    ASSERT_EQ(NOERROR, ch->Read(b, 6, got));
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    say(String::Format("at=%d:%s pos=%lld", got, TakenOut(b).c_str(), pos));

    // 8: a write over the start, and what the size and the position become.
    ASSERT_EQ(NOERROR, ch->SetPosition(0));
    AutoPtr<IByteBuffer> w = ABufferOf("XYZ");
    ASSERT_TRUE(w != nullptr);
    Integer wrote = -1;
    ASSERT_EQ(NOERROR, ch->Write(w, wrote));
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    say(String::Format("wrote=%d size=%lld pos=%lld", wrote, size, pos));

    // 9: a write past the end fills the gap with zeros.
    Fill(f, "ab");
    ASSERT_EQ(NOERROR, ch->SetPosition(5));
    AutoPtr<IByteBuffer> z = ABufferOf("Z");
    ASSERT_TRUE(z != nullptr);
    ASSERT_EQ(NOERROR, ch->Write(z, wrote));
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    say(String::Format("gap size=%lld bytes=%s", size, HexOf(f).c_str()));

    // 10: truncate to something smaller.
    Fill(f, "hello world");
    ASSERT_EQ(NOERROR, ch->Truncate(5));
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    say(String::Format("trunc size=%lld bytes=%s", size, HexOf(f).c_str()));

    // 11: truncate to something larger leaves the file alone.
    Fill(f, "abc");
    ASSERT_EQ(NOERROR, ch->Truncate(10));
    ASSERT_EQ(NOERROR, ch->GetSize(size));
    say(String::Format("bigtrunc size=%lld", size));

    // 12: a write at a place does not move the position.
    Fill(f, "abcd");
    ASSERT_EQ(NOERROR, ch->SetPosition(2));
    AutoPtr<IByteBuffer> q = ABufferOf("Q");
    ASSERT_TRUE(q != nullptr);
    ASSERT_EQ(NOERROR, ch->Write(q, 0ll, wrote));
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    say(String::Format("poswrite pos=%lld bytes=%s", pos, HexOf(f).c_str()));

    // 13: what went to another channel, and where the two are afterwards.
    Fill(f, "hello world");
    // The probe in java opens a fresh channel for this question, and a fresh
    // channel stands at the start.
    ASSERT_EQ(NOERROR, ch->SetPosition(0));
    AFile to;
    ASSERT_TRUE(to.Make());
    AutoPtr<IFileChannel> other = AChannelOver(to, true, true);
    ASSERT_TRUE(other != nullptr);
    Long moved = -1;
    ASSERT_EQ(NOERROR, ch->TransferTo(0ll, 5ll, other, moved));
    Long toSize = -1;
    ASSERT_EQ(NOERROR, ch->GetPosition(pos));
    ASSERT_EQ(NOERROR, other->GetSize(toSize));
    say(String::Format("moved=%lld pos=%lld tosize=%lld", moved, pos, toSize));

    // 14: a negative position is refused.
    Fill(f, "abc");
    say(NameOfCode(ch->SetPosition(-1)));

    // 15: a read after close is refused.
    ASSERT_EQ(NOERROR, ch->Close());
    AutoPtr<IByteBuffer> one;
    ASSERT_EQ(NOERROR, ABufferOfCapacity(1, one));
    say(NameOfCode(ch->Read(one, got)));

    // What the probe in java answered for the same fifteen questions.
    static const char* EXPECTED[] = {
        "size=11", "pos=0", "read8=8:hello wo", "pos=8", "eof=-1",
        "noroom=0", "at=5:world pos=1", "wrote=3 size=11 pos=3",
        "gap size=6 bytes=61620000005a", "trunc size=5 bytes=68656c6c6f",
        "bigtrunc size=3", "poswrite pos=2 bytes=51626364",
        "moved=5 pos=0 tosize=5", "!E_ILLEGAL_ARGUMENT_EXCEPTION",
        "!E_ILLEGAL_STATE_EXCEPTION",
    };
    ASSERT_EQ((size_t)(sizeof(EXPECTED) / sizeof(EXPECTED[0])), said.size());
    for (size_t i = 0; i < said.size(); i++) {
        EXPECT_STREQ(EXPECTED[i], said[i].string()) << "question " << (i + 1);
    }
}
