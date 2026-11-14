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
#include "como.core.CInteger.h"
#include <como/core/Thread.h>
#include <como/core/StringUtils.h>
#include <como/util/AbstractSet.h>
#include <como/util/AbstractMap.h>
#include <como/util/IdentityHashMap.h>
#include <como/util/Timer.h>
#include "como.io.CStringReader.h"
#include "como.io.IReader.h"

#include <como/util/ResourceBundle.h>
#include <como/util/Scanner.h>
#include <como/util/TimerTask.h>
#include <como/util/Collections.h>
#include <como/util/Arrays.h>
#include "como.core.ICharSequence.h"
#include "como.core.IInteger.h"
#include "como.core.ISynchronize.h"
#include "como.util.CRandom.h"
#include "como.util.IRandom.h"
#include "como.util.CArrayList.h"
#include <como/util/AbstractCollection.h>
#include "como.util.IListIterator.h"
#include <como/util/AbstractList.h>
#include "como.util.CVector.h"
#include "como.util.IVector.h"
#include "como.util.IArrayList.h"
#include "como.util.CLinkedList.h"
#include "como.util.CTreeMap.h"
#include "como.util.ISortedSet.h"
#include "como.util.CTreeSet.h"
#include "como.util.CHashSet.h"
#include "como.util.ICollection.h"
#include "como.util.IComparator.h"
#include "como.util.IEnumeration.h"
#include "como.util.IIterator.h"
#include "como.util.IList.h"
#include "como.util.CHashMap.h"
#include "como.util.IQueue.h"
#include "como.util.IDeque.h"
#include "como.util.CArrayDeque.h"
#include "como.util.IMap.h"
#include "como.util.CHashtable.h"
#include "como.util.concurrent.CConcurrentHashMap.h"
#include "como.util.CSimpleEntry.h"
#include "como.util.CLinkedHashMap.h"
#include "como.util.ISet.h"
#include "como.util.ISortedMap.h"
#include <comoobj.h>
#include <sys/stat.h>
#include <unistd.h>
#include <atomic>
#include <thread>
#include <chrono>
#include <gtest/gtest.h>
#include <vector>

using namespace como;
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::E_UNSUPPORTED_OPERATION_EXCEPTION;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NUMBER_FORMAT_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::CoreUtils;
using como::util::AbstractSet;
using como::core::E_CLASS_CAST_EXCEPTION;
using como::core::ICharSequence;
using como::core::IID_ICharSequence;
using como::core::IInteger;
using como::core::IID_IInteger;
using como::core::StringUtils;
using como::util::CArrayList;
using como::util::CTreeMap;
using como::util::ISortedSet;
using como::util::IID_ISortedSet;
using como::util::IID_ISortedMap;
using como::util::CTreeSet;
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
using como::util::IID_IIterator;
using como::core::IID_IIterable;
using como::util::IID_IListIterator;
using como::util::IList;
using como::util::CHashMap;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::IQueue;
using como::util::IID_IDeque;
using como::util::IDeque;
using como::util::CArrayDeque;
using como::util::IdentityHashMap;
using como::util::TimerTask;
using como::util::ResourceBundle;
using como::util::PropertyResourceBundle;
using como::util::E_MISSING_RESOURCE_EXCEPTION;
using como::util::Scanner;
using como::util::ResourceBundle;
using como::util::PropertyResourceBundle;
using como::util::E_MISSING_RESOURCE_EXCEPTION;
using como::util::Scanner;
using como::util::ResourceBundle;
using como::util::PropertyResourceBundle;
using como::util::E_MISSING_RESOURCE_EXCEPTION;
using como::util::Scanner;
using como::io::CStringReader;
using como::io::IReader;
using como::util::ResourceBundle;
using como::util::PropertyResourceBundle;
using como::util::E_MISSING_RESOURCE_EXCEPTION;
using como::util::Scanner;
using como::io::IID_IReader;
using como::util::Timer;
using como::util::IMap;
using como::util::CHashtable;
using como::util::concurrent::CConcurrentHashMap;
using como::util::IID_IMapEntry;
using como::util::CSimpleEntry;
using como::util::CLinkedHashMap;
using como::util::IMapEntry;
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
 * Removing from the empty map is answered, not refused: java's
 * Collections.emptyMap() takes the key and answers null for it, the way any
 * map answers for a key it does not hold. What is left behind is nothing.
 *
 * A caller that does not want the value passes nothing for it - the contract
 * of IMap::Remove says so - and that is the caller this case is about: the
 * answer it must get is the same one.
 */
TEST(CollectionsTest, TestRemovingFromTheEmptyMapIsAnswered)
{
    AutoPtr<IMap> emptyMap = Collections::GetEmptyMap();
    ASSERT_NE(nullptr, emptyMap.Get());

    AutoPtr<IInterface> prev;
    EXPECT_EQ(NOERROR, emptyMap->Remove(BoxStr(String("A")), &prev));
    EXPECT_EQ(nullptr, prev.Get());

    EXPECT_EQ(NOERROR, emptyMap->Remove(BoxStr(String("A")), nullptr));

    Integer size = -1;
    EXPECT_EQ(NOERROR, emptyMap->GetSize(size));
    EXPECT_EQ(0, size);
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

//-------------------------------------------------------------------------
// test_synchronizedMapLjava_util_Map of harmony's CollectionsTest: the map a
// caller hands to more than one thread, whose questions are answered with the
// map held.
//-------------------------------------------------------------------------

TEST(CollectionsTest, WhatGoesThroughTheLockedMapIsInTheMap)
{
    AutoPtr<IMap> backing;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&backing));
    AutoPtr<IMap> locked = Collections::CreateSynchronizedMap(backing.Get(), nullptr);
    ASSERT_TRUE(locked != nullptr);
    // The wrapper is not the map it wraps.
    EXPECT_TRUE(locked.Get() != backing.Get());

    // What is put through the wrapper is in the map itself.
    AutoPtr<IInterface> previous;
    ASSERT_EQ(NOERROR, locked->Put(BoxStr(String("a")), BoxStr(String("1")), (IInterface**)&previous));
    EXPECT_TRUE(previous == nullptr);
    AutoPtr<IInterface> fromBacking;
    ASSERT_EQ(NOERROR, backing->Get(BoxStr(String("a")), fromBacking));
    ASSERT_TRUE(fromBacking != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(fromBacking)).Equals(String("1")));

    // And what is put in the map itself is answered through the wrapper.
    ASSERT_EQ(NOERROR, backing->Put(BoxStr(String("b")), BoxStr(String("2"))));
    AutoPtr<IInterface> fromWrapper;
    ASSERT_EQ(NOERROR, locked->Get(BoxStr(String("b")), fromWrapper));
    ASSERT_TRUE(fromWrapper != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(fromWrapper)).Equals(String("2")));

    // What the map is asked about, the wrapper answers the same.
    Integer size = -1;
    ASSERT_EQ(NOERROR, locked->GetSize(size));
    EXPECT_EQ(2, size);
    Boolean there = false;
    ASSERT_EQ(NOERROR, locked->ContainsKey(BoxStr(String("a")), there));
    EXPECT_TRUE(there);
    ASSERT_EQ(NOERROR, locked->ContainsValue(BoxStr(String("2")), there));
    EXPECT_TRUE(there);

    // What comes out is the value that was there.
    AutoPtr<IInterface> removed;
    ASSERT_EQ(NOERROR, locked->Remove(BoxStr(String("a")), (IInterface**)&removed));
    ASSERT_TRUE(removed != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(removed)).Equals(String("1")));
    ASSERT_EQ(NOERROR, backing->GetSize(size));
    EXPECT_EQ(1, size);
}

TEST(CollectionsTest, TheLockedMapStillReadsAsTheMapItWraps)
{
    AutoPtr<IMap> backing;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&backing));
    AutoPtr<IMap> locked = Collections::CreateSynchronizedMap(backing.Get(), nullptr);
    ASSERT_TRUE(locked != nullptr);
    ASSERT_EQ(NOERROR, backing->Put(BoxStr(String("k")), BoxStr(String("v"))));

    // A map equals itself, and it equals the map it wraps - what is wrapped is
    // the same pairs.
    Boolean equal = false;
    ASSERT_EQ(NOERROR, locked->Equals((IInterface*)(IMap*)locked.Get(), equal));
    EXPECT_TRUE(equal);
    ASSERT_EQ(NOERROR, locked->Equals((IInterface*)(IMap*)backing.Get(), equal));
    EXPECT_TRUE(equal);

    // What the map hands over, the wrapper hands over as well.
    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, locked->GetKeySet(keys));
    ASSERT_TRUE(keys != nullptr);
    Integer size = -1;
    ASSERT_EQ(NOERROR, keys->GetSize(size));
    EXPECT_EQ(1, size);
    AutoPtr<ICollection> values;
    ASSERT_EQ(NOERROR, locked->GetValues(values));
    ASSERT_TRUE(values != nullptr);
    ASSERT_EQ(NOERROR, values->GetSize(size));
    EXPECT_EQ(1, size);
    AutoPtr<ISet> entries;
    ASSERT_EQ(NOERROR, locked->GetEntrySet(entries));
    ASSERT_TRUE(entries != nullptr);
    ASSERT_EQ(NOERROR, entries->GetSize(size));
    EXPECT_EQ(1, size);

    // Emptying it through the wrapper empties the map.
    ASSERT_EQ(NOERROR, locked->Clear());
    Boolean empty = false;
    ASSERT_EQ(NOERROR, backing->IsEmpty(empty));
    EXPECT_TRUE(empty);
    // And nothing that is not there is answered as something.
    AutoPtr<IInterface> none;
    ASSERT_EQ(NOERROR, locked->Get(BoxStr(String("k")), none));
    EXPECT_TRUE(none == nullptr);
    AutoPtr<IInterface> removed;
    ASSERT_EQ(NOERROR, locked->Remove(BoxStr(String("k")), (IInterface**)&removed));
    EXPECT_TRUE(removed == nullptr);
}

TEST(CollectionsTest, ALockedMapOfNothingIsNotAMap)
{
    // What is not there cannot be locked, and the answer says so rather than
    // wrapping nothing.
    EXPECT_TRUE(Collections::CreateSynchronizedMap(nullptr, nullptr).Get() == nullptr);
    EXPECT_TRUE(Collections::CreateSynchronizedMap(nullptr).Get() == nullptr);
}

//-------------------------------------------------------------------------
// test_synchronizedSortedMap / test_synchronizedSortedSet /
// test_unmodifiableSortedSet of harmony's CollectionsTest: the wrappers that
// keep order, and the runs they hand over.
//-------------------------------------------------------------------------

TEST(CollectionsTest, ASortedSetThatIsLockedAsksTheSetItWraps)
{
    AutoPtr<ISortedSet> backing;
    ASSERT_EQ(NOERROR, CTreeSet::New(IID_ISortedSet, (IInterface**)&backing));
    AutoPtr<ISortedSet> locked = Collections::CreateSynchronizedSortedSet(backing.Get(), nullptr);
    ASSERT_TRUE(locked != nullptr);

    Boolean modified = false;
    ASSERT_EQ(NOERROR, locked->Add(BoxStr(String("b")), &modified));
    EXPECT_TRUE(modified);
    ASSERT_EQ(NOERROR, locked->Add(BoxStr(String("a")), &modified));
    ASSERT_EQ(NOERROR, locked->Add(BoxStr(String("c")), &modified));
    // What went in through the wrapper is in the set itself.
    Integer size = -1;
    ASSERT_EQ(NOERROR, ISet::Probe(backing.Get())->GetSize(size));
    EXPECT_EQ(3, size);

    // The order is the set's own: first and last are the ends of it.
    AutoPtr<IInterface> first, last;
    ASSERT_EQ(NOERROR, locked->First(first));
    ASSERT_EQ(NOERROR, locked->Last(last));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(first)).Equals(String("a")));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(last)).Equals(String("c")));

    // A run of it is a run of it, and takes what is added as well.
    AutoPtr<ISortedSet> head;
    ASSERT_EQ(NOERROR, locked->HeadSet(BoxStr(String("b")), head));
    ASSERT_TRUE(head != nullptr);
    ASSERT_EQ(NOERROR, ISet::Probe(head.Get())->GetSize(size));
    EXPECT_EQ(1, size);
    ASSERT_EQ(NOERROR, head->Add(BoxStr(String("aa")), &modified));
    ASSERT_EQ(NOERROR, ISet::Probe(backing.Get())->GetSize(size));
    EXPECT_EQ(4, size);

    // The set now holds {a, aa, b, c}: what stands at "b" and after it is two
    // ("aa" stands before "b", which is the whole point of asking the set).
    AutoPtr<ISortedSet> tail;
    ASSERT_EQ(NOERROR, locked->TailSet(BoxStr(String("b")), tail));
    ASSERT_TRUE(tail != nullptr);
    ASSERT_EQ(NOERROR, ISet::Probe(tail.Get())->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<ISortedSet> middle;
    ASSERT_EQ(NOERROR, locked->SubSet(BoxStr(String("a")), BoxStr(String("b")), middle));
    ASSERT_TRUE(middle != nullptr);
    ASSERT_EQ(NOERROR, ISet::Probe(middle.Get())->GetSize(size));
    EXPECT_EQ(2, size);

    // A set kept in its natural order has no comparator of its own.
    AutoPtr<IComparator> order;
    ASSERT_EQ(NOERROR, locked->Comparator(order));
    EXPECT_TRUE(order == nullptr);
}

TEST(CollectionsTest, ASortedMapThatIsLockedAsksTheMapItWraps)
{
    AutoPtr<ISortedMap> backing;
    ASSERT_EQ(NOERROR, CTreeMap::New(IID_ISortedMap, (IInterface**)&backing));
    AutoPtr<ISortedMap> locked = Collections::CreateSynchronizedSortedMap(backing.Get(), nullptr);
    ASSERT_TRUE(locked != nullptr);

    AutoPtr<IInterface> previous;
    ASSERT_EQ(NOERROR, IMap::Probe(locked.Get())->Put(BoxStr(String("b")), BoxStr(String("2")), (IInterface**)&previous));
    ASSERT_EQ(NOERROR, IMap::Probe(locked.Get())->Put(BoxStr(String("a")), BoxStr(String("1"))));

    // What went in through the wrapper is in the map itself.
    AutoPtr<IInterface> fromBacking;
    ASSERT_EQ(NOERROR, IMap::Probe(backing.Get())->Get(BoxStr(String("a")), fromBacking));
    ASSERT_TRUE(fromBacking != nullptr);

    // The order is the map's own.
    AutoPtr<IInterface> firstKey, lastKey;
    ASSERT_EQ(NOERROR, locked->FirstKey(firstKey));
    ASSERT_EQ(NOERROR, locked->LastKey(lastKey));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(firstKey)).Equals(String("a")));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(lastKey)).Equals(String("b")));

    // A run of it is a run of it: what the map answers, the run answers.
    AutoPtr<ISortedMap> head;
    ASSERT_EQ(NOERROR, locked->HeadMap(BoxStr(String("b")), head));
    ASSERT_TRUE(head != nullptr);
    Integer size = -1;
    ASSERT_EQ(NOERROR, IMap::Probe(head.Get())->GetSize(size));
    EXPECT_EQ(1, size);
    AutoPtr<ISortedMap> tail;
    ASSERT_EQ(NOERROR, locked->TailMap(BoxStr(String("a")), tail));
    ASSERT_TRUE(tail != nullptr);
    ASSERT_EQ(NOERROR, IMap::Probe(tail.Get())->GetSize(size));
    EXPECT_EQ(2, size);
    AutoPtr<ISortedMap> middle;
    ASSERT_EQ(NOERROR, locked->SubMap(BoxStr(String("a")), BoxStr(String("b")), middle));
    ASSERT_TRUE(middle != nullptr);
    ASSERT_EQ(NOERROR, IMap::Probe(middle.Get())->GetSize(size));
    EXPECT_EQ(1, size);
}

TEST(CollectionsTest, ASortedSetThatCannotBeChangedRefusesAndItsRunsToo)
{
    AutoPtr<ISortedSet> backing;
    ASSERT_EQ(NOERROR, CTreeSet::New(IID_ISortedSet, (IInterface**)&backing));
    Boolean modified = false;
    ASSERT_EQ(NOERROR, backing->Add(BoxStr(String("a")), &modified));
    ASSERT_EQ(NOERROR, backing->Add(BoxStr(String("b")), &modified));
    ASSERT_EQ(NOERROR, backing->Add(BoxStr(String("c")), &modified));

    AutoPtr<ISortedSet> fixed = Collections::CreateUnmodifiableSortedSet(backing.Get());
    ASSERT_TRUE(fixed != nullptr);

    // What cannot be changed refuses to be changed, and answers what it holds.
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, fixed->Add(BoxStr(String("d")), &modified));
    Integer size = -1;
    ASSERT_EQ(NOERROR, ISet::Probe(fixed.Get())->GetSize(size));
    EXPECT_EQ(3, size);
    AutoPtr<IInterface> first;
    ASSERT_EQ(NOERROR, fixed->First(first));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(first)).Equals(String("a")));

    // What it hands over cannot be changed either.
    AutoPtr<ISortedSet> head;
    ASSERT_EQ(NOERROR, fixed->HeadSet(BoxStr(String("b")), head));
    ASSERT_TRUE(head != nullptr);
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, head->Add(BoxStr(String("aa")), &modified));
    ASSERT_EQ(NOERROR, ISet::Probe(head.Get())->GetSize(size));
    EXPECT_EQ(1, size);
    AutoPtr<ISortedSet> tail;
    ASSERT_EQ(NOERROR, fixed->TailSet(BoxStr(String("b")), tail));
    ASSERT_TRUE(tail != nullptr);
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, tail->Add(BoxStr(String("z")), &modified));
}

TEST(CollectionsTest, WhatIsNotThereIsNotWrappedInOrderEither)
{
    EXPECT_TRUE(Collections::CreateSynchronizedSortedMap(nullptr, nullptr).Get() == nullptr);
    EXPECT_TRUE(Collections::CreateSynchronizedSortedMap(nullptr).Get() == nullptr);
    EXPECT_TRUE(Collections::CreateSynchronizedSortedSet(nullptr, nullptr).Get() == nullptr);
    EXPECT_TRUE(Collections::CreateSynchronizedSortedSet(nullptr).Get() == nullptr);
    EXPECT_TRUE(Collections::CreateUnmodifiableSortedSet(nullptr).Get() == nullptr);
}

//-------------------------------------------------------------------------
// test_newSetFromMap_LMap of harmony's CollectionsTest: a set whose elements
// are the keys of a map - what the set holds is what the map is keyed by.
//-------------------------------------------------------------------------

TEST(CollectionsTest, ASetMadeOfAMapsKeysIsTheMap)
{
    AutoPtr<IMap> backing;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&backing));
    AutoPtr<ISet> set = Collections::CreateSetFromMap(backing.Get());
    ASSERT_TRUE(set != nullptr);

    // A key that went in is new; the same key again is not, and the map holds
    // it once.
    Boolean modified = false;
    ASSERT_EQ(NOERROR, set->Add(BoxStr(String("a")), &modified));
    EXPECT_TRUE(modified);
    ASSERT_EQ(NOERROR, set->Add(BoxStr(String("a")), &modified));
    EXPECT_FALSE(modified);
    Integer size = -1;
    ASSERT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(1, size);

    // What the set says the map says, and taking an element out takes the key
    // out of the map.
    Boolean there = false;
    ASSERT_EQ(NOERROR, set->Contains(BoxStr(String("a")), there));
    EXPECT_TRUE(there);
    ASSERT_EQ(NOERROR, backing->ContainsKey(BoxStr(String("a")), there));
    EXPECT_TRUE(there);
    ASSERT_EQ(NOERROR, set->Remove(BoxStr(String("a")), &modified));
    EXPECT_TRUE(modified);
    ASSERT_EQ(NOERROR, backing->ContainsKey(BoxStr(String("a")), there));
    EXPECT_FALSE(there);
    ASSERT_EQ(NOERROR, set->Remove(BoxStr(String("a")), &modified));
    EXPECT_FALSE(modified);
}

TEST(CollectionsTest, WhatIsInTheMapIsInTheSet)
{
    AutoPtr<IMap> backing;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&backing));
    AutoPtr<ISet> set = Collections::CreateSetFromMap(backing.Get());
    ASSERT_TRUE(set != nullptr);

    // What is put in the map is in the set, and what the set walks is what
    // the map is keyed by.
    ASSERT_EQ(NOERROR, backing->Put(BoxStr(String("x")), BoxStr(String("1"))));
    ASSERT_EQ(NOERROR, backing->Put(BoxStr(String("y")), BoxStr(String("2"))));
    Integer size = -1;
    ASSERT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(2, size);
    Boolean there = false;
    ASSERT_EQ(NOERROR, set->Contains(BoxStr(String("y")), there));
    EXPECT_TRUE(there);

    Array<IInterface*>* all = nullptr;
    ASSERT_EQ(NOERROR, set->ToArray(&all));
    ASSERT_TRUE(all != nullptr);
    EXPECT_EQ(2, all->GetLength());
    delete all;

    // The walk takes what it takes out of the map: the same set, the same
    // keys.
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, set->GetIterator(it));
    ASSERT_TRUE(it != nullptr);
    Boolean hasNext = false;
    ASSERT_EQ(NOERROR, it->HasNext(hasNext));
    ASSERT_TRUE(hasNext);
    AutoPtr<IInterface> one;
    ASSERT_EQ(NOERROR, it->Next(one));
    ASSERT_EQ(NOERROR, it->Remove());
    ASSERT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(1, size);
    ASSERT_EQ(NOERROR, backing->GetSize(size));
    EXPECT_EQ(1, size);

    // Emptying the set empties the map.
    ASSERT_EQ(NOERROR, set->Add(BoxStr(String("z")), NULL));
    ASSERT_EQ(NOERROR, set->Clear());
    Boolean empty = false;
    ASSERT_EQ(NOERROR, backing->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

TEST(CollectionsTest, WhatIsNotThereIsNotASetOfKeys)
{
    // What is not there cannot hold anything.
    EXPECT_TRUE(Collections::CreateSetFromMap(nullptr).Get() == nullptr);
}

//-------------------------------------------------------------------------
// test_asLifoQueue of harmony's CollectionsTest: a deque used as a queue, so
// that the last one in is the first one out.
//-------------------------------------------------------------------------

TEST(CollectionsTest, AQueueOfADequeTakesTheLastOneInFirst)
{
    AutoPtr<IDeque> deque;
    ASSERT_EQ(NOERROR, CArrayDeque::New(IID_IDeque, (IInterface**)&deque));
    AutoPtr<IQueue> queue = Collections::CreateAsLifoQueue(deque.Get());
    ASSERT_TRUE(queue != nullptr);

    Boolean changed = false;
    ASSERT_EQ(NOERROR, queue->Add(BoxStr(String("a")), &changed));
    ASSERT_EQ(NOERROR, queue->Add(BoxStr(String("b")), &changed));
    ASSERT_EQ(NOERROR, queue->Add(BoxStr(String("c")), &changed));

    // What went in last comes out first: the head is "c".
    AutoPtr<IInterface> head;
    ASSERT_EQ(NOERROR, queue->Peek(head));
    ASSERT_TRUE(head != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(head)).Equals(String("c")));
    ASSERT_EQ(NOERROR, queue->Element(head));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(head)).Equals(String("c")));

    ASSERT_EQ(NOERROR, queue->Poll(head));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(head)).Equals(String("c")));
    ASSERT_EQ(NOERROR, queue->Poll(head));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(head)).Equals(String("b")));
    AutoPtr<IInterface> taken;
    ASSERT_EQ(NOERROR, queue->Remove((IInterface**)&taken));
    ASSERT_TRUE(taken != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(taken)).Equals(String("a")));

    // A queue of nothing answers nothing to the questions that look, and
    // refuses the ones that must find something (java's NoSuchElement).
    ASSERT_EQ(NOERROR, queue->Poll(head));
    EXPECT_TRUE(head == nullptr);
    ASSERT_EQ(NOERROR, queue->Peek(head));
    EXPECT_TRUE(head == nullptr);
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, queue->Element(head));
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, queue->Remove((IInterface**)&taken));
}

TEST(CollectionsTest, WhatTheQueueHoldsIsTheDeque)
{
    AutoPtr<IDeque> deque;
    ASSERT_EQ(NOERROR, CArrayDeque::New(IID_IDeque, (IInterface**)&deque));
    AutoPtr<IQueue> queue = Collections::CreateAsLifoQueue(deque.Get());
    ASSERT_TRUE(queue != nullptr);

    Boolean changed = false;
    ASSERT_EQ(NOERROR, queue->Offer(BoxStr(String("x")), &changed));
    ASSERT_EQ(NOERROR, queue->Offer(BoxStr(String("y")), &changed));

    // The count and what is held are the deque's own.
    Integer size = -1;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetSize(size));
    EXPECT_EQ(2, size);
    ASSERT_EQ(NOERROR, ICollection::Probe(deque.Get())->GetSize(size));
    EXPECT_EQ(2, size);
    Boolean there = false;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->Contains(BoxStr(String("y")), there));
    EXPECT_TRUE(there);

    // The walk goes from what comes out first to what comes out last.
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->GetIterator(it));
    ASSERT_TRUE(it != nullptr);
    AutoPtr<IInterface> first;
    ASSERT_EQ(NOERROR, it->Next(first));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(first)).Equals(String("y")));

    // Emptying the view empties the deque.
    ASSERT_EQ(NOERROR, ICollection::Probe(queue.Get())->Clear());
    Boolean empty = false;
    ASSERT_EQ(NOERROR, ICollection::Probe(deque.Get())->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

TEST(CollectionsTest, WhatIsNotThereIsNotAQueueEither)
{
    EXPECT_TRUE(Collections::CreateAsLifoQueue(nullptr).Get() == nullptr);
}

//-------------------------------------------------------------------------
// test_checkType_Ljava_lang_Object_Ljava_lang_Class of harmony's
// CollectionsTest: a collection that checks what is put in against a type.
//-------------------------------------------------------------------------

TEST(CollectionsTest, WhatIsPutInOfTheWrongKindIsRefused)
{
    AutoPtr<IList> behind;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&behind));
    ASSERT_TRUE(behind != nullptr);
    AutoPtr<ICollection> checked = Collections::CreateCheckedCollection(
            ICollection::Probe(behind.Get()), IID_ICharSequence);
    ASSERT_TRUE(checked != nullptr);

    // What is of the type goes in; what is not is refused there and then.
    Boolean changed = false;
    ASSERT_EQ(NOERROR, checked->Add(BoxStr(String("a")), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, checked->Add(CoreUtils::Box(1).Get(), &changed));

    // Nothing of the wrong kind got in, which is the whole point of the check.
    Integer size = -1;
    ASSERT_EQ(NOERROR, checked->GetSize(size));
    EXPECT_EQ(1, size);
    ASSERT_EQ(NOERROR, ICollection::Probe(behind.Get())->GetSize(size));
    EXPECT_EQ(1, size);
}

TEST(CollectionsTest, WhatIsAskedOfItIsAskedOfTheCollection)
{
    AutoPtr<IList> behind;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&behind));
    AutoPtr<ICollection> checked = Collections::CreateCheckedCollection(
            ICollection::Probe(behind.Get()), IID_ICharSequence);
    ASSERT_TRUE(checked != nullptr);

    Boolean changed = false;
    ASSERT_EQ(NOERROR, checked->Add(BoxStr(String("a")), &changed));
    ASSERT_EQ(NOERROR, checked->Add(BoxStr(String("b")), &changed));

    // The questions are the collection's own.
    Integer size = -1;
    ASSERT_EQ(NOERROR, checked->GetSize(size));
    EXPECT_EQ(2, size);
    Boolean there = false;
    ASSERT_EQ(NOERROR, checked->Contains(BoxStr(String("b")), there));
    EXPECT_TRUE(there);
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, checked->GetIterator(it));
    ASSERT_TRUE(it != nullptr);
    AutoPtr<IInterface> first;
    ASSERT_EQ(NOERROR, it->Next(first));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(first)).Equals(String("a")));

    // A run with one element of the wrong kind in it is refused whole: what
    // java's checkedCopyOf does, so nothing is half added.
    AutoPtr<IList> wrong;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&wrong));
    ASSERT_EQ(NOERROR, ICollection::Probe(wrong.Get())->Add(BoxStr(String("c"))));
    ASSERT_EQ(NOERROR, ICollection::Probe(wrong.Get())->Add(CoreUtils::Box(2).Get()));
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION,
            checked->AddAll(ICollection::Probe(wrong.Get()), &changed));
    ASSERT_EQ(NOERROR, checked->GetSize(size));
    EXPECT_EQ(2, size);

    // A run of the right kind goes in whole.
    AutoPtr<IList> right;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&right));
    ASSERT_EQ(NOERROR, ICollection::Probe(right.Get())->Add(BoxStr(String("c"))));
    ASSERT_EQ(NOERROR, ICollection::Probe(right.Get())->Add(BoxStr(String("d"))));
    ASSERT_EQ(NOERROR, checked->AddAll(ICollection::Probe(right.Get()), &changed));
    EXPECT_TRUE(changed);
    ASSERT_EQ(NOERROR, checked->GetSize(size));
    EXPECT_EQ(4, size);

    // Taking out is not checked: what is of another kind is simply not there.
    ASSERT_EQ(NOERROR, checked->Remove(CoreUtils::Box(3).Get(), &changed));
    EXPECT_FALSE(changed);
    ASSERT_EQ(NOERROR, checked->Remove(BoxStr(String("a")), &changed));
    EXPECT_TRUE(changed);
    ASSERT_EQ(NOERROR, checked->GetSize(size));
    EXPECT_EQ(3, size);
}

TEST(CollectionsTest, WhatIsNotThereIsNotChecked)
{
    EXPECT_TRUE(Collections::CreateCheckedCollection(nullptr, IID_ICharSequence).Get() == nullptr);
}

TEST(CollectionsTest, AListChecksTheTwoWaysAPlainCollectionHasNot)
{
    AutoPtr<IList> behind;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&behind));
    AutoPtr<IList> checked = Collections::CreateCheckedList(behind.Get(), IID_ICharSequence);
    ASSERT_TRUE(checked != nullptr);

    Boolean changed = false;
    ASSERT_EQ(NOERROR, checked->Add(BoxStr(String("a")), &changed));
    ASSERT_EQ(NOERROR, checked->Add(BoxStr(String("b")), &changed));

    // Putting something in at a place, and setting a place: the two ways in a
    // list has of its own, both checked.
    AutoPtr<IInterface> wrong = CoreUtils::Box(1);
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, checked->Set(0, wrong.Get()));
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, checked->Add(1, wrong.Get()));

    // The right kind goes in at both places, and the set answers what it
    // replaced.
    AutoPtr<IInterface> previous;
    ASSERT_EQ(NOERROR, checked->Set(0, BoxStr(String("z")), (IInterface**)&previous));
    ASSERT_TRUE(previous != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(previous)).Equals(String("a")));
    ASSERT_EQ(NOERROR, checked->Add(1, BoxStr(String("y"))));
    Integer size = -1;
    ASSERT_EQ(NOERROR, checked->GetSize(size));
    EXPECT_EQ(3, size);

    // What is held, in the order it stands.
    AutoPtr<IInterface> at;
    ASSERT_EQ(NOERROR, checked->Get(0, at));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(at)).Equals(String("z")));
    ASSERT_EQ(NOERROR, checked->Get(1, at));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(at)).Equals(String("y")));

    // A run of a checked list is checked as well: what cannot be put in cannot
    // be put in through a window either.
    AutoPtr<IList> window;
    ASSERT_EQ(NOERROR, checked->SubList(0, 1, window));
    ASSERT_TRUE(window != nullptr);
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, window->Set(0, wrong.Get()));
}

TEST(CollectionsTest, WhatIsAskedOfAListIsAskedOfTheList)
{
    AutoPtr<IList> behind;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&behind));
    AutoPtr<IList> checked = Collections::CreateCheckedList(behind.Get(), IID_ICharSequence);
    ASSERT_TRUE(checked != nullptr);

    Boolean changed = false;
    ASSERT_EQ(NOERROR, checked->Add(BoxStr(String("a")), &changed));
    ASSERT_EQ(NOERROR, checked->Add(BoxStr(String("b")), &changed));

    // Places of elements are the list's own.
    Integer place = -1;
    ASSERT_EQ(NOERROR, checked->IndexOf(BoxStr(String("b")), place));
    EXPECT_EQ(1, place);
    ASSERT_EQ(NOERROR, checked->LastIndexOf(BoxStr(String("a")), place));
    EXPECT_EQ(0, place);
    // Nothing of another kind stands anywhere, which is no error.
    ASSERT_EQ(NOERROR, checked->IndexOf(CoreUtils::Box(1).Get(), place));
    EXPECT_EQ(-1, place);

    // Taking out by place, and by element.
    AutoPtr<IInterface> taken;
    ASSERT_EQ(NOERROR, checked->Remove(0, (IInterface**)&taken));
    ASSERT_TRUE(taken != nullptr);
    ASSERT_EQ(NOERROR, checked->Remove(BoxStr(String("b")), &changed));
    EXPECT_TRUE(changed);
    Boolean empty = false;
    ASSERT_EQ(NOERROR, checked->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

TEST(CollectionsTest, WhatIsNotThereIsNotACheckedList)
{
    EXPECT_TRUE(Collections::CreateCheckedList(nullptr, IID_ICharSequence).Get() == nullptr);
}

//-------------------------------------------------------------------------
// The rest of the checked family: set, sorted set, map (a type for keys and
// one for values), sorted map - each with the runs it hands over.
//-------------------------------------------------------------------------

TEST(CollectionsTest, ASetThatIsCheckedRefusesTheWrongKind)
{
    AutoPtr<ISet> behind;
    ASSERT_EQ(NOERROR, CHashSet::New(IID_ISet, (IInterface**)&behind));
    AutoPtr<ISet> checked = Collections::CreateCheckedSet(behind.Get(), IID_ICharSequence);
    ASSERT_TRUE(checked != nullptr);

    Boolean changed = false;
    ASSERT_EQ(NOERROR, checked->Add(BoxStr(String("a")), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, checked->Add(CoreUtils::Box(1).Get(), &changed));
    Integer size = -1;
    ASSERT_EQ(NOERROR, checked->GetSize(size));
    EXPECT_EQ(1, size);
    Boolean there = false;
    ASSERT_EQ(NOERROR, checked->Contains(BoxStr(String("a")), there));
    EXPECT_TRUE(there);
}

TEST(CollectionsTest, ASortedSetThatIsCheckedRefusesAndItsRunsToo)
{
    AutoPtr<ISortedSet> behind;
    ASSERT_EQ(NOERROR, CTreeSet::New(IID_ISortedSet, (IInterface**)&behind));
    AutoPtr<ISortedSet> checked = Collections::CreateCheckedSortedSet(behind.Get(), IID_ICharSequence);
    ASSERT_TRUE(checked != nullptr);

    Boolean changed = false;
    ASSERT_EQ(NOERROR, checked->Add(BoxStr(String("a")), &changed));
    ASSERT_EQ(NOERROR, checked->Add(BoxStr(String("c")), &changed));
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, checked->Add(CoreUtils::Box(2).Get(), &changed));

    // The order is the set's own.
    AutoPtr<IInterface> first, last;
    ASSERT_EQ(NOERROR, checked->First(first));
    ASSERT_EQ(NOERROR, checked->Last(last));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(first)).Equals(String("a")));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(last)).Equals(String("c")));

    // And a run of it is checked as well.
    AutoPtr<ISortedSet> head;
    ASSERT_EQ(NOERROR, checked->HeadSet(BoxStr(String("c")), head));
    ASSERT_TRUE(head != nullptr);
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, head->Add(CoreUtils::Box(3).Get(), &changed));
    ASSERT_EQ(NOERROR, head->Add(BoxStr(String("b")), &changed));
    Integer size = -1;
    ASSERT_EQ(NOERROR, ISet::Probe(behind.Get())->GetSize(size));
    EXPECT_EQ(3, size);
}

TEST(CollectionsTest, AMapThatIsCheckedChecksKeysAndValues)
{
    AutoPtr<IMap> behind;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&behind));
    AutoPtr<IMap> checked = Collections::CreateCheckedMap(behind.Get(),
            IID_ICharSequence, IID_IInteger);
    ASSERT_TRUE(checked != nullptr);

    // A key of the key type and a value of the value type go in.
    AutoPtr<IInterface> previous;
    ASSERT_EQ(NOERROR, checked->Put(BoxStr(String("a")), CoreUtils::Box(1).Get(), (IInterface**)&previous));
    EXPECT_TRUE(previous == nullptr);

    // Each half is checked against its own type.
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION,
            checked->Put(CoreUtils::Box(2).Get(), CoreUtils::Box(2).Get(), (IInterface**)&previous));
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION,
            checked->Put(BoxStr(String("b")), BoxStr(String("2")), (IInterface**)&previous));
    Integer size = -1;
    ASSERT_EQ(NOERROR, checked->GetSize(size));
    EXPECT_EQ(1, size);

    // A run with one bad pair in it is refused whole.
    AutoPtr<IMap> wrong;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&wrong));
    ASSERT_EQ(NOERROR, wrong->Put(BoxStr(String("c")), CoreUtils::Box(3).Get()));
    ASSERT_EQ(NOERROR, wrong->Put(BoxStr(String("d")), BoxStr(String("four"))));
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, checked->PutAll(wrong.Get()));
    ASSERT_EQ(NOERROR, checked->GetSize(size));
    EXPECT_EQ(1, size);

    // What the map hands over is checked the same way.
    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, checked->GetKeySet(keys));
    ASSERT_TRUE(keys != nullptr);
    Boolean changed = false;
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, keys->Add(CoreUtils::Box(9).Get(), &changed));
    AutoPtr<ICollection> values;
    ASSERT_EQ(NOERROR, checked->GetValues(values));
    ASSERT_TRUE(values != nullptr);
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION, values->Add(BoxStr(String("x")), &changed));
}

TEST(CollectionsTest, ASortedMapThatIsCheckedChecksItsRunsToo)
{
    AutoPtr<ISortedMap> behind;
    ASSERT_EQ(NOERROR, CTreeMap::New(IID_ISortedMap, (IInterface**)&behind));
    AutoPtr<ISortedMap> checked = Collections::CreateCheckedSortedMap(behind.Get(),
            IID_ICharSequence, IID_IInteger);
    ASSERT_TRUE(checked != nullptr);

    AutoPtr<IInterface> previous;
    ASSERT_EQ(NOERROR, IMap::Probe(checked.Get())->Put(BoxStr(String("a")), CoreUtils::Box(1).Get(), (IInterface**)&previous));
    ASSERT_EQ(NOERROR, IMap::Probe(checked.Get())->Put(BoxStr(String("c")), CoreUtils::Box(3).Get(), (IInterface**)&previous));

    // The order is the map's own.
    AutoPtr<IInterface> firstKey, lastKey;
    ASSERT_EQ(NOERROR, checked->FirstKey(firstKey));
    ASSERT_EQ(NOERROR, checked->LastKey(lastKey));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(firstKey)).Equals(String("a")));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(lastKey)).Equals(String("c")));

    // A run of it is checked as well: its pairs are looked at the same way.
    AutoPtr<ISortedMap> head;
    ASSERT_EQ(NOERROR, checked->HeadMap(BoxStr(String("c")), head));
    ASSERT_TRUE(head != nullptr);
    EXPECT_EQ(E_CLASS_CAST_EXCEPTION,
            IMap::Probe(head.Get())->Put(BoxStr(String("b")), BoxStr(String("2")), (IInterface**)&previous));
    ASSERT_EQ(NOERROR,
            IMap::Probe(head.Get())->Put(BoxStr(String("b")), CoreUtils::Box(2).Get(), (IInterface**)&previous));
    Integer size = -1;
    ASSERT_EQ(NOERROR, IMap::Probe(behind.Get())->GetSize(size));
    EXPECT_EQ(3, size);

    // And what cannot be there is not wrapped.
    EXPECT_TRUE(Collections::CreateCheckedSet(nullptr, IID_ICharSequence).Get() == nullptr);
    EXPECT_TRUE(Collections::CreateCheckedSortedSet(nullptr, IID_ICharSequence).Get() == nullptr);
    EXPECT_TRUE(Collections::CreateCheckedMap(nullptr, IID_ICharSequence, IID_IInteger).Get() == nullptr);
    EXPECT_TRUE(Collections::CreateCheckedSortedMap(nullptr, IID_ICharSequence, IID_IInteger).Get() == nullptr);
}

//-------------------------------------------------------------------------
// test_put/get of harmony's IdentityHashMapTest: two keys that are equal to
// each other but are not the same object stand as two entries, and looking one
// up never answers the value of the other.
//-------------------------------------------------------------------------

namespace {

/** A boxed text of its own: two of these with the same text are equal to each
 * other and are still two objects. */
AutoPtr<IInterface> ATextOf(
    /* [in] */ const String& text)
{
    return (IInterface*)CoreUtils::Box(text).Get();
}

}  // namespace

TEST(CollectionsTest, TwoKeysThatAreEqualAreStillTwo)
{
    AutoPtr<IdentityHashMap> map = new IdentityHashMap();
    AutoPtr<IMap> asMap = map.Get();
    ASSERT_TRUE(asMap != nullptr);

    AutoPtr<IInterface> first = ATextOf(String("same"));
    AutoPtr<IInterface> second = ATextOf(String("same"));
    AutoPtr<IInterface> third = ATextOf(String("same"));
    ASSERT_TRUE(first != second);
    // They are equal to each other all the same (the text is the same), and
    // that equality is exactly what this map does not go by.

    AutoPtr<IInterface> previous;
    ASSERT_EQ(NOERROR, asMap->Put(first.Get(), ATextOf(String("one")).Get(), (IInterface**)&previous));
    ASSERT_EQ(NOERROR, asMap->Put(second.Get(), ATextOf(String("two")).Get(), (IInterface**)&previous));
    Integer size = -1;
    ASSERT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(2, size);

    // What is asked for is answered of the very key, not of one equal to it.
    AutoPtr<IInterface> value;
    ASSERT_EQ(NOERROR, asMap->Get(first.Get(), value));
    ASSERT_TRUE(value != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(value)).Equals(String("one")));
    ASSERT_EQ(NOERROR, asMap->Get(second.Get(), value));
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(value)).Equals(String("two")));
    // A third text of the same words was never put in: nothing is answered.
    ASSERT_EQ(NOERROR, asMap->Get(third.Get(), value));
    EXPECT_TRUE(value == nullptr);
    Boolean there = true;
    ASSERT_EQ(NOERROR, asMap->ContainsKey(third.Get(), there));
    EXPECT_FALSE(there);

    // The same key put in again stands once, and answers what stood there.
    ASSERT_EQ(NOERROR, asMap->Put(first.Get(), ATextOf(String("one again")).Get(), (IInterface**)&previous));
    ASSERT_TRUE(previous != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(previous)).Equals(String("one")));
    ASSERT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(2, size);
}

TEST(CollectionsTest, WhatIsTakenOutAnswersWhatWasThere)
{
    AutoPtr<IdentityHashMap> map = new IdentityHashMap();
    AutoPtr<IMap> asMap = map.Get();
    AutoPtr<IInterface> key = ATextOf(String("k"));
    AutoPtr<IInterface> otherKey = ATextOf(String("k"));

    AutoPtr<IInterface> previous;
    ASSERT_EQ(NOERROR, asMap->Put(key.Get(), ATextOf(String("v")).Get(), (IInterface**)&previous));
    // What is not the very key takes nothing out.
    AutoPtr<IInterface> taken;
    ASSERT_EQ(NOERROR, asMap->Remove(otherKey.Get(), (IInterface**)&taken));
    EXPECT_TRUE(taken == nullptr);
    Integer size = -1;
    ASSERT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(1, size);

    // The very key does, and answers what stood there.
    ASSERT_EQ(NOERROR, asMap->Remove(key.Get(), (IInterface**)&taken));
    ASSERT_TRUE(taken != nullptr);
    EXPECT_TRUE(CoreUtils::Unbox(ICharSequence::Probe(taken)).Equals(String("v")));
    ASSERT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    ASSERT_EQ(NOERROR, asMap->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // A value is found by identity as well.
    AutoPtr<IInterface> value = ATextOf(String("v"));
    AutoPtr<IInterface> otherValue = ATextOf(String("v"));
    ASSERT_EQ(NOERROR, asMap->Put(key.Get(), value.Get()));
    Boolean there = false;
    ASSERT_EQ(NOERROR, asMap->ContainsValue(value.Get(), there));
    EXPECT_TRUE(there);
    ASSERT_EQ(NOERROR, asMap->ContainsValue(otherValue.Get(), there));
    EXPECT_FALSE(there);

    ASSERT_EQ(NOERROR, asMap->Clear());
    ASSERT_EQ(NOERROR, asMap->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

TEST(CollectionsTest, ThePairsAreWalkedAndTheMapComparesByThem)
{
    AutoPtr<IdentityHashMap> map = new IdentityHashMap();
    AutoPtr<IMap> asMap = map.Get();
    AutoPtr<IInterface> keyA = ATextOf(String("a"));
    AutoPtr<IInterface> keyB = ATextOf(String("b"));
    AutoPtr<IInterface> value1 = ATextOf(String("1"));
    AutoPtr<IInterface> value2 = ATextOf(String("2"));
    ASSERT_EQ(NOERROR, asMap->Put(keyA.Get(), value1.Get()));
    ASSERT_EQ(NOERROR, asMap->Put(keyB.Get(), value2.Get()));

    // The pairs are the map's own: a walk sees both.
    AutoPtr<ISet> entries;
    ASSERT_EQ(NOERROR, asMap->GetEntrySet(entries));
    ASSERT_TRUE(entries != nullptr);
    Integer size = -1;
    ASSERT_EQ(NOERROR, entries->GetSize(size));
    EXPECT_EQ(2, size);
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, entries->GetIterator(it));
    Integer seen = 0;
    Boolean hasNext = false;
    while (it->HasNext(hasNext), hasNext) {
        AutoPtr<IInterface> one;
        ASSERT_EQ(NOERROR, it->Next(one));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(one.Get());
        ASSERT_TRUE(entry != nullptr);
        AutoPtr<IInterface> key;
        ASSERT_EQ(NOERROR, entry->GetKey(key));
        ASSERT_TRUE(key != nullptr);
        seen++;
    }
    EXPECT_EQ(2, seen);

    // What the map hands out besides is the map as well.
    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, asMap->GetKeySet(keys));
    ASSERT_EQ(NOERROR, keys->GetSize(size));
    EXPECT_EQ(2, size);
    AutoPtr<ICollection> values;
    ASSERT_EQ(NOERROR, asMap->GetValues(values));
    ASSERT_EQ(NOERROR, values->GetSize(size));
    EXPECT_EQ(2, size);

    // Two maps of this kind are the same when their pairs are the same
    // objects; a map of another kind with equal keys is not one of them.
    AutoPtr<IdentityHashMap> other = new IdentityHashMap();
    ASSERT_EQ(NOERROR, other->Put(keyA.Get(), value1.Get()));
    ASSERT_EQ(NOERROR, other->Put(keyB.Get(), value2.Get()));
    Boolean same = false;
    ASSERT_EQ(NOERROR, asMap->Equals((IInterface*)(IMap*)other.Get(), same));
    EXPECT_TRUE(same);

    // The same words in other objects are another map: both halves are asked
    // by identity.
    AutoPtr<IdentityHashMap> third = new IdentityHashMap();
    AutoPtr<IInterface> otherKeyA = ATextOf(String("a"));
    AutoPtr<IInterface> otherValue1 = ATextOf(String("1"));
    ASSERT_EQ(NOERROR, third->Put(otherKeyA.Get(), otherValue1.Get()));
    ASSERT_EQ(NOERROR, asMap->Equals((IInterface*)(IMap*)third.Get(), same));
    EXPECT_FALSE(same);
}

TEST(CollectionsTest, ACollectionThatCannotBeChangedIsAskedAboutIt)
{
    AutoPtr<IList> behind;
    ASSERT_EQ(NOERROR, CArrayList::New(IID_IList, (IInterface**)&behind));
    Boolean added = false;
    ASSERT_EQ(NOERROR, ICollection::Probe(behind.Get())->Add(BoxStr(String("a")), &added));
    ASSERT_EQ(NOERROR, ICollection::Probe(behind.Get())->Add(BoxStr(String("b")), &added));

    AutoPtr<ICollection> fixed = Collections::CreateUnmodifiableCollection(
            ICollection::Probe(behind.Get()));
    ASSERT_TRUE(fixed != nullptr);

    // What is asked of it is asked of the collection.
    Integer size = -1;
    ASSERT_EQ(NOERROR, fixed->GetSize(size));
    EXPECT_EQ(2, size);
    Boolean there = false;
    ASSERT_EQ(NOERROR, fixed->Contains(BoxStr(String("a")), there));
    EXPECT_TRUE(there);
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, fixed->GetIterator(it));
    ASSERT_TRUE(it != nullptr);

    // What would change it is refused, and the collection under it stands as
    // it was.
    Boolean changed = true;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, fixed->Add(BoxStr(String("c")), &changed));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, fixed->Remove(BoxStr(String("a")), &changed));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, fixed->Clear());
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, fixed->RetainAll(nullptr, &changed));
    ASSERT_EQ(NOERROR, ICollection::Probe(behind.Get())->GetSize(size));
    EXPECT_EQ(2, size);

    // What is not there is not wrapped.
    EXPECT_TRUE(Collections::CreateUnmodifiableCollection(nullptr).Get() == nullptr);
}

//-------------------------------------------------------------------------
// test_schedule / test_scheduleAtFixedRate / test_cancel / test_purge of
// harmony's TimerTest: what a timer runs, when, and what it stops running.
//-------------------------------------------------------------------------

namespace {

/** A task that counts how many times it ran. */
class ACountedTask
    : public TimerTask
{
public:
    void Run() override
    {
        mRuns++;
    }

    Integer Runs()
    {
        return mRuns.load();
    }

    /** Waits until the task ran at least as many times as asked, answering
     * whether it did within the time given. */
    Boolean WaitFor(
        /* [in] */ Integer times,
        /* [in] */ Integer timeoutMillis)
    {
        for (Integer waited = 0; waited < timeoutMillis; waited += 5) {
            if (mRuns.load() >= times) {
                return true;
            }
            usleep(5 * 1000);
        }
        return mRuns.load() >= times;
    }

private:
    std::atomic<Integer> mRuns{0};
};

/** How long since the start given, in milliseconds. */
long Since(Long start)
{
    auto since = std::chrono::system_clock::now().time_since_epoch();
    Long now = (Long)std::chrono::duration_cast<std::chrono::milliseconds>(since).count();
    return (long)(now - start);
}

}  // namespace

TEST(CollectionsTest, ATaskRunsWhenTheTimeComes)
{
    Timer timer;
    ACountedTask task;
    Long start = Timer::Now();
    ASSERT_EQ(NOERROR, timer.Schedule(&task, 60));

    // It has not run yet, and then it has: the delay is a delay.
    EXPECT_EQ(0, task.Runs());
    ASSERT_TRUE(task.WaitFor(1, 2000));
    EXPECT_EQ(1, task.Runs());
    EXPECT_LE(50L, Since(start));
    // What it answers of itself is when it was to run, which was after the
    // moment it was put in.
    EXPECT_LE(start, task.ScheduledExecutionTime());

    // One run is all a task put in once has.
    usleep(120 * 1000);
    EXPECT_EQ(1, task.Runs());
    timer.Cancel();
}

TEST(CollectionsTest, ARepeatedTaskRunsAgainAndAgainUntilCancelled)
{
    Timer timer;
    ACountedTask task;
    ASSERT_EQ(NOERROR, timer.Schedule(&task, 10, 30));
    ASSERT_TRUE(task.WaitFor(3, 2000));

    // What was cancelled runs no more: the count stands where it was.
    Boolean cancelled = task.Cancel();
    EXPECT_TRUE(cancelled);
    Integer at = task.Runs();
    usleep(150 * 1000);
    EXPECT_EQ(at, task.Runs());

    // And the timer lets go of it when it is asked to.
    EXPECT_LE(1, timer.Purge());
    timer.Cancel();
}

TEST(CollectionsTest, WhatIsCancelledBeforeItRunsNeverRuns)
{
    Timer timer;
    ACountedTask task;
    ASSERT_EQ(NOERROR, timer.Schedule(&task, 200));
    EXPECT_TRUE(task.Cancel());

    usleep(300 * 1000);
    EXPECT_EQ(0, task.Runs());
    EXPECT_TRUE(task.IsCancelled());
    EXPECT_LE(1, timer.Purge());
    timer.Cancel();

    // Cancelling a timer says nothing about the tasks that stood in it:
    // java clears the queue and leaves every task at the state it was at, so
    // the task is not cancelled by it and there is nothing left for a purge
    // to take out.
    ACountedTask pending;
    Timer stopped;
    ASSERT_EQ(NOERROR, stopped.Schedule(&pending, 5000));
    EXPECT_FALSE(pending.IsCancelled());
    stopped.Cancel();
    EXPECT_FALSE(pending.IsCancelled()) << "a timer does not cancel its tasks";
    EXPECT_EQ(0, (int)stopped.Purge()) << "the queue went with the timer";
}

TEST(CollectionsTest, WhatIsNotATaskOrNotADelayIsRefused)
{
    Timer timer;
    ACountedTask task;

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, timer.Schedule(nullptr, 10));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, timer.Schedule(&task, -1));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, timer.Schedule(&task, 10, 0));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, timer.ScheduleAtFixedRate(&task, 10, -5));

    // What stands in a timer is not put into another, and what is in a
    // cancelled timer is not put in at all.
    ASSERT_EQ(NOERROR, timer.Schedule(&task, 50));
    Timer another;
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, another.Schedule(&task, 10));
    timer.Cancel();
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, timer.Schedule(&task, 10));
    another.Cancel();
}

//-------------------------------------------------------------------------
// test_next / test_nextInt / test_nextLine of harmony's ScannerTest: what
// stands between two runs of whitespace is a token, and what a token holds may
// be asked for as a number.
//-------------------------------------------------------------------------

TEST(CollectionsTest, WhatIsSeparatedBySpaceComesOutOneAtATime)
{
    AutoPtr<IReader> reading;
    ASSERT_EQ(NOERROR, CStringReader::New(String("1 2.5 hello\nsecond line\n"),
            IID_IReader, (IInterface**)&reading));
    Scanner scanner(IReader::Probe(reading.Get()));
    ASSERT_TRUE(scanner.HasNext());

    String token;
    ASSERT_EQ(NOERROR, scanner.Next(token));
    EXPECT_STREQ("1", token.string());
    ASSERT_EQ(NOERROR, scanner.Next(token));
    EXPECT_STREQ("2.5", token.string());
    ASSERT_EQ(NOERROR, scanner.Next(token));
    EXPECT_STREQ("hello", token.string());

    // What stands to the end of the line is the rest of it; the next line is
    // the one after.
    String line;
    ASSERT_EQ(NOERROR, scanner.NextLine(line));
    EXPECT_STREQ("", line.string());
    ASSERT_EQ(NOERROR, scanner.NextLine(line));
    EXPECT_STREQ("second line", line.string());
    EXPECT_FALSE(scanner.HasNext());
}

TEST(CollectionsTest, WhatIsNotANumberIsRefusedAndStaysWhereItStands)
{
    AutoPtr<IReader> reading;
    ASSERT_EQ(NOERROR, CStringReader::New(String("abc 12 7.5"),
            IID_IReader, (IInterface**)&reading));
    Scanner scanner(IReader::Probe(reading.Get()));

    // What is not a number is refused, and what was refused is not taken.
    Integer number = 0;
    ASSERT_FALSE(scanner.HasNextInt());
    EXPECT_EQ(E_NUMBER_FORMAT_EXCEPTION, scanner.NextInt(number));
    String token;
    ASSERT_EQ(NOERROR, scanner.Next(token));
    EXPECT_STREQ("abc", token.string());

    // What is a number is answered as one.
    ASSERT_TRUE(scanner.HasNextInt());
    ASSERT_EQ(NOERROR, scanner.NextInt(number));
    EXPECT_EQ(12, number);
    Double real = 0;
    ASSERT_TRUE(scanner.HasNextDouble());
    ASSERT_EQ(NOERROR, scanner.NextDouble(real));
    EXPECT_EQ(7.5, real);
    EXPECT_FALSE(scanner.HasNext());
}

TEST(CollectionsTest, WhatIsAtTheEndIsAnsweredAsSuch)
{
    AutoPtr<IReader> reading;
    ASSERT_EQ(NOERROR, CStringReader::New(String(""), IID_IReader,
            (IInterface**)&reading));
    Scanner scanner(IReader::Probe(reading.Get()));

    EXPECT_FALSE(scanner.HasNext());
    String token;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, scanner.Next(token));
    Integer number = 0;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, scanner.NextInt(number));
    // A line is asked for where there is none: java answers
    // NoSuchElementException here, not an empty line (JDK probe, B271). An
    // empty line is one that a line ending ends - "\n" is a line, "" is not.
    String line;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, scanner.NextLine(line));

    // What is closed answers nothing more.
    scanner.Close();
    EXPECT_TRUE(scanner.IsClosed());
    EXPECT_FALSE(scanner.HasNext());
}

//-------------------------------------------------------------------------
// test_getBundle / test_getString / test_containsKey of harmony's
// ResourceBundleTest: what a bundle holds is answered by it, what it does not
// hold is asked of the bundle of a broader locale.
//-------------------------------------------------------------------------

namespace {

/** Writes a file, answering whether it was written. */
Boolean WriteFile(const String& path, const char* text)
{
    FILE* one = fopen(path.string(), "w");
    if (one == nullptr) {
        return false;
    }
    fputs(text, one);
    fclose(one);
    return true;
}

}  // namespace

TEST(CollectionsTest, ABundleAnswersItsOwnTextsAndItsParents)
{
    String directory = String("/tmp/como_rb_") + String(StringUtils::ToString((Integer)getpid()));
    mkdir(directory.string(), 0755);
    ASSERT_TRUE(WriteFile(directory + "/msg.properties", "greeting=hello\nonly_base=base\n"));
    ASSERT_TRUE(WriteFile(directory + "/msg_zh.properties", "greeting=hallo\n"));
    ASSERT_TRUE(WriteFile(directory + "/msg_zh_CN.properties", "only_cn=cn\n"));

    AutoPtr<ResourceBundle> bundle = ResourceBundle::GetBundle("msg", "zh", "CN", directory);
    ASSERT_TRUE(bundle != nullptr);

    // What the most particular bundle holds is its own.
    String value;
    ASSERT_EQ(NOERROR, bundle->GetString(String("only_cn"), value));
    EXPECT_STREQ("cn", value.string());
    // What a broader one holds is answered through the chain, the closest
    // first.
    ASSERT_EQ(NOERROR, bundle->GetString(String("greeting"), value));
    EXPECT_STREQ("hallo", value.string());
    ASSERT_EQ(NOERROR, bundle->GetString(String("only_base"), value));
    EXPECT_STREQ("base", value.string());

    // What no bundle holds is a missing resource, and a bundle that is not
    // translated at all stands on the base alone.
    EXPECT_TRUE(bundle->ContainsKey(String("only_base")));
    EXPECT_FALSE(bundle->ContainsKey(String("nothing")));
    EXPECT_EQ(E_MISSING_RESOURCE_EXCEPTION, bundle->GetString(String("nothing"), value));
    ASSERT_EQ(NOERROR, bundle->GetString(String("nothing"), String("fallback"), value));
    EXPECT_STREQ("fallback", value.string());
    ASSERT_TRUE(bundle->GetParent() != nullptr);
    EXPECT_TRUE(bundle->GetParent()->GetParent() != nullptr);

    AutoPtr<ResourceBundle> base = ResourceBundle::GetBundle("msg", "de", "", directory);
    ASSERT_TRUE(base != nullptr);
    ASSERT_EQ(NOERROR, base->GetString(String("greeting"), value));
    EXPECT_STREQ("hello", value.string());
    EXPECT_TRUE(base->GetParent() == nullptr);
}

TEST(CollectionsTest, WhatIsNotThereIsNoBundle)
{
    String directory = String("/tmp/como_rb_none_") + String(StringUtils::ToString((Integer)getpid()));
    mkdir(directory.string(), 0755);

    // What stands nowhere is no bundle at all, which is what java answers as
    // well (there it is a MissingResourceException at the first bundle).
    AutoPtr<ResourceBundle> none = ResourceBundle::GetBundle("nothing_here", "zh", "CN", directory);
    EXPECT_TRUE(none == nullptr);

    // What is not read at all is no bundle either.
    AutoPtr<PropertyResourceBundle> missing = PropertyResourceBundle::FromFile(
            directory + "/nothing.properties");
    EXPECT_TRUE(missing == nullptr);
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






//---- Sorting a list ----

using como::util::Arrays;
using como::util::IID_IComparator;


static AutoPtr<IList> NumberedList(
    /* [in] */ std::initializer_list<Integer> numbers)
{
    AutoPtr<IList> list = NewList();
    for (Integer one : numbers) {
        list->Add(CoreUtils::Box(one));
    }
    return list;
}

static std::vector<Integer> NumbersIn(
    /* [in] */ IList* list)
{
    std::vector<Integer> all;
    Integer size = 0;
    list->GetSize(size);
    for (Integer i = 0;  i < size;  i++) {
        AutoPtr<IInterface> one;
        list->Get(i, one);
        Integer value = -1;
        IInteger::Probe(one)->GetValue(value);
        all.push_back(value);
    }
    return all;
}

/** Tells two numbers apart by their tens digit alone, so ties keep their order. */
class ComparingTheTens
    : public SyncObject
    , public IComparator
{
public:
    COMO_INTERFACE_DECL();

    ECode Compare(
        /* [in] */ IInterface* one,
        /* [in] */ IInterface* other,
        /* [out] */ Integer& result) override
    {
        Integer a = 0;
        Integer b = 0;
        IInteger::Probe(one)->GetValue(a);
        IInteger::Probe(other)->GetValue(b);
        result = (a / 10) - (b / 10);
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& isEqual) override
    {
        isEqual = (obj == (IInterface*)(IComparator*)this);
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(ComparingTheTens, SyncObject, IComparator);

TEST(CollectionsTest, SortingAListPutsItsNumbersInOrder)
{
    // What java answers to the same runs (jprobe/SORT74.java).
    AutoPtr<IList> list = NumberedList({3, 1, 2});
    EXPECT_EQ(NOERROR, Collections::Sort(list, nullptr));
    EXPECT_EQ((std::vector<Integer>{1, 2, 3}), NumbersIn(list));

    AutoPtr<IList> repeated = NumberedList({5, 3, 5, 1, 3});
    EXPECT_EQ(NOERROR, Collections::Sort(repeated, nullptr));
    EXPECT_EQ((std::vector<Integer>{1, 3, 3, 5, 5}), NumbersIn(repeated));

    AutoPtr<IList> big = NewList();
    for (Integer i = 40;  i > 0;  i--) {
        big->Add(CoreUtils::Box((i * 7) % 41));
    }
    EXPECT_EQ(NOERROR, Collections::Sort(big, nullptr));
    std::vector<Integer> ascending;
    for (Integer i = 1;  i <= 40;  i++) {
        ascending.push_back(i);
    }
    EXPECT_EQ(ascending, NumbersIn(big));
}

TEST(CollectionsTest, SortingKeepsTheOrderOfWhatTheOrderCannotTellApart)
{
    AutoPtr<IList> list = NumberedList({21, 11, 22, 12});
    AutoPtr<ComparingTheTens> byTens = new ComparingTheTens();
    EXPECT_EQ(NOERROR, Collections::Sort(list, byTens));
    EXPECT_EQ((std::vector<Integer>{11, 12, 21, 22}), NumbersIn(list));
}

TEST(CollectionsTest, SortingTheOtherWayRound)
{
    AutoPtr<IList> list = NumberedList({21, 11, 22, 12});
    EXPECT_EQ(NOERROR, Collections::Sort(list, Collections::ReverseOrder()));
    EXPECT_EQ((std::vector<Integer>{22, 21, 12, 11}), NumbersIn(list));
}

TEST(CollectionsTest, SortingAListThatIsNotThereOrHoldsLittle)
{
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, Collections::Sort(nullptr, nullptr));

    AutoPtr<IList> none = NewList();
    EXPECT_EQ(NOERROR, Collections::Sort(none, nullptr));
    EXPECT_TRUE(NumbersIn(none).empty());

    AutoPtr<IList> one = NumberedList({7});
    EXPECT_EQ(NOERROR, Collections::Sort(one, nullptr));
    EXPECT_EQ((std::vector<Integer>{7}), NumbersIn(one));
}

TEST(CollectionsTest, SortingWhatAListMadeOfAnArrayHoldsWritesThrough)
{
    Array<IInterface*> array(3);
    array.Set(0, CoreUtils::Box(3));
    array.Set(1, CoreUtils::Box(1));
    array.Set(2, CoreUtils::Box(2));

    AutoPtr<IList> view;
    EXPECT_EQ(NOERROR, Arrays::AsList(array, &view));
    EXPECT_EQ(NOERROR, Collections::Sort(view, nullptr));

    Integer first = 0;
    Integer second = 0;
    Integer third = 0;
    IInteger::Probe(array[0])->GetValue(first);
    IInteger::Probe(array[1])->GetValue(second);
    IInteger::Probe(array[2])->GetValue(third);
    EXPECT_EQ(1, first);
    EXPECT_EQ(2, second);
    EXPECT_EQ(3, third);
}

TEST(CollectionsTest, SortingAListThatCannotBeChangedIsRefusedAndChangesNothing)
{
    AutoPtr<IList> list = NumberedList({3, 1, 2});
    AutoPtr<IList> frozen = Collections::CreateUnmodifiableList(list);
    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION, Collections::Sort(frozen, nullptr));
    EXPECT_EQ((std::vector<Integer>{3, 1, 2}), NumbersIn(list));
}



TEST(CollectionsTest, SearchingASortedListAnswersWhereTheKeyStands)
{
    // What java answers to the same runs (jprobe/BS78.java).
    std::vector<Integer> wanted = {-1, 0, -2, 1, -3, 2, -4, 3, -5};
    AutoPtr<IList> sorted = NumberedList({1, 3, 5, 7});
    for (Integer key = 0;  key <= 8;  key++) {
        Integer at = -100;
        EXPECT_EQ(NOERROR, Collections::BinarySearch(sorted, CoreUtils::Box(key),
                nullptr, at));
        EXPECT_EQ(wanted[key], at) << "key " << key;
    }

    AutoPtr<IList> reversed = NumberedList({7, 5, 3, 1});
    std::vector<Integer> wantedReversed = {-5, 3, -4, 2, -3, 1, -2, 0, -1};
    for (Integer key = 0;  key <= 8;  key++) {
        Integer at = -100;
        EXPECT_EQ(NOERROR, Collections::BinarySearch(reversed, CoreUtils::Box(key),
                Collections::ReverseOrder(), at));
        EXPECT_EQ(wantedReversed[key], at) << "key " << key;
    }
}

TEST(CollectionsTest, SearchingAListThatIsNotThereOrHoldsLittle)
{
    Integer at = -100;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            Collections::BinarySearch(nullptr, CoreUtils::Box(1), nullptr, at));

    AutoPtr<IList> none = NewList();
    EXPECT_EQ(NOERROR, Collections::BinarySearch(none, CoreUtils::Box(5), nullptr, at));
    EXPECT_EQ(-1, at);

    AutoPtr<IList> one = NumberedList({5});
    EXPECT_EQ(NOERROR, Collections::BinarySearch(one, CoreUtils::Box(5), nullptr, at));
    EXPECT_EQ(0, at);
    EXPECT_EQ(NOERROR, Collections::BinarySearch(one, CoreUtils::Box(4), nullptr, at));
    EXPECT_EQ(-1, at);
    EXPECT_EQ(NOERROR, Collections::BinarySearch(one, CoreUtils::Box(6), nullptr, at));
    EXPECT_EQ(-2, at);
}


//---- Filling, copying, the smallest and the largest, turning round and counting ----

TEST(CollectionsTest, FillingAListPutsTheSameThingInEveryPlace)
{
    // What java answers to the same runs (jprobe/CU79.java).
    AutoPtr<IList> list = NumberedList({1, 2, 3});
    EXPECT_EQ(NOERROR, Collections::Fill(list, CoreUtils::Box(9)));
    EXPECT_EQ((std::vector<Integer>{9, 9, 9}), NumbersIn(list));

    AutoPtr<IList> none = NewList();
    EXPECT_EQ(NOERROR, Collections::Fill(none, CoreUtils::Box(9)));
    EXPECT_TRUE(NumbersIn(none).empty());

    Array<IInterface*> array(3);
    array.Set(0, CoreUtils::Box(1));
    array.Set(1, CoreUtils::Box(2));
    array.Set(2, CoreUtils::Box(3));
    AutoPtr<IList> view;
    EXPECT_EQ(NOERROR, Arrays::AsList(array, &view));
    EXPECT_EQ(NOERROR, Collections::Fill(view, CoreUtils::Box(7)));
    for (Long i = 0;  i < array.GetLength();  i++) {
        Integer one = 0;
        IInteger::Probe(array[i])->GetValue(one);
        EXPECT_EQ(7, one);
    }
}

TEST(CollectionsTest, CopyingOneListIntoAnotherLeavesTheRestAlone)
{
    AutoPtr<IList> destination = NumberedList({0, 0, 0, 0});
    AutoPtr<IList> source = NumberedList({5, 6});
    EXPECT_EQ(NOERROR, Collections::Copy(destination, source));
    EXPECT_EQ((std::vector<Integer>{5, 6, 0, 0}), NumbersIn(destination));
    EXPECT_EQ((std::vector<Integer>{5, 6}), NumbersIn(source));

    AutoPtr<IList> exact = NumberedList({0, 0});
    EXPECT_EQ(NOERROR, Collections::Copy(exact, source));
    EXPECT_EQ((std::vector<Integer>{5, 6}), NumbersIn(exact));

    AutoPtr<IList> tooShort = NumberedList({0});
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            Collections::Copy(tooShort, source));
    EXPECT_EQ((std::vector<Integer>{0}), NumbersIn(tooShort));

    AutoPtr<IList> itself = NumberedList({1, 2, 3});
    EXPECT_EQ(NOERROR, Collections::Copy(itself, itself));
    EXPECT_EQ((std::vector<Integer>{1, 2, 3}), NumbersIn(itself));
}

TEST(CollectionsTest, TheSmallestAndTheLargestOfWhatACollectionHolds)
{
    AutoPtr<IList> list = NumberedList({3, 1, 2});
    AutoPtr<ICollection> collection = ICollection::Probe(list.Get());

    AutoPtr<IInterface> smallest;
    AutoPtr<IInterface> largest;
    EXPECT_EQ(NOERROR, Collections::Min(collection, nullptr, smallest));
    EXPECT_EQ(NOERROR, Collections::Max(collection, nullptr, largest));
    Integer value = 0;
    IInteger::Probe(smallest)->GetValue(value);
    EXPECT_EQ(1, value);
    IInteger::Probe(largest)->GetValue(value);
    EXPECT_EQ(3, value);

    EXPECT_EQ(NOERROR, Collections::Min(collection, Collections::ReverseOrder(), smallest));
    EXPECT_EQ(NOERROR, Collections::Max(collection, Collections::ReverseOrder(), largest));
    IInteger::Probe(smallest)->GetValue(value);
    EXPECT_EQ(3, value);
    IInteger::Probe(largest)->GetValue(value);
    EXPECT_EQ(1, value);

    AutoPtr<ICollection> none = ICollection::Probe(NewList().Get());
    AutoPtr<IInterface> nothing;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            Collections::Min(none, nullptr, nothing));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            Collections::Max(none, nullptr, nothing));
}

TEST(CollectionsTest, TurningAListRoundByThatManyPlaces)
{
    AutoPtr<IList> list = NumberedList({1, 2, 3, 4});

    EXPECT_EQ(NOERROR, Collections::Rotate(list, 1));
    EXPECT_EQ((std::vector<Integer>{4, 1, 2, 3}), NumbersIn(list));
    EXPECT_EQ(NOERROR, Collections::Rotate(list, -1));
    EXPECT_EQ((std::vector<Integer>{1, 2, 3, 4}), NumbersIn(list));
    EXPECT_EQ(NOERROR, Collections::Rotate(list, 6));
    EXPECT_EQ((std::vector<Integer>{3, 4, 1, 2}), NumbersIn(list));
    EXPECT_EQ(NOERROR, Collections::Rotate(list, -9));
    EXPECT_EQ((std::vector<Integer>{4, 1, 2, 3}), NumbersIn(list));
    EXPECT_EQ(NOERROR, Collections::Rotate(list, 0));
    EXPECT_EQ((std::vector<Integer>{4, 1, 2, 3}), NumbersIn(list));

    AutoPtr<IList> none = NewList();
    EXPECT_EQ(NOERROR, Collections::Rotate(none, 3));
    EXPECT_TRUE(NumbersIn(none).empty());
}

TEST(CollectionsTest, HowManyOfThemAreThatOneAndWhetherTheTwoShareAny)
{
    AutoPtr<IList> list = NumberedList({1, 2, 2, 3, 2});
    Integer count = -1;
    EXPECT_EQ(NOERROR, Collections::Frequency(ICollection::Probe(list.Get()),
            CoreUtils::Box(2), count));
    EXPECT_EQ(3, count);
    EXPECT_EQ(NOERROR, Collections::Frequency(ICollection::Probe(list.Get()),
            CoreUtils::Box(9), count));
    EXPECT_EQ(0, count);

    AutoPtr<IList> withNothing = NewList();
    Boolean changed = false;
    withNothing->Add(CoreUtils::Box(1), &changed);
    withNothing->Add(nullptr, &changed);
    withNothing->Add(CoreUtils::Box(1), &changed);
    EXPECT_EQ(NOERROR, Collections::Frequency(ICollection::Probe(withNothing.Get()),
            nullptr, count));
    EXPECT_EQ(1, count);

    // The two lists of the java probe: {1,2} against {3,4} share nothing,
    // {1,2} against {2,3} share 2.
    Boolean apart = false;
    AutoPtr<IList> other = NumberedList({3, 4});
    AutoPtr<IList> few = NumberedList({1, 2});
    EXPECT_EQ(NOERROR, Collections::Disjoint(ICollection::Probe(few.Get()),
            ICollection::Probe(other.Get()), apart));
    EXPECT_TRUE(apart);
    EXPECT_EQ(NOERROR, Collections::Disjoint(ICollection::Probe(few.Get()),
            ICollection::Probe(NumberedList({2, 3}).Get()), apart));
    EXPECT_FALSE(apart);
    EXPECT_EQ(NOERROR, Collections::Disjoint(ICollection::Probe(NewList().Get()),
            ICollection::Probe(other.Get()), apart));
    EXPECT_TRUE(apart);
}


//---- A list of one, a set of one, and a list of the same one many times ----

TEST(CollectionsTest, AListsOfOneThingCannotBeChanged)
{
    // What java answers to the same runs (jprobe/SG80.java).
    AutoPtr<IList> one;
    EXPECT_EQ(NOERROR, Collections::CreateSingletonList(CoreUtils::Box(5), one));
    ASSERT_NE(nullptr, one.Get());
    EXPECT_EQ((std::vector<Integer>{5}), NumbersIn(one));
    Integer listSize = 0;
    EXPECT_EQ(NOERROR, ICollection::Probe(one.Get())->GetSize(listSize));
    EXPECT_EQ(1, listSize);

    Boolean held = false;
    EXPECT_EQ(NOERROR, one->Contains(CoreUtils::Box(5), held));
    EXPECT_TRUE(held);
    EXPECT_EQ(NOERROR, one->Contains(nullptr, held));
    EXPECT_FALSE(held);

    String text;
    EXPECT_EQ(NOERROR, IObject::Probe(one.Get())->ToString(text));
    EXPECT_STREQ("[5]", text.string());

    Long hash = 0;
    EXPECT_EQ(NOERROR, one->GetHashCode(hash));
    EXPECT_EQ(36, (Integer)hash);   // 31 + 5, the hash of a list of one 5

    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION,
            one->Add(CoreUtils::Box(6), nullptr));
    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION,
            one->Set(0, CoreUtils::Box(6), nullptr));
    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION,
            one->Remove(CoreUtils::Box(5), nullptr));

    // A list of the same one thing is equal to it, of another is not.
    AutoPtr<IList> same;
    EXPECT_EQ(NOERROR, Collections::CreateSingletonList(CoreUtils::Box(5), same));
    EXPECT_EQ(NOERROR, one->Equals(same, held));
    EXPECT_TRUE(held);
    AutoPtr<IList> other;
    EXPECT_EQ(NOERROR, Collections::CreateSingletonList(CoreUtils::Box(6), other));
    EXPECT_EQ(NOERROR, one->Equals(other, held));
    EXPECT_FALSE(held);
}

TEST(CollectionsTest, AListOfOneThatIsNotThereHoldsThat)
{
    AutoPtr<IList> nothing;
    EXPECT_EQ(NOERROR, Collections::CreateSingletonList(nullptr, nothing));
    ASSERT_NE(nullptr, nothing.Get());
    Integer nothingSize = 0;
    EXPECT_EQ(NOERROR, ICollection::Probe(nothing.Get())->GetSize(nothingSize));
    EXPECT_EQ(1, nothingSize);

    Boolean held = false;
    EXPECT_EQ(NOERROR, nothing->Contains(nullptr, held));
    EXPECT_TRUE(held);

    String text;
    EXPECT_EQ(NOERROR, IObject::Probe(nothing.Get())->ToString(text));
    EXPECT_STREQ("[null]", text.string());
}

TEST(CollectionsTest, ASetOfOneThingCannotBeChangedEither)
{
    AutoPtr<ISet> one;
    EXPECT_EQ(NOERROR, Collections::CreateSingletonSet(CoreUtils::Box(5), one));
    ASSERT_NE(nullptr, one.Get());

    Integer size = 0;
    EXPECT_EQ(NOERROR, ICollection::Probe(one.Get())->GetSize(size));
    EXPECT_EQ(1, size);

    Boolean held = false;
    EXPECT_EQ(NOERROR, one->Contains(CoreUtils::Box(5), held));
    EXPECT_TRUE(held);
    EXPECT_EQ(NOERROR, one->Contains(nullptr, held));
    EXPECT_FALSE(held);

    String text;
    EXPECT_EQ(NOERROR, IObject::Probe(one.Get())->ToString(text));
    EXPECT_STREQ("[5]", text.string());

    Long hash = 0;
    EXPECT_EQ(NOERROR, one->GetHashCode(hash));
    EXPECT_EQ(5, (Integer)hash);    // a set of one has the hash of that one

    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION,
            one->Add(CoreUtils::Box(6), nullptr));
    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION,
            one->Remove(CoreUtils::Box(5), nullptr));

    AutoPtr<ISet> nothing;
    EXPECT_EQ(NOERROR, Collections::CreateSingletonSet(nullptr, nothing));
    ASSERT_NE(nullptr, nothing.Get());
    EXPECT_EQ(NOERROR, nothing->Contains(nullptr, held));
    EXPECT_TRUE(held);
}

TEST(CollectionsTest, TheSameOneManyTimesCannotBeChangedEither)
{
    AutoPtr<IList> copies;
    EXPECT_EQ(NOERROR, Collections::CreateNCopies(3, CoreUtils::Box(7), copies));
    ASSERT_NE(nullptr, copies.Get());
    EXPECT_EQ((std::vector<Integer>{7, 7, 7}), NumbersIn(copies));

    Long hash = 0;
    EXPECT_EQ(NOERROR, copies->GetHashCode(hash));
    EXPECT_EQ(36742, (Integer)hash);

    String text;
    EXPECT_EQ(NOERROR, IObject::Probe(copies.Get())->ToString(text));
    EXPECT_STREQ("[7, 7, 7]", text.string());

    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION,
            copies->Set(0, CoreUtils::Box(9), nullptr));

    AutoPtr<IList> none;
    EXPECT_EQ(NOERROR, Collections::CreateNCopies(0, CoreUtils::Box(7), none));
    ASSERT_NE(nullptr, none.Get());
    EXPECT_TRUE(NumbersIn(none).empty());

    AutoPtr<IList> refused;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            Collections::CreateNCopies(-1, CoreUtils::Box(7), refused));
    EXPECT_EQ(nullptr, refused.Get());

    AutoPtr<IList> nothings;
    EXPECT_EQ(NOERROR, Collections::CreateNCopies(2, nullptr, nothings));
    ASSERT_NE(nullptr, nothings.Get());
    EXPECT_EQ(NOERROR, IObject::Probe(nothings.Get())->ToString(text));
    EXPECT_STREQ("[null, null]", text.string());
}


//---- Putting many in, replacing one value, and where a part of a list stands ----

TEST(CollectionsTest, PuttingAllOfThemInAnswersWhetherAnyWentIn)
{
    // What java answers to the same runs (jprobe/CU81.java).
    AutoPtr<IList> list = NumberedList({1, 2});
    Array<IInterface*> values(2);
    values.Set(0, CoreUtils::Box(3));
    values.Set(1, CoreUtils::Box(4));
    Boolean changed = false;
    EXPECT_EQ(NOERROR, Collections::AddAll(ICollection::Probe(list.Get()), values, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ((std::vector<Integer>{1, 2, 3, 4}), NumbersIn(list));

    Array<IInterface*> nothing(0);
    EXPECT_EQ(NOERROR, Collections::AddAll(ICollection::Probe(list.Get()), nothing, &changed));
    EXPECT_FALSE(changed);

    // A set that already held one of them still takes the rest, and answers
    // that something went in.
    AutoPtr<ISet> set;
    CHashSet::New(IID_ISet, (IInterface**)&set);
    EXPECT_EQ(NOERROR, set->Add(CoreUtils::Box(1), &changed));
    Array<IInterface*> some(2);
    some.Set(0, CoreUtils::Box(1));
    some.Set(1, CoreUtils::Box(2));
    EXPECT_EQ(NOERROR, Collections::AddAll(ICollection::Probe(set.Get()), some, &changed));
    EXPECT_TRUE(changed);
    Integer size = 0;
    EXPECT_EQ(NOERROR, ICollection::Probe(set.Get())->GetSize(size));
    EXPECT_EQ(2, size);
}

TEST(CollectionsTest, ReplacingEveryPlaceTheOldValueStands)
{
    AutoPtr<IList> list = NumberedList({1, 2, 1});
    Boolean changed = false;
    EXPECT_EQ(NOERROR, Collections::ReplaceAll(list, CoreUtils::Box(1), CoreUtils::Box(9), changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ((std::vector<Integer>{9, 2, 9}), NumbersIn(list));

    EXPECT_EQ(NOERROR, Collections::ReplaceAll(list, CoreUtils::Box(5), CoreUtils::Box(0), changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ((std::vector<Integer>{9, 2, 9}), NumbersIn(list));

    // The same value in and out is still answered as a change, the way java
    // answers it: it walks the list and puts the same thing back.
    EXPECT_EQ(NOERROR, Collections::ReplaceAll(list, CoreUtils::Box(9), CoreUtils::Box(9), changed));
    EXPECT_TRUE(changed);

    AutoPtr<IList> withNothing = NewList();
    withNothing->Add(CoreUtils::Box(1), nullptr);
    withNothing->Add(nullptr, nullptr);
    withNothing->Add(CoreUtils::Box(1), nullptr);
    EXPECT_EQ(NOERROR, Collections::ReplaceAll(withNothing, nullptr, CoreUtils::Box(7), changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ((std::vector<Integer>{1, 7, 1}), NumbersIn(withNothing));

    EXPECT_EQ(NOERROR, Collections::ReplaceAll(withNothing, CoreUtils::Box(1), nullptr, changed));
    EXPECT_TRUE(changed);

    // Read one by one: a place that is nothing has no number to ask for.
    for (Integer i = 0;  i < 3;  i++) {
        AutoPtr<IInterface> one;
        EXPECT_EQ(NOERROR, withNothing->Get(i, one));
        if (1 == i) {
            Integer value = 0;
            ASSERT_NE(nullptr, one.Get());
            IInteger::Probe(one)->GetValue(value);
            EXPECT_EQ(7, value);
        }
        else {
            EXPECT_EQ(nullptr, one.Get());
        }
    }
}

TEST(CollectionsTest, WhereAPartOfAListStands)
{
    AutoPtr<IList> source = NumberedList({1, 2, 3, 1, 2});
    Integer at = -100;

    EXPECT_EQ(NOERROR, Collections::IndexOfSubList(source, NumberedList({1, 2}).Get(), at));
    EXPECT_EQ(0, at);
    EXPECT_EQ(NOERROR, Collections::IndexOfSubList(source, NumberedList({2, 3}).Get(), at));
    EXPECT_EQ(1, at);
    EXPECT_EQ(NOERROR, Collections::IndexOfSubList(source, NumberedList({9}).Get(), at));
    EXPECT_EQ(-1, at);
    // The first place matches and the rest does not: nothing stands there.
    EXPECT_EQ(NOERROR, Collections::IndexOfSubList(source, NumberedList({1, 9}).Get(), at));
    EXPECT_EQ(-1, at);
    EXPECT_EQ(NOERROR, Collections::IndexOfSubList(source, NumberedList({1, 3}).Get(), at));
    EXPECT_EQ(-1, at);
    EXPECT_EQ(NOERROR, Collections::IndexOfSubList(source, NewList().Get(), at));
    EXPECT_EQ(0, at);
    EXPECT_EQ(NOERROR, Collections::IndexOfSubList(NumberedList({1, 2}).Get(), source.Get(), at));
    EXPECT_EQ(-1, at);

    EXPECT_EQ(NOERROR, Collections::LastIndexOfSubList(source, NumberedList({1, 2}).Get(), at));
    EXPECT_EQ(3, at);
    EXPECT_EQ(NOERROR, Collections::LastIndexOfSubList(source, NumberedList({2, 3}).Get(), at));
    EXPECT_EQ(1, at);
    EXPECT_EQ(NOERROR, Collections::LastIndexOfSubList(source, NumberedList({1, 9}).Get(), at));
    EXPECT_EQ(-1, at);
    EXPECT_EQ(NOERROR, Collections::LastIndexOfSubList(source, NewList().Get(), at));
    EXPECT_EQ(5, at);
}


//---- Shuffling a list ----

using como::util::CRandom;
using como::util::IID_IRandom;
using como::util::IRandom;

static AutoPtr<IRandom> RandomSeeded(
    /* [in] */ Long seed)
{
    AutoPtr<IRandom> rnd;
    CRandom::New(seed, IID_IRandom, (IInterface**)&rnd);
    return rnd;
}

TEST(CollectionsTest, ShufflingTheSameWayTheSameSeedDoes)
{
    // What java answers to the same runs (jprobe/SH82.java): the same seed and
    // the same list, shuffled once more here.
    struct AShuffledList {
        Integer seed;
        Integer length;
        Integer places[10];
    };
    const AShuffledList truth[] = {
        {42, 1, {1}},
        {42, 2, {1, 2}},
        {42, 3, {2, 1, 3}},
        {42, 4, {4, 2, 1, 3}},
        {42, 5, {2, 3, 4, 5, 1}},
        {42, 6, {2, 1, 5, 6, 4, 3}},
        {0, 3, {3, 2, 1}},
        {0, 4, {4, 1, 2, 3}},
        {0, 5, {5, 3, 2, 4, 1}},
        {0, 6, {5, 2, 3, 6, 4, 1}},
        {7, 3, {1, 3, 2}},
        {7, 4, {1, 2, 4, 3}},
        {7, 5, {5, 4, 1, 3, 2}},
        {7, 6, {4, 1, 2, 3, 6, 5}},
        {123, 10, {7, 9, 2, 5, 10, 4, 1, 8, 6, 3}},
    };

    for (const AShuffledList& one : truth) {
        AutoPtr<IList> list = NewList();
        for (Integer i = 1;  i <= one.length;  i++) {
            list->Add(CoreUtils::Box(i));
        }
        AutoPtr<IRandom> rnd = RandomSeeded(one.seed);
        EXPECT_EQ(NOERROR, Collections::Shuffle(list, rnd))
                << "seed " << one.seed << " length " << one.length;

        std::vector<Integer> got = NumbersIn(list);
        std::vector<Integer> expected;
        for (Integer i = 0;  i < one.length;  i++) {
            expected.push_back(one.places[i]);
        }
        EXPECT_EQ(expected, got) << "seed " << one.seed << " length " << one.length;
    }
}

TEST(CollectionsTest, ShufflingTwiceWithTheSameRandomGoesOnFromThere)
{
    // java: the same Random shuffled through twice answers 1,3,4,5,2.
    AutoPtr<IList> list = NewList();
    for (Integer i = 1;  i <= 5;  i++) {
        list->Add(CoreUtils::Box(i));
    }
    AutoPtr<IRandom> rnd = RandomSeeded(42);
    EXPECT_EQ(NOERROR, Collections::Shuffle(list, rnd));
    EXPECT_EQ(NOERROR, Collections::Shuffle(list, rnd));
    EXPECT_EQ((std::vector<Integer>{1, 3, 4, 5, 2}), NumbersIn(list));
}

TEST(CollectionsTest, ShufflingNothingOrWithoutARandom)
{
    AutoPtr<IList> list = NumberedList({1, 2, 3});
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, Collections::Shuffle(nullptr, RandomSeeded(1)));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, Collections::Shuffle(list, nullptr));

    AutoPtr<IList> none = NewList();
    EXPECT_EQ(NOERROR, Collections::Shuffle(none, RandomSeeded(1)));
    EXPECT_TRUE(NumbersIn(none).empty());

    AutoPtr<IList> one = NumberedList({7});
    EXPECT_EQ(NOERROR, Collections::Shuffle(one, RandomSeeded(1)));
    EXPECT_EQ((std::vector<Integer>{7}), NumbersIn(one));
}

//---- What java answers to a scripted run over a list that cannot be changed ----

using como::util::CLinkedList;
using como::util::IIterator;
using como::util::IListIterator;

/** The name java gives to what a call was refused with. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::E_UNSUPPORTED_OPERATION_EXCEPTION) {
        return String("UnsupportedOperationException");
    }
    if (ec == como::core::E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("ArrayIndexOutOfBoundsException");
    }
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("IndexOutOfBoundsException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    if (ec == como::core::E_ILLEGAL_STATE_EXCEPTION) {
        return String("IllegalStateException");
    }
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("NoSuchElementException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    return String::Format("%d", ec);
}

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

static void AppendOutcome(
    /* [in, out] */ String& out,
    /* [in] */ ECode ec)
{
    AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec) : String("-"));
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

static AutoPtr<IInterface> BoxedIn(
    /* [in] */ const String& token)
{
    if (token.Equals("~")) {
        return nullptr;
    }
    return CoreUtils::Box(atoi(token.string()));
}

static String JoinedList(
    /* [in] */ IList* list)
{
    Integer size = 0;
    if (FAILED(list->GetSize(size))) {
        return String("?");
    }
    String seen("");
    for (Integer i = 0;  i < size;  i++) {
        AutoPtr<IInterface> one;
        if (FAILED(list->Get(i, one))) {
            return String("?");
        }
        if (seen.GetLength() > 0) {
            seen += String(".");
        }
        seen += TextOf(one);
    }
    return (seen.GetLength() == 0) ? String("-") : seen;
}

/**
 * One scripted run over a list that cannot be changed, answered the way the
 * java probe answers it.
 */
static String AskOfAListThatCannotBeChanged(
    /* [in] */ const char* row)
{
    AutoPtr<IList> behind;
    AutoPtr<IList> view;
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

        if (op.Equals("a") || op.Equals("b")) {
            behind = nullptr;
            if (op.Equals("a")) {
                CArrayList::New(IID_IList, (IInterface**)&behind);
            }
            else {
                CLinkedList::New(IID_IList, (IInterface**)&behind);
            }
            if (rest.GetLength() > 0) {
                Integer at = 0;
                for (;;) {
                    Integer comma = rest.IndexOf(",", at);
                    String one = (comma < 0) ? rest.Substring(at, rest.GetLength())
                                             : rest.Substring(at, comma);
                    Boolean changed = false;
                    behind->Add(BoxedIn(one), &changed);
                    if (comma < 0) {
                        break;
                    }
                    at = comma + 1;
                }
            }
            view = nullptr;
            window = nullptr;
            it = nullptr;
            listIt = nullptr;
            view = Collections::CreateUnmodifiableList(behind.Get());
            AppendAnswer(out, (nullptr == view.Get()) ? String("!NullPointerException")
                                                      : String("-"));
            continue;
        }
        if (op.Equals("arr")) {
            AppendAnswer(out, JoinedList(behind.Get()));
            continue;
        }

        if (nullptr == view.Get()) {
            AppendAnswer(out, String("!NullPointerException"));
            continue;
        }

        if (op.Equals("gt")) {
            AutoPtr<IInterface> one;
            ECode ec = view->Get(atoi(rest.string()), one);
            AppendOne(out, ec, one.Get());
        }
        else if (op.Equals("st")) {
            Integer comma = rest.IndexOf(",");
            IInterface* prev = nullptr;
            ECode ec = view->Set(atoi(rest.Substring(0, comma).string()),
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
        else if (op.Equals("sz")) {
            Integer size = -1;
            ECode ec = view->GetSize(size);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendNumber(out, size);
            }
        }
        else if (op.Equals("ie")) {
            Boolean empty = false;
            ECode ec = view->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, empty);
            }
        }
        else if (op.Equals("cl")) {
            AppendOutcome(out, view->Clear());
        }
        else if (op.Equals("add")) {
            Boolean changed = false;
            ECode ec = view->Add(BoxedIn(rest), &changed);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (op.Equals("adi")) {
            Integer comma = rest.IndexOf(",");
            AppendOutcome(out, view->Add(atoi(rest.Substring(0, comma).string()),
                    BoxedIn(rest.Substring(comma + 1, rest.GetLength()))));
        }
        else if (op.Equals("rm")) {
            Boolean changed = false;
            ECode ec = view->Remove(BoxedIn(rest), &changed);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (op.Equals("rmi")) {
            IInterface* taken = nullptr;
            ECode ec = view->Remove(atoi(rest.string()), &taken);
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
        else if (op.Equals("ct")) {
            Boolean held = false;
            ECode ec = view->Contains(BoxedIn(rest), held);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, held);
            }
        }
        else if (op.Equals("io")) {
            Integer index = -1;
            ECode ec = view->IndexOf(BoxedIn(rest), index);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendNumber(out, index);
            }
        }
        else if (op.Equals("ta")) {
            Array<IInterface*>* held = nullptr;
            ECode ec = view->ToArray(&held);
            if (FAILED(ec) || (nullptr == held)) {
                if (nullptr != held) {
                    delete held;
                }
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                String seen("");
                for (Long i = 0;  i < held->GetLength();  i++) {
                    if (seen.GetLength() > 0) {
                        seen += String(".");
                    }
                    seen += TextOf((*held)[i]);
                }
                AppendAnswer(out, (seen.GetLength() == 0) ? String("-") : seen);
                delete held;
            }
        }
        else if (op.Equals("str")) {
            String text;
            ECode ec = IObject::Probe(view.Get())->ToString(text);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec) : text);
        }
        else if (op.Equals("lk")) {
            it = nullptr;
            AppendOutcome(out, view->GetIterator(it));
        }
        else if (op.Equals("in")) {
            AutoPtr<IInterface> one;
            ECode ec = (nullptr == it.Get()) ? como::core::E_NULL_POINTER_EXCEPTION
                                            : it->Next(one);
            AppendOne(out, ec, one.Get());
        }
        else if (op.Equals("ih")) {
            Boolean hasNext = false;
            ECode ec = it->HasNext(hasNext);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, hasNext);
            }
        }
        else if (op.Equals("ir")) {
            AppendOutcome(out, (nullptr == it.Get()) ? como::core::E_NULL_POINTER_EXCEPTION
                                                    : it->Remove());
        }
        else if (op.Equals("li")) {
            listIt = nullptr;
            AppendOutcome(out, view->GetListIterator(listIt));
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
            Integer comma = rest.IndexOf(",");
            AutoPtr<IInterface> one = BoxedIn(rest.Substring(comma + 1, rest.GetLength()));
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
            ECode ec = view->SubList(atoi(rest.Substring(0, comma).string()),
                    atoi(rest.Substring(comma + 1, rest.GetLength()).string()), window);
            AppendOutcome(out, ec);
        }
        else if (nullptr == window.Get()) {
            AppendAnswer(out, String("!NullPointerException"));
        }
        else if (op.Equals("ssz")) {
            Integer size = -1;
            ECode ec = window->GetSize(size);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendNumber(out, size);
            }
        }
        else if (op.Equals("sget")) {
            AutoPtr<IInterface> one;
            ECode ec = window->Get(atoi(rest.string()), one);
            AppendOne(out, ec, one.Get());
        }
        else if (op.Equals("sst")) {
            Integer comma = rest.IndexOf(",");
            IInterface* prev = nullptr;
            ECode ec = window->Set(atoi(rest.Substring(0, comma).string()),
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
        else if (op.Equals("sadd")) {
            Boolean changed = false;
            ECode ec = window->Add(BoxedIn(rest), &changed);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (op.Equals("srm")) {
            Boolean changed = false;
            ECode ec = window->Remove(BoxedIn(rest), &changed);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendWhether(out, changed);
            }
        }
        else if (op.Equals("ssub")) {
            Integer comma = rest.IndexOf(",");
            ECode ec = window->SubList(atoi(rest.Substring(0, comma).string()),
                    atoi(rest.Substring(comma + 1, rest.GetLength()).string()), window);
            AppendOutcome(out, ec);
        }
        else {
            AppendAnswer(out, String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfAListThatCannotBeChanged {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfAListThatCannotBeChanged
        JAVA_ANSWERED_OF_A_LIST_THAT_CANNOT_BE_CHANGED[] = {
    { "a:1,2,3;sz;ie;str;ta;gt:0;gt:3;gt:-1", "-|3|false|[1, 2, 3]|1.2.3|1|!IndexOutOfBoundsException|!IndexOutOfBoundsException" },
    { "a;sz;ie;str;ta", "-|0|true|[]|-" },
    { "a:1,2,3;st:1,9;add:4;adi:0,4;rm:2;rmi:1;cl;arr;sz;str", "-|!UnsupportedOperationException|!UnsupportedOperationException|!UnsupportedOperationException|!UnsupportedOperationException|!UnsupportedOperationException|!UnsupportedOperationException|1.2.3|3|[1, 2, 3]" },
    { "a:1,2,3;ct:2;ct:9;io:2;io:9;arr", "-|true|false|1|-1|1.2.3" },
    { "a:1,2,3;lk;ih;in;ih;in;ir;arr", "-|-|true|1|true|2|!UnsupportedOperationException|1.2.3" },
    { "a:1,2,3;lk;ir;arr", "-|-|!UnsupportedOperationException|1.2.3" },
    { "a:1,2,3;li;lin;lir;arr", "-|-|1|!UnsupportedOperationException|1.2.3" },
    { "a:1,2,3;li;lin;lis:0,9;arr", "-|-|1|!UnsupportedOperationException|1.2.3" },
    { "a:1,2,3;li;lin;lia:7;arr", "-|-|1|!UnsupportedOperationException|1.2.3" },
    { "a:1,2,3;sub:1,3;ssz;str;arr", "-|-|2|[1, 2, 3]|1.2.3" },
    { "a:1,2,3;sub:1,3;sst:0,9;arr", "-|-|!UnsupportedOperationException|1.2.3" },
    { "a:1,2,3;sub:1,3;sget:0;sget:2", "-|-|2|!IndexOutOfBoundsException" },
    { "a:1,2,3;sub:1,3;sadd:4;arr", "-|-|!UnsupportedOperationException|1.2.3" },
    { "a:1,2,3;sub:1,3;srm:2;arr", "-|-|!UnsupportedOperationException|1.2.3" },
    { "a:1,2,3;sub:1,3;ssub:0,2;ssz;str", "-|-|-|2|[1, 2, 3]" },
    { "a:1,2,3;sub:2,1;ssz", "-|!IllegalArgumentException|!NullPointerException" },
    { "a:1,2,3;sub:-1,2;ssz", "-|!IndexOutOfBoundsException|!NullPointerException" },
    { "a:1,2,3;sub:0,9;ssz", "-|!IndexOutOfBoundsException|!NullPointerException" },
    { "a:1,2,3;sub:0,0;ssz;str;arr", "-|-|0|[1, 2, 3]|1.2.3" },
    { "a:1,2,3;sub:0,3;ssz;str", "-|-|3|[1, 2, 3]" },
    { "b:1,2,3;sz;str;sub:1,3;ssz;str", "-|3|[1, 2, 3]|-|2|[1, 2, 3]" },
    { "b:1,2,3;sub:2,1;ssz", "-|!IllegalArgumentException|!NullPointerException" },
    { "b:1,2,3;sub:-1,2;ssz", "-|!IndexOutOfBoundsException|!NullPointerException" },
    { "b:1,2,3;sub:0,9;ssz", "-|!IndexOutOfBoundsException|!NullPointerException" },
    { "b:1,2,3;sub:0,0;ssz;str", "-|-|0|[1, 2, 3]" },
    { "b:1,2,3;sub:1,3;sst:0,9;str", "-|-|!UnsupportedOperationException|[1, 2, 3]" },
    { "b:1,2,3;sub:1,3;ssub:0,2;ssz", "-|-|-|2" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_A_LIST_THAT_CANNOT_BE_CHANGED \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_LIST_THAT_CANNOT_BE_CHANGED) / \
               sizeof(JAVA_ANSWERED_OF_A_LIST_THAT_CANNOT_BE_CHANGED[0])))

TEST(CollectionsTest, WhatJavaAnswersToEachOfTheseRunsOverAListThatCannotBeChanged)
{
    for (Integer i = 0;
            i < HOW_MANY_JAVA_ANSWERS_OF_A_LIST_THAT_CANNOT_BE_CHANGED;  i++) {
        String got = AskOfAListThatCannotBeChanged(
                JAVA_ANSWERED_OF_A_LIST_THAT_CANNOT_BE_CHANGED[i].spec);
        EXPECT_STREQ(
                JAVA_ANSWERED_OF_A_LIST_THAT_CANNOT_BE_CHANGED[i].answers, got.string())
                << "the run: "
                << JAVA_ANSWERED_OF_A_LIST_THAT_CANNOT_BE_CHANGED[i].spec;
    }
}

//---- B194: what a walk refuses is what the whole call answers -------------
//
// The walks behind Contains, ToArray and RemoveAll ask the walk whether
// there is more at every step, and take what each step refuses with them.
// A walk that stands on a window whose list was changed behind its back is
// refused from a step on - the B33 shape - and that refusal used to be read
// as "no": the answer came back short, or came back as "not there", and the
// call said it had gone well. The walk here is one of the caller's own, so
// the refusal is built in and the ask is answered the way java answers it:
// with the refusal itself.

namespace {

/** A walk that answers its first two steps and refuses from the third on. */
class RefusingIterator194
    : public SyncObject
    , public IIterator
{
public:
    COMO_INTERFACE_DECL();

    ECode HasNext(
        /* [out] */ Boolean& result) override
    {
        if (mAsked >= 2) {
            return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
        }
        result = true;
        mAsked++;
        return NOERROR;
    }

    ECode Next(
        /* [out] */ AutoPtr<IInterface>& object) override
    {
        if (mGiven >= 2) {
            return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
        }
        mGiven++;
        como::core::CInteger::New(mGiven, como::core::IID_IInteger,
                (IInterface**)&object);
        return NOERROR;
    }

    ECode Remove() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

private:
    Integer mAsked = 0;
    Integer mGiven = 0;
};

COMO_INTERFACE_IMPL_1(RefusingIterator194, SyncObject, IIterator);

/**
 * A collection whose walk refuses from the third step on. What the size
 * says and what the walk says do not agree - which is exactly what a
 * collection changed behind a walk's back looks like from inside.
 */
class StubCollection194
    : public como::util::AbstractCollection
{
public:
    COMO_INTERFACE_DECL();

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        AutoPtr<RefusingIterator194> walk = new RefusingIterator194();
        it = static_cast<IIterator*>(walk.Get());
        return NOERROR;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 1;
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_2(StubCollection194, como::util::AbstractCollection, ICollection,
        IIterable);

AutoPtr<ICollection> StubbedB194()
{
    StubCollection194* stub = new StubCollection194();
    return static_cast<ICollection*>(stub);
}

}  // namespace

TEST(CollectionTest, WhatTheWalkRefusesIsWhatToArrayAnswers)
{
    AutoPtr<ICollection> stubbed = StubbedB194();
    ASSERT_TRUE(nullptr != stubbed.Get());
    Array<IInterface*>* got = nullptr;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            stubbed->ToArray(&got));
}

TEST(CollectionTest, WhatTheWalkRefusesIsWhatContainsAnswers)
{
    AutoPtr<ICollection> stubbed = StubbedB194();
    ASSERT_TRUE(nullptr != stubbed.Get());
    AutoPtr<IInterface> wanted = CoreUtils::Box(99);
    Boolean there = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            stubbed->Contains(wanted.Get(), there));
}

TEST(CollectionTest, WhatTheWalkRefusesIsWhatRemoveAllAnswers)
{
    AutoPtr<ICollection> stubbed = StubbedB194();
    ASSERT_TRUE(nullptr != stubbed.Get());
    AutoPtr<como::util::IArrayList> named;
    ASSERT_EQ(NOERROR, CArrayList::New(como::util::IID_IArrayList,
            (IInterface**)&named));
    ASSERT_EQ(NOERROR, named->Add(CoreUtils::Box(99)));
    Boolean changed = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            stubbed->RemoveAll(ICollection::Probe(named.Get()), &changed));
}

//---- B197: what lists of different makes owe each other -------------------
//
// java's List contract: two lists are equal when they hold the same elements
// in the same order, whatever make they are; and a list's hash is the same
// arithmetic over its elements for every make - one to start, thirty-one
// times the hash so far plus the element's own, over and over.

TEST(CollectionTest, ListsOfDifferentMakesAgreeOnEqualsAndHash)
{
    AutoPtr<como::util::IArrayList> fromArrayList;
    ASSERT_EQ(NOERROR, CArrayList::New(como::util::IID_IArrayList,
            (IInterface**)&fromArrayList));
    AutoPtr<como::util::IVector> fromVector;
    ASSERT_EQ(NOERROR, como::util::CVector::New(como::util::IID_IVector,
            (IInterface**)&fromVector));
    for (Integer i = 0; i < 3; i++) {
        AutoPtr<IInterface> e = CoreUtils::Box(i);
        ASSERT_EQ(NOERROR, fromArrayList->Add(e));
        ASSERT_EQ(NOERROR, fromVector->AddElement(e));
    }

    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(fromArrayList.Get())->Equals(
            fromVector.Get(), same));
    EXPECT_TRUE(same) << "an ArrayList equals a Vector holding the same";

    Long hashOfArrayList = -1, hashOfVector = -1;
    ASSERT_EQ(NOERROR, IObject::Probe(fromArrayList.Get())->GetHashCode(hashOfArrayList));
    ASSERT_EQ(NOERROR, IObject::Probe(fromVector.Get())->GetHashCode(hashOfVector));
    EXPECT_EQ(hashOfArrayList, hashOfVector) << "the same arithmetic for both";

    // Spelled out: one to start; 31*1+0=31; 31*31+1=962; 31*962+2=29824.
    EXPECT_EQ(29824L, hashOfVector);

    // A list one longer is a different list.
    ASSERT_EQ(NOERROR, fromVector->AddElement(CoreUtils::Box(3)));
    ASSERT_EQ(NOERROR, IObject::Probe(fromArrayList.Get())->Equals(
            fromVector.Get(), same));
    EXPECT_FALSE(same) << "sizes differ";
}

//---- B197-2: what the compared walk refuses is what equals answers ---------
//
// B194 armed a walk on the collection being asked; here the refusal stands on
// the other side - the list that equals is called with - and the walk is one
// of the caller's own making, so the refusal can be built in and handed to
// AbstractList::Equals exactly where it asks. Its HasNext refuses from the
// third ask on, while its Next keeps answering: the refusal has to travel by
// itself, not by way of a next that refuses too (the refinement B194 left
// undone).

namespace {

/**
 * A list walk that answers its first two asks and refuses from the third on,
 * while its Next keeps answering whatever it is asked for.
 */
class RefusingListIterator197
    : public SyncObject
    , public IListIterator
{
public:
    COMO_INTERFACE_DECL();

    ECode HasNext(
        /* [out] */ Boolean& result) override
    {
        fprintf(stderr, "DEBUG: LI HasNext mAsked=%d\n", (int)mAsked);
        if (mAsked >= 2) {
            fprintf(stderr, "DEBUG: LI -> CME\n");
            return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
        }
        result = true;
        mAsked++;
        return NOERROR;
    }

    ECode Next(
        /* [out] */ AutoPtr<IInterface>& object) override
    {
        fprintf(stderr, "DEBUG: LI Next mGiven=%d\n", (int)mGiven);
        // The elements answer the same ones the other list holds - 0, 1 -
        // so that the comparison walks together, and the refusal of HasNext
        // is the only thing that can part the two.
        como::core::CInteger::New(mGiven, como::core::IID_IInteger,
                (IInterface**)&object);
        mGiven++;
        return NOERROR;
    }

    ECode HasPrevious(
        /* [out] */ Boolean& result) override
    {
        result = false;
        return NOERROR;
    }

    ECode Previous(
        /* [out] */ AutoPtr<IInterface>& object) override
    {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }

    ECode GetNextIndex(
        /* [out] */ Integer& index) override
    {
        index = mGiven;
        return NOERROR;
    }

    ECode GetPreviousIndex(
        /* [out] */ Integer& index) override
    {
        index = -1;
        return NOERROR;
    }

    ECode Remove() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Set(
        /* [in] */ IInterface* object) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Add(
        /* [in] */ IInterface* object) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

private:
    Integer mAsked = 0;
    Integer mGiven = 0;
};

COMO_INTERFACE_IMPL_1(RefusingListIterator197, SyncObject, IListIterator);

/**
 * A list whose walk refuses from the third ask on, while Next keeps
 * answering: what AbstractList::Equals compares against is exactly this.
 */
class StubList197
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        // The plain walk of B194 - HasNext refuses from the third ask on,
        // Next keeps answering - is what GetHashCode walks with.
        AutoPtr<IIterator> walk = static_cast<IIterator*>(new RefusingIterator194());
        it = walk;
        return NOERROR;
    }

    ECode GetListIterator(
        /* [out] */ AutoPtr<IListIterator>& it) override
    {
        AutoPtr<RefusingListIterator197> walk = new RefusingListIterator197();
        it = static_cast<IListIterator*>(walk.Get());
        return NOERROR;
    }

    ECode GetListIterator(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IListIterator>& it) override
    {
        return GetListIterator(it);
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 2;
        return NOERROR;
    }

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::CInteger::New(index, como::core::IID_IInteger,
                (IInterface**)&element);
    }
};

COMO_INTERFACE_IMPL_2(StubList197, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(CollectionTest, WhatTheComparedWalkRefusesComesOutOfEquals)
{
    AutoPtr<como::util::IArrayList> real;
    ASSERT_EQ(NOERROR, CArrayList::New(como::util::IID_IArrayList,
            (IInterface**)&real));
    for (Integer i = 0; i < 2; i++) {
        ASSERT_EQ(NOERROR, real->Add(CoreUtils::Box(i)));
    }

    AutoPtr<StubList197> stub = new StubList197();
    AutoPtr<IList> asList = static_cast<IList*>(stub);

    Boolean same = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            IObject::Probe(real.Get())->Equals(asList.Get(), same));
}

TEST(CollectionTest, WhatItsOwnWalkRefusesComesOutOfItsHash)
{
    AutoPtr<StubList197> stub = new StubList197();
    AutoPtr<IList> asList = static_cast<IList*>(stub);

    Long hash = -1;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            IObject::Probe(asList.Get())->GetHashCode(hash));
}

//---- B198: what the wrapped list refuses comes through the wrapper ---------
//
// A synchronized list answers equals and hash with its wrapped list's own
// answers. The wrapper used to ask for them through the runtime's static
// helpers, which take the text and drop the refusal: a wrapped list whose
// walk was changed behind its back answered equals with a plain "no" and
// hash with nothing said. Here the wrapped list is one that refuses on
// purpose, so the refusal is built in.

namespace {

class RefusingContents197
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [out] */ AutoPtr<IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 2;
        return NOERROR;
    }

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::CInteger::New(index, como::core::IID_IInteger,
                (IInterface**)&element);
    }
};

COMO_INTERFACE_IMPL_2(RefusingContents197, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(CollectionTest, WhatTheWrappedListRefusesComesThroughTheWrapper)
{
    AutoPtr<RefusingContents197> inner = new RefusingContents197();
    AutoPtr<IList> asList = static_cast<IList*>(inner);
    AutoPtr<IList> wrapper = Collections::CreateSynchronizedList(asList.Get(), nullptr);
    ASSERT_TRUE(nullptr != wrapper.Get());

    Boolean same = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            IObject::Probe(wrapper.Get())->Equals(CoreUtils::Box(1), same));

    Long hash = -1;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            IObject::Probe(wrapper.Get())->GetHashCode(hash));
}

//---- B199: what an element's own equals refuses comes out of the ask -------
//
// java's collections ask each element's own equals, and what it refuses
// comes out of the ask - contains says so, hash says so. The runtime's
// static helper takes the answer and drops the refusal, so every ask used
// to come back "not the same" no matter what the element said. The element
// here is a window over a list whose list was changed behind its back - the
// B33 shape - and two windows over the same list refuse the same way, so
// the asks below have a real, refusing element to work with.

namespace {

/**
 * A list with two windows over the same list, both armed: each refuses the
 * way a walk refuses when the list behind it was changed, and each is a
 * real element that a collection can hold.
 */
class ArmedElementPair
{
public:
    ArmedElementPair()
    {
        CArrayList::New(como::util::IID_IArrayList, (IInterface**)&mBase);
        AutoPtr<IInterface> e = CoreUtils::Box(1);
        mBase->Add(e);
        mBase->SubList(0, 1, mFirst);
        mBase->Add(e);
        mBase->SubList(0, 1, mSecond);
    }

    AutoPtr<IInterface> First()
    {
        return static_cast<IInterface*>(mFirst.Get());
    }

    AutoPtr<IInterface> Second()
    {
        return static_cast<IInterface*>(mSecond.Get());
    }

private:
    AutoPtr<como::util::IArrayList> mBase;
    AutoPtr<como::util::IList> mFirst;
    AutoPtr<como::util::IList> mSecond;
};

}  // namespace

TEST(CollectionTest, WhatAnElementRefusesComesOutOfContains)
{
    ArmedElementPair pair;
    // The holder is a window over a list that already holds the first armed
    // window: the holder has no Contains of its own, so the ask goes the way
    // of the AbstractCollection, and its walk is not armed - the refusal the
    // ask meets is the element's own.
    AutoPtr<como::util::IArrayList> base;
    ASSERT_EQ(NOERROR, CArrayList::New(como::util::IID_IArrayList,
            (IInterface**)&base));
    ASSERT_EQ(NOERROR, base->Add(pair.First()));
    AutoPtr<como::util::IList> holder;
    ASSERT_EQ(NOERROR, base->SubList(0, 1, holder));
    ASSERT_TRUE(nullptr != holder.Get());

    Boolean there = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            holder->Contains(pair.Second(), there));
}

TEST(CollectionTest, WhatAnElementRefusesComesOutOfItsHash)
{
    ArmedElementPair pair;
    AutoPtr<como::util::IArrayList> holder;
    ASSERT_EQ(NOERROR, CArrayList::New(como::util::IID_IArrayList,
            (IInterface**)&holder));
    ASSERT_EQ(NOERROR, holder->Add(pair.First()));

    Long hash = -1;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            IObject::Probe(holder.Get())->GetHashCode(hash));
}

//---- B208: the wrapper is not the collection it stands in front of ---------
//
// java's unmodifiableCollection wrapper does not override equals or hashCode:
// the wrapper's own identity is the answer (JVM probe: a wrapper over a list
// answers false when asked about the very list behind it, and its hash is
// not the list's). Its UnmodifiableSet/List/Map heirs do override both and
// delegate - the set here answers true and hashes as the set it stands in
// front of (hash of "a" is 97).

TEST(CollectionTest, TheCollectionWrapperAnswersWithItsOwnIdentity)
{
    AutoPtr<como::util::IArrayList> real;
    ASSERT_EQ(NOERROR, CArrayList::New(como::util::IID_IArrayList,
            (IInterface**)&real));
    ASSERT_EQ(NOERROR, real->Add(CoreUtils::Box(1)));

    AutoPtr<IList> listWrapper = Collections::CreateUnmodifiableList(
            IList::Probe(real.Get()));
    ASSERT_TRUE(nullptr != listWrapper.Get());

    AutoPtr<ICollection> collectionWrapper = Collections::CreateUnmodifiableCollection(
            ICollection::Probe(real.Get()));
    ASSERT_TRUE(nullptr != collectionWrapper.Get());

    // The list wrapper delegates (java's UnmodifiableList overrides both).
    Boolean same = false;
    ASSERT_EQ(NOERROR, IObject::Probe(listWrapper.Get())->Equals(real.Get(), same));
    EXPECT_TRUE(same) << "the list wrapper answers as the list behind it";
    Long hash = -1;
    ASSERT_EQ(NOERROR, IObject::Probe(listWrapper.Get())->GetHashCode(hash));
    EXPECT_EQ(32L, hash) << "one element: 31*1+1, the hash of the list behind";

    // The collection wrapper answers with its own identity (java's
    // UnmodifiableCollection does not override either).
    ASSERT_EQ(NOERROR, IObject::Probe(collectionWrapper.Get())->Equals(real.Get(), same));
    EXPECT_FALSE(same) << "the wrapper is not the collection behind it";
}

//---- B209: the map wrapper, entry set wrapper and entry wrapper ------------
//
// java's unmodifiableMap hands out a map whose queries go to the map behind
// it and whose every mutation refuses; its entry set hands out wrapped
// entries whose SetValue refuses, and the set's own add/remove refuse too.
// The factory did not exist until now: what a caller got was a plain map.

TEST(CollectionTest, TheMapWrapperDelegatesQueriesAndRefusesMutations)
{
    AutoPtr<IMap> real;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&real));
    AutoPtr<IInterface> k = CoreUtils::Box(1);
    AutoPtr<IInterface> v = CoreUtils::Box(97);
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, real->Put(k.Get(), v.Get(), &gone));

    AutoPtr<IMap> wrapper = Collections::CreateUnmodifiableMap(real.Get());
    ASSERT_TRUE(nullptr != wrapper.Get());

    AutoPtr<IInterface> found;
    ASSERT_EQ(NOERROR, wrapper->Get(k.Get(), found));
    EXPECT_NE(nullptr, found.Get()) << "the query goes through";   // the value is the box of 1
    Integer size = -1;
    ASSERT_EQ(NOERROR, wrapper->GetSize(size));
    EXPECT_EQ(1, size);
    Long hash = -1;
    ASSERT_EQ(NOERROR, IObject::Probe(wrapper.Get())->GetHashCode(hash));
    Long realHash = -1;
    ASSERT_EQ(NOERROR, IObject::Probe(wrapper.Get())->GetHashCode(realHash));
    EXPECT_EQ(realHash, hash) << "hash delegates (java overrides it here)";

    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            wrapper->Put(k.Get(), v.Get(), &gone));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, wrapper->Remove(k.Get(), &gone));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, wrapper->Clear());
    EXPECT_EQ(NOERROR, IMap::Probe(wrapper.Get())->GetSize(size));
    EXPECT_EQ(1, size) << "nothing was changed";
}

TEST(CollectionTest, TheEntrySetWrapperRefusesSetValueAndRemove)
{
    AutoPtr<IMap> real;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&real));
    AutoPtr<IInterface> k = CoreUtils::Box(1);
    AutoPtr<IInterface> v = CoreUtils::Box(97);
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, real->Put(k.Get(), v.Get(), &gone));

    AutoPtr<IMap> wrapper = Collections::CreateUnmodifiableMap(real.Get());
    ASSERT_TRUE(nullptr != wrapper.Get());
    AutoPtr<ISet> entries;
    ASSERT_EQ(NOERROR, wrapper->GetEntrySet(entries));
    ASSERT_TRUE(nullptr != entries.Get());

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, entries->GetIterator(it));
    ASSERT_TRUE(nullptr != it.Get());
    AutoPtr<IInterface> entry;
    ASSERT_EQ(NOERROR, it->Next(entry));
    ASSERT_TRUE(nullptr != entry.Get());

    // The entry hands out its key and value, and refuses SetValue.
    AutoPtr<IMapEntry> asEntry = IMapEntry::Probe(entry.Get());
    ASSERT_TRUE(nullptr != asEntry.Get());
    AutoPtr<IInterface> keyOut;
    ASSERT_EQ(NOERROR, asEntry->GetKey(keyOut));
    EXPECT_NE(nullptr, keyOut.Get()) << "the key goes through (it is the box of 1)";
    AutoPtr<IInterface> oldOut;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            asEntry->SetValue(CoreUtils::Box(1), &oldOut));

    // The set itself refuses to remove, and the iterator's Remove too.
    Integer size = -1;
    Boolean contained = true;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            entries->Remove(entry.Get(), &contained));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, it->Remove());
    EXPECT_EQ(NOERROR, IMap::Probe(wrapper.Get())->GetSize(size));
    EXPECT_EQ(1, size) << "nothing was changed";
}

//---- B214: a map walk that refuses is still refused --------------------------
//
// B194 made HasNext's refusal travel out of AbstractCollection, but the
// walks in AbstractMap still call Next (and the entry's GetValue/GetKey)
// as bare statements: a refusal there is swallowed, and the answer becomes
// "not there" or a null-pointer complaint instead of what the walk said.
// The stub below hands out a walk whose Next refuses at once, and a map
// whose entry set is that walk, so ContainsValue/ContainsKey have nowhere
// else to get their answer from.

namespace {

class RefusingIterator214
    : public SyncObject
    , public IIterator
{
public:
    COMO_INTERFACE_DECL();

    ECode HasNext(
        /* [out] */ Boolean& result) override
    {
        result = true;
        return NOERROR;
    }

    ECode Next(
        /* [out] */ AutoPtr<IInterface>& object) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode Remove() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(RefusingIterator214, SyncObject, IIterator);

class StubSet214
    : public AbstractSet
{
public:
    COMO_INTERFACE_DECL();

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        AutoPtr<RefusingIterator214> walk = new RefusingIterator214();
        it = static_cast<IIterator*>(walk.Get());
        return NOERROR;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 1;
        return NOERROR;
    }

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_2(StubSet214, AbstractSet, ISet, IIterable);

class StubMap214
    : public como::util::AbstractMap
{
public:
    COMO_INTERFACE_DECL();

    ECode GetEntrySet(
        /* [out] */ AutoPtr<ISet>& entries) override
    {
        StubSet214* set = new StubSet214();
        entries = static_cast<ISet*>(set);
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(StubMap214, como::util::AbstractMap, IMap);

}  // namespace

TEST(CollectionTest, WhatTheWalkRefusesIsWhatContainsValueAnswers)
{
    AutoPtr<IMap> stubbed = static_cast<IMap*>(new StubMap214());
    ASSERT_TRUE(nullptr != stubbed.Get());
    AutoPtr<IInterface> asked = CoreUtils::Box(1);
    Boolean result = false;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            stubbed->ContainsValue(asked.Get(), result));
}

TEST(CollectionTest, WhatTheWalkRefusesIsWhatContainsKeyAnswers)
{
    AutoPtr<IMap> stubbed = static_cast<IMap*>(new StubMap214());
    ASSERT_TRUE(nullptr != stubbed.Get());
    AutoPtr<IInterface> asked = CoreUtils::Box(1);
    Boolean result = false;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            stubbed->ContainsKey(asked.Get(), result));
}

//---- B215: the same refusal, in a Hashtable's PutAll ------------------------
//
// B214 cleared AbstractMap and HashMap, but Hashtable has the same bare
// calls: GetIterator, Next, and the entry's GetKey/GetValue. The stub walk
// refuses at Next while still handing out a well-formed entry, so the old
// code answers NOERROR (it carried on and put the entry in) instead of
// the refusal. It is built that way so the pre-fix case neither crashes
// on a null entry nor spins forever.

namespace {

class RefusingIterator215
    : public SyncObject
    , public IIterator
{
public:
    COMO_INTERFACE_DECL();

    ECode HasNext(
        /* [out] */ Boolean& result) override
    {
        result = (0 == mAsked);
        mAsked++;
        return NOERROR;
    }

    ECode Next(
        /* [out] */ AutoPtr<IInterface>& object) override
    {
        AutoPtr<como::util::AbstractMap::SimpleEntry> entry =
                new como::util::AbstractMap::SimpleEntry();
        FAIL_RETURN(entry->Constructor(CoreUtils::Box(1), CoreUtils::Box(2)));
        object = static_cast<IMapEntry*>(entry.Get());
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode Remove() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

private:
    Integer mAsked = 0;
};

COMO_INTERFACE_IMPL_1(RefusingIterator215, SyncObject, IIterator);

class StubSet215
    : public AbstractSet
{
public:
    COMO_INTERFACE_DECL();

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        AutoPtr<RefusingIterator215> walk = new RefusingIterator215();
        it = static_cast<IIterator*>(walk.Get());
        return NOERROR;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 1;
        return NOERROR;
    }

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_2(StubSet215, AbstractSet, ISet, IIterable);

class StubMap215
    : public como::util::AbstractMap
{
public:
    COMO_INTERFACE_DECL();

    ECode GetEntrySet(
        /* [out] */ AutoPtr<ISet>& entries) override
    {
        StubSet215* set = new StubSet215();
        entries = static_cast<ISet*>(set);
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(StubMap215, como::util::AbstractMap, IMap);

}  // namespace

TEST(CollectionTest, WhatTheEntryWalkRefusesIsWhatPutAllAnswers)
{
    AutoPtr<IMap> table;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IMap, (IInterface**)&table));
    AutoPtr<IMap> from = static_cast<IMap*>(new StubMap215());
    ASSERT_TRUE(nullptr != from.Get());
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            table->PutAll(from.Get()));
}

//---- B216: the same refusal, in the collection base classes ----------------
//
// AbstractList::AddAll, AbstractSet::RemoveAll and the three walks in
// AbstractSequentialList still call Next as a bare statement. The stub
// collection hands out the B215 walk (one true HasNext, a well-formed
// object, and a refusal at Next), so the old code quietly adds that object
// and answers NOERROR instead of carrying the refusal out.

namespace {

class StubCollection216
    : public como::util::AbstractCollection
{
public:
    COMO_INTERFACE_DECL();

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        AutoPtr<RefusingIterator215> walk = new RefusingIterator215();
        it = static_cast<IIterator*>(walk.Get());
        return NOERROR;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 1;
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_2(StubCollection216, como::util::AbstractCollection, ICollection,
        IIterable);

class StubList216
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_2(StubList216, como::util::AbstractList, IList, IIterable);

}  // namespace

TEST(CollectionTest, WhatTheWalkRefusesIsWhatAddAllAnswers)
{
    AutoPtr<IList> list = static_cast<IList*>(new StubList216());
    AutoPtr<ICollection> from = static_cast<ICollection*>(new StubCollection216());
    ASSERT_TRUE(nullptr != from.Get());
    Boolean changed = false;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            list->AddAll((Integer)0, from.Get(), &changed));
}

//---- B220: "(this Map)" is an identity, not an answer from equals -----------
//
// java's AbstractMap.toString and Hashtable.toString ask key == this and
// value == this: only the map itself is written as "(this Map)". Four places
// here asked IInterface::Equals/Object::Equals instead, so a key whose
// equals answers true to everything is written as "(this Map)" (and a
// refusal from equals is swallowed). The JVM answers {KEY=V} for such a key,
// and {(this Map)=V} / {K=(this Map)} when the map holds itself.

namespace {

class AlwaysEqualKey220
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = true;
        return NOERROR;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        hash = 1;
        return NOERROR;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        str = "KEY";
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_2(AlwaysEqualKey220, como::util::AbstractList, IList,
        IIterable);

static String TextOf220(
    /* [in] */ IInterface* object)
{
    AutoPtr<IObject> asObject = IObject::Probe(object);
    String text;
    if (nullptr != asObject.Get()) {
        asObject->ToString(text);
    }
    return text;
}

}  // namespace

TEST(CollectionTest, WhatToStringSaysOfAKeyThatEqualsEverything)
{
    AutoPtr<IInterface> key = static_cast<IInterface*>(
            static_cast<IList*>(new AlwaysEqualKey220()));
    AutoPtr<IInterface> value = CoreUtils::Box(7);

    AutoPtr<IMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&map));
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(key.Get(), value.Get(), &gone));
    String hashText = TextOf220(map.Get());
    EXPECT_EQ(nullptr, strstr(hashText.string(), "(this Map)"))
            << "HashMap: " << hashText.string();

    AutoPtr<IMap> table;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IMap, (IInterface**)&table));
    ASSERT_EQ(NOERROR, table->Put(key.Get(), value.Get(), &gone));
    String tableText = TextOf220(table.Get());
    EXPECT_EQ(nullptr, strstr(tableText.string(), "(this Map)"))
            << "Hashtable: " << tableText.string();
}

TEST(CollectionTest, WhatToStringSaysOfTheMapItself)
{
    AutoPtr<IInterface> value = CoreUtils::Box(7);

    AutoPtr<IMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&map));
    AutoPtr<IInterface> selfMap = static_cast<IInterface*>(static_cast<IMap*>(map.Get()));
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(selfMap.Get(), value.Get(), &gone));
    String hashText = TextOf220(map.Get());
    EXPECT_NE(nullptr, strstr(hashText.string(), "(this Map)"))
            << "HashMap: " << hashText.string();

    AutoPtr<IMap> table;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IMap, (IInterface**)&table));
    AutoPtr<IInterface> selfTable = static_cast<IInterface*>(static_cast<IMap*>(table.Get()));
    ASSERT_EQ(NOERROR, table->Put(selfTable.Get(), value.Get(), &gone));
    String tableText = TextOf220(table.Get());
    EXPECT_NE(nullptr, strstr(tableText.string(), "(this Map)"))
            << "Hashtable: " << tableText.string();
}

TEST(CollectionTest, WhatToStringSaysOfAValueThatEqualsEverything)
{
    AutoPtr<IInterface> key = CoreUtils::Box(7);
    AutoPtr<IInterface> value = static_cast<IInterface*>(
            static_cast<IList*>(new AlwaysEqualKey220()));

    AutoPtr<IMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&map));
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(key.Get(), value.Get(), &gone));
    String hashText = TextOf220(map.Get());
    EXPECT_EQ(nullptr, strstr(hashText.string(), "(this Map)"))
            << "HashMap: " << hashText.string();

    AutoPtr<IMap> table;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IMap, (IInterface**)&table));
    ASSERT_EQ(NOERROR, table->Put(key.Get(), value.Get(), &gone));
    String tableText = TextOf220(table.Get());
    EXPECT_EQ(nullptr, strstr(tableText.string(), "(this Map)"))
            << "Hashtable: " << tableText.string();
}

//---- B223: a map's ToString must let a key's or a value's refusal out -------
//
// java's Hashtable.toString() asks key.toString() / value.toString() through
// the builder; a refusal there is thrown out of toString. This one asked the
// static Object::ToString helper (which answers with a String and cannot
// carry a refusal) and then called sb->Append as a bare statement, so both
// layers were swallowed. B215 and B220 repaired the walk and the identity
// test; these two cases ask for the text itself.

namespace {

class RefusingToString223
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_2(RefusingToString223, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(CollectionTest, WhatAKeyRefusesToSayComesOutOfHashtableToString)
{
    AutoPtr<IMap> table;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IMap, (IInterface**)&table));
    AutoPtr<IInterface> key = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingToString223()));
    AutoPtr<IInterface> value = CoreUtils::Box(7);
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, table->Put(key.Get(), value.Get(), &gone));
    String text;
    AutoPtr<IObject> asObject = IObject::Probe(table.Get());
    ASSERT_NE(nullptr, asObject.Get());
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            asObject->ToString(text));
}

TEST(CollectionTest, WhatAValueRefusesToSayComesOutOfHashtableToString)
{
    AutoPtr<IMap> table;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IMap, (IInterface**)&table));
    AutoPtr<IInterface> key = CoreUtils::Box(7);
    AutoPtr<IInterface> value = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingToString223()));
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, table->Put(key.Get(), value.Get(), &gone));
    String text;
    AutoPtr<IObject> asObject = IObject::Probe(table.Get());
    ASSERT_NE(nullptr, asObject.Get());
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            asObject->ToString(text));
}

//---- B229: SimpleEntry / SimpleImmutableEntry must let refusals out ---------
//
// java's SimpleEntry asks key.hashCode() ^ value.hashCode(), key.toString()
// and value.toString(), and equals() short-circuits through
// key.equals(e.getKey()); a refusal from any of them is thrown out. The
// static Object::GetHashCode/Object::ToString/Object::Equals helpers here
// answer with a Long, a String and a Boolean, none of which can carry a
// refusal; the two Equals overrides also walked e->GetKey/e->GetValue as
// bare statements. One refusing stub covers all of them.

namespace {

class RefusingHashText229
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_2(RefusingHashText229, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(CollectionTest, WhatAnEntryRefusesComesOutOfSimpleEntryHashAndText)
{
    AutoPtr<IInterface> key = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingHashText229()));
    AutoPtr<IInterface> value = CoreUtils::Box(7);
    AutoPtr<como::util::AbstractMap::SimpleEntry> entry = new como::util::AbstractMap::SimpleEntry();
    ASSERT_NE(nullptr, entry.Get());
    ASSERT_EQ(NOERROR, entry->Constructor(key.Get(), value.Get()));

    Long hash = 0;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            entry->GetHashCode(hash));
    String text;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            entry->ToString(text));
}

TEST(CollectionTest, WhatAnEntryRefusesComesOutOfSimpleImmutableEntry)
{
    AutoPtr<IInterface> key = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingHashText229()));
    AutoPtr<IInterface> value = CoreUtils::Box(7);
    AutoPtr<como::util::AbstractMap::SimpleImmutableEntry> entry =
            new como::util::AbstractMap::SimpleImmutableEntry();
    ASSERT_NE(nullptr, entry.Get());
    ASSERT_EQ(NOERROR, entry->Constructor(key.Get(), value.Get()));

    Long hash = 0;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            entry->GetHashCode(hash));
    String text;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            entry->ToString(text));

    // The other entry holds an ordinary key and value: the refusal comes
    // from this one's own key, the one java asks first.
    AutoPtr<como::util::AbstractMap::SimpleImmutableEntry> other =
            new como::util::AbstractMap::SimpleImmutableEntry();
    ASSERT_NE(nullptr, other.Get());
    ASSERT_EQ(NOERROR, other->Constructor(CoreUtils::Box(1), CoreUtils::Box(2)));
    Boolean same = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            entry->Equals(static_cast<IInterface*>(
                    static_cast<como::util::IMapEntry*>(other.Get())), same));
}

//---- B230: a HashMap entry must let its value's refusal out -----------------
//
// java's HashMap.Entry asks value.hashCode() and value.toString(); a
// refusal there is thrown out of the entry. HashMap::Node asked the static
// Object::GetHashCode/Object::ToString helpers and walked e->GetKey/
// e->GetValue as bare statements, so all three were swallowed.

namespace {

class RefusingHashText230
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_2(RefusingHashText230, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(CollectionTest, WhatAValueRefusesComesOutOfHashMapEntry)
{
    AutoPtr<IMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&map));
    AutoPtr<IInterface> key = CoreUtils::Box(1);
    AutoPtr<IInterface> value = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingHashText230()));
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(key.Get(), value.Get(), &gone));

    AutoPtr<ISet> entrySet;
    ASSERT_EQ(NOERROR, map->GetEntrySet(entrySet));
    AutoPtr<IIterator> entries;
    ASSERT_EQ(NOERROR, entrySet->GetIterator(entries));
    Boolean has = false;
    ASSERT_EQ(NOERROR, entries->HasNext(has));
    ASSERT_TRUE(has);
    AutoPtr<IInterface> entry;
    ASSERT_EQ(NOERROR, entries->Next(entry));
    AutoPtr<IObject> asObject = IObject::Probe(entry);
    ASSERT_NE(nullptr, asObject.Get());

    Long hash = 0;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            asObject->GetHashCode(hash));
    String text;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            asObject->ToString(text));
}

//---- B231: put/get/remove must let a key's hashCode refusal out -------------
//
// java's HashMap.hash(Object key) asks key.hashCode(); a refusal there is
// thrown out of put/get/remove/containsKey. HashMap::Hash answered with a
// plain Integer by way of the static Object::GetHashCode helper, which
// cannot carry a refusal, so a refusing key was silently placed in a wrong
// bucket (or looked up in one).

namespace {

class RefusingHashCode231
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        str = "KEY";
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = (obj == static_cast<IInterface*>(
                static_cast<IList*>(this)));
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_2(RefusingHashCode231, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(CollectionTest, WhatAKeyRefusesToBeHashedComesOutOfHashMapPut)
{
    AutoPtr<IMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&map));
    AutoPtr<IInterface> key = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingHashCode231()));
    AutoPtr<IInterface> value = CoreUtils::Box(7);
    AutoPtr<IInterface> gone;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            map->Put(key.Get(), value.Get(), &gone));
    Integer size = -1;
    ASSERT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size) << "nothing may be stored by a refused key";
}

//---- B232: LinkedHashMap's own equals answers must travel -------------------
//
// containsValue asks the stored value's equals (android: value.equals(v)),
// and the linked entry set's contains asks the node's equals; both went
// through the static Object::Equals helper, which answers with a Boolean
// and cannot carry a refusal, so a refusing element was swallowed into a
// plain "not there".

namespace {

class RefusingEquals232
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        hash = 42;
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ToString(
        /* [out] */ String& str) override
    {
        str = "R";
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_2(RefusingEquals232, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(CollectionTest, WhatAValueRefusesComesOutOfLinkedContainsValue)
{
    AutoPtr<IMap> map;
    ASSERT_EQ(NOERROR, CLinkedHashMap::New(IID_IMap, (IInterface**)&map));
    AutoPtr<IInterface> key = CoreUtils::Box(1);
    AutoPtr<IInterface> value = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingEquals232()));
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(key.Get(), value.Get(), &gone));
    // A second instance: ElementEquals short-circuits on the very same
    // pointer, so the refusal must be asked of another one.
    AutoPtr<IInterface> asked = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingEquals232()));
    Boolean there = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            map->ContainsValue(asked.Get(), there));
}

TEST(CollectionTest, WhatAKeyRefusesComesOutOfLinkedEntrySetContains)
{
    AutoPtr<IMap> map;
    ASSERT_EQ(NOERROR, CLinkedHashMap::New(IID_IMap, (IInterface**)&map));
    AutoPtr<IInterface> key = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingEquals232()));
    AutoPtr<IInterface> value = CoreUtils::Box(7);
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(key.Get(), value.Get(), &gone));

    AutoPtr<ISet> entrySet;
    ASSERT_EQ(NOERROR, map->GetEntrySet(entrySet));
    AutoPtr<IInterface> pairKey = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingEquals232()));
    AutoPtr<IMapEntry> pair;
    CSimpleEntry::New(pairKey.Get(), value.Get(), IID_IMapEntry,
            (IInterface**)&pair);
    Boolean there = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            entrySet->Contains(pair.Get(), there));
}

TEST(CollectionTest, WhatAKeyRefusesToBeHashedComesOutOfHashtablePut)
{
    AutoPtr<IMap> table;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IMap, (IInterface**)&table));
    AutoPtr<IInterface> key = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingHashCode231()));
    AutoPtr<IInterface> value = CoreUtils::Box(7);
    AutoPtr<IInterface> gone;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            table->Put(key.Get(), value.Get(), &gone));
    Integer size = -1;
    ASSERT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size) << "nothing may be stored by a refused key";
}

TEST(CollectionTest, WhatAKeyRefusesToBeHashedComesOutOfConcurrentHashMapPut)
{
    AutoPtr<IMap> map;
    ASSERT_EQ(NOERROR, CConcurrentHashMap::New(IID_IMap, (IInterface**)&map));
    AutoPtr<IInterface> key = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingHashCode231()));
    AutoPtr<IInterface> value = CoreUtils::Box(7);
    AutoPtr<IInterface> gone;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            map->Put(key.Get(), value.Get(), &gone));
    Integer size = -1;
    ASSERT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size) << "nothing may be stored by a refused key";
}

TEST(CollectionTest, WhatAValueRefusesComesOutOfConcurrentHashMapEntry)
{
    AutoPtr<IMap> map;
    ASSERT_EQ(NOERROR, CConcurrentHashMap::New(IID_IMap, (IInterface**)&map));
    AutoPtr<IInterface> key = CoreUtils::Box(1);
    AutoPtr<IInterface> value = static_cast<IInterface*>(
            static_cast<IList*>(new RefusingHashText230()));
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(key.Get(), value.Get(), &gone));

    AutoPtr<ISet> entrySet;
    ASSERT_EQ(NOERROR, map->GetEntrySet(entrySet));
    AutoPtr<IIterator> entries;
    ASSERT_EQ(NOERROR, entrySet->GetIterator(entries));
    Boolean has = false;
    ASSERT_EQ(NOERROR, entries->HasNext(has));
    ASSERT_TRUE(has);
    AutoPtr<IInterface> entry;
    ASSERT_EQ(NOERROR, entries->Next(entry));
    AutoPtr<IObject> asObject = IObject::Probe(entry);
    ASSERT_NE(nullptr, asObject.Get());

    Long hash = 0;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            asObject->GetHashCode(hash));
}
using como::core::SyncObject;
using como::util::IID_IMap;

/**
 * A map that refuses the questions equality has to ask it: how many pairs
 * it holds, and what stands at a key. The pairs themselves are never given.
 */
class RefusingMap244
    : public SyncObject
    , public IMap
{
public:
    COMO_INTERFACE_DECL();

    ECode Clear() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode ContainsKey(
        /* [in] */ IInterface* key,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ContainsValue(
        /* [in] */ IInterface* value,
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

    ECode Get(
        /* [in] */ IInterface* key,
        /* [out] */ AutoPtr<IInterface>& value) override
    {
        value = nullptr;
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode GetEntrySet(
        /* [out] */ AutoPtr<ISet>& entries) override
    {
        entries = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        hash = 0;
        return NOERROR;
    }

    ECode GetKeySet(
        /* [out] */ AutoPtr<ISet>& keys) override
    {
        keys = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode GetValues(
        /* [out] */ AutoPtr<ICollection>& values) override
    {
        values = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode IsEmpty(
        /* [out] */ Boolean& result) override
    {
        result = false;
        return NOERROR;
    }

    ECode Put(
        /* [in] */ IInterface* key,
        /* [in] */ IInterface* value,
        /* [out] */ IInterface** prevValue = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode PutAll(
        /* [in] */ IMap* m) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode PutIfAbsent(
        /* [in] */ IInterface* key,
        /* [in] */ IInterface* value,
        /* [out] */ IInterface** prevValue = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Remove(
        /* [in] */ IInterface* key,
        /* [out] */ IInterface** prevValue = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(RefusingMap244, SyncObject, IMap);

/**
 * B244: java's AbstractMap.equals asks the map it is given how many pairs
 * it holds, and a map that refuses has its refusal come out of the equals.
 * What it must never answer is "not the same" - or worse, "the same" - out
 * of a number nobody wrote.
 */
TEST(CollectionsTest, WhatARefusingMapComesOutOfEquals)
{
    AutoPtr<IMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&map));
    ASSERT_EQ(NOERROR, map->Put(CoreUtils::Box(1), CoreUtils::Box(10)));
    ASSERT_EQ(NOERROR, map->Put(CoreUtils::Box(2), CoreUtils::Box(20)));
    ASSERT_EQ(NOERROR, map->Put(CoreUtils::Box(3), CoreUtils::Box(30)));

    AutoPtr<RefusingMap244> refusing = new RefusingMap244();

    Boolean same = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              map->Equals((IInterface*)(IMap*)refusing.Get(), same))
            << "the other map refuses and the equals says so";
}

/**
 * A walk that refuses to hand out the elements it stands at, and counts how
 * often it is asked to set one in.
 */
class RefusingWalk253
    : public SyncObject
    , public IListIterator
{
public:
    COMO_INTERFACE_DECL();

    ECode HasNext(
        /* [out] */ Boolean& result) override
    {
        result = true;
        return NOERROR;
    }

    ECode Next(
        /* [out] */ AutoPtr<IInterface>& object) override
    {
        object = nullptr;
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode HasPrevious(
        /* [out] */ Boolean& result) override
    {
        result = true;
        return NOERROR;
    }

    ECode Previous(
        /* [out] */ AutoPtr<IInterface>& object) override
    {
        object = nullptr;
        fprintf(stderr, "DIAG walk Previous ec=%d\n",
                (int)como::util::E_CONCURRENT_MODIFICATION_EXCEPTION);
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode GetNextIndex(
        /* [out] */ Integer& index) override
    {
        index = 0;
        return NOERROR;
    }

    ECode GetPreviousIndex(
        /* [out] */ Integer& index) override
    {
        index = 0;
        return NOERROR;
    }

    ECode Set(
        /* [in] */ IInterface* obj) override
    {
        mSets++;
        return NOERROR;
    }

    ECode Add(
        /* [in] */ IInterface* obj) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Remove() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    Integer mSets = 0;
};

COMO_INTERFACE_IMPL_1(RefusingWalk253, SyncObject, IListIterator);

/**
 * A list that answers for its places the way a list does, and hands over
 * walks that refuse.
 */
class AListWhoseWalksRefuse253
    : public SyncObject
    , public IList
{
public:
    COMO_INTERFACE_DECL();

    ECode Add(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* result = nullptr) override
    {
        return mInner->Add(obj, result);
    }

    ECode Add(
        /* [in] */ Integer index,
        /* [in] */ IInterface* obj) override
    {
        return mInner->Add(index, obj);
    }

    ECode AddAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* result = nullptr) override
    {
        return mInner->AddAll(c, result);
    }

    ECode AddAll(
        /* [in] */ Integer index,
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* result = nullptr) override
    {
        return mInner->AddAll(index, c, result);
    }

    ECode Clear() override
    {
        return mInner->Clear();
    }

    ECode Contains(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        return mInner->Contains(obj, result);
    }

    ECode ContainsAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean& result) override
    {
        return mInner->ContainsAll(c, result);
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return NOERROR;
    }

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& obj) override
    {
        return mInner->Get(index, obj);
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
        return mInner->GetIterator(it);
    }

    ECode GetListIterator(
        /* [out] */ AutoPtr<IListIterator>& it) override
    {
        fprintf(stderr, "DIAG stub GetListIterator() handed out\n");
        it = mWalk;
        return NOERROR;
    }

    ECode GetListIterator(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IListIterator>& it) override
    {
        fprintf(stderr, "DIAG stub GetListIterator(%d) handed out\n", (int)index);
        it = mWalk;
        return NOERROR;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        return mInner->GetSize(size);
    }

    ECode IndexOf(
        /* [in] */ IInterface* obj,
        /* [out] */ Integer& index) override
    {
        return mInner->IndexOf(obj, index);
    }

    ECode IsEmpty(
        /* [out] */ Boolean& empty) override
    {
        return mInner->IsEmpty(empty);
    }

    ECode LastIndexOf(
        /* [in] */ IInterface* obj,
        /* [out] */ Integer& index) override
    {
        return mInner->LastIndexOf(obj, index);
    }

    ECode Remove(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean* result = nullptr) override
    {
        return mInner->Remove(obj, result);
    }

    ECode Remove(
        /* [in] */ Integer index,
        /* [out] */ IInterface** obj = nullptr) override
    {
        return mInner->Remove(index, obj);
    }

    ECode RemoveAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* result = nullptr) override
    {
        return mInner->RemoveAll(c, result);
    }

    ECode RetainAll(
        /* [in] */ ICollection* c,
        /* [out] */ Boolean* result = nullptr) override
    {
        return mInner->RetainAll(c, result);
    }

    ECode Set(
        /* [in] */ Integer index,
        /* [in] */ IInterface* obj,
        /* [out] */ IInterface** prevObj = nullptr) override
    {
        return mInner->Set(index, obj, prevObj);
    }

    ECode ToArray(
        /* [out, callee] */ Array<IInterface*>** objs) override
    {
        return mInner->ToArray(objs);
    }

    ECode ToArray(
        /* [in] */ const InterfaceID& iid,
        /* [out, callee] */ Array<IInterface*>** objs) override
    {
        return mInner->ToArray(iid, objs);
    }

    ECode SubList(
        /* [in] */ Integer fromIndex,
        /* [in] */ Integer toIndex,
        /* [out] */ AutoPtr<IList>& subList) override
    {
        return mInner->SubList(fromIndex, toIndex, subList);
    }

    AutoPtr<como::util::IArrayList> mInner;
    AutoPtr<RefusingWalk253> mWalk = new RefusingWalk253();
};

COMO_INTERFACE_IMPL_1(AListWhoseWalksRefuse253, SyncObject, IList);

/**
 * B253: java's Collections.reverse walks the two iterators of the list it
 * is given, and what one of them refuses comes out of the reverse before
 * any place is set. This one is void, so it cannot say so - but what it
 * must never do is go on setting places from values nobody answered for.
 */
TEST(CollectionsTest, AReverseWhoseWalkRefusesSetsNoPlace)
{
    AutoPtr<AListWhoseWalksRefuse253> list = new AListWhoseWalksRefuse253();
    IInterface* inner = nullptr;
    ASSERT_EQ(NOERROR, CArrayList::New(como::util::IID_IArrayList, &inner));
    list->mInner = como::util::IArrayList::Probe(inner);
    ASSERT_NE(nullptr, list->mInner.Get());
    // Nineteen places: the reverse of a list of no more than
    // REVERSE_THRESHOLD places walks by the places themselves, and only a
    // longer one is walked with the two iterators - this is the shape where
    // what the walks refuse can come up at all.
    for (Integer i = 1; i <= 19; i++) {
        ASSERT_EQ(NOERROR, list->Add(CoreUtils::Box(i)));
    }

    Collections::Reverse(list);

    String text;
    ASSERT_EQ(NOERROR, IObject::Probe(list->mInner.Get())->ToString(text));
    EXPECT_STREQ("[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19]",
                 text.string())
            << "no place is set from a value nobody answered for";

    Integer sets = list->mWalk->mSets;
    EXPECT_EQ(0, sets) << "and no place was ever asked to be set";
}

/**
 * An element that refuses to be compared with another.
 */
class RefusingEqualsElement254
    : public SyncObject
{
public:
    COMO_INTERFACE_DECL();

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(RefusingEqualsElement254, SyncObject, IObject);

/**
 * B254: java's Collections.replaceAll asks the old value what stands in its
 * place element by element, and Collections.indexOfSubList walks the two
 * lists asking element by element - and what an element refuses comes out
 * of the call. What this one answered was "not there" while the answers
 * were being dropped on the floor.
 */
TEST(CollectionsTest, WhatARefusingElementComesOutOfReplaceAllAndIndexOfSubList)
{
    AutoPtr<IList> list;
    ASSERT_EQ(NOERROR, CArrayList::New(como::util::IID_IList,
            (IInterface**)&list));
    AutoPtr<IInterface> refusingOne =
            (IInterface*)(IObject*)new RefusingEqualsElement254();
    AutoPtr<IInterface> refusingTwo =
            (IInterface*)(IObject*)new RefusingEqualsElement254();
    ASSERT_EQ(NOERROR, list->Add((IInterface*)(IObject*)refusingOne.Get()));
    ASSERT_EQ(NOERROR, list->Add(CoreUtils::Box(1)));

    AutoPtr<IInterface> replacement = CoreUtils::Box(9);
    Boolean changed = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              Collections::ReplaceAll(list,
                      (IInterface*)(IObject*)refusingTwo.Get(), replacement,
                      changed))
            << "the element refuses and the replaceAll says so";
    EXPECT_FALSE(changed) << "and nothing was counted as replaced";

    AutoPtr<IList> source;
    ASSERT_EQ(NOERROR, CArrayList::New(como::util::IID_IList,
            (IInterface**)&source));
    AutoPtr<IInterface> refusingThree =
            (IInterface*)(IObject*)new RefusingEqualsElement254();
    AutoPtr<IInterface> refusingFour =
            (IInterface*)(IObject*)new RefusingEqualsElement254();
    ASSERT_EQ(NOERROR, source->Add((IInterface*)(IObject*)refusingThree.Get()));
    ASSERT_EQ(NOERROR, source->Add((IInterface*)(IObject*)refusingFour.Get()));
    ASSERT_EQ(NOERROR, source->Add(CoreUtils::Box(1)));

    AutoPtr<IList> target;
    ASSERT_EQ(NOERROR, CArrayList::New(como::util::IID_IList,
            (IInterface**)&target));
    ASSERT_EQ(NOERROR, target->Add((IInterface*)(IObject*)refusingOne.Get()));
    ASSERT_EQ(NOERROR, target->Add((IInterface*)(IObject*)refusingTwo.Get()));

    Integer index = -7;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              Collections::IndexOfSubList(source, target, index))
            << "the element refuses and the lookup says so";
    EXPECT_EQ(-7, index) << "and no place was handed out either";
}

//-------------------------------------------------------------------------
// What java answers for the small ones: rotations, looking a place up, and
// the collections that are made of one thing or of nothing. Every expectation
// below was read off java 17 on this machine (see the batch notes).
//-------------------------------------------------------------------------

TEST(CollectionsTest, WhatJavaAnswersOfTheSmallOnes)
{
    // rotate: a distance wider than the list goes round it, a negative one
    // goes the other way, and the widest of each is folded the same way.
    struct { Integer distance;  const char* expected; } ROTATIONS[] = {
        { 0,          "1,2,3,4" },
        { 1,          "4,1,2,3" },
        { 3,          "2,3,4,1" },
        { 4,          "1,2,3,4" },
        { 5,          "4,1,2,3" },
        { -1,         "2,3,4,1" },
        { -5,         "2,3,4,1" },
        { IInteger::MIN_VALUE, "1,2,3,4" },
        { IInteger::MAX_VALUE, "2,3,4,1" },
    };
    for (size_t i = 0;  i < sizeof(ROTATIONS) / sizeof(ROTATIONS[0]);  i++) {
        AutoPtr<IList> list = NumberedList({ 1, 2, 3, 4 });
        EXPECT_EQ(NOERROR, Collections::Rotate(list, ROTATIONS[i].distance))
                << "distance " << (long long)ROTATIONS[i].distance;
        std::vector<Integer> got = NumbersIn(list);
        String said = String("");
        for (size_t k = 0;  k < got.size();  k++) {
            said = said + (k ? String(",") : String(""))
                        + String::Format("%d", got[k]);
        }
        EXPECT_STREQ(ROTATIONS[i].expected, said.string())
                << "distance " << (long long)ROTATIONS[i].distance;
    }

    // binarySearch answers -(insertion point) - 1 where the key is not there.
    struct { Integer key;  Integer expected; } SEARCHES[] = {
        { 0, -1 }, { 1, 0 }, { 2, -2 }, { 3, 1 }, { 5, 2 }, { 9, -4 },
    };
    for (size_t i = 0;  i < sizeof(SEARCHES) / sizeof(SEARCHES[0]);  i++) {
        AutoPtr<IList> sorted = NumberedList({ 1, 3, 5 });
        Integer where = -99;
        EXPECT_EQ(NOERROR, Collections::BinarySearch(
                sorted, CoreUtils::Box(SEARCHES[i].key), nullptr, where));
        EXPECT_EQ(SEARCHES[i].expected, where) << "key " << (long long)SEARCHES[i].key;
    }

    // A window of a list, and the sub list that is not one.
    {
        AutoPtr<IList> source = NewList();
        source->Add(BoxStr(String("a")));
        source->Add(BoxStr(String("b")));
        source->Add(BoxStr(String("c")));
        source->Add(BoxStr(String("a")));
        source->Add(BoxStr(String("b")));

        AutoPtr<IList> target = NewList();
        target->Add(BoxStr(String("a")));
        target->Add(BoxStr(String("b")));

        Integer where = -99;
        EXPECT_EQ(NOERROR, Collections::IndexOfSubList(source, target, where));
        EXPECT_EQ(0, where);
        EXPECT_EQ(NOERROR, Collections::LastIndexOfSubList(source, target, where));
        EXPECT_EQ(3, where) << "java answers the last place it stands at";

        // A target of nothing stands at the beginning, and the last place it
        // stands at is the end of the source - not one before it.
        AutoPtr<IList> nothing = NewList();
        EXPECT_EQ(NOERROR, Collections::IndexOfSubList(source, nothing, where));
        EXPECT_EQ(0, where);
        EXPECT_EQ(NOERROR, Collections::LastIndexOfSubList(source, nothing, where));
        EXPECT_EQ(5, where) << "java answers the size of the source";

        // A target that does not fit at all is nowhere.
        AutoPtr<IList> tooLong = NewList();
        tooLong->Add(BoxStr(String("a")));
        tooLong->Add(BoxStr(String("b")));
        tooLong->Add(BoxStr(String("c")));
        tooLong->Add(BoxStr(String("d")));
        EXPECT_EQ(NOERROR, Collections::IndexOfSubList(source, tooLong, where));
        EXPECT_EQ(-1, where);
    }

    // What is counted, what is shared, and what is put in.
    {
        AutoPtr<IList> withNothing = NumberedList({ 1 });
        withNothing->Add(nullptr);
        withNothing->Add(nullptr);
        Integer count = -1;
        EXPECT_EQ(NOERROR, Collections::Frequency(ICollection::Probe(withNothing.Get()), nullptr, count));
        EXPECT_EQ(2, count) << "nothing is counted as equal to itself";

        Boolean answer = true;
        AutoPtr<IList> one = NumberedList({ 1 });
        AutoPtr<IList> nothing = NewList();
        EXPECT_EQ(NOERROR, Collections::Disjoint(ICollection::Probe(one.Get()), ICollection::Probe(nothing.Get()), answer));
        EXPECT_TRUE(answer) << "an empty collection shares nothing with anything";

        AutoPtr<IList> same = NumberedList({ 1 });
        EXPECT_EQ(NOERROR, Collections::Disjoint(ICollection::Probe(one.Get()), ICollection::Probe(same.Get()), answer));
        EXPECT_FALSE(answer);

        // addAll of nothing changes nothing.
        AutoPtr<IList> into = NumberedList({ 1 });
        Array<IInterface*> none;
        Boolean changed = true;
        EXPECT_EQ(NOERROR, Collections::AddAll(ICollection::Probe(into.Get()), none, &changed));
        EXPECT_FALSE(changed);
    }

    // What is made of nothing, and of one thing.
    {
        AutoPtr<IInterface> least;
        EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION,
                  Collections::Min(ICollection::Probe(NewList().Get()), nullptr, least))
                << "java answers NoSuchElementException";
        EXPECT_TRUE(least == nullptr);

        AutoPtr<IList> none;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, Collections::CreateNCopies(-1, nullptr, none));
        EXPECT_EQ(NOERROR, Collections::CreateNCopies(0, nullptr, none));
        ASSERT_TRUE(none != nullptr);
        Integer size = -1;
        EXPECT_EQ(NOERROR, none->GetSize(size));
        EXPECT_EQ(0, size);

        AutoPtr<IList> one;
        ASSERT_EQ(NOERROR, Collections::CreateSingletonList(BoxStr(String("s")), one));
        ASSERT_TRUE(one != nullptr);
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, one->Add(BoxStr(String("t"))));
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, one->Set(0, BoxStr(String("t")), nullptr));
        Boolean same = false;
        AutoPtr<IList> asList = NewList();
        asList->Add(BoxStr(String("s")));
        EXPECT_EQ(NOERROR, one->Equals(asList.Get(), same));
        EXPECT_TRUE(same) << "java's singletonList equals a list of the same one thing";
    }

    // A destination with no room is refused and keeps what it had.
    {
        AutoPtr<IList> destination = NumberedList({ 9, 9 });
        AutoPtr<IList> source = NumberedList({ 1, 2, 3 });
        EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                  Collections::Copy(destination, source));
        std::vector<Integer> kept = NumbersIn(destination);
        ASSERT_EQ((size_t)2, kept.size());
        EXPECT_EQ(9, kept[0]) << "nothing was written into a destination that has no room";
        EXPECT_EQ(9, kept[1]);
    }

    // The places of a list: the same place twice is nothing, a place that is
    // not one is refused.
    {
        AutoPtr<IList> list = NumberedList({ 1, 2 });
        EXPECT_EQ(NOERROR, Collections::Swap(list, 0, 0));
        EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, Collections::Swap(list, -1, 0));
        EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, Collections::Swap(list, 0, 2));

        AutoPtr<IList> empty = NewList();
        Collections::Reverse(empty);
        Integer size = -1;
        EXPECT_EQ(NOERROR, empty->GetSize(size));
        EXPECT_EQ(0, size);

        AutoPtr<IList> filled = NumberedList({ 1, 2 });
        EXPECT_EQ(NOERROR, Collections::Fill(filled, CoreUtils::Box((Integer)7)));
        std::vector<Integer> all = NumbersIn(filled);
        ASSERT_EQ((size_t)2, all.size());
        EXPECT_EQ(7, all[0]);
        EXPECT_EQ(7, all[1]);
    }
}

//-------------------------------------------------------------------------
// The views and the queues made of other containers: what java answers was
// read off java 17 on this machine, the same way as the batch above.
//-------------------------------------------------------------------------

TEST(CollectionsTest, WhatJavaAnswersOfTheViewsAndTheLastInFirstOutQueue)
{
    // shuffle: every place from the last down is swapped with one up to it,
    // the random object saying which - so the same seed goes the same way.
    {
        AutoPtr<IList> list = NumberedList({ 1, 2, 3, 4, 5, 6 });
        AutoPtr<IRandom> rnd;
        ASSERT_EQ(NOERROR, CRandom::New(42, IID_IRandom, (IInterface**)&rnd));
        ASSERT_EQ(NOERROR, Collections::Shuffle(list, rnd));
        std::vector<Integer> got = NumbersIn(list);
        Integer expected[] = { 2, 1, 5, 6, 4, 3 };
        ASSERT_EQ((size_t)6, got.size());
        for (size_t i = 0;  i < 6;  i++) {
            EXPECT_EQ(expected[i], got[i]) << "java with seed 42 gives 2 1 5 6 4 3";
        }

        AutoPtr<IList> three = NumberedList({ 1, 2, 3 });
        AutoPtr<IRandom> zero;
        ASSERT_EQ(NOERROR, CRandom::New(0, IID_IRandom, (IInterface**)&zero));
        ASSERT_EQ(NOERROR, Collections::Shuffle(three, zero));
        std::vector<Integer> gotThree = NumbersIn(three);
        Integer expectedThree[] = { 3, 2, 1 };
        ASSERT_EQ((size_t)3, gotThree.size());
        for (size_t i = 0;  i < 3;  i++) {
            EXPECT_EQ(expectedThree[i], gotThree[i]) << "java with seed 0 gives 3 2 1";
        }
    }

    // asLifoQueue: adding puts at the front, and taking takes from the front,
    // which is what makes a deque of one end a stack.
    {
        AutoPtr<IDeque> deque;
        ASSERT_EQ(NOERROR, CArrayDeque::New(IID_IDeque, (IInterface**)&deque));
        AutoPtr<IQueue> lifo = Collections::CreateAsLifoQueue(deque.Get());
        ASSERT_TRUE(lifo != nullptr);

        Boolean changed = false;
        EXPECT_EQ(NOERROR, lifo->Add(CoreUtils::Box((Integer)1), &changed));
        EXPECT_TRUE(changed);
        EXPECT_EQ(NOERROR, lifo->Add(CoreUtils::Box((Integer)2), &changed));
        EXPECT_TRUE(changed);

        AutoPtr<IInterface> peeked;
        EXPECT_EQ(NOERROR, lifo->Peek(peeked));
        Integer value = -1;
        ASSERT_TRUE(peeked != nullptr);
        EXPECT_EQ(NOERROR, IInteger::Probe(peeked)->GetValue(value));
        EXPECT_EQ(2, value) << "the last one added is the one at the front";

        AutoPtr<IInterface> taken;
        EXPECT_EQ(NOERROR, lifo->Poll(taken));
        ASSERT_TRUE(taken != nullptr);
        EXPECT_EQ(NOERROR, IInteger::Probe(taken)->GetValue(value));
        EXPECT_EQ(2, value);

        EXPECT_EQ(NOERROR, lifo->Offer(CoreUtils::Box((Integer)3), &changed));
        EXPECT_EQ(NOERROR, lifo->Remove(&taken));
        ASSERT_TRUE(taken != nullptr);
        EXPECT_EQ(NOERROR, IInteger::Probe(taken)->GetValue(value));
        EXPECT_EQ(3, value) << "the queue hands out what was the front";

        // The first one added is still there underneath, and it comes out
        // last: that is the whole of the last in, first out.
        AutoPtr<IInterface> nothing;
        EXPECT_EQ(NOERROR, lifo->Poll(nothing));
        ASSERT_TRUE(nothing != nullptr) << "the one added first is still in it";
        EXPECT_EQ(NOERROR, IInteger::Probe(nothing)->GetValue(value));
        EXPECT_EQ(1, value);

        // Empty now: peek and poll answer nothing, remove and element refuse.
        nothing = nullptr;
        EXPECT_EQ(NOERROR, lifo->Poll(nothing));
        EXPECT_TRUE(nothing == nullptr);
        EXPECT_EQ(NOERROR, lifo->Peek(nothing));
        EXPECT_TRUE(nothing == nullptr);
        EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, lifo->Remove(&nothing));
        EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, lifo->Element(nothing));
    }

    // A set made of a map's keys: the map has to be empty to start with, and
    // what goes into the set goes into the map.
    {
        AutoPtr<IMap> used;
        ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&used));
        used->Put(BoxStr(String("k")), CoreUtils::Box((Integer)1), nullptr);
        AutoPtr<ISet> refused = Collections::CreateSetFromMap(used.Get());
        EXPECT_TRUE(refused == nullptr) << "java answers IllegalArgumentException";

        AutoPtr<IMap> fresh;
        ASSERT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&fresh));
        AutoPtr<ISet> made = Collections::CreateSetFromMap(fresh.Get());
        ASSERT_TRUE(made != nullptr);
        Boolean added = false;
        EXPECT_EQ(NOERROR, made->Add(BoxStr(String("x")), &added));
        EXPECT_TRUE(added);
        Integer size = -1;
        EXPECT_EQ(NOERROR, fresh->GetSize(size));
        EXPECT_EQ(1, size) << "what went into the set went into the map as a key";
    }

    // A list that cannot be changed still answers as the list it wraps.
    {
        AutoPtr<IList> plain = NewList();
        plain->Add(BoxStr(String("a")));
        plain->Add(BoxStr(String("b")));
        AutoPtr<IList> frozen = Collections::CreateUnmodifiableList(plain.Get());
        ASSERT_TRUE(frozen != nullptr);

        Boolean same = false;
        EXPECT_EQ(NOERROR, frozen->Equals(plain.Get(), same));
        EXPECT_TRUE(same) << "java's unmodifiable list equals the list it wraps";

        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, frozen->Remove(0, nullptr));
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
                  ICollection::Probe(frozen.Get())->Clear());

        AutoPtr<IIterator> it;
        EXPECT_EQ(NOERROR, ICollection::Probe(frozen.Get())->GetIterator(it));
        ASSERT_TRUE(it != nullptr);
        AutoPtr<IInterface> one;
        EXPECT_EQ(NOERROR, it->Next(one));
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, it->Remove())
                << "a walk of a list that cannot be changed cannot take out of it";
    }

    // The map of one pair, and the ones of nothing.
    {
        AutoPtr<IMap> one = Collections::CreateSingletonMap(
                BoxStr(String("k")), CoreUtils::Box((Integer)1));
        ASSERT_TRUE(one != nullptr);
        AutoPtr<IInterface> previous;
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
                  one->Put(BoxStr(String("k")), CoreUtils::Box((Integer)2), &previous));

        AutoPtr<IMap> none = Collections::GetEmptyMap();
        Integer size = -1;
        EXPECT_EQ(NOERROR, none->GetSize(size));
        EXPECT_EQ(0, size);
        AutoPtr<IInterface> nothing;
        EXPECT_EQ(NOERROR, none->Get(BoxStr(String("x")), nothing));
        EXPECT_TRUE(nothing == nullptr);
        EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
                  none->Put(BoxStr(String("x")), CoreUtils::Box((Integer)1), &previous));

        AutoPtr<IList> noList = Collections::GetEmptyList();
        ASSERT_TRUE(noList != nullptr);
        AutoPtr<IInterface> element;
        EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION, noList->Get(0, element));
        String said = Object::ToString(noList);
        EXPECT_STREQ("[]", said.string());
    }
}

//---- mutation testing: what Fill was never asked -------------------------
//
// Two mutations of Collections::Fill (dropping the null test of the list, and
// dropping the refusal of the list's own Set) left the whole binary green when
// this case was written, so neither refusal had ever been asked for. They are
// what is asked below, and the same two mutations turn red with it.

namespace {

/**
 * A list whose places are there to be read but not written: every Set comes
 * back as a refusal, which is what Fill has to carry out of the call.
 */
class RefusingToSet302
    : public RefusingContents197
{
public:
    ECode Set(
        /* [in] */ Integer index,
        /* [in] */ IInterface* object,
        /* [out] */ IInterface** prevObject) override
    {
        return E_ILLEGAL_STATE_EXCEPTION;
    }
};

}  // namespace

TEST(CollectionTest, WhatIsFilledMustBeAListAndWhatItRefusesComesOut)
{
    AutoPtr<IInterface> nine = CoreUtils::Box(9);

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            Collections::Fill(nullptr, nine));

    AutoPtr<RefusingToSet302> stub = new RefusingToSet302();
    AutoPtr<IList> asList = static_cast<IList*>(stub);
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, Collections::Fill(asList, nine))
            << "the refusal of the list's own Set must come out of Fill";
}
