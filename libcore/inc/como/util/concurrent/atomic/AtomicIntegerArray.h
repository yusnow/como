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

#ifndef COMO_UTIL_CONCURRENT_ATOMIC_ATOMICINTEGERARRAY_H_
#define COMO_UTIL_CONCURRENT_ATOMIC_ATOMICINTEGERARRAY_H_

#include "como/core/NativeAtomic.h"
#include "como/core/SyncObject.h"
#include "como.util.concurrent.atomic.IAtomicIntegerArray.h"

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

/**
 * A row of counts of 32 bits that several threads may read and change at once,
 * the counterpart of java.util.concurrent.atomic.AtomicIntegerArray. How many
 * places it has is named at the making of it and never changes, and what is
 * asked of a place that is not in the row is refused with
 * E_INDEX_OUT_OF_BOUNDS_EXCEPTION, the way java raises
 * IndexOutOfBoundsException.
 *
 * Every call changes or reads one place without a lock and without another
 * thread being able to see it half done, which is what the row is for: a
 * counter shared by several threads is increased without losing a count.
 */
class COM_PUBLIC AtomicIntegerArray
    : public SyncObject
    , public IAtomicIntegerArray
{
public:
    COMO_INTERFACE_DECL();

    ~AtomicIntegerArray();

    ECode Constructor(
        /* [in] */ Integer length);

    ECode Constructor(
        /* [in] */ const Array<Integer>& values);

    ECode AddAndGet(
        /* [in] */ Integer i,
        /* [in] */ Integer delta,
        /* [out] */ Integer& value) override;

    ECode CompareAndSet(
        /* [in] */ Integer i,
        /* [in] */ Integer expect,
        /* [in] */ Integer update,
        /* [out] */ Boolean* succeeded = nullptr) override;

    ECode DecrementAndGet(
        /* [in] */ Integer i,
        /* [out] */ Integer& value) override;

    ECode Get(
        /* [in] */ Integer i,
        /* [out] */ Integer& value) override;

    ECode GetAndAdd(
        /* [in] */ Integer i,
        /* [in] */ Integer delta,
        /* [out] */ Integer& value) override;

    ECode GetAndDecrement(
        /* [in] */ Integer i,
        /* [out] */ Integer& value) override;

    ECode GetAndIncrement(
        /* [in] */ Integer i,
        /* [out] */ Integer& value) override;

    ECode GetAndSet(
        /* [in] */ Integer i,
        /* [in] */ Integer newValue,
        /* [out] */ Integer& value) override;

    ECode GetLength(
        /* [out] */ Integer& length) override;

    ECode IncrementAndGet(
        /* [in] */ Integer i,
        /* [out] */ Integer& value) override;

    ECode Set(
        /* [in] */ Integer i,
        /* [in] */ Integer newValue) override;

    ECode WeakCompareAndSet(
        /* [in] */ Integer i,
        /* [in] */ Integer expect,
        /* [in] */ Integer update,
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
     * The place at i, or E_INDEX_OUT_OF_BOUNDS_EXCEPTION when there is no such
     * place, which is the one thing every call asks first.
     */
    ECode PlaceAt(
        /* [in] */ Integer i,
        /* [out] */ como::core::Atomic<Integer>*& place);

private:
    /** What the places hold; never moved once it is made. */
    como::core::Atomic<Integer>* mValues = nullptr;

    /** How many places there are. */
    Integer mLength = 0;
};

}  // namespace atomic
}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_ATOMIC_ATOMICINTEGERARRAY_H_
