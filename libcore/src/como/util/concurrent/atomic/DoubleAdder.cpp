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

#include "como/util/concurrent/atomic/DoubleAdder.h"

#include <thread>

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

/**
 * The most slots there ever are: java does not set a number either, and there
 * is nothing to be gained by more slots than there are threads to keep them
 * busy.
 */
static const Integer DOUBLEADDER_MOST_SLOTS = 64;

COMO_INTERFACE_IMPL_1(DoubleAdder, SyncObject, IDoubleAdder);

ECode DoubleAdder::Constructor()
{
    unsigned howMany = std::thread::hardware_concurrency();
    if (howMany < 1) {
        howMany = 1;
    }
    if (howMany > (unsigned)DOUBLEADDER_MOST_SLOTS) {
        howMany = (unsigned)DOUBLEADDER_MOST_SLOTS;
    }

    mSlotNumber = (Integer)howMany;
    mSlots = new Slot[mSlotNumber];
    if (nullptr == mSlots) {
        mSlotNumber = 0;
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < mSlotNumber; i++) {
        mSlots[i].mTotal = 0.0;
    }

    mBase = 0.0;
    mGiven = 0;
    return NOERROR;
}

DoubleAdder::~DoubleAdder()
{
    // The slots were made at the making and are nobody's but this total's.
    delete[] mSlots;
    mSlots = nullptr;
    mSlotNumber = 0;
}

Integer DoubleAdder::SlotOfThisThread()
{
    // The slot is this thread's own and is never given to another, so it is
    // asked once and remembered: the thread's own keeping is the cheapest
    // place for it, and nobody else ever needs to be told.
    static thread_local Integer owned = -1;

    if (owned < 0) {
        if (0 == mSlotNumber) {
            owned = 0;
            return -1;
        }
        Integer mine = mGiven++ % mSlotNumber;
        if (mine < 0) {
            mine = -mine;
        }
        owned = mine;
    }
    return owned;
}

void DoubleAdder::AddToSlot(
    /* [in] */ Slot& slot,
    /* [in] */ Double x)
{
    // Adding to a double is not one instruction the way adding to a long is,
    // so what is done is: read what the slot holds, work out what it would
    // hold with x added, and swap that in - and should somebody else have got
    // there first, the swap is answered "no" and it is all done again with
    // what they left. That is the same loop java runs.
    Double held = slot.mTotal.load();
    while (!slot.mTotal.compare_exchange_weak(held, held + x)) {
        // compare_exchange_weak answers what the slot holds now in held, so
        // the next try starts from that; it may also answer "no" when nothing
        // changed, which is allowed and is why this is a loop.
    }
}

ECode DoubleAdder::Add(
    /* [in] */ Double x)
{
    Integer slot = SlotOfThisThread();
    if (slot < 0) {
        return NOERROR;
    }
    AddToSlot(mSlots[slot], x);
    return NOERROR;
}

ECode DoubleAdder::Sum(
    /* [out] */ Double& sum)
{
    Double total = mBase.load();
    for (Integer i = 0; i < mSlotNumber; i++) {
        total += mSlots[i].mTotal.load();
    }
    sum = total;
    return NOERROR;
}

ECode DoubleAdder::Reset()
{
    Double dropped = 0.0;
    return SumThenReset(dropped);
}

ECode DoubleAdder::SumThenReset(
    /* [out] */ Double& sum)
{
    Double total = mBase.exchange(0.0);
    for (Integer i = 0; i < mSlotNumber; i++) {
        total += mSlots[i].mTotal.exchange(0.0);
    }
    sum = total;
    return NOERROR;
}

ECode DoubleAdder::IsZero(
    /* [out] */ Boolean& zero)
{
    Double total = 0.0;
    Sum(total);
    zero = (0.0 == total);
    return NOERROR;
}

}  // namespace atomic
}  // namespace concurrent
}  // namespace util
}  // namespace como
