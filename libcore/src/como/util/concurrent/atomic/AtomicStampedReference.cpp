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

#include "como/util/concurrent/atomic/AtomicStampedReference.h"

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

COMO_INTERFACE_IMPL_1(AtomicStampedReference, SyncObject,
        IAtomicStampedReference);

/**
 * Which object an interface pointer stands for. A pointer to one of the
 * interfaces an object answers can be answered by more than one of its
 * interfaces, and two pointers to the same object are the same object here
 * even when they were answered by different interfaces - so what is asked of
 * them is the object they both come from, which is what java compares.
 */
static IInterface* WhichOne(
    /* [in] */ IInterface* object)
{
    if (nullptr == object) {
        return nullptr;
    }
    IInterface* which = object->Probe(IID_IInterface);
    return nullptr == which ? object : which;
}

ECode AtomicStampedReference::Constructor(
    /* [in] */ IInterface* initialReference,
    /* [in] */ Integer initialStamp)
{
    mHeld = WhichOne(initialReference);
    if (nullptr != mHeld) {
        mHeld->AddRef();
    }
    mStamp = initialStamp;
    return NOERROR;
}

AtomicStampedReference::~AtomicStampedReference()
{
    // What this place still holds is let go of when it is let go of itself.
    IInterface* held = mHeld;
    mHeld = nullptr;
    if (nullptr != held) {
        held->Release();
    }
}

ECode AtomicStampedReference::GetReference(
    /* [out] */ AutoPtr<IInterface>& value)
{
    std::lock_guard<std::mutex> guard(mMutex);

    value = mHeld;
    return NOERROR;
}

ECode AtomicStampedReference::GetStamp(
    /* [out] */ Integer& stamp)
{
    std::lock_guard<std::mutex> guard(mMutex);

    stamp = mStamp;
    return NOERROR;
}

ECode AtomicStampedReference::Get(
    /* [out] */ AutoPtr<IInterface>& value,
    /* [out] */ Integer& stamp)
{
    // Both from the same moment, which is what asking the two of them
    // separately cannot promise.
    std::lock_guard<std::mutex> guard(mMutex);

    value = mHeld;
    stamp = mStamp;
    return NOERROR;
}

ECode AtomicStampedReference::Set(
    /* [in] */ IInterface* newReference,
    /* [in] */ Integer newStamp)
{
    IInterface* made = WhichOne(newReference);
    if (nullptr != made) {
        made->AddRef();
    }

    IInterface* held = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        held = mHeld;
        mHeld = made;
        mStamp = newStamp;
    }

    // What was held is let go of outside the lock: letting go of it may be
    // the last of it, and what that runs is not a thing to run while holding
    // this place's lock.
    if (nullptr != held) {
        held->Release();
    }
    return NOERROR;
}

ECode AtomicStampedReference::GetAndSet(
    /* [in] */ IInterface* newReference,
    /* [in] */ Integer newStamp,
    /* [out] */ AutoPtr<IInterface>& value)
{
    IInterface* made = WhichOne(newReference);
    if (nullptr != made) {
        made->AddRef();
    }

    IInterface* held = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        held = mHeld;
        value = held;
        if (nullptr != held) {
            // The caller is being handed what was held, so it is given a
            // counted hold of its own before this place lets go of its own.
            held->AddRef();
        }
        mHeld = made;
        mStamp = newStamp;
    }

    if (nullptr != held) {
        held->Release();
    }
    return NOERROR;
}

ECode AtomicStampedReference::CompareAndSet(
    /* [in] */ IInterface* expect,
    /* [in] */ IInterface* update,
    /* [in] */ Integer expectedStamp,
    /* [in] */ Integer newStamp,
    /* [out] */ Boolean* succeeded)
{
    if (nullptr != succeeded) {
        *succeeded = false;
    }

    IInterface* wanted = WhichOne(expect);
    IInterface* made = WhichOne(update);
    if (nullptr != made) {
        made->AddRef();
    }

    IInterface* held = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);

        // The object is asked before the stamp, as java does: a call whose
        // object does not match is answered "no" whatever the stamp says.
        if (mHeld != wanted || mStamp != expectedStamp) {
            if (nullptr != made) {
                made->Release();
            }
            return NOERROR;
        }

        held = mHeld;
        mHeld = made;
        mStamp = newStamp;
    }

    if (nullptr != succeeded) {
        *succeeded = true;
    }
    if (nullptr != held) {
        held->Release();
    }
    return NOERROR;
}

ECode AtomicStampedReference::WeakCompareAndSet(
    /* [in] */ IInterface* expect,
    /* [in] */ IInterface* update,
    /* [in] */ Integer expectedStamp,
    /* [in] */ Integer newStamp,
    /* [out] */ Boolean* succeeded)
{
    // There is no cheaper way to try once here than to do it, so this is the
    // same call; what java allows it to do - answer "no" although the place
    // does hold what was expected - is a thing it may do and not a thing it
    // must, and a caller that asks it in a loop is the caller it was made
    // for.
    return CompareAndSet(expect, update, expectedStamp, newStamp, succeeded);
}

ECode AtomicStampedReference::AttemptStamp(
    /* [in] */ IInterface* expectedReference,
    /* [in] */ Integer newStamp,
    /* [out] */ Boolean* succeeded)
{
    if (nullptr != succeeded) {
        *succeeded = false;
    }

    IInterface* wanted = WhichOne(expectedReference);

    std::lock_guard<std::mutex> guard(mMutex);

    if (mHeld != wanted) {
        return NOERROR;
    }

    mStamp = newStamp;
    if (nullptr != succeeded) {
        *succeeded = true;
    }
    return NOERROR;
}

}  // namespace atomic
}  // namespace concurrent
}  // namespace util
}  // namespace como
