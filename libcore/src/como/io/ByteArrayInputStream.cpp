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
#include "como/io/ByteArrayInputStream.h"
#include <comolog.h>

using como::core::AutoLock;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Math;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_1(ByteArrayInputStream, InputStream, IByteArrayInputStream);

ECode ByteArrayInputStream::Constructor(
    /* [in] */ const Array<Byte>& buffer)
{
    if (buffer.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    mBuf = buffer;
    mPos = 0;
    mCount = (Integer)buffer.GetLength();
    mMark = 0;
    return NOERROR;
}

ECode ByteArrayInputStream::Constructor(
    /* [in] */ const Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer length)
{
    if (buffer.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }
    /* Asked without asking a signed sum to overflow: `offset + size`
       does not fit in an Integer for the widest of each, and what comes
       out is negative - which a compiler is free to suppose never
       happens, and does, so that asking about it asks about nothing. */
    if ((offset < 0) || (offset > (Integer)buffer.GetLength()) || (length < 0)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mBuf = buffer;
    mPos = offset;
    mCount = offset + Math::Min(length, (Integer)buffer.GetLength() - offset);
    mMark = offset;
    return NOERROR;
}

ECode ByteArrayInputStream::Read(
    /* [out] */ Integer& value)
{
    AutoLock lock(this);

    // The byte is widened without a sign extension, so 0x80..0xFF read as
    // 128..255 rather than as negative numbers.
    value = (mPos < mCount) ? (mBuf[mPos++] & 0xff) : -1;
    return NOERROR;
}

ECode ByteArrayInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [out] */ Integer& number)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    // The whole array read belongs to InputStream, so the loop lives there and
    // dispatches back into the array backed Read(buffer, offset, size, number).
    return InputStream::Read(buffer, number);
}

ECode ByteArrayInputStream::Read(
    /* [out] */ Array<Byte>& buffer,
    /* [in] */ Integer offset,
    /* [in] */ Integer size,
    /* [out] */ Integer& number)
{
    AutoLock lock(this);

    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (buffer.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Integer length = (Integer)buffer.GetLength();
    if ((offset < 0) || (offset > length) || (size < 0) || (size > length - offset)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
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

ECode ByteArrayInputStream::Skip(
    /* [in] */ Long byteCount,
    /* [out] */ Long& number)
{
    AutoLock lock(this);

    Long k = mCount - mPos;
    if (byteCount < k) {
        k = byteCount < 0 ? 0 : byteCount;
    }

    mPos += (Integer)k;
    number = k;
    return NOERROR;
}

ECode ByteArrayInputStream::Available(
    /* [out] */ Integer& number)
{
    AutoLock lock(this);

    number = mCount - mPos;
    return NOERROR;
}

ECode ByteArrayInputStream::IsMarkSupported(
    /* [out] */ Boolean& supported)
{
    supported = true;
    return NOERROR;
}

ECode ByteArrayInputStream::Mark(
    /* [in] */ Integer readLimit)
{
    AutoLock lock(this);

    // The read ahead limit has no meaning here, the whole array stays
    // readable no matter how far back the mark sits.
    mMark = mPos;
    return NOERROR;
}

ECode ByteArrayInputStream::Reset()
{
    AutoLock lock(this);

    mPos = mMark;
    return NOERROR;
}

ECode ByteArrayInputStream::Close()
{
    // Closing a ByteArrayInputStream has no effect, exactly as in Java.
    return NOERROR;
}

}  // namespace io
}  // namespace como
