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

#include "coredef.h"
#include "como/util/concurrent/Helpers.h"
#include "como/util/concurrent/ConcurrentLinkedDeque.h"
#include "como.util.IIterator.h"

using como::io::IID_ISerializable;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_3(ConcurrentLinkedDeque, AbstractCollection, IConcurrentLinkedDeque, IDeque, ISerializable);

ECode ConcurrentLinkedDeque::Constructor()
{
    return NOERROR;
}

ECode ConcurrentLinkedDeque::Constructor(
    /* [in] */ ICollection* c)
{
    /**
     * Nothing to gather the things out of is refused: java/util/concurrent/
     * ConcurrentLinkedDeque.java answers a NullPointerException there, and
     * walking a gathering that is not there would read through nothing at
     * all.
     */
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    return AddAll(c);
}

//---- The chain ---------------------------------------------------------

void ConcurrentLinkedDeque::LinkFirst(
    /* [in] */ IInterface* e)
{
    AutoPtr<Node> newNode = new Node(e);
    newNode->mNext = mHead;
    if (nullptr != mHead) {
        mHead->mPrev = newNode;
    } else {
        mTail = newNode;
    }
    mHead = newNode;
}

void ConcurrentLinkedDeque::LinkLast(
    /* [in] */ IInterface* e)
{
    AutoPtr<Node> newNode = new Node(e);
    newNode->mPrev = mTail;
    if (nullptr != mTail) {
        mTail->mNext = newNode;
    } else {
        mHead = newNode;
    }
    mTail = newNode;
}

AutoPtr<IInterface> ConcurrentLinkedDeque::UnlinkFirst()
{
    AutoPtr<Node> first = mHead;
    if (nullptr == first) {
        return nullptr;
    }

    AutoPtr<IInterface> item = std::move(first->mItem);
    AutoPtr<Node> next = std::move(first->mNext);
    if (nullptr != next) {
        next->mPrev = nullptr;
    } else {
        mTail = nullptr;
    }
    mHead = next;
    first->mPrev = nullptr;
    return item;
}

AutoPtr<IInterface> ConcurrentLinkedDeque::UnlinkLast()
{
    AutoPtr<Node> last = mTail;
    if (nullptr == last) {
        return nullptr;
    }

    AutoPtr<IInterface> item = std::move(last->mItem);
    Node* prev = last->mPrev;
    if (nullptr != prev) {
        prev->mNext = nullptr;
    } else {
        mHead = nullptr;
    }
    mTail = prev;
    last->mPrev = nullptr;
    return item;
}

Boolean ConcurrentLinkedDeque::Unlink(
    /* [in] */ Node* x)
{
    if (nullptr == x) {
        return false;
    }

    AutoPtr<Node> held = x;
    AutoPtr<Node> next = std::move(x->mNext);
    Node* prev = x->mPrev;

    if (nullptr == prev) {
        if (nullptr != next) {
            next->mPrev = nullptr;
        } else {
            mTail = nullptr;
        }
        mHead = next;
    } else if (nullptr == next) {
        prev->mNext = nullptr;
        mTail = prev;
    } else {
        prev->mNext = next;
        next->mPrev = prev;
    }

    held->mItem = nullptr;
    held->mPrev = nullptr;
    return true;
}

void ConcurrentLinkedDeque::Snapshot(
    /* [out] */ std::vector<AutoPtr<IInterface>>& things,
    /* [in] */ Boolean fromTheTail)
{
    std::lock_guard<std::mutex> guard(mMutex);

    if (fromTheTail) {
        for (Node* p = mTail; nullptr != p; p = p->mPrev) {
            things.push_back(p->mItem);
        }
    } else {
        for (Node* p = mHead; nullptr != p; p = p->mNext) {
            things.push_back(p->mItem);
        }
    }
}

//---- The two ends ------------------------------------------------------

ECode ConcurrentLinkedDeque::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return OfferLast(obj, changed);
}

ECode ConcurrentLinkedDeque::AddFirst(
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    std::lock_guard<std::mutex> guard(mMutex);
    LinkFirst(obj);
    return NOERROR;
}

ECode ConcurrentLinkedDeque::AddLast(
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    std::lock_guard<std::mutex> guard(mMutex);
    LinkLast(obj);
    return NOERROR;
}

ECode ConcurrentLinkedDeque::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    return OfferLast(e, changed);
}

ECode ConcurrentLinkedDeque::OfferFirst(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    std::lock_guard<std::mutex> guard(mMutex);
    LinkFirst(e);
    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode ConcurrentLinkedDeque::OfferLast(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    std::lock_guard<std::mutex> guard(mMutex);
    LinkLast(e);
    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode ConcurrentLinkedDeque::Push(
    /* [in] */ IInterface* e)
{
    return AddFirst(e);
}

ECode ConcurrentLinkedDeque::Element(
    /* [out] */ AutoPtr<IInterface>& e)
{
    return GetFirst(e);
}

ECode ConcurrentLinkedDeque::GetFirst(
    /* [out] */ AutoPtr<IInterface>& e)
{
    std::lock_guard<std::mutex> guard(mMutex);

    if (nullptr == mHead) {
        e = nullptr;
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    e = mHead->mItem;
    return NOERROR;
}

ECode ConcurrentLinkedDeque::GetLast(
    /* [out] */ AutoPtr<IInterface>& e)
{
    std::lock_guard<std::mutex> guard(mMutex);

    if (nullptr == mTail) {
        e = nullptr;
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    e = mTail->mItem;
    return NOERROR;
}

ECode ConcurrentLinkedDeque::Peek(
    /* [out] */ AutoPtr<IInterface>& e)
{
    return PeekFirst(e);
}

ECode ConcurrentLinkedDeque::PeekFirst(
    /* [out] */ AutoPtr<IInterface>& e)
{
    std::lock_guard<std::mutex> guard(mMutex);

    e = (nullptr != mHead) ? mHead->mItem : nullptr;
    return NOERROR;
}

ECode ConcurrentLinkedDeque::PeekLast(
    /* [out] */ AutoPtr<IInterface>& e)
{
    std::lock_guard<std::mutex> guard(mMutex);

    e = (nullptr != mTail) ? mTail->mItem : nullptr;
    return NOERROR;
}

ECode ConcurrentLinkedDeque::Poll(
    /* [out] */ AutoPtr<IInterface>& e)
{
    return PollFirst(e);
}

ECode ConcurrentLinkedDeque::PollFirst(
    /* [out] */ AutoPtr<IInterface>& e)
{
    std::lock_guard<std::mutex> guard(mMutex);

    e = UnlinkFirst();
    return NOERROR;
}

ECode ConcurrentLinkedDeque::PollLast(
    /* [out] */ AutoPtr<IInterface>& e)
{
    std::lock_guard<std::mutex> guard(mMutex);

    e = UnlinkLast();
    return NOERROR;
}

ECode ConcurrentLinkedDeque::Pop(
    /* [out] */ AutoPtr<IInterface>& e)
{
    std::lock_guard<std::mutex> guard(mMutex);

    if (nullptr == mHead) {
        e = nullptr;
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    e = UnlinkFirst();
    return NOERROR;
}

ECode ConcurrentLinkedDeque::Remove(
    /* [out] */ IInterface** e)
{
    return RemoveFirst(e);
}

ECode ConcurrentLinkedDeque::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return RemoveFirstOccurrence(obj, changed);
}

ECode ConcurrentLinkedDeque::RemoveFirst(
    /* [out] */ IInterface** e)
{
    std::lock_guard<std::mutex> guard(mMutex);

    if (nullptr == mHead) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    AutoPtr<IInterface> item = UnlinkFirst();
    if (nullptr != e) {
        item.MoveTo(e);
    }
    return NOERROR;
}

ECode ConcurrentLinkedDeque::RemoveFirstOccurrence(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    std::lock_guard<std::mutex> guard(mMutex);

    for (Node* p = mHead; nullptr != p; p = p->mNext) {
        if (Object::Equals(e, p->mItem)) {
            Unlink(p);
            if (nullptr != changed) {
                *changed = true;
            }
            return NOERROR;
        }
    }

    if (nullptr != changed) {
        *changed = false;
    }
    return NOERROR;
}

ECode ConcurrentLinkedDeque::RemoveLast(
    /* [out] */ IInterface** e)
{
    std::lock_guard<std::mutex> guard(mMutex);

    if (nullptr == mTail) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    AutoPtr<IInterface> item = UnlinkLast();
    if (nullptr != e) {
        item.MoveTo(e);
    }
    return NOERROR;
}

ECode ConcurrentLinkedDeque::RemoveLastOccurrence(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    std::lock_guard<std::mutex> guard(mMutex);

    for (Node* p = mTail; nullptr != p; p = p->mPrev) {
        if (Object::Equals(e, p->mItem)) {
            Unlink(p);
            if (nullptr != changed) {
                *changed = true;
            }
            return NOERROR;
        }
    }

    if (nullptr != changed) {
        *changed = false;
    }
    return NOERROR;
}

//---- What it holds -----------------------------------------------------

ECode ConcurrentLinkedDeque::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    if (c == (ICollection*)this) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    Boolean modified = false;
    FOR_EACH(IInterface*, e, , c)
    {
        if (nullptr == e) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        std::lock_guard<std::mutex> guard(mMutex);
        LinkLast(e);
        modified = true;
    }
    END_FOR_EACH();

    if (nullptr != changed) {
        *changed = modified;
    }
    return NOERROR;
}

ECode ConcurrentLinkedDeque::Clear()
{
    std::lock_guard<std::mutex> guard(mMutex);

    /**
     * The chain is taken apart here rather than let go of at the head: a
     * chain long enough would then be let go of by a place letting go of a
     * place letting go of a place, one for every element of it.
     */
    for (AutoPtr<Node> x = std::move(mHead); nullptr != x;) {
        AutoPtr<Node> next = std::move(x->mNext);
        x->mItem = nullptr;
        x->mPrev = nullptr;
        x = std::move(next);
    }
    mHead = nullptr;
    mTail = nullptr;
    return NOERROR;
}

ECode ConcurrentLinkedDeque::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    /**
     * A null handle is not in it and asking is not an error: nothing that a
     * deque never lets be put into it is ever in it.
     */
    if (nullptr == obj) {
        result = false;
        return NOERROR;
    }

    std::lock_guard<std::mutex> guard(mMutex);

    for (Node* p = mHead; nullptr != p; p = p->mNext) {
        if (Object::Equals(obj, p->mItem)) {
            result = true;
            return NOERROR;
        }
    }
    result = false;
    return NOERROR;
}

ECode ConcurrentLinkedDeque::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return AbstractCollection::ContainsAll(c, result);
}

ECode ConcurrentLinkedDeque::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return AbstractCollection::Equals(obj, result);
}

ECode ConcurrentLinkedDeque::GetHashCode(
    /* [out] */ Long& hash)
{
    return AbstractCollection::GetHashCode(hash);
}

ECode ConcurrentLinkedDeque::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    std::vector<AutoPtr<IInterface>> things;
    Snapshot(things, false);

    it = new Itr(this, things);
    if (nullptr == it) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

ECode ConcurrentLinkedDeque::GetDescendingIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    std::vector<AutoPtr<IInterface>> things;
    Snapshot(things, true);

    it = new Itr(this, things);
    if (nullptr == it) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

ECode ConcurrentLinkedDeque::GetSize(
    /* [out] */ Integer& size)
{
    std::lock_guard<std::mutex> guard(mMutex);

    Integer count = 0;
    for (Node* p = mHead; nullptr != p; p = p->mNext) {
        count++;
    }
    size = count;
    return NOERROR;
}

ECode ConcurrentLinkedDeque::IsEmpty(
    /* [out] */ Boolean& empty)
{
    std::lock_guard<std::mutex> guard(mMutex);

    empty = (nullptr == mHead);
    return NOERROR;
}

ECode ConcurrentLinkedDeque::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::RemoveAll(c, changed);
}

ECode ConcurrentLinkedDeque::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::RetainAll(c, changed);
}

ECode ConcurrentLinkedDeque::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    std::vector<AutoPtr<IInterface>> things;
    Snapshot(things, false);

    Array<IInterface*> a((Integer)things.size());
    for (Integer i = 0; i < (Integer)things.size(); i++) {
        a.Set(i, things[i]);
    }

    *objs = new Array<IInterface*>(a);
    return NOERROR;
}

ECode ConcurrentLinkedDeque::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    std::vector<AutoPtr<IInterface>> things;
    Snapshot(things, false);

    Array<IInterface*> a((Integer)things.size());
    for (Integer i = 0; i < (Integer)things.size(); i++) {
        a.Set(i, things[i]->Probe(iid));
    }

    *objs = new Array<IInterface*>(a);
    return NOERROR;
}

ECode ConcurrentLinkedDeque::ToString(
    /* [out] */ String& desc)
{
    std::lock_guard<std::mutex> guard(mMutex);

    Integer size = 0;
    for (Node* p = mHead; nullptr != p; p = p->mNext) {
        size++;
    }

    if (0 == size) {
        desc = "[]";
        return NOERROR;
    }

    Array<String> a(size);

    if (a.IsNull()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Integer charLength = 0;
    Integer at = 0;
    for (Node* p = mHead; nullptr != p; p = p->mNext) {
        String s = Object::ToString(p->mItem);
        a.Set(at++, s);
        charLength += s.GetLength();
    }

    desc = Helpers::ToString(a, size, charLength);
    return NOERROR;
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(ConcurrentLinkedDeque::Itr, LightRefBase, IIterator);

ECode ConcurrentLinkedDeque::Itr::HasNext(
    /* [out] */ Boolean& result)
{
    result = (mAt < (Integer)mThings.size());
    return NOERROR;
}

ECode ConcurrentLinkedDeque::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    if (mAt >= (Integer)mThings.size()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mLastHandedOut = mThings[mAt];
    object = mThings[mAt];
    mAt++;
    return NOERROR;
}

ECode ConcurrentLinkedDeque::Itr::Remove()
{
    /**
     * There is nothing to take out before the walk has handed anything out;
     * java answers an IllegalStateException there, and taking out what was
     * handed out twice is answered the same way.
     */
    if (nullptr == mLastHandedOut) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }

    Boolean changed = false;
    ECode ec = mOwner->Remove(mLastHandedOut, &changed);
    mLastHandedOut = nullptr;
    return ec;
}

}
}
}
