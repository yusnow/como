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

#ifndef COMO_UTIL_ARRAYDEQUE_H_
#define COMO_UTIL_ARRAYDEQUE_H_

#include "como/util/AbstractCollection.h"
#include "como.util.IDeque.h"
#include "como.util.IIterator.h"
#include "como.util.IQueue.h"
#include <vector>

namespace como {
namespace util {

/**
 * The deque that holds what is put in it in an array used as a ring, the
 * counterpart of java.util.ArrayDeque, see libcore/luni
 * java/util/ArrayDeque.java. An element goes in at either end and comes out at
 * either end, so it is a queue and a stack at once.
 *
 * Nothing is held as an element: every call that takes an element refuses a
 * null handle, which is what java answers with NullPointerException. What is
 * asked whether it is here - Contains, Remove and the two *Occurrence calls -
 * answers no for a null handle rather than failing, which is what java does
 * with them too.
 *
 * It holds as much as it is given, so neither end is ever full: AddFirst,
 * AddLast, Push and the three Offer calls always take the element in. What
 * comes out of an empty one is a null handle from the calls of the
 * poll/peek family, and E_NO_SUCH_ELEMENT_EXCEPTION from the calls of the
 * remove/element/pop family, which is how java tells the two families apart.
 *
 * A walk is over a copy of what was in it when the walk was asked for, and a
 * walk that finds the deque changed behind its back answers
 * E_CONCURRENT_MODIFICATION_EXCEPTION, the way java's own walk of this deque
 * does.
 */
class COM_PUBLIC ArrayDeque
    : public AbstractCollection
    , public IDeque
    , public IQueue
{
private:
    /**
     * A walk over a copy of what the deque held when the walk was asked for,
     * from the head to the tail or, when asked for one that descends, from the
     * tail to the head. What it has handed over may be taken out of the deque
     * by Remove, which takes out the very one it handed over and not the first
     * that is equal to it, because what it hands over is a place.
     */
    class Itr
        : public LightRefBase
        , public IIterator
    {
    public:
        Itr(
            /* [in] */ ArrayDeque* owner,
            /* [in] */ std::vector<AutoPtr<IInterface>>&& held,
            /* [in] */ Boolean descending);

        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

    private:
        ECode CheckForComodification();

    private:
        AutoPtr<ArrayDeque> mOwner;
        std::vector<AutoPtr<IInterface>> mHeld;
        size_t mAt = 0;
        /**
         * How many steps from the head the element handed over last stands,
         * or -1 when nothing was handed over since the last removal.
         */
        Integer mHandedAt = -1;
        /**
         * How many of this walk's own removals stand before the place the
         * walk has got to, which is how far what it has yet to hand over has
         * slid towards the head.
         */
        Integer mRemoved = 0;
        Boolean mDescending = false;
        Integer mExpectedModCount;
    };

public:
    COMO_INTERFACE_DECL();

    /**
     * One that is empty and has room for eight elements before it grows.
     */
    ECode Constructor();

    /**
     * One that is empty and has room for numElements elements before it grows.
     *
     * The number is no more than a hint of the room wanted, so a number less
     * than nothing is taken as no hint at all and the deque is empty either
     * way, which is what java's own ArrayDeque(int) makes of it.
     */
    ECode Constructor(
        /* [in] */ Integer numElements);

    /**
     * One holding the elements of the collection, in the order its walk
     * answers them.
     *
     * Returns E_NULL_POINTER_EXCEPTION when there is no collection.
     */
    ECode Constructor(
        /* [in] */ ICollection* c);

    //---- IDeque ----------------------------------------------------------

    ECode AddFirst(
        /* [in] */ IInterface* e) override;

    ECode AddLast(
        /* [in] */ IInterface* e) override;

    ECode GetFirst(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode GetLast(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode GetDescendingIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

    ECode OfferFirst(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode OfferLast(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode PeekFirst(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode PeekLast(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode PollFirst(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode PollLast(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode Pop(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode Push(
        /* [in] */ IInterface* e) override;

    ECode RemoveFirst(
        /* [out] */ IInterface** e = nullptr) override;

    ECode RemoveLast(
        /* [out] */ IInterface** e = nullptr) override;

    ECode RemoveFirstOccurrence(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode RemoveLastOccurrence(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    //---- IQueue ----------------------------------------------------------

    ECode Add(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Element(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode Offer(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Peek(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode Poll(
        /* [out] */ AutoPtr<IInterface>& e) override;

    ECode Remove(
        /* [out] */ IInterface** e = nullptr) override;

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

    ECode AddAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Clear() override;

private:
    /**
     * How many elements it can hold as it stands.
     */
    Integer Capacity() const;

    /**
     * Makes room for wanted elements, doubling the array until it is big
     * enough and laying what is held out from the first slot again.
     */
    ECode EnsureCapacity(
        /* [in] */ Integer wanted);

    /**
     * Where the element that is the given number of steps from the head
     * stands; steps must be less than the size.
     */
    Integer SlotOf(
        /* [in] */ Integer steps) const;

    /**
     * Lets the element in at the tail, without asking whether it is null.
     */
    ECode LetInLast(
        /* [in] */ IInterface* e);

    /**
     * Lets the element in at the head, without asking whether it is null.
     */
    ECode LetInFirst(
        /* [in] */ IInterface* e);

    /**
     * Takes the element at the head out, or answers a null handle when there
     * is nothing there.
     */
    AutoPtr<IInterface> TakeOutFirst();

    /**
     * Takes the element at the tail out, or answers a null handle when there
     * is nothing there.
     */
    AutoPtr<IInterface> TakeOutLast();

    /**
     * Walks from the head to the tail, or from the tail to the head when
     * descending, and counts the steps that come to the given number.
     */
    ECode WhereIs(
        /* [in] */ IInterface* obj,
        /* [in] */ Boolean descending,
        /* [out] */ Integer& steps,
        /* [out] */ Boolean& found);

    /**
     * Takes out the element the given number of steps from the head.
     */
    ECode RemoveAt(
        /* [in] */ Integer steps);

private:
    /**
     * What is held, used as a ring: the head of the deque stands at mHead and
     * the elements follow it, wrapping round at the end of the array. There is
     * always a slot left for the next element to be let in.
     */
    std::vector<AutoPtr<IInterface>> mElements;

    Integer mHead = 0;

    Integer mSize = 0;

    Integer mModCount = 0;
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_ARRAYDEQUE_H_
