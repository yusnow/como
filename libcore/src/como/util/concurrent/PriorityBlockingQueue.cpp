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

#include "como/util/concurrent/PriorityBlockingQueue.h"
#include <como/util/ElementEquals.h>

#include "como.core.IComparable.h"
#include "como.util.ICollection.h"
#include "como.util.concurrent.ITimeUnit.h"
#include <como/core/Thread.h>

using como::core::E_CLASS_CAST_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IComparable;
using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(PriorityBlockingQueue, AbstractQueue, IBlockingQueue);

ECode PriorityBlockingQueue::Constructor()
{
    return NOERROR;
}

ECode PriorityBlockingQueue::Constructor(
    /* [in] */ ICollection* c)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<IIterator> it;
    FAIL_RETURN(c->GetIterator(it));
    if (nullptr == it) {
        return E_NULL_POINTER_EXCEPTION;
    }

    // The whole of it is taken in as it stands, and only then is it made into a
    // heap, which is what java does and which is not the heap that taking them
    // in one at a time would leave behind.
    std::vector<AutoPtr<IInterface>> held;
    Boolean more = false;
    while (NOERROR == it->HasNext(more) && more) {
        AutoPtr<IInterface> one;
        FAIL_RETURN(it->Next(one));
        held.push_back(one);
    }

    if (!held.empty()) {
        mHeap = std::move(held);

        // From the last one that has anything under it down to the first,
        // which is the way java's own heapify walks.
        for (size_t i = mHeap.size() / 2; i-- > 0;) {
            FAIL_RETURN(SiftDown(i));
        }
    }
    return NOERROR;
}

ECode PriorityBlockingQueue::Compare(
    /* [in] */ IInterface* a,
    /* [in] */ IInterface* b,
    /* [out] */ Integer& order)
{
    IComparable* byA = IComparable::Probe(a);
    IComparable* byB = IComparable::Probe(b);
    if ((nullptr == byA) || (nullptr == byB)) {
        // What java rejects with ClassCastException: a thing that cannot say
        // where it comes in the order.
        return E_CLASS_CAST_EXCEPTION;
    }
    return byA->CompareTo(b, order);
}

ECode PriorityBlockingQueue::SiftUp(
    /* [in] */ size_t i)
{
    while (i > 0) {
        size_t above = (i - 1) / 2;
        Integer order = 0;
        FAIL_RETURN(Compare(mHeap[i], mHeap[above], order));
        if (order >= 0) {
            break;
        }
        std::swap(mHeap[i], mHeap[above]);
        i = above;
    }
    return NOERROR;
}

ECode PriorityBlockingQueue::SiftDown(
    /* [in] */ size_t i)
{
    const size_t held = mHeap.size();

    for (;;) {
        size_t least = i;
        size_t left = (2 * i) + 1;
        size_t right = left + 1;

        if (left < held) {
            Integer order = 0;
            FAIL_RETURN(Compare(mHeap[left], mHeap[least], order));
            if (order < 0) {
                least = left;
            }
        }
        if (right < held) {
            Integer order = 0;
            FAIL_RETURN(Compare(mHeap[right], mHeap[least], order));
            if (order < 0) {
                least = right;
            }
        }
        if (least == i) {
            return NOERROR;
        }
        std::swap(mHeap[i], mHeap[least]);
        i = least;
    }
}

ECode PriorityBlockingQueue::LetIn(
    /* [in] */ IInterface* e)
{
    if (nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

    {
        std::lock_guard<std::mutex> guard(mMutex);

        // Asked before anything is moved: whether it can be ordered at all,
        // which is asked of it against what is here already, or against itself
        // when there is nothing here yet. Nothing is let in that the heap
        // could not be sifted afterwards, and nothing is let in that the
        // order could not be asked of once there is something else here.
        Integer order = 0;
        IInterface* against = mHeap.empty() ? e : mHeap[0].Get();
        FAIL_RETURN(Compare(e, against, order));

        mHeap.push_back(e);
        ECode ec = SiftUp(mHeap.size() - 1);
        if (NOERROR != ec) {
            mHeap.pop_back();
            return ec;
        }
    }

    mNotEmpty.notify_all();
    return NOERROR;
}

ECode PriorityBlockingQueue::TakeOut(
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [out] */ AutoPtr<IInterface>& head,
    /* [out] */ Boolean& taken)
{
    taken = false;
    head = nullptr;

    // An interrupt that came before the wait ends it, the way java answers
    // InterruptedException.
    if (interruptible && Thread::Interrupted()) {
        return E_INTERRUPTED_EXCEPTION;
    }

    // How long is waited: for ever when nanos is negative, once there and
    // then without waiting at all when it is nothing, and no longer than
    // nanos nanoseconds when it is positive.
    Boolean once = (0 == nanos);
    Boolean timed = (nanos > 0);
    std::chrono::steady_clock::time_point deadline;
    if (timed) {
        deadline = std::chrono::steady_clock::now()
                + std::chrono::nanoseconds(nanos);
    }

    std::unique_lock<std::mutex> guard(mMutex);

    while (mHeap.empty()) {
        if (once) {
            // Nothing is there and asked once there and then: nothing is
            // handed over, and the queue is left as it was.
            return NOERROR;
        }

        if (interruptible && Thread::Interrupted()) {
            return E_INTERRUPTED_EXCEPTION;
        }

        if (interruptible || timed) {
            // There is no way to wake a thread that waits on a condition
            // variable when it is interrupted, so a wait that can be
            // interrupted looks up now and then. A millisecond is short enough
            // that an interrupt is not sat on, and long enough that waiting
            // costs nothing.
            std::chrono::steady_clock::time_point until = deadline;
            if (interruptible) {
                std::chrono::steady_clock::time_point soon =
                        std::chrono::steady_clock::now()
                        + std::chrono::milliseconds(1);
                if (! timed || soon < until) {
                    until = soon;
                }
            }
            if (std::cv_status::timeout == mNotEmpty.wait_until(guard, until)) {
                // A slice ending is not the wait ending: only the deadline is.
                if (! timed || until < deadline) {
                    continue;
                }
                return NOERROR;
            }
        }
        else {
            mNotEmpty.wait(guard);
        }
    }

    // The least of what is in it stands at the head of the heap. What was last
    // is put there and sifted down in its place.
    head = mHeap[0];
    mHeap[0] = mHeap[mHeap.size() - 1];
    mHeap.pop_back();
    if (! mHeap.empty()) {
        FAIL_RETURN(SiftDown(0));
    }

    taken = true;
    return NOERROR;
}

ECode PriorityBlockingQueue::WhereIs(
    /* [in] */ IInterface* obj,
    /* [out] */ size_t& at)
{
    // java asks this with equals, not with the order: two elements the
    // comparator cannot tell apart are still two elements, and remove takes
    // the one that equals the one named (B201 - java probe: a comparator that
    // calls "ab" and "cd" the same answers remove("cd") with false and keeps
    // "ab"). What the element's own equals refuses comes out of here.
    Boolean same = false;
    for (size_t i = 0; i < mHeap.size(); i++) {
        FAIL_RETURN(ElementEquals(obj, mHeap[i], same));
        if (same) {
            at = i;
            return NOERROR;
        }
    }
    at = mHeap.size();
    return NOERROR;
}

//---- IBlockingQueue ------------------------------------------------------

ECode PriorityBlockingQueue::Put(
    /* [in] */ IInterface* e)
{
    // It holds as much as it is given, so putting in never waits: there is
    // nothing here for an interrupt to end.
    return LetIn(e);
}

ECode PriorityBlockingQueue::Offer(
    /* [in] */ IInterface* e,
    /* [in] */ Long timeout,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    FAIL_RETURN(LetIn(e));

    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode PriorityBlockingQueue::Take(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOut(true, -1, head, taken);
}

ECode PriorityBlockingQueue::Poll(
    /* [in] */ Long timeout,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ AutoPtr<IInterface>& head)
{
    head = nullptr;
    if (nullptr == unit) {
        return E_NULL_POINTER_EXCEPTION;
    }

    Long nanos;
    FAIL_RETURN(unit->ToNanos(timeout, nanos));
    if (nanos < 0) {
        // A time that is less than nothing is asked once there and then, the
        // way the rest of this package treats it.
        nanos = 0;
    }

    Boolean taken = false;
    return TakeOut(true, nanos, head, taken);
}

ECode PriorityBlockingQueue::RemainingCapacity(
    /* [out] */ Integer& capacity)
{
    // It holds as much as it is given: what java answers for one that is
    // unbounded.
    capacity = IInteger::MAX_VALUE;
    return NOERROR;
}

ECode PriorityBlockingQueue::DrainTo(
    /* [in] */ ICollection* c,
    /* [out] */ Integer* number)
{
    return DrainTo(c, IInteger::MAX_VALUE, number);
}

ECode PriorityBlockingQueue::DrainTo(
    /* [in] */ ICollection* c,
    /* [in] */ Integer maxElements,
    /* [out] */ Integer* number)
{
    if (nullptr == number) {
        return E_NULL_POINTER_EXCEPTION;
    }
    *number = 0;
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }
    // Poured out in the order things come out of it, which is the whole of what
    // java promises about draining one of these - and what java refuses is a
    // queue poured into itself: what comes out goes back in, and the pouring
    // never ends. Every other queue here says the same (B196).
    if (c == (ICollection*)this) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    std::unique_lock<std::mutex> guard(mMutex);
    while (! mHeap.empty() && (*number < maxElements)) {
        AutoPtr<IInterface> head = mHeap[0];
        mHeap[0] = mHeap[mHeap.size() - 1];
        mHeap.pop_back();
        if (! mHeap.empty()) {
            ECode ec = SiftDown(0);
            if (NOERROR != ec) {
                return ec;
            }
        }

        // The head is taken out first, and the collection is asked for it
        // without this queue's lock (pouring one queue into another that pours
        // back into the first is why). What will not take it is answered by
        // putting it back, which is what java answers for a collection that
        // refuses it: its drainTo adds before it dequeues, so the element is
        // still there. The heap was put back together above, so pushing the
        // element onto the end and sifting it up is the same walk LetIn does.
        guard.unlock();
        ECode ec = c->Add(head);
        guard.lock();
        if (NOERROR != ec) {
            mHeap.push_back(head);
            ECode back = SiftUp(mHeap.size() - 1);
            if (NOERROR != back) {
                mHeap.pop_back();
            }
            return ec;
        }
        (*number)++;
    }
    return NOERROR;
}

//---- IQueue --------------------------------------------------------------

ECode PriorityBlockingQueue::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }

    FAIL_RETURN(LetIn(e));

    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode PriorityBlockingQueue::Peek(
    /* [out] */ AutoPtr<IInterface>& head)
{
    head = nullptr;

    std::lock_guard<std::mutex> guard(mMutex);
    if (! mHeap.empty()) {
        head = mHeap[0];
    }
    return NOERROR;
}

ECode PriorityBlockingQueue::Poll(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean taken = false;
    return TakeOut(false, 0, head, taken);
}

//---- ICollection ---------------------------------------------------------

ECode PriorityBlockingQueue::GetSize(
    /* [out] */ Integer& size)
{
    std::lock_guard<std::mutex> guard(mMutex);
    size = (Integer)mHeap.size();
    return NOERROR;
}

ECode PriorityBlockingQueue::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    std::vector<AutoPtr<IInterface>> held;

    {
        std::lock_guard<std::mutex> guard(mMutex);
        held = mHeap;
    }

    it = new Itr(this, std::move(held));
    if (nullptr == it.Get()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

ECode PriorityBlockingQueue::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }
    if (nullptr == obj) {
        // Nothing is held as an element, so nothing is held that is nothing.
        return NOERROR;
    }

    std::lock_guard<std::mutex> guard(mMutex);

    size_t at = 0;
    FAIL_RETURN(WhereIs(obj, at));
    if (at == mHeap.size()) {
        return NOERROR;
    }

    mHeap[at] = mHeap[mHeap.size() - 1];
    mHeap.pop_back();
    if (at < mHeap.size()) {
        FAIL_RETURN(SiftDown(at));
        FAIL_RETURN(SiftUp(at));
    }

    if (nullptr != changed) {
        *changed = true;
    }
    return NOERROR;
}

ECode PriorityBlockingQueue::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    result = false;
    if (nullptr == obj) {
        return NOERROR;
    }

    std::lock_guard<std::mutex> guard(mMutex);
    size_t at = 0;
    FAIL_RETURN(WhereIs(obj, at));
    result = (at != mHeap.size());
    return NOERROR;
}

//---- PriorityBlockingQueue::Itr ------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(PriorityBlockingQueue::Itr, LightRefBase,
        IIterator);

PriorityBlockingQueue::Itr::Itr(
    /* [in] */ PriorityBlockingQueue* owner,
    /* [in] */ std::vector<AutoPtr<IInterface>>&& held)
    : mOwner(owner)
    , mHeld(std::move(held))
{}

ECode PriorityBlockingQueue::Itr::HasNext(
    /* [out] */ Boolean& result)
{
    result = (mAt < mHeld.size());
    return NOERROR;
}

ECode PriorityBlockingQueue::Itr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    object = nullptr;
    if (mAt >= mHeld.size()) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    mHanded = mHeld[mAt];
    mAt++;
    object = mHanded;
    return NOERROR;
}

ECode PriorityBlockingQueue::Itr::Remove()
{
    if (nullptr == mHanded.Get()) {
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    Boolean changed = false;
    ECode ec = mOwner->Remove(mHanded, &changed);
    if (NOERROR == ec) {
        mHanded = nullptr;
    }
    return ec;
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
