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

size_t PriorityQueue::WhereIs(
    /* [in] */ IInterface* obj)
{
    for (size_t i = 0;  i < mHeap.size();  i++) {
        if (Object::Equals(obj, mHeap[i])) {
            return i;
        }
    }

    return mHeap.size();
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
    it = new Itr(this, std::vector<AutoPtr<IInterface>>(mHeap));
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

    result = (WhereIs(obj) != mHeap.size());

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

    size_t at = WhereIs(obj);
    if (at == mHeap.size()) {
        return NOERROR;
    }

    mHeap[at] = mHeap[mHeap.size() - 1];
    mHeap.pop_back();
    if (at < mHeap.size()) {
        FAIL_RETURN(SiftDown(at));
        FAIL_RETURN(SiftUp(at));
    }
    mModCount++;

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
    /* [in] */ PriorityQueue* owner,
    /* [in] */ std::vector<AutoPtr<IInterface>>&& held)
    : mOwner(owner)
    , mHeld(std::move(held))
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
    result = (mAt < mHeld.size());

    return NOERROR;
}

ECode PriorityQueue::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    object = nullptr;

    FAIL_RETURN(CheckForComodification());

    if (mAt >= mHeld.size()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    mHanded = mHeld[mAt];
    mAt++;
    object = mHanded;

    return NOERROR;
}

ECode PriorityQueue::Itr::Remove()
{
    if (nullptr == mHanded.Get()) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    Boolean changed = false;
    FAIL_RETURN(mOwner->Remove(mHanded, &changed));

    mHanded = nullptr;
    /*
     * What was taken out is a change this walk made itself, so the walk goes on
     * rather than being refused by its own doing.
     */
    mExpectedModCount = mOwner->mModCount;

    return NOERROR;
}

}  // namespace util
}  // namespace como
