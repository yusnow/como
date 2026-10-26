//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#include "como/io/ByteOrder.h"
#include "como.core.IInteger.h"
#include "como.io.IFileDescriptor.h"
#include "libcore/io/CMemoryMappedFile.h"
#include "libcore/io/Libcore.h"
#include "libcore/io/MemoryMappedFile.h"
#include "libcore/io/NioBufferIterator.h"
#include "libcore.io.IOs.h"
#include "jing/system/OsConstants.h"
#include "jing.system.IStructStat.h"
#include <comolog.h>

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::IID_IAutoCloseable;
using como::core::IInteger;
using como::io::ByteOrder;
using como::io::IFileDescriptor;
using jing::system::IStructStat;
using jing::system::OsConstants;

namespace libcore {
namespace io {

COMO_INTERFACE_IMPL_2(MemoryMappedFile, SyncObject, IMemoryMappedFile, IAutoCloseable);

ECode MemoryMappedFile::Constructor(
    /* [in] */ HANDLE address,
    /* [in] */ Long size)
{
    /**
     * What a body of bytes is, is settled when it is made, and a call that says
     * it is some other number of bytes is refused. The body is asked that first
     * and is only then given what it was made of, so that a refused call leaves
     * it as it was: a caller may be holding a reading over it, and a body that
     * had come to begin somewhere else would have that reading answering the
     * bytes of another body while still saying it holds the ones it was made
     * over.
     */
    if (size < 0 || size > IInteger::MAX_VALUE) {
        Logger::E("MemoryMappedFile", "Unsupported file size=%lld", size);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mAddress = address;
    mSize = size;
    return NOERROR;
}

ECode MemoryMappedFile::MmapRO(
    /* [in] */ const String& path,
    /* [out]) */ IMemoryMappedFile** mappedFile)
{
    VALIDATE_NOT_NULL(mappedFile);

    AutoPtr<IOs> os = Libcore::GetOs();

    AutoPtr<IFileDescriptor> fd;
    ECode ec = os->Open(path, OsConstants::O_RDONLY_, 0, &fd);
    if (FAILED(ec)) {
        *mappedFile = nullptr;
        return ec;
    }
    AutoPtr<IStructStat> stat;
    ec = os->Fstat(fd, &stat);
    if (FAILED(ec)) {
        // The size of the file is not known, and a mapping of an
        // unknown length is not a thing to make: the descriptor is
        // closed on the way out.
        os->Close(fd);
        *mappedFile = nullptr;
        return ec;
    }
    Long size;
    ec = stat->GetSize(&size);
    if (FAILED(ec)) {
        os->Close(fd);
        *mappedFile = nullptr;
        return ec;
    }
    if (size <= 0) {
        // There is nothing to map: mmap() answers a failure for a
        // length of zero, and a length that is not a length at all
        // says the file changed under us.
        os->Close(fd);
        *mappedFile = nullptr;
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    HANDLE address;
    ec = os->Mmap(0, size, OsConstants::PROT_READ_, OsConstants::MAP_SHARED_, fd, 0, &address);
    if (SUCCEEDED(ec)) {
        ec = CMemoryMappedFile::New(address, size, IID_IMemoryMappedFile, (IInterface**)mappedFile);
    }
    os->Close(fd);
    return ec;
}

ECode MemoryMappedFile::Close()
{
    if (!mClosed) {
        mClosed = true;
        return Libcore::GetOs()->Munmap(mAddress, mSize);
    }
    return NOERROR;
}

ECode MemoryMappedFile::IsClosed(
    /* [out] */ Boolean* closed)
{
    VALIDATE_NOT_NULL(closed);

    *closed = mClosed;
    return NOERROR;
}

ECode MemoryMappedFile::BigEndianIterator(
    /* [out] */ IBufferIterator** it)
{
    VALIDATE_NOT_NULL(it);

    FAIL_RETURN(CheckNotClosed());
    AutoPtr<NioBufferIterator> bi = new NioBufferIterator();
    FAIL_RETURN(
        bi->Constructor(this, mAddress, mSize, ByteOrder::Order() != ByteOrder::GetBIG_ENDIAN()));
    *it = (IBufferIterator*)bi;
    REFCOUNT_ADD(*it);
    return NOERROR;
}

ECode MemoryMappedFile::LittleEndianIterator(
    /* [out] */ IBufferIterator** it)
{
    VALIDATE_NOT_NULL(it);

    FAIL_RETURN(CheckNotClosed());
    AutoPtr<NioBufferIterator> bi = new NioBufferIterator();
    FAIL_RETURN(bi->Constructor(this, mAddress, mSize,
                                ByteOrder::Order() != ByteOrder::GetLITTLE_ENDIAN()));
    *it = (IBufferIterator*)bi;
    REFCOUNT_ADD(*it);
    return NOERROR;
}

ECode MemoryMappedFile::CheckNotClosed()
{
    if (mClosed) {
        Logger::E("MemoryMappedFile", "MemoryMappedFile is closed");
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    return NOERROR;
}

ECode MemoryMappedFile::GetSize(
    /* [out] */ Integer* size)
{
    VALIDATE_NOT_NULL(size);

    FAIL_RETURN(CheckNotClosed());
    *size = mSize;
    return NOERROR;
}

}  // namespace io
}  // namespace libcore
