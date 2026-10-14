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
#include <mutex>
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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
