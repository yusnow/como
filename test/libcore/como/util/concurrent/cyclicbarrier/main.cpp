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

#include "como.util.concurrent.CCyclicBarrier.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.ICyclicBarrier.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <como/core/Thread.h>
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>
#include <vector>

using namespace como;
using como::core::Thread;
using como::util::concurrent::CCyclicBarrier;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::E_BROKEN_BARRIER_EXCEPTION;
using como::util::concurrent::E_TIMEOUT_EXCEPTION;
using como::util::concurrent::ICyclicBarrier;
using como::util::concurrent::IID_ICyclicBarrier;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::ITimeUnit;

//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       CyclicBarrierTest.java
//
// testConstructor, testConstructor2, testAwait, testAwait_Timeout,
// testAwait_Interrupt, testReset, testReset2, testBrokenBarrier and the rest
// of that class.
//
// Those cases lean on Java machinery COMO does not carry - Interrupted
// exception plumbing, the barrier action that java lets be handed in to run
// once per round - so each is written here as the same question asked of this
// barrier, with every wait given a stretch of time it may not go past so that
// a test that goes wrong answers instead of hanging.
//--------------------------------------------------------------------------

static AutoPtr<ICyclicBarrier> NewBarrier(
    /* [in] */ Integer parties)
{
    AutoPtr<ICyclicBarrier> made;
    CCyclicBarrier::New(parties, IID_ICyclicBarrier, (IInterface**)&made);
    return made;
}

static AutoPtr<ITimeUnit> Millis()
{
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis);
    return millis;
}

/** How a barrier answers when it is made, and what it was made with. */
TEST(CyclicBarrierTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<ICyclicBarrier> barrier = NewBarrier(3);
    ASSERT_TRUE(nullptr != barrier.Get());

    Integer parties = -1;
    EXPECT_EQ(NOERROR, barrier->GetParties(parties));
    EXPECT_EQ(3, parties);

    Integer waiting = -1;
    EXPECT_EQ(NOERROR, barrier->GetNumberWaiting(waiting));
    EXPECT_EQ(0, waiting);

    Boolean broken = true;
    EXPECT_EQ(NOERROR, barrier->IsBroken(broken));
    EXPECT_FALSE(broken);

    // Fewer than one is not a meeting place at all, the way
    // java.util.concurrent.CyclicBarrier refuses it by raising
    // IllegalArgumentException.
    AutoPtr<ICyclicBarrier> none;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CCyclicBarrier::New(0, IID_ICyclicBarrier, (IInterface**)&none));
    EXPECT_TRUE(nullptr == none.Get());
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CCyclicBarrier::New(-1, IID_ICyclicBarrier, (IInterface**)&none));
    EXPECT_TRUE(nullptr == none.Get());
}

/** Everyone who comes goes on when the last one comes, and no sooner. */
TEST(CyclicBarrierTest, EveryoneGoesOnWhenTheLastOneComes)
{
    const Integer PARTIES = 4;
    AutoPtr<ICyclicBarrier> barrier = NewBarrier(PARTIES);
    ASSERT_TRUE(nullptr != barrier.Get());

    std::atomic<Integer> gone(0);

    class Comer
        : public Thread
    {
    public:
        Comer(
            /* [in] */ ICyclicBarrier* barrier,
            /* [in] */ Integer* index,
            /* [in] */ ECode* answered,
            /* [in] */ std::atomic<Integer>* gone)
            : mBarrier(barrier)
            , mIndex(index)
            , mAnswered(answered)
            , mGone(gone)
        {}

        ECode Run() override
        {
            Thread::Sleep(100, 0);
            *mAnswered = mBarrier->Await(*mIndex);
            (*mGone)++;
            return NOERROR;
        }

    private:
        ICyclicBarrier* mBarrier;
        Integer* mIndex;
        ECode* mAnswered;
        std::atomic<Integer>* mGone;
    };

    // PARTIES - 1 other threads: this thread is the last party of every round.
    std::vector<Integer> indices(PARTIES - 1, -1);
    std::vector<ECode> answers(PARTIES - 1, NOERROR);
    std::vector<AutoPtr<Comer>> comers;
    for (Integer i = 0; i < PARTIES - 1; i++) {
        AutoPtr<Comer> comer = new Comer(barrier, &indices[i], &answers[i],
                &gone);
        comer->Constructor();
        ASSERT_EQ(NOERROR, comer->Start());
        comers.push_back(comer);
    }

    // Three have come and none of them has gone on: the fourth is missing.
    Thread::Sleep(300, 0);
    Integer waiting = -1;
    EXPECT_EQ(NOERROR, barrier->GetNumberWaiting(waiting));
    EXPECT_EQ(3, waiting) << "three are waiting at it";
    EXPECT_EQ(0, gone.load()) << "none of them went on before the last came";

    // This thread is the last one to come, and then all four of them go on.
    Integer mine = -1;
    EXPECT_EQ(NOERROR, barrier->Await(mine));
    EXPECT_EQ(0, mine) << "the last one to come is told it came last";

    for (AutoPtr<Comer>& comer : comers) {
        ASSERT_EQ(NOERROR, comer->Join(10000));
    }
    EXPECT_EQ(PARTIES - 1, gone.load()) << "every one of them went on";
    for (Integer i = 0; i < PARTIES; i++) {
        EXPECT_EQ(NOERROR, answers[i]) << "thread " << i << " went on";
    }

    // The places they came to are one fewer than the parties for the first and
    // nothing for the last, every one of them and no two the same.
    std::vector<Integer> seen;
    mine = 0;
    seen.push_back(mine);
    for (Integer i = 0; i < PARTIES - 1; i++) {
        seen.push_back(indices[i]);
    }
    std::vector<Boolean> taken(PARTIES, false);
    for (Integer place : seen) {
        ASSERT_LE(0, place);
        ASSERT_LT(place, PARTIES);
        EXPECT_FALSE(taken[place]) << "no two of them were told the same place";
        taken[place] = true;
    }
    for (Integer place = 0; place < PARTIES; place++) {
        EXPECT_TRUE(taken[place]) << "place " << place << " was given out";
    }
}

/** It is gone through again and again by the same threads. */
TEST(CyclicBarrierTest, ItIsGoneThroughAgainAndAgain)
{
    const Integer PARTIES = 3;
    const Integer ROUNDS = 5;
    AutoPtr<ICyclicBarrier> barrier = NewBarrier(PARTIES);
    ASSERT_TRUE(nullptr != barrier.Get());

    std::atomic<Integer> gone(0);

    class Comer
        : public Thread
    {
    public:
        Comer(
            /* [in] */ ICyclicBarrier* barrier,
            /* [in] */ Integer rounds,
            /* [in] */ std::atomic<Integer>* gone)
            : mBarrier(barrier)
            , mRounds(rounds)
            , mGone(gone)
        {}

        ECode Run() override
        {
            for (Integer round = 0; round < mRounds; round++) {
                Integer index = -1;
                if (FAILED(mBarrier->Await(index))) {
                    return E_FAILED_EXCEPTION;
                }
                (*mGone)++;
            }
            return NOERROR;
        }

    private:
        ICyclicBarrier* mBarrier;
        Integer mRounds;
        std::atomic<Integer>* mGone;
    };

    // PARTIES - 1 other threads: this thread is the last party of every round.
    std::vector<AutoPtr<Comer>> comers;
    for (Integer i = 0; i < PARTIES - 1; i++) {
        AutoPtr<Comer> comer = new Comer(barrier, ROUNDS, &gone);
        comer->Constructor();
        ASSERT_EQ(NOERROR, comer->Start());
        comers.push_back(comer);
    }
    // This thread is one of the parties in every round, so the others are not
    // left waiting for a thread that never comes.
    for (Integer round = 0; round < ROUNDS; round++) {
        Integer index = -1;
        ASSERT_EQ(NOERROR, barrier->Await(index));
    }
    for (AutoPtr<Comer>& comer : comers) {
        ASSERT_EQ(NOERROR, comer->Join(20000));
    }
    EXPECT_EQ((PARTIES - 1) * ROUNDS, gone.load())
            << "every other thread went through every round";

    Boolean broken = true;
    EXPECT_EQ(NOERROR, barrier->IsBroken(broken));
    EXPECT_FALSE(broken);
}

/** Out of time, the round did not happen: for everybody, and it stays broken. */
TEST(CyclicBarrierTest, ATimeThatRunsOutBreaksTheRoundForEverybody)
{
    const Integer PARTIES = 3;
    AutoPtr<ICyclicBarrier> barrier = NewBarrier(PARTIES);
    ASSERT_TRUE(nullptr != barrier.Get());
    AutoPtr<ITimeUnit> millis = Millis();
    ASSERT_TRUE(nullptr != millis.Get());

    std::vector<ECode> answers(PARTIES - 1, NOERROR);

    class Comer
        : public Thread
    {
    public:
        Comer(
            /* [in] */ ICyclicBarrier* barrier,
            /* [in] */ ITimeUnit* millis,
            /* [out] */ ECode* answered)
            : mBarrier(barrier)
            , mMillis(millis)
            , mAnswered(answered)
        {}

        ECode Run() override
        {
            Integer index = -1;
            *mAnswered = mBarrier->Await(200, mMillis, index);
            return NOERROR;
        }

    private:
        ICyclicBarrier* mBarrier;
        ITimeUnit* mMillis;
        ECode* mAnswered;
    };

    std::vector<AutoPtr<Comer>> comers;
    for (Integer i = 0; i < PARTIES - 1; i++) {
        AutoPtr<Comer> comer = new Comer(barrier, millis, &answers[i]);
        comer->Constructor();
        ASSERT_EQ(NOERROR, comer->Start());
        comers.push_back(comer);
    }
    for (AutoPtr<Comer>& comer : comers) {
        ASSERT_EQ(NOERROR, comer->Join(10000));
    }

    // The last one never came, so the round did not happen - for the threads
    // that waited and not only for the one that gave up.
    //
    // Which of the two it answers is not up in the air, and it is not the same
    // for both: on a JDK, over 300 rounds at 1 ms and again at 200 ms, the
    // answer was **exactly one** TimeoutException and BrokenBarrierException
    // for everybody else - every single round. The one that ran out of time
    // breaks the round and answers TimeoutException; the others wake to find
    // the round already broken, and java asks about the break before it asks
    // about the time, so they answer BrokenBarrierException.
    Integer howManyRanOut = 0;
    for (Integer i = 0; i < PARTIES - 1; i++) {
        if (answers[i] == E_TIMEOUT_EXCEPTION) {
            howManyRanOut++;
        }
        else {
            EXPECT_EQ(E_BROKEN_BARRIER_EXCEPTION, answers[i]) << "thread " << i;
        }
    }
    EXPECT_EQ(1, howManyRanOut) << "exactly one of them is the one that ran out";

    Boolean broken = false;
    EXPECT_EQ(NOERROR, barrier->IsBroken(broken));
    EXPECT_TRUE(broken) << "the round was begun and not seen out";

    // A broken barrier answers every later wait so, until it is reset.
    Integer index = -1;
    EXPECT_EQ(E_BROKEN_BARRIER_EXCEPTION, barrier->Await(index));
    EXPECT_EQ(E_BROKEN_BARRIER_EXCEPTION,
            barrier->Await(200, millis, index));

    EXPECT_EQ(NOERROR, barrier->Reset());
    broken = true;
    EXPECT_EQ(NOERROR, barrier->IsBroken(broken));
    EXPECT_FALSE(broken) << "reset, it is as good as new";

    // And as good as new it is gone through again: two threads come to it, and
    // this thread is the last of the three.
    std::atomic<Integer> goneOn(0);

    class LateComer
        : public Thread
    {
    public:
        LateComer(
            /* [in] */ ICyclicBarrier* barrier,
            /* [in] */ std::atomic<Integer>* goneOn)
            : mBarrier(barrier)
            , mGoneOn(goneOn)
        {}

        ECode Run() override
        {
            Integer index = -1;
            if (FAILED(mBarrier->Await(index))) {
                return E_FAILED_EXCEPTION;
            }
            (*mGoneOn)++;
            return NOERROR;
        }

    private:
        ICyclicBarrier* mBarrier;
        std::atomic<Integer>* mGoneOn;
    };

    std::vector<AutoPtr<LateComer>> late;
    for (Integer i = 0; i < PARTIES - 1; i++) {
        AutoPtr<LateComer> comer = new LateComer(barrier, &goneOn);
        comer->Constructor();
        ASSERT_EQ(NOERROR, comer->Start());
        late.push_back(comer);
    }
    // Which place this thread came to is whichever it is: the two others were
    // given no head start, so any of the three may be the last to come.
    Integer mine = -1;
    EXPECT_EQ(NOERROR, barrier->Await(mine));
    EXPECT_LE(0, mine);
    EXPECT_LT(mine, PARTIES);
    for (AutoPtr<LateComer>& comer : late) {
        ASSERT_EQ(NOERROR, comer->Join(10000));
    }
    EXPECT_EQ(PARTIES - 1, goneOn.load()) << "every one of them went on";
}

/** Reset while threads are waiting breaks the round they were waiting out. */
TEST(CyclicBarrierTest, ResetBreaksTheRoundThatIsBeingWaitedOut)
{
    AutoPtr<ICyclicBarrier> barrier = NewBarrier(2);
    ASSERT_TRUE(nullptr != barrier.Get());

    ECode answered = NOERROR;

    class Comer
        : public Thread
    {
    public:
        Comer(
            /* [in] */ ICyclicBarrier* barrier,
            /* [out] */ ECode* answered)
            : mBarrier(barrier)
            , mAnswered(answered)
        {}

        ECode Run() override
        {
            Integer index = -1;
            *mAnswered = mBarrier->Await(index);
            return NOERROR;
        }

    private:
        ICyclicBarrier* mBarrier;
        ECode* mAnswered;
    };

    AutoPtr<Comer> comer = new Comer(barrier, &answered);
    comer->Constructor();
    ASSERT_EQ(NOERROR, comer->Start());

    // Given a moment for it to be waiting, and then told to start over.
    Thread::Sleep(300, 0);
    Integer waiting = -1;
    EXPECT_EQ(NOERROR, barrier->GetNumberWaiting(waiting));
    EXPECT_EQ(1, waiting);

    EXPECT_EQ(NOERROR, barrier->Reset());
    ASSERT_EQ(NOERROR, comer->Join(10000))
            << "the thread waiting at it was answered and did not wait for ever";
    EXPECT_EQ(E_BROKEN_BARRIER_EXCEPTION, answered)
            << "the round it was waiting out was broken";

    // And the next round starts from nothing: two threads come to it - this
    // one and another - and both of them go on.
    waiting = -1;
    EXPECT_EQ(NOERROR, barrier->GetNumberWaiting(waiting));
    EXPECT_EQ(0, waiting);

    ECode answeredAgain = E_FAILED_EXCEPTION;
    AutoPtr<Comer> again = new Comer(barrier, &answeredAgain);
    again->Constructor();
    ASSERT_EQ(NOERROR, again->Start());

    Integer index = -1;
    EXPECT_EQ(NOERROR, barrier->Await(index));
    ASSERT_EQ(NOERROR, again->Join(10000));
    EXPECT_EQ(NOERROR, answeredAgain);
}

/** Nothing to count the time in is refused, the way the rest of this package
 * refuses it. */
TEST(CyclicBarrierTest, NothingToCountTheTimeInIsRefused)
{
    AutoPtr<ICyclicBarrier> barrier = NewBarrier(2);
    ASSERT_TRUE(nullptr != barrier.Get());

    Integer index = -1;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            barrier->Await(1, nullptr, index));
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
