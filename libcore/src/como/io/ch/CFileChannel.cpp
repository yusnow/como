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

#include "como/io/CFileChannel.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IFileDescriptor.h"
#include <sys/stat.h>
#include <unistd.h>

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::IBuffer;
using como::io::IByteBuffer;
using como::io::IFileDescriptor;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(FileChannel, SyncObject, IFileChannel);
COMO_OBJECT_IMPL(CFileChannel);

ECode FileChannel::Constructor(
    /* [in] */ IFileDescriptor* fd,
    /* [in] */ Boolean readable,
    /* [in] */ Boolean writable,
    /* [in] */ Boolean append)
{
    if (nullptr == fd) {
        return E_NULL_POINTER_EXCEPTION;
    }
    mFd = fd;
    mReadable = readable;
    mWritable = writable;
    mAppend = append;
    // The position starts where the descriptor itself stands, which is
    // where java's channel takes it from.
    Integer number = -1;
    if (SUCCEEDED(fd->GetInt(number)) && number >= 0) {
        off_t where = lseek(number, 0, SEEK_CUR);
        mPosition = (where < 0) ? 0 : (Long)where;
    }
    return NOERROR;
}

ECode FileChannel::CheckOpen()
{
    if (!mOpen) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    return NOERROR;
}

ECode FileChannel::CheckReadable()
{
    if (!mReadable) {
        // What java answers as NonReadableChannelException.
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    return NOERROR;
}

ECode FileChannel::CheckWritable()
{
    if (!mWritable) {
        // What java answers as NonWritableChannelException.
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    return NOERROR;
}

Integer FileChannel::TheNumber()
{
    Integer number = -1;
    if (nullptr == mFd || FAILED(mFd->GetInt(number))) {
        return -1;
    }
    return number;
}

ECode FileChannel::Close()
{
    if (!mOpen) {
        // A second time has no effect.
        return NOERROR;
    }
    mOpen = false;
    Integer number = TheNumber();
    if (number >= 0 && close(number) < 0) {
        return E_IO_EXCEPTION;
    }
    mFd = nullptr;
    return NOERROR;
}

ECode FileChannel::IsOpen(
    /* [out] */ Boolean& open)
{
    open = mOpen;
    return NOERROR;
}

ECode FileChannel::ReadAt(
    /* [in] */ Long at,
    /* [in] */ IByteBuffer* dst,
    /* [out] */ Integer& bytesRead)
{
    bytesRead = 0;
    Integer number = TheNumber();
    if (number < 0) {
        return E_IO_EXCEPTION;
    }
    Integer room = 0;
    FAIL_RETURN(IBuffer::Probe(dst)->Remaining(room));
    if (0 == room) {
        // Nothing was asked for, so nothing was read.
        return NOERROR;
    }
    Array<Byte> run(room);
    ssize_t n = pread(number, &run[0], (size_t)room, (off_t)at);
    if (n < 0) {
        return E_IO_EXCEPTION;
    }
    if (0 == n) {
        // The end of the file is answered as -1 rather than as 0, the way
        // java answers it.
        bytesRead = -1;
        return NOERROR;
    }
    FAIL_RETURN(dst->Put(run, 0, (Integer)n));
    bytesRead = (Integer)n;
    return NOERROR;
}

ECode FileChannel::WriteAt(
    /* [in] */ Long at,
    /* [in] */ IByteBuffer* src,
    /* [out] */ Integer& bytesWritten)
{
    bytesWritten = 0;
    Integer number = TheNumber();
    if (number < 0) {
        return E_IO_EXCEPTION;
    }
    Integer left = 0;
    FAIL_RETURN(IBuffer::Probe(src)->Remaining(left));
    if (0 == left) {
        // Nothing was offered, so nothing was written.
        return NOERROR;
    }
    Array<Byte> run(left);
    FAIL_RETURN(src->Get(run));
    ssize_t n = pwrite(number, &run[0], (size_t)left, (off_t)at);
    if (n < 0) {
        return E_IO_EXCEPTION;
    }
    bytesWritten = (Integer)n;
    return NOERROR;
}

ECode FileChannel::Read(
    /* [in] */ IByteBuffer* dst,
    /* [out] */ Integer& bytesRead)
{
    FAIL_RETURN(CheckOpen());
    FAIL_RETURN(CheckReadable());
    if (nullptr == dst) {
        return E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(ReadAt(mPosition, dst, bytesRead));
    if (bytesRead > 0) {
        mPosition += bytesRead;
    }
    return NOERROR;
}

ECode FileChannel::Read(
    /* [in] */ IByteBuffer* dst,
    /* [in] */ Long position,
    /* [out] */ Integer& bytesRead)
{
    FAIL_RETURN(CheckOpen());
    FAIL_RETURN(CheckReadable());
    if (nullptr == dst) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (position < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    // The positional question does not move the channel's own position.
    return ReadAt(position, dst, bytesRead);
}

ECode FileChannel::Write(
    /* [in] */ IByteBuffer* src,
    /* [out] */ Integer& bytesWritten)
{
    FAIL_RETURN(CheckOpen());
    FAIL_RETURN(CheckWritable());
    if (nullptr == src) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Long at = mPosition;
    if (mAppend) {
        // A channel made for appending writes at the end of the file
        // every time, whatever its position says.
        Long size = 0;
        FAIL_RETURN(GetSize(size));
        at = size;
    }
    FAIL_RETURN(WriteAt(at, src, bytesWritten));
    if (bytesWritten > 0) {
        mPosition = at + bytesWritten;
    }
    return NOERROR;
}

ECode FileChannel::Write(
    /* [in] */ IByteBuffer* src,
    /* [in] */ Long position,
    /* [out] */ Integer& bytesWritten)
{
    FAIL_RETURN(CheckOpen());
    FAIL_RETURN(CheckWritable());
    if (nullptr == src) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (position < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    // The positional question does not move the channel's own position.
    return WriteAt(position, src, bytesWritten);
}

ECode FileChannel::GetPosition(
    /* [out] */ Long& position)
{
    FAIL_RETURN(CheckOpen());
    position = mPosition;
    return NOERROR;
}

ECode FileChannel::SetPosition(
    /* [in] */ Long position)
{
    FAIL_RETURN(CheckOpen());
    if (position < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mPosition = position;
    return NOERROR;
}

ECode FileChannel::GetSize(
    /* [out] */ Long& size)
{
    FAIL_RETURN(CheckOpen());
    Integer number = TheNumber();
    if (number < 0) {
        return E_IO_EXCEPTION;
    }
    struct stat st;
    if (fstat(number, &st) < 0) {
        return E_IO_EXCEPTION;
    }
    size = (Long)st.st_size;
    return NOERROR;
}

ECode FileChannel::Truncate(
    /* [in] */ Long size)
{
    FAIL_RETURN(CheckOpen());
    if (size < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Long current = 0;
    FAIL_RETURN(GetSize(current));
    if (size >= current) {
        // A size that is not smaller than what it holds leaves it alone,
        // the way java leaves it.
        return NOERROR;
    }
    Integer number = TheNumber();
    if (number < 0) {
        return E_IO_EXCEPTION;
    }
    if (ftruncate(number, (off_t)size) < 0) {
        return E_IO_EXCEPTION;
    }
    if (mPosition > size) {
        mPosition = size;
    }
    return NOERROR;
}

ECode FileChannel::Force()
{
    FAIL_RETURN(CheckOpen());
    Integer number = TheNumber();
    if (number < 0) {
        return E_IO_EXCEPTION;
    }
    if (fsync(number) < 0) {
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

}  // namespace io
}  // namespace como
