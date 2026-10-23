//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#include "como/core/Math.h"
#include "como/core/Thread.h"
#include "como.core.CSystem.h"
#include "como.core.CThread.h"
#include "como.core.ILong.h"
#include "como.core.ISystem.h"
#include "como.core.IThread.h"
#include "como.io.IInterruptible.h"
#include "como.util.concurrent.atomic.CAtomicBoolean.h"
#include "como.util.concurrent.atomic.IAtomicBoolean.h"
#include <comosp.h>
#include <atomic>
#include <chrono>
#include <string.h>
#include <gtest/gtest.h>

using como::core::CSystem;
using como::core::CThread;
using como::core::ILong;
using como::core::ISystem;
using como::core::IThread;
using como::core::IID_ISystem;
using como::core::IID_IThread;
using como::core::Math;
using como::String;
using como::core::Thread;
using como::core::Thread;
using como::util::concurrent::atomic::CAtomicBoolean;
using como::util::concurrent::atomic::IAtomicBoolean;
using como::util::concurrent::atomic::IID_IAtomicBoolean;

class WakupTestThread
    : public Thread
{
public:
    ECode Run() override
    {
        mDone = false;

        Thread::Sleep(60000);

        mDone = true;

        return NOERROR;
    }

public:
    Boolean mDone;
};

TEST(ThreadTest, TestThreadSleep)
{
    Integer millis = 1000;
    AutoPtr<ISystem> system;
    CSystem::New(IID_ISystem, (IInterface**)&system);
    Long start;
    system->GetCurrentTimeMillis(start);

    Thread::Sleep(millis);

    Long end;
    system->GetCurrentTimeMillis(end);
    Long elapsed = end - start;
    Long offBy = Math::Abs(elapsed - millis);
    EXPECT_TRUE(offBy <= 250);
}

TEST(ThreadTest, TestThreadSleepIllegalArguments)
{
    ECode ec = Thread::Sleep(-1);
    EXPECT_NE(ec, NOERROR);

    ec = Thread::Sleep(0, -1);
    EXPECT_NE(ec, NOERROR);

    ec = Thread::Sleep(0, 1000000);
    EXPECT_NE(ec, NOERROR);
}

TEST(ThreadTest, TestThreadWakeup)
{
    AutoPtr<WakupTestThread> t1 = new WakupTestThread();
    AutoPtr<WakupTestThread> t2 = new WakupTestThread();
    t1->Constructor();
    t2->Constructor();

    t1->Start();
    t2->Start();
    EXPECT_TRUE(!t1->mDone && !t2->mDone);

    t1->Interrupt();
    t2->Interrupt();

    Thread::Sleep(1000);
    EXPECT_TRUE(t1->mDone && t2->mDone);
}

TEST(ThreadTest, TestParkUntilUnderflowValue)
{
    AutoPtr<IThread> current;
    Thread::GetCurrentThread(&current);

    AutoPtr<IAtomicBoolean> afterPark;
    CAtomicBoolean::New(false, IID_IAtomicBoolean, (IInterface**)&afterPark);
    AutoPtr<IAtomicBoolean> wasParkedForLongTime;
    CAtomicBoolean::New(false, IID_IAtomicBoolean, (IInterface**)&wasParkedForLongTime);

    class _Thread
        : public Thread
    {
    public:
        _Thread(
            /* [in] */ IAtomicBoolean* afterPark,
            /* [in] */ IAtomicBoolean* wasParkedForLongTime,
            /* [in] */ IThread* current)
            : mAfterPark(afterPark)
            , mWasParkedForLongTime(wasParkedForLongTime)
            , mCurrent(current)
        {}

        ECode Run() override
        {
            Sleep(5000);

            Boolean value;
            if (mAfterPark->Get(value), !value) {
                mWasParkedForLongTime->Set(true);
                mCurrent->Unpark();
            }

            return NOERROR;
        }

    private:
        IAtomicBoolean* mAfterPark;
        IAtomicBoolean* mWasParkedForLongTime;
        IThread* mCurrent;
    };
    AutoPtr<_Thread> watchdog = new _Thread(afterPark, wasParkedForLongTime, current);
    watchdog->Constructor();
    watchdog->Start();

    current->ParkUntil(ILong::MIN_VALUE);
    Boolean value;
    if (wasParkedForLongTime->Get(value), value) {
        EXPECT_TRUE(false);
    }
    afterPark->Set(true);
    watchdog->Interrupt();
    watchdog->Join();
}

TEST(ThreadTest, TestThreadRestart)
{
    AutoPtr<IThread> thread;
    CThread::New(IID_IThread, (IInterface**)&thread);
    ECode ec = thread->Start();
    EXPECT_EQ(ec, NOERROR);
    ec = thread->Join();
    EXPECT_EQ(ec, NOERROR);
    ec = thread->Start();
    EXPECT_NE(ec, NOERROR);
}


// What a thread's name is asked while it is being given another one.
//
// The name is written inside AutoLock lock(this) (Thread.cpp:437) and read
// with no lock at all (:450). The reading side is two steps: the pointer is
// taken out of the field and only then counted in, so a rename that lets go
// of the name that was standing there can come between the two.
class Renamer
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < sRounds; i++) {
            SetName(0 == (i & 1) ? String("first-name-of-it")
                                 : String("second-name-of-it"));
        }
        return NOERROR;
    }

    static Integer sRounds;
};

COMO_INTERFACE_IMPL_1(Renamer, Thread, IThread);

Integer Renamer::sRounds = 0;

class NameAsker
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < Renamer::sRounds; i++) {
            String name;
            ECode ec = mAsked->GetName(name);
            if (FAILED(ec) || nullptr == name.string()) {
                sEmpty++;
                continue;
            }
            if (0 != strcmp(name.string(), "first-name-of-it") &&
                    0 != strcmp(name.string(), "second-name-of-it")) {
                sOther++;
            }
        }
        return NOERROR;
    }

    AutoPtr<IThread> mAsked;

    static std::atomic<Integer> sEmpty;
    static std::atomic<Integer> sOther;
};

COMO_INTERFACE_IMPL_1(NameAsker, Thread, IThread);

std::atomic<Integer> NameAsker::sEmpty(0);
std::atomic<Integer> NameAsker::sOther(0);

/**
 * While one thread is joining another, the object that stands for the one being
 * waited for is not held: java's join() is a wait() on that object's monitor,
 * and a wait lets go of it. Asked of a JDK on this machine
 * (/home/xilong/hd8t/tmp/tu/JoinLock.java): synchronized(b) while another
 * thread is inside b.join() is taken in 0 ms.
 *
 * Asked here through the name, because that is what this runtime has a public
 * way in: Thread::GetName() takes the same monitor.
 */
TEST(ThreadTest, AJoinDoesNotHoldTheThreadItWaitsFor)
{
    class _Sleeper
        : public Thread
    {
    public:
        ECode Run() override
        {
            Thread::Sleep(2000);
            return NOERROR;
        }
    };

    class _Joiner
        : public Thread
    {
    public:
        _Joiner(
            /* [in] */ IThread* sleeper)
            : mSleeper(sleeper)
        {}

        ECode Run() override
        {
            return mSleeper->Join();
        }

    private:
        IThread* mSleeper;
    };

    AutoPtr<_Sleeper> sleeper = new _Sleeper();
    ASSERT_EQ(NOERROR, sleeper->Constructor());
    ASSERT_EQ(NOERROR, sleeper->Start());

    // Let it get going, so that the join below is a wait and not a return.
    Thread::Sleep(100);

    AutoPtr<IThread> asThread = sleeper;
    AutoPtr<_Joiner> joiner = new _Joiner(asThread);
    ASSERT_EQ(NOERROR, joiner->Constructor());
    ASSERT_EQ(NOERROR, joiner->Start());

    // Let the joiner be inside its wait.
    Thread::Sleep(200);

    auto started = std::chrono::steady_clock::now();
    String name;
    ECode ec = sleeper->GetName(name);
    auto took = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - started).count();

    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(took < 500) << "asking the thread its name took " << took
            << " ms while another thread was joining it: a join must not hold"
            << " the thread it waits for";

    EXPECT_EQ(NOERROR, joiner->Join());
    EXPECT_EQ(NOERROR, sleeper->Join());
}

TEST(ThreadTest, WhatIsAskedOfANameWhileItIsBeingGivenAnotherOne)
{
    Renamer::sRounds = 200000;
    NameAsker::sEmpty = 0;
    NameAsker::sOther = 0;

    AutoPtr<Renamer> renamed = new Renamer();
    renamed->Constructor();
    ASSERT_EQ(NOERROR, renamed->SetName(String("first-name-of-it")));
    ASSERT_EQ(NOERROR, renamed->Start());

    const Integer ASKERS = 12;
    AutoPtr<NameAsker> askers[ASKERS];
    for (Integer i = 0; i < ASKERS; i++) {
        askers[i] = new NameAsker();
        askers[i]->Constructor();
        askers[i]->mAsked = IThread::Probe((IInterface*)(IThread*)renamed.Get());
        ASSERT_EQ(NOERROR, askers[i]->Start());
    }

    ASSERT_EQ(NOERROR, renamed->Join(120000));
    for (Integer i = 0; i < ASKERS; i++) {
        ASSERT_EQ(NOERROR, askers[i]->Join(120000));
    }

    EXPECT_EQ(0, NameAsker::sEmpty.load());
    EXPECT_EQ(0, NameAsker::sOther.load());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
