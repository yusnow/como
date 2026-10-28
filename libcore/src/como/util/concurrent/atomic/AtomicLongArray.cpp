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

#include "como/core/StringUtils.h"
#include "como/util/concurrent/atomic/AtomicLongArray.h"

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
using como::core::StringUtils;

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

COMO_INTERFACE_IMPL_1(AtomicLongArray, SyncObject, IAtomicLongArray);

AtomicLongArray::~AtomicLongArray()
{
    delete[] mValues;
}

ECode AtomicLongArray::Constructor(
    /* [in] */ Integer length)
{
    if (length < 0) {
        // What java raises NegativeArraySizeException for.
        return E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }

    mValues = new como::core::Atomic<Long>[length];
    if (nullptr == mValues) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < length; i++) {
        mValues[i].StoreRelaxed(0);
    }
    mLength = length;
    return NOERROR;
}

ECode AtomicLongArray::Constructor(
    /* [in] */ const Array<Long>& values)
{
    Integer length = values.GetLength();
    if (length < 0) {
        return E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }

    // What the row holds is a copy of what it was made from: java's
    // AtomicLongArray(int[]) copies the array it is given.
    mValues = new como::core::Atomic<Long>[length];
    if (nullptr == mValues) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < length; i++) {
        mValues[i].StoreRelaxed(values[i]);
    }
    mLength = length;
    return NOERROR;
}

ECode AtomicLongArray::PlaceAt(
    /* [in] */ Integer i,
    /* [out] */ como::core::Atomic<Long>*& place)
{
    place = nullptr;
    if ((i < 0) || (i >= mLength)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    place = &mValues[i];
    return NOERROR;
}

ECode AtomicLongArray::AddAndGet(
    /* [in] */ Integer i,
    /* [in] */ Long delta,
    /* [out] */ Long& value)
{
    como::core::Atomic<Long>* place;
    FAIL_RETURN(PlaceAt(i, place));
    // The number that comes back is the one that was there, and the one that
    // is answered is that plus the delta - which java does in a number of the
    // kind, wrapping round when it goes over the edge. Adding in the number
    // itself would not be defined in C++ when it does, so it is added in the
    // unsigned of the same width, which is what wraps.
    Long was = place->FetchAndAddSequentiallyConsistent(delta);
    value = (Long)((unsigned long long)was + (unsigned long long)delta);
    return NOERROR;
}

ECode AtomicLongArray::CompareAndSet(
    /* [in] */ Integer i,
    /* [in] */ Long expect,
    /* [in] */ Long update,
    /* [out] */ Boolean* succeeded)
{
    if (nullptr != succeeded) {
        *succeeded = false;
    }

    como::core::Atomic<Long>* place;
    FAIL_RETURN(PlaceAt(i, place));

    Long was = expect;
    Boolean done = place->CompareExchangeStrongSequentiallyConsistent(was,
            update);
    if (nullptr != succeeded) {
        *succeeded = done;
    }
    return NOERROR;
}

ECode AtomicLongArray::DecrementAndGet(
    /* [in] */ Integer i,
    /* [out] */ Long& value)
{
    return AddAndGet(i, -1, value);
}

ECode AtomicLongArray::Get(
    /* [in] */ Integer i,
    /* [out] */ Long& value)
{
    como::core::Atomic<Long>* place;
    FAIL_RETURN(PlaceAt(i, place));
    value = place->LoadAcquire();
    return NOERROR;
}

ECode AtomicLongArray::GetAndAdd(
    /* [in] */ Integer i,
    /* [in] */ Long delta,
    /* [out] */ Long& value)
{
    como::core::Atomic<Long>* place;
    FAIL_RETURN(PlaceAt(i, place));
    value = place->FetchAndAddSequentiallyConsistent(delta);
    return NOERROR;
}

ECode AtomicLongArray::GetAndDecrement(
    /* [in] */ Integer i,
    /* [out] */ Long& value)
{
    return GetAndAdd(i, -1, value);
}

ECode AtomicLongArray::GetAndIncrement(
    /* [in] */ Integer i,
    /* [out] */ Long& value)
{
    return GetAndAdd(i, 1, value);
}

ECode AtomicLongArray::GetAndSet(
    /* [in] */ Integer i,
    /* [in] */ Long newValue,
    /* [out] */ Long& value)
{
    como::core::Atomic<Long>* place;
    FAIL_RETURN(PlaceAt(i, place));

    Long was;
    do {
        was = place->LoadSequentiallyConsistent();
    } while (! place->CompareExchangeStrongSequentiallyConsistent(was,
            newValue));
    value = was;
    return NOERROR;
}

ECode AtomicLongArray::GetLength(
    /* [out] */ Integer& length)
{
    length = mLength;
    return NOERROR;
}

ECode AtomicLongArray::IncrementAndGet(
    /* [in] */ Integer i,
    /* [out] */ Long& value)
{
    return AddAndGet(i, 1, value);
}

ECode AtomicLongArray::Set(
    /* [in] */ Integer i,
    /* [in] */ Long newValue)
{
    como::core::Atomic<Long>* place;
    FAIL_RETURN(PlaceAt(i, place));
    place->StoreSequentiallyConsistent(newValue);
    return NOERROR;
}

ECode AtomicLongArray::WeakCompareAndSet(
    /* [in] */ Integer i,
    /* [in] */ Long expect,
    /* [in] */ Long update,
    /* [out] */ Boolean* succeeded)
{
    // Java leaves open whether this one may fail when it should not, and
    // promises nothing either way: it is CompareAndSet for a caller that
    // tries again.
    return CompareAndSet(i, expect, update, succeeded);
}

/**
 * java's toString, the same as the Integer one: "[4, 5]", and "[]" for none.
 */
ECode AtomicLongArray::ToString(
    /* [out] */ String& desc)
{
    String text("[");
    for (Integer i = 0;  i < mLength;  i++) {
        if (i > 0) {
            text += String(", ");
        }
        text += StringUtils::ToString(mValues[i].LoadAcquire());
    }
    text += String("]");
    desc = text;
    return NOERROR;
}

}  // namespace atomic
}  // namespace concurrent
}  // namespace util
}  // namespace como
