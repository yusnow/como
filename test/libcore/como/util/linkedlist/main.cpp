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
#include "como.util.CArrayList.h"
#include "como.util.CLinkedList.h"
#include "como.util.ICollection.h"
#include "como.util.IDeque.h"
#include "como.util.IIterator.h"
#include "como.util.IArrayList.h"
#include "como.util.IList.h"
#include "como.util.IListIterator.h"
#include "como.util.ILinkedList.h"
#include "libcore.h"
#include "como/core/CoreUtils.h"
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::IObject;
using como::core::CoreUtils;
using como::core::ICloneable;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::util::CArrayList;
using como::util::CArrayList;
using como::util::CLinkedList;
using como::util::ICollection;
using como::util::IDeque;
using como::util::IArrayList;
using como::util::IID_IArrayList;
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
//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       LinkedListTest.java
//
// testConstructor1, testConstructor3, testConstructor6, testEmpty, testSize,
// testOfferNull, testOffer, testAdd, testAddAll1, testAddAll5,
// testAddAll2_IndexOutOfBoundsException, testAddAll4_BadIndex, testPoll,
// testPeek, testElement, testRemove, testRemoveElement, testContains,
// testClear, testContainsAll, testRetainAll, testRemoveAll, testToArray,
// testToArray2, testIterator, testEmptyIterator, testIteratorOrdering,
// testIteratorRemove, testDescendingIterator, testDescendingIteratorOrdering,
// testDescendingIteratorRemove, testToString, testAddFirst, testPush,
// testPop, testOfferFirst, testOfferLast, testPollLast, testPeekFirst,
// testPeekLast, testFirstElement, testLastElement,
// testRemoveFirstOccurrence, testRemoveLastOccurrence.
//
// jsr166's SIZE is 20 and is kept here. Every expectation was read off a JDK
// on this machine. Unlike a ConcurrentLinkedQueue, a LinkedList does hold a
// nothing, so offering one is answered with 'yes' and it is held.
//
// Not carried over: testToArray_NullArg and testToArray1_BadArg, which both
// ask for toArray(T[]) and the exception it raises when the array is nothing
// or of the wrong kind; this list answers its elements as an array of its own
// making and has no array handed in to refuse.
//--------------------------------------------------------------------------

static const Integer LL_SIZE = 20;

static AutoPtr<ILinkedList> PopulatedList(
    /* [in] */ Integer n)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    for (Integer i = 0; i < n; i++) {
        EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(i)));
    }
    return list;
}

/** A gathering that holds the numbers 0 .. n-1. */
static AutoPtr<ICollection> GatheringOfTheNumbersUpTo(
    /* [in] */ Integer n)
{
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    for (Integer i = 0; i < n; i++) {
        list->Add(CoreUtils::Box(i));
    }
    return ICollection::Probe(list);
}

/** A list that has just been made holds nothing (testConstructor1). */
TEST(LinkedListTest, WhatIsHeldByAListThatHasJustBeenMade)
{
    EXPECT_EQ(0, SizeOf(NewLinkedList()));
}

/**
 * Nothing in the place of a gathering to start from is refused
 * (testConstructor3).
 */
TEST(LinkedListTest, NothingInThePlaceOfAGatheringToStartFromIsRefused)
{
    AutoPtr<ILinkedList> list;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CLinkedList::New((ICollection*)nullptr, IID_ILinkedList,
                    (IInterface**)&list));
}

/**
 * A list made from a gathering holds what that one held, in that order
 * (testConstructor6).
 */
TEST(LinkedListTest, WhatIsHeldByAListMadeFromAGathering)
{
    AutoPtr<ILinkedList> list;
    EXPECT_EQ(NOERROR, CLinkedList::New(GatheringOfTheNumbersUpTo(LL_SIZE),
            IID_ILinkedList, (IInterface**)&list));
    ASSERT_NE(nullptr, list.Get());
    ASSERT_EQ(LL_SIZE, SizeOf(list));

    AutoPtr<IInterface> head;
    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, list->Poll(head));
        EXPECT_EQ(i, IntOf(head));
    }
}

/** Whether a list holds nothing follows what went in (testEmpty). */
TEST(LinkedListTest, WhetherAListHoldsNothing)
{
    AutoPtr<ILinkedList> list = NewLinkedList();

    Boolean empty;
    EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->IsEmpty(empty));
    EXPECT_TRUE(empty);

    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(1)));
    EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->IsEmpty(empty));
    EXPECT_FALSE(empty);

    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(2)));
    EXPECT_EQ(NOERROR, list->Remove());
    EXPECT_EQ(NOERROR, list->Remove());
    EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/** The count follows what went in and what was taken out (testSize). */
TEST(LinkedListTest, TheCountOfAList)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    for (Integer i = 0; i < LL_SIZE; i++) {
        ASSERT_EQ(LL_SIZE - i, SizeOf(list));
        EXPECT_EQ(NOERROR, list->Remove());
    }
    for (Integer i = 0; i < LL_SIZE; i++) {
        ASSERT_EQ(i, SizeOf(list));
        EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(i)));
    }
}

/**
 * A nothing may be held by this list: offering one is answered with 'yes',
 * it is held at the front, and asking whether it is there is answered 'yes'
 * (testOfferNull).
 */
TEST(LinkedListTest, ANothingMayBeHeldByThisList)
{
    AutoPtr<ILinkedList> list = NewLinkedList();

    Boolean changed = false;
    EXPECT_EQ(NOERROR, list->Offer(nullptr, &changed));
    EXPECT_TRUE(changed);

    AutoPtr<IInterface> atFront;
    EXPECT_EQ(NOERROR, list->Get(0, atFront));
    EXPECT_TRUE(nullptr == atFront);

    Boolean holds;
    EXPECT_EQ(NOERROR, list->Contains(nullptr, holds));
    EXPECT_TRUE(holds);
}

/** Offering and adding are both answered with 'yes' (testOffer, testAdd). */
TEST(LinkedListTest, OfferingAndAddingAreBothAnsweredWithYes)
{
    AutoPtr<ILinkedList> list = NewLinkedList();

    Boolean changed;
    changed = false;
    EXPECT_EQ(NOERROR, list->Offer(CoreUtils::Box(0), &changed));
    EXPECT_TRUE(changed);
    changed = false;
    EXPECT_EQ(NOERROR, list->Offer(CoreUtils::Box(1), &changed));
    EXPECT_TRUE(changed);

    for (Integer i = 0; i < LL_SIZE; i++) {
        ASSERT_EQ(i + 2, SizeOf(list));
        changed = false;
        EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(i), &changed));
        EXPECT_TRUE(changed);
    }
}

/**
 * Nothing where a gathering is wanted is refused, and an empty one changes
 * nothing while a full one is taken in order (testAddAll1, testAddAll5).
 */
TEST(LinkedListTest, WhatIsHandedOverToAListAsAGathering)
{
    AutoPtr<ILinkedList> list = NewLinkedList();

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, list->AddAll(nullptr));

    Boolean changed = true;
    EXPECT_EQ(NOERROR, list->AddAll(GatheringOfTheNumbersUpTo(0), &changed));
    EXPECT_FALSE(changed);

    changed = false;
    EXPECT_EQ(NOERROR, list->AddAll(GatheringOfTheNumbersUpTo(LL_SIZE),
            &changed));
    EXPECT_TRUE(changed);
    ASSERT_EQ(LL_SIZE, SizeOf(list));

    AutoPtr<IInterface> head;
    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, list->Poll(head));
        EXPECT_EQ(i, IntOf(head));
    }
}

/**
 * Handing a gathering in at a place that is not in the list is refused
 * (testAddAll2_IndexOutOfBoundsException, testAddAll4_BadIndex).
 */
TEST(LinkedListTest, APlaceThatIsNotInTheListIsRefused)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(1)));

    AutoPtr<ILinkedList> other = NewLinkedList();
    EXPECT_EQ(NOERROR, other->Add(CoreUtils::Box(1)));

    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->AddAll(4, ICollection::Probe(other)));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->AddAll(-1, ICollection::Probe(other)));

    // A place that is in the list is taken in: the very end, and the front.
    EXPECT_EQ(NOERROR, list->AddAll(1, ICollection::Probe(other)));
    ASSERT_EQ(2, SizeOf(list));
    EXPECT_EQ(NOERROR, list->AddAll(0, ICollection::Probe(other)));
    ASSERT_EQ(3, SizeOf(list));
}

/** Taking one out answers them in that order, then nothing (testPoll). */
TEST(LinkedListTest, WhatIsTakenOutOfAListComesInThatOrder)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    AutoPtr<IInterface> head;
    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, list->Poll(head));
        EXPECT_EQ(i, IntOf(head));
    }
    EXPECT_EQ(NOERROR, list->Poll(head));
    EXPECT_TRUE(nullptr == head);
}

/** What stands at the front is answered without taking it out (testPeek). */
TEST(LinkedListTest, WhatStandsAtTheFrontOfAList)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    AutoPtr<IInterface> head, taken;
    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, list->Peek(head));
        EXPECT_EQ(i, IntOf(head));
        EXPECT_EQ(NOERROR, list->Poll(taken));
        EXPECT_EQ(i, IntOf(taken));
        EXPECT_EQ(NOERROR, list->Peek(head));
        EXPECT_TRUE(nullptr == head || IntOf(head) != i);
    }
    EXPECT_EQ(NOERROR, list->Peek(head));
    EXPECT_TRUE(nullptr == head);
}

/** What stands at the front is what a list says it is (testElement). */
TEST(LinkedListTest, WhatAListSaysStandsAtItsFront)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    AutoPtr<IInterface> head, taken;
    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, list->Element(head));
        EXPECT_EQ(i, IntOf(head));
        EXPECT_EQ(NOERROR, list->Poll(taken));
        EXPECT_EQ(i, IntOf(taken));
    }
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, list->Element(head));
}

/** Letting go of the one at the front runs out (testRemove). */
TEST(LinkedListTest, LettingGoOfTheOneAtTheFrontOfAListRunsOut)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    AutoPtr<IInterface> head;
    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, list->Remove(&head));
        EXPECT_EQ(i, IntOf(head));
    }
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, list->Remove(&head));
}

/** Letting go of one that is held (testRemoveElement). */
TEST(LinkedListTest, LettingGoOfOneThatAListHolds)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    Boolean holds, changed;
    for (Integer i = 1; i < LL_SIZE; i += 2) {
        EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(i), holds));
        EXPECT_TRUE(holds);
        changed = false;
        EXPECT_EQ(NOERROR, list->Remove(CoreUtils::Box(i), &changed));
        EXPECT_TRUE(changed);
        EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(i), holds));
        EXPECT_FALSE(holds);
        EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(i - 1), holds));
        EXPECT_TRUE(holds);
    }
    for (Integer i = 0; i < LL_SIZE; i += 2) {
        EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(i), holds));
        EXPECT_TRUE(holds);
        changed = false;
        EXPECT_EQ(NOERROR, list->Remove(CoreUtils::Box(i), &changed));
        EXPECT_TRUE(changed);
        EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(i), holds));
        EXPECT_FALSE(holds);
        changed = true;
        EXPECT_EQ(NOERROR, list->Remove(CoreUtils::Box(i + 1), &changed));
        EXPECT_FALSE(changed);
        EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(i + 1), holds));
        EXPECT_FALSE(holds);
    }

    Boolean empty;
    EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/** Whether one is held follows what has been taken out (testContains). */
TEST(LinkedListTest, WhetherOneIsHeldByAList)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    AutoPtr<IInterface> head;
    Boolean holds;
    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(i), holds));
        EXPECT_TRUE(holds);
        EXPECT_EQ(NOERROR, list->Poll(head));
        EXPECT_EQ(NOERROR, list->Contains(CoreUtils::Box(i), holds));
        EXPECT_FALSE(holds);
    }
}

/** Emptying a list takes everything out of it (testClear). */
TEST(LinkedListTest, EmptyingAListTakesEverythingOutOfIt)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    EXPECT_EQ(NOERROR, list->Clear());
    Boolean empty;
    EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->IsEmpty(empty));
    EXPECT_TRUE(empty);
    EXPECT_EQ(0, SizeOf(list));

    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(1)));
    EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->IsEmpty(empty));
    EXPECT_FALSE(empty);

    EXPECT_EQ(NOERROR, list->Clear());
    EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/** Whether every one of a gathering is held (testContainsAll). */
TEST(LinkedListTest, WhetherEveryOneOfAGatheringIsHeldByAList)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);
    AutoPtr<ILinkedList> other = NewLinkedList();

    Boolean holds;
    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->ContainsAll(ICollection::Probe(other), holds));
        EXPECT_TRUE(holds);
        EXPECT_EQ(NOERROR, ICollection::Probe(other.Get())->ContainsAll(ICollection::Probe(list), holds));
        EXPECT_FALSE(holds);
        EXPECT_EQ(NOERROR, other->Add(CoreUtils::Box(i)));
    }
    EXPECT_EQ(NOERROR, ICollection::Probe(other.Get())->ContainsAll(ICollection::Probe(list), holds));
    EXPECT_TRUE(holds);
}

/** Keeping only what a gathering holds (testRetainAll). */
TEST(LinkedListTest, KeepingOnlyWhatAGatheringHolds)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);
    AutoPtr<ILinkedList> other = PopulatedList(LL_SIZE);

    Boolean holds, changed;
    for (Integer i = 0; i < LL_SIZE; i++) {
        changed = i == 0;
        EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->RetainAll(ICollection::Probe(other), &changed));
        EXPECT_EQ(i != 0, changed);
        EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->ContainsAll(ICollection::Probe(other), holds));
        EXPECT_TRUE(holds);
        ASSERT_EQ(LL_SIZE - i, SizeOf(list));
        EXPECT_EQ(NOERROR, other->Remove());
    }
}

/** Letting go of every one a gathering holds (testRemoveAll). */
TEST(LinkedListTest, LettingGoOfEveryOneAGatheringHolds)
{
    Boolean changed, holds;
    for (Integer i = 1; i < LL_SIZE; i++) {
        AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);
        AutoPtr<ILinkedList> other = PopulatedList(i);

        changed = false;
        EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->RemoveAll(ICollection::Probe(other), &changed));
        EXPECT_TRUE(changed);
        ASSERT_EQ(LL_SIZE - i, SizeOf(list));

        AutoPtr<IInterface> head;
        for (Integer j = 0; j < i; j++) {
            EXPECT_EQ(NOERROR, other->Remove(&head));
            EXPECT_EQ(NOERROR, list->Contains(head, holds));
            EXPECT_FALSE(holds);
        }
    }
}

/**
 * The elements asked for as an array come back in that order, and are the
 * very ones the list holds (testToArray).
 */
TEST(LinkedListTest, TheElementsOfAListAskedForAsAnArray)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    Array<IInterface*> ar;
    Array<IInterface*>* arHeld = nullptr;
    ASSERT_EQ(NOERROR, ICollection::Probe(list.Get())->ToArray(&arHeld));
    if (nullptr != arHeld) { ar = *arHeld; delete arHeld; }
    ASSERT_EQ(LL_SIZE, ar.GetLength());

    AutoPtr<IInterface> head;
    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, list->Poll(head));
        EXPECT_EQ(head.Get(), ar[i]);
    }
}

/**
 * The elements asked for as an array of a named interface come back in that
 * order too (testToArray2). What jsr166 asks of toArray(T[]) - that the array
 * handed in is the one filled in - has no counterpart here, since this list
 * makes an array of its own.
 */
TEST(LinkedListTest, TheElementsOfAListAskedForAsAnArrayOfANamedInterface)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    Array<IInterface*> ar;
    Array<IInterface*>* arHeld = nullptr;
    ASSERT_EQ(NOERROR, ICollection::Probe(list.Get())->ToArray(IID_IInteger, &arHeld));
    if (nullptr != arHeld) { ar = *arHeld; delete arHeld; }
    ASSERT_EQ(LL_SIZE, ar.GetLength());

    for (Integer i = 0; i < LL_SIZE; i++) {
        ASSERT_TRUE(nullptr != IInteger::Probe(ar[i]));
        EXPECT_EQ(i, IntOf(ar[i]));
    }
}

/** An iterator walks every one the list holds (testIterator). */
TEST(LinkedListTest, AnIteratorOverAListWalksEveryOneItHolds)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, list->GetIterator(it));

    Boolean more, holds;
    AutoPtr<IInterface> obj;
    Integer walked = 0;
    while (it->HasNext(more), more) {
        ASSERT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(NOERROR, list->Contains(obj, holds));
        EXPECT_TRUE(holds);
        walked++;
    }
    EXPECT_EQ(LL_SIZE, walked);

    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));
}

/** An iterator over a list that holds nothing has nothing to hand over. */
TEST(LinkedListTest, AnIteratorOverAListThatHoldsNothing)
{
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, NewLinkedList()->GetIterator(it));

    Boolean more;
    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));
}

/** An iterator walks them in that order (testIteratorOrdering). */
TEST(LinkedListTest, AnIteratorOverAListWalksThemInThatOrder)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(1)));
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(2)));
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(3)));

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, list->GetIterator(it));

    Boolean more;
    AutoPtr<IInterface> obj;
    Integer walking = 0;
    while (it->HasNext(more), more) {
        ASSERT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(++walking, IntOf(obj));
    }
    EXPECT_EQ(3, walking);
}

/**
 * What an iterator has handed over can be let go of through it
 * (testIteratorRemove).
 */
TEST(LinkedListTest, WhatAnIteratorHasHandedOverCanBeLetGoOfThroughIt)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(1)));
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(2)));
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(3)));

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, list->GetIterator(it));

    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(1, IntOf(obj));
    EXPECT_EQ(NOERROR, it->Remove());

    ASSERT_EQ(NOERROR, list->GetIterator(it));
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(2, IntOf(obj));
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(3, IntOf(obj));

    Boolean more;
    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);
}

/** An iterator that walks backwards walks every one (testDescendingIterator). */
TEST(LinkedListTest, AnIteratorThatWalksBackwardsWalksEveryOne)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, IDeque::Probe(list)->GetDescendingIterator(it));

    Boolean more, holds;
    AutoPtr<IInterface> obj;
    Integer walked = 0;
    while (it->HasNext(more), more) {
        ASSERT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(NOERROR, list->Contains(obj, holds));
        EXPECT_TRUE(holds);
        walked++;
    }
    EXPECT_EQ(LL_SIZE, walked);

    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));
}

/** An iterator that walks backwards walks them in the other order. */
TEST(LinkedListTest, AnIteratorThatWalksBackwardsWalksThemInTheOtherOrder)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(3)));
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(2)));
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(1)));

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, IDeque::Probe(list)->GetDescendingIterator(it));

    Boolean more;
    AutoPtr<IInterface> obj;
    Integer walking = 0;
    while (it->HasNext(more), more) {
        ASSERT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(++walking, IntOf(obj));
    }
    EXPECT_EQ(3, walking);
}

/**
 * What an iterator that walks backwards has handed over can be let go of
 * through it (testDescendingIteratorRemove).
 */
TEST(LinkedListTest, WhatABackwardsIteratorHasHandedOverCanBeLetGoOfThroughIt)
{
    AutoPtr<ILinkedList> list = NewLinkedList();
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(3)));
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(2)));
    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(1)));

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, IDeque::Probe(list)->GetDescendingIterator(it));

    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(1, IntOf(obj));
    EXPECT_EQ(NOERROR, it->Remove());

    ASSERT_EQ(NOERROR, IDeque::Probe(list)->GetDescendingIterator(it));
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(2, IntOf(obj));
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(3, IntOf(obj));

    Boolean more;
    EXPECT_EQ(NOERROR, it->HasNext(more));
    EXPECT_FALSE(more);
}

/** What is said of a list names every one of them (testToString). */
TEST(LinkedListTest, WhatIsSaidOfAListNamesEveryOne)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    AutoPtr<IObject> said = IObject::Probe(list);
    ASSERT_NE(nullptr, said.Get());
    String desc;
    EXPECT_EQ(NOERROR, said->ToString(desc));
    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_TRUE(desc.Contains(String::Format("%d", i)));
    }
}

/** Putting one in at the front makes it what stands there (testAddFirst). */
TEST(LinkedListTest, PuttingOneInAtTheFront)
{
    AutoPtr<ILinkedList> list = PopulatedList(3);

    EXPECT_EQ(NOERROR, list->AddFirst(CoreUtils::Box(4)));

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, list->Peek(head));
    EXPECT_EQ(4, IntOf(head));
    EXPECT_EQ(NOERROR, list->PeekFirst(head));
    EXPECT_EQ(4, IntOf(head));
}

/** Pushing one in makes it what stands at the front (testPush). */
TEST(LinkedListTest, PushingOneIn)
{
    AutoPtr<ILinkedList> list = PopulatedList(3);

    EXPECT_EQ(NOERROR, list->Push(CoreUtils::Box(4)));

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, list->PeekFirst(head));
    EXPECT_EQ(4, IntOf(head));
}

/** Popping takes what stands at the front out, and runs out (testPop). */
TEST(LinkedListTest, PoppingTakesWhatStandsAtTheFrontOut)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    AutoPtr<IInterface> head;
    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, list->Pop(head));
        EXPECT_EQ(i, IntOf(head));
    }
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, list->Pop(head));
}

/** Offering one at either end is answered with 'yes'. */
TEST(LinkedListTest, OfferingOneAtEitherEnd)
{
    AutoPtr<ILinkedList> list = NewLinkedList();

    Boolean changed = false;
    EXPECT_EQ(NOERROR, list->OfferFirst(CoreUtils::Box(0), &changed));
    EXPECT_TRUE(changed);
    changed = false;
    EXPECT_EQ(NOERROR, list->OfferFirst(CoreUtils::Box(1), &changed));
    EXPECT_TRUE(changed);

    AutoPtr<IInterface> head;
    EXPECT_EQ(NOERROR, list->PeekFirst(head));
    EXPECT_EQ(1, IntOf(head));
    EXPECT_EQ(NOERROR, list->PeekLast(head));
    EXPECT_EQ(0, IntOf(head));

    changed = false;
    EXPECT_EQ(NOERROR, list->OfferLast(CoreUtils::Box(2), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, list->PeekLast(head));
    EXPECT_EQ(2, IntOf(head));
}

/** Taking one out at the far end comes in the other order (testPollLast). */
TEST(LinkedListTest, TakingOneOutAtTheFarEnd)
{
    AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);

    AutoPtr<IInterface> tail;
    for (Integer i = LL_SIZE - 1; i >= 0; i--) {
        EXPECT_EQ(NOERROR, list->PollLast(tail));
        EXPECT_EQ(i, IntOf(tail));
    }
    EXPECT_EQ(NOERROR, list->PollLast(tail));
    EXPECT_TRUE(nullptr == tail);
}

/** What stands at either end is answered without taking it out. */
TEST(LinkedListTest, WhatStandsAtEitherEnd)
{
    AutoPtr<ILinkedList> first = PopulatedList(LL_SIZE);
    AutoPtr<IInterface> head, taken;

    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, first->PeekFirst(head));
        EXPECT_EQ(i, IntOf(head));
        EXPECT_EQ(NOERROR, first->PollFirst(taken));
        EXPECT_EQ(i, IntOf(taken));
        EXPECT_EQ(NOERROR, first->PeekFirst(head));
        EXPECT_TRUE(nullptr == head || IntOf(head) != i);
    }
    EXPECT_EQ(NOERROR, first->PeekFirst(head));
    EXPECT_TRUE(nullptr == head);

    AutoPtr<ILinkedList> last = PopulatedList(LL_SIZE);
    for (Integer i = LL_SIZE - 1; i >= 0; i--) {
        EXPECT_EQ(NOERROR, last->PeekLast(head));
        EXPECT_EQ(i, IntOf(head));
        EXPECT_EQ(NOERROR, last->PollLast(taken));
        EXPECT_EQ(i, IntOf(taken));
        EXPECT_EQ(NOERROR, last->PeekLast(head));
        EXPECT_TRUE(nullptr == head || IntOf(head) != i);
    }
    EXPECT_EQ(NOERROR, last->PeekLast(head));
    EXPECT_TRUE(nullptr == head);
}

/** What stands at either end is what a list says it is. */
TEST(LinkedListTest, WhatAListSaysStandsAtEitherEnd)
{
    AutoPtr<ILinkedList> first = PopulatedList(LL_SIZE);
    AutoPtr<IInterface> head, taken;

    for (Integer i = 0; i < LL_SIZE; i++) {
        EXPECT_EQ(NOERROR, first->GetFirst(head));
        EXPECT_EQ(i, IntOf(head));
        EXPECT_EQ(NOERROR, first->PollFirst(taken));
        EXPECT_EQ(i, IntOf(taken));
    }
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, first->GetFirst(head));

    AutoPtr<ILinkedList> last = PopulatedList(LL_SIZE);
    for (Integer i = LL_SIZE - 1; i >= 0; i--) {
        EXPECT_EQ(NOERROR, last->GetLast(head));
        EXPECT_EQ(i, IntOf(head));
        EXPECT_EQ(NOERROR, last->PollLast(taken));
        EXPECT_EQ(i, IntOf(taken));
    }
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, last->GetLast(head));
    EXPECT_EQ(NOERROR, last->PeekLast(head));
    EXPECT_TRUE(nullptr == head);
}

/**
 * Letting go of the first or the last one that is held, whichever end is
 * asked.
 */
TEST(LinkedListTest, LettingGoOfTheFirstOrTheLastOneThatIsHeld)
{
    {
        AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);
        Boolean changed;
        for (Integer i = 1; i < LL_SIZE; i += 2) {
            changed = false;
            EXPECT_EQ(NOERROR, list->RemoveFirstOccurrence(CoreUtils::Box(i),
                    &changed));
            EXPECT_TRUE(changed);
        }
        for (Integer i = 0; i < LL_SIZE; i += 2) {
            changed = false;
            EXPECT_EQ(NOERROR, list->RemoveFirstOccurrence(CoreUtils::Box(i),
                    &changed));
            EXPECT_TRUE(changed);
            changed = true;
            EXPECT_EQ(NOERROR, list->RemoveFirstOccurrence(
                    CoreUtils::Box(i + 1), &changed));
            EXPECT_FALSE(changed);
        }
        Boolean empty;
        EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->IsEmpty(empty));
        EXPECT_TRUE(empty);
    }
    {
        AutoPtr<ILinkedList> list = PopulatedList(LL_SIZE);
        Boolean changed;
        for (Integer i = 1; i < LL_SIZE; i += 2) {
            changed = false;
            EXPECT_EQ(NOERROR, list->RemoveLastOccurrence(CoreUtils::Box(i),
                    &changed));
            EXPECT_TRUE(changed);
        }
        for (Integer i = 0; i < LL_SIZE; i += 2) {
            changed = false;
            EXPECT_EQ(NOERROR, list->RemoveLastOccurrence(CoreUtils::Box(i),
                    &changed));
            EXPECT_TRUE(changed);
            changed = true;
            EXPECT_EQ(NOERROR, list->RemoveLastOccurrence(
                    CoreUtils::Box(i + 1), &changed));
            EXPECT_FALSE(changed);
        }
        Boolean empty;
        EXPECT_EQ(NOERROR, ICollection::Probe(list.Get())->IsEmpty(empty));
        EXPECT_TRUE(empty);
    }
}





//---- What java answers to a scripted run of a linked list ----

using como::Object;
using como::util::IList;
using como::util::IListIterator;
using como::util::IDeque;
using como::util::CLinkedList;
using como::util::CArrayList;
using como::util::IID_ICollection;
using como::util::IID_IDeque;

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
static String AskOfALinkedList(
    /* [in] */ const char* row)
{
    AutoPtr<IDeque> deque;
    AutoPtr<IList> list;
    AutoPtr<IList> window;
    AutoPtr<IIterator> it;
    AutoPtr<IListIterator> listIt;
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

        Integer colon = step.IndexOf(":");
        String op = (colon < 0) ? step : step.Substring(0, colon);
        String rest = (colon < 0) ? String("")
                                  : step.Substring(colon + 1, step.GetLength());

        // The three ways of making one come first: they are the only steps
        // that can be asked when there is no deque at all.
        if (step.Equals("n")) {
            deque = nullptr;
            list = nullptr;
            window = nullptr;
            it = nullptr;
            listIt = nullptr;
            ECode ec = CLinkedList::New(IID_IDeque, (IInterface**)&deque);
            AppendOutcome(out, ec);
            continue;
        }
        if (step.StartsWith("nr:")) {
            deque = nullptr;
            list = nullptr;
            window = nullptr;
            it = nullptr;
            listIt = nullptr;
            ECode ec = CLinkedList::New(IID_IDeque, (IInterface**)&deque);
            AppendOutcome(out, ec);
            continue;
        }
        if (step.StartsWith("nc:")) {
            AutoPtr<ICollection> source = ListOf(step.Substring(3, step.GetLength()));
            deque = nullptr;
            list = nullptr;
            window = nullptr;
            it = nullptr;
            listIt = nullptr;
            ECode ec = CLinkedList::New(source, IID_IDeque, (IInterface**)&deque);
            AppendOutcome(out, ec);
            continue;
        }

        if (nullptr == deque.Get()) {
            AppendAnswer(out, String("!NullPointerException"));
            continue;
        }
        AutoPtr<ICollection> collection = ICollection::Probe(deque.Get());
        if (nullptr == list.Get()) {
            list = IList::Probe(deque.Get());
        }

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
            /** ~ stands for one place holding nothing, not for no collection. */
            AutoPtr<ICollection> source = ListOf(tokens);
            ECode ec = collection->AddAll(source, &changed);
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
        else if (op.Equals("gt")) {
            AutoPtr<IInterface> one;
            ECode ec = list->Get(atoi(rest.string()), one);
            AppendOne(out, ec, one.Get());
        }
        else if (op.Equals("st")) {
            Integer comma = rest.IndexOf(",");
            IInterface* prev = nullptr;
            ECode ec = list->Set(atoi(rest.Substring(0, comma).string()),
                    BoxedIn(rest.Substring(comma + 1, rest.GetLength())), &prev);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, TextOf(prev));
            }
            if (nullptr != prev) {
                prev->Release();
            }
        }
        else if (op.Equals("adi")) {
            Integer comma = rest.IndexOf(",");
            AppendOutcome(out, list->Add(atoi(rest.Substring(0, comma).string()),
                    BoxedIn(rest.Substring(comma + 1, rest.GetLength()))));
        }
        else if (op.Equals("rmi")) {
            IInterface* taken = nullptr;
            ECode ec = list->Remove(atoi(rest.string()), &taken);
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
        else if (op.Equals("io") || op.Equals("lio")) {
            Integer index = -1;
            AutoPtr<IInterface> one = BoxedIn(rest);
            ECode ec = op.Equals("io") ? list->IndexOf(one, index)
                                       : list->LastIndexOf(one, index);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%d", index));
        }
        else if (op.Equals("li")) {
            listIt = nullptr;
            AppendOutcome(out, list->GetListIterator(listIt));
        }
        else if (op.Equals("lin")) {
            AutoPtr<IInterface> one;
            ECode ec = (nullptr == listIt.Get()) ? como::core::E_NULL_POINTER_EXCEPTION
                                                : listIt->Next(one);
            AppendOne(out, ec, one.Get());
        }
        else if (op.Equals("lir")) {
            AppendOutcome(out, (nullptr == listIt.Get()) ? como::core::E_NULL_POINTER_EXCEPTION
                                                        : listIt->Remove());
        }
        else if (op.Equals("lis")) {
            AutoPtr<IInterface> one = BoxedIn(rest);
            AppendOutcome(out, (nullptr == listIt.Get()) ? como::core::E_NULL_POINTER_EXCEPTION
                                                        : listIt->Set(one));
        }
        else if (op.Equals("lia")) {
            AutoPtr<IInterface> one = BoxedIn(rest);
            AppendOutcome(out, (nullptr == listIt.Get()) ? como::core::E_NULL_POINTER_EXCEPTION
                                                        : listIt->Add(one));
        }
        else if (op.Equals("sub")) {
            Integer comma = rest.IndexOf(",");
            window = nullptr;
            AppendOutcome(out, list->SubList(atoi(rest.Substring(0, comma).string()),
                    atoi(rest.Substring(comma + 1, rest.GetLength()).string()), window));
        }
        else if (op.Equals("ssz")) {
            if (nullptr == window.Get()) {
                AppendAnswer(out, String("!NullPointerException"));
            }
            else {
                Integer size = -1;
                ECode ec = window->GetSize(size);
                AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                             : String::Format("%d", size));
            }
        }
        else if (op.Equals("sget")) {
            AutoPtr<IInterface> one;
            ECode ec = (nullptr == window.Get()) ? como::core::E_NULL_POINTER_EXCEPTION
                                                : window->Get(atoi(rest.string()), one);
            AppendOne(out, ec, one.Get());
        }
        else if (op.Equals("sset")) {
            Integer comma = rest.IndexOf(",");
            IInterface* prev = nullptr;
            ECode ec = (nullptr == window.Get())
                    ? como::core::E_NULL_POINTER_EXCEPTION
                    : window->Set(atoi(rest.Substring(0, comma).string()),
                            BoxedIn(rest.Substring(comma + 1, rest.GetLength())), &prev);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, TextOf(prev));
            }
            if (nullptr != prev) {
                prev->Release();
            }
        }
        else if (op.Equals("ssadd")) {
            AutoPtr<IInterface> one = BoxedIn(rest);
            Boolean went = false;
            ECode ec = (nullptr == window.Get())
                    ? como::core::E_NULL_POINTER_EXCEPTION
                    : window->Add(one, &went);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, went ? String("true") : String("false"));
            }
        }
        else if (op.Equals("srm")) {
            AutoPtr<IInterface> one = BoxedIn(rest);
            Boolean went = false;
            ECode ec = (nullptr == window.Get())
                    ? como::core::E_NULL_POINTER_EXCEPTION
                    : window->Remove(one, &went);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, went ? String("true") : String("false"));
            }
        }
        else {
            AppendAnswer(out, String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfALinkedList {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfALinkedList JAVA_ANSWERED_OF_A_LINKED_LIST[] = {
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
    { "n;al:1;al:2;aas;sz;str;ta", "-|-|-|true|4|[1, 2, 1, 2]|1.2.1.2" },
    { "n;aas;sz;ie;str", "-|false|0|true|[]" },
    { "n;al:1;cl;aas;sz;ie;str", "-|-|-|false|0|true|[]" },
    { "n;aa:;sz;ie", "-|false|0|true" },
    { "n;af:~;sz", "-|-|1" },
    { "n;al:~;sz", "-|-|1" },
    { "n;a:~;sz", "-|true|1" },
    { "n;of:~;sz", "-|true|1" },
    { "n;ol:~;sz", "-|true|1" },
    { "n;o:~;sz", "-|true|1" },
    { "n;pu:~;sz", "-|-|1" },
    { "n;aa:~;sz", "-|true|1" },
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
    { "nc:1,~;sz;str", "-|2|[1, null]" },
    { "nc:~;sz", "-|1" },
    { "n;aa:1,~;sz;str", "-|true|2|[1, null]" },
    { "n;al:1;al:2;aa:3,~;sz;str", "-|-|-|true|4|[1, 2, 3, null]" },
    { "n;al:1;aas;sz;str", "-|-|true|2|[1, 1]" },
    { "n;al:1;al:2;al:3;aas;sz;str;ta", "-|-|-|-|true|6|[1, 2, 3, 1, 2, 3]|1.2.3.1.2.3" },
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
    { "n;al:1;al:2;al:3;aas;cl;sz;str", "-|-|-|-|true|-|0|[]" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_A_LINKED_LIST \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_LINKED_LIST) / sizeof(JAVA_ANSWERED_OF_A_LINKED_LIST[0])))

TEST(LinkedListTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_A_LINKED_LIST;  i++) {
        String got = AskOfALinkedList(JAVA_ANSWERED_OF_A_LINKED_LIST[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_LINKED_LIST[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_LINKED_LIST[i].spec;
    }
}
