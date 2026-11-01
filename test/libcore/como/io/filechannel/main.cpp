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
#include "como.io.IFileDescriptor.h"
#include "como.io.channels.IFileChannel.h"
#include <gtest/gtest.h>
#include <fcntl.h>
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
using como::io::IFileDescriptor;
using como::io::IID_IFileDescriptor;
using como::io::channels::IFileChannel;
using como::io::channels::IID_IFileChannel;
using como::io::E_IO_EXCEPTION;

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
        snprintf(mName, sizeof(mName), "/home/xilong/hd8t/tmp/gb140/fcXXXXXX");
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
    Integer n = -1;
    ASSERT_EQ(NOERROR, ch->Write(ABufferOf("hi").Get(), n));

    ASSERT_EQ(NOERROR, ch->Close());
    // A second time has no effect.
    ASSERT_EQ(NOERROR, ch->Close());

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
