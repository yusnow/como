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
#include "como/util/concurrent/BlockingQueue.h"

#include "como/core/Thread.h"
#include "como/util/CArrayList.h"

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IThread;
using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(BlockingQueue, AbstractQueue, IBlockingQueue);

ECode BlockingQueue::Constructor()
{
    return Constructor(IInteger::MAX_VALUE, false);
}

ECode BlockingQueue::Constructor(
    /* [in] */ Integer capacity)
{
    return Constructor(capacity, false);
}

ECode BlockingQueue::Constructor(
    /* [in] */ Integer capacity,
    /* [in] */ Boolean fair)
{
    // Room for none would be a queue nothing could ever go into, which is
    // what java.util.concurrent.ArrayBlockingQueue refuses too.
    if (capacity <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mCapacity = capacity;
    mFair = fair;
    mPutNextTicket = 0;
    mPutServing = 0;
    mTakeNextTicket = 0;
    mTakeServing = 0;
    return NOERROR;
}

//---- IBlockingQueue ------------------------------------------------------

ECode BlockingQueue::Put(
    /* [in] */ IInterface* e)
{
    Boolean put = false;
    return PutIn(e, true, -1, put);
}

ECode BlockingQueue::Offer(
    /* [in] */ IInterface* e,
    /* [in] */ Long timeout,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(timeout, nanos));

    // A time that is not positive is no error and no wait: it is asked once,
    // there and then, which is what java.util.concurrent.BlockingQueue.offer
    // does.
    Boolean put = false;
    ECode ec = PutIn(e, true, nanos > 0 ? nanos : 0, put);
    if (nullptr != changed) {
        *changed = put;
    }
    return ec;
}

ECode BlockingQueue::Take(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOut(head, true, -1, taken);
}

ECode BlockingQueue::Poll(
    /* [in] */ Long timeout,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ AutoPtr<IInterface>& head)
{
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(timeout, nanos));

    Boolean taken = false;
    return TakeOut(head, true, nanos > 0 ? nanos : 0, taken);
}

ECode BlockingQueue::RemainingCapacity(
    /* [out] */ Integer& capacity)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    capacity = mCapacity - (Integer)mElements.size();
    return NOERROR;
}

ECode BlockingQueue::DrainTo(
    /* [in] */ ICollection* c,
    /* [out] */ Integer* number)
{
    return DrainTo(c, IInteger::MAX_VALUE, number);
}

ECode BlockingQueue::DrainTo(
    /* [in] */ ICollection* c,
    /* [in] */ Integer maxElements,
    /* [out] */ Integer* number)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (c == (ICollection*)this) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (maxElements <= 0) {
        if (nullptr != number) {
            *number = 0;
        }
        return NOERROR;
    }

    Integer drained = 0;
    {
        std::unique_lock<std::timed_mutex> guard(mMutex);

        // Nothing is waited for: what is in there now is taken and no more,
        // which is what java.util.concurrent.BlockingQueue.drainTo does.
        while (!mElements.empty() && drained < maxElements) {
            AutoPtr<IInterface> e = mElements.front();
            mElements.pop_front();
            drained++;

            Boolean changed = false;
            ECode ec = c->Add(e, &changed);
            if (FAILED(ec)) {
                // What could not go into the collection is put back at the
                // head of the queue, in the order it came out in.
                mElements.push_front(e);
                drained--;
                if (drained > 0) {
                    mNotFull.notify_all();
                }
                return ec;
            }
        }

        if (drained > 0) {
            mNotFull.notify_all();
        }
    }

    if (nullptr != number) {
        *number = drained;
    }
    return NOERROR;
}

//---- IQueue --------------------------------------------------------------

ECode BlockingQueue::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Boolean put = false;
    ECode ec = PutIn(e, false, 0, put);
    if (nullptr != changed) {
        *changed = put;
    }
    return ec;
}

ECode BlockingQueue::Peek(
    /* [out] */ AutoPtr<IInterface>& head)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    head = mElements.empty() ? nullptr : mElements.front();
    return NOERROR;
}

ECode BlockingQueue::Poll(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOut(head, false, 0, taken);
}

//---- ICollection ---------------------------------------------------------

ECode BlockingQueue::GetSize(
    /* [out] */ Integer& size)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    size = (Integer)mElements.size();
    return NOERROR;
}

ECode BlockingQueue::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    std::vector<AutoPtr<IInterface>> snapshot;
    {
        std::unique_lock<std::timed_mutex> guard(mMutex);
        for (AutoPtr<IInterface>& e : mElements) {
            snapshot.push_back(e);
        }
    }

    // A walk over what was in the queue when it was asked for: what goes in
    // or comes out afterwards is none of its business, which is what
    // java.util.concurrent calls a weakly consistent iterator.
    it = new Itr((IBlockingQueue*)this, snapshot);
    return NOERROR;
}

ECode BlockingQueue::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    Boolean removed = false;
    for (auto at = mElements.begin(); at != mElements.end(); ++at) {
        AutoPtr<IInterface> e = *at;
        // The same test a list in this library makes when it looks for an
        // element: Object::Equals, which is what ArrayList uses.
        if (Object::Equals(obj, e)) {
            mElements.erase(at);
            removed = true;
            break;
        }
    }

    if (removed) {
        mNotFull.notify_all();
    }
    if (nullptr != changed) {
        *changed = removed;
    }
    return NOERROR;
}

//---- What waiting is -----------------------------------------------------

ECode BlockingQueue::PutIn(
    /* [in] */ IInterface* e,
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [out] */ Boolean& put)
{
    put = false;
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    /**
     * An interrupt is asked about before anything is done, not only once this
     * call has found that it has to wait: java's put, take and the two calls
     * that are given a time take the lock interruptibly, so a thread that came
     * to them already interrupted is answered with
     * E_INTERRUPTED_EXCEPTION even when there was room to put in. Looking for
     * the interrupt only inside the wait answered the element - or took what
     * was put in - and said nothing about the interrupt at all.
     *
     * Asking once, there and then (offer and poll without a time) is not a
     * call that waits, and java does not end it with an interrupt either: it
     * comes here with interruptible false.
     */
    if (interruptible && Thread::Interrupted()) {
        return E_INTERRUPTED_EXCEPTION;
    }

    // A nanos of nothing is asking once, there and then; more than nothing
    // is a deadline; less than nothing waits for ever.
    Boolean timed = (nanos > 0);
    Boolean once = (0 == nanos);
    std::chrono::steady_clock::time_point deadline;
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    // Being asked once, there and then, is about the room in the queue, not
    // about the lock: what cannot be waited for is a place in the queue, and
    // waiting for the lock is nobody's answer to anything. Taking the lock
    // with try_lock here made offer answer "no" whenever another thread
    // happened to be holding it, which is not a full queue.
    std::unique_lock<std::timed_mutex> guard(mMutex, std::defer_lock);
    if (once) {
        guard.lock();
    }
    else if (timed) {
        if (!guard.try_lock_until(deadline)) {
            return NOERROR;
        }
    }
    else {
        guard.lock();
    }

    Long ticket = mFair ? mPutNextTicket++ : 0;
    while (!CanPutIn(ticket)) {
        if (once) {
            break;
        }
        if (interruptible && Thread::Interrupted()) {
            Leave(mPutServing, ticket, mPutDeparted);
            return E_INTERRUPTED_EXCEPTION;
        }
        if (WaitASlice(mNotFull, guard, interruptible, timed, deadline)) {
            break;
        }
    }

    put = CanPutIn(ticket);
    Leave(mPutServing, ticket, mPutDeparted);
    if (put) {
        mElements.push_back(e);
        mNotEmpty.notify_all();
    }
    return NOERROR;
}

ECode BlockingQueue::TakeOut(
    /* [out] */ AutoPtr<IInterface>& head,
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [out] */ Boolean& taken)
{
    taken = false;
    head = nullptr;

    // The same as putting in: a thread that came here already interrupted is
    // answered with E_INTERRUPTED_EXCEPTION even when there was something to
    // take out, which is what java's take does.
    if (interruptible && Thread::Interrupted()) {
        return E_INTERRUPTED_EXCEPTION;
    }

    Boolean timed = (nanos > 0);
    Boolean once = (0 == nanos);
    std::chrono::steady_clock::time_point deadline;
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    // Being asked once, there and then, is about the room in the queue, not
    // about the lock: what cannot be waited for is a place in the queue, and
    // waiting for the lock is nobody's answer to anything. Taking the lock
    // with try_lock here made offer answer "no" whenever another thread
    // happened to be holding it, which is not a full queue.
    std::unique_lock<std::timed_mutex> guard(mMutex, std::defer_lock);
    if (once) {
        guard.lock();
    }
    else if (timed) {
        if (!guard.try_lock_until(deadline)) {
            return NOERROR;
        }
    }
    else {
        guard.lock();
    }

    Long ticket = mFair ? mTakeNextTicket++ : 0;
    while (!CanTakeOut(ticket)) {
        if (once) {
            break;
        }
        if (interruptible && Thread::Interrupted()) {
            Leave(mTakeServing, ticket, mTakeDeparted);
            return E_INTERRUPTED_EXCEPTION;
        }
        if (WaitASlice(mNotEmpty, guard, interruptible, timed, deadline)) {
            break;
        }
    }

    taken = CanTakeOut(ticket);
    Leave(mTakeServing, ticket, mTakeDeparted);
    if (taken) {
        head = mElements.front();
        mElements.pop_front();
        mNotFull.notify_all();
    }
    return NOERROR;
}

Boolean BlockingQueue::CanPutIn(
    /* [in] */ Long ticket)
{
    if ((Integer)mElements.size() >= mCapacity) {
        return false;
    }
    return !mFair || mPutServing == ticket;
}

Boolean BlockingQueue::CanTakeOut(
    /* [in] */ Long ticket)
{
    if (mElements.empty()) {
        return false;
    }
    return !mFair || mTakeServing == ticket;
}

void BlockingQueue::Leave(
    /* [in] */ Long& serving,
    /* [in] */ Long ticket,
    /* [in] */ std::set<Long>& departed)
{
    if (!mFair) {
        return;
    }
    if (serving == ticket) {
        // It was this thread's turn: hand it on, and on past every thread that
        // left before its own turn came, so that the turn is never kept for a
        // thread that has gone.
        serving = ticket + 1;
        while (departed.erase(serving) > 0) {
            serving++;
        }
    }
    else if (serving < ticket) {
        // This thread is behind the one whose turn it is: going away leaves a
        // ticket that the turn has to step over when it gets there.
        departed.insert(ticket);
    }
}

Boolean BlockingQueue::WaitASlice(
    /* [in] */ std::condition_variable_any& until,
    /* [in] */ std::unique_lock<std::timed_mutex>& guard,
    /* [in] */ Boolean interruptible,
    /* [in] */ Boolean timed,
    /* [in] */ std::chrono::steady_clock::time_point deadline)
{
    // An interrupt cannot wake a thread that waits on a condition variable,
    // so a wait that can be interrupted looks up now and then. A millisecond
    // is short enough that an interrupt is not sat on, and long enough that
    // waiting costs nothing.
    std::chrono::steady_clock::time_point now =
            std::chrono::steady_clock::now();
    std::chrono::steady_clock::time_point untilThen = deadline;
    if (!timed || (interruptible &&
            (deadline - now) > std::chrono::milliseconds(1))) {
        untilThen = now + std::chrono::milliseconds(1);
    }

    if (std::cv_status::timeout == until.wait_until(guard, untilThen)) {
        return timed && untilThen >= deadline;
    }
    return false;
}

//---- The walk over a queue -----------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(BlockingQueue::Itr, LightRefBase, IIterator);

BlockingQueue::Itr::Itr(
    /* [in] */ IInterface* queue,
    /* [in] */ std::vector<AutoPtr<IInterface>>& snapshot)
    : mQueue(queue)
    , mCursor(0)
    , mLastRet(-1)
{
    for (AutoPtr<IInterface>& e : snapshot) {
        mSnapshot.push_back(e);
    }
}

ECode BlockingQueue::Itr::HasNext(
    /* [out] */ Boolean& result)
{
    result = (mCursor < mSnapshot.size());
    return NOERROR;
}

ECode BlockingQueue::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    if (mCursor >= mSnapshot.size()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mLastRet = (Integer)mCursor;
    object = mSnapshot[mCursor++];
    return NOERROR;
}

ECode BlockingQueue::Itr::Remove()
{
    // What the walk handed out last is taken out of the queue itself, which is
    // what java.util.concurrent asks of a walk over one of its queues: the walk
    // is weakly consistent, but taking out by way of it is taking out.
    if (mLastRet < 0) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    AutoPtr<IInterface> gone = mSnapshot[mLastRet];
    mLastRet = -1;

    ICollection* held = ICollection::Probe(mQueue.Get());
    if (nullptr == held) {
        return NOERROR;
    }
    Boolean removed = false;
    return held->Remove(gone, &removed);
}

}
}
}
