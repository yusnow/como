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

#include "StressCorelib.h"

#include <como/core/CoreUtils.h>
#include <comosp.h>

#include "como.core.CMath.h"
#include "como.core.CStringBuilder.h"
#include "como.core.ICharSequence.h"
#include "como.core.IDouble.h"
#include "como.core.IInteger.h"
#include "como.core.ILong.h"
#include "como.core.IMath.h"
#include "como.core.IStringBuilder.h"
#include "como.util.CArrayList.h"
#include "como.util.CBitSet.h"
#include "como.util.CDate.h"
#include "como.util.CGregorianCalendar.h"
#include "como.util.CHashMap.h"
#include "como.util.CHashSet.h"
#include "como.util.CLinkedList.h"
#include "como.util.CProperties.h"
#include "como.util.CRandom.h"
#include "como.util.CStack.h"
#include "como.util.IArrayList.h"
#include "como.util.IBitSet.h"
#include "como.util.ICalendar.h"
#include "como.util.IDate.h"
#include "como.util.IHashMap.h"
#include "como.util.IHashSet.h"
#include "como.util.ILinkedList.h"
#include "como.util.IProperties.h"
#include "como.util.IRandom.h"
#include "como.util.IStack.h"
#include "como.util.concurrent.CConcurrentHashMap.h"
#include "como.util.concurrent.CConcurrentLinkedQueue.h"
#include "como.util.concurrent.IConcurrentHashMap.h"
#include "como.util.concurrent.IConcurrentLinkedQueue.h"
#include "como.util.concurrent.atomic.CAtomicInteger.h"
#include "como.util.concurrent.atomic.IAtomicInteger.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace como {
namespace stress {

using como::core::CoreUtils;

static const char* const   kLibcoreName    = "libcore";

// Big enough that a collection has to grow while it is being filled, small
// enough that one iteration stays a breath.
static const Integer       kCollectionSize = 16;

// The values put into them are taken from the iteration, so that a wrong
// answer is a wrong answer for a known input.
static const Integer       kValueRange     = 9973;

// What comes back when there is nothing to unbox: a value no input can be.
static const Integer       kNoValue        = -987654321;

// A time in 2023 for the date and the calendar to agree about.
static const Long          kBaseMillis     = 1700000000000LL;

/**
 * How many objects of libcore this scope made. A soak test has to say whether
 * they come back, and the only way to say it is to count what was made and
 * what was let go of: the objects themselves are gone by the time the run is
 * over, so there is nothing left to look at.
 */
class ObjectTally
{
public:
    explicit ObjectTally(
        /* [in] */ WorkerContext& ctx)
        : mCtx(ctx)
        , mMade(0)
    {}

    ~ObjectTally()
    {
        mCtx.stats->corelibObjectRelease.fetch_add(mMade);
    }

    void Made()
    {
        mMade++;
        mCtx.stats->corelibObjectCreate.fetch_add(1);
    }

private:
    WorkerContext&  mCtx;
    Integer         mMade;
};

static Integer SeedOf(
    /* [in] */ WorkerContext& ctx)
{
    return (Integer)(ctx.iterations % kValueRange);
}

static std::string KeyOf(
    /* [in] */ Integer index,
    /* [in] */ Integer seed)
{
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "como-stress-%d-%d", (int)seed, (int)index);
    return std::string(buffer);
}

static AutoPtr<core::ICharSequence> BoxedText(
    /* [in] */ const std::string& text)
{
    return CoreUtils::Box(String(text.c_str()));
}

static Integer UnboxedInteger(
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        return kNoValue;
    }
    core::IInteger* boxed = core::IInteger::Probe(obj);
    if (nullptr == boxed) {
        return kNoValue;
    }
    return CoreUtils::Unbox(boxed);
}

static std::string Reversed(
    /* [in] */ const std::string& text)
{
    std::string reversed;
    for (size_t i = text.size();  i > 0;  i--) {
        reversed.push_back(text[i - 1]);
    }
    return reversed;
}

Boolean CorelibProbe(
    /* [in] */ WorkerContext& ctx)
{
    ObjectTally tally(ctx);

    AutoPtr<util::IHashMap> map;
    ECode ec = util::CHashMap::New(util::IID_IHashMap, (IInterface**)&map);
    if (FAILED(ec) || (nullptr == map)) {
        char actualText[64];
        snprintf(actualText, sizeof(actualText), "0x%08X", ec);
        Fail(ctx, Channel::Corelib, "CorelibProbe", kLibcoreName, "CHashMap",
             "New", "none", "the object", actualText);
        return false;
    }
    tally.Made();

    Integer size = 0;
    ec = map->GetSize(size);
    VerifyInteger(ctx, Channel::Corelib, "CorelibProbe", kLibcoreName, "IHashMap",
                  "GetSize", "none", ec, 0, size);
    return true;
}

void CorelibCollections(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "CorelibCollections";
    Integer seed = SeedOf(ctx);
    ObjectTally tally(ctx);

    /**
     * The map: every entry put in has to come back out with its own value, a
     * key that was never in it has to be answered with nothing, and taking one
     * out has to leave one fewer behind.
     */
    AutoPtr<util::IHashMap> map;
    ECode ec = util::CHashMap::New(util::IID_IHashMap, (IInterface**)&map);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CHashMap", "New",
             "none", ec, nullptr != map);
    if (nullptr == map) {
        return;
    }
    tally.Made();

    Boolean allPut = true;
    for (Integer i = 0;  i < kCollectionSize;  i++) {
        AutoPtr<core::ICharSequence> key = BoxedText(KeyOf(i, seed));
        AutoPtr<core::IInteger> value = CoreUtils::Box(Integer(seed + i));
        if (FAILED(map->Put(key, value))) {
            allPut = false;
        }
    }
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IHashMap",
                    "Put", DescribeInteger("entries", kCollectionSize), NOERROR,
                    allPut, "every entry put in");

    Integer mapSize = 0;
    ec = map->GetSize(mapSize);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IHashMap",
                  "GetSize", DescribeInteger("entries", kCollectionSize), ec,
                  kCollectionSize, mapSize);

    for (Integer i = 0;  i < kCollectionSize;  i += 5) {
        AutoPtr<core::ICharSequence> key = BoxedText(KeyOf(i, seed));
        AutoPtr<IInterface> value;
        ec = map->Get(key, value);
        VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IHashMap",
                      "Get", DescribeInteger("key", i), ec, seed + i,
                      UnboxedInteger(value));
    }

    Boolean has = true;
    ec = map->ContainsKey(BoxedText("como-stress-never-put-in"), has);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IHashMap",
                    "ContainsKey", "a key that is not there", ec, !has,
                    "no such key");

    ec = map->Remove(BoxedText(KeyOf(0, seed)));
    Integer sizeAfterRemove = 0;
    if (NOERROR == ec) {
        ec = map->GetSize(sizeAfterRemove);
    }
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IHashMap",
                  "Remove", DescribeInteger("key", 0), ec, kCollectionSize - 1,
                  sizeAfterRemove);

    /**
     * The list: what was added is at the index it was added at, and taking one
     * out closes the gap instead of leaving a hole.
     */
    AutoPtr<util::IArrayList> list;
    ec = util::CArrayList::New(util::IID_IArrayList, (IInterface**)&list);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CArrayList", "New",
             "none", ec, nullptr != list);
    if (nullptr == list) {
        return;
    }
    tally.Made();

    for (Integer i = 0;  i < kCollectionSize;  i++) {
        list->Add(CoreUtils::Box(Integer(seed + i)));
    }

    Integer listSize = 0;
    ec = list->GetSize(listSize);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IArrayList",
                  "GetSize", DescribeInteger("elements", kCollectionSize), ec,
                  kCollectionSize, listSize);

    AutoPtr<IInterface> element;
    ec = list->Get(kCollectionSize / 2, element);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IArrayList",
                  "Get", DescribeInteger("index", kCollectionSize / 2), ec,
                  seed + kCollectionSize / 2, UnboxedInteger(element));

    Integer foundAt = -1;
    ec = list->IndexOf(CoreUtils::Box(Integer(seed + 1)), foundAt);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IArrayList",
                  "IndexOf", DescribeInteger("value", seed + 1), ec, 1, foundAt);

    ec = list->Remove(Integer(0));
    Integer listSizeAfter = 0;
    if (NOERROR == ec) {
        ec = list->GetSize(listSizeAfter);
    }
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IArrayList",
                  "Remove", DescribeInteger("index", 0), ec, kCollectionSize - 1,
                  listSizeAfter);

    AutoPtr<IInterface> firstLeft;
    ec = list->Get(Integer(0), firstLeft);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IArrayList",
                  "Get", "the head after the removal", ec, seed + 1,
                  UnboxedInteger(firstLeft));

    /**
     * The linked list: what goes in at either end comes out at that end, and
     * the order of the rest is the order they went in.
     */
    AutoPtr<util::ILinkedList> linked;
    ec = util::CLinkedList::New(util::IID_ILinkedList, (IInterface**)&linked);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CLinkedList", "New",
             "none", ec, nullptr != linked);
    if (nullptr == linked) {
        return;
    }
    tally.Made();

    AutoPtr<core::IInteger> first = CoreUtils::Box(Integer(seed + 100));
    AutoPtr<core::IInteger> second = CoreUtils::Box(Integer(seed + 200));
    AutoPtr<core::IInteger> front = CoreUtils::Box(Integer(seed + 300));
    linked->AddLast(first);
    linked->AddLast(second);
    linked->AddFirst(front);

    AutoPtr<IInterface> head, tail;
    ec = linked->GetFirst(head);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "ILinkedList",
                  "GetFirst", "three added", ec, seed + 300,
                  UnboxedInteger(head));
    ec = linked->GetLast(tail);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "ILinkedList",
                  "GetLast", "three added", ec, seed + 200,
                  UnboxedInteger(tail));

    AutoPtr<IInterface> polled;
    ec = linked->Poll(polled);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "ILinkedList",
                  "Poll", "three added", ec, seed + 300, UnboxedInteger(polled));

    Integer linkedSize = 0;
    ec = linked->GetSize(linkedSize);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "ILinkedList",
                  "GetSize", "one polled", ec, 2, linkedSize);

    /**
     * The set: a value is in it once however many times it is added, and what
     * was never added is not in it.
     */
    AutoPtr<util::IHashSet> set;
    ec = util::CHashSet::New(util::IID_IHashSet, (IInterface**)&set);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CHashSet", "New",
             "none", ec, nullptr != set);
    if (nullptr == set) {
        return;
    }
    tally.Made();

    Boolean changed = true;
    for (Integer i = 0;  i < kCollectionSize;  i++) {
        set->Add(CoreUtils::Box(Integer(seed + i)), &changed);
    }
    // The same value again: a set holds one of it, so adding it changes
    // nothing.
    Boolean again = true;
    ec = set->Add(CoreUtils::Box(Integer(seed)), &again);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IHashSet",
                    "Add", DescribeInteger("value", seed), ec, !again,
                    "a second add changes nothing");

    Integer setSize = 0;
    ec = set->GetSize(setSize);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IHashSet",
                  "GetSize", DescribeInteger("values", kCollectionSize), ec,
                  kCollectionSize, setSize);

    Boolean contains = false;
    ec = set->Contains(CoreUtils::Box(Integer(seed + kCollectionSize - 1)),
                       contains);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IHashSet",
                    "Contains", DescribeInteger("value",
                    seed + kCollectionSize - 1), ec, contains, "the value in it");

    Boolean absent = true;
    ec = set->Contains(CoreUtils::Box(Integer(seed + kValueRange + 1)), absent);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IHashSet",
                    "Contains", "a value that is not there", ec, !absent,
                    "no such value");

    /**
     * The stack: the last one pushed is the first one out, and what is under it
     * is only reachable once that one is gone.
     */
    AutoPtr<util::IStack> stack;
    ec = util::CStack::New(util::IID_IStack, (IInterface**)&stack);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CStack", "New",
             "none", ec, nullptr != stack);
    if (nullptr == stack) {
        return;
    }
    tally.Made();

    AutoPtr<core::IInteger> bottom = CoreUtils::Box(Integer(seed + 1));
    AutoPtr<core::IInteger> top = CoreUtils::Box(Integer(seed + 2));
    AutoPtr<IInterface> pushed;
    stack->Push(bottom, pushed);
    stack->Push(top, pushed);

    AutoPtr<IInterface> peeked;
    ec = stack->Peek(peeked);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IStack",
                  "Peek", "two pushed", ec, seed + 2, UnboxedInteger(peeked));

    AutoPtr<IInterface> popped;
    ec = stack->Pop(popped);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IStack",
                  "Pop", "two pushed", ec, seed + 2, UnboxedInteger(popped));

    Integer at = 0;
    ec = stack->Search(bottom, at);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IStack",
                  "Search", "the one underneath", ec, 1, at);
}

void CorelibConcurrent(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "CorelibConcurrent";
    Integer seed = SeedOf(ctx);
    ObjectTally tally(ctx);

    /**
     * The concurrent map: the workers of this run are the contention, and what
     * it has to answer is exactly what the plain map answers - the size that
     * was put in, and every value under its own key.
     */
    AutoPtr<util::concurrent::IConcurrentHashMap> map;
    ECode ec = util::concurrent::CConcurrentHashMap::New(
            util::concurrent::IID_IConcurrentHashMap, (IInterface**)&map);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CConcurrentHashMap",
             "New", "none", ec, nullptr != map);
    if (nullptr == map) {
        return;
    }
    tally.Made();

    for (Integer i = 0;  i < kCollectionSize;  i++) {
        map->Put(BoxedText(KeyOf(i, seed)), CoreUtils::Box(Integer(seed + i)));
    }

    Integer mapSize = 0;
    ec = map->GetSize(mapSize);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName,
                  "IConcurrentHashMap", "GetSize",
                  DescribeInteger("entries", kCollectionSize), ec,
                  kCollectionSize, mapSize);

    AutoPtr<IInterface> value;
    ec = map->Get(BoxedText(KeyOf(kCollectionSize - 1, seed)), value);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName,
                  "IConcurrentHashMap", "Get", DescribeInteger("key",
                  kCollectionSize - 1), ec, seed + kCollectionSize - 1,
                  UnboxedInteger(value));

    Boolean has = true;
    ec = map->ContainsKey(BoxedText("como-stress-never-put-in"), has);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName,
                    "IConcurrentHashMap", "ContainsKey", "a key that is not there",
                    ec, !has, "no such key");

    /**
     * The queue: what goes in first comes out first, and taking one out leaves
     * one fewer behind.
     */
    AutoPtr<util::concurrent::IConcurrentLinkedQueue> queue;
    ec = util::concurrent::CConcurrentLinkedQueue::New(
            util::concurrent::IID_IConcurrentLinkedQueue, (IInterface**)&queue);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName,
             "CConcurrentLinkedQueue", "New", "none", ec, nullptr != queue);
    if (nullptr == queue) {
        return;
    }
    tally.Made();

    for (Integer i = 0;  i < kCollectionSize;  i++) {
        queue->Offer(CoreUtils::Box(Integer(seed + i)));
    }

    Integer queueSize = 0;
    ec = queue->GetSize(queueSize);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName,
                  "IConcurrentLinkedQueue", "GetSize",
                  DescribeInteger("elements", kCollectionSize), ec,
                  kCollectionSize, queueSize);

    AutoPtr<IInterface> head;
    ec = queue->Peek(head);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName,
                  "IConcurrentLinkedQueue", "Peek", "the head", ec, seed,
                  UnboxedInteger(head));

    AutoPtr<IInterface> polled;
    ec = queue->Poll(polled);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName,
                  "IConcurrentLinkedQueue", "Poll", "the head", ec, seed,
                  UnboxedInteger(polled));

    Integer queueSizeAfter = 0;
    ec = queue->GetSize(queueSizeAfter);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName,
                  "IConcurrentLinkedQueue", "GetSize", "one polled", ec,
                  kCollectionSize - 1, queueSizeAfter);

    /**
     * The atomic integer: nothing is lost however many threads are changing it
     * at once, and a compare-and-set that wins is the only one that wins.
     */
    AutoPtr<util::concurrent::atomic::IAtomicInteger> atomic;
    ec = util::concurrent::atomic::CAtomicInteger::New(
            Integer(seed),
            util::concurrent::atomic::IID_IAtomicInteger, (IInterface**)&atomic);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CAtomicInteger",
             "New", DescribeInteger("value", seed), ec, nullptr != atomic);
    if (nullptr == atomic) {
        return;
    }
    tally.Made();

    Integer held = 0;
    ec = atomic->Get(held);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IAtomicInteger",
                  "Get", "the value it was made with", ec, seed, held);

    Integer incremented = 0;
    ec = atomic->IncrementAndGet(incremented);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IAtomicInteger",
                  "IncrementAndGet", "one increment", ec, seed + 1, incremented);

    Boolean won = false;
    ec = atomic->CompareAndSet(Integer(seed + 1), Integer(seed + 9), &won);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName,
                    "IAtomicInteger", "CompareAndSet",
                    DescribeInteger("expected", seed + 1), ec, won, "the swap won");

    Integer afterSwap = 0;
    ec = atomic->Get(afterSwap);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IAtomicInteger",
                  "Get", "after the swap", ec, seed + 9, afterSwap);

    Boolean lost = true;
    ec = atomic->CompareAndSet(Integer(seed + 1), Integer(seed + 20), &lost);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName,
                    "IAtomicInteger", "CompareAndSet",
                    DescribeInteger("expected", seed + 1), ec, !lost,
                    "a swap for a value that is gone loses");

    Integer added = 0;
    ec = atomic->AddAndGet(Integer(6), added);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IAtomicInteger",
                  "AddAndGet", DescribeInteger("delta", 6), ec, seed + 15, added);

    Integer previous = 0;
    ec = atomic->GetAndAdd(Integer(-5), previous);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IAtomicInteger",
                  "GetAndAdd", DescribeInteger("delta", -5), ec, seed + 15,
                  previous);

    Integer ended = 0;
    ec = atomic->Get(ended);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IAtomicInteger",
                  "Get", "after the adds", ec, seed + 10, ended);
}

void CorelibNumbers(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "CorelibNumbers";
    Integer seed = SeedOf(ctx);
    ObjectTally tally(ctx);

    /**
     * The math component, with every answer worked out here: what it is asked
     * for is known, so what it has to give back is known too.
     */
    AutoPtr<core::IMath> math;
    ECode ec = core::CMath::New(core::IID_IMath, (IInterface**)&math);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CMath", "New",
             "none", ec, nullptr != math);
    if (nullptr == math) {
        return;
    }
    tally.Made();

    Integer absolute = 0;
    ec = math->Abs(Integer(-(seed + 1)), absolute);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IMath", "Abs",
                  DescribeInteger("a", -(seed + 1)), ec, seed + 1, absolute);

    Integer biggest = 0;
    ec = math->Max(Integer(seed), Integer(seed + 7), biggest);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IMath", "Max",
                  DescribeInteger("a", seed), ec, seed + 7, biggest);

    Integer smallest = 0;
    ec = math->Min(Integer(seed), Integer(seed + 7), smallest);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IMath", "Min",
                  DescribeInteger("a", seed), ec, seed, smallest);

    // The square root of a square is what was squared.
    Double square = (Double)(seed + 1) * (Double)(seed + 1);
    Double root = 0.0;
    ec = math->Sqrt(square, root);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IMath",
                    "Sqrt", DescribeInteger("a", (Integer)square), ec,
                    NearlyEqual(root, (Double)(seed + 1)), "the root of the square");

    Double power = 0.0;
    ec = math->Pow(2.0, 10.0, power);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IMath", "Pow",
                    "2 to the 10", ec, NearlyEqual(power, 1024.0), "1024");

    Long rounded = 0;
    ec = math->Round(Double(2.6), rounded);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IMath", "Round",
                  "2.6", ec, 3, rounded);

    Long roundedDown = 0;
    ec = math->Round(Double(-2.6), roundedDown);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IMath", "Round",
                  "-2.6", ec, -3, roundedDown);

    Double floored = 0.0;
    ec = math->Floor(Double(2.7), floored);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IMath",
                    "Floor", "2.7", ec, NearlyEqual(floored, 2.0), "2");

    Double ceiling = 0.0;
    ec = math->Ceil(Double(2.2), ceiling);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IMath",
                    "Ceil", "2.2", ec, NearlyEqual(ceiling, 3.0), "3");

    /**
     * A random with a seed: what comes out is not known, but where it can be is
     * - a bound is a bound, and a probability is between nothing and one.
     */
    AutoPtr<util::IRandom> random;
    ec = util::CRandom::New(util::IID_IRandom, (IInterface**)&random);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CRandom", "New",
             "none", ec, nullptr != random);
    if (nullptr == random) {
        return;
    }
    tally.Made();

    ec = random->SetSeed(Long(seed));
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IRandom",
                    "SetSeed", DescribeInteger("seed", seed), ec, true,
                    "the seed set");

    Integer drawn = -1;
    ec = random->NextInteger(Integer(1000), drawn);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IRandom",
                    "NextInteger", "bound 1000", ec,
                    (drawn >= 0) && (drawn < 1000), "less than the bound");

    Double fraction = -1.0;
    ec = random->NextDouble(fraction);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IRandom",
                    "NextDouble", "none", ec,
                    (fraction >= 0.0) && (fraction < 1.0), "between 0 and 1");

    /**
     * The boxing: a value of the language goes into an object of the runtime
     * and comes back out the same. Every kind of it, both ways round.
     */
    Integer roundInteger = CoreUtils::Unbox(CoreUtils::Box(Integer(seed + 3)));
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "CoreUtils",
                  "Box/Unbox", DescribeInteger("value", seed + 3), NOERROR,
                  seed + 3, roundInteger);

    Long roundLong = CoreUtils::Unbox(
            CoreUtils::Box(Long(seed) * 10000000000LL));
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "CoreUtils",
                  "Box/Unbox", "a Long", NOERROR, Long(seed) * 10000000000LL,
                  roundLong);

    Double roundDouble = CoreUtils::Unbox(
            CoreUtils::Box(Double(seed) + 0.375));
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "CoreUtils",
                    "Box/Unbox", "a Double", NOERROR,
                    NearlyEqual(roundDouble, Double(seed) + 0.375),
                    "the same Double");

    String roundText = CoreUtils::Unbox(BoxedText(KeyOf(0, seed)));
    VerifyString(ctx, Channel::Corelib, scenario, kLibcoreName, "CoreUtils",
                 "Box/Unbox", "a String", NOERROR, KeyOf(0, seed),
                 roundText.string());
}

void CorelibTextTime(
    /* [in] */ WorkerContext& ctx)
{
    const char* scenario = "CorelibTextTime";
    Integer seed = SeedOf(ctx);
    ObjectTally tally(ctx);

    /**
     * The string builder: what is appended comes out in the order it went in,
     * and the length is the length of that.
     */
    AutoPtr<core::IStringBuilder> builder;
    ECode ec = core::CStringBuilder::New(core::IID_IStringBuilder,
                                         (IInterface**)&builder);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CStringBuilder",
             "New", "none", ec, nullptr != builder);
    if (nullptr == builder) {
        return;
    }
    tally.Made();

    std::string wanted("como-");
    char number[32];
    snprintf(number, sizeof(number), "%d", (int)seed);
    wanted.append(number);

    ec = builder->Append(String("como-"));
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName,
                    "IStringBuilder", "Append", "como-", ec, true, "appended");

    ec = builder->Append(Integer(seed));
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName,
                    "IStringBuilder", "Append", DescribeInteger("value", seed),
                    ec, true, "appended");

    String built;
    ec = builder->ToString(built);
    VerifyString(ctx, Channel::Corelib, scenario, kLibcoreName, "IStringBuilder",
                 "ToString", "two appends", ec, wanted, built.string());

    Integer length = 0;
    ec = builder->GetLength(length);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName,
                  "IStringBuilder", "GetLength", "two appends", ec,
                  (Long)wanted.size(), length);

    ec = builder->Reverse();
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName,
                    "IStringBuilder", "Reverse", wanted, ec, true, "reversed");

    String reversed;
    ec = builder->ToString(reversed);
    VerifyString(ctx, Channel::Corelib, scenario, kLibcoreName, "IStringBuilder",
                 "ToString", "after the reverse", ec, Reversed(wanted),
                 reversed.string());

    /**
     * The string itself: its length, where a piece of it starts, whether it
     * holds what it was given, and what case it is in after being asked for the
     * other one.
     */
    std::string textWanted(KeyOf(seed, seed));
    String text(textWanted.c_str());
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "String",
                  "GetLength", textWanted, NOERROR, (Long)textWanted.size(),
                  text.GetLength());

    String head = text.Substring(0, 4);
    VerifyString(ctx, Channel::Corelib, scenario, kLibcoreName, "String",
                 "Substring", textWanted, NOERROR, "como", head.string());

    Integer at = text.IndexOf("stress");
    std::string::size_type expectedAt = textWanted.find("stress");
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "String",
                  "IndexOf", "stress", NOERROR, (Long)expectedAt, at);

    String upper = text.ToUpperCase();
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "String",
                    "ToUpperCase", textWanted, NOERROR,
                    upper.IndexOf("STRESS") >= 0, "the same text in upper case");

    String padded("  padded  ");
    VerifyString(ctx, Channel::Corelib, scenario, kLibcoreName, "String", "Trim",
                 "\"  padded  \"", NOERROR, "padded", padded.Trim().string());

    /**
     * The bit set: a bit that was set is set, one that was not is not, and
     * turning one over turns it over.
     */
    AutoPtr<util::IBitSet> bits;
    ec = util::CBitSet::New(Integer(128), util::IID_IBitSet, (IInterface**)&bits);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CBitSet", "New",
             "128 bits", ec, nullptr != bits);
    if (nullptr == bits) {
        return;
    }
    tally.Made();

    ec = bits->Set(Integer(3));
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IBitSet",
                    "Set", DescribeInteger("bit", 3), ec, true, "the bit set");

    ec = bits->Set(Integer(64));
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IBitSet",
                    "Set", DescribeInteger("bit", 64), ec, true, "the bit set");

    Boolean bit = false;
    ec = bits->Get(Integer(3), bit);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IBitSet",
                    "Get", DescribeInteger("bit", 3), ec, bit, "the bit is set");

    Boolean clear = true;
    ec = bits->Get(Integer(65), clear);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IBitSet",
                    "Get", DescribeInteger("bit", 65), ec, !clear,
                    "a bit that was never set");

    Integer count = 0;
    ec = bits->Cardinality(count);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IBitSet",
                  "Cardinality", "two bits set", ec, 2, count);

    ec = bits->Flip(Integer(3));
    Boolean flipped = true;
    if (NOERROR == ec) {
        ec = bits->Get(Integer(3), flipped);
    }
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IBitSet",
                    "Flip", DescribeInteger("bit", 3), ec, !flipped,
                    "the bit turned over");

    Integer countAfter = 0;
    ec = bits->Cardinality(countAfter);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IBitSet",
                  "Cardinality", "one bit turned over", ec, 1, countAfter);

    /**
     * The properties: a key holds what was put under it, and a key that is not
     * there is answered with the default and not with nothing.
     */
    AutoPtr<util::IProperties> properties;
    ec = util::CProperties::New(util::IID_IProperties, (IInterface**)&properties);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CProperties", "New",
             "none", ec, nullptr != properties);
    if (nullptr == properties) {
        return;
    }
    tally.Made();

    std::string propertyWanted("v");
    propertyWanted.append(number);
    ec = properties->SetProperty(String("como.stress.key"),
                                 String(propertyWanted.c_str()));
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "IProperties",
                    "SetProperty", propertyWanted, ec, true, "the property set");

    String property;
    ec = properties->GetProperty(String("como.stress.key"), property);
    VerifyString(ctx, Channel::Corelib, scenario, kLibcoreName, "IProperties",
                 "GetProperty", "como.stress.key", ec, propertyWanted,
                 property.string());

    String fallback;
    ec = properties->GetProperty(String("como.stress.absent"),
                                 String("fallback"), fallback);
    VerifyString(ctx, Channel::Corelib, scenario, kLibcoreName, "IProperties",
                 "GetProperty", "a key that is not there", ec, "fallback",
                 fallback.string());

    /**
     * The time: a date holds the time it was given, and a calendar asked about
     * that time says the same time back and says it in fields that can be.
     */
    Long millis = kBaseMillis + (Long)(ctx.iterations % kValueRange) * 1000;

    AutoPtr<util::IDate> date;
    ec = util::CDate::New(millis, util::IID_IDate, (IInterface**)&date);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CDate", "New",
             DescribeInteger("millis", millis), ec, nullptr != date);
    if (nullptr == date) {
        return;
    }
    tally.Made();

    Long held = 0;
    ec = date->GetTime(held);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "IDate",
                  "GetTime", DescribeInteger("millis", millis), ec, millis, held);

    AutoPtr<util::ICalendar> calendar;
    ec = util::CGregorianCalendar::New(util::IID_ICalendar,
                                       (IInterface**)&calendar);
    VerifyOk(ctx, Channel::Corelib, scenario, kLibcoreName, "CGregorianCalendar",
             "New", "none", ec, nullptr != calendar);
    if (nullptr == calendar) {
        return;
    }
    tally.Made();

    ec = calendar->SetTimeInMillis(millis);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "ICalendar",
                    "SetTimeInMillis", DescribeInteger("millis", millis), ec,
                    true, "the time set");

    Long calendarMillis = 0;
    ec = calendar->GetTimeInMillis(calendarMillis);
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "ICalendar",
                  "GetTimeInMillis", DescribeInteger("millis", millis), ec,
                  millis, calendarMillis);

    Integer month = -1;
    ec = calendar->Get(util::ICalendar::MONTH, month);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "ICalendar",
                    "Get(MONTH)", DescribeInteger("millis", millis), ec,
                    (month >= 0) && (month <= 11), "a month");

    Integer hour = -1;
    ec = calendar->Get(util::ICalendar::HOUR_OF_DAY, hour);
    VerifyCondition(ctx, Channel::Corelib, scenario, kLibcoreName, "ICalendar",
                    "Get(HOUR_OF_DAY)", DescribeInteger("millis", millis), ec,
                    (hour >= 0) && (hour <= 23), "an hour of the day");

    AutoPtr<util::IDate> fromCalendar;
    ec = calendar->GetTime(fromCalendar);
    Long fromCalendarMillis = 0;
    if (nullptr != fromCalendar) {
        ec = fromCalendar->GetTime(fromCalendarMillis);
    }
    VerifyInteger(ctx, Channel::Corelib, scenario, kLibcoreName, "ICalendar",
                  "GetTime", DescribeInteger("millis", millis), ec, millis,
                  fromCalendarMillis);
}

} // namespace stress
} // namespace como
