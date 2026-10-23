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

#include "libcore.h"
#include "como/core/NativeMonitor.h"
#include "como/core/NativeMonitorPool.h"
#include "como/core/NativeMutex.h"
#include "como/core/NativeObject.h"
#include "como/core/NativeThreadList.h"
#include "como/core/NativeTimeUtils.h"
#include <comolog.h>
#include <cstdio>
#include <cstdlib>
#include <inttypes.h>
#include <pthread.h>

namespace como {
namespace core {

NativeMonitor::NativeMonitor(
    /* [in] */ NativeThread* self,
    /* [in] */ NativeThread* owner,
    /* [in] */ NativeObject* obj,
    /* [in] */ MonitorId id)
    : mMonitorLock(String("a monitor lock"), kMonitorLock),
      mMonitorContenders(String("monitor contenders"), mMonitorLock),
      mNumWaiters(0),
      mOwner(owner),
      mOwnerToken((nullptr != owner) ? owner->GetThreadToken() : 0),
      mLockCount(0),
      mObj(obj),
      mWaitSet(nullptr),
      mMonitorId(id),
      mNextFree(nullptr)
{
    // We should only inflate a lock if the owner is ourselves or suspended. This avoids a race
    // with the owner unlocking the thin-lock.
    CHECK(nullptr == owner || owner == self || owner->IsSuspended());
    // The identity hash code is set for the life time of the monitor.
}

Boolean NativeMonitor::Install(
    /* [in] */ NativeThread* self)
{
    NativeMutex::AutoLock lock(self, mMonitorLock);
    CHECK(nullptr == mOwner || mOwner == self || mOwner->IsSuspended());
    // Propagate the lock state.
    NativeLockWord lw(GetObject()->GetLockWord(false));
    switch (lw.GetState()) {
        case NativeLockWord::kThinLocked: {
            // The lock word has room for the id alone; what was written down
            // here is the id and the count that came with it.
            CHECK((mOwnerToken & NativeThreadList::kThreadIdMask) ==
                                                        lw.ThinLockOwner());
            mLockCount = lw.ThinLockCount();
            break;
        }
        case NativeLockWord::kFatLocked: {
            // The owner_ is suspended but another thread beat us to install a monitor.
            return false;
        }
        case NativeLockWord::kUnlocked: {
            // The thin-lock owner may have released the object after the
            // contender decided to inflate it.  Do not publish a fat lock
            // whose recorded owner no longer owns the object; the caller
            // will re-read the lock word and retry.
            return false;
        }
        default: {
            Logger::E("NativeMonitor", "Invalid monitor state %d", lw.GetState());
            return false;
        }
    }
    NativeLockWord fat(this);
    // Publish the updated lock word, which may race with other threads.
    return GetObject()->CasLockWordWeakRelease(lw, fat);
}

void NativeMonitor::AppendToWaitSet(
    /* [in] */ NativeThread* thread)
{
    CHECK(owner_ == NativeThread::Current());
    CHECK(nullptr != thread);
    CHECK(nullptr == thread->GetWaitNext());
    if (nullptr == mWaitSet) {
        mWaitSet = thread;
        return;
    }

    // push_back.
    NativeThread* t = mWaitSet;
    while (nullptr != t->GetWaitNext()) {
        t = t->GetWaitNext();
    }
    t->SetWaitNext(thread);
}

void NativeMonitor::RemoveFromWaitSet(
    /* [in] */ NativeThread* thread)
{
    CHECK(owner_ == NativeThread::Current());
    CHECK(nullptr != thread);
    if (nullptr == mWaitSet) {
        return;
    }
    if (mWaitSet == thread) {
        mWaitSet = thread->GetWaitNext();
        thread->SetWaitNext(nullptr);
        return;
    }

    NativeThread* t = mWaitSet;
    while (nullptr != t->GetWaitNext()) {
        if (t->GetWaitNext() == thread) {
            t->SetWaitNext(thread->GetWaitNext());
            thread->SetWaitNext(nullptr);
            return;
        }
        t = t->GetWaitNext();
    }
}

Boolean NativeMonitor::OwnedBy(
    /* [in] */ const NativeThread* self) const
{
    return (mOwner == self) && (mOwnerToken == self->GetThreadToken());
}

Boolean NativeMonitor::TryLockLocked(
    /* [in] */ NativeThread* self)
{
    if (nullptr == mOwner) {
        mOwner = self;
        mOwnerToken = self->GetThreadToken();
        CHECK(mLockCount == 0);
    }
    else if (OwnedBy(self)) {
        mLockCount++;
    }
    else {
        return false;
    }
    return true;
}

ECode NativeMonitor::TryLock(
    /* [in] */ NativeThread* self)
{
    NativeMutex::AutoLock lock(self, mMonitorLock);
    return TryLockLocked(self);
}

/*
 * Set COMO_LOCK_TRACE to have every thread that settles down to wait for a
 * monitor say who it is waiting for. It changes nothing about the wait itself.
 */
static Boolean TraceMonitorWaits()
{
    return nullptr != getenv("COMO_LOCK_TRACE");
}

/*
 * How long a waiter sleeps before it looks again at who owns the monitor, and
 * how long it waits before it asks whether the thread it is waiting for is
 * still one of the living.
 */
static const int64_t kMonitorWaitSliceMs = 250;
static const uint64_t kOrphanCheckAfterMs = 3000;

/*
 * Is the thread this token was taken from still one of the living?
 *
 * A thread that went away holding a monitor never hands it back, and every
 * thread that comes to this monitor afterwards waits for the rest of the
 * process' life: that is a process that stops, with nothing in a log to say
 * why.
 *
 * Asked of the id alone this question used to be answered by whoever had been
 * given the id since - a thread that has nothing to do with this monitor - and
 * a monitor whose owner really was gone was then left to nobody, forever. It
 * is the token that is asked about here: the id and the count of times it had
 * been given out before, which no two holders of the id ever share.
 *
 * What is answered when there is nobody left to ask is the whole of the
 * question. The living are counted in the runtime's thread list; a runtime
 * that is not there (it has not been started, or the process is on its way out
 * and it has been) counts nobody, and - see NativeThread::Current() - may not
 * even have a thread to ask from. Answering "yes" to "is the owner still
 * among the living?" there is an answer nobody can check, and it is the
 * answer that keeps the wait going: a waiter told its owner is alive waits
 * for the rest of the process' life, and a process whose own thread is still
 * waiting on a monitor of its own does not come to an end. What is known is
 * what is answered here, and where nothing is known there is nobody who can
 * be said to hold this monitor, so it is given over.
 *
 * Only the absence of the living themselves is answered that way. A thread
 * that cannot say who it is - NativeThread::Current() answers nobody for
 * reasons of its own (see there), among them a TLS slot left over from a
 * thread that is gone - knows nothing about the owner, and is not evidence
 * that the owner is gone either; it is still fit to ask the list, and it does.
 */
static Boolean ThreadStillKnown(
    /* [in] */ uint32_t token)
{
    NativeRuntime* runtime = NativeRuntime::Current();
    if (nullptr == runtime) {
        return false;
    }
    NativeThreadList* threadList = runtime->GetThreadList();
    if (nullptr == threadList) {
        return false;
    }
    NativeMutex::AutoLock lock(NativeThread::Current(), *Locks::sThreadListLock);
    NativeThread* owner = threadList->FindThreadByToken(token);
    if (nullptr == owner) {
        return false;
    }
    /**
     * A thread that is on its way out is not one of the living as far as a
     * monitor is concerned.
     *
     * Leaving - taking itself off the thread list - is the last thing a
     * thread does, and it does not come back from it to unlock anything:
     * what it holds by then it has left behind. Waiting for such a thread
     * is waiting for something that cannot happen, and it is not only the
     * one waiting that pays for it: a thread that is leaving can be kept
     * from leaving by a monitor of its own (the group it is removing itself
     * from is one), so the monitor it left behind is held by a thread that
     * is held by that monitor, and the two of them wait for each other for
     * as long as the process lasts.
     */
    if (owner->IsUnregistering()) {
        Logger::E("NativeMonitor",
                "thread %u is still in the thread list but is leaving: it is"
                " not one that will come back for what it holds",
                token & NativeThreadList::kThreadIdMask);
        return false;
    }
    return true;
}

ECode NativeMonitor::Lock(
    /* [in] */ NativeThread* self)
{
    NativeMutex::AutoLock lock(self, mMonitorLock);
    while (true) {
        if (TryLockLocked(self)) {
            return NOERROR;
        }
        // Do this before releasing the lock so that we don't get deflated.
        size_t numWaiters = mNumWaiters;
        mNumWaiters++;

        mMonitorLock.Unlock(self);  // Let go of locks in order.
        self->SetMonitorEnterObject(GetObject());
        {
            self->TransitionFromRunnableToSuspended(kBlocked);
            mMonitorLock.Lock(self);  // Reacquire monitor_lock_ to Wait.
            if (nullptr != mOwner) {            // Did the owner_ give the lock up?
                /*
                 * COMO_LOCK_TRACE says every time a thread settles down to wait
                 * for a monitor: who waits, who it waits for, and on what.
                 */
                if (TraceMonitorWaits()) {
                    Logger::E("NativeMonitor",
                            "waiting: waiter tid %d for monitor owned by thread"
                            " %u, lock count %" PRId32 ", waiters %zu,"
                            " object %p",
                            self->GetTid(),
                            mOwnerToken & NativeThreadList::kThreadIdMask,
                            mLockCount,
                            mNumWaiters, GetObject());
                }

                /*
                 * Waiting a slice at a time, not all at once.
                 *
                 * Two things can keep a waiter here with nobody coming for it.
                 * A wake-up can go missing, and when these are the contenders
                 * of a monitor, nothing else ever comes along to nudge the
                 * sleeper. Or the thread that owned the monitor can have gone
                 * away without handing it back, which no amount of waiting will
                 * mend. So: look again now and then, and when the wait has been
                 * long enough to be suspicious, ask the thread list whether the
                 * owner is still among the living. If it is not, take the
                 * monitor, say so loudly, and let everybody in. Either way the
                 * process keeps going, and the log tells why it had to wait.
                 */
                uint64_t waitedMs = 0;
                uint64_t reportedMs = 0;
                while (nullptr != mOwner) {
                    Boolean timedOut = mMonitorContenders.TimedWait(self,
                            kMonitorWaitSliceMs, 0);
                    waitedMs += kMonitorWaitSliceMs;
                    if (nullptr == mOwner) {
                        if (timedOut) {
                            /*
                             * Nobody said anything: the monitor was free all
                             * along and only looking again found it out. This
                             * is the missing wake-up a process used to be lost
                             * to - the wait would have gone on for as long as
                             * the process lived.
                             */
                            Logger::E("NativeMonitor",
                                    "monitor %p was free when tid %d looked again"
                                    " after waiting %" PRIu64 " ms: its wake-up"
                                    " never came (object %p)",
                                    this, self->GetTid(), waitedMs, GetObject());
                        }
                        break;
                    }
                    if (waitedMs < kOrphanCheckAfterMs) {
                        continue;
                    }
                    waitedMs = 0;

                    /**
                     * The id was written down when the monitor was taken; the
                     * owner itself is not asked, because by now it may have
                     * gone away and taken its NativeThread with it.
                     */
                    uint32_t ownerToken = mOwnerToken;
                    mMonitorLock.Unlock(self);
                    Boolean ownerIsKnown = ThreadStillKnown(ownerToken);
                    mMonitorLock.Lock(self);

                    if ((nullptr != mOwner) &&
                            (mOwnerToken == ownerToken) &&
                            !ownerIsKnown) {
                        Logger::E("NativeMonitor",
                                "monitor %p was left locked by thread %u, which is"
                                " gone: taking the monitor over from it"
                                " (object %p, waiters %zu)",
                                this, ownerToken & NativeThreadList::kThreadIdMask,
                                GetObject(), mNumWaiters);
                        mOwner = nullptr;
                        mOwnerToken = 0;
                        mLockCount = 0;
                        mMonitorContenders.Signal(self);
                        break;
                    }
                    reportedMs += kOrphanCheckAfterMs;
                    Logger::E("NativeMonitor",
                            "waited %" PRIu64 " ms for %p, held by thread %u"
                            " (waiters %zu)",
                            reportedMs, GetObject(),
                            ownerToken & NativeThreadList::kThreadIdMask,
                            mNumWaiters);
                }
            }
            mMonitorLock.Unlock(self);
            self->TransitionFromSuspendedToRunnable();
        }
        self->SetMonitorEnterObject(nullptr);
        mMonitorLock.Lock(self);  // Reacquire locks in order.
        --mNumWaiters;
    }
}

static String ThreadToString(
    /* [in] */ NativeThread* thread)
{
    if (nullptr == thread) {
        return String("nullptr");
    }
    return thread->ShortDump();
}

/**
 * The thread this was written down about, if it is still one of the living.
 *
 * It is asked by the token first, which is what a monitor writes down, and
 * then by the id, which is all a lock word has room for: a message that has
 * only an id to go on may name a thread the id has been given to since, which
 * is a poorer answer than none, but it is a message and nothing hangs on it.
 */
static NativeThread* FindThreadByWhatItWasKnownBy(
    /* [in] */ NativeThreadList* threadList,
    /* [in] */ uint32_t tokenOrId)
{
    NativeThread* thread = threadList->FindThreadByToken(tokenOrId);
    if (nullptr == thread) {
        thread = threadList->FindThreadByThreadId(
                tokenOrId & NativeThreadList::kThreadIdMask);
    }
    return thread;
}

ECode NativeMonitor::FailedUnlock(
    /* [in] */ NativeObject* obj,
    /* [in] */ uint32_t expectedOwner,
    /* [in] */ uint32_t foundOwner,
    /* [in] */ NativeMonitor* monitor)
{
    // Acquire thread list lock so threads won't disappear from under us.
    String currentOwnerString;
    String expectedOwnerString;
    String foundOwnerString;
    uint32_t currentOwner = 0;
    {
        NativeMutex::AutoLock lock(NativeThread::Current(), *Locks::sThreadListLock);
        NativeThreadList* const threadList = NativeRuntime::Current()->GetThreadList();
        NativeThread* expected = FindThreadByWhatItWasKnownBy(threadList, expectedOwner);
        NativeThread* found = FindThreadByWhatItWasKnownBy(threadList, foundOwner);

        /**
         * Re-read owner now that we hold lock.
         *
         * What is read is what was written down in the monitor, and the
         * thread is looked up by it - it is not asked anything itself,
         * because mOwner can point at memory that has been given to somebody
         * else since. Not finding the thread is not a mistake here: it is one
         * of the things this message is for.
         */
        // Unlock is holding mMonitorLock while it asks this of the monitor,
        // and the lock is not one a thread may ask for twice.
        currentOwner = (nullptr != monitor) ? monitor->GetOwnerTokenLocked() : 0;
        NativeThread* current = (0 == currentOwner) ? nullptr :
                FindThreadByWhatItWasKnownBy(threadList, currentOwner);
        // Get short descriptions of the threads involved.
        currentOwnerString = ((nullptr != current) ?
                ThreadToString(current) : String("a thread that is gone"));
        expectedOwnerString = ((nullptr != expected) ? ThreadToString(expected) : String("unnamed"));
        foundOwnerString = ((nullptr != found) ? ThreadToString(found) : String("unnamed"));
    }

    if (0 == currentOwner) {
        if (0 == foundOwner) {
            Logger::E("NativeMonitor",
                      "unlock of unowned monitor on object of type '%s'"
                      " on thread '%s'",
                      NativeObject::PrettyTypeOf(obj).string(), expectedOwnerString.string());
            return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
        }
        else {
            // Race: the original read found an owner but now there is none
            Logger::E("NativeMonitor",
                      "unlock of monitor owned by '%s' on object of type '%s'"
                      " (where now the monitor appears unowned) on thread '%s'",
                      foundOwnerString.string(), NativeObject::PrettyTypeOf(obj).string(),
                      expectedOwnerString.string());
            return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
        }
    }
    else {
        if (foundOwner == 0) {
            // Race: originally there was no owner, there is now
            Logger::E("NativeMonitor",
                      "unlock of monitor owned by '%s' on object of type '%s'"
                      " (originally believed to be unowned) on thread '%s'",
                      currentOwnerString.string(), NativeObject::PrettyTypeOf(obj).string(),
                      expectedOwnerString.string());
            return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
        }
        else {
            if (foundOwner != currentOwner) {
                // Race: originally found and current owner have changed
                Logger::E("NativeMonitor",
                          "unlock of monitor originally owned by '%s' (now"
                          " owned by '%s') on object of type '%s' on thread '%s'",
                          foundOwnerString.string(), currentOwnerString.string(),
                          NativeObject::PrettyTypeOf(obj).string(), expectedOwnerString.string());
                return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
            }
            else {
                Logger::E("NativeMonitor",
                          "unlock of monitor owned by '%s' on object of type '%s'"
                          " on thread '%s",
                          currentOwnerString.string(), NativeObject::PrettyTypeOf(obj).string(),
                          expectedOwnerString.string());
                return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
            }
        }
    }
}

ECode NativeMonitor::Unlock(
    /* [in] */ NativeThread* self)
{
    CHECK(nullptr != self);
    {
        NativeMutex::AutoLock lock(self, mMonitorLock);
        NativeThread* owner = mOwner;
        if (OwnedBy(self)) {
            // We own the monitor, so nobody else can be in here.
            if (mLockCount == 0) {
                mOwner = nullptr;
                mOwnerToken = 0;
                // Wake a contender.
                mMonitorContenders.Signal(self);
            }
            else {
                mLockCount--;
            }
            return NOERROR;
        }
        /**
         * owner != self: gather diagnostics for FailedUnlock.
         *
         * The owner is not asked anything. It may be a thread that owned
         * this monitor and then went away without handing it back, and what
         * mOwner points at is then memory that has been given to somebody
         * else. The id was written down when the monitor was taken, and that
         * is what is looked at here.
         */
        uint32_t ownerToken = (nullptr != owner) ? mOwnerToken : 0;
        return FailedUnlock(GetObject(), self->GetThreadToken(), ownerToken, this);
    }
}

ECode NativeMonitor::Wait(
    /* [in] */ NativeThread* self,
    /* [in] */ int64_t ms,
    /* [in] */ int32_t ns,
    /* [in] */ Boolean interruptShouldThrow,
    /* [in] */ NativeThreadState why)
{
    CHECK(nullptr != self);
    CHECK(why == kTimedWaiting || why == kWaiting || why == kSleeping);

    mMonitorLock.Lock(self);

    // Make sure that we hold the lock.
    if (!OwnedBy(self)) {
        mMonitorLock.Unlock(self);
        Logger::E("NativeMonitor", "object not locked by thread before wait()");
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }

    // We need to turn a zero-length timed wait into a regular wait because
    // Object.wait(0, 0) is defined as Object.wait(0), which is defined as Object.wait().
    if (why == kTimedWaiting && (ms == 0 && ns == 0)) {
        why = kWaiting;
    }

    // Enforce the timeout range.
    if (ms < 0 || ns < 0 || ns > 999999) {
        mMonitorLock.Unlock(self);
        Logger::E("NativeMonitor", "timeout arguments out of range: ms=%" PRId64 " ns=%d", ms, ns);
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }

    /*
     * Add ourselves to the set of threads waiting on this monitor, and
     * release our hold.  We need to let it go even if we're a few levels
     * deep in a recursive lock, and we need to restore that later.
     *
     * We append to the wait set ahead of clearing the count and owner
     * fields so the subroutine can check that the calling thread owns
     * the monitor.  Aside from that, the order of member updates is
     * not order sensitive as we hold the pthread mutex.
     */
    /**
     * A thread that waits is not running, and says so here.
     *
     * Two things come of it. Thread::getState() answers WAITING or
     * TIMED_WAITING the way java's does (until now every thread of this
     * library answered RUNNABLE while it waited or slept). And a thread in a
     * wait may be suspended where it stands: a monitor whose owner is here can
     * be taken over by another thread instead of that thread spinning at it,
     * where before the owner's state said runnable and nothing brought it to a
     * place where it could be suspended.
     */
    Boolean saidWaiting = (kRunnable == self->GetState());
    if (saidWaiting) {
        self->TransitionFromRunnableToSuspended(why);
    }

    AppendToWaitSet(self);
    mNumWaiters++;
    Integer prevLockCount = mLockCount;
    mLockCount = 0;
    mOwner = nullptr;
    mOwnerToken = 0;

    Boolean wasInterrupted = false;
    {
        // Pseudo-atomically wait on self's wait_cond_ and release the monitor lock.
        NativeMutex::AutoLock lock(self, *self->GetWaitMutex());

        // Set wait_monitor_ to the monitor object we will be waiting on. When wait_monitor_ is
        // non-null a notifying or interrupting thread must signal the thread's wait_cond_ to wake
        // it up.
        CHECK(nullptr == self->GetWaitMonitor());
        self->SetWaitMonitor(this);

        // Release the monitor lock.
        mMonitorContenders.Signal(self);
        mMonitorLock.Unlock(self);

        // Handle the case where the thread was interrupted before we called wait().
        if (self->IsInterruptedLocked()) {
            wasInterrupted = true;
        }
        else {
            // Wait for a notification or a timeout to occur.
            if (why == kWaiting) {
                self->GetWaitConditionVariable()->Wait(self);
            }
            else {
                CHECK(why == kTimedWaiting || why == kSleeping);
                self->GetWaitConditionVariable()->TimedWait(self, ms, ns);
            }
            wasInterrupted = self->IsInterruptedLocked();
        }
    }

    {
        // We reset the thread's wait_monitor_ field after transitioning back to runnable so
        // that a thread in a waiting/sleeping state has a non-null wait_monitor_ for debugging
        // and diagnostic purposes. (If you reset this earlier, stack dumps will claim that threads
        // are waiting on "null".)
        NativeMutex::AutoLock lock(self, *self->GetWaitMutex());
        CHECK(nullptr != self->GetWaitMonitor());
        self->SetWaitMonitor(nullptr);
    }

    ECode ec = NOERROR;

    // Allocate the interrupted exception not holding the monitor lock since it may cause a GC.
    // If the GC requires acquiring the monitor for enqueuing cleared references, this would
    // cause a deadlock if the monitor is held.
    if (wasInterrupted && interruptShouldThrow) {
        /*
         * We were interrupted while waiting, or somebody interrupted an
         * un-interruptible thread earlier and we're bailing out immediately.
         *
         * The doc sayeth: "The interrupted status of the current thread is
         * cleared when this exception is thrown."
         */
        {
            NativeMutex::AutoLock lock(self, *self->GetWaitMutex());
            self->SetInterruptedLocked(false);
        }
        ec = E_INTERRUPTED_EXCEPTION;
    }

    // Re-acquire the monitor and lock.
    Lock(self);
    mMonitorLock.Lock(self);
    self->GetWaitMutex()->AssertNotHeld(self);

    /*
     * We remove our thread from wait set after restoring the count
     * and owner fields so the subroutine can check that the calling
     * thread owns the monitor. Aside from that, the order of member
     * updates is not order sensitive as we hold the pthread mutex.
     */
    mOwner = self;
    mOwnerToken = self->GetThreadToken();
    mLockCount = prevLockCount;
    --mNumWaiters;
    RemoveFromWaitSet(self);

    mMonitorLock.Unlock(self);

    if (saidWaiting) {
        self->TransitionFromSuspendedToRunnable();
    }

    return ec;
}

void NativeMonitor::Inflate(
    /* [in] */ NativeThread* self,
    /* [in] */ NativeThread* owner,
    /* [in] */ NativeObject* obj)
{
    CHECK(nullptr != self);
    CHECK(nullptr != obj);
    // Allocate and acquire a new monitor.
    NativeMonitor* m = NativeMonitorPool::CreateMonitor(self, owner, obj);
    CHECK(nullptr != m);
    if (m->Install(self)) {
        Logger::V("NativeMonitor", "monitor: thread%d created monitor %p for object %p",
                  owner->GetThreadId(), m, obj);
        NativeRuntime::Current()->GetMonitorList()->Add(m);
        // The lock word may have been deflated by another thread since
        // Install() answered. A monitor that stays in the list while
        // the object answers a lock word that is not fat is a monitor
        // held for an object that no longer has one, and it is read
        // by whoever inflates that object next. It is taken back out
        // of the list and given back rather than left hanging.
        if (obj->GetLockWord(true).GetState() != NativeLockWord::kFatLocked) {
            Logger::E("NativeMonitor",
                      "monitor %p was deflated while it was being installed", m);
            NativeRuntime::Current()->GetMonitorList()->Remove(m);
            NativeMonitorPool::ReleaseMonitor(self, m);
        }
    } else {
        NativeMonitorPool::ReleaseMonitor(self, m);
    }
}

Boolean NativeMonitor::InflateThinLocked(
    /* [in] */ NativeThread* self,
    /* [in] */ NativeObject* obj,
    /* [in] */ NativeLockWord lockWord)
{
    CHECK(lockWord.GetState() == NativeLockWord::kThinLocked);
    uint32_t ownerThreadId = lockWord.ThinLockOwner();
    if (ownerThreadId == self->GetThreadId()) {
        // We own the monitor, we can easily inflate it.
        Inflate(self, self, obj);
        return true;
    } else {
        NativeThreadList* threadList = NativeRuntime::Current()->GetThreadList();
        // Suspend the owner, inflate. First change to blocked and give up mutator_lock_.
        self->SetMonitorEnterObject(obj);
        Boolean timedOut;
        self->TransitionFromRunnableToSuspended(kBlocked);
        /**
         * A short time is waited for, and not the ten seconds a thread is kept
         * for: what is being waited for is a lock, and a caller that cannot get
         * it comes back and asks again. The thread that holds it may be in the
         * middle of a native call - a queue, a socket, a mutex of the platform -
         * where it is not at a place it can be suspended, and its state says
         * kRunnable all the while (measured: every suspension that timed out in
         * the stress had an owner in state 67, kRunnable, blocked in a
         * syscall). Ten seconds spent on that is ten seconds of the caller's
         * life, and it ends where it started: the lock is still thin, the owner
         * still holds it, and the caller tries again.
         */
        NativeThread* owner = threadList->SuspendThreadByThreadId(ownerThreadId,
                                    false, &timedOut, 2ULL * 1000 * 1000);
        self->TransitionFromSuspendedToRunnable();
        if (nullptr != owner) {
            // We succeeded in suspending the thread, check the lock's status didn't change.
            lockWord = obj->GetLockWord(true);
            if ((lockWord.GetState() == NativeLockWord::kThinLocked) &&
                                                (lockWord.ThinLockOwner() == ownerThreadId)) {
                // Go ahead and inflate the lock.
                Inflate(self, owner, obj);
            }
            threadList->Resume(owner, false);
            self->SetMonitorEnterObject(nullptr);
            return true;
        }
        self->SetMonitorEnterObject(nullptr);
        return false;
    }
}

ECode NativeMonitor::MonitorEnter(
    /* [in] */ NativeThread* self,
    /* [in] */ NativeObject* obj,
    /* [in] */ Boolean trylock)
{
    if (nullptr == self) {
        // Who is holding a monitor is written down in its lock word as a
        // thread, so a thread this library has never been told about - one
        // made some other way, by std::thread, say - is not one that can be
        // written down as holding one. CHECK is what says so, but the build
        // that is shipped leaves CHECK out altogether (see comodef.h), and
        // the line that follows then reads the id of a thread that is not
        // there. What that gave was a process going down on the spot with
        // nothing said about why. Stop here instead, and say who asked.
        Logger::E("NativeMonitor", "a thread that is not one made here "
                "(pthread %lu) asked to lock a monitor; a thread that locks "
                "anything in this library has to be one it was told about",
                (unsigned long)pthread_self());
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    CHECK(nullptr != obj);
    uint32_t threadId = self->GetThreadId();
    size_t contentionCount = 0;
    while (true) {
        // We initially read the lockword with ordinary relaxed semantics. When stronger
        // semantics are needed, we address it below. Since GetLockWord bottoms out to a relaxed
        // load, we can fix it later, in an infrequently executed case, with a fence.
        NativeLockWord lockWord = obj->GetLockWord(false);
        switch (lockWord.GetState()) {
            case NativeLockWord::kUnlocked: {
                // No ordering required for preceding lockword read, since we retest.
                NativeLockWord thinLocked(NativeLockWord::FromThinLockId(threadId, 0));
                if (obj->CasLockWordWeakAcquire(lockWord, thinLocked)) {
                    return NOERROR;  // Success!
                }
                continue;  // Go again.
            }
            case NativeLockWord::kThinLocked: {
                uint32_t ownerThreadId = lockWord.ThinLockOwner();
                if (ownerThreadId == threadId) {
                    // No ordering required for initial lockword read.
                    // We own the lock, increase the recursion count.
                    uint32_t newCount = lockWord.ThinLockCount() + 1;
                    if (LIKELY(newCount <= NativeLockWord::kThinLockMaxCount)) {
                        NativeLockWord thinLocked(NativeLockWord::FromThinLockId(threadId, newCount));
                        // Only this thread pays attention to the count. Thus there is no need for
                        // stronger than relaxed memory ordering.
                        obj->SetLockWord(thinLocked, false /* volatile */);
                        return NOERROR;
                    } else {
                        // We'd overflow the recursion count, so inflate the monitor.
                        (void)InflateThinLocked(self, obj, lockWord);
                    }
                }
                else {
                    if (trylock) {
                        return E_FAILED_EXCEPTION;
                    }
                    // Contention.
                    contentionCount++;
                    if (contentionCount <= NativeRuntime::Current()->GetMaxSpinsBeforeThinLockInflation()) {
                        // TODO: Consider switching the thread state to kBlocked when we are
                        // yielding. Use sched_yield instead of NanoSleep since NanoSleep can wait
                        // much longer than the parameter you pass in. This can cause thread
                        // suspension to take excessively long and make long pauses. See b/16307460.
                        // TODO: We should literally spin first, without sched_yield. Sched_yield
                        // either does nothing (at significant expense), or guarantees that we wait
                        // at least microseconds. If the owner is running, I would expect the median
                        // lock hold time to be hundreds of nanoseconds or less.
                        sched_yield();
                    }
                    else {
                        contentionCount = 0;
                        // No ordering required for initial lockword read. Install rereads it
                        // anyway.
                        /**
                         * What is answered is whether the lock was made fat. When
                         * the one holding it cannot be brought to a place where it
                         * can be suspended - it is inside a native call, see
                         * InflateThinLocked() - nothing is waited for beyond the
                         * short window that was asked for, and the loop comes
                         * back round: the lock word is read again, and the day the
                         * owner comes out of its call the lock is taken here.
                         */
                        (void)InflateThinLocked(self, obj, lockWord);
                    }
                }
                continue;  // Start from the beginning.
            }
            case NativeLockWord::kFatLocked: {
                // We should have done an acquire read of the lockword initially, to ensure
                // visibility of the monitor data structure. Use an explicit fence instead.
                QuasiAtomic::ThreadFenceAcquire();
                NativeMonitor* mon = lockWord.FatLockMonitor();
                if (trylock) {
                    return mon->TryLock(self);
                }
                else {
                    return mon->Lock(self);  // Success!
                }
            }
            default: {
                Logger::E("NativeMonitor", "Invalid monitor state %d", lockWord.GetState());
                return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
            }
        }
    }
}

ECode NativeMonitor::MonitorExit(
    /* [in] */ NativeThread* self,
    /* [in] */ NativeObject* obj)
{
    CHECK(nullptr != self);
    CHECK(nullptr != obj);
    self->AssertThreadSuspensionIsAllowable();
    while (true) {
        NativeLockWord lockWord = obj->GetLockWord(true);
        switch (lockWord.GetState()) {
            case NativeLockWord::kUnlocked:
                return FailedUnlock(obj, self->GetThreadId(), 0, nullptr);
            case NativeLockWord::kThinLocked: {
                uint32_t threadId = self->GetThreadId();
                uint32_t ownerThreadId = lockWord.ThinLockOwner();
                if (ownerThreadId != threadId) {
                    return FailedUnlock(obj, threadId, ownerThreadId, nullptr);
                }
                else {
                    // We own the lock, decrease the recursion count.
                    NativeLockWord newLw = NativeLockWord::Default();
                    if (lockWord.ThinLockCount() != 0) {
                        uint32_t newCount = lockWord.ThinLockCount() - 1;
                        newLw = NativeLockWord::FromThinLockId(threadId, newCount);
                    }
                    else {
                        newLw = NativeLockWord::FromDefault();
                    }
                    // TODO: This really only needs memory_order_release, but we currently have
                    // no way to specify that. In fact there seem to be no legitimate uses of
                    // SetLockWord with a final argument of true. This slows down x86 and ARMv7, but
                    // probably not v8.
                    obj->SetLockWord(newLw, true);
                    // Success!
                    return NOERROR;
                }
            }
            case NativeLockWord::kFatLocked: {
                NativeMonitor* mon = lockWord.FatLockMonitor();
                return mon->Unlock(self);
            }
            default: {
                Logger::E("NativeMonitor", "Invalid monitor state %d", lockWord.GetState());
                return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
            }
        }
    }
}

ECode NativeMonitor::Notify(
    /* [in] */ NativeThread* self)
{
    CHECK(nullptr != self);
    NativeMutex::AutoLock lock(self, mMonitorLock);
    if (!OwnedBy(self)) {
        Logger::E("NativeLockWord", "object not locked by thread before Notify()");
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }
    while (nullptr != mWaitSet) {
        NativeThread* thread = mWaitSet;
        mWaitSet = thread->GetWaitNext();
        thread->SetWaitNext(nullptr);

        NativeMutex::AutoLock waitLock(self, *thread->GetWaitMutex());
        if (nullptr != thread->GetWaitMonitor()) {
            thread->GetWaitConditionVariable()->Signal(self);
            return NOERROR;
        }
    }
    return NOERROR;
}

ECode NativeMonitor::NotifyAll(
    /* [in] */ NativeThread* self)
{
    CHECK(nullptr != self);
    NativeMutex::AutoLock lock(self, mMonitorLock);
    if (!OwnedBy(self)) {
        Logger::E("NativeLockWord", "object not locked by thread before NotifyAll()");
        return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
    }
    while (nullptr != mWaitSet) {
        NativeThread* thread = mWaitSet;
        mWaitSet = thread->GetWaitNext();
        thread->SetWaitNext(nullptr);
        thread->Notify();
    }
    return NOERROR;
}

ECode NativeMonitor::Wait(
    /* [in] */ NativeThread* self,
    /* [in] */ NativeObject* obj,
    /* [in] */ int64_t ms,
    /* [in] */ int32_t ns,
    /* [in] */ Boolean interruptShouldThrow,
    /* [in] */ NativeThreadState why)
{
    CHECK(nullptr != self);
    CHECK(nullptr != obj);
    NativeLockWord lockWord = obj->GetLockWord(true);
    while (lockWord.GetState() != NativeLockWord::kFatLocked) {
        switch (lockWord.GetState()) {
            case NativeLockWord::kUnlocked:
                Logger::E("NativeMonitor", "object not locked by thread before wait()");
                return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
            case NativeLockWord::kThinLocked: {
                uint32_t threadId = self->GetThreadId();
                uint32_t ownerThreadId = lockWord.ThinLockOwner();
                if (ownerThreadId != threadId) {
                    Logger::E("NativeMonitor", "object not locked by thread before wait()");
                    return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
                }
                else {
                    // We own the lock, inflate to enqueue ourself on the Monitor. May fail
                    // spuriously so re-load.
                    Inflate(self, self, obj);
                    lockWord = obj->GetLockWord(true);
                }
                break;
            }
            case NativeLockWord::kFatLocked:
            default: {
                Logger::E("NativeMonitor", "Invalid monitor state %d", lockWord.GetState());
                return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
            }
        }
    }
    NativeMonitor* mon = lockWord.FatLockMonitor();
    return mon->Wait(self, ms, ns, interruptShouldThrow, why);
}

ECode NativeMonitor::DoNotify(
    /* [in] */ NativeThread* self,
    /* [in] */ NativeObject* obj,
    /* [in] */ Boolean notifyAll)
{
    CHECK(nullptr != self);
    CHECK(nullptr != obj);
    NativeLockWord lockWord = obj->GetLockWord(true);
    switch (lockWord.GetState()) {
        case NativeLockWord::kUnlocked: {
            Logger::E("NativeLockWord", "object not locked by thread before Notify()");
            return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
        }
        case NativeLockWord::kThinLocked: {
            uint32_t threadId = self->GetThreadId();
            uint32_t ownerThreadId = lockWord.ThinLockOwner();
            if (ownerThreadId != threadId) {
                Logger::E("NativeLockWord", "object not locked by thread before Notify()");
                return E_ILLEGAL_MONITOR_STATE_EXCEPTION;
            }
            else {
                // We own the lock but there's no Monitor and therefore no waiters.
                return NOERROR;
            }
        }
        case NativeLockWord::kFatLocked: {
            NativeMonitor* mon = lockWord.FatLockMonitor();
            if (notifyAll) {
                return mon->NotifyAll(self);
            }
            else {
                return mon->Notify(self);
            }
        }
        default: {
            Logger::E("NativeLockWord", "Invalid monitor state %d", lockWord.GetState());
            return NOERROR;
        }
    }
}

uint32_t NativeMonitor::GetLockOwnerThreadId(
    /* [in] */ NativeObject* obj)
{
    CHECK(nullptr != obj);
    NativeLockWord lockWord = obj->GetLockWord(true);
    switch (lockWord.GetState()) {
        case NativeLockWord::kUnlocked:
            return NativeThreadList::kInvalidThreadId;
        case NativeLockWord::kThinLocked:
            return lockWord.ThinLockOwner();
        case NativeLockWord::kFatLocked: {
            NativeMonitor* mon = lockWord.FatLockMonitor();
            // A lock word has room for the id alone, so that is what is
            // answered here; the monitor remembers the rest itself.
            return mon->GetOwnerToken() & NativeThreadList::kThreadIdMask;
        }
        default: {
            return NativeThreadList::kInvalidThreadId;
        }
    }
}

uint32_t NativeMonitor::GetOwnerThreadId()
{
    return GetOwnerToken() & NativeThreadList::kThreadIdMask;
}

uint32_t NativeMonitor::GetOwnerToken()
{
    NativeMutex::AutoLock lock(NativeThread::Current(), mMonitorLock);
    return GetOwnerTokenLocked();
}

uint32_t NativeMonitor::GetOwnerTokenLocked()
{
    if (nullptr != mOwner) {
        return mOwnerToken;
    }
    else {
        return NativeThreadList::kInvalidThreadId;
    }
}

//------------------------------------------------------------------------------------------------------

NativeMonitorList::NativeMonitorList()
    : mAllowNewMonitors(true),
      mMonitorListLock(String("MonitorList lock"), kMonitorListLock),
      mMonitorAddCondition(String("MonitorList disallow condition"), mMonitorListLock)
{
}

NativeMonitorList::~NativeMonitorList()
{
    NativeThread* self = NativeThread::Current();
    NativeMutex::AutoLock lock(self, mMonitorListLock);
    // Release all monitors to the pool.
    // TODO: Is it an invariant that *all* open monitors are in the list? Then we could
    // clear faster in the pool.
    NativeMonitorPool::ReleaseMonitors(self, &mList);
}

void NativeMonitorList::Add(
    /* [in] */ NativeMonitor* m)
{
    NativeThread* self = NativeThread::Current();
    NativeMutex::AutoLock lock(self, mMonitorListLock);
    // CMS needs this to block for concurrent reference processing because an object allocated
    // during the GC won't be marked and concurrent reference processing would incorrectly clear the
    // JNI weak ref. But CC (kUseReadBarrier == true) doesn't because of the to-space invariant.
    while (UNLIKELY(!mAllowNewMonitors)) {
        mMonitorAddCondition.WaitHoldingLocks(self);
    }
    mList.push_front(m);
}

void NativeMonitorList::Remove(
    /* [in] */ NativeMonitor* m)
{
    NativeThread* self = NativeThread::Current();
    NativeMutex::AutoLock lock(self, mMonitorListLock);
    for (Monitors::iterator it = mList.begin();  it != mList.end();  it++) {
        if (*it == m) {
            mList.erase(it);
            return;
        }
    }
}

}  // namespace core
}  // namespace como
