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

#include "como/core/CThread.h"
#include "como/core/AutoLock.h"
#include "como/core/CStackTrace.h"
#include "como/core/NativeMonitor.h"
#include "como/core/NativeMutex.h"
#include "como/core/NativeObject.h"
#include "como/core/NativeRuntime.h"
#include "como/core/NativeThread.h"
#include "como/core/NativeThreadList.h"
#include "como/core/SyncObject.h"
#include "como/core/System.h"
#include "como/core/Thread.h"
#include "como/core/ThreadGroup.h"
#include "como.core.ILong.h"
#include "como.core.IStackTrace.h"
#include <chrono>
#include <thread>
#include <unwind.h>

namespace como {
namespace core {

using como::core::ThreadStatic::IID_Class;

COMO_INTERFACE_IMPL_2(Thread, Runnable, IThread, Class);

Integer Thread::GetNextThreadNum()
{
    static Integer sThreadInitNumber = 0;
    AutoLock lock(GetStaticLock());
    return sThreadInitNumber++;
}

Long Thread::GetNextThreadID()
{
    static Long sThreadSeqNumber = 0;
    AutoLock lock(GetStaticLock());
    return ++sThreadSeqNumber;
}

ECode Thread::BlockedOn(
    /* [in] */ IInterruptible* b)
{
    AutoLock lock(mBlockerLock);

    VOLATILE_SET(mBlocker, b);
    return NOERROR;
}

ECode Thread::AttachCurrentThread(
    /* [out] */ AutoPtr<IThread>& thread)
{
    thread = nullptr;

    NativeRuntime* runtime = NativeRuntime::Current();
    if (nullptr == runtime) {
        /**
         * There is nothing to be brought into: a runtime on its way down takes
         * no more threads, and one that was never started has no list to be put
         * on. Said as a state that is not right for it, which is what it is.
         */
        return E_ILLEGAL_STATE_EXCEPTION;
    }

    NativeThread* self = NativeThread::Current();
    if (nullptr == self) {
        /**
         * A thread this library has never been told about: it is brought in
         * here, and given a como thread of its own in the same breath. That is
         * what makes it able to take a monitor and to be interrupted while it
         * waits in one - both of which need a thread id to write down, and a
         * thread this library knows nothing about has none.
         */
        self = NativeThread::Attach(String("attached"), false, nullptr, true);
        if (nullptr == self) {
            return E_OUT_OF_MEMORY_ERROR;
        }
    }
    else if (!self->HasPeer()) {
        /**
         * One of ours already, but without a thread object - the main thread is
         * brought in that way at startup, and gets its own a moment later. A
         * caller that asks here is answered with one made now.
         */
        if (runtime->IsShuttingDown(self)) {
            return E_ILLEGAL_STATE_EXCEPTION;
        }
        ECode ec = self->CreatePeer(String("attached"), false,
                                    runtime->GetMainThreadGroup());
        if (FAILED(ec)) {
            return ec;
        }
    }

    thread = self->GetPeerThread();
    return NOERROR;
}

ECode Thread::DetachCurrentThread()
{
    NativeThread* self = NativeThread::Current();
    if (nullptr == self) {
        // Not one of ours: nothing to take off, and nothing to say about it.
        return NOERROR;
    }

    NativeRuntime* runtime = NativeRuntime::Current();
    if (nullptr == runtime) {
        return NOERROR;
    }

    /**
     * The whole of what it takes to leave: the list forgets this thread, the
     * como thread that stood for it is told its thread is over (and leaves the
     * group it was put in), the monitors that have it written down as an owner
     * are told it is gone, and the slot this thread is found in is cleared
     * before anything is freed.
     */
    runtime->GetThreadList()->Unregister(self);
    return NOERROR;
}

ECode Thread::GetCurrentThread(
    /* [out] */ IThread** t)
{
    VALIDATE_NOT_NULL(t);

    // Not every thread that asks is one that was made here. A thread made
    // some other way has no como thread standing behind it, and asking for
    // one is answered as there being none - which is what the ones that ask
    // are looked at for - rather than by reading the peer of nothing at all,
    // which is what this used to do and which took the whole process down.
    NativeThread* self = NativeThread::Current();
    Thread* tPeer = (nullptr != self) ? self->GetPeerThread() : nullptr;
    *t = (IThread*)tPeer;
    if (nullptr != *t) {
        REFCOUNT_ADD(*t);
    }
    return NOERROR;
}

void Thread::Yield()
{
    sched_yield();
}

ECode Thread::Sleep(
    /* [in] */ Long millis)
{
    return Sleep(millis, 0);
}

ECode Thread::Sleep(
    /* [in] */ SyncObject* lock,
    /* [in] */ Long millis,
    /* [in] */ Integer nanos)
{
    return NativeMonitor::Wait(NativeThread::Current(),
                               reinterpret_cast<NativeObject*>(lock->mNativeObject), millis, nanos,
                               true, kSleeping);
}

ECode Thread::Sleep(
    /* [in] */ Long millis,
    /* [in] */ Integer nanos)
{
    if (millis < 0) {
        Logger::E("Thread", "millis < 0");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (nanos < 0 || nanos > 999999) {
        Logger::E("Thread", "nanosecond timeout value out of range");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /**
     * The longest sleep there can be is the one that still fits when it is
     * turned into nanoseconds. Past that the turning of it overflows, and
     * what comes out is a negative length of time: the sleep is then over
     * before it has begun, and it answers that it slept.
     */
    const Long longestMillis = ILong::MAX_VALUE / NANOS_PER_MILLI;
    if (millis > longestMillis) {
        millis = longestMillis;
    }

    if (millis == 0 && nanos == 0) {
        if (Interrupted()) {
            return E_INTERRUPTED_EXCEPTION;
        }
        return NOERROR;
    }

    Long start = System::GetNanoTime();
    Long duration = (millis * NANOS_PER_MILLI) + nanos;

    AutoPtr<IThread> t;
    FAIL_RETURN(GetCurrentThread(&t));
    if (nullptr == t) {
        // Nothing to be woken out of the middle of: a thread that was not
        // made here cannot be interrupted, so sleeping it is all there is to
        // do with it.
        std::this_thread::sleep_for(std::chrono::nanoseconds(duration));
        return NOERROR;
    }
    SyncObject* lock = &From(t)->mLock;

    {
        AutoLock l(lock);

        while (true) {
            FAIL_RETURN(Sleep(lock, millis, nanos));

            Long now = System::GetNanoTime();
            Long elapsed = now - start;

            if (elapsed >= duration) {
                break;
            }

            duration -= elapsed;
            start = now;
            millis = duration / NANOS_PER_MILLI;
            nanos = static_cast<Integer>(duration % NANOS_PER_MILLI);
        }
    }

    return NOERROR;
}

ECode Thread::Init(
    /* [in] */ IThreadGroup* g,
    /* [in] */ IRunnable* target,
    /* [in] */ const String& name,
    /* [in] */ Long stackSize)
{
    AutoPtr<IThread> parent;
    GetCurrentThread(&parent);
    AutoPtr<IThreadGroup> gg = g;
    if (nullptr == gg) {
        // A thread made by a thread that was itself made somewhere else has
        // no father to be put in the group of: it goes in the one all of them
        // stand in.
        if (nullptr != parent) {
            parent->GetThreadGroup(gg);
        }
        else {
            gg = ThreadGroup::GetSystemThreadGroup();
        }
    }

    gg->AddUnstarted();
    mGroup = gg;

    mTarget = target;
    if (nullptr != parent) {
        parent->GetPriority(mPriority);
        parent->IsDaemon(mDaemon);
    }
    SetName(name);

    Init2(parent);

    mStackSize = stackSize;
    mTid = GetNextThreadID();
    return NOERROR;
}

void Thread::Init2(
    /* [in] */ IThread* parent)
{
    parent->GetContextClassLoader(mContextClassLoader);
}

ECode Thread::Constructor()
{
    String name = String::Format("Thread-%d", GetNextThreadNum());
    return Init(nullptr, nullptr, name, 0);
}

ECode Thread::Constructor(
    /* [in] */ IRunnable* target)
{
    String name = String::Format("Thread-%d", GetNextThreadNum());
    return Init(nullptr, target, name, 0);
}

ECode Thread::Constructor(
    /* [in] */ IRunnable* target,
    /* [in] */ const String& name)
{
    /**
     * A thread made of something to run is java's Thread(Runnable): the runnable
     * is what the native thread's body runs, so it is handed to Init here and
     * from there to the start of the thread. A name of nothing is what java
     * answers for a thread named nothing - it keeps the default one.
     */
    String called = name;
    if (called.IsNull()) {
        called = String::Format("Thread-%d", GetNextThreadNum());
    }
    return Init(nullptr, target, called, 0);
}

ECode Thread::Constructor(
    /* [in] */ IThreadGroup* group,
    /* [in] */ const String& name,
    /* [in] */ Integer priority,
    /* [in] */ Boolean daemon)
{
    /**
     * A thread is made in a group, and the group must not be nothing: it is
     * the group that is told how many of its threads have not been started,
     * and again when one is started, and a thread with no group to be
     * counted in is not one that can be started.
     */
    if (nullptr == group) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    mGroup = group;
    mGroup->AddUnstarted();
    // Must be tolerant of threads without a name.
    String threadName = name;
    if (threadName.IsNull()) {
        threadName = String::Format("Thread-%d", GetNextThreadNum());
    }

    /**
     * The name it was given, or the one made for it above: it used to be
     * given back the one it was given even when that was nothing at all,
     * and a thread whose name is nothing is asked for the characters of its
     * name when it is started.
     */
    VOLATILE_SET(mName, threadName);

    mPriority = priority;
    mDaemon = daemon;
    AutoPtr<IThread> parent;
    GetCurrentThread(&parent);
    Init2(parent);
    mTid = GetNextThreadID();
    return NOERROR;
}

ECode Thread::Constructor(
    /* [in] */ HANDLE peer)
{
    return NOERROR;
}

ECode Thread::Start()
{
    {
        AutoLock lock(this);

        VOLATILE_GET(Integer tstatus, mThreadStatus);
        if (tstatus != 0 || mStarted || mStarting) {
            return E_ILLEGAL_THREAD_STATE_EXCEPTION;
        }

        mGroup->Add(this);

        /**
         * Said before the monitor is let go, so that a second Start() is refused
         * while the first is still making the thread: two of them making one is
         * the only thing this monitor had to keep out.
         */
        mStarting = true;
        mStarted = false;
    }

    /**
     * The making of the thread is done without this object's monitor held.
     *
     * It is a system call and a stack made for it - as long as that takes - and
     * a thread that is exiting needs this monitor: NativeThread::Destroy()
     * takes it to wake whoever is joining. Held over the making, that exiting
     * thread found the monitor thin and contended, had to have this one
     * suspended before it could inflate it, and could not have it - this thread
     * was inside pthread_create, where the state says runnable and nothing
     * brings it to a place where it can be suspended. It waited out a whole
     * suspension timeout instead (measured: 288 of them in twenty minutes of a
     * run that makes and ends threads by the million).
     */
    ECode ec = NativeCreate(this, mStackSize, mDaemon);

    Boolean interruptedWhileWaiting = false;
    {
        AutoLock lock(this);
        mStarting = false;
        if (SUCCEEDED(ec)) {
            mStarted = true;
            // An interruption that came before the thread was made is handed
            // to the native thread as soon as there is one, so that the run
            // sees it through Interrupted() like any other.
            VOLATILE_GET(Boolean pending, mInterruptedPending);
            if (pending) {
                VOLATILE_SET(mInterruptedPending, false);
                interruptedWhileWaiting = true;
            }
        }

        if (!mStarted) {
            mGroup->ThreadStartFailed(this);
        }
    }

    if (interruptedWhileWaiting) {
        NativeInterrupt();
    }

    /**
     * A thread that could not be made is said so: java answers OutOfMemoryError
     * from start() when the system will not give a thread, and the same answer
     * here is E_OUT_OF_MEMORY_ERROR. It used to be answered NOERROR whatever
     * came of the making of it, so a caller that could not have a thread was
     * told it had one and waited for something that would never run (B327).
     */
    return ec;

}


ECode Thread::NativeCreate(
    /* [in] */ Thread* t,
    /* [in] */ Long stackSize,
    /* [in] */ Boolean daemon)
{
    return NativeThread::CreateNativeThread(t, stackSize, daemon);
}

ECode Thread::Run()
{
    if (nullptr != mTarget) {
        return mTarget->Run();
    }
    return NOERROR;
}

void Thread::Exit()
{
    if (nullptr != mGroup) {
        mGroup->ThreadTerminated(this);
        mGroup = nullptr;
    }
    mTarget = nullptr;
    VOLATILE_SET(mBlocker, nullptr);
}

ECode Thread::Stop()
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Thread::Interrupt()
{
    AutoPtr<IThread> t;
    GetCurrentThread(&t);
    if ((IThread*)this != t.Get()) {
        FAIL_RETURN(CheckAccess());
    }

    {
        AutoLock lock(mBlockerLock);

        VOLATILE_GET(AutoPtr<IInterruptible> b, mBlocker);
        if (nullptr != b) {
            FAIL_RETURN(NativeInterrupt());
            return b->Interrupt(this);
        }
    }
    return NativeInterrupt();
}

Boolean Thread::Interrupted()
{
    // Not every thread that asks is a thread COMO was asked to make: one made
    // by std::thread, or the thread the process was started on before the
    // runtime was brought up, has no NativeThread of its own. Nothing ever
    // held such a thread to interrupt it, so asking is answered false rather
    // than being asked of nothing - a blocking queue or a lock waited on by
    // such a thread used to be answered with a dereference of nothing.
    NativeThread* self = NativeThread::Current();
    if (nullptr == self) {
        return false;
    }
    return self->Interrupted() ? true : false;
}

ECode Thread::IsInterrupted(
    /* [out] */ Boolean& interrupted)
{
    // The answer is asked of another thread's flag most of the time, and of
    // this thread's own when it asks for itself; the flag itself is written
    // under the thread list lock, so this is the lock it is read under. The
    // thread that asks has to be one of ours to take that lock, and the one
    // that is not - the runtime has not started, or is on its way down and
    // will take no more threads in - is answered the way Interrupted() above
    // answers it, which never needs the lock: nothing ever held such a
    // thread to interrupt it (Interrupt() would have had to attach it
    // first), and the flag kept for a thread that is not started yet is
    // asked without the lock the same way NativeInterrupt sets it.
    NativeThread* self = NativeThread::Current();
    if (nullptr != self) {
        NativeMutex::AutoLock lock(self, *Locks::sThreadListLock);
        NativeThread* thread = NativeThread::FromManagedThread(this);
        if (nullptr != thread) {
            interrupted = thread->IsInterrupted();
            return NOERROR;
        }
    }

    VOLATILE_GET(Boolean pending, mInterruptedPending);
    interrupted = pending;
    return NOERROR;
}

ECode Thread::Destroy()
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Thread::IsAlive(
    /* [out] */ Boolean& alive)
{
    VOLATILE_GET(HANDLE native, mNative);
    alive = native != 0;
    return NOERROR;
}

ECode Thread::Suspend()
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Thread::Resume()
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode Thread::SetPriority(
    /* [in] */ Integer newPriority)
{
    FAIL_RETURN(CheckAccess());
    if (newPriority > MAX_PRIORITY || newPriority < MIN_PRIORITY) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    AutoPtr<IThreadGroup> g;
    GetThreadGroup(g);
    if (nullptr != g) {
        Integer maxPriority;
        g->GetMaxPriority(maxPriority);
        if (newPriority > maxPriority) {
            newPriority = maxPriority;
        }

        {
            AutoLock lock(this);
            mPriority = newPriority;
            Boolean alive;
            if (IsAlive(alive), alive) {
                NativeSetPriority(newPriority);
            }
        }
    }
    return NOERROR;
}

ECode Thread::GetPriority(
    /* [out] */ Integer& priority)
{
    priority = mPriority;
    return NOERROR;
}

ECode Thread::SetName(
    /* [in] */ const String& name)
{
    FAIL_RETURN(CheckAccess());
    // Nothing is not a name; an empty name is a name, which java accepts and
    // answers back from getName().
    if (name.IsNull()) {
        return E_NULL_POINTER_EXCEPTION;
    }

    {
        AutoLock lock(this);
        VOLATILE_SET(mName, name);
        Boolean alive;
        if (IsAlive(alive), alive) {
            NativeSetName(mName);
        }
    }

    return NOERROR;
}

ECode Thread::GetName(
    /* [out] */ String& name)
{
    AutoLock lock(this);
    VOLATILE_GET(name, mName);
    return NOERROR;
}

ECode Thread::GetThreadGroup(
    /* [out] */ AutoPtr<IThreadGroup>& tg)
{
    ThreadState ts;
    if (GetState(ts), ts == ThreadState::TERMINATED) {
        tg = nullptr;
        return NOERROR;
    }
    tg = mGroup;
    return NOERROR;
}

ECode Thread::SetUncaughtExceptionHandler(
    /* [in] */ IUncaughtExceptionHandler* handler)
{
    // Nothing is not a handler: it puts the thread back to having none of its
    // own, so that the one stated for every thread is the one called.
    mUncaughtHandler = handler;
    return NOERROR;
}

ECode Thread::GetUncaughtExceptionHandler(
    /* [out] */ AutoPtr<IUncaughtExceptionHandler>& handler)
{
    handler = mUncaughtHandler;
    return NOERROR;
}

ECode Thread::SetDefaultUncaughtExceptionHandler(
    /* [in] */ IUncaughtExceptionHandler* handler)
{
    AutoLock lock(GetStaticLock());
    sDefaultUncaughtHandler = handler;
    return NOERROR;
}

ECode Thread::GetDefaultUncaughtExceptionHandler(
    /* [out] */ AutoPtr<IUncaughtExceptionHandler>& handler)
{
    handler = GetDefaultHandler();
    return NOERROR;
}

AutoPtr<IUncaughtExceptionHandler> Thread::GetDefaultHandler()
{
    AutoLock lock(GetStaticLock());
    return sDefaultUncaughtHandler;
}

void Thread::DispatchUncaughtException(
    /* [in] */ ECode error)
{
    AutoPtr<IUncaughtExceptionHandler> handler = mUncaughtHandler;
    if (nullptr == handler) {
        handler = GetDefaultHandler();
    }
    if (nullptr != handler) {
        if (FAILED(handler->UncaughtException((IThread*)this, error))) {
            // A handler that fails is not asked again; what it was told is its
            // own business, as in java.
        }
        return;
    }

    // With nobody to tell, java writes the stack of the thread out, and so does
    // this: a thread that ended because its work failed says so somewhere.
    Logger::E("Thread", "Uncaught error 0x%x on thread %s",
              (unsigned int)error, Object::ToString((IThread*)this).string());
    DumpStack();
}

ECode Thread::ActiveCount(
    /* [out] */ Integer& count)
{
    AutoPtr<IThread> t;
    GetCurrentThread(&t);

    // A thread the runtime did not make has no group to count in here, and
    // reading one out of the null Thread is not a count of nothing - it is a
    // crash. What it gets is the count of the threads of no group: none.
    if (nullptr == t) {
        count = 0;
        return NOERROR;
    }

    AutoPtr<IThreadGroup> g;
    t->GetThreadGroup(g);
    if (nullptr == g) {
        count = 0;
        return NOERROR;
    }
    return g->ActiveCount(count);
}

ECode Thread::Enumerate(
    /* [in] */ const Array<IThread*>& tarray,
    /* [out] */ Integer& count)
{
    AutoPtr<IThread> t;
    GetCurrentThread(&t);
    if (nullptr == t) {
        count = 0;
        return NOERROR;          // nothing of ours to enumerate
    }

    AutoPtr<IThreadGroup> g;
    t->GetThreadGroup(g);
    if (nullptr == g) {
        count = 0;
        return NOERROR;
    }
    Array<IThread*> fill = tarray;
    return g->Enumerate(fill, count);
}

ECode Thread::CountStackFrames(
    /* [out] */ Integer& frameNum)
{
    Array<IStackTraceElement*> frames;
    Array<IStackTraceElement*>* framesHeld = nullptr;
    GetStackTrace(&framesHeld);
    if (nullptr != framesHeld) {
        frames = *framesHeld;
        delete framesHeld;
    }
    frameNum = frames.GetLength();
    return NOERROR;
}

ECode Thread::Join(
    /* [in] */ Long millis)
{
    if (millis < 0) {
        Logger::E("Thread", "timeout value is negative");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    AutoLock lock(mLock);
    Long base = System::GetCurrentTimeMillis();
    Long now = 0;

    if (millis == 0) {
        Boolean alive;
        while (IsAlive(alive), alive) {
            FAIL_RETURN(mLock.Wait(0));
        }
    } else {
        Boolean alive;
        while (IsAlive(alive), alive) {
            Long delay = millis - now;
            if (delay <= 0) {
                break;
            }
            FAIL_RETURN(mLock.Wait(delay));
            now = System::GetCurrentTimeMillis() - base;
        }
    }
    return NOERROR;
}

ECode Thread::Join(
    /* [in] */ Long millis,
    /* [in] */ Integer nanos)
{
    if (millis < 0) {
        Logger::E("Thread", "timeout value is negative");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (nanos < 0 || nanos > 999999) {
        Logger::E("Thread", "nanosecond timeout value out of range");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    if (nanos >= 500000 || (nanos != 0 && millis == 0)) {
        millis++;
    }

    return Join(millis);
}

ECode Thread::Join()
{
    return Join(0);
}

ECode Thread::DumpStack()
{
    AutoPtr<IThread> t;
    GetCurrentThread(&t);
    if (nullptr == t) {
        return NOERROR;          // no stack of ours to print
    }

    Array<IStackTraceElement*> frames;
    Array<IStackTraceElement*>* framesHeld = nullptr;
    t->GetStackTrace(&framesHeld);
    if (nullptr != framesHeld) {
        frames = *framesHeld;
        delete framesHeld;
    }
    for (Integer i = 0; i < frames.GetLength(); i++) {
        Logger::D("Thread", "Frame[%d] %s", i, Object::ToString(frames[i]).string());
    }
    return NOERROR;
}

ECode Thread::SetDaemon(
    /* [in] */ Boolean on)
{
    FAIL_RETURN(CheckAccess());
    Boolean alive;
    if (IsAlive(alive), alive) {
        return E_ILLEGAL_THREAD_STATE_EXCEPTION;
    }
    mDaemon = on;
    return NOERROR;
}

ECode Thread::IsDaemon(
    /* [out] */ Boolean& daemon)
{
    daemon = mDaemon;
    return NOERROR;
}

ECode Thread::CheckAccess()
{
    return NOERROR;
}

ECode Thread::ToString(
    /* [out] */ String& desc)
{
    AutoPtr<IThreadGroup> g;
    GetThreadGroup(g);
    if (nullptr != g) {
        String name;
        GetName(name);
        Integer prio;
        GetPriority(prio);
        String gName;
        g->GetName(gName);
        desc = String::Format("Thread[%s,%d,%s]", name.string(), prio, gName.string());
        return NOERROR;
    } else {
        String name;
        GetName(name);
        Integer prio;
        GetPriority(prio);
        desc = String::Format("Thread[%s,%d,]", name.string(), prio);
        return NOERROR;
    }
}

ECode Thread::GetContextClassLoader(
    /* [out] */ AutoPtr<IClassLoader>& loader)
{
    loader = mContextClassLoader;
    return NOERROR;
}

ECode Thread::SetContextClassLoader(
    /* [in] */ IClassLoader* cl)
{
    mContextClassLoader = cl;
    return NOERROR;
}

Boolean Thread::HoldsLockOf(
    /* [in] */ IInterface* obj)
{
    AutoPtr<IThread> t;
    GetCurrentThread(&t);
    return From(t)->NativeHoldsLock(obj);
}

Boolean Thread::NativeHoldsLock(
    /* [in] */ IInterface* obj)
{
    // An object that is not there is not one whose monitor could be held, and
    // neither is one that is not an object of this runtime: java answers
    // NullPointerException for the first and this answers false for both, a
    // question about a monitor that cannot be held rather than a failure.
    if (nullptr == obj) {
        return false;
    }
    SyncObject* so = SyncObject::From(obj);
    if (nullptr == so) {
        return false;
    }
    NativeThread* self = NativeThread::Current();

    NativeMutex::AutoLock lock(self, *Locks::sThreadListLock);

    NativeThread* thread = NativeThread::FromManagedThread(this);
    return thread->HoldsLock(reinterpret_cast<NativeObject*>(so->mNativeObject));
}

Array<IStackTraceElement*> Thread::Get_EMPTY_STACK_TRACE()
{
    static Array<IStackTraceElement*> EMPTY_STACK_TRACE(0);
    return EMPTY_STACK_TRACE;
}

ECode Thread::GetStackTrace(
    /* [out, callee] */ Array<IStackTraceElement*>** trace)
{
    VALIDATE_NOT_NULL(trace);

    // A thread that is not running has no stack of its own any more - java
    // answers an empty trace for a thread that has not been started and for
    // one that has finished - and this runtime can walk the stack of the
    // thread that asks and of no other. A thread that is not the caller is
    // therefore answered an empty trace rather than the caller's own frames,
    // which is what answering with them was: a trace of a thread that was not
    // asked about.
    Boolean alive = false;
    IsAlive(alive);
    if (!alive) {
        *trace = new Array<IStackTraceElement*>(Get_EMPTY_STACK_TRACE());
        return NOERROR;
    }
    AutoPtr<IThread> self;
    ECode selfEc = Thread::GetCurrentThread((IThread**)&self);
    if (FAILED(selfEc) || nullptr == self) {
        *trace = new Array<IStackTraceElement*>(Get_EMPTY_STACK_TRACE());
        return NOERROR;
    }
    Long selfId = 0;
    Long thisId = 0;
    self->GetId(selfId);
    GetId(thisId);
    if (selfId != thisId) {
        *trace = new Array<IStackTraceElement*>(Get_EMPTY_STACK_TRACE());
        return NOERROR;
    }

    AutoPtr<IStackTrace> strace;
    FAIL_RETURN(CStackTrace::New(IID_IStackTrace, (IInterface**)&strace));

    ECode ec = strace->GetStackTrace(trace);
    if (FAILED(ec)) {
        *trace = new Array<IStackTraceElement*>(Get_EMPTY_STACK_TRACE());
    }
    return NOERROR;
}


ECode Thread::GetId(
    /* [out] */ Long& id)
{
    id = mTid;
    return NOERROR;
}

ECode Thread::GetState(
    /* [out] */ ThreadState& state)
{
    state = NativeGetStatus(mStarted);
    return NOERROR;
}

void Thread::NativeSetName(
    /* [in] */ const String& newName)
{
    NativeThread* self = NativeThread::Current();
    if (nullptr == self)
        return;

    if (this == self->GetPeerThread()) {
        self->SetThreadName(newName);
        return;
    }
    // Suspend thread to avoid it from killing itself while we set its name. We don't just hold the
    // thread list lock to avoid this, as setting the thread name causes mutator to lock/unlock
    // in the DDMS send code.
    NativeThreadList* threadList = NativeRuntime::Current()->GetThreadList();
    Boolean timedOut;
    // Take suspend thread lock to avoid races with threads trying to suspend this one.
    NativeThread* thread = threadList->SuspendThreadByPeer(this, true, false, &timedOut);
    if (nullptr != thread) {
        {
            ScopedObjectAccess soa(self);
            thread->SetThreadName(newName);
        }
        threadList->Resume(thread, false);
    } else if (timedOut) {
        Logger::E("Thread",
                  "Trying to set thread name to '%s' failed as the thread "
                  "failed to suspend within a generous timeout.",
                  newName.string());
    }
}

void Thread::NativeSetPriority(
    /* [in] */ Integer newPriority)
{
    NativeThread* self = NativeThread::Current();

    NativeMutex::AutoLock lock(self, *Locks::sThreadListLock);

    NativeThread* thread = NativeThread::FromManagedThread(this);
    if (nullptr != thread) {
        thread->SetNativePriority(newPriority);
    }
}

ThreadState Thread::NativeGetStatus(
    /* [in] */ Boolean hasBeenStarted)
{
    NativeThread* self = NativeThread::Current();
    ScopedObjectAccess soa(self);
    NativeThreadState threadState = hasBeenStarted ? kTerminated : kStarting;

    NativeMutex::AutoLock lock(soa.Self(), *Locks::sThreadListLock);

    NativeThread* thread = NativeThread::FromManagedThread(this);
    if (nullptr != thread) {
        threadState = thread->GetState();
    }
    switch (threadState) {
        case kTerminated:
            return ThreadState::TERMINATED;
        case kRunnable:
            return ThreadState::RUNNABLE;
        case kTimedWaiting:
            return ThreadState::TIMED_WAITING;
        case kSleeping:
            return ThreadState::TIMED_WAITING;
        case kBlocked:
            return ThreadState::BLOCKED;
        case kWaiting:
            return ThreadState::WAITING;
        case kStarting:
            return ThreadState::NEW;
        case kNative:
            return ThreadState::RUNNABLE;
        case kWaitingForSignalCatcherOutput:
            return ThreadState::WAITING;
        case kWaitingInMainSignalCatcherLoop:
            return ThreadState::WAITING;
        default:
            Logger::E("Thread", "Unexpected thread state: %d", threadState);
            return (ThreadState)-1;
    }
}

ECode Thread::NativeInterrupt()
{
    // Interrupt needs the thread list lock to reach a native thread's flag,
    // and only a thread of this runtime can take it. One that is not - the
    // runtime has not started, or refuses to take the asker in because it is
    // shutting down - cannot be holding anybody's flag, and the flag kept
    // here for a thread that has not been started yet is written without the
    // lock; the pending case is the whole of what is left to it.
    NativeThread* self = NativeThread::Current();
    if (nullptr != self) {
        NativeMutex::AutoLock lock(self, *Locks::sThreadListLock);
        NativeThread* thread = NativeThread::FromManagedThread(this);
        if (nullptr != thread) {
            thread->Interrupt(self);
            return NOERROR;
        }
    }

    // There is no native thread yet - this one has not been started - and
    // the flag is kept here until it asks (java interrupts the thread
    // object, not a native thread, so this is the same answer).
    VOLATILE_SET(mInterruptedPending, true);
    return NOERROR;
}

ECode Thread::Unpark()
{
    AutoLock lock(mLock);
    switch (mParkState) {
        case ParkState::PREEMPTIVELY_UNPARKED: {
            break;
        }
        case ParkState::UNPARKED: {
            mParkState = ParkState::PREEMPTIVELY_UNPARKED;
            break;
        }
        default: {
            mParkState = ParkState::UNPARKED;
            mLock.NotifyAll();
            break;
        }
    }
    return NOERROR;
}

ECode Thread::ParkFor(
    /* [in] */ Long nanos)
{
    AutoLock lock(mLock);
    switch (mParkState) {
        case ParkState::PREEMPTIVELY_UNPARKED: {
            mParkState = ParkState::UNPARKED;
            break;
        }
        case ParkState::UNPARKED: {
            /**
             * A wait that has already run out is no wait at all.
             *
             * The wait below is the monitor's, and a timed wait of zero is
             * the monitor's own way of saying "wait until somebody wakes
             * me" - which is exactly right for Object::Wait(0) and exactly
             * wrong for a caller who said how many nanoseconds and said
             * none. ParkUntil(a time that has already come) reaches here
             * with nothing left to wait for as well. A negative number is
             * the same thing said backwards.
             */
            if (nanos <= 0) {
                return NOERROR;
            }

            Long millis = nanos / NANOS_PER_MILLI;
            nanos %= NANOS_PER_MILLI;

            mParkState = ParkState::PARKED;
            ECode ec = mLock.Wait(millis, static_cast<Integer>(nanos));
            if (ec == E_INTERRUPTED_EXCEPTION) {
                Interrupt();
            }
            /*
             * Note: If parkState manages to become
             * PREEMPTIVELY_UNPARKED before hitting this
             * code, it should left in that state.
             */
            if (mParkState == ParkState::PARKED) {
                mParkState = ParkState::UNPARKED;
            }
            break;
        }
        default: {
            Logger::E("Thread", "Attempt to repark.");
            return E_ASSERTION_ERROR;
        }
    }
    return NOERROR;
}

ECode Thread::ParkWithoutATime()
{
    /**
     * LockSupport::Park is a park that says no time at all, and the park
     * above is one that was given a time: handed no nanoseconds, it would
     * answer that there is nothing left to wait for and come straight back
     * (a caller built on it counted ten million turns of a loop that was
     * built to turn once). What a park without a time was always meant to
     * do is wait until somebody wakes the thread, which is what the
     * monitor's own untimed wait answers - and a monitor wait keeps the
     * park state machine and the permit accounting exactly as they are.
     */
    AutoLock lock(mLock);
    switch (mParkState) {
        case ParkState::PREEMPTIVELY_UNPARKED: {
            mParkState = ParkState::UNPARKED;
            break;
        }
        case ParkState::UNPARKED: {
            mParkState = ParkState::PARKED;
            ECode ec = mLock.Wait();
            if (ec == E_INTERRUPTED_EXCEPTION) {
                Interrupt();
            }
            if (mParkState == ParkState::PARKED) {
                mParkState = ParkState::UNPARKED;
            }
            break;
        }
        default: {
            Logger::E("Thread", "Attempt to repark.");
            return E_ASSERTION_ERROR;
        }
    }
    return NOERROR;
}

ECode Thread::ParkUntil(
    /* [in] */ Long time)
{
    AutoLock lock(mLock);
    Long currentTime = System::GetCurrentTimeMillis();
    if (time < currentTime) {
        mParkState = ParkState::UNPARKED;
        return NOERROR;
    } else {
        Long delayMillis = time - currentTime;
        // Long.MAX_VALUE / NANOS_PER_MILLI (0x8637BD05SF6) is the largest
        // long value that won't overflow to negative value when
        // multiplyed by NANOS_PER_MILLI (10^6).
        Long maxValue = (ILong::MAX_VALUE / NANOS_PER_MILLI);
        if (delayMillis > maxValue) {
            delayMillis = maxValue;
        }
        return ParkFor(delayMillis * NANOS_PER_MILLI);
    }
}

SyncObject* Thread::GetStaticLock()
{
    static SyncObject* sLock = new SyncObject();
    return sLock;
}

AutoPtr<IUncaughtExceptionHandler> Thread::sDefaultUncaughtHandler;

ECode Thread::HoldsLock(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& held)
{
    // java answers NullPointerException for an object that is not there, and
    // this answers the refusal it has for one; an object of this runtime that
    // has no monitor to hold is answered false, not refused.
    if (nullptr == obj) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    held = HoldsLockOf(obj);
    return NOERROR;
}

}  // namespace core
}  // namespace como
