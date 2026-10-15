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

#ifndef COMO_UTIL_CONCURRENT_DELAYQUEUE_H_
#define COMO_UTIL_CONCURRENT_DELAYQUEUE_H_

#include "como/util/AbstractQueue.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.concurrent.IDelayed.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.IIterator.h"
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <vector>

namespace como {
namespace util {
namespace concurrent {

/**
 * A queue whose elements only come out once their time has come, the
 * counterpart of java.util.concurrent.DelayQueue: what is held is asked, every
 * time the queue asks, how long it is until it comes due, and is handed out
 * only once that answer is not positive.
 *
 * What is asked of it as a collection is answered as of everything in it,
 * whether it has come due or not: the size counts them, the walk over it hands
 * them out and Peek answers the one that will come due next even though it has
 * not. Only taking out waits: Poll answers nothing while the first of them has
 * not come due, Take waits until it has, and a wait that is given a time ends
 * when the time does, which is what java asks of one.
 *
 * What comes out first is the least of what is in it, the order the elements
 * themselves say by IDelayed::CompareTo, which is what java calls the natural
 * order of a Delayed. An element that cannot say when it comes due at all is
 * refused with E_CLASS_CAST_EXCEPTION, which is what java raises there; in
 * java it is the type parameter that says so and it cannot even be asked.
 *
 * It has no end: what goes in never waits for room, and room left in it is
 * answered as what an Integer can count.
 *
 * One answer here is this library's own and not java's: java's DelayQueue pays
 * no attention to the time or to the way of counting it that Offer is given -
 * it has no end, so it never waits, and it answers true for a null way of
 * counting as well. This one keeps the contract that IBlockingQueue declares
 * in this library, and answers E_NULL_POINTER_EXCEPTION for a null unit.
 */
class DelayQueue
    : public AbstractQueue
    , public IBlockingQueue
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ ICollection* c);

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
     * Puts e in. What goes in never waits for room, so this is the same call
     * as Offer, and it is answered here rather than left to AbstractQueue:
     * java's own queue answers NullPointerException for a null element, and
     * AbstractQueue would answer IllegalStateException - which is the answer
     * for a queue that has no room, and this one never has no room.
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
     * Asks e how long it is until it comes due, counted in nanoseconds, and
     * answers E_CLASS_CAST_EXCEPTION when it is not one that comes due at all.
     * The mutex is the caller's.
     */
    ECode DelayOf(
        /* [in] */ IInterface* e,
        /* [out] */ Long& nanos);

    /**
     * Whether a comes due before b, by what a says of b. An answer that a
     * refuses to give - it does not know b - counts as no, so what cannot be
     * ordered stands where it was put rather than moving the rest about.
     * The mutex is the caller's.
     */
    Boolean ComesBefore(
        /* [in] */ IInterface* a,
        /* [in] */ IInterface* b);

    /**
     * Moves the element at i up until it stands where the order says it
     * should, which is above anything that comes due after it. The mutex is
     * the caller's.
     */
    void SiftUp(
        /* [in] */ size_t i);

    /**
     * Moves the element at i down until it stands where the order says it
     * should, which is below anything that comes due before it. The mutex is
     * the caller's.
     */
    void SiftDown(
        /* [in] */ size_t i);

    /**
     * Lets e into the heap: it is asked whether it comes due at all, and when,
     * before anything is moved. The mutex is taken here, and whoever was
     * waiting for something to come due is told.
     */
    ECode LetIn(
        /* [in] */ IInterface* e);

    /**
     * Takes the first of what has come due out and answers it, waiting for one
     * to come due when nanos is negative, not at all when it is nothing, and no
     * longer than nanos nanoseconds when it is positive. taken says whether
     * there was one to take.
     */
    ECode TakeOut(
        /* [out] */ AutoPtr<IInterface>& head,
        /* [in] */ Boolean interruptible,
        /* [in] */ Long nanos,
        /* [out] */ Boolean& taken);

    /**
     * Waits one slice on mNotYetDue and answers whether the time given ran out
     * within it. A slice is no longer than a millisecond so that an interrupt
     * is not sat on, no longer than the time given, and no longer than the time
     * until the first of what is held comes due.
     */
    Boolean WaitASlice(
        /* [in] */ std::unique_lock<std::mutex>& guard,
        /* [in] */ Boolean timed,
        /* [in] */ std::chrono::steady_clock::time_point deadline,
        /* [in] */ Boolean due,
        /* [in] */ std::chrono::steady_clock::time_point dueAt);

private:
    /**
     * A walk over a copy of what was in the queue when the walk was asked for,
     * whether it had come due or not, which is what java's walk of this queue
     * hands out. What it has handed over may be taken out of the queue by
     * Remove, which is what java's walk of this queue does too.
     */
    class Itr
        : public LightRefBase
        , public IIterator
    {
    public:
        Itr(
            /* [in] */ DelayQueue* owner,
            /* [in] */ std::vector<AutoPtr<IInterface>>& held);

        COMO_INTERFACE_DECL();

        ECode HasNext(
            /* [out] */ Boolean& result) override;

        ECode Next(
            /* [out] */ AutoPtr<IInterface>& object) override;

        ECode Remove() override;

    private:
        AutoPtr<DelayQueue> mOwner;
        std::vector<AutoPtr<IInterface>> mHeld;
        size_t mAt = 0;
        AutoPtr<IInterface> mHanded;
    };

private:
    std::mutex mMutex;

    /** Woken when something has been let in, which may come due sooner. */
    std::condition_variable mNotYetDue;

    /**
     * What is held, as a heap: the element at i comes due before the ones at
     * 2i + 1 and 2i + 2 in the order, so the first of all of it to come due is
     * at 0.
     */
    std::vector<AutoPtr<IInterface>> mHeap;

    /** What the elements are asked to count their wait in. */
    AutoPtr<ITimeUnit> mNanos;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_DELAYQUEUE_H_
