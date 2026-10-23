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

#include "StressCommon.h"
#include "StressRandom.h"
#include "StressRuntime.h"
#include "StressScenarios.h"

#include <ComoConfig.h>
#include <como/core/Thread.h>
#include <comoapi.h>
#include <comolog.h>

#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <functional>
#include <thread>
#include <vector>

namespace como {
namespace stress {

static void PrintUsage(
    /* [in] */ const char* program)
{
    printf("Usage: %s [options]\n", program);
    printf("\n");
    printf("A soak test for COMO: the same set of calls, over and over, for as\n");
    printf("long as it is asked to run, watching what the process holds while it\n");
    printf("does. It is not part of the functional tests, and it is not run by\n");
    printf("them; tools/runStressTest.sh starts it with the service it needs.\n");
    printf("\n");
    printf("  --duration SECONDS       how long to run, in seconds (default 600)\n");
    printf("  --iterations N           stop after N iterations instead (default 0:\n");
    printf("                           no limit, the clock stops the run)\n");
    printf("  --warmup SECONDS         run this long before the baseline is taken\n");
    printf("                           (default 5)\n");
    printf("  --report-interval SEC    how often to print counters (default 10)\n");
    printf("  --threads N              worker threads (default 4; 1 for no\n");
    printf("                           concurrency at all)\n");
    printf("  --server-pid PID         sample this process too, which is how the\n");
    printf("                           server side of an RPC run is watched\n");
    printf("  --connect-timeout SEC    how long to wait for the service (default 30)\n");
    printf("  --call-timeout SEC       no progress from a worker for this long is\n");
    printf("                           reported as a possible deadlock (default 30)\n");
    printf("  --log PATH               where the faults are written\n");
    printf("  --localhost ADDR         own ZeroMQ endpoint (default tcp://127.0.0.1:9085)\n");
    printf("  --service ADDR           Service1 ZeroMQ endpoint (default tcp://127.0.0.1:9082)\n");
    printf("  --servicemanager ADDR    ServiceManager endpoint (default tcp://127.0.0.1:9088)\n");
    printf("  --service-name NAME      name the service is registered under\n");
    printf("  --service-names A,B,C    several peers, each registered under a name of\n");
    printf("                           its own, with every call aimed at one of them\n");
    printf("                           (default rpcserviceZMQ)\n");
    printf("  --no-local               leave out the local component scenarios\n");
    printf("  --no-rpc                 leave out the RPC scenarios\n");
    printf("  --no-reflection          leave out the metadata scenarios\n");
    printf("  --no-corelib             leave out the libcore scenarios\n");
    printf("  --no-concurrency         run one worker thread\n");
    printf("  --concurrency LEVEL      how much of the run happens from several\n");
    printf("                           threads at once: 0 none, 1 what a run has\n");
    printf("                           always had (the default), 2 to 4 twice to\n");
    printf("                           eight times as much of it\n");
    printf("  --no-rich-types          leave out array, struct and enum arguments\n");
    printf("  --no-runtime-api         leave out the runtime object API scenarios\n");
    printf("  --verbose                keep the debug logs of the runtime\n");
    printf("  --trim                   hand the allocator's spare pages back every\n");
    printf("                           window, which is how a run tells its own growth\n");
    printf("                           apart from the allocator's working space\n");
    printf("\n");
    printf("  --random                 drive the run at random instead of walking the\n");
    printf("                           rounds of scenarios: what is called, in which\n");
    printf("                           order, over which channel and with what is drawn\n");
    printf("                           from a seed rather than written down\n");
    printf("  --seed N                 draw everything from this seed (default: one is\n");
    printf("                           drawn and printed). A failure comes with the seed\n");
    printf("                           that produced it, and giving it back here asks\n");
    printf("                           for the same sequence again\n");
    printf("  --intensity LEVEL        how hard the randomized run pushes: low, medium\n");
    printf("                           or high (default medium)\n");
    printf("  --max-objects N          how many objects one worker may hold at once in a\n");
    printf("                           randomized run (default 24)\n");
    printf("  --help                   print this\n");
    printf("\n");
    printf("Exit status: 0 the run held up, 1 it did not, 2 the arguments are no\n");
    printf("good, 3 the service could not be reached.\n");
}

static Boolean TakeIntegerValue(
    /* [in] */ int argc,
    /* [in] */ char** argv,
    /* [in] */ int& index,
    /* [out] */ Integer& value)
{
    if ((index + 1) >= argc) {
        return false;
    }
    value = (Integer)strtol(argv[++index], nullptr, 10);
    return true;
}

// A seed does not fit in an Integer, and it is not worth limiting to one: it is
// whatever number the run is asked to draw from, and a large one is no worse
// than a small one.
static Boolean TakeLongValue(
    /* [in] */ int argc,
    /* [in] */ char** argv,
    /* [in] */ int& index,
    /* [out] */ Long& value)
{
    if ((index + 1) >= argc) {
        return false;
    }
    value = (Long)strtoll(argv[++index], nullptr, 10);
    return true;
}

static Boolean TakeStringValue(
    /* [in] */ int argc,
    /* [in] */ char** argv,
    /* [in] */ int& index,
    /* [out] */ std::string& value)
{
    if ((index + 1) >= argc) {
        return false;
    }
    value = argv[++index];
    return true;
}

// Two macros fewer would be nicer, but every option needs the same two lines
// and writing them out sixty times is its own kind of mistake.
#define TAKE_INTEGER(field)                                                  \
    do {                                                                     \
        if (!TakeIntegerValue(argc, argv, i, (field))) {                     \
            fprintf(stderr, "[stress] %s needs a value\n", arg);             \
            return 2;                                                        \
        }                                                                    \
    } while (false)

#define TAKE_LONG(field)                                                     \
    do {                                                                     \
        if (!TakeLongValue(argc, argv, i, (field))) {                        \
            fprintf(stderr, "[stress] %s needs a value\n", arg);             \
            return 2;                                                        \
        }                                                                    \
    } while (false)

#define TAKE_STRING(field)                                                   \
    do {                                                                     \
        if (!TakeStringValue(argc, argv, i, (field))) {                      \
            fprintf(stderr, "[stress] %s needs a value\n", arg);             \
            return 2;                                                        \
        }                                                                    \
    } while (false)

/**
 * Several service names written as one argument, taken apart on the commas.
 *
 * An empty one is refused rather than read as "one service": a run aimed at no
 * service at all is a run that reports having found nothing, which is the shape
 * of a different failure, and it is better asked to name what it is aimed at
 * again than to have its answer read for it.
 */
static void SplitServiceNames(
    /* [in] */ const std::string& argument,
    /* [out] */ std::vector<std::string>& names)
{
    names.clear();

    size_t begin = 0;
    while (begin <= argument.size()) {
        size_t comma = argument.find(',', begin);
        size_t end = (std::string::npos == comma) ? argument.size() : comma;

        // A space either side of a comma is somebody writing a list, not part
        // of a name.
        while ((begin < end) && (' ' == argument[begin])) {
            begin++;
        }
        while ((end > begin) && (' ' == argument[end - 1])) {
            end--;
        }
        if (end > begin) {
            names.push_back(argument.substr(begin, end - begin));
        }

        if (std::string::npos == comma) {
            break;
        }
        begin = comma + 1;
    }
}

/**
 * 0 go on, 1 the usage was printed and there is nothing to run, 2 the
 * arguments are wrong.
 */
static Integer ParseArguments(
    /* [in] */ int argc,
    /* [in] */ char** argv,
    /* [out] */ StressConfig& config)
{
    std::string level;

    for (int i = 1;  i < argc;  i++) {
        const char* arg = argv[i];

        if ((0 == strcmp(arg, "--help")) || (0 == strcmp(arg, "-h"))) {
            PrintUsage(argv[0]);
            return 1;
        }
        else if (0 == strcmp(arg, "--duration")) {
            TAKE_INTEGER(config.durationSeconds);
        }
        else if (0 == strcmp(arg, "--iterations")) {
            TAKE_INTEGER(config.maxIterations);
        }
        else if (0 == strcmp(arg, "--warmup")) {
            TAKE_INTEGER(config.warmupSeconds);
        }
        else if (0 == strcmp(arg, "--report-interval")) {
            TAKE_INTEGER(config.reportIntervalSeconds);
        }
        else if (0 == strcmp(arg, "--threads")) {
            TAKE_INTEGER(config.threadCount);
        }
        else if (0 == strcmp(arg, "--server-pid")) {
            TAKE_INTEGER(config.serverPid);
        }
        else if (0 == strcmp(arg, "--connect-timeout")) {
            TAKE_INTEGER(config.connectTimeoutSeconds);
        }
        else if (0 == strcmp(arg, "--call-timeout")) {
            TAKE_INTEGER(config.callTimeoutSeconds);
        }
        else if (0 == strcmp(arg, "--log")) {
            TAKE_STRING(config.faultLogPath);
        }
        else if (0 == strcmp(arg, "--localhost")) {
            TAKE_STRING(config.localhostAddr);
        }
        else if (0 == strcmp(arg, "--service")) {
            TAKE_STRING(config.serviceAddr);
        }
        else if (0 == strcmp(arg, "--servicemanager")) {
            TAKE_STRING(config.serviceManagerAddr);
        }
        else if (0 == strcmp(arg, "--service-name")) {
            TAKE_STRING(config.serviceName);
        }
        else if (0 == strcmp(arg, "--service-names")) {
            // Several peers, each under a name of its own, and every call aimed
            // at one of them. Given without --service-name it also says what the
            // one name is, so that a caller that still speaks of one service is
            // answered the same way it always was.
            std::string many;
            TAKE_STRING(many);
            SplitServiceNames(many, config.serviceNames);
            if (config.serviceNames.empty()) {
                return 2;
            }
            config.serviceName = config.serviceNames[0];
        }
        else if (0 == strcmp(arg, "--no-local")) {
            config.enableLocal = false;
        }
        else if (0 == strcmp(arg, "--no-rpc")) {
            config.enableRpc = false;
        }
        else if (0 == strcmp(arg, "--no-reflection")) {
            config.enableReflection = false;
        }
        else if (0 == strcmp(arg, "--no-corelib")) {
            config.enableCorelib = false;
        }
        else if (0 == strcmp(arg, "--no-concurrency")) {
            config.enableConcurrency = false;
        }
        else if (0 == strcmp(arg, "--concurrency")) {
            TAKE_INTEGER(config.concurrencyLevel);
            if (config.concurrencyLevel < 0) {
                config.concurrencyLevel = 0;
            }
            if (config.concurrencyLevel > 4) {
                config.concurrencyLevel = 4;
            }
        }
        else if (0 == strcmp(arg, "--no-rich-types")) {
            config.enableRichTypes = false;
        }
        else if (0 == strcmp(arg, "--no-runtime-api")) {
            config.enableRuntimeApi = false;
        }
        else if (0 == strcmp(arg, "--random")) {
            config.enableRandom = true;
        }
        else if (0 == strcmp(arg, "--seed")) {
            TAKE_LONG(config.randomSeed);
        }
        else if (0 == strcmp(arg, "--intensity")) {
            TAKE_STRING(level);
            if (0 == strcmp(level.c_str(), "low")) {
                config.randomIntensity = (Integer)Intensity::Low;
            }
            else if (0 == strcmp(level.c_str(), "medium")) {
                config.randomIntensity = (Integer)Intensity::Medium;
            }
            else if (0 == strcmp(level.c_str(), "high")) {
                config.randomIntensity = (Integer)Intensity::High;
            }
            else {
                fprintf(stderr, "[stress] --intensity wants low, medium or high\n");
                return 2;
            }
        }
        else if (0 == strcmp(arg, "--max-objects")) {
            TAKE_INTEGER(config.randomMaxObjects);
        }
        else if (0 == strcmp(arg, "--verbose")) {
            config.verbose = true;
        }
        else if (0 == strcmp(arg, "--trim")) {
            config.trimEachWindow = true;
        }
        else {
            fprintf(stderr, "[stress] unknown option: %s\n", arg);
            return 2;
        }
    }

    if (!config.enableLocal && !config.enableRpc &&
        !config.enableReflection && !config.enableCorelib) {
        fprintf(stderr, "[stress] nothing to run: every scenario group was left out\n");
        return 2;
    }
    if (config.durationSeconds <= 0) {
        fprintf(stderr, "[stress] --duration has to be more than zero\n");
        return 2;
    }
    if (config.threadCount < 1) {
        config.threadCount = 1;
    }
    if (config.enableRandom) {
        if (config.randomMaxObjects < 1) {
            config.randomMaxObjects = 1;
        }
        if (config.randomMaxObjects > 64) {
            // The slots of the model are a fixed array, and objects beyond them
            // would be objects this test was not watching.
            config.randomMaxObjects = 64;
        }
    }
    if (!config.enableConcurrency) {
        config.threadCount = 1;
    }

    return 0;
}

/**
 * The counters and the resources, printed while the run is going. What it is
 * for is a run left alone for hours: the line it prints every so often is what
 * says whether it is still healthy, and whether it is getting less so.
 */
class StressMonitor
{
public:
    StressMonitor(
        /* [in] */ const StressConfig* config,
        /* [in] */ StressStats* stats,
        /* [in] */ FaultLog* faultLog,
        /* [in] */ std::atomic<Long>* progress,
        /* [in] */ Integer workerCount,
        /* [in] */ Long startMs,
        /* [in] */ std::atomic<Boolean>* running)
        : mConfig(config)
        , mStats(stats)
        , mFaultLog(faultLog)
        , mProgress(progress)
        , mWorkerCount(workerCount)
        , mStartMs(startMs)
        , mRunning(running)
    {
        mWarned = new Boolean[workerCount];
        for (Integer i = 0;  i < workerCount;  i++) {
            mWarned[i] = false;
        }
    }

    ~StressMonitor()
    {
        delete[] mWarned;
    }

    void Run()
    {
        Long nextReportAt = mStartMs + mConfig->reportIntervalSeconds * 1000;

        while (mRunning->load()) {
            usleep(200 * 1000);

            Long now = NowMilliseconds();
            WatchProgress(now);

            if (now < nextReportAt) {
                continue;
            }
            nextReportAt = now + mConfig->reportIntervalSeconds * 1000;

            // Handing back what the allocator is holding tells the two kinds of
            // growth apart: whatever is still resident after this is resident
            // because the runtime kept it. It is asked for explicitly, because
            // a run that trims by itself measures something else than the run
            // it is meant to be.
            if (mConfig->trimEachWindow) {
                malloc_trim(0);
            }

            ResourceSample self;
            if (ReadProcessResources((Integer)getpid(), self)) {
                self.elapsedMs = now - mStartMs;
                mSamples.push_back(self);
            }

            if (mConfig->serverPid > 0) {
                ResourceSample server;
                if (ReadProcessResources(mConfig->serverPid, server)) {
                    server.elapsedMs = self.elapsedMs;
                    mServerSamples.push_back(server);
                }
            }

            PrintLine(self);
        }
    }

    const std::vector<ResourceSample>& Samples() const
    {
        return mSamples;
    }

    const std::vector<ResourceSample>& ServerSamples() const
    {
        return mServerSamples;
    }

private:
    /**
     * A worker that has not moved for a long time is either blocked or gone
     * round a loop that never ends. Neither of them is something the counters
     * will show, so it is watched for and reported here.
     */
    void WatchProgress(
        /* [in] */ Long now)
    {
        Long limit = (Long)mConfig->callTimeoutSeconds * 1000;

        for (Integer i = 0;  i < mWorkerCount;  i++) {
            Long last = mProgress[i].load();
            if (0 == last) {
                continue;
            }

            if ((now - last) > limit) {
                if (mWarned[i]) {
                    continue;
                }
                mWarned[i] = true;

                mStats->timeouts.fetch_add(1);
                mStats->failures.fetch_add(1);

                char detail[128];
                snprintf(detail, sizeof(detail),
                         "worker %d made no progress for %lld ms (now %lld, last %lld)",
                         (int)i, now - last, now, last);
                mFaultLog->Record("Watchdog", -1, "local+rpc", "-", "-",
                                  "iteration progress", detail,
                                  "progress within the call timeout", detail);
                printf("[stress][STUCK] %s\n", detail);
                fflush(stdout);
            }
            else {
                mWarned[i] = false;
            }
        }
    }

    void PrintLine(
        /* [in] */ const ResourceSample& self)
    {
        Long elapsedS = self.elapsedMs / 1000;
        Long seconds = elapsedS % 60;
        Long minutes = (elapsedS / 60) % 60;
        Long hours = elapsedS / 3600;

        const ResourceSample& first =
                mSamples.empty() ? self : mSamples.front();

        printf("[stress] %02lld:%02lld:%02lld | iter %lld | create %lld release %lld "
               "| local %lld (fail %lld) | rpc %lld (fail %lld) | rpcObj %lld/%lld "
               "| svcRecycle %lld | refl %lld (fail %lld, params %lld) "
               "| core %lld (fail %lld) "
               "coreObj %lld/%lld "
               "| rt %lld (fail %lld) | thr %d | fd %d | sock %d "
               "| rss %lldKB (%+lldKB) "
               "| vm %lldKB | heap %lldKB (free %lldKB)",
               hours, minutes, seconds,
               mStats->iterations.load(),
               mStats->componentCreate.load(), mStats->componentRelease.load(),
               mStats->interfaceCalls.load(), mStats->interfaceFailures.load(),
               mStats->rpcCalls.load(), mStats->rpcFailures.load(),
               mStats->rpcObjectCreate.load(), mStats->rpcObjectRelease.load(),
               mStats->rpcServiceRecycle.load(),
               mStats->reflectionCalls.load(), mStats->reflectionFailures.load(),
               mStats->reflectionParameters.load(),
               mStats->corelibCalls.load(), mStats->corelibFailures.load(),
               mStats->corelibObjectCreate.load(), mStats->corelibObjectRelease.load(),
               mStats->runtimeCalls.load(), mStats->runtimeFailures.load(),
               self.threadCount, self.fdCount, self.socketCount,
               self.rssKB, self.rssKB - first.rssKB,
               self.vmSizeKB, self.heapKB, self.heapFreeKB);

        // A randomized run is judged on what it drew and on whether the model
        // still agrees with the runtime, so those are in the line too: a run
        // whose counters stop moving is a run that has stopped.
        if (mConfig->enableRandom) {
            printf(" | ops %lld | proxy %lld/%lld conn %lld held %lld | refErr %lld",
                   mStats->randomOperations.load(),
                   mStats->rpcProxyCreate.load(), mStats->rpcProxyRelease.load(),
                   mStats->rpcConnections.load(), mStats->rpcLiveConnections.load(),
                   mStats->referenceErrors.load());
        }

        if (!mServerSamples.empty()) {
            const ResourceSample& server = mServerSamples.back();
            const ResourceSample& serverFirst = mServerSamples.front();
            printf(" | server: rss %lldKB (%+lldKB) thr %d fd %d",
                   server.rssKB, server.rssKB - serverFirst.rssKB,
                   server.threadCount, server.fdCount);
        }

        printf("\n");
        fflush(stdout);
    }

    const StressConfig*             mConfig;
    StressStats*                    mStats;
    FaultLog*                       mFaultLog;
    std::atomic<Long>*              mProgress;
    Integer                         mWorkerCount;
    Long                            mStartMs;
    std::atomic<Boolean>*           mRunning;
    Boolean*                        mWarned;
    std::vector<ResourceSample>     mSamples;
    std::vector<ResourceSample>     mServerSamples;
};

/**
 * One worker of the run, and why it is a thread of the runtime and not a bare
 * one: what it calls into is libcore as well as the components, and libcore
 * asks the thread it is running on who it is - a synchronized collection wants
 * the id of the thread that is holding it. A thread the runtime has not been
 * told about has no answer to that, and asking it anyway is where a run that
 * looked healthy for hours fell over.
 */
class StressWorker
    : public core::Thread
{
public:
    ECode Constructor(
        /* [in] */ WorkerContext* ctx)
    {
        mCtx = ctx;
        return Thread::Constructor();
    }

    ECode Run() override
    {
        RunWorker(*mCtx);
        return NOERROR;
    }

private:
    WorkerContext*  mCtx;
};

/**
 * One pass over the workers: get hold of what they need, run them until the
 * deadline, then let go of it. The run does this twice, once for the warm up
 * that is not counted and once for the run that is.
 */
static ECode RunPhase(
    /* [in] */ WorkerContext* workers,
    /* [in] */ Integer workerCount,
    /* [in] */ Long deadlineMs)
{
    for (Integer i = 0;  i < workerCount;  i++) {
        workers[i].deadlineMs = deadlineMs;
        ECode ec = PrepareWorker(workers[i]);
        if (FAILED(ec)) {
            return ec;
        }
    }

    std::vector<AutoPtr<StressWorker>> threads;
    for (Integer i = 0;  i < workerCount;  i++) {
        AutoPtr<StressWorker> worker = new StressWorker();
        ECode ec = worker->Constructor(&workers[i]);
        if (FAILED(ec)) {
            return ec;
        }
        ec = worker->Start();
        if (FAILED(ec)) {
            return ec;
        }
        threads.push_back(worker);
    }

    for (size_t i = 0;  i < threads.size();  i++) {
        threads[i]->Join();
    }

    for (Integer i = 0;  i < workerCount;  i++) {
        FinishWorker(workers[i]);
    }

    return NOERROR;
}

static void PrintTrend(
    /* [in] */ const char* who,
    /* [in] */ const ResourceTrend& trend)
{
    printf("  %-24s RSS start %lld KB, end %lld KB, peak %lld KB\n",
           who, trend.start.rssKB, trend.end.rssKB, trend.peak.rssKB);
    printf("  %-24s growth %+lld KB (%+.1f%%), %+.1f KB/hour, grew in %d of %d windows\n",
           "", trend.rssGrowthKB,
           (0 == trend.start.rssKB) ? 0.0
                : 100.0 * (Double)trend.rssGrowthKB / (Double)trend.start.rssKB,
           trend.rssSlopeKBPerHour, trend.increasingIntervals, trend.totalIntervals);
    printf("  %-24s threads %d -> %d (peak %d), descriptors %d -> %d (peak %d),"
           " sockets %d -> %d (peak %d)\n",
           "", trend.start.threadCount, trend.end.threadCount,
           trend.peak.threadCount, trend.start.fdCount, trend.end.fdCount,
           trend.peak.fdCount, trend.start.socketCount, trend.end.socketCount,
           trend.peak.socketCount);
}

// How many of the operations a failing worker remembers are printed with the
// summary. The seed says how to get the same draws again; these say where along
// them the run went wrong.
static const Integer kFailureHistoryLines = 24;

} // namespace stress
} // namespace como

int main(
    int argc,
    char** argv)
{
    using namespace como;
    using namespace como::stress;

    StressConfig config;
    Integer parsed = ParseArguments(argc, argv, config);
    if (1 == parsed) {
        return 0;
    }
    if (2 == parsed) {
        return 2;
    }

    if (config.faultLogPath.empty()) {
        char path[256];
        snprintf(path, sizeof(path), "como_stress_faults_%d.log", (int)getpid());
        config.faultLogPath = path;
    }

    // The runtime logs DEBUG for every proxy lookup, every parcel and every
    // dispatcher loop by default, which is what thirty thousand iterations a
    // second writes: gigabytes in minutes, and none of it is what this program
    // is looking for. What the runtime has to say about itself here is said
    // through the counters, so only warnings and errors are left on.
    // --verbose brings the rest back for a run whose purpose is to be read
    // rather than to last.
    // STRESS_LOG_VERBOSE=1 asks for one level below that, VERBOSE, which is
    // what the runtime says about waiting: who asked whom to suspend, who it is
    // still waiting for, who passed a barrier. A run that has come to a stop
    // with one thread going round a loop is asked about with this.
    const char* wantVerbose = getenv("STRESS_LOG_VERBOSE");
    Logger::SetLevel((nullptr != wantVerbose) && (0 != wantVerbose[0])
            ? Logger::VERBOSE
            : (config.verbose ? Logger::DEBUG : Logger::WARNING));

    FaultLog faultLog(config.faultLogPath);
    if (!faultLog.Open()) {
        fprintf(stderr, "[stress] cannot write the fault log at %s\n",
                config.faultLogPath.c_str());
    }

    ComoConfig::AddZeroMQEndpoint(std::string("localhost"), config.localhostAddr);
    ComoConfig::AddZeroMQEndpoint(std::string("Service1"), config.serviceAddr);
    ComoConfig::AddZeroMQEndpoint(std::string("ServiceManager"),
                                  config.serviceManagerAddr);

    // The seed is decided before anything else runs, because it is the one
    // thing a failure has to come with: without it the same sequence can never
    // be asked for again, and a random failure nobody can see twice is not one
    // anybody can fix.
    Long seed = ChooseSeed(config);

    printf("========== COMO Stress Test ==========\n");
    printf("duration            %d s\n", (int)config.durationSeconds);
    printf("iterations          %d (0 means the clock decides)\n",
           (int)config.maxIterations);
    printf("warm up             %d s\n", (int)config.warmupSeconds);
    printf("report interval     %d s\n", (int)config.reportIntervalSeconds);
    printf("workers             %d\n", (int)config.threadCount);
    printf("local scenarios     %s\n", config.enableLocal ? "yes" : "no");
    printf("rpc scenarios       %s\n", config.enableRpc ? "yes" : "no");
    printf("reflection          %s\n", config.enableReflection ? "yes" : "no");
    printf("corelib             %s\n", config.enableCorelib ? "yes" : "no");
    printf("rich types          %s\n", config.enableRichTypes ? "yes" : "no");
    printf("runtime api         %s\n", config.enableRuntimeApi ? "yes" : "no");
    printf("runtime logs        %s\n", config.verbose ? "on" : "errors only");
    if (config.enableRandom) {
        printf("driver              randomized\n");
        printf("random seed         %lld\n", seed);
        printf("intensity           %s\n",
               ((Integer)Intensity::Low == config.randomIntensity) ? "low" :
               ((Integer)Intensity::High == config.randomIntensity) ? "high" : "medium");
        printf("objects per worker  %d\n", (int)config.randomMaxObjects);
    }
    else {
        printf("driver              the rounds of scenarios\n");
        printf("random seed         %lld (nothing is drawn from it without --random)\n",
               seed);
    }
    printf("own endpoint        %s\n", config.localhostAddr.c_str());
    printf("service endpoint    %s\n", config.serviceAddr.c_str());
    printf("service manager     %s\n", config.serviceManagerAddr.c_str());
    printf("service name        %s\n", config.serviceName.c_str());
    if (config.serviceNames.size() > 1) {
        printf("services to choose  %d", (int)config.serviceNames.size());
        for (size_t i = 0;  i < config.serviceNames.size();  i++) {
            printf(" %s", config.serviceNames[i].c_str());
        }
        printf("\n");
    }
    printf("server pid          %d\n", (int)config.serverPid);
    printf("fault log           %s\n", faultLog.Path().c_str());
    printf("======================================\n");
    fflush(stdout);

    StressStats stats;

    Integer workerCount = config.threadCount;
    std::atomic<Long>* progress = new std::atomic<Long>[workerCount];
    for (Integer i = 0;  i < workerCount;  i++) {
        progress[i].store(0);
    }

    WorkerContext* workers = new WorkerContext[workerCount];
    for (Integer i = 0;  i < workerCount;  i++) {
        workers[i].index = i;
        workers[i].config = &config;
        workers[i].stats = &stats;
        workers[i].faultLog = &faultLog;
        workers[i].progressMs = &progress[i];
    }

    Long startMs = NowMilliseconds();

    // The warm up is not counted: it is where the thread pools are built and
    // the allocator takes the memory it is going to keep anyway, and counting
    // that as growth would say there is a leak in a run that is clean.
    ECode ec = RunPhase(workers, workerCount,
                        startMs + config.warmupSeconds * 1000);
    if (FAILED(ec)) {
        printf("[stress] the workers could not be started (0x%08X)\n", ec);
        delete[] workers;
        delete[] progress;
        return 3;
    }
    stats.Reset();

    ResourceSample baseline;
    ReadProcessResources((Integer)getpid(), baseline);
    baseline.elapsedMs = 0;

    std::vector<ResourceSample> serverBaseline;
    if (config.serverPid > 0) {
        ResourceSample server;
        if (ReadProcessResources(config.serverPid, server)) {
            server.elapsedMs = 0;
            serverBaseline.push_back(server);
        }
    }

    std::atomic<Boolean> running(true);
    StressMonitor monitor(&config, &stats, &faultLog, progress, workerCount,
                          startMs, &running);
    std::thread reporter(&StressMonitor::Run, &monitor);

    Long deadlineMs = startMs +
            ((Long)config.warmupSeconds + config.durationSeconds) * 1000;
    RunPhase(workers, workerCount, deadlineMs);

    // The object every worker contended over is let go of here, while the
    // runtime is still up and able to say what it thinks of that: an object
    // let go of after the runtime is gone is an object whose going away nobody
    // is around to see.
    ReleaseSharedObject();

    // The proxy the workers called through at the same time is let go of here
    // with the runtime still up, for the same reason: what the channel does when
    // the last reference to a proxy goes away is something this program wants to
    // still be watching.
    ReleaseSharedService();

    running.store(false);
    reporter.join();

    ResourceSample finalSelf;
    ReadProcessResources((Integer)getpid(), finalSelf);
    finalSelf.elapsedMs = NowMilliseconds() - startMs;

    delete[] workers;
    delete[] progress;

    std::vector<ResourceSample> samples = monitor.Samples();
    if (!samples.empty()) {
        samples[0] = baseline;
        samples[0].elapsedMs = 0;
    }
    if (samples.empty()) {
        samples.push_back(baseline);
    }
    samples.push_back(finalSelf);

    std::vector<ResourceSample> serverSamples = monitor.ServerSamples();
    if (!serverSamples.empty() && !serverBaseline.empty()) {
        serverSamples[0] = serverBaseline[0];
        serverSamples[0].elapsedMs = 0;
    }

    /**
     * A last look at the server once the workers have stopped.
     *
     * What the periodic samples saw while the workers were running is not what
     * the server kept: the connections the workers hold are open *because they
     * are being used*, and the last sample of the run was taken with them open.
     * Compared with the sample taken before the run began, that reads as growth
     * even when every one of them is let go of a moment later (measured: a run
     * said "sockets now held 26, held when the run began 5" where nothing had
     * been kept - the server was still closing them when it was looked at).
     *
     * So it is looked at again, up to two seconds, until it holds no more than
     * it held when the run began. What a server really kept never settles, and
     * that is still said.
     */
    if (config.serverPid > 0) {
        Integer heldWhenItBegan = !serverSamples.empty() ? serverSamples[0].socketCount : 0;
        ResourceSample server;
        Boolean everRead = false;
        for (Integer i = 0;  i < 20;  i++) {
            if (!ReadProcessResources((Integer)config.serverPid, server)) {
                break;
            }
            everRead = true;
            if (server.socketCount <= heldWhenItBegan) {
                break;
            }
            usleep(100 * 1000);
        }
        if (everRead) {
            server.elapsedMs = finalSelf.elapsedMs;
            serverSamples.push_back(server);
        }
    }

    ResourceTrend trend = AnalyzeTrend(samples);
    ResourceTrend serverTrend = AnalyzeTrend(serverSamples);

    Long elapsedMs = finalSelf.elapsedMs;
    Long elapsedS = elapsedMs / 1000;

    Boolean suspectedLeak = trend.possibleMemoryLeak || trend.possibleThreadLeak ||
            trend.possibleFdLeak || trend.possibleSocketLeak ||
            serverTrend.possibleMemoryLeak ||
            serverTrend.possibleThreadLeak || serverTrend.possibleFdLeak ||
            serverTrend.possibleSocketLeak;
    Boolean failed = (stats.failures.load() > 0) ||
            (stats.timeouts.load() > 0) || suspectedLeak;

    printf("\n");
    printf("========== COMO Stress Test Summary ==========\n");
    printf("\n");
    printf("Duration:           %lld s (asked for %d s)\n", elapsedS,
           (int)config.durationSeconds);
    printf("Iterations:         %lld\n", stats.iterations.load());
    printf("Random Seed:        %lld\n", config.randomSeed);
    if (config.enableRandom) {
        printf("Operations:         %lld (%lld were not legal when they came up)\n",
               stats.randomOperations.load(), stats.randomSkipped.load());
        printf("Reference errors:   %lld\n", stats.referenceErrors.load());
        printf("State errors:       %lld\n", stats.stateErrors.load());
        printf("Live objects:       peak %lld per one iteration of the model\n",
               stats.peakLiveObjects.load());
        printf("Churn bursts:       %lld\n", stats.bursts.load());
    }
    printf("\n");
    printf("Component:\n");
    printf("  Create:           %lld\n", stats.componentCreate.load());
    printf("  Release:          %lld\n", stats.componentRelease.load());
    printf("  Not released:     %lld\n",
           stats.componentCreate.load() - stats.componentRelease.load());
    printf("\n");
    printf("Interface:\n");
    printf("  Calls:            %lld\n", stats.interfaceCalls.load());
    printf("  Failures:         %lld\n", stats.interfaceFailures.load());
    printf("\n");
    printf("RPC:\n");
    printf("  Calls:            %lld\n", stats.rpcCalls.load());
    printf("  Failures:         %lld\n", stats.rpcFailures.load());
    printf("  Objects created:  %lld\n", stats.rpcObjectCreate.load());
    printf("  Objects released: %lld\n", stats.rpcObjectRelease.load());
    printf("  Not released:     %lld\n",
           stats.rpcObjectCreate.load() - stats.rpcObjectRelease.load());
    printf("  Service recycled:%lld\n", stats.rpcServiceRecycle.load());
    printf("\n");
    // What the RPC side was holding while the run was going on, which is the
    // part of it this process cannot see for itself: the runtime counts none of
    // these, so a run says what it can - a stub is born and dies with the proxy
    // it belongs to, and what is left of either at the end is the answer.
    printf("RPC Resources:\n");
    printf("  Connections:       %lld taken, %lld let go of, %lld still held\n",
           stats.rpcConnections.load(),
           stats.rpcConnections.load() - stats.rpcLiveConnections.load(),
           stats.rpcLiveConnections.load());
    printf("  Peak Connections:  %lld\n", stats.rpcPeakConnections.load());
    printf("  Proxy:             %lld made, %lld let go of, %lld left\n",
           stats.rpcProxyCreate.load(), stats.rpcProxyRelease.load(),
           stats.rpcProxyCreate.load() - stats.rpcProxyRelease.load());
    printf("  Peak Proxy:        %lld\n", stats.rpcPeakProxies.load());
    printf("  Stub:              %lld made by the server, %lld let go of\n",
           stats.rpcProxyCreate.load(), stats.rpcProxyRelease.load());
    printf("  Parcelable:        %lld made, %lld let go of\n",
           stats.rpcParcelableCreate.load(), stats.rpcParcelableRelease.load());
    printf("  Others:            %lld made by the reused scenarios\n",
           stats.rpcObjectCreate.load() - stats.rpcProxyCreate.load() -
           stats.rpcParcelableCreate.load());
    printf("  (the server's own threads, descriptors and memory are below, under the\n");
    printf("   resource trend: that is where a stub left behind would show itself)\n");
    printf("\n");
    printf("Reflection:\n");
    printf("  Calls:            %lld\n", stats.reflectionCalls.load());
    printf("  Failures:         %lld\n", stats.reflectionFailures.load());
    printf("  Parameters:       %lld\n", stats.reflectionParameters.load());
    printf("  Without a type:   %lld\n", stats.reflectionNoType.load());
    printf("  Lists refused:    %lld\n", stats.reflectionRefused.load());
    printf("\n");
    printf("Corelib:\n");
    printf("  Calls:            %lld\n", stats.corelibCalls.load());
    printf("  Failures:         %lld\n", stats.corelibFailures.load());
    printf("  Objects created:  %lld\n", stats.corelibObjectCreate.load());
    printf("  Objects released: %lld\n", stats.corelibObjectRelease.load());
    printf("  Not released:     %lld\n",
           stats.corelibObjectCreate.load() - stats.corelibObjectRelease.load());
    printf("\n");
    printf("Runtime:\n");
    printf("  Calls:            %lld\n", stats.runtimeCalls.load());
    printf("  Failures:         %lld\n", stats.runtimeFailures.load());
    printf("  Utils rounds:     %lld\n", stats.runtimeUtilsRounds.load());
    printf("  Threads made:     %lld\n", stats.threadCreate.load());
    printf("  Threads joined:   %lld\n", stats.threadJoin.load());
    printf("  Not joined:       %lld\n",
           stats.threadCreate.load() - stats.threadJoin.load());
    printf("\n");
    printf("Concurrency:\n");
    printf("  Bursts:           %lld\n", stats.concurrencyOps.load());
    printf("  Threads made:     %lld\n", stats.threadCreate.load());
    printf("  Threads joined:   %lld\n", stats.threadJoin.load());
    printf("  Not joined:       %lld\n",
           stats.threadCreate.load() - stats.threadJoin.load());
    printf("  Level:            %d\n", config.concurrencyLevel);
    printf("\n");
    printf("Memory (this process):\n");
    printf("  Start RSS:        %lld KB\n", trend.start.rssKB);
    printf("  End RSS:          %lld KB\n", trend.end.rssKB);
    printf("  Peak RSS:         %lld KB\n", trend.peak.rssKB);
    printf("  Start heap:       %lld KB\n", trend.start.heapKB);
    printf("  End heap:         %lld KB\n", trend.end.heapKB);
    printf("  Start heap free:  %lld KB\n", trend.start.heapFreeKB);
    printf("  End heap free:    %lld KB\n", trend.end.heapFreeKB);
    printf("\n");
    /**
     * What the resident memory is made of, which is the part RSS cannot say.
     * Anonymous pages are what the allocator asked the kernel for, so growth
     * here alongside a flat count of what the allocator has handed out is pages
     * it is holding rather than pages that were lost; growth in either of the
     * other two is something mapped and not let go of. Where all three answer
     * zero none of it can be read - that kernel keeps no rollup - and saying so
     * plainly beats three lines of zero.
     */
    if ((0 == trend.end.pssAnonKB) && (0 == trend.end.pssFileKB) &&
            (0 == trend.end.pssShmemKB)) {
        printf("Resident memory by kind:\n");
        printf("  (this kernel keeps no smaps_rollup, so nothing is reckoned)\n");
    }
    else {
        printf("Resident memory by kind (this process):\n");
        printf("  Anonymous:        %lld KB (%+lld over the run)\n",
               trend.end.pssAnonKB, trend.pssAnonGrowthKB);
        printf("  File-backed:      %lld KB (%+lld over the run)\n",
               trend.end.pssFileKB, trend.pssFileGrowthKB);
        printf("  Shared:           %lld KB (%+lld over the run)\n",
               trend.end.pssShmemKB, trend.pssShmemGrowthKB);
        printf("  Not accounted for:%lld KB of the %lld KB resident\n",
               trend.unaccountedEndKB, trend.end.rssKB);
    }
    printf("\n");
    printf("Mappings:\n");
    printf("  Start:            %d\n", trend.start.mapCount);
    printf("  End:              %d\n", trend.end.mapCount);
    printf("  Peak:             %d\n", trend.peak.mapCount);
    printf("\n");
    printf("Threads:\n");
    printf("  Start:            %d\n", trend.start.threadCount);
    printf("  End:              %d\n", trend.end.threadCount);
    printf("  Peak:             %d\n", trend.peak.threadCount);
    printf("\n");
    printf("File Descriptors:\n");
    printf("  Start:            %d\n", trend.start.fdCount);
    printf("  End:              %d\n", trend.end.fdCount);
    printf("  Peak:             %d\n", trend.peak.fdCount);
    printf("\n");
    printf("Sockets:\n");
    printf("  Start:            %d\n", trend.start.socketCount);
    printf("  End:              %d\n", trend.end.socketCount);
    printf("  Peak:             %d\n", trend.peak.socketCount);
    printf("\n");
    printf("Crashes:            0 (this process ran to the end)\n");
    printf("Timeouts:           %lld (workers that stopped moving)\n",
           stats.timeouts.load());
    printf("Errors:             %lld\n", stats.failures.load());
    printf("Fault log:          %s\n", faultLog.Path().c_str());
    printf("\n");
    printf("What you cannot ask a run for twice without the seed:\n");
    if (config.enableRandom) {
        printf("  %s --duration %d --threads %d --seed %lld\n",
               argv[0], (int)config.durationSeconds, (int)config.threadCount,
               config.randomSeed);
    }
    else {
        printf("  (nothing was drawn: this run walked the rounds of scenarios)\n");
    }
    printf("\n");
    printf("Resource trend (this process):\n");
    PrintTrend("rss", trend);

    if (!serverSamples.empty()) {
        printf("Resource trend (server pid %d):\n", (int)config.serverPid);
        PrintTrend("rss", serverTrend);
    }

    printf("\n");
    if (trend.possibleMemoryLeak) {
        printf("Possible Memory Leak Detected\n");
        printf("  RSS grew %+lld KB (%+.1f%%) over %lld s, and grew in %d of %d windows,"
               " %lld KB of it after the half\n",
               trend.rssGrowthKB,
               100.0 * (Double)trend.rssGrowthKB / (Double)trend.start.rssKB,
               elapsedS, trend.increasingIntervals, trend.totalIntervals,
               trend.rssLateGrowthKB);
    }
    if (serverTrend.possibleMemoryLeak) {
        printf("Possible Memory Leak Detected (server pid %d)\n",
               (int)config.serverPid);
        printf("  RSS grew %+lld KB (%+.1f%%) over %lld s, and grew in %d of %d windows\n",
               serverTrend.rssGrowthKB,
               100.0 * (Double)serverTrend.rssGrowthKB /
                       (Double)serverTrend.start.rssKB,
               elapsedS, serverTrend.increasingIntervals, serverTrend.totalIntervals);
    }
    if (trend.possibleThreadLeak || serverTrend.possibleThreadLeak) {
        printf("Possible Thread Leak Detected\n");
    }
    if (trend.possibleSocketLeak || serverTrend.possibleSocketLeak) {
        printf("Possible Socket Leak Detected\n");
        printf("  sockets now held: %d, held when the run began: %d\n",
               (trend.possibleSocketLeak ? trend.end.socketCount
                                         : serverTrend.end.socketCount),
               (trend.possibleSocketLeak ? trend.start.socketCount
                                         : serverTrend.start.socketCount));
    }
    if (trend.possibleFdLeak || serverTrend.possibleFdLeak) {
        printf("Possible Descriptor Leak Detected\n");
    }
    if ((stats.componentCreate.load() - stats.componentRelease.load()) != 0) {
        printf("Components created and released do not match: %lld left\n",
               stats.componentCreate.load() - stats.componentRelease.load());
    }
    if ((stats.rpcObjectCreate.load() - stats.rpcObjectRelease.load()) != 0) {
        printf("RPC objects created and released do not match: %lld left\n",
               stats.rpcObjectCreate.load() - stats.rpcObjectRelease.load());
    }
    if ((stats.threadCreate.load() - stats.threadJoin.load()) != 0) {
        printf("Runtime threads made and joined do not match: %lld not joined\n",
               stats.threadCreate.load() - stats.threadJoin.load());
    }

    printf("\n");
    // Where in this particular sequence to look. Without it a failure is a
    // report and not a reproduction: the same seed gives the same draws again,
    // and this is the operation along them that was being done when the run
    // first went wrong.
    {
        const RandomFailure& failure = LastFailure();
        printf("Random reproduction:\n");
        if (!failure.recorded) {
            printf("  nothing failed that belonged to a drawn operation\n");
        }
        else {
            printf("  seed:             %lld\n", failure.seed);
            printf("  operation:        %lld (%s), worker %d\n",
                   failure.opNumber, failure.operation, (int)failure.workerIndex);
            printf("  what it was doing: %s\n", failure.detail);
            printf("  the %d operations before it:\n", kFailureHistoryLines);
            const char* line = failure.history;
            for (Integer printed = 0;
                    (nullptr != line) && (0 != line[0]) &&
                    (printed < kFailureHistoryLines);
                    printed++) {
                printf("    %s\n", line);
                const char* next = strchr(line, '\n');
                line = (nullptr == next) ? nullptr : next + 1;
            }
        }
    }

    printf("\n");
    printf("Possible memory leak:    %s\n", (trend.possibleMemoryLeak ||
            serverTrend.possibleMemoryLeak) ? "YES" : "NO");
    printf("Possible resource leak:  %s\n", (trend.possibleThreadLeak ||
            trend.possibleFdLeak || trend.possibleSocketLeak ||
            serverTrend.possibleThreadLeak || serverTrend.possibleFdLeak ||
            serverTrend.possibleSocketLeak) ? "YES" : "NO");

    printf("\n");
    printf("Result:             %s\n", failed ? "FAIL" : "PASS");
    printf("==============================================\n");
    fflush(stdout);

    return failed ? 1 : 0;
}
