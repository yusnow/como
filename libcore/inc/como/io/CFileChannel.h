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

#ifndef COMO_IO_CFILECHANNEL_H_
#define COMO_IO_CFILECHANNEL_H_

#include "como/core/SyncObject.h"
#include "como.io.IFileDescriptor.h"
#include "como.io.channels.IFileChannel.h"
#include "_como_io_CFileChannel.h"

namespace como {
namespace io {

using como::core::SyncObject;
using como::io::channels::IFileChannel;
using como::io::IMappedByteBuffer;
using como::io::channels::IFileLock;
using como::io::channels::IID_IFileChannel;

/**
 * A channel over a file that is already open, the counterpart of the
 * channel java's streams answer from getChannel, see libcore/luni
 * java/nio/channels/FileChannel.java. The channel holds the descriptor
 * it is given, keeps its own position over the file and moves it by what
 * goes over: the reading and writing go through pread and pwrite, so
 * that two channels over one descriptor do not walk over each other's
 * place.
 */
class COM_PUBLIC FileChannel
    : public SyncObject
    , public IFileChannel
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IFileDescriptor* fd,
        /* [in] */ Boolean readable,
        /* [in] */ Boolean writable,
        /* [in] */ Boolean append);

    ECode Close() override;

    ECode IsOpen(
        /* [out] */ Boolean& open) override;

    ECode Map(
        /* [in] */ Integer mode,
        /* [in] */ Long position,
        /* [in] */ Long size,
        /* [out] */ AutoPtr<IMappedByteBuffer>& mapped) override;

    ECode Lock(
        /* [out] */ AutoPtr<IFileLock>& lock) override;

    ECode Lock(
        /* [in] */ Long position,
        /* [in] */ Long size,
        /* [in] */ Boolean shared,
        /* [out] */ AutoPtr<IFileLock>& lock) override;

    ECode TryLock(
        /* [out] */ AutoPtr<IFileLock>& lock) override;

    ECode TryLock(
        /* [in] */ Long position,
        /* [in] */ Long size,
        /* [in] */ Boolean shared,
        /* [out] */ AutoPtr<IFileLock>& lock) override;

    ECode TransferTo(
        /* [in] */ Long position,
        /* [in] */ Long count,
        /* [in] */ IFileChannel* target,
        /* [out] */ Long& transferred) override;

    ECode TransferFrom(
        /* [in] */ IFileChannel* source,
        /* [in] */ Long position,
        /* [in] */ Long count,
        /* [out] */ Long& transferred) override;

    ECode Read(
        /* [in] */ IByteBuffer* dst,
        /* [out] */ Integer& bytesRead) override;

    ECode Read(
        /* [in] */ IByteBuffer* dst,
        /* [in] */ Long position,
        /* [out] */ Integer& bytesRead) override;

    ECode Write(
        /* [in] */ IByteBuffer* src,
        /* [out] */ Integer& bytesWritten) override;

    ECode Write(
        /* [in] */ IByteBuffer* src,
        /* [in] */ Long position,
        /* [out] */ Integer& bytesWritten) override;

    ECode GetPosition(
        /* [out] */ Long& position) override;

    ECode SetPosition(
        /* [in] */ Long position) override;

    ECode GetSize(
        /* [out] */ Long& size) override;

    ECode Truncate(
        /* [in] */ Long size) override;

    ECode Force() override;

private:
    ECode CheckOpen();

    ECode CheckReadable();

    ECode CheckWritable();

    /** The number of the descriptor this channel holds, or -1. */
    Integer TheNumber();

    /** Reads into the room left in dst at at, which the caller has checked. */
    ECode ReadAt(
        /* [in] */ Long at,
        /* [in] */ IByteBuffer* dst,
        /* [out] */ Integer& bytesRead);

    /** Takes the lock asked for, waiting or not, and answers it. */
    ECode TakeLock(
        /* [in] */ Long position,
        /* [in] */ Long size,
        /* [in] */ Boolean shared,
        /* [in] */ Boolean waiting,
        /* [out] */ AutoPtr<IFileLock>& lock);

    /** Writes from what is left in src at at, which the caller has checked. */
    ECode WriteAt(
        /* [in] */ Long at,
        /* [in] */ IByteBuffer* src,
        /* [out] */ Integer& bytesWritten);

    AutoPtr<IFileDescriptor> mFd;
    Boolean mReadable = false;
    Boolean mWritable = false;
    Boolean mAppend = false;
    Boolean mOpen = true;
    Long mPosition = 0;
};

Coclass(CFileChannel), public FileChannel {
public:
    COMO_OBJECT_DECL();
};

}  // namespace io
}  // namespace como

#endif  // COMO_IO_CFILECHANNEL_H_
