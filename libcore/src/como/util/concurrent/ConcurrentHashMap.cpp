//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#include "innerdef.h"
#include "como/core/AutoLock.h"
#include "como/core/CStringBuilder.h"
#include "como/core/CThread.h"
#include "como/core/Math.h"
#include "como/core/NativeAtomic.h"
#include "como/core/Runtime.h"
#include "como/util/Arrays.h"
#include "como/util/concurrent/ConcurrentHashMap.h"
#include <como/util/ElementEquals.h>
#include "como/util/concurrent/Helpers.h"
#include "como/util/concurrent/ThreadLocalRandom.h"
#include "como/util/concurrent/locks/LockSupport.h"
#include "como.core.IComparable.h"
#include "como.core.IInteger.h"
#include "como.core.IRuntime.h"
#include "como.core.IStringBuilder.h"
#include "como.util.IIterator.h"
#include "como.util.ISet.h"
#include <comolog.h>
#include <atomic>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>
#if defined(__SANITIZE_ADDRESS__)
#include <pthread.h>
#include <sanitizer/asan_interface.h>
#include <unordered_map>
#include <cstdio>
#include <cstring>
#endif

using como::core::AutoLock;
using como::core::CStringBuilder;
using como::core::CThread;
using como::core::IComparable;
using como::core::IID_IStringBuilder;
using como::core::IInteger;
using como::core::IRuntime;
using como::core::IStringBuilder;
using como::core::Math;
using como::core::Runtime;
using como::io::IID_ISerializable;
using como::util::concurrent::locks::LockSupport;

namespace como {
namespace util {
namespace concurrent {

static const InterfaceID IID_ForwardingNode = {
    {0x60a47a03, 0x2ec4, 0x48ed, 0x9e61, {0x73, 0x7d, 0xce, 0xe3, 0x1b, 0x02}}, &CID_libcore};
static const InterfaceID IID_ReservationNode = {
    {0xf29f2849, 0xecbb, 0x42c1, 0x9e1e, {0xbe, 0x8e, 0xfb, 0xc6, 0xf7, 0x8a}}, &CID_libcore};
static const InterfaceID IID_TreeBin = {
    {0xd0cca191, 0x9e15, 0x48d4, 0xb94a, {0xfb, 0x28, 0x89, 0x2e, 0x45, 0xa9}}, &CID_libcore};

COMO_INTERFACE_IMPL_4(ConcurrentHashMap, SyncObject, IConcurrentHashMap, IConcurrentMap, IMap,
                      ISerializable);

static Integer AcquireNCPU()
{
    AutoPtr<IRuntime> r;
    Runtime::GetRuntime(&r);
    Integer ncpu;
    r->AvailableProcessors(ncpu);
    return ncpu;
}

Integer ConcurrentHashMap::GetNCPU()
{
    static const Integer NCPU = AcquireNCPU();
    return NCPU;
}

Integer ConcurrentHashMap::TableSizeFor(
    /* [in] */ Integer c)
{
    Integer n = c - 1;
    n |= ((UInteger)n) >> 1;
    n |= ((UInteger)n) >> 2;
    n |= ((UInteger)n) >> 4;
    n |= ((UInteger)n) >> 8;
    n |= ((UInteger)n) >> 16;
    return (n < 0) ? 1 : (n >= MAXIMUM_CAPACITY) ? MAXIMUM_CAPACITY : n + 1;
}

Integer ConcurrentHashMap::CompareComparables(
    /* [in] */ IInterface* k,
    /* [in] */ IInterface* x)
{
    if (nullptr == x)
        return 0;

    Integer result;
    IComparable::Probe(k)->CompareTo(x, result);
    return result;
}

namespace {

/**
 * Where a node goes when a table slot lets go of it.
 *
 * Taking a node out of a slot is two steps - read the raw pointer out of the
 * slot, then add a reference to it - and nothing holds those two steps
 * together. If the slot drops its own reference in between, the second step
 * adds a reference to memory that has already been freed. So a slot never
 * drops the reference straight away: whoever takes the node out of the slot
 * hands the reference the slot was holding over to this place, and here it is
 * dropped once no reader can still be between those two steps.
 *
 * Whether any reader is between them is answered with one counter and one
 * epoch rather than a register per thread, because the stretch is only a few
 * instructions long and never blocks: a reader that has read a pointer but
 * has not yet added its reference is still inside a NodeReadGuard, so the
 * counter is not zero and the epoch cannot move past the number that was
 * written down when the node was retired here.
 */
#if defined(__SANITIZE_ADDRESS__)
/**
 * A ledger of the tables of this map, kept only in sanitizer builds: every
 * hand-over, every read, every release through the limbo, with the count as
 * it stood and the thread that did it. When the sanitizer stops the process
 * the whole life of the last table touched is printed, so that the one
 * release too many - the one that lets a table go while somebody still
 * holds it - can be read straight off the page instead of guessed at.
 */
struct TableLedgerEvent
{
    int cnt;
    int expected;
    const char* op;
    unsigned long tid;
};

/**
 * How each kind of event the probe in comoarray.h reports moves the count
 * of a buffer. A move of an array from one variable to another and the
 * plain notes this file makes of its own moves touch nothing. The count
 * is read after a take and before a drop, which is why the two sides of
 * the check below are taken in that order.
 *
 * Two is not a delta but a fresh start: a buffer that has just been made
 * stands at one and at nothing else.
 */
int DeltaOfOp(
    /* [in] */ const char* op)
{
    if (nullptr != strstr(op, "ctor-alloc")) {
        return 2;
    }
    if ((nullptr != strstr(op, "ctor-copy"))
            || (nullptr != strstr(op, "asgn-take"))) {
        return 1;
    }
    if ((nullptr != strstr(op, "dtor-rel")) || (nullptr != strstr(op, "dtor-free"))
            || (nullptr != strstr(op, "asgn-rel")) || (nullptr != strstr(op, "asgn-free"))
            || (nullptr != strstr(op, "mvasgn-rel"))
            || (nullptr != strstr(op, "mvasgn-free"))) {
        return -1;
    }
    return 0;
}

/**
 * The ledger is made the first time anything asks for it and is never
 * taken apart: during the static construction of this very library arrays
 * are already being made (a factory registers itself by creating an
 * object, metadata is loaded, ...), and the probe can therefore be walked
 * into before this file's own statics would have been built.
 */
struct TableLedger
{
    std::mutex mutex;
    std::unordered_map<void*, std::vector<TableLedgerEvent>> events;

    /**
     * What the count of each buffer has to be, worked out from the
     * events themselves. It is one thing to write down the count and
     * another to be able to say what it should have been: with both, the
     * one event that takes a count somewhere it cannot have got to on
     * its own can be named.
     */
    std::unordered_map<void*, int> expected;
};

TableLedger& TheTableLedger()
{
    static TableLedger* ledger = new TableLedger();
    return *ledger;
}

thread_local void* gLastTableTouched = nullptr;
thread_local const char* gLastTableOp = "";

/**
 * Not zero while this thread is letting go of tables along a road the
 * ledger knows is safe: the limbo's Reclaim (the epoch has said that no
 * reader is out there any more) and the taking apart of a whole map
 * (every thread that used it has been joined by then). A release to
 * nothing along any other road is the one around the epoch, so those are
 * the ones shouted about.
 */
thread_local int gLegitTableDrop = 0;

unsigned long LedgerTid()
{
    return (unsigned long)pthread_self();
}

/**
 * Whether the ledger and the hands write anything down at all. It is off
 * unless it is asked for by name: what it writes down is a diagnosis, and
 * reading a buffer's count is itself a read of that buffer - an instrument
 * left on becomes the thing that stops the process, and stops it somewhere
 * other than the thing being looked for. CHM_TABLE_PROBE in the
 * environment turns the whole of it back on.
 */
Boolean TheTableProbeIsOn()
{
    static std::atomic<int> answer(-1);
    int on = answer.load(std::memory_order_relaxed);
    if (on < 0) {
        on = (nullptr != getenv("CHM_TABLE_PROBE")) ? 1 : 0;
        answer.store(on, std::memory_order_relaxed);
    }
    return (1 == on);
}

void* BufferOf(const Array<ConcurrentHashMap::Node*>& table)
{
    return (void*)table.GetPayload();
}

int CountOfTable(void* payload)
{
    if (nullptr == payload) {
        return -1;
    }
    SharedBuffer* sb = SharedBuffer::GetBufferFromData(payload);
    return *(const volatile int*)(const void*)sb;
}

void MarkLastTable(void* payload, const char* op)
{
    gLastTableTouched = payload;
    gLastTableOp = op;
}

/**
 * One line in the life of a buffer: what the count was read as, what it
 * has to be after this event moves it, who wrote it and on which thread.
 * The two numbers being told apart is the point of the whole ledger - a
 * count that stands somewhere it cannot have got to by the moves that
 * were written down is the release too many, caught in the act instead
 * of at the other end of a crash.
 */
void PushEvent(
    /* [in] */ void* payload,
    /* [in] */ int cnt,
    /* [in] */ int delta,
    /* [in] */ const char* op)
{
    TableLedger& ledger = TheTableLedger();
    std::lock_guard<std::mutex> hold(ledger.mutex);

    int expected;
    auto at = ledger.expected.find(payload);
    if (ledger.expected.end() == at) {
        /** The first thing written down about a buffer is where it stands. */
        expected = cnt;
        ledger.expected[payload] = cnt;
    }
    else {
        expected = at->second;
    }

    if (2 == delta) {
        expected = 1;
        ledger.expected[payload] = 1;
    }
    else if (delta > 0) {
        expected += delta;
        ledger.expected[payload] = expected;
    }
    else {
        /** The drop happens after the count was read, so it is not in it. */
        ledger.expected[payload] = expected + delta;
    }

    std::vector<TableLedgerEvent>& history = ledger.events[payload];
    TableLedgerEvent ev;
    ev.cnt = cnt;
    ev.expected = expected;
    ev.op = op;
    ev.tid = LedgerTid();
    history.push_back(ev);

    if (cnt != expected) {
        fprintf(stderr, "LEDGER-IMBALANCE %p %s cnt=%d expected=%d tid=%lu\n",
                payload, op, cnt, expected, LedgerTid());
    }
}

void NoteTableEvent(
    /* [in] */ void* payload,
    /* [in] */ const char* op)
{
    if (nullptr == payload) {
        return;
    }
    if (! TheTableProbeIsOn()) {
        return;
    }
    /**
     * The count is read here and not by whoever calls: a caller that read
     * it first would be reading the buffer even when nothing is going to
     * be written down, and a read of a buffer that is on its way out is
     * the very thing this instrument exists to point at.
     */
    MarkLastTable(payload, op);
    PushEvent(payload, CountOfTable(payload), 0, op);
}

void DumpTableLedgerOnDeath()
{
    if (! TheTableProbeIsOn()) {
        return;
    }
    void* victim = gLastTableTouched;
    fprintf(stderr, "LEDGER dying op=%s buf=%p tid=%lu\n",
            gLastTableOp, victim, LedgerTid());
    if (nullptr == victim) {
        return;
    }
    TableLedger& ledger = TheTableLedger();
    std::lock_guard<std::mutex> hold(ledger.mutex);
    auto it = ledger.events.find(victim);
    if (ledger.events.end() == it) {
        fprintf(stderr, "LEDGER no history for %p\n", victim);
        return;
    }
    size_t total = it->second.size();
    fprintf(stderr, "LEDGER history %zu events\n", total);
    size_t from = (total > 150) ? (total - 150) : 0;
    for (size_t k = 0; k < total; k++) {
        if ((k >= 6) && (k < from)) {
            continue;
        }
        const TableLedgerEvent& ev = it->second[k];
        fprintf(stderr, "LEDGER %p [%zu] %-13s cnt=%d exp=%d tid=%lu\n",
                victim, k, ev.op, ev.cnt, ev.expected, ev.tid);
    }
}

/**
 * The strong side of the weak hook in comoarray.h. Every counted move on
 * every array in this process lands here; the ones about our own tables
 * are kept, the rest are told apart by one lookup and dropped. A release
 * that would take a table to nothing OUTSIDE the limbo is the one road
 * around the epoch, so it is shouted about the moment it happens.
 */
/** Told apart by where the definition stands, not by the compiler. */
void ShoutAboutTheHandsLeftOnIt(void* payload);

extern "C" void ComoArrayProbe(
    /* [in] */ void* data,
    /* [in] */ const char* op)
{
    if (! TheTableProbeIsOn()) {
        return;
    }
    MarkLastTable(data, op);
    int cnt = CountOfTable(data);
    TableLedger& ledger = TheTableLedger();
    {
        std::lock_guard<std::mutex> hold(ledger.mutex);
        auto it = ledger.events.find(data);
        if (ledger.events.end() == it) {
            return;
        }
    }
    PushEvent(data, cnt, DeltaOfOp(op), op);
    if (nullptr != strstr(op, "-free")) {
        /**
         * Whatever is still written down against it here is the hand that
         * was never let go of, or the one that was let go of twice: the
         * answer to "who was still holding it", which the count alone
         * could never tell.
         */
        ShoutAboutTheHandsLeftOnIt(data);
    }
    if ((cnt <= 1) && (nullptr != strstr(op, "-free"))
            && (0 == gLegitTableDrop)) {
        /**
         * The tail of the life is printed here as well: the last eight
         * events before the fatal one, oldest first, so that the alarm
         * can be told apart from a crashing run alone.
         */
        std::lock_guard<std::mutex> hold(ledger.mutex);
        std::vector<TableLedgerEvent>& history = ledger.events[data];
        size_t total = history.size();
        size_t from = (total > 8) ? (total - 8) : 0;
        fprintf(stderr, "LEDGER-ALARM %p %s cnt=%d tid=%lu "
                "(direct free of a table) tail:", data, op, cnt, LedgerTid());
        for (size_t k = from; k + 1 < total; k++) {
            fprintf(stderr, " %s/%d", history[k].op, history[k].cnt);
        }
        fprintf(stderr, "\n");
    }
}

/**
 * Every life, written out at the end of a run that was not stopped by the
 * sanitizer. The imbalance check above shouts while it happens, but a
 * whole run written down can be gone over afterwards with every thread
 * and every count side by side, which is how the one event that does not
 * add up is told from the ones around it.
 */
/** Told apart by where the definition stands, not by the compiler. */
void DumpTheHandsLeft(FILE* out);

void DumpEveryTableLife()
{
    const char* where = getenv("LEDGER_DUMP");
    if (nullptr == where) {
        return;
    }
    FILE* out = fopen(where, "w");
    if (nullptr == out) {
        return;
    }
    TableLedger& ledger = TheTableLedger();
    std::lock_guard<std::mutex> hold(ledger.mutex);
    DumpTheHandsLeft(out);
    for (auto& one : ledger.events) {
        fprintf(out, "LIFE %p %zu events\n", one.first, one.second.size());
        for (size_t k = 0; k < one.second.size(); k++) {
            const TableLedgerEvent& ev = one.second[k];
            fprintf(out, "%p [%zu] %-13s cnt=%d exp=%d tid=%lu\n",
                    one.first, k, ev.op, ev.cnt, ev.expected, ev.tid);
        }
    }
    fclose(out);
}

/**
 * Who is holding which table.
 *
 * A count can only say how many references there are, not whose they are,
 * and the one thing that has to be known to say a table was let go of too
 * early is: was anybody still holding it? So every place that takes a
 * table into its own keeping writes a hand down here, and every place
 * that lets it go crosses one out. The moment a table is about to be
 * destroyed, whatever is still written down against it is the answer -
 * the hand that was never let go of, or the one that was let go of twice.
 */
struct HandRegistry
{
    std::mutex mutex;
    std::unordered_map<void*, std::vector<std::pair<unsigned long, const char*>>> hands;

    /** How many of each kind were written down and how many crossed out. */
    std::unordered_map<const char*, long> noted;
    std::unordered_map<const char*, long> dropped;
};

HandRegistry& TheHands()
{
    static HandRegistry* registry = new HandRegistry();
    return *registry;
}

void NoteHand(
    /* [in] */ void* payload,
    /* [in] */ const char* where)
{
    if (nullptr == payload) {
        return;
    }
    if (! TheTableProbeIsOn()) {
        return;
    }
    HandRegistry& registry = TheHands();
    std::lock_guard<std::mutex> hold(registry.mutex);
    registry.hands[payload].push_back(std::make_pair(LedgerTid(), where));
    registry.noted[where] += 1;
}

/**
 * The whole account of the hands, written at the end: how many of each
 * kind were written down, how many crossed out, and how many are still
 * standing. If the account is a true one, what is left over at the end of
 * a run tells the instrument apart from the thing it is measuring.
 */
void DumpTheHandsLeft(
    /* [in] */ FILE* out)
{
    HandRegistry& registry = TheHands();
    std::lock_guard<std::mutex> hold(registry.mutex);
    for (auto& one : registry.noted) {
        fprintf(out, "HANDS %s noted=%ld dropped=%ld\n",
                one.first, one.second, registry.dropped[one.first]);
    }
    size_t left = 0;
    for (auto& one : registry.hands) {
        left += one.second.size();
        for (size_t k = 0; k < one.second.size(); k++) {
            fprintf(out, "HAND-LEFT %p %s tid=%lu\n",
                    one.first, one.second[k].second, one.second[k].first);
        }
    }
    fprintf(out, "HANDS-LEFT %zu\n", left);
}

/**
 * Written out when a table is destroyed while hands are still down
 * against it: whose they are, and the whole life of the buffer.
 */
void ShoutAboutTheHandsLeftOnIt(
    /* [in] */ void* payload)
{
    HandRegistry& registry = TheHands();
    std::lock_guard<std::mutex> hold(registry.mutex);
    auto it = registry.hands.find(payload);
    if (registry.hands.end() == it) {
        return;
    }
    fprintf(stderr, "FREED-WHILE-HELD %p by tid=%lu, %zu hand(s) still on it:",
            payload, LedgerTid(), it->second.size());
    for (size_t k = 0; k < it->second.size(); k++) {
        fprintf(stderr, " (%s,tid=%lu)", it->second[k].second, it->second[k].first);
    }
    fprintf(stderr, "\n");
}

/**
 * The kind of hand is named on both sides on purpose: a buffer can be
 * held by a hand, by a slot of the map, by a forwarding node and by the
 * limbo all at once, and a drop that crosses one out has to say which,
 * or it would cross out one of the others instead and the whole account
 * would be wrong in a way that hides the very thing being looked for.
 */
void DropHand(
    /* [in] */ void* payload,
    /* [in] */ const char* kind)
{
    if (nullptr == payload) {
        return;
    }
    if (! TheTableProbeIsOn()) {
        return;
    }
    HandRegistry& registry = TheHands();
    std::lock_guard<std::mutex> hold(registry.mutex);
    registry.dropped[kind] += 1;
    auto it = registry.hands.find(payload);
    if (registry.hands.end() == it) {
        fprintf(stderr, "HAND-GHOST %p %s tid=%lu (a hand that was never written down)\n",
                payload, kind, LedgerTid());
        return;
    }
    for (size_t k = it->second.size(); k-- > 0;) {
        if (0 == strcmp(it->second[k].second, kind)) {
            it->second.erase(it->second.begin() + k);
            if (it->second.empty()) {
                registry.hands.erase(it);
            }
            return;
        }
    }
    fprintf(stderr, "HAND-STRANGE %p %s tid=%lu (no hand of this kind is on it)\n",
            payload, kind, LedgerTid());
}

struct TableLedgerBoot
{
    TableLedgerBoot()
    {
        __asan_set_death_callback(DumpTableLedgerOnDeath);
        atexit(DumpEveryTableLife);
    }
} gTableLedgerBoot;
#endif

struct NodeLimbo
{
    /**
     * How many threads are inside that stretch, and whether a harvest is
     * going on, are kept in the one word. Counting on its own cannot
     * arrange what the note above asks for: the count would be read at the
     * head of a harvest and the entries let go of further down, and a
     * reader walking in between would stand there holding nothing but a
     * pointer to one of them - which is the very thing this limbo exists
     * to keep from happening. One word closes that: a reader is let in
     * only while the flag is down, a harvest begins only while the count
     * stands at zero, and so the two can never hold at the same time.
     * Winning that exchange is what says no reader can walk in, and none
     * does until the flag is taken down again.
     */
    enum : Long
    {
        Harvesting = 1LL << 62,
        NoHarvest = ~Harvesting,
        NoEpoch = 0x7FFFFFFFFFFFFFFFLL
    };

    std::atomic<Long> state;
    std::atomic<Long> quietEpoch;
    /**
     * The youngest epoch still waiting here, or NoEpoch when both lists
     * are empty. A harvest reads it to see whether shutting the stretch
     * for a while would have anything at all to let go of - which is most
     * of what keeps the readers from being held up in vain.
     */
    std::atomic<Long> oldestEpoch;
    std::atomic<Boolean> anyWaiting;
    std::mutex guardian;
    std::vector<std::pair<Long, ConcurrentHashMap::Node*>> entries;
    std::vector<std::pair<Long, Array<ConcurrentHashMap::Node*>>> tables;

    NodeLimbo()
        : state(0)
        , quietEpoch(0)
        , oldestEpoch(NoEpoch)
        , anyWaiting(false)
    {}
};

NodeLimbo& TheLimbo()
{
    /**
     * Deliberately never destroyed. A retired node lives longer than the
     * thread that retired it, so this has to outlive every node it holds,
     * and releasing anything during static teardown is asking for trouble.
     */
    static NodeLimbo* limbo = new NodeLimbo();
    return *limbo;
}

namespace {
/**
 * Set on the thread that is inside Reclaim with the flag up. It is what
 * lets that thread walk into the stretch while it is harvesting: what it
 * is letting go of can have destructors, and a destructor is free to come
 * back to this map - or to any other that shares this limbo.
 */
thread_local Boolean gTheHarvestIsThisThreads = false;
}

void TakeBack(
    /* [in] */ std::vector<ConcurrentHashMap::Node*>& due)
{
    for (size_t k = 0; k < due.size(); k++) {
        REFCOUNT_RELEASE(due[k]);
    }
}

/**
 * Release everything that was retired before the epoch last moved. The epoch
 * only moves when the count of readers has been seen to fall to nothing, so
 * by the time an entry is older than the current epoch there cannot be a
 * reader holding it whose reference has not been added yet.
 *
 * Being due is not enough, though: being due never goes away again, so a
 * harvest done while somebody is reading lets go of whatever came due while
 * he was still holding nothing but the pointer of it. A harvest therefore
 * belongs to a moment at which nothing at all is being read - the harvest
 * itself is the quiet point, not merely the counting of one. Whoever finds
 * somebody still reading leaves the lot where it is: the thread that walks
 * out last is the one that empties it.
 */
void Reclaim()
{
    NodeLimbo& limbo = TheLimbo();
    if (! limbo.anyWaiting.load(std::memory_order_relaxed)) {
        return;
    }

    /**
     * Being due never goes away again once it has happened: what was
     * retired before the epoch last moved stays older than the epoch for
     * good. Moving the epoch on lets nothing go by itself - it only says
     * that a moment at which nobody was inside the stretch has passed, and
     * every entry retired before it is old enough to be let go of at the
     * next such moment. So it needs no quietness of its own, and is done
     * here where nobody is held up.
     */
    const Long now = limbo.quietEpoch.fetch_add(1, std::memory_order_seq_cst) + 1;

    /**
     * A harvest lets go for good, so it may only run while nobody can be
     * inside the stretch - and that has to hold for the whole of it, not
     * merely at the head of it. Counting alone cannot arrange that: the
     * count would be read here and the entries let go of further down, and
     * a reader walking in between would stand there holding nothing but a
     * pointer to one of them, watching it go. The flag is what shuts the
     * stretch - see the note on NodeLimbo. Nothing is shut, and no reader
     * is held up, unless there is something old enough to let go of.
     */
    if (limbo.oldestEpoch.load(std::memory_order_seq_cst) >= now) {
        return;
    }
    Long seen = limbo.state.load(std::memory_order_seq_cst);
    if (0 != (seen & NodeLimbo::NoHarvest)) {
        // Somebody is inside the stretch, or another harvest is going on.
        // The lot stays where it is; the thread that walks out last - or
        // the harvest that is already going on - takes it.
        return;
    }
    if (0 == limbo.state.compare_exchange_strong(seen,
                                                 seen | NodeLimbo::Harvesting,
                                                 std::memory_order_seq_cst,
                                                 std::memory_order_seq_cst)) {
        // A reader walked in between the word above and this exchange, or
        // another harvest got there first. Either way the harvest comes
        // round again.
        return;
    }
    gTheHarvestIsThisThreads = true;
    std::vector<ConcurrentHashMap::Node*> dueNodes;
    std::vector<Array<ConcurrentHashMap::Node*>> dueTables;
    {
        std::lock_guard<std::mutex> hold(limbo.guardian);

        /**
         * Both lists are retired in the order they are made, so their epochs
         * never go down, and this stops at the first one still too young.
         */
        size_t upto = 0;
        while ((upto < limbo.entries.size())
                && (limbo.entries[upto].first < now)) {
            dueNodes.push_back(limbo.entries[upto].second);
            upto++;
        }
        if (upto > 0) {
            limbo.entries.erase(limbo.entries.begin(),
                                limbo.entries.begin() + upto);
        }

        size_t uptoTables = 0;
        while ((uptoTables < limbo.tables.size())
                && (limbo.tables[uptoTables].first < now)) {
            dueTables.push_back(std::move(limbo.tables[uptoTables].second));
            uptoTables++;
        }
        if (uptoTables > 0) {
            limbo.tables.erase(limbo.tables.begin(),
                               limbo.tables.begin() + uptoTables);
        }

        /**
         * The two lists are retired in the order they are made, but two
         * hands can be in that order at once, so the youngest is looked
         * for over the whole of what is left rather than taken off the
         * head of either.
         */
        Long youngest = NodeLimbo::NoEpoch;
        for (size_t k = 0; k < limbo.entries.size(); k++) {
            if (limbo.entries[k].first < youngest) {
                youngest = limbo.entries[k].first;
            }
        }
        for (size_t k = 0; k < limbo.tables.size(); k++) {
            if (limbo.tables[k].first < youngest) {
                youngest = limbo.tables[k].first;
            }
        }
        limbo.oldestEpoch.store(youngest, std::memory_order_seq_cst);
        if (limbo.entries.empty() && limbo.tables.empty()) {
            limbo.anyWaiting.store(false, std::memory_order_relaxed);
        }
    }
#if defined(__SANITIZE_ADDRESS__)
    if (TheTableProbeIsOn()) {
        for (size_t k = 0; k < dueTables.size(); k++) {
            void* payload = BufferOf(dueTables[k]);
            int cnt = CountOfTable(payload);
            NoteTableEvent(payload,
                           (cnt <= 0) ? "reclaim-zero"
                                      : ((1 == cnt) ? "reclaim-free" : "reclaim-drop"));
            /** The limbo is letting go of it, so its hand goes. */
            DropHand(payload, "limbo");
        }
    }
#endif
    /** Nothing here is let go of while the guardian is held. */
#if defined(__SANITIZE_ADDRESS__)
    /**
     * Everything let go of from here to the end of this function goes
     * along the epoch-checked road: the tables out of the limbo, the
     * nodes out of the limbo, and the tables those nodes carry. The
     * ledger is told so it does not shout about any of them.
     */
    ++gLegitTableDrop;
#endif
    TakeBack(dueNodes);
#if defined(__SANITIZE_ADDRESS__)
    dueTables.clear();
    --gLegitTableDrop;
#endif
    /**
     * Only now may a reader walk in. Everything that has just been let go
     * of was already out of every slot when it came here, so a reader that
     * comes now cannot come by it - see the note on NodeLimbo.
     */
    limbo.state.fetch_and(NodeLimbo::NoHarvest, std::memory_order_seq_cst);
    gTheHarvestIsThisThreads = false;
}

void Entrust(
    /* [in] */ ConcurrentHashMap::Node* node)
{
    NodeLimbo& limbo = TheLimbo();
    const Long seen = limbo.quietEpoch.load(std::memory_order_seq_cst);
    {
        std::lock_guard<std::mutex> hold(limbo.guardian);
        limbo.entries.push_back(std::make_pair(seen, node));
        limbo.anyWaiting.store(true, std::memory_order_relaxed);
        /**
         * What the harvest looks at to see whether anything is old enough
         * to let go of. Written with the guardian held, so the youngest
         * epoch waiting here is kept exactly.
         */
        Long wasYoungest = limbo.oldestEpoch.load(std::memory_order_relaxed);
        if (seen < wasYoungest) {
            limbo.oldestEpoch.store(seen, std::memory_order_relaxed);
        }
    }
    Reclaim();
}

/**
 * `former` has just been swapped out of a slot. Up to the moment the swap
 * landed, that slot was holding one reference of it, so taking another here
 * cannot be too late. The slot's own is dropped afterwards, and between the
 * two the count never reaches zero, so a reader still holding nothing but the
 * raw pointer it read has something to add a reference to when it gets there.
 */
void HandOverToTheLimbo(
    /* [in] */ ConcurrentHashMap::Node* former)
{
    if (nullptr == former) {
        return;
    }
    /**
     * The caller's own drop happens before the limbo takes it over, not
     * after: between the Entrust and a drop that follows it, the limbo's
     * Reclaim can already have let go of what it was given, and a drop
     * after that lands on memory nobody owns any more. Dropping first
     * leaves exactly one reference standing, the one the limbo owns.
     */
    REFCOUNT_ADD(former);
    REFCOUNT_RELEASE(former);
    Entrust(former);
}

/**
 * Stands over that stretch of a TabAt between reading the raw pointer out of
 * the slot and adding a reference to it. Nothing blocks in there.
 */
struct NodeReadGuard
{
    NodeReadGuard()
        : counted(false)
    {
        NodeLimbo& limbo = TheLimbo();
        for (;;) {
            Long seen = limbo.state.load(std::memory_order_seq_cst);
            if (0 != (seen & NodeLimbo::Harvesting)) {
                if (gTheHarvestIsThisThreads) {
                    /**
                     * The harvest is this thread's own, and whatever is
                     * being let go of down there can have a destructor
                     * that comes back to a map. A guard that stood still
                     * here would never be answered, because the thread
                     * that could answer it is this one. Nobody else can
                     * walk in while the flag is up, and this thread is not
                     * going to be walking beside itself, so the count has
                     * nothing left to say.
                     */
                    return;
                }
                std::this_thread::yield();
                continue;
            }
            if (limbo.state.compare_exchange_weak(seen, seen + 1,
                                                  std::memory_order_seq_cst,
                                                  std::memory_order_seq_cst)) {
                counted = true;
                return;
            }
            // compare_exchange has put the word it found back into `seen`.
        }
    }

    ~NodeReadGuard()
    {
        NodeLimbo& limbo = TheLimbo();
        Long left = 1;
        if (counted) {
            left = (limbo.state.fetch_sub(1, std::memory_order_seq_cst)
                    & NodeLimbo::NoHarvest);
        }
        /**
         * Only the one that walks out last asks for the harvest: while
         * anybody else is still inside, the flag could not be won anyway,
         * and the epoch has moved on for the next one to come.
         */
        if (0 == left
                && limbo.anyWaiting.load(std::memory_order_seq_cst)) {
            Reclaim();
        }
    }

private:
    /** Whether this one was let into the count, or waved through. */
    Boolean counted;
};


/**
 * A real transfer: the reference count does not move at all. Whoever
 * hands a table in has let go of it by the time this returns, so nothing
 * of the caller's is subtracted after the limbo may already have let go
 * of the very same table inside Reclaim - a drop that late, on a count
 * that might have reached zero here, was the use-after-free of the old
 * copy-and-drop hand-over.
 */
void EntrustTable(
    /* [in] */ Array<ConcurrentHashMap::Node*>&& table)
{
    if (table.IsNull()) {
        return;
    }
#if defined(__SANITIZE_ADDRESS__)
    NoteTableEvent(BufferOf(table), "entrust");
    /** From here on it is the limbo that holds it. */
    NoteHand(BufferOf(table), "limbo");
#endif
    NodeLimbo& limbo = TheLimbo();
    const Long seen = limbo.quietEpoch.load(std::memory_order_seq_cst);
    {
        std::lock_guard<std::mutex> hold(limbo.guardian);
        limbo.tables.push_back(std::make_pair(seen, std::move(table)));
        limbo.anyWaiting.store(true, std::memory_order_relaxed);
        /** The same, for a table: see the note on Entrust above. */
        Long wasYoungest = limbo.oldestEpoch.load(std::memory_order_relaxed);
        if (seen < wasYoungest) {
            limbo.oldestEpoch.store(seen, std::memory_order_relaxed);
        }
    }
    Reclaim();
}


/**
 * How many nodes the buffer of this table holds.
 *
 * A table is two things standing next to each other: the pointer to its
 * buffer, and how long it is. They are not written as one, so a read of
 * the table that lands between the two writes comes away with the
 * pointer of one table and the length of the other - and an index
 * worked out from a length that belongs to the longer of the two reads
 * past the end of the buffer that came with it. What the buffer itself
 * says it holds is the one length that cannot belong to another buffer,
 * so it is what the length read beside it is held against.
 */
Long HowManyTheBufferHolds(
    /* [in] */ const Array<ConcurrentHashMap::Node*>& table)
{
    if (table.IsNull()) {
        return 0;
    }
    SharedBuffer* sb = SharedBuffer::GetBufferFromData((void*)table.GetPayload());
    return (Long)(sb->GetCapacity() / sizeof(ConcurrentHashMap::Node*));
}

/**
 * Read one of the map's tables. Whoever comes back from this holds a reference
 * of the buffer, so that buffer is kept whole for as long as the answer is.
 * The guard also covers the short stretch inside the assignment itself, where
 * the raw buffer pointer has been read out of the slot but its count has not
 * been raised yet - that is the same stretch, in the same shape, that made a
 * node taken out of a slot unsafe.
 */
Array<ConcurrentHashMap::Node*> ReadTheTable(
    /* [in] */ const Array<ConcurrentHashMap::Node*>& slot)
{
    NodeReadGuard guard;
#if defined(__SANITIZE_ADDRESS__)
    MarkLastTable((void*)slot.GetPayload(), "read-table");
#endif
    /**
     * Taken again until the length is the one that belongs to the buffer
     * standing beside it: the swap writes the two halves one after the
     * other, so a read in between is not a table that was ever in this
     * map. Neither half of such a read is harmless - the length of the
     * longer table beside the older buffer reads past its end, and the
     * length of the older table beside the newer buffer works out an
     * index that lands in another bucket, so a pair that was put in is
     * then not found. The count of tries is there so that a length that
     * never agrees - which would say the two can disagree for another
     * reason - is answered as it always was rather than keeping the
     * thread here.
     */
    for (Integer taken = 0; taken < 64; taken++) {
        VOLATILE_GET(Array<ConcurrentHashMap::Node*> answer, slot);
        if (answer.GetLength() == HowManyTheBufferHolds(answer)) {
#if defined(__SANITIZE_ADDRESS__)
            NoteTableEvent(BufferOf(answer), "read-table");
#endif
            return answer;
        }
    }
    Array<ConcurrentHashMap::Node*> answer;
    VOLATILE_GET(answer, slot);
#if defined(__SANITIZE_ADDRESS__)
    NoteTableEvent(BufferOf(answer), "read-table");
#endif
    return answer;
}

/**
 * Read the table a forwarding node carries. It is the same short stretch:
 * the raw buffer is read out of the node before its count is raised, and
 * the node - and with it that buffer - may be let go of in between. What
 * keeps it whole is that the node hands the table to the limbo instead of
 * letting it go, so the guard here has something to hold back.
 */
Array<ConcurrentHashMap::Node*> ReadTheNextTableOf(
    /* [in] */ ConcurrentHashMap::ForwardingNode* fwd)
{
    NodeReadGuard guard;
#if defined(__SANITIZE_ADDRESS__)
    MarkLastTable((void*)fwd->mNextTable.GetPayload(), "read-next");
#endif
    /** The same two halves, read the same way: see ReadTheTable. */
    for (Integer taken = 0; taken < 64; taken++) {
        VOLATILE_GET(Array<ConcurrentHashMap::Node*> answer, fwd->mNextTable);
        if (answer.GetLength() == HowManyTheBufferHolds(answer)) {
#if defined(__SANITIZE_ADDRESS__)
            NoteTableEvent(BufferOf(answer), "read-next");
#endif
            return answer;
        }
    }
    Array<ConcurrentHashMap::Node*> answer;
    VOLATILE_GET(answer, fwd->mNextTable);
#if defined(__SANITIZE_ADDRESS__)
    NoteTableEvent(BufferOf(answer), "read-next");
#endif
    return answer;
}

/**
 * Hand what a variable of ours holds to the limbo before the variable
 * takes another table. Dropping it here would destroy it, and somebody
 * reading that very table out of a node may not have added its reference
 * yet. Always answers false, so it can stand at the head of a comma
 * stretch without deciding anything.
 */
Boolean GiveTheTableBack(
    /* [in] */ Array<ConcurrentHashMap::Node*>& held)
{
    if (held.IsNull()) {
        return false;
    }
#if defined(__SANITIZE_ADDRESS__)
    MarkLastTable(BufferOf(held), "give-back");
    NoteTableEvent(BufferOf(held), "give-back");
#endif
    /**
     * The copy is there only so that the count never stands at nothing
     * while the variable is emptied: a hand is not wanted for it, because
     * what it holds is the very same table the caller's hand is on, and
     * that hand is what the limbo takes over below.
     */
    Array<ConcurrentHashMap::Node*> carried = held;
    held = Array<ConcurrentHashMap::Node*>::Null();
    EntrustTable(std::move(carried));
    return false;
}

/**
 * A table of the map's, held by a caller. What it holds is handed to the
 * limbo rather than dropped, both when another table is taken and when
 * this one goes out of scope - a plain drop would destroy a buffer that
 * somebody may still be about to raise the count of.
 */
class TableInHand
{
public:
    TableInHand() {}

    TableInHand(const Array<ConcurrentHashMap::Node*>& held)
        : mHeld(held)
    {
#if defined(__SANITIZE_ADDRESS__)
        NoteHand(BufferOf(mHeld), "hand@ctor");
#endif
    }

    TableInHand(const TableInHand& other)
        : mHeld(other.mHeld)
    {
#if defined(__SANITIZE_ADDRESS__)
        NoteHand(BufferOf(mHeld), "hand@ctor");
#endif
    }

    ~TableInHand()
    {
#if defined(__SANITIZE_ADDRESS__)
        void* payload = BufferOf(mHeld);
#endif
        GiveTheTableBack(mHeld);
#if defined(__SANITIZE_ADDRESS__)
        /**
         * What this hand was holding is the limbo's now, so the hand
         * itself is crossed out - the one written down by EntrustTable
         * stands in its place.
         */
        DropHand(payload, "hand@dtor");
#endif
    }

    TableInHand& operator=(const Array<ConcurrentHashMap::Node*>& held)
    {
#if defined(__SANITIZE_ADDRESS__)
        void* oldPayload = BufferOf(mHeld);
#endif
        GiveTheTableBack(mHeld);
#if defined(__SANITIZE_ADDRESS__)
        /**
         * What was on the right side of the old `mHeld` is the limbo's
         * now, so this hand on it stands for nothing. A new hand is
         * written for what is going to be on the right side next.
         */
        DropHand(oldPayload, "hand@op=asgn");
#endif
        mHeld = held;
#if defined(__SANITIZE_ADDRESS__)
        NoteTableEvent(BufferOf(mHeld), "take-in-hand");
        NoteHand(BufferOf(mHeld), "hand@ctor");
#endif
        return *this;
    }

    operator Array<ConcurrentHashMap::Node*>&()
    {
        return mHeld;
    }

    Boolean IsNull() const
    {
        return mHeld.IsNull();
    }
    Array<ConcurrentHashMap::Node*>& Get()
    {
        return mHeld;
    }
    Integer GetLength() const
    {
        return mHeld.GetLength();
    }
    ConcurrentHashMap::Node*& operator[](Integer i)
    {
        return mHeld[i];
    }

private:
    Array<ConcurrentHashMap::Node*> mHeld;
};


/**
 * Put a table into one of the map's slots. What was there is handed to the
 * limbo rather than let go of here: a reader may at this very moment be holding
 * the raw pointer it read out of that slot, and until it has taken a reference
 * of the buffer, dropping the slot's own would leave it pointing at nothing.
 */
void PutTableIn(
    /* [in] */ Array<ConcurrentHashMap::Node*>& slot,
    /* [in] */ const Array<ConcurrentHashMap::Node*>& fresh)
{
    Array<ConcurrentHashMap::Node*> former = ReadTheTable(slot);

    VOLATILE_SET(slot, fresh);
#if defined(__SANITIZE_ADDRESS__)
    NoteTableEvent(BufferOf(former), "slot-swap");
    /**
     * The slot now holds the new table - that is a hand - and it has let
     * go of the one it was holding, which is a hand fewer. The former is
     * the limbo's from the next line on, which is another hand: the same
     * one, handed over rather than dropped.
     */
    NoteHand(BufferOf(slot), "slot");
    DropHand(BufferOf(former), "slot");
#endif
    EntrustTable(std::move(former));
}

} // namespace

/**
 * The map's own table, and only a table that was really this map's: the count of
 * writes is read before and after the copy, and a pair that is equal and even
 * says nothing was written in between. A pair that is not is copied again.
 *
 * Everything ReadTheTable() does is still done - the length agreeing with the
 * length the buffer remembers, and the bookkeeping the address sanitizer is
 * given - so this is that plus "and the table was not replaced while it was
 * being copied".
 */
Array<ConcurrentHashMap::Node*> ConcurrentHashMap::ReadTheMapTable()
{
    for (Integer taken = 0; taken < 64; taken++) {
        Integer before = GET_INT(this, mTableSeq);
        como::core::QuasiAtomic::ThreadFenceAcquire();
        if (0 != (before & 1)) {
            // A write of it is in hand: what is there is not to be looked at.
            continue;
        }
        Array<Node*> answer = ReadTheTable(mTable);
        // Nothing of the copy above may be moved below this line: the count that
        // closes the window has to be read after the two stores were read.
        como::core::QuasiAtomic::ThreadFenceAcquire();
        if (before == GET_INT(this, mTableSeq)) {
            return answer;
        }
    }
    return ReadTheTable(mTable);
}

/**
 * Write the map's own table with the count of writes kept around it: odd while
 * the two stores are being made, even once they are (see mTableSeq).
 */
void ConcurrentHashMap::PutTheMapTableIn(
    /* [in] */ const Array<Node*>& fresh)
{
    GET_AND_ADD_INT(this, mTableSeq, 1);
    PutTableIn(mTable, fresh);
    GET_AND_ADD_INT(this, mTableSeq, 1);
}


/**
 * A bucket slot - one word that holds a Node* - read as a word, and written as
 * one. The compare-and-swaps that put nodes in these slots (see CasTabAt and
 * SetTabAt) are atomic; a plain read or a plain store beside them is a half
 * atomic access to the same memory, which is undefined behaviour and was what
 * TSan reported ("Atomic write ... compare_exchange_strong" against "Previous
 * read ... TabAt"). java has it for free: its table is an array of volatile
 * elements.
 */
static inline ConcurrentHashMap::Node* ReadTheSlot(
    /* [in] */ ConcurrentHashMap::Node** slot)
{
    return reinterpret_cast<ConcurrentHashMap::Node*>(
            reinterpret_cast<como::core::AtomicLong*>(slot)
                    ->LoadSequentiallyConsistent());
}

static inline void PutTheSlot(
    /* [in] */ ConcurrentHashMap::Node** slot,
    /* [in] */ ConcurrentHashMap::Node* value)
{
    reinterpret_cast<como::core::AtomicLong*>(slot)->StoreRelease(
            reinterpret_cast<int64_t>(value));
}

/**
 * The same for a slot of the counter cells: an element of that array is written
 * by AddCount and read by SumCount, and java's CounterCell array is a volatile
 * element array too (TSan reported SumCount's read against AddCount's Set).
 */
static inline ConcurrentHashMap::CounterCell* ReadTheCellSlot(
    /* [in] */ ConcurrentHashMap::CounterCell** slot)
{
    return reinterpret_cast<ConcurrentHashMap::CounterCell*>(
            reinterpret_cast<como::core::AtomicLong*>(slot)
                    ->LoadSequentiallyConsistent());
}

static inline void PutTheCellSlot(
    /* [in] */ ConcurrentHashMap::CounterCell** slot,
    /* [in] */ ConcurrentHashMap::CounterCell* value)
{
    // A hand of its own is taken before it is put there, which is what Array's
    // own Set would have done: what the array holds is a reference, and a plain
    // store would have left the cell to be freed by whoever made it.
    REFCOUNT_ADD(value);
    reinterpret_cast<como::core::AtomicLong*>(slot)->StoreRelease(
            reinterpret_cast<int64_t>(value));
}

/**
 * The next table, and only one that was really this map's: the count of writes
 * is read before and after the copy, the same way ReadTheMapTable() does it for
 * the table (see mTableSeq).
 */
Array<ConcurrentHashMap::Node*> ConcurrentHashMap::ReadTheNextTable()
{
    for (Integer taken = 0; taken < 64; taken++) {
        Integer before = GET_INT(this, mNextSeq);
        como::core::QuasiAtomic::ThreadFenceAcquire();
        if (0 != (before & 1)) {
            continue;
        }
        Array<Node*> answer;
        VOLATILE_GET(answer, mNextTable);
        como::core::QuasiAtomic::ThreadFenceAcquire();
        if (before == GET_INT(this, mNextSeq)) {
            return answer;
        }
    }
    Array<Node*> answer;
    VOLATILE_GET(answer, mNextTable);
    return answer;
}

/** Puts the next table in place, with the count of writes kept around it. */
void ConcurrentHashMap::PutTheNextTableIn(
    /* [in] */ const Array<Node*>& fresh)
{
    GET_AND_ADD_INT(this, mNextSeq, 1);
    PutTableIn(mNextTable, fresh);
    GET_AND_ADD_INT(this, mNextSeq, 1);
}

AutoPtr<ConcurrentHashMap::Node> ConcurrentHashMap::TabAt(
    /* [in] */ Array<Node*>& tab,
    /* [in] */ Integer i)
{
    NodeReadGuard guard;

    AutoPtr<Node> node = ReadTheSlot(&tab[i]);
    return node;
}

Boolean ConcurrentHashMap::CasTabAt(
    /* [in] */ Array<Node*>& tab,
    /* [in] */ Integer i,
    /* [in] */ Node* c,
    /* [in] */ Node* v)
{
    /**
     * The reference the slot is going to own is taken BEFORE the slot is made
     * to point at it. The other order was what B276 was: the moment the swap
     * lands, every other thread can read that slot, take the node it finds
     * there and let go of it - and the count of the very node that was just
     * put in still did not have the slot's own, so the last of those drops
     * reached zero while the slot was still pointing at it. java has this one
     * for free: the slot is a reference and the collector counts it from the
     * instant it is stored.
     */
    Boolean changes = (c != v);
    if (changes) {
        REFCOUNT_ADD(v);
    }
    Boolean success = COMPARE_AND_SWAP_OBJECT_INADDR(&tab[i], c, v);
    if (!success) {
        if (changes) {
            /** Nothing went in, so the count taken above is given back. */
            REFCOUNT_RELEASE(v);
        }
        return false;
    }
    if (changes) {
        HandOverToTheLimbo(c);
    }
    return true;
}

void ConcurrentHashMap::SetTabAt(
    /* [in] */ Array<Node*>& tab,
    /* [in] */ Integer i,
    /* [in] */ Node* v)
{
    for (;;) {
        Node* former = ReadTheSlot(&tab[i]);
        if (former == v) {
            /* The slot already says this; a store of the same word changes nothing. */
            return;
        }
        /**
         * The same order, and for the same reason, as in CasTabAt: the slot's
         * own reference is taken before the slot can be seen to hold it.
         */
        REFCOUNT_ADD(v);
        Boolean swapped = COMPARE_AND_SWAP_OBJECT_INADDR(&tab[i], former, v);
        if (!swapped) {
            REFCOUNT_RELEASE(v);
            continue;
        }
        HandOverToTheLimbo(former);
        return;
    }
}

ECode ConcurrentHashMap::Constructor(
    /* [in] */ Integer initialCapacity)
{
    if (initialCapacity < 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    Integer cap = (initialCapacity >= (((UInteger)MAXIMUM_CAPACITY) >> 1))
                      ? MAXIMUM_CAPACITY
                      : TableSizeFor(initialCapacity + (((UInteger)initialCapacity) >> 1) + 1);
    mSizeCtl = cap;
    return NOERROR;
}

ECode ConcurrentHashMap::Constructor(
    /* [in] */ IMap* m)
{
    /**
     * What is handed over to be copied is refused when it is nothing, and a
     * pair that cannot be taken in is refused as well: the answer of PutAll
     * is what the maker of this table answers. It used to be dropped, so a
     * table asked for with nothing to copy was answered as made and empty.
     */
    FAIL_RETURN(PutAll(m));
    mSizeCtl = DEFAULT_CAPACITY;
    return NOERROR;
}

ECode ConcurrentHashMap::Constructor(
    /* [in] */ Integer initialCapacity,
    /* [in] */ Float loadFactor,
    /* [in] */ Integer concurrencyLevel)
{
    /**
     * What java asks of the fullness is whether it is more than no load at
     * all, which a fullness that is not a number never answers: "not more
     * than nothing" is refused where "less than nothing" is not.
     */
    if (loadFactor <= 0.0f || Math::IsNaN(loadFactor) || initialCapacity < 0
            || concurrencyLevel <= 0) {
        return E_ILLEGAL_ARGUMENT_EXCEPTION;
    }
    if (initialCapacity < concurrencyLevel) {
        initialCapacity = concurrencyLevel;
    }
    Long size = (Long)(1.0 + (Long)initialCapacity / loadFactor);
    Integer cap = (size >= (Long)MAXIMUM_CAPACITY) ? MAXIMUM_CAPACITY : TableSizeFor((Integer)size);
    mSizeCtl = cap;
    return NOERROR;
}

ConcurrentHashMap::~ConcurrentHashMap()
{
#if defined(__SANITIZE_ADDRESS__)
    /**
     * The tables the members hold are handed over to the limbo here
     * rather than dropped, and the ledger is told that this is a map on
     * its way out: every thread that used it has been joined (or was
     * never started) by the time a map is taken apart, so a direct drop
     * would be safe - but the limbo is the one road the ledger trusts,
     * and in a sanitizer build the last thing wanted is an unexplained
     * alarm from the taking apart of a healthy map. In a build without
     * the sanitizer nothing happens here at all: the members let go of
     * what they hold, as before.
     */
    ++gLegitTableDrop;
    PutTheMapTableIn(Array<Node*>::Null());
    PutTheNextTableIn(Array<Node*>::Null());
    --gLegitTableDrop;
#endif
}

ECode ConcurrentHashMap::GetSize(
    /* [out] */ Integer& size)
{
    Long n = SumCount();
    size = (n < 0ll) ? 0 : (n > (Long)IInteger::MAX_VALUE) ? IInteger::MAX_VALUE : (Integer)n;
    return NOERROR;
}

ECode ConcurrentHashMap::IsEmpty(
    /* [out] */ Boolean& result)
{
    result = SumCount() <= 0ll;
    return NOERROR;
}

ECode ConcurrentHashMap::Get(
    /* [in] */ IInterface* key,
    /* [out] */ AutoPtr<IInterface>& value)
{
    /**
     * A key that is nothing is refused: this table never holds one, so the
     * answer could only be "there is no such key", and saying that would hide
     * the caller's mistake behind an answer that looks like the truth.
     * java/util/concurrent/ConcurrentHashMap.java answers a
     * NullPointerException there.
     */
    if (nullptr == key) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    TableInHand tab;
    AutoPtr<Node> e, p;
    Integer n, eh;
    AutoPtr<IInterface> ek;
    Long rawHash = 0;
    FAIL_RETURN(como::util::ElementHashCode(key, rawHash));
    Integer h = Spread(static_cast<Integer>(rawHash));
    tab = ReadTheMapTable();
    if (!tab.IsNull() && (n = tab.GetLength()) > 0 && nullptr != (e = TabAt(tab, (n - 1) & h))) {
        if ((eh = e->mHash) == h) {
            Boolean keySame = false;
            ek = e->mKey;
            FAIL_RETURN(ElementEquals(key, ek, keySame));
            if (keySame) {
                VOLATILE_GET(value, e->mVal);
                return NOERROR;
            }
        } else if (eh < 0) {
            FAIL_RETURN(e->Find(h, key, p));
            if (nullptr != p) {
                VOLATILE_GET(value, p->mVal);
            } else {
                value = nullptr;
            }
            return NOERROR;
        }
        while (VOLATILE_GET_INLINE(e, e->mNext), nullptr != e) {
            Boolean keySame = false;
            ek = e->mKey;
            if (e->mHash == h) {
                FAIL_RETURN(ElementEquals(key, ek, keySame));
            }
            if (keySame) {
                VOLATILE_GET(value, e->mVal);
                return NOERROR;
            }
        }
    }
    value = nullptr;
    return NOERROR;
}

ECode ConcurrentHashMap::ContainsKey(
    /* [in] */ IInterface* key,
    /* [out] */ Boolean& result)
{
    if (nullptr == key) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    AutoPtr<IInterface> v;
    // No null value is ever put in this map, so the answer of Get()
    // tells whether the key is in it or not, and it is told why it
    // answered nothing instead of being read as "the key is out".
    FAIL_RETURN(Get(key, v));
    result = nullptr != v;
    return NOERROR;
}

ECode ConcurrentHashMap::ContainsValue(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    if (nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    TableInHand t(ReadTheMapTable());
    if (!t.IsNull()) {
        Traverser it(t, t.GetLength(), 0, t.GetLength());
        for (AutoPtr<Node> p; nullptr != (p = it.Advance());) {
            VOLATILE_GET(AutoPtr<IInterface> v, p->mVal);
            Boolean valueSame = false;
            FAIL_RETURN(ElementEquals(value, v, valueSame));
            if (valueSame) {
                result = true;
                return NOERROR;
            }
        }
    }
    result = false;
    return NOERROR;
}

ECode ConcurrentHashMap::Put(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    return PutVal(key, value, false, prevValue);
}

ECode ConcurrentHashMap::PutVal(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [in] */ Boolean onlyIfAbsent,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr == key || nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Long rawHash = 0;
    FAIL_RETURN(como::util::ElementHashCode(key, rawHash));
    Integer hash = Spread(static_cast<Integer>(rawHash));
    Integer binCount = 0;
    TableInHand tab(ReadTheMapTable());
    while (true) {
        AutoPtr<Node> f;
        Integer n, i, fh;
        if (tab.IsNull() || (n = tab.GetLength()) == 0) {
            tab = InitTable();
        } else if (nullptr == (f = TabAt(tab, i = (n - 1) & hash))) {
            AutoPtr<Node> newNode = new Node(hash, key, value, nullptr);
            if (nullptr == newNode)
                return E_OUT_OF_MEMORY_ERROR;

            if (CasTabAt(tab, i, nullptr, newNode)) {
                break;  // no lock when adding to empty bin
            }
        } else if ((fh = f->mHash) == MOVED) {
            tab = HelpTransfer(tab, f);
        } else {
            AutoPtr<IInterface> oldVal;
            {
                AutoLock lock(f);
                if (TabAt(tab, i) == f) {
                    if (fh >= 0) {
                        binCount = 1;
                        for (AutoPtr<Node> e = f;; ++binCount) {
                            AutoPtr<IInterface> ek;
                            Boolean keySame = false;
                            if (e->mHash == hash) {
                                ek = e->mKey;
                                FAIL_RETURN(ElementEquals(key, ek, keySame));
                            }
                            if (e->mHash == hash && keySame) {
                                VOLATILE_GET(oldVal, e->mVal);
                                if (!onlyIfAbsent) {
                                    VOLATILE_SET(e->mVal, value);
                                }
                                break;
                            }
                            AutoPtr<Node> pred = e;
                            VOLATILE_GET(e, e->mNext);
                            if (nullptr == e) {
                                VOLATILE_SET(pred->mNext, new Node(hash, key, value, nullptr));
                                break;
                            }
                        }
                    } else if (nullptr != f->Probe(IID_TreeBin)) {
                        AutoPtr<Node> p;
                        binCount = 2;
                        AutoPtr<TreeNode> treeNode;
                        FAIL_RETURN(TreeBin::From(f)->PutTreeVal(hash, key, value, treeNode));
                        if (nullptr != (p = treeNode)) {
                            VOLATILE_GET(oldVal, p->mVal);
                            if (!onlyIfAbsent) {
                                VOLATILE_SET(p->mVal, value);
                            }
                        }
                    } else if (nullptr != f->Probe(IID_ReservationNode)) {
                        Logger::E("ConcurrentHashMap", "Recursive update");
                        return como::core::E_ILLEGAL_STATE_EXCEPTION;
                    }
                }
            }
            if (binCount != 0) {
                if (binCount >= TREEIFY_THRESHOLD) {
                    TreeifyBin(tab, i);
                }
                if (nullptr != oldVal) {
                    if (nullptr != prevValue) {
                        oldVal.MoveTo(prevValue);
                    }
                    return NOERROR;
                }
                break;
            }
        }
    }
    AddCount(1ll, binCount);
    if (nullptr != prevValue) {
        *prevValue = nullptr;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::PutAll(
    /* [in] */ IMap* m)
{
    if (nullptr == m) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    Integer size;
    m->GetSize(size);
    TryPresize(size);

    AutoPtr<ISet> entrySet;
    m->GetEntrySet(entrySet);

    FOR_EACH(IMapEntry*, e, IMapEntry::Probe, entrySet)
    {
        AutoPtr<IInterface> k, v;
        e->GetKey(k);
        e->GetValue(v);
        FAIL_RETURN(PutVal(k, v, false));
    }
    END_FOR_EACH();

    return NOERROR;
}

ECode ConcurrentHashMap::Remove(
    /* [in] */ IInterface* key,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr == key) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return ReplaceNode(key, nullptr, nullptr, prevValue);
}

ECode ConcurrentHashMap::ReplaceNode(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [in] */ IInterface* cv,
    /* [out] */ IInterface** prevValue)
{
    Long rawHash = 0;
    FAIL_RETURN(como::util::ElementHashCode(key, rawHash));
    Integer hash = Spread(static_cast<Integer>(rawHash));
    TableInHand tab(ReadTheMapTable());
    while (true) {
        AutoPtr<Node> f;
        Integer n, i, fh;
        if (tab.IsNull() || (n = tab.GetLength()) == 0 ||
            nullptr == (f = TabAt(tab, i = (n - 1) & hash))) {
            break;
        } else if ((fh = f->mHash) == MOVED) {
            tab = HelpTransfer(tab, f);
        } else {
            AutoPtr<IInterface> oldVal;
            Boolean validated = false;
            {
                AutoLock lock(f);
                if (TabAt(tab, i) == f) {
                    if (fh >= 0) {
                        validated = true;
                        for (AutoPtr<Node> e = f, pred;;) {
                            AutoPtr<IInterface> ek;
                            Boolean keySame = false, valueSame = false;
                            if (e->mHash == hash) {
                                ek = e->mKey;
                                FAIL_RETURN(ElementEquals(key, ek, keySame));
                            }
                            if (e->mHash == hash && keySame) {
                                VOLATILE_GET(AutoPtr<IInterface> ev, e->mVal);
                                // An empty cv is the "delete or replace by key only" convention
                                // (matchValue cannot reach here): it matches unconditionally.
                                // A non-empty cv asks equals.
                                if (nullptr == cv) {
                                    valueSame = true;
                                } else {
                                    FAIL_RETURN(ElementEquals(cv, ev, valueSame));
                                }
                                if (valueSame) {
                                    oldVal = ev;
                                    if (nullptr != value) {
                                        VOLATILE_SET(e->mVal, value);
                                    } else if (nullptr != pred) {
                                        VOLATILE_GET(AutoPtr<Node> next, e->mNext);
                                        VOLATILE_SET(pred->mNext, next);
                                    } else {
                                        VOLATILE_GET(AutoPtr<Node> next, e->mNext);
                                        SetTabAt(tab, i, next);
                                    }
                                }
                                break;
                            }
                            pred = e;
                            VOLATILE_GET(e, e->mNext);
                            if (nullptr == e) {
                                break;
                            }
                        }
                    } else if (nullptr != f->Probe(IID_TreeBin)) {
                        validated = true;
                        TreeBin* t = TreeBin::From(f);
                        AutoPtr<TreeNode> r, p;
                        AutoPtr<TreeNode> treeNode;
                        if (nullptr != (r = t->mRoot)) {
                            FAIL_RETURN(r->FindTreeNode(hash, key, false, treeNode));
                            p = treeNode;
                        }
                        if (nullptr != p) {
                            VOLATILE_GET(AutoPtr<IInterface> pv, p->mVal);
                            Boolean valueSame = false;
                            if (nullptr == cv) {
                                /**
                                 * An empty cv is the "by the key alone" agreement,
                                 * the same rule the chain branch above keeps: the
                                 * pair matches whatever it holds. Asking whether
                                 * the value is nothing answers no for every pair
                                 * this table can hold (it holds no nothing), so a
                                 * key that had been through a tree could not be
                                 * removed or replaced at all.
                                 */
                                valueSame = true;
                            } else {
                                FAIL_RETURN(ElementEquals(cv, pv, valueSame));
                            }
                            if (valueSame) {
                                oldVal = pv;
                                if (nullptr != value) {
                                    VOLATILE_SET(p->mVal, value);
                                } else if (t->RemoveTreeNode(p)) {
                                    VOLATILE_GET(AutoPtr<TreeNode> node, t->mFirst);
                                    SetTabAt(tab, i, Untreeify(node));
                                }
                            }
                        }
                    } else if (nullptr != f->Probe(IID_ReservationNode)) {
                        Logger::E("ConcurrentHashMap", "Recursive update");
                        return como::core::E_ILLEGAL_STATE_EXCEPTION;
                    }
                }
            }
            if (validated) {
                if (nullptr != oldVal) {
                    if (nullptr == value) {
                        AddCount(-1ll, -1);
                    }
                    if (nullptr != prevValue) {
                        oldVal.MoveTo(prevValue);
                    }
                    return NOERROR;
                }
                break;
            }
        }
    }
    if (nullptr != prevValue) {
        *prevValue = nullptr;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::Clear()
{
    Long delta = 0ll;  // negative number of deletions
    Integer i = 0;
    TableInHand tab(ReadTheMapTable());
    while (!tab.IsNull() && i < tab.GetLength()) {
        Integer fh;
        AutoPtr<Node> f = TabAt(tab, i);
        if (nullptr == f) {
            ++i;
        } else if ((fh = f->mHash) == MOVED) {
            tab = HelpTransfer(tab, f);
            i = 0;  // restart
        } else {
            AutoLock lock(f);
            if (TabAt(tab, i) == f) {
                AutoPtr<Node> p;
                if (fh >= 0) {
                    p = f;
                } else if (nullptr != f->Probe(IID_TreeBin)) {
                    VOLATILE_GET(p, TreeBin::From(f)->mFirst);
                }
                while (nullptr != p) {
                    --delta;
                    VOLATILE_GET(p, p->mNext);
                }
                SetTabAt(tab, i++, nullptr);
            }
        }
    }
    if (delta != 0ll) {
        AddCount(delta, -1);
    }
    return NOERROR;
}

ECode ConcurrentHashMap::GetKeySet(
    /* [out] */ AutoPtr<ISet>& keys)
{
    /**
     * The view is made once and kept weakly (see HashMap::GetKeySet), under
     * this table's lock: two callers arriving together must not make one
     * each, or they would walk away with different views of the one table.
     */
    AutoLock lock(this);

    AutoPtr<IWeakReference> wr = mKeySetView;
    if (nullptr != wr) {
        AutoPtr<ISet> kept;
        wr->Resolve(IID_ISet, (IInterface**)&kept);
        if (nullptr != kept) {
            keys = kept;
            return NOERROR;
        }
    }

    AutoPtr<KeySetView> view = new KeySetView(this, nullptr);
    if (nullptr == view)
        return E_OUT_OF_MEMORY_ERROR;

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe((ISet*)view.Get());
    if (nullptr != source) {
        source->GetWeakReference(mKeySetView);
    }
    keys = (ISet*)view.Get();

    return NOERROR;
}

ECode ConcurrentHashMap::GetValues(
    /* [out] */ AutoPtr<ICollection>& values)
{
    // Kept weakly and made under the lock, for the reason GetKeySet gives.
    AutoLock lock(this);

    AutoPtr<IWeakReference> wr = mValuesView;
    if (nullptr != wr) {
        AutoPtr<ICollection> kept;
        wr->Resolve(IID_ICollection, (IInterface**)&kept);
        if (nullptr != kept) {
            values = kept;
            return NOERROR;
        }
    }

    AutoPtr<ValuesView> view = new ValuesView(this);
    if (nullptr == view)
        return E_OUT_OF_MEMORY_ERROR;

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe((ICollection*)view.Get());
    if (nullptr != source) {
        source->GetWeakReference(mValuesView);
    }
    values = (ICollection*)view.Get();

    return NOERROR;
}

ECode ConcurrentHashMap::GetEntrySet(
    /* [out] */ AutoPtr<ISet>& entries)
{
    // Kept weakly and made under the lock, for the reason GetKeySet gives.
    AutoLock lock(this);

    AutoPtr<IWeakReference> wr = mEntrySetView;
    if (nullptr != wr) {
        AutoPtr<ISet> kept;
        wr->Resolve(IID_ISet, (IInterface**)&kept);
        if (nullptr != kept) {
            entries = kept;
            return NOERROR;
        }
    }

    AutoPtr<EntrySetView> view = new EntrySetView(this);
    if (nullptr == view)
        return E_OUT_OF_MEMORY_ERROR;

    AutoPtr<IWeakReferenceSource> source = IWeakReferenceSource::Probe((ISet*)view.Get());
    if (nullptr != source) {
        source->GetWeakReference(mEntrySetView);
    }
    entries = (ISet*)view.Get();

    return NOERROR;
}

ECode ConcurrentHashMap::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = 0;
    TableInHand t(ReadTheMapTable());
    if (!t.IsNull()) {
        Traverser it(t, t.GetLength(), 0, t.GetLength());
        for (AutoPtr<Node> p; nullptr != (p = it.Advance());) {
            VOLATILE_GET(IInterface * val, p->mVal);
            Long keyHash = 0;
            Long valueHash = 0;
            FAIL_RETURN(como::util::ElementHashCode(p->mKey, keyHash));
            FAIL_RETURN(como::util::ElementHashCode(val, valueHash));
            hash += keyHash ^ valueHash;
        }
    }
    return NOERROR;
}

ECode ConcurrentHashMap::ToString(
    /* [out] */ String& desc)
{
    TableInHand t(ReadTheMapTable());
    Integer f = t.IsNull() ? 0 : t.GetLength();
    Traverser it(t, f, 0, f);

    AutoPtr<IStringBuilder> sb;
    FAIL_RETURN(CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb));

    FAIL_RETURN(sb->Append(U'{'));

    AutoPtr<Node> p;
    if (nullptr != (p = it.Advance())) {
        for (;;) {
            AutoPtr<IInterface> k = p->mKey;
            VOLATILE_GET(AutoPtr<IInterface> v, p->mVal);

            FAIL_RETURN(sb->Append(IInterface::Equals(k, (IMap*)this) ? String("(this Map)")
                                                                      : Object::ToString(k)));
            FAIL_RETURN(sb->Append(U'='));
            FAIL_RETURN(sb->Append(IInterface::Equals(v, (IMap*)this) ? String("(this Map)")
                                                                      : Object::ToString(v)));
            if (nullptr == (p = it.Advance())) {
                break;
            }
            FAIL_RETURN(sb->Append(U','));
            FAIL_RETURN(sb->Append(U' '));
        }
    }
    FAIL_RETURN(sb->Append(U'}'));
    return sb->ToString(desc);
}

ECode ConcurrentHashMap::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    // Java: "if (o != this)".  The guard has to be inverted, otherwise the
    // comparison body only runs for "this", and every other map compares equal.
    if (!IInterface::Equals(obj, (IMap*)this)) {
        if (nullptr == IMap::Probe(obj)) {
            result = false;
            return NOERROR;
        }
        IMap* m = IMap::Probe(obj);
        TableInHand t(ReadTheMapTable());
        Integer f = t.IsNull() ? 0 : t.GetLength();
        Traverser it(t, f, 0, f);
        for (AutoPtr<Node> p; nullptr != (p = it.Advance());) {
            VOLATILE_GET(AutoPtr<IInterface> val, p->mVal);
            AutoPtr<IInterface> v;
            FAIL_RETURN(m->Get(p->mKey, v));
            Boolean valueSame = false;
            FAIL_RETURN(ElementEquals(v, val, valueSame));
            if (!valueSame) {
                result = false;
                return NOERROR;
            }
        }
        AutoPtr<ISet> entrySet;
        FAIL_RETURN(m->GetEntrySet(entrySet));
        FOR_EACH(IMapEntry*, e, IMapEntry::Probe, entrySet)
        {
            AutoPtr<IInterface> mk, mv, v;
            e->GetKey(mk);
            if (nullptr == mk) {
                result = false;
                return NOERROR;
            }
            e->GetValue(mv);
            if (nullptr == mv) {
                result = false;
                return NOERROR;
            }
            Get(mk, v);
            Boolean valueSame = false;
            FAIL_RETURN(ElementEquals(mv, v, valueSame));
            if (!valueSame) {
                result = false;
                return NOERROR;
            }
        }
        END_FOR_EACH();
    }
    result = true;
    return NOERROR;
}

ECode ConcurrentHashMap::PutIfAbsent(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    return PutVal(key, value, true, prevValue);
}

ECode ConcurrentHashMap::Remove(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ Boolean* result)
{
    if (nullptr == key) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    /**
     * A value that is nothing is not the value that is there, ever: this
     * table holds no such value, so nothing is let go of and the answer is
     * 'no'. It used to be answered only when the caller asked to be told,
     * and otherwise to fall through: with nothing to compare against,
     * ReplaceNode lets the pair go unconditionally, and the answer is then
     * written through a caller who never asked for one.
     */
    if (nullptr == value) {
        if (nullptr != result) {
            *result = false;
        }
        return NOERROR;
    }
    AutoPtr<IInterface> prevValue;
    FAIL_RETURN(ReplaceNode(key, nullptr, value, &prevValue));
    if (nullptr != result) {
        *result = nullptr != prevValue;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::Replace(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* oldValue,
    /* [in] */ IInterface* newValue,
    /* [out] */ Boolean* result)
{
    if (nullptr == key || nullptr == oldValue || nullptr == newValue) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    AutoPtr<IInterface> prevValue;
    FAIL_RETURN(ReplaceNode(key, newValue, oldValue, &prevValue));
    /**
     * The answer is optional in the cdl, so a caller who only wants the pair
     * replaced asks for no place to put it: writing through that place is
     * writing through nothing, which takes the process with it. The sibling
     * above asks the same question before it writes, and so does every other
     * optional answer of this table.
     */
    if (nullptr != result) {
        *result = nullptr != prevValue;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::Replace(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr == key || nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return ReplaceNode(key, value, nullptr, prevValue);
}

ECode ConcurrentHashMap::Contains(
    /* [in] */ IInterface* value,
    /* [out] */ Boolean& result)
{
    return ContainsValue(value, result);
}

ECode ConcurrentHashMap::Keys(
    /* [out] */ AutoPtr<IEnumeration>& keys)
{
    TableInHand t(ReadTheMapTable());
    Integer f = t.IsNull() ? 0 : t.GetLength();

    keys = new KeyIterator(t, f, 0, f, this);
    if (nullptr == keys)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode ConcurrentHashMap::Elements(
    /* [out] */ AutoPtr<IEnumeration>& elements)
{
    TableInHand t(ReadTheMapTable());
    Integer f = t.IsNull() ? 0 : t.GetLength();

    elements = new ValueIterator(t, f, 0, f, this);
    if (nullptr == elements)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

ECode ConcurrentHashMap::GetMappingCount(
    /* [out] */ Long& count)
{
    Long n = SumCount();
    count = (n < 0ll) ? 0ll : n;
    return NOERROR;
}

ECode ConcurrentHashMap::GetKeySet(
    /* [in] */ IInterface* mappedValue,
    /* [out] */ AutoPtr<ISet>& keys)
{
    if (nullptr == mappedValue) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    keys = new KeySetView(this, mappedValue);
    if (nullptr == keys)
        return E_OUT_OF_MEMORY_ERROR;

    return NOERROR;
}

Integer ConcurrentHashMap::ResizeStamp(
    /* [in] */ Integer n)
{
    return Math::NumberOfLeadingZeros(n) | (1 << (RESIZE_STAMP_BITS - 1));
}

Array<ConcurrentHashMap::Node*> ConcurrentHashMap::InitTable()
{
    TableInHand tab;
    Integer sc;
    while (tab = ReadTheMapTable(), tab.IsNull() || tab.GetLength() == 0) {
        sc = GET_INT(this, mSizeCtl);
        if (sc < 0) {
            CThread::Yield();  // lost initialization race; just spin
        } else if (COMPARE_AND_SWAP_INT(this, mSizeCtl, sc, -1)) {
            tab = ReadTheMapTable();
            if (tab.IsNull() || tab.GetLength() == 0) {
                Integer n = (sc > 0) ? sc : DEFAULT_CAPACITY;
                tab = Array<Node*>(n);
#if defined(__SANITIZE_ADDRESS__)
                NoteTableEvent(BufferOf(tab.Get()), "alloc-init");
#endif
                PutTheMapTableIn(tab);
                sc = n - (((UInteger)n) >> 2);
            }
            como::core::QuasiAtomic::ThreadFenceRelease();
            PUT_INT(this, mSizeCtl, sc);
            como::core::QuasiAtomic::ThreadFenceSequentiallyConsistent();
            break;
        }
    }
    return tab;
}

void ConcurrentHashMap::AddCount(
    /* [in] */ Long x,
    /* [in] */ Integer check)
{
    Array<CounterCell*> as;
    Long b, s = 0;
    as = ReadTheCells();
    if (!as.IsNull() || ((b = GET_LONG(this, mBaseCount)),
                         !COMPARE_AND_SWAP_LONG(this, mBaseCount, b, s = b + x))) {
        AutoPtr<CounterCell> a;
        Long v;
        Integer m;
        Boolean uncontended = true;
        if (as.IsNull() || (m = as.GetLength() - 1) < 0 ||
            nullptr == (a = ReadTheCellSlot(&as[ThreadLocalRandom::GetProbe() & m])) ||
            ((v = GET_LONG(a, mValue)),
             !(uncontended = COMPARE_AND_SWAP_LONG(a, mValue, v, v + x)))) {
            FullAddCount(x, uncontended);
            return;
        }
        if (check <= 1) {
            return;
        }
        s = SumCount();
    }
    if (check > 0) {
        TableInHand tab, nt;
        Integer n, sc;
        while (((sc = GET_INT(this, mSizeCtl)), s >= sc) &&
               (GiveTheTableBack(tab), tab = ReadTheMapTable(), !tab.IsNull()) &&
               (n = tab.GetLength()) < MAXIMUM_CAPACITY) {
            Integer rs = ResizeStamp(n);
            if (sc < 0) {
                Integer transferIndex;
                if ((((UInteger)sc) >> RESIZE_STAMP_SHIFT) != rs || sc == rs + 1 ||
                    sc == rs + MAX_RESIZERS || (GiveTheTableBack(nt), nt = ReadTheNextTable(), nt.IsNull()) ||
                    ((transferIndex = GET_INT(this, mTransferIndex)), transferIndex <= 0)) {
                    break;
                }
                if (COMPARE_AND_SWAP_INT(this, mSizeCtl, sc, sc + 1)) {
                    Transfer(tab, &nt.Get());
                }
            } else if (COMPARE_AND_SWAP_INT(this, mSizeCtl, sc, (rs << RESIZE_STAMP_SHIFT) + 2)) {
                Transfer(tab, nullptr);
            }
            s = SumCount();
        }
    }
}

Array<ConcurrentHashMap::Node*> ConcurrentHashMap::HelpTransfer(
    /* [in] */ Array<Node*>& tab,
    /* [in] */ Node* f)
{
    TableInHand nextTab;
    Integer sc;
    if (!tab.IsNull() && nullptr != f->Probe(IID_ForwardingNode) &&
        (nextTab = ReadTheNextTableOf((ForwardingNode*)f), !nextTab.IsNull())) {
        Integer rs = ResizeStamp(tab.GetLength());
        while ((nextTab.Get() == ReadTheNextTable()) && VOLATILE_EQUALS(mTable, tab) &&
               ((sc = GET_INT(this, mSizeCtl)), sc < 0)) {
            Integer transferIndex;
            if ((((UInteger)sc) >> RESIZE_STAMP_SHIFT) != rs || sc == rs + 1 ||
                sc == rs + MAX_RESIZERS ||
                ((transferIndex = GET_INT(this, mTransferIndex)), transferIndex <= 0)) {
                break;
            }
            if (COMPARE_AND_SWAP_INT(this, mSizeCtl, sc, sc + 1)) {
                Transfer(tab, &nextTab.Get());
                break;
            }
        }
        return nextTab;
    }
    TableInHand t(ReadTheMapTable());
    return t;
}

void ConcurrentHashMap::TryPresize(
    /* [in] */ Integer size)
{
    Integer c = (size >= (((UInteger)MAXIMUM_CAPACITY) >> 1))
                    ? MAXIMUM_CAPACITY
                    : TableSizeFor(size + (((UInteger)size) >> 1) + 1);
    Integer sc;
    while ((sc = GET_INT(this, mSizeCtl)), sc >= 0) {
        TableInHand tab(ReadTheMapTable());
        Integer n;
        if (tab.IsNull() || (n = tab.GetLength()) == 0) {
            n = (sc > c) ? sc : c;
            if (COMPARE_AND_SWAP_INT(this, mSizeCtl, sc, -1)) {
                if (VOLATILE_EQUALS(mTable, tab.Get())) {
                    TableInHand nt((Array<Node*>(n)));
#if defined(__SANITIZE_ADDRESS__)
                    NoteTableEvent(BufferOf(nt.Get()), "alloc-presize");
#endif
                    PutTheMapTableIn(nt);
                    sc = n - (((UInteger)n) >> 2);
                }
                como::core::QuasiAtomic::ThreadFenceRelease();
                PUT_INT(this, mSizeCtl, sc);
                como::core::QuasiAtomic::ThreadFenceSequentiallyConsistent();
            }
        } else if (c <= sc || n >= MAXIMUM_CAPACITY) {
            break;
        } else if (VOLATILE_EQUALS(tab.Get(), mTable)) {
            Integer rs = ResizeStamp(n);
            if (COMPARE_AND_SWAP_INT(this, mSizeCtl, sc, (rs << RESIZE_STAMP_SHIFT) + 2)) {
                Transfer(tab, nullptr);
            }
        }
    }
}

void ConcurrentHashMap::Transfer(
    /* [in] */ Array<Node*>& tab,
    /* [in] */ Array<Node*>* nextTab)
{
    /**
     * The table this transfer moves the nodes into, when the caller does not
     * hand one in. It has to outlive the if below: nextTab is made to point
     * at it, and it is used - as nextTab - for the rest of the transfer.
     */
    TableInHand nt;
    Integer n = tab.GetLength();
    Integer stride;
    if ((stride = (GetNCPU() > 1) ? (((UInteger)n) >> 3) / GetNCPU() : n) < MIN_TRANSFER_STRIDE) {
        stride = MIN_TRANSFER_STRIDE;  // subdivide range
    }
    if (nullptr == nextTab) {
        nt = Array<Node*>(n << 1);
#if defined(__SANITIZE_ADDRESS__)
        NoteTableEvent(BufferOf(nt.Get()), "alloc-resize");
#endif
        nextTab = &nt.Get();
        PutTheNextTableIn(nt);
        como::core::QuasiAtomic::ThreadFenceRelease();
        PUT_INT(this, mTransferIndex, n);
        como::core::QuasiAtomic::ThreadFenceSequentiallyConsistent();
    }
    Integer nextn = nextTab->GetLength();
    AutoPtr<ForwardingNode> fwd = new ForwardingNode(*nextTab);
#if defined(__SANITIZE_ADDRESS__)
    /** The node holds the next table: a hand of its own. */
    NoteHand(BufferOf(*nextTab), "fwd");
#endif
    Boolean advance = true;
    Boolean finishing = false;  // to ensure sweep before committing nextTab
    for (Integer i = 0, bound = 0;;) {
        AutoPtr<Node> f;
        Integer fh;
        while (advance) {
            Integer nextIndex, nextBound;
            if (--i >= bound || finishing) {
                advance = false;
            } else if ((nextIndex = GET_INT(this, mTransferIndex)), nextIndex <= 0) {
                i = -1;
                advance = false;
            } else if (COMPARE_AND_SWAP_INT(
                           this, mTransferIndex, nextIndex,
                           nextBound = (nextIndex > stride ? nextIndex - stride : 0))) {
                bound = nextBound;
                i = nextIndex - 1;
                advance = false;
            }
        }
        if (i < 0 || i >= n || i + n >= nextn) {
            Integer sc;
            if (finishing) {
                PutTheNextTableIn(Array<Node*>::Null());
                PutTheMapTableIn(*nextTab);
                como::core::QuasiAtomic::ThreadFenceRelease();
                PUT_INT(this, mSizeCtl, (n << 1) - (((UInteger)n) >> 1));
                como::core::QuasiAtomic::ThreadFenceSequentiallyConsistent();
                return;
            }
            if ((sc = GET_INT(this, mSizeCtl)),
                COMPARE_AND_SWAP_INT(this, mSizeCtl, sc, sc - 1)) {
                if ((sc - 2) != ResizeStamp(n) << RESIZE_STAMP_SHIFT) {
                    return;
                }
                finishing = advance = true;
                i = n;  // recheck before commit
            }
        } else if (nullptr == (f = TabAt(tab, i))) {
            advance = CasTabAt(tab, i, nullptr, (Node*)fwd.Get());
        } else if ((fh = f->mHash) == MOVED) {
            advance = true;  // already processed
        } else {
            AutoLock lock(f);
            AutoPtr<Node> ln, hn;
            /**
             * The bin this thread came to move is looked at again, now that the
             * lock is held: what was read before taking it may have been moved
             * by another pass in the meantime, and a pass that moved it has
             * already written the two halves of this bin into the table being
             * made. Writing them again from a chain that is one node longer, or
             * one shorter, puts back a chain that is not what the table had -
             * the nodes the other pass had moved are lost, while the count of
             * pairs said they were in. java's transfer() makes the same check
             * inside its synchronized block ("if (tabAt(tab, i) == f)").
             */
            if (TabAt(tab, i) != f) {
                /**
                 * This bin has not been moved yet: come back to it, do not step
                 * over it. `advance` is already false here (the walk above
                 * cleared it), so leaving it alone keeps `i` where it is and
                 * the next pass looks at this bin again. It used to be set to
                 * true, which made the next pass step over this bin for good:
                 * whatever was in it was left in the old table and went away
                 * with it - pairs that were put in and counted were no longer
                 * in the table (B287).
                 */
                continue;
            }
            if (fh >= 0) {
                Integer runBit = fh & n;
                AutoPtr<Node> lastRun = f;
                VOLATILE_GET(AutoPtr<Node> p, f->mNext);
                for (; nullptr != p; VOLATILE_GET_INLINE(p, p->mNext)) {
                    Integer b = p->mHash & n;
                    if (b != runBit) {
                        runBit = b;
                        lastRun = p;
                    }
                }
                if (runBit == 0) {
                    ln = lastRun;
                    hn = nullptr;
                } else {
                    hn = lastRun;
                    ln = nullptr;
                }
                for (AutoPtr<Node> p = f; p != lastRun; VOLATILE_GET_INLINE(p, p->mNext)) {
                    Integer ph = p->mHash;
                    AutoPtr<IInterface> pk = p->mKey;
                    VOLATILE_GET(AutoPtr<IInterface> pv, p->mVal);
                    if ((ph & n) == 0) {
                        ln = new Node(ph, pk, pv, ln);
                    } else {
                        hn = new Node(ph, pk, pv, hn);
                    }
                }
                SetTabAt(*nextTab, i, ln);
                SetTabAt(*nextTab, i + n, hn);
                SetTabAt(tab, i, fwd);
                advance = true;
            } else if (nullptr != f->Probe(IID_TreeBin)) {
                TreeBin* t = (TreeBin*)f.Get();
                AutoPtr<TreeNode> lo, loTail;
                AutoPtr<TreeNode> hi, hiTail;
                Integer lc = 0, hc = 0;
                VOLATILE_GET(AutoPtr<Node> e, t->mFirst.Get());
                for (; nullptr != e; VOLATILE_GET_INLINE(e, e->mNext)) {
                    Integer h = e->mHash;
                    VOLATILE_GET(IInterface * val, e->mVal);
                    AutoPtr<TreeNode> p = new TreeNode(h, e->mKey, val, nullptr, nullptr);
                    if ((h & n) == 0) {
                        if (nullptr == (p->mPrev = loTail)) {
                            lo = p;
                        } else {
                            VOLATILE_SET(loTail->mNext, p);
                        }
                        loTail = p;
                        ++lc;
                    } else {
                        if (nullptr == (p->mPrev = hiTail)) {
                            hi = p;
                        } else {
                            VOLATILE_SET(hiTail->mNext, p);
                        }
                        hiTail = p;
                        ++hc;
                    }
                }
                ln = (lc <= UNTREEIFY_THRESHOLD) ? Untreeify(lo) : (hc != 0) ? new TreeBin(lo) : t;
                hn = (hc <= UNTREEIFY_THRESHOLD) ? Untreeify(hi) : (lc != 0) ? new TreeBin(hi) : t;
                SetTabAt(*nextTab, i, ln);
                SetTabAt(*nextTab, i + n, hn);
                SetTabAt(tab, i, fwd);
                advance = true;
            }
        }
    }
}

/**
 * The counter cells, and only a set that was really this map's: the count of
 * writes is read before and after the copy, the same way ReadTheMapTable() does
 * it for the table (see mTableSeq).
 */
Array<ConcurrentHashMap::CounterCell*> ConcurrentHashMap::ReadTheCells()
{
    // The handle is counted: it is copied under the lock that guards it, and
    // only then is the sequence looked at (B276).
    std::lock_guard<std::mutex> guard(mCellsLock);
    for (Integer taken = 0; taken < 64; taken++) {
        Integer before = GET_INT(this, mCellsSeq);
        como::core::QuasiAtomic::ThreadFenceAcquire();
        if (0 != (before & 1)) {
            continue;
        }
        Array<CounterCell*> answer;
        VOLATILE_GET(answer, mCounterCells);
        como::core::QuasiAtomic::ThreadFenceAcquire();
        if (before == GET_INT(this, mCellsSeq)) {
            return answer;
        }
    }
    Array<CounterCell*> answer;
    VOLATILE_GET(answer, mCounterCells);
    return answer;
}

/** Puts a set of counter cells in place, with the count of writes kept around it. */
void ConcurrentHashMap::PutTheCellsIn(
    /* [in] */ const Array<CounterCell*>& fresh)
{
    // The swap lets the old handle go, so it stands under the same lock as
    // the reading of it (B276).
    std::lock_guard<std::mutex> guard(mCellsLock);
    GET_AND_ADD_INT(this, mCellsSeq, 1);
    VOLATILE_SET(mCounterCells, fresh);
    GET_AND_ADD_INT(this, mCellsSeq, 1);
}

/** Whether the cells are still the set a thread looked at. */
Boolean ConcurrentHashMap::CellsAre(
    /* [in] */ Array<CounterCell*>& as)
{
    Array<CounterCell*> now = ReadTheCells();
    return now == as;
}

Long ConcurrentHashMap::SumCount()
{
    Array<CounterCell*> as = ReadTheCells();
    AutoPtr<CounterCell> a;
    // mBaseCount is answered by a compare-and-swap in AddCount, and a
    // plain read of a Long is two reads: on a 32-bit machine the half
    // of it that is read first may come from one value and the other
    // half from the next, which is a count no thread ever held.
    Long sum;
    sum = GET_LONG(this, mBaseCount);
    if (!as.IsNull()) {
        for (Integer i = 0; i < as.GetLength(); ++i) {
            if (nullptr != (a = ReadTheCellSlot(&as[i]))) {
                Long v = GET_LONG(a, mValue);
                sum += v;
            }
        }
    }
    return sum;
}

void ConcurrentHashMap::FullAddCount(
    /* [in] */ Long x,
    /* [in] */ Boolean wasUncontended)
{
    Integer h;
    if ((h = ThreadLocalRandom::GetProbe()) == 0) {
        ThreadLocalRandom::LocalInit();
        h = ThreadLocalRandom::GetProbe();
        wasUncontended = true;
    }
    Boolean collide = false;
    for (;;) {
        Array<CounterCell*> as;
        AutoPtr<CounterCell> a;
        Integer n;
        Long v;
        if (((as = ReadTheCells()), !as.IsNull()) && (n = as.GetLength()) > 0) {
            if (nullptr == (a = ReadTheCellSlot(&as[(n - 1) & h]))) {
                if ((GET_INT(this, mCellsBusy) == 0)) {  // Try to attach new Cell
                    AutoPtr<CounterCell> r = new CounterCell(x);
                    if ((GET_INT(this, mCellsBusy) == 0) &&
                        COMPARE_AND_SWAP_INT(this, mCellsBusy, 0, 1)) {
                        Boolean created = false;
                        Array<CounterCell*> rs;
                        Integer m, j;
                        if (((rs = ReadTheCells()), !rs.IsNull()) &&
                            (m = rs.GetLength()) > 0 && nullptr == rs[j = (m - 1) & h]) {
                            PutTheCellSlot(&rs[j], r.Get());
                            created = true;
                        }
                        PUT_INT(this, mCellsBusy, 0);
                        if (created) {
                            break;
                        }
                        continue;  // Slot is now non-empty
                    }
                }
                collide = false;
            } else if (!wasUncontended) {  // CAS already known to fail
                wasUncontended = true;     // Continue after rehash
            } else if ((v = GET_LONG(a, mValue)),
                       COMPARE_AND_SWAP_LONG(a, mValue, v, v + x)) {
                break;
            } else if (!CellsAre(as) || n >= GetNCPU()) {
                collide = false;  // At max size or stale
            } else if (!collide) {
                collide = true;
            } else if ((GET_INT(this, mCellsBusy) == 0) &&
                       COMPARE_AND_SWAP_INT(this, mCellsBusy, 0, 1)) {
                if (CellsAre(as)) {  // Expand table unless stale
                    Array<CounterCell*> rs(n << 1);

                    if (rs.IsNull()) {
                        return;
                    }
                    for (Integer i = 0; i < n; ++i) {
                        rs.Set(i, ReadTheCellSlot(&as[i]));
                    }
                    PutTheCellsIn(rs);
                }
                PUT_INT(this, mCellsBusy, 0);
                collide = false;
                continue;  // Retry with expanded table
            }
            h = ThreadLocalRandom::AdvanceProbe(h);
        } else if ((GET_INT(this, mCellsBusy) == 0) && CellsAre(as) &&
                   COMPARE_AND_SWAP_INT(this, mCellsBusy, 0, 1)) {
            Boolean init = false;
            if (CellsAre(as)) {
                Array<CounterCell*> rs(2);

                if (rs.IsNull()) {
                    return;
                }
                PutTheCellSlot(&rs[h & 1], new CounterCell(x));
                PutTheCellsIn(rs);
                init = true;
            }
            PUT_INT(this, mCellsBusy, 0);
            if (init) {
                break;
            }
        } else if ((v = GET_LONG(this, mBaseCount)),
                   COMPARE_AND_SWAP_LONG(this, mBaseCount, v, v + x)) {
            break;
        }
    }
}

void ConcurrentHashMap::TreeifyBin(
    /* [in] */ Array<Node*>& tab,
    /* [in] */ Integer index)
{
    AutoPtr<Node> b;
    Integer n;
    if (!tab.IsNull()) {
        if ((n = tab.GetLength()) < MIN_TREEIFY_CAPACITY) {
            TryPresize(n << 1);
        } else if (nullptr != (b = TabAt(tab, index)) && b->mHash >= 0) {
            AutoLock lock(b);
            if (TabAt(tab, index) == b) {
                AutoPtr<TreeNode> hd, tl;
                for (AutoPtr<Node> e = b; nullptr != e; VOLATILE_GET_INLINE(e, e->mNext)) {
                    VOLATILE_GET(IInterface * val, e->mVal);
                    AutoPtr<TreeNode> p = new TreeNode(e->mHash, e->mKey, val, nullptr, nullptr);
                    if (nullptr == (p->mPrev = tl)) {
                        hd = p;
                    } else {
                        VOLATILE_SET(tl->mNext, p);
                    }
                    tl = p;
                }
                SetTabAt(tab, index, new TreeBin(hd));
            }
        }
    }
}

AutoPtr<ConcurrentHashMap::Node> ConcurrentHashMap::Untreeify(
    /* [in] */ Node* b)
{
    AutoPtr<Node> hd, tl;
    for (AutoPtr<Node> q = b; nullptr != q; VOLATILE_GET_INLINE(q, q->mNext)) {
        VOLATILE_GET(IInterface * val, q->mVal);
        AutoPtr<Node> p = new Node(q->mHash, q->mKey, val, nullptr);
        if (nullptr == tl) {
            hd = p;
        } else {
            VOLATILE_SET(tl->mNext, p);
        }
        tl = p;
    }
    return hd;
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(ConcurrentHashMap::Node, SyncObject, IMapEntry);

ECode ConcurrentHashMap::Node::GetKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    key = mKey;
    return NOERROR;
}

ECode ConcurrentHashMap::Node::GetValue(
    /* [out] */ AutoPtr<IInterface>& value)
{
    VOLATILE_GET(value, mVal);
    return NOERROR;
}

ECode ConcurrentHashMap::Node::GetHashCode(
    /* [out] */ Long& hash)
{
    VOLATILE_GET(IInterface * val, mVal);
    Long keyHash = 0;
    Long valueHash = 0;
    FAIL_RETURN(como::util::ElementHashCode(mKey, keyHash));
    FAIL_RETURN(como::util::ElementHashCode(val, valueHash));
    hash = keyHash ^ valueHash;
    return NOERROR;
}

ECode ConcurrentHashMap::Node::ToString(
    /* [out] */ String& desc)
{
    desc = Helpers::MapEntryToString(mKey, mVal);
    return NOERROR;
}

ECode ConcurrentHashMap::Node::SetValue(
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode ConcurrentHashMap::Node::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    IMapEntry* entry = IMapEntry::Probe(obj);
    if (nullptr == entry) {
        result = false;
        return NOERROR;
    }
    AutoPtr<IInterface> k, v;
    entry->GetKey(k);
    Boolean keySame = false;
    FAIL_RETURN(ElementEquals(k, mKey, keySame));
    if (!keySame) {
        result = false;
        return NOERROR;
    }
    entry->GetValue(v);
    if (nullptr == v) {
        result = false;
        return NOERROR;
    }
    VOLATILE_GET(AutoPtr<IInterface> val, mVal);
    FAIL_RETURN(ElementEquals(v, val, result));
    return NOERROR;
}

ECode ConcurrentHashMap::Node::Find(
    /* [in] */ Integer h,
    /* [in] */ IInterface* k,
    /* [out] */ AutoPtr<Node>& node)
{
    node = nullptr;
    AutoPtr<Node> e = this;
    if (nullptr != k) {
        do {
            AutoPtr<IInterface> ek;
            Boolean keySame = false;
            if (e->mHash == h) {
                ek = e->mKey;
                FAIL_RETURN(ElementEquals(k, ek, keySame));
            }
            if (e->mHash == h && keySame) {
                node = e;
                return NOERROR;
            }
        } while (VOLATILE_GET_INLINE(e, e->mNext), nullptr != e);
    }
    return NOERROR;
}

//-------------------------------------------------------------------------

IInterface* ConcurrentHashMap::ForwardingNode::Probe(
    /* [in] */ const InterfaceID& iid)
{
    if (iid == IID_ForwardingNode) {
        return (IInterface*)(IObject*)this;
    }
    return Node::Probe(iid);
}

ECode ConcurrentHashMap::ForwardingNode::Find(
    /* [in] */ Integer h,
    /* [in] */ IInterface* k,
    /* [out] */ AutoPtr<Node>& node)
{
    // loop to avoid arbitrarily deep recursion on forwarding nodes
    TableInHand tab(ReadTheTable(mNextTable));
OUTER:
    for (;;) {
        AutoPtr<Node> e;
        Integer n;
        if (nullptr == k || tab.IsNull() || (n = tab.GetLength()) == 0 ||
            nullptr == (e = TabAt(tab, (n - 1) & h))) {
            return NOERROR;
        }
        for (;;) {
            Integer eh;
            AutoPtr<IInterface> ek;
            Boolean keySame = false;
            if ((eh = e->mHash) == h) {
                ek = e->mKey;
                FAIL_RETURN(ElementEquals(k, ek, keySame));
            }
            if ((eh = e->mHash) == h && keySame) {
                node = e;
                return NOERROR;
            }
            if (eh < 0) {
                if (nullptr != e->Probe(IID_ForwardingNode)) {
                    tab = ReadTheNextTableOf((ForwardingNode*)e.Get());
                    goto OUTER;
                } else {
                    return e->Find(h, k, node);
                }
            }
            if (VOLATILE_GET_INLINE(e, e->mNext), nullptr == e) {
                return NOERROR;
            }
        }
    }
}

//-------------------------------------------------------------------------

IInterface* ConcurrentHashMap::ReservationNode::Probe(
    /* [in] */ const InterfaceID& iid)
{
    if (iid == IID_ReservationNode) {
        return (IInterface*)(IObject*)this;
    }
    return Node::Probe(iid);
}

ECode ConcurrentHashMap::ReservationNode::Find(
    /* [in] */ Integer h,
    /* [in] */ IInterface* k,
    /* [out] */ AutoPtr<Node>& node)
{
    node = nullptr;
    return NOERROR;
}

//-------------------------------------------------------------------------

ECode ConcurrentHashMap::TreeNode::Find(
    /* [in] */ Integer h,
    /* [in] */ IInterface* k,
    /* [out] */ AutoPtr<Node>& node)
{
    AutoPtr<TreeNode> treeNode;
    FAIL_RETURN(FindTreeNode(h, k, false, treeNode));
    if (nullptr != treeNode) {
        node = treeNode;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::TreeNode::FindTreeNode(
    /* [in] */ Integer h,
    /* [in] */ IInterface* k,
    /* [in] */ Boolean compare,
    /* [out] */ AutoPtr<TreeNode>& node)
{
    node = nullptr;
    if (nullptr == k) {
        return NOERROR;
    }
    AutoPtr<TreeNode> p = this;
    do {
        Integer ph, dir;
        AutoPtr<IInterface> pk;
        AutoPtr<TreeNode> q, pl = p->mLeft, pr = p->mRight;
        if ((ph = p->mHash) > h) {
            p = pl;
        } else if (ph < h) {
            p = pr;
        } else {
            // What the key's own equals refuses comes out of the walk (B207).
            pk = p->mKey;
            Boolean keySame = false;
            FAIL_RETURN(ElementEquals(k, pk, keySame));
            if (keySame) {
                node = p;
                return NOERROR;
            }
            if (nullptr == pl) {
                p = pr;
            } else if (nullptr == pr) {
                p = pl;
            } else if ((compare || nullptr != IComparable::Probe(k)) &&
                       (dir = CompareComparables(k, pk)) != 0) {
                p = (dir < 0) ? pl : pr;
            } else {
                FAIL_RETURN(pr->FindTreeNode(h, k, compare, q));
                if (nullptr != q) {
                    node = q;
                    return NOERROR;
                }
                p = pl;
            }
        }
    } while (nullptr != p);
    return NOERROR;
}

//-------------------------------------------------------------------------

ConcurrentHashMap::TreeBin::TreeBin(
    /* [in] */ TreeNode* b)
    : Node(TREEBIN, nullptr, nullptr, nullptr)
{
    VOLATILE_SET(mFirst, b);
    AutoPtr<TreeNode> r;
    for (AutoPtr<TreeNode> x = b, next; nullptr != x; x = next) {
        VOLATILE_GET(next, (TreeNode*)x->mNext.Get());
        x->mLeft = x->mRight = nullptr;
        if (nullptr == r) {
            x->mParent = nullptr;
            x->mRed = false;
            r = x;
        } else {
            AutoPtr<IInterface> k = x->mKey;
            Integer h = x->mHash;
            Boolean compare = false;
            for (AutoPtr<TreeNode> p = r;;) {
                Integer dir, ph;
                AutoPtr<IInterface> pk = p->mKey;
                if ((ph = p->mHash) > h) {
                    dir = -1;
                } else if (ph < h) {
                    dir = 1;
                } else if ((!compare && (compare = nullptr != IComparable::Probe(k), !compare)) ||
                           (dir = CompareComparables(k, pk)) == 0) {
                    dir = TieBreakOrder(k, pk);
                }
                AutoPtr<TreeNode> xp = p;
                if (nullptr == (p = (dir <= 0) ? p->mLeft : p->mRight)) {
                    x->mParent = xp;
                    if (dir <= 0) {
                        xp->mLeft = x;
                    } else {
                        xp->mRight = x;
                    }
                    r = BalanceInsertion(r, x);
                    break;
                }
            }
        }
    }
    mRoot = r;
    CHECK(CheckInvariants(mRoot));
}

IInterface* ConcurrentHashMap::TreeBin::Probe(
    /* [in] */ const InterfaceID& iid)
{
    if (iid == IID_TreeBin) {
        return (IInterface*)(IObject*)this;
    }
    return Node::Probe(iid);
}

Integer ConcurrentHashMap::TreeBin::TieBreakOrder(
    /* [in] */ IInterface* a,
    /* [in] */ IInterface* b)
{
    Integer d = 0;
    if (nullptr == a || nullptr == b ||
        (d = Object::GetCoclassName(a).Compare(Object::GetCoclassName(b))) == 0) {
        d = Object::GetHashCode(a) <= Object::GetHashCode(b) ? -1 : 1;
    }
    return d;
}

void ConcurrentHashMap::TreeBin::LockRoot()
{
    if (!COMPARE_AND_SWAP_INT(this, mLockState, 0, WRITER)) {
        ContendedLock();  // offload to separate method
    }
}

void ConcurrentHashMap::TreeBin::UnlockRoot()
{
    mLockState = 0;
}

void ConcurrentHashMap::TreeBin::ContendedLock()
{
    Boolean waiting = false;
    for (Integer s;;) {
        if (((s = mLockState) & ~WAITER) == 0) {
            if (COMPARE_AND_SWAP_INT(this, mLockState, s, WRITER)) {
                if (waiting) {
                    mWaiter = nullptr;
                }
                return;
            }
        } else if ((s & WAITER) == 0) {
            if (COMPARE_AND_SWAP_INT(this, mLockState, s, s | WAITER)) {
                waiting = true;
                CThread::GetCurrentThread(&mWaiter);
            }
        } else if (waiting) {
            LockSupport::Park((IObject*)this);
        }
    }
}

ECode ConcurrentHashMap::TreeBin::Find(
    /* [in] */ Integer h,
    /* [in] */ IInterface* k,
    /* [out] */ AutoPtr<Node>& node)
{
    node = nullptr;
    if (nullptr != k) {
        for (AutoPtr<Node> e = mFirst.Get(); nullptr != e;) {
            Integer s;
            AutoPtr<IInterface> ek;
            VOLATILE_GET(s, mLockState);
            if ((s & (WAITER | WRITER)) != 0) {
                Boolean keySame = false;
                if (e->mHash == h) {
                    ek = e->mKey;
                    FAIL_RETURN(ElementEquals(k, ek, keySame));
                }
                if (e->mHash == h && keySame) {
                    node = e;
                    return NOERROR;
                }
                VOLATILE_GET(e, e->mNext);
            } else if (COMPARE_AND_SWAP_INT(this, mLockState, s, s + READER)) {
                // The tree is walked once under the read lock, and then this
                // ask is over: without the break the loop comes back round
                // with e still the bin's first node, takes the read lock
                // again, and never ends (B206 - java's TreeBin.find breaks
                // out of the loop here too).
                AutoPtr<TreeNode> r, p;
                if (nullptr != mRoot) {
                    FAIL_RETURN(mRoot->FindTreeNode(h, k, false, p));
                }
                AutoPtr<IThread> w;
                if (GET_AND_ADD_INT(this, mLockState, -READER) == (READER | WAITER) &&
                    nullptr != (w = mWaiter)) {
                    LockSupport::Unpark(w);
                }
                if (nullptr != p) {
                    node = p;
                    return NOERROR;
                }
                break;
            }
        }
    }
    return NOERROR;
}

ECode ConcurrentHashMap::TreeBin::PutTreeVal(
    /* [in] */ Integer h,
    /* [in] */ IInterface* k,
    /* [in] */ IInterface* v,
    /* [out] */ AutoPtr<TreeNode>& node)
{
    node = nullptr;
    Boolean compare = false;
    Boolean searched = false;
    for (AutoPtr<TreeNode> p = mRoot;;) {
        Integer dir, ph;
        AutoPtr<IInterface> pk;
        if (nullptr == p) {
            mFirst = mRoot = new TreeNode(h, k, v, nullptr, nullptr);
            break;
        } else if ((ph = p->mHash) > h) {
            dir = -1;
        } else if (ph < h) {
            dir = 1;
        } else {
            Boolean keySame = false;
            pk = p->mKey;
            FAIL_RETURN(ElementEquals(k, pk, keySame));
            if (keySame) {
                node = p;
                return NOERROR;
            }
            if ((!compare && (compare = nullptr != IComparable::Probe(k), !compare)) ||
                   (dir = CompareComparables(k, pk)) == 0) {
                if (!searched) {
                    AutoPtr<TreeNode> ch;
                    AutoPtr<TreeNode> q;
                    searched = true;
                    if (nullptr != (ch = p->mLeft)) {
                        FAIL_RETURN(ch->FindTreeNode(h, k, compare, q));
                    }
                    if (nullptr == q && nullptr != (ch = p->mRight)) {
                        FAIL_RETURN(ch->FindTreeNode(h, k, compare, q));
                    }
                    if (nullptr != q) {
                        node = q;
                        return NOERROR;
                    }
                }
                dir = TieBreakOrder(k, pk);
            }
        }

        AutoPtr<TreeNode> xp = p;
        if (nullptr == (p = dir <= 0 ? p->mLeft : p->mRight)) {
            AutoPtr<TreeNode> x, f = mFirst;
            mFirst = x = new TreeNode(h, k, v, f, xp);
            if (nullptr != f) {
                f->mPrev = x;
            }
            if (dir <= 0) {
                xp->mLeft = x;
            } else {
                xp->mRight = x;
            }
            if (!xp->mRed) {
                x->mRed = true;
            } else {
                LockRoot();
                mRoot = BalanceInsertion(mRoot, x);
                UnlockRoot();
            }
            break;
        }
    }
    CHECK(CheckInvariants(mRoot));
    return NOERROR;
}

Boolean ConcurrentHashMap::TreeBin::RemoveTreeNode(
    /* [in] */ TreeNode* p)
{
    VOLATILE_GET(AutoPtr<TreeNode> next, (TreeNode*)p->mNext.Get());
    AutoPtr<TreeNode> pred = p->mPrev;  // unlink traversal pointers
    AutoPtr<TreeNode> r, rl;
    if (nullptr == pred) {
        mFirst = next;
    } else {
        VOLATILE_SET(pred->mNext, next);
    }
    if (nullptr != next) {
        next->mPrev = pred;
    }
    if (nullptr == mFirst) {
        mRoot = nullptr;
        return true;
    }
    if (nullptr == (r = mRoot) || nullptr == r->mRight ||  // too small
        nullptr == (rl = r->mLeft) || nullptr == rl->mLeft) {
        return true;
    }
    LockRoot();
    AutoPtr<TreeNode> replacement;
    AutoPtr<TreeNode> pl = p->mLeft;
    AutoPtr<TreeNode> pr = p->mRight;
    if (nullptr != pl && nullptr != pr) {
        AutoPtr<TreeNode> s = pr, sl;
        while (nullptr != (sl = s->mLeft)) {  // find successor
            s = sl;
        }
        Boolean c = s->mRed;
        s->mRed = p->mRed;
        p->mRed = c;  // swap colors
        AutoPtr<TreeNode> sr = s->mRight;
        AutoPtr<TreeNode> pp = p->mParent;
        if (s == pr) {  // p was s's direct parent
            p->mParent = s;
            s->mRight = p;
        } else {
            AutoPtr<TreeNode> sp = s->mParent;
            if (nullptr != (p->mParent = sp)) {
                if (s == sp->mLeft) {
                    sp->mLeft = p;
                } else {
                    sp->mRight = p;
                }
            }
            if (nullptr != (s->mRight = pr)) {
                pr->mParent = s;
            }
        }
        p->mLeft = nullptr;
        if (nullptr != (p->mRight = sr)) {
            sr->mParent = p;
        }
        if (nullptr != (s->mLeft = pl)) {
            pl->mParent = s;
        }
        if (nullptr == (s->mParent = pp)) {
            r = s;
        } else if (p == pp->mLeft) {
            pp->mLeft = s;
        } else {
            pp->mRight = s;
        }
        if (nullptr != sr) {
            replacement = sr;
        } else {
            replacement = p;
        }
    } else if (nullptr != pl) {
        replacement = pl;
    } else if (nullptr != pr) {
        replacement = pr;
    } else {
        replacement = p;
    }
    if (replacement != p) {
        AutoPtr<TreeNode> pp = replacement->mParent = p->mParent;
        if (nullptr == pp) {
            r = replacement;
        } else if (p == pp->mLeft) {
            pp->mLeft = replacement;
        } else {
            pp->mRight = replacement;
        }
        p->mLeft = p->mRight = p->mParent = nullptr;
    }

    mRoot = p->mRed ? r : BalanceDeletion(r, replacement);

    if (p == replacement) {  // detach pointers
        AutoPtr<TreeNode> pp;
        if (nullptr != (pp = p->mParent)) {
            if (p == pp->mLeft) {
                pp->mLeft = nullptr;
            } else if (p == pp->mRight) {
                pp->mRight = nullptr;
            }
            p->mParent = nullptr;
        }
    }
    UnlockRoot();
    CHECK(CheckInvariants(mRoot));
    return false;
}

AutoPtr<ConcurrentHashMap::TreeNode> ConcurrentHashMap::TreeBin::RotateLeft(
    /* [in] */ TreeNode* root_,
    /* [in] */ TreeNode* p)
{
    AutoPtr<TreeNode> r, pp, rl, root = root_;
    if (nullptr != p && nullptr != (r = p->mRight)) {
        if (nullptr != (rl = p->mRight = r->mLeft)) {
            rl->mParent = p;
        }
        if (nullptr == (pp = r->mParent = p->mParent)) {
            (root = r)->mRed = false;
        } else if (pp->mLeft == p) {
            pp->mLeft = r;
        } else {
            pp->mRight = r;
        }
        r->mLeft = p;
        p->mParent = r;
    }
    return root;
}

AutoPtr<ConcurrentHashMap::TreeNode> ConcurrentHashMap::TreeBin::RotateRight(
    /* [in] */ TreeNode* root_,
    /* [in] */ TreeNode* p)
{
    AutoPtr<TreeNode> l, pp, lr, root = root_;
    if (nullptr != p && nullptr != (l = p->mLeft)) {
        if (nullptr != (lr = p->mLeft = l->mRight)) {
            lr->mParent = p;
        }
        if (nullptr == (pp = l->mParent = p->mParent)) {
            (root = l)->mRed = false;
        } else if (pp->mRight == p) {
            pp->mRight = l;
        } else {
            pp->mLeft = l;
        }
        l->mRight = p;
        p->mParent = l;
    }
    return root;
}

AutoPtr<ConcurrentHashMap::TreeNode> ConcurrentHashMap::TreeBin::BalanceInsertion(
    /* [in] */ TreeNode* root_,
    /* [in] */ TreeNode* x)
{
    AutoPtr<TreeNode> root = root_;
    x->mRed = true;
    for (AutoPtr<TreeNode> xp, xpp, xppl, xppr;;) {
        if (nullptr == (xp = x->mParent)) {
            x->mRed = false;
            return x;
        } else if (!xp->mRed || nullptr == (xpp = xp->mParent)) {
            return root;
        }
        if (xp == (xppl = xpp->mLeft)) {
            if (nullptr != (xppr = xpp->mRight) && xppr->mRed) {
                xppr->mRed = false;
                xp->mRed = false;
                xpp->mRed = true;
                x = xpp;
            } else {
                if (x == xp->mRight) {
                    root = RotateLeft(root, x = xp);
                    xpp = nullptr == (xp = x->mParent) ? nullptr : xp->mParent;
                }
                if (nullptr != xp) {
                    xp->mRed = false;
                    if (nullptr != xpp) {
                        xpp->mRed = true;
                        root = RotateRight(root, xpp);
                    }
                }
            }
        } else {
            if (nullptr != xppl && xppl->mRed) {
                xppl->mRed = false;
                xp->mRed = false;
                xpp->mRed = true;
                x = xpp;
            } else {
                if (x == xp->mLeft) {
                    root = RotateRight(root, x = xp);
                    xpp = nullptr == (xp = x->mParent) ? nullptr : xp->mParent;
                }
                if (nullptr != xp) {
                    xp->mRed = false;
                    if (nullptr != xpp) {
                        xpp->mRed = true;
                        root = RotateLeft(root, xpp);
                    }
                }
            }
        }
    }
}

AutoPtr<ConcurrentHashMap::TreeNode> ConcurrentHashMap::TreeBin::BalanceDeletion(
    /* [in] */ TreeNode* root_,
    /* [in] */ TreeNode* x)
{
    AutoPtr<TreeNode> root = root_;
    for (AutoPtr<TreeNode> xp, xpl, xpr;;) {
        if (nullptr == x || x == root) {
            return root;
        } else if (nullptr == (xp = x->mParent)) {
            x->mRed = false;
            return x;
        } else if (x->mRed) {
            x->mRed = false;
            return root;
        } else if ((xpl = xp->mLeft) == x) {
            if (nullptr != (xpr = xp->mRight) && xpr->mRed) {
                xpr->mRed = false;
                xp->mRed = true;
                root = RotateLeft(root, xp);
                xpr = nullptr == (xp = x->mParent) ? nullptr : xp->mRight;
            }
            if (nullptr == xpr) {
                x = xp;
            } else {
                AutoPtr<TreeNode> sl = xpr->mLeft, sr = xpr->mRight;
                if ((nullptr == sr || !sr->mRed) && (nullptr == sl || !sl->mRed)) {
                    xpr->mRed = true;
                    x = xp;
                } else {
                    if (nullptr == sr || !sr->mRed) {
                        if (nullptr != sl) {
                            sl->mRed = false;
                        }
                        xpr->mRed = true;
                        root = RotateRight(root, xpr);
                        xpr = nullptr == (xp = x->mParent) ? nullptr : xp->mRight;
                    }
                    if (nullptr != xpr) {
                        xpr->mRed = (nullptr == xp) ? false : xp->mRed;
                        if (nullptr != (sr = xpr->mRight)) {
                            sr->mRed = false;
                        }
                    }
                    if (nullptr != xp) {
                        xp->mRed = false;
                        root = RotateLeft(root, xp);
                    }
                    x = root;
                }
            }
        } else {  // symmetric
            if (nullptr != xpl && xpl->mRed) {
                xpl->mRed = false;
                xp->mRed = true;
                root = RotateRight(root, xp);
                xpl = nullptr == (xp = x->mParent) ? nullptr : xp->mLeft;
            }
            if (nullptr == xpl) {
                x = xp;
            } else {
                AutoPtr<TreeNode> sl = xpl->mLeft, sr = xpl->mRight;
                if ((nullptr == sl || !sl->mRed) && (nullptr == sr || !sr->mRed)) {
                    xpl->mRed = true;
                    x = xp;
                } else {
                    if (nullptr == sl || !sl->mRed) {
                        if (nullptr != sr) {
                            sr->mRed = false;
                        }
                        xpl->mRed = true;
                        root = RotateLeft(root, xpl);
                        xpl = nullptr == (xp = x->mParent) ? nullptr : xp->mLeft;
                    }
                    if (nullptr != xpl) {
                        xpl->mRed = (nullptr == xp) ? false : xp->mRed;
                        if (nullptr != (sl = xpl->mLeft)) {
                            sl->mRed = false;
                        }
                    }
                    if (nullptr != xp) {
                        xp->mRed = false;
                        root = RotateRight(root, xp);
                    }
                    x = root;
                }
            }
        }
    }
}

Boolean ConcurrentHashMap::TreeBin::CheckInvariants(
    /* [in] */ TreeNode* t)
{
    AutoPtr<TreeNode> tp = t->mParent, tl = t->mLeft, tr = t->mRight, tb = t->mPrev;
    VOLATILE_GET(AutoPtr<TreeNode> tn, (TreeNode*)t->mNext.Get());
    if (nullptr != tb && !VOLATILE_EQUALS(t, (TreeNode*)tb->mNext.Get())) {
        return false;
    }
    if (nullptr != tn && tn->mPrev != t) {
        return false;
    }
    if (nullptr != tp && t != tp->mLeft && t != tp->mRight) {
        return false;
    }
    if (nullptr != tl && (tl->mParent != t || tl->mHash > t->mHash)) {
        return false;
    }
    if (nullptr != tr && (tr->mParent != t || tr->mHash < t->mHash)) {
        return false;
    }
    if (t->mRed && nullptr != tl && tl->mRed && nullptr != tr && tr->mRed) {
        return false;
    }
    if (nullptr != tl && !CheckInvariants(tl)) {
        return false;
    }
    if (nullptr != tr && !CheckInvariants(tr)) {
        return false;
    }
    return true;
}

//-------------------------------------------------------------------------

AutoPtr<ConcurrentHashMap::Node> ConcurrentHashMap::Traverser::Advance()
{
    AutoPtr<Node> e;
    if (nullptr != (e = mNext)) {
        VOLATILE_GET(e, e->mNext);
    }
    for (;;) {
        TableInHand t;
        Integer i, n;  // must use locals in checks
        if (nullptr != e) {
            return mNext = e;
        }
        if (mBaseIndex >= mBaseLimit || (t = mTab, t.IsNull()) ||
            (n = t.GetLength()) <= (i = mIndex) || i < 0) {
            return mNext = nullptr;
        }
        if (nullptr != (e = TabAt(t, i)) && e->mHash < 0) {
            if (nullptr != e->Probe(IID_ForwardingNode)) {
                /**
                 * The old table is handed to the limbo rather than let go
                 * of by the plain assignment below: a reader may this very
                 * moment be holding the raw pointer it read out of a slot
                 * of it, and a direct drop is not held back by any epoch.
                 */
                Array<Node*> next = ReadTheNextTableOf((ForwardingNode*)e.Get());
                GiveTheTableBack(mTab);
                mTab = next;
                e = nullptr;
                PushState(t, i, n);
                continue;
            } else if (nullptr != e->Probe(IID_TreeBin)) {
                e = ((TreeBin*)e.Get())->mFirst;
            } else {
                e = nullptr;
            }
        }
        if (nullptr != mStack) {
            RecoverState(n);
        } else if ((mIndex = i + mBaseSize) >= n) {
            mIndex = ++mBaseIndex;  // visit upper slots if present
        }
    }
}

void ConcurrentHashMap::Traverser::PushState(
    /* [in] */ Array<Node*>& t,
    /* [in] */ Integer i,
    /* [in] */ Integer n)
{
    AutoPtr<TableStack> s = mSpare;  // reuse if possible
    if (nullptr != s) {
        mSpare = s->mNext;
    } else {
        s = new TableStack();
    }
    s->mTab = t;
    s->mLength = n;
    s->mIndex = i;
    s->mNext = mStack;
    mStack = s;
}

void ConcurrentHashMap::Traverser::RecoverState(
    /* [in] */ Integer n)
{
    AutoPtr<TableStack> s;
    Integer len;
    while (nullptr != (s = mStack) && (mIndex += (len = s->mLength)) >= n) {
        n = len;
        mIndex = s->mIndex;
        Array<Node*> back = s->mTab;
        GiveTheTableBack(mTab);
        mTab = back;
        s->mTab = Array<Node*>::Null();
        AutoPtr<TableStack> next = s->mNext;
        s->mNext = mSpare;  // save for reuse
        mStack = next;
        mSpare = s;
    }
    if (nullptr == s && (mIndex += mBaseSize) >= n) {
        mIndex = ++mBaseIndex;
    }
}

//-------------------------------------------------------------------------

ECode ConcurrentHashMap::BaseIterator::HasNext(
    /* [out] */ Boolean& result)
{
    result = nullptr != mNext;
    return NOERROR;
}

ECode ConcurrentHashMap::BaseIterator::HasMoreElements(
    /* [out] */ Boolean& result)
{
    result = nullptr != mNext;
    return NOERROR;
}

ECode ConcurrentHashMap::BaseIterator::Remove()
{
    AutoPtr<Node> p;
    if (nullptr == (p = mLastReturned)) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    mLastReturned = nullptr;
    mMap->ReplaceNode(p->mKey, nullptr, nullptr);
    return NOERROR;
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_2(ConcurrentHashMap::KeyIterator, LightRefBase, IIterator, IEnumeration);

ECode ConcurrentHashMap::KeyIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<Node> p;
    if (nullptr == (p = mNext)) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    object = p->mKey;
    mLastReturned = p;
    Advance();
    return NOERROR;
}

ECode ConcurrentHashMap::KeyIterator::NextElement(
    /* [out] */ AutoPtr<IInterface>& object)
{
    Next(object);
    return NOERROR;
}

ECode ConcurrentHashMap::KeyIterator::HasNext(
    /* [out] */ Boolean& result)
{
    return BaseIterator::HasNext(result);
}

ECode ConcurrentHashMap::KeyIterator::Remove()
{
    return BaseIterator::Remove();
}

ECode ConcurrentHashMap::KeyIterator::HasMoreElements(
    /* [out] */ Boolean& result)
{
    return BaseIterator::HasMoreElements(result);
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_2(ConcurrentHashMap::ValueIterator, LightRefBase, IIterator,
                            IEnumeration);

ECode ConcurrentHashMap::ValueIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<Node> p;
    if (nullptr == (p = mNext)) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    VOLATILE_GET(object, p->mVal);
    mLastReturned = p;
    Advance();
    return NOERROR;
}

ECode ConcurrentHashMap::ValueIterator::NextElement(
    /* [out] */ AutoPtr<IInterface>& object)
{
    Next(object);
    return NOERROR;
}

ECode ConcurrentHashMap::ValueIterator::HasNext(
    /* [out] */ Boolean& result)
{
    return BaseIterator::HasNext(result);
}

ECode ConcurrentHashMap::ValueIterator::Remove()
{
    return BaseIterator::Remove();
}

ECode ConcurrentHashMap::ValueIterator::HasMoreElements(
    /* [out] */ Boolean& result)
{
    return BaseIterator::HasMoreElements(result);
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_LIGHT_1(ConcurrentHashMap::EntryIterator, LightRefBase, IIterator);

ECode ConcurrentHashMap::EntryIterator::Next(
    /* [out] */ AutoPtr<IInterface>& object)
{
    AutoPtr<Node> p;
    if (nullptr == (p = mNext)) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    AutoPtr<IInterface> k = p->mKey;
    VOLATILE_GET(AutoPtr<IInterface> v, p->mVal);
    mLastReturned = p;
    Advance();
    object = (IMapEntry*)new MapEntry(k, v, mMap);
    return NOERROR;
}

ECode ConcurrentHashMap::EntryIterator::HasNext(
    /* [out] */ Boolean& result)
{
    return BaseIterator::HasNext(result);
}

ECode ConcurrentHashMap::EntryIterator::Remove()
{
    return BaseIterator::Remove();
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(ConcurrentHashMap::MapEntry, Object, IMapEntry);

ECode ConcurrentHashMap::MapEntry::GetKey(
    /* [out] */ AutoPtr<IInterface>& key)
{
    key = mKey;
    return NOERROR;
}

ECode ConcurrentHashMap::MapEntry::GetValue(
    /* [out] */ AutoPtr<IInterface>& value)
{
    value = mVal;
    return NOERROR;
}

ECode ConcurrentHashMap::MapEntry::GetHashCode(
    /* [out] */ Long& hash)
{
    Long keyHash = 0;
    Long valueHash = 0;
    FAIL_RETURN(como::util::ElementHashCode(mKey, keyHash));
    FAIL_RETURN(como::util::ElementHashCode(mVal, valueHash));
    hash = keyHash ^ valueHash;
    return NOERROR;
}

ECode ConcurrentHashMap::MapEntry::ToString(
    /* [out] */ String& desc)
{
    desc = Helpers::MapEntryToString(mKey, mVal);
    return NOERROR;
}

ECode ConcurrentHashMap::MapEntry::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    IMapEntry* entry = IMapEntry::Probe(obj);
    if (nullptr == entry) {
        result = false;
        return NOERROR;
    }
    AutoPtr<IInterface> k, v;
    entry->GetKey(k);
    entry->GetValue(v);
    if (nullptr == k || nullptr == v) {
        result = false;
        return NOERROR;
    }
    Boolean keySame = false, valueSame = false;
    FAIL_RETURN(ElementEquals(k, mKey, keySame));
    FAIL_RETURN(ElementEquals(v, mVal, valueSame));
    result = keySame && valueSame;
    return NOERROR;
}

ECode ConcurrentHashMap::MapEntry::SetValue(
    /* [in] */ IInterface* value,
    /* [out] */ IInterface** prevValue)
{
    if (nullptr == value) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    if (nullptr != prevValue) {
        *prevValue = mVal;
        REFCOUNT_ADD(*prevValue);
    }
    mVal = value;
    mMap->Put(mKey, mVal);
    return NOERROR;
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_2(ConcurrentHashMap::CollectionView, SyncObject, ICollection, ISerializable);

ECode ConcurrentHashMap::CollectionView::Clear()
{
    return mMap->Clear();
}

ECode ConcurrentHashMap::CollectionView::GetSize(
    /* [out] */ Integer& size)
{
    return mMap->GetSize(size);
}

ECode ConcurrentHashMap::CollectionView::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return mMap->IsEmpty(empty);
}

ECode ConcurrentHashMap::CollectionView::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    Long sz;
    mMap->GetMappingCount(sz);
    if (sz > MAX_ARRAY_SIZE) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Integer n = sz;
    Array<IInterface*> r(n);
    Array<IInterface*>* rHeld = nullptr;
    Integer i = 0;
    FOR_EACH(IInterface*, e, , this)
    {
        if (i == n) {
            if (n >= MAX_ARRAY_SIZE) {
                return E_OUT_OF_MEMORY_ERROR;
            }
            if (n >= MAX_ARRAY_SIZE - (((UInteger)MAX_ARRAY_SIZE) >> 1) - 1) {
                n = MAX_ARRAY_SIZE;
            } else {
                n += (((UInteger)n) >> 1) + 1;
            }
            Arrays::CopyOf(r, n, &rHeld);
            if (nullptr != rHeld) {
                r = *rHeld;
                delete rHeld;
            }
        }
        r.Set(i++, e);
    }
    END_FOR_EACH();
    if (i == n) {
        *objs = new Array<IInterface*>(r);
        return NOERROR;
    } else {
        return Arrays::CopyOf(r, i, objs);
    }
}

ECode ConcurrentHashMap::CollectionView::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    Long sz;
    mMap->GetMappingCount(sz);
    if (sz > MAX_ARRAY_SIZE) {
        return E_OUT_OF_MEMORY_ERROR;
    }
    Integer n = sz;
    Array<IInterface*> r(n);
    Array<IInterface*>* rHeld = nullptr;
    Integer i = 0;
    FOR_EACH(IInterface*, e, , this)
    {
        if (i == n) {
            if (n >= MAX_ARRAY_SIZE) {
                return E_OUT_OF_MEMORY_ERROR;
            }
            if (n >= MAX_ARRAY_SIZE - (((UInteger)MAX_ARRAY_SIZE) >> 1) - 1) {
                n = MAX_ARRAY_SIZE;
            } else {
                n += (((UInteger)n) >> 1) + 1;
            }
            Arrays::CopyOf(r, n, &rHeld);
            if (nullptr != rHeld) {
                r = *rHeld;
                delete rHeld;
            }
        }
        r.Set(i++, e->Probe(iid));
    }
    END_FOR_EACH();
    if (i == n) {
        *objs = new Array<IInterface*>(r);
        return NOERROR;
    } else {
        return Arrays::CopyOf(r, i, objs);
    }
}

ECode ConcurrentHashMap::CollectionView::ToString(
    /* [out] */ String& desc)
{
    AutoPtr<IStringBuilder> sb;
    CStringBuilder::New(IID_IStringBuilder, (IInterface**)&sb);
    sb->Append(U'[');
    FOR_EACH(IInterface*, e, , this)
    {
        if (IInterface::Equals(e, (IObject*)this)) {
            sb->Append(String("(this Collection)"));
        } else {
            sb->Append(Object::ToString(e));
        }
        FAIL_RETURN(it->HasNext(hasNext));
        if (!hasNext) {
            break;
        }
        sb->Append(U',');
        sb->Append(U' ');
    }
    END_FOR_EACH();
    sb->Append(U']');
    return sb->ToString(desc);
}

ECode ConcurrentHashMap::CollectionView::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    /**
     * Nothing where a gathering of things is wanted is refused, the way the
     * two neighbours below refuse it and the way
     * java.util.AbstractCollection refuses it; walking a gathering that is
     * not there reads through nothing at all.
     */
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }

    if (c != (ICollection*)this) {
        FOR_EACH(IInterface*, e, , c)
        {
            Boolean contains;
            if (nullptr == e || (Contains(e, contains), !contains)) {
                result = false;
                return NOERROR;
            }
        }
        END_FOR_EACH();
    }
    result = true;
    return NOERROR;
}

ECode ConcurrentHashMap::CollectionView::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Boolean modified = false;
    FOR_EACH(IInterface*, e, , this)
    {
        Boolean contains;
        if (c->Contains(e, contains), contains) {
            it->Remove();
            modified = true;
        }
    }
    END_FOR_EACH();
    if (nullptr != changed) {
        *changed = modified;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::CollectionView::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == c) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    Boolean modified = false;
    FOR_EACH(IInterface*, e, , this)
    {
        Boolean contains;
        if (c->Contains(e, contains), !contains) {
            it->Remove();
            modified = true;
        }
    }
    END_FOR_EACH();
    if (nullptr != changed) {
        *changed = modified;
    }
    return NOERROR;
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(ConcurrentHashMap::KeySetView, CollectionView, ISet);

ECode ConcurrentHashMap::KeySetView::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mMap->ContainsKey(obj, result);
}

ECode ConcurrentHashMap::KeySetView::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    AutoPtr<IInterface> ov;
    mMap->Remove(obj, &ov);
    if (nullptr != changed) {
        *changed = nullptr != ov;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::KeySetView::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    TableInHand t(ReadTheTable(mMap->mTable));
    Integer f = t.IsNull() ? 0 : t.GetLength();
    it = new KeyIterator(t, f, 0, f, mMap);
    return NOERROR;
}

ECode ConcurrentHashMap::KeySetView::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    if (nullptr == mValue) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    AutoPtr<IInterface> ov;
    FAIL_RETURN(mMap->PutVal(obj, mValue, true, &ov));
    if (nullptr != changed) {
        *changed = nullptr == ov;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::KeySetView::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    if (nullptr == mValue) {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
    Boolean added = false;
    FOR_EACH(IInterface*, e, , c)
    {
        AutoPtr<IInterface> ov;
        FAIL_RETURN(mMap->PutVal(e, mValue, true, &ov));
        if (nullptr == ov) {
            added = true;
        }
    }
    END_FOR_EACH();
    if (nullptr != changed) {
        *changed = added;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::KeySetView::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = 0;
    FOR_EACH(IInterface*, e, , this)
    {
        Long one = 0;
        FAIL_RETURN(como::util::ElementHashCode(e, one));
        hash += one;
    }
    END_FOR_EACH();
    return NOERROR;
}

ECode ConcurrentHashMap::KeySetView::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    ISet* c = ISet::Probe(obj);
    if (nullptr == c) {
        result = false;
        return NOERROR;
    }
    if (c == (ISet*)this) {
        result = true;
        return NOERROR;
    }
    Boolean contains;
    result = ((ContainsAll(ICollection::Probe(c), contains), contains) &&
              (c->ContainsAll(this, contains), contains));
    return NOERROR;
}

ECode ConcurrentHashMap::KeySetView::Clear()
{
    return CollectionView::Clear();
}

ECode ConcurrentHashMap::KeySetView::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return CollectionView::ContainsAll(c, result);
}

ECode ConcurrentHashMap::KeySetView::GetSize(
    /* [out] */ Integer& size)
{
    return CollectionView::GetSize(size);
}

ECode ConcurrentHashMap::KeySetView::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return CollectionView::IsEmpty(empty);
}

ECode ConcurrentHashMap::KeySetView::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return CollectionView::RemoveAll(c, changed);
}

ECode ConcurrentHashMap::KeySetView::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return CollectionView::RetainAll(c, changed);
}

ECode ConcurrentHashMap::KeySetView::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return CollectionView::ToArray(objs);
}

ECode ConcurrentHashMap::KeySetView::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    /**
     * The interface asked for is the interface the keys are asked to answer,
     * as it is in every other view of this table; it used to be dropped and
     * the keys handed over as they stand, which answers a key that does not
     * answer the interface in the place of nothing.
     */
    return CollectionView::ToArray(iid, objs);
}

//-------------------------------------------------------------------------

ECode ConcurrentHashMap::ValuesView::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return mMap->ContainsValue(obj, result);
}

ECode ConcurrentHashMap::ValuesView::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    if (nullptr != obj) {
        FOR_EACH(IInterface*, e, , this)
        {
            Boolean valueSame = false;
            FAIL_RETURN(ElementEquals(obj, e, valueSame));
            if (valueSame) {
                it->Remove();
                if (nullptr != changed) {
                    *changed = true;
                }
                return NOERROR;
            }
        }
        END_FOR_EACH();
    }
    if (nullptr != changed) {
        *changed = false;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::ValuesView::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    TableInHand t(ReadTheTable(mMap->mTable));
    Integer f = t.IsNull() ? 0 : t.GetLength();
    it = new ValueIterator(t, f, 0, f, mMap);
    return NOERROR;
}

ECode ConcurrentHashMap::ValuesView::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode ConcurrentHashMap::ValuesView::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;
}

ECode ConcurrentHashMap::ValuesView::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    return CollectionView::Equals(obj, result);
}

ECode ConcurrentHashMap::ValuesView::GetHashCode(
    /* [out] */ Long& hash)
{
    return CollectionView::GetHashCode(hash);
}

//-------------------------------------------------------------------------

COMO_INTERFACE_IMPL_1(ConcurrentHashMap::EntrySetView, CollectionView, ISet);

ECode ConcurrentHashMap::EntrySetView::Contains(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    IMapEntry* e = IMapEntry::Probe(obj);
    if (nullptr == e) {
        result = false;
        return NOERROR;
    }
    AutoPtr<IInterface> k;
    e->GetKey(k);
    if (nullptr == k) {
        result = false;
        return NOERROR;
    }
    AutoPtr<IInterface> r, v;
    mMap->Get(k, r);
    e->GetValue(v);
    if (nullptr == r || nullptr == v) {
        result = false;
        return NOERROR;
    }
    FAIL_RETURN(ElementEquals(v, r, result));
    return NOERROR;
}

ECode ConcurrentHashMap::EntrySetView::Remove(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    IMapEntry* e = IMapEntry::Probe(obj);
    if (nullptr == e) {
        if (nullptr != changed) {
            *changed = false;
        }
        return NOERROR;
    }
    AutoPtr<IInterface> k, v;
    e->GetKey(k);
    e->GetValue(v);
    if (nullptr == k || nullptr == v) {
        if (nullptr != changed) {
            *changed = false;
        }
        return NOERROR;
    }
    return mMap->Remove(k, v, changed);
}

ECode ConcurrentHashMap::EntrySetView::GetIterator(
    /* [out] */ AutoPtr<IIterator>& it)
{
    TableInHand t(ReadTheTable(mMap->mTable));
    Integer f = t.IsNull() ? 0 : t.GetLength();
    it = new EntryIterator(t, f, 0, f, mMap);
    return NOERROR;
}

ECode ConcurrentHashMap::EntrySetView::Add(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean* changed)
{
    IMapEntry* e = IMapEntry::Probe(obj);
    if (nullptr == e) {
        if (nullptr != changed) {
            *changed = false;
        }
        return NOERROR;
    }
    AutoPtr<IInterface> k, v, ov;
    e->GetKey(k);
    e->GetValue(v);
    FAIL_RETURN(mMap->PutVal(k, v, false, &ov));
    if (nullptr != changed) {
        *changed = nullptr == ov;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::EntrySetView::AddAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    Boolean added = false;
    FOR_EACH(IInterface*, e, , c)
    {
        Boolean r = false;
        if (Add(e, &r), r) {
            added = true;
        }
    }
    END_FOR_EACH();
    if (nullptr != changed) {
        *changed = added;
    }
    return NOERROR;
}

ECode ConcurrentHashMap::EntrySetView::GetHashCode(
    /* [out] */ Long& hash)
{
    hash = 0;
    TableInHand t(ReadTheTable(mMap->mTable));
    if (!t.IsNull()) {
        Traverser it(t, t.GetLength(), 0, t.GetLength());
        for (AutoPtr<Node> p; nullptr != (p = it.Advance());) {
            Long one = 0;
            FAIL_RETURN(como::util::ElementHashCode((IObject*)p, one));
            hash += one;
        }
    }
    return NOERROR;
}

ECode ConcurrentHashMap::EntrySetView::Equals(
    /* [in] */ IInterface* obj,
    /* [out] */ Boolean& result)
{
    ISet* c = ISet::Probe(obj);
    if (nullptr == c) {
        result = false;
        return NOERROR;
    }
    Boolean contains;
    result = (c == (ISet*)this) || ((ContainsAll(ICollection::Probe(c), contains), contains) &&
                                    (c->ContainsAll(this, contains), contains));
    return NOERROR;
}

ECode ConcurrentHashMap::EntrySetView::Clear()
{
    return CollectionView::Clear();
}

ECode ConcurrentHashMap::EntrySetView::ContainsAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean& result)
{
    return CollectionView::ContainsAll(c, result);
}

ECode ConcurrentHashMap::EntrySetView::GetSize(
    /* [out] */ Integer& size)
{
    return CollectionView::GetSize(size);
}

ECode ConcurrentHashMap::EntrySetView::IsEmpty(
    /* [out] */ Boolean& empty)
{
    return CollectionView::IsEmpty(empty);
}

ECode ConcurrentHashMap::EntrySetView::RemoveAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return CollectionView::RemoveAll(c, changed);
}

ECode ConcurrentHashMap::EntrySetView::RetainAll(
    /* [in] */ ICollection* c,
    /* [out] */ Boolean* changed)
{
    return CollectionView::RetainAll(c, changed);
}

ECode ConcurrentHashMap::EntrySetView::ToArray(
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return CollectionView::ToArray(objs);
}

ECode ConcurrentHashMap::EntrySetView::ToArray(
    /* [in] */ const InterfaceID& iid,
    /* [out, callee] */ Array<IInterface*>** objs)
{
    return CollectionView::ToArray(iid, objs);
}

}  // namespace concurrent
}  // namespace util
}  // namespace como

namespace como {
namespace util {
namespace concurrent {

ConcurrentHashMap::ForwardingNode::~ForwardingNode()
{
    // Whatever this one carries is not destroyed here: it is given to the
    // limbo, which lets it go only once nobody is reading it. This one still
    // holds a reference of its own while it does so.
#if defined(__SANITIZE_ADDRESS__)
    NoteTableEvent(BufferOf(mNextTable), "fwd-dtor");
#endif
    Array<Node*> carried = mNextTable;
    mNextTable = Array<Node*>::Null();
#if defined(__SANITIZE_ADDRESS__)
    DropHand(BufferOf(carried), "fwd");
#endif
    EntrustTable(std::move(carried));
}

} // namespace concurrent
} // namespace util
} // namespace como

namespace como {
namespace util {
namespace concurrent {

ConcurrentHashMap::TableStack::~TableStack()
{
    GiveTheTableBack(mTab);
}

ConcurrentHashMap::Traverser::~Traverser()
{
    GiveTheTableBack(mTab);
}

} // namespace concurrent
} // namespace util
} // namespace como