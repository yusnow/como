/**
 * What is asked of a barrier that a number of threads come to and that goes on
 * to the next round when every one of them has come: CPhaser, the counterpart
 * of java.util.concurrent.Phaser.
 *
 * Every number here that says what java answers was run on a JDK on this
 * machine first (/home/xilong/hd8t/tmp/jprobe/Ph.java, Ph2.java, Ph3.java),
 * including the ones about a family of them and the ones about what is refused;
 * the numbers in the waiting cases are this machine's, not java's.
 *
 * What java leaves to a subclass - onAdvance, asked at the end of every round -
 * is not here, so what is asked of it is what java's own answer would have
 * been: it is over once no thread is counted in any more.
 */
#include "como.util.concurrent.CPhaser.h"
#include "como.util.concurrent.IPhaser.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.CTimeUnit.h"
#include <como/core/Thread.h>
#include "como.core.IInteger.h"
#include <comosp.h>
#include <test/gtest.h>

#include <chrono>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

using namespace como;
using como::core::IInteger;
using como::core::Thread;
using como::util::concurrent::CPhaser;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::E_TIMEOUT_EXCEPTION;
using como::util::concurrent::IID_IPhaser;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::IPhaser;
using como::util::concurrent::ITimeUnit;

static AutoPtr<IPhaser> NewPhaser()
{
    AutoPtr<IPhaser> phaser;
    CPhaser::New(IID_IPhaser, (IInterface**)&phaser);
    return phaser;
}

static AutoPtr<IPhaser> NewPhaser(
    /* [in] */ Integer parties)
{
    AutoPtr<IPhaser> phaser;
    CPhaser::New(parties, IID_IPhaser, (IInterface**)&phaser);
    return phaser;
}

static AutoPtr<IPhaser> NewPhaser(
    /* [in] */ IPhaser* parent)
{
    AutoPtr<IPhaser> phaser;
    CPhaser::New(parent, IID_IPhaser, (IInterface**)&phaser);
    return phaser;
}

static AutoPtr<IPhaser> NewPhaser(
    /* [in] */ IPhaser* parent,
    /* [in] */ Integer parties)
{
    AutoPtr<IPhaser> phaser;
    CPhaser::New(parent, parties, IID_IPhaser, (IInterface**)&phaser);
    return phaser;
}

static AutoPtr<ITimeUnit> NewMilliseconds()
{
    AutoPtr<ITimeUnit> unit;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&unit);
    return unit;
}

static Long MillisecondsSince(
    /* [in] */ std::chrono::steady_clock::time_point since)
{
    return (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - since).count();
}

/** What a phaser is asked for, in the order
 * phase / counted in / come / not come / over. */
static void Ask(
    /* [in] */ IPhaser* phaser,
    /* [out] */ Integer& phase,
    /* [out] */ Integer& parties,
    /* [out] */ Integer& arrived,
    /* [out] */ Integer& unarrived,
    /* [out] */ Boolean& over)
{
    ASSERT_EQ(NOERROR, phaser->GetPhase(phase));
    ASSERT_EQ(NOERROR, phaser->GetRegisteredParties(parties));
    ASSERT_EQ(NOERROR, phaser->GetArrivedParties(arrived));
    ASSERT_EQ(NOERROR, phaser->GetUnarrivedParties(unarrived));
    ASSERT_EQ(NOERROR, phaser->IsTerminated(over));
}

//-------------------------------------------------------------------------

/**
 * What one is asked for the moment it is made: it waits for no thread until
 * threads are counted in, and it is the head of a family of its own.
 */
TEST(PhaserTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IPhaser> phaser = NewPhaser();
    ASSERT_TRUE(nullptr != phaser.Get());

    Integer phase = -1, parties = -1, arrived = -1, unarrived = -1;
    Boolean over = true;
    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(0, phase);
    EXPECT_EQ(0, parties);
    EXPECT_EQ(0, arrived);
    EXPECT_EQ(0, unarrived);
    EXPECT_FALSE(over);

    // One made with no parent is the head of its own family, and has no parent
    // to answer for.
    AutoPtr<IPhaser> parent;
    EXPECT_EQ(NOERROR, phaser->GetParent(parent));
    EXPECT_TRUE(nullptr == parent);
    AutoPtr<IPhaser> root;
    EXPECT_EQ(NOERROR, phaser->GetRoot(root));
    EXPECT_TRUE(phaser.Get() == root.Get());

    // One made for three threads waits for three.
    AutoPtr<IPhaser> three = NewPhaser(3);
    ASSERT_TRUE(nullptr != three.Get());
    Ask(three, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(0, phase);
    EXPECT_EQ(3, parties);
    EXPECT_EQ(0, arrived);
    EXPECT_EQ(3, unarrived);
    EXPECT_FALSE(over);

    // One made for less than no thread, or for more than java counts, is
    // refused at the making of it.
    EXPECT_TRUE(nullptr == NewPhaser(-1).Get());
    EXPECT_TRUE(nullptr == NewPhaser(65536).Get());
    EXPECT_TRUE(nullptr == NewPhaser(nullptr, -1).Get());
}

/**
 * Coming to a round, and taking oneself out of the count for good: what is
 * counted, and what is answered.
 */
TEST(PhaserTest, ComingToARoundAndTakingOneselfOutOfIt)
{
    AutoPtr<IPhaser> phaser = NewPhaser(3);
    ASSERT_TRUE(nullptr != phaser.Get());

    Integer phase = -1, parties = -1, arrived = -1, unarrived = -1;
    Boolean over = true;

    // Coming answers the round that was come to, not the one that begins.
    Integer got = -1;
    EXPECT_EQ(NOERROR, phaser->Arrive(got));
    EXPECT_EQ(0, got);
    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(0, phase);
    EXPECT_EQ(3, parties);
    EXPECT_EQ(1, arrived);
    EXPECT_EQ(2, unarrived);

    got = -1;
    EXPECT_EQ(NOERROR, phaser->ArriveAndDeregister(got));
    EXPECT_EQ(0, got);
    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(2, parties);
    EXPECT_EQ(1, arrived) << "how many have come, less the one that went out";
    EXPECT_EQ(1, unarrived);

    // The last of them to come ends the round, and the next one begins.
    got = -1;
    EXPECT_EQ(NOERROR, phaser->Arrive(got));
    EXPECT_EQ(0, got);
    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(1, phase);
    EXPECT_EQ(2, parties);
    EXPECT_EQ(0, arrived);
    EXPECT_EQ(2, unarrived);
    EXPECT_FALSE(over);
}

/**
 * A round is over when every thread counted in has come, and every one of them
 * is answered with the round that begins.
 */
TEST(PhaserTest, ARoundIsOverWhenEveryThreadCountedInHasCome)
{
    AutoPtr<IPhaser> phaser = NewPhaser(3);
    ASSERT_TRUE(nullptr != phaser.Get());

    static IPhaser* sPhaser;
    sPhaser = phaser;

    class Comer
        : public Thread
    {
    public:
        Comer(
            /* [in] */ Integer who,
            /* [in] */ Integer* got)
            : mWho(who)
            , mGot(got)
        {}

        ECode Run() override
        {
            Integer mine = -1;
            ECode ec = sPhaser->ArriveAndAwaitAdvance(mine);
            if (nullptr != mGot) {
                *mGot = mine;
            }
            return ec;
        }

    private:
        Integer mWho;
        Integer* mGot;
    };

    Integer got[3] = { -1, -1, -1 };
    std::vector<AutoPtr<Thread>> threads;
    for (Integer t = 0; t < 3; t++) {
        AutoPtr<Comer> comer = new Comer(t, &got[t]);
        comer->Constructor();
        ASSERT_EQ(NOERROR, comer->Start());
        threads.push_back((Thread*)comer.Get());
    }
    for (AutoPtr<Thread>& t : threads) {
        ASSERT_EQ(NOERROR, t->Join(10000));
    }

    // Each of them is answered with the round that begins, which is one more
    // than the one they came to.
    for (Integer t = 0; t < 3; t++) {
        EXPECT_EQ(1, got[t]);
    }

    Integer phase = -1, parties = -1, arrived = -1, unarrived = -1;
    Boolean over = true;
    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(1, phase);
    EXPECT_EQ(3, parties);
    EXPECT_EQ(0, arrived);
    EXPECT_EQ(3, unarrived);
    EXPECT_FALSE(over);
}

/**
 * Taking the last thread out of the count is what makes it over: from then on
 * the number of rounds is a negative one and nothing waits for anything.
 */
TEST(PhaserTest, TakingTheLastThreadOutIsWhatMakesItOver)
{
    AutoPtr<IPhaser> phaser = NewPhaser(1);
    ASSERT_TRUE(nullptr != phaser.Get());

    Integer phase = -1, parties = -1, arrived = -1, unarrived = -1;
    Boolean over = false;

    Integer got = -1;
    EXPECT_EQ(NOERROR, phaser->ArriveAndDeregister(got));
    EXPECT_EQ(0, got) << "the round it came to, not the one that begins";

    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_TRUE(over);
    EXPECT_EQ(0, parties);
    EXPECT_EQ(0, arrived);
    EXPECT_EQ(0, unarrived);
    // What java answers as the number of the last round with the sign bit set
    // on it: the round it went on to as it went over, which is one.
    EXPECT_EQ(IInteger::MIN_VALUE + 1, phase);

    // Coming to, or being counted into, one that is over changes nothing and
    // answers a negative number.
    got = 0;
    EXPECT_EQ(NOERROR, phaser->Arrive(got));
    EXPECT_EQ(IInteger::MIN_VALUE + 1, got);
    got = 0;
    EXPECT_EQ(NOERROR, phaser->Register(got));
    EXPECT_EQ(IInteger::MIN_VALUE + 1, got);
    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(0, parties);

    // Being told to be over does not go on to another round: the number of
    // rounds is the one it was in, with the sign bit set on it.
    AutoPtr<IPhaser> told = NewPhaser(2);
    ASSERT_TRUE(nullptr != told.Get());
    EXPECT_EQ(NOERROR, told->ForceTermination());
    EXPECT_EQ(NOERROR, told->GetPhase(phase));
    EXPECT_EQ(IInteger::MIN_VALUE, phase);
    EXPECT_EQ(NOERROR, told->GetRegisteredParties(parties));
    EXPECT_EQ(2, parties) << "how many are counted in is not changed";
}

/**
 * What is refused: coming to a round there is no round to come to, counting in
 * more threads than java counts, and being told how long to wait without being
 * told how to count it.
 */
TEST(PhaserTest, WhatIsRefused)
{
    using como::core::E_ILLEGAL_STATE_EXCEPTION;
    using como::core::E_NULL_POINTER_EXCEPTION;

    // No thread is counted in, so there is no round to come to, which is what
    // java answers there as IllegalStateException.
    AutoPtr<IPhaser> phaser = NewPhaser();
    ASSERT_TRUE(nullptr != phaser.Get());
    Integer got = -1;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, phaser->Arrive(got));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, phaser->ArriveAndDeregister(got));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, phaser->ArriveAndAwaitAdvance(got));

    // Counting one in is what gives it a round to come to.
    AutoPtr<IPhaser> two = NewPhaser(1);
    ASSERT_TRUE(nullptr != two.Get());

    // Counting in a negative number of threads, and more than java counts.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, phaser->BulkRegister(-1, got));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, phaser->BulkRegister(65536, got));
    Integer parties = -1;
    EXPECT_EQ(NOERROR, phaser->GetRegisteredParties(parties));
    EXPECT_EQ(0, parties) << "nothing was counted in by any of that";

    // Being told how long to wait without being told how to count it.
    AutoPtr<ITimeUnit> unit = NewMilliseconds();
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            two->AwaitAdvanceInterruptibly(0, 10, nullptr, got));
    // Told how to count it, it waits as long as it was told and then says so.
    EXPECT_EQ(E_TIMEOUT_EXCEPTION,
            two->AwaitAdvanceInterruptibly(0, 10, unit, got));
}

/**
 * Waiting for a round that is not the one being gone through waits for nothing:
 * the round being gone through is answered instead.
 */
TEST(PhaserTest, WaitingForARoundThatIsNotTheOneBeingGoneThroughWaitsForNothing)
{
    AutoPtr<IPhaser> phaser = NewPhaser(1);
    ASSERT_TRUE(nullptr != phaser.Get());

    Integer result = 0;
    EXPECT_EQ(NOERROR, phaser->AwaitAdvance(5, result));
    EXPECT_EQ(0, result) << "the round being gone through, not the one asked about";

    // A number of a round that is no round at all is answered as itself.
    result = 0;
    EXPECT_EQ(NOERROR, phaser->AwaitAdvance(-7, result));
    EXPECT_EQ(-7, result);

    // Coming ends the round, so the round asked about is over.
    Integer got = -1;
    EXPECT_EQ(NOERROR, phaser->Arrive(got));
    EXPECT_EQ(NOERROR, phaser->AwaitAdvance(0, result));
    EXPECT_EQ(1, result);
    // Asking about the round being gone through now would wait for it to be
    // over, and there is nobody else to come to it, so it is not asked.
}

/**
 * Counting threads in while a round is being gone through: how many are waited
 * for grows, and how many have not come grows with it.
 */
TEST(PhaserTest, CountingThreadsInWhileARoundIsBeingGoneThrough)
{
    AutoPtr<IPhaser> phaser = NewPhaser(2);
    ASSERT_TRUE(nullptr != phaser.Get());

    Integer phase = -1, parties = -1, arrived = -1, unarrived = -1;
    Boolean over = true;

    Integer got = -1;
    EXPECT_EQ(NOERROR, phaser->Arrive(got));
    EXPECT_EQ(NOERROR, phaser->Register(got));
    EXPECT_EQ(0, got);
    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(3, parties);
    EXPECT_EQ(1, arrived);
    EXPECT_EQ(2, unarrived);

    EXPECT_EQ(NOERROR, phaser->BulkRegister(2, got));
    EXPECT_EQ(0, got);
    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(5, parties);
    EXPECT_EQ(4, unarrived);

    // Counting in nothing at all is no error and changes nothing.
    EXPECT_EQ(NOERROR, phaser->BulkRegister(0, got));
    EXPECT_EQ(0, got);
    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(5, parties);
    EXPECT_EQ(4, unarrived);
}

/**
 * Being told to be over is answered at once by every thread that waits, and
 * how many are counted in is not changed.
 */
TEST(PhaserTest, BeingToldToBeOverIsAnsweredAtOnceByThoseWhoWait)
{
    AutoPtr<IPhaser> phaser = NewPhaser(2);
    ASSERT_TRUE(nullptr != phaser.Get());

    static IPhaser* sPhaser;
    static Integer sGot;
    static Long sWaited;
    sPhaser = phaser;
    sGot = 0;
    sWaited = -1;

    class Comer
        : public Thread
    {
    public:
        ECode Run() override
        {
            std::chrono::steady_clock::time_point before =
                    std::chrono::steady_clock::now();
            sPhaser->ArriveAndAwaitAdvance(sGot);
            sWaited = MillisecondsSince(before);
            return NOERROR;
        }
    };

    AutoPtr<Comer> comer = new Comer();
    comer->Constructor();
    ASSERT_EQ(NOERROR, comer->Start());

    // It came, and it waits for the other one.
    Thread::Sleep(200);
    Integer arrived = -1;
    EXPECT_EQ(NOERROR, phaser->GetArrivedParties(arrived));
    EXPECT_EQ(1, arrived);
    EXPECT_EQ(0, sGot) << "it has not been answered yet";

    EXPECT_EQ(NOERROR, phaser->ForceTermination());
    ASSERT_EQ(NOERROR, comer->Join(10000));

    EXPECT_EQ(IInteger::MIN_VALUE, sGot) << "a negative number of a round";
    EXPECT_GE(sWaited, 150) << "it was waiting when it was told";
    EXPECT_LT(sWaited, 10000);

    Integer phase = -1, parties = -1, unarrived = -1;
    Boolean over = false;
    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_TRUE(over);
    EXPECT_EQ(IInteger::MIN_VALUE, phase);
    EXPECT_EQ(2, parties);
}

/**
 * An interrupt ends a wait that may be interrupted, and does not end one that
 * may not: that is the one thing java's two ways of waiting are apart on.
 */
TEST(PhaserTest, AnInterruptEndsAWaitThatMayBeInterruptedAndNotOneThatMayNot)
{
    using como::core::E_INTERRUPTED_EXCEPTION;

    AutoPtr<IPhaser> phaser = NewPhaser(2);
    ASSERT_TRUE(nullptr != phaser.Get());

    static IPhaser* sPhaser;
    static ECode sEc;
    static Integer sResult;
    static Boolean sBack;
    sPhaser = phaser;
    sEc = NOERROR;
    sResult = 0;
    sBack = false;

    // One that may be interrupted.
    class InterruptibleWaiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            sEc = sPhaser->AwaitAdvanceInterruptibly(0, sResult);
            sBack = true;
            return NOERROR;
        }
    };

    AutoPtr<InterruptibleWaiter> waiter = new InterruptibleWaiter();
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    Thread::Sleep(200);
    EXPECT_FALSE(sBack) << "it is waiting";
    EXPECT_EQ(NOERROR, waiter->Interrupt());
    ASSERT_EQ(NOERROR, waiter->Join(10000));

    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sEc);
    EXPECT_TRUE(sBack);

    // One that may not: the interrupt is left alone and the wait goes on, which
    // is what java.util.concurrent.Phaser.awaitAdvance does.
    sBack = false;
    sResult = 0;
    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            sPhaser->AwaitAdvance(0, sResult);
            sBack = true;
            return NOERROR;
        }
    };

    AutoPtr<Waiter> plain = new Waiter();
    plain->Constructor();
    ASSERT_EQ(NOERROR, plain->Start());

    Thread::Sleep(200);
    EXPECT_EQ(NOERROR, plain->Interrupt());
    Thread::Sleep(300);
    EXPECT_FALSE(sBack) << "an interrupt does not end this wait";

    // Being told to be over is what ends it.
    EXPECT_EQ(NOERROR, phaser->ForceTermination());
    ASSERT_EQ(NOERROR, plain->Join(10000));
    EXPECT_TRUE(sBack);
    EXPECT_EQ(IInteger::MIN_VALUE, sResult);
}

/**
 * A wait that is told how long it may last gives up when that time is out, and
 * says so.
 */
TEST(PhaserTest, AWaitThatIsToldHowLongGivesUpWhenTheTimeIsOut)
{
    AutoPtr<ITimeUnit> unit = NewMilliseconds();

    AutoPtr<IPhaser> phaser = NewPhaser(2);
    ASSERT_TRUE(nullptr != phaser.Get());

    Integer result = 0;
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(E_TIMEOUT_EXCEPTION,
            phaser->AwaitAdvanceInterruptibly(0, 150, unit, result));
    Long waited = MillisecondsSince(before);
    EXPECT_GE(waited, 100) << "it waited as long as it was told to";
    EXPECT_LT(waited, 5000);

    // A time that is not positive is no error and no wait: it is asked once,
    // there and then.
    before = std::chrono::steady_clock::now();
    EXPECT_EQ(E_TIMEOUT_EXCEPTION,
            phaser->AwaitAdvanceInterruptibly(0, 0, unit, result));
    EXPECT_LT(MillisecondsSince(before), 100);

    // The round being over in time is answered with the round that begins, and
    // no time is waited.
    AutoPtr<IPhaser> one = NewPhaser(1);
    ASSERT_TRUE(nullptr != one.Get());
    Integer got = -1;
    EXPECT_EQ(NOERROR, one->Arrive(got));
    before = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, one->AwaitAdvanceInterruptibly(0, 5000, unit, result));
    EXPECT_EQ(1, result);
    EXPECT_LT(MillisecondsSince(before), 100);
}

/**
 * One made as a child of another is one of the threads its parent waits for,
 * and it comes to its parent when all of its own threads have come.
 */
TEST(PhaserTest, AChildIsOneOfTheThreadsItsParentWaitsFor)
{
    AutoPtr<IPhaser> root = NewPhaser();
    ASSERT_TRUE(nullptr != root.Get());

    // One made with no threads counted in is not waited for by its parent
    // yet: being counted in for the first time is what makes it so.
    AutoPtr<IPhaser> child = NewPhaser(root);
    ASSERT_TRUE(nullptr != child.Get());

    Integer phase = -1, parties = -1, arrived = -1, unarrived = -1;
    Boolean over = true;
    Ask(root, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(0, parties);

    AutoPtr<IPhaser> parent;
    EXPECT_EQ(NOERROR, child->GetParent(parent));
    EXPECT_TRUE(root.Get() == parent.Get());
    AutoPtr<IPhaser> head;
    EXPECT_EQ(NOERROR, child->GetRoot(head));
    EXPECT_TRUE(root.Get() == head.Get());

    Integer got = -1;
    EXPECT_EQ(NOERROR, child->Register(got));
    EXPECT_EQ(0, got);
    Ask(root, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(1, parties);
    EXPECT_EQ(1, unarrived);
    Ask(child, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(1, parties);
    EXPECT_EQ(1, unarrived);

    // Taking the last thread out of the child takes it out of the parent's
    // count, and a parent that is left with none is over - and so is the child,
    // for every one of a family goes over together.
    EXPECT_EQ(NOERROR, child->ArriveAndDeregister(got));
    EXPECT_EQ(0, got);
    Ask(child, phase, parties, arrived, unarrived, over);
    EXPECT_TRUE(over);
    EXPECT_EQ(0, parties);
    EXPECT_EQ(IInteger::MIN_VALUE + 1, phase);
    Ask(root, phase, parties, arrived, unarrived, over);
    EXPECT_TRUE(over);
    EXPECT_EQ(IInteger::MIN_VALUE + 1, phase);

    // A parent that still waits for a thread of its own is not over.
    AutoPtr<IPhaser> par = NewPhaser();
    ASSERT_TRUE(nullptr != par.Get());
    EXPECT_EQ(NOERROR, par->Register(got));
    AutoPtr<IPhaser> kid = NewPhaser(par);
    ASSERT_TRUE(nullptr != kid.Get());
    EXPECT_EQ(NOERROR, kid->Register(got));
    Ask(par, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(2, parties);
    EXPECT_EQ(2, unarrived);

    EXPECT_EQ(NOERROR, kid->ArriveAndDeregister(got));
    Ask(kid, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(0, parties);
    EXPECT_FALSE(over);
    Ask(par, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(1, parties);
    EXPECT_EQ(1, unarrived);
    EXPECT_FALSE(over);
}

/**
 * Three of them, one below the other: the whole family goes through its rounds
 * together, and the head of it keeps the number of rounds.
 */
TEST(PhaserTest, ThreeOfThemOneBelowTheOther)
{
    AutoPtr<IPhaser> root = NewPhaser();
    AutoPtr<IPhaser> mid = NewPhaser(root);
    AutoPtr<IPhaser> leaf = NewPhaser(mid);
    ASSERT_TRUE(nullptr != leaf.Get());

    Integer phase = -1, parties = -1, arrived = -1, unarrived = -1;
    Boolean over = true;

    // Counting a thread into the deepest one counts it into all of them: each
    // of them waits for one, and each of them is the one the one above waits
    // for.
    Integer got = -1;
    EXPECT_EQ(NOERROR, leaf->Register(got));
    EXPECT_EQ(0, got);
    Ask(root, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(1, parties);
    EXPECT_EQ(1, unarrived);
    Ask(mid, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(1, parties);
    EXPECT_EQ(1, unarrived);
    Ask(leaf, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(1, parties);
    EXPECT_EQ(1, unarrived);

    // The deepest one's thread comes: that is all of the threads the one above
    // it waits for, and all of the threads the head waits for, so the whole
    // family goes on to the next round and every thread has to come again.
    EXPECT_EQ(NOERROR, leaf->Arrive(got));
    EXPECT_EQ(0, got);
    Ask(root, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(1, phase);
    EXPECT_EQ(1, unarrived);
    EXPECT_EQ(0, arrived);
    EXPECT_FALSE(over);
    Ask(mid, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(1, phase);
    EXPECT_EQ(1, unarrived);
    Ask(leaf, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(1, phase);
    EXPECT_EQ(1, unarrived);

    // The head's own thread comes, and the round after that begins.
    EXPECT_EQ(NOERROR, root->Arrive(got));
    EXPECT_EQ(1, got);
    Ask(root, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(2, phase);
    EXPECT_EQ(1, unarrived);

    // Taking the deepest one's thread out empties them one after another, and
    // the head, being left with none, is over.
    EXPECT_EQ(NOERROR, leaf->ArriveAndDeregister(got));
    EXPECT_EQ(2, got);
    Ask(root, phase, parties, arrived, unarrived, over);
    EXPECT_TRUE(over);
    EXPECT_EQ(IInteger::MIN_VALUE + 3, phase);
    Ask(mid, phase, parties, arrived, unarrived, over);
    EXPECT_TRUE(over);
    EXPECT_EQ(IInteger::MIN_VALUE + 3, phase);
    Ask(leaf, phase, parties, arrived, unarrived, over);
    EXPECT_TRUE(over);
    EXPECT_EQ(IInteger::MIN_VALUE + 3, phase);
}

/**
 * Many rounds with many threads: every one of them comes to every round, and
 * every round is gone through once.
 */
TEST(PhaserTest, ManyRoundsWithManyThreads)
{
    const Integer THREADS = 4;
    const Integer ROUNDS = 50;

    AutoPtr<IPhaser> phaser = NewPhaser(THREADS);
    ASSERT_TRUE(nullptr != phaser.Get());

    static IPhaser* sPhaser;
    static std::mutex sGuard;
    static Integer sWrong;
    sPhaser = phaser;
    sWrong = 0;

    class Comer
        : public Thread
    {
    public:
        ECode Run() override
        {
            for (Integer round = 0; round < ROUNDS; round++) {
                Integer got = -1;
                ECode ec = sPhaser->ArriveAndAwaitAdvance(got);
                if (FAILED(ec)) {
                    return ec;
                }
                // Each round is answered with the one that begins after it,
                // which is one more than the one that was come to.
                if (got != round + 1) {
                    std::lock_guard<std::mutex> held(sGuard);
                    sWrong++;
                }
            }
            return NOERROR;
        }
    };

    std::vector<AutoPtr<Thread>> threads;
    for (Integer t = 0; t < THREADS; t++) {
        AutoPtr<Comer> comer = new Comer();
        comer->Constructor();
        ASSERT_EQ(NOERROR, comer->Start());
        threads.push_back((Thread*)comer.Get());
    }
    for (AutoPtr<Thread>& t : threads) {
        ASSERT_EQ(NOERROR, t->Join(60000));
    }

    EXPECT_EQ(0, sWrong) << "every round was answered with the one after it";

    Integer phase = -1, parties = -1, arrived = -1, unarrived = -1;
    Boolean over = true;
    Ask(phaser, phase, parties, arrived, unarrived, over);
    EXPECT_EQ(ROUNDS, phase);
    EXPECT_EQ(THREADS, parties);
    EXPECT_FALSE(over);
}


//-------------------------------------------------------------------------
// What a JDK answered, asked of this one
//
// Every row of the table below was run on a JDK on this machine first
// (/home/xilong/hd8t/tmp/jprobe/Ph38.java -> ph38.txt): a row is a number of
// calls separated by ';', and what every one of them answered. '-' is a call
// that answers nothing, a name beginning with '!' is what java raised there.
//
//   new / n:N  make one for no thread / for N threads
//   c:N        make one for N threads as a child of the one just made
//   g:0 / g:1  ask the parent / the child from here on
//   r / b:N    Register / BulkRegister      ar / ad  Arrive /
//              ArriveAndDeregister          aaa      ArriveAndAwaitAdvance
//   aa:P       AwaitAdvance                 ai:P,MS  AwaitAdvanceInterruptibly
//   ft         ForceTermination
//   ph / rp / ap / up / tm
//              GetPhase / GetRegisteredParties / GetArrivedParties /
//              GetUnarrivedParties / IsTerminated
//
// Android's own java/util/concurrent/Phaser.java carries no "Android-changed"
// mark at all, so this machine's JDK stands in for it.
//-------------------------------------------------------------------------

/** What java raised there, in java's own words. */
static std::string RefusalOf(
    /* [in] */ ECode ec)
{
    if (como::core::E_ILLEGAL_STATE_EXCEPTION == ec) {
        return "IllegalStateException";
    }
    if (como::E_ILLEGAL_ARGUMENT_EXCEPTION == ec) {
        return "IllegalArgumentException";
    }
    if (E_TIMEOUT_EXCEPTION == ec) {
        return "TimeoutException";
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

static void Append(
    /* [in,out] */ std::string& out,
    /* [in] */ ECode ec,
    /* [in] */ Integer value)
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
    /* [in,out] */ std::string& out)
{
    out += "-,";
}

/** What this one answers to the same calls, in the same shape. */
static std::string AskAsTheTableDoes(
    /* [in] */ const char* spec)
{
    std::string out;
    AutoPtr<IPhaser> ps[3];
    Integer cur = 0;
    AutoPtr<ITimeUnit> unit = NewMilliseconds();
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

        Integer got = -1;
        Boolean flag = false;
        ECode ec = NOERROR;

        if ((op == "new") || ((op.length() > 2) && (op[1] == ':')
                && (op[0] == 'n'))) {
            Integer parties = (op == "new") ? 0 : atoi(op.c_str() + 2);
            ec = (op == "new")
                    ? CPhaser::New(IID_IPhaser, (IInterface**)&ps[0])
                    : CPhaser::New(parties, IID_IPhaser, (IInterface**)&ps[0]);
            cur = 0;
            if (NOERROR == ec) {
                AppendNothing(out);
            }
            else {
                Append(out, ec, 0);
            }
        }
        else if ((op.length() > 2) && (op[1] == ':') && (op[0] == 'c')) {
            ec = CPhaser::New(ps[0], atoi(op.c_str() + 2), IID_IPhaser,
                    (IInterface**)&ps[1]);
            cur = 1;
            if (NOERROR == ec) {
                AppendNothing(out);
            }
            else {
                Append(out, ec, 0);
            }
        }
        else if ((op.length() > 2) && (op[1] == ':') && (op[0] == 'd')) {
            ec = CPhaser::New(ps[1], atoi(op.c_str() + 2), IID_IPhaser,
                    (IInterface**)&ps[2]);
            cur = 2;
            if (NOERROR == ec) {
                AppendNothing(out);
            }
            else {
                Append(out, ec, 0);
            }
        }
        else if ((op.length() > 2) && (op[1] == ':') && (op[0] == 'g')) {
            cur = atoi(op.c_str() + 2);
            AppendNothing(out);
        }
        else if (op == "r") {
            ec = ps[cur]->Register(got);
            Append(out, ec, got);
        }
        else if ((op.length() > 2) && (op[1] == ':') && (op[0] == 'b')) {
            ec = ps[cur]->BulkRegister(atoi(op.c_str() + 2), got);
            Append(out, ec, got);
        }
        else if (op == "ar") {
            ec = ps[cur]->Arrive(got);
            Append(out, ec, got);
        }
        else if (op == "ad") {
            ec = ps[cur]->ArriveAndDeregister(got);
            Append(out, ec, got);
        }
        else if (op == "aaa") {
            ec = ps[cur]->ArriveAndAwaitAdvance(got);
            Append(out, ec, got);
        }
        else if ((op.length() > 3) && (op[2] == ':') && (op[1] == 'a')
                && (op[0] == 'a')) {
            ec = ps[cur]->AwaitAdvance(atoi(op.c_str() + 3), got);
            Append(out, ec, got);
        }
        else if ((op.length() > 3) && (op[2] == ':') && (op[1] == 'i')
                && (op[0] == 'a')) {
            size_t comma = op.find(',');
            Integer phase = atoi(op.c_str() + 3);
            Long ms = (std::string::npos == comma) ? 0
                    : atoll(op.c_str() + comma + 1);
            ec = ps[cur]->AwaitAdvanceInterruptibly(phase, ms, unit,
                    got);
            Append(out, ec, got);
        }
        else if (op == "ft") {
            ec = ps[cur]->ForceTermination();
            if (NOERROR == ec) {
                AppendNothing(out);
            }
            else {
                Append(out, ec, 0);
            }
        }
        else if (op == "ph") {
            ec = ps[cur]->GetPhase(got);
            Append(out, ec, got);
        }
        else if (op == "rp") {
            ec = ps[cur]->GetRegisteredParties(got);
            Append(out, ec, got);
        }
        else if (op == "ap") {
            ec = ps[cur]->GetArrivedParties(got);
            Append(out, ec, got);
        }
        else if (op == "up") {
            ec = ps[cur]->GetUnarrivedParties(got);
            Append(out, ec, got);
        }
        else if (op == "tm") {
            ec = ps[cur]->IsTerminated(flag);
            AppendFlag(out, ec, flag);
        }
        else {
            out += "!UnknownOp,";
        }
    }
    return out;
}

/**
 * What java.util.concurrent.Phaser answers to one call after another - what is
 * counted, what is answered by coming and by being counted in, what is refused,
 * what being told to be over does, and how a family of them answers - row for
 * row. Every row was asked of a JDK on this machine first.
 */
TEST(PhaserTest, WhatAJDKAnswersToCallAfterCall)
{
    struct Row
    {
        const char* spec;
        const char* answered;
    };

    static const Row ROWS[] = {
        { "new;ph", "-,0," },
        { "new;rp", "-,0," },
        { "new;ap", "-,0," },
        { "new;up", "-,0," },
        { "new;tm", "-,false," },
        { "n:0;ph", "-,0," },
        { "n:0;rp", "-,0," },
        { "n:0;ap", "-,0," },
        { "n:0;up", "-,0," },
        { "n:0;tm", "-,false," },
        { "n:1;ph", "-,0," },
        { "n:1;rp", "-,1," },
        { "n:1;ap", "-,0," },
        { "n:1;up", "-,1," },
        { "n:1;tm", "-,false," },
        { "n:2;ph", "-,0," },
        { "n:2;rp", "-,2," },
        { "n:2;ap", "-,0," },
        { "n:2;up", "-,2," },
        { "n:2;tm", "-,false," },
        { "n:3;ph", "-,0," },
        { "n:3;rp", "-,3," },
        { "n:3;ap", "-,0," },
        { "n:3;up", "-,3," },
        { "n:3;tm", "-,false," },
        { "n:-1", "!IllegalArgumentException," },
        { "n:65536", "!IllegalArgumentException," },
        { "n:65535;ph", "-,0," },
        { "n:65535;rp", "-,65535," },
        { "n:65534;r;rp", "-,0,65535," },
        { "n:65535;r;ph", "-,!IllegalStateException,0," },
        { "n:65535;b:1;ph", "-,!IllegalStateException,0," },
        { "new;r;ph", "-,0,0," },
        { "new;r;rp", "-,0,1," },
        { "new;r;ap", "-,0,0," },
        { "new;r;up", "-,0,1," },
        { "new;r;r;rp", "-,0,0,2," },
        { "new;r;r;ph", "-,0,0,0," },
        { "new;r;r;up", "-,0,0,2," },
        { "n:1;r;rp", "-,0,2," },
        { "n:1;r;up", "-,0,2," },
        { "n:2;r;up", "-,0,3," },
        { "n:2;r;ar;ph", "-,0,0,0," },
        { "n:2;ar;r;up", "-,0,0,2," },
        { "new;b:0;ph", "-,0,0," },
        { "new;b:0;rp", "-,0,0," },
        { "new;b:0;up", "-,0,0," },
        { "new;b:-1;ph", "-,!IllegalArgumentException,0," },
        { "new;b:3;rp", "-,0,3," },
        { "new;b:3;up", "-,0,3," },
        { "new;b:3;ar;ap", "-,0,0,1," },
        { "n:1;b:2;up", "-,0,3," },
        { "n:1;b:65535;ph", "-,!IllegalStateException,0," },
        { "n:1;ar;ph", "-,0,1," },
        { "n:1;ar;ap", "-,0,0," },
        { "n:1;ar;up", "-,0,1," },
        { "n:2;ar;ph", "-,0,0," },
        { "n:2;ar;ap", "-,0,1," },
        { "n:2;ar;up", "-,0,1," },
        { "n:2;ar;ar;ph", "-,0,0,1," },
        { "n:2;ar;ar;up", "-,0,0,2," },
        { "n:2;ar;ar;ap", "-,0,0,0," },
        { "n:3;ar;ar;ar;ph", "-,0,0,0,1," },
        { "n:3;ar;ar;ar;up", "-,0,0,0,3," },
        { "new;ar;ph", "-,!IllegalStateException,0," },
        { "new;ar;ad;ph", "-,!IllegalStateException,!IllegalStateException,0," },
        { "n:1;ad;ph", "-,0,-2147483647," },
        { "n:1;ad;rp", "-,0,0," },
        { "n:1;ad;up", "-,0,0," },
        { "n:1;ad;ap", "-,0,0," },
        { "n:1;ad;tm", "-,0,true," },
        { "n:2;ad;ph", "-,0,0," },
        { "n:2;ad;rp", "-,0,1," },
        { "n:2;ad;up", "-,0,1," },
        { "n:2;ar;ad;ph", "-,0,0,1," },
        { "n:2;ar;ad;rp", "-,0,0,1," },
        { "n:2;ar;ad;tm", "-,0,0,false," },
        { "n:3;ar;ar;ad;ph", "-,0,0,0,1," },
        { "n:3;ad;ad;ad;ph", "-,0,0,0,-2147483647," },
        { "n:3;ad;ad;ad;tm", "-,0,0,0,true," },
        { "n:3;ad;ad;ad;rp", "-,0,0,0,0," },
        { "n:2;ad;ar;ph", "-,0,0,1," },
        { "n:2;ad;ad;ph", "-,0,0,-2147483647," },
        { "n:1;ad;ar;ph", "-,0,-2147483647,-2147483647," },
        { "n:1;ad;ad;ph", "-,0,-2147483647,-2147483647," },
        { "n:1;ad;r;ph", "-,0,-2147483647,-2147483647," },
        { "n:1;ad;b:2;rp", "-,0,-2147483647,0," },
        { "n:1;ad;aa:0", "-,0,-2147483647," },
        { "n:1;ad;ai:0,0", "-,0,-2147483647," },
        { "n:1;ad;aaa;ph", "-,0,-2147483647,-2147483647," },
        { "new;ft;ph", "-,-,-2147483648," },
        { "new;ft;tm", "-,-,true," },
        { "new;ft;r;ph", "-,-,-2147483648,-2147483648," },
        { "n:2;ft;ph", "-,-,-2147483648," },
        { "n:2;ft;tm", "-,-,true," },
        { "n:2;ft;rp", "-,-,2," },
        { "n:2;ft;up", "-,-,2," },
        { "n:2;ft;ap", "-,-,0," },
        { "n:2;ft;ar;ph", "-,-,-2147483648,-2147483648," },
        { "n:2;ft;ad;rp", "-,-,-2147483648,2," },
        { "n:2;ft;r;ph", "-,-,-2147483648,-2147483648," },
        { "n:2;ft;b:1;rp", "-,-,-2147483648,2," },
        { "n:2;ft;aaa;ph", "-,-,-2147483648,-2147483648," },
        { "n:2;ft;aa:0", "-,-,-2147483648," },
        { "n:2;ft;ai:0,0", "-,-,-2147483648," },
        { "n:2;ft;ft;ph", "-,-,-,-2147483648," },
        { "n:2;aa:-1", "-,-1," },
        { "n:2;aa:1", "-,0," },
        { "n:2;aa:5", "-,0," },
        { "n:2;ar;aa:1", "-,0,0," },
        { "n:2;ar;ar;aa:0", "-,0,0,1," },
        { "n:2;ar;ar;aa:-3", "-,0,0,-3," },
        { "n:2;ai:-1,0", "-,-1," },
        { "n:2;ai:1,0", "-,0," },
        { "n:2;ai:0,0", "-,!TimeoutException," },
        { "n:2;ai:0,-1", "-,!TimeoutException," },
        { "n:2;ai:0,1", "-,!TimeoutException," },
        { "n:2;ar;ai:1,0", "-,0,0," },
        { "n:2;ar;ar;ai:0,0", "-,0,0,1," },
        { "n:2;ai:5,0", "-,0," },
        { "n:1;aaa;ph", "-,1,1," },
        { "n:1;aaa;up", "-,1,1," },
        { "n:1;aaa;aaa;ph", "-,1,2,2," },
        { "n:2;ar;aaa;ph", "-,0,1,1," },
        { "n:2;ar;aaa;up", "-,0,1,2," },
        { "n:3;ar;ar;aaa;ph", "-,0,0,1,1," },
        { "n:3;ar;ar;aaa;rp", "-,0,0,1,3," },
        { "n:1;c:1;rp", "-,-,1," },
        { "n:1;c:1;g:0;rp", "-,-,-,2," },
        { "n:1;c:1;g:0;up", "-,-,-,2," },
        { "n:1;c:0;g:0;rp", "-,-,-,1," },
        { "n:1;c:0;r;g:0;rp", "-,-,0,-,2," },
        { "n:1;c:0;r;g:0;up", "-,-,0,-,2," },
        { "n:1;c:2;g:0;up", "-,-,-,2," },
        { "n:1;c:1;ar;ph", "-,-,0,0," },
        { "n:1;c:1;ar;g:0;up", "-,-,0,-,1," },
        { "n:1;c:1;ar;g:0;ar;ph", "-,-,0,-,0,1," },
        { "n:1;c:1;ar;g:0;ar;g:1;up", "-,-,0,-,0,-,1," },
        { "n:1;c:1;ar;g:0;ar;g:0;up", "-,-,0,-,0,-,2," },
        { "n:1;c:1;ad;g:0;rp", "-,-,0,-,1," },
        { "n:1;c:1;ad;g:0;ph", "-,-,0,-,0," },
        { "n:1;c:1;ad;g:0;up", "-,-,0,-,1," },
        { "n:1;c:1;ad;g:0;tm", "-,-,0,-,false," },
        { "n:1;c:1;ad;ph", "-,-,0,0," },
        { "n:2;c:1;ft;g:0;tm", "-,-,-,-,true," },
        { "n:2;c:1;ft;g:0;ph", "-,-,-,-,-2147483648," },
        { "n:2;c:1;g:0;ft;g:1;tm", "-,-,-,-,-,true," },
        { "n:2;c:1;g:0;ft;g:1;ph", "-,-,-,-,-,-2147483648," },
        { "n:1;c:1;g:0;ft;g:1;aaa;ph", "-,-,-,-,-,-2147483648,-2147483648," },
        { "n:1;c:1;g:0;ft;g:1;ar;ph", "-,-,-,-,-,-2147483648,-2147483648," },
        { "n:1;c:1;g:0;ad;g:1;ph", "-,-,-,0,-,0," },
        { "n:0;c:1;g:0;rp", "-,-,-,1," },
        { "n:0;c:1;g:0;up", "-,-,-,1," },
        { "n:0;c:1;ar;g:0;ph", "-,-,0,-,1," },
        { "n:0;c:1;ar;g:0;up", "-,-,0,-,1," },
        { "n:0;c:2;ar;ar;g:0;ph", "-,-,0,0,-,1," },
        { "n:2;c:1;g:1;r;g:0;rp", "-,-,-,0,-,3," },
        { "n:1;c:2;ar;ar;g:1;ph", "-,-,0,0,-,0," },
        { "n:1;c:2;ar;ar;g:1;up", "-,-,0,0,-,0," },
        { "n:1;c:2;ar;ar;g:1;ar;ph", "-,-,0,0,-,!IllegalStateException,0," },
        { "n:1;c:2;ar;ar;g:0;ar;ph", "-,-,0,0,-,0,1," },
        { "n:1;c:2;ar;ar;g:0;ar;g:1;up", "-,-,0,0,-,0,-,2," },
        { "n:1;c:2;ar;ar;g:0;ar;g:1;ar;ph", "-,-,0,0,-,0,-,1,1," },
        { "n:2;c:1;ar;g:1;ar;ph", "-,-,0,-,!IllegalStateException,0," },
        { "n:2;c:1;ar;g:1;ar;g:0;up", "-,-,0,-,!IllegalStateException,-,2," },
        { "n:1;c:1;ar;ar;ph", "-,-,0,!IllegalStateException,0," },
        { "n:1;c:1;g:0;ft;g:1;r;ph", "-,-,-,-,-,-2147483648,-2147483648," },
        { "n:1;c:1;g:0;ft;g:1;b:1;rp", "-,-,-,-,-,-2147483648,1," },
        { "n:1;c:1;g:0;ft;g:1;ad;g:0;rp", "-,-,-,-,-,-2147483648,-,2," },
        { "n:1;c:1;d:1;g:0;rp", "-,-,-,-,2," },
        { "n:1;c:1;d:1;g:0;up", "-,-,-,-,2," },
        { "n:1;c:1;d:1;g:1;rp", "-,-,-,-,2," },
        { "n:1;c:1;d:1;g:2;rp", "-,-,-,-,1," },
        { "n:0;c:0;d:1;g:0;rp", "-,-,-,-,1," },
        { "n:0;c:0;d:1;g:0;up", "-,-,-,-,1," },
        { "n:0;c:0;d:1;g:1;rp", "-,-,-,-,1," },
        { "n:0;c:0;d:1;ar;g:0;ph", "-,-,-,0,-,1," },
        { "n:0;c:0;d:1;ar;g:0;up", "-,-,-,0,-,1," },
        { "n:0;c:0;d:1;ar;g:2;up", "-,-,-,0,-,1," },
        { "n:0;c:0;d:1;ad;g:0;rp", "-,-,-,0,-,0," },
        { "n:0;c:0;d:1;ad;g:0;ph", "-,-,-,0,-,-2147483647," },
        { "n:0;c:0;d:1;ad;g:0;tm", "-,-,-,0,-,true," },
        { "n:0;c:0;d:2;ar;ad;g:0;rp", "-,-,-,0,0,-,1," },
        { "n:0;c:0;d:2;ar;ad;g:0;ph", "-,-,-,0,0,-,1," },
        { "n:0;c:1;d:1;ar;ar;g:0;ph", "-,-,-,0,!IllegalStateException,-,0," },
        { "n:0;c:1;d:1;ar;ar;g:1;up", "-,-,-,0,!IllegalStateException,-,1," },
        { "n:0;c:1;d:1;ar;ar;g:1;ar;g:0;ph", "-,-,-,0,!IllegalStateException,-,0,-,1," },
        { "n:1;c:1;d:1;g:2;ft;g:0;tm", "-,-,-,-,-,-,true," },
        { "n:1;c:1;d:1;g:2;ft;g:0;ph", "-,-,-,-,-,-,-2147483648," },
        { "n:1;c:1;d:1;g:2;ft;g:1;ph", "-,-,-,-,-,-,-2147483648," },
        { "n:1;c:1;d:1;g:0;ft;g:2;ar;ph", "-,-,-,-,-,-,-2147483648,-2147483648," },
        { "n:1;c:1;d:1;g:2;ar;g:1;up", "-,-,-,-,0,-,1," },
        { "n:1;c:1;d:1;g:2;ar;g:0;up", "-,-,-,-,0,-,2," },
        { "n:1;c:1;d:1;g:2;ar;g:1;ar;g:0;ph", "-,-,-,-,0,-,0,-,0," },
        { "n:1;c:1;d:1;g:2;ad;g:0;rp", "-,-,-,-,0,-,2," },
        { "n:1;c:1;d:1;g:2;ad;g:1;up", "-,-,-,-,0,-,1," },
    };

    for (const Row& row : ROWS) {
        EXPECT_EQ(std::string(row.answered), AskAsTheTableDoes(row.spec))
                << row.spec;
    }
}

//---- Threads that come one after another --------------------------------

static IPhaser* sPhaserOfTheComers = nullptr;
static Integer sWhatTheyWereAnswered[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };

class OneOfThemWhoComes
    : public Thread
{
public:
    OneOfThemWhoComes(
        /* [in] */ Integer who)
        : mWho(who)
    {}

    ECode Run() override
    {
        return sPhaserOfTheComers->ArriveAndAwaitAdvance(
                sWhatTheyWereAnswered[mWho]);
    }

private:
    Integer mWho;
};

/**
 * Every one of them is answered with the round that begins, whichever of them
 * it was that ended the one they came to: that is what a JDK answers here, and
 * it is worth saying because java's own words for it ("the arrival phase
 * number") are not what it does.
 */
TEST(PhaserTest, WhatEachOfThemIsAnsweredWhenTheyComeOneAfterAnother)
{
    for (Integer parties = 1; parties <= 4; parties++) {
        AutoPtr<IPhaser> phaser = NewPhaser(parties);
        ASSERT_TRUE(nullptr != phaser.Get());
        sPhaserOfTheComers = phaser;
        for (Integer i = 0; i < 8; i++) {
            sWhatTheyWereAnswered[i] = -1;
        }

        std::vector<AutoPtr<Thread>> threads;
        for (Integer t = 0; t < parties - 1; t++) {
            AutoPtr<OneOfThemWhoComes> comer = new OneOfThemWhoComes(t);
            comer->Constructor();
            ASSERT_EQ(NOERROR, comer->Start());
            threads.push_back((Thread*)comer.Get());
        }

        // It makes no difference which of them comes last: what is answered is
        // the round that begins, either way.
        Thread::Sleep(200);
        Integer mine = -1;
        EXPECT_EQ(NOERROR, phaser->ArriveAndAwaitAdvance(mine));
        EXPECT_EQ(1, mine) << parties << " threads";

        for (AutoPtr<Thread>& t : threads) {
            ASSERT_EQ(NOERROR, t->Join(10000));
        }
        for (Integer t = 0; t < parties - 1; t++) {
            EXPECT_EQ(1, sWhatTheyWereAnswered[t]) << parties << " threads, "
                    << "the one numbered " << t;
        }

        Integer phase = -1, counted = -1, arrived = -1, unarrived = -1;
        Boolean over = true;
        Ask(phaser, phase, counted, arrived, unarrived, over);
        EXPECT_EQ(1, phase) << parties << " threads";
        EXPECT_EQ(parties, counted);
        EXPECT_EQ(parties, unarrived);
        EXPECT_FALSE(over);
    }
}

class OneWhoWaitsWithoutComing
    : public Thread
{
public:
    ECode Run() override
    {
        return sPhaserOfTheComers->AwaitAdvance(0, sWhatTheyWereAnswered[0]);
    }
};

/**
 * One that waits for a round without coming to it: it is answered with the
 * round that begins when every thread counted in has come.
 */
TEST(PhaserTest, OneThatWaitsForARoundItDoesNotComeTo)
{
    AutoPtr<IPhaser> phaser = NewPhaser(2);
    ASSERT_TRUE(nullptr != phaser.Get());
    sPhaserOfTheComers = phaser;
    sWhatTheyWereAnswered[0] = -1;

    AutoPtr<OneWhoWaitsWithoutComing> waiter = new OneWhoWaitsWithoutComing();
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    Thread::Sleep(200);
    Integer arrived = -1;
    EXPECT_EQ(NOERROR, phaser->GetArrivedParties(arrived));
    EXPECT_EQ(0, arrived) << "waiting is not coming";

    Integer got = -1;
    EXPECT_EQ(NOERROR, phaser->Arrive(got));
    EXPECT_EQ(NOERROR, phaser->Arrive(got));
    ASSERT_EQ(NOERROR, waiter->Join(10000));

    EXPECT_EQ(1, sWhatTheyWereAnswered[0]) << "the round that begins";
    Integer phase = -1;
    EXPECT_EQ(NOERROR, phaser->GetPhase(phase));
    EXPECT_EQ(1, phase);
}

/**
 * An interrupt that is already standing is asked about only when the call
 * would have waited: the two waits that may be ended answer InterruptedException
 * and leave the phaser untouched, the two that may not wait on and keep the
 * flag, and a round that is already over is answered at once without asking
 * about the interrupt at all - which is what java does
 * (PhaserTest.java: testAwaitAdvanceInterruptibly_interruptible,
 * testAwaitAdvanceAfterInterrupt / ...BeforeInterrupt,
 * testArriveAndAwaitAdvanceAfterInterrupt / ...BeforeInterrupt).
 */
TEST(PhaserTest, AnInterruptThatIsStandingIsAskedAboutOnlyWhenItWouldHaveWaited)
{
    using como::core::E_INTERRUPTED_EXCEPTION;
    AutoPtr<ITimeUnit> millis = NewMilliseconds();
    ASSERT_TRUE(nullptr != millis.Get());

    static IPhaser* sPhaser;
    static ITimeUnit* sUnit;
    static Integer sPhase;
    static ECode sEc;
    static Integer sResult;
    static Boolean sBack;
    static Boolean sStillStanding;

    /**
     * Interrupts itself and then makes the call named by the number: 0 the
     * wait that may be ended, 1 the same with a stretch of time, 2 the wait
     * that may not be ended, 3 coming to the round and waiting.
     */
    class Standing
        : public Thread
    {
    public:
        Standing(
            /* [in] */ Integer which)
            : mWhich(which) {}

        ECode Run() override
        {
            Interrupt();
            switch (mWhich) {
                case 0:
                    sEc = sPhaser->AwaitAdvanceInterruptibly(sPhase, sResult);
                    break;
                case 1:
                    sEc = sPhaser->AwaitAdvanceInterruptibly(
                            sPhase, 2000, sUnit, sResult);
                    break;
                case 2:
                    sEc = sPhaser->AwaitAdvance(sPhase, sResult);
                    break;
                case 3:
                    sEc = sPhaser->ArriveAndAwaitAdvance(sResult);
                    break;
                case 4:
                    sEc = sPhaser->AwaitAdvanceInterruptibly(sPhase, 0, sUnit, sResult);
                    break;
                default:
                    sEc = sPhaser->AwaitAdvanceInterruptibly(sPhase, -5, sUnit, sResult);
                    break;
            }
            // IsInterrupted does not use the flag up, which is what is asked
            // here: the waits that may not be ended leave it standing.
            Boolean standing = false;
            IsInterrupted(standing);
            sStillStanding = standing;
            sBack = true;
            return NOERROR;
        }

    private:
        Integer mWhich;
    };

    // 1 and 2) The round being gone through, so the call would have waited:
    //    both of them answer InterruptedException, and nothing is counted.
    for (Integer which = 0; which < 2; which++) {
        AutoPtr<IPhaser> phaser = NewPhaser(2);
        ASSERT_TRUE(nullptr != phaser.Get());

        sPhaser = phaser;
        sUnit = millis;
        sPhase = 0;
        sEc = NOERROR;
        sResult = -1;
        sBack = false;
        sStillStanding = true;

        AutoPtr<Standing> thread = new Standing(which);
        ASSERT_EQ(NOERROR, thread->Constructor());
        ASSERT_EQ(NOERROR, thread->Start());
        ASSERT_EQ(NOERROR, thread->Join(10000))
                << "which " << which << ": an interrupt standing before the call"
                << " ends it at once instead of waiting";
        EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sEc) << "which " << which;
        EXPECT_TRUE(sBack) << "which " << which;
        EXPECT_FALSE(sStillStanding) << "which " << which
                << ": the answer used the flag up";

        Integer phase = -1;
        Integer parties = -1;
        Integer arrived = -1;
        Integer unarrived = -1;
        Boolean over = true;
        Ask(phaser, phase, parties, arrived, unarrived, over);
        EXPECT_EQ(0, phase) << "which " << which << ": the round is not over";
        EXPECT_EQ(2, parties) << "which " << which;
        EXPECT_EQ(0, arrived) << "which " << which << ": nothing was counted in";
        EXPECT_EQ(2, unarrived) << "which " << which;
        EXPECT_FALSE(over) << "which " << which;
    }

    // 6 and 7) A wait that is given no time at all: the interrupt is asked
    //    about before the time is looked at, so it answers InterruptedException
    //    and not TimeoutException (java's own two cases ask both halves).
    for (Integer which = 4; which < 6; which++) {
        AutoPtr<IPhaser> phaser = NewPhaser(2);
        ASSERT_TRUE(nullptr != phaser.Get());

        sPhaser = phaser;
        sUnit = millis;
        sPhase = 0;
        sEc = NOERROR;
        sResult = -1;
        sBack = false;
        sStillStanding = true;

        AutoPtr<Standing> thread = new Standing(which);
        ASSERT_EQ(NOERROR, thread->Constructor());
        ASSERT_EQ(NOERROR, thread->Start());
        ASSERT_EQ(NOERROR, thread->Join(10000)) << "which " << which;
        EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sEc)
                << "which " << which
                << ": an interrupt standing is asked about before the time";
        EXPECT_TRUE(sBack) << "which " << which;
        EXPECT_FALSE(sStillStanding) << "which " << which;

        Integer phase = -1;
        Integer parties = -1;
        Integer arrived = -1;
        Integer unarrived = -1;
        Boolean over = true;
        Ask(phaser, phase, parties, arrived, unarrived, over);
        EXPECT_EQ(0, phase) << "which " << which;
        EXPECT_EQ(0, arrived) << "which " << which << ": nothing was counted in";
    }

    // 3) The wait that may not be ended: it waits, and keeps the flag.
    {
        AutoPtr<IPhaser> phaser = NewPhaser(1);
        ASSERT_TRUE(nullptr != phaser.Get());

        sPhaser = phaser;
        sUnit = millis;
        sPhase = 0;
        sEc = NOERROR;
        sResult = -1;
        sBack = false;
        sStillStanding = false;

        AutoPtr<Standing> thread = new Standing(2);
        ASSERT_EQ(NOERROR, thread->Constructor());
        ASSERT_EQ(NOERROR, thread->Start());
        Thread::Sleep(200);
        EXPECT_FALSE(sBack) << "an interrupt does not end this wait";

        Integer phase = -1;
        EXPECT_EQ(NOERROR, phaser->Arrive(phase));
        ASSERT_EQ(NOERROR, thread->Join(10000));
        EXPECT_EQ(NOERROR, sEc) << "it came back normally";
        EXPECT_EQ(1, sResult) << "it was answered the round that began";
        EXPECT_TRUE(sStillStanding) << "the flag is left standing";
    }

    // 4) Coming to the round and waiting: the same, the flag is left standing.
    {
        AutoPtr<IPhaser> phaser = NewPhaser(2);
        ASSERT_TRUE(nullptr != phaser.Get());

        sPhaser = phaser;
        sUnit = millis;
        sPhase = 0;
        sEc = NOERROR;
        sResult = -1;
        sBack = false;
        sStillStanding = false;

        AutoPtr<Standing> thread = new Standing(3);
        ASSERT_EQ(NOERROR, thread->Constructor());
        ASSERT_EQ(NOERROR, thread->Start());
        Thread::Sleep(200);
        EXPECT_FALSE(sBack) << "an interrupt does not end this wait";

        Integer phase = -1;
        EXPECT_EQ(NOERROR, phaser->Arrive(phase));
        ASSERT_EQ(NOERROR, thread->Join(10000));
        EXPECT_EQ(NOERROR, sEc);
        EXPECT_EQ(1, sResult) << "it was answered the round that began";
        EXPECT_TRUE(sStillStanding) << "the flag is left standing";
    }

    // 5) The round asked about is already over: answered at once, and the
    //    interrupt is not asked about at all (the flag stays standing).
    {
        AutoPtr<IPhaser> phaser = NewPhaser(1);
        ASSERT_TRUE(nullptr != phaser.Get());

        Integer began = -1;
        EXPECT_EQ(NOERROR, phaser->Arrive(began));
        EXPECT_EQ(0, began);

        sPhaser = phaser;
        sUnit = millis;
        sPhase = began;
        sEc = NOERROR;
        sResult = -1;
        sBack = false;
        sStillStanding = false;

        AutoPtr<Standing> thread = new Standing(0);
        ASSERT_EQ(NOERROR, thread->Constructor());
        ASSERT_EQ(NOERROR, thread->Start());
        ASSERT_EQ(NOERROR, thread->Join(10000))
                << "a round that is over is answered without waiting";
        EXPECT_EQ(NOERROR, sEc) << "no interrupt was asked about";
        EXPECT_EQ(1, sResult) << "it was answered the round being gone through";
        EXPECT_TRUE(sStillStanding) << "the flag is left standing";
    }

    // 8) Over already: the call is answered at once, and the interrupt is not
    //    asked about at all (java's testAwaitAdvance1 and testAwaitAdvance4 ask
    //    what a terminated one answers; that it does not ask about the
    //    interrupt either is the other half).
    {
        AutoPtr<IPhaser> phaser = NewPhaser(2);
        ASSERT_TRUE(nullptr != phaser.Get());
        EXPECT_EQ(NOERROR, phaser->ForceTermination());

        sPhaser = phaser;
        sUnit = millis;
        sPhase = 0;
        sEc = NOERROR;
        sResult = 0;
        sBack = false;
        sStillStanding = false;

        AutoPtr<Standing> thread = new Standing(0);
        ASSERT_EQ(NOERROR, thread->Constructor());
        ASSERT_EQ(NOERROR, thread->Start());
        ASSERT_EQ(NOERROR, thread->Join(10000))
                << "one that is over is answered without waiting";
        EXPECT_EQ(NOERROR, sEc) << "no interrupt was asked about";
        EXPECT_EQ(IInteger::MIN_VALUE, sResult) << "it says that it is over";
        EXPECT_TRUE(sStillStanding) << "the flag is left standing";
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
