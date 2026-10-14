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
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, it->Remove());

    // The deque itself still holds both.
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(2, size);
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
