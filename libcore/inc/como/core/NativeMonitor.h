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

#ifndef COMO_CORE_NATIVEMONITOR_H_
#define COMO_CORE_NATIVEMONITOR_H_

#include "como/core/NativeLockWord.h"
#include "como/core/NativeMutex.h"
#include "como/core/NativeThreadState.h"
#include <comotypes.h>
#include <list>
#include <memory>

namespace como {
namespace core {

typedef uint32_t MonitorId;

class NativeThread;
class NativeObject;

class NativeMonitor {
public:
    // Return the thread id of the lock owner or 0 when there is no owner. A
    // lock word has room for the id alone, so that is what comes back here;
    // the monitor itself remembers more, see mOwnerToken.
    static uint32_t GetLockOwnerThreadId(
        /* [in] */ NativeObject* obj);

    static ECode MonitorEnter(
        /* [in] */ NativeThread* self,
        /* [in] */ NativeObject* obj,
        /* [in] */ Boolean trylock);

    static ECode MonitorExit(
        /* [in] */ NativeThread* self,
        /* [in] */ NativeObject* obj);

    static ECode Notify(
        /* [in] */ NativeThread* self,
        /* [in] */ NativeObject* obj);

    static ECode NotifyAll(
        /* [in] */ NativeThread* self,
        /* [in] */ NativeObject* obj);

    // Object.wait().  Also called for class init.
    // NO_THREAD_SAFETY_ANALYSIS for mon->Wait.
    static ECode Wait(
        /* [in] */ NativeThread* self,
        /* [in] */ NativeObject* obj,
        /* [in] */ int64_t ms,
        /* [in] */ int32_t ns,
        /* [in] */ Boolean interruptShouldThrow,
        /* [in] */ NativeThreadState why);

    NativeObject* GetObject();

    NativeThread* GetOwner() const;

    MonitorId GetMonitorId() const;

    // Inflate the lock on obj. May fail to inflate for spurious reasons, always re-check.
    static Boolean InflateThinLocked(
        /* [in] */ NativeThread* self,
        /* [in] */ NativeObject* obj,
        /* [in] */ NativeLockWord lockWord);

private:
    NativeMonitor(
        /* [in] */ NativeThread* self,
        /* [in] */ NativeThread* owner,
        /* [in] */ NativeObject* obj,
        /* [in] */ MonitorId id);

    // Install the monitor into its object, may fail if another thread installs a different monitor
    // first.
    Boolean Install(
        /* [in] */ NativeThread* self);

    // Links a thread into a monitor's wait set.  The monitor lock must be held by the caller of
    // this routine.
    void AppendToWaitSet(
        /* [in] */ NativeThread* thread);

    // Unlinks a thread from a monitor's wait set.  The monitor lock must be held by the caller of
    // this routine.
    void RemoveFromWaitSet(
        /* [in] */ NativeThread* thread);

    // Changes the shape of a monitor from thin to fat, preserving the internal lock state. The
    // calling thread must own the lock or the owner must be suspended. There's a race with other
    // threads inflating the lock, installing hash codes and spurious failures. The caller should
    // re-read the lock word following the call.
    static void Inflate(
        /* [in] */ NativeThread* self,
        /* [in] */ NativeThread* owner,
        /* [in] */ NativeObject* obj);

    static ECode FailedUnlock(
        /* [in] */ NativeObject* obj,
        /* [in] */ uint32_t expectedOwnerThreadId,
        /* [in] */ uint32_t foundOwnerThreadId,
        /* [in] */ NativeMonitor* mon);

    // Try to lock without blocking, returns true if we acquired the lock.
    ECode TryLock(
        /* [in] */ NativeThread* self);

    // Variant for already holding the monitor lock.
    Boolean TryLockLocked(
        /* [in] */ NativeThread* self);

    ECode Lock(
        /* [in] */ NativeThread* self);

    ECode Unlock(
        /* [in] */ NativeThread* self);

    static ECode DoNotify(
        /* [in] */ NativeThread* self,
        /* [in] */ NativeObject* obj,
        /* [in] */ Boolean notifyAll);

    ECode Notify(
        /* [in] */ NativeThread* self);

    ECode NotifyAll(
        /* [in] */ NativeThread* self);

    // Wait on a monitor until timeout, interrupt, or notification.  Used for Object.wait() and
    // (somewhat indirectly) Thread.sleep() and Thread.join().
    //
    // If another thread calls Thread.interrupt(), we throw InterruptedException and return
    // immediately if one of the following are true:
    //  - blocked in wait(), wait(long), or wait(long, int) methods of Object
    //  - blocked in join(), join(long), or join(long, int) methods of Thread
    //  - blocked in sleep(long), or sleep(long, int) methods of Thread
    // Otherwise, we set the "interrupted" flag.
    //
    // Checks to make sure that "ns" is in the range 0-999999 (i.e. fractions of a millisecond) and
    // throws the appropriate exception if it isn't.
    //
    // The spec allows "spurious wakeups", and recommends that all code using Object.wait() do so in
    // a loop.  This appears to derive from concerns about pthread_cond_wait() on multiprocessor
    // systems.  Some commentary on the web casts doubt on whether these can/should occur.
    //
    // Since we're allowed to wake up "early", we clamp extremely long durations to return at the
    // end of the 32-bit time epoch.
    ECode Wait(
        /* [in] */ NativeThread* self,
        /* [in] */ int64_t msec,
        /* [in] */ int32_t nsec,
        /* [in] */ Boolean interruptShouldThrow,
        /* [in] */ NativeThreadState why);

    // The id of the thread that owns this monitor, which is the part of what
    // was written down that a lock word has room for.
    uint32_t GetOwnerThreadId();

    // All of what was written down: the id and the count that came with it.
    uint32_t GetOwnerToken();

    /**
     * The same, for a caller that is already holding mMonitorLock.
     *
     * That lock is not recursive, so asking for it a second time is a thread
     * waiting for itself - and Unlock asks from inside it, with the thread
     * list lock taken as well, so everything that needs the thread list waits
     * behind it and the process stops. Such a caller says so here instead.
     */
    uint32_t GetOwnerTokenLocked();

    /**
     * Is this monitor this thread's? Two are asked, and both have to be
     * answered: the pointer, and the token written down beside it. The pointer
     * alone is not enough - a monitor whose owner has gone away points at
     * memory that a new thread may be given, and that new thread would then
     * be told the monitor is its own. Neither is the id alone, which is given
     * to somebody else the moment its thread is gone; the token is the id and
     * the count of times it had been given out before.
     */
    Boolean OwnedBy(const NativeThread* self) const;

public:
    // The default number of spins that are done before thread suspension is used to forcibly
    // inflate a lock word.
    constexpr static size_t kDefaultMaxSpinsBeforeThinLockInflation = 50;

private:
    friend class NativeMonitorPool;

    NativeMutex mMonitorLock;

    NativeConditionVariable mMonitorContenders;

    // Number of people waiting on the condition.
    size_t mNumWaiters;

    // Which thread currently owns the lock?
    NativeThread* volatile mOwner;

    /**
     * What the owner was known by, written at the same time as mOwner and
     * asked of the owner while the owner is still one of the living.
     *
     * A thread that goes away takes its NativeThread with it, and mOwner is
     * then a pointer to memory that is given to somebody else - another
     * thread, or a parcel, or nothing at all. Nothing that comes afterwards
     * may ask the owner anything: not its id, not its state, not its name.
     * Whatever anybody wants to know about the owner has to have been written
     * down here while the owner was still there to be asked.
     *
     * It is the id and the count of times that id had been given out before,
     * and not the id alone: an id is only sixteen bits, so it is handed to
     * the next thread as soon as its owner is gone - and a monitor that asked
     * "is a thread by this id still here?" would be answered by that stranger
     * forever, and never be given to anybody.
     */
    volatile uint32_t mOwnerToken;

    // Owner's recursive lock depth.
    Integer mLockCount;

    NativeObject* mObj;

    // Threads currently waiting on this monitor.
    NativeThread* mWaitSet;

    // The denser encoded version of this monitor as stored in the lock word.
    MonitorId mMonitorId;

    // Free list for monitor pool.
    NativeMonitor* mNextFree;
};

inline ECode NativeMonitor::Notify(
    /* [in] */ NativeThread* self,
    /* [in] */ NativeObject* obj) {
    return DoNotify(self, obj, false);
}

inline ECode NativeMonitor::NotifyAll(
    /* [in] */ NativeThread* self,
    /* [in] */ NativeObject* obj) {
    return DoNotify(self, obj, true);
}

inline NativeObject* NativeMonitor::GetObject() {
    return mObj;
}

inline NativeThread* NativeMonitor::GetOwner() const {
    return mOwner;
}

inline MonitorId NativeMonitor::GetMonitorId() const {
    return mMonitorId;
}

class NativeMonitorList {
public:
    NativeMonitorList();

    ~NativeMonitorList();

    void Add(
        /* [in] */ NativeMonitor* m);

    void Remove(
        /* [in] */ NativeMonitor* m);

public:
    typedef std::list<NativeMonitor*, std::allocator<NativeMonitor*>> Monitors;

private:
    // During sweeping we may free an object and on a separate thread have an object created using
    // the newly freed memory. That object may then have its lock-word inflated and a monitor
    // created. If we allow new monitor registration during sweeping this monitor may be incorrectly
    // freed as the object wasn't marked when sweeping began.
    Boolean mAllowNewMonitors;
    NativeMutex mMonitorListLock;
    NativeConditionVariable mMonitorAddCondition;
    Monitors mList;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_NATIVEMONITOR_H_
