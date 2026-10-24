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

#include <como/core/CoreUtils.h>
#include <como/core/StringUtils.h>
#include <como/util/AbstractSet.h>
#include <como/util/Collections.h>
#include "como.core.ICharSequence.h"
#include "como.core.IInteger.h"
#include "como.core.ISynchronize.h"
#include "como.util.CArrayList.h"
#include "como.util.CTreeMap.h"
#include "como.util.CHashSet.h"
#include "como.util.ICollection.h"
#include "como.util.IComparator.h"
#include "como.util.IEnumeration.h"
#include "como.util.IIterator.h"
#include "como.util.IList.h"
#include "como.util.IMap.h"
#include "como.util.ISet.h"
#include "como.util.ISortedMap.h"
#include <comoobj.h>
#include <gtest/gtest.h>
#include <vector>

using namespace como;
using como::core::CoreUtils;
using como::util::AbstractSet;
using como::core::ICharSequence;
using como::core::IInteger;
using como::core::StringUtils;
using como::util::CArrayList;
using como::util::CTreeMap;
using como::util::CHashSet;
using como::Object;
using como::util::Collections;
using como::util::ICollection;
using como::util::IComparator;
using como::util::IEnumeration;
using como::util::IID_ICollection;
using como::util::IID_IList;
using como::util::IID_ISet;
using como::util::IIterator;
using como::util::IList;
using como::util::IMap;
using como::util::IID_IMap;
using como::util::ISet;
using como::util::ISortedMap;

static AutoPtr<IInterface> BoxStr(
    /* [in] */ const String& str)
{
    return CoreUtils::Box(str);
}

static String UnboxStr(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(ICharSequence::Probe(obj));
}

static AutoPtr<IList> NewList()
{
    AutoPtr<IList> list;
    CArrayList::New(IID_IList, (IInterface**)&list);
    return list;
}

static AutoPtr<ISet> NewSet()
{
    AutoPtr<ISet> set;
    CHashSet::New(IID_ISet, (IInterface**)&set);
    return set;
}

/** The strings of what a walk hands back, in the order they are handed back. */
static std::vector<String> Walk(
    /* [in] */ IIterator* it)
{
    std::vector<String> walked;
    Boolean hasNext = false;
    it->HasNext(hasNext);
    while (hasNext) {
        AutoPtr<IInterface> obj;
        it->Next(obj);
        walked.push_back(CoreUtils::Unbox(ICharSequence::Probe(obj)));
        it->HasNext(hasNext);
    }
    return walked;
}

/** The strings a list holds, in the order it holds them. */
static std::vector<String> StringsOf(
    /* [in] */ IList* list)
{
    std::vector<String> strings;
    Integer size = -1;
    list->GetSize(size);
    for (Integer i = 0; i < size; i++) {
        AutoPtr<IInterface> obj;
        list->Get(i, obj);
        strings.push_back(CoreUtils::Unbox(ICharSequence::Probe(obj)));
    }
    return strings;
}

/**
 * The order of a list is turned around: what was first in it is last in it
 * afterwards, and what was last in it is first.
 */
TEST(CollectionsTest, TestTheOrderOfAListIsTurnedAround)
{
    AutoPtr<IList> list = NewList();
    ASSERT_NE(nullptr, list.Get());
    list->Add(BoxStr(String("A")));
    list->Add(BoxStr(String("B")));
    list->Add(BoxStr(String("C")));
    list->Add(BoxStr(String("D")));

    Collections::Reverse(list);

    std::vector<String> walked = StringsOf(list);
    ASSERT_EQ(4u, walked.size());
    EXPECT_STREQ("D", walked[0].string());
    EXPECT_STREQ("C", walked[1].string());
    EXPECT_STREQ("B", walked[2].string());
    EXPECT_STREQ("A", walked[3].string());

    // A list of nothing and a list of one are turned around into
    // themselves.
    AutoPtr<IList> none = NewList();
    ASSERT_NE(nullptr, none.Get());
    Collections::Reverse(none);
    Integer size = -1;
    EXPECT_EQ(NOERROR, none->GetSize(size));
    EXPECT_EQ(0, size);

    AutoPtr<IList> one = NewList();
    ASSERT_NE(nullptr, one.Get());
    one->Add(BoxStr(String("A")));
    Collections::Reverse(one);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, one->Get(0, obj));
    EXPECT_STREQ("A", UnboxStr(obj).string());

    // A longer list is turned around all the way through it.
    AutoPtr<IList> many = NewList();
    ASSERT_NE(nullptr, many.Get());
    const Integer NUMBER = 40;
    for (Integer i = 0; i < NUMBER; i++) {
        EXPECT_EQ(NOERROR, many->Add(CoreUtils::Box(i)));
    }
    Collections::Reverse(many);
    EXPECT_EQ(NOERROR, many->GetSize(size));
    EXPECT_EQ(NUMBER, size);
    for (Integer i = 0; i < NUMBER; i++) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, many->Get(i, value));
        EXPECT_EQ(NUMBER - 1 - i, CoreUtils::Unbox(IInteger::Probe(value)));
    }
}

/**
 * Two places of a list are swapped: what is in one of them is what was in
 * the other, and what is not a place of the list is swapped for nothing, the
 * list being left as it was.
 */
TEST(CollectionsTest, TestTwoPlacesOfAListAreSwapped)
{
    AutoPtr<IList> list = NewList();
    ASSERT_NE(nullptr, list.Get());
    list->Add(BoxStr(String("A")));
    list->Add(BoxStr(String("B")));
    list->Add(BoxStr(String("C")));

    EXPECT_EQ(NOERROR, Collections::Swap(list, 0, 2));
    std::vector<String> walked = StringsOf(list);
    ASSERT_EQ(3u, walked.size());
    EXPECT_STREQ("C", walked[0].string());
    EXPECT_STREQ("B", walked[1].string());
    EXPECT_STREQ("A", walked[2].string());

    // A place swapped with itself is the same place of the same list.
    EXPECT_EQ(NOERROR, Collections::Swap(list, 1, 1));
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, list->Get(1, obj));
    EXPECT_STREQ("B", UnboxStr(obj).string());

    // A place that is not in the list is swapped for nothing, and the list
    // is left as it was: what is in a place is asked for before anything is
    // written in another one.
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            Collections::Swap(list, 0, 3));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            Collections::Swap(list, 3, 0));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            Collections::Swap(list, -1, 0));

    walked = StringsOf(list);
    ASSERT_EQ(3u, walked.size());
    EXPECT_STREQ("C", walked[0].string());
    EXPECT_STREQ("B", walked[1].string());
    EXPECT_STREQ("A", walked[2].string());

    // A list that is not there has no places to swap.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            Collections::Swap(nullptr, 0, 0));
}

/**
 * A set that cannot be changed is asked about the things it holds, it is
 * walked, and it answers of the things that cannot be done to it; what is put
 * in the set underneath it is seen in it.
 */
TEST(CollectionsTest, TestASetThatCannotBeChangedIsAskedAboutIt)
{
    AutoPtr<ISet> set = NewSet();
    ASSERT_NE(nullptr, set.Get());
    set->Add(BoxStr(String("A")));
    set->Add(BoxStr(String("B")));

    AutoPtr<ISet> frozen = Collections::CreateUnmodifiableSet(set);
    ASSERT_NE(nullptr, frozen.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, frozen->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, frozen->Contains(BoxStr(String("A")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, frozen->Contains(BoxStr(String("Z")), contained));
    EXPECT_FALSE(contained);

    // It is walked like any other set.
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, frozen->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());
    std::vector<String> walked = Walk(it);
    EXPECT_EQ(2u, walked.size());

    // Nothing is put in it, nothing is dropped out of it, and it is not
    // emptied.
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozen->Add(BoxStr(String("C"))));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozen->Remove(BoxStr(String("A"))));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozen->Clear());
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            frozen->AddAll(ICollection::Probe(NewSet())));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            frozen->RemoveAll(ICollection::Probe(NewSet())));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            frozen->RetainAll(ICollection::Probe(NewSet())));

    EXPECT_EQ(NOERROR, frozen->GetSize(size));
    EXPECT_EQ(2, size);

    // What is put in the set underneath is seen in the set that cannot be
    // changed: it is a way of looking at that set, and not a copy of it.
    EXPECT_EQ(NOERROR, set->Add(BoxStr(String("C"))));
    EXPECT_EQ(NOERROR, frozen->GetSize(size));
    EXPECT_EQ(3, size);
    EXPECT_EQ(NOERROR, frozen->Contains(BoxStr(String("C")), contained));
    EXPECT_TRUE(contained);

    // A set that is not there is not a set to look at.
    EXPECT_EQ(nullptr, Collections::CreateUnmodifiableSet(nullptr).Get());
}

/**
 * A list that cannot be changed is asked about the things it holds and where
 * they are, it is walked, and it answers of the things that cannot be done to
 * it; what is put in the list underneath it is seen in it.
 */
TEST(CollectionsTest, TestAListThatCannotBeChangedIsAskedAboutIt)
{
    AutoPtr<IList> list = NewList();
    ASSERT_NE(nullptr, list.Get());
    list->Add(BoxStr(String("A")));
    list->Add(BoxStr(String("B")));
    list->Add(BoxStr(String("C")));

    AutoPtr<IList> frozen = Collections::CreateUnmodifiableList(list);
    ASSERT_NE(nullptr, frozen.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, frozen->GetSize(size));
    EXPECT_EQ(3, size);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, frozen->Get(0, obj));
    EXPECT_STREQ("A", UnboxStr(obj).string());
    EXPECT_EQ(NOERROR, frozen->Get(2, obj));
    EXPECT_STREQ("C", UnboxStr(obj).string());

    Integer index = -1;
    EXPECT_EQ(NOERROR, frozen->IndexOf(BoxStr(String("B")), index));
    EXPECT_EQ(1, index);
    EXPECT_EQ(NOERROR, frozen->LastIndexOf(BoxStr(String("B")), index));
    EXPECT_EQ(1, index);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, frozen->Contains(BoxStr(String("B")), contained));
    EXPECT_TRUE(contained);

    // Nothing is put in it, nothing is written over what is in it, nothing
    // is dropped out of it, and it is not emptied.
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozen->Add(BoxStr(String("D"))));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozen->Add(0, BoxStr(String("D"))));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozen->Set(0, BoxStr(String("D"))));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozen->Remove(BoxStr(String("A"))));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozen->Remove((Integer)0));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozen->Clear());
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            frozen->AddAll(ICollection::Probe(NewList())));

    std::vector<String> walked = StringsOf(frozen);
    ASSERT_EQ(3u, walked.size());
    EXPECT_STREQ("A", walked[0].string());
    EXPECT_STREQ("B", walked[1].string());
    EXPECT_STREQ("C", walked[2].string());

    // What is put in the list underneath is seen in the list that cannot be
    // changed.
    EXPECT_EQ(NOERROR, list->Add(BoxStr(String("D"))));
    EXPECT_EQ(NOERROR, frozen->Get(3, obj));
    EXPECT_STREQ("D", UnboxStr(obj).string());
    EXPECT_EQ(NOERROR, frozen->GetSize(size));
    EXPECT_EQ(4, size);

    // A list that is not there is not a list to look at.
    EXPECT_EQ(nullptr, Collections::CreateUnmodifiableList(nullptr).Get());
}

/**
 * What is locked is asked about the things it holds and is given the things
 * put in it: it is a way of looking at the thing it wraps, and it is locked
 * with what it is given to be locked with, or with itself.
 */
TEST(CollectionsTest, TestWhatIsLockedIsAskedAboutItAndGivenTo)
{
    AutoPtr<IList> list = NewList();
    ASSERT_NE(nullptr, list.Get());
    list->Add(BoxStr(String("A")));
    list->Add(BoxStr(String("B")));

    // A mutex that is not given is the thing that is locked itself.
    AutoPtr<IList> locked = Collections::CreateSynchronizedList(list, nullptr);
    ASSERT_NE(nullptr, locked.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, locked->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, locked->Get(0, obj));
    EXPECT_STREQ("A", UnboxStr(obj).string());

    Boolean contained = false;
    EXPECT_EQ(NOERROR, locked->Contains(BoxStr(String("B")), contained));
    EXPECT_TRUE(contained);

    // What is put in what is locked is put in the list underneath it.
    EXPECT_EQ(NOERROR, locked->Add(BoxStr(String("C"))));
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(3, size);

    std::vector<String> walked = StringsOf(locked);
    ASSERT_EQ(3u, walked.size());
    EXPECT_STREQ("A", walked[0].string());
    EXPECT_STREQ("B", walked[1].string());
    EXPECT_STREQ("C", walked[2].string());

    // What is dropped out of what is locked is dropped out of the list
    // underneath it, and emptying it empties that list.
    EXPECT_EQ(NOERROR, locked->Remove(BoxStr(String("A"))));
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(2, size);

    EXPECT_EQ(NOERROR, locked->Clear());
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(0, size);

    // A set is locked the same way.
    AutoPtr<ISet> set = NewSet();
    ASSERT_NE(nullptr, set.Get());
    set->Add(BoxStr(String("A")));

    AutoPtr<ISet> lockedSet = Collections::CreateSynchronizedSet(set, nullptr);
    ASSERT_NE(nullptr, lockedSet.Get());
    EXPECT_EQ(NOERROR, lockedSet->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, lockedSet->Add(BoxStr(String("B"))));
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(2, size);

    // A collection is locked the same way.
    AutoPtr<IList> another = NewList();
    ASSERT_NE(nullptr, another.Get());
    another->Add(BoxStr(String("A")));

    AutoPtr<ICollection> lockedCollection =
            Collections::CreateSynchronizedCollection(
                    ICollection::Probe(another), nullptr);
    ASSERT_NE(nullptr, lockedCollection.Get());
    EXPECT_EQ(NOERROR, lockedCollection->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, lockedCollection->Contains(BoxStr(String("A")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, lockedCollection->Add(BoxStr(String("B"))));
    EXPECT_EQ(NOERROR, another->GetSize(size));
    EXPECT_EQ(2, size);

    // None of them is made of nothing at all.
    EXPECT_EQ(nullptr, Collections::CreateSynchronizedList(nullptr, nullptr).Get());
    EXPECT_EQ(nullptr, Collections::CreateSynchronizedSet(nullptr, nullptr).Get());
    EXPECT_EQ(nullptr,
            Collections::CreateSynchronizedCollection(nullptr, nullptr).Get());
}

/**
 * The empty set, the empty list and the empty map hold nothing at all, and
 * they are answered of nothing; they are the same ones every time they are
 * asked for.
 */
TEST(CollectionsTest, TestTheEmptySetTheEmptyListAndTheEmptyMapHoldNothing)
{
    AutoPtr<ISet> emptySet = Collections::GetEmptySet();
    ASSERT_NE(nullptr, emptySet.Get());

    Boolean empty = false;
    EXPECT_EQ(NOERROR, emptySet->IsEmpty(empty));
    EXPECT_TRUE(empty);

    Integer size = -1;
    EXPECT_EQ(NOERROR, emptySet->GetSize(size));
    EXPECT_EQ(0, size);

    Boolean contained = true;
    EXPECT_EQ(NOERROR, emptySet->Contains(BoxStr(String("A")), contained));
    EXPECT_FALSE(contained);

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, emptySet->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());
    std::vector<String> walked = Walk(it);
    EXPECT_EQ(0u, walked.size());

    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, emptySet->Add(BoxStr(String("A"))));

    AutoPtr<IList> emptyList = Collections::GetEmptyList();
    ASSERT_NE(nullptr, emptyList.Get());
    EXPECT_EQ(NOERROR, emptyList->IsEmpty(empty));
    EXPECT_TRUE(empty);
    EXPECT_EQ(NOERROR, emptyList->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, emptyList->Contains(BoxStr(String("A")), contained));
    EXPECT_FALSE(contained);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, emptyList->Get(0, obj));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, emptyList->Add(BoxStr(String("A"))));

    AutoPtr<IMap> emptyMap = Collections::GetEmptyMap();
    ASSERT_NE(nullptr, emptyMap.Get());
    EXPECT_EQ(NOERROR, emptyMap->IsEmpty(empty));
    EXPECT_TRUE(empty);
    EXPECT_EQ(NOERROR, emptyMap->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, emptyMap->ContainsKey(BoxStr(String("A")), contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, emptyMap->Get(BoxStr(String("A")), obj));
    EXPECT_EQ(nullptr, obj.Get());
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            emptyMap->Put(BoxStr(String("A")), BoxStr(String("a"))));

    // They are the same ones every time they are asked for.
    EXPECT_EQ(emptySet.Get(), Collections::GetEmptySet().Get());
    EXPECT_EQ(emptyList.Get(), Collections::GetEmptyList().Get());
    EXPECT_EQ(emptyMap.Get(), Collections::GetEmptyMap().Get());

    // The walk of nothing hands back nothing, and so does the going over of
    // nothing.
    AutoPtr<IIterator> nothing = Collections::GetEmptyIterator();
    ASSERT_NE(nullptr, nothing.Get());
    Boolean hasNext = true;
    EXPECT_EQ(NOERROR, nothing->HasNext(hasNext));
    EXPECT_FALSE(hasNext);
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, nothing->Next(obj));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, nothing->Remove());

    AutoPtr<IEnumeration> none = Collections::GetEmptyEnumeration();
    ASSERT_NE(nullptr, none.Get());
    Boolean hasMore = true;
    EXPECT_EQ(NOERROR, none->HasMoreElements(hasMore));
    EXPECT_FALSE(hasMore);
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, none->NextElement(obj));
}

/**
 * A map of one pair is made of the pair it is given: it is asked for what is
 * under the key of the pair, and for nothing else.
 */
TEST(CollectionsTest, TestAMapOfOnePairIsMadeOfThePair)
{
    AutoPtr<IMap> map = Collections::CreateSingletonMap(
            BoxStr(String("key")), BoxStr(String("value")));
    ASSERT_NE(nullptr, map.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, map->Get(BoxStr(String("key")), value));
    EXPECT_STREQ("value", UnboxStr(value).string());

    Boolean contained = false;
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxStr(String("key")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, map->ContainsValue(BoxStr(String("value")), contained));
    EXPECT_TRUE(contained);

    // Nothing else is in it.
    value = BoxStr(String("not nothing"));
    EXPECT_EQ(NOERROR, map->Get(BoxStr(String("other")), value));
    EXPECT_EQ(nullptr, value.Get());
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxStr(String("other")), contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, map->ContainsValue(BoxStr(String("other")), contained));
    EXPECT_FALSE(contained);

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    EXPECT_EQ(NOERROR, keys->GetSize(size));
    EXPECT_EQ(1, size);

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    EXPECT_EQ(NOERROR, entries->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * The comparator of the other way round says of two things what the natural
 * order, or another order, says of them the other way round.
 */
TEST(CollectionsTest, TestTheComparatorOfTheOtherWayRound)
{
    AutoPtr<IComparator> reversed = Collections::ReverseOrder();
    ASSERT_NE(nullptr, reversed.Get());

    Integer cmp = 0;
    // The natural order says that A is under B; the other way round of it
    // says that A is above B.
    EXPECT_EQ(NOERROR, reversed->Compare(BoxStr(String("A")),
            BoxStr(String("B")), cmp));
    EXPECT_GT(cmp, 0);

    EXPECT_EQ(NOERROR, reversed->Compare(BoxStr(String("B")),
            BoxStr(String("A")), cmp));
    EXPECT_LT(cmp, 0);

    EXPECT_EQ(NOERROR, reversed->Compare(BoxStr(String("A")),
            BoxStr(String("A")), cmp));
    EXPECT_EQ(0, cmp);

    // The other way round of another order is that order the other way
    // round.
    AutoPtr<IComparator> insensitive =
            StringUtils::GetStringCASE_INSENSITIVE_ORDER();
    ASSERT_NE(nullptr, insensitive.Get());

    AutoPtr<IComparator> reversedInsensitive = Collections::ReverseOrder(insensitive);
    ASSERT_NE(nullptr, reversedInsensitive.Get());
    EXPECT_NE(reversedInsensitive.Get(), insensitive.Get());

    EXPECT_EQ(NOERROR, reversedInsensitive->Compare(BoxStr(String("a")),
            BoxStr(String("B")), cmp));
    EXPECT_GT(cmp, 0);

    EXPECT_EQ(NOERROR, reversedInsensitive->Compare(BoxStr(String("B")),
            BoxStr(String("a")), cmp));
    EXPECT_LT(cmp, 0);

    EXPECT_EQ(NOERROR, reversedInsensitive->Compare(BoxStr(String("a")),
            BoxStr(String("A")), cmp));
    EXPECT_EQ(0, cmp);

    // The other way round of no order at all is the other way round of the
    // natural order.
    AutoPtr<IComparator> reversedNothing = Collections::ReverseOrder(nullptr);
    ASSERT_NE(nullptr, reversedNothing.Get());
    EXPECT_EQ(NOERROR, reversedNothing->Compare(BoxStr(String("A")),
            BoxStr(String("B")), cmp));
    EXPECT_GT(cmp, 0);
}


//-----------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/CollectionsTest.java
//
// Each one says which Android test method it came from. Where Java throws
// UnsupportedOperationException, the component answers with
// E_UNSUPPORTED_OPERATION_EXCEPTION.
//-----------------------------------------------------------------------------

/**
 * Android CollectionsTest.test_unmodifiableSortedMapLjava_util_SortedMap: a
 * sorted map wrapped so that it cannot be changed is asked about what it
 * holds, and it answers of the things that cannot be done to it; what is put
 * in the map underneath it is seen in it.
 */
TEST(CollectionsTest, ASortedMapThatCannotBeChangedIsAskedAboutIt)
{
    AutoPtr<IMap> map;
    EXPECT_EQ(NOERROR, CTreeMap::New(IID_IMap, (IInterface**)&map));
    ASSERT_NE(nullptr, map.Get());

    const char* KEYS[] = { "a", "b", "c" };
    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, map->Put(BoxStr(String(KEYS[i])),
                BoxStr(String::Format("%d", i * 10))));
    }

    AutoPtr<ISortedMap> sortedMap = ISortedMap::Probe(map);
    ASSERT_NE(nullptr, sortedMap.Get());

    AutoPtr<ISortedMap> frozen = Collections::CreateUnmodifiableSortedMap(
            sortedMap);
    ASSERT_NE(nullptr, frozen.Get()) << "a sorted map that is there is one"
            << " to wrap";

    AutoPtr<IMap> frozenAsMap = IMap::Probe(frozen);
    ASSERT_NE(nullptr, frozenAsMap.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, frozenAsMap->GetSize(size));
    EXPECT_EQ(3, size);

    for (Integer i = 0; i < 3; i++) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, frozenAsMap->Get(BoxStr(String(KEYS[i])), value));
        EXPECT_STREQ(String::Format("%d", i * 10).string(),
                UnboxStr(value).string()) << "key: " << KEYS[i];

        Boolean holds = false;
        EXPECT_EQ(NOERROR, frozenAsMap->ContainsKey(BoxStr(String(KEYS[i])),
                holds));
        EXPECT_TRUE(holds) << "key: " << KEYS[i];
    }

    // Its two ends, and what it is cut into, are the map underneath it.
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, frozen->FirstKey(key));
    EXPECT_STREQ("a", UnboxStr(key).string());
    key = nullptr;
    EXPECT_EQ(NOERROR, frozen->LastKey(key));
    EXPECT_STREQ("c", UnboxStr(key).string());

    AutoPtr<ISortedMap> cut;
    EXPECT_EQ(NOERROR, frozen->HeadMap(BoxStr(String("c")), cut));
    ASSERT_NE(nullptr, cut.Get());
    EXPECT_EQ(NOERROR, IMap::Probe(cut)->GetSize(size));
    EXPECT_EQ(2, size);

    // Nothing is put in it, nothing is dropped out of it, and it is not
    // emptied.
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            frozenAsMap->Put(BoxStr(String("z")), BoxStr(String("9"))));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            frozenAsMap->Remove(BoxStr(String("a"))));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozenAsMap->Clear());
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozenAsMap->PutAll(
            Collections::CreateSingletonMap(BoxStr(String("z")),
                    BoxStr(String("9")))));

    // Nor through what it is cut into.
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            IMap::Probe(cut)->Put(BoxStr(String("z")), BoxStr(String("9"))));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, IMap::Probe(cut)->Clear());

    EXPECT_EQ(NOERROR, frozenAsMap->GetSize(size));
    EXPECT_EQ(3, size);

    // Its keys, its pairs and its values cannot be changed either.
    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, frozenAsMap->GetKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, keys->Add(BoxStr(
            String("z"))));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, keys->Clear());

    AutoPtr<ISet> pairs;
    EXPECT_EQ(NOERROR, frozenAsMap->GetEntrySet(pairs));
    ASSERT_NE(nullptr, pairs.Get());
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, pairs->Clear());

    AutoPtr<ICollection> values;
    EXPECT_EQ(NOERROR, frozenAsMap->GetValues(values));
    ASSERT_NE(nullptr, values.Get());
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, values->Clear());

    // What is put in the map underneath is seen in it: it is a way of looking
    // at that map, and not a copy of it.
    EXPECT_EQ(NOERROR, map->Put(BoxStr(String("d")), BoxStr(String("40"))));
    EXPECT_EQ(NOERROR, frozenAsMap->GetSize(size));
    EXPECT_EQ(4, size);
    AutoPtr<IInterface> added;
    EXPECT_EQ(NOERROR, frozenAsMap->Get(BoxStr(String("d")), added));
    EXPECT_STREQ("40", UnboxStr(added).string());

    // A map that is not there is not a map to look at.
    EXPECT_EQ(nullptr, Collections::CreateUnmodifiableSortedMap(
            nullptr).Get());
}

/**
 * Android CollectionsTest.test_unmodifiable_toString_methods (HARMONY-552):
 * what a set that cannot be changed says of itself is what the set underneath
 * it says of itself - not the name of the thing that wraps it.
 */
TEST(CollectionsTest, WhatASetThatCannotBeChangedSaysOfItself)
{
    AutoPtr<ISet> set = NewSet();
    ASSERT_NE(nullptr, set.Get());
    set->Add(BoxStr(String("a")));
    set->Add(BoxStr(String("b")));

    AutoPtr<ISet> frozen = Collections::CreateUnmodifiableSet(set);
    ASSERT_NE(nullptr, frozen.Get());

    String said = Object::ToString(frozen);
    String saidByTheSet = Object::ToString(set);
    EXPECT_STREQ(saidByTheSet.string(), said.string());
    EXPECT_LE(0, said.IndexOf("a")) << said.string();
    EXPECT_LE(0, said.IndexOf("b")) << said.string();
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * A set that says it holds one thing but hands over no walk over it. java walks
 * the iterator it is answered with, so every ask below is a
 * NullPointerException there; followed into nothing, it was a segmentation
 * fault here.
 */
class SetWithoutAnIterator
    : public AbstractSet
{
public:
    COMO_INTERFACE_DECL()

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 1;
        return NOERROR;
    }

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        it = nullptr;
        return NOERROR;
    }

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        return AbstractCollection::Contains(obj, result);
    }
};

COMO_INTERFACE_IMPL_1(SetWithoutAnIterator, AbstractSet, ISet);

TEST(CollectionsTest, ASetThatHandsOverNoWalkIsRefused)
{
    AutoPtr<SetWithoutAnIterator> set = new SetWithoutAnIterator();
    ASSERT_NE(nullptr, set.Get());
    AutoPtr<ISet> walked = (ISet*)set.Get();

    AutoPtr<IInterface> one = CoreUtils::Box((Integer)1);

    Boolean answer = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, walked->Contains(one, answer));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, walked->Contains(nullptr, answer));

    Array<IInterface*>* held = nullptr;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, walked->ToArray(&held));
    EXPECT_EQ(nullptr, held);

    Boolean changed = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, walked->Remove(one, &changed));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, walked->Clear());
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            walked->ContainsAll((ICollection*)walked.Get(), answer));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, walked->AddAll((ICollection*)walked.Get(), &changed));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, walked->RemoveAll((ICollection*)walked.Get(), &changed));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, walked->RetainAll((ICollection*)walked.Get(), &changed));

    Long hash = 0;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            IObject::Probe((IInterface*)walked.Get())->GetHashCode(hash));

    // And one made unchangeable over it has the same nothing to walk.
    AutoPtr<ISet> frozen = Collections::CreateUnmodifiableSet(walked);
    ASSERT_NE(nullptr, frozen.Get());
    AutoPtr<IIterator> it;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, frozen->GetIterator(it));
    EXPECT_EQ(nullptr, it.Get());
}
