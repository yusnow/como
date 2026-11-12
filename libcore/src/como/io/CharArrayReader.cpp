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
#include "como/io/CharArrayReader.h"
#include <comolog.h>
#include <limits>

using como::core::AutoLock;
using como::core::IID_IAutoCloseable;
using como::core::Math;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(CharArrayReader, Reader, IReader);

ECode CharArrayReader::Constructor(
    /* [in] */ const Array<Char>& buffer)
{
    Reader::Constructor();
    mBuf = buffer;
    mPos = 0;
    mMarkedPos = 0;
    mCount = (Integer)buffer.GetLength();
    return NOERROR;
}

ECode CharArrayReader::Constructor(
    /* [in] */ const Array<Char>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer length)
{
    if ((offset < 0) || (offset > buffer.GetLength()) || (length < 0)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    /**
     * Two things the contract says of `offset + length`, and they are not one
     * thing. Running past the end of the buffer is not refused: what may be
     * read out of it is then the chars up to the end, fewer than were asked
     * for. Not fitting in an Integer at all is refused.
     *
     * Neither could be asked of a signed sum while it was asked. `offset +
     * length` wraps for the widest of each, and whether a wrapped sum came
     * out negative is not a question that survives -O2: a compiler is free
     * to suppose signed overflow never happens, and does. So it used to be
     * answered by wherever the wrap happened to land - this reader holding a
     * negative number of chars it still had to give, and no way to give
     * them.
     */
    if (length > std::numeric_limits<Integer>::max() - offset) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Reader::Constructor();
    mBuf = buffer;
    mPos = offset;
    Integer room = (Integer)buffer.GetLength() - offset;
    mCount = offset + ((length < room) ? length : room);
    mMarkedPos = offset;
    return NOERROR;
}

ECode CharArrayReader::EnsureOpen()
{
    if (mBuf.IsNull()) {
        Logger::E("CharArrayReader", "Stream closed");
        return E_IO_EXCEPTION;
    }
    return NOERROR;
}

ECode CharArrayReader::Read(
    /* [out] */ Integer& c)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    if (mPos >= mCount) {
        c = -1;
        return NOERROR;
    }
    c = mBuf[mPos++];
    return NOERROR;
}

ECode CharArrayReader::Read(
    /* [out] */ Array<Char>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    if (size == 0) {
        number = 0;
        return NOERROR;
    }
    if (mPos >= mCount) {
        number = -1;
        return NOERROR;
    }
    Integer avail = mCount - mPos;
    if (size > avail) {
        size = avail;
    }
    if (size <= 0) {
        number = 0;
        return NOERROR;
    }
    buffer.Copy(offset, mBuf, mPos, size);
    mPos += size;
    number = size;
    return NOERROR;
}

ECode CharArrayReader::Skip(
    /* [in] */ Long count,
    /* [out] */ Long& number)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());

    if (count < 0) {
        number = 0;
        return NOERROR;
    }
    Long v = mCount - mPos;
    if (count < v) {
        v = count;
    }
    if (v < 0) {
        v = 0;
    }
    mPos += (Integer)v;
    number = v;
    return NOERROR;
}

ECode CharArrayReader::IsReady(
    /* [out] */ Boolean& ready)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    ready = (mPos < mCount);
    return NOERROR;
}

ECode CharArrayReader::IsMarkSupported(
    /* [out] */ Boolean& supported)
{
    supported = true;
    return NOERROR;
}

ECode CharArrayReader::Mark(
    /* [in] */ Integer readAheadLimit)
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    mMarkedPos = mPos;
    return NOERROR;
}

ECode CharArrayReader::Reset()
{
    AutoLock lock(mLock);
    FAIL_RETURN(EnsureOpen());
    mPos = mMarkedPos;
    return NOERROR;
}

ECode CharArrayReader::Close()
{
    AutoLock lock(mLock);
    mBuf = Array<Char>();
    return NOERROR;
}

}  // namespace io
}  // namespace como
