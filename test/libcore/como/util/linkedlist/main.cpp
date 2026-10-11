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

#include "como.core.ICloneable.h"
#include "como.core.IComparable.h"
#include "como.core.IInteger.h"
#include "como.util.CArrayList.h"
#include "como.util.CLinkedList.h"
#include "como.util.ICollection.h"
#include "como.util.IDeque.h"
#include "como.util.IIterator.h"
#include "como.util.IList.h"
#include "como.util.IListIterator.h"
#include "como.util.ILinkedList.h"
#include "libcore.h"
#include "como/core/CoreUtils.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICloneable;
using como::core::IInteger;
using como::util::CArrayList;
using como::util::CLinkedList;
using como::util::ICollection;
using como::util::IDeque;
using como::util::IID_ILinkedList;
using como::util::IID_IList;
using como::util::IIterator;
using como::util::IList;
using como::util::IListIterator;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::ILinkedList;

static AutoPtr<ILinkedList> NewLinkedList()
{
    AutoPtr<ILinkedList> list;
    CLinkedList::New(IID_ILinkedList, (IInterface**)&list);
    return list;
}

static Integer SizeOf(
    /* [in] */ ILinkedList* list)
{
    Integer size = 0;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    return size;
}

/** The number a boxed setting of the list stands for. */
static Integer IntOf(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(IInteger::Probe(obj));
}

TEST(LinkedListTest, TestIsRegisteredAsLinkedList)
{
    AutoPtr<ILinkedList> list;
    EXPECT_EQ(NOERROR, CLinkedList::New(IID_ILinkedList, (IInterface**)&list));
    ASSERT_NE(nullptr, list.Get());

    // A linked list is a plain list.
    EXPECT_NE(nullptr, IList::Probe(list.Get()));
}

TEST(LinkedListTest, TestEveryConstructor)
{
    AutoPtr<ILinkedList> plain;
    EXPECT_EQ(NOERROR, CLinkedList::New(IID_ILinkedList,
            (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());
    EXPECT_EQ(0, SizeOf(plain));

    AutoPtr<IList> source;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&source));
    ASSERT_NE(nullptr, source.Get());
    for (Integer i = 0; i < 10; i++) {
        Boolean changed;
        EXPECT_EQ(NOERROR, source->Add(CoreUtils::Box(i), &changed));
    }

    AutoPtr<ILinkedList> copy;
    EXPECT_EQ(NOERROR, CLinkedList::New(ICollection::Probe(source),
            IID_ILinkedList, (IInterface**)&copy));
    ASSERT_NE(nullptr, copy.Get());
    EXPECT_EQ(10, SizeOf(copy));
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, copy->Get(0, obj));
    EXPECT_EQ(0, IntOf(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, copy->Get(9, obj));
    EXPECT_EQ(9, IntOf(obj));
}

TEST(LinkedListTest, TestAddAndGet)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(i)));
    }
    EXPECT_EQ(10, SizeOf(list));

    // What is put in the list is answered for in the order it was put in.
    for (Integer i = 0;  i < 10;  ++i) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        EXPECT_EQ(i, IntOf(obj));
    }

    // A setting of the list is answered for by what it holds.
    Integer index;
    EXPECT_EQ(NOERROR, list->IndexOf(CoreUtils::Box(5), index));
    EXPECT_EQ(5, index);
    EXPECT_EQ(NOERROR, list->LastIndexOf(CoreUtils::Box(5), index));
    EXPECT_EQ(5, index);

    Boolean result;
    EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(5), result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(50), result));
    EXPECT_FALSE(result);

    // The setting of an index is what is answered for it afterwards.
    EXPECT_EQ(NOERROR, list->Set(0, CoreUtils::Box(100)));
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->Get(0, obj));
    EXPECT_EQ(100, IntOf(obj));
    EXPECT_EQ(10, SizeOf(list));
}

TEST(LinkedListTest, TestBothEndsOfTheList)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, list->AddLast(CoreUtils::Box(i)));
    }
    EXPECT_EQ(NOERROR, list->AddFirst(CoreUtils::Box(0)));
    EXPECT_EQ(4, SizeOf(list));

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->GetFirst(obj));
    EXPECT_EQ(0, IntOf(obj));
    EXPECT_EQ(NOERROR, list->GetLast(obj));
    EXPECT_EQ(3, IntOf(obj));

    // What is taken from an end of the list is what was put at that end.
    AutoPtr<IInterface> first, last;
    EXPECT_EQ(NOERROR, list->RemoveFirst(&first));
    EXPECT_EQ(0, IntOf(first));
    EXPECT_EQ(NOERROR, list->RemoveLast(&last));
    EXPECT_EQ(3, IntOf(last));
    EXPECT_EQ(2, SizeOf(list));

    // The first of what the list holds more than once is the one that is
    // taken away, and then the last of them.
    for (Integer i = 0;  i < 4;  ++i) {
        EXPECT_EQ(NOERROR, list->AddLast(CoreUtils::Box(1)));
    }
    Boolean changed;
    EXPECT_EQ(NOERROR, list->RemoveFirstOccurrence(CoreUtils::Box(1), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, list->RemoveLastOccurrence(CoreUtils::Box(1), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(4, SizeOf(list));
}

TEST(LinkedListTest, TestRemoveAndClear)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 5;  ++i) {
        EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(i)));
    }

    // Taking a setting away takes what it was answered for.
    AutoPtr<IInterface> removed;
    EXPECT_EQ(NOERROR, list->Remove(2, &removed));
    EXPECT_EQ(2, IntOf(removed));
    EXPECT_EQ(4, SizeOf(list));

    Boolean result;
    EXPECT_EQ(NOERROR, list->Remove(CoreUtils::Box(3), &result));
    EXPECT_TRUE(result);
    EXPECT_EQ(3, SizeOf(list));

    EXPECT_EQ(NOERROR, list->Clear());
    EXPECT_EQ(0, SizeOf(list));
}

TEST(LinkedListTest, TestStackAndQueue)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    // A stack gives back the last thing that was put on it.
    for (Integer i = 0;  i < 5;  ++i) {
        EXPECT_EQ(NOERROR, list->Push(CoreUtils::Box(i)));
    }
    EXPECT_EQ(5, SizeOf(list));
    for (Integer i = 4;  i >= 0;  --i) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Pop(obj));
        EXPECT_EQ(i, IntOf(obj));
    }
    EXPECT_EQ(0, SizeOf(list));

    // A queue gives back the first thing that was put in it.
    for (Integer i = 0;  i < 5;  ++i) {
        Boolean changed;
        EXPECT_EQ(NOERROR, list->Offer(CoreUtils::Box(i), &changed));
        EXPECT_TRUE(changed);
    }
    AutoPtr<IInterface> head, tail;
    EXPECT_EQ(NOERROR, list->PeekFirst(head));
    EXPECT_EQ(0, IntOf(head));
    EXPECT_EQ(NOERROR, list->PeekLast(tail));
    EXPECT_EQ(4, IntOf(tail));

    for (Integer i = 0;  i < 5;  ++i) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Poll(obj));
        EXPECT_EQ(i, IntOf(obj));
    }

    // Neither of them gives anything back while they hold nothing.
    AutoPtr<IInterface> empty;
    EXPECT_EQ(NOERROR, list->Peek(empty));
    EXPECT_EQ(nullptr, empty.Get());
    EXPECT_EQ(NOERROR, list->Poll(empty));
    EXPECT_EQ(nullptr, empty.Get());
}

TEST(LinkedListTest, TestLargeScaleElements)
{
    const Integer count = 4000;
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, list->AddLast(CoreUtils::Box(i)));
    }
    EXPECT_EQ(count, SizeOf(list));

    // Every element of the list is answered for in the order it was put in.
    for (Integer i = 0;  i < count;  i += 500) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        EXPECT_EQ(i, IntOf(obj));
    }

    // Taking every element away from the front of the list empties it.
    for (Integer i = 0;  i < count;  ++i) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->RemoveFirst(&obj));
        if (i % 500 == 0) {
            EXPECT_EQ(i, IntOf(obj));
        }
    }
    EXPECT_EQ(0, SizeOf(list));
}
TEST(LinkedListTest, TestConstructedFromACollection)
{
    const Integer count = 1000;
    AutoPtr<IList> arrayList;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&arrayList));
    ASSERT_NE(nullptr, arrayList.Get());
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, arrayList->Add(CoreUtils::Box(i)));
    }

    AutoPtr<ILinkedList> list;
    EXPECT_EQ(NOERROR, CLinkedList::New(ICollection::Probe(arrayList),
            IID_ILinkedList, (IInterface**)&list));
    ASSERT_NE(nullptr, list.Get());
    EXPECT_EQ(count, SizeOf(list));

    // The source may go away: the list owns its own elements.
    arrayList = nullptr;

    for (Integer i = 0;  i < count;  i += 100) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        EXPECT_EQ(i, IntOf(obj));
    }

    AutoPtr<ILinkedList> copied;
    EXPECT_EQ(NOERROR, CLinkedList::New(ICollection::Probe(list),
            IID_ILinkedList, (IInterface**)&copied));
    ASSERT_NE(nullptr, copied.Get());
    EXPECT_EQ(count, SizeOf(copied));
}

/**
 * An element is put in a place of the list rather than at an end of it,
 * and the whole of another collection is put in a place of it; a place
 * that is not one of the list, and a collection that is not there at all,
 * are refused.
 */
TEST(LinkedListTest, TestAnElementIsPutInAPlaceOfTheList)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    list->Add(CoreUtils::Box(0));
    list->Add(CoreUtils::Box(2));

    // What is put in a place of the list pushes what is in that place and
    // after it one place further along.
    EXPECT_EQ(NOERROR, list->Add(1, CoreUtils::Box(1)));
    EXPECT_EQ(NOERROR, list->Add(0, CoreUtils::Box(-1)));
    EXPECT_EQ(NOERROR, list->Add(4, CoreUtils::Box(3)));

    EXPECT_EQ(5, SizeOf(list));
    for (Integer i = 0;  i < 5;  ++i) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        EXPECT_EQ(i - 1, IntOf(obj));
    }

    // A place that is not one of the list is not one an element can be
    // put in.
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Add(-1,
            CoreUtils::Box(9)));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Add(6,
            CoreUtils::Box(9)));

    // The whole of another collection is put at an end of the list, and
    // in a place in the middle of it.
    AutoPtr<IList> source;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&source));
    ASSERT_NE(nullptr, source.Get());
    source->Add(CoreUtils::Box(10));
    source->Add(CoreUtils::Box(11));

    Boolean changed = false;
    EXPECT_EQ(NOERROR, list->AddAll(ICollection::Probe(source), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(7, SizeOf(list));

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->Get(5, obj));
    EXPECT_EQ(10, IntOf(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(6, obj));
    EXPECT_EQ(11, IntOf(obj));

    EXPECT_EQ(NOERROR, list->AddAll(0, ICollection::Probe(source), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(9, SizeOf(list));
    EXPECT_EQ(NOERROR, list->Get(0, obj));
    EXPECT_EQ(10, IntOf(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(1, obj));
    EXPECT_EQ(11, IntOf(obj));

    // A collection of nothing is nothing new to the list.
    AutoPtr<IList> none;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&none));
    ASSERT_NE(nullptr, none.Get());
    EXPECT_EQ(NOERROR, list->AddAll(ICollection::Probe(none), &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(9, SizeOf(list));

    // A collection that is not there is not one that can be put in.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, list->AddAll(nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, list->AddAll(0, nullptr));
}

/**
 * The list is walked from a place of it in either direction: the walk
 * knows which place it is at, it puts an element in that place and it sets
 * the element of the last place it handed back, and it takes that element
 * out of the list.
 */
TEST(LinkedListTest, TestTheListIsWalkedInBothDirections)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 5;  ++i) {
        list->Add(CoreUtils::Box(i));
    }

    AutoPtr<IListIterator> it;
    EXPECT_EQ(NOERROR, list->GetListIterator(2, it));
    ASSERT_NE(nullptr, it.Get());

    Integer index = -1;
    EXPECT_EQ(NOERROR, it->GetNextIndex(index));
    EXPECT_EQ(2, index);
    EXPECT_EQ(NOERROR, it->GetPreviousIndex(index));
    EXPECT_EQ(1, index);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(2, IntOf(obj));

    // The walk sets the element of the place it has just handed back.
    EXPECT_EQ(NOERROR, it->Set(CoreUtils::Box(20)));
    EXPECT_EQ(NOERROR, list->Get(2, obj));
    EXPECT_EQ(20, IntOf(obj));

    // It goes back over the element it has just handed back, and answers
    // for the one it was set to hold.
    Boolean hasPrevious = false;
    EXPECT_EQ(NOERROR, it->HasPrevious(hasPrevious));
    EXPECT_TRUE(hasPrevious);
    EXPECT_EQ(NOERROR, it->Previous(obj));
    EXPECT_EQ(20, IntOf(obj));
    EXPECT_EQ(NOERROR, it->GetNextIndex(index));
    EXPECT_EQ(2, index);

    // It takes out the element it has just handed back, which is the one
    // that was set, and the list is one shorter for it.
    EXPECT_EQ(NOERROR, it->Remove());
    EXPECT_EQ(4, SizeOf(list));
    EXPECT_EQ(NOERROR, list->Get(2, obj));
    EXPECT_EQ(3, IntOf(obj));

    // Taking out twice in a row is not a thing that can be done: what was
    // handed back was taken out already.
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    // It puts an element in the place it is at rather than at an end of
    // the list, and the walk goes on from the element after it.
    EXPECT_EQ(NOERROR, it->Add(CoreUtils::Box(15)));
    EXPECT_EQ(5, SizeOf(list));
    EXPECT_EQ(NOERROR, list->Get(2, obj));
    EXPECT_EQ(15, IntOf(obj));
    EXPECT_EQ(NOERROR, it->GetNextIndex(index));
    EXPECT_EQ(3, index);
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(3, IntOf(obj));

    // Setting an element that the walk has not handed back is not a thing
    // that can be done either.
    AutoPtr<IListIterator> fresh;
    EXPECT_EQ(NOERROR, list->GetListIterator(0, fresh));
    ASSERT_NE(nullptr, fresh.Get());
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION,
            fresh->Set(CoreUtils::Box(9)));

    // A walk that is at an end of the list has nothing more in that
    // direction, and asking it for the next thing is an error.
    AutoPtr<IListIterator> atEnd;
    EXPECT_EQ(NOERROR, list->GetListIterator(SizeOf(list), atEnd));
    ASSERT_NE(nullptr, atEnd.Get());
    Boolean hasNext = true;
    EXPECT_EQ(NOERROR, atEnd->HasNext(hasNext));
    EXPECT_FALSE(hasNext);
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, atEnd->Next(obj));

    AutoPtr<IListIterator> atStart;
    EXPECT_EQ(NOERROR, list->GetListIterator(0, atStart));
    ASSERT_NE(nullptr, atStart.Get());
    EXPECT_EQ(NOERROR, atStart->HasPrevious(hasPrevious));
    EXPECT_FALSE(hasPrevious);
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, atStart->Previous(obj));

    // A place that is not one of the list is not one a walk can stand at.
    AutoPtr<IListIterator> refused;
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->GetListIterator(-1, refused));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->GetListIterator(SizeOf(list) + 1, refused));

    // A change of the list that the walk did not make is one the walk is
    // told about rather than walking on over it.
    AutoPtr<IListIterator> stale;
    EXPECT_EQ(NOERROR, list->GetListIterator(0, stale));
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(99)));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            stale->Next(obj));
}

/**
 * The walk that goes from the end of the list to the start of it hands
 * back the elements the other way round, and takes out the ones it hands
 * back.
 */
TEST(LinkedListTest, TestTheWalkGoesFromTheEndToTheStart)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 5;  ++i) {
        list->Add(CoreUtils::Box(i));
    }

    AutoPtr<IDeque> deque = IDeque::Probe(list);
    ASSERT_NE(nullptr, deque.Get());

    AutoPtr<IIterator> it;
    deque->GetDescendingIterator(it);
    ASSERT_NE(nullptr, it.Get());

    Integer walked = 0;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(4 - walked, IntOf(obj));
        walked++;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(5, walked);

    // What the walk hands back is taken out of the list by the walk
    // itself, from the end of the list backwards.
    AutoPtr<IIterator> again;
    deque->GetDescendingIterator(again);
    EXPECT_EQ(NOERROR, again->HasNext(hasNext));
    ASSERT_TRUE(hasNext);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, again->Next(obj));
    EXPECT_EQ(4, IntOf(obj));
    EXPECT_EQ(NOERROR, again->Remove());
    EXPECT_EQ(4, SizeOf(list));
    EXPECT_EQ(NOERROR, list->Get(3, obj));
    EXPECT_EQ(3, IntOf(obj));
}

/**
 * The walk of the list takes out what it hands back, and a walk of a list
 * that holds nothing has nothing in it.
 */
TEST(LinkedListTest, TestTheWalkTakesOutWhatItHandsBack)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 5;  ++i) {
        list->Add(CoreUtils::Box(i));
    }

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, list->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    Integer walked = 0;
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(walked, IntOf(obj));
        walked++;
        EXPECT_EQ(NOERROR, it->Remove());
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(5, walked);
    EXPECT_EQ(0, SizeOf(list));

    // A walk of a list that holds nothing has nothing in it.
    AutoPtr<IIterator> none;
    EXPECT_EQ(NOERROR, list->GetIterator(none));
    EXPECT_EQ(NOERROR, none->HasNext(hasNext));
    EXPECT_FALSE(hasNext);
}

/**
 * Nothing is an element of the list: it is put in it, it is answered for,
 * it is sought out and it is taken out of it.
 */
TEST(LinkedListTest, TestNothingIsAnElementOfTheList)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    Boolean changed = false;
    EXPECT_EQ(NOERROR, list->Add(nullptr, &changed));
    EXPECT_TRUE(changed);
    list->Add(CoreUtils::Box(1));
    EXPECT_EQ(NOERROR, list->Add(nullptr, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(3, SizeOf(list));

    AutoPtr<IInterface> obj = CoreUtils::Box(-1);
    EXPECT_EQ(NOERROR, list->Get(0, obj));
    EXPECT_EQ(nullptr, obj.Get());

    Integer index = -2;
    EXPECT_EQ(NOERROR, list->IndexOf(nullptr, index));
    EXPECT_EQ(0, index);
    EXPECT_EQ(NOERROR, list->LastIndexOf(nullptr, index));
    EXPECT_EQ(2, index);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, list->Contains(nullptr, contained));
    EXPECT_TRUE(contained);

    // What is taken out is the first nothing that is in the list, and
    // then the last one of them.
    EXPECT_EQ(NOERROR, list->Remove(nullptr, &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(2, SizeOf(list));
    EXPECT_EQ(NOERROR, list->RemoveLastOccurrence(nullptr, &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(1, SizeOf(list));
    EXPECT_EQ(NOERROR, list->Remove(nullptr, &contained));
    EXPECT_FALSE(contained);
}

/**
 * A place that is not one of the list is not one that is answered for,
 * nor one that is set, nor one that is taken out of.
 */
TEST(LinkedListTest, TestAPlaceThatIsNotInTheList)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 3;  ++i) {
        list->Add(CoreUtils::Box(i));
    }

    AutoPtr<IInterface> obj;
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Get(-1, obj));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Get(3, obj));

    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Remove(3));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Set(3,
            CoreUtils::Box(9)));

    // What a place held is answered for when it is set to hold something
    // else.
    AutoPtr<IInterface> previous;
    EXPECT_EQ(NOERROR, list->Set(1, CoreUtils::Box(9), &previous));
    EXPECT_EQ(1, IntOf(previous));
    EXPECT_EQ(NOERROR, list->Get(1, obj));
    EXPECT_EQ(9, IntOf(obj));
    EXPECT_EQ(3, SizeOf(list));

    // What is sought and not in the list is told by a place of -1.
    Integer index = -2;
    EXPECT_EQ(NOERROR, list->IndexOf(CoreUtils::Box(99), index));
    EXPECT_EQ(-1, index);
    EXPECT_EQ(NOERROR, list->LastIndexOf(CoreUtils::Box(99), index));
    EXPECT_EQ(-1, index);
}

/**
 * What is sought in the list is found by what it is rather than by which
 * object it is: of two that are alike, the first one is the one that is
 * answered for from the start of the list, and the last one is the one
 * that is answered for from the end of it.
 */
TEST(LinkedListTest, TestWhatIsSoughtIsFoundFromEitherEnd)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());
    list->Add(CoreUtils::Box(1));
    list->Add(CoreUtils::Box(2));
    list->Add(CoreUtils::Box(1));
    list->Add(CoreUtils::Box(3));

    Integer index = -2;
    EXPECT_EQ(NOERROR, list->IndexOf(CoreUtils::Box(1), index));
    EXPECT_EQ(0, index);
    EXPECT_EQ(NOERROR, list->LastIndexOf(CoreUtils::Box(1), index));
    EXPECT_EQ(2, index);
    EXPECT_EQ(NOERROR, list->IndexOf(CoreUtils::Box(3), index));
    EXPECT_EQ(3, index);

    // Taking away the first of two that are alike leaves the other one to
    // be answered for.
    Boolean changed = false;
    EXPECT_EQ(NOERROR, list->RemoveFirstOccurrence(CoreUtils::Box(1),
            &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, list->IndexOf(CoreUtils::Box(1), index));
    EXPECT_EQ(1, index);

    EXPECT_EQ(NOERROR, list->RemoveLastOccurrence(CoreUtils::Box(1), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, list->IndexOf(CoreUtils::Box(1), index));
    EXPECT_EQ(-1, index);

    // What is not in the list at all is not taken away from it.
    EXPECT_EQ(NOERROR, list->RemoveFirstOccurrence(CoreUtils::Box(1),
            &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, list->RemoveLastOccurrence(CoreUtils::Box(1),
            &changed));
    EXPECT_FALSE(changed);
}

/**
 * The list is used from both of its ends: what is put at an end of it is
 * answered for at that end, and what is taken from an end of it is what
 * was put at that end. An end of a list that holds nothing is answered
 * with nothing, and taking anything from it is an error rather than
 * nothing.
 */
TEST(LinkedListTest, TestTheListIsUsedFromBothOfItsEnds)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    AutoPtr<IInterface> obj = CoreUtils::Box(-1);
    EXPECT_EQ(NOERROR, list->PeekFirst(obj));
    EXPECT_EQ(nullptr, obj.Get());
    obj = CoreUtils::Box(-1);
    EXPECT_EQ(NOERROR, list->PeekLast(obj));
    EXPECT_EQ(nullptr, obj.Get());
    obj = CoreUtils::Box(-1);
    EXPECT_EQ(NOERROR, list->PollFirst(obj));
    EXPECT_EQ(nullptr, obj.Get());
    obj = CoreUtils::Box(-1);
    EXPECT_EQ(NOERROR, list->PollLast(obj));
    EXPECT_EQ(nullptr, obj.Get());
    obj = CoreUtils::Box(-1);
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, list->GetFirst(obj));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, list->GetLast(obj));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, list->RemoveFirst(&obj));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, list->RemoveLast(&obj));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, list->Element(obj));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, list->Pop(obj));

    // What is held out at an end of the list is what is answered for at
    // that end.
    Boolean changed = false;
    EXPECT_EQ(NOERROR, list->OfferFirst(CoreUtils::Box(2), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, list->OfferFirst(CoreUtils::Box(1), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, list->OfferLast(CoreUtils::Box(3), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(3, SizeOf(list));

    EXPECT_EQ(NOERROR, list->PeekFirst(obj));
    EXPECT_EQ(1, IntOf(obj));
    EXPECT_EQ(NOERROR, list->PeekLast(obj));
    EXPECT_EQ(3, IntOf(obj));

    // What is taken from an end of the list is what was put at that end.
    EXPECT_EQ(NOERROR, list->PollFirst(obj));
    EXPECT_EQ(1, IntOf(obj));
    EXPECT_EQ(NOERROR, list->PollLast(obj));
    EXPECT_EQ(3, IntOf(obj));
    EXPECT_EQ(1, SizeOf(list));

    // The one that is left is both the first and the last of the list.
    EXPECT_EQ(NOERROR, list->Element(obj));
    EXPECT_EQ(2, IntOf(obj));
    EXPECT_EQ(NOERROR, list->Remove(&obj));
    EXPECT_EQ(2, IntOf(obj));
    EXPECT_EQ(0, SizeOf(list));
}

/**
 * The elements of the list are handed out as an array, in the order the
 * list holds them, and they are handed out as what they are asked to be
 * handed out as.
 */
TEST(LinkedListTest, TestTheListIsHandedOutAsAnArray)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 3;  ++i) {
        list->Add(CoreUtils::Box(i));
    }

    AutoPtr<IList> asList = IList::Probe(list);
    ASSERT_NE(nullptr, asList.Get());

    Array<IInterface*> objs;
    Array<IInterface*>* objsHeld = nullptr;
    EXPECT_EQ(NOERROR, asList->ToArray(&objsHeld));
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
    ASSERT_EQ(3, objs.GetLength());
    for (Integer i = 0;  i < 3;  ++i) {
        EXPECT_EQ(i, IntOf(objs[i]));
    }

    Array<IInterface*> ints;
    Array<IInterface*>* intsHeld = nullptr;
    EXPECT_EQ(NOERROR, asList->ToArray(como::core::IID_IInteger, &intsHeld));
    if (nullptr != intsHeld) { ints = *intsHeld; delete intsHeld; }
    ASSERT_EQ(3, ints.GetLength());
    for (Integer i = 0;  i < 3;  ++i) {
        EXPECT_EQ(i, IntOf(ints[i]));
    }
}

/**
 * The clone of the list is a list of its own: it holds what the list it
 * was made from holds, in the same order, and what is put in one of them
 * is not put in the other one.
 */
TEST(LinkedListTest, TestTheCloneIsAListOfItsOwn)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 0;  i < 3;  ++i) {
        list->Add(CoreUtils::Box(i));
    }

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(list);
    ASSERT_NE(nullptr, cloneable.Get());

    AutoPtr<IInterface> cloned;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_ILinkedList, &cloned));
    AutoPtr<ILinkedList> clone = ILinkedList::Probe(cloned);
    ASSERT_NE(nullptr, clone.Get());
    EXPECT_NE(clone.Get(), list.Get());
    EXPECT_EQ(3, SizeOf(clone));

    for (Integer i = 0;  i < 3;  ++i) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, clone->Get(i, obj));
        EXPECT_EQ(i, IntOf(obj));
    }

    // What is put in the clone is not put in the list it was made from,
    // nor the other way round.
    clone->Add(CoreUtils::Box(3));
    EXPECT_EQ(4, SizeOf(clone));
    EXPECT_EQ(3, SizeOf(list));

    list->AddFirst(CoreUtils::Box(-1));
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, clone->GetFirst(obj));
    EXPECT_EQ(0, IntOf(obj));
}

/**
 * Two lists of the same elements in the same order are the same list, and
 * the hash of a list is made of the elements it holds; a thing that is not
 * a list is not the same as one.
 */
TEST(LinkedListTest, TestTwoListsOfTheSameElementsAreEqual)
{
    AutoPtr<ILinkedList> one = NewLinkedList();
    AutoPtr<ILinkedList> two = NewLinkedList();
    ASSERT_NE(nullptr, one.Get());
    ASSERT_NE(nullptr, two.Get());

    // A list of nothing is the same as another list of nothing.
    AutoPtr<IList> asOne = IList::Probe(one);
    AutoPtr<IList> asTwo = IList::Probe(two);
    ASSERT_NE(nullptr, asOne.Get());
    ASSERT_NE(nullptr, asTwo.Get());

    Boolean same = false;
    EXPECT_EQ(NOERROR, asOne->Equals(asTwo, same));
    EXPECT_TRUE(same);

    for (Integer i = 0;  i < 3;  ++i) {
        one->Add(CoreUtils::Box(i));
        two->Add(CoreUtils::Box(i));
    }
    EXPECT_EQ(NOERROR, asOne->Equals(asTwo, same));
    EXPECT_TRUE(same);

    Long oneHash = 0, twoHash = 0;
    EXPECT_EQ(NOERROR, asOne->GetHashCode(oneHash));
    EXPECT_EQ(NOERROR, asTwo->GetHashCode(twoHash));
    EXPECT_EQ(oneHash, twoHash);

    // The same elements in another order are not the same list.
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, two->Remove(0, &obj));
    EXPECT_EQ(NOERROR, two->Add(CoreUtils::Box(0)));
    EXPECT_EQ(NOERROR, asOne->Equals(asTwo, same));
    EXPECT_FALSE(same);

    // A thing that is not a list at all is not the same as one, and a
    // list is the same as itself.
    EXPECT_EQ(NOERROR, asOne->Equals(CoreUtils::Box(1), same));
    EXPECT_FALSE(same);
    EXPECT_EQ(NOERROR, asOne->Equals(asOne, same));
    EXPECT_TRUE(same);
}

/**
 * The list is described in words: the elements of it are named one after
 * another in the order it holds them, and a list of no elements is named
 * as one of none.
 */
TEST(LinkedListTest, TestTheListIsDescribed)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());

    AutoPtr<IObject> object = IObject::Probe(list);
    ASSERT_NE(nullptr, object.Get());

    String desc;
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("[]", desc.string());

    list->Add(CoreUtils::Box(0));
    list->Add(CoreUtils::Box(1));
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("[0, 1]", desc.string());
}

/**
 * What a sublist does with an element that is not there.
 *
 * A sublist hands what it is given straight to the list behind it -
 * java/util/AbstractList.java:649 - and a linked list takes anything
 * (java/util/LinkedList.java links it in without asking). A sublist over a
 * linked list therefore takes a missing element. It used to be turned away
 * here, by a check the original does not have.
 */
TEST(LinkedListTest, TestASubListTakesAnElementThatIsNotThere)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());
    list->Add(CoreUtils::Box(0));
    list->Add(CoreUtils::Box(1));

    AutoPtr<IList> view;
    EXPECT_EQ(NOERROR, IList::Probe(list)->SubList(0, 2, view));
    ASSERT_NE(nullptr, view.Get());

    EXPECT_EQ(NOERROR, view->Add(0, nullptr));

    Integer size = -1;
    EXPECT_EQ(NOERROR, view->GetSize(size));
    EXPECT_EQ(3, size);

    // And it is there when read back, through the view and through the list.
    AutoPtr<IInterface> obj = CoreUtils::Box(-1);
    EXPECT_EQ(NOERROR, view->Get(0, obj));
    EXPECT_EQ(nullptr, obj.Get());

    obj = CoreUtils::Box(-1);
    EXPECT_EQ(NOERROR, IList::Probe(list)->Get(0, obj));
    EXPECT_EQ(nullptr, obj.Get());

    // What was there before is pushed along, not overwritten.
    AutoPtr<IInterface> next;
    EXPECT_EQ(NOERROR, view->Get(1, next));
    EXPECT_EQ(0, IntOf(next));
}

//-------------------------------------------------------------------------
// What a list answers when there is nothing in it to give.
//
// java/util/LinkedList.java splits these twelve into two sorts that look
// alike and are not: six of them answer that there is no such element, and
// six answer that there is nothing there, and neither makes a noise. Which
// of the two a caller gets is the whole difference between them - harmonious
// with harmony-tests LinkedListTest, which asserts the same split.
//-------------------------------------------------------------------------

TEST(LinkedListTest, AnEmptyListAskedForSomethingItHasNotGot)
{
    // getFirst, getLast, element, removeFirst, removeLast and pop all
    // answer NoSuchElementException. Two of them are the others under
    // another name: element() is getFirst(), and pop() is removeFirst().
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_TRUE(list != nullptr);
    EXPECT_EQ(0, SizeOf(list)) << "the list is empty to begin with";

    AutoPtr<IInterface> fetched;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, list->GetFirst(fetched))
            << "GetFirst of an empty list";
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, list->GetLast(fetched))
            << "GetLast of an empty list";
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, list->Element(fetched))
            << "Element of an empty list, which is GetFirst";
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, list->Pop(fetched))
            << "Pop of an empty list, which is RemoveFirst";

    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, list->RemoveFirst())
            << "RemoveFirst of an empty list";
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, list->RemoveLast())
            << "RemoveLast of an empty list";

    // None of them may have changed the list while failing.
    EXPECT_EQ(0, SizeOf(list)) << "a list that refused has not been changed";
}

TEST(LinkedListTest, AnEmptyListAskedForSomethingItNeedNotHave)
{
    // The other six: peek, peekFirst, peekLast, poll, pollFirst and
    // pollLast answer nothing at all and do not complain. This is what
    // separates them from the six above - the same question about the same
    // empty list, answered differently by contract.
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_TRUE(list != nullptr);

    AutoPtr<IInterface> fetched = IInteger::Probe(CoreUtils::Box(7));
    ASSERT_NE(nullptr, fetched.Get()) << "a stand-in, to see whether it is replaced";

    EXPECT_EQ(NOERROR, list->Peek(fetched)) << "Peek of an empty list";
    EXPECT_EQ(nullptr, fetched.Get()) << "Peek gives nothing";

    fetched = IInteger::Probe(CoreUtils::Box(7));
    EXPECT_EQ(NOERROR, list->PeekFirst(fetched)) << "PeekFirst of an empty list";
    EXPECT_EQ(nullptr, fetched.Get()) << "PeekFirst gives nothing";

    fetched = IInteger::Probe(CoreUtils::Box(7));
    EXPECT_EQ(NOERROR, list->PeekLast(fetched)) << "PeekLast of an empty list";
    EXPECT_EQ(nullptr, fetched.Get()) << "PeekLast gives nothing";

    fetched = IInteger::Probe(CoreUtils::Box(7));
    EXPECT_EQ(NOERROR, list->Poll(fetched)) << "Poll of an empty list";
    EXPECT_EQ(nullptr, fetched.Get()) << "Poll gives nothing";

    fetched = IInteger::Probe(CoreUtils::Box(7));
    EXPECT_EQ(NOERROR, list->PollFirst(fetched)) << "PollFirst of an empty list";
    EXPECT_EQ(nullptr, fetched.Get()) << "PollFirst gives nothing";

    fetched = IInteger::Probe(CoreUtils::Box(7));
    EXPECT_EQ(NOERROR, list->PollLast(fetched)) << "PollLast of an empty list";
    EXPECT_EQ(nullptr, fetched.Get()) << "PollLast gives nothing";

    EXPECT_EQ(0, SizeOf(list)) << "polling nothing leaves nothing changed";
}

//-------------------------------------------------------------------------
// Which indexes fall inside the list and which do not.
//
// LinkedList asks using two different questions, though it says "index" for
// both. Asking for an element (get, set, remove) admits only indexes that
// stand for something already there: 0 .. size-1. Asking for a place (add
// at an index, or a list iterator starting there) admits one past the end
// as well: 0 .. size. Android draws the same line with
// checkElementIndex and checkPositionIndex.
//-------------------------------------------------------------------------

TEST(LinkedListTest, AnIndexAskedOfAListThatDoesNotReachIt)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_TRUE(list != nullptr);

    AutoPtr<IInteger> zero = CoreUtils::Box(0);
    AutoPtr<IInteger> one = CoreUtils::Box(1);
    AutoPtr<IInteger> two = CoreUtils::Box(2);
    EXPECT_EQ(NOERROR, list->Add(zero));
    EXPECT_EQ(NOERROR, list->Add(one));
    EXPECT_EQ(NOERROR, list->Add(two));
    ASSERT_EQ(3, SizeOf(list));

    // The further end is one step short of the size for these three.
    static const Integer OUTSIDE[] = { -1, 3, 4, 100 };
    for (Integer i = 0; i < 4; ++i) {
        Integer index = OUTSIDE[i];

        AutoPtr<IInterface> got = IInteger::Probe(CoreUtils::Box(7));
        EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Get(index, got))
                << "Get at " << index;

        EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                  list->Set(index, CoreUtils::Box(9)))
                << "Set at " << index;

        EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Remove(index))
                << "Remove at " << index;
    }

    // The last place there is, is still within reach.
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, list->Get(2, got)) << "Get at the last index";
    EXPECT_EQ(2, IntOf(got)) << "what stands at the last index";

    // Nothing was changed by anything that was refused.
    EXPECT_EQ(3, SizeOf(list)) << "a list that refused has not been changed";
    EXPECT_EQ(NOERROR, list->Get(0, got));
    EXPECT_EQ(0, IntOf(got)) << "the first is still first";
}

TEST(LinkedListTest, APlaceAskedOfAListReachesOneStepFurther)
{
    // A place is not an element: adding at index size appends, and asking
    // for an iterator that begins one past the end is allowed. Those two
    // are the difference between the two questions.
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_TRUE(list != nullptr);

    AutoPtr<IInteger> zero = CoreUtils::Box(0);
    EXPECT_EQ(NOERROR, list->Add(0, zero)) << "adding at the end of an empty list";
    ASSERT_EQ(1, SizeOf(list));

    EXPECT_EQ(NOERROR, list->Add(1, CoreUtils::Box(1)))
            << "adding at index size appends";
    ASSERT_EQ(2, SizeOf(list));

    EXPECT_EQ(NOERROR, list->Add(0, CoreUtils::Box(-1)))
            << "adding at the beginning";
    ASSERT_EQ(3, SizeOf(list));

    // Now the list holds -1, 0, 1 in that order.
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, list->Get(0, got));
    EXPECT_EQ(-1, IntOf(got)) << "what adding at the beginning put first";
    EXPECT_EQ(NOERROR, list->Get(1, got));
    EXPECT_EQ(0, IntOf(got));
    EXPECT_EQ(NOERROR, list->Get(2, got));
    EXPECT_EQ(1, IntOf(got));

    // But one past this end is one past every end.
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Add(4, CoreUtils::Box(4)))
            << "adding two past the end";
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Add(-1, CoreUtils::Box(4)))
            << "adding below the beginning";
    EXPECT_EQ(3, SizeOf(list)) << "a list that refused has not been changed";
}

//-------------------------------------------------------------------------
// A deque gives back in one order from one end and the other order from
// the other.
//-------------------------------------------------------------------------

TEST(LinkedListTest, WhatGoesInAtEachEndAndComesOutAgain)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_TRUE(list != nullptr);

    // push/pop is the stack reading of it: last in, first out. push puts
    // at the front, so what was pushed last is what pop hands back.
    EXPECT_EQ(NOERROR, list->Push(CoreUtils::Box(10)));
    EXPECT_EQ(NOERROR, list->Push(CoreUtils::Box(20)));
    EXPECT_EQ(NOERROR, list->Push(CoreUtils::Box(30)));
    ASSERT_EQ(3, SizeOf(list));

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, list->Pop(got));
    EXPECT_EQ(30, IntOf(got)) << "pop takes what was pushed last";
    EXPECT_EQ(NOERROR, list->Pop(got));
    EXPECT_EQ(20, IntOf(got));
    EXPECT_EQ(NOERROR, list->Pop(got));
    EXPECT_EQ(10, IntOf(got));
    EXPECT_EQ(0, SizeOf(list));

    // And it is empty now, so it refuses again - the list has come back
    // to the state the first of these cases began in.
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, list->Pop(got))
            << "a stack that has been emptied refuses to pop";

    // addLast/getLast and addFirst/getFirst are the two ends.
    EXPECT_EQ(NOERROR, list->AddLast(CoreUtils::Box(1)));
    EXPECT_EQ(NOERROR, list->AddLast(CoreUtils::Box(2)));
    EXPECT_EQ(NOERROR, list->AddFirst(CoreUtils::Box(3)));
    ASSERT_EQ(3, SizeOf(list));

    EXPECT_EQ(NOERROR, list->GetFirst(got));
    EXPECT_EQ(3, IntOf(got)) << "what addFirst put first";
    EXPECT_EQ(NOERROR, list->GetLast(got));
    EXPECT_EQ(2, IntOf(got)) << "what addLast put last";

    EXPECT_EQ(NOERROR, list->RemoveFirst());
    EXPECT_EQ(NOERROR, list->RemoveLast());
    ASSERT_EQ(1, SizeOf(list));
    EXPECT_EQ(NOERROR, list->GetFirst(got));
    EXPECT_EQ(1, IntOf(got)) << "only the middle one is left";
}

//-------------------------------------------------------------------------
// A list asked to take itself in.
//
// addAll with the list itself standing for the collection is the one ask
// that tells whether an implementation reads the collection as it goes or
// takes it in whole first. Read it as it goes and every thing put on the end
// is the next thing to be copied off it; there would be no end to that.
// java/util/LinkedList takes the collection into an array before it links
// anything (Object[] a = c.toArray(), then addAll(int, Collection) links
// from that array), so what goes in is what was there when the call began.
// One element in hand, one element goes in, two altogether.
//-------------------------------------------------------------------------

TEST(LinkedListTest, AListAskedToTakeInItselfDoublesWhatItHolds)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    ASSERT_NE(nullptr, list.Get());
    EXPECT_EQ(NOERROR, list->AddLast(CoreUtils::Box(1)));
    EXPECT_EQ(1, SizeOf(list));

    Boolean changed = false;
    EXPECT_EQ(NOERROR, list->AddAll(ICollection::Probe(list), &changed));
    EXPECT_TRUE(changed) << "it did change";
    EXPECT_EQ(2, SizeOf(list)) << "put in at the end of it";

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->Get(0, obj));
    EXPECT_EQ(1, IntOf(obj)) << "the one that was there";
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(1, obj));
    EXPECT_EQ(1, IntOf(obj)) << "the one that came in";

    // And asked with a place named for it: with one element in hand the
    // place after it is the end of it, so it comes to the same two.
    AutoPtr<ILinkedList> other = NewLinkedList();
    ASSERT_NE(nullptr, other.Get());
    EXPECT_EQ(NOERROR, other->AddLast(CoreUtils::Box(1)));
    changed = false;
    EXPECT_EQ(NOERROR, other->AddAll(1, ICollection::Probe(other), &changed));
    EXPECT_TRUE(changed) << "it did change";
    EXPECT_EQ(2, SizeOf(other)) << "put in at the place named for it";

    AutoPtr<IInterface> first, second;
    EXPECT_EQ(NOERROR, other->Get(0, first));
    EXPECT_EQ(NOERROR, other->Get(1, second));
    EXPECT_EQ(1, IntOf(first));
    EXPECT_EQ(1, IntOf(second));
}
