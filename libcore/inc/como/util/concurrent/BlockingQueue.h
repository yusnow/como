/*
 * Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#ifndef __COMO_UTIL_CONCURRENT_BLOCKINGQUEUE_H__
#define __COMO_UTIL_CONCURRENT_BLOCKINGQUEUE_H__

#include "como/util/AbstractQueue.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.IIterator.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.core.IThread.h"
#include <condition_variable>
#include <deque>
#include <set>
#include <mutex>
#include <vector>

using como::core::IThread;

namespace como {
namespace util {
namespace concurrent {

/**
 * A queue that waits: what goes in waits for room and what comes out waits
 * for something to be there. It answers the queue contract as well - the
 * calls of IQueue are those of a queue that does not wait, and this is the
 * part on top of them.
 *
 * Both CArrayBlockingQueue and CLinkedBlockingQueue are served by this one
 * implementation, which is told at its making how much it may hold and
 * whether it is to be fair: how the two of them differ in java is how much
 * they hold by default (a linked one has no end unless it is given one, an
 * array one must be told) and that only the array one can be made fair. What
 * is not the same as in java is that java takes and puts through two
 * different locks at once, while this one takes and puts through the same:
 * the calls are the same to look at and answer the same things, but a thread
 * that puts cannot move while another takes.
 *
 * Elements are held in the order they went in and answered in that order.
 * Every call that waits lets an interrupt end it, and leaves the queue as it
 * was: an element that had not gone in when the interrupt came has not gone
 * in. None of these queues holds nothing as an element.
 *
 * A fair one hands the room or the element to the thread that has waited
 * longest for it, each way on its own: waiting to put in and waiting to take
 * out are two queues, and being first in one of them says nothing about the
 * other.
 */
class COM_PUBLIC BlockingQueue
    : public AbstractQueue
    , public IBlockingQueue
{
public:
    COMO_INTERFACE_DECL();

    /**
     * A queue that holds as much as an Integer can count, and is not fair:
     * what CLinkedBlockingQueue is made as when it is given nothing.
     */
    ECode Constructor();

    /**
     * A queue that holds no more than capacity elements, and is not fair.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when capacity is not positive.
     */
    ECode Constructor(
        /* [in] */ Integer capacity);

    /**
     * A queue that holds no more than capacity elements, and is fair when
     * fair is true.
     *
     * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when capacity is not positive.
     */
    ECode Constructor(
        /* [in] */ Integer capacity,
        /* [in] */ Boolean fair);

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

    ECode Remove(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* changed = nullptr) override;

private:
    /**
     * Puts an element in, waiting while there is no room for it. The mutex is
     * taken by this call and let go of before it answers. A nanos of nothing
     * is asking once, there and then; more than nothing is a deadline; and
     * the waiting is ended by an interrupt when interruptible is true.
     */
    ECode PutIn(
        /* [in] */ IInterface* e,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ Boolean& put);

    /**
     * Takes an element out, waiting while there is none. The same three ways
     * of waiting as PutIn.
     */
    ECode TakeOut(
        /* [out] */ AutoPtr<IInterface>& head,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ Boolean& taken);

    /**
     * Whether the thread holding ticket may go on: there has to be room (or
     * an element), and on a fair queue the ticket has to be the one being
     * served. The mutex is held by the caller.
     */
    Boolean CanPutIn(
        /* [in] */ Long ticket);

    Boolean CanTakeOut(
        /* [in] */ Long ticket);

    /**
     * Marks the thread that held ticket as gone, and moves the turn on when it
     * was that thread's turn - so that a fair queue neither keeps a turn for a
     * thread that has gone nor takes the turn of the thread in front of it.
     * departed is where the tickets of the threads that left before their turn
     * are kept until the turn comes to where they would have been served.
     */
    void Leave(
        /* [in] */ Long& serving,
        /* [in] */ Long ticket,
        /* [in] */ std::set<Long>& departed);

    /**
     * Waits on the condition for one slice, and answers whether the time it
     * was given ran out - a slice ending is not the wait ending, only the
     * deadline is. The mutex is held by the caller, which is what lets it
     * wait.
     */
    Boolean WaitASlice(
        /* [in] */ std::condition_variable_any& until,
        /* [in] */ std::unique_lock<std::timed_mutex>& guard,
        /* [in] */ Boolean interruptible,
        /* [in] */ Boolean timed,
        /* [in] */ std::chrono::steady_clock::time_point deadline);

private:
    class Itr
        : public LightRefBase
        , public IIterator
    {
    public:
        Itr(
            /* [in] */ IInterface* queue,
            /* [in] */ std::vector<AutoPtr<IInterface>>& snapshot);

        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

    private:
        /** The queue itself, held: what the walk takes out is taken out of it,
         * not out of the copy the walk was made over. */
        AutoPtr<IInterface> mQueue;

        std::vector<AutoPtr<IInterface>> mSnapshot;

        size_t mCursor;

        /** Where in the walk the thing that was handed out last stood, or -1
         * when there is no such thing: nothing has been handed out yet, or what
         * was handed out has been taken out already. */
        Integer mLastRet;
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
    Boolean mFair;

    /** A ticket for everyone waiting to put in, and one for everyone waiting
     * to take out, with the ticket each way is serving now. */
    Long mPutNextTicket;
    Long mPutServing;
    Long mTakeNextTicket;
    Long mTakeServing;

    /** The tickets of the threads that left the queue of putters (or of
     * takers) before their turn came, to be skipped when it does. */
    std::set<Long> mPutDeparted;
    std::set<Long> mTakeDeparted;
};

}
}
}

#endif // __COMO_UTIL_CONCURRENT_BLOCKINGQUEUE_H__
