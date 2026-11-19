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
#include "como/core/ClassLoader.h"
#include "como/core/Thread.h"
#include "como.core.CSystem.h"
#include "como.core.CThread.h"
#include "como.core.ILong.h"
#include "como.core.ISynchronize.h"
#include "como.core.ISystem.h"
#include "libcore.h"
#include "como.core.IThread.h"
#include "como.core.ThreadStatic.Class.h"
#include "como.core.IUncaughtExceptionHandler.h"
#include "como.io.IInterruptible.h"
#include "como/util/concurrent/locks/LockSupport.h"
#include "como.util.concurrent.atomic.CAtomicBoolean.h"
#include "como.util.concurrent.atomic.IAtomicBoolean.h"
#include <comosp.h>
#include <atomic>
#include <stdio.h>
#include <sys/resource.h>
#include <chrono>
#include <string.h>
#include <gtest/gtest.h>

using como::IClassLoader;
using como::core::ClassLoader;
using como::core::IStackTraceElement;
using como::core::IUncaughtExceptionHandler;
using como::core::ThreadStatic::Class;
using como::core::CSystem;
using como::core::CThread;
using como::core::ILong;
using como::core::ISynchronize;
using como::core::E_ILLEGAL_MONITOR_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::IThreadGroup;
using como::core::E_ILLEGAL_THREAD_STATE_EXCEPTION;
using como::IObject;
using como::core::ThreadState;
using como::core::ISystem;
using como::core::IThread;
using como::core::IUncaughtExceptionHandler;
using como::core::IID_IUncaughtExceptionHandler;
using como::core::ThreadStatic::Class;
using como::core::ThreadStatic::IID_Class;
using como::core::IID_ISystem;
using como::core::IID_IThread;
using como::core::Math;
using como::String;
using como::core::Thread;
using como::core::Thread;
using como::util::concurrent::atomic::CAtomicBoolean;
using como::util::concurrent::atomic::IAtomicBoolean;
using como::util::concurrent::atomic::IID_IAtomicBoolean;
using como::util::concurrent::locks::LockSupport;

class WakupTestThread
    : public Thread
{
public:
    WakupTestThread()
        : mDone(false)
    {}

    ECode Run() override
    {
        mDone = false;

        Thread::Sleep(60000);

        mDone = true;

        return NOERROR;
    }

public:
    /**
     * An atomic and not a plain flag: it is written by the thread and read by
     * the thread that started it, which is two threads with nothing ordering
     * them (TSan reported the write in Run() against the read in TestBody() as
     * a data race, and a reader that never sees the write is a test that hangs
     * on a stale value).
     */
    std::atomic<Boolean> mDone;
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
    EXPECT_TRUE(!t1->mDone.load() && !t2->mDone.load());

    t1->Interrupt();
    t2->Interrupt();

    Thread::Sleep(1000);
    EXPECT_TRUE(t1->mDone.load() && t2->mDone.load());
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
/**
 * What the monitor of an object refuses, asked of a JDK first
 * (/home/xilong/hd8t/tmp/tu/Mon.java):
 *   notify/notifyAll/wait without holding the monitor -> IllegalMonitorState,
 *   wait(-1), wait(0,-1), wait(0,1000000) while holding -> IllegalArgument.
 *
 * The monitor used here belongs to a thread that is never started: what is
 * being asked is the monitor machinery, and a Thread is the one object of this
 * library that a test can take a monitor of through the public interfaces.
 */
/**
 * What a thread says it is doing, asked the way java asks it (Thread.getState):
 * NEW before it is started, TIMED_WAITING while it sleeps, TERMINATED after it
 * is over. A thread that runs native code is runnable in both.
 */
TEST(ThreadTest, WhatStateAThreadSaysItIsIn)
{
    AutoPtr<IThread> fresh;
    ASSERT_EQ(NOERROR, CThread::New(IID_IThread, (IInterface**)&fresh));
    ThreadState state = ThreadState::RUNNABLE;
    EXPECT_EQ(NOERROR, fresh->GetState(state));
    EXPECT_EQ(ThreadState::NEW, state) << "before it is started";

    class _Sleeper
        : public Thread
    {
    public:
        ECode Run() override
        {
            Thread::Sleep(600);
            return NOERROR;
        }
    };

    AutoPtr<_Sleeper> sleeper = new _Sleeper();
    ASSERT_EQ(NOERROR, sleeper->Constructor());
    ASSERT_EQ(NOERROR, sleeper->Start());

    ThreadState seen = ThreadState::RUNNABLE;
    for (Integer i = 0;  i < 2000;  i++) {
        ASSERT_EQ(NOERROR, sleeper->GetState(seen));
        if (ThreadState::TIMED_WAITING == seen) {
            break;
        }
        Thread::Sleep(1);
    }
    EXPECT_EQ(ThreadState::TIMED_WAITING, seen) << "while it sleeps";

    EXPECT_EQ(NOERROR, sleeper->Join());
    EXPECT_EQ(NOERROR, sleeper->GetState(seen));
    EXPECT_EQ(ThreadState::TERMINATED, seen) << "once it is over";
}

TEST(ThreadTest, WhatTheMonitorOfAnObjectRefuses)
{
    AutoPtr<IThread> thread;
    CThread::New(IID_IThread, (IInterface**)&thread);
    ASSERT_TRUE(nullptr != thread.Get());
    AutoPtr<ISynchronize> monitor = ISynchronize::Probe(thread);
    ASSERT_TRUE(nullptr != monitor.Get());

    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, monitor->Notify());
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, monitor->NotifyAll());
    EXPECT_EQ(E_ILLEGAL_MONITOR_STATE_EXCEPTION, monitor->Wait(10));

    EXPECT_EQ(NOERROR, monitor->Lock());
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, monitor->Wait(-1)) << "java asks"
            << " about the argument, not about the lock";
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, monitor->Wait(0, -1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, monitor->Wait(0, 1000000));
    EXPECT_EQ(NOERROR, monitor->Unlock());
}

/**
 * A wait lets the monitor go, and the one that takes it may wake the waiter.
 * Asked of a JDK: synchronized(o) while another thread is inside o.wait() is
 * taken in 0 ms (/home/xilong/hd8t/tmp/tu/Mon.java).
 */
class WaitingThread
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    WaitingThread(
        /* [in] */ ISynchronize* monitor)
        : mMonitor(monitor)
        , mInside(0)
        , mOutcome(0x7fffffff)
        , mHeldOnReturn(0)
        , mFlagLeft(0)
    {}

    ECode Run() override
    {
        mMonitor->Lock();
        mInside = 1;
        ECode ec = mMonitor->Wait(0);
        mOutcome = (Integer)ec;
        // What an interrupt left behind: java clears the flag it found.
        mFlagLeft = Thread::Interrupted() ? 1 : 0;
        // Still holding the monitor on the way out: that is what a wait
        // promises, and unlocking from here is how it is asked.
        mHeldOnReturn = (NOERROR == mMonitor->Unlock()) ? 1 : 0;
        return NOERROR;
    }

    ISynchronize* mMonitor;
    std::atomic<Integer> mInside;
    std::atomic<Integer> mOutcome;
    std::atomic<Integer> mHeldOnReturn;
    std::atomic<Integer> mFlagLeft;
};

COMO_INTERFACE_IMPL_1(WaitingThread, Thread, IThread);

TEST(ThreadTest, AWaitLetsTheMonitorGoAndANotifyWakesIt)
{
    AutoPtr<IThread> object;
    CThread::New(IID_IThread, (IInterface**)&object);
    ASSERT_TRUE(nullptr != object.Get());
    AutoPtr<ISynchronize> monitor = ISynchronize::Probe(object);
    ASSERT_TRUE(nullptr != monitor.Get());

    AutoPtr<WaitingThread> waiter = new WaitingThread(monitor);
    ASSERT_EQ(NOERROR, waiter->Constructor());
    ASSERT_EQ(NOERROR, waiter->Start());

    for (Integer i = 0; (i < 2000) && (0 == waiter->mInside.load()); i++) {
        Thread::Sleep(1);
    }
    ASSERT_EQ(1, waiter->mInside.load()) << "the waiter never took the monitor";

    /**
     * It is inside wait now: taking the monitor here must not wait for it.
     */
    auto started = std::chrono::steady_clock::now();
    ECode ec = monitor->Lock();
    auto took = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - started).count();
    EXPECT_EQ(NOERROR, ec);
    EXPECT_TRUE(took < 500) << "taking the monitor took " << took
            << " ms while another thread was waiting on it";

    EXPECT_EQ(NOERROR, monitor->NotifyAll());
    EXPECT_EQ(NOERROR, monitor->Unlock());

    EXPECT_EQ(NOERROR, waiter->Join());
    EXPECT_EQ((Integer)NOERROR, waiter->mOutcome.load()) << "a notify is"
            << " answered by the wait coming back with nothing to report";
    EXPECT_EQ(1, waiter->mHeldOnReturn.load()) << "the monitor is held again"
            << " when a wait is over";
}

/**
 * An interrupt ends a wait: java answers InterruptedException, leaves the
 * monitor held, and clears the flag it found (asked of a JDK:
 * interrupted, flag=false holdsMonitor=true).
 */
TEST(ThreadTest, AnInterruptEndsAWaitAndClearsWhatItFound)
{
    AutoPtr<IThread> object;
    CThread::New(IID_IThread, (IInterface**)&object);
    ASSERT_TRUE(nullptr != object.Get());
    AutoPtr<ISynchronize> monitor = ISynchronize::Probe(object);
    ASSERT_TRUE(nullptr != monitor.Get());

    AutoPtr<WaitingThread> waiter = new WaitingThread(monitor);
    ASSERT_EQ(NOERROR, waiter->Constructor());
    ASSERT_EQ(NOERROR, waiter->Start());

    for (Integer i = 0; (i < 2000) && (0 == waiter->mInside.load()); i++) {
        Thread::Sleep(1);
    }
    ASSERT_EQ(1, waiter->mInside.load());

    EXPECT_EQ(NOERROR, waiter->Interrupt());
    EXPECT_EQ(NOERROR, waiter->Join());

    EXPECT_EQ((Integer)E_INTERRUPTED_EXCEPTION, waiter->mOutcome.load());
    EXPECT_EQ(1, waiter->mHeldOnReturn.load()) << "the monitor is held when an"
            << " interrupt ends a wait";
    EXPECT_EQ(0, waiter->mFlagLeft.load()) << "and the flag it found is cleared";
}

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

/**
 * java.lang.Thread.setName(String): a name that is not there is refused with
 * NullPointerException, and an empty name is a name - setName("") is accepted
 * and getName() answers it.
 */
TEST(ThreadTest, AnEmptyNameIsANameAndNothingIsNot)
{
    AutoPtr<WakupTestThread> thread = new WakupTestThread();
    ASSERT_EQ(NOERROR, thread->Constructor());

    ASSERT_EQ(NOERROR, thread->SetName(String("")));
    String name;
    ASSERT_EQ(NOERROR, thread->GetName(name));
    EXPECT_STREQ("", name.string());

    // A name of ordinary characters still replaces it.
    ASSERT_EQ(NOERROR, thread->SetName(String("named-again")));
    ASSERT_EQ(NOERROR, thread->GetName(name));
    EXPECT_STREQ("named-again", name.string());

    // Nothing is not a name.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, thread->SetName(String()));
    ASSERT_EQ(NOERROR, thread->GetName(name));
    EXPECT_STREQ("named-again", name.string());
}

/**
 * What java.lang.Thread answers for the questions harmony's ThreadTest asks,
 * with the answers of the desktop JDK 17 for the same rows.
 *
 * Source: harmony-tests .../java/lang/ThreadTest.java (test_setPriority,
 * test_setDaemon, test_join, test_sleep, test_isAlive, test_getState,
 * test_interrupt, test_getThreadGroup, test_toString).
 */
namespace {

/** A thread that is over almost at once, for the questions about a run one. */
class QuickThread
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        return Thread::Sleep(20);
    }
};

COMO_INTERFACE_IMPL_1(QuickThread, Thread, IThread);

} // anonymous namespace

TEST(ThreadTest, WhatJavaAnswersForTheseThreadQuestions)
{
    AutoPtr<WakupTestThread> thread = new WakupTestThread();
    ASSERT_EQ(NOERROR, thread->Constructor());

    // The priority is one of the ten the Java method allows.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, thread->SetPriority(-1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, thread->SetPriority(11));
    ASSERT_EQ(NOERROR, thread->SetPriority(1));
    Integer priority = -1;
    ASSERT_EQ(NOERROR, thread->GetPriority(priority));
    EXPECT_EQ(1, priority);
    ASSERT_EQ(NOERROR, thread->SetPriority(10));
    ASSERT_EQ(NOERROR, thread->GetPriority(priority));
    EXPECT_EQ(10, priority);

    // A daemon may be asked for before the thread runs, not after.
    ASSERT_EQ(NOERROR, thread->SetDaemon(true));
    Boolean daemon = false;
    ASSERT_EQ(NOERROR, thread->IsDaemon(daemon));
    EXPECT_TRUE(daemon);

    // Waiting for a negative time is not waiting.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, thread->Join((Long)-1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, Thread::Sleep(-1));

    // A thread that has not started is not alive, is new, and interrupting it
    // leaves the flag set for the code it will run.
    Boolean alive = true;
    ASSERT_EQ(NOERROR, thread->IsAlive(alive));
    EXPECT_FALSE(alive);
    ThreadState state = ThreadState::RUNNABLE;
    ASSERT_EQ(NOERROR, thread->GetState(state));
    EXPECT_EQ(ThreadState::NEW, state);
    ASSERT_EQ(NOERROR, thread->Interrupt());
    Boolean interrupted = false;
    ASSERT_EQ(NOERROR, thread->IsInterrupted(interrupted));
    EXPECT_TRUE(interrupted);

    // Every thread belongs to a group, and every thread has a number.
    AutoPtr<IThreadGroup> group;
    ASSERT_EQ(NOERROR, thread->GetThreadGroup(group));
    EXPECT_TRUE(group != nullptr);
    Long id = 0;
    ASSERT_EQ(NOERROR, thread->GetId(id));
    EXPECT_GT(id, (Long)0);

    // What is written of it holds its name.
    String name;
    ASSERT_EQ(NOERROR, thread->GetName(name));
    String description;
    ASSERT_EQ(NOERROR, ((IObject*)(Thread*)thread.Get())->ToString(description));
    EXPECT_NE(std::string::npos, std::string(description.string()).find(name.string()));

    // Once it runs, it is alive; a daemon may no longer be asked for; once it
    // has been waited for it is terminated.
    AutoPtr<QuickThread> started = new QuickThread();
    ASSERT_EQ(NOERROR, started->Constructor());
    ASSERT_EQ(NOERROR, started->Start());
    EXPECT_EQ(E_ILLEGAL_THREAD_STATE_EXCEPTION, started->SetDaemon(true));
    ASSERT_EQ(NOERROR, started->IsAlive(alive));
    EXPECT_TRUE(alive);
    ASSERT_EQ(NOERROR, started->Join());
    ASSERT_EQ(NOERROR, started->IsAlive(alive));
    EXPECT_FALSE(alive);
    ASSERT_EQ(NOERROR, started->GetState(state));
    EXPECT_EQ(ThreadState::TERMINATED, state);
}

/**
 * What a thread tells of its own stack, and what it carries as its context
 * class loader.
 *
 * java's answers (JDK 17): a thread that has not been started has an empty
 * stack trace, a running one tells of the call it is in, and one that has
 * finished has an empty stack trace again; every thread has a context class
 * loader, one may be given to it (null among them), and what one thread is
 * given does not touch another.
 */
class StackWalker
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        sEntered = true;
        while (!sGoOn) {
            Thread::Sleep(1, 0);
        }
        return NOERROR;
    }

    static std::atomic<Boolean> sEntered;
    static std::atomic<Boolean> sGoOn;
};

COMO_INTERFACE_IMPL_1(StackWalker, Thread, IThread);

std::atomic<Boolean> StackWalker::sEntered(false);
std::atomic<Boolean> StackWalker::sGoOn(false);

/** Whether the written form of the stack holds the method named. */
static Boolean StackHolds(
    /* [in] */ Array<IStackTraceElement*> elements,
    /* [in] */ const char* method)
{
    for (Integer i = 0;  i < elements.GetLength();  i++) {
        if (nullptr == elements[i]) {
            continue;
        }
        String text;
        IObject::Probe(elements[i])->ToString(text);
        if (text.string() != nullptr
                && std::string(text.string()).find(method) != std::string::npos) {
            return true;
        }
    }
    return false;
}

TEST(ThreadTest, WhatAThreadTellsOfItsStack)
{
    // A thread that has not been started has nothing to tell.
    AutoPtr<IThread> fresh;
    ASSERT_EQ(NOERROR, CThread::New(IID_IThread, (IInterface**)&fresh));
    Array<IStackTraceElement*>* held = nullptr;
    ASSERT_EQ(NOERROR, fresh->GetStackTrace(&held));
    ASSERT_TRUE(held != nullptr);
    EXPECT_EQ(0, held->GetLength()) << "a thread that has not started told of a stack";
    delete held;

    // The thread that asks is in the stack it is told about.
    AutoPtr<IThread> self;
    ASSERT_EQ(NOERROR, Thread::GetCurrentThread((IThread**)&self));
    ASSERT_TRUE(self != nullptr);
    held = nullptr;
    ASSERT_EQ(NOERROR, self->GetStackTrace(&held));
    ASSERT_TRUE(held != nullptr);
    EXPECT_GT(held->GetLength(), 0) << "the thread that asks told of an empty stack";
    // What an element writes of itself is a frame of this process, which is
    // what java writes of one too, in this runtime's own shape.
    String one;
    ASSERT_EQ(NOERROR, IObject::Probe((*held)[0])->ToString(one));
    EXPECT_NE(std::string::npos, std::string(one.string()).find("pc")) << one.string();
    delete held;

    // A thread that has finished has nothing to tell either.
    StackWalker::sEntered = false;
    StackWalker::sGoOn = false;
    AutoPtr<StackWalker> walker = new StackWalker();
    ASSERT_EQ(NOERROR, walker->Constructor());
    ASSERT_EQ(NOERROR, walker->Start());
    for (Integer i = 0;  i < 500 && !StackWalker::sEntered;  i++) {
        Thread::Sleep(5, 0);
    }
    ASSERT_TRUE(StackWalker::sEntered) << "the thread never came into its call";

    // The stack of another thread that is running cannot be walked by this
    // runtime: java tells of that thread's frames here, and this answers an
    // empty trace rather than the asking thread's own frames - a trace of a
    // thread that was not asked about is worse than none. Recorded in
    // docs/libcore/android_tests_migration.md, section 6.120.
    held = nullptr;
    ASSERT_EQ(NOERROR, ((IThread*)(Thread*)walker.Get())->GetStackTrace(&held));
    ASSERT_TRUE(held != nullptr);
    EXPECT_EQ(0, held->GetLength()) << "another thread's stack was answered as the caller's";
    delete held;

    StackWalker::sGoOn = true;
    ASSERT_EQ(NOERROR, walker->Join(10000));

    held = nullptr;
    ASSERT_EQ(NOERROR, ((IThread*)(Thread*)walker.Get())->GetStackTrace(&held));
    ASSERT_TRUE(held != nullptr);
    EXPECT_EQ(0, held->GetLength()) << "a thread that has finished told of a stack";
    delete held;

    // The count java refuses and this one answers is the length of the same
    // stack: java's countStackFrames throws UnsupportedOperationException and
    // Android's too, which is written down in IThread.cdl; what is asked here
    // is that the two agree.
    Integer frames = -1;
    ASSERT_EQ(NOERROR, ((IThread*)(Thread*)walker.Get())->CountStackFrames(frames));
    EXPECT_EQ(0, frames);
}

TEST(ThreadTest, WhatAThreadCarriesAsItsContextClassLoader)
{
    AutoPtr<IThread> self;
    ASSERT_EQ(NOERROR, Thread::GetCurrentThread((IThread**)&self));
    ASSERT_TRUE(self != nullptr);

    AutoPtr<IClassLoader> original;
    ASSERT_EQ(NOERROR, self->GetContextClassLoader(original));

    // A thread made now inherits the one of the thread that makes it, which is
    // what java does.
    AutoPtr<IThread> other;
    ASSERT_EQ(NOERROR, CThread::New(IID_IThread, (IInterface**)&other));
    AutoPtr<IClassLoader> inherited;
    ASSERT_EQ(NOERROR, other->GetContextClassLoader(inherited));
    EXPECT_EQ(original.Get(), inherited.Get()) << "a thread did not inherit the loader";

    // What one thread is given is its own: the other one keeps what it had.
    AutoPtr<IClassLoader> system = ClassLoader::GetSystemClassLoader();
    ASSERT_TRUE(system != nullptr);
    ASSERT_EQ(NOERROR, self->SetContextClassLoader(system));
    AutoPtr<IClassLoader> mine;
    ASSERT_EQ(NOERROR, self->GetContextClassLoader(mine));
    EXPECT_EQ(system.Get(), mine.Get());
    AutoPtr<IClassLoader> theirs;
    ASSERT_EQ(NOERROR, other->GetContextClassLoader(theirs));
    EXPECT_EQ(original.Get(), theirs.Get())
            << "a loader given to one thread was found on another";
    EXPECT_EQ(NOERROR, other->SetContextClassLoader(nullptr));
    ASSERT_EQ(NOERROR, other->GetContextClassLoader(theirs));
    EXPECT_TRUE(theirs == nullptr) << "a thread given no loader still has one";
    // And the one that was given a loader still has it.
    ASSERT_EQ(NOERROR, self->GetContextClassLoader(mine));
    EXPECT_EQ(system.Get(), mine.Get());

    // A thread may be given none, which is what java allows, and then it has
    // none; put back afterwards for whatever asks next.
    ASSERT_EQ(NOERROR, self->SetContextClassLoader(nullptr));
    ASSERT_EQ(NOERROR, self->GetContextClassLoader(mine));
    EXPECT_TRUE(mine == nullptr) << "a thread given no loader still has one";
    EXPECT_EQ(NOERROR, self->SetContextClassLoader(original));
}

//--------------------------------------------------------------------------
// The statics of java.lang.Thread that this runtime has and that no case asked
// about before: holdsLock, activeCount, enumerate, dumpStack and the two pairs
// of uncaught exception handlers. They are served by CThread through the
// interface CDL sets aside for statics (como::core::ThreadStatic::Class), which
// is what is probed for here.
//
//   harmony-tests/.../java/lang/ThreadTest.java
//   test_holdsLock, test_activeCount, test_enumerate, test_dumpStack,
//   test_setUncaughtExceptionHandler, test_getUncaughtExceptionHandler,
//   test_setDefaultUncaughtExceptionHandler,
//   test_getDefaultUncaughtExceptionHandler
//--------------------------------------------------------------------------

namespace {

/** What a failing thread hands its handler: the thread, and the code it failed with. */
class NoteTaker
    : public Object
    , public IUncaughtExceptionHandler
{
public:
    COMO_INTERFACE_DECL();

    ECode UncaughtException(
        /* [in] */ IThread* t,
        /* [in] */ ECode error) override
    {
        mCalled++;
        mThread = t;
        mError = error;
        return NOERROR;
    }

    Integer mCalled = 0;
    AutoPtr<IThread> mThread;
    ECode mError = NOERROR;
};

COMO_INTERFACE_IMPL_1(NoteTaker, Object, IUncaughtExceptionHandler);

/** A thread whose work fails, which is what a handler is told about. */
class FailingThread
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(FailingThread, Thread, IThread);

/** A thread that does nothing at all, for the counts. */
class IdleThread
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        while (!sGoOn) {
            Thread::Sleep(1, 0);
        }
        return NOERROR;
    }

    static std::atomic<Boolean> sGoOn;
};

COMO_INTERFACE_IMPL_1(IdleThread, Thread, IThread);

std::atomic<Boolean> IdleThread::sGoOn(false);

/** The statics of the class, as a caller of the metadata sees them. */
como::core::ThreadStatic::Class* TheClass()
{
    AutoPtr<IThread> self;
    Thread::GetCurrentThread((IThread**)&self);
    if (nullptr == self) {
        return nullptr;
    }
    return como::core::ThreadStatic::Class::Probe(self.Get());
}

} // anonymous namespace

/** test_holdsLock: whether the thread that asks holds the monitor of an object. */
TEST(ThreadTest, WhetherTheThreadThatAsksHoldsTheMonitorOfAnObject)
{
    como::core::ThreadStatic::Class* klass = TheClass();
    ASSERT_TRUE(klass != nullptr) << "the statics of Thread are not served";

    AutoPtr<IThread> other;
    ASSERT_EQ(NOERROR, CThread::New(IID_IThread, (IInterface**)&other));
    AutoPtr<ISynchronize> monitor = ISynchronize::Probe(other);
    ASSERT_TRUE(monitor != nullptr);

    Boolean held = true;
    ASSERT_EQ(NOERROR, klass->HoldsLock(other.Get(), held));
    EXPECT_FALSE(held) << "a monitor nobody holds is said to be held";

    // Taken, it is held by the thread that took it, and not after it is let go.
    ASSERT_EQ(NOERROR, monitor->Lock());
    ASSERT_EQ(NOERROR, klass->HoldsLock(other.Get(), held));
    EXPECT_TRUE(held) << "a monitor this thread took is not said to be held";
    ASSERT_EQ(NOERROR, monitor->Unlock());
    ASSERT_EQ(NOERROR, klass->HoldsLock(other.Get(), held));
    EXPECT_FALSE(held) << "a monitor let go is still said to be held";

    // Nothing is not an object whose monitor could be held: java answers
    // NullPointerException, and this answers the refusal it has for nothing.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, klass->HoldsLock(nullptr, held));
}

/** test_activeCount, test_enumerate: the threads of the group of the caller. */
TEST(ThreadTest, HowManyThreadsAreGoingAndWhichOnesTheyAre)
{
    como::core::ThreadStatic::Class* klass = TheClass();
    ASSERT_TRUE(klass != nullptr);

    // This thread is going, so at least one is.
    Integer count = 0;
    ASSERT_EQ(NOERROR, klass->ActiveCount(count));
    EXPECT_GE(count, 1) << "the thread that asks is not counted";

    // Another one that is going is counted, and found.
    IdleThread::sGoOn = false;
    AutoPtr<IdleThread> idle = new IdleThread();
    ASSERT_EQ(NOERROR, idle->Constructor());
    ASSERT_EQ(NOERROR, idle->Start());
    for (Integer i = 0;  i < 100;  i++) {
        ASSERT_EQ(NOERROR, klass->ActiveCount(count));
        if (count >= 2) {
            break;
        }
        Thread::Sleep(5, 0);
    }
    EXPECT_GE(count, 2) << "the thread that was started is not counted";

    Array<IThread*> threads(32);
    Integer found = 0;
    ASSERT_EQ(NOERROR, klass->Enumerate(threads, found));
    EXPECT_GE(found, 2);
    EXPECT_LE(found, 32);
    Boolean sawIdle = false;
    for (Integer i = 0;  i < found;  i++) {
        ASSERT_TRUE(threads[i] != nullptr) << "a place that was said to hold a thread was empty";
        if (threads[i] == (IThread*)idle.Get()) {
            sawIdle = true;
        }
    }
    EXPECT_TRUE(sawIdle) << "the thread that was started was not among the ones found";

    // An array of no room takes nothing, and answers nothing.
    Array<IThread*> none(0);
    Integer nothing = -1;
    ASSERT_EQ(NOERROR, klass->Enumerate(none, nothing));
    EXPECT_LE(nothing, 0) << "threads were put where there was no room";

    IdleThread::sGoOn = true;
    ASSERT_EQ(NOERROR, idle->Join(10000));
}

/** test_dumpStack: writing the stack out is not a failure and does not crash. */
TEST(ThreadTest, TheStackOfTheThreadThatAsksCanBeWrittenOut)
{
    como::core::ThreadStatic::Class* klass = TheClass();
    ASSERT_TRUE(klass != nullptr);
    EXPECT_EQ(NOERROR, klass->DumpStack());
}

/** test_setUncaughtExceptionHandler, test_getUncaughtExceptionHandler. */
TEST(ThreadTest, WhatAThreadDoesWithAFailureOfItsWork)
{
    como::core::ThreadStatic::Class* klass = TheClass();
    ASSERT_TRUE(klass != nullptr);

    AutoPtr<NoteTaker> taker = new NoteTaker();
    ASSERT_TRUE(taker != nullptr);

    // A thread of its own: what is stated for it is what it answers.
    AutoPtr<FailingThread> failing = new FailingThread();
    ASSERT_EQ(NOERROR, failing->Constructor());
    ASSERT_EQ(NOERROR, failing->SetUncaughtExceptionHandler(taker.Get()));
    AutoPtr<IUncaughtExceptionHandler> stated;
    ASSERT_EQ(NOERROR, failing->GetUncaughtExceptionHandler(stated));
    EXPECT_EQ((IUncaughtExceptionHandler*)taker.Get(), stated.Get());

    // And what it answers is not what another thread answers.
    AutoPtr<IThread> other;
    ASSERT_EQ(NOERROR, CThread::New(IID_IThread, (IInterface**)&other));
    AutoPtr<IUncaughtExceptionHandler> theirs;
    ASSERT_EQ(NOERROR, other->GetUncaughtExceptionHandler(theirs));
    EXPECT_TRUE(theirs == nullptr) << "a handler stated for one thread was found on another";

    // The work of the thread fails, and the handler is told - on the thread
    // that failed, with the code it failed with.
    ASSERT_EQ(NOERROR, failing->Start());
    ASSERT_EQ(NOERROR, failing->Join(10000));
    EXPECT_EQ(1, taker->mCalled) << "the handler of the thread was not called";
    EXPECT_EQ((IThread*)failing.Get(), taker->mThread.Get());
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, taker->mError);

    // Nothing is not a handler: the thread goes back to having none of its own.
    ASSERT_EQ(NOERROR, failing->SetUncaughtExceptionHandler(nullptr));
    ASSERT_EQ(NOERROR, failing->GetUncaughtExceptionHandler(stated));
    EXPECT_TRUE(stated == nullptr);
}

/** test_setDefaultUncaughtExceptionHandler, test_getDefaultUncaughtExceptionHandler. */
TEST(ThreadTest, WhatEveryThreadDoesWithAFailureOfItsWork)
{
    como::core::ThreadStatic::Class* klass = TheClass();
    ASSERT_TRUE(klass != nullptr);

    AutoPtr<IUncaughtExceptionHandler> before;
    ASSERT_EQ(NOERROR, klass->GetDefaultUncaughtExceptionHandler(before));

    AutoPtr<NoteTaker> taker = new NoteTaker();
    AutoPtr<NoteTaker> after = new NoteTaker();
    ASSERT_EQ(NOERROR, klass->SetDefaultUncaughtExceptionHandler(taker.Get()));
    ASSERT_EQ(NOERROR, klass->GetDefaultUncaughtExceptionHandler(before));
    EXPECT_EQ((IUncaughtExceptionHandler*)taker.Get(), before.Get());

    // A thread that has no handler of its own is told through this one.
    AutoPtr<FailingThread> failing = new FailingThread();
    ASSERT_EQ(NOERROR, failing->Constructor());
    ASSERT_EQ(NOERROR, failing->Start());
    ASSERT_EQ(NOERROR, failing->Join(10000));
    EXPECT_EQ(1, taker->mCalled) << "the handler stated for every thread was not called";

    // A thread that has one of its own is told through that one instead.
    AutoPtr<FailingThread> second = new FailingThread();
    ASSERT_EQ(NOERROR, second->Constructor());
    ASSERT_EQ(NOERROR, second->SetUncaughtExceptionHandler(after.Get()));
    ASSERT_EQ(NOERROR, second->Start());
    ASSERT_EQ(NOERROR, second->Join(10000));
    EXPECT_EQ(1, taker->mCalled) << "the default handler was called for a thread with its own";
    EXPECT_EQ(1, after->mCalled) << "the handler of the thread was not called";

    // Nothing puts the default back to none, which is where it began.
    ASSERT_EQ(NOERROR, klass->SetDefaultUncaughtExceptionHandler(nullptr));
    ASSERT_EQ(NOERROR, klass->GetDefaultUncaughtExceptionHandler(before));
    EXPECT_TRUE(before == nullptr) << "a default handler was left stated";
}

namespace {

/** How many threads this process has now, from what it says of itself. */
long ThreadsNow()
{
    FILE* status = fopen("/proc/self/status", "r");
    if (nullptr == status) {
        return -1;
    }
    char line[256] = {0};
    long number = -1;
    while (fgets(line, sizeof(line), status) != nullptr) {
        if (0 == strncmp(line, "Threads:", 8)) {
            number = atol(line + 8);
            break;
        }
    }
    fclose(status);
    return number;
}

/** Puts the limit back however the case ends. */
class ThreadLimit
{
public:
    ThreadLimit()
    {
        mGot = (0 == getrlimit(RLIMIT_NPROC, &mBefore));
    }

    ~ThreadLimit()
    {
        Restore();
    }

    /** Allows no more threads than the process has right now. */
    Boolean Squeeze()
    {
        if (!mGot) {
            return false;
        }
        long now = ThreadsNow();
        if (now <= 0) {
            return false;
        }
        struct rlimit low = mBefore;
        low.rlim_cur = (rlim_t)now;
        return (0 == setrlimit(RLIMIT_NPROC, &low));
    }

    void Restore()
    {
        if (mGot && !mRestored) {
            mRestored = true;
            (void)setrlimit(RLIMIT_NPROC, &mBefore);
        }
    }

private:
    struct rlimit mBefore;
    Boolean mGot = false;
    Boolean mRestored = false;
};

}  // namespace

/**
 * A thread that the system will not make is answered as such: java throws
 * OutOfMemoryError from start() there. This one used to answer NOERROR whatever
 * came of it, so a caller that could not have a thread believed it had one and
 * waited for a run that would never happen (B327).
 *
 * The system is made to refuse a thread here by lowering what the process may
 * have to what it has: the next pthread_create fails with EAGAIN, which is the
 * same refusal a machine out of threads gives.
 */
TEST(ThreadTest, AThreadThatTheSystemWillNotMakeIsSaidSo)
{
    ThreadLimit limit;
    if (!limit.Squeeze()) {
        // The process is not allowed to lower its own limit here: nothing asked.
        return;
    }

    AutoPtr<IThread> thread;
    CThread::New(IID_IThread, (IInterface**)&thread);
    ASSERT_TRUE(thread != nullptr);
    ECode ec = thread->Start();

    // Given back at once: nothing after this runs under the squeezed limit.
    limit.Restore();

    EXPECT_EQ(E_OUT_OF_MEMORY_ERROR, ec)
            << "a thread that was not made must not answer that it was";
}

/**
 * A park that says no time is a park until somebody wakes the thread, and
 * it used to be no wait at all: LockSupport::Park handed ParkFor(0), and a
 * park asked of no nanoseconds was answered as "nothing left to wait for",
 * so a thread that asked to be parked came straight back (an algorithm
 * built on park/unpark - ConcurrentHashMap's TreeBin is one - turned into a
 * busy loop for as long as the thing it waited for was held). The untimed
 * park is its own member now, and it waits on the monitor: this asks it of
 * a thread the way LockSupport::Park does.
 *
 * The judgement is the one the old code could not pass: a thread that
 * parks while nobody unparks it stays parked, and the unpark that comes
 * later is what brings it back.
 */
TEST(ThreadTest, AParkWithoutATimeIsWaitedOutUntilSomebodyUnparks)
{
    AutoPtr<IAtomicBoolean> cameBack;
    CAtomicBoolean::New(false, IID_IAtomicBoolean, (IInterface**)&cameBack);

    class ParkedThread
        : public Thread
    {
    public:
        explicit ParkedThread(
            /* [in] */ IAtomicBoolean* cameBack)
            : mCameBack(cameBack)
        {}

        ECode Run() override
        {
            LockSupport::Park((IObject*)nullptr);
            mCameBack->Set(true);
            return NOERROR;
        }

    private:
        IAtomicBoolean* mCameBack;
    };

    AutoPtr<ParkedThread> parked = new ParkedThread(cameBack);
    parked->Constructor();
    parked->Start();

    // Long enough that a busy loop of the old kind would have turned it
    // tens of thousands of times, and short enough that the test is quick.
    Thread::Sleep(2000);

    Boolean value;
    cameBack->Get(value);
    EXPECT_FALSE(value) << "a park with nobody to unpark it did not wait";

    // Only now, with the thread shown to have stayed parked through the
    // window, is the unpark sent; what the thread does after it comes back
    // is not part of the question.
    parked->Unpark();
    parked->Join(10000);

    cameBack->Get(value);
    EXPECT_TRUE(value) << "an unpark did not bring the parked thread back";
}
