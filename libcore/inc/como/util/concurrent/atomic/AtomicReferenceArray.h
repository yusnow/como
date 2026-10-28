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

#ifndef COMO_UTIL_CONCURRENT_ATOMIC_ATOMICREFERENCEARRAY_H_
#define COMO_UTIL_CONCURRENT_ATOMIC_ATOMICREFERENCEARRAY_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.atomic.IAtomicReferenceArray.h"
#include <mutex>
#include <vector>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

/**
 * A row of places each of which may hold one object, and which several threads
 * may read and change at once, the counterpart of
 * java.util.concurrent.atomic.AtomicReferenceArray. How many places it has is
 * named at the making of it and never changes, and what is asked of a place
 * that is not in the row is refused with E_INDEX_OUT_OF_BOUNDS_EXCEPTION, the
 * way java raises IndexOutOfBoundsException. Every place may hold nothing, and
 * holding nothing is what a row made with only a length holds.
 *
 * Whether two objects are the same, which is what CompareAndSet asks, is
 * whether they are the very same object.
 *
 * Each call is one that may not be broken in the middle by another thread, but
 * the row is guarded by a lock rather than by one instruction, which is a
 * difference from java that comes of objects being let go of by counting: a
 * place has to hold on to what it holds while a caller is being handed it, and
 * java has no such problem because nothing is let go of under it. The calls
 * still mean the same to a caller - CompareAndSet either changed the place or
 * it did not, and nobody sees a place half changed.
 */
class COM_PUBLIC AtomicReferenceArray
    : public SyncObject
    , public IAtomicReferenceArray
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ Integer length);

    ECode Constructor(
        /* [in] */ const Array<IInterface*>& values);

    ECode CompareAndSet(
        /* [in] */ Integer i,
        /* [in] */ IInterface* expect,
        /* [in] */ IInterface* update,
        /* [out] */ Boolean* succeeded = nullptr) override;

    ECode Get(
        /* [in] */ Integer i,
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode GetAndSet(
        /* [in] */ Integer i,
        /* [in] */ IInterface* newValue,
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode GetLength(
        /* [out] */ Integer& length) override;

    ECode Set(
        /* [in] */ Integer i,
        /* [in] */ IInterface* newValue) override;

    ECode WeakCompareAndSet(
        /* [in] */ Integer i,
        /* [in] */ IInterface* expect,
        /* [in] */ IInterface* update,
        /* [out] */ Boolean* succeeded = nullptr) override;


    /**
     * The text java's toString answers: the elements the way Arrays.toString
     * writes them, or - for a place holding one object - what Object.toString
     * answers of it.
     */
    ECode ToString(
        /* [out] */ String& desc) override;

private:
    /**
     * Whether i is a place in the row, which is the one thing every call asks
     * first.
     */
    ECode PlaceAt(
        /* [in] */ Integer i);

private:
    std::mutex mMutex;

    std::vector<AutoPtr<IInterface>> mValues;
};

}  // namespace atomic
}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_ATOMIC_ATOMICREFERENCEARRAY_H_
