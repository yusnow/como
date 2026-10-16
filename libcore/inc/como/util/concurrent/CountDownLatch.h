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

#ifndef COMO_UTIL_CONCURRENT_COUNTDOWNLATCH_H_
#define COMO_UTIL_CONCURRENT_COUNTDOWNLATCH_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.ICountDownLatch.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <condition_variable>
#include <mutex>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {

/**
 * A latch that threads wait at until it has been counted down to nothing, the
 * counterpart of java.util.concurrent.CountDownLatch, see libcore/luni
 * java/util/concurrent/CountDownLatch.java. It is made holding a number;
 * anybody who has it counts it down one at a time; and every thread waiting at
 * it goes on once the number is nothing.
 *
 * It is a gate that opens once and stays open: a latch counted down to nothing
 * stays open for good, and waiting at one that is open already goes on at once
 * without waiting at all. That is what sets it apart from a barrier, which is
 * made for being gone through again and again by the same threads.
 *
 * Counting down is anybody's to do: the thread that counts down need not be one
 * of the threads waiting, and nothing is asked of the thread that made it.
 */
class COM_PUBLIC CountDownLatch
    : public SyncObject
    , public ICountDownLatch
{
public:
    COMO_INTERFACE_DECL();

    ECode Constructor(
        /* [in] */ Integer count);

    ECode Await() override;

    ECode AwaitInterruptibly() override;

    ECode Await(
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Boolean* opened = nullptr) override;

    ECode CountDown() override;

    ECode GetCount(
        /* [out] */ Long& count) override;

private:
    /**
     * Waits for this latch to be counted down to nothing, and lets an
     * interrupt end the wait when interruptible. When timed, it waits no
     * longer than nanos nanoseconds, and a nanos that is not positive is no
     * wait at all: it is asked once, there and then. When it is not timed,
     * nanos is not looked at and it waits however long it takes. Answers
     * through opened whether the latch was open.
     */
    ECode WaitFor(
        /* [in] */ Boolean interruptible,
        /* [in] */ Boolean timed,
        /* [in] */ Long nanos,
        /* [out] */ Boolean* opened);

    std::mutex mMutex;

    std::condition_variable mOpened;

    /**
     * What this latch is holding: how many more times it has to be counted
     * down before the threads waiting at it go on.
     */
    Long mCount = 0;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_COUNTDOWNLATCH_H_
