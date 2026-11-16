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
#include "como/core/SyncObject.h"

using como::core::SyncObject;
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
#include <cstdlib>
#include <string>
#include <vector>
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::ICloneable;
using como::core::IInteger;
using como::util::CArrayList;
using como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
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

    // An index that is not one of the list is not the making of a view. A
    // window that begins after it ends is another matter: it is not a shape
    // that reaches too far, it is no shape at all, and what the java one
    // answers for it is IllegalArgumentException.
    AutoPtr<IList> noView;
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->SubList(-1, 2, noView));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->SubList(0, 5, noView));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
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
     *
     * What it answers now is the concurrent modification: the collection the
     * walk stands on was changed behind it, and the .cdl of IIterator says
     * that is what this ask answers. java's hasNext happens to answer true
     * here, and its next then answers the concurrent modification - a for-each
     * sees the same exception either way, one call earlier.
     */
    EXPECT_EQ(E_CONCURRENT_MODIFICATION_EXCEPTION, it->HasNext(hasNext));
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
TEST(ArrayListTest, EverythingTakenOutDuringTheWalkIsReportedAsAChange)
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

    /**
     * Emptying the list behind the walk is a change like any other: the ask
     * that would have said there is nothing left answers the concurrent
     * modification instead, which is what the .cdl of IIterator promises.
     */
    Boolean hasNext = true;
    EXPECT_EQ(E_CONCURRENT_MODIFICATION_EXCEPTION, it->HasNext(hasNext));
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
// ---- Oracle 13: line for line against Android's java.util.ArrayList ----

static String NameOfArrayList(ECode ec);


static AutoPtr<IInterface> BoxOf(
    /* [in] */ const String& tok)
{
    if (tok.Equals(String("~"))) {
        return nullptr;
    }
    return CoreUtils::Box((Integer)std::atoi(tok.string()));
}

static String AnsOf(
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        return String("~");
    }
    Integer value = 0;
    if (SUCCEEDED(IInteger::Probe(obj)->GetValue(value))) {
        return String(std::to_string(value).c_str());
    }
    String said;
    IObject::Probe(obj)->ToString(said);
    return said;
}

static String SaidOf(
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        return String("null");
    }
    String said;
    ECode ec = IObject::Probe(obj)->ToString(said);
    if (FAILED(ec)) {
        return String("!") + NameOfArrayList(ec);
    }
    return said;
}

static std::vector<String> Split(
    /* [in] */ const String& text,
    /* [in] */ Char sep)
{
    std::vector<String> out;
    String rest = text;
    while (true) {
        Integer at = rest.IndexOf(sep);
        if (at < 0) {
            out.push_back(rest);
            return out;
        }
        out.push_back(rest.Substring(0, at));
        rest = rest.Substring(at + 1, rest.GetLength());
    }
}

static String JoinOf(
    /* [in] */ const Array<IInterface*>& array)
{
    String joined;
    for (Integer i = 0;  i < array.GetLength();  i++) {
        if (i > 0) {
            joined += String(",");
        }
        joined += AnsOf(array[i]);
    }
    return joined;
}

/** A collection holding what the text stands for. It is handed back held,
 *  because the elements it holds belong to nobody else. */
static AutoPtr<ICollection> CollectionOf(
    /* [in] */ const String& spec)
{
    AutoPtr<IArrayList> list;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&list));
    std::vector<String> toks = Split(spec, U',');
    for (size_t i = 0;  i < toks.size();  i++) {
        if (toks[i].GetLength() == 0) {
            continue;
        }
        AutoPtr<IInterface> boxed = BoxOf(toks[i]);
        list->Add(boxed);
    }
    AutoPtr<ICollection> c = ICollection::Probe(list);
    return c;
}

/** The hands a spec leaves behind: the line itself, a window on it, the two
 *  walks over it and the copy of it. */
struct LineState {
    AutoPtr<IArrayList> list;
    AutoPtr<IList> view;
    AutoPtr<IIterator> it;
    AutoPtr<IListIterator> lit;
    AutoPtr<IArrayList> clone;
};

/** Says one operation to a list and answers what the java one answers: the
 *  thing it hands back, written as text, or ! followed by the name of what it
 *  threw. Operations that hand nothing back answer ~. */
static void Say(
    /* [in] */ IList* l,
    /* [in] */ const String& op,
    /* [out] */ String& out)
{
    Integer colon = op.IndexOf(U':');
    String head = colon < 0 ? op : op.Substring(0, colon);
    String tail = colon < 0 ? String() : op.Substring(colon + 1, op.GetLength());
    std::vector<String> n = Split(tail, U',');
    ECode ec = NOERROR;
    Boolean flag = false;
    AutoPtr<IInterface> boxed;
    IInterface* prev = nullptr;
    out = String("~");

#define FAILURE  (String("!") + NameOfArrayList(ec))

    if (head.Equals(String("a"))) {
        boxed = BoxOf(tail);
        ec = l->Add(boxed, &flag);
        if (FAILED(ec)) { out = FAILURE; return; }
        out = String(flag ? "true" : "false");
        return;
    }
    if (head.Equals(String("ai"))) {
        boxed = BoxOf(n[1]);
        ec = l->Add((Integer)std::atoi(n[0].string()), boxed);
        if (FAILED(ec)) { out = FAILURE; return; }
        return;
    }
    if (head.Equals(String("s"))) {
        boxed = BoxOf(n[1]);
        ec = l->Set((Integer)std::atoi(n[0].string()), boxed, &prev);
        if (FAILED(ec)) { out = FAILURE; return; }
        out = AnsOf(prev);
        return;
    }
    if (head.Equals(String("rmi"))) {
        ec = l->Remove((Integer)std::atoi(tail.string()), &prev);
        if (FAILED(ec)) { out = FAILURE; return; }
        out = AnsOf(prev);
        return;
    }
    if (head.Equals(String("rmo"))) {
        boxed = BoxOf(tail);
        ec = l->Remove(boxed, &flag);
        if (FAILED(ec)) { out = FAILURE; return; }
        out = String(flag ? "true" : "false");
        return;
    }
    if (head.Equals(String("cl"))) {
        ec = l->Clear();
        if (FAILED(ec)) { out = FAILURE; return; }
        return;
    }
    if (head.Equals(String("aa"))) {
        AutoPtr<ICollection> c = CollectionOf(tail);
        ec = l->AddAll(c, &flag);
        if (FAILED(ec)) { out = FAILURE; return; }
        out = String(flag ? "true" : "false");
        return;
    }
    if (head.Equals(String("aai"))) {
        // The index is the number before the first comma; everything after
        // it is the elements, which may be more than one and may be []
        Integer at = tail.IndexOf(U',');
        String rest = at < 0 ? String() : tail.Substring(at + 1, tail.GetLength());
        AutoPtr<ICollection> c = CollectionOf(rest);
        ec = l->AddAll((Integer)std::atoi(n[0].string()), c, &flag);
        if (FAILED(ec)) { out = FAILURE; return; }
        out = String(flag ? "true" : "false");
        return;
    }
    if (head.Equals(String("rt"))) {
        AutoPtr<ICollection> c = CollectionOf(tail);
        ec = l->RetainAll(c, &flag);
        if (FAILED(ec)) { out = FAILURE; return; }
        out = String(flag ? "true" : "false");
        return;
    }
    if (head.Equals(String("rma"))) {
        AutoPtr<ICollection> c = CollectionOf(tail);
        ec = l->RemoveAll(c, &flag);
        if (FAILED(ec)) { out = FAILURE; return; }
        out = String(flag ? "true" : "false");
        return;
    }
    if (head.Equals(String("trim"))) {
        ec = IArrayList::Probe(l)->TrimToSize();
        if (FAILED(ec)) { out = FAILURE; return; }
        return;
    }
    if (head.Equals(String("ec"))) {
        ec = IArrayList::Probe(l)->EnsureCapacity((Integer)std::atoi(tail.string()));
        if (FAILED(ec)) { out = FAILURE; return; }
        return;
    }
#undef FAILURE
}

/** Walks a spec: builds the line and says to it every operation of the spec.
 *  Answers empty when every operation was taken, or ! followed by the name of
 *  what one of them threw. */
static String Walk(
    /* [in] */ const String& spec,
    /* [out] */ LineState& st)
{
    ECode ec = CArrayList::New(IID_IArrayList, (IInterface**)&st.list);

#define FAILURE  (String("!") + NameOfArrayList(ec))

    if (FAILED(ec)) {
        return FAILURE;
    }
    std::vector<String> ops = Split(spec, U';');
    for (size_t i = 0;  i < ops.size();  i++) {
        String op = ops[i];
        if (op.GetLength() == 0) {
            continue;
        }
        Integer colon = op.IndexOf(U':');
        String head = colon < 0 ? op : op.Substring(0, colon);
        String tail = colon < 0 ? String() : op.Substring(colon + 1, op.GetLength());
        std::vector<String> n = Split(tail, U',');
        if (head.Equals(String("cc"))) {
            ec = CArrayList::New((Integer)std::atoi(tail.string()),
                    IID_IArrayList, (IInterface**)&st.list);
        }
        else if (head.Equals(String("col"))) {
            AutoPtr<ICollection> c = CollectionOf(tail);
            ec = CArrayList::New(c, IID_IArrayList, (IInterface**)&st.list);
        }
        else if (head.Equals(String("mk"))) {
            ec = st.list->SubList((Integer)std::atoi(n[0].string()),
                    (Integer)std::atoi(n[1].string()), st.view);
        }
        else if (head.Equals(String("vo"))) {
            String said;
            Say(st.view, tail, said);
            if (said.GetLength() > 0 && said.Substring(0, 1).Equals(String("!"))) {
                return said;
            }
            continue;
        }
        else if (head.Equals(String("mkit"))) {
            ec = st.list->GetIterator(st.it);
        }
        else if (head.Equals(String("in"))) {
            AutoPtr<IInterface> obj;
            ec = st.it->Next(obj);
        }
        else if (head.Equals(String("irm"))) {
            ec = st.it->Remove();
        }
        else if (head.Equals(String("mklit"))) {
            if (tail.GetLength() == 0) {
                ec = st.list->GetListIterator(st.lit);
            }
            else {
                ec = st.list->GetListIterator((Integer)std::atoi(tail.string()),
                        st.lit);
            }
        }
        else if (head.Equals(String("ln"))) {
            AutoPtr<IInterface> obj;
            ec = st.lit->Next(obj);
        }
        else if (head.Equals(String("lp"))) {
            AutoPtr<IInterface> obj;
            ec = st.lit->Previous(obj);
        }
        else if (head.Equals(String("ladd"))) {
            AutoPtr<IInterface> boxed = BoxOf(tail);
            ec = st.lit->Add(boxed);
        }
        else if (head.Equals(String("lset"))) {
            AutoPtr<IInterface> boxed = BoxOf(tail);
            ec = st.lit->Set(boxed);
        }
        else if (head.Equals(String("lrm"))) {
            ec = st.lit->Remove();
        }
        else if (head.Equals(String("clo"))) {
            ec = ICloneable::Probe(st.list.Get())->Clone(IID_IArrayList,
                    (IInterface**)&st.clone);
        }
        else if (head.Equals(String("co"))) {
            String said;
            Say(IList::Probe(st.clone.Get()), tail, said);
            if (said.GetLength() > 0 && said.Substring(0, 1).Equals(String("!"))) {
                return said;
            }
            continue;
        }
        else {
            String said;
            Say(IList::Probe(st.list.Get()), op, said);
            if (said.GetLength() > 0 && said.Substring(0, 1).Equals(String("!"))) {
                return said;
            }
            continue;
        }
        if (FAILED(ec)) {
            return FAILURE;
        }
    }
    return String();
#undef FAILURE
}

static String OneAnswer(
    /* [in] */ LineState& st,
    /* [in] */ const String& question)
{
    Integer colon = question.IndexOf(U':');
    String head = colon < 0 ? question : question.Substring(0, colon);
    String tail = colon < 0 ? String() : question.Substring(colon + 1,
            question.GetLength());
    ECode ec = NOERROR;
    Boolean flag = false;
    Integer number = 0;
    Long hash = 0;
    AutoPtr<IInterface> obj;

#define FAILURE  (String("!") + NameOfArrayList(ec))

    if (head.Equals(String("str"))) {
        return SaidOf(st.list);
    }
    if (head.Equals(String("size"))) {
        ec = st.list->GetSize(number);
        if (FAILED(ec)) return FAILURE;
        return String(std::to_string(number).c_str());
    }
    if (head.Equals(String("empty"))) {
        ec = st.list->IsEmpty(flag);
        if (FAILED(ec)) return FAILURE;
        return String(flag ? "true" : "false");
    }
    if (head.Equals(String("hash"))) {
        ec = st.list->GetHashCode(hash);
        if (FAILED(ec)) return FAILURE;
        return String(std::to_string(hash).c_str());
    }
    if (head.Equals(String("get"))) {
        ec = st.list->Get((Integer)std::atoi(tail.string()), obj);
        if (FAILED(ec)) return FAILURE;
        return AnsOf(obj);
    }
    if (head.Equals(String("idx"))) {
        AutoPtr<IInterface> boxed = BoxOf(tail);
        ec = st.list->IndexOf(boxed, number);
        if (FAILED(ec)) return FAILURE;
        return String(std::to_string(number).c_str());
    }
    if (head.Equals(String("lidx"))) {
        AutoPtr<IInterface> boxed = BoxOf(tail);
        ec = st.list->LastIndexOf(boxed, number);
        if (FAILED(ec)) return FAILURE;
        return String(std::to_string(number).c_str());
    }
    if (head.Equals(String("has"))) {
        AutoPtr<IInterface> boxed = BoxOf(tail);
        ec = st.list->Contains(boxed, flag);
        if (FAILED(ec)) return FAILURE;
        return String(flag ? "true" : "false");
    }
    if (head.Equals(String("hasall"))) {
        AutoPtr<ICollection> c = CollectionOf(tail);
        ec = st.list->ContainsAll(c, flag);
        if (FAILED(ec)) return FAILURE;
        return String(flag ? "true" : "false");
    }
    if (head.Equals(String("ta"))) {
        Array<IInterface*> array;
        Array<IInterface*>* held = nullptr;
        ec = st.list->ToArray(&held);
        if (FAILED(ec)) return FAILURE;
        if (nullptr != held) { array = *held; delete held; }
        return String(std::to_string(array.GetLength()).c_str()) + String(":")
                + JoinOf(array);
    }
    if (head.Equals(String("cstr")) || head.Equals(String("ceq"))) {
        // A fresh copy every time, as the java side asks: the copy a spec
        // made and then changed is not the one being asked about here
        AutoPtr<IArrayList> copy;
        ec = ICloneable::Probe(st.list.Get())->Clone(IID_IArrayList,
                (IInterface**)&copy);
        if (FAILED(ec)) return FAILURE;
        if (head.Equals(String("cstr"))) {
            return SaidOf(copy);
        }
        ec = IObject::Probe(copy.Get())->Equals(st.list, flag);
        if (FAILED(ec)) return FAILURE;
        return String(flag ? "true" : "false");
    }
    if (head.Equals(String("eqself"))) {
        ec = IObject::Probe(st.list.Get())->Equals(st.list, flag);
        if (FAILED(ec)) return FAILURE;
        return String(flag ? "true" : "false");
    }
    if (head.Equals(String("eqc"))) {
        AutoPtr<ICollection> c = CollectionOf(tail);
        ec = IObject::Probe(st.list.Get())->Equals(c, flag);
        if (FAILED(ec)) return FAILURE;
        return String(flag ? "true" : "false");
    }
    if (head.Equals(String("vstr"))) {
        return SaidOf(st.view);
    }
    if (head.Equals(String("vsize"))) {
        ec = IList::Probe(st.view.Get())->GetSize(number);
        if (FAILED(ec)) return FAILURE;
        return String(std::to_string(number).c_str());
    }
    if (head.Equals(String("vhash"))) {
        ec = IList::Probe(st.view.Get())->GetHashCode(hash);
        if (FAILED(ec)) return FAILURE;
        return String(std::to_string(hash).c_str());
    }
    if (head.Equals(String("vget"))) {
        ec = IList::Probe(st.view.Get())->Get((Integer)std::atoi(tail.string()),
                obj);
        if (FAILED(ec)) return FAILURE;
        return AnsOf(obj);
    }
    if (head.Equals(String("vidx"))) {
        AutoPtr<IInterface> boxed = BoxOf(tail);
        ec = IList::Probe(st.view.Get())->IndexOf(boxed, number);
        if (FAILED(ec)) return FAILURE;
        return String(std::to_string(number).c_str());
    }
    if (head.Equals(String("itn"))) {
        ec = st.it->Next(obj);
        if (FAILED(ec)) return FAILURE;
        return AnsOf(obj);
    }
    if (head.Equals(String("ith"))) {
        ec = st.it->HasNext(flag);
        if (FAILED(ec)) return FAILURE;
        return String(flag ? "true" : "false");
    }
    if (head.Equals(String("lnx"))) {
        ec = st.lit->Next(obj);
        if (FAILED(ec)) return FAILURE;
        return AnsOf(obj);
    }
    if (head.Equals(String("lpr"))) {
        ec = st.lit->Previous(obj);
        if (FAILED(ec)) return FAILURE;
        return AnsOf(obj);
    }
    if (head.Equals(String("lidxn"))) {
        ec = st.lit->GetNextIndex(number);
        if (FAILED(ec)) return FAILURE;
        return String(std::to_string(number).c_str());
    }
    if (head.Equals(String("lidxp"))) {
        ec = st.lit->GetPreviousIndex(number);
        if (FAILED(ec)) return FAILURE;
        return String(std::to_string(number).c_str());
    }
    if (head.Equals(String("lhh"))) {
        ec = st.lit->HasNext(flag);
        if (FAILED(ec)) return FAILURE;
        return String(flag ? "true" : "false");
    }
    if (head.Equals(String("lhp"))) {
        ec = st.lit->HasPrevious(flag);
        if (FAILED(ec)) return FAILURE;
        return String(flag ? "true" : "false");
    }
    if (head.Equals(String("do"))) {
        String said;
        Say(IList::Probe(st.list.Get()), tail, said);
        return said;
    }
    return String("?");
#undef FAILURE
}

static String NameOfArrayList(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("ArrayIndexOutOfBoundsException");
    }
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("IndexOutOfBoundsException");
    }
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("NoSuchElementException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    if (ec == E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    if (ec == como::core::E_ILLEGAL_STATE_EXCEPTION) {
        return String("IllegalStateException");
    }
    if (ec == como::util::E_CONCURRENT_MODIFICATION_EXCEPTION) {
        return String("ConcurrentModificationException");
    }
    if (ec == como::core::E_CLASS_CAST_EXCEPTION) {
        return String("ClassCastException");
    }
    return String("SomethingElse");
}


static const struct { const char* spec; const char* ask; const char* answer; } AL_ROWS[] = {
    { "", "do:a:7", "true" },
    { "a:7", "str", "[7]" },
    { "a:7", "size", "1" },
    { "", "do:a:~", "true" },
    { "a:~", "str", "[null]" },
    { "a:~", "size", "1" },
    { "", "do:ai:0,7", "~" },
    { "ai:0,7", "str", "[7]" },
    { "ai:0,7", "size", "1" },
    { "", "do:ai:1,7", "!IndexOutOfBoundsException" },
    { "ai:1,7", "str", "!IndexOutOfBoundsException" },
    { "ai:1,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:ai:2,7", "!IndexOutOfBoundsException" },
    { "ai:2,7", "str", "!IndexOutOfBoundsException" },
    { "ai:2,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:ai:3,7", "!IndexOutOfBoundsException" },
    { "ai:3,7", "str", "!IndexOutOfBoundsException" },
    { "ai:3,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:ai:4,7", "!IndexOutOfBoundsException" },
    { "ai:4,7", "str", "!IndexOutOfBoundsException" },
    { "ai:4,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:ai:5,7", "!IndexOutOfBoundsException" },
    { "ai:5,7", "str", "!IndexOutOfBoundsException" },
    { "ai:5,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:ai:6,7", "!IndexOutOfBoundsException" },
    { "ai:6,7", "str", "!IndexOutOfBoundsException" },
    { "ai:6,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:ai:-1,7", "!IndexOutOfBoundsException" },
    { "ai:-1,7", "str", "!IndexOutOfBoundsException" },
    { "ai:-1,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:s:0,7", "!IndexOutOfBoundsException" },
    { "s:0,7", "str", "!IndexOutOfBoundsException" },
    { "s:0,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:s:1,7", "!IndexOutOfBoundsException" },
    { "s:1,7", "str", "!IndexOutOfBoundsException" },
    { "s:1,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:s:2,7", "!IndexOutOfBoundsException" },
    { "s:2,7", "str", "!IndexOutOfBoundsException" },
    { "s:2,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:s:3,7", "!IndexOutOfBoundsException" },
    { "s:3,7", "str", "!IndexOutOfBoundsException" },
    { "s:3,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:s:4,7", "!IndexOutOfBoundsException" },
    { "s:4,7", "str", "!IndexOutOfBoundsException" },
    { "s:4,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:s:5,7", "!IndexOutOfBoundsException" },
    { "s:5,7", "str", "!IndexOutOfBoundsException" },
    { "s:5,7", "size", "!IndexOutOfBoundsException" },
    { "", "do:s:-1,7", "!ArrayIndexOutOfBoundsException" },
    { "s:-1,7", "str", "!ArrayIndexOutOfBoundsException" },
    { "s:-1,7", "size", "!ArrayIndexOutOfBoundsException" },
    { "", "do:rmi:0", "!IndexOutOfBoundsException" },
    { "rmi:0", "str", "!IndexOutOfBoundsException" },
    { "rmi:0", "size", "!IndexOutOfBoundsException" },
    { "", "do:rmi:1", "!IndexOutOfBoundsException" },
    { "rmi:1", "str", "!IndexOutOfBoundsException" },
    { "rmi:1", "size", "!IndexOutOfBoundsException" },
    { "", "do:rmi:2", "!IndexOutOfBoundsException" },
    { "rmi:2", "str", "!IndexOutOfBoundsException" },
    { "rmi:2", "size", "!IndexOutOfBoundsException" },
    { "", "do:rmi:3", "!IndexOutOfBoundsException" },
    { "rmi:3", "str", "!IndexOutOfBoundsException" },
    { "rmi:3", "size", "!IndexOutOfBoundsException" },
    { "", "do:rmi:4", "!IndexOutOfBoundsException" },
    { "rmi:4", "str", "!IndexOutOfBoundsException" },
    { "rmi:4", "size", "!IndexOutOfBoundsException" },
    { "", "do:rmi:-1", "!ArrayIndexOutOfBoundsException" },
    { "rmi:-1", "str", "!ArrayIndexOutOfBoundsException" },
    { "rmi:-1", "size", "!ArrayIndexOutOfBoundsException" },
    { "", "do:rmo:1", "false" },
    { "rmo:1", "str", "[]" },
    { "rmo:1", "size", "0" },
    { "", "do:rmo:2", "false" },
    { "rmo:2", "str", "[]" },
    { "rmo:2", "size", "0" },
    { "", "do:rmo:7", "false" },
    { "rmo:7", "str", "[]" },
    { "rmo:7", "size", "0" },
    { "", "do:rmo:~", "false" },
    { "rmo:~", "str", "[]" },
    { "rmo:~", "size", "0" },
    { "", "do:cl", "~" },
    { "cl", "str", "[]" },
    { "cl", "size", "0" },
    { "", "do:aa:7,8", "true" },
    { "aa:7,8", "str", "[7, 8]" },
    { "aa:7,8", "size", "2" },
    { "", "do:aa:", "false" },
    { "aa:", "str", "[]" },
    { "aa:", "size", "0" },
    { "", "do:aa:1,2", "true" },
    { "aa:1,2", "str", "[1, 2]" },
    { "aa:1,2", "size", "2" },
    { "", "do:aa:7,~", "true" },
    { "aa:7,~", "str", "[7, null]" },
    { "aa:7,~", "size", "2" },
    { "", "do:aai:0,7,8", "true" },
    { "aai:0,7,8", "str", "[7, 8]" },
    { "aai:0,7,8", "size", "2" },
    { "", "do:aai:1,7,8", "!IndexOutOfBoundsException" },
    { "aai:1,7,8", "str", "!IndexOutOfBoundsException" },
    { "aai:1,7,8", "size", "!IndexOutOfBoundsException" },
    { "", "do:aai:2,7,8", "!IndexOutOfBoundsException" },
    { "aai:2,7,8", "str", "!IndexOutOfBoundsException" },
    { "aai:2,7,8", "size", "!IndexOutOfBoundsException" },
    { "", "do:aai:3,7,8", "!IndexOutOfBoundsException" },
    { "aai:3,7,8", "str", "!IndexOutOfBoundsException" },
    { "aai:3,7,8", "size", "!IndexOutOfBoundsException" },
    { "", "do:aai:4,7,8", "!IndexOutOfBoundsException" },
    { "aai:4,7,8", "str", "!IndexOutOfBoundsException" },
    { "aai:4,7,8", "size", "!IndexOutOfBoundsException" },
    { "", "do:aai:5,7,8", "!IndexOutOfBoundsException" },
    { "aai:5,7,8", "str", "!IndexOutOfBoundsException" },
    { "aai:5,7,8", "size", "!IndexOutOfBoundsException" },
    { "", "do:aai:-1,7,8", "!IndexOutOfBoundsException" },
    { "aai:-1,7,8", "str", "!IndexOutOfBoundsException" },
    { "aai:-1,7,8", "size", "!IndexOutOfBoundsException" },
    { "", "do:aai:0,", "false" },
    { "aai:0,", "str", "[]" },
    { "aai:0,", "size", "0" },
    { "", "do:rt:1,2", "false" },
    { "rt:1,2", "str", "[]" },
    { "rt:1,2", "size", "0" },
    { "", "do:rt:7", "false" },
    { "rt:7", "str", "[]" },
    { "rt:7", "size", "0" },
    { "", "do:rt:", "false" },
    { "rt:", "str", "[]" },
    { "rt:", "size", "0" },
    { "", "do:rt:1,7", "false" },
    { "rt:1,7", "str", "[]" },
    { "rt:1,7", "size", "0" },
    { "", "do:rt:~", "false" },
    { "rt:~", "str", "[]" },
    { "rt:~", "size", "0" },
    { "", "do:rma:1", "false" },
    { "rma:1", "str", "[]" },
    { "rma:1", "size", "0" },
    { "", "do:rma:7", "false" },
    { "rma:7", "str", "[]" },
    { "rma:7", "size", "0" },
    { "", "do:rma:", "false" },
    { "rma:", "str", "[]" },
    { "rma:", "size", "0" },
    { "", "do:rma:1,2,3", "false" },
    { "rma:1,2,3", "str", "[]" },
    { "rma:1,2,3", "size", "0" },
    { "", "do:rma:~", "false" },
    { "rma:~", "str", "[]" },
    { "rma:~", "size", "0" },
    { "", "do:trim", "~" },
    { "trim", "str", "[]" },
    { "trim", "size", "0" },
    { "", "do:ec:0", "~" },
    { "ec:0", "str", "[]" },
    { "ec:0", "size", "0" },
    { "", "do:ec:10", "~" },
    { "ec:10", "str", "[]" },
    { "ec:10", "size", "0" },
    { "", "do:ec:-5", "~" },
    { "ec:-5", "str", "[]" },
    { "ec:-5", "size", "0" },
    { "", "do:ec:1", "~" },
    { "ec:1", "str", "[]" },
    { "ec:1", "size", "0" },
    { "col:1", "do:a:7", "true" },
    { "col:1;a:7", "str", "[1, 7]" },
    { "col:1;a:7", "size", "2" },
    { "col:1", "do:a:~", "true" },
    { "col:1;a:~", "str", "[1, null]" },
    { "col:1;a:~", "size", "2" },
    { "col:1", "do:ai:0,7", "~" },
    { "col:1;ai:0,7", "str", "[7, 1]" },
    { "col:1;ai:0,7", "size", "2" },
    { "col:1", "do:ai:1,7", "~" },
    { "col:1;ai:1,7", "str", "[1, 7]" },
    { "col:1;ai:1,7", "size", "2" },
    { "col:1", "do:ai:2,7", "!IndexOutOfBoundsException" },
    { "col:1;ai:2,7", "str", "!IndexOutOfBoundsException" },
    { "col:1;ai:2,7", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:ai:3,7", "!IndexOutOfBoundsException" },
    { "col:1;ai:3,7", "str", "!IndexOutOfBoundsException" },
    { "col:1;ai:3,7", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:ai:4,7", "!IndexOutOfBoundsException" },
    { "col:1;ai:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:1;ai:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:ai:5,7", "!IndexOutOfBoundsException" },
    { "col:1;ai:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:1;ai:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:ai:6,7", "!IndexOutOfBoundsException" },
    { "col:1;ai:6,7", "str", "!IndexOutOfBoundsException" },
    { "col:1;ai:6,7", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:ai:-1,7", "!IndexOutOfBoundsException" },
    { "col:1;ai:-1,7", "str", "!IndexOutOfBoundsException" },
    { "col:1;ai:-1,7", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:s:0,7", "1" },
    { "col:1;s:0,7", "str", "[7]" },
    { "col:1;s:0,7", "size", "1" },
    { "col:1", "do:s:1,7", "!IndexOutOfBoundsException" },
    { "col:1;s:1,7", "str", "!IndexOutOfBoundsException" },
    { "col:1;s:1,7", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:s:2,7", "!IndexOutOfBoundsException" },
    { "col:1;s:2,7", "str", "!IndexOutOfBoundsException" },
    { "col:1;s:2,7", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:s:3,7", "!IndexOutOfBoundsException" },
    { "col:1;s:3,7", "str", "!IndexOutOfBoundsException" },
    { "col:1;s:3,7", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:s:4,7", "!IndexOutOfBoundsException" },
    { "col:1;s:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:1;s:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:s:5,7", "!IndexOutOfBoundsException" },
    { "col:1;s:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:1;s:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:s:-1,7", "!ArrayIndexOutOfBoundsException" },
    { "col:1;s:-1,7", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:1;s:-1,7", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:1", "do:rmi:0", "1" },
    { "col:1;rmi:0", "str", "[]" },
    { "col:1;rmi:0", "size", "0" },
    { "col:1", "do:rmi:1", "!IndexOutOfBoundsException" },
    { "col:1;rmi:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;rmi:1", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:rmi:2", "!IndexOutOfBoundsException" },
    { "col:1;rmi:2", "str", "!IndexOutOfBoundsException" },
    { "col:1;rmi:2", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:rmi:3", "!IndexOutOfBoundsException" },
    { "col:1;rmi:3", "str", "!IndexOutOfBoundsException" },
    { "col:1;rmi:3", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:rmi:4", "!IndexOutOfBoundsException" },
    { "col:1;rmi:4", "str", "!IndexOutOfBoundsException" },
    { "col:1;rmi:4", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:rmi:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:1;rmi:-1", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:1;rmi:-1", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:1", "do:rmo:1", "true" },
    { "col:1;rmo:1", "str", "[]" },
    { "col:1;rmo:1", "size", "0" },
    { "col:1", "do:rmo:2", "false" },
    { "col:1;rmo:2", "str", "[1]" },
    { "col:1;rmo:2", "size", "1" },
    { "col:1", "do:rmo:7", "false" },
    { "col:1;rmo:7", "str", "[1]" },
    { "col:1;rmo:7", "size", "1" },
    { "col:1", "do:rmo:~", "false" },
    { "col:1;rmo:~", "str", "[1]" },
    { "col:1;rmo:~", "size", "1" },
    { "col:1", "do:cl", "~" },
    { "col:1;cl", "str", "[]" },
    { "col:1;cl", "size", "0" },
    { "col:1", "do:aa:7,8", "true" },
    { "col:1;aa:7,8", "str", "[1, 7, 8]" },
    { "col:1;aa:7,8", "size", "3" },
    { "col:1", "do:aa:", "false" },
    { "col:1;aa:", "str", "[1]" },
    { "col:1;aa:", "size", "1" },
    { "col:1", "do:aa:1,2", "true" },
    { "col:1;aa:1,2", "str", "[1, 1, 2]" },
    { "col:1;aa:1,2", "size", "3" },
    { "col:1", "do:aa:7,~", "true" },
    { "col:1;aa:7,~", "str", "[1, 7, null]" },
    { "col:1;aa:7,~", "size", "3" },
    { "col:1", "do:aai:0,7,8", "true" },
    { "col:1;aai:0,7,8", "str", "[7, 8, 1]" },
    { "col:1;aai:0,7,8", "size", "3" },
    { "col:1", "do:aai:1,7,8", "true" },
    { "col:1;aai:1,7,8", "str", "[1, 7, 8]" },
    { "col:1;aai:1,7,8", "size", "3" },
    { "col:1", "do:aai:2,7,8", "!IndexOutOfBoundsException" },
    { "col:1;aai:2,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1;aai:2,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:aai:3,7,8", "!IndexOutOfBoundsException" },
    { "col:1;aai:3,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1;aai:3,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:aai:4,7,8", "!IndexOutOfBoundsException" },
    { "col:1;aai:4,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1;aai:4,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:aai:5,7,8", "!IndexOutOfBoundsException" },
    { "col:1;aai:5,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1;aai:5,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:aai:-1,7,8", "!IndexOutOfBoundsException" },
    { "col:1;aai:-1,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1;aai:-1,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1", "do:aai:0,", "false" },
    { "col:1;aai:0,", "str", "[1]" },
    { "col:1;aai:0,", "size", "1" },
    { "col:1", "do:rt:1,2", "false" },
    { "col:1;rt:1,2", "str", "[1]" },
    { "col:1;rt:1,2", "size", "1" },
    { "col:1", "do:rt:7", "true" },
    { "col:1;rt:7", "str", "[]" },
    { "col:1;rt:7", "size", "0" },
    { "col:1", "do:rt:", "true" },
    { "col:1;rt:", "str", "[]" },
    { "col:1;rt:", "size", "0" },
    { "col:1", "do:rt:1,7", "false" },
    { "col:1;rt:1,7", "str", "[1]" },
    { "col:1;rt:1,7", "size", "1" },
    { "col:1", "do:rt:~", "true" },
    { "col:1;rt:~", "str", "[]" },
    { "col:1;rt:~", "size", "0" },
    { "col:1", "do:rma:1", "true" },
    { "col:1;rma:1", "str", "[]" },
    { "col:1;rma:1", "size", "0" },
    { "col:1", "do:rma:7", "false" },
    { "col:1;rma:7", "str", "[1]" },
    { "col:1;rma:7", "size", "1" },
    { "col:1", "do:rma:", "false" },
    { "col:1;rma:", "str", "[1]" },
    { "col:1;rma:", "size", "1" },
    { "col:1", "do:rma:1,2,3", "true" },
    { "col:1;rma:1,2,3", "str", "[]" },
    { "col:1;rma:1,2,3", "size", "0" },
    { "col:1", "do:rma:~", "false" },
    { "col:1;rma:~", "str", "[1]" },
    { "col:1;rma:~", "size", "1" },
    { "col:1", "do:trim", "~" },
    { "col:1;trim", "str", "[1]" },
    { "col:1;trim", "size", "1" },
    { "col:1", "do:ec:0", "~" },
    { "col:1;ec:0", "str", "[1]" },
    { "col:1;ec:0", "size", "1" },
    { "col:1", "do:ec:10", "~" },
    { "col:1;ec:10", "str", "[1]" },
    { "col:1;ec:10", "size", "1" },
    { "col:1", "do:ec:-5", "~" },
    { "col:1;ec:-5", "str", "[1]" },
    { "col:1;ec:-5", "size", "1" },
    { "col:1", "do:ec:1", "~" },
    { "col:1;ec:1", "str", "[1]" },
    { "col:1;ec:1", "size", "1" },
    { "col:1,2", "do:a:7", "true" },
    { "col:1,2;a:7", "str", "[1, 2, 7]" },
    { "col:1,2;a:7", "size", "3" },
    { "col:1,2", "do:a:~", "true" },
    { "col:1,2;a:~", "str", "[1, 2, null]" },
    { "col:1,2;a:~", "size", "3" },
    { "col:1,2", "do:ai:0,7", "~" },
    { "col:1,2;ai:0,7", "str", "[7, 1, 2]" },
    { "col:1,2;ai:0,7", "size", "3" },
    { "col:1,2", "do:ai:1,7", "~" },
    { "col:1,2;ai:1,7", "str", "[1, 7, 2]" },
    { "col:1,2;ai:1,7", "size", "3" },
    { "col:1,2", "do:ai:2,7", "~" },
    { "col:1,2;ai:2,7", "str", "[1, 2, 7]" },
    { "col:1,2;ai:2,7", "size", "3" },
    { "col:1,2", "do:ai:3,7", "!IndexOutOfBoundsException" },
    { "col:1,2;ai:3,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;ai:3,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:ai:4,7", "!IndexOutOfBoundsException" },
    { "col:1,2;ai:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;ai:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:ai:5,7", "!IndexOutOfBoundsException" },
    { "col:1,2;ai:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;ai:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:ai:6,7", "!IndexOutOfBoundsException" },
    { "col:1,2;ai:6,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;ai:6,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:ai:-1,7", "!IndexOutOfBoundsException" },
    { "col:1,2;ai:-1,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;ai:-1,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:s:0,7", "1" },
    { "col:1,2;s:0,7", "str", "[7, 2]" },
    { "col:1,2;s:0,7", "size", "2" },
    { "col:1,2", "do:s:1,7", "2" },
    { "col:1,2;s:1,7", "str", "[1, 7]" },
    { "col:1,2;s:1,7", "size", "2" },
    { "col:1,2", "do:s:2,7", "!IndexOutOfBoundsException" },
    { "col:1,2;s:2,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;s:2,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:s:3,7", "!IndexOutOfBoundsException" },
    { "col:1,2;s:3,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;s:3,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:s:4,7", "!IndexOutOfBoundsException" },
    { "col:1,2;s:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;s:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:s:5,7", "!IndexOutOfBoundsException" },
    { "col:1,2;s:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;s:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:s:-1,7", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2;s:-1,7", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2;s:-1,7", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2", "do:rmi:0", "1" },
    { "col:1,2;rmi:0", "str", "[2]" },
    { "col:1,2;rmi:0", "size", "1" },
    { "col:1,2", "do:rmi:1", "2" },
    { "col:1,2;rmi:1", "str", "[1]" },
    { "col:1,2;rmi:1", "size", "1" },
    { "col:1,2", "do:rmi:2", "!IndexOutOfBoundsException" },
    { "col:1,2;rmi:2", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;rmi:2", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:rmi:3", "!IndexOutOfBoundsException" },
    { "col:1,2;rmi:3", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;rmi:3", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:rmi:4", "!IndexOutOfBoundsException" },
    { "col:1,2;rmi:4", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;rmi:4", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:rmi:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2;rmi:-1", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2;rmi:-1", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2", "do:rmo:1", "true" },
    { "col:1,2;rmo:1", "str", "[2]" },
    { "col:1,2;rmo:1", "size", "1" },
    { "col:1,2", "do:rmo:2", "true" },
    { "col:1,2;rmo:2", "str", "[1]" },
    { "col:1,2;rmo:2", "size", "1" },
    { "col:1,2", "do:rmo:7", "false" },
    { "col:1,2;rmo:7", "str", "[1, 2]" },
    { "col:1,2;rmo:7", "size", "2" },
    { "col:1,2", "do:rmo:~", "false" },
    { "col:1,2;rmo:~", "str", "[1, 2]" },
    { "col:1,2;rmo:~", "size", "2" },
    { "col:1,2", "do:cl", "~" },
    { "col:1,2;cl", "str", "[]" },
    { "col:1,2;cl", "size", "0" },
    { "col:1,2", "do:aa:7,8", "true" },
    { "col:1,2;aa:7,8", "str", "[1, 2, 7, 8]" },
    { "col:1,2;aa:7,8", "size", "4" },
    { "col:1,2", "do:aa:", "false" },
    { "col:1,2;aa:", "str", "[1, 2]" },
    { "col:1,2;aa:", "size", "2" },
    { "col:1,2", "do:aa:1,2", "true" },
    { "col:1,2;aa:1,2", "str", "[1, 2, 1, 2]" },
    { "col:1,2;aa:1,2", "size", "4" },
    { "col:1,2", "do:aa:7,~", "true" },
    { "col:1,2;aa:7,~", "str", "[1, 2, 7, null]" },
    { "col:1,2;aa:7,~", "size", "4" },
    { "col:1,2", "do:aai:0,7,8", "true" },
    { "col:1,2;aai:0,7,8", "str", "[7, 8, 1, 2]" },
    { "col:1,2;aai:0,7,8", "size", "4" },
    { "col:1,2", "do:aai:1,7,8", "true" },
    { "col:1,2;aai:1,7,8", "str", "[1, 7, 8, 2]" },
    { "col:1,2;aai:1,7,8", "size", "4" },
    { "col:1,2", "do:aai:2,7,8", "true" },
    { "col:1,2;aai:2,7,8", "str", "[1, 2, 7, 8]" },
    { "col:1,2;aai:2,7,8", "size", "4" },
    { "col:1,2", "do:aai:3,7,8", "!IndexOutOfBoundsException" },
    { "col:1,2;aai:3,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;aai:3,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:aai:4,7,8", "!IndexOutOfBoundsException" },
    { "col:1,2;aai:4,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;aai:4,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:aai:5,7,8", "!IndexOutOfBoundsException" },
    { "col:1,2;aai:5,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;aai:5,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:aai:-1,7,8", "!IndexOutOfBoundsException" },
    { "col:1,2;aai:-1,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;aai:-1,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1,2", "do:aai:0,", "false" },
    { "col:1,2;aai:0,", "str", "[1, 2]" },
    { "col:1,2;aai:0,", "size", "2" },
    { "col:1,2", "do:rt:1,2", "false" },
    { "col:1,2;rt:1,2", "str", "[1, 2]" },
    { "col:1,2;rt:1,2", "size", "2" },
    { "col:1,2", "do:rt:7", "true" },
    { "col:1,2;rt:7", "str", "[]" },
    { "col:1,2;rt:7", "size", "0" },
    { "col:1,2", "do:rt:", "true" },
    { "col:1,2;rt:", "str", "[]" },
    { "col:1,2;rt:", "size", "0" },
    { "col:1,2", "do:rt:1,7", "true" },
    { "col:1,2;rt:1,7", "str", "[1]" },
    { "col:1,2;rt:1,7", "size", "1" },
    { "col:1,2", "do:rt:~", "true" },
    { "col:1,2;rt:~", "str", "[]" },
    { "col:1,2;rt:~", "size", "0" },
    { "col:1,2", "do:rma:1", "true" },
    { "col:1,2;rma:1", "str", "[2]" },
    { "col:1,2;rma:1", "size", "1" },
    { "col:1,2", "do:rma:7", "false" },
    { "col:1,2;rma:7", "str", "[1, 2]" },
    { "col:1,2;rma:7", "size", "2" },
    { "col:1,2", "do:rma:", "false" },
    { "col:1,2;rma:", "str", "[1, 2]" },
    { "col:1,2;rma:", "size", "2" },
    { "col:1,2", "do:rma:1,2,3", "true" },
    { "col:1,2;rma:1,2,3", "str", "[]" },
    { "col:1,2;rma:1,2,3", "size", "0" },
    { "col:1,2", "do:rma:~", "false" },
    { "col:1,2;rma:~", "str", "[1, 2]" },
    { "col:1,2;rma:~", "size", "2" },
    { "col:1,2", "do:trim", "~" },
    { "col:1,2;trim", "str", "[1, 2]" },
    { "col:1,2;trim", "size", "2" },
    { "col:1,2", "do:ec:0", "~" },
    { "col:1,2;ec:0", "str", "[1, 2]" },
    { "col:1,2;ec:0", "size", "2" },
    { "col:1,2", "do:ec:10", "~" },
    { "col:1,2;ec:10", "str", "[1, 2]" },
    { "col:1,2;ec:10", "size", "2" },
    { "col:1,2", "do:ec:-5", "~" },
    { "col:1,2;ec:-5", "str", "[1, 2]" },
    { "col:1,2;ec:-5", "size", "2" },
    { "col:1,2", "do:ec:1", "~" },
    { "col:1,2;ec:1", "str", "[1, 2]" },
    { "col:1,2;ec:1", "size", "2" },
    { "col:1,2,3", "do:a:7", "true" },
    { "col:1,2,3;a:7", "str", "[1, 2, 3, 7]" },
    { "col:1,2,3;a:7", "size", "4" },
    { "col:1,2,3", "do:a:~", "true" },
    { "col:1,2,3;a:~", "str", "[1, 2, 3, null]" },
    { "col:1,2,3;a:~", "size", "4" },
    { "col:1,2,3", "do:ai:0,7", "~" },
    { "col:1,2,3;ai:0,7", "str", "[7, 1, 2, 3]" },
    { "col:1,2,3;ai:0,7", "size", "4" },
    { "col:1,2,3", "do:ai:1,7", "~" },
    { "col:1,2,3;ai:1,7", "str", "[1, 7, 2, 3]" },
    { "col:1,2,3;ai:1,7", "size", "4" },
    { "col:1,2,3", "do:ai:2,7", "~" },
    { "col:1,2,3;ai:2,7", "str", "[1, 2, 7, 3]" },
    { "col:1,2,3;ai:2,7", "size", "4" },
    { "col:1,2,3", "do:ai:3,7", "~" },
    { "col:1,2,3;ai:3,7", "str", "[1, 2, 3, 7]" },
    { "col:1,2,3;ai:3,7", "size", "4" },
    { "col:1,2,3", "do:ai:4,7", "!IndexOutOfBoundsException" },
    { "col:1,2,3;ai:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;ai:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:ai:5,7", "!IndexOutOfBoundsException" },
    { "col:1,2,3;ai:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;ai:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:ai:6,7", "!IndexOutOfBoundsException" },
    { "col:1,2,3;ai:6,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;ai:6,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:ai:-1,7", "!IndexOutOfBoundsException" },
    { "col:1,2,3;ai:-1,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;ai:-1,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:s:0,7", "1" },
    { "col:1,2,3;s:0,7", "str", "[7, 2, 3]" },
    { "col:1,2,3;s:0,7", "size", "3" },
    { "col:1,2,3", "do:s:1,7", "2" },
    { "col:1,2,3;s:1,7", "str", "[1, 7, 3]" },
    { "col:1,2,3;s:1,7", "size", "3" },
    { "col:1,2,3", "do:s:2,7", "3" },
    { "col:1,2,3;s:2,7", "str", "[1, 2, 7]" },
    { "col:1,2,3;s:2,7", "size", "3" },
    { "col:1,2,3", "do:s:3,7", "!IndexOutOfBoundsException" },
    { "col:1,2,3;s:3,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;s:3,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:s:4,7", "!IndexOutOfBoundsException" },
    { "col:1,2,3;s:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;s:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:s:5,7", "!IndexOutOfBoundsException" },
    { "col:1,2,3;s:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;s:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:s:-1,7", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3;s:-1,7", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3;s:-1,7", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3", "do:rmi:0", "1" },
    { "col:1,2,3;rmi:0", "str", "[2, 3]" },
    { "col:1,2,3;rmi:0", "size", "2" },
    { "col:1,2,3", "do:rmi:1", "2" },
    { "col:1,2,3;rmi:1", "str", "[1, 3]" },
    { "col:1,2,3;rmi:1", "size", "2" },
    { "col:1,2,3", "do:rmi:2", "3" },
    { "col:1,2,3;rmi:2", "str", "[1, 2]" },
    { "col:1,2,3;rmi:2", "size", "2" },
    { "col:1,2,3", "do:rmi:3", "!IndexOutOfBoundsException" },
    { "col:1,2,3;rmi:3", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;rmi:3", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:rmi:4", "!IndexOutOfBoundsException" },
    { "col:1,2,3;rmi:4", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;rmi:4", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:rmi:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3;rmi:-1", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3;rmi:-1", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3", "do:rmo:1", "true" },
    { "col:1,2,3;rmo:1", "str", "[2, 3]" },
    { "col:1,2,3;rmo:1", "size", "2" },
    { "col:1,2,3", "do:rmo:2", "true" },
    { "col:1,2,3;rmo:2", "str", "[1, 3]" },
    { "col:1,2,3;rmo:2", "size", "2" },
    { "col:1,2,3", "do:rmo:7", "false" },
    { "col:1,2,3;rmo:7", "str", "[1, 2, 3]" },
    { "col:1,2,3;rmo:7", "size", "3" },
    { "col:1,2,3", "do:rmo:~", "false" },
    { "col:1,2,3;rmo:~", "str", "[1, 2, 3]" },
    { "col:1,2,3;rmo:~", "size", "3" },
    { "col:1,2,3", "do:cl", "~" },
    { "col:1,2,3;cl", "str", "[]" },
    { "col:1,2,3;cl", "size", "0" },
    { "col:1,2,3", "do:aa:7,8", "true" },
    { "col:1,2,3;aa:7,8", "str", "[1, 2, 3, 7, 8]" },
    { "col:1,2,3;aa:7,8", "size", "5" },
    { "col:1,2,3", "do:aa:", "false" },
    { "col:1,2,3;aa:", "str", "[1, 2, 3]" },
    { "col:1,2,3;aa:", "size", "3" },
    { "col:1,2,3", "do:aa:1,2", "true" },
    { "col:1,2,3;aa:1,2", "str", "[1, 2, 3, 1, 2]" },
    { "col:1,2,3;aa:1,2", "size", "5" },
    { "col:1,2,3", "do:aa:7,~", "true" },
    { "col:1,2,3;aa:7,~", "str", "[1, 2, 3, 7, null]" },
    { "col:1,2,3;aa:7,~", "size", "5" },
    { "col:1,2,3", "do:aai:0,7,8", "true" },
    { "col:1,2,3;aai:0,7,8", "str", "[7, 8, 1, 2, 3]" },
    { "col:1,2,3;aai:0,7,8", "size", "5" },
    { "col:1,2,3", "do:aai:1,7,8", "true" },
    { "col:1,2,3;aai:1,7,8", "str", "[1, 7, 8, 2, 3]" },
    { "col:1,2,3;aai:1,7,8", "size", "5" },
    { "col:1,2,3", "do:aai:2,7,8", "true" },
    { "col:1,2,3;aai:2,7,8", "str", "[1, 2, 7, 8, 3]" },
    { "col:1,2,3;aai:2,7,8", "size", "5" },
    { "col:1,2,3", "do:aai:3,7,8", "true" },
    { "col:1,2,3;aai:3,7,8", "str", "[1, 2, 3, 7, 8]" },
    { "col:1,2,3;aai:3,7,8", "size", "5" },
    { "col:1,2,3", "do:aai:4,7,8", "!IndexOutOfBoundsException" },
    { "col:1,2,3;aai:4,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;aai:4,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:aai:5,7,8", "!IndexOutOfBoundsException" },
    { "col:1,2,3;aai:5,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;aai:5,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:aai:-1,7,8", "!IndexOutOfBoundsException" },
    { "col:1,2,3;aai:-1,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;aai:-1,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "do:aai:0,", "false" },
    { "col:1,2,3;aai:0,", "str", "[1, 2, 3]" },
    { "col:1,2,3;aai:0,", "size", "3" },
    { "col:1,2,3", "do:rt:1,2", "true" },
    { "col:1,2,3;rt:1,2", "str", "[1, 2]" },
    { "col:1,2,3;rt:1,2", "size", "2" },
    { "col:1,2,3", "do:rt:7", "true" },
    { "col:1,2,3;rt:7", "str", "[]" },
    { "col:1,2,3;rt:7", "size", "0" },
    { "col:1,2,3", "do:rt:", "true" },
    { "col:1,2,3;rt:", "str", "[]" },
    { "col:1,2,3;rt:", "size", "0" },
    { "col:1,2,3", "do:rt:1,7", "true" },
    { "col:1,2,3;rt:1,7", "str", "[1]" },
    { "col:1,2,3;rt:1,7", "size", "1" },
    { "col:1,2,3", "do:rt:~", "true" },
    { "col:1,2,3;rt:~", "str", "[]" },
    { "col:1,2,3;rt:~", "size", "0" },
    { "col:1,2,3", "do:rma:1", "true" },
    { "col:1,2,3;rma:1", "str", "[2, 3]" },
    { "col:1,2,3;rma:1", "size", "2" },
    { "col:1,2,3", "do:rma:7", "false" },
    { "col:1,2,3;rma:7", "str", "[1, 2, 3]" },
    { "col:1,2,3;rma:7", "size", "3" },
    { "col:1,2,3", "do:rma:", "false" },
    { "col:1,2,3;rma:", "str", "[1, 2, 3]" },
    { "col:1,2,3;rma:", "size", "3" },
    { "col:1,2,3", "do:rma:1,2,3", "true" },
    { "col:1,2,3;rma:1,2,3", "str", "[]" },
    { "col:1,2,3;rma:1,2,3", "size", "0" },
    { "col:1,2,3", "do:rma:~", "false" },
    { "col:1,2,3;rma:~", "str", "[1, 2, 3]" },
    { "col:1,2,3;rma:~", "size", "3" },
    { "col:1,2,3", "do:trim", "~" },
    { "col:1,2,3;trim", "str", "[1, 2, 3]" },
    { "col:1,2,3;trim", "size", "3" },
    { "col:1,2,3", "do:ec:0", "~" },
    { "col:1,2,3;ec:0", "str", "[1, 2, 3]" },
    { "col:1,2,3;ec:0", "size", "3" },
    { "col:1,2,3", "do:ec:10", "~" },
    { "col:1,2,3;ec:10", "str", "[1, 2, 3]" },
    { "col:1,2,3;ec:10", "size", "3" },
    { "col:1,2,3", "do:ec:-5", "~" },
    { "col:1,2,3;ec:-5", "str", "[1, 2, 3]" },
    { "col:1,2,3;ec:-5", "size", "3" },
    { "col:1,2,3", "do:ec:1", "~" },
    { "col:1,2,3;ec:1", "str", "[1, 2, 3]" },
    { "col:1,2,3;ec:1", "size", "3" },
    { "col:1,2,3,4,5", "do:a:7", "true" },
    { "col:1,2,3,4,5;a:7", "str", "[1, 2, 3, 4, 5, 7]" },
    { "col:1,2,3,4,5;a:7", "size", "6" },
    { "col:1,2,3,4,5", "do:a:~", "true" },
    { "col:1,2,3,4,5;a:~", "str", "[1, 2, 3, 4, 5, null]" },
    { "col:1,2,3,4,5;a:~", "size", "6" },
    { "col:1,2,3,4,5", "do:ai:0,7", "~" },
    { "col:1,2,3,4,5;ai:0,7", "str", "[7, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;ai:0,7", "size", "6" },
    { "col:1,2,3,4,5", "do:ai:1,7", "~" },
    { "col:1,2,3,4,5;ai:1,7", "str", "[1, 7, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;ai:1,7", "size", "6" },
    { "col:1,2,3,4,5", "do:ai:2,7", "~" },
    { "col:1,2,3,4,5;ai:2,7", "str", "[1, 2, 7, 3, 4, 5]" },
    { "col:1,2,3,4,5;ai:2,7", "size", "6" },
    { "col:1,2,3,4,5", "do:ai:3,7", "~" },
    { "col:1,2,3,4,5;ai:3,7", "str", "[1, 2, 3, 7, 4, 5]" },
    { "col:1,2,3,4,5;ai:3,7", "size", "6" },
    { "col:1,2,3,4,5", "do:ai:4,7", "~" },
    { "col:1,2,3,4,5;ai:4,7", "str", "[1, 2, 3, 4, 7, 5]" },
    { "col:1,2,3,4,5;ai:4,7", "size", "6" },
    { "col:1,2,3,4,5", "do:ai:5,7", "~" },
    { "col:1,2,3,4,5;ai:5,7", "str", "[1, 2, 3, 4, 5, 7]" },
    { "col:1,2,3,4,5;ai:5,7", "size", "6" },
    { "col:1,2,3,4,5", "do:ai:6,7", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;ai:6,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;ai:6,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5", "do:ai:-1,7", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;ai:-1,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;ai:-1,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5", "do:s:0,7", "1" },
    { "col:1,2,3,4,5;s:0,7", "str", "[7, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;s:0,7", "size", "5" },
    { "col:1,2,3,4,5", "do:s:1,7", "2" },
    { "col:1,2,3,4,5;s:1,7", "str", "[1, 7, 3, 4, 5]" },
    { "col:1,2,3,4,5;s:1,7", "size", "5" },
    { "col:1,2,3,4,5", "do:s:2,7", "3" },
    { "col:1,2,3,4,5;s:2,7", "str", "[1, 2, 7, 4, 5]" },
    { "col:1,2,3,4,5;s:2,7", "size", "5" },
    { "col:1,2,3,4,5", "do:s:3,7", "4" },
    { "col:1,2,3,4,5;s:3,7", "str", "[1, 2, 3, 7, 5]" },
    { "col:1,2,3,4,5;s:3,7", "size", "5" },
    { "col:1,2,3,4,5", "do:s:4,7", "5" },
    { "col:1,2,3,4,5;s:4,7", "str", "[1, 2, 3, 4, 7]" },
    { "col:1,2,3,4,5;s:4,7", "size", "5" },
    { "col:1,2,3,4,5", "do:s:5,7", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;s:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;s:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5", "do:s:-1,7", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3,4,5;s:-1,7", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3,4,5;s:-1,7", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3,4,5", "do:rmi:0", "1" },
    { "col:1,2,3,4,5;rmi:0", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;rmi:0", "size", "4" },
    { "col:1,2,3,4,5", "do:rmi:1", "2" },
    { "col:1,2,3,4,5;rmi:1", "str", "[1, 3, 4, 5]" },
    { "col:1,2,3,4,5;rmi:1", "size", "4" },
    { "col:1,2,3,4,5", "do:rmi:2", "3" },
    { "col:1,2,3,4,5;rmi:2", "str", "[1, 2, 4, 5]" },
    { "col:1,2,3,4,5;rmi:2", "size", "4" },
    { "col:1,2,3,4,5", "do:rmi:3", "4" },
    { "col:1,2,3,4,5;rmi:3", "str", "[1, 2, 3, 5]" },
    { "col:1,2,3,4,5;rmi:3", "size", "4" },
    { "col:1,2,3,4,5", "do:rmi:4", "5" },
    { "col:1,2,3,4,5;rmi:4", "str", "[1, 2, 3, 4]" },
    { "col:1,2,3,4,5;rmi:4", "size", "4" },
    { "col:1,2,3,4,5", "do:rmi:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3,4,5;rmi:-1", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3,4,5;rmi:-1", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3,4,5", "do:rmo:1", "true" },
    { "col:1,2,3,4,5;rmo:1", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;rmo:1", "size", "4" },
    { "col:1,2,3,4,5", "do:rmo:2", "true" },
    { "col:1,2,3,4,5;rmo:2", "str", "[1, 3, 4, 5]" },
    { "col:1,2,3,4,5;rmo:2", "size", "4" },
    { "col:1,2,3,4,5", "do:rmo:7", "false" },
    { "col:1,2,3,4,5;rmo:7", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;rmo:7", "size", "5" },
    { "col:1,2,3,4,5", "do:rmo:~", "false" },
    { "col:1,2,3,4,5;rmo:~", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;rmo:~", "size", "5" },
    { "col:1,2,3,4,5", "do:cl", "~" },
    { "col:1,2,3,4,5;cl", "str", "[]" },
    { "col:1,2,3,4,5;cl", "size", "0" },
    { "col:1,2,3,4,5", "do:aa:7,8", "true" },
    { "col:1,2,3,4,5;aa:7,8", "str", "[1, 2, 3, 4, 5, 7, 8]" },
    { "col:1,2,3,4,5;aa:7,8", "size", "7" },
    { "col:1,2,3,4,5", "do:aa:", "false" },
    { "col:1,2,3,4,5;aa:", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;aa:", "size", "5" },
    { "col:1,2,3,4,5", "do:aa:1,2", "true" },
    { "col:1,2,3,4,5;aa:1,2", "str", "[1, 2, 3, 4, 5, 1, 2]" },
    { "col:1,2,3,4,5;aa:1,2", "size", "7" },
    { "col:1,2,3,4,5", "do:aa:7,~", "true" },
    { "col:1,2,3,4,5;aa:7,~", "str", "[1, 2, 3, 4, 5, 7, null]" },
    { "col:1,2,3,4,5;aa:7,~", "size", "7" },
    { "col:1,2,3,4,5", "do:aai:0,7,8", "true" },
    { "col:1,2,3,4,5;aai:0,7,8", "str", "[7, 8, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;aai:0,7,8", "size", "7" },
    { "col:1,2,3,4,5", "do:aai:1,7,8", "true" },
    { "col:1,2,3,4,5;aai:1,7,8", "str", "[1, 7, 8, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;aai:1,7,8", "size", "7" },
    { "col:1,2,3,4,5", "do:aai:2,7,8", "true" },
    { "col:1,2,3,4,5;aai:2,7,8", "str", "[1, 2, 7, 8, 3, 4, 5]" },
    { "col:1,2,3,4,5;aai:2,7,8", "size", "7" },
    { "col:1,2,3,4,5", "do:aai:3,7,8", "true" },
    { "col:1,2,3,4,5;aai:3,7,8", "str", "[1, 2, 3, 7, 8, 4, 5]" },
    { "col:1,2,3,4,5;aai:3,7,8", "size", "7" },
    { "col:1,2,3,4,5", "do:aai:4,7,8", "true" },
    { "col:1,2,3,4,5;aai:4,7,8", "str", "[1, 2, 3, 4, 7, 8, 5]" },
    { "col:1,2,3,4,5;aai:4,7,8", "size", "7" },
    { "col:1,2,3,4,5", "do:aai:5,7,8", "true" },
    { "col:1,2,3,4,5;aai:5,7,8", "str", "[1, 2, 3, 4, 5, 7, 8]" },
    { "col:1,2,3,4,5;aai:5,7,8", "size", "7" },
    { "col:1,2,3,4,5", "do:aai:-1,7,8", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;aai:-1,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;aai:-1,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5", "do:aai:0,", "false" },
    { "col:1,2,3,4,5;aai:0,", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;aai:0,", "size", "5" },
    { "col:1,2,3,4,5", "do:rt:1,2", "true" },
    { "col:1,2,3,4,5;rt:1,2", "str", "[1, 2]" },
    { "col:1,2,3,4,5;rt:1,2", "size", "2" },
    { "col:1,2,3,4,5", "do:rt:7", "true" },
    { "col:1,2,3,4,5;rt:7", "str", "[]" },
    { "col:1,2,3,4,5;rt:7", "size", "0" },
    { "col:1,2,3,4,5", "do:rt:", "true" },
    { "col:1,2,3,4,5;rt:", "str", "[]" },
    { "col:1,2,3,4,5;rt:", "size", "0" },
    { "col:1,2,3,4,5", "do:rt:1,7", "true" },
    { "col:1,2,3,4,5;rt:1,7", "str", "[1]" },
    { "col:1,2,3,4,5;rt:1,7", "size", "1" },
    { "col:1,2,3,4,5", "do:rt:~", "true" },
    { "col:1,2,3,4,5;rt:~", "str", "[]" },
    { "col:1,2,3,4,5;rt:~", "size", "0" },
    { "col:1,2,3,4,5", "do:rma:1", "true" },
    { "col:1,2,3,4,5;rma:1", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;rma:1", "size", "4" },
    { "col:1,2,3,4,5", "do:rma:7", "false" },
    { "col:1,2,3,4,5;rma:7", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;rma:7", "size", "5" },
    { "col:1,2,3,4,5", "do:rma:", "false" },
    { "col:1,2,3,4,5;rma:", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;rma:", "size", "5" },
    { "col:1,2,3,4,5", "do:rma:1,2,3", "true" },
    { "col:1,2,3,4,5;rma:1,2,3", "str", "[4, 5]" },
    { "col:1,2,3,4,5;rma:1,2,3", "size", "2" },
    { "col:1,2,3,4,5", "do:rma:~", "false" },
    { "col:1,2,3,4,5;rma:~", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;rma:~", "size", "5" },
    { "col:1,2,3,4,5", "do:trim", "~" },
    { "col:1,2,3,4,5;trim", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;trim", "size", "5" },
    { "col:1,2,3,4,5", "do:ec:0", "~" },
    { "col:1,2,3,4,5;ec:0", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;ec:0", "size", "5" },
    { "col:1,2,3,4,5", "do:ec:10", "~" },
    { "col:1,2,3,4,5;ec:10", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;ec:10", "size", "5" },
    { "col:1,2,3,4,5", "do:ec:-5", "~" },
    { "col:1,2,3,4,5;ec:-5", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;ec:-5", "size", "5" },
    { "col:1,2,3,4,5", "do:ec:1", "~" },
    { "col:1,2,3,4,5;ec:1", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;ec:1", "size", "5" },
    { "col:2,2,1", "do:a:7", "true" },
    { "col:2,2,1;a:7", "str", "[2, 2, 1, 7]" },
    { "col:2,2,1;a:7", "size", "4" },
    { "col:2,2,1", "do:a:~", "true" },
    { "col:2,2,1;a:~", "str", "[2, 2, 1, null]" },
    { "col:2,2,1;a:~", "size", "4" },
    { "col:2,2,1", "do:ai:0,7", "~" },
    { "col:2,2,1;ai:0,7", "str", "[7, 2, 2, 1]" },
    { "col:2,2,1;ai:0,7", "size", "4" },
    { "col:2,2,1", "do:ai:1,7", "~" },
    { "col:2,2,1;ai:1,7", "str", "[2, 7, 2, 1]" },
    { "col:2,2,1;ai:1,7", "size", "4" },
    { "col:2,2,1", "do:ai:2,7", "~" },
    { "col:2,2,1;ai:2,7", "str", "[2, 2, 7, 1]" },
    { "col:2,2,1;ai:2,7", "size", "4" },
    { "col:2,2,1", "do:ai:3,7", "~" },
    { "col:2,2,1;ai:3,7", "str", "[2, 2, 1, 7]" },
    { "col:2,2,1;ai:3,7", "size", "4" },
    { "col:2,2,1", "do:ai:4,7", "!IndexOutOfBoundsException" },
    { "col:2,2,1;ai:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;ai:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:ai:5,7", "!IndexOutOfBoundsException" },
    { "col:2,2,1;ai:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;ai:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:ai:6,7", "!IndexOutOfBoundsException" },
    { "col:2,2,1;ai:6,7", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;ai:6,7", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:ai:-1,7", "!IndexOutOfBoundsException" },
    { "col:2,2,1;ai:-1,7", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;ai:-1,7", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:s:0,7", "2" },
    { "col:2,2,1;s:0,7", "str", "[7, 2, 1]" },
    { "col:2,2,1;s:0,7", "size", "3" },
    { "col:2,2,1", "do:s:1,7", "2" },
    { "col:2,2,1;s:1,7", "str", "[2, 7, 1]" },
    { "col:2,2,1;s:1,7", "size", "3" },
    { "col:2,2,1", "do:s:2,7", "1" },
    { "col:2,2,1;s:2,7", "str", "[2, 2, 7]" },
    { "col:2,2,1;s:2,7", "size", "3" },
    { "col:2,2,1", "do:s:3,7", "!IndexOutOfBoundsException" },
    { "col:2,2,1;s:3,7", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;s:3,7", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:s:4,7", "!IndexOutOfBoundsException" },
    { "col:2,2,1;s:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;s:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:s:5,7", "!IndexOutOfBoundsException" },
    { "col:2,2,1;s:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;s:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:s:-1,7", "!ArrayIndexOutOfBoundsException" },
    { "col:2,2,1;s:-1,7", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:2,2,1;s:-1,7", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:2,2,1", "do:rmi:0", "2" },
    { "col:2,2,1;rmi:0", "str", "[2, 1]" },
    { "col:2,2,1;rmi:0", "size", "2" },
    { "col:2,2,1", "do:rmi:1", "2" },
    { "col:2,2,1;rmi:1", "str", "[2, 1]" },
    { "col:2,2,1;rmi:1", "size", "2" },
    { "col:2,2,1", "do:rmi:2", "1" },
    { "col:2,2,1;rmi:2", "str", "[2, 2]" },
    { "col:2,2,1;rmi:2", "size", "2" },
    { "col:2,2,1", "do:rmi:3", "!IndexOutOfBoundsException" },
    { "col:2,2,1;rmi:3", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;rmi:3", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:rmi:4", "!IndexOutOfBoundsException" },
    { "col:2,2,1;rmi:4", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;rmi:4", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:rmi:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:2,2,1;rmi:-1", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:2,2,1;rmi:-1", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:2,2,1", "do:rmo:1", "true" },
    { "col:2,2,1;rmo:1", "str", "[2, 2]" },
    { "col:2,2,1;rmo:1", "size", "2" },
    { "col:2,2,1", "do:rmo:2", "true" },
    { "col:2,2,1;rmo:2", "str", "[2, 1]" },
    { "col:2,2,1;rmo:2", "size", "2" },
    { "col:2,2,1", "do:rmo:7", "false" },
    { "col:2,2,1;rmo:7", "str", "[2, 2, 1]" },
    { "col:2,2,1;rmo:7", "size", "3" },
    { "col:2,2,1", "do:rmo:~", "false" },
    { "col:2,2,1;rmo:~", "str", "[2, 2, 1]" },
    { "col:2,2,1;rmo:~", "size", "3" },
    { "col:2,2,1", "do:cl", "~" },
    { "col:2,2,1;cl", "str", "[]" },
    { "col:2,2,1;cl", "size", "0" },
    { "col:2,2,1", "do:aa:7,8", "true" },
    { "col:2,2,1;aa:7,8", "str", "[2, 2, 1, 7, 8]" },
    { "col:2,2,1;aa:7,8", "size", "5" },
    { "col:2,2,1", "do:aa:", "false" },
    { "col:2,2,1;aa:", "str", "[2, 2, 1]" },
    { "col:2,2,1;aa:", "size", "3" },
    { "col:2,2,1", "do:aa:1,2", "true" },
    { "col:2,2,1;aa:1,2", "str", "[2, 2, 1, 1, 2]" },
    { "col:2,2,1;aa:1,2", "size", "5" },
    { "col:2,2,1", "do:aa:7,~", "true" },
    { "col:2,2,1;aa:7,~", "str", "[2, 2, 1, 7, null]" },
    { "col:2,2,1;aa:7,~", "size", "5" },
    { "col:2,2,1", "do:aai:0,7,8", "true" },
    { "col:2,2,1;aai:0,7,8", "str", "[7, 8, 2, 2, 1]" },
    { "col:2,2,1;aai:0,7,8", "size", "5" },
    { "col:2,2,1", "do:aai:1,7,8", "true" },
    { "col:2,2,1;aai:1,7,8", "str", "[2, 7, 8, 2, 1]" },
    { "col:2,2,1;aai:1,7,8", "size", "5" },
    { "col:2,2,1", "do:aai:2,7,8", "true" },
    { "col:2,2,1;aai:2,7,8", "str", "[2, 2, 7, 8, 1]" },
    { "col:2,2,1;aai:2,7,8", "size", "5" },
    { "col:2,2,1", "do:aai:3,7,8", "true" },
    { "col:2,2,1;aai:3,7,8", "str", "[2, 2, 1, 7, 8]" },
    { "col:2,2,1;aai:3,7,8", "size", "5" },
    { "col:2,2,1", "do:aai:4,7,8", "!IndexOutOfBoundsException" },
    { "col:2,2,1;aai:4,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;aai:4,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:aai:5,7,8", "!IndexOutOfBoundsException" },
    { "col:2,2,1;aai:5,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;aai:5,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:aai:-1,7,8", "!IndexOutOfBoundsException" },
    { "col:2,2,1;aai:-1,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:2,2,1;aai:-1,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "do:aai:0,", "false" },
    { "col:2,2,1;aai:0,", "str", "[2, 2, 1]" },
    { "col:2,2,1;aai:0,", "size", "3" },
    { "col:2,2,1", "do:rt:1,2", "false" },
    { "col:2,2,1;rt:1,2", "str", "[2, 2, 1]" },
    { "col:2,2,1;rt:1,2", "size", "3" },
    { "col:2,2,1", "do:rt:7", "true" },
    { "col:2,2,1;rt:7", "str", "[]" },
    { "col:2,2,1;rt:7", "size", "0" },
    { "col:2,2,1", "do:rt:", "true" },
    { "col:2,2,1;rt:", "str", "[]" },
    { "col:2,2,1;rt:", "size", "0" },
    { "col:2,2,1", "do:rt:1,7", "true" },
    { "col:2,2,1;rt:1,7", "str", "[1]" },
    { "col:2,2,1;rt:1,7", "size", "1" },
    { "col:2,2,1", "do:rt:~", "true" },
    { "col:2,2,1;rt:~", "str", "[]" },
    { "col:2,2,1;rt:~", "size", "0" },
    { "col:2,2,1", "do:rma:1", "true" },
    { "col:2,2,1;rma:1", "str", "[2, 2]" },
    { "col:2,2,1;rma:1", "size", "2" },
    { "col:2,2,1", "do:rma:7", "false" },
    { "col:2,2,1;rma:7", "str", "[2, 2, 1]" },
    { "col:2,2,1;rma:7", "size", "3" },
    { "col:2,2,1", "do:rma:", "false" },
    { "col:2,2,1;rma:", "str", "[2, 2, 1]" },
    { "col:2,2,1;rma:", "size", "3" },
    { "col:2,2,1", "do:rma:1,2,3", "true" },
    { "col:2,2,1;rma:1,2,3", "str", "[]" },
    { "col:2,2,1;rma:1,2,3", "size", "0" },
    { "col:2,2,1", "do:rma:~", "false" },
    { "col:2,2,1;rma:~", "str", "[2, 2, 1]" },
    { "col:2,2,1;rma:~", "size", "3" },
    { "col:2,2,1", "do:trim", "~" },
    { "col:2,2,1;trim", "str", "[2, 2, 1]" },
    { "col:2,2,1;trim", "size", "3" },
    { "col:2,2,1", "do:ec:0", "~" },
    { "col:2,2,1;ec:0", "str", "[2, 2, 1]" },
    { "col:2,2,1;ec:0", "size", "3" },
    { "col:2,2,1", "do:ec:10", "~" },
    { "col:2,2,1;ec:10", "str", "[2, 2, 1]" },
    { "col:2,2,1;ec:10", "size", "3" },
    { "col:2,2,1", "do:ec:-5", "~" },
    { "col:2,2,1;ec:-5", "str", "[2, 2, 1]" },
    { "col:2,2,1;ec:-5", "size", "3" },
    { "col:2,2,1", "do:ec:1", "~" },
    { "col:2,2,1;ec:1", "str", "[2, 2, 1]" },
    { "col:2,2,1;ec:1", "size", "3" },
    { "col:1,~,3", "do:a:7", "true" },
    { "col:1,~,3;a:7", "str", "[1, null, 3, 7]" },
    { "col:1,~,3;a:7", "size", "4" },
    { "col:1,~,3", "do:a:~", "true" },
    { "col:1,~,3;a:~", "str", "[1, null, 3, null]" },
    { "col:1,~,3;a:~", "size", "4" },
    { "col:1,~,3", "do:ai:0,7", "~" },
    { "col:1,~,3;ai:0,7", "str", "[7, 1, null, 3]" },
    { "col:1,~,3;ai:0,7", "size", "4" },
    { "col:1,~,3", "do:ai:1,7", "~" },
    { "col:1,~,3;ai:1,7", "str", "[1, 7, null, 3]" },
    { "col:1,~,3;ai:1,7", "size", "4" },
    { "col:1,~,3", "do:ai:2,7", "~" },
    { "col:1,~,3;ai:2,7", "str", "[1, null, 7, 3]" },
    { "col:1,~,3;ai:2,7", "size", "4" },
    { "col:1,~,3", "do:ai:3,7", "~" },
    { "col:1,~,3;ai:3,7", "str", "[1, null, 3, 7]" },
    { "col:1,~,3;ai:3,7", "size", "4" },
    { "col:1,~,3", "do:ai:4,7", "!IndexOutOfBoundsException" },
    { "col:1,~,3;ai:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;ai:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:ai:5,7", "!IndexOutOfBoundsException" },
    { "col:1,~,3;ai:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;ai:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:ai:6,7", "!IndexOutOfBoundsException" },
    { "col:1,~,3;ai:6,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;ai:6,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:ai:-1,7", "!IndexOutOfBoundsException" },
    { "col:1,~,3;ai:-1,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;ai:-1,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:s:0,7", "1" },
    { "col:1,~,3;s:0,7", "str", "[7, null, 3]" },
    { "col:1,~,3;s:0,7", "size", "3" },
    { "col:1,~,3", "do:s:1,7", "~" },
    { "col:1,~,3;s:1,7", "str", "[1, 7, 3]" },
    { "col:1,~,3;s:1,7", "size", "3" },
    { "col:1,~,3", "do:s:2,7", "3" },
    { "col:1,~,3;s:2,7", "str", "[1, null, 7]" },
    { "col:1,~,3;s:2,7", "size", "3" },
    { "col:1,~,3", "do:s:3,7", "!IndexOutOfBoundsException" },
    { "col:1,~,3;s:3,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;s:3,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:s:4,7", "!IndexOutOfBoundsException" },
    { "col:1,~,3;s:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;s:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:s:5,7", "!IndexOutOfBoundsException" },
    { "col:1,~,3;s:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;s:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:s:-1,7", "!ArrayIndexOutOfBoundsException" },
    { "col:1,~,3;s:-1,7", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:1,~,3;s:-1,7", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:1,~,3", "do:rmi:0", "1" },
    { "col:1,~,3;rmi:0", "str", "[null, 3]" },
    { "col:1,~,3;rmi:0", "size", "2" },
    { "col:1,~,3", "do:rmi:1", "~" },
    { "col:1,~,3;rmi:1", "str", "[1, 3]" },
    { "col:1,~,3;rmi:1", "size", "2" },
    { "col:1,~,3", "do:rmi:2", "3" },
    { "col:1,~,3;rmi:2", "str", "[1, null]" },
    { "col:1,~,3;rmi:2", "size", "2" },
    { "col:1,~,3", "do:rmi:3", "!IndexOutOfBoundsException" },
    { "col:1,~,3;rmi:3", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;rmi:3", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:rmi:4", "!IndexOutOfBoundsException" },
    { "col:1,~,3;rmi:4", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;rmi:4", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:rmi:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:1,~,3;rmi:-1", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:1,~,3;rmi:-1", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:1,~,3", "do:rmo:1", "true" },
    { "col:1,~,3;rmo:1", "str", "[null, 3]" },
    { "col:1,~,3;rmo:1", "size", "2" },
    { "col:1,~,3", "do:rmo:2", "false" },
    { "col:1,~,3;rmo:2", "str", "[1, null, 3]" },
    { "col:1,~,3;rmo:2", "size", "3" },
    { "col:1,~,3", "do:rmo:7", "false" },
    { "col:1,~,3;rmo:7", "str", "[1, null, 3]" },
    { "col:1,~,3;rmo:7", "size", "3" },
    { "col:1,~,3", "do:rmo:~", "true" },
    { "col:1,~,3;rmo:~", "str", "[1, 3]" },
    { "col:1,~,3;rmo:~", "size", "2" },
    { "col:1,~,3", "do:cl", "~" },
    { "col:1,~,3;cl", "str", "[]" },
    { "col:1,~,3;cl", "size", "0" },
    { "col:1,~,3", "do:aa:7,8", "true" },
    { "col:1,~,3;aa:7,8", "str", "[1, null, 3, 7, 8]" },
    { "col:1,~,3;aa:7,8", "size", "5" },
    { "col:1,~,3", "do:aa:", "false" },
    { "col:1,~,3;aa:", "str", "[1, null, 3]" },
    { "col:1,~,3;aa:", "size", "3" },
    { "col:1,~,3", "do:aa:1,2", "true" },
    { "col:1,~,3;aa:1,2", "str", "[1, null, 3, 1, 2]" },
    { "col:1,~,3;aa:1,2", "size", "5" },
    { "col:1,~,3", "do:aa:7,~", "true" },
    { "col:1,~,3;aa:7,~", "str", "[1, null, 3, 7, null]" },
    { "col:1,~,3;aa:7,~", "size", "5" },
    { "col:1,~,3", "do:aai:0,7,8", "true" },
    { "col:1,~,3;aai:0,7,8", "str", "[7, 8, 1, null, 3]" },
    { "col:1,~,3;aai:0,7,8", "size", "5" },
    { "col:1,~,3", "do:aai:1,7,8", "true" },
    { "col:1,~,3;aai:1,7,8", "str", "[1, 7, 8, null, 3]" },
    { "col:1,~,3;aai:1,7,8", "size", "5" },
    { "col:1,~,3", "do:aai:2,7,8", "true" },
    { "col:1,~,3;aai:2,7,8", "str", "[1, null, 7, 8, 3]" },
    { "col:1,~,3;aai:2,7,8", "size", "5" },
    { "col:1,~,3", "do:aai:3,7,8", "true" },
    { "col:1,~,3;aai:3,7,8", "str", "[1, null, 3, 7, 8]" },
    { "col:1,~,3;aai:3,7,8", "size", "5" },
    { "col:1,~,3", "do:aai:4,7,8", "!IndexOutOfBoundsException" },
    { "col:1,~,3;aai:4,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;aai:4,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:aai:5,7,8", "!IndexOutOfBoundsException" },
    { "col:1,~,3;aai:5,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;aai:5,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:aai:-1,7,8", "!IndexOutOfBoundsException" },
    { "col:1,~,3;aai:-1,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;aai:-1,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "do:aai:0,", "false" },
    { "col:1,~,3;aai:0,", "str", "[1, null, 3]" },
    { "col:1,~,3;aai:0,", "size", "3" },
    { "col:1,~,3", "do:rt:1,2", "true" },
    { "col:1,~,3;rt:1,2", "str", "[1]" },
    { "col:1,~,3;rt:1,2", "size", "1" },
    { "col:1,~,3", "do:rt:7", "true" },
    { "col:1,~,3;rt:7", "str", "[]" },
    { "col:1,~,3;rt:7", "size", "0" },
    { "col:1,~,3", "do:rt:", "true" },
    { "col:1,~,3;rt:", "str", "[]" },
    { "col:1,~,3;rt:", "size", "0" },
    { "col:1,~,3", "do:rt:1,7", "true" },
    { "col:1,~,3;rt:1,7", "str", "[1]" },
    { "col:1,~,3;rt:1,7", "size", "1" },
    { "col:1,~,3", "do:rt:~", "true" },
    { "col:1,~,3;rt:~", "str", "[null]" },
    { "col:1,~,3;rt:~", "size", "1" },
    { "col:1,~,3", "do:rma:1", "true" },
    { "col:1,~,3;rma:1", "str", "[null, 3]" },
    { "col:1,~,3;rma:1", "size", "2" },
    { "col:1,~,3", "do:rma:7", "false" },
    { "col:1,~,3;rma:7", "str", "[1, null, 3]" },
    { "col:1,~,3;rma:7", "size", "3" },
    { "col:1,~,3", "do:rma:", "false" },
    { "col:1,~,3;rma:", "str", "[1, null, 3]" },
    { "col:1,~,3;rma:", "size", "3" },
    { "col:1,~,3", "do:rma:1,2,3", "true" },
    { "col:1,~,3;rma:1,2,3", "str", "[null]" },
    { "col:1,~,3;rma:1,2,3", "size", "1" },
    { "col:1,~,3", "do:rma:~", "true" },
    { "col:1,~,3;rma:~", "str", "[1, 3]" },
    { "col:1,~,3;rma:~", "size", "2" },
    { "col:1,~,3", "do:trim", "~" },
    { "col:1,~,3;trim", "str", "[1, null, 3]" },
    { "col:1,~,3;trim", "size", "3" },
    { "col:1,~,3", "do:ec:0", "~" },
    { "col:1,~,3;ec:0", "str", "[1, null, 3]" },
    { "col:1,~,3;ec:0", "size", "3" },
    { "col:1,~,3", "do:ec:10", "~" },
    { "col:1,~,3;ec:10", "str", "[1, null, 3]" },
    { "col:1,~,3;ec:10", "size", "3" },
    { "col:1,~,3", "do:ec:-5", "~" },
    { "col:1,~,3;ec:-5", "str", "[1, null, 3]" },
    { "col:1,~,3;ec:-5", "size", "3" },
    { "col:1,~,3", "do:ec:1", "~" },
    { "col:1,~,3;ec:1", "str", "[1, null, 3]" },
    { "col:1,~,3;ec:1", "size", "3" },
    { "col:~", "do:a:7", "true" },
    { "col:~;a:7", "str", "[null, 7]" },
    { "col:~;a:7", "size", "2" },
    { "col:~", "do:a:~", "true" },
    { "col:~;a:~", "str", "[null, null]" },
    { "col:~;a:~", "size", "2" },
    { "col:~", "do:ai:0,7", "~" },
    { "col:~;ai:0,7", "str", "[7, null]" },
    { "col:~;ai:0,7", "size", "2" },
    { "col:~", "do:ai:1,7", "~" },
    { "col:~;ai:1,7", "str", "[null, 7]" },
    { "col:~;ai:1,7", "size", "2" },
    { "col:~", "do:ai:2,7", "!IndexOutOfBoundsException" },
    { "col:~;ai:2,7", "str", "!IndexOutOfBoundsException" },
    { "col:~;ai:2,7", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:ai:3,7", "!IndexOutOfBoundsException" },
    { "col:~;ai:3,7", "str", "!IndexOutOfBoundsException" },
    { "col:~;ai:3,7", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:ai:4,7", "!IndexOutOfBoundsException" },
    { "col:~;ai:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:~;ai:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:ai:5,7", "!IndexOutOfBoundsException" },
    { "col:~;ai:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:~;ai:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:ai:6,7", "!IndexOutOfBoundsException" },
    { "col:~;ai:6,7", "str", "!IndexOutOfBoundsException" },
    { "col:~;ai:6,7", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:ai:-1,7", "!IndexOutOfBoundsException" },
    { "col:~;ai:-1,7", "str", "!IndexOutOfBoundsException" },
    { "col:~;ai:-1,7", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:s:0,7", "~" },
    { "col:~;s:0,7", "str", "[7]" },
    { "col:~;s:0,7", "size", "1" },
    { "col:~", "do:s:1,7", "!IndexOutOfBoundsException" },
    { "col:~;s:1,7", "str", "!IndexOutOfBoundsException" },
    { "col:~;s:1,7", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:s:2,7", "!IndexOutOfBoundsException" },
    { "col:~;s:2,7", "str", "!IndexOutOfBoundsException" },
    { "col:~;s:2,7", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:s:3,7", "!IndexOutOfBoundsException" },
    { "col:~;s:3,7", "str", "!IndexOutOfBoundsException" },
    { "col:~;s:3,7", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:s:4,7", "!IndexOutOfBoundsException" },
    { "col:~;s:4,7", "str", "!IndexOutOfBoundsException" },
    { "col:~;s:4,7", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:s:5,7", "!IndexOutOfBoundsException" },
    { "col:~;s:5,7", "str", "!IndexOutOfBoundsException" },
    { "col:~;s:5,7", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:s:-1,7", "!ArrayIndexOutOfBoundsException" },
    { "col:~;s:-1,7", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:~;s:-1,7", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:~", "do:rmi:0", "~" },
    { "col:~;rmi:0", "str", "[]" },
    { "col:~;rmi:0", "size", "0" },
    { "col:~", "do:rmi:1", "!IndexOutOfBoundsException" },
    { "col:~;rmi:1", "str", "!IndexOutOfBoundsException" },
    { "col:~;rmi:1", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:rmi:2", "!IndexOutOfBoundsException" },
    { "col:~;rmi:2", "str", "!IndexOutOfBoundsException" },
    { "col:~;rmi:2", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:rmi:3", "!IndexOutOfBoundsException" },
    { "col:~;rmi:3", "str", "!IndexOutOfBoundsException" },
    { "col:~;rmi:3", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:rmi:4", "!IndexOutOfBoundsException" },
    { "col:~;rmi:4", "str", "!IndexOutOfBoundsException" },
    { "col:~;rmi:4", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:rmi:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:~;rmi:-1", "str", "!ArrayIndexOutOfBoundsException" },
    { "col:~;rmi:-1", "size", "!ArrayIndexOutOfBoundsException" },
    { "col:~", "do:rmo:1", "false" },
    { "col:~;rmo:1", "str", "[null]" },
    { "col:~;rmo:1", "size", "1" },
    { "col:~", "do:rmo:2", "false" },
    { "col:~;rmo:2", "str", "[null]" },
    { "col:~;rmo:2", "size", "1" },
    { "col:~", "do:rmo:7", "false" },
    { "col:~;rmo:7", "str", "[null]" },
    { "col:~;rmo:7", "size", "1" },
    { "col:~", "do:rmo:~", "true" },
    { "col:~;rmo:~", "str", "[]" },
    { "col:~;rmo:~", "size", "0" },
    { "col:~", "do:cl", "~" },
    { "col:~;cl", "str", "[]" },
    { "col:~;cl", "size", "0" },
    { "col:~", "do:aa:7,8", "true" },
    { "col:~;aa:7,8", "str", "[null, 7, 8]" },
    { "col:~;aa:7,8", "size", "3" },
    { "col:~", "do:aa:", "false" },
    { "col:~;aa:", "str", "[null]" },
    { "col:~;aa:", "size", "1" },
    { "col:~", "do:aa:1,2", "true" },
    { "col:~;aa:1,2", "str", "[null, 1, 2]" },
    { "col:~;aa:1,2", "size", "3" },
    { "col:~", "do:aa:7,~", "true" },
    { "col:~;aa:7,~", "str", "[null, 7, null]" },
    { "col:~;aa:7,~", "size", "3" },
    { "col:~", "do:aai:0,7,8", "true" },
    { "col:~;aai:0,7,8", "str", "[7, 8, null]" },
    { "col:~;aai:0,7,8", "size", "3" },
    { "col:~", "do:aai:1,7,8", "true" },
    { "col:~;aai:1,7,8", "str", "[null, 7, 8]" },
    { "col:~;aai:1,7,8", "size", "3" },
    { "col:~", "do:aai:2,7,8", "!IndexOutOfBoundsException" },
    { "col:~;aai:2,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:~;aai:2,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:aai:3,7,8", "!IndexOutOfBoundsException" },
    { "col:~;aai:3,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:~;aai:3,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:aai:4,7,8", "!IndexOutOfBoundsException" },
    { "col:~;aai:4,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:~;aai:4,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:aai:5,7,8", "!IndexOutOfBoundsException" },
    { "col:~;aai:5,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:~;aai:5,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:aai:-1,7,8", "!IndexOutOfBoundsException" },
    { "col:~;aai:-1,7,8", "str", "!IndexOutOfBoundsException" },
    { "col:~;aai:-1,7,8", "size", "!IndexOutOfBoundsException" },
    { "col:~", "do:aai:0,", "false" },
    { "col:~;aai:0,", "str", "[null]" },
    { "col:~;aai:0,", "size", "1" },
    { "col:~", "do:rt:1,2", "true" },
    { "col:~;rt:1,2", "str", "[]" },
    { "col:~;rt:1,2", "size", "0" },
    { "col:~", "do:rt:7", "true" },
    { "col:~;rt:7", "str", "[]" },
    { "col:~;rt:7", "size", "0" },
    { "col:~", "do:rt:", "true" },
    { "col:~;rt:", "str", "[]" },
    { "col:~;rt:", "size", "0" },
    { "col:~", "do:rt:1,7", "true" },
    { "col:~;rt:1,7", "str", "[]" },
    { "col:~;rt:1,7", "size", "0" },
    { "col:~", "do:rt:~", "false" },
    { "col:~;rt:~", "str", "[null]" },
    { "col:~;rt:~", "size", "1" },
    { "col:~", "do:rma:1", "false" },
    { "col:~;rma:1", "str", "[null]" },
    { "col:~;rma:1", "size", "1" },
    { "col:~", "do:rma:7", "false" },
    { "col:~;rma:7", "str", "[null]" },
    { "col:~;rma:7", "size", "1" },
    { "col:~", "do:rma:", "false" },
    { "col:~;rma:", "str", "[null]" },
    { "col:~;rma:", "size", "1" },
    { "col:~", "do:rma:1,2,3", "false" },
    { "col:~;rma:1,2,3", "str", "[null]" },
    { "col:~;rma:1,2,3", "size", "1" },
    { "col:~", "do:rma:~", "true" },
    { "col:~;rma:~", "str", "[]" },
    { "col:~;rma:~", "size", "0" },
    { "col:~", "do:trim", "~" },
    { "col:~;trim", "str", "[null]" },
    { "col:~;trim", "size", "1" },
    { "col:~", "do:ec:0", "~" },
    { "col:~;ec:0", "str", "[null]" },
    { "col:~;ec:0", "size", "1" },
    { "col:~", "do:ec:10", "~" },
    { "col:~;ec:10", "str", "[null]" },
    { "col:~;ec:10", "size", "1" },
    { "col:~", "do:ec:-5", "~" },
    { "col:~;ec:-5", "str", "[null]" },
    { "col:~;ec:-5", "size", "1" },
    { "col:~", "do:ec:1", "~" },
    { "col:~;ec:1", "str", "[null]" },
    { "col:~;ec:1", "size", "1" },
    { "c;a:1;a:2", "do:a:7", "true" },
    { "c;a:1;a:2;a:7", "str", "[1, 2, 7]" },
    { "c;a:1;a:2;a:7", "size", "3" },
    { "c;a:1;a:2", "do:a:~", "true" },
    { "c;a:1;a:2;a:~", "str", "[1, 2, null]" },
    { "c;a:1;a:2;a:~", "size", "3" },
    { "c;a:1;a:2", "do:ai:0,7", "~" },
    { "c;a:1;a:2;ai:0,7", "str", "[7, 1, 2]" },
    { "c;a:1;a:2;ai:0,7", "size", "3" },
    { "c;a:1;a:2", "do:ai:1,7", "~" },
    { "c;a:1;a:2;ai:1,7", "str", "[1, 7, 2]" },
    { "c;a:1;a:2;ai:1,7", "size", "3" },
    { "c;a:1;a:2", "do:ai:2,7", "~" },
    { "c;a:1;a:2;ai:2,7", "str", "[1, 2, 7]" },
    { "c;a:1;a:2;ai:2,7", "size", "3" },
    { "c;a:1;a:2", "do:ai:3,7", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;ai:3,7", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;ai:3,7", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:ai:4,7", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;ai:4,7", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;ai:4,7", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:ai:5,7", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;ai:5,7", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;ai:5,7", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:ai:6,7", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;ai:6,7", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;ai:6,7", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:ai:-1,7", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;ai:-1,7", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;ai:-1,7", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:s:0,7", "1" },
    { "c;a:1;a:2;s:0,7", "str", "[7, 2]" },
    { "c;a:1;a:2;s:0,7", "size", "2" },
    { "c;a:1;a:2", "do:s:1,7", "2" },
    { "c;a:1;a:2;s:1,7", "str", "[1, 7]" },
    { "c;a:1;a:2;s:1,7", "size", "2" },
    { "c;a:1;a:2", "do:s:2,7", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;s:2,7", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;s:2,7", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:s:3,7", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;s:3,7", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;s:3,7", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:s:4,7", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;s:4,7", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;s:4,7", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:s:5,7", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;s:5,7", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;s:5,7", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:s:-1,7", "!ArrayIndexOutOfBoundsException" },
    { "c;a:1;a:2;s:-1,7", "str", "!ArrayIndexOutOfBoundsException" },
    { "c;a:1;a:2;s:-1,7", "size", "!ArrayIndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:rmi:0", "1" },
    { "c;a:1;a:2;rmi:0", "str", "[2]" },
    { "c;a:1;a:2;rmi:0", "size", "1" },
    { "c;a:1;a:2", "do:rmi:1", "2" },
    { "c;a:1;a:2;rmi:1", "str", "[1]" },
    { "c;a:1;a:2;rmi:1", "size", "1" },
    { "c;a:1;a:2", "do:rmi:2", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;rmi:2", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;rmi:2", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:rmi:3", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;rmi:3", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;rmi:3", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:rmi:4", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;rmi:4", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;rmi:4", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:rmi:-1", "!ArrayIndexOutOfBoundsException" },
    { "c;a:1;a:2;rmi:-1", "str", "!ArrayIndexOutOfBoundsException" },
    { "c;a:1;a:2;rmi:-1", "size", "!ArrayIndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:rmo:1", "true" },
    { "c;a:1;a:2;rmo:1", "str", "[2]" },
    { "c;a:1;a:2;rmo:1", "size", "1" },
    { "c;a:1;a:2", "do:rmo:2", "true" },
    { "c;a:1;a:2;rmo:2", "str", "[1]" },
    { "c;a:1;a:2;rmo:2", "size", "1" },
    { "c;a:1;a:2", "do:rmo:7", "false" },
    { "c;a:1;a:2;rmo:7", "str", "[1, 2]" },
    { "c;a:1;a:2;rmo:7", "size", "2" },
    { "c;a:1;a:2", "do:rmo:~", "false" },
    { "c;a:1;a:2;rmo:~", "str", "[1, 2]" },
    { "c;a:1;a:2;rmo:~", "size", "2" },
    { "c;a:1;a:2", "do:cl", "~" },
    { "c;a:1;a:2;cl", "str", "[]" },
    { "c;a:1;a:2;cl", "size", "0" },
    { "c;a:1;a:2", "do:aa:7,8", "true" },
    { "c;a:1;a:2;aa:7,8", "str", "[1, 2, 7, 8]" },
    { "c;a:1;a:2;aa:7,8", "size", "4" },
    { "c;a:1;a:2", "do:aa:", "false" },
    { "c;a:1;a:2;aa:", "str", "[1, 2]" },
    { "c;a:1;a:2;aa:", "size", "2" },
    { "c;a:1;a:2", "do:aa:1,2", "true" },
    { "c;a:1;a:2;aa:1,2", "str", "[1, 2, 1, 2]" },
    { "c;a:1;a:2;aa:1,2", "size", "4" },
    { "c;a:1;a:2", "do:aa:7,~", "true" },
    { "c;a:1;a:2;aa:7,~", "str", "[1, 2, 7, null]" },
    { "c;a:1;a:2;aa:7,~", "size", "4" },
    { "c;a:1;a:2", "do:aai:0,7,8", "true" },
    { "c;a:1;a:2;aai:0,7,8", "str", "[7, 8, 1, 2]" },
    { "c;a:1;a:2;aai:0,7,8", "size", "4" },
    { "c;a:1;a:2", "do:aai:1,7,8", "true" },
    { "c;a:1;a:2;aai:1,7,8", "str", "[1, 7, 8, 2]" },
    { "c;a:1;a:2;aai:1,7,8", "size", "4" },
    { "c;a:1;a:2", "do:aai:2,7,8", "true" },
    { "c;a:1;a:2;aai:2,7,8", "str", "[1, 2, 7, 8]" },
    { "c;a:1;a:2;aai:2,7,8", "size", "4" },
    { "c;a:1;a:2", "do:aai:3,7,8", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;aai:3,7,8", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;aai:3,7,8", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:aai:4,7,8", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;aai:4,7,8", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;aai:4,7,8", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:aai:5,7,8", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;aai:5,7,8", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;aai:5,7,8", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:aai:-1,7,8", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;aai:-1,7,8", "str", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2;aai:-1,7,8", "size", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "do:aai:0,", "false" },
    { "c;a:1;a:2;aai:0,", "str", "[1, 2]" },
    { "c;a:1;a:2;aai:0,", "size", "2" },
    { "c;a:1;a:2", "do:rt:1,2", "false" },
    { "c;a:1;a:2;rt:1,2", "str", "[1, 2]" },
    { "c;a:1;a:2;rt:1,2", "size", "2" },
    { "c;a:1;a:2", "do:rt:7", "true" },
    { "c;a:1;a:2;rt:7", "str", "[]" },
    { "c;a:1;a:2;rt:7", "size", "0" },
    { "c;a:1;a:2", "do:rt:", "true" },
    { "c;a:1;a:2;rt:", "str", "[]" },
    { "c;a:1;a:2;rt:", "size", "0" },
    { "c;a:1;a:2", "do:rt:1,7", "true" },
    { "c;a:1;a:2;rt:1,7", "str", "[1]" },
    { "c;a:1;a:2;rt:1,7", "size", "1" },
    { "c;a:1;a:2", "do:rt:~", "true" },
    { "c;a:1;a:2;rt:~", "str", "[]" },
    { "c;a:1;a:2;rt:~", "size", "0" },
    { "c;a:1;a:2", "do:rma:1", "true" },
    { "c;a:1;a:2;rma:1", "str", "[2]" },
    { "c;a:1;a:2;rma:1", "size", "1" },
    { "c;a:1;a:2", "do:rma:7", "false" },
    { "c;a:1;a:2;rma:7", "str", "[1, 2]" },
    { "c;a:1;a:2;rma:7", "size", "2" },
    { "c;a:1;a:2", "do:rma:", "false" },
    { "c;a:1;a:2;rma:", "str", "[1, 2]" },
    { "c;a:1;a:2;rma:", "size", "2" },
    { "c;a:1;a:2", "do:rma:1,2,3", "true" },
    { "c;a:1;a:2;rma:1,2,3", "str", "[]" },
    { "c;a:1;a:2;rma:1,2,3", "size", "0" },
    { "c;a:1;a:2", "do:rma:~", "false" },
    { "c;a:1;a:2;rma:~", "str", "[1, 2]" },
    { "c;a:1;a:2;rma:~", "size", "2" },
    { "c;a:1;a:2", "do:trim", "~" },
    { "c;a:1;a:2;trim", "str", "[1, 2]" },
    { "c;a:1;a:2;trim", "size", "2" },
    { "c;a:1;a:2", "do:ec:0", "~" },
    { "c;a:1;a:2;ec:0", "str", "[1, 2]" },
    { "c;a:1;a:2;ec:0", "size", "2" },
    { "c;a:1;a:2", "do:ec:10", "~" },
    { "c;a:1;a:2;ec:10", "str", "[1, 2]" },
    { "c;a:1;a:2;ec:10", "size", "2" },
    { "c;a:1;a:2", "do:ec:-5", "~" },
    { "c;a:1;a:2;ec:-5", "str", "[1, 2]" },
    { "c;a:1;a:2;ec:-5", "size", "2" },
    { "c;a:1;a:2", "do:ec:1", "~" },
    { "c;a:1;a:2;ec:1", "str", "[1, 2]" },
    { "c;a:1;a:2;ec:1", "size", "2" },
    { "cc:0", "do:a:7", "true" },
    { "cc:0;a:7", "str", "[7]" },
    { "cc:0;a:7", "size", "1" },
    { "cc:0", "do:a:~", "true" },
    { "cc:0;a:~", "str", "[null]" },
    { "cc:0;a:~", "size", "1" },
    { "cc:0", "do:ai:0,7", "~" },
    { "cc:0;ai:0,7", "str", "[7]" },
    { "cc:0;ai:0,7", "size", "1" },
    { "cc:0", "do:ai:1,7", "!IndexOutOfBoundsException" },
    { "cc:0;ai:1,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;ai:1,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:ai:2,7", "!IndexOutOfBoundsException" },
    { "cc:0;ai:2,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;ai:2,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:ai:3,7", "!IndexOutOfBoundsException" },
    { "cc:0;ai:3,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;ai:3,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:ai:4,7", "!IndexOutOfBoundsException" },
    { "cc:0;ai:4,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;ai:4,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:ai:5,7", "!IndexOutOfBoundsException" },
    { "cc:0;ai:5,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;ai:5,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:ai:6,7", "!IndexOutOfBoundsException" },
    { "cc:0;ai:6,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;ai:6,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:ai:-1,7", "!IndexOutOfBoundsException" },
    { "cc:0;ai:-1,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;ai:-1,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:s:0,7", "!IndexOutOfBoundsException" },
    { "cc:0;s:0,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;s:0,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:s:1,7", "!IndexOutOfBoundsException" },
    { "cc:0;s:1,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;s:1,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:s:2,7", "!IndexOutOfBoundsException" },
    { "cc:0;s:2,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;s:2,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:s:3,7", "!IndexOutOfBoundsException" },
    { "cc:0;s:3,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;s:3,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:s:4,7", "!IndexOutOfBoundsException" },
    { "cc:0;s:4,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;s:4,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:s:5,7", "!IndexOutOfBoundsException" },
    { "cc:0;s:5,7", "str", "!IndexOutOfBoundsException" },
    { "cc:0;s:5,7", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:s:-1,7", "!ArrayIndexOutOfBoundsException" },
    { "cc:0;s:-1,7", "str", "!ArrayIndexOutOfBoundsException" },
    { "cc:0;s:-1,7", "size", "!ArrayIndexOutOfBoundsException" },
    { "cc:0", "do:rmi:0", "!IndexOutOfBoundsException" },
    { "cc:0;rmi:0", "str", "!IndexOutOfBoundsException" },
    { "cc:0;rmi:0", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:rmi:1", "!IndexOutOfBoundsException" },
    { "cc:0;rmi:1", "str", "!IndexOutOfBoundsException" },
    { "cc:0;rmi:1", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:rmi:2", "!IndexOutOfBoundsException" },
    { "cc:0;rmi:2", "str", "!IndexOutOfBoundsException" },
    { "cc:0;rmi:2", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:rmi:3", "!IndexOutOfBoundsException" },
    { "cc:0;rmi:3", "str", "!IndexOutOfBoundsException" },
    { "cc:0;rmi:3", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:rmi:4", "!IndexOutOfBoundsException" },
    { "cc:0;rmi:4", "str", "!IndexOutOfBoundsException" },
    { "cc:0;rmi:4", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:rmi:-1", "!ArrayIndexOutOfBoundsException" },
    { "cc:0;rmi:-1", "str", "!ArrayIndexOutOfBoundsException" },
    { "cc:0;rmi:-1", "size", "!ArrayIndexOutOfBoundsException" },
    { "cc:0", "do:rmo:1", "false" },
    { "cc:0;rmo:1", "str", "[]" },
    { "cc:0;rmo:1", "size", "0" },
    { "cc:0", "do:rmo:2", "false" },
    { "cc:0;rmo:2", "str", "[]" },
    { "cc:0;rmo:2", "size", "0" },
    { "cc:0", "do:rmo:7", "false" },
    { "cc:0;rmo:7", "str", "[]" },
    { "cc:0;rmo:7", "size", "0" },
    { "cc:0", "do:rmo:~", "false" },
    { "cc:0;rmo:~", "str", "[]" },
    { "cc:0;rmo:~", "size", "0" },
    { "cc:0", "do:cl", "~" },
    { "cc:0;cl", "str", "[]" },
    { "cc:0;cl", "size", "0" },
    { "cc:0", "do:aa:7,8", "true" },
    { "cc:0;aa:7,8", "str", "[7, 8]" },
    { "cc:0;aa:7,8", "size", "2" },
    { "cc:0", "do:aa:", "false" },
    { "cc:0;aa:", "str", "[]" },
    { "cc:0;aa:", "size", "0" },
    { "cc:0", "do:aa:1,2", "true" },
    { "cc:0;aa:1,2", "str", "[1, 2]" },
    { "cc:0;aa:1,2", "size", "2" },
    { "cc:0", "do:aa:7,~", "true" },
    { "cc:0;aa:7,~", "str", "[7, null]" },
    { "cc:0;aa:7,~", "size", "2" },
    { "cc:0", "do:aai:0,7,8", "true" },
    { "cc:0;aai:0,7,8", "str", "[7, 8]" },
    { "cc:0;aai:0,7,8", "size", "2" },
    { "cc:0", "do:aai:1,7,8", "!IndexOutOfBoundsException" },
    { "cc:0;aai:1,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:0;aai:1,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:aai:2,7,8", "!IndexOutOfBoundsException" },
    { "cc:0;aai:2,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:0;aai:2,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:aai:3,7,8", "!IndexOutOfBoundsException" },
    { "cc:0;aai:3,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:0;aai:3,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:aai:4,7,8", "!IndexOutOfBoundsException" },
    { "cc:0;aai:4,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:0;aai:4,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:aai:5,7,8", "!IndexOutOfBoundsException" },
    { "cc:0;aai:5,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:0;aai:5,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:aai:-1,7,8", "!IndexOutOfBoundsException" },
    { "cc:0;aai:-1,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:0;aai:-1,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:0", "do:aai:0,", "false" },
    { "cc:0;aai:0,", "str", "[]" },
    { "cc:0;aai:0,", "size", "0" },
    { "cc:0", "do:rt:1,2", "false" },
    { "cc:0;rt:1,2", "str", "[]" },
    { "cc:0;rt:1,2", "size", "0" },
    { "cc:0", "do:rt:7", "false" },
    { "cc:0;rt:7", "str", "[]" },
    { "cc:0;rt:7", "size", "0" },
    { "cc:0", "do:rt:", "false" },
    { "cc:0;rt:", "str", "[]" },
    { "cc:0;rt:", "size", "0" },
    { "cc:0", "do:rt:1,7", "false" },
    { "cc:0;rt:1,7", "str", "[]" },
    { "cc:0;rt:1,7", "size", "0" },
    { "cc:0", "do:rt:~", "false" },
    { "cc:0;rt:~", "str", "[]" },
    { "cc:0;rt:~", "size", "0" },
    { "cc:0", "do:rma:1", "false" },
    { "cc:0;rma:1", "str", "[]" },
    { "cc:0;rma:1", "size", "0" },
    { "cc:0", "do:rma:7", "false" },
    { "cc:0;rma:7", "str", "[]" },
    { "cc:0;rma:7", "size", "0" },
    { "cc:0", "do:rma:", "false" },
    { "cc:0;rma:", "str", "[]" },
    { "cc:0;rma:", "size", "0" },
    { "cc:0", "do:rma:1,2,3", "false" },
    { "cc:0;rma:1,2,3", "str", "[]" },
    { "cc:0;rma:1,2,3", "size", "0" },
    { "cc:0", "do:rma:~", "false" },
    { "cc:0;rma:~", "str", "[]" },
    { "cc:0;rma:~", "size", "0" },
    { "cc:0", "do:trim", "~" },
    { "cc:0;trim", "str", "[]" },
    { "cc:0;trim", "size", "0" },
    { "cc:0", "do:ec:0", "~" },
    { "cc:0;ec:0", "str", "[]" },
    { "cc:0;ec:0", "size", "0" },
    { "cc:0", "do:ec:10", "~" },
    { "cc:0;ec:10", "str", "[]" },
    { "cc:0;ec:10", "size", "0" },
    { "cc:0", "do:ec:-5", "~" },
    { "cc:0;ec:-5", "str", "[]" },
    { "cc:0;ec:-5", "size", "0" },
    { "cc:0", "do:ec:1", "~" },
    { "cc:0;ec:1", "str", "[]" },
    { "cc:0;ec:1", "size", "0" },
    { "cc:1", "do:a:7", "true" },
    { "cc:1;a:7", "str", "[7]" },
    { "cc:1;a:7", "size", "1" },
    { "cc:1", "do:a:~", "true" },
    { "cc:1;a:~", "str", "[null]" },
    { "cc:1;a:~", "size", "1" },
    { "cc:1", "do:ai:0,7", "~" },
    { "cc:1;ai:0,7", "str", "[7]" },
    { "cc:1;ai:0,7", "size", "1" },
    { "cc:1", "do:ai:1,7", "!IndexOutOfBoundsException" },
    { "cc:1;ai:1,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;ai:1,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:ai:2,7", "!IndexOutOfBoundsException" },
    { "cc:1;ai:2,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;ai:2,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:ai:3,7", "!IndexOutOfBoundsException" },
    { "cc:1;ai:3,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;ai:3,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:ai:4,7", "!IndexOutOfBoundsException" },
    { "cc:1;ai:4,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;ai:4,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:ai:5,7", "!IndexOutOfBoundsException" },
    { "cc:1;ai:5,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;ai:5,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:ai:6,7", "!IndexOutOfBoundsException" },
    { "cc:1;ai:6,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;ai:6,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:ai:-1,7", "!IndexOutOfBoundsException" },
    { "cc:1;ai:-1,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;ai:-1,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:s:0,7", "!IndexOutOfBoundsException" },
    { "cc:1;s:0,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;s:0,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:s:1,7", "!IndexOutOfBoundsException" },
    { "cc:1;s:1,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;s:1,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:s:2,7", "!IndexOutOfBoundsException" },
    { "cc:1;s:2,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;s:2,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:s:3,7", "!IndexOutOfBoundsException" },
    { "cc:1;s:3,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;s:3,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:s:4,7", "!IndexOutOfBoundsException" },
    { "cc:1;s:4,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;s:4,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:s:5,7", "!IndexOutOfBoundsException" },
    { "cc:1;s:5,7", "str", "!IndexOutOfBoundsException" },
    { "cc:1;s:5,7", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:s:-1,7", "!ArrayIndexOutOfBoundsException" },
    { "cc:1;s:-1,7", "str", "!ArrayIndexOutOfBoundsException" },
    { "cc:1;s:-1,7", "size", "!ArrayIndexOutOfBoundsException" },
    { "cc:1", "do:rmi:0", "!IndexOutOfBoundsException" },
    { "cc:1;rmi:0", "str", "!IndexOutOfBoundsException" },
    { "cc:1;rmi:0", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:rmi:1", "!IndexOutOfBoundsException" },
    { "cc:1;rmi:1", "str", "!IndexOutOfBoundsException" },
    { "cc:1;rmi:1", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:rmi:2", "!IndexOutOfBoundsException" },
    { "cc:1;rmi:2", "str", "!IndexOutOfBoundsException" },
    { "cc:1;rmi:2", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:rmi:3", "!IndexOutOfBoundsException" },
    { "cc:1;rmi:3", "str", "!IndexOutOfBoundsException" },
    { "cc:1;rmi:3", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:rmi:4", "!IndexOutOfBoundsException" },
    { "cc:1;rmi:4", "str", "!IndexOutOfBoundsException" },
    { "cc:1;rmi:4", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:rmi:-1", "!ArrayIndexOutOfBoundsException" },
    { "cc:1;rmi:-1", "str", "!ArrayIndexOutOfBoundsException" },
    { "cc:1;rmi:-1", "size", "!ArrayIndexOutOfBoundsException" },
    { "cc:1", "do:rmo:1", "false" },
    { "cc:1;rmo:1", "str", "[]" },
    { "cc:1;rmo:1", "size", "0" },
    { "cc:1", "do:rmo:2", "false" },
    { "cc:1;rmo:2", "str", "[]" },
    { "cc:1;rmo:2", "size", "0" },
    { "cc:1", "do:rmo:7", "false" },
    { "cc:1;rmo:7", "str", "[]" },
    { "cc:1;rmo:7", "size", "0" },
    { "cc:1", "do:rmo:~", "false" },
    { "cc:1;rmo:~", "str", "[]" },
    { "cc:1;rmo:~", "size", "0" },
    { "cc:1", "do:cl", "~" },
    { "cc:1;cl", "str", "[]" },
    { "cc:1;cl", "size", "0" },
    { "cc:1", "do:aa:7,8", "true" },
    { "cc:1;aa:7,8", "str", "[7, 8]" },
    { "cc:1;aa:7,8", "size", "2" },
    { "cc:1", "do:aa:", "false" },
    { "cc:1;aa:", "str", "[]" },
    { "cc:1;aa:", "size", "0" },
    { "cc:1", "do:aa:1,2", "true" },
    { "cc:1;aa:1,2", "str", "[1, 2]" },
    { "cc:1;aa:1,2", "size", "2" },
    { "cc:1", "do:aa:7,~", "true" },
    { "cc:1;aa:7,~", "str", "[7, null]" },
    { "cc:1;aa:7,~", "size", "2" },
    { "cc:1", "do:aai:0,7,8", "true" },
    { "cc:1;aai:0,7,8", "str", "[7, 8]" },
    { "cc:1;aai:0,7,8", "size", "2" },
    { "cc:1", "do:aai:1,7,8", "!IndexOutOfBoundsException" },
    { "cc:1;aai:1,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:1;aai:1,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:aai:2,7,8", "!IndexOutOfBoundsException" },
    { "cc:1;aai:2,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:1;aai:2,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:aai:3,7,8", "!IndexOutOfBoundsException" },
    { "cc:1;aai:3,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:1;aai:3,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:aai:4,7,8", "!IndexOutOfBoundsException" },
    { "cc:1;aai:4,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:1;aai:4,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:aai:5,7,8", "!IndexOutOfBoundsException" },
    { "cc:1;aai:5,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:1;aai:5,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:aai:-1,7,8", "!IndexOutOfBoundsException" },
    { "cc:1;aai:-1,7,8", "str", "!IndexOutOfBoundsException" },
    { "cc:1;aai:-1,7,8", "size", "!IndexOutOfBoundsException" },
    { "cc:1", "do:aai:0,", "false" },
    { "cc:1;aai:0,", "str", "[]" },
    { "cc:1;aai:0,", "size", "0" },
    { "cc:1", "do:rt:1,2", "false" },
    { "cc:1;rt:1,2", "str", "[]" },
    { "cc:1;rt:1,2", "size", "0" },
    { "cc:1", "do:rt:7", "false" },
    { "cc:1;rt:7", "str", "[]" },
    { "cc:1;rt:7", "size", "0" },
    { "cc:1", "do:rt:", "false" },
    { "cc:1;rt:", "str", "[]" },
    { "cc:1;rt:", "size", "0" },
    { "cc:1", "do:rt:1,7", "false" },
    { "cc:1;rt:1,7", "str", "[]" },
    { "cc:1;rt:1,7", "size", "0" },
    { "cc:1", "do:rt:~", "false" },
    { "cc:1;rt:~", "str", "[]" },
    { "cc:1;rt:~", "size", "0" },
    { "cc:1", "do:rma:1", "false" },
    { "cc:1;rma:1", "str", "[]" },
    { "cc:1;rma:1", "size", "0" },
    { "cc:1", "do:rma:7", "false" },
    { "cc:1;rma:7", "str", "[]" },
    { "cc:1;rma:7", "size", "0" },
    { "cc:1", "do:rma:", "false" },
    { "cc:1;rma:", "str", "[]" },
    { "cc:1;rma:", "size", "0" },
    { "cc:1", "do:rma:1,2,3", "false" },
    { "cc:1;rma:1,2,3", "str", "[]" },
    { "cc:1;rma:1,2,3", "size", "0" },
    { "cc:1", "do:rma:~", "false" },
    { "cc:1;rma:~", "str", "[]" },
    { "cc:1;rma:~", "size", "0" },
    { "cc:1", "do:trim", "~" },
    { "cc:1;trim", "str", "[]" },
    { "cc:1;trim", "size", "0" },
    { "cc:1", "do:ec:0", "~" },
    { "cc:1;ec:0", "str", "[]" },
    { "cc:1;ec:0", "size", "0" },
    { "cc:1", "do:ec:10", "~" },
    { "cc:1;ec:10", "str", "[]" },
    { "cc:1;ec:10", "size", "0" },
    { "cc:1", "do:ec:-5", "~" },
    { "cc:1;ec:-5", "str", "[]" },
    { "cc:1;ec:-5", "size", "0" },
    { "cc:1", "do:ec:1", "~" },
    { "cc:1;ec:1", "str", "[]" },
    { "cc:1;ec:1", "size", "0" },
    { "", "get:0", "!IndexOutOfBoundsException" },
    { "", "get:1", "!IndexOutOfBoundsException" },
    { "", "get:2", "!IndexOutOfBoundsException" },
    { "", "get:3", "!IndexOutOfBoundsException" },
    { "", "get:4", "!IndexOutOfBoundsException" },
    { "", "get:-1", "!ArrayIndexOutOfBoundsException" },
    { "", "get:5", "!IndexOutOfBoundsException" },
    { "", "idx:1", "-1" },
    { "", "idx:2", "-1" },
    { "", "idx:7", "-1" },
    { "", "idx:~", "-1" },
    { "", "lidx:1", "-1" },
    { "", "lidx:2", "-1" },
    { "", "lidx:7", "-1" },
    { "", "lidx:~", "-1" },
    { "", "has:1", "false" },
    { "", "has:7", "false" },
    { "", "has:~", "false" },
    { "", "hasall:1", "false" },
    { "", "hasall:1,2", "false" },
    { "", "hasall:1,7", "false" },
    { "", "hasall:", "true" },
    { "", "hasall:~", "false" },
    { "", "hash", "1" },
    { "", "empty", "true" },
    { "col:1", "get:0", "1" },
    { "col:1", "get:1", "!IndexOutOfBoundsException" },
    { "col:1", "get:2", "!IndexOutOfBoundsException" },
    { "col:1", "get:3", "!IndexOutOfBoundsException" },
    { "col:1", "get:4", "!IndexOutOfBoundsException" },
    { "col:1", "get:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:1", "get:5", "!IndexOutOfBoundsException" },
    { "col:1", "idx:1", "0" },
    { "col:1", "idx:2", "-1" },
    { "col:1", "idx:7", "-1" },
    { "col:1", "idx:~", "-1" },
    { "col:1", "lidx:1", "0" },
    { "col:1", "lidx:2", "-1" },
    { "col:1", "lidx:7", "-1" },
    { "col:1", "lidx:~", "-1" },
    { "col:1", "has:1", "true" },
    { "col:1", "has:7", "false" },
    { "col:1", "has:~", "false" },
    { "col:1", "hasall:1", "true" },
    { "col:1", "hasall:1,2", "false" },
    { "col:1", "hasall:1,7", "false" },
    { "col:1", "hasall:", "true" },
    { "col:1", "hasall:~", "false" },
    { "col:1", "hash", "32" },
    { "col:1", "empty", "false" },
    { "col:1,2", "get:0", "1" },
    { "col:1,2", "get:1", "2" },
    { "col:1,2", "get:2", "!IndexOutOfBoundsException" },
    { "col:1,2", "get:3", "!IndexOutOfBoundsException" },
    { "col:1,2", "get:4", "!IndexOutOfBoundsException" },
    { "col:1,2", "get:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2", "get:5", "!IndexOutOfBoundsException" },
    { "col:1,2", "idx:1", "0" },
    { "col:1,2", "idx:2", "1" },
    { "col:1,2", "idx:7", "-1" },
    { "col:1,2", "idx:~", "-1" },
    { "col:1,2", "lidx:1", "0" },
    { "col:1,2", "lidx:2", "1" },
    { "col:1,2", "lidx:7", "-1" },
    { "col:1,2", "lidx:~", "-1" },
    { "col:1,2", "has:1", "true" },
    { "col:1,2", "has:7", "false" },
    { "col:1,2", "has:~", "false" },
    { "col:1,2", "hasall:1", "true" },
    { "col:1,2", "hasall:1,2", "true" },
    { "col:1,2", "hasall:1,7", "false" },
    { "col:1,2", "hasall:", "true" },
    { "col:1,2", "hasall:~", "false" },
    { "col:1,2", "hash", "994" },
    { "col:1,2", "empty", "false" },
    { "col:1,2,3", "get:0", "1" },
    { "col:1,2,3", "get:1", "2" },
    { "col:1,2,3", "get:2", "3" },
    { "col:1,2,3", "get:3", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "get:4", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "get:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3", "get:5", "!IndexOutOfBoundsException" },
    { "col:1,2,3", "idx:1", "0" },
    { "col:1,2,3", "idx:2", "1" },
    { "col:1,2,3", "idx:7", "-1" },
    { "col:1,2,3", "idx:~", "-1" },
    { "col:1,2,3", "lidx:1", "0" },
    { "col:1,2,3", "lidx:2", "1" },
    { "col:1,2,3", "lidx:7", "-1" },
    { "col:1,2,3", "lidx:~", "-1" },
    { "col:1,2,3", "has:1", "true" },
    { "col:1,2,3", "has:7", "false" },
    { "col:1,2,3", "has:~", "false" },
    { "col:1,2,3", "hasall:1", "true" },
    { "col:1,2,3", "hasall:1,2", "true" },
    { "col:1,2,3", "hasall:1,7", "false" },
    { "col:1,2,3", "hasall:", "true" },
    { "col:1,2,3", "hasall:~", "false" },
    { "col:1,2,3", "hash", "30817" },
    { "col:1,2,3", "empty", "false" },
    { "col:1,2,3,4,5", "get:0", "1" },
    { "col:1,2,3,4,5", "get:1", "2" },
    { "col:1,2,3,4,5", "get:2", "3" },
    { "col:1,2,3,4,5", "get:3", "4" },
    { "col:1,2,3,4,5", "get:4", "5" },
    { "col:1,2,3,4,5", "get:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:1,2,3,4,5", "get:5", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5", "idx:1", "0" },
    { "col:1,2,3,4,5", "idx:2", "1" },
    { "col:1,2,3,4,5", "idx:7", "-1" },
    { "col:1,2,3,4,5", "idx:~", "-1" },
    { "col:1,2,3,4,5", "lidx:1", "0" },
    { "col:1,2,3,4,5", "lidx:2", "1" },
    { "col:1,2,3,4,5", "lidx:7", "-1" },
    { "col:1,2,3,4,5", "lidx:~", "-1" },
    { "col:1,2,3,4,5", "has:1", "true" },
    { "col:1,2,3,4,5", "has:7", "false" },
    { "col:1,2,3,4,5", "has:~", "false" },
    { "col:1,2,3,4,5", "hasall:1", "true" },
    { "col:1,2,3,4,5", "hasall:1,2", "true" },
    { "col:1,2,3,4,5", "hasall:1,7", "false" },
    { "col:1,2,3,4,5", "hasall:", "true" },
    { "col:1,2,3,4,5", "hasall:~", "false" },
    { "col:1,2,3,4,5", "hash", "29615266" },
    { "col:1,2,3,4,5", "empty", "false" },
    { "col:2,2,1", "get:0", "2" },
    { "col:2,2,1", "get:1", "2" },
    { "col:2,2,1", "get:2", "1" },
    { "col:2,2,1", "get:3", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "get:4", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "get:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:2,2,1", "get:5", "!IndexOutOfBoundsException" },
    { "col:2,2,1", "idx:1", "2" },
    { "col:2,2,1", "idx:2", "0" },
    { "col:2,2,1", "idx:7", "-1" },
    { "col:2,2,1", "idx:~", "-1" },
    { "col:2,2,1", "lidx:1", "2" },
    { "col:2,2,1", "lidx:2", "1" },
    { "col:2,2,1", "lidx:7", "-1" },
    { "col:2,2,1", "lidx:~", "-1" },
    { "col:2,2,1", "has:1", "true" },
    { "col:2,2,1", "has:7", "false" },
    { "col:2,2,1", "has:~", "false" },
    { "col:2,2,1", "hasall:1", "true" },
    { "col:2,2,1", "hasall:1,2", "true" },
    { "col:2,2,1", "hasall:1,7", "false" },
    { "col:2,2,1", "hasall:", "true" },
    { "col:2,2,1", "hasall:~", "false" },
    { "col:2,2,1", "hash", "31776" },
    { "col:2,2,1", "empty", "false" },
    { "col:1,~,3", "get:0", "1" },
    { "col:1,~,3", "get:1", "~" },
    { "col:1,~,3", "get:2", "3" },
    { "col:1,~,3", "get:3", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "get:4", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "get:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:1,~,3", "get:5", "!IndexOutOfBoundsException" },
    { "col:1,~,3", "idx:1", "0" },
    { "col:1,~,3", "idx:2", "-1" },
    { "col:1,~,3", "idx:7", "-1" },
    { "col:1,~,3", "idx:~", "1" },
    { "col:1,~,3", "lidx:1", "0" },
    { "col:1,~,3", "lidx:2", "-1" },
    { "col:1,~,3", "lidx:7", "-1" },
    { "col:1,~,3", "lidx:~", "1" },
    { "col:1,~,3", "has:1", "true" },
    { "col:1,~,3", "has:7", "false" },
    { "col:1,~,3", "has:~", "true" },
    { "col:1,~,3", "hasall:1", "true" },
    { "col:1,~,3", "hasall:1,2", "false" },
    { "col:1,~,3", "hasall:1,7", "false" },
    { "col:1,~,3", "hasall:", "true" },
    { "col:1,~,3", "hasall:~", "true" },
    { "col:1,~,3", "hash", "30755" },
    { "col:1,~,3", "empty", "false" },
    { "col:~", "get:0", "~" },
    { "col:~", "get:1", "!IndexOutOfBoundsException" },
    { "col:~", "get:2", "!IndexOutOfBoundsException" },
    { "col:~", "get:3", "!IndexOutOfBoundsException" },
    { "col:~", "get:4", "!IndexOutOfBoundsException" },
    { "col:~", "get:-1", "!ArrayIndexOutOfBoundsException" },
    { "col:~", "get:5", "!IndexOutOfBoundsException" },
    { "col:~", "idx:1", "-1" },
    { "col:~", "idx:2", "-1" },
    { "col:~", "idx:7", "-1" },
    { "col:~", "idx:~", "0" },
    { "col:~", "lidx:1", "-1" },
    { "col:~", "lidx:2", "-1" },
    { "col:~", "lidx:7", "-1" },
    { "col:~", "lidx:~", "0" },
    { "col:~", "has:1", "false" },
    { "col:~", "has:7", "false" },
    { "col:~", "has:~", "true" },
    { "col:~", "hasall:1", "false" },
    { "col:~", "hasall:1,2", "false" },
    { "col:~", "hasall:1,7", "false" },
    { "col:~", "hasall:", "true" },
    { "col:~", "hasall:~", "true" },
    { "col:~", "hash", "31" },
    { "col:~", "empty", "false" },
    { "c;a:1;a:2", "get:0", "1" },
    { "c;a:1;a:2", "get:1", "2" },
    { "c;a:1;a:2", "get:2", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "get:3", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "get:4", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "get:-1", "!ArrayIndexOutOfBoundsException" },
    { "c;a:1;a:2", "get:5", "!IndexOutOfBoundsException" },
    { "c;a:1;a:2", "idx:1", "0" },
    { "c;a:1;a:2", "idx:2", "1" },
    { "c;a:1;a:2", "idx:7", "-1" },
    { "c;a:1;a:2", "idx:~", "-1" },
    { "c;a:1;a:2", "lidx:1", "0" },
    { "c;a:1;a:2", "lidx:2", "1" },
    { "c;a:1;a:2", "lidx:7", "-1" },
    { "c;a:1;a:2", "lidx:~", "-1" },
    { "c;a:1;a:2", "has:1", "true" },
    { "c;a:1;a:2", "has:7", "false" },
    { "c;a:1;a:2", "has:~", "false" },
    { "c;a:1;a:2", "hasall:1", "true" },
    { "c;a:1;a:2", "hasall:1,2", "true" },
    { "c;a:1;a:2", "hasall:1,7", "false" },
    { "c;a:1;a:2", "hasall:", "true" },
    { "c;a:1;a:2", "hasall:~", "false" },
    { "c;a:1;a:2", "hash", "994" },
    { "c;a:1;a:2", "empty", "false" },
    { "cc:0", "get:0", "!IndexOutOfBoundsException" },
    { "cc:0", "get:1", "!IndexOutOfBoundsException" },
    { "cc:0", "get:2", "!IndexOutOfBoundsException" },
    { "cc:0", "get:3", "!IndexOutOfBoundsException" },
    { "cc:0", "get:4", "!IndexOutOfBoundsException" },
    { "cc:0", "get:-1", "!ArrayIndexOutOfBoundsException" },
    { "cc:0", "get:5", "!IndexOutOfBoundsException" },
    { "cc:0", "idx:1", "-1" },
    { "cc:0", "idx:2", "-1" },
    { "cc:0", "idx:7", "-1" },
    { "cc:0", "idx:~", "-1" },
    { "cc:0", "lidx:1", "-1" },
    { "cc:0", "lidx:2", "-1" },
    { "cc:0", "lidx:7", "-1" },
    { "cc:0", "lidx:~", "-1" },
    { "cc:0", "has:1", "false" },
    { "cc:0", "has:7", "false" },
    { "cc:0", "has:~", "false" },
    { "cc:0", "hasall:1", "false" },
    { "cc:0", "hasall:1,2", "false" },
    { "cc:0", "hasall:1,7", "false" },
    { "cc:0", "hasall:", "true" },
    { "cc:0", "hasall:~", "false" },
    { "cc:0", "hash", "1" },
    { "cc:0", "empty", "true" },
    { "cc:1", "get:0", "!IndexOutOfBoundsException" },
    { "cc:1", "get:1", "!IndexOutOfBoundsException" },
    { "cc:1", "get:2", "!IndexOutOfBoundsException" },
    { "cc:1", "get:3", "!IndexOutOfBoundsException" },
    { "cc:1", "get:4", "!IndexOutOfBoundsException" },
    { "cc:1", "get:-1", "!ArrayIndexOutOfBoundsException" },
    { "cc:1", "get:5", "!IndexOutOfBoundsException" },
    { "cc:1", "idx:1", "-1" },
    { "cc:1", "idx:2", "-1" },
    { "cc:1", "idx:7", "-1" },
    { "cc:1", "idx:~", "-1" },
    { "cc:1", "lidx:1", "-1" },
    { "cc:1", "lidx:2", "-1" },
    { "cc:1", "lidx:7", "-1" },
    { "cc:1", "lidx:~", "-1" },
    { "cc:1", "has:1", "false" },
    { "cc:1", "has:7", "false" },
    { "cc:1", "has:~", "false" },
    { "cc:1", "hasall:1", "false" },
    { "cc:1", "hasall:1,2", "false" },
    { "cc:1", "hasall:1,7", "false" },
    { "cc:1", "hasall:", "true" },
    { "cc:1", "hasall:~", "false" },
    { "cc:1", "hash", "1" },
    { "cc:1", "empty", "true" },
    { "", "ta", "0:" },
    { "col:1", "ta", "1:1" },
    { "col:1,2", "ta", "2:1,2" },
    { "col:1,2,3", "ta", "3:1,2,3" },
    { "col:1,2,3,4,5", "ta", "5:1,2,3,4,5" },
    { "col:2,2,1", "ta", "3:2,2,1" },
    { "col:1,~,3", "ta", "3:1,~,3" },
    { "col:~", "ta", "1:~" },
    { "c;a:1;a:2", "ta", "2:1,2" },
    { "cc:0", "ta", "0:" },
    { "cc:1", "ta", "0:" },
    { "", "cstr", "[]" },
    { "", "ceq", "true" },
    { "", "eqself", "true" },
    { "", "eqc:1,2", "false" },
    { "", "eqc:", "true" },
    { "", "eqc:1", "false" },
    { "col:1", "cstr", "[1]" },
    { "col:1", "ceq", "true" },
    { "col:1", "eqself", "true" },
    { "col:1", "eqc:1,2", "false" },
    { "col:1", "eqc:", "false" },
    { "col:1", "eqc:1", "true" },
    { "col:1,2", "cstr", "[1, 2]" },
    { "col:1,2", "ceq", "true" },
    { "col:1,2", "eqself", "true" },
    { "col:1,2", "eqc:1,2", "true" },
    { "col:1,2", "eqc:", "false" },
    { "col:1,2", "eqc:1", "false" },
    { "col:1,2,3", "cstr", "[1, 2, 3]" },
    { "col:1,2,3", "ceq", "true" },
    { "col:1,2,3", "eqself", "true" },
    { "col:1,2,3", "eqc:1,2", "false" },
    { "col:1,2,3", "eqc:", "false" },
    { "col:1,2,3", "eqc:1", "false" },
    { "col:1,2,3,4,5", "cstr", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5", "ceq", "true" },
    { "col:1,2,3,4,5", "eqself", "true" },
    { "col:1,2,3,4,5", "eqc:1,2", "false" },
    { "col:1,2,3,4,5", "eqc:", "false" },
    { "col:1,2,3,4,5", "eqc:1", "false" },
    { "col:2,2,1", "cstr", "[2, 2, 1]" },
    { "col:2,2,1", "ceq", "true" },
    { "col:2,2,1", "eqself", "true" },
    { "col:2,2,1", "eqc:1,2", "false" },
    { "col:2,2,1", "eqc:", "false" },
    { "col:2,2,1", "eqc:1", "false" },
    { "col:1,~,3", "cstr", "[1, null, 3]" },
    { "col:1,~,3", "ceq", "true" },
    { "col:1,~,3", "eqself", "true" },
    { "col:1,~,3", "eqc:1,2", "false" },
    { "col:1,~,3", "eqc:", "false" },
    { "col:1,~,3", "eqc:1", "false" },
    { "col:~", "cstr", "[null]" },
    { "col:~", "ceq", "true" },
    { "col:~", "eqself", "true" },
    { "col:~", "eqc:1,2", "false" },
    { "col:~", "eqc:", "false" },
    { "col:~", "eqc:1", "false" },
    { "c;a:1;a:2", "cstr", "[1, 2]" },
    { "c;a:1;a:2", "ceq", "true" },
    { "c;a:1;a:2", "eqself", "true" },
    { "c;a:1;a:2", "eqc:1,2", "true" },
    { "c;a:1;a:2", "eqc:", "false" },
    { "c;a:1;a:2", "eqc:1", "false" },
    { "cc:0", "cstr", "[]" },
    { "cc:0", "ceq", "true" },
    { "cc:0", "eqself", "true" },
    { "cc:0", "eqc:1,2", "false" },
    { "cc:0", "eqc:", "true" },
    { "cc:0", "eqc:1", "false" },
    { "cc:1", "cstr", "[]" },
    { "cc:1", "ceq", "true" },
    { "cc:1", "eqself", "true" },
    { "cc:1", "eqc:1,2", "false" },
    { "cc:1", "eqc:", "true" },
    { "cc:1", "eqc:1", "false" },
    { ";clo;co:a:9", "str", "[]" },
    { ";clo;co:a:9", "cstr", "[]" },
    { ";clo;co:cl", "str", "[]" },
    { ";clo;co:s:0,9", "str", "!IndexOutOfBoundsException" },
    { ";clo;co:s:0,9", "cstr", "!IndexOutOfBoundsException" },
    { "col:1;clo;co:a:9", "str", "[1]" },
    { "col:1;clo;co:a:9", "cstr", "[1]" },
    { "col:1;clo;co:cl", "str", "[1]" },
    { "col:1;clo;co:s:0,9", "str", "[1]" },
    { "col:1;clo;co:s:0,9", "cstr", "[1]" },
    { "col:1,2;clo;co:a:9", "str", "[1, 2]" },
    { "col:1,2;clo;co:a:9", "cstr", "[1, 2]" },
    { "col:1,2;clo;co:cl", "str", "[1, 2]" },
    { "col:1,2;clo;co:s:0,9", "str", "[1, 2]" },
    { "col:1,2;clo;co:s:0,9", "cstr", "[1, 2]" },
    { "col:1,2,3;clo;co:a:9", "str", "[1, 2, 3]" },
    { "col:1,2,3;clo;co:a:9", "cstr", "[1, 2, 3]" },
    { "col:1,2,3;clo;co:cl", "str", "[1, 2, 3]" },
    { "col:1,2,3;clo;co:s:0,9", "str", "[1, 2, 3]" },
    { "col:1,2,3;clo;co:s:0,9", "cstr", "[1, 2, 3]" },
    { "col:1,2,3,4,5;clo;co:a:9", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;clo;co:a:9", "cstr", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;clo;co:cl", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;clo;co:s:0,9", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;clo;co:s:0,9", "cstr", "[1, 2, 3, 4, 5]" },
    { "col:2,2,1;clo;co:a:9", "str", "[2, 2, 1]" },
    { "col:2,2,1;clo;co:a:9", "cstr", "[2, 2, 1]" },
    { "col:2,2,1;clo;co:cl", "str", "[2, 2, 1]" },
    { "col:2,2,1;clo;co:s:0,9", "str", "[2, 2, 1]" },
    { "col:2,2,1;clo;co:s:0,9", "cstr", "[2, 2, 1]" },
    { "col:1,~,3;clo;co:a:9", "str", "[1, null, 3]" },
    { "col:1,~,3;clo;co:a:9", "cstr", "[1, null, 3]" },
    { "col:1,~,3;clo;co:cl", "str", "[1, null, 3]" },
    { "col:1,~,3;clo;co:s:0,9", "str", "[1, null, 3]" },
    { "col:1,~,3;clo;co:s:0,9", "cstr", "[1, null, 3]" },
    { "col:~;clo;co:a:9", "str", "[null]" },
    { "col:~;clo;co:a:9", "cstr", "[null]" },
    { "col:~;clo;co:cl", "str", "[null]" },
    { "col:~;clo;co:s:0,9", "str", "[null]" },
    { "col:~;clo;co:s:0,9", "cstr", "[null]" },
    { "c;a:1;a:2;clo;co:a:9", "str", "[1, 2]" },
    { "c;a:1;a:2;clo;co:a:9", "cstr", "[1, 2]" },
    { "c;a:1;a:2;clo;co:cl", "str", "[1, 2]" },
    { "c;a:1;a:2;clo;co:s:0,9", "str", "[1, 2]" },
    { "c;a:1;a:2;clo;co:s:0,9", "cstr", "[1, 2]" },
    { "cc:0;clo;co:a:9", "str", "[]" },
    { "cc:0;clo;co:a:9", "cstr", "[]" },
    { "cc:0;clo;co:cl", "str", "[]" },
    { "cc:0;clo;co:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "cc:0;clo;co:s:0,9", "cstr", "!IndexOutOfBoundsException" },
    { "cc:1;clo;co:a:9", "str", "[]" },
    { "cc:1;clo;co:a:9", "cstr", "[]" },
    { "cc:1;clo;co:cl", "str", "[]" },
    { "cc:1;clo;co:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "cc:1;clo;co:s:0,9", "cstr", "!IndexOutOfBoundsException" },
    { "mkit", "ith", "false" },
    { "mkit;in", "itn", "!NoSuchElementException" },
    { "mkit;in", "ith", "!NoSuchElementException" },
    { "mkit;in;in", "itn", "!NoSuchElementException" },
    { "mkit;in;in;in", "itn", "!NoSuchElementException" },
    { "mkit;in;in;in;in", "itn", "!NoSuchElementException" },
    { "mkit;in;irm", "str", "!NoSuchElementException" },
    { "mkit;in;in;irm", "str", "!NoSuchElementException" },
    { "mkit;in;irm;irm", "str", "!NoSuchElementException" },
    { "mkit;irm", "str", "!IllegalStateException" },
    { "mkit;in;irm", "ith", "!NoSuchElementException" },
    { "mkit;in;irm;in", "itn", "!NoSuchElementException" },
    { "mkit;in;a:9", "itn", "!NoSuchElementException" },
    { "mkit;in;a:9", "str", "!NoSuchElementException" },
    { "mkit;in;rmi:0", "itn", "!NoSuchElementException" },
    { "mkit;in;cl", "itn", "!NoSuchElementException" },
    { "mkit;in;trim", "itn", "!NoSuchElementException" },
    { "mkit;in;ec:20", "itn", "!NoSuchElementException" },
    { "mkit;in;in;in;in", "ith", "!NoSuchElementException" },
    { "col:1;mkit", "ith", "true" },
    { "col:1;mkit;in", "itn", "!NoSuchElementException" },
    { "col:1;mkit;in", "ith", "false" },
    { "col:1;mkit;in;in", "itn", "!NoSuchElementException" },
    { "col:1;mkit;in;in;in", "itn", "!NoSuchElementException" },
    { "col:1;mkit;in;in;in;in", "itn", "!NoSuchElementException" },
    { "col:1;mkit;in;irm", "str", "[]" },
    { "col:1;mkit;in;in;irm", "str", "!NoSuchElementException" },
    { "col:1;mkit;in;irm;irm", "str", "!IllegalStateException" },
    { "col:1;mkit;irm", "str", "!IllegalStateException" },
    { "col:1;mkit;in;irm", "ith", "false" },
    { "col:1;mkit;in;irm;in", "itn", "!NoSuchElementException" },
    { "col:1;mkit;in;a:9", "itn", "!ConcurrentModificationException" },
    { "col:1;mkit;in;a:9", "str", "[1, 9]" },
    { "col:1;mkit;in;rmi:0", "itn", "!ConcurrentModificationException" },
    { "col:1;mkit;in;cl", "itn", "!ConcurrentModificationException" },
    { "col:1;mkit;in;trim", "itn", "!ConcurrentModificationException" },
    { "col:1;mkit;in;ec:20", "itn", "!ConcurrentModificationException" },
    { "col:1;mkit;in;in;in;in", "ith", "!NoSuchElementException" },
    { "col:1,2;mkit", "ith", "true" },
    { "col:1,2;mkit;in", "itn", "2" },
    { "col:1,2;mkit;in", "ith", "true" },
    { "col:1,2;mkit;in;in", "itn", "!NoSuchElementException" },
    { "col:1,2;mkit;in;in;in", "itn", "!NoSuchElementException" },
    { "col:1,2;mkit;in;in;in;in", "itn", "!NoSuchElementException" },
    { "col:1,2;mkit;in;irm", "str", "[2]" },
    { "col:1,2;mkit;in;in;irm", "str", "[1]" },
    { "col:1,2;mkit;in;irm;irm", "str", "!IllegalStateException" },
    { "col:1,2;mkit;irm", "str", "!IllegalStateException" },
    { "col:1,2;mkit;in;irm", "ith", "true" },
    { "col:1,2;mkit;in;irm;in", "itn", "!NoSuchElementException" },
    { "col:1,2;mkit;in;a:9", "itn", "!ConcurrentModificationException" },
    { "col:1,2;mkit;in;a:9", "str", "[1, 2, 9]" },
    { "col:1,2;mkit;in;rmi:0", "itn", "!ConcurrentModificationException" },
    { "col:1,2;mkit;in;cl", "itn", "!ConcurrentModificationException" },
    { "col:1,2;mkit;in;trim", "itn", "!ConcurrentModificationException" },
    { "col:1,2;mkit;in;ec:20", "itn", "!ConcurrentModificationException" },
    { "col:1,2;mkit;in;in;in;in", "ith", "!NoSuchElementException" },
    { "col:1,2,3;mkit", "ith", "true" },
    { "col:1,2,3;mkit;in", "itn", "2" },
    { "col:1,2,3;mkit;in", "ith", "true" },
    { "col:1,2,3;mkit;in;in", "itn", "3" },
    { "col:1,2,3;mkit;in;in;in", "itn", "!NoSuchElementException" },
    { "col:1,2,3;mkit;in;in;in;in", "itn", "!NoSuchElementException" },
    { "col:1,2,3;mkit;in;irm", "str", "[2, 3]" },
    { "col:1,2,3;mkit;in;in;irm", "str", "[1, 3]" },
    { "col:1,2,3;mkit;in;irm;irm", "str", "!IllegalStateException" },
    { "col:1,2,3;mkit;irm", "str", "!IllegalStateException" },
    { "col:1,2,3;mkit;in;irm", "ith", "true" },
    { "col:1,2,3;mkit;in;irm;in", "itn", "3" },
    { "col:1,2,3;mkit;in;a:9", "itn", "!ConcurrentModificationException" },
    { "col:1,2,3;mkit;in;a:9", "str", "[1, 2, 3, 9]" },
    { "col:1,2,3;mkit;in;rmi:0", "itn", "!ConcurrentModificationException" },
    { "col:1,2,3;mkit;in;cl", "itn", "!ConcurrentModificationException" },
    { "col:1,2,3;mkit;in;trim", "itn", "!ConcurrentModificationException" },
    { "col:1,2,3;mkit;in;ec:20", "itn", "!ConcurrentModificationException" },
    { "col:1,2,3;mkit;in;in;in;in", "ith", "!NoSuchElementException" },
    { "col:1,~,3;mkit", "ith", "true" },
    { "col:1,~,3;mkit;in", "itn", "~" },
    { "col:1,~,3;mkit;in", "ith", "true" },
    { "col:1,~,3;mkit;in;in", "itn", "3" },
    { "col:1,~,3;mkit;in;in;in", "itn", "!NoSuchElementException" },
    { "col:1,~,3;mkit;in;in;in;in", "itn", "!NoSuchElementException" },
    { "col:1,~,3;mkit;in;irm", "str", "[null, 3]" },
    { "col:1,~,3;mkit;in;in;irm", "str", "[1, 3]" },
    { "col:1,~,3;mkit;in;irm;irm", "str", "!IllegalStateException" },
    { "col:1,~,3;mkit;irm", "str", "!IllegalStateException" },
    { "col:1,~,3;mkit;in;irm", "ith", "true" },
    { "col:1,~,3;mkit;in;irm;in", "itn", "3" },
    { "col:1,~,3;mkit;in;a:9", "itn", "!ConcurrentModificationException" },
    { "col:1,~,3;mkit;in;a:9", "str", "[1, null, 3, 9]" },
    { "col:1,~,3;mkit;in;rmi:0", "itn", "!ConcurrentModificationException" },
    { "col:1,~,3;mkit;in;cl", "itn", "!ConcurrentModificationException" },
    { "col:1,~,3;mkit;in;trim", "itn", "!ConcurrentModificationException" },
    { "col:1,~,3;mkit;in;ec:20", "itn", "!ConcurrentModificationException" },
    { "col:1,~,3;mkit;in;in;in;in", "ith", "!NoSuchElementException" },
    { "mklit", "lidxn", "0" },
    { "mklit", "lidxp", "-1" },
    { "mklit", "lhh", "false" },
    { "mklit", "lhp", "false" },
    { "mklit;ln", "lnx", "!NoSuchElementException" },
    { "mklit;lp", "lpr", "!NoSuchElementException" },
    { "mklit;ladd:9", "str", "[9]" },
    { "mklit;ln;ladd:9", "str", "!NoSuchElementException" },
    { "mklit;ln;ladd:9", "lidxn", "!NoSuchElementException" },
    { "mklit;lset:9", "str", "!IllegalStateException" },
    { "mklit;ln;lset:9", "str", "!NoSuchElementException" },
    { "mklit;ln;lset:9;lset:8", "str", "!NoSuchElementException" },
    { "mklit;lrm", "str", "!IllegalStateException" },
    { "mklit;ln;lrm", "str", "!NoSuchElementException" },
    { "mklit;ln;lrm;lrm", "str", "!NoSuchElementException" },
    { "mklit;ln;lp", "lnx", "!NoSuchElementException" },
    { "mklit;ln;ln;lp", "lpr", "!NoSuchElementException" },
    { "mklit;ln;a:9", "lnx", "!NoSuchElementException" },
    { "mklit:0", "lidxn", "0" },
    { "mklit:0", "lidxp", "-1" },
    { "mklit:0", "lhh", "false" },
    { "mklit:0", "lhp", "false" },
    { "mklit:0;ln", "lnx", "!NoSuchElementException" },
    { "mklit:0;lp", "lpr", "!NoSuchElementException" },
    { "mklit:0;ladd:9", "str", "[9]" },
    { "mklit:0;ln;ladd:9", "str", "!NoSuchElementException" },
    { "mklit:0;ln;ladd:9", "lidxn", "!NoSuchElementException" },
    { "mklit:0;lset:9", "str", "!IllegalStateException" },
    { "mklit:0;ln;lset:9", "str", "!NoSuchElementException" },
    { "mklit:0;ln;lset:9;lset:8", "str", "!NoSuchElementException" },
    { "mklit:0;lrm", "str", "!IllegalStateException" },
    { "mklit:0;ln;lrm", "str", "!NoSuchElementException" },
    { "mklit:0;ln;lrm;lrm", "str", "!NoSuchElementException" },
    { "mklit:0;ln;lp", "lnx", "!NoSuchElementException" },
    { "mklit:0;ln;ln;lp", "lpr", "!NoSuchElementException" },
    { "mklit:0;ln;a:9", "lnx", "!NoSuchElementException" },
    { "mklit:1", "lidxn", "!IndexOutOfBoundsException" },
    { "mklit:1", "lidxp", "!IndexOutOfBoundsException" },
    { "mklit:1", "lhh", "!IndexOutOfBoundsException" },
    { "mklit:1", "lhp", "!IndexOutOfBoundsException" },
    { "mklit:1;ln", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:1;lp", "lpr", "!IndexOutOfBoundsException" },
    { "mklit:1;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:1;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:1;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "mklit:1;lset:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:1;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:1;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "mklit:1;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:1;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:1;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:1;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:1;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "mklit:1;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:2", "lidxn", "!IndexOutOfBoundsException" },
    { "mklit:2", "lidxp", "!IndexOutOfBoundsException" },
    { "mklit:2", "lhh", "!IndexOutOfBoundsException" },
    { "mklit:2", "lhp", "!IndexOutOfBoundsException" },
    { "mklit:2;ln", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:2;lp", "lpr", "!IndexOutOfBoundsException" },
    { "mklit:2;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:2;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:2;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "mklit:2;lset:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:2;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:2;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "mklit:2;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:2;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:2;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:2;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:2;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "mklit:2;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:3", "lidxn", "!IndexOutOfBoundsException" },
    { "mklit:3", "lidxp", "!IndexOutOfBoundsException" },
    { "mklit:3", "lhh", "!IndexOutOfBoundsException" },
    { "mklit:3", "lhp", "!IndexOutOfBoundsException" },
    { "mklit:3;ln", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:3;lp", "lpr", "!IndexOutOfBoundsException" },
    { "mklit:3;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:3;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:3;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "mklit:3;lset:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:3;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:3;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "mklit:3;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:3;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:3;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:3;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:3;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "mklit:3;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:-1", "lidxn", "!IndexOutOfBoundsException" },
    { "mklit:-1", "lidxp", "!IndexOutOfBoundsException" },
    { "mklit:-1", "lhh", "!IndexOutOfBoundsException" },
    { "mklit:-1", "lhp", "!IndexOutOfBoundsException" },
    { "mklit:-1;ln", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:-1;lp", "lpr", "!IndexOutOfBoundsException" },
    { "mklit:-1;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:-1;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:-1;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "mklit:-1;lset:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:-1;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:-1;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "mklit:-1;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:-1;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:-1;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:-1;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:-1;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "mklit:-1;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:9", "lidxn", "!IndexOutOfBoundsException" },
    { "mklit:9", "lidxp", "!IndexOutOfBoundsException" },
    { "mklit:9", "lhh", "!IndexOutOfBoundsException" },
    { "mklit:9", "lhp", "!IndexOutOfBoundsException" },
    { "mklit:9;ln", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:9;lp", "lpr", "!IndexOutOfBoundsException" },
    { "mklit:9;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:9;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:9;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "mklit:9;lset:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:9;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "mklit:9;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "mklit:9;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:9;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:9;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "mklit:9;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "mklit:9;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "mklit:9;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit", "lidxn", "0" },
    { "col:1;mklit", "lidxp", "-1" },
    { "col:1;mklit", "lhh", "true" },
    { "col:1;mklit", "lhp", "false" },
    { "col:1;mklit;ln", "lnx", "!NoSuchElementException" },
    { "col:1;mklit;lp", "lpr", "!NoSuchElementException" },
    { "col:1;mklit;ladd:9", "str", "[9, 1]" },
    { "col:1;mklit;ln;ladd:9", "str", "[1, 9]" },
    { "col:1;mklit;ln;ladd:9", "lidxn", "2" },
    { "col:1;mklit;lset:9", "str", "!IllegalStateException" },
    { "col:1;mklit;ln;lset:9", "str", "[9]" },
    { "col:1;mklit;ln;lset:9;lset:8", "str", "[8]" },
    { "col:1;mklit;lrm", "str", "!IllegalStateException" },
    { "col:1;mklit;ln;lrm", "str", "[]" },
    { "col:1;mklit;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1;mklit;ln;lp", "lnx", "1" },
    { "col:1;mklit;ln;ln;lp", "lpr", "!NoSuchElementException" },
    { "col:1;mklit;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1;mklit:0", "lidxn", "0" },
    { "col:1;mklit:0", "lidxp", "-1" },
    { "col:1;mklit:0", "lhh", "true" },
    { "col:1;mklit:0", "lhp", "false" },
    { "col:1;mklit:0;ln", "lnx", "!NoSuchElementException" },
    { "col:1;mklit:0;lp", "lpr", "!NoSuchElementException" },
    { "col:1;mklit:0;ladd:9", "str", "[9, 1]" },
    { "col:1;mklit:0;ln;ladd:9", "str", "[1, 9]" },
    { "col:1;mklit:0;ln;ladd:9", "lidxn", "2" },
    { "col:1;mklit:0;lset:9", "str", "!IllegalStateException" },
    { "col:1;mklit:0;ln;lset:9", "str", "[9]" },
    { "col:1;mklit:0;ln;lset:9;lset:8", "str", "[8]" },
    { "col:1;mklit:0;lrm", "str", "!IllegalStateException" },
    { "col:1;mklit:0;ln;lrm", "str", "[]" },
    { "col:1;mklit:0;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1;mklit:0;ln;lp", "lnx", "1" },
    { "col:1;mklit:0;ln;ln;lp", "lpr", "!NoSuchElementException" },
    { "col:1;mklit:0;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1;mklit:1", "lidxn", "1" },
    { "col:1;mklit:1", "lidxp", "0" },
    { "col:1;mklit:1", "lhh", "false" },
    { "col:1;mklit:1", "lhp", "true" },
    { "col:1;mklit:1;ln", "lnx", "!NoSuchElementException" },
    { "col:1;mklit:1;lp", "lpr", "!NoSuchElementException" },
    { "col:1;mklit:1;ladd:9", "str", "[1, 9]" },
    { "col:1;mklit:1;ln;ladd:9", "str", "!NoSuchElementException" },
    { "col:1;mklit:1;ln;ladd:9", "lidxn", "!NoSuchElementException" },
    { "col:1;mklit:1;lset:9", "str", "!IllegalStateException" },
    { "col:1;mklit:1;ln;lset:9", "str", "!NoSuchElementException" },
    { "col:1;mklit:1;ln;lset:9;lset:8", "str", "!NoSuchElementException" },
    { "col:1;mklit:1;lrm", "str", "!IllegalStateException" },
    { "col:1;mklit:1;ln;lrm", "str", "!NoSuchElementException" },
    { "col:1;mklit:1;ln;lrm;lrm", "str", "!NoSuchElementException" },
    { "col:1;mklit:1;ln;lp", "lnx", "!NoSuchElementException" },
    { "col:1;mklit:1;ln;ln;lp", "lpr", "!NoSuchElementException" },
    { "col:1;mklit:1;ln;a:9", "lnx", "!NoSuchElementException" },
    { "col:1;mklit:2", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2", "lidxp", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2", "lhh", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2", "lhp", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;ln", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1;mklit:2;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3", "lidxp", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3", "lhh", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3", "lhp", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;ln", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1;mklit:3;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1", "lidxp", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1", "lhh", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1", "lhp", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;ln", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1;mklit:-1;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9", "lidxp", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9", "lhh", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9", "lhp", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;ln", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1;mklit:9;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit", "lidxn", "0" },
    { "col:1,2;mklit", "lidxp", "-1" },
    { "col:1,2;mklit", "lhh", "true" },
    { "col:1,2;mklit", "lhp", "false" },
    { "col:1,2;mklit;ln", "lnx", "2" },
    { "col:1,2;mklit;lp", "lpr", "!NoSuchElementException" },
    { "col:1,2;mklit;ladd:9", "str", "[9, 1, 2]" },
    { "col:1,2;mklit;ln;ladd:9", "str", "[1, 9, 2]" },
    { "col:1,2;mklit;ln;ladd:9", "lidxn", "2" },
    { "col:1,2;mklit;lset:9", "str", "!IllegalStateException" },
    { "col:1,2;mklit;ln;lset:9", "str", "[9, 2]" },
    { "col:1,2;mklit;ln;lset:9;lset:8", "str", "[8, 2]" },
    { "col:1,2;mklit;lrm", "str", "!IllegalStateException" },
    { "col:1,2;mklit;ln;lrm", "str", "[2]" },
    { "col:1,2;mklit;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1,2;mklit;ln;lp", "lnx", "1" },
    { "col:1,2;mklit;ln;ln;lp", "lpr", "1" },
    { "col:1,2;mklit;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1,2;mklit:0", "lidxn", "0" },
    { "col:1,2;mklit:0", "lidxp", "-1" },
    { "col:1,2;mklit:0", "lhh", "true" },
    { "col:1,2;mklit:0", "lhp", "false" },
    { "col:1,2;mklit:0;ln", "lnx", "2" },
    { "col:1,2;mklit:0;lp", "lpr", "!NoSuchElementException" },
    { "col:1,2;mklit:0;ladd:9", "str", "[9, 1, 2]" },
    { "col:1,2;mklit:0;ln;ladd:9", "str", "[1, 9, 2]" },
    { "col:1,2;mklit:0;ln;ladd:9", "lidxn", "2" },
    { "col:1,2;mklit:0;lset:9", "str", "!IllegalStateException" },
    { "col:1,2;mklit:0;ln;lset:9", "str", "[9, 2]" },
    { "col:1,2;mklit:0;ln;lset:9;lset:8", "str", "[8, 2]" },
    { "col:1,2;mklit:0;lrm", "str", "!IllegalStateException" },
    { "col:1,2;mklit:0;ln;lrm", "str", "[2]" },
    { "col:1,2;mklit:0;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1,2;mklit:0;ln;lp", "lnx", "1" },
    { "col:1,2;mklit:0;ln;ln;lp", "lpr", "1" },
    { "col:1,2;mklit:0;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1,2;mklit:1", "lidxn", "1" },
    { "col:1,2;mklit:1", "lidxp", "0" },
    { "col:1,2;mklit:1", "lhh", "true" },
    { "col:1,2;mklit:1", "lhp", "true" },
    { "col:1,2;mklit:1;ln", "lnx", "!NoSuchElementException" },
    { "col:1,2;mklit:1;lp", "lpr", "!NoSuchElementException" },
    { "col:1,2;mklit:1;ladd:9", "str", "[1, 9, 2]" },
    { "col:1,2;mklit:1;ln;ladd:9", "str", "[1, 2, 9]" },
    { "col:1,2;mklit:1;ln;ladd:9", "lidxn", "3" },
    { "col:1,2;mklit:1;lset:9", "str", "!IllegalStateException" },
    { "col:1,2;mklit:1;ln;lset:9", "str", "[1, 9]" },
    { "col:1,2;mklit:1;ln;lset:9;lset:8", "str", "[1, 8]" },
    { "col:1,2;mklit:1;lrm", "str", "!IllegalStateException" },
    { "col:1,2;mklit:1;ln;lrm", "str", "[1]" },
    { "col:1,2;mklit:1;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1,2;mklit:1;ln;lp", "lnx", "2" },
    { "col:1,2;mklit:1;ln;ln;lp", "lpr", "!NoSuchElementException" },
    { "col:1,2;mklit:1;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1,2;mklit:2", "lidxn", "2" },
    { "col:1,2;mklit:2", "lidxp", "1" },
    { "col:1,2;mklit:2", "lhh", "false" },
    { "col:1,2;mklit:2", "lhp", "true" },
    { "col:1,2;mklit:2;ln", "lnx", "!NoSuchElementException" },
    { "col:1,2;mklit:2;lp", "lpr", "1" },
    { "col:1,2;mklit:2;ladd:9", "str", "[1, 2, 9]" },
    { "col:1,2;mklit:2;ln;ladd:9", "str", "!NoSuchElementException" },
    { "col:1,2;mklit:2;ln;ladd:9", "lidxn", "!NoSuchElementException" },
    { "col:1,2;mklit:2;lset:9", "str", "!IllegalStateException" },
    { "col:1,2;mklit:2;ln;lset:9", "str", "!NoSuchElementException" },
    { "col:1,2;mklit:2;ln;lset:9;lset:8", "str", "!NoSuchElementException" },
    { "col:1,2;mklit:2;lrm", "str", "!IllegalStateException" },
    { "col:1,2;mklit:2;ln;lrm", "str", "!NoSuchElementException" },
    { "col:1,2;mklit:2;ln;lrm;lrm", "str", "!NoSuchElementException" },
    { "col:1,2;mklit:2;ln;lp", "lnx", "!NoSuchElementException" },
    { "col:1,2;mklit:2;ln;ln;lp", "lpr", "!NoSuchElementException" },
    { "col:1,2;mklit:2;ln;a:9", "lnx", "!NoSuchElementException" },
    { "col:1,2;mklit:3", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3", "lidxp", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3", "lhh", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3", "lhp", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;ln", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:3;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1", "lidxp", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1", "lhh", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1", "lhp", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;ln", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:-1;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9", "lidxp", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9", "lhh", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9", "lhp", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;ln", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,2;mklit:9;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit", "lidxn", "0" },
    { "col:1,2,3;mklit", "lidxp", "-1" },
    { "col:1,2,3;mklit", "lhh", "true" },
    { "col:1,2,3;mklit", "lhp", "false" },
    { "col:1,2,3;mklit;ln", "lnx", "2" },
    { "col:1,2,3;mklit;lp", "lpr", "!NoSuchElementException" },
    { "col:1,2,3;mklit;ladd:9", "str", "[9, 1, 2, 3]" },
    { "col:1,2,3;mklit;ln;ladd:9", "str", "[1, 9, 2, 3]" },
    { "col:1,2,3;mklit;ln;ladd:9", "lidxn", "2" },
    { "col:1,2,3;mklit;lset:9", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit;ln;lset:9", "str", "[9, 2, 3]" },
    { "col:1,2,3;mklit;ln;lset:9;lset:8", "str", "[8, 2, 3]" },
    { "col:1,2,3;mklit;lrm", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit;ln;lrm", "str", "[2, 3]" },
    { "col:1,2,3;mklit;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit;ln;lp", "lnx", "1" },
    { "col:1,2,3;mklit;ln;ln;lp", "lpr", "1" },
    { "col:1,2,3;mklit;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1,2,3;mklit:0", "lidxn", "0" },
    { "col:1,2,3;mklit:0", "lidxp", "-1" },
    { "col:1,2,3;mklit:0", "lhh", "true" },
    { "col:1,2,3;mklit:0", "lhp", "false" },
    { "col:1,2,3;mklit:0;ln", "lnx", "2" },
    { "col:1,2,3;mklit:0;lp", "lpr", "!NoSuchElementException" },
    { "col:1,2,3;mklit:0;ladd:9", "str", "[9, 1, 2, 3]" },
    { "col:1,2,3;mklit:0;ln;ladd:9", "str", "[1, 9, 2, 3]" },
    { "col:1,2,3;mklit:0;ln;ladd:9", "lidxn", "2" },
    { "col:1,2,3;mklit:0;lset:9", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit:0;ln;lset:9", "str", "[9, 2, 3]" },
    { "col:1,2,3;mklit:0;ln;lset:9;lset:8", "str", "[8, 2, 3]" },
    { "col:1,2,3;mklit:0;lrm", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit:0;ln;lrm", "str", "[2, 3]" },
    { "col:1,2,3;mklit:0;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit:0;ln;lp", "lnx", "1" },
    { "col:1,2,3;mklit:0;ln;ln;lp", "lpr", "1" },
    { "col:1,2,3;mklit:0;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1,2,3;mklit:1", "lidxn", "1" },
    { "col:1,2,3;mklit:1", "lidxp", "0" },
    { "col:1,2,3;mklit:1", "lhh", "true" },
    { "col:1,2,3;mklit:1", "lhp", "true" },
    { "col:1,2,3;mklit:1;ln", "lnx", "3" },
    { "col:1,2,3;mklit:1;lp", "lpr", "!NoSuchElementException" },
    { "col:1,2,3;mklit:1;ladd:9", "str", "[1, 9, 2, 3]" },
    { "col:1,2,3;mklit:1;ln;ladd:9", "str", "[1, 2, 9, 3]" },
    { "col:1,2,3;mklit:1;ln;ladd:9", "lidxn", "3" },
    { "col:1,2,3;mklit:1;lset:9", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit:1;ln;lset:9", "str", "[1, 9, 3]" },
    { "col:1,2,3;mklit:1;ln;lset:9;lset:8", "str", "[1, 8, 3]" },
    { "col:1,2,3;mklit:1;lrm", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit:1;ln;lrm", "str", "[1, 3]" },
    { "col:1,2,3;mklit:1;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit:1;ln;lp", "lnx", "2" },
    { "col:1,2,3;mklit:1;ln;ln;lp", "lpr", "2" },
    { "col:1,2,3;mklit:1;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1,2,3;mklit:2", "lidxn", "2" },
    { "col:1,2,3;mklit:2", "lidxp", "1" },
    { "col:1,2,3;mklit:2", "lhh", "true" },
    { "col:1,2,3;mklit:2", "lhp", "true" },
    { "col:1,2,3;mklit:2;ln", "lnx", "!NoSuchElementException" },
    { "col:1,2,3;mklit:2;lp", "lpr", "1" },
    { "col:1,2,3;mklit:2;ladd:9", "str", "[1, 2, 9, 3]" },
    { "col:1,2,3;mklit:2;ln;ladd:9", "str", "[1, 2, 3, 9]" },
    { "col:1,2,3;mklit:2;ln;ladd:9", "lidxn", "4" },
    { "col:1,2,3;mklit:2;lset:9", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit:2;ln;lset:9", "str", "[1, 2, 9]" },
    { "col:1,2,3;mklit:2;ln;lset:9;lset:8", "str", "[1, 2, 8]" },
    { "col:1,2,3;mklit:2;lrm", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit:2;ln;lrm", "str", "[1, 2]" },
    { "col:1,2,3;mklit:2;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit:2;ln;lp", "lnx", "3" },
    { "col:1,2,3;mklit:2;ln;ln;lp", "lpr", "!NoSuchElementException" },
    { "col:1,2,3;mklit:2;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1,2,3;mklit:3", "lidxn", "3" },
    { "col:1,2,3;mklit:3", "lidxp", "2" },
    { "col:1,2,3;mklit:3", "lhh", "false" },
    { "col:1,2,3;mklit:3", "lhp", "true" },
    { "col:1,2,3;mklit:3;ln", "lnx", "!NoSuchElementException" },
    { "col:1,2,3;mklit:3;lp", "lpr", "2" },
    { "col:1,2,3;mklit:3;ladd:9", "str", "[1, 2, 3, 9]" },
    { "col:1,2,3;mklit:3;ln;ladd:9", "str", "!NoSuchElementException" },
    { "col:1,2,3;mklit:3;ln;ladd:9", "lidxn", "!NoSuchElementException" },
    { "col:1,2,3;mklit:3;lset:9", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit:3;ln;lset:9", "str", "!NoSuchElementException" },
    { "col:1,2,3;mklit:3;ln;lset:9;lset:8", "str", "!NoSuchElementException" },
    { "col:1,2,3;mklit:3;lrm", "str", "!IllegalStateException" },
    { "col:1,2,3;mklit:3;ln;lrm", "str", "!NoSuchElementException" },
    { "col:1,2,3;mklit:3;ln;lrm;lrm", "str", "!NoSuchElementException" },
    { "col:1,2,3;mklit:3;ln;lp", "lnx", "!NoSuchElementException" },
    { "col:1,2,3;mklit:3;ln;ln;lp", "lpr", "!NoSuchElementException" },
    { "col:1,2,3;mklit:3;ln;a:9", "lnx", "!NoSuchElementException" },
    { "col:1,2,3;mklit:-1", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1", "lidxp", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1", "lhh", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1", "lhp", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;ln", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:-1;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9", "lidxp", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9", "lhh", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9", "lhp", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;ln", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mklit:9;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit", "lidxn", "0" },
    { "col:1,~,3;mklit", "lidxp", "-1" },
    { "col:1,~,3;mklit", "lhh", "true" },
    { "col:1,~,3;mklit", "lhp", "false" },
    { "col:1,~,3;mklit;ln", "lnx", "~" },
    { "col:1,~,3;mklit;lp", "lpr", "!NoSuchElementException" },
    { "col:1,~,3;mklit;ladd:9", "str", "[9, 1, null, 3]" },
    { "col:1,~,3;mklit;ln;ladd:9", "str", "[1, 9, null, 3]" },
    { "col:1,~,3;mklit;ln;ladd:9", "lidxn", "2" },
    { "col:1,~,3;mklit;lset:9", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit;ln;lset:9", "str", "[9, null, 3]" },
    { "col:1,~,3;mklit;ln;lset:9;lset:8", "str", "[8, null, 3]" },
    { "col:1,~,3;mklit;lrm", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit;ln;lrm", "str", "[null, 3]" },
    { "col:1,~,3;mklit;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit;ln;lp", "lnx", "1" },
    { "col:1,~,3;mklit;ln;ln;lp", "lpr", "1" },
    { "col:1,~,3;mklit;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1,~,3;mklit:0", "lidxn", "0" },
    { "col:1,~,3;mklit:0", "lidxp", "-1" },
    { "col:1,~,3;mklit:0", "lhh", "true" },
    { "col:1,~,3;mklit:0", "lhp", "false" },
    { "col:1,~,3;mklit:0;ln", "lnx", "~" },
    { "col:1,~,3;mklit:0;lp", "lpr", "!NoSuchElementException" },
    { "col:1,~,3;mklit:0;ladd:9", "str", "[9, 1, null, 3]" },
    { "col:1,~,3;mklit:0;ln;ladd:9", "str", "[1, 9, null, 3]" },
    { "col:1,~,3;mklit:0;ln;ladd:9", "lidxn", "2" },
    { "col:1,~,3;mklit:0;lset:9", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit:0;ln;lset:9", "str", "[9, null, 3]" },
    { "col:1,~,3;mklit:0;ln;lset:9;lset:8", "str", "[8, null, 3]" },
    { "col:1,~,3;mklit:0;lrm", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit:0;ln;lrm", "str", "[null, 3]" },
    { "col:1,~,3;mklit:0;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit:0;ln;lp", "lnx", "1" },
    { "col:1,~,3;mklit:0;ln;ln;lp", "lpr", "1" },
    { "col:1,~,3;mklit:0;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1,~,3;mklit:1", "lidxn", "1" },
    { "col:1,~,3;mklit:1", "lidxp", "0" },
    { "col:1,~,3;mklit:1", "lhh", "true" },
    { "col:1,~,3;mklit:1", "lhp", "true" },
    { "col:1,~,3;mklit:1;ln", "lnx", "3" },
    { "col:1,~,3;mklit:1;lp", "lpr", "!NoSuchElementException" },
    { "col:1,~,3;mklit:1;ladd:9", "str", "[1, 9, null, 3]" },
    { "col:1,~,3;mklit:1;ln;ladd:9", "str", "[1, null, 9, 3]" },
    { "col:1,~,3;mklit:1;ln;ladd:9", "lidxn", "3" },
    { "col:1,~,3;mklit:1;lset:9", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit:1;ln;lset:9", "str", "[1, 9, 3]" },
    { "col:1,~,3;mklit:1;ln;lset:9;lset:8", "str", "[1, 8, 3]" },
    { "col:1,~,3;mklit:1;lrm", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit:1;ln;lrm", "str", "[1, 3]" },
    { "col:1,~,3;mklit:1;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit:1;ln;lp", "lnx", "~" },
    { "col:1,~,3;mklit:1;ln;ln;lp", "lpr", "~" },
    { "col:1,~,3;mklit:1;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1,~,3;mklit:2", "lidxn", "2" },
    { "col:1,~,3;mklit:2", "lidxp", "1" },
    { "col:1,~,3;mklit:2", "lhh", "true" },
    { "col:1,~,3;mklit:2", "lhp", "true" },
    { "col:1,~,3;mklit:2;ln", "lnx", "!NoSuchElementException" },
    { "col:1,~,3;mklit:2;lp", "lpr", "1" },
    { "col:1,~,3;mklit:2;ladd:9", "str", "[1, null, 9, 3]" },
    { "col:1,~,3;mklit:2;ln;ladd:9", "str", "[1, null, 3, 9]" },
    { "col:1,~,3;mklit:2;ln;ladd:9", "lidxn", "4" },
    { "col:1,~,3;mklit:2;lset:9", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit:2;ln;lset:9", "str", "[1, null, 9]" },
    { "col:1,~,3;mklit:2;ln;lset:9;lset:8", "str", "[1, null, 8]" },
    { "col:1,~,3;mklit:2;lrm", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit:2;ln;lrm", "str", "[1, null]" },
    { "col:1,~,3;mklit:2;ln;lrm;lrm", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit:2;ln;lp", "lnx", "3" },
    { "col:1,~,3;mklit:2;ln;ln;lp", "lpr", "!NoSuchElementException" },
    { "col:1,~,3;mklit:2;ln;a:9", "lnx", "!ConcurrentModificationException" },
    { "col:1,~,3;mklit:3", "lidxn", "3" },
    { "col:1,~,3;mklit:3", "lidxp", "2" },
    { "col:1,~,3;mklit:3", "lhh", "false" },
    { "col:1,~,3;mklit:3", "lhp", "true" },
    { "col:1,~,3;mklit:3;ln", "lnx", "!NoSuchElementException" },
    { "col:1,~,3;mklit:3;lp", "lpr", "~" },
    { "col:1,~,3;mklit:3;ladd:9", "str", "[1, null, 3, 9]" },
    { "col:1,~,3;mklit:3;ln;ladd:9", "str", "!NoSuchElementException" },
    { "col:1,~,3;mklit:3;ln;ladd:9", "lidxn", "!NoSuchElementException" },
    { "col:1,~,3;mklit:3;lset:9", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit:3;ln;lset:9", "str", "!NoSuchElementException" },
    { "col:1,~,3;mklit:3;ln;lset:9;lset:8", "str", "!NoSuchElementException" },
    { "col:1,~,3;mklit:3;lrm", "str", "!IllegalStateException" },
    { "col:1,~,3;mklit:3;ln;lrm", "str", "!NoSuchElementException" },
    { "col:1,~,3;mklit:3;ln;lrm;lrm", "str", "!NoSuchElementException" },
    { "col:1,~,3;mklit:3;ln;lp", "lnx", "!NoSuchElementException" },
    { "col:1,~,3;mklit:3;ln;ln;lp", "lpr", "!NoSuchElementException" },
    { "col:1,~,3;mklit:3;ln;a:9", "lnx", "!NoSuchElementException" },
    { "col:1,~,3;mklit:-1", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1", "lidxp", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1", "lhh", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1", "lhp", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;ln", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:-1;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9", "lidxp", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9", "lhh", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9", "lhp", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;ln", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;ln;ladd:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;ln;ladd:9", "lidxn", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;ln;lset:9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;ln;lset:9;lset:8", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;ln;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;ln;lrm;lrm", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;ln;lp", "lnx", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;ln;ln;lp", "lpr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mklit:9;ln;a:9", "lnx", "!IndexOutOfBoundsException" },
    { "mk:0,0", "vstr", "[]" },
    { "mk:0,0", "vsize", "0" },
    { "mk:0,0", "vhash", "1" },
    { "mk:0,0", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:0,0", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:0,0", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:0,0", "vidx:1", "-1" },
    { "mk:0,0", "vidx:7", "-1" },
    { "mk:0,0", "vidx:~", "-1" },
    { "mk:0,1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,1", "vhash", "!IndexOutOfBoundsException" },
    { "mk:0,1", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:0,1", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:0,1", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:0,1", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:0,1", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:0,1", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:0,2", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2", "vhash", "!IndexOutOfBoundsException" },
    { "mk:0,2", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:0,2", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:0,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:0,2", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:0,2", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:0,2", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:1,2", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,2", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,2", "vhash", "!IndexOutOfBoundsException" },
    { "mk:1,2", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:1,2", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:1,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:1,2", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:1,2", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:1,2", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:1,3", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3", "vhash", "!IndexOutOfBoundsException" },
    { "mk:1,3", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:1,3", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:1,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:1,3", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:1,3", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:1,3", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:2,2", "vstr", "!IndexOutOfBoundsException" },
    { "mk:2,2", "vsize", "!IndexOutOfBoundsException" },
    { "mk:2,2", "vhash", "!IndexOutOfBoundsException" },
    { "mk:2,2", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:2,2", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:2,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:2,2", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:2,2", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:2,2", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:2,3", "vstr", "!IndexOutOfBoundsException" },
    { "mk:2,3", "vsize", "!IndexOutOfBoundsException" },
    { "mk:2,3", "vhash", "!IndexOutOfBoundsException" },
    { "mk:2,3", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:2,3", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:2,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:2,3", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:2,3", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:2,3", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:0,3", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3", "vhash", "!IndexOutOfBoundsException" },
    { "mk:0,3", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:0,3", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:0,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:0,3", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:0,3", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:0,3", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:0,5", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,5", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,5", "vhash", "!IndexOutOfBoundsException" },
    { "mk:0,5", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:0,5", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:0,5", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:0,5", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:0,5", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:0,5", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:0,6", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,6", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,6", "vhash", "!IndexOutOfBoundsException" },
    { "mk:0,6", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:0,6", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:0,6", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:0,6", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:0,6", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:0,6", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:1,1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,1", "vhash", "!IndexOutOfBoundsException" },
    { "mk:1,1", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:1,1", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:1,1", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:1,1", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:1,1", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:1,1", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:3,1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:3,1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:3,1", "vhash", "!IndexOutOfBoundsException" },
    { "mk:3,1", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:3,1", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:3,1", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:3,1", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:3,1", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:3,1", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:-1,2", "vstr", "!IndexOutOfBoundsException" },
    { "mk:-1,2", "vsize", "!IndexOutOfBoundsException" },
    { "mk:-1,2", "vhash", "!IndexOutOfBoundsException" },
    { "mk:-1,2", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:-1,2", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:-1,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:-1,2", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:-1,2", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:-1,2", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:0,-1", "vstr", "!IllegalArgumentException" },
    { "mk:0,-1", "vsize", "!IllegalArgumentException" },
    { "mk:0,-1", "vhash", "!IllegalArgumentException" },
    { "mk:0,-1", "vget:0", "!IllegalArgumentException" },
    { "mk:0,-1", "vget:1", "!IllegalArgumentException" },
    { "mk:0,-1", "vget:-1", "!IllegalArgumentException" },
    { "mk:0,-1", "vidx:1", "!IllegalArgumentException" },
    { "mk:0,-1", "vidx:7", "!IllegalArgumentException" },
    { "mk:0,-1", "vidx:~", "!IllegalArgumentException" },
    { "mk:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:2,9", "vhash", "!IndexOutOfBoundsException" },
    { "mk:2,9", "vget:0", "!IndexOutOfBoundsException" },
    { "mk:2,9", "vget:1", "!IndexOutOfBoundsException" },
    { "mk:2,9", "vget:-1", "!IndexOutOfBoundsException" },
    { "mk:2,9", "vidx:1", "!IndexOutOfBoundsException" },
    { "mk:2,9", "vidx:7", "!IndexOutOfBoundsException" },
    { "mk:2,9", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0", "vstr", "[]" },
    { "col:1;mk:0,0", "vsize", "0" },
    { "col:1;mk:0,0", "vhash", "1" },
    { "col:1;mk:0,0", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0", "vidx:1", "-1" },
    { "col:1;mk:0,0", "vidx:7", "-1" },
    { "col:1;mk:0,0", "vidx:~", "-1" },
    { "col:1;mk:0,1", "vstr", "[1]" },
    { "col:1;mk:0,1", "vsize", "1" },
    { "col:1;mk:0,1", "vhash", "32" },
    { "col:1;mk:0,1", "vget:0", "1" },
    { "col:1;mk:0,1", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,1", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,1", "vidx:1", "0" },
    { "col:1;mk:0,1", "vidx:7", "-1" },
    { "col:1;mk:0,1", "vidx:~", "-1" },
    { "col:1;mk:0,2", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2", "vhash", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,2", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,2", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,2", "vhash", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,2", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,2", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,2", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,2", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3", "vhash", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,2", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,2", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,2", "vhash", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,2", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,2", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,2", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,2", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,3", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,3", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,3", "vhash", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,3", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,3", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,3", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,3", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,3", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3", "vhash", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,5", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,5", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,5", "vhash", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,5", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,5", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,5", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,5", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,5", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,5", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,6", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,6", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,6", "vhash", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,6", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,6", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,6", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,6", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,6", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,6", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,1", "vstr", "[]" },
    { "col:1;mk:1,1", "vsize", "0" },
    { "col:1;mk:1,1", "vhash", "1" },
    { "col:1;mk:1,1", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,1", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,1", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,1", "vidx:1", "-1" },
    { "col:1;mk:1,1", "vidx:7", "-1" },
    { "col:1;mk:1,1", "vidx:~", "-1" },
    { "col:1;mk:3,1", "vstr", "!IllegalArgumentException" },
    { "col:1;mk:3,1", "vsize", "!IllegalArgumentException" },
    { "col:1;mk:3,1", "vhash", "!IllegalArgumentException" },
    { "col:1;mk:3,1", "vget:0", "!IllegalArgumentException" },
    { "col:1;mk:3,1", "vget:1", "!IllegalArgumentException" },
    { "col:1;mk:3,1", "vget:-1", "!IllegalArgumentException" },
    { "col:1;mk:3,1", "vidx:1", "!IllegalArgumentException" },
    { "col:1;mk:3,1", "vidx:7", "!IllegalArgumentException" },
    { "col:1;mk:3,1", "vidx:~", "!IllegalArgumentException" },
    { "col:1;mk:-1,2", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:-1,2", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:-1,2", "vhash", "!IndexOutOfBoundsException" },
    { "col:1;mk:-1,2", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:-1,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:-1,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:-1,2", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:-1,2", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1;mk:-1,2", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,-1", "vstr", "!IllegalArgumentException" },
    { "col:1;mk:0,-1", "vsize", "!IllegalArgumentException" },
    { "col:1;mk:0,-1", "vhash", "!IllegalArgumentException" },
    { "col:1;mk:0,-1", "vget:0", "!IllegalArgumentException" },
    { "col:1;mk:0,-1", "vget:1", "!IllegalArgumentException" },
    { "col:1;mk:0,-1", "vget:-1", "!IllegalArgumentException" },
    { "col:1;mk:0,-1", "vidx:1", "!IllegalArgumentException" },
    { "col:1;mk:0,-1", "vidx:7", "!IllegalArgumentException" },
    { "col:1;mk:0,-1", "vidx:~", "!IllegalArgumentException" },
    { "col:1;mk:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,9", "vhash", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,9", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,9", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,9", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,9", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,9", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1;mk:2,9", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0", "vstr", "[]" },
    { "col:1,2,3;mk:0,0", "vsize", "0" },
    { "col:1,2,3;mk:0,0", "vhash", "1" },
    { "col:1,2,3;mk:0,0", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0", "vidx:1", "-1" },
    { "col:1,2,3;mk:0,0", "vidx:7", "-1" },
    { "col:1,2,3;mk:0,0", "vidx:~", "-1" },
    { "col:1,2,3;mk:0,1", "vstr", "[1]" },
    { "col:1,2,3;mk:0,1", "vsize", "1" },
    { "col:1,2,3;mk:0,1", "vhash", "32" },
    { "col:1,2,3;mk:0,1", "vget:0", "1" },
    { "col:1,2,3;mk:0,1", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,1", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,1", "vidx:1", "0" },
    { "col:1,2,3;mk:0,1", "vidx:7", "-1" },
    { "col:1,2,3;mk:0,1", "vidx:~", "-1" },
    { "col:1,2,3;mk:0,2", "vstr", "[1, 2]" },
    { "col:1,2,3;mk:0,2", "vsize", "2" },
    { "col:1,2,3;mk:0,2", "vhash", "994" },
    { "col:1,2,3;mk:0,2", "vget:0", "1" },
    { "col:1,2,3;mk:0,2", "vget:1", "2" },
    { "col:1,2,3;mk:0,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2", "vidx:1", "0" },
    { "col:1,2,3;mk:0,2", "vidx:7", "-1" },
    { "col:1,2,3;mk:0,2", "vidx:~", "-1" },
    { "col:1,2,3;mk:1,2", "vstr", "[2]" },
    { "col:1,2,3;mk:1,2", "vsize", "1" },
    { "col:1,2,3;mk:1,2", "vhash", "33" },
    { "col:1,2,3;mk:1,2", "vget:0", "2" },
    { "col:1,2,3;mk:1,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,2", "vidx:1", "-1" },
    { "col:1,2,3;mk:1,2", "vidx:7", "-1" },
    { "col:1,2,3;mk:1,2", "vidx:~", "-1" },
    { "col:1,2,3;mk:1,3", "vstr", "[2, 3]" },
    { "col:1,2,3;mk:1,3", "vsize", "2" },
    { "col:1,2,3;mk:1,3", "vhash", "1026" },
    { "col:1,2,3;mk:1,3", "vget:0", "2" },
    { "col:1,2,3;mk:1,3", "vget:1", "3" },
    { "col:1,2,3;mk:1,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3", "vidx:1", "-1" },
    { "col:1,2,3;mk:1,3", "vidx:7", "-1" },
    { "col:1,2,3;mk:1,3", "vidx:~", "-1" },
    { "col:1,2,3;mk:2,2", "vstr", "[]" },
    { "col:1,2,3;mk:2,2", "vsize", "0" },
    { "col:1,2,3;mk:2,2", "vhash", "1" },
    { "col:1,2,3;mk:2,2", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,2", "vidx:1", "-1" },
    { "col:1,2,3;mk:2,2", "vidx:7", "-1" },
    { "col:1,2,3;mk:2,2", "vidx:~", "-1" },
    { "col:1,2,3;mk:2,3", "vstr", "[3]" },
    { "col:1,2,3;mk:2,3", "vsize", "1" },
    { "col:1,2,3;mk:2,3", "vhash", "34" },
    { "col:1,2,3;mk:2,3", "vget:0", "3" },
    { "col:1,2,3;mk:2,3", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,3", "vidx:1", "-1" },
    { "col:1,2,3;mk:2,3", "vidx:7", "-1" },
    { "col:1,2,3;mk:2,3", "vidx:~", "-1" },
    { "col:1,2,3;mk:0,3", "vstr", "[1, 2, 3]" },
    { "col:1,2,3;mk:0,3", "vsize", "3" },
    { "col:1,2,3;mk:0,3", "vhash", "30817" },
    { "col:1,2,3;mk:0,3", "vget:0", "1" },
    { "col:1,2,3;mk:0,3", "vget:1", "2" },
    { "col:1,2,3;mk:0,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,3", "vidx:1", "0" },
    { "col:1,2,3;mk:0,3", "vidx:7", "-1" },
    { "col:1,2,3;mk:0,3", "vidx:~", "-1" },
    { "col:1,2,3;mk:0,5", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,5", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,5", "vhash", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,5", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,5", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,5", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,5", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,5", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,5", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,6", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,6", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,6", "vhash", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,6", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,6", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,6", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,6", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,6", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,6", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,1", "vstr", "[]" },
    { "col:1,2,3;mk:1,1", "vsize", "0" },
    { "col:1,2,3;mk:1,1", "vhash", "1" },
    { "col:1,2,3;mk:1,1", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,1", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,1", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,1", "vidx:1", "-1" },
    { "col:1,2,3;mk:1,1", "vidx:7", "-1" },
    { "col:1,2,3;mk:1,1", "vidx:~", "-1" },
    { "col:1,2,3;mk:3,1", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3;mk:3,1", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3;mk:3,1", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3;mk:3,1", "vget:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:3,1", "vget:1", "!IllegalArgumentException" },
    { "col:1,2,3;mk:3,1", "vget:-1", "!IllegalArgumentException" },
    { "col:1,2,3;mk:3,1", "vidx:1", "!IllegalArgumentException" },
    { "col:1,2,3;mk:3,1", "vidx:7", "!IllegalArgumentException" },
    { "col:1,2,3;mk:3,1", "vidx:~", "!IllegalArgumentException" },
    { "col:1,2,3;mk:-1,2", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:-1,2", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:-1,2", "vhash", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:-1,2", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:-1,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:-1,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:-1,2", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:-1,2", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:-1,2", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,-1", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3;mk:0,-1", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3;mk:0,-1", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3;mk:0,-1", "vget:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:0,-1", "vget:1", "!IllegalArgumentException" },
    { "col:1,2,3;mk:0,-1", "vget:-1", "!IllegalArgumentException" },
    { "col:1,2,3;mk:0,-1", "vidx:1", "!IllegalArgumentException" },
    { "col:1,2,3;mk:0,-1", "vidx:7", "!IllegalArgumentException" },
    { "col:1,2,3;mk:0,-1", "vidx:~", "!IllegalArgumentException" },
    { "col:1,2,3;mk:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,9", "vhash", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,9", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,9", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,9", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,9", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,9", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:2,9", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:0,0", "vsize", "0" },
    { "col:1,2,3,4,5;mk:0,0", "vhash", "1" },
    { "col:1,2,3,4,5;mk:0,0", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0", "vidx:1", "-1" },
    { "col:1,2,3,4,5;mk:0,0", "vidx:7", "-1" },
    { "col:1,2,3,4,5;mk:0,0", "vidx:~", "-1" },
    { "col:1,2,3,4,5;mk:0,1", "vstr", "[1]" },
    { "col:1,2,3,4,5;mk:0,1", "vsize", "1" },
    { "col:1,2,3,4,5;mk:0,1", "vhash", "32" },
    { "col:1,2,3,4,5;mk:0,1", "vget:0", "1" },
    { "col:1,2,3,4,5;mk:0,1", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,1", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,1", "vidx:1", "0" },
    { "col:1,2,3,4,5;mk:0,1", "vidx:7", "-1" },
    { "col:1,2,3,4,5;mk:0,1", "vidx:~", "-1" },
    { "col:1,2,3,4,5;mk:0,2", "vstr", "[1, 2]" },
    { "col:1,2,3,4,5;mk:0,2", "vsize", "2" },
    { "col:1,2,3,4,5;mk:0,2", "vhash", "994" },
    { "col:1,2,3,4,5;mk:0,2", "vget:0", "1" },
    { "col:1,2,3,4,5;mk:0,2", "vget:1", "2" },
    { "col:1,2,3,4,5;mk:0,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2", "vidx:1", "0" },
    { "col:1,2,3,4,5;mk:0,2", "vidx:7", "-1" },
    { "col:1,2,3,4,5;mk:0,2", "vidx:~", "-1" },
    { "col:1,2,3,4,5;mk:1,2", "vstr", "[2]" },
    { "col:1,2,3,4,5;mk:1,2", "vsize", "1" },
    { "col:1,2,3,4,5;mk:1,2", "vhash", "33" },
    { "col:1,2,3,4,5;mk:1,2", "vget:0", "2" },
    { "col:1,2,3,4,5;mk:1,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,2", "vidx:1", "-1" },
    { "col:1,2,3,4,5;mk:1,2", "vidx:7", "-1" },
    { "col:1,2,3,4,5;mk:1,2", "vidx:~", "-1" },
    { "col:1,2,3,4,5;mk:1,3", "vstr", "[2, 3]" },
    { "col:1,2,3,4,5;mk:1,3", "vsize", "2" },
    { "col:1,2,3,4,5;mk:1,3", "vhash", "1026" },
    { "col:1,2,3,4,5;mk:1,3", "vget:0", "2" },
    { "col:1,2,3,4,5;mk:1,3", "vget:1", "3" },
    { "col:1,2,3,4,5;mk:1,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3", "vidx:1", "-1" },
    { "col:1,2,3,4,5;mk:1,3", "vidx:7", "-1" },
    { "col:1,2,3,4,5;mk:1,3", "vidx:~", "-1" },
    { "col:1,2,3,4,5;mk:2,2", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:2,2", "vsize", "0" },
    { "col:1,2,3,4,5;mk:2,2", "vhash", "1" },
    { "col:1,2,3,4,5;mk:2,2", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,2", "vidx:1", "-1" },
    { "col:1,2,3,4,5;mk:2,2", "vidx:7", "-1" },
    { "col:1,2,3,4,5;mk:2,2", "vidx:~", "-1" },
    { "col:1,2,3,4,5;mk:2,3", "vstr", "[3]" },
    { "col:1,2,3,4,5;mk:2,3", "vsize", "1" },
    { "col:1,2,3,4,5;mk:2,3", "vhash", "34" },
    { "col:1,2,3,4,5;mk:2,3", "vget:0", "3" },
    { "col:1,2,3,4,5;mk:2,3", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,3", "vidx:1", "-1" },
    { "col:1,2,3,4,5;mk:2,3", "vidx:7", "-1" },
    { "col:1,2,3,4,5;mk:2,3", "vidx:~", "-1" },
    { "col:1,2,3,4,5;mk:0,3", "vstr", "[1, 2, 3]" },
    { "col:1,2,3,4,5;mk:0,3", "vsize", "3" },
    { "col:1,2,3,4,5;mk:0,3", "vhash", "30817" },
    { "col:1,2,3,4,5;mk:0,3", "vget:0", "1" },
    { "col:1,2,3,4,5;mk:0,3", "vget:1", "2" },
    { "col:1,2,3,4,5;mk:0,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,3", "vidx:1", "0" },
    { "col:1,2,3,4,5;mk:0,3", "vidx:7", "-1" },
    { "col:1,2,3,4,5;mk:0,3", "vidx:~", "-1" },
    { "col:1,2,3,4,5;mk:0,5", "vstr", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,5", "vsize", "5" },
    { "col:1,2,3,4,5;mk:0,5", "vhash", "29615266" },
    { "col:1,2,3,4,5;mk:0,5", "vget:0", "1" },
    { "col:1,2,3,4,5;mk:0,5", "vget:1", "2" },
    { "col:1,2,3,4,5;mk:0,5", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,5", "vidx:1", "0" },
    { "col:1,2,3,4,5;mk:0,5", "vidx:7", "-1" },
    { "col:1,2,3,4,5;mk:0,5", "vidx:~", "-1" },
    { "col:1,2,3,4,5;mk:0,6", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,6", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,6", "vhash", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,6", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,6", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,6", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,6", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,6", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,6", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,1", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:1,1", "vsize", "0" },
    { "col:1,2,3,4,5;mk:1,1", "vhash", "1" },
    { "col:1,2,3,4,5;mk:1,1", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,1", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,1", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,1", "vidx:1", "-1" },
    { "col:1,2,3,4,5;mk:1,1", "vidx:7", "-1" },
    { "col:1,2,3,4,5;mk:1,1", "vidx:~", "-1" },
    { "col:1,2,3,4,5;mk:3,1", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:3,1", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:3,1", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:3,1", "vget:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:3,1", "vget:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:3,1", "vget:-1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:3,1", "vidx:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:3,1", "vidx:7", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:3,1", "vidx:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:-1,2", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:-1,2", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:-1,2", "vhash", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:-1,2", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:-1,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:-1,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:-1,2", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:-1,2", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:-1,2", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,-1", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:0,-1", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:0,-1", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:0,-1", "vget:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:0,-1", "vget:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:0,-1", "vget:-1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:0,-1", "vidx:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:0,-1", "vidx:7", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:0,-1", "vidx:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,9", "vhash", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,9", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,9", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,9", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,9", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,9", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:2,9", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0", "vstr", "[]" },
    { "col:1,~,3;mk:0,0", "vsize", "0" },
    { "col:1,~,3;mk:0,0", "vhash", "1" },
    { "col:1,~,3;mk:0,0", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0", "vidx:1", "-1" },
    { "col:1,~,3;mk:0,0", "vidx:7", "-1" },
    { "col:1,~,3;mk:0,0", "vidx:~", "-1" },
    { "col:1,~,3;mk:0,1", "vstr", "[1]" },
    { "col:1,~,3;mk:0,1", "vsize", "1" },
    { "col:1,~,3;mk:0,1", "vhash", "32" },
    { "col:1,~,3;mk:0,1", "vget:0", "1" },
    { "col:1,~,3;mk:0,1", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,1", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,1", "vidx:1", "0" },
    { "col:1,~,3;mk:0,1", "vidx:7", "-1" },
    { "col:1,~,3;mk:0,1", "vidx:~", "-1" },
    { "col:1,~,3;mk:0,2", "vstr", "[1, null]" },
    { "col:1,~,3;mk:0,2", "vsize", "2" },
    { "col:1,~,3;mk:0,2", "vhash", "992" },
    { "col:1,~,3;mk:0,2", "vget:0", "1" },
    { "col:1,~,3;mk:0,2", "vget:1", "~" },
    { "col:1,~,3;mk:0,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2", "vidx:1", "0" },
    { "col:1,~,3;mk:0,2", "vidx:7", "-1" },
    { "col:1,~,3;mk:0,2", "vidx:~", "1" },
    { "col:1,~,3;mk:1,2", "vstr", "[null]" },
    { "col:1,~,3;mk:1,2", "vsize", "1" },
    { "col:1,~,3;mk:1,2", "vhash", "31" },
    { "col:1,~,3;mk:1,2", "vget:0", "~" },
    { "col:1,~,3;mk:1,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,2", "vidx:1", "-1" },
    { "col:1,~,3;mk:1,2", "vidx:7", "-1" },
    { "col:1,~,3;mk:1,2", "vidx:~", "0" },
    { "col:1,~,3;mk:1,3", "vstr", "[null, 3]" },
    { "col:1,~,3;mk:1,3", "vsize", "2" },
    { "col:1,~,3;mk:1,3", "vhash", "964" },
    { "col:1,~,3;mk:1,3", "vget:0", "~" },
    { "col:1,~,3;mk:1,3", "vget:1", "3" },
    { "col:1,~,3;mk:1,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3", "vidx:1", "-1" },
    { "col:1,~,3;mk:1,3", "vidx:7", "-1" },
    { "col:1,~,3;mk:1,3", "vidx:~", "0" },
    { "col:1,~,3;mk:2,2", "vstr", "[]" },
    { "col:1,~,3;mk:2,2", "vsize", "0" },
    { "col:1,~,3;mk:2,2", "vhash", "1" },
    { "col:1,~,3;mk:2,2", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,2", "vidx:1", "-1" },
    { "col:1,~,3;mk:2,2", "vidx:7", "-1" },
    { "col:1,~,3;mk:2,2", "vidx:~", "-1" },
    { "col:1,~,3;mk:2,3", "vstr", "[3]" },
    { "col:1,~,3;mk:2,3", "vsize", "1" },
    { "col:1,~,3;mk:2,3", "vhash", "34" },
    { "col:1,~,3;mk:2,3", "vget:0", "3" },
    { "col:1,~,3;mk:2,3", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,3", "vidx:1", "-1" },
    { "col:1,~,3;mk:2,3", "vidx:7", "-1" },
    { "col:1,~,3;mk:2,3", "vidx:~", "-1" },
    { "col:1,~,3;mk:0,3", "vstr", "[1, null, 3]" },
    { "col:1,~,3;mk:0,3", "vsize", "3" },
    { "col:1,~,3;mk:0,3", "vhash", "30755" },
    { "col:1,~,3;mk:0,3", "vget:0", "1" },
    { "col:1,~,3;mk:0,3", "vget:1", "~" },
    { "col:1,~,3;mk:0,3", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,3", "vidx:1", "0" },
    { "col:1,~,3;mk:0,3", "vidx:7", "-1" },
    { "col:1,~,3;mk:0,3", "vidx:~", "1" },
    { "col:1,~,3;mk:0,5", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,5", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,5", "vhash", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,5", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,5", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,5", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,5", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,5", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,5", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,6", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,6", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,6", "vhash", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,6", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,6", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,6", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,6", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,6", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,6", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,1", "vstr", "[]" },
    { "col:1,~,3;mk:1,1", "vsize", "0" },
    { "col:1,~,3;mk:1,1", "vhash", "1" },
    { "col:1,~,3;mk:1,1", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,1", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,1", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,1", "vidx:1", "-1" },
    { "col:1,~,3;mk:1,1", "vidx:7", "-1" },
    { "col:1,~,3;mk:1,1", "vidx:~", "-1" },
    { "col:1,~,3;mk:3,1", "vstr", "!IllegalArgumentException" },
    { "col:1,~,3;mk:3,1", "vsize", "!IllegalArgumentException" },
    { "col:1,~,3;mk:3,1", "vhash", "!IllegalArgumentException" },
    { "col:1,~,3;mk:3,1", "vget:0", "!IllegalArgumentException" },
    { "col:1,~,3;mk:3,1", "vget:1", "!IllegalArgumentException" },
    { "col:1,~,3;mk:3,1", "vget:-1", "!IllegalArgumentException" },
    { "col:1,~,3;mk:3,1", "vidx:1", "!IllegalArgumentException" },
    { "col:1,~,3;mk:3,1", "vidx:7", "!IllegalArgumentException" },
    { "col:1,~,3;mk:3,1", "vidx:~", "!IllegalArgumentException" },
    { "col:1,~,3;mk:-1,2", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:-1,2", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:-1,2", "vhash", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:-1,2", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:-1,2", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:-1,2", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:-1,2", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:-1,2", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:-1,2", "vidx:~", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,-1", "vstr", "!IllegalArgumentException" },
    { "col:1,~,3;mk:0,-1", "vsize", "!IllegalArgumentException" },
    { "col:1,~,3;mk:0,-1", "vhash", "!IllegalArgumentException" },
    { "col:1,~,3;mk:0,-1", "vget:0", "!IllegalArgumentException" },
    { "col:1,~,3;mk:0,-1", "vget:1", "!IllegalArgumentException" },
    { "col:1,~,3;mk:0,-1", "vget:-1", "!IllegalArgumentException" },
    { "col:1,~,3;mk:0,-1", "vidx:1", "!IllegalArgumentException" },
    { "col:1,~,3;mk:0,-1", "vidx:7", "!IllegalArgumentException" },
    { "col:1,~,3;mk:0,-1", "vidx:~", "!IllegalArgumentException" },
    { "col:1,~,3;mk:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,9", "vhash", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,9", "vget:0", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,9", "vget:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,9", "vget:-1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,9", "vidx:1", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,9", "vidx:7", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:2,9", "vidx:~", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:a:9", "str", "[9]" },
    { "mk:0,0;vo:a:9", "vstr", "[9]" },
    { "mk:0,0;vo:a:9", "vsize", "1" },
    { "mk:0,0;vo:ai:0,9", "str", "[9]" },
    { "mk:0,0;vo:ai:0,9", "vstr", "[9]" },
    { "mk:0,0;vo:ai:0,9", "vsize", "1" },
    { "mk:0,0;vo:ai:1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:ai:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:ai:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:ai:2,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:ai:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:ai:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:rmi:0", "str", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:rmi:0", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:rmi:0", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:rmi:1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:rmi:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:rmi:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,0;vo:rmo:1", "str", "[]" },
    { "mk:0,0;vo:rmo:1", "vstr", "[]" },
    { "mk:0,0;vo:rmo:1", "vsize", "0" },
    { "mk:0,0;vo:rmo:7", "str", "[]" },
    { "mk:0,0;vo:rmo:7", "vstr", "[]" },
    { "mk:0,0;vo:rmo:7", "vsize", "0" },
    { "mk:0,0;vo:cl", "str", "[]" },
    { "mk:0,0;vo:cl", "vstr", "[]" },
    { "mk:0,0;vo:cl", "vsize", "0" },
    { "mk:0,0;vo:aa:8,9", "str", "[8, 9]" },
    { "mk:0,0;vo:aa:8,9", "vstr", "[8, 9]" },
    { "mk:0,0;vo:aa:8,9", "vsize", "2" },
    { "mk:0,0;vo:aai:0,8", "str", "[8]" },
    { "mk:0,0;vo:aai:0,8", "vstr", "[8]" },
    { "mk:0,0;vo:aai:0,8", "vsize", "1" },
    { "mk:0,0;vo:rt:1", "str", "[]" },
    { "mk:0,0;vo:rt:1", "vstr", "[]" },
    { "mk:0,0;vo:rt:1", "vsize", "0" },
    { "mk:0,0;vo:rma:1", "str", "[]" },
    { "mk:0,0;vo:rma:1", "vstr", "[]" },
    { "mk:0,0;vo:rma:1", "vsize", "0" },
    { "mk:0,2;vo:a:9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:a:9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:a:9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:0,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:2,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmi:0", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmi:0", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmi:0", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmi:1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmi:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmi:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmo:1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmo:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmo:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmo:7", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmo:7", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rmo:7", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:cl", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:cl", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:cl", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:aa:8,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:aa:8,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:aa:8,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:aai:0,8", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:aai:0,8", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:aai:0,8", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rt:1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rt:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rt:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rma:1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rma:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,2;vo:rma:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:a:9", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:a:9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:a:9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:0,9", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:2,9", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmi:0", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmi:0", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmi:0", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmi:1", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmi:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmi:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmo:1", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmo:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmo:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmo:7", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmo:7", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rmo:7", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:cl", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:cl", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:cl", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:aa:8,9", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:aa:8,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:aa:8,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:aai:0,8", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:aai:0,8", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:aai:0,8", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rt:1", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rt:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rt:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rma:1", "str", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rma:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:1,3;vo:rma:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:a:9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:a:9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:a:9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:0,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:2,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmi:0", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmi:0", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmi:0", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmi:1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmi:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmi:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmo:1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmo:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmo:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmo:7", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmo:7", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rmo:7", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:cl", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:cl", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:cl", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:aa:8,9", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:aa:8,9", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:aa:8,9", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:aai:0,8", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:aai:0,8", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:aai:0,8", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rt:1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rt:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rt:1", "vsize", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rma:1", "str", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rma:1", "vstr", "!IndexOutOfBoundsException" },
    { "mk:0,3;vo:rma:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:a:9", "str", "[9, 1]" },
    { "col:1;mk:0,0;vo:a:9", "vstr", "[9]" },
    { "col:1;mk:0,0;vo:a:9", "vsize", "1" },
    { "col:1;mk:0,0;vo:ai:0,9", "str", "[9, 1]" },
    { "col:1;mk:0,0;vo:ai:0,9", "vstr", "[9]" },
    { "col:1;mk:0,0;vo:ai:0,9", "vsize", "1" },
    { "col:1;mk:0,0;vo:ai:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:ai:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:ai:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:ai:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:ai:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:ai:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:rmi:0", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:rmi:0", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:rmi:0", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:rmi:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:rmi:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:rmi:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,0;vo:rmo:1", "str", "[1]" },
    { "col:1;mk:0,0;vo:rmo:1", "vstr", "[]" },
    { "col:1;mk:0,0;vo:rmo:1", "vsize", "0" },
    { "col:1;mk:0,0;vo:rmo:7", "str", "[1]" },
    { "col:1;mk:0,0;vo:rmo:7", "vstr", "[]" },
    { "col:1;mk:0,0;vo:rmo:7", "vsize", "0" },
    { "col:1;mk:0,0;vo:cl", "str", "[1]" },
    { "col:1;mk:0,0;vo:cl", "vstr", "[]" },
    { "col:1;mk:0,0;vo:cl", "vsize", "0" },
    { "col:1;mk:0,0;vo:aa:8,9", "str", "[8, 9, 1]" },
    { "col:1;mk:0,0;vo:aa:8,9", "vstr", "[8, 9]" },
    { "col:1;mk:0,0;vo:aa:8,9", "vsize", "2" },
    { "col:1;mk:0,0;vo:aai:0,8", "str", "[8, 1]" },
    { "col:1;mk:0,0;vo:aai:0,8", "vstr", "[8]" },
    { "col:1;mk:0,0;vo:aai:0,8", "vsize", "1" },
    { "col:1;mk:0,0;vo:rt:1", "str", "[1]" },
    { "col:1;mk:0,0;vo:rt:1", "vstr", "[]" },
    { "col:1;mk:0,0;vo:rt:1", "vsize", "0" },
    { "col:1;mk:0,0;vo:rma:1", "str", "[1]" },
    { "col:1;mk:0,0;vo:rma:1", "vstr", "[]" },
    { "col:1;mk:0,0;vo:rma:1", "vsize", "0" },
    { "col:1;mk:0,2;vo:a:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:a:9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:a:9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:0,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmi:0", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmi:0", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmi:0", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmi:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmi:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmi:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmo:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmo:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmo:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmo:7", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmo:7", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rmo:7", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:cl", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:cl", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:cl", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:aa:8,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:aa:8,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:aa:8,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:aai:0,8", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:aai:0,8", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:aai:0,8", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rt:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rt:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rt:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rma:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rma:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,2;vo:rma:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:a:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:a:9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:a:9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:0,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmi:0", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmi:0", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmi:0", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmi:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmi:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmi:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmo:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmo:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmo:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmo:7", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmo:7", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rmo:7", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:cl", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:cl", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:cl", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:aa:8,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:aa:8,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:aa:8,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:aai:0,8", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:aai:0,8", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:aai:0,8", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rt:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rt:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rt:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rma:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rma:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:1,3;vo:rma:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:a:9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:a:9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:a:9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:0,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmi:0", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmi:0", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmi:0", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmi:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmi:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmi:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmo:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmo:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmo:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmo:7", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmo:7", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rmo:7", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:cl", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:cl", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:cl", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:aa:8,9", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:aa:8,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:aa:8,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:aai:0,8", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:aai:0,8", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:aai:0,8", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rt:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rt:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rt:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rma:1", "str", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rma:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1;mk:0,3;vo:rma:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:a:9", "str", "[9, 1, 2, 3]" },
    { "col:1,2,3;mk:0,0;vo:a:9", "vstr", "[9]" },
    { "col:1,2,3;mk:0,0;vo:a:9", "vsize", "1" },
    { "col:1,2,3;mk:0,0;vo:ai:0,9", "str", "[9, 1, 2, 3]" },
    { "col:1,2,3;mk:0,0;vo:ai:0,9", "vstr", "[9]" },
    { "col:1,2,3;mk:0,0;vo:ai:0,9", "vsize", "1" },
    { "col:1,2,3;mk:0,0;vo:ai:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:ai:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:ai:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:ai:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:ai:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:ai:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:rmi:0", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:rmi:0", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:rmi:0", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:rmi:1", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:rmi:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:rmi:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,0;vo:rmo:1", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:0,0;vo:rmo:1", "vstr", "[]" },
    { "col:1,2,3;mk:0,0;vo:rmo:1", "vsize", "0" },
    { "col:1,2,3;mk:0,0;vo:rmo:7", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:0,0;vo:rmo:7", "vstr", "[]" },
    { "col:1,2,3;mk:0,0;vo:rmo:7", "vsize", "0" },
    { "col:1,2,3;mk:0,0;vo:cl", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:0,0;vo:cl", "vstr", "[]" },
    { "col:1,2,3;mk:0,0;vo:cl", "vsize", "0" },
    { "col:1,2,3;mk:0,0;vo:aa:8,9", "str", "[8, 9, 1, 2, 3]" },
    { "col:1,2,3;mk:0,0;vo:aa:8,9", "vstr", "[8, 9]" },
    { "col:1,2,3;mk:0,0;vo:aa:8,9", "vsize", "2" },
    { "col:1,2,3;mk:0,0;vo:aai:0,8", "str", "[8, 1, 2, 3]" },
    { "col:1,2,3;mk:0,0;vo:aai:0,8", "vstr", "[8]" },
    { "col:1,2,3;mk:0,0;vo:aai:0,8", "vsize", "1" },
    { "col:1,2,3;mk:0,0;vo:rt:1", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:0,0;vo:rt:1", "vstr", "[]" },
    { "col:1,2,3;mk:0,0;vo:rt:1", "vsize", "0" },
    { "col:1,2,3;mk:0,0;vo:rma:1", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:0,0;vo:rma:1", "vstr", "[]" },
    { "col:1,2,3;mk:0,0;vo:rma:1", "vsize", "0" },
    { "col:1,2,3;mk:0,2;vo:a:9", "str", "[1, 2, 9, 3]" },
    { "col:1,2,3;mk:0,2;vo:a:9", "vstr", "[1, 2, 9]" },
    { "col:1,2,3;mk:0,2;vo:a:9", "vsize", "3" },
    { "col:1,2,3;mk:0,2;vo:ai:0,9", "str", "[9, 1, 2, 3]" },
    { "col:1,2,3;mk:0,2;vo:ai:0,9", "vstr", "[9, 1, 2]" },
    { "col:1,2,3;mk:0,2;vo:ai:0,9", "vsize", "3" },
    { "col:1,2,3;mk:0,2;vo:ai:1,9", "str", "[1, 9, 2, 3]" },
    { "col:1,2,3;mk:0,2;vo:ai:1,9", "vstr", "[1, 9, 2]" },
    { "col:1,2,3;mk:0,2;vo:ai:1,9", "vsize", "3" },
    { "col:1,2,3;mk:0,2;vo:ai:2,9", "str", "[1, 2, 9, 3]" },
    { "col:1,2,3;mk:0,2;vo:ai:2,9", "vstr", "[1, 2, 9]" },
    { "col:1,2,3;mk:0,2;vo:ai:2,9", "vsize", "3" },
    { "col:1,2,3;mk:0,2;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:s:0,9", "str", "[9, 2, 3]" },
    { "col:1,2,3;mk:0,2;vo:s:0,9", "vstr", "[9, 2]" },
    { "col:1,2,3;mk:0,2;vo:s:0,9", "vsize", "2" },
    { "col:1,2,3;mk:0,2;vo:s:1,9", "str", "[1, 9, 3]" },
    { "col:1,2,3;mk:0,2;vo:s:1,9", "vstr", "[1, 9]" },
    { "col:1,2,3;mk:0,2;vo:s:1,9", "vsize", "2" },
    { "col:1,2,3;mk:0,2;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:rmi:0", "str", "[2, 3]" },
    { "col:1,2,3;mk:0,2;vo:rmi:0", "vstr", "[2]" },
    { "col:1,2,3;mk:0,2;vo:rmi:0", "vsize", "1" },
    { "col:1,2,3;mk:0,2;vo:rmi:1", "str", "[1, 3]" },
    { "col:1,2,3;mk:0,2;vo:rmi:1", "vstr", "[1]" },
    { "col:1,2,3;mk:0,2;vo:rmi:1", "vsize", "1" },
    { "col:1,2,3;mk:0,2;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,2;vo:rmo:1", "str", "[2, 3]" },
    { "col:1,2,3;mk:0,2;vo:rmo:1", "vstr", "[2]" },
    { "col:1,2,3;mk:0,2;vo:rmo:1", "vsize", "1" },
    { "col:1,2,3;mk:0,2;vo:rmo:7", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:0,2;vo:rmo:7", "vstr", "[1, 2]" },
    { "col:1,2,3;mk:0,2;vo:rmo:7", "vsize", "2" },
    { "col:1,2,3;mk:0,2;vo:cl", "str", "[3]" },
    { "col:1,2,3;mk:0,2;vo:cl", "vstr", "[]" },
    { "col:1,2,3;mk:0,2;vo:cl", "vsize", "0" },
    { "col:1,2,3;mk:0,2;vo:aa:8,9", "str", "[1, 2, 8, 9, 3]" },
    { "col:1,2,3;mk:0,2;vo:aa:8,9", "vstr", "[1, 2, 8, 9]" },
    { "col:1,2,3;mk:0,2;vo:aa:8,9", "vsize", "4" },
    { "col:1,2,3;mk:0,2;vo:aai:0,8", "str", "[8, 1, 2, 3]" },
    { "col:1,2,3;mk:0,2;vo:aai:0,8", "vstr", "[8, 1, 2]" },
    { "col:1,2,3;mk:0,2;vo:aai:0,8", "vsize", "3" },
    { "col:1,2,3;mk:0,2;vo:rt:1", "str", "[1, 3]" },
    { "col:1,2,3;mk:0,2;vo:rt:1", "vstr", "[1]" },
    { "col:1,2,3;mk:0,2;vo:rt:1", "vsize", "1" },
    { "col:1,2,3;mk:0,2;vo:rma:1", "str", "[2, 3]" },
    { "col:1,2,3;mk:0,2;vo:rma:1", "vstr", "[2]" },
    { "col:1,2,3;mk:0,2;vo:rma:1", "vsize", "1" },
    { "col:1,2,3;mk:1,3;vo:a:9", "str", "[1, 2, 3, 9]" },
    { "col:1,2,3;mk:1,3;vo:a:9", "vstr", "[2, 3, 9]" },
    { "col:1,2,3;mk:1,3;vo:a:9", "vsize", "3" },
    { "col:1,2,3;mk:1,3;vo:ai:0,9", "str", "[1, 9, 2, 3]" },
    { "col:1,2,3;mk:1,3;vo:ai:0,9", "vstr", "[9, 2, 3]" },
    { "col:1,2,3;mk:1,3;vo:ai:0,9", "vsize", "3" },
    { "col:1,2,3;mk:1,3;vo:ai:1,9", "str", "[1, 2, 9, 3]" },
    { "col:1,2,3;mk:1,3;vo:ai:1,9", "vstr", "[2, 9, 3]" },
    { "col:1,2,3;mk:1,3;vo:ai:1,9", "vsize", "3" },
    { "col:1,2,3;mk:1,3;vo:ai:2,9", "str", "[1, 2, 3, 9]" },
    { "col:1,2,3;mk:1,3;vo:ai:2,9", "vstr", "[2, 3, 9]" },
    { "col:1,2,3;mk:1,3;vo:ai:2,9", "vsize", "3" },
    { "col:1,2,3;mk:1,3;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:s:0,9", "str", "[1, 9, 3]" },
    { "col:1,2,3;mk:1,3;vo:s:0,9", "vstr", "[9, 3]" },
    { "col:1,2,3;mk:1,3;vo:s:0,9", "vsize", "2" },
    { "col:1,2,3;mk:1,3;vo:s:1,9", "str", "[1, 2, 9]" },
    { "col:1,2,3;mk:1,3;vo:s:1,9", "vstr", "[2, 9]" },
    { "col:1,2,3;mk:1,3;vo:s:1,9", "vsize", "2" },
    { "col:1,2,3;mk:1,3;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:rmi:0", "str", "[1, 3]" },
    { "col:1,2,3;mk:1,3;vo:rmi:0", "vstr", "[3]" },
    { "col:1,2,3;mk:1,3;vo:rmi:0", "vsize", "1" },
    { "col:1,2,3;mk:1,3;vo:rmi:1", "str", "[1, 2]" },
    { "col:1,2,3;mk:1,3;vo:rmi:1", "vstr", "[2]" },
    { "col:1,2,3;mk:1,3;vo:rmi:1", "vsize", "1" },
    { "col:1,2,3;mk:1,3;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:1,3;vo:rmo:1", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:1,3;vo:rmo:1", "vstr", "[2, 3]" },
    { "col:1,2,3;mk:1,3;vo:rmo:1", "vsize", "2" },
    { "col:1,2,3;mk:1,3;vo:rmo:7", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:1,3;vo:rmo:7", "vstr", "[2, 3]" },
    { "col:1,2,3;mk:1,3;vo:rmo:7", "vsize", "2" },
    { "col:1,2,3;mk:1,3;vo:cl", "str", "[1]" },
    { "col:1,2,3;mk:1,3;vo:cl", "vstr", "[]" },
    { "col:1,2,3;mk:1,3;vo:cl", "vsize", "0" },
    { "col:1,2,3;mk:1,3;vo:aa:8,9", "str", "[1, 2, 3, 8, 9]" },
    { "col:1,2,3;mk:1,3;vo:aa:8,9", "vstr", "[2, 3, 8, 9]" },
    { "col:1,2,3;mk:1,3;vo:aa:8,9", "vsize", "4" },
    { "col:1,2,3;mk:1,3;vo:aai:0,8", "str", "[1, 8, 2, 3]" },
    { "col:1,2,3;mk:1,3;vo:aai:0,8", "vstr", "[8, 2, 3]" },
    { "col:1,2,3;mk:1,3;vo:aai:0,8", "vsize", "3" },
    { "col:1,2,3;mk:1,3;vo:rt:1", "str", "[1]" },
    { "col:1,2,3;mk:1,3;vo:rt:1", "vstr", "[]" },
    { "col:1,2,3;mk:1,3;vo:rt:1", "vsize", "0" },
    { "col:1,2,3;mk:1,3;vo:rma:1", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:1,3;vo:rma:1", "vstr", "[2, 3]" },
    { "col:1,2,3;mk:1,3;vo:rma:1", "vsize", "2" },
    { "col:1,2,3;mk:0,3;vo:a:9", "str", "[1, 2, 3, 9]" },
    { "col:1,2,3;mk:0,3;vo:a:9", "vstr", "[1, 2, 3, 9]" },
    { "col:1,2,3;mk:0,3;vo:a:9", "vsize", "4" },
    { "col:1,2,3;mk:0,3;vo:ai:0,9", "str", "[9, 1, 2, 3]" },
    { "col:1,2,3;mk:0,3;vo:ai:0,9", "vstr", "[9, 1, 2, 3]" },
    { "col:1,2,3;mk:0,3;vo:ai:0,9", "vsize", "4" },
    { "col:1,2,3;mk:0,3;vo:ai:1,9", "str", "[1, 9, 2, 3]" },
    { "col:1,2,3;mk:0,3;vo:ai:1,9", "vstr", "[1, 9, 2, 3]" },
    { "col:1,2,3;mk:0,3;vo:ai:1,9", "vsize", "4" },
    { "col:1,2,3;mk:0,3;vo:ai:2,9", "str", "[1, 2, 9, 3]" },
    { "col:1,2,3;mk:0,3;vo:ai:2,9", "vstr", "[1, 2, 9, 3]" },
    { "col:1,2,3;mk:0,3;vo:ai:2,9", "vsize", "4" },
    { "col:1,2,3;mk:0,3;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,3;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,3;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,3;vo:s:0,9", "str", "[9, 2, 3]" },
    { "col:1,2,3;mk:0,3;vo:s:0,9", "vstr", "[9, 2, 3]" },
    { "col:1,2,3;mk:0,3;vo:s:0,9", "vsize", "3" },
    { "col:1,2,3;mk:0,3;vo:s:1,9", "str", "[1, 9, 3]" },
    { "col:1,2,3;mk:0,3;vo:s:1,9", "vstr", "[1, 9, 3]" },
    { "col:1,2,3;mk:0,3;vo:s:1,9", "vsize", "3" },
    { "col:1,2,3;mk:0,3;vo:s:2,9", "str", "[1, 2, 9]" },
    { "col:1,2,3;mk:0,3;vo:s:2,9", "vstr", "[1, 2, 9]" },
    { "col:1,2,3;mk:0,3;vo:s:2,9", "vsize", "3" },
    { "col:1,2,3;mk:0,3;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,3;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,3;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,3;vo:rmi:0", "str", "[2, 3]" },
    { "col:1,2,3;mk:0,3;vo:rmi:0", "vstr", "[2, 3]" },
    { "col:1,2,3;mk:0,3;vo:rmi:0", "vsize", "2" },
    { "col:1,2,3;mk:0,3;vo:rmi:1", "str", "[1, 3]" },
    { "col:1,2,3;mk:0,3;vo:rmi:1", "vstr", "[1, 3]" },
    { "col:1,2,3;mk:0,3;vo:rmi:1", "vsize", "2" },
    { "col:1,2,3;mk:0,3;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,3;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,3;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3;mk:0,3;vo:rmo:1", "str", "[2, 3]" },
    { "col:1,2,3;mk:0,3;vo:rmo:1", "vstr", "[2, 3]" },
    { "col:1,2,3;mk:0,3;vo:rmo:1", "vsize", "2" },
    { "col:1,2,3;mk:0,3;vo:rmo:7", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:0,3;vo:rmo:7", "vstr", "[1, 2, 3]" },
    { "col:1,2,3;mk:0,3;vo:rmo:7", "vsize", "3" },
    { "col:1,2,3;mk:0,3;vo:cl", "str", "[]" },
    { "col:1,2,3;mk:0,3;vo:cl", "vstr", "[]" },
    { "col:1,2,3;mk:0,3;vo:cl", "vsize", "0" },
    { "col:1,2,3;mk:0,3;vo:aa:8,9", "str", "[1, 2, 3, 8, 9]" },
    { "col:1,2,3;mk:0,3;vo:aa:8,9", "vstr", "[1, 2, 3, 8, 9]" },
    { "col:1,2,3;mk:0,3;vo:aa:8,9", "vsize", "5" },
    { "col:1,2,3;mk:0,3;vo:aai:0,8", "str", "[8, 1, 2, 3]" },
    { "col:1,2,3;mk:0,3;vo:aai:0,8", "vstr", "[8, 1, 2, 3]" },
    { "col:1,2,3;mk:0,3;vo:aai:0,8", "vsize", "4" },
    { "col:1,2,3;mk:0,3;vo:rt:1", "str", "[1]" },
    { "col:1,2,3;mk:0,3;vo:rt:1", "vstr", "[1]" },
    { "col:1,2,3;mk:0,3;vo:rt:1", "vsize", "1" },
    { "col:1,2,3;mk:0,3;vo:rma:1", "str", "[2, 3]" },
    { "col:1,2,3;mk:0,3;vo:rma:1", "vstr", "[2, 3]" },
    { "col:1,2,3;mk:0,3;vo:rma:1", "vsize", "2" },
    { "col:1,2,3,4,5;mk:0,0;vo:a:9", "str", "[9, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,0;vo:a:9", "vstr", "[9]" },
    { "col:1,2,3,4,5;mk:0,0;vo:a:9", "vsize", "1" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:0,9", "str", "[9, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:0,9", "vstr", "[9]" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:0,9", "vsize", "1" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmi:0", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmi:0", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmi:0", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmi:1", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmi:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmi:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmo:1", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmo:1", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmo:1", "vsize", "0" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmo:7", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmo:7", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:0,0;vo:rmo:7", "vsize", "0" },
    { "col:1,2,3,4,5;mk:0,0;vo:cl", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,0;vo:cl", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:0,0;vo:cl", "vsize", "0" },
    { "col:1,2,3,4,5;mk:0,0;vo:aa:8,9", "str", "[8, 9, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,0;vo:aa:8,9", "vstr", "[8, 9]" },
    { "col:1,2,3,4,5;mk:0,0;vo:aa:8,9", "vsize", "2" },
    { "col:1,2,3,4,5;mk:0,0;vo:aai:0,8", "str", "[8, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,0;vo:aai:0,8", "vstr", "[8]" },
    { "col:1,2,3,4,5;mk:0,0;vo:aai:0,8", "vsize", "1" },
    { "col:1,2,3,4,5;mk:0,0;vo:rt:1", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,0;vo:rt:1", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:0,0;vo:rt:1", "vsize", "0" },
    { "col:1,2,3,4,5;mk:0,0;vo:rma:1", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,0;vo:rma:1", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:0,0;vo:rma:1", "vsize", "0" },
    { "col:1,2,3,4,5;mk:0,2;vo:a:9", "str", "[1, 2, 9, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:a:9", "vstr", "[1, 2, 9]" },
    { "col:1,2,3,4,5;mk:0,2;vo:a:9", "vsize", "3" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:0,9", "str", "[9, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:0,9", "vstr", "[9, 1, 2]" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:0,9", "vsize", "3" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:1,9", "str", "[1, 9, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:1,9", "vstr", "[1, 9, 2]" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:1,9", "vsize", "3" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:2,9", "str", "[1, 2, 9, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:2,9", "vstr", "[1, 2, 9]" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:2,9", "vsize", "3" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:0,9", "str", "[9, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:0,9", "vstr", "[9, 2]" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:0,9", "vsize", "2" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:1,9", "str", "[1, 9, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:1,9", "vstr", "[1, 9]" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:1,9", "vsize", "2" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmi:0", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmi:0", "vstr", "[2]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmi:0", "vsize", "1" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmi:1", "str", "[1, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmi:1", "vstr", "[1]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmi:1", "vsize", "1" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmo:1", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmo:1", "vstr", "[2]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmo:1", "vsize", "1" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmo:7", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmo:7", "vstr", "[1, 2]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rmo:7", "vsize", "2" },
    { "col:1,2,3,4,5;mk:0,2;vo:cl", "str", "[3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:cl", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:0,2;vo:cl", "vsize", "0" },
    { "col:1,2,3,4,5;mk:0,2;vo:aa:8,9", "str", "[1, 2, 8, 9, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:aa:8,9", "vstr", "[1, 2, 8, 9]" },
    { "col:1,2,3,4,5;mk:0,2;vo:aa:8,9", "vsize", "4" },
    { "col:1,2,3,4,5;mk:0,2;vo:aai:0,8", "str", "[8, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:aai:0,8", "vstr", "[8, 1, 2]" },
    { "col:1,2,3,4,5;mk:0,2;vo:aai:0,8", "vsize", "3" },
    { "col:1,2,3,4,5;mk:0,2;vo:rt:1", "str", "[1, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rt:1", "vstr", "[1]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rt:1", "vsize", "1" },
    { "col:1,2,3,4,5;mk:0,2;vo:rma:1", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rma:1", "vstr", "[2]" },
    { "col:1,2,3,4,5;mk:0,2;vo:rma:1", "vsize", "1" },
    { "col:1,2,3,4,5;mk:1,3;vo:a:9", "str", "[1, 2, 3, 9, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:a:9", "vstr", "[2, 3, 9]" },
    { "col:1,2,3,4,5;mk:1,3;vo:a:9", "vsize", "3" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:0,9", "str", "[1, 9, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:0,9", "vstr", "[9, 2, 3]" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:0,9", "vsize", "3" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:1,9", "str", "[1, 2, 9, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:1,9", "vstr", "[2, 9, 3]" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:1,9", "vsize", "3" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:2,9", "str", "[1, 2, 3, 9, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:2,9", "vstr", "[2, 3, 9]" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:2,9", "vsize", "3" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:0,9", "str", "[1, 9, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:0,9", "vstr", "[9, 3]" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:0,9", "vsize", "2" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:1,9", "str", "[1, 2, 9, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:1,9", "vstr", "[2, 9]" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:1,9", "vsize", "2" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmi:0", "str", "[1, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmi:0", "vstr", "[3]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmi:0", "vsize", "1" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmi:1", "str", "[1, 2, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmi:1", "vstr", "[2]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmi:1", "vsize", "1" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmo:1", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmo:1", "vstr", "[2, 3]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmo:1", "vsize", "2" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmo:7", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmo:7", "vstr", "[2, 3]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rmo:7", "vsize", "2" },
    { "col:1,2,3,4,5;mk:1,3;vo:cl", "str", "[1, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:cl", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:1,3;vo:cl", "vsize", "0" },
    { "col:1,2,3,4,5;mk:1,3;vo:aa:8,9", "str", "[1, 2, 3, 8, 9, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:aa:8,9", "vstr", "[2, 3, 8, 9]" },
    { "col:1,2,3,4,5;mk:1,3;vo:aa:8,9", "vsize", "4" },
    { "col:1,2,3,4,5;mk:1,3;vo:aai:0,8", "str", "[1, 8, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:aai:0,8", "vstr", "[8, 2, 3]" },
    { "col:1,2,3,4,5;mk:1,3;vo:aai:0,8", "vsize", "3" },
    { "col:1,2,3,4,5;mk:1,3;vo:rt:1", "str", "[1, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rt:1", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rt:1", "vsize", "0" },
    { "col:1,2,3,4,5;mk:1,3;vo:rma:1", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rma:1", "vstr", "[2, 3]" },
    { "col:1,2,3,4,5;mk:1,3;vo:rma:1", "vsize", "2" },
    { "col:1,2,3,4,5;mk:0,3;vo:a:9", "str", "[1, 2, 3, 9, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:a:9", "vstr", "[1, 2, 3, 9]" },
    { "col:1,2,3,4,5;mk:0,3;vo:a:9", "vsize", "4" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:0,9", "str", "[9, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:0,9", "vstr", "[9, 1, 2, 3]" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:0,9", "vsize", "4" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:1,9", "str", "[1, 9, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:1,9", "vstr", "[1, 9, 2, 3]" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:1,9", "vsize", "4" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:2,9", "str", "[1, 2, 9, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:2,9", "vstr", "[1, 2, 9, 3]" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:2,9", "vsize", "4" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,3;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:0,9", "str", "[9, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:0,9", "vstr", "[9, 2, 3]" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:0,9", "vsize", "3" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:1,9", "str", "[1, 9, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:1,9", "vstr", "[1, 9, 3]" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:1,9", "vsize", "3" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:2,9", "str", "[1, 2, 9, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:2,9", "vstr", "[1, 2, 9]" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:2,9", "vsize", "3" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,3;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmi:0", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmi:0", "vstr", "[2, 3]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmi:0", "vsize", "2" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmi:1", "str", "[1, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmi:1", "vstr", "[1, 3]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmi:1", "vsize", "2" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmo:1", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmo:1", "vstr", "[2, 3]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmo:1", "vsize", "2" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmo:7", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmo:7", "vstr", "[1, 2, 3]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rmo:7", "vsize", "3" },
    { "col:1,2,3,4,5;mk:0,3;vo:cl", "str", "[4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:cl", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:0,3;vo:cl", "vsize", "0" },
    { "col:1,2,3,4,5;mk:0,3;vo:aa:8,9", "str", "[1, 2, 3, 8, 9, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:aa:8,9", "vstr", "[1, 2, 3, 8, 9]" },
    { "col:1,2,3,4,5;mk:0,3;vo:aa:8,9", "vsize", "5" },
    { "col:1,2,3,4,5;mk:0,3;vo:aai:0,8", "str", "[8, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:aai:0,8", "vstr", "[8, 1, 2, 3]" },
    { "col:1,2,3,4,5;mk:0,3;vo:aai:0,8", "vsize", "4" },
    { "col:1,2,3,4,5;mk:0,3;vo:rt:1", "str", "[1, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rt:1", "vstr", "[1]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rt:1", "vsize", "1" },
    { "col:1,2,3,4,5;mk:0,3;vo:rma:1", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rma:1", "vstr", "[2, 3]" },
    { "col:1,2,3,4,5;mk:0,3;vo:rma:1", "vsize", "2" },
    { "col:1,~,3;mk:0,0;vo:a:9", "str", "[9, 1, null, 3]" },
    { "col:1,~,3;mk:0,0;vo:a:9", "vstr", "[9]" },
    { "col:1,~,3;mk:0,0;vo:a:9", "vsize", "1" },
    { "col:1,~,3;mk:0,0;vo:ai:0,9", "str", "[9, 1, null, 3]" },
    { "col:1,~,3;mk:0,0;vo:ai:0,9", "vstr", "[9]" },
    { "col:1,~,3;mk:0,0;vo:ai:0,9", "vsize", "1" },
    { "col:1,~,3;mk:0,0;vo:ai:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:ai:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:ai:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:ai:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:ai:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:ai:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:0,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:0,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:0,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:rmi:0", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:rmi:0", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:rmi:0", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:rmi:1", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:rmi:1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:rmi:1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,0;vo:rmo:1", "str", "[1, null, 3]" },
    { "col:1,~,3;mk:0,0;vo:rmo:1", "vstr", "[]" },
    { "col:1,~,3;mk:0,0;vo:rmo:1", "vsize", "0" },
    { "col:1,~,3;mk:0,0;vo:rmo:7", "str", "[1, null, 3]" },
    { "col:1,~,3;mk:0,0;vo:rmo:7", "vstr", "[]" },
    { "col:1,~,3;mk:0,0;vo:rmo:7", "vsize", "0" },
    { "col:1,~,3;mk:0,0;vo:cl", "str", "[1, null, 3]" },
    { "col:1,~,3;mk:0,0;vo:cl", "vstr", "[]" },
    { "col:1,~,3;mk:0,0;vo:cl", "vsize", "0" },
    { "col:1,~,3;mk:0,0;vo:aa:8,9", "str", "[8, 9, 1, null, 3]" },
    { "col:1,~,3;mk:0,0;vo:aa:8,9", "vstr", "[8, 9]" },
    { "col:1,~,3;mk:0,0;vo:aa:8,9", "vsize", "2" },
    { "col:1,~,3;mk:0,0;vo:aai:0,8", "str", "[8, 1, null, 3]" },
    { "col:1,~,3;mk:0,0;vo:aai:0,8", "vstr", "[8]" },
    { "col:1,~,3;mk:0,0;vo:aai:0,8", "vsize", "1" },
    { "col:1,~,3;mk:0,0;vo:rt:1", "str", "[1, null, 3]" },
    { "col:1,~,3;mk:0,0;vo:rt:1", "vstr", "[]" },
    { "col:1,~,3;mk:0,0;vo:rt:1", "vsize", "0" },
    { "col:1,~,3;mk:0,0;vo:rma:1", "str", "[1, null, 3]" },
    { "col:1,~,3;mk:0,0;vo:rma:1", "vstr", "[]" },
    { "col:1,~,3;mk:0,0;vo:rma:1", "vsize", "0" },
    { "col:1,~,3;mk:0,2;vo:a:9", "str", "[1, null, 9, 3]" },
    { "col:1,~,3;mk:0,2;vo:a:9", "vstr", "[1, null, 9]" },
    { "col:1,~,3;mk:0,2;vo:a:9", "vsize", "3" },
    { "col:1,~,3;mk:0,2;vo:ai:0,9", "str", "[9, 1, null, 3]" },
    { "col:1,~,3;mk:0,2;vo:ai:0,9", "vstr", "[9, 1, null]" },
    { "col:1,~,3;mk:0,2;vo:ai:0,9", "vsize", "3" },
    { "col:1,~,3;mk:0,2;vo:ai:1,9", "str", "[1, 9, null, 3]" },
    { "col:1,~,3;mk:0,2;vo:ai:1,9", "vstr", "[1, 9, null]" },
    { "col:1,~,3;mk:0,2;vo:ai:1,9", "vsize", "3" },
    { "col:1,~,3;mk:0,2;vo:ai:2,9", "str", "[1, null, 9, 3]" },
    { "col:1,~,3;mk:0,2;vo:ai:2,9", "vstr", "[1, null, 9]" },
    { "col:1,~,3;mk:0,2;vo:ai:2,9", "vsize", "3" },
    { "col:1,~,3;mk:0,2;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:s:0,9", "str", "[9, null, 3]" },
    { "col:1,~,3;mk:0,2;vo:s:0,9", "vstr", "[9, null]" },
    { "col:1,~,3;mk:0,2;vo:s:0,9", "vsize", "2" },
    { "col:1,~,3;mk:0,2;vo:s:1,9", "str", "[1, 9, 3]" },
    { "col:1,~,3;mk:0,2;vo:s:1,9", "vstr", "[1, 9]" },
    { "col:1,~,3;mk:0,2;vo:s:1,9", "vsize", "2" },
    { "col:1,~,3;mk:0,2;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:rmi:0", "str", "[null, 3]" },
    { "col:1,~,3;mk:0,2;vo:rmi:0", "vstr", "[null]" },
    { "col:1,~,3;mk:0,2;vo:rmi:0", "vsize", "1" },
    { "col:1,~,3;mk:0,2;vo:rmi:1", "str", "[1, 3]" },
    { "col:1,~,3;mk:0,2;vo:rmi:1", "vstr", "[1]" },
    { "col:1,~,3;mk:0,2;vo:rmi:1", "vsize", "1" },
    { "col:1,~,3;mk:0,2;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,2;vo:rmo:1", "str", "[null, 3]" },
    { "col:1,~,3;mk:0,2;vo:rmo:1", "vstr", "[null]" },
    { "col:1,~,3;mk:0,2;vo:rmo:1", "vsize", "1" },
    { "col:1,~,3;mk:0,2;vo:rmo:7", "str", "[1, null, 3]" },
    { "col:1,~,3;mk:0,2;vo:rmo:7", "vstr", "[1, null]" },
    { "col:1,~,3;mk:0,2;vo:rmo:7", "vsize", "2" },
    { "col:1,~,3;mk:0,2;vo:cl", "str", "[3]" },
    { "col:1,~,3;mk:0,2;vo:cl", "vstr", "[]" },
    { "col:1,~,3;mk:0,2;vo:cl", "vsize", "0" },
    { "col:1,~,3;mk:0,2;vo:aa:8,9", "str", "[1, null, 8, 9, 3]" },
    { "col:1,~,3;mk:0,2;vo:aa:8,9", "vstr", "[1, null, 8, 9]" },
    { "col:1,~,3;mk:0,2;vo:aa:8,9", "vsize", "4" },
    { "col:1,~,3;mk:0,2;vo:aai:0,8", "str", "[8, 1, null, 3]" },
    { "col:1,~,3;mk:0,2;vo:aai:0,8", "vstr", "[8, 1, null]" },
    { "col:1,~,3;mk:0,2;vo:aai:0,8", "vsize", "3" },
    { "col:1,~,3;mk:0,2;vo:rt:1", "str", "[1, 3]" },
    { "col:1,~,3;mk:0,2;vo:rt:1", "vstr", "[1]" },
    { "col:1,~,3;mk:0,2;vo:rt:1", "vsize", "1" },
    { "col:1,~,3;mk:0,2;vo:rma:1", "str", "[null, 3]" },
    { "col:1,~,3;mk:0,2;vo:rma:1", "vstr", "[null]" },
    { "col:1,~,3;mk:0,2;vo:rma:1", "vsize", "1" },
    { "col:1,~,3;mk:1,3;vo:a:9", "str", "[1, null, 3, 9]" },
    { "col:1,~,3;mk:1,3;vo:a:9", "vstr", "[null, 3, 9]" },
    { "col:1,~,3;mk:1,3;vo:a:9", "vsize", "3" },
    { "col:1,~,3;mk:1,3;vo:ai:0,9", "str", "[1, 9, null, 3]" },
    { "col:1,~,3;mk:1,3;vo:ai:0,9", "vstr", "[9, null, 3]" },
    { "col:1,~,3;mk:1,3;vo:ai:0,9", "vsize", "3" },
    { "col:1,~,3;mk:1,3;vo:ai:1,9", "str", "[1, null, 9, 3]" },
    { "col:1,~,3;mk:1,3;vo:ai:1,9", "vstr", "[null, 9, 3]" },
    { "col:1,~,3;mk:1,3;vo:ai:1,9", "vsize", "3" },
    { "col:1,~,3;mk:1,3;vo:ai:2,9", "str", "[1, null, 3, 9]" },
    { "col:1,~,3;mk:1,3;vo:ai:2,9", "vstr", "[null, 3, 9]" },
    { "col:1,~,3;mk:1,3;vo:ai:2,9", "vsize", "3" },
    { "col:1,~,3;mk:1,3;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:s:0,9", "str", "[1, 9, 3]" },
    { "col:1,~,3;mk:1,3;vo:s:0,9", "vstr", "[9, 3]" },
    { "col:1,~,3;mk:1,3;vo:s:0,9", "vsize", "2" },
    { "col:1,~,3;mk:1,3;vo:s:1,9", "str", "[1, null, 9]" },
    { "col:1,~,3;mk:1,3;vo:s:1,9", "vstr", "[null, 9]" },
    { "col:1,~,3;mk:1,3;vo:s:1,9", "vsize", "2" },
    { "col:1,~,3;mk:1,3;vo:s:2,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:s:2,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:s:2,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:rmi:0", "str", "[1, 3]" },
    { "col:1,~,3;mk:1,3;vo:rmi:0", "vstr", "[3]" },
    { "col:1,~,3;mk:1,3;vo:rmi:0", "vsize", "1" },
    { "col:1,~,3;mk:1,3;vo:rmi:1", "str", "[1, null]" },
    { "col:1,~,3;mk:1,3;vo:rmi:1", "vstr", "[null]" },
    { "col:1,~,3;mk:1,3;vo:rmi:1", "vsize", "1" },
    { "col:1,~,3;mk:1,3;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:1,3;vo:rmo:1", "str", "[1, null, 3]" },
    { "col:1,~,3;mk:1,3;vo:rmo:1", "vstr", "[null, 3]" },
    { "col:1,~,3;mk:1,3;vo:rmo:1", "vsize", "2" },
    { "col:1,~,3;mk:1,3;vo:rmo:7", "str", "[1, null, 3]" },
    { "col:1,~,3;mk:1,3;vo:rmo:7", "vstr", "[null, 3]" },
    { "col:1,~,3;mk:1,3;vo:rmo:7", "vsize", "2" },
    { "col:1,~,3;mk:1,3;vo:cl", "str", "[1]" },
    { "col:1,~,3;mk:1,3;vo:cl", "vstr", "[]" },
    { "col:1,~,3;mk:1,3;vo:cl", "vsize", "0" },
    { "col:1,~,3;mk:1,3;vo:aa:8,9", "str", "[1, null, 3, 8, 9]" },
    { "col:1,~,3;mk:1,3;vo:aa:8,9", "vstr", "[null, 3, 8, 9]" },
    { "col:1,~,3;mk:1,3;vo:aa:8,9", "vsize", "4" },
    { "col:1,~,3;mk:1,3;vo:aai:0,8", "str", "[1, 8, null, 3]" },
    { "col:1,~,3;mk:1,3;vo:aai:0,8", "vstr", "[8, null, 3]" },
    { "col:1,~,3;mk:1,3;vo:aai:0,8", "vsize", "3" },
    { "col:1,~,3;mk:1,3;vo:rt:1", "str", "[1]" },
    { "col:1,~,3;mk:1,3;vo:rt:1", "vstr", "[]" },
    { "col:1,~,3;mk:1,3;vo:rt:1", "vsize", "0" },
    { "col:1,~,3;mk:1,3;vo:rma:1", "str", "[1, null, 3]" },
    { "col:1,~,3;mk:1,3;vo:rma:1", "vstr", "[null, 3]" },
    { "col:1,~,3;mk:1,3;vo:rma:1", "vsize", "2" },
    { "col:1,~,3;mk:0,3;vo:a:9", "str", "[1, null, 3, 9]" },
    { "col:1,~,3;mk:0,3;vo:a:9", "vstr", "[1, null, 3, 9]" },
    { "col:1,~,3;mk:0,3;vo:a:9", "vsize", "4" },
    { "col:1,~,3;mk:0,3;vo:ai:0,9", "str", "[9, 1, null, 3]" },
    { "col:1,~,3;mk:0,3;vo:ai:0,9", "vstr", "[9, 1, null, 3]" },
    { "col:1,~,3;mk:0,3;vo:ai:0,9", "vsize", "4" },
    { "col:1,~,3;mk:0,3;vo:ai:1,9", "str", "[1, 9, null, 3]" },
    { "col:1,~,3;mk:0,3;vo:ai:1,9", "vstr", "[1, 9, null, 3]" },
    { "col:1,~,3;mk:0,3;vo:ai:1,9", "vsize", "4" },
    { "col:1,~,3;mk:0,3;vo:ai:2,9", "str", "[1, null, 9, 3]" },
    { "col:1,~,3;mk:0,3;vo:ai:2,9", "vstr", "[1, null, 9, 3]" },
    { "col:1,~,3;mk:0,3;vo:ai:2,9", "vsize", "4" },
    { "col:1,~,3;mk:0,3;vo:ai:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,3;vo:ai:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,3;vo:ai:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,3;vo:s:0,9", "str", "[9, null, 3]" },
    { "col:1,~,3;mk:0,3;vo:s:0,9", "vstr", "[9, null, 3]" },
    { "col:1,~,3;mk:0,3;vo:s:0,9", "vsize", "3" },
    { "col:1,~,3;mk:0,3;vo:s:1,9", "str", "[1, 9, 3]" },
    { "col:1,~,3;mk:0,3;vo:s:1,9", "vstr", "[1, 9, 3]" },
    { "col:1,~,3;mk:0,3;vo:s:1,9", "vsize", "3" },
    { "col:1,~,3;mk:0,3;vo:s:2,9", "str", "[1, null, 9]" },
    { "col:1,~,3;mk:0,3;vo:s:2,9", "vstr", "[1, null, 9]" },
    { "col:1,~,3;mk:0,3;vo:s:2,9", "vsize", "3" },
    { "col:1,~,3;mk:0,3;vo:s:-1,9", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,3;vo:s:-1,9", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,3;vo:s:-1,9", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,3;vo:rmi:0", "str", "[null, 3]" },
    { "col:1,~,3;mk:0,3;vo:rmi:0", "vstr", "[null, 3]" },
    { "col:1,~,3;mk:0,3;vo:rmi:0", "vsize", "2" },
    { "col:1,~,3;mk:0,3;vo:rmi:1", "str", "[1, 3]" },
    { "col:1,~,3;mk:0,3;vo:rmi:1", "vstr", "[1, 3]" },
    { "col:1,~,3;mk:0,3;vo:rmi:1", "vsize", "2" },
    { "col:1,~,3;mk:0,3;vo:rmi:-1", "str", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,3;vo:rmi:-1", "vstr", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,3;vo:rmi:-1", "vsize", "!IndexOutOfBoundsException" },
    { "col:1,~,3;mk:0,3;vo:rmo:1", "str", "[null, 3]" },
    { "col:1,~,3;mk:0,3;vo:rmo:1", "vstr", "[null, 3]" },
    { "col:1,~,3;mk:0,3;vo:rmo:1", "vsize", "2" },
    { "col:1,~,3;mk:0,3;vo:rmo:7", "str", "[1, null, 3]" },
    { "col:1,~,3;mk:0,3;vo:rmo:7", "vstr", "[1, null, 3]" },
    { "col:1,~,3;mk:0,3;vo:rmo:7", "vsize", "3" },
    { "col:1,~,3;mk:0,3;vo:cl", "str", "[]" },
    { "col:1,~,3;mk:0,3;vo:cl", "vstr", "[]" },
    { "col:1,~,3;mk:0,3;vo:cl", "vsize", "0" },
    { "col:1,~,3;mk:0,3;vo:aa:8,9", "str", "[1, null, 3, 8, 9]" },
    { "col:1,~,3;mk:0,3;vo:aa:8,9", "vstr", "[1, null, 3, 8, 9]" },
    { "col:1,~,3;mk:0,3;vo:aa:8,9", "vsize", "5" },
    { "col:1,~,3;mk:0,3;vo:aai:0,8", "str", "[8, 1, null, 3]" },
    { "col:1,~,3;mk:0,3;vo:aai:0,8", "vstr", "[8, 1, null, 3]" },
    { "col:1,~,3;mk:0,3;vo:aai:0,8", "vsize", "4" },
    { "col:1,~,3;mk:0,3;vo:rt:1", "str", "[1]" },
    { "col:1,~,3;mk:0,3;vo:rt:1", "vstr", "[1]" },
    { "col:1,~,3;mk:0,3;vo:rt:1", "vsize", "1" },
    { "col:1,~,3;mk:0,3;vo:rma:1", "str", "[null, 3]" },
    { "col:1,~,3;mk:0,3;vo:rma:1", "vstr", "[null, 3]" },
    { "col:1,~,3;mk:0,3;vo:rma:1", "vsize", "2" },
    { "col:1,2,3;mk:0,2;a:9", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:0,2;a:9", "vsize", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:0,2;a:9", "vget:0", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:0,2;rmi:0", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:0,2;cl", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:0,2;trim", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:0,2;ec:20", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:0,2;s:0,9", "vstr", "[9, 2]" },
    { "col:1,2,3;mk:1,3;a:9", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:1,3;a:9", "vsize", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:1,3;a:9", "vget:0", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:1,3;rmi:0", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:1,3;cl", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:1,3;trim", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:1,3;ec:20", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3;mk:1,3;s:0,9", "vstr", "[2, 3]" },
    { "col:1,2,3,4,5;mk:0,2;a:9", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:0,2;a:9", "vsize", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:0,2;a:9", "vget:0", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:0,2;rmi:0", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:0,2;cl", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:0,2;trim", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:0,2;ec:20", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:0,2;s:0,9", "vstr", "[9, 2]" },
    { "col:1,2,3,4,5;mk:1,3;a:9", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:1,3;a:9", "vsize", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:1,3;a:9", "vget:0", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:1,3;rmi:0", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:1,3;cl", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:1,3;trim", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:1,3;ec:20", "vstr", "!ConcurrentModificationException" },
    { "col:1,2,3,4,5;mk:1,3;s:0,9", "vstr", "[2, 3]" },
};
static const Integer AL_ROWS_LEN = sizeof(AL_ROWS)/sizeof(AL_ROWS[0]);

TEST(ArrayListTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes) {
    for (Integer i = 0;  i < AL_ROWS_LEN;  i++) {
        LineState st;
        String trouble = Walk(String(AL_ROWS[i].spec), st);
        String got = trouble.GetLength() > 0 ? trouble
                                             : OneAnswer(st, String(AL_ROWS[i].ask));
        /**
         * What is asked for a place that is not there: the java one does not
         * look before it reads, so for a place before the beginning it is the
         * array itself that answers, and that is ArrayIndexOutOfBoundsException
         * - a kind of IndexOutOfBoundsException, which is what the java one
         * writes down that it answers. This one looks first and answers the
         * name that is written down. Either is what the contract says, so the
         * two of them are taken as one answer here.
         */
        Boolean alike = got.Equals(String(AL_ROWS[i].answer));
        if (!alike) {
            Boolean outOfBoundsInJava =
                    String(AL_ROWS[i].answer).Equals(String("!ArrayIndexOutOfBoundsException")) ||
                    String(AL_ROWS[i].answer).Equals(String("!IndexOutOfBoundsException"));
            Boolean outOfBoundsHere =
                    got.Equals(String("!ArrayIndexOutOfBoundsException")) ||
                    got.Equals(String("!IndexOutOfBoundsException"));
            alike = outOfBoundsInJava && outOfBoundsHere;
        }
        EXPECT_TRUE(alike)
                << "spec=" << AL_ROWS[i].spec
                << " ask=" << AL_ROWS[i].ask
                << " expected=" << AL_ROWS[i].answer
                << " got=" << got.string();
    }
}

/**
 * A collection that refuses to be copied out: the one thing addAll has to
 * ask of it, and the one thing it will not answer.
 */
class RefusingCopy242
    : public SyncObject
    , public ICollection
{
public:
    COMO_INTERFACE_DECL();

    ECode Add(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode AddAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Clear() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return NOERROR;
    }

    ECode ContainsAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return NOERROR;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        hash = 0;
        return NOERROR;
    }

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        it = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override
    {
        empty = true;
        return NOERROR;
    }

    ECode Remove(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode RemoveAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode RetainAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* changed = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode ToArray(
        /* [out, callee] */ Array<IInterface*>** objs) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ToArray(
        /* [in] */ const InterfaceID& iid,
        /* [out, callee] */ Array<IInterface*>** objs) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(RefusingCopy242, SyncObject, ICollection);

/**
 * B242: java's addAll asks the collection it is given to hand over what it
 * holds, and a collection that refuses to answer that has its refusal come
 * out of the addAll. What it must never answer is "done, and nothing came
 * in" - which is what this one answered while the answer of the copy was
 * being dropped on the floor.
 */
TEST(ArrayListTest, WhatACopyThatIsRefusedComesOutOfAddAll)
{
    AutoPtr<IArrayList> list;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&list));
    ASSERT_EQ(NOERROR, list->Add(CoreUtils::Box(1)));
    ASSERT_EQ(NOERROR, list->Add(CoreUtils::Box(2)));

    AutoPtr<ICollection> refusing = new RefusingCopy242();

    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              list->AddAll(refusing))
            << "the copy refuses and the addAll says so";

    Integer size = 0;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(2, size) << "and the list is what it was";

    String said = Object::ToString(list);
    EXPECT_STREQ("[1, 2]", said.string()) << "and it holds what it held";
}

/**
 * The one that takes a place as well: the place is asked for first, and
 * then the copy. The refusal comes out all the same, and nothing moves.
 */
TEST(ArrayListTest, WhatACopyThatIsRefusedComesOutOfAddAllAtAPlace)
{
    AutoPtr<IArrayList> list;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IArrayList, (IInterface**)&list));
    ASSERT_EQ(NOERROR, list->Add(CoreUtils::Box(1)));
    ASSERT_EQ(NOERROR, list->Add(CoreUtils::Box(2)));

    AutoPtr<ICollection> refusing = new RefusingCopy242();

    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              list->AddAll(1, refusing))
            << "the copy refuses and the addAll says so";

    Integer size = 0;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(2, size) << "and the list is what it was";
}

/**
 * A window whose walk refuses: the lookups that walk with a list iterator
 * have to say so, whatever step of the walk it is that refuses. java's
 * AbstractList.lastIndexOf asks the iterator at every step and lets every
 * refusal come out of the lookup.
 */
TEST(ArrayListTest, WhatARefusingWalkComesOutOfTheWindowSLastIndexOf)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(5);
    ASSERT_NE(nullptr, list.Get());

    AutoPtr<IList> view;
    ASSERT_EQ(NOERROR, list->SubList(1, 4, view));
    ASSERT_NE(nullptr, view.Get());

    // The backing list changes, and the walk the window made refuses.
    AutoPtr<IInterface> removed;
    ASSERT_EQ(NOERROR, list->Remove(0, &removed));

    Integer index = -7;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              view->LastIndexOf(BoxInt(2), index))
            << "the walk refuses and the lastIndexOf says so";
    EXPECT_EQ(-7, index) << "and no position was handed out either";
}

/**
 * The lookup by the first place is the same question: the walk refuses and
 * the indexOf says so.
 */
TEST(ArrayListTest, WhatARefusingWalkComesOutOfTheWindowSIndexOf)
{
    AutoPtr<IArrayList> list = NewListOfNumbers(5);
    ASSERT_NE(nullptr, list.Get());

    AutoPtr<IList> view;
    ASSERT_EQ(NOERROR, list->SubList(1, 4, view));
    ASSERT_NE(nullptr, view.Get());

    AutoPtr<IInterface> removed;
    ASSERT_EQ(NOERROR, list->Remove(0, &removed));

    Integer index = -7;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              view->IndexOf(BoxInt(2), index))
            << "the walk refuses and the indexOf says so";
    EXPECT_EQ(-7, index) << "and no position was handed out either";
}

/**
 * On a healthy list the lookups answer where the thing stands, and where
 * the nothing stands as well - the rewrite of the walk must keep that.
 */
TEST(ArrayListTest, WhatTheLookupsSayOnAHealthyList)
{
    AutoPtr<IArrayList> list = NewArrayList();
    ASSERT_NE(nullptr, list.Get());
    ASSERT_EQ(NOERROR, list->Add(BoxInt(1)));
    ASSERT_EQ(NOERROR, list->Add(nullptr));
    ASSERT_EQ(NOERROR, list->Add(BoxInt(3)));

    AutoPtr<IList> view;
    ASSERT_EQ(NOERROR, list->SubList(0, 3, view));
    ASSERT_NE(nullptr, view.Get());

    Integer index = -7;
    EXPECT_EQ(NOERROR, view->IndexOf(nullptr, index));
    EXPECT_EQ(1, index) << "the nothing stands at the second place";

    index = -7;
    EXPECT_EQ(NOERROR, view->LastIndexOf(nullptr, index));
    EXPECT_EQ(1, index) << "and there is only one of it";

    index = -7;
    EXPECT_EQ(NOERROR, view->LastIndexOf(BoxInt(3), index));
    EXPECT_EQ(2, index);

    index = -7;
    EXPECT_EQ(NOERROR, view->LastIndexOf(BoxInt(9), index));
    EXPECT_EQ(-1, index) << "and what is not there is nowhere";
}
