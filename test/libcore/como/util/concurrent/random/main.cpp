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

#include "como.core.IThread.h"
#include "como/util/concurrent/ThreadLocalRandom.h"
#include "como.util.concurrent.IThreadLocalRandom.h"
#include <como/core/AutoLock.h>
#include <como/core/Thread.h>
#include <comosp.h>
#include <test/gtest.h>

#include <cstdio>
#include <thread>
#include <vector>

using namespace como;
using como::core::IThread;
using como::core::IID_IThread;
using como::core::Thread;
using como::util::concurrent::IThreadLocalRandom;
using como::util::concurrent::ThreadLocalRandom;

//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       ThreadLocalRandomTest.java
//
// What java answers was asked of a JDK on this machine first
// (/home/xilong/hd8t/tmp/tu/Tlr.java), and not worked out from what this
// implementation does: the bounds that are refused and the ones that are
// answered, and what "up to but not including" means for each of them, is the
// whole of what is being asked here.
//
// What is *not* asked here is which numbers come out: two runs of the same
// program draw different ones by design. What is asked is that every number is
// inside the range it was asked for, and that the whole of the range is
// reachable - a range whose top half is never drawn is a range this one does
// not cover, and that is a thing a wrong rejection loop shows up as.
//--------------------------------------------------------------------------

/**
 * How many numbers are drawn in a case: enough that a range of two is covered
 * on both sides by a mile, and short enough that the whole file runs in a
 * moment.
 */
static const Integer DRAWS = 4000;

/**
 * Brings the current thread's run of numbers in, or fails the case that asked
 * for it.
 */
static AutoPtr<IThreadLocalRandom> TheRunOfThisThread()
{
    AutoPtr<IThreadLocalRandom> run = ThreadLocalRandom::GetCurrent();
    return run;
}

/**
 * What java refuses: a bound that is not greater than zero, for the ones that
 * take a bound; an origin that is not less than the bound, for the ones that
 * take both.
 */
TEST(ThreadLocalRandomTest, WhatIsRefused)
{
    AutoPtr<IThreadLocalRandom> run = TheRunOfThisThread();
    ASSERT_TRUE(nullptr != run.Get());

    Double d = 0.0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextDouble(0.0, d));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextDouble(-1.0, d));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextDouble(-1e-300, d));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextDouble((Double)(0.0 / 0.0), d))
            << "NaN is not greater than zero, which is what java asks";
    /**
     * An endless bound is *not* refused here, and that is the target's answer:
     * the JDK 17 on this machine raises IllegalArgumentException for it (that
     * check was added after 8), while the Android 8.0 libcore this one follows
     * has only "!(bound > 0.0)" - so nextDouble(+Infinity) answers, and answers
     * the largest finite double, which is what that source does.
     */
    EXPECT_EQ(NOERROR, run->NextDouble((Double)(1.0 / 0.0), d));
    EXPECT_TRUE((d > 0.0) && (d < (Double)(1.0 / 0.0)));

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextDouble(1.0, 1.0, d));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextDouble(2.0, 1.0, d));

    Integer i = 0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextInteger(0, 0, i));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextInteger(5, 4, i));

    Long l = 0;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextLong(0, l));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextLong(-1, l));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextLong(3, 3, l));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, run->NextLong(4, 3, l));
}

/**
 * A run of numbers cannot be given a seed: java's ThreadLocalRandom answers
 * UnsupportedOperationException for every one of them, and it is the same here.
 */
TEST(ThreadLocalRandomTest, ASeedIsRefused)
{
    AutoPtr<IThreadLocalRandom> run = TheRunOfThisThread();
    ASSERT_TRUE(nullptr != run.Get());

    /**
     * Giving a run of numbers a seed is asked of the class: it is what java's
     * Random says and ThreadLocalRandom refuses, and the interface this one is
     * reached through does not carry it.
     */
    ThreadLocalRandom* concrete = static_cast<ThreadLocalRandom*>(run.Get());
    ASSERT_TRUE(nullptr != concrete);

    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, concrete->SetSeed(1ll));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, concrete->SetSeed(0ll));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, concrete->SetSeed(-1ll));
}

/**
 * Up to but not including the bound, for the ones that take a bound: every
 * number inside, and the whole of the range reachable.
 */
TEST(ThreadLocalRandomTest, EveryNumberIsInsideAndTheWholeOfItIsReachable)
{
    AutoPtr<IThreadLocalRandom> run = TheRunOfThisThread();
    ASSERT_TRUE(nullptr != run.Get());

    // A double up to a bound: [0, bound).
    const Double doubles[] = { 1e-9, 1.0, 1e9, 1e300 };
    for (Integer k = 0; k < 4; k++) {
        Double bound = doubles[k];
        Double most = 0.0;
        for (Integer n = 0; n < DRAWS; n++) {
            Double v = -1.0;
            ASSERT_EQ(NOERROR, run->NextDouble(bound, v)) << "bound " << bound;
            EXPECT_TRUE((0.0 <= v) && (v < bound)) << "drew " << v
                    << " for bound " << bound;
            if (v > most) {
                most = v;
            }
        }
        /**
         * The top tenth is reachable: a range whose upper part is never drawn
         * is not the range that was asked for.
         */
        EXPECT_TRUE(most > bound * 0.9) << "best of " << DRAWS << " was "
                << most << " for bound " << bound;
    }

    // A double from an origin up to a bound: [origin, bound).
    {
        Double origin = -2.0;
        Double bound = 3.0;
        Double least = bound;
        Double most = origin;
        for (Integer n = 0; n < DRAWS; n++) {
            Double v = 0.0;
            ASSERT_EQ(NOERROR, run->NextDouble(origin, bound, v));
            EXPECT_TRUE((origin <= v) && (v < bound)) << "drew " << v;
            if (v < least) {
                least = v;
            }
            if (v > most) {
                most = v;
            }
        }
        EXPECT_TRUE(least < origin + 0.5) << "least " << least;
        EXPECT_TRUE(most > bound - 0.5) << "most " << most;
    }

    // An integer from an origin up to a bound, both sides of nought included.
    {
        Integer origin = -3;
        Integer bound = 3;
        Integer least = bound;
        Integer most = origin;
        for (Integer n = 0; n < DRAWS; n++) {
            Integer v = 0;
            ASSERT_EQ(NOERROR, run->NextInteger(origin, bound, v));
            EXPECT_TRUE((origin <= v) && (v < bound)) << "drew " << v;
            if (v < least) {
                least = v;
            }
            if (v > most) {
                most = v;
            }
        }
        EXPECT_EQ(origin, least) << "every value of the range is reachable";
        EXPECT_EQ(bound - 1, most);
    }

    // A long up to a bound, the largest one a long can hold included: this is
    // the one whose rejection loop adds numbers that pass the top of a long.
    {
        Long bounds[] = { 1ll, 2ll, 3ll, 2147483647ll, 4294967296ll,
                          9223372036854775807ll };
        for (Integer k = 0; k < 6; k++) {
            Long bound = bounds[k];
            Long most = 0;
            Long least = bound;
            for (Integer n = 0; n < DRAWS; n++) {
                Long v = -1;
                ASSERT_EQ(NOERROR, run->NextLong(bound, v)) << "bound " << bound;
                EXPECT_TRUE((0 <= v) && (v < bound)) << "drew " << v
                        << " for bound " << bound;
                if (v > most) {
                    most = v;
                }
                if (v < least) {
                    least = v;
                }
            }
            if (bound <= 4) {
                EXPECT_EQ(0, least) << "every value of a small range is drawn";
                EXPECT_EQ(bound - 1, most) << "bound " << bound;
            }
            else {
                EXPECT_TRUE(most > bound / 2) << "best of " << DRAWS
                        << " was " << most << " for bound " << bound;
            }
        }
    }

    // A long from an origin up to a bound, where the two differ by more than a
    // long can hold as a distance: java draws again until one lands inside.
    {
        Long origin = (Long)0x8000000000000002ULL;   // MIN_VALUE + 2
        Long bound = (Long)0x7FFFFFFFFFFFFFFFULL;    // MAX_VALUE
        Boolean sawNegative = false;
        Boolean sawPositive = false;
        for (Integer n = 0; n < DRAWS; n++) {
            Long v = 0;
            ASSERT_EQ(NOERROR, run->NextLong(origin, bound, v));
            EXPECT_TRUE((origin <= v) && (v < bound)) << "drew " << v;
            if (v < 0) {
                sawNegative = true;
            }
            else {
                sawPositive = true;
            }
        }
        EXPECT_TRUE(sawNegative && sawPositive) << "both ends of a range that"
                << " wide are reachable";
    }

    // A whole integer and a whole long: both signs come up.
    {
        ThreadLocalRandom* whole = static_cast<ThreadLocalRandom*>(run.Get());
        ASSERT_TRUE(nullptr != whole);

        Boolean sawNegative = false;
        Boolean sawPositive = false;
        for (Integer n = 0; n < DRAWS; n++) {
            Integer v = 0;
            ASSERT_EQ(NOERROR, whole->NextInteger(v));
            if (v < 0) {
                sawNegative = true;
            }
            else {
                sawPositive = true;
            }
        }
        EXPECT_TRUE(sawNegative && sawPositive);

        sawNegative = false;
        sawPositive = false;
        for (Integer n = 0; n < DRAWS; n++) {
            Long v = 0;
            ASSERT_EQ(NOERROR, whole->NextLong(v));
            if (v < 0) {
                sawNegative = true;
            }
            else {
                sawPositive = true;
            }
        }
        EXPECT_TRUE(sawNegative && sawPositive);
    }
}

/**
 * A run of numbers belongs to the thread that asks for it: a thread that asks
 * twice is answered the same one, and two threads are answered two.
 */
class NumberAsker
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    NumberAsker()
        : mSameRun(false)
        , mDrew(false)
    {}

    ECode Run() override
    {
        AutoPtr<IThreadLocalRandom> once = ThreadLocalRandom::GetCurrent();
        AutoPtr<IThreadLocalRandom> twice = ThreadLocalRandom::GetCurrent();
        mSameRun = (nullptr != once.Get()) && (once.Get() == twice.Get());
        mRun = once;

        Integer v = 0;
        mDrew = SUCCEEDED(once->NextInteger(0, 100, v)) && (0 <= v) && (v < 100);
        return NOERROR;
    }

    Boolean mSameRun;
    Boolean mDrew;
    AutoPtr<IThreadLocalRandom> mRun;
};

COMO_INTERFACE_IMPL_1(NumberAsker, Thread, IThread);

TEST(ThreadLocalRandomTest, EveryThreadHasItsOwnRun)
{
    AutoPtr<NumberAsker> first = new NumberAsker();
    ASSERT_EQ(NOERROR, first->Constructor());
    AutoPtr<NumberAsker> second = new NumberAsker();
    ASSERT_EQ(NOERROR, second->Constructor());

    ASSERT_EQ(NOERROR, first->Start());
    ASSERT_EQ(NOERROR, second->Start());
    ASSERT_EQ(NOERROR, first->Join());
    ASSERT_EQ(NOERROR, second->Join());

    EXPECT_TRUE(first->mSameRun) << "a thread that asks twice is answered the"
            << " same run";
    EXPECT_TRUE(second->mSameRun);
    EXPECT_TRUE(first->mDrew);
    EXPECT_TRUE(second->mDrew);

    /**
     * What makes the run each thread's own is not the object: one object is
     * answered to every thread (it holds nothing), and what a thread draws is
     * kept on the thread itself. So there is nothing to see in the objects, and
     * what is asked of them is what the contract says - the same run for the
     * thread that asks twice - and, of the drawing, that every thread's numbers
     * come out inside the range it asked for (see the case above).
     */
    AutoPtr<IThreadLocalRandom> mine = TheRunOfThisThread();
    ASSERT_TRUE(nullptr != mine.Get());
    EXPECT_TRUE(mine.Get() == first->mRun.Get());
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
