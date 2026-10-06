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

#ifndef __COMO_STRESS_COMMON_H__
#define __COMO_STRESS_COMMON_H__

#include <comotypes.h>

#include <atomic>
#include <mutex>
#include <string>
#include <vector>

namespace como {
namespace stress {

/**
 * A soak test is driven by time first: it is the same workload running for ten
 * minutes or for a day that says whether the runtime holds up, and not the
 * same workload running a fixed number of times. --iterations is kept because
 * it is the quick way to reproduce something, but the clock is what stops a
 * run by default.
 */
struct StressConfig
{
    Integer     durationSeconds;
    Integer     maxIterations;
    Integer     warmupSeconds;
    Integer     reportIntervalSeconds;
    Integer     threadCount;
    Integer     serverPid;
    Integer     connectTimeoutSeconds;
    Integer     callTimeoutSeconds;
    Boolean     enableLocal;
    Boolean     enableRpc;
    Boolean     enableReflection;
    Boolean     enableCorelib;
    Boolean     enableConcurrency;
    Boolean     enableRichTypes;
    Boolean     enableRuntimeApi;
    Boolean     enableRandom;
    Boolean     verbose;
    // Hand the allocator's spare pages back to the kernel every window. It is a
    // question, not a setting to run with: whatever stays resident with this
    // switched on is resident because the runtime is holding it, and whatever
    // stops growing was the allocator's working space and not a leak.
    Boolean     trimEachWindow;
    // How much of a run is asked to happen from several threads at once, as a
    // level: 0 none of it, 1 what a run has always had, and above that the
    // bursts that contend over the component, the object, the metadata and the
    // channel get a larger and larger share of the draw.
    Integer     concurrencyLevel;
    // What the randomized driver answers to: the seed everything draws from
    // (0: draw one and say which it was), how hard it pushes, and how many
    // objects one worker may be holding at once.
    Long        randomSeed;
    Integer     randomIntensity;
    Integer     randomMaxObjects;
    std::string localhostAddr;
    std::string serviceAddr;
    std::string serviceManagerAddr;
    std::string serviceName;
    std::string faultLogPath;

    StressConfig();
};

class StressStats
{
public:
    StressStats();

    void Reset();

    std::atomic<Long>       iterations;
    std::atomic<Long>       componentCreate;
    std::atomic<Long>       componentRelease;
    std::atomic<Long>       interfaceCalls;
    std::atomic<Long>       interfaceFailures;
    std::atomic<Long>       rpcCalls;
    std::atomic<Long>       rpcFailures;
    std::atomic<Long>       rpcObjectCreate;
    std::atomic<Long>       rpcObjectRelease;
    std::atomic<Long>       rpcServiceRecycle;
    // What the RPC side is holding, counted the way a run can see it: a
    // connection is a handle on the service one worker took, a proxy is an
    // object it was given to call through, and what the server holds for that
    // proxy is its stub. A parcelable object is named apart from those two
    // because it never has a stub behind it.
    std::atomic<Long>       rpcProxyCreate;
    std::atomic<Long>       rpcProxyRelease;
    std::atomic<Long>       rpcParcelableCreate;
    std::atomic<Long>       rpcParcelableRelease;
    std::atomic<Long>       rpcLiveProxies;
    std::atomic<Long>       rpcPeakProxies;
    std::atomic<Long>       rpcConnections;
    std::atomic<Long>       rpcLiveConnections;
    std::atomic<Long>       rpcPeakConnections;
    std::atomic<Long>       reflectionCalls;
    std::atomic<Long>       reflectionFailures;
    // How many parameters of how many methods were asked about, and how many
    // of them the metadata had no type for: the first is what says the walk
    // went anywhere, the second is the shape of parameter a caller that trusts
    // GetType to answer comes to grief on.
    std::atomic<Long>       reflectionParameters;
    std::atomic<Long>       reflectionNoType;
    // How many lists of parameters the metadata refused to build: a method one
    // of whose parameters has no type in this component's type table. Counted
    // apart from the two above because it is a fact about the metadata and not
    // a fault, and a run that never asks about one of them has not been
    // anywhere near the interesting part of libcore.
    std::atomic<Long>       reflectionRefused;
    std::atomic<Long>       corelibCalls;
    std::atomic<Long>       corelibFailures;
    std::atomic<Long>       corelibObjectCreate;
    std::atomic<Long>       corelibObjectRelease;
    std::atomic<Long>       runtimeCalls;
    std::atomic<Long>       runtimeFailures;
    // How many rounds of the runtime's own toolkit were drawn: the string
    // helpers, the block allocator and what it says about processes. Counted
    // apart from runtimeCalls because without it a run can say the runtime was
    // called fourteen million times and never say whether those were reached
    // at all.
    std::atomic<Long>       runtimeUtilsRounds;
    std::atomic<Long>       threadCreate;
    std::atomic<Long>       threadJoin;
    // How many times a burst was asked for: several threads doing the same
    // thing to something they share, which is the part of a run that says
    // whether the runtime keeps them apart.
    std::atomic<Long>       concurrencyOps;
    std::atomic<Long>       failures;
    std::atomic<Long>       timeouts;
    // What only the randomized driver counts: how many operations it asked
    // for, how many of those the model said no to, how many objects were alive
    // at the busiest moment, and the two kinds of answer that are not failures
    // of a call but failures of what the call implies.
    std::atomic<Long>       randomOperations;
    std::atomic<Long>       randomSkipped;
    std::atomic<Long>       referenceErrors;
    std::atomic<Long>       stateErrors;
    std::atomic<Long>       bursts;
    std::atomic<Long>       peakLiveObjects;
};

/**
 * The four things the RPC side of a run can be holding, counted together
 * because a proxy and the connection it came over are made in one place and let
 * go of in another, and a run is judged on whether the two agree at the end.
 */
void NoteConnectionMade(
    /* [in] */ StressStats& stats);

void NoteConnectionGone(
    /* [in] */ StressStats& stats);

void NoteProxyMade(
    /* [in] */ StressStats& stats);

void NoteProxyGone(
    /* [in] */ StressStats& stats);

/**
 * One line per thing that went wrong, written as it happens: a soak test that
 * runs for a day cannot keep everything in memory to report at the end, and
 * it cannot print either, because what it prints is the counters.
 */
class FaultLog
{
public:
    explicit FaultLog(
        /* [in] */ const std::string& path);

    ~FaultLog();

    Boolean Open();

    void Record(
        /* [in] */ const char* scenario,
        /* [in] */ Long iteration,
        /* [in] */ const char* channel,
        /* [in] */ const char* component,
        /* [in] */ const char* interfaceName,
        /* [in] */ const char* method,
        /* [in] */ const std::string& inputSummary,
        /* [in] */ const std::string& expected,
        /* [in] */ const std::string& actual);

    Long Count() const;

    const std::string& Path() const;

private:
    std::mutex  mLock;
    std::string mPath;
    FILE*       mFile;
    std::atomic<Long> mCount;
};

struct ResourceSample
{
    Long    elapsedMs;
    Long    rssKB;
    Long    vmSizeKB;
    Long    heapKB;
    // What the allocator has handed back and is still sitting on. It is asked
    // alongside what the process is occupying because the two together are what
    // answers the question a growth asks: resident memory that grows while what
    // is handed out does not is memory the allocator is holding rather than
    // memory that was lost.
    Long    heapFreeKB;
    Integer threadCount;
    Integer fdCount;
    // How many of those descriptors are sockets. It is the only one of these
    // numbers that speaks of the channel alone: an open file may be anything a
    // process keeps - a mapped file, a pipe, a log - but a socket held here is
    // a channel that was asked for and not handed back, and nothing else the
    // run looks at grows when one is left behind.
    Integer socketCount;

    ResourceSample();
};

/**
 * What the whole run says about resources: where they started, how high they
 * went, where they ended, and whether that looks like something the runtime
 * keeps hold of.
 */
struct ResourceTrend
{
    ResourceSample  start;
    ResourceSample  peak;
    ResourceSample  end;
    Long            rssGrowthKB;
    // How much of that growth came after the run was halfway through. A leak
    // keeps taking: what it costs the second half of a run is about half of
    // what it cost the whole. Something the runtime builds once - the metadata
    // of a component it was asked about for the first time, a pool that grows
    // to the number of callers that came - costs everything in the first half
    // and nothing after, and the two are told apart here.
    Long            rssLateGrowthKB;
    Double          rssSlopeKBPerHour;
    Integer         increasingIntervals;
    Integer         totalIntervals;
    Boolean         possibleMemoryLeak;
    Boolean         possibleThreadLeak;
    Boolean         possibleFdLeak;
    Boolean         possibleSocketLeak;

    ResourceTrend();
};

Long NowMilliseconds();

void FormatLocalTime(
    /* [out] */ char* buffer,
    /* [in] */ size_t size);

/**
 * Read what one process is holding, itself or another one by pid: the size it
 * occupies (RSS and virtual), what its allocator has handed out, and how many
 * threads and file descriptors it has open. Zero is what comes back when the
 * process is gone or the numbers could not be read, not a guess.
 */
Boolean ReadProcessResources(
    /* [in] */ Integer pid,
    /* [out] */ ResourceSample& sample);

ResourceTrend AnalyzeTrend(
    /* [in] */ const std::vector<ResourceSample>& samples);

} // namespace stress
} // namespace como

#endif // __COMO_STRESS_COMMON_H__
