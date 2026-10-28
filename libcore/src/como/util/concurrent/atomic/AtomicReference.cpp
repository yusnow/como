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

#include "como/util/concurrent/atomic/AtomicReference.h"

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

COMO_INTERFACE_IMPL_1(AtomicReference, SyncObject, IAtomicReference);

IInterface* AtomicReference::WhichOne(
    /* [in] */ IInterface* object)
{
    if (nullptr == object) {
        return nullptr;
    }
    IInterface* which = object->Probe(IID_IInterface);
    return nullptr == which ? object : which;
}

ECode AtomicReference::Constructor()
{
    mHeld = nullptr;
    return NOERROR;
}

ECode AtomicReference::Constructor(
    /* [in] */ IInterface* initialValue)
{
    mHeld = WhichOne(initialValue);
    if (nullptr != mHeld) {
        mHeld->AddRef();
    }
    return NOERROR;
}

AtomicReference::~AtomicReference()
{
    // What this place still holds is let go of when it is let go of itself.
    IInterface* held = mHeld;
    mHeld = nullptr;
    if (nullptr != held) {
        held->Release();
    }
}

ECode AtomicReference::Get(
    /* [out] */ AutoPtr<IInterface>& value)
{
    std::lock_guard<std::mutex> guard(mMutex);

    // The caller is given a hold of its own, taken while nobody can hand the
    // last one back. Handing it to an AutoPtr is what takes that hold: what
    // AutoPtr is given it holds itself, so a hold taken by hand as well is one
    // nobody ever gives back, and what this place holds is then never let go
    // of at all - not when it is changed for another, and not when the place
    // itself is.
    value = mHeld;
    return NOERROR;
}

ECode AtomicReference::Set(
    /* [in] */ IInterface* newValue)
{
    IInterface* made = WhichOne(newValue);
    if (nullptr != made) {
        made->AddRef();
    }

    IInterface* held = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        held = mHeld;
        mHeld = made;
    }

    if (nullptr != held) {
        held->Release();
    }
    return NOERROR;
}

ECode AtomicReference::GetAndSet(
    /* [in] */ IInterface* newValue,
    /* [out] */ AutoPtr<IInterface>& value)
{
    IInterface* made = WhichOne(newValue);
    if (nullptr != made) {
        made->AddRef();
    }

    IInterface* held = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        held = mHeld;
        mHeld = made;
    }

    // What is answered is the hold this place had, handed over to the caller
    // rather than let go of. AutoPtr takes a hold of its own as well, so the
    // one this place had is handed back: what is held twice and given back
    // once is held for ever.
    value = held;
    if (nullptr != held) {
        held->Release();
    }
    return NOERROR;
}

ECode AtomicReference::CompareAndSet(
    /* [in] */ IInterface* expect,
    /* [in] */ IInterface* update,
    /* [out] */ Boolean* succeeded)
{
    return WeakCompareAndSet(expect, update, succeeded);
}

ECode AtomicReference::WeakCompareAndSet(
    /* [in] */ IInterface* expect,
    /* [in] */ IInterface* update,
    /* [out] */ Boolean* succeeded)
{
    IInterface* want = WhichOne(expect);
    IInterface* made = WhichOne(update);
    if (nullptr != made) {
        made->AddRef();
    }

    Boolean changed = false;
    IInterface* held = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        if (mHeld == want) {
            held = mHeld;
            mHeld = made;
            changed = true;
        }
    }

    if (changed) {
        // What this place held has been handed over, and this place holds no
        // more of it.
        if (nullptr != held) {
            held->Release();
        }
    }
    else if (nullptr != made) {
        // Nothing was changed, so nothing was taken out of this place: what
        // was held for the change is let go of again.
        made->Release();
    }

    if (nullptr != succeeded) {
        *succeeded = changed;
    }
    return NOERROR;
}


/**
 * java's toString: String.valueOf(get()) - the object's own text, and "null"
 * when this place holds nothing.
 */
ECode AtomicReference::ToString(
    /* [out] */ String& desc)
{
    AutoPtr<IInterface> value;
    FAIL_RETURN(Get(value));
    desc = Object::ToString(value.Get());
    return NOERROR;
}

}
}
}
}
