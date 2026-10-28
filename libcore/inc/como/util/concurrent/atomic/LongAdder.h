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

#ifndef COMO_UTIL_CONCURRENT_ATOMIC_LONGADDER_H_
#define COMO_UTIL_CONCURRENT_ATOMIC_LONGADDER_H_

#include "como.core.INumber.h"
#include "como/core/SyncObject.h"
#include "como.util.concurrent.atomic.ILongAdder.h"
#include <atomic>

using como::core::INumber;
using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

/**
 * A running total that many threads may add to at once, the counterpart of
 * java.util.concurrent.atomic.LongAdder.
 *
 * How it works is what java does: one total of its own for each of a number
 * of slots, and a thread adds to the slot it was given when it first added,
 * so two threads adding at the same time do not contend unless they were
 * given the same slot. What they add to is only brought together when Sum
 * is asked, which is why Sum costs more than Add and why it cannot answer
 * the total of one single moment.
 *
 * A slot is given out in turn and never taken back, so a thread that adds
 * is answered by the same slot every time, and a thread that adds and then
 * goes away leaves its slot to the others to be brought together. The slots
 * are never made more numerous than they were at the making, so this is not
 * the place for a great many threads that add once each.
 */
class COM_PUBLIC LongAdder
    : public SyncObject
    , public ILongAdder
    , public INumber
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ~LongAdder();

    ECode Add(
        /* [in] */ Long x) override;

    ECode Increment() override;

    ECode Decrement() override;

    ECode Sum(
        /* [out] */ Long& sum) override;

    ECode Reset() override;

    ECode SumThenReset(
        /* [out] */ Long& sum) override;

    ECode IsZero(
        /* [out] */ Boolean& zero) override;

    /** The total as java's String.valueOf of it: what Sum answers, written out. */
    ECode ToString(
        /* [out] */ String& desc) override;

    ECode ByteValue(
        /* [out] */ Byte& value) override;

    ECode DoubleValue(
        /* [out] */ Double& value) override;

    ECode FloatValue(
        /* [out] */ Float& value) override;

    ECode IntegerValue(
        /* [out] */ Integer& value) override;

    ECode LongValue(
        /* [out] */ Long& value) override;

    ECode ShortValue(
        /* [out] */ Short& value) override;

private:
    /**
     * One of the totals a thread adds to. Each one is given a line of the
     * machine's own keeping, so two of them do not sit in the same line and
     * make their threads wait for one another for no reason.
     */
    struct alignas(64) Slot
    {
        std::atomic<Long> mTotal;
    };

    /**
     * The slot this thread adds to, which is one of the slots it was given
     * at the making and which stays its own for as long as the thread does.
     */
    Integer SlotOfThisThread();

private:
    /**
     * How many slots there are, which is what the machine has to run threads
     * on, no fewer than one and no more than a handful of handfuls.
     */
    Integer mSlotNumber;

    /**
     * The slots themselves, made once at the making and never moved, so a
     * thread that was given one can go on adding to it.
     */
    Slot* mSlots;

    /**
     * The total a thread adds to when it has no slot of its own, which is
     * what a thread adds to before it is given one.
     */
    std::atomic<Long> mBase;

    /**
     * How many threads have been given a slot, which is how the next one is
     * given the one after it.
     */
    std::atomic<Integer> mGiven;
};

}
}
}
}

#endif  // COMO_UTIL_CONCURRENT_ATOMIC_LONGADDER_H_
