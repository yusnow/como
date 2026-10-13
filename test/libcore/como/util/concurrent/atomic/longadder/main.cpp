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

/**
 * What is asked of a running total that many threads may add to at once:
 * CLongAdder, the counterpart of java.util.concurrent.atomic.LongAdder.
 *
 * What is asked here is what it was made for - that nothing added by anybody
 * is lost when many threads add at once - and what it is not made for - a
 * total that is right at every single moment.
 */
#include <como/core/Thread.h>
#include "como.util.concurrent.atomic.CLongAdder.h"
#include "como.util.concurrent.atomic.ILongAdder.h"
#include <comosp.h>
#include <test/gtest.h>

using namespace como;
using como::core::IID_IThread;
using como::core::Thread;
using como::util::concurrent::atomic::CLongAdder;
using como::util::concurrent::atomic::ILongAdder;
using como::util::concurrent::atomic::IID_ILongAdder;

static AutoPtr<ILongAdder> NewAdder()
{
    AutoPtr<ILongAdder> adder;
    CLongAdder::New(IID_ILongAdder, (IInterface**)&adder);
    return adder;
}

/**
 * A thread that adds one to the same total as everybody else, over and over.
 */
class Adder
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < sTimes; i++) {
            sAdder->Increment();
        }
        return NOERROR;
    }

    static ILongAdder* sAdder;
    static Integer sTimes;
};

ILongAdder* Adder::sAdder = nullptr;
Integer Adder::sTimes = 0;

COMO_INTERFACE_IMPL_1(Adder, Thread, IThread);

TEST(LongAdderTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<ILongAdder> adder = NewAdder();
    ASSERT_NE(nullptr, adder.Get());

    Long sum = -1;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(0, sum);

    Boolean zero = false;
    EXPECT_EQ(NOERROR, adder->IsZero(zero));
    EXPECT_TRUE(zero);
}

TEST(LongAdderTest, WhatIsAddedIsWhatItComesTo)
{
    AutoPtr<ILongAdder> adder = NewAdder();
    ASSERT_NE(nullptr, adder.Get());

    EXPECT_EQ(NOERROR, adder->Add(5));
    EXPECT_EQ(NOERROR, adder->Add(-3));
    EXPECT_EQ(NOERROR, adder->Increment());
    EXPECT_EQ(NOERROR, adder->Increment());
    EXPECT_EQ(NOERROR, adder->Decrement());

    // Five, less three, and one more for each of the two increments and one
    // less for the decrement: three.
    Long sum = 0;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(3, sum);

    Boolean zero = false;
    EXPECT_EQ(NOERROR, adder->IsZero(zero));
    EXPECT_FALSE(zero);

    // Asking it does not take anything away.
    Long again = 0;
    EXPECT_EQ(NOERROR, adder->Sum(again));
    EXPECT_EQ(3, again);
}

TEST(LongAdderTest, MakingItNothingAgainTakesWhatWasAddedAway)
{
    AutoPtr<ILongAdder> adder = NewAdder();
    ASSERT_NE(nullptr, adder.Get());

    EXPECT_EQ(NOERROR, adder->Add(7));
    EXPECT_EQ(NOERROR, adder->Reset());

    Long sum = -1;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(0, sum);

    // What it came to is answered, and it is nothing afterwards.
    EXPECT_EQ(NOERROR, adder->Add(9));
    Long was = 0;
    EXPECT_EQ(NOERROR, adder->SumThenReset(was));
    EXPECT_EQ(9, was);

    Long after = -1;
    EXPECT_EQ(NOERROR, adder->Sum(after));
    EXPECT_EQ(0, after);
}

TEST(LongAdderTest, ManyThreadsAddingAtOnceLoseNothing)
{
    AutoPtr<ILongAdder> adder = NewAdder();
    ASSERT_NE(nullptr, adder.Get());

    const Integer THREADS = 8;
    const Integer TIMES = 20000;

    Adder::sAdder = adder;
    Adder::sTimes = TIMES;

    AutoPtr<Adder> adders[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        adders[i] = new Adder();
        adders[i]->Constructor();
        ASSERT_EQ(NOERROR, adders[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        adders[i]->Join(30000);
    }

    Long sum = 0;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ((Long)THREADS * TIMES, sum)
            << "nothing any thread added was lost";
}

/**
 * What asking it more than once costs nothing: a total that is brought
 * together is not changed by being asked, so it can be asked again and
 * again, which is what a caller watching a total does.
 */
TEST(LongAdderTest, AskingItAgainAndAgainAnswersTheSameWhileNothingIsAdded)
{
    AutoPtr<ILongAdder> adder = NewAdder();
    ASSERT_NE(nullptr, adder.Get());

    EXPECT_EQ(NOERROR, adder->Add(1234567));

    for (Integer i = 0; i < 1000; i++) {
        Long sum = 0;
        EXPECT_EQ(NOERROR, adder->Sum(sum));
        EXPECT_EQ(1234567, sum);
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
