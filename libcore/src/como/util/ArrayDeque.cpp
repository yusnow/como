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

#include "como/util/ArrayDeque.h"

#include "como.util.ICollection.h"
#include <comoobj.h>

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;

namespace como {
namespace util {

/**
 * How many elements a deque that was asked to make room for wanted of them
 * holds: a power of two that is at least eight, which is what the ring needs to
 * wrap round on a mask. It stops at the largest power of two an Integer can
 * count, so that what cannot be made room for is refused rather than counted
 * round into nothing.
 */
static Integer CapacityFor(
    /* [in] */ Integer wanted)
{
    Integer capacity = 8;
    while ((capacity < wanted) && (capacity < (1 << 30))) {
        capacity <<= 1;
    }
    if (capacity < wanted) {
        return -1;
    }
    return capacity;
}

COMO_INTERFACE_IMPL_2(ArrayDeque, AbstractCollection, IDeque, IQueue);

ECode ArrayDeque::Constructor()
{
    mElements.resize(CapacityFor(0));

    return NOERROR;
}

ECode ArrayDeque::Constructor(
    /* [in] */ Integer numElements)
{
    /*
     * The number is only a hint of the room wanted, so a number less than
     * nothing asks for no more than nothing and the same empty deque comes of
     * it, which is what java's own ArrayDeque(int) does with one.
     */
    Integer capacity = CapacityFor(numElements);
    if (capacity < 0) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mElements.resize(capacity);

    return NOERROR;
}

ECode ArrayDeque::Constructor(
    /* [in] */ ICollection* c)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Integer held = 0;
    FAIL_RETURN(c->GetSize(held));
    Integer capacity = CapacityFor(held);
    if (capacity < 0) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    mElements.resize(capacity);

    return AbstractCollection::AddAll(c);
}

Integer ArrayDeque::Capacity() const
{
    return (Integer)mElements.size();
}

ECode ArrayDeque::EnsureCapacity(
    /* [in] */ Integer wanted)
{
    if (wanted <= Capacity()) {
        return NOERROR;
    }

    Integer capacity = CapacityFor(wanted);
    if (capacity < 0) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    std::vector<AutoPtr<IInterface>> bigger((size_t)capacity);
    for (Integer i = 0;  i < mSize;  i++) {
        bigger[i] = mElements[SlotOf(i)];
    }

    mElements.swap(bigger);
    mHead = 0;

    return NOERROR;
}

Integer ArrayDeque::SlotOf(
    /* [in] */ Integer steps) const
{
    return (mHead + steps) & (Capacity() - 1);
}

ECode ArrayDeque::LetInLast(
    /* [in] */ IInterface* e)
{
    FAIL_RETURN(EnsureCapacity(mSize + 1));

    mElements[SlotOf(mSize)] = e;
    mSize++;
    mModCount++;

    return NOERROR;
}

ECode ArrayDeque::LetInFirst(
    /* [in] */ IInterface* e)
{
    FAIL_RETURN(EnsureCapacity(mSize + 1));

    mHead = (mHead - 1) & (Capacity() - 1);
    mElements[mHead] = e;
    mSize++;
    mModCount++;

    return NOERROR;
}

AutoPtr<IInterface> ArrayDeque::TakeOutFirst()
{
    if (0 == mSize) {
        return nullptr;
    }

    AutoPtr<IInterface> e = mElements[mHead];
    mElements[mHead] = nullptr;
    mHead = (mHead + 1) & (Capacity() - 1);
    mSize--;
    mModCount++;

    return e;
}

AutoPtr<IInterface> ArrayDeque::TakeOutLast()
{
    if (0 == mSize) {
        return nullptr;
    }

    Integer at = SlotOf(mSize - 1);
    AutoPtr<IInterface> e = mElements[at];
    mElements[at] = nullptr;
    mSize--;
    mModCount++;

    return e;
}

ECode ArrayDeque::WhereIs(
    /* [in] */ IInterface* obj,
    /* [in] */ Boolean descending,
    /* [out] */ Integer& steps,
    /* [out] */ Boolean& found)
{
    found = false;
    steps = 0;

    for (Integer i = 0;  i < mSize;  i++) {
        Integer at = descending ? (mSize - 1 - i) : i;
        if (Object::Equals(obj, mElements[SlotOf(at)])) {
            steps = at;
            found = true;
            return NOERROR;
        }
    }

    return NOERROR;
}

ECode ArrayDeque::RemoveAt(
    /* [in] */ Integer steps)
{
    if ((steps < 0) || (steps >= mSize)) {
        return E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    if (0 == steps) {
        TakeOutFirst();
        return NOERROR;
    }
    if (steps == mSize - 1) {
        TakeOutLast();
        return NOERROR;
    }

    /*
     * The gap is closed from the nearer end, so that only the shorter half of
     * what is held is moved: the head slides forward over the elements before
     * the gap, or the elements after it slide back over the gap.
     */
    if (steps < (mSize / 2)) {
        for (Integer i = steps;  i > 0;  i--) {
            mElements[SlotOf(i)] = mElements[SlotOf(i - 1)];
        }
        mElements[mHead] = nullptr;
        mHead = (mHead + 1) & (Capacity() - 1);
    }
    else {
        for (Integer i = steps;  i < mSize - 1;  i++) {
            mElements[SlotOf(i)] = mElements[SlotOf(i + 1)];
        }
        mElements[SlotOf(mSize - 1)] = nullptr;
    }

    mSize--;
    mModCount++;

    return NOERROR;
}

//---- IDeque --------------------------------------------------------------

ECode ArrayDeque::AddFirst(
    /* [in] */ IInterface* e)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    return LetInFirst(e);
}

ECode ArrayDeque::AddLast(
    /* [in] */ IInterface* e)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    return LetInLast(e);
}

ECode ArrayDeque::GetFirst(
    /* [out] */ AutoPtr<IInterface>& e)
{
    if (0 == mSize) {
        e = nullptr;
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    e = mElements[mHead];

    return NOERROR;
}

ECode ArrayDeque::GetLast(
    /* [out] */ AutoPtr<IInterface>& e)
{
    if (0 == mSize) {
        e = nullptr;
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    e = mElements[SlotOf(mSize - 1)];

    return NOERROR;
}

ECode ArrayDeque::GetDescendingIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    std::vector<AutoPtr<IInterface>> held;
    held.reserve((size_t)mSize);
    for (Integer i = mSize - 1;  i >= 0;  i--) {
        held.push_back(mElements[SlotOf(i)]);
    }

    it = new Itr(this, std::move(held), true);
    if (nullptr == it.Get()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode ArrayDeque::OfferFirst(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(LetInFirst(e));

    if (nullptr != changed) {
        *changed = true;
    }

    return NOERROR;
}

ECode ArrayDeque::OfferLast(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(LetInLast(e));

    if (nullptr != changed) {
        *changed = true;
    }

    return NOERROR;
}

ECode ArrayDeque::PeekFirst(
    /* [out] */ AutoPtr<IInterface>& e)
{
    e = (0 == mSize) ? nullptr : mElements[mHead];

    return NOERROR;
}

ECode ArrayDeque::PeekLast(
    /* [out] */ AutoPtr<IInterface>& e)
{
    e = (0 == mSize) ? nullptr : mElements[SlotOf(mSize - 1)];

    return NOERROR;
}

ECode ArrayDeque::PollFirst(
    /* [out] */ AutoPtr<IInterface>& e)
{
    e = TakeOutFirst();

    return NOERROR;
}

ECode ArrayDeque::PollLast(
    /* [out] */ AutoPtr<IInterface>& e)
{
    e = TakeOutLast();

    return NOERROR;
}

ECode ArrayDeque::Pop(
    /* [out] */ AutoPtr<IInterface>& e)
{
    e = TakeOutFirst();
    if (nullptr == e) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    return NOERROR;
}

ECode ArrayDeque::Push(
    /* [in] */ IInterface* e)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    return LetInFirst(e);
}

ECode ArrayDeque::RemoveFirst(
    /* [out] */ IInterface** e)
{
    AutoPtr<IInterface> taken = TakeOutFirst();
    if (nullptr == taken) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    if (nullptr != e) {
        taken.MoveTo(e);
    }

    return NOERROR;
}

ECode ArrayDeque::RemoveLast(
    /* [out] */ IInterface** e)
{
    AutoPtr<IInterface> taken = TakeOutLast();
    if (nullptr == taken) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    if (nullptr != e) {
        taken.MoveTo(e);
    }

    return NOERROR;
}

ECode ArrayDeque::RemoveFirstOccurrence(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }
    if (nullptr == e) {
        return NOERROR;
    }

    Integer steps = 0;
    Boolean found = false;
    FAIL_RETURN(WhereIs(e, false, steps, found));
    if (!found) {
        return NOERROR;
    }

    FAIL_RETURN(RemoveAt(steps));

    if (nullptr != changed) {
        *changed = true;
    }

    return NOERROR;
}

ECode ArrayDeque::RemoveLastOccurrence(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }
    if (nullptr == e) {
        return NOERROR;
    }

    Integer steps = 0;
    Boolean found = false;
    FAIL_RETURN(WhereIs(e, true, steps, found));
    if (!found) {
        return NOERROR;
    }

    FAIL_RETURN(RemoveAt(steps));

    if (nullptr != changed) {
        *changed = true;
    }

    return NOERROR;
}

//---- IQueue --------------------------------------------------------------

ECode ArrayDeque::Add(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(LetInLast(e));

    if (nullptr != changed) {
        *changed = true;
    }

    return NOERROR;
}

ECode ArrayDeque::Element(
    /* [out] */ AutoPtr<IInterface>& e)
{
    return GetFirst(e);
}

ECode ArrayDeque::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    return OfferLast(e, changed);
}

ECode ArrayDeque::Peek(
    /* [out] */ AutoPtr<IInterface>& e)
{
    return PeekFirst(e);
}

ECode ArrayDeque::Poll(
    /* [out] */ AutoPtr<IInterface>& e)
{
    return PollFirst(e);
}

ECode ArrayDeque::Remove(
    /* [out] */ IInterface** e)
{
    return RemoveFirst(e);
}

//---- ICollection ---------------------------------------------------------

ECode ArrayDeque::GetSize(
    /* [out] */ Integer& size)
{
    size = mSize;

    return NOERROR;
}

ECode ArrayDeque::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    std::vector<AutoPtr<IInterface>> held;
    held.reserve((size_t)mSize);
    for (Integer i = 0;  i < mSize;  i++) {
        held.push_back(mElements[SlotOf(i)]);
    }

    it = new Itr(this, std::move(held), false);
    if (nullptr == it.Get()) {
        return E_OUT_OF_MEMORY_ERROR;
    }

    return NOERROR;
}

ECode ArrayDeque::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = false;
    if (nullptr == obj) {
        return NOERROR;
    }

    for (Integer i = 0;  i < mSize;  i++) {
        if (Object::Equals(obj, mElements[SlotOf(i)])) {
            result = true;
            break;
        }
    }

    return NOERROR;
}

ECode ArrayDeque::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return RemoveFirstOccurrence(obj, changed);
}

ECode ArrayDeque::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }

    /*
     * java copies what the deque holds into the room it makes and walks it
     * while it copies, so asking it to take itself in puts what it held in
     * once more and only then answers ConcurrentModificationException for the
     * change the copy made. The same answer is given here, and the same is
     * left behind, rather than refusing a deque that is its own source.
     */
    if (c == (ICollection*)this) {
        /*
         * A deque that holds nothing is the one case where nothing is put in:
         * the copy is empty, so it is never walked and never sees the change
         * it would have been refused for. java answers that nothing changed,
         * and says nothing of a change that did not happen.
         */
        if (0 == mSize) {
            if (nullptr != changed) {
                *changed = false;
            }
            return NOERROR;
        }

        std::vector<AutoPtr<IInterface>> held;
        held.reserve((size_t)mSize);
        for (Integer i = 0;  i < mSize;  i++) {
            held.push_back(mElements[SlotOf(i)]);
        }

        for (AutoPtr<IInterface>& one : held) {
            FAIL_RETURN(LetInLast(one.Get()));
        }

        if (nullptr != changed) {
            *changed = true;
        }

        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    return AbstractCollection::AddAll(c, changed);
}

ECode ArrayDeque::Clear()
{
    for (size_t i = 0;  i < mElements.size();  i++) {
        mElements[i] = nullptr;
    }

    mHead = 0;
    mSize = 0;
    /*
     * Emptying it is a change like any other, so a walk that was asked for
     * before answers E_CONCURRENT_MODIFICATION_EXCEPTION rather than handing
     * over what it copied out of a deque that no longer holds it, which is
     * what java's own clear leaves behind.
     */
    mModCount++;

    return NOERROR;
}

//---- ArrayDeque::Itr -----------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(ArrayDeque::Itr, LightRefBase, IIterator);

ArrayDeque::Itr::Itr(
    /* [in] */ ArrayDeque* owner,
    /* [in] */ std::vector<AutoPtr<IInterface>>&& held,
    /* [in] */ Boolean descending)
    : mOwner(owner)
    , mHeld(std::move(held))
    , mDescending(descending)
    , mExpectedModCount(owner->mModCount)
{}

ECode ArrayDeque::Itr::CheckForComodification()
{
    if (mOwner->mModCount != mExpectedModCount) {
        return E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    return NOERROR;
}

ECode ArrayDeque::Itr::HasNext(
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

    result = (mAt < mHeld.size());

    return NOERROR;
}

ECode ArrayDeque::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    object = nullptr;

    FAIL_RETURN(CheckForComodification());

    if (mAt >= mHeld.size()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    size_t at = mAt;
    object = mHeld[at];
    mAt++;
    /*
     * Where the element handed over stands in the deque, counted from the
     * head: what a walk from that head hands over the given number of steps
     * from it, less the ones this walk has already taken out, and what a walk
     * from the tail hands over in the other direction, where the places it
     * has yet to reach are the ones before it and are left where they stand.
     */
    if (mDescending) {
        mHandedAt = (Integer)(mHeld.size() - 1 - at);
    }
    else {
        mHandedAt = (Integer)at - mRemoved;
    }

    return NOERROR;
}

ECode ArrayDeque::Itr::Remove()
{
    FAIL_RETURN(CheckForComodification());

    if (mHandedAt < 0) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    /*
     * The place it handed over is the one taken out, so that a deque holding
     * two things that are equal to one another loses the one this walk came
     * to rather than the first of them - which is what java's own walk does.
     */
    FAIL_RETURN(mOwner->RemoveAt(mHandedAt));

    mHandedAt = -1;
    if (!mDescending) {
        mRemoved++;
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
