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

#include <como/core/CoreUtils.h>
#include "como.core.ICharSequence.h"
#include "como.core.IInteger.h"
#include "como.util.CArrayList.h"
#include "como.util.IArrayList.h"
#include "como.util.concurrent.CConcurrentLinkedQueue.h"
#include "como.util.concurrent.IConcurrentLinkedQueue.h"
#include "como.util.ICollection.h"
#include "como.util.IIterator.h"
#include <comosp.h>
#include <comotypes.h>
#include <atomic>
#include <cstdlib>
#include <string>
#include <como/core/Thread.h>
#include <test/gtest.h>

using namespace como;
using como::IObject;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::IID_ICharSequence;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::util::CArrayList;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::IArrayList;
using como::util::IID_IArrayList;
using como::util::ICollection;
using como::util::IIterator;
using como::util::concurrent::CConcurrentLinkedQueue;
using como::util::concurrent::IConcurrentLinkedQueue;
using como::util::concurrent::IID_IConcurrentLinkedQueue;
using como::core::Thread;


/** Set when no more is going to be handed in, so the takers can stop. */
static std::atomic<bool> sThePuttersAreDone(false);

TEST(CConcurrentLinkedQueueTest, AddTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);
    Integer size;
    queue->GetSize(size);
    EXPECT_EQ(0, size);
    queue->Add(CoreUtils::Box(String("Hello")));
    queue->GetSize(size);
    EXPECT_EQ(1, size);
    queue->Add(CoreUtils::Box(String("World")));
    queue->GetSize(size);
    EXPECT_EQ(2, size);
}

TEST(CConcurrentLinkedQueueTest, OfferPeekPollTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);

    Boolean changed = false;
    queue->Offer(CoreUtils::Box(String("Hello")), &changed);
    EXPECT_TRUE(changed);
    queue->Offer(CoreUtils::Box(String("World")), &changed);
    EXPECT_TRUE(changed);

    // Peek must not remove the head
    AutoPtr<IInterface> head;
    queue->Peek(head);
    EXPECT_STREQ("Hello", CoreUtils::Unbox(ICharSequence::Probe(head)).string());
    Integer size;
    queue->GetSize(size);
    EXPECT_EQ(2, size);

    // FIFO order
    queue->Poll(head);
    EXPECT_STREQ("Hello", CoreUtils::Unbox(ICharSequence::Probe(head)).string());
    queue->Poll(head);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(head)).string());
    queue->GetSize(size);
    EXPECT_EQ(0, size);
}

TEST(CConcurrentLinkedQueueTest, PollOnEmptyQueueTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);

    AutoPtr<IInterface> head;
    queue->Poll(head);
    EXPECT_TRUE(head == nullptr);

    queue->Peek(head);
    EXPECT_TRUE(head == nullptr);

    Boolean empty = false;
    queue->IsEmpty(empty);
    EXPECT_TRUE(empty);
}

TEST(CConcurrentLinkedQueueTest, AddNullElementTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);

    ECode ec = queue->Offer(nullptr);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, ec);
    ec = queue->Add(nullptr);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, ec);
    Integer size;
    queue->GetSize(size);
    EXPECT_EQ(0, size);
}

TEST(CConcurrentLinkedQueueTest, ContainsTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);
    queue->Add(CoreUtils::Box(String("Hello")));
    queue->Add(CoreUtils::Box(String("World")));

    Boolean result = false;
    queue->Contains(CoreUtils::Box(String("Hello")), result);
    EXPECT_TRUE(result);

    queue->Contains(CoreUtils::Box(String("World")), result);
    EXPECT_TRUE(result);

    queue->Contains(CoreUtils::Box(String("Como")), result);
    EXPECT_FALSE(result);

    queue->Contains(nullptr, result);
    EXPECT_FALSE(result);
}

TEST(CConcurrentLinkedQueueTest, RemoveObjectTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);
    queue->Add(CoreUtils::Box(String("Hello")));
    queue->Add(CoreUtils::Box(String("World")));

    Boolean changed = false;
    queue->Remove(CoreUtils::Box(String("Hello")), &changed);
    EXPECT_TRUE(changed);
    Integer size;
    queue->GetSize(size);
    EXPECT_EQ(1, size);

    AutoPtr<IInterface> head;
    queue->Peek(head);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(head)).string());

    // Removing a missing element must report false and keep the queue intact
    queue->Remove(CoreUtils::Box(String("Como")), &changed);
    EXPECT_FALSE(changed);
    queue->GetSize(size);
    EXPECT_EQ(1, size);

    queue->Remove(nullptr, &changed);
    EXPECT_FALSE(changed);
}

TEST(CConcurrentLinkedQueueTest, ElementAndRemoveHeadTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);
    queue->Add(CoreUtils::Box(String("Hello")));

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, queue->Element(head));
    EXPECT_STREQ("Hello", CoreUtils::Unbox(ICharSequence::Probe(head)).string());

    EXPECT_EQ(NOERROR, queue->Remove(&head));
    EXPECT_STREQ("Hello", CoreUtils::Unbox(ICharSequence::Probe(head)).string());
    Boolean empty = false;
    queue->IsEmpty(empty);
    EXPECT_TRUE(empty);

    // On an empty queue both must fail with NoSuchElementException
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, queue->Element(head));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, queue->Remove(&head));
}

TEST(CConcurrentLinkedQueueTest, GetIteratorTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);
    queue->Add(CoreUtils::Box(String("Hello")));
    queue->Add(CoreUtils::Box(String("World")));

    AutoPtr<IIterator> it;
    queue->GetIterator(it);
    EXPECT_TRUE(it != nullptr);

    Boolean hasNext = false;
    it->HasNext(hasNext);
    EXPECT_TRUE(hasNext);

    AutoPtr<IInterface> obj;
    it->Next(obj);
    EXPECT_STREQ("Hello", CoreUtils::Unbox(ICharSequence::Probe(obj)).string());

    // Removing through the iterator nulls the item of the last returned node
    EXPECT_EQ(NOERROR, it->Remove());
    Boolean result = false;
    queue->Contains(CoreUtils::Box(String("Hello")), result);
    EXPECT_FALSE(result);

    it->HasNext(hasNext);
    EXPECT_TRUE(hasNext);
    it->Next(obj);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(obj)).string());

    it->HasNext(hasNext);
    EXPECT_FALSE(hasNext);
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));
}

TEST(CConcurrentLinkedQueueTest, ToArrayTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);

    Array<IInterface*> objs;
    Array<IInterface*>* objsHeld = nullptr;
    queue->ToArray(&objsHeld);
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
    EXPECT_EQ(0, objs.GetLength());

    queue->Add(CoreUtils::Box(String("Hello")));
    queue->Add(CoreUtils::Box(String("World")));
    queue->ToArray(&objsHeld);
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
    ASSERT_EQ(2, objs.GetLength());
    EXPECT_STREQ("Hello", CoreUtils::Unbox(ICharSequence::Probe(objs[0])).string());
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(objs[1])).string());

    queue->ToArray(IID_ICharSequence, &objsHeld);
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
    ASSERT_EQ(2, objs.GetLength());
    EXPECT_STREQ("Hello", CoreUtils::Unbox(ICharSequence::Probe(objs[0])).string());
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(objs[1])).string());
}

TEST(CConcurrentLinkedQueueTest, AddAllTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);
    queue->Add(CoreUtils::Box(String("Hello")));

    AutoPtr<IConcurrentLinkedQueue> other;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&other);
    other->Add(CoreUtils::Box(String("World")));
    other->Add(CoreUtils::Box(String("Como")));

    Boolean changed = false;
    EXPECT_EQ(NOERROR, queue->AddAll(ICollection::Probe(other), &changed));
    EXPECT_TRUE(changed);

    Integer size;
    queue->GetSize(size);
    EXPECT_EQ(3, size);

    AutoPtr<IInterface> head;
    queue->Poll(head);
    EXPECT_STREQ("Hello", CoreUtils::Unbox(ICharSequence::Probe(head)).string());
    queue->Poll(head);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(head)).string());
    queue->Poll(head);
    EXPECT_STREQ("Como", CoreUtils::Unbox(ICharSequence::Probe(head)).string());

    // A null collection is rejected, and so is the queue itself
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, queue->AddAll(nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, queue->AddAll(ICollection::Probe(queue)));
}

TEST(CConcurrentLinkedQueueTest, ClearTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);
    queue->Add(CoreUtils::Box(String("Hello")));
    queue->Add(CoreUtils::Box(String("World")));

    EXPECT_EQ(NOERROR, queue->Clear());
    Boolean empty = false;
    queue->IsEmpty(empty);
    EXPECT_TRUE(empty);
    Integer size;
    queue->GetSize(size);
    EXPECT_EQ(0, size);

    AutoPtr<IInterface> head;
    queue->Poll(head);
    EXPECT_TRUE(head == nullptr);
}

TEST(CConcurrentLinkedQueueTest, GetHashCodeTest)
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);
    queue->Add(CoreUtils::Box(String("Hello")));

    // Neither Java's AbstractQueue nor this one overrides hashCode, so what
    // comes back is the identity hash: stable per instance, not per content.
    Long h1 = 0, h2 = 0;
    queue->GetHashCode(h1);
    queue->GetHashCode(h2);
    EXPECT_EQ(h1, h2);
    EXPECT_TRUE(h1 != 0);

    AutoPtr<IConcurrentLinkedQueue> sameContent;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&sameContent);
    sameContent->Add(CoreUtils::Box(String("Hello")));
    Long h3 = 0;
    sameContent->GetHashCode(h3);
    EXPECT_TRUE(h1 != h3);
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       ConcurrentLinkedQueueTest.java
//
// testConstructor1, testEmpty, testSize, testContainsAll, testRemoveAll,
// testRetainAll, testNeverContainsNull, testIteratorRemove. Every
// expectation below was read off a JDK on this machine (java.util.concurrent.
// ConcurrentLinkedQueue), not worked out by hand. Two worth knowing: asking
// whether the queue holds nothing is answered with 'no' and NOT with an
// exception (contains(null) is false), while handing nothing where a
// gathering of things is wanted is refused.
//--------------------------------------------------------------------------

static AutoPtr<IConcurrentLinkedQueue> NewQueue()
{
    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);
    return queue;
}

/** A gathering of the things named, to hand to a queue at the outset. */
static AutoPtr<ICollection> GatheringOf(
    /* [in] */ const char* one,
    /* [in] */ const char* two,
    /* [in] */ const char* three)
{
    AutoPtr<IConcurrentLinkedQueue> held = NewQueue();
    if (nullptr != one) {
        held->Add(CoreUtils::Box(String(one)));
    }
    if (nullptr != two) {
        held->Add(CoreUtils::Box(String(two)));
    }
    if (nullptr != three) {
        held->Add(CoreUtils::Box(String(three)));
    }
    return ICollection::Probe(held);
}

TEST(CConcurrentLinkedQueueTest, WhatIsHandedOverAtTheOutsetIsHeldInThatOrder)
{
    AutoPtr<ICollection> gathering = GatheringOf("a", "b", "c");
    ASSERT_NE(nullptr, gathering.Get());

    AutoPtr<IConcurrentLinkedQueue> queue;
    EXPECT_EQ(NOERROR, CConcurrentLinkedQueue::New(gathering,
            IID_IConcurrentLinkedQueue, (IInterface**)&queue));
    ASSERT_NE(nullptr, queue.Get());

    Integer size;
    EXPECT_EQ(NOERROR, queue->GetSize(size));
    EXPECT_EQ(3, size);

    Boolean empty;
    EXPECT_EQ(NOERROR, queue->IsEmpty(empty));
    EXPECT_FALSE(empty);

    // What is held is handed out in the order it was given.
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, queue->Poll(head));
    EXPECT_STREQ("a", CoreUtils::Unbox(ICharSequence::Probe(head)).string());
    EXPECT_EQ(NOERROR, queue->Poll(head));
    EXPECT_STREQ("b", CoreUtils::Unbox(ICharSequence::Probe(head)).string());
    EXPECT_EQ(NOERROR, queue->Poll(head));
    EXPECT_STREQ("c", CoreUtils::Unbox(ICharSequence::Probe(head)).string());
    EXPECT_EQ(NOERROR, queue->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

TEST(CConcurrentLinkedQueueTest, NothingWhereAGatheringIsWantedIsRefused)
{
    AutoPtr<IConcurrentLinkedQueue> queue = NewQueue();
    EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(String("a"))));

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, queue->AddAll(nullptr));

    Boolean result;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            queue->ContainsAll(nullptr, result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            queue->RemoveAll(nullptr, &result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            queue->RetainAll(nullptr, &result));

    // Nothing to gather the things out of, at the outset, is refused too.
    AutoPtr<IConcurrentLinkedQueue> fromNothing;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CConcurrentLinkedQueue::New(nullptr, IID_IConcurrentLinkedQueue,
                    (IInterface**)&fromNothing));
}

/**
 * Whether the queue holds nothing is answered with 'no', and not with an
 * exception: a queue never holds a nothing, and asking after one is not the
 * same as handing one over.
 */
TEST(CConcurrentLinkedQueueTest, WhetherItHoldsNothingIsAnsweredWithNo)
{
    AutoPtr<IConcurrentLinkedQueue> queue = NewQueue();
    EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(String("a"))));

    Boolean result;
    EXPECT_EQ(NOERROR, queue->Contains(nullptr, result));
    EXPECT_FALSE(result);

    Boolean changed;
    EXPECT_EQ(NOERROR, queue->Remove(nullptr, &changed));
    EXPECT_FALSE(changed);

    Integer size;
    EXPECT_EQ(NOERROR, queue->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * What is asked of the whole of a gathering: whether every one of them is
 * held, and then keeping only those, or letting those go.
 */
TEST(CConcurrentLinkedQueueTest, WhatIsAskedOfTheWholeOfAGathering)
{
    AutoPtr<IConcurrentLinkedQueue> queue = NewQueue();
    EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(String("a"))));
    EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(String("b"))));
    EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(String("c"))));
    EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(String("d"))));

    Boolean result;
    EXPECT_EQ(NOERROR, queue->ContainsAll(GatheringOf("a", "b", nullptr),
            result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, queue->ContainsAll(GatheringOf("a", "z", nullptr),
            result));
    EXPECT_FALSE(result);

    AutoPtr<IConcurrentLinkedQueue> kept = NewQueue();
    EXPECT_EQ(NOERROR, CConcurrentLinkedQueue::New(
            GatheringOf("a", "b", "c"), IID_IConcurrentLinkedQueue,
            (IInterface**)&kept));
    Boolean changed;
    EXPECT_EQ(NOERROR, kept->RetainAll(GatheringOf("a", "b", nullptr),
            &changed));
    EXPECT_TRUE(changed);
    Integer size;
    EXPECT_EQ(NOERROR, kept->GetSize(size));
    EXPECT_EQ(2, size);
    Boolean result2;
    EXPECT_EQ(NOERROR, kept->Contains(CoreUtils::Box(String("c")), result2));
    EXPECT_FALSE(result2);

    EXPECT_EQ(NOERROR, queue->RemoveAll(GatheringOf("a", "b", nullptr),
            &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, queue->GetSize(size));
    EXPECT_EQ(2, size);
    EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(String("a")), result2));
    EXPECT_FALSE(result2);
    EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(String("c")), result2));
    EXPECT_TRUE(result2);
}

/**
 * An iterator that has handed one over can let it go: what it hands back is
 * the thing it let go of, and the queue is one shorter.
 */
TEST(CConcurrentLinkedQueueTest, WhatAnIteratorThatHasHandedOneOverCanLetGo)
{
    AutoPtr<IConcurrentLinkedQueue> queue = NewQueue();
    EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(String("a"))));
    EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(String("b"))));
    EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(String("c"))));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, queue->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Boolean more;
    EXPECT_EQ(NOERROR, it->HasNext(more));
    ASSERT_TRUE(more);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_STREQ("a", CoreUtils::Unbox(ICharSequence::Probe(obj)).string());

    EXPECT_EQ(NOERROR, it->Remove());

    Integer size;
    EXPECT_EQ(NOERROR, queue->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean result;
    EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(String("a")), result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(String("b")), result));
    EXPECT_TRUE(result);
}
//--------------------------------------------------------------------------
// The rest of jsr166's ConcurrentLinkedQueueTest, from the same file:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       ConcurrentLinkedQueueTest.java
//
// testConstructor1, testConstructor4, testConstructor5, testSize, testOffer,
// testAdd, testAddAll2, testAddAll3, testAddAll5, testPoll, testPeek,
// testRemove, testRemoveElement, testContains, testToArray2,
// testEmptyIterator, testIteratorOrdering, testWeaklyConsistentIteration,
// testToString. jsr166's SIZE is 20 and is kept here. Every expectation was
// read off a JDK on this machine, not worked out by hand.
//
// testToArray_NullArg and testToArray1_BadArg cannot be carried over: they ask
// for toArray(T[]), which fills an array the caller hands in, and this queue
// answers its elements as an array of its own making. testSerialization cannot
// be carried over either: there is no serialization here.
//--------------------------------------------------------------------------

static const Integer SIZE = 20;

static AutoPtr<IConcurrentLinkedQueue> PopulatedQueue(
    /* [in] */ Integer n)
{
    AutoPtr<IConcurrentLinkedQueue> queue = NewQueue();
    for (Integer i = 0; i < n; i++) {
        queue->Add(CoreUtils::Box(i));
    }
    return queue;
}

/** What the given handle says it is, as an Integer; -1 when it is nothing. */
static Integer AsInteger(
    /* [in] */ IInterface* obj)
{
    AutoPtr<IInteger> held = IInteger::Probe(obj);
    return nullptr == held ? -1 : CoreUtils::Unbox(held);
}

/** A gathering that holds n nothings. */
static AutoPtr<ICollection> GatheringOfNothings(
    /* [in] */ Integer n)
{
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    for (Integer i = 0; i < n; i++) {
        list->Add(nullptr);
    }
    return ICollection::Probe(list);
}

/** A gathering that holds 0 .. n-1. */
static AutoPtr<ICollection> GatheringOfTheNumbers(
    /* [in] */ Integer n)
{
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    for (Integer i = 0; i < n; i++) {
        list->Add(CoreUtils::Box(i));
    }
    return ICollection::Probe(list);
}

/** A gathering that holds 0 .. n-2 and then a nothing. */
static AutoPtr<ICollection> GatheringEndingInANothing(
    /* [in] */ Integer n)
{
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    for (Integer i = 0; i < n - 1; i++) {
        list->Add(CoreUtils::Box(i));
    }
    list->Add(nullptr);
    return ICollection::Probe(list);
}

/** A queue that has just been made holds nothing (testConstructor1). */
TEST(CConcurrentLinkedQueueTest, WhatIsHeldByAQueueThatHasJustBeenMade)
{
    AutoPtr<IConcurrentLinkedQueue> queue = NewQueue();

    Integer size;
    EXPECT_EQ(NOERROR, queue->GetSize(size));
    EXPECT_EQ(0, size);

    Boolean empty;
    EXPECT_EQ(NOERROR, queue->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/**
 * Handing over a gathering of nothings at the outset is refused
 * (testConstructor4).
 */
TEST(CConcurrentLinkedQueueTest, AGatheringOfNothingsIsRefusedAtTheOutset)
{
    AutoPtr<ICollection> gathering = GatheringOfNothings(SIZE);

    AutoPtr<IConcurrentLinkedQueue> queue;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CConcurrentLinkedQueue::New(gathering, IID_IConcurrentLinkedQueue,
                    (IInterface**)&queue));
}

/**
 * A gathering with a nothing somewhere in it is refused at the outset, even
 * though everything before the nothing would have been taken in
 * (testConstructor5).
 */
TEST(CConcurrentLinkedQueueTest, AGatheringWithANothingInItIsRefusedAtTheOutset)
{
    AutoPtr<ICollection> gathering = GatheringEndingInANothing(SIZE);

    AutoPtr<IConcurrentLinkedQueue> queue;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CConcurrentLinkedQueue::New(gathering, IID_IConcurrentLinkedQueue,
                    (IInterface**)&queue));
}

/**
 * The count goes down as things are taken out and up as they are handed in
 * (testSize).
 */
TEST(CConcurrentLinkedQueueTest, TheCountFollowsWhatIsHandedInAndTakenOut)
{
    AutoPtr<IConcurrentLinkedQueue> queue = PopulatedQueue(SIZE);

    AutoPtr<IInterface> head;
    Integer size;
    for (Integer i = 0; i < SIZE; i++) {
        EXPECT_EQ(NOERROR, queue->GetSize(size));
        EXPECT_EQ(SIZE - i, size);
        EXPECT_EQ(NOERROR, queue->Remove(&head));
        EXPECT_EQ(i, AsInteger(head));
    }
    EXPECT_EQ(NOERROR, queue->GetSize(size));
    EXPECT_EQ(0, size);

    for (Integer i = 0; i < SIZE; i++) {
        EXPECT_EQ(NOERROR, queue->GetSize(size));
        EXPECT_EQ(i, size);
        EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(i)));
    }
    EXPECT_EQ(NOERROR, queue->GetSize(size));
    EXPECT_EQ(SIZE, size);
}

/**
 * Handing one in is answered with 'yes', whether it is called offering or
 * adding (testOffer, testAdd).
 */
TEST(CConcurrentLinkedQueueTest, EveryOneHandedInIsAnsweredWithYes)
{
    AutoPtr<IConcurrentLinkedQueue> queue = NewQueue();

    Boolean changed;
    Integer size;
    for (Integer i = 0; i < SIZE; i++) {
        EXPECT_EQ(NOERROR, queue->GetSize(size));
        EXPECT_EQ(i, size);
        changed = false;
        EXPECT_EQ(NOERROR, queue->Offer(CoreUtils::Box(i), &changed));
        EXPECT_TRUE(changed);
    }
    for (Integer i = 0; i < SIZE; i++) {
        changed = false;
        EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(SIZE + i), &changed));
        EXPECT_TRUE(changed);
    }

    EXPECT_EQ(NOERROR, queue->GetSize(size));
    EXPECT_EQ(2 * SIZE, size);
}

/**
 * A gathering handed in is taken in as it stands; an empty one changes
 * nothing at all (testAddAll5).
 */
TEST(CConcurrentLinkedQueueTest, AnEmptyGatheringChangesNothingAndAFullOneIsTakenInOrder)
{
    AutoPtr<IConcurrentLinkedQueue> queue = NewQueue();

    Boolean changed = true;
    EXPECT_EQ(NOERROR, queue->AddAll(GatheringOfTheNumbers(0), &changed));
    EXPECT_FALSE(changed);

    changed = false;
    EXPECT_EQ(NOERROR, queue->AddAll(GatheringOfTheNumbers(SIZE), &changed));
    EXPECT_TRUE(changed);

    Integer size;
    EXPECT_EQ(NOERROR, queue->GetSize(size));
    EXPECT_EQ(SIZE, size);

    AutoPtr<IInterface> head;
    for (Integer i = 0; i < SIZE; i++) {
        EXPECT_EQ(NOERROR, queue->Poll(head));
        EXPECT_EQ(i, AsInteger(head));
    }
}

/**
 * A nothing anywhere in a gathering handed in is refused (testAddAll2,
 * testAddAll3).
 */
TEST(CConcurrentLinkedQueueTest, ANothingInAGatheringHandedInIsRefused)
{
    AutoPtr<IConcurrentLinkedQueue> queue = NewQueue();
    EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(0)));

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            queue->AddAll(GatheringOfNothings(4)));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            queue->AddAll(GatheringEndingInANothing(3)));
}

/**
 * Taking one out answers them in the order they were handed in, and answers
 * nothing once there is none left (testPoll).
 */
TEST(CConcurrentLinkedQueueTest, WhatIsTakenOutComesInTheOrderItWentIn)
{
    AutoPtr<IConcurrentLinkedQueue> queue = PopulatedQueue(SIZE);

    AutoPtr<IInterface> head;
    for (Integer i = 0; i < SIZE; i++) {
        EXPECT_EQ(NOERROR, queue->Poll(head));
        EXPECT_EQ(i, AsInteger(head));
    }
    EXPECT_EQ(NOERROR, queue->Poll(head));
    EXPECT_TRUE(nullptr == head);
}

/**
 * What stands at the front is answered without taking it out, and stops being
 * what is there once it has been taken (testPeek).
 */
TEST(CConcurrentLinkedQueueTest, WhatStandsAtTheFrontIsAnsweredWithoutTakingItOut)
{
    AutoPtr<IConcurrentLinkedQueue> queue = PopulatedQueue(SIZE);

    AutoPtr<IInterface> head, taken;
    for (Integer i = 0; i < SIZE; i++) {
        EXPECT_EQ(NOERROR, queue->Peek(head));
        EXPECT_EQ(i, AsInteger(head));
        EXPECT_EQ(NOERROR, queue->Poll(taken));
        EXPECT_EQ(i, AsInteger(taken));
        // Whatever stands at the front now is not the one just taken out.
        EXPECT_EQ(NOERROR, queue->Peek(head));
        EXPECT_TRUE(nullptr == head || AsInteger(head) != i);
    }
    EXPECT_EQ(NOERROR, queue->Peek(head));
    EXPECT_TRUE(nullptr == head);
}

/**
 * Letting go of the one at the front runs out with an answer of 'there is no
 * such thing' (testRemove).
 */
TEST(CConcurrentLinkedQueueTest, LettingGoOfTheOneAtTheFrontRunsOut)
{
    AutoPtr<IConcurrentLinkedQueue> queue = PopulatedQueue(SIZE);

    AutoPtr<IInterface> head;
    for (Integer i = 0; i < SIZE; i++) {
        EXPECT_EQ(NOERROR, queue->Remove(&head));
        EXPECT_EQ(i, AsInteger(head));
    }
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, queue->Remove(&head));
}

/**
 * Letting go of one that is held is answered with 'yes', and asking after it
 * again is answered with 'no' (testRemoveElement).
 */
TEST(CConcurrentLinkedQueueTest, LettingGoOfOneThatIsHeld)
{
    AutoPtr<IConcurrentLinkedQueue> queue = PopulatedQueue(SIZE);

    Boolean held, changed;
    for (Integer i = 1; i < SIZE; i += 2) {
        EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(i), held));
        EXPECT_TRUE(held);
        changed = false;
        EXPECT_EQ(NOERROR, queue->Remove(CoreUtils::Box(i), &changed));
        EXPECT_TRUE(changed);
        EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(i), held));
        EXPECT_FALSE(held);
        EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(i - 1), held));
        EXPECT_TRUE(held);
    }
    for (Integer i = 0; i < SIZE; i += 2) {
        EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(i), held));
        EXPECT_TRUE(held);
        changed = false;
        EXPECT_EQ(NOERROR, queue->Remove(CoreUtils::Box(i), &changed));
        EXPECT_TRUE(changed);
        EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(i), held));
        EXPECT_FALSE(held);
        changed = true;
        EXPECT_EQ(NOERROR, queue->Remove(CoreUtils::Box(i + 1), &changed));
        EXPECT_FALSE(changed);
        EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(i + 1), held));
        EXPECT_FALSE(held);
    }

    Boolean empty;
    EXPECT_EQ(NOERROR, queue->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/**
 * Whether one is held changes the moment it has been taken out
 * (testContains).
 */
TEST(CConcurrentLinkedQueueTest, WhetherOneIsHeldFollowsWhatHasBeenTakenOut)
{
    AutoPtr<IConcurrentLinkedQueue> queue = PopulatedQueue(SIZE);

    AutoPtr<IInterface> head;
    Boolean held;
    for (Integer i = 0; i < SIZE; i++) {
        EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(i), held));
        EXPECT_TRUE(held);
        EXPECT_EQ(NOERROR, queue->Poll(head));
        EXPECT_EQ(NOERROR, queue->Contains(CoreUtils::Box(i), held));
        EXPECT_FALSE(held);
    }
}

/**
 * The elements asked for as an array of a named interface come back in the
 * order they went in (testToArray2).
 */
TEST(CConcurrentLinkedQueueTest, WhatIsAskedForAsAnArrayOfANamedInterface)
{
    AutoPtr<IConcurrentLinkedQueue> queue = PopulatedQueue(SIZE);

    Array<IInterface*> objs;
    Array<IInterface*>* objsHeld = nullptr;
    EXPECT_EQ(NOERROR, queue->ToArray(IID_IInteger, &objsHeld));
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
    ASSERT_EQ(SIZE, objs.GetLength());

    for (Integer i = 0; i < SIZE; i++) {
        EXPECT_EQ(i, AsInteger(objs[i]));
    }
}

/** An iterator over a queue that holds nothing has nothing to hand over. */
TEST(CConcurrentLinkedQueueTest, AnIteratorOverWhatHoldsNothing)
{
    AutoPtr<IConcurrentLinkedQueue> queue = NewQueue();

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, queue->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Boolean more;
    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));
}

/** An iterator hands them over in the order they were given. */
TEST(CConcurrentLinkedQueueTest, AnIteratorHandsThemOverInThatOrder)
{
    AutoPtr<IConcurrentLinkedQueue> queue = PopulatedQueue(SIZE);

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, queue->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Boolean more;
    AutoPtr<IInterface> obj;
    Integer handed = 0;
    while (it->HasNext(more), more) {
        EXPECT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(handed, AsInteger(obj));
        handed++;
    }
    EXPECT_EQ(SIZE, handed);

    // jsr166 also asks that a spent iterator say there is no more and refuse.
    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));
}

/**
 * A change made while an iterator is running does not make the iterator fail:
 * the walk is weakly consistent, so it keeps going until it has been round
 * (testWeaklyConsistentIteration).
 */
TEST(CConcurrentLinkedQueueTest, AChangeMadeWhileAnIteratorRunsDoesNotMakeItFail)
{
    AutoPtr<IConcurrentLinkedQueue> queue = PopulatedQueue(SIZE);

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, queue->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Boolean more;
    AutoPtr<IInterface> head, obj;
    Integer handed = 0;
    while (it->HasNext(more), more) {
        // Take the one at the front out from under the walk.
        EXPECT_EQ(NOERROR, queue->Remove(&head));
        EXPECT_EQ(handed, AsInteger(head));
        EXPECT_EQ(NOERROR, it->Next(obj));
        handed++;
    }

    Integer size;
    EXPECT_EQ(NOERROR, queue->GetSize(size));
    EXPECT_EQ(0, size);
}

/** What is said of the whole of the queue names every one of them. */
TEST(CConcurrentLinkedQueueTest, WhatIsSaidOfTheWholeOfItNamesEveryOne)
{
    AutoPtr<IConcurrentLinkedQueue> queue = PopulatedQueue(SIZE);

    AutoPtr<IObject> said = IObject::Probe(queue);
    ASSERT_NE(nullptr, said.Get());
    String desc;
    EXPECT_EQ(NOERROR, said->ToString(desc));
    for (Integer i = 0; i < SIZE; i++) {
        EXPECT_TRUE(desc.Contains(String::Format("%d", i)));
    }
    EXPECT_TRUE(desc.StartsWith("["));
    EXPECT_TRUE(desc.EndsWith("]"));

    // An empty queue says the two brackets and nothing between them.
    AutoPtr<IObject> emptySaid = IObject::Probe(NewQueue());
    ASSERT_NE(nullptr, emptySaid.Get());
    EXPECT_EQ(NOERROR, emptySaid->ToString(desc));
    EXPECT_STREQ("[]", desc.string());
}



//--------------------------------------------------------------------------
// What java answers, line by line
//
// A row is a series of steps separated by ';', each step one thing asked of one
// queue, and what java.util.concurrent.ConcurrentLinkedQueue answers to each of
// them, joined by '|'. The table was read off a JDK on this machine
// (linux x64, OpenJDK 17, /home/xilong/hd8t/tmp/jprobe/CLQ73.java), not worked
// out by hand.
//
// Steps: n (a new queue), n:a,b,c (a new queue holding those), a:x / o:x (add /
// offer), p / pk (poll / peek), e / rm (element / remove the head), ro:x
// (remove that object), c:x (contains), ca:ra:ta: (containsAll / removeAll /
// retainAll of the ones named), aa: (addAll of the ones named), cl, sz, em, it
// (a walk), ir (a walk to the end that then lets the last one go), toa, str.
// '~' is nothing at all; an answer of '~' is no element, and '!Name' is what
// java raised.
//--------------------------------------------------------------------------

/** The text of an element, or "~" when there is none. */
static String TextOf(
    /* [in] */ IInterface* thing)
{
    if (nullptr == thing) {
        return String("~");
    }
    AutoPtr<ICharSequence> text = ICharSequence::Probe(thing);
    if (nullptr == text) {
        return String("?");
    }
    return CoreUtils::Unbox(text);
}

/** What the numbers named, joined by commas (the empty string for none). */
static String JoinedList(
    /* [in] */ const Array<IInterface*>& things)
{
    String out("");
    for (Long i = 0; i < things.GetLength(); i++) {
        if (i > 0) {
            out += String(",");
        }
        out += TextOf(things[i]);
    }
    return out;
}

/** A queue holding what the comma list names, in that order. */
static AutoPtr<IConcurrentLinkedQueue> QueueOf(
    /* [in] */ const String& commaList)
{
    AutoPtr<IConcurrentLinkedQueue> made = NewQueue();
    if (!commaList.IsEmpty()) {
        Integer from = 0;
        while (true) {
            Integer at = commaList.IndexOf(String(","), from);
            String one = (at < 0) ? commaList.Substring(from)
                                  : commaList.Substring(from, at);
            made->Add(CoreUtils::Box(one));
            if (at < 0) {
                break;
            }
            from = at + 1;
        }
    }
    return made;
}

/** What a walk over the queue hands over, joined by commas. */
static String WalkedList(
    /* [in] */ IConcurrentLinkedQueue* queue)
{
    AutoPtr<IIterator> it;
    queue->GetIterator(it);
    String out("");
    Boolean hasNext = false;
    Boolean first = true;
    while (it->HasNext(hasNext), hasNext) {
        AutoPtr<IInterface> one;
        it->Next(one);
        if (!first) {
            out += String(",");
        }
        out += TextOf(one);
        first = false;
    }
    return out;
}

/** What java raised there, said the way the table says it. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("!NoSuchElementException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String("!Other");
}

/** The element a step names: "~" is nothing at all. */
static AutoPtr<IInterface> ThingOf(
    /* [in] */ const String& name)
{
    if (name.Equals("~")) {
        return nullptr;
    }
    return CoreUtils::Box(name);
}

/** The gathering a step names, or nothing, or the queue itself ("self"). */
static AutoPtr<ICollection> GatheringOfStep(
    /* [in] */ const String& name,
    /* [in] */ IConcurrentLinkedQueue* queue)
{
    if (name.Equals("~")) {
        return nullptr;
    }
    if (name.Equals("self")) {
        return ICollection::Probe(queue);
    }
    return ICollection::Probe(QueueOf(name));
}

static String AnswerOneStep(
    /* [in, out] */ AutoPtr<IConcurrentLinkedQueue>& queue,
    /* [in] */ const String& step)
{
    if (step.Equals("n")) {
        queue = NewQueue();
        return String("");
    }
    if (step.StartsWith("n:")) {
        queue = QueueOf(step.Substring(2));
        return String("");
    }
    if (step.StartsWith("a:") || step.StartsWith("o:")) {
        AutoPtr<IInterface> thing = ThingOf(step.Substring(2));
        Boolean changed = false;
        ECode ec = step.StartsWith("a:") ? queue->Add(thing, &changed)
                                         : queue->Offer(thing, &changed);
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        return changed ? String("T") : String("F");
    }
    if (step.Equals("p")) {
        AutoPtr<IInterface> head;
        queue->Poll(head);
        return TextOf(head);
    }
    if (step.Equals("pk")) {
        AutoPtr<IInterface> head;
        queue->Peek(head);
        return TextOf(head);
    }
    if (step.Equals("e")) {
        AutoPtr<IInterface> head;
        ECode ec = queue->Element(head);
        return FAILED(ec) ? NameOfWhatWentWrong(ec) : TextOf(head);
    }
    if (step.Equals("rm")) {
        AutoPtr<IInterface> head;
        ECode ec = queue->Remove(&head);
        return FAILED(ec) ? NameOfWhatWentWrong(ec) : TextOf(head);
    }
    if (step.StartsWith("ro:")) {
        Boolean changed = false;
        ECode ec = queue->Remove(ThingOf(step.Substring(3)), &changed);
        return FAILED(ec) ? NameOfWhatWentWrong(ec) : (changed ? String("T") : String("F"));
    }
    if (step.StartsWith("c:")) {
        Boolean result = false;
        ECode ec = queue->Contains(ThingOf(step.Substring(2)), result);
        return FAILED(ec) ? NameOfWhatWentWrong(ec) : (result ? String("T") : String("F"));
    }
    if (step.StartsWith("ca:") || step.StartsWith("ra:")
            || step.StartsWith("ta:") || step.StartsWith("aa:")) {
        AutoPtr<ICollection> gathering = GatheringOfStep(step.Substring(3), queue);
        Boolean result = false;
        ECode ec = NOERROR;
        if (step.StartsWith("ca:")) {
            ec = queue->ContainsAll(gathering, result);
        }
        else if (step.StartsWith("ra:")) {
            ec = queue->RemoveAll(gathering, &result);
        }
        else if (step.StartsWith("ta:")) {
            ec = queue->RetainAll(gathering, &result);
        }
        else {
            ec = queue->AddAll(gathering, &result);
        }
        return FAILED(ec) ? NameOfWhatWentWrong(ec) : (result ? String("T") : String("F"));
    }
    if (step.Equals("cl")) {
        queue->Clear();
        return String("");
    }
    if (step.Equals("sz")) {
        Integer size = -1;
        queue->GetSize(size);
        return String::Format("%d", size);
    }
    if (step.Equals("em")) {
        Boolean empty = false;
        queue->IsEmpty(empty);
        return empty ? String("T") : String("F");
    }
    if (step.Equals("it")) {
        return WalkedList(queue);
    }
    if (step.Equals("ir")) {
        AutoPtr<IIterator> it;
        queue->GetIterator(it);
        Boolean hasNext = false;
        Boolean any = false;
        while (it->HasNext(hasNext), hasNext) {
            AutoPtr<IInterface> one;
            it->Next(one);
            any = true;
        }
        if (any) {
            it->Remove();
        }
        return WalkedList(queue);
    }
    if (step.Equals("toa")) {
        Array<IInterface*>* held = nullptr;
        queue->ToArray(&held);
        Array<IInterface*> things;
        if (nullptr != held) {
            things = *held;
            delete held;
        }
        return JoinedList(things);
    }
    if (step.Equals("str")) {
        AutoPtr<IObject> said = IObject::Probe(queue);
        String desc;
        if (nullptr == said.Get() || FAILED(said->ToString(desc))) {
            return String("!Other");
        }
        return desc;
    }
    return String("!UnknownStep");
}

/** What is answered to the whole series, joined by '|'. */
static String AnswersTo(
    /* [in] */ const String& spec)
{
    AutoPtr<IConcurrentLinkedQueue> queue = NewQueue();
    String out("");
    Integer from = 0;
    Boolean first = true;
    while (true) {
        Integer at = spec.IndexOf(String(";"), from);
        String step = (at < 0) ? spec.Substring(from) : spec.Substring(from, at);
        // The answers are joined by '|' and there is none before the first.
        if (!first) {
            out += String("|");
        }
        first = false;
        out += AnswerOneStep(queue, step);
        if (at < 0) {
            break;
        }
        from = at + 1;
    }
    return out;
}

static const char* CLQ73_ROWS[][2] = {
    { "n;sz;em;pk;p;e;rm;str;toa;it", "|0|T|~|~|!NoSuchElementException|!NoSuchElementException|[]||" },
    { "n:a,b,c;sz;em;pk;p;pk;p;sz;it;str;toa", "|3|F|a|a|b|b|1|c|[c]|c" },
    { "n;a:1;a:2;a:3;sz;it;toa;str;em", "|T|T|T|3|1,2,3|1,2,3|[1, 2, 3]|F" },
    { "n;a:1;o:2;a:3;o:4;it;p;it;pk;sz", "|T|T|T|T|1,2,3,4|1|2,3,4|2|3" },
    { "n:a,b,c,d;a:~", "|!NullPointerException" },
    { "n:a,b,c,d;o:~", "|!NullPointerException" },
    { "n:a,b,c,d;a:x;it;sz", "|T|a,b,c,d,x|5" },
    { "n:1,2,3,2,4;ro:2;it;sz;ro:2;it;ro:2;it;ro:9", "|T|1,3,2,4|4|T|1,3,4|F|1,3,4|F" },
    { "n:1,2,3,2,4;ro:~;c:~;c:4;c:9", "|F|F|T|F" },
    { "n:1,2,3,2,4;ra:2;it;sz", "|T|1,3,4|3" },
    { "n:1,2,3,2,4;ra:1,2,3;it;sz;em", "|T|4|1|F" },
    { "n:1,2,3,2,4;ta:2,4;it;sz", "|T|2,2,4|3" },
    { "n:1,2,3,2,4;ta:9;it;sz;em", "|T||0|T" },
    { "n:1,2,3,2,4;ca:3,1;ca:3,9;ca:4", "|T|F|T" },
    { "n:1,2,3;ca:~", "|!NullPointerException" },
    { "n:1,2,3;ra:~", "|!NullPointerException" },
    { "n:1,2,3;ta:~", "|!NullPointerException" },
    { "n:1,2,3;aa:~", "|!NullPointerException" },
    { "n:1,2,3;aa:self;it;sz", "|!IllegalArgumentException|1,2,3|3" },
    { "n:1,2,3;aa:4,5;it;sz;aa:;it", "|T|1,2,3,4,5|5|F|1,2,3,4,5" },
    { "n;aa:;it;sz;aa:1,2;it", "|F||0|T|1,2" },
    { "n:1,2,3,4,5;cl;sz;em;it;str;toa", "||0|T||[]|" },
    { "n:1,2,3;ir;it;sz", "|1,2|1,2|2" },
    { "n:1,2,3;ir;ir;ir;ir;sz;em", "|1,2|1|||0|T" },
    { "n:1,2,3,4,5;it;ir;it", "|1,2,3,4,5|1,2,3,4|1,2,3,4" },
    { "n:1,2,3;p;p;pk;p;p;sz;em;str", "|1|2|3|3|~|0|T|[]" },
    { "n:1,2,3;e;rm;it;e;rm;it;e", "|1|1|2,3|2|2|3|3" },
    { "n:1,2,3;str;toa;sz;it;em", "|[1, 2, 3]|1,2,3|3|1,2,3|F" },
    { "n:1;n:2,3;sz;it;n;sz;em;it;str", "||2|2,3||0|T||[]" },
    { "n:a,b;ca:;ra:;ta:;it;sz", "|T|F|T||0" },
    { "n:a,b;ca:self;it", "|T|a,b" },
    { "n:a,b;ra:self;it;sz;em", "|T||0|T" },
    { "n:a,b;ta:self;it;sz", "|F|a,b|2" },
    { "n:a,b;c:self;it", "|F|a,b" },
    { "n;ro:1;c:1;ra:1;ta:1;it;sz", "|F|F|F|F||0" },
    { "n:1,2,3,4,5;ro:2;ro:3;toa;it;str;sz", "|T|T|1,4,5|1,4,5|[1, 4, 5]|3" },
    { "n:1,2,3;ro:1;ro:3;toa;pk;p;it;sz;str", "|T|T|2|2|2||0|[]" },
    { "n:1,2,3,4;p;p;toa;it;str;sz;pk", "|1|2|3,4|3,4|[3, 4]|2|3" },
    { "n:1,2,3,4;p;p;ro:3;toa;it;sz;str", "|1|2|T|4|4|1|[4]" },
    { "n:1,2,3,4,5;ir;ir;ro:2;it;toa;sz", "|1,2,3,4|1,2,3|T|1,3|1,3|2" },
    { "n:1,2,3,4,5;cl;a:6;it;sz;str;toa", "||T|6|1|[6]|6" },
    { "n:1,2,3,4,5;cl;it;pk;p;sz;em", "|||~|~|0|T" },
    { "n:1,2,3;aa:4,5;ro:2;it;toa;sz;str", "|T|T|1,3,4,5|1,3,4,5|4|[1, 3, 4, 5]" },
    { "n:1,2,3,4,5,6,7,8,9,10;ro:5;it;toa;sz;pk", "|T|1,2,3,4,6,7,8,9,10|1,2,3,4,6,7,8,9,10|9|1" },
    { "n:1,2,3,4,5;ro:1;ro:5;it;sz;str;toa", "|T|T|2,3,4|3|[2, 3, 4]|2,3,4" },
};

/**
 * Every line of the table above, one at a time: what java answers to a series of
 * steps is what this one must answer, character for character.
 */
TEST(CConcurrentLinkedQueueTest, WhatJavaAnswersForEachSeriesOfAsks)
{
    const size_t rows = sizeof(CLQ73_ROWS) / sizeof(CLQ73_ROWS[0]);
    ASSERT_LT((size_t)0, rows);
    for (size_t row = 0; row < rows; row++) {
        String spec(CLQ73_ROWS[row][0]);
        String expected(CLQ73_ROWS[row][1]);
        String got = AnswersTo(spec);
        EXPECT_STREQ(expected.string(), got.string())
                << "the spec was: " << spec.string();
    }
}

/**
 * Two queues holding the same elements are not the same queue: what equals
 * answers here is the identity of the handle, which is what java answers - its
 * ConcurrentLinkedQueue has no equality of its own, and neither has
 * java.util.AbstractCollection under it (measured on linux x64, OpenJDK 17,
 * /home/xilong/hd8t/tmp/jprobe/CLQ73.java: two queues holding 1, 2, 3 are not
 * equal, and a queue is equal to itself). The lists of this library are the
 * ones that answer an equality by what is held.
 */
TEST(CConcurrentLinkedQueueTest, TwoQueuesHoldingTheSameAreNotTheSameQueue)
{
    AutoPtr<IConcurrentLinkedQueue> one = NewQueue();
    AutoPtr<IConcurrentLinkedQueue> two = NewQueue();
    one->Add(CoreUtils::Box(String("1")));
    one->Add(CoreUtils::Box(String("2")));
    two->Add(CoreUtils::Box(String("1")));
    two->Add(CoreUtils::Box(String("2")));

    Boolean equal = true;
    EXPECT_EQ(NOERROR, one->Equals(static_cast<IInterface*>(two.Get()), equal));
    EXPECT_FALSE(equal) << "the same elements are not the same queue";

    equal = false;
    EXPECT_EQ(NOERROR, one->Equals(static_cast<IInterface*>(one.Get()), equal));
    EXPECT_TRUE(equal) << "a queue is equal to itself";

    // And an emptied one is still not the other.
    AutoPtr<IConcurrentLinkedQueue> empty = NewQueue();
    equal = true;
    EXPECT_EQ(NOERROR, one->Equals(static_cast<IInterface*>(empty.Get()), equal));
    EXPECT_FALSE(equal);

    one->Clear();
    equal = true;
    EXPECT_EQ(NOERROR, one->Equals(static_cast<IInterface*>(empty.Get()), equal));
    EXPECT_FALSE(equal) << "two empty queues are still two queues";
}

//---- B276, the same shape in a queue: a node that has just been linked in is
//     visible to every other thread at once ----------------------------------
//
// CasNext/CasItem/CasTail/CasHead used to raise the count of what they had put
// in AFTER the swap. Between the two, another thread can take that very node
// out of the chain and hand it to the limbo, the count then reaches zero, and
// the reference taken afterwards is taken on memory nobody owns
// ("IncStrong() called on ... after last strong ref"). The count is raised
// before the swap now.
//
// This case is NOT the judge of that change: the same case passes on the code
// from before it (eight copies, sixty rounds each, 8/8 clean), because a node
// that has just been linked in is not the one another thread retires - what is
// retired is the one the head leaves behind, which has long been counted. It is
// kept because handing in and taking out at once is worth covering: nothing may
// be lost and nothing may come out twice.

TEST(CConcurrentLinkedQueueTest, HandingInAndTakingOutAtOnceLosesNothing)
{
    const Integer PUTTERS = 6;
    const Integer TAKERS = 2;
    const Integer EACH = 500;

    class _Putting
        : public Thread
    {
    public:
        _Putting(
            /* [in] */ IConcurrentLinkedQueue* queue,
            /* [in] */ Integer which,
            /* [in] */ Integer each)
            : mQueue(queue)
            , mWhich(which)
            , mEach(each)
        {}

        ECode Run() override
        {
            for (Integer i = 0; i < mEach; i++) {
                Integer v = mWhich * mEach + i;
                mQueue->Offer(CoreUtils::Box(String(std::to_string(v).c_str())));
            }
            return NOERROR;
        }

    private:
        IConcurrentLinkedQueue* mQueue;
        Integer mWhich;
        Integer mEach;
    };

    class _Taking
        : public Thread
    {
    public:
        _Taking(
            /* [in] */ IConcurrentLinkedQueue* queue)
            : mQueue(queue)
            , mTaken(0)
            , mSum(0)
        {}

        ECode Run() override
        {
            Integer idle = 0;
            for (;;) {
                AutoPtr<IInterface> one;
                mQueue->Poll(one);
                if (nullptr != one.Get()) {
                    const char* text =
                            CoreUtils::Unbox(ICharSequence::Probe(one)).string();
                    mSum += strtoll((nullptr == text) ? "0" : text, nullptr, 10);
                    mTaken++;
                    idle = 0;
                    continue;
                }
                if (!sThePuttersAreDone.load()) {
                    continue;
                }
                /** Nothing more is coming; a few more looks and it is over. */
                if (++idle > 10000) {
                    break;
                }
            }
            return NOERROR;
        }

        Integer GetTaken()
        {
            return mTaken;
        }

        Long GetSum()
        {
            return mSum;
        }

    private:
        IConcurrentLinkedQueue* mQueue;
        Integer mTaken;
        Long mSum;
    };

    AutoPtr<IConcurrentLinkedQueue> queue;
    CConcurrentLinkedQueue::New(IID_IConcurrentLinkedQueue, (IInterface**)&queue);
    ASSERT_TRUE(queue != nullptr);

    sThePuttersAreDone.store(false);

    AutoPtr<Thread> takers[TAKERS];
    for (Integer t = 0; t < TAKERS; t++) {
        AutoPtr<_Taking> one = new _Taking(queue);
        ASSERT_EQ(NOERROR, one->Constructor());
        ASSERT_EQ(NOERROR, one->Start());
        takers[t] = one;
    }

    AutoPtr<Thread> putters[PUTTERS];
    for (Integer t = 0; t < PUTTERS; t++) {
        AutoPtr<_Putting> one = new _Putting(queue, t, EACH);
        ASSERT_EQ(NOERROR, one->Constructor());
        ASSERT_EQ(NOERROR, one->Start());
        putters[t] = one;
    }
    for (Integer t = 0; t < PUTTERS; t++) {
        EXPECT_EQ(NOERROR, putters[t]->Join());
    }
    sThePuttersAreDone.store(true);
    for (Integer t = 0; t < TAKERS; t++) {
        EXPECT_EQ(NOERROR, takers[t]->Join());
    }

    Integer taken = 0;
    Long sum = 0;
    Long wanted = 0;
    for (Integer t = 0; t < TAKERS; t++) {
        _Taking* one = (_Taking*)takers[t].Get();
        taken += one->GetTaken();
        sum += one->GetSum();
    }
    for (Integer i = 0; i < PUTTERS * EACH; i++) {
        wanted += i;
    }
    EXPECT_EQ(PUTTERS * EACH, taken) << "a pair handed in went missing";
    EXPECT_EQ(wanted, sum) << "what came out is not what went in";

    Integer size = -1;
    EXPECT_EQ(NOERROR, queue->GetSize(size));
    EXPECT_EQ(0, size);
}

