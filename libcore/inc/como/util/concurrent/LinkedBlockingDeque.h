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

#ifndef COMO_UTIL_CONCURRENT_LINKEDBLOCKINGDEQUE_H_
#define COMO_UTIL_CONCURRENT_LINKEDBLOCKINGDEQUE_H_

#include "como/util/AbstractQueue.h"
#include "como.util.IDeque.h"
#include "como.util.IIterator.h"
#include "como.util.concurrent.IBlockingDeque.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.concurrent.ITimeUnit.h"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <vector>

namespace como {
namespace util {
namespace concurrent {

/**
 * A deque that waits: an element may go in at either end and come out at
 * either end, what goes in waits for room and what comes out waits for
 * something to be there. It answers the deque contract as well - the calls of
 * IDeque are those of a deque that does not wait, and this is the part on top
 * of them.
 *
 * How much it holds is told at its making: one made with a capacity holds no
 * more than that many, one made without holds as much as an Integer can count,
 * and room for none would be a deque nothing could ever go into, which is what
 * java.util.concurrent refuses too. It cannot be made fair: java's
 * java.util.concurrent.LinkedBlockingDeque has no such choice either.
 *
 * Elements are held in the order they went in at the end they went in at, and
 * answered in that order from that end. Every call that waits lets an interrupt
 * end it, and leaves the deque as it was: an element that had not gone in when
 * the interrupt came has not gone in. None of these deques holds nothing as an
 * element.
 *
 * What is not the same as in java is that java takes and puts through one lock
 * while this one takes and puts through a mutex and two conditions: the calls
 * are the same to look at and answer the same things.
 */
class COM_PUBLIC LinkedBlockingDeque
    : public AbstractQueue
    , public IDeque
    , public IBlockingQueue
    , public IBlockingDeque
{
public:
    COMO_INTERFACE_DECL();

    /**
     * A deque that holds as much as an Integer can count.
     */
    ECode Constructor();

    /**
     * A deque that holds no more than capacity elements.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when capacity is not positive.
     */
    ECode Constructor(
        /* [in] */ Integer capacity);

    /**
     * A deque that holds as much as an Integer can count and that holds, in
     * the order the collection walks them, what the collection holds.
     *
     * Returns E_NULL_POINTER_EXCEPTION when the collection, or an element of
     * it, is null.
     */
    ECode Constructor(
        /* [in] */ ICollection* c);

    //---- IBlockingDeque --------------------------------------------------

    ECode PutFirst(
        /* [in] */ IInterface* e) override;

    ECode PutLast(
        /* [in] */ IInterface* e) override;

    ECode TakeFirst(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode TakeLast(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode OfferFirst(
        /* [in] */ IInterface* e,
        /* [in] */ Long timeout,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode OfferLast(
        /* [in] */ IInterface* e,
        /* [in] */ Long timeout,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode PollFirst(
        /* [in] */ Long timeout,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode PollLast(
        /* [in] */ Long timeout,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ AutoPtr<IInterface>& head) override;

    //---- IBlockingQueue --------------------------------------------------

    ECode Put(
        /* [in] */ IInterface* e) override;

    ECode Offer(
        /* [in] */ IInterface* e,
        /* [in] */ Long timeout,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Take(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode Poll(
        /* [in] */ Long timeout,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode RemainingCapacity(
        /* [out] */ Integer& capacity) override;

    ECode DrainTo(
        /* [in] */ ICollection* c,
        /* [out] */ Integer* number = nullptr) override;

    ECode DrainTo(
        /* [in] */ ICollection* c,
        /* [in] */ Integer maxElements,
        /* [out] */ Integer* number = nullptr) override;

    //---- IDeque ----------------------------------------------------------

    ECode Add(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override;

    ECode Element(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode AddFirst(
        /* [in] */ IInterface* e) override;

    ECode AddLast(
        /* [in] */ IInterface* e) override;

    ECode Offer(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode OfferFirst(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode OfferLast(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Peek(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode PeekFirst(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode PeekLast(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode Poll(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode PollFirst(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode PollLast(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode Pop(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode Push(
        /* [in] */ IInterface* e) override;

    ECode GetFirst(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode GetLast(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode Remove(
        /* [out] */ IInterface** e = nullptr) override;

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

    ECode GetDescendingIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

    //---- ICollection -----------------------------------------------------

    ECode GetSize(
        /* [out] */ Integer& size) override;

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

    ECode Remove(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* changed = nullptr) override;

private:
    /**
     * Puts an element in at the head when first is true and at the tail when
     * it is false, waiting while there is no room for it. The mutex is taken by
     * this call and let go of before it answers. A nanos of nothing is asking
     * once, there and then; more than nothing is a deadline; and less than
     * nothing is a wait without end, which only a call that may be interrupted
     * is given.
     */
    ECode PutInAt(
        /* [in] */ IInterface* e,
        /* [in] */ Boolean first,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ Boolean& put);

    /**
     * Takes an element out at the head when first is true and at the tail when
     * it is false, waiting while there is none. The same three ways of waiting
     * as PutInAt.
     */
    ECode TakeOutAt(
        /* [in] */ Boolean first,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ AutoPtr<IInterface>& head,
        /* [out] */ Boolean& taken);

    /**
     * Whether there is room for one more, or one to take out. The mutex is
     * held by the caller.
     */
    Boolean CanPutIn();

    Boolean CanTakeOut();

    /**
     * Waits on the condition for one slice, and answers whether the time it was
     * given ran out - a slice ending is not the wait ending, only the deadline
     * is. The mutex is held by the caller, which is what lets it wait.
     */
    Boolean WaitASlice(
        /* [in] */ std::condition_variable_any& until,
        /* [in] */ std::unique_lock<std::timed_mutex>& guard,
        /* [in] */ Boolean interruptible,
        /* [in] */ Boolean timed,
        /* [in] */ std::chrono::steady_clock::time_point deadline);

    /**
     * Answers a walk over what is in the deque when it is asked for, from the
     * head to the tail or, when backwards is true, from the tail to the head.
     */
    AutoPtr<IIterator> WalkOver(
        /* [in] */ Boolean backwards);

private:
    class Itr
        : public LightRefBase
        , public IIterator
    {
    public:
        Itr(
            /* [in] */ std::vector<AutoPtr<IInterface>>& snapshot,
            /* [in] */ IInterface* deque);

        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

    private:
        std::vector<AutoPtr<IInterface>> mSnapshot;
        size_t mCursor;

        /** The deque this walk was asked of: taking something out goes there. */
        AutoPtr<IInterface> mDeque;

        /** The place in the snapshot the walk handed out last, or -1. */
        Integer mLastRet = -1;
    };

private:
    /** A mutex that can be waited for with a deadline, which asking for no
     * longer than a stretch of time needs. */
    std::timed_mutex mMutex;

    /** Woken when an element went in, and when one came out. */
    std::condition_variable_any mNotEmpty;
    std::condition_variable_any mNotFull;

    std::deque<AutoPtr<IInterface>> mElements;

    Integer mCapacity;
};

}
}
}

#endif // COMO_UTIL_CONCURRENT_LINKEDBLOCKINGDEQUE_H_
