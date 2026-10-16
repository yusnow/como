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

#ifndef COMO_UTIL_CONCURRENT_EXCHANGER_H_
#define COMO_UTIL_CONCURRENT_EXCHANGER_H_

#include "como/core/SyncObject.h"
#include "como.util.concurrent.IExchanger.h"
#include "como.util.concurrent.ITimeUnit.h"

#include <condition_variable>
#include <mutex>

using como::core::SyncObject;

namespace como {
namespace util {
namespace concurrent {

/**
 * A meeting place where two threads come and hand each other what they brought,
 * the counterpart of java.util.concurrent.Exchanger, see libcore/luni
 * java/util/concurrent/Exchanger.java. A thread that comes hands in what it
 * brought, waits for another to come, and is handed what the other one brought;
 * then both go on.
 *
 * It is made for two: a third thread that comes while two are meeting waits for
 * the two of them to be done, and meets whichever of them is free next. What is
 * handed over is handed over once and to one thread only.
 *
 * Handing in nothing is allowed, and so is being handed nothing: what is
 * answered is nothing when the thread met handed in nothing, while an error is
 * how a wait that did not end in a meeting is told apart from one that did.
 */
class COM_PUBLIC Exchanger
    : public SyncObject
    , public IExchanger
{
public:
    COMO_INTERFACE_DECL();

    ECode Exchange(
        /* [in] */ IInterface* x,
        /* [out] */ AutoPtr<IInterface>& other) override;

    ECode ExchangeInterruptibly(
        /* [in] */ IInterface* x,
        /* [out] */ AutoPtr<IInterface>& other) override;

    ECode Exchange(
        /* [in] */ IInterface* x,
        /* [in] */ Long time,
        /* [in] */ ITimeUnit* unit,
        /* [out] */ AutoPtr<IInterface>& other) override;

private:
    /**
     * Hands x in and waits for another thread to hand in what it brought, and
     * lets an interrupt end the wait when interruptible. When timed, it waits
     * no longer than nanos nanoseconds, and a nanos that is not positive is no
     * wait at all: it is asked once, there and then. When it is not timed,
     * nanos is not looked at and it waits however long it takes. Answers
     * through other what the thread met handed in.
     */
    ECode Meet(
        /* [in] */ IInterface* x,
        /* [in] */ Boolean interruptible,
        /* [in] */ Boolean timed,
        /* [in] */ Long nanos,
        /* [out] */ AutoPtr<IInterface>& other);

    std::mutex mMutex;

    std::condition_variable mMet;

    /**
     * One meeting: what the thread that came first brought, and what the
     * thread that came second left for it.
     *
     * A thread that comes first makes a meeting of its own - a record it holds
     * itself, one that belongs to it and to nobody else - and it is from that
     * record that it is told what it was handed. The place cannot be the one
     * shared by everybody: the thread that came first may still be waking up
     * when a third thread comes and a fourth meets it, and reading the one
     * shared place then would hand the waking thread what belongs to the
     * meeting after its own.
     */
    struct Meeting
    {
        AutoPtr<IInterface> brought;
        AutoPtr<IInterface> leftForThem;
        Boolean taken = false;
    };

    /**
     * The meeting the thread that is waiting is waiting at, or nothing when
     * nobody is waiting.
     */
    Meeting* mWaiting = nullptr;

    /**
     * Which meeting this is. A meeting is over - and the place free again -
     * when this number changes, which is what the thread that came first looks
     * for.
     */
    Long mMeeting = 0;
};

}  // namespace concurrent
}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_CONCURRENT_EXCHANGER_H_
