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

#ifndef COMO_UTIL_CONCURRENT_ATOMIC_ATOMICMARKABLEREFERENCE_H_
#define COMO_UTIL_CONCURRENT_ATOMIC_ATOMICMARKABLEREFERENCE_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.atomic.IAtomicMarkableReference.h"
#include <mutex>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

/**
 * One object together with a mark that is either on it or not, the
 * counterpart of java.util.concurrent.atomic.AtomicMarkableReference.
 *
 * It is the same thing as AtomicStampedReference told with a mark rather than
 * a stamp, and the same is true of it: the object and the mark are changed
 * together or not at all, which is what the lock is for, and what is
 * compared is the object itself.
 */
class COM_PUBLIC AtomicMarkableReference
    : public SyncObject
    , public IAtomicMarkableReference
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ IInterface* initialReference,
        /* [in] */ Boolean initialMark);

    ~AtomicMarkableReference();

    ECode GetReference(
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode IsMarked(
        /* [out] */ Boolean& marked) override;

    ECode Get(
        /* [out] */ AutoPtr<IInterface>& value,
        /* [out] */ Boolean& marked) override;

    ECode Set(
        /* [in] */ IInterface* newReference,
        /* [in] */ Boolean newMark) override;

    ECode GetAndSet(
        /* [in] */ IInterface* newReference,
        /* [in] */ Boolean newMark,
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode CompareAndSet(
        /* [in] */ IInterface* expect,
        /* [in] */ IInterface* update,
        /* [in] */ Boolean expectedMark,
        /* [in] */ Boolean newMark,
        /* [out] */ Boolean* succeeded = nullptr) override;

    ECode WeakCompareAndSet(
        /* [in] */ IInterface* expect,
        /* [in] */ IInterface* update,
        /* [in] */ Boolean expectedMark,
        /* [in] */ Boolean newMark,
        /* [out] */ Boolean* succeeded = nullptr) override;

    ECode AttemptMark(
        /* [in] */ IInterface* expectedReference,
        /* [in] */ Boolean newMark,
        /* [out] */ Boolean* succeeded = nullptr) override;

private:
    /**
     * The object held, counted, and whether the mark is on it. Neither is
     * read or written but with the lock held.
     */
    IInterface* mHeld;
    Boolean mMarked;

    std::mutex mMutex;
};

}  // namespace atomic
}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_ATOMIC_ATOMICMARKABLEREFERENCE_H_
