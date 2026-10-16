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

using namespace como;
using como::core::CInteger;
using como::core::IID_IInteger;
using como::core::IInteger;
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
