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

#include "como/util/concurrent/TimeUnit.h"

#include "como/core/Thread.h"
#include "como.core.IInteger.h"
#include "como.core.ISynchronize.h"
#include "como.core.IThread.h"
#include "como.util.concurrent.ITimeUnit.h"

using como::core::IInteger;
using como::core::ISynchronize;
using como::core::IThread;
using como::core::Thread;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(TimeUnit, SyncObject, ITimeUnit);

const Long TimeUnit::NANOS_OF[] = {
    1LL,                    // NANOSECONDS
    1000LL,                 // MICROSECONDS
    1000LL * 1000LL,        // MILLISECONDS
    1000LL * 1000LL * 1000LL,              // SECONDS
    1000LL * 1000LL * 1000LL * 60LL,       // MINUTES
    1000LL * 1000LL * 1000LL * 60LL * 60LL,             // HOURS
    1000LL * 1000LL * 1000LL * 60LL * 60LL * 24LL       // DAYS
};

const char* const TimeUnit::NAME_OF[] = {
    "NANOSECONDS",
    "MICROSECONDS",
    "MILLISECONDS",
    "SECONDS",
    "MINUTES",
    "HOURS",
    "DAYS"
};

Boolean TimeUnit::IsAUnit(
    /* [in] */ Integer n)
{
    return (n >= ITimeUnit::NANOSECONDS) && (n <= ITimeUnit::DAYS);
}

Long TimeUnit::Scale(
    /* [in] */ Long count,
    /* [in] */ Integer from,
    /* [in] */ Integer to)
{
    Long fromNanos = NANOS_OF[from];
    Long toNanos = NANOS_OF[to];

    if (fromNanos == toNanos) {
        return count;
    }

    if (fromNanos < toNanos) {
        // Going to a bigger way of counting, which takes away: 1000
        // nanoseconds is one microsecond, and what does not make a whole one
        // is dropped, towards zero as java.util.concurrent.TimeUnit does.
        return count / (toNanos / fromNanos);
    }

    // Going to a smaller way of counting, which multiplies. What would not
    // fit is not left to come out wrong: it stops at the largest or the
    // smallest a long can hold, which is what java.util.concurrent.TimeUnit
    // does and what every caller that turns a timeout into another unit
    // depends on.
    Long mult = fromNanos / toNanos;
    Long over = MAX_LONG / mult;
    if (count > over) {
        return MAX_LONG;
    }
    if (count < -over) {
        return MIN_LONG;
    }
    return count * mult;
}

ECode TimeUnit::Constructor(
    /* [in] */ Integer unit)
{
    if (!IsAUnit(unit)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    mUnit = unit;
    return NOERROR;
}

ECode TimeUnit::GetUnit(
    /* [out] */ Integer& unit)
{
    unit = mUnit;
    return NOERROR;
}

ECode TimeUnit::Convert(
    /* [in] */ Long count,
    /* [in] */ ITimeUnit* source,
    /* [out] */ Long& value)
{
    if (nullptr == source) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer from;
    FAIL_RETURN(source->GetUnit(from));
    if (!IsAUnit(from)) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    value = Scale(count, from, mUnit);
    return NOERROR;
}

ECode TimeUnit::ToNanos(
    /* [in] */ Long count,
    /* [out] */ Long& value)
{
    value = Scale(count, mUnit, ITimeUnit::NANOSECONDS);
    return NOERROR;
}

ECode TimeUnit::ToMicros(
    /* [in] */ Long count,
    /* [out] */ Long& value)
{
    value = Scale(count, mUnit, ITimeUnit::MICROSECONDS);
    return NOERROR;
}

ECode TimeUnit::ToMillis(
    /* [in] */ Long count,
    /* [out] */ Long& value)
{
    value = Scale(count, mUnit, ITimeUnit::MILLISECONDS);
    return NOERROR;
}

ECode TimeUnit::ToSeconds(
    /* [in] */ Long count,
    /* [out] */ Long& value)
{
    value = Scale(count, mUnit, ITimeUnit::SECONDS);
    return NOERROR;
}

ECode TimeUnit::ToMinutes(
    /* [in] */ Long count,
    /* [out] */ Long& value)
{
    value = Scale(count, mUnit, ITimeUnit::MINUTES);
    return NOERROR;
}

ECode TimeUnit::ToHours(
    /* [in] */ Long count,
    /* [out] */ Long& value)
{
    value = Scale(count, mUnit, ITimeUnit::HOURS);
    return NOERROR;
}

ECode TimeUnit::ToDays(
    /* [in] */ Long count,
    /* [out] */ Long& value)
{
    value = Scale(count, mUnit, ITimeUnit::DAYS);
    return NOERROR;
}

ECode TimeUnit::GetName(
    /* [out] */ String& name)
{
    name = String(NAME_OF[mUnit]);
    return NOERROR;
}

ECode TimeUnit::ToString(
    /* [out] */ String& desc)
{
    desc = String(NAME_OF[mUnit]);
    return NOERROR;
}

ECode TimeUnit::Sleep(
    /* [in] */ Long timeout)
{
    // A timeout that is not positive sleeps not at all and is no error, which
    // is what java.util.concurrent.TimeUnit does.
    if (timeout <= 0) {
        return NOERROR;
    }

    Long millis = Scale(timeout, mUnit, ITimeUnit::MILLISECONDS);
    /**
     * What stands below the last whole millisecond, the way java's
     * excessNanos answers it for every way of counting (B260): nothing at
     * all for a way of counting that is a millisecond or bigger - the
     * whole-of-it conversion to nanoseconds saturates for the very values
     * this one sees, and what the difference would then hand over is nobody's
     * number to sleep by; the whole difference for nanoseconds; and for
     * microseconds the plain arithmetic, which wraps the way java lets it
     * wrap, and the truncation of that is what java hands Thread.sleep.
     */
    Integer nanos = 0;
    if (mUnit == ITimeUnit::NANOSECONDS) {
        nanos = (Integer)(timeout - millis * 1000000);
    }
    else if (mUnit == ITimeUnit::MICROSECONDS) {
        unsigned long long total =
                (unsigned long long)timeout * 1000ULL;
        unsigned long long slept =
                (unsigned long long)millis * 1000000ULL;
        nanos = (Integer)(Long)(total - slept);
    }
    return Thread::Sleep(millis, nanos);
}

ECode TimeUnit::TimedWait(
    /* [in] */ IInterface* obj,
    /* [in] */ Long timeout)
{
    // The time is looked at before obj is, which is what java does: nothing
    // is asked of obj while the time is not positive, so waiting on nothing
    // at all for no time is waiting not at all, and not a refusal.
    if (timeout <= 0) {
        return NOERROR;
    }
    if (nullptr == obj) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<ISynchronize> sync = ISynchronize::Probe(obj);
    if (nullptr == sync) {
        return como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    Long millis = Scale(timeout, mUnit, ITimeUnit::MILLISECONDS);
    Long nanos = Scale(timeout, mUnit, ITimeUnit::NANOSECONDS)
            - Scale(millis, ITimeUnit::MILLISECONDS, ITimeUnit::NANOSECONDS);
    return sync->Wait(millis, (Integer)nanos);
}

ECode TimeUnit::TimedJoin(
    /* [in] */ IThread* thread,
    /* [in] */ Long timeout)
{
    // The time is looked at before thread is, for the same reason TimedWait
    // looks at it before obj: nothing is asked of the thread while the time
    // is not positive.
    if (timeout <= 0) {
        return NOERROR;
    }
    if (nullptr == thread) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Long millis = Scale(timeout, mUnit, ITimeUnit::MILLISECONDS);
    Long nanos = Scale(timeout, mUnit, ITimeUnit::NANOSECONDS)
            - Scale(millis, ITimeUnit::MILLISECONDS, ITimeUnit::NANOSECONDS);
    return thread->Join(millis, (Integer)nanos);
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
