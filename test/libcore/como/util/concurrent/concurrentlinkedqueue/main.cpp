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

