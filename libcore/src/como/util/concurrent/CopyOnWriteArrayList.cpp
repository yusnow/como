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

#include "como/util/concurrent/CopyOnWriteArrayList.h"

#include "como.core.IComparable.h"

namespace como {
namespace util {
namespace concurrent {

using como::core::IComparable;

//=========================================================================
// The walk over a copy
//=========================================================================

/**
 * The walk over what the list held when the walk was asked for. It holds
 * that copy itself, so the walk goes on being answerable however often the
 * list is changed afterwards.
 */
class Itr
    : public LightRefBase
    , public IIterator
{
public:
    Itr(
        /* [in] */ std::vector<AutoPtr<IInterface>>* snapshot)
        : mSnapshot(snapshot)
        , mAt(0)
    {}

    ~Itr();

    COMO_INTERFACE_DECL();

    ECode HasNext(
        /* [out] */ Boolean& result) override;

    ECode Next(
        /* [out] */ AutoPtr<IInterface>& object) override;

    ECode Remove() override;

private:
    std::vector<AutoPtr<IInterface>>* mSnapshot;
    Integer mAt;
};

COMO_INTERFACE_IMPL_LIGHT_1(Itr, LightRefBase, IIterator);

Itr::~Itr()
{
    delete mSnapshot;
    mSnapshot = nullptr;
}

ECode Itr::HasNext(
    /* [out] */ Boolean& result)
{
    result = (mAt < (Integer)mSnapshot->size());
    return NOERROR;
}

ECode Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    if (mAt >= (Integer)mSnapshot->size()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    object = (*mSnapshot)[mAt];
    mAt++;
    return NOERROR;
}

ECode Itr::Remove()
{
    // There is nothing for it to remove from: the walk is over a copy, and
    // changing the list would not change what this walk hands out.
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

//=========================================================================
// CopyOnWriteArrayList
//=========================================================================

COMO_INTERFACE_IMPL_1(CopyOnWriteArrayList, SyncObject, ICopyOnWriteArrayList);

Boolean CopyOnWriteArrayList::SameThing(
    /* [in] */ IInterface* one,
    /* [in] */ IInterface* other)
{
    if (one == other) {
        return true;
    }
    if (nullptr == one || nullptr == other) {
        return false;
    }
    IInterface* thisOne = one->Probe(IID_IInterface);
    IInterface* thatOne = other->Probe(IID_IInterface);
    if (nullptr != thisOne && nullptr != thatOne && thisOne == thatOne) {
        return true;
    }

    // Two things that can be ordered against each other are the same thing
    // when neither comes first, which is how two boxes holding the same
    // number are one thing and not two. Two that cannot be ordered are the
    // same thing only when they are the same object.
    AutoPtr<IComparable> asked = IComparable::Probe(one);
    if (nullptr != asked) {
        Integer order = -1;
        if (SUCCEEDED(asked->CompareTo(other, order))) {
            return 0 == order;
        }
    }
    return one == other;
}

ECode CopyOnWriteArrayList::Walk(
    /* [in] */ ICollection* c,
    /* [out] */ std::vector<AutoPtr<IInterface>>& things)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<IIterator> it;
    FAIL_RETURN(c->GetIterator(it));
    if (nullptr == it) {
        return NOERROR;
    }

    Boolean has = false;
    while (SUCCEEDED(it->HasNext(has)) && has) {
        AutoPtr<IInterface> thing;
        FAIL_RETURN(it->Next(thing));
        things.push_back(thing);
    }
    return NOERROR;
}

CopyOnWriteArrayList::~CopyOnWriteArrayList()
{
    // The list that is being held is let go of, and with it every hold it was
    // keeping of what is in it: what a copy still hands out to a walk that is
    // still going is another list's to give back, not this one's.
    delete mHeld;
    mHeld = nullptr;
}

std::vector<AutoPtr<IInterface>>* CopyOnWriteArrayList::TakeTheCopy(
    /* [in] */ std::vector<AutoPtr<IInterface>>* copy)
{
    // The lock is held by the caller: copying the list and handing over the
    // copy have to be one step, or two threads changing it at once each hand
    // over a copy of the same old list and one of the changes is lost.
    std::vector<AutoPtr<IInterface>>* held = mHeld;
    mHeld = copy;
    return held;
}

ECode CopyOnWriteArrayList::Constructor()
{
    mHeld = new std::vector<AutoPtr<IInterface>>();
    if (nullptr == mHeld) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

ECode CopyOnWriteArrayList::Constructor(
    /* [in] */ ICollection* c)
{
    mHeld = new std::vector<AutoPtr<IInterface>>();
    if (nullptr == mHeld) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    std::vector<AutoPtr<IInterface>> things;
    ECode ec = Walk(c, things);
    if (FAILED(ec)) {
        return ec;
    }
    *mHeld = things;
    return NOERROR;
}

ECode CopyOnWriteArrayList::Add(
    /* [in] */ IInterface* e)
{
    std::vector<AutoPtr<IInterface>>* copy = nullptr;
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        copy = new std::vector<AutoPtr<IInterface>>(*mHeld);
        if (nullptr == copy) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        copy->push_back(e);
        gone = TakeTheCopy(copy);
    }
    delete gone;
    return NOERROR;
}

ECode CopyOnWriteArrayList::Add(
    /* [in] */ Integer index,
    /* [in] */ IInterface* e)
{
    std::vector<AutoPtr<IInterface>>* copy = nullptr;
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        Integer size = (Integer)mHeld->size();
        if (index < 0 || index > size) {
            return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        copy = new std::vector<AutoPtr<IInterface>>(*mHeld);
        if (nullptr == copy) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        copy->insert(copy->begin() + index, e);
        gone = TakeTheCopy(copy);
    }
    delete gone;
    return NOERROR;
}

ECode CopyOnWriteArrayList::AddIfAbsent(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* added)
{
    Boolean put = false;
    std::vector<AutoPtr<IInterface>>* copy = nullptr;
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        Integer at = -1;
        for (Integer i = 0; i < (Integer)mHeld->size(); i++) {
            if (SameThing((*mHeld)[i], e)) {
                at = i;
                break;
            }
        }
        if (at >= 0) {
            if (nullptr != added) {
                *added = false;
            }
            return NOERROR;
        }
        copy = new std::vector<AutoPtr<IInterface>>(*mHeld);
        if (nullptr == copy) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        copy->push_back(e);
        put = true;
        gone = TakeTheCopy(copy);
    }
    delete gone;
    if (nullptr != added) {
        *added = put;
    }
    return NOERROR;
}

ECode CopyOnWriteArrayList::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    std::vector<AutoPtr<IInterface>> things;
    FAIL_RETURN(Walk(c, things));
    if (things.empty()) {
        if (nullptr != changed) {
            *changed = false;
        }
        return NOERROR;
    }

    std::vector<AutoPtr<IInterface>>* copy = nullptr;
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        copy = new std::vector<AutoPtr<IInterface>>(*mHeld);
        if (nullptr == copy) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        for (AutoPtr<IInterface>& thing : things) {
            copy->push_back(thing);
        }
        gone = TakeTheCopy(copy);
    }
    delete gone;
    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode CopyOnWriteArrayList::AddAll(
    /* [in] */ Integer index,
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    std::vector<AutoPtr<IInterface>> things;
    FAIL_RETURN(Walk(c, things));

    std::vector<AutoPtr<IInterface>>* copy = nullptr;
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        // Where they are to go is asked before whether there are any of them,
        // which is what java does: a place that is past the end is refused even
        // when there is nothing to put there.
        Integer size = (Integer)mHeld->size();
        if (index < 0 || index > size) {
            return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        if (things.empty()) {
            if (nullptr != changed) {
                *changed = false;
            }
            return NOERROR;
        }
        copy = new std::vector<AutoPtr<IInterface>>(*mHeld);
        if (nullptr == copy) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        Integer at = index;
        for (AutoPtr<IInterface>& thing : things) {
            copy->insert(copy->begin() + at, thing);
            at++;
        }
        gone = TakeTheCopy(copy);
    }
    delete gone;
    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode CopyOnWriteArrayList::AddAllAbsent(
    /* [in] */ ICollection* c,
    /* [out] */ Integer* added)
{
    std::vector<AutoPtr<IInterface>> things;
    FAIL_RETURN(Walk(c, things));

    Integer put = 0;
    std::vector<AutoPtr<IInterface>>* copy = nullptr;
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        copy = new std::vector<AutoPtr<IInterface>>(*mHeld);
        if (nullptr == copy) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        for (AutoPtr<IInterface>& thing : things) {
            Boolean there = false;
            for (Integer i = 0; i < (Integer)copy->size(); i++) {
                if (SameThing((*copy)[i], thing)) {
                    there = true;
                    break;
                }
            }
            if (!there) {
                copy->push_back(thing);
                put++;
            }
        }
        // Handing the copy over is part of the same step as making it: two
        // threads that each read the list and each hand over a copy would
        // count the same element as put in twice, and one of the two batches
        // would be lost.
        if (0 == put) {
            delete copy;
            copy = nullptr;
        }
        else {
            gone = TakeTheCopy(copy);
        }
    }
    delete gone;
    if (nullptr != added) {
        *added = put;
    }
    return NOERROR;
}

ECode CopyOnWriteArrayList::Get(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& e)
{
    std::vector<AutoPtr<IInterface>>* held = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        held = mHeld;
        // The list that is held now is held for as long as this call needs
        // it: nobody hands it back while it is being asked.
        if (nullptr != held) {
            if (index < 0 || index >= (Integer)held->size()) {
                return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
            }
            e = (*held)[index];
        }
    }
    return NOERROR;
}

ECode CopyOnWriteArrayList::Set(
    /* [in] */ Integer index,
    /* [in] */ IInterface* e,
    /* [out] */ AutoPtr<IInterface>& prev)
{
    std::vector<AutoPtr<IInterface>>* copy = nullptr;
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        if (index < 0 || index >= (Integer)mHeld->size()) {
            return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        copy = new std::vector<AutoPtr<IInterface>>(*mHeld);
        if (nullptr == copy) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        prev = (*copy)[index];
        (*copy)[index] = e;
        gone = TakeTheCopy(copy);
    }
    delete gone;
    return NOERROR;
}

ECode CopyOnWriteArrayList::Remove(
    /* [in] */ IInterface* o,
    /* [out] */ Boolean* removed)
{
    std::vector<AutoPtr<IInterface>>* copy = nullptr;
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        Integer at = -1;
        for (Integer i = 0; i < (Integer)mHeld->size(); i++) {
            if (SameThing((*mHeld)[i], o)) {
                at = i;
                break;
            }
        }
        if (at < 0) {
            if (nullptr != removed) {
                *removed = false;
            }
            return NOERROR;
        }
        copy = new std::vector<AutoPtr<IInterface>>(*mHeld);
        if (nullptr == copy) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        copy->erase(copy->begin() + at);
        gone = TakeTheCopy(copy);
    }
    delete gone;
    if (nullptr != removed) {
        *removed = true;
    }
    return NOERROR;
}

ECode CopyOnWriteArrayList::RemoveAt(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& prev)
{
    std::vector<AutoPtr<IInterface>>* copy = nullptr;
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        if (index < 0 || index >= (Integer)mHeld->size()) {
            return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
        }
        copy = new std::vector<AutoPtr<IInterface>>(*mHeld);
        if (nullptr == copy) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        prev = (*copy)[index];
        copy->erase(copy->begin() + index);
        gone = TakeTheCopy(copy);
    }
    delete gone;
    return NOERROR;
}

ECode CopyOnWriteArrayList::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    std::vector<AutoPtr<IInterface>> things;
    FAIL_RETURN(Walk(c, things));

    std::vector<AutoPtr<IInterface>>* copy = nullptr;
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        copy = new std::vector<AutoPtr<IInterface>>();
        if (nullptr == copy) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        for (AutoPtr<IInterface>& held : *mHeld) {
            Boolean oneOfThem = false;
            for (AutoPtr<IInterface>& thing : things) {
                if (SameThing(held, thing)) {
                    oneOfThem = true;
                    break;
                }
            }
            if (!oneOfThem) {
                copy->push_back(held);
            }
        }
        if (copy->size() == mHeld->size()) {
            delete copy;
            if (nullptr != changed) {
                *changed = false;
            }
            return NOERROR;
        }
        gone = TakeTheCopy(copy);
    }
    delete gone;
    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode CopyOnWriteArrayList::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    std::vector<AutoPtr<IInterface>> things;
    FAIL_RETURN(Walk(c, things));

    std::vector<AutoPtr<IInterface>>* copy = nullptr;
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        copy = new std::vector<AutoPtr<IInterface>>();
        if (nullptr == copy) {
            return E_OUT_OF_MEMORY_ERROR;
        }
        for (AutoPtr<IInterface>& held : *mHeld) {
            Boolean oneOfThem = false;
            for (AutoPtr<IInterface>& thing : things) {
                if (SameThing(held, thing)) {
                    oneOfThem = true;
                    break;
                }
            }
            if (oneOfThem) {
                copy->push_back(held);
            }
        }
        if (copy->size() == mHeld->size()) {
            delete copy;
            if (nullptr != changed) {
                *changed = false;
            }
            return NOERROR;
        }
        gone = TakeTheCopy(copy);
    }
    delete gone;
    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode CopyOnWriteArrayList::Clear()
{
    std::vector<AutoPtr<IInterface>>* copy =
            new std::vector<AutoPtr<IInterface>>();
    if (nullptr == copy) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    std::vector<AutoPtr<IInterface>>* gone = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        gone = TakeTheCopy(copy);
    }
    delete gone;
    return NOERROR;
}

ECode CopyOnWriteArrayList::Contains(
    /* [in] */ IInterface* o,
    /* [out] */ Boolean& contains)
{
    Integer at = -1;
    FAIL_RETURN(IndexOf(o, at));
    contains = (at >= 0);
    return NOERROR;
}

ECode CopyOnWriteArrayList::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& contains)
{
    std::vector<AutoPtr<IInterface>> things;
    ECode ec = Walk(c, things);
    if (FAILED(ec)) {
        return ec;
    }

    std::lock_guard<std::mutex> guard(mMutex);
    for (AutoPtr<IInterface>& thing : things) {
        Boolean there = false;
        for (AutoPtr<IInterface>& held : *mHeld) {
            if (SameThing(held, thing)) {
                there = true;
                break;
            }
        }
        if (!there) {
            contains = false;
            return NOERROR;
        }
    }
    contains = true;
    return NOERROR;
}

ECode CopyOnWriteArrayList::IndexOf(
    /* [in] */ IInterface* o,
    /* [out] */ Integer& index)
{
    std::lock_guard<std::mutex> guard(mMutex);
    for (Integer i = 0; i < (Integer)mHeld->size(); i++) {
        if (SameThing((*mHeld)[i], o)) {
            index = i;
            return NOERROR;
        }
    }
    index = -1;
    return NOERROR;
}

ECode CopyOnWriteArrayList::LastIndexOf(
    /* [in] */ IInterface* o,
    /* [out] */ Integer& index)
{
    std::lock_guard<std::mutex> guard(mMutex);
    for (Integer i = (Integer)mHeld->size() - 1; i >= 0; i--) {
        if (SameThing((*mHeld)[i], o)) {
            index = i;
            return NOERROR;
        }
    }
    index = -1;
    return NOERROR;
}

ECode CopyOnWriteArrayList::GetSize(
    /* [out] */ Integer& size)
{
    std::lock_guard<std::mutex> guard(mMutex);
    size = (Integer)mHeld->size();
    return NOERROR;
}

ECode CopyOnWriteArrayList::IsEmpty(
    /* [out] */ Boolean& empty)
{
    std::lock_guard<std::mutex> guard(mMutex);
    empty = mHeld->empty();
    return NOERROR;
}

ECode CopyOnWriteArrayList::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    std::vector<AutoPtr<IInterface>>* snapshot = nullptr;
    {
        std::lock_guard<std::mutex> guard(mMutex);
        snapshot = new std::vector<AutoPtr<IInterface>>(*mHeld);
    }
    if (nullptr == snapshot) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    AutoPtr<Itr> made = new Itr(snapshot);
    it = made;
    return NOERROR;
}

}
}
}
