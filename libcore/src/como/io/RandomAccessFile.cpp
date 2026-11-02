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

#include "como/io/RandomAccessFile.h"
#include "como/core/AutoLock.h"
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::E_EOF_EXCEPTION;
using como::io::E_IO_EXCEPTION;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_2(RandomAccessFile, SyncObject, IRandomAccessFile, ICloseable);

ECode RandomAccessFile::Constructor(
    /* [in] */ const String& path,
    /* [in] */ const String& mode)
{
    if (path.IsNull() || mode.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    Integer flags = 0;
    if (mode.Equals(String("r"))) {
        flags = O_RDONLY;
        mWritable = false;
    }
    else if (mode.Equals(String("rw"))) {
        // What is opened to be written is made when it does not stand there,
        // which is what java does with this mode as well.
        flags = O_RDWR | O_CREAT;
        mWritable = true;
    }
    else {
        // What is neither of the two modes is not a mode.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer fd = ::open(path.string(), flags | O_CLOEXEC, 0666);
    if (fd < 0) {
        return E_IO_EXCEPTION;
    }
    mFd = fd;
    mPointer = 0;
    return NOERROR;
}

ECode RandomAccessFile::EnsureOpen()
{
    if (mFd < 0) {
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode RandomAccessFile::EnsureWritable()
{
    if (!mWritable) {
        // What stands open to be read only does not take what is written to
        // it, which is what java answers with its "read only" mode as well.
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    return NOERROR;
}

ECode RandomAccessFile::Read(
    /* [out] */ Integer& value)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    value = -1;
    FAIL_RETURN(EnsureOpen());
    Byte one = 0;
    // What is read is read where the place says: the cursor of the process is
    // not moved, so another file on the same one is not disturbed.
    ssize_t got = ::pread(mFd, &one, 1, (off_t)mPointer);
    if (got < 0) {
        return E_IO_EXCEPTION;
    }
    if (got == 0) {
        return NOERROR;
    }
    mPointer++;
    value = (Integer)(one & 0xFF);
    return NOERROR;
}

ECode RandomAccessFile::Read(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    number = -1;
    FAIL_RETURN(EnsureOpen());
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        number = 0;
        return NOERROR;
    }
    ssize_t got = ::pread(mFd, buffer.GetPayload() + offset, (size_t)size, (off_t)mPointer);
    if (got < 0) {
        return E_IO_EXCEPTION;
    }
    if (got == 0) {
        // The end stands where the place stands, and nothing is taken.
        return NOERROR;
    }
    mPointer += got;
    number = (Integer)got;
    return NOERROR;
}

ECode RandomAccessFile::ReadFully(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(EnsureOpen());
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    Integer got = 0;
    while (got < size) {
        Integer one = 0;
        // What is asked for whole is read whole or not answered at all: the
        // end coming first is its own answer, not a short read.
        ECode ec = Read(buffer, offset + got, size - got, one);
        if (FAILED(ec)) {
            return ec;
        }
        if (one < 0) {
            return E_EOF_EXCEPTION;
        }
        got += one;
    }
    return NOERROR;
}

ECode RandomAccessFile::Write(
    /* [in] */ Integer value)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(EnsureOpen());
    FAIL_RETURN(EnsureWritable());
    Byte one = (Byte)(value & 0xFF);
    ssize_t put = ::pwrite(mFd, &one, 1, (off_t)mPointer);
    if (put < 0) {
        return E_IO_EXCEPTION;
    }
    mPointer += put;
    return NOERROR;
}

ECode RandomAccessFile::Write(
    /* [in] */ const Array<Byte>& buffer)
{
    return Write(buffer, 0, (Integer)buffer.GetLength());
}

ECode RandomAccessFile::Write(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(EnsureOpen());
    FAIL_RETURN(EnsureWritable());
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        return NOERROR;
    }
    ssize_t put = ::pwrite(mFd, buffer.GetPayload() + offset, (size_t)size, (off_t)mPointer);
    if (put < 0) {
        return E_IO_EXCEPTION;
    }
    mPointer += put;
    return NOERROR;
}

ECode RandomAccessFile::GetFilePointer(
    /* [out] */ Long& pointer)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    pointer = 0;
    FAIL_RETURN(EnsureOpen());
    pointer = mPointer;
    return NOERROR;
}

ECode RandomAccessFile::Seek(
    /* [in] */ Long pointer)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(EnsureOpen());
    if (pointer < 0) {
        // What stands before the start of the file is not a place in it.
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    // A place past the end is a place: what is read there is the end until
    // something is written there.
    mPointer = pointer;
    return NOERROR;
}

ECode RandomAccessFile::Length(
    /* [out] */ Long& length)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    length = 0;
    FAIL_RETURN(EnsureOpen());
    struct stat one;
    if (::fstat(mFd, &one) != 0) {
        return E_IO_EXCEPTION;
    }
    length = (Long)one.st_size;
    return NOERROR;
}

ECode RandomAccessFile::SetLength(
    /* [in] */ Long length)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    FAIL_RETURN(EnsureOpen());
    FAIL_RETURN(EnsureWritable());
    if (length < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    // What is past the length given is cut away, and what is short of it is
    // filled with nothing, which is what truncating does.
    if (::ftruncate(mFd, (off_t)length) != 0) {
        return E_IO_EXCEPTION;
    }
    if (mPointer > length) {
        mPointer = length;
    }
    return NOERROR;
}

ECode RandomAccessFile::SkipBytes(
    /* [in] */ Integer count,
    /* [out] */ Integer& skipped)
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    skipped = 0;
    FAIL_RETURN(EnsureOpen());
    if (count < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Long length = 0;
    FAIL_RETURN(Length(length));
    // What is passed over stops at the end of the file: there is no place
    // past it that anything stands at.
    Long room = length - mPointer;
    if (room < 0) {
        room = 0;
    }
    Long moved = (count < room) ? (Long)count : room;
    mPointer += moved;
    skipped = (Integer)moved;
    return NOERROR;
}

ECode RandomAccessFile::Close()
{
    std::lock_guard<std::recursive_mutex> held(mMutex);
    if (mFd < 0) {
        return NOERROR;
    }
    ::close(mFd);
    mFd = -1;
    return NOERROR;
}

}  // namespace io
}  // namespace como
