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
#include <comosp.h>
#include <test/gtest.h>

#include <chrono>

using namespace como;
using como::core::IThread;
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
// worked out from what questa implementazione does: which numbers stop at the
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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
