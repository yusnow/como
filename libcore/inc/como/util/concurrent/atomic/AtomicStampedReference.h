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

#ifndef COMO_UTIL_CONCURRENT_ATOMIC_ATOMICSTAMPEDREFERENCE_H_
#define COMO_UTIL_CONCURRENT_ATOMIC_ATOMICSTAMPEDREFERENCE_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.atomic.IAtomicStampedReference.h"
#include <mutex>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

/**
 * One object together with a whole number that says which time of holding it
 * this is, the counterpart of
 * java.util.concurrent.atomic.AtomicStampedReference.
 *
 * The object and the stamp are changed together or not at all, which is why
 * this needs the lock that AtomicReference needs as well: in java a pair
 * like this is held in one immutable pair of its own and the pair is swapped
 * in one step, and the lock here is what makes reading the object and the
 * stamp one step - a caller that asked them separately could be answered an
 * object from before a change and a stamp from after it.
 *
 * What is compared is the object itself: two boxes that both hold three are
 * two different objects here, which is what java means by comparing
 * references.
 */
class COM_PUBLIC AtomicStampedReference
    : public SyncObject
    , public IAtomicStampedReference
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IInterface* initialReference,
        /* [in] */ Integer initialStamp);

    ~AtomicStampedReference();

    ECode GetReference(
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode GetStamp(
        /* [out] */ Integer& stamp) override;

    ECode Get(
        /* [out] */ AutoPtr<IInterface>& value,
        /* [out] */ Integer& stamp) override;

    ECode Set(
        /* [in] */ IInterface* newReference,
        /* [in] */ Integer newStamp) override;

    ECode GetAndSet(
        /* [in] */ IInterface* newReference,
        /* [in] */ Integer newStamp,
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode CompareAndSet(
        /* [in] */ IInterface* expect,
        /* [in] */ IInterface* update,
        /* [in] */ Integer expectedStamp,
        /* [in] */ Integer newStamp,
        /* [out] */ Boolean* succeeded = nullptr) override;

    ECode WeakCompareAndSet(
        /* [in] */ IInterface* expect,
        /* [in] */ IInterface* update,
        /* [in] */ Integer expectedStamp,
        /* [in] */ Integer newStamp,
        /* [out] */ Boolean* succeeded = nullptr) override;

    ECode AttemptStamp(
        /* [in] */ IInterface* expectedReference,
        /* [in] */ Integer newStamp,
        /* [out] */ Boolean* succeeded = nullptr) override;

private:
    /**
     * The object held, counted, and the stamp that goes with it. Neither is
     * read or written but with the lock held, so that the two of them are
     * always from the same moment.
     */
    IInterface* mHeld;
    Integer mStamp;

    std::mutex mMutex;
};

}  // namespace atomic
}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_ATOMIC_ATOMICSTAMPEDREFERENCE_H_
