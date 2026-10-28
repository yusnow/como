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

#ifndef COMO_UTIL_CONCURRENT_ATOMIC_DOUBLEADDER_H_
#define COMO_UTIL_CONCURRENT_ATOMIC_DOUBLEADDER_H_

#include "como.core.INumber.h"
#include "como/core/SyncObject.h"
#include "como.util.concurrent.atomic.IDoubleAdder.h"
#include <atomic>

using como::core::INumber;
using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

/**
 * A running total of doubles that many threads may add to at once, the
 * counterpart of java.util.concurrent.atomic.DoubleAdder.
 *
 * How it works is what LongAdder does: one total of its own for each of a
 * number of slots, and a thread adds to the slot it was given when it first
 * added, so two threads adding at the same time do not contend unless they
 * were given the same slot. What they add to is only brought together when
 * Sum is asked, which is why Sum costs more than Add and why it cannot
 * answer the total of one single moment.
 *
 * One thing is different from LongAdder: adding to a double is not one
 * instruction the way adding to a long is, so a slot is added to by swapping
 * in what it was plus what is being added, and trying again when somebody
 * else got there first.
 */
class COM_PUBLIC DoubleAdder
    : public SyncObject
    , public IDoubleAdder
    , public INumber
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ~DoubleAdder();

    ECode Add(
        /* [in] */ Double x) override;

    ECode Sum(
        /* [out] */ Double& sum) override;

    ECode Reset() override;

    ECode SumThenReset(
        /* [out] */ Double& sum) override;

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
     * One of the totals a thread adds to, each given a line of the machine's
     * own keeping so that two of them do not sit in the same line and make
     * their threads wait for one another for no reason.
     */
    struct alignas(64) Slot
    {
        std::atomic<Double> mTotal;
    };

    /**
     * The slot this thread adds to, which stays its own for as long as the
     * thread does.
     */
    Integer SlotOfThisThread();

    /**
     * Adds x to one slot, by swapping in what it was plus x and trying again
     * when somebody else got there first.
     */
    void AddToSlot(
        /* [in] */ Slot& slot,
        /* [in] */ Double x);

private:
    Integer mSlotNumber;

    Slot* mSlots;

    std::atomic<Double> mBase;

    std::atomic<Integer> mGiven;
};

}  // namespace atomic
}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_ATOMIC_DOUBLEADDER_H_
