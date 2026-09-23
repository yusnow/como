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

#ifndef __COMO_STRESS_SCENARIOS_H__
#define __COMO_STRESS_SCENARIOS_H__

#include "StressCommon.h"
#include "RPCTestUnit.h"

#include <comoreflapi.h>
#include <comosp.h>

namespace como {
namespace stress {

// The component under test is the one the RPC tests use, and its interfaces
// live in the namespace the .como puts them in.
using namespace como::test::rpc;

/**
 * What kind of call a check is about. The counters and the fault log are kept
 * apart by it, so that a run can say which part of the runtime went wrong and
 * not just that something did.
 */
enum class Channel
{
    Local,          // a component of this process, called through its interface
    Rpc,            // the same over the channel, with the server on the other side
    Reflection,     // the metadata of a component, and calling through it
    Corelib,        // libcore: collections, text, numbers, concurrency
    Runtime         // the runtime itself: how an object is found and made, and
                    // what it answers with when it is asked for something it
                    // does not have
};

const char* ChannelName(
    /* [in] */ Channel channel);

/**
 * Everything one worker thread works with. Each thread holds its own handle on
 * the component and its own service proxy: sharing one proxy between threads
 * would be testing whatever the proxy does under a lock, while what has to be
 * watched here is whether the channel, the stub and the server side object
 * come back when a thread is done with them.
 */
struct WorkerContext
{
    Integer                     index;
    const StressConfig*         config;
    StressStats*                stats;
    FaultLog*                   faultLog;
    Long                        deadlineMs;
    Long                        iterations;
    Long                        localObjectAge;
    std::atomic<Long>*          progressMs;
    AutoPtr<IMetaComponent>     metaComponent;
    AutoPtr<IService>           service;
    AutoPtr<ITestInterface>     localObject;
    Integer                     steps[32];
    Integer                     stepCount;
    Boolean                     localReady;
    Boolean                     rpcReady;
    Boolean                     reflectionReady;
    Boolean                     corelibReady;

    WorkerContext();
};

std::string DescribeInteger(
    /* [in] */ const char* name,
    /* [in] */ Long value);

Boolean NearlyEqual(
    /* [in] */ Double left,
    /* [in] */ Double right);

void CountCall(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel);

void Fail(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ const std::string& expected,
    /* [in] */ const std::string& actual);

void VerifyInteger(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ Long expected,
    /* [in] */ Long actual);

void VerifyOk(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ Boolean condition);

void VerifyString(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ const std::string& expected,
    /* [in] */ const std::string& actual);

/**
 * True when a condition holds, reported the way a value is: what was asked
 * for, what came of it, and the error code if there was one.
 */
void VerifyCondition(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ Boolean condition,
    /* [in] */ const char* what);

/**
 * The other side of the coin: a call that is supposed to be refused. An
 * interface an object does not have, a coclass that is not in the component, a
 * value the service will not take - the runtime has to say no, and it has to
 * say no by failing rather than by answering with something it made up.
 */
void VerifyFailure(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Channel channel,
    /* [in] */ const char* scenario,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& input,
    /* [in] */ ECode ec,
    /* [in] */ Boolean condition,
    /* [in] */ const char* what);

ECode PrepareWorker(
    /* [in] */ WorkerContext& ctx);

/**
 * The metadata of a component, and calling through it. Both belong to the
 * scenarios, and both are declared here because the randomized driver asks for
 * them now too: neither is improved by being written out a second time there.
 */
void ReflectionMetadata(
    /* [in] */ WorkerContext& ctx);

void ReflectionInvoke(
    /* [in] */ WorkerContext& ctx);

void RunWorker(
    /* [in] */ WorkerContext& ctx);

void FinishWorker(
    /* [in] */ WorkerContext& ctx);

} // namespace stress
} // namespace como

#endif // __COMO_STRESS_SCENARIOS_H__
