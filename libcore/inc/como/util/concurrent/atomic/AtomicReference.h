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

#ifndef COMO_UTIL_CONCURRENT_ATOMIC_ATOMICREFERENCE_H_
#define COMO_UTIL_CONCURRENT_ATOMIC_ATOMICREFERENCE_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.atomic.IAtomicReference.h"
#include <mutex>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

/**
 * A place for one object that more than one thread may change without
 * meeting, the counterpart of java.util.concurrent.atomic.AtomicReference.
 *
 * What it holds is a counted hold on the object: putting an object in adds
 * one to its count, and what was in there before is let go of, so an object
 * handed in stays answerable while this place holds it, and what Get answers
 * stays answerable after this place has been made to hold something else.
 *
 * How it is kept is where this cannot be what java's is: java has no one to
 * hand the object back to, so it can answer an object to one thread while
 * another takes it away, and nothing is lost either way. Here the object is
 * counted, and a caller asking for it has to be given a hold of its own
 * before anybody can hand the last one back - which cannot be done safely
 * without a lock. So the reading and the changing are one step as far as
 * anybody asking can tell, which is what the class is for, but they are one
 * step by way of a lock and not by way of a single instruction. A caller
 * that asks for the same thing many times over wants an object of its own,
 * not this one.
 *
 * What is asked of the object put in is only that it is an object: it is
 * asked which one it is, so that what is answered later can be told to be
 * the same object - an object can be handed in by any of the faces it has.
 */
class COM_PUBLIC AtomicReference
    : public SyncObject
    , public IAtomicReference
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ IInterface* initialValue);

    ~AtomicReference();

    ECode Get(
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode Set(
        /* [in] */ IInterface* newValue) override;

    ECode GetAndSet(
        /* [in] */ IInterface* newValue,
        /* [out] */ AutoPtr<IInterface>& value) override;

    ECode CompareAndSet(
        /* [in] */ IInterface* expect,
        /* [in] */ IInterface* update,
        /* [out] */ Boolean* succeeded = nullptr) override;

    ECode WeakCompareAndSet(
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
     * Which object a face of one is: what this place holds and what it is
     * asked whether it holds have to be the same thing, and an object handed
     * in by one of its faces is the same object as the one answered for it.
     */
    static IInterface* WhichOne(
        /* [in] */ IInterface* object);

private:
    std::mutex mMutex;

    /**
     * What this place holds. It is read and changed only with the lock held:
     * what it points at is counted, and the count is what makes a caller's
     * hold of it safe.
     */
    IInterface* mHeld;
};

}
}
}
}

#endif  // COMO_UTIL_CONCURRENT_ATOMIC_ATOMICREFERENCE_H_
