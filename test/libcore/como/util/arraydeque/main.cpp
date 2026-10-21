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

#include "como.core.IInteger.h"
#include "como.util.CArrayDeque.h"
#include "como.util.CArrayList.h"
#include "como.util.ICollection.h"
#include "como.util.IDeque.h"
#include "como.util.IIterator.h"
#include "como.util.IQueue.h"
#include "libcore.h"
#include "como/core/CoreUtils.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <initializer_list>
#include <vector>

using namespace como;
using como::core::CoreUtils;
using como::core::IInteger;
using como::util::CArrayDeque;
using como::util::CArrayList;
using como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::ICollection;
using como::util::IDeque;
using como::util::IID_ICollection;
using como::util::IID_IDeque;
using como::util::IID_IQueue;
using como::util::IIterator;
using como::util::IQueue;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;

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

static AutoPtr<IDeque> NewDeque()
{
    AutoPtr<IDeque> deque;
    EXPECT_EQ(NOERROR, CArrayDeque::New(IID_IDeque, (IInterface**)&deque));
    return deque;
}

static AutoPtr<IDeque> NewDeque(
    /* [in] */ Integer room)
{
    AutoPtr<IDeque> deque;
    EXPECT_EQ(NOERROR, CArrayDeque::New(room, IID_IDeque, (IInterface**)&deque));
    return deque;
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

static Integer SizeOf(
    /* [in] */ IDeque* deque)
{
    Integer size = -1;
    EXPECT_EQ(NOERROR, deque->GetSize(size));
    return size;
}

/** Everything the walk hands over, in the order it hands it over. */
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

static std::vector<Integer> ContentsOf(
    /* [in] */ IDeque* deque)
{
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, deque->GetIterator(it));
    return Walk(it);
}

static std::vector<Integer> DescendingContentsOf(
    /* [in] */ IDeque* deque)
{
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, deque->GetDescendingIterator(it));
    return Walk(it);
}

/** Everything it holds, taken out at the head until there is nothing left. */
static std::vector<Integer> PollAll(
    /* [in] */ IDeque* deque)
{
    std::vector<Integer> seen;
    while (true) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, deque->PollFirst(obj));
        if (nullptr == obj.Get()) {
            return seen;
        }
        seen.push_back(Unbox(obj));
    }
}

TEST(ArrayDequeTest, TestIsRegisteredAsADequeAndACollection)
{
    AutoPtr<IDeque> deque = NewDeque();
    ASSERT_NE(nullptr, deque.Get());

    // One deque answers all three faces: two ends, a queue, a collection.
    EXPECT_NE(nullptr, IQueue::Probe(deque.Get()));
    EXPECT_NE(nullptr, ICollection::Probe(deque.Get()));
}

TEST(ArrayDequeTest, TestTheRoomItIsAskedFor)
{
    // Whatever room it is asked for, a new deque holds nothing.
    for (Integer room : {0, 1, 8, 100}) {
        AutoPtr<IDeque> deque = NewDeque(room);
        ASSERT_NE(nullptr, deque.Get());
        EXPECT_EQ(0, SizeOf(deque.Get()));
        AutoPtr<IInterface> head;
        EXPECT_EQ(NOERROR, deque->PeekFirst(head));
        EXPECT_EQ(nullptr, head.Get());
    }

    // The number is only a hint of the room wanted, so a number less than
    // nothing is no hint at all: an empty deque it is, and one that grows as
    // any other, which is what java's own ArrayDeque(int) makes of it.
    for (Integer room : {-1, -100}) {
        AutoPtr<IDeque> deque = NewDeque(room);
        ASSERT_NE(nullptr, deque.Get());
        EXPECT_EQ(0, SizeOf(deque.Get()));
        EXPECT_EQ(NOERROR, deque->AddLast(Box(1)));
        EXPECT_EQ(1, SizeOf(deque.Get()));
    }
}

TEST(ArrayDequeTest, TestADequeOfACollection)
{
    AutoPtr<ICollection> source = NewList({5, 6, 7});

    AutoPtr<IDeque> deque;
    EXPECT_EQ(NOERROR, CArrayDeque::New(source, IID_IDeque, (IInterface**)&deque));
    ASSERT_NE(nullptr, deque.Get());
    EXPECT_EQ((std::vector<Integer>{5, 6, 7}), ContentsOf(deque.Get()));

    // What is not there to copy from is refused, as java answers
    // NullPointerException for it.
    AutoPtr<IDeque> refused;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            CArrayDeque::New((ICollection*)nullptr, IID_IDeque, (IInterface**)&refused));
    EXPECT_EQ(nullptr, refused.Get());
}

TEST(ArrayDequeTest, TestAnElementGoesInAndComesOutAtEitherEnd)
{
    AutoPtr<IDeque> deque = NewDeque();

    Boolean changed = false;
    EXPECT_EQ(NOERROR, deque->AddFirst(Box(1)));
    EXPECT_EQ(NOERROR, deque->AddLast(Box(2)));
    EXPECT_EQ(NOERROR, deque->Push(Box(0)));
    EXPECT_EQ(NOERROR, deque->Add(Box(3), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, deque->OfferFirst(Box(-1), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, deque->OfferLast(Box(4), &changed));
    EXPECT_TRUE(changed);

    EXPECT_EQ(6, SizeOf(deque.Get()));
    EXPECT_EQ((std::vector<Integer>{-1, 0, 1, 2, 3, 4}), ContentsOf(deque.Get()));
    EXPECT_EQ((std::vector<Integer>{4, 3, 2, 1, 0, -1}), DescendingContentsOf(deque.Get()));

    AutoPtr<IInterface> first;
    AutoPtr<IInterface> last;
    EXPECT_EQ(NOERROR, deque->GetFirst(first));
    EXPECT_EQ(-1, Unbox(first));
    EXPECT_EQ(NOERROR, deque->GetLast(last));
    EXPECT_EQ(4, Unbox(last));

    // What comes out at one end is what went in at the other.
    AutoPtr<IInterface> taken;
    EXPECT_EQ(NOERROR, deque->PollFirst(taken));
    EXPECT_EQ(-1, Unbox(taken));
    EXPECT_EQ(NOERROR, deque->PollLast(taken));
    EXPECT_EQ(4, Unbox(taken));
    EXPECT_EQ((std::vector<Integer>{0, 1, 2, 3}), ContentsOf(deque.Get()));

    // The two calls that answer a null handle answer the same element as the
    // two that answer a failure.
    EXPECT_EQ(NOERROR, deque->PeekFirst(taken));
    EXPECT_EQ(0, Unbox(taken));
    EXPECT_EQ(NOERROR, deque->Peek(taken));
    EXPECT_EQ(0, Unbox(taken));
    EXPECT_EQ(NOERROR, deque->Element(taken));
    EXPECT_EQ(0, Unbox(taken));
}

TEST(ArrayDequeTest, TestNothingIsHeldAsAnElement)
{
    AutoPtr<IDeque> deque = NewDeque();
    Boolean changed = true;

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->Add(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->AddFirst(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->AddLast(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->Push(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->Offer(nullptr));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->OfferFirst(nullptr, &changed));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, deque->OfferLast(nullptr, &changed));
    EXPECT_EQ(0, SizeOf(deque.Get()));

    // What is asked whether it is here answers no for a null handle rather
    // than failing, which is what java does with these calls too.
    Boolean present = true;
    EXPECT_EQ(NOERROR, deque->Contains(nullptr, present));
    EXPECT_FALSE(present);
    EXPECT_EQ(NOERROR, deque->RemoveFirstOccurrence(nullptr, &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, deque->RemoveLastOccurrence(nullptr, &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, ICollection::Probe(deque.Get())->Remove(nullptr, &changed));
    EXPECT_FALSE(changed);
}

TEST(ArrayDequeTest, TestWhatAnEmptyDequeAnswers)
{
    AutoPtr<IDeque> deque = NewDeque();

    AutoPtr<IInterface> head;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->GetFirst(head));
    EXPECT_EQ(nullptr, head.Get());
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->GetLast(head));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->Element(head));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->Pop(head));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->Remove());
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->RemoveFirst());
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, deque->RemoveLast());

    // The other family answers a null handle instead of failing.
    EXPECT_EQ(NOERROR, deque->Peek(head));
    EXPECT_EQ(nullptr, head.Get());
    EXPECT_EQ(NOERROR, deque->PeekFirst(head));
    EXPECT_EQ(nullptr, head.Get());
    EXPECT_EQ(NOERROR, deque->PeekLast(head));
    EXPECT_EQ(NOERROR, deque->Poll(head));
    EXPECT_EQ(nullptr, head.Get());
    EXPECT_EQ(NOERROR, deque->PollFirst(head));
    EXPECT_EQ(NOERROR, deque->PollLast(head));
    EXPECT_EQ(0, SizeOf(deque.Get()));
}

TEST(ArrayDequeTest, TestTakingOutByValueHappensAtTheEndAskedFor)
{
    AutoPtr<ICollection> source = NewList({1, 2, 1, 3, 1});
    AutoPtr<IDeque> deque;
    ASSERT_EQ(NOERROR, CArrayDeque::New(source, IID_IDeque, (IInterface**)&deque));

    AutoPtr<ICollection> collection = ICollection::Probe(deque.Get());
    Boolean present = false;
    EXPECT_EQ(NOERROR, deque->Contains(Box(2), present));
    EXPECT_TRUE(present);
    EXPECT_EQ(NOERROR, deque->Contains(Box(9), present));
    EXPECT_FALSE(present);

    // From the head of what is held, and from its end.
    Boolean changed = false;
    EXPECT_EQ(NOERROR, deque->RemoveFirstOccurrence(Box(1), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ((std::vector<Integer>{2, 1, 3, 1}), ContentsOf(deque.Get()));
    EXPECT_EQ(NOERROR, deque->RemoveLastOccurrence(Box(1), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ((std::vector<Integer>{2, 1, 3}), ContentsOf(deque.Get()));
    EXPECT_EQ(NOERROR, deque->RemoveFirstOccurrence(Box(9), &changed));
    EXPECT_FALSE(changed);

    // What went in at the tail comes out of it, and the other way round.
    AutoPtr<IInterface> taken;
    EXPECT_EQ(NOERROR, deque->RemoveLast(&taken));
    EXPECT_EQ(3, Unbox(taken));
    EXPECT_EQ(NOERROR, deque->RemoveFirst(&taken));
    EXPECT_EQ(2, Unbox(taken));
    EXPECT_EQ((std::vector<Integer>{1}), ContentsOf(deque.Get()));
}

TEST(ArrayDequeTest, TestAWalkGoesBothWays)
{
    AutoPtr<ICollection> source = NewList({1, 2, 3});
    AutoPtr<IDeque> deque;
    ASSERT_EQ(NOERROR, CArrayDeque::New(source, IID_IDeque, (IInterface**)&deque));

    EXPECT_EQ((std::vector<Integer>{1, 2, 3}), ContentsOf(deque.Get()));
    EXPECT_EQ((std::vector<Integer>{3, 2, 1}), DescendingContentsOf(deque.Get()));

    // Put in at the head, the walk from that head starts with it, and the
    // walk from the other end ends with it.
    EXPECT_EQ(NOERROR, deque->AddFirst(Box(0)));
    EXPECT_EQ((std::vector<Integer>{0, 1, 2, 3}), ContentsOf(deque.Get()));
    EXPECT_EQ((std::vector<Integer>{3, 2, 1, 0}), DescendingContentsOf(deque.Get()));
}

TEST(ArrayDequeTest, TestAWalkIsRefusedOnceTheDequeIsChanged)
{
    AutoPtr<ICollection> source = NewList({1, 2, 3});
    AutoPtr<IDeque> deque;
    ASSERT_EQ(NOERROR, CArrayDeque::New(source, IID_IDeque, (IInterface**)&deque));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, deque->GetIterator(it));
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(NOERROR, deque->AddLast(Box(9)));

    // The walk says there is more to hand over; the change is reported at the
    // moment the next one is asked for, which is where java reports it.
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_TRUE(hasNext);
    EXPECT_EQ(E_CONCURRENT_MODIFICATION_EXCEPTION, it->Next(obj));

    // Emptying it is a change like any other.
    AutoPtr<IIterator> second;
    EXPECT_EQ(NOERROR, deque->GetIterator(second));
    EXPECT_EQ(NOERROR, second->Next(obj));
    EXPECT_EQ(NOERROR, ICollection::Probe(deque.Get())->Clear());
    EXPECT_EQ(E_CONCURRENT_MODIFICATION_EXCEPTION, second->Next(obj));
}

TEST(ArrayDequeTest, TestAWalkTakesOutWhatItHanded)
{
    AutoPtr<ICollection> source = NewList({1, 2, 3, 4});
    AutoPtr<IDeque> deque;
    ASSERT_EQ(NOERROR, CArrayDeque::New(source, IID_IDeque, (IInterface**)&deque));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, deque->GetIterator(it));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(1, Unbox(obj));
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(2, Unbox(obj));
    EXPECT_EQ(NOERROR, it->Remove());
    EXPECT_EQ((std::vector<Integer>{1, 3, 4}), ContentsOf(deque.Get()));
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, it->Remove());
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(3, Unbox(obj));

    // A walk from the other end takes out what it handed too.
    AutoPtr<ICollection> other = NewList({1, 2, 3, 4});
    AutoPtr<IDeque> back;
    ASSERT_EQ(NOERROR, CArrayDeque::New(other, IID_IDeque, (IInterface**)&back));
    AutoPtr<IIterator> descending;
    EXPECT_EQ(NOERROR, back->GetDescendingIterator(descending));
    EXPECT_EQ(NOERROR, descending->Next(obj));
    EXPECT_EQ(4, Unbox(obj));
    EXPECT_EQ(NOERROR, descending->Remove());
    EXPECT_EQ((std::vector<Integer>{1, 2, 3}), ContentsOf(back.Get()));

    // What is taken out is the place the walk came to, not the first thing
    // equal to what stands there: [1, 2, 1, 3] walked to its third element
    // loses that one and not the head, which is what java's own walk does.
    AutoPtr<ICollection> sameTwice = NewList({1, 2, 1, 3});
    AutoPtr<IDeque> twice;
    ASSERT_EQ(NOERROR, CArrayDeque::New(sameTwice, IID_IDeque, (IInterface**)&twice));
    AutoPtr<IIterator> walk;
    EXPECT_EQ(NOERROR, twice->GetIterator(walk));
    EXPECT_EQ(NOERROR, walk->Next(obj));
    EXPECT_EQ(1, Unbox(obj));
    EXPECT_EQ(NOERROR, walk->Next(obj));
    EXPECT_EQ(2, Unbox(obj));
    EXPECT_EQ(NOERROR, walk->Next(obj));
    EXPECT_EQ(1, Unbox(obj));
    EXPECT_EQ(NOERROR, walk->Remove());
    EXPECT_EQ((std::vector<Integer>{1, 2, 3}), ContentsOf(twice.Get()));

    // Two of them, taken out as the walk moves on: [1, 2, 1, 3] loses both of
    // its ones and is left holding [2, 3].
    AutoPtr<ICollection> bothSource = NewList({1, 2, 1, 3});
    AutoPtr<IDeque> both;
    ASSERT_EQ(NOERROR, CArrayDeque::New(bothSource, IID_IDeque, (IInterface**)&both));
    AutoPtr<IIterator> moving;
    EXPECT_EQ(NOERROR, both->GetIterator(moving));
    EXPECT_EQ(NOERROR, moving->Next(obj));
    EXPECT_EQ(NOERROR, moving->Remove());
    EXPECT_EQ((std::vector<Integer>{2, 1, 3}), ContentsOf(both.Get()));
    EXPECT_EQ(NOERROR, moving->Next(obj));
    EXPECT_EQ(2, Unbox(obj));
    EXPECT_EQ(NOERROR, moving->Next(obj));
    EXPECT_EQ(1, Unbox(obj));
    EXPECT_EQ(NOERROR, moving->Remove());
    EXPECT_EQ((std::vector<Integer>{2, 3}), ContentsOf(both.Get()));

    // From the tail, the same: [1, 2, 1, 3, 1] hands over its last one first
    // and that is the one that goes.
    AutoPtr<ICollection> tailSource = NewList({1, 2, 1, 3, 1});
    AutoPtr<IDeque> fromTail;
    ASSERT_EQ(NOERROR, CArrayDeque::New(tailSource, IID_IDeque, (IInterface**)&fromTail));
    AutoPtr<IIterator> down;
    EXPECT_EQ(NOERROR, fromTail->GetDescendingIterator(down));
    EXPECT_EQ(NOERROR, down->Next(obj));
    EXPECT_EQ(1, Unbox(obj));
    EXPECT_EQ(NOERROR, down->Remove());
    EXPECT_EQ((std::vector<Integer>{1, 2, 1, 3}), ContentsOf(fromTail.Get()));
}

TEST(ArrayDequeTest, TestItGrowsAndKeepsTheOrder)
{
    AutoPtr<IDeque> deque = NewDeque(1);

    for (Integer i = 0;  i < 100;  i++) {
        if ((i & 1) == 0) {
            EXPECT_EQ(NOERROR, deque->AddLast(Box(i)));
        }
        else {
            EXPECT_EQ(NOERROR, deque->AddFirst(Box(i)));
        }
    }
    EXPECT_EQ(100, SizeOf(deque.Get()));

    // What went in at the head, last first, and then what went in at the tail.
    std::vector<Integer> expected;
    for (Integer i = 99;  i >= 1;  i -= 2) {
        expected.push_back(i);
    }
    for (Integer i = 0;  i < 100;  i += 2) {
        expected.push_back(i);
    }

    EXPECT_EQ(expected, ContentsOf(deque.Get()));
    EXPECT_EQ(expected, PollAll(deque.Get()));
    EXPECT_EQ(0, SizeOf(deque.Get()));
}

TEST(ArrayDequeTest, TestEmptyingItLeavesItEmpty)
{
    AutoPtr<ICollection> source = NewList({1, 2, 3});
    AutoPtr<IDeque> deque;
    ASSERT_EQ(NOERROR, CArrayDeque::New(source, IID_IDeque, (IInterface**)&deque));

    EXPECT_EQ(NOERROR, ICollection::Probe(deque.Get())->Clear());
    EXPECT_EQ(0, SizeOf(deque.Get()));
    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, deque->Peek(head));
    EXPECT_EQ(nullptr, head.Get());

    EXPECT_EQ(NOERROR, deque->AddFirst(Box(7)));
    EXPECT_EQ(NOERROR, deque->AddLast(Box(8)));
    EXPECT_EQ((std::vector<Integer>{7, 8}), ContentsOf(deque.Get()));
}

TEST(ArrayDequeTest, TestAddAll)
{
    AutoPtr<IDeque> deque = NewDeque(2);
    EXPECT_EQ(NOERROR, deque->AddLast(Box(1)));
    EXPECT_EQ(NOERROR, deque->AddLast(Box(2)));

    AutoPtr<ICollection> collection = ICollection::Probe(deque.Get());
    AutoPtr<ICollection> more = NewList({3, 4});
    Boolean changed = false;
    EXPECT_EQ(NOERROR, collection->AddAll(more, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ((std::vector<Integer>{1, 2, 3, 4}), ContentsOf(deque.Get()));

    // A collection holding nothing leaves it alone and says so.
    AutoPtr<ICollection> empty;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_ICollection, (IInterface**)&empty));
    EXPECT_EQ(NOERROR, collection->AddAll(empty, &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ((std::vector<Integer>{1, 2, 3, 4}), ContentsOf(deque.Get()));

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, collection->AddAll(nullptr, &changed));

    // java takes itself in by copying what it holds and walking that copy, so
    // what was held stands twice and the answer is
    // ConcurrentModificationException for the change the copy made, which is
    // what this one answers and leaves behind too.
    AutoPtr<ICollection> repeated = NewList({1, 2});
    AutoPtr<IDeque> self;
    ASSERT_EQ(NOERROR, CArrayDeque::New(repeated, IID_IDeque, (IInterface**)&self));
    AutoPtr<ICollection> itself = ICollection::Probe(self.Get());
    changed = false;
    EXPECT_EQ(E_CONCURRENT_MODIFICATION_EXCEPTION, itself->AddAll(itself, &changed));
    EXPECT_EQ((std::vector<Integer>{1, 2, 1, 2}), ContentsOf(self.Get()));
}
