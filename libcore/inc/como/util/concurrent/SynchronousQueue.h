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

#ifndef __COMO_UTIL_CONCURRENT_SYNCHRONOUSQUEUE_H__
#define __COMO_UTIL_CONCURRENT_SYNCHRONOUSQUEUE_H__

#include "como/util/AbstractQueue.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.IIterator.h"
#include <condition_variable>
#include <mutex>
#include <vector>

namespace como {
namespace util {
namespace concurrent {

/**
 * A queue that holds nothing at all, the counterpart of
 * java.util.concurrent.SynchronousQueue: what one thread puts in has to be
 * taken by another there and then, and neither of them goes on until that has
 * happened.
 *
 * What it is for is handing a thing straight from one thread to another with
 * nothing kept in between, which is what a pool of threads that grows as it
 * is needed takes its work from.
 *
 * What it answers is what the interface asks of a queue, and it is answered as
 * a queue that is always empty: nothing is ever held, so Peek is answered with
 * nothing, what is asked of it as a collection - whether it holds this, taking
 * this out of it, walking it, pouring it into another - is answered as of one
 * that is empty, and room left in it is always none. Putting in and taking out
 * are two halves of one thing: the one that comes first waits for the other.
 *
 * A fair one meets the thread that has waited longest, which is what java's
 * SynchronousQueue(true) does; one that is not leaves who is met by whom to
 * whoever comes, and is what java makes when it is given nothing.
 *
 * Every call that waits lets an interrupt end it, the way java answers
 * InterruptedException, and leaves the queue as it was. Nothing is held as an
 * element: a call to put in nothing is refused, as it is in java.
 */
class COM_PUBLIC SynchronousQueue
    : public AbstractQueue
    , public IBlockingQueue
{
public:
    COMO_INTERFACE_DECL();

    /**
     * One that is not fair.
     */
    ECode Constructor();

    /**
     * One that is fair when fair is true.
     */
    ECode Constructor(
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
     * One thread waiting to be met, with what it brought or what it was
     * handed. A waiter is kept by the thread that is waiting and not by the
     * queue: the one that comes and meets it writes here and wakes it, and it
     * reads what was written for it out of its own record - never out of a
     * place that another meeting may have taken by then.
     */
    struct Waiter
    {
        /**
         * What the thread that came to put in brought, and what the thread
         * that came to take out was handed.
         */
        AutoPtr<IInterface> mBrought;

        /**
         * Whether this one came to put in, as opposed to take out.
         */
        Boolean mForPutting;

        /**
         * Set by the one that came and met this one, and it is the only thing
         * this one waits for.
         */
        Boolean mMet = false;
    };

    /**
     * Comes to this queue to put e in (when putting is true) or to take
     * something out of it, and either meets a thread that was waiting for it
     * there and then, or waits for one to come - for ever when nanos is
     * negative, not at all when it is nothing, and no longer than nanos
     * nanoseconds when it is positive.
     *
     * met is answered as whether the meeting happened, and head as what was
     * taken out when it was a taking.
     */
    ECode Meet(
        /* [in] */ IInterface* e,
        /* [in] */ Boolean putting,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ AutoPtr<IInterface>& head,
        /* [out] */ Boolean& met);

    /**
     * The waiter of a thread that is waiting to be met on the other side, or
     * nothing when there is none. Which of them it is - the one that waited
     * longest, or the one that came last - is what being fair means. The
     * mutex is held by the caller, and the waiter is not taken out of the
     * queue of waiters here.
     */
    Waiter* WhoIsWaiting(
        /* [in] */ Boolean putting);

private:
    /**
     * A walk over nothing, which is what walking a queue that holds nothing
     * is: it is answered to a caller that asks for one, and it is over before
     * it begins.
     */
    class EmptyItr
        : public LightRefBase
        , public IIterator
    {
    public:
        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;
    };

private:
    std::mutex mMutex;

    /** Woken when a thread has been met. */
    std::condition_variable mMet;

    /**
     * The threads waiting to be met, in the order they came.
     */
    std::vector<Waiter*> mWaiting;

    Boolean mFair = false;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // __COMO_UTIL_CONCURRENT_SYNCHRONOUSQUEUE_H__
