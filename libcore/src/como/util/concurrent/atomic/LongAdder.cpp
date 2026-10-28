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

#include "como/core/StringUtils.h"
#include "como/util/concurrent/atomic/LongAdder.h"

#include <thread>

namespace como {
namespace util {
namespace concurrent {
namespace atomic {

using como::core::IID_INumber;
using como::core::StringUtils;

/**
 * The most slots there ever are: java does not set a number either, and
 * there is nothing to be gained by more slots than there are threads to
 * keep them busy.
 */
static const Integer LONGADDER_MOST_SLOTS = 64;

COMO_INTERFACE_IMPL_2(LongAdder, SyncObject, ILongAdder, INumber);

ECode LongAdder::Constructor()
{
    unsigned howMany = std::thread::hardware_concurrency();
    if (howMany < 1) {
        howMany = 1;
    }
    if (howMany > (unsigned)LONGADDER_MOST_SLOTS) {
        howMany = (unsigned)LONGADDER_MOST_SLOTS;
    }

    mSlotNumber = (Integer)howMany;
    mSlots = new Slot[mSlotNumber];
    if (nullptr == mSlots) {
        mSlotNumber = 0;
        return E_OUT_OF_MEMORY_ERROR;
    }
    for (Integer i = 0; i < mSlotNumber; i++) {
        mSlots[i].mTotal = 0;
    }

    mBase = 0;
    mGiven = 0;
    return NOERROR;
}

LongAdder::~LongAdder()
{
    // The slots were made at the making and are nobody's but this total's.
    delete[] mSlots;
    mSlots = nullptr;
    mSlotNumber = 0;
}

Integer LongAdder::SlotOfThisThread()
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

ECode LongAdder::Add(
    /* [in] */ Long x)
{
    Integer slot = SlotOfThisThread();
    if (slot < 0) {
        return NOERROR;
    }
    mSlots[slot].mTotal.fetch_add(x);
    return NOERROR;
}

ECode LongAdder::Increment()
{
    return Add(1);
}

ECode LongAdder::Decrement()
{
    return Add(-1);
}

ECode LongAdder::Sum(
    /* [out] */ Long& sum)
{
    Long total = mBase.load();
    for (Integer i = 0; i < mSlotNumber; i++) {
        total += mSlots[i].mTotal.load();
    }
    sum = total;
    return NOERROR;
}

ECode LongAdder::Reset()
{
    Long dropped = 0;
    return SumThenReset(dropped);
}

ECode LongAdder::SumThenReset(
    /* [out] */ Long& sum)
{
    Long total = mBase.exchange(0);
    for (Integer i = 0; i < mSlotNumber; i++) {
        total += mSlots[i].mTotal.exchange(0);
    }
    sum = total;
    return NOERROR;
}

ECode LongAdder::IsZero(
    /* [out] */ Boolean& zero)
{
    Long total = 0;
    Sum(total);
    zero = (0 == total);
    return NOERROR;
}


/*
 * java's LongAdder is a Number as well: the six conversions answer the total
 * narrowed the way a long is narrowed, and toString answers the total as
 * String.valueOf would. None of them is a moment of its own - each brings the
 * slots together, which is what Sum does.
 */
ECode LongAdder::ToString(
    /* [out] */ String& desc)
{
    Long sum = 0;
    FAIL_RETURN(Sum(sum));
    desc = StringUtils::ToString(sum);
    return NOERROR;
}

ECode LongAdder::IntegerValue(
    /* [out] */ Integer& value)
{
    Long sum = 0;
    FAIL_RETURN(Sum(sum));
    value = (Integer)sum;
    return NOERROR;
}

ECode LongAdder::LongValue(
    /* [out] */ Long& value)
{
    return Sum(value);
}

ECode LongAdder::FloatValue(
    /* [out] */ Float& value)
{
    Long sum = 0;
    FAIL_RETURN(Sum(sum));
    value = (Float)sum;
    return NOERROR;
}

ECode LongAdder::DoubleValue(
    /* [out] */ Double& value)
{
    Long sum = 0;
    FAIL_RETURN(Sum(sum));
    value = (Double)sum;
    return NOERROR;
}

ECode LongAdder::ByteValue(
    /* [out] */ Byte& value)
{
    Long sum = 0;
    FAIL_RETURN(Sum(sum));
    value = (Byte)sum;
    return NOERROR;
}

ECode LongAdder::ShortValue(
    /* [out] */ Short& value)
{
    Long sum = 0;
    FAIL_RETURN(Sum(sum));
    value = (Short)sum;
    return NOERROR;
}


}
}
}
}
