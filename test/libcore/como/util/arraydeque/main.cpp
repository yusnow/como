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
#include <comoobj.h>
#include <comosp.h>
#include <cstdlib>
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

    // The change is reported by the ask that would have said there is more to
    // hand over, which is what the .cdl of IIterator promises: java's hasNext
    // answers true here and its next answers the change, so a for-each meets
    // the same exception one call earlier.
    Boolean hasNext = false;
    EXPECT_EQ(E_CONCURRENT_MODIFICATION_EXCEPTION, it->HasNext(hasNext));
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

TEST(ArrayDequeTest, AnEmptyDequeThatTakesItselfInIsToldNothingChanged)
{
    // java answers ConcurrentModificationException for the change its own copy
    // makes; a deque that holds nothing has nothing to put in, so its copy is
    // never walked and nothing is refused.
    AutoPtr<IDeque> deque = NewDeque();
    AutoPtr<ICollection> itself = ICollection::Probe(deque.Get());
    Boolean changed = true;
    EXPECT_EQ(NOERROR, itself->AddAll(itself, &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(0, SizeOf(deque.Get()));

    // The same once everything it held has been taken out again.
    EXPECT_EQ(NOERROR, deque->AddLast(Box(1)));
    EXPECT_EQ(NOERROR, itself->Clear());
    changed = true;
    EXPECT_EQ(NOERROR, itself->AddAll(itself, &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(0, SizeOf(deque.Get()));
}



//---- What java answers to a scripted run of a deque ----

/** The name java gives to what a call was refused with. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("NoSuchElementException");
    }
    if (ec == como::core::E_ILLEGAL_STATE_EXCEPTION) {
        return String("IllegalStateException");
    }
    if (ec == como::util::E_CONCURRENT_MODIFICATION_EXCEPTION) {
        return String("ConcurrentModificationException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    return String::Format("%d", ec);
}

/** Adds one answer to what has been answered so far, after a bar. */
static void AppendAnswer(
    /* [in, out] */ String& out,
    /* [in] */ const String& answer)
{
    if (out.GetLength() > 0) {
        out += String("|");
    }
    out += answer;
}

static void AppendDone(
    /* [in, out] */ String& out)
{
    AppendAnswer(out, String("-"));
}

static void AppendWhether(
    /* [in, out] */ String& out,
    /* [in] */ Boolean value)
{
    AppendAnswer(out, value ? String("true") : String("false"));
}

static void AppendNumber(
    /* [in, out] */ String& out,
    /* [in] */ Integer value)
{
    AppendAnswer(out, String::Format("%d", value));
}

/** What a call answered that was refused, or that it was done. */
static void AppendOutcome(
    /* [in, out] */ String& out,
    /* [in] */ ECode ec)
{
    if (FAILED(ec)) {
        AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
    }
    else {
        AppendDone(out);
    }
}

/** What one element says of itself, or ~ when there is none. */
static String TextOf(
    /* [in] */ IInterface* obj)
{
    return (nullptr == obj) ? String("~") : Object::ToString(obj);
}

/** What a call answered one element with, or why it was refused. */
static void AppendOne(
    /* [in, out] */ String& out,
    /* [in] */ ECode ec,
    /* [in] */ IInterface* obj)
{
    if (FAILED(ec)) {
        AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
    }
    else {
        AppendAnswer(out, TextOf(obj));
    }
}

/** A value written as a number, or ~ for the one that is not there. */
static AutoPtr<IInterface> BoxedIn(
    /* [in] */ const String& token)
{
    if (token.Equals("~")) {
        return nullptr;
    }
    return CoreUtils::Box(atoi(token.string()));
}

/** The collection the comma separated numbers stand for, ~ being nothing. */
static AutoPtr<ICollection> ListOf(
    /* [in] */ const String& tokens)
{
    AutoPtr<ICollection> list;
    CArrayList::New(IID_ICollection, (IInterface**)&list);
    Integer at = 0;
    while (at < tokens.GetLength()) {
        Integer comma = tokens.IndexOf(",", at);
        if (comma < 0) {
            comma = tokens.GetLength();
        }
        String one = tokens.Substring(at, comma);
        at = comma + 1;
        Boolean changed = false;
        list->Add(BoxedIn(one), &changed);
    }
    return list;
}

/** Everything a walk over it hands over, in the order it hands it over. */
static String WalkedBy(
    /* [in] */ IIterator* it)
{
    String seen;
    for (;;) {
        AutoPtr<IInterface> one;
        if (FAILED(it->Next(one))) {
            break;
        }
        if (seen.GetLength() > 0) {
            seen += String(".");
        }
        seen += TextOf(one);
    }
    return (seen.GetLength() == 0) ? String("-") : seen;
}

/** Everything its array holds, in the order it holds it. */
static String ArrayOf(
    /* [in] */ ICollection* collection)
{
    Array<IInterface*>* held = nullptr;
    ECode ec = collection->ToArray(&held);
    if (FAILED(ec) || (nullptr == held)) {
        if (nullptr != held) {
            delete held;
        }
        return String("!") + NameOfWhatWentWrong(ec);
    }
    Array<IInterface*> all = *held;
    delete held;

    String seen;
    for (Long i = 0;  i < all.GetLength();  i++) {
        if (seen.GetLength() > 0) {
            seen += String(".");
        }
        seen += TextOf(all[i]);
    }
    return (seen.GetLength() == 0) ? String("-") : seen;
}

/**
 * One scripted run over a deque, answered the way the java probe answers it:
 * one answer per step, separated by bars, from the same steps in the same
 * order.
 */
static String AskOfADeque(
    /* [in] */ const char* row)
{
    AutoPtr<IDeque> deque;
    AutoPtr<IIterator> it;
    String out;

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

        // The three ways of making one come first: they are the only steps
        // that can be asked when there is no deque at all.
        if (step.Equals("n")) {
            deque = nullptr;
            it = nullptr;
            ECode ec = CArrayDeque::New(IID_IDeque, (IInterface**)&deque);
            AppendOutcome(out, ec);
            continue;
        }
        if (step.StartsWith("nr:")) {
            deque = nullptr;
            it = nullptr;
            ECode ec = CArrayDeque::New(atoi(step.Substring(3, step.GetLength()).string()),
                    IID_IDeque, (IInterface**)&deque);
            AppendOutcome(out, ec);
            continue;
        }
        if (step.StartsWith("nc:")) {
            AutoPtr<ICollection> source = ListOf(step.Substring(3, step.GetLength()));
            deque = nullptr;
            it = nullptr;
            ECode ec = CArrayDeque::New(source, IID_IDeque, (IInterface**)&deque);
            AppendOutcome(out, ec);
            continue;
        }

        if (nullptr == deque.Get()) {
            AppendAnswer(out, String("!NullPointerException"));
            continue;
        }
        AutoPtr<ICollection> collection = ICollection::Probe(deque.Get());

        if (step.Equals("sz")) {
            Integer size = -1;
            ECode ec = collection->GetSize(size);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendNumber(out, size);
            }
        }
        else if (step.Equals("ie")) {
            Boolean empty = false;
            ECode ec = collection->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, empty);
            }
        }
        else if (step.Equals("cl")) {
            AppendOutcome(out, collection->Clear());
        }
        else if (step.Equals("ta")) {
            AppendAnswer(out, ArrayOf(collection.Get()));
        }
        else if (step.Equals("str")) {
            String text;
            ECode ec = IObject::Probe(deque.Get())->ToString(text);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, text);
            }
        }
        else if (step.Equals("it") || step.Equals("dit")) {
            AutoPtr<IIterator> walk;
            ECode ec = step.Equals("it") ? deque->GetIterator(walk)
                                         : deque->GetDescendingIterator(walk);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, WalkedBy(walk.Get()));
            }
        }
        else if (step.Equals("gf")) {
            AutoPtr<IInterface> one;
            ECode ec = deque->GetFirst(one);
            AppendOne(out, ec, one.Get());
        }
        else if (step.Equals("gl")) {
            AutoPtr<IInterface> one;
            ECode ec = deque->GetLast(one);
            AppendOne(out, ec, one.Get());
        }
        else if (step.Equals("pf")) {
            AutoPtr<IInterface> one;
            ECode ec = deque->PeekFirst(one);
            AppendOne(out, ec, one.Get());
        }
        else if (step.Equals("pl")) {
            AutoPtr<IInterface> one;
            ECode ec = deque->PeekLast(one);
            AppendOne(out, ec, one.Get());
        }
        else if (step.Equals("pe")) {
            AutoPtr<IInterface> one;
            ECode ec = deque->Peek(one);
            AppendOne(out, ec, one.Get());
        }
        else if (step.Equals("el")) {
            AutoPtr<IInterface> one;
            ECode ec = deque->Element(one);
            AppendOne(out, ec, one.Get());
        }
        else if (step.Equals("pof")) {
            AutoPtr<IInterface> one;
            ECode ec = deque->PollFirst(one);
            AppendOne(out, ec, one.Get());
        }
        else if (step.Equals("pol")) {
            AutoPtr<IInterface> one;
            ECode ec = deque->PollLast(one);
            AppendOne(out, ec, one.Get());
        }
        else if (step.Equals("po")) {
            AutoPtr<IInterface> one;
            ECode ec = deque->Poll(one);
            AppendOne(out, ec, one.Get());
        }
        else if (step.Equals("pop")) {
            AutoPtr<IInterface> one;
            ECode ec = deque->Pop(one);
            AppendOne(out, ec, one.Get());
        }
        else if (step.Equals("rf") || step.Equals("rl") || step.Equals("rm")) {
            IInterface* taken = nullptr;
            ECode ec = step.Equals("rf") ? deque->RemoveFirst(&taken)
                       : (step.Equals("rl") ? deque->RemoveLast(&taken)
                                            : deque->Remove(&taken));
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, TextOf(taken));
            }
            if (nullptr != taken) {
                taken->Release();
            }
        }
        else if (step.StartsWith("af:") || step.StartsWith("al:") || step.StartsWith("pu:")) {
            AutoPtr<IInterface> value = BoxedIn(step.Substring(3, step.GetLength()));
            ECode ec = step.StartsWith("af:") ? deque->AddFirst(value)
                       : (step.StartsWith("al:") ? deque->AddLast(value)
                                                 : deque->Push(value));
            AppendOutcome(out, ec);
        }
        else if (step.StartsWith("of:") || step.StartsWith("ol:") || step.StartsWith("o:")) {
            Boolean changed = false;
            ECode ec;
            if (step.StartsWith("of:")) {
                ec = deque->OfferFirst(BoxedIn(step.Substring(3, step.GetLength())), &changed);
            }
            else if (step.StartsWith("ol:")) {
                ec = deque->OfferLast(BoxedIn(step.Substring(3, step.GetLength())), &changed);
            }
            else {
                ec = deque->Offer(BoxedIn(step.Substring(2, step.GetLength())), &changed);
            }
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (step.StartsWith("ad:") || step.StartsWith("a:")) {
            Integer at = step.StartsWith("ad:") ? 3 : 2;
            String token = step.Substring(at, step.GetLength());
            AutoPtr<IInterface> value;
            if (token.Equals("d")) {
                value = (IInterface*)deque.Get();
            }
            else {
                value = BoxedIn(token);
            }
            Boolean changed = false;
            ECode ec = deque->Add(value, &changed);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (step.StartsWith("rfo:") || step.StartsWith("rlo:")) {
            Boolean changed = false;
            ECode ec = step.StartsWith("rfo:")
                    ? deque->RemoveFirstOccurrence(BoxedIn(step.Substring(4, step.GetLength())), &changed)
                    : deque->RemoveLastOccurrence(BoxedIn(step.Substring(4, step.GetLength())), &changed);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (step.StartsWith("rb:")) {
            Boolean changed = false;
            ECode ec = collection->Remove(BoxedIn(step.Substring(3, step.GetLength())), &changed);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (step.StartsWith("ct:")) {
            Boolean held = false;
            ECode ec = collection->Contains(BoxedIn(step.Substring(3, step.GetLength())), held);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, held);
            }
        }
        else if (step.StartsWith("aa:")) {
            String tokens = step.Substring(3, step.GetLength());
            Boolean changed = false;
            ECode ec;
            if (tokens.Equals("~")) {
                ec = collection->AddAll(nullptr, &changed);
            }
            else {
                AutoPtr<ICollection> source = ListOf(tokens);
                ec = collection->AddAll(source, &changed);
            }
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (step.Equals("aas")) {
            Boolean changed = false;
            ECode ec = collection->AddAll(collection, &changed);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (step.Equals("ifk") || step.Equals("idk")) {
            it = nullptr;
            ECode ec = step.Equals("ifk") ? deque->GetIterator(it)
                                          : deque->GetDescendingIterator(it);
            AppendOutcome(out, ec);
        }
        else if (step.Equals("in")) {
            if (nullptr == it.Get()) {
                AppendAnswer(out, String("!NullPointerException"));
            }
            else {
                AutoPtr<IInterface> one;
                ECode ec = it->Next(one);
                AppendOne(out, ec, one.Get());
            }
        }
        else if (step.Equals("ih")) {
            if (nullptr == it.Get()) {
                AppendAnswer(out, String("!NullPointerException"));
            }
            else {
                Boolean hasNext = false;
                ECode ec = it->HasNext(hasNext);
                if (FAILED(ec)) {
                    AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
                }
                else {
                    AppendWhether(out, hasNext);
                }
            }
        }
        else if (step.Equals("ir")) {
            if (nullptr == it.Get()) {
                AppendAnswer(out, String("!NullPointerException"));
            }
            else {
                AppendOutcome(out, it->Remove());
            }
        }
        else {
            AppendAnswer(out, String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfADeque {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfADeque JAVA_ANSWERED_OF_A_DEQUE[] = {
    { "n;sz;ie;gf;gl;pf;pl;pe;el;rf;rl;pop;rm;pof;pol;po;str;ta;it;dit", "-|0|true|!NoSuchElementException|!NoSuchElementException|~|~|~|!NoSuchElementException|!NoSuchElementException|!NoSuchElementException|!NoSuchElementException|!NoSuchElementException|~|~|~|[]|-|-|-" },
    { "n;cl;sz;ie;str", "-|-|0|true|[]" },
    { "n;al:1;al:2;al:3;sz;gf;gl;pf;pl;pe;el;str;ta", "-|-|-|-|3|1|3|1|3|1|1|[1, 2, 3]|1.2.3" },
    { "n;af:1;af:2;af:3;sz;gf;gl;str;ta", "-|-|-|-|3|3|1|[3, 2, 1]|3.2.1" },
    { "n;af:1;al:2;af:0;al:3;str;ta;dit", "-|-|-|-|-|[0, 1, 2, 3]|0.1.2.3|3.2.1.0" },
    { "n;a:1;a:2;o:3;of:0;ol:4;pu:-1;str;sz;ta", "-|true|true|true|true|true|-|[-1, 0, 1, 2, 3, 4]|6|-1.0.1.2.3.4" },
    { "n;al:1;al:2;al:3;rf;sz;str;rl;sz;str;rf;sz;str", "-|-|-|-|1|2|[2, 3]|3|1|[2]|2|0|[]" },
    { "n;al:1;al:2;al:3;pof;sz;str;pol;sz;str;po;sz;str", "-|-|-|-|1|2|[2, 3]|3|1|[2]|2|0|[]" },
    { "n;al:1;al:2;al:3;rm;sz;str;pop;sz;str", "-|-|-|-|1|2|[2, 3]|2|1|[3]" },
    { "n;al:1;al:2;al:3;rb:2;sz;str;rb:9;sz;str", "-|-|-|-|true|2|[1, 3]|false|2|[1, 3]" },
    { "n;al:1;al:2;al:1;rfo:1;sz;str;rlo:1;sz;str", "-|-|-|-|true|2|[2, 1]|true|1|[2]" },
    { "n;al:1;al:2;al:1;rlo:1;sz;str;rfo:1;sz;str", "-|-|-|-|true|2|[1, 2]|true|1|[2]" },
    { "n;al:1;al:2;al:1;ct:1;ct:2;ct:9;sz", "-|-|-|-|true|true|false|3" },
    { "n;al:1;al:2;al:3;cl;sz;ie;str;ta", "-|-|-|-|-|0|true|[]|-" },
    { "n;al:1;cl;cl;sz;ie", "-|-|-|-|0|true" },
    { "n;aa:1,2;aa:3,4;sz;str;ta", "-|true|true|4|[1, 2, 3, 4]|1.2.3.4" },
    { "n;aa:;sz;ie;str", "-|false|0|true|[]" },
    { "n;al:1;al:2;aas;sz;str;ta", "-|-|-|!ConcurrentModificationException|4|[1, 2, 1, 2]|1.2.1.2" },
    { "n;aas;sz;ie;str", "-|false|0|true|[]" },
    { "n;al:1;cl;aas;sz;ie;str", "-|-|-|false|0|true|[]" },
    { "n;aa:;sz;ie", "-|false|0|true" },
    { "n;af:~;sz", "-|!NullPointerException|0" },
    { "n;al:~;sz", "-|!NullPointerException|0" },
    { "n;a:~;sz", "-|!NullPointerException|0" },
    { "n;of:~;sz", "-|!NullPointerException|0" },
    { "n;ol:~;sz", "-|!NullPointerException|0" },
    { "n;o:~;sz", "-|!NullPointerException|0" },
    { "n;pu:~;sz", "-|!NullPointerException|0" },
    { "n;aa:~;sz", "-|!NullPointerException|0" },
    { "n;ct:1;ct:~;rfo:1;rfo:~;rlo:1;rlo:~;rb:1;rb:~;sz", "-|false|false|false|false|false|false|false|false|0" },
    { "nc:;nc:;sz;ie", "-|-|0|true" },
    { "nc:3,1,2;sz;str;ta;dit", "-|3|[3, 1, 2]|3.1.2|2.1.3" },
    { "nc:3,1,2,1;rfo:1;str", "-|true|[3, 2, 1]" },
    { "nc:3,1,2,1;rlo:1;str", "-|true|[3, 1, 2]" },
    { "nr:0;sz;al:1;sz;str", "-|0|-|1|[1]" },
    { "nr:1;sz;al:1;al:2;sz;str", "-|0|-|-|2|[1, 2]" },
    { "nr:-1;sz;al:1;sz;str", "-|0|-|1|[1]" },
    { "nr:100;sz;al:1;sz;str", "-|0|-|1|[1]" },
    { "n;al:1;al:2;ad:d;sz;str;ta", "-|-|-|true|3|[1, 2, (this Collection)]|1.2.[1, 2, (this Collection)]" },
    { "n;al:1;al:2;al:3;ifk;ih;in;ih;in;ih;in;ih;in", "-|-|-|-|-|true|1|true|2|true|3|false|!NoSuchElementException" },
    { "n;al:1;al:2;al:3;idk;ih;in;ih;in;ih;in;ih;in", "-|-|-|-|-|true|3|true|2|true|1|false|!NoSuchElementException" },
    { "n;al:1;al:2;al:3;ifk;in;in;ir;ih;in;sz;str;ta", "-|-|-|-|-|1|2|-|true|3|2|[1, 3]|1.3" },
    { "n;al:1;al:2;al:3;ifk;in;in;in;ir;ir;sz;str", "-|-|-|-|-|1|2|3|-|!IllegalStateException|2|[1, 2]" },
    { "n;al:1;al:2;al:3;ifk;in;ir;sz;str;in;in;sz;str", "-|-|-|-|-|1|-|2|[2, 3]|2|3|2|[2, 3]" },
    { "n;al:1;al:2;al:3;ifk;in;in;in;in;sz", "-|-|-|-|-|1|2|3|!NoSuchElementException|3" },
    { "n;al:1;al:2;al:3;ifk;ir;sz;str", "-|-|-|-|-|!IllegalStateException|3|[1, 2, 3]" },
    { "n;al:1;al:2;al:1;ifk;in;in;ir;sz;str;ta", "-|-|-|-|-|1|2|-|2|[1, 1]|1.1" },
    { "n;al:1;al:2;al:3;idk;in;in;ir;sz;str;ta", "-|-|-|-|-|3|2|-|2|[1, 3]|1.3" },
    { "n;al:1;al:2;al:3;idk;in;in;in;ir;ir;sz;str", "-|-|-|-|-|3|2|1|-|!IllegalStateException|2|[2, 3]" },
    { "n;ifk;ih;in;ir;sz;str", "-|-|false|!NoSuchElementException|!IllegalStateException|0|[]" },
    { "n;idk;ih;in;ir;sz;str", "-|-|false|!NoSuchElementException|!IllegalStateException|0|[]" },
    { "n;al:1;al:2;al:3;al:4;al:5;al:6;al:7;al:8;al:9;al:10;al:11;al:12;al:13;al:14;al:15;al:16;al:17;al:18;al:19;al:20;sz;str;ta;dit", "-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|20|[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20]|1.2.3.4.5.6.7.8.9.10.11.12.13.14.15.16.17.18.19.20|20.19.18.17.16.15.14.13.12.11.10.9.8.7.6.5.4.3.2.1" },
    { "n;af:1;af:2;af:3;af:4;af:5;af:6;af:7;af:8;af:9;af:10;al:11;al:12;str;rfo:5;str;rlo:7;str;sz", "-|-|-|-|-|-|-|-|-|-|-|-|-|[10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 11, 12]|true|[10, 9, 8, 7, 6, 4, 3, 2, 1, 11, 12]|true|[10, 9, 8, 6, 4, 3, 2, 1, 11, 12]|10" },
    { "n;al:1;al:2;al:3;al:4;al:5;al:6;al:7;al:8;rf;rf;rf;str;af:0;af:-1;str;sz", "-|-|-|-|-|-|-|-|-|1|2|3|[4, 5, 6, 7, 8]|-|-|[-1, 0, 4, 5, 6, 7, 8]|7" },
    { "n;al:7;al:8;al:9;pf;pl;pe;el;gf;gl;sz;str", "-|-|-|-|7|9|7|7|7|9|3|[7, 8, 9]" },
    { "n;al:1;str;al:2;str;al:3;str;rf;str;rl;str", "-|-|[1]|-|[1, 2]|-|[1, 2, 3]|1|[2, 3]|3|[2]" },
    { "n;al:1;al:2;aa:1,2;sz;str", "-|-|-|true|4|[1, 2, 1, 2]" },
    { "n;sz;ie;ta;it;dit;str", "-|0|true|-|-|-|[]" },
    { "nc:1,~;sz;str", "!NullPointerException|!NullPointerException|!NullPointerException" },
    { "nc:~;sz", "!NullPointerException|!NullPointerException" },
    { "n;aa:1,~;sz;str", "-|!NullPointerException|1|[1]" },
    { "n;al:1;al:2;aa:3,~;sz;str", "-|-|-|!NullPointerException|3|[1, 2, 3]" },
    { "n;al:1;aas;sz;str", "-|-|!ConcurrentModificationException|2|[1, 1]" },
    { "n;al:1;al:2;al:3;aas;sz;str;ta", "-|-|-|-|!ConcurrentModificationException|6|[1, 2, 3, 1, 2, 3]|1.2.3.1.2.3" },
    { "n;al:1;al:2;al:3;al:4;al:5;al:6;al:7;al:8;al:9;al:10;al:11;al:12;al:13;al:14;al:15;al:16;al:17;al:18;al:19;al:20;rf;rf;rf;rf;rf;rf;rf;rf;rf;rf;str;sz;pf;pl", "-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|1|2|3|4|5|6|7|8|9|10|[11, 12, 13, 14, 15, 16, 17, 18, 19, 20]|10|11|20" },
    { "n;af:1;af:2;af:3;af:4;af:5;af:6;af:7;af:8;af:9;af:10;pof;pof;pof;pol;pol;str;sz;af:0;str", "-|-|-|-|-|-|-|-|-|-|-|10|9|8|1|2|[7, 6, 5, 4, 3]|5|-|[0, 7, 6, 5, 4, 3]" },
    { "n;nr:2;al:1;al:2;al:3;al:4;al:5;str;rf;rf;rf;str;sz", "-|-|-|-|-|-|-|[1, 2, 3, 4, 5]|1|2|3|[4, 5]|2" },
    { "n;al:1;al:2;al:3;al:4;al:5;al:6;al:7;al:8;al:9;al:10;rf;rf;rf;al:11;al:12;al:13;al:14;al:15;al:16;al:17;al:18;al:19;al:20;str;sz;ta", "-|-|-|-|-|-|-|-|-|-|-|1|2|3|-|-|-|-|-|-|-|-|-|-|[4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20]|17|4.5.6.7.8.9.10.11.12.13.14.15.16.17.18.19.20" },
    { "n;af:1;af:2;af:3;af:4;rf;rf;af:5;af:6;str;ta;sz", "-|-|-|-|-|4|3|-|-|[6, 5, 2, 1]|6.5.2.1|4" },
    { "n;al:1;al:2;al:3;al:4;al:5;al:6;al:7;al:8;al:9;rfo:5;str;rfo:3;str;rfo:7;str;rlo:2;str;sz", "-|-|-|-|-|-|-|-|-|-|true|[1, 2, 3, 4, 6, 7, 8, 9]|true|[1, 2, 4, 6, 7, 8, 9]|true|[1, 2, 4, 6, 8, 9]|true|[1, 4, 6, 8, 9]|5" },
    { "n;al:1;al:2;al:3;al:4;al:5;al:6;al:7;al:8;al:9;al:10;rfo:8;str;rfo:2;str;rfo:6;str;sz", "-|-|-|-|-|-|-|-|-|-|-|true|[1, 2, 3, 4, 5, 6, 7, 9, 10]|true|[1, 3, 4, 5, 6, 7, 9, 10]|true|[1, 3, 4, 5, 7, 9, 10]|7" },
    { "n;al:1;al:2;al:3;al:4;al:5;ifk;in;in;in;ir;in;ir;sz;str;ta", "-|-|-|-|-|-|-|1|2|3|-|4|-|3|[1, 2, 5]|1.2.5" },
    { "n;al:1;al:2;al:3;al:4;al:5;idk;in;in;in;ir;in;ir;sz;str;ta", "-|-|-|-|-|-|-|5|4|3|-|2|-|3|[1, 4, 5]|1.4.5" },
    { "nc:5,4,3,2,1;dit;it;ta;str", "-|1.2.3.4.5|5.4.3.2.1|5.4.3.2.1|[5, 4, 3, 2, 1]" },
    { "n;al:1;al:2;al:3;cl;al:4;al:5;str;ta;sz;dit", "-|-|-|-|-|-|-|[4, 5]|4.5|2|5.4" },
    { "n;al:1;al:2;al:3;al:4;al:5;al:6;al:7;al:8;al:9;al:10;al:11;al:12;al:13;al:14;al:15;al:16;al:17;al:18;al:19;al:20;rfo:10;str;rfo:1;str;rlo:20;str;af:0;str;sz", "-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|true|[1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20]|true|[2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20]|true|[2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 18, 19]|-|[0, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16, 17, 18, 19]|18" },
    { "n;al:1;al:2;al:3;aas;cl;sz;str", "-|-|-|-|!ConcurrentModificationException|-|0|[]" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_A_DEQUE \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_DEQUE) / sizeof(JAVA_ANSWERED_OF_A_DEQUE[0])))

TEST(ArrayDequeTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_A_DEQUE;  i++) {
        String got = AskOfADeque(JAVA_ANSWERED_OF_A_DEQUE[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_DEQUE[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_DEQUE[i].spec;
    }
}

/**
 * What java.util.ArrayDeque answers for the questions harmony's ArrayDequeTest
 * asks of it, with the answers of the desktop JDK 17 for the same rows: the
 * four that answer nothing when the deque is empty, the five that are refused,
 * the refusal of a null element in every way of putting one in, and the way the
 * two iterators walk the two ends.
 *
 * Source: harmony-tests .../java/util/ArrayDequeTest.java (test_peekFirst,
 * test_peekLast, test_pollFirst, test_pollLast, test_getFirst, test_getLast,
 * test_removeFirst, test_removeLast, test_pop, test_element, test_addFirst,
 * test_addLast, test_offerFirst, test_offerLast, test_push, test_getIterator,
 * test_getDescendingIterator, test_clear).
 */
TEST(ArrayDequeTest, WhatJavaAnswersForTheseDequeQuestions)
{
    AutoPtr<IDeque> d;
    ASSERT_EQ(NOERROR, CArrayDeque::New(IID_IDeque, (IInterface**)&d));
    ASSERT_TRUE(d != nullptr);

    // Empty: the four that look answer nothing, the five that hand something
    // over are refused.
    {
        AutoPtr<IInterface> nothing;
        EXPECT_EQ(NOERROR, d->PeekFirst(nothing));
        EXPECT_TRUE(nothing == nullptr);
        EXPECT_EQ(NOERROR, d->PeekLast(nothing));
        EXPECT_TRUE(nothing == nullptr);
        EXPECT_EQ(NOERROR, d->PollFirst(nothing));
        EXPECT_TRUE(nothing == nullptr);
        EXPECT_EQ(NOERROR, d->PollLast(nothing));
        EXPECT_TRUE(nothing == nullptr);
        EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, d->GetFirst(nothing));
        EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, d->GetLast(nothing));
        EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, d->Element(nothing));
        EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, d->Pop(nothing));
        AutoPtr<IInterface> removed;
        EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, d->RemoveFirst((IInterface**)&removed));
        EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, d->RemoveLast((IInterface**)&removed));
        Boolean empty = false;
        ASSERT_EQ(NOERROR, ICollection::Probe(d)->IsEmpty(empty));
        EXPECT_TRUE(empty);
    }

    // Nothing is not an element, and no way of putting one in takes it.
    {
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, d->AddFirst(nullptr));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, d->AddLast(nullptr));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, d->OfferFirst(nullptr));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, d->OfferLast(nullptr));
        EXPECT_EQ(E_NULL_POINTER_EXCEPTION, d->Push(nullptr));
        Boolean contains = true;
        ASSERT_EQ(NOERROR, d->Contains(nullptr, contains));
        EXPECT_FALSE(contains);
    }

    // What goes in at each end comes out at each end, and the two iterators
    // walk the two ends: the run is "3 1 2" from the first and "2 1 3" from
    // the last.
    AutoPtr<IInterface> one = CoreUtils::Box(1);
    AutoPtr<IInterface> two = CoreUtils::Box(2);
    AutoPtr<IInterface> three = CoreUtils::Box(3);
    ASSERT_EQ(NOERROR, d->AddLast(one));
    ASSERT_EQ(NOERROR, d->AddLast(two));
    ASSERT_EQ(NOERROR, d->AddFirst(three));
    {
        String text;
        ASSERT_EQ(NOERROR, IObject::Probe(d)->ToString(text));
        EXPECT_STREQ("[3, 1, 2]", text.string());
        Integer size = -1;
        ASSERT_EQ(NOERROR, ICollection::Probe(d)->GetSize(size));
        EXPECT_EQ(3, size);

        std::string walked;
        AutoPtr<IIterator> it;
        ASSERT_EQ(NOERROR, ICollection::Probe(d)->GetIterator(it));
        ASSERT_TRUE(it != nullptr);
        Boolean hasNext = false;
        while (it->HasNext(hasNext), hasNext) {
            AutoPtr<IInterface> thing;
            ASSERT_EQ(NOERROR, it->Next(thing));
            Integer v = -1;
            IInteger::Probe(thing)->GetValue(v);
            walked += std::to_string(v);
        }
        EXPECT_EQ(std::string("312"), walked);

        walked.clear();
        AutoPtr<IIterator> down;
        ASSERT_EQ(NOERROR, d->GetDescendingIterator(down));
        ASSERT_TRUE(down != nullptr);
        while (down->HasNext(hasNext), hasNext) {
            AutoPtr<IInterface> thing;
            ASSERT_EQ(NOERROR, down->Next(thing));
            Integer v = -1;
            IInteger::Probe(thing)->GetValue(v);
            walked += std::to_string(v);
        }
        EXPECT_EQ(std::string("213"), walked);
    }

    // contains, removeFirstOccurrence and removeLastOccurrence by value.
    {
        Boolean contains = false;
        ASSERT_EQ(NOERROR, d->Contains(one, contains));
        EXPECT_TRUE(contains);
        Boolean changed = false;
        ASSERT_EQ(NOERROR, d->RemoveFirstOccurrence(one, &changed));
        EXPECT_TRUE(changed);
        Integer size = -1;
        ASSERT_EQ(NOERROR, ICollection::Probe(d)->GetSize(size));
        EXPECT_EQ(2, size);
        ASSERT_EQ(NOERROR, d->RemoveLastOccurrence(CoreUtils::Box(9), &changed));
        EXPECT_FALSE(changed);
    }

    // pollFirst, push, pop, pollLast.
    {
        AutoPtr<IInterface> got;
        // What is left is "3 2": the front is 3.
        ASSERT_EQ(NOERROR, d->PollFirst(got));
        ASSERT_TRUE(got != nullptr);
        Integer v = -1;
        IInteger::Probe(got)->GetValue(v);
        EXPECT_EQ(3, v);
        ASSERT_EQ(NOERROR, d->Push(CoreUtils::Box(7)));
        ASSERT_EQ(NOERROR, d->Pop(got));
        ASSERT_TRUE(got != nullptr);
        IInteger::Probe(got)->GetValue(v);
        EXPECT_EQ(7, v);
        ASSERT_EQ(NOERROR, d->PollLast(got));
        ASSERT_TRUE(got != nullptr);
        IInteger::Probe(got)->GetValue(v);
        EXPECT_EQ(2, v);
    }

    // clear leaves an empty deque that still works.
    {
        ASSERT_EQ(NOERROR, ICollection::Probe(d)->Add(CoreUtils::Box(5), nullptr));
        ASSERT_EQ(NOERROR, ICollection::Probe(d)->Clear());
        Boolean empty = false;
        ASSERT_EQ(NOERROR, ICollection::Probe(d)->IsEmpty(empty));
        EXPECT_TRUE(empty);
        ASSERT_EQ(NOERROR, d->AddLast(CoreUtils::Box(6)));
        AutoPtr<IInterface> got;
        ASSERT_EQ(NOERROR, d->PollFirst(got));
        ASSERT_TRUE(got != nullptr);
        Integer v = -1;
        IInteger::Probe(got)->GetValue(v);
        EXPECT_EQ(6, v);
    }
}

