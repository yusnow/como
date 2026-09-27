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

#include <comoref.h>
#include <comointfs.h>

#include <gtest/gtest.h>

#include <unistd.h>

#include "ComoConfig.h"
#include "ThreadPoolChannelInvoke.h"

using namespace como;

/**
 * Bug hunting, the thread pool a call is handed to when the interface
 * declares a "timeout".
 *
 * What is looked for here is what the pool is asked to keep true: it answers
 * every task it is given, with the threads it has, however the tasks arrive -
 * and it is still there after it has been given more work than it has hands
 * for.
 *
 * `ThreadPoolChannelInvoke` is not exported from comort.so - it is compiled
 * into this test from the runtime source, so that what is tested is that
 * source and not a copy of it.
 */

namespace {

/**
 * A channel that answers, so that what is looked at is the pool and not the
 * wire: `Invoke` only waits for as long as it was told to when it was made.
 */
class TimedChannel
    : public LightRefBase
    , public IRPCChannel
{
public:
    explicit TimedChannel(Integer delayUs)
        : mDelayUs(delayUs)
    {}

    COMO_INTERFACE_DECL();

    ECode Apply(
        /* [in] */ IInterfacePack* ipack) override
    {
        return NOERROR;
    }

    ECode GetRPCType(
        /* [out] */ RPCType& type) override
    {
        type = RPCType::Local;
        return NOERROR;
    }

    ECode GetServerName(
        /* [out] */ String& serverName) override
    {
        serverName = String("invokepool");
        return NOERROR;
    }

    ECode SetServerName(
        /* [in] */ const String& serverName) override
    {
        return NOERROR;
    }

    ECode GetServerObjectId(
        /* [out] */ Long& serverObjectId) override
    {
        serverObjectId = 0;
        return NOERROR;
    }

    ECode SetServerObjectId(
        /* [in] */ Long serverObjectId) override
    {
        return NOERROR;
    }

    ECode IsPeerAlive(
        /* [in, out] */ Long& state,
        /* [out] */ Boolean& alive) override
    {
        alive = true;
        return NOERROR;
    }

    ECode ReleasePeer(
        /* [out] */ Boolean& alive) override
    {
        alive = true;
        return NOERROR;
    }

    ECode ReleaseObject(
        /* [in] */ Long objectId) override
    {
        return NOERROR;
    }

    ECode LinkToDeath(
        /* [in] */ IProxy* proxy,
        /* [in] */ IDeathRecipient* recipient,
        /* [in] */ HANDLE cookie = 0x0,
        /* [in] */ Integer flags = 0) override
    {
        return NOERROR;
    }

    ECode UnlinkToDeath(
        /* [in] */ IProxy* proxy,
        /* [in] */ IDeathRecipient* recipient,
        /* [in] */ HANDLE cookie = 0x0,
        /* [in] */ Integer flags = 0,
        /* [out] */ AutoPtr<IDeathRecipient>* outRecipient = nullptr) override
    {
        return NOERROR;
    }

    ECode GetComponentMetadata(
        /* [in] */ const CoclassID& cid,
        /* [out, callee] */ Array<Byte>& metadata) override
    {
        return NOERROR;
    }

    ECode Invoke(
        /* [in] */ IMetaMethod* method,
        /* [in] */ IParcel* argParcel,
        /* [out] */ AutoPtr<IParcel>& resParcel) override;

    ECode StartListening(
        /* [in] */ IStub* stub) override
    {
        return NOERROR;
    }

    ECode Match(
        /* [in] */ IInterfacePack* ipack,
        /* [out] */ Boolean& matched) override
    {
        matched = true;
        return NOERROR;
    }

    ECode MonitorRuntime(
        /* [in] */ const Array<Byte>& request,
        /* [out] */ Array<Byte>& response) override
    {
        return NOERROR;
    }

    ECode SetPubSocket(
        /* [in] */ HANDLE pubSocket) override
    {
        return NOERROR;
    }

private:
    Integer mDelayUs;
};

COMO_INTERFACE_IMPL_LIGHT_1(TimedChannel, LightRefBase, IRPCChannel);

ECode TimedChannel::Invoke(
    /* [in] */ IMetaMethod* method,
    /* [in] */ IParcel* argParcel,
    /* [out] */ AutoPtr<IParcel>& resParcel)
{
    if (0 < mDelayUs) {
        usleep(mDelayUs);
    }
    return NOERROR;
}

// One thread, so that "the pool is busy" is one thing and not two: a task
// queued while the thread is busy is queued behind the one task, and that is
// the whole of what these tests set up. It is set before the pool exists,
// which is when TPCI_Executor::GetInstance() reads it.
struct OneThread
{
    OneThread()
    {
        ComoConfig::ThreadPoolChannelInvoke_MAX_THREAD_NUM = 1;
    }
} gOneThread;

bool WaitForStatus(TPCI_Executor::Worker* w, int status, int ms)
{
    for (int i = 0;  i < ms;  i++) {
        if (status == w->mWorkerStatus) {
            return true;
        }
        usleep(1000);
    }
    return status == w->mWorkerStatus;
}

} // namespace

/**
 * A task that is queued while the pool is busy.
 *
 * `AddTask` tells the pool that work has arrived in two ways: it signals the
 * cond, and it raises a flag. The signal reaches a thread that is waiting; the
 * flag is what is meant to reach one that is busy, and it is never taken down
 * again except by a thread on its way to waiting. So a task that is queued
 * while the thread is busy leaves the flag standing after the work has been
 * taken, and the next time the thread has nothing to do the flag answers for
 * work that is not there: the pool concludes that it has lost a task and
 * switches itself off, for good.
 */
TEST(InvokePool, AnswerStillComesAfterATaskWasQueuedWhileItWasBusy)
{
    AutoPtr<TPCI_Executor> exec = TPCI_Executor::GetInstance();
    ASSERT_TRUE(nullptr != exec);

    AutoPtr<IRPCChannel> slow = new TimedChannel(300000);
    AutoPtr<IRPCChannel> quick = new TimedChannel(0);

    // The first task is taken at once and runs for a while.
    int posA = exec->RunTask(slow, nullptr, nullptr, nullptr);
    ASSERT_LE(0, posA);
    TPCI_Executor::Worker* wA = ThreadPoolChannelInvoke::mWorkerList[posA];
    ASSERT_TRUE(nullptr != wA);
    ASSERT_TRUE(WaitForStatus(wA, TPCI_WORKER_TASK_RUNNING, 2000));

    // The second is queued while the one thread is busy with the first, which
    // is the only thing that has to happen.
    int posB = exec->RunTask(quick, nullptr, nullptr, nullptr);
    ASSERT_LE(0, posB);
    TPCI_Executor::Worker* wB = ThreadPoolChannelInvoke::mWorkerList[posB];
    ASSERT_TRUE(nullptr != wB);

    ASSERT_TRUE(WaitForStatus(wA, TPCI_WORKER_TASK_FINISH, 5000));
    ASSERT_TRUE(WaitForStatus(wB, TPCI_WORKER_TASK_FINISH, 5000));

    // The pool has answered everything it was given and has nothing left. It
    // is asked once more, and it is still a pool: it answers.
    int posC = exec->RunTask(quick, nullptr, nullptr, nullptr);
    ASSERT_LE(0, posC);
    TPCI_Executor::Worker* wC = ThreadPoolChannelInvoke::mWorkerList[posC];
    ASSERT_TRUE(nullptr != wC);

    bool answered = WaitForStatus(wC, TPCI_WORKER_TASK_FINISH, 3000);
    EXPECT_TRUE(answered) << "no answer to a task given to a pool that had "
                             "nothing left to do, after one was queued while "
                             "it was busy";

    exec->CleanTask(posA);
    exec->CleanTask(posB);
    exec->CleanTask(posC);
}

/**
 * A slot that has been emptied.
 *
 * `CleanTask` empties a slot, and `AddTask` takes an empty slot as somewhere
 * to put the next task - both are right. But the same empty slot is what
 * `LookingForReadyWorker` answers as work to do, and the thread takes it as a
 * task and writes the status of a worker that is not there.
 */
TEST(InvokePool, AnEmptiedSlotIsRoomForATaskAndNotATask)
{
    AutoPtr<TPCI_Executor> exec = TPCI_Executor::GetInstance();
    ASSERT_TRUE(nullptr != exec);

    AutoPtr<IRPCChannel> slow = new TimedChannel(300000);
    AutoPtr<IRPCChannel> quick = new TimedChannel(0);

    int posA = exec->RunTask(slow, nullptr, nullptr, nullptr);
    ASSERT_LE(0, posA);
    TPCI_Executor::Worker* wA = ThreadPoolChannelInvoke::mWorkerList[posA];
    ASSERT_TRUE(nullptr != wA);
    ASSERT_TRUE(WaitForStatus(wA, TPCI_WORKER_TASK_RUNNING, 2000));

    int posB = exec->RunTask(slow, nullptr, nullptr, nullptr);
    ASSERT_LE(0, posB);
    TPCI_Executor::Worker* wB = ThreadPoolChannelInvoke::mWorkerList[posB];
    ASSERT_TRUE(nullptr != wB);

    // The first task is answered and its slot is emptied while the thread is
    // busy with the second: when it comes back for work, the empty slot is
    // the first thing it sees.
    ASSERT_TRUE(WaitForStatus(wA, TPCI_WORKER_TASK_FINISH, 5000));
    exec->CleanTask(posA);

    ASSERT_TRUE(WaitForStatus(wB, TPCI_WORKER_TASK_FINISH, 5000));

    int posC = exec->RunTask(quick, nullptr, nullptr, nullptr);
    ASSERT_LE(0, posC);
    TPCI_Executor::Worker* wC = ThreadPoolChannelInvoke::mWorkerList[posC];
    ASSERT_TRUE(nullptr != wC);

    bool answered = WaitForStatus(wC, TPCI_WORKER_TASK_FINISH, 3000);
    EXPECT_TRUE(answered) << "no answer to a task given to a pool that had "
                             "an empty slot in front of it";

    exec->CleanTask(posB);
    exec->CleanTask(posC);
}
