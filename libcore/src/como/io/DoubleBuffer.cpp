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
#include "como/io/DoubleBuffer.h"
#include "como/io/HeapDoubleBuffer.h"

using como::core::CArrayHolder;
using como::core::CStringBuffer;
using como::core::IID_IArrayHolder;
using como::core::IID_IComparable;
using como::core::IID_IStringBuffer;
using como::core::IStringBuffer;
using como::core::Math;

namespace como {
namespace io {

/**
 * What java answers when one of these numbers is narrowed to an int: a number
 * that is not a number gives nothing, and one that is too wide gives the widest
 * there is. C++ leaves both of those to the machine, which answers something of
 * its own instead - and the hash of a buffer is a number java promises, so it
 * has to be the one java promises.
 */
static Integer NarrowedToAnInteger(
    /* [in] */ Double d)
{
    if (Math::IsNaN(d)) {
        return 0;
    }
    if (d >= 2147483648.0) {
        return 2147483647;
    }
    if (d <= -2147483648.0) {
        return -2147483647 - 1;
    }
    return static_cast<Integer>(d);
}

COMO_INTERFACE_IMPL_2(DoubleBuffer, Buffer, IDoubleBuffer, IComparable);

ECode DoubleBuffer::Constructor(
    /* [in] */ Integer mark,
    /* [in] */ Integer pos,
    /* [in] */ Integer lim,
    /* [in] */ Integer cap,
    /* [in] */ const Array<Double>& hb,
    /* [in] */ Integer offset)
{
    FAIL_RETURN(Buffer::Constructor(mark, pos, lim, cap, 3));
    mHb = hb;
    mOffset = offset;
    return NOERROR;
}

ECode DoubleBuffer::Constructor(
    /* [in] */ Integer mark,
    /* [in] */ Integer pos,
    /* [in] */ Integer lim,
    /* [in] */ Integer cap)
{
    Array<Double> nullHb;
    return Constructor(mark, pos, lim, cap, nullHb, 0);
}

ECode DoubleBuffer::Allocate(
    /* [in] */ Integer capacity,
    /* [out] */ IDoubleBuffer** buffer)
{
    VALIDATE_NOT_NULL(buffer);

    if (capacity < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoPtr<HeapDoubleBuffer> hdb = new HeapDoubleBuffer();
    if (nullptr == hdb)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(hdb->Constructor(capacity, capacity));
    *buffer = hdb;
    REFCOUNT_ADD(*buffer);
    return NOERROR;
}

ECode DoubleBuffer::Wrap(
    /* [in] */ const Array<Double>& array,
    /* [in] */ Integer offset,
    /* [in] */ Integer length,
    /* [out] */ IDoubleBuffer** buffer)
{
    VALIDATE_NOT_NULL(buffer);

    AutoPtr<HeapDoubleBuffer> hdb = new HeapDoubleBuffer();
    if (nullptr == hdb)
        return E_OUT_OF_MEMORY_ERROR;

    FAIL_RETURN(hdb->Constructor(array, offset, length));
    *buffer = hdb;
    REFCOUNT_ADD(*buffer);
    return NOERROR;
}

ECode DoubleBuffer::Wrap(
    /* [in] */ const Array<Double>& array,
    /* [out] */ IDoubleBuffer** buffer)
{
    return Wrap(array, 0, array.GetLength(), buffer);
}

ECode DoubleBuffer::Get(
    /* [out] */ Array<Double>& dst,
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

ECode DoubleBuffer::Get(
    /* [out] */ Array<Double>& dst)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (dst.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return Get(dst, 0, dst.GetLength());
}

ECode DoubleBuffer::Put(
    /* [in] */ IDoubleBuffer* src)
{
    if (src == (IDoubleBuffer*)this) {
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

    DoubleBuffer* srcObject = (DoubleBuffer*)src;

    Integer n, remaining;
    FAIL_RETURN(srcObject->Remaining(n));
    FAIL_RETURN(Remaining(remaining));
    if (n > remaining) {
        return E_BUFFER_OVERFLOW_EXCEPTION;
    }
    for (Integer i = 0; i < n; i++) {
        Double d;
        FAIL_RETURN(srcObject->Get(d));
        FAIL_RETURN(Put(d));
    }
    return NOERROR;
}

ECode DoubleBuffer::Put(
    /* [in] */ const Array<Double>& src,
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

ECode DoubleBuffer::Put(
    /* [in] */ const Array<Double>& src)
{
    // An array that is not there is refused, the way java does: it asks the
    // array for its length before anything else, and there is none to ask
    // (see Reader::Read for the longer note).
    if (src.IsNull()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return Put(src, 0, src.GetLength());
}

ECode DoubleBuffer::HasArray(
    /* [out] */ Boolean& result)
{
    result = (!mHb.IsNull() && !mIsReadOnly);
    return NOERROR;
}

ECode DoubleBuffer::GetArray(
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

ECode DoubleBuffer::GetArrayOffset(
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

ECode DoubleBuffer::ToString(
    /* [out] */ String& desc)
{
    AutoPtr<IStringBuffer> sb;
    FAIL_RETURN(CStringBuffer::New(IID_IStringBuffer, (IInterface**)&sb));

    sb->Append(Object::GetCoclassName(this));
    sb->Append(String("[pos="));
    Integer value;
    GetPosition(value);
    sb->Append(value);
    sb->Append(String(" lim="));
    GetLimit(value);
    sb->Append(value);
    sb->Append(String(" cap="));
    GetCapacity(value);
    sb->Append(value);
    sb->Append(String("]"));
    return sb->ToString(desc);
}

ECode DoubleBuffer::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = 1;
    Integer p;
    GetPosition(p);
    Integer i;
    GetLimit(i);
    for (i = i - 1; i >= p; i--) {
        Double d;
        Get(i, d);
        hash = 31 * hash + NarrowedToAnInteger(d);
    }
    return NOERROR;
}

ECode DoubleBuffer::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& same)
{
    DoubleBuffer* other = (DoubleBuffer*)IDoubleBuffer::Probe(obj);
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
        Double thisd, otherd;
        Get(i, thisd);
        other->Get(j, otherd);
        if (!Equals(thisd, otherd)) {
            same = false;
            return NOERROR;
        }
    }
    same = true;
    return NOERROR;
}

Boolean DoubleBuffer::Equals(
    /* [in] */ Double x,
    /* [in] */ Double y)
{
    return (x == y) || (Math::IsNaN(x) && Math::IsNaN(y));
}

ECode DoubleBuffer::CompareTo(
    /* [in] */ IInterface* other,
    /* [out] */ Integer& result)
{
    DoubleBuffer* otherIB = (DoubleBuffer*)IDoubleBuffer::Probe(other);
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
        Double thisd, otherd;
        Get(i, thisd);
        otherIB->Get(j, otherd);
        // Here a zero and a zero that says it is on the other side of the zero
        // go as one and the same; the bits are only asked when one of the two
        // is not a number, which is what Math::Compare answers about once the
        // zeros are behind it.
        if (thisd == otherd) {
            continue;
        }
        Integer cmp = Math::Compare(thisd, otherd);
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
