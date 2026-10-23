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

#ifndef COMO_CORE_NATIVETHREADLIST_H_
#define COMO_CORE_NATIVETHREADLIST_H_

#include "como/core/NativeThread.h"
#include "como/core/NativeTimeUtils.h"
#include <bitset>
#include <list>
#include <vector>

namespace como {
namespace core {

class NativeThread;
class Thread;

class NativeThreadList {
public:
    explicit NativeThreadList(
        /* [in] */ uint64_t threadSuspendTimeoutNs);

    void Resume(
        /* [in] */ NativeThread* thread,
        /* [in] */ Boolean forDebugger = false);

    // Suspend a thread using a peer, typically used by the debugger. Returns the thread on success,
    // else null. The peer is used to identify the thread to avoid races with the thread
    // terminating. If the thread should be suspended then value of requestSuspension should be true
    // otherwise the routine will wait for a previous suspend request. If the suspension times out
    // then *timeout is set to true.
    NativeThread* SuspendThreadByPeer(
        /* [in] */ Thread* peer,
        /* [in] */ Boolean requestSuspension,
        /* [in] */ Boolean debugSuspension,
        /* [out] */ Boolean* timedOut);

    // Suspend a thread using its thread id, typically used by lock/monitor inflation. Returns the
    // thread on success else null. The thread id is used to identify the thread to avoid races with
    // the thread terminating. Note that as thread ids are recycled this may not suspend the
    // expected thread, that may be terminating. If the suspension times out then *timeout is set to
    // true.
    /**
     * A timeout of nothing is the one this list keeps its threads by (ten
     * seconds). A caller that is asking because it wants to look at a lock the
     * thread holds, and that can come back and ask again, passes something
     * short instead: waiting ten seconds for a thread that is sitting in a
     * syscall is ten seconds nobody gets back.
     */
    NativeThread* SuspendThreadByThreadId(
        /* [in] */ uint32_t threadId,
        /* [in] */ Boolean debugSuspension,
        /* [out] */ Boolean* timedOut,
        /* [in] */ uint64_t timeoutNs = 0);

    // Find an existing thread (or self) by its thread id (not tid).
    NativeThread* FindThreadByThreadId(
        /* [in] */ uint32_t threadId);

    /**
     * Find an existing thread by what it was given when it was given its id.
     *
     * An id is sixteen bits - all a lock word has room for - and it is handed
     * out again the moment its thread is gone. Somebody who wrote an id down
     * and comes back later to ask "is that thread still here?" has to be able
     * to tell the thread it meant from the one the id has been given to since,
     * and this is the question that does: the thread it finds is the one whose
     * id and count of times the id had been given out before are both the
     * ones that were asked for.
     */
    NativeThread* FindThreadByToken(
        /* [in] */ uint32_t token);

    void Register(
        /* [in] */ NativeThread* self);

    void Unregister(
        /* [in] */ NativeThread* self);

private:
    /**
     * Give a thread the number it is to be known by.
     *
     * What comes back is the id in its low sixteen bits - the part a lock word
     * has room for - and in the high bits how many times this id had been
     * given out before this thread was given it. The two together are what a
     * monitor writes down about its owner; see FindThreadByToken for why the
     * count has to be there.
     */
    uint32_t AllocThreadId(
        /* [in] */ NativeThread* self);

    void ReleaseThreadId(
        /* [in] */ NativeThread* self,
        /* [in] */ uint32_t id);

    Boolean Contains(
        /* [in] */ NativeThread* thread);

public:
    static constexpr uint32_t kMaxThreadId = 0xFFFF;
    static constexpr uint32_t kInvalidThreadId = 0;
    static constexpr uint32_t kMainThreadId = 1;
    static constexpr uint64_t kDefaultThreadSuspendTimeout = MsToNs(10000);

    // The id a thread is known by is this wide: it is what a lock word holds.
    static constexpr unsigned kThreadIdBits = 16;
    static constexpr uint32_t kThreadIdMask = (1u << kThreadIdBits) - 1;
    static constexpr unsigned kThreadGenerationShift = kThreadIdBits;

private:
    friend class NativeThread;

    std::bitset<kMaxThreadId> mAllocatedIds;

    // How many times each id has been given out. This is what lets an id be
    // given out again - it has to be, there are only so many of them - without
    // one holder of it ever answering for another.
    std::vector<uint16_t> mIdGeneration;

    // The actual list of all threads.
    std::list<NativeThread*> mList;

    // Ongoing suspend all requests, used to ensure threads added to list_ respect SuspendAll.
    int mSuspendAllCount;
    int mDebugSuspendAllCount;

    // Number of threads unregistering, ~ThreadList blocks until this hits 0.
    int mUnregisteringCount;

    // Thread suspension timeout in nanoseconds.
    const uint64_t mThreadSuspendTimeoutNs;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_NATIVETHREADLIST_H_
