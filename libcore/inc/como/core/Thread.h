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

#ifndef COMO_CORE_THREAD_H_
#define COMO_CORE_THREAD_H_

#include "como/core/Runnable.h"
#include "como/core/ThreadLocal.h"
#include "como/core/volatile.h"
#include "como.core.IStackTraceElement.h"
#include "como.core.IThread.h"
#include "como.core.IThreadGroup.h"
#include "como.core.IUncaughtExceptionHandler.h"
#include "como.core.ThreadStatic.Class.h"
#include "como.io.IInterruptible.h"
#include <comosp.h>

using como::io::IInterruptible;
using como::core::IUncaughtExceptionHandler;

namespace como {
namespace core {

class COM_PUBLIC Thread
    : public Runnable
    , public IThread
    , public ThreadStatic::Class
{
private:
    /** Park states */
    class ParkState {
    public:
        /** park state indicating unparked */
        static constexpr Integer UNPARKED = 1;

        /** park state indicating preemptively unparked */
        static constexpr Integer PREEMPTIVELY_UNPARKED = 2;

        /** park state indicating parked */
        static constexpr Integer PARKED = 3;
    };

public:
    COMO_INTERFACE_DECL();

    ECode Constructor();

    ECode Constructor(
        /* [in] */ IRunnable* target);

    ECode Constructor(
        /* [in] */ IRunnable* target,
        /* [in] */ const String& name);

    ECode Constructor(
        /* [in] */ IThreadGroup* group,
        /* [in] */ const String& name,
        /* [in] */ Integer priority,
        /* [in] */ Boolean daemon);

    ECode Constructor(
        /* [in] */ HANDLE peer);

    ECode BlockedOn(
        /* [in] */ IInterruptible* b) override;

    static ECode GetCurrentThread(
        /* [out] */ IThread** t);

    /**
     * Brings the thread that calls this into this runtime, so that it is one of
     * ours from here on: it may then make its own threads, take a monitor of
     * this library, and be interrupted while it waits in one.
     *
     * A thread that is one of ours already is answered as it stands, and
     * nothing is done. A thread made some other way - by std::thread, say - has
     * no NativeThread behind it and no como thread standing for it, and
     * everything in this library that locks anything says so and stops; this is
     * how it comes in.
     *
     * What is answered is held by the caller: it is a thread of this library's
     * like any other, and it is let go of like any other. Every call of this
     * that answers with a thread that was made here has to be given back with
     * DetachCurrentThread() before the calling thread ends - a thread that is
     * still on the list after it has gone is a thread the monitors wait for and
     * never hear from.
     *
     * Answers E_OUT_OF_MEMORY_ERROR when no thread can be made, and
     * E_ILLEGAL_STATE_EXCEPTION when the runtime is on its way down.
     */
    static ECode AttachCurrentThread(
        /* [out] */ AutoPtr<IThread>& thread);

    /**
     * Takes the thread that calls this off this runtime's list, and lets go of
     * the como thread that stood for it. A thread that is not one of ours, or
     * that was never attached, is not an error: nothing happens.
     *
     * Called by the thread itself, and by nobody else: what is taken away is
     * what the calling thread stands on.
     */
    static ECode DetachCurrentThread();

    static void Yield();

    static ECode Sleep(
        /* [in] */ Long millis);

    static ECode Sleep(
        /* [in] */ Long millis,
        /* [in] */ Integer nanos);

    ECode Start() override;

    ECode Run() override;

    ECode Stop() override;

    ECode Interrupt() override;

    static Boolean Interrupted();

    ECode IsInterrupted(
        /* [out] */ Boolean& interrupted) override;

    ECode Destroy() override;

    ECode IsAlive(
        /* [out] */ Boolean& alive) override;

    ECode Suspend() override;

    ECode Resume() override;

    ECode SetPriority(
        /* [in] */ Integer newPriority) override;

    ECode GetPriority(
        /* [out] */ Integer& priority) override;

    ECode SetName(
        /* [in] */ const String& name) override;

    ECode GetName(
        /* [out] */ String& name) override;

    ECode GetThreadGroup(
        /* [out] */ AutoPtr<IThreadGroup>& tg) override;

    /**
     * States the handler called when this thread ends because its work failed,
     * the way java.lang.Thread.setUncaughtExceptionHandler does. Nothing is
     * not a handler: it leaves the thread with none of its own.
     */
    ECode SetUncaughtExceptionHandler(
        /* [in] */ IUncaughtExceptionHandler* handler) override;

    /**
     * Answers the handler stated for this thread, or nothing when it has none
     * of its own.
     */
    ECode GetUncaughtExceptionHandler(
        /* [out] */ AutoPtr<IUncaughtExceptionHandler>& handler) override;

    /** Whether the thread that calls holds the monitor of obj. */
    static Boolean HoldsLockOf(
        /* [in] */ IInterface* obj);

    /** The six of java.lang.Thread's statics, as declared in ThreadClass.cdl. */
    ECode HoldsLock(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& held) override;

    ECode Enumerate(
        /* [in] */ const Array<IThread*>& threads,
        /* [out] */ Integer& count) override;

    ECode ActiveCount(
        /* [out] */ Integer& count) override;

    ECode DumpStack() override;

    ECode SetDefaultUncaughtExceptionHandler(
        /* [in] */ IUncaughtExceptionHandler* handler) override;

    ECode GetDefaultUncaughtExceptionHandler(
        /* [out] */ AutoPtr<IUncaughtExceptionHandler>& handler) override;

    /**
     * Answers the handler called for a thread that has none of its own, which
     * is what DispatchUncaughtException asks for when the thread itself has
     * none.
     */
    static AutoPtr<IUncaughtExceptionHandler> GetDefaultHandler();

    /**
     * Reports a failure of this thread's work to the handler of the thread, or
     * to the one stated for every thread, or - when neither is there - the way
     * java does with no handler at all: the stack of the thread is written out.
     * Called on the thread itself, as it ends.
     */
    void DispatchUncaughtException(
        /* [in] */ ECode error);

    ECode CountStackFrames(
        /* [out] */ Integer& frameNum) override;

    ECode Join(
        /* [in] */ Long millis) override;

    ECode Join(
        /* [in] */ Long millis,
        /* [in] */ Integer nanos) override;

    ECode Join() override;

    ECode SetDaemon(
        /* [in] */ Boolean on) override;

    ECode IsDaemon(
        /* [out] */ Boolean& daemon) override;

    ECode CheckAccess() override;

    ECode ToString(
        /* [out] */ String& desc) override;

    ECode GetContextClassLoader(
        /* [out] */ AutoPtr<IClassLoader>& loader) override;

    ECode SetContextClassLoader(
        /* [in] */ IClassLoader* cl) override;

    ECode GetStackTrace(
        /* [out, callee] */ Array<IStackTraceElement*>** trace) override;

    ECode GetId(
        /* [out] */ Long& id) override;

    ECode GetState(
        /* [out] */ ThreadState& state) override;

    ECode Unpark() override;

    ECode ParkFor(
        /* [in] */ Long nanos) override;

    ECode ParkUntil(
        /* [in] */ Long time) override;

    static Thread* From(
        /* [in] */ IThread* t);

private:
    static Integer GetNextThreadNum();

    static Long GetNextThreadID();

    static ECode Sleep(
        /* [in] */ SyncObject* lock,
        /* [in] */ Long millis,
        /* [in] */ Integer nanos);

    ECode Init(
        /* [in] */ IThreadGroup* g,
        /* [in] */ IRunnable* target,
        /* [in] */ const String& name,
        /* [in] */ Long stackSize);

    void Init2(
        /* [in] */ IThread* parent);

    ECode NativeCreate(
        /* [in] */ Thread* t,
        /* [in] */ Long stackSize,
        /* [in] */ Boolean daemon);

    void Exit();

    Boolean NativeHoldsLock(
        /* [in] */ IInterface* obj);

    static Array<IStackTraceElement*> Get_EMPTY_STACK_TRACE();

    void NativeSetName(
        /* [in] */ const String& newName);

    void NativeSetPriority(
        /* [in] */ Integer newPriority);

    ThreadState NativeGetStatus(
        /* [in] */ Boolean hasBeenStarted);

    ECode NativeInterrupt();

    static SyncObject* GetStaticLock();

public:
    /**
     * A park without a time is one that waits until somebody wakes the
     * thread; the park that is handed a time answers that there is nothing
     * left to wait for when it is handed none. LockSupport::Park is the
     * caller that needs the first of those, and the member is for it.
     */
    ECode ParkWithoutATime();

public:
    /**
     * The argument supplied to the current call to
     * como::util::concurrent::locks::LockSupport::Park.
     * Set by como::util::concurrent::locks::LockSupport::SetBlocker
     * Accessed using como::util::concurrent::locks::LockSupport::GetBlocker
     */
    VOLATILE AutoPtr<IInterface> mParkBlocker;

    // The following three initially uninitialized fields are exclusively
    // managed by class como::util::concurrent::ThreadLocalRandom. These
    // fields are used to build the high-performance PRNGs in the
    // concurrent code, and we can not risk accidental false sharing.
    // Hence, the fields are isolated with @Contended.

    /** The current seed for a ThreadLocalRandom */
    Long mThreadLocalRandomSeed;

    /** Probe hash value; nonzero if threadLocalRandomSeed initialized */
    Integer mThreadLocalRandomProbe;

    /** Secondary seed isolated from public ThreadLocalRandom sequence */
    Integer mThreadLocalRandomSecondarySeed;

private:
    /**
     * The synchronization object responsible for this thread's join/sleep/park operations.
     */
    SyncObject mLock;

    VOLATILE HANDLE mNative = 0;

    /**
     * Whether this thread was interrupted before it was made. A thread that
     * has not started has no native thread of its own to carry the flag, and
     * java's interrupt() sets it on the thread object all the same: the flag
     * is kept here until the thread asks, which is what the first
     * Thread::Interrupted() of its run does.
     */
    VOLATILE Boolean mInterruptedPending = false;

    Boolean mStarted = false;

    /**
     * Whether Start() is making this thread right now. It is said while
     * this object's monitor is held and taken back when the making is
     * over, so that a second Start() is refused in between without the
     * monitor being held for the whole of the making (see Thread::Start()).
     */
    Boolean mStarting = false;

    VOLATILE String mName;

    Integer mPriority;

    /* Whether or not the thread is a daemon thread. */
    Boolean mDaemon = false;

    /* What will be run. */
    AutoPtr<IRunnable> mTarget;

    /* The group of this thread */
    IThreadGroup* mGroup;

    /* The context ClassLoader for this thread */
    AutoPtr<IClassLoader> mContextClassLoader;

    /** The handler stated for this thread, or nothing. */
    AutoPtr<IUncaughtExceptionHandler> mUncaughtHandler;

    /** The handler called for a thread that has none of its own. */
    static AutoPtr<IUncaughtExceptionHandler> sDefaultUncaughtHandler;

    /**
     * The thread-local values used to live here, on the thread object. They live
     * with the thread now (see ThreadLocal::MapOfThisThread): a thread that came
     * in from outside has no thread object on its first call, and a value put
     * then has to be the same one that is read back afterwards.
     */

    Long mStackSize;

    Long mTid;

    VOLATILE Integer mThreadStatus = 0;

    VOLATILE AutoPtr<IInterruptible> mBlocker;

    SyncObject mBlockerLock;

    static constexpr Integer NANOS_PER_MILLI = 1000000;

    Integer mParkState = ParkState::UNPARKED;

    friend class NativeThread;
    friend class Runtime;
    friend class ThreadLocal;
};

inline Thread* Thread::From(
    /* [in] */ IThread* t) {
    return (Thread*)t;
}

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_THREAD_H_
