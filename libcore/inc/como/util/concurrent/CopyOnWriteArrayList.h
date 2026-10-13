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

#ifndef COMO_UTIL_CONCURRENT_COPYONWRITEARRAYLIST_H_
#define COMO_UTIL_CONCURRENT_COPYONWRITEARRAYLIST_H_

#include "como/core/SyncObject.h"
#include "como.util.ICollection.h"
#include "como.util.IIterator.h"
#include "como.util.concurrent.ICopyOnWriteArrayList.h"
#include <mutex>
#include <vector>

using como::core::SyncObject;
using como::util::ICollection;
using como::util::IIterator;

namespace como {
namespace util {
namespace concurrent {

/**
 * A list that is walked far more often than it is changed, the counterpart
 * of java.util.concurrent.CopyOnWriteArrayList.
 *
 * Every change is made on a copy: the whole list is copied, the change is
 * made on the copy, and the copy takes the place of the old one. Asking for
 * what is in it needs no lock at all - it is answered from one list that is
 * never changed again - and it never sees a half-made change. Changing it
 * costs a copy of everything it holds, which is why it is for a list that is
 * read many times for every time it is changed.
 *
 * A walk over it is a walk over the copy that was there when the walk was
 * asked for: what is put in or taken out afterwards is neither seen by that
 * walk nor able to disturb it. The iterator of such a walk cannot change the
 * list, there being nothing for it to remove from.
 *
 * Two things in it are the same thing when they are the same object: what
 * asks that is the object's own answering of IInterface, which is what the
 * boxes of the runtime answer as well, so a box holding 1 and another box
 * holding 1 are two things, not one.
 */
class COM_PUBLIC CopyOnWriteArrayList
    : public SyncObject
    , public ICopyOnWriteArrayList
{
public:
    COMO_INTERFACE_DECL();

    ~CopyOnWriteArrayList();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ ICollection* c);

    ECode Add(
        /* [in] */ IInterface* e) override;

    ECode Add(
        /* [in] */ Integer index,
        /* [in] */ IInterface* e) override;

    ECode AddIfAbsent(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* added = nullptr) override;

    ECode AddAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode AddAll(
        /* [in] */ Integer index,
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode AddAllAbsent(
        /* [in] */ ICollection* c,
        /* [out] */ Integer* added = nullptr) override;

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode Set(
        /* [in] */ Integer index,
        /* [in] */ IInterface* e,
        /* [out] */ AutoPtr<IInterface>& prev) override;

    ECode Remove(
        /* [in] */ IInterface* o,
        /* [out] */ Boolean* removed = nullptr) override;

    ECode RemoveAt(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& prev) override;

    ECode RemoveAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode RetainAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Clear() override;

    ECode Contains(
        /* [in] */ IInterface* o,
        /* [out] */ Boolean& contains) override;

    ECode ContainsAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean& contains) override;

    ECode IndexOf(
        /* [in] */ IInterface* o,
        /* [out] */ Integer& index) override;

    ECode LastIndexOf(
        /* [in] */ IInterface* o,
        /* [out] */ Integer& index) override;

    ECode GetSize(
        /* [out] */ Integer& size) override;

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override;

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

private:
    /**
     * Whether the two are the same thing, which they are when they are the
     * same object: an object can be handed in by any of the faces it has, so
     * each is asked which one it is before the two are compared.
     */
    static Boolean SameThing(
        /* [in] */ IInterface* one,
        /* [in] */ IInterface* other);

    /**
     * Walks what c holds and hands each thing to somebody.
     */
    static ECode Walk(
        /* [in] */ ICollection* c,
        /* [out] */ std::vector<AutoPtr<IInterface>>& things);

    /**
     * Hands back the list now held, and takes the copy that has been changed,
     * which is how every change ends: what was held before is let go of once
     * nobody is asking it any more.
     */
    std::vector<AutoPtr<IInterface>>* TakeTheCopy(
        /* [in] */ std::vector<AutoPtr<IInterface>>* copy);

private:
    /**
     * The lock every change is made under, so that two changes cannot make
     * two copies and lose one of them. Asking is not made under it.
     */
    std::mutex mMutex;

    /**
     * The list as it is now. It is never changed: a change makes a new one
     * and hands it over, and this is let go of when nobody is holding it any
     * more.
     */
    std::vector<AutoPtr<IInterface>>* mHeld;
};

}
}
}

#endif  // COMO_UTIL_CONCURRENT_COPYONWRITEARRAYLIST_H_
