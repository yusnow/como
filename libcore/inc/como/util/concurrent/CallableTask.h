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

#ifndef COMO_UTIL_CONCURRENT_CALLABLETASK_H_
#define COMO_UTIL_CONCURRENT_CALLABLETASK_H_

#include "como/core/Runnable.h"
#include "como.core.IThread.h"
#include "como.util.concurrent.ICallable.h"
#include "como.util.concurrent.IFuture.h"
#include "como.util.concurrent.IRunningFuture.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <chrono>
#include <condition_variable>
#include <mutex>

using como::core::IThread;
using como::core::Runnable;

namespace como {
namespace util {
namespace concurrent {

/**
 * A body whose result can be waited for, the counterpart of
 * java.util.concurrent.FutureTask, see libcore/ojluni
 * java/util/concurrent/FutureTask.java.
 *
 * It is both things at once: a body, so a pool or a thread runs it, and a
 * future, so whoever handed it over can wait for what it answered. What makes
 * the two agree is the state it keeps - new, running, done or called off - and
 * the event a caller waits on.
 *
 * The name is CallableTask and not FutureTask because libcore already has a
 * FutureTask of its own, the one ThreadPoolExecutor::Submit wraps a body in; two
 * classes of one name in one namespace are one class with two definitions.
 */
class COM_PUBLIC CallableTask
    : public Runnable
    , public IFuture
    , public IRunningFuture
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ ICallable* callable);

    /**
     * Runs the body once, and answers NOERROR whatever it did: what it answered,
     * and what it failed with, are kept for Get() - java's FutureTask.run() does
     * not throw either (see the implementation for why).
     */
    ECode Run() override;

    ECode Cancel(
        /* [in] */ Boolean mayInterruptIfRunning,
        /* [out] */ Boolean* result) override;

    ECode IsCancelled(
        /* [out] */ Boolean& result) override;

    /**
     * Told by whoever runs this body which thread that is, so that a cancel
     * that may interrupt has somewhere to reach. java's FutureTask knows the
     * thread the same way, through the runner its run() records.
     */
    ECode SetRunner(
        /* [in] */ IThread* runner) override;

    ECode IsDone(
        /* [out] */ Boolean& result) override;

    ECode Get(
        /* [out] */ AutoPtr<IInterface>& result) override;

    ECode Get(
        /* [in] */ Long timeout,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ AutoPtr<IInterface>& result) override;

private:
    enum State {
        NEW = 0,
        RUNNING = 1,
        DONE = 2,
        CANCELLED = 3
    };

    /* Waits for the state to leave NEW or RUNNING; answers false on timeout. */
    Boolean Await(
        /* [in] */ Long millis);

    /* What the state says the answer is; the caller holds no lock. */
    ECode Answer(
        /* [out] */ AutoPtr<IInterface>& result);

    std::mutex              mMutex;
    std::condition_variable mArrived;
    Integer                 mState = NEW;
    ECode                   mError = NOERROR;
    AutoPtr<IInterface>     mResult;
    AutoPtr<ICallable>      mCallable;
    AutoPtr<IThread>        mRunner;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_CALLABLETASK_H_
