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

#include "como/util/concurrent/DelayQueue.h"

#include "como/core/Thread.h"
#include "como/util/concurrent/TimeUnit.h"
#include "como.util.IIterator.h"

using como::core::E_CLASS_CAST_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(DelayQueue, AbstractQueue, IBlockingQueue);

ECode DelayQueue::Constructor()
{
    // What the elements are asked to count their wait in: the queue asks in
    // nanoseconds, as java's own does.
    AutoPtr<TimeUnit> nanos = new TimeUnit();
    FAIL_RETURN(nanos->Constructor(ITimeUnit::NANOSECONDS));
    mNanos = nanos.Get();
    return NOERROR;
}

ECode DelayQueue::Constructor(
    /* [in] */ ICollection* c)
{
    FAIL_RETURN(Constructor());

    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // One at a time and in the order they are answered, so a null element, or
    // one that does not come due at all, is refused after the ones before it
    // have already gone in, which is what java's own constructor does.
    Boolean changed = false;
    return AddAll(c, &changed);
}

//---- IBlockingQueue -----------------------------------------------------

ECode DelayQueue::Put(
    /* [in] */ IInterface* e)
{
    // A queue with no end never waits for room, so this is the same call as
    // putting in without waiting.
    return Offer(e);
}

ECode DelayQueue::Offer(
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

ECode DelayQueue::Take(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOut(head, true, -1, taken);
}

ECode DelayQueue::Poll(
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

ECode DelayQueue::RemainingCapacity(
    /* [out] */ Integer& capacity)
{
    // It has no end: there is no number of elements it would not take.
    capacity = IInteger::MAX_VALUE;
    return NOERROR;
}

ECode DelayQueue::DrainTo(
    /* [in] */ ICollection* c,
    /* [out] */ Integer* number)
{
    return DrainTo(c, IInteger::MAX_VALUE, number);
}

ECode DelayQueue::DrainTo(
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
        std::unique_lock<std::mutex> guard(mMutex);

        // Nothing is waited for: what has come due now is taken and no more,
        // which is what java.util.concurrent.BlockingQueue.drainTo does.
        while (!mHeap.empty() && drained < maxElements) {
            Long delay = 0;
            ECode ec = DelayOf(mHeap[0], delay);
            if (FAILED(ec)) {
                return ec;
            }
            if (delay > 0) {
                // The first of them has not come due, and neither has any
                // other: they stand in the order they come due in.
                break;
            }

            // What could not go into the collection is left in the queue,
            // which is what java answers for a collection that refuses it.
            Boolean changed = false;
            ec = c->Add(mHeap[0], &changed);
            if (FAILED(ec)) {
                return ec;
            }

            if (mHeap.size() > 1) {
                mHeap[0] = std::move(mHeap[mHeap.size() - 1]);
                mHeap.pop_back();
                SiftDown(0);
            }
            else {
                mHeap.pop_back();
            }
            drained++;
        }
    }

    *number = drained;
    return NOERROR;
}

//---- IQueue -------------------------------------------------------------

ECode DelayQueue::Add(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    return Offer(e, changed);
}

ECode DelayQueue::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    FAIL_RETURN(LetIn(e));

    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode DelayQueue::Peek(
    /* [out] */ AutoPtr<IInterface>& head)
{
    std::unique_lock<std::mutex> guard(mMutex);

    // The one that will come due next, whether it has come due or not, which
    // is what java's own answers: Peek does not wait, but it does not answer
    // nothing for a queue that holds something either.
    head = mHeap.empty() ? nullptr : mHeap[0];
    return NOERROR;
}

ECode DelayQueue::Poll(
    /* [out] */ AutoPtr<IInterface>& head)
{
    // Asked there and then, and taking no notice of an interrupt: what java
    // answers for poll(), which takes the lock without asking whether the
    // thread has been interrupted - unlike take() and poll(timeout), which
    // lock interruptibly and so are ended by one before they do anything.
    Boolean taken = false;
    return TakeOut(head, false, 0, taken);
}

//---- ICollection -------------------------------------------------------

ECode DelayQueue::GetSize(
    /* [out] */ Integer& size)
{
    std::unique_lock<std::mutex> guard(mMutex);

    size = (Integer)mHeap.size();
    return NOERROR;
}

ECode DelayQueue::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    std::vector<AutoPtr<IInterface>> held;
    {
        std::unique_lock<std::mutex> guard(mMutex);
        held = mHeap;
    }

    it = new Itr(this, held);
    if (nullptr == it) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

ECode DelayQueue::IsEmpty(
    /* [out] */ Boolean& empty)
{
    std::unique_lock<std::mutex> guard(mMutex);

    empty = mHeap.empty();
    return NOERROR;
}

ECode DelayQueue::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    /**
     * A null handle is not in it and asking is not an error: nothing that a
     * queue never lets be put into it is ever in it, which is what java's own
     * answers here.
     */
    if (nullptr == obj) {
        result = false;
        return NOERROR;
    }

    std::unique_lock<std::mutex> guard(mMutex);

    for (AutoPtr<IInterface>& held : mHeap) {
        if (Object::Equals(obj, held)) {
            result = true;
            return NOERROR;
        }
    }
    result = false;
    return NOERROR;
}

ECode DelayQueue::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    if (nullptr == changed) {
        Boolean gone = false;
        return Remove(obj, &gone);
    }

    *changed = false;
    if (nullptr == obj) {
        return NOERROR;
    }

    std::unique_lock<std::mutex> guard(mMutex);

    for (size_t i = 0; i < mHeap.size(); i++) {
        if (Object::Equals(obj, mHeap[i])) {
            // It is taken out whether it has come due or not, which is what
            // java's own answers: taking out by what it is equal to does not
            // wait for it either.
            if (i + 1 < mHeap.size()) {
                mHeap[i] = std::move(mHeap[mHeap.size() - 1]);
                mHeap.pop_back();
                SiftUp(i);
                SiftDown(i);
            }
            else {
                mHeap.pop_back();
            }
            *changed = true;
            return NOERROR;
        }
    }
    return NOERROR;
}

ECode DelayQueue::Clear()
{
    std::unique_lock<std::mutex> guard(mMutex);

    // What has not come due is taken out too, which is what java's own
    // answers: Clear does not wait for anything.
    mHeap.clear();
    mNotYetDue.notify_all();
    return NOERROR;
}

ECode DelayQueue::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return AbstractCollection::ContainsAll(c, result);
}

ECode DelayQueue::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::RemoveAll(c, changed);
}

ECode DelayQueue::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return AbstractCollection::RetainAll(c, changed);
}

ECode DelayQueue::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    std::vector<AutoPtr<IInterface>> held;
    {
        std::unique_lock<std::mutex> guard(mMutex);
        held = mHeap;
    }

    Array<IInterface*> a((Integer)held.size());
    for (Integer i = 0; i < (Integer)held.size(); i++) {
        a.Set(i, held[i]);
    }

    *objs = new Array<IInterface*>(a);
    return NOERROR;
}

ECode DelayQueue::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    VALIDATE_NOT_NULL(objs);

    std::vector<AutoPtr<IInterface>> held;
    {
        std::unique_lock<std::mutex> guard(mMutex);
        held = mHeap;
    }

    Array<IInterface*> a((Integer)held.size());
    for (Integer i = 0; i < (Integer)held.size(); i++) {
        a.Set(i, held[i]->Probe(iid));
    }

    *objs = new Array<IInterface*>(a);
    return NOERROR;
}

//-------------------------------------------------------------------------

ECode DelayQueue::DelayOf(
    /* [in] */ IInterface* e,
    /* [out] */ Long& nanos)
{
    IDelayed* due = IDelayed::Probe(e);
    if (nullptr == due) {
        return E_CLASS_CAST_EXCEPTION;
    }
    return due->GetDelay(mNanos, nanos);
}

Boolean DelayQueue::ComesBefore(
    /* [in] */ IInterface* a,
    /* [in] */ IInterface* b)
{
    IDelayed* due = IDelayed::Probe(a);
    if (nullptr == due) {
        return false;
    }

    Integer order = 0;
    if (FAILED(due->CompareTo(b, order))) {
        return false;
    }
    return order < 0;
}

void DelayQueue::SiftUp(
    /* [in] */ size_t i)
{
    while (i > 0) {
        size_t parent = (i - 1) / 2;
        if (!ComesBefore(mHeap[i], mHeap[parent])) {
            break;
        }
        std::swap(mHeap[i], mHeap[parent]);
        i = parent;
    }
}

void DelayQueue::SiftDown(
    /* [in] */ size_t i)
{
    size_t held = mHeap.size();
    while (true) {
        size_t least = i;
        size_t left = 2 * i + 1;
        size_t right = left + 1;
        if ((left < held) && ComesBefore(mHeap[left], mHeap[least])) {
            least = left;
        }
        if ((right < held) && ComesBefore(mHeap[right], mHeap[least])) {
            least = right;
        }
        if (least == i) {
            break;
        }
        std::swap(mHeap[i], mHeap[least]);
        i = least;
    }
}

ECode DelayQueue::LetIn(
    /* [in] */ IInterface* e)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // It is asked whether it comes due at all, and when, before anything is
    // moved, so that nothing is ever left half-sifted behind it.
    Long nanos = 0;
    FAIL_RETURN(DelayOf(e, nanos));

    {
        std::unique_lock<std::mutex> guard(mMutex);

        mHeap.push_back(e);
        SiftUp(mHeap.size() - 1);
        mNotYetDue.notify_all();
    }
    return NOERROR;
}

ECode DelayQueue::TakeOut(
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

    // An interrupt that came before the wait ends it, the way java's own
    // answers: take() and poll(timeout) lock interruptibly, so an interrupt
    // standing before they begin is answered before anything else, even before
    // a queue that already holds something which has come due.
    if (interruptible && Thread::Interrupted()) {
        return E_INTERRUPTED_EXCEPTION;
    }

    std::unique_lock<std::mutex> guard(mMutex);

    while (true) {
        Boolean due = false;
        std::chrono::steady_clock::time_point dueAt;

        if (!mHeap.empty()) {
            // When it comes due is asked again every time, so one whose time
            // has been put off is waited for from then on.
            Long delay = 0;
            ECode ec = DelayOf(mHeap[0], delay);
            if (FAILED(ec)) {
                return ec;
            }
            if (delay <= 0) {
                head = mHeap[0];
                if (mHeap.size() > 1) {
                    mHeap[0] = std::move(mHeap[mHeap.size() - 1]);
                    mHeap.pop_back();
                    SiftDown(0);
                }
                else {
                    mHeap.pop_back();
                }
                taken = true;
                return NOERROR;
            }
            if (once) {
                return NOERROR;
            }
            due = true;
            dueAt = std::chrono::steady_clock::now()
                    + std::chrono::nanoseconds(delay);
        }
        else if (once) {
            return NOERROR;
        }

        if (interruptible && Thread::Interrupted()) {
            return E_INTERRUPTED_EXCEPTION;
        }
        if (timed && std::chrono::steady_clock::now() >= deadline) {
            return NOERROR;
        }
        if (WaitASlice(guard, timed, deadline, due, dueAt)) {
            /**
             * The time ran out - but whether anything has come due in the
             * meantime is asked first, the way java asks it: java's poll
             * checks what stands in the queue before it gives the deadline
             * the last word, and a thing that came due at the very instant
             * the deadline fell is handed over rather than left behind
             * (B259). The head of the loop answers the question; the check
             * below ends the wait if nothing came due.
             */
            continue;
        }
    }
}

Boolean DelayQueue::WaitASlice(
    /* [in] */ std::unique_lock<std::mutex>& guard,
    /* [in] */ Boolean timed,
    /* [in] */ std::chrono::steady_clock::time_point deadline,
    /* [in] */ Boolean due,
    /* [in] */ std::chrono::steady_clock::time_point dueAt)
{
    // An interrupt cannot wake a thread that waits on a condition variable,
    // so a wait that can be interrupted looks up now and then. A millisecond
    // is short enough that an interrupt is not sat on, and long enough that
    // waiting costs nothing.
    std::chrono::steady_clock::time_point now =
            std::chrono::steady_clock::now();
    std::chrono::steady_clock::time_point untilThen =
            now + std::chrono::milliseconds(1);
    if (timed && (deadline < untilThen)) {
        untilThen = deadline;
    }
    if (due && (dueAt < untilThen)) {
        untilThen = dueAt;
    }

    if (std::cv_status::timeout == mNotYetDue.wait_until(guard, untilThen)) {
        return timed && (deadline <= untilThen);
    }
    return false;
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(DelayQueue::Itr, LightRefBase, IIterator);

DelayQueue::Itr::Itr(
    /* [in] */ DelayQueue* owner,
    /* [in] */ std::vector<AutoPtr<IInterface>>& held)
    : mOwner(owner)
    , mHeld(std::move(held))
{}

ECode DelayQueue::Itr::HasNext(
    /* [out] */ Boolean& result)
{
    result = (mAt < mHeld.size());
    return NOERROR;
}

ECode DelayQueue::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    if (mAt >= mHeld.size()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    mHanded = mHeld[mAt];
    object = mHeld[mAt];
    mAt++;
    return NOERROR;
}

ECode DelayQueue::Itr::Remove()
{
    /**
     * There is nothing to take out before the walk has handed anything out;
     * java answers an IllegalStateException there, and taking out what was
     * handed out twice is answered the same way.
     */
    if (nullptr == mHanded) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }

    Boolean changed = false;
    ECode ec = mOwner->Remove(mHanded, &changed);
    mHanded = nullptr;
    return ec;
}

}
}
}
