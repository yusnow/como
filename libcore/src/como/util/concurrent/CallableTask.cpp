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

#include "como/util/concurrent/CallableTask.h"

#include "como/core/CInteger.h"
#include "como/core/CLong.h"

using como::core::CInteger;
using como::core::CLong;
using como::core::IInteger;
using como::core::ILong;
using como::core::IID_IInteger;
using como::core::IID_ILong;
using como::core::E_ILLEGAL_STATE_EXCEPTION;

namespace como {
namespace util {
namespace concurrent {

COMO_INTERFACE_IMPL_1(CallableTask, Runnable, IFuture);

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
        if ((value >= (Long)IInteger::MIN_VALUE) &&
                (value <= (Long)IInteger::MAX_VALUE)) {
            AutoPtr<IInteger> boxed;
            ec = CInteger::New((Integer)value, IID_IInteger, (IInterface**)&boxed);
            result = boxed;
        }
        else {
            AutoPtr<ILong> boxed;
            ec = CLong::New(value, IID_ILong, (IInterface**)&boxed);
            result = boxed;
        }
    }

    {
        std::unique_lock<std::mutex> guard(mMutex);
        mResult = result;
        mError = ec;
        mState = DONE;
    }
    mArrived.notify_all();

    return ec;
}

ECode CallableTask::Cancel(
    /* [in] */ Boolean mayInterruptIfRunning,
    /* [out] */ Boolean* result)
{
    std::unique_lock<std::mutex> guard(mMutex);

    Boolean taken = false;
    if ((DONE == mState) || (CANCELLED == mState) || (RUNNING == mState)) {
        // Nothing to call off: it is over, or it has already begun.
        taken = false;
    }
    else {
        mState = CANCELLED;
        taken = true;
    }

    if (nullptr != result) {
        *result = taken;
    }
    if (taken) {
        mArrived.notify_all();
    }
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
        // java answers TimeoutException here; this port has no code of its own
        // for that, and a caller that gave a deadline and did not get an answer
        // in it is told the same way any other failure is told.
        return E_RUNTIME_EXCEPTION;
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
