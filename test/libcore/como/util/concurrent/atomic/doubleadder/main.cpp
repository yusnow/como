/**
 * What is asked of a running total of doubles that many threads may add to at
 * once: CDoubleAdder, the counterpart of
 * java.util.concurrent.atomic.DoubleAdder.
 *
 * What is asked here is what it was made for - that nothing added by anybody
 * is lost when many threads add at once - and what it is not made for - a
 * total that is right at every single moment.
 */
#include <como/core/Thread.h>
#include "como.util.concurrent.CCyclicBarrier.h"
#include "como.util.concurrent.ICyclicBarrier.h"
#include "como.util.concurrent.atomic.CDoubleAdder.h"
#include "como.util.concurrent.atomic.IDoubleAdder.h"
#include <comosp.h>
#include <test/gtest.h>

using namespace como;
using como::core::IID_IThread;
using como::core::Thread;
using como::util::concurrent::CCyclicBarrier;
using como::util::concurrent::ICyclicBarrier;
using como::util::concurrent::IID_ICyclicBarrier;
using como::util::concurrent::atomic::CDoubleAdder;
using como::util::concurrent::atomic::IDoubleAdder;
using como::util::concurrent::atomic::IID_IDoubleAdder;

static AutoPtr<IDoubleAdder> NewAdder()
{
    AutoPtr<IDoubleAdder> adder;
    CDoubleAdder::New(IID_IDoubleAdder, (IInterface**)&adder);
    return adder;
}

/** What is asked of one the moment it is made. */
TEST(DoubleAdderTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IDoubleAdder> adder = NewAdder();
    ASSERT_TRUE(nullptr != adder.Get());

    Double sum = -1.0;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(0.0, sum);

    Boolean zero = false;
    EXPECT_EQ(NOERROR, adder->IsZero(zero));
    EXPECT_TRUE(zero);
}

/** What is added is what it comes to. */
TEST(DoubleAdderTest, WhatIsAddedIsWhatItComesTo)
{
    AutoPtr<IDoubleAdder> adder = NewAdder();
    ASSERT_TRUE(nullptr != adder.Get());

    EXPECT_EQ(NOERROR, adder->Add(1.5));
    EXPECT_EQ(NOERROR, adder->Add(2.25));

    Double sum = 0.0;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(3.75, sum);

    // Taking away is adding a number that is less than nothing.
    EXPECT_EQ(NOERROR, adder->Add(-0.75));
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(3.0, sum);
}

/** What is asked for and taken away at once is what java's sumThenReset is. */
TEST(DoubleAdderTest, WhatIsAskedForAndTakenAwayAtOnce)
{
    AutoPtr<IDoubleAdder> adder = NewAdder();
    ASSERT_TRUE(nullptr != adder.Get());

    EXPECT_EQ(NOERROR, adder->Add(2.5));

    Double sum = 0.0;
    EXPECT_EQ(NOERROR, adder->SumThenReset(sum));
    EXPECT_EQ(2.5, sum);

    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(0.0, sum) << "the total is nothing afterwards";

    Boolean zero = false;
    EXPECT_EQ(NOERROR, adder->IsZero(zero));
    EXPECT_TRUE(zero);

    // Taking it away without being told what it was is the same thing.
    EXPECT_EQ(NOERROR, adder->Add(1.25));
    EXPECT_EQ(NOERROR, adder->Reset());
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(0.0, sum);
}

/** A thread that adds to the same total as everybody else, over and over. */
class Adder
    : public Thread
{
public:
    ECode Run() override
    {
        // Everybody starts at the same moment, and not as they happen to be
        // made: a thread that was made and ran out before the next one was
        // made never meets it, and what is being asked about here is threads
        // that are adding at one and the same time.
        Integer index = -1;
        sGate->Await(index);
        for (Integer i = 0; i < sTimes; i++) {
            sAdder->Add(sEach);
        }
        return NOERROR;
    }

    static IDoubleAdder* sAdder;
    static ICyclicBarrier* sGate;
    static Integer sTimes;
    static Double sEach;
};

IDoubleAdder* Adder::sAdder = nullptr;
ICyclicBarrier* Adder::sGate = nullptr;
Integer Adder::sTimes = 0;
Double Adder::sEach = 0.0;

/** Many threads adding at once lose nothing. */
TEST(DoubleAdderTest, ManyThreadsAddingAtOnceLoseNothing)
{
    // More threads than there are slots to give them: a thread is given a
    // slot of its own, and only when there are more threads than slots do two
    // of them add to the same one - which is the case in which adding has to
    // be done in one step, and the one this asks about.
    const Integer THREADS = 48;
    const Integer TIMES = 5000;
    const Double EACH = 0.5;

    AutoPtr<IDoubleAdder> adder = NewAdder();
    ASSERT_TRUE(nullptr != adder.Get());

    AutoPtr<ICyclicBarrier> gate;
    ASSERT_EQ(NOERROR, CCyclicBarrier::New(THREADS, IID_ICyclicBarrier,
            (IInterface**)&gate));

    Adder::sAdder = adder.Get();
    Adder::sGate = gate.Get();
    Adder::sTimes = TIMES;
    Adder::sEach = EACH;

    std::vector<AutoPtr<Adder>> adders;
    for (Integer i = 0; i < THREADS; i++) {
        AutoPtr<Adder> one = new Adder();
        one->Constructor();
        ASSERT_EQ(NOERROR, one->Start());
        adders.push_back(one);
    }
    for (AutoPtr<Adder>& one : adders) {
        ASSERT_EQ(NOERROR, one->Join(60000));
    }

    Double sum = 0.0;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ((Double)THREADS * TIMES * EACH, sum)
            << "nothing anybody added was lost";

    // And it is not the total of one single moment while others are adding:
    // what is asked here is only that it is whole when they have stopped.
    Boolean zero = false;
    EXPECT_EQ(NOERROR, adder->IsZero(zero));
    EXPECT_FALSE(zero);
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
