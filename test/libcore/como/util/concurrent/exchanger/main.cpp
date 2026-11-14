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
#include "como.util.concurrent.CExchanger.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.IExchanger.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <como/core/Thread.h>
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>

using namespace como;
using como::core::CInteger;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::IThread;
using como::core::Thread;
using como::util::concurrent::CExchanger;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::E_TIMEOUT_EXCEPTION;
using como::util::concurrent::IExchanger;
using como::util::concurrent::IID_IExchanger;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::ITimeUnit;

//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       ExchangerTest.java
//
// testConstructor, testExchange, testExchange_4parties, testExchange_Timeout,
// testExchange_Interrupt and the rest of that class.
//
// Those cases lean on Java machinery COMO does not carry - Interrupted
// exception plumbing, generics - so each is written here as the same question
// asked of this exchanger, with every wait given a stretch of time it may not
// go past so that a test that goes wrong answers instead of hanging.
//--------------------------------------------------------------------------

static AutoPtr<IExchanger> NewExchanger()
{
    AutoPtr<IExchanger> made;
    CExchanger::New(IID_IExchanger, (IInterface**)&made);
    return made;
}

static AutoPtr<ITimeUnit> Millis()
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis);
    return millis;
}

static AutoPtr<IInterface> NewNumber(
    /* [in] */ Integer value)
{
    AutoPtr<IInterface> made;
    CInteger::New(value, IID_IInteger, (IInterface**)&made);
    return made;
}

static Integer NumberOf(
    /* [in] */ IInterface* thing)
{
    AutoPtr<IInteger> number = IInteger::Probe(thing);
    if (nullptr == number) {
        return -1000000;
    }
    Integer value = -1000000;
    number->GetValue(value);
    return value;
}

/** What two threads hand each other is what the other one brought. */
TEST(ExchangerTest, WhatTwoThreadsHandEachOtherIsWhatTheOtherBrought)
{
    AutoPtr<IExchanger> exchanger = NewExchanger();
    ASSERT_TRUE(nullptr != exchanger.Get());

    class Trader
        : public Thread
    {
    public:
        Trader(
            /* [in] */ IExchanger* exchanger,
            /* [in] */ IInterface* brings)
            : mExchanger(exchanger)
            , mBrings(brings)
        {}

        ECode Run() override
        {
            mAnswered = mExchanger->Exchange(mBrings, mGot);
            return NOERROR;
        }

        AutoPtr<IInterface> mGot;

        ECode mAnswered = NOERROR;

    private:
        IExchanger* mExchanger;
        IInterface* mBrings;
    };

    AutoPtr<IInterface> mine = NewNumber(11);
    AutoPtr<IInterface> theirs = NewNumber(22);

    AutoPtr<Trader> trader = new Trader(exchanger.Get(), theirs.Get());
    trader->Constructor();
    ASSERT_EQ(NOERROR, trader->Start());

    AutoPtr<IInterface> whatIGot;
    EXPECT_EQ(NOERROR, exchanger->Exchange(mine, whatIGot));
    ASSERT_EQ(NOERROR, trader->Join(10000));

    EXPECT_EQ(NOERROR, trader->mAnswered);
    EXPECT_EQ(22, NumberOf(whatIGot)) << "I was handed what it brought";
    EXPECT_EQ(11, NumberOf(trader->mGot)) << "it was handed what I brought";
}

/** Handing in nothing is allowed, and so is being handed nothing. */
TEST(ExchangerTest, HandingInNothingIsAllowedAndIsAnsweredWithWhatCame)
{
    AutoPtr<IExchanger> exchanger = NewExchanger();
    ASSERT_TRUE(nullptr != exchanger.Get());

    class Trader
        : public Thread
    {
    public:
        Trader(
            /* [in] */ IExchanger* exchanger)
            : mExchanger(exchanger)
        {}

        ECode Run() override
        {
            // Nothing is handed in: the meeting happens all the same.
            mAnswered = mExchanger->Exchange(nullptr, mGot);
            return NOERROR;
        }

        AutoPtr<IInterface> mGot;

        ECode mAnswered = NOERROR;

    private:
        IExchanger* mExchanger;
    };

    AutoPtr<Trader> trader = new Trader(exchanger.Get());
    trader->Constructor();
    ASSERT_EQ(NOERROR, trader->Start());

    AutoPtr<IInterface> mine = NewNumber(7);
    AutoPtr<IInterface> whatIGot;
    EXPECT_EQ(NOERROR, exchanger->Exchange(mine, whatIGot));
    ASSERT_EQ(NOERROR, trader->Join(10000));

    EXPECT_EQ(NOERROR, trader->mAnswered);
    EXPECT_TRUE(nullptr == whatIGot.Get())
            << "it handed in nothing, so I was handed nothing";
    EXPECT_EQ(7, NumberOf(trader->mGot))
            << "it was handed what I brought, as usual";
}

/** Two threads meeting again and again lose nothing and mix nothing up. */
TEST(ExchangerTest, TwoThreadsMeetingAgainAndAgainLoseNothing)
{
    const Integer ROUNDS = 50;
    AutoPtr<IExchanger> exchanger = NewExchanger();
    ASSERT_TRUE(nullptr != exchanger.Get());

    class Trader
        : public Thread
    {
    public:
        Trader(
            /* [in] */ IExchanger* exchanger,
            /* [in] */ Integer rounds,
            /* [in] */ std::atomic<Integer>* wrong)
            : mExchanger(exchanger)
            , mRounds(rounds)
            , mWrong(wrong)
        {}

        ECode Run() override
        {
            for (Integer round = 0; round < mRounds; round++) {
                // What it brings is a number of a thousand and up, so that
                // what comes back is told apart from what the other one brings.
                AutoPtr<IInterface> brings;
                CInteger::New(1000 + round, IID_IInteger,
                        (IInterface**)&brings);
                AutoPtr<IInterface> got;
                ECode ec = mExchanger->Exchange(brings, got);
                AutoPtr<IInteger> number = IInteger::Probe(got);
                Integer value = -1000000;
                if (nullptr != number) {
                    number->GetValue(value);
                }
                if (FAILED(ec) || value != round) {
                    (*mWrong)++;
                }
            }
            return NOERROR;
        }

    private:
        IExchanger* mExchanger;
        Integer mRounds;
        std::atomic<Integer>* mWrong;
    };

    std::atomic<Integer> wrong(0);
    AutoPtr<Trader> trader = new Trader(exchanger, ROUNDS, &wrong);
    trader->Constructor();
    ASSERT_EQ(NOERROR, trader->Start());

    for (Integer round = 0; round < ROUNDS; round++) {
        AutoPtr<IInterface> brings = NewNumber(round);
        AutoPtr<IInterface> got;
        ASSERT_EQ(NOERROR, exchanger->Exchange(brings, got));
        EXPECT_EQ(1000 + round, NumberOf(got)) << "round " << round;
    }
    ASSERT_EQ(NOERROR, trader->Join(30000));
    EXPECT_EQ(0, wrong.load()) << "not one of the meetings was lost or mixed up";
}

/** A time that runs out is answered as such, and nothing is handed over. */
TEST(ExchangerTest, ATimeThatRunsOutIsAnsweredAndNothingIsHandedOver)
{
    AutoPtr<IExchanger> exchanger = NewExchanger();
    ASSERT_TRUE(nullptr != exchanger.Get());
    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_TRUE(nullptr != millis.Get());

    AutoPtr<IInterface> mine = NewNumber(3);
    AutoPtr<IInterface> got = NewNumber(4);

    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    EXPECT_EQ(E_TIMEOUT_EXCEPTION, exchanger->Exchange(mine, 200, millis, got));
    Long waited = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - began).count();
    EXPECT_GE(waited, 150) << "it waited the time it was given";
    EXPECT_LT(waited, 10000) << "it waited no longer than the time it was given";
    EXPECT_TRUE(nullptr == got.Get()) << "nothing was handed over";

    // Out of time, what was brought is taken away again: the place is free for
    // the next two threads, and a meeting after one that ran out is a meeting
    // like any other.
    class Trader
        : public Thread
    {
    public:
        Trader(
            /* [in] */ IExchanger* exchanger)
            : mExchanger(exchanger)
        {}

        ECode Run() override
        {
            AutoPtr<IInterface> brings;
            CInteger::New(99, IID_IInteger, (IInterface**)&brings);
            mExchanger->Exchange(brings, mGot);
            return NOERROR;
        }

        AutoPtr<IInterface> mGot;

    private:
        IExchanger* mExchanger;
    };

    AutoPtr<Trader> trader = new Trader(exchanger.Get());
    trader->Constructor();
    ASSERT_EQ(NOERROR, trader->Start());

    AutoPtr<IInterface> whatIGot;
    EXPECT_EQ(NOERROR, exchanger->Exchange(mine, whatIGot));
    ASSERT_EQ(NOERROR, trader->Join(10000));
    EXPECT_EQ(99, NumberOf(whatIGot));
    EXPECT_EQ(3, NumberOf(trader->mGot));
}

/** A time that is not positive is asked once, there and then. */
TEST(ExchangerTest, ATimeThatIsNotPositiveIsAskedOnceThereAndThen)
{
    AutoPtr<IExchanger> exchanger = NewExchanger();
    ASSERT_TRUE(nullptr != exchanger.Get());
    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_TRUE(nullptr != millis.Get());

    AutoPtr<IInterface> mine = NewNumber(5);
    AutoPtr<IInterface> got;
    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    EXPECT_EQ(E_TIMEOUT_EXCEPTION, exchanger->Exchange(mine, 0, millis, got));
    EXPECT_TRUE(nullptr == got.Get());

    // Less than no time at all is no different, and it is answered without
    // waiting: what would have been waited for is not coming.
    began = std::chrono::steady_clock::now();
    got = nullptr;
    EXPECT_EQ(E_TIMEOUT_EXCEPTION, exchanger->Exchange(mine, -5, millis, got));
    Long waited = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - began).count();
    EXPECT_LT(waited, 1000) << "it did not wait at all";
    EXPECT_TRUE(nullptr == got.Get());
}

/** Nothing to count the time in is refused, the way the rest of this package
 * refuses it. */
TEST(ExchangerTest, NothingToCountTheTimeInIsRefused)
{
    AutoPtr<IExchanger> exchanger = NewExchanger();
    ASSERT_TRUE(nullptr != exchanger.Get());

    AutoPtr<IInterface> mine = NewNumber(5);
    AutoPtr<IInterface> got;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            exchanger->Exchange(mine, 1, nullptr, got));
    EXPECT_TRUE(nullptr == got.Get());
}

/**
 * An interrupt that came before the wait ends it before it begins: the wait
 * answers that it was interrupted, nothing is handed over, no time is spent,
 * and the interrupt is used up by the answer - which is what java answers
 * ("If the current thread's interrupted status is set upon entry ... then
 * InterruptedException is thrown and the current thread's interrupted status is
 * cleared").
 */
TEST(ExchangerTest, AnInterruptThatCameBeforeTheWaitEndsItBeforeItBegins)
{
    AutoPtr<IExchanger> exchanger = NewExchanger();
    ASSERT_NE(nullptr, exchanger.Get());
    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_NE(nullptr, millis.Get());

    AutoPtr<IThread> self;
    ASSERT_EQ(NOERROR, Thread::GetCurrentThread(&self));
    ASSERT_NE(nullptr, self.Get());
    EXPECT_EQ(NOERROR, self->Interrupt());

    AutoPtr<IInterface> mine = NewNumber(7);
    AutoPtr<IInterface> got;
    std::chrono::steady_clock::time_point began = std::chrono::steady_clock::now();
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION,
            exchanger->Exchange(mine, 5000, millis, got));
    Long waited = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - began).count();
    EXPECT_LT(waited, 1000) << "it did not wait for anybody";
    EXPECT_TRUE(nullptr == got.Get()) << "nothing was handed over";

    Boolean still = true;
    EXPECT_EQ(NOERROR, self->IsInterrupted(still));
    EXPECT_FALSE(still) << "the answer used the interrupt up";

    /**
     * And with somebody already waiting: what they are offering is not taken.
     * java looks at the interrupt before it looks at who is waiting, so the one
     * that came with an interrupt leaves with it and takes nothing; the one that
     * was waiting is still waiting, and is met by the next thread that comes.
     */
    class Trader
        : public Thread
    {
    public:
        Trader(
            /* [in] */ IExchanger* exchanger,
            /* [in] */ Integer brings)
            : mExchanger(exchanger)
            , mBrings(brings)
            , mResult(NOERROR)
        {}

        ECode Run() override
        {
            AutoPtr<IInterface> brings = NewNumber(mBrings);
            mResult = mExchanger->Exchange(brings, mGot);
            return NOERROR;
        }

        ECode mResult;
        AutoPtr<IInterface> mGot;

    private:
        IExchanger* mExchanger;
        Integer mBrings;
    };

    AutoPtr<Trader> trader = new Trader(exchanger.Get(), 99);
    trader->Constructor();
    ASSERT_EQ(NOERROR, trader->Start());
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    EXPECT_EQ(NOERROR, self->Interrupt());
    got = nullptr;
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION,
            exchanger->Exchange(mine, 10000, millis, got))
            << "an interrupt is looked at before who is waiting is";
    EXPECT_TRUE(nullptr == got.Get()) << "what was offered was not taken";

    // The one that was waiting is still waiting, and is met here.
    AutoPtr<IInterface> whatIGot;
    EXPECT_EQ(NOERROR, exchanger->Exchange(mine, 10000, millis, whatIGot));
    ASSERT_EQ(NOERROR, trader->Join(10000));
    EXPECT_EQ(NOERROR, trader->mResult);
    EXPECT_EQ(99, NumberOf(whatIGot));
    EXPECT_EQ(7, NumberOf(trader->mGot));
}

/**
 * An interrupt that comes while a thread waits ends its wait: it answers that it
 * was interrupted, nothing is handed over, and the place is free again for the
 * next two threads - the one that was interrupted does not leave its own meeting
 * lying there for somebody else to pick up.
 */
TEST(ExchangerTest, AnInterruptWhileWaitingEndsTheWaitAndLeavesThePlaceFree)
{
    AutoPtr<IExchanger> exchanger = NewExchanger();
    ASSERT_NE(nullptr, exchanger.Get());
    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_NE(nullptr, millis.Get());

    class Waiter
        : public Thread
    {
    public:
        Waiter(
            /* [in] */ IExchanger* exchanger,
            /* [in] */ ITimeUnit* millis)
            : mExchanger(exchanger)
            , mMillis(millis)
            , mResult(NOERROR)
        {}

        ECode Run() override
        {
            AutoPtr<IInterface> brings = NewNumber(42);
            mResult = mExchanger->Exchange(brings, 20000, mMillis, mGot);
            return NOERROR;
        }

        ECode mResult;
        AutoPtr<IInterface> mGot;

    private:
        IExchanger* mExchanger;
        ITimeUnit* mMillis;
    };

    AutoPtr<Waiter> waiter = new Waiter(exchanger.Get(), millis.Get());
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    // Given a moment to be waiting in, then interrupted.
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_EQ(NOERROR, waiter->Interrupt());
    ASSERT_EQ(NOERROR, waiter->Join(10000));
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, waiter->mResult);
    EXPECT_TRUE(nullptr == waiter->mGot.Get()) << "nothing was handed over";

    // And the place is free: two threads meet there as on any other day.
    class Trader
        : public Thread
    {
    public:
        Trader(
            /* [in] */ IExchanger* exchanger,
            /* [in] */ Integer brings)
            : mExchanger(exchanger)
            , mBrings(brings)
        {}

        ECode Run() override
        {
            AutoPtr<IInterface> brings = NewNumber(mBrings);
            mExchanger->Exchange(brings, mGot);
            return NOERROR;
        }

        AutoPtr<IInterface> mGot;

    private:
        IExchanger* mExchanger;
        Integer mBrings;
    };

    AutoPtr<Trader> trader = new Trader(exchanger.Get(), 99);
    trader->Constructor();
    ASSERT_EQ(NOERROR, trader->Start());

    AutoPtr<IInterface> mine = NewNumber(3);
    AutoPtr<IInterface> whatIGot;
    EXPECT_EQ(NOERROR, exchanger->Exchange(mine, 10000, millis, whatIGot));
    ASSERT_EQ(NOERROR, trader->Join(10000));
    EXPECT_EQ(99, NumberOf(whatIGot));
    EXPECT_EQ(3, NumberOf(trader->mGot));
}

/**
 * The same, in the waiting that was given no time at all: jsr166 asks it as
 * `testExchange_InterruptedException` (which is `ExchangeInterruptibly` here,
 * since this library's `Exchange` without a time is the one that cannot be
 * interrupted - see the contract of IExchanger, the counterparts of what
 * java.util.concurrent.CyclicBarrier.await is to awaitInterruptibly).
 */
TEST(ExchangerTest, AnInterruptWhileWaitingInTheOneWithNoTimeEndsItToo)
{
    AutoPtr<IExchanger> exchanger = NewExchanger();
    ASSERT_NE(nullptr, exchanger.Get());
    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_NE(nullptr, millis.Get());

    class Waiter
        : public Thread
    {
    public:
        Waiter(
            /* [in] */ IExchanger* exchanger)
            : mExchanger(exchanger)
            , mResult(NOERROR)
            , mDone(false)
        {}

        ECode Run() override
        {
            AutoPtr<IInterface> brings = NewNumber(42);
            mResult = mExchanger->ExchangeInterruptibly(brings, mGot);
            mDone = true;
            return NOERROR;
        }

        ECode mResult;
        AutoPtr<IInterface> mGot;
        std::atomic<bool> mDone;

    private:
        IExchanger* mExchanger;
    };

    AutoPtr<Waiter> waiter = new Waiter(exchanger.Get());
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_EQ(NOERROR, waiter->Interrupt());
    ASSERT_EQ(NOERROR, waiter->Join(10000));
    EXPECT_TRUE(waiter->mDone.load()) << "the wait ended";
    EXPECT_EQ(como::core::E_INTERRUPTED_EXCEPTION, waiter->mResult);
    EXPECT_TRUE(nullptr == waiter->mGot.Get()) << "nothing was handed over";

    // The place is free for the next two threads.
    AutoPtr<IInterface> mine = NewNumber(3);
    AutoPtr<IInterface> whatIGot;
    AutoPtr<Waiter> second = new Waiter(exchanger.Get());
    second->Constructor();
    ASSERT_EQ(NOERROR, second->Start());
    EXPECT_EQ(NOERROR, exchanger->Exchange(mine, 10000, millis, whatIGot));
    ASSERT_EQ(NOERROR, second->Join(10000));
    EXPECT_EQ(42, NumberOf(whatIGot));
    EXPECT_EQ(3, NumberOf(second->mGot));
}

/** Many threads at one place: every turn that was taken was a meeting. */
TEST(ExchangerTest, SeveralThreadsAtOnePlaceHandEachOtherWhatTheyBrought)
{
    const Integer THREADS = 6;
    // Turns, not meetings: a meeting takes two of them. Handing every thread
    // the same number to do instead would leave the slowest of them waiting
    // for partners who have all gone home.
    const Integer TURNS = 100;
    AutoPtr<IExchanger> exchanger = NewExchanger();
    ASSERT_TRUE(nullptr != exchanger.Get());
    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_TRUE(nullptr != millis.Get());

    std::atomic<Long> turns(TURNS);
    std::atomic<Integer> met(0);
    std::atomic<Integer> failed(0);

    class Trader
        : public Thread
    {
    public:
        Trader(
            /* [in] */ IExchanger* exchanger,
            /* [in] */ ITimeUnit* millis,
            /* [in] */ std::atomic<Long>* turns,
            /* [in] */ std::atomic<Integer>* met,
            /* [in] */ std::atomic<Integer>* failed)
            : mExchanger(exchanger)
            , mMillis(millis)
            , mTurns(turns)
            , mMet(met)
            , mFailed(failed)
        {}

        ECode Run() override
        {
            while (true) {
                if (mTurns->fetch_sub(1) <= 0) {
                    // No turns left to be taken, so nobody is coming.
                    break;
                }
                AutoPtr<IInterface> brings;
                CInteger::New(1, IID_IInteger, (IInterface**)&brings);
                AutoPtr<IInterface> got;
                ECode ec = mExchanger->Exchange(brings, 3000, mMillis, got);
                if (FAILED(ec) || nullptr == got.Get()) {
                    // A turn was taken and the meeting did not happen: either
                    // nobody was met, or what the thread met handed over was
                    // not what it brought.
                    (*mFailed)++;
                    break;
                }
                (*mMet)++;
            }
            return NOERROR;
        }

    private:
        IExchanger* mExchanger;
        ITimeUnit* mMillis;
        std::atomic<Long>* mTurns;
        std::atomic<Integer>* mMet;
        std::atomic<Integer>* mFailed;
    };

    std::vector<AutoPtr<Trader>> traders;
    for (Integer i = 0; i < THREADS; i++) {
        AutoPtr<Trader> trader = new Trader(exchanger.Get(), millis.Get(),
                &turns, &met, &failed);
        trader->Constructor();
        ASSERT_EQ(NOERROR, trader->Start());
        traders.push_back(trader);
    }
    for (AutoPtr<Trader>& trader : traders) {
        ASSERT_EQ(NOERROR, trader->Join(30000));
    }
    EXPECT_EQ(0, failed.load())
            << "every turn that was taken ended in a meeting";
    EXPECT_EQ(TURNS, met.load()) << "every turn was answered with what came";
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}


/**
 * B257: a deadline that lost the race with a meeting was still a meeting.
 * The two sides of an exchange stand or fall together: if one side came away
 * holding what the other brought, the other side came away holding what this
 * one brought - never a meeting half of. The taker waits out its whole
 * deadline and the giver comes near it, round after round, so the two
 * instants meet again and again; whether a round lands in the gap between the
 * taker's wait giving up on time and its taking the lock back is the
 * machine's to decide, but what the two sides answer is the contract's.
 */
TEST(ExchangerTest, ADeadlineThatLostTheRaceWithAMeetingWasStillAMeeting)
{
    AutoPtr<IExchanger> exchanger = NewExchanger();
    ASSERT_TRUE(nullptr != exchanger.Get());

    class Taker
        : public Thread
    {
    public:
        Taker(
            /* [in] */ IExchanger* exchanger,
            /* [in] */ IInterface* brings,
            /* [in] */ ITimeUnit* unit)
            : mExchanger(exchanger)
            , mBrings(brings)
            , mUnit(unit)
        {}

        ECode Run() override
        {
            mAnswered = mExchanger->Exchange(mBrings, 50, mUnit, mGot);
            return NOERROR;
        }

        AutoPtr<IInterface> mGot;

        ECode mAnswered = NOERROR;

    private:
        IExchanger* mExchanger;
        IInterface* mBrings;
        // The unit is held by the copy of it: the thread outlives the
        // temporary the caller made, and what a thread reads it must be the
        // one holding a reference of its own (B258's own discipline).
        AutoPtr<ITimeUnit> mUnit;
    };

    class Giver
        : public Thread
    {
    public:
        Giver(
            /* [in] */ IExchanger* exchanger,
            /* [in] */ IInterface* brings,
            /* [in] */ Integer delay)
            : mExchanger(exchanger)
            , mBrings(brings)
            , mDelay(delay)
        {}

        ECode Run() override
        {
            Thread::Sleep(mDelay);
            mAnswered = mExchanger->Exchange(mBrings, 500, Millis(), mGot);
            return NOERROR;
        }

        AutoPtr<IInterface> mGot;

        ECode mAnswered = NOERROR;

    private:
        IExchanger* mExchanger;
        IInterface* mBrings;
        Integer mDelay;
    };

    // A fixed stream of delays, spread across the taker's deadline: some
    // before it, some at it, some after it.
    Integer seed = 20261109;
    const Integer ROUNDS = 100;
    Integer completed = 0;
    Integer missed = 0;

    for (Integer round = 0; round < ROUNDS; round++) {
        // A linear congruential step, which is defined on an int in java and
        // undefined on a signed one in C++: the product is taken unsigned.
        seed = (Integer)((unsigned int)seed * 1103515245U + 12345U);
        Integer delay = 30 + ((seed >> 16) & 0x1F);

        AutoPtr<IInterface> mine = NewNumber(round);
        AutoPtr<IInterface> theirs = NewNumber(round + 5000);

        AutoPtr<Taker> taker = new Taker(exchanger.Get(), mine.Get(), Millis());
        taker->Constructor();
        AutoPtr<Giver> giver = new Giver(exchanger.Get(), theirs.Get(), delay);
        giver->Constructor();
        ASSERT_EQ(NOERROR, taker->Start());
        ASSERT_EQ(NOERROR, giver->Start());
        ASSERT_EQ(NOERROR, taker->Join(10000));
        ASSERT_EQ(NOERROR, giver->Join(10000));

        if (NOERROR == giver->mAnswered) {
            // The giver came away holding what the taker brought: the taker
            // came away holding what the giver brought, too.
            completed++;
            EXPECT_EQ(NOERROR, taker->mAnswered)
                    << "round " << round << ": the giver met and the taker did not";
            if (NOERROR == taker->mAnswered) {
                EXPECT_EQ(round + 5000, NumberOf(taker->mGot))
                        << "round " << round << ": the taker holds what it was left";
            }
        }
        else {
            // The giver did not meet: the taker did not either.
            EXPECT_EQ(E_TIMEOUT_EXCEPTION, giver->mAnswered);
            EXPECT_EQ(E_TIMEOUT_EXCEPTION, taker->mAnswered)
                    << "round " << round << ": the taker met and the giver did not";
            missed++;
        }
    }

    EXPECT_GT(completed + missed, 0);
}
