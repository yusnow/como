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

#ifndef __COMO_UTIL_CONCURRENT_PRIORITYBLOCKINGQUEUE_H__
#define __COMO_UTIL_CONCURRENT_PRIORITYBLOCKINGQUEUE_H__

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
 * A queue that keeps what it holds in the order the things it holds say they
 * come in, the counterpart of java.util.concurrent.PriorityBlockingQueue: what
 * comes out of it is the least of what is in it.
 *
 * The order is the one the elements say by IComparable::CompareTo, which is
 * what java calls their natural order, and there is no way to give one of this
 * queue's own: java is handed a Comparator as a lambda, and a lambda cannot be
 * handed through an interface. An element that cannot be ordered against what
 * is already in it is refused, the way java raises ClassCastException, and it
 * is asked before the element is let in rather than found out while the heap
 * is being sifted, so that nothing is ever left half-sifted.
 *
 * It holds as much as it is given, so putting in never waits: it is what java
 * calls unbounded, and room left in it is answered as what an Integer can
 * count. Taking out waits for something to be there, and a wait that is given
 * a time ends when the time does. A wait that may be interrupted is ended by
 * one, the way java answers InterruptedException.
 *
 * Whether it holds a thing, and taking a thing out of it, go by what the order
 * says is equal rather than by Object::Equals, which in COMO is whether it is
 * the very same object and would make both useless to a caller holding an
 * Integer in another wrapper. That is what the other sorted collections of
 * this library do with their keys.
 *
 * A walk over it is over a copy of what was in it when the walk was asked for:
 * java's walk is weakly consistent and may see what was put in after it began,
 * and a copy is what a caller can reason about. The order of a walk is not the
 * order things come out in - only the first is.
 */
class COM_PUBLIC PriorityBlockingQueue
    : public AbstractQueue
    , public IBlockingQueue
{
public:
    COMO_INTERFACE_DECL();

    /**
     * One that is empty.
     */
    ECode Constructor();

    /**
     * One holding what the collection holds.
     */
    ECode Constructor(
        /* [in] */ ICollection* c);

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

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override;

private:
    /**
     * The order two elements say they come in, which is what the first of them
     * answers to IComparable::CompareTo. An element that does not answer that
     * contract at all cannot be ordered, and is what java rejects with
     * ClassCastException.
     */
    ECode Compare(
        /* [in] */ IInterface* a,
        /* [in] */ IInterface* b,
        /* [out] */ Integer& order);

    /**
     * Moves the element at i up until it stands where the order says it should,
     * which is above anything that comes after it. The mutex and the heap are
     * the caller's.
     */
    ECode SiftUp(
        /* [in] */ size_t i);

    /**
     * Moves the element at i down until it stands where the order says it
     * should, which is below anything that comes before it. The mutex and the
     * heap are the caller's.
     */
    ECode SiftDown(
        /* [in] */ size_t i);

    /**
     * Lets e into the heap: it is asked whether it can be ordered against what
     * is already there - before anything is moved - and then put where the
     * order says. The mutex is taken here, and whoever was waiting for
     * something to be there is told.
     */
    ECode LetIn(
        /* [in] */ IInterface* e);

    /**
     * Takes the least of what is in it out and answers it, waiting for
     * something to be there when nanos is negative, not at all when it is
     * nothing, and no longer than nanos nanoseconds when it is positive. taken
     * says whether there was anything to take.
     */
    ECode TakeOut(
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ AutoPtr<IInterface>& head,
        /* [out] */ Boolean& taken);

    /**
     * Where in the heap an element the order says is equal to obj stands, or
     * the size of the heap when there is none. The mutex is the caller's.
     */
    ECode WhereIs(
        /* [in] */ IInterface* obj,
        /* [out] */ size_t& at);

private:
    /**
     * A walk over a copy of what was in the queue when the walk was asked for.
     * What it has handed over may be taken out of the queue by Remove, which is
     * what java's walk of this queue does too.
     */
    class Itr
        : public LightRefBase
        , public IIterator
    {
    public:
        Itr(
            /* [in] */ PriorityBlockingQueue* owner,
            /* [in] */ std::vector<AutoPtr<IInterface>>&& held);

        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

    private:
        AutoPtr<PriorityBlockingQueue> mOwner;
        std::vector<AutoPtr<IInterface>> mHeld;
        size_t mAt = 0;
        AutoPtr<IInterface> mHanded;
    };

private:
    std::mutex mMutex;

    /** Woken when something has been let in. */
    std::condition_variable mNotEmpty;

    /**
     * What is held, as a heap: the element at i stands before the ones at
     * 2i + 1 and 2i + 2 in the order, so the least of all of it is at 0.
     */
    std::vector<AutoPtr<IInterface>> mHeap;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // __COMO_UTIL_CONCURRENT_PRIORITYBLOCKINGQUEUE_H__
