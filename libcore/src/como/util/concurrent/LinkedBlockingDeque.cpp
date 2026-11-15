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
#include "como/util/concurrent/LinkedBlockingDeque.h"

#include "como.core.IInteger.h"
#include "como/core/Thread.h"
#include "coredef.h"

using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_3(LinkedBlockingDeque, AbstractQueue, IDeque, IBlockingQueue,
        IBlockingDeque);

ECode LinkedBlockingDeque::Constructor()
{
    return Constructor(IInteger::MAX_VALUE);
}

ECode LinkedBlockingDeque::Constructor(
    /* [in] */ Integer capacity)
{
    // Room for none would be a deque nothing could ever go into, which is what
    // java.util.concurrent refuses too.
    if (capacity <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mCapacity = capacity;
    return NOERROR;
}

ECode LinkedBlockingDeque::Constructor(
    /* [in] */ ICollection* c)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(Constructor(IInteger::MAX_VALUE));

    FOR_EACH(IInterface*, e, , c)
    {
        // A collection that holds nothing as an element cannot be walked into
        // a deque that holds nothing as an element either.
        if (nullptr == e) {
            return E_NULL_POINTER_EXCEPTION;
        }
        FAIL_RETURN(AddLast(e));
    }
    END_FOR_EACH();
    return NOERROR;
}

//---- IBlockingDeque ------------------------------------------------------

ECode LinkedBlockingDeque::PutFirst(
    /* [in] */ IInterface* e)
{
    Boolean put = false;
    return PutInAt(e, true, true, -1, put);
}

ECode LinkedBlockingDeque::PutLast(
    /* [in] */ IInterface* e)
{
    Boolean put = false;
    return PutInAt(e, false, true, -1, put);
}

ECode LinkedBlockingDeque::TakeFirst(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOutAt(true, true, -1, head, taken);
}

ECode LinkedBlockingDeque::TakeLast(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOutAt(false, true, -1, head, taken);
}

ECode LinkedBlockingDeque::OfferFirst(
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
    // there and then.
    Boolean put = false;
    ECode ec = PutInAt(e, true, true, nanos > 0 ? nanos : 0, put);
    if (nullptr != changed) {
        *changed = put;
    }
    return ec;
}

ECode LinkedBlockingDeque::OfferLast(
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

    Boolean put = false;
    ECode ec = PutInAt(e, false, true, nanos > 0 ? nanos : 0, put);
    if (nullptr != changed) {
        *changed = put;
    }
    return ec;
}

ECode LinkedBlockingDeque::PollFirst(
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
    return TakeOutAt(true, true, nanos > 0 ? nanos : 0, head, taken);
}

ECode LinkedBlockingDeque::PollLast(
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
    return TakeOutAt(false, true, nanos > 0 ? nanos : 0, head, taken);
}

//---- IBlockingQueue ------------------------------------------------------

ECode LinkedBlockingDeque::Put(
    /* [in] */ IInterface* e)
{
    // Putting in is putting in at the tail, which is what
    // java.util.concurrent.BlockingQueue.put does.
    Boolean put = false;
    return PutInAt(e, false, true, -1, put);
}

ECode LinkedBlockingDeque::Offer(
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

    Boolean put = false;
    ECode ec = PutInAt(e, false, true, nanos > 0 ? nanos : 0, put);
    if (nullptr != changed) {
        *changed = put;
    }
    return ec;
}

ECode LinkedBlockingDeque::Take(
    /* [out] */ AutoPtr<IInterface>& head)
{
    // Taking out is taking out at the head, which is what
    // java.util.concurrent.BlockingQueue.take does.
    Boolean taken = false;
    return TakeOutAt(true, true, -1, head, taken);
}

ECode LinkedBlockingDeque::Poll(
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
    return TakeOutAt(true, true, nanos > 0 ? nanos : 0, head, taken);
}

ECode LinkedBlockingDeque::RemainingCapacity(
    /* [out] */ Integer& capacity)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    capacity = mCapacity - (Integer)mElements.size();
    return NOERROR;
}

ECode LinkedBlockingDeque::DrainTo(
    /* [in] */ ICollection* c,
    /* [out] */ Integer* number)
{
    return DrainTo(c, IInteger::MAX_VALUE, number);
}

ECode LinkedBlockingDeque::DrainTo(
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
                // head of the deque, in the order it came out in.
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

//---- IDeque --------------------------------------------------------------

ECode LinkedBlockingDeque::Add(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    // Adding is adding at the tail, which is what java.util.Deque.add does,
    // and a deque that is full is what java answers here as
    // IllegalStateException.
    return AbstractQueue::Add(e, changed);
}

ECode LinkedBlockingDeque::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    result = false;
    for (AutoPtr<IInterface>& e : mElements) {
        // The same test a list in this library makes when it looks for an
        // element: Object::Equals, which is what ArrayList uses.
        if (Object::Equals(obj, e)) {
            result = true;
            break;
        }
    }
    return NOERROR;
}

ECode LinkedBlockingDeque::Element(
    /* [out] */ AutoPtr<IInterface>& head)
{
    return AbstractQueue::Element(head);
}

ECode LinkedBlockingDeque::AddFirst(
    /* [in] */ IInterface* e)
{
    Boolean put = false;
    FAIL_RETURN(PutInAt(e, true, false, 0, put));
    if (!put) {
        // A deque that is full is what java.util.concurrent answers here as
        // IllegalStateException, "Deque full".
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    return NOERROR;
}

ECode LinkedBlockingDeque::AddLast(
    /* [in] */ IInterface* e)
{
    Boolean put = false;
    FAIL_RETURN(PutInAt(e, false, false, 0, put));
    if (!put) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
    return NOERROR;
}

ECode LinkedBlockingDeque::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Boolean put = false;
    ECode ec = PutInAt(e, false, false, 0, put);
    if (nullptr != changed) {
        *changed = put;
    }
    return ec;
}

ECode LinkedBlockingDeque::OfferFirst(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Boolean put = false;
    ECode ec = PutInAt(e, true, false, 0, put);
    if (nullptr != changed) {
        *changed = put;
    }
    return ec;
}

ECode LinkedBlockingDeque::OfferLast(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Boolean put = false;
    ECode ec = PutInAt(e, false, false, 0, put);
    if (nullptr != changed) {
        *changed = put;
    }
    return ec;
}

ECode LinkedBlockingDeque::Peek(
    /* [out] */ AutoPtr<IInterface>& head)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    head = mElements.empty() ? nullptr : mElements.front();
    return NOERROR;
}

ECode LinkedBlockingDeque::PeekFirst(
    /* [out] */ AutoPtr<IInterface>& head)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    head = mElements.empty() ? nullptr : mElements.front();
    return NOERROR;
}

ECode LinkedBlockingDeque::PeekLast(
    /* [out] */ AutoPtr<IInterface>& head)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    head = mElements.empty() ? nullptr : mElements.back();
    return NOERROR;
}

ECode LinkedBlockingDeque::Poll(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOutAt(true, false, 0, head, taken);
}

ECode LinkedBlockingDeque::PollFirst(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOutAt(true, false, 0, head, taken);
}

ECode LinkedBlockingDeque::PollLast(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOutAt(false, false, 0, head, taken);
}

ECode LinkedBlockingDeque::Pop(
    /* [out] */ AutoPtr<IInterface>& head)
{
    // Taking out at the head is what a stack does, and a deque that holds
    // nothing has nothing to answer, which is what java answers here as
    // NoSuchElementException.
    Boolean taken = false;
    FAIL_RETURN(TakeOutAt(true, false, 0, head, taken));
    if (!taken) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    return NOERROR;
}

ECode LinkedBlockingDeque::Push(
    /* [in] */ IInterface* e)
{
    return AddFirst(e);
}

ECode LinkedBlockingDeque::GetFirst(
    /* [out] */ AutoPtr<IInterface>& head)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    if (mElements.empty()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    head = mElements.front();
    return NOERROR;
}

ECode LinkedBlockingDeque::GetLast(
    /* [out] */ AutoPtr<IInterface>& head)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    if (mElements.empty()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    head = mElements.back();
    return NOERROR;
}

ECode LinkedBlockingDeque::Remove(
    /* [out] */ IInterface** e)
{
    // Taking out at the head is what java.util.Queue.remove does.
    return AbstractQueue::Remove(e);
}

ECode LinkedBlockingDeque::RemoveFirst(
    /* [out] */ IInterface** e)
{
    AutoPtr<IInterface> head;
    Boolean taken = false;
    FAIL_RETURN(TakeOutAt(true, false, 0, head, taken));
    if (!taken) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    if (nullptr != e) {
        head.MoveTo(e);
    }
    return NOERROR;
}

ECode LinkedBlockingDeque::RemoveLast(
    /* [out] */ IInterface** e)
{
    AutoPtr<IInterface> head;
    Boolean taken = false;
    FAIL_RETURN(TakeOutAt(false, false, 0, head, taken));
    if (!taken) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    if (nullptr != e) {
        head.MoveTo(e);
    }
    return NOERROR;
}

ECode LinkedBlockingDeque::RemoveFirstOccurrence(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    Boolean removed = false;
    for (Integer i = 0; i < (Integer)mElements.size(); i++) {
        // The same test a list in this library makes when it looks for an
        // element: Object::Equals, which is what ArrayList uses.
        if (Object::Equals(e, mElements[i])) {
            mElements.erase(mElements.begin() + i);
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

ECode LinkedBlockingDeque::RemoveLastOccurrence(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    Boolean removed = false;
    for (Integer i = (Integer)mElements.size() - 1; i >= 0; i--) {
        if (Object::Equals(e, mElements[i])) {
            mElements.erase(mElements.begin() + i);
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

ECode LinkedBlockingDeque::GetDescendingIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = WalkOver(true);
    return NOERROR;
}

//---- ICollection ---------------------------------------------------------

ECode LinkedBlockingDeque::GetSize(
    /* [out] */ Integer& size)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);
    size = (Integer)mElements.size();
    return NOERROR;
}

ECode LinkedBlockingDeque::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    it = WalkOver(false);
    return NOERROR;
}

ECode LinkedBlockingDeque::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    std::unique_lock<std::timed_mutex> guard(mMutex);

    Boolean removed = false;
    for (auto at = mElements.begin(); at != mElements.end(); ++at) {
        AutoPtr<IInterface> e = *at;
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

ECode LinkedBlockingDeque::PutInAt(
    /* [in] */ IInterface* e,
    /* [in] */ Boolean first,
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [out] */ Boolean& put)
{
    put = false;
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // A nanos of nothing is asking once, there and then; more than nothing is
    // a deadline; less than nothing waits for ever.
    Boolean timed = (nanos > 0);
    Boolean once = (0 == nanos);
    std::chrono::steady_clock::time_point deadline;
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    /**
     * An interrupt that came before the call, for the ones that were handed a
     * time: java's offer/poll with a time take the lock interruptibly, so a
     * thread that came already interrupted is answered with
     * InterruptedException even when there was room for the element, or one to
     * take out, and nothing would have been waited for. What is handed no time
     * at all - put and take, and the offer/poll that are asked and answered
     * then and there - is not one of those: java takes that lock plainly, and
     * an interrupt is only reached when the call comes to wait.
     *
     * Measured against java.util.concurrent.LinkedBlockingDeque (linux x64,
     * OpenJDK 17), with the interrupt flag set before the call: take on a deque
     * holding an element answers the element and leaves the flag set;
     * poll(100 ms) answers InterruptedException and clears it; put with room
     * answers and leaves the flag set; offer(1, 100 ms) with room answers
     * InterruptedException; offer(1) answers true and leaves the flag set.
     */
    if (interruptible && (nanos >= 0) && Thread::Interrupted()) {
        return E_INTERRUPTED_EXCEPTION;
    }

    // Being asked once, there and then, is about the room in the deque, not
    // about the lock: what cannot be waited for is a place in the deque, and
    // waiting for the lock is nobody's answer to anything.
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

    while (!CanPutIn()) {
        if (once) {
            break;
        }
        if (interruptible && Thread::Interrupted()) {
            return E_INTERRUPTED_EXCEPTION;
        }
        if (WaitASlice(mNotFull, guard, interruptible, timed, deadline)) {
            break;
        }
    }

    put = CanPutIn();
    if (put) {
        if (first) {
            mElements.push_front(e);
        }
        else {
            mElements.push_back(e);
        }
        mNotEmpty.notify_all();
    }
    return NOERROR;
}

ECode LinkedBlockingDeque::TakeOutAt(
    /* [in] */ Boolean first,
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [out] */ AutoPtr<IInterface>& head,
    /* [out] */ Boolean& taken)
{
    taken = false;
    head = nullptr;

    /**
     * An interrupt that came before the call, for the ones that were handed a
     * time: java's poll with a time takes the lock interruptibly, so a thread
     * that came already interrupted is answered with InterruptedException even
     * when there was something to take out, and nothing would have been waited
     * for. take is not one of those - java takes that lock plainly, and an
     * interrupt is only reached when the call comes to wait (measured: take on
     * a deque holding an element answers the element with the flag still set).
     */
    if (interruptible && (nanos >= 0) && Thread::Interrupted()) {
        return E_INTERRUPTED_EXCEPTION;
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

    while (!CanTakeOut()) {
        if (once) {
            break;
        }
        if (interruptible && Thread::Interrupted()) {
            return E_INTERRUPTED_EXCEPTION;
        }
        if (WaitASlice(mNotEmpty, guard, interruptible, timed, deadline)) {
            break;
        }
    }

    taken = CanTakeOut();
    if (taken) {
        if (first) {
            head = mElements.front();
            mElements.pop_front();
        }
        else {
            head = mElements.back();
            mElements.pop_back();
        }
        mNotFull.notify_all();
    }
    return NOERROR;
}

Boolean LinkedBlockingDeque::CanPutIn()
{
    return (Integer)mElements.size() < mCapacity;
}

Boolean LinkedBlockingDeque::CanTakeOut()
{
    return !mElements.empty();
}

Boolean LinkedBlockingDeque::WaitASlice(
    /* [in] */ std::condition_variable_any& until,
    /* [in] */ std::unique_lock<std::timed_mutex>& guard,
    /* [in] */ Boolean interruptible,
    /* [in] */ Boolean timed,
    /* [in] */ std::chrono::steady_clock::time_point deadline)
{
    // An interrupt cannot wake a thread that waits on a condition variable, so
    // a wait that can be interrupted looks up now and then. A millisecond is
    // short enough that an interrupt is not sat on, and long enough that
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

//---- The walk over a deque -----------------------------------------------

AutoPtr<IIterator> LinkedBlockingDeque::WalkOver(
    /* [in] */ Boolean backwards)
{
    std::vector<AutoPtr<IInterface>> snapshot;
    {
        std::unique_lock<std::timed_mutex> guard(mMutex);
        if (backwards) {
            for (auto at = mElements.rbegin(); at != mElements.rend(); ++at) {
                snapshot.push_back(*at);
            }
        }
        else {
            for (AutoPtr<IInterface>& e : mElements) {
                snapshot.push_back(e);
            }
        }
    }

    // A walk over what was in the deque when it was asked for: what goes in or
    // comes out afterwards is none of its business, which is what
    // java.util.concurrent calls a weakly consistent iterator.
    return new Itr(snapshot, (IInterface*)(ICollection*)this);
}

COMO_INTERFACE_IMPL_LIGHT_1(LinkedBlockingDeque::Itr, LightRefBase, IIterator);

LinkedBlockingDeque::Itr::Itr(
    /* [in] */ std::vector<AutoPtr<IInterface>>& snapshot,
    /* [in] */ IInterface* deque)
    : mCursor(0)
    , mDeque(deque)
{
    for (AutoPtr<IInterface>& e : snapshot) {
        mSnapshot.push_back(e);
    }
}

ECode LinkedBlockingDeque::Itr::HasNext(
    /* [out] */ Boolean& result)
{
    result = (mCursor < mSnapshot.size());
    return NOERROR;
}

ECode LinkedBlockingDeque::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    if (mCursor >= mSnapshot.size()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mLastRet = (Integer)mCursor;
    object = mSnapshot[mCursor++];
    return NOERROR;
}

ECode LinkedBlockingDeque::Itr::Remove()
{
    /**
     * What the walk handed out last is taken out of the deque itself: java's
     * walk over one of these is weakly consistent, but taking something out by
     * way of it is taking something out, and asking before anything was handed
     * out is java's IllegalStateException (B325).
     */
    if (mLastRet < 0) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    AutoPtr<IInterface> gone = mSnapshot[mLastRet];
    mLastRet = -1;

    ICollection* held = ICollection::Probe(mDeque.Get());
    if (nullptr == held) {
        return NOERROR;
    }
    Boolean removed = false;
    return held->Remove(gone, &removed);
}

}
}
}
