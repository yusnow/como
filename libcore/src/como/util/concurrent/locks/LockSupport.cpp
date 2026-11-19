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
#include "como/core/volatile.h"
#include "como/util/concurrent/locks/LockSupport.h"

#include <thread>

using como::core::CThread;

namespace como {
namespace util {
namespace concurrent {
namespace locks {

void LockSupport::SetBlocker(
    /* [in] */ IThread* t,
    /* [in] */ IInterface* arg)
{
    PUT_OBJECT(CThread::From(t), mParkBlocker, arg);
}

ECode LockSupport::Unpark(
    /* [in] */ IThread* thread)
{
    if (nullptr != thread) {
        return thread->Unpark();
    }
    return NOERROR;
}

ECode LockSupport::Park(
    /* [in] */ IInterface* blocker)
{
    AutoPtr<IThread> t;
    CThread::GetCurrentThread(&t);

    /**
     * A thread the runtime did not make cannot be parked through the runtime's
     * Thread: `GetCurrentThread` answers null for it, and parking it means
     * naming it so that Unpark can find it again - which is exactly what a
     * caller's own thread (every Python thread is one) cannot be. There is
     * nothing to park on, so nothing is parked: yielding keeps a caller that
     * came in through the binding from spinning flat out, and the caller's own
     * scheduling takes it from there. Blocking such a thread would need a
     * parking lot of its own, which this port does not have.
     */
    if (nullptr == t) {
        std::this_thread::yield();
        return NOERROR;
    }

    SetBlocker(t, blocker);

    /**
     * A park that says no time is a park until somebody wakes the thread.
     * ParkFor(0) is not that - it answers that there is nothing left to
     * wait for and comes straight back, which is right for the timed park
     * asked of no time and wrong for this one. What was parked here before
     * was therefore not parked at all, and an algorithm built on this
     * spinning (ConcurrentHashMap's TreeBin does) turned a wait into a
     * busy loop of however long the lock was held.
     */
    CThread::From(t.Get())->ParkWithoutATime();

    SetBlocker(t, nullptr);
    return NOERROR;
}

}  // namespace locks
}  // namespace concurrent
}  // namespace util
}  // namespace como
