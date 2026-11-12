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

#include "como/core/CArrayHolder.h"
#include "como/core/CStringBuffer.h"
#include "como/core/Math.h"
#include "como/io/HeapLongBuffer.h"
#include "como/io/LongBuffer.h"

using como::core::CArrayHolder;
using como::core::CStringBuffer;
using como::core::IID_IArrayHolder;
using como::core::IID_IComparable;
using como::core::IID_IStringBuffer;
using como::core::IStringBuffer;
using como::core::Math;

namespace como {
namespace io {

COMO_INTERFACE_IMPL_2(LongBuffer, Buffer, ILongBuffer, IComparable);

ECode LongBuffer::Constructor(
    /* [in] */ Integer mark,
    /* [in] */ Integer pos,
    /* [in] */ Integer lim,
    /* [in] */ Integer cap,
    /* [in] */ const Array<Long>& hb,
    /* [in] */ Integer offset)
{
    FAIL_RETURN(Buffer::Constructor(mark, pos, lim, cap, 3));
    mHb = hb;
    mOffset = offset;
    return NOERROR;
}

ECode LongBuffer::Constructor(
    /* [in] */ Integer mark,
    /* [in] */ Integer pos,
    /* [in] */ Integer lim,
    /* [in] */ Integer cap)
{
    Array<Long> nullHb;
    return Constructor(mark, pos, lim, cap, nullHb, 0);
}

ECode LongBuffer::Allocate(
    /* [in] */ Integer capacity,
    /* [out] */ ILongBuffer** buffer)
{
    VALIDATE_NOT_NULL(buffer);

    if (capacity < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<HeapLongBuffer> hlb = new HeapLongBuffer();
    if (nullptr == hlb) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    FAIL_RETURN(hlb->Constructor(capacity, capacity));
    *buffer = hlb;
    REFCOUNT_ADD(*buffer);
    return NOERROR;
}

ECode LongBuffer::Wrap(
    /* [in] */ const Array<Long>& array,
    /* [in] */ Integer offset,
    /* [in] */ Integer length,
    /* [out] */ ILongBuffer** buffer)
{
    VALIDATE_NOT_NULL(buffer);

    AutoPtr<HeapLongBuffer> hlb = new HeapLongBuffer();
    if (nullptr == hlb) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    FAIL_RETURN(hlb->Constructor(array, offset, length));
    *buffer = hlb;
    REFCOUNT_ADD(*buffer);
    return NOERROR;
}

ECode LongBuffer::Wrap(
    /* [in] */ const Array<Long>& array,
    /* [out] */ ILongBuffer** buffer)
{
    return Wrap(array, 0, array.GetLength(), buffer);
}

ECode LongBuffer::Get(
    /* [out] */ Array<Long>& dst,
    /* [in] */ Integer offset,
    /* [in] */ Integer length)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (dst.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(CheckBounds(offset, length, dst.GetLength()));
    Integer remaining;
    Remaining(remaining);
    if (length > remaining) {
        return E_BUFFER_UNDERFLOW_EXCEPTION;
    }
    Integer end = offset + length;
    for (Integer i = offset; i < end; i++) {
        Get(dst[i]);
    }
    return NOERROR;
}

ECode LongBuffer::Get(
    /* [out] */ Array<Long>& dst)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (dst.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return Get(dst, 0, dst.GetLength());
}

ECode LongBuffer::Put(
    /* [in] */ ILongBuffer* src)
{
    if (src == (ILongBuffer*)this) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * What is being copied in is not there at all: it is asked
     * how much room it has left and where it is, which is
     * asking an object of nothing.
     */
    if (nullptr == src) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    LongBuffer* srcObject = (LongBuffer*)src;

    Integer n, remaining;
    FAIL_RETURN(srcObject->Remaining(n));
    FAIL_RETURN(Remaining(remaining));
    if (n > remaining) {
        return E_BUFFER_OVERFLOW_EXCEPTION;
    }
    for (Integer i = 0; i < n; i++) {
        Long l;
        FAIL_RETURN(srcObject->Get(l));
        FAIL_RETURN(Put(l));
    }
    return NOERROR;
}

ECode LongBuffer::Put(
    /* [in] */ const Array<Long>& src,
    /* [in] */ Integer offset,
    /* [in] */ Integer length)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (src.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(CheckBounds(offset, length, src.GetLength()));
    Integer remaining;
    if (Remaining(remaining), length > remaining) {
        return E_BUFFER_OVERFLOW_EXCEPTION;
    }
    Integer end = offset + length;
    for (Integer i = offset; i < end; i++) {
        FAIL_RETURN(Put(src[i]));
    }
    return NOERROR;
}

ECode LongBuffer::Put(
    /* [in] */ const Array<Long>& src)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (src.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return Put(src, 0, src.GetLength());
}

ECode LongBuffer::HasArray(
    /* [out] */ Boolean& result)
{
    result = (!mHb.IsNull() && !mIsReadOnly);
    return NOERROR;
}

ECode LongBuffer::GetArray(
    /* [out] */ AutoPtr<IArrayHolder>& array)
{
    if (mHb.IsNull()) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    if (mIsReadOnly) {
        return E_READ_ONLY_BUFFER_EXCEPTION;
    }
    array = nullptr;
    return CArrayHolder::New(mHb, IID_IArrayHolder, (IInterface**)&array);
}

ECode LongBuffer::GetArrayOffset(
    /* [out] */ Integer& offset)
{
    if (mHb.IsNull()) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    if (mIsReadOnly) {
        return E_READ_ONLY_BUFFER_EXCEPTION;
    }
    offset = mOffset;
    return NOERROR;
}

ECode LongBuffer::ToString(
    /* [out] */ String& desc)
{
    AutoPtr<IStringBuffer> sb;
    FAIL_RETURN(CStringBuffer::New(IID_IStringBuffer, (IInterface**)&sb));
    FAIL_RETURN(sb->Append(Object::GetCoclassName(this)));
    FAIL_RETURN(sb->Append(String("[pos=")));
    Integer value;
    GetPosition(value);
    FAIL_RETURN(sb->Append(value));
    FAIL_RETURN(sb->Append(String(" lim=")));
    GetLimit(value);
    FAIL_RETURN(sb->Append(value));
    FAIL_RETURN(sb->Append(String(" cap=")));
    GetCapacity(value);
    FAIL_RETURN(sb->Append(value));
    FAIL_RETURN(sb->Append(String("]")));
    return sb->ToString(desc);
}

ECode LongBuffer::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = 1;
    Integer p;
    GetPosition(p);
    Integer i;
    GetLimit(i);
    for (i = i - 1; i >= p; i--) {
        Long l;
        Get(i, l);
        hash = 31 * hash + static_cast<Integer>(l);
    }
    return NOERROR;
}

ECode LongBuffer::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& same)
{
    LongBuffer* other = (LongBuffer*)ILongBuffer::Probe(obj);
    if (nullptr == other) {
        same = false;
        return NOERROR;
    }
    if (this == other) {
        same = true;
        return NOERROR;
    }
    Integer thisRemaining, otherRemaining;
    Remaining(thisRemaining);
    other->Remaining(otherRemaining);
    if (thisRemaining != otherRemaining) {
        same = false;
        return NOERROR;
    }
    Integer p;
    GetPosition(p);
    Integer i, j;
    GetLimit(i);
    other->GetLimit(j);
    for (i = i - 1, j = j - 1; i >= p; i--, j--) {
        Long thisl, otherl;
        Get(i, thisl);
        other->Get(j, otherl);
        if (thisl != otherl) {
            same = false;
            return NOERROR;
        }
    }
    same = true;
    return NOERROR;
}

ECode LongBuffer::CompareTo(
    /* [in] */ IInterface* other,
    /* [out] */ Integer& result)
{
    LongBuffer* otherIB = (LongBuffer*)ILongBuffer::Probe(other);
    if (nullptr == otherIB) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Integer thisRemaining, otherRemaining;
    Remaining(thisRemaining);
    otherIB->Remaining(otherRemaining);
    Integer thisPos, otherPos;
    GetPosition(thisPos);
    otherIB->GetPosition(otherPos);

    Integer n = thisPos + Math::Min(thisRemaining, otherRemaining);
    for (Integer i = thisPos, j = otherPos; i < n; i++, j++) {
        Long thisl, otherl;
        Get(i, thisl);
        otherIB->Get(j, otherl);
        // Comparing the two numbers themselves rather than their difference:
        // the difference of two longs is a long, and what is asked for here is
        // an int, so most of it would be thrown away - two numbers a multiple
        // of 2^32 apart would answer that they are the same.
        Integer cmp = (thisl < otherl) ? -1 : ((thisl > otherl) ? 1 : 0);
        if (cmp != 0) {
            result = cmp;
            return NOERROR;
        }
    }
    result = thisRemaining - otherRemaining;
    return NOERROR;
}

}  // namespace io
}  // namespace como
