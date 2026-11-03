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

#include "como/util/concurrent/SynchronousQueue.h"

#include "como.util.concurrent.ITimeUnit.h"
#include <como/core/Thread.h>

using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(SynchronousQueue, AbstractQueue, IBlockingQueue);

ECode SynchronousQueue::Constructor()
{
    mFair = false;
    return NOERROR;
}

ECode SynchronousQueue::Constructor(
    /* [in] */ Boolean fair)
{
    mFair = fair;
    return NOERROR;
}

SynchronousQueue::Waiter* SynchronousQueue::WhoIsWaiting(
    /* [in] */ Boolean putting)
{
    // Whoever is being looked for is on the other side: one that came to take
    // out for a thread that came to put in, and the other way about.
    if (mFair) {
        // The one that has waited longest, which is the one that came first.
        for (Waiter* one : mWaiting) {
            if (one->mForPutting != putting) {
                return one;
            }
        }
    }
    else {
        // Whoever came last, which is the cheapest to get at and is what a
        // queue that is not fair does: nothing is promised about who is met.
        for (size_t i = mWaiting.size(); i > 0; i--) {
            Waiter* one = mWaiting[i - 1];
            if (one->mForPutting != putting) {
                return one;
            }
        }
    }
    return nullptr;
}

ECode SynchronousQueue::Meet(
    /* [in] */ IInterface* e,
    /* [in] */ Boolean putting,
    /* [in] */ Boolean interruptible,
    /* [in] */ Long nanos,
    /* [out] */ AutoPtr<IInterface>& head,
    /* [out] */ Boolean& met)
{
    met = false;
    head = nullptr;

    if (putting && nullptr == e) {
        return E_NULL_POINTER_EXCEPTION;
    }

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

    Waiter* other = WhoIsWaiting(putting);
    if (nullptr != other) {
        // Somebody was waiting for this: what was brought is handed over there
        // and then, and the one that was waiting is told it was met. It is
        // written into that thread's own record, which is the only place it
        // may be read out of.
        if (putting) {
            other->mBrought = e;
        }
        else {
            head = other->mBrought;
            other->mBrought = nullptr;
        }
        other->mMet = true;

        for (size_t i = 0; i < mWaiting.size(); i++) {
            if (mWaiting[i] == other) {
                mWaiting.erase(mWaiting.begin() + i);
                break;
            }
        }
        mMet.notify_all();

        met = true;
        return NOERROR;
    }

    if (once) {
        // Nobody was there to be met, and asked once there and then: nothing
        // is handed over, and the queue is left as it was.
        return NOERROR;
    }

    // Nobody is here yet: this thread waits for somebody to come and meet it.
    Waiter mine;
    mine.mForPutting = putting;
    if (putting) {
        mine.mBrought = e;
    }
    mWaiting.push_back(&mine);

    while (!mine.mMet) {
        if (interruptible && Thread::Interrupted()) {
            // The hand of the other side may have met this one while the
            // interrupt stood waiting to be seen: what was handed over is
            // what comes out of here, and the interrupt is left unheard of,
            // which is what java answers - a thing that was matched was
            // matched, whatever came for the thread beside it (B191).
            if (mine.mMet) {
                break;
            }
            // Nothing is handed over: this thread is taken out of the queue of
            // waiters, and the next two threads are none the wiser.
            for (size_t i = 0; i < mWaiting.size(); i++) {
                if (mWaiting[i] == &mine) {
                    mWaiting.erase(mWaiting.begin() + i);
                    break;
                }
            }
            return E_INTERRUPTED_EXCEPTION;
        }

        if (timed || interruptible) {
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
                if (!timed || soon < until) {
                    until = soon;
                }
            }
            if (std::cv_status::timeout == mMet.wait_until(guard, until)) {
                // A slice ending is not the wait ending: only the deadline is.
                if (!timed || until < deadline) {
                    continue;
                }
                // The deadline fell while this thread stood waiting for the
                // lock back, and the hand of the other side met it in that
                // gap: what was handed over is read out first, and only a
                // wait that nobody met ends unmet (B191).
                if (mine.mMet) {
                    break;
                }
                for (size_t i = 0; i < mWaiting.size(); i++) {
                    if (mWaiting[i] == &mine) {
                        mWaiting.erase(mWaiting.begin() + i);
                        break;
                    }
                }
                return NOERROR;
            }
        }
        else {
            mMet.wait(guard);
        }
    }

    // Met: what was written for this thread is what it was handed, read out of
    // its own record.
    if (!putting) {
        head = mine.mBrought;
    }
    met = true;
    return NOERROR;
}

COMO_INTERFACE_IMPL_LIGHT_1(SynchronousQueue::EmptyItr, LightRefBase,
        IIterator);

ECode SynchronousQueue::EmptyItr::HasNext(
    /* [out] */ Boolean& result)
{
    result = false;
    return NOERROR;
}

ECode SynchronousQueue::EmptyItr::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    object = nullptr;
    return E_NO_SUCH_ELEMENT_EXCEPTION;
}

ECode SynchronousQueue::EmptyItr::Remove()
{
    // Nothing was ever handed out by this walk, so there is nothing here that
    // taking out could mean. java's empty iterator says so in its own words,
    // which is IllegalStateException.
    return como::core::E_ILLEGAL_STATE_EXCEPTION;
}

//---- IBlockingQueue ------------------------------------------------------

ECode SynchronousQueue::Put(
    /* [in] */ IInterface* e)
{
    AutoPtr<IInterface> nothing;
    Boolean met = false;
    return Meet(e, true, true, -1, nothing, met);
}

ECode SynchronousQueue::Offer(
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

    Long nanos;
    FAIL_RETURN(unit->ToNanos(timeout, nanos));
    // A time that is nothing, or less than nothing, is asking once there and
    // then, which is what the rest of this package does with it.
    if (nanos < 0) {
        nanos = 0;
    }

    AutoPtr<IInterface> nothing;
    Boolean met = false;
    FAIL_RETURN(Meet(e, true, true, nanos, nothing, met));

    if (nullptr != changed) {
        *changed = met;
    }
    return NOERROR;
}

ECode SynchronousQueue::Take(
    /* [out] */ AutoPtr<IInterface>& head)
{
    Boolean met = false;
    return Meet(nullptr, false, true, -1, head, met);
}

ECode SynchronousQueue::Poll(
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
        nanos = 0;
    }

    Boolean met = false;
    return Meet(nullptr, false, true, nanos, head, met);
}

ECode SynchronousQueue::RemainingCapacity(
    /* [out] */ Integer& capacity)
{
    // There is nowhere to put anything: room is made by a thread coming to
    // take, and it is gone the moment it is made.
    capacity = 0;
    return NOERROR;
}

ECode SynchronousQueue::DrainTo(
    /* [in] */ ICollection* c,
    /* [out] */ Integer* number)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (c == (ICollection*)this) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // Nothing is ever held, so there is nothing to pour out. How many went is
    // written only for a caller that asked: java hands it back as the answer of
    // the call, and a caller that does not want it is not refused.
    if (nullptr != number) {
        *number = 0;
    }
    return NOERROR;
}

ECode SynchronousQueue::DrainTo(
    /* [in] */ ICollection* c,
    /* [in] */ Integer maxElements,
    /* [out] */ Integer* number)
{
    if (nullptr == c) {
        return E_NULL_POINTER_EXCEPTION;
    }
    if (c == (ICollection*)this) {
        return como::E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (nullptr != number) {
        *number = 0;
    }
    return NOERROR;
}

//---- IQueue --------------------------------------------------------------

ECode SynchronousQueue::Offer(
    /* [in] */ IInterface* e,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }

    AutoPtr<IInterface> nothing;
    Boolean met = false;
    FAIL_RETURN(Meet(e, true, false, 0, nothing, met));

    if (nullptr != changed) {
        *changed = met;
    }
    return NOERROR;
}

ECode SynchronousQueue::Peek(
    /* [out] */ AutoPtr<IInterface>& head)
{
    // Nothing is held, so there is nothing to be shown: what java's peek
    // answers for a queue of this kind.
    head = nullptr;
    return NOERROR;
}

ECode SynchronousQueue::Poll(
    /* [out] */ AutoPtr<IInterface>& head)
{
    head = nullptr;

    Boolean met = false;
    return Meet(nullptr, false, false, 0, head, met);
}

//---- ICollection ---------------------------------------------------------

ECode SynchronousQueue::GetSize(
    /* [out] */ Integer& size)
{
    size = 0;
    return NOERROR;
}

ECode SynchronousQueue::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    // Nothing is held, so there is nothing to walk.
    it = new EmptyItr();
    if (nullptr == it.Get()) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    return NOERROR;
}

ECode SynchronousQueue::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    if (nullptr != changed) {
        *changed = false;
    }

    // Nothing is held, so nothing is held that could be taken out.
    return NOERROR;
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
