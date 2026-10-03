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
#include "como.util.concurrent.CConcurrentLinkedQueue.h"
#include "como.util.concurrent.IConcurrentLinkedQueue.h"
#include "como.util.ICollection.h"
#include "como.util.IIterator.h"
#include <comosp.h>
#include <comotypes.h>
#include <test/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::IID_ICharSequence;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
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
