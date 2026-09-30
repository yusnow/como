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

#ifndef __COMO_STRESS_CONCURRENCY_H__
#define __COMO_STRESS_CONCURRENCY_H__

#include "StressScenarios.h"

namespace como {
namespace stress {

/**
 * The scenarios in which several threads ask the runtime for the same thing at
 * the same moment. Each one is a burst: a handful of threads is made, all of
 * them do the same piece of work, and the burst is joined before the step is
 * over. The point is not that the work is done in parallel - a soak test gets
 * its parallelism from the workers - but that it is done to something the
 * threads share:
 *
 *      ConcurrentCreateDestroy      one component, one coclass, many threads
 *                                   making objects out of it at once
 *      ConcurrentProbeRelease       one object, many threads taking and giving
 *                                   back references to it
 *      ConcurrentReflectionInvoke   one method of the metadata, many threads
 *                                   invoking it on objects of their own
 *      RpcConcurrentChurn           one service, many threads each taking a
 *                                   connection, a proxy and a remote object
 *                                   of their own and giving them back
 *
 * What is shared is what is contended over, and the reference counts, the
 * metadata and the channel are the three things a runtime keeps that more than
 * one thread can want at once.
 */
/**
 * How many threads a burst asks for, and the burst itself: the threads are
 * made, started, and every one of them is waited for before the step is over.
 * They are here rather than inside one of the scenarios because another
 * scenario - the one that asks several threads for something nobody has asked
 * for before - wants the same shape and not the same work.
 */
Integer BurstSize(
    /* [in] */ const WorkerContext& ctx);

void RunBurst(
    /* [in] */ WorkerContext& ctx,
    /* [in] */ Integer count,
    /* [in] */ void (*body)(WorkerContext&, Integer),
    /* [in] */ const char* scenario);

void ConcurrentCreateDestroy(
    /* [in] */ WorkerContext& ctx);

void ConcurrentProbeRelease(
    /* [in] */ WorkerContext& ctx);

void ConcurrentReflectionInvoke(
    /* [in] */ WorkerContext& ctx);

void RpcConcurrentChurn(
    /* [in] */ WorkerContext& ctx);

} // namespace stress
} // namespace como

#endif // __COMO_STRESS_CONCURRENCY_H__
