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

#include "como/io/CPipe.h"
#include "como.io.IBuffer.h"
#include "como/net/CInetSocketAddress.h"
#include "como/io/CFileDescriptor.h"
#include <cerrno>
#include <unistd.h>
#include <fcntl.h>

using como::io::CFileDescriptor;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::IBuffer;
using como::io::IByteBuffer;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(Pipe, SyncObject, IPipe);
COMO_OBJECT_IMPL(CPipe);

/**
 * The end bytes are read from: what was written at the other end comes out
 * here, in the order it was written.
 */
class PipeSource
    : public SyncObject
    , public IReadableByteChannel
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IFileDescriptor* fd)
    {
        mFd = fd;
        return NOERROR;
    }

    ECode Read(
        /* [in] */ IByteBuffer* dst,
        /* [out] */ Integer& bytesRead) override
    {
        bytesRead = 0;
        if (nullptr == dst) {
            return E_NULL_POINTER_EXCEPTION;
        }
        if (!mOpen) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }
        Integer room = 0;
        FAIL_RETURN(IBuffer::Probe(dst)->Remaining(room));
        if (0 == room) {
            return NOERROR;
        }
        Integer number = TheNumber();
        if (number < 0) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }
        Array<Byte> run(room);
        if (run.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        ssize_t got = TEMP_FAILURE_RETRY(read(number, &run[0], (size_t)room));
        if (got < 0) {
            return E_IO_EXCEPTION;
        }
        if (0 == got) {
            // The other end has let go: nothing more is coming, which java
            // answers as -1 as well.
            bytesRead = -1;
            return NOERROR;
        }
        Array<Byte> taken(got);
        if (taken.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        for (ssize_t i = 0; i < got; i++) {
            taken[i] = run[i];
        }
        FAIL_RETURN(dst->Put(taken, 0, (Integer)got));
        bytesRead = (Integer)got;
        return NOERROR;
    }

    ECode IsBlocking(
        /* [out] */ Boolean& blocking) override
    {
        // This tree's pipes wait: there is no multiplexer to ask yet, and a
        // pipe that waited is what java's Pipe.open() answers.
        blocking = true;
        return NOERROR;
    }

    ECode IsOpen(
        /* [out] */ Boolean& open) override
    {
        open = mOpen;
        return NOERROR;
    }

    ECode Close() override
    {
        if (!mOpen) {
            return NOERROR;
        }
        mOpen = false;
        Integer number = TheNumber();
        if (number >= 0) {
            close(number);
        }
        return NOERROR;
    }

private:
    Integer TheNumber()
    {
        Integer number = -1;
        if (mFd != nullptr) {
            mFd->GetInt(number);
        }
        return number;
    }

    AutoPtr<IFileDescriptor> mFd;
    Boolean mOpen = true;
};

COMO_INTERFACE_IMPL_1(PipeSource, SyncObject, IReadableByteChannel);

/**
 * The end bytes are written to: what is written here is read at the other
 * end. Letting go of it is how a reader is told that nothing more is coming.
 */
class PipeSink
    : public SyncObject
    , public IWritableByteChannel
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IFileDescriptor* fd)
    {
        mFd = fd;
        return NOERROR;
    }

    ECode Write(
        /* [in] */ IByteBuffer* src,
        /* [out] */ Integer& bytesWritten) override
    {
        bytesWritten = 0;
        if (nullptr == src) {
            return E_NULL_POINTER_EXCEPTION;
        }
        if (!mOpen) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }
        Integer left = 0;
        FAIL_RETURN(IBuffer::Probe(src)->Remaining(left));
        if (0 == left) {
            return NOERROR;
        }
        Integer number = TheNumber();
        if (number < 0) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }
        Array<Byte> run(left);
        if (run.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        FAIL_RETURN(src->Get(run));
        // What is left goes over whole, waiting when the pipe is full: that
        // is what a channel that waits answers.
        Integer sent = 0;
        while (sent < left) {
            ssize_t put = TEMP_FAILURE_RETRY(write(number, &run[sent], (size_t)(left - sent)));
            if (put < 0) {
                if (EINTR == errno) {
                    continue;
                }
                return E_IO_EXCEPTION;
            }
            sent += (Integer)put;
        }
        bytesWritten = sent;
        return NOERROR;
    }

    ECode IsBlocking(
        /* [out] */ Boolean& blocking) override
    {
        blocking = true;
        return NOERROR;
    }

    ECode IsOpen(
        /* [out] */ Boolean& open) override
    {
        open = mOpen;
        return NOERROR;
    }

    ECode Close() override
    {
        if (!mOpen) {
            return NOERROR;
        }
        mOpen = false;
        Integer number = TheNumber();
        if (number >= 0) {
            close(number);
        }
        return NOERROR;
    }

private:
    Integer TheNumber()
    {
        Integer number = -1;
        if (mFd != nullptr) {
            mFd->GetInt(number);
        }
        return number;
    }

    AutoPtr<IFileDescriptor> mFd;
    Boolean mOpen = true;
};

COMO_INTERFACE_IMPL_1(PipeSink, SyncObject, IWritableByteChannel);

ECode Pipe::Constructor()
{
    // The pair is made here rather than through the bridge: what the bridge
    // answers is an array of descriptors whose holds are its own business,
    // and a pair of raw ends wrapped here is one thing to get right instead
    // of two.
    int ends[2] = {-1, -1};
    if (pipe(ends) < 0) {
        return E_IO_EXCEPTION;
    }
    AutoPtr<IFileDescriptor> reading;
    ECode ec = CFileDescriptor::New(ends[0], IID_IFileDescriptor, (IInterface**)&reading);
    if (FAILED(ec)) {
        close(ends[0]);
        close(ends[1]);
        return E_IO_EXCEPTION;
    }
    AutoPtr<IFileDescriptor> writing;
    ec = CFileDescriptor::New(ends[1], IID_IFileDescriptor, (IInterface**)&writing);
    if (FAILED(ec)) {
        close(ends[1]);
        return E_IO_EXCEPTION;
    }
    mReadFd = reading;
    mWriteFd = writing;

    AutoPtr<PipeSource> source = new PipeSource();
    FAIL_RETURN(source->Constructor(mReadFd));
    mSource = (IReadableByteChannel*)source.Get();

    AutoPtr<PipeSink> sink = new PipeSink();
    FAIL_RETURN(sink->Constructor(mWriteFd));
    mSink = (IWritableByteChannel*)sink.Get();
    return NOERROR;
}

ECode Pipe::GetSource(
    /* [out] */ AutoPtr<IReadableByteChannel>& source)
{
    source = mSource;
    return NOERROR;
}

ECode Pipe::GetSink(
    /* [out] */ AutoPtr<IWritableByteChannel>& sink)
{
    sink = mSink;
    return NOERROR;
}

}  // namespace io
}  // namespace como
