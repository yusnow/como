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
 * What is asked of a deque that waits: CLinkedBlockingDeque, the counterpart
 * of java.util.concurrent.LinkedBlockingDeque.
 *
 * A deque has two ends and every call that takes an element out or puts one in
 * names the end it means, so what is asked here is asked at both ends: that
 * what went in at an end comes out at that end, that what goes in waits for
 * room and what comes out waits for something to be there, and that an
 * interrupt ends a wait and leaves the deque as it was.
 *
 * What java answers in the places where it answers a value instead of a
 * failure was read off a JDK on this machine first; the numbers in the waiting
 * cases are this machine's, not java's.
 */
#include "como.util.concurrent.CLinkedBlockingDeque.h"
#include "como.util.concurrent.IBlockingDeque.h"
#include "como.util.concurrent.IBlockingQueue.h"
#include "como.util.concurrent.ITimeUnit.h"
#include "como.util.concurrent.CTimeUnit.h"
#include "como.util.CArrayList.h"
#include "como.util.IDeque.h"
#include "como.util.ICollection.h"
#include "como.util.IList.h"
#include "como.util.IQueue.h"
#include "como.util.IIterator.h"
#include <como/core/Thread.h>
#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include <comosp.h>
#include <test/gtest.h>

#include <chrono>
#include <map>
#include <mutex>
#include <vector>

using namespace como;
using como::core::CInteger;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::Thread;
using como::core::IThread;
using como::core::E_INTERRUPTED_EXCEPTION;
using como::util::CArrayList;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::ICollection;
using como::util::IDeque;
using como::util::IID_IList;
using como::util::IIterator;
using como::util::IList;
using como::util::IQueue;
using como::util::concurrent::CLinkedBlockingDeque;
using como::util::concurrent::CTimeUnit;
using como::util::concurrent::IBlockingDeque;
using como::util::concurrent::IBlockingQueue;
using como::util::concurrent::IID_IBlockingDeque;
using como::util::concurrent::IID_ITimeUnit;
using como::util::concurrent::ITimeUnit;

static AutoPtr<IBlockingDeque> NewDeque()
{
    AutoPtr<IBlockingDeque> deque;
    CLinkedBlockingDeque::New(IID_IBlockingDeque,
            (IInterface**)&deque);
    return deque;
}

static AutoPtr<IBlockingDeque> NewDeque(
    /* [in] */ Integer capacity)
{
    AutoPtr<IBlockingDeque> deque;
    CLinkedBlockingDeque::New(capacity, IID_IBlockingDeque,
            (IInterface**)&deque);
    return deque;
}

static AutoPtr<ITimeUnit> NewMilliseconds()
{
    AutoPtr<ITimeUnit> unit;
    CTimeUnit::New(ITimeUnit::MILLISECONDS, IID_ITimeUnit,
            (IInterface**)&unit);
    return unit;
}

/** A thing to put in a deque: an Integer in a wrapper class, so that what
 * comes out can be asked what it is. */
static AutoPtr<IInterface> NewIntegerObject(
    /* [in] */ Integer value)
{
    AutoPtr<IInterface> obj;
    CInteger::New(value, IID_IInteger, (IInterface**)&obj);
    return obj;
}

static Integer ValueOf(
    /* [in] */ IInterface* obj)
{
    Integer value = -1;
    if (nullptr != obj) {
        IInteger::Probe(obj)->GetValue(value);
    }
    return value;
}

static Long MillisecondsSince(
    /* [in] */ std::chrono::steady_clock::time_point since)
{
    return (Long)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - since).count();
}

//-------------------------------------------------------------------------

/**
 * What is asked of one the moment it is made: it holds nothing, and every way
 * of asking for what is not there is answered as that and not as a failure.
 */
TEST(LinkedBlockingDequeTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IBlockingDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    AutoPtr<IDeque> asDeque = IDeque::Probe(deque);
    ASSERT_TRUE(nullptr != asDeque.Get());
    AutoPtr<ICollection> asCollection = ICollection::Probe(deque);
    ASSERT_TRUE(nullptr != asCollection.Get());

    Integer size = -1;
    Integer room = -1;
    Boolean empty = false;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, IBlockingQueue::Probe(deque)->RemainingCapacity(room));
    EXPECT_EQ(IInteger::MAX_VALUE, room);
    EXPECT_EQ(NOERROR, asCollection->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // Asking without waiting answers nothing at either end.
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, asDeque->PeekFirst(head));
    EXPECT_TRUE(nullptr == head);
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->PeekLast(head));
    EXPECT_TRUE(nullptr == head);
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->PollFirst(head));
    EXPECT_TRUE(nullptr == head);
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->PollLast(head));
    EXPECT_TRUE(nullptr == head);

    // Asking in a way that has nothing to answer is a failure: what java
    // answers as NoSuchElementException.
    head = nullptr;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, asDeque->GetFirst(head));
    head = nullptr;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, asDeque->GetLast(head));
    head = nullptr;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, asDeque->Pop(head));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, asDeque->RemoveFirst());
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, asDeque->RemoveLast());
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, asDeque->Element(head));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, asCollection->GetIterator(it));
    Boolean next = true;
    EXPECT_EQ(NOERROR, it->HasNext(next));
    EXPECT_FALSE(next);
}

/**
 * Each end is its own end: what went in at the head comes out at the head and
 * what went in at the tail comes out at the tail, and the two walks go
 * opposite ways over the same elements.
 */
TEST(LinkedBlockingDequeTest, EachEndIsItsOwnEnd)
{
    AutoPtr<IBlockingDeque> deque = NewDeque();
    AutoPtr<IDeque> asDeque = IDeque::Probe(deque);
    ASSERT_TRUE(nullptr != asDeque.Get());

    EXPECT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(2)));
    EXPECT_EQ(NOERROR, asDeque->AddFirst(NewIntegerObject(1)));
    EXPECT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(3)));
    EXPECT_EQ(NOERROR, asDeque->AddFirst(NewIntegerObject(0)));

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, asDeque->GetFirst(head));
    EXPECT_EQ(0, ValueOf(head));
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->GetLast(head));
    EXPECT_EQ(3, ValueOf(head));

    // What is not taken out is answered either way round.
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, ICollection::Probe(deque)->GetIterator(it));
    Integer seen[4] = { -1, -1, -1, -1 };
    Integer at = 0;
    Boolean next = false;
    while (NOERROR == it->HasNext(next) && next && at < 4) {
        AutoPtr<IInterface> e;
        ASSERT_EQ(NOERROR, it->Next(e));
        seen[at++] = ValueOf(e);
    }
    EXPECT_EQ(4, at);
    EXPECT_EQ(0, seen[0]);
    EXPECT_EQ(1, seen[1]);
    EXPECT_EQ(2, seen[2]);
    EXPECT_EQ(3, seen[3]);

    AutoPtr<IIterator> back;
    EXPECT_EQ(NOERROR, asDeque->GetDescendingIterator(back));
    at = 0;
    next = false;
    while (NOERROR == back->HasNext(next) && next && at < 4) {
        AutoPtr<IInterface> e;
        ASSERT_EQ(NOERROR, back->Next(e));
        seen[at++] = ValueOf(e);
    }
    EXPECT_EQ(4, at);
    EXPECT_EQ(3, seen[0]);
    EXPECT_EQ(2, seen[1]);
    EXPECT_EQ(1, seen[2]);
    EXPECT_EQ(0, seen[3]);

    // Taking out at the head, then at the tail, then at the head again.
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->Pop(head));
    EXPECT_EQ(0, ValueOf(head));
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->PollLast(head));
    EXPECT_EQ(3, ValueOf(head));
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->PollFirst(head));
    EXPECT_EQ(1, ValueOf(head));
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->RemoveLast(&head));
    EXPECT_EQ(2, ValueOf(head));
}

/**
 * None of these deques holds nothing as an element, so every call that is
 * given nothing refuses it, and a wait that is given no way to count its time
 * is refused as well.
 */
TEST(LinkedBlockingDequeTest, WhatIsRefused)
{
    using como::core::E_NULL_POINTER_EXCEPTION;

    AutoPtr<IBlockingDeque> deque = NewDeque();
    AutoPtr<IDeque> asDeque = IDeque::Probe(deque);
    AutoPtr<IBlockingQueue> asQueue = IBlockingQueue::Probe(deque);
    ASSERT_TRUE(nullptr != asDeque.Get());

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asDeque->AddFirst(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asDeque->AddLast(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asDeque->Push(nullptr));

    Boolean changed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asDeque->Offer(nullptr, &changed));
    changed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asDeque->OfferFirst(nullptr, &changed));
    changed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asDeque->OfferLast(nullptr, &changed));

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->PutFirst(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->PutLast(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asQueue->Put(nullptr));

    AutoPtr<ITimeUnit> unit = NewMilliseconds();
    AutoPtr<IInterface> head;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            deque->OfferFirst(nullptr, 10, unit, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            deque->OfferLast(nullptr, 10, unit, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            asQueue->Offer(nullptr, 10, unit, &changed));

    // How long a wait is has to be counted in some way.
    AutoPtr<IInterface> e = NewIntegerObject(1);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            deque->OfferFirst(e, 10, nullptr, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            deque->OfferLast(e, 10, nullptr, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->PollFirst(10, nullptr, head));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->PollLast(10, nullptr, head));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asQueue->Poll(10, nullptr, head));

    // Nothing went in while all that was being refused.
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(deque)->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Room for none is a deque nothing could ever go into, which is what java
 * refuses at the making of it.
 */
TEST(LinkedBlockingDequeTest, RoomThatIsNotPositiveIsRefused)
{
    AutoPtr<IBlockingDeque> deque = NewDeque(0);
    EXPECT_TRUE(nullptr == deque.Get());

    deque = NewDeque(-1);
    EXPECT_TRUE(nullptr == deque.Get());

    // A deque made with a collection holds what the collection holds, in the
    // order the collection walks it.
    AutoPtr<IInterface> list;
    CArrayList::New(IID_IList, (IInterface**)&list);
    AutoPtr<IList> asList = (IList*)list.Get();
    for (Integer i = 0; i < 3; i++) {
        Boolean changed = false;
        ASSERT_EQ(NOERROR, asList->Add(NewIntegerObject(i), &changed));
    }

    AutoPtr<IBlockingDeque> made;
    CLinkedBlockingDeque::New(ICollection::Probe(list),
            IID_IBlockingDeque, (IInterface**)&made);
    ASSERT_TRUE(nullptr != made.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(made)->GetSize(size));
    EXPECT_EQ(3, size);
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, IDeque::Probe(made)->GetFirst(head));
    EXPECT_EQ(0, ValueOf(head));
    head = nullptr;
    EXPECT_EQ(NOERROR, IDeque::Probe(made)->GetLast(head));
    EXPECT_EQ(2, ValueOf(head));

    // One made with nothing to walk into it is refused.
    AutoPtr<IBlockingDeque> fromNothing;
    CLinkedBlockingDeque::New(nullptr, IID_IBlockingDeque,
            (IInterface**)&fromNothing);
    EXPECT_TRUE(nullptr == fromNothing.Get());
}

/**
 * A deque that holds no more than so many: what goes in when there is room for
 * it, and what is answered when there is not.
 */
TEST(LinkedBlockingDequeTest, WhatIsAnsweredWhenThereIsNoRoom)
{
    using como::core::E_ILLEGAL_STATE_EXCEPTION;

    AutoPtr<IBlockingDeque> deque = NewDeque(2);
    AutoPtr<IDeque> asDeque = IDeque::Probe(deque);
    ASSERT_TRUE(nullptr != asDeque.Get());

    Boolean changed = false;
    EXPECT_EQ(NOERROR, asDeque->OfferFirst(NewIntegerObject(1), &changed));
    EXPECT_TRUE(changed);
    changed = false;
    EXPECT_EQ(NOERROR, asDeque->OfferLast(NewIntegerObject(2), &changed));
    EXPECT_TRUE(changed);

    Integer room = -1;
    EXPECT_EQ(NOERROR, IBlockingQueue::Probe(deque)->RemainingCapacity(room));
    EXPECT_EQ(0, room);

    // Asked once, there and then, and there is no room: answered as not done,
    // which is what java answers as false.
    changed = true;
    EXPECT_EQ(NOERROR, asDeque->OfferFirst(NewIntegerObject(3), &changed));
    EXPECT_FALSE(changed);
    changed = true;
    EXPECT_EQ(NOERROR, asDeque->OfferLast(NewIntegerObject(4), &changed));
    EXPECT_FALSE(changed);
    changed = true;
    EXPECT_EQ(NOERROR, asDeque->Offer(NewIntegerObject(5), &changed));
    EXPECT_FALSE(changed);

    // Asked in a way that has nothing to answer: what java answers as
    // IllegalStateException, "Deque full".
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, asDeque->AddFirst(NewIntegerObject(6)));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, asDeque->AddLast(NewIntegerObject(7)));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, asDeque->Push(NewIntegerObject(8)));
    Boolean added = false;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION,
            ICollection::Probe(deque)->Add(NewIntegerObject(9), &added));

    // What is in there is still what went in.
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(deque)->GetSize(size));
    EXPECT_EQ(2, size);
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, asDeque->GetFirst(head));
    EXPECT_EQ(1, ValueOf(head));
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->GetLast(head));
    EXPECT_EQ(2, ValueOf(head));
}

/**
 * The two things that make a deque one that waits: what goes in waits for room
 * and what comes out waits for something to be there, at either end.
 */
TEST(LinkedBlockingDequeTest, PuttingInWaitsForRoomAndTakingOutWaitsForSomething)
{
    AutoPtr<IBlockingDeque> deque = NewDeque(1);
    ASSERT_TRUE(nullptr != deque.Get());

    static IBlockingDeque* sDeque;
    sDeque = deque;

    // Room for one, and one in it, so that the next one has to wait.
    EXPECT_EQ(NOERROR, deque->PutLast(NewIntegerObject(1)));

    // Puts a second one in where there is room for one: it waits.
    class Putter
        : public Thread
    {
    public:
        ECode Run() override
        {
            return sDeque->PutFirst(NewIntegerObject(10));
        }
    };

    AutoPtr<Putter> putter = new Putter();
    putter->Constructor();
    ASSERT_EQ(NOERROR, putter->Start());

    Thread::Sleep(200, 0);

    // It is still waiting, and what it is waiting for has not gone in: there
    // is room for one and one is in there.
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(deque)->GetSize(size));
    EXPECT_EQ(1, size);

    // Taking that one out is what lets the one that waits go in.
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, deque->TakeFirst(head));
    EXPECT_EQ(1, ValueOf(head));
    ASSERT_EQ(NOERROR, putter->Join(10000));

    // And the one that was waiting is in there now, so that what follows
    // starts from a deque that holds nothing.
    head = nullptr;
    EXPECT_EQ(NOERROR, deque->TakeFirst(head));
    EXPECT_EQ(10, ValueOf(head));
    EXPECT_EQ(NOERROR, ICollection::Probe(deque)->GetSize(size));
    EXPECT_EQ(0, size);

    // Now the other way round: taking out waits for something to be put in.
    static AutoPtr<IInterface> sTaken;
    static Long sWaited;
    sTaken = nullptr;
    sWaited = -1;

    class Taker
        : public Thread
    {
    public:
        ECode Run() override
        {
            std::chrono::steady_clock::time_point before =
                    std::chrono::steady_clock::now();
            ECode ec = sDeque->TakeFirst(sTaken);
            sWaited = MillisecondsSince(before);
            return ec;
        }
    };

    AutoPtr<Taker> taker = new Taker();
    taker->Constructor();
    ASSERT_EQ(NOERROR, taker->Start());

    Thread::Sleep(200, 0);
    EXPECT_EQ(NOERROR, deque->PutLast(NewIntegerObject(11)));
    ASSERT_EQ(NOERROR, taker->Join(10000));

    EXPECT_EQ(11, ValueOf(sTaken));
    EXPECT_GE(sWaited, 150) << "it waited for what this thread put in";
    EXPECT_LT(sWaited, 10000);
}

/**
 * A wait that is told how long it may last gives up when that time is out, and
 * answers what a wait that is not kept has to answer: not done, or nothing.
 */
TEST(LinkedBlockingDequeTest, AWaitThatIsToldHowLongGivesUpWhenTheTimeIsOut)
{
    AutoPtr<ITimeUnit> unit = NewMilliseconds();

    AutoPtr<IBlockingDeque> deque = NewDeque();
    AutoPtr<IInterface> head;
    std::chrono::steady_clock::time_point before =
            std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, deque->PollFirst(150, unit, head));
    Long waited = MillisecondsSince(before);
    EXPECT_TRUE(nullptr == head) << "there was nothing to take out";
    EXPECT_GE(waited, 100) << "it waited as long as it was told to";
    EXPECT_LT(waited, 5000);

    head = nullptr;
    before = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, deque->PollLast(150, unit, head));
    waited = MillisecondsSince(before);
    EXPECT_TRUE(nullptr == head);
    EXPECT_GE(waited, 100);

    // The same at the other end of the wait: there is no room, and none comes.
    AutoPtr<IBlockingDeque> full = NewDeque(1);
    Boolean changed = false;
    EXPECT_EQ(NOERROR, IDeque::Probe(full)->OfferLast(NewIntegerObject(1),
            &changed));
    EXPECT_TRUE(changed);

    changed = true;
    before = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, full->OfferFirst(NewIntegerObject(2), 150, unit,
            &changed));
    waited = MillisecondsSince(before);
    EXPECT_FALSE(changed) << "there was no room for it";
    EXPECT_GE(waited, 100);
    EXPECT_LT(waited, 5000);

    changed = true;
    EXPECT_EQ(NOERROR, full->OfferLast(NewIntegerObject(3), 150, unit,
            &changed));
    EXPECT_FALSE(changed);

    // A time that is not positive is no error and no wait: it is asked once,
    // there and then.
    changed = true;
    before = std::chrono::steady_clock::now();
    EXPECT_EQ(NOERROR, full->OfferFirst(NewIntegerObject(4), 0, unit,
            &changed));
    EXPECT_FALSE(changed);
    EXPECT_LT(MillisecondsSince(before), 100);
}

/**
 * An interrupt ends a wait, at either end, and leaves the deque as it was.
 */
TEST(LinkedBlockingDequeTest, AnInterruptEndsTheWait)
{
    using como::core::E_INTERRUPTED_EXCEPTION;

    AutoPtr<IBlockingDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    static IBlockingDeque* sDeque;
    static ECode sEc;
    static Long sWaited;
    sDeque = deque;
    sEc = NOERROR;
    sWaited = -1;

    static AutoPtr<IInterface> sTaken;
    sTaken = nullptr;

    class Taker
        : public Thread
    {
    public:
        ECode Run() override
        {
            std::chrono::steady_clock::time_point before =
                    std::chrono::steady_clock::now();
            sEc = sDeque->TakeFirst(sTaken);
            sWaited = MillisecondsSince(before);
            return NOERROR;
        }
    };

    AutoPtr<Taker> taker = new Taker();
    taker->Constructor();
    ASSERT_EQ(NOERROR, taker->Start());

    Thread::Sleep(200, 0);
    EXPECT_EQ(NOERROR, taker->Interrupt());
    ASSERT_EQ(NOERROR, taker->Join(10000));

    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, sEc);
    EXPECT_TRUE(nullptr == sTaken) << "it took nothing out";
    EXPECT_GE(sWaited, 150) << "it was waiting when the interrupt came";
    EXPECT_LT(sWaited, 10000);

    // The deque is as it was, and still usable.
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(deque)->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, deque->PutLast(NewIntegerObject(1)));
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, deque->TakeFirst(head));
    EXPECT_EQ(1, ValueOf(head));
}

/**
 * Many threads at both ends at once: everything that went in comes out, once
 * each, and nothing is lost or answered twice.
 */
TEST(LinkedBlockingDequeTest, WhatManyThreadsPutInAtBothEndsComesOutOnceEach)
{
    const Integer THREADS = 4;
    const Integer EACH = 500;

    AutoPtr<IBlockingDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());

    static IBlockingDeque* sDeque;
    static Integer sAt;
    static std::mutex sGuard;
    sDeque = deque;
    sAt = 0;

    class Putter
        : public Thread
    {
    public:
        Putter(
            /* [in] */ Integer first)
            : mFirst(first)
        {}

        ECode Run() override
        {
            Integer mine;
            {
                std::lock_guard<std::mutex> held(sGuard);
                mine = sAt++;
            }
            for (Integer i = 0; i < EACH; i++) {
                Integer value = mine * EACH + i;
                ECode ec = (0 == (i & 1)) ? sDeque->PutFirst(
                        NewIntegerObject(value)) : sDeque->PutLast(
                        NewIntegerObject(value));
                if (FAILED(ec)) {
                    return ec;
                }
            }
            return NOERROR;
        }

    private:
        Integer mFirst;
    };

    std::vector<AutoPtr<Thread>> threads;
    for (Integer t = 0; t < THREADS; t++) {
        AutoPtr<Putter> putter = new Putter(t);
        putter->Constructor();
        ASSERT_EQ(NOERROR, putter->Start());
        threads.push_back((Thread*)putter.Get());
    }
    for (AutoPtr<Thread>& t : threads) {
        ASSERT_EQ(NOERROR, t->Join(60000));
    }

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(deque)->GetSize(size));
    EXPECT_EQ(THREADS * EACH, size);

    // Taking everything out again, at both ends.
    AutoPtr<IDeque> asDeque = IDeque::Probe(deque);
    std::map<Integer, Integer> counted;
    AutoPtr<IInterface> head;
    Integer taken = 0;
    while (true) {
        head = nullptr;
        EXPECT_EQ(NOERROR, (0 == (taken & 1)) ? asDeque->PollFirst(head)
                : asDeque->PollLast(head));
        if (nullptr == head) {
            break;
        }
        counted[ValueOf(head)]++;
        taken++;
    }

    EXPECT_EQ(THREADS * EACH, taken);
    EXPECT_EQ((size_t)(THREADS * EACH), counted.size())
            << "no element was answered twice and none was lost";
    for (auto at = counted.begin(); at != counted.end(); ++at) {
        EXPECT_EQ(1, at->second);
    }

    EXPECT_EQ(NOERROR, ICollection::Probe(deque)->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Taking everything out into another collection: what is there and no more, in
 * the order it would have come out, and no more than was asked for.
 */
TEST(LinkedBlockingDequeTest, TakingEverythingOutIntoAnotherCollection)
{
    using como::core::E_NULL_POINTER_EXCEPTION;

    AutoPtr<IBlockingDeque> deque = NewDeque();
    AutoPtr<IDeque> asDeque = IDeque::Probe(deque);
    AutoPtr<IBlockingQueue> asQueue = IBlockingQueue::Probe(deque);

    EXPECT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(1)));
    EXPECT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(2)));
    EXPECT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(3)));

    AutoPtr<IInterface> list;
    CArrayList::New(IID_IList, (IInterface**)&list);
    AutoPtr<IList> asList = (IList*)list.Get();

    Integer number = -1;
    EXPECT_EQ(NOERROR, asQueue->DrainTo(ICollection::Probe(list), &number));
    EXPECT_EQ(3, number);

    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(deque)->GetSize(size));
    EXPECT_EQ(0, size);

    AutoPtr<IInterface> at;
    EXPECT_EQ(NOERROR, asList->Get(0, at));
    EXPECT_EQ(1, ValueOf(at));
    at = nullptr;
    EXPECT_EQ(NOERROR, asList->Get(2, at));
    EXPECT_EQ(3, ValueOf(at));

    // No more than was asked for, and the rest stays in.
    EXPECT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(4)));
    EXPECT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(5)));
    number = -1;
    EXPECT_EQ(NOERROR, asQueue->DrainTo(ICollection::Probe(list), 1, &number));
    EXPECT_EQ(1, number);
    EXPECT_EQ(NOERROR, ICollection::Probe(deque)->GetSize(size));
    EXPECT_EQ(1, size);

    // It will not take itself out into itself, and there is nothing to take
    // out into nothing.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            asQueue->DrainTo(ICollection::Probe(deque)));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, asQueue->DrainTo(nullptr));
}

/**
 * Taking out one that is equal to a given one, from whichever end is named.
 */
TEST(LinkedBlockingDequeTest, TakingOutOneThatIsEqualToAGivenOne)
{
    AutoPtr<IBlockingDeque> deque = NewDeque();
    AutoPtr<IDeque> asDeque = IDeque::Probe(deque);
    AutoPtr<ICollection> asCollection = ICollection::Probe(deque);

    // The same element twice, so that which of the two is taken out says which
    // end was meant.
    AutoPtr<IInterface> twice = NewIntegerObject(7);
    AutoPtr<IInterface> other = NewIntegerObject(8);
    EXPECT_EQ(NOERROR, asDeque->AddLast(other));
    EXPECT_EQ(NOERROR, asDeque->AddLast(twice));
    EXPECT_EQ(NOERROR, asDeque->AddLast(twice));

    Boolean contains = false;
    EXPECT_EQ(NOERROR, asCollection->Contains(other, contains));
    EXPECT_TRUE(contains);
    contains = false;
    EXPECT_EQ(NOERROR, asCollection->Contains(NewIntegerObject(99), contains));
    EXPECT_FALSE(contains);

    Boolean changed = false;
    EXPECT_EQ(NOERROR, asDeque->RemoveFirstOccurrence(twice, &changed));
    EXPECT_TRUE(changed);

    // One of the two is gone: what is left is the other one and one seven.
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(2, size);
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, asDeque->RemoveLast(&head));
    EXPECT_EQ(7, ValueOf(head));
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->RemoveFirst(&head));
    EXPECT_EQ(8, ValueOf(head));

    // Taking out one that is not there is answered as not done, and is not a
    // failure.
    changed = true;
    EXPECT_EQ(NOERROR, asDeque->RemoveFirstOccurrence(other, &changed));
    EXPECT_FALSE(changed);
    changed = true;
    EXPECT_EQ(NOERROR, asDeque->RemoveLastOccurrence(other, &changed));
    EXPECT_FALSE(changed);
    changed = true;
    EXPECT_EQ(NOERROR, asCollection->Remove(other, &changed));
    EXPECT_FALSE(changed);

    // Removing one that is there, the way a collection is asked to.
    EXPECT_EQ(NOERROR, asDeque->AddLast(other));
    changed = false;
    EXPECT_EQ(NOERROR, asCollection->Remove(other, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * What a walk over the deque sees: what was in it when it was asked for, and
 * nothing of what went in or came out afterwards.
 */
TEST(LinkedBlockingDequeTest, WhatAWalkOverItSees)
{
    using como::E_UNSUPPORTED_OPERATION_EXCEPTION;

    AutoPtr<IBlockingDeque> deque = NewDeque();
    AutoPtr<IDeque> asDeque = IDeque::Probe(deque);
    AutoPtr<ICollection> asCollection = ICollection::Probe(deque);

    EXPECT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(1)));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, asCollection->GetIterator(it));

    // What goes in after the walk was asked for is none of its business.
    EXPECT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(2)));

    Boolean next = false;
    EXPECT_EQ(NOERROR, it->HasNext(next));
    EXPECT_TRUE(next);
    AutoPtr<IInterface> e;
    EXPECT_EQ(NOERROR, it->Next(e));
    EXPECT_EQ(1, ValueOf(e));

    next = true;
    EXPECT_EQ(NOERROR, it->HasNext(next));
    EXPECT_FALSE(next);

    e = nullptr;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(e));

    /**
     * Taking something out by way of the walk takes it out of the deque: java's
     * walk over one of these is weakly consistent, but remove() is not one of
     * the things it refuses. What the walk handed out last is what goes (B325).
     */
    EXPECT_EQ(NOERROR, it->Remove());
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove())
            << "nothing was handed out since the one that went";

    // The one that was taken out is gone, and the one that went in afterwards
    // is still there.
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size);
}


//--------------------------------------------------------------------------
// What java.util.concurrent.LinkedBlockingDeque answers to one thread that
// asks everything there is to ask, and the same questions asked of this deque.
//
//   n   make one that holds as much as it likes      n:K  make one that holds K
//
//   a:V Add(V)     af:V AddFirst(V)    al:V AddLast(V)
//   o:V Offer(V)   of:V OfferFirst(V)  ol:V OfferLast(V)
//   ot:V:MS Offer(V, MS)               pu:V Push(V)   putl:V PutLast(V)
//   p   Poll()     pf  PollFirst()     pl  PollLast()
//   pt:MS Poll(MS) pft:MS PollFirst(MS) plt:MS PollLast(MS)
//   k   Peek()     kf  PeekFirst()     kl  PeekLast()
//   e   Element()  gf  GetFirst()      gl  GetLast()
//   rm  Remove()   rf  RemoveFirst()   rl  RemoveLast()   po Pop()
//   r:V Remove(V)  rfo:V RemoveFirstOccurrence(V)  rlo:V RemoveLastOccurrence(V)
//   t   Take()     tf  TakeFirst()     tl  TakeLast()
//   sz  GetSize()  rc  RemainingCapacity()          ie  IsEmpty()
//   c:V Contains(V)   ta  ToArray()    it  GetIterator()   di  descending one
//   dt  DrainTo(a new list)            dtm:N  DrainTo(a new list, N)
//   i   interrupt the asking thread    ic  is the interrupt still there
//
// V is a whole number, or z for nothing at all: this deque takes no nulls, and
// that is asked often enough to be worth a letter of its own. What is answered:
// the thing that came out is written down; ~ is what "there was nothing" looks
// like; true and false are themselves; - is what a call answers that gives
// nothing back; and !Name is what a refusal is called in java.
//--------------------------------------------------------------------------

/** The name java would have called it, so that the two tables read alike. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("NoSuchElementException");
    }
    if (ec == como::core::E_ILLEGAL_STATE_EXCEPTION) {
        return String("IllegalStateException");
    }
    if (ec == como::core::E_INTERRUPTED_EXCEPTION) {
        return String("InterruptedException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    return String::Format("%d", ec);
}

static void AppendWhatCameOfIt(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    if (FAILED(ec)) {
        out += String("!") + NameOfWhatWentWrong(ec);
    }
    else {
        out += String("-");
    }
    out += String(",");
}

static void AppendWhatCameOfIt(
    /* [in] */ String& out,
    /* [in] */ Boolean b)
{
    out += (b ? String("true,") : String("false,"));
}

static void AppendHowMany(
    /* [in] */ String& out,
    /* [in] */ Integer n)
{
    out += String::Format("%d", n) + String(",");
}

/** What came out of the deque: the number it holds, or ~ for nothing at all. */
static void AppendWhatCameOut(
    /* [in] */ String& out,
    /* [in] */ IInterface* got)
{
    if (nullptr == got) {
        out += String("~,");
    }
    else {
        AppendHowMany(out, ValueOf(got));
    }
}

/** The number written after the last colon of a step, or of the first one. */
static Integer NumberIn(
    /* [in] */ const String& step)
{
    String tail = step.Substring(step.LastIndexOf(":") + 1, step.GetLength());
    return atoi(tail.string());
}

/** The thing a step such as af:3 or af:z names. */
static AutoPtr<IInterface> ThingIn(
    /* [in] */ const String& step)
{
    String tail = step.Substring(step.LastIndexOf(":") + 1, step.GetLength());
    if (tail.Equals("z")) {
        return AutoPtr<IInterface>(nullptr);
    }
    return NewIntegerObject(atoi(tail.string()));
}

/** What a walk over the whole deque sees, in the order it is walked. */
static void AppendTheWholeOfIt(
    /* [in] */ String& out,
    /* [in] */ IIterator* it)
{
    String said;
    Boolean next = false;
    while (SUCCEEDED(it->HasNext(next)) && next) {
        AutoPtr<IInterface> e;
        if (FAILED(it->Next(e))) {
            break;
        }
        if (said.GetLength() > 0) {
            said += String(" ");
        }
        said += String::Format("%d", ValueOf(e));
    }
    out += (0 == said.GetLength()) ? String("~,") : said + String(",");
}

/** Asks the deque everything the row asks, and answers the way java did. */
static String AskOfADeque(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<IBlockingDeque> deque;
    AutoPtr<IDeque> asDeque;
    AutoPtr<IBlockingQueue> asQueue;
    AutoPtr<ICollection> asCollection;
    AutoPtr<ITimeUnit> millis;

    String all(row);
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        if (step.Equals("n") || step.StartsWith("n:")) {
            deque = nullptr;
            asDeque = nullptr;
            asQueue = nullptr;
            asCollection = nullptr;
            millis = nullptr;
            // Room for none, or for less than none, is refused: that is what
            // java answers IllegalArgumentException over here.
            ECode ec = step.Equals("n")
                    ? CLinkedBlockingDeque::New(IID_IBlockingDeque,
                            (IInterface**)&deque)
                    : CLinkedBlockingDeque::New(NumberIn(step),
                            IID_IBlockingDeque, (IInterface**)&deque);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
                continue;
            }
            asDeque = IDeque::Probe(deque);
            asQueue = IBlockingQueue::Probe(deque);
            asCollection = ICollection::Probe(deque);
            out += String("-,");
            continue;
        }

        // Nothing was made, so there is nothing to ask: java answers
        // NullPointerException over that too.
        if (nullptr == deque.Get()) {
            AppendWhatCameOfIt(out, como::core::E_NULL_POINTER_EXCEPTION);
            continue;
        }

        if (nullptr == millis) {
            millis = NewMilliseconds();
        }

        if (step.Equals("sz")) {
            Integer size = -1;
            ECode ec = asDeque->GetSize(size);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, size);
            }
        }
        else if (step.Equals("rc")) {
            Integer room = -1;
            ECode ec = asQueue->RemainingCapacity(room);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, room);
            }
        }
        else if (step.Equals("ie")) {
            Boolean empty = false;
            ECode ec = asCollection->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, empty);
            }
        }
        else if (step.StartsWith("c:")) {
            Boolean there = false;
            ECode ec = asDeque->Contains(ThingIn(step), there);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, there);
            }
        }

        // Putting in
        else if (step.StartsWith("a:") || step.StartsWith("af:")
                || step.StartsWith("al:") || step.StartsWith("pu:")) {
            AutoPtr<IInterface> thing = ThingIn(step);
            ECode ec = NOERROR;
            if (step.StartsWith("af:")) {
                ec = asDeque->AddFirst(thing);
            }
            else if (step.StartsWith("al:")) {
                ec = asDeque->AddLast(thing);
            }
            else if (step.StartsWith("pu:")) {
                ec = asDeque->Push(thing);
            }
            else {
                ec = asDeque->Add(thing);
            }
            AppendWhatCameOfIt(out, ec);
        }
        else if (step.StartsWith("putl:")) {
            AppendWhatCameOfIt(out, deque->PutLast(ThingIn(step)));
        }
        else if (step.StartsWith("o:") || step.StartsWith("of:")
                || step.StartsWith("ol:") || step.StartsWith("ot:")) {
            AutoPtr<IInterface> thing = ThingIn(step);
            Boolean taken = false;
            ECode ec = NOERROR;
            if (step.StartsWith("of:")) {
                ec = asDeque->OfferFirst(thing, &taken);
            }
            else if (step.StartsWith("ol:")) {
                ec = asDeque->OfferLast(thing, &taken);
            }
            else if (step.StartsWith("ot:")) {
                // The step carries two numbers: the thing it is given, and how
                // long it may wait. Only the last is the time.
                Integer at = step.IndexOf(":", 3);
                thing = NewIntegerObject(
                        atoi(step.Substring(3, at).string()));
                Long ms = (Long)atoll(
                        step.Substring(at + 1, step.GetLength()).string());
                ec = asQueue->Offer(thing, ms, millis, &taken);
            }
            else {
                ec = asDeque->Offer(thing, &taken);
            }
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, taken);
            }
        }

        // Taking out without waiting
        else if (step.Equals("p") || step.Equals("pf") || step.Equals("pl")) {
            AutoPtr<IInterface> got;
            ECode ec = NOERROR;
            if (step.Equals("pf")) {
                ec = asDeque->PollFirst(got);
            }
            else if (step.Equals("pl")) {
                ec = asDeque->PollLast(got);
            }
            else {
                ec = asDeque->Poll(got);
            }
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.StartsWith("pt:") || step.StartsWith("pft:")
                || step.StartsWith("plt:")) {
            AutoPtr<IInterface> got;
            ECode ec = NOERROR;
            if (step.StartsWith("pft:")) {
                ec = deque->PollFirst(NumberIn(step), millis, got);
            }
            else if (step.StartsWith("plt:")) {
                ec = deque->PollLast(NumberIn(step), millis, got);
            }
            else {
                ec = asQueue->Poll(NumberIn(step), millis, got);
            }
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.Equals("rm") || step.Equals("rf") || step.Equals("rl")
                || step.Equals("po")) {
            AutoPtr<IInterface> got;
            ECode ec = NOERROR;
            if (step.Equals("rf")) {
                ec = asDeque->RemoveFirst(&got);
            }
            else if (step.Equals("rl")) {
                ec = asDeque->RemoveLast(&got);
            }
            else if (step.Equals("po")) {
                ec = asDeque->Pop(got);
            }
            else {
                ec = asDeque->Remove(&got);
            }
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.StartsWith("r:") || step.StartsWith("rfo:")
                || step.StartsWith("rlo:")) {
            AutoPtr<IInterface> thing = ThingIn(step);
            Boolean gone = false;
            ECode ec = NOERROR;
            if (step.StartsWith("rfo:")) {
                ec = asDeque->RemoveFirstOccurrence(thing, &gone);
            }
            else if (step.StartsWith("rlo:")) {
                ec = asDeque->RemoveLastOccurrence(thing, &gone);
            }
            else {
                ec = asCollection->Remove(thing, &gone);
            }
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, gone);
            }
        }

        // Taking out, waiting for something to be there
        else if (step.Equals("t") || step.Equals("tf") || step.Equals("tl")) {
            AutoPtr<IInterface> got;
            ECode ec = NOERROR;
            if (step.Equals("tf")) {
                ec = deque->TakeFirst(got);
            }
            else if (step.Equals("tl")) {
                ec = deque->TakeLast(got);
            }
            else {
                ec = asQueue->Take(got);
            }
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }

        // Looking at it without taking anything out
        else if (step.Equals("k") || step.Equals("kf") || step.Equals("kl")
                || step.Equals("e") || step.Equals("gf") || step.Equals("gl")) {
            AutoPtr<IInterface> got;
            ECode ec = NOERROR;
            if (step.Equals("kf")) {
                ec = asDeque->PeekFirst(got);
            }
            else if (step.Equals("kl")) {
                ec = asDeque->PeekLast(got);
            }
            else if (step.Equals("e")) {
                ec = asDeque->Element(got);
            }
            else if (step.Equals("gf")) {
                ec = asDeque->GetFirst(got);
            }
            else if (step.Equals("gl")) {
                ec = asDeque->GetLast(got);
            }
            else {
                ec = asDeque->Peek(got);
            }
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }

        // The whole of it, and a walk over it
        else if (step.Equals("ta")) {
            // The array is made by the deque and handed over: it is [out, callee].
            Array<IInterface*>* held = nullptr;
            ECode ec = asCollection->ToArray(&held);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                Array<IInterface*> all;
                if (nullptr != held) {
                    all = *held;
                    delete held;
                }
                String said;
                for (Integer i = 0; i < all.GetLength(); i++) {
                    if (said.GetLength() > 0) {
                        said += String(" ");
                    }
                    said += String::Format("%d", ValueOf(all[i]));
                }
                out += (0 == said.GetLength()) ? String("~,") : said + String(",");
            }
        }
        else if (step.Equals("it") || step.Equals("di")) {
            AutoPtr<IIterator> walk;
            ECode ec = step.Equals("it") ? asCollection->GetIterator(walk)
                    : asDeque->GetDescendingIterator(walk);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendTheWholeOfIt(out, walk);
            }
        }
        else if (step.Equals("dt") || step.StartsWith("dtm:")) {
            AutoPtr<IInterface> sink;
            CArrayList::New(IID_IList, (IInterface**)&sink);
            AutoPtr<ICollection> into = ICollection::Probe(sink);
            Integer moved = -1;
            ECode ec = step.Equals("dt") ? asQueue->DrainTo(into, &moved)
                    : asQueue->DrainTo(into, NumberIn(step), &moved);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, moved);
            }
        }

        else if (step.Equals("i")) {
            AutoPtr<como::core::IThread> self;
            ECode ec = Thread::GetCurrentThread(&self);
            if (SUCCEEDED(ec) && (nullptr != self)) {
                ec = self->Interrupt();
            }
            AppendWhatCameOfIt(out, ec);
        }
        else if (step.Equals("ic")) {
            AppendWhatCameOfIt(out, Thread::Interrupted());
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnsweredOfADeque
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnsweredOfADeque JAVA_ANSWERED_OF_A_DEQUE[] = {
    { "n;sz;rc;ie", "-,0,2147483647,true," },
    { "n;p;pf;pl;k;kf;kl;sz", "-,~,~,~,~,~,~,0," },
    { "n;e;gf;gl;rm;rf;rl;po", "-,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException,!NoSuchElementException," },
    { "n;af:1;al:2;t;tf;sz", "-,-,-,1,2,0," },
    { "n;c:1;ta;it;di", "-,false,~,~,~," },
    { "n:2;sz;rc;ie", "-,0,2,true," },
    { "n:0;sz;rc", "!IllegalArgumentException,!NullPointerException,!NullPointerException," },
    { "n:-1;sz", "!IllegalArgumentException,!NullPointerException," },
    { "n;af:1;sz;kf;kl;ta", "-,-,1,1,1,1," },
    { "n;al:1;sz;kf;kl;ta", "-,-,1,1,1,1," },
    { "n;a:1;sz;ta", "-,-,1,1," },
    { "n;o:1;sz;ta", "-,true,1,1," },
    { "n;of:1;of:2;sz;ta;p;ta", "-,true,true,2,2 1,2,1," },
    { "n;ol:1;ol:2;sz;ta;p;ta", "-,true,true,2,1 2,1,2," },
    { "n;pu:1;pu:2;sz;ta;po;ta", "-,-,-,2,2 1,2,1," },
    { "n;af:1;al:2;af:3;ta;pl;ta;pf;ta;sz", "-,-,-,-,3 1 2,2,3 1,3,1,1," },
    { "n;af:1;al:2;it;di", "-,-,-,1 2,2 1," },
    { "n;af:1;al:2;gf;gl;sz;rf;ta;rl;ta;sz", "-,-,-,1,2,2,1,2,2,~,0," },
    { "n;o:z", "-,!NullPointerException," },
    { "n;a:z", "-,!NullPointerException," },
    { "n;af:z", "-,!NullPointerException," },
    { "n;of:z", "-,!NullPointerException," },
    { "n;pu:z", "-,!NullPointerException," },
    { "n;r:z", "-,false," },
    { "n;c:z", "-,false," },
    { "n;rfo:z;rlo:z", "-,false,false," },
    { "n;af:1;al:2;al:1;r:1;ta;sz", "-,-,-,-,true,2 1,2," },
    { "n;af:1;al:2;al:1;r:3;ta", "-,-,-,-,false,1 2 1," },
    { "n;af:1;al:2;al:1;rfo:1;ta;sz", "-,-,-,-,true,2 1,2," },
    { "n;af:1;al:2;al:1;rlo:1;ta;sz", "-,-,-,-,true,1 2,2," },
    { "n;af:1;af:2;af:1;rfo:1;rlo:1;ta", "-,-,-,-,true,true,2," },
    { "n;r:1", "-,false," },
    { "n;rfo:1;rlo:1", "-,false,false," },
    { "n:2;af:1;al:2;sz;rc;ie", "-,-,-,2,0,false," },
    { "n:2;af:1;al:2;af:3", "-,-,-,!IllegalStateException," },
    { "n:2;af:1;al:2;al:3", "-,-,-,!IllegalStateException," },
    { "n:2;af:1;al:2;a:3", "-,-,-,!IllegalStateException," },
    { "n:2;af:1;al:2;of:3;ol:3;o:3;sz;ta", "-,-,-,false,false,false,2,1 2," },
    { "n:2;af:1;al:2;pu:3", "-,-,-,!IllegalStateException," },
    { "n:2;af:1;al:2;ot:3:0;sz", "-,-,-,false,2," },
    { "n:2;af:1;al:2;ot:3:10;sz;ta", "-,-,-,false,2,1 2," },
    { "n:2;af:1;al:2;pl;sz;rc;o:3;ta", "-,-,-,2,1,1,true,1 3," },
    { "n:1;a:1;sz;rc;a:2", "-,-,1,0,!IllegalStateException," },
    { "n:1;o:1;o:2;sz;ta", "-,true,false,1,1," },
    { "n:2;putl:1;putl:2;sz;ta", "-,-,-,2,1 2," },
    { "n;pt:0;sz", "-,~,0," },
    { "n;pt:10;sz", "-,~,0," },
    { "n;pft:10;plt:10", "-,~,~," },
    { "n;af:1;pt:10;sz", "-,-,1,0," },
    { "n;af:1;pft:0;plt:0;ta", "-,-,1,~,~," },
    { "n;ot:1:0;sz;ta", "-,true,1,1," },
    { "n:1;af:1;ot:2:10;sz;ta", "-,-,false,1,1," },
    { "n;pt:-5;sz", "-,~,0," },
    { "n;ot:1:-5;sz", "-,true,1," },
    { "n;dt;sz", "-,0,0," },
    { "n;af:1;al:2;al:3;dt;sz;ie;ta", "-,-,-,-,3,0,true,~," },
    { "n;af:1;al:2;al:3;dtm:2;sz;ta", "-,-,-,-,2,1,3," },
    { "n;af:1;al:2;al:3;dtm:0;sz;ta", "-,-,-,-,0,3,1 2 3," },
    { "n;af:1;al:2;al:3;dtm:-1;sz;ta", "-,-,-,-,0,3,1 2 3," },
    { "n;af:1;al:2;al:3;dtm:9;sz;ie", "-,-,-,-,3,0,true," },
    { "n;i;t;ic", "-,-,!InterruptedException,false," },
    { "n;i;tf;ic", "-,-,!InterruptedException,false," },
    { "n;i;tl;ic", "-,-,!InterruptedException,false," },
    { "n;i;p;k;sz;ic", "-,-,~,~,0,true," },
    { "n;i;pf;pl;ic", "-,-,~,~,true," },
    { "n;i;pt:10;ic", "-,-,!InterruptedException,false," },
    { "n;i;a:1;o:1;sz;ic", "-,-,-,true,2,true," },
    { "n;i;af:1;sz;rm;ic", "-,-,-,1,1,true," },
    { "n:1;i;a:1;putl:2;ic;sz;ta", "-,-,-,!InterruptedException,false,1,1," },
    { "n:1;af:1;i;ot:2:10;ic;sz", "-,-,-,!InterruptedException,false,1," },
    { "n;i;e;gf;ic", "-,-,!NoSuchElementException,!NoSuchElementException,true," },
    { "n;af:1;i;rm;ic;ta", "-,-,-,1,true,~," },
    { "n;i;dt;sz;ic", "-,-,0,0,true," },
    { "n;af:1;af:2;al:3;ta;kf;kl;pf;pl;sz", "-,-,-,-,2 1 3,2,3,2,3,1," },
    { "n;af:1;al:2;af:3;al:4;ta", "-,-,-,-,-,3 1 2 4," },
    { "n;af:1;al:2;af:3;al:4;it;di", "-,-,-,-,-,3 1 2 4,4 2 1 3," },
    { "n;af:1;al:2;af:3;al:4;pl;pl;pf;pf;sz;ie", "-,-,-,-,-,4,2,3,1,0,true," },
    { "n;af:1;al:2;af:3;al:4;c:1;c:2;c:3;c:4;c:5", "-,-,-,-,-,true,true,true,true,false," },
    { "n;af:1;al:2;af:3;al:4;rfo:3;rlo:2;ta;sz", "-,-,-,-,-,true,true,1 4,2," },
    { "n;af:1;al:2;af:3;al:4;dt;sz;ie", "-,-,-,-,-,4,0,true," },
    { "n;af:1;al:2;af:3;al:4;rm;ta;po;ta;sz", "-,-,-,-,-,3,1 2 4,1,2 4,2," },
};

/**
 * Every row of the table above, asked of this deque in the order java was asked.
 * The table was printed by a java program that put the very same questions to
 * java.util.concurrent.LinkedBlockingDeque itself, so a row that disagrees is a
 * place where this deque and that one part company.
 */
TEST(LinkedBlockingDequeTest, WhatJavaAnswersToEachOfTheseQuestions)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_DEQUE) /
            sizeof(JAVA_ANSWERED_OF_A_DEQUE[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfADeque(JAVA_ANSWERED_OF_A_DEQUE[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_DEQUE[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_DEQUE[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED_OF_A_DEQUE[i].answers;
    }
}


/**
 * A walk over it is not broken by what other threads do meanwhile: java's
 * LinkedBlockingDeque answers that its iterator is weakly consistent, and never
 * answers ConcurrentModificationException.
 */
TEST(LinkedBlockingDequeTest, AWalkOverItWhileOthersPutInAndTakeOutIsNotBroken)
{
    static IDeque* sDeque = nullptr;
    static Boolean sStop = false;

    class Churner
        : public Thread
    {
    public:
        Churner(
            /* [in] */ Boolean atTheHead)
            : mAtTheHead(atTheHead)
        {}

        ECode Run() override
        {
            Integer i = 0;
            while (!sStop) {
                ECode ec = mAtTheHead ? sDeque->AddFirst(NewIntegerObject(i))
                        : sDeque->AddLast(NewIntegerObject(i));
                if (FAILED(ec)) {
                    return ec;
                }
                AutoPtr<IInterface> gone;
                ec = sDeque->PollLast(gone);
                if (FAILED(ec)) {
                    return ec;
                }
                i++;
                Thread::Sleep(1, 0);
            }
            return NOERROR;
        }

    private:
        Boolean mAtTheHead;
    };

    AutoPtr<IBlockingDeque> deque = NewDeque();
    ASSERT_TRUE(nullptr != deque.Get());
    sDeque = IDeque::Probe(deque);
    ASSERT_TRUE(nullptr != sDeque);
    sStop = false;

    // Something to walk over before the others begin.
    for (Integer i = 0; i < 20; i++) {
        ASSERT_EQ(NOERROR, sDeque->AddLast(NewIntegerObject(i)));
    }

    std::vector<AutoPtr<Thread>> threads;
    for (Integer t = 0; t < 2; t++) {
        AutoPtr<Churner> churner = new Churner(0 == t);
        churner->Constructor();
        ASSERT_EQ(NOERROR, churner->Start());
        threads.push_back(churner);
    }

    // Walk it over and over while the two of them put in and take out.
    Integer walks = 0;
    Integer seen = 0;
    std::chrono::steady_clock::time_point began =
            std::chrono::steady_clock::now();
    while (MillisecondsSince(began) < 300) {
        AutoPtr<IIterator> walk;
        ECode ec = ICollection::Probe(deque)->GetIterator(walk);
        ASSERT_EQ(NOERROR, ec) << "a walk was refused";
        ASSERT_TRUE(nullptr != walk.Get());

        Boolean next = false;
        while (SUCCEEDED(walk->HasNext(next)) && next) {
            AutoPtr<IInterface> e;
            ec = walk->Next(e);
            ASSERT_EQ(NOERROR, ec) << "a walk was broken off";
            // Whatever comes out of a walk is one of the things that were put
            // in: a whole number between nothing and what the churners count to.
            EXPECT_LE(0, ValueOf(e));
            seen++;
        }
        walks++;
    }
    sStop = true;
    for (Integer t = 0; t < (Integer)threads.size(); t++) {
        ASSERT_EQ(NOERROR, threads[t]->Join(10000));
    }

    EXPECT_LT(0, walks);
    EXPECT_LT(0, seen) << "nothing was walked over at all";

    // It is still a deque when they are done with it.
    EXPECT_EQ(NOERROR, sDeque->AddLast(NewIntegerObject(1000)));
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, sDeque->GetLast(head));
    EXPECT_EQ(1000, ValueOf(head));
}

/**
 * A thread that waits for room keeps nobody out: every question is still
 * answered while it waits, and it is given the room the moment there is some.
 */
/**
 * An interrupt that came before the call: java's offer and poll that are given
 * a time take the lock interruptibly, so the interrupt is answered even when
 * there was nothing to wait for. put and take do not - java takes that lock
 * plainly - so a take that finds an element answers it with the flag still set.
 *
 * Asked of java.util.concurrent.LinkedBlockingDeque (linux x64, OpenJDK 17):
 * take on a deque holding an element answers 7 and leaves the flag set;
 * poll(100 ms) answers InterruptedException and clears it; put with room
 * answers and leaves the flag set; offer(1, 100 ms) with room answers
 * InterruptedException; offer(1) answers true and leaves the flag set.
 */
TEST(LinkedBlockingDequeTest, WhatAnInterruptThatCameBeforeTheCallAnswers)
{
    AutoPtr<ITimeUnit> millis = NewMilliseconds();
    AutoPtr<IThread> me;
    ASSERT_EQ(NOERROR, Thread::GetCurrentThread(&me));
    ASSERT_TRUE(nullptr != me.Get());
    AutoPtr<IBlockingDeque> deque = NewDeque(4);
    AutoPtr<IDeque> asDeque = IDeque::Probe(deque);
    AutoPtr<IBlockingQueue> asQueue = IBlockingQueue::Probe(deque);
    AutoPtr<ICollection> asCollection = ICollection::Probe(deque);

    // take, with an element there: answered, and the interrupt is not used up.
    ASSERT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(7)));
    ASSERT_EQ(NOERROR, me->Interrupt());
    AutoPtr<IInterface> taken;
    EXPECT_EQ(NOERROR, asQueue->Take(taken));
    EXPECT_EQ(7, ValueOf(taken));
    EXPECT_TRUE(Thread::Interrupted()) << "java leaves the flag set when it did"
            << " not have to wait";

    // poll with a time, with an element there: still refused.
    ASSERT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(8)));
    ASSERT_EQ(NOERROR, me->Interrupt());
    AutoPtr<IInterface> polled;
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, asQueue->Poll(100, millis, polled))
            << "java takes the lock interruptibly here, element or no element";
    EXPECT_FALSE(Thread::Interrupted()) << "and the interrupt is used up by it";
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size) << "nothing was taken out";

    // offer with a time, with room: still refused.
    ASSERT_EQ(NOERROR, me->Interrupt());
    Boolean changed = true;
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, asQueue->Offer(NewIntegerObject(9), 100, millis, &changed));
    EXPECT_FALSE(Thread::Interrupted());
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(1, size) << "nothing was put in";

    // offer with a time of nothing: refused all the same (java asks the lock
    // before it looks at the time).
    ASSERT_EQ(NOERROR, me->Interrupt());
    changed = true;
    EXPECT_EQ(E_INTERRUPTED_EXCEPTION, asQueue->Offer(NewIntegerObject(9), 0, millis, &changed));
    EXPECT_FALSE(Thread::Interrupted());

    // put with room: answered, and the interrupt is not used up.
    ASSERT_EQ(NOERROR, me->Interrupt());
    EXPECT_EQ(NOERROR, asQueue->Put(NewIntegerObject(10)));
    EXPECT_TRUE(Thread::Interrupted()) << "put does not look at the interrupt"
            << " when it does not have to wait";

    // the ones that are asked and answered there and then do not look either.
    ASSERT_EQ(NOERROR, me->Interrupt());
    changed = false;
    EXPECT_EQ(NOERROR, asDeque->Offer(NewIntegerObject(11), &changed));
    EXPECT_TRUE(changed);
    EXPECT_TRUE(Thread::Interrupted());
    (void)Thread::Interrupted();
}

TEST(LinkedBlockingDequeTest, WhatIsAskedOfOneWhileAThreadWaitsForRoom)
{
    static IBlockingDeque* sDeque = nullptr;
    static Boolean sGotIn = false;

    class Waiter
        : public Thread
    {
    public:
        ECode Run() override
        {
            sDeque->PutLast(NewIntegerObject(99));
            sGotIn = true;
            return NOERROR;
        }
    };

    AutoPtr<IBlockingDeque> deque = NewDeque(2);
    ASSERT_TRUE(nullptr != deque.Get());
    AutoPtr<IDeque> asDeque = IDeque::Probe(deque);
    AutoPtr<IBlockingQueue> asQueue = IBlockingQueue::Probe(deque);
    ASSERT_TRUE(nullptr != asDeque.Get());
    ASSERT_TRUE(nullptr != asQueue.Get());
    sDeque = deque;
    sGotIn = false;

    ASSERT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(1)));
    ASSERT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(2)));

    AutoPtr<Waiter> waiter = new Waiter();
    waiter->Constructor();
    ASSERT_EQ(NOERROR, waiter->Start());

    Thread::Sleep(200, 0);
    EXPECT_FALSE(sGotIn) << "there was no room, so it cannot have got in yet";

    // Every question is answered while it waits, and none of them waits.
    Integer size = -1;
    EXPECT_EQ(NOERROR, asDeque->GetSize(size));
    EXPECT_EQ(2, size);
    Integer room = -1;
    EXPECT_EQ(NOERROR, asQueue->RemainingCapacity(room));
    EXPECT_EQ(0, room);
    Boolean there = false;
    EXPECT_EQ(NOERROR, asDeque->Contains(NewIntegerObject(1), there));
    EXPECT_TRUE(there);
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, asDeque->PeekFirst(head));
    EXPECT_EQ(1, ValueOf(head));
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->PeekLast(head));
    EXPECT_EQ(2, ValueOf(head));
    Array<IInterface*>* held = nullptr;
    EXPECT_EQ(NOERROR, ICollection::Probe(deque)->ToArray(&held));
    Integer inTheArray = 0;
    if (nullptr != held) {
        inTheArray = held->GetLength();
        delete held;
    }
    EXPECT_EQ(2, inTheArray);

    // Offering with a time while it waits is answered as no: it does not jump
    // ahead of the thread that has been waiting longer.
    Boolean taken = true;
    EXPECT_EQ(NOERROR, asQueue->Offer(NewIntegerObject(3), 10, NewMilliseconds(),
            &taken));
    EXPECT_FALSE(taken);

    // Room is made, and the thread that waited is given it.
    head = nullptr;
    EXPECT_EQ(NOERROR, asQueue->Take(head));
    EXPECT_EQ(1, ValueOf(head));
    for (Integer i = 0; i < 500 && !sGotIn; i++) {
        Thread::Sleep(10, 0);
    }
    EXPECT_TRUE(sGotIn) << "the thread that waited was never given the room";
    ASSERT_EQ(NOERROR, waiter->Join(10000));

    // What it put in is there, at the tail.
    EXPECT_EQ(NOERROR, asDeque->GetSize(size));
    EXPECT_EQ(2, size);
    head = nullptr;
    EXPECT_EQ(NOERROR, asDeque->GetLast(head));
    EXPECT_EQ(99, ValueOf(head));
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

//---- what java answers about taking something out by way of the walk ------
//
// java.util.concurrent.LinkedBlockingDeque: a walk over [1, 2, 3] that hands out
// 1 and then removes takes 1 out (the deque becomes [2, 3]); asking remove()
// before anything was handed out is IllegalStateException.
TEST(LinkedBlockingDequeTest, WhatJavaAnswersAboutTakingSomethingOutByTheWalk)
{
    AutoPtr<IBlockingDeque> deque = NewDeque();
    AutoPtr<IDeque> asDeque = IDeque::Probe(deque);
    AutoPtr<ICollection> asCollection = ICollection::Probe(deque);
    ASSERT_TRUE(asDeque != nullptr);
    ASSERT_TRUE(asCollection != nullptr);

    for (Integer i = 1;  i <= 3;  i++) {
        EXPECT_EQ(NOERROR, asDeque->AddLast(NewIntegerObject(i)));
    }

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, asCollection->GetIterator(it));
    ASSERT_TRUE(it != nullptr);

    // Nothing has been handed out yet: java answers IllegalStateException.
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove())
            << "remove before next";

    AutoPtr<IInterface> e;
    ASSERT_EQ(NOERROR, it->Next(e));
    EXPECT_EQ(1, ValueOf(e));
    EXPECT_EQ(NOERROR, it->Remove());

    Integer size = -1;
    ASSERT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(2, size);
    // What is left are the two that were not taken out.
    for (Integer want = 2;  want <= 3;  want++) {
        IInterface* raw = nullptr;
        ASSERT_EQ(NOERROR, asDeque->RemoveFirst(&raw));
        ASSERT_TRUE(raw != nullptr);
        AutoPtr<IInterface> taken = raw;
        raw->Release();
        EXPECT_EQ(want, ValueOf(taken));
    }
}
