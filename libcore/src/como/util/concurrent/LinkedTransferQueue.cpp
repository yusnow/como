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

#include "como/util/concurrent/LinkedTransferQueue.h"

#include "como/core/Thread.h"
#include "como.util.IIterator.h"

using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Thread;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_2(LinkedTransferQueue, AbstractQueue, ITransferQueue, IBlockingQueue);

ECode LinkedTransferQueue::Constructor()
{
    return NOERROR;
}

ECode LinkedTransferQueue::Constructor(
    /* [in] */ ICollection* c)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // One at a time and in the order they are answered, so a null element in
    // the middle of the collection is refused after the ones before it have
    // already gone in, which is what java's own constructor does.
    Boolean changed = false;
    return AddAll(c, &changed);
}

//---- ITransferQueue -----------------------------------------------------

ECode LinkedTransferQueue::Transfer(
    /* [in] */ IInterface* e)
{
    Boolean handed = false;
    return HandOver(e, true, -1, handed);
}

ECode LinkedTransferQueue::TryTransfer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* transferred)
{
    Boolean handed = false;
    FAIL_RETURN(HandOver(e, true, 0, handed));
    if (nullptr != transferred) {
        *transferred = handed;
    }
    return NOERROR;
}

ECode LinkedTransferQueue::TryTransfer(
    /* [in] */ IInterface* e,
    /* [in] */ Long timeout,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* transferred)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos = 0;
    FAIL_RETURN(unit->ToNanos(timeout, nanos));

    // A time that is not positive is no error and no wait: it is asked once,
    // there and then, which makes it the same call as the one without a time.
    Boolean handed = false;
    FAIL_RETURN(HandOver(e, true, nanos > 0 ? nanos : 0, handed));
    if (nullptr != transferred) {
        *transferred = handed;
    }
    return NOERROR;
}

ECode LinkedTransferQueue::HasWaitingConsumer(
    /* [out] */ Boolean& waiting)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    waiting = !mWaiters.empty();
    return NOERROR;
}

ECode LinkedTransferQueue::GetWaitingConsumerCount(
    /* [out] */ Integer& count)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    count = (Integer)mWaiters.size();
    return NOERROR;
}

//---- IBlockingQueue -----------------------------------------------------

ECode LinkedTransferQueue::Put(
    /* [in] */ IInterface* e)
{
    // A queue with no end never waits for room, so this is the same call as
    // putting in without waiting.
    return Offer(e);
}

ECode LinkedTransferQueue::Offer(
    /* [in] */ IInterface* e,
    /* [in] */ Long timeout,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr == unit) {
        // java's own queue pays no attention to the time or to the way of
        // counting it here, since it never waits, and answers true for a null
        // way of counting as well. This one keeps the contract that
        // IBlockingQueue declares in this library.
        return E_NULL_POINTER_EXCEPTION;
    }

    return Offer(e, changed);
}

ECode LinkedTransferQueue::Take(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOut(head, true, -1, taken);
}

ECode LinkedTransferQueue::Poll(
    /* [in] */ Long timeout,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ AutoPtr<IInterface>& head)
{
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos = 0;
    FAIL_RETURN(unit->ToNanos(timeout, nanos));

    Boolean taken = false;
    return TakeOut(head, true, nanos > 0 ? nanos : 0, taken);
}

ECode LinkedTransferQueue::RemainingCapacity(
    /* [out] */ Integer& capacity)
{
    // It has no end: there is no number of elements it would not take.
    capacity = IInteger::MAX_VALUE;
    return NOERROR;
}

ECode LinkedTransferQueue::DrainTo(
    /* [in] */ ICollection* c,
    /* [out] */ Integer* number)
{
    return DrainTo(c, IInteger::MAX_VALUE, number);
}

ECode LinkedTransferQueue::DrainTo(
    /* [in] */ ICollection* c,
    /* [in] */ Integer maxElements,
    /* [out] */ Integer* number)
{
    if (nullptr == number) {
        Integer drained = 0;
        return DrainTo(c, maxElements, &drained);
    }

    *number = 0;
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (c == (ICollection*)this) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (maxElements <= 0) {
        return NOERROR;
    }

    Integer drained = 0;
    {
        std::unique_lock<std::timed_mutex> guard(mMutex);

        // Nothing is waited for: what is in there now is taken and no more,
        // which is what java.util.concurrent.BlockingQueue.drainTo does.
        while (!mElements.empty() && drained < maxElements) {
            Entry entry = std::move(mElements.front());
            mElements.pop_front();
            drained++;

            if (nullptr != entry.mHanding) {
                // Taking it out of the queue is what ends that wait, whoever
                // does the taking.
                entry.mHanding->mTaken = true;
            }

            Boolean changed = false;
            ECode ec = c->Add(entry.mElement, &changed);
            if (FAILED(ec)) {
                // What could not go into the collection is put back at the
                // head of the queue, in the order it came out in.
                entry.mHanding = nullptr;
                mElements.push_front(std::move(entry));
                drained--;
                if (drained > 0) {
                    mMightChange.notify_all();
                }
                return ec;
            }
        }

        if (drained > 0) {
            mMightChange.notify_all();
        }
    }

    *number = drained;
    return NOERROR;
}

//---- IQueue -------------------------------------------------------------

ECode LinkedTransferQueue::Add(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    return Offer(e, changed);
}

ECode LinkedTransferQueue::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    {
        std::unique_lock<std::timed_mutex> guard(mMutex);

        Entry entry;
        entry.mElement = e;
        mElements.push_back(std::move(entry));
        mMightChange.notify_all();
    }

    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode LinkedTransferQueue::Peek(
    /* [out] */ AutoPtr<IInterface>& head)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    head = mElements.empty() ? nullptr : mElements.front().mElement;
    return NOERROR;
}

ECode LinkedTransferQueue::Poll(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOut(head, true, 0, taken);
}

//---- ICollection -------------------------------------------------------

ECode LinkedTransferQueue::GetSize(
    /* [out] */ Integer& size)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    size = (Integer)mElements.size();
    return NOERROR;
}

ECode LinkedTransferQueue::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    std::vector<AutoPtr<IInterface>> snapshot;
    {
        std::unique_lock<std::timed_mutex> guard(mMutex);
        for (Entry& entry : mElements) {
            snapshot.push_back(entry.mElement);
        }
    }

    it = new Itr(this, snapshot);
    if (nullptr == it) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

ECode LinkedTransferQueue::IsEmpty(
    /* [out] */ Boolean& empty)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    empty = mElements.empty();
    return NOERROR;
}

ECode LinkedTransferQueue::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    /**
     * A null handle is not in it and asking is not an error: nothing that a
     * queue never lets be put into it is ever in it.
     */
    if (nullptr == obj) {
        result = false;
        return NOERROR;
    }

    std::unique_lock<std::timed_mutex> guard(mMutex);

    for (Entry& entry : mElements) {
        if (Object::Equals(obj, entry.mElement)) {
            result = true;
            return NOERROR;
        }
    }
    result = false;
    return NOERROR;
}

ECode LinkedTransferQueue::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    if (nullptr == changed) {
        Boolean gone = false;
        return Remove(obj, &gone);
    }

    *changed = false;

    /**
     * A null handle is not in it and asking is not an error: taking out by
     * what it is equal to answers false for a null handle, which is what
     * java's own queue answers and what the other queue of this library
     * answers, rather than refusing the asking.
     */
    if (nullptr == obj) {
        return NOERROR;
    }

    std::unique_lock<std::timed_mutex> guard(mMutex);

    for (auto it = mElements.begin(); it != mElements.end(); ++it) {
        if (Object::Equals(obj, it->mElement)) {
            if (nullptr != it->mHanding) {
                // It is taken out of the queue, and that is what ends the
                // wait of whoever handed it over, even though nobody took it
                // out to use it.
                it->mHanding->mTaken = true;
            }
            mElements.erase(it);
            mMightChange.notify_all();
            *changed = true;
            return NOERROR;
        }
    }
    return NOERROR;
}

ECode LinkedTransferQueue::Clear()
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    for (Entry& entry : mElements) {
        if (nullptr != entry.mHanding) {
            // What is taken out of the queue this way counts as taken: the
            // thread that handed it over is waiting for it to leave the
            // queue, not for somebody to use it.
            entry.mHanding->mTaken = true;
        }
    }
    mElements.clear();
    mMightChange.notify_all();
    return NOERROR;
}

ECode LinkedTransferQueue::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return AbstractCollection::ContainsAll(c, result);
}

ECode LinkedTransferQueue::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::RemoveAll(c, changed);
}

ECode LinkedTransferQueue::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::RetainAll(c, changed);
}

ECode LinkedTransferQueue::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    std::vector<AutoPtr<IInterface>> snapshot;
    {
        std::unique_lock<std::timed_mutex> guard(mMutex);
        for (Entry& entry : mElements) {
            snapshot.push_back(entry.mElement);
        }
    }

    Array<IInterface*> a((Integer)snapshot.size());
    for (Integer i = 0; i < (Integer)snapshot.size(); i++) {
        a.Set(i, snapshot[i]);
    }

    *objs = new Array<IInterface*>(a);
    return NOERROR;
}

ECode LinkedTransferQueue::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    std::vector<AutoPtr<IInterface>> snapshot;
    {
        std::unique_lock<std::timed_mutex> guard(mMutex);
        for (Entry& entry : mElements) {
            snapshot.push_back(entry.mElement);
        }
    }

    Array<IInterface*> a((Integer)snapshot.size());
    for (Integer i = 0; i < (Integer)snapshot.size(); i++) {
        a.Set(i, snapshot[i]->Probe(iid));
    }

    *objs = new Array<IInterface*>(a);
    return NOERROR;
}

//-------------------------------------------------------------------------

Boolean LinkedTransferQueue::HandToAWaiter(
    /* [in] */ IInterface* e)
{
    if (mWaiters.empty()) {
        return false;
    }

    // The one that has waited longest, which is the first of them.
    Waiter* other = mWaiters.front();
    mWaiters.erase(mWaiters.begin());
    other->mBrought = e;
    other->mMet = true;
    mMightChange.notify_all();
    return true;
}

void LinkedTransferQueue::StopWaiting(
    /* [in] */ Waiter& mine)
{
    for (size_t i = 0; i < mWaiters.size(); i++) {
        if (mWaiters[i] == &mine) {
            mWaiters.erase(mWaiters.begin() + i);
            return;
        }
    }
}

void LinkedTransferQueue::TakeItBackOut(
    /* [in] */ Handing* handing)
{
    for (auto it = mElements.begin(); it != mElements.end(); ++it) {
        if (it->mHanding == handing) {
            mElements.erase(it);
            return;
        }
    }
}

ECode LinkedTransferQueue::TakeOut(
    /* [out] */ AutoPtr<IInterface>& head,
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [out] */ Boolean& taken)
{
    taken = false;
    head = nullptr;

    Boolean timed = (nanos > 0);
    Boolean once = (0 == nanos);
    std::chrono::steady_clock::time_point deadline;
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    // Being asked once, there and then, is about what is in the queue, not
    // about the lock: waiting for the lock is nobody's answer to anything.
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

    Waiter mine;
    Boolean waiting = false;
    while (true) {
        if (mine.mMet) {
            // Handed straight over by a thread that came and met this one.
            // This has to be asked before the queue is looked at: the thing
            // handed straight over stands in no queue, and a taker that took
            // one thing out of the queue while a hand had already put another
            // one in this waiter's keeping would take the one and lose the
            // other - the hand would have gone with its Transfer answered
            // and the thing handed to nobody (B190).
            head = std::move(mine.mBrought);
            taken = true;
            return NOERROR;
        }
        if (!mElements.empty()) {
            // The wait of this thread is over, but its name may still stand
            // in the list of those who wait: a hand that came later would
            // give its thing to a name of a thread that has gone, and the
            // thing would be handed to nobody.
            if (waiting) {
                StopWaiting(mine);
            }
            Entry entry = std::move(mElements.front());
            mElements.pop_front();
            if (nullptr != entry.mHanding) {
                // Whoever handed this one over is waiting for it to be taken,
                // and taking it is what ends that wait.
                entry.mHanding->mTaken = true;
                mMightChange.notify_all();
            }
            head = std::move(entry.mElement);
            taken = true;
            return NOERROR;
        }
        if (once) {
            return NOERROR;
        }
        if (interruptible && Thread::Interrupted()) {
            StopWaiting(mine);
            return E_INTERRUPTED_EXCEPTION;
        }
        if (!waiting) {
            mWaiters.push_back(&mine);
            waiting = true;
        }
        if (WaitASlice(mMightChange, guard, interruptible, timed, deadline)) {
            // The time ran out, and nothing was handed over in it.
            if (mine.mMet) {
                head = std::move(mine.mBrought);
                taken = true;
                return NOERROR;
            }
            StopWaiting(mine);
            return NOERROR;
        }
    }
}

ECode LinkedTransferQueue::HandOver(
    /* [in] */ IInterface* e,
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [out] */ Boolean& handed)
{
    handed = false;
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Boolean timed = (nanos > 0);
    Boolean once = (0 == nanos);
    std::chrono::steady_clock::time_point deadline;
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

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

    // A thread that is waiting for one is met there and then, and what is
    // handed over never stands in the queue at all.
    if (HandToAWaiter(e)) {
        handed = true;
        return NOERROR;
    }
    if (once) {
        // Nobody was waiting and nothing is waited for: the element does not
        // go into the queue at all.
        return NOERROR;
    }

    // Nobody is waiting: the element goes to the tail of the queue and is
    // waited for, and what ends that wait is somebody taking it out, which
    // may be a thread that never waited for anything at all.
    std::unique_ptr<Handing> handing(new Handing());
    Entry entry;
    entry.mElement = e;
    entry.mHanding = handing.get();
    mElements.push_back(std::move(entry));
    mMightChange.notify_all();

    while (!handing->mTaken) {
        if (interruptible && Thread::Interrupted()) {
            // Nothing was handed over: what was brought is taken back out of
            // the queue, which is what java's own queue answers.
            TakeItBackOut(handing.get());
            return E_INTERRUPTED_EXCEPTION;
        }
        if (WaitASlice(mMightChange, guard, interruptible, timed, deadline)) {
            if (handing->mTaken) {
                break;
            }
            TakeItBackOut(handing.get());
            return NOERROR;
        }
    }

    handed = true;
    return NOERROR;
}

Boolean LinkedTransferQueue::WaitASlice(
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

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(LinkedTransferQueue::Itr, LightRefBase, IIterator);

ECode LinkedTransferQueue::Itr::HasNext(
    /* [out] */ Boolean& result)
{
    result = (mCursor < (Integer)mSnapshot.size());
    return NOERROR;
}

ECode LinkedTransferQueue::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    if (mCursor >= (Integer)mSnapshot.size()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mLastHandedOut = mSnapshot[mCursor];
    object = mSnapshot[mCursor];
    mCursor++;
    return NOERROR;
}

ECode LinkedTransferQueue::Itr::Remove()
{
    /**
     * There is nothing to take out before the walk has handed anything out;
     * java answers an IllegalStateException there, and taking out what was
     * handed out twice is answered the same way.
     */
    if (nullptr == mLastHandedOut) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }

    Boolean changed = false;
    ECode ec = mOwner->Remove(mLastHandedOut, &changed);
    mLastHandedOut = nullptr;
    return ec;
}

}
}
}
