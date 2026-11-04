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

#include "como.core.ICharSequence.h"
#include "como.core.IInteger.h"
#include "como.util.CArrayList.h"
#include "como.util.CPriorityQueue.h"
#include "como.util.ICollection.h"
#include "como.util.IComparator.h"
#include "como.util.IIterator.h"
#include "como.core.IComparable.h"
#include <como/core/SyncObject.h>
#include <como/util/AbstractList.h>
#include "como.util.IQueue.h"
#include "libcore.h"
#include "como/core/CoreUtils.h"
#include "como/core/StringUtils.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <initializer_list>
#include <string>
#include <vector>

using namespace como;
using como::core::CoreUtils;
using como::core::E_CLASS_CAST_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::ICharSequence;
using como::core::IInteger;
using como::core::StringUtils;
using como::util::CArrayList;
using como::util::CPriorityQueue;
using como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::ICollection;
using como::util::IComparator;
using como::util::IID_ICollection;
using como::util::IID_IQueue;
using como::util::IIterator;
using como::util::IQueue;
using como::core::IComparable;
using como::util::IID_IList;
using como::core::IID_IIterable;
using como::core::IID_IComparable;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;

static AutoPtr<IInterface> Box(
    /* [in] */ Integer value)
{
    return CoreUtils::Box(value);
}

static Integer Unbox(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(IInteger::Probe(obj));
}

/** The text an element of the queue stands for, as C++ text. */
static std::string TextOf(
    /* [in] */ IInterface* obj)
{
    String text = CoreUtils::Unbox(ICharSequence::Probe(obj));
    const char* bytes = text.string();
    return (nullptr == bytes) ? std::string() : std::string(bytes);
}

static AutoPtr<IQueue> NewQueue()
{
    AutoPtr<IQueue> queue;
    EXPECT_EQ(NOERROR, CPriorityQueue::New(IID_IQueue, (IInterface**)&queue));
    return queue;
}

static AutoPtr<IQueue> NewQueue(
    /* [in] */ Integer room)
{
    AutoPtr<IQueue> queue;
    EXPECT_EQ(NOERROR, CPriorityQueue::New(room, IID_IQueue, (IInterface**)&queue));
    return queue;
}

static AutoPtr<IQueue> NewQueue(
    /* [in] */ Integer room,
    /* [in] */ IComparator* rule)
{
    AutoPtr<IQueue> queue;
    EXPECT_EQ(NOERROR, CPriorityQueue::New(room, rule, IID_IQueue, (IInterface**)&queue));
    return queue;
}

static AutoPtr<ICollection> NewList(
    /* [in] */ std::initializer_list<Integer> values)
{
    AutoPtr<ICollection> list;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_ICollection, (IInterface**)&list));
    for (Integer value : values) {
        EXPECT_EQ(NOERROR, list->Add(Box(value)));
    }
    return list;
}

static AutoPtr<ICollection> NewTexts(
    /* [in] */ std::initializer_list<const char*> values)
{
    AutoPtr<ICollection> list;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_ICollection, (IInterface**)&list));
    for (const char* value : values) {
        EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(value)));
    }
    return list;
}

static Integer SizeOf(
    /* [in] */ IQueue* queue)
{
    Integer size = -1;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetSize(size));
    return size;
}

/** Everything the walk hands over, in the order the heap keeps it. */
static std::vector<Integer> Walk(
    /* [in] */ AutoPtr<IIterator> it)
{
    std::vector<Integer> seen;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        if (nullptr == obj.Get()) {
            return seen;
        }
        seen.push_back(Unbox(obj));
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    return seen;
}

static std::vector<Integer> HeapOrderOf(
    /* [in] */ IQueue* queue)
{
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue)->GetIterator(it));
    return Walk(it);
}

/** Everything it holds, taken out by the order, least first. */
static std::vector<Integer> DrainAll(
    /* [in] */ IQueue* queue)
{
    std::vector<Integer> seen;
    while (true) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, queue->Poll(obj));
        if (nullptr == obj.Get()) {
            return seen;
        }
        seen.push_back(Unbox(obj));
    }
}

static std::vector<std::string> DrainTexts(
    /* [in] */ IQueue* queue)
{
    std::vector<std::string> seen;
    while (true) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, queue->Poll(obj));
        if (nullptr == obj.Get()) {
            return seen;
        }
        seen.push_back(TextOf(obj));
    }
}

TEST(PriorityQueueTest, TestIsRegisteredAsAQueueAndACollection)
{
    AutoPtr<IQueue> queue = NewQueue();
    ASSERT_NE(nullptr, queue.Get());

    EXPECT_NE(nullptr, ICollection::Probe(queue.Get()));
}

TEST(PriorityQueueTest, TestTheRoomItIsAskedForMustBeAtLeastOne)
{
    AutoPtr<IQueue> one = NewQueue(1);
    ASSERT_NE(nullptr, one.Get());
    EXPECT_EQ(0, SizeOf(one.Get()));

    // java refuses a room of nothing and a room less than nothing alike.
    AutoPtr<IQueue> refused;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CPriorityQueue::New(0, IID_IQueue, (IInterface**)&refused));
    EXPECT_EQ(nullptr, refused.Get());
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CPriorityQueue::New(-1, IID_IQueue, (IInterface**)&refused));
    EXPECT_EQ(nullptr, refused.Get());
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CPriorityQueue::New(0, nullptr, IID_IQueue, (IInterface**)&refused));
    EXPECT_EQ(nullptr, refused.Get());
}

TEST(PriorityQueueTest, TestAQueueOfACollection)
{
    AutoPtr<ICollection> source = NewList({5, 4, 3, 2, 1});

    AutoPtr<IQueue> queue;
    EXPECT_EQ(NOERROR, CPriorityQueue::New(source, IID_IQueue, (IInterface**)&queue));
    ASSERT_NE(nullptr, queue.Get());

    // The whole of the collection is laid out as it stands and only then made
    // into a heap, which is not the heap that letting them in one at a time
    // leaves behind - the two layouts below say which one was done.
    EXPECT_EQ((std::vector<Integer>{1, 2, 3, 5, 4}), HeapOrderOf(queue.Get()));
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, queue->Peek(head));
    EXPECT_EQ(1, Unbox(head));
    EXPECT_EQ((std::vector<Integer>{1, 2, 3, 4, 5}), DrainAll(queue.Get()));

    AutoPtr<IQueue> refused;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            CPriorityQueue::New((ICollection*)nullptr, IID_IQueue, (IInterface**)&refused));
    EXPECT_EQ(nullptr, refused.Get());
}

TEST(PriorityQueueTest, TestTheOrderOneAtATimeLeaves)
{
    AutoPtr<IQueue> queue = NewQueue();
    for (Integer value : {5, 4, 3, 2, 1}) {
        Boolean changed = false;
        EXPECT_EQ(NOERROR, queue->Add(Box(value), &changed));
        EXPECT_TRUE(changed);
    }

    // A different layout from the one the same elements take when they come
    // in as a collection, though what comes out is the same.
    EXPECT_EQ((std::vector<Integer>{1, 2, 4, 5, 3}), HeapOrderOf(queue.Get()));
    EXPECT_EQ((std::vector<Integer>{1, 2, 3, 4, 5}), DrainAll(queue.Get()));
}

TEST(PriorityQueueTest, TestNothingIsHeldAsAnElement)
{
    AutoPtr<IQueue> queue = NewQueue();
    Boolean changed = false;

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Add(nullptr, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, queue->Offer(nullptr, &changed));
    EXPECT_EQ(0, SizeOf(queue.Get()));

    // What is asked whether it is here answers no for a null handle, as java
    // does with these two calls.
    AutoPtr<ICollection> collection = ICollection::Probe(queue.Get());
    Boolean present = true;
    EXPECT_EQ(NOERROR, collection->Contains(nullptr, present));
    EXPECT_FALSE(present);
    changed = true;
    EXPECT_EQ(NOERROR, collection->Remove(nullptr, &changed));
    EXPECT_FALSE(changed);
}

TEST(PriorityQueueTest, TestWhatAnEmptyQueueAnswers)
{
    AutoPtr<IQueue> queue = NewQueue();

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, queue->Peek(head));
    EXPECT_EQ(nullptr, head.Get());
    EXPECT_EQ(NOERROR, queue->Poll(head));
    EXPECT_EQ(nullptr, head.Get());

    // The other family answers a failure rather than a null handle.
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, queue->Element(head));
    EXPECT_EQ(nullptr, head.Get());
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, queue->Remove());
    EXPECT_EQ(0, SizeOf(queue.Get()));
}

TEST(PriorityQueueTest, TestAnElementThatCannotBeOrderedIsRefused)
{
    AutoPtr<IQueue> queue = NewQueue();

    // Against itself, which is where java casts it to Comparable.
    AutoPtr<ICollection> notOrderable = NewList({});
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, queue->Add(notOrderable, nullptr));
    EXPECT_EQ(0, SizeOf(queue.Get()));

    // Against what is already held.
    EXPECT_EQ(NOERROR, queue->Add(Box(1), nullptr));
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, queue->Add(notOrderable, nullptr));
    EXPECT_EQ(1, SizeOf(queue.Get()));
    EXPECT_EQ((std::vector<Integer>{1}), HeapOrderOf(queue.Get()));
}

TEST(PriorityQueueTest, TestARuleOfItsOwnOrdersIt)
{
    AutoPtr<IComparator> rule = StringUtils::GetStringCASE_INSENSITIVE_ORDER();
    ASSERT_NE(nullptr, rule.Get());

    AutoPtr<IQueue> queue = NewQueue(11, rule.Get());
    ASSERT_NE(nullptr, queue.Get());
    for (const char* text : {"b", "A", "c", "a", "B"}) {
        EXPECT_EQ(NOERROR, queue->Add(CoreUtils::Box(text), nullptr));
    }

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, queue->Peek(head));
    EXPECT_EQ(std::string("A"), TextOf(head));

    // Under this rule "A" and "a" are the same, so the layout is the one the
    // heap keeps rather than the one a sort would give.
    EXPECT_EQ((std::vector<std::string>{"A", "a", "b", "B", "c"}),
            DrainTexts(queue.Get()));
}

TEST(PriorityQueueTest, TestAQueueOfACollectionUnderARule)
{
    AutoPtr<IComparator> rule = StringUtils::GetStringCASE_INSENSITIVE_ORDER();
    AutoPtr<ICollection> source = NewTexts({"pear", "Apple", "fig"});

    AutoPtr<IQueue> queue;
    EXPECT_EQ(NOERROR, CPriorityQueue::New(source, rule.Get(), IID_IQueue,
            (IInterface**)&queue));
    ASSERT_NE(nullptr, queue.Get());
    EXPECT_EQ(3, SizeOf(queue.Get()));
    EXPECT_EQ((std::vector<std::string>{"Apple", "fig", "pear"}),
            DrainTexts(queue.Get()));

    AutoPtr<IQueue> refused;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            CPriorityQueue::New((ICollection*)nullptr, rule.Get(), IID_IQueue,
                    (IInterface**)&refused));
    EXPECT_EQ(nullptr, refused.Get());
}

TEST(PriorityQueueTest, TestAWalkGoesOverTheHeapAndTakesOutWhatItHanded)
{
    AutoPtr<ICollection> source = NewList({5, 3, 1, 4, 2});
    AutoPtr<IQueue> queue;
    ASSERT_EQ(NOERROR, CPriorityQueue::New(source, IID_IQueue, (IInterface**)&queue));

    EXPECT_EQ((std::vector<Integer>{1, 2, 5, 4, 3}), HeapOrderOf(queue.Get()));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetIterator(it));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(1, Unbox(obj));
    EXPECT_EQ(NOERROR, it->Remove());
    EXPECT_EQ(4, SizeOf(queue.Get()));
    Boolean present = true;
    EXPECT_EQ(NOERROR, ICollection::Probe(queue.Get())->Contains(Box(1), present));
    EXPECT_FALSE(present);
    EXPECT_EQ((std::vector<Integer>{2, 3, 5, 4}), HeapOrderOf(queue.Get()));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, it->Remove());
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(2, Unbox(obj));

    // A change that is not the walk's own is refused by it, whether the walk
    // is asked for what comes next or for what it handed to be taken out.
    EXPECT_EQ(NOERROR, queue->Add(Box(6), nullptr));
    EXPECT_EQ(E_CONCURRENT_MODIFICATION_EXCEPTION, it->Next(obj));
    EXPECT_EQ(E_CONCURRENT_MODIFICATION_EXCEPTION, it->Remove());
}

TEST(PriorityQueueTest, TestRemoveByValueTakesOutOneOfThem)
{
    AutoPtr<ICollection> source = NewList({2, 1, 2, 3});
    AutoPtr<IQueue> queue;
    ASSERT_EQ(NOERROR, CPriorityQueue::New(source, IID_IQueue, (IInterface**)&queue));

    AutoPtr<ICollection> collection = ICollection::Probe(queue.Get());
    Boolean changed = false;
    EXPECT_EQ(NOERROR, collection->Remove(Box(2), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(3, SizeOf(queue.Get()));
    EXPECT_EQ((std::vector<Integer>{1, 3, 2}), HeapOrderOf(queue.Get()));

    changed = true;
    EXPECT_EQ(NOERROR, collection->Remove(Box(9), &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ((std::vector<Integer>{1, 3, 2}), HeapOrderOf(queue.Get()));
}

TEST(PriorityQueueTest, TestEmptyingItLeavesItEmpty)
{
    AutoPtr<ICollection> source = NewList({1, 2, 3});
    AutoPtr<IQueue> queue;
    ASSERT_EQ(NOERROR, CPriorityQueue::New(source, IID_IQueue, (IInterface**)&queue));

    EXPECT_EQ(NOERROR, ICollection::Probe(queue.Get())->Clear());
    EXPECT_EQ(0, SizeOf(queue.Get()));
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, queue->Peek(head));
    EXPECT_EQ(nullptr, head.Get());

    EXPECT_EQ(NOERROR, queue->Add(Box(9), nullptr));
    EXPECT_EQ(NOERROR, queue->Add(Box(7), nullptr));
    EXPECT_EQ((std::vector<Integer>{7, 9}), HeapOrderOf(queue.Get()));
}

TEST(PriorityQueueTest, TestAddAll)
{
    AutoPtr<IQueue> queue = NewQueue();
    AutoPtr<ICollection> collection = ICollection::Probe(queue.Get());
    AutoPtr<ICollection> more = NewList({3, 1, 2});
    Boolean changed = false;
    EXPECT_EQ(NOERROR, collection->AddAll(more, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ((std::vector<Integer>{1, 3, 2}), HeapOrderOf(queue.Get()));
    EXPECT_EQ((std::vector<Integer>{1, 2, 3}), DrainAll(queue.Get()));

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, collection->AddAll(nullptr, &changed));

    // java refuses a queue that is its own source with IllegalArgumentException,
    // and leaves it as it stands.
    EXPECT_EQ(NOERROR, queue->Add(Box(1), nullptr));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, collection->AddAll(collection, &changed));
    EXPECT_EQ(1, SizeOf(queue.Get()));
}

/*
 * What the next four cases hold was taken from java.util.PriorityQueue itself,
 * one operation at a time: what each step answered and what was left in the
 * queue afterwards are the answers it gave.
 */

TEST(PriorityQueueTest, TestAWalkOverRepeatsTakesOutTheOneItHanded)
{
    // Read as a heap, {2, 2, 1, 3} stands as 1, 2, 2, 3.
    AutoPtr<ICollection> source = NewList({2, 2, 1, 3});
    AutoPtr<IQueue> queue;
    ASSERT_EQ(NOERROR, CPriorityQueue::New(source, IID_IQueue, (IInterface**)&queue));

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetIterator(it));

    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(1, Unbox(obj));
    ASSERT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(2, Unbox(obj));

    // The second of the two 2s was handed over, and it is the one that goes,
    // even though the first of them stands earlier in the heap; taking out the
    // first element that is equal to what was handed over would leave 2 standing
    // where the walk is going and this step would answer 2 rather than 3.
    ASSERT_EQ(NOERROR, it->Remove());
    ASSERT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(3, Unbox(obj));

    ASSERT_EQ(NOERROR, it->Remove());
    ASSERT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(2, Unbox(obj));
    EXPECT_EQ(2, SizeOf(queue.Get()));
    EXPECT_EQ((std::vector<Integer>{1, 2}), DrainAll(queue.Get()));
}

TEST(PriorityQueueTest, TestAWalkOverThingsThatAreAllTheSame)
{
    AutoPtr<ICollection> source = NewList({1, 1, 1});
    AutoPtr<IQueue> queue;
    ASSERT_EQ(NOERROR, CPriorityQueue::New(source, IID_IQueue, (IInterface**)&queue));

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetIterator(it));

    // Each of the three is handed over once and taken out once, and then the
    // walk has nothing more to give rather than the same one again.
    AutoPtr<IInterface> obj;
    for (int i = 0; i < 3; i++) {
        ASSERT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(1, Unbox(obj));
        ASSERT_EQ(NOERROR, it->Remove());
    }
    EXPECT_EQ(0, SizeOf(queue.Get()));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));
    Boolean more = true;
    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);
}

TEST(PriorityQueueTest, TestWhatASiftUpPutsOutOfTheWalksReachIsHandedOverAtTheEnd)
{
    // Read as a heap, these stand as 1, 2, 9, 2, 3, 10, 11, 5, so the last
    // thing in the heap is 5 while the place just before it, 11, has 9 over it.
    AutoPtr<IQueue> queue = NewQueue();
    for (Integer value : {1, 2, 9, 2, 3, 10, 11, 5}) {
        ASSERT_EQ(NOERROR, queue->Add(Box(value), nullptr));
    }

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetIterator(it));

    AutoPtr<IInterface> obj;
    for (Integer expected : {1, 2, 9, 2, 3, 10, 11}) {
        ASSERT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(expected, Unbox(obj));
    }

    /*
     * Taking 11 out lifts 5 into a place the walk has already been past, so it
     * cannot be reached by walking on; java keeps it and hands it over once the
     * heap itself is exhausted, and this must answer 5 rather than nothing.
     */
    ASSERT_EQ(NOERROR, it->Remove());
    EXPECT_EQ(7, SizeOf(queue.Get()));

    // What it kept is no longer in the heap at all, yet the walk still has one
    // to hand over, and asking for one more to be taken out at this point is
    // refused because nothing has been handed over since the last removal.
    Boolean more = false;
    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_TRUE(more);
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    ASSERT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(5, Unbox(obj));
    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));
    EXPECT_EQ((std::vector<Integer>{1, 2, 2, 3, 5, 9, 10}), DrainAll(queue.Get()));
}

TEST(PriorityQueueTest, TestWhatTheWalkKeptTillLastCanBeTakenOutToo)
{
    AutoPtr<IQueue> queue = NewQueue();
    for (Integer value : {1, 2, 9, 2, 3, 10, 11, 5}) {
        ASSERT_EQ(NOERROR, queue->Add(Box(value), nullptr));
    }

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetIterator(it));

    AutoPtr<IInterface> obj;
    for (int i = 0; i < 7; i++) {
        ASSERT_EQ(NOERROR, it->Next(obj));
    }
    ASSERT_EQ(NOERROR, it->Remove());
    ASSERT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(5, Unbox(obj));

    // It is the 5 that was handed over that goes, wherever the sift up left it.
    ASSERT_EQ(NOERROR, it->Remove());
    EXPECT_EQ(6, SizeOf(queue.Get()));
    Boolean more = true;
    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, it->Remove());
    EXPECT_EQ((std::vector<Integer>{1, 2, 2, 3, 9, 10}), DrainAll(queue.Get()));
}

//---- B201: what the key's own equals refuses comes out of the ask ----------
//
// The place an element stands in is asked with the element's own equals: a
// key whose equals refuses makes the whole ask refuse. The key here refuses
// on purpose, and its compare is a standing order (so the queue itself can
// hold it); only the equals is armed.

namespace {

class RefusingKey201
    : public como::util::AbstractList
    , public como::core::IComparable
{
public:
    COMO_INTERFACE_DECL();

    // Only the equals is armed: the compare is a standing order, so the
    // queue itself can hold the key and keep it in order.
    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode CompareTo(
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override
    {
        result = -1;
        return NOERROR;
    }

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [out] */ AutoPtr<como::util::IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<como::util::IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_3(RefusingKey201, como::util::AbstractList, IList,
        IIterable, IComparable);

}  // namespace

TEST(PriorityQueueTest, WhatTheKeysOwnEqualsRefusesComesOutOfContains)
{
    AutoPtr<IQueue> queue = NewQueue();
    ASSERT_TRUE(nullptr != queue.Get());
    AutoPtr<IInterface> in = static_cast<IInterface*>(static_cast<como::util::IList*>(new RefusingKey201()));
    AutoPtr<IInterface> other = static_cast<IInterface*>(static_cast<como::util::IList*>(new RefusingKey201()));
    Boolean changed = false;
    ASSERT_EQ(NOERROR, queue->Offer(in.Get(), &changed));
    ASSERT_TRUE(changed);

    Boolean there = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            ICollection::Probe(queue.Get())->Contains(other.Get(), there));
}
