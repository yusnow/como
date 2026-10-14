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

#include "como/util/concurrent/atomic/AtomicMarkableReference.h"

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

COMO_INTERFACE_IMPL_1(AtomicMarkableReference, SyncObject,
        IAtomicMarkableReference);

/**
 * Which object an interface pointer stands for, see AtomicStampedReference -
 * two pointers to the same object are the same object here, which is what
 * java means by comparing references.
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

ECode AtomicMarkableReference::Constructor(
    /* [in] */ IInterface* initialReference,
    /* [in] */ Boolean initialMark)
{
    mHeld = WhichOne(initialReference);
    if (nullptr != mHeld) {
        mHeld->AddRef();
    }
    mMarked = initialMark;
    return NOERROR;
}

AtomicMarkableReference::~AtomicMarkableReference()
{
    IInterface* held = mHeld;
    mHeld = nullptr;
    if (nullptr != held) {
        held->Release();
    }
}

ECode AtomicMarkableReference::GetReference(
    /* [out] */ AutoPtr<IInterface>& value)
{
    std::lock_guard<std::mutex> guard(mMutex);

    value = mHeld;
    return NOERROR;
}

ECode AtomicMarkableReference::IsMarked(
    /* [out] */ Boolean& marked)
{
    std::lock_guard<std::mutex> guard(mMutex);

    marked = mMarked;
    return NOERROR;
}

ECode AtomicMarkableReference::Get(
    /* [out] */ AutoPtr<IInterface>& value,
    /* [out] */ Boolean& marked)
{
    std::lock_guard<std::mutex> guard(mMutex);

    value = mHeld;
    marked = mMarked;
    return NOERROR;
}

ECode AtomicMarkableReference::Set(
    /* [in] */ IInterface* newReference,
    /* [in] */ Boolean newMark)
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
        mMarked = newMark;
    }

    if (nullptr != held) {
        held->Release();
    }
    return NOERROR;
}

ECode AtomicMarkableReference::GetAndSet(
    /* [in] */ IInterface* newReference,
    /* [in] */ Boolean newMark,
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
            held->AddRef();
        }
        mHeld = made;
        mMarked = newMark;
    }

    if (nullptr != held) {
        held->Release();
    }
    return NOERROR;
}

ECode AtomicMarkableReference::CompareAndSet(
    /* [in] */ IInterface* expect,
    /* [in] */ IInterface* update,
    /* [in] */ Boolean expectedMark,
    /* [in] */ Boolean newMark,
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

        if (mHeld != wanted || mMarked != expectedMark) {
            if (nullptr != made) {
                made->Release();
            }
            return NOERROR;
        }

        held = mHeld;
        mHeld = made;
        mMarked = newMark;
    }

    if (nullptr != succeeded) {
        *succeeded = true;
    }
    if (nullptr != held) {
        held->Release();
    }
    return NOERROR;
}

ECode AtomicMarkableReference::WeakCompareAndSet(
    /* [in] */ IInterface* expect,
    /* [in] */ IInterface* update,
    /* [in] */ Boolean expectedMark,
    /* [in] */ Boolean newMark,
    /* [out] */ Boolean* succeeded)
{
    return CompareAndSet(expect, update, expectedMark, newMark, succeeded);
}

ECode AtomicMarkableReference::AttemptMark(
    /* [in] */ IInterface* expectedReference,
    /* [in] */ Boolean newMark,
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

    mMarked = newMark;
    if (nullptr != succeeded) {
        *succeeded = true;
    }
    return NOERROR;
}

}  // namespace atomic
}  // namespace concurrent
}  // namespace util
}  // namespace como
