//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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
#include "como.core.ICloneable.h"
#include "como.core.IInteger.h"
#include "como/core/CoreUtils.h"
#include "como.util.CArrayList.h"
#include "como.util.CHashSet.h"
#include "como.util.ICollection.h"
#include "como.util.IArrayList.h"
#include "como.util.IHashSet.h"
#include "como.util.IIterator.h"
#include "como.util.IList.h"
#include "como.util.IListIterator.h"
#include "como.util.ISet.h"
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::ICloneable;
using como::core::IInteger;
using como::util::CArrayList;
using como::util::CHashSet;
using como::util::ICollection;
using como::util::IArrayList;
using como::util::IID_IArrayList;
using como::util::IID_ICollection;
using como::util::IHashSet;
using como::util::IID_IHashSet;
using como::util::IIterator;
using como::util::IList;
using como::util::IListIterator;
using como::util::ISet;
using como::Object;

static AutoPtr<IInterface> BoxString(
    /* [in] */ const String& str)
{
    return CoreUtils::Box(str);
}

static String UnboxString(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(ICharSequence::Probe(obj));
}

static AutoPtr<IInterface> BoxInt(
    /* [in] */ Integer value)
{
    return CoreUtils::Box(value);
}

static Integer UnboxInt(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(IInteger::Probe(obj));
}

static AutoPtr<IArrayList> NewArrayList()
{
    AutoPtr<IArrayList> list;
    ECode ec = CArrayList::New(IID_IArrayList, (IInterface**)&list);
    EXPECT_EQ(NOERROR, ec);
    return list;
}

/** Fills a list with the numbers 0 to count - 1, in that order. */
static AutoPtr<IArrayList> NewListOfNumbers(
    /* [in] */ Integer count)
{
    AutoPtr<IArrayList> list = NewArrayList();
    if (nullptr == list.Get()) {
        return list;
    }
    for (Integer i = 0; i < count; i++) {
        EXPECT_EQ(NOERROR, list->Add(BoxInt(i)));
    }
    return list;
}

/** Says whether the list holds the numbers 0 to count - 1 in that order. */
static void ExpectNumbersInOrder(
    /* [in] */ IList* list,
    /* [in] */ Integer count)
{
    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(count, size);

    for (Integer i = 0; i < count; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj)) << "index: " << i;
        ASSERT_NE(nullptr, obj.Get()) << "index: " << i;
        EXPECT_EQ(i, UnboxInt(obj)) << "index: " << i;
    }
}

/** The same, said of the list as the component answers it. */
static void ExpectNumbersInOrder(
    /* [in] */ IArrayList* list,
    /* [in] */ Integer count)
{
    ExpectNumbersInOrder(IList::Probe(list), count);
}

TEST(ArrayListTest, ArrayListContainsTest)
{
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    Boolean contained;
    list->Contains(CoreUtils::Box(String("hello")), contained);
    EXPECT_FALSE(contained);
    list->Add(CoreUtils::Box(String("hello")));
    list->Add(CoreUtils::Box(String("world")));
    list->Contains(CoreUtils::Box(String("world")), contained);
    EXPECT_TRUE(contained);
}

TEST(ArrayListTest, ArrayListConstructedWithACapacityTest)
{
    AutoPtr<IArrayList> list;
    EXPECT_EQ(NOERROR, CArrayList::New(10, IID_IArrayList, (IInterface**)&list));
    ASSERT_NE(nullptr, list.Get());

    Integer size;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(0, size);

    EXPECT_EQ(NOERROR, list->Add(CoreUtils::Box(String("hello"))));
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(1, size);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->Get(0, obj));
    EXPECT_STREQ("hello", CoreUtils::Unbox(ICharSequence::Probe(obj)).string());

    // A negative capacity is refused.
    AutoPtr<IArrayList> refused;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            CArrayList::New(-1, IID_IArrayList, (IInterface**)&refused));
    EXPECT_EQ(nullptr, refused.Get());
}

/**
 * The metadata of the component must be able to describe the coclass: it
 * is what the FFI and the RPC resolve a method against. A list is also a
 * plain collection, and it is empty when it is made.
 */
TEST(ArrayListTest, TestIsRegisteredAsArrayList)
{
    AutoPtr<IArrayList> list = NewArrayList();
    ASSERT_NE(nullptr, list.Get());

    EXPECT_NE(nullptr, IList::Probe(list.Get()));
    EXPECT_NE(nullptr, ICollection::Probe(list.Get()));

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(0, size);

    Boolean empty = false;
    EXPECT_EQ(NOERROR, list->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // A list of a stated room, and a list made out of another collection,
    // are lists as well.
    AutoPtr<IArrayList> sized;
    EXPECT_EQ(NOERROR, CArrayList::New(10, IID_IArrayList,
            (IInterface**)&sized));
    ASSERT_NE(nullptr, sized.Get());
    EXPECT_EQ(NOERROR, sized->IsEmpty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<IArrayList> source = NewListOfNumbers(3);
    ASSERT_NE(nullptr, source.Get());

    AutoPtr<IArrayList> copy;
    EXPECT_EQ(NOERROR, CArrayList::New(ICollection::Probe(source),
            IID_IArrayList, (IInterface**)&copy));
    ASSERT_NE(nullptr, copy.Get());
    ExpectNumbersInOrder(IList::Probe(copy), 3);

    // A room that is not one is not the making of a list.
    AutoPtr<IArrayList> refused;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            CArrayList::New(-1, IID_IArrayList, (IInterface**)&refused));
}

/**
 * What is added to the end of the list is answered for, in the order it
 * was added, and an index that is not one of the list is not answered for
 * at all.
 */
TEST(ArrayListTest, TestWhatIsAddedIsAnsweredForInItsOrder)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(4);
    ASSERT_NE(nullptr, list.Get());
    ExpectNumbersInOrder(list, 4);

    // The end of the list is the place a plain Add puts an element in.
    EXPECT_EQ(NOERROR, list->Add(BoxInt(4)));
    ExpectNumbersInOrder(list, 5);

    // An index that is not one of the list is not answered for, and it is
    // not put in at either.
    AutoPtr<IInterface> obj;
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Get(-1, obj));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Get(5, obj));

    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->Add(-1, BoxInt(9)));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->Add(6, BoxInt(9)));
    ExpectNumbersInOrder(list, 5);
}

/**
 * An element put in at an index is put in in front of the one that is
 * there, and every element behind it moves one place up.
 */
TEST(ArrayListTest, TestAnElementPutInAtAnIndexMovesTheRestUp)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(3);
    ASSERT_NE(nullptr, list.Get());

    // In front of the first one: the whole list moves up.
    EXPECT_EQ(NOERROR, list->Add(0, BoxInt(100)));
    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(4, size);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->Get(0, obj));
    EXPECT_EQ(100, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(1, obj));
    EXPECT_EQ(0, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(3, obj));
    EXPECT_EQ(2, UnboxInt(obj));

    // In the middle of it: only what is behind the index moves up.
    AutoPtr<IArrayList> middle = NewListOfNumbers(3);
    ASSERT_NE(nullptr, middle.Get());
    EXPECT_EQ(NOERROR, middle->Add(1, BoxInt(100)));
    EXPECT_EQ(NOERROR, middle->Get(0, obj));
    EXPECT_EQ(0, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, middle->Get(1, obj));
    EXPECT_EQ(100, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, middle->Get(2, obj));
    EXPECT_EQ(1, UnboxInt(obj));

    // At the very end of it: nothing moves, and it is what a plain Add
    // does.
    AutoPtr<IArrayList> end = NewListOfNumbers(3);
    ASSERT_NE(nullptr, end.Get());
    EXPECT_EQ(NOERROR, end->Add(3, BoxInt(100)));
    EXPECT_EQ(NOERROR, end->Get(3, obj));
    EXPECT_EQ(100, UnboxInt(obj));
}

/**
 * What Set puts in takes the place of what is there without moving any
 * other element, and what it takes the place of is answered to the caller.
 */
TEST(ArrayListTest, TestSetPutsAnElementInThePlaceOfAnother)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(3);
    ASSERT_NE(nullptr, list.Get());

    AutoPtr<IInterface> prevObj;
    EXPECT_EQ(NOERROR, list->Set(1, BoxInt(100), &prevObj));
    ASSERT_NE(nullptr, prevObj.Get());
    EXPECT_EQ(1, UnboxInt(prevObj));

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->Get(0, obj));
    EXPECT_EQ(0, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(1, obj));
    EXPECT_EQ(100, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(2, obj));
    EXPECT_EQ(2, UnboxInt(obj));

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(3, size);

    // An index that is not one of the list is not put in at.
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->Set(-1, BoxInt(9)));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->Set(3, BoxInt(9)));
}

/**
 * An element is found by what it is: the walk of IndexOf runs from the
 * first element on, and the walk of LastIndexOf runs from the last one
 * back, and either of them answers -1 for what is not in the list.
 */
TEST(ArrayListTest, TestAnElementIsFoundByWhatItIs)
{
    AutoPtr<IArrayList> list = NewArrayList();
    ASSERT_NE(nullptr, list.Get());
    EXPECT_EQ(NOERROR, list->Add(BoxString(String("one"))));
    EXPECT_EQ(NOERROR, list->Add(BoxString(String("two"))));
    EXPECT_EQ(NOERROR, list->Add(BoxString(String("one"))));

    Integer index = -2;
    EXPECT_EQ(NOERROR, list->IndexOf(BoxString(String("one")), index));
    EXPECT_EQ(0, index);
    EXPECT_EQ(NOERROR, list->LastIndexOf(BoxString(String("one")), index));
    EXPECT_EQ(2, index);
    EXPECT_EQ(NOERROR, list->IndexOf(BoxString(String("two")), index));
    EXPECT_EQ(1, index);
    EXPECT_EQ(NOERROR, list->IndexOf(BoxString(String("three")), index));
    EXPECT_EQ(-1, index);
    EXPECT_EQ(NOERROR, list->LastIndexOf(BoxString(String("three")), index));
    EXPECT_EQ(-1, index);

    // What is in the list is told by what it is and not by where it came
    // from: an element of the same value is found, and one of another
    // value is not.
    Boolean contained = false;
    EXPECT_EQ(NOERROR, list->Contains(BoxString(String("two")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, list->Contains(nullptr, contained));
    EXPECT_FALSE(contained);

    // A value of nothing is an element of the list like any other one.
    EXPECT_EQ(NOERROR, list->Add(nullptr));
    EXPECT_EQ(NOERROR, list->IndexOf(nullptr, index));
    EXPECT_EQ(3, index);
    EXPECT_EQ(NOERROR, list->Contains(nullptr, contained));
    EXPECT_TRUE(contained);

    // Every element of a collection is held, and an empty one is held as
    // well.
    AutoPtr<IArrayList> held = NewArrayList();
    ASSERT_NE(nullptr, held.Get());
    EXPECT_EQ(NOERROR, held->Add(BoxString(String("one"))));
    EXPECT_EQ(NOERROR, held->Add(BoxString(String("three"))));

    Boolean all = false;
    EXPECT_EQ(NOERROR, list->ContainsAll(ICollection::Probe(held), all));
    EXPECT_FALSE(all);

    EXPECT_EQ(NOERROR, held->Remove(BoxString(String("three"))));
    EXPECT_EQ(NOERROR, list->ContainsAll(ICollection::Probe(held), all));
    EXPECT_TRUE(all);

    AutoPtr<IArrayList> none = NewArrayList();
    ASSERT_NE(nullptr, none.Get());
    EXPECT_EQ(NOERROR, list->ContainsAll(ICollection::Probe(none), all));
    EXPECT_TRUE(all);
}

/**
 * An element is dropped by what it is, which drops the first one that is
 * equal to it, and by the index it stands at, which drops that one and
 * moves what is behind it down.
 */
TEST(ArrayListTest, TestAnElementIsDroppedByWhatItIsAndByItsIndex)
{
    AutoPtr<IArrayList> list = NewArrayList();
    ASSERT_NE(nullptr, list.Get());
    EXPECT_EQ(NOERROR, list->Add(BoxString(String("one"))));
    EXPECT_EQ(NOERROR, list->Add(BoxString(String("two"))));
    EXPECT_EQ(NOERROR, list->Add(BoxString(String("one"))));

    Boolean dropped = false;
    EXPECT_EQ(NOERROR, list->Remove(BoxString(String("one")), &dropped));
    EXPECT_TRUE(dropped);

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(2, size);
    Integer index = -2;
    EXPECT_EQ(NOERROR, list->IndexOf(BoxString(String("one")), index));
    EXPECT_EQ(1, index);

    // What is not in the list is not dropped, and it is not an error.
    EXPECT_EQ(NOERROR, list->Remove(BoxString(String("three")), &dropped));
    EXPECT_FALSE(dropped);
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(2, size);

    // The element at an index is dropped, what is behind it moves down,
    // and the element that was there is answered to the caller.
    AutoPtr<IInterface> removed;
    EXPECT_EQ(NOERROR, list->Remove(0, &removed));
    ASSERT_NE(nullptr, removed.Get());
    EXPECT_STREQ("two", UnboxString(removed).string());

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->Get(0, obj));
    EXPECT_STREQ("one", UnboxString(obj).string());

    // An index that is not one of the list is not dropped either.
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Remove(-1));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Remove(1));
}

/**
 * Every element of a collection is added, at the end of the list or from
 * an index on; what is held by the collection is what is left by
 * RetainAll, and what it holds is dropped by RemoveAll.
 */
TEST(ArrayListTest, TestWhatTheCollectionHoldsIsAddedAndDropped)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(2);
    AutoPtr<IArrayList> more = NewListOfNumbers(3);
    ASSERT_NE(nullptr, list.Get());
    ASSERT_NE(nullptr, more.Get());

    Boolean changed = false;
    EXPECT_EQ(NOERROR, list->AddAll(ICollection::Probe(more), &changed));
    EXPECT_TRUE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(5, size);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->Get(2, obj));
    EXPECT_EQ(0, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(4, obj));
    EXPECT_EQ(2, UnboxInt(obj));

    // An empty collection changes nothing at all.
    AutoPtr<IArrayList> none = NewArrayList();
    ASSERT_NE(nullptr, none.Get());
    EXPECT_EQ(NOERROR, list->AddAll(ICollection::Probe(none), &changed));
    EXPECT_FALSE(changed);

    // From an index on: what is there and behind it moves up.
    AutoPtr<IArrayList> front = NewArrayList();
    ASSERT_NE(nullptr, front.Get());
    EXPECT_EQ(NOERROR, front->AddAll(ICollection::Probe(list)));
    EXPECT_EQ(NOERROR, front->AddAll(0, ICollection::Probe(none), &changed));
    EXPECT_FALSE(changed);

    AutoPtr<IArrayList> inserted = NewListOfNumbers(1);
    EXPECT_EQ(NOERROR, inserted->AddAll(0, ICollection::Probe(more),
            &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, inserted->GetSize(size));
    EXPECT_EQ(4, size);
    EXPECT_EQ(NOERROR, inserted->Get(0, obj));
    EXPECT_EQ(0, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, inserted->Get(3, obj));
    EXPECT_EQ(0, UnboxInt(obj));

    // An index that is not one of the list is not added at.
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            inserted->AddAll(-1, ICollection::Probe(more)));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            inserted->AddAll(5, ICollection::Probe(more)));

    // What the collection does not hold is dropped, and what it holds is
    // what is left.
    AutoPtr<IArrayList> keep = NewArrayList();
    ASSERT_NE(nullptr, keep.Get());
    EXPECT_EQ(NOERROR, keep->Add(BoxInt(1)));
    EXPECT_EQ(NOERROR, keep->Add(BoxInt(2)));

    EXPECT_EQ(NOERROR, list->RetainAll(ICollection::Probe(keep), &changed));
    EXPECT_TRUE(changed);

    AutoPtr<IArrayList> numbers = NewListOfNumbers(5);
    ASSERT_NE(nullptr, numbers.Get());
    EXPECT_EQ(NOERROR, numbers->RemoveAll(ICollection::Probe(keep),
            &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, numbers->GetSize(size));
    EXPECT_EQ(3, size);

    AutoPtr<IInterface> obj2;
    EXPECT_EQ(NOERROR, numbers->Get(0, obj2));
    EXPECT_EQ(0, UnboxInt(obj2));
    obj2 = nullptr;
    EXPECT_EQ(NOERROR, numbers->Get(1, obj2));
    EXPECT_EQ(3, UnboxInt(obj2));
    obj2 = nullptr;
    EXPECT_EQ(NOERROR, numbers->Get(2, obj2));
    EXPECT_EQ(4, UnboxInt(obj2));

    // Dropping what is not in the list changes nothing at all.
    EXPECT_EQ(NOERROR, numbers->RemoveAll(ICollection::Probe(keep),
            &changed));
    EXPECT_FALSE(changed);
}

/**
 * The iterator walks the elements in their order and walks all of them,
 * and it is fail-fast: a change made to the list behind its back is
 * reported rather than walked into.
 */
TEST(ArrayListTest, TestTheIteratorWalksTheListInOrder)
{
    static const Integer NUMBER = 5;

    AutoPtr<IArrayList> list = NewListOfNumbers(NUMBER);
    ASSERT_NE(nullptr, list.Get());

    AutoPtr<IIterator> it;
    list->GetIterator(it);
    ASSERT_NE(nullptr, it.Get());

    Integer counted = 0;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        ASSERT_NE(nullptr, obj.Get());
        EXPECT_EQ(counted, UnboxInt(obj));
        counted++;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(NUMBER, counted);

    // The walk is at its end: there is nothing left to answer.
    AutoPtr<IInterface> past;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(past));

    // A change made behind the back of the iterator is reported rather
    // than walked into.
    AutoPtr<IArrayList> other = NewListOfNumbers(NUMBER);
    ASSERT_NE(nullptr, other.Get());
    AutoPtr<IIterator> otherIt;
    other->GetIterator(otherIt);
    ASSERT_NE(nullptr, otherIt.Get());

    AutoPtr<IInterface> first;
    EXPECT_EQ(NOERROR, otherIt->Next(first));
    EXPECT_EQ(0, UnboxInt(first));
    EXPECT_EQ(NOERROR, other->Add(BoxInt(100)));

    AutoPtr<IInterface> next;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            otherIt->Next(next));
}

/**
 * The list iterator walks the elements both ways, tells the index it
 * stands at, and puts an element in or takes one out at the place it
 * stands.
 */
TEST(ArrayListTest, TestTheListIteratorWalksBothWays)
{
    static const Integer NUMBER = 4;

    AutoPtr<IArrayList> list = NewListOfNumbers(NUMBER);
    ASSERT_NE(nullptr, list.Get());

    AutoPtr<IListIterator> it;
    list->GetListIterator(it);
    ASSERT_NE(nullptr, it.Get());

    // At the start of the walk there is nothing behind the iterator.
    Boolean hasPrevious = true, hasNext = false;
    EXPECT_EQ(NOERROR, it->HasPrevious(hasPrevious));
    EXPECT_FALSE(hasPrevious);
    Integer index = -1;
    EXPECT_EQ(NOERROR, it->GetNextIndex(index));
    EXPECT_EQ(0, index);
    EXPECT_EQ(NOERROR, it->GetPreviousIndex(index));
    EXPECT_EQ(-1, index);

    AutoPtr<IInterface> before;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, it->Previous(before));

    // Forward, and the index goes along with it.
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_TRUE(hasNext);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(0, UnboxInt(obj));
    EXPECT_EQ(NOERROR, it->GetNextIndex(index));
    EXPECT_EQ(1, index);

    // What the iterator last answered is what Set puts an element in the
    // place of.
    EXPECT_EQ(NOERROR, it->Set(BoxInt(100)));
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(0, obj));
    EXPECT_EQ(100, UnboxInt(obj));

    // What is put in at the place the iterator stands goes in in front of
    // the element the walk would answer next.
    EXPECT_EQ(NOERROR, it->Add(BoxInt(200)));
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(1, obj));
    EXPECT_EQ(200, UnboxInt(obj));
    EXPECT_EQ(NOERROR, it->GetNextIndex(index));
    EXPECT_EQ(2, index);
    EXPECT_EQ(NOERROR, it->GetPreviousIndex(index));
    EXPECT_EQ(1, index);

    // Backwards: the element behind the iterator is answered, and the
    // index goes back with it.
    EXPECT_EQ(NOERROR, it->HasPrevious(hasPrevious));
    EXPECT_TRUE(hasPrevious);
    obj = nullptr;
    EXPECT_EQ(NOERROR, it->Previous(obj));
    EXPECT_EQ(200, UnboxInt(obj));
    EXPECT_EQ(NOERROR, it->GetNextIndex(index));
    EXPECT_EQ(1, index);

    // The whole of the list is walked backwards from its end.
    AutoPtr<IListIterator> back;
    list->GetListIterator(back);
    ASSERT_NE(nullptr, back.Get());
    EXPECT_EQ(NOERROR, back->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> walked;
        EXPECT_EQ(NOERROR, back->Next(walked));
        EXPECT_EQ(NOERROR, back->HasNext(hasNext));
    }

    Integer walked = 0;
    EXPECT_EQ(NOERROR, back->HasPrevious(hasPrevious));
    while (hasPrevious) {
        AutoPtr<IInterface> element;
        EXPECT_EQ(NOERROR, back->Previous(element));
        ASSERT_NE(nullptr, element.Get());
        walked++;
        EXPECT_EQ(NOERROR, back->HasPrevious(hasPrevious));
    }
    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(walked, size);

    // A list iterator is made from an index on as well, and it walks from
    // there.
    AutoPtr<IArrayList> fromTwo = NewListOfNumbers(NUMBER);
    ASSERT_NE(nullptr, fromTwo.Get());
    AutoPtr<IListIterator> atTwo;
    fromTwo->GetListIterator(2, atTwo);
    ASSERT_NE(nullptr, atTwo.Get());
    EXPECT_EQ(NOERROR, atTwo->GetNextIndex(index));
    EXPECT_EQ(2, index);
    AutoPtr<IInterface> third;
    EXPECT_EQ(NOERROR, atTwo->Next(third));
    EXPECT_EQ(2, UnboxInt(third));
}

/**
 * A sublist is a view of the list and not a copy of it: what is read out
 * of it is read out of the list, and what is put into either of the two is
 * seen through the other.
 */
TEST(ArrayListTest, TestASubListIsAViewOfTheList)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(5);
    ASSERT_NE(nullptr, list.Get());

    AutoPtr<IList> view;
    EXPECT_EQ(NOERROR, list->SubList(1, 4, view));
    ASSERT_NE(nullptr, view.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, view->GetSize(size));
    EXPECT_EQ(3, size);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, view->Get(0, obj));
    EXPECT_EQ(1, UnboxInt(obj));

    // What is put into the view is seen through the list.
    EXPECT_EQ(NOERROR, view->Set(0, BoxInt(100)));
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(1, obj));
    EXPECT_EQ(100, UnboxInt(obj));

    // And what is put into the list is seen through the view.
    EXPECT_EQ(NOERROR, list->Set(3, BoxInt(300)));
    obj = nullptr;
    EXPECT_EQ(NOERROR, view->Get(2, obj));
    EXPECT_EQ(300, UnboxInt(obj));

    // What is dropped out of the view is dropped out of the list.
    EXPECT_EQ(NOERROR, view->Remove(0));
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(4, size);
    obj = nullptr;
    EXPECT_EQ(NOERROR, list->Get(1, obj));
    EXPECT_EQ(2, UnboxInt(obj));

    // An index that is not one of the list is not the making of a view.
    AutoPtr<IList> noView;
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->SubList(-1, 2, noView));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->SubList(0, 5, noView));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->SubList(3, 2, noView));

    // The whole of the list is a view of it as well.
    AutoPtr<IList> whole;
    EXPECT_EQ(NOERROR, list->SubList(0, 4, whole));
    ASSERT_NE(nullptr, whole.Get());
    EXPECT_EQ(NOERROR, whole->GetSize(size));
    EXPECT_EQ(4, size);
}

/**
 * The elements are answered as an array in their order, and the room that
 * is not used is given back by TrimToSize without taking an element out of
 * the list.
 */
TEST(ArrayListTest, TestTheElementsAreAnsweredAsAnArray)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(3);
    ASSERT_NE(nullptr, list.Get());

    Array<IInterface*> objs;
    Array<IInterface*>* objsHeld = nullptr;
    EXPECT_EQ(NOERROR, list->ToArray(&objsHeld));
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
    ASSERT_EQ(3, objs.GetLength());
    for (Integer i = 0; i < objs.GetLength(); i++) {
        EXPECT_EQ(i, UnboxInt(objs[i])) << "index: " << i;
    }

    // The elements are asked to answer the interface they are given as,
    // and the call fails for one that can not.
    Array<IInterface*> numbers;
    Array<IInterface*>* numbersHeld = nullptr;
    EXPECT_EQ(NOERROR, list->ToArray(como::core::IID_IInteger, &numbersHeld));
    if (nullptr != numbersHeld) { numbers = *numbersHeld; delete numbersHeld; }
    ASSERT_EQ(3, numbers.GetLength());
    EXPECT_EQ(2, UnboxInt(numbers[2]));

    Array<IInterface*> notNumbers;
    Array<IInterface*>* notNumbersHeld = nullptr;
    EXPECT_EQ(como::E_INTERFACE_NOT_FOUND_EXCEPTION,
            list->ToArray(como::util::IID_ISet, &notNumbersHeld));
            if (nullptr != notNumbersHeld) { notNumbers = *notNumbersHeld; delete notNumbersHeld; }

    // Room is made for elements that are not there yet, and the room that
    // is not used is given back: neither of the two changes the list.
    EXPECT_EQ(NOERROR, list->EnsureCapacity(32));
    EXPECT_EQ(NOERROR, list->TrimToSize());
    ExpectNumbersInOrder(list, 3);

    EXPECT_EQ(NOERROR, list->Add(BoxInt(3)));
    ExpectNumbersInOrder(list, 4);
}

/**
 * Two lists of the same elements in the same order are the same list, and
 * they answer the same hash: the order is what makes them the same, so a
 * list of the same elements in another order is not this list, and neither
 * is something that is not a list at all.
 */
TEST(ArrayListTest, TestTwoListsOfTheSameElementsAreEqual)
{
    AutoPtr<IArrayList> first = NewListOfNumbers(3);
    AutoPtr<IArrayList> second = NewListOfNumbers(3);
    ASSERT_NE(nullptr, first.Get());
    ASSERT_NE(nullptr, second.Get());

    Boolean equal = false;
    EXPECT_EQ(NOERROR, first->Equals(second, equal));
    EXPECT_TRUE(equal);

    Long firstHash = 0, secondHash = 0;
    EXPECT_EQ(NOERROR, first->GetHashCode(firstHash));
    EXPECT_EQ(NOERROR, second->GetHashCode(secondHash));
    EXPECT_EQ(firstHash, secondHash);

    // The same elements in another order are not the same list.
    AutoPtr<IArrayList> otherOrder = NewArrayList();
    ASSERT_NE(nullptr, otherOrder.Get());
    EXPECT_EQ(NOERROR, otherOrder->Add(BoxInt(1)));
    EXPECT_EQ(NOERROR, otherOrder->Add(BoxInt(0)));
    EXPECT_EQ(NOERROR, otherOrder->Add(BoxInt(2)));
    EXPECT_EQ(NOERROR, first->Equals(otherOrder, equal));
    EXPECT_FALSE(equal);

    // Another element, a list of fewer elements, and something that is not
    // a list at all, are not this list either.
    AutoPtr<IArrayList> other = NewListOfNumbers(4);
    ASSERT_NE(nullptr, other.Get());
    EXPECT_EQ(NOERROR, first->Equals(other, equal));
    EXPECT_FALSE(equal);

    EXPECT_EQ(NOERROR, first->Equals(nullptr, equal));
    EXPECT_FALSE(equal);
    EXPECT_EQ(NOERROR, first->Equals(BoxInt(0), equal));
    EXPECT_FALSE(equal);

    // It is equal to itself, and its hash does not change.
    EXPECT_EQ(NOERROR, first->Equals(first, equal));
    EXPECT_TRUE(equal);
    Long again = 0;
    EXPECT_EQ(NOERROR, first->GetHashCode(again));
    EXPECT_EQ(firstHash, again);
}

/**
 * The list is emptied, and what is put into it afterwards is answered for
 * again.
 */
TEST(ArrayListTest, TestTheListIsEmptied)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(3);
    ASSERT_NE(nullptr, list.Get());

    EXPECT_EQ(NOERROR, list->Clear());

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, list->IsEmpty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, list->Get(0, obj));

    EXPECT_EQ(NOERROR, list->Add(BoxString(String("again"))));
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, list->Get(0, obj));
    EXPECT_STREQ("again", UnboxString(obj).string());
}


TEST(ArrayListTest, ACapacityNobodyCouldHoldIsRefusedAndChangesNothing)
{
    AutoPtr<IArrayList> list;
    EXPECT_EQ(NOERROR, CArrayList::New(4, IID_IArrayList, (IInterface**)&list));
    ASSERT_NE(nullptr, list.Get());
    list->Add(CoreUtils::Box(String("hello")));

    Integer sizeBefore;
    EXPECT_EQ(NOERROR, list->GetSize(sizeBefore));
    ASSERT_EQ(1, sizeBefore);

    /**
     * See VectorTest.ACapacityNobodyCouldHoldIsRefusedAndChangesNothing: a
     * table of two thousand million hands does not exist, and asking for it
     * must not cost the caller the next ten minutes either.
     */
    EXPECT_TRUE(FAILED(list->EnsureCapacity(IInteger::MAX_VALUE)));

    Integer size;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(sizeBefore, size);
    EXPECT_NO_FATAL_FAILURE(list->Add(CoreUtils::Box(String("world"))));
}

//-----------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/ArrayListTest.java
//
// Each one says which Android test method it came from. Where Java speaks by
// throwing, the component here answers with an ECode:
//   IndexOutOfBoundsException -> como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION
//   NullPointerException -> como::core::E_NULL_POINTER_EXCEPTION
//   ConcurrentModificationException ->
//       como::util::E_CONCURRENT_MODIFICATION_EXCEPTION
// Java's reference equality (==) is written here as whether the two
// IInterface* are one and the same.
//-----------------------------------------------------------------------------

/** Android ArrayListTest.test_addILjava_lang_Object_2 */
TEST(ArrayListTest, AnElementAddedWhereTheListEndsCanBeNothingAtAll)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(3);
    ASSERT_NE(nullptr, list.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(NOERROR, list->Add(size, BoxInt(99)));

    AutoPtr<IInterface> added;
    EXPECT_EQ(NOERROR, list->Get(3, added));
    EXPECT_EQ(99, UnboxInt(added));
    EXPECT_EQ(NOERROR, list->Get(2, added));
    EXPECT_EQ(2, UnboxInt(added));

    AutoPtr<IInterface> takenOut;
    EXPECT_EQ(NOERROR, list->Remove(3, &takenOut));
    EXPECT_EQ(99, UnboxInt(takenOut));
    EXPECT_EQ(NOERROR, list->GetSize(size));

    EXPECT_EQ(NOERROR, list->Add(size, nullptr));
    AutoPtr<IInterface> nothing;
    EXPECT_EQ(NOERROR, list->Get(3, nothing));
    EXPECT_EQ(nullptr, nothing.Get());

    // What stood before the one added last is where it stood.
    for (Integer i = 0; i < 3; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        EXPECT_EQ(i, UnboxInt(obj)) << "index: " << i;
    }
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(4, size);
}

/** Android ArrayListTest.test_addAllILjava_util_Collection */
TEST(ArrayListTest, AListAddedToItselfHoldsEverythingTwice)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(3);
    ASSERT_NE(nullptr, list.Get());

    EXPECT_EQ(NOERROR, list->AddAll(ICollection::Probe(list)));

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(6, size);
    for (Integer i = 0; i < 6; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        ASSERT_NE(nullptr, obj.Get()) << "index: " << i;
        EXPECT_EQ(i % 3, UnboxInt(obj)) << "index: " << i;
    }

    AutoPtr<IArrayList> withNothing = NewArrayList();
    ASSERT_NE(nullptr, withNothing.Get());
    EXPECT_EQ(NOERROR, withNothing->Add(nullptr));
    EXPECT_EQ(NOERROR, withNothing->Add(nullptr));
    EXPECT_EQ(NOERROR, withNothing->Add(BoxString("yoink")));
    EXPECT_EQ(NOERROR, withNothing->Add(BoxString("kazoo")));
    EXPECT_EQ(NOERROR, withNothing->Add(nullptr));

    EXPECT_EQ(NOERROR, list->AddAll(3, ICollection::Probe(withNothing)));
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(11, size);

    AutoPtr<IInterface> slot;
    EXPECT_EQ(NOERROR, list->Get(3, slot));
    EXPECT_EQ(nullptr, slot.Get()) << "the first thing moved over";
    EXPECT_EQ(NOERROR, list->Get(4, slot));
    EXPECT_EQ(nullptr, slot.Get()) << "the second thing moved over";
    EXPECT_EQ(NOERROR, list->Get(5, slot));
    EXPECT_STREQ("yoink", UnboxString(slot).string());
    EXPECT_EQ(NOERROR, list->Get(6, slot));
    EXPECT_STREQ("kazoo", UnboxString(slot).string());
    EXPECT_EQ(NOERROR, list->Get(7, slot));
    EXPECT_EQ(nullptr, slot.Get()) << "the last thing moved over";

    // The same again, put in where the list ends.
    EXPECT_EQ(NOERROR, list->AddAll(11, ICollection::Probe(withNothing)));
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(16, size);
    EXPECT_EQ(NOERROR, list->Get(15, slot));
    EXPECT_EQ(nullptr, slot.Get());
}

/** Android ArrayListTest.test_addAllILjava_util_Collection_2 */
TEST(ArrayListTest, WhatWasEmptiedAndFilledAgainIsTheSameList)
{
    AutoPtr<IArrayList> one = NewArrayList();
    AutoPtr<IArrayList> two = NewArrayList();
    ASSERT_NE(nullptr, one.Get());
    ASSERT_NE(nullptr, two.Get());

    // HARMONY-5705: two lists out of the same eight elements, one of them
    // holding each of them twice.
    for (Integer i = 0; i < 8; i++) {
        AutoPtr<IInterface> boxed = BoxInt(i);
        EXPECT_EQ(NOERROR, one->Add(boxed));
        EXPECT_EQ(NOERROR, two->Add(boxed));
        EXPECT_EQ(NOERROR, two->Add(boxed));
    }

    Integer size = -1;
    EXPECT_EQ(NOERROR, one->GetSize(size));
    while (size > 0) {
        EXPECT_EQ(NOERROR, one->Remove(0));
        EXPECT_EQ(NOERROR, one->GetSize(size));
    }
    EXPECT_EQ(NOERROR, one->AddAll(ICollection::Probe(two)));

    Boolean everyOne = false;
    EXPECT_EQ(NOERROR, one->ContainsAll(ICollection::Probe(two), everyOne));
    EXPECT_TRUE(everyOne);
    EXPECT_EQ(NOERROR, two->ContainsAll(ICollection::Probe(one), everyOne));
    EXPECT_TRUE(everyOne);

    // Harmony-5799: an element comes out of the middle and ten go in where it
    // stood; what stood behind it has moved up by nine.
    AutoPtr<IArrayList> seven = NewArrayList();
    ASSERT_NE(nullptr, seven.Get());
    for (Integer i = 0; i < 7; i++) {
        EXPECT_EQ(NOERROR, seven->Add(BoxString(String::Format("%d", i))));
    }
    AutoPtr<IArrayList> ten = NewListOfNumbers(10);
    ASSERT_NE(nullptr, ten.Get());

    EXPECT_EQ(NOERROR, seven->Remove(2));
    EXPECT_EQ(NOERROR, seven->AddAll(2, ICollection::Probe(ten)));

    EXPECT_EQ(NOERROR, seven->GetSize(size));
    EXPECT_EQ(16, size);
    AutoPtr<IInterface> obj;
    for (Integer i = 0; i < 10; i++) {
        EXPECT_EQ(NOERROR, seven->Get(2 + i, obj));
        EXPECT_EQ(i, UnboxInt(obj)) << "index: " << (2 + i);
    }
    for (Integer i = 3; i < 7; i++) {
        EXPECT_EQ(NOERROR, seven->Get(i + 9, obj));
        EXPECT_STREQ(String::Format("%d", i).string(),
                UnboxString(obj).string()) << "index: " << (i + 9);
    }
}

/**
 * Android ArrayListTest.test_addAllILjava_util_Collection_2 (its first part)
 * and ArrayListTest.test_addAllILjava_util_Collection_3.
 */
TEST(ArrayListTest, WhatAddAllCannotAnswerIsRefused)
{
    AutoPtr<IArrayList> none = NewArrayList();
    ASSERT_NE(nullptr, none.Get());

    // An empty list added to itself changes nothing at all, and is no refusal.
    EXPECT_EQ(NOERROR, none->AddAll(0, ICollection::Probe(none)));
    Integer size = -1;
    EXPECT_EQ(NOERROR, none->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, none->AddAll(ICollection::Probe(none)));
    EXPECT_EQ(NOERROR, none->GetSize(size));
    EXPECT_EQ(0, size);

    AutoPtr<IArrayList> three = NewListOfNumbers(3);
    ASSERT_NE(nullptr, three.Get());

    // An index that is not one of the list.
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            three->AddAll(-1, ICollection::Probe(none)));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            three->AddAll(4, ICollection::Probe(none)));
    EXPECT_EQ(NOERROR, three->AddAll(3, ICollection::Probe(none)));
    ExpectNumbersInOrder(three, 3);

    // There is no collection to add.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, three->AddAll(nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, three->AddAll(0, nullptr));
    ExpectNumbersInOrder(three, 3);

    /**
     * Where both the index and the collection are wrong, Java asks about the
     * index first and answers IndexOutOfBounds for both of these; COMO asks
     * whether there is a collection first (ArrayList.cpp checks for null
     * before it checks the index) and answers E_NULL_POINTER_EXCEPTION for
     * both. Both are refused either way and neither touches the list: only
     * the word used differs. Written here the way COMO answers it, with the
     * difference said out loud, rather than reworded to look like one thing.
     */
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, three->AddAll(-1, nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, three->AddAll(4, nullptr));
    ExpectNumbersInOrder(three, 3);
}

/** Android ArrayListTest.test_addAllLjava_util_Collection */
TEST(ArrayListTest, WhatASetHandsOverIsAddedAndNoMore)
{
    AutoPtr<IArrayList> into = NewArrayList();
    AutoPtr<IArrayList> given = NewListOfNumbers(8);
    ASSERT_NE(nullptr, into.Get());
    ASSERT_NE(nullptr, given.Get());

    EXPECT_EQ(NOERROR, into->AddAll(ICollection::Probe(given)));
    ExpectNumbersInOrder(into, 8);

    AutoPtr<IHashSet> set;
    EXPECT_EQ(NOERROR, CHashSet::New(IID_IHashSet, (IInterface**)&set));
    ASSERT_NE(nullptr, set.Get());

    Boolean putIn = false;
    EXPECT_EQ(NOERROR, set->Add(BoxString("yoink"), &putIn));
    EXPECT_TRUE(putIn);
    EXPECT_EQ(NOERROR, set->Add(BoxString("kazoo"), &putIn));
    EXPECT_TRUE(putIn);
    // A second one of the same name is not another member of the set.
    EXPECT_EQ(NOERROR, set->Add(BoxString("kazoo"), &putIn));
    EXPECT_FALSE(putIn);

    Integer setSize = -1;
    EXPECT_EQ(NOERROR, set->GetSize(setSize));
    EXPECT_EQ(2, setSize);

    EXPECT_EQ(NOERROR, into->AddAll(ICollection::Probe(set)));
    Integer size = -1;
    EXPECT_EQ(NOERROR, into->GetSize(size));
    EXPECT_EQ(10, size);

    // Every one of them is in, and the eight that were there are untouched.
    Boolean holds = false;
    EXPECT_EQ(NOERROR, into->Contains(BoxString("yoink"), holds));
    EXPECT_TRUE(holds);
    EXPECT_EQ(NOERROR, into->Contains(BoxString("kazoo"), holds));
    EXPECT_TRUE(holds);

    // The eight that were there first are where they were.
    for (Integer i = 0; i < 8; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, into->Get(i, obj));
        EXPECT_EQ(i, UnboxInt(obj)) << "index: " << i;
    }

    /**
     * Harmony-3481: twelve put into a list with room for twelve, the first two
     * taken out again, and eleven more added. What it holds afterwards is
     * twenty-one, however the room was reckoned in between.
     */
    AutoPtr<IArrayList> twelve;
    EXPECT_EQ(NOERROR, CArrayList::New(12, IID_IArrayList,
            (IInterface**)&twelve));
    ASSERT_NE(nullptr, twelve.Get());
    for (Integer i = 0; i < 12; i++) {
        EXPECT_EQ(NOERROR, twelve->Add(BoxInt(i)));
    }
    EXPECT_EQ(NOERROR, twelve->Remove(0));
    EXPECT_EQ(NOERROR, twelve->Remove(0));

    AutoPtr<IArrayList> eleven;
    EXPECT_EQ(NOERROR, CArrayList::New(11, IID_IArrayList,
            (IInterface**)&eleven));
    ASSERT_NE(nullptr, eleven.Get());
    for (Integer i = 0; i < 11; i++) {
        EXPECT_EQ(NOERROR, eleven->Add(BoxInt(i)));
    }

    Boolean changed = false;
    EXPECT_EQ(NOERROR, twelve->AddAll(ICollection::Probe(eleven), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, twelve->GetSize(size));
    EXPECT_EQ(21, size);
    for (Integer i = 0; i < 11; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, twelve->Get(10 + i, obj));
        EXPECT_EQ(i, UnboxInt(obj)) << "index: " << (10 + i);
    }
}

/**
 * Android ArrayListTest.test_ArrayList_addAll_scenario1 and
 * ArrayListTest.test_ArrayList_addAll_scenario2.
 */
TEST(ArrayListTest, AListOfOneAddedToItselfAndToAnotherBothEndUpWithTwo)
{
    // Added to itself where it ends.
    AutoPtr<IArrayList> itself = NewArrayList();
    ASSERT_NE(nullptr, itself.Get());
    EXPECT_EQ(NOERROR, itself->Add(BoxInt(1)));
    EXPECT_EQ(NOERROR, itself->AddAll(1, ICollection::Probe(itself)));

    Integer size = -1;
    EXPECT_EQ(NOERROR, itself->GetSize(size));
    EXPECT_EQ(2, size);
    for (Integer i = 0; i < 2; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, itself->Get(i, obj));
        EXPECT_EQ(1, UnboxInt(obj)) << "index: " << i;
    }

    // The same thing handed over by another list.
    AutoPtr<IArrayList> given = NewArrayList();
    AutoPtr<IArrayList> taken = NewArrayList();
    ASSERT_NE(nullptr, given.Get());
    ASSERT_NE(nullptr, taken.Get());
    EXPECT_EQ(NOERROR, given->Add(BoxInt(1)));
    EXPECT_EQ(NOERROR, taken->Add(BoxInt(1)));
    EXPECT_EQ(NOERROR, given->AddAll(1, ICollection::Probe(taken)));

    EXPECT_EQ(NOERROR, given->GetSize(size));
    EXPECT_EQ(2, size);
    for (Integer i = 0; i < 2; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, given->Get(i, obj));
        EXPECT_EQ(1, UnboxInt(obj)) << "index: " << i;
    }
}

/** Android ArrayListTest.testaddAllHarmony5839 */
TEST(ArrayListTest, EightAddedAtTheFrontLeaveNothingEmptyBehindThem)
{
    AutoPtr<IArrayList> list = NewArrayList();
    ASSERT_NE(nullptr, list.Get());

    AutoPtr<IArrayList> twoStrings = NewArrayList();
    ASSERT_NE(nullptr, twoStrings.Get());
    EXPECT_EQ(NOERROR, twoStrings->Add(BoxString("1")));
    EXPECT_EQ(NOERROR, twoStrings->Add(BoxString("2")));

    EXPECT_EQ(NOERROR, list->Add(BoxString("a")));
    const char* front[] = { "b", "c", "d", "e", "f", "g", "h", "i" };
    for (Integer i = 0; i < 8; i++) {
        EXPECT_EQ(NOERROR, list->Add(0, BoxString(front[i])));
    }

    EXPECT_EQ(NOERROR, list->AddAll(6, ICollection::Probe(twoStrings)));

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(11, size);

    Boolean holdsNothing = true;
    EXPECT_EQ(NOERROR, list->Contains(nullptr, holdsNothing));
    EXPECT_FALSE(holdsNothing) << "a list of nine with two put into the middle"
                               << " of it answered that nothing was one of it";
}

/** Android ArrayListTest.test_clone */
TEST(ArrayListTest, TheCloneHoldsTheVeryElementsTheListHolds)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(4);
    ASSERT_NE(nullptr, list.Get());
    EXPECT_EQ(NOERROR, list->Add(nullptr));
    EXPECT_EQ(NOERROR, list->Add(2, nullptr));

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(list);
    ASSERT_NE(nullptr, cloneable.Get());

    AutoPtr<IInterface> made;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_IArrayList, &made));
    AutoPtr<IArrayList> clone = IArrayList::Probe(made);
    ASSERT_NE(nullptr, clone.Get());
    EXPECT_NE(clone.Get(), list.Get()) << "the clone is the list itself";

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    ASSERT_EQ(6, size);

    Boolean alike = false;
    EXPECT_EQ(NOERROR, list->Equals(clone, alike));
    EXPECT_TRUE(alike);

    for (Integer i = 0; i < size; i++) {
        AutoPtr<IInterface> mine, theirs;
        EXPECT_EQ(NOERROR, list->Get(i, mine));
        EXPECT_EQ(NOERROR, clone->Get(i, theirs));
        EXPECT_EQ(mine.Get(), theirs.Get())
                << "index " << i << ": the clone answers with another element";
    }
}

/** Android ArrayListTest.test_ensureCapacityI */
TEST(ArrayListTest, RoomAskedForDoesNotMoveWhatTheListHolds)
{
    const Integer ROOM = 20;

    AutoPtr<IArrayList> list;
    EXPECT_EQ(NOERROR, CArrayList::New(ROOM, IID_IArrayList,
            (IInterface**)&list));
    ASSERT_NE(nullptr, list.Get());

    for (Integer i = 0; i < ROOM / 2; i++) {
        EXPECT_EQ(NOERROR, list->Add(BoxInt(i)));
    }
    AutoPtr<IInterface> kept = BoxInt(99);
    EXPECT_EQ(NOERROR, list->Add(kept));

    Integer place = -1;
    EXPECT_EQ(NOERROR, list->IndexOf(kept, place));
    EXPECT_EQ(10, place);

    EXPECT_EQ(NOERROR, list->EnsureCapacity(ROOM));
    EXPECT_EQ(NOERROR, list->IndexOf(kept, place));
    EXPECT_EQ(10, place);

    EXPECT_EQ(NOERROR, list->Remove(0));
    EXPECT_EQ(NOERROR, list->EnsureCapacity(ROOM));
    EXPECT_EQ(NOERROR, list->IndexOf(kept, place));
    EXPECT_EQ(9, place);

    EXPECT_EQ(NOERROR, list->EnsureCapacity(ROOM + 2));
    EXPECT_EQ(NOERROR, list->IndexOf(kept, place));
    EXPECT_EQ(9, place);
}

/** Android ArrayListTest.test_lastIndexOfLjava_lang_Object */
TEST(ArrayListTest, TheLastOfTwoThatAreAlikeIsTheOneThatComesLast)
{
    AutoPtr<IArrayList> list = NewArrayList();
    ASSERT_NE(nullptr, list.Get());
    EXPECT_EQ(NOERROR, list->Add(BoxInt(1)));
    EXPECT_EQ(NOERROR, list->Add(BoxInt(2)));
    EXPECT_EQ(NOERROR, list->Add(BoxInt(2)));
    EXPECT_EQ(NOERROR, list->Add(nullptr));
    EXPECT_EQ(NOERROR, list->Add(nullptr));

    Integer place = -1;
    EXPECT_EQ(NOERROR, list->LastIndexOf(BoxInt(2), place));
    EXPECT_EQ(2, place);
    EXPECT_EQ(NOERROR, list->LastIndexOf(BoxInt(3), place));
    EXPECT_EQ(-1, place);
    EXPECT_EQ(NOERROR, list->LastIndexOf(nullptr, place));
    EXPECT_EQ(4, place);
}

/** Android ArrayListTest.test_toString */
TEST(ArrayListTest, AListThatHoldsItselfSaysSoInsteadOfGoingOnForever)
{
    AutoPtr<IArrayList> list = NewArrayList();
    ASSERT_NE(nullptr, list.Get());
    EXPECT_EQ(NOERROR, list->Add(ICollection::Probe(list)));

    String said = Object::ToString(list);
    EXPECT_LE(0, said.IndexOf("(this")) << said.string();

    /**
     * A list holding itself holds itself alive, so the two of them would stay
     * for as long as the process does. Nothing of the sort asked about here:
     * emptying it lets go of the reference it has to itself.
     */
    EXPECT_EQ(NOERROR, list->Clear());
}

/** Android ArrayListTest.test_trimToSize and test_trimToSize_02 */
TEST(ArrayListTest, TrimmingTheRoomChangesNothingOfWhatIsInIt)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(30);
    ASSERT_NE(nullptr, list.Get());
    for (Integer i = 29; i > 24; i--) {
        EXPECT_EQ(NOERROR, list->Remove(i));
    }
    EXPECT_EQ(NOERROR, list->TrimToSize());
    ExpectNumbersInOrder(list, 25);

    // A walk begun before the room was trimmed is told about it rather than
    // walked on: the trim changes the list behind the walk's back.
    AutoPtr<IArrayList> walked = NewListOfNumbers(3);
    ASSERT_NE(nullptr, walked.Get());
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, walked->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    EXPECT_EQ(NOERROR, walked->TrimToSize());

    AutoPtr<IInterface> obj;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION, it->Next(obj));

    // Two taken out by what they are, then the rest of the room trimmed away.
    AutoPtr<IArrayList> seven = NewArrayList();
    ASSERT_NE(nullptr, seven.Get());
    const char* letters[] = { "a", "b", "c", "d", "e", "f", "g" };
    for (Integer i = 0; i < 7; i++) {
        EXPECT_EQ(NOERROR, seven->Add(BoxString(letters[i])));
    }

    Boolean changed = false;
    EXPECT_EQ(NOERROR, seven->Remove(BoxString("a"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, seven->Remove(BoxString("f"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, seven->TrimToSize());

    Integer size = -1;
    EXPECT_EQ(NOERROR, seven->GetSize(size));
    EXPECT_EQ(5, size);
}

/** Android ArrayListTest.test_removeLjava_lang_Object */
TEST(ArrayListTest, WhatIsTakenOutByWhatItIsLeavesTheRestInTheirOrder)
{
    AutoPtr<IArrayList> list = NewArrayList();
    ASSERT_NE(nullptr, list.Get());
    const char* letters[] = { "a", "b", "c", "d", "e", "f", "g" };
    for (Integer i = 0; i < 7; i++) {
        EXPECT_EQ(NOERROR, list->Add(BoxString(letters[i])));
    }

    Boolean changed = false;
    EXPECT_EQ(NOERROR, list->Remove(BoxString("a"), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, list->Remove(BoxString("f"), &changed));
    EXPECT_TRUE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    ASSERT_EQ(5, size);

    const char* left[] = { "b", "c", "d", "e", "g" };
    for (Integer i = 0; i < 5; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        EXPECT_STREQ(left[i], UnboxString(obj).string()) << "index: " << i;
    }
}

/** Android ArrayListTest.testIteratorAddAfterCompleteIteration */
TEST(ArrayListTest, AFinishedWalkIsNotStartedAgainByWhatIsAddedBehindIt)
{
    AutoPtr<IArrayList> list = NewArrayList();
    ASSERT_NE(nullptr, list.Get());
    EXPECT_EQ(NOERROR, list->Add(BoxString("string1")));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, list->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    ASSERT_TRUE(hasNext);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_STREQ("string1", UnboxString(obj).string());
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_FALSE(hasNext);

    EXPECT_EQ(NOERROR, list->Add(BoxString("string2")));

    /**
     * Whether there is anything left is one question, and it has been answered
     * once: it must not start answering the other way because somebody added
     * something. Were it to answer true, the walk would go on nowhere.
     */
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_FALSE(hasNext);
}

/** Android ArrayListTest.testHasNextAfterRemoval */
TEST(ArrayListTest, AfterWhatWasAnsweredIsTakenOutTheWalkKnowsWhatFollows)
{
    // The one thing there was: taking it out finishes the walk.
    AutoPtr<IArrayList> one = NewArrayList();
    ASSERT_NE(nullptr, one.Get());
    EXPECT_EQ(NOERROR, one->Add(BoxString("string1")));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, one->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_STREQ("string1", UnboxString(obj).string());
    EXPECT_EQ(NOERROR, it->Remove());

    Boolean hasNext = true;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_FALSE(hasNext);

    // Two things: taking the first out leaves the second.
    AutoPtr<IArrayList> two = NewArrayList();
    ASSERT_NE(nullptr, two.Get());
    EXPECT_EQ(NOERROR, two->Add(BoxString("string1")));
    EXPECT_EQ(NOERROR, two->Add(BoxString("string2")));

    AutoPtr<IIterator> walk;
    EXPECT_EQ(NOERROR, two->GetIterator(walk));
    ASSERT_NE(nullptr, walk.Get());

    EXPECT_EQ(NOERROR, walk->Next(obj));
    EXPECT_STREQ("string1", UnboxString(obj).string());
    EXPECT_EQ(NOERROR, walk->Remove());

    EXPECT_EQ(NOERROR, walk->HasNext(hasNext));
    EXPECT_TRUE(hasNext);
    EXPECT_EQ(NOERROR, walk->Next(obj));
    EXPECT_STREQ("string2", UnboxString(obj).string());
}

/** Android ArrayListTest.testRemoveAllDuringIteration */
TEST(ArrayListTest, EverythingTakenOutDuringTheWalkEndsIt)
{
    AutoPtr<IArrayList> list = NewArrayList();
    ASSERT_NE(nullptr, list.Get());
    EXPECT_EQ(NOERROR, list->Add(BoxString("food")));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, list->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_STREQ("food", UnboxString(obj).string());

    EXPECT_EQ(NOERROR, list->Clear());

    Boolean hasNext = true;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_FALSE(hasNext);
}

/**
 * Our own, and not carried over: emptying a window of the list is the one way
 * to reach ArrayList::RemoveRange from outside - AbstractList::Clear asks
 * Sublist::RemoveRange, which asks the list behind it.
 */
TEST(ArrayListTest, AWindowThatIsEmptiedTakesOutOnlyWhatItCovers)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(10);
    ASSERT_NE(nullptr, list.Get());

    AutoPtr<IList> window;
    EXPECT_EQ(NOERROR, list->SubList(2, 5, window));
    ASSERT_NE(nullptr, window.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, window->GetSize(size));
    ASSERT_EQ(3, size);

    EXPECT_EQ(NOERROR, window->Clear());

    EXPECT_EQ(NOERROR, window->GetSize(size));
    EXPECT_EQ(0, size);

    EXPECT_EQ(NOERROR, list->GetSize(size));
    ASSERT_EQ(7, size);

    const Integer left[] = { 0, 1, 5, 6, 7, 8, 9 };
    for (Integer i = 0; i < 7; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        ASSERT_NE(nullptr, obj.Get()) << "index: " << i;
        EXPECT_EQ(left[i], UnboxInt(obj)) << "index: " << i;
    }

    /**
     * A window that covers nothing: emptying it takes nothing out, and leaves
     * what is there standing. Used to be the one case where the element read
     * past the last was written into a place nobody had emptied.
     */
    AutoPtr<IList> coversNothing;
    EXPECT_EQ(NOERROR, list->SubList(3, 3, coversNothing));
    ASSERT_NE(nullptr, coversNothing.Get());
    EXPECT_EQ(NOERROR, coversNothing->GetSize(size));
    ASSERT_EQ(0, size);
    EXPECT_EQ(NOERROR, coversNothing->Clear());
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(7, size);
    ExpectNumbersInOrder(IList::Probe(coversNothing), 0);
    for (Integer i = 0; i < 7; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        ASSERT_NE(nullptr, obj.Get()) << "index: " << i;
        EXPECT_EQ(left[i], UnboxInt(obj)) << "index: " << i;
    }

    /**
     * A window that reaches the end of the list: what it covers is taken out
     * and there is nothing behind it to move down.
     */
    AutoPtr<IList> tail;
    EXPECT_EQ(NOERROR, list->SubList(4, 7, tail));
    ASSERT_NE(nullptr, tail.Get());
    EXPECT_EQ(NOERROR, tail->Clear());
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(4, size);
    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, list->Get(i, obj));
        EXPECT_EQ(left[i], UnboxInt(obj)) << "index: " << i;
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
