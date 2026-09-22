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

#ifndef __COMO_STRESS_RUNTIME_H__
#define __COMO_STRESS_RUNTIME_H__

#include "StressCommon.h"
#include "StressScenarios.h"

namespace como {
namespace stress {

/**
 * The ways of getting at an object other than walking the metadata of a
 * component: by the id of its coclass, by its name, through the class object
 * made for it. They are different paths through the runtime and not three
 * names for one, and each of them hands out an object that has to go away
 * again.
 */
void RuntimeObjectApi(
    /* [in] */ WorkerContext& ctx);

/**
 * What the runtime has to refuse, and has to refuse by failing: an interface
 * an object does not have, a coclass that is not in the component, a value a
 * service will not take. Each of these is a path where the runtime has nothing
 * to hand out, and the object that it does not hand out is as much a part of
 * what can leak as the one it does.
 */
void NegativePaths(
    /* [in] */ WorkerContext& ctx);

/**
 * One object held by every worker at once, taken hold of and let go of
 * concurrently. The reference count of an object is the one piece of state
 * every thread of a run touches, and a count that is not counted atomically
 * is an object that goes away while somebody is still calling it.
 */
void SharedObjectRace(
    /* [in] */ WorkerContext& ctx);

/**
 * Threads of the runtime, made and joined again. Not many of them and not
 * without end - a run that made threads to make threads would be measuring
 * its own noise - but enough that a thread the runtime keeps after it is
 * joined is seen in the count of threads the process has.
 */
void ThreadLifecycle(
    /* [in] */ WorkerContext& ctx);

/**
 * One proxy to the service, made once and called by every worker at the same
 * time as the others: the reference count of a proxy, the answer it is waiting
 * for, the objects it hands out and takes back, all asked for by several
 * threads at once, which nothing else in this program asks about.
 */
void RpcSharedProxy(
    /* [in] */ WorkerContext& ctx);

/**
 * Threads that speak to the service and are gone again, each of them holding a
 * reference to whatever stands for the other end of the channel. What is looked
 * for is what the runtime keeps after a thread like that is joined: a proxy it
 * made for it, a socket nobody closed, an entry nobody took back out of the
 * table.
 */
void RpcThreadChurn(
    /* [in] */ WorkerContext& ctx);

/**
 * Let go of the object the SharedObjectRace scenario shares, once the run is
 * over. It is held on purpose for the whole run, and it is let go of here
 * rather than by a destructor at the end of the process: what the runtime does
 * with an object while it is going away is something this program wants to
 * still be there to see.
 */
void ReleaseSharedObject();

/**
 * Let go of the proxy the RpcSharedProxy scenario shares, once the run is over,
 * for the same reason the shared local object is let go of here rather than at
 * the end of the process.
 */
void ReleaseSharedService();

} // namespace stress
} // namespace como

#endif // __COMO_STRESS_RUNTIME_H__
