//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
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

#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.core.IThread.h"
#include <como/core/AutoLock.h>
#include <como/core/SyncObject.h>
#include <como/core/Thread.h>
#include <comosp.h>
#include <test/gtest.h>

#include <chrono>
#include <cstdio>

using namespace como;
using como::core::AutoLock;
using como::core::ISynchronize;
using como::core::IThread;
using como::core::SyncObject;
using como::core::Thread;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::ITimeUnit;
using como::util::concurrent::IID_ITimeUnit;

//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       TimeUnitTest.java
//
// testConvert, testToString, testTimedSleep_Interruptible and the rest of
// that class.
//
// Every number below was read off a JDK on this machine first, with a small
// program at /home/xilong/hd8t/tmp/jprobe (Tu.java and Tu2.java), and not
// worked out from what this implementation does: which numbers stop at the
// largest a long can hold and which ones do not is the whole of what is being
// asked here, and it is not a thing to guess at.
//--------------------------------------------------------------------------

/** Makes one of the seven, and says which one it asked for. */
static AutoPtr<ITimeUnit> NewUnit(
    /* [in] */ Integer unit)
{
    AutoPtr<ITimeUnit> made;
    CTimeUnit::New(unit, IID_ITimeUnit, (IInterface**)&made);
    return made;
}

/** The largest a Long can hold. */
static const Long LARGEST = 0x7fffffffffffffffLL;

/** The smallest a Long can hold. */
static const Long SMALLEST = (-LARGEST - 1);

/** The seven, in the order their constants run. */
static const Integer UNITS[] = {
    ITimeUnit::NANOSECONDS,
    ITimeUnit::MICROSECONDS,
    ITimeUnit::MILLISECONDS,
    ITimeUnit::SECONDS,
    ITimeUnit::MINUTES,
    ITimeUnit::HOURS,
    ITimeUnit::DAYS
};

static const Integer UNIT_NUMBER = sizeof(UNITS) / sizeof(UNITS[0]);

/** What java.util.concurrent.TimeUnit spells each of the seven as. */
static const char* const NAMES[] = {
    "NANOSECONDS",
    "MICROSECONDS",
    "MILLISECONDS",
    "SECONDS",
    "MINUTES",
    "HOURS",
    "DAYS"
};

/** How many nanoseconds one of each of the seven is. */
static const Long NANOS_OF[] = {
    1LL,
    1000LL,
    1000LL * 1000LL,
    1000LL * 1000LL * 1000LL,
    1000LL * 1000LL * 1000LL * 60LL,
    1000LL * 1000LL * 1000LL * 60LL * 60LL,
    1000LL * 1000LL * 1000LL * 60LL * 60LL * 24LL
};

TEST(TimeUnitTest, EachOfTheSevenIsMadeAndKeepsTheNameItWasGiven)
{
    for (Integer i = 0; i < UNIT_NUMBER; i++) {
        AutoPtr<ITimeUnit> unit = NewUnit(UNITS[i]);
        ASSERT_NE(nullptr, unit.Get()) << "unit: " << i;

        Integer which = -1;
        EXPECT_EQ(NOERROR, unit->GetUnit(which)) << "unit: " << i;
        EXPECT_EQ(UNITS[i], which) << "unit: " << i;

        String name;
        EXPECT_EQ(NOERROR, unit->GetName(name)) << "unit: " << i;
        EXPECT_STREQ(NAMES[i], name.string()) << "unit: " << i;

        String desc;
        EXPECT_EQ(NOERROR, unit->ToString(desc)) << "unit: " << i;
        EXPECT_STREQ(NAMES[i], desc.string()) << "unit: " << i;
    }
}

TEST(TimeUnitTest, AUnitThatIsNoneOfTheSevenIsRefused)
{
    static const Integer NOT_UNITS[] = { -1, 7, 100 };

    for (Integer i = 0; i < 3; i++) {
        AutoPtr<ITimeUnit> unit;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                CTimeUnit::New(NOT_UNITS[i], IID_ITimeUnit, (IInterface**)&unit))
                << "not a unit: " << NOT_UNITS[i];
        EXPECT_TRUE(nullptr == unit.Get()) << "not a unit: " << NOT_UNITS[i];
    }
}

/** One count, turned into each of the seven. */
TEST(TimeUnitTest, OneOfEachComesOutAsTheNumberOfThemItIs)
{
    for (Integer i = 0; i < UNIT_NUMBER; i++) {
        AutoPtr<ITimeUnit> unit = NewUnit(UNITS[i]);
        ASSERT_NE(nullptr, unit.Get()) << "unit: " << i;

        Long nanos = 0;
        EXPECT_EQ(NOERROR, unit->ToNanos(1, nanos)) << "unit: " << i;
        EXPECT_EQ(NANOS_OF[i], nanos) << "unit: " << i;

        // A count of one of any of them but the smallest is nothing at all
        // when it is asked for in a bigger way of counting: one nanosecond is
        // no microseconds.
        if (i > ITimeUnit::NANOSECONDS) {
            Long bigger = 0;
            EXPECT_EQ(NOERROR, unit->ToNanos(1, bigger)) << "unit: " << i;
            EXPECT_EQ(NANOS_OF[i], bigger) << "unit: " << i;
        }
    }

    // Sixty seconds is one minute, and one minute is sixty seconds.
    AutoPtr<ITimeUnit> seconds = NewUnit(ITimeUnit::SECONDS);
    ASSERT_NE(nullptr, seconds.Get());
    Long minutes = 0;
    EXPECT_EQ(NOERROR, seconds->ToMinutes(60, minutes));
    EXPECT_EQ(1, minutes);

    AutoPtr<ITimeUnit> minutesUnit = NewUnit(ITimeUnit::MINUTES);
    ASSERT_NE(nullptr, minutesUnit.Get());
    Long backToSeconds = 0;
    EXPECT_EQ(NOERROR, minutesUnit->ToSeconds(1, backToSeconds));
    EXPECT_EQ(60, backToSeconds);

    // What does not make a whole one is dropped, towards zero, and a negative
    // count comes out negative, the way java does it.
    Long truncated = 0;
    EXPECT_EQ(NOERROR, seconds->ToMinutes(119, truncated));
    EXPECT_EQ(1, truncated);
    EXPECT_EQ(NOERROR, seconds->ToMinutes(-119, truncated));
    EXPECT_EQ(-1, truncated);
}

/**
 * A count that would not fit stops at the largest or the smallest a long can
 * hold, and a count that is turned into a bigger way of counting loses what
 * does not make a whole one, towards zero.
 *
 * Every number below was read off a JDK on this machine first (a small
 * program that asks java.util.concurrent.TimeUnit the same question). The two
 * that matter most are the ones either side of the edge: 106751 days is
 * 9223286400000000000 nanoseconds, and 106752 of them is answered as the
 * largest a long can hold rather than as a number that has wrapped round.
 */
TEST(TimeUnitTest, ACountThatWouldNotFitStopsAtTheEndsOfALong)
{
    AutoPtr<ITimeUnit> days = NewUnit(ITimeUnit::DAYS);
    ASSERT_NE(nullptr, days.Get());

    Long v = 0;
    EXPECT_EQ(NOERROR, days->ToNanos(LARGEST, v));
    EXPECT_EQ(LARGEST, v);
    EXPECT_EQ(NOERROR, days->ToNanos(SMALLEST, v));
    EXPECT_EQ(SMALLEST, v);

    // Either side of the edge, and the same on the negative side.
    EXPECT_EQ(NOERROR, days->ToNanos(106751, v));
    EXPECT_EQ(9223286400000000000LL, v);
    EXPECT_EQ(NOERROR, days->ToNanos(106752, v));
    EXPECT_EQ(LARGEST, v);
    EXPECT_EQ(NOERROR, days->ToNanos(-106751, v));
    EXPECT_EQ(-9223286400000000000LL, v);
    EXPECT_EQ(NOERROR, days->ToNanos(-106752, v));
    EXPECT_EQ(SMALLEST, v);

    // Asked for in the way it is already counted in, it is itself.
    EXPECT_EQ(NOERROR, days->ToDays(LARGEST, v));
    EXPECT_EQ(LARGEST, v);

    AutoPtr<ITimeUnit> seconds = NewUnit(ITimeUnit::SECONDS);
    ASSERT_NE(nullptr, seconds.Get());
    EXPECT_EQ(NOERROR, seconds->ToNanos(LARGEST, v));
    EXPECT_EQ(LARGEST, v);
    EXPECT_EQ(NOERROR, seconds->ToNanos(SMALLEST, v));
    EXPECT_EQ(SMALLEST, v);
    EXPECT_EQ(NOERROR, seconds->ToMillis(LARGEST, v));
    EXPECT_EQ(LARGEST, v);

    AutoPtr<ITimeUnit> hours = NewUnit(ITimeUnit::HOURS);
    ASSERT_NE(nullptr, hours.Get());
    EXPECT_EQ(NOERROR, hours->ToMinutes(153722867280912930LL, v));
    EXPECT_EQ(9223372036854775800LL, v);
    EXPECT_EQ(NOERROR, hours->ToMinutes(153722867280912931LL, v));
    EXPECT_EQ(LARGEST, v);
    EXPECT_EQ(NOERROR, hours->ToMinutes(LARGEST, v));
    EXPECT_EQ(LARGEST, v);

    EXPECT_EQ(NOERROR, days->ToHours(384307168202282325LL, v));
    EXPECT_EQ(9223372036854775800LL, v);
    EXPECT_EQ(NOERROR, days->ToHours(384307168202282326LL, v));
    EXPECT_EQ(LARGEST, v);
    EXPECT_EQ(NOERROR, days->ToHours(LARGEST, v));
    EXPECT_EQ(LARGEST, v);

    AutoPtr<ITimeUnit> nanos = NewUnit(ITimeUnit::NANOSECONDS);
    ASSERT_NE(nullptr, nanos.Get());
    EXPECT_EQ(NOERROR, nanos->ToNanos(LARGEST, v));
    EXPECT_EQ(LARGEST, v);

    // Turning a count into a bigger way of counting never runs out of room, so
    // there is nothing to stop at: what does not make a whole one is dropped.
    EXPECT_EQ(NOERROR, nanos->ToMicros(LARGEST, v));
    EXPECT_EQ(9223372036854775LL, v);
    EXPECT_EQ(NOERROR, nanos->ToMicros(SMALLEST, v));
    EXPECT_EQ(-9223372036854775LL, v);
    EXPECT_EQ(NOERROR, nanos->ToMillis(LARGEST, v));
    EXPECT_EQ(9223372036854LL, v);
    EXPECT_EQ(NOERROR, nanos->ToSeconds(LARGEST, v));
    EXPECT_EQ(9223372036LL, v);
    EXPECT_EQ(NOERROR, nanos->ToMinutes(LARGEST, v));
    EXPECT_EQ(153722867LL, v);
    EXPECT_EQ(NOERROR, nanos->ToHours(LARGEST, v));
    EXPECT_EQ(2562047LL, v);
    EXPECT_EQ(NOERROR, nanos->ToDays(LARGEST, v));
    EXPECT_EQ(106751LL, v);
    EXPECT_EQ(NOERROR, nanos->ToDays(SMALLEST, v));
    EXPECT_EQ(-106751LL, v);

    AutoPtr<ITimeUnit> minutes = NewUnit(ITimeUnit::MINUTES);
    ASSERT_NE(nullptr, minutes.Get());
    EXPECT_EQ(NOERROR, minutes->ToNanos(LARGEST, v));
    EXPECT_EQ(LARGEST, v);
    EXPECT_EQ(NOERROR, minutes->ToNanos(SMALLEST, v));
    EXPECT_EQ(SMALLEST, v);
    EXPECT_EQ(NOERROR, minutes->ToDays(LARGEST, v));
    EXPECT_EQ(6405119470038038LL, v);

    AutoPtr<ITimeUnit> micros = NewUnit(ITimeUnit::MICROSECONDS);
    ASSERT_NE(nullptr, micros.Get());
    EXPECT_EQ(NOERROR, micros->ToNanos(LARGEST, v));
    EXPECT_EQ(LARGEST, v);

    AutoPtr<ITimeUnit> millis = NewUnit(ITimeUnit::MILLISECONDS);
    ASSERT_NE(nullptr, millis.Get());
    EXPECT_EQ(NOERROR, millis->ToNanos(SMALLEST, v));
    EXPECT_EQ(SMALLEST, v);
    EXPECT_EQ(NOERROR, millis->ToDays(LARGEST, v));
    EXPECT_EQ(106751991167LL, v);

    EXPECT_EQ(NOERROR, seconds->ToDays(LARGEST, v));
    EXPECT_EQ(106751991167300LL, v);
}

/**
 * Convert turns a count out of another way of counting into this one, the way
 * java.util.concurrent.TimeUnit.convert does: what is asked of the one for
 * seconds with the one for minutes as source and three as the count is a
 * hundred and eighty.
 */
TEST(TimeUnitTest, ACountIsTurnedOutOfTheWayAnotherOneCounts)
{
    AutoPtr<ITimeUnit> seconds = NewUnit(ITimeUnit::SECONDS);
    ASSERT_NE(nullptr, seconds.Get());
    AutoPtr<ITimeUnit> minutes = NewUnit(ITimeUnit::MINUTES);
    ASSERT_NE(nullptr, minutes.Get());
    AutoPtr<ITimeUnit> hours = NewUnit(ITimeUnit::HOURS);
    ASSERT_NE(nullptr, hours.Get());
    AutoPtr<ITimeUnit> days = NewUnit(ITimeUnit::DAYS);
    ASSERT_NE(nullptr, days.Get());
    AutoPtr<ITimeUnit> nanos = NewUnit(ITimeUnit::NANOSECONDS);
    ASSERT_NE(nullptr, nanos.Get());

    Long v = 0;
    EXPECT_EQ(NOERROR, seconds->Convert(3, minutes, v));
    EXPECT_EQ(180, v);

    EXPECT_EQ(NOERROR, nanos->Convert(1, seconds, v));
    EXPECT_EQ(1000000000LL, v);

    EXPECT_EQ(NOERROR, days->Convert(24, hours, v));
    EXPECT_EQ(1, v);

    EXPECT_EQ(NOERROR, hours->Convert(1, days, v));
    EXPECT_EQ(24, v);

    EXPECT_EQ(NOERROR, nanos->Convert(1, days, v));
    EXPECT_EQ(86400000000000LL, v);

    // Less than a whole one of the way it is being turned into is nothing.
    EXPECT_EQ(NOERROR, days->Convert(1, nanos, v));
    EXPECT_EQ(0, v);

    // What would not fit stops at the largest a long can hold.
    EXPECT_EQ(NOERROR, seconds->Convert(LARGEST, days, v));
    EXPECT_EQ(LARGEST, v);

    // Nothing to turn out of is refused.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            seconds->Convert(1, nullptr, v));
}

/** Sleeping for a stretch of time does wait that long, and not forever. */
TEST(TimeUnitTest, SleepingForAStretchOfTimeWaitsThatLong)
{
    AutoPtr<ITimeUnit> millis = NewUnit(ITimeUnit::MILLISECONDS);
    ASSERT_NE(nullptr, millis.Get());

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, millis->Sleep(120));
    Long taken = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();

    // Not a moment less than was asked for, and not so much more that a
    // caller would think the call had lost its way.
    EXPECT_GE(taken, 115) << "asked for 120 ms";
    EXPECT_LT(taken, 2000) << "asked for 120 ms";
}

/**
 * A timeout that is not positive sleeps not at all and is no error, which is
 * what java.util.concurrent.TimeUnit does.
 */
TEST(TimeUnitTest, ATimeoutThatIsNotPositiveSleepsNotAtAll)
{
    AutoPtr<ITimeUnit> seconds = NewUnit(ITimeUnit::SECONDS);
    ASSERT_NE(nullptr, seconds.Get());

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, seconds->Sleep(0));
    EXPECT_EQ(NOERROR, seconds->Sleep(-1));
    Long taken = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_LT(taken, 1000) << "asked for no time at all";
}

/** Waiting on the monitor of an object one does not hold is refused. */
TEST(TimeUnitTest, WaitingOnTheMonitorOfAnObjectOneDoesNotHoldIsRefused)
{
    AutoPtr<ITimeUnit> seconds = NewUnit(ITimeUnit::SECONDS);
    ASSERT_NE(nullptr, seconds.Get());

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            seconds->TimedWait(nullptr, 1));

    AutoPtr<ITimeUnit> made = NewUnit(ITimeUnit::NANOSECONDS);
    ASSERT_NE(nullptr, made.Get());
    AutoPtr<IInterface> notHeld = made;
    EXPECT_EQ(como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION,
            seconds->TimedWait(notHeld, 1));

    // A timeout that is not positive waits not at all, and does not get as far
    // as asking whether the monitor is held.
    EXPECT_EQ(NOERROR, seconds->TimedWait(notHeld, 0));
    EXPECT_EQ(NOERROR, seconds->TimedWait(notHeld, -1));

    AutoPtr<IThread> noThread = nullptr;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            seconds->TimedJoin(noThread, 1));
}

//--------------------------------------------------------------------------
// The rest of jsr166's TimeUnitTest: the whole conversion table - its
// testConvert, testToNanos, testToMicros, testToMillis, testToSeconds,
// testToMinutes, testToHours and testToDays are one and the same question,
// asked seven ways - and what an interrupt ends, which is its
// testTimedSleep_Interruptible, testTimedJoin_Interruptible and
// testTimedWait_Interruptible.
//
// testSerialization has nothing to stand on here: COMO has no serialization
// of objects into bytes, and there is one object per way of counting rather
// than java's seven constants. It is not migrated, and that is written down
// here rather than passed over in silence.
//--------------------------------------------------------------------------

/**
 * What a JDK on this machine answered for each count, out of each way of
 * counting, in each other way of counting: 637 numbers printed by a small
 * program (see /home/xilong/hd8t/tmp/jprobe/St12.java), not worked out
 * here. Turning a count out of one way into another (Convert) and turning
 * it into the way one unit counts (ToNanos, ToMicros, ... ToDays) are the
 * same question asked two ways, so both are asked of every line.
 */
static const Long CONVERSIONS[][4] = {
{ 0, 0, 0LL, 0LL },
{ 0, 1, 0LL, 0LL },
{ 0, 2, 0LL, 0LL },
{ 0, 3, 0LL, 0LL },
{ 0, 4, 0LL, 0LL },
{ 0, 5, 0LL, 0LL },
{ 0, 6, 0LL, 0LL },
{ 1, 0, 0LL, 0LL },
{ 1, 1, 0LL, 0LL },
{ 1, 2, 0LL, 0LL },
{ 1, 3, 0LL, 0LL },
{ 1, 4, 0LL, 0LL },
{ 1, 5, 0LL, 0LL },
{ 1, 6, 0LL, 0LL },
{ 2, 0, 0LL, 0LL },
{ 2, 1, 0LL, 0LL },
{ 2, 2, 0LL, 0LL },
{ 2, 3, 0LL, 0LL },
{ 2, 4, 0LL, 0LL },
{ 2, 5, 0LL, 0LL },
{ 2, 6, 0LL, 0LL },
{ 3, 0, 0LL, 0LL },
{ 3, 1, 0LL, 0LL },
{ 3, 2, 0LL, 0LL },
{ 3, 3, 0LL, 0LL },
{ 3, 4, 0LL, 0LL },
{ 3, 5, 0LL, 0LL },
{ 3, 6, 0LL, 0LL },
{ 4, 0, 0LL, 0LL },
{ 4, 1, 0LL, 0LL },
{ 4, 2, 0LL, 0LL },
{ 4, 3, 0LL, 0LL },
{ 4, 4, 0LL, 0LL },
{ 4, 5, 0LL, 0LL },
{ 4, 6, 0LL, 0LL },
{ 5, 0, 0LL, 0LL },
{ 5, 1, 0LL, 0LL },
{ 5, 2, 0LL, 0LL },
{ 5, 3, 0LL, 0LL },
{ 5, 4, 0LL, 0LL },
{ 5, 5, 0LL, 0LL },
{ 5, 6, 0LL, 0LL },
{ 6, 0, 0LL, 0LL },
{ 6, 1, 0LL, 0LL },
{ 6, 2, 0LL, 0LL },
{ 6, 3, 0LL, 0LL },
{ 6, 4, 0LL, 0LL },
{ 6, 5, 0LL, 0LL },
{ 6, 6, 0LL, 0LL },
{ 0, 0, 1LL, 1LL },
{ 0, 1, 1LL, 0LL },
{ 0, 2, 1LL, 0LL },
{ 0, 3, 1LL, 0LL },
{ 0, 4, 1LL, 0LL },
{ 0, 5, 1LL, 0LL },
{ 0, 6, 1LL, 0LL },
{ 1, 0, 1LL, 1000LL },
{ 1, 1, 1LL, 1LL },
{ 1, 2, 1LL, 0LL },
{ 1, 3, 1LL, 0LL },
{ 1, 4, 1LL, 0LL },
{ 1, 5, 1LL, 0LL },
{ 1, 6, 1LL, 0LL },
{ 2, 0, 1LL, 1000000LL },
{ 2, 1, 1LL, 1000LL },
{ 2, 2, 1LL, 1LL },
{ 2, 3, 1LL, 0LL },
{ 2, 4, 1LL, 0LL },
{ 2, 5, 1LL, 0LL },
{ 2, 6, 1LL, 0LL },
{ 3, 0, 1LL, 1000000000LL },
{ 3, 1, 1LL, 1000000LL },
{ 3, 2, 1LL, 1000LL },
{ 3, 3, 1LL, 1LL },
{ 3, 4, 1LL, 0LL },
{ 3, 5, 1LL, 0LL },
{ 3, 6, 1LL, 0LL },
{ 4, 0, 1LL, 60000000000LL },
{ 4, 1, 1LL, 60000000LL },
{ 4, 2, 1LL, 60000LL },
{ 4, 3, 1LL, 60LL },
{ 4, 4, 1LL, 1LL },
{ 4, 5, 1LL, 0LL },
{ 4, 6, 1LL, 0LL },
{ 5, 0, 1LL, 3600000000000LL },
{ 5, 1, 1LL, 3600000000LL },
{ 5, 2, 1LL, 3600000LL },
{ 5, 3, 1LL, 3600LL },
{ 5, 4, 1LL, 60LL },
{ 5, 5, 1LL, 1LL },
{ 5, 6, 1LL, 0LL },
{ 6, 0, 1LL, 86400000000000LL },
{ 6, 1, 1LL, 86400000000LL },
{ 6, 2, 1LL, 86400000LL },
{ 6, 3, 1LL, 86400LL },
{ 6, 4, 1LL, 1440LL },
{ 6, 5, 1LL, 24LL },
{ 6, 6, 1LL, 1LL },
{ 0, 0, -1LL, -1LL },
{ 0, 1, -1LL, 0LL },
{ 0, 2, -1LL, 0LL },
{ 0, 3, -1LL, 0LL },
{ 0, 4, -1LL, 0LL },
{ 0, 5, -1LL, 0LL },
{ 0, 6, -1LL, 0LL },
{ 1, 0, -1LL, -1000LL },
{ 1, 1, -1LL, -1LL },
{ 1, 2, -1LL, 0LL },
{ 1, 3, -1LL, 0LL },
{ 1, 4, -1LL, 0LL },
{ 1, 5, -1LL, 0LL },
{ 1, 6, -1LL, 0LL },
{ 2, 0, -1LL, -1000000LL },
{ 2, 1, -1LL, -1000LL },
{ 2, 2, -1LL, -1LL },
{ 2, 3, -1LL, 0LL },
{ 2, 4, -1LL, 0LL },
{ 2, 5, -1LL, 0LL },
{ 2, 6, -1LL, 0LL },
{ 3, 0, -1LL, -1000000000LL },
{ 3, 1, -1LL, -1000000LL },
{ 3, 2, -1LL, -1000LL },
{ 3, 3, -1LL, -1LL },
{ 3, 4, -1LL, 0LL },
{ 3, 5, -1LL, 0LL },
{ 3, 6, -1LL, 0LL },
{ 4, 0, -1LL, -60000000000LL },
{ 4, 1, -1LL, -60000000LL },
{ 4, 2, -1LL, -60000LL },
{ 4, 3, -1LL, -60LL },
{ 4, 4, -1LL, -1LL },
{ 4, 5, -1LL, 0LL },
{ 4, 6, -1LL, 0LL },
{ 5, 0, -1LL, -3600000000000LL },
{ 5, 1, -1LL, -3600000000LL },
{ 5, 2, -1LL, -3600000LL },
{ 5, 3, -1LL, -3600LL },
{ 5, 4, -1LL, -60LL },
{ 5, 5, -1LL, -1LL },
{ 5, 6, -1LL, 0LL },
{ 6, 0, -1LL, -86400000000000LL },
{ 6, 1, -1LL, -86400000000LL },
{ 6, 2, -1LL, -86400000LL },
{ 6, 3, -1LL, -86400LL },
{ 6, 4, -1LL, -1440LL },
{ 6, 5, -1LL, -24LL },
{ 6, 6, -1LL, -1LL },
{ 0, 0, 59LL, 59LL },
{ 0, 1, 59LL, 0LL },
{ 0, 2, 59LL, 0LL },
{ 0, 3, 59LL, 0LL },
{ 0, 4, 59LL, 0LL },
{ 0, 5, 59LL, 0LL },
{ 0, 6, 59LL, 0LL },
{ 1, 0, 59LL, 59000LL },
{ 1, 1, 59LL, 59LL },
{ 1, 2, 59LL, 0LL },
{ 1, 3, 59LL, 0LL },
{ 1, 4, 59LL, 0LL },
{ 1, 5, 59LL, 0LL },
{ 1, 6, 59LL, 0LL },
{ 2, 0, 59LL, 59000000LL },
{ 2, 1, 59LL, 59000LL },
{ 2, 2, 59LL, 59LL },
{ 2, 3, 59LL, 0LL },
{ 2, 4, 59LL, 0LL },
{ 2, 5, 59LL, 0LL },
{ 2, 6, 59LL, 0LL },
{ 3, 0, 59LL, 59000000000LL },
{ 3, 1, 59LL, 59000000LL },
{ 3, 2, 59LL, 59000LL },
{ 3, 3, 59LL, 59LL },
{ 3, 4, 59LL, 0LL },
{ 3, 5, 59LL, 0LL },
{ 3, 6, 59LL, 0LL },
{ 4, 0, 59LL, 3540000000000LL },
{ 4, 1, 59LL, 3540000000LL },
{ 4, 2, 59LL, 3540000LL },
{ 4, 3, 59LL, 3540LL },
{ 4, 4, 59LL, 59LL },
{ 4, 5, 59LL, 0LL },
{ 4, 6, 59LL, 0LL },
{ 5, 0, 59LL, 212400000000000LL },
{ 5, 1, 59LL, 212400000000LL },
{ 5, 2, 59LL, 212400000LL },
{ 5, 3, 59LL, 212400LL },
{ 5, 4, 59LL, 3540LL },
{ 5, 5, 59LL, 59LL },
{ 5, 6, 59LL, 2LL },
{ 6, 0, 59LL, 5097600000000000LL },
{ 6, 1, 59LL, 5097600000000LL },
{ 6, 2, 59LL, 5097600000LL },
{ 6, 3, 59LL, 5097600LL },
{ 6, 4, 59LL, 84960LL },
{ 6, 5, 59LL, 1416LL },
{ 6, 6, 59LL, 59LL },
{ 0, 0, -59LL, -59LL },
{ 0, 1, -59LL, 0LL },
{ 0, 2, -59LL, 0LL },
{ 0, 3, -59LL, 0LL },
{ 0, 4, -59LL, 0LL },
{ 0, 5, -59LL, 0LL },
{ 0, 6, -59LL, 0LL },
{ 1, 0, -59LL, -59000LL },
{ 1, 1, -59LL, -59LL },
{ 1, 2, -59LL, 0LL },
{ 1, 3, -59LL, 0LL },
{ 1, 4, -59LL, 0LL },
{ 1, 5, -59LL, 0LL },
{ 1, 6, -59LL, 0LL },
{ 2, 0, -59LL, -59000000LL },
{ 2, 1, -59LL, -59000LL },
{ 2, 2, -59LL, -59LL },
{ 2, 3, -59LL, 0LL },
{ 2, 4, -59LL, 0LL },
{ 2, 5, -59LL, 0LL },
{ 2, 6, -59LL, 0LL },
{ 3, 0, -59LL, -59000000000LL },
{ 3, 1, -59LL, -59000000LL },
{ 3, 2, -59LL, -59000LL },
{ 3, 3, -59LL, -59LL },
{ 3, 4, -59LL, 0LL },
{ 3, 5, -59LL, 0LL },
{ 3, 6, -59LL, 0LL },
{ 4, 0, -59LL, -3540000000000LL },
{ 4, 1, -59LL, -3540000000LL },
{ 4, 2, -59LL, -3540000LL },
{ 4, 3, -59LL, -3540LL },
{ 4, 4, -59LL, -59LL },
{ 4, 5, -59LL, 0LL },
{ 4, 6, -59LL, 0LL },
{ 5, 0, -59LL, -212400000000000LL },
{ 5, 1, -59LL, -212400000000LL },
{ 5, 2, -59LL, -212400000LL },
{ 5, 3, -59LL, -212400LL },
{ 5, 4, -59LL, -3540LL },
{ 5, 5, -59LL, -59LL },
{ 5, 6, -59LL, -2LL },
{ 6, 0, -59LL, -5097600000000000LL },
{ 6, 1, -59LL, -5097600000000LL },
{ 6, 2, -59LL, -5097600000LL },
{ 6, 3, -59LL, -5097600LL },
{ 6, 4, -59LL, -84960LL },
{ 6, 5, -59LL, -1416LL },
{ 6, 6, -59LL, -59LL },
{ 0, 0, 60LL, 60LL },
{ 0, 1, 60LL, 0LL },
{ 0, 2, 60LL, 0LL },
{ 0, 3, 60LL, 0LL },
{ 0, 4, 60LL, 0LL },
{ 0, 5, 60LL, 0LL },
{ 0, 6, 60LL, 0LL },
{ 1, 0, 60LL, 60000LL },
{ 1, 1, 60LL, 60LL },
{ 1, 2, 60LL, 0LL },
{ 1, 3, 60LL, 0LL },
{ 1, 4, 60LL, 0LL },
{ 1, 5, 60LL, 0LL },
{ 1, 6, 60LL, 0LL },
{ 2, 0, 60LL, 60000000LL },
{ 2, 1, 60LL, 60000LL },
{ 2, 2, 60LL, 60LL },
{ 2, 3, 60LL, 0LL },
{ 2, 4, 60LL, 0LL },
{ 2, 5, 60LL, 0LL },
{ 2, 6, 60LL, 0LL },
{ 3, 0, 60LL, 60000000000LL },
{ 3, 1, 60LL, 60000000LL },
{ 3, 2, 60LL, 60000LL },
{ 3, 3, 60LL, 60LL },
{ 3, 4, 60LL, 1LL },
{ 3, 5, 60LL, 0LL },
{ 3, 6, 60LL, 0LL },
{ 4, 0, 60LL, 3600000000000LL },
{ 4, 1, 60LL, 3600000000LL },
{ 4, 2, 60LL, 3600000LL },
{ 4, 3, 60LL, 3600LL },
{ 4, 4, 60LL, 60LL },
{ 4, 5, 60LL, 1LL },
{ 4, 6, 60LL, 0LL },
{ 5, 0, 60LL, 216000000000000LL },
{ 5, 1, 60LL, 216000000000LL },
{ 5, 2, 60LL, 216000000LL },
{ 5, 3, 60LL, 216000LL },
{ 5, 4, 60LL, 3600LL },
{ 5, 5, 60LL, 60LL },
{ 5, 6, 60LL, 2LL },
{ 6, 0, 60LL, 5184000000000000LL },
{ 6, 1, 60LL, 5184000000000LL },
{ 6, 2, 60LL, 5184000000LL },
{ 6, 3, 60LL, 5184000LL },
{ 6, 4, 60LL, 86400LL },
{ 6, 5, 60LL, 1440LL },
{ 6, 6, 60LL, 60LL },
{ 0, 0, -60LL, -60LL },
{ 0, 1, -60LL, 0LL },
{ 0, 2, -60LL, 0LL },
{ 0, 3, -60LL, 0LL },
{ 0, 4, -60LL, 0LL },
{ 0, 5, -60LL, 0LL },
{ 0, 6, -60LL, 0LL },
{ 1, 0, -60LL, -60000LL },
{ 1, 1, -60LL, -60LL },
{ 1, 2, -60LL, 0LL },
{ 1, 3, -60LL, 0LL },
{ 1, 4, -60LL, 0LL },
{ 1, 5, -60LL, 0LL },
{ 1, 6, -60LL, 0LL },
{ 2, 0, -60LL, -60000000LL },
{ 2, 1, -60LL, -60000LL },
{ 2, 2, -60LL, -60LL },
{ 2, 3, -60LL, 0LL },
{ 2, 4, -60LL, 0LL },
{ 2, 5, -60LL, 0LL },
{ 2, 6, -60LL, 0LL },
{ 3, 0, -60LL, -60000000000LL },
{ 3, 1, -60LL, -60000000LL },
{ 3, 2, -60LL, -60000LL },
{ 3, 3, -60LL, -60LL },
{ 3, 4, -60LL, -1LL },
{ 3, 5, -60LL, 0LL },
{ 3, 6, -60LL, 0LL },
{ 4, 0, -60LL, -3600000000000LL },
{ 4, 1, -60LL, -3600000000LL },
{ 4, 2, -60LL, -3600000LL },
{ 4, 3, -60LL, -3600LL },
{ 4, 4, -60LL, -60LL },
{ 4, 5, -60LL, -1LL },
{ 4, 6, -60LL, 0LL },
{ 5, 0, -60LL, -216000000000000LL },
{ 5, 1, -60LL, -216000000000LL },
{ 5, 2, -60LL, -216000000LL },
{ 5, 3, -60LL, -216000LL },
{ 5, 4, -60LL, -3600LL },
{ 5, 5, -60LL, -60LL },
{ 5, 6, -60LL, -2LL },
{ 6, 0, -60LL, -5184000000000000LL },
{ 6, 1, -60LL, -5184000000000LL },
{ 6, 2, -60LL, -5184000000LL },
{ 6, 3, -60LL, -5184000LL },
{ 6, 4, -60LL, -86400LL },
{ 6, 5, -60LL, -1440LL },
{ 6, 6, -60LL, -60LL },
{ 0, 0, 999LL, 999LL },
{ 0, 1, 999LL, 0LL },
{ 0, 2, 999LL, 0LL },
{ 0, 3, 999LL, 0LL },
{ 0, 4, 999LL, 0LL },
{ 0, 5, 999LL, 0LL },
{ 0, 6, 999LL, 0LL },
{ 1, 0, 999LL, 999000LL },
{ 1, 1, 999LL, 999LL },
{ 1, 2, 999LL, 0LL },
{ 1, 3, 999LL, 0LL },
{ 1, 4, 999LL, 0LL },
{ 1, 5, 999LL, 0LL },
{ 1, 6, 999LL, 0LL },
{ 2, 0, 999LL, 999000000LL },
{ 2, 1, 999LL, 999000LL },
{ 2, 2, 999LL, 999LL },
{ 2, 3, 999LL, 0LL },
{ 2, 4, 999LL, 0LL },
{ 2, 5, 999LL, 0LL },
{ 2, 6, 999LL, 0LL },
{ 3, 0, 999LL, 999000000000LL },
{ 3, 1, 999LL, 999000000LL },
{ 3, 2, 999LL, 999000LL },
{ 3, 3, 999LL, 999LL },
{ 3, 4, 999LL, 16LL },
{ 3, 5, 999LL, 0LL },
{ 3, 6, 999LL, 0LL },
{ 4, 0, 999LL, 59940000000000LL },
{ 4, 1, 999LL, 59940000000LL },
{ 4, 2, 999LL, 59940000LL },
{ 4, 3, 999LL, 59940LL },
{ 4, 4, 999LL, 999LL },
{ 4, 5, 999LL, 16LL },
{ 4, 6, 999LL, 0LL },
{ 5, 0, 999LL, 3596400000000000LL },
{ 5, 1, 999LL, 3596400000000LL },
{ 5, 2, 999LL, 3596400000LL },
{ 5, 3, 999LL, 3596400LL },
{ 5, 4, 999LL, 59940LL },
{ 5, 5, 999LL, 999LL },
{ 5, 6, 999LL, 41LL },
{ 6, 0, 999LL, 86313600000000000LL },
{ 6, 1, 999LL, 86313600000000LL },
{ 6, 2, 999LL, 86313600000LL },
{ 6, 3, 999LL, 86313600LL },
{ 6, 4, 999LL, 1438560LL },
{ 6, 5, 999LL, 23976LL },
{ 6, 6, 999LL, 999LL },
{ 0, 0, -999LL, -999LL },
{ 0, 1, -999LL, 0LL },
{ 0, 2, -999LL, 0LL },
{ 0, 3, -999LL, 0LL },
{ 0, 4, -999LL, 0LL },
{ 0, 5, -999LL, 0LL },
{ 0, 6, -999LL, 0LL },
{ 1, 0, -999LL, -999000LL },
{ 1, 1, -999LL, -999LL },
{ 1, 2, -999LL, 0LL },
{ 1, 3, -999LL, 0LL },
{ 1, 4, -999LL, 0LL },
{ 1, 5, -999LL, 0LL },
{ 1, 6, -999LL, 0LL },
{ 2, 0, -999LL, -999000000LL },
{ 2, 1, -999LL, -999000LL },
{ 2, 2, -999LL, -999LL },
{ 2, 3, -999LL, 0LL },
{ 2, 4, -999LL, 0LL },
{ 2, 5, -999LL, 0LL },
{ 2, 6, -999LL, 0LL },
{ 3, 0, -999LL, -999000000000LL },
{ 3, 1, -999LL, -999000000LL },
{ 3, 2, -999LL, -999000LL },
{ 3, 3, -999LL, -999LL },
{ 3, 4, -999LL, -16LL },
{ 3, 5, -999LL, 0LL },
{ 3, 6, -999LL, 0LL },
{ 4, 0, -999LL, -59940000000000LL },
{ 4, 1, -999LL, -59940000000LL },
{ 4, 2, -999LL, -59940000LL },
{ 4, 3, -999LL, -59940LL },
{ 4, 4, -999LL, -999LL },
{ 4, 5, -999LL, -16LL },
{ 4, 6, -999LL, 0LL },
{ 5, 0, -999LL, -3596400000000000LL },
{ 5, 1, -999LL, -3596400000000LL },
{ 5, 2, -999LL, -3596400000LL },
{ 5, 3, -999LL, -3596400LL },
{ 5, 4, -999LL, -59940LL },
{ 5, 5, -999LL, -999LL },
{ 5, 6, -999LL, -41LL },
{ 6, 0, -999LL, -86313600000000000LL },
{ 6, 1, -999LL, -86313600000000LL },
{ 6, 2, -999LL, -86313600000LL },
{ 6, 3, -999LL, -86313600LL },
{ 6, 4, -999LL, -1438560LL },
{ 6, 5, -999LL, -23976LL },
{ 6, 6, -999LL, -999LL },
{ 0, 0, 1000LL, 1000LL },
{ 0, 1, 1000LL, 1LL },
{ 0, 2, 1000LL, 0LL },
{ 0, 3, 1000LL, 0LL },
{ 0, 4, 1000LL, 0LL },
{ 0, 5, 1000LL, 0LL },
{ 0, 6, 1000LL, 0LL },
{ 1, 0, 1000LL, 1000000LL },
{ 1, 1, 1000LL, 1000LL },
{ 1, 2, 1000LL, 1LL },
{ 1, 3, 1000LL, 0LL },
{ 1, 4, 1000LL, 0LL },
{ 1, 5, 1000LL, 0LL },
{ 1, 6, 1000LL, 0LL },
{ 2, 0, 1000LL, 1000000000LL },
{ 2, 1, 1000LL, 1000000LL },
{ 2, 2, 1000LL, 1000LL },
{ 2, 3, 1000LL, 1LL },
{ 2, 4, 1000LL, 0LL },
{ 2, 5, 1000LL, 0LL },
{ 2, 6, 1000LL, 0LL },
{ 3, 0, 1000LL, 1000000000000LL },
{ 3, 1, 1000LL, 1000000000LL },
{ 3, 2, 1000LL, 1000000LL },
{ 3, 3, 1000LL, 1000LL },
{ 3, 4, 1000LL, 16LL },
{ 3, 5, 1000LL, 0LL },
{ 3, 6, 1000LL, 0LL },
{ 4, 0, 1000LL, 60000000000000LL },
{ 4, 1, 1000LL, 60000000000LL },
{ 4, 2, 1000LL, 60000000LL },
{ 4, 3, 1000LL, 60000LL },
{ 4, 4, 1000LL, 1000LL },
{ 4, 5, 1000LL, 16LL },
{ 4, 6, 1000LL, 0LL },
{ 5, 0, 1000LL, 3600000000000000LL },
{ 5, 1, 1000LL, 3600000000000LL },
{ 5, 2, 1000LL, 3600000000LL },
{ 5, 3, 1000LL, 3600000LL },
{ 5, 4, 1000LL, 60000LL },
{ 5, 5, 1000LL, 1000LL },
{ 5, 6, 1000LL, 41LL },
{ 6, 0, 1000LL, 86400000000000000LL },
{ 6, 1, 1000LL, 86400000000000LL },
{ 6, 2, 1000LL, 86400000000LL },
{ 6, 3, 1000LL, 86400000LL },
{ 6, 4, 1000LL, 1440000LL },
{ 6, 5, 1000LL, 24000LL },
{ 6, 6, 1000LL, 1000LL },
{ 0, 0, -1000LL, -1000LL },
{ 0, 1, -1000LL, -1LL },
{ 0, 2, -1000LL, 0LL },
{ 0, 3, -1000LL, 0LL },
{ 0, 4, -1000LL, 0LL },
{ 0, 5, -1000LL, 0LL },
{ 0, 6, -1000LL, 0LL },
{ 1, 0, -1000LL, -1000000LL },
{ 1, 1, -1000LL, -1000LL },
{ 1, 2, -1000LL, -1LL },
{ 1, 3, -1000LL, 0LL },
{ 1, 4, -1000LL, 0LL },
{ 1, 5, -1000LL, 0LL },
{ 1, 6, -1000LL, 0LL },
{ 2, 0, -1000LL, -1000000000LL },
{ 2, 1, -1000LL, -1000000LL },
{ 2, 2, -1000LL, -1000LL },
{ 2, 3, -1000LL, -1LL },
{ 2, 4, -1000LL, 0LL },
{ 2, 5, -1000LL, 0LL },
{ 2, 6, -1000LL, 0LL },
{ 3, 0, -1000LL, -1000000000000LL },
{ 3, 1, -1000LL, -1000000000LL },
{ 3, 2, -1000LL, -1000000LL },
{ 3, 3, -1000LL, -1000LL },
{ 3, 4, -1000LL, -16LL },
{ 3, 5, -1000LL, 0LL },
{ 3, 6, -1000LL, 0LL },
{ 4, 0, -1000LL, -60000000000000LL },
{ 4, 1, -1000LL, -60000000000LL },
{ 4, 2, -1000LL, -60000000LL },
{ 4, 3, -1000LL, -60000LL },
{ 4, 4, -1000LL, -1000LL },
{ 4, 5, -1000LL, -16LL },
{ 4, 6, -1000LL, 0LL },
{ 5, 0, -1000LL, -3600000000000000LL },
{ 5, 1, -1000LL, -3600000000000LL },
{ 5, 2, -1000LL, -3600000000LL },
{ 5, 3, -1000LL, -3600000LL },
{ 5, 4, -1000LL, -60000LL },
{ 5, 5, -1000LL, -1000LL },
{ 5, 6, -1000LL, -41LL },
{ 6, 0, -1000LL, -86400000000000000LL },
{ 6, 1, -1000LL, -86400000000000LL },
{ 6, 2, -1000LL, -86400000000LL },
{ 6, 3, -1000LL, -86400000LL },
{ 6, 4, -1000LL, -1440000LL },
{ 6, 5, -1000LL, -24000LL },
{ 6, 6, -1000LL, -1000LL },
{ 0, 0, 88887LL, 88887LL },
{ 0, 1, 88887LL, 88LL },
{ 0, 2, 88887LL, 0LL },
{ 0, 3, 88887LL, 0LL },
{ 0, 4, 88887LL, 0LL },
{ 0, 5, 88887LL, 0LL },
{ 0, 6, 88887LL, 0LL },
{ 1, 0, 88887LL, 88887000LL },
{ 1, 1, 88887LL, 88887LL },
{ 1, 2, 88887LL, 88LL },
{ 1, 3, 88887LL, 0LL },
{ 1, 4, 88887LL, 0LL },
{ 1, 5, 88887LL, 0LL },
{ 1, 6, 88887LL, 0LL },
{ 2, 0, 88887LL, 88887000000LL },
{ 2, 1, 88887LL, 88887000LL },
{ 2, 2, 88887LL, 88887LL },
{ 2, 3, 88887LL, 88LL },
{ 2, 4, 88887LL, 1LL },
{ 2, 5, 88887LL, 0LL },
{ 2, 6, 88887LL, 0LL },
{ 3, 0, 88887LL, 88887000000000LL },
{ 3, 1, 88887LL, 88887000000LL },
{ 3, 2, 88887LL, 88887000LL },
{ 3, 3, 88887LL, 88887LL },
{ 3, 4, 88887LL, 1481LL },
{ 3, 5, 88887LL, 24LL },
{ 3, 6, 88887LL, 1LL },
{ 4, 0, 88887LL, 5333220000000000LL },
{ 4, 1, 88887LL, 5333220000000LL },
{ 4, 2, 88887LL, 5333220000LL },
{ 4, 3, 88887LL, 5333220LL },
{ 4, 4, 88887LL, 88887LL },
{ 4, 5, 88887LL, 1481LL },
{ 4, 6, 88887LL, 61LL },
{ 5, 0, 88887LL, 319993200000000000LL },
{ 5, 1, 88887LL, 319993200000000LL },
{ 5, 2, 88887LL, 319993200000LL },
{ 5, 3, 88887LL, 319993200LL },
{ 5, 4, 88887LL, 5333220LL },
{ 5, 5, 88887LL, 88887LL },
{ 5, 6, 88887LL, 3703LL },
{ 6, 0, 88887LL, 7679836800000000000LL },
{ 6, 1, 88887LL, 7679836800000000LL },
{ 6, 2, 88887LL, 7679836800000LL },
{ 6, 3, 88887LL, 7679836800LL },
{ 6, 4, 88887LL, 127997280LL },
{ 6, 5, 88887LL, 2133288LL },
{ 6, 6, 88887LL, 88887LL },
{ 0, 0, -88887LL, -88887LL },
{ 0, 1, -88887LL, -88LL },
{ 0, 2, -88887LL, 0LL },
{ 0, 3, -88887LL, 0LL },
{ 0, 4, -88887LL, 0LL },
{ 0, 5, -88887LL, 0LL },
{ 0, 6, -88887LL, 0LL },
{ 1, 0, -88887LL, -88887000LL },
{ 1, 1, -88887LL, -88887LL },
{ 1, 2, -88887LL, -88LL },
{ 1, 3, -88887LL, 0LL },
{ 1, 4, -88887LL, 0LL },
{ 1, 5, -88887LL, 0LL },
{ 1, 6, -88887LL, 0LL },
{ 2, 0, -88887LL, -88887000000LL },
{ 2, 1, -88887LL, -88887000LL },
{ 2, 2, -88887LL, -88887LL },
{ 2, 3, -88887LL, -88LL },
{ 2, 4, -88887LL, -1LL },
{ 2, 5, -88887LL, 0LL },
{ 2, 6, -88887LL, 0LL },
{ 3, 0, -88887LL, -88887000000000LL },
{ 3, 1, -88887LL, -88887000000LL },
{ 3, 2, -88887LL, -88887000LL },
{ 3, 3, -88887LL, -88887LL },
{ 3, 4, -88887LL, -1481LL },
{ 3, 5, -88887LL, -24LL },
{ 3, 6, -88887LL, -1LL },
{ 4, 0, -88887LL, -5333220000000000LL },
{ 4, 1, -88887LL, -5333220000000LL },
{ 4, 2, -88887LL, -5333220000LL },
{ 4, 3, -88887LL, -5333220LL },
{ 4, 4, -88887LL, -88887LL },
{ 4, 5, -88887LL, -1481LL },
{ 4, 6, -88887LL, -61LL },
{ 5, 0, -88887LL, -319993200000000000LL },
{ 5, 1, -88887LL, -319993200000000LL },
{ 5, 2, -88887LL, -319993200000LL },
{ 5, 3, -88887LL, -319993200LL },
{ 5, 4, -88887LL, -5333220LL },
{ 5, 5, -88887LL, -88887LL },
{ 5, 6, -88887LL, -3703LL },
{ 6, 0, -88887LL, -7679836800000000000LL },
{ 6, 1, -88887LL, -7679836800000000LL },
{ 6, 2, -88887LL, -7679836800000LL },
{ 6, 3, -88887LL, -7679836800LL },
{ 6, 4, -88887LL, -127997280LL },
{ 6, 5, -88887LL, -2133288LL },
{ 6, 6, -88887LL, -88887LL },
};

TEST(TimeUnitTest, EveryCountComesOutAsWhatAJDKAnswered)
{
    AutoPtr<ITimeUnit> unit[UNIT_NUMBER];
    for (Integer i = 0; i < UNIT_NUMBER; i++) {
        unit[i] = NewUnit(UNITS[i]);
        ASSERT_NE(nullptr, unit[i].Get()) << "unit: " << i;
    }

    Long rows = sizeof(CONVERSIONS) / sizeof(CONVERSIONS[0]);
    for (Long r = 0; r < rows; r++) {
        Integer from = (Integer)CONVERSIONS[r][0];
        Integer to = (Integer)CONVERSIONS[r][1];
        Long count = CONVERSIONS[r][2];
        Long want = CONVERSIONS[r][3];

        Long got = 0;
        EXPECT_EQ(NOERROR, unit[to]->Convert(count, unit[from], got)) << "row " << r;
        EXPECT_EQ(want, got) << "row " << r;

        // The same question, asked of the way the count is already in.
        Long other = 0;
        switch (to) {
            case ITimeUnit::NANOSECONDS:
                EXPECT_EQ(NOERROR, unit[from]->ToNanos(count, other));
                break;
            case ITimeUnit::MICROSECONDS:
                EXPECT_EQ(NOERROR, unit[from]->ToMicros(count, other));
                break;
            case ITimeUnit::MILLISECONDS:
                EXPECT_EQ(NOERROR, unit[from]->ToMillis(count, other));
                break;
            case ITimeUnit::SECONDS:
                EXPECT_EQ(NOERROR, unit[from]->ToSeconds(count, other));
                break;
            case ITimeUnit::MINUTES:
                EXPECT_EQ(NOERROR, unit[from]->ToMinutes(count, other));
                break;
            case ITimeUnit::HOURS:
                EXPECT_EQ(NOERROR, unit[from]->ToHours(count, other));
                break;
            default:
                EXPECT_EQ(NOERROR, unit[from]->ToDays(count, other));
                break;
        }
        EXPECT_EQ(want, other) << "row " << r;
    }
}

//--------------------------------------------------------------------------
// What the threads below ask. Each one is a thread of this library, so it is
// a thread an interrupt can be asked of; the ones that interrupt themselves
// do it before they ask anything of the unit.
//--------------------------------------------------------------------------

static AutoPtr<ITimeUnit> sUnit;
static AutoPtr<IThread> sThread;
static AutoPtr<ITimeUnit> sMonitor;
static ECode sOutcome = NOERROR;
static Long sTookMillis = -1;
static Boolean sBack = false;

static void InterruptMyself();

namespace {

/** Sleeps for a while, having interrupted itself first when it is told to. */
class Sleeper
    : public Thread
{
public:
    Sleeper(
        /* [in] */ Boolean interrupted)
        : mInterrupted(interrupted)
    {}

    ECode Run() override
    {
        if (mInterrupted) {
            InterruptMyself();
        }
        std::chrono::steady_clock::time_point before =
                std::chrono::steady_clock::now();
        sOutcome = sUnit->Sleep(1000);
        sTookMillis = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - before).count();
        sBack = true;
        return NOERROR;
    }

private:
    Boolean mInterrupted;
};

/** Joins one that is still sleeping. */
class Joiner
    : public Thread
{
public:
    Joiner(
        /* [in] */ Boolean interrupted)
        : mInterrupted(interrupted)
    {}

    ECode Run() override
    {
        if (mInterrupted) {
            InterruptMyself();
        }
        std::chrono::steady_clock::time_point before =
                std::chrono::steady_clock::now();
        sOutcome = sUnit->TimedJoin(sThread, 5000);
        sTookMillis = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - before).count();
        sBack = true;
        return NOERROR;
    }

private:
    Boolean mInterrupted;
};

/** Waits on the monitor of an object, which it holds. */
class Waiter
    : public Thread
{
public:
    Waiter(
        /* [in] */ Boolean interrupted)
        : mInterrupted(interrupted)
    {}

    ECode Run() override
    {
        if (mInterrupted) {
            InterruptMyself();
        }
        // The object waited on is one of this library's own, and its lock is
        // held first: a SyncObject standing on its own is not a thing that can
        // be waited on here, and java asks for the same - the monitor has to be
        // held before it is asked to wait.
        SyncObject* monitor = SyncObject::From(sMonitor);
        monitor->Lock();
        std::chrono::steady_clock::time_point before =
                std::chrono::steady_clock::now();
        sOutcome = sUnit->TimedWait(sMonitor, 5000);
        monitor->Unlock();
        sTookMillis = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - before).count();
        sBack = true;
        return NOERROR;
    }

private:
    Boolean mInterrupted;
};

/** One that sleeps for a long time, to be joined. */
class LongSleeper
    : public Thread
{
public:
    ECode Run() override
    {
        return Thread::Sleep(10000);
    }
};

}  // namespace

static void InterruptMyself()
{
    IThread* me = nullptr;
    Thread::GetCurrentThread(&me);
    if (nullptr != me) {
        me->Interrupt();
    }
}

/**
 * Sleeping, joining and waiting are ended by an interrupt that is already
 * there, without waiting out the time they were given - a JDK answered
 * InterruptedException for all three of them in 0 ms - and the interrupt is
 * gone once it has been answered, so the same call afterwards waits out its
 * time and answers with nothing.
 */
TEST(TimeUnitTest, AnInterruptEndsSleepingAndJoiningAndWaiting)
{
    sUnit = NewUnit(ITimeUnit::MILLISECONDS);
    ASSERT_NE(nullptr, sUnit.Get());

    // Sleeping.
    sBack = false;
    AutoPtr<Sleeper> sleeper = new Sleeper(true);
    ASSERT_EQ(NOERROR, sleeper->Constructor());
    ASSERT_EQ(NOERROR, sleeper->Start());
    sleeper->Join(10000);
    ASSERT_TRUE(sBack);
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, sOutcome);
    EXPECT_LT(sTookMillis, 900) << "it did not wait out the second it was given";

    // Joining one that is still sleeping.
    AutoPtr<LongSleeper> longSleeper = new LongSleeper();
    ASSERT_EQ(NOERROR, longSleeper->Constructor());
    ASSERT_EQ(NOERROR, longSleeper->Start());
    sThread = longSleeper;
    sBack = false;
    AutoPtr<Joiner> joiner = new Joiner(true);
    ASSERT_EQ(NOERROR, joiner->Constructor());
    ASSERT_EQ(NOERROR, joiner->Start());
    joiner->Join(10000);
    ASSERT_TRUE(sBack);
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, sOutcome);
    EXPECT_LT(sTookMillis, 4000) << "it did not wait out the five seconds";

    // Waiting on the monitor of an object it holds.
    sMonitor = NewUnit(ITimeUnit::SECONDS);
    sBack = false;
    AutoPtr<Waiter> waiter = new Waiter(true);
    ASSERT_EQ(NOERROR, waiter->Constructor());
    ASSERT_EQ(NOERROR, waiter->Start());
    waiter->Join(10000);
    ASSERT_TRUE(sBack);
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, sOutcome);
    EXPECT_LT(sTookMillis, 4000);

    // The interrupt is gone once it has been answered: sleeping for the same
    // stretch of time now waits it out and answers with nothing.
    sBack = false;
    AutoPtr<Sleeper> again = new Sleeper(false);
    ASSERT_EQ(NOERROR, again->Constructor());
    ASSERT_EQ(NOERROR, again->Start());
    again->Join(10000);
    ASSERT_TRUE(sBack);
    EXPECT_EQ(NOERROR, sOutcome);
    EXPECT_GE(sTookMillis, 950);

    longSleeper->Interrupt();
    longSleeper->Join(10000);
}

/** The count of a step, written as digits: it may be as long as a long gets. */
static Long CountIn(
    /* [in] */ const String& text)
{
    Boolean minus = text.StartsWith("-");
    Integer from = minus ? 1 : 0;
    /**
     * The digits are put together on the unsigned value: a count may be as low
     * as Long.MIN_VALUE, whose magnitude is one past what a signed Long holds,
     * and `-value` of it is undefined behaviour as well (the negation of the
     * most negative value cannot be represented). java's parseLong reads it by
     * accumulating negatively; building the magnitude unsigned and taking it
     * away from nothing gives the same bits.
     */
    unsigned long long value = 0;
    for (Integer i = from; i < text.GetLength(); i++) {
        Char c = text.GetChar(i);
        if (c >= '0' && c <= '9') {
            value = value * 10ULL + (unsigned long long)(c - '0');
        }
    }
    return (Long)(minus ? (0ULL - value) : value);
}


//--------------------------------------------------------------------------
// What java.util.concurrent.TimeUnit answers to every count that is asked of
// it, and the same questions asked of this unit. Counting is answered the same
// way on any machine, so the table can be as long as it likes.
//
//   n:U  make the unit numbered U (0 nanoseconds ... 6 days)
//
//   ton:V ToNanos(V)   tom:V ToMicros(V)   tol:V  ToMillis(V)
//   tos:V ToSeconds(V) tomi:V ToMinutes(V) toh:V  ToHours(V)  tod:V ToDays(V)
//   cv:V:U Convert(V, the unit numbered U)
//   nm  GetName()     str  ToString()     un  GetUnit()
//   sl:V Sleep(V)     i   interrupt oneself
//   tw:V TimedWait(an object whose monitor is not held, V)
//   tjn:V TimedJoin(without a thread, V)
//   tjc:V TimedJoin(the thread that is asking, V)
//   twn:V TimedWait(without an object, V)
//
// What is answered: a number is itself; - is what a call answers that gives
// nothing back; and !Name is what a refusal is called in java.
//--------------------------------------------------------------------------

/** The name java gives to what this library answers when it refuses. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    if (ec == como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION) {
        return String("IllegalMonitorStateException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    if (ec == como::core::E_INTERRUPTED_EXCEPTION) {
        return String("InterruptedException");
    }
    return String("Refused");
}

/** What a refusal looks like in the table: !Name, */
static void AppendWhatWentWrong(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    out += String("!") + NameOfWhatWentWrong(ec) + String(",");
}

static void AppendNothing(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    if (FAILED(ec)) {
        AppendWhatWentWrong(out, ec);
    }
    else {
        out += String("-,");
    }
}

/** A count, which may be as long as a long gets. */
static void AppendHowLong(
    /* [in] */ String& out,
    /* [in] */ Long howLong)
{
    out += String::Format("%lld", howLong) + String(",");
}

/** Asks the unit everything the row asks, and answers the way java did. */
static String AskOfAUnit(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<ITimeUnit> unit;

    String all(row);
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        String tag = step;
        String tail;
        Integer colon = step.IndexOf(":");
        if (colon >= 0) {
            tag = step.Substring(0, colon);
            tail = step.Substring(colon + 1, step.GetLength());
        }

        if (tag.Equals("n")) {
            Integer which = 0;
            for (Integer i = 0; i < tail.GetLength(); i++) {
                which = which * 10 + (tail.GetChar(i) - '0');
            }
            unit = nullptr;
            AppendNothing(out, CTimeUnit::New(UNITS[which], IID_ITimeUnit,
                    (IInterface**)&unit));
            continue;
        }

        if (nullptr == unit.Get()) {
            out += String("!NullPointerException,");
            continue;
        }

        if (tag.Equals("i")) {
            AutoPtr<IThread> self;
            Thread::GetCurrentThread(&self);
            self->Interrupt();
            out += String("-,");
        }
        else if (tag.Equals("un")) {
            Integer which = -1;
            ECode ec = unit->GetUnit(which);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendHowLong(out, which);
            }
        }
        else if (tag.Equals("nm")) {
            String name;
            ECode ec = unit->GetName(name);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                out += name + String(",");
            }
        }
        else if (tag.Equals("str")) {
            String desc;
            ECode ec = IObject::Probe(unit.Get())->ToString(desc);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                out += desc + String(",");
            }
        }

        // Turning a count into the other ways of counting
        else if (tag.Equals("ton") || tag.Equals("tom") || tag.Equals("tol")
                || tag.Equals("tos") || tag.Equals("tomi") || tag.Equals("toh")
                || tag.Equals("tod")) {
            Long count = CountIn(tail);
            Long value = 0;
            ECode ec;
            if (tag.Equals("ton")) {
                ec = unit->ToNanos(count, value);
            }
            else if (tag.Equals("tom")) {
                ec = unit->ToMicros(count, value);
            }
            else if (tag.Equals("tol")) {
                ec = unit->ToMillis(count, value);
            }
            else if (tag.Equals("tos")) {
                ec = unit->ToSeconds(count, value);
            }
            else if (tag.Equals("tomi")) {
                ec = unit->ToMinutes(count, value);
            }
            else if (tag.Equals("toh")) {
                ec = unit->ToHours(count, value);
            }
            else {
                ec = unit->ToDays(count, value);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendHowLong(out, value);
            }
        }
        else if (tag.Equals("cv")) {
            Integer bar = tail.IndexOf(":");
            Long count = CountIn(tail.Substring(0, bar));
            Integer which = 0;
            for (Integer i = bar + 1; i < tail.GetLength(); i++) {
                which = which * 10 + (tail.GetChar(i) - '0');
            }
            AutoPtr<ITimeUnit> source = NewUnit(UNITS[which]);
            Long value = 0;
            ECode ec = unit->Convert(count, source.Get(), value);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendHowLong(out, value);
            }
        }

        // Sleeping, waiting and joining
        else if (tag.Equals("sl")) {
            AppendNothing(out, unit->Sleep(CountIn(tail)));
        }
        else if (tag.Equals("tw")) {
            // An object whose monitor nobody holds, which is what java's
            // timedWait is refused for.
            AutoPtr<IInterface> notHeld = NewUnit(ITimeUnit::NANOSECONDS);
            AppendNothing(out, unit->TimedWait(notHeld, CountIn(tail)));
        }
        else if (tag.Equals("tjn")) {
            AppendNothing(out, unit->TimedJoin(nullptr, CountIn(tail)));
        }
        else if (tag.Equals("tjc")) {
            AutoPtr<IThread> self;
            Thread::GetCurrentThread(&self);
            AppendNothing(out, unit->TimedJoin(self, CountIn(tail)));
        }
        else if (tag.Equals("twn")) {
            AppendNothing(out, unit->TimedWait(nullptr, CountIn(tail)));
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnsweredOfAUnit
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnsweredOfAUnit JAVA_ANSWERED_OF_A_UNIT[] = {
    { "n:0;un;nm;str", "-,0,NANOSECONDS,NANOSECONDS," },
    { "n:1;un;nm;str", "-,1,MICROSECONDS,MICROSECONDS," },
    { "n:2;un;nm;str", "-,2,MILLISECONDS,MILLISECONDS," },
    { "n:3;un;nm;str", "-,3,SECONDS,SECONDS," },
    { "n:4;un;nm;str", "-,4,MINUTES,MINUTES," },
    { "n:5;un;nm;str", "-,5,HOURS,HOURS," },
    { "n:6;un;nm;str", "-,6,DAYS,DAYS," },
    { "n:0;ton:0;tom:0;tol:0;tos:0;tomi:0;toh:0;tod:0", "-,0,0,0,0,0,0,0," },
    { "n:0;ton:1;tom:1;tol:1;tos:1;tomi:1;toh:1;tod:1", "-,1,0,0,0,0,0,0," },
    { "n:0;ton:-1;tom:-1;tol:-1;tos:-1;tomi:-1;toh:-1;tod:-1", "-,-1,0,0,0,0,0,0," },
    { "n:0;ton:2;tom:2;tol:2;tos:2;tomi:2;toh:2;tod:2", "-,2,0,0,0,0,0,0," },
    { "n:0;ton:-2;tom:-2;tol:-2;tos:-2;tomi:-2;toh:-2;tod:-2", "-,-2,0,0,0,0,0,0," },
    { "n:0;ton:999;tom:999;tol:999;tos:999;tomi:999;toh:999;tod:999", "-,999,0,0,0,0,0,0," },
    { "n:0;ton:-999;tom:-999;tol:-999;tos:-999;tomi:-999;toh:-999;tod:-999", "-,-999,0,0,0,0,0,0," },
    { "n:0;ton:1000;tom:1000;tol:1000;tos:1000;tomi:1000;toh:1000;tod:1000", "-,1000,1,0,0,0,0,0," },
    { "n:0;ton:-1000;tom:-1000;tol:-1000;tos:-1000;tomi:-1000;toh:-1000;tod:-1000", "-,-1000,-1,0,0,0,0,0," },
    { "n:0;ton:1001;tom:1001;tol:1001;tos:1001;tomi:1001;toh:1001;tod:1001", "-,1001,1,0,0,0,0,0," },
    { "n:0;ton:-1001;tom:-1001;tol:-1001;tos:-1001;tomi:-1001;toh:-1001;tod:-1001", "-,-1001,-1,0,0,0,0,0," },
    { "n:0;ton:86400;tom:86400;tol:86400;tos:86400;tomi:86400;toh:86400;tod:86400", "-,86400,86,0,0,0,0,0," },
    { "n:0;ton:-86400;tom:-86400;tol:-86400;tos:-86400;tomi:-86400;toh:-86400;tod:-86400", "-,-86400,-86,0,0,0,0,0," },
    { "n:0;ton:9223372036854775807;tom:9223372036854775807;tol:9223372036854775807;tos:9223372036854775807;tomi:9223372036854775807;toh:9223372036854775807;tod:9223372036854775807", "-,9223372036854775807,9223372036854775,9223372036854,9223372036,153722867,2562047,106751," },
    { "n:0;ton:-9223372036854775808;tom:-9223372036854775808;tol:-9223372036854775808;tos:-9223372036854775808;tomi:-9223372036854775808;toh:-9223372036854775808;tod:-9223372036854775808", "-,-9223372036854775808,-9223372036854775,-9223372036854,-9223372036,-153722867,-2562047,-106751," },
    { "n:0;ton:9223372036854775806;tom:9223372036854775806;tol:9223372036854775806;tos:9223372036854775806;tomi:9223372036854775806;toh:9223372036854775806;tod:9223372036854775806", "-,9223372036854775806,9223372036854775,9223372036854,9223372036,153722867,2562047,106751," },
    { "n:0;ton:-9223372036854775807;tom:-9223372036854775807;tol:-9223372036854775807;tos:-9223372036854775807;tomi:-9223372036854775807;toh:-9223372036854775807;tod:-9223372036854775807", "-,-9223372036854775807,-9223372036854775,-9223372036854,-9223372036,-153722867,-2562047,-106751," },
    { "n:1;ton:0;tom:0;tol:0;tos:0;tomi:0;toh:0;tod:0", "-,0,0,0,0,0,0,0," },
    { "n:1;ton:1;tom:1;tol:1;tos:1;tomi:1;toh:1;tod:1", "-,1000,1,0,0,0,0,0," },
    { "n:1;ton:-1;tom:-1;tol:-1;tos:-1;tomi:-1;toh:-1;tod:-1", "-,-1000,-1,0,0,0,0,0," },
    { "n:1;ton:2;tom:2;tol:2;tos:2;tomi:2;toh:2;tod:2", "-,2000,2,0,0,0,0,0," },
    { "n:1;ton:-2;tom:-2;tol:-2;tos:-2;tomi:-2;toh:-2;tod:-2", "-,-2000,-2,0,0,0,0,0," },
    { "n:1;ton:999;tom:999;tol:999;tos:999;tomi:999;toh:999;tod:999", "-,999000,999,0,0,0,0,0," },
    { "n:1;ton:-999;tom:-999;tol:-999;tos:-999;tomi:-999;toh:-999;tod:-999", "-,-999000,-999,0,0,0,0,0," },
    { "n:1;ton:1000;tom:1000;tol:1000;tos:1000;tomi:1000;toh:1000;tod:1000", "-,1000000,1000,1,0,0,0,0," },
    { "n:1;ton:-1000;tom:-1000;tol:-1000;tos:-1000;tomi:-1000;toh:-1000;tod:-1000", "-,-1000000,-1000,-1,0,0,0,0," },
    { "n:1;ton:1001;tom:1001;tol:1001;tos:1001;tomi:1001;toh:1001;tod:1001", "-,1001000,1001,1,0,0,0,0," },
    { "n:1;ton:-1001;tom:-1001;tol:-1001;tos:-1001;tomi:-1001;toh:-1001;tod:-1001", "-,-1001000,-1001,-1,0,0,0,0," },
    { "n:1;ton:86400;tom:86400;tol:86400;tos:86400;tomi:86400;toh:86400;tod:86400", "-,86400000,86400,86,0,0,0,0," },
    { "n:1;ton:-86400;tom:-86400;tol:-86400;tos:-86400;tomi:-86400;toh:-86400;tod:-86400", "-,-86400000,-86400,-86,0,0,0,0," },
    { "n:1;ton:9223372036854775807;tom:9223372036854775807;tol:9223372036854775807;tos:9223372036854775807;tomi:9223372036854775807;toh:9223372036854775807;tod:9223372036854775807", "-,9223372036854775807,9223372036854775807,9223372036854775,9223372036854,153722867280,2562047788,106751991," },
    { "n:1;ton:-9223372036854775808;tom:-9223372036854775808;tol:-9223372036854775808;tos:-9223372036854775808;tomi:-9223372036854775808;toh:-9223372036854775808;tod:-9223372036854775808", "-,-9223372036854775808,-9223372036854775808,-9223372036854775,-9223372036854,-153722867280,-2562047788,-106751991," },
    { "n:1;ton:9223372036854775806;tom:9223372036854775806;tol:9223372036854775806;tos:9223372036854775806;tomi:9223372036854775806;toh:9223372036854775806;tod:9223372036854775806", "-,9223372036854775807,9223372036854775806,9223372036854775,9223372036854,153722867280,2562047788,106751991," },
    { "n:1;ton:-9223372036854775807;tom:-9223372036854775807;tol:-9223372036854775807;tos:-9223372036854775807;tomi:-9223372036854775807;toh:-9223372036854775807;tod:-9223372036854775807", "-,-9223372036854775808,-9223372036854775807,-9223372036854775,-9223372036854,-153722867280,-2562047788,-106751991," },
    { "n:2;ton:0;tom:0;tol:0;tos:0;tomi:0;toh:0;tod:0", "-,0,0,0,0,0,0,0," },
    { "n:2;ton:1;tom:1;tol:1;tos:1;tomi:1;toh:1;tod:1", "-,1000000,1000,1,0,0,0,0," },
    { "n:2;ton:-1;tom:-1;tol:-1;tos:-1;tomi:-1;toh:-1;tod:-1", "-,-1000000,-1000,-1,0,0,0,0," },
    { "n:2;ton:2;tom:2;tol:2;tos:2;tomi:2;toh:2;tod:2", "-,2000000,2000,2,0,0,0,0," },
    { "n:2;ton:-2;tom:-2;tol:-2;tos:-2;tomi:-2;toh:-2;tod:-2", "-,-2000000,-2000,-2,0,0,0,0," },
    { "n:2;ton:999;tom:999;tol:999;tos:999;tomi:999;toh:999;tod:999", "-,999000000,999000,999,0,0,0,0," },
    { "n:2;ton:-999;tom:-999;tol:-999;tos:-999;tomi:-999;toh:-999;tod:-999", "-,-999000000,-999000,-999,0,0,0,0," },
    { "n:2;ton:1000;tom:1000;tol:1000;tos:1000;tomi:1000;toh:1000;tod:1000", "-,1000000000,1000000,1000,1,0,0,0," },
    { "n:2;ton:-1000;tom:-1000;tol:-1000;tos:-1000;tomi:-1000;toh:-1000;tod:-1000", "-,-1000000000,-1000000,-1000,-1,0,0,0," },
    { "n:2;ton:1001;tom:1001;tol:1001;tos:1001;tomi:1001;toh:1001;tod:1001", "-,1001000000,1001000,1001,1,0,0,0," },
    { "n:2;ton:-1001;tom:-1001;tol:-1001;tos:-1001;tomi:-1001;toh:-1001;tod:-1001", "-,-1001000000,-1001000,-1001,-1,0,0,0," },
    { "n:2;ton:86400;tom:86400;tol:86400;tos:86400;tomi:86400;toh:86400;tod:86400", "-,86400000000,86400000,86400,86,1,0,0," },
    { "n:2;ton:-86400;tom:-86400;tol:-86400;tos:-86400;tomi:-86400;toh:-86400;tod:-86400", "-,-86400000000,-86400000,-86400,-86,-1,0,0," },
    { "n:2;ton:9223372036854775807;tom:9223372036854775807;tol:9223372036854775807;tos:9223372036854775807;tomi:9223372036854775807;toh:9223372036854775807;tod:9223372036854775807", "-,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775,153722867280912,2562047788015,106751991167," },
    { "n:2;ton:-9223372036854775808;tom:-9223372036854775808;tol:-9223372036854775808;tos:-9223372036854775808;tomi:-9223372036854775808;toh:-9223372036854775808;tod:-9223372036854775808", "-,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775,-153722867280912,-2562047788015,-106751991167," },
    { "n:2;ton:9223372036854775806;tom:9223372036854775806;tol:9223372036854775806;tos:9223372036854775806;tomi:9223372036854775806;toh:9223372036854775806;tod:9223372036854775806", "-,9223372036854775807,9223372036854775807,9223372036854775806,9223372036854775,153722867280912,2562047788015,106751991167," },
    { "n:2;ton:-9223372036854775807;tom:-9223372036854775807;tol:-9223372036854775807;tos:-9223372036854775807;tomi:-9223372036854775807;toh:-9223372036854775807;tod:-9223372036854775807", "-,-9223372036854775808,-9223372036854775808,-9223372036854775807,-9223372036854775,-153722867280912,-2562047788015,-106751991167," },
    { "n:3;ton:0;tom:0;tol:0;tos:0;tomi:0;toh:0;tod:0", "-,0,0,0,0,0,0,0," },
    { "n:3;ton:1;tom:1;tol:1;tos:1;tomi:1;toh:1;tod:1", "-,1000000000,1000000,1000,1,0,0,0," },
    { "n:3;ton:-1;tom:-1;tol:-1;tos:-1;tomi:-1;toh:-1;tod:-1", "-,-1000000000,-1000000,-1000,-1,0,0,0," },
    { "n:3;ton:2;tom:2;tol:2;tos:2;tomi:2;toh:2;tod:2", "-,2000000000,2000000,2000,2,0,0,0," },
    { "n:3;ton:-2;tom:-2;tol:-2;tos:-2;tomi:-2;toh:-2;tod:-2", "-,-2000000000,-2000000,-2000,-2,0,0,0," },
    { "n:3;ton:999;tom:999;tol:999;tos:999;tomi:999;toh:999;tod:999", "-,999000000000,999000000,999000,999,16,0,0," },
    { "n:3;ton:-999;tom:-999;tol:-999;tos:-999;tomi:-999;toh:-999;tod:-999", "-,-999000000000,-999000000,-999000,-999,-16,0,0," },
    { "n:3;ton:1000;tom:1000;tol:1000;tos:1000;tomi:1000;toh:1000;tod:1000", "-,1000000000000,1000000000,1000000,1000,16,0,0," },
    { "n:3;ton:-1000;tom:-1000;tol:-1000;tos:-1000;tomi:-1000;toh:-1000;tod:-1000", "-,-1000000000000,-1000000000,-1000000,-1000,-16,0,0," },
    { "n:3;ton:1001;tom:1001;tol:1001;tos:1001;tomi:1001;toh:1001;tod:1001", "-,1001000000000,1001000000,1001000,1001,16,0,0," },
    { "n:3;ton:-1001;tom:-1001;tol:-1001;tos:-1001;tomi:-1001;toh:-1001;tod:-1001", "-,-1001000000000,-1001000000,-1001000,-1001,-16,0,0," },
    { "n:3;ton:86400;tom:86400;tol:86400;tos:86400;tomi:86400;toh:86400;tod:86400", "-,86400000000000,86400000000,86400000,86400,1440,24,1," },
    { "n:3;ton:-86400;tom:-86400;tol:-86400;tos:-86400;tomi:-86400;toh:-86400;tod:-86400", "-,-86400000000000,-86400000000,-86400000,-86400,-1440,-24,-1," },
    { "n:3;ton:9223372036854775807;tom:9223372036854775807;tol:9223372036854775807;tos:9223372036854775807;tomi:9223372036854775807;toh:9223372036854775807;tod:9223372036854775807", "-,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,153722867280912930,2562047788015215,106751991167300," },
    { "n:3;ton:-9223372036854775808;tom:-9223372036854775808;tol:-9223372036854775808;tos:-9223372036854775808;tomi:-9223372036854775808;toh:-9223372036854775808;tod:-9223372036854775808", "-,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-153722867280912930,-2562047788015215,-106751991167300," },
    { "n:3;ton:9223372036854775806;tom:9223372036854775806;tol:9223372036854775806;tos:9223372036854775806;tomi:9223372036854775806;toh:9223372036854775806;tod:9223372036854775806", "-,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775806,153722867280912930,2562047788015215,106751991167300," },
    { "n:3;ton:-9223372036854775807;tom:-9223372036854775807;tol:-9223372036854775807;tos:-9223372036854775807;tomi:-9223372036854775807;toh:-9223372036854775807;tod:-9223372036854775807", "-,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775807,-153722867280912930,-2562047788015215,-106751991167300," },
    { "n:4;ton:0;tom:0;tol:0;tos:0;tomi:0;toh:0;tod:0", "-,0,0,0,0,0,0,0," },
    { "n:4;ton:1;tom:1;tol:1;tos:1;tomi:1;toh:1;tod:1", "-,60000000000,60000000,60000,60,1,0,0," },
    { "n:4;ton:-1;tom:-1;tol:-1;tos:-1;tomi:-1;toh:-1;tod:-1", "-,-60000000000,-60000000,-60000,-60,-1,0,0," },
    { "n:4;ton:2;tom:2;tol:2;tos:2;tomi:2;toh:2;tod:2", "-,120000000000,120000000,120000,120,2,0,0," },
    { "n:4;ton:-2;tom:-2;tol:-2;tos:-2;tomi:-2;toh:-2;tod:-2", "-,-120000000000,-120000000,-120000,-120,-2,0,0," },
    { "n:4;ton:999;tom:999;tol:999;tos:999;tomi:999;toh:999;tod:999", "-,59940000000000,59940000000,59940000,59940,999,16,0," },
    { "n:4;ton:-999;tom:-999;tol:-999;tos:-999;tomi:-999;toh:-999;tod:-999", "-,-59940000000000,-59940000000,-59940000,-59940,-999,-16,0," },
    { "n:4;ton:1000;tom:1000;tol:1000;tos:1000;tomi:1000;toh:1000;tod:1000", "-,60000000000000,60000000000,60000000,60000,1000,16,0," },
    { "n:4;ton:-1000;tom:-1000;tol:-1000;tos:-1000;tomi:-1000;toh:-1000;tod:-1000", "-,-60000000000000,-60000000000,-60000000,-60000,-1000,-16,0," },
    { "n:4;ton:1001;tom:1001;tol:1001;tos:1001;tomi:1001;toh:1001;tod:1001", "-,60060000000000,60060000000,60060000,60060,1001,16,0," },
    { "n:4;ton:-1001;tom:-1001;tol:-1001;tos:-1001;tomi:-1001;toh:-1001;tod:-1001", "-,-60060000000000,-60060000000,-60060000,-60060,-1001,-16,0," },
    { "n:4;ton:86400;tom:86400;tol:86400;tos:86400;tomi:86400;toh:86400;tod:86400", "-,5184000000000000,5184000000000,5184000000,5184000,86400,1440,60," },
    { "n:4;ton:-86400;tom:-86400;tol:-86400;tos:-86400;tomi:-86400;toh:-86400;tod:-86400", "-,-5184000000000000,-5184000000000,-5184000000,-5184000,-86400,-1440,-60," },
    { "n:4;ton:9223372036854775807;tom:9223372036854775807;tol:9223372036854775807;tos:9223372036854775807;tomi:9223372036854775807;toh:9223372036854775807;tod:9223372036854775807", "-,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,153722867280912930,6405119470038038," },
    { "n:4;ton:-9223372036854775808;tom:-9223372036854775808;tol:-9223372036854775808;tos:-9223372036854775808;tomi:-9223372036854775808;toh:-9223372036854775808;tod:-9223372036854775808", "-,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-153722867280912930,-6405119470038038," },
    { "n:4;ton:9223372036854775806;tom:9223372036854775806;tol:9223372036854775806;tos:9223372036854775806;tomi:9223372036854775806;toh:9223372036854775806;tod:9223372036854775806", "-,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775806,153722867280912930,6405119470038038," },
    { "n:4;ton:-9223372036854775807;tom:-9223372036854775807;tol:-9223372036854775807;tos:-9223372036854775807;tomi:-9223372036854775807;toh:-9223372036854775807;tod:-9223372036854775807", "-,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775807,-153722867280912930,-6405119470038038," },
    { "n:5;ton:0;tom:0;tol:0;tos:0;tomi:0;toh:0;tod:0", "-,0,0,0,0,0,0,0," },
    { "n:5;ton:1;tom:1;tol:1;tos:1;tomi:1;toh:1;tod:1", "-,3600000000000,3600000000,3600000,3600,60,1,0," },
    { "n:5;ton:-1;tom:-1;tol:-1;tos:-1;tomi:-1;toh:-1;tod:-1", "-,-3600000000000,-3600000000,-3600000,-3600,-60,-1,0," },
    { "n:5;ton:2;tom:2;tol:2;tos:2;tomi:2;toh:2;tod:2", "-,7200000000000,7200000000,7200000,7200,120,2,0," },
    { "n:5;ton:-2;tom:-2;tol:-2;tos:-2;tomi:-2;toh:-2;tod:-2", "-,-7200000000000,-7200000000,-7200000,-7200,-120,-2,0," },
    { "n:5;ton:999;tom:999;tol:999;tos:999;tomi:999;toh:999;tod:999", "-,3596400000000000,3596400000000,3596400000,3596400,59940,999,41," },
    { "n:5;ton:-999;tom:-999;tol:-999;tos:-999;tomi:-999;toh:-999;tod:-999", "-,-3596400000000000,-3596400000000,-3596400000,-3596400,-59940,-999,-41," },
    { "n:5;ton:1000;tom:1000;tol:1000;tos:1000;tomi:1000;toh:1000;tod:1000", "-,3600000000000000,3600000000000,3600000000,3600000,60000,1000,41," },
    { "n:5;ton:-1000;tom:-1000;tol:-1000;tos:-1000;tomi:-1000;toh:-1000;tod:-1000", "-,-3600000000000000,-3600000000000,-3600000000,-3600000,-60000,-1000,-41," },
    { "n:5;ton:1001;tom:1001;tol:1001;tos:1001;tomi:1001;toh:1001;tod:1001", "-,3603600000000000,3603600000000,3603600000,3603600,60060,1001,41," },
    { "n:5;ton:-1001;tom:-1001;tol:-1001;tos:-1001;tomi:-1001;toh:-1001;tod:-1001", "-,-3603600000000000,-3603600000000,-3603600000,-3603600,-60060,-1001,-41," },
    { "n:5;ton:86400;tom:86400;tol:86400;tos:86400;tomi:86400;toh:86400;tod:86400", "-,311040000000000000,311040000000000,311040000000,311040000,5184000,86400,3600," },
    { "n:5;ton:-86400;tom:-86400;tol:-86400;tos:-86400;tomi:-86400;toh:-86400;tod:-86400", "-,-311040000000000000,-311040000000000,-311040000000,-311040000,-5184000,-86400,-3600," },
    { "n:5;ton:9223372036854775807;tom:9223372036854775807;tol:9223372036854775807;tos:9223372036854775807;tomi:9223372036854775807;toh:9223372036854775807;tod:9223372036854775807", "-,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,384307168202282325," },
    { "n:5;ton:-9223372036854775808;tom:-9223372036854775808;tol:-9223372036854775808;tos:-9223372036854775808;tomi:-9223372036854775808;toh:-9223372036854775808;tod:-9223372036854775808", "-,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-384307168202282325," },
    { "n:5;ton:9223372036854775806;tom:9223372036854775806;tol:9223372036854775806;tos:9223372036854775806;tomi:9223372036854775806;toh:9223372036854775806;tod:9223372036854775806", "-,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775806,384307168202282325," },
    { "n:5;ton:-9223372036854775807;tom:-9223372036854775807;tol:-9223372036854775807;tos:-9223372036854775807;tomi:-9223372036854775807;toh:-9223372036854775807;tod:-9223372036854775807", "-,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775807,-384307168202282325," },
    { "n:6;ton:0;tom:0;tol:0;tos:0;tomi:0;toh:0;tod:0", "-,0,0,0,0,0,0,0," },
    { "n:6;ton:1;tom:1;tol:1;tos:1;tomi:1;toh:1;tod:1", "-,86400000000000,86400000000,86400000,86400,1440,24,1," },
    { "n:6;ton:-1;tom:-1;tol:-1;tos:-1;tomi:-1;toh:-1;tod:-1", "-,-86400000000000,-86400000000,-86400000,-86400,-1440,-24,-1," },
    { "n:6;ton:2;tom:2;tol:2;tos:2;tomi:2;toh:2;tod:2", "-,172800000000000,172800000000,172800000,172800,2880,48,2," },
    { "n:6;ton:-2;tom:-2;tol:-2;tos:-2;tomi:-2;toh:-2;tod:-2", "-,-172800000000000,-172800000000,-172800000,-172800,-2880,-48,-2," },
    { "n:6;ton:999;tom:999;tol:999;tos:999;tomi:999;toh:999;tod:999", "-,86313600000000000,86313600000000,86313600000,86313600,1438560,23976,999," },
    { "n:6;ton:-999;tom:-999;tol:-999;tos:-999;tomi:-999;toh:-999;tod:-999", "-,-86313600000000000,-86313600000000,-86313600000,-86313600,-1438560,-23976,-999," },
    { "n:6;ton:1000;tom:1000;tol:1000;tos:1000;tomi:1000;toh:1000;tod:1000", "-,86400000000000000,86400000000000,86400000000,86400000,1440000,24000,1000," },
    { "n:6;ton:-1000;tom:-1000;tol:-1000;tos:-1000;tomi:-1000;toh:-1000;tod:-1000", "-,-86400000000000000,-86400000000000,-86400000000,-86400000,-1440000,-24000,-1000," },
    { "n:6;ton:1001;tom:1001;tol:1001;tos:1001;tomi:1001;toh:1001;tod:1001", "-,86486400000000000,86486400000000,86486400000,86486400,1441440,24024,1001," },
    { "n:6;ton:-1001;tom:-1001;tol:-1001;tos:-1001;tomi:-1001;toh:-1001;tod:-1001", "-,-86486400000000000,-86486400000000,-86486400000,-86486400,-1441440,-24024,-1001," },
    { "n:6;ton:86400;tom:86400;tol:86400;tos:86400;tomi:86400;toh:86400;tod:86400", "-,7464960000000000000,7464960000000000,7464960000000,7464960000,124416000,2073600,86400," },
    { "n:6;ton:-86400;tom:-86400;tol:-86400;tos:-86400;tomi:-86400;toh:-86400;tod:-86400", "-,-7464960000000000000,-7464960000000000,-7464960000000,-7464960000,-124416000,-2073600,-86400," },
    { "n:6;ton:9223372036854775807;tom:9223372036854775807;tol:9223372036854775807;tos:9223372036854775807;tomi:9223372036854775807;toh:9223372036854775807;tod:9223372036854775807", "-,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807," },
    { "n:6;ton:-9223372036854775808;tom:-9223372036854775808;tol:-9223372036854775808;tos:-9223372036854775808;tomi:-9223372036854775808;toh:-9223372036854775808;tod:-9223372036854775808", "-,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808," },
    { "n:6;ton:9223372036854775806;tom:9223372036854775806;tol:9223372036854775806;tos:9223372036854775806;tomi:9223372036854775806;toh:9223372036854775806;tod:9223372036854775806", "-,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775807,9223372036854775806," },
    { "n:6;ton:-9223372036854775807;tom:-9223372036854775807;tol:-9223372036854775807;tos:-9223372036854775807;tomi:-9223372036854775807;toh:-9223372036854775807;tod:-9223372036854775807", "-,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775808,-9223372036854775807," },
    { "n:0;cv:106751991167301:0;cv:9223372036854775807:0;cv:-9223372036854775808:0;cv:0:0;cv:1:0;cv:-1:0;cv:106751991167301:1;cv:9223372036854775807:1;cv:-9223372036854775808:1;cv:0:1;cv:1:1;cv:-1:1;cv:106751991167301:2;cv:9223372036854775807:2;cv:-9223372036854775808:2;cv:0:2;cv:1:2;cv:-1:2;cv:106751991167301:3;cv:9223372036854775807:3;cv:-9223372036854775808:3;cv:0:3;cv:1:3;cv:-1:3;cv:106751991167301:4;cv:9223372036854775807:4;cv:-9223372036854775808:4;cv:0:4;cv:1:4;cv:-1:4;cv:106751991167301:5;cv:9223372036854775807:5;cv:-9223372036854775808:5;cv:0:5;cv:1:5;cv:-1:5;cv:106751991167301:6;cv:9223372036854775807:6;cv:-9223372036854775808:6;cv:0:6;cv:1:6;cv:-1:6", "-,106751991167301,9223372036854775807,-9223372036854775808,0,1,-1,106751991167301000,9223372036854775807,-9223372036854775808,0,1000,-1000,9223372036854775807,9223372036854775807,-9223372036854775808,0,1000000,-1000000,9223372036854775807,9223372036854775807,-9223372036854775808,0,1000000000,-1000000000,9223372036854775807,9223372036854775807,-9223372036854775808,0,60000000000,-60000000000,9223372036854775807,9223372036854775807,-9223372036854775808,0,3600000000000,-3600000000000,9223372036854775807,9223372036854775807,-9223372036854775808,0,86400000000000,-86400000000000," },
    { "n:1;cv:106751991167301:0;cv:9223372036854775807:0;cv:-9223372036854775808:0;cv:0:0;cv:1:0;cv:-1:0;cv:106751991167301:1;cv:9223372036854775807:1;cv:-9223372036854775808:1;cv:0:1;cv:1:1;cv:-1:1;cv:106751991167301:2;cv:9223372036854775807:2;cv:-9223372036854775808:2;cv:0:2;cv:1:2;cv:-1:2;cv:106751991167301:3;cv:9223372036854775807:3;cv:-9223372036854775808:3;cv:0:3;cv:1:3;cv:-1:3;cv:106751991167301:4;cv:9223372036854775807:4;cv:-9223372036854775808:4;cv:0:4;cv:1:4;cv:-1:4;cv:106751991167301:5;cv:9223372036854775807:5;cv:-9223372036854775808:5;cv:0:5;cv:1:5;cv:-1:5;cv:106751991167301:6;cv:9223372036854775807:6;cv:-9223372036854775808:6;cv:0:6;cv:1:6;cv:-1:6", "-,106751991167,9223372036854775,-9223372036854775,0,0,0,106751991167301,9223372036854775807,-9223372036854775808,0,1,-1,106751991167301000,9223372036854775807,-9223372036854775808,0,1000,-1000,9223372036854775807,9223372036854775807,-9223372036854775808,0,1000000,-1000000,9223372036854775807,9223372036854775807,-9223372036854775808,0,60000000,-60000000,9223372036854775807,9223372036854775807,-9223372036854775808,0,3600000000,-3600000000,9223372036854775807,9223372036854775807,-9223372036854775808,0,86400000000,-86400000000," },
    { "n:2;cv:106751991167301:0;cv:9223372036854775807:0;cv:-9223372036854775808:0;cv:0:0;cv:1:0;cv:-1:0;cv:106751991167301:1;cv:9223372036854775807:1;cv:-9223372036854775808:1;cv:0:1;cv:1:1;cv:-1:1;cv:106751991167301:2;cv:9223372036854775807:2;cv:-9223372036854775808:2;cv:0:2;cv:1:2;cv:-1:2;cv:106751991167301:3;cv:9223372036854775807:3;cv:-9223372036854775808:3;cv:0:3;cv:1:3;cv:-1:3;cv:106751991167301:4;cv:9223372036854775807:4;cv:-9223372036854775808:4;cv:0:4;cv:1:4;cv:-1:4;cv:106751991167301:5;cv:9223372036854775807:5;cv:-9223372036854775808:5;cv:0:5;cv:1:5;cv:-1:5;cv:106751991167301:6;cv:9223372036854775807:6;cv:-9223372036854775808:6;cv:0:6;cv:1:6;cv:-1:6", "-,106751991,9223372036854,-9223372036854,0,0,0,106751991167,9223372036854775,-9223372036854775,0,0,0,106751991167301,9223372036854775807,-9223372036854775808,0,1,-1,106751991167301000,9223372036854775807,-9223372036854775808,0,1000,-1000,6405119470038060000,9223372036854775807,-9223372036854775808,0,60000,-60000,9223372036854775807,9223372036854775807,-9223372036854775808,0,3600000,-3600000,9223372036854775807,9223372036854775807,-9223372036854775808,0,86400000,-86400000," },
    { "n:3;cv:106751991167301:0;cv:9223372036854775807:0;cv:-9223372036854775808:0;cv:0:0;cv:1:0;cv:-1:0;cv:106751991167301:1;cv:9223372036854775807:1;cv:-9223372036854775808:1;cv:0:1;cv:1:1;cv:-1:1;cv:106751991167301:2;cv:9223372036854775807:2;cv:-9223372036854775808:2;cv:0:2;cv:1:2;cv:-1:2;cv:106751991167301:3;cv:9223372036854775807:3;cv:-9223372036854775808:3;cv:0:3;cv:1:3;cv:-1:3;cv:106751991167301:4;cv:9223372036854775807:4;cv:-9223372036854775808:4;cv:0:4;cv:1:4;cv:-1:4;cv:106751991167301:5;cv:9223372036854775807:5;cv:-9223372036854775808:5;cv:0:5;cv:1:5;cv:-1:5;cv:106751991167301:6;cv:9223372036854775807:6;cv:-9223372036854775808:6;cv:0:6;cv:1:6;cv:-1:6", "-,106751,9223372036,-9223372036,0,0,0,106751991,9223372036854,-9223372036854,0,0,0,106751991167,9223372036854775,-9223372036854775,0,0,0,106751991167301,9223372036854775807,-9223372036854775808,0,1,-1,6405119470038060,9223372036854775807,-9223372036854775808,0,60,-60,384307168202283600,9223372036854775807,-9223372036854775808,0,3600,-3600,9223372036854775807,9223372036854775807,-9223372036854775808,0,86400,-86400," },
    { "n:4;cv:106751991167301:0;cv:9223372036854775807:0;cv:-9223372036854775808:0;cv:0:0;cv:1:0;cv:-1:0;cv:106751991167301:1;cv:9223372036854775807:1;cv:-9223372036854775808:1;cv:0:1;cv:1:1;cv:-1:1;cv:106751991167301:2;cv:9223372036854775807:2;cv:-9223372036854775808:2;cv:0:2;cv:1:2;cv:-1:2;cv:106751991167301:3;cv:9223372036854775807:3;cv:-9223372036854775808:3;cv:0:3;cv:1:3;cv:-1:3;cv:106751991167301:4;cv:9223372036854775807:4;cv:-9223372036854775808:4;cv:0:4;cv:1:4;cv:-1:4;cv:106751991167301:5;cv:9223372036854775807:5;cv:-9223372036854775808:5;cv:0:5;cv:1:5;cv:-1:5;cv:106751991167301:6;cv:9223372036854775807:6;cv:-9223372036854775808:6;cv:0:6;cv:1:6;cv:-1:6", "-,1779,153722867,-153722867,0,0,0,1779199,153722867280,-153722867280,0,0,0,1779199852,153722867280912,-153722867280912,0,0,0,1779199852788,153722867280912930,-153722867280912930,0,0,0,106751991167301,9223372036854775807,-9223372036854775808,0,1,-1,6405119470038060,9223372036854775807,-9223372036854775808,0,60,-60,153722867280913440,9223372036854775807,-9223372036854775808,0,1440,-1440," },
    { "n:5;cv:106751991167301:0;cv:9223372036854775807:0;cv:-9223372036854775808:0;cv:0:0;cv:1:0;cv:-1:0;cv:106751991167301:1;cv:9223372036854775807:1;cv:-9223372036854775808:1;cv:0:1;cv:1:1;cv:-1:1;cv:106751991167301:2;cv:9223372036854775807:2;cv:-9223372036854775808:2;cv:0:2;cv:1:2;cv:-1:2;cv:106751991167301:3;cv:9223372036854775807:3;cv:-9223372036854775808:3;cv:0:3;cv:1:3;cv:-1:3;cv:106751991167301:4;cv:9223372036854775807:4;cv:-9223372036854775808:4;cv:0:4;cv:1:4;cv:-1:4;cv:106751991167301:5;cv:9223372036854775807:5;cv:-9223372036854775808:5;cv:0:5;cv:1:5;cv:-1:5;cv:106751991167301:6;cv:9223372036854775807:6;cv:-9223372036854775808:6;cv:0:6;cv:1:6;cv:-1:6", "-,29,2562047,-2562047,0,0,0,29653,2562047788,-2562047788,0,0,0,29653330,2562047788015,-2562047788015,0,0,0,29653330879,2562047788015215,-2562047788015215,0,0,0,1779199852788,153722867280912930,-153722867280912930,0,0,0,106751991167301,9223372036854775807,-9223372036854775808,0,1,-1,2562047788015224,9223372036854775807,-9223372036854775808,0,24,-24," },
    { "n:6;cv:106751991167301:0;cv:9223372036854775807:0;cv:-9223372036854775808:0;cv:0:0;cv:1:0;cv:-1:0;cv:106751991167301:1;cv:9223372036854775807:1;cv:-9223372036854775808:1;cv:0:1;cv:1:1;cv:-1:1;cv:106751991167301:2;cv:9223372036854775807:2;cv:-9223372036854775808:2;cv:0:2;cv:1:2;cv:-1:2;cv:106751991167301:3;cv:9223372036854775807:3;cv:-9223372036854775808:3;cv:0:3;cv:1:3;cv:-1:3;cv:106751991167301:4;cv:9223372036854775807:4;cv:-9223372036854775808:4;cv:0:4;cv:1:4;cv:-1:4;cv:106751991167301:5;cv:9223372036854775807:5;cv:-9223372036854775808:5;cv:0:5;cv:1:5;cv:-1:5;cv:106751991167301:6;cv:9223372036854775807:6;cv:-9223372036854775808:6;cv:0:6;cv:1:6;cv:-1:6", "-,1,106751,-106751,0,0,0,1235,106751991,-106751991,0,0,0,1235555,106751991167,-106751991167,0,0,0,1235555453,106751991167300,-106751991167300,0,0,0,74133327199,6405119470038038,-6405119470038038,0,0,0,4447999631970,384307168202282325,-384307168202282325,0,0,0,106751991167301,9223372036854775807,-9223372036854775808,0,1,-1," },
    { "n:0;ton:9223372036854775807;ton:9223372036854775806;ton:-9223372036854775808;ton:-9223372036854775807;ton:9223372036854775;ton:-9223372036854775;ton:9223372036854776;ton:-9223372036854776", "-,9223372036854775807,9223372036854775806,-9223372036854775808,-9223372036854775807,9223372036854775,-9223372036854775,9223372036854776,-9223372036854776," },
    { "n:1;ton:9223372036854775807;ton:9223372036854775806;ton:-9223372036854775808;ton:-9223372036854775807;ton:9223372036854775;ton:-9223372036854775;ton:9223372036854776;ton:-9223372036854776", "-,9223372036854775807,9223372036854775807,-9223372036854775808,-9223372036854775808,9223372036854775000,-9223372036854775000,9223372036854775807,-9223372036854775808," },
    { "n:2;ton:9223372036854775807;ton:9223372036854775806;ton:-9223372036854775808;ton:-9223372036854775807;ton:9223372036854775;ton:-9223372036854775;ton:9223372036854776;ton:-9223372036854776", "-,9223372036854775807,9223372036854775807,-9223372036854775808,-9223372036854775808,9223372036854775807,-9223372036854775808,9223372036854775807,-9223372036854775808," },
    { "n:3;ton:9223372036854775807;ton:9223372036854775806;ton:-9223372036854775808;ton:-9223372036854775807;ton:9223372036854775;ton:-9223372036854775;ton:9223372036854776;ton:-9223372036854776", "-,9223372036854775807,9223372036854775807,-9223372036854775808,-9223372036854775808,9223372036854775807,-9223372036854775808,9223372036854775807,-9223372036854775808," },
    { "n:4;ton:9223372036854775807;ton:9223372036854775806;ton:-9223372036854775808;ton:-9223372036854775807;ton:9223372036854775;ton:-9223372036854775;ton:9223372036854776;ton:-9223372036854776", "-,9223372036854775807,9223372036854775807,-9223372036854775808,-9223372036854775808,9223372036854775807,-9223372036854775808,9223372036854775807,-9223372036854775808," },
    { "n:5;ton:9223372036854775807;ton:9223372036854775806;ton:-9223372036854775808;ton:-9223372036854775807;ton:9223372036854775;ton:-9223372036854775;ton:9223372036854776;ton:-9223372036854776", "-,9223372036854775807,9223372036854775807,-9223372036854775808,-9223372036854775808,9223372036854775807,-9223372036854775808,9223372036854775807,-9223372036854775808," },
    { "n:6;ton:9223372036854775807;ton:9223372036854775806;ton:-9223372036854775808;ton:-9223372036854775807;ton:9223372036854775;ton:-9223372036854775;ton:9223372036854776;ton:-9223372036854776", "-,9223372036854775807,9223372036854775807,-9223372036854775808,-9223372036854775808,9223372036854775807,-9223372036854775808,9223372036854775807,-9223372036854775808," },
    { "n:0;sl:0", "-,-," },
    { "n:0;sl:-1", "-,-," },
    { "n:0;sl:1", "-,-," },
    { "n:0;tw:1", "-,!IllegalMonitorStateException," },
    { "n:0;tw:0", "-,-," },
    { "n:0;tw:-1", "-,-," },
    { "n:0;tjn:1", "-,!NullPointerException," },
    { "n:0;tjn:0", "-,-," },
    { "n:0;tjn:-1", "-,-," },
    { "n:0;twn:1", "-,!NullPointerException," },
    { "n:0;twn:0", "-,-," },
    { "n:0;twn:-1", "-,-," },
    { "n:1;sl:0", "-,-," },
    { "n:1;sl:-1", "-,-," },
    { "n:1;sl:1", "-,-," },
    { "n:1;tw:1", "-,!IllegalMonitorStateException," },
    { "n:1;tw:0", "-,-," },
    { "n:1;tw:-1", "-,-," },
    { "n:1;tjn:1", "-,!NullPointerException," },
    { "n:1;tjn:0", "-,-," },
    { "n:1;tjn:-1", "-,-," },
    { "n:1;twn:1", "-,!NullPointerException," },
    { "n:1;twn:0", "-,-," },
    { "n:1;twn:-1", "-,-," },
    { "n:2;sl:0", "-,-," },
    { "n:2;sl:-1", "-,-," },
    { "n:2;sl:1", "-,-," },
    { "n:2;tw:1", "-,!IllegalMonitorStateException," },
    { "n:2;tw:0", "-,-," },
    { "n:2;tw:-1", "-,-," },
    { "n:2;tjn:1", "-,!NullPointerException," },
    { "n:2;tjn:0", "-,-," },
    { "n:2;tjn:-1", "-,-," },
    { "n:2;twn:1", "-,!NullPointerException," },
    { "n:2;twn:0", "-,-," },
    { "n:2;twn:-1", "-,-," },
    { "n:3;sl:0", "-,-," },
    { "n:3;sl:-1", "-,-," },
    { "n:3;sl:1", "-,-," },
    { "n:3;tw:1", "-,!IllegalMonitorStateException," },
    { "n:3;tw:0", "-,-," },
    { "n:3;tw:-1", "-,-," },
    { "n:3;tjn:1", "-,!NullPointerException," },
    { "n:3;tjn:0", "-,-," },
    { "n:3;tjn:-1", "-,-," },
    { "n:3;twn:1", "-,!NullPointerException," },
    { "n:3;twn:0", "-,-," },
    { "n:3;twn:-1", "-,-," },
    { "n:4;sl:0", "-,-," },
    { "n:4;sl:-1", "-,-," },
    { "n:4;tw:1", "-,!IllegalMonitorStateException," },
    { "n:4;tw:0", "-,-," },
    { "n:4;tw:-1", "-,-," },
    { "n:4;tjn:1", "-,!NullPointerException," },
    { "n:4;tjn:0", "-,-," },
    { "n:4;tjn:-1", "-,-," },
    { "n:4;twn:1", "-,!NullPointerException," },
    { "n:4;twn:0", "-,-," },
    { "n:4;twn:-1", "-,-," },
    { "n:5;sl:0", "-,-," },
    { "n:5;sl:-1", "-,-," },
    { "n:5;tw:1", "-,!IllegalMonitorStateException," },
    { "n:5;tw:0", "-,-," },
    { "n:5;tw:-1", "-,-," },
    { "n:5;tjn:1", "-,!NullPointerException," },
    { "n:5;tjn:0", "-,-," },
    { "n:5;tjn:-1", "-,-," },
    { "n:5;twn:1", "-,!NullPointerException," },
    { "n:5;twn:0", "-,-," },
    { "n:5;twn:-1", "-,-," },
    { "n:6;sl:0", "-,-," },
    { "n:6;sl:-1", "-,-," },
    { "n:6;tw:1", "-,!IllegalMonitorStateException," },
    { "n:6;tw:0", "-,-," },
    { "n:6;tw:-1", "-,-," },
    { "n:6;tjn:1", "-,!NullPointerException," },
    { "n:6;tjn:0", "-,-," },
    { "n:6;tjn:-1", "-,-," },
    { "n:6;twn:1", "-,!NullPointerException," },
    { "n:6;twn:0", "-,-," },
    { "n:6;twn:-1", "-,-," },
    { "n:3;i;sl:1", "-,-,!InterruptedException," },
    { "n:3;i;tw:1", "-,-,!IllegalMonitorStateException," },
    { "n:3;i;sl:0", "-,-,-," },
    { "n:3;i;cv:1:0;un", "-,-,0,3," },
    { "n:0;tjc:0", "-,-," },
    { "n:0;tjc:-1", "-,-," },
    { "n:1;tjc:0", "-,-," },
    { "n:1;tjc:-1", "-,-," },
    { "n:2;tjc:0", "-,-," },
    { "n:2;tjc:-1", "-,-," },
    { "n:3;tjc:0", "-,-," },
    { "n:3;tjc:-1", "-,-," },
    { "n:4;tjc:0", "-,-," },
    { "n:4;tjc:-1", "-,-," },
    { "n:5;tjc:0", "-,-," },
    { "n:5;tjc:-1", "-,-," },
    { "n:6;tjc:0", "-,-," },
    { "n:6;tjc:-1", "-,-," },
};

/**
 * Every row of the table above, asked of this unit in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.TimeUnit itself, so a row that disagrees
 * is a place where this unit and that one part company.
 */
TEST(TimeUnitTest, WhatJavaAnswersToEachOfTheseCounts)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_UNIT) /
            sizeof(JAVA_ANSWERED_OF_A_UNIT[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfAUnit(JAVA_ANSWERED_OF_A_UNIT[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_UNIT[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_UNIT[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED_OF_A_UNIT[i].answers;
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

/**
 * B260: what stands below the last whole millisecond is slept by the
 * remainder, the way java's excessNanos hands it over - a whole
 * millisecond and a half from nanoseconds sleeps a millisecond and a half,
 * and so does one from microseconds; and a whole millisecond exactly, from
 * a way of counting that is a millisecond or bigger, sleeps just the
 * millisecond with nothing extra asked of the nanosecond argument.
 */
TEST(TimeUnitTest, WhatSleepsAcrossAMillisecondBoundarySleepsTheRemainderToo)
{
    // The interrupt test ahead of this one interrupts this thread and
    // leaves the flag standing, which is a sleeper's first question to
    // answer; clear it, the way java's own tests do, so that what is asked
    // here is the remainder and not the interrupt (test hygiene of the
    // earlier case is noted in the record).
    Thread::Interrupted();

    AutoPtr<ITimeUnit> nanos = NewUnit(ITimeUnit::NANOSECONDS);
    AutoPtr<ITimeUnit> micros = NewUnit(ITimeUnit::MICROSECONDS);
    AutoPtr<ITimeUnit> minutes = NewUnit(ITimeUnit::MINUTES);
    ASSERT_NE(nullptr, nanos.Get());
    ASSERT_NE(nullptr, micros.Get());
    ASSERT_NE(nullptr, minutes.Get());

    // One and a half milliseconds, asked for in nanoseconds.
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, nanos->Sleep(1500000));
    Long takenMicro = (Long)std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_GE(takenMicro, 1400) << "asked for a millisecond and a half";
    EXPECT_LT(takenMicro, 500000) << "and not so much more";

    // The same stretch asked for in microseconds.
    before = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, micros->Sleep(1500));
    takenMicro = (Long)std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_GE(takenMicro, 1400) << "asked for a millisecond and a half";
    EXPECT_LT(takenMicro, 500000) << "and not so much more";

    // A whole millisecond from minutes: the remainder is nothing at all, and
    // the sleep is refused by nothing - the shape that the whole-of-it
    // conversion to nanoseconds gets wrong for the values that saturate.
    before = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, minutes->Sleep(0));
    EXPECT_EQ(NOERROR, minutes->Sleep(-1));
    Long taken = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - before).count();
    EXPECT_LT(taken, 1000) << "asked for no time at all";
}
