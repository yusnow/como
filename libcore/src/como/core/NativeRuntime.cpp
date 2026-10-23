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

#include "como/core/ClassLoader.h"
#include "como/core/CThreadGroup.h"
#include "como/core/NativeMonitor.h"
#include "como/core/NativeMonitorPool.h"
#include "como/core/NativeMutex.h"
#include "como/core/NativeRuntime.h"
#include <comothreadstate.h>
#include "como/core/NativeThread.h"
#include "como/core/NativeThreadList.h"
#include "como/core/System.h"
#include <comoobjapi.h>

namespace como {
namespace core {

NativeRuntime* NativeRuntime::sInstance = nullptr;

NativeRuntime::NativeRuntime()
    : mDefaultStackSize(0),
      mMaxSpinsBeforeThinLockInflation(NativeMonitor::kDefaultMaxSpinsBeforeThinLockInflation),
      mMonitorList(nullptr),
      mMonitorPool(nullptr),
      mThreadList(nullptr),
      mThreadsBeingBorn(0),
      mShutdownCond(
          new NativeConditionVariable(String("Runtime shutdown"), *Locks::sRuntimeShutdownLock)),
      mShuttingDown(false),
      mShuttingDownStarted(false),
      mStarted(false),
      mFinishedStarting(false),
      mImplicitSoChecks(false),
      mNoSigChain(false)
{
    mCallbacks.reset(new NativeRuntimeCallbacks());
}

NativeRuntime::~NativeRuntime()
{
    CHECK(nullptr == sInstance || sInstance == this);
    sInstance = nullptr;
}

Boolean NativeRuntime::Create()
{
    Locks::Init();

    if (nullptr != sInstance) {
        return false;
    }
    sInstance = new NativeRuntime();
    if ((nullptr == sInstance) || !sInstance->Init()) {
        sInstance = nullptr;
        return false;
    }
    return true;
}

/**
 * Said by the code that sits below this runtime - comort's sockets, whose
 * receives park a thread for as long as the receive timeout - that the thread
 * that calls is about to wait in a system call, and that it is back out of it.
 *
 * A thread in native code may be suspended where it stands, which is what lets
 * another thread take a monitor it is holding and turn it into one that may be
 * waited on. Without this the state of such a thread says runnable all the
 * while it waits, it is never brought to a place where it can be suspended, and
 * a thread that wants to inflate that monitor waits out a whole suspension
 * timeout - ten seconds - before trying again (measured: every one of those
 * timeouts had its owner in state 67, kRunnable, sitting in a socket).
 */
static thread_local Boolean sSaidBlocking = false;

static void OnThreadBlockingEnter()
{
    NativeThread* self = NativeThread::Current();
    if (!sSaidBlocking && (nullptr != self) && (kRunnable == self->GetState())) {
        self->TransitionFromRunnableToSuspended(kNative);
        sSaidBlocking = true;
    }
}

static void OnThreadBlockingLeave()
{
    if (!sSaidBlocking) {
        return;
    }
    sSaidBlocking = false;

    NativeThread* self = NativeThread::Current();
    if ((nullptr != self) && (kNative == self->GetState())) {
        self->TransitionFromSuspendedToRunnable();
    }
}

Boolean NativeRuntime::Start()
{
    Logger::V("NativeRuntime", "Start entering");

    CHECK(!mNoSigChain);

    // Restore main thread state to kNative as expected by native code.
    NativeThread* self = NativeThread::Current();
    if (nullptr == self)
        return false;

    self->TransitionFromRunnableToSuspended(kNative);

    /**
     * What waits in a socket is said to be in native code from here on (see
     * OnThreadBlockingEnter() above).
     */
    SetComoThreadBlockingHooks(&OnThreadBlockingEnter, &OnThreadBlockingLeave);

    mStarted = true;

    // Initialize well known thread group values that may be accessed threads while attaching.
    InitThreadGroups(self);

    NativeThread::FinishStartup();

    // Initialize the System class.
    System::StaticInitialize();

    AutoPtr<IClassLoader> systemClassLoader = ClassLoader::GetSystemClassLoader();
    CoSetSystemClassLoader(systemClassLoader);

    Logger::V("NativeRuntime", "Start exiting");
    mFinishedStarting = true;

    return true;
}

void NativeRuntime::EndThreadBirth()
{
    CHECK(mThreadsBeingBorn > 0);
    mThreadsBeingBorn--;
    if (mShuttingDownStarted && mThreadsBeingBorn == 0) {
        mShutdownCond->Broadcast(NativeThread::Current());
    }
}

Boolean NativeRuntime::IsShuttingDown(
    /* [in] */ NativeThread* self)
{
    NativeMutex::AutoLock lock(self, *Locks::sRuntimeShutdownLock);
    return IsShuttingDownLocked();
}

Boolean NativeRuntime::Init()
{
    mDefaultStackSize = 1 * MB;

    mMaxSpinsBeforeThinLockInflation = NativeMonitor::kDefaultMaxSpinsBeforeThinLockInflation;

    mMonitorList = new NativeMonitorList;
    if (nullptr == mMonitorList)
        return false;

    mMonitorPool = NativeMonitorPool::Create();
    mThreadList = new NativeThreadList(NativeThreadList::kDefaultThreadSuspendTimeout);
    if (nullptr == mThreadList)
        return false;

    // Change the implicit checks flags based on runtime architecture.
    switch (kRuntimeISA) {
        case kArm64:
        case kX86_64:
            // Installing stack protection does not play well with valgrind.
            mImplicitSoChecks = true;
            break;
        default:
            // Keep the defaults.
            break;
    }

    NativeThread::Startup();

    NativeThread* self = NativeThread::Attach(String("main"), false, nullptr, false);
    CHECK(self->GetThreadId() == NativeThreadList::kMainThreadId);
    CHECK(nullptr != self);

    return true;
}

void NativeRuntime::InitThreadGroups(
    /* [in] */ NativeThread* self)
{
    mMainThreadGroup = CThreadGroup::GetMainThreadGroup();
    CHECK(nullptr != mMainThreadGroup);
    mSystemThreadGroup = CThreadGroup::GetSystemThreadGroup();
    CHECK(mSystemThreadGroup);
}

AutoPtr<IThreadGroup> NativeRuntime::GetMainThreadGroup() const
{
    CHECK(nullptr != mMainThreadGroup);
    return mMainThreadGroup;
}

NativeRuntimeCallbacks* NativeRuntime::GetRuntimeCallbacks()
{
    return mCallbacks.get();
}

}  // namespace core
}  // namespace como
