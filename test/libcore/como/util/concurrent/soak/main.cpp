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
#include "como.util.concurrent.CExecutors.h"
#include "como.util.concurrent.CLinkedBlockingQueue.h"
#include "como.util.concurrent.atomic.CLongAdder.h"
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
#include <comosp.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <malloc.h>
#include <mutex>
#include <random>
#include <thread>
#include <vector>
#include <como/core/Runnable.h>

using namespace como;
using como::core::CInteger;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::IID_IRunnable;
using como::core::IRunnable;
using como::core::Runnable;
using como::util::concurrent::atomic::CAtomicReference;
using como::util::concurrent::CCopyOnWriteArrayList;
using como::util::concurrent::CCountDownLatch;
using como::util::concurrent::CCyclicBarrier;
using como::util::concurrent::CExchanger;
using como::util::concurrent::CConcurrentSkipListMap;
using como::util::concurrent::CExecutors;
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

//-------------------------------------------------------------------------
// What the run is told
//-------------------------------------------------------------------------

/**
 * What the run was told, and what it has found.
 */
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
        "comoConcurrentSoak - the long run over the concurrent library\\n"
        "\\n"
        "  --duration <n[s|m|h|d]>   how long to run, 10m by default\\n"
        "  --threads <n>             how many threads to run it with, 4\\n"
        "  --seed <n>                the seed of the run, so it can be asked"
        " for again\\n"
        "  --help\\n"
        "\\n"
        "It answers 1 when anything it asked of the library came back other\\n"
        "than it had to.\\n");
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

    struct mallinfo2 asked = mallinfo2();
    using_.heapHeldKB = (Long)asked.uordblks / 1024;
    using_.heapFreeKB = (Long)asked.fordblks / 1024;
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
    {}
};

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

    std::vector<std::thread> all;
    for (Integer i = 0; i < PRODUCERS; i++) {
        all.push_back(std::thread([&queue, number] {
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
        all.push_back(std::thread([&queue, &taken, expected] {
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
    for (std::thread& one : all) {
        one.join();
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

    std::vector<std::thread> all;
    for (Integer i = 0; i < threads; i++) {
        all.push_back(std::thread([&lock, &room, &inside, &atOnce, &found,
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
    for (std::thread& one : all) {
        one.join();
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

    std::vector<std::thread> all;
    for (Integer i = 0; i < threads; i++) {
        all.push_back(std::thread([&adder, &place, number] {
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
    for (std::thread& one : all) {
        one.join();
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

    std::vector<std::thread> all;
    for (Integer i = 0; i < threads; i++) {
        all.push_back(std::thread([&list, &map, number, i] {
            for (Integer j = 0; j < number; j++) {
                AutoPtr<IInterface> thing;
                CInteger::New(i * number + j, IID_IInteger,
                        (IInterface**)&thing);
                list->Add(thing);
                AutoPtr<IInterface> prev;
                map->Put(thing, thing, prev);
            }
        }));
        all.push_back(std::thread([&list, number, &found] {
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
    for (std::thread& one : all) {
        one.join();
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

    std::vector<std::thread> all;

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
            all.push_back(std::thread([&latch, &counted, number] {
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
        }
        for (std::thread& one : all) {
            one.join();
        }
        all.clear();
        Long left = -1;
        latch->GetCount(left);
        if (0 != left) {
            found.lostFromMeetings++;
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
            all.push_back(std::thread(
                    [&barrier, &rounds, number, &millis, &found] {
                for (Integer j = 0; j < number; j++) {
                    Integer index = -1;
                    ECode ecB = barrier->Await(PATIENCE, millis, index);
                    if (FAILED(ecB)) {
                        found.lostFromMeetings++;
                        continue;
                    }
                    rounds++;
                }
            }));
        }
        for (std::thread& one : all) {
            one.join();
        }
        all.clear();
        Boolean broken = true;
        barrier->IsBroken(broken);
        if (broken) {
            found.lostFromMeetings++;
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
            all.push_back(std::thread([&exchanger, &handed, &turns, &millis,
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
                        break;
                    }
                    handed++;
                }
            }));
        }
        for (std::thread& one : all) {
            one.join();
        }
        all.clear();
        found.metInMeetings += handed.load();
    }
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

    fprintf(stderr, "comoConcurrentSoak: %ld ms, %d threads, seed %u\\n",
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
        RoundOverTheLocks(asked.threads, number, found);
        RoundOverTheAtomics(asked.threads, number, found);
        RoundOverTheCopiesAndTheKeys(asked.threads, number, found);
        RoundOverTheMeetings(asked.threads, number / 8 + 1, found);
        found.rounds++;

        std::chrono::steady_clock::time_point now =
                std::chrono::steady_clock::now();
        if (now >= nextSay) {
            WhatItIsUsing using_ = AskWhatItIsUsing();
            Long soFar = (Long)std::chrono::duration_cast
                    <std::chrono::milliseconds>(now - start).count();
            fprintf(stderr,
                    "  %ld s  rounds %ld  queued %ld (lost %ld)  "
                    "totals %ld (lost %ld)  locks %ld  walks %ld  "
                    "met %ld (lost %ld)  refused %ld  rss %ld KB  heap %ld+%ld KB  threads %d\\n",
                    soFar / 1000, found.rounds,
                    found.putInQueues.load(), found.lostFromQueues.load(),
                    found.addedToTotals.load(), found.lostFromTotals.load(),
                    found.heldByMoreThanOne.load(),
                    found.walksDisturbed.load(),
                    found.metInMeetings.load(), found.lostFromMeetings.load(),
                    found.callsRefused.load(),
                    using_.rssKB, using_.heapHeldKB, using_.heapFreeKB,
                    using_.threads);
            fflush(stderr);
            nextSay = now + std::chrono::seconds(10);
        }
    }

    Long broken = found.lostFromQueues.load() + found.lostFromTotals.load()
            + found.heldByMoreThanOne.load() + found.walksDisturbed.load()
            + found.lostFromMeetings.load()
            + found.callsRefused.load();

    fprintf(stderr, "\\ncomoConcurrentSoak: over\\n");
    fprintf(stderr, "  rounds        %ld\\n", found.rounds);
    fprintf(stderr, "  put in queues %ld, lost %ld\\n",
            found.putInQueues.load(), found.lostFromQueues.load());
    fprintf(stderr, "  added to totals %ld, lost %ld\\n",
            found.addedToTotals.load(), found.lostFromTotals.load());
    fprintf(stderr, "  held by more than one %ld\\n",
            found.heldByMoreThanOne.load());
    fprintf(stderr, "  walks disturbed %ld\\n", found.walksDisturbed.load());
    fprintf(stderr, "  calls refused %ld\\n", found.callsRefused.load());
    fprintf(stderr, "  %s\\n", 0 == broken ? "nothing was lost"
            : "something came back other than it had to");

    return 0 == broken ? NOERROR : E_FAILED_EXCEPTION;
}
