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

#include "como/core/AutoLock.h"
#include "como/core/Math.h"
#include "como/io/Reader.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::IID_IAutoCloseable;
using como::core::Math;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_3(Reader, SyncObject, IReader, ICloseable, IAutoCloseable);

Reader::~Reader()
{
    if ((nullptr != mLock) && (mLock != (ISynchronize*)this)) {
        REFCOUNT_RELEASE(mLock);
    }
}

ECode Reader::Constructor()
{
    mLock = (ISynchronize*)this;
    return NOERROR;
}

ECode Reader::Constructor(
    /* [in] */ ISynchronize* lock)
{
    if (nullptr == lock) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    mLock = lock;
    if (mLock != (ISynchronize*)this) {
        REFCOUNT_ADD(mLock);
    }
    return NOERROR;
}

ECode Reader::Read(
    /* [out] */ Integer& c)
{
    Array<Char> cb(1);
    if (cb.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Integer n = 0;
    FAIL_RETURN(Read(cb, 0, 1, n));
    c = (n == -1) ? -1 : cb[0];
    return NOERROR;
}

ECode Reader::Read(
    /* [out] */ Array<Char>& buffer,
    /* [out] */ Integer& number)
{
    /**
     * An array that is not there is not an array of no bytes: java asks the
     * array for its length before it asks anything else about the window, and
     * answers a NullPointerException when there is none. Answering that
     * nothing was read or written leaves the caller with a silent no-op where
     * java tells it what went wrong.
     */
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return Read(buffer, 0, (Integer)buffer.GetLength(), number);
}

ECode Reader::Skip(
    /* [in] */ Long count,
    /* [out] */ Long& number)
{
    if (count < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoLock lock(mLock);
    Long remaining = count;
    Integer size = (Integer)Math::Min((Long)MAX_SKIP_BUFFER_SIZE, remaining);
    if (size <= 0) {
        number = 0;
        return NOERROR;
    }
    if (mSkipBuffer.IsNull() || ((Integer)mSkipBuffer.GetLength() < size)) {
        mSkipBuffer = Array<Char>(size);
        if (mSkipBuffer.IsNull()) {
            return E_OUT_OF_MEMORY_ERROR;
        }
    }
    while (remaining > 0) {
        Integer n = 0;
        FAIL_RETURN(Read(mSkipBuffer, 0, (Integer)Math::Min((Long)size, remaining), n));
        if (n == -1) {
            break;
        }
        remaining -= n;
    }
    number = count - remaining;
    return NOERROR;
}

ECode Reader::IsReady(
    /* [out] */ Boolean& ready)
{
    ready = false;
    return NOERROR;
}

ECode Reader::IsMarkSupported(
    /* [out] */ Boolean& supported)
{
    supported = false;
    return NOERROR;
}

ECode Reader::Mark(
    /* [in] */ Integer readAheadLimit)
{
    Logger::E("Reader", "mark() not supported");
    return E_IO_EXCEPTION;
}

ECode Reader::Reset()
{
    Logger::E("Reader", "reset() not supported");
    return E_IO_EXCEPTION;
}

}  // namespace io
}  // namespace como
