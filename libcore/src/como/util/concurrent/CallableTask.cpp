//=========================================================================
// Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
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

#include "como/util/concurrent/CallableTask.h"

#include "como/core/CInteger.h"
#include "como/core/Thread.h"
#include "como/core/CLong.h"

using como::core::CInteger;
using como::core::CLong;
using como::core::IInteger;
using como::core::ILong;
using como::core::Thread;
using como::core::IID_IInteger;
using como::core::IID_ILong;
using como::core::E_ILLEGAL_STATE_EXCEPTION;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_2(CallableTask, Runnable, IFuture, IRunningFuture);

ECode CallableTask::Constructor(
    /* [in] */ ICallable* callable)
{
    if (nullptr == callable) {
        return E_POINTER_NULL_EXCEPTION;
    }

    mCallable = callable;
    return NOERROR;
}

ECode CallableTask::Run()
{
    {
        std::unique_lock<std::mutex> guard(mMutex);
        if (NEW != mState) {
            // Called off before it started, or run already: a body runs once.
            return NOERROR;
        }
        mState = RUNNING;

        /**
         * The thread that is running it, kept so that a cancel that may
         * interrupt can reach it. Whoever runs the body may have said so
         * already (a pool does, see IRunningFuture); when nobody has, this is
         * the thread, if it is one of the runtime's.
         */
        if (nullptr == mRunner) {
            AutoPtr<IThread> self;
            Thread::GetCurrentThread(&self);
            mRunner = self;
        }
    }

    /**
     * What comes back is a number; it is boxed here so that Get answers an
     * object, which is what IFuture promises. An Integer when it fits one, a
     * Long when it does not.
     */
    Long value = 0;
    ECode ec = mCallable->Call(value);

    AutoPtr<IInterface> result;
    if (SUCCEEDED(ec)) {
        /**
         * The answer is carried as a number and the box for it is made here, so
         * what that box says has to be looked at: by the time it is made the
         * body has already answered, and a failure from New is this side's, not
         * the body's. Letting it pass would leave `result` empty beside a
         * failure code, and Get() would answer the failure as though the body
         * had failed - neither what happened nor what a caller can act on.
         */
        if ((value >= (Long)IInteger::MIN_VALUE) && (value <= (Long)IInteger::MAX_VALUE)) {
            AutoPtr<IInteger> boxed;
            ec = CInteger::New((Integer)value, IID_IInteger, (IInterface**)&boxed);
            if (SUCCEEDED(ec)) {
                result = boxed;
            }
        }
        else {
            AutoPtr<ILong> boxed;
            ec = CLong::New(value, IID_ILong, (IInterface**)&boxed);
            if (SUCCEEDED(ec)) {
                result = boxed;
            }
        }
    }

    {
        std::unique_lock<std::mutex> guard(mMutex);
        mResult = result;
        mError = ec;
        mState = DONE;
    }
    mArrived.notify_all();

    /**
     * Whatever the body answered, and whatever it failed with, are the futures
     * to keep and answer: java's FutureTask.run() captures the failure and
     * answers Get() with it, so that a caller that was not the one to run the
     * body still finds out what happened. A run() that answered the failure
     * instead would make the same failure reach two callers in two shapes -
     * thrown at whoever ran it, and stored for whoever asks - and there would be
     * no way to tell an execution failure from a body that never ran.
     */
    return NOERROR;
}

ECode CallableTask::Cancel(
    /* [in] */ Boolean mayInterruptIfRunning,
    /* [out] */ Boolean* result)
{
    AutoPtr<IThread> runner;

    {
        std::unique_lock<std::mutex> guard(mMutex);

        if ((DONE == mState) || (CANCELLED == mState)) {
            // Over, or called off already: there is nothing left to take back.
            if (nullptr != result) {
                *result = false;
            }
            return NOERROR;
        }

        if (RUNNING == mState) {
            /**
             * A body that has begun is not taken back - it is running, and what
             * it has done is done. What a cancel that may interrupt can do, and
             * what java's FutureTask.cancel(true) does, is interrupt the thread
             * it runs on: a body waiting on something comes out of the wait and
             * finds out. One that does not look keeps going, as in java.
             */
            if (! mayInterruptIfRunning || (nullptr == mRunner)) {
                if (nullptr != result) {
                    *result = false;
                }
                return NOERROR;
            }
            runner = mRunner;
        }

        mState = CANCELLED;
        if (nullptr != result) {
            *result = true;
        }
    }

    mArrived.notify_all();

    if (nullptr != runner) {
        runner->Interrupt();
    }
    return NOERROR;
}

ECode CallableTask::SetRunner(
    /* [in] */ IThread* runner)
{
    std::unique_lock<std::mutex> guard(mMutex);
    mRunner = runner;
    return NOERROR;
}

ECode CallableTask::IsCancelled(
    /* [out] */ Boolean& result)
{
    std::unique_lock<std::mutex> guard(mMutex);
    result = (CANCELLED == mState);
    return NOERROR;
}

ECode CallableTask::IsDone(
    /* [out] */ Boolean& result)
{
    std::unique_lock<std::mutex> guard(mMutex);
    result = (DONE == mState) || (CANCELLED == mState);
    return NOERROR;
}

ECode CallableTask::Get(
    /* [out] */ AutoPtr<IInterface>& result)
{
    {
        std::unique_lock<std::mutex> guard(mMutex);
        mArrived.wait(guard, [this]() {
            return (DONE == mState) || (CANCELLED == mState);
        });
    }

    return Answer(result);
}

ECode CallableTask::Get(
    /* [in] */ Long timeout,
    /* [in] */ ITimeUnit* unit,
    /* [out] */ AutoPtr<IInterface>& result)
{
    if (nullptr == unit) {
        return E_POINTER_NULL_EXCEPTION;
    }

    Long millis = 0;
    FAIL_RETURN(unit->ToMillis(timeout, millis));

    if (! Await(millis)) {
        // The deadline came before the answer: a code of its own, so that a
        // caller can tell it from a body that failed (see the header).
        return E_TIMEOUT_EXCEPTION;
    }

    return Answer(result);
}

ECode CallableTask::Answer(
    /* [out] */ AutoPtr<IInterface>& result)
{
    std::unique_lock<std::mutex> guard(mMutex);

    if (CANCELLED == mState) {
        return E_ILLEGAL_STATE_EXCEPTION;   // java's CancellationException
    }
    if (DONE != mState) {
        return E_RUNTIME_EXCEPTION;
    }
    if (FAILED(mError)) {
        return mError;
    }

    result = mResult;
    return NOERROR;
}

Boolean CallableTask::Await(
    /* [in] */ Long millis)
{
    std::unique_lock<std::mutex> guard(mMutex);

    if (millis <= 0) {
        return (DONE == mState) || (CANCELLED == mState);
    }

    return mArrived.wait_for(guard, std::chrono::milliseconds(millis), [this]() {
        return (DONE == mState) || (CANCELLED == mState);
    });
}

}  // namespace concurrent
}  // namespace util
}  // namespace como
