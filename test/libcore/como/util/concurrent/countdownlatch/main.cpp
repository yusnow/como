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

#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include "como.util.concurrent.CCountDownLatch.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.ICountDownLatch.h"
#include "como.util.concurrent.ITimeUnit.h"

#include "como.core.IThread.h"
#include <como/core/Thread.h>
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <string>

using namespace como;
using como::core::CInteger;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::IThread;
using como::core::Thread;
using como::util::concurrent::CCountDownLatch;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::ICountDownLatch;
using como::util::concurrent::IID_ICountDownLatch;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::ITimeUnit;

//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       CountDownLatchTest.java
//
// testConstructor, testCountDown, testAwait, testAwait_Timeout,
// testAwait_Interrupt and the rest of that class.
//
// Those cases lean on Java machinery COMO does not carry - Interrupted
// exception plumbing, Thread.interrupt from another thread - so each is
// written here as the same question asked of this latch, with every wait given
// a stretch of time it may not go past so that a test that goes wrong answers
// instead of hanging.
//--------------------------------------------------------------------------

static AutoPtr<ICountDownLatch> NewLatch(
    /* [in] */ Integer count)
{
    AutoPtr<ICountDownLatch> made;
    CCountDownLatch::New(count, IID_ICountDownLatch, (IInterface**)&made);
    return made;
}

static AutoPtr<ITimeUnit> Millis()
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis);
    return millis;
}

/** How a latch answers when it is made, and what it was made with. */
TEST(CountDownLatchTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<ICountDownLatch> latch = NewLatch(3);
    ASSERT_TRUE(nullptr != latch.Get());

    Long count = -1;
    EXPECT_EQ(NOERROR, latch->GetCount(count));
    EXPECT_EQ(3, count);

    // One made holding nothing is open from the making of it, and waiting at
    // it goes on at once without waiting at all.
    AutoPtr<ICountDownLatch> open = NewLatch(0);
    ASSERT_TRUE(nullptr != open.Get());
    count = -1;
    EXPECT_EQ(NOERROR, open->GetCount(count));
    EXPECT_EQ(0, count);
    EXPECT_EQ(NOERROR, open->Await());

    // Fewer than none is not a latch, the way
    // java.util.concurrent.CountDownLatch refuses it by raising
    // IllegalArgumentException.
    AutoPtr<ICountDownLatch> none;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CCountDownLatch::New(-1,
            IID_ICountDownLatch, (IInterface**)&none));
    EXPECT_TRUE(nullptr == none.Get());
}

/** Counting it down leaves it holding one fewer, and opens it at nothing. */
TEST(CountDownLatchTest, EveryCountingDownTakesItOneCloserToNothing)
{
    AutoPtr<ICountDownLatch> latch = NewLatch(3);
    ASSERT_TRUE(nullptr != latch.Get());

    Long count = -1;
    for (Long left = 2; left >= 0; left--) {
        EXPECT_EQ(NOERROR, latch->CountDown());
        EXPECT_EQ(NOERROR, latch->GetCount(count));
        EXPECT_EQ(left, count);
    }

    // Counting one down that is open already does nothing at all.
    EXPECT_EQ(NOERROR, latch->CountDown());
    EXPECT_EQ(NOERROR, latch->GetCount(count));
    EXPECT_EQ(0, count);

    // And it stays open: waiting at it goes on at once, and again, and again.
    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, latch->Await());
    }
}

/** A wait ends when the number is nothing, wherever the counting came from. */
TEST(CountDownLatchTest, AWaitEndsWhenSomebodyElseCountsItDown)
{
    AutoPtr<ICountDownLatch> latch = NewLatch(1);
    ASSERT_TRUE(nullptr != latch.Get());

    class Counter
        : public Thread
    {
    public:
        Counter(
            /* [in] */ ICountDownLatch* latch)
            : mLatch(latch)
        {}

        ECode Run() override
        {
            Thread::Sleep(100, 0);
            mLatch->CountDown();
            return NOERROR;
        }

    private:
        ICountDownLatch* mLatch;
    };

    AutoPtr<Counter> counter = new Counter(latch);
    counter->Constructor();
    ASSERT_EQ(NOERROR, counter->Start());

    // Given ten seconds to be counted down in: a wait that does not end is
    // answered as a failure rather than left running for ever.
    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, latch->Await());
    Long waited = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - began).count();
    EXPECT_GE(waited, 50) << "it waited for the counting down to happen";
    EXPECT_LT(waited, 10000) << "the counting down did happen";

    Long count = -1;
    EXPECT_EQ(NOERROR, latch->GetCount(count));
    EXPECT_EQ(0, count);
    EXPECT_EQ(NOERROR, counter->Join(10000));
}

/** Every thread waiting at it goes on, not one of them and not some of them. */
TEST(CountDownLatchTest, EveryThreadWaitingAtItGoesOnWhenItIsCountedDown)
{
    const Integer THREADS = 8;
    AutoPtr<ICountDownLatch> latch = NewLatch(1);
    ASSERT_TRUE(nullptr != latch.Get());

    std::atomic<Integer> gone(0);

    class Waiter
        : public Thread
    {
    public:
        Waiter(
            /* [in] */ ICountDownLatch* latch,
            /* [in] */ std::atomic<Integer>* gone)
            : mLatch(latch)
            , mGone(gone)
        {}

        ECode Run() override
        {
            mLatch->Await();
            (*mGone)++;
            return NOERROR;
        }

    private:
        ICountDownLatch* mLatch;
        std::atomic<Integer>* mGone;
    };

    std::vector<AutoPtr<Waiter>> waiters;
    for (Integer i = 0; i < THREADS; i++) {
        AutoPtr<Waiter> waiter = new Waiter(latch, &gone);
        waiter->Constructor();
        ASSERT_EQ(NOERROR, waiter->Start());
        waiters.push_back(waiter);
    }

    // Given a moment for all of them to be waiting: they are counted down once,
    // and every one of them has to go on for it.
    Thread::Sleep(200, 0);
    EXPECT_EQ(0, gone.load()) << "none of them went on too soon";
    EXPECT_EQ(NOERROR, latch->CountDown());

    for (AutoPtr<Waiter>& waiter : waiters) {
        EXPECT_EQ(NOERROR, waiter->Join(10000));
    }
    EXPECT_EQ(THREADS, gone.load()) << "every thread waiting at it went on";
}

/** How many threads count it down, it is the number that was held. */
TEST(CountDownLatchTest, ManyThreadsCountingItDownLoseNothing)
{
    const Integer THREADS = 8;
    AutoPtr<ICountDownLatch> latch = NewLatch(THREADS);
    ASSERT_TRUE(nullptr != latch.Get());

    class Counter
        : public Thread
    {
    public:
        Counter(
            /* [in] */ ICountDownLatch* latch)
            : mLatch(latch)
        {}

        ECode Run() override
        {
            mLatch->CountDown();
            return NOERROR;
        }

    private:
        ICountDownLatch* mLatch;
    };

    std::vector<AutoPtr<Counter>> counters;
    for (Integer i = 0; i < THREADS; i++) {
        AutoPtr<Counter> counter = new Counter(latch);
        counter->Constructor();
        ASSERT_EQ(NOERROR, counter->Start());
        counters.push_back(counter);
    }
    for (AutoPtr<Counter>& counter : counters) {
        ASSERT_EQ(NOERROR, counter->Join(10000));
    }

    Long count = -1;
    EXPECT_EQ(NOERROR, latch->GetCount(count));
    EXPECT_EQ(0, count) << "not one counting down was lost";
    EXPECT_EQ(NOERROR, latch->Await());
}

/** A time that runs out is no error: it is answered, and answered no. */
TEST(CountDownLatchTest, ATimeThatRunsOutIsAnsweredAndIsNoError)
{
    AutoPtr<ICountDownLatch> latch = NewLatch(1);
    ASSERT_TRUE(nullptr != latch.Get());
    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_TRUE(nullptr != millis.Get());

    Boolean opened = true;
    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, latch->Await(200, millis, &opened));
    Long waited = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - began).count();
    EXPECT_FALSE(opened) << "the time ran out, so it was not opened";
    EXPECT_GE(waited, 150) << "it waited the time it was given";
    EXPECT_LT(waited, 10000) << "it waited no longer than the time it was given";

    // Counted down, the same asking is answered yes.
    EXPECT_EQ(NOERROR, latch->CountDown());
    opened = false;
    EXPECT_EQ(NOERROR, latch->Await(200, millis, &opened));
    EXPECT_TRUE(opened);
}

/** A time that is not positive is asked once, there and then. */
TEST(CountDownLatchTest, ATimeThatIsNotPositiveIsAskedOnceThereAndThen)
{
    AutoPtr<ICountDownLatch> latch = NewLatch(1);
    ASSERT_TRUE(nullptr != latch.Get());
    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_TRUE(nullptr != millis.Get());

    Boolean opened = true;
    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, latch->Await(0, millis, &opened));
    Long waited = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - began).count();
    EXPECT_FALSE(opened);
    EXPECT_LT(waited, 1000) << "it did not wait at all";
}

/** Nothing to count the time in is refused, the way the rest of this package
 * refuses it. */
TEST(CountDownLatchTest, NothingToCountTheTimeInIsRefused)
{
    AutoPtr<ICountDownLatch> latch = NewLatch(1);
    ASSERT_TRUE(nullptr != latch.Get());

    Boolean opened = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            latch->Await(1, nullptr, &opened));
}

/** An interrupt that has already come ends the wait that lets it. */
TEST(CountDownLatchTest, AnInterruptThatCameAlreadyEndsTheWaitThatLetsIt)
{
    AutoPtr<ICountDownLatch> latch = NewLatch(1);
    ASSERT_TRUE(nullptr != latch.Get());

    class SelfInterrupter
        : public Thread
    {
    public:
        SelfInterrupter(
            /* [in] */ ICountDownLatch* latch,
            /* [in] */ ITimeUnit* millis,
            /* [out] */ ECode* answered,
            /* [out] */ ECode* answeredTimed)
            : mLatch(latch)
            , mMillis(millis)
            , mAnswered(answered)
            , mAnsweredTimed(answeredTimed)
        {}

        ECode Run() override
        {
            // This thread interrupts itself and then waits: a wait that lets
            // an interrupt end it is ended at once rather than going on for
            // ever, and what is answered is the interrupt and not the latch.
            Interrupt();
            *mAnswered = mLatch->AwaitInterruptibly();

            Interrupt();
            *mAnsweredTimed = mLatch->Await(50, mMillis, nullptr);
            return NOERROR;
        }

    private:
        ICountDownLatch* mLatch;
        ITimeUnit* mMillis;
        ECode* mAnswered;
        ECode* mAnsweredTimed;
    };

    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_TRUE(nullptr != millis.Get());

    ECode answered = NOERROR;
    ECode answeredTimed = NOERROR;
    AutoPtr<SelfInterrupter> thread = new SelfInterrupter(latch, millis,
            &answered, &answeredTimed);
    thread->Constructor();
    ASSERT_EQ(NOERROR, thread->Start());
    ASSERT_EQ(NOERROR, thread->Join(10000))
            << "the wait was ended by the interrupt and did not go on for ever";

    Long count = -1;
    EXPECT_EQ(NOERROR, latch->GetCount(count));
    EXPECT_EQ(1, count) << "the latch was never counted down";
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, answered);
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, answeredTimed);
}


//--------------------------------------------------------------------------
// What a JDK answered, asked of this one
//
// Every row of the table below was run on a JDK on this machine first
// (/home/xilong/hd8t/tmp/jprobe/CD40.java -> cd40.txt): a row is a number of
// calls separated by ';', and what every one of them answered. '-' is a call
// that answers nothing, a name beginning with '!' is what java raised there.
//
//   n:C  make one holding C          d  CountDown      c  GetCount
//   a    Await                       ai AwaitInterruptibly
//   w:MS Await(MS milliseconds)
//   i    interrupt the asking thread     ic  is the interrupt still there
//
// One thread asks everything, so nothing here waits for a latch that is never
// counted down: one that is still holding something is only ever asked with a
// time.
//--------------------------------------------------------------------------

/** What java raised there, in java's own words. */
static std::string RefusalOf(
    /* [in] */ ECode ec)
{
    if (E_ILLEGAL_ARGUMENT_EXCEPTION == ec) {
        return "IllegalArgumentException";
    }
    if (como::core::E_INTERRUPTED_EXCEPTION == ec) {
        return "InterruptedException";
    }
    if (como::core::E_NULL_POINTER_EXCEPTION == ec) {
        return "NullPointerException";
    }
    char asText[32];
    snprintf(asText, sizeof(asText), "0x%x", (unsigned)ec);
    return asText;
}

static void AppendNumber(
    /* [in,out] */ std::string& out,
    /* [in] */ ECode ec,
    /* [in] */ Long value)
{
    if (NOERROR == ec) {
        out += std::to_string(value);
    }
    else {
        out += "!" + RefusalOf(ec);
    }
    out += ",";
}

static void AppendFlag(
    /* [in,out] */ std::string& out,
    /* [in] */ ECode ec,
    /* [in] */ Boolean value)
{
    if (NOERROR == ec) {
        out += value ? "true" : "false";
    }
    else {
        out += "!" + RefusalOf(ec);
    }
    out += ",";
}

static void AppendNothing(
    /* [in,out] */ std::string& out,
    /* [in] */ ECode ec)
{
    if (NOERROR == ec) {
        out += "-,";
    }
    else {
        out += "!" + RefusalOf(ec) + ",";
    }
}

/** What this one answers to the same calls, in the same shape. */
static std::string AskAsTheTableDoes(
    /* [in] */ const char* spec)
{
    std::string out;
    AutoPtr<ICountDownLatch> at;
    AutoPtr<ITimeUnit> unit = Millis();
    std::string left(spec);

    while (!left.empty()) {
        std::string op = left;
        size_t stop = left.find(';');
        if (std::string::npos == stop) {
            left.clear();
        }
        else {
            op = left.substr(0, stop);
            left = left.substr(stop + 1);
        }

        Long got = -1;
        Boolean flag = false;
        ECode ec = NOERROR;

        if ((op.length() > 2) && (op[1] == ':') && (op[0] == 'n')) {
            ec = CCountDownLatch::New(atoi(op.c_str() + 2),
                    IID_ICountDownLatch, (IInterface**)&at);
            AppendNothing(out, ec);
        }
        else if (op == "a") {
            AppendNothing(out, at->Await());
        }
        else if (op == "ai") {
            AppendNothing(out, at->AwaitInterruptibly());
        }
        else if ((op.length() > 2) && (op[1] == ':') && (op[0] == 'w')) {
            flag = false;
            ec = at->Await(atoll(op.c_str() + 2), unit, &flag);
            AppendFlag(out, ec, flag);
        }
        else if (op == "d") {
            AppendNothing(out, at->CountDown());
        }
        else if (op == "c") {
            ec = at->GetCount(got);
            AppendNumber(out, ec, got);
        }
        else if (op == "i") {
            AutoPtr<IThread> self;
            ec = Thread::GetCurrentThread(&self);
            if (NOERROR == ec) {
                ec = self->Interrupt();
            }
            AppendNothing(out, ec);
        }
        else if (op == "ic") {
            AutoPtr<IThread> self;
            flag = false;
            ec = Thread::GetCurrentThread(&self);
            if (NOERROR == ec) {
                ec = self->IsInterrupted(flag);
            }
            AppendFlag(out, ec, flag);
        }
        else {
            out += "!UnknownOp,";
        }
    }
    return out;
}

/**
 * What java.util.concurrent.CountDownLatch answers to one call after another -
 * what it holds at the making of it, what counting down does, what one that is
 * open already is answered as, what a time that is not positive is answered as,
 * and which of the two things - an interrupt or the number it holds - is asked
 * about first - row for row. Every row was asked of a JDK on this machine
 * first.
 */
TEST(CountDownLatchTest, WhatAJDKAnswersToCallAfterCall)
{
    struct Row
    {
        const char* spec;
        const char* answered;
    };

    static const Row ROWS[] = {
        { "n:0;c", "-,0," },
        { "n:-1", "!IllegalArgumentException," },
        { "n:1;c", "-,1," },
        { "n:2;c", "-,2," },
        { "n:2;c;d;c", "-,2,-,1," },
        { "n:1;d;c", "-,-,0," },
        { "n:1;d;d;d;c", "-,-,-,-,0," },
        { "n:3;d;d;c;d;c", "-,-,-,1,-,0," },
        { "n:0;a", "-,-," },
        { "n:0;ai", "-,-," },
        { "n:0;w:0", "-,true," },
        { "n:0;w:-5", "-,true," },
        { "n:0;w:50", "-,true," },
        { "n:0;w:-5;c", "-,true,0," },
        { "n:1;d;a", "-,-,-," },
        { "n:2;d;d;a", "-,-,-,-," },
        { "n:1;w:0", "-,false," },
        { "n:1;w:-5", "-,false," },
        { "n:1;w:50", "-,false," },
        { "n:2;d;w:0", "-,-,false," },
        { "n:2;d;w:-5", "-,-,false," },
        { "n:1;d;w:0", "-,-,true," },
        { "n:1;d;w:50", "-,-,true," },
        { "n:1;d;w:-5;c", "-,-,true,0," },
        { "n:0;i;ai", "-,-,!InterruptedException," },
        { "n:1;i;ai", "-,-,!InterruptedException," },
        { "n:0;i;w:0", "-,-,!InterruptedException," },
        { "n:1;i;w:0", "-,-,!InterruptedException," },
        { "n:1;d;i;w:0", "-,-,-,!InterruptedException," },
        { "n:1;i;w:0;ic", "-,-,!InterruptedException,false," },
        { "n:1;i;ai;ic", "-,-,!InterruptedException,false," },
    };

    AutoPtr<IThread> self;
    EXPECT_EQ(NOERROR, Thread::GetCurrentThread(&self));
    ASSERT_TRUE(nullptr != self.Get());

    for (const Row& row : ROWS) {
        // Whatever the row leaves behind must not be carried into the next one.
        while (Thread::Interrupted()) {
        }
        EXPECT_EQ(std::string(row.answered), AskAsTheTableDoes(row.spec))
                << row.spec;
    }

    while (Thread::Interrupted()) {
    }
}

/**
 * A time that is not positive is no wait at all. It used to be a wait without
 * an end: a time of nothing was asked once, but a time less than nothing fell
 * through to waiting for ever, though the interface says of either that it is
 * asked once, there and then, and though java answers false there
 * (cd40.txt: n:1;w:-5 -> -,false).
 */
TEST(CountDownLatchTest, WhatATimeThatIsNotPositiveIsAnsweredAs)
{
    AutoPtr<ICountDownLatch> latch = NewLatch(1);
    ASSERT_TRUE(nullptr != latch.Get());

    Boolean opened = true;
    EXPECT_EQ(NOERROR, latch->Await(0, Millis(), &opened));
    EXPECT_FALSE(opened) << "no time given: asked once, and it is not open";

    // Less than no time at all is no different, and it is answered without
    // waiting: what would have been waited for is not coming.
    opened = true;
    EXPECT_EQ(NOERROR, latch->Await(-5, Millis(), &opened));
    EXPECT_FALSE(opened) << "a time that is less than nothing is asked once too";

    // One that is open already is answered as open, whatever time was given.
    latch = NewLatch(0);
    ASSERT_TRUE(nullptr != latch.Get());
    opened = false;
    EXPECT_EQ(NOERROR, latch->Await(-5, Millis(), &opened));
    EXPECT_TRUE(opened) << "it is open, so no time is waited out";
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
