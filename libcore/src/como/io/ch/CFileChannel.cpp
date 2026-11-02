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
#include "como/io/CDirectByteBuffer.h"
#include "como.io.channels.IFileLock.h"
#include "como.io.IMappedByteBuffer.h"
#include "como.io.IBuffer.h"
#include "como.io.IByteBuffer.h"
#include "como.io.IFileDescriptor.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <cerrno>
#include <algorithm>
#include <mutex>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::io::IBuffer;
using como::io::CDirectByteBuffer;
using como::io::IByteBuffer;
using como::io::channels::IID_IFileLock;
using como::io::IFileLock;
using como::io::IFileDescriptor;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(FileChannel, SyncObject, IFileChannel);
COMO_OBJECT_IMPL(CFileChannel);

/** One lock that stands in this process over one run of one file. */
struct AStandingLock
{
    dev_t mDevice;
    ino_t mInode;
    Integer mNumber;
    Long mPosition;
    Long mSize;
    Boolean mShared;
};

/** What stands, in the order it was taken. Never given back, so that nothing
 * is released while the locks that read it are being taken apart. */
static std::vector<AStandingLock>* TheLocks()
{
    static std::vector<AStandingLock>* sLocks = new std::vector<AStandingLock>();
    return sLocks;
}

static std::mutex& TheLocksLock()
{
    static std::mutex sLock;
    return sLock;
}

/** Where a run ends, a run that reaches the end of the file however long it
 * grows ending at the greatest value a Long holds. */
static Long EndOf(Long position, Long size)
{
    return (size > (Long)0x7FFFFFFFFFFFFFFF - position)
            ? (Long)0x7FFFFFFFFFFFFFFF : position + size;
}

/** Whether a run stands over a lock that stands: java's FileLock.overlaps. */
static Boolean StandsOver(
    /* [in] */ const AStandingLock& one,
    /* [in] */ Long position,
    /* [in] */ Long size)
{
    return position < EndOf(one.mPosition, one.mSize) &&
           one.mPosition < EndOf(position, size);
}

/** The lock itself: where it stands, whether it is shared, whether it still
 * stands, and what lets go of it. */
class FileLockImpl
    : public SyncObject
    , public IFileLock
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ dev_t device,
        /* [in] */ ino_t inode,
        /* [in] */ Long position,
        /* [in] */ Long size,
        /* [in] */ Boolean shared)
    {
        mFd = fd;
        mDevice = device;
        mInode = inode;
        mPosition = position;
        mSize = size;
        mShared = shared;
        return NOERROR;
    }

    ECode IsValid(
        /* [out] */ Boolean& valid) override
    {
        if (!mValid) {
            valid = false;
            return NOERROR;
        }
        // A lock that has not been let go of here is still only valid while
        // it stands: closing the channel takes its stands away, which is what
        // java's FileLock.isValid answers after a close as well.
        std::lock_guard<std::mutex> held(TheLocksLock());
        for (const AStandingLock& one : *TheLocks()) {
            if (one.mDevice == mDevice && one.mInode == mInode &&
                    one.mPosition == mPosition && one.mSize == mSize &&
                    one.mShared == mShared) {
                valid = true;
                return NOERROR;
            }
        }
        valid = false;
        return NOERROR;
    }

    ECode IsShared(
        /* [out] */ Boolean& shared) override
    {
        shared = mShared;
        return NOERROR;
    }

    ECode Overlaps(
        /* [in] */ Long position,
        /* [in] */ Long size,
        /* [out] */ Boolean& overlaps) override
    {
        overlaps = position < EndOf(mPosition, mSize) && mPosition < EndOf(position, size);
        return NOERROR;
    }

    ECode GetPosition(
        /* [out] */ Long& position) override
    {
        position = mPosition;
        return NOERROR;
    }

    ECode GetSize(
        /* [out] */ Long& size) override
    {
        size = mSize;
        return NOERROR;
    }

    ECode Unlock() override;

private:
    AutoPtr<IFileDescriptor> mFd;
    dev_t mDevice;
    ino_t mInode;
    Long mPosition;
    Long mSize;
    Boolean mShared;
    Boolean mValid = true;
};

COMO_INTERFACE_IMPL_1(FileLockImpl, SyncObject, IFileLock);

ECode FileLockImpl::Unlock()
{
    if (!mValid) {
        // Letting go a second time has no effect.
        return NOERROR;
    }
    mValid = false;
    struct flock fl;
    memset(&fl, 0, sizeof(fl));
    fl.l_type = F_UNLCK;
    fl.l_whence = SEEK_SET;
    fl.l_start = (off_t)mPosition;
    fl.l_len = (off_t)mSize;
    Integer number = -1;
    if (nullptr != mFd) {
        mFd->GetInt(number);
    }
    if (number >= 0 && fcntl(number, F_SETLK, &fl) < 0 && EBADF != errno) {
        return E_IO_EXCEPTION;
    }
    // EBADF means the channel was closed and the system let the lock go with
    // the descriptor, which is what closing a channel does to its locks.
    std::lock_guard<std::mutex> held(TheLocksLock());
    std::vector<AStandingLock>& locks = *TheLocks();
    for (auto it = locks.begin(); it != locks.end(); ++it) {
        if (it->mDevice == mDevice && it->mInode == mInode &&
                it->mPosition == mPosition && it->mSize == mSize &&
                it->mShared == mShared) {
            locks.erase(it);
            break;
        }
    }
    return NOERROR;
}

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
    if (number >= 0) {
        // Closing the channel lets go of the locks it stands behind, which is
        // what java's close does before it lets go of the descriptor.
        {
            std::lock_guard<std::mutex> held(TheLocksLock());
            std::vector<AStandingLock>& locks = *TheLocks();
            for (auto it = locks.begin(); it != locks.end(); ) {
                if (it->mNumber == number) {
                    it = locks.erase(it);
                }
                else {
                    ++it;
                }
            }
        }
        struct flock whole;
        memset(&whole, 0, sizeof(whole));
        whole.l_type = F_UNLCK;
        whole.l_whence = SEEK_SET;
        whole.l_start = 0;
        whole.l_len = 0;
        fcntl(number, F_SETLK, &whole);
        if (close(number) < 0) {
            return E_IO_EXCEPTION;
        }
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

ECode FileChannel::TransferTo(
    /* [in] */ Long position,
    /* [in] */ Long count,
    /* [in] */ IFileChannel* target,
    /* [out] */ Long& transferred)
{
    transferred = 0;
    FAIL_RETURN(CheckOpen());
    FAIL_RETURN(CheckReadable());
    if (nullptr == target) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (position < 0 || count < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer number = TheNumber();
    // What a run is handed to is a channel of this same kind - this tree has
    // one kind of channel, and the contract says so - which is the check
    // java does with instanceof before casting to FileChannelImpl.
    FileChannel* other = static_cast<FileChannel*>(target);
    if (nullptr == other || !other->mOpen) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    if (!other->mWritable) {
        // java's NonWritableChannelException on the channel handed a run.
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    Long at = other->mPosition;
    Integer room = 64 * 1024;
    Array<Byte> run(room);

    if (run.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    while (transferred < count) {
        Integer want = (Integer)std::min((Long)room, count - transferred);
        ssize_t got = pread(number, &run[0], (size_t)want, (off_t)(position + transferred));
        if (got < 0) {
            return E_IO_EXCEPTION;
        }
        if (0 == got) {
            // Nothing left to read: what was moved is what there was.
            break;
        }
        ssize_t put = pwrite(other->TheNumber(), &run[0], (size_t)got, (off_t)(at + transferred));
        if (put < 0) {
            return E_IO_EXCEPTION;
        }
        transferred += put;
        if (put < got) {
            break;
        }
    }
    if (transferred > 0) {
        other->mPosition = at + transferred;
    }
    return NOERROR;
}

ECode FileChannel::TransferFrom(
    /* [in] */ IFileChannel* source,
    /* [in] */ Long position,
    /* [in] */ Long count,
    /* [out] */ Long& transferred)
{
    transferred = 0;
    FAIL_RETURN(CheckOpen());
    FAIL_RETURN(CheckWritable());
    if (nullptr == source) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (position < 0 || count < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer number = TheNumber();
    FileChannel* other = static_cast<FileChannel*>(source);
    if (nullptr == other || !other->mOpen) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    if (!other->mReadable) {
        // java's NonReadableChannelException on the channel a run comes from.
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    Long from = other->mPosition;
    Integer room = 64 * 1024;
    Array<Byte> run(room);

    if (run.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    while (transferred < count) {
        Integer want = (Integer)std::min((Long)room, count - transferred);
        ssize_t got = pread(other->TheNumber(), &run[0], (size_t)want, (off_t)(from + transferred));
        if (got < 0) {
            return E_IO_EXCEPTION;
        }
        if (0 == got) {
            break;
        }
        ssize_t put = pwrite(number, &run[0], (size_t)got, (off_t)(position + transferred));
        if (put < 0) {
            return E_IO_EXCEPTION;
        }
        transferred += put;
        if (put < got) {
            break;
        }
    }
    if (transferred > 0) {
        // What came out of the source moved its place, the way java's
        // transferFrom moves the place of the channel it reads from.
        other->mPosition = from + transferred;
    }
    return NOERROR;
}

ECode FileChannel::TakeLock(
    /* [in] */ Long position,
    /* [in] */ Long size,
    /* [in] */ Boolean shared,
    /* [in] */ Boolean waiting,
    /* [out] */ AutoPtr<IFileLock>& lock)
{
    lock = nullptr;
    FAIL_RETURN(CheckOpen());
    if (position < 0 || size < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer number = TheNumber();
    if (number < 0) {
        return E_IO_EXCEPTION;
    }
    struct stat st;
    if (fstat(number, &st) < 0) {
        return E_IO_EXCEPTION;
    }

    {
        std::lock_guard<std::mutex> held(TheLocksLock());
        for (const AStandingLock& one : *TheLocks()) {
            if (one.mDevice != st.st_dev || one.mInode != st.st_ino) {
                continue;
            }
            // Two shared locks over one run do not stand in each other's way;
            // anything else does, which is java's OverlappingFileLockException.
            if (one.mShared && shared) {
                continue;
            }
            if (StandsOver(one, position, size)) {
                return E_ILLEGAL_STATE_EXCEPTION;
            }
        }
    }

    struct flock fl;
    memset(&fl, 0, sizeof(fl));
    fl.l_type = shared ? F_RDLCK : F_WRLCK;
    fl.l_whence = SEEK_SET;
    fl.l_start = (off_t)position;
    // A run that reaches the end of the file however long it grows is the
    // one this system is told about with a length of nothing.
    fl.l_len = (size > (Long)0x7FFFFFFFFFFFFFFF - position) ? 0 : (off_t)size;

    if (fcntl(number, waiting ? F_SETLKW : F_SETLK, &fl) < 0) {
        if (!waiting && (EACCES == errno || EAGAIN == errno)) {
            // Another caller holds it: nothing is answered rather than
            // waiting, which is what java's tryLock answers.
            return NOERROR;
        }
        return E_IO_EXCEPTION;
    }

    {
        std::lock_guard<std::mutex> held(TheLocksLock());
        AStandingLock one;
        one.mDevice = st.st_dev;
        one.mInode = st.st_ino;
        one.mNumber = number;
        one.mPosition = position;
        one.mSize = size;
        one.mShared = shared;
        TheLocks()->push_back(one);
    }

    AutoPtr<FileLockImpl> made = new FileLockImpl();
    FAIL_RETURN(made->Constructor(mFd, st.st_dev, st.st_ino, position, size, shared));
    lock = (IFileLock*)made.Get();
    return NOERROR;
}

ECode FileChannel::Lock(
    /* [out] */ AutoPtr<IFileLock>& lock)
{
    return TakeLock(0, (Long)0x7FFFFFFFFFFFFFFF, false, true, lock);
}

ECode FileChannel::Lock(
    /* [in] */ Long position,
    /* [in] */ Long size,
    /* [in] */ Boolean shared,
    /* [out] */ AutoPtr<IFileLock>& lock)
{
    return TakeLock(position, size, shared, true, lock);
}

ECode FileChannel::TryLock(
    /* [out] */ AutoPtr<IFileLock>& lock)
{
    return TakeLock(0, (Long)0x7FFFFFFFFFFFFFFF, false, false, lock);
}

ECode FileChannel::TryLock(
    /* [in] */ Long position,
    /* [in] */ Long size,
    /* [in] */ Boolean shared,
    /* [out] */ AutoPtr<IFileLock>& lock)
{
    return TakeLock(position, size, shared, false, lock);
}

ECode FileChannel::Map(
    /* [in] */ Integer mode,
    /* [in] */ Long position,
    /* [in] */ Long size,
    /* [out] */ AutoPtr<IMappedByteBuffer>& mapped)
{
    mapped = nullptr;
    FAIL_RETURN(CheckOpen());
    if (position < 0 || size < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    // java refuses a run whose position plus size runs past the end of a Long
    // and a size more than a buffer can hold.
    if (position > (Long)0x7FFFFFFFFFFFFFFF - size) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (size > (Long)0x7FFFFFFF) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer protection = 0;
    Integer flags = 0;
    Boolean readOnly = false;
    if (0 == mode) {
        // java's MapMode.READ_ONLY: the channel has to take reading.
        FAIL_RETURN(CheckReadable());
        protection = PROT_READ;
        flags = MAP_SHARED;
        readOnly = true;
    }
    else if (1 == mode) {
        // java's MapMode.READ_WRITE: what is written reaches the file.
        FAIL_RETURN(CheckWritable());
        protection = PROT_READ | PROT_WRITE;
        flags = MAP_SHARED;
    }
    else if (2 == mode) {
        // java's MapMode.PRIVATE: what is written is seen here alone.
        FAIL_RETURN(CheckWritable());
        protection = PROT_READ | PROT_WRITE;
        flags = MAP_PRIVATE;
    }
    else {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer number = TheNumber();
    if (number < 0) {
        return E_IO_EXCEPTION;
    }

    if (0 == size) {
        // A run of nothing is a buffer of nothing: java answers one without
        // asking the system for any memory.
        AutoPtr<CDirectByteBuffer> nothing = new CDirectByteBuffer();
        FAIL_RETURN(nothing->Constructor(0, 0, mFd, readOnly));
        mapped = (IMappedByteBuffer*)(MappedByteBuffer*)nothing.Get();
        return NOERROR;
    }

    // The system maps whole pages, so the mapping starts at the page the
    // position stands in, and the buffer stands offset into it; the buffer
    // works the offset out from the address itself (MappedByteBuffer::Force).
    Long pageSize = sysconf(_SC_PAGESIZE);
    if (pageSize <= 0) {
        pageSize = 4096;
    }
    Long alignment = position - position % pageSize;
    Integer offset = (Integer)(position - alignment);
    size_t length = (size_t)(size + offset);

    void* where = mmap(nullptr, length, protection, flags, number, (off_t)alignment);
    if (MAP_FAILED == where) {
        return E_IO_EXCEPTION;
    }
    AutoPtr<CDirectByteBuffer> made = new CDirectByteBuffer();
    ECode ec = made->Constructor((Integer)size, (HANDLE)where + offset, mFd, readOnly);
    if (SUCCEEDED(ec)) {
        mapped = (IMappedByteBuffer*)(MappedByteBuffer*)made.Get();
    }
    if (FAILED(ec)) {
        // Nothing will hold the mapping when the buffer was not made: giving
        // it back here is the one place it can be given back, since this tree
        // lets go of a mapping only when its process ends.
        munmap(where, length);
    }
    return ec;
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

    if (run.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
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

    if (run.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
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
