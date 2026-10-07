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

#include <dirent.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

namespace como {
namespace stress {

// How much growth is called a leak. A soak test that ends two megabytes above
// where it started has not said much - that is what an allocator does when it
// settles - so the run has to have grown past a share of where it started as
// well, and it has to have grown in most of the windows it was sampled in.
static const Long    RSS_GROWTH_KB_MIN       = 2048;
static const Double  RSS_GROWTH_RATIO_MIN    = 0.05;
static const Double  INCREASING_RATIO_MIN    = 0.70;
static const Integer THREAD_GROWTH_MIN       = 4;
static const Integer FD_GROWTH_MIN           = 16;
// A channel holds fewer sockets than a run holds descriptors, so what counts
// as growth is smaller here: a handful of sockets left of every ten thousand
// calls is a hundred by the end of an hour, and none of the other numbers
// moves.
static const Integer SOCKET_GROWTH_MIN       = 8;
static const Long    FAULTS_PRINTED_MAX      = 20;

Long NowMilliseconds()
{
    struct timespec ts;
    // Durations, deadlines and the watchdog must not use wall-clock time.
    // CLOCK_REALTIME can jump when the host resumes or synchronizes its clock,
    // which makes every healthy worker look stuck at once. CLOCK_MONOTONIC is
    // unaffected by wall-clock adjustments.
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (Long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

void FormatLocalTime(
    /* [out] */ char* buffer,
    /* [in] */ size_t size)
{
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);

    struct tm local;
    localtime_r(&ts.tv_sec, &local);

    size_t used = strftime(buffer, size, "%Y-%m-%d %H:%M:%S", &local);
    if ((used > 0) && (used + 5 < size)) {
        snprintf(buffer + used, size - used, ".%03ld", ts.tv_nsec / 1000000);
    }
}

StressConfig::StressConfig()
    : durationSeconds(600)
    , maxIterations(0)
    , warmupSeconds(5)
    , reportIntervalSeconds(10)
    , threadCount(4)
    , serverPid(0)
    , connectTimeoutSeconds(30)
    , callTimeoutSeconds(30)
    , enableLocal(true)
    , enableRpc(true)
    , enableReflection(true)
    , enableCorelib(true)
    , enableConcurrency(true)
    , enableRichTypes(true)
    , enableRuntimeApi(true)
    , enableRandom(false)
    , verbose(false)
    , trimEachWindow(false)
    , concurrencyLevel(1)
    , randomSeed(0)
    , randomIntensity(1)
    , randomMaxObjects(24)
    , localhostAddr("tcp://127.0.0.1:9085")
    , serviceAddr("tcp://127.0.0.1:9082")
    , serviceManagerAddr("tcp://127.0.0.1:9088")
    , serviceName("rpcserviceZMQ")
    , faultLogPath("")
{}

StressStats::StressStats()
{
    Reset();
}

void StressStats::Reset()
{
    iterations.store(0);
    componentCreate.store(0);
    componentRelease.store(0);
    interfaceCalls.store(0);
    interfaceFailures.store(0);
    rpcCalls.store(0);
    rpcFailures.store(0);
    rpcObjectCreate.store(0);
    rpcObjectRelease.store(0);
    rpcServiceRecycle.store(0);
    reflectionCalls.store(0);
    reflectionFailures.store(0);
    reflectionParameters.store(0);
    reflectionNoType.store(0);
    reflectionRefused.store(0);
    corelibCalls.store(0);
    corelibFailures.store(0);
    corelibObjectCreate.store(0);
    corelibObjectRelease.store(0);
    runtimeCalls.store(0);
    runtimeFailures.store(0);
    runtimeUtilsRounds.store(0);
    threadCreate.store(0);
    threadJoin.store(0);
    concurrencyOps.store(0);
    failures.store(0);
    timeouts.store(0);
    randomOperations.store(0);
    randomSkipped.store(0);
    referenceErrors.store(0);
    stateErrors.store(0);
    bursts.store(0);
    peakLiveObjects.store(0);
    rpcProxyCreate.store(0);
    rpcProxyRelease.store(0);
    rpcParcelableCreate.store(0);
    rpcParcelableRelease.store(0);
    rpcLiveProxies.store(0);
    rpcPeakProxies.store(0);
    rpcConnections.store(0);
    rpcLiveConnections.store(0);
    rpcPeakConnections.store(0);
}

// What follows keeps the highest number it has seen next to the number that is
// there now: a leak on this side of a call is not a count that is wrong once,
// it is a count that keeps being higher than it was.
static void KeepTheHighest(
    /* [in] */ std::atomic<Long>& live,
    /* [in] */ std::atomic<Long>& peak)
{
    Long now = live.load();
    Long highest = peak.load();
    while (now > highest) {
        if (peak.compare_exchange_weak(highest, now)) {
            break;
        }
    }
}

void NoteConnectionMade(
    /* [in] */ StressStats& stats)
{
    stats.rpcConnections.fetch_add(1);
    stats.rpcLiveConnections.fetch_add(1);
    KeepTheHighest(stats.rpcLiveConnections, stats.rpcPeakConnections);
}

void NoteConnectionGone(
    /* [in] */ StressStats& stats)
{
    stats.rpcLiveConnections.fetch_sub(1);
}

void NoteProxyMade(
    /* [in] */ StressStats& stats)
{
    stats.rpcProxyCreate.fetch_add(1);
    stats.rpcLiveProxies.fetch_add(1);
    KeepTheHighest(stats.rpcLiveProxies, stats.rpcPeakProxies);
}

void NoteProxyGone(
    /* [in] */ StressStats& stats)
{
    stats.rpcProxyRelease.fetch_add(1);
    stats.rpcLiveProxies.fetch_sub(1);
}

ResourceSample::ResourceSample()
    : elapsedMs(0)
    , rssKB(0)
    , vmSizeKB(0)
    , heapKB(0)
    , threadCount(0)
    , fdCount(0)
    , socketCount(0)
    , heapFreeKB(0)
    , pssAnonKB(0)
    , pssFileKB(0)
    , pssShmemKB(0)
    , mapCount(0)
{}

ResourceTrend::ResourceTrend()
    : rssGrowthKB(0)
    , rssLateGrowthKB(0)
    , rssSlopeKBPerHour(0.0)
    , increasingIntervals(0)
    , totalIntervals(0)
    , possibleMemoryLeak(false)
    , possibleThreadLeak(false)
    , possibleFdLeak(false)
    , possibleSocketLeak(false)
    , pssAnonGrowthKB(0)
    , pssFileGrowthKB(0)
    , pssShmemGrowthKB(0)
    , unaccountedEndKB(0)
{}

FaultLog::FaultLog(
    /* [in] */ const std::string& path)
    : mPath(path)
    , mFile(nullptr)
    , mCount(0)
{}

FaultLog::~FaultLog()
{
    std::lock_guard<std::mutex> lock(mLock);
    if (nullptr != mFile) {
        fclose(mFile);
        mFile = nullptr;
    }
}

Boolean FaultLog::Open()
{
    if (mPath.empty()) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mLock);
    mFile = fopen(mPath.c_str(), "w");
    if (nullptr == mFile) {
        return false;
    }

    fprintf(mFile, "timestamp | thread | iteration | scenario | channel | "
                   "component | interface | method | input | expected | actual\n");
    fflush(mFile);
    return true;
}

void FaultLog::Record(
    /* [in] */ const char* scenario,
    /* [in] */ Long iteration,
    /* [in] */ const char* channel,
    /* [in] */ const char* component,
    /* [in] */ const char* interfaceName,
    /* [in] */ const char* method,
    /* [in] */ const std::string& inputSummary,
    /* [in] */ const std::string& expected,
    /* [in] */ const std::string& actual)
{
    char timestamp[32];
    FormatLocalTime(timestamp, sizeof(timestamp));

    Long count = mCount.fetch_add(1);

    // The first ones are printed as well, so that a run watched in a terminal
    // says what is going wrong without having to open the log. Later ones are
    // counted only: a fault that repeats every iteration for a day must not
    // scroll the counters away.
    if (count < FAULTS_PRINTED_MAX) {
        printf("[stress][FAULT] %s | tid=%lu | iter=%lld | %s | %s | %s.%s | "
               "expected=%s actual=%s\n",
               timestamp, (unsigned long)pthread_self(), iteration, scenario,
               channel, component, method, expected.c_str(), actual.c_str());
        fflush(stdout);
    }
    else if (count == FAULTS_PRINTED_MAX) {
        printf("[stress][FAULT] ... further faults are written to %s only\n",
               mPath.c_str());
        fflush(stdout);
    }

    {
        std::lock_guard<std::mutex> lock(mLock);
        if (nullptr != mFile) {
            fprintf(mFile, "%s | tid=%lu | iter=%lld | %s | %s | %s | %s | %s | "
                           "%s | %s | %s\n",
                    timestamp, (unsigned long)pthread_self(), iteration, scenario,
                    channel, component, interfaceName, method,
                    inputSummary.c_str(), expected.c_str(), actual.c_str());
            fflush(mFile);
        }
    }
}

Long FaultLog::Count() const
{
    return mCount.load();
}

const std::string& FaultLog::Path() const
{
    return mPath;
}

static Long ReadStatusKB(
    /* [in] */ const char* path,
    /* [in] */ const char* key)
{
    FILE* file = fopen(path, "r");
    if (nullptr == file) {
        return 0;
    }

    char line[256];
    Long value = 0;
    while (nullptr != fgets(line, sizeof(line), file)) {
        if (0 == strncmp(line, key, strlen(key))) {
            // Long is a 64 bit type of its own, and it is not long: printing
            // it as one reads half of it on a platform where long is 32 bit.
            if (1 == sscanf(line + strlen(key), "%lld", &value)) {
                break;
            }
        }
    }

    fclose(file);
    return value;
}

/**
 * The three kinds of mapping a process holds, read out of /proc/<pid>/
 * smaps_rollup. It is one read of one file rather than a walk of one entry per
 * mapping, and it is the whole of what a sampling run can afford every window.
 *
 * Pss_Anon / Pss_File / Pss_Shmem are the lines asked for rather than
 * Anonymous: / File: because these three add up: a share already has counted
 * out the parts other processes hold, so a file mapped three times is reckoned
 * once and not three times, and memory shared with nobody is its own whole
 * share either way. A kernel that keeps no rollup at all answers nothing here,
 * and every one of the three stays zero - which is honest, and is not a claim
 * that none of that kind of memory is held.
 */
static void ReadSmapsRollup(
    /* [in] */ Integer pid,
    /* [out] */ Long& anonKB,
    /* [out] */ Long& fileKB,
    /* [out] */ Long& shmemKB)
{
    anonKB = 0;
    fileKB = 0;
    shmemKB = 0;

    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/smaps_rollup", (int)pid);

    FILE* file = fopen(path, "r");
    if (nullptr == file) {
        return;
    }

    char line[512];
    while (nullptr != fgets(line, sizeof(line), file)) {
        Long value = 0;
        if (0 == strncmp(line, "Pss_Anon:", 9)) {
            if (1 == sscanf(line + 9, "%lld", &value)) {
                anonKB = value;
            }
        }
        else if (0 == strncmp(line, "Pss_File:", 9)) {
            if (1 == sscanf(line + 9, "%lld", &value)) {
                fileKB = value;
            }
        }
        else if (0 == strncmp(line, "Pss_Shmem:", 10)) {
            if (1 == sscanf(line + 10, "%lld", &value)) {
                shmemKB = value;
            }
        }
    }

    fclose(file);
}

/**
 * How many mappings a process is holding, which is a line of /proc/<pid>/maps
 * each. Nothing else counted here says it: a mapping nobody let go of may be
 * too small to move the sizes at all, and what it costs the process first shows
 * up in the tables the kernel keeps for it.
 */
static Integer ReadMapCount(
    /* [in] */ Integer pid)
{
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/maps", (int)pid);

    FILE* file = fopen(path, "r");
    if (nullptr == file) {
        return 0;
    }

    Integer count = 0;
    char line[1024];
    while (nullptr != fgets(line, sizeof(line), file)) {
        count++;
    }

    fclose(file);
    return count;
}

static Integer CountDirEntries(
    /* [in] */ const char* path,
    /* [in] */ Boolean subtractOwnFd)
{
    DIR* dir = opendir(path);
    if (nullptr == dir) {
        return 0;
    }

    Integer count = 0;
    struct dirent* entry;
    while (nullptr != (entry = readdir(dir))) {
        if ('.' == entry->d_name[0] &&
                ('\0' == entry->d_name[1] ||
                 ('.' == entry->d_name[1] && '\0' == entry->d_name[2]))) {
            continue;
        }
        count++;
    }
    closedir(dir);

    // opendir() holds a descriptor of its own, and that one is in the count.
    if (subtractOwnFd && (count > 0)) {
        count--;
    }
    return count;
}

/**
 * How many of one process' descriptors answer "socket:[inode]" when they are
 * asked what they are. Nothing in /proc keeps a count of them, and there is no
 * socket interface above them either - the next thing down would be to parse
 * /proc/net/tcp by inode, which says which socket belongs to whom and not how
 * many there are - so they are counted the way they are named.
 *
 * It is asked of another process as readily as of this one, which is the point:
 * the sockets of an RPC run are mostly the server's, and what happens to them
 * over an hour is what the client cannot see for itself.
 */
static Integer CountSocketEntries(
    /* [in] */ Integer pid)
{
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/fd", (int)pid);

    DIR* dir = opendir(path);
    if (nullptr == dir) {
        return 0;
    }

    Integer count = 0;
    struct dirent* entry;
    char link[128];
    char target[256];
    while (nullptr != (entry = readdir(dir))) {
        if ('.' == entry->d_name[0]) {
            continue;
        }

        snprintf(link, sizeof(link), "/proc/%d/fd/%s", (int)pid, entry->d_name);
        ssize_t length = readlink(link, target, sizeof(target) - 1);
        if (length <= 0) {
            // Some descriptors answer nothing to readlink - they are gone
            // between the directory being read and this, which is what a
            // process that hands descriptors back looks like.
            continue;
        }
        target[length] = '\0';

        if (0 == strncmp(target, "socket:[", 8)) {
            count++;
        }
    }
    closedir(dir);

    return count;
}

/**
 * What the allocator is holding that nobody asked for any more: the bytes it
 * takes back when something is freed and sits on until it is asked for again.
 * Nothing in /proc says this, so it comes from the allocator itself.
 */
static Long ReadHeapFreeKB()
{
#if defined(__GLIBC__)
#if defined(__GLIBC_PREREQ)
#if __GLIBC_PREREQ(2, 33)
    struct mallinfo2 info = mallinfo2();
    return (Long)info.fordblks / 1024;
#else
    struct mallinfo info = mallinfo();
    return (Long)((unsigned long)info.fordblks) / 1024;
#endif
#else
    struct mallinfo info = mallinfo();
    return (Long)((unsigned long)info.fordblks) / 1024;
#endif
#else
    return 0;
#endif
}

static Long ReadHeapKB()
{
#if defined(__GLIBC__)
#if defined(__GLIBC_PREREQ)
#if __GLIBC_PREREQ(2, 33)
    struct mallinfo2 info = mallinfo2();
    return (Long)info.uordblks / 1024;
#else
    struct mallinfo info = mallinfo();
    return (Long)((unsigned long)info.uordblks) / 1024;
#endif
#else
    struct mallinfo info = mallinfo();
    return (Long)((unsigned long)info.uordblks) / 1024;
#endif
#else
    return 0;
#endif
}

Boolean ReadProcessResources(
    /* [in] */ Integer pid,
    /* [out] */ ResourceSample& sample)
{
    sample = ResourceSample();

    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/status", (int)pid);
    sample.rssKB = ReadStatusKB(path, "VmRSS:");
    sample.vmSizeKB = ReadStatusKB(path, "VmSize:");
    if ((0 == sample.rssKB) && (0 == sample.vmSizeKB)) {
        return false;
    }

    snprintf(path, sizeof(path), "/proc/%d/task", (int)pid);
    sample.threadCount = CountDirEntries(path, false);

    snprintf(path, sizeof(path), "/proc/%d/fd", (int)pid);
    sample.fdCount = CountDirEntries(path, true);

    sample.socketCount = CountSocketEntries(pid);

    ReadSmapsRollup(pid, sample.pssAnonKB, sample.pssFileKB, sample.pssShmemKB);
    sample.mapCount = ReadMapCount(pid);

    // What the allocator has handed out, and what it is holding in reserve, is
    // only knowable for this process.
    sample.heapKB = ((Integer)getpid() == pid) ? ReadHeapKB() : 0;
    sample.heapFreeKB = ((Integer)getpid() == pid) ? ReadHeapFreeKB() : 0;

    return true;
}

/**
 * Which of the services this run was given one call goes to.
 *
 * A draw of its own is what every caller of this does not have - the callers
 * answer to different clocks, some are asked once an iteration and some twenty
 * times within one - so what is spread over the services is the number the
 * caller hands in, spread by a mixing step rather than by taking the remainder
 * of it: a caller counting up by one would otherwise take the services in turn,
 * which is a round and not a choice, and several workers counting together
 * would all be asking the same one at the same moment.
 */
std::string ServiceNameFor(
    /* [in] */ const StressConfig& config,
    /* [in] */ Long pick)
{
    if (config.serviceNames.empty()) {
        return config.serviceName;
    }

    unsigned long long mixed = (unsigned long long)pick;
    mixed ^= mixed >> 33;
    mixed *= 0xff51afd7ed558ccdULL;
    mixed ^= mixed >> 33;
    mixed *= 0xc4ceb9fe1a85ec53ULL;
    mixed ^= mixed >> 33;

    size_t which = (size_t)(mixed % (unsigned long long)config.serviceNames.size());
    return config.serviceNames[which];
}

ResourceTrend AnalyzeTrend(
    /* [in] */ const std::vector<ResourceSample>& samples)
{
    ResourceTrend trend;
    if (samples.empty()) {
        return trend;
    }

    trend.start = samples.front();
    trend.end = samples.back();
    trend.peak = samples.front();

    for (size_t i = 0;  i < samples.size();  i++) {
        if (samples[i].rssKB > trend.peak.rssKB) {
            trend.peak.rssKB = samples[i].rssKB;
        }
        if (samples[i].vmSizeKB > trend.peak.vmSizeKB) {
            trend.peak.vmSizeKB = samples[i].vmSizeKB;
        }
        if (samples[i].heapKB > trend.peak.heapKB) {
            trend.peak.heapKB = samples[i].heapKB;
        }
        if (samples[i].threadCount > trend.peak.threadCount) {
            trend.peak.threadCount = samples[i].threadCount;
        }
        if (samples[i].fdCount > trend.peak.fdCount) {
            trend.peak.fdCount = samples[i].fdCount;
        }
        if (samples[i].socketCount > trend.peak.socketCount) {
            trend.peak.socketCount = samples[i].socketCount;
        }
        if (samples[i].mapCount > trend.peak.mapCount) {
            trend.peak.mapCount = samples[i].mapCount;
        }
    }

    trend.rssGrowthKB = trend.end.rssKB - trend.start.rssKB;

    trend.pssAnonGrowthKB = trend.end.pssAnonKB - trend.start.pssAnonKB;
    trend.pssFileGrowthKB = trend.end.pssFileKB - trend.start.pssFileKB;
    trend.pssShmemGrowthKB = trend.end.pssShmemKB - trend.start.pssShmemKB;

    /**
     * How much of what the process occupies the three of them account for at
     * the end, which is the number that says whether their not having grown can
     * be read as anything: a kernel keeping no rollup answers nothing at all
     * for all three, and "it did not grow in any of them" is then silence and
     * not evidence. Where they do answer, what is left over is not a
     * discrepancy to be explained either - a page may be resident and reckoned
     * to nobody yet because nothing has touched it - it is just what tells the
     * two readings apart.
     */
    Long accounted = trend.end.pssAnonKB + trend.end.pssFileKB +
            trend.end.pssShmemKB;
    trend.unaccountedEndKB = (0 == accounted) ? 0 : (trend.end.rssKB - accounted);

    // Least squares over the samples: how much an hour of this run costs. The
    // samples are the ones taken after the warm up, which is where the runtime
    // builds its thread pools and fills its caches.
    size_t count = samples.size();
    if (count >= 2) {
        Double sumX = 0.0;
        Double sumY = 0.0;
        Double sumXY = 0.0;
        Double sumXX = 0.0;
        for (size_t i = 0;  i < count;  i++) {
            Double x = (Double)samples[i].elapsedMs / 1000.0;   // seconds
            Double y = (Double)samples[i].rssKB;
            sumX += x;
            sumY += y;
            sumXY += x * y;
            sumXX += x * x;
        }

        Double denominator = (Double)count * sumXX - sumX * sumX;
        if (denominator > 0.0) {
            Double slopeKBPerSecond =
                    ((Double)count * sumXY - sumX * sumY) / denominator;
            trend.rssSlopeKBPerHour = slopeKBPerSecond * 3600.0;
        }

        for (size_t i = 1;  i < count;  i++) {
            if (samples[i].rssKB > samples[i - 1].rssKB) {
                trend.increasingIntervals++;
            }
        }
        trend.totalIntervals = (Integer)(count - 1);
    }

    /**
     * What the run grew by after it was halfway through. This is what tells a
     * leak from a cache: the metadata of a component the run was the first to
     * ask about is built once and then sits there, so a run that spends its
     * first minutes walking libcore pays for it then and is flat afterwards -
     * it grew in most of its windows, and it is not a leak.
     */
    if (count >= 2) {
        trend.rssLateGrowthKB = trend.end.rssKB - samples[count / 2].rssKB;
    }

    Double startRss = (Double)((trend.start.rssKB > 0) ? trend.start.rssKB : 1);
    Boolean grewEnough = (trend.rssGrowthKB > RSS_GROWTH_KB_MIN) &&
            (((Double)trend.rssGrowthKB / startRss) > RSS_GROWTH_RATIO_MIN);
    Boolean mostlyIncreasing = (trend.totalIntervals > 0) &&
            (((Double)trend.increasingIntervals / (Double)trend.totalIntervals)
                    >= INCREASING_RATIO_MIN);
    // A run that is still growing spends at least a quarter of what it grew by
    // in its second half; one that has settled spends nearly nothing there.
    Boolean stillGrowing = (trend.rssGrowthKB > 0) &&
            (trend.rssLateGrowthKB * 4 >= trend.rssGrowthKB);

#ifdef __SANITIZE_ADDRESS__
    /**
     * Not asked under the address sanitizer. What it holds back - the
     * quarantine of memory that was let go of, and the red zones around every
     * piece it hands out - grows with everything a run does and is not memory
     * the process has lost: a run of ten minutes grew a gigabyte here while
     * the sanitizer's own count of what was lost did not move. What it says
     * about memory is in its own report, and that is the number to read.
     */
    (void)grewEnough;
    trend.possibleMemoryLeak = false;
#else
    trend.possibleMemoryLeak =
            (grewEnough && mostlyIncreasing && stillGrowing) ? true : false;
#endif

    /**
     * Threads and descriptors are asked about the way memory is, and for the
     * same reason: what a process holds is not what it has lost. A service
     * that is being called by eight threads at once holds the sockets of the
     * calls that are in flight, and it lets go of them when they are
     * answered; its count at the end of a run is then twenty higher than at
     * the beginning while nothing has been lost, and a run judged on those
     * two numbers alone says "leak" about a working set.
     *
     * So the growth has to have been going on the whole way through, which is
     * what memory is asked: something that keeps being held keeps going up,
     * and something that comes back down when the callers stop does not.
     */
    Integer fdIncreasing = 0;
    Integer threadIncreasing = 0;
    Integer socketIncreasing = 0;
    for (size_t i = 1;  i < count;  i++) {
        if (samples[i].fdCount > samples[i - 1].fdCount) {
            fdIncreasing++;
        }
        if (samples[i].threadCount > samples[i - 1].threadCount) {
            threadIncreasing++;
        }
        if (samples[i].socketCount > samples[i - 1].socketCount) {
            socketIncreasing++;
        }
    }

    Integer intervals = (Integer)(count > 0 ? count - 1 : 0);
    Boolean fdMostlyIncreasing = (intervals > 0) &&
            (((Double)fdIncreasing / (Double)intervals) >= INCREASING_RATIO_MIN);
    Boolean threadMostlyIncreasing = (intervals > 0) &&
            (((Double)threadIncreasing / (Double)intervals) >= INCREASING_RATIO_MIN);
    Boolean socketMostlyIncreasing = (intervals > 0) &&
            (((Double)socketIncreasing / (Double)intervals) >= INCREASING_RATIO_MIN);

    trend.possibleThreadLeak =
            (((trend.end.threadCount - trend.start.threadCount) > THREAD_GROWTH_MIN)
                    && threadMostlyIncreasing) ? true : false;
    trend.possibleFdLeak =
            (((trend.end.fdCount - trend.start.fdCount) > FD_GROWTH_MIN)
                    && fdMostlyIncreasing) ? true : false;
    trend.possibleSocketLeak =
            (((trend.end.socketCount - trend.start.socketCount) > SOCKET_GROWTH_MIN)
                    && socketMostlyIncreasing) ? true : false;

    return trend;
}

} // namespace stress
} // namespace como
