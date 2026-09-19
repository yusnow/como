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
    Integer                     steps[5];
    Integer                     stepCount;
    Boolean                     localReady;
    Boolean                     rpcReady;

    WorkerContext();
};

ECode PrepareWorker(
    /* [in] */ WorkerContext& ctx);

void RunWorker(
    /* [in] */ WorkerContext& ctx);

void FinishWorker(
    /* [in] */ WorkerContext& ctx);

} // namespace stress
} // namespace como

#endif // __COMO_STRESS_SCENARIOS_H__
