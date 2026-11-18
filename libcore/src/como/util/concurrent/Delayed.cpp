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

#include "como/util/concurrent/Delayed.h"

#include "como/util/concurrent/CTimeUnit.h"


namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_2(Delayed, SyncObject, IDelayed, IDelayedItem);

ECode Delayed::Constructor(
    /* [in] */ Long delay,
    /* [in] */ ITimeUnit* unit)
{
    return Constructor(delay, unit, nullptr);
}

ECode Delayed::Constructor(
    /* [in] */ Long delay,
    /* [in] */ ITimeUnit* unit,
    /* [in] */ IInterface* value)
{
    if (nullptr == unit) {
        return E_POINTER_NULL_EXCEPTION;
    }

    Long nanos = 0;
    FAIL_RETURN(unit->ToNanos(delay, nanos));

    mDue = std::chrono::steady_clock::now() + std::chrono::nanoseconds(nanos);
    mValue = value;
    return NOERROR;
}

ECode Delayed::GetValue(
    /* [out] */ AutoPtr<IInterface>& value)
{
    value = mValue;
    return NOERROR;
}

ECode Delayed::GetDelay(
    /* [in] */ ITimeUnit* unit,
    /* [out] */ Long& delay)
{
    if (nullptr == unit) {
        return E_POINTER_NULL_EXCEPTION;
    }

    /**
     * How long one of that unit lasts, in nanoseconds; the wait is answered in
     * units, which is what java's Delayed answers. A wait that is over answers
     * a number that is not positive, which is how the queue knows it has come
     * due.
     */
    Long one = 0;
    FAIL_RETURN(unit->ToNanos(1, one));
    if (one <= 0) {
        one = 1;
    }

    std::chrono::nanoseconds left = std::chrono::duration_cast<std::chrono::nanoseconds>(
            mDue - std::chrono::steady_clock::now());
    delay = (Long)(left.count() / one);

    return NOERROR;
}

ECode Delayed::CompareTo(
    /* [in] */ IInterface* other,
    /* [out] */ Integer& result)
{
    IDelayed* that = IDelayed::Probe(other);
    if (nullptr == that) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    // Both waits are asked in one unit, so what is compared is the wait and not
    // the unit each happened to be built with.
    AutoPtr<ITimeUnit> millis;
    FAIL_RETURN(CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis));

    Long mine = 0;
    Long theirs = 0;
    FAIL_RETURN(GetDelay(millis, mine));
    FAIL_RETURN(that->GetDelay(millis, theirs));

    result = (mine < theirs) ? -1 : ((mine > theirs) ? 1 : 0);
    return NOERROR;
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
