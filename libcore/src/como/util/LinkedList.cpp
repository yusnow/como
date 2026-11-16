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

#include "como/util/LinkedList.h"
#include <comolog.h>

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::ICloneable;
using como::core::IID_ICloneable;
using como::io::IID_ISerializable;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_5(LinkedList, AbstractSequentialList, ILinkedList, IDeque, IQueue, ICloneable,
                      ISerializable);

ECode LinkedList::Constructor()
{
    return AbstractSequentialList::Constructor();
}

ECode LinkedList::Constructor(
    /* [in] */ ICollection* c)
{
    Constructor();
    return AddAll(c);
}

void LinkedList::LinkFirst(
    /* [in] */ IInterface* e)
{
    AutoPtr<Node> f = mFirst;
    AutoPtr<Node> newNode = new Node(nullptr, e, f);
    if (nullptr == newNode)
        return;

    mFirst = std::move(newNode);
    if (nullptr == f) {
        mLast = mFirst;
    } else {
        f->mPrev = mFirst;
    }
    mSize++;
    mModCount++;
}

void LinkedList::LinkLast(
    /* [in] */ IInterface* e)
{
    AutoPtr<Node> l = mLast;
    AutoPtr<Node> newNode = new Node(l, e, nullptr);
    if (nullptr == newNode)
        return;

    mLast = std::move(newNode);
    if (nullptr == l) {
        mFirst = mLast;
    } else {
        l->mNext = mLast;
    }
    mSize++;
    mModCount++;
}

void LinkedList::LinkBefore(
    /* [in] */ IInterface* e,
    /* [in] */ Node* succ)
{
    AutoPtr<Node> pred = succ->mPrev;
    AutoPtr<Node> newNode = new Node(pred, e, succ);
    if (nullptr == newNode)
        return;

    succ->mPrev = newNode;
    if (nullptr == pred) {
        mFirst = std::move(newNode);
    } else {
        pred->mNext = std::move(newNode);
    }
    mSize++;
    mModCount++;
}

AutoPtr<IInterface> LinkedList::UnlinkFirst(
    /* [in] */ Node* f)
{
    AutoPtr<IInterface> element = std::move(f->mItem);
    AutoPtr<Node> next = std::move(f->mNext);
    f->mItem = nullptr;
    f->mNext = nullptr;
    mFirst = std::move(next);
    if (nullptr == mFirst) {
        mLast = nullptr;
    } else {
        mFirst->mPrev = nullptr;
    }
    mSize--;
    mModCount++;
    return element;
}

AutoPtr<IInterface> LinkedList::UnlinkLast(
    /* [in] */ Node* l)
{
    AutoPtr<IInterface> element = std::move(l->mItem);
    AutoPtr<Node> prev = l->mPrev;
    l->mItem = nullptr;
    l->mPrev = nullptr;
    mLast = std::move(prev);
    if (nullptr == mLast) {
        mFirst = nullptr;
    } else {
        mLast->mNext = nullptr;
    }
    mSize--;
    mModCount++;
    return element;
}

AutoPtr<IInterface> LinkedList::Unlink(
    /* [in] */ Node* x)
{
    AutoPtr<IInterface> element = std::move(x->mItem);
    AutoPtr<Node> next = std::move(x->mNext);
    Node* prev = x->mPrev;

    if (nullptr == prev) {
        mFirst = next;
    } else {
        prev->mNext = next;
        x->mPrev = nullptr;
    }

    if (nullptr == next) {
        mLast = prev;
    } else {
        next->mPrev = prev;
        x->mNext = nullptr;
    }

    x->mItem = nullptr;
    mSize--;
    mModCount++;
    return element;
}

ECode LinkedList::GetFirst(
    /* [out] */ AutoPtr<IInterface>& e)
{
    if (nullptr == mFirst) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    e = mFirst->mItem;
    return NOERROR;
}

ECode LinkedList::GetLast(
    /* [out] */ AutoPtr<IInterface>& e)
{
    if (nullptr == mLast) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    e = mLast->mItem;
    return NOERROR;
}

ECode LinkedList::RemoveFirst(
    /* [out] */ IInterface** e)
{
    if (nullptr == mFirst) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    AutoPtr<IInterface> element = UnlinkFirst(mFirst);
    if (nullptr != e) {
        element.MoveTo(e);
    }
    return NOERROR;
}

ECode LinkedList::RemoveLast(
    /* [out] */ IInterface** e)
{
    if (nullptr == mLast) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    AutoPtr<IInterface> element = UnlinkLast(mLast);
    if (nullptr != e) {
        element.MoveTo(e);
    }
    return NOERROR;
}

ECode LinkedList::AddFirst(
    /* [in] */ IInterface* e)
{
    LinkFirst(e);
    return NOERROR;
}

ECode LinkedList::AddLast(
    /* [in] */ IInterface* e)
{
    LinkLast(e);
    return NOERROR;
}

ECode LinkedList::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    Integer idx;
    IndexOf(obj, idx);
    result = idx != -1;
    return NOERROR;
}

ECode LinkedList::GetSize(
    /* [out] */ Integer& size)
{
    size = mSize;
    return NOERROR;
}

ECode LinkedList::Add(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    LinkLast(e);
    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode LinkedList::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* result)
{
    if (nullptr == obj) {
        for (AutoPtr<Node> x = mFirst; nullptr != x; x = x->mNext) {
            if (nullptr == x->mItem) {
                Unlink(x);
                if (nullptr != result) {
                    *result = true;
                }
                return NOERROR;
            }
        }
    } else {
        for (AutoPtr<Node> x = mFirst; nullptr != x; x = x->mNext) {
            if (Object::Equals(obj, x->mItem)) {
                Unlink(x);
                if (nullptr != result) {
                    *result = true;
                }
                return NOERROR;
            }
        }
    }
    if (nullptr != result) {
        *result = false;
    }
    return NOERROR;
}

ECode LinkedList::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AddAll(mSize, c, changed);
}

ECode LinkedList::AddAll(
    /* [in] */ Integer index,
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* result)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    FAIL_RETURN(CheckPositionIndex(index));

    Array<IInterface*> a;
    Array<IInterface*>* aHeld = nullptr;
    FAIL_RETURN(c->ToArray(&aHeld));
    if (nullptr != aHeld) {
        a = *aHeld;
        delete aHeld;
    }
    Integer numNew = a.GetLength();
    if (numNew == 0) {
        if (nullptr != result) {
            *result = false;
        }
        return NOERROR;
    }

    AutoPtr<Node> pred, succ;
    if (index == mSize) {
        pred = mLast;
    } else {
        succ = GetNode(index);
        pred = succ->mPrev;
    }

    for (IInterface* o : a) {
        AutoPtr<Node> newNode = new Node(pred, o, nullptr);
        if (nullptr == newNode)
            return E_OUT_OF_MEMORY_ERROR;

        if (nullptr == pred) {
            mFirst = newNode;
        } else {
            pred->mNext = newNode;
        }
        pred = std::move(newNode);
    }

    if (nullptr == succ) {
        mLast = pred;
    } else {
        pred->mNext = succ;
        succ->mPrev = pred;
    }

    mSize += numNew;
    mModCount++;
    if (nullptr != result) {
        *result = true;
    }
    return NOERROR;
}

ECode LinkedList::Clear()
{
    for (AutoPtr<Node> x = mFirst; nullptr != x;) {
        AutoPtr<Node> next = std::move(x->mNext);
        x->mItem = nullptr;
        x->mNext = nullptr;
        x->mPrev = nullptr;
        x = std::move(next);
    }
    mFirst = nullptr;
    mLast = nullptr;
    mSize = 0;
    mModCount++;
    return NOERROR;
}

ECode LinkedList::Get(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IInterface>& obj)
{
    FAIL_RETURN(CheckElementIndex(index));
    obj = GetNode(index)->mItem;
    return NOERROR;
}

ECode LinkedList::Set(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj,
    /* [out] */ IInterface** prevObj)
{
    FAIL_RETURN(CheckElementIndex(index));

    AutoPtr<Node> x = GetNode(index);
    if (nullptr != prevObj) {
        x->mItem.MoveTo(prevObj);
    }
    x->mItem = obj;
    return NOERROR;
}

ECode LinkedList::Add(
    /* [in] */ Integer index,
    /* [in] */ IInterface* obj)
{
    FAIL_RETURN(CheckPositionIndex(index));

    if (index == mSize) {
        LinkLast(obj);
    } else {
        LinkBefore(obj, GetNode(index));
    }
    return NOERROR;
}

ECode LinkedList::Remove(
    /* [in] */ Integer index,
    /* [out] */ IInterface** obj)
{
    FAIL_RETURN(CheckElementIndex(index));
    AutoPtr<IInterface> element = Unlink(GetNode(index));
    if (nullptr != obj) {
        element.MoveTo(obj);
    }
    return NOERROR;
}

Boolean LinkedList::IsElementIndex(
    /* [in] */ Integer index)
{
    return index >= 0 && index < mSize;
}

Boolean LinkedList::IsPositionIndex(
    /* [in] */ Integer index)
{
    return index >= 0 && index <= mSize;
}

ECode LinkedList::CheckElementIndex(
    /* [in] */ Integer index)
{
    if (!IsElementIndex(index)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    return NOERROR;
}

ECode LinkedList::CheckPositionIndex(
    /* [in] */ Integer index)
{
    if (!IsPositionIndex(index)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
    return NOERROR;
}

AutoPtr<LinkedList::Node> LinkedList::GetNode(
    /* [in] */ Integer index)
{
    if (index < (mSize >> 1)) {
        AutoPtr<Node> x = mFirst;
        for (Integer i = 0; i < index; i++) {
            x = x->mNext;
        }
        return x;
    } else {
        AutoPtr<Node> x = mLast;
        for (Integer i = mSize - 1; i > index; i--) {
            x = x->mPrev;
        }
        return x;
    }
}

ECode LinkedList::IndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    Integer idx = 0;
    if (nullptr == obj) {
        for (AutoPtr<Node> x = mFirst; nullptr != x; x = x->mNext) {
            if (nullptr == x->mItem) {
                index = idx;
                return NOERROR;
            }
            idx++;
        }
    } else {
        for (AutoPtr<Node> x = mFirst; nullptr != x; x = x->mNext) {
            if (Object::Equals(obj, x->mItem)) {
                index = idx;
                return NOERROR;
            }
            idx++;
        }
    }
    index = -1;
    return NOERROR;
}

ECode LinkedList::LastIndexOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Integer& index)
{
    Integer idx = mSize;
    if (nullptr == obj) {
        for (AutoPtr<Node> x = mLast; nullptr != x; x = x->mPrev) {
            idx--;
            if (nullptr == x->mItem) {
                index = idx;
                return NOERROR;
            }
        }
    } else {
        for (AutoPtr<Node> x = mLast; nullptr != x; x = x->mPrev) {
            idx--;
            if (Object::Equals(obj, x->mItem)) {
                index = idx;
                return NOERROR;
            }
        }
    }
    index = -1;
    return NOERROR;
}

ECode LinkedList::Peek(
    /* [out] */ AutoPtr<IInterface>& e)
{
    e = (nullptr == mFirst) ? nullptr : mFirst->mItem;
    return NOERROR;
}

ECode LinkedList::Element(
    /* [out] */ AutoPtr<IInterface>& e)
{
    return GetFirst(e);
}

ECode LinkedList::Poll(
    /* [out] */ AutoPtr<IInterface>& e)
{
    if (nullptr == mFirst) {
        e = nullptr;
    } else {
        e = UnlinkFirst(mFirst);
    }
    return NOERROR;
}

ECode LinkedList::Remove(
    /* [out] */ IInterface** e)
{
    return RemoveFirst(e);
}

ECode LinkedList::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    return Add(e, changed);
}

ECode LinkedList::OfferFirst(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    AddFirst(e);
    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode LinkedList::OfferLast(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    AddLast(e);
    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode LinkedList::PeekFirst(
    /* [out] */ AutoPtr<IInterface>& e)
{
    e = (nullptr == mFirst) ? nullptr : mFirst->mItem;
    return NOERROR;
}

ECode LinkedList::PeekLast(
    /* [out] */ AutoPtr<IInterface>& e)
{
    e = (nullptr == mLast) ? nullptr : mLast->mItem;
    return NOERROR;
}

ECode LinkedList::PollFirst(
    /* [out] */ AutoPtr<IInterface>& e)
{
    if (nullptr == mFirst) {
        e = nullptr;
    } else {
        e = UnlinkFirst(mFirst);
    }
    return NOERROR;
}

ECode LinkedList::PollLast(
    /* [out] */ AutoPtr<IInterface>& e)
{
    if (nullptr == mLast) {
        e = nullptr;
    } else {
        e = UnlinkLast(mLast);
    }
    return NOERROR;
}

ECode LinkedList::Push(
    /* [in] */ IInterface* e)
{
    return AddFirst(e);
}

ECode LinkedList::Pop(
    /* [out] */ AutoPtr<IInterface>& e)
{
    return RemoveFirst(&e);
}

ECode LinkedList::RemoveFirstOccurrence(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    return Remove(e, changed);
}

ECode LinkedList::RemoveLastOccurrence(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        for (AutoPtr<Node> x = mLast; nullptr != x; x = x->mPrev) {
            if (nullptr == x->mItem) {
                Unlink(x);
                if (nullptr != changed) {
                    *changed = true;
                }
                return NOERROR;
            }
        }
    } else {
        for (AutoPtr<Node> x = mLast; nullptr != x; x = x->mPrev) {
            if (Object::Equals(e, x->mItem)) {
                Unlink(x);
                if (nullptr != changed) {
                    *changed = true;
                }
                return NOERROR;
            }
        }
    }
    if (nullptr != changed) {
        *changed = false;
    }
    return NOERROR;
}

ECode LinkedList::GetListIterator(
    /* [in] */ Integer index,
    /* [out] */ AutoPtr<IListIterator>& it)
{
    FAIL_RETURN(CheckPositionIndex(index));
    it = new ListItr(this, index);
    return NOERROR;
}

ECode LinkedList::GetDescendingIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new DescendingIterator(this);
    return NOERROR;
}

ECode LinkedList::CloneImpl(
    /* [in] */ ILinkedList* newObj)
{
    LinkedList* clone = (LinkedList*)newObj;

    clone->mFirst = nullptr;
    clone->mLast = nullptr;
    clone->mSize = 0;
    clone->mModCount = 0;

    for (AutoPtr<Node> x = mFirst; nullptr != x; x = x->mNext) {
        clone->Add(x->mItem);
    }
    return NOERROR;
}

ECode LinkedList::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    Array<IInterface*> result(mSize);
    if (result.IsNull()) {
        return como::E_OUT_OF_MEMORY_ERROR;
    }
    Integer i = 0;
    for (AutoPtr<Node> x = mFirst; nullptr != x; x = x->mNext) {
        result.Set(i++, x->mItem);
    }
    *objs = new Array<IInterface*>(result);
    return NOERROR;
}

ECode LinkedList::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    Array<IInterface*> result(mSize);
    if (result.IsNull()) {
        return como::E_OUT_OF_MEMORY_ERROR;
    }
    Integer i = 0;
    for (AutoPtr<Node> x = mFirst; nullptr != x; x = x->mNext) {
        IInterface* element = x->mItem;
        /**
         * An element that is nothing at all is not asked what it is: it goes
         * in as a nothing, the way the same question is answered of the list
         * that keeps its elements in one block (ArrayList::ToArray). It used
         * to be asked, and there was nothing there to ask.
         */
        if (nullptr == element) {
            result.Set(i++, nullptr);
            continue;
        }
        IInterface* probed = element->Probe(iid);
        /**
         * An element that is asked in vain is not one that goes into the
         * array as a nothing in its place: the call fails, the way the
         * contract says it does, so that a caller is not handed an array
         * that holds fewer elements than the list has.
         */
        if (nullptr == probed) {
            return E_INTERFACE_NOT_FOUND_EXCEPTION;
        }
        result.Set(i++, probed);
    }
    *objs = new Array<IInterface*>(result);
    return NOERROR;
}

ECode LinkedList::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    return AbstractSequentialList::GetIterator(it);
}

//-------------------------------------------------------------------------------------

COMO_INTERFACE_IMPL_2(LinkedList::ListItr, SyncObject, IListIterator, IIterator);

LinkedList::ListItr::ListItr(
    /* [in] */ LinkedList* owner,
    /* [in] */ Integer index)
    : mNextIndex(index), mExpectedModCount(owner->mModCount), mOwner(owner)
{
    if (index != mOwner->mSize) {
        mNext = mOwner->GetNode(index);
    }
}

ECode LinkedList::ListItr::HasNext(
    /* [out] */ Boolean& result)
{
    /*
     * The ask that ends a walk also has to tell the caller when the walk is
     * standing on a collection that was changed behind it: java's hasNext is
     * asked by every for-each before it takes the next element, and answering
     * "nothing left" there turns a concurrent modification into a walk that
     * simply stopped. What the .cdl of IIterator promises - "what java answers
     * from the same ask is the concurrent modification, and so is what this
     * answers" - is what this does.
     */
    FAIL_RETURN(CheckForComodification());

    result = mNextIndex < mOwner->mSize;
    return NOERROR;
}

ECode LinkedList::ListItr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    FAIL_RETURN(CheckForComodification());
    Boolean hasNext;
    FAIL_RETURN(HasNext(hasNext));
    if (!hasNext) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    mLastReturned = mNext;
    mNext = mNext->mNext;
    mNextIndex++;
    object = mLastReturned->mItem;
    return NOERROR;
}

ECode LinkedList::ListItr::HasPrevious(
    /* [out] */ Boolean& result)
{
    result = mNextIndex > 0;
    return NOERROR;
}

ECode LinkedList::ListItr::Previous(
    /* [out] */ AutoPtr<IInterface>& object)
{
    FAIL_RETURN(CheckForComodification());
    Boolean hasPrevious = false;
    if (HasPrevious(hasPrevious), !hasPrevious) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    mNext = (nullptr == mNext) ? mOwner->mLast.Get() : mNext->mPrev;
    mLastReturned = mNext;
    mNextIndex--;
    object = mLastReturned->mItem;
    return NOERROR;
}

ECode LinkedList::ListItr::GetNextIndex(
    /* [out] */ Integer& index)
{
    index = mNextIndex;
    return NOERROR;
}

ECode LinkedList::ListItr::GetPreviousIndex(
    /* [out] */ Integer& index)
{
    index = mNextIndex - 1;
    return NOERROR;
}

ECode LinkedList::ListItr::Remove()
{
    FAIL_RETURN(CheckForComodification());
    if (nullptr == mLastReturned) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    AutoPtr<Node> lastNext = mLastReturned->mNext;
    mOwner->Unlink(mLastReturned);
    if (mNext == mLastReturned) {
        mNext = lastNext;
    } else {
        mNextIndex--;
    }
    mLastReturned = nullptr;
    mExpectedModCount++;
    return NOERROR;
}

ECode LinkedList::ListItr::Set(
    /* [in] */ IInterface* object)
{
    if (nullptr == mLastReturned) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    FAIL_RETURN(CheckForComodification());
    mLastReturned->mItem = object;
    return NOERROR;
}

ECode LinkedList::ListItr::Add(
    /* [in] */ IInterface* object)
{
    FAIL_RETURN(CheckForComodification());
    mLastReturned = nullptr;
    if (nullptr == mNext) {
        mOwner->LinkLast(object);
    } else {
        mOwner->LinkBefore(object, mNext);
    }
    mNextIndex++;
    mExpectedModCount++;
    return NOERROR;
}

ECode LinkedList::ListItr::CheckForComodification()
{
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
    return NOERROR;
}

//-------------------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(LinkedList::DescendingIterator, SyncObject, IIterator);

LinkedList::DescendingIterator::DescendingIterator(
    /* [in] */ LinkedList* owner)
{
    Integer index;
    owner->GetSize(index);
    mItr = new ListItr(owner, index);
}

ECode LinkedList::DescendingIterator::HasNext(
    /* [out] */ Boolean& result)
{
    return mItr->HasPrevious(result);
}

ECode LinkedList::DescendingIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    return mItr->Previous(object);
}

ECode LinkedList::DescendingIterator::Remove()
{
    return mItr->Remove();
}

}  // namespace util
}  // namespace como
