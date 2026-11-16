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

#include "como/util/PriorityQueue.h"
#include <como/util/ElementEquals.h>

#include "como.core.IComparable.h"
#include "como.util.ICollection.h"
#include <comoobj.h>

using como::core::E_CLASS_CAST_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IComparable;

namespace como {
namespace util {

COMO_INTERFACE_IMPL_1(PriorityQueue, AbstractQueue, IQueue);

ECode PriorityQueue::Constructor()
{
    return NOERROR;
}

ECode PriorityQueue::Constructor(
    /* [in] */ Integer initialCapacity)
{
    if (initialCapacity < 1) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    return NOERROR;
}

ECode PriorityQueue::Constructor(
    /* [in] */ Integer initialCapacity,
    /* [in] */ IComparator* comparator)
{
    if (initialCapacity < 1) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mComparator = comparator;

    return NOERROR;
}

ECode PriorityQueue::Constructor(
    /* [in] */ ICollection* c)
{
    return Constructor(c, nullptr);
}

ECode PriorityQueue::Constructor(
    /* [in] */ ICollection* c,
    /* [in] */ IComparator* comparator)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }

    mComparator = comparator;

    AutoPtr<IIterator> it;
    FAIL_RETURN(c->GetIterator(it));
    if (nullptr == it) {
        return E_NULL_POINTER_EXCEPTION;
    }

    /*
     * The whole of it is taken in as it stands, and only then is it made into a
     * heap, which is what java does and which is not the heap that taking them
     * in one at a time would leave behind.
     */
    std::vector<AutoPtr<IInterface>> held;
    Boolean more = false;
    while (NOERROR == it->HasNext(more) && more) {
        AutoPtr<IInterface> one;
        FAIL_RETURN(it->Next(one));
        held.push_back(one);
    }

    if (!held.empty()) {
        mHeap = std::move(held);

        // From the last one that has anything under it down to the first,
        // which is the way java's own heapify walks.
        for (size_t i = mHeap.size() / 2;  i-- > 0;) {
            FAIL_RETURN(SiftDown(i));
        }
    }

    return NOERROR;
}

ECode PriorityQueue::Compare(
    /* [in] */ IInterface* a,
    /* [in] */ IInterface* b,
    /* [out] */ Integer& order)
{
    if (nullptr != mComparator.Get()) {
        return mComparator->Compare(a, b, order);
    }

    IComparable* byA = IComparable::Probe(a);
    IComparable* byB = IComparable::Probe(b);
    if ((nullptr == byA) || (nullptr == byB)) {
        // What java rejects with ClassCastException: a thing that cannot say
        // where it comes in the order.
        return E_CLASS_CAST_EXCEPTION;
    }

    return byA->CompareTo(b, order);
}

ECode PriorityQueue::SiftUp(
    /* [in] */ size_t i)
{
    while (i > 0) {
        size_t above = (i - 1) / 2;
        Integer order = 0;
        FAIL_RETURN(Compare(mHeap[i], mHeap[above], order));
        if (order >= 0) {
            break;
        }
        std::swap(mHeap[i], mHeap[above]);
        i = above;
    }

    return NOERROR;
}

ECode PriorityQueue::SiftDown(
    /* [in] */ size_t i)
{
    const size_t held = mHeap.size();

    for (;;) {
        size_t least = i;
        size_t left = (2 * i) + 1;
        size_t right = left + 1;

        if (left < held) {
            Integer order = 0;
            FAIL_RETURN(Compare(mHeap[left], mHeap[least], order));
            if (order < 0) {
                least = left;
            }
        }
        if (right < held) {
            Integer order = 0;
            FAIL_RETURN(Compare(mHeap[right], mHeap[least], order));
            if (order < 0) {
                least = right;
            }
        }
        if (least == i) {
            return NOERROR;
        }
        std::swap(mHeap[i], mHeap[least]);
        i = least;
    }
}

ECode PriorityQueue::LetIn(
    /* [in] */ IInterface* e)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    /*
     * Whether it can be ordered at all is asked before anything is moved, so
     * that nothing is ever left half-sifted. With no rule of its own and
     * nothing held yet, it is asked of the element against itself, which is
     * where java's own cast to Comparable happens; with a rule, there is
     * nothing to ask it against and it is let in, which is what java does.
     */
    Integer order = 0;
    if (!mHeap.empty()) {
        FAIL_RETURN(Compare(e, mHeap[0].Get(), order));
    }
    else if (nullptr == mComparator.Get()) {
        FAIL_RETURN(Compare(e, e, order));
    }

    mHeap.push_back(e);
    ECode ec = SiftUp(mHeap.size() - 1);
    if (NOERROR != ec) {
        mHeap.pop_back();
        return ec;
    }
    mModCount++;

    return NOERROR;
}

ECode PriorityQueue::TakeOut(
    /* [out] */ AutoPtr<IInterface>& head)
{
    head = nullptr;
    if (mHeap.empty()) {
        return NOERROR;
    }

    // The least of what is held stands at the top of the heap. What was last is
    // put there and sifted down in its place.
    head = mHeap[0];
    mHeap[0] = mHeap[mHeap.size() - 1];
    mHeap.pop_back();
    if (! mHeap.empty()) {
        FAIL_RETURN(SiftDown(0));
    }
    mModCount++;

    return NOERROR;
}

ECode PriorityQueue::WhereIs(
    /* [in] */ IInterface* obj,
    /* [out] */ size_t& at)
{
    // What the element's own equals refuses comes out of here (B201): the
    // place is answered with the refusal, never with a place made of it.
    Boolean same = false;
    for (size_t i = 0;  i < mHeap.size();  i++) {
        FAIL_RETURN(ElementEquals(obj, mHeap[i], same));
        if (same) {
            at = i;
            return NOERROR;
        }
    }

    at = mHeap.size();
    return NOERROR;
}

ECode PriorityQueue::RemoveAt(
    /* [in] */ size_t at,
    /* [out] */ AutoPtr<IInterface>& moved)
{
    moved = nullptr;

    if (at >= mHeap.size()) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    mModCount++;

    const size_t last = mHeap.size() - 1;
    if (last == at) {
        mHeap.pop_back();

        return NOERROR;
    }

    // What was last is put where the one taken out stood, and sifted into
    // place from there, which is how java takes one out of the middle.
    AutoPtr<IInterface> carried = mHeap[last];
    mHeap.pop_back();
    mHeap[at] = carried;

    FAIL_RETURN(SiftDown(at));

    /*
     * It stayed where it was put, so where it came from is the only thing that
     * decides whether it has to go up. When it does, it lands in a place the
     * walk has already been past, and is handed back so that the walk can keep
     * it rather than lose it, which is what java's own removeAt does.
     */
    if (mHeap[at].Get() == carried.Get()) {
        FAIL_RETURN(SiftUp(at));

        if (mHeap[at].Get() != carried.Get()) {
            moved = carried;
        }
    }

    return NOERROR;
}

ECode PriorityQueue::TakeOutByIdentity(
    /* [in] */ IInterface* obj)
{
    for (size_t i = 0;  i < mHeap.size();  i++) {
        if (mHeap[i].Get() == obj) {
            AutoPtr<IInterface> moved;

            // What a sift-up displaces has nowhere left to be handed over
            // from here, which is what java leaves unsaid in removeEq.
            return RemoveAt(i, moved);
        }
    }

    return NOERROR;
}

//---- IQueue --------------------------------------------------------------

ECode PriorityQueue::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }

    FAIL_RETURN(LetIn(e));

    if (nullptr != changed) {
        *changed = true;
    }

    return NOERROR;
}

ECode PriorityQueue::Peek(
    /* [out] */ AutoPtr<IInterface>& head)
{
    head = mHeap.empty() ? nullptr : mHeap[0];

    return NOERROR;
}

ECode PriorityQueue::Poll(
    /* [out] */ AutoPtr<IInterface>& head)
{
    return TakeOut(head);
}

//---- ICollection ---------------------------------------------------------

ECode PriorityQueue::GetSize(
    /* [out] */ Integer& size)
{
    size = (Integer)mHeap.size();

    return NOERROR;
}

ECode PriorityQueue::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = new Itr(this);
    if (nullptr == it.Get()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode PriorityQueue::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = false;
    if (nullptr == obj) {
        return NOERROR;
    }

    size_t at = 0;
    FAIL_RETURN(WhereIs(obj, at));
    result = (at != mHeap.size());

    return NOERROR;
}

ECode PriorityQueue::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }
    if (nullptr == obj) {
        // Nothing is held as an element, so nothing is held that is nothing.
        return NOERROR;
    }

    size_t at = 0;
    FAIL_RETURN(WhereIs(obj, at));
    if (at == mHeap.size()) {
        return NOERROR;
    }

    AutoPtr<IInterface> moved;
    FAIL_RETURN(RemoveAt(at, moved));

    if (nullptr != changed) {
        *changed = true;
    }

    return NOERROR;
}

ECode PriorityQueue::Clear()
{
    mHeap.clear();
    mModCount++;

    return NOERROR;
}

//---- PriorityQueue::Itr --------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(PriorityQueue::Itr, LightRefBase, IIterator);

PriorityQueue::Itr::Itr(
    /* [in] */ PriorityQueue* owner)
    : mOwner(owner)
    , mExpectedModCount(owner->mModCount)
{}

ECode PriorityQueue::Itr::CheckForComodification()
{
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    return NOERROR;
}

ECode PriorityQueue::Itr::HasNext(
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

    result = (((size_t)mCursor < mOwner->mHeap.size()) || !mForgetMeNot.empty());

    return NOERROR;
}

ECode PriorityQueue::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    object = nullptr;

    FAIL_RETURN(CheckForComodification());

    if ((size_t)mCursor < mOwner->mHeap.size()) {
        mLastRet = mCursor;
        object = mOwner->mHeap[mCursor];
        mCursor++;

        return NOERROR;
    }

    // What a removal put out of the walk's reach is handed over once the heap
    // itself has been walked to its end.
    if (!mForgetMeNot.empty()) {
        mLastRet = -1;
        mLastRetElt = mForgetMeNot.front();
        mForgetMeNot.pop_front();
        object = mLastRetElt;

        return NOERROR;
    }

    return E_NO_SUCH_ELEMENT_EXCEPTION;
}

ECode PriorityQueue::Itr::Remove()
{
    FAIL_RETURN(CheckForComodification());

    if (mLastRet != -1) {
        AutoPtr<IInterface> moved;
        FAIL_RETURN(mOwner->RemoveAt((size_t)mLastRet, moved));
        mLastRet = -1;

        /*
         * When nothing had to be sifted up, what was last now stands where the
         * walk had got to, and has still to be handed over; when something did,
         * the place the walk had got to is already behind it, so the walk does
         * not step back and keeps what was displaced for later instead.
         */
        if (nullptr == moved.Get()) {
            mCursor--;
        }
        else {
            mForgetMeNot.push_back(moved);
        }
    }
    else if (nullptr != mLastRetElt.Get()) {
        AutoPtr<IInterface> handed = mLastRetElt;
        mLastRetElt = nullptr;
        FAIL_RETURN(mOwner->TakeOutByIdentity(handed.Get()));
    }
    else {
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    /*
     * What was taken out is a change this walk made itself, so the walk goes on
     * rather than being refused by its own doing.
     */
    mExpectedModCount = mOwner->mModCount;

    return NOERROR;
}

}  // namespace util
}  // namespace como
