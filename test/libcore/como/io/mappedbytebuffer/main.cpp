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

// The three questions of MappedByteBuffer (force, isLoaded, load) had never
// been asked of anything. The channel side of the package is a stub by
// design (IFileChannel declares only Close), so no buffer can be mapped
// through it - but CDirectByteBuffer takes an address and a descriptor, and
// a mapping of the test's own gives it a real one. The truth for each
// answer is Android's ojluni MappedByteBuffer.java, which the class inside
// is a port of.

#include "como.io.CDirectByteBuffer.h"
#include "como.io.CFileDescriptor.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IFileDescriptor.h"
#include "como.io.IMappedByteBuffer.h"
#include <gtest/gtest.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <stdlib.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>

using como::E_UNSUPPORTED_OPERATION_EXCEPTION;
using como::io::CDirectByteBuffer;
using como::io::CFileDescriptor;
using como::io::IBuffer;
using como::io::IByteBuffer;
using como::io::IFileDescriptor;
using como::io::IID_IFileDescriptor;
using como::io::IID_IByteBuffer;
using como::io::IID_IMappedByteBuffer;
using como::io::IMappedByteBuffer;

/**
 * A file of two pages, every byte of the first page the one named and every
 * byte of the second the other one, mapped for reading and writing. The
 * mapping and the file are given back when the holder is done with them.
 */
class AMapping
{
public:
    ~AMapping()
    {
        if (nullptr != mAddress) {
            munmap(mAddress, 2 * mPageSize);
        }
        if (mFd >= 0) {
            close(mFd);
            unlink(mName);
        }
    }

    Boolean Make(Byte first, Byte second)
    {
        // sysconf fails with -1: a page size has to be positive, or the
        // write below would hand it a huge unsigned length. The check and
        // every later use go through this local value - a member variable
        // round-trips through memory, which is where gcc's range analysis
        // loses the thread and cries sign-extension again.
        Integer pageSize = (Integer)sysconf(_SC_PAGESIZE);
        if (pageSize <= 0) {
            return false;
        }
        mPageSize = pageSize;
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
        snprintf(mName, sizeof(mName), "%s/mbbXXXXXX", room);
        mFd = mkstemp(mName);
        if (mFd < 0) {
            return false;
        }
        Byte page[2] = {first, second};
        for (Integer i = 0; i < 2; i++) {
            Array<Byte> whole(pageSize);
            for (Integer j = 0; j < pageSize; j++) {
                whole[j] = page[i];
            }
            ssize_t written = write(mFd, &whole[0], (size_t)pageSize);
            if (written != (ssize_t)pageSize) {
                return false;
            }
        }
        mAddress = mmap(nullptr, 2 * (size_t)pageSize, PROT_READ | PROT_WRITE,
                        MAP_SHARED, mFd, 0);
        return nullptr != mAddress;
    }

    /** The byte at the offset, read from the file on the disk, not the map. */
    Byte WhatTheFileHolds(Long offset)
    {
        Byte b = 0;
        // A read that does not hand a whole byte back (a truncated file, say)
        // reads as zero, rather than leaving the previous call's value in b.
        ssize_t got = pread(mFd, &b, 1, offset);
        if (got != 1) {
            return 0;
        }
        return b;
    }

    int mFd = -1;
    void* mAddress = nullptr;
    Integer mPageSize = 0;

private:
    char mName[128] = {0};
};

static AutoPtr<IByteBuffer> ABufferOver(
    /* [in] */ AMapping& m,
    /* [in] */ IFileDescriptor* fd)
{
    AutoPtr<IByteBuffer> bytes;
    if (FAILED(CDirectByteBuffer::New(
            2 * m.mPageSize, (HANDLE)m.mAddress, fd, false,
            IID_IByteBuffer, (IInterface**)&bytes))) {
        return nullptr;
    }
    return bytes;
}

static AutoPtr<IFileDescriptor> TheDescriptorOf(
    /* [in] */ AMapping& m)
{
    AutoPtr<IFileDescriptor> fd;
    if (FAILED(CFileDescriptor::New(m.mFd, IID_IFileDescriptor, (IInterface**)&fd))) {
        return nullptr;
    }
    return fd;
}

TEST(MappedByteBufferTest, ARealMappingIsWalkedForcedAndAskedAbout)
{
    AMapping m;
    ASSERT_TRUE(m.Make('a', 'b'));
    AutoPtr<IFileDescriptor> fd = TheDescriptorOf(m);
    ASSERT_TRUE(fd != nullptr);
    AutoPtr<IByteBuffer> bytes = ABufferOver(m, fd);
    ASSERT_TRUE(bytes != nullptr);

    Integer capacity = -1;
    ASSERT_EQ(NOERROR, IBuffer::Probe(bytes)->GetCapacity(capacity));
    EXPECT_EQ(2 * m.mPageSize, capacity);

    // What the buffer answers is what stands in the mapping.
    Byte b = 0;
    ASSERT_EQ(NOERROR, bytes->Get(0, b));
    EXPECT_EQ('a', (char)b);
    ASSERT_EQ(NOERROR, bytes->Get(m.mPageSize, b));
    EXPECT_EQ('b', (char)b);

    // What is put through the buffer lands in the mapping, and Force writes
    // the mapping through to the file on the disk.
    ASSERT_EQ(NOERROR, bytes->Put(0, (Byte)'x'));
    EXPECT_EQ('x', ((Byte*)m.mAddress)[0]);
    AutoPtr<IMappedByteBuffer> mapped = IMappedByteBuffer::Probe(bytes.Get());
    ASSERT_TRUE(mapped != nullptr);
    EXPECT_EQ(NOERROR, mapped->Force());
    EXPECT_EQ('x', m.WhatTheFileHolds(0));
    EXPECT_EQ('b', m.WhatTheFileHolds(m.mPageSize));

    // Load touches every page, and after it the pages are in memory.
    Boolean loaded = false;
    ASSERT_EQ(NOERROR, mapped->IsLoaded(loaded));
    EXPECT_EQ(NOERROR, mapped->Load());
    ASSERT_EQ(NOERROR, mapped->IsLoaded(loaded));
    EXPECT_TRUE(loaded);
}

TEST(MappedByteBufferTest, TheThreeOwnQuestionsRefuseABufferNoFileStandsBehind)
{
    // Android's checkMapped throws UnsupportedOperationException for a
    // buffer that no file stands behind, and all three questions go through
    // it before anything else.
    AMapping m;
    ASSERT_TRUE(m.Make('a', 'b'));
    AutoPtr<IByteBuffer> bytes = ABufferOver(m, nullptr);
    ASSERT_TRUE(bytes != nullptr);
    AutoPtr<IMappedByteBuffer> mapped = IMappedByteBuffer::Probe(bytes.Get());
    ASSERT_TRUE(mapped != nullptr);
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, mapped->Force());
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, mapped->Load());
    Boolean loaded = true;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, mapped->IsLoaded(loaded));
    // The mapping was left alone while being refused.
    EXPECT_EQ('a', ((Byte*)m.mAddress)[0]);
}

TEST(MappedByteBufferTest, WithoutAnAddressTheThreeOwnQuestionsAreNoOps)
{
    // A buffer that says a file stands behind it but has no address is
    // asked nothing at all: Android answers each of the three straight
    // back. Only the three own questions are asked of it, since its face
    // has no bytes behind it to walk over.
    AMapping m;
    ASSERT_TRUE(m.Make('a', 'b'));
    AutoPtr<IFileDescriptor> fd = TheDescriptorOf(m);
    ASSERT_TRUE(fd != nullptr);
    AutoPtr<IMappedByteBuffer> mapped;
    ASSERT_EQ(NOERROR, CDirectByteBuffer::New(
            4, (HANDLE)0, fd, false, IID_IMappedByteBuffer, (IInterface**)&mapped));
    Boolean loaded = false;
    ASSERT_EQ(NOERROR, mapped->IsLoaded(loaded));
    EXPECT_TRUE(loaded);
    EXPECT_EQ(NOERROR, mapped->Load());
    EXPECT_EQ(NOERROR, mapped->Force());
}
