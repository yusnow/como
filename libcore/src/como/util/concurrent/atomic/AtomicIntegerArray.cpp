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
#include "como/util/concurrent/atomic/AtomicIntegerArray.h"

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
using como::core::StringUtils;

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

COMO_INTERFACE_IMPL_1(AtomicIntegerArray, SyncObject, IAtomicIntegerArray);

AtomicIntegerArray::~AtomicIntegerArray()
{
    delete[] mValues;
}

ECode AtomicIntegerArray::Constructor(
    /* [in] */ Integer length)
{
    if (length < 0) {
        // What java raises NegativeArraySizeException for.
        return E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }

    mValues = new como::core::Atomic<Integer>[length];
    if (nullptr == mValues) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < length; i++) {
        mValues[i].StoreRelaxed(0);
    }
    mLength = length;
    return NOERROR;
}

ECode AtomicIntegerArray::Constructor(
    /* [in] */ const Array<Integer>& values)
{
    Integer length = values.GetLength();
    if (length < 0) {
        return E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }

    // What the row holds is a copy of what it was made from: java's
    // AtomicIntegerArray(int[]) copies the array it is given.
    mValues = new como::core::Atomic<Integer>[length];
    if (nullptr == mValues) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < length; i++) {
        mValues[i].StoreRelaxed(values[i]);
    }
    mLength = length;
    return NOERROR;
}

ECode AtomicIntegerArray::PlaceAt(
    /* [in] */ Integer i,
    /* [out] */ como::core::Atomic<Integer>*& place)
{
    place = nullptr;
    if ((i < 0) || (i >= mLength)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    place = &mValues[i];
    return NOERROR;
}

ECode AtomicIntegerArray::AddAndGet(
    /* [in] */ Integer i,
    /* [in] */ Integer delta,
    /* [out] */ Integer& value)
{
    como::core::Atomic<Integer>* place;
    FAIL_RETURN(PlaceAt(i, place));
    // The number that comes back is the one that was there, and the one that
    // is answered is that plus the delta - which java does in a number of the
    // kind, wrapping round when it goes over the edge. Adding in the number
    // itself would not be defined in C++ when it does, so it is added in the
    // unsigned of the same width, which is what wraps.
    Integer was = place->FetchAndAddSequentiallyConsistent(delta);
    value = (Integer)((unsigned int)was + (unsigned int)delta);
    return NOERROR;
}

ECode AtomicIntegerArray::CompareAndSet(
    /* [in] */ Integer i,
    /* [in] */ Integer expect,
    /* [in] */ Integer update,
    /* [out] */ Boolean* succeeded)
{
    if (nullptr != succeeded) {
        *succeeded = false;
    }

    como::core::Atomic<Integer>* place;
    FAIL_RETURN(PlaceAt(i, place));

    Integer was = expect;
    Boolean done = place->CompareExchangeStrongSequentiallyConsistent(was,
            update);
    if (nullptr != succeeded) {
        *succeeded = done;
    }
    return NOERROR;
}

ECode AtomicIntegerArray::DecrementAndGet(
    /* [in] */ Integer i,
    /* [out] */ Integer& value)
{
    return AddAndGet(i, -1, value);
}

ECode AtomicIntegerArray::Get(
    /* [in] */ Integer i,
    /* [out] */ Integer& value)
{
    como::core::Atomic<Integer>* place;
    FAIL_RETURN(PlaceAt(i, place));
    value = place->LoadAcquire();
    return NOERROR;
}

ECode AtomicIntegerArray::GetAndAdd(
    /* [in] */ Integer i,
    /* [in] */ Integer delta,
    /* [out] */ Integer& value)
{
    como::core::Atomic<Integer>* place;
    FAIL_RETURN(PlaceAt(i, place));
    value = place->FetchAndAddSequentiallyConsistent(delta);
    return NOERROR;
}

ECode AtomicIntegerArray::GetAndDecrement(
    /* [in] */ Integer i,
    /* [out] */ Integer& value)
{
    return GetAndAdd(i, -1, value);
}

ECode AtomicIntegerArray::GetAndIncrement(
    /* [in] */ Integer i,
    /* [out] */ Integer& value)
{
    return GetAndAdd(i, 1, value);
}

ECode AtomicIntegerArray::GetAndSet(
    /* [in] */ Integer i,
    /* [in] */ Integer newValue,
    /* [out] */ Integer& value)
{
    como::core::Atomic<Integer>* place;
    FAIL_RETURN(PlaceAt(i, place));

    Integer was;
    do {
        was = place->LoadSequentiallyConsistent();
    } while (! place->CompareExchangeStrongSequentiallyConsistent(was,
            newValue));
    value = was;
    return NOERROR;
}

ECode AtomicIntegerArray::GetLength(
    /* [out] */ Integer& length)
{
    length = mLength;
    return NOERROR;
}

ECode AtomicIntegerArray::IncrementAndGet(
    /* [in] */ Integer i,
    /* [out] */ Integer& value)
{
    return AddAndGet(i, 1, value);
}

ECode AtomicIntegerArray::Set(
    /* [in] */ Integer i,
    /* [in] */ Integer newValue)
{
    como::core::Atomic<Integer>* place;
    FAIL_RETURN(PlaceAt(i, place));
    place->StoreSequentiallyConsistent(newValue);
    return NOERROR;
}

ECode AtomicIntegerArray::WeakCompareAndSet(
    /* [in] */ Integer i,
    /* [in] */ Integer expect,
    /* [in] */ Integer update,
    /* [out] */ Boolean* succeeded)
{
    // Java leaves open whether this one may fail when it should not, and
    // promises nothing either way: it is CompareAndSet for a caller that
    // tries again.
    return CompareAndSet(i, expect, update, succeeded);
}

/**
 * java's toString: what Arrays.toString writes, "[1, 2, 3]", and "[]" for an
 * array of none. Each element is read the way Get reads it, so a value put in
 * by another thread while this runs is either in the text or not.
 */
ECode AtomicIntegerArray::ToString(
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
