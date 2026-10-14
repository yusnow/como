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

#ifndef COMO_UTIL_CONCURRENT_LINKEDTRANSFERQUEUE_H_
#define COMO_UTIL_CONCURRENT_LINKEDTRANSFERQUEUE_H_

#include "como/util/AbstractQueue.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.IIterator.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.ITransferQueue.h"
#include <comosp.h>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <vector>

namespace como {
namespace util {
namespace concurrent {

/**
 * A queue with no end that hands an element straight over to a thread that is
 * waiting for one, the counterpart of
 * java.util.concurrent.LinkedTransferQueue.
 *
 * Two things are kept apart in it: the elements that are in it, in the order
 * they went in, and the threads that are waiting to take one out. What is
 * handed over goes to a waiting thread there and then and never stands in the
 * queue at all; what nobody is waiting for goes to the tail and is waited
 * for, and what is not handed over in the end - because the time ran out, or
 * because an interrupt came - is taken back out of the queue, which is what
 * java's own queue does.
 *
 * What ends such a wait is the taking of that element and not the coming of a
 * thread that waits: a thread that takes the head of the queue without ever
 * having waited ends it too, and the elements are taken in the order they
 * stand in, so an element that went in earlier is taken first.
 *
 * Nothing in it waits for room, since it has no end: every call that puts
 * something in answers true. Every call that waits lets an interrupt end it,
 * the way java answers InterruptedException, and leaves the queue as it was.
 * None of these queues holds nothing as an element.
 *
 * What is answered about how many elements are in it, and about how many
 * threads are waiting for one, is answered as it is at that moment and is
 * counted under the same lock, which is more than java promises: java's own
 * queue says its count of the elements is not to be trusted while other
 * threads work on it.
 */
class COM_PUBLIC LinkedTransferQueue
    : public AbstractQueue
    , public ITransferQueue
    , public IBlockingQueue
{
public:
    COMO_INTERFACE_DECL();

    /** A queue that holds nothing, and that nobody is waiting at. */
    ECode Constructor();

    /**
     * A queue holding the elements of c, in the order its iterator answers
     * them.
     *
     * Returns E_NULL_POINTER_EXCEPTION when c is null or holds a null
     * element.
     */
    ECode Constructor(
        /* [in] */ ICollection* c);

    //---- ITransferQueue -------------------------------------------------

    ECode Transfer(
        /* [in] */ IInterface* e) override;

    ECode TryTransfer(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* transferred = nullptr) override;

    ECode TryTransfer(
        /* [in] */ IInterface* e,
        /* [in] */ Long timeout,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Boolean* transferred = nullptr) override;

    ECode HasWaitingConsumer(
        /* [out] */ Boolean& waiting) override;

    ECode GetWaitingConsumerCount(
        /* [out] */ Integer& count) override;

    //---- IBlockingQueue -------------------------------------------------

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

    //---- IQueue ---------------------------------------------------------

    /**
     * Puts e at the tail of the queue. What goes in never waits for room, so
     * this is the same call as Offer, and it is answered here rather than
     * left to AbstractQueue: java's own queue answers NullPointerException
     * for a null element, and AbstractQueue would answer IllegalStateException
     * - which is the answer for a queue that has no room, and this one never
     * has no room.
     */
    ECode Add(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Offer(
        /* [in] */ IInterface* e,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Peek(
        /* [out] */ AutoPtr<IInterface>& head) override;

    ECode Poll(
        /* [out] */ AutoPtr<IInterface>& head) override;

    //---- ICollection ---------------------------------------------------

    ECode GetSize(
        /* [out] */ Integer& size) override;

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override;

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override;

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override;

    ECode Remove(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode Clear() override;

    ECode ContainsAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean& result) override;

    ECode RemoveAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode RetainAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override;

    ECode ToArray(
        /* [out, callee] */ Array<IInterface*>** objs) override;

    ECode ToArray(
        /* [in] */ const InterfaceID& iid,
        /* [out, callee] */ Array<IInterface*>** objs) override;

private:
    /**
     * What a thread that is waiting to take one out is waiting in. It is that
     * thread's own, and it is taken out of the queue of waiters before the
     * thread leaves, whichever way it leaves.
     */
    struct Waiter
    {
        /** What a thread that came to hand one over left for this one. */
        AutoPtr<IInterface> mBrought;

        /** Set by the one that came and met this one. */
        Boolean mMet = false;
    };

    /**
     * What a thread that handed an element over and is waiting for somebody
     * to take it waits in. It outlives the element it belongs to, so that
     * the thread that is waiting for it has somewhere to look even after the
     * element has been taken out of the queue.
     */
    struct Handing
    {
        /** Set by the thread that took the element out of the queue. */
        Boolean mTaken = false;
    };

    /** An element in the queue, and who is waiting for it to be taken. */
    struct Entry
    {
        AutoPtr<IInterface> mElement;

        /**
         * The one waiting for this element to be taken, or nothing when the
         * element was put in without anybody waiting for it. It is not held
         * here: it belongs to the thread that handed the element over, which
         * is the only one that ever lets it go.
         */
        Handing* mHanding = nullptr;
    };

    /**
     * Gives e to a thread that is waiting for one, if one is waiting at this
     * very moment, and answers whether that happened. Nothing is put in the
     * queue either way. The mutex is held by the caller.
     */
    Boolean HandToAWaiter(
        /* [in] */ IInterface* e);

    /**
     * Stops waiting: the waiter is taken out of the queue of waiters, so that
     * no thread that comes to hand one over later hands it to a thread that
     * is gone. The mutex is held by the caller.
     */
    void StopWaiting(
        /* [in] */ Waiter& mine);

    /**
     * Takes an element back out of the queue: the hand over it belonged to is
     * over, and what was brought is not left standing in the queue. The
     * mutex is held by the caller.
     */
    void TakeItBackOut(
        /* [in] */ Handing* handing);

    /**
     * Comes to this queue to take an element out, and waits for one when
     * there is none: for ever when nanos is negative, not at all when it is
     * nothing, and no longer than nanos nanoseconds when it is positive.
     */
    ECode TakeOut(
        /* [out] */ AutoPtr<IInterface>& head,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ Boolean& taken);

    /**
     * Comes to this queue to hand e over to a thread that is waiting for one,
     * and when nobody is waiting either leaves it alone (when nanos is
     * nothing) or puts it at the tail of the queue and waits for somebody to
     * take it (for ever when nanos is negative, and no longer than nanos
     * nanoseconds when it is positive).
     */
    ECode HandOver(
        /* [in] */ IInterface* e,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ Boolean& handed);

    /**
     * Waits one slice for something to change, and answers whether the wait
     * itself is over: only the running out of the time ends it, a slice
     * ending does not.
     */
    Boolean WaitASlice(
        /* [in] */ std::condition_variable_any& until,
        /* [in] */ std::unique_lock<std::timed_mutex>& guard,
        /* [in] */ Boolean interruptible,
        /* [in] */ Boolean timed,
        /* [in] */ std::chrono::steady_clock::time_point deadline);

    /** A walk over a copy of what the queue held when the walk was asked for. */
    class Itr
        : public LightRefBase
        , public IIterator
    {
    public:
        COMO_INTERFACE_DECL();

        Itr(
            /* [in] */ LinkedTransferQueue* owner,
            /* [in] */ std::vector<AutoPtr<IInterface>>& snapshot)
            : mOwner(owner)
            , mCursor(0)
        {
            for (AutoPtr<IInterface>& e : snapshot) {
                mSnapshot.push_back(e);
            }
        }

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

    private:
        LinkedTransferQueue* mOwner;
        std::vector<AutoPtr<IInterface>> mSnapshot;
        Integer mCursor;
        AutoPtr<IInterface> mLastHandedOut;
    };

private:
    mutable std::timed_mutex mMutex;

    /** Woken when something is put in, taken out, or handed over. */
    std::condition_variable_any mMightChange;

    /** What is in the queue, in the order it went in. */
    std::deque<Entry> mElements;

    /** The threads waiting to take one out, in the order they came. */
    std::vector<Waiter*> mWaiters;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_LINKEDTRANSFERQUEUE_H_
