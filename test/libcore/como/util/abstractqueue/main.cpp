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
 * What is asked of the queue that every queue of this library is built on:
 * AbstractQueue, the counterpart of java.util.AbstractQueue. It is the half
 * that the queues themselves do not have to write: Add out of Offer, Remove
 * out of Poll, Element out of Peek, Clear out of Poll and AddAll out of Add.
 *
 * It is asked here through a real queue of this library, CArrayBlockingQueue,
 * which is one of the queues built on it: one with room in it plays the part
 * of the queue whose putting in succeeds, and one that is full plays the part
 * of the queue whose putting in does not - java's own AbstractQueueTest writes
 * two little queues of its own for the same two parts. Every answer asserted
 * below was run on a JDK on this machine first
 * (/home/xilong/hd8t/tmp/jprobe/St9.java), including the shape of the twelve
 * methods of that file:
 *
 *   add succeeds / add fails with IllegalStateException / add(null) raises
 *   NullPointerException; remove and element answer what poll and peek handed
 *   out, or NoSuchElementException when those handed out nothing; addAll(null)
 *   raises NullPointerException, addAll(this) raises IllegalArgumentException,
 *   a gathering holding a null raises NullPointerException after the ones
 *   before it have gone in, and a gathering that a full queue is given raises
 *   IllegalStateException.
 *
 * The answers that matter are the ones that come out of a call that failed:
 * what Add answers is either true, or IllegalStateException because there was
 * no room, or **the error that Offer itself raised** - java's AbstractQueue
 * lets the answer of offer stand, so add(null) on a queue that refuses a null
 * handle raises NullPointerException. This is the one that this library got
 * wrong and that is fixed here: Add used to throw away what Offer answered and
 * then read a flag that Offer had never written, so add(null) answered
 * whatever stood in memory - "it went in", most often - instead of
 * E_NULL_POINTER_EXCEPTION. AddAll has the same shape, since it is Add that it
 * calls, and used to lose it the same way.
 */
#include "como.util.CArrayList.h"
#include "como.util.IArrayList.h"
#include "como.util.ICollection.h"
#include "como.util.IQueue.h"
#include "como.util.concurrent.CArrayBlockingQueue.h"

#include <como/core/CoreUtils.h>
#include <comosp.h>
#include <comotypes.h>
#include <test/gtest.h>

using namespace como;

using como::core::CoreUtils;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::util::CArrayList;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::IArrayList;
using como::util::ICollection;
using como::util::IID_IArrayList;
using como::util::IID_IQueue;
using como::util::IQueue;
using como::util::concurrent::CArrayBlockingQueue;

static AutoPtr<IInterface> Box(
    /* [in] */ const char* text)
{
    return CoreUtils::Box(String(text));
}

static String TextOf(
    /* [in] */ IInterface* obj)
{
    String desc;
    if (nullptr == obj) {
        return String("<nothing>");
    }
    IObject::Probe(obj)->ToString(desc);
    return desc;
}

static AutoPtr<IQueue> NewQueue(
    /* [in] */ Integer capacity)
{
    AutoPtr<IQueue> queue;
    CArrayBlockingQueue::New(capacity, IID_IQueue, (IInterface**)&queue);
    return queue;
}

static AutoPtr<IQueue> NewFullQueue()
{
    AutoPtr<IQueue> queue = NewQueue(1);
    Boolean changed = false;
    EXPECT_EQ(NOERROR, queue->Offer(Box("taken"), &changed));
    EXPECT_TRUE(changed);
    return queue;
}

static AutoPtr<IArrayList> NewListOf(
    /* [in] */ Integer howMany,
    /* [in] */ Boolean withNothingAtTheEnd)
{
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    for (Integer i = 0; i < howMany; i++) {
        EXPECT_EQ(NOERROR, list->Add(Box("e")));
    }
    if (withNothingAtTheEnd) {
        EXPECT_EQ(NOERROR, list->Add(nullptr));
    }
    return list;
}

/**
 * Putting in: Add answers true when Offer says it went in, which is all it
 * adds to Offer itself.
 */
TEST(AbstractQueueTest, WhatPuttingInAnswersWhenItGoesIn)
{
    AutoPtr<IQueue> queue = NewQueue(20);
    ASSERT_TRUE(nullptr != queue.Get());

    Boolean changed = false;
    EXPECT_EQ(NOERROR, queue->Add(Box("two"), &changed));
    EXPECT_TRUE(changed);

    // And it is the same call without asking for the answer.
    EXPECT_EQ(NOERROR, queue->Add(Box("three")));

    Integer size = -1;
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(2, size);
}

/**
 * Putting in when there is no room: java's AbstractQueue answers
 * IllegalStateException there, which is what the "fails" half of the contract
 * says of a queue that is full.
 */
TEST(AbstractQueueTest, WhatPuttingInAnswersWhenThereIsNoRoom)
{
    AutoPtr<IQueue> queue = NewFullQueue();

    Boolean changed = true;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, queue->Add(Box("one"), &changed));

    // What was in it is left alone.
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, queue->Peek(head));
    EXPECT_STREQ("taken", TextOf(head).string());
}

/**
 * Putting in a null handle: the answer is the one Offer gave, which is
 * NullPointerException for a queue that refuses it - not IllegalStateException
 * and not "it went in". Reading what Offer answered, rather than a flag that it
 * never wrote, is the whole of this case.
 */
TEST(AbstractQueueTest, WhatPuttingInAnswersForANullHandle)
{
    AutoPtr<IQueue> queue = NewQueue(20);

    Boolean changed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Add(nullptr, &changed));

    // The same queue refuses it through Offer itself, so the two agree.
    changed = true;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Offer(nullptr, &changed));

    // And a queue with no room refuses it the same way rather than answering
    // that there was no room.
    AutoPtr<IQueue> full = NewFullQueue();
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, full->Add(nullptr, &changed));

    // Nothing went in on the way.
    Integer size = -1;
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Taking out: Remove answers what Poll handed out, and NoSuchElementException
 * when Poll handed out nothing. Element is the same over Peek.
 */
TEST(AbstractQueueTest, WhatTakingOutAndLookingAtTheHeadAnswer)
{
    AutoPtr<IQueue> queue = NewQueue(20);
    EXPECT_EQ(NOERROR, queue->Offer(Box("one")));

    IInterface* taken = nullptr;
    EXPECT_EQ(NOERROR, queue->Remove(&taken));
    EXPECT_STREQ("one", TextOf(taken).string());

    // Now there is nothing left to take out.
    taken = Box("something");
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, queue->Remove(&taken));

    AutoPtr<IInterface> head = Box("something");
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, queue->Element(head));

    // And with something in it again, both answer.
    EXPECT_EQ(NOERROR, queue->Offer(Box("two")));
    EXPECT_EQ(NOERROR, queue->Element(head));
    EXPECT_STREQ("two", TextOf(head).string());
}

/**
 * Putting in a whole gathering: nothing at all, and the queue itself, are
 * refused before anything is asked of the elements.
 */
TEST(AbstractQueueTest, WhatPuttingInAGatheringAnswersForNothingAndForItself)
{
    AutoPtr<IQueue> queue = NewQueue(20);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ICollection::Probe(queue)->AddAll(nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            ICollection::Probe(queue)->AddAll(ICollection::Probe(queue)));

    Integer size = -1;
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Putting in a gathering that holds a null handle: java answers
 * NullPointerException, and says outright that some of them may have gone in
 * before it - what went in stays in.
 */
TEST(AbstractQueueTest, WhatPuttingInAGatheringAnswersWhenOneOfThemIsNothing)
{
    // The first of them is already refused, so nothing goes in.
    AutoPtr<IQueue> queue = NewQueue(20);
    AutoPtr<IArrayList> allNothing;
    CArrayList::New(IID_IArrayList, (IInterface**)&allNothing);
    for (Integer i = 0; i < 20; i++) {
        EXPECT_EQ(NOERROR, allNothing->Add(nullptr));
    }
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            ICollection::Probe(queue)->AddAll(ICollection::Probe(allNothing)));

    Integer size = -1;
    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);

    // The ones before it did go in, and they stay in.
    AutoPtr<IQueue> another = NewQueue(20);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            ICollection::Probe(another)->AddAll(ICollection::Probe(NewListOf(19, true))));

    AutoPtr<ICollection> anotherAsCollection = ICollection::Probe(another);
    EXPECT_EQ(NOERROR, anotherAsCollection->GetSize(size));
    EXPECT_EQ(19, size);
}

/**
 * Putting in a gathering when there is no room: the answer is the one Add
 * gave, which is IllegalStateException for a queue that is full.
 */
TEST(AbstractQueueTest, WhatPuttingInAGatheringAnswersWhenThereIsNoRoom)
{
    AutoPtr<IQueue> queue = NewFullQueue();

    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION,
            ICollection::Probe(queue)->AddAll(ICollection::Probe(NewListOf(20, false))));
}

/**
 * Taking everything out: Clear takes out until there is nothing left to take
 * out, which is what java's AbstractQueue does with Poll.
 */
TEST(AbstractQueueTest, WhatTakingEverythingOutDoes)
{
    AutoPtr<IQueue> queue = NewQueue(20);
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->AddAll(ICollection::Probe(NewListOf(3, false))));

    AutoPtr<ICollection> asCollection = ICollection::Probe(queue);
    Integer size = -1;
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(3, size);

    EXPECT_EQ(NOERROR, asCollection->Clear());
    EXPECT_EQ(NOERROR, asCollection->GetSize(size));
    EXPECT_EQ(0, size);

    // And nothing more is asked of it once it is empty.
    EXPECT_EQ(NOERROR, asCollection->Clear());
}
