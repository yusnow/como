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

#ifndef COMO_UTIL_PRIORITYQUEUE_H_
#define COMO_UTIL_PRIORITYQUEUE_H_

#include "como/util/AbstractQueue.h"
#include "como.util.IComparator.h"
#include "como.util.IIterator.h"
#include "como.util.IQueue.h"
#include <deque>
#include <vector>

namespace como {
namespace util {

/**
 * The queue that hands over the least of what it holds first, the counterpart
 * of java.util.PriorityQueue, see libcore/luni java/util/PriorityQueue.java.
 *
 * The order is the one the elements themselves state by IComparable::CompareTo,
 * which is what java calls their natural order, unless the queue was made with
 * an IComparator: then that rule states it, the way the comparator argument of
 * java's own constructor does. Passing a rule as an argument is what java's
 * lambda is turned into, because a lambda cannot cross a COMO interface. An
 * element that cannot be ordered against what is already held, and there is no
 * rule to say it, is refused with E_CLASS_CAST_EXCEPTION, the way java raises
 * ClassCastException; it is asked before the element is let in rather than
 * found out while the heap is being sifted, so nothing is left half-sifted.
 *
 * It holds as much as it is given, so putting in never fails: Add answers as
 * Offer does and never E_ILLEGAL_STATE_EXCEPTION. What comes out of an empty
 * one is a null handle from Peek and Poll, and E_NO_SUCH_ELEMENT_EXCEPTION from
 * Element and Remove, which is how java tells the two families apart.
 *
 * Whether it holds a thing, and taking a thing out of it, go by Object::Equals,
 * which is what java's own queue does: its contains and remove walk the heap
 * asking equals. The order decides only which of them comes out first, so a
 * rule that says two elements are the same in the order does not make them the
 * same element here.
 *
 * A walk goes over the heap as it stands, in the order of the heap rather than
 * the order things come out in, which is what java's own walk of this queue
 * gives too. Taking out what it just handed over takes out that very place in
 * the heap rather than the first element that is equal to it, which is what
 * java does and which is what tells two equal elements apart; when that leaves
 * a smaller element sifted up into a place the walk has already been past, it
 * is kept and handed over at the end of the walk, again as java does.
 */
class COM_PUBLIC PriorityQueue
    : public AbstractQueue
{
private:
    /**
     * A walk over the heap as it stands. What it has handed over may be taken
     * out of the queue by Remove, and that takes out the very place it was
     * handed from. A walk that finds the queue changed behind its back answers
     * E_CONCURRENT_MODIFICATION_EXCEPTION.
     */
    class Itr
        : public LightRefBase
        , public IIterator
    {
    public:
        Itr(
            /* [in] */ PriorityQueue* owner);

        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

    private:
        ECode CheckForComodification();

    private:
        AutoPtr<PriorityQueue> mOwner;

        /** Where in the heap the walk has got to. */
        Integer mCursor = 0;

        /** The place the walk last handed over, or -1 when there is none. */
        Integer mLastRet = -1;

        /** The element last handed over from mForgetMeNot, if that is where. */
        AutoPtr<IInterface> mLastRetElt;

        /**
         * What a removal sifted up into a place the walk had already been past,
         * and which is therefore handed over once the rest is done.
         */
        std::deque<AutoPtr<IInterface>> mForgetMeNot;

        Integer mExpectedModCount;
    };

public:
    COMO_INTERFACE_DECL();

    /**
     * One that is empty and orders what it holds by what they say themselves.
     */
    ECode Constructor();

    /**
     * One that is empty and orders what it holds by what they say themselves.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when initialCapacity is less than
     * one, the way java raises IllegalArgumentException for it.
     */
    ECode Constructor(
        /* [in] */ Integer initialCapacity);

    /**
     * One that is empty and orders what it holds by the rule given, or by what
     * the elements say themselves when the rule is a null handle.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when initialCapacity is less than
     * one.
     */
    ECode Constructor(
        /* [in] */ Integer initialCapacity,
        /* [in] */ IComparator* comparator);

    /**
     * One holding the elements of the collection, ordered by what they say
     * themselves.
     *
     * Returns E_NULL_POINTER_EXCEPTION when there is no collection.
     */
    ECode Constructor(
        /* [in] */ ICollection* c);

    /**
     * One holding the elements of the collection, ordered by the rule given,
     * or by what the elements say themselves when the rule is a null handle.
     *
     * Returns E_NULL_POINTER_EXCEPTION when there is no collection.
     */
    ECode Constructor(
        /* [in] */ ICollection* c,
        /* [in] */ IComparator* comparator);

    //---- IQueue ----------------------------------------------------------

    ECode Offer(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Peek(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode Poll(
        /* [out] */ AutoPtr<IInterface>& head) override;

    //---- ICollection -----------------------------------------------------

    ECode GetSize(
        /* [out] */ Integer& size) override;

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override;

    ECode Remove(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Clear() override;

private:
    /**
     * The order two elements come in: less than zero when the first comes
     * first. It is asked of the comparator when there is one, and of the
     * elements themselves otherwise; an element that does not answer
     * IComparable at all cannot be ordered, and is what java rejects with
     * ClassCastException.
     */
    ECode Compare(
        /* [in] */ IInterface* a,
        /* [in] */ IInterface* b,
        /* [out] */ Integer& order);

    /**
     * Moves the element at i up until it stands where the order says it
     * should.
     */
    ECode SiftUp(
        /* [in] */ size_t i);

    /**
     * Moves the element at i down until it stands where the order says it
     * should.
     */
    ECode SiftDown(
        /* [in] */ size_t i);

    /**
     * Lets e into the heap: whether it can be ordered at all is asked before
     * anything is moved, and then it is put where the order says.
     */
    ECode LetIn(
        /* [in] */ IInterface* e);

    /**
     * Takes the element at the top of the heap out, or answers a null handle
     * through head when there is nothing there.
     */
    ECode TakeOut(
        /* [out] */ AutoPtr<IInterface>& head);

    /**
     * Where in the heap an element that is equal to obj stands, or the size of
     * the heap when there is none.
     */
    ECode WhereIs(
        /* [in] */ IInterface* obj,
        /* [out] */ size_t& at);

    /**
     * Takes the element standing at at out of the heap. What is handed back
     * through moved is the element that had to be sifted up into a place the
     * walk had already been past, and is a null handle when nothing was, which
     * is how java's own removeAt tells the two cases apart.
     */
    ECode RemoveAt(
        /* [in] */ size_t at,
        /* [out] */ AutoPtr<IInterface>& moved);

    /**
     * Takes out the element that is obj itself rather than one equal to it,
     * which is where what a walk hands over from its own keeping stands.
     */
    ECode TakeOutByIdentity(
        /* [in] */ IInterface* obj);

private:
    /**
     * What is held, as a heap: the element at i stands before the ones at
     * 2i + 1 and 2i + 2 in the order, so the least of all of it is at 0.
     */
    std::vector<AutoPtr<IInterface>> mHeap;

    /**
     * The rule that states the order, or a null handle when the elements state
     * it themselves.
     */
    AutoPtr<IComparator> mComparator;

    Integer mModCount = 0;
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_PRIORITYQUEUE_H_
