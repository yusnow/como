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

#include "como/util/concurrent/atomic/AtomicReferenceArray.h"

using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;

using como::Object;

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

COMO_INTERFACE_IMPL_1(AtomicReferenceArray, SyncObject, IAtomicReferenceArray);

ECode AtomicReferenceArray::Constructor(
    /* [in] */ Integer length)
{
    if (length < 0) {
        return E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }

    mValues.resize(length);
    return NOERROR;
}

ECode AtomicReferenceArray::Constructor(
    /* [in] */ const Array<IInterface*>& values)
{
    Integer length = values.GetLength();
    if (length < 0) {
        return E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
    }

    // What the row holds is a copy of what it was made from, and it holds on
    // to every one of them: java's AtomicReferenceArray(E[]) copies the array
    // it is given.
    mValues.resize(length);
    for (Integer i = 0; i < length; i++) {
        mValues[i] = values[i];
    }
    return NOERROR;
}

ECode AtomicReferenceArray::PlaceAt(
    /* [in] */ Integer i)
{
    if ((i < 0) || (i >= (Integer)mValues.size())) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    return NOERROR;
}

ECode AtomicReferenceArray::CompareAndSet(
    /* [in] */ Integer i,
    /* [in] */ IInterface* expect,
    /* [in] */ IInterface* update,
    /* [out] */ Boolean* succeeded)
{
    if (nullptr != succeeded) {
        *succeeded = false;
    }
    FAIL_RETURN(PlaceAt(i));

    std::lock_guard<std::mutex> guard(mMutex);

    if (mValues[i].Get() != expect) {
        return NOERROR;
    }
    mValues[i] = update;
    if (nullptr != succeeded) {
        *succeeded = true;
    }
    return NOERROR;
}

ECode AtomicReferenceArray::Get(
    /* [in] */ Integer i,
    /* [out] */ AutoPtr<IInterface>& value)
{
    FAIL_RETURN(PlaceAt(i));

    std::lock_guard<std::mutex> guard(mMutex);
    value = mValues[i];
    return NOERROR;
}

ECode AtomicReferenceArray::GetAndSet(
    /* [in] */ Integer i,
    /* [in] */ IInterface* newValue,
    /* [out] */ AutoPtr<IInterface>& value)
{
    FAIL_RETURN(PlaceAt(i));

    std::lock_guard<std::mutex> guard(mMutex);

    // What was there is handed to the caller before the place is made to hold
    // the new thing, so the caller is the one that lets the old one go.
    value = mValues[i];
    mValues[i] = newValue;
    return NOERROR;
}

ECode AtomicReferenceArray::GetLength(
    /* [out] */ Integer& length)
{
    length = (Integer)mValues.size();
    return NOERROR;
}

ECode AtomicReferenceArray::Set(
    /* [in] */ Integer i,
    /* [in] */ IInterface* newValue)
{
    FAIL_RETURN(PlaceAt(i));

    std::lock_guard<std::mutex> guard(mMutex);
    mValues[i] = newValue;
    return NOERROR;
}

ECode AtomicReferenceArray::WeakCompareAndSet(
    /* [in] */ Integer i,
    /* [in] */ IInterface* expect,
    /* [in] */ IInterface* update,
    /* [out] */ Boolean* succeeded)
{
    // Java leaves open whether this one may fail when it should not, and
    // promises nothing either way: it is CompareAndSet for a caller that
    // tries again.
    return CompareAndSet(i, expect, update, succeeded);
}

/**
 * java's toString: "[6, 7]" - each element the way String.valueOf writes it,
 * so a place holding nothing reads as "null". What is asked of the array is
 * copied out under the lock first, so that another thread handing in or taking
 * out cannot change an element while it is being written out.
 */
ECode AtomicReferenceArray::ToString(
    /* [out] */ String& desc)
{
    std::vector<AutoPtr<IInterface>> held;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        held = mValues;
    }

    String text("[");
    for (size_t i = 0;  i < held.size();  i++) {
        if (i > 0) {
            text += String(", ");
        }
        text += Object::ToString(held[i].Get());
    }
    text += String("]");
    desc = text;
    return NOERROR;
}

}  // namespace atomic
}  // namespace concurrent
}  // namespace util
}  // namespace como
