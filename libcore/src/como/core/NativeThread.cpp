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

#include <limits.h>
#if defined(__android__)
#include <cutils/sched_policy.h>
#include <utils/threads.h>
#elif (defined(__linux__) && defined(__x86_64__))
#include <asm/prctl.h>
#endif
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <signal.h>
#include "como/core/AutoLock.h"
#include "como/core/CThread.h"
#include "como/core/globals.h"
#include "como/core/nativeapi.h"
#include "como/core/NativeObject.h"
#include "como/core/NativeRuntime.h"
#include "como/core/NativeRuntimeCallbacks.h"
#include "como/core/NativeThread.h"
#include "como/core/NativeThreadList.h"
#include <comothreadstate.h>
#include "como/core/NativeTimeUtils.h"
#include "como/core/Thread.h"
#include <comolog.h>
#include "como/util/MemUtils.h"

namespace como {
namespace core {

using namespace como::util;

Boolean NativeThread::sIsStarted = false;
pthread_key_t NativeThread::sPthreadKeySelf;
NativeConditionVariable* NativeThread::sResumeCond = nullptr;
const size_t NativeThread::kStackOverflowImplicitCheckSize =
    GetStackOverflowReservedBytes(kRuntimeISA);

// For implicit overflow checks we reserve an extra piece of memory at the bottom
// of the stack (lowest memory).  The higher portion of the memory
// is protected against reads and the lower is available for use while
// throwing the StackOverflow exception.
constexpr size_t kStackOverflowProtectedSize = 4 * kMemoryToolStackGuardSizeScale * KB;

static const char* kThreadNameDuringStartup = "<native thread without managed peer>";

NativeThread::NativeThread(
    /* [in] */ Boolean daemon)
    : mTls32(daemon), mWaitMonitor(nullptr), mAltSigStack(nullptr), mInterrupted(false), mAttachedHere(false)
{
    mWaitMutex = new NativeMutex(String("a thread wait mutex"));
    if (nullptr != mWaitMutex) {
        mWaitCond =
            new NativeConditionVariable(String("a thread wait condition variable"), *mWaitMutex);
    }
    mTlsPtr.mName = new String(kThreadNameDuringStartup);

    if (MemUtils::CheckSomeVoidP(3, mWaitMutex, mWaitCond, mTlsPtr.mName) != 3) {
        Logger::E("NativeThread::NativeThread", "new NativeMutex error");
    }

    static_assert((sizeof(NativeThread) % 4) == 0,
                  "NativeThread has a size which is not a multiple of 4.");

    mTls32.mStateAndFlags.mAsStruct.mFlags = 0;
    mTls32.mStateAndFlags.mAsStruct.mState = kNative;
    memset(&mTlsPtr.mHeldMutexes[0], 0, sizeof(mTlsPtr.mHeldMutexes));

    for (uint32_t i = 0; i < kMaxSuspendBarriers; ++i) {
        mTlsPtr.mActiveSuspendBarriers[i] = nullptr;
    }
}

NativeThread::~NativeThread()
{
    // The alternate signal stack is disposed of by Destroy(), which runs on
    // the thread the stack belongs to, as only that thread can switch it off.
    // What is left here is a thread that never got that far, one that failed
    // to attach, say, and so never ran Destroy() at all.
    delete[] reinterpret_cast<uint8_t*>(mAltSigStack);
    mAltSigStack = nullptr;

    delete mTlsPtr.mName;
    mTlsPtr.mName = nullptr;

    // The condition variable waits on the wait mutex, so it goes away first.
    delete mWaitCond;
    mWaitCond = nullptr;

    delete mWaitMutex;
    mWaitMutex = nullptr;
}

/*
 * Whether the thread that is running is inside AttachCurrentThread already.
 * Attach() calls Init(), which asks Current() whether the thread is in yet;
 * without this the question would be answered by attaching the thread that is
 * in the middle of being attached, for ever.
 */
static thread_local Boolean gAttaching = false;

NativeThread* NativeThread::AttachCurrentThread()
{
    if (gAttaching) {
        return nullptr;
    }

    if (nullptr == NativeRuntime::Current()) {
        // Nothing to be brought into.
        return nullptr;
    }

    /*
     * A runtime on its way down takes no more threads; Attach says so itself,
     * under the shutdown lock, and answers nullptr.
     */
    gAttaching = true;
    NativeThread* self = Attach(String("attached"), true /* daemon */,
                                nullptr /* no group */, false /* no peer */);
    gAttaching = false;

    if (nullptr != self) {
        self->mAttachedHere = true;
    }

    return self;
}

void NativeThread::InitTid()
{
    mTls32.mTid = ::como::core::GetTid();
}

void* NativeThread::CreateCallback(
    /* [in] */ void* arg)
{
    NativeThread* self = reinterpret_cast<NativeThread*>(arg);
    NativeRuntime* runtime = NativeRuntime::Current();
    if (nullptr == runtime) {
        Logger::E("NativeThread", "Thread attaching to non-existent runtime: %s",
                  self->ShortDump().string());
        return nullptr;
    }
    {
        /**
         * TODO: pass self to MutexLock - requires self to equal Thread::Current(),
         * which is only true after self->Init().
         * NativeMutex::AutoLock lock(nullptr, *Locks::sRuntimeShutdownLock);
         * Check that if we got here we cannot be shutting down (as shutdown
         * should never have started while threads are being born).
         */
        CHECK(!runtime->IsShuttingDownLocked());

        /**
         * Note: the only failure point here is a mess in InitStackHwm. We do
         *       not have a reasonable way to recover from that, so abort the
         *       runtime in such a case. In case this ever changes, we need to
         *       make sure here to delete the tmp_jni_env, as we own it at this
         *       point.
         */
        Boolean res = self->Init(runtime->GetThreadList());
        CHECK(res);
        NativeRuntime::Current()->EndThreadBirth();
    }
    {
        ScopedObjectAccess soa(self);

        // Copy the peer into self. The reference acquired when this native
        // thread was created is deliberately kept in mTlsPtr.mPeer until
        // NativeThread::Destroy() runs: the peer object owns the NativeObject
        // stored in mTlsPtr.mOPeer, and nothing else keeps the peer alive for
        // as long as this native thread runs (a ThreadGroup only stores raw
        // pointers). Releasing it here would leave mOPeer dangling, for
        // example when the host tears the runtime down while this thread is
        // still starting up.
        CHECK(nullptr != self->mTlsPtr.mPeer);
        Thread* tPeer = reinterpret_cast<Thread*>(self->mTlsPtr.mPeer);
        self->mTlsPtr.mOPeer = reinterpret_cast<NativeObject*>(tPeer->mNativeObject);
        self->SetThreadName(tPeer->mName);

        self->SetNativePriority(tPeer->mPriority);

        runtime->GetRuntimeCallbacks()->ThreadStart(self);

        // Invoke the 'run' method of our Thread, and tell somebody when it
        // fails: a thread that ends because its work failed is what java hands
        // to the uncaught exception handler of the thread, and a failure that
        // nobody hears of is one a caller cannot do anything about.
        ECode runOutcome = tPeer->Run();
        if (FAILED(runOutcome)) {
            tPeer->DispatchUncaughtException(runOutcome);
        }
    }
    // Detach and delete self.
    NativeRuntime::Current()->GetThreadList()->Unregister(self);

    return nullptr;
}

NativeThread* NativeThread::FromManagedThread(
    /* [in] */ Thread* peer)
{
    NativeThread* result = reinterpret_cast<NativeThread*>(peer->mNative);
    return result;
}

static size_t FixStackSize(
    /* [in] */ size_t stackSize)
{
    // A stack size of zero means "use the default".
    if (stackSize == 0) {
        stackSize = NativeRuntime::Current()->GetDefaultStackSize();
    }

    // Use the bionic pthread default stack size for native threads,
    // so include that here to support apps that expect large native stacks.
    stackSize += 1 * MB;

    // It's not possible to request a stack smaller than the system-defined
    // PTHREAD_STACK_MIN.
    if (stackSize < PTHREAD_STACK_MIN) {
        stackSize = PTHREAD_STACK_MIN;
    }

    if (NativeRuntime::Current()->ExplicitStackOverflowChecks()) {
        /**
         * It's likely that callers are trying to ensure they have at least a
         * certain amount of stack space, so we should add our reserved space on
         * top of what they requested, rather than implicitly take it away from them.
         */
        stackSize += GetStackOverflowReservedBytes(kRuntimeISA);
    } else {
        /**
         * If we are going to use implicit stack checks, allocate space for the
         * protected region at the bottom of the stack.
         */
        stackSize += NativeThread::kStackOverflowImplicitCheckSize +
                     GetStackOverflowReservedBytes(kRuntimeISA);
    }

    // Some systems require the stack size to be a multiple of the system page
    // size, so round up.
    stackSize = RoundUp(stackSize, kPageSize);

    return stackSize;
}

// Return the nearest page-aligned address below the current stack top.
static uint8_t* FindStackTop()
{
    return reinterpret_cast<uint8_t*>(AlignDown(__builtin_frame_address(0), kPageSize));
}

#if defined(__x86_64__)
#define GET_REG(reg, var) __asm__ __volatile__("mov    %%" #reg ", %0;" : "=m"(var))

#define SET_REG(reg, var) __asm__ __volatile__("mov    %0, %%" #reg ";" ::"m"(var))
#endif

void NativeThread::InstallImplicitProtection()
{
    uint8_t* pregion = mTlsPtr.mStackBegin - kStackOverflowProtectedSize;
    // Page containing current top of stack.
    uint8_t* stackTop = FindStackTop();

    // Try to directly protect the stack.
    Logger::V("NativeThread", "installing stack protected region at %p to %p",
              static_cast<void*>(pregion),
              static_cast<void*>(pregion + kStackOverflowProtectedSize - 1));
    if (ProtectStack(/* fatal_on_error */ false)) {
        // Tell the kernel that we won't be needing these pages any more.
        // NB. madvise will probably write zeroes into the memory (on linux it does).
        uint32_t unwantedSize = stackTop - pregion - kPageSize;
        madvise(pregion, unwantedSize, MADV_DONTNEED);
        return;
    }

    /**
     * There is a little complexity here that deserves a special mention.  On some
     * architectures, the stack is created using a VM_GROWSDOWN flag
     * to prevent memory being allocated when it's not needed.  This flag makes the
     * kernel only allocate memory for the stack by growing down in memory.  Because we
     * want to put an mprotected region far away from that at the stack top, we need
     * to make sure the pages for the stack are mapped in before we call mprotect.
     *
     * The failed mprotect in UnprotectStack is an indication of a thread with VM_GROWSDOWN
     * with a non-mapped stack (usually only the main thread).
     *
     * We map in the stack by reading every page from the stack bottom (highest address)
     * to the stack top. (We then madvise this away.) This must be done by reading from the
     * current stack pointer downwards. Any access more than a page below the current SP
     * might cause a segv.
     * TODO: This comment may be out of date. It seems possible to speed this up. As
     *       this is normally done once in the zygote on startup, ignore for now.
     *
     * AddressSanitizer does not like the part of this functions that reads every stack page.
     * Looks a lot like an out-of-bounds access.

     * (Defensively) first remove the protection on the protected region as will want to read
     * and write it. Ignore errors.
     */
    UnprotectStack();

    Logger::V("NativeThread", "Need to map in stack for thread at %p", static_cast<void*>(pregion));

    // Read every page from the high address to the low.
#if defined(__aarch64__)
    volatile uint8_t dontOptimizeThis;
    for (uint8_t* p = stackTop; p >= pregion; p -= kPageSize) {
        dontOptimizeThis = *p;
    }
#elif defined(__x86_64__)
    // We need to set sp register during reading in order to pass through the check statement
    // "if (unlikely(address + 65536 + 32 * sizeof(unsigned long) < regs->sp))"
    // in function __do_page_fault in linux-source/arch/x86/mm/fault.c.
    Long oldRegSp;
    GET_REG(rsp, oldRegSp);
    volatile uint8_t dontOptimizeThis;
    for (uint8_t* p = stackTop; p >= pregion; p -= kPageSize) {
        uint8_t* pp = p + 0xf;
        SET_REG(rsp, pp);
        dontOptimizeThis = *p;
    }
    SET_REG(rsp, oldRegSp);
#endif

    Logger::V("NativeThread", "(again) installing stack protected region at %p to %p",
              static_cast<void*>(pregion),
              static_cast<void*>(pregion + kStackOverflowProtectedSize - 1));

    // Protect the bottom of the stack to prevent read/write to it.
    ProtectStack(/* fatal_on_error */ true);

    // Tell the kernel that we won't be needing these pages any more.
    // NB. madvise will probably write zeroes into the memory (on linux it does).
    uint32_t unwantedSize = stackTop - pregion - kPageSize;
    madvise(pregion, unwantedSize, MADV_DONTNEED);
}

ECode NativeThread::CreateNativeThread(
    /* [in] */ Thread* peer,
    /* [in] */ size_t stackSize,
    /* [in] */ Boolean daemon)
{
    CHECK(nullptr != peer);
    NativeThread* self = Current();

    Logger::V("NativeThread", "Creating native thread for %s", peer->mName.string());

    NativeRuntime* runtime = NativeRuntime::Current();

    // Atomically start the birth of the thread ensuring the runtime isn't shutting down.
    Boolean threadStartDuringShutdown = false;
    {
        NativeMutex::AutoLock lock(self, *Locks::sRuntimeShutdownLock);
        if (runtime->IsShuttingDownLocked()) {
            threadStartDuringShutdown = true;
        } else {
            runtime->StartThreadBirth();
        }
    }
    if (threadStartDuringShutdown) {
        Logger::E("NativeThread", "Thread starting during runtime shutdown");
        return E_INTERNAL_ERROR;
    }

    NativeThread* childThread = new NativeThread(daemon);
    if (nullptr == childThread)
        return E_OUT_OF_MEMORY_ERROR;

    childThread->mTlsPtr.mPeer = reinterpret_cast<HANDLE>(peer);
    peer->AddRef(reinterpret_cast<HANDLE>(childThread));
    stackSize = FixStackSize(stackSize);

    peer->mNative = reinterpret_cast<HANDLE>(childThread);

    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_attr_setstacksize(&attr, stackSize);
    pthread_t newPthread;
    /**
     * Making a thread is a system call, plus a stack made for it, and this
     * thread runs nothing of the object graph while it is at it. Said here
     * because it is done with the thread group's monitor held (a thread asks
     * the group before it starts): a second thread that wants that monitor
     * finds it thin, tries to inflate it, and cannot suspend the one holding it
     * while it is inside pthread_create - it waited out a whole suspension
     * timeout and tried again (measured: the stack of such a waiter is
     * InflateThinLocked <- MonitorEnter <- ... <- pthread_create).
     */
    int pthreadCreateResult;
    {
        ScopedComoNativeBlocking blocking;
        pthreadCreateResult =
            pthread_create(&newPthread, &attr, NativeThread::CreateCallback, childThread);
    }
    pthread_attr_destroy(&attr);

    if (pthreadCreateResult == 0) {
        return NOERROR;
    }

    {
        NativeMutex::AutoLock lock(self, *Locks::sRuntimeShutdownLock);
        runtime->EndThreadBirth();
    }
    // Manually delete the global reference since Thread::Init will not have been run.
    peer->Release(reinterpret_cast<HANDLE>(childThread));
    childThread->mTlsPtr.mPeer = 0;
    delete childThread;
    childThread = nullptr;
    // TODO: remove from thread group?
    peer->mNative = 0;
    Logger::E("NativeThread", "pthread_create (%ld stack) failed: %s", stackSize,
              strerror(pthreadCreateResult));
    return E_OUT_OF_MEMORY_ERROR;
}

Boolean NativeThread::Init(
    /* [in] */ NativeThreadList* threadList)
{
    // This function does all the initialization that must be run by the native thread it applies
    // to. (When we create a new thread from managed code, we allocate the Thread* in Thread::Create
    // so we can handshake with the corresponding native thread when it's ready.) Check this native
    // thread hasn't been through here already...
    CHECK(nullptr == NativeThread::Current());

    // Set pthread_self_ ahead of pthread_setspecific, that makes Thread::Current function, this
    // avoids pthread_self_ ever being invalid when discovered from Thread::Current().
    mTlsPtr.mPthreadSelf = pthread_self();
    CHECK(mIsStarted);

    SetUpAlternateSignalStack();
    if (!InitStackHwm()) {
        return false;
    }
    InitCpu();
    RemoveSuspendTrigger();
    InitTid();

#ifdef ART_TARGET_ANDROID
    __get_tls()[TLS_SLOT_ART_THREAD_SELF] = this;
#else
    pthread_setspecific(NativeThread::sPthreadKeySelf, this);
#endif
    CHECK(NativeThread::Current() == this);

    // The id is what a lock word holds; the token is the id and the count of
    // times it had been given out before, which is what a monitor keeps.
    uint32_t token = threadList->AllocThreadId(this);
    mTls32.mThinLockThreadId = token & NativeThreadList::kThreadIdMask;
    mTls32.mThreadToken = token;

    threadList->Register(this);
    return true;
}

#if defined(__aarch64__)
void NativeThread::InitCpu()
{
}
#elif defined(__riscv)
#if (__riscv_xlen == 64)
void NativeThread::InitCpu()
{
}
#endif
#elif defined(__x86_64__)
static void arch_prctl(int code, void* val)
{
    syscall(__NR_arch_prctl, code, val);
}

void NativeThread::InitCpu()
{
    NativeMutex::AutoLock lock(nullptr, *Locks::sModifyLdtLock);

    arch_prctl(ARCH_SET_GS, this);

    // Allow easy indirection back to Thread*.
    mTlsPtr.mSelf = this;
}
#endif

NativeThread* NativeThread::Current()
{
    if (!sIsStarted) {
        return nullptr;
    }
    void* thread = pthread_getspecific(NativeThread::sPthreadKeySelf);
    if (nullptr == thread) {
        /**
         * A pthread this library has never been told about - one the host
         * runtime made, which is how every caller of this library that is not
         * part of it arrives. It is taken in here rather than refused: a
         * monitor writes down the id of the thread that holds it, and a
         * caller without one could not take a lock, which is to say it could
         * not call anything of this library at all.
         *
         * It is a daemon without a como thread of its own; ThreadExitCallback
         * takes it out again when the pthread exits.
         */
        return AttachCurrentThread();
    }
    NativeThread* nt = reinterpret_cast<NativeThread*>(thread);
    // Cross-check the TLS value against the calling pthread. A mismatch
    // means the pthread struct the kernel handed us had a non-null TLS
    // slot for sPthreadKeySelf that belongs to a different (and now freed)
    // NativeThread - the high-churn path can recycle the cached stack
    // before pthread_setspecific has had a chance to clear the slot, and
    // without this guard any access (mTls32.mThinLockThreadId in
    // NativeMonitor::Lock, mPeer / mOPeer in GetPeerThread and friends)
    // turns into a use-after-free. Clear the slot and report no thread;
    // callers that require a current thread (SyncObject::Lock ->
    // NativeObjectLock -> MonitorEnter) will hit the existing nullptr check
    // and turn the UAF into a clean CHECK abort instead.
    pthread_t me = pthread_self();
    if (nt->mTlsPtr.mPthreadSelf != me) {
        pthread_setspecific(NativeThread::sPthreadKeySelf, nullptr);
        return nullptr;
    }
    return nt;
}

template <typename PeerAction>
NativeThread* NativeThread::Attach(
    /* [in] */ const String& threadName,
    /* [in] */ Boolean asDaemon,
    /* [in] */ PeerAction peerAction)
{
    NativeRuntime* runtime = NativeRuntime::Current();
    if (nullptr == runtime) {
        Logger::E("NativeThread", "Thread attaching to non-existent runtime: %s",
                  threadName.string());
        return nullptr;
    }
    NativeThread* self;
    {
        NativeMutex::AutoLock lock(nullptr, *Locks::sRuntimeShutdownLock);
        if (runtime->IsShuttingDownLocked()) {
            Logger::W("NativeThread", "Thread attaching while runtime is shutting down: %s",
                      threadName.string());
            return nullptr;
        } else {
            NativeRuntime::Current()->StartThreadBirth();
            self = new NativeThread(asDaemon);
            if (nullptr == self)
                return nullptr;

            Boolean initSuccess = self->Init(runtime->GetThreadList());
            NativeRuntime::Current()->EndThreadBirth();
            if (!initSuccess) {
                delete self;
                return nullptr;
            }
        }
    }

    CHECK(self->GetState() != kRunnable);
    self->SetState(kNative);

    // Run the action that is acting on the peer.
    if (!peerAction(self)) {
        runtime->GetThreadList()->Unregister(self);
        // Unregister deletes self, no need to do this here.
        return nullptr;
    }

    if (DEBUG) {
        if (!threadName.IsNull()) {
            Logger::V("NativeThread", "Attaching thread %s", threadName.string());
        } else {
            Logger::V("NativeThread", "Attaching unnamed thread.");
        }
    }

    {
        ScopedObjectAccess soa(self);
        runtime->GetRuntimeCallbacks()->ThreadStart(self);
    }

    return self;
}

NativeThread* NativeThread::Attach(
    /* [in] */ const String& threadName,
    /* [in] */ Boolean asDaemon,
    /* [in] */ IThreadGroup* threadGroup,
    /* [in] */ Boolean createPeer)
{
    auto createPeerAction = [&](NativeThread* self) {
        if (createPeer) {
            ECode ec = self->CreatePeer(threadName, asDaemon, threadGroup);
            if (FAILED(ec)) {
                Logger::E("NativeThread", "Exception creating thread peer:0x%08x", ec);
                return false;
            }
        } else {
            // These aren't necessary, but they improve diagnostics for unit tests & command-line
            // tools.
            if (!threadName.IsNull()) {
                self->SetThreadName(threadName);
            } else {
                Logger::W("NativeThread", "%s attached without supplying a name",
                          NativeThread::Current()->ShortDump().string());
            }
        }
        return true;
    };
    return Attach(threadName, asDaemon, createPeerAction);
}

ECode NativeThread::CreatePeer(
    /* [in] */ const String& name,
    /* [in] */ Boolean asDaemon,
    /* [in] */ IThreadGroup* threadGroup)
{
    NativeRuntime* runtime = NativeRuntime::Current();
    CHECK(runtime->IsStarted());
    if (nullptr == threadGroup) {
        threadGroup = runtime->GetMainThreadGroup();
    }
    Integer threadPriority = GetNativePriority();
    Boolean threadIsDaemon = asDaemon;

    AutoPtr<IThread> peer;
    FAIL_RETURN(CThread::New(reinterpret_cast<HANDLE>(this), IID_IThread, (IInterface**)&peer));
    {
        ScopedObjectAccess soa(this);
        // CreateNativeThread (the path for threads created via Thread::Start)
        // sets both mTlsPtr.mPeer (the raw Thread*) and mTlsPtr.mOPeer (the
        // peer peer's NativeObject). GetPeerThread / Destroy /
        // RemoveFromThreadGroup now read the pointer from mPeer rather than
        // walking through mOPeer->mCcmObject (that walk treated the address
        // of mLock as Thread*, so every field was read at the wrong offset),
        // so CreatePeer has to keep mPeer in sync as well -- otherwise the
        // main thread's GetCurrentThread would return null and Init2 would
        // dereference it.
        Thread* tPeer = Thread::From(peer);
        mTlsPtr.mPeer = reinterpret_cast<HANDLE>(tPeer);
        mTlsPtr.mOPeer = reinterpret_cast<NativeObject*>(tPeer->mNativeObject);

        /**
         * The reference this native thread holds on its peer, taken here and
         * given back in Destroy() - the same one CreateNativeThread() takes for
         * the threads it starts. Without it the peer is let go of as soon as
         * the local AutoPtr above goes out of scope, and Destroy() then gives
         * back a reference nobody took (measured: "DecStrong() called on ...
         * too many times", and the heap taken with it, when a pool made its
         * threads from a thread that had been brought in this way).
         */
        peer->AddRef(reinterpret_cast<HANDLE>(this));
    }
    FAIL_RETURN(Thread::From(peer)->Constructor(threadGroup, name, threadPriority, threadIsDaemon));
    threadGroup->Add(peer);

    NativeThread* self = this;
    CHECK(self == NativeThread::Current());
    ((Thread*)peer.Get())->mNative = reinterpret_cast<HANDLE>(self);

    ScopedObjectAccess soa(self);
    String peerThreadName = GetThreadName();
    SetThreadName(peerThreadName);

    return NOERROR;
}

void NativeThread::SetThreadName(
    /* [in] */ const String& name)
{
    *mTlsPtr.mName = name;
    ::como::core::SetThreadName(name);

    // The copy that may be read from outside, see mNameText.
    size_t length = name.GetByteLength();
    if (length >= sizeof(mNameText)) {
        length = sizeof(mNameText) - 1;
    }
    memset(mNameText, 0, sizeof(mNameText));
    if ((length > 0) && (nullptr != name.string())) {
        memcpy(mNameText, name.string(), length);
    }
}

Thread* NativeThread::GetPeerThread() const
{
    // mTlsPtr.mPeer is the raw Thread* peer pointer, kept from CreateNativeThread
    // until Destroy clears it. Going through mTlsPtr.mOPeer->mCcmObject would
    // return the address of mLock (a sub-object of Thread), and casting that
    // back to Thread* would offset every field access by offsetof(Thread,
    // mLock), which is several dozen bytes past offset 0 -- enough that
    // tPeer->mGroup, tPeer->mNative and tPeer->mLock all resolved to the
    // wrong memory. mOPeer is still the validity flag (cleared first in
    // Destroy), so we keep it as the null-check and read the pointer itself
    // from mPeer.
    CHECK(nullptr != mTlsPtr.mOPeer);
    Thread* tPeer = reinterpret_cast<Thread*>(mTlsPtr.mPeer);
    CHECK(nullptr != tPeer);
    return tPeer;
}

static void GetThreadStack(
    /* [in] */ pthread_t thread,
    /* [in] */ void** stackBase,
    /* [in] */ size_t* stackSize,
    /* [in] */ size_t* guardSize)
{
    pthread_attr_t attributes;
    pthread_getattr_np(thread, &attributes);
    pthread_attr_getstack(&attributes, stackBase, stackSize);
    pthread_attr_getguardsize(&attributes, guardSize);
    pthread_attr_destroy(&attributes);
#if defined(__GLIBC__)
    // If we're the main thread, check whether we were run with an unlimited stack. In that case,
    // glibc will have reported a 2GB stack for our 32-bit process, and our stack overflow detection
    // will be broken because we'll die long before we get close to 2GB.
    Boolean isMainThread = (GetTid() == getpid());
    if (isMainThread) {
        rlimit stackLimit;
        if (getrlimit(RLIMIT_STACK, &stackLimit) == -1) {
            Logger::E("NativeThread", "getrlimit(RLIMIT_STACK) failed");
        }
        if (stackLimit.rlim_cur == RLIM_INFINITY) {
            size_t oldStackSize = *stackSize;

            // Use the kernel default limit as our size, and adjust the base to match.
            *stackSize = 8 * MB;
            *stackBase = reinterpret_cast<uint8_t*>(*stackBase) + (oldStackSize - *stackSize);

            Logger::V("NativeThread",
                      "Limiting unlimited stack (reported as %ld) to %ld with base %p",
                      oldStackSize, *stackSize, *stackBase);
        }
    }
#endif
}

Boolean NativeThread::InitStackHwm()
{
    void* readStackBase;
    size_t readStackSize;
    size_t readGuardSize;
    GetThreadStack(mTlsPtr.mPthreadSelf, &readStackBase, &readStackSize, &readGuardSize);

    mTlsPtr.mStackBegin = reinterpret_cast<uint8_t*>(readStackBase);
    mTlsPtr.mStackSize = readStackSize;
    // The minimum stack size we can cope with is the overflow reserved bytes (typically
    // 8K) + the protected region size (4K) + another page (4K).  Typically this will
    // be 8+4+4 = 16K.  The thread won't be able to do much with this stack even the GC takes
    // between 8K and 12K.
    uint32_t minStack =
        GetStackOverflowReservedBytes(kRuntimeISA) + kStackOverflowProtectedSize + 4 * KB;
    if (readStackSize <= minStack) {
        Logger::E("NativeThread", "Attempt to attach a thread with a too-small stack");
        return false;
    }

    Logger::V("NativeThread", "Native stack is at %p (%lu with %lu guard)", readStackBase,
              readStackSize, readGuardSize);

    // Set stack_end_ to the bottom of the stack saving space of stack overflows

    NativeRuntime* runtime = NativeRuntime::Current();
#if defined(__SANITIZE_THREAD__)
    // Installing the protected region reads every page of the stack with
    // the stack pointer moved by hand, and ThreadSanitizer reads that as a
    // stack overflow: the process never gets as far as running a test. The
    // overflow check is not what is being looked for here, so it stays
    // off in a build that has the sanitizer in it.
    Boolean implicitStackCheck = false;
    (void)runtime;
#else
    Boolean implicitStackCheck = !runtime->ExplicitStackOverflowChecks();
#endif

    ResetDefaultStackEnd();

    // Install the protected region if we are doing implicit overflow checks.
    if (implicitStackCheck) {
        // The thread might have protected region at the bottom.  We need
        // to install our own region so we need to move the limits
        // of the stack to make room for it.

        mTlsPtr.mStackBegin += readGuardSize + kStackOverflowProtectedSize;
        mTlsPtr.mStackEnd += readGuardSize + kStackOverflowProtectedSize;
        mTlsPtr.mStackSize -= readGuardSize;

        InstallImplicitProtection();
    }

    // Sanity check.
    CHECK(FindStackTop() > reinterpret_cast<void*>(mTlsPtr.mStackEnd));

    return true;
}

String NativeThread::ShortDump() const
{
    /**
     * A thread looked at from the outside - the lines that say a suspension
     * timed out, or that a monitor was handed over - is asked about here, and
     * until this answered nothing at all every one of those lines ended in
     * "(null)" and said nothing about anybody.
     *
     * What is said is the thread id and the state, and not the name. The name
     * cannot be read from here safely: the copy the native side keeps is
     * written under the peer thread's lock (Thread::SetName), and this is
     * called with the thread list lock held - asking the peer for it there is
     * a lock order the other way round (measured: deadlock in the test that
     * renames a thread while another asks its name), and reading the copy
     * without any lock is worse (measured: the heap was taken with it). The id
     * and the state are written once and never again, so they can be read
     * from here.
     */
    String name = const_cast<NativeThread*>(this)->GetThreadName();
    return String::Format("%s: thread %d, state=%d",
                          name.IsNull() ? "unnamed" : name.string(),
                          (int)GetThreadId(),
                          (int)mTls32.mStateAndFlags.mAsStruct.mState);
}

String NativeThread::GetThreadName()
{
    /**
     * Read from the bounded copy and not from the String the peer keeps: the
     * one that asks may be holding the thread list lock, and the peer's lock is
     * the wrong order round from it (see mNameText).
     */
    char snapshot[sizeof(mNameText) + 1];
    // The copy is element by element: gcc 11 mis-reads a member array that
    // comes in through the inlined Attach chain (its object-size pass loses
    // the member and reports a region of nothing), and both memcpy and
    // strncpy walk into that report. Writing the loop says exactly what
    // happens: every byte of the bounded copy, then the terminator.
    for (size_t i = 0; i < sizeof(mNameText); i++) {
        snapshot[i] = mNameText[i];
    }
    snapshot[sizeof(mNameText)] = '\0';
    return String(snapshot);
}

void NativeThread::GetThreadName(
    /* [in] */ String* name)
{
    *name = *mTlsPtr.mName;
}

NativeThreadState NativeThread::SetState(
    /* [in] */ NativeThreadState newState)
{
    // Should only be used to change between suspended states.
    // Cannot use this code to change into or from Runnable as changing to Runnable should
    // fail if old_state_and_flags.suspend_request is true and changing from Runnable might
    // miss passing an active suspend barrier.
    CHECK(newState != kRunnable);
    union StateAndFlags oldStateAndFlags;
    union StateAndFlags newStateAndFlags;

    while (true) {
        oldStateAndFlags.mAsInt = mTls32.mStateAndFlags.mAsInt;
        CHECK(oldStateAndFlags.mAsStruct.mState != kRunnable);

        newStateAndFlags.mAsStruct.mFlags = oldStateAndFlags.mAsStruct.mFlags;
        newStateAndFlags.mAsStruct.mState = newState;

        // The state and the flags live in one word, and the flags are
        // changed by another thread under the suspend count lock:
        // writing the state back on its own writes those flags over
        // again, and the request to suspend that they carry is lost.
        // Both halves are therefore written as one word.
        Boolean done = mTls32.mStateAndFlags.mAsAtomicInt.CompareExchangeWeakRelease(
            oldStateAndFlags.mAsInt, newStateAndFlags.mAsInt);
        if (LIKELY(done)) {
            break;
        }
    }
    return static_cast<NativeThreadState>(oldStateAndFlags.mAsStruct.mState);
}

Boolean NativeThread::IsSuspended() const
{
    union StateAndFlags stateAndFlags;
    stateAndFlags.mAsInt = mTls32.mStateAndFlags.mAsInt;
    return stateAndFlags.mAsStruct.mState != kRunnable &&
           (stateAndFlags.mAsStruct.mFlags & kSuspendRequest) != 0;
}

Boolean NativeThread::ModifySuspendCount(
    /* [in] */ NativeThread* self,
    /* [in] */ Integer delta,
    /* [in] */ AtomicInteger* suspendBarrier,
    /* [in] */ Boolean forDebugger)
{
    if (delta > 0 && nullptr != suspendBarrier) {
        // When delta > 0 (requesting a suspend), ModifySuspendCountInternal() may fail either if
        // active_suspend_barriers is full or we are in the middle of a thread flip. Retry in a
        // loop.
        while (true) {
            if (LIKELY(ModifySuspendCountInternal(self, delta, suspendBarrier, forDebugger))) {
                return true;
            } else {
                // Failure means the list of active_suspend_barriers is full or we are in the middle
                // of a thread flip, we should release the thread_suspend_count_lock_ (to avoid
                // deadlock) and wait till the target thread has executed or
                // Thread::PassActiveSuspendBarriers() or the flip function. Note that we could not
                // simply wait for the thread to change to a suspended state, because it might need
                // to run checkpoint function before the state change or resumes from the
                // resume_cond_, which also needs thread_suspend_count_lock_.
                //
                // The list of active_suspend_barriers is very unlikely to be full since more than
                // kMaxSuspendBarriers threads need to execute SuspendAllInternal() simultaneously,
                // and target thread stays in kRunnable in the mean time.
                Locks::sThreadSuspendCountLock->ExclusiveUnlock(self);
                NanoSleep(100000);
                Locks::sThreadSuspendCountLock->ExclusiveLock(self);
            }
        }
    } else {
        return ModifySuspendCountInternal(self, delta, suspendBarrier, forDebugger);
    }
}

void NativeThread::TransitionToSuspendedAndRunCheckpoints(
    /* [in] */ NativeThreadState newState)
{
    CHECK(newState != kRunnable);
    CHECK(GetState() == kRunnable);

    union StateAndFlags oldStateAndFlags;
    union StateAndFlags newStateAndFlags;

    while (true) {
        oldStateAndFlags.mAsInt = mTls32.mStateAndFlags.mAsInt;
        newStateAndFlags.mAsStruct.mFlags = oldStateAndFlags.mAsStruct.mFlags;
        newStateAndFlags.mAsStruct.mState = newState;

        // CAS the value with a memory ordering.
        Boolean done = mTls32.mStateAndFlags.mAsAtomicInt.CompareExchangeWeakRelease(
            oldStateAndFlags.mAsInt, newStateAndFlags.mAsInt);
        if (LIKELY(done)) {
            break;
        }
    }
}

// Attempt to rectify locks so that we dump thread list with required locks before exiting.
static void UnsafeLogFatalForSuspendCount(
    /* [in] */ NativeThread* self,
    /* [in] */ NativeThread* thread)
{
}

Boolean NativeThread::ModifySuspendCountInternal(
    /* [in] */ NativeThread* self,
    /* [in] */ Integer delta,
    /* [in] */ AtomicInteger* suspendBarrier,
    /* [in] */ Boolean forDebugger)
{
    if (UNLIKELY(delta < 0 && mTls32.mSuspendCount <= 0)) {
        UnsafeLogFatalForSuspendCount(self, this);
        return false;
    }

    uint16_t flags = kSuspendRequest;
    if (delta > 0 && nullptr != suspendBarrier) {
        uint32_t availableBarrier = kMaxSuspendBarriers;
        for (uint32_t i = 0; i < kMaxSuspendBarriers; ++i) {
            if (nullptr == mTlsPtr.mActiveSuspendBarriers[i]) {
                availableBarrier = i;
                break;
            }
        }
        if (availableBarrier == kMaxSuspendBarriers) {
            // No barrier spaces available, we can't add another.
            return false;
        }
        mTlsPtr.mActiveSuspendBarriers[availableBarrier] = suspendBarrier;
        flags |= kActiveSuspendBarrier;
    }

    mTls32.mSuspendCount += delta;
    if (forDebugger) {
        mTls32.mDebugSuspendCount += delta;
    }

    if (mTls32.mSuspendCount == 0) {
        mSuspendRequesterToken = 0;
        AtomicClearFlag(kSuspendRequest);
    } else {
        /**
         * Somebody is asking: write down who, so that this thread - should
         * it come to be leaving while the asking is still on the books -
         * can tell "the one who suspended me is gone" from "the one who
         * suspended me is still coming back for me" (see
         * TransitionFromSuspendedToRunnable). Only the asking is written
         * down here; the flag below is set exactly as it was before.
         *
         * A thread that suspends itself (SuspendAll does, through Register)
         * writes itself down, and is therefore never one of the gone: it is
         * standing right here.
         */
        if ((delta > 0) && (nullptr != self)) {
            mSuspendRequesterToken = self->GetThreadToken();
        }
        // Two bits might be set simultaneously.
        mTls32.mStateAndFlags.mAsAtomicInt.FetchAndOrSequentiallyConsistent(flags);
        TriggerSuspend();
    }
    return true;
}

void NativeThread::PassActiveSuspendBarriers()
{
    while (true) {
        uint16_t currentFlags = mTls32.mStateAndFlags.mAsStruct.mFlags;
        if (LIKELY((currentFlags & kActiveSuspendBarrier) == 0)) {
            break;
        } else {
            PassActiveSuspendBarriers(this);
        }
    }
}

Boolean NativeThread::PassActiveSuspendBarriers(
    /* [in] */ NativeThread* self)
{
    // Grab the suspend_count lock and copy the current set of
    // barriers. Then clear the list and the flag. The ModifySuspendCount
    // function requires the lock so we prevent a race between setting
    // the kActiveSuspendBarrier flag and clearing it.
    AtomicInteger* passBarriers[kMaxSuspendBarriers];
    {
        NativeMutex::AutoLock lock(self, *Locks::sThreadSuspendCountLock);
        if (!ReadFlag(kActiveSuspendBarrier)) {
            // quick exit test: the barriers have already been claimed - this is
            // possible as there may be a race to claim and it doesn't matter
            // who wins.
            // All of the callers of this function (except the SuspendAllInternal)
            // will first test the kActiveSuspendBarrier flag without lock. Here
            // double-check whether the barrier has been passed with the
            // suspend_count lock.
            return false;
        }

        for (uint32_t i = 0; i < kMaxSuspendBarriers; ++i) {
            passBarriers[i] = mTlsPtr.mActiveSuspendBarriers[i];
            mTlsPtr.mActiveSuspendBarriers[i] = nullptr;
        }
        AtomicClearFlag(kActiveSuspendBarrier);
    }

    uint32_t barrierCount = 0;
    for (uint32_t i = 0; i < kMaxSuspendBarriers; i++) {
        AtomicInteger* pendingThreads = passBarriers[i];
        if (nullptr != pendingThreads) {
            Boolean done = false;
            do {
                int32_t curVal = pendingThreads->LoadRelaxed();
                CHECK(curVal > 0);

                // Reduce value by 1.
                done = pendingThreads->CompareExchangeWeakRelaxed(curVal, curVal - 1);
                if (done && (curVal - 1) == 0) {  // Weak CAS may fail spuriously.
                    futex(pendingThreads->Address(), FUTEX_WAKE, -1, nullptr, nullptr, 0);
                }
            } while (!done);

            ++barrierCount;
        }
    }

    CHECK(barrierCount > 0);

    return true;
}

void NativeThread::TransitionFromRunnableToSuspended(
    /* [in] */ NativeThreadState newState)
{
    CHECK(this == Current());
    // Change to non-runnable state, thereby appearing suspended to the system.
    TransitionToSuspendedAndRunCheckpoints(newState);
    // Mark the release of the share of the mutator_lock_.
    Locks::sMutatorLock->TransitionFromRunnableToSuspended(this);
    // Once suspended - check the active suspend barrier flag
    PassActiveSuspendBarriers();
}

Boolean NativeThread::SuspensionRequesterIsGone() const
{
    uint32_t token = mSuspendRequesterToken;
    if (0 == token) {
        return false;
    }
    NativeRuntime* runtime = NativeRuntime::Current();
    if (nullptr == runtime) {
        return false;
    }
    NativeThreadList* threadList = runtime->GetThreadList();
    if (nullptr == threadList) {
        return false;
    }
    /**
     * Only the thread list is asked, and not the thread itself: by now it
     * may be gone and taken its NativeThread with it.
     *
     * It is asked here, and not inside TransitionFromSuspendedToRunnable's
     * wait, for the sake of the order the locks are taken in: that wait is
     * made holding the suspend count lock, and registering a thread takes
     * the thread list lock first and the suspend count lock second. Asking
     * from in there would have the two in the wrong order.
     */
    NativeMutex::AutoLock lock(NativeThread::Current(), *Locks::sThreadListLock);
    return nullptr == threadList->FindThreadByToken(token);
}

NativeThreadState NativeThread::TransitionFromSuspendedToRunnable()
{
    union StateAndFlags oldStateAndFlags;
    oldStateAndFlags.mAsInt = mTls32.mStateAndFlags.mAsInt;
    int16_t oldState = oldStateAndFlags.mAsStruct.mState;

    CHECK(static_cast<NativeThreadState>(oldState) != kRunnable);

    do {
        Locks::sMutatorLock->AssertNotHeld(this);  // Otherwise we starve GC..
        oldStateAndFlags.mAsInt = mTls32.mStateAndFlags.mAsInt;

        CHECK(oldStateAndFlags.mAsStruct.mState == oldState);

        if (LIKELY(oldStateAndFlags.mAsStruct.mFlags == 0)) {
            // Optimize for the return from native code case - this is the fast path.
            // Atomically change from suspended to runnable if no suspend request pending.

            union StateAndFlags newStateAndFlags;
            newStateAndFlags.mAsInt = oldStateAndFlags.mAsInt;
            newStateAndFlags.mAsStruct.mState = kRunnable;

            // CAS the value with a memory barrier.
            if (LIKELY(mTls32.mStateAndFlags.mAsAtomicInt.CompareExchangeWeakAcquire(
                    oldStateAndFlags.mAsInt, newStateAndFlags.mAsInt))) {
                // Mark the acquisition of a share of the mutator_lock_.
                Locks::sMutatorLock->TransitionFromSuspendedToRunnable(this);
                break;
            }
        } else if ((oldStateAndFlags.mAsStruct.mFlags & kActiveSuspendBarrier) != 0) {
            PassActiveSuspendBarriers(this);
        } else if ((oldStateAndFlags.mAsStruct.mFlags & kSuspendRequest) != 0) {
            /**
             * A thread that is on its way out does not wait to be let go.
             *
             * It was suspended so that somebody could look at it - to make
             * a monitor out of a thin lock, say - and that somebody may
             * never come back: it may be waiting for a monitor of its own,
             * or it may be gone already. Whatever it wanted can no longer
             * be had from a thread that is leaving, and a thread that waits
             * here holds on to the thread list's own way out of the process
             * (nothing that has to pass the thread list can come to an end
             * while a thread is standing in it), so the wait is not merely
             * this thread's - it is everybody's.
             *
             * Only a suspension whose asker is gone is put down here. One
             * whose asker is still among the living is left alone: that
             * thread is still coming back for this one, and taking the
             * suspension off its hands would leave it looking at a thread
             * it believes is standing still.
             */
            if (IsUnregistering() && SuspensionRequesterIsGone()) {
                NativeThread* threadToPass = nullptr;
                {
                    NativeMutex::AutoLock lock(threadToPass,
                            *Locks::sThreadSuspendCountLock);
                    while (GetSuspendCount() > 0) {
                        ModifySuspendCount(this, -1, nullptr, false);
                    }
                }
                Logger::E("NativeThread",
                        "thread %u was left suspended by thread %u, which is"
                        " gone: it puts the suspension down and goes on"
                        " leaving",
                        GetThreadId(),
                        mSuspendRequesterToken & NativeThreadList::kThreadIdMask);
                continue;
            }

            // Wait while our suspend count is non-zero.

            // We pass null to the MutexLock as we may be in a situation where the
            // runtime is shutting down. Guarding ourselves from that situation
            // requires to take the shutdown lock, which is undesirable here.
            NativeThread* threadToPass = nullptr;
            NativeMutex::AutoLock lock(threadToPass, *Locks::sThreadSuspendCountLock);
            oldStateAndFlags.mAsInt = mTls32.mStateAndFlags.mAsInt;

            CHECK(oldStateAndFlags.mAsStruct.mState == oldState);

            while ((oldStateAndFlags.mAsStruct.mFlags & kSuspendRequest) != 0) {
                // Re-check when Thread::resume_cond_ is notified.
                NativeThread::sResumeCond->Wait(threadToPass);
                oldStateAndFlags.mAsInt = mTls32.mStateAndFlags.mAsInt;

                CHECK(oldStateAndFlags.mAsStruct.mState == oldState);
            }
            CHECK(GetSuspendCount() == 0);
        }
    } while (true);

    return static_cast<NativeThreadState>(oldState);
}

void NativeThread::ThreadExitCallback(
    /* [in] */ void* arg)
{
    NativeThread* self = reinterpret_cast<NativeThread*>(arg);

    /**
     * A thread this library brought in itself is taken out again here: the
     * pthread is over, and what stands for it in the thread list has no peer
     * to be told about and nobody to wait for it. Anything still written down
     * with this thread as its owner is told the owner is gone by Unregister
     * itself (see NativeMonitor::ThreadStillKnown), so nothing is left locked
     * for good.
     */
    if (self->mAttachedHere) {
        self->mAttachedHere = false;
        NativeRuntime* runtime = NativeRuntime::Current();
        if ((nullptr != runtime) && !runtime->IsShuttingDown(self)) {
            runtime->GetThreadList()->Unregister(self);
            return;
        }
    }

    if (self->mTls32.mThreadExitCheckCount == 0) {
        Logger::W("NativeThread",
                  "Native thread exiting without having called "
                  "DetachCurrentThread (maybe it's "
                  "going to use a pthread_key_create destructor?): %s",
                  self->ShortDump().string());
        CHECK(sIsStarted);
        pthread_setspecific(NativeThread::sPthreadKeySelf, self);
        self->mTls32.mThreadExitCheckCount = 1;
    } else {
        Logger::E("NativeThread",
                  "Native thread exited without calling "
                  "DetachCurrentThread: %s",
                  self->ShortDump().string());
    }
}

void NativeThread::Startup()
{
    CHECK(!sIsStarted);
    sIsStarted = true;

    pthread_key_create(&sPthreadKeySelf, NativeThread::ThreadExitCallback);

    if (nullptr != pthread_getspecific(sPthreadKeySelf)) {
        Logger::E("NativeThread", "Newly created pthread TLS slot is not nullptr");
    }

    // A thread that is asked to suspend waits on the resume condition until
    // its suspend count drops back to zero. The condition belongs to the
    // suspend count lock, which Locks::Init has made before the runtime
    // starts the threads up, so it can be made here and nowhere earlier.
    CHECK(nullptr != Locks::sThreadSuspendCountLock);
    sResumeCond = new NativeConditionVariable(
            String("thread resumption condition variable"), *Locks::sThreadSuspendCountLock);
    if (nullptr == sResumeCond) {
        Logger::E("NativeThread", "Out of memory when creating the resume condition");
    }
}

void NativeThread::FinishStartup()
{
    NativeRuntime* runtime = NativeRuntime::Current();
    CHECK(runtime->IsStarted());

    // Finish attaching the main thread.
    ScopedObjectAccess soa(NativeThread::Current());
    NativeThread::Current()->CreatePeer(String("main"), false, runtime->GetMainThreadGroup());
}

void NativeThread::Destroy()
{
    NativeThread* self = this;
    CHECK(self == NativeThread::Current());

    if (nullptr != mTlsPtr.mOPeer) {
        ScopedObjectAccess soa(self);
        // We may need to call user-supplied managed code, do this before final clean-up.
        RemoveFromThreadGroup(soa);

        // See the long comment in GetPeerThread() for why mTlsPtr.mPeer is
        // the right pointer to the Thread peer here. The old code cast
        // &Thread::mLock back to Thread*, which offset every field access
        // by offsetof(Thread, mLock); that wrote 0 into a slot several
        // dozen bytes past mNative (heap-buffer-overflow under ASan, silent
        // corruption in release) and locked the wrong SyncObject.
        Thread* tPeer = reinterpret_cast<Thread*>(mTlsPtr.mPeer);
        tPeer->mNative = 0;
        NativeRuntime* runtime = NativeRuntime::Current();
        if (nullptr != runtime) {
            runtime->GetRuntimeCallbacks()->ThreadDeath(self);
        }

        // Thread.join() is implemented as an Object.wait() on the Thread.lock
        // object. Signal anyone who is waiting.
        SyncObject* lock = &tPeer->mLock;
        if (nullptr != lock) {
            AutoLock locker(lock);
            lock->NotifyAll();
        }

        mTlsPtr.mOPeer = nullptr;
    }

    // Release the peer last: it owns the NativeObject that mTlsPtr.mOPeer
    // pointed to, and this reference is what kept the peer alive for the whole
    // lifetime of this native thread.
    if (mTlsPtr.mPeer != 0) {
        Thread* tPeer = reinterpret_cast<Thread*>(mTlsPtr.mPeer);
        mTlsPtr.mPeer = 0;
        tPeer->Release(reinterpret_cast<HANDLE>(this));
    }

    // sigaltstack() only ever changes the alternate stack of the thread that
    // calls it, so the stack has to be switched off here, while this thread is
    // still the one running, and not in the destructor, which may run on
    // another thread.
    TearDownAlternateSignalStack();
}

void NativeThread::RemoveFromThreadGroup(
    /* [in] */ ScopedObjectAccess& soa)
{
    // See the long comment in GetPeerThread() for why mTlsPtr.mPeer is
    // the right pointer to the Thread peer here. Reading tPeer->mGroup
    // through the mOPeer/mCcmObject path returned whatever garbage sat
    // sizeof(Thread::mLock) bytes into the real Thread, and passing that
    // wrong tPeer to ThreadGroup::ThreadTerminated corrupted the group's
    // tracking list -- which is what eventually caused a peer to be
    // missing or freed while another thread still held a reference to it.
    Thread* tPeer = reinterpret_cast<Thread*>(mTlsPtr.mPeer);
    IThreadGroup* group = tPeer->mGroup;
    if (nullptr != group) {
        ScopedThreadStateChange tsc(soa.Self(), kNative);
        group->ThreadTerminated(tPeer);
    }
}

#if defined(__android__)
void NativeThread::SetUpAlternateSignalStack()
{
    // Bionic does this for us.
}

void NativeThread::TearDownAlternateSignalStack()
{
    // Nothing was allocated, so nothing is to be freed.
}
#elif defined(__linux__)
static void SigAltStack(stack_t* newStack, stack_t* oldStack)
{
    int ret = sigaltstack(newStack, oldStack);
    if (-1 == ret) {
        int err = errno;

        Logger::E("NativeThread", "sigaltstack failed: errno=%d, strerror=%s", err, strerror(err));
    }
}

void NativeThread::SetUpAlternateSignalStack()
{
    // The default SIGSTKSZ on linux is 8K.  If we do any logging in a signal
    // handler or do a stack unwind, this is too small.  We allocate 32K
    // instead of the minimum signal stack size.
    // TODO: We shouldn't do logging (with locks) in signal handlers.
    //
    // IMPORTANT: this must be a function-local static, not a namespace-scope
    // one. When compiled with _GNU_SOURCE on glibc >= 2.34, MINSIGSTKSZ
    // expands to sysconf(_SC_MINSIGSTKSZ), a runtime call, so a namespace-
    // scope initializer is not a compile-time constant and runs from
    // .init_array. A worker thread may then reach this code before
    // libcore.so's dynamic init completes and observe ss_size = 0, which
    // makes sigaltstack() fail with ENOMEM ("sigaltstack failed"). A local
    // static is initialized on first use (thread-safe) and is guaranteed to
    // hold a valid value by the time it is read here.
    static int kHostAltSigStackSize = 32 * KB < MINSIGSTKSZ ? MINSIGSTKSZ : 32 * KB;

    // Create and set an alternate signal stack.
    stack_t ss;
    ss.ss_sp = new uint8_t[kHostAltSigStackSize];
    ss.ss_size = kHostAltSigStackSize;
    ss.ss_flags = 0;
    CHECK(nullptr != ss.ss_sp);
    SigAltStack(&ss, nullptr);

    // The kernel keeps no copy of the memory and answers no question about
    // it, so this is the only record of what is to be freed.
    mAltSigStack = ss.ss_sp;

    // Double-check that it worked.
    ss.ss_sp = nullptr;
    SigAltStack(nullptr, &ss);
    Logger::V("NativeThread", "Alternate signal stack is %lu at %p", ss.ss_size, ss.ss_sp);
}

void NativeThread::TearDownAlternateSignalStack()
{
    if (nullptr == mAltSigStack) {
        return;
    }

    // Tell the kernel to stop handing signals on this thread a stack that is
    // about to be freed: a signal taken after this point runs on the regular
    // stack, which is what a thread without an alternate stack does anyway.
    stack_t ss;
    ss.ss_sp = nullptr;
    ss.ss_size = 0;
    ss.ss_flags = SS_DISABLE;
    SigAltStack(&ss, nullptr);

    delete[] reinterpret_cast<uint8_t*>(mAltSigStack);
    mAltSigStack = nullptr;
}
#endif

Boolean NativeThread::Interrupted()
{
    NativeMutex::AutoLock lock(Current(), *mWaitMutex);
    Boolean interrupted = IsInterruptedLocked();
    SetInterruptedLocked(false);
    return interrupted;
}

Boolean NativeThread::IsInterrupted()
{
    NativeMutex::AutoLock lock(Current(), *mWaitMutex);
    return IsInterruptedLocked();
}

void NativeThread::Interrupt(
    /* [in] */ NativeThread* self)
{
    NativeMutex::AutoLock lock(self, *mWaitMutex);
    if (mInterrupted) {
        return;
    }
    mInterrupted = true;
    NotifyLocked(self);
}

void NativeThread::Notify()
{
    NativeThread* self = Current();
    NativeMutex::AutoLock lock(self, *mWaitMutex);
    NotifyLocked(self);
}

void NativeThread::NotifyLocked(
    /* [in] */ NativeThread* self)
{
    if (nullptr != mWaitMonitor) {
        mWaitCond->Signal(self);
    }
}

void NativeThread::SetHeldMutex(
    /* [in] */ LockLevel level,
    /* [in] */ BaseMutex* mutex)
{
    mTlsPtr.mHeldMutexes[level] = mutex;
}

#if defined(__android__)
static const int kNiceValues[10] = {
    ANDROID_PRIORITY_LOWEST,  // 1 (MIN_PRIORITY)
    ANDROID_PRIORITY_BACKGROUND + 6,
    ANDROID_PRIORITY_BACKGROUND + 3,
    ANDROID_PRIORITY_BACKGROUND,
    ANDROID_PRIORITY_NORMAL,  // 5 (NORM_PRIORITY)
    ANDROID_PRIORITY_NORMAL - 2,
    ANDROID_PRIORITY_NORMAL - 4,
    ANDROID_PRIORITY_URGENT_DISPLAY + 3,
    ANDROID_PRIORITY_URGENT_DISPLAY + 2,
    ANDROID_PRIORITY_URGENT_DISPLAY  // 10 (MAX_PRIORITY)
};

void NativeThread::SetNativePriority(
    /* [in] */ int newPriority)
{
    if (newPriority < 1 || newPriority > 10) {
        Logger::W("NativeThread", "bad priority %d", newPriority);
        newPriority = 5;
    }

    int newNice = kNiceValues[newPriority - 1];
    pid_t tid = GetTid();

    if (newNice >= ANDROID_PRIORITY_BACKGROUND) {
        set_sched_policy(tid, SP_BACKGROUND);
    } else if (getpriority(PRIO_PROCESS, tid) >= ANDROID_PRIORITY_BACKGROUND) {
        set_sched_policy(tid, SP_FOREGROUND);
    }

    if (setpriority(PRIO_PROCESS, tid, newNice) != 0) {
        Logger::W("NativeThread", "setPriority(PRIO_PROCESS, %d, %d) failed", tid, newNice);
    }
}

int NativeThread::GetNativePriority()
{
    errno = 0;
    int nativePriority = getpriority(PRIO_PROCESS, 0);
    if (nativePriority == -1 && errno != 0) {
        Logger::W("NativeThread", "getpriority failed");
        return kNormThreadPriority;
    }

    int managedPriority = kMinThreadPriority;
    for (Integer i = 0; i < ArrayLength(kNiceValues); i++) {
        if (nativePriority >= kNiceValues[i]) {
            break;
        }
        managedPriority++;
    }
    if (managedPriority > kMaxThreadPriority) {
        managedPriority = kMaxThreadPriority;
    }
    return managedPriority;
}
#elif defined(__linux__)
void NativeThread::SetNativePriority(
    /* [in] */ int newPriority)
{
    // Do nothing.
}

int NativeThread::GetNativePriority()
{
    return kNormThreadPriority;
}
#endif

Boolean NativeThread::HoldsLock(
    /* [in] */ NativeObject* object)
{
    return nullptr != object && object->GetLockOwnerThreadId() == GetThreadId();
}

Boolean NativeThread::ProtectStack(
    /* [in] */ Boolean fatalOnError)
{
    void* pregion = mTlsPtr.mStackBegin - kStackOverflowProtectedSize;
    Logger::V("NativeThread", "Protecting stack at %p", pregion);
    if (mprotect(pregion, kStackOverflowProtectedSize, PROT_NONE) == -1) {
        if (fatalOnError) {
            Logger::E("NativeThread",
                      "Unable to create protected region in stack for implicit overflow check. "
                      "Reason: %s size: %lu",
                      strerror(errno), kStackOverflowProtectedSize);
        }
        return false;
    }
    return true;
}

Boolean NativeThread::UnprotectStack()
{
    void* pregion = mTlsPtr.mStackBegin - kStackOverflowProtectedSize;
    Logger::V("NativeThread", "Unprotecting stack at %p", pregion);
    return mprotect(pregion, kStackOverflowProtectedSize, PROT_READ | PROT_WRITE) == 0;
}

}  // namespace core
}  // namespace como
