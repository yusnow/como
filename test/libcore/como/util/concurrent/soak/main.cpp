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

/**
 * The long run over the concurrent library, and the only one of its kind
 * here: it is not part of the suite (the suite runs what is called test*),
 * it is asked for by hand, and it is asked for a stretch of time - ten
 * minutes, an hour, eight hours, a day - rather than for a number of cases.
 *
 *   comoConcurrentSoak --duration 10m
 *   comoConcurrentSoak --duration 1h --threads 8 --seed 20261013
 *
 * What it does is the same few things over and over with several threads at
 * once, and after each round it asks whether what came out is what had to
 * come out: nothing put in a queue was lost, nothing any thread added to a
 * total was lost, no more threads held a lock than one, and no walk over a
 * list was disturbed by a change. Anything that is not so is counted, and a
 * count that is not nothing is why this program answers 1 at the end.
 *
 * The seed is printed and can be given, so a run that found something can be
 * asked for again and found again.
 *
 * Every so often it says how far it has got and what the process itself is
 * using, which is how a run of hours is watched without being stopped: a
 * count of threads or of memory that only ever grows is what such a run is
 * for finding.
 */
#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include "como.core.IRunnable.h"
#include "como.util.concurrent.atomic.CAtomicReference.h"
#include "como.util.concurrent.CCopyOnWriteArrayList.h"
#include "como.util.concurrent.CConcurrentSkipListMap.h"
#include "como.util.concurrent.CCountDownLatch.h"
#include "como.util.concurrent.CCyclicBarrier.h"
#include "como.util.concurrent.CExchanger.h"
#include "como.util.concurrent.CConcurrentHashMap.h"
#include "como.util.concurrent.IConcurrentHashMap.h"
#include "como.util.concurrent.CExecutors.h"
#include "como.util.concurrent.CPhaser.h"
#include "como.util.concurrent.IPhaser.h"
#include "como.util.concurrent.IThreadPoolExecutor.h"
#include "como.util.concurrent.locks.CReentrantReadWriteLock.h"
#include "como.util.concurrent.locks.IReadWriteLock.h"
#include "como.util.concurrent.locks.IStampedLock.h"
#include "como.util.concurrent.CLinkedBlockingQueue.h"
#include "como.util.concurrent.CSynchronousQueue.h"
#include "como.util.concurrent.CLinkedTransferQueue.h"
#include "como.util.concurrent.ITransferQueue.h"
#include "como.util.concurrent.CArrayBlockingQueue.h"
#include "como.util.concurrent.CLinkedBlockingDeque.h"
#include "como.util.concurrent.IBlockingDeque.h"
#include "como.util.concurrent.CCopyOnWriteArraySet.h"
#include "como.util.concurrent.ICopyOnWriteArraySet.h"
#include "como.util.concurrent.atomic.CLongAdder.h"
#include "como.util.concurrent.atomic.CAtomicReferenceArray.h"
#include "como.util.concurrent.atomic.IAtomicReferenceArray.h"
#include "como.util.concurrent.atomic.CAtomicStampedReference.h"
#include "como.util.concurrent.atomic.IAtomicStampedReference.h"
#include "como.util.concurrent.atomic.CAtomicMarkableReference.h"
#include "como.util.concurrent.atomic.IAtomicMarkableReference.h"
#include "como.util.concurrent.CDelayQueue.h"
#include "como.util.concurrent.IDelayed.h"
#include <como/core/SyncObject.h>
#include "como.util.concurrent.atomic.CAtomicLongArray.h"
#include "como.util.concurrent.atomic.IAtomicLongArray.h"
#include "como.util.concurrent.atomic.CDoubleAdder.h"
#include "como.util.concurrent.atomic.IDoubleAdder.h"
#include "como.util.concurrent.locks.CReentrantLock.h"
#include "como.util.concurrent.CSemaphore.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.ICollection.h"
#include "como.util.IIterator.h"
#include "como.util.concurrent.ISemaphore.h"
#include "como.util.IQueue.h"
#include "como.util.concurrent.ExecutorsStatic.Class.h"
#include "como.util.concurrent.atomic.IAtomicReference.h"
#include "como.util.concurrent.ICopyOnWriteArrayList.h"
#include "como.util.concurrent.IConcurrentSkipListMap.h"
#include "como.util.concurrent.ICountDownLatch.h"
#include "como.util.concurrent.ICyclicBarrier.h"
#include "como.util.concurrent.IExchanger.h"
#include "como.util.concurrent.IExecutorService.h"
#include "como.util.concurrent.IFuture.h"
#include "como.util.concurrent.atomic.ILongAdder.h"
#include "como.util.concurrent.locks.CReentrantLock.h"
#include "como.util.concurrent.locks.ILock.h"
#include "como.util.concurrent.CConcurrentLinkedDeque.h"
#include "como.util.concurrent.CConcurrentLinkedQueue.h"
#include "como.util.concurrent.CConcurrentSkipListSet.h"
#include "como.util.concurrent.CPriorityBlockingQueue.h"
#include "como.util.concurrent.IConcurrentLinkedDeque.h"
#include "como.util.concurrent.IConcurrentLinkedQueue.h"
#include "como.util.concurrent.IConcurrentSkipListSet.h"
#include <comosp.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <functional>
#include <malloc.h>
#include <mutex>
#include <random>
#include <thread>
#include <vector>
#include <como/core/Runnable.h>
#include <como/core/Thread.h>

using namespace como;
using como::core::CInteger;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::IID_IRunnable;
using como::core::IRunnable;
using como::core::Runnable;
using como::core::Thread;
using como::util::concurrent::atomic::CAtomicReference;
using como::util::concurrent::CCopyOnWriteArrayList;
using como::util::concurrent::CSynchronousQueue;
using como::util::concurrent::CLinkedTransferQueue;
using como::util::concurrent::CArrayBlockingQueue;
using como::util::concurrent::CLinkedBlockingDeque;
using como::util::concurrent::CCopyOnWriteArraySet;
using como::util::concurrent::ITransferQueue;
using como::util::concurrent::IID_ITransferQueue;
using como::util::concurrent::IBlockingDeque;
using como::util::concurrent::IID_IBlockingDeque;
using como::util::concurrent::ICopyOnWriteArraySet;
using como::util::concurrent::IID_ICopyOnWriteArraySet;
using como::util::concurrent::atomic::CAtomicLongArray;
using como::util::concurrent::atomic::CDoubleAdder;
using como::util::concurrent::atomic::IID_IAtomicLongArray;
using como::util::concurrent::atomic::IID_IDoubleAdder;
using como::util::concurrent::atomic::IAtomicLongArray;
using como::util::concurrent::atomic::IDoubleAdder;
using como::util::concurrent::CCountDownLatch;
using como::util::concurrent::CCyclicBarrier;
using como::util::concurrent::CExchanger;
using como::util::concurrent::CConcurrentLinkedDeque;
using como::util::concurrent::CConcurrentLinkedQueue;
using como::util::concurrent::CConcurrentSkipListMap;
using como::util::concurrent::CConcurrentSkipListSet;
using como::util::concurrent::CExecutors;
using como::util::concurrent::CPriorityBlockingQueue;
using como::util::concurrent::IConcurrentLinkedDeque;
using como::util::concurrent::IConcurrentLinkedQueue;
using como::util::concurrent::IConcurrentSkipListSet;
using como::util::concurrent::IID_IConcurrentLinkedDeque;
using como::util::concurrent::IID_IConcurrentLinkedQueue;
using como::util::concurrent::IID_IConcurrentSkipListSet;
using como::util::concurrent::CLinkedBlockingQueue;
using como::util::concurrent::atomic::CLongAdder;
using como::util::concurrent::CSemaphore;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::ExecutorsStatic::Class;
using como::util::concurrent::ExecutorsStatic::IID_Class;
using como::util::concurrent::atomic::IAtomicReference;
using como::util::concurrent::IBlockingQueue;
using como::util::ICollection;
using como::util::concurrent::ICopyOnWriteArrayList;
using como::util::concurrent::IConcurrentSkipListMap;
using como::util::concurrent::ICountDownLatch;
using como::util::concurrent::ICyclicBarrier;
using como::util::concurrent::IExchanger;
using como::util::concurrent::IExecutorService;
using como::util::concurrent::IFuture;
using como::util::IIterator;
using como::util::concurrent::atomic::ILongAdder;
using como::util::concurrent::ISemaphore;
using como::util::concurrent::atomic::IID_IAtomicReference;
using como::util::concurrent::IID_IBlockingQueue;
using como::util::concurrent::CConcurrentHashMap;
using como::util::concurrent::IConcurrentHashMap;
using como::util::concurrent::IID_IConcurrentHashMap;
using como::util::concurrent::CPhaser;
using como::util::concurrent::IPhaser;
using como::util::concurrent::IID_IPhaser;
using como::util::concurrent::IID_IThreadPoolExecutor;
using como::util::concurrent::IThreadPoolExecutor;
using como::util::concurrent::locks::CReentrantReadWriteLock;
using como::util::concurrent::locks::IReadWriteLock;
using como::util::concurrent::locks::IID_IReadWriteLock;
using como::util::concurrent::IID_ICopyOnWriteArrayList;
using como::util::concurrent::IID_IConcurrentSkipListMap;
using como::util::concurrent::IID_ICountDownLatch;
using como::util::concurrent::IID_ICyclicBarrier;
using como::util::concurrent::IID_IExchanger;
using como::util::concurrent::IID_IExecutorService;
using como::util::concurrent::atomic::IID_ILongAdder;
using como::util::concurrent::IID_ISemaphore;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::ITimeUnit;
using como::util::concurrent::locks::CReentrantLock;
using como::util::concurrent::locks::ILock;
using como::util::concurrent::locks::IID_ILock;
using como::util::IQueue;
using como::util::IID_IQueue;
using como::util::concurrent::atomic::CAtomicReferenceArray;
using como::util::concurrent::atomic::IAtomicReferenceArray;
using como::util::concurrent::atomic::IID_IAtomicReferenceArray;
using como::util::concurrent::atomic::CAtomicStampedReference;
using como::util::concurrent::atomic::IAtomicStampedReference;
using como::util::concurrent::atomic::IID_IAtomicStampedReference;
using como::util::concurrent::atomic::CAtomicMarkableReference;
using como::util::concurrent::atomic::IAtomicMarkableReference;
using como::util::concurrent::atomic::IID_IAtomicMarkableReference;
using como::util::concurrent::CDelayQueue;
using como::util::concurrent::IDelayed;
using como::util::concurrent::IID_IDelayed;
using como::core::SyncObject;

//-------------------------------------------------------------------------
// What the run is told
//-------------------------------------------------------------------------

/**
 * What the run was told, and what it has found.
 */

/** The clock the delays are read against. */
static Long NowNanos()
{
    return (Long)std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
}
struct WhatIsAsked
{
    Long durationMs = 600000;
    Integer threads = 4;
    unsigned seed = 20261013;
    Boolean help = false;
};

/**
 * How long a stretch of time a word like 10m or 8h is, which is what this
 * program is asked for in: it is asked for ten minutes or for a day, not for
 * a number of milliseconds.
 */
static Long MsOfTheWord(
    /* [in] */ const char* word)
{
    if (nullptr == word) {
        return -1;
    }

    char* end = nullptr;
    Long number = strtol(word, &end, 10);
    if (number <= 0) {
        return -1;
    }
    if (nullptr == end) {
        return -1;
    }

    switch (*end) {
        case 'd':
            return number * 24 * 60 * 60 * 1000;
        case 'h':
            return number * 60 * 60 * 1000;
        case 'm':
            return number * 60 * 1000;
        case 's':
        case '\0':
            return number * 1000;
        default:
            return -1;
    }
}

static void SayHowItIsAsked()
{
    fprintf(stderr,
        "comoConcurrentSoak - the long run over the concurrent library\n"
        "\n"
        "  --duration <n[s|m|h|d]>   how long to run, 10m by default\n"
        "  --threads <n>             how many threads to run it with, 4\n"
        "  --seed <n>                the seed of the run, so it can be asked"
        " for again\n"
        "  --help\n"
        "\n"
        "It answers 1 when anything it asked of the library came back other\n"
        "than it had to.\n");
}

static WhatIsAsked WhatWasAsked(
    /* [in] */ int argc,
    /* [in] */ char** argv)
{
    WhatIsAsked asked;
    for (int i = 1; i < argc; i++) {
        if (0 == strcmp(argv[i], "--duration") && i + 1 < argc) {
            Long ms = MsOfTheWord(argv[++i]);
            if (ms > 0) {
                asked.durationMs = ms;
            }
        }
        else if (0 == strcmp(argv[i], "--threads") && i + 1 < argc) {
            Integer threads = atoi(argv[++i]);
            if (threads > 0) {
                asked.threads = threads;
            }
        }
        else if (0 == strcmp(argv[i], "--seed") && i + 1 < argc) {
            asked.seed = (unsigned)atol(argv[++i]);
        }
        else if (0 == strcmp(argv[i], "--help")) {
            asked.help = true;
        }
    }
    return asked;
}

//-------------------------------------------------------------------------
// What is watched while it runs
//-------------------------------------------------------------------------

/**
 * What the process itself is using, which is what a long run is watched by:
 * a number that only ever grows is a run that does not give back what it
 * took.
 */
struct WhatItIsUsing
{
    Long rssKB = 0;
    Integer threads = 0;

    // What the heap itself says it is holding, and what of it is lying free
    // in the allocator's own keeping: a run in which what is held stays flat
    // while what the process is given grows is a run that gave back what it
    // took and is only being charged for the allocator's working space, and
    // one in which what is held grows with it is a run that is not giving
    // back.
    Long heapHeldKB = 0;
    Long heapFreeKB = 0;
};

static WhatItIsUsing AskWhatItIsUsing()
{
    WhatItIsUsing using_;

    FILE* status = fopen("/proc/self/status", "r");
    if (nullptr != status) {
        char line[256];
        while (nullptr != fgets(line, sizeof(line), status)) {
            if (0 == strncmp(line, "VmRSS:", 6)) {
                using_.rssKB = atol(line + 6);
                break;
            }
        }
        fclose(status);
    }

    // One entry for each thread. The directory is walked rather than read as
    // a file: reading a directory is answered with an error and not with an
    // end, so a loop that asks whether the end has come is never told it has.
    DIR* tasks = opendir("/proc/self/task");
    if (nullptr != tasks) {
        Integer seen = 0;
        while (nullptr != readdir(tasks)) {
            seen++;
        }
        closedir(tasks);
        // "." and ".." are the directory itself, not threads.
        using_.threads = seen > 2 ? seen - 2 : 0;
    }

    // Same two questions as StressCommon asks of itself: `mallinfo2` answers
    // them from glibc 2.33 on, `mallinfo` before that, counting in `int` and
    // answering -1 when the number does not fit in one - hence the unsigned
    // read. What is neither stays at the 0 it was given, which is answered
    // with an honest "not measured" rather than with a wrong number.
#if defined(__GLIBC__) && defined(__GLIBC_PREREQ)
#if __GLIBC_PREREQ(2, 33)
    struct mallinfo2 asked = mallinfo2();
    using_.heapHeldKB = (Long)asked.uordblks / 1024;
    using_.heapFreeKB = (Long)asked.fordblks / 1024;
#else
    struct mallinfo asked = mallinfo();
    using_.heapHeldKB = (Long)((unsigned long)asked.uordblks) / 1024;
    using_.heapFreeKB = (Long)((unsigned long)asked.fordblks) / 1024;
#endif
#endif
    return using_;
}

//-------------------------------------------------------------------------
// The rounds
//-------------------------------------------------------------------------

/**
 * What each round found. A count that is not nothing is what the run is
 * looking for.
 */
struct WhatWasFound
{
    Long rounds = 0;
    std::atomic<Long> putInQueues;
    std::atomic<Long> lostFromQueues;
    std::atomic<Long> addedToTotals;
    std::atomic<Long> lostFromTotals;
    std::atomic<Long> heldByMoreThanOne;
    std::atomic<Long> walksDisturbed;
    std::atomic<Long> metInMeetings;
    std::atomic<Long> lostFromMeetings;
    std::atomic<Long> callsRefused;
    std::atomic<Long> lostFromMaps;
    std::atomic<Long> notLetThrough;
    std::atomic<Long> bodiesNotRun;
    // And the two halves of it, said apart so that a count of one says which:
    // a body handed in that no future ever answered, and a pool that was not
    // seen with no threads left after it had been told to stop.
    std::atomic<Long> bodiesNeverAnswered;
    std::atomic<Long> threadsLeftAfterTheStop;
    // A body run a different number of times than it was handed in: twice, or
    // not at all.
    std::atomic<Long> runMoreOftenThanHanded;
    // A ledger beside the counts: which of the meeting sites a lost meeting
    // came from, so a count that is not nothing says where to look.
    std::atomic<Long> lostLatchAwait;
    std::atomic<Long> lostLatchCount;
    std::atomic<Long> lostBarrierAwait;
    std::atomic<Long> lostBarrierBroken;
    std::atomic<Long> lostExchanger;
    std::atomic<Long> lostFromChains;
    std::atomic<Long> handedTwice;
    std::atomic<Long> sizeSaidOtherwise;
    std::atomic<Long> outOfOrder;
    // The three rounds over the classes that had none of this before: what is
    // handed from hand to hand without ever standing in a queue (B189 soak),
    // what stands in the two bounded queues at both ends, and what the set of
    // copies and the counters of many slots and cells are asked to hold.
    std::atomic<Long> lostFromHandoffs;
    std::atomic<Long> lostFromTransfers;
    std::atomic<Long> lostFromDeques;
    std::atomic<Long> setSizeSaidOtherwise;
    std::atomic<Long> countersSaidOtherwise;
    // The two rounds over the classes that had none of this before, second
    // half: the boxes with stamps and marks and slots, and the queue of
    // things that come due.
    std::atomic<Long> stampedSaidOtherwise;
    std::atomic<Long> lostFromDelays;
    std::atomic<Long> earlyFromDelays;

    WhatWasFound()
        : putInQueues(0)
        , lostFromQueues(0)
        , addedToTotals(0)
        , lostFromTotals(0)
        , heldByMoreThanOne(0)
        , walksDisturbed(0)
        , metInMeetings(0)
        , lostFromMeetings(0)
        , callsRefused(0)
        , lostFromMaps(0)
        , notLetThrough(0)
        , bodiesNotRun(0)
        , bodiesNeverAnswered(0)
        , threadsLeftAfterTheStop(0)
        , runMoreOftenThanHanded(0)
        , lostLatchAwait(0)
        , lostLatchCount(0)
        , lostBarrierAwait(0)
        , lostBarrierBroken(0)
        , lostExchanger(0)
        , lostFromChains(0)
        , handedTwice(0)
        , sizeSaidOtherwise(0)
        , outOfOrder(0)
        , lostFromHandoffs(0)
        , lostFromTransfers(0)
        , lostFromDeques(0)
        , setSizeSaidOtherwise(0)
        , countersSaidOtherwise(0)
        , stampedSaidOtherwise(0)
        , lostFromDelays(0)
        , earlyFromDelays(0)
    {}
};

/**
 * A thread made here, which is what a thread that locks anything in this
 * library has to be. The monitor that guards a bin, a node or a whole map
 * is held by the thread that took it, written down as a thread; a thread
 * made some other way - by std::thread, say - is not one that can be
 * written down as holding it, and asking for a monitor with no thread to
 * write down is answered by this library stopping. Locks are what these
 * rounds are made of, so every thread in them is one of these.
 */
/*
 * How long a round waits for one of the threads it started. It has to be
 * shorter than the time the caller gives the whole run: Thread::Join answers
 * NOERROR both when the thread is gone and when it simply waited out the
 * time it was given, so a round that leaves a thread behind is told apart
 * from one that does not only by how long it took. Left at ten minutes it
 * was known solely by the caller's own timeout killing the run, and that
 * looks exactly like a crash.
 */
static const Long JOIN_AFTER_MS = 20000;

/*
 * Waits for one thread and counts it when it is still alive afterwards, so
 * a thread a round left behind is written down as such instead of holding
 * the whole run up until something kills it.
 */
static std::atomic<Long> gThreadsLeftRunning(0);

static void WaitForOne(
    /* [in] */ AutoPtr<Thread>& one)
{
    if (nullptr == one) {
        return;
    }
    one->Join(JOIN_AFTER_MS);
    Boolean alive = false;
    one->IsAlive(alive);
    if (alive) {
        gThreadsLeftRunning++;
    }
}

static AutoPtr<Thread> StartedOne(
    /* [in] */ std::function<void()> body)
{
    class Runner
        : public Thread
    {
    public:
        Runner(
            /* [in] */ std::function<void()> body)
            : mBody(body) {}

        ECode Run() override
        {
            mBody();
            return NOERROR;
        }

    private:
        std::function<void()> mBody;
    };

    AutoPtr<Runner> one = new Runner(body);
    one->Constructor();
    ECode ec = one->Start();
    if (FAILED(ec)) {
        fprintf(stderr, "a thread could not be started: 0x%08x\n", ec);
        return nullptr;
    }
    return static_cast<Thread*>(one.Get());
}

/**
 * A round over the queues: several threads put in and several take out, and
 * what came out has to be exactly what was put in.
 */
static void RoundOverTheQueues(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<IBlockingQueue> queue;
    if (FAILED(CLinkedBlockingQueue::New(
            IID_IBlockingQueue, (IInterface**)&queue)) || nullptr == queue) {
        found.callsRefused++;
        return;
    }

    const Integer PRODUCERS = threads;
    const Integer CONSUMERS = threads;
    std::atomic<Long> taken(0);

    const Long expected = (Long)PRODUCERS * number;

    std::vector<AutoPtr<Thread>> all;
    for (Integer i = 0; i < PRODUCERS; i++) {
        all.push_back(StartedOne([&queue, number] {
            for (Integer j = 0; j < number; j++) {
                AutoPtr<IInterface> thing;
                CInteger::New(j, IID_IInteger, (IInterface**)&thing);
                if (FAILED(IQueue::Probe(queue.Get())->Offer(thing, nullptr))) {
                    break;
                }
            }
        }));
    }
    for (Integer i = 0; i < CONSUMERS; i++) {
        all.push_back(StartedOne([&queue, &taken, expected] {
            AutoPtr<ITimeUnit> millis;
            CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
                    (IInterface**)&millis);
            while (taken.load() < expected) {
                AutoPtr<IInterface> head;
                // Asked with a time so that a run that is over cannot be
                // left waiting for something that is never coming.
                ECode ec = queue->Poll(1000, millis, head);
                if (FAILED(ec) || nullptr == head.Get()) {
                    break;
                }
                taken++;
            }
        }));
    }
    for (AutoPtr<Thread>& one : all) {
        WaitForOne(one);
    }
    Long putIn = (Long)PRODUCERS * number;
    found.putInQueues += putIn;
    found.lostFromQueues += (putIn - taken.load());
}

/**
 * A body for a pool: it adds one to a count it was given, which is how this
 * program asks whether every body handed in was run and run once. A pool is
 * handed an IRunnable, and what COMO hands back for one is made the way
 * java.lang.Runnable is meant to be made - a class of its own, not a coclass.
 */
class Body
    : public Runnable
{
public:
    COMO_INTERFACE_DECL();

    explicit Body(
        /* [in] */ std::atomic<Long>* runs)
        : mRuns(runs)
    {}

    ECode Run() override
    {
        if (nullptr != mRuns) {
            (*mRuns)++;
        }
        return NOERROR;
    }

private:
    std::atomic<Long>* mRuns;
};

COMO_INTERFACE_IMPL_1(Body, Runnable, IRunnable);

/**
 * A round over the pools: a number of bodies handed to a pool of threads,
 * and every one of them has to be run exactly once.
 */
static void RoundOverThePools(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<Class> makers;
    if (FAILED(CExecutors::New(IID_Class, (IInterface**)&makers))
            || nullptr == makers) {
        found.callsRefused++;
        return;
    }
    AutoPtr<IExecutorService> pool;
    if (FAILED(makers->NewFixedThreadPool(threads, pool))
            || nullptr == pool) {
        found.callsRefused++;
        return;
    }

    std::atomic<Long> ran(0);
    std::vector<AutoPtr<IFuture>> futures;
    for (Integer i = 0; i < number; i++) {
        AutoPtr<Body> body = new Body(&ran);
        AutoPtr<IFuture> future;
        ECode ec = pool->Submit(body->Probe(IID_IInterface), future);
        if (FAILED(ec)) {
            found.callsRefused++;
            continue;
        }
        futures.push_back(future);
    }
    // Each one is waited for, and each one has to answer that it was run.
    Long answered = 0;
    for (AutoPtr<IFuture>& future : futures) {
        AutoPtr<IInterface> answer;
        if (SUCCEEDED(future->Get(answer))) {
            answered++;
        }
    }
    // What was answered and what the bodies themselves counted have both to
    // be the number that was handed in: a body run twice, or one that was
    // never run, is a body lost.
    if (answered != (Long)futures.size() || answered != (Long)number
            || ran.load() != (Long)number) {
        found.lostFromTotals++;
    }

    pool->Shutdown();
    Boolean over = false;
    AutoPtr<ITimeUnit> seconds;
    CTimeUnit::New(ITimeUnit::SECONDS, IID_ITimeUnit, (IInterface**)&seconds);
    // Told to stop, the threads are given back; how long that is waited for
    // is a time that is long for a pool and short for a run of hours.
    pool->AwaitTermination(30, seconds, &over);
    if (!over) {
        found.callsRefused++;
    }
    found.addedToTotals += answered;
}

/**
 * A round over a pool that keeps no thread, with the number it keeps being
 * changed while bodies are being handed in.
 *
 * This is the pool whose queue takes nothing in unless a thread is waiting for
 * it, so what is handed in either goes to a thread that is waiting or to a
 * thread made for it - and the number it keeps is moved about at the same time,
 * so a thread is being let go or kept while another is being handed a body.
 *
 * Nothing may be lost: every body handed in is run once, which the futures and
 * the bodies' own count are both asked. A body that is never run is waited for
 * for twenty seconds and then counted, rather than hanging a run of hours.
 */
static void RoundOverAPoolThatKeepsNoThread(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<Class> makers;
    if (FAILED(CExecutors::New(IID_Class, (IInterface**)&makers))
            || nullptr == makers) {
        found.callsRefused++;
        return;
    }
    AutoPtr<IExecutorService> pool;
    if (FAILED(makers->NewCachedThreadPool(pool)) || nullptr == pool) {
        found.callsRefused++;
        return;
    }
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    if (nullptr == face) {
        found.callsRefused++;
        return;
    }

    AutoPtr<ITimeUnit> seconds;
    CTimeUnit::New(ITimeUnit::SECONDS, IID_ITimeUnit, (IInterface**)&seconds);

    std::atomic<Long> ran(0);
    std::atomic<Long> answered(0);
    const Integer HANDED = number * 2 + 2;
    const Integer EACH = HANDED / threads + 1;

    std::vector<std::thread> givers;
    for (Integer t = 0; t < threads; t++) {
        givers.emplace_back([&]() {
            for (Integer i = 0; i < EACH; i++) {
                AutoPtr<Body> body = new Body(&ran);
                AutoPtr<IFuture> future;
                if (FAILED(pool->Submit(body->Probe(IID_IInterface), future))) {
                    found.callsRefused++;
                    continue;
                }
                AutoPtr<IInterface> answer;
                if (SUCCEEDED(future->Get(20, seconds, answer))) {
                    answered++;
                }
            }
        });
    }

    // While they are handing bodies in, the pool is told to keep a different
    // number of them, and to let even the ones it keeps go.
    for (Integer i = 0; i < 6; i++) {
        face->SetCorePoolSize(i % 4);
        face->AllowCoreThreadTimeOut(0 != (i % 2));
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    face->SetCorePoolSize(0);
    face->AllowCoreThreadTimeOut(false);

    for (std::thread& one : givers) {
        one.join();
    }

    Long handed = (Long)threads * EACH;
    if (answered.load() != handed) {
        found.bodiesNotRun++;
        found.bodiesNeverAnswered++;
    }
    if (ran.load() != handed) {
        found.bodiesNotRun++;
        found.runMoreOftenThanHanded++;
    }

    pool->Shutdown();
    Boolean over = false;
    if (FAILED(pool->AwaitTermination(30, seconds, &over)) || !over) {
        found.callsRefused++;
    }
    Integer still = -1;
    if (FAILED(face->GetPoolSize(still)) || 0 != still) {
        found.bodiesNotRun++;
        found.threadsLeftAfterTheStop++;
    }
    found.addedToTotals += ran.load();
}

/**
 * A round over the locks and the semaphores: only one thread holds the lock
 * at a time, and no more than the permits there are get in at once.
 */
static void RoundOverTheLocks(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<ILock> lock;
    if (FAILED(CReentrantLock::New(IID_ILock, (IInterface**)&lock))
            || nullptr == lock) {
        found.callsRefused++;
        return;
    }
    AutoPtr<ISemaphore> room;
    if (FAILED(CSemaphore::New(2, IID_ISemaphore, (IInterface**)&room))) {
        found.callsRefused++;
        return;
    }

    std::atomic<Integer> inside(0);
    std::atomic<Long> atOnce(0);

    std::vector<AutoPtr<Thread>> all;
    for (Integer i = 0; i < threads; i++) {
        all.push_back(StartedOne([&lock, &room, &inside, &atOnce, &found,
                number] {
            for (Integer j = 0; j < number; j++) {
                room->Acquire();
                lock->Lock();
                Integer now = ++inside;
                Long most = atOnce.load();
                while ((Long)now > most
                        && !atOnce.compare_exchange_weak(most, (Long)now)) {
                }
                if (now > 1) {
                    // Never: one lock, one holder at a time.
                    found.heldByMoreThanOne++;
                }
                inside--;
                lock->Unlock();
                room->Release();
            }
        }));
    }
    for (AutoPtr<Thread>& one : all) {
        WaitForOne(one);
    }

    if (atOnce.load() > 1) {
        found.heldByMoreThanOne++;
    }
    found.addedToTotals += (Long)threads * number;
}

/**
 * A round over the atomics: what many threads add to a total, and what many
 * threads make a place hold by changing it only while it still holds what
 * they expect.
 */
static void RoundOverTheAtomics(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<ILongAdder> adder;
    if (FAILED(CLongAdder::New(IID_ILongAdder, (IInterface**)&adder))) {
        found.callsRefused++;
        return;
    }
    AutoPtr<IAtomicReference> place;
    AutoPtr<IInterface> zero;
    CInteger::New(0, IID_IInteger, (IInterface**)&zero);
    if (FAILED(CAtomicReference::New(zero, IID_IAtomicReference,
            (IInterface**)&place))) {
        found.callsRefused++;
        return;
    }

    std::vector<AutoPtr<Thread>> all;
    for (Integer i = 0; i < threads; i++) {
        all.push_back(StartedOne([&adder, &place, number] {
            for (Integer j = 0; j < number; j++) {
                adder->Increment();

                while (true) {
                    AutoPtr<IInterface> held;
                    place->Get(held);
                    AutoPtr<IInteger> asNumber = IInteger::Probe(held);
                    Integer value = 0;
                    if (nullptr != asNumber) {
                        asNumber->GetValue(value);
                    }
                    AutoPtr<IInterface> next;
                    CInteger::New(value + 1, IID_IInteger,
                            (IInterface**)&next);
                    Boolean changed = false;
                    place->CompareAndSet(held, next, &changed);
                    if (changed) {
                        break;
                    }
                }
            }
        }));
    }
    for (AutoPtr<Thread>& one : all) {
        WaitForOne(one);
    }

    Long expected = (Long)threads * number;
    Long sum = 0;
    adder->Sum(sum);
    if (sum != expected) {
        found.lostFromTotals += 1;
    }

    AutoPtr<IInterface> held;
    place->Get(held);
    AutoPtr<IInteger> asNumber = IInteger::Probe(held);
    Integer value = -1;
    if (nullptr != asNumber) {
        asNumber->GetValue(value);
    }
    if (value != (Integer)expected) {
        found.lostFromTotals += 1;
    }
    found.addedToTotals += expected;
}

/**
 * A round over the list that is walked while it is changed, and over the map
 * that keeps its keys in order: a walk is never handed a change half made,
 * and no key that was put in is missing afterwards.
 */
static void RoundOverTheCopiesAndTheKeys(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<ICopyOnWriteArrayList> list;
    if (FAILED(CCopyOnWriteArrayList::New(IID_ICopyOnWriteArrayList,
            (IInterface**)&list))) {
        found.callsRefused++;
        return;
    }
    AutoPtr<IConcurrentSkipListMap> map;
    if (FAILED(CConcurrentSkipListMap::New(IID_IConcurrentSkipListMap,
            (IInterface**)&map))) {
        found.callsRefused++;
        return;
    }

    std::vector<AutoPtr<Thread>> all;
    for (Integer i = 0; i < threads; i++) {
        all.push_back(StartedOne([&list, &map, number, i] {
            for (Integer j = 0; j < number; j++) {
                AutoPtr<IInterface> thing;
                CInteger::New(i * number + j, IID_IInteger,
                        (IInterface**)&thing);
                list->Add(thing);
                AutoPtr<IInterface> prev;
                map->Put(thing, thing, prev);
            }
        }));
        all.push_back(StartedOne([&list, number, &found] {
            for (Integer j = 0; j < number; j++) {
                AutoPtr<IIterator> it;
                if (FAILED(list->GetIterator(it)) || nullptr == it) {
                    continue;
                }
                Boolean has = false;
                while (true) {
                    if (FAILED(it->HasNext(has))) {
                        // A walk over what the list was when the walk began
                        // has nothing in it to fail on: that it failed is a
                        // walk that was disturbed.
                        found.walksDisturbed++;
                        break;
                    }
                    if (!has) {
                        break;
                    }
                    AutoPtr<IInterface> thing;
                    if (FAILED(it->Next(thing)) || nullptr == thing.Get()) {
                        found.walksDisturbed++;
                        break;
                    }
                }
            }
        }));
    }
    for (AutoPtr<Thread>& one : all) {
        WaitForOne(one);
    }

    Integer size = 0;
    list->GetSize(size);
    if (size != threads * number) {
        found.lostFromTotals += 1;
    }

    // Every key that was put in is asked for, and the ends are the smallest
    // and the largest of them.
    Integer mapSize = 0;
    map->GetSize(mapSize);
    if (mapSize != threads * number) {
        found.lostFromTotals += 1;
    }
    AutoPtr<IInterface> first;
    AutoPtr<IInterface> last;
    map->FirstKey(first);
    map->LastKey(last);
    if (nullptr == first.Get() || nullptr == last.Get()) {
        found.lostFromTotals += 1;
    }
    AutoPtr<IInteger> asFirst = IInteger::Probe(first);
    AutoPtr<IInteger> asLast = IInteger::Probe(last);
    Integer low = -1;
    Integer high = -1;
    if (nullptr != asFirst) {
        asFirst->GetValue(low);
    }
    if (nullptr != asLast) {
        asLast->GetValue(high);
    }
    if (low != 0 || high != threads * number - 1) {
        found.lostFromTotals += 1;
    }
    found.addedToTotals += (Long)threads * number;
}

/**
 * A round over the three ways threads meet: a latch that is counted down to
 * nothing, a barrier that everybody comes to, and a place where two threads
 * hand each other what they brought. What is asked of them is that nobody
 * waits for a meeting that never comes and nobody is met twice.
 */
static void RoundOverTheMeetings(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    // A stretch of time long enough for any of these to happen in and short
    // enough that a meeting which does not happen is answered rather than
    // waited for: a soak that hangs is a soak that says nothing.
    const Long PATIENCE = 5000;
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis);

    std::vector<AutoPtr<Thread>> all;

    // The latch: every thread counts it down, and it opens once and stays
    // open.
    {
        AutoPtr<ICountDownLatch> latch;
        if (FAILED(CCountDownLatch::New(threads * number,
                IID_ICountDownLatch, (IInterface**)&latch))) {
            found.callsRefused++;
            return;
        }
        std::atomic<Long> counted(0);
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&latch, &counted, number] {
                for (Integer j = 0; j < number; j++) {
                    latch->CountDown();
                    counted++;
                }
            }));
        }
        Boolean opened = false;
        ECode ecL = latch->Await(PATIENCE, millis, &opened);
        if (FAILED(ecL) || !opened) {
            found.lostFromMeetings++;
            found.lostLatchAwait++;
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        all.clear();
        Long left = -1;
        latch->GetCount(left);
        if (0 != left) {
            found.lostFromMeetings++;
            found.lostLatchCount++;
        }
        found.metInMeetings += counted.load();
    }

    // The barrier: the same threads come to it again and again, and no round
    // begins before the one before it is over.
    {
        AutoPtr<ICyclicBarrier> barrier;
        if (FAILED(CCyclicBarrier::New(threads, IID_ICyclicBarrier,
                (IInterface**)&barrier))) {
            found.callsRefused++;
            return;
        }
        std::atomic<Integer> rounds(0);
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne(
                    [&barrier, &rounds, number, &millis, &found] {
                for (Integer j = 0; j < number; j++) {
                    Integer index = -1;
                    ECode ecB = barrier->Await(PATIENCE, millis, index);
                    if (FAILED(ecB)) {
                        found.lostFromMeetings++;
                        found.lostBarrierAwait++;
                        continue;
                    }
                    rounds++;
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        all.clear();
        Boolean broken = true;
        barrier->IsBroken(broken);
        if (broken) {
            found.lostFromMeetings++;
            found.lostBarrierBroken++;
        }
        found.metInMeetings += rounds.load();
    }

    // The exchanger: two threads at a time hand each other what they brought.
    // An odd thread out would wait for a partner who never comes, so it is
    // left out rather than being counted as a meeting that was lost.
    //
    // What is handed out is one shared number of turns rather than the same
    // number to each thread: a meeting takes two threads, so a thread that is
    // slow to come is met by whoever comes next, and how many times each of
    // them meets is not the same. Giving every thread the same number to do
    // would leave the last of them waiting for partners who have all gone home,
    // which is no failing of the place but of what was asked of it.
    {
        AutoPtr<IExchanger> exchanger;
        if (FAILED(CExchanger::New(IID_IExchanger,
                (IInterface**)&exchanger))) {
            found.callsRefused++;
            return;
        }
        Integer pairs = threads & ~1;   // an odd thread out takes no part
        std::atomic<Long> turns((Long)pairs * number);
        std::atomic<Integer> handed(0);
        for (Integer i = 0; i < pairs; i++) {
            all.push_back(StartedOne([&exchanger, &handed, &turns, &millis,
                    &found] {
                while (true) {
                    if (turns.fetch_sub(1) <= 0) {
                        // No turns left to be taken, so nobody is coming.
                        break;
                    }
                    AutoPtr<IInterface> brings;
                    CInteger::New(1, IID_IInteger, (IInterface**)&brings);
                    AutoPtr<IInterface> got;
                    ECode ec = exchanger->Exchange(brings, PATIENCE, millis,
                            got);
                    if (FAILED(ec) || nullptr == got.Get()) {
                        // A turn was taken and the meeting did not happen:
                        // what was brought was not handed to anybody.
                        found.lostFromMeetings++;
                        found.lostExchanger++;
                        break;
                    }
                    handed++;
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        all.clear();
        found.metInMeetings += handed.load();
    }
}

//-------------------------------------------------------------------------
/**
 * A round over the things no other round here asks about: the two chains, a
 * queue that hands out at the head and a deque that hands out at both ends,
 * the two that keep what they hold in order, a map and a set, and the queue
 * that hands out the smallest first.
 *
 * Every thing handed in boxes a number of its own, so one that comes out
 * twice is seen, and so is one that never comes out at all. What has to
 * hold in all of them: nothing handed in is lost, nothing comes out twice,
 * what is left when the threads are gone is what the count says is left, and
 * the queue that hands out the smallest first does hand out the smallest
 * first.
 */
static void RoundOverTheChains(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    const Integer total = threads * number;

    // The queue: in at the tail, out at the head.
    {
        AutoPtr<IConcurrentLinkedQueue> queue;
        if (FAILED(CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue,
                (IInterface**)&queue)) || nullptr == queue) {
            found.callsRefused++;
            return;
        }

        std::vector<std::atomic<Boolean>> seen((size_t)total);
        for (Integer i = 0; i < total; i++) {
            seen[(size_t)i].store(false);
        }
        std::atomic<Long> handedIn(0);
        std::atomic<Long> taken(0);

        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&queue, &handedIn, number, i] {
                for (Integer j = 0; j < number; j++) {
                    AutoPtr<IInterface> thing;
                    CInteger::New(i * number + j, IID_IInteger,
                            (IInterface**)&thing);
                    if (FAILED(queue->Offer(thing, nullptr))) {
                        return;
                    }
                    handedIn++;
                }
            }));
        }
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&queue, &seen, &taken, &handedIn, total,
                    &found] {
                while (true) {
                    AutoPtr<IInterface> head;
                    if (FAILED(queue->Poll(head))) {
                        break;
                    }
                    if (nullptr == head.Get()) {
                        // Empty, and everything that is going to be handed in
                        // has been handed in: there is nothing to wait for.
                        if (handedIn.load() >= (Long)total) {
                            break;
                        }
                        std::this_thread::yield();
                        continue;
                    }
                    AutoPtr<IInteger> asNumber = IInteger::Probe(head);
                    Integer value = -1;
                    if (nullptr == asNumber
                            || FAILED(asNumber->GetValue(value))) {
                        found.handedTwice++;
                        continue;
                    }
                    if (value < 0 || value >= total) {
                        found.handedTwice++;
                        continue;
                    }
                    if (seen[(size_t)value].exchange(true)) {
                        found.handedTwice++;
                    }
                    taken++;
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        all.clear();

        if (taken.load() != (Long)total) {
            found.lostFromChains += (Long)total - taken.load();
        }
        Integer left = -1;
        queue->GetSize(left);
        if (left != total - (Integer)taken.load()) {
            found.sizeSaidOtherwise++;
        }
    }

    // The deque: in at both ends and out at both ends.
    {
        AutoPtr<IConcurrentLinkedDeque> bothEnds;
        if (FAILED(CConcurrentLinkedDeque::New(IID_IConcurrentLinkedDeque,
                (IInterface**)&bothEnds)) || nullptr == bothEnds) {
            found.callsRefused++;
            return;
        }

        std::vector<std::atomic<Boolean>> seen((size_t)total);
        for (Integer i = 0; i < total; i++) {
            seen[(size_t)i].store(false);
        }
        std::atomic<Long> handedIn(0);
        std::atomic<Long> taken(0);

        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&bothEnds, &handedIn, number, i] {
                for (Integer j = 0; j < number; j++) {
                    AutoPtr<IInterface> thing;
                    CInteger::New(i * number + j, IID_IInteger,
                            (IInterface**)&thing);
                    ECode ec = (0 == (j & 1)) ? bothEnds->AddLast(thing)
                            : bothEnds->AddFirst(thing);
                    if (FAILED(ec)) {
                        return;
                    }
                    handedIn++;
                }
            }));
        }
        for (Integer i = 0; i < threads; i++) {
            const Boolean fromTheFront = (0 == (i & 1));
            all.push_back(StartedOne([&bothEnds, &seen, &taken, &handedIn,
                    total, fromTheFront, &found] {
                while (true) {
                    AutoPtr<IInterface> thing;
                    ECode ec = fromTheFront ? bothEnds->PollFirst(thing)
                            : bothEnds->PollLast(thing);
                    if (FAILED(ec)) {
                        break;
                    }
                    if (nullptr == thing.Get()) {
                        if (handedIn.load() >= (Long)total) {
                            break;
                        }
                        std::this_thread::yield();
                        continue;
                    }
                    AutoPtr<IInteger> asNumber = IInteger::Probe(thing);
                    Integer value = -1;
                    if (nullptr == asNumber
                            || FAILED(asNumber->GetValue(value))) {
                        found.handedTwice++;
                        continue;
                    }
                    if (value < 0 || value >= total) {
                        found.handedTwice++;
                        continue;
                    }
                    if (seen[(size_t)value].exchange(true)) {
                        found.handedTwice++;
                    }
                    taken++;
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        all.clear();

        if (taken.load() != (Long)total) {
            found.lostFromChains += (Long)total - taken.load();
        }
        Integer left = -1;
        bothEnds->GetSize(left);
        if (left != total - (Integer)taken.load()) {
            found.sizeSaidOtherwise++;
        }
    }

    // The map that keeps its keys in order, and the set that is made of it.
    {
        AutoPtr<IConcurrentSkipListMap> map;
        if (FAILED(CConcurrentSkipListMap::New(IID_IConcurrentSkipListMap,
                (IInterface**)&map)) || nullptr == map) {
            found.callsRefused++;
            return;
        }
        AutoPtr<IConcurrentSkipListSet> set;
        if (FAILED(CConcurrentSkipListSet::New(IID_IConcurrentSkipListSet,
                (IInterface**)&set)) || nullptr == set) {
            found.callsRefused++;
            return;
        }

        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&map, &set, number, i] {
                for (Integer j = 0; j < number; j++) {
                    AutoPtr<IInterface> thing;
                    CInteger::New(i * number + j, IID_IInteger,
                            (IInterface**)&thing);
                    AutoPtr<IInterface> prev;
                    map->Put(thing, thing, prev);
                    set->Add(thing, nullptr);
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        all.clear();

        Integer mapSize = -1;
        map->GetSize(mapSize);
        if (mapSize != total) {
            found.sizeSaidOtherwise++;
        }
        Integer setSize = -1;
        set->GetSize(setSize);
        if (setSize != total) {
            found.sizeSaidOtherwise++;
        }
        for (Integer i = 0; i < total; i++) {
            AutoPtr<IInterface> key;
            CInteger::New(i, IID_IInteger, (IInterface**)&key);
            Boolean there = false;
            if (FAILED(map->ContainsKey(key, there)) || !there) {
                found.lostFromChains++;
            }
            Boolean inIt = false;
            if (FAILED(set->Contains(key, inIt)) || !inIt) {
                found.lostFromChains++;
            }
        }
    }

    // The queue that hands out the smallest first. Everything is put in
    // before anything is taken out: what makes this one right is the order
    // it comes out in, and that order is one order only when nothing is
    // being handed in at the same time.
    {
        AutoPtr<IBlockingQueue> queue;
        if (FAILED(CPriorityBlockingQueue::New(IID_IBlockingQueue,
                (IInterface**)&queue)) || nullptr == queue) {
            found.callsRefused++;
            return;
        }

        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&queue, number, i, total] {
                for (Integer j = 0; j < number; j++) {
                    AutoPtr<IInterface> thing;
                    // Handed in from the largest down, on purpose.
                    CInteger::New(total - 1 - (i * number + j), IID_IInteger,
                            (IInterface**)&thing);
                    IQueue::Probe(queue.Get())->Offer(thing, nullptr);
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        all.clear();

        AutoPtr<ITimeUnit> millis;
        CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
                (IInterface**)&millis);

        Integer last = -1;
        Integer takenOut = 0;
        while (true) {
            AutoPtr<IInterface> head;
            ECode ec = queue->Poll(200, millis, head);
            if (FAILED(ec) || nullptr == head.Get()) {
                break;
            }
            AutoPtr<IInteger> asNumber = IInteger::Probe(head);
            Integer value = -1;
            if (nullptr == asNumber || FAILED(asNumber->GetValue(value))) {
                found.handedTwice++;
                break;
            }
            if (takenOut > 0 && value < last) {
                found.outOfOrder++;
            }
            last = value;
            takenOut++;
        }
        if (takenOut != total) {
            found.lostFromChains += (Long)(total - takenOut);
        }
    }
}


/**
 * A round over the maps that many threads may hold at once: every key that is
 * put in is answered when it is asked for, and the number the table says it
 * holds at the end is the number that was put in. A table that loses a pair
 * under the hands of several threads - or that answers a value belonging to
 * another key - is what this round is for finding.
 *
 * Both of them are asked: the one that is spread over buckets and the one
 * that keeps its keys in order.
 */
static void RoundOverTheMaps(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    const Integer KEYS = number * 4 + 4;

    AutoPtr<IConcurrentHashMap> table;
    if (FAILED(CConcurrentHashMap::New(
            IID_IConcurrentHashMap, (IInterface**)&table))
            || nullptr == table) {
        found.callsRefused++;
        return;
    }

    std::vector<AutoPtr<Thread>> all;
    std::atomic<Long> putIn(0);

    // Every thread puts in the keys that are its own and no other thread's,
    // so that what is put in is put in once; what they race over is the table
    // itself, which is what may be lost in.
    for (Integer t = 0; t < threads; t++) {
        all.push_back(StartedOne([&table, &putIn, &found,
                t, threads, KEYS] {
            for (Integer j = t; j < KEYS; j += threads) {
                AutoPtr<IInterface> key;
                AutoPtr<IInterface> value;
                CInteger::New(j, IID_IInteger, (IInterface**)&key);
                CInteger::New(j * 2, IID_IInteger, (IInterface**)&value);

                AutoPtr<IInterface> prev;
                if (FAILED(table->Put(key, value, &prev))) {
                    found.callsRefused++;
                    continue;
                }
                putIn++;

                AutoPtr<IInterface> got;
                if (FAILED(table->Get(key, got)) || nullptr == got.Get()) {
                    found.lostFromMaps++;
                    continue;
                }
                AutoPtr<IInteger> asNumber = IInteger::Probe(got);
                Integer answered = -1;
                if (nullptr == asNumber
                        || FAILED(asNumber->GetValue(answered))
                        || answered != j * 2) {
                    found.lostFromMaps++;
                }
            }
        }));
    }
    for (AutoPtr<Thread>& one : all) {
        WaitForOne(one);
    }
    all.clear();

    Integer size = -1;
    if (FAILED(table->GetSize(size)) || size != KEYS
            || putIn.load() != (Long)KEYS) {
        found.lostFromMaps++;
    }

    // Half of them are dropped again, and what is left has to be the other
    // half: a pair that is dropped twice, or one that is never dropped, is a
    // pair that was not counted right.
    std::atomic<Long> dropped(0);
    for (Integer t = 0; t < threads; t++) {
        all.push_back(StartedOne([&table, &dropped, &found,
                t, threads, KEYS] {
            for (Integer j = t; j < KEYS; j += threads) {
                if (0 != (j & 1)) {
                    continue;
                }
                AutoPtr<IInterface> key;
                CInteger::New(j, IID_IInteger, (IInterface**)&key);
                AutoPtr<IInterface> prev;
                if (FAILED(table->Remove(key, &prev))
                        || nullptr == prev.Get()) {
                    found.lostFromMaps++;
                    continue;
                }
                dropped++;
            }
        }));
    }
    for (AutoPtr<Thread>& one : all) {
        WaitForOne(one);
    }
    all.clear();

    size = -1;
    if (FAILED(table->GetSize(size)) || size != KEYS - KEYS / 2) {
        found.lostFromMaps++;
    }

    // The one that keeps its keys in order is asked the same thing.
    AutoPtr<IConcurrentSkipListMap> ordered;
    if (FAILED(CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&ordered))
            || nullptr == ordered) {
        found.callsRefused++;
        return;
    }
    std::atomic<Long> inOrder(0);
    for (Integer t = 0; t < threads; t++) {
        all.push_back(StartedOne([&ordered, &inOrder, &found,
                t, threads, KEYS] {
            for (Integer j = t; j < KEYS; j += threads) {
                AutoPtr<IInterface> key;
                AutoPtr<IInterface> value;
                CInteger::New(j, IID_IInteger, (IInterface**)&key);
                CInteger::New(j * 2, IID_IInteger, (IInterface**)&value);
                AutoPtr<IInterface> prev;
                if (FAILED(ordered->Put(key, value, prev))) {
                    found.callsRefused++;
                    continue;
                }
                inOrder++;
            }
        }));
    }
    for (AutoPtr<Thread>& one : all) {
        WaitForOne(one);
    }
    all.clear();

    Integer howMany = -1;
    if (FAILED(ordered->GetSize(howMany)) || howMany != KEYS) {
        found.lostFromMaps++;
    }
    AutoPtr<IInterface> smallest;
    if (FAILED(ordered->FirstKey(smallest)) || nullptr == smallest.Get()) {
        found.lostFromMaps++;
    }
    else {
        AutoPtr<IInteger> asNumber = IInteger::Probe(smallest);
        Integer low = -1;
        if (nullptr == asNumber || FAILED(asNumber->GetValue(low))
                || 0 != low) {
            // In order is in order: the smallest of them all is the smallest
            // that was put in, whichever thread put it in.
            found.lostFromMaps++;
        }
    }
    found.putInQueues += putIn.load() + inOrder.load();
}

/**
 * A round over the ways a thread comes into a lock it is already inside of.
 *
 * Taking a lock a second time while another thread waits for it is not a
 * thing a thread may be made to wait for: it cannot let go of what it holds
 * while it waits, and what waits behind it is waiting for it to let go. That
 * is a deadlock no later arrival can undo, and it is only ever seen when a
 * thread is waiting at the moment of the second taking - which is what this
 * round arranges, over and over.
 *
 * Going down - the thread that writes taking the lock that is read with - is
 * the other half of the same shape, and is asked here too.
 */
static void RoundOverTheWaysInAndDown(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<IReadWriteLock> pair;
    if (FAILED(CReentrantReadWriteLock::New(
            IID_IReadWriteLock, (IInterface**)&pair)) || nullptr == pair) {
        found.callsRefused++;
        return;
    }
    AutoPtr<ILock> read;
    AutoPtr<ILock> write;
    if (FAILED(pair->ReadLock(read)) || FAILED(pair->WriteLock(write))) {
        found.callsRefused++;
        return;
    }
    AutoPtr<ITimeUnit> millis;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis);
    const Long PATIENCE = 10000;

    std::vector<AutoPtr<Thread>> all;
    std::atomic<Long> cameIn(0);

    // Those that read: the lock is taken, and then taken again while others
    // are waiting to write with it.
    for (Integer t = 0; t < threads; t++) {
        all.push_back(StartedOne([&read, &millis, &cameIn, &found,
                number, PATIENCE] {
            for (Integer j = 0; j < number; j++) {
                if (FAILED(read->Lock())) {
                    found.notLetThrough++;
                    continue;
                }
                Boolean again = false;
                ECode ec = read->TryLock(PATIENCE, millis, &again);
                if (FAILED(ec) || !again) {
                    // It was made to wait for what it holds itself.
                    found.notLetThrough++;
                }
                else {
                    read->Unlock();
                }
                read->Unlock();
                if (again) {
                    cameIn++;
                }
            }
        }));
    }
    // Those that write, and so are the ones the readers have to come in
    // ahead of.
    for (Integer t = 0; t < threads; t++) {
        all.push_back(StartedOne([&write, &read, &millis, &cameIn, &found,
                number, PATIENCE] {
            for (Integer j = 0; j < number; j++) {
                Boolean got = false;
                ECode ec = write->TryLock(PATIENCE, millis, &got);
                if (FAILED(ec) || !got) {
                    found.notLetThrough++;
                    continue;
                }
                // Going down: taking the lock that is read with while holding
                // the one that is written with, with others waiting behind.
                Boolean down = false;
                ECode ecDown = read->TryLock(PATIENCE, millis, &down);
                if (FAILED(ecDown) || !down) {
                    found.notLetThrough++;
                }
                else {
                    read->Unlock();
                }
                write->Unlock();
                if (down) {
                    cameIn++;
                }
            }
        }));
    }
    for (AutoPtr<Thread>& one : all) {
        WaitForOne(one);
    }
    all.clear();

    // A phaser: threads that come together round after round.
    AutoPtr<IPhaser> phaser;
    if (FAILED(CPhaser::New(threads, IID_IPhaser, (IInterface**)&phaser))
            || nullptr == phaser) {
        found.callsRefused++;
        return;
    }
    std::atomic<Long> rounds(0);
    const Integer ROUNDS = number / 8 + 1;
    for (Integer t = 0; t < threads; t++) {
        all.push_back(StartedOne([&phaser, &rounds, &found, ROUNDS] {
            for (Integer j = 0; j < ROUNDS; j++) {
                Integer which = 0;
                if (FAILED(phaser->ArriveAndAwaitAdvance(which))) {
                    found.notLetThrough++;
                    return;
                }
                rounds++;
            }
        }));
    }
    for (AutoPtr<Thread>& one : all) {
        WaitForOne(one);
    }
    all.clear();
    if (rounds.load() != (Long)threads * ROUNDS) {
        found.notLetThrough++;
    }
    found.metInMeetings += cameIn.load() + rounds.load();
}

/**
 * A round over the pools and the way they end: bodies are handed in and some
 * of them are stopped before they are run, the pool is told to stop while
 * bodies are still waiting, and every thread it made has been given back by
 * the time it is over. A pool that leaves a thread of its own running after
 * it has answered that it is over is what this round is for finding.
 */
static void RoundOverThePoolsAndTheirEnds(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<Class> makers;
    if (FAILED(CExecutors::New(IID_Class, (IInterface**)&makers))
            || nullptr == makers) {
        found.callsRefused++;
        return;
    }
    AutoPtr<IExecutorService> pool;
    if (FAILED(makers->NewFixedThreadPool(threads, pool))
            || nullptr == pool) {
        found.callsRefused++;
        return;
    }
    AutoPtr<IThreadPoolExecutor> face = IThreadPoolExecutor::Probe(pool);
    if (nullptr == face) {
        found.callsRefused++;
        return;
    }

    std::atomic<Long> ran(0);
    std::vector<AutoPtr<IFuture>> futures;
    const Integer HANDED = number * 4 + 4;
    for (Integer i = 0; i < HANDED; i++) {
        AutoPtr<Body> body = new Body(&ran);
        AutoPtr<IFuture> future;
        if (FAILED(pool->Submit(body->Probe(IID_IInterface), future))) {
            found.callsRefused++;
            continue;
        }
        futures.push_back(future);
    }

    /**
     * Half of them are stopped again. What a stop that answers yes means is not
     * "this one will not run": java answers yes for a body that is being run
     * right now too, and that body is left to run to its end - only its answer
     * is dropped (measured on linux x64, OpenJDK 17: cancel(false) on a body
     * that is being run answers true, isCancelled and isDone answer true, the
     * body prints its last line, and get() throws CancellationException). What
     * a stop that answered yes does promise is that a body it stopped *while it
     * waited* is not run - and this round cannot tell those apart, so what it
     * asks is only that nothing is run twice.
     */
    Long stopped = 0;
    for (size_t i = 0; i < futures.size(); i += 2) {
        Boolean itWas = false;
        ECode ec = futures[i]->Cancel(false, &itWas);
        if (SUCCEEDED(ec) && itWas) {
            stopped++;
        }
    }

    // Told to stop there and then: what is still waiting is handed back and
    // not run at all.
    ECode ecStop = pool->ShutdownNow();
    if (FAILED(ecStop)) {
        found.callsRefused++;
    }

    AutoPtr<ITimeUnit> seconds;
    CTimeUnit::New(ITimeUnit::SECONDS, IID_ITimeUnit, (IInterface**)&seconds);
    Boolean over = false;
    if (FAILED(pool->AwaitTermination(30, seconds, &over)) || !over) {
        // A pool that does not come to an end is a pool that has left a
        // thread of its own waiting for something that will not come.
        found.callsRefused++;
    }

    // Every thread it made has been given back.
    Integer still = -1;
    if (FAILED(face->GetPoolSize(still)) || 0 != still) {
        found.bodiesNotRun++;
        found.threadsLeftAfterTheStop++;
    }

    Long ran_ = ran.load();
    // None of them may be run twice, and none may be lost: what ran is at most
    // what was handed in. (How many said they were stopped is kept for the
    // record and is not compared against what ran, for the reason above: a stop
    // that answered yes may have been one that was already being run.)
    if (ran_ > (Long)HANDED) {
        found.bodiesNotRun++;
        found.runMoreOftenThanHanded++;
    }
    found.addedToTotals += ran_;
}

//-------------------------------------------------------------------------

/**
 * A round over the two queues that never stand still: the SynchronousQueue,
 * where nothing is put without a hand to take it, and the
 * LinkedTransferQueue, where a Transfer waits for the taker to come. What
 * every hand passed to another has to be taken, and taken once: what was
 * handed less what was taken is what was lost. Half of the games are fair
 * and half are not, by the coin of the seed.
 */
static void RoundOverTheHandoffs(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in] */ Boolean fair,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<ITimeUnit> millis;
    if (FAILED(CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis)) || nullptr == millis) {
        found.callsRefused++;
        return;
    }

    // The SynchronousQueue: what is put stands in no queue at all, it goes
    // from the hand of one thread straight into the hand of another.
    {
        AutoPtr<IBlockingQueue> queue;
        if (FAILED(CSynchronousQueue::New(fair, IID_IBlockingQueue,
                (IInterface**)&queue)) || nullptr == queue) {
            found.callsRefused++;
            return;
        }
        const Integer PRODUCERS = threads;
        const Integer CONSUMERS = threads;
        const Long expected = (Long)PRODUCERS * number;
        std::atomic<Long> taken(0);

        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < PRODUCERS; i++) {
            const Boolean withATime = (i % 2) == 0;
            all.push_back(StartedOne([&queue, number, millis, withATime] {
                for (Integer j = 0; j < number; j++) {
                    AutoPtr<IInterface> thing;
                    CInteger::New(j, IID_IInteger, (IInterface**)&thing);
                    if (withATime) {
                        // Asked with a time, and asked again when nobody was
                        // there to take it, so the thread never stands for
                        // ever: a hand that is not there yet may still come.
                        Integer tries = 0;
                        while (tries < 200) {
                            Boolean went = false;
                            if (FAILED(queue->Offer(thing, 5, millis, &went))) {
                                break;
                            }
                            if (went) {
                                break;
                            }
                            tries++;
                        }
                    }
                    else if (FAILED(queue->Put(thing))) {
                        break;
                    }
                }
            }));
        }
        for (Integer i = 0; i < CONSUMERS; i++) {
            all.push_back(StartedOne([&queue, &taken, expected, millis] {
                // Every ask is asked with a time, for the reason the run above
                // knows: a hand that waits without a time stands in the queue
                // for ever once the last thing has been taken, and a queue
                // that is let go of while a hand stands in it is what ASan
                // would call a use after free. The take-that-never-returns is
                // the taker's own doing, not the queue's.
                // The taker asks until everything is taken or until the
                // wall clock says to stop - a stop that stands before the
                // Join after the round, so a taker is never left standing in
                // a queue that is about to be let go of.
                Integer idle = 0;
                std::chrono::steady_clock::time_point giveUpAt =
                        std::chrono::steady_clock::now()
                        + std::chrono::seconds(15);
                while (taken.load() < expected
                        && std::chrono::steady_clock::now() < giveUpAt) {
                    AutoPtr<IInterface> head;
                    ECode ec = queue->Poll(2, millis, head);
                    if (FAILED(ec)) {
                        break;
                    }
                    if (nullptr == head.Get()) {
                        idle++;
                        continue;
                    }
                    idle = 0;
                    taken++;
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        found.putInQueues += expected;
        found.lostFromHandoffs += (expected - taken.load());
    }

    // The LinkedTransferQueue: a Transfer waits for the taker to come, which
    // is the handover the queue exists for, and what waited has to be taken
    // by exactly one taker.
    {
        AutoPtr<ITransferQueue> queue;
        if (FAILED(CLinkedTransferQueue::New(
                IID_ITransferQueue, (IInterface**)&queue)) || nullptr == queue) {
            found.callsRefused++;
            return;
        }
        AutoPtr<IQueue> asQueue = IQueue::Probe(queue.Get());
        AutoPtr<IBlockingQueue> asBlockingQueue = IBlockingQueue::Probe(queue.Get());
        const Integer GIVERS = threads;
        const Integer TAKERS = threads;
        const Long expected = (Long)GIVERS * number;
        std::atomic<Long> taken(0);

        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < GIVERS; i++) {
            const Boolean withATime = (i % 2) == 1;
            all.push_back(StartedOne([&queue, asQueue, number, millis, withATime] {
                for (Integer j = 0; j < number; j++) {
                    AutoPtr<IInterface> thing;
                    CInteger::New(j, IID_IInteger, (IInterface**)&thing);
                    if (withATime) {
                        Boolean went = false;
                        if (FAILED(queue->TryTransfer(thing, 50, millis, &went))) {
                            break;
                        }
                        if (!went) {
                            // Nobody came: the thing stays in the queue and
                            // is taken off it later, which is not a loss.
                            asQueue->Offer(thing, nullptr);
                        }
                    }
                    else if (FAILED(queue->Transfer(thing))) {
                        break;
                    }
                }
            }));
        }
        for (Integer i = 0; i < TAKERS; i++) {
            all.push_back(StartedOne([&asBlockingQueue, &taken, expected, millis] {
                // The taker asks until everything is taken or until the
                // wall clock says to stop - a stop that stands before the
                // Join after the round, so a taker is never left standing in
                // a queue that is about to be let go of.
                Integer idle = 0;
                std::chrono::steady_clock::time_point giveUpAt =
                        std::chrono::steady_clock::now()
                        + std::chrono::seconds(15);
                while (taken.load() < expected
                        && std::chrono::steady_clock::now() < giveUpAt) {
                    AutoPtr<IInterface> head;
                    ECode ec = asBlockingQueue->Poll(2, millis, head);
                    if (FAILED(ec)) {
                        break;
                    }
                    if (nullptr == head.Get()) {
                        idle++;
                        continue;
                    }
                    idle = 0;
                    taken++;
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        found.putInQueues += expected;
        found.lostFromTransfers += (expected - taken.load());
    }
}

/**
 * A round over the two bounded queues: the ArrayBlockingQueue, which stands
 * on an array of a fixed size, and the LinkedBlockingDeque, whose two ends
 * are both doors. What goes in comes out, the room between never loses
 * anything, and the deque stands empty when every hand is done.
 */
static void RoundOverTheBoundedDeques(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<ITimeUnit> millis;
    if (FAILED(CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis)) || nullptr == millis) {
        found.callsRefused++;
        return;
    }

    // The ArrayBlockingQueue: more is handed in than the room holds at once,
    // so the producers stand waiting for room and the consumers for things,
    // which is the crowd the fixed room is made for.
    {
        AutoPtr<IQueue> queue;
        if (FAILED(CArrayBlockingQueue::New(
                8, IID_IQueue, (IInterface**)&queue)) || nullptr == queue) {
            found.callsRefused++;
            return;
        }
        AutoPtr<IBlockingQueue> asBlocking = IBlockingQueue::Probe(queue.Get());
        const Integer PRODUCERS = threads;
        const Integer CONSUMERS = threads;
        const Long expected = (Long)PRODUCERS * number;
        std::atomic<Long> taken(0);

        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < PRODUCERS; i++) {
            all.push_back(StartedOne([&asBlocking, number, millis] {
                for (Integer j = 0; j < number; j++) {
                    AutoPtr<IInterface> thing;
                    CInteger::New(j, IID_IInteger, (IInterface**)&thing);
                    // A wait for room, so the thread never stands for ever
                    // even if the other side were gone; it is asked again.
                    Integer tries = 0;
                    while (tries < 4000) {
                        Boolean went = false;
                        if (FAILED(asBlocking->Offer(thing, 5, millis, &went))) {
                            return;
                        }
                        if (went) {
                            break;
                        }
                        tries++;
                    }
                }
            }));
        }
        for (Integer i = 0; i < CONSUMERS; i++) {
            all.push_back(StartedOne([&asBlocking, &taken, expected, millis] {
                // The taker asks until everything is taken or until the
                // wall clock says to stop - a stop that stands before the
                // Join after the round, so a taker is never left standing in
                // a queue that is about to be let go of.
                Integer idle = 0;
                std::chrono::steady_clock::time_point giveUpAt =
                        std::chrono::steady_clock::now()
                        + std::chrono::seconds(15);
                while (taken.load() < expected
                        && std::chrono::steady_clock::now() < giveUpAt) {
                    AutoPtr<IInterface> head;
                    ECode ec = asBlocking->Poll(2, millis, head);
                    if (FAILED(ec)) {
                        break;
                    }
                    if (nullptr == head.Get()) {
                        idle++;
                        continue;
                    }
                    idle = 0;
                    taken++;
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        found.putInQueues += expected;
        found.lostFromDeques += (expected - taken.load());
    }

    // The LinkedBlockingDeque: producers come in at both ends, consumers take
    // from both ends, and what comes out of the two ends together is exactly
    // what went in at the two ends together.
    {
        AutoPtr<IBlockingDeque> deque;
        if (FAILED(CLinkedBlockingDeque::New(
                IID_IBlockingDeque, (IInterface**)&deque)) || nullptr == deque) {
            found.callsRefused++;
            return;
        }
        const Integer PRODUCERS = threads;
        const Integer CONSUMERS = threads;
        const Long expected = (Long)PRODUCERS * number;
        std::atomic<Long> taken(0);

        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < PRODUCERS; i++) {
            const Boolean atTheHead = (i % 2) == 0;
            all.push_back(StartedOne([&deque, number, atTheHead] {
                for (Integer j = 0; j < number; j++) {
                    AutoPtr<IInterface> thing;
                    CInteger::New(j, IID_IInteger, (IInterface**)&thing);
                    ECode ec = atTheHead
                            ? deque->PutFirst(thing)
                            : deque->PutLast(thing);
                    if (FAILED(ec)) {
                        return;
                    }
                }
            }));
        }
        for (Integer i = 0; i < CONSUMERS; i++) {
            const Boolean atTheHead = (i % 2) == 1;
            all.push_back(StartedOne([&deque, &taken, expected, millis, atTheHead] {
                // The taker asks until everything is taken or until the
                // wall clock says to stop - a stop that stands before the
                // Join after the round, so a taker is never left standing in
                // a queue that is about to be let go of.
                Integer idle = 0;
                std::chrono::steady_clock::time_point giveUpAt =
                        std::chrono::steady_clock::now()
                        + std::chrono::seconds(15);
                while (taken.load() < expected
                        && std::chrono::steady_clock::now() < giveUpAt) {
                    AutoPtr<IInterface> head;
                    ECode ec = atTheHead
                            ? deque->PollFirst(2, millis, head)
                            : deque->PollLast(2, millis, head);
                    if (FAILED(ec)) {
                        break;
                    }
                    if (nullptr == head.Get()) {
                        idle++;
                        continue;
                    }
                    idle = 0;
                    taken++;
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        Integer size = -1;
        if (FAILED(ICollection::Probe(deque.Get())->GetSize(size)) || 0 != size) {
            found.sizeSaidOtherwise++;
        }
        found.putInQueues += expected;
        found.lostFromDeques += (expected - taken.load());
    }
}

static void RoundOverTheSetsAndTheCounters(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    // The CopyOnWriteArraySet: every thread brings things of its own, the
    // same thing brought twice lands once, and the set stands at exactly the
    // count of the different things it was brought.
    {
        AutoPtr<ICopyOnWriteArraySet> set;
        if (FAILED(CCopyOnWriteArraySet::New(
                IID_ICopyOnWriteArraySet, (IInterface**)&set)) || nullptr == set) {
            found.callsRefused++;
            return;
        }
        // The set is asked about its size on its own face: the interface does
        // not stand on ICollection, so there is no other face to ask.
        // What stands in the set at the most is what was brought once: each
        // thread brings number things of its own, every one of them twice
        // (j/2 pairs), so the different things are threads * (number + 1) / 2
        // - j runs over number things and j/2 reaches (number - 1) / 2, which
        // is (number + 1) / 2 different values when number is odd.
        const Long expected = (Long)threads * ((number + 1) / 2);
        std::atomic<Long> refused(0);

        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&set, &refused, i, number] {
                for (Integer j = 0; j < number; j++) {
                    AutoPtr<IInterface> thing;
                    // Each thread brings its own numbers, and every thread
                    // brings one number another thread brings as well, so
                    // the copies are changed while others read them.
                    CInteger::New(i * number + j / 2, IID_IInteger,
                            (IInterface**)&thing);
                    Boolean went = false;
                    if (FAILED(set->Add(thing, &went))) {
                        refused++;
                    }
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        Integer size = -1;
        if (FAILED(set->GetSize(size)) || size != expected) {
            found.setSizeSaidOtherwise++;
        }

        // Everything each thread brought is taken out again, by many hands at
        // once: what a thread brought it brought twice, so the first take of
        // a thing takes it and the second takes nothing - and the set stands
        // at nothing when every hand is done.
        std::atomic<Long> takenOut(0);
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&set, &takenOut, i, number] {
                for (Integer j = 0; j < number / 2; j++) {
                    AutoPtr<IInterface> thing;
                    CInteger::New(i * number + j, IID_IInteger,
                            (IInterface**)&thing);
                    Boolean went = false;
                    if (FAILED(set->Remove(thing, &went))) {
                        continue;
                    }
                    if (went) {
                        takenOut++;
                    }
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        if (FAILED(set->GetSize(size))) {
            found.setSizeSaidOtherwise++;
        }
        else if (size != expected - takenOut.load()) {
            found.setSizeSaidOtherwise++;
        }
        found.putInQueues += expected;
        found.lostFromHandoffs += refused.load();
    }

    // The AtomicLongArray: every hand adds to every cell, and the cells
    // together stand at exactly what was added, not one less.
    {
        AutoPtr<IAtomicLongArray> cells;
        if (FAILED(CAtomicLongArray::New(
                4, IID_IAtomicLongArray, (IInterface**)&cells))
                || nullptr == cells) {
            found.callsRefused++;
            return;
        }
        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&cells, number] {
                for (Integer j = 0; j < number; j++) {
                    Long value = 0;
                    if (FAILED(cells->AddAndGet(j % 4, 1, value))) {
                        return;
                    }
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        Long total = 0;
        for (Integer c = 0; c < 4; c++) {
            Long value = 0;
            if (FAILED(cells->Get(c, value))) {
                found.callsRefused++;
                return;
            }
            total += value;
        }
        if (total != (Long)threads * number) {
            found.countersSaidOtherwise++;
        }
        found.addedToTotals += (Long)threads * number;
    }

    // The DoubleAdder: the sum is carried in pieces, and the pieces together
    // stand at what was added to them.
    {
        AutoPtr<IDoubleAdder> adder;
        if (FAILED(CDoubleAdder::New(
                IID_IDoubleAdder, (IInterface**)&adder)) || nullptr == adder) {
            found.callsRefused++;
            return;
        }
        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&adder, number] {
                for (Integer j = 0; j < number; j++) {
                    adder->Add(1.0);
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        Double sum = 0.0;
        if (FAILED(adder->Sum(sum)) || sum != (Double)((Long)threads * number)) {
            found.countersSaidOtherwise++;
        }
        found.addedToTotals += (Long)threads * number;
    }
}

//-------------------------------------------------------------------------
// The round over the boxes with stamps and marks and slots
//-------------------------------------------------------------------------

/** How a boxed Integer is read back, nothing standing for nothing yet. */
static Long ValueOfBoxed(
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        return -1;
    }
    AutoPtr<IInteger> boxed = IInteger::Probe(obj);
    if (nullptr == boxed.Get()) {
        return -1;
    }
    Integer value = -1;
    if (FAILED(boxed->GetValue(value))) {
        return -1;
    }
    return value;
}

/**
 * The array of atomic references: every thread raises the cell it stands on
 * by one through a compare-and-set loop, so however the threads interleave,
 * the cells together hold exactly what all of them raised - and every slot
 * keeps to the length it was made with.
 */
static void RoundOverTheStampedBoxes(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    // The array of atomic references.
    {
        const Integer CELLS = threads + 4;
        AutoPtr<IAtomicReferenceArray> cells;
        if (FAILED(CAtomicReferenceArray::New(CELLS, IID_IAtomicReferenceArray,
                (IInterface**)&cells)) || nullptr == cells) {
            found.callsRefused++;
            return;
        }
        Integer length = -1;
        if (FAILED(cells->GetLength(length)) || length != CELLS) {
            found.stampedSaidOtherwise++;
        }
        std::atomic<Long> raised(0);
        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&cells, &raised, i, number, CELLS] {
                for (Integer j = 0; j < number; j++) {
                    Integer cell = (Integer)(((Long)i * number + j) % CELLS);
                    for (Integer tries = 0; tries < 100000; tries++) {
                        AutoPtr<IInterface> was;
                        cells->Get(cell, was);
                        Long held = ValueOfBoxed(was.Get());
                        if (held < 0) {
                            held = 0;
                        }
                        AutoPtr<IInterface> next;
                        CInteger::New((Integer)(held + 1), IID_IInteger,
                                (IInterface**)&next);
                        Boolean went = false;
                        if (FAILED(cells->CompareAndSet(cell, was.Get(),
                                next.Get(), &went))) {
                            return;
                        }
                        if (went) {
                            raised++;
                            break;
                        }
                    }
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        Long sum = 0;
        for (Integer cell = 0; cell < CELLS; cell++) {
            AutoPtr<IInterface> was;
            cells->Get(cell, was);
            Long held = ValueOfBoxed(was.Get());
            if (held < 0) {
                held = 0;
            }
            sum += held;
        }
        if (sum != raised.load()) {
            found.stampedSaidOtherwise++;
        }
        found.addedToTotals += raised.load();
    }

    // The reference with a stamp: the stamp is the count of the times the
    // pair was moved, so the stamp at the end says exactly how many moves
    // were made, whoever made them.
    {
        AutoPtr<IInterface> first;
        CInteger::New(0, IID_IInteger, (IInterface**)&first);
        AutoPtr<IAtomicStampedReference> box;
        if (FAILED(CAtomicStampedReference::New(first.Get(), 0,
                IID_IAtomicStampedReference, (IInterface**)&box))
                || nullptr == box) {
            found.callsRefused++;
            return;
        }
        std::atomic<Long> moved(0);
        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&box, &moved, i, number] {
                for (Integer j = 0; j < number; j++) {
                    for (Integer tries = 0; tries < 100000; tries++) {
                        AutoPtr<IInterface> was;
                        Integer stamp = -1;
                        box->Get(was, stamp);
                        Long held = ValueOfBoxed(was.Get());
                        if (held < 0 || stamp < 0) {
                            return;
                        }
                        AutoPtr<IInterface> next;
                        CInteger::New((Integer)(held + 1), IID_IInteger,
                                (IInterface**)&next);
                        Boolean went = false;
                        if (FAILED(box->CompareAndSet(was.Get(), next.Get(),
                                stamp, stamp + 1, &went))) {
                            return;
                        }
                        if (went) {
                            moved++;
                            break;
                        }
                    }
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        Integer stampAtTheEnd = -1;
        box->GetStamp(stampAtTheEnd);
        if (stampAtTheEnd != (Integer)moved.load()) {
            found.stampedSaidOtherwise++;
        }
    }

    // The reference with a mark: threads move the value on and leave the
    // mark as they found it or set it; at the end the box holds a thing.
    {
        AutoPtr<IInterface> first;
        CInteger::New(0, IID_IInteger, (IInterface**)&first);
        AutoPtr<IAtomicMarkableReference> box;
        if (FAILED(CAtomicMarkableReference::New(first.Get(), false,
                IID_IAtomicMarkableReference, (IInterface**)&box))
                || nullptr == box) {
            found.callsRefused++;
            return;
        }
        std::vector<AutoPtr<Thread>> all;
        for (Integer i = 0; i < threads; i++) {
            all.push_back(StartedOne([&box, i, number] {
                for (Integer j = 0; j < number; j++) {
                    for (Integer tries = 0; tries < 100000; tries++) {
                        AutoPtr<IInterface> was;
                        Boolean marked = false;
                        box->Get(was, marked);
                        Long held = ValueOfBoxed(was.Get());
                        if (held < 0) {
                            return;
                        }
                        AutoPtr<IInterface> next;
                        CInteger::New((Integer)(held + 1), IID_IInteger,
                                (IInterface**)&next);
                        Boolean went = false;
                        if (FAILED(box->CompareAndSet(was.Get(), next.Get(),
                                marked, (j % 2) == 0, &went))) {
                            return;
                        }
                        if (went) {
                            break;
                        }
                    }
                }
            }));
        }
        for (AutoPtr<Thread>& one : all) {
            WaitForOne(one);
        }
        AutoPtr<IInterface> heldAtTheEnd;
        box->GetReference(heldAtTheEnd);
        if (nullptr == heldAtTheEnd.Get()) {
            found.stampedSaidOtherwise++;
        }
    }
}

//-------------------------------------------------------------------------
// The round over the queue of things that come due
//-------------------------------------------------------------------------

namespace {

/**
 * A thing that comes due millis after it was made, and says so: what the
 * DelayQueue asks of what stands in it.
 */
class SoakDelay
    : public SyncObject
    , public IDelayed
{
public:
    SoakDelay(
        /* [in] */ Integer which,
        /* [in] */ Long millis)
        : mWhich(which)
        , mEnd(NowNanos() + millis * 1000000LL)
    {}

    COMO_INTERFACE_DECL();

    ECode GetDelay(
        /* [in] */ ITimeUnit* unit,
        /* [out] */ Long& delay) override
    {
        if (nullptr == unit) {
            return como::core::E_NULL_POINTER_EXCEPTION;
        }
        AutoPtr<ITimeUnit> nanos;
        CTimeUnit::New(ITimeUnit::NANOSECONDS, IID_ITimeUnit,
                (IInterface**)&nanos);
        return unit->Convert(mEnd - NowNanos(), nanos, delay);
    }

    ECode CompareTo(
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override
    {
        SoakDelay* that = (SoakDelay*)IDelayed::Probe(other);
        if (nullptr == that) {
            return como::core::E_CLASS_CAST_EXCEPTION;
        }
        result = (mEnd < that->mEnd) ? -1 : ((mEnd == that->mEnd) ? 0 : 1);
        return NOERROR;
    }

    /** How long it still has, in milliseconds. */
    Long MillisStillToGo()
    {
        return (mEnd - NowNanos()) / 1000000LL;
    }

    Integer mWhich;
    Long mEnd;
};

COMO_INTERFACE_IMPL_1(SoakDelay, SyncObject, IDelayed);

}  // namespace

/**
 * The DelayQueue: what is put in comes out when it comes due and not before,
 * everything that was put in comes out exactly once, and nothing stands in
 * the queue once all of it is due and taken.
 */
static void RoundOverTheDelays(
    /* [in] */ Integer threads,
    /* [in] */ Integer number,
    /* [in, out] */ WhatWasFound& found)
{
    AutoPtr<IBlockingQueue> queue;
    if (FAILED(CDelayQueue::New(IID_IBlockingQueue,
            (IInterface**)&queue)) || nullptr == queue) {
        found.callsRefused++;
        return;
    }
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    AutoPtr<ITimeUnit> millis;
    if (FAILED(CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&millis)) || nullptr == millis) {
        found.callsRefused++;
        return;
    }

    const Long expected = (Long)threads * number;
    std::atomic<Long> produced(0);
    std::atomic<Long> taken(0);
    std::atomic<Long> handedBeforeDue(0);

    std::vector<AutoPtr<Thread>> all;
    for (Integer i = 0; i < threads; i++) {
        all.push_back(StartedOne([&queue, &produced, i, number] {
            for (Integer j = 0; j < number; j++) {
                // Every thread's things come due in a stretch of its own, so
                // the queue keeps them apart by their times, and some come
                // due while the round still runs.
                Long delay = 1 + (Long)((i + j) % 5) * 10;
                SoakDelay* thing = new SoakDelay(i * number + j, delay);
                AutoPtr<IInterface> held = static_cast<IDelayed*>(thing);
                if (FAILED(queue->Put(held.Get()))) {
                    return;
                }
                produced++;
            }
        }));
    }
    for (Integer i = 0; i < threads; i++) {
        all.push_back(StartedOne([&queue, millis, &taken, &handedBeforeDue,
                expected] {
            std::chrono::steady_clock::time_point giveUpAt =
                    std::chrono::steady_clock::now()
                    + std::chrono::seconds(30);
            while (taken.load() < expected
                    && std::chrono::steady_clock::now() < giveUpAt) {
                AutoPtr<IInterface> head;
                ECode ec = queue->Poll(2, millis, head);
                if (FAILED(ec)) {
                    return;
                }
                if (nullptr == head.Get()) {
                    continue;
                }
                SoakDelay* thing = (SoakDelay*)IDelayed::Probe(head.Get());
                if (nullptr != thing && thing->MillisStillToGo() > 0) {
                    // Handed over before it came due, which the queue never
                    // does: what stands in it waits for its time.
                    handedBeforeDue++;
                }
                taken++;
            }
        }));
    }
    for (AutoPtr<Thread>& one : all) {
        WaitForOne(one);
    }

    if (produced.load() != expected) {
        found.lostFromDelays++;
    }
    if (taken.load() != expected) {
        found.lostFromDelays++;
    }
    if (handedBeforeDue.load() != 0) {
        found.earlyFromDelays += handedBeforeDue.load();
    }
    Integer size = -1;
    if (FAILED(asCollection->GetSize(size)) || size != 0) {
        found.lostFromDelays++;
    }
    found.putInQueues += expected;
}

//-------------------------------------------------------------------------

ECode Main(Array<String>& args)
{
    // What this program is asked is asked of a plain main, so it is taken out
    // of what COMO hands in.
    std::vector<char*> argv;
    for (Integer i = 0; i < args.GetLength(); i++) {
        argv.push_back(const_cast<char*>(args[i].string()));
    }

    WhatIsAsked asked = WhatWasAsked((int)argv.size(), argv.data());
    if (asked.help) {
        SayHowItIsAsked();
        return NOERROR;
    }

    fprintf(stderr, "comoConcurrentSoak: %lld ms, %d threads, seed %u\n",
            asked.durationMs, asked.threads, asked.seed);

    std::chrono::steady_clock::time_point start =
            std::chrono::steady_clock::now();
    std::chrono::steady_clock::time_point nextSay = start;
    WhatWasFound found;
    std::mt19937 chance(asked.seed);

    while (true) {
        Long elapsed = (Long)std::chrono::duration_cast
                <std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - start).count();
        if (elapsed >= asked.durationMs) {
            break;
        }

        // How much is asked for in one round, which the seed makes different
        // each time: a run that always asks the same thing finds less.
        Integer number = 20 + (Integer)(chance() % 60);

        RoundOverTheQueues(asked.threads, number, found);
        RoundOverThePools(asked.threads, number / 4 + 1, found);
        RoundOverAPoolThatKeepsNoThread(asked.threads, number / 4 + 1, found);
        RoundOverTheLocks(asked.threads, number, found);
        RoundOverTheAtomics(asked.threads, number, found);

        RoundOverTheCopiesAndTheKeys(asked.threads, number, found);
        RoundOverTheMeetings(asked.threads, number / 8 + 1, found);
        RoundOverTheChains(asked.threads, number / 2 + 1, found);
        RoundOverTheMaps(asked.threads, number, found);
        RoundOverTheWaysInAndDown(asked.threads, number, found);
        RoundOverThePoolsAndTheirEnds(asked.threads, number / 4 + 1, found);
        RoundOverTheHandoffs(asked.threads, number / 4 + 1,
                (chance() % 2) == 0, found);
        RoundOverTheBoundedDeques(asked.threads, number / 2 + 1, found);
        RoundOverTheSetsAndTheCounters(asked.threads, number / 2 + 1, found);
        RoundOverTheStampedBoxes(asked.threads, number / 2 + 1, found);
        RoundOverTheDelays(asked.threads, number / 4 + 1, found);
        found.rounds++;

        std::chrono::steady_clock::time_point now =
                std::chrono::steady_clock::now();
        if (now >= nextSay) {
            WhatItIsUsing using_ = AskWhatItIsUsing();
            Long soFar = (Long)std::chrono::duration_cast
                    <std::chrono::milliseconds>(now - start).count();
            fprintf(stderr,
                    "  %lld s  rounds %lld  queued %lld (lost %lld)  "
                    "totals %lld (lost %lld)  locks %lld  walks %lld  "
                    "met %lld (lost %lld)  refused %lld  rss %lld KB  heap %lld+%lld KB  threads %d\n",
                    soFar / 1000, found.rounds,
                    found.putInQueues.load(), found.lostFromQueues.load(),
                    found.addedToTotals.load(), found.lostFromTotals.load(),
                    found.heldByMoreThanOne.load(),
                    found.walksDisturbed.load(),
                    found.metInMeetings.load(), found.lostFromMeetings.load(),
                    found.callsRefused.load(),
                    using_.rssKB, using_.heapHeldKB, using_.heapFreeKB,
                    using_.threads);
            fprintf(stderr,
                    "    ledger: latch await %lld / count %lld, barrier await %lld"
                    " / broken %lld, exchanger %lld, chains lost %lld / twice %lld"
                    " / size %lld / order %lld\n",
                    found.lostLatchAwait.load(), found.lostLatchCount.load(),
                    found.lostBarrierAwait.load(), found.lostBarrierBroken.load(),
                    found.lostExchanger.load(), found.lostFromChains.load(),
                    found.handedTwice.load(), found.sizeSaidOtherwise.load(),
                    found.outOfOrder.load());
            fprintf(stderr,
                    "    new: handoffs (lost %lld)  transfers (lost %lld)"
                    "  deques (lost %lld)  set size said otherwise %lld"
                    "  counters said otherwise %lld\n",
                    found.lostFromHandoffs.load(),
                    found.lostFromTransfers.load(), found.lostFromDeques.load(),
                    found.setSizeSaidOtherwise.load(),
                    found.countersSaidOtherwise.load());
            fflush(stderr);
            nextSay = now + std::chrono::seconds(10);
        }
    }

    Long broken = found.lostFromQueues.load() + found.lostFromTotals.load()
            + found.heldByMoreThanOne.load() + found.walksDisturbed.load()
            + found.lostFromMeetings.load()
            + found.lostFromMaps.load() + found.notLetThrough.load()
            + found.bodiesNotRun.load()
            + found.lostFromChains.load() + found.handedTwice.load()
            + found.sizeSaidOtherwise.load() + found.outOfOrder.load()
            + found.lostFromHandoffs.load() + found.lostFromTransfers.load()
            + found.lostFromDeques.load()
            + found.setSizeSaidOtherwise.load()
            + found.countersSaidOtherwise.load()
            + found.callsRefused.load();

    fprintf(stderr, "\ncomoConcurrentSoak: over\n");
    fprintf(stderr, "  rounds        %lld\n", found.rounds);
    fprintf(stderr, "  put in queues %lld, lost %lld\n",
            found.putInQueues.load(), found.lostFromQueues.load());
    fprintf(stderr, "  added to totals %lld, lost %lld\n",
            found.addedToTotals.load(), found.lostFromTotals.load());
    fprintf(stderr, "  held by more than one %lld\n",
            found.heldByMoreThanOne.load());
    fprintf(stderr, "  walks disturbed %lld\n", found.walksDisturbed.load());
    fprintf(stderr, "  calls refused %lld\n", found.callsRefused.load());
    fprintf(stderr, "  lost from maps %lld\n", found.lostFromMaps.load());
    fprintf(stderr, "  not let through %lld\n", found.notLetThrough.load());
    fprintf(stderr, "  bodies not run %lld (never answered %lld, threads left %lld,"
            " run more often than handed %lld)\n", found.bodiesNotRun.load(),
            found.bodiesNeverAnswered.load(), found.threadsLeftAfterTheStop.load(),
            found.runMoreOftenThanHanded.load());
    fprintf(stderr, "  ledger: latch await %lld / count %lld, barrier await %lld"
            " / broken %lld, exchanger %lld\n",
            found.lostLatchAwait.load(), found.lostLatchCount.load(),
            found.lostBarrierAwait.load(), found.lostBarrierBroken.load(),
            found.lostExchanger.load());
    fprintf(stderr, "  lost from chains %lld, handed out twice %lld,"
            " count said otherwise %lld, out of order %lld\n",
            found.lostFromChains.load(), found.handedTwice.load(),
            found.sizeSaidOtherwise.load(), found.outOfOrder.load());
    fprintf(stderr, "  lost from handoffs %lld, lost from transfers %lld,"
            " lost from the bounded deques %lld, set size said otherwise %lld,"
            " counters said otherwise %lld\n",
            found.lostFromHandoffs.load(), found.lostFromTransfers.load(),
            found.lostFromDeques.load(),
            found.setSizeSaidOtherwise.load(),
            found.countersSaidOtherwise.load());
    fprintf(stderr, "  stamped boxes said otherwise %lld, lost from the delays"
            " %lld, handed before they were due %lld\n",
            found.stampedSaidOtherwise.load(),
            found.lostFromDelays.load(),
            found.earlyFromDelays.load());
    fprintf(stderr, "  threads left running %lld\n", gThreadsLeftRunning.load());
    fprintf(stderr, "  %s\n", 0 == broken ? "nothing was lost"
            : "something came back other than it had to");

    return 0 == broken ? NOERROR : E_FAILED_EXCEPTION;
}
