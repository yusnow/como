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
 * What is asked of a queue that hands an element straight over to a thread
 * that is waiting for one: CLinkedTransferQueue, the counterpart of
 * java.util.concurrent.LinkedTransferQueue.
 *
 * Every answer here that says what java answers was run on a JDK on this
 * machine first (/home/xilong/hd8t/tmp/jprobe/St5.java, St6.java, St7.java),
 * including the one that the description of the call leaves unsaid - a hand
 * over that the time ran out on, or that an interrupt ended, takes what it
 * brought back out of the queue - and the one that says what ends such a
 * wait: the taking of that element, not the coming of a thread that waits.
 *
 * One answer is this library's own and java's the other way round: java's
 * LinkedTransferQueue pays no attention to the time or to the way of counting
 * it that Offer is given, because it has no end and never waits, and answers
 * true for a null way of counting as well. This one keeps the contract that
 * IBlockingQueue declares in this library and refuses a null unit, which is
 * written down in the coclass comment rather than left to be found.
 *
 * The queue is asked for by three faces here, as a caller may: ITransferQueue
 * for what is handed over, IBlockingQueue for what waits, and IQueue and
 * ICollection for the rest.
 */
#include "como.util.CArrayList.h"
#include "como.util.IArrayList.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.ICollection.h"
#include "como.util.IQueue.h"
#include "como.util.IIterator.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.concurrent.CLinkedTransferQueue.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.ITransferQueue.h"

#include <como/core/CoreUtils.h>
#include <como/core/Thread.h>
#include <comosp.h>
#include <comotypes.h>
#include <test/gtest.h>

#include <atomic>
#include <chrono>
#include <mutex>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <vector>
#include <string>

using namespace como;

using como::core::CoreUtils;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::ICharSequence;
using como::core::IID_ICharSequence;
using como::core::Thread;
using como::IObject;
using como::util::CArrayList;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::IArrayList;
using como::util::ICollection;
using como::util::IID_IArrayList;
using como::util::IID_ICollection;
using como::util::IID_IQueue;
using como::util::IIterator;
using como::util::IQueue;
using como::util::concurrent::CLinkedTransferQueue;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::IBlockingQueue;
using como::util::concurrent::IID_IBlockingQueue;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::IID_ITransferQueue;
using como::util::concurrent::ITimeUnit;
using como::util::concurrent::ITransferQueue;

static AutoPtr<ITransferQueue> NewQueue()
{
    AutoPtr<ITransferQueue> queue;
    CLinkedTransferQueue::New(IID_ITransferQueue, (IInterface**)&queue);
    return queue;
}

static AutoPtr<ITransferQueue> NewQueue(
    /* [in] */ ICollection* c)
{
    AutoPtr<ITransferQueue> queue;
    CLinkedTransferQueue::New(c, IID_ITransferQueue, (IInterface**)&queue);
    return queue;
}

static AutoPtr<ITimeUnit> NewMilliseconds()
{
    AutoPtr<ITimeUnit> unit;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit, (IInterface**)&unit);
    return unit;
}

static AutoPtr<ICharSequence> Box(
    /* [in] */ const char* text)
{
    return CoreUtils::Box(String(text));
}

static String TextOf(
    /* [in] */ IInterface* obj)
{
    ICharSequence* text = ICharSequence::Probe(obj);
    return (nullptr == text) ? String("<nothing>") : CoreUtils::Unbox(text);
}

static String WhatItSaysItHolds(
    /* [in] */ IInterface* obj)
{
    String desc;
    AutoPtr<IObject> said = IObject::Probe(obj);
    if (nullptr == said) {
        return String("<nothing>");
    }
    said->ToString(desc);
    return desc;
}

static Long MillisecondsSince(
    /* [in] */ std::chrono::steady_clock::time_point since)
{
    return (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - since).count();
}

namespace {

/** What the threads the cases are built out of work on. */
ITransferQueue* sQueue = nullptr;
IBlockingQueue* sWaiting = nullptr;
AutoPtr<IInterface> sGot;
ECode sOutcome = NOERROR;
Boolean sBack = false;
/** What the threads write down, kept from being written by two at once. */
std::mutex sWritten;
Long sWaitedMs = 0;

class Taker
    : public Thread
{
public:
    ECode Run() override
    {
        // What is taken out is this thread's own to hold until it is written
        // down. The handle the queue answers into belongs to whoever asked,
        // and several threads asking through one handle at once would each
        // let go of whatever it held - which is how this case used to bring
        // the heap down (B269).
        AutoPtr<IInterface> got;
        ECode ec = sWaiting->Take(got);
        std::lock_guard<std::mutex> guard(sWritten);
        sGot = got;
        sOutcome = ec;
        sBack = true;
        return NOERROR;
    }
};

class TimedTaker
    : public Thread
{
public:
    ECode Run() override
    {
        AutoPtr<IInterface> got;
        return sWaiting->Poll(10000, NewMilliseconds(), got);
    }
};

class LateTaker
    : public Thread
{
public:
    ECode Run() override
    {
        Thread::Sleep(200);
        sOutcome = sWaiting->Take(sGot);
        sBack = true;
        return NOERROR;
    }
};

class SelfInterrupter
    : public Thread
{
public:
    ECode Run() override
    {
        // An interrupt that is standing already when the wait begins ends it
        // at once, which is what java answers for a poll with a time after an
        // interrupt.
        Interrupt();
        AutoPtr<IInterface> got;
        sOutcome = sWaiting->Poll(10000, NewMilliseconds(), got);
        sBack = true;
        return NOERROR;
    }
};

class Giver
    : public Thread
{
public:
    Giver(
        /* [in] */ const char* text)
        : mText(text) {}

    ECode Run() override
    {
        sOutcome = sQueue->Transfer(Box(mText.string()));
        sBack = true;
        return NOERROR;
    }

private:
    String mText;
};

}  // namespace

/**
 * What one that holds nothing is asked for: java answers nothing at all for
 * the calls that answer a thing, and NoSuchElementException for the two that
 * answer an error.
 */
TEST(CLinkedTransferQueueTest, WhatIsAskedOfOneThatHoldsNothing)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IBlockingQueue> waits = IBlockingQueue::Probe(queue);
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != waits.Get());
    ASSERT_TRUE(nullptr != asQueue.Get());
    ASSERT_TRUE(nullptr != asCollection.Get());

    Integer size = -1;
    Boolean empty = false;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, asCollection->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // The ones that answer nothing rather than an error.
    AutoPtr<IInterface> got = Box("something");
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(NOERROR, asQueue->Peek(got));
    EXPECT_TRUE(nullptr == got);

    // The ones that answer an error: nothing is there to take out.
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, asQueue->Element(got));
    IInterface* taken = Box("something");
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, asQueue->Remove(&taken));

    // Nobody is waiting for anything, and there is no end to it.
    Boolean waiting = true;
    Integer count = -1;
    EXPECT_EQ(NOERROR, queue->HasWaitingConsumer(waiting));
    EXPECT_FALSE(waiting);
    EXPECT_EQ(NOERROR, queue->GetWaitingConsumerCount(count));
    EXPECT_EQ(0, count);
    Integer capacity = 0;
    EXPECT_EQ(NOERROR, waits->RemainingCapacity(capacity));
    EXPECT_EQ(2147483647, capacity);

    AutoPtr<IIterator> walk;
    EXPECT_EQ(NOERROR, asCollection->GetIterator(walk));
    Boolean has = true;
    EXPECT_EQ(NOERROR, walk->HasNext(has));
    EXPECT_FALSE(has);
    EXPECT_STREQ("[]", WhatItSaysItHolds(queue).string());
}

/**
 * Putting in never waits for anything: it has no end, so every call that puts
 * something in answers true, however much is already in it.
 */
TEST(CLinkedTransferQueueTest, PuttingInNeverWaitsForAnything)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IBlockingQueue> waits = IBlockingQueue::Probe(queue);
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != waits.Get());

    Boolean changed = false;
    EXPECT_EQ(NOERROR, asQueue->Offer(Box("a"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asQueue->Add(Box("b"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, waits->Put(Box("c")));
    EXPECT_STREQ("[a, b, c]", WhatItSaysItHolds(queue).string());

    for (Integer i = 0; i < 10000; i++) {
        char text[32];
        snprintf(text, sizeof(text), "%d", (int)i);
        EXPECT_EQ(NOERROR, waits->Put(Box(text)));
    }
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(10003, size);

    Integer capacity = 0;
    EXPECT_EQ(NOERROR, waits->RemainingCapacity(capacity));
    EXPECT_EQ(2147483647, capacity) << "it has no end, however much is in it";

    // And it comes out in the order it went in.
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("a", TextOf(got).string());
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("b", TextOf(got).string());
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("c", TextOf(got).string());
}

/**
 * A null handle has no place in it. Being asked whether one is in it, or to
 * take one out by what it is equal to, answers false and is not an error:
 * that is what java's own queue answers, and what the other queue of this
 * library answers too.
 */
TEST(CLinkedTransferQueueTest, ANullHandleHasNoPlaceInIt)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IBlockingQueue> waits = IBlockingQueue::Probe(queue);
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != waits.Get());

    AutoPtr<ITimeUnit> ms = NewMilliseconds();
    IInterface* nothing = nullptr;
    Boolean changed = true;
    AutoPtr<IInterface> got;

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Transfer(nothing));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->TryTransfer(nothing, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->TryTransfer(nothing, 10, ms, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->TryTransfer(Box("x"), 10, nullptr, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asQueue->Offer(nothing, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asQueue->Add(nothing, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, waits->Put(nothing));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, waits->Offer(nothing, 10, ms, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, waits->Offer(Box("x"), 10, nullptr, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, waits->Poll(10, nullptr, got));

    Boolean result = true;
    EXPECT_EQ(NOERROR, asCollection->Contains(nothing, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, asCollection->Remove(nothing, &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, waits->DrainTo(nullptr));

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Handing one over to a thread that is waiting for one: it is given to that
 * thread there and then, and never stands in the queue at all.
 */
TEST(CLinkedTransferQueueTest, HandingOneOverToAThreadThatIsWaiting)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());

    sQueue = queue;
    sWaiting = IBlockingQueue::Probe(queue);
    sGot = nullptr;
    sOutcome = NOERROR;
    sBack = false;

    AutoPtr<Taker> taker = new Taker();
    ASSERT_EQ(NOERROR, taker->Constructor());
    ASSERT_EQ(NOERROR, taker->Start());
    Thread::Sleep(400);

    // That thread is counted as waiting for one, and the queue holds nothing.
    Boolean waiting = false;
    Integer count = -1;
    Integer size = -1;
    EXPECT_EQ(NOERROR, queue->HasWaitingConsumer(waiting));
    EXPECT_TRUE(waiting);
    EXPECT_EQ(NOERROR, queue->GetWaitingConsumerCount(count));
    EXPECT_EQ(1, count);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);

    Boolean transferred = false;
    EXPECT_EQ(NOERROR, queue->TryTransfer(Box("m"), &transferred));
    EXPECT_TRUE(transferred);
    ASSERT_EQ(NOERROR, taker->Join(10000));
    EXPECT_EQ(NOERROR, sOutcome);
    EXPECT_STREQ("m", TextOf(sGot).string());

    // It was handed over, not put in the queue: nothing was ever in it.
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Handing one over when nobody is waiting for one. Without a time nothing is
 * waited for and nothing goes into the queue at all; with a time the element
 * goes to the tail and is waited for, and what ends that wait is somebody
 * taking it out - a thread that never waited for anything ends it too - in
 * the order the elements stand in.
 */
TEST(CLinkedTransferQueueTest, HandingOneOverWhenNobodyIsWaiting)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());

    // Asked once, there and then: false, and the element is not put in.
    Boolean transferred = true;
    EXPECT_EQ(NOERROR, queue->TryTransfer(Box("z"), &transferred));
    EXPECT_FALSE(transferred);
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_STREQ("[]", WhatItSaysItHolds(queue).string());

    // A time that is not positive is asked once, there and then, the same as
    // no time at all, which is what java answers.
    AutoPtr<ITimeUnit> ms = NewMilliseconds();
    EXPECT_EQ(NOERROR, queue->TryTransfer(Box("y"), 0, ms, &transferred));
    EXPECT_FALSE(transferred);
    EXPECT_EQ(NOERROR, queue->TryTransfer(Box("y"), -5, ms, &transferred));
    EXPECT_FALSE(transferred);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);

    // With a time: it goes to the tail and is waited for.
    sQueue = queue;
    sWaiting = IBlockingQueue::Probe(queue);
    sGot = nullptr;
    sOutcome = NOERROR;
    sBack = false;

    EXPECT_EQ(NOERROR, asQueue->Offer(Box("first")));
    AutoPtr<Giver> giver = new Giver("second");
    ASSERT_EQ(NOERROR, giver->Constructor());
    ASSERT_EQ(NOERROR, giver->Start());
    Thread::Sleep(400);

    EXPECT_FALSE(sBack) << "it waits until somebody takes that very element";
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(2, size);
    EXPECT_STREQ("[first, second]", WhatItSaysItHolds(queue).string());

    // What ends the wait is the taking, and the elements are taken in order:
    // taking the one in front of it does not end it.
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("first", TextOf(got).string());
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("second", TextOf(got).string());

    ASSERT_EQ(NOERROR, giver->Join(10000));
    EXPECT_EQ(NOERROR, sOutcome);
    EXPECT_TRUE(sBack);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * A hand over that nobody came for: java takes what was brought back out of
 * the queue, which is what its own description of the call leaves unsaid. So
 * does an interrupt.
 */
TEST(CLinkedTransferQueueTest, AHandOverThatNobodyCameFor)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());

    AutoPtr<ITimeUnit> ms = NewMilliseconds();
    EXPECT_EQ(NOERROR, asQueue->Offer(Box("head")));

    Boolean transferred = true;
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, queue->TryTransfer(Box("tail"), 300, ms, &transferred));
    Long waitedMs = MillisecondsSince(before);
    EXPECT_FALSE(transferred);
    EXPECT_GE(waitedMs, 250) << "it waited for the time it was given";

    // What was brought is not left standing in the queue.
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_STREQ("[head]", WhatItSaysItHolds(queue).string());
    Boolean result = true;
    EXPECT_EQ(NOERROR, asCollection->Contains(Box("tail"), result));
    EXPECT_FALSE(result);

    // So a thread that comes for one afterwards is given what was already
    // there, and not what was taken back out.
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("head", TextOf(got).string());
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_TRUE(nullptr == got);

    // An interrupt ends the wait the same way, and takes it back out too.
    sQueue = queue;
    sWaiting = IBlockingQueue::Probe(queue);
    sGot = nullptr;
    sOutcome = NOERROR;
    sBack = false;

    EXPECT_EQ(NOERROR, asQueue->Offer(Box("one")));
    AutoPtr<Giver> giver = new Giver("two");
    ASSERT_EQ(NOERROR, giver->Constructor());
    ASSERT_EQ(NOERROR, giver->Start());
    Thread::Sleep(400);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(2, size);

    EXPECT_EQ(NOERROR, giver->Interrupt());
    ASSERT_EQ(NOERROR, giver->Join(10000));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sOutcome);

    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_STREQ("[one]", WhatItSaysItHolds(queue).string());
}

/**
 * A hand over met by a thread that comes along later, while the one that
 * brought it is still waiting.
 */
TEST(CLinkedTransferQueueTest, AHandOverMetByAThreadThatComesLater)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    sQueue = queue;
    sWaiting = IBlockingQueue::Probe(queue);
    sGot = nullptr;
    sOutcome = NOERROR;
    sBack = false;

    AutoPtr<LateTaker> taker = new LateTaker();
    ASSERT_EQ(NOERROR, taker->Constructor());
    ASSERT_EQ(NOERROR, taker->Start());

    AutoPtr<ITimeUnit> ms = NewMilliseconds();
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    Boolean transferred = false;
    EXPECT_EQ(NOERROR, queue->TryTransfer(Box("late"), 10000, ms, &transferred));
    Long waitedMs = MillisecondsSince(before);
    EXPECT_TRUE(transferred);
    EXPECT_LT(waitedMs, 5000) << "it was met as soon as that thread came";

    ASSERT_EQ(NOERROR, taker->Join(10000));
    EXPECT_EQ(NOERROR, sOutcome);
    EXPECT_STREQ("late", TextOf(sGot).string());
}

/**
 * How many threads are waiting for one: a thread that is in Take or in Poll
 * with a time, and not one that took without waiting. What is in the queue is
 * counted apart.
 */
TEST(CLinkedTransferQueueTest, HowManyThreadsAreWaitingForOne)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());

    sQueue = queue;
    sWaiting = IBlockingQueue::Probe(queue);

    AutoPtr<Taker> takers[3];
    for (Integer i = 0; i < 3; i++) {
        takers[i] = new Taker();
        ASSERT_EQ(NOERROR, takers[i]->Constructor());
    }
    for (Integer i = 0; i < 3; i++) {
        ASSERT_EQ(NOERROR, takers[i]->Start());
    }
    Thread::Sleep(400);

    Boolean waiting = false;
    Integer count = -1;
    Integer size = -1;
    EXPECT_EQ(NOERROR, queue->HasWaitingConsumer(waiting));
    EXPECT_TRUE(waiting);
    EXPECT_EQ(NOERROR, queue->GetWaitingConsumerCount(count));
    EXPECT_EQ(3, count);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size) << "those waiting are not counted as what is in it";

    // An interrupt takes them out of the count.
    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, takers[i]->Interrupt());
    }
    for (Integer i = 0; i < 3; i++) {
        ASSERT_EQ(NOERROR, takers[i]->Join(10000));
    }
    Thread::Sleep(200);
    EXPECT_EQ(NOERROR, queue->GetWaitingConsumerCount(count));
    EXPECT_EQ(0, count);

    // A thread in Poll with a time is waiting for one too.
    AutoPtr<TimedTaker> timed = new TimedTaker();
    ASSERT_EQ(NOERROR, timed->Constructor());
    ASSERT_EQ(NOERROR, timed->Start());
    Thread::Sleep(400);
    EXPECT_EQ(NOERROR, queue->HasWaitingConsumer(waiting));
    EXPECT_TRUE(waiting);
    EXPECT_EQ(NOERROR, queue->GetWaitingConsumerCount(count));
    EXPECT_EQ(1, count);

    Boolean transferred = false;
    EXPECT_EQ(NOERROR, queue->TryTransfer(Box("timed"), &transferred));
    EXPECT_TRUE(transferred);
    ASSERT_EQ(NOERROR, timed->Join(10000));
}

/**
 * Waiting with a time: what is taken out waits no longer than it was given,
 * and what goes in never waits at all.
 */
TEST(CLinkedTransferQueueTest, WaitingWithATime)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IBlockingQueue> waits = IBlockingQueue::Probe(queue);
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != waits.Get());

    AutoPtr<ITimeUnit> ms = NewMilliseconds();
    AutoPtr<IInterface> got;

    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, waits->Poll(300, ms, got));
    Long waitedMs = MillisecondsSince(before);
    EXPECT_TRUE(nullptr == got);
    EXPECT_GE(waitedMs, 250);
    EXPECT_LT(waitedMs, 5000) << "it waited no longer than it was given";

    // An interrupt that is standing already ends the wait at once, and an
    // interrupt that comes while it waits ends it too.
    sQueue = queue;
    sWaiting = waits;
    sOutcome = NOERROR;
    sBack = false;
    before = std::chrono::steady_clock::now();
    AutoPtr<SelfInterrupter> interrupted = new SelfInterrupter();
    ASSERT_EQ(NOERROR, interrupted->Constructor());
    ASSERT_EQ(NOERROR, interrupted->Start());
    ASSERT_EQ(NOERROR, interrupted->Join(10000));
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sOutcome);
    EXPECT_TRUE(sBack);
    EXPECT_LT(MillisecondsSince(before), 2000)
            << "the wait was ended by the interrupt, not by the time";

    // A time that is not positive is asked once, there and then.
    before = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, waits->Poll(0, ms, got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_EQ(NOERROR, waits->Poll(-5, ms, got));
    EXPECT_TRUE(nullptr == got);
    EXPECT_LT(MillisecondsSince(before), 250);

    // What goes in answers true for any time at all: there is always room.
    Boolean changed = false;
    EXPECT_EQ(NOERROR, waits->Offer(Box("v"), 0, ms, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, waits->Offer(Box("w"), -5, ms, &changed));
    EXPECT_TRUE(changed);
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(2, size);

    // And waiting ends as soon as there is something to take. What is taken
    // is the head, so what went in earlier comes out first: the two that are
    // already in it are taken out first.
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("v", TextOf(got).string());
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("w", TextOf(got).string());

    sQueue = queue;
    sWaiting = waits;
    sGot = nullptr;
    sOutcome = NOERROR;
    sBack = false;
    AutoPtr<Taker> taker = new Taker();
    ASSERT_EQ(NOERROR, taker->Constructor());
    ASSERT_EQ(NOERROR, taker->Start());
    Thread::Sleep(300);
    EXPECT_EQ(NOERROR, asQueue->Offer(Box("now")));
    ASSERT_EQ(NOERROR, taker->Join(10000));
    EXPECT_EQ(NOERROR, sOutcome);
    EXPECT_STREQ("now", TextOf(sGot).string());
}

/**
 * Everything taken out at once, into a collection: nothing is waited for.
 */
TEST(CLinkedTransferQueueTest, EverythingTakenOutAtOnce)
{
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    ASSERT_TRUE(nullptr != list.Get());
    EXPECT_EQ(NOERROR, list->Add(Box("p")));
    EXPECT_EQ(NOERROR, list->Add(Box("q")));
    EXPECT_EQ(NOERROR, list->Add(Box("r")));

    AutoPtr<ITransferQueue> queue = NewQueue(ICollection::Probe(list));
    ASSERT_TRUE(nullptr != queue.Get());
    EXPECT_STREQ("[p, q, r]", WhatItSaysItHolds(queue).string());

    AutoPtr<IBlockingQueue> waits = IBlockingQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != waits.Get());

    AutoPtr<IArrayList> sink;
    CArrayList::New(IID_IArrayList, (IInterface**)&sink);
    Integer number = -1;
    EXPECT_EQ(NOERROR, waits->DrainTo(ICollection::Probe(sink), &number));
    EXPECT_EQ(3, number);
    EXPECT_STREQ("[p, q, r]", WhatItSaysItHolds(sink).string());
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);

    AutoPtr<IArrayList> more;
    CArrayList::New(IID_IArrayList, (IInterface**)&more);
    EXPECT_EQ(NOERROR, more->Add(Box("s")));
    EXPECT_EQ(NOERROR, more->Add(Box("t")));
    EXPECT_EQ(NOERROR, more->Add(Box("u")));
    EXPECT_EQ(NOERROR, asCollection->AddAll(ICollection::Probe(more)));

    AutoPtr<IArrayList> sink2;
    CArrayList::New(IID_IArrayList, (IInterface**)&sink2);
    EXPECT_EQ(NOERROR, waits->DrainTo(ICollection::Probe(sink2), 2, &number));
    EXPECT_EQ(2, number);
    EXPECT_STREQ("[s, t]", WhatItSaysItHolds(sink2).string());
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);

    // Nothing to take them into, and the queue itself.
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, waits->DrainTo(nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            waits->DrainTo(ICollection::Probe(queue)));

    // A number of them that is not positive takes none and is no error.
    EXPECT_EQ(NOERROR, waits->DrainTo(ICollection::Probe(sink2), 0, &number));
    EXPECT_EQ(0, number);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * The rest of what a gathering is asked for: what is in it, what is taken out
 * by what it is equal to, the walk over it, and what is answered as an array.
 */
TEST(CLinkedTransferQueueTest, TheRestOfWhatAGatheringIsAskedFor)
{
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    ASSERT_TRUE(nullptr != list.Get());
    EXPECT_EQ(NOERROR, list->Add(Box("n1")));
    EXPECT_EQ(NOERROR, list->Add(Box("n2")));
    EXPECT_EQ(NOERROR, list->Add(Box("n3")));

    AutoPtr<ITransferQueue> queue = NewQueue(ICollection::Probe(list));
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());

    // What is in it and what is not, asked for a whole gathering at once.
    AutoPtr<IArrayList> some;
    CArrayList::New(IID_IArrayList, (IInterface**)&some);
    EXPECT_EQ(NOERROR, some->Add(Box("n1")));
    EXPECT_EQ(NOERROR, some->Add(Box("n3")));
    AutoPtr<IArrayList> other;
    CArrayList::New(IID_IArrayList, (IInterface**)&other);
    EXPECT_EQ(NOERROR, other->Add(Box("n1")));
    EXPECT_EQ(NOERROR, other->Add(Box("elsewhere")));

    Boolean result = true;
    EXPECT_EQ(NOERROR, asCollection->ContainsAll(ICollection::Probe(some), result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, asCollection->ContainsAll(ICollection::Probe(other), result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, asCollection->RemoveAll(ICollection::Probe(other), &result));
    EXPECT_TRUE(result);
    EXPECT_STREQ("[n2, n3]", WhatItSaysItHolds(queue).string());

    EXPECT_EQ(NOERROR, asCollection->RetainAll(ICollection::Probe(some), &result));
    EXPECT_TRUE(result);
    EXPECT_STREQ("[n3]", WhatItSaysItHolds(queue).string());

    // Back to three of them, for what is asked of one of them.
    EXPECT_EQ(NOERROR, asCollection->Clear());
    EXPECT_EQ(NOERROR, asCollection->AddAll(ICollection::Probe(list)));
    EXPECT_STREQ("[n1, n2, n3]", WhatItSaysItHolds(queue).string());

    result = false;
    EXPECT_EQ(NOERROR, asCollection->Contains(Box("n2"), result));
    EXPECT_TRUE(result);
    Boolean changed = false;
    EXPECT_EQ(NOERROR, asCollection->Remove(Box("n2"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_STREQ("[n1, n3]", WhatItSaysItHolds(queue).string());

    Array<IInterface*>* objs = nullptr;
    EXPECT_EQ(NOERROR, asCollection->ToArray(&objs));
    ASSERT_TRUE(nullptr != objs);
    ASSERT_EQ(2, objs->GetLength());
    EXPECT_STREQ("n1", TextOf((*objs)[0]).string());
    EXPECT_STREQ("n3", TextOf((*objs)[1]).string());
    delete objs;

    // Asked for by a face they do not answer: the place is left empty, which
    // is what the other collections of this library answer.
    objs = nullptr;
    EXPECT_EQ(NOERROR, asCollection->ToArray(IID_IArrayList, &objs));
    ASSERT_TRUE(nullptr != objs);
    ASSERT_EQ(2, objs->GetLength());
    EXPECT_TRUE(nullptr == (*objs)[0]);
    delete objs;

    // The walk over it, and taking out what it handed out.
    AutoPtr<IIterator> walk;
    EXPECT_EQ(NOERROR, asCollection->GetIterator(walk));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, walk->Remove())
            << "nothing has been handed out yet";
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, walk->Next(got));
    EXPECT_STREQ("n1", TextOf(got).string());
    EXPECT_EQ(NOERROR, walk->Remove());
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, walk->Remove())
            << "what was handed out is taken out once";
    EXPECT_STREQ("[n3]", WhatItSaysItHolds(queue).string());

    // And everything taken out at once.
    EXPECT_EQ(NOERROR, asCollection->Clear());
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_STREQ("[]", WhatItSaysItHolds(queue).string());

    // A gathering of things not there at all, and one holding a null handle.
    AutoPtr<ITransferQueue> refused = NewQueue(nullptr);
    EXPECT_TRUE(nullptr == refused.Get());
    AutoPtr<IArrayList> withNothing;
    CArrayList::New(IID_IArrayList, (IInterface**)&withNothing);
    EXPECT_EQ(NOERROR, withNothing->Add(nullptr));
    refused = NewQueue(ICollection::Probe(withNothing));
    EXPECT_TRUE(nullptr == refused.Get());
}

/**
 * The same queue asked for by the face of a queue that waits, and by the face
 * of a queue: both are this one, and the two ends are there under those names
 * as well.
 */
TEST(CLinkedTransferQueueTest, TheSameOneAskedForByEitherFace)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IBlockingQueue> waits = IBlockingQueue::Probe(queue);
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != waits.Get());
    ASSERT_TRUE(nullptr != asQueue.Get());

    EXPECT_EQ(NOERROR, waits->Put(Box("one")));
    EXPECT_EQ(NOERROR, waits->Put(Box("two")));

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, asQueue->Peek(got));
    EXPECT_STREQ("one", TextOf(got).string());
    EXPECT_EQ(NOERROR, waits->Take(got));
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("two", TextOf(got).string());

    // And what is handed over is handed over under either face.
    sQueue = queue;
    sWaiting = waits;
    sGot = nullptr;
    sOutcome = NOERROR;
    sBack = false;
    AutoPtr<Taker> taker = new Taker();
    ASSERT_EQ(NOERROR, taker->Constructor());
    ASSERT_EQ(NOERROR, taker->Start());
    Thread::Sleep(300);
    Boolean transferred = false;
    EXPECT_EQ(NOERROR, queue->TryTransfer(Box("handed"), &transferred));
    EXPECT_TRUE(transferred);
    ASSERT_EQ(NOERROR, taker->Join(10000));
    EXPECT_STREQ("handed", TextOf(sGot).string());

    // Same object, asked for by either face.
    Boolean same = false;
    EXPECT_EQ(NOERROR, asCollection->Equals(waits, same));
    EXPECT_TRUE(same);
    EXPECT_EQ(NOERROR, asCollection->Equals(asQueue, same));
    EXPECT_TRUE(same);
}

namespace {

constexpr Integer GIVERS = 4;
constexpr Integer EACH = 2000;

class Hander
    : public Thread
{
public:
    Hander(
        /* [in] */ Integer which)
        : mWhich(which) {}

    ECode Run() override
    {
        for (Integer i = 0; i < EACH; i++) {
            char text[32];
            snprintf(text, sizeof(text), "%d-%d", (int)mWhich, (int)i);
            FAIL_RETURN(sQueue->Transfer(Box(text)));
        }
        return NOERROR;
    }

private:
    Integer mWhich;
};

}  // namespace

/**
 * Several threads handing over at once: nothing that was handed over is lost,
 * and nothing that was handed over is handed out twice.
 */
TEST(CLinkedTransferQueueTest, SeveralThreadsHandingOverAtOnce)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());

    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());

    sQueue = queue;
    sWaiting = IBlockingQueue::Probe(queue);

    AutoPtr<Hander> handers[GIVERS];
    for (Integer t = 0; t < GIVERS; t++) {
        handers[t] = new Hander(t);
        ASSERT_EQ(NOERROR, handers[t]->Constructor());
    }
    for (Integer t = 0; t < GIVERS; t++) {
        ASSERT_EQ(NOERROR, handers[t]->Start());
    }

    std::set<std::string> seen;
    Integer taken = 0;
    AutoPtr<IInterface> got;
    while (taken < GIVERS * EACH) {
        EXPECT_EQ(NOERROR, asQueue->Poll(got));
        if (nullptr == got) {
            Thread::Sleep(1);
            continue;
        }
        seen.insert(std::string(TextOf(got).string()));
        taken++;
        got = nullptr;
    }

    for (Integer t = 0; t < GIVERS; t++) {
        ASSERT_EQ(NOERROR, handers[t]->Join(60000));
    }

    EXPECT_EQ(GIVERS * EACH, taken);
    EXPECT_EQ(GIVERS * EACH, (Integer)seen.size())
            << "nothing that was handed over may be lost or handed out twice";

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

//---- What java answered, asked of this queue ----------------------------

/** What is written down for a number that was answered. */
static void AppendHowMany(
    /* [in] */ String& out,
    /* [in] */ Integer howMany)
{
    out += String::Format("%d", howMany) + String(",");
}

static void AppendBoolean(
    /* [in] */ String& out,
    /* [in] */ Boolean yes)
{
    out += yes ? String("true,") : String("false,");
}

/** What came out: ~ is what "there was nothing" looks like. */
static void AppendWhatCameOut(
    /* [in] */ String& out,
    /* [in] */ IInterface* thing)
{
    out += (nullptr == thing ? String("~,") : TextOf(thing) + String(","));
}

/** A refusal, called by the name java calls it; - for what gives nothing back. */
static void AppendOutcome(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    if (NOERROR == ec) {
        out += String("-,");
    }
    else if (como::core::E_NULL_POINTER_EXCEPTION == ec) {
        out += String("!NullPointerException,");
    }
    else if (como::util::E_NO_SUCH_ELEMENT_EXCEPTION == ec) {
        out += String("!NoSuchElementException,");
    }
    else if (como::E_ILLEGAL_ARGUMENT_EXCEPTION == ec) {
        out += String("!IllegalArgumentException,");
    }
    else if (como::core::E_ILLEGAL_STATE_EXCEPTION == ec) {
        out += String("!IllegalStateException,");
    }
    else if (como::core::E_INTERRUPTED_EXCEPTION == ec) {
        out += String("!InterruptedException,");
    }
    else {
        out += String::Format("!%d,", ec);
    }
}

/** The thing a tag names: z is nothing at all. */
static AutoPtr<IInterface> ThingWritten(
    /* [in] */ const String& text)
{
    if (text.Equals("z")) {
        return AutoPtr<IInterface>(nullptr);
    }
    AutoPtr<IInterface> thing = Box(text.string());
    return thing;
}

/** The gathering a tag names: z is a gathering that is not there. */
static AutoPtr<ICollection> GatheringWritten(
    /* [in] */ const String& text)
{
    if (text.Equals("z")) {
        return AutoPtr<ICollection>(nullptr);
    }

    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);

    Integer from = 0;
    while (from <= text.GetLength()) {
        Integer comma = text.IndexOf(",", from);
        if (comma < 0) {
            comma = text.GetLength();
        }
        String one = text.Substring(from, comma);
        if (one.GetLength() > 0) {
            list->Add(ThingWritten(one).Get(), nullptr);
        }
        from = comma + 1;
    }
    AutoPtr<ICollection> gathering = ICollection::Probe(list);
    return gathering;
}

/** What the walk hands out, written the way the table writes it. */
static void AppendWalk(
    /* [in] */ String& out,
    /* [in] */ IIterator* walk)
{
    String said;
    Boolean has = false;
    while (SUCCEEDED(walk->HasNext(has)) && has) {
        AutoPtr<IInterface> got;
        if (FAILED(walk->Next(got))) {
            break;
        }
        if (said.GetLength() > 0) {
            said += String(" ");
        }
        said += TextOf(got);
    }
    out += (0 == said.GetLength()) ? String("~,") : (said + String(","));
}

/**
 * What this queue answers for everything a row asks of it, written the way
 * /home/xilong/hd8t/tmp/jprobe/LTQ57.java wrote what java answered, so that
 * the two can be put next to each other. One thread asks everything and
 * nothing is waited for: a hand over that nobody came for is asked for here
 * only to be told that nobody came for it.
 */
static String WhatIsAskedOfAQueue(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<ITransferQueue> queue;

    String all(row);
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (0 == step.GetLength()) {
            continue;
        }

        Boolean made = step.Equals("n") || step.StartsWith("nc:");
        if (nullptr == queue.Get() && !made) {
            // Nothing was made to ask: java answers a NullPointerException
            // for every step of such a row.
            AppendOutcome(out, como::core::E_NULL_POINTER_EXCEPTION);
            continue;
        }

        String arg = step.Substring(step.IndexOf(":") + 1, step.GetLength());

        if (made) {
            queue = nullptr;
            ECode ec;
            if (step.Equals("n")) {
                ec = CLinkedTransferQueue::New(
                        IID_ITransferQueue, (IInterface**)&queue);
            }
            else {
                AutoPtr<ICollection> given = GatheringWritten(arg);
                ec = CLinkedTransferQueue::New(
                        given, IID_ITransferQueue, (IInterface**)&queue);
            }
            if (nullptr == queue.Get() && NOERROR == ec) {
                ec = como::core::E_NULL_POINTER_EXCEPTION;
            }
            AppendOutcome(out, ec);
        }
        else if (step.Equals("sz")) {
            Integer howMany = -1;
            ECode ec = ICollection::Probe(queue)->GetSize(howMany);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendHowMany(out, howMany);
            }
        }
        else if (step.Equals("ie")) {
            Boolean empty = false;
            ECode ec = ICollection::Probe(queue)->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, empty);
            }
        }
        else if (step.Equals("rc")) {
            Integer capacity = -1;
            ECode ec = IBlockingQueue::Probe(queue)->RemainingCapacity(capacity);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendHowMany(out, capacity);
            }
        }
        else if (step.Equals("hw")) {
            Boolean waiting = false;
            ECode ec = queue->HasWaitingConsumer(waiting);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, waiting);
            }
        }
        else if (step.Equals("wc")) {
            Integer count = -1;
            ECode ec = queue->GetWaitingConsumerCount(count);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendHowMany(out, count);
            }
        }

        else if (step.StartsWith("a:")) {
            Boolean changed = false;
            ECode ec = IQueue::Probe(queue)->Add(ThingWritten(arg).Get(), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.StartsWith("o:")) {
            Boolean changed = false;
            ECode ec = IQueue::Probe(queue)->Offer(ThingWritten(arg).Get(), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.StartsWith("ot:")) {
            Integer second = step.IndexOf(":", step.IndexOf(":") + 1);
            String forHowLong = step.Substring(second + 1, step.GetLength());
            Boolean changed = false;
            ECode ec = IBlockingQueue::Probe(queue)->Offer(
                    ThingWritten(step.Substring(
                            step.IndexOf(":") + 1, second)).Get(),
                    strtol(forHowLong.string(), nullptr, 10),
                    NewMilliseconds(), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.StartsWith("pu:")) {
            AppendOutcome(out, IBlockingQueue::Probe(queue)->Put(
                    ThingWritten(arg).Get()));
        }
        else if (step.StartsWith("tt:")) {
            Boolean handed = false;
            ECode ec = queue->TryTransfer(ThingWritten(arg).Get(), &handed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, handed);
            }
        }
        else if (step.StartsWith("ttt:")) {
            Integer second = step.IndexOf(":", step.IndexOf(":") + 1);
            String forHowLong = step.Substring(second + 1, step.GetLength());
            Boolean handed = false;
            ECode ec = queue->TryTransfer(
                    ThingWritten(step.Substring(
                            step.IndexOf(":") + 1, second)).Get(),
                    strtol(forHowLong.string(), nullptr, 10),
                    NewMilliseconds(), &handed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, handed);
            }
        }

        else if (step.Equals("p")) {
            AutoPtr<IInterface> got;
            ECode ec = IQueue::Probe(queue)->Poll(got);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.StartsWith("pt:")) {
            AutoPtr<IInterface> got;
            ECode ec = IBlockingQueue::Probe(queue)->Poll(
                    strtol(arg.string(), nullptr, 10), NewMilliseconds(), got);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.Equals("k")) {
            AutoPtr<IInterface> got;
            ECode ec = IQueue::Probe(queue)->Peek(got);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.Equals("e")) {
            AutoPtr<IInterface> got;
            ECode ec = IQueue::Probe(queue)->Element(got);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.Equals("rm")) {
            IInterface* taken = nullptr;
            ECode ec = IQueue::Probe(queue)->Remove(&taken);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AutoPtr<IInterface> holder = taken;
                if (nullptr != taken) {
                    // The call handed its own reference over with the element.
                    taken->Release();
                }
                AppendWhatCameOut(out, holder);
            }
        }
        else if (step.StartsWith("r:")) {
            Boolean changed = false;
            ECode ec = ICollection::Probe(queue)->Remove(
                    ThingWritten(arg).Get(), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }

        else if (step.StartsWith("c:")) {
            Boolean there = false;
            ECode ec = ICollection::Probe(queue)->Contains(
                    ThingWritten(arg).Get(), there);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, there);
            }
        }
        else if (step.Equals("cl")) {
            AppendOutcome(out, ICollection::Probe(queue)->Clear());
        }
        else if (step.Equals("ta")) {
            Array<IInterface*>* objs = nullptr;
            ECode ec = ICollection::Probe(queue)->ToArray(&objs);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                String said;
                if (nullptr != objs) {
                    for (Integer i = 0; i < objs->GetLength(); i++) {
                        if (said.GetLength() > 0) {
                            said += String(" ");
                        }
                        said += TextOf((*objs)[i]);
                    }
                    delete objs;
                }
                out += (0 == said.GetLength()) ? String("~,") : (said + String(","));
            }
        }
        else if (step.Equals("it")) {
            AutoPtr<IIterator> walk;
            ECode ec = ICollection::Probe(queue)->GetIterator(walk);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendWalk(out, walk);
            }
        }
        else if (step.Equals("ir") || step.Equals("iw")) {
            AutoPtr<IIterator> walk;
            ECode ec = ICollection::Probe(queue)->GetIterator(walk);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AutoPtr<IInterface> got;
                ec = walk->Next(got);
                if (FAILED(ec)) {
                    AppendOutcome(out, ec);
                }
                else {
                    ec = walk->Remove();
                    if (FAILED(ec)) {
                        AppendOutcome(out, ec);
                    }
                    else if (step.Equals("iw")) {
                        // Taking out what was handed out twice is refused.
                        AppendOutcome(out, walk->Remove());
                    }
                    else {
                        out += String("-,");
                    }
                }
            }
        }

        else if (step.Equals("dt") || step.StartsWith("dtm:")
                || step.Equals("dts") || step.Equals("dtz")) {
            AutoPtr<IArrayList> sink;
            CArrayList::New(IID_IArrayList, (IInterface**)&sink);
            ICollection* into = ICollection::Probe(sink);
            if (step.Equals("dts")) {
                into = ICollection::Probe(queue);
            }
            else if (step.Equals("dtz")) {
                into = nullptr;
            }

            Integer number = -1;
            ECode ec;
            if (step.StartsWith("dtm:")) {
                ec = IBlockingQueue::Probe(queue)->DrainTo(
                        into, strtol(arg.string(), nullptr, 10), &number);
            }
            else {
                ec = IBlockingQueue::Probe(queue)->DrainTo(into, &number);
            }
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendHowMany(out, number);
            }
        }

        else if (step.StartsWith("ad:")) {
            Boolean changed = false;
            ECode ec = ICollection::Probe(queue)->AddAll(
                    GatheringWritten(arg), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.Equals("adz")) {
            Boolean changed = false;
            AppendOutcome(out, ICollection::Probe(queue)->AddAll(
                    nullptr, &changed));
        }
        else if (step.Equals("ads")) {
            Boolean changed = false;
            AppendOutcome(out, ICollection::Probe(queue)->AddAll(
                    ICollection::Probe(queue), &changed));
        }
        else if (step.StartsWith("ca:")) {
            Boolean there = false;
            ECode ec = ICollection::Probe(queue)->ContainsAll(
                    GatheringWritten(arg), there);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, there);
            }
        }
        else if (step.StartsWith("ra:")) {
            Boolean changed = false;
            ECode ec = ICollection::Probe(queue)->RemoveAll(
                    GatheringWritten(arg), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.StartsWith("rt:")) {
            Boolean changed = false;
            ECode ec = ICollection::Probe(queue)->RetainAll(
                    GatheringWritten(arg), &changed);
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, changed);
            }
        }
        else if (step.Equals("rz")) {
            Boolean changed = false;
            AppendOutcome(out, ICollection::Probe(queue)->RemoveAll(
                    nullptr, &changed));
        }

        else if (step.Equals("i")) {
            AutoPtr<como::core::IThread> self;
            ECode ec = Thread::GetCurrentThread(&self);
            if (SUCCEEDED(ec) && (nullptr != self)) {
                ec = self->Interrupt();
            }
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                out += String("-,");
            }
        }
        else if (step.Equals("ic")) {
            // Asked without taking the interrupt away: java's isInterrupted
            // leaves it standing, and this table asks it more than once.
            AutoPtr<como::core::IThread> self;
            Boolean standing = false;
            ECode ec = Thread::GetCurrentThread(&self);
            if (SUCCEEDED(ec) && (nullptr != self)) {
                ec = self->IsInterrupted(standing);
            }
            if (FAILED(ec)) {
                AppendOutcome(out, ec);
            }
            else {
                AppendBoolean(out, standing);
            }
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/**
 * Every row of what java answered for a queue a thread may hand an element
 * straight over to, /home/xilong/hd8t/tmp/jprobe/ltq57.txt, asked of this one.
 * The row is written before the bar, what java answered after it.
 */
TEST(CLinkedTransferQueueTest, WhatJavaAnswersOfAQueueThatHandsOneOver)
{
    static const char* LTQ_ROWS[] = {
    "n;sz;ie;rc;hw;wc|-,0,true,2147483647,false,0,",
    "n;p;k;sz;ta;it|-,~,~,0,~,~,",
    "n;e;rm|-,!NoSuchElementException,!NoSuchElementException,",
    "n;c:1;r:1;cl;sz|-,false,false,-,0,",
    "n;a:1;sz;ta|-,true,1,1,",
    "n;o:1;sz;ta|-,true,1,1,",
    "n;pu:1;sz;ta|-,-,1,1,",
    "n;ot:1:0;sz;ta|-,true,1,1,",
    "n;ot:1:10;sz;ta|-,true,1,1,",
    "n;ot:1:-5;sz;ta|-,true,1,1,",
    "n;a:1;a:2;a:3;ta;k;sz;p;sz;k;ta|-,true,true,true,1 2 3,1,3,1,2,2,2 3,",
    "n;pu:1;pu:2;k;k;sz;p;p;p;sz|-,-,-,1,1,2,1,2,~,0,",
    "n;tt:1;sz;ta;hw;wc|-,false,0,~,false,0,",
    "n;ttt:1:0;sz;ta|-,false,0,~,",
    "n;ttt:1:10;sz;ta|-,false,0,~,",
    "n;ttt:1:-5;sz;ta|-,false,0,~,",
    "n;a:1;tt:2;sz;ta|-,true,false,1,1,",
    "n;hw;wc;sz|-,false,0,0,",
    "n;a:1;a:2;p;p;p;sz|-,true,true,1,2,~,0,",
    "n;a:1;a:2;pt:0;sz|-,true,true,1,1,",
    "n;a:1;a:2;pt:10;sz|-,true,true,1,1,",
    "n;pt:10;sz|-,~,0,",
    "n;pt:0;sz|-,~,0,",
    "n;pt:-5;sz|-,~,0,",
    "n;a:1;a:2;e;k;rm;rm;sz|-,true,true,1,1,1,2,0,",
    "n;a:1;a:2;rm;rm;rm;sz|-,true,true,1,2,!NoSuchElementException,0,",
    "n;a:z|-,!NullPointerException,",
    "n;o:z|-,!NullPointerException,",
    "n;pu:z|-,!NullPointerException,",
    "n;ot:z:10|-,!NullPointerException,",
    "n;tt:z|-,!NullPointerException,",
    "n;ttt:z:10|-,!NullPointerException,",
    "n;c:z|-,false,",
    "n;r:z|-,false,",
    "n;a:1;r:z;ta|-,true,false,1,",
    "n;a:x;a:y;a:x;a:w;a:x;r:x;ta;sz|-,true,true,true,true,true,true,y x w x,4,",
    "n;a:x;a:y;a:x;a:w;a:x;r:q;ta|-,true,true,true,true,true,false,x y x w x,",
    "n;r:1;sz|-,false,0,",
    "nc:1,2;sz;ta|-,2,1 2,",
    "nc:;sz;ie;ta|-,0,true,~,",
    "nc:z;sz|!NullPointerException,!NullPointerException,",
    "nc:1,z;sz|!NullPointerException,!NullPointerException,",
    "n;ad:1,2;sz;ta|-,true,2,1 2,",
    "n;a:1;ad:2,3;ta;sz|-,true,true,1 2 3,3,",
    "n;ad:;sz;ta|-,false,0,~,",
    "n;adz|-,!NullPointerException,",
    "n;a:1;ads;ta;sz|-,true,!IllegalArgumentException,1,1,",
    "n;a:1;ad:z;ta|-,true,!NullPointerException,1,",
    "n;a:1;a:2;a:3;ca:1,2;sz|-,true,true,true,true,3,",
    "n;a:1;a:2;a:3;ca:1,9;sz|-,true,true,true,false,3,",
    "n;a:1;a:2;a:3;ca:;sz|-,true,true,true,true,3,",
    "n;a:1;a:2;a:3;ra:1,2;ta;sz|-,true,true,true,true,3,1,",
    "n;a:1;a:2;a:3;ra:9;ta;sz|-,true,true,true,false,1 2 3,3,",
    "n;a:1;a:2;a:3;ra:;ta;sz|-,true,true,true,false,1 2 3,3,",
    "n;a:1;a:2;a:3;rz;ta|-,true,true,true,!NullPointerException,1 2 3,",
    "n;a:1;a:2;a:3;rt:1,2;ta;sz|-,true,true,true,true,1 2,2,",
    "n;a:1;a:2;a:3;rt:;ta;sz|-,true,true,true,true,~,0,",
    "n;a:1;a:2;a:3;rt:1;ta;sz|-,true,true,true,true,1,1,",
    "n;dt;sz;ta|-,0,0,~,",
    "n;a:1;a:2;a:3;dt;sz;ie;ta|-,true,true,true,3,0,true,~,",
    "n;a:1;a:2;a:3;dtm:2;sz;ta|-,true,true,true,2,1,3,",
    "n;a:1;a:2;a:3;dtm:0;sz;ta|-,true,true,true,0,3,1 2 3,",
    "n;a:1;a:2;a:3;dtm:-1;sz;ta|-,true,true,true,0,3,1 2 3,",
    "n;a:1;a:2;a:3;dtm:9;sz;ta|-,true,true,true,3,0,~,",
    "n;a:1;a:2;dts;ta;sz|-,true,true,!IllegalArgumentException,1 2,2,",
    "n;a:1;a:2;dtz;ta|-,true,true,!NullPointerException,1 2,",
    "n;a:1;a:2;a:3;it;ta|-,true,true,true,1 2 3,1 2 3,",
    "n;a:1;a:2;a:3;ir;ta;sz|-,true,true,true,-,2 3,2,",
    "n;a:1;a:2;a:3;iw;ta|-,true,true,true,!IllegalStateException,2 3,",
    "n;ir|-,!NoSuchElementException,",
    "n;a:1;a:2;cl;sz;ie;ta;it|-,true,true,-,0,true,~,~,",
    "n;a:1;a:2;cl;p;k;sz|-,true,true,-,~,~,0,",
    "n;a:1;a:2;cl;e;rm;sz|-,true,true,-,!NoSuchElementException,!NoSuchElementException,0,",
    "n;a:1;a:2;cl;a:3;ta;sz|-,true,true,-,true,3,1,",
    "n;i;p;ic;sz|-,-,~,true,0,",
    "n;i;k;ic;sz|-,-,~,true,0,",
    "n;i;a:1;o:1;ic;sz;ta|-,-,true,true,true,2,1 1,",
    "n;a:1;i;p;ic;ta|-,true,-,1,true,~,",
    "n;i;pt:10;ic;sz|-,-,!InterruptedException,false,0,",
    "n;i;tt:1;ic;sz;ta|-,-,false,true,0,~,",
    "n;i;ttt:1:10;ic;sz;ta|-,-,!InterruptedException,false,0,~,",
    "n;i;e;rm;ic;sz|-,-,!NoSuchElementException,!NoSuchElementException,true,0,",
    "n;i;dt;ic;sz|-,-,0,true,0,",
    };

    for (size_t i = 0; i < sizeof(LTQ_ROWS) / sizeof(LTQ_ROWS[0]); i++) {
        String row(LTQ_ROWS[i]);
        Integer bar = row.IndexOf("|");
        ASSERT_TRUE(bar >= 0) << "a row is a question and what java answered";

        String asked = row.Substring(0, bar);
        String want = row.Substring(bar + 1, row.GetLength());
        String got = WhatIsAskedOfAQueue(asked.string());
        EXPECT_STREQ(want.string(), got.string())
                << "row: " << LTQ_ROWS[i];
    }

    // An interrupt left standing would be there for whatever is asked next.
    Thread::Interrupted();
}

namespace {

/** Puts a few in while somebody else is draining the queue. */
class PutSomeIn
    : public Thread
{
public:
    PutSomeIn(
        /* [in] */ ICollection* into,
        /* [in] */ Integer howMany,
        /* [in] */ const char* tag)
        : mInto(into)
        , mHowMany(howMany)
        , mTag(tag) {}

    ECode Run() override
    {
        for (Integer i = 0; i < mHowMany; i++) {
            char text[32];
            snprintf(text, sizeof(text), "%s%d", mTag.string(), (int)i);
            Boolean changed = false;
            FAIL_RETURN(mInto->Add(Box(text), &changed));
        }
        return NOERROR;
    }

private:
    ICollection* mInto;
    Integer mHowMany;
    String mTag;
};

}  // namespace

/**
 * A drain that goes on while another thread is still putting in: everything
 * that was standing there when the drain began comes out, in the order it was
 * standing in, and nothing that was put in is lost (java's
 * testDrainToWithActivePut).
 */
TEST(CLinkedTransferQueueTest, WhatIsBeingDrainedWhileAnotherThreadIsStillPuttingIn)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<IBlockingQueue> asWaiting = IBlockingQueue::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());
    ASSERT_TRUE(nullptr != asQueue.Get());
    ASSERT_TRUE(nullptr != asWaiting.Get());

    const Integer BEFORE = 3;
    const Integer DURING = 3;
    for (Integer i = 0; i < BEFORE; i++) {
        char text[32];
        snprintf(text, sizeof(text), "a%d", (int)i);
        Boolean changed = false;
        ASSERT_EQ(NOERROR, asQueue->Add(Box(text), &changed));
        ASSERT_TRUE(changed);
    }

    AutoPtr<PutSomeIn> putter = new PutSomeIn(asCollection, DURING, "b");
    ASSERT_EQ(NOERROR, putter->Constructor());
    ASSERT_EQ(NOERROR, putter->Start());

    AutoPtr<IArrayList> sink;
    CArrayList::New(IID_IArrayList, (IInterface**)&sink);
    ASSERT_TRUE(nullptr != sink.Get());
    Integer drained = -1;
    ASSERT_EQ(NOERROR, asWaiting->DrainTo(ICollection::Probe(sink), &drained));
    EXPECT_GE(drained, BEFORE)
            << "everything standing there when the drain began comes out";

    AutoPtr<ICollection> into = ICollection::Probe(sink);
    ASSERT_TRUE(nullptr != into.Get());
    Array<IInterface*>* objs = nullptr;
    ASSERT_EQ(NOERROR, into->ToArray(&objs));
    ASSERT_TRUE(nullptr != objs);
    ASSERT_GE(objs->GetLength(), BEFORE);
    for (Integer i = 0; i < BEFORE; i++) {
        char text[32];
        snprintf(text, sizeof(text), "a%d", (int)i);
        EXPECT_STREQ(text, TextOf((*objs)[i]).string())
                << "the order it was standing in is the order it comes out in";
    }
    delete objs;

    ASSERT_EQ(NOERROR, putter->Join(10000));

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(BEFORE + DURING, size + drained)
            << "nothing that was put in may be lost";
}

/**
 * What is taken out by what it is equal to, and then put in again: the queue
 * is empty in between and what goes in next is what comes out next (java's
 * testRemoveElementAndAdd).
 */
TEST(CLinkedTransferQueueTest, WhatIsTakenOutByWhatItIsEqualToAndPutInAgain)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<IBlockingQueue> asWaiting = IBlockingQueue::Probe(queue);
    ASSERT_TRUE(nullptr != asCollection.Get());
    ASSERT_TRUE(nullptr != asQueue.Get());
    ASSERT_TRUE(nullptr != asWaiting.Get());

    Boolean changed = false;
    ASSERT_EQ(NOERROR, asQueue->Add(Box("one"), &changed));
    ASSERT_TRUE(changed);
    ASSERT_EQ(NOERROR, asQueue->Add(Box("two"), &changed));
    ASSERT_TRUE(changed);

    EXPECT_EQ(NOERROR, asCollection->Remove(Box("one"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asCollection->Remove(Box("two"), &changed));
    EXPECT_TRUE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size) << "both were taken out";

    ASSERT_EQ(NOERROR, asQueue->Add(Box("three"), &changed));
    EXPECT_TRUE(changed);

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, asWaiting->Take(got));
    EXPECT_STREQ("three", TextOf(got).string()) << "what went in last comes out";
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

/**
 * A thread handing one over is not a consumer waiting for one: what is asked
 * about waiting consumers is answered of the other side only, which is what
 * java answers ("returns true if there is at least one consumer waiting").
 *
 * What it brought does stand in the queue while it waits - that is the other
 * half of the same question, and the count of what is in the queue says so.
 */
TEST(CLinkedTransferQueueTest, AThreadHandingOneOverIsNoWaitingConsumer)
{
    AutoPtr<ITransferQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());
    AutoPtr<IQueue> asQueue = IQueue::Probe(queue);
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    ASSERT_TRUE(nullptr != asQueue.Get());

    sQueue = queue;
    sWaiting = IBlockingQueue::Probe(queue);
    sGot = nullptr;
    sOutcome = NOERROR;
    sBack = false;

    AutoPtr<Giver> giver = new Giver("waiting");
    ASSERT_EQ(NOERROR, giver->Constructor());
    ASSERT_EQ(NOERROR, giver->Start());
    Thread::Sleep(400);

    Boolean waiting = true;
    Integer count = -1;
    Integer size = -1;
    EXPECT_EQ(NOERROR, queue->HasWaitingConsumer(waiting));
    EXPECT_FALSE(waiting) << "the one waiting is handing one over, not asking for one";
    EXPECT_EQ(NOERROR, queue->GetWaitingConsumerCount(count));
    EXPECT_EQ(0, count);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size) << "what it brought is standing in the queue while it waits";

    // And it is taken out of there, which is what ends its wait.
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, asQueue->Poll(got));
    EXPECT_STREQ("waiting", TextOf(got).string());
    ASSERT_EQ(NOERROR, giver->Join(10000));
    EXPECT_EQ(NOERROR, sOutcome) << "it was handed over, so there was no error";
    EXPECT_TRUE(sBack) << "its call came back";
}

//---- B190: a name that stayed in the list of those who wait -------------
//
// A taker that asks with a time stands its name in the list of those who
// wait. When it then took a thing out of the queue, its name stayed behind
// in that list, though the thread was gone: a hand that came later gave its
// thing to the name, answered Transfer with success, and the thing stood in
// nobody's keeping. And a thing that a hand had already put in the keeping
// of a taker was lost the other way round, when the taker woke and took a
// thing out of the queue instead of the one it had been given. Each of the
// two halves of this is asked for here, both at once, by many hands.

namespace {

constexpr Integer B190_GIVERS = 6;
constexpr Integer B190_TAKERS = 6;
constexpr Integer B190_EACH = 30;
constexpr Integer B190_ROUNDS = 3;

std::atomic<Long> sProduced190(0);
std::atomic<Long> sTaken190(0);
std::atomic<Long> sFailed190(0);

AutoPtr<ITransferQueue> sQueue190;
AutoPtr<IQueue> sFall190;
AutoPtr<ITimeUnit> sMillis190;

class Giver190
    : public Thread
{
public:
    Giver190(
        /* [in] */ Integer which)
        : mWhich(which) {}

    ECode Run() override
    {
        for (Integer i = 0; i < B190_EACH; i++) {
            char text[32];
            snprintf(text, sizeof(text), "g%d-%d", (int)mWhich, (int)i);
            AutoPtr<IInterface> thing = Box(text);
            ECode ec;
            if ((mWhich % 2) == 0) {
                // The wait of a Transfer ends only when a taker has the thing.
                ec = sQueue190->Transfer(thing);
            }
            else {
                Boolean went = false;
                ec = sQueue190->TryTransfer(thing, 50, sMillis190, &went);
                if (SUCCEEDED(ec) && !went) {
                    // Nobody came: the thing stands in the queue, where a
                    // taker asks for it later.
                    ec = sFall190->Offer(thing, nullptr);
                }
            }
            if (FAILED(ec)) {
                sFailed190++;
                return ec;
            }
            sProduced190++;
        }
        return NOERROR;
    }

private:
    Integer mWhich;
};

class Poller190
    : public Thread
{
public:
    ECode Run() override
    {
        AutoPtr<IBlockingQueue> waits = IBlockingQueue::Probe(sQueue190);
        std::chrono::steady_clock::time_point giveUpAt =
                std::chrono::steady_clock::now()
                + std::chrono::seconds(20);
        while (sTaken190.load() < (Long)B190_GIVERS * B190_EACH
                && std::chrono::steady_clock::now() < giveUpAt) {
            AutoPtr<IInterface> got;
            ECode ec = waits->Poll(2, sMillis190, got);
            if (FAILED(ec)) {
                sFailed190++;
                return ec;
            }
            if (nullptr == got.Get()) {
                continue;
            }
            sTaken190++;
        }
        return NOERROR;
    }
};

}  // namespace

TEST(CLinkedTransferQueueTest, AThingHandedStraightOverIsNotLostWhenTheQueueIsAlsoRead)
{
    // Three rounds over fresh queues: one round asked for the loss and did
    // not always come upon it, for the stack the gone taker left its name on
    // is sometimes taken up by a taker that stands there still, and what is
    // handed to the name lands in its keeping after all.
    for (Integer round = 0; round < B190_ROUNDS; round++) {
    AutoPtr<ITransferQueue> queue;
    ASSERT_EQ(NOERROR, CLinkedTransferQueue::New(
            IID_ITransferQueue, (IInterface**)&queue));
    ASSERT_TRUE(nullptr != queue.Get());

    sQueue190 = queue;
    sFall190 = IQueue::Probe(queue);
    sMillis190 = NewMilliseconds();
    ASSERT_TRUE(nullptr != sFall190.Get());
    ASSERT_TRUE(nullptr != sMillis190.Get());
    sProduced190 = 0;
    sTaken190 = 0;
    sFailed190 = 0;

    std::vector<AutoPtr<Thread>> all;
    for (Integer t = 0; t < B190_GIVERS; t++) {
        AutoPtr<Giver190> one = new Giver190(t);
        ASSERT_EQ(NOERROR, one->Constructor());
        all.push_back(one);
    }
    for (Integer t = 0; t < B190_TAKERS; t++) {
        AutoPtr<Poller190> one = new Poller190();
        ASSERT_EQ(NOERROR, one->Constructor());
        all.push_back(one);
    }
    for (AutoPtr<Thread>& one : all) {
        ASSERT_EQ(NOERROR, one->Start());
    }
    for (AutoPtr<Thread>& one : all) {
        ASSERT_EQ(NOERROR, one->Join(60000));
    }

    EXPECT_EQ(0L, sFailed190.load());
    EXPECT_EQ((Long)B190_GIVERS * B190_EACH, sProduced190.load())
            << "every ask of a giver went through";
    EXPECT_EQ(sProduced190.load(), sTaken190.load())
            << "what the hands handed over is what the takers took";

    Integer size = -1;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    EXPECT_EQ(0, size) << "nothing stands in the queue at the end";
    }
}
