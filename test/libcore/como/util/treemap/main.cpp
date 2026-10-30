#include <vector>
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

#include "como/core/CoreUtils.h"
#include "como/core/StringUtils.h"
#include "como.core.ICharSequence.h"
#include "como.core.IInteger.h"
#include "como.util.CHashMap.h"
#include "como.util.CSimpleEntry.h"
#include "como.util.CTreeMap.h"
#include "como.util.ICollection.h"
#include "como.util.IHashMap.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.IComparator.h"
#include "como.util.INavigableMap.h"
#include "como.util.INavigableSet.h"
#include "como.util.ISet.h"
#include "como.util.ISortedMap.h"
#include "como.util.ISortedSet.h"
#include "como.util.ITreeMap.h"
#include <string.h>
#include <comoobj.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::ICharSequence;
using como::core::IInteger;
using como::core::StringUtils;
using como::util::CHashMap;
using como::util::IComparator;
using como::util::IID_IComparator;
using como::util::CSimpleEntry;
using como::util::CTreeMap;
using como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
using como::util::IHashMap;
using como::util::ICollection;
using como::util::IID_IHashMap;
using como::util::IID_IMap;
using como::util::IID_IMapEntry;
using como::util::IID_INavigableMap;
using como::util::IIterator;
using como::util::IMap;
using como::util::IMapEntry;
using como::util::INavigableMap;
using como::util::INavigableSet;
using como::util::ISet;
using como::util::ISortedMap;
using como::util::ISortedSet;
using como::util::ITreeMap;

TEST(TreeMapTest, TestEntrySetSetValue)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    map->Put(CoreUtils::Box("A"), CoreUtils::Box("a"));
    map->Put(CoreUtils::Box("B"), CoreUtils::Box("b"));
    map->Put(CoreUtils::Box("C"), CoreUtils::Box("c"));

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);
    AutoPtr<IMapEntry> entryA;
    it->Next(entryA);
    AutoPtr<IInterface> prevValue;
    entryA->SetValue(CoreUtils::Box("x"), &prevValue);
    EXPECT_STREQ("a", CoreUtils::Unbox(ICharSequence::Probe(prevValue)).string());
    AutoPtr<IInterface> value;
    entryA->GetValue(value);
    EXPECT_STREQ("x", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    map->Get(CoreUtils::Box("A"), value);
    EXPECT_STREQ("x", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    AutoPtr<IMapEntry> entryB;
    it->Next(entryB);
    entryB->SetValue(CoreUtils::Box("y"), &prevValue);
    EXPECT_STREQ("b", CoreUtils::Unbox(ICharSequence::Probe(prevValue)).string());
    entryB->GetValue(value);
    EXPECT_STREQ("y", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    AutoPtr<IMapEntry> entryC;
    it->Next(entryC);
    prevValue = nullptr;
    entryC->SetValue(CoreUtils::Box("z"), &prevValue);
    EXPECT_STREQ("c", CoreUtils::Unbox(ICharSequence::Probe(prevValue)).string());
    entryC->GetValue(value);
    EXPECT_STREQ("z", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    map->Get(CoreUtils::Box("B"), value);
    EXPECT_STREQ("y", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    map->Get(CoreUtils::Box("C"), value);
    EXPECT_STREQ("z", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
}

TEST(TreeMapTest, TestSubMapEntrySetSetValue)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    map->Put(CoreUtils::Box("A"), CoreUtils::Box("a"));
    map->Put(CoreUtils::Box("B"), CoreUtils::Box("b"));
    map->Put(CoreUtils::Box("C"), CoreUtils::Box("c"));
    map->Put(CoreUtils::Box("D"), CoreUtils::Box("d"));
    AutoPtr<INavigableMap> subMap;
    INavigableMap::Probe(map)->SubMap(CoreUtils::Box("A"), true, CoreUtils::Box("C"), true, subMap);

    AutoPtr<ISet> entries;
    IMap::Probe(subMap)->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);
    AutoPtr<IMapEntry> entryA;
    it->Next(entryA);
    AutoPtr<IInterface> prevValue;
    entryA->SetValue(CoreUtils::Box("x"), &prevValue);
    EXPECT_STREQ("a", CoreUtils::Unbox(ICharSequence::Probe(prevValue)).string());
    AutoPtr<IInterface> value;
    entryA->GetValue(value);
    EXPECT_STREQ("x", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    IMap::Probe(subMap)->Get(CoreUtils::Box("A"), value);
    EXPECT_STREQ("x", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    map->Get(CoreUtils::Box("A"), value);
    EXPECT_STREQ("x", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    AutoPtr<IMapEntry> entryB;
    it->Next(entryB);
    prevValue = nullptr;
    entryB->SetValue(CoreUtils::Box("y"), &prevValue);
    EXPECT_STREQ("b", CoreUtils::Unbox(ICharSequence::Probe(prevValue)).string());
    entryB->GetValue(value);
    EXPECT_STREQ("y", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    AutoPtr<IMapEntry> entryC;
    it->Next(entryC);
    prevValue = nullptr;
    entryC->SetValue(CoreUtils::Box("z"), &prevValue);
    EXPECT_STREQ("c", CoreUtils::Unbox(ICharSequence::Probe(prevValue)).string());
    entryC->GetValue(value);
    EXPECT_STREQ("z", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    IMap::Probe(subMap)->Get(CoreUtils::Box("B"), value);
    EXPECT_STREQ("y", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    map->Get(CoreUtils::Box("B"), value);
    EXPECT_STREQ("y", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    IMap::Probe(subMap)->Get(CoreUtils::Box("C"), value);
    EXPECT_STREQ("z", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
    map->Get(CoreUtils::Box("C"), value);
    EXPECT_STREQ("z", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
}

void AssertImmutable(
    /* [in] */ IMapEntry* entry)
{
    AutoPtr<IInterface> value;
    entry->GetValue(value);
    String valueStr = CoreUtils::Unbox(ICharSequence::Probe(value));
    ECode ec = entry->SetValue(CoreUtils::Box("x"));
    EXPECT_EQ(ec, E_UNSUPPORTED_OPERATION_EXCEPTION);
    entry->GetValue(value);
    EXPECT_STREQ(valueStr.string(), CoreUtils::Unbox(ICharSequence::Probe(value)).string());
}

void AssertAllEntryMethodsReturnImmutableEntries(
    /* [in] */ INavigableMap* map)
{
    AutoPtr<IMapEntry> entry;
    map->CeilingEntry(CoreUtils::Box("B"), entry);
    AssertImmutable(entry);
    map->FirstEntry(entry);
    AssertImmutable(entry);
    map->FloorEntry(CoreUtils::Box("D"), entry);
    AssertImmutable(entry);
    map->HigherEntry(CoreUtils::Box("A"), entry);
    AssertImmutable(entry);
    map->LastEntry(entry);
    AssertImmutable(entry);
    map->LowerEntry(CoreUtils::Box("C"), entry);
    AssertImmutable(entry);
    map->PollFirstEntry(entry);
    AssertImmutable(entry);
    map->PollLastEntry(entry);
    AssertImmutable(entry);
}

TEST(TreeMapTest, TestExceptionsOnSetValue)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    map->Put(CoreUtils::Box("A"), CoreUtils::Box("a"));
    map->Put(CoreUtils::Box("B"), CoreUtils::Box("b"));
    map->Put(CoreUtils::Box("C"), CoreUtils::Box("c"));

    AutoPtr<INavigableMap> subMap;
    INavigableMap::Probe(map)->SubMap(CoreUtils::Box("A"), true, CoreUtils::Box("C"), true, subMap);
    AssertAllEntryMethodsReturnImmutableEntries(subMap);
}

TEST(TreeMapTest, TestConcurrentModificationDetection)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    map->Put(CoreUtils::Box("A"), CoreUtils::Box("a"));
    map->Put(CoreUtils::Box("B"), CoreUtils::Box("b"));
    map->Put(CoreUtils::Box("C"), CoreUtils::Box("c"));

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);
    AutoPtr<IInterface> value;
    it->Next(value);
    it->Next(value);
    it->Remove();
    map->Put(CoreUtils::Box(String("D")), CoreUtils::Box(String("d")));
    ECode ec = it->Next(value);
    EXPECT_EQ(ec, E_CONCURRENT_MODIFICATION_EXCEPTION);
}

TEST(TreeMapTest, TestIteratorRemoves)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    map->Put(CoreUtils::Box("A"), CoreUtils::Box("a"));
    map->Put(CoreUtils::Box("B"), CoreUtils::Box("b"));
    map->Put(CoreUtils::Box("C"), CoreUtils::Box("c"));

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);

    AutoPtr<IMapEntry> entry;
    it->Next(entry);
    AutoPtr<IInterface> key;
    entry->GetKey(key);
    EXPECT_STREQ("A", CoreUtils::Unbox(ICharSequence::Probe(key)).string());

    it->Next(entry);
    entry->GetKey(key);
    EXPECT_STREQ("B", CoreUtils::Unbox(ICharSequence::Probe(key)).string());

    it->Remove();

    it->Next(entry);
    entry->GetKey(key);
    EXPECT_STREQ("C", CoreUtils::Unbox(ICharSequence::Probe(key)).string());

    it->Remove();

    Boolean hasNext;
    it->HasNext(hasNext);
    EXPECT_FALSE(hasNext);
}

TEST(TreeMapTest, TestEntrySetUsesComparatorOnly)
{
    AutoPtr<IMap> map;
    CTreeMap::New(StringUtils::GetStringCASE_INSENSITIVE_ORDER(), IID_IMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("ABC")), CoreUtils::Box("a"));
    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IMapEntry> entry1;
    CSimpleEntry::New(CoreUtils::Box(String("abc")), CoreUtils::Box("a"), IID_IMapEntry, (IInterface**)&entry1);
    Boolean contained;
    entries->Contains(entry1, contained);
    EXPECT_TRUE(contained);
    entries->Remove(entry1);
    Integer size;
    map->GetSize(size);
    EXPECT_EQ(0, size);
}

TEST(TreeMapTest, TestMapConstructorPassingSortedMap)
{
    AutoPtr<IMap> source;
    CTreeMap::New(StringUtils::GetStringCASE_INSENSITIVE_ORDER(), IID_IMap, (IInterface**)&source);
    AutoPtr<INavigableMap> copy;
    CTreeMap::New(source, IID_INavigableMap, (IInterface**)&copy);
    AutoPtr<IComparator> comparator;
    ISortedMap::Probe(copy)->Comparator(comparator);
    EXPECT_EQ(nullptr, comparator.Get());
}

TEST(TreeMapTest, TestNullsWithNaturalOrder)
{
    AutoPtr<IHashMap> copyFrom;
    CHashMap::New(IID_IHashMap, (IInterface**)&copyFrom);
    ECode ec = copyFrom->Put(nullptr, CoreUtils::Box("b"));
    EXPECT_EQ(ec, NOERROR);
    {
        AutoPtr<IMap> map;
        ec = CTreeMap::New(IMap::Probe(copyFrom), IID_IMap, (IInterface**)&map);
        EXPECT_EQ(ec, E_NULL_POINTER_EXCEPTION);
    }

    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ec = map->Put(nullptr, CoreUtils::Box("b"));
    EXPECT_EQ(ec, E_NULL_POINTER_EXCEPTION);

    {
        AutoPtr<INavigableMap> subMap;
        INavigableMap::Probe(map)->DescendingMap(subMap);
        ec = IMap::Probe(subMap)->Put(nullptr, CoreUtils::Box("b"));
        EXPECT_EQ(ec, E_NULL_POINTER_EXCEPTION);
    }

    {
        AutoPtr<ISortedMap> subMap;
        INavigableMap::Probe(map)->SubMap(CoreUtils::Box("a"),
                CoreUtils::Box("z"), subMap);
        ec = IMap::Probe(subMap)->Put(nullptr, CoreUtils::Box("b"));
        EXPECT_EQ(ec, E_NULL_POINTER_EXCEPTION);
    }
}

TEST(TreeMapTest, TestClassCastExceptions)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    map->Put(CoreUtils::Box("A"), CoreUtils::Box("a"));
    {
        AutoPtr<IInterface> value;
        ECode ec = map->Get(CoreUtils::Box(5), value);
        EXPECT_EQ(ec, NOERROR);
        EXPECT_EQ(nullptr, value.Get());
    }
    {
        Boolean contained;
        ECode ec = map->ContainsKey(CoreUtils::Box(5), contained);
        EXPECT_EQ(ec, NOERROR);
        EXPECT_FALSE(contained);
    }
    {
        ECode ec = map->Remove(CoreUtils::Box(5));
        EXPECT_EQ(ec, NOERROR);
    }
}

TEST(TreeMapTest, TestClone)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    map->Put(CoreUtils::Box("A"), CoreUtils::Box("a"));
    map->Put(CoreUtils::Box("B"), CoreUtils::Box("b"));

    AutoPtr<IMap> clone = (IMap*)CoreUtils::Clone(map, IID_IMap).Get();
    AutoPtr<IInterface> value;
    clone->Get(CoreUtils::Box("A"), value);
    EXPECT_STREQ("a", CoreUtils::Unbox(ICharSequence::Probe(value)));
    clone->Get(CoreUtils::Box("B"), value);
    EXPECT_STREQ("b", CoreUtils::Unbox(ICharSequence::Probe(value)));
}

static Boolean IsBoundInclusive(
    /* [in] */ Char bound)
{
    return bound == '[' || bound == ']';
}

static Boolean IsLowerBound(
    /* [in] */ Char bound)
{
    return bound == '[' || bound == '(';
}

static ECode ApplyBound(
    /* [in] */ Char bound,
    /* [in] */ INavigableMap* m,
    /* [out] */ AutoPtr<INavigableMap>& submap)
{
    Integer boundValue = 0;
    if (IsLowerBound(bound)) {
        return m->TailMap(CoreUtils::Box(boundValue), IsBoundInclusive(bound), submap);
    }
    else {
        return m->HeadMap(CoreUtils::Box(boundValue), IsBoundInclusive(bound), submap);
    }
}

static Boolean IsWithinBounds(
    /* [in] */ Char submapBound,
    /* [in] */ Char mapBound)
{
    AutoPtr<INavigableMap> source;
    CTreeMap::New(IID_INavigableMap, (IInterface**)&source);
    AutoPtr<INavigableMap> m, submap;
    ApplyBound(mapBound, source, m);
    ECode ec = ApplyBound(submapBound, m, submap);
    return SUCCEEDED(ec);
}

TEST(TreeMapTest, TestBoundsOpenSubrangeOfOpenRange)
{
    EXPECT_TRUE(IsWithinBounds(U')', U')'));
    EXPECT_TRUE(IsWithinBounds(U'(', U'('));

    EXPECT_FALSE(IsWithinBounds(U')', U'('));
    EXPECT_FALSE(IsWithinBounds(U'(', U')'));
}

TEST(TreeMapTest, TestBoundsClosedSubrangeOfOpenRange)
{
    EXPECT_FALSE(IsWithinBounds(U']', U'('));
    EXPECT_FALSE(IsWithinBounds(U'[', U')'));
    EXPECT_FALSE(IsWithinBounds(U']', U')'));
    EXPECT_FALSE(IsWithinBounds(U'[', U'('));
}

TEST(TreeMapTest, TestBoundsClosedSubrangeOfClosedRange)
{
    EXPECT_TRUE(IsWithinBounds(U']', U'['));
    EXPECT_TRUE(IsWithinBounds(U'[', U']'));
    EXPECT_TRUE(IsWithinBounds(U']', U']'));
    EXPECT_TRUE(IsWithinBounds(U'[', U'['));
}

TEST(TreeMapTest, TestBoundsOpenSubrangeOfClosedRange)
{
    EXPECT_TRUE(IsWithinBounds(U')', U'['));
    EXPECT_TRUE(IsWithinBounds(U'(', U']'));
    EXPECT_TRUE(IsWithinBounds(U'(', U'['));
    EXPECT_TRUE(IsWithinBounds(U')', U']'));

    AutoPtr<INavigableMap> m, tm, hm;
    CTreeMap::New(IID_INavigableMap, (IInterface**)&m);
    ECode ec = m->TailMap(CoreUtils::Box(0), true, tm);
    ec = tm->HeadMap(CoreUtils::Box(0), false, hm);
    EXPECT_EQ(ec, NOERROR);

    m = tm = hm = nullptr;
    CTreeMap::New(IID_INavigableMap, (IInterface**)&m);
    ec = m->TailMap(CoreUtils::Box(0), false, tm);
    ec = tm->HeadMap(CoreUtils::Box(0), true, hm);
    EXPECT_EQ(ec, E_ILLEGAL_ARGUMENT_EXCEPTION);
}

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

static AutoPtr<IMapEntry> NewEntry(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value)
{
    AutoPtr<IMapEntry> entry;
    CSimpleEntry::New(key, value, IID_IMapEntry, (IInterface**)&entry);
    return entry;
}

/** The keys of the map, walked in the order the map holds them. */
static Array<String> KeysOf(
    /* [in] */ IMap* map)
{
    AutoPtr<ISet> keys;
    map->GetKeySet(keys);
    Integer size = -1;
    keys->GetSize(size);

    Array<String> walked(size);
    AutoPtr<IIterator> it;
    keys->GetIterator(it);
    Boolean hasNext = false;
    it->HasNext(hasNext);
    Integer index = 0;
    while (hasNext) {
        AutoPtr<IInterface> key;
        it->Next(key);
        walked.Set(index++, CoreUtils::Unbox(ICharSequence::Probe(key)));
        it->HasNext(hasNext);
    }
    EXPECT_EQ(size, index);
    return walked;
}

/** The keys of the map of keys, walked in the order it holds them. */
static Array<String> KeysOfSet(
    /* [in] */ INavigableMap* map)
{
    AutoPtr<INavigableSet> navigableKeys;
    map->NavigableKeySet(navigableKeys);
    AutoPtr<ISet> keys = ISet::Probe(navigableKeys);
    Integer size = -1;
    keys->GetSize(size);

    Array<String> walked(size);
    AutoPtr<IIterator> it;
    keys->GetIterator(it);
    Boolean hasNext = false;
    it->HasNext(hasNext);
    Integer index = 0;
    while (hasNext) {
        AutoPtr<IInterface> key;
        it->Next(key);
        walked.Set(index++, CoreUtils::Unbox(ICharSequence::Probe(key)));
        it->HasNext(hasNext);
    }
    EXPECT_EQ(size, index);
    return walked;
}

/**
 * The clone of the map is a map of its own: it is made of the pairs the
 * map holds, and nothing of the map is shared with it.
 */
TEST(TreeMapTest, TestTheCloneIsAMapOfItsOwn)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());
    map->Put(BoxStr(String("A")), BoxStr(String("a")));
    map->Put(BoxStr(String("B")), BoxStr(String("b")));

    AutoPtr<IMap> clone = (IMap*)CoreUtils::Clone(map, IID_IMap).Get();
    ASSERT_NE(nullptr, clone.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(2, size);

    // The values of the clone are the values of the pairs of the clone:
    // emptying them empties the clone, and it does not empty the map.
    AutoPtr<ICollection> values;
    EXPECT_EQ(NOERROR, clone->GetValues(values));
    ASSERT_NE(nullptr, values.Get());
    EXPECT_EQ(NOERROR, values->Clear());
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);

    // A pair put in the clone is not put in the map.
    EXPECT_EQ(NOERROR, clone->Put(BoxStr(String("C")), BoxStr(String("c"))));
    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, map->Get(BoxStr(String("C")), value));
    EXPECT_EQ(nullptr, value.Get());
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(1, size);

    // The keys of the clone are the keys of the pairs of the clone, and
    // the pairs of the clone are the pairs of the clone as well.
    AutoPtr<ISet> clonedKeys;
    EXPECT_EQ(NOERROR, clone->GetKeySet(clonedKeys));
    EXPECT_EQ(NOERROR, clonedKeys->GetSize(size));
    EXPECT_EQ(1, size);

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    EXPECT_EQ(NOERROR, keys->GetSize(size));
    EXPECT_EQ(2, size);

    Array<String> walked = KeysOf(clone);
    ASSERT_EQ(1, walked.GetLength());
    EXPECT_STREQ("C", walked[0].string());

    // What is dropped out of the clone is not dropped out of the map.
    Boolean contained = false;
    EXPECT_EQ(NOERROR, clone->Remove(BoxStr(String("C"))));
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxStr(String("A")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);
}

/**
 * A map is asked about its pairs with the comparator it was made with, and
 * the clone of it is asked about them with the same one.
 */
TEST(TreeMapTest, TestTheCloneIsAskedWithTheComparatorOfTheMap)
{
    AutoPtr<IMap> map;
    CTreeMap::New(StringUtils::GetStringCASE_INSENSITIVE_ORDER(), IID_IMap,
            (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());
    map->Put(BoxStr(String("ABC")), BoxStr(String("a")));

    AutoPtr<IMap> clone = (IMap*)CoreUtils::Clone(map, IID_IMap).Get();
    ASSERT_NE(nullptr, clone.Get());

    AutoPtr<IComparator> comparator;
    EXPECT_EQ(NOERROR, ISortedMap::Probe(clone)->Comparator(comparator));
    EXPECT_NE(nullptr, comparator.Get());

    // The key that is the same to the comparator is the same key of the
    // clone, whatever the case of it.
    Boolean contained = false;
    EXPECT_EQ(NOERROR, clone->ContainsKey(BoxStr(String("abc")), contained));
    EXPECT_TRUE(contained);

    // Putting it in takes the pair out and puts another one in its place:
    // it does not put a second pair in beside it.
    EXPECT_EQ(NOERROR, clone->Put(BoxStr(String("abc")), BoxStr(String("b"))));
    Integer size = -1;
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(1, size);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, clone->Get(BoxStr(String("ABC")), value));
    EXPECT_STREQ("b", UnboxStr(value).string());

    // The map the clone was made of is not changed by any of it.
    EXPECT_EQ(NOERROR, map->Get(BoxStr(String("ABC")), value));
    EXPECT_STREQ("a", UnboxStr(value).string());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * The first pair of the map and the last one are the ones at the ends of
 * it, and they are asked for and taken out: a map of no pairs has neither
 * a first pair nor a last one.
 */
TEST(TreeMapTest, TestTheFirstAndTheLastOfTheMapAreAskedForAndTakenOut)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<INavigableMap> nav = INavigableMap::Probe(map);
    ASSERT_NE(nullptr, nav.Get());

    // A map of no pairs is told of it: there is no first pair and no last
    // one to be asked for, and none to be taken out.
    AutoPtr<IInterface> key;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            ISortedMap::Probe(map)->FirstKey(key));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            ISortedMap::Probe(map)->LastKey(key));

    AutoPtr<IMapEntry> entry;
    EXPECT_EQ(NOERROR, nav->FirstEntry(entry));
    EXPECT_EQ(nullptr, entry.Get());
    EXPECT_EQ(NOERROR, nav->LastEntry(entry));
    EXPECT_EQ(nullptr, entry.Get());
    EXPECT_EQ(NOERROR, nav->PollFirstEntry(entry));
    EXPECT_EQ(nullptr, entry.Get());
    EXPECT_EQ(NOERROR, nav->PollLastEntry(entry));
    EXPECT_EQ(nullptr, entry.Get());

    map->Put(BoxStr(String("A")), BoxStr(String("a")));
    map->Put(BoxStr(String("B")), BoxStr(String("b")));
    map->Put(BoxStr(String("C")), BoxStr(String("c")));
    map->Put(BoxStr(String("D")), BoxStr(String("d")));

    EXPECT_EQ(NOERROR, ISortedMap::Probe(map)->FirstKey(key));
    EXPECT_STREQ("A", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, ISortedMap::Probe(map)->LastKey(key));
    EXPECT_STREQ("D", UnboxStr(key).string());

    EXPECT_EQ(NOERROR, nav->FirstEntry(entry));
    ASSERT_NE(nullptr, entry.Get());
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_STREQ("A", UnboxStr(key).string());
    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, entry->GetValue(value));
    EXPECT_STREQ("a", UnboxStr(value).string());

    EXPECT_EQ(NOERROR, nav->LastEntry(entry));
    ASSERT_NE(nullptr, entry.Get());
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_STREQ("D", UnboxStr(key).string());

    // The first pair and the last one are taken out of the map, and what
    // is at the ends of it afterwards is asked for.
    EXPECT_EQ(NOERROR, nav->PollFirstEntry(entry));
    ASSERT_NE(nullptr, entry.Get());
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_STREQ("A", UnboxStr(key).string());

    EXPECT_EQ(NOERROR, nav->PollLastEntry(entry));
    ASSERT_NE(nullptr, entry.Get());
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_STREQ("D", UnboxStr(key).string());

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);
    EXPECT_EQ(NOERROR, ISortedMap::Probe(map)->FirstKey(key));
    EXPECT_STREQ("B", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, ISortedMap::Probe(map)->LastKey(key));
    EXPECT_STREQ("C", UnboxStr(key).string());
}

/**
 * The pairs next to a key are the ones nearest to it on either side, and
 * the pairs at the ends of the map are asked for with nothing next to them
 * on the outside.
 */
TEST(TreeMapTest, TestThePairsNextToAKeyAreAskedFor)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());

    map->Put(BoxStr(String("A")), BoxStr(String("a")));
    map->Put(BoxStr(String("B")), BoxStr(String("b")));
    map->Put(BoxStr(String("D")), BoxStr(String("d")));
    map->Put(BoxStr(String("E")), BoxStr(String("e")));

    AutoPtr<INavigableMap> nav = INavigableMap::Probe(map);
    ASSERT_NE(nullptr, nav.Get());

    // The pair under a key is the pair of the key itself, and the one
    // above it is the next one after it.
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, nav->FloorKey(BoxStr(String("C")), key));
    EXPECT_STREQ("B", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, nav->LowerKey(BoxStr(String("C")), key));
    EXPECT_STREQ("B", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, nav->CeilingKey(BoxStr(String("C")), key));
    EXPECT_STREQ("D", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, nav->HigherKey(BoxStr(String("C")), key));
    EXPECT_STREQ("D", UnboxStr(key).string());

    // A key of the map is under itself and above itself.
    EXPECT_EQ(NOERROR, nav->FloorKey(BoxStr(String("B")), key));
    EXPECT_STREQ("B", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, nav->CeilingKey(BoxStr(String("B")), key));
    EXPECT_STREQ("B", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, nav->LowerKey(BoxStr(String("B")), key));
    EXPECT_STREQ("A", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, nav->HigherKey(BoxStr(String("B")), key));
    EXPECT_STREQ("D", UnboxStr(key).string());

    // There is nothing under the first key and nothing above the last one.
    EXPECT_EQ(NOERROR, nav->LowerKey(BoxStr(String("A")), key));
    EXPECT_EQ(nullptr, key.Get());
    EXPECT_EQ(NOERROR, nav->FloorKey(BoxStr(String("A")), key));
    EXPECT_STREQ("A", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, nav->HigherKey(BoxStr(String("E")), key));
    EXPECT_EQ(nullptr, key.Get());
    EXPECT_EQ(NOERROR, nav->CeilingKey(BoxStr(String("E")), key));
    EXPECT_STREQ("E", UnboxStr(key).string());

    // The pairs themselves are asked for as well as their keys.
    AutoPtr<IMapEntry> entry;
    EXPECT_EQ(NOERROR, nav->LowerEntry(BoxStr(String("C")), entry));
    ASSERT_NE(nullptr, entry.Get());
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_STREQ("B", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, nav->HigherEntry(BoxStr(String("C")), entry));
    ASSERT_NE(nullptr, entry.Get());
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_STREQ("D", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, nav->FloorEntry(BoxStr(String("C")), entry));
    ASSERT_NE(nullptr, entry.Get());
    EXPECT_EQ(NOERROR, entry->GetValue(key));
    EXPECT_STREQ("b", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, nav->CeilingEntry(BoxStr(String("C")), entry));
    ASSERT_NE(nullptr, entry.Get());
    EXPECT_EQ(NOERROR, entry->GetValue(key));
    EXPECT_STREQ("d", UnboxStr(key).string());
}

/**
 * The map is walked down as well as up: the map walked down holds the same
 * pairs, and what is put in it and dropped out of it is put in the map and
 * dropped out of the map.
 */
TEST(TreeMapTest, TestTheMapIsWalkedDownAsWellAsUp)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());

    map->Put(BoxStr(String("A")), BoxStr(String("a")));
    map->Put(BoxStr(String("B")), BoxStr(String("b")));
    map->Put(BoxStr(String("C")), BoxStr(String("c")));

    AutoPtr<INavigableMap> descending;
    EXPECT_EQ(NOERROR, INavigableMap::Probe(map)->DescendingMap(descending));
    ASSERT_NE(nullptr, descending.Get());

    // The pairs are walked from the last of them to the first of them.
    Array<String> walked = KeysOfSet(descending);
    ASSERT_EQ(3, walked.GetLength());
    EXPECT_STREQ("C", walked[0].string());
    EXPECT_STREQ("B", walked[1].string());
    EXPECT_STREQ("A", walked[2].string());

    // The first pair of the map walked down is the last one of the map,
    // and the last of it is the first of the map.
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, ISortedMap::Probe(descending)->FirstKey(key));
    EXPECT_STREQ("C", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, ISortedMap::Probe(descending)->LastKey(key));
    EXPECT_STREQ("A", UnboxStr(key).string());

    // What is put in the map walked down is put in the map, and what is
    // dropped out of it is dropped out of the map.
    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, IMap::Probe(descending)->Get(BoxStr(String("A")), value));
    EXPECT_STREQ("a", UnboxStr(value).string());

    EXPECT_EQ(NOERROR, IMap::Probe(descending)->Put(BoxStr(String("D")),
            BoxStr(String("d"))));
    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(4, size);

    EXPECT_EQ(NOERROR, IMap::Probe(descending)->Remove(BoxStr(String("A"))));
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(3, size);
    Boolean contained = false;
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxStr(String("A")), contained));
    EXPECT_FALSE(contained);

    // The map walked down twice is walked up.
    AutoPtr<INavigableMap> downAgain;
    EXPECT_EQ(NOERROR, descending->DescendingMap(downAgain));
    ASSERT_NE(nullptr, downAgain.Get());
    walked = KeysOfSet(downAgain);
    ASSERT_EQ(3, walked.GetLength());
    EXPECT_STREQ("B", walked[0].string());
    EXPECT_STREQ("C", walked[1].string());
    EXPECT_STREQ("D", walked[2].string());
}

/**
 * The keys of the map are asked for by the set of them: the ones next to a
 * key, the ones at the ends of it, and the ones taken out of it.
 */
TEST(TreeMapTest, TestTheKeysAreAskedForByTheSetOfThem)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<INavigableMap> nav = INavigableMap::Probe(map);
    ASSERT_NE(nullptr, nav.Get());

    AutoPtr<INavigableSet> keys;
    EXPECT_EQ(NOERROR, nav->NavigableKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());
    AutoPtr<ISortedSet> sortedKeys = ISortedSet::Probe(keys);
    ASSERT_NE(nullptr, sortedKeys.Get());
    AutoPtr<ISet> asSet = ISet::Probe(keys);
    ASSERT_NE(nullptr, asSet.Get());

    // A set of no keys answers of nothing for what is next to a key.
    AutoPtr<IInterface> element;
    EXPECT_EQ(NOERROR, keys->Lower(BoxStr(String("A")), element));
    EXPECT_EQ(nullptr, element.Get());
    EXPECT_EQ(NOERROR, keys->Floor(BoxStr(String("A")), element));
    EXPECT_EQ(nullptr, element.Get());
    EXPECT_EQ(NOERROR, keys->Ceiling(BoxStr(String("A")), element));
    EXPECT_EQ(nullptr, element.Get());
    EXPECT_EQ(NOERROR, keys->Higher(BoxStr(String("A")), element));
    EXPECT_EQ(nullptr, element.Get());

    AutoPtr<IInterface> e;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, sortedKeys->First(e));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, sortedKeys->Last(e));
    EXPECT_EQ(NOERROR, keys->PollFirst(e));
    EXPECT_EQ(nullptr, e.Get());
    EXPECT_EQ(NOERROR, keys->PollLast(e));
    EXPECT_EQ(nullptr, e.Get());

    map->Put(BoxStr(String("A")), BoxStr(String("a")));
    map->Put(BoxStr(String("B")), BoxStr(String("b")));
    map->Put(BoxStr(String("C")), BoxStr(String("c")));
    map->Put(BoxStr(String("D")), BoxStr(String("d")));

    EXPECT_EQ(NOERROR, keys->Lower(BoxStr(String("C")), element));
    EXPECT_STREQ("B", UnboxStr(element).string());
    EXPECT_EQ(NOERROR, keys->Floor(BoxStr(String("C")), element));
    EXPECT_STREQ("C", UnboxStr(element).string());
    EXPECT_EQ(NOERROR, keys->Ceiling(BoxStr(String("C")), element));
    EXPECT_STREQ("C", UnboxStr(element).string());
    EXPECT_EQ(NOERROR, keys->Higher(BoxStr(String("C")), element));
    EXPECT_STREQ("D", UnboxStr(element).string());

    EXPECT_EQ(NOERROR, sortedKeys->First(element));
    EXPECT_STREQ("A", UnboxStr(element).string());
    EXPECT_EQ(NOERROR, sortedKeys->Last(element));
    EXPECT_STREQ("D", UnboxStr(element).string());

    // The keys at the ends of the set are taken out of it, and out of the
    // map with them.
    EXPECT_EQ(NOERROR, keys->PollFirst(element));
    EXPECT_STREQ("A", UnboxStr(element).string());
    EXPECT_EQ(NOERROR, keys->PollLast(element));
    EXPECT_STREQ("D", UnboxStr(element).string());

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);

    Array<String> walked = KeysOf(map);
    ASSERT_EQ(2, walked.GetLength());
    EXPECT_STREQ("B", walked[0].string());
    EXPECT_STREQ("C", walked[1].string());

    // A key that is not in the set is not dropped out of it.
    Boolean contained = true;
    EXPECT_EQ(NOERROR, asSet->Remove(BoxStr(String("Z")), &contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);
}

/**
 * The values and the pairs are the map itself and not a copy of it: what
 * is asked of them is asked of the map, and what is done to them is done
 * to the map.
 */
TEST(TreeMapTest, TestTheValuesAndThePairsAreTheMapItself)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());

    map->Put(BoxStr(String("A")), BoxStr(String("a")));
    map->Put(BoxStr(String("B")), BoxStr(String("b")));
    map->Put(BoxStr(String("C")), BoxStr(String("c")));

    AutoPtr<ICollection> values;
    EXPECT_EQ(NOERROR, map->GetValues(values));
    ASSERT_NE(nullptr, values.Get());

    Boolean contained = false;
    EXPECT_EQ(NOERROR, values->Contains(BoxStr(String("b")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, values->Contains(BoxStr(String("z")), contained));
    EXPECT_FALSE(contained);

    // The value dropped out of the collection of them is dropped out of
    // the map, and the pair of it with it.
    EXPECT_EQ(NOERROR, values->Remove(BoxStr(String("b")), &contained));
    EXPECT_TRUE(contained);
    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxStr(String("B")), contained));
    EXPECT_FALSE(contained);

    EXPECT_EQ(NOERROR, values->Remove(BoxStr(String("z")), &contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);

    // Emptying the values empties the map.
    EXPECT_EQ(NOERROR, values->Clear());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);

    map->Put(BoxStr(String("A")), BoxStr(String("a")));
    map->Put(BoxStr(String("B")), BoxStr(String("b")));

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    // A pair of the map is a pair of the set of the pairs, and a pair of
    // another value is not.
    EXPECT_EQ(NOERROR, entries->Contains(NewEntry(BoxStr(String("A")),
            BoxStr(String("a"))), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, entries->Contains(NewEntry(BoxStr(String("A")),
            BoxStr(String("x"))), contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, entries->Contains(BoxStr(String("A")), contained));
    EXPECT_FALSE(contained);

    // A pair is dropped with the value it holds, and what is not a pair at
    // all is not dropped for either.
    EXPECT_EQ(NOERROR, entries->Remove(NewEntry(BoxStr(String("A")),
            BoxStr(String("x"))), &contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);

    EXPECT_EQ(NOERROR, entries->Remove(NewEntry(BoxStr(String("A")),
            BoxStr(String("a"))), &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    EXPECT_EQ(NOERROR, entries->Remove(BoxStr(String("B")), &contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxStr(String("B")), contained));
    EXPECT_TRUE(contained);

    // Emptying the pairs empties the map.
    EXPECT_EQ(NOERROR, entries->Clear());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * A walk of the map hands back what the map holds, in the order it holds
 * it, and it is told of the end of it: it hands back nothing more, and it
 * takes out what it has handed back and nothing else.
 */
TEST(TreeMapTest, TestTheWalkIsToldOfItsEndAndOfWhatIsTakenOutOfIt)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());

    // A map of no pairs is walked in no steps at all: there is nothing to
    // hand back, and nothing to take out.
    AutoPtr<IIterator> none;
    EXPECT_EQ(NOERROR, keys->GetIterator(none));
    ASSERT_NE(nullptr, none.Get());

    Boolean hasNext = true;
    EXPECT_EQ(NOERROR, none->HasNext(hasNext));
    EXPECT_FALSE(hasNext);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, none->Next(obj));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, none->Remove());

    map->Put(BoxStr(String("A")), BoxStr(String("a")));
    map->Put(BoxStr(String("B")), BoxStr(String("b")));
    map->Put(BoxStr(String("C")), BoxStr(String("c")));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, keys->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    // Nothing has been handed back yet, so there is nothing to take out.
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    // The keys are handed back in the order the map holds them.
    Array<String> walked(3);
    Integer index = 0;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> key;
        EXPECT_EQ(NOERROR, it->Next(key));
        ASSERT_NE(nullptr, key.Get());
        walked.Set(index++, CoreUtils::Unbox(ICharSequence::Probe(key)));
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(3, index);
    EXPECT_STREQ("A", walked[0].string());
    EXPECT_STREQ("B", walked[1].string());
    EXPECT_STREQ("C", walked[2].string());

    // The end of the walk is told of: there is no more to hand back.
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));

    // What was handed back last is taken out, and taking it out a second
    // time is not a thing that can be done.
    EXPECT_EQ(NOERROR, it->Remove());
    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    // A pair put in while the walk is walked is told of by the walk rather
    // than walked over.
    AutoPtr<IIterator> another;
    EXPECT_EQ(NOERROR, keys->GetIterator(another));
    ASSERT_NE(nullptr, another.Get());
    EXPECT_EQ(NOERROR, another->Next(obj));
    EXPECT_EQ(NOERROR, map->Put(BoxStr(String("D")), BoxStr(String("d"))));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            another->Next(obj));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            another->Remove());
}

/**
 * The map is described in words, and it is the same map as another one of
 * the same pairs whatever kind of map the other one is.
 */
TEST(TreeMapTest, TestTheMapIsDescribedAndCompared)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());

    EXPECT_STREQ("{}", Object::ToString(map).string());

    map->Put(BoxStr(String("A")), BoxStr(String("a")));
    map->Put(BoxStr(String("B")), BoxStr(String("b")));
    EXPECT_STREQ("{A=a, B=b}", Object::ToString(map).string());

    // Two maps of the same pairs are the same map, whatever order the
    // pairs were put in.
    AutoPtr<IMap> other;
    CTreeMap::New(IID_IMap, (IInterface**)&other);
    other->Put(BoxStr(String("B")), BoxStr(String("b")));
    other->Put(BoxStr(String("A")), BoxStr(String("a")));

    Boolean equal = false;
    EXPECT_EQ(NOERROR, map->Equals(other, equal));
    EXPECT_TRUE(equal);

    Long hash = 0, otherHash = 0;
    EXPECT_EQ(NOERROR, map->GetHashCode(hash));
    EXPECT_EQ(NOERROR, other->GetHashCode(otherHash));
    EXPECT_EQ(hash, otherHash);

    // The same is true of a map of another kind.
    AutoPtr<IHashMap> hashMap;
    CHashMap::New(IID_IHashMap, (IInterface**)&hashMap);
    hashMap->Put(BoxStr(String("A")), BoxStr(String("a")));
    hashMap->Put(BoxStr(String("B")), BoxStr(String("b")));
    EXPECT_EQ(NOERROR, map->Equals(hashMap, equal));
    EXPECT_TRUE(equal);
    EXPECT_EQ(NOERROR, hashMap->GetHashCode(otherHash));
    EXPECT_EQ(hash, otherHash);

    // A map of another value, and a map of fewer pairs, are not this map.
    AutoPtr<IMap> another;
    CTreeMap::New(IID_IMap, (IInterface**)&another);
    another->Put(BoxStr(String("A")), BoxStr(String("x")));
    another->Put(BoxStr(String("B")), BoxStr(String("b")));
    EXPECT_EQ(NOERROR, map->Equals(another, equal));
    EXPECT_FALSE(equal);

    AutoPtr<IMap> fewer;
    CTreeMap::New(IID_IMap, (IInterface**)&fewer);
    fewer->Put(BoxStr(String("A")), BoxStr(String("a")));
    EXPECT_EQ(NOERROR, map->Equals(fewer, equal));
    EXPECT_FALSE(equal);
}

/**
 * A value of nothing is put in with a key like any other value: the pair
 * of it is a pair of the map, and it is walked and asked for as one.
 */
TEST(TreeMapTest, TestAValueOfNothingIsPutInWithAKey)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());

    EXPECT_EQ(NOERROR, map->Put(BoxStr(String("A")), nullptr));

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxStr(String("A")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, map->ContainsValue(nullptr, contained));
    EXPECT_TRUE(contained);

    AutoPtr<IInterface> value = BoxStr(String("not nothing"));
    EXPECT_EQ(NOERROR, map->Get(BoxStr(String("A")), value));
    EXPECT_EQ(nullptr, value.Get());

    // The pair of a value of nothing is walked like any other pair, and a
    // value is put to its key through it.
    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, entries->GetIterator(it));
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    IMapEntry* entry = IMapEntry::Probe(obj);
    ASSERT_NE(nullptr, entry);

    EXPECT_EQ(NOERROR, entry->GetValue(value));
    EXPECT_EQ(nullptr, value.Get());

    AutoPtr<IInterface> prevValue;
    EXPECT_EQ(NOERROR, entry->SetValue(BoxStr(String("a")), &prevValue));
    EXPECT_EQ(nullptr, prevValue.Get());
    EXPECT_EQ(NOERROR, map->Get(BoxStr(String("A")), value));
    EXPECT_STREQ("a", UnboxStr(value).string());
}

/**
 * A sub map is the pairs of the range it is given: it is asked for them and
 * they are dropped out of it, a pair out of the range is not put in it and
 * not dropped out of it, and what is put in it is put in the map.
 */
TEST(TreeMapTest, TestASubMapIsThePairsOfTheRangeItIsGiven)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());

    map->Put(BoxStr(String("A")), BoxStr(String("a")));
    map->Put(BoxStr(String("B")), BoxStr(String("b")));
    map->Put(BoxStr(String("C")), BoxStr(String("c")));
    map->Put(BoxStr(String("D")), BoxStr(String("d")));
    map->Put(BoxStr(String("E")), BoxStr(String("e")));

    AutoPtr<INavigableMap> sub;
    EXPECT_EQ(NOERROR, INavigableMap::Probe(map)->SubMap(BoxStr(String("B")),
            true, BoxStr(String("D")), false, sub));
    ASSERT_NE(nullptr, sub.Get());

    // The range is asked for the pairs of it, and for the ones of the map
    // that are out of it.
    Integer size = -1;
    EXPECT_EQ(NOERROR, IMap::Probe(sub)->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, IMap::Probe(sub)->ContainsKey(BoxStr(String("B")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, IMap::Probe(sub)->ContainsKey(BoxStr(String("C")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, IMap::Probe(sub)->ContainsKey(BoxStr(String("D")), contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, IMap::Probe(sub)->ContainsKey(BoxStr(String("A")), contained));
    EXPECT_FALSE(contained);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, IMap::Probe(sub)->Get(BoxStr(String("C")), value));
    EXPECT_STREQ("c", UnboxStr(value).string());
    value = BoxStr(String("not nothing"));
    EXPECT_EQ(NOERROR, IMap::Probe(sub)->Get(BoxStr(String("D")), value));
    EXPECT_EQ(nullptr, value.Get());

    // The first pair of the range and the last one of it are the ones at
    // the ends of it.
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, ISortedMap::Probe(sub)->FirstKey(key));
    EXPECT_STREQ("B", UnboxStr(key).string());
    EXPECT_EQ(NOERROR, ISortedMap::Probe(sub)->LastKey(key));
    EXPECT_STREQ("C", UnboxStr(key).string());

    // A pair out of the range is not put in, and it is not dropped out
    // either.
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            IMap::Probe(sub)->Put(BoxStr(String("E")), BoxStr(String("e"))));
    EXPECT_EQ(NOERROR, IMap::Probe(sub)->Remove(BoxStr(String("A"))));
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(5, size);

    // What is put in the range is put in the map, and the value that was
    // there is answered for it.
    AutoPtr<IInterface> prevValue;
    EXPECT_EQ(NOERROR, IMap::Probe(sub)->Put(BoxStr(String("B")),
            BoxStr(String("xx")), &prevValue));
    EXPECT_STREQ("b", UnboxStr(prevValue).string());
    EXPECT_EQ(NOERROR, map->Get(BoxStr(String("B")), value));
    EXPECT_STREQ("xx", UnboxStr(value).string());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(5, size);

    // Emptying the range drops its pairs out of the map and nothing else.
    EXPECT_EQ(NOERROR, IMap::Probe(sub)->Clear());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(3, size);

    Array<String> walked = KeysOf(map);
    ASSERT_EQ(3, walked.GetLength());
    EXPECT_STREQ("A", walked[0].string());
    EXPECT_STREQ("D", walked[1].string());
    EXPECT_STREQ("E", walked[2].string());
}

/**
 * The map is filled with pairs put in out of order, and they are held in
 * order all the same: they are walked up and down, and they are dropped
 * out of it one after another.
 */
TEST(TreeMapTest, TestTheMapIsFilledWithPairsPutInOutOfOrder)
{
    AutoPtr<IMap> map;
    CTreeMap::New(IID_IMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());

    static const Integer NUMBER = 1000;

    // The keys are put in back to front, and every third of them is put in
    // again with another value.
    for (Integer i = NUMBER - 1;  i >= 0;  --i) {
        EXPECT_EQ(NOERROR, map->Put(CoreUtils::Box(i), CoreUtils::Box(i * 2)));
    }

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(NUMBER, size);

    // The pairs are walked up from the least of the keys to the greatest.
    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, keys->GetIterator(it));
    Boolean hasNext = false;
    Integer previous = -1;
    Integer index = 0;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        Integer key = CoreUtils::Unbox(IInteger::Probe(obj));
        EXPECT_LT(previous, key);
        previous = key;
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, map->Get(CoreUtils::Box(key), value));
        EXPECT_EQ(key * 2, CoreUtils::Unbox(IInteger::Probe(value)));
        index++;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(NUMBER, index);

    // The pairs are walked down as well, from the greatest to the least.
    AutoPtr<INavigableSet> descendingKeys;
    EXPECT_EQ(NOERROR, INavigableMap::Probe(map)->DescendingKeySet(
            descendingKeys));
    AutoPtr<IIterator> down;
    EXPECT_EQ(NOERROR, descendingKeys->GetIterator(down));
    previous = NUMBER;
    index = 0;
    EXPECT_EQ(NOERROR, down->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, down->Next(obj));
        Integer key = CoreUtils::Unbox(IInteger::Probe(obj));
        EXPECT_GT(previous, key);
        previous = key;
        index++;
        EXPECT_EQ(NOERROR, down->HasNext(hasNext));
    }
    EXPECT_EQ(NUMBER, index);

    // Every pair is dropped out of the map, one after another, and the map
    // is empty at the end of it.
    for (Integer i = 0;  i < NUMBER;  ++i) {
        EXPECT_EQ(NOERROR, map->Remove(CoreUtils::Box(i)));
    }
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, map->IsEmpty(empty));
    EXPECT_TRUE(empty);
}
//-------------------------------------------------------------------------
// A range asked for back to front.
//
// TreeMap::NavigableSubMap::Constructor asks, when both ends are given,
// whether the near end comes after the far one, and says no if it does:
//
//     if (!fromStart && !toEnd) {
//         if (m->Compare(lo, hi) > 0) {
//             return E_ILLEGAL_ARGUMENT_EXCEPTION;
//         }
//     }
//
// That is the line java/util/TreeMap draws too ("fromKey > toKey" in
// SubMap's constructor), and nothing of the range gets built when it says
// no - it returns before any of mMap / mLo / mHi are written.
//
// TreeMap::SubMap hands the four-part question over without asking what
// came back, so a range that begins after it ends is silently answered
// NOERROR and handed out half-built. The shorter two-part SubMap does ask
// (FAIL_RETURN), so today the very same range gets two different answers
// depending on which of the two questions was put. This asks both.
//-------------------------------------------------------------------------

TEST(TreeMapTest, ARangeAskedForBackToFrontIsRefused)
{
    AutoPtr<INavigableMap> source;
    CTreeMap::New(IID_INavigableMap, (IInterface**)&source);
    ASSERT_NE(nullptr, source.Get());

    AutoPtr<IMap> asMap = IMap::Probe(source);
    ASSERT_NE(nullptr, asMap.Get());
    for (Integer i = 0; i < 10; ++i) {
        ASSERT_EQ(NOERROR, asMap->Put(CoreUtils::Box(i), CoreUtils::Box(i)));
    }

    AutoPtr<INavigableMap> navigableView;
    AutoPtr<ISortedMap> sortedView;

    // Both ends given, and they are the wrong way round.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            source->SubMap(CoreUtils::Box(7), true, CoreUtils::Box(3), true,
                    navigableView))
            << "a range that begins after it ends";

    // The same range asked the shorter way already says no. Asking the
    // same thing two ways must not give two answers.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            ISortedMap::Probe(source)->SubMap(CoreUtils::Box(7),
                    CoreUtils::Box(3), sortedView))
            << "the same range asked the shorter way";

    // Leaving either end out does not rescue it: it is the order of the
    // two ends that is wrong, not whether they are counted in.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            source->SubMap(CoreUtils::Box(7), false, CoreUtils::Box(3), true,
                    navigableView))
            << "the near end left out does not rescue it";
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            source->SubMap(CoreUtils::Box(7), true, CoreUtils::Box(3), false,
                    navigableView))
            << "the far end left out does not rescue it";

    // A range that begins where it ends is not back to front - the
    // comparison is for greater than, not merely unequal.
    AutoPtr<INavigableMap> oneEnded;
    EXPECT_EQ(NOERROR, source->SubMap(CoreUtils::Box(5), true,
            CoreUtils::Box(5), true, oneEnded))
            << "a range that begins where it ends is not back to front";
    ASSERT_NE(nullptr, oneEnded.Get());

    // Being refused changes nothing: the map is still what it was, and a
    // range asked for the right way round is still made.
    Integer size = -1;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(10, size) << "the map itself is untouched by being refused";

    AutoPtr<INavigableMap> rightWayRound;
    EXPECT_EQ(NOERROR, source->SubMap(CoreUtils::Box(3), true,
            CoreUtils::Box(7), true, rightWayRound));
    ASSERT_NE(nullptr, rightWayRound.Get());
    EXPECT_EQ(NOERROR, IMap::Probe(rightWayRound)->GetSize(size));
    EXPECT_EQ(5, size) << "3 4 5 6 7";
}

//-------------------------------------------------------------------------
// The same range asked through a window already open on the map.
//
// What the map refuses it should refuse through any part of itself too:
// a window is the very same thing asked of the range it looks out on.
//-------------------------------------------------------------------------

TEST(TreeMapTest, ARangeAskedForBackToFrontThroughAWindowIsRefused)
{
    AutoPtr<INavigableMap> source;
    CTreeMap::New(IID_INavigableMap, (IInterface**)&source);
    ASSERT_NE(nullptr, source.Get());

    AutoPtr<IMap> asMap = IMap::Probe(source);
    ASSERT_NE(nullptr, asMap.Get());
    for (Integer i = 0; i < 10; ++i) {
        ASSERT_EQ(NOERROR, asMap->Put(CoreUtils::Box(i), CoreUtils::Box(i)));
    }

    AutoPtr<INavigableMap> window;
    ASSERT_EQ(NOERROR, source->SubMap(CoreUtils::Box(2), true,
            CoreUtils::Box(8), true, window));
    ASSERT_NE(nullptr, window.Get());

    AutoPtr<INavigableMap> navigableView;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            window->SubMap(CoreUtils::Box(7), true, CoreUtils::Box(3), true,
                    navigableView))
            << "a range that begins after it ends, asked through a window";

    AutoPtr<ISortedMap> sortedView;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            ISortedMap::Probe(window)->SubMap(CoreUtils::Box(7),
                    CoreUtils::Box(3), sortedView))
            << "and the same asked the shorter way";

    // The window itself is still whole and still answers for what is
    // inside it.
    Integer size = -1;
    EXPECT_EQ(NOERROR, IMap::Probe(window)->GetSize(size));
    EXPECT_EQ(7, size) << "2 3 4 5 6 7 8";
}

//-------------------------------------------------------------------------
// A view keeps what it looks on.
//
// TreeMap hands HeadMap / TailMap / SubMap their NavigableSubMap with
// holdRef = true, which is to say: hold the map you are a window on, so
// that the window still answers after everybody else has let it go.
// (The one exception is DescendingMap, which is cached in the map itself
// and passes false - holding there would be a loop that nothing could
// ever come out of.)
//
// NavigableSubMap::Constructor decides to add that reference by asking a
// member, mHoldRef, that nothing in the tree ever assigns; its own
// holdRef argument goes unused. So whether the window holds the map up is
// left to whatever the object happened to be made of - which is exactly
// the kind of thing this case is here to pin down.
//-------------------------------------------------------------------------

TEST(TreeMapTest, AViewKeepsTheMapItLooksOnAlive)
{
    AutoPtr<INavigableMap> source;
    CTreeMap::New(IID_INavigableMap, (IInterface**)&source);
    ASSERT_NE(nullptr, source.Get());

    AutoPtr<IMap> asMap = IMap::Probe(source);
    ASSERT_NE(nullptr, asMap.Get());
    for (Integer i = 0; i < 10; ++i) {
        ASSERT_EQ(NOERROR, asMap->Put(CoreUtils::Box(i), CoreUtils::Box(i)));
    }

    AutoPtr<INavigableMap> view;
    ASSERT_EQ(NOERROR, source->HeadMap(CoreUtils::Box(5), true, view));
    ASSERT_NE(nullptr, view.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, IMap::Probe(view)->GetSize(size));
    EXPECT_EQ(6, size) << "0 1 2 3 4 5, the far end counted in";

    // Let go of the map itself. The window is still in hand, and holding
    // the map up is the whole reason that true was passed for holdRef.
    asMap = nullptr;
    source = nullptr;

    size = -1;
    EXPECT_EQ(NOERROR, IMap::Probe(view)->GetSize(size));
    EXPECT_EQ(6, size) << "a window keeps what it looks on alive";
}

//-------------------------------------------------------------------------
// Walking a window.
//
// A window is a subset *seen through*, not a copy: everything it is asked
// has to be answered within the range it was given, and everything it gives
// back has to still belong to the map underneath.
//
// The four things a window is made of are the two ends and whether each is
// counted in. TreeMap asks for those ends in four different ways --
// GetCeilingEntry / GetHigherEntry for the near one, GetFloorEntry /
// GetLowerEntry for the far one -- and which of the pair applies flips
// round depending on whether that end is counted in. Getting one of the
// four backwards shows up as one element too many or too few at exactly one
// end, which is why the cases below stretch the window over ends that are
// really in the map and over ends that are past everything in it.
//-------------------------------------------------------------------------

static std::vector<Integer> WalkedKeys(
    /* [in] */ ISet* keys)
{
    std::vector<Integer> walked;
    AutoPtr<IIterator> it;
    keys->GetIterator(it);
    Boolean hasNext = false;
    it->HasNext(hasNext);
    while (hasNext) {
        AutoPtr<IInterface> key;
        it->Next(key);
        walked.push_back(CoreUtils::Unbox(IInteger::Probe(key)));
        it->HasNext(hasNext);
    }
    return walked;
}

static void ExpectWalkAndSize(
    /* [in] */ IMap* window,
    /* [in] */ std::vector<Integer> expected)
{
    AutoPtr<ISet> keys;
    window->GetKeySet(keys);
    EXPECT_EQ(expected, WalkedKeys(keys)) << "walking it";

    Integer size = -1;
    window->GetSize(size);
    EXPECT_EQ((Integer)expected.size(), size) << "how many are inside it";
}

TEST(TreeMapTest, AWindowIsWalkedOnlyWithinItsRange)
{
    AutoPtr<INavigableMap> source;
    CTreeMap::New(IID_INavigableMap, (IInterface**)&source);
    ASSERT_NE(nullptr, source.Get());

    AutoPtr<IMap> asMap = IMap::Probe(source);
    ASSERT_NE(nullptr, asMap.Get());
    for (Integer i = 0; i < 10; ++i) {
        ASSERT_EQ(NOERROR, asMap->Put(CoreUtils::Box(i), CoreUtils::Box(i)));
    }

    AutoPtr<INavigableMap> bothIn;
    ASSERT_EQ(NOERROR, source->SubMap(CoreUtils::Box(3), true,
            CoreUtils::Box(7), true, bothIn));
    ExpectWalkAndSize(IMap::Probe(bothIn), {3, 4, 5, 6, 7});

    AutoPtr<INavigableMap> bothOut;
    ASSERT_EQ(NOERROR, source->SubMap(CoreUtils::Box(3), false,
            CoreUtils::Box(7), false, bothOut));
    ExpectWalkAndSize(IMap::Probe(bothOut), {4, 5, 6});

    AutoPtr<INavigableMap> onlyNear;
    ASSERT_EQ(NOERROR, source->SubMap(CoreUtils::Box(3), true,
            CoreUtils::Box(7), false, onlyNear));
    ExpectWalkAndSize(IMap::Probe(onlyNear), {3, 4, 5, 6});

    AutoPtr<INavigableMap> onlyFar;
    ASSERT_EQ(NOERROR, source->SubMap(CoreUtils::Box(3), false,
            CoreUtils::Box(7), true, onlyFar));
    ExpectWalkAndSize(IMap::Probe(onlyFar), {4, 5, 6, 7});

    // Ends past everything they hold must answer the same as ends that are
    // really there: what matters is the range asked with, not where the map
    // happens to have something.
    AutoPtr<INavigableMap> beyond;
    ASSERT_EQ(NOERROR, source->SubMap(CoreUtils::Box(-4), true,
            CoreUtils::Box(40), true, beyond));
    ExpectWalkAndSize(IMap::Probe(beyond), {0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
}

//-------------------------------------------------------------------------
// A window with one end missing is walked to the very end of the map.
//
// headMap and tailMap hand over only one of the two ends; the other is no
// end at all. Marking "this side runs out with the map" cannot be done with
// a value, since no value lies outside every key, so TreeMap keeps nullptr
// for it inside itself -- the same nullptr it already uses there to mean
// unbounded. Walking that open side is not the path that knows where to
// stop, and these cases are the ones that take it.
//-------------------------------------------------------------------------

TEST(TreeMapTest, AWindowWithOneEndMissingIsWalkedToTheVeryEnd)
{
    AutoPtr<INavigableMap> source;
    CTreeMap::New(IID_INavigableMap, (IInterface**)&source);
    ASSERT_NE(nullptr, source.Get());

    AutoPtr<IMap> asMap = IMap::Probe(source);
    ASSERT_NE(nullptr, asMap.Get());
    for (Integer i = 0; i < 10; ++i) {
        ASSERT_EQ(NOERROR, asMap->Put(CoreUtils::Box(i), CoreUtils::Box(i)));
    }

    // Up to the last key, counting it in: there is nothing above that key
    // for the walk to stop on, so it has to run off the end of the map.
    AutoPtr<INavigableMap> toLast;
    ASSERT_EQ(NOERROR, source->HeadMap(CoreUtils::Box(9), true, toLast));
    ExpectWalkAndSize(IMap::Probe(toLast), {0, 1, 2, 3, 4, 5, 6, 7, 8, 9});

    // The same end, not counted in this time: now there is something to
    // stop on, and it is that very key.
    AutoPtr<INavigableMap> shortOfLast;
    ASSERT_EQ(NOERROR, source->HeadMap(CoreUtils::Box(9), false, shortOfLast));
    ExpectWalkAndSize(IMap::Probe(shortOfLast), {0, 1, 2, 3, 4, 5, 6, 7, 8});

    // An end past everything the map holds: nothing to stop on either.
    AutoPtr<INavigableMap> wayDown;
    ASSERT_EQ(NOERROR, source->HeadMap(CoreUtils::Box(40), true, wayDown));
    ExpectWalkAndSize(IMap::Probe(wayDown), {0, 1, 2, 3, 4, 5, 6, 7, 8, 9});

    // And the same on the near side: from before everything they have.
    AutoPtr<INavigableMap> beforeEverything;
    ASSERT_EQ(NOERROR, source->TailMap(CoreUtils::Box(-4), true,
            beforeEverything));
    ExpectWalkAndSize(IMap::Probe(beforeEverything),
            {0, 1, 2, 3, 4, 5, 6, 7, 8, 9});

    // Asked upwards first: the set of keys that knows it can be walked
    // either way says upwards unless asked otherwise. (Walking it the other
    // way is a different set -- descendingKeySet, which java/util/TreeMap
    // defines as descendingMap().navigableKeySet() -- and that is the next
    // case.)
    AutoPtr<INavigableSet> upwards;
    ASSERT_EQ(NOERROR, toLast->NavigableKeySet(upwards));
    ASSERT_NE(nullptr, upwards.Get());
    EXPECT_EQ(std::vector<Integer>({0, 1, 2, 3, 4, 5, 6, 7, 8, 9}),
            WalkedKeys(ISet::Probe(upwards)));

    // And downwards, which asks the map backwards from its far end and
    // stops at the near end instead of nowhere.
    AutoPtr<INavigableSet> backwards;
    ASSERT_EQ(NOERROR, toLast->DescendingKeySet(backwards));
    ASSERT_NE(nullptr, backwards.Get());
    EXPECT_EQ(std::vector<Integer>({9, 8, 7, 6, 5, 4, 3, 2, 1, 0}),
            WalkedKeys(ISet::Probe(backwards)));
}

//-------------------------------------------------------------------------
// A window with nothing inside it.
//
// Asking for subMap(5, true, 5, false) asks for what lies from 5 up to --
// but not quite -- 5. That is nothing, and nothing is not an error: the two
// ends are the wrong way round only when the far one comes strictly before
// the near one. What such a window owes afterwards is to answer empty to
// every way of asking, and to give nothing back rather than something from
// outside its range.
//-------------------------------------------------------------------------

TEST(TreeMapTest, AWindowWithNothingInsideItAnswersEmpty)
{
    AutoPtr<INavigableMap> source;
    CTreeMap::New(IID_INavigableMap, (IInterface**)&source);
    ASSERT_NE(nullptr, source.Get());

    AutoPtr<IMap> asMap = IMap::Probe(source);
    ASSERT_NE(nullptr, asMap.Get());
    for (Integer i = 0; i < 10; ++i) {
        ASSERT_EQ(NOERROR, asMap->Put(CoreUtils::Box(i), CoreUtils::Box(i)));
    }

    AutoPtr<INavigableMap> window;
    ASSERT_EQ(NOERROR, source->SubMap(CoreUtils::Box(5), true,
            CoreUtils::Box(5), false, window));
    ASSERT_NE(nullptr, window.Get());

    AutoPtr<IMap> asMap2 = IMap::Probe(window);
    ASSERT_NE(nullptr, asMap2.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, asMap2->GetSize(size));
    EXPECT_EQ(0, size) << "how many are inside it";

    Boolean isEmpty = false;
    EXPECT_EQ(NOERROR, asMap2->IsEmpty(isEmpty));
    EXPECT_TRUE(isEmpty);

    // Nothing to find: the nearest pair inside it does not exist, and that
    // is given back as nothing at all.
    AutoPtr<IMapEntry> entry;
    EXPECT_EQ(NOERROR, window->FirstEntry(entry));
    EXPECT_TRUE(nullptr == entry) << "the first pair in it";
    entry = nullptr;
    EXPECT_EQ(NOERROR, window->LastEntry(entry));
    EXPECT_TRUE(nullptr == entry) << "the last pair in it";

    // Nothing to name: asking for the nearest key inside it is refused,
    // which is not the same thing as being handed one.
    AutoPtr<IInterface> key;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            ISortedMap::Probe(window)->FirstKey(key));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION,
            ISortedMap::Probe(window)->LastKey(key));

    // Nothing to take out.
    entry = nullptr;
    EXPECT_EQ(NOERROR, window->PollFirstEntry(entry));
    EXPECT_TRUE(nullptr == entry) << "taking the first pair out of it";

    // Nothing to walk along.
    AutoPtr<ISet> keys;
    asMap2->GetKeySet(keys);
    EXPECT_TRUE(WalkedKeys(keys).empty()) << "walking it";

    // And none of that touched the map underneath.
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(10, size) << "the map itself is untouched";
}

//-------------------------------------------------------------------------
// Taking out of a window takes out of the map underneath.
//
// A window holds no pairs of its own: its first pair IS the map's nearest
// pair that lies inside the range. So taking it out has to take that pair
// out of the map -- and only that one. The map's own first pair may lie
// outside the range altogether, and must stay.
//-------------------------------------------------------------------------

TEST(TreeMapTest, TakingOutOfAWindowTakesOutOfTheMapWhatTheWindowHolds)
{
    AutoPtr<INavigableMap> source;
    CTreeMap::New(IID_INavigableMap, (IInterface**)&source);
    ASSERT_NE(nullptr, source.Get());

    AutoPtr<IMap> asMap = IMap::Probe(source);
    ASSERT_NE(nullptr, asMap.Get());
    for (Integer i = 0; i < 10; ++i) {
        ASSERT_EQ(NOERROR, asMap->Put(CoreUtils::Box(i), CoreUtils::Box(i)));
    }

    AutoPtr<INavigableMap> window;
    ASSERT_EQ(NOERROR, source->SubMap(CoreUtils::Box(3), true,
            CoreUtils::Box(7), true, window));
    ASSERT_NE(nullptr, window.Get());

    // The nearest pair this window holds is 3 -- not the map's own first
    // pair, that being 0.
    AutoPtr<IMapEntry> taken;
    EXPECT_EQ(NOERROR, window->PollFirstEntry(taken));
    ASSERT_NE(nullptr, taken.Get());
    AutoPtr<IInterface> takenKey;
    taken->GetKey(takenKey);
    EXPECT_EQ(3, CoreUtils::Unbox(IInteger::Probe(takenKey)))
            << "what it gave back";

    Integer size = -1;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(9, size) << "the map underneath gave it up too";

    Boolean contained = true;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(CoreUtils::Box(3), contained));
    EXPECT_FALSE(contained) << "3 is gone from the map";
    contained = false;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(CoreUtils::Box(0), contained));
    EXPECT_TRUE(contained) << "0 was outside the window and is still there";

    // The far end likewise: 7 is the window's last, not the map's, which
    // still runs to 9.
    taken = nullptr;
    EXPECT_EQ(NOERROR, window->PollLastEntry(taken));
    ASSERT_NE(nullptr, taken.Get());
    taken->GetKey(takenKey);
    EXPECT_EQ(7, CoreUtils::Unbox(IInteger::Probe(takenKey)))
            << "what it gave back from the far end";

    contained = true;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(CoreUtils::Box(7), contained));
    EXPECT_FALSE(contained) << "7 is gone from the map";
    contained = false;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(CoreUtils::Box(9), contained));
    EXPECT_TRUE(contained) << "9 was outside the window and is still there";

    // The window itself has closed in by both ends it lost.
    ExpectWalkAndSize(IMap::Probe(window), {4, 5, 6});
}


//-----------------------------------------------------------------------------
// The test below is carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/TreeMapTest.java
//-----------------------------------------------------------------------------

/**
 * TreeMapTest.MockComparatorNullTolerable: nothing is a key it knows how to
 * compare, and it sorts before every other key.
 */
class NullTolerableComparator
    : public Object
    , public IComparator
{
public:
    COMO_INTERFACE_DECL();

    ECode Compare(
        /* [in] */ IInterface* o1,
        /* [in] */ IInterface* o2,
        /* [out] */ Integer& cmp) override
    {
        if (o1 == o2) {
            cmp = 0;
            return NOERROR;
        }
        if (nullptr == o1) {
            cmp = -1;
            return NOERROR;
        }
        if (nullptr == o2) {
            cmp = 1;
            return NOERROR;
        }
        String s1, s2;
        ICharSequence::Probe(o1)->ToString(s1);
        ICharSequence::Probe(o2)->ToString(s2);
        cmp = strcmp(s1.string(), s2.string());
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& isEqual) override
    {
        isEqual = IComparator::Probe(obj) == static_cast<IComparator*>(this);
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(NullTolerableComparator, Object, IComparator);

/**
 * Android TreeMapTest.test_subMap_NullTolerableComparator: a map that is told
 * apart by a comparator which can compare a key that is nothing holds such a
 * key, and it can be looked at through a window one of whose ends is that
 * key - whether an end is a key the map can be asked about is for the
 * comparator to say, not for the map to decide on its own.
 */
TEST(TreeMapTest, AWindowAskedForAKindOfKeyTheComparatorCanCompare)
{
    AutoPtr<IComparator> comparator = new NullTolerableComparator();

    AutoPtr<IMap> map;
    EXPECT_EQ(NOERROR, CTreeMap::New(comparator, IID_IMap, (IInterface**)&map));
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<INavigableMap> navMap = INavigableMap::Probe(map);
    ASSERT_NE(nullptr, navMap.Get());

    EXPECT_EQ(NOERROR, map->Put(BoxStr(String("key1")),
            BoxStr(String("value1"))));
    EXPECT_EQ(NOERROR, map->Put(nullptr, BoxStr(String("value2"))));

    AutoPtr<INavigableMap> window;
    EXPECT_EQ(NOERROR, navMap->SubMap(nullptr, true,
            BoxStr(String("key1")), true, window));
    ASSERT_NE(nullptr, window.Get()) << "an end that is nothing is one the"
            << " comparator can compare";

    AutoPtr<IMap> windowAsMap = IMap::Probe(window);
    ASSERT_NE(nullptr, windowAsMap.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, windowAsMap->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, windowAsMap->Get(BoxStr(String("key1")), value));
    EXPECT_STREQ("value1", UnboxStr(value).string());
    value = nullptr;
    EXPECT_EQ(NOERROR, windowAsMap->Get(nullptr, value));
    EXPECT_STREQ("value2", UnboxStr(value).string());

    // What is put in the map afterwards is seen in the window, as it is in
    // any other window: it is a way of looking at the map.
    EXPECT_EQ(NOERROR, map->Put(BoxStr(String("key0")),
            BoxStr(String("value3"))));
    EXPECT_EQ(NOERROR, map->Put(BoxStr(String("key3")),
            BoxStr(String("value4"))));
    EXPECT_EQ(NOERROR, map->Put(BoxStr(String("key4")),
            BoxStr(String("value5"))));
    EXPECT_EQ(NOERROR, map->Put(BoxStr(String("key5")),
            BoxStr(String("value6"))));
    EXPECT_EQ(NOERROR, map->Put(BoxStr(String("key6")),
            BoxStr(String("value7"))));
    EXPECT_EQ(NOERROR, windowAsMap->GetSize(size));
    EXPECT_EQ(3, size);

    // The end that is nothing can be left out of it too.
    AutoPtr<INavigableMap> narrower;
    EXPECT_EQ(NOERROR, navMap->SubMap(nullptr, false,
            BoxStr(String("key1")), true, narrower));
    ASSERT_NE(nullptr, narrower.Get());
    EXPECT_EQ(NOERROR, IMap::Probe(narrower)->GetSize(size));
    EXPECT_EQ(2, size);

    // And it is an end the map can be cut at on its own: everything up to
    // nothing is the pair that nothing is the key of.
    AutoPtr<INavigableMap> head;
    EXPECT_EQ(NOERROR, navMap->HeadMap(nullptr, true, head));
    ASSERT_NE(nullptr, head.Get());
    EXPECT_EQ(NOERROR, IMap::Probe(head)->GetSize(size));
    EXPECT_EQ(1, size);

    // A map that is told apart by nothing but the keys themselves is another
    // matter: there is nothing there to compare, so an end that is nothing is
    // refused, the way java/util/TreeMap.java refuses it.
    AutoPtr<IMap> natural;
    EXPECT_EQ(NOERROR, CTreeMap::New(IID_IMap, (IInterface**)&natural));
    ASSERT_NE(nullptr, natural.Get());
    AutoPtr<INavigableMap> naturalNav = INavigableMap::Probe(natural);
    ASSERT_NE(nullptr, naturalNav.Get());

    AutoPtr<INavigableMap> refused;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, naturalNav->SubMap(nullptr, true,
            BoxStr(String("key1")), true, refused));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            naturalNav->HeadMap(nullptr, true, refused));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
            naturalNav->TailMap(nullptr, true, refused));
}

//--------------------------------------------------------------------------
// Carried over from harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/TreeMapTest.java
//
// test_comparator, test_containsValueLjava_lang_Object,
// test_subMapLjava_lang_ObjectZLjava_lang_ObjectZ,
// test_headMapLjava_lang_ObjectZL, test_tailMapLjava_lang_ObjectZL,
// test_descendingMap_subMap, test_equals, test_empty_subMap,
// test_entrySet_contains, test_iterator_next_,
//
// Not carried over: test_remove_throwsWhenNotComparable (the reason is
// written out at the end of this file).
//
// Every expectation was read off a JDK on this machine
// (/home/xilong/hd8t/tmp/jprobe/Tm), not from the Android cases: several of
// those are one-line assertions that a great many wrong answers satisfy.
//--------------------------------------------------------------------------

/** A map holding A..E, each with its own letter in lower case as its value. */
static AutoPtr<IMap> NewMapOfFiveLetters()
{
    AutoPtr<IMap> map;
    EXPECT_EQ(NOERROR, CTreeMap::New(IID_IMap, (IInterface**)&map));
    if (nullptr == map) {
        return map;
    }

    static const char* LETTERS[] = { "A", "B", "C", "D", "E" };
    for (Integer i = 0; i < 5; i++) {
        String upper(LETTERS[i]);
        String lower = String(LETTERS[i]);
        EXPECT_EQ(NOERROR, map->Put(CoreUtils::Box(upper),
                                    CoreUtils::Box(lower.ToLowerCase())));
    }
    return map;
}

/** The keys a map or a window of one holds, in the order it walks them. */
static String KeysJoinedOf(
    /* [in] */ IMap* map)
{
    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, keys->GetIterator(it));

    String joined;
    Boolean more;
    AutoPtr<IInterface> obj;
    while (it->HasNext(more), more) {
        EXPECT_EQ(NOERROR, it->Next(obj));
        joined += CoreUtils::Unbox(ICharSequence::Probe(obj));
    }
    return joined;
}

/**
 * A map made without being given a way to compare its keys has none: what
 * it compares with is the order the keys keep of themselves (test_comparator).
 */
TEST(TreeMapTest, WhatAMapMadeWithoutAWayToCompareComparesWith)
{
    AutoPtr<IMap> map;
    ASSERT_EQ(NOERROR, CTreeMap::New(IID_IMap, (IInterface**)&map));
    ASSERT_NE(nullptr, map.Get());
    EXPECT_EQ(NOERROR, map->Put(CoreUtils::Box(String("A")),
                                CoreUtils::Box(String("a"))));

    AutoPtr<IComparator> comparator;
    AutoPtr<ISortedMap> sorted = ISortedMap::Probe(map);
    ASSERT_NE(nullptr, sorted.Get());
    EXPECT_EQ(NOERROR, sorted->Comparator(comparator));
    // Nothing is what a JDK answers for the order the keys keep themselves.
    EXPECT_TRUE(nullptr == comparator.Get());
}

/** Whether a map holds a value, and what it says of nothing (test_containsValue). */
TEST(TreeMapTest, WhetherAMapHoldsAValue)
{
    AutoPtr<IMap> map = NewMapOfFiveLetters();
    ASSERT_NE(nullptr, map.Get());

    Boolean holds;
    EXPECT_EQ(NOERROR, map->ContainsValue(CoreUtils::Box(String("a")), holds));
    EXPECT_TRUE(holds);
    EXPECT_EQ(NOERROR, map->ContainsValue(CoreUtils::Box(String("e")), holds));
    EXPECT_TRUE(holds);

    EXPECT_EQ(NOERROR, map->ContainsValue(CoreUtils::Box(String("zz")), holds));
    EXPECT_FALSE(holds);

    // A value of nothing is not held, and asking is not an error: this map
    // keeps no value of that kind, so the answer is plainly 'no'.
    EXPECT_EQ(NOERROR, map->ContainsValue(nullptr, holds));
    EXPECT_FALSE(holds);
}

/**
 * Either end of a range may be asked for as one that is inside it or as one
 * that is outside it (the four flag combinations, and the two windows with
 * one end missing).
 */
TEST(TreeMapTest, EitherEndOfARangeMayBeAskedForAsInsideItOrOutsideIt)
{
    AutoPtr<IMap> map = NewMapOfFiveLetters();
    ASSERT_NE(nullptr, map.Get());
    AutoPtr<INavigableMap> navigable = INavigableMap::Probe(map);
    ASSERT_NE(nullptr, navigable.Get());

    AutoPtr<INavigableMap> window;
    // Neither end inside: only C is left between them.
    EXPECT_EQ(NOERROR, navigable->SubMap(CoreUtils::Box(String("B")), false,
            CoreUtils::Box(String("D")), false, window));
    EXPECT_STREQ("C", KeysJoinedOf(IMap::Probe(window)).string());

    EXPECT_EQ(NOERROR, navigable->SubMap(CoreUtils::Box(String("B")), true,
            CoreUtils::Box(String("D")), true, window));
    EXPECT_STREQ("BCD", KeysJoinedOf(IMap::Probe(window)).string());

    EXPECT_EQ(NOERROR, navigable->SubMap(CoreUtils::Box(String("B")), true,
            CoreUtils::Box(String("D")), false, window));
    EXPECT_STREQ("BC", KeysJoinedOf(IMap::Probe(window)).string());

    EXPECT_EQ(NOERROR, navigable->SubMap(CoreUtils::Box(String("B")), false,
            CoreUtils::Box(String("D")), true, window));
    EXPECT_STREQ("CD", KeysJoinedOf(IMap::Probe(window)).string());

    EXPECT_EQ(NOERROR, navigable->HeadMap(CoreUtils::Box(String("C")), true,
            window));
    EXPECT_STREQ("ABC", KeysJoinedOf(IMap::Probe(window)).string());

    EXPECT_EQ(NOERROR, navigable->TailMap(CoreUtils::Box(String("C")), true,
            window));
    EXPECT_STREQ("CDE", KeysJoinedOf(IMap::Probe(window)).string());
}

/**
 * A window of the map walked down is a range in the order of that walk: the
 * end it starts from is the one that comes first going down
 * (test_descendingMap_subMap).
 */
TEST(TreeMapTest, AWindowOfTheMapWalkedDownIsARangeInThatOrder)
{
    AutoPtr<IMap> map = NewMapOfFiveLetters();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<INavigableMap> down;
    AutoPtr<INavigableMap> navigable = INavigableMap::Probe(map);
    ASSERT_NE(nullptr, navigable.Get());
    EXPECT_EQ(NOERROR, navigable->DescendingMap(down));
    ASSERT_NE(nullptr, down.Get());
    EXPECT_STREQ("EDCBA", KeysJoinedOf(IMap::Probe(down)).string());

    AutoPtr<INavigableMap> window;
    EXPECT_EQ(NOERROR, down->SubMap(CoreUtils::Box(String("E")), false,
            CoreUtils::Box(String("C")), false, window));
    EXPECT_STREQ("D", KeysJoinedOf(IMap::Probe(window)).string());

    EXPECT_EQ(NOERROR, down->SubMap(CoreUtils::Box(String("E")), true,
            CoreUtils::Box(String("C")), false, window));
    EXPECT_STREQ("ED", KeysJoinedOf(IMap::Probe(window)).string());

    EXPECT_EQ(NOERROR, down->SubMap(CoreUtils::Box(String("E")), false,
            CoreUtils::Box(String("C")), true, window));
    EXPECT_STREQ("DC", KeysJoinedOf(IMap::Probe(window)).string());

    EXPECT_EQ(NOERROR, down->SubMap(CoreUtils::Box(String("E")), true,
            CoreUtils::Box(String("C")), true, window));
    EXPECT_STREQ("EDC", KeysJoinedOf(IMap::Probe(window)).string());

    // The front of the walk down is the far end of the map: everything that
    // comes down before C is D and E.
    EXPECT_EQ(NOERROR, down->HeadMap(CoreUtils::Box(String("C")), false,
            window));
    EXPECT_STREQ("ED", KeysJoinedOf(IMap::Probe(window)).string());

    // A range that runs the other way is refused, whichever way the map is
    // walked: going down, C comes after E.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            down->SubMap(CoreUtils::Box(String("C")), false,
                    CoreUtils::Box(String("E")), false, window));
}

/** Whether two maps are the same in what they hold (test_equals). */
TEST(TreeMapTest, WhetherTwoMapsAreTheSameInWhatTheyHold)
{
    AutoPtr<IMap> map = NewMapOfFiveLetters();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<IMap> same = NewMapOfFiveLetters();
    ASSERT_NE(nullptr, same.Get());
    Boolean equal;
    EXPECT_EQ(NOERROR, map->Equals(same, equal));
    EXPECT_TRUE(equal);

    // One pair with another value, and they are not the same map.
    AutoPtr<IMap> other = NewMapOfFiveLetters();
    ASSERT_NE(nullptr, other.Get());
    EXPECT_EQ(NOERROR, other->Put(CoreUtils::Box(String("E")),
                                  CoreUtils::Box(String("x"))));
    EXPECT_EQ(NOERROR, map->Equals(other, equal));
    EXPECT_FALSE(equal);

    // What the other map is does not come into it, only what it holds.
    AutoPtr<IMap> hashed;
    EXPECT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&hashed));
    ASSERT_NE(nullptr, hashed.Get());
    static const char* LETTERS[] = { "A", "B", "C", "D", "E" };
    for (Integer i = 0; i < 5; i++) {
        String key(LETTERS[i]);
        EXPECT_EQ(NOERROR, hashed->Put(CoreUtils::Box(key),
                CoreUtils::Box(String(LETTERS[i]).ToLowerCase())));
    }
    EXPECT_EQ(NOERROR, map->Equals(hashed, equal));
    EXPECT_TRUE(equal);
}

/**
 * A window with nothing inside it: it holds nothing, and asking either of
 * its ends is refused (test_empty_subMap).
 */
TEST(TreeMapTest, AWindowWithNothingInsideItAskedForItsEnds)
{
    AutoPtr<IMap> map = NewMapOfFiveLetters();
    ASSERT_NE(nullptr, map.Get());
    AutoPtr<ISortedMap> sorted = ISortedMap::Probe(map);
    ASSERT_NE(nullptr, sorted.Get());

    AutoPtr<ISortedMap> window;
    EXPECT_EQ(NOERROR, sorted->SubMap(CoreUtils::Box(String("C")),
            CoreUtils::Box(String("C")), window));
    ASSERT_NE(nullptr, window.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, IMap::Probe(window)->GetSize(size));
    EXPECT_EQ(0, size);

    Boolean empty;
    EXPECT_EQ(NOERROR, IMap::Probe(window)->IsEmpty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<IInterface> key;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, window->FirstKey(key));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, window->LastKey(key));
}

/** Whether the pairs of a map hold one of them (test_entrySet_contains). */
TEST(TreeMapTest, WhetherThePairsOfAMapHoldOneOfThem)
{
    AutoPtr<IMap> map = NewMapOfFiveLetters();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    AutoPtr<IMapEntry> pair;
    EXPECT_EQ(NOERROR, CSimpleEntry::New(CoreUtils::Box(String("A")),
            CoreUtils::Box(String("a")), IID_IMapEntry, (IInterface**)&pair));
    ASSERT_NE(nullptr, pair.Get());

    Boolean holds;
    EXPECT_EQ(NOERROR, entries->Contains(pair, holds));
    EXPECT_TRUE(holds);

    // The same key with another value is not one of the pairs.
    AutoPtr<IMapEntry> otherPair;
    EXPECT_EQ(NOERROR, CSimpleEntry::New(CoreUtils::Box(String("A")),
            CoreUtils::Box(String("z")), IID_IMapEntry,
            (IInterface**)&otherPair));
    ASSERT_NE(nullptr, otherPair.Get());
    EXPECT_EQ(NOERROR, entries->Contains(otherPair, holds));
    EXPECT_FALSE(holds);
}

/**
 * Taking pairs out of the set of them without asking whether they were there.
 * java's `Set.remove(pair)` answers a boolean; a caller that does not want it
 * passes nothing, and the answer being dropped must not change what happens:
 * a pair that is not there leaves the map alone, a pair that is there is
 * dropped.  The empty entry the map answers for a pair it does not hold used
 * to be read through by that very caller.
 */
TEST(TreeMapTest, TakingOutPairsNobodyAsksAboutLeavesTheMapAsItWas)
{
    AutoPtr<IMap> map = NewMapOfFiveLetters();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    // The key is there, the value is another one: nothing is taken out.
    EXPECT_EQ(NOERROR, entries->Remove(NewEntry(CoreUtils::Box(String("A")),
            CoreUtils::Box(String("x")))));
    // The key is not there at all: the map answers no pair, and that is not a
    // pair to read through.
    EXPECT_EQ(NOERROR, entries->Remove(NewEntry(CoreUtils::Box(String("Z")),
            CoreUtils::Box(String("z")))));
    // Not a pair at all: nothing is taken out either.
    EXPECT_EQ(NOERROR, entries->Remove(CoreUtils::Box(String("A"))));
    // Nothing at all: the set answers null for it, as java does.
    EXPECT_EQ(NOERROR, entries->Remove(nullptr));

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(5, size);

    // The pair itself is taken out, and nobody has to ask to get that.
    EXPECT_EQ(NOERROR, entries->Remove(NewEntry(CoreUtils::Box(String("A")),
            CoreUtils::Box(String("a")))));
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(4, size);

    Boolean holds = true;
    EXPECT_EQ(NOERROR, map->ContainsKey(CoreUtils::Box(String("A")), holds));
    EXPECT_FALSE(holds);
}

/** A walk asked for a part past the last one (test_iterator_next_). */
TEST(TreeMapTest, AWalkAskedForAPartPastTheLastOne)
{
    AutoPtr<IMap> map = NewMapOfFiveLetters();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, keys->GetIterator(it));

    Boolean more;
    AutoPtr<IInterface> obj;
    Integer walked = 0;
    while (it->HasNext(more), more) {
        EXPECT_EQ(NOERROR, it->Next(obj));
        walked++;
    }
    EXPECT_EQ(5, walked);

    // There is no part past the last one, and asking is an error rather
    // than an answer of nothing.
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));
}


int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
//--------------------------------------------------------------------------
// Not carried over, and why:
//
// test_remove_throwsWhenNotComparable — a JDK answers ClassCastException
// when a key is asked about that cannot be compared with the keys the map
// holds (java.util.TreeMap compares, and comparing an Integer with a String
// is what cannot be done). This map cannot say so, because what it compares
// with is the order the keys keep of themselves, and a wrapper's CompareTo
// does not refuse an object of another kind: it answers a comparison
// instead. That is the cross-cutting difference recorded in
// docs/libcore/android_tests_migration.md §8.1, which is for the project to
// settle rather than for one test to paper over — so the case is not
// written here, and not written as a passing test of the wrong answer
// either.
//--------------------------------------------------------------------------

//--------------------------------------------------------------------------
// Not carried over, and why:
//
// test_remove_throwsWhenNotComparable — a JDK answers ClassCastException
// when a key is asked about that cannot be compared with the keys the map
// holds: java.util.TreeMap compares, and comparing a number with a letter is
// what cannot be done. This map cannot say so, because what it compares with
// is the order the keys keep of themselves, and a wrapper's CompareTo does
// not refuse an object of another kind — it answers a comparison instead.
// That is the cross-cutting difference recorded in
// docs/libcore/android_tests_migration.md §8.1, which is for the project to
// settle rather than for one test to paper over, so the case is not written
// here; and it is not written as a passing test of the wrong answer either.
//--------------------------------------------------------------------------

/* Batch 35: value-for-value against Android's java.util.TreeMap.
   Oracle: and15/java/util/{TreeMap,AbstractMap,AbstractSet,
   AbstractCollection}.java (package renamed + "import java.util.*;",
   the same base as the batch-34 TreeSet one); probe TM35.java gave
   9542 rows. Generated by /home/xilong/hd8t/tmp/append_tm.py -
   do not edit by hand. */
#include <cstdlib>

using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::IID_ITreeMap;

namespace {

/** An ECode -> the name java gives it. */
static String NameOf(
    /* [in] */ ECode ec);

/**
 * String::ValueOf only takes a Char or an Array<Char>: hand it an
 * Integer and it silently reads the number as a code point - 0
 * comes out as an empty string, 3 as an invisible control
 * character. Numbers always go through Format.
 */
static String SayInt(
    /* [in] */ Integer v)
{
    return String::Format("%d", v);
}

static String SayLong(
    /* [in] */ Long v)
{
    return String::Format("%lld", v);
}

/** One key or value out of "1,2,3", or "~" (not there). */
static AutoPtr<IInterface> BoxFromToken(
    /* [in] */ const char* tok)
{
    if (strcmp(tok, "~") == 0) {
        return nullptr;
    }
    return CoreUtils::Box((Integer) atoi(tok));
}

/**
 * An end written as "K" or "K,true"/"K,false": the key of it, and whether
 * the end itself is inside.  A tail with no flag says "true" for both.
 */
static AutoPtr<IInterface> TheEndOf(
    /* [in] */ const String& tail)
{
    Integer c = tail.LastIndexOf(',');
    if (c < 0) {
        return BoxFromToken(tail.string());
    }
    return BoxFromToken(tail.Substring(0, c).string());
}

static Boolean InclusiveEndOf(
    /* [in] */ const String& tail,
    /* [in] */ Boolean whenThereIsNoFlag)
{
    Integer c = tail.LastIndexOf(',');
    if (c < 0) {
        return whenThereIsNoFlag;
    }
    return tail.Substring(c + 1).Equals(String("true"));
}

/** A boxed integer written out; "~" when it is not there. */
static String SayBoxed(
    /* [in] */ IInterface* o)
{
    if (o == nullptr) {
        return String("~");
    }
    return SayInt(CoreUtils::Unbox(IInteger::Probe(o)));
}

/** One pair written as "k=v". */
static String SayEntry(
    /* [in] */ IMapEntry* e)
{
    if (e == nullptr) {
        return String("~");
    }
    AutoPtr<IInterface> k;
    AutoPtr<IInterface> v;
    if (FAILED(e->GetKey(k))) {
        return String("!EntryFailure");
    }
    if (FAILED(e->GetValue(v))) {
        return String("!EntryFailure");
    }
    String out = SayBoxed(k);
    out = out + String("=");
    out = out + SayBoxed(v);
    return out;
}

/**
 * "1=101,2=102" builds a map; when only keys are written
 * ("1,2,3") the value is made up as "key + 100".
 * "~" is the map that is not there itself.
 */
static ECode MapOf(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<IMap>& out)
{
    if (strcmp(spec, "~") == 0) {
        out = nullptr;
        return NOERROR;
    }
    AutoPtr<IMap> m;
    FAIL_RETURN(CHashMap::New(IID_IMap, (IInterface**)&m));
    if (spec[0] != 0) {
        AutoPtr<IMap> pm = IMap::Probe(m);
        for (const char* p = spec; ; ) {
            const char* q = strchr(p, ',');
            Integer len = q ? (Integer)(q - p) : (Integer)strlen(p);
            char buf[32];
            if (len >= (Integer)sizeof(buf)) {
                len = (Integer)sizeof(buf) - 1;
            }
            memcpy(buf, p, len);
            buf[len] = 0;
            const char* eq = strchr(buf, '=');
            AutoPtr<IInterface> k;
            AutoPtr<IInterface> v;
            if (eq == nullptr) {
                k = BoxFromToken(buf);
                v = k == nullptr ? nullptr
                        : CoreUtils::Box(CoreUtils::Unbox(IInteger::Probe(k)) + 100);
            } else {
                char kb[32];
                Integer kl = (Integer)(eq - buf);
                memcpy(kb, buf, kl);
                kb[kl] = 0;
                k = BoxFromToken(kb);
                v = BoxFromToken(eq + 1);
            }
            FAIL_RETURN(pm->Put(k, v));
            if (!q) {
                break;
            }
            p = q + 1;
        }
    }
    out = m;
    return NOERROR;
}

struct State {
    AutoPtr<ITreeMap> map;
    AutoPtr<INavigableMap> view;
};

/** One op applied to t (the whole map or one of its windows).
    Returns "" when it went through, "!Xxx" when refused, and
    otherwise what it handed back. */
static String DoOp(
    /* [in] */ IInterface* t,
    /* [in] */ const char* op)
{
    if (t == nullptr) {
        return String("");
    }
    IMap* m = IMap::Probe(t);
    INavigableMap* n = INavigableMap::Probe(t);
    const char* colon = strchr(op, ':');
    String tag = colon ? String(op, (Integer)(colon - op)) : String(op);
    String tail = colon ? String(colon + 1) : String("");
    if (tag.Equals(String("p"))) {
        AutoPtr<IInterface> k = BoxFromToken(tail.string());
        AutoPtr<IInterface> v = k == nullptr ? nullptr
                : CoreUtils::Box(CoreUtils::Unbox(IInteger::Probe(k)) + 100);
        AutoPtr<IInterface> prev;
        ECode ec = m->Put(k, v, &prev);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(prev);
    }
    if (tag.Equals(String("pv"))) {
        Integer eq = tail.LastIndexOf('=');
        AutoPtr<IInterface> k = BoxFromToken(tail.Substring(0, eq).string());
        AutoPtr<IInterface> v = BoxFromToken(tail.Substring(eq + 1).string());
        AutoPtr<IInterface> prev;
        ECode ec = m->Put(k, v, &prev);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(prev);
    }
    if (tag.Equals(String("pa"))) {
        AutoPtr<IInterface> k = BoxFromToken(tail.string());
        AutoPtr<IInterface> v = k == nullptr ? nullptr
                : CoreUtils::Box(CoreUtils::Unbox(IInteger::Probe(k)) + 100);
        AutoPtr<IInterface> prev;
        ECode ec = m->PutIfAbsent(k, v, &prev);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(prev);
    }
    if (tag.Equals(String("rm"))) {
        AutoPtr<IInterface> k = BoxFromToken(tail.string());
        AutoPtr<IInterface> prev;
        ECode ec = m->Remove(k, &prev);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(prev);
    }
    if (tag.Equals(String("pal"))) {
        AutoPtr<IMap> src;
        ECode ec = MapOf(tail.string(), src);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        if (src.Get() == nullptr) {
            return String("!NullPointerException");
        }
        ec = m->PutAll(IMap::Probe(src));
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String("done");
    }
    if (tag.Equals(String("cl"))) {
        ECode ec = m->Clear();
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String("done");
    }
    if (tag.Equals(String("vrm"))) {
        AutoPtr<ICollection> vs;
        ECode ec = m->GetValues(vs);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        Boolean r = false;
        ec = vs->Remove(BoxFromToken(tail.string()), &r);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    if (tag.Equals(String("pfe"))) {
        AutoPtr<IMapEntry> e;
        ECode ec = n->PollFirstEntry(e);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayEntry(e);
    }
    if (tag.Equals(String("ple"))) {
        AutoPtr<IMapEntry> e;
        ECode ec = n->PollLastEntry(e);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayEntry(e);
    }
    return String("");
}

/** Walks a spec over a freshly built map. "" all the way; "!Xxx"
    means some op was refused on the way. */
static String Walk(
    /* [in] */ const char* spec,
    /* [out] */ State& st)
{
    st.map = nullptr;
    st.view = nullptr;
    String s = String(spec);
    Integer len = s.GetLength();
    Integer i = 0;
    while (i < len) {
        Integer end = i;
        while (end < len && s.GetChar(end) != ';') end++;
        String one = s.Substring(i, end);
        if (one.GetLength() > 0) {
            Integer colon = one.IndexOf(':');
            String tag = colon < 0 ? one : one.Substring(0, colon);
            String tail = colon < 0 ? String("") : one.Substring(colon + 1);
            if (tag.Equals(String("new"))) {
                AutoPtr<ITreeMap> ts;
                ECode ecNew = CTreeMap::New(IID_ITreeMap, (IInterface**)&ts);
                if (FAILED(ecNew)) {
                    return String("!IllegalStateException");
                }
                st.map = ts;
            } else if (tag.Equals(String("col"))) {
                AutoPtr<ITreeMap> ts;
                ECode ecNew = CTreeMap::New(IID_ITreeMap, (IInterface**)&ts);
                if (FAILED(ecNew)) {
                    return String("!IllegalStateException");
                }
                AutoPtr<IMap> src;
                ECode ec = MapOf(tail.string(), src);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
                if (src.Get() == nullptr) {
                    return String("!NullPointerException");
                }
                ec = IMap::Probe(ts.Get())->PutAll(IMap::Probe(src));
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
                st.map = ts;
            } else if (tag.Equals(String("mk")) || tag.Equals(String("mkv"))) {
                if (st.map.Get() == nullptr) {
                    return String("!IllegalStateException");
                }
                // A window of a window is cut from the window the spec stands
                // on ("mkv"); "mk" always starts again from the whole map.
                IInterface* base = (tag.Equals(String("mkv")) &&
                        st.view.Get() != nullptr) ?
                        (IInterface*) st.view.Get() : (IInterface*) st.map.Get();
                AutoPtr<INavigableMap> ns = INavigableMap::Probe(base);
                ECode ec = NOERROR;
                if (tail.StartsWith(String("hm:"))) {
                    String p = tail.Substring(3);
                    Integer c = p.LastIndexOf(',');
                    if (c < 0) {
                        AutoPtr<IInterface> v = BoxFromToken(p.string());
                        AutoPtr<ISortedMap> sm;
                        ec = ISortedMap::Probe(base)->HeadMap(v, sm);
                        st.view = INavigableMap::Probe(sm);
                    } else {
                        AutoPtr<IInterface> v =
                                BoxFromToken(p.Substring(0, c).string());
                        Boolean inc = strcmp(p.Substring(c + 1).string(),
                                "true") == 0;
                        ec = ns->HeadMap(v, inc, st.view);
                    }
                } else if (tail.StartsWith(String("tm:"))) {
                    String p = tail.Substring(3);
                    Integer c = p.LastIndexOf(',');
                    if (c < 0) {
                        AutoPtr<IInterface> v = BoxFromToken(p.string());
                        AutoPtr<ISortedMap> sm;
                        ec = ISortedMap::Probe(base)->TailMap(v, sm);
                        st.view = INavigableMap::Probe(sm);
                    } else {
                        AutoPtr<IInterface> v =
                                BoxFromToken(p.Substring(0, c).string());
                        Boolean inc = strcmp(p.Substring(c + 1).string(),
                                "true") == 0;
                        ec = ns->TailMap(v, inc, st.view);
                    }
                } else if (tail.StartsWith(String("sm:"))) {
                    String p = tail.Substring(3);
                    Integer q = p.IndexOf(',');
                    Integer q2 = q < 0 ? -1 : p.IndexOf(',', q + 1);
                    if (q2 < 0) {
                        AutoPtr<IInterface> v0 =
                                BoxFromToken(p.Substring(0, q).string());
                        AutoPtr<IInterface> v1 =
                                BoxFromToken(p.Substring(q + 1).string());
                        AutoPtr<ISortedMap> sm;
                        ec = ISortedMap::Probe(base)->SubMap(v0, v1, sm);
                        st.view = INavigableMap::Probe(sm);
                    } else {
                        AutoPtr<IInterface> v0 =
                                BoxFromToken(p.Substring(0, q).string());
                        String mid = p.Substring(q + 1, q2);
                        String rest = p.Substring(q2 + 1);
                        Integer r = rest.IndexOf(',');
                        Boolean fi = strcmp(mid.string(), "true") == 0;
                        Boolean ti = strcmp(rest.Substring(r + 1).string(),
                                "true") == 0;
                        AutoPtr<IInterface> v1 =
                                BoxFromToken(rest.Substring(0, r).string());
                        ec = ns->SubMap(v0, fi, v1, ti, st.view);
                    }
                } else if (tail.Equals(String("dm"))) {
                    ec = ns->DescendingMap(st.view);
                }
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else if (tag.Equals(String("vo"))) {
                IInterface* which = st.view.Get() != nullptr ?
                        (IInterface*) st.view.Get() :
                        (IInterface*) st.map.Get();
                String r = DoOp(which, tail.string());
                if (r.StartsWith(String("!"))) {
                    return r;
                }
            } else if (tag.Equals(String("do"))) {
                IInterface* which = st.view.Get() != nullptr ?
                        (IInterface*) st.view.Get() :
                        (IInterface*) st.map.Get();
                String r = DoOp(which, tail.string());
                if (r.StartsWith(String("!"))) {
                    return r;
                }
            } else {
                String r = DoOp((IInterface*) st.map.Get(), one.string());
                if (r.StartsWith(String("!"))) {
                    return r;
                }
            }
        }
        i = end < len ? end + 1 : len;
    }
    return String("");
}

/** Writes a set / collection out as text. */
static String SayCollection(
    /* [in] */ IInterface* o)
{
    if (o == nullptr) {
        return String("~");
    }
    return Object::ToString(o);
}

/** Walks the entry set, asking each pair for its key and value. */
static String SayEntries(
    /* [in] */ IMap* m)
{
    AutoPtr<ISet> es;
    if (FAILED(m->GetEntrySet(es))) {
        return String("!EntrySetFailure");
    }
    AutoPtr<IIterator> it;
    if (FAILED(es->GetIterator(it))) {
        return String("!IteratorFailure");
    }
    String out = String("");
    Boolean has;
    while (true) {
        if (FAILED(it->HasNext(has))) {
            return String("!IteratorFailure");
        }
        if (!has) {
            break;
        }
        AutoPtr<IInterface> obj;
        if (FAILED(it->Next(obj))) {
            return String("!IteratorFailure");
        }
        if (out.GetLength() > 0) {
            out = out + String(",");
        }
        out = out + SayEntry(IMapEntry::Probe(obj));
    }
    return out;
}

/** The answer to one question about the whole map (or a window). */
static String OneAnswer(
    /* [in] */ State& st,
    /* [in] */ const char* q)
{
    const char* colon = strchr(q, ':');
    String tag = colon ? String(q, (Integer)(colon - q)) : String(q);
    String tail = colon ? String(colon + 1) : String("");
    Boolean onView = (tag.GetChar(0) == 'v') && st.view.Get() != nullptr;
    IInterface* which = onView ?
            (IInterface*) st.view.Get() :
            (IInterface*) st.map.Get();
    if (which == nullptr) {
        return String("!NoMap");
    }
    IMap* m = IMap::Probe(which);
    INavigableMap* n = INavigableMap::Probe(which);
    ISortedMap* sm = ISortedMap::Probe(which);
    String bare = onView ? tag.Substring(1) : tag;

    if (bare.Equals(String("str"))) {
        return Object::ToString(which);
    }
    if (bare.Equals(String("size"))) {
        Integer sz;
        if (FAILED(m->GetSize(sz))) {
            return String("!SizeFailure");
        }
        return SayInt(sz);
    }
    if (bare.Equals(String("empty"))) {
        Boolean e;
        if (FAILED(m->IsEmpty(e))) {
            return String("!EmptyFailure");
        }
        return String(e ? "true" : "false");
    }
    if (bare.Equals(String("hash"))) {
        Long h;
        if (FAILED(m->GetHashCode(h))) {
            return String("!HashFailure");
        }
        return SayLong(h);
    }
    if (bare.Equals(String("eqself"))) {
        Boolean same = false;
        ECode ec = m->Equals(which, same);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(same ? "true" : "false");
    }
    if (bare.Equals(String("ks"))) {
        AutoPtr<ISet> ks;
        if (FAILED(m->GetKeySet(ks))) {
            return String("!KeySetFailure");
        }
        return SayCollection(ks);
    }
    if (bare.Equals(String("allv"))) {
        AutoPtr<ICollection> vs;
        if (FAILED(m->GetValues(vs))) {
            return String("!ValuesFailure");
        }
        return SayCollection(vs);
    }
    if (bare.Equals(String("es"))) {
        AutoPtr<ISet> es;
        if (FAILED(m->GetEntrySet(es))) {
            return String("!EntrySetFailure");
        }
        return SayCollection(es);
    }
    if (bare.Equals(String("esit"))) {
        return SayEntries(m);
    }
    if (bare.Equals(String("dks"))) {
        if (n == nullptr) {
            return String("!NotNavigable");
        }
        AutoPtr<INavigableSet> ks;
        ECode ec = n->DescendingKeySet(ks);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayCollection(ks);
    }
    if (bare.Equals(String("fe"))) {
        AutoPtr<IMapEntry> e;
        ECode ec = n->FirstEntry(e);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayEntry(e);
    }
    if (bare.Equals(String("le"))) {
        AutoPtr<IMapEntry> e;
        ECode ec = n->LastEntry(e);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayEntry(e);
    }
    if (bare.Equals(String("fk"))) {
        AutoPtr<IInterface> k;
        ECode ec = sm->FirstKey(k);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(k);
    }
    if (bare.Equals(String("lk"))) {
        AutoPtr<IInterface> k;
        ECode ec = sm->LastKey(k);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(k);
    }
    if (bare.Equals(String("get"))) {
        AutoPtr<IInterface> k = BoxFromToken(tail.string());
        AutoPtr<IInterface> v;
        ECode ec = m->Get(k, v);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(v);
    }
    if (bare.Equals(String("has"))) {
        AutoPtr<IInterface> k = BoxFromToken(tail.string());
        Boolean r = false;
        ECode ec = m->ContainsKey(k, r);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    if (bare.Equals(String("hasv"))) {
        AutoPtr<IInterface> v = BoxFromToken(tail.string());
        Boolean r = false;
        ECode ec = m->ContainsValue(v, r);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    if (bare.Equals(String("ce")) || bare.Equals(String("fl")) ||
            bare.Equals(String("he")) || bare.Equals(String("lo"))) {
        if (n == nullptr) {
            return String("!NotNavigable");
        }
        AutoPtr<IInterface> k = BoxFromToken(tail.string());
        AutoPtr<IMapEntry> e;
        ECode ec = NOERROR;
        if (bare.Equals(String("ce"))) {
            ec = n->CeilingEntry(k, e);
        }
        else if (bare.Equals(String("fl"))) ec = n->FloorEntry(k, e);
        else if (bare.Equals(String("he"))) ec = n->HigherEntry(k, e);
        else ec = n->LowerEntry(k, e);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayEntry(e);
    }
    if (bare.Equals(String("ck")) || bare.Equals(String("flk")) ||
            bare.Equals(String("hk")) || bare.Equals(String("lok"))) {
        if (n == nullptr) {
            return String("!NotNavigable");
        }
        AutoPtr<IInterface> k = BoxFromToken(tail.string());
        AutoPtr<IInterface> out;
        ECode ec = NOERROR;
        if (bare.Equals(String("ck"))) {
            ec = n->CeilingKey(k, out);
        }
        else if (bare.Equals(String("flk"))) ec = n->FloorKey(k, out);
        else if (bare.Equals(String("hk"))) ec = n->HigherKey(k, out);
        else ec = n->LowerKey(k, out);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(out);
    }
    if (bare.Equals(String("allhas")) || bare.Equals(String("allrm"))) {
        AutoPtr<ICollection> vs;
        if (FAILED(m->GetValues(vs))) {
            return String("!ValuesFailure");
        }
        Boolean r = false;
        ECode ec;
        if (bare.Equals(String("allhas"))) {
            ec = vs->Contains(BoxFromToken(tail.string()), r);
        } else {
            ec = vs->Remove(BoxFromToken(tail.string()), &r);
        }
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    if (bare.Equals(String("kshas")) || bare.Equals(String("ksrm"))) {
        AutoPtr<ISet> ks;
        if (FAILED(m->GetKeySet(ks))) {
            return String("!KeySetFailure");
        }
        Boolean r = false;
        ECode ec;
        if (bare.Equals(String("kshas"))) {
            ec = ks->Contains(BoxFromToken(tail.string()), r);
        } else {
            ec = ks->Remove(BoxFromToken(tail.string()), &r);
        }
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    if (bare.Equals(String("eshas")) || bare.Equals(String("esrm"))) {
        AutoPtr<ISet> es;
        if (FAILED(m->GetEntrySet(es))) {
            return String("!EntrySetFailure");
        }
        Integer eq = tail.LastIndexOf('=');
        AutoPtr<IMapEntry> pair = NewEntry(
                BoxFromToken(tail.Substring(0, eq).string()),
                BoxFromToken(tail.Substring(eq + 1).string()));
        Boolean r = false;
        ECode ec;
        if (bare.Equals(String("eshas"))) {
            ec = es->Contains(pair, r);
        } else {
            ec = es->Remove(pair, &r);
        }
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    if (bare.Equals(String("nks")) || bare.Equals(String("nkshead")) ||
            bare.Equals(String("nkstail")) || bare.Equals(String("nkssub")) ||
            bare.Equals(String("nksfirst")) || bare.Equals(String("nkslast")) ||
            bare.Equals(String("nkslower")) || bare.Equals(String("nksfloor")) ||
            bare.Equals(String("nksceiling")) || bare.Equals(String("nkshigher")) ||
            bare.Equals(String("nkspfirst")) || bare.Equals(String("nksplast")) ||
            bare.Equals(String("nksdit")) || bare.Equals(String("nksdesc")) ||
            bare.Equals(String("nkstoa")) || bare.Equals(String("nkscmp"))) {
        if (n == nullptr) {
            return String("!NotNavigable");
        }
        AutoPtr<INavigableSet> nks;
        ECode ec = n->NavigableKeySet(nks);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        if (bare.Equals(String("nks"))) {
            return SayCollection(nks);
        }
        if (bare.Equals(String("nkshead"))) {
            AutoPtr<INavigableSet> hs;
            ec = nks->HeadSet(TheEndOf(tail), InclusiveEndOf(tail, true), hs);
            if (FAILED(ec)) {
                return NameOf(ec);
            }
            return SayCollection(hs);
        }
        if (bare.Equals(String("nkstail"))) {
            AutoPtr<INavigableSet> ts;
            ec = nks->TailSet(TheEndOf(tail), InclusiveEndOf(tail, true), ts);
            if (FAILED(ec)) {
                return NameOf(ec);
            }
            return SayCollection(ts);
        }
        if (bare.Equals(String("nkssub"))) {
            // nkssub:from,to is the same as subSet(from, true, to, false);
            // nkssub:from,fi,to,ti says both ends itself.
            Integer c1 = tail.IndexOf(',');
            String rest = tail.Substring(c1 + 1);
            Integer c2 = rest.IndexOf(',');
            AutoPtr<IInterface> from = BoxFromToken(tail.Substring(0, c1).string());
            AutoPtr<IInterface> to;
            Boolean fi = true;
            Boolean ti = false;
            if (c2 < 0) {
                to = BoxFromToken(rest.string());
            } else {
                fi = rest.Substring(0, c2).Equals(String("true"));
                String last = rest.Substring(c2 + 1);
                Integer c3 = last.IndexOf(',');
                to = BoxFromToken(last.Substring(0, c3).string());
                ti = last.Substring(c3 + 1).Equals(String("true"));
            }
            AutoPtr<INavigableSet> ss;
            ec = nks->SubSet(from, fi, to, ti, ss);
            if (FAILED(ec)) {
                return NameOf(ec);
            }
            return SayCollection(ss);
        }
    }
    if (bare.Equals(String("nksfirst")) || bare.Equals(String("nkslast"))) {
        if (n == nullptr) {
            return String("!NotNavigable");
        }
        AutoPtr<INavigableSet> nks;
        ECode ec = n->NavigableKeySet(nks);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        AutoPtr<IInterface> e;
        ec = bare.Equals(String("nksfirst")) ?
                ISortedSet::Probe(nks)->First(e) : ISortedSet::Probe(nks)->Last(e);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(e);
    }
    if (bare.Equals(String("nkslower")) || bare.Equals(String("nksfloor")) ||
            bare.Equals(String("nksceiling")) || bare.Equals(String("nkshigher")) ||
            bare.Equals(String("nkspfirst")) || bare.Equals(String("nksplast"))) {
        if (n == nullptr) {
            return String("!NotNavigable");
        }
        AutoPtr<INavigableSet> nks;
        ECode ec = n->NavigableKeySet(nks);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        AutoPtr<IInterface> e;
        if (bare.Equals(String("nkspfirst"))) {
            ec = nks->PollFirst(e);
        } else if (bare.Equals(String("nksplast"))) {
            ec = nks->PollLast(e);
        } else {
            AutoPtr<IInterface> k = BoxFromToken(tail.string());
            if (bare.Equals(String("nkslower"))) {
                ec = nks->Lower(k, e);
            } else if (bare.Equals(String("nksfloor"))) {
                ec = nks->Floor(k, e);
            } else if (bare.Equals(String("nksceiling"))) {
                ec = nks->Ceiling(k, e);
            } else {
                ec = nks->Higher(k, e);
            }
        }
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(e);
    }
    if (bare.Equals(String("nksdit"))) {
        if (n == nullptr) {
            return String("!NotNavigable");
        }
        AutoPtr<INavigableSet> nks;
        ECode ec = n->NavigableKeySet(nks);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        AutoPtr<IIterator> it;
        ec = nks->GetDescendingIterator(it);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        String out = String("");
        Boolean has;
        while (it->HasNext(has), has) {
            AutoPtr<IInterface> e;
            if (FAILED(it->Next(e))) {
                return String("!IteratorFailure");
            }
            if (out.GetLength() > 0) {
                out = out + String(",");
            }
            out = out + SayBoxed(e);
        }
        return out;
    }
    if (bare.Equals(String("nksdesc"))) {
        if (n == nullptr) {
            return String("!NotNavigable");
        }
        AutoPtr<INavigableSet> nks;
        ECode ec = n->NavigableKeySet(nks);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        AutoPtr<INavigableSet> set;
        ec = nks->DescendingSet(set);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayCollection(set);
    }
    if (bare.Equals(String("nkstoa"))) {
        if (n == nullptr) {
            return String("!NotNavigable");
        }
        AutoPtr<INavigableSet> nks;
        ECode ec = n->NavigableKeySet(nks);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        Array<IInterface*>* held = nullptr;
        ec = ICollection::Probe(nks)->ToArray(&held);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        String out = String("[");
        if (nullptr != held) {
            Array<IInterface*> all = *held;
            delete held;
            for (Integer i = 0;  i < all.GetLength();  i++) {
                if (i > 0) {
                    out = out + String(", ");
                }
                out = out + SayBoxed(all[i]);
            }
        }
        return out + String("]");
    }
    if (bare.Equals(String("nkscmp"))) {
        if (n == nullptr) {
            return String("!NotNavigable");
        }
        AutoPtr<INavigableSet> nks;
        ECode ec = n->NavigableKeySet(nks);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        AutoPtr<IComparator> cmp;
        ec = ISortedSet::Probe(nks)->Comparator(cmp);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return (nullptr == cmp.Get()) ? String("~") : Object::ToString(cmp);
    }
    if (bare.Equals(String("kshash")) || bare.Equals(String("eshar"))) {
        Long h = 0;
        ECode ec = NOERROR;
        if (bare.Equals(String("kshash"))) {
            AutoPtr<ISet> ks;
            ec = m->GetKeySet(ks);
            if (FAILED(ec)) {
                return NameOf(ec);
            }
            ec = ks->GetHashCode(h);
        } else {
            AutoPtr<ISet> es;
            ec = m->GetEntrySet(es);
            if (FAILED(ec)) {
                return NameOf(ec);
            }
            ec = es->GetHashCode(h);
        }
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayLong(h);
    }
    return String("!UnknownAsk");
}

/** An ECode -> the name java gives it. */
static String NameOf(
    /* [in] */ ECode ec)
{
    if (ec == E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("!NoSuchElementException");
    }
    if (ec == como::core::E_CLASS_CAST_EXCEPTION) {
        return String("!ClassCastException");
    }
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!IndexOutOfBoundsException");
    }
    return String("!OtherFailure");
}

}  // namespace

static const struct { const char* spec; const char* ask; const char* answer; } TM_ROWS[] = {
    { "new", "str", "{}" },
    { "new", "size", "0" },
    { "new", "empty", "true" },
    { "new", "hash", "0" },
    { "new", "fk", "!NoSuchElementException" },
    { "new", "lk", "!NoSuchElementException" },
    { "new", "fe", "~" },
    { "new", "le", "~" },
    { "new", "ks", "[]" },
    { "new", "allv", "[]" },
    { "new", "es", "[]" },
    { "new", "esit", "" },
    { "new", "dks", "[]" },
    { "new", "eqself", "true" },
    { "new", "get:0", "~" },
    { "new", "has:0", "false" },
    { "new", "ce:0", "~" },
    { "new", "ck:0", "~" },
    { "new", "fl:0", "~" },
    { "new", "flk:0", "~" },
    { "new", "he:0", "~" },
    { "new", "hk:0", "~" },
    { "new", "lo:0", "~" },
    { "new", "lok:0", "~" },
    { "new", "get:1", "~" },
    { "new", "has:1", "false" },
    { "new", "ce:1", "~" },
    { "new", "ck:1", "~" },
    { "new", "fl:1", "~" },
    { "new", "flk:1", "~" },
    { "new", "he:1", "~" },
    { "new", "hk:1", "~" },
    { "new", "lo:1", "~" },
    { "new", "lok:1", "~" },
    { "new", "get:2", "~" },
    { "new", "has:2", "false" },
    { "new", "ce:2", "~" },
    { "new", "ck:2", "~" },
    { "new", "fl:2", "~" },
    { "new", "flk:2", "~" },
    { "new", "he:2", "~" },
    { "new", "hk:2", "~" },
    { "new", "lo:2", "~" },
    { "new", "lok:2", "~" },
    { "new", "get:3", "~" },
    { "new", "has:3", "false" },
    { "new", "ce:3", "~" },
    { "new", "ck:3", "~" },
    { "new", "fl:3", "~" },
    { "new", "flk:3", "~" },
    { "new", "he:3", "~" },
    { "new", "hk:3", "~" },
    { "new", "lo:3", "~" },
    { "new", "lok:3", "~" },
    { "new", "get:5", "~" },
    { "new", "has:5", "false" },
    { "new", "ce:5", "~" },
    { "new", "ck:5", "~" },
    { "new", "fl:5", "~" },
    { "new", "flk:5", "~" },
    { "new", "he:5", "~" },
    { "new", "hk:5", "~" },
    { "new", "lo:5", "~" },
    { "new", "lok:5", "~" },
    { "new", "get:9", "~" },
    { "new", "has:9", "false" },
    { "new", "ce:9", "~" },
    { "new", "ck:9", "~" },
    { "new", "fl:9", "~" },
    { "new", "flk:9", "~" },
    { "new", "he:9", "~" },
    { "new", "hk:9", "~" },
    { "new", "lo:9", "~" },
    { "new", "lok:9", "~" },
    { "new", "hasv:0", "false" },
    { "new", "hasv:1", "false" },
    { "new", "hasv:2", "false" },
    { "new", "hasv:3", "false" },
    { "new", "hasv:5", "false" },
    { "new", "hasv:9", "false" },
    { "new", "hasv:101", "false" },
    { "new", "hasv:~", "false" },
    { "new", "get:~", "!NullPointerException" },
    { "new", "has:~", "!NullPointerException" },
    { "new", "ce:~", "~" },
    { "new", "fl:~", "~" },
    { "new", "he:~", "~" },
    { "new", "lo:~", "~" },
    { "new", "do:p:4", "~" },
    { "new", "do:p:2", "~" },
    { "new", "do:rm:2", "~" },
    { "new", "do:pfe", "~" },
    { "new", "do:ple", "~" },
    { "new", "do:cl", "done" },
    { "new", "do:p:~", "!NullPointerException" },
    { "new", "do:rm:~", "!NullPointerException" },
    { "new", "do:pal:~", "!NullPointerException" },
    { "new", "do:pa:~", "!NullPointerException" },
    { "new;p:3", "str", "{3=103}" },
    { "new;p:3", "size", "1" },
    { "new;p:3", "empty", "false" },
    { "new;p:3", "hash", "100" },
    { "new;p:3", "fk", "3" },
    { "new;p:3", "lk", "3" },
    { "new;p:3", "fe", "3=103" },
    { "new;p:3", "le", "3=103" },
    { "new;p:3", "ks", "[3]" },
    { "new;p:3", "allv", "[103]" },
    { "new;p:3", "es", "[3=103]" },
    { "new;p:3", "esit", "3=103" },
    { "new;p:3", "dks", "[3]" },
    { "new;p:3", "eqself", "true" },
    { "new;p:3", "get:0", "~" },
    { "new;p:3", "has:0", "false" },
    { "new;p:3", "ce:0", "3=103" },
    { "new;p:3", "ck:0", "3" },
    { "new;p:3", "fl:0", "~" },
    { "new;p:3", "flk:0", "~" },
    { "new;p:3", "he:0", "3=103" },
    { "new;p:3", "hk:0", "3" },
    { "new;p:3", "lo:0", "~" },
    { "new;p:3", "lok:0", "~" },
    { "new;p:3", "get:1", "~" },
    { "new;p:3", "has:1", "false" },
    { "new;p:3", "ce:1", "3=103" },
    { "new;p:3", "ck:1", "3" },
    { "new;p:3", "fl:1", "~" },
    { "new;p:3", "flk:1", "~" },
    { "new;p:3", "he:1", "3=103" },
    { "new;p:3", "hk:1", "3" },
    { "new;p:3", "lo:1", "~" },
    { "new;p:3", "lok:1", "~" },
    { "new;p:3", "get:2", "~" },
    { "new;p:3", "has:2", "false" },
    { "new;p:3", "ce:2", "3=103" },
    { "new;p:3", "ck:2", "3" },
    { "new;p:3", "fl:2", "~" },
    { "new;p:3", "flk:2", "~" },
    { "new;p:3", "he:2", "3=103" },
    { "new;p:3", "hk:2", "3" },
    { "new;p:3", "lo:2", "~" },
    { "new;p:3", "lok:2", "~" },
    { "new;p:3", "get:3", "103" },
    { "new;p:3", "has:3", "true" },
    { "new;p:3", "ce:3", "3=103" },
    { "new;p:3", "ck:3", "3" },
    { "new;p:3", "fl:3", "3=103" },
    { "new;p:3", "flk:3", "3" },
    { "new;p:3", "he:3", "~" },
    { "new;p:3", "hk:3", "~" },
    { "new;p:3", "lo:3", "~" },
    { "new;p:3", "lok:3", "~" },
    { "new;p:3", "get:5", "~" },
    { "new;p:3", "has:5", "false" },
    { "new;p:3", "ce:5", "~" },
    { "new;p:3", "ck:5", "~" },
    { "new;p:3", "fl:5", "3=103" },
    { "new;p:3", "flk:5", "3" },
    { "new;p:3", "he:5", "~" },
    { "new;p:3", "hk:5", "~" },
    { "new;p:3", "lo:5", "3=103" },
    { "new;p:3", "lok:5", "3" },
    { "new;p:3", "get:9", "~" },
    { "new;p:3", "has:9", "false" },
    { "new;p:3", "ce:9", "~" },
    { "new;p:3", "ck:9", "~" },
    { "new;p:3", "fl:9", "3=103" },
    { "new;p:3", "flk:9", "3" },
    { "new;p:3", "he:9", "~" },
    { "new;p:3", "hk:9", "~" },
    { "new;p:3", "lo:9", "3=103" },
    { "new;p:3", "lok:9", "3" },
    { "new;p:3", "hasv:0", "false" },
    { "new;p:3", "hasv:1", "false" },
    { "new;p:3", "hasv:2", "false" },
    { "new;p:3", "hasv:3", "false" },
    { "new;p:3", "hasv:5", "false" },
    { "new;p:3", "hasv:9", "false" },
    { "new;p:3", "hasv:101", "false" },
    { "new;p:3", "hasv:~", "false" },
    { "new;p:3", "get:~", "!NullPointerException" },
    { "new;p:3", "has:~", "!NullPointerException" },
    { "new;p:3", "ce:~", "!NullPointerException" },
    { "new;p:3", "fl:~", "!NullPointerException" },
    { "new;p:3", "he:~", "!NullPointerException" },
    { "new;p:3", "lo:~", "!NullPointerException" },
    { "new;p:3", "do:p:4", "~" },
    { "new;p:3", "do:p:2", "~" },
    { "new;p:3", "do:rm:2", "~" },
    { "new;p:3", "do:pfe", "3=103" },
    { "new;p:3", "do:ple", "3=103" },
    { "new;p:3", "do:cl", "done" },
    { "new;p:3", "do:p:~", "!NullPointerException" },
    { "new;p:3", "do:rm:~", "!NullPointerException" },
    { "new;p:3", "do:pal:~", "!NullPointerException" },
    { "new;p:3", "do:pa:~", "!NullPointerException" },
    { "new;p:3;p:1;p:2", "str", "{1=101, 2=102, 3=103}" },
    { "new;p:3;p:1;p:2", "size", "3" },
    { "new;p:3;p:1;p:2", "empty", "false" },
    { "new;p:3;p:1;p:2", "hash", "300" },
    { "new;p:3;p:1;p:2", "fk", "1" },
    { "new;p:3;p:1;p:2", "lk", "3" },
    { "new;p:3;p:1;p:2", "fe", "1=101" },
    { "new;p:3;p:1;p:2", "le", "3=103" },
    { "new;p:3;p:1;p:2", "ks", "[1, 2, 3]" },
    { "new;p:3;p:1;p:2", "allv", "[101, 102, 103]" },
    { "new;p:3;p:1;p:2", "es", "[1=101, 2=102, 3=103]" },
    { "new;p:3;p:1;p:2", "esit", "1=101,2=102,3=103" },
    { "new;p:3;p:1;p:2", "dks", "[3, 2, 1]" },
    { "new;p:3;p:1;p:2", "eqself", "true" },
    { "new;p:3;p:1;p:2", "get:0", "~" },
    { "new;p:3;p:1;p:2", "has:0", "false" },
    { "new;p:3;p:1;p:2", "ce:0", "1=101" },
    { "new;p:3;p:1;p:2", "ck:0", "1" },
    { "new;p:3;p:1;p:2", "fl:0", "~" },
    { "new;p:3;p:1;p:2", "flk:0", "~" },
    { "new;p:3;p:1;p:2", "he:0", "1=101" },
    { "new;p:3;p:1;p:2", "hk:0", "1" },
    { "new;p:3;p:1;p:2", "lo:0", "~" },
    { "new;p:3;p:1;p:2", "lok:0", "~" },
    { "new;p:3;p:1;p:2", "get:1", "101" },
    { "new;p:3;p:1;p:2", "has:1", "true" },
    { "new;p:3;p:1;p:2", "ce:1", "1=101" },
    { "new;p:3;p:1;p:2", "ck:1", "1" },
    { "new;p:3;p:1;p:2", "fl:1", "1=101" },
    { "new;p:3;p:1;p:2", "flk:1", "1" },
    { "new;p:3;p:1;p:2", "he:1", "2=102" },
    { "new;p:3;p:1;p:2", "hk:1", "2" },
    { "new;p:3;p:1;p:2", "lo:1", "~" },
    { "new;p:3;p:1;p:2", "lok:1", "~" },
    { "new;p:3;p:1;p:2", "get:2", "102" },
    { "new;p:3;p:1;p:2", "has:2", "true" },
    { "new;p:3;p:1;p:2", "ce:2", "2=102" },
    { "new;p:3;p:1;p:2", "ck:2", "2" },
    { "new;p:3;p:1;p:2", "fl:2", "2=102" },
    { "new;p:3;p:1;p:2", "flk:2", "2" },
    { "new;p:3;p:1;p:2", "he:2", "3=103" },
    { "new;p:3;p:1;p:2", "hk:2", "3" },
    { "new;p:3;p:1;p:2", "lo:2", "1=101" },
    { "new;p:3;p:1;p:2", "lok:2", "1" },
    { "new;p:3;p:1;p:2", "get:3", "103" },
    { "new;p:3;p:1;p:2", "has:3", "true" },
    { "new;p:3;p:1;p:2", "ce:3", "3=103" },
    { "new;p:3;p:1;p:2", "ck:3", "3" },
    { "new;p:3;p:1;p:2", "fl:3", "3=103" },
    { "new;p:3;p:1;p:2", "flk:3", "3" },
    { "new;p:3;p:1;p:2", "he:3", "~" },
    { "new;p:3;p:1;p:2", "hk:3", "~" },
    { "new;p:3;p:1;p:2", "lo:3", "2=102" },
    { "new;p:3;p:1;p:2", "lok:3", "2" },
    { "new;p:3;p:1;p:2", "get:5", "~" },
    { "new;p:3;p:1;p:2", "has:5", "false" },
    { "new;p:3;p:1;p:2", "ce:5", "~" },
    { "new;p:3;p:1;p:2", "ck:5", "~" },
    { "new;p:3;p:1;p:2", "fl:5", "3=103" },
    { "new;p:3;p:1;p:2", "flk:5", "3" },
    { "new;p:3;p:1;p:2", "he:5", "~" },
    { "new;p:3;p:1;p:2", "hk:5", "~" },
    { "new;p:3;p:1;p:2", "lo:5", "3=103" },
    { "new;p:3;p:1;p:2", "lok:5", "3" },
    { "new;p:3;p:1;p:2", "get:9", "~" },
    { "new;p:3;p:1;p:2", "has:9", "false" },
    { "new;p:3;p:1;p:2", "ce:9", "~" },
    { "new;p:3;p:1;p:2", "ck:9", "~" },
    { "new;p:3;p:1;p:2", "fl:9", "3=103" },
    { "new;p:3;p:1;p:2", "flk:9", "3" },
    { "new;p:3;p:1;p:2", "he:9", "~" },
    { "new;p:3;p:1;p:2", "hk:9", "~" },
    { "new;p:3;p:1;p:2", "lo:9", "3=103" },
    { "new;p:3;p:1;p:2", "lok:9", "3" },
    { "new;p:3;p:1;p:2", "hasv:0", "false" },
    { "new;p:3;p:1;p:2", "hasv:1", "false" },
    { "new;p:3;p:1;p:2", "hasv:2", "false" },
    { "new;p:3;p:1;p:2", "hasv:3", "false" },
    { "new;p:3;p:1;p:2", "hasv:5", "false" },
    { "new;p:3;p:1;p:2", "hasv:9", "false" },
    { "new;p:3;p:1;p:2", "hasv:101", "true" },
    { "new;p:3;p:1;p:2", "hasv:~", "false" },
    { "new;p:3;p:1;p:2", "get:~", "!NullPointerException" },
    { "new;p:3;p:1;p:2", "has:~", "!NullPointerException" },
    { "new;p:3;p:1;p:2", "ce:~", "!NullPointerException" },
    { "new;p:3;p:1;p:2", "fl:~", "!NullPointerException" },
    { "new;p:3;p:1;p:2", "he:~", "!NullPointerException" },
    { "new;p:3;p:1;p:2", "lo:~", "!NullPointerException" },
    { "new;p:3;p:1;p:2", "do:p:4", "~" },
    { "new;p:3;p:1;p:2", "do:p:2", "102" },
    { "new;p:3;p:1;p:2", "do:rm:2", "102" },
    { "new;p:3;p:1;p:2", "do:pfe", "1=101" },
    { "new;p:3;p:1;p:2", "do:ple", "3=103" },
    { "new;p:3;p:1;p:2", "do:cl", "done" },
    { "new;p:3;p:1;p:2", "do:p:~", "!NullPointerException" },
    { "new;p:3;p:1;p:2", "do:rm:~", "!NullPointerException" },
    { "new;p:3;p:1;p:2", "do:pal:~", "!NullPointerException" },
    { "new;p:3;p:1;p:2", "do:pa:~", "!NullPointerException" },
    { "new;p:3;p:3", "str", "{3=103}" },
    { "new;p:3;p:3", "size", "1" },
    { "new;p:3;p:3", "empty", "false" },
    { "new;p:3;p:3", "hash", "100" },
    { "new;p:3;p:3", "fk", "3" },
    { "new;p:3;p:3", "lk", "3" },
    { "new;p:3;p:3", "fe", "3=103" },
    { "new;p:3;p:3", "le", "3=103" },
    { "new;p:3;p:3", "ks", "[3]" },
    { "new;p:3;p:3", "allv", "[103]" },
    { "new;p:3;p:3", "es", "[3=103]" },
    { "new;p:3;p:3", "esit", "3=103" },
    { "new;p:3;p:3", "dks", "[3]" },
    { "new;p:3;p:3", "eqself", "true" },
    { "new;p:3;p:3", "get:0", "~" },
    { "new;p:3;p:3", "has:0", "false" },
    { "new;p:3;p:3", "ce:0", "3=103" },
    { "new;p:3;p:3", "ck:0", "3" },
    { "new;p:3;p:3", "fl:0", "~" },
    { "new;p:3;p:3", "flk:0", "~" },
    { "new;p:3;p:3", "he:0", "3=103" },
    { "new;p:3;p:3", "hk:0", "3" },
    { "new;p:3;p:3", "lo:0", "~" },
    { "new;p:3;p:3", "lok:0", "~" },
    { "new;p:3;p:3", "get:1", "~" },
    { "new;p:3;p:3", "has:1", "false" },
    { "new;p:3;p:3", "ce:1", "3=103" },
    { "new;p:3;p:3", "ck:1", "3" },
    { "new;p:3;p:3", "fl:1", "~" },
    { "new;p:3;p:3", "flk:1", "~" },
    { "new;p:3;p:3", "he:1", "3=103" },
    { "new;p:3;p:3", "hk:1", "3" },
    { "new;p:3;p:3", "lo:1", "~" },
    { "new;p:3;p:3", "lok:1", "~" },
    { "new;p:3;p:3", "get:2", "~" },
    { "new;p:3;p:3", "has:2", "false" },
    { "new;p:3;p:3", "ce:2", "3=103" },
    { "new;p:3;p:3", "ck:2", "3" },
    { "new;p:3;p:3", "fl:2", "~" },
    { "new;p:3;p:3", "flk:2", "~" },
    { "new;p:3;p:3", "he:2", "3=103" },
    { "new;p:3;p:3", "hk:2", "3" },
    { "new;p:3;p:3", "lo:2", "~" },
    { "new;p:3;p:3", "lok:2", "~" },
    { "new;p:3;p:3", "get:3", "103" },
    { "new;p:3;p:3", "has:3", "true" },
    { "new;p:3;p:3", "ce:3", "3=103" },
    { "new;p:3;p:3", "ck:3", "3" },
    { "new;p:3;p:3", "fl:3", "3=103" },
    { "new;p:3;p:3", "flk:3", "3" },
    { "new;p:3;p:3", "he:3", "~" },
    { "new;p:3;p:3", "hk:3", "~" },
    { "new;p:3;p:3", "lo:3", "~" },
    { "new;p:3;p:3", "lok:3", "~" },
    { "new;p:3;p:3", "get:5", "~" },
    { "new;p:3;p:3", "has:5", "false" },
    { "new;p:3;p:3", "ce:5", "~" },
    { "new;p:3;p:3", "ck:5", "~" },
    { "new;p:3;p:3", "fl:5", "3=103" },
    { "new;p:3;p:3", "flk:5", "3" },
    { "new;p:3;p:3", "he:5", "~" },
    { "new;p:3;p:3", "hk:5", "~" },
    { "new;p:3;p:3", "lo:5", "3=103" },
    { "new;p:3;p:3", "lok:5", "3" },
    { "new;p:3;p:3", "get:9", "~" },
    { "new;p:3;p:3", "has:9", "false" },
    { "new;p:3;p:3", "ce:9", "~" },
    { "new;p:3;p:3", "ck:9", "~" },
    { "new;p:3;p:3", "fl:9", "3=103" },
    { "new;p:3;p:3", "flk:9", "3" },
    { "new;p:3;p:3", "he:9", "~" },
    { "new;p:3;p:3", "hk:9", "~" },
    { "new;p:3;p:3", "lo:9", "3=103" },
    { "new;p:3;p:3", "lok:9", "3" },
    { "new;p:3;p:3", "hasv:0", "false" },
    { "new;p:3;p:3", "hasv:1", "false" },
    { "new;p:3;p:3", "hasv:2", "false" },
    { "new;p:3;p:3", "hasv:3", "false" },
    { "new;p:3;p:3", "hasv:5", "false" },
    { "new;p:3;p:3", "hasv:9", "false" },
    { "new;p:3;p:3", "hasv:101", "false" },
    { "new;p:3;p:3", "hasv:~", "false" },
    { "new;p:3;p:3", "get:~", "!NullPointerException" },
    { "new;p:3;p:3", "has:~", "!NullPointerException" },
    { "new;p:3;p:3", "ce:~", "!NullPointerException" },
    { "new;p:3;p:3", "fl:~", "!NullPointerException" },
    { "new;p:3;p:3", "he:~", "!NullPointerException" },
    { "new;p:3;p:3", "lo:~", "!NullPointerException" },
    { "new;p:3;p:3", "do:p:4", "~" },
    { "new;p:3;p:3", "do:p:2", "~" },
    { "new;p:3;p:3", "do:rm:2", "~" },
    { "new;p:3;p:3", "do:pfe", "3=103" },
    { "new;p:3;p:3", "do:ple", "3=103" },
    { "new;p:3;p:3", "do:cl", "done" },
    { "new;p:3;p:3", "do:p:~", "!NullPointerException" },
    { "new;p:3;p:3", "do:rm:~", "!NullPointerException" },
    { "new;p:3;p:3", "do:pal:~", "!NullPointerException" },
    { "new;p:3;p:3", "do:pa:~", "!NullPointerException" },
    { "new;p:3;pv:3=999", "str", "{3=999}" },
    { "new;p:3;pv:3=999", "size", "1" },
    { "new;p:3;pv:3=999", "empty", "false" },
    { "new;p:3;pv:3=999", "hash", "996" },
    { "new;p:3;pv:3=999", "fk", "3" },
    { "new;p:3;pv:3=999", "lk", "3" },
    { "new;p:3;pv:3=999", "fe", "3=999" },
    { "new;p:3;pv:3=999", "le", "3=999" },
    { "new;p:3;pv:3=999", "ks", "[3]" },
    { "new;p:3;pv:3=999", "allv", "[999]" },
    { "new;p:3;pv:3=999", "es", "[3=999]" },
    { "new;p:3;pv:3=999", "esit", "3=999" },
    { "new;p:3;pv:3=999", "dks", "[3]" },
    { "new;p:3;pv:3=999", "eqself", "true" },
    { "new;p:3;pv:3=999", "get:0", "~" },
    { "new;p:3;pv:3=999", "has:0", "false" },
    { "new;p:3;pv:3=999", "ce:0", "3=999" },
    { "new;p:3;pv:3=999", "ck:0", "3" },
    { "new;p:3;pv:3=999", "fl:0", "~" },
    { "new;p:3;pv:3=999", "flk:0", "~" },
    { "new;p:3;pv:3=999", "he:0", "3=999" },
    { "new;p:3;pv:3=999", "hk:0", "3" },
    { "new;p:3;pv:3=999", "lo:0", "~" },
    { "new;p:3;pv:3=999", "lok:0", "~" },
    { "new;p:3;pv:3=999", "get:1", "~" },
    { "new;p:3;pv:3=999", "has:1", "false" },
    { "new;p:3;pv:3=999", "ce:1", "3=999" },
    { "new;p:3;pv:3=999", "ck:1", "3" },
    { "new;p:3;pv:3=999", "fl:1", "~" },
    { "new;p:3;pv:3=999", "flk:1", "~" },
    { "new;p:3;pv:3=999", "he:1", "3=999" },
    { "new;p:3;pv:3=999", "hk:1", "3" },
    { "new;p:3;pv:3=999", "lo:1", "~" },
    { "new;p:3;pv:3=999", "lok:1", "~" },
    { "new;p:3;pv:3=999", "get:2", "~" },
    { "new;p:3;pv:3=999", "has:2", "false" },
    { "new;p:3;pv:3=999", "ce:2", "3=999" },
    { "new;p:3;pv:3=999", "ck:2", "3" },
    { "new;p:3;pv:3=999", "fl:2", "~" },
    { "new;p:3;pv:3=999", "flk:2", "~" },
    { "new;p:3;pv:3=999", "he:2", "3=999" },
    { "new;p:3;pv:3=999", "hk:2", "3" },
    { "new;p:3;pv:3=999", "lo:2", "~" },
    { "new;p:3;pv:3=999", "lok:2", "~" },
    { "new;p:3;pv:3=999", "get:3", "999" },
    { "new;p:3;pv:3=999", "has:3", "true" },
    { "new;p:3;pv:3=999", "ce:3", "3=999" },
    { "new;p:3;pv:3=999", "ck:3", "3" },
    { "new;p:3;pv:3=999", "fl:3", "3=999" },
    { "new;p:3;pv:3=999", "flk:3", "3" },
    { "new;p:3;pv:3=999", "he:3", "~" },
    { "new;p:3;pv:3=999", "hk:3", "~" },
    { "new;p:3;pv:3=999", "lo:3", "~" },
    { "new;p:3;pv:3=999", "lok:3", "~" },
    { "new;p:3;pv:3=999", "get:5", "~" },
    { "new;p:3;pv:3=999", "has:5", "false" },
    { "new;p:3;pv:3=999", "ce:5", "~" },
    { "new;p:3;pv:3=999", "ck:5", "~" },
    { "new;p:3;pv:3=999", "fl:5", "3=999" },
    { "new;p:3;pv:3=999", "flk:5", "3" },
    { "new;p:3;pv:3=999", "he:5", "~" },
    { "new;p:3;pv:3=999", "hk:5", "~" },
    { "new;p:3;pv:3=999", "lo:5", "3=999" },
    { "new;p:3;pv:3=999", "lok:5", "3" },
    { "new;p:3;pv:3=999", "get:9", "~" },
    { "new;p:3;pv:3=999", "has:9", "false" },
    { "new;p:3;pv:3=999", "ce:9", "~" },
    { "new;p:3;pv:3=999", "ck:9", "~" },
    { "new;p:3;pv:3=999", "fl:9", "3=999" },
    { "new;p:3;pv:3=999", "flk:9", "3" },
    { "new;p:3;pv:3=999", "he:9", "~" },
    { "new;p:3;pv:3=999", "hk:9", "~" },
    { "new;p:3;pv:3=999", "lo:9", "3=999" },
    { "new;p:3;pv:3=999", "lok:9", "3" },
    { "new;p:3;pv:3=999", "hasv:0", "false" },
    { "new;p:3;pv:3=999", "hasv:1", "false" },
    { "new;p:3;pv:3=999", "hasv:2", "false" },
    { "new;p:3;pv:3=999", "hasv:3", "false" },
    { "new;p:3;pv:3=999", "hasv:5", "false" },
    { "new;p:3;pv:3=999", "hasv:9", "false" },
    { "new;p:3;pv:3=999", "hasv:101", "false" },
    { "new;p:3;pv:3=999", "hasv:~", "false" },
    { "new;p:3;pv:3=999", "get:~", "!NullPointerException" },
    { "new;p:3;pv:3=999", "has:~", "!NullPointerException" },
    { "new;p:3;pv:3=999", "ce:~", "!NullPointerException" },
    { "new;p:3;pv:3=999", "fl:~", "!NullPointerException" },
    { "new;p:3;pv:3=999", "he:~", "!NullPointerException" },
    { "new;p:3;pv:3=999", "lo:~", "!NullPointerException" },
    { "new;p:3;pv:3=999", "do:p:4", "~" },
    { "new;p:3;pv:3=999", "do:p:2", "~" },
    { "new;p:3;pv:3=999", "do:rm:2", "~" },
    { "new;p:3;pv:3=999", "do:pfe", "3=999" },
    { "new;p:3;pv:3=999", "do:ple", "3=999" },
    { "new;p:3;pv:3=999", "do:cl", "done" },
    { "new;p:3;pv:3=999", "do:p:~", "!NullPointerException" },
    { "new;p:3;pv:3=999", "do:rm:~", "!NullPointerException" },
    { "new;p:3;pv:3=999", "do:pal:~", "!NullPointerException" },
    { "new;p:3;pv:3=999", "do:pa:~", "!NullPointerException" },
    { "col:1,2,3", "str", "{1=101, 2=102, 3=103}" },
    { "col:1,2,3", "size", "3" },
    { "col:1,2,3", "empty", "false" },
    { "col:1,2,3", "hash", "300" },
    { "col:1,2,3", "fk", "1" },
    { "col:1,2,3", "lk", "3" },
    { "col:1,2,3", "fe", "1=101" },
    { "col:1,2,3", "le", "3=103" },
    { "col:1,2,3", "ks", "[1, 2, 3]" },
    { "col:1,2,3", "allv", "[101, 102, 103]" },
    { "col:1,2,3", "es", "[1=101, 2=102, 3=103]" },
    { "col:1,2,3", "esit", "1=101,2=102,3=103" },
    { "col:1,2,3", "dks", "[3, 2, 1]" },
    { "col:1,2,3", "eqself", "true" },
    { "col:1,2,3", "get:0", "~" },
    { "col:1,2,3", "has:0", "false" },
    { "col:1,2,3", "ce:0", "1=101" },
    { "col:1,2,3", "ck:0", "1" },
    { "col:1,2,3", "fl:0", "~" },
    { "col:1,2,3", "flk:0", "~" },
    { "col:1,2,3", "he:0", "1=101" },
    { "col:1,2,3", "hk:0", "1" },
    { "col:1,2,3", "lo:0", "~" },
    { "col:1,2,3", "lok:0", "~" },
    { "col:1,2,3", "get:1", "101" },
    { "col:1,2,3", "has:1", "true" },
    { "col:1,2,3", "ce:1", "1=101" },
    { "col:1,2,3", "ck:1", "1" },
    { "col:1,2,3", "fl:1", "1=101" },
    { "col:1,2,3", "flk:1", "1" },
    { "col:1,2,3", "he:1", "2=102" },
    { "col:1,2,3", "hk:1", "2" },
    { "col:1,2,3", "lo:1", "~" },
    { "col:1,2,3", "lok:1", "~" },
    { "col:1,2,3", "get:2", "102" },
    { "col:1,2,3", "has:2", "true" },
    { "col:1,2,3", "ce:2", "2=102" },
    { "col:1,2,3", "ck:2", "2" },
    { "col:1,2,3", "fl:2", "2=102" },
    { "col:1,2,3", "flk:2", "2" },
    { "col:1,2,3", "he:2", "3=103" },
    { "col:1,2,3", "hk:2", "3" },
    { "col:1,2,3", "lo:2", "1=101" },
    { "col:1,2,3", "lok:2", "1" },
    { "col:1,2,3", "get:3", "103" },
    { "col:1,2,3", "has:3", "true" },
    { "col:1,2,3", "ce:3", "3=103" },
    { "col:1,2,3", "ck:3", "3" },
    { "col:1,2,3", "fl:3", "3=103" },
    { "col:1,2,3", "flk:3", "3" },
    { "col:1,2,3", "he:3", "~" },
    { "col:1,2,3", "hk:3", "~" },
    { "col:1,2,3", "lo:3", "2=102" },
    { "col:1,2,3", "lok:3", "2" },
    { "col:1,2,3", "get:5", "~" },
    { "col:1,2,3", "has:5", "false" },
    { "col:1,2,3", "ce:5", "~" },
    { "col:1,2,3", "ck:5", "~" },
    { "col:1,2,3", "fl:5", "3=103" },
    { "col:1,2,3", "flk:5", "3" },
    { "col:1,2,3", "he:5", "~" },
    { "col:1,2,3", "hk:5", "~" },
    { "col:1,2,3", "lo:5", "3=103" },
    { "col:1,2,3", "lok:5", "3" },
    { "col:1,2,3", "get:9", "~" },
    { "col:1,2,3", "has:9", "false" },
    { "col:1,2,3", "ce:9", "~" },
    { "col:1,2,3", "ck:9", "~" },
    { "col:1,2,3", "fl:9", "3=103" },
    { "col:1,2,3", "flk:9", "3" },
    { "col:1,2,3", "he:9", "~" },
    { "col:1,2,3", "hk:9", "~" },
    { "col:1,2,3", "lo:9", "3=103" },
    { "col:1,2,3", "lok:9", "3" },
    { "col:1,2,3", "hasv:0", "false" },
    { "col:1,2,3", "hasv:1", "false" },
    { "col:1,2,3", "hasv:2", "false" },
    { "col:1,2,3", "hasv:3", "false" },
    { "col:1,2,3", "hasv:5", "false" },
    { "col:1,2,3", "hasv:9", "false" },
    { "col:1,2,3", "hasv:101", "true" },
    { "col:1,2,3", "hasv:~", "false" },
    { "col:1,2,3", "get:~", "!NullPointerException" },
    { "col:1,2,3", "has:~", "!NullPointerException" },
    { "col:1,2,3", "ce:~", "!NullPointerException" },
    { "col:1,2,3", "fl:~", "!NullPointerException" },
    { "col:1,2,3", "he:~", "!NullPointerException" },
    { "col:1,2,3", "lo:~", "!NullPointerException" },
    { "col:1,2,3", "do:p:4", "~" },
    { "col:1,2,3", "do:p:2", "102" },
    { "col:1,2,3", "do:rm:2", "102" },
    { "col:1,2,3", "do:pfe", "1=101" },
    { "col:1,2,3", "do:ple", "3=103" },
    { "col:1,2,3", "do:cl", "done" },
    { "col:1,2,3", "do:p:~", "!NullPointerException" },
    { "col:1,2,3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3", "do:pal:~", "!NullPointerException" },
    { "col:1,2,3", "do:pa:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:5,3,4,1,2", "size", "5" },
    { "col:5,3,4,1,2", "empty", "false" },
    { "col:5,3,4,1,2", "hash", "516" },
    { "col:5,3,4,1,2", "fk", "1" },
    { "col:5,3,4,1,2", "lk", "5" },
    { "col:5,3,4,1,2", "fe", "1=101" },
    { "col:5,3,4,1,2", "le", "5=105" },
    { "col:5,3,4,1,2", "ks", "[1, 2, 3, 4, 5]" },
    { "col:5,3,4,1,2", "allv", "[101, 102, 103, 104, 105]" },
    { "col:5,3,4,1,2", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:5,3,4,1,2", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:5,3,4,1,2", "dks", "[5, 4, 3, 2, 1]" },
    { "col:5,3,4,1,2", "eqself", "true" },
    { "col:5,3,4,1,2", "get:0", "~" },
    { "col:5,3,4,1,2", "has:0", "false" },
    { "col:5,3,4,1,2", "ce:0", "1=101" },
    { "col:5,3,4,1,2", "ck:0", "1" },
    { "col:5,3,4,1,2", "fl:0", "~" },
    { "col:5,3,4,1,2", "flk:0", "~" },
    { "col:5,3,4,1,2", "he:0", "1=101" },
    { "col:5,3,4,1,2", "hk:0", "1" },
    { "col:5,3,4,1,2", "lo:0", "~" },
    { "col:5,3,4,1,2", "lok:0", "~" },
    { "col:5,3,4,1,2", "get:1", "101" },
    { "col:5,3,4,1,2", "has:1", "true" },
    { "col:5,3,4,1,2", "ce:1", "1=101" },
    { "col:5,3,4,1,2", "ck:1", "1" },
    { "col:5,3,4,1,2", "fl:1", "1=101" },
    { "col:5,3,4,1,2", "flk:1", "1" },
    { "col:5,3,4,1,2", "he:1", "2=102" },
    { "col:5,3,4,1,2", "hk:1", "2" },
    { "col:5,3,4,1,2", "lo:1", "~" },
    { "col:5,3,4,1,2", "lok:1", "~" },
    { "col:5,3,4,1,2", "get:2", "102" },
    { "col:5,3,4,1,2", "has:2", "true" },
    { "col:5,3,4,1,2", "ce:2", "2=102" },
    { "col:5,3,4,1,2", "ck:2", "2" },
    { "col:5,3,4,1,2", "fl:2", "2=102" },
    { "col:5,3,4,1,2", "flk:2", "2" },
    { "col:5,3,4,1,2", "he:2", "3=103" },
    { "col:5,3,4,1,2", "hk:2", "3" },
    { "col:5,3,4,1,2", "lo:2", "1=101" },
    { "col:5,3,4,1,2", "lok:2", "1" },
    { "col:5,3,4,1,2", "get:3", "103" },
    { "col:5,3,4,1,2", "has:3", "true" },
    { "col:5,3,4,1,2", "ce:3", "3=103" },
    { "col:5,3,4,1,2", "ck:3", "3" },
    { "col:5,3,4,1,2", "fl:3", "3=103" },
    { "col:5,3,4,1,2", "flk:3", "3" },
    { "col:5,3,4,1,2", "he:3", "4=104" },
    { "col:5,3,4,1,2", "hk:3", "4" },
    { "col:5,3,4,1,2", "lo:3", "2=102" },
    { "col:5,3,4,1,2", "lok:3", "2" },
    { "col:5,3,4,1,2", "get:5", "105" },
    { "col:5,3,4,1,2", "has:5", "true" },
    { "col:5,3,4,1,2", "ce:5", "5=105" },
    { "col:5,3,4,1,2", "ck:5", "5" },
    { "col:5,3,4,1,2", "fl:5", "5=105" },
    { "col:5,3,4,1,2", "flk:5", "5" },
    { "col:5,3,4,1,2", "he:5", "~" },
    { "col:5,3,4,1,2", "hk:5", "~" },
    { "col:5,3,4,1,2", "lo:5", "4=104" },
    { "col:5,3,4,1,2", "lok:5", "4" },
    { "col:5,3,4,1,2", "get:9", "~" },
    { "col:5,3,4,1,2", "has:9", "false" },
    { "col:5,3,4,1,2", "ce:9", "~" },
    { "col:5,3,4,1,2", "ck:9", "~" },
    { "col:5,3,4,1,2", "fl:9", "5=105" },
    { "col:5,3,4,1,2", "flk:9", "5" },
    { "col:5,3,4,1,2", "he:9", "~" },
    { "col:5,3,4,1,2", "hk:9", "~" },
    { "col:5,3,4,1,2", "lo:9", "5=105" },
    { "col:5,3,4,1,2", "lok:9", "5" },
    { "col:5,3,4,1,2", "hasv:0", "false" },
    { "col:5,3,4,1,2", "hasv:1", "false" },
    { "col:5,3,4,1,2", "hasv:2", "false" },
    { "col:5,3,4,1,2", "hasv:3", "false" },
    { "col:5,3,4,1,2", "hasv:5", "false" },
    { "col:5,3,4,1,2", "hasv:9", "false" },
    { "col:5,3,4,1,2", "hasv:101", "true" },
    { "col:5,3,4,1,2", "hasv:~", "false" },
    { "col:5,3,4,1,2", "get:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "has:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "ce:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "fl:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "he:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "lo:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "do:p:4", "104" },
    { "col:5,3,4,1,2", "do:p:2", "102" },
    { "col:5,3,4,1,2", "do:rm:2", "102" },
    { "col:5,3,4,1,2", "do:pfe", "1=101" },
    { "col:5,3,4,1,2", "do:ple", "5=105" },
    { "col:5,3,4,1,2", "do:cl", "done" },
    { "col:5,3,4,1,2", "do:p:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "do:rm:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "do:pal:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "do:pa:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7", "size", "7" },
    { "col:1,2,3,4,5,6,7", "empty", "false" },
    { "col:1,2,3,4,5,6,7", "hash", "732" },
    { "col:1,2,3,4,5,6,7", "fk", "1" },
    { "col:1,2,3,4,5,6,7", "lk", "7" },
    { "col:1,2,3,4,5,6,7", "fe", "1=101" },
    { "col:1,2,3,4,5,6,7", "le", "7=107" },
    { "col:1,2,3,4,5,6,7", "ks", "[1, 2, 3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7", "allv", "[101, 102, 103, 104, 105, 106, 107]" },
    { "col:1,2,3,4,5,6,7", "es", "[1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107]" },
    { "col:1,2,3,4,5,6,7", "esit", "1=101,2=102,3=103,4=104,5=105,6=106,7=107" },
    { "col:1,2,3,4,5,6,7", "dks", "[7, 6, 5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5,6,7", "eqself", "true" },
    { "col:1,2,3,4,5,6,7", "get:0", "~" },
    { "col:1,2,3,4,5,6,7", "has:0", "false" },
    { "col:1,2,3,4,5,6,7", "ce:0", "1=101" },
    { "col:1,2,3,4,5,6,7", "ck:0", "1" },
    { "col:1,2,3,4,5,6,7", "fl:0", "~" },
    { "col:1,2,3,4,5,6,7", "flk:0", "~" },
    { "col:1,2,3,4,5,6,7", "he:0", "1=101" },
    { "col:1,2,3,4,5,6,7", "hk:0", "1" },
    { "col:1,2,3,4,5,6,7", "lo:0", "~" },
    { "col:1,2,3,4,5,6,7", "lok:0", "~" },
    { "col:1,2,3,4,5,6,7", "get:1", "101" },
    { "col:1,2,3,4,5,6,7", "has:1", "true" },
    { "col:1,2,3,4,5,6,7", "ce:1", "1=101" },
    { "col:1,2,3,4,5,6,7", "ck:1", "1" },
    { "col:1,2,3,4,5,6,7", "fl:1", "1=101" },
    { "col:1,2,3,4,5,6,7", "flk:1", "1" },
    { "col:1,2,3,4,5,6,7", "he:1", "2=102" },
    { "col:1,2,3,4,5,6,7", "hk:1", "2" },
    { "col:1,2,3,4,5,6,7", "lo:1", "~" },
    { "col:1,2,3,4,5,6,7", "lok:1", "~" },
    { "col:1,2,3,4,5,6,7", "get:2", "102" },
    { "col:1,2,3,4,5,6,7", "has:2", "true" },
    { "col:1,2,3,4,5,6,7", "ce:2", "2=102" },
    { "col:1,2,3,4,5,6,7", "ck:2", "2" },
    { "col:1,2,3,4,5,6,7", "fl:2", "2=102" },
    { "col:1,2,3,4,5,6,7", "flk:2", "2" },
    { "col:1,2,3,4,5,6,7", "he:2", "3=103" },
    { "col:1,2,3,4,5,6,7", "hk:2", "3" },
    { "col:1,2,3,4,5,6,7", "lo:2", "1=101" },
    { "col:1,2,3,4,5,6,7", "lok:2", "1" },
    { "col:1,2,3,4,5,6,7", "get:3", "103" },
    { "col:1,2,3,4,5,6,7", "has:3", "true" },
    { "col:1,2,3,4,5,6,7", "ce:3", "3=103" },
    { "col:1,2,3,4,5,6,7", "ck:3", "3" },
    { "col:1,2,3,4,5,6,7", "fl:3", "3=103" },
    { "col:1,2,3,4,5,6,7", "flk:3", "3" },
    { "col:1,2,3,4,5,6,7", "he:3", "4=104" },
    { "col:1,2,3,4,5,6,7", "hk:3", "4" },
    { "col:1,2,3,4,5,6,7", "lo:3", "2=102" },
    { "col:1,2,3,4,5,6,7", "lok:3", "2" },
    { "col:1,2,3,4,5,6,7", "get:5", "105" },
    { "col:1,2,3,4,5,6,7", "has:5", "true" },
    { "col:1,2,3,4,5,6,7", "ce:5", "5=105" },
    { "col:1,2,3,4,5,6,7", "ck:5", "5" },
    { "col:1,2,3,4,5,6,7", "fl:5", "5=105" },
    { "col:1,2,3,4,5,6,7", "flk:5", "5" },
    { "col:1,2,3,4,5,6,7", "he:5", "6=106" },
    { "col:1,2,3,4,5,6,7", "hk:5", "6" },
    { "col:1,2,3,4,5,6,7", "lo:5", "4=104" },
    { "col:1,2,3,4,5,6,7", "lok:5", "4" },
    { "col:1,2,3,4,5,6,7", "get:9", "~" },
    { "col:1,2,3,4,5,6,7", "has:9", "false" },
    { "col:1,2,3,4,5,6,7", "ce:9", "~" },
    { "col:1,2,3,4,5,6,7", "ck:9", "~" },
    { "col:1,2,3,4,5,6,7", "fl:9", "7=107" },
    { "col:1,2,3,4,5,6,7", "flk:9", "7" },
    { "col:1,2,3,4,5,6,7", "he:9", "~" },
    { "col:1,2,3,4,5,6,7", "hk:9", "~" },
    { "col:1,2,3,4,5,6,7", "lo:9", "7=107" },
    { "col:1,2,3,4,5,6,7", "lok:9", "7" },
    { "col:1,2,3,4,5,6,7", "hasv:0", "false" },
    { "col:1,2,3,4,5,6,7", "hasv:1", "false" },
    { "col:1,2,3,4,5,6,7", "hasv:2", "false" },
    { "col:1,2,3,4,5,6,7", "hasv:3", "false" },
    { "col:1,2,3,4,5,6,7", "hasv:5", "false" },
    { "col:1,2,3,4,5,6,7", "hasv:9", "false" },
    { "col:1,2,3,4,5,6,7", "hasv:101", "true" },
    { "col:1,2,3,4,5,6,7", "hasv:~", "false" },
    { "col:1,2,3,4,5,6,7", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "do:p:4", "104" },
    { "col:1,2,3,4,5,6,7", "do:p:2", "102" },
    { "col:1,2,3,4,5,6,7", "do:rm:2", "102" },
    { "col:1,2,3,4,5,6,7", "do:pfe", "1=101" },
    { "col:1,2,3,4,5,6,7", "do:ple", "7=107" },
    { "col:1,2,3,4,5,6,7", "do:cl", "done" },
    { "col:1,2,3,4,5,6,7", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "do:pal:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "do:pa:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "str", "{1=101, 3=103}" },
    { "col:1,2,3;rm:2", "size", "2" },
    { "col:1,2,3;rm:2", "empty", "false" },
    { "col:1,2,3;rm:2", "hash", "200" },
    { "col:1,2,3;rm:2", "fk", "1" },
    { "col:1,2,3;rm:2", "lk", "3" },
    { "col:1,2,3;rm:2", "fe", "1=101" },
    { "col:1,2,3;rm:2", "le", "3=103" },
    { "col:1,2,3;rm:2", "ks", "[1, 3]" },
    { "col:1,2,3;rm:2", "allv", "[101, 103]" },
    { "col:1,2,3;rm:2", "es", "[1=101, 3=103]" },
    { "col:1,2,3;rm:2", "esit", "1=101,3=103" },
    { "col:1,2,3;rm:2", "dks", "[3, 1]" },
    { "col:1,2,3;rm:2", "eqself", "true" },
    { "col:1,2,3;rm:2", "get:0", "~" },
    { "col:1,2,3;rm:2", "has:0", "false" },
    { "col:1,2,3;rm:2", "ce:0", "1=101" },
    { "col:1,2,3;rm:2", "ck:0", "1" },
    { "col:1,2,3;rm:2", "fl:0", "~" },
    { "col:1,2,3;rm:2", "flk:0", "~" },
    { "col:1,2,3;rm:2", "he:0", "1=101" },
    { "col:1,2,3;rm:2", "hk:0", "1" },
    { "col:1,2,3;rm:2", "lo:0", "~" },
    { "col:1,2,3;rm:2", "lok:0", "~" },
    { "col:1,2,3;rm:2", "get:1", "101" },
    { "col:1,2,3;rm:2", "has:1", "true" },
    { "col:1,2,3;rm:2", "ce:1", "1=101" },
    { "col:1,2,3;rm:2", "ck:1", "1" },
    { "col:1,2,3;rm:2", "fl:1", "1=101" },
    { "col:1,2,3;rm:2", "flk:1", "1" },
    { "col:1,2,3;rm:2", "he:1", "3=103" },
    { "col:1,2,3;rm:2", "hk:1", "3" },
    { "col:1,2,3;rm:2", "lo:1", "~" },
    { "col:1,2,3;rm:2", "lok:1", "~" },
    { "col:1,2,3;rm:2", "get:2", "~" },
    { "col:1,2,3;rm:2", "has:2", "false" },
    { "col:1,2,3;rm:2", "ce:2", "3=103" },
    { "col:1,2,3;rm:2", "ck:2", "3" },
    { "col:1,2,3;rm:2", "fl:2", "1=101" },
    { "col:1,2,3;rm:2", "flk:2", "1" },
    { "col:1,2,3;rm:2", "he:2", "3=103" },
    { "col:1,2,3;rm:2", "hk:2", "3" },
    { "col:1,2,3;rm:2", "lo:2", "1=101" },
    { "col:1,2,3;rm:2", "lok:2", "1" },
    { "col:1,2,3;rm:2", "get:3", "103" },
    { "col:1,2,3;rm:2", "has:3", "true" },
    { "col:1,2,3;rm:2", "ce:3", "3=103" },
    { "col:1,2,3;rm:2", "ck:3", "3" },
    { "col:1,2,3;rm:2", "fl:3", "3=103" },
    { "col:1,2,3;rm:2", "flk:3", "3" },
    { "col:1,2,3;rm:2", "he:3", "~" },
    { "col:1,2,3;rm:2", "hk:3", "~" },
    { "col:1,2,3;rm:2", "lo:3", "1=101" },
    { "col:1,2,3;rm:2", "lok:3", "1" },
    { "col:1,2,3;rm:2", "get:5", "~" },
    { "col:1,2,3;rm:2", "has:5", "false" },
    { "col:1,2,3;rm:2", "ce:5", "~" },
    { "col:1,2,3;rm:2", "ck:5", "~" },
    { "col:1,2,3;rm:2", "fl:5", "3=103" },
    { "col:1,2,3;rm:2", "flk:5", "3" },
    { "col:1,2,3;rm:2", "he:5", "~" },
    { "col:1,2,3;rm:2", "hk:5", "~" },
    { "col:1,2,3;rm:2", "lo:5", "3=103" },
    { "col:1,2,3;rm:2", "lok:5", "3" },
    { "col:1,2,3;rm:2", "get:9", "~" },
    { "col:1,2,3;rm:2", "has:9", "false" },
    { "col:1,2,3;rm:2", "ce:9", "~" },
    { "col:1,2,3;rm:2", "ck:9", "~" },
    { "col:1,2,3;rm:2", "fl:9", "3=103" },
    { "col:1,2,3;rm:2", "flk:9", "3" },
    { "col:1,2,3;rm:2", "he:9", "~" },
    { "col:1,2,3;rm:2", "hk:9", "~" },
    { "col:1,2,3;rm:2", "lo:9", "3=103" },
    { "col:1,2,3;rm:2", "lok:9", "3" },
    { "col:1,2,3;rm:2", "hasv:0", "false" },
    { "col:1,2,3;rm:2", "hasv:1", "false" },
    { "col:1,2,3;rm:2", "hasv:2", "false" },
    { "col:1,2,3;rm:2", "hasv:3", "false" },
    { "col:1,2,3;rm:2", "hasv:5", "false" },
    { "col:1,2,3;rm:2", "hasv:9", "false" },
    { "col:1,2,3;rm:2", "hasv:101", "true" },
    { "col:1,2,3;rm:2", "hasv:~", "false" },
    { "col:1,2,3;rm:2", "get:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "has:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "ce:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "fl:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "he:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "lo:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "do:p:4", "~" },
    { "col:1,2,3;rm:2", "do:p:2", "~" },
    { "col:1,2,3;rm:2", "do:rm:2", "~" },
    { "col:1,2,3;rm:2", "do:pfe", "1=101" },
    { "col:1,2,3;rm:2", "do:ple", "3=103" },
    { "col:1,2,3;rm:2", "do:cl", "done" },
    { "col:1,2,3;rm:2", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "do:pal:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "do:pa:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "str", "{1=101, 2=102, 3=103}" },
    { "col:1,2,3;rm:9", "size", "3" },
    { "col:1,2,3;rm:9", "empty", "false" },
    { "col:1,2,3;rm:9", "hash", "300" },
    { "col:1,2,3;rm:9", "fk", "1" },
    { "col:1,2,3;rm:9", "lk", "3" },
    { "col:1,2,3;rm:9", "fe", "1=101" },
    { "col:1,2,3;rm:9", "le", "3=103" },
    { "col:1,2,3;rm:9", "ks", "[1, 2, 3]" },
    { "col:1,2,3;rm:9", "allv", "[101, 102, 103]" },
    { "col:1,2,3;rm:9", "es", "[1=101, 2=102, 3=103]" },
    { "col:1,2,3;rm:9", "esit", "1=101,2=102,3=103" },
    { "col:1,2,3;rm:9", "dks", "[3, 2, 1]" },
    { "col:1,2,3;rm:9", "eqself", "true" },
    { "col:1,2,3;rm:9", "get:0", "~" },
    { "col:1,2,3;rm:9", "has:0", "false" },
    { "col:1,2,3;rm:9", "ce:0", "1=101" },
    { "col:1,2,3;rm:9", "ck:0", "1" },
    { "col:1,2,3;rm:9", "fl:0", "~" },
    { "col:1,2,3;rm:9", "flk:0", "~" },
    { "col:1,2,3;rm:9", "he:0", "1=101" },
    { "col:1,2,3;rm:9", "hk:0", "1" },
    { "col:1,2,3;rm:9", "lo:0", "~" },
    { "col:1,2,3;rm:9", "lok:0", "~" },
    { "col:1,2,3;rm:9", "get:1", "101" },
    { "col:1,2,3;rm:9", "has:1", "true" },
    { "col:1,2,3;rm:9", "ce:1", "1=101" },
    { "col:1,2,3;rm:9", "ck:1", "1" },
    { "col:1,2,3;rm:9", "fl:1", "1=101" },
    { "col:1,2,3;rm:9", "flk:1", "1" },
    { "col:1,2,3;rm:9", "he:1", "2=102" },
    { "col:1,2,3;rm:9", "hk:1", "2" },
    { "col:1,2,3;rm:9", "lo:1", "~" },
    { "col:1,2,3;rm:9", "lok:1", "~" },
    { "col:1,2,3;rm:9", "get:2", "102" },
    { "col:1,2,3;rm:9", "has:2", "true" },
    { "col:1,2,3;rm:9", "ce:2", "2=102" },
    { "col:1,2,3;rm:9", "ck:2", "2" },
    { "col:1,2,3;rm:9", "fl:2", "2=102" },
    { "col:1,2,3;rm:9", "flk:2", "2" },
    { "col:1,2,3;rm:9", "he:2", "3=103" },
    { "col:1,2,3;rm:9", "hk:2", "3" },
    { "col:1,2,3;rm:9", "lo:2", "1=101" },
    { "col:1,2,3;rm:9", "lok:2", "1" },
    { "col:1,2,3;rm:9", "get:3", "103" },
    { "col:1,2,3;rm:9", "has:3", "true" },
    { "col:1,2,3;rm:9", "ce:3", "3=103" },
    { "col:1,2,3;rm:9", "ck:3", "3" },
    { "col:1,2,3;rm:9", "fl:3", "3=103" },
    { "col:1,2,3;rm:9", "flk:3", "3" },
    { "col:1,2,3;rm:9", "he:3", "~" },
    { "col:1,2,3;rm:9", "hk:3", "~" },
    { "col:1,2,3;rm:9", "lo:3", "2=102" },
    { "col:1,2,3;rm:9", "lok:3", "2" },
    { "col:1,2,3;rm:9", "get:5", "~" },
    { "col:1,2,3;rm:9", "has:5", "false" },
    { "col:1,2,3;rm:9", "ce:5", "~" },
    { "col:1,2,3;rm:9", "ck:5", "~" },
    { "col:1,2,3;rm:9", "fl:5", "3=103" },
    { "col:1,2,3;rm:9", "flk:5", "3" },
    { "col:1,2,3;rm:9", "he:5", "~" },
    { "col:1,2,3;rm:9", "hk:5", "~" },
    { "col:1,2,3;rm:9", "lo:5", "3=103" },
    { "col:1,2,3;rm:9", "lok:5", "3" },
    { "col:1,2,3;rm:9", "get:9", "~" },
    { "col:1,2,3;rm:9", "has:9", "false" },
    { "col:1,2,3;rm:9", "ce:9", "~" },
    { "col:1,2,3;rm:9", "ck:9", "~" },
    { "col:1,2,3;rm:9", "fl:9", "3=103" },
    { "col:1,2,3;rm:9", "flk:9", "3" },
    { "col:1,2,3;rm:9", "he:9", "~" },
    { "col:1,2,3;rm:9", "hk:9", "~" },
    { "col:1,2,3;rm:9", "lo:9", "3=103" },
    { "col:1,2,3;rm:9", "lok:9", "3" },
    { "col:1,2,3;rm:9", "hasv:0", "false" },
    { "col:1,2,3;rm:9", "hasv:1", "false" },
    { "col:1,2,3;rm:9", "hasv:2", "false" },
    { "col:1,2,3;rm:9", "hasv:3", "false" },
    { "col:1,2,3;rm:9", "hasv:5", "false" },
    { "col:1,2,3;rm:9", "hasv:9", "false" },
    { "col:1,2,3;rm:9", "hasv:101", "true" },
    { "col:1,2,3;rm:9", "hasv:~", "false" },
    { "col:1,2,3;rm:9", "get:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "has:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "ce:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "fl:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "he:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "lo:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "do:p:4", "~" },
    { "col:1,2,3;rm:9", "do:p:2", "102" },
    { "col:1,2,3;rm:9", "do:rm:2", "102" },
    { "col:1,2,3;rm:9", "do:pfe", "1=101" },
    { "col:1,2,3;rm:9", "do:ple", "3=103" },
    { "col:1,2,3;rm:9", "do:cl", "done" },
    { "col:1,2,3;rm:9", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "do:pal:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "do:pa:~", "!NullPointerException" },
    { "col:1,2,3;cl", "str", "{}" },
    { "col:1,2,3;cl", "size", "0" },
    { "col:1,2,3;cl", "empty", "true" },
    { "col:1,2,3;cl", "hash", "0" },
    { "col:1,2,3;cl", "fk", "!NoSuchElementException" },
    { "col:1,2,3;cl", "lk", "!NoSuchElementException" },
    { "col:1,2,3;cl", "fe", "~" },
    { "col:1,2,3;cl", "le", "~" },
    { "col:1,2,3;cl", "ks", "[]" },
    { "col:1,2,3;cl", "allv", "[]" },
    { "col:1,2,3;cl", "es", "[]" },
    { "col:1,2,3;cl", "esit", "" },
    { "col:1,2,3;cl", "dks", "[]" },
    { "col:1,2,3;cl", "eqself", "true" },
    { "col:1,2,3;cl", "get:0", "~" },
    { "col:1,2,3;cl", "has:0", "false" },
    { "col:1,2,3;cl", "ce:0", "~" },
    { "col:1,2,3;cl", "ck:0", "~" },
    { "col:1,2,3;cl", "fl:0", "~" },
    { "col:1,2,3;cl", "flk:0", "~" },
    { "col:1,2,3;cl", "he:0", "~" },
    { "col:1,2,3;cl", "hk:0", "~" },
    { "col:1,2,3;cl", "lo:0", "~" },
    { "col:1,2,3;cl", "lok:0", "~" },
    { "col:1,2,3;cl", "get:1", "~" },
    { "col:1,2,3;cl", "has:1", "false" },
    { "col:1,2,3;cl", "ce:1", "~" },
    { "col:1,2,3;cl", "ck:1", "~" },
    { "col:1,2,3;cl", "fl:1", "~" },
    { "col:1,2,3;cl", "flk:1", "~" },
    { "col:1,2,3;cl", "he:1", "~" },
    { "col:1,2,3;cl", "hk:1", "~" },
    { "col:1,2,3;cl", "lo:1", "~" },
    { "col:1,2,3;cl", "lok:1", "~" },
    { "col:1,2,3;cl", "get:2", "~" },
    { "col:1,2,3;cl", "has:2", "false" },
    { "col:1,2,3;cl", "ce:2", "~" },
    { "col:1,2,3;cl", "ck:2", "~" },
    { "col:1,2,3;cl", "fl:2", "~" },
    { "col:1,2,3;cl", "flk:2", "~" },
    { "col:1,2,3;cl", "he:2", "~" },
    { "col:1,2,3;cl", "hk:2", "~" },
    { "col:1,2,3;cl", "lo:2", "~" },
    { "col:1,2,3;cl", "lok:2", "~" },
    { "col:1,2,3;cl", "get:3", "~" },
    { "col:1,2,3;cl", "has:3", "false" },
    { "col:1,2,3;cl", "ce:3", "~" },
    { "col:1,2,3;cl", "ck:3", "~" },
    { "col:1,2,3;cl", "fl:3", "~" },
    { "col:1,2,3;cl", "flk:3", "~" },
    { "col:1,2,3;cl", "he:3", "~" },
    { "col:1,2,3;cl", "hk:3", "~" },
    { "col:1,2,3;cl", "lo:3", "~" },
    { "col:1,2,3;cl", "lok:3", "~" },
    { "col:1,2,3;cl", "get:5", "~" },
    { "col:1,2,3;cl", "has:5", "false" },
    { "col:1,2,3;cl", "ce:5", "~" },
    { "col:1,2,3;cl", "ck:5", "~" },
    { "col:1,2,3;cl", "fl:5", "~" },
    { "col:1,2,3;cl", "flk:5", "~" },
    { "col:1,2,3;cl", "he:5", "~" },
    { "col:1,2,3;cl", "hk:5", "~" },
    { "col:1,2,3;cl", "lo:5", "~" },
    { "col:1,2,3;cl", "lok:5", "~" },
    { "col:1,2,3;cl", "get:9", "~" },
    { "col:1,2,3;cl", "has:9", "false" },
    { "col:1,2,3;cl", "ce:9", "~" },
    { "col:1,2,3;cl", "ck:9", "~" },
    { "col:1,2,3;cl", "fl:9", "~" },
    { "col:1,2,3;cl", "flk:9", "~" },
    { "col:1,2,3;cl", "he:9", "~" },
    { "col:1,2,3;cl", "hk:9", "~" },
    { "col:1,2,3;cl", "lo:9", "~" },
    { "col:1,2,3;cl", "lok:9", "~" },
    { "col:1,2,3;cl", "hasv:0", "false" },
    { "col:1,2,3;cl", "hasv:1", "false" },
    { "col:1,2,3;cl", "hasv:2", "false" },
    { "col:1,2,3;cl", "hasv:3", "false" },
    { "col:1,2,3;cl", "hasv:5", "false" },
    { "col:1,2,3;cl", "hasv:9", "false" },
    { "col:1,2,3;cl", "hasv:101", "false" },
    { "col:1,2,3;cl", "hasv:~", "false" },
    { "col:1,2,3;cl", "get:~", "!NullPointerException" },
    { "col:1,2,3;cl", "has:~", "!NullPointerException" },
    { "col:1,2,3;cl", "ce:~", "~" },
    { "col:1,2,3;cl", "fl:~", "~" },
    { "col:1,2,3;cl", "he:~", "~" },
    { "col:1,2,3;cl", "lo:~", "~" },
    { "col:1,2,3;cl", "do:p:4", "~" },
    { "col:1,2,3;cl", "do:p:2", "~" },
    { "col:1,2,3;cl", "do:rm:2", "~" },
    { "col:1,2,3;cl", "do:pfe", "~" },
    { "col:1,2,3;cl", "do:ple", "~" },
    { "col:1,2,3;cl", "do:cl", "done" },
    { "col:1,2,3;cl", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;cl", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;cl", "do:pal:~", "!NullPointerException" },
    { "col:1,2,3;cl", "do:pa:~", "!NullPointerException" },
    { "col:1,2,3;pfe", "str", "{2=102, 3=103}" },
    { "col:1,2,3;pfe", "size", "2" },
    { "col:1,2,3;pfe", "empty", "false" },
    { "col:1,2,3;pfe", "hash", "200" },
    { "col:1,2,3;pfe", "fk", "2" },
    { "col:1,2,3;pfe", "lk", "3" },
    { "col:1,2,3;pfe", "fe", "2=102" },
    { "col:1,2,3;pfe", "le", "3=103" },
    { "col:1,2,3;pfe", "ks", "[2, 3]" },
    { "col:1,2,3;pfe", "allv", "[102, 103]" },
    { "col:1,2,3;pfe", "es", "[2=102, 3=103]" },
    { "col:1,2,3;pfe", "esit", "2=102,3=103" },
    { "col:1,2,3;pfe", "dks", "[3, 2]" },
    { "col:1,2,3;pfe", "eqself", "true" },
    { "col:1,2,3;pfe", "get:0", "~" },
    { "col:1,2,3;pfe", "has:0", "false" },
    { "col:1,2,3;pfe", "ce:0", "2=102" },
    { "col:1,2,3;pfe", "ck:0", "2" },
    { "col:1,2,3;pfe", "fl:0", "~" },
    { "col:1,2,3;pfe", "flk:0", "~" },
    { "col:1,2,3;pfe", "he:0", "2=102" },
    { "col:1,2,3;pfe", "hk:0", "2" },
    { "col:1,2,3;pfe", "lo:0", "~" },
    { "col:1,2,3;pfe", "lok:0", "~" },
    { "col:1,2,3;pfe", "get:1", "~" },
    { "col:1,2,3;pfe", "has:1", "false" },
    { "col:1,2,3;pfe", "ce:1", "2=102" },
    { "col:1,2,3;pfe", "ck:1", "2" },
    { "col:1,2,3;pfe", "fl:1", "~" },
    { "col:1,2,3;pfe", "flk:1", "~" },
    { "col:1,2,3;pfe", "he:1", "2=102" },
    { "col:1,2,3;pfe", "hk:1", "2" },
    { "col:1,2,3;pfe", "lo:1", "~" },
    { "col:1,2,3;pfe", "lok:1", "~" },
    { "col:1,2,3;pfe", "get:2", "102" },
    { "col:1,2,3;pfe", "has:2", "true" },
    { "col:1,2,3;pfe", "ce:2", "2=102" },
    { "col:1,2,3;pfe", "ck:2", "2" },
    { "col:1,2,3;pfe", "fl:2", "2=102" },
    { "col:1,2,3;pfe", "flk:2", "2" },
    { "col:1,2,3;pfe", "he:2", "3=103" },
    { "col:1,2,3;pfe", "hk:2", "3" },
    { "col:1,2,3;pfe", "lo:2", "~" },
    { "col:1,2,3;pfe", "lok:2", "~" },
    { "col:1,2,3;pfe", "get:3", "103" },
    { "col:1,2,3;pfe", "has:3", "true" },
    { "col:1,2,3;pfe", "ce:3", "3=103" },
    { "col:1,2,3;pfe", "ck:3", "3" },
    { "col:1,2,3;pfe", "fl:3", "3=103" },
    { "col:1,2,3;pfe", "flk:3", "3" },
    { "col:1,2,3;pfe", "he:3", "~" },
    { "col:1,2,3;pfe", "hk:3", "~" },
    { "col:1,2,3;pfe", "lo:3", "2=102" },
    { "col:1,2,3;pfe", "lok:3", "2" },
    { "col:1,2,3;pfe", "get:5", "~" },
    { "col:1,2,3;pfe", "has:5", "false" },
    { "col:1,2,3;pfe", "ce:5", "~" },
    { "col:1,2,3;pfe", "ck:5", "~" },
    { "col:1,2,3;pfe", "fl:5", "3=103" },
    { "col:1,2,3;pfe", "flk:5", "3" },
    { "col:1,2,3;pfe", "he:5", "~" },
    { "col:1,2,3;pfe", "hk:5", "~" },
    { "col:1,2,3;pfe", "lo:5", "3=103" },
    { "col:1,2,3;pfe", "lok:5", "3" },
    { "col:1,2,3;pfe", "get:9", "~" },
    { "col:1,2,3;pfe", "has:9", "false" },
    { "col:1,2,3;pfe", "ce:9", "~" },
    { "col:1,2,3;pfe", "ck:9", "~" },
    { "col:1,2,3;pfe", "fl:9", "3=103" },
    { "col:1,2,3;pfe", "flk:9", "3" },
    { "col:1,2,3;pfe", "he:9", "~" },
    { "col:1,2,3;pfe", "hk:9", "~" },
    { "col:1,2,3;pfe", "lo:9", "3=103" },
    { "col:1,2,3;pfe", "lok:9", "3" },
    { "col:1,2,3;pfe", "hasv:0", "false" },
    { "col:1,2,3;pfe", "hasv:1", "false" },
    { "col:1,2,3;pfe", "hasv:2", "false" },
    { "col:1,2,3;pfe", "hasv:3", "false" },
    { "col:1,2,3;pfe", "hasv:5", "false" },
    { "col:1,2,3;pfe", "hasv:9", "false" },
    { "col:1,2,3;pfe", "hasv:101", "false" },
    { "col:1,2,3;pfe", "hasv:~", "false" },
    { "col:1,2,3;pfe", "get:~", "!NullPointerException" },
    { "col:1,2,3;pfe", "has:~", "!NullPointerException" },
    { "col:1,2,3;pfe", "ce:~", "!NullPointerException" },
    { "col:1,2,3;pfe", "fl:~", "!NullPointerException" },
    { "col:1,2,3;pfe", "he:~", "!NullPointerException" },
    { "col:1,2,3;pfe", "lo:~", "!NullPointerException" },
    { "col:1,2,3;pfe", "do:p:4", "~" },
    { "col:1,2,3;pfe", "do:p:2", "102" },
    { "col:1,2,3;pfe", "do:rm:2", "102" },
    { "col:1,2,3;pfe", "do:pfe", "2=102" },
    { "col:1,2,3;pfe", "do:ple", "3=103" },
    { "col:1,2,3;pfe", "do:cl", "done" },
    { "col:1,2,3;pfe", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;pfe", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;pfe", "do:pal:~", "!NullPointerException" },
    { "col:1,2,3;pfe", "do:pa:~", "!NullPointerException" },
    { "col:1,2,3;ple", "str", "{1=101, 2=102}" },
    { "col:1,2,3;ple", "size", "2" },
    { "col:1,2,3;ple", "empty", "false" },
    { "col:1,2,3;ple", "hash", "200" },
    { "col:1,2,3;ple", "fk", "1" },
    { "col:1,2,3;ple", "lk", "2" },
    { "col:1,2,3;ple", "fe", "1=101" },
    { "col:1,2,3;ple", "le", "2=102" },
    { "col:1,2,3;ple", "ks", "[1, 2]" },
    { "col:1,2,3;ple", "allv", "[101, 102]" },
    { "col:1,2,3;ple", "es", "[1=101, 2=102]" },
    { "col:1,2,3;ple", "esit", "1=101,2=102" },
    { "col:1,2,3;ple", "dks", "[2, 1]" },
    { "col:1,2,3;ple", "eqself", "true" },
    { "col:1,2,3;ple", "get:0", "~" },
    { "col:1,2,3;ple", "has:0", "false" },
    { "col:1,2,3;ple", "ce:0", "1=101" },
    { "col:1,2,3;ple", "ck:0", "1" },
    { "col:1,2,3;ple", "fl:0", "~" },
    { "col:1,2,3;ple", "flk:0", "~" },
    { "col:1,2,3;ple", "he:0", "1=101" },
    { "col:1,2,3;ple", "hk:0", "1" },
    { "col:1,2,3;ple", "lo:0", "~" },
    { "col:1,2,3;ple", "lok:0", "~" },
    { "col:1,2,3;ple", "get:1", "101" },
    { "col:1,2,3;ple", "has:1", "true" },
    { "col:1,2,3;ple", "ce:1", "1=101" },
    { "col:1,2,3;ple", "ck:1", "1" },
    { "col:1,2,3;ple", "fl:1", "1=101" },
    { "col:1,2,3;ple", "flk:1", "1" },
    { "col:1,2,3;ple", "he:1", "2=102" },
    { "col:1,2,3;ple", "hk:1", "2" },
    { "col:1,2,3;ple", "lo:1", "~" },
    { "col:1,2,3;ple", "lok:1", "~" },
    { "col:1,2,3;ple", "get:2", "102" },
    { "col:1,2,3;ple", "has:2", "true" },
    { "col:1,2,3;ple", "ce:2", "2=102" },
    { "col:1,2,3;ple", "ck:2", "2" },
    { "col:1,2,3;ple", "fl:2", "2=102" },
    { "col:1,2,3;ple", "flk:2", "2" },
    { "col:1,2,3;ple", "he:2", "~" },
    { "col:1,2,3;ple", "hk:2", "~" },
    { "col:1,2,3;ple", "lo:2", "1=101" },
    { "col:1,2,3;ple", "lok:2", "1" },
    { "col:1,2,3;ple", "get:3", "~" },
    { "col:1,2,3;ple", "has:3", "false" },
    { "col:1,2,3;ple", "ce:3", "~" },
    { "col:1,2,3;ple", "ck:3", "~" },
    { "col:1,2,3;ple", "fl:3", "2=102" },
    { "col:1,2,3;ple", "flk:3", "2" },
    { "col:1,2,3;ple", "he:3", "~" },
    { "col:1,2,3;ple", "hk:3", "~" },
    { "col:1,2,3;ple", "lo:3", "2=102" },
    { "col:1,2,3;ple", "lok:3", "2" },
    { "col:1,2,3;ple", "get:5", "~" },
    { "col:1,2,3;ple", "has:5", "false" },
    { "col:1,2,3;ple", "ce:5", "~" },
    { "col:1,2,3;ple", "ck:5", "~" },
    { "col:1,2,3;ple", "fl:5", "2=102" },
    { "col:1,2,3;ple", "flk:5", "2" },
    { "col:1,2,3;ple", "he:5", "~" },
    { "col:1,2,3;ple", "hk:5", "~" },
    { "col:1,2,3;ple", "lo:5", "2=102" },
    { "col:1,2,3;ple", "lok:5", "2" },
    { "col:1,2,3;ple", "get:9", "~" },
    { "col:1,2,3;ple", "has:9", "false" },
    { "col:1,2,3;ple", "ce:9", "~" },
    { "col:1,2,3;ple", "ck:9", "~" },
    { "col:1,2,3;ple", "fl:9", "2=102" },
    { "col:1,2,3;ple", "flk:9", "2" },
    { "col:1,2,3;ple", "he:9", "~" },
    { "col:1,2,3;ple", "hk:9", "~" },
    { "col:1,2,3;ple", "lo:9", "2=102" },
    { "col:1,2,3;ple", "lok:9", "2" },
    { "col:1,2,3;ple", "hasv:0", "false" },
    { "col:1,2,3;ple", "hasv:1", "false" },
    { "col:1,2,3;ple", "hasv:2", "false" },
    { "col:1,2,3;ple", "hasv:3", "false" },
    { "col:1,2,3;ple", "hasv:5", "false" },
    { "col:1,2,3;ple", "hasv:9", "false" },
    { "col:1,2,3;ple", "hasv:101", "true" },
    { "col:1,2,3;ple", "hasv:~", "false" },
    { "col:1,2,3;ple", "get:~", "!NullPointerException" },
    { "col:1,2,3;ple", "has:~", "!NullPointerException" },
    { "col:1,2,3;ple", "ce:~", "!NullPointerException" },
    { "col:1,2,3;ple", "fl:~", "!NullPointerException" },
    { "col:1,2,3;ple", "he:~", "!NullPointerException" },
    { "col:1,2,3;ple", "lo:~", "!NullPointerException" },
    { "col:1,2,3;ple", "do:p:4", "~" },
    { "col:1,2,3;ple", "do:p:2", "102" },
    { "col:1,2,3;ple", "do:rm:2", "102" },
    { "col:1,2,3;ple", "do:pfe", "1=101" },
    { "col:1,2,3;ple", "do:ple", "2=102" },
    { "col:1,2,3;ple", "do:cl", "done" },
    { "col:1,2,3;ple", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;ple", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;ple", "do:pal:~", "!NullPointerException" },
    { "col:1,2,3;ple", "do:pa:~", "!NullPointerException" },
    { "col:1,2,3;pfe;pfe", "str", "{3=103}" },
    { "col:1,2,3;pfe;pfe", "size", "1" },
    { "col:1,2,3;pfe;pfe", "empty", "false" },
    { "col:1,2,3;pfe;pfe", "hash", "100" },
    { "col:1,2,3;pfe;pfe", "fk", "3" },
    { "col:1,2,3;pfe;pfe", "lk", "3" },
    { "col:1,2,3;pfe;pfe", "fe", "3=103" },
    { "col:1,2,3;pfe;pfe", "le", "3=103" },
    { "col:1,2,3;pfe;pfe", "ks", "[3]" },
    { "col:1,2,3;pfe;pfe", "allv", "[103]" },
    { "col:1,2,3;pfe;pfe", "es", "[3=103]" },
    { "col:1,2,3;pfe;pfe", "esit", "3=103" },
    { "col:1,2,3;pfe;pfe", "dks", "[3]" },
    { "col:1,2,3;pfe;pfe", "eqself", "true" },
    { "col:1,2,3;pfe;pfe", "get:0", "~" },
    { "col:1,2,3;pfe;pfe", "has:0", "false" },
    { "col:1,2,3;pfe;pfe", "ce:0", "3=103" },
    { "col:1,2,3;pfe;pfe", "ck:0", "3" },
    { "col:1,2,3;pfe;pfe", "fl:0", "~" },
    { "col:1,2,3;pfe;pfe", "flk:0", "~" },
    { "col:1,2,3;pfe;pfe", "he:0", "3=103" },
    { "col:1,2,3;pfe;pfe", "hk:0", "3" },
    { "col:1,2,3;pfe;pfe", "lo:0", "~" },
    { "col:1,2,3;pfe;pfe", "lok:0", "~" },
    { "col:1,2,3;pfe;pfe", "get:1", "~" },
    { "col:1,2,3;pfe;pfe", "has:1", "false" },
    { "col:1,2,3;pfe;pfe", "ce:1", "3=103" },
    { "col:1,2,3;pfe;pfe", "ck:1", "3" },
    { "col:1,2,3;pfe;pfe", "fl:1", "~" },
    { "col:1,2,3;pfe;pfe", "flk:1", "~" },
    { "col:1,2,3;pfe;pfe", "he:1", "3=103" },
    { "col:1,2,3;pfe;pfe", "hk:1", "3" },
    { "col:1,2,3;pfe;pfe", "lo:1", "~" },
    { "col:1,2,3;pfe;pfe", "lok:1", "~" },
    { "col:1,2,3;pfe;pfe", "get:2", "~" },
    { "col:1,2,3;pfe;pfe", "has:2", "false" },
    { "col:1,2,3;pfe;pfe", "ce:2", "3=103" },
    { "col:1,2,3;pfe;pfe", "ck:2", "3" },
    { "col:1,2,3;pfe;pfe", "fl:2", "~" },
    { "col:1,2,3;pfe;pfe", "flk:2", "~" },
    { "col:1,2,3;pfe;pfe", "he:2", "3=103" },
    { "col:1,2,3;pfe;pfe", "hk:2", "3" },
    { "col:1,2,3;pfe;pfe", "lo:2", "~" },
    { "col:1,2,3;pfe;pfe", "lok:2", "~" },
    { "col:1,2,3;pfe;pfe", "get:3", "103" },
    { "col:1,2,3;pfe;pfe", "has:3", "true" },
    { "col:1,2,3;pfe;pfe", "ce:3", "3=103" },
    { "col:1,2,3;pfe;pfe", "ck:3", "3" },
    { "col:1,2,3;pfe;pfe", "fl:3", "3=103" },
    { "col:1,2,3;pfe;pfe", "flk:3", "3" },
    { "col:1,2,3;pfe;pfe", "he:3", "~" },
    { "col:1,2,3;pfe;pfe", "hk:3", "~" },
    { "col:1,2,3;pfe;pfe", "lo:3", "~" },
    { "col:1,2,3;pfe;pfe", "lok:3", "~" },
    { "col:1,2,3;pfe;pfe", "get:5", "~" },
    { "col:1,2,3;pfe;pfe", "has:5", "false" },
    { "col:1,2,3;pfe;pfe", "ce:5", "~" },
    { "col:1,2,3;pfe;pfe", "ck:5", "~" },
    { "col:1,2,3;pfe;pfe", "fl:5", "3=103" },
    { "col:1,2,3;pfe;pfe", "flk:5", "3" },
    { "col:1,2,3;pfe;pfe", "he:5", "~" },
    { "col:1,2,3;pfe;pfe", "hk:5", "~" },
    { "col:1,2,3;pfe;pfe", "lo:5", "3=103" },
    { "col:1,2,3;pfe;pfe", "lok:5", "3" },
    { "col:1,2,3;pfe;pfe", "get:9", "~" },
    { "col:1,2,3;pfe;pfe", "has:9", "false" },
    { "col:1,2,3;pfe;pfe", "ce:9", "~" },
    { "col:1,2,3;pfe;pfe", "ck:9", "~" },
    { "col:1,2,3;pfe;pfe", "fl:9", "3=103" },
    { "col:1,2,3;pfe;pfe", "flk:9", "3" },
    { "col:1,2,3;pfe;pfe", "he:9", "~" },
    { "col:1,2,3;pfe;pfe", "hk:9", "~" },
    { "col:1,2,3;pfe;pfe", "lo:9", "3=103" },
    { "col:1,2,3;pfe;pfe", "lok:9", "3" },
    { "col:1,2,3;pfe;pfe", "hasv:0", "false" },
    { "col:1,2,3;pfe;pfe", "hasv:1", "false" },
    { "col:1,2,3;pfe;pfe", "hasv:2", "false" },
    { "col:1,2,3;pfe;pfe", "hasv:3", "false" },
    { "col:1,2,3;pfe;pfe", "hasv:5", "false" },
    { "col:1,2,3;pfe;pfe", "hasv:9", "false" },
    { "col:1,2,3;pfe;pfe", "hasv:101", "false" },
    { "col:1,2,3;pfe;pfe", "hasv:~", "false" },
    { "col:1,2,3;pfe;pfe", "get:~", "!NullPointerException" },
    { "col:1,2,3;pfe;pfe", "has:~", "!NullPointerException" },
    { "col:1,2,3;pfe;pfe", "ce:~", "!NullPointerException" },
    { "col:1,2,3;pfe;pfe", "fl:~", "!NullPointerException" },
    { "col:1,2,3;pfe;pfe", "he:~", "!NullPointerException" },
    { "col:1,2,3;pfe;pfe", "lo:~", "!NullPointerException" },
    { "col:1,2,3;pfe;pfe", "do:p:4", "~" },
    { "col:1,2,3;pfe;pfe", "do:p:2", "~" },
    { "col:1,2,3;pfe;pfe", "do:rm:2", "~" },
    { "col:1,2,3;pfe;pfe", "do:pfe", "3=103" },
    { "col:1,2,3;pfe;pfe", "do:ple", "3=103" },
    { "col:1,2,3;pfe;pfe", "do:cl", "done" },
    { "col:1,2,3;pfe;pfe", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;pfe;pfe", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;pfe;pfe", "do:pal:~", "!NullPointerException" },
    { "col:1,2,3;pfe;pfe", "do:pa:~", "!NullPointerException" },
    { "col:1,2,3;pfe;ple", "str", "{2=102}" },
    { "col:1,2,3;pfe;ple", "size", "1" },
    { "col:1,2,3;pfe;ple", "empty", "false" },
    { "col:1,2,3;pfe;ple", "hash", "100" },
    { "col:1,2,3;pfe;ple", "fk", "2" },
    { "col:1,2,3;pfe;ple", "lk", "2" },
    { "col:1,2,3;pfe;ple", "fe", "2=102" },
    { "col:1,2,3;pfe;ple", "le", "2=102" },
    { "col:1,2,3;pfe;ple", "ks", "[2]" },
    { "col:1,2,3;pfe;ple", "allv", "[102]" },
    { "col:1,2,3;pfe;ple", "es", "[2=102]" },
    { "col:1,2,3;pfe;ple", "esit", "2=102" },
    { "col:1,2,3;pfe;ple", "dks", "[2]" },
    { "col:1,2,3;pfe;ple", "eqself", "true" },
    { "col:1,2,3;pfe;ple", "get:0", "~" },
    { "col:1,2,3;pfe;ple", "has:0", "false" },
    { "col:1,2,3;pfe;ple", "ce:0", "2=102" },
    { "col:1,2,3;pfe;ple", "ck:0", "2" },
    { "col:1,2,3;pfe;ple", "fl:0", "~" },
    { "col:1,2,3;pfe;ple", "flk:0", "~" },
    { "col:1,2,3;pfe;ple", "he:0", "2=102" },
    { "col:1,2,3;pfe;ple", "hk:0", "2" },
    { "col:1,2,3;pfe;ple", "lo:0", "~" },
    { "col:1,2,3;pfe;ple", "lok:0", "~" },
    { "col:1,2,3;pfe;ple", "get:1", "~" },
    { "col:1,2,3;pfe;ple", "has:1", "false" },
    { "col:1,2,3;pfe;ple", "ce:1", "2=102" },
    { "col:1,2,3;pfe;ple", "ck:1", "2" },
    { "col:1,2,3;pfe;ple", "fl:1", "~" },
    { "col:1,2,3;pfe;ple", "flk:1", "~" },
    { "col:1,2,3;pfe;ple", "he:1", "2=102" },
    { "col:1,2,3;pfe;ple", "hk:1", "2" },
    { "col:1,2,3;pfe;ple", "lo:1", "~" },
    { "col:1,2,3;pfe;ple", "lok:1", "~" },
    { "col:1,2,3;pfe;ple", "get:2", "102" },
    { "col:1,2,3;pfe;ple", "has:2", "true" },
    { "col:1,2,3;pfe;ple", "ce:2", "2=102" },
    { "col:1,2,3;pfe;ple", "ck:2", "2" },
    { "col:1,2,3;pfe;ple", "fl:2", "2=102" },
    { "col:1,2,3;pfe;ple", "flk:2", "2" },
    { "col:1,2,3;pfe;ple", "he:2", "~" },
    { "col:1,2,3;pfe;ple", "hk:2", "~" },
    { "col:1,2,3;pfe;ple", "lo:2", "~" },
    { "col:1,2,3;pfe;ple", "lok:2", "~" },
    { "col:1,2,3;pfe;ple", "get:3", "~" },
    { "col:1,2,3;pfe;ple", "has:3", "false" },
    { "col:1,2,3;pfe;ple", "ce:3", "~" },
    { "col:1,2,3;pfe;ple", "ck:3", "~" },
    { "col:1,2,3;pfe;ple", "fl:3", "2=102" },
    { "col:1,2,3;pfe;ple", "flk:3", "2" },
    { "col:1,2,3;pfe;ple", "he:3", "~" },
    { "col:1,2,3;pfe;ple", "hk:3", "~" },
    { "col:1,2,3;pfe;ple", "lo:3", "2=102" },
    { "col:1,2,3;pfe;ple", "lok:3", "2" },
    { "col:1,2,3;pfe;ple", "get:5", "~" },
    { "col:1,2,3;pfe;ple", "has:5", "false" },
    { "col:1,2,3;pfe;ple", "ce:5", "~" },
    { "col:1,2,3;pfe;ple", "ck:5", "~" },
    { "col:1,2,3;pfe;ple", "fl:5", "2=102" },
    { "col:1,2,3;pfe;ple", "flk:5", "2" },
    { "col:1,2,3;pfe;ple", "he:5", "~" },
    { "col:1,2,3;pfe;ple", "hk:5", "~" },
    { "col:1,2,3;pfe;ple", "lo:5", "2=102" },
    { "col:1,2,3;pfe;ple", "lok:5", "2" },
    { "col:1,2,3;pfe;ple", "get:9", "~" },
    { "col:1,2,3;pfe;ple", "has:9", "false" },
    { "col:1,2,3;pfe;ple", "ce:9", "~" },
    { "col:1,2,3;pfe;ple", "ck:9", "~" },
    { "col:1,2,3;pfe;ple", "fl:9", "2=102" },
    { "col:1,2,3;pfe;ple", "flk:9", "2" },
    { "col:1,2,3;pfe;ple", "he:9", "~" },
    { "col:1,2,3;pfe;ple", "hk:9", "~" },
    { "col:1,2,3;pfe;ple", "lo:9", "2=102" },
    { "col:1,2,3;pfe;ple", "lok:9", "2" },
    { "col:1,2,3;pfe;ple", "hasv:0", "false" },
    { "col:1,2,3;pfe;ple", "hasv:1", "false" },
    { "col:1,2,3;pfe;ple", "hasv:2", "false" },
    { "col:1,2,3;pfe;ple", "hasv:3", "false" },
    { "col:1,2,3;pfe;ple", "hasv:5", "false" },
    { "col:1,2,3;pfe;ple", "hasv:9", "false" },
    { "col:1,2,3;pfe;ple", "hasv:101", "false" },
    { "col:1,2,3;pfe;ple", "hasv:~", "false" },
    { "col:1,2,3;pfe;ple", "get:~", "!NullPointerException" },
    { "col:1,2,3;pfe;ple", "has:~", "!NullPointerException" },
    { "col:1,2,3;pfe;ple", "ce:~", "!NullPointerException" },
    { "col:1,2,3;pfe;ple", "fl:~", "!NullPointerException" },
    { "col:1,2,3;pfe;ple", "he:~", "!NullPointerException" },
    { "col:1,2,3;pfe;ple", "lo:~", "!NullPointerException" },
    { "col:1,2,3;pfe;ple", "do:p:4", "~" },
    { "col:1,2,3;pfe;ple", "do:p:2", "102" },
    { "col:1,2,3;pfe;ple", "do:rm:2", "102" },
    { "col:1,2,3;pfe;ple", "do:pfe", "2=102" },
    { "col:1,2,3;pfe;ple", "do:ple", "2=102" },
    { "col:1,2,3;pfe;ple", "do:cl", "done" },
    { "col:1,2,3;pfe;ple", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;pfe;ple", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;pfe;ple", "do:pal:~", "!NullPointerException" },
    { "col:1,2,3;pfe;ple", "do:pa:~", "!NullPointerException" },
    { "col:1,2,3;pa:2;pa:9", "str", "{1=101, 2=102, 3=103, 9=109}" },
    { "col:1,2,3;pa:2;pa:9", "size", "4" },
    { "col:1,2,3;pa:2;pa:9", "empty", "false" },
    { "col:1,2,3;pa:2;pa:9", "hash", "400" },
    { "col:1,2,3;pa:2;pa:9", "fk", "1" },
    { "col:1,2,3;pa:2;pa:9", "lk", "9" },
    { "col:1,2,3;pa:2;pa:9", "fe", "1=101" },
    { "col:1,2,3;pa:2;pa:9", "le", "9=109" },
    { "col:1,2,3;pa:2;pa:9", "ks", "[1, 2, 3, 9]" },
    { "col:1,2,3;pa:2;pa:9", "allv", "[101, 102, 103, 109]" },
    { "col:1,2,3;pa:2;pa:9", "es", "[1=101, 2=102, 3=103, 9=109]" },
    { "col:1,2,3;pa:2;pa:9", "esit", "1=101,2=102,3=103,9=109" },
    { "col:1,2,3;pa:2;pa:9", "dks", "[9, 3, 2, 1]" },
    { "col:1,2,3;pa:2;pa:9", "eqself", "true" },
    { "col:1,2,3;pa:2;pa:9", "get:0", "~" },
    { "col:1,2,3;pa:2;pa:9", "has:0", "false" },
    { "col:1,2,3;pa:2;pa:9", "ce:0", "1=101" },
    { "col:1,2,3;pa:2;pa:9", "ck:0", "1" },
    { "col:1,2,3;pa:2;pa:9", "fl:0", "~" },
    { "col:1,2,3;pa:2;pa:9", "flk:0", "~" },
    { "col:1,2,3;pa:2;pa:9", "he:0", "1=101" },
    { "col:1,2,3;pa:2;pa:9", "hk:0", "1" },
    { "col:1,2,3;pa:2;pa:9", "lo:0", "~" },
    { "col:1,2,3;pa:2;pa:9", "lok:0", "~" },
    { "col:1,2,3;pa:2;pa:9", "get:1", "101" },
    { "col:1,2,3;pa:2;pa:9", "has:1", "true" },
    { "col:1,2,3;pa:2;pa:9", "ce:1", "1=101" },
    { "col:1,2,3;pa:2;pa:9", "ck:1", "1" },
    { "col:1,2,3;pa:2;pa:9", "fl:1", "1=101" },
    { "col:1,2,3;pa:2;pa:9", "flk:1", "1" },
    { "col:1,2,3;pa:2;pa:9", "he:1", "2=102" },
    { "col:1,2,3;pa:2;pa:9", "hk:1", "2" },
    { "col:1,2,3;pa:2;pa:9", "lo:1", "~" },
    { "col:1,2,3;pa:2;pa:9", "lok:1", "~" },
    { "col:1,2,3;pa:2;pa:9", "get:2", "102" },
    { "col:1,2,3;pa:2;pa:9", "has:2", "true" },
    { "col:1,2,3;pa:2;pa:9", "ce:2", "2=102" },
    { "col:1,2,3;pa:2;pa:9", "ck:2", "2" },
    { "col:1,2,3;pa:2;pa:9", "fl:2", "2=102" },
    { "col:1,2,3;pa:2;pa:9", "flk:2", "2" },
    { "col:1,2,3;pa:2;pa:9", "he:2", "3=103" },
    { "col:1,2,3;pa:2;pa:9", "hk:2", "3" },
    { "col:1,2,3;pa:2;pa:9", "lo:2", "1=101" },
    { "col:1,2,3;pa:2;pa:9", "lok:2", "1" },
    { "col:1,2,3;pa:2;pa:9", "get:3", "103" },
    { "col:1,2,3;pa:2;pa:9", "has:3", "true" },
    { "col:1,2,3;pa:2;pa:9", "ce:3", "3=103" },
    { "col:1,2,3;pa:2;pa:9", "ck:3", "3" },
    { "col:1,2,3;pa:2;pa:9", "fl:3", "3=103" },
    { "col:1,2,3;pa:2;pa:9", "flk:3", "3" },
    { "col:1,2,3;pa:2;pa:9", "he:3", "9=109" },
    { "col:1,2,3;pa:2;pa:9", "hk:3", "9" },
    { "col:1,2,3;pa:2;pa:9", "lo:3", "2=102" },
    { "col:1,2,3;pa:2;pa:9", "lok:3", "2" },
    { "col:1,2,3;pa:2;pa:9", "get:5", "~" },
    { "col:1,2,3;pa:2;pa:9", "has:5", "false" },
    { "col:1,2,3;pa:2;pa:9", "ce:5", "9=109" },
    { "col:1,2,3;pa:2;pa:9", "ck:5", "9" },
    { "col:1,2,3;pa:2;pa:9", "fl:5", "3=103" },
    { "col:1,2,3;pa:2;pa:9", "flk:5", "3" },
    { "col:1,2,3;pa:2;pa:9", "he:5", "9=109" },
    { "col:1,2,3;pa:2;pa:9", "hk:5", "9" },
    { "col:1,2,3;pa:2;pa:9", "lo:5", "3=103" },
    { "col:1,2,3;pa:2;pa:9", "lok:5", "3" },
    { "col:1,2,3;pa:2;pa:9", "get:9", "109" },
    { "col:1,2,3;pa:2;pa:9", "has:9", "true" },
    { "col:1,2,3;pa:2;pa:9", "ce:9", "9=109" },
    { "col:1,2,3;pa:2;pa:9", "ck:9", "9" },
    { "col:1,2,3;pa:2;pa:9", "fl:9", "9=109" },
    { "col:1,2,3;pa:2;pa:9", "flk:9", "9" },
    { "col:1,2,3;pa:2;pa:9", "he:9", "~" },
    { "col:1,2,3;pa:2;pa:9", "hk:9", "~" },
    { "col:1,2,3;pa:2;pa:9", "lo:9", "3=103" },
    { "col:1,2,3;pa:2;pa:9", "lok:9", "3" },
    { "col:1,2,3;pa:2;pa:9", "hasv:0", "false" },
    { "col:1,2,3;pa:2;pa:9", "hasv:1", "false" },
    { "col:1,2,3;pa:2;pa:9", "hasv:2", "false" },
    { "col:1,2,3;pa:2;pa:9", "hasv:3", "false" },
    { "col:1,2,3;pa:2;pa:9", "hasv:5", "false" },
    { "col:1,2,3;pa:2;pa:9", "hasv:9", "false" },
    { "col:1,2,3;pa:2;pa:9", "hasv:101", "true" },
    { "col:1,2,3;pa:2;pa:9", "hasv:~", "false" },
    { "col:1,2,3;pa:2;pa:9", "get:~", "!NullPointerException" },
    { "col:1,2,3;pa:2;pa:9", "has:~", "!NullPointerException" },
    { "col:1,2,3;pa:2;pa:9", "ce:~", "!NullPointerException" },
    { "col:1,2,3;pa:2;pa:9", "fl:~", "!NullPointerException" },
    { "col:1,2,3;pa:2;pa:9", "he:~", "!NullPointerException" },
    { "col:1,2,3;pa:2;pa:9", "lo:~", "!NullPointerException" },
    { "col:1,2,3;pa:2;pa:9", "do:p:4", "~" },
    { "col:1,2,3;pa:2;pa:9", "do:p:2", "102" },
    { "col:1,2,3;pa:2;pa:9", "do:rm:2", "102" },
    { "col:1,2,3;pa:2;pa:9", "do:pfe", "1=101" },
    { "col:1,2,3;pa:2;pa:9", "do:ple", "9=109" },
    { "col:1,2,3;pa:2;pa:9", "do:cl", "done" },
    { "col:1,2,3;pa:2;pa:9", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;pa:2;pa:9", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;pa:2;pa:9", "do:pal:~", "!NullPointerException" },
    { "col:1,2,3;pa:2;pa:9", "do:pa:~", "!NullPointerException" },
    { "col:1,2;pal:3,4", "str", "{1=101, 2=102, 3=103, 4=104}" },
    { "col:1,2;pal:3,4", "size", "4" },
    { "col:1,2;pal:3,4", "empty", "false" },
    { "col:1,2;pal:3,4", "hash", "408" },
    { "col:1,2;pal:3,4", "fk", "1" },
    { "col:1,2;pal:3,4", "lk", "4" },
    { "col:1,2;pal:3,4", "fe", "1=101" },
    { "col:1,2;pal:3,4", "le", "4=104" },
    { "col:1,2;pal:3,4", "ks", "[1, 2, 3, 4]" },
    { "col:1,2;pal:3,4", "allv", "[101, 102, 103, 104]" },
    { "col:1,2;pal:3,4", "es", "[1=101, 2=102, 3=103, 4=104]" },
    { "col:1,2;pal:3,4", "esit", "1=101,2=102,3=103,4=104" },
    { "col:1,2;pal:3,4", "dks", "[4, 3, 2, 1]" },
    { "col:1,2;pal:3,4", "eqself", "true" },
    { "col:1,2;pal:3,4", "get:0", "~" },
    { "col:1,2;pal:3,4", "has:0", "false" },
    { "col:1,2;pal:3,4", "ce:0", "1=101" },
    { "col:1,2;pal:3,4", "ck:0", "1" },
    { "col:1,2;pal:3,4", "fl:0", "~" },
    { "col:1,2;pal:3,4", "flk:0", "~" },
    { "col:1,2;pal:3,4", "he:0", "1=101" },
    { "col:1,2;pal:3,4", "hk:0", "1" },
    { "col:1,2;pal:3,4", "lo:0", "~" },
    { "col:1,2;pal:3,4", "lok:0", "~" },
    { "col:1,2;pal:3,4", "get:1", "101" },
    { "col:1,2;pal:3,4", "has:1", "true" },
    { "col:1,2;pal:3,4", "ce:1", "1=101" },
    { "col:1,2;pal:3,4", "ck:1", "1" },
    { "col:1,2;pal:3,4", "fl:1", "1=101" },
    { "col:1,2;pal:3,4", "flk:1", "1" },
    { "col:1,2;pal:3,4", "he:1", "2=102" },
    { "col:1,2;pal:3,4", "hk:1", "2" },
    { "col:1,2;pal:3,4", "lo:1", "~" },
    { "col:1,2;pal:3,4", "lok:1", "~" },
    { "col:1,2;pal:3,4", "get:2", "102" },
    { "col:1,2;pal:3,4", "has:2", "true" },
    { "col:1,2;pal:3,4", "ce:2", "2=102" },
    { "col:1,2;pal:3,4", "ck:2", "2" },
    { "col:1,2;pal:3,4", "fl:2", "2=102" },
    { "col:1,2;pal:3,4", "flk:2", "2" },
    { "col:1,2;pal:3,4", "he:2", "3=103" },
    { "col:1,2;pal:3,4", "hk:2", "3" },
    { "col:1,2;pal:3,4", "lo:2", "1=101" },
    { "col:1,2;pal:3,4", "lok:2", "1" },
    { "col:1,2;pal:3,4", "get:3", "103" },
    { "col:1,2;pal:3,4", "has:3", "true" },
    { "col:1,2;pal:3,4", "ce:3", "3=103" },
    { "col:1,2;pal:3,4", "ck:3", "3" },
    { "col:1,2;pal:3,4", "fl:3", "3=103" },
    { "col:1,2;pal:3,4", "flk:3", "3" },
    { "col:1,2;pal:3,4", "he:3", "4=104" },
    { "col:1,2;pal:3,4", "hk:3", "4" },
    { "col:1,2;pal:3,4", "lo:3", "2=102" },
    { "col:1,2;pal:3,4", "lok:3", "2" },
    { "col:1,2;pal:3,4", "get:5", "~" },
    { "col:1,2;pal:3,4", "has:5", "false" },
    { "col:1,2;pal:3,4", "ce:5", "~" },
    { "col:1,2;pal:3,4", "ck:5", "~" },
    { "col:1,2;pal:3,4", "fl:5", "4=104" },
    { "col:1,2;pal:3,4", "flk:5", "4" },
    { "col:1,2;pal:3,4", "he:5", "~" },
    { "col:1,2;pal:3,4", "hk:5", "~" },
    { "col:1,2;pal:3,4", "lo:5", "4=104" },
    { "col:1,2;pal:3,4", "lok:5", "4" },
    { "col:1,2;pal:3,4", "get:9", "~" },
    { "col:1,2;pal:3,4", "has:9", "false" },
    { "col:1,2;pal:3,4", "ce:9", "~" },
    { "col:1,2;pal:3,4", "ck:9", "~" },
    { "col:1,2;pal:3,4", "fl:9", "4=104" },
    { "col:1,2;pal:3,4", "flk:9", "4" },
    { "col:1,2;pal:3,4", "he:9", "~" },
    { "col:1,2;pal:3,4", "hk:9", "~" },
    { "col:1,2;pal:3,4", "lo:9", "4=104" },
    { "col:1,2;pal:3,4", "lok:9", "4" },
    { "col:1,2;pal:3,4", "hasv:0", "false" },
    { "col:1,2;pal:3,4", "hasv:1", "false" },
    { "col:1,2;pal:3,4", "hasv:2", "false" },
    { "col:1,2;pal:3,4", "hasv:3", "false" },
    { "col:1,2;pal:3,4", "hasv:5", "false" },
    { "col:1,2;pal:3,4", "hasv:9", "false" },
    { "col:1,2;pal:3,4", "hasv:101", "true" },
    { "col:1,2;pal:3,4", "hasv:~", "false" },
    { "col:1,2;pal:3,4", "get:~", "!NullPointerException" },
    { "col:1,2;pal:3,4", "has:~", "!NullPointerException" },
    { "col:1,2;pal:3,4", "ce:~", "!NullPointerException" },
    { "col:1,2;pal:3,4", "fl:~", "!NullPointerException" },
    { "col:1,2;pal:3,4", "he:~", "!NullPointerException" },
    { "col:1,2;pal:3,4", "lo:~", "!NullPointerException" },
    { "col:1,2;pal:3,4", "do:p:4", "104" },
    { "col:1,2;pal:3,4", "do:p:2", "102" },
    { "col:1,2;pal:3,4", "do:rm:2", "102" },
    { "col:1,2;pal:3,4", "do:pfe", "1=101" },
    { "col:1,2;pal:3,4", "do:ple", "4=104" },
    { "col:1,2;pal:3,4", "do:cl", "done" },
    { "col:1,2;pal:3,4", "do:p:~", "!NullPointerException" },
    { "col:1,2;pal:3,4", "do:rm:~", "!NullPointerException" },
    { "col:1,2;pal:3,4", "do:pal:~", "!NullPointerException" },
    { "col:1,2;pal:3,4", "do:pa:~", "!NullPointerException" },
    { "col:1,2;pal:2=222,3", "str", "{1=101, 2=222, 3=103}" },
    { "col:1,2;pal:2=222,3", "size", "3" },
    { "col:1,2;pal:2=222,3", "empty", "false" },
    { "col:1,2;pal:2=222,3", "hash", "420" },
    { "col:1,2;pal:2=222,3", "fk", "1" },
    { "col:1,2;pal:2=222,3", "lk", "3" },
    { "col:1,2;pal:2=222,3", "fe", "1=101" },
    { "col:1,2;pal:2=222,3", "le", "3=103" },
    { "col:1,2;pal:2=222,3", "ks", "[1, 2, 3]" },
    { "col:1,2;pal:2=222,3", "allv", "[101, 222, 103]" },
    { "col:1,2;pal:2=222,3", "es", "[1=101, 2=222, 3=103]" },
    { "col:1,2;pal:2=222,3", "esit", "1=101,2=222,3=103" },
    { "col:1,2;pal:2=222,3", "dks", "[3, 2, 1]" },
    { "col:1,2;pal:2=222,3", "eqself", "true" },
    { "col:1,2;pal:2=222,3", "get:0", "~" },
    { "col:1,2;pal:2=222,3", "has:0", "false" },
    { "col:1,2;pal:2=222,3", "ce:0", "1=101" },
    { "col:1,2;pal:2=222,3", "ck:0", "1" },
    { "col:1,2;pal:2=222,3", "fl:0", "~" },
    { "col:1,2;pal:2=222,3", "flk:0", "~" },
    { "col:1,2;pal:2=222,3", "he:0", "1=101" },
    { "col:1,2;pal:2=222,3", "hk:0", "1" },
    { "col:1,2;pal:2=222,3", "lo:0", "~" },
    { "col:1,2;pal:2=222,3", "lok:0", "~" },
    { "col:1,2;pal:2=222,3", "get:1", "101" },
    { "col:1,2;pal:2=222,3", "has:1", "true" },
    { "col:1,2;pal:2=222,3", "ce:1", "1=101" },
    { "col:1,2;pal:2=222,3", "ck:1", "1" },
    { "col:1,2;pal:2=222,3", "fl:1", "1=101" },
    { "col:1,2;pal:2=222,3", "flk:1", "1" },
    { "col:1,2;pal:2=222,3", "he:1", "2=222" },
    { "col:1,2;pal:2=222,3", "hk:1", "2" },
    { "col:1,2;pal:2=222,3", "lo:1", "~" },
    { "col:1,2;pal:2=222,3", "lok:1", "~" },
    { "col:1,2;pal:2=222,3", "get:2", "222" },
    { "col:1,2;pal:2=222,3", "has:2", "true" },
    { "col:1,2;pal:2=222,3", "ce:2", "2=222" },
    { "col:1,2;pal:2=222,3", "ck:2", "2" },
    { "col:1,2;pal:2=222,3", "fl:2", "2=222" },
    { "col:1,2;pal:2=222,3", "flk:2", "2" },
    { "col:1,2;pal:2=222,3", "he:2", "3=103" },
    { "col:1,2;pal:2=222,3", "hk:2", "3" },
    { "col:1,2;pal:2=222,3", "lo:2", "1=101" },
    { "col:1,2;pal:2=222,3", "lok:2", "1" },
    { "col:1,2;pal:2=222,3", "get:3", "103" },
    { "col:1,2;pal:2=222,3", "has:3", "true" },
    { "col:1,2;pal:2=222,3", "ce:3", "3=103" },
    { "col:1,2;pal:2=222,3", "ck:3", "3" },
    { "col:1,2;pal:2=222,3", "fl:3", "3=103" },
    { "col:1,2;pal:2=222,3", "flk:3", "3" },
    { "col:1,2;pal:2=222,3", "he:3", "~" },
    { "col:1,2;pal:2=222,3", "hk:3", "~" },
    { "col:1,2;pal:2=222,3", "lo:3", "2=222" },
    { "col:1,2;pal:2=222,3", "lok:3", "2" },
    { "col:1,2;pal:2=222,3", "get:5", "~" },
    { "col:1,2;pal:2=222,3", "has:5", "false" },
    { "col:1,2;pal:2=222,3", "ce:5", "~" },
    { "col:1,2;pal:2=222,3", "ck:5", "~" },
    { "col:1,2;pal:2=222,3", "fl:5", "3=103" },
    { "col:1,2;pal:2=222,3", "flk:5", "3" },
    { "col:1,2;pal:2=222,3", "he:5", "~" },
    { "col:1,2;pal:2=222,3", "hk:5", "~" },
    { "col:1,2;pal:2=222,3", "lo:5", "3=103" },
    { "col:1,2;pal:2=222,3", "lok:5", "3" },
    { "col:1,2;pal:2=222,3", "get:9", "~" },
    { "col:1,2;pal:2=222,3", "has:9", "false" },
    { "col:1,2;pal:2=222,3", "ce:9", "~" },
    { "col:1,2;pal:2=222,3", "ck:9", "~" },
    { "col:1,2;pal:2=222,3", "fl:9", "3=103" },
    { "col:1,2;pal:2=222,3", "flk:9", "3" },
    { "col:1,2;pal:2=222,3", "he:9", "~" },
    { "col:1,2;pal:2=222,3", "hk:9", "~" },
    { "col:1,2;pal:2=222,3", "lo:9", "3=103" },
    { "col:1,2;pal:2=222,3", "lok:9", "3" },
    { "col:1,2;pal:2=222,3", "hasv:0", "false" },
    { "col:1,2;pal:2=222,3", "hasv:1", "false" },
    { "col:1,2;pal:2=222,3", "hasv:2", "false" },
    { "col:1,2;pal:2=222,3", "hasv:3", "false" },
    { "col:1,2;pal:2=222,3", "hasv:5", "false" },
    { "col:1,2;pal:2=222,3", "hasv:9", "false" },
    { "col:1,2;pal:2=222,3", "hasv:101", "true" },
    { "col:1,2;pal:2=222,3", "hasv:~", "false" },
    { "col:1,2;pal:2=222,3", "get:~", "!NullPointerException" },
    { "col:1,2;pal:2=222,3", "has:~", "!NullPointerException" },
    { "col:1,2;pal:2=222,3", "ce:~", "!NullPointerException" },
    { "col:1,2;pal:2=222,3", "fl:~", "!NullPointerException" },
    { "col:1,2;pal:2=222,3", "he:~", "!NullPointerException" },
    { "col:1,2;pal:2=222,3", "lo:~", "!NullPointerException" },
    { "col:1,2;pal:2=222,3", "do:p:4", "~" },
    { "col:1,2;pal:2=222,3", "do:p:2", "222" },
    { "col:1,2;pal:2=222,3", "do:rm:2", "222" },
    { "col:1,2;pal:2=222,3", "do:pfe", "1=101" },
    { "col:1,2;pal:2=222,3", "do:ple", "3=103" },
    { "col:1,2;pal:2=222,3", "do:cl", "done" },
    { "col:1,2;pal:2=222,3", "do:p:~", "!NullPointerException" },
    { "col:1,2;pal:2=222,3", "do:rm:~", "!NullPointerException" },
    { "col:1,2;pal:2=222,3", "do:pal:~", "!NullPointerException" },
    { "col:1,2;pal:2=222,3", "do:pa:~", "!NullPointerException" },
    { "col:1,2,3;pv:2=~", "str", "{1=101, 2=null, 3=103}" },
    { "col:1,2,3;pv:2=~", "size", "3" },
    { "col:1,2,3;pv:2=~", "empty", "false" },
    { "col:1,2,3;pv:2=~", "hash", "202" },
    { "col:1,2,3;pv:2=~", "fk", "1" },
    { "col:1,2,3;pv:2=~", "lk", "3" },
    { "col:1,2,3;pv:2=~", "fe", "1=101" },
    { "col:1,2,3;pv:2=~", "le", "3=103" },
    { "col:1,2,3;pv:2=~", "ks", "[1, 2, 3]" },
    { "col:1,2,3;pv:2=~", "allv", "[101, null, 103]" },
    { "col:1,2,3;pv:2=~", "es", "[1=101, 2=null, 3=103]" },
    { "col:1,2,3;pv:2=~", "esit", "1=101,2=~,3=103" },
    { "col:1,2,3;pv:2=~", "dks", "[3, 2, 1]" },
    { "col:1,2,3;pv:2=~", "eqself", "true" },
    { "col:1,2,3;pv:2=~", "get:0", "~" },
    { "col:1,2,3;pv:2=~", "has:0", "false" },
    { "col:1,2,3;pv:2=~", "ce:0", "1=101" },
    { "col:1,2,3;pv:2=~", "ck:0", "1" },
    { "col:1,2,3;pv:2=~", "fl:0", "~" },
    { "col:1,2,3;pv:2=~", "flk:0", "~" },
    { "col:1,2,3;pv:2=~", "he:0", "1=101" },
    { "col:1,2,3;pv:2=~", "hk:0", "1" },
    { "col:1,2,3;pv:2=~", "lo:0", "~" },
    { "col:1,2,3;pv:2=~", "lok:0", "~" },
    { "col:1,2,3;pv:2=~", "get:1", "101" },
    { "col:1,2,3;pv:2=~", "has:1", "true" },
    { "col:1,2,3;pv:2=~", "ce:1", "1=101" },
    { "col:1,2,3;pv:2=~", "ck:1", "1" },
    { "col:1,2,3;pv:2=~", "fl:1", "1=101" },
    { "col:1,2,3;pv:2=~", "flk:1", "1" },
    { "col:1,2,3;pv:2=~", "he:1", "2=~" },
    { "col:1,2,3;pv:2=~", "hk:1", "2" },
    { "col:1,2,3;pv:2=~", "lo:1", "~" },
    { "col:1,2,3;pv:2=~", "lok:1", "~" },
    { "col:1,2,3;pv:2=~", "get:2", "~" },
    { "col:1,2,3;pv:2=~", "has:2", "true" },
    { "col:1,2,3;pv:2=~", "ce:2", "2=~" },
    { "col:1,2,3;pv:2=~", "ck:2", "2" },
    { "col:1,2,3;pv:2=~", "fl:2", "2=~" },
    { "col:1,2,3;pv:2=~", "flk:2", "2" },
    { "col:1,2,3;pv:2=~", "he:2", "3=103" },
    { "col:1,2,3;pv:2=~", "hk:2", "3" },
    { "col:1,2,3;pv:2=~", "lo:2", "1=101" },
    { "col:1,2,3;pv:2=~", "lok:2", "1" },
    { "col:1,2,3;pv:2=~", "get:3", "103" },
    { "col:1,2,3;pv:2=~", "has:3", "true" },
    { "col:1,2,3;pv:2=~", "ce:3", "3=103" },
    { "col:1,2,3;pv:2=~", "ck:3", "3" },
    { "col:1,2,3;pv:2=~", "fl:3", "3=103" },
    { "col:1,2,3;pv:2=~", "flk:3", "3" },
    { "col:1,2,3;pv:2=~", "he:3", "~" },
    { "col:1,2,3;pv:2=~", "hk:3", "~" },
    { "col:1,2,3;pv:2=~", "lo:3", "2=~" },
    { "col:1,2,3;pv:2=~", "lok:3", "2" },
    { "col:1,2,3;pv:2=~", "get:5", "~" },
    { "col:1,2,3;pv:2=~", "has:5", "false" },
    { "col:1,2,3;pv:2=~", "ce:5", "~" },
    { "col:1,2,3;pv:2=~", "ck:5", "~" },
    { "col:1,2,3;pv:2=~", "fl:5", "3=103" },
    { "col:1,2,3;pv:2=~", "flk:5", "3" },
    { "col:1,2,3;pv:2=~", "he:5", "~" },
    { "col:1,2,3;pv:2=~", "hk:5", "~" },
    { "col:1,2,3;pv:2=~", "lo:5", "3=103" },
    { "col:1,2,3;pv:2=~", "lok:5", "3" },
    { "col:1,2,3;pv:2=~", "get:9", "~" },
    { "col:1,2,3;pv:2=~", "has:9", "false" },
    { "col:1,2,3;pv:2=~", "ce:9", "~" },
    { "col:1,2,3;pv:2=~", "ck:9", "~" },
    { "col:1,2,3;pv:2=~", "fl:9", "3=103" },
    { "col:1,2,3;pv:2=~", "flk:9", "3" },
    { "col:1,2,3;pv:2=~", "he:9", "~" },
    { "col:1,2,3;pv:2=~", "hk:9", "~" },
    { "col:1,2,3;pv:2=~", "lo:9", "3=103" },
    { "col:1,2,3;pv:2=~", "lok:9", "3" },
    { "col:1,2,3;pv:2=~", "hasv:0", "false" },
    { "col:1,2,3;pv:2=~", "hasv:1", "false" },
    { "col:1,2,3;pv:2=~", "hasv:2", "false" },
    { "col:1,2,3;pv:2=~", "hasv:3", "false" },
    { "col:1,2,3;pv:2=~", "hasv:5", "false" },
    { "col:1,2,3;pv:2=~", "hasv:9", "false" },
    { "col:1,2,3;pv:2=~", "hasv:101", "true" },
    { "col:1,2,3;pv:2=~", "hasv:~", "true" },
    { "col:1,2,3;pv:2=~", "get:~", "!NullPointerException" },
    { "col:1,2,3;pv:2=~", "has:~", "!NullPointerException" },
    { "col:1,2,3;pv:2=~", "ce:~", "!NullPointerException" },
    { "col:1,2,3;pv:2=~", "fl:~", "!NullPointerException" },
    { "col:1,2,3;pv:2=~", "he:~", "!NullPointerException" },
    { "col:1,2,3;pv:2=~", "lo:~", "!NullPointerException" },
    { "col:1,2,3;pv:2=~", "do:p:4", "~" },
    { "col:1,2,3;pv:2=~", "do:p:2", "~" },
    { "col:1,2,3;pv:2=~", "do:rm:2", "~" },
    { "col:1,2,3;pv:2=~", "do:pfe", "1=101" },
    { "col:1,2,3;pv:2=~", "do:ple", "3=103" },
    { "col:1,2,3;pv:2=~", "do:cl", "done" },
    { "col:1,2,3;pv:2=~", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;pv:2=~", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;pv:2=~", "do:pal:~", "!NullPointerException" },
    { "col:1,2,3;pv:2=~", "do:pa:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3", "str", "{1=101, 2=102, 3=103}" },
    { "col:3,1,2;mk:hm:3", "size", "3" },
    { "col:3,1,2;mk:hm:3", "empty", "false" },
    { "col:3,1,2;mk:hm:3", "hash", "300" },
    { "col:3,1,2;mk:hm:3", "fk", "1" },
    { "col:3,1,2;mk:hm:3", "lk", "3" },
    { "col:3,1,2;mk:hm:3", "fe", "1=101" },
    { "col:3,1,2;mk:hm:3", "le", "3=103" },
    { "col:3,1,2;mk:hm:3", "ks", "[1, 2, 3]" },
    { "col:3,1,2;mk:hm:3", "allv", "[101, 102, 103]" },
    { "col:3,1,2;mk:hm:3", "es", "[1=101, 2=102, 3=103]" },
    { "col:3,1,2;mk:hm:3", "esit", "1=101,2=102,3=103" },
    { "col:3,1,2;mk:hm:3", "dks", "[3, 2, 1]" },
    { "col:3,1,2;mk:hm:3", "eqself", "true" },
    { "col:3,1,2;mk:hm:3", "get:0", "~" },
    { "col:3,1,2;mk:hm:3", "has:0", "false" },
    { "col:3,1,2;mk:hm:3", "ce:0", "1=101" },
    { "col:3,1,2;mk:hm:3", "ck:0", "1" },
    { "col:3,1,2;mk:hm:3", "fl:0", "~" },
    { "col:3,1,2;mk:hm:3", "flk:0", "~" },
    { "col:3,1,2;mk:hm:3", "he:0", "1=101" },
    { "col:3,1,2;mk:hm:3", "hk:0", "1" },
    { "col:3,1,2;mk:hm:3", "lo:0", "~" },
    { "col:3,1,2;mk:hm:3", "lok:0", "~" },
    { "col:3,1,2;mk:hm:3", "get:1", "101" },
    { "col:3,1,2;mk:hm:3", "has:1", "true" },
    { "col:3,1,2;mk:hm:3", "ce:1", "1=101" },
    { "col:3,1,2;mk:hm:3", "ck:1", "1" },
    { "col:3,1,2;mk:hm:3", "fl:1", "1=101" },
    { "col:3,1,2;mk:hm:3", "flk:1", "1" },
    { "col:3,1,2;mk:hm:3", "he:1", "2=102" },
    { "col:3,1,2;mk:hm:3", "hk:1", "2" },
    { "col:3,1,2;mk:hm:3", "lo:1", "~" },
    { "col:3,1,2;mk:hm:3", "lok:1", "~" },
    { "col:3,1,2;mk:hm:3", "get:2", "102" },
    { "col:3,1,2;mk:hm:3", "has:2", "true" },
    { "col:3,1,2;mk:hm:3", "ce:2", "2=102" },
    { "col:3,1,2;mk:hm:3", "ck:2", "2" },
    { "col:3,1,2;mk:hm:3", "fl:2", "2=102" },
    { "col:3,1,2;mk:hm:3", "flk:2", "2" },
    { "col:3,1,2;mk:hm:3", "he:2", "3=103" },
    { "col:3,1,2;mk:hm:3", "hk:2", "3" },
    { "col:3,1,2;mk:hm:3", "lo:2", "1=101" },
    { "col:3,1,2;mk:hm:3", "lok:2", "1" },
    { "col:3,1,2;mk:hm:3", "get:3", "103" },
    { "col:3,1,2;mk:hm:3", "has:3", "true" },
    { "col:3,1,2;mk:hm:3", "ce:3", "3=103" },
    { "col:3,1,2;mk:hm:3", "ck:3", "3" },
    { "col:3,1,2;mk:hm:3", "fl:3", "3=103" },
    { "col:3,1,2;mk:hm:3", "flk:3", "3" },
    { "col:3,1,2;mk:hm:3", "he:3", "~" },
    { "col:3,1,2;mk:hm:3", "hk:3", "~" },
    { "col:3,1,2;mk:hm:3", "lo:3", "2=102" },
    { "col:3,1,2;mk:hm:3", "lok:3", "2" },
    { "col:3,1,2;mk:hm:3", "get:5", "~" },
    { "col:3,1,2;mk:hm:3", "has:5", "false" },
    { "col:3,1,2;mk:hm:3", "ce:5", "~" },
    { "col:3,1,2;mk:hm:3", "ck:5", "~" },
    { "col:3,1,2;mk:hm:3", "fl:5", "3=103" },
    { "col:3,1,2;mk:hm:3", "flk:5", "3" },
    { "col:3,1,2;mk:hm:3", "he:5", "~" },
    { "col:3,1,2;mk:hm:3", "hk:5", "~" },
    { "col:3,1,2;mk:hm:3", "lo:5", "3=103" },
    { "col:3,1,2;mk:hm:3", "lok:5", "3" },
    { "col:3,1,2;mk:hm:3", "get:9", "~" },
    { "col:3,1,2;mk:hm:3", "has:9", "false" },
    { "col:3,1,2;mk:hm:3", "ce:9", "~" },
    { "col:3,1,2;mk:hm:3", "ck:9", "~" },
    { "col:3,1,2;mk:hm:3", "fl:9", "3=103" },
    { "col:3,1,2;mk:hm:3", "flk:9", "3" },
    { "col:3,1,2;mk:hm:3", "he:9", "~" },
    { "col:3,1,2;mk:hm:3", "hk:9", "~" },
    { "col:3,1,2;mk:hm:3", "lo:9", "3=103" },
    { "col:3,1,2;mk:hm:3", "lok:9", "3" },
    { "col:3,1,2;mk:hm:3", "hasv:0", "false" },
    { "col:3,1,2;mk:hm:3", "hasv:1", "false" },
    { "col:3,1,2;mk:hm:3", "hasv:2", "false" },
    { "col:3,1,2;mk:hm:3", "hasv:3", "false" },
    { "col:3,1,2;mk:hm:3", "hasv:5", "false" },
    { "col:3,1,2;mk:hm:3", "hasv:9", "false" },
    { "col:3,1,2;mk:hm:3", "hasv:101", "true" },
    { "col:3,1,2;mk:hm:3", "hasv:~", "false" },
    { "col:3,1,2;mk:hm:3", "get:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3", "has:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3", "ce:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3", "fl:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3", "he:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3", "lo:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3", "vstr", "{1=101, 2=102}" },
    { "col:3,1,2;mk:hm:3", "vsize", "2" },
    { "col:3,1,2;mk:hm:3", "vempty", "false" },
    { "col:3,1,2;mk:hm:3", "vhash", "200" },
    { "col:3,1,2;mk:hm:3", "vfk", "1" },
    { "col:3,1,2;mk:hm:3", "vlk", "2" },
    { "col:3,1,2;mk:hm:3", "vfe", "1=101" },
    { "col:3,1,2;mk:hm:3", "vle", "2=102" },
    { "col:3,1,2;mk:hm:3", "vks", "[1, 2]" },
    { "col:3,1,2;mk:hm:3", "vallv", "[101, 102]" },
    { "col:3,1,2;mk:hm:3", "ves", "[1=101, 2=102]" },
    { "col:3,1,2;mk:hm:3", "vesit", "1=101,2=102" },
    { "col:3,1,2;mk:hm:3", "veqself", "true" },
    { "col:3,1,2;mk:hm:3", "vget:0", "~" },
    { "col:3,1,2;mk:hm:3", "vhas:0", "false" },
    { "col:3,1,2;mk:hm:3", "vce:0", "1=101" },
    { "col:3,1,2;mk:hm:3", "vfl:0", "~" },
    { "col:3,1,2;mk:hm:3", "vhe:0", "1=101" },
    { "col:3,1,2;mk:hm:3", "vlo:0", "~" },
    { "col:3,1,2;mk:hm:3", "vget:1", "101" },
    { "col:3,1,2;mk:hm:3", "vhas:1", "true" },
    { "col:3,1,2;mk:hm:3", "vce:1", "1=101" },
    { "col:3,1,2;mk:hm:3", "vfl:1", "1=101" },
    { "col:3,1,2;mk:hm:3", "vhe:1", "2=102" },
    { "col:3,1,2;mk:hm:3", "vlo:1", "~" },
    { "col:3,1,2;mk:hm:3", "vget:2", "102" },
    { "col:3,1,2;mk:hm:3", "vhas:2", "true" },
    { "col:3,1,2;mk:hm:3", "vce:2", "2=102" },
    { "col:3,1,2;mk:hm:3", "vfl:2", "2=102" },
    { "col:3,1,2;mk:hm:3", "vhe:2", "~" },
    { "col:3,1,2;mk:hm:3", "vlo:2", "1=101" },
    { "col:3,1,2;mk:hm:3", "vget:3", "~" },
    { "col:3,1,2;mk:hm:3", "vhas:3", "false" },
    { "col:3,1,2;mk:hm:3", "vce:3", "~" },
    { "col:3,1,2;mk:hm:3", "vfl:3", "2=102" },
    { "col:3,1,2;mk:hm:3", "vhe:3", "~" },
    { "col:3,1,2;mk:hm:3", "vlo:3", "2=102" },
    { "col:3,1,2;mk:hm:3", "vget:5", "~" },
    { "col:3,1,2;mk:hm:3", "vhas:5", "false" },
    { "col:3,1,2;mk:hm:3", "vce:5", "~" },
    { "col:3,1,2;mk:hm:3", "vfl:5", "2=102" },
    { "col:3,1,2;mk:hm:3", "vhe:5", "~" },
    { "col:3,1,2;mk:hm:3", "vlo:5", "2=102" },
    { "col:3,1,2;mk:hm:3", "vget:9", "~" },
    { "col:3,1,2;mk:hm:3", "vhas:9", "false" },
    { "col:3,1,2;mk:hm:3", "vce:9", "~" },
    { "col:3,1,2;mk:hm:3", "vfl:9", "2=102" },
    { "col:3,1,2;mk:hm:3", "vhe:9", "~" },
    { "col:3,1,2;mk:hm:3", "vlo:9", "2=102" },
    { "col:3,1,2;mk:hm:3", "do:p:9", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:3", "do:p:0", "~" },
    { "col:3,1,2;mk:hm:3", "do:p:2", "102" },
    { "col:3,1,2;mk:hm:3", "do:rm:1", "101" },
    { "col:3,1,2;mk:hm:3", "do:cl", "done" },
    { "col:3,1,2;mk:hm:3", "do:pfe", "1=101" },
    { "col:3,1,2;mk:hm:3", "do:ple", "2=102" },
    { "col:3,1,2;mk:hm:3", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:3", "do:p:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3", "do:rm:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3", "do:pv:2=~", "102" },
    { "col:3,1,2;mk:hm:3,true", "str", "{1=101, 2=102, 3=103}" },
    { "col:3,1,2;mk:hm:3,true", "size", "3" },
    { "col:3,1,2;mk:hm:3,true", "empty", "false" },
    { "col:3,1,2;mk:hm:3,true", "hash", "300" },
    { "col:3,1,2;mk:hm:3,true", "fk", "1" },
    { "col:3,1,2;mk:hm:3,true", "lk", "3" },
    { "col:3,1,2;mk:hm:3,true", "fe", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "le", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "ks", "[1, 2, 3]" },
    { "col:3,1,2;mk:hm:3,true", "allv", "[101, 102, 103]" },
    { "col:3,1,2;mk:hm:3,true", "es", "[1=101, 2=102, 3=103]" },
    { "col:3,1,2;mk:hm:3,true", "esit", "1=101,2=102,3=103" },
    { "col:3,1,2;mk:hm:3,true", "dks", "[3, 2, 1]" },
    { "col:3,1,2;mk:hm:3,true", "eqself", "true" },
    { "col:3,1,2;mk:hm:3,true", "get:0", "~" },
    { "col:3,1,2;mk:hm:3,true", "has:0", "false" },
    { "col:3,1,2;mk:hm:3,true", "ce:0", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "ck:0", "1" },
    { "col:3,1,2;mk:hm:3,true", "fl:0", "~" },
    { "col:3,1,2;mk:hm:3,true", "flk:0", "~" },
    { "col:3,1,2;mk:hm:3,true", "he:0", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "hk:0", "1" },
    { "col:3,1,2;mk:hm:3,true", "lo:0", "~" },
    { "col:3,1,2;mk:hm:3,true", "lok:0", "~" },
    { "col:3,1,2;mk:hm:3,true", "get:1", "101" },
    { "col:3,1,2;mk:hm:3,true", "has:1", "true" },
    { "col:3,1,2;mk:hm:3,true", "ce:1", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "ck:1", "1" },
    { "col:3,1,2;mk:hm:3,true", "fl:1", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "flk:1", "1" },
    { "col:3,1,2;mk:hm:3,true", "he:1", "2=102" },
    { "col:3,1,2;mk:hm:3,true", "hk:1", "2" },
    { "col:3,1,2;mk:hm:3,true", "lo:1", "~" },
    { "col:3,1,2;mk:hm:3,true", "lok:1", "~" },
    { "col:3,1,2;mk:hm:3,true", "get:2", "102" },
    { "col:3,1,2;mk:hm:3,true", "has:2", "true" },
    { "col:3,1,2;mk:hm:3,true", "ce:2", "2=102" },
    { "col:3,1,2;mk:hm:3,true", "ck:2", "2" },
    { "col:3,1,2;mk:hm:3,true", "fl:2", "2=102" },
    { "col:3,1,2;mk:hm:3,true", "flk:2", "2" },
    { "col:3,1,2;mk:hm:3,true", "he:2", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "hk:2", "3" },
    { "col:3,1,2;mk:hm:3,true", "lo:2", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "lok:2", "1" },
    { "col:3,1,2;mk:hm:3,true", "get:3", "103" },
    { "col:3,1,2;mk:hm:3,true", "has:3", "true" },
    { "col:3,1,2;mk:hm:3,true", "ce:3", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "ck:3", "3" },
    { "col:3,1,2;mk:hm:3,true", "fl:3", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "flk:3", "3" },
    { "col:3,1,2;mk:hm:3,true", "he:3", "~" },
    { "col:3,1,2;mk:hm:3,true", "hk:3", "~" },
    { "col:3,1,2;mk:hm:3,true", "lo:3", "2=102" },
    { "col:3,1,2;mk:hm:3,true", "lok:3", "2" },
    { "col:3,1,2;mk:hm:3,true", "get:5", "~" },
    { "col:3,1,2;mk:hm:3,true", "has:5", "false" },
    { "col:3,1,2;mk:hm:3,true", "ce:5", "~" },
    { "col:3,1,2;mk:hm:3,true", "ck:5", "~" },
    { "col:3,1,2;mk:hm:3,true", "fl:5", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "flk:5", "3" },
    { "col:3,1,2;mk:hm:3,true", "he:5", "~" },
    { "col:3,1,2;mk:hm:3,true", "hk:5", "~" },
    { "col:3,1,2;mk:hm:3,true", "lo:5", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "lok:5", "3" },
    { "col:3,1,2;mk:hm:3,true", "get:9", "~" },
    { "col:3,1,2;mk:hm:3,true", "has:9", "false" },
    { "col:3,1,2;mk:hm:3,true", "ce:9", "~" },
    { "col:3,1,2;mk:hm:3,true", "ck:9", "~" },
    { "col:3,1,2;mk:hm:3,true", "fl:9", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "flk:9", "3" },
    { "col:3,1,2;mk:hm:3,true", "he:9", "~" },
    { "col:3,1,2;mk:hm:3,true", "hk:9", "~" },
    { "col:3,1,2;mk:hm:3,true", "lo:9", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "lok:9", "3" },
    { "col:3,1,2;mk:hm:3,true", "hasv:0", "false" },
    { "col:3,1,2;mk:hm:3,true", "hasv:1", "false" },
    { "col:3,1,2;mk:hm:3,true", "hasv:2", "false" },
    { "col:3,1,2;mk:hm:3,true", "hasv:3", "false" },
    { "col:3,1,2;mk:hm:3,true", "hasv:5", "false" },
    { "col:3,1,2;mk:hm:3,true", "hasv:9", "false" },
    { "col:3,1,2;mk:hm:3,true", "hasv:101", "true" },
    { "col:3,1,2;mk:hm:3,true", "hasv:~", "false" },
    { "col:3,1,2;mk:hm:3,true", "get:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3,true", "has:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3,true", "ce:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3,true", "fl:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3,true", "he:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3,true", "lo:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3,true", "vstr", "{1=101, 2=102, 3=103}" },
    { "col:3,1,2;mk:hm:3,true", "vsize", "3" },
    { "col:3,1,2;mk:hm:3,true", "vempty", "false" },
    { "col:3,1,2;mk:hm:3,true", "vhash", "300" },
    { "col:3,1,2;mk:hm:3,true", "vfk", "1" },
    { "col:3,1,2;mk:hm:3,true", "vlk", "3" },
    { "col:3,1,2;mk:hm:3,true", "vfe", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "vle", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "vks", "[1, 2, 3]" },
    { "col:3,1,2;mk:hm:3,true", "vallv", "[101, 102, 103]" },
    { "col:3,1,2;mk:hm:3,true", "ves", "[1=101, 2=102, 3=103]" },
    { "col:3,1,2;mk:hm:3,true", "vesit", "1=101,2=102,3=103" },
    { "col:3,1,2;mk:hm:3,true", "veqself", "true" },
    { "col:3,1,2;mk:hm:3,true", "vget:0", "~" },
    { "col:3,1,2;mk:hm:3,true", "vhas:0", "false" },
    { "col:3,1,2;mk:hm:3,true", "vce:0", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "vfl:0", "~" },
    { "col:3,1,2;mk:hm:3,true", "vhe:0", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "vlo:0", "~" },
    { "col:3,1,2;mk:hm:3,true", "vget:1", "101" },
    { "col:3,1,2;mk:hm:3,true", "vhas:1", "true" },
    { "col:3,1,2;mk:hm:3,true", "vce:1", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "vfl:1", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "vhe:1", "2=102" },
    { "col:3,1,2;mk:hm:3,true", "vlo:1", "~" },
    { "col:3,1,2;mk:hm:3,true", "vget:2", "102" },
    { "col:3,1,2;mk:hm:3,true", "vhas:2", "true" },
    { "col:3,1,2;mk:hm:3,true", "vce:2", "2=102" },
    { "col:3,1,2;mk:hm:3,true", "vfl:2", "2=102" },
    { "col:3,1,2;mk:hm:3,true", "vhe:2", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "vlo:2", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "vget:3", "103" },
    { "col:3,1,2;mk:hm:3,true", "vhas:3", "true" },
    { "col:3,1,2;mk:hm:3,true", "vce:3", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "vfl:3", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "vhe:3", "~" },
    { "col:3,1,2;mk:hm:3,true", "vlo:3", "2=102" },
    { "col:3,1,2;mk:hm:3,true", "vget:5", "~" },
    { "col:3,1,2;mk:hm:3,true", "vhas:5", "false" },
    { "col:3,1,2;mk:hm:3,true", "vce:5", "~" },
    { "col:3,1,2;mk:hm:3,true", "vfl:5", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "vhe:5", "~" },
    { "col:3,1,2;mk:hm:3,true", "vlo:5", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "vget:9", "~" },
    { "col:3,1,2;mk:hm:3,true", "vhas:9", "false" },
    { "col:3,1,2;mk:hm:3,true", "vce:9", "~" },
    { "col:3,1,2;mk:hm:3,true", "vfl:9", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "vhe:9", "~" },
    { "col:3,1,2;mk:hm:3,true", "vlo:9", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "do:p:9", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:3,true", "do:p:0", "~" },
    { "col:3,1,2;mk:hm:3,true", "do:p:2", "102" },
    { "col:3,1,2;mk:hm:3,true", "do:rm:1", "101" },
    { "col:3,1,2;mk:hm:3,true", "do:cl", "done" },
    { "col:3,1,2;mk:hm:3,true", "do:pfe", "1=101" },
    { "col:3,1,2;mk:hm:3,true", "do:ple", "3=103" },
    { "col:3,1,2;mk:hm:3,true", "do:pal:2,3", "done" },
    { "col:3,1,2;mk:hm:3,true", "do:p:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3,true", "do:rm:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:3,true", "do:pv:2=~", "102" },
    { "col:3,1,2;mk:hm:1", "str", "{1=101, 2=102, 3=103}" },
    { "col:3,1,2;mk:hm:1", "size", "3" },
    { "col:3,1,2;mk:hm:1", "empty", "false" },
    { "col:3,1,2;mk:hm:1", "hash", "300" },
    { "col:3,1,2;mk:hm:1", "fk", "1" },
    { "col:3,1,2;mk:hm:1", "lk", "3" },
    { "col:3,1,2;mk:hm:1", "fe", "1=101" },
    { "col:3,1,2;mk:hm:1", "le", "3=103" },
    { "col:3,1,2;mk:hm:1", "ks", "[1, 2, 3]" },
    { "col:3,1,2;mk:hm:1", "allv", "[101, 102, 103]" },
    { "col:3,1,2;mk:hm:1", "es", "[1=101, 2=102, 3=103]" },
    { "col:3,1,2;mk:hm:1", "esit", "1=101,2=102,3=103" },
    { "col:3,1,2;mk:hm:1", "dks", "[3, 2, 1]" },
    { "col:3,1,2;mk:hm:1", "eqself", "true" },
    { "col:3,1,2;mk:hm:1", "get:0", "~" },
    { "col:3,1,2;mk:hm:1", "has:0", "false" },
    { "col:3,1,2;mk:hm:1", "ce:0", "1=101" },
    { "col:3,1,2;mk:hm:1", "ck:0", "1" },
    { "col:3,1,2;mk:hm:1", "fl:0", "~" },
    { "col:3,1,2;mk:hm:1", "flk:0", "~" },
    { "col:3,1,2;mk:hm:1", "he:0", "1=101" },
    { "col:3,1,2;mk:hm:1", "hk:0", "1" },
    { "col:3,1,2;mk:hm:1", "lo:0", "~" },
    { "col:3,1,2;mk:hm:1", "lok:0", "~" },
    { "col:3,1,2;mk:hm:1", "get:1", "101" },
    { "col:3,1,2;mk:hm:1", "has:1", "true" },
    { "col:3,1,2;mk:hm:1", "ce:1", "1=101" },
    { "col:3,1,2;mk:hm:1", "ck:1", "1" },
    { "col:3,1,2;mk:hm:1", "fl:1", "1=101" },
    { "col:3,1,2;mk:hm:1", "flk:1", "1" },
    { "col:3,1,2;mk:hm:1", "he:1", "2=102" },
    { "col:3,1,2;mk:hm:1", "hk:1", "2" },
    { "col:3,1,2;mk:hm:1", "lo:1", "~" },
    { "col:3,1,2;mk:hm:1", "lok:1", "~" },
    { "col:3,1,2;mk:hm:1", "get:2", "102" },
    { "col:3,1,2;mk:hm:1", "has:2", "true" },
    { "col:3,1,2;mk:hm:1", "ce:2", "2=102" },
    { "col:3,1,2;mk:hm:1", "ck:2", "2" },
    { "col:3,1,2;mk:hm:1", "fl:2", "2=102" },
    { "col:3,1,2;mk:hm:1", "flk:2", "2" },
    { "col:3,1,2;mk:hm:1", "he:2", "3=103" },
    { "col:3,1,2;mk:hm:1", "hk:2", "3" },
    { "col:3,1,2;mk:hm:1", "lo:2", "1=101" },
    { "col:3,1,2;mk:hm:1", "lok:2", "1" },
    { "col:3,1,2;mk:hm:1", "get:3", "103" },
    { "col:3,1,2;mk:hm:1", "has:3", "true" },
    { "col:3,1,2;mk:hm:1", "ce:3", "3=103" },
    { "col:3,1,2;mk:hm:1", "ck:3", "3" },
    { "col:3,1,2;mk:hm:1", "fl:3", "3=103" },
    { "col:3,1,2;mk:hm:1", "flk:3", "3" },
    { "col:3,1,2;mk:hm:1", "he:3", "~" },
    { "col:3,1,2;mk:hm:1", "hk:3", "~" },
    { "col:3,1,2;mk:hm:1", "lo:3", "2=102" },
    { "col:3,1,2;mk:hm:1", "lok:3", "2" },
    { "col:3,1,2;mk:hm:1", "get:5", "~" },
    { "col:3,1,2;mk:hm:1", "has:5", "false" },
    { "col:3,1,2;mk:hm:1", "ce:5", "~" },
    { "col:3,1,2;mk:hm:1", "ck:5", "~" },
    { "col:3,1,2;mk:hm:1", "fl:5", "3=103" },
    { "col:3,1,2;mk:hm:1", "flk:5", "3" },
    { "col:3,1,2;mk:hm:1", "he:5", "~" },
    { "col:3,1,2;mk:hm:1", "hk:5", "~" },
    { "col:3,1,2;mk:hm:1", "lo:5", "3=103" },
    { "col:3,1,2;mk:hm:1", "lok:5", "3" },
    { "col:3,1,2;mk:hm:1", "get:9", "~" },
    { "col:3,1,2;mk:hm:1", "has:9", "false" },
    { "col:3,1,2;mk:hm:1", "ce:9", "~" },
    { "col:3,1,2;mk:hm:1", "ck:9", "~" },
    { "col:3,1,2;mk:hm:1", "fl:9", "3=103" },
    { "col:3,1,2;mk:hm:1", "flk:9", "3" },
    { "col:3,1,2;mk:hm:1", "he:9", "~" },
    { "col:3,1,2;mk:hm:1", "hk:9", "~" },
    { "col:3,1,2;mk:hm:1", "lo:9", "3=103" },
    { "col:3,1,2;mk:hm:1", "lok:9", "3" },
    { "col:3,1,2;mk:hm:1", "hasv:0", "false" },
    { "col:3,1,2;mk:hm:1", "hasv:1", "false" },
    { "col:3,1,2;mk:hm:1", "hasv:2", "false" },
    { "col:3,1,2;mk:hm:1", "hasv:3", "false" },
    { "col:3,1,2;mk:hm:1", "hasv:5", "false" },
    { "col:3,1,2;mk:hm:1", "hasv:9", "false" },
    { "col:3,1,2;mk:hm:1", "hasv:101", "true" },
    { "col:3,1,2;mk:hm:1", "hasv:~", "false" },
    { "col:3,1,2;mk:hm:1", "get:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:1", "has:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:1", "ce:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:1", "fl:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:1", "he:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:1", "lo:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:1", "vstr", "{}" },
    { "col:3,1,2;mk:hm:1", "vsize", "0" },
    { "col:3,1,2;mk:hm:1", "vempty", "true" },
    { "col:3,1,2;mk:hm:1", "vhash", "0" },
    { "col:3,1,2;mk:hm:1", "vfk", "!NoSuchElementException" },
    { "col:3,1,2;mk:hm:1", "vlk", "!NoSuchElementException" },
    { "col:3,1,2;mk:hm:1", "vfe", "~" },
    { "col:3,1,2;mk:hm:1", "vle", "~" },
    { "col:3,1,2;mk:hm:1", "vks", "[]" },
    { "col:3,1,2;mk:hm:1", "vallv", "[]" },
    { "col:3,1,2;mk:hm:1", "ves", "[]" },
    { "col:3,1,2;mk:hm:1", "vesit", "" },
    { "col:3,1,2;mk:hm:1", "veqself", "true" },
    { "col:3,1,2;mk:hm:1", "vget:0", "~" },
    { "col:3,1,2;mk:hm:1", "vhas:0", "false" },
    { "col:3,1,2;mk:hm:1", "vce:0", "~" },
    { "col:3,1,2;mk:hm:1", "vfl:0", "~" },
    { "col:3,1,2;mk:hm:1", "vhe:0", "~" },
    { "col:3,1,2;mk:hm:1", "vlo:0", "~" },
    { "col:3,1,2;mk:hm:1", "vget:1", "~" },
    { "col:3,1,2;mk:hm:1", "vhas:1", "false" },
    { "col:3,1,2;mk:hm:1", "vce:1", "~" },
    { "col:3,1,2;mk:hm:1", "vfl:1", "~" },
    { "col:3,1,2;mk:hm:1", "vhe:1", "~" },
    { "col:3,1,2;mk:hm:1", "vlo:1", "~" },
    { "col:3,1,2;mk:hm:1", "vget:2", "~" },
    { "col:3,1,2;mk:hm:1", "vhas:2", "false" },
    { "col:3,1,2;mk:hm:1", "vce:2", "~" },
    { "col:3,1,2;mk:hm:1", "vfl:2", "~" },
    { "col:3,1,2;mk:hm:1", "vhe:2", "~" },
    { "col:3,1,2;mk:hm:1", "vlo:2", "~" },
    { "col:3,1,2;mk:hm:1", "vget:3", "~" },
    { "col:3,1,2;mk:hm:1", "vhas:3", "false" },
    { "col:3,1,2;mk:hm:1", "vce:3", "~" },
    { "col:3,1,2;mk:hm:1", "vfl:3", "~" },
    { "col:3,1,2;mk:hm:1", "vhe:3", "~" },
    { "col:3,1,2;mk:hm:1", "vlo:3", "~" },
    { "col:3,1,2;mk:hm:1", "vget:5", "~" },
    { "col:3,1,2;mk:hm:1", "vhas:5", "false" },
    { "col:3,1,2;mk:hm:1", "vce:5", "~" },
    { "col:3,1,2;mk:hm:1", "vfl:5", "~" },
    { "col:3,1,2;mk:hm:1", "vhe:5", "~" },
    { "col:3,1,2;mk:hm:1", "vlo:5", "~" },
    { "col:3,1,2;mk:hm:1", "vget:9", "~" },
    { "col:3,1,2;mk:hm:1", "vhas:9", "false" },
    { "col:3,1,2;mk:hm:1", "vce:9", "~" },
    { "col:3,1,2;mk:hm:1", "vfl:9", "~" },
    { "col:3,1,2;mk:hm:1", "vhe:9", "~" },
    { "col:3,1,2;mk:hm:1", "vlo:9", "~" },
    { "col:3,1,2;mk:hm:1", "do:p:9", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:1", "do:p:0", "~" },
    { "col:3,1,2;mk:hm:1", "do:p:2", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:1", "do:rm:1", "~" },
    { "col:3,1,2;mk:hm:1", "do:cl", "done" },
    { "col:3,1,2;mk:hm:1", "do:pfe", "~" },
    { "col:3,1,2;mk:hm:1", "do:ple", "~" },
    { "col:3,1,2;mk:hm:1", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:1", "do:p:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:1", "do:rm:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:1", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:9", "str", "{1=101, 2=102, 3=103}" },
    { "col:3,1,2;mk:hm:9", "size", "3" },
    { "col:3,1,2;mk:hm:9", "empty", "false" },
    { "col:3,1,2;mk:hm:9", "hash", "300" },
    { "col:3,1,2;mk:hm:9", "fk", "1" },
    { "col:3,1,2;mk:hm:9", "lk", "3" },
    { "col:3,1,2;mk:hm:9", "fe", "1=101" },
    { "col:3,1,2;mk:hm:9", "le", "3=103" },
    { "col:3,1,2;mk:hm:9", "ks", "[1, 2, 3]" },
    { "col:3,1,2;mk:hm:9", "allv", "[101, 102, 103]" },
    { "col:3,1,2;mk:hm:9", "es", "[1=101, 2=102, 3=103]" },
    { "col:3,1,2;mk:hm:9", "esit", "1=101,2=102,3=103" },
    { "col:3,1,2;mk:hm:9", "dks", "[3, 2, 1]" },
    { "col:3,1,2;mk:hm:9", "eqself", "true" },
    { "col:3,1,2;mk:hm:9", "get:0", "~" },
    { "col:3,1,2;mk:hm:9", "has:0", "false" },
    { "col:3,1,2;mk:hm:9", "ce:0", "1=101" },
    { "col:3,1,2;mk:hm:9", "ck:0", "1" },
    { "col:3,1,2;mk:hm:9", "fl:0", "~" },
    { "col:3,1,2;mk:hm:9", "flk:0", "~" },
    { "col:3,1,2;mk:hm:9", "he:0", "1=101" },
    { "col:3,1,2;mk:hm:9", "hk:0", "1" },
    { "col:3,1,2;mk:hm:9", "lo:0", "~" },
    { "col:3,1,2;mk:hm:9", "lok:0", "~" },
    { "col:3,1,2;mk:hm:9", "get:1", "101" },
    { "col:3,1,2;mk:hm:9", "has:1", "true" },
    { "col:3,1,2;mk:hm:9", "ce:1", "1=101" },
    { "col:3,1,2;mk:hm:9", "ck:1", "1" },
    { "col:3,1,2;mk:hm:9", "fl:1", "1=101" },
    { "col:3,1,2;mk:hm:9", "flk:1", "1" },
    { "col:3,1,2;mk:hm:9", "he:1", "2=102" },
    { "col:3,1,2;mk:hm:9", "hk:1", "2" },
    { "col:3,1,2;mk:hm:9", "lo:1", "~" },
    { "col:3,1,2;mk:hm:9", "lok:1", "~" },
    { "col:3,1,2;mk:hm:9", "get:2", "102" },
    { "col:3,1,2;mk:hm:9", "has:2", "true" },
    { "col:3,1,2;mk:hm:9", "ce:2", "2=102" },
    { "col:3,1,2;mk:hm:9", "ck:2", "2" },
    { "col:3,1,2;mk:hm:9", "fl:2", "2=102" },
    { "col:3,1,2;mk:hm:9", "flk:2", "2" },
    { "col:3,1,2;mk:hm:9", "he:2", "3=103" },
    { "col:3,1,2;mk:hm:9", "hk:2", "3" },
    { "col:3,1,2;mk:hm:9", "lo:2", "1=101" },
    { "col:3,1,2;mk:hm:9", "lok:2", "1" },
    { "col:3,1,2;mk:hm:9", "get:3", "103" },
    { "col:3,1,2;mk:hm:9", "has:3", "true" },
    { "col:3,1,2;mk:hm:9", "ce:3", "3=103" },
    { "col:3,1,2;mk:hm:9", "ck:3", "3" },
    { "col:3,1,2;mk:hm:9", "fl:3", "3=103" },
    { "col:3,1,2;mk:hm:9", "flk:3", "3" },
    { "col:3,1,2;mk:hm:9", "he:3", "~" },
    { "col:3,1,2;mk:hm:9", "hk:3", "~" },
    { "col:3,1,2;mk:hm:9", "lo:3", "2=102" },
    { "col:3,1,2;mk:hm:9", "lok:3", "2" },
    { "col:3,1,2;mk:hm:9", "get:5", "~" },
    { "col:3,1,2;mk:hm:9", "has:5", "false" },
    { "col:3,1,2;mk:hm:9", "ce:5", "~" },
    { "col:3,1,2;mk:hm:9", "ck:5", "~" },
    { "col:3,1,2;mk:hm:9", "fl:5", "3=103" },
    { "col:3,1,2;mk:hm:9", "flk:5", "3" },
    { "col:3,1,2;mk:hm:9", "he:5", "~" },
    { "col:3,1,2;mk:hm:9", "hk:5", "~" },
    { "col:3,1,2;mk:hm:9", "lo:5", "3=103" },
    { "col:3,1,2;mk:hm:9", "lok:5", "3" },
    { "col:3,1,2;mk:hm:9", "get:9", "~" },
    { "col:3,1,2;mk:hm:9", "has:9", "false" },
    { "col:3,1,2;mk:hm:9", "ce:9", "~" },
    { "col:3,1,2;mk:hm:9", "ck:9", "~" },
    { "col:3,1,2;mk:hm:9", "fl:9", "3=103" },
    { "col:3,1,2;mk:hm:9", "flk:9", "3" },
    { "col:3,1,2;mk:hm:9", "he:9", "~" },
    { "col:3,1,2;mk:hm:9", "hk:9", "~" },
    { "col:3,1,2;mk:hm:9", "lo:9", "3=103" },
    { "col:3,1,2;mk:hm:9", "lok:9", "3" },
    { "col:3,1,2;mk:hm:9", "hasv:0", "false" },
    { "col:3,1,2;mk:hm:9", "hasv:1", "false" },
    { "col:3,1,2;mk:hm:9", "hasv:2", "false" },
    { "col:3,1,2;mk:hm:9", "hasv:3", "false" },
    { "col:3,1,2;mk:hm:9", "hasv:5", "false" },
    { "col:3,1,2;mk:hm:9", "hasv:9", "false" },
    { "col:3,1,2;mk:hm:9", "hasv:101", "true" },
    { "col:3,1,2;mk:hm:9", "hasv:~", "false" },
    { "col:3,1,2;mk:hm:9", "get:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:9", "has:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:9", "ce:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:9", "fl:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:9", "he:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:9", "lo:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:9", "vstr", "{1=101, 2=102, 3=103}" },
    { "col:3,1,2;mk:hm:9", "vsize", "3" },
    { "col:3,1,2;mk:hm:9", "vempty", "false" },
    { "col:3,1,2;mk:hm:9", "vhash", "300" },
    { "col:3,1,2;mk:hm:9", "vfk", "1" },
    { "col:3,1,2;mk:hm:9", "vlk", "3" },
    { "col:3,1,2;mk:hm:9", "vfe", "1=101" },
    { "col:3,1,2;mk:hm:9", "vle", "3=103" },
    { "col:3,1,2;mk:hm:9", "vks", "[1, 2, 3]" },
    { "col:3,1,2;mk:hm:9", "vallv", "[101, 102, 103]" },
    { "col:3,1,2;mk:hm:9", "ves", "[1=101, 2=102, 3=103]" },
    { "col:3,1,2;mk:hm:9", "vesit", "1=101,2=102,3=103" },
    { "col:3,1,2;mk:hm:9", "veqself", "true" },
    { "col:3,1,2;mk:hm:9", "vget:0", "~" },
    { "col:3,1,2;mk:hm:9", "vhas:0", "false" },
    { "col:3,1,2;mk:hm:9", "vce:0", "1=101" },
    { "col:3,1,2;mk:hm:9", "vfl:0", "~" },
    { "col:3,1,2;mk:hm:9", "vhe:0", "1=101" },
    { "col:3,1,2;mk:hm:9", "vlo:0", "~" },
    { "col:3,1,2;mk:hm:9", "vget:1", "101" },
    { "col:3,1,2;mk:hm:9", "vhas:1", "true" },
    { "col:3,1,2;mk:hm:9", "vce:1", "1=101" },
    { "col:3,1,2;mk:hm:9", "vfl:1", "1=101" },
    { "col:3,1,2;mk:hm:9", "vhe:1", "2=102" },
    { "col:3,1,2;mk:hm:9", "vlo:1", "~" },
    { "col:3,1,2;mk:hm:9", "vget:2", "102" },
    { "col:3,1,2;mk:hm:9", "vhas:2", "true" },
    { "col:3,1,2;mk:hm:9", "vce:2", "2=102" },
    { "col:3,1,2;mk:hm:9", "vfl:2", "2=102" },
    { "col:3,1,2;mk:hm:9", "vhe:2", "3=103" },
    { "col:3,1,2;mk:hm:9", "vlo:2", "1=101" },
    { "col:3,1,2;mk:hm:9", "vget:3", "103" },
    { "col:3,1,2;mk:hm:9", "vhas:3", "true" },
    { "col:3,1,2;mk:hm:9", "vce:3", "3=103" },
    { "col:3,1,2;mk:hm:9", "vfl:3", "3=103" },
    { "col:3,1,2;mk:hm:9", "vhe:3", "~" },
    { "col:3,1,2;mk:hm:9", "vlo:3", "2=102" },
    { "col:3,1,2;mk:hm:9", "vget:5", "~" },
    { "col:3,1,2;mk:hm:9", "vhas:5", "false" },
    { "col:3,1,2;mk:hm:9", "vce:5", "~" },
    { "col:3,1,2;mk:hm:9", "vfl:5", "3=103" },
    { "col:3,1,2;mk:hm:9", "vhe:5", "~" },
    { "col:3,1,2;mk:hm:9", "vlo:5", "3=103" },
    { "col:3,1,2;mk:hm:9", "vget:9", "~" },
    { "col:3,1,2;mk:hm:9", "vhas:9", "false" },
    { "col:3,1,2;mk:hm:9", "vce:9", "~" },
    { "col:3,1,2;mk:hm:9", "vfl:9", "3=103" },
    { "col:3,1,2;mk:hm:9", "vhe:9", "~" },
    { "col:3,1,2;mk:hm:9", "vlo:9", "3=103" },
    { "col:3,1,2;mk:hm:9", "do:p:9", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:9", "do:p:0", "~" },
    { "col:3,1,2;mk:hm:9", "do:p:2", "102" },
    { "col:3,1,2;mk:hm:9", "do:rm:1", "101" },
    { "col:3,1,2;mk:hm:9", "do:cl", "done" },
    { "col:3,1,2;mk:hm:9", "do:pfe", "1=101" },
    { "col:3,1,2;mk:hm:9", "do:ple", "3=103" },
    { "col:3,1,2;mk:hm:9", "do:pal:2,3", "done" },
    { "col:3,1,2;mk:hm:9", "do:p:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:9", "do:rm:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:9", "do:pv:2=~", "102" },
    { "col:3,1,2;mk:hm:0", "str", "{1=101, 2=102, 3=103}" },
    { "col:3,1,2;mk:hm:0", "size", "3" },
    { "col:3,1,2;mk:hm:0", "empty", "false" },
    { "col:3,1,2;mk:hm:0", "hash", "300" },
    { "col:3,1,2;mk:hm:0", "fk", "1" },
    { "col:3,1,2;mk:hm:0", "lk", "3" },
    { "col:3,1,2;mk:hm:0", "fe", "1=101" },
    { "col:3,1,2;mk:hm:0", "le", "3=103" },
    { "col:3,1,2;mk:hm:0", "ks", "[1, 2, 3]" },
    { "col:3,1,2;mk:hm:0", "allv", "[101, 102, 103]" },
    { "col:3,1,2;mk:hm:0", "es", "[1=101, 2=102, 3=103]" },
    { "col:3,1,2;mk:hm:0", "esit", "1=101,2=102,3=103" },
    { "col:3,1,2;mk:hm:0", "dks", "[3, 2, 1]" },
    { "col:3,1,2;mk:hm:0", "eqself", "true" },
    { "col:3,1,2;mk:hm:0", "get:0", "~" },
    { "col:3,1,2;mk:hm:0", "has:0", "false" },
    { "col:3,1,2;mk:hm:0", "ce:0", "1=101" },
    { "col:3,1,2;mk:hm:0", "ck:0", "1" },
    { "col:3,1,2;mk:hm:0", "fl:0", "~" },
    { "col:3,1,2;mk:hm:0", "flk:0", "~" },
    { "col:3,1,2;mk:hm:0", "he:0", "1=101" },
    { "col:3,1,2;mk:hm:0", "hk:0", "1" },
    { "col:3,1,2;mk:hm:0", "lo:0", "~" },
    { "col:3,1,2;mk:hm:0", "lok:0", "~" },
    { "col:3,1,2;mk:hm:0", "get:1", "101" },
    { "col:3,1,2;mk:hm:0", "has:1", "true" },
    { "col:3,1,2;mk:hm:0", "ce:1", "1=101" },
    { "col:3,1,2;mk:hm:0", "ck:1", "1" },
    { "col:3,1,2;mk:hm:0", "fl:1", "1=101" },
    { "col:3,1,2;mk:hm:0", "flk:1", "1" },
    { "col:3,1,2;mk:hm:0", "he:1", "2=102" },
    { "col:3,1,2;mk:hm:0", "hk:1", "2" },
    { "col:3,1,2;mk:hm:0", "lo:1", "~" },
    { "col:3,1,2;mk:hm:0", "lok:1", "~" },
    { "col:3,1,2;mk:hm:0", "get:2", "102" },
    { "col:3,1,2;mk:hm:0", "has:2", "true" },
    { "col:3,1,2;mk:hm:0", "ce:2", "2=102" },
    { "col:3,1,2;mk:hm:0", "ck:2", "2" },
    { "col:3,1,2;mk:hm:0", "fl:2", "2=102" },
    { "col:3,1,2;mk:hm:0", "flk:2", "2" },
    { "col:3,1,2;mk:hm:0", "he:2", "3=103" },
    { "col:3,1,2;mk:hm:0", "hk:2", "3" },
    { "col:3,1,2;mk:hm:0", "lo:2", "1=101" },
    { "col:3,1,2;mk:hm:0", "lok:2", "1" },
    { "col:3,1,2;mk:hm:0", "get:3", "103" },
    { "col:3,1,2;mk:hm:0", "has:3", "true" },
    { "col:3,1,2;mk:hm:0", "ce:3", "3=103" },
    { "col:3,1,2;mk:hm:0", "ck:3", "3" },
    { "col:3,1,2;mk:hm:0", "fl:3", "3=103" },
    { "col:3,1,2;mk:hm:0", "flk:3", "3" },
    { "col:3,1,2;mk:hm:0", "he:3", "~" },
    { "col:3,1,2;mk:hm:0", "hk:3", "~" },
    { "col:3,1,2;mk:hm:0", "lo:3", "2=102" },
    { "col:3,1,2;mk:hm:0", "lok:3", "2" },
    { "col:3,1,2;mk:hm:0", "get:5", "~" },
    { "col:3,1,2;mk:hm:0", "has:5", "false" },
    { "col:3,1,2;mk:hm:0", "ce:5", "~" },
    { "col:3,1,2;mk:hm:0", "ck:5", "~" },
    { "col:3,1,2;mk:hm:0", "fl:5", "3=103" },
    { "col:3,1,2;mk:hm:0", "flk:5", "3" },
    { "col:3,1,2;mk:hm:0", "he:5", "~" },
    { "col:3,1,2;mk:hm:0", "hk:5", "~" },
    { "col:3,1,2;mk:hm:0", "lo:5", "3=103" },
    { "col:3,1,2;mk:hm:0", "lok:5", "3" },
    { "col:3,1,2;mk:hm:0", "get:9", "~" },
    { "col:3,1,2;mk:hm:0", "has:9", "false" },
    { "col:3,1,2;mk:hm:0", "ce:9", "~" },
    { "col:3,1,2;mk:hm:0", "ck:9", "~" },
    { "col:3,1,2;mk:hm:0", "fl:9", "3=103" },
    { "col:3,1,2;mk:hm:0", "flk:9", "3" },
    { "col:3,1,2;mk:hm:0", "he:9", "~" },
    { "col:3,1,2;mk:hm:0", "hk:9", "~" },
    { "col:3,1,2;mk:hm:0", "lo:9", "3=103" },
    { "col:3,1,2;mk:hm:0", "lok:9", "3" },
    { "col:3,1,2;mk:hm:0", "hasv:0", "false" },
    { "col:3,1,2;mk:hm:0", "hasv:1", "false" },
    { "col:3,1,2;mk:hm:0", "hasv:2", "false" },
    { "col:3,1,2;mk:hm:0", "hasv:3", "false" },
    { "col:3,1,2;mk:hm:0", "hasv:5", "false" },
    { "col:3,1,2;mk:hm:0", "hasv:9", "false" },
    { "col:3,1,2;mk:hm:0", "hasv:101", "true" },
    { "col:3,1,2;mk:hm:0", "hasv:~", "false" },
    { "col:3,1,2;mk:hm:0", "get:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:0", "has:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:0", "ce:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:0", "fl:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:0", "he:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:0", "lo:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:0", "vstr", "{}" },
    { "col:3,1,2;mk:hm:0", "vsize", "0" },
    { "col:3,1,2;mk:hm:0", "vempty", "true" },
    { "col:3,1,2;mk:hm:0", "vhash", "0" },
    { "col:3,1,2;mk:hm:0", "vfk", "!NoSuchElementException" },
    { "col:3,1,2;mk:hm:0", "vlk", "!NoSuchElementException" },
    { "col:3,1,2;mk:hm:0", "vfe", "~" },
    { "col:3,1,2;mk:hm:0", "vle", "~" },
    { "col:3,1,2;mk:hm:0", "vks", "[]" },
    { "col:3,1,2;mk:hm:0", "vallv", "[]" },
    { "col:3,1,2;mk:hm:0", "ves", "[]" },
    { "col:3,1,2;mk:hm:0", "vesit", "" },
    { "col:3,1,2;mk:hm:0", "veqself", "true" },
    { "col:3,1,2;mk:hm:0", "vget:0", "~" },
    { "col:3,1,2;mk:hm:0", "vhas:0", "false" },
    { "col:3,1,2;mk:hm:0", "vce:0", "~" },
    { "col:3,1,2;mk:hm:0", "vfl:0", "~" },
    { "col:3,1,2;mk:hm:0", "vhe:0", "~" },
    { "col:3,1,2;mk:hm:0", "vlo:0", "~" },
    { "col:3,1,2;mk:hm:0", "vget:1", "~" },
    { "col:3,1,2;mk:hm:0", "vhas:1", "false" },
    { "col:3,1,2;mk:hm:0", "vce:1", "~" },
    { "col:3,1,2;mk:hm:0", "vfl:1", "~" },
    { "col:3,1,2;mk:hm:0", "vhe:1", "~" },
    { "col:3,1,2;mk:hm:0", "vlo:1", "~" },
    { "col:3,1,2;mk:hm:0", "vget:2", "~" },
    { "col:3,1,2;mk:hm:0", "vhas:2", "false" },
    { "col:3,1,2;mk:hm:0", "vce:2", "~" },
    { "col:3,1,2;mk:hm:0", "vfl:2", "~" },
    { "col:3,1,2;mk:hm:0", "vhe:2", "~" },
    { "col:3,1,2;mk:hm:0", "vlo:2", "~" },
    { "col:3,1,2;mk:hm:0", "vget:3", "~" },
    { "col:3,1,2;mk:hm:0", "vhas:3", "false" },
    { "col:3,1,2;mk:hm:0", "vce:3", "~" },
    { "col:3,1,2;mk:hm:0", "vfl:3", "~" },
    { "col:3,1,2;mk:hm:0", "vhe:3", "~" },
    { "col:3,1,2;mk:hm:0", "vlo:3", "~" },
    { "col:3,1,2;mk:hm:0", "vget:5", "~" },
    { "col:3,1,2;mk:hm:0", "vhas:5", "false" },
    { "col:3,1,2;mk:hm:0", "vce:5", "~" },
    { "col:3,1,2;mk:hm:0", "vfl:5", "~" },
    { "col:3,1,2;mk:hm:0", "vhe:5", "~" },
    { "col:3,1,2;mk:hm:0", "vlo:5", "~" },
    { "col:3,1,2;mk:hm:0", "vget:9", "~" },
    { "col:3,1,2;mk:hm:0", "vhas:9", "false" },
    { "col:3,1,2;mk:hm:0", "vce:9", "~" },
    { "col:3,1,2;mk:hm:0", "vfl:9", "~" },
    { "col:3,1,2;mk:hm:0", "vhe:9", "~" },
    { "col:3,1,2;mk:hm:0", "vlo:9", "~" },
    { "col:3,1,2;mk:hm:0", "do:p:9", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:0", "do:p:0", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:0", "do:p:2", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:0", "do:rm:1", "~" },
    { "col:3,1,2;mk:hm:0", "do:cl", "done" },
    { "col:3,1,2;mk:hm:0", "do:pfe", "~" },
    { "col:3,1,2;mk:hm:0", "do:ple", "~" },
    { "col:3,1,2;mk:hm:0", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hm:0", "do:p:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:0", "do:rm:~", "!NullPointerException" },
    { "col:3,1,2;mk:hm:0", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:2", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:tm:2", "size", "5" },
    { "col:1,2,3,4,5;mk:tm:2", "empty", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "hash", "516" },
    { "col:1,2,3,4,5;mk:tm:2", "fk", "1" },
    { "col:1,2,3,4,5;mk:tm:2", "lk", "5" },
    { "col:1,2,3,4,5;mk:tm:2", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2", "le", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:tm:2", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:tm:2", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:tm:2", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:tm:2", "eqself", "true" },
    { "col:1,2,3,4,5;mk:tm:2", "get:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "has:0", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:tm:2", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:tm:2", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "get:1", "101" },
    { "col:1,2,3,4,5;mk:tm:2", "has:1", "true" },
    { "col:1,2,3,4,5;mk:tm:2", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:tm:2", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:tm:2", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:tm:2", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "get:2", "102" },
    { "col:1,2,3,4,5;mk:tm:2", "has:2", "true" },
    { "col:1,2,3,4,5;mk:tm:2", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:tm:2", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:tm:2", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:tm:2", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:tm:2", "get:3", "103" },
    { "col:1,2,3,4,5;mk:tm:2", "has:3", "true" },
    { "col:1,2,3,4,5;mk:tm:2", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:tm:2", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:tm:2", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:tm:2", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:tm:2", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:tm:2", "get:5", "105" },
    { "col:1,2,3,4,5;mk:tm:2", "has:5", "true" },
    { "col:1,2,3,4,5;mk:tm:2", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:tm:2", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:tm:2", "he:5", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:tm:2", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:tm:2", "get:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "has:9", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:tm:2", "he:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:tm:2", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:tm:2", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2", "vstr", "{2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:tm:2", "vsize", "4" },
    { "col:1,2,3,4,5;mk:tm:2", "vempty", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "vhash", "416" },
    { "col:1,2,3,4,5;mk:tm:2", "vfk", "2" },
    { "col:1,2,3,4,5;mk:tm:2", "vlk", "5" },
    { "col:1,2,3,4,5;mk:tm:2", "vfe", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "vle", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "vks", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:tm:2", "vallv", "[102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:tm:2", "ves", "[2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:tm:2", "vesit", "2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "veqself", "true" },
    { "col:1,2,3,4,5;mk:tm:2", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "vce:0", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "vhe:0", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "vce:1", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:tm:2", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:tm:2", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "vhe:2", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:tm:2", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:tm:2", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2", "vhe:3", "4=104" },
    { "col:1,2,3,4,5;mk:tm:2", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "vget:5", "105" },
    { "col:1,2,3,4,5;mk:tm:2", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:tm:2", "vce:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "vfl:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "vlo:5", "4=104" },
    { "col:1,2,3,4,5;mk:tm:2", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:tm:2", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "vfl:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "vlo:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "do:p:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:2", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:tm:2", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:tm:2", "do:pfe", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2", "do:ple", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:tm:2", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:tm:2,false", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:tm:2,false", "size", "5" },
    { "col:1,2,3,4,5;mk:tm:2,false", "empty", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hash", "516" },
    { "col:1,2,3,4,5;mk:tm:2,false", "fk", "1" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lk", "5" },
    { "col:1,2,3,4,5;mk:tm:2,false", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2,false", "le", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:tm:2,false", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:tm:2,false", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:tm:2,false", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:tm:2,false", "eqself", "true" },
    { "col:1,2,3,4,5;mk:tm:2,false", "get:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "has:0", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:tm:2,false", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "get:1", "101" },
    { "col:1,2,3,4,5;mk:tm:2,false", "has:1", "true" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:tm:2,false", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2,false", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:tm:2,false", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "get:2", "102" },
    { "col:1,2,3,4,5;mk:tm:2,false", "has:2", "true" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:tm:2,false", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2,false", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:tm:2,false", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:tm:2,false", "get:3", "103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "has:3", "true" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:tm:2,false", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:tm:2,false", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:tm:2,false", "get:5", "105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "has:5", "true" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:tm:2,false", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:tm:2,false", "he:5", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:tm:2,false", "get:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "has:9", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:tm:2,false", "he:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:tm:2,false", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2,false", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2,false", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2,false", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2,false", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vstr", "{3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vsize", "3" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vempty", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhash", "316" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vfk", "3" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vlk", "5" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vfe", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vle", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vks", "[3, 4, 5]" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vallv", "[103, 104, 105]" },
    { "col:1,2,3,4,5;mk:tm:2,false", "ves", "[3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vesit", "3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "veqself", "true" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vce:0", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhe:0", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vce:1", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhe:1", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vget:2", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vce:2", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vfl:2", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhe:2", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhe:3", "4=104" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vlo:3", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vget:5", "105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vce:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vfl:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vlo:5", "4=104" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vfl:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "vlo:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "do:p:9", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:2,false", "do:p:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:2,false", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:tm:2,false", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:tm:2,false", "do:pfe", "3=103" },
    { "col:1,2,3,4,5;mk:tm:2,false", "do:ple", "5=105" },
    { "col:1,2,3,4,5;mk:tm:2,false", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:2,false", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2,false", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:2,false", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:5", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:tm:5", "size", "5" },
    { "col:1,2,3,4,5;mk:tm:5", "empty", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "hash", "516" },
    { "col:1,2,3,4,5;mk:tm:5", "fk", "1" },
    { "col:1,2,3,4,5;mk:tm:5", "lk", "5" },
    { "col:1,2,3,4,5;mk:tm:5", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:tm:5", "le", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:tm:5", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:tm:5", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:tm:5", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:tm:5", "eqself", "true" },
    { "col:1,2,3,4,5;mk:tm:5", "get:0", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "has:0", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:5", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:tm:5", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:5", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:tm:5", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "get:1", "101" },
    { "col:1,2,3,4,5;mk:tm:5", "has:1", "true" },
    { "col:1,2,3,4,5;mk:tm:5", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:5", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:tm:5", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:5", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:tm:5", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:tm:5", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:tm:5", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "get:2", "102" },
    { "col:1,2,3,4,5;mk:tm:5", "has:2", "true" },
    { "col:1,2,3,4,5;mk:tm:5", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:5", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:tm:5", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:5", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:tm:5", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:tm:5", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:tm:5", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:tm:5", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:tm:5", "get:3", "103" },
    { "col:1,2,3,4,5;mk:tm:5", "has:3", "true" },
    { "col:1,2,3,4,5;mk:tm:5", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:5", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:tm:5", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:5", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:tm:5", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:tm:5", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:tm:5", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:tm:5", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:tm:5", "get:5", "105" },
    { "col:1,2,3,4,5;mk:tm:5", "has:5", "true" },
    { "col:1,2,3,4,5;mk:tm:5", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:tm:5", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:tm:5", "he:5", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:tm:5", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:tm:5", "get:9", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "has:9", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:tm:5", "he:9", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:tm:5", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:tm:5", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:5", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:5", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:5", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:5", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:5", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:5", "vstr", "{5=105}" },
    { "col:1,2,3,4,5;mk:tm:5", "vsize", "1" },
    { "col:1,2,3,4,5;mk:tm:5", "vempty", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "vhash", "108" },
    { "col:1,2,3,4,5;mk:tm:5", "vfk", "5" },
    { "col:1,2,3,4,5;mk:tm:5", "vlk", "5" },
    { "col:1,2,3,4,5;mk:tm:5", "vfe", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vle", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vks", "[5]" },
    { "col:1,2,3,4,5;mk:tm:5", "vallv", "[105]" },
    { "col:1,2,3,4,5;mk:tm:5", "ves", "[5=105]" },
    { "col:1,2,3,4,5;mk:tm:5", "vesit", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "veqself", "true" },
    { "col:1,2,3,4,5;mk:tm:5", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "vce:0", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vhe:0", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "vce:1", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vhe:1", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vget:2", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "vce:2", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vfl:2", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vhe:2", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "vce:3", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vfl:3", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vhe:3", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vlo:3", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vget:5", "105" },
    { "col:1,2,3,4,5;mk:tm:5", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:tm:5", "vce:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vfl:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vlo:5", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:tm:5", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vfl:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "vlo:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "do:p:9", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:5", "do:p:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:5", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:tm:5", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:tm:5", "do:pfe", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "do:ple", "5=105" },
    { "col:1,2,3,4,5;mk:tm:5", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:5", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:5", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:5", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:0", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:tm:0", "size", "5" },
    { "col:1,2,3,4,5;mk:tm:0", "empty", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "hash", "516" },
    { "col:1,2,3,4,5;mk:tm:0", "fk", "1" },
    { "col:1,2,3,4,5;mk:tm:0", "lk", "5" },
    { "col:1,2,3,4,5;mk:tm:0", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "le", "5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:tm:0", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:tm:0", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:tm:0", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:tm:0", "eqself", "true" },
    { "col:1,2,3,4,5;mk:tm:0", "get:0", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "has:0", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:tm:0", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:tm:0", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "get:1", "101" },
    { "col:1,2,3,4,5;mk:tm:0", "has:1", "true" },
    { "col:1,2,3,4,5;mk:tm:0", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:tm:0", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:tm:0", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:tm:0", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:tm:0", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "get:2", "102" },
    { "col:1,2,3,4,5;mk:tm:0", "has:2", "true" },
    { "col:1,2,3,4,5;mk:tm:0", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:0", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:tm:0", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:0", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:tm:0", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:tm:0", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:tm:0", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:tm:0", "get:3", "103" },
    { "col:1,2,3,4,5;mk:tm:0", "has:3", "true" },
    { "col:1,2,3,4,5;mk:tm:0", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:0", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:tm:0", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:0", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:tm:0", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:tm:0", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:tm:0", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:tm:0", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:tm:0", "get:5", "105" },
    { "col:1,2,3,4,5;mk:tm:0", "has:5", "true" },
    { "col:1,2,3,4,5;mk:tm:0", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:tm:0", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:tm:0", "he:5", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:tm:0", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:tm:0", "get:9", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "has:9", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:tm:0", "he:9", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:tm:0", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:tm:0", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:0", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:0", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:0", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:0", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:0", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:0", "vstr", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:tm:0", "vsize", "5" },
    { "col:1,2,3,4,5;mk:tm:0", "vempty", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "vhash", "516" },
    { "col:1,2,3,4,5;mk:tm:0", "vfk", "1" },
    { "col:1,2,3,4,5;mk:tm:0", "vlk", "5" },
    { "col:1,2,3,4,5;mk:tm:0", "vfe", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "vle", "5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "vks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:tm:0", "vallv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:tm:0", "ves", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:tm:0", "vesit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "veqself", "true" },
    { "col:1,2,3,4,5;mk:tm:0", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "vce:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "vhe:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "vget:1", "101" },
    { "col:1,2,3,4,5;mk:tm:0", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:tm:0", "vce:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "vfl:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:tm:0", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:tm:0", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:tm:0", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:0", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:0", "vhe:2", "3=103" },
    { "col:1,2,3,4,5;mk:tm:0", "vlo:2", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:tm:0", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:tm:0", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:0", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:0", "vhe:3", "4=104" },
    { "col:1,2,3,4,5;mk:tm:0", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:tm:0", "vget:5", "105" },
    { "col:1,2,3,4,5;mk:tm:0", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:tm:0", "vce:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "vfl:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "vlo:5", "4=104" },
    { "col:1,2,3,4,5;mk:tm:0", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:tm:0", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "vfl:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "vlo:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "do:p:9", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:tm:0", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:tm:0", "do:rm:1", "101" },
    { "col:1,2,3,4,5;mk:tm:0", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:tm:0", "do:pfe", "1=101" },
    { "col:1,2,3,4,5;mk:tm:0", "do:ple", "5=105" },
    { "col:1,2,3,4,5;mk:tm:0", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:tm:0", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:0", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:0", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:sm:2,5", "size", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5", "empty", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hash", "516" },
    { "col:1,2,3,4,5;mk:sm:2,5", "fk", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lk", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5", "le", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:sm:2,5", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:sm:2,5", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:sm:2,5", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:sm:2,5", "eqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5", "get:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "has:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "get:1", "101" },
    { "col:1,2,3,4,5;mk:sm:2,5", "has:1", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "get:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "has:2", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5", "get:3", "103" },
    { "col:1,2,3,4,5;mk:sm:2,5", "has:3", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:sm:2,5", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:sm:2,5", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5", "get:5", "105" },
    { "col:1,2,3,4,5;mk:sm:2,5", "has:5", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5", "he:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5", "get:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "has:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5", "he:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vstr", "{2=102, 3=103, 4=104}" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vsize", "3" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vempty", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhash", "308" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vfk", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vlk", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vfe", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vle", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vks", "[2, 3, 4]" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vallv", "[102, 103, 104]" },
    { "col:1,2,3,4,5;mk:sm:2,5", "ves", "[2=102, 3=103, 4=104]" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vesit", "2=102,3=103,4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5", "veqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vce:0", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhe:0", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vce:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhe:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhe:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vfl:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vlo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vfl:9", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "vlo:9", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:sm:2,5", "do:pfe", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5", "do:ple", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:sm:2,5", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "size", "5" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "empty", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hash", "516" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "fk", "1" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lk", "5" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "le", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "eqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "get:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "has:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "get:1", "101" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "has:1", "true" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "get:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "has:2", "true" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "get:3", "103" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "has:3", "true" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "get:5", "105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "has:5", "true" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "he:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "get:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "has:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "he:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vstr", "{2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vsize", "4" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vempty", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhash", "416" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vfk", "2" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vlk", "5" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vfe", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vle", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vks", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vallv", "[102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "ves", "[2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vesit", "2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "veqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vce:0", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhe:0", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vce:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhe:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhe:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vget:5", "105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vce:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vfl:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vlo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vfl:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "vlo:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "do:pfe", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "do:ple", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,true,5,true", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "size", "5" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "empty", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hash", "516" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "fk", "1" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lk", "5" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "le", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "eqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "get:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "has:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "get:1", "101" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "has:1", "true" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "get:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "has:2", "true" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "get:3", "103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "has:3", "true" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "get:5", "105" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "has:5", "true" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "he:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "get:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "has:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "he:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vstr", "{3=103, 4=104}" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vsize", "2" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vempty", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhash", "208" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vfk", "3" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vlk", "4" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vfe", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vle", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vks", "[3, 4]" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vallv", "[103, 104]" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "ves", "[3=103, 4=104]" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vesit", "3=103,4=104" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "veqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vce:0", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhe:0", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vce:1", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhe:1", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vget:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vce:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vfl:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhe:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhe:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vlo:3", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vfl:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vlo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vfl:9", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "vlo:9", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "do:p:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "do:pfe", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "do:ple", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,false,5,false", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:sm:3,3", "size", "5" },
    { "col:1,2,3,4,5;mk:sm:3,3", "empty", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hash", "516" },
    { "col:1,2,3,4,5;mk:sm:3,3", "fk", "1" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lk", "5" },
    { "col:1,2,3,4,5;mk:sm:3,3", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:sm:3,3", "le", "5=105" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:sm:3,3", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:sm:3,3", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:sm:3,3", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:sm:3,3", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:sm:3,3", "eqself", "true" },
    { "col:1,2,3,4,5;mk:sm:3,3", "get:0", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "has:0", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:sm:3,3", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "get:1", "101" },
    { "col:1,2,3,4,5;mk:sm:3,3", "has:1", "true" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:sm:3,3", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:3,3", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:sm:3,3", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "get:2", "102" },
    { "col:1,2,3,4,5;mk:sm:3,3", "has:2", "true" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:sm:3,3", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:3,3", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:sm:3,3", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:sm:3,3", "get:3", "103" },
    { "col:1,2,3,4,5;mk:sm:3,3", "has:3", "true" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:sm:3,3", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:3,3", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:sm:3,3", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:sm:3,3", "get:5", "105" },
    { "col:1,2,3,4,5;mk:sm:3,3", "has:5", "true" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:sm:3,3", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:3,3", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:sm:3,3", "he:5", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:sm:3,3", "get:9", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "has:9", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:3,3", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:sm:3,3", "he:9", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:sm:3,3", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vstr", "{}" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vsize", "0" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vempty", "true" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhash", "0" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vfk", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vlk", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vfe", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vle", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vks", "[]" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vallv", "[]" },
    { "col:1,2,3,4,5;mk:sm:3,3", "ves", "[]" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vesit", "" },
    { "col:1,2,3,4,5;mk:sm:3,3", "veqself", "true" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vce:0", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhe:0", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vce:1", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhe:1", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vget:2", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vce:2", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vfl:2", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhe:2", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vce:3", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vfl:3", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhe:3", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vlo:3", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vfl:5", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vlo:5", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vfl:9", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "vlo:9", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "do:p:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:sm:3,3", "do:pfe", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "do:ple", "~" },
    { "col:1,2,3,4,5;mk:sm:3,3", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:3,3", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "str", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "size", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "empty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "fk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "fe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "le", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "allv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "es", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "esit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "dks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "eqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "get:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "has:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ce:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ck:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "fl:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "flk:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "he:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hk:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lo:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lok:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "get:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "has:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ce:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ck:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "fl:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "flk:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "he:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hk:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lo:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lok:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "get:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "has:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ce:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ck:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "fl:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "flk:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "he:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hk:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lo:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lok:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "get:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "has:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ce:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ck:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "fl:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "flk:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "he:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hk:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lo:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lok:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "get:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "has:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ce:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ck:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "fl:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "flk:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "he:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hk:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lo:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lok:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "get:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "has:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ce:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ck:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "fl:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "flk:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "he:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hk:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lo:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lok:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hasv:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hasv:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hasv:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hasv:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hasv:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hasv:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hasv:101", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "hasv:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "get:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "has:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "ce:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "fl:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "he:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:5,2", "lo:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:1,5", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:sm:1,5", "size", "5" },
    { "col:1,2,3,4,5;mk:sm:1,5", "empty", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hash", "516" },
    { "col:1,2,3,4,5;mk:sm:1,5", "fk", "1" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lk", "5" },
    { "col:1,2,3,4,5;mk:sm:1,5", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "le", "5=105" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:sm:1,5", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:sm:1,5", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:sm:1,5", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:sm:1,5", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:sm:1,5", "eqself", "true" },
    { "col:1,2,3,4,5;mk:sm:1,5", "get:0", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "has:0", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:sm:1,5", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "get:1", "101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "has:1", "true" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:sm:1,5", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:sm:1,5", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "get:2", "102" },
    { "col:1,2,3,4,5;mk:sm:1,5", "has:2", "true" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:sm:1,5", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:1,5", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:sm:1,5", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:sm:1,5", "get:3", "103" },
    { "col:1,2,3,4,5;mk:sm:1,5", "has:3", "true" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:sm:1,5", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:1,5", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:sm:1,5", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:sm:1,5", "get:5", "105" },
    { "col:1,2,3,4,5;mk:sm:1,5", "has:5", "true" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:sm:1,5", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:1,5", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:sm:1,5", "he:5", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:sm:1,5", "get:9", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "has:9", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:1,5", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:sm:1,5", "he:9", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:sm:1,5", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:1,5", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:1,5", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:1,5", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:1,5", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vstr", "{1=101, 2=102, 3=103, 4=104}" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vsize", "4" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vempty", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhash", "408" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vfk", "1" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vlk", "4" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vfe", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vle", "4=104" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vks", "[1, 2, 3, 4]" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vallv", "[101, 102, 103, 104]" },
    { "col:1,2,3,4,5;mk:sm:1,5", "ves", "[1=101, 2=102, 3=103, 4=104]" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vesit", "1=101,2=102,3=103,4=104" },
    { "col:1,2,3,4,5;mk:sm:1,5", "veqself", "true" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vce:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhe:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vget:1", "101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vce:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vfl:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhe:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vlo:2", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhe:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vfl:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vlo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vfl:9", "4=104" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:sm:1,5", "vlo:9", "4=104" },
    { "col:1,2,3,4,5;mk:sm:1,5", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:1,5", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:1,5", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:sm:1,5", "do:rm:1", "101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:sm:1,5", "do:pfe", "1=101" },
    { "col:1,2,3,4,5;mk:sm:1,5", "do:ple", "4=104" },
    { "col:1,2,3,4,5;mk:sm:1,5", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:sm:1,5", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:1,5", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:1,5", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:dm", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:dm", "size", "5" },
    { "col:1,2,3,4,5;mk:dm", "empty", "false" },
    { "col:1,2,3,4,5;mk:dm", "hash", "516" },
    { "col:1,2,3,4,5;mk:dm", "fk", "1" },
    { "col:1,2,3,4,5;mk:dm", "lk", "5" },
    { "col:1,2,3,4,5;mk:dm", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "le", "5=105" },
    { "col:1,2,3,4,5;mk:dm", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:dm", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:dm", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:dm", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:dm", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:dm", "eqself", "true" },
    { "col:1,2,3,4,5;mk:dm", "get:0", "~" },
    { "col:1,2,3,4,5;mk:dm", "has:0", "false" },
    { "col:1,2,3,4,5;mk:dm", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:dm", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:dm", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:dm", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:dm", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:dm", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:dm", "get:1", "101" },
    { "col:1,2,3,4,5;mk:dm", "has:1", "true" },
    { "col:1,2,3,4,5;mk:dm", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:dm", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:dm", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:dm", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:dm", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:dm", "get:2", "102" },
    { "col:1,2,3,4,5;mk:dm", "has:2", "true" },
    { "col:1,2,3,4,5;mk:dm", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:dm", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:dm", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:dm", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:dm", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:dm", "get:3", "103" },
    { "col:1,2,3,4,5;mk:dm", "has:3", "true" },
    { "col:1,2,3,4,5;mk:dm", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:dm", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:dm", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:dm", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:dm", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:dm", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:dm", "get:5", "105" },
    { "col:1,2,3,4,5;mk:dm", "has:5", "true" },
    { "col:1,2,3,4,5;mk:dm", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:dm", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:dm", "he:5", "~" },
    { "col:1,2,3,4,5;mk:dm", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:dm", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:dm", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:dm", "get:9", "~" },
    { "col:1,2,3,4,5;mk:dm", "has:9", "false" },
    { "col:1,2,3,4,5;mk:dm", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:dm", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:dm", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:dm", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:dm", "he:9", "~" },
    { "col:1,2,3,4,5;mk:dm", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:dm", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:dm", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:dm", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:dm", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:dm", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:dm", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:dm", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:dm", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:dm", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:dm", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:dm", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm", "vstr", "{5=105, 4=104, 3=103, 2=102, 1=101}" },
    { "col:1,2,3,4,5;mk:dm", "vsize", "5" },
    { "col:1,2,3,4,5;mk:dm", "vempty", "false" },
    { "col:1,2,3,4,5;mk:dm", "vhash", "516" },
    { "col:1,2,3,4,5;mk:dm", "vfk", "5" },
    { "col:1,2,3,4,5;mk:dm", "vlk", "1" },
    { "col:1,2,3,4,5;mk:dm", "vfe", "5=105" },
    { "col:1,2,3,4,5;mk:dm", "vle", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "vks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:dm", "vallv", "[105, 104, 103, 102, 101]" },
    { "col:1,2,3,4,5;mk:dm", "ves", "[5=105, 4=104, 3=103, 2=102, 1=101]" },
    { "col:1,2,3,4,5;mk:dm", "vesit", "5=105,4=104,3=103,2=102,1=101" },
    { "col:1,2,3,4,5;mk:dm", "veqself", "true" },
    { "col:1,2,3,4,5;mk:dm", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:dm", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:dm", "vce:0", "~" },
    { "col:1,2,3,4,5;mk:dm", "vfl:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "vhe:0", "~" },
    { "col:1,2,3,4,5;mk:dm", "vlo:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "vget:1", "101" },
    { "col:1,2,3,4,5;mk:dm", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:dm", "vce:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "vfl:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "vhe:1", "~" },
    { "col:1,2,3,4,5;mk:dm", "vlo:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:dm", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:dm", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm", "vhe:2", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "vlo:2", "3=103" },
    { "col:1,2,3,4,5;mk:dm", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:dm", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:dm", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm", "vhe:3", "2=102" },
    { "col:1,2,3,4,5;mk:dm", "vlo:3", "4=104" },
    { "col:1,2,3,4,5;mk:dm", "vget:5", "105" },
    { "col:1,2,3,4,5;mk:dm", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:dm", "vce:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm", "vfl:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm", "vhe:5", "4=104" },
    { "col:1,2,3,4,5;mk:dm", "vlo:5", "~" },
    { "col:1,2,3,4,5;mk:dm", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:dm", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:dm", "vce:9", "5=105" },
    { "col:1,2,3,4,5;mk:dm", "vfl:9", "~" },
    { "col:1,2,3,4,5;mk:dm", "vhe:9", "5=105" },
    { "col:1,2,3,4,5;mk:dm", "vlo:9", "~" },
    { "col:1,2,3,4,5;mk:dm", "do:p:9", "~" },
    { "col:1,2,3,4,5;mk:dm", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:dm", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:dm", "do:rm:1", "101" },
    { "col:1,2,3,4,5;mk:dm", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:dm", "do:pfe", "5=105" },
    { "col:1,2,3,4,5;mk:dm", "do:ple", "1=101" },
    { "col:1,2,3,4,5;mk:dm", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:dm", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm", "do:pv:2=~", "102" },
    { "col:1,2,3;mk:dm;mk:dm", "str", "{1=101, 2=102, 3=103}" },
    { "col:1,2,3;mk:dm;mk:dm", "size", "3" },
    { "col:1,2,3;mk:dm;mk:dm", "empty", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "hash", "300" },
    { "col:1,2,3;mk:dm;mk:dm", "fk", "1" },
    { "col:1,2,3;mk:dm;mk:dm", "lk", "3" },
    { "col:1,2,3;mk:dm;mk:dm", "fe", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "le", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "ks", "[1, 2, 3]" },
    { "col:1,2,3;mk:dm;mk:dm", "allv", "[101, 102, 103]" },
    { "col:1,2,3;mk:dm;mk:dm", "es", "[1=101, 2=102, 3=103]" },
    { "col:1,2,3;mk:dm;mk:dm", "esit", "1=101,2=102,3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "dks", "[3, 2, 1]" },
    { "col:1,2,3;mk:dm;mk:dm", "eqself", "true" },
    { "col:1,2,3;mk:dm;mk:dm", "get:0", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "has:0", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "ce:0", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "ck:0", "1" },
    { "col:1,2,3;mk:dm;mk:dm", "fl:0", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "flk:0", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "he:0", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "hk:0", "1" },
    { "col:1,2,3;mk:dm;mk:dm", "lo:0", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "lok:0", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "get:1", "101" },
    { "col:1,2,3;mk:dm;mk:dm", "has:1", "true" },
    { "col:1,2,3;mk:dm;mk:dm", "ce:1", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "ck:1", "1" },
    { "col:1,2,3;mk:dm;mk:dm", "fl:1", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "flk:1", "1" },
    { "col:1,2,3;mk:dm;mk:dm", "he:1", "2=102" },
    { "col:1,2,3;mk:dm;mk:dm", "hk:1", "2" },
    { "col:1,2,3;mk:dm;mk:dm", "lo:1", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "lok:1", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "get:2", "102" },
    { "col:1,2,3;mk:dm;mk:dm", "has:2", "true" },
    { "col:1,2,3;mk:dm;mk:dm", "ce:2", "2=102" },
    { "col:1,2,3;mk:dm;mk:dm", "ck:2", "2" },
    { "col:1,2,3;mk:dm;mk:dm", "fl:2", "2=102" },
    { "col:1,2,3;mk:dm;mk:dm", "flk:2", "2" },
    { "col:1,2,3;mk:dm;mk:dm", "he:2", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "hk:2", "3" },
    { "col:1,2,3;mk:dm;mk:dm", "lo:2", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "lok:2", "1" },
    { "col:1,2,3;mk:dm;mk:dm", "get:3", "103" },
    { "col:1,2,3;mk:dm;mk:dm", "has:3", "true" },
    { "col:1,2,3;mk:dm;mk:dm", "ce:3", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "ck:3", "3" },
    { "col:1,2,3;mk:dm;mk:dm", "fl:3", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "flk:3", "3" },
    { "col:1,2,3;mk:dm;mk:dm", "he:3", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "hk:3", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "lo:3", "2=102" },
    { "col:1,2,3;mk:dm;mk:dm", "lok:3", "2" },
    { "col:1,2,3;mk:dm;mk:dm", "get:5", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "has:5", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "ce:5", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "ck:5", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "fl:5", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "flk:5", "3" },
    { "col:1,2,3;mk:dm;mk:dm", "he:5", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "hk:5", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "lo:5", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "lok:5", "3" },
    { "col:1,2,3;mk:dm;mk:dm", "get:9", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "has:9", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "ce:9", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "ck:9", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "fl:9", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "flk:9", "3" },
    { "col:1,2,3;mk:dm;mk:dm", "he:9", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "hk:9", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "lo:9", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "lok:9", "3" },
    { "col:1,2,3;mk:dm;mk:dm", "hasv:0", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "hasv:1", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "hasv:2", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "hasv:3", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "hasv:5", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "hasv:9", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "hasv:101", "true" },
    { "col:1,2,3;mk:dm;mk:dm", "hasv:~", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "get:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;mk:dm", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;mk:dm", "ce:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;mk:dm", "fl:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;mk:dm", "he:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;mk:dm", "lo:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;mk:dm", "vstr", "{3=103, 2=102, 1=101}" },
    { "col:1,2,3;mk:dm;mk:dm", "vsize", "3" },
    { "col:1,2,3;mk:dm;mk:dm", "vempty", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "vhash", "300" },
    { "col:1,2,3;mk:dm;mk:dm", "vfk", "3" },
    { "col:1,2,3;mk:dm;mk:dm", "vlk", "1" },
    { "col:1,2,3;mk:dm;mk:dm", "vfe", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "vle", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "vks", "[3, 2, 1]" },
    { "col:1,2,3;mk:dm;mk:dm", "vallv", "[103, 102, 101]" },
    { "col:1,2,3;mk:dm;mk:dm", "ves", "[3=103, 2=102, 1=101]" },
    { "col:1,2,3;mk:dm;mk:dm", "vesit", "3=103,2=102,1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "veqself", "true" },
    { "col:1,2,3;mk:dm;mk:dm", "vget:0", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "vhas:0", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "vce:0", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "vfl:0", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "vhe:0", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "vlo:0", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "vget:1", "101" },
    { "col:1,2,3;mk:dm;mk:dm", "vhas:1", "true" },
    { "col:1,2,3;mk:dm;mk:dm", "vce:1", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "vfl:1", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "vhe:1", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "vlo:1", "2=102" },
    { "col:1,2,3;mk:dm;mk:dm", "vget:2", "102" },
    { "col:1,2,3;mk:dm;mk:dm", "vhas:2", "true" },
    { "col:1,2,3;mk:dm;mk:dm", "vce:2", "2=102" },
    { "col:1,2,3;mk:dm;mk:dm", "vfl:2", "2=102" },
    { "col:1,2,3;mk:dm;mk:dm", "vhe:2", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "vlo:2", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "vget:3", "103" },
    { "col:1,2,3;mk:dm;mk:dm", "vhas:3", "true" },
    { "col:1,2,3;mk:dm;mk:dm", "vce:3", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "vfl:3", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "vhe:3", "2=102" },
    { "col:1,2,3;mk:dm;mk:dm", "vlo:3", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "vget:5", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "vhas:5", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "vce:5", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "vfl:5", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "vhe:5", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "vlo:5", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "vget:9", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "vhas:9", "false" },
    { "col:1,2,3;mk:dm;mk:dm", "vce:9", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "vfl:9", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "vhe:9", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "vlo:9", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "do:p:9", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "do:p:0", "~" },
    { "col:1,2,3;mk:dm;mk:dm", "do:p:2", "102" },
    { "col:1,2,3;mk:dm;mk:dm", "do:rm:1", "101" },
    { "col:1,2,3;mk:dm;mk:dm", "do:cl", "done" },
    { "col:1,2,3;mk:dm;mk:dm", "do:pfe", "3=103" },
    { "col:1,2,3;mk:dm;mk:dm", "do:ple", "1=101" },
    { "col:1,2,3;mk:dm;mk:dm", "do:pal:2,3", "done" },
    { "col:1,2,3;mk:dm;mk:dm", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;mk:dm", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;mk:dm", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "size", "5" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "empty", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hash", "516" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "fk", "1" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lk", "5" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "le", "5=105" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "eqself", "true" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "get:0", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "has:0", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "get:1", "101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "has:1", "true" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "get:2", "102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "has:2", "true" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "get:3", "103" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "has:3", "true" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "get:5", "105" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "has:5", "true" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "he:5", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "get:9", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "has:9", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "he:9", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vstr", "{1=101, 2=102}" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vsize", "2" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vempty", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhash", "200" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vfk", "1" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vlk", "2" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vfe", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vle", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vks", "[1, 2]" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vallv", "[101, 102]" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "ves", "[1=101, 2=102]" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vesit", "1=101,2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "veqself", "true" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vce:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhe:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vget:1", "101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vce:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vfl:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhe:2", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vlo:2", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vce:3", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vfl:3", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhe:3", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vfl:5", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vlo:5", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vfl:9", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "vlo:9", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "do:rm:1", "101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "do:pfe", "1=101" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "do:ple", "2=102" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;mk:hm:3", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "str", "{0=100, 1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "size", "6" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "empty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hash", "616" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "fk", "0" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lk", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "fe", "0=100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "le", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ks", "[0, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "allv", "[100, 101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "es", "[0=100, 1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "esit", "0=100,1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "dks", "[5, 4, 3, 2, 1, 0]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "get:0", "100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "has:0", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ce:0", "0=100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ck:0", "0" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "fl:0", "0=100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "flk:0", "0" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "get:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "has:1", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lo:1", "0=100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lok:1", "0" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "get:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "has:2", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "get:3", "103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "get:5", "105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "he:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "get:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "he:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vstr", "{0=100, 1=101, 2=102}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vsize", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhash", "300" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vfk", "0" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vlk", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vfe", "0=100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vle", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vks", "[0, 1, 2]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vallv", "[100, 101, 102]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "ves", "[0=100, 1=101, 2=102]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vesit", "0=100,1=101,2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vget:0", "100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhas:0", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vce:0", "0=100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vfl:0", "0=100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhe:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vget:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vce:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vfl:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vlo:1", "0=100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhe:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vlo:2", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vce:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vfl:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhe:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vfl:5", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vlo:5", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vfl:9", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "vlo:9", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "do:p:0", "100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "do:rm:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "do:pfe", "0=100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "do:ple", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:0", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "size", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "empty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hash", "516" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "fk", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lk", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "le", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "get:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "get:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "has:1", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "get:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "has:2", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "get:3", "103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "get:5", "105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "he:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "get:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "he:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vstr", "{1=101, 2=102}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vsize", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhash", "200" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vfk", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vlk", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vfe", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vle", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vks", "[1, 2]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vallv", "[101, 102]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "ves", "[1=101, 2=102]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vesit", "1=101,2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vce:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhe:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vget:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vce:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vfl:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhe:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vlo:2", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vce:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vfl:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhe:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vfl:5", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vlo:5", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vfl:9", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "vlo:9", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "do:rm:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "do:pfe", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "do:ple", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:p:2", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "str", "{2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "size", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "empty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hash", "416" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "fk", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lk", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "fe", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "le", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ks", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "allv", "[102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "es", "[2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "esit", "2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "dks", "[5, 4, 3, 2]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "get:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ce:0", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ck:0", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "he:0", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hk:0", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "get:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "has:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ce:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ck:1", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "fl:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "flk:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "get:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "has:2", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lo:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lok:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "get:3", "103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "get:5", "105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "he:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "get:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "he:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hasv:101", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vstr", "{2=102}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vsize", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhash", "100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vfk", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vlk", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vfe", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vle", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vks", "[2]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vallv", "[102]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "ves", "[2=102]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vesit", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vce:0", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhe:0", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vce:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhe:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vce:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vfl:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhe:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vfl:5", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vlo:5", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vfl:9", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "vlo:9", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "do:pfe", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "do:ple", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:rm:1", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "str", "{3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "size", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "empty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hash", "316" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "fk", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lk", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "fe", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "le", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ks", "[3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "allv", "[103, 104, 105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "es", "[3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "esit", "3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "dks", "[5, 4, 3]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "get:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ce:0", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ck:0", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "he:0", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hk:0", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "get:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "has:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ce:1", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ck:1", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "fl:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "flk:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "he:1", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hk:1", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "get:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "has:2", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ce:2", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ck:2", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "fl:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "flk:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lo:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lok:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "get:3", "103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lo:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lok:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "get:5", "105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "he:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "get:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "he:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hasv:101", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vstr", "{}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vsize", "0" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vempty", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhash", "0" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vfk", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vlk", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vfe", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vle", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vks", "[]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vallv", "[]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "ves", "[]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vesit", "" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vce:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhe:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vce:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhe:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vget:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vce:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vfl:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhe:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vce:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vfl:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhe:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vlo:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vfl:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vlo:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vfl:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "vlo:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "do:p:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "do:pfe", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "do:ple", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:cl", "do:pv:2=~", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "str", "{2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "size", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "empty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hash", "416" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "fk", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lk", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "fe", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "le", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ks", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "allv", "[102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "es", "[2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "esit", "2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "dks", "[5, 4, 3, 2]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "get:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ce:0", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ck:0", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "he:0", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hk:0", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "get:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "has:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ce:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ck:1", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "fl:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "flk:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "get:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "has:2", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lo:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lok:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "get:3", "103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "get:5", "105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "he:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "get:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "he:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hasv:101", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vstr", "{2=102}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vsize", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhash", "100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vfk", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vlk", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vfe", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vle", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vks", "[2]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vallv", "[102]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "ves", "[2=102]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vesit", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vce:0", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhe:0", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vce:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhe:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vce:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vfl:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhe:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vfl:5", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vlo:5", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vfl:9", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "vlo:9", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "do:pfe", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "do:ple", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pfe", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "str", "{1=101, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "size", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "empty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hash", "416" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "fk", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lk", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "le", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ks", "[1, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "allv", "[101, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "es", "[1=101, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "esit", "1=101,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "dks", "[5, 4, 3, 1]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "get:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "get:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "has:1", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "he:1", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hk:1", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "get:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "has:2", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ce:2", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ck:2", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "fl:2", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "flk:2", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "get:3", "103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lo:3", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lok:3", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "get:5", "105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "he:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "get:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "he:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vstr", "{1=101}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vsize", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhash", "100" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vfk", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vlk", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vfe", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vle", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vks", "[1]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vallv", "[101]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "ves", "[1=101]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vesit", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vce:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhe:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vget:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vce:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vfl:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhe:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vget:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vce:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vfl:2", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhe:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vlo:2", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vce:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vfl:3", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhe:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vlo:3", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vfl:5", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vlo:5", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vfl:9", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "vlo:9", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "do:p:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "do:rm:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "do:pfe", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "do:ple", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:ple", "do:pv:2=~", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "str", "{1=101, 5=105}" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "size", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "empty", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hash", "208" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "fk", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lk", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "le", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ks", "[1, 5]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "allv", "[101, 105]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "es", "[1=101, 5=105]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "esit", "1=101,5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "dks", "[5, 1]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "eqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "get:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "has:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "get:1", "101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "has:1", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "he:1", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hk:1", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "get:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "has:2", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ce:2", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ck:2", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "fl:2", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "flk:2", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "he:2", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hk:2", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "get:3", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "has:3", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ce:3", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ck:3", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "fl:3", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "flk:3", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "he:3", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hk:3", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lo:3", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lok:3", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "get:5", "105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "has:5", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "he:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lo:5", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lok:5", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "get:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "has:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "he:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vstr", "{}" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vsize", "0" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vempty", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhash", "0" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vfk", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vlk", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vfe", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vle", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vks", "[]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vallv", "[]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "ves", "[]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vesit", "" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "veqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vce:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhe:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vce:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhe:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vget:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vce:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vfl:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhe:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vce:3", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vfl:3", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhe:3", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vlo:3", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vfl:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vlo:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vfl:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "vlo:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "do:p:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "do:pfe", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "do:ple", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:cl", "do:pv:2=~", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "str", "{1=101, 2=102, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "size", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "empty", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hash", "416" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "fk", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lk", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "le", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ks", "[1, 2, 4, 5]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "allv", "[101, 102, 104, 105]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "es", "[1=101, 2=102, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "esit", "1=101,2=102,4=104,5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "dks", "[5, 4, 2, 1]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "eqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "get:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "has:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "get:1", "101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "has:1", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "get:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "has:2", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "he:2", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hk:2", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "get:3", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "has:3", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ce:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ck:3", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "fl:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "flk:3", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "get:5", "105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "has:5", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "he:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "get:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "has:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "he:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vstr", "{2=102, 4=104}" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vsize", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vempty", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhash", "208" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vfk", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vlk", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vfe", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vle", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vks", "[2, 4]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vallv", "[102, 104]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "ves", "[2=102, 4=104]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vesit", "2=102,4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "veqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vce:0", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhe:0", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vce:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhe:2", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vce:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vfl:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhe:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vfl:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vlo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vfl:9", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "vlo:9", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "do:pfe", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "do:ple", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:rm:3", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106}" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "size", "6" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "empty", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hash", "624" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "fk", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lk", "6" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "le", "6=106" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ks", "[1, 2, 3, 4, 5, 6]" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "allv", "[101, 102, 103, 104, 105, 106]" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "es", "[1=101, 2=102, 3=103, 4=104, 5=105, 6=106]" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "esit", "1=101,2=102,3=103,4=104,5=105,6=106" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "dks", "[6, 5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "eqself", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "get:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "has:0", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "get:1", "101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "has:1", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "get:2", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "has:2", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "get:3", "103" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "has:3", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "get:5", "105" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "has:5", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "he:5", "6=106" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hk:5", "6" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "get:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "has:9", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "fl:9", "6=106" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "flk:9", "6" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "he:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lo:9", "6=106" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lok:9", "6" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vstr", "{6=106, 5=105, 4=104, 3=103, 2=102, 1=101}" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vsize", "6" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vempty", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhash", "624" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vfk", "6" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vlk", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vfe", "6=106" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vle", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vks", "[6, 5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vallv", "[106, 105, 104, 103, 102, 101]" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "ves", "[6=106, 5=105, 4=104, 3=103, 2=102, 1=101]" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vesit", "6=106,5=105,4=104,3=103,2=102,1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "veqself", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vce:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vfl:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhe:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vlo:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vget:1", "101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vce:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vfl:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhe:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vlo:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhe:2", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vlo:2", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhe:3", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vlo:3", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vget:5", "105" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vce:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vfl:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhe:5", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vlo:5", "6=106" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vce:9", "6=106" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vfl:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vhe:9", "6=106" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "vlo:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "do:p:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "do:rm:1", "101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "do:pfe", "6=106" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "do:ple", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:p:6", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "str", "{1=101, 2=102, 3=103, 4=104}" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "size", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "empty", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hash", "408" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "fk", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lk", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "le", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ks", "[1, 2, 3, 4]" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "allv", "[101, 102, 103, 104]" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "es", "[1=101, 2=102, 3=103, 4=104]" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "esit", "1=101,2=102,3=103,4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "dks", "[4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "eqself", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "get:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "has:0", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "get:1", "101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "has:1", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "get:2", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "has:2", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "get:3", "103" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "has:3", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "get:5", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "has:5", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ce:5", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ck:5", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "fl:5", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "flk:5", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "he:5", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "get:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "has:9", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "fl:9", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "flk:9", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "he:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lo:9", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lok:9", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vstr", "{4=104, 3=103, 2=102, 1=101}" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vsize", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vempty", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhash", "408" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vfk", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vlk", "1" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vfe", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vle", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vks", "[4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vallv", "[104, 103, 102, 101]" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "ves", "[4=104, 3=103, 2=102, 1=101]" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vesit", "4=104,3=103,2=102,1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "veqself", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vce:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vfl:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhe:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vlo:0", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vget:1", "101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vce:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vfl:1", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhe:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vlo:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhe:2", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vlo:2", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhe:3", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vlo:3", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vce:5", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vfl:5", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhe:5", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vlo:5", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vce:9", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vfl:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vhe:9", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "vlo:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "do:p:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "do:rm:1", "101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "do:pfe", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "do:ple", "1=101" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:pfe", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "str", "{2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "size", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "empty", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hash", "416" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "fk", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lk", "5" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "fe", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "le", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ks", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "allv", "[102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "es", "[2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "esit", "2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "dks", "[5, 4, 3, 2]" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "eqself", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "get:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "has:0", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ce:0", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ck:0", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "he:0", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hk:0", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "get:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "has:1", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ce:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ck:1", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "fl:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "flk:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "get:2", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "has:2", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lo:2", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lok:2", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "get:3", "103" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "has:3", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "get:5", "105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "has:5", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "he:5", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "get:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "has:9", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "he:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hasv:101", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vstr", "{5=105, 4=104, 3=103, 2=102}" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vsize", "4" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vempty", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhash", "416" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vfk", "5" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vlk", "2" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vfe", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vle", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vks", "[5, 4, 3, 2]" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vallv", "[105, 104, 103, 102]" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "ves", "[5=105, 4=104, 3=103, 2=102]" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vesit", "5=105,4=104,3=103,2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "veqself", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vce:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vfl:0", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhe:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vlo:0", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vce:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vfl:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhe:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vlo:1", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhe:2", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vlo:2", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhe:3", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vlo:3", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vget:5", "105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vce:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vfl:5", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhe:5", "4=104" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vlo:5", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vce:9", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vfl:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vhe:9", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "vlo:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "do:p:9", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "do:pfe", "5=105" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "do:ple", "2=102" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:dm;vo:ple", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 9=109}" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "size", "6" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "empty", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hash", "616" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "fk", "1" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lk", "9" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "le", "9=109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ks", "[1, 2, 3, 4, 5, 9]" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "allv", "[101, 102, 103, 104, 105, 109]" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "es", "[1=101, 2=102, 3=103, 4=104, 5=105, 9=109]" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "esit", "1=101,2=102,3=103,4=104,5=105,9=109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "dks", "[9, 5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "eqself", "true" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "get:0", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "has:0", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "get:1", "101" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "has:1", "true" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "get:2", "102" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "has:2", "true" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "get:3", "103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "has:3", "true" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "get:5", "105" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "has:5", "true" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "he:5", "9=109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hk:5", "9" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "get:9", "109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "has:9", "true" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ce:9", "9=109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ck:9", "9" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "fl:9", "9=109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "flk:9", "9" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "he:9", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vstr", "{3=103, 4=104, 5=105, 9=109}" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vsize", "4" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vempty", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhash", "416" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vfk", "3" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vlk", "9" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vfe", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vle", "9=109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vks", "[3, 4, 5, 9]" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vallv", "[103, 104, 105, 109]" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "ves", "[3=103, 4=104, 5=105, 9=109]" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vesit", "3=103,4=104,5=105,9=109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "veqself", "true" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vce:0", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhe:0", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vce:1", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhe:1", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vget:2", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vce:2", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vfl:2", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhe:2", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhe:3", "4=104" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vlo:3", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vget:5", "105" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vce:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vfl:5", "5=105" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhe:5", "9=109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vlo:5", "4=104" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vget:9", "109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhas:9", "true" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vce:9", "9=109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vfl:9", "9=109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "vlo:9", "5=105" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "do:p:9", "109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "do:p:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "do:pfe", "3=103" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "do:ple", "9=109" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:9", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "str", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "size", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "empty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "fk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "fe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "le", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "allv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "es", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "esit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "dks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "eqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "get:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "has:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ce:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ck:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "fl:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "flk:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "he:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hk:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lo:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lok:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "get:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "has:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ce:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ck:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "fl:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "flk:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "he:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hk:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lo:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lok:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "get:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "has:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ce:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ck:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "fl:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "flk:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "he:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hk:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lo:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lok:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "get:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "has:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ce:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ck:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "fl:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "flk:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "he:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hk:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lo:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lok:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "get:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "has:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ce:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ck:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "fl:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "flk:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "he:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hk:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lo:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lok:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "get:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "has:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ce:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ck:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "fl:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "flk:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "he:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hk:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lo:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lok:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hasv:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hasv:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hasv:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hasv:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hasv:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hasv:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hasv:101", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "hasv:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "get:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "has:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "ce:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "fl:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "he:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:tm:3;vo:p:0", "lo:~", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:2,2", "str", "{1=101, 2=102, 3=103}" },
    { "col:1,2,3;mk:sm:2,2", "size", "3" },
    { "col:1,2,3;mk:sm:2,2", "empty", "false" },
    { "col:1,2,3;mk:sm:2,2", "hash", "300" },
    { "col:1,2,3;mk:sm:2,2", "fk", "1" },
    { "col:1,2,3;mk:sm:2,2", "lk", "3" },
    { "col:1,2,3;mk:sm:2,2", "fe", "1=101" },
    { "col:1,2,3;mk:sm:2,2", "le", "3=103" },
    { "col:1,2,3;mk:sm:2,2", "ks", "[1, 2, 3]" },
    { "col:1,2,3;mk:sm:2,2", "allv", "[101, 102, 103]" },
    { "col:1,2,3;mk:sm:2,2", "es", "[1=101, 2=102, 3=103]" },
    { "col:1,2,3;mk:sm:2,2", "esit", "1=101,2=102,3=103" },
    { "col:1,2,3;mk:sm:2,2", "dks", "[3, 2, 1]" },
    { "col:1,2,3;mk:sm:2,2", "eqself", "true" },
    { "col:1,2,3;mk:sm:2,2", "get:0", "~" },
    { "col:1,2,3;mk:sm:2,2", "has:0", "false" },
    { "col:1,2,3;mk:sm:2,2", "ce:0", "1=101" },
    { "col:1,2,3;mk:sm:2,2", "ck:0", "1" },
    { "col:1,2,3;mk:sm:2,2", "fl:0", "~" },
    { "col:1,2,3;mk:sm:2,2", "flk:0", "~" },
    { "col:1,2,3;mk:sm:2,2", "he:0", "1=101" },
    { "col:1,2,3;mk:sm:2,2", "hk:0", "1" },
    { "col:1,2,3;mk:sm:2,2", "lo:0", "~" },
    { "col:1,2,3;mk:sm:2,2", "lok:0", "~" },
    { "col:1,2,3;mk:sm:2,2", "get:1", "101" },
    { "col:1,2,3;mk:sm:2,2", "has:1", "true" },
    { "col:1,2,3;mk:sm:2,2", "ce:1", "1=101" },
    { "col:1,2,3;mk:sm:2,2", "ck:1", "1" },
    { "col:1,2,3;mk:sm:2,2", "fl:1", "1=101" },
    { "col:1,2,3;mk:sm:2,2", "flk:1", "1" },
    { "col:1,2,3;mk:sm:2,2", "he:1", "2=102" },
    { "col:1,2,3;mk:sm:2,2", "hk:1", "2" },
    { "col:1,2,3;mk:sm:2,2", "lo:1", "~" },
    { "col:1,2,3;mk:sm:2,2", "lok:1", "~" },
    { "col:1,2,3;mk:sm:2,2", "get:2", "102" },
    { "col:1,2,3;mk:sm:2,2", "has:2", "true" },
    { "col:1,2,3;mk:sm:2,2", "ce:2", "2=102" },
    { "col:1,2,3;mk:sm:2,2", "ck:2", "2" },
    { "col:1,2,3;mk:sm:2,2", "fl:2", "2=102" },
    { "col:1,2,3;mk:sm:2,2", "flk:2", "2" },
    { "col:1,2,3;mk:sm:2,2", "he:2", "3=103" },
    { "col:1,2,3;mk:sm:2,2", "hk:2", "3" },
    { "col:1,2,3;mk:sm:2,2", "lo:2", "1=101" },
    { "col:1,2,3;mk:sm:2,2", "lok:2", "1" },
    { "col:1,2,3;mk:sm:2,2", "get:3", "103" },
    { "col:1,2,3;mk:sm:2,2", "has:3", "true" },
    { "col:1,2,3;mk:sm:2,2", "ce:3", "3=103" },
    { "col:1,2,3;mk:sm:2,2", "ck:3", "3" },
    { "col:1,2,3;mk:sm:2,2", "fl:3", "3=103" },
    { "col:1,2,3;mk:sm:2,2", "flk:3", "3" },
    { "col:1,2,3;mk:sm:2,2", "he:3", "~" },
    { "col:1,2,3;mk:sm:2,2", "hk:3", "~" },
    { "col:1,2,3;mk:sm:2,2", "lo:3", "2=102" },
    { "col:1,2,3;mk:sm:2,2", "lok:3", "2" },
    { "col:1,2,3;mk:sm:2,2", "get:5", "~" },
    { "col:1,2,3;mk:sm:2,2", "has:5", "false" },
    { "col:1,2,3;mk:sm:2,2", "ce:5", "~" },
    { "col:1,2,3;mk:sm:2,2", "ck:5", "~" },
    { "col:1,2,3;mk:sm:2,2", "fl:5", "3=103" },
    { "col:1,2,3;mk:sm:2,2", "flk:5", "3" },
    { "col:1,2,3;mk:sm:2,2", "he:5", "~" },
    { "col:1,2,3;mk:sm:2,2", "hk:5", "~" },
    { "col:1,2,3;mk:sm:2,2", "lo:5", "3=103" },
    { "col:1,2,3;mk:sm:2,2", "lok:5", "3" },
    { "col:1,2,3;mk:sm:2,2", "get:9", "~" },
    { "col:1,2,3;mk:sm:2,2", "has:9", "false" },
    { "col:1,2,3;mk:sm:2,2", "ce:9", "~" },
    { "col:1,2,3;mk:sm:2,2", "ck:9", "~" },
    { "col:1,2,3;mk:sm:2,2", "fl:9", "3=103" },
    { "col:1,2,3;mk:sm:2,2", "flk:9", "3" },
    { "col:1,2,3;mk:sm:2,2", "he:9", "~" },
    { "col:1,2,3;mk:sm:2,2", "hk:9", "~" },
    { "col:1,2,3;mk:sm:2,2", "lo:9", "3=103" },
    { "col:1,2,3;mk:sm:2,2", "lok:9", "3" },
    { "col:1,2,3;mk:sm:2,2", "hasv:0", "false" },
    { "col:1,2,3;mk:sm:2,2", "hasv:1", "false" },
    { "col:1,2,3;mk:sm:2,2", "hasv:2", "false" },
    { "col:1,2,3;mk:sm:2,2", "hasv:3", "false" },
    { "col:1,2,3;mk:sm:2,2", "hasv:5", "false" },
    { "col:1,2,3;mk:sm:2,2", "hasv:9", "false" },
    { "col:1,2,3;mk:sm:2,2", "hasv:101", "true" },
    { "col:1,2,3;mk:sm:2,2", "hasv:~", "false" },
    { "col:1,2,3;mk:sm:2,2", "get:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:2,2", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:2,2", "ce:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:2,2", "fl:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:2,2", "he:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:2,2", "lo:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:2,2", "vstr", "{}" },
    { "col:1,2,3;mk:sm:2,2", "vsize", "0" },
    { "col:1,2,3;mk:sm:2,2", "vempty", "true" },
    { "col:1,2,3;mk:sm:2,2", "vhash", "0" },
    { "col:1,2,3;mk:sm:2,2", "vfk", "!NoSuchElementException" },
    { "col:1,2,3;mk:sm:2,2", "vlk", "!NoSuchElementException" },
    { "col:1,2,3;mk:sm:2,2", "vfe", "~" },
    { "col:1,2,3;mk:sm:2,2", "vle", "~" },
    { "col:1,2,3;mk:sm:2,2", "vks", "[]" },
    { "col:1,2,3;mk:sm:2,2", "vallv", "[]" },
    { "col:1,2,3;mk:sm:2,2", "ves", "[]" },
    { "col:1,2,3;mk:sm:2,2", "vesit", "" },
    { "col:1,2,3;mk:sm:2,2", "veqself", "true" },
    { "col:1,2,3;mk:sm:2,2", "vget:0", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhas:0", "false" },
    { "col:1,2,3;mk:sm:2,2", "vce:0", "~" },
    { "col:1,2,3;mk:sm:2,2", "vfl:0", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhe:0", "~" },
    { "col:1,2,3;mk:sm:2,2", "vlo:0", "~" },
    { "col:1,2,3;mk:sm:2,2", "vget:1", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhas:1", "false" },
    { "col:1,2,3;mk:sm:2,2", "vce:1", "~" },
    { "col:1,2,3;mk:sm:2,2", "vfl:1", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhe:1", "~" },
    { "col:1,2,3;mk:sm:2,2", "vlo:1", "~" },
    { "col:1,2,3;mk:sm:2,2", "vget:2", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhas:2", "false" },
    { "col:1,2,3;mk:sm:2,2", "vce:2", "~" },
    { "col:1,2,3;mk:sm:2,2", "vfl:2", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhe:2", "~" },
    { "col:1,2,3;mk:sm:2,2", "vlo:2", "~" },
    { "col:1,2,3;mk:sm:2,2", "vget:3", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhas:3", "false" },
    { "col:1,2,3;mk:sm:2,2", "vce:3", "~" },
    { "col:1,2,3;mk:sm:2,2", "vfl:3", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhe:3", "~" },
    { "col:1,2,3;mk:sm:2,2", "vlo:3", "~" },
    { "col:1,2,3;mk:sm:2,2", "vget:5", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhas:5", "false" },
    { "col:1,2,3;mk:sm:2,2", "vce:5", "~" },
    { "col:1,2,3;mk:sm:2,2", "vfl:5", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhe:5", "~" },
    { "col:1,2,3;mk:sm:2,2", "vlo:5", "~" },
    { "col:1,2,3;mk:sm:2,2", "vget:9", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhas:9", "false" },
    { "col:1,2,3;mk:sm:2,2", "vce:9", "~" },
    { "col:1,2,3;mk:sm:2,2", "vfl:9", "~" },
    { "col:1,2,3;mk:sm:2,2", "vhe:9", "~" },
    { "col:1,2,3;mk:sm:2,2", "vlo:9", "~" },
    { "col:1,2,3;mk:sm:2,2", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:2,2", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:2,2", "do:p:2", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:2,2", "do:rm:1", "~" },
    { "col:1,2,3;mk:sm:2,2", "do:cl", "done" },
    { "col:1,2,3;mk:sm:2,2", "do:pfe", "~" },
    { "col:1,2,3;mk:sm:2,2", "do:ple", "~" },
    { "col:1,2,3;mk:sm:2,2", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:2,2", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:2,2", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:2,2", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "str", "{1=101, 2=102, 3=103}" },
    { "col:1,2,3;mk:sm:1,true,1,true", "size", "3" },
    { "col:1,2,3;mk:sm:1,true,1,true", "empty", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hash", "300" },
    { "col:1,2,3;mk:sm:1,true,1,true", "fk", "1" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lk", "3" },
    { "col:1,2,3;mk:sm:1,true,1,true", "fe", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "le", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ks", "[1, 2, 3]" },
    { "col:1,2,3;mk:sm:1,true,1,true", "allv", "[101, 102, 103]" },
    { "col:1,2,3;mk:sm:1,true,1,true", "es", "[1=101, 2=102, 3=103]" },
    { "col:1,2,3;mk:sm:1,true,1,true", "esit", "1=101,2=102,3=103" },
    { "col:1,2,3;mk:sm:1,true,1,true", "dks", "[3, 2, 1]" },
    { "col:1,2,3;mk:sm:1,true,1,true", "eqself", "true" },
    { "col:1,2,3;mk:sm:1,true,1,true", "get:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "has:0", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ce:0", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ck:0", "1" },
    { "col:1,2,3;mk:sm:1,true,1,true", "fl:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "flk:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "he:0", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hk:0", "1" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lo:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lok:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "get:1", "101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "has:1", "true" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ce:1", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ck:1", "1" },
    { "col:1,2,3;mk:sm:1,true,1,true", "fl:1", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "flk:1", "1" },
    { "col:1,2,3;mk:sm:1,true,1,true", "he:1", "2=102" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hk:1", "2" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lo:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lok:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "get:2", "102" },
    { "col:1,2,3;mk:sm:1,true,1,true", "has:2", "true" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ce:2", "2=102" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ck:2", "2" },
    { "col:1,2,3;mk:sm:1,true,1,true", "fl:2", "2=102" },
    { "col:1,2,3;mk:sm:1,true,1,true", "flk:2", "2" },
    { "col:1,2,3;mk:sm:1,true,1,true", "he:2", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hk:2", "3" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lo:2", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lok:2", "1" },
    { "col:1,2,3;mk:sm:1,true,1,true", "get:3", "103" },
    { "col:1,2,3;mk:sm:1,true,1,true", "has:3", "true" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ce:3", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ck:3", "3" },
    { "col:1,2,3;mk:sm:1,true,1,true", "fl:3", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,true", "flk:3", "3" },
    { "col:1,2,3;mk:sm:1,true,1,true", "he:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hk:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lo:3", "2=102" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lok:3", "2" },
    { "col:1,2,3;mk:sm:1,true,1,true", "get:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "has:5", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ce:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ck:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "fl:5", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,true", "flk:5", "3" },
    { "col:1,2,3;mk:sm:1,true,1,true", "he:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hk:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lo:5", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lok:5", "3" },
    { "col:1,2,3;mk:sm:1,true,1,true", "get:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "has:9", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ce:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ck:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "fl:9", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,true", "flk:9", "3" },
    { "col:1,2,3;mk:sm:1,true,1,true", "he:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hk:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lo:9", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lok:9", "3" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hasv:0", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hasv:1", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hasv:2", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hasv:3", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hasv:5", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hasv:9", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hasv:101", "true" },
    { "col:1,2,3;mk:sm:1,true,1,true", "hasv:~", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "get:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ce:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "fl:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "he:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "lo:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vstr", "{1=101}" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vsize", "1" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vempty", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhash", "100" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vfk", "1" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vlk", "1" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vfe", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vle", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vks", "[1]" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vallv", "[101]" },
    { "col:1,2,3;mk:sm:1,true,1,true", "ves", "[1=101]" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vesit", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "veqself", "true" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vget:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhas:0", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vce:0", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vfl:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhe:0", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vlo:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vget:1", "101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhas:1", "true" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vce:1", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vfl:1", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhe:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vlo:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vget:2", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhas:2", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vce:2", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vfl:2", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhe:2", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vlo:2", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vget:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhas:3", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vce:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vfl:3", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhe:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vlo:3", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vget:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhas:5", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vce:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vfl:5", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhe:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vlo:5", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vget:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhas:9", "false" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vce:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vfl:9", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vhe:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,true", "vlo:9", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "do:p:2", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "do:rm:1", "101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "do:cl", "done" },
    { "col:1,2,3;mk:sm:1,true,1,true", "do:pfe", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "do:ple", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,true", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,true", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "str", "{1=101, 2=102, 3=103}" },
    { "col:1,2,3;mk:sm:1,true,1,false", "size", "3" },
    { "col:1,2,3;mk:sm:1,true,1,false", "empty", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hash", "300" },
    { "col:1,2,3;mk:sm:1,true,1,false", "fk", "1" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lk", "3" },
    { "col:1,2,3;mk:sm:1,true,1,false", "fe", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,false", "le", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ks", "[1, 2, 3]" },
    { "col:1,2,3;mk:sm:1,true,1,false", "allv", "[101, 102, 103]" },
    { "col:1,2,3;mk:sm:1,true,1,false", "es", "[1=101, 2=102, 3=103]" },
    { "col:1,2,3;mk:sm:1,true,1,false", "esit", "1=101,2=102,3=103" },
    { "col:1,2,3;mk:sm:1,true,1,false", "dks", "[3, 2, 1]" },
    { "col:1,2,3;mk:sm:1,true,1,false", "eqself", "true" },
    { "col:1,2,3;mk:sm:1,true,1,false", "get:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "has:0", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ce:0", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ck:0", "1" },
    { "col:1,2,3;mk:sm:1,true,1,false", "fl:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "flk:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "he:0", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hk:0", "1" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lo:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lok:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "get:1", "101" },
    { "col:1,2,3;mk:sm:1,true,1,false", "has:1", "true" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ce:1", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ck:1", "1" },
    { "col:1,2,3;mk:sm:1,true,1,false", "fl:1", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,false", "flk:1", "1" },
    { "col:1,2,3;mk:sm:1,true,1,false", "he:1", "2=102" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hk:1", "2" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lo:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lok:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "get:2", "102" },
    { "col:1,2,3;mk:sm:1,true,1,false", "has:2", "true" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ce:2", "2=102" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ck:2", "2" },
    { "col:1,2,3;mk:sm:1,true,1,false", "fl:2", "2=102" },
    { "col:1,2,3;mk:sm:1,true,1,false", "flk:2", "2" },
    { "col:1,2,3;mk:sm:1,true,1,false", "he:2", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hk:2", "3" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lo:2", "1=101" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lok:2", "1" },
    { "col:1,2,3;mk:sm:1,true,1,false", "get:3", "103" },
    { "col:1,2,3;mk:sm:1,true,1,false", "has:3", "true" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ce:3", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ck:3", "3" },
    { "col:1,2,3;mk:sm:1,true,1,false", "fl:3", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,false", "flk:3", "3" },
    { "col:1,2,3;mk:sm:1,true,1,false", "he:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hk:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lo:3", "2=102" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lok:3", "2" },
    { "col:1,2,3;mk:sm:1,true,1,false", "get:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "has:5", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ce:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ck:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "fl:5", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,false", "flk:5", "3" },
    { "col:1,2,3;mk:sm:1,true,1,false", "he:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hk:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lo:5", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lok:5", "3" },
    { "col:1,2,3;mk:sm:1,true,1,false", "get:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "has:9", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ce:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ck:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "fl:9", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,false", "flk:9", "3" },
    { "col:1,2,3;mk:sm:1,true,1,false", "he:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hk:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lo:9", "3=103" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lok:9", "3" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hasv:0", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hasv:1", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hasv:2", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hasv:3", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hasv:5", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hasv:9", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hasv:101", "true" },
    { "col:1,2,3;mk:sm:1,true,1,false", "hasv:~", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "get:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ce:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "fl:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "he:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "lo:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vstr", "{}" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vsize", "0" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vempty", "true" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhash", "0" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vfk", "!NoSuchElementException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vlk", "!NoSuchElementException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vfe", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vle", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vks", "[]" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vallv", "[]" },
    { "col:1,2,3;mk:sm:1,true,1,false", "ves", "[]" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vesit", "" },
    { "col:1,2,3;mk:sm:1,true,1,false", "veqself", "true" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vget:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhas:0", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vce:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vfl:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhe:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vlo:0", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vget:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhas:1", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vce:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vfl:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhe:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vlo:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vget:2", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhas:2", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vce:2", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vfl:2", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhe:2", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vlo:2", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vget:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhas:3", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vce:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vfl:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhe:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vlo:3", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vget:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhas:5", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vce:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vfl:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhe:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vlo:5", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vget:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhas:9", "false" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vce:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vfl:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vhe:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "vlo:9", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "do:p:2", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "do:rm:1", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "do:cl", "done" },
    { "col:1,2,3;mk:sm:1,true,1,false", "do:pfe", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "do:ple", "~" },
    { "col:1,2,3;mk:sm:1,true,1,false", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,true,1,false", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:2;mk:hm:2", "str", "{2=102}" },
    { "col:2;mk:hm:2", "size", "1" },
    { "col:2;mk:hm:2", "empty", "false" },
    { "col:2;mk:hm:2", "hash", "100" },
    { "col:2;mk:hm:2", "fk", "2" },
    { "col:2;mk:hm:2", "lk", "2" },
    { "col:2;mk:hm:2", "fe", "2=102" },
    { "col:2;mk:hm:2", "le", "2=102" },
    { "col:2;mk:hm:2", "ks", "[2]" },
    { "col:2;mk:hm:2", "allv", "[102]" },
    { "col:2;mk:hm:2", "es", "[2=102]" },
    { "col:2;mk:hm:2", "esit", "2=102" },
    { "col:2;mk:hm:2", "dks", "[2]" },
    { "col:2;mk:hm:2", "eqself", "true" },
    { "col:2;mk:hm:2", "get:0", "~" },
    { "col:2;mk:hm:2", "has:0", "false" },
    { "col:2;mk:hm:2", "ce:0", "2=102" },
    { "col:2;mk:hm:2", "ck:0", "2" },
    { "col:2;mk:hm:2", "fl:0", "~" },
    { "col:2;mk:hm:2", "flk:0", "~" },
    { "col:2;mk:hm:2", "he:0", "2=102" },
    { "col:2;mk:hm:2", "hk:0", "2" },
    { "col:2;mk:hm:2", "lo:0", "~" },
    { "col:2;mk:hm:2", "lok:0", "~" },
    { "col:2;mk:hm:2", "get:1", "~" },
    { "col:2;mk:hm:2", "has:1", "false" },
    { "col:2;mk:hm:2", "ce:1", "2=102" },
    { "col:2;mk:hm:2", "ck:1", "2" },
    { "col:2;mk:hm:2", "fl:1", "~" },
    { "col:2;mk:hm:2", "flk:1", "~" },
    { "col:2;mk:hm:2", "he:1", "2=102" },
    { "col:2;mk:hm:2", "hk:1", "2" },
    { "col:2;mk:hm:2", "lo:1", "~" },
    { "col:2;mk:hm:2", "lok:1", "~" },
    { "col:2;mk:hm:2", "get:2", "102" },
    { "col:2;mk:hm:2", "has:2", "true" },
    { "col:2;mk:hm:2", "ce:2", "2=102" },
    { "col:2;mk:hm:2", "ck:2", "2" },
    { "col:2;mk:hm:2", "fl:2", "2=102" },
    { "col:2;mk:hm:2", "flk:2", "2" },
    { "col:2;mk:hm:2", "he:2", "~" },
    { "col:2;mk:hm:2", "hk:2", "~" },
    { "col:2;mk:hm:2", "lo:2", "~" },
    { "col:2;mk:hm:2", "lok:2", "~" },
    { "col:2;mk:hm:2", "get:3", "~" },
    { "col:2;mk:hm:2", "has:3", "false" },
    { "col:2;mk:hm:2", "ce:3", "~" },
    { "col:2;mk:hm:2", "ck:3", "~" },
    { "col:2;mk:hm:2", "fl:3", "2=102" },
    { "col:2;mk:hm:2", "flk:3", "2" },
    { "col:2;mk:hm:2", "he:3", "~" },
    { "col:2;mk:hm:2", "hk:3", "~" },
    { "col:2;mk:hm:2", "lo:3", "2=102" },
    { "col:2;mk:hm:2", "lok:3", "2" },
    { "col:2;mk:hm:2", "get:5", "~" },
    { "col:2;mk:hm:2", "has:5", "false" },
    { "col:2;mk:hm:2", "ce:5", "~" },
    { "col:2;mk:hm:2", "ck:5", "~" },
    { "col:2;mk:hm:2", "fl:5", "2=102" },
    { "col:2;mk:hm:2", "flk:5", "2" },
    { "col:2;mk:hm:2", "he:5", "~" },
    { "col:2;mk:hm:2", "hk:5", "~" },
    { "col:2;mk:hm:2", "lo:5", "2=102" },
    { "col:2;mk:hm:2", "lok:5", "2" },
    { "col:2;mk:hm:2", "get:9", "~" },
    { "col:2;mk:hm:2", "has:9", "false" },
    { "col:2;mk:hm:2", "ce:9", "~" },
    { "col:2;mk:hm:2", "ck:9", "~" },
    { "col:2;mk:hm:2", "fl:9", "2=102" },
    { "col:2;mk:hm:2", "flk:9", "2" },
    { "col:2;mk:hm:2", "he:9", "~" },
    { "col:2;mk:hm:2", "hk:9", "~" },
    { "col:2;mk:hm:2", "lo:9", "2=102" },
    { "col:2;mk:hm:2", "lok:9", "2" },
    { "col:2;mk:hm:2", "hasv:0", "false" },
    { "col:2;mk:hm:2", "hasv:1", "false" },
    { "col:2;mk:hm:2", "hasv:2", "false" },
    { "col:2;mk:hm:2", "hasv:3", "false" },
    { "col:2;mk:hm:2", "hasv:5", "false" },
    { "col:2;mk:hm:2", "hasv:9", "false" },
    { "col:2;mk:hm:2", "hasv:101", "false" },
    { "col:2;mk:hm:2", "hasv:~", "false" },
    { "col:2;mk:hm:2", "get:~", "!NullPointerException" },
    { "col:2;mk:hm:2", "has:~", "!NullPointerException" },
    { "col:2;mk:hm:2", "ce:~", "!NullPointerException" },
    { "col:2;mk:hm:2", "fl:~", "!NullPointerException" },
    { "col:2;mk:hm:2", "he:~", "!NullPointerException" },
    { "col:2;mk:hm:2", "lo:~", "!NullPointerException" },
    { "col:2;mk:hm:2", "vstr", "{}" },
    { "col:2;mk:hm:2", "vsize", "0" },
    { "col:2;mk:hm:2", "vempty", "true" },
    { "col:2;mk:hm:2", "vhash", "0" },
    { "col:2;mk:hm:2", "vfk", "!NoSuchElementException" },
    { "col:2;mk:hm:2", "vlk", "!NoSuchElementException" },
    { "col:2;mk:hm:2", "vfe", "~" },
    { "col:2;mk:hm:2", "vle", "~" },
    { "col:2;mk:hm:2", "vks", "[]" },
    { "col:2;mk:hm:2", "vallv", "[]" },
    { "col:2;mk:hm:2", "ves", "[]" },
    { "col:2;mk:hm:2", "vesit", "" },
    { "col:2;mk:hm:2", "veqself", "true" },
    { "col:2;mk:hm:2", "vget:0", "~" },
    { "col:2;mk:hm:2", "vhas:0", "false" },
    { "col:2;mk:hm:2", "vce:0", "~" },
    { "col:2;mk:hm:2", "vfl:0", "~" },
    { "col:2;mk:hm:2", "vhe:0", "~" },
    { "col:2;mk:hm:2", "vlo:0", "~" },
    { "col:2;mk:hm:2", "vget:1", "~" },
    { "col:2;mk:hm:2", "vhas:1", "false" },
    { "col:2;mk:hm:2", "vce:1", "~" },
    { "col:2;mk:hm:2", "vfl:1", "~" },
    { "col:2;mk:hm:2", "vhe:1", "~" },
    { "col:2;mk:hm:2", "vlo:1", "~" },
    { "col:2;mk:hm:2", "vget:2", "~" },
    { "col:2;mk:hm:2", "vhas:2", "false" },
    { "col:2;mk:hm:2", "vce:2", "~" },
    { "col:2;mk:hm:2", "vfl:2", "~" },
    { "col:2;mk:hm:2", "vhe:2", "~" },
    { "col:2;mk:hm:2", "vlo:2", "~" },
    { "col:2;mk:hm:2", "vget:3", "~" },
    { "col:2;mk:hm:2", "vhas:3", "false" },
    { "col:2;mk:hm:2", "vce:3", "~" },
    { "col:2;mk:hm:2", "vfl:3", "~" },
    { "col:2;mk:hm:2", "vhe:3", "~" },
    { "col:2;mk:hm:2", "vlo:3", "~" },
    { "col:2;mk:hm:2", "vget:5", "~" },
    { "col:2;mk:hm:2", "vhas:5", "false" },
    { "col:2;mk:hm:2", "vce:5", "~" },
    { "col:2;mk:hm:2", "vfl:5", "~" },
    { "col:2;mk:hm:2", "vhe:5", "~" },
    { "col:2;mk:hm:2", "vlo:5", "~" },
    { "col:2;mk:hm:2", "vget:9", "~" },
    { "col:2;mk:hm:2", "vhas:9", "false" },
    { "col:2;mk:hm:2", "vce:9", "~" },
    { "col:2;mk:hm:2", "vfl:9", "~" },
    { "col:2;mk:hm:2", "vhe:9", "~" },
    { "col:2;mk:hm:2", "vlo:9", "~" },
    { "col:2;mk:hm:2", "do:p:9", "!IllegalArgumentException" },
    { "col:2;mk:hm:2", "do:p:0", "~" },
    { "col:2;mk:hm:2", "do:p:2", "!IllegalArgumentException" },
    { "col:2;mk:hm:2", "do:rm:1", "~" },
    { "col:2;mk:hm:2", "do:cl", "done" },
    { "col:2;mk:hm:2", "do:pfe", "~" },
    { "col:2;mk:hm:2", "do:ple", "~" },
    { "col:2;mk:hm:2", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:2;mk:hm:2", "do:p:~", "!NullPointerException" },
    { "col:2;mk:hm:2", "do:rm:~", "!NullPointerException" },
    { "col:2;mk:hm:2", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:2;mk:tm:2", "str", "{2=102}" },
    { "col:2;mk:tm:2", "size", "1" },
    { "col:2;mk:tm:2", "empty", "false" },
    { "col:2;mk:tm:2", "hash", "100" },
    { "col:2;mk:tm:2", "fk", "2" },
    { "col:2;mk:tm:2", "lk", "2" },
    { "col:2;mk:tm:2", "fe", "2=102" },
    { "col:2;mk:tm:2", "le", "2=102" },
    { "col:2;mk:tm:2", "ks", "[2]" },
    { "col:2;mk:tm:2", "allv", "[102]" },
    { "col:2;mk:tm:2", "es", "[2=102]" },
    { "col:2;mk:tm:2", "esit", "2=102" },
    { "col:2;mk:tm:2", "dks", "[2]" },
    { "col:2;mk:tm:2", "eqself", "true" },
    { "col:2;mk:tm:2", "get:0", "~" },
    { "col:2;mk:tm:2", "has:0", "false" },
    { "col:2;mk:tm:2", "ce:0", "2=102" },
    { "col:2;mk:tm:2", "ck:0", "2" },
    { "col:2;mk:tm:2", "fl:0", "~" },
    { "col:2;mk:tm:2", "flk:0", "~" },
    { "col:2;mk:tm:2", "he:0", "2=102" },
    { "col:2;mk:tm:2", "hk:0", "2" },
    { "col:2;mk:tm:2", "lo:0", "~" },
    { "col:2;mk:tm:2", "lok:0", "~" },
    { "col:2;mk:tm:2", "get:1", "~" },
    { "col:2;mk:tm:2", "has:1", "false" },
    { "col:2;mk:tm:2", "ce:1", "2=102" },
    { "col:2;mk:tm:2", "ck:1", "2" },
    { "col:2;mk:tm:2", "fl:1", "~" },
    { "col:2;mk:tm:2", "flk:1", "~" },
    { "col:2;mk:tm:2", "he:1", "2=102" },
    { "col:2;mk:tm:2", "hk:1", "2" },
    { "col:2;mk:tm:2", "lo:1", "~" },
    { "col:2;mk:tm:2", "lok:1", "~" },
    { "col:2;mk:tm:2", "get:2", "102" },
    { "col:2;mk:tm:2", "has:2", "true" },
    { "col:2;mk:tm:2", "ce:2", "2=102" },
    { "col:2;mk:tm:2", "ck:2", "2" },
    { "col:2;mk:tm:2", "fl:2", "2=102" },
    { "col:2;mk:tm:2", "flk:2", "2" },
    { "col:2;mk:tm:2", "he:2", "~" },
    { "col:2;mk:tm:2", "hk:2", "~" },
    { "col:2;mk:tm:2", "lo:2", "~" },
    { "col:2;mk:tm:2", "lok:2", "~" },
    { "col:2;mk:tm:2", "get:3", "~" },
    { "col:2;mk:tm:2", "has:3", "false" },
    { "col:2;mk:tm:2", "ce:3", "~" },
    { "col:2;mk:tm:2", "ck:3", "~" },
    { "col:2;mk:tm:2", "fl:3", "2=102" },
    { "col:2;mk:tm:2", "flk:3", "2" },
    { "col:2;mk:tm:2", "he:3", "~" },
    { "col:2;mk:tm:2", "hk:3", "~" },
    { "col:2;mk:tm:2", "lo:3", "2=102" },
    { "col:2;mk:tm:2", "lok:3", "2" },
    { "col:2;mk:tm:2", "get:5", "~" },
    { "col:2;mk:tm:2", "has:5", "false" },
    { "col:2;mk:tm:2", "ce:5", "~" },
    { "col:2;mk:tm:2", "ck:5", "~" },
    { "col:2;mk:tm:2", "fl:5", "2=102" },
    { "col:2;mk:tm:2", "flk:5", "2" },
    { "col:2;mk:tm:2", "he:5", "~" },
    { "col:2;mk:tm:2", "hk:5", "~" },
    { "col:2;mk:tm:2", "lo:5", "2=102" },
    { "col:2;mk:tm:2", "lok:5", "2" },
    { "col:2;mk:tm:2", "get:9", "~" },
    { "col:2;mk:tm:2", "has:9", "false" },
    { "col:2;mk:tm:2", "ce:9", "~" },
    { "col:2;mk:tm:2", "ck:9", "~" },
    { "col:2;mk:tm:2", "fl:9", "2=102" },
    { "col:2;mk:tm:2", "flk:9", "2" },
    { "col:2;mk:tm:2", "he:9", "~" },
    { "col:2;mk:tm:2", "hk:9", "~" },
    { "col:2;mk:tm:2", "lo:9", "2=102" },
    { "col:2;mk:tm:2", "lok:9", "2" },
    { "col:2;mk:tm:2", "hasv:0", "false" },
    { "col:2;mk:tm:2", "hasv:1", "false" },
    { "col:2;mk:tm:2", "hasv:2", "false" },
    { "col:2;mk:tm:2", "hasv:3", "false" },
    { "col:2;mk:tm:2", "hasv:5", "false" },
    { "col:2;mk:tm:2", "hasv:9", "false" },
    { "col:2;mk:tm:2", "hasv:101", "false" },
    { "col:2;mk:tm:2", "hasv:~", "false" },
    { "col:2;mk:tm:2", "get:~", "!NullPointerException" },
    { "col:2;mk:tm:2", "has:~", "!NullPointerException" },
    { "col:2;mk:tm:2", "ce:~", "!NullPointerException" },
    { "col:2;mk:tm:2", "fl:~", "!NullPointerException" },
    { "col:2;mk:tm:2", "he:~", "!NullPointerException" },
    { "col:2;mk:tm:2", "lo:~", "!NullPointerException" },
    { "col:2;mk:tm:2", "vstr", "{2=102}" },
    { "col:2;mk:tm:2", "vsize", "1" },
    { "col:2;mk:tm:2", "vempty", "false" },
    { "col:2;mk:tm:2", "vhash", "100" },
    { "col:2;mk:tm:2", "vfk", "2" },
    { "col:2;mk:tm:2", "vlk", "2" },
    { "col:2;mk:tm:2", "vfe", "2=102" },
    { "col:2;mk:tm:2", "vle", "2=102" },
    { "col:2;mk:tm:2", "vks", "[2]" },
    { "col:2;mk:tm:2", "vallv", "[102]" },
    { "col:2;mk:tm:2", "ves", "[2=102]" },
    { "col:2;mk:tm:2", "vesit", "2=102" },
    { "col:2;mk:tm:2", "veqself", "true" },
    { "col:2;mk:tm:2", "vget:0", "~" },
    { "col:2;mk:tm:2", "vhas:0", "false" },
    { "col:2;mk:tm:2", "vce:0", "2=102" },
    { "col:2;mk:tm:2", "vfl:0", "~" },
    { "col:2;mk:tm:2", "vhe:0", "2=102" },
    { "col:2;mk:tm:2", "vlo:0", "~" },
    { "col:2;mk:tm:2", "vget:1", "~" },
    { "col:2;mk:tm:2", "vhas:1", "false" },
    { "col:2;mk:tm:2", "vce:1", "2=102" },
    { "col:2;mk:tm:2", "vfl:1", "~" },
    { "col:2;mk:tm:2", "vhe:1", "2=102" },
    { "col:2;mk:tm:2", "vlo:1", "~" },
    { "col:2;mk:tm:2", "vget:2", "102" },
    { "col:2;mk:tm:2", "vhas:2", "true" },
    { "col:2;mk:tm:2", "vce:2", "2=102" },
    { "col:2;mk:tm:2", "vfl:2", "2=102" },
    { "col:2;mk:tm:2", "vhe:2", "~" },
    { "col:2;mk:tm:2", "vlo:2", "~" },
    { "col:2;mk:tm:2", "vget:3", "~" },
    { "col:2;mk:tm:2", "vhas:3", "false" },
    { "col:2;mk:tm:2", "vce:3", "~" },
    { "col:2;mk:tm:2", "vfl:3", "2=102" },
    { "col:2;mk:tm:2", "vhe:3", "~" },
    { "col:2;mk:tm:2", "vlo:3", "2=102" },
    { "col:2;mk:tm:2", "vget:5", "~" },
    { "col:2;mk:tm:2", "vhas:5", "false" },
    { "col:2;mk:tm:2", "vce:5", "~" },
    { "col:2;mk:tm:2", "vfl:5", "2=102" },
    { "col:2;mk:tm:2", "vhe:5", "~" },
    { "col:2;mk:tm:2", "vlo:5", "2=102" },
    { "col:2;mk:tm:2", "vget:9", "~" },
    { "col:2;mk:tm:2", "vhas:9", "false" },
    { "col:2;mk:tm:2", "vce:9", "~" },
    { "col:2;mk:tm:2", "vfl:9", "2=102" },
    { "col:2;mk:tm:2", "vhe:9", "~" },
    { "col:2;mk:tm:2", "vlo:9", "2=102" },
    { "col:2;mk:tm:2", "do:p:9", "~" },
    { "col:2;mk:tm:2", "do:p:0", "!IllegalArgumentException" },
    { "col:2;mk:tm:2", "do:p:2", "102" },
    { "col:2;mk:tm:2", "do:rm:1", "~" },
    { "col:2;mk:tm:2", "do:cl", "done" },
    { "col:2;mk:tm:2", "do:pfe", "2=102" },
    { "col:2;mk:tm:2", "do:ple", "2=102" },
    { "col:2;mk:tm:2", "do:pal:2,3", "done" },
    { "col:2;mk:tm:2", "do:p:~", "!NullPointerException" },
    { "col:2;mk:tm:2", "do:rm:~", "!NullPointerException" },
    { "col:2;mk:tm:2", "do:pv:2=~", "102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "str", "{1=101, 2=102, 3=103}" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "size", "3" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "empty", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hash", "300" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "fk", "1" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lk", "3" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "fe", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "le", "3=103" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ks", "[1, 2, 3]" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "allv", "[101, 102, 103]" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "es", "[1=101, 2=102, 3=103]" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "esit", "1=101,2=102,3=103" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "dks", "[3, 2, 1]" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "eqself", "true" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "get:0", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "has:0", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ce:0", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ck:0", "1" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "fl:0", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "flk:0", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "he:0", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hk:0", "1" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lo:0", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lok:0", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "get:1", "101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "has:1", "true" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ce:1", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ck:1", "1" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "fl:1", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "flk:1", "1" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "he:1", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hk:1", "2" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lo:1", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lok:1", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "get:2", "102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "has:2", "true" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ce:2", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ck:2", "2" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "fl:2", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "flk:2", "2" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "he:2", "3=103" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hk:2", "3" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lo:2", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lok:2", "1" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "get:3", "103" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "has:3", "true" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ce:3", "3=103" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ck:3", "3" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "fl:3", "3=103" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "flk:3", "3" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "he:3", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hk:3", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lo:3", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lok:3", "2" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "get:5", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "has:5", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ce:5", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ck:5", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "fl:5", "3=103" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "flk:5", "3" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "he:5", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hk:5", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lo:5", "3=103" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lok:5", "3" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "get:9", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "has:9", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ce:9", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ck:9", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "fl:9", "3=103" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "flk:9", "3" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "he:9", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hk:9", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lo:9", "3=103" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lok:9", "3" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hasv:0", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hasv:1", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hasv:2", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hasv:3", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hasv:5", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hasv:9", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hasv:101", "true" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "hasv:~", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "get:~", "!NullPointerException" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ce:~", "!NullPointerException" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "fl:~", "!NullPointerException" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "he:~", "!NullPointerException" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "lo:~", "!NullPointerException" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vstr", "{1=101, 2=102}" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vsize", "2" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vempty", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhash", "200" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vfk", "1" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vlk", "2" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vfe", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vle", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vks", "[1, 2]" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vallv", "[101, 102]" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "ves", "[1=101, 2=102]" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vesit", "1=101,2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "veqself", "true" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vget:0", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhas:0", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vce:0", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vfl:0", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhe:0", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vlo:0", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vget:1", "101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhas:1", "true" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vce:1", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vfl:1", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhe:1", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vlo:1", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vget:2", "102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhas:2", "true" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vce:2", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vfl:2", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhe:2", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vlo:2", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vget:3", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhas:3", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vce:3", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vfl:3", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhe:3", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vlo:3", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vget:5", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhas:5", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vce:5", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vfl:5", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhe:5", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vlo:5", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vget:9", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhas:9", "false" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vce:9", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vfl:9", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vhe:9", "~" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "vlo:9", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "do:p:2", "102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "do:rm:1", "101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "do:cl", "done" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "do:pfe", "1=101" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "do:ple", "2=102" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:hm:2;mk:sm:1,3", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "str", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "size", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "empty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "fk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "fe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "le", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "allv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "es", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "esit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "dks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "eqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "get:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "has:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ce:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ck:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "fl:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "flk:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "he:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hk:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lo:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lok:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "get:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "has:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ce:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ck:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "fl:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "flk:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "he:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hk:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lo:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lok:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "get:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "has:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ce:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ck:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "fl:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "flk:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "he:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hk:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lo:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lok:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "get:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "has:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ce:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ck:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "fl:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "flk:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "he:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hk:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lo:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lok:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "get:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "has:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ce:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ck:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "fl:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "flk:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "he:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hk:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lo:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lok:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "get:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "has:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ce:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ck:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "fl:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "flk:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "he:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hk:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lo:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lok:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hasv:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hasv:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hasv:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hasv:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hasv:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hasv:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hasv:101", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "hasv:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "get:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "has:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "ce:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "fl:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "he:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:5", "lo:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "str", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "size", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "empty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "fk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "fe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "le", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "allv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "es", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "esit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "dks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "eqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "get:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "has:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ce:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ck:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "fl:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "flk:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "he:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hk:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lo:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lok:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "get:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "has:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ce:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ck:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "fl:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "flk:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "he:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hk:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lo:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lok:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "get:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "has:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ce:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ck:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "fl:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "flk:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "he:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hk:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lo:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lok:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "get:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "has:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ce:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ck:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "fl:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "flk:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "he:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hk:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lo:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lok:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "get:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "has:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ce:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ck:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "fl:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "flk:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "he:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hk:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lo:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lok:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "get:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "has:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ce:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ck:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "fl:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "flk:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "he:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hk:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lo:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lok:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hasv:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hasv:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hasv:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hasv:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hasv:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hasv:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hasv:101", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "hasv:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "get:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "has:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "ce:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "fl:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "he:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:1", "lo:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "size", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "empty", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hash", "516" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "fk", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lk", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "le", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "eqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "get:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "has:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "get:1", "101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "has:1", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "get:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "has:2", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "get:3", "103" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "has:3", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "get:5", "105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "has:5", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "he:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "get:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "has:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "he:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vstr", "{2=102, 3=103, 4=104}" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vsize", "3" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vempty", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhash", "308" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vfk", "2" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vlk", "4" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vfe", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vle", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vks", "[2, 3, 4]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vallv", "[102, 103, 104]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "ves", "[2=102, 3=103, 4=104]" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vesit", "2=102,3=103,4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "veqself", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vce:0", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhe:0", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vget:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vce:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vfl:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhe:2", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vlo:2", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vget:3", "103" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vce:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vfl:3", "3=103" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhe:3", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vfl:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vlo:5", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vfl:9", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "vlo:9", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "do:rm:1", "~" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "do:pfe", "2=102" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "do:ple", "4=104" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "do:pal:2,3", "done" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:sm:2,5;vo:p:4", "do:pv:2=~", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "size", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "empty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hash", "516" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "fk", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lk", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "fe", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "le", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ks", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "allv", "[101, 102, 103, 104, 105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "esit", "1=101,2=102,3=103,4=104,5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "dks", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "get:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ce:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ck:0", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "fl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "flk:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "he:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hk:0", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lok:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "get:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "has:1", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ce:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ck:1", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "fl:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "flk:1", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "he:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hk:1", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lok:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "get:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "has:2", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ce:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ck:2", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "fl:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "flk:2", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "he:2", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hk:2", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lo:2", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lok:2", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "get:3", "103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ce:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ck:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "fl:3", "3=103" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "flk:3", "3" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "he:3", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hk:3", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lo:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lok:3", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "get:5", "105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ce:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ck:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "fl:5", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "flk:5", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "he:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hk:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lo:5", "4=104" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lok:5", "4" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "get:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ck:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "fl:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "flk:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "he:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hk:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lo:9", "5=105" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lok:9", "5" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hasv:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hasv:1", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hasv:2", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hasv:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hasv:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hasv:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hasv:101", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "hasv:~", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "get:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ce:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "fl:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "he:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "lo:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vstr", "{1=101, 2=102}" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vsize", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhash", "200" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vfk", "1" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vlk", "2" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vfe", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vle", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vks", "[1, 2]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vallv", "[101, 102]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "ves", "[1=101, 2=102]" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vesit", "1=101,2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vget:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vce:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vfl:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhe:0", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vlo:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vget:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vce:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vfl:1", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhe:1", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vlo:1", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vget:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vce:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vfl:2", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhe:2", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vlo:2", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vget:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vce:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vfl:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhe:3", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vlo:3", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vget:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vce:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vfl:5", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhe:5", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vlo:5", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vget:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vce:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vfl:9", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vhe:9", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "vlo:9", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "do:p:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "do:p:0", "~" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "do:p:2", "102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "do:rm:1", "101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "do:pfe", "1=101" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "do:ple", "2=102" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "do:p:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hm:3;vo:pal:1,2", "do:pv:2=~", "102" },
    { "col:1,2,3;mk:dm;vo:p:0", "str", "{0=100, 1=101, 2=102, 3=103}" },
    { "col:1,2,3;mk:dm;vo:p:0", "size", "4" },
    { "col:1,2,3;mk:dm;vo:p:0", "empty", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "hash", "400" },
    { "col:1,2,3;mk:dm;vo:p:0", "fk", "0" },
    { "col:1,2,3;mk:dm;vo:p:0", "lk", "3" },
    { "col:1,2,3;mk:dm;vo:p:0", "fe", "0=100" },
    { "col:1,2,3;mk:dm;vo:p:0", "le", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "ks", "[0, 1, 2, 3]" },
    { "col:1,2,3;mk:dm;vo:p:0", "allv", "[100, 101, 102, 103]" },
    { "col:1,2,3;mk:dm;vo:p:0", "es", "[0=100, 1=101, 2=102, 3=103]" },
    { "col:1,2,3;mk:dm;vo:p:0", "esit", "0=100,1=101,2=102,3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "dks", "[3, 2, 1, 0]" },
    { "col:1,2,3;mk:dm;vo:p:0", "eqself", "true" },
    { "col:1,2,3;mk:dm;vo:p:0", "get:0", "100" },
    { "col:1,2,3;mk:dm;vo:p:0", "has:0", "true" },
    { "col:1,2,3;mk:dm;vo:p:0", "ce:0", "0=100" },
    { "col:1,2,3;mk:dm;vo:p:0", "ck:0", "0" },
    { "col:1,2,3;mk:dm;vo:p:0", "fl:0", "0=100" },
    { "col:1,2,3;mk:dm;vo:p:0", "flk:0", "0" },
    { "col:1,2,3;mk:dm;vo:p:0", "he:0", "1=101" },
    { "col:1,2,3;mk:dm;vo:p:0", "hk:0", "1" },
    { "col:1,2,3;mk:dm;vo:p:0", "lo:0", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "lok:0", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "get:1", "101" },
    { "col:1,2,3;mk:dm;vo:p:0", "has:1", "true" },
    { "col:1,2,3;mk:dm;vo:p:0", "ce:1", "1=101" },
    { "col:1,2,3;mk:dm;vo:p:0", "ck:1", "1" },
    { "col:1,2,3;mk:dm;vo:p:0", "fl:1", "1=101" },
    { "col:1,2,3;mk:dm;vo:p:0", "flk:1", "1" },
    { "col:1,2,3;mk:dm;vo:p:0", "he:1", "2=102" },
    { "col:1,2,3;mk:dm;vo:p:0", "hk:1", "2" },
    { "col:1,2,3;mk:dm;vo:p:0", "lo:1", "0=100" },
    { "col:1,2,3;mk:dm;vo:p:0", "lok:1", "0" },
    { "col:1,2,3;mk:dm;vo:p:0", "get:2", "102" },
    { "col:1,2,3;mk:dm;vo:p:0", "has:2", "true" },
    { "col:1,2,3;mk:dm;vo:p:0", "ce:2", "2=102" },
    { "col:1,2,3;mk:dm;vo:p:0", "ck:2", "2" },
    { "col:1,2,3;mk:dm;vo:p:0", "fl:2", "2=102" },
    { "col:1,2,3;mk:dm;vo:p:0", "flk:2", "2" },
    { "col:1,2,3;mk:dm;vo:p:0", "he:2", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "hk:2", "3" },
    { "col:1,2,3;mk:dm;vo:p:0", "lo:2", "1=101" },
    { "col:1,2,3;mk:dm;vo:p:0", "lok:2", "1" },
    { "col:1,2,3;mk:dm;vo:p:0", "get:3", "103" },
    { "col:1,2,3;mk:dm;vo:p:0", "has:3", "true" },
    { "col:1,2,3;mk:dm;vo:p:0", "ce:3", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "ck:3", "3" },
    { "col:1,2,3;mk:dm;vo:p:0", "fl:3", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "flk:3", "3" },
    { "col:1,2,3;mk:dm;vo:p:0", "he:3", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "hk:3", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "lo:3", "2=102" },
    { "col:1,2,3;mk:dm;vo:p:0", "lok:3", "2" },
    { "col:1,2,3;mk:dm;vo:p:0", "get:5", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "has:5", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "ce:5", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "ck:5", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "fl:5", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "flk:5", "3" },
    { "col:1,2,3;mk:dm;vo:p:0", "he:5", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "hk:5", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "lo:5", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "lok:5", "3" },
    { "col:1,2,3;mk:dm;vo:p:0", "get:9", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "has:9", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "ce:9", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "ck:9", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "fl:9", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "flk:9", "3" },
    { "col:1,2,3;mk:dm;vo:p:0", "he:9", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "hk:9", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "lo:9", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "lok:9", "3" },
    { "col:1,2,3;mk:dm;vo:p:0", "hasv:0", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "hasv:1", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "hasv:2", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "hasv:3", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "hasv:5", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "hasv:9", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "hasv:101", "true" },
    { "col:1,2,3;mk:dm;vo:p:0", "hasv:~", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "get:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:p:0", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:p:0", "ce:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:p:0", "fl:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:p:0", "he:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:p:0", "lo:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:p:0", "vstr", "{3=103, 2=102, 1=101, 0=100}" },
    { "col:1,2,3;mk:dm;vo:p:0", "vsize", "4" },
    { "col:1,2,3;mk:dm;vo:p:0", "vempty", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhash", "400" },
    { "col:1,2,3;mk:dm;vo:p:0", "vfk", "3" },
    { "col:1,2,3;mk:dm;vo:p:0", "vlk", "0" },
    { "col:1,2,3;mk:dm;vo:p:0", "vfe", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "vle", "0=100" },
    { "col:1,2,3;mk:dm;vo:p:0", "vks", "[3, 2, 1, 0]" },
    { "col:1,2,3;mk:dm;vo:p:0", "vallv", "[103, 102, 101, 100]" },
    { "col:1,2,3;mk:dm;vo:p:0", "ves", "[3=103, 2=102, 1=101, 0=100]" },
    { "col:1,2,3;mk:dm;vo:p:0", "vesit", "3=103,2=102,1=101,0=100" },
    { "col:1,2,3;mk:dm;vo:p:0", "veqself", "true" },
    { "col:1,2,3;mk:dm;vo:p:0", "vget:0", "100" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhas:0", "true" },
    { "col:1,2,3;mk:dm;vo:p:0", "vce:0", "0=100" },
    { "col:1,2,3;mk:dm;vo:p:0", "vfl:0", "0=100" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhe:0", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "vlo:0", "1=101" },
    { "col:1,2,3;mk:dm;vo:p:0", "vget:1", "101" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhas:1", "true" },
    { "col:1,2,3;mk:dm;vo:p:0", "vce:1", "1=101" },
    { "col:1,2,3;mk:dm;vo:p:0", "vfl:1", "1=101" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhe:1", "0=100" },
    { "col:1,2,3;mk:dm;vo:p:0", "vlo:1", "2=102" },
    { "col:1,2,3;mk:dm;vo:p:0", "vget:2", "102" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhas:2", "true" },
    { "col:1,2,3;mk:dm;vo:p:0", "vce:2", "2=102" },
    { "col:1,2,3;mk:dm;vo:p:0", "vfl:2", "2=102" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhe:2", "1=101" },
    { "col:1,2,3;mk:dm;vo:p:0", "vlo:2", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "vget:3", "103" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhas:3", "true" },
    { "col:1,2,3;mk:dm;vo:p:0", "vce:3", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "vfl:3", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhe:3", "2=102" },
    { "col:1,2,3;mk:dm;vo:p:0", "vlo:3", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "vget:5", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhas:5", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "vce:5", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "vfl:5", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhe:5", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "vlo:5", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "vget:9", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhas:9", "false" },
    { "col:1,2,3;mk:dm;vo:p:0", "vce:9", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "vfl:9", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "vhe:9", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "vlo:9", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "do:p:9", "~" },
    { "col:1,2,3;mk:dm;vo:p:0", "do:p:0", "100" },
    { "col:1,2,3;mk:dm;vo:p:0", "do:p:2", "102" },
    { "col:1,2,3;mk:dm;vo:p:0", "do:rm:1", "101" },
    { "col:1,2,3;mk:dm;vo:p:0", "do:cl", "done" },
    { "col:1,2,3;mk:dm;vo:p:0", "do:pfe", "3=103" },
    { "col:1,2,3;mk:dm;vo:p:0", "do:ple", "0=100" },
    { "col:1,2,3;mk:dm;vo:p:0", "do:pal:2,3", "done" },
    { "col:1,2,3;mk:dm;vo:p:0", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:p:0", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:p:0", "do:pv:2=~", "102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "str", "{2=102, 3=103}" },
    { "col:1,2,3;mk:dm;vo:rm:1", "size", "2" },
    { "col:1,2,3;mk:dm;vo:rm:1", "empty", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hash", "200" },
    { "col:1,2,3;mk:dm;vo:rm:1", "fk", "2" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lk", "3" },
    { "col:1,2,3;mk:dm;vo:rm:1", "fe", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "le", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ks", "[2, 3]" },
    { "col:1,2,3;mk:dm;vo:rm:1", "allv", "[102, 103]" },
    { "col:1,2,3;mk:dm;vo:rm:1", "es", "[2=102, 3=103]" },
    { "col:1,2,3;mk:dm;vo:rm:1", "esit", "2=102,3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "dks", "[3, 2]" },
    { "col:1,2,3;mk:dm;vo:rm:1", "eqself", "true" },
    { "col:1,2,3;mk:dm;vo:rm:1", "get:0", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "has:0", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ce:0", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ck:0", "2" },
    { "col:1,2,3;mk:dm;vo:rm:1", "fl:0", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "flk:0", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "he:0", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hk:0", "2" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lo:0", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lok:0", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "get:1", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "has:1", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ce:1", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ck:1", "2" },
    { "col:1,2,3;mk:dm;vo:rm:1", "fl:1", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "flk:1", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "he:1", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hk:1", "2" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lo:1", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lok:1", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "get:2", "102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "has:2", "true" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ce:2", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ck:2", "2" },
    { "col:1,2,3;mk:dm;vo:rm:1", "fl:2", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "flk:2", "2" },
    { "col:1,2,3;mk:dm;vo:rm:1", "he:2", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hk:2", "3" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lo:2", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lok:2", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "get:3", "103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "has:3", "true" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ce:3", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ck:3", "3" },
    { "col:1,2,3;mk:dm;vo:rm:1", "fl:3", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "flk:3", "3" },
    { "col:1,2,3;mk:dm;vo:rm:1", "he:3", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hk:3", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lo:3", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lok:3", "2" },
    { "col:1,2,3;mk:dm;vo:rm:1", "get:5", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "has:5", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ce:5", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ck:5", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "fl:5", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "flk:5", "3" },
    { "col:1,2,3;mk:dm;vo:rm:1", "he:5", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hk:5", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lo:5", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lok:5", "3" },
    { "col:1,2,3;mk:dm;vo:rm:1", "get:9", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "has:9", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ce:9", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ck:9", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "fl:9", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "flk:9", "3" },
    { "col:1,2,3;mk:dm;vo:rm:1", "he:9", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hk:9", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lo:9", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lok:9", "3" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hasv:0", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hasv:1", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hasv:2", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hasv:3", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hasv:5", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hasv:9", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hasv:101", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "hasv:~", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "get:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:rm:1", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ce:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:rm:1", "fl:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:rm:1", "he:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:rm:1", "lo:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vstr", "{3=103, 2=102}" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vsize", "2" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vempty", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhash", "200" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vfk", "3" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vlk", "2" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vfe", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vle", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vks", "[3, 2]" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vallv", "[103, 102]" },
    { "col:1,2,3;mk:dm;vo:rm:1", "ves", "[3=103, 2=102]" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vesit", "3=103,2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "veqself", "true" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vget:0", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhas:0", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vce:0", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vfl:0", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhe:0", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vlo:0", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vget:1", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhas:1", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vce:1", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vfl:1", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhe:1", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vlo:1", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vget:2", "102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhas:2", "true" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vce:2", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vfl:2", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhe:2", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vlo:2", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vget:3", "103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhas:3", "true" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vce:3", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vfl:3", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhe:3", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vlo:3", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vget:5", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhas:5", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vce:5", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vfl:5", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhe:5", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vlo:5", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vget:9", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhas:9", "false" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vce:9", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vfl:9", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vhe:9", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "vlo:9", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "do:p:9", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "do:p:0", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "do:p:2", "102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "do:rm:1", "~" },
    { "col:1,2,3;mk:dm;vo:rm:1", "do:cl", "done" },
    { "col:1,2,3;mk:dm;vo:rm:1", "do:pfe", "3=103" },
    { "col:1,2,3;mk:dm;vo:rm:1", "do:ple", "2=102" },
    { "col:1,2,3;mk:dm;vo:rm:1", "do:pal:2,3", "done" },
    { "col:1,2,3;mk:dm;vo:rm:1", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:rm:1", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:dm;vo:rm:1", "do:pv:2=~", "102" },
    { "col:7;mk:hm:3", "str", "{7=107}" },
    { "col:7;mk:hm:3", "size", "1" },
    { "col:7;mk:hm:3", "empty", "false" },
    { "col:7;mk:hm:3", "hash", "108" },
    { "col:7;mk:hm:3", "fk", "7" },
    { "col:7;mk:hm:3", "lk", "7" },
    { "col:7;mk:hm:3", "fe", "7=107" },
    { "col:7;mk:hm:3", "le", "7=107" },
    { "col:7;mk:hm:3", "ks", "[7]" },
    { "col:7;mk:hm:3", "allv", "[107]" },
    { "col:7;mk:hm:3", "es", "[7=107]" },
    { "col:7;mk:hm:3", "esit", "7=107" },
    { "col:7;mk:hm:3", "dks", "[7]" },
    { "col:7;mk:hm:3", "eqself", "true" },
    { "col:7;mk:hm:3", "get:0", "~" },
    { "col:7;mk:hm:3", "has:0", "false" },
    { "col:7;mk:hm:3", "ce:0", "7=107" },
    { "col:7;mk:hm:3", "ck:0", "7" },
    { "col:7;mk:hm:3", "fl:0", "~" },
    { "col:7;mk:hm:3", "flk:0", "~" },
    { "col:7;mk:hm:3", "he:0", "7=107" },
    { "col:7;mk:hm:3", "hk:0", "7" },
    { "col:7;mk:hm:3", "lo:0", "~" },
    { "col:7;mk:hm:3", "lok:0", "~" },
    { "col:7;mk:hm:3", "get:1", "~" },
    { "col:7;mk:hm:3", "has:1", "false" },
    { "col:7;mk:hm:3", "ce:1", "7=107" },
    { "col:7;mk:hm:3", "ck:1", "7" },
    { "col:7;mk:hm:3", "fl:1", "~" },
    { "col:7;mk:hm:3", "flk:1", "~" },
    { "col:7;mk:hm:3", "he:1", "7=107" },
    { "col:7;mk:hm:3", "hk:1", "7" },
    { "col:7;mk:hm:3", "lo:1", "~" },
    { "col:7;mk:hm:3", "lok:1", "~" },
    { "col:7;mk:hm:3", "get:2", "~" },
    { "col:7;mk:hm:3", "has:2", "false" },
    { "col:7;mk:hm:3", "ce:2", "7=107" },
    { "col:7;mk:hm:3", "ck:2", "7" },
    { "col:7;mk:hm:3", "fl:2", "~" },
    { "col:7;mk:hm:3", "flk:2", "~" },
    { "col:7;mk:hm:3", "he:2", "7=107" },
    { "col:7;mk:hm:3", "hk:2", "7" },
    { "col:7;mk:hm:3", "lo:2", "~" },
    { "col:7;mk:hm:3", "lok:2", "~" },
    { "col:7;mk:hm:3", "get:3", "~" },
    { "col:7;mk:hm:3", "has:3", "false" },
    { "col:7;mk:hm:3", "ce:3", "7=107" },
    { "col:7;mk:hm:3", "ck:3", "7" },
    { "col:7;mk:hm:3", "fl:3", "~" },
    { "col:7;mk:hm:3", "flk:3", "~" },
    { "col:7;mk:hm:3", "he:3", "7=107" },
    { "col:7;mk:hm:3", "hk:3", "7" },
    { "col:7;mk:hm:3", "lo:3", "~" },
    { "col:7;mk:hm:3", "lok:3", "~" },
    { "col:7;mk:hm:3", "get:5", "~" },
    { "col:7;mk:hm:3", "has:5", "false" },
    { "col:7;mk:hm:3", "ce:5", "7=107" },
    { "col:7;mk:hm:3", "ck:5", "7" },
    { "col:7;mk:hm:3", "fl:5", "~" },
    { "col:7;mk:hm:3", "flk:5", "~" },
    { "col:7;mk:hm:3", "he:5", "7=107" },
    { "col:7;mk:hm:3", "hk:5", "7" },
    { "col:7;mk:hm:3", "lo:5", "~" },
    { "col:7;mk:hm:3", "lok:5", "~" },
    { "col:7;mk:hm:3", "get:9", "~" },
    { "col:7;mk:hm:3", "has:9", "false" },
    { "col:7;mk:hm:3", "ce:9", "~" },
    { "col:7;mk:hm:3", "ck:9", "~" },
    { "col:7;mk:hm:3", "fl:9", "7=107" },
    { "col:7;mk:hm:3", "flk:9", "7" },
    { "col:7;mk:hm:3", "he:9", "~" },
    { "col:7;mk:hm:3", "hk:9", "~" },
    { "col:7;mk:hm:3", "lo:9", "7=107" },
    { "col:7;mk:hm:3", "lok:9", "7" },
    { "col:7;mk:hm:3", "hasv:0", "false" },
    { "col:7;mk:hm:3", "hasv:1", "false" },
    { "col:7;mk:hm:3", "hasv:2", "false" },
    { "col:7;mk:hm:3", "hasv:3", "false" },
    { "col:7;mk:hm:3", "hasv:5", "false" },
    { "col:7;mk:hm:3", "hasv:9", "false" },
    { "col:7;mk:hm:3", "hasv:101", "false" },
    { "col:7;mk:hm:3", "hasv:~", "false" },
    { "col:7;mk:hm:3", "get:~", "!NullPointerException" },
    { "col:7;mk:hm:3", "has:~", "!NullPointerException" },
    { "col:7;mk:hm:3", "ce:~", "!NullPointerException" },
    { "col:7;mk:hm:3", "fl:~", "!NullPointerException" },
    { "col:7;mk:hm:3", "he:~", "!NullPointerException" },
    { "col:7;mk:hm:3", "lo:~", "!NullPointerException" },
    { "col:7;mk:hm:3", "vstr", "{}" },
    { "col:7;mk:hm:3", "vsize", "0" },
    { "col:7;mk:hm:3", "vempty", "true" },
    { "col:7;mk:hm:3", "vhash", "0" },
    { "col:7;mk:hm:3", "vfk", "!NoSuchElementException" },
    { "col:7;mk:hm:3", "vlk", "!NoSuchElementException" },
    { "col:7;mk:hm:3", "vfe", "~" },
    { "col:7;mk:hm:3", "vle", "~" },
    { "col:7;mk:hm:3", "vks", "[]" },
    { "col:7;mk:hm:3", "vallv", "[]" },
    { "col:7;mk:hm:3", "ves", "[]" },
    { "col:7;mk:hm:3", "vesit", "" },
    { "col:7;mk:hm:3", "veqself", "true" },
    { "col:7;mk:hm:3", "vget:0", "~" },
    { "col:7;mk:hm:3", "vhas:0", "false" },
    { "col:7;mk:hm:3", "vce:0", "~" },
    { "col:7;mk:hm:3", "vfl:0", "~" },
    { "col:7;mk:hm:3", "vhe:0", "~" },
    { "col:7;mk:hm:3", "vlo:0", "~" },
    { "col:7;mk:hm:3", "vget:1", "~" },
    { "col:7;mk:hm:3", "vhas:1", "false" },
    { "col:7;mk:hm:3", "vce:1", "~" },
    { "col:7;mk:hm:3", "vfl:1", "~" },
    { "col:7;mk:hm:3", "vhe:1", "~" },
    { "col:7;mk:hm:3", "vlo:1", "~" },
    { "col:7;mk:hm:3", "vget:2", "~" },
    { "col:7;mk:hm:3", "vhas:2", "false" },
    { "col:7;mk:hm:3", "vce:2", "~" },
    { "col:7;mk:hm:3", "vfl:2", "~" },
    { "col:7;mk:hm:3", "vhe:2", "~" },
    { "col:7;mk:hm:3", "vlo:2", "~" },
    { "col:7;mk:hm:3", "vget:3", "~" },
    { "col:7;mk:hm:3", "vhas:3", "false" },
    { "col:7;mk:hm:3", "vce:3", "~" },
    { "col:7;mk:hm:3", "vfl:3", "~" },
    { "col:7;mk:hm:3", "vhe:3", "~" },
    { "col:7;mk:hm:3", "vlo:3", "~" },
    { "col:7;mk:hm:3", "vget:5", "~" },
    { "col:7;mk:hm:3", "vhas:5", "false" },
    { "col:7;mk:hm:3", "vce:5", "~" },
    { "col:7;mk:hm:3", "vfl:5", "~" },
    { "col:7;mk:hm:3", "vhe:5", "~" },
    { "col:7;mk:hm:3", "vlo:5", "~" },
    { "col:7;mk:hm:3", "vget:9", "~" },
    { "col:7;mk:hm:3", "vhas:9", "false" },
    { "col:7;mk:hm:3", "vce:9", "~" },
    { "col:7;mk:hm:3", "vfl:9", "~" },
    { "col:7;mk:hm:3", "vhe:9", "~" },
    { "col:7;mk:hm:3", "vlo:9", "~" },
    { "col:7;mk:hm:3", "do:p:9", "!IllegalArgumentException" },
    { "col:7;mk:hm:3", "do:p:0", "~" },
    { "col:7;mk:hm:3", "do:p:2", "~" },
    { "col:7;mk:hm:3", "do:rm:1", "~" },
    { "col:7;mk:hm:3", "do:cl", "done" },
    { "col:7;mk:hm:3", "do:pfe", "~" },
    { "col:7;mk:hm:3", "do:ple", "~" },
    { "col:7;mk:hm:3", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:7;mk:hm:3", "do:p:~", "!NullPointerException" },
    { "col:7;mk:hm:3", "do:rm:~", "!NullPointerException" },
    { "col:7;mk:hm:3", "do:pv:2=~", "~" },
    { "col:7;mk:tm:9", "str", "{7=107}" },
    { "col:7;mk:tm:9", "size", "1" },
    { "col:7;mk:tm:9", "empty", "false" },
    { "col:7;mk:tm:9", "hash", "108" },
    { "col:7;mk:tm:9", "fk", "7" },
    { "col:7;mk:tm:9", "lk", "7" },
    { "col:7;mk:tm:9", "fe", "7=107" },
    { "col:7;mk:tm:9", "le", "7=107" },
    { "col:7;mk:tm:9", "ks", "[7]" },
    { "col:7;mk:tm:9", "allv", "[107]" },
    { "col:7;mk:tm:9", "es", "[7=107]" },
    { "col:7;mk:tm:9", "esit", "7=107" },
    { "col:7;mk:tm:9", "dks", "[7]" },
    { "col:7;mk:tm:9", "eqself", "true" },
    { "col:7;mk:tm:9", "get:0", "~" },
    { "col:7;mk:tm:9", "has:0", "false" },
    { "col:7;mk:tm:9", "ce:0", "7=107" },
    { "col:7;mk:tm:9", "ck:0", "7" },
    { "col:7;mk:tm:9", "fl:0", "~" },
    { "col:7;mk:tm:9", "flk:0", "~" },
    { "col:7;mk:tm:9", "he:0", "7=107" },
    { "col:7;mk:tm:9", "hk:0", "7" },
    { "col:7;mk:tm:9", "lo:0", "~" },
    { "col:7;mk:tm:9", "lok:0", "~" },
    { "col:7;mk:tm:9", "get:1", "~" },
    { "col:7;mk:tm:9", "has:1", "false" },
    { "col:7;mk:tm:9", "ce:1", "7=107" },
    { "col:7;mk:tm:9", "ck:1", "7" },
    { "col:7;mk:tm:9", "fl:1", "~" },
    { "col:7;mk:tm:9", "flk:1", "~" },
    { "col:7;mk:tm:9", "he:1", "7=107" },
    { "col:7;mk:tm:9", "hk:1", "7" },
    { "col:7;mk:tm:9", "lo:1", "~" },
    { "col:7;mk:tm:9", "lok:1", "~" },
    { "col:7;mk:tm:9", "get:2", "~" },
    { "col:7;mk:tm:9", "has:2", "false" },
    { "col:7;mk:tm:9", "ce:2", "7=107" },
    { "col:7;mk:tm:9", "ck:2", "7" },
    { "col:7;mk:tm:9", "fl:2", "~" },
    { "col:7;mk:tm:9", "flk:2", "~" },
    { "col:7;mk:tm:9", "he:2", "7=107" },
    { "col:7;mk:tm:9", "hk:2", "7" },
    { "col:7;mk:tm:9", "lo:2", "~" },
    { "col:7;mk:tm:9", "lok:2", "~" },
    { "col:7;mk:tm:9", "get:3", "~" },
    { "col:7;mk:tm:9", "has:3", "false" },
    { "col:7;mk:tm:9", "ce:3", "7=107" },
    { "col:7;mk:tm:9", "ck:3", "7" },
    { "col:7;mk:tm:9", "fl:3", "~" },
    { "col:7;mk:tm:9", "flk:3", "~" },
    { "col:7;mk:tm:9", "he:3", "7=107" },
    { "col:7;mk:tm:9", "hk:3", "7" },
    { "col:7;mk:tm:9", "lo:3", "~" },
    { "col:7;mk:tm:9", "lok:3", "~" },
    { "col:7;mk:tm:9", "get:5", "~" },
    { "col:7;mk:tm:9", "has:5", "false" },
    { "col:7;mk:tm:9", "ce:5", "7=107" },
    { "col:7;mk:tm:9", "ck:5", "7" },
    { "col:7;mk:tm:9", "fl:5", "~" },
    { "col:7;mk:tm:9", "flk:5", "~" },
    { "col:7;mk:tm:9", "he:5", "7=107" },
    { "col:7;mk:tm:9", "hk:5", "7" },
    { "col:7;mk:tm:9", "lo:5", "~" },
    { "col:7;mk:tm:9", "lok:5", "~" },
    { "col:7;mk:tm:9", "get:9", "~" },
    { "col:7;mk:tm:9", "has:9", "false" },
    { "col:7;mk:tm:9", "ce:9", "~" },
    { "col:7;mk:tm:9", "ck:9", "~" },
    { "col:7;mk:tm:9", "fl:9", "7=107" },
    { "col:7;mk:tm:9", "flk:9", "7" },
    { "col:7;mk:tm:9", "he:9", "~" },
    { "col:7;mk:tm:9", "hk:9", "~" },
    { "col:7;mk:tm:9", "lo:9", "7=107" },
    { "col:7;mk:tm:9", "lok:9", "7" },
    { "col:7;mk:tm:9", "hasv:0", "false" },
    { "col:7;mk:tm:9", "hasv:1", "false" },
    { "col:7;mk:tm:9", "hasv:2", "false" },
    { "col:7;mk:tm:9", "hasv:3", "false" },
    { "col:7;mk:tm:9", "hasv:5", "false" },
    { "col:7;mk:tm:9", "hasv:9", "false" },
    { "col:7;mk:tm:9", "hasv:101", "false" },
    { "col:7;mk:tm:9", "hasv:~", "false" },
    { "col:7;mk:tm:9", "get:~", "!NullPointerException" },
    { "col:7;mk:tm:9", "has:~", "!NullPointerException" },
    { "col:7;mk:tm:9", "ce:~", "!NullPointerException" },
    { "col:7;mk:tm:9", "fl:~", "!NullPointerException" },
    { "col:7;mk:tm:9", "he:~", "!NullPointerException" },
    { "col:7;mk:tm:9", "lo:~", "!NullPointerException" },
    { "col:7;mk:tm:9", "vstr", "{}" },
    { "col:7;mk:tm:9", "vsize", "0" },
    { "col:7;mk:tm:9", "vempty", "true" },
    { "col:7;mk:tm:9", "vhash", "0" },
    { "col:7;mk:tm:9", "vfk", "!NoSuchElementException" },
    { "col:7;mk:tm:9", "vlk", "!NoSuchElementException" },
    { "col:7;mk:tm:9", "vfe", "~" },
    { "col:7;mk:tm:9", "vle", "~" },
    { "col:7;mk:tm:9", "vks", "[]" },
    { "col:7;mk:tm:9", "vallv", "[]" },
    { "col:7;mk:tm:9", "ves", "[]" },
    { "col:7;mk:tm:9", "vesit", "" },
    { "col:7;mk:tm:9", "veqself", "true" },
    { "col:7;mk:tm:9", "vget:0", "~" },
    { "col:7;mk:tm:9", "vhas:0", "false" },
    { "col:7;mk:tm:9", "vce:0", "~" },
    { "col:7;mk:tm:9", "vfl:0", "~" },
    { "col:7;mk:tm:9", "vhe:0", "~" },
    { "col:7;mk:tm:9", "vlo:0", "~" },
    { "col:7;mk:tm:9", "vget:1", "~" },
    { "col:7;mk:tm:9", "vhas:1", "false" },
    { "col:7;mk:tm:9", "vce:1", "~" },
    { "col:7;mk:tm:9", "vfl:1", "~" },
    { "col:7;mk:tm:9", "vhe:1", "~" },
    { "col:7;mk:tm:9", "vlo:1", "~" },
    { "col:7;mk:tm:9", "vget:2", "~" },
    { "col:7;mk:tm:9", "vhas:2", "false" },
    { "col:7;mk:tm:9", "vce:2", "~" },
    { "col:7;mk:tm:9", "vfl:2", "~" },
    { "col:7;mk:tm:9", "vhe:2", "~" },
    { "col:7;mk:tm:9", "vlo:2", "~" },
    { "col:7;mk:tm:9", "vget:3", "~" },
    { "col:7;mk:tm:9", "vhas:3", "false" },
    { "col:7;mk:tm:9", "vce:3", "~" },
    { "col:7;mk:tm:9", "vfl:3", "~" },
    { "col:7;mk:tm:9", "vhe:3", "~" },
    { "col:7;mk:tm:9", "vlo:3", "~" },
    { "col:7;mk:tm:9", "vget:5", "~" },
    { "col:7;mk:tm:9", "vhas:5", "false" },
    { "col:7;mk:tm:9", "vce:5", "~" },
    { "col:7;mk:tm:9", "vfl:5", "~" },
    { "col:7;mk:tm:9", "vhe:5", "~" },
    { "col:7;mk:tm:9", "vlo:5", "~" },
    { "col:7;mk:tm:9", "vget:9", "~" },
    { "col:7;mk:tm:9", "vhas:9", "false" },
    { "col:7;mk:tm:9", "vce:9", "~" },
    { "col:7;mk:tm:9", "vfl:9", "~" },
    { "col:7;mk:tm:9", "vhe:9", "~" },
    { "col:7;mk:tm:9", "vlo:9", "~" },
    { "col:7;mk:tm:9", "do:p:9", "~" },
    { "col:7;mk:tm:9", "do:p:0", "!IllegalArgumentException" },
    { "col:7;mk:tm:9", "do:p:2", "!IllegalArgumentException" },
    { "col:7;mk:tm:9", "do:rm:1", "~" },
    { "col:7;mk:tm:9", "do:cl", "done" },
    { "col:7;mk:tm:9", "do:pfe", "~" },
    { "col:7;mk:tm:9", "do:ple", "~" },
    { "col:7;mk:tm:9", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:7;mk:tm:9", "do:p:~", "!NullPointerException" },
    { "col:7;mk:tm:9", "do:rm:~", "!NullPointerException" },
    { "col:7;mk:tm:9", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:1,2,3;mk:tm:3,false", "str", "{1=101, 2=102, 3=103}" },
    { "col:1,2,3;mk:tm:3,false", "size", "3" },
    { "col:1,2,3;mk:tm:3,false", "empty", "false" },
    { "col:1,2,3;mk:tm:3,false", "hash", "300" },
    { "col:1,2,3;mk:tm:3,false", "fk", "1" },
    { "col:1,2,3;mk:tm:3,false", "lk", "3" },
    { "col:1,2,3;mk:tm:3,false", "fe", "1=101" },
    { "col:1,2,3;mk:tm:3,false", "le", "3=103" },
    { "col:1,2,3;mk:tm:3,false", "ks", "[1, 2, 3]" },
    { "col:1,2,3;mk:tm:3,false", "allv", "[101, 102, 103]" },
    { "col:1,2,3;mk:tm:3,false", "es", "[1=101, 2=102, 3=103]" },
    { "col:1,2,3;mk:tm:3,false", "esit", "1=101,2=102,3=103" },
    { "col:1,2,3;mk:tm:3,false", "dks", "[3, 2, 1]" },
    { "col:1,2,3;mk:tm:3,false", "eqself", "true" },
    { "col:1,2,3;mk:tm:3,false", "get:0", "~" },
    { "col:1,2,3;mk:tm:3,false", "has:0", "false" },
    { "col:1,2,3;mk:tm:3,false", "ce:0", "1=101" },
    { "col:1,2,3;mk:tm:3,false", "ck:0", "1" },
    { "col:1,2,3;mk:tm:3,false", "fl:0", "~" },
    { "col:1,2,3;mk:tm:3,false", "flk:0", "~" },
    { "col:1,2,3;mk:tm:3,false", "he:0", "1=101" },
    { "col:1,2,3;mk:tm:3,false", "hk:0", "1" },
    { "col:1,2,3;mk:tm:3,false", "lo:0", "~" },
    { "col:1,2,3;mk:tm:3,false", "lok:0", "~" },
    { "col:1,2,3;mk:tm:3,false", "get:1", "101" },
    { "col:1,2,3;mk:tm:3,false", "has:1", "true" },
    { "col:1,2,3;mk:tm:3,false", "ce:1", "1=101" },
    { "col:1,2,3;mk:tm:3,false", "ck:1", "1" },
    { "col:1,2,3;mk:tm:3,false", "fl:1", "1=101" },
    { "col:1,2,3;mk:tm:3,false", "flk:1", "1" },
    { "col:1,2,3;mk:tm:3,false", "he:1", "2=102" },
    { "col:1,2,3;mk:tm:3,false", "hk:1", "2" },
    { "col:1,2,3;mk:tm:3,false", "lo:1", "~" },
    { "col:1,2,3;mk:tm:3,false", "lok:1", "~" },
    { "col:1,2,3;mk:tm:3,false", "get:2", "102" },
    { "col:1,2,3;mk:tm:3,false", "has:2", "true" },
    { "col:1,2,3;mk:tm:3,false", "ce:2", "2=102" },
    { "col:1,2,3;mk:tm:3,false", "ck:2", "2" },
    { "col:1,2,3;mk:tm:3,false", "fl:2", "2=102" },
    { "col:1,2,3;mk:tm:3,false", "flk:2", "2" },
    { "col:1,2,3;mk:tm:3,false", "he:2", "3=103" },
    { "col:1,2,3;mk:tm:3,false", "hk:2", "3" },
    { "col:1,2,3;mk:tm:3,false", "lo:2", "1=101" },
    { "col:1,2,3;mk:tm:3,false", "lok:2", "1" },
    { "col:1,2,3;mk:tm:3,false", "get:3", "103" },
    { "col:1,2,3;mk:tm:3,false", "has:3", "true" },
    { "col:1,2,3;mk:tm:3,false", "ce:3", "3=103" },
    { "col:1,2,3;mk:tm:3,false", "ck:3", "3" },
    { "col:1,2,3;mk:tm:3,false", "fl:3", "3=103" },
    { "col:1,2,3;mk:tm:3,false", "flk:3", "3" },
    { "col:1,2,3;mk:tm:3,false", "he:3", "~" },
    { "col:1,2,3;mk:tm:3,false", "hk:3", "~" },
    { "col:1,2,3;mk:tm:3,false", "lo:3", "2=102" },
    { "col:1,2,3;mk:tm:3,false", "lok:3", "2" },
    { "col:1,2,3;mk:tm:3,false", "get:5", "~" },
    { "col:1,2,3;mk:tm:3,false", "has:5", "false" },
    { "col:1,2,3;mk:tm:3,false", "ce:5", "~" },
    { "col:1,2,3;mk:tm:3,false", "ck:5", "~" },
    { "col:1,2,3;mk:tm:3,false", "fl:5", "3=103" },
    { "col:1,2,3;mk:tm:3,false", "flk:5", "3" },
    { "col:1,2,3;mk:tm:3,false", "he:5", "~" },
    { "col:1,2,3;mk:tm:3,false", "hk:5", "~" },
    { "col:1,2,3;mk:tm:3,false", "lo:5", "3=103" },
    { "col:1,2,3;mk:tm:3,false", "lok:5", "3" },
    { "col:1,2,3;mk:tm:3,false", "get:9", "~" },
    { "col:1,2,3;mk:tm:3,false", "has:9", "false" },
    { "col:1,2,3;mk:tm:3,false", "ce:9", "~" },
    { "col:1,2,3;mk:tm:3,false", "ck:9", "~" },
    { "col:1,2,3;mk:tm:3,false", "fl:9", "3=103" },
    { "col:1,2,3;mk:tm:3,false", "flk:9", "3" },
    { "col:1,2,3;mk:tm:3,false", "he:9", "~" },
    { "col:1,2,3;mk:tm:3,false", "hk:9", "~" },
    { "col:1,2,3;mk:tm:3,false", "lo:9", "3=103" },
    { "col:1,2,3;mk:tm:3,false", "lok:9", "3" },
    { "col:1,2,3;mk:tm:3,false", "hasv:0", "false" },
    { "col:1,2,3;mk:tm:3,false", "hasv:1", "false" },
    { "col:1,2,3;mk:tm:3,false", "hasv:2", "false" },
    { "col:1,2,3;mk:tm:3,false", "hasv:3", "false" },
    { "col:1,2,3;mk:tm:3,false", "hasv:5", "false" },
    { "col:1,2,3;mk:tm:3,false", "hasv:9", "false" },
    { "col:1,2,3;mk:tm:3,false", "hasv:101", "true" },
    { "col:1,2,3;mk:tm:3,false", "hasv:~", "false" },
    { "col:1,2,3;mk:tm:3,false", "get:~", "!NullPointerException" },
    { "col:1,2,3;mk:tm:3,false", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:tm:3,false", "ce:~", "!NullPointerException" },
    { "col:1,2,3;mk:tm:3,false", "fl:~", "!NullPointerException" },
    { "col:1,2,3;mk:tm:3,false", "he:~", "!NullPointerException" },
    { "col:1,2,3;mk:tm:3,false", "lo:~", "!NullPointerException" },
    { "col:1,2,3;mk:tm:3,false", "vstr", "{}" },
    { "col:1,2,3;mk:tm:3,false", "vsize", "0" },
    { "col:1,2,3;mk:tm:3,false", "vempty", "true" },
    { "col:1,2,3;mk:tm:3,false", "vhash", "0" },
    { "col:1,2,3;mk:tm:3,false", "vfk", "!NoSuchElementException" },
    { "col:1,2,3;mk:tm:3,false", "vlk", "!NoSuchElementException" },
    { "col:1,2,3;mk:tm:3,false", "vfe", "~" },
    { "col:1,2,3;mk:tm:3,false", "vle", "~" },
    { "col:1,2,3;mk:tm:3,false", "vks", "[]" },
    { "col:1,2,3;mk:tm:3,false", "vallv", "[]" },
    { "col:1,2,3;mk:tm:3,false", "ves", "[]" },
    { "col:1,2,3;mk:tm:3,false", "vesit", "" },
    { "col:1,2,3;mk:tm:3,false", "veqself", "true" },
    { "col:1,2,3;mk:tm:3,false", "vget:0", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhas:0", "false" },
    { "col:1,2,3;mk:tm:3,false", "vce:0", "~" },
    { "col:1,2,3;mk:tm:3,false", "vfl:0", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhe:0", "~" },
    { "col:1,2,3;mk:tm:3,false", "vlo:0", "~" },
    { "col:1,2,3;mk:tm:3,false", "vget:1", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhas:1", "false" },
    { "col:1,2,3;mk:tm:3,false", "vce:1", "~" },
    { "col:1,2,3;mk:tm:3,false", "vfl:1", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhe:1", "~" },
    { "col:1,2,3;mk:tm:3,false", "vlo:1", "~" },
    { "col:1,2,3;mk:tm:3,false", "vget:2", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhas:2", "false" },
    { "col:1,2,3;mk:tm:3,false", "vce:2", "~" },
    { "col:1,2,3;mk:tm:3,false", "vfl:2", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhe:2", "~" },
    { "col:1,2,3;mk:tm:3,false", "vlo:2", "~" },
    { "col:1,2,3;mk:tm:3,false", "vget:3", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhas:3", "false" },
    { "col:1,2,3;mk:tm:3,false", "vce:3", "~" },
    { "col:1,2,3;mk:tm:3,false", "vfl:3", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhe:3", "~" },
    { "col:1,2,3;mk:tm:3,false", "vlo:3", "~" },
    { "col:1,2,3;mk:tm:3,false", "vget:5", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhas:5", "false" },
    { "col:1,2,3;mk:tm:3,false", "vce:5", "~" },
    { "col:1,2,3;mk:tm:3,false", "vfl:5", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhe:5", "~" },
    { "col:1,2,3;mk:tm:3,false", "vlo:5", "~" },
    { "col:1,2,3;mk:tm:3,false", "vget:9", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhas:9", "false" },
    { "col:1,2,3;mk:tm:3,false", "vce:9", "~" },
    { "col:1,2,3;mk:tm:3,false", "vfl:9", "~" },
    { "col:1,2,3;mk:tm:3,false", "vhe:9", "~" },
    { "col:1,2,3;mk:tm:3,false", "vlo:9", "~" },
    { "col:1,2,3;mk:tm:3,false", "do:p:9", "~" },
    { "col:1,2,3;mk:tm:3,false", "do:p:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:tm:3,false", "do:p:2", "!IllegalArgumentException" },
    { "col:1,2,3;mk:tm:3,false", "do:rm:1", "~" },
    { "col:1,2,3;mk:tm:3,false", "do:cl", "done" },
    { "col:1,2,3;mk:tm:3,false", "do:pfe", "~" },
    { "col:1,2,3;mk:tm:3,false", "do:ple", "~" },
    { "col:1,2,3;mk:tm:3,false", "do:pal:2,3", "!IllegalArgumentException" },
    { "col:1,2,3;mk:tm:3,false", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;mk:tm:3,false", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:tm:3,false", "do:pv:2=~", "!IllegalArgumentException" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "str", "{1=101, 2=102, 3=103}" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "size", "3" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "empty", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hash", "300" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "fk", "1" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lk", "3" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "fe", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "le", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ks", "[1, 2, 3]" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "allv", "[101, 102, 103]" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "es", "[1=101, 2=102, 3=103]" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "esit", "1=101,2=102,3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "dks", "[3, 2, 1]" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "eqself", "true" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "get:0", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "has:0", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ce:0", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ck:0", "1" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "fl:0", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "flk:0", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "he:0", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hk:0", "1" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lo:0", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lok:0", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "get:1", "101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "has:1", "true" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ce:1", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ck:1", "1" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "fl:1", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "flk:1", "1" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "he:1", "2=102" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hk:1", "2" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lo:1", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lok:1", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "get:2", "102" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "has:2", "true" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ce:2", "2=102" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ck:2", "2" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "fl:2", "2=102" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "flk:2", "2" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "he:2", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hk:2", "3" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lo:2", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lok:2", "1" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "get:3", "103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "has:3", "true" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ce:3", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ck:3", "3" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "fl:3", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "flk:3", "3" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "he:3", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hk:3", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lo:3", "2=102" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lok:3", "2" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "get:5", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "has:5", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ce:5", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ck:5", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "fl:5", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "flk:5", "3" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "he:5", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hk:5", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lo:5", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lok:5", "3" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "get:9", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "has:9", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ce:9", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ck:9", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "fl:9", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "flk:9", "3" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "he:9", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hk:9", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lo:9", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lok:9", "3" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hasv:0", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hasv:1", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hasv:2", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hasv:3", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hasv:5", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hasv:9", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hasv:101", "true" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "hasv:~", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "get:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ce:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "fl:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "he:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "lo:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vstr", "{3=103, 2=102, 1=101}" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vsize", "3" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vempty", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhash", "300" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vfk", "3" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vlk", "1" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vfe", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vle", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vks", "[3, 2, 1]" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vallv", "[103, 102, 101]" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "ves", "[3=103, 2=102, 1=101]" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vesit", "3=103,2=102,1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "veqself", "true" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vget:0", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhas:0", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vce:0", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vfl:0", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhe:0", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vlo:0", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vget:1", "101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhas:1", "true" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vce:1", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vfl:1", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhe:1", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vlo:1", "2=102" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vget:2", "102" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhas:2", "true" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vce:2", "2=102" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vfl:2", "2=102" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhe:2", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vlo:2", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vget:3", "103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhas:3", "true" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vce:3", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vfl:3", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhe:3", "2=102" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vlo:3", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vget:5", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhas:5", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vce:5", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vfl:5", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhe:5", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vlo:5", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vget:9", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhas:9", "false" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vce:9", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vfl:9", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vhe:9", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "vlo:9", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "do:p:9", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "do:p:0", "~" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "do:p:2", "102" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "do:rm:1", "101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "do:cl", "done" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "do:pfe", "3=103" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "do:ple", "1=101" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "do:pal:2,3", "done" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "do:p:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:sm:1,3;mk:dm", "do:pv:2=~", "102" },
};

static const Integer TM_ROWS_LEN = sizeof(TM_ROWS)/sizeof(TM_ROWS[0]);

TEST(TreeMapTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes)
{
    for (Integer i = 0;  i < TM_ROWS_LEN;  i++) {
        State st;
        String trouble = Walk(TM_ROWS[i].spec, st);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        } else if (strncmp(TM_ROWS[i].ask, "do:", 3) == 0) {
            IInterface* which = st.view.Get() != nullptr ?
                    (IInterface*) st.view.Get() :
                    (IInterface*) st.map.Get();
            got = DoOp(which, TM_ROWS[i].ask + 3);
        } else {
            got = OneAnswer(st, TM_ROWS[i].ask);
        }
        String expected(TM_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected)) << "spec=" << TM_ROWS[i].spec
                << " ask=" << TM_ROWS[i].ask
                << " expected=" << TM_ROWS[i].answer
                << " got=" << got.string();
    }
}

/* Batch 147: a window of a window, and the views of it read as
   collections.  The oracle is Android's java.util.TreeMap (the probe is
   test/libcore/probes/util/treemap/TN147.java, compiled against the four
   java.util classes the older batches carried, package renamed); it
   printed these 1583 rows.  Generated by that probe - do not edit the rows
   by hand. */
static const struct { const char* spec; const char* ask; const char* answer; } TN_ROWS[] = {
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vkshas:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vksrm:~", "!NullPointerException" },
    { "col:1,2,3", "kshas:~", "!NullPointerException" },
    { "col:1,2,3", "ksrm:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:101", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:101", "vstr", "{3=103, 4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:101", "size", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:101", "vsize", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:109", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:109", "vstr", "{3=103, 4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:109", "size", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:109", "vsize", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:104", "str", "{1=101, 2=102, 3=103, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:104", "vstr", "{3=103, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:104", "size", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:104", "vsize", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:999", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:999", "vstr", "{3=103, 4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:999", "size", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;do:vrm:999", "vsize", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:106", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:106", "vstr", "{3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:106", "size", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:106", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:101", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:101", "vstr", "{3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:101", "size", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:101", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:104", "str", "{1=101, 2=102, 3=103, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:104", "vstr", "{3=103, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:104", "size", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:vrm:104", "vsize", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkshead:8", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkshead:8,false", "[4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkshead:8,true", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkstail:3,false", "[4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkstail:3,true", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkssub:3,false,8,false", "[4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkssub:3,true,8,false", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnks", "[4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vstr", "{4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vsize", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkshead:8", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnks", "[4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vstr", "{4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vsize", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,true", "vnkshead:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,true", "vnks", "[4, 5, 6, 7, 8]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,true", "vstr", "{4=104, 5=105, 6=106, 7=107, 8=108}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,true,8,false", "vnkshead:8", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,true,8,false", "vnkstail:8", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,true,8,false", "vnks", "[3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkstail:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkstail:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnks", "[4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,true,8,true", "vnkshead:8", "[3, 4, 5, 6, 7, 8]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,true,8,true", "vnkstail:3", "[3, 4, 5, 6, 7, 8]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,true,8,true", "vnks", "[3, 4, 5, 6, 7, 8]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,true;mkv:dm", "vnkssub:8,4", "[8, 7, 6, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,true;mkv:dm", "vnkssub:4,8", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,true;mkv:dm", "vnkshead:8", "[8]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false;mkv:hm:6", "vnkshead:6", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false;mkv:hm:6", "vnkssub:4,6", "[4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false;mkv:hm:6", "vnks", "[4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vstr", "{3=103, 4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vsize", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhash", "532" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vks", "[3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vallv", "[103, 104, 105, 106, 107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "ves", "[3=103, 4=104, 5=105, 6=106, 7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vesit", "3=103,4=104,5=105,6=106,7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vdks", "[7, 6, 5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vfe", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vfk", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vget:1", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vget:3", "103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vget:4", "104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vget:6", "106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vget:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vget:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vget:0", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhas:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhas:8", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhas:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhasv:101", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhasv:104", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhasv:108", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhasv:109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vce:2", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vce:3", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vce:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vce:7", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vce:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vce:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vfl:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vfl:3", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vfl:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vfl:7", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vfl:8", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vfl:9", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhe:2", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhe:3", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhe:6", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhe:7", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhe:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhe:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vlo:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vlo:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vlo:6", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vlo:7", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vlo:8", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vlo:9", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vck:2", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vck:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vck:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vflk:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vflk:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhk:2", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhk:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vhk:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vlok:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vlok:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vstr", "{3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhash", "316" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vks", "[3, 4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vallv", "[103, 104, 105]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "ves", "[3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vesit", "3=103,4=104,5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vdks", "[5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vfe", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vle", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vfk", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vlk", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vget:1", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vget:3", "103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vget:4", "104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vget:6", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vget:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vget:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vget:0", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhas:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhas:8", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhas:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhasv:101", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhasv:104", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhasv:108", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhasv:109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vce:2", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vce:3", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vce:6", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vce:7", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vce:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vce:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vfl:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vfl:3", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vfl:6", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vfl:7", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vfl:8", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vfl:9", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhe:2", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhe:3", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhe:6", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhe:7", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhe:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhe:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vlo:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vlo:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vlo:6", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vlo:7", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vlo:8", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vlo:9", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vck:2", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vck:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vck:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vflk:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vflk:9", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhk:2", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhk:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vhk:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vlok:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vlok:9", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vstr", "{5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhash", "324" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vks", "[5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vallv", "[105, 106, 107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "ves", "[5=105, 6=106, 7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vesit", "5=105,6=106,7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vdks", "[7, 6, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vfe", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vfk", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vget:1", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vget:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vget:4", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vget:6", "106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vget:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vget:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vget:0", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhas:3", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhas:8", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhas:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhasv:101", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhasv:104", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhasv:108", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhasv:109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vce:2", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vce:3", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vce:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vce:7", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vce:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vce:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vfl:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vfl:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vfl:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vfl:7", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vfl:8", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vfl:9", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhe:2", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhe:3", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhe:6", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhe:7", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhe:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhe:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vlo:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vlo:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vlo:6", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vlo:7", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vlo:8", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vlo:9", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vck:2", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vck:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vck:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vflk:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vflk:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhk:2", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhk:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vhk:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vlok:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:5", "vlok:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vstr", "{4=104, 5=105, 6=106}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhash", "324" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vks", "[4, 5, 6]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vallv", "[104, 105, 106]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "ves", "[4=104, 5=105, 6=106]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vesit", "4=104,5=105,6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vdks", "[6, 5, 4]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vfe", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vle", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vfk", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vlk", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vget:1", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vget:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vget:4", "104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vget:6", "106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vget:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vget:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vget:0", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhas:3", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhas:8", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhas:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhasv:101", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhasv:104", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhasv:108", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhasv:109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vce:2", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vce:3", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vce:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vce:7", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vce:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vce:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vfl:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vfl:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vfl:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vfl:7", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vfl:8", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vfl:9", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhe:2", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhe:3", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhe:6", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhe:7", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhe:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhe:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vlo:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vlo:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vlo:6", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vlo:7", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vlo:8", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vlo:9", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vck:2", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vck:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vck:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vflk:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vflk:9", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhk:2", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhk:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vhk:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vlok:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,7", "vlok:9", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vstr", "{4=104, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vsize", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhash", "216" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vks", "[4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vallv", "[104, 105]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "ves", "[4=104, 5=105]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vesit", "4=104,5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vdks", "[5, 4]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vfe", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vle", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vfk", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vlk", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vget:1", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vget:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vget:4", "104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vget:6", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vget:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vget:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vget:0", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhas:3", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhas:8", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhas:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhasv:101", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhasv:104", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhasv:108", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhasv:109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vce:2", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vce:3", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vce:6", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vce:7", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vce:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vce:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vfl:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vfl:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vfl:6", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vfl:7", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vfl:8", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vfl:9", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhe:2", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhe:3", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhe:6", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhe:7", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhe:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhe:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vlo:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vlo:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vlo:6", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vlo:7", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vlo:8", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vlo:9", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vck:2", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vck:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vck:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vflk:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vflk:9", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhk:2", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhk:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vhk:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vlok:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;mkv:tm:4", "vlok:9", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vstr", "{3=103, 4=104, 5=105, 6=106}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vsize", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vhash", "424" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vks", "[3, 4, 5, 6]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vallv", "[103, 104, 105, 106]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "ves", "[3=103, 4=104, 5=105, 6=106]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vesit", "3=103,4=104,5=105,6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vdks", "[6, 5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vfe", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vle", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vfk", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "vlk", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,true", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vstr", "{3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vhash", "316" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vks", "[3, 4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vallv", "[103, 104, 105]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "ves", "[3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vesit", "3=103,4=104,5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vdks", "[5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vfe", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vle", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vfk", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "vlk", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6,false", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vstr", "{4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vsize", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vhash", "432" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vks", "[4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vallv", "[104, 105, 106, 107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "ves", "[4=104, 5=105, 6=106, 7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vesit", "4=104,5=105,6=106,7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vdks", "[7, 6, 5, 4]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vfe", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vfk", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,true", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vstr", "{5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vhash", "324" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vks", "[5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vallv", "[105, 106, 107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "ves", "[5=105, 6=106, 7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vesit", "5=105,6=106,7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vdks", "[7, 6, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vfe", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vfk", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:4,false", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vstr", "{4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vsize", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vhash", "432" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vks", "[4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vallv", "[104, 105, 106, 107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "ves", "[4=104, 5=105, 6=106, 7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vesit", "4=104,5=105,6=106,7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vdks", "[7, 6, 5, 4]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vfe", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vfk", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,true,7,true", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vstr", "{5=105, 6=106}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vsize", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vhash", "216" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vks", "[5, 6]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vallv", "[105, 106]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "ves", "[5=105, 6=106]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vesit", "5=105,6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vdks", "[6, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vfe", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vle", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vfk", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "vlk", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:4,false,7,false", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vstr", "{4=104, 5=105, 6=106, 7=107, 8=108}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vsize", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vhash", "532" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vks", "[4, 5, 6, 7, 8]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vallv", "[104, 105, 106, 107, 108]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "ves", "[4=104, 5=105, 6=106, 7=107, 8=108]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vesit", "4=104,5=105,6=106,7=107,8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vdks", "[8, 7, 6, 5, 4]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vfe", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vle", "8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vfk", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "vlk", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,true", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vstr", "{4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vsize", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vhash", "432" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vks", "[4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vallv", "[104, 105, 106, 107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "ves", "[4=104, 5=105, 6=106, 7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vesit", "4=104,5=105,6=106,7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vdks", "[7, 6, 5, 4]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vfe", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vfk", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mk:sm:3,false,8,true;mkv:hm:8,false", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:2", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:9", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:2", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:9", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vstr", "{}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vsize", "0" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vempty", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vhash", "0" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vks", "[]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vallv", "[]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "ves", "[]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vesit", "" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vdks", "[]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vfe", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vle", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vfk", "!NoSuchElementException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "vlk", "!NoSuchElementException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:3", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:8", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:1,5", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,9", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:8,3", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:2,4", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:7,9", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vstr", "{3=103, 4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vsize", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vhash", "532" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vks", "[3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vallv", "[103, 104, 105, 106, 107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "ves", "[3=103, 4=104, 5=105, 6=106, 7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vesit", "3=103,4=104,5=105,6=106,7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vdks", "[7, 6, 5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vfe", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vfk", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,8", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vstr", "{3=103, 4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vsize", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vhash", "532" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vks", "[3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vallv", "[103, 104, 105, 106, 107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "ves", "[3=103, 4=104, 5=105, 6=106, 7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vesit", "3=103,4=104,5=105,6=106,7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vdks", "[7, 6, 5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vfe", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vfk", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,true,8,false", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:sm:3,false,8,true", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vstr", "{9=109, 8=108, 7=107, 6=106, 5=105, 4=104, 3=103, 2=102, 1=101}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vsize", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhash", "932" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vks", "[9, 8, 7, 6, 5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vallv", "[109, 108, 107, 106, 105, 104, 103, 102, 101]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "ves", "[9=109, 8=108, 7=107, 6=106, 5=105, 4=104, 3=103, 2=102, 1=101]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vesit", "9=109,8=108,7=107,6=106,5=105,4=104,3=103,2=102,1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vdks", "[1, 2, 3, 4, 5, 6, 7, 8, 9]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vfe", "9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vle", "1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vfk", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vlk", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vget:1", "101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vget:3", "103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vget:4", "104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vget:6", "106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vget:8", "108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vget:9", "109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vget:0", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhas:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhas:8", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhas:9", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhasv:101", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhasv:104", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhasv:108", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhasv:109", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vce:2", "2=102" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vce:3", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vce:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vce:7", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vce:8", "8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vce:9", "9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vfl:2", "2=102" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vfl:3", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vfl:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vfl:7", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vfl:8", "8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vfl:9", "9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhe:2", "1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhe:3", "2=102" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhe:6", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhe:7", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhe:8", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhe:9", "8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vlo:2", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vlo:3", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vlo:6", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vlo:7", "8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vlo:8", "9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vlo:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vck:2", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vck:8", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vck:9", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vflk:2", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vflk:9", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhk:2", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhk:8", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vhk:9", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vlok:2", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vlok:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vstr", "{9=109, 8=108}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vsize", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vhash", "200" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vks", "[9, 8]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vallv", "[109, 108]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "ves", "[9=109, 8=108]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vesit", "9=109,8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vdks", "[8, 9]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vfe", "9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vle", "8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vfk", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "vlk", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vstr", "{7=107, 6=106, 5=105, 4=104, 3=103, 2=102, 1=101}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vsize", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vhash", "732" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vks", "[7, 6, 5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vallv", "[107, 106, 105, 104, 103, 102, 101]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "ves", "[7=107, 6=106, 5=105, 4=104, 3=103, 2=102, 1=101]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vesit", "7=107,6=106,5=105,4=104,3=103,2=102,1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vdks", "[1, 2, 3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vfe", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vle", "1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vfk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "vlk", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vstr", "{9=109, 8=108, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vhash", "308" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vks", "[9, 8, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vallv", "[109, 108, 107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "ves", "[9=109, 8=108, 7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vesit", "9=109,8=108,7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vdks", "[7, 8, 9]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vfe", "9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vfk", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:hm:7,true", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vstr", "{7=107, 6=106, 5=105, 4=104, 3=103, 2=102, 1=101}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vsize", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vhash", "732" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vks", "[7, 6, 5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vallv", "[107, 106, 105, 104, 103, 102, 101]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "ves", "[7=107, 6=106, 5=105, 4=104, 3=103, 2=102, 1=101]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vesit", "7=107,6=106,5=105,4=104,3=103,2=102,1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vdks", "[1, 2, 3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vfe", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vle", "1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vfk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "vlk", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:tm:7,true", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vstr", "{7=107, 6=106, 5=105, 4=104}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vsize", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vhash", "432" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vks", "[7, 6, 5, 4]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vallv", "[107, 106, 105, 104]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "ves", "[7=107, 6=106, 5=105, 4=104]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vesit", "7=107,6=106,5=105,4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vdks", "[4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vfe", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vle", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vfk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "vlk", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:7,3", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:sm:3,7", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vstr", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vsize", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhash", "932" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vks", "[1, 2, 3, 4, 5, 6, 7, 8, 9]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vallv", "[101, 102, 103, 104, 105, 106, 107, 108, 109]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "ves", "[1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vesit", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vdks", "[9, 8, 7, 6, 5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vfe", "1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vle", "9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vfk", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vlk", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vget:1", "101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vget:3", "103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vget:4", "104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vget:6", "106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vget:8", "108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vget:9", "109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vget:0", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhas:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhas:8", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhas:9", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhasv:101", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhasv:104", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhasv:108", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhasv:109", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vce:2", "2=102" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vce:3", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vce:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vce:7", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vce:8", "8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vce:9", "9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vfl:2", "2=102" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vfl:3", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vfl:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vfl:7", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vfl:8", "8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vfl:9", "9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhe:2", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhe:3", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhe:6", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhe:7", "8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhe:8", "9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhe:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vlo:2", "1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vlo:3", "2=102" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vlo:6", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vlo:7", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vlo:8", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vlo:9", "8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vck:2", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vck:8", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vck:9", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vflk:2", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vflk:9", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhk:2", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhk:8", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vhk:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vlok:2", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm", "vlok:9", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vstr", "{1=101, 2=102, 3=103, 4=104}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vsize", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vhash", "408" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vks", "[1, 2, 3, 4]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vallv", "[101, 102, 103, 104]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "ves", "[1=101, 2=102, 3=103, 4=104]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vesit", "1=101,2=102,3=103,4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vdks", "[4, 3, 2, 1]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vfe", "1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vle", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vfk", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "vlk", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm;mkv:dm;mkv:hm:5", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vstr", "{7=107, 6=106, 5=105, 4=104, 3=103}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vsize", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhash", "532" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vks", "[7, 6, 5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vallv", "[107, 106, 105, 104, 103]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "ves", "[7=107, 6=106, 5=105, 4=104, 3=103]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vesit", "7=107,6=106,5=105,4=104,3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vdks", "[3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vfe", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vle", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vfk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vlk", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vget:1", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vget:3", "103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vget:4", "104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vget:6", "106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vget:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vget:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vget:0", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhas:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhas:8", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhas:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhasv:101", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhasv:104", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhasv:108", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhasv:109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vce:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vce:3", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vce:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vce:7", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vce:8", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vce:9", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vfl:2", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vfl:3", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vfl:6", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vfl:7", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vfl:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vfl:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhe:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhe:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhe:6", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhe:7", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhe:8", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhe:9", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vlo:2", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vlo:3", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vlo:6", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vlo:7", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vlo:8", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vlo:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vck:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vck:8", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vck:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vflk:2", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vflk:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhk:2", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhk:8", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vhk:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vlok:2", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vlok:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vstr", "{7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vsize", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vhash", "108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vks", "[7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vallv", "[107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "ves", "[7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vesit", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vdks", "[7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vfe", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vfk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:hm:6", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vstr", "{6=106, 5=105, 4=104, 3=103}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vsize", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vhash", "424" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vks", "[6, 5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vallv", "[106, 105, 104, 103]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "ves", "[6=106, 5=105, 4=104, 3=103]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vesit", "6=106,5=105,4=104,3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vdks", "[3, 4, 5, 6]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vfe", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vle", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vfk", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "vlk", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:tm:6", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vstr", "{6=106, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vsize", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vhash", "216" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vks", "[6, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vallv", "[106, 105]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "ves", "[6=106, 5=105]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vesit", "6=106,5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vdks", "[5, 6]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vfe", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vle", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vfk", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "vlk", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:sm:6,4", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vstr", "{3=103, 4=104, 5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vsize", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vhash", "532" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vks", "[3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vallv", "[103, 104, 105, 106, 107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "ves", "[3=103, 4=104, 5=105, 6=106, 7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vesit", "3=103,4=104,5=105,6=106,7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vdks", "[7, 6, 5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vfe", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vfk", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vstr", "{3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vhash", "316" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vks", "[3, 4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vallv", "[103, 104, 105]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "ves", "[3=103, 4=104, 5=105]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vesit", "3=103,4=104,5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vdks", "[5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vfe", "3=103" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vle", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vfk", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "vlk", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm;mkv:dm;mkv:hm:6", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vstr", "{5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vsize", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vhash", "524" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vks", "[5, 6, 7, 8, 9]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vallv", "[105, 106, 107, 108, 109]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "ves", "[5=105, 6=106, 7=107, 8=108, 9=109]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vesit", "5=105,6=106,7=107,8=108,9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vdks", "[9, 8, 7, 6, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vfe", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vle", "9=109" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vfk", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "vlk", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vstr", "{5=105, 6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vhash", "324" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vks", "[5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vallv", "[105, 106, 107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "ves", "[5=105, 6=106, 7=107]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vesit", "5=105,6=106,7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vdks", "[7, 6, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vfe", "5=105" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vle", "7=107" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vfk", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "vlk", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:8", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vstr", "{}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vsize", "0" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vempty", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vhash", "0" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vks", "[]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vallv", "[]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "ves", "[]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vesit", "" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vdks", "[]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vfe", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vle", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vfk", "!NoSuchElementException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "vlk", "!NoSuchElementException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:hm:5", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vstr", "{6=106, 7=107, 8=108}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vhash", "316" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vks", "[6, 7, 8]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vallv", "[106, 107, 108]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "ves", "[6=106, 7=107, 8=108]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vesit", "6=106,7=107,8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vdks", "[8, 7, 6]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vfe", "6=106" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vle", "8=108" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vfk", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "vlk", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:tm:5;mkv:sm:6,9", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vstr", "{1=101, 2=102, 3=103, 4=104}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vsize", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vhash", "408" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vks", "[1, 2, 3, 4]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vallv", "[101, 102, 103, 104]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "ves", "[1=101, 2=102, 3=103, 4=104]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vesit", "1=101,2=102,3=103,4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vdks", "[4, 3, 2, 1]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vfe", "1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vle", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vfk", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "vlk", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vstr", "{2=102, 3=103, 4=104}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vhash", "308" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vks", "[2, 3, 4]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vallv", "[102, 103, 104]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "ves", "[2=102, 3=103, 4=104]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vesit", "2=102,3=103,4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vdks", "[4, 3, 2]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vfe", "2=102" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vle", "4=104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vfk", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "vlk", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:2", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vempty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vhash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vallv", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "ves", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vesit", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vdks", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vfe", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vle", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vfk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "vlk", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:tm:5", "veqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vstr", "{1=101, 2=102}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vsize", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vempty", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vhash", "200" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vks", "[1, 2]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vallv", "[101, 102]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "ves", "[1=101, 2=102]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vesit", "1=101,2=102" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vdks", "[2, 1]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vfe", "1=101" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vle", "2=102" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vfk", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "vlk", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:hm:5;mkv:sm:1,3", "veqself", "true" },
    { "col:5;mk:sm:3,8", "vstr", "{5=105}" },
    { "col:5;mk:sm:3,8", "vsize", "1" },
    { "col:5;mk:sm:3,8", "vempty", "false" },
    { "col:5;mk:sm:3,8", "vhash", "108" },
    { "col:5;mk:sm:3,8", "vks", "[5]" },
    { "col:5;mk:sm:3,8", "vallv", "[105]" },
    { "col:5;mk:sm:3,8", "ves", "[5=105]" },
    { "col:5;mk:sm:3,8", "vesit", "5=105" },
    { "col:5;mk:sm:3,8", "vdks", "[5]" },
    { "col:5;mk:sm:3,8", "vfe", "5=105" },
    { "col:5;mk:sm:3,8", "vle", "5=105" },
    { "col:5;mk:sm:3,8", "vfk", "5" },
    { "col:5;mk:sm:3,8", "vlk", "5" },
    { "col:5;mk:sm:3,8", "veqself", "true" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vstr", "{}" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vsize", "0" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vempty", "true" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vhash", "0" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vks", "[]" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vallv", "[]" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "ves", "[]" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vesit", "" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vdks", "[]" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vfe", "~" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vle", "~" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vfk", "!NoSuchElementException" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "vlk", "!NoSuchElementException" },
    { "col:5;mk:sm:3,8;mkv:hm:4", "veqself", "true" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vstr", "{5=105}" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vsize", "1" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vempty", "false" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vhash", "108" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vks", "[5]" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vallv", "[105]" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "ves", "[5=105]" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vesit", "5=105" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vdks", "[5]" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vfe", "5=105" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vle", "5=105" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vfk", "5" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "vlk", "5" },
    { "col:5;mk:sm:3,8;mkv:hm:6", "veqself", "true" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vstr", "{}" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vsize", "0" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vempty", "true" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vhash", "0" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vks", "[]" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vallv", "[]" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "ves", "[]" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vesit", "" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vdks", "[]" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vfe", "~" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vle", "~" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vfk", "!NoSuchElementException" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "vlk", "!NoSuchElementException" },
    { "col:5;mk:sm:3,8;mkv:tm:6", "veqself", "true" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vstr", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vsize", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vempty", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vhash", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vks", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vallv", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "ves", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vesit", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vdks", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vfe", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vle", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vfk", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "vlk", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:1,5", "veqself", "!IllegalArgumentException" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vstr", "{5=105}" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vsize", "1" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vempty", "false" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vhash", "108" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vks", "[5]" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vallv", "[105]" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "ves", "[5=105]" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vesit", "5=105" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vdks", "[5]" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vfe", "5=105" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vle", "5=105" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vfk", "5" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "vlk", "5" },
    { "col:5;mk:sm:3,8;mkv:sm:3,8", "veqself", "true" },
    { "new;mk:sm:3,8", "vstr", "{}" },
    { "new;mk:sm:3,8", "vsize", "0" },
    { "new;mk:sm:3,8", "vempty", "true" },
    { "new;mk:sm:3,8", "vhash", "0" },
    { "new;mk:sm:3,8", "vks", "[]" },
    { "new;mk:sm:3,8", "vallv", "[]" },
    { "new;mk:sm:3,8", "ves", "[]" },
    { "new;mk:sm:3,8", "vesit", "" },
    { "new;mk:sm:3,8", "vdks", "[]" },
    { "new;mk:sm:3,8", "vfe", "~" },
    { "new;mk:sm:3,8", "vle", "~" },
    { "new;mk:sm:3,8", "vfk", "!NoSuchElementException" },
    { "new;mk:sm:3,8", "vlk", "!NoSuchElementException" },
    { "new;mk:sm:3,8", "veqself", "true" },
    { "new;mk:sm:3,8;mkv:hm:6", "vstr", "{}" },
    { "new;mk:sm:3,8;mkv:hm:6", "vsize", "0" },
    { "new;mk:sm:3,8;mkv:hm:6", "vempty", "true" },
    { "new;mk:sm:3,8;mkv:hm:6", "vhash", "0" },
    { "new;mk:sm:3,8;mkv:hm:6", "vks", "[]" },
    { "new;mk:sm:3,8;mkv:hm:6", "vallv", "[]" },
    { "new;mk:sm:3,8;mkv:hm:6", "ves", "[]" },
    { "new;mk:sm:3,8;mkv:hm:6", "vesit", "" },
    { "new;mk:sm:3,8;mkv:hm:6", "vdks", "[]" },
    { "new;mk:sm:3,8;mkv:hm:6", "vfe", "~" },
    { "new;mk:sm:3,8;mkv:hm:6", "vle", "~" },
    { "new;mk:sm:3,8;mkv:hm:6", "vfk", "!NoSuchElementException" },
    { "new;mk:sm:3,8;mkv:hm:6", "vlk", "!NoSuchElementException" },
    { "new;mk:sm:3,8;mkv:hm:6", "veqself", "true" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vstr", "{}" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vsize", "0" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vempty", "true" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vhash", "0" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vks", "[]" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vallv", "[]" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "ves", "[]" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vesit", "" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vdks", "[]" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vfe", "~" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vle", "~" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vfk", "!NoSuchElementException" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "vlk", "!NoSuchElementException" },
    { "new;mk:sm:3,8;mkv:sm:4,7", "veqself", "true" },
    { "new;mk:sm:3,8;mkv:dm", "vstr", "{}" },
    { "new;mk:sm:3,8;mkv:dm", "vsize", "0" },
    { "new;mk:sm:3,8;mkv:dm", "vempty", "true" },
    { "new;mk:sm:3,8;mkv:dm", "vhash", "0" },
    { "new;mk:sm:3,8;mkv:dm", "vks", "[]" },
    { "new;mk:sm:3,8;mkv:dm", "vallv", "[]" },
    { "new;mk:sm:3,8;mkv:dm", "ves", "[]" },
    { "new;mk:sm:3,8;mkv:dm", "vesit", "" },
    { "new;mk:sm:3,8;mkv:dm", "vdks", "[]" },
    { "new;mk:sm:3,8;mkv:dm", "vfe", "~" },
    { "new;mk:sm:3,8;mkv:dm", "vle", "~" },
    { "new;mk:sm:3,8;mkv:dm", "vfk", "!NoSuchElementException" },
    { "new;mk:sm:3,8;mkv:dm", "vlk", "!NoSuchElementException" },
    { "new;mk:sm:3,8;mkv:dm", "veqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:p:4", "vstr", "{3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:p:4", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:p:4", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:p:4", "get:4", "104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:p:4", "size", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:p:7", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:p:7", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:p:7", "str", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:p:7", "get:7", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:p:7", "size", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:pv:4=404", "vstr", "{3=103, 4=404, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:pv:4=404", "get:4", "404" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:rm:4", "vstr", "{3=103, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:rm:4", "vsize", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:rm:4", "str", "{1=101, 2=102, 3=103, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:rm:4", "has:4", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:rm:4", "size", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:rm:7", "vstr", "{3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:rm:7", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:rm:7", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:rm:7", "has:7", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:rm:7", "size", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:pfe", "vstr", "{4=104, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:pfe", "vsize", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:pfe", "str", "{1=101, 2=102, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:pfe", "size", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:ple", "vstr", "{3=103, 4=104}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:ple", "vsize", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:ple", "str", "{1=101, 2=102, 3=103, 4=104, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:ple", "size", "8" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:pal:2,4,5", "vstr", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:pal:2,4,5", "vsize", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:pal:2,4,5", "str", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:pal:2,4,5", "size", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:cl", "vstr", "{}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:cl", "vsize", "0" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:cl", "str", "{1=101, 2=102, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:cl", "size", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnksfirst", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnkslast", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnkspfirst", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnksplast", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnksdit", "7,6,5,4,3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnksdesc", "[7, 6, 5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnkstoa", "[3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vkshash", "25" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "veshar", "532" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnkslower:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnkslower:5", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnkslower:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnksfloor:3", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnksfloor:5", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnksfloor:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnksceiling:3", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnksceiling:5", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnksceiling:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnkshigher:3", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnkshigher:5", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnkshigher:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8", "vnkscmp", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnksfirst", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkslast", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkspfirst", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnksplast", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnksdit", "5,4,3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnksdesc", "[5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkstoa", "[3, 4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vkshash", "12" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "veshar", "316" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkslower:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkslower:5", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkslower:9", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnksfloor:3", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnksfloor:5", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnksfloor:9", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnksceiling:3", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnksceiling:5", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnksceiling:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkshigher:3", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkshigher:5", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkshigher:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkscmp", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnksfirst", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkslast", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkspfirst", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnksplast", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnksdit", "3,4,5,6,7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnksdesc", "[3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkstoa", "[7, 6, 5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vkshash", "25" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "veshar", "532" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkslower:3", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkslower:5", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkslower:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnksfloor:3", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnksfloor:5", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnksfloor:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnksceiling:3", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnksceiling:5", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnksceiling:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkshigher:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkshigher:5", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkshigher:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnksfirst", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnkslast", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnkspfirst", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnksplast", "1" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnksdit", "1,2,3,4,5,6,7,8,9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnksdesc", "[1, 2, 3, 4, 5, 6, 7, 8, 9]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnkstoa", "[9, 8, 7, 6, 5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vkshash", "45" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "veshar", "932" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnkslower:3", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnkslower:5", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnkslower:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnksfloor:3", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnksfloor:5", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnksfloor:9", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnksceiling:3", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnksceiling:5", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnksceiling:9", "9" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnkshigher:3", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnkshigher:5", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:dm", "vnkshigher:9", "8" },
    { "new;mk:sm:3,8", "vnksfirst", "!NoSuchElementException" },
    { "new;mk:sm:3,8", "vnkslast", "!NoSuchElementException" },
    { "new;mk:sm:3,8", "vnkspfirst", "~" },
    { "new;mk:sm:3,8", "vnksplast", "~" },
    { "new;mk:sm:3,8", "vnksdit", "" },
    { "new;mk:sm:3,8", "vnksdesc", "[]" },
    { "new;mk:sm:3,8", "vnkstoa", "[]" },
    { "new;mk:sm:3,8", "vkshash", "0" },
    { "new;mk:sm:3,8", "veshar", "0" },
    { "new;mk:sm:3,8", "vnkslower:3", "~" },
    { "new;mk:sm:3,8", "vnkslower:5", "~" },
    { "new;mk:sm:3,8", "vnkslower:9", "~" },
    { "new;mk:sm:3,8", "vnksfloor:3", "~" },
    { "new;mk:sm:3,8", "vnksfloor:5", "~" },
    { "new;mk:sm:3,8", "vnksfloor:9", "~" },
    { "new;mk:sm:3,8", "vnksceiling:3", "~" },
    { "new;mk:sm:3,8", "vnksceiling:5", "~" },
    { "new;mk:sm:3,8", "vnksceiling:9", "~" },
    { "new;mk:sm:3,8", "vnkshigher:3", "~" },
    { "new;mk:sm:3,8", "vnkshigher:5", "~" },
    { "new;mk:sm:3,8", "vnkshigher:9", "~" },
    { "new;mk:sm:3,8", "vnkscmp", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnksfirst", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkslast", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkspfirst", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnksplast", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnksdit", "7,6,5,4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnksdesc", "[7, 6, 5, 4]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkstoa", "[4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vkshash", "22" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "veshar", "432" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkslower:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkslower:5", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkslower:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnksfloor:3", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnksfloor:5", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnksfloor:9", "7" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnksceiling:3", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnksceiling:5", "5" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnksceiling:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkshigher:3", "4" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkshigher:5", "6" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkshigher:9", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,false,8,false", "vnkscmp", "~" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vkshas:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vkshas:5", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vkshas:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vksrm:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vksrm:5", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vksrm:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allhas:103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allhas:105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allhas:109", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allrm:103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allrm:105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allrm:109", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "veshas:3=103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "veshas:5=105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "veshas:5=999", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "veshas:9=109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vesrm:3=103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vesrm:5=105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vesrm:5=999", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vesrm:9=109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnks", "[3, 4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkshead:5", "[3, 4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkshead:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkssub:4,8", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkssub:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vkshas:3", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vkshas:5", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vkshas:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vksrm:3", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vksrm:5", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vksrm:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "allhas:103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "allhas:105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "allhas:109", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "allrm:103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "allrm:105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "allrm:109", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "veshas:3=103", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "veshas:5=105", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "veshas:5=999", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "veshas:9=109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vesrm:3=103", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vesrm:5=105", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vesrm:5=999", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vesrm:9=109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vnks", "[6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vnkshead:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vnkshead:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vnkssub:4,8", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6", "vnkssub:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vkshas:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vkshas:5", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vkshas:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vksrm:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vksrm:5", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vksrm:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "allhas:103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "allhas:105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "allhas:109", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "allrm:103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "allrm:105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "allrm:109", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "veshas:3=103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "veshas:5=105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "veshas:5=999", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "veshas:9=109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vesrm:3=103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vesrm:5=105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vesrm:5=999", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vesrm:9=109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnks", "[7, 6, 5, 4, 3]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkshead:5", "[7, 6, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkshead:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkssub:4,8", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:dm", "vnkssub:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vkshas:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vkshas:5", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vkshas:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vksrm:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vksrm:5", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vksrm:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allhas:103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allhas:105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allhas:109", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allrm:103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allrm:105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "allrm:109", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "veshas:3=103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "veshas:5=105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "veshas:5=999", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "veshas:9=109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vesrm:3=103", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vesrm:5=105", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vesrm:5=999", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vesrm:9=109", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnks", "[3, 4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkshead:5", "[3, 4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkshead:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkssub:4,8", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6", "vnkssub:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;pv:4=~;mkv:hm:6", "veshas:4=~", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;pv:4=~;mkv:hm:6", "vesrm:4=~", "true" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;pv:4=~;mkv:hm:6", "allhas:104", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;pv:4=~;mkv:hm:6", "allrm:104", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;pv:4=~;mkv:hm:6", "vstr", "{3=103, 4=null, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;pv:4=~;mkv:hm:6", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;pv:4=~;mkv:hm:6", "str", "{1=101, 2=102, 3=103, 4=null, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;pv:4=~;mkv:hm:6;do:pv:4=104", "veshas:4=~", "false" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;pv:4=~;mkv:hm:6;do:pv:4=104", "vstr", "{3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;pv:4=~;mkv:hm:6;do:pv:4=104", "get:4", "104" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:p:~", "vstr", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;do:rm:~", "vstr", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;p:4;p:7;p:12", "vstr", "{3=103, 4=104, 5=105}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;p:4;p:7;p:12", "vks", "[3, 4, 5]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:hm:6;p:4;p:7;p:12", "vsize", "3" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6;p:5;p:9", "vstr", "{6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6;p:5;p:9", "vks", "[6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6;p:5;p:9", "vsize", "2" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6;rm:5;rm:9", "vstr", "{6=106, 7=107}" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6;rm:5;rm:9", "vks", "[6, 7]" },
    { "col:1,2,3,4,5,6,7,8,9;mk:sm:3,8;mkv:tm:6;rm:5;rm:9", "vsize", "2" },
    { "col:2000000000=1,1000000000=2", "kshash", "-1294967296" },
    { "col:2000000000=1,1000000000=2", "eshar", "-1294967293" },
    { "col:2000000000=1,1000000000=2", "size", "2" },
    { "col:2000000000=1,1000000000=2;mk:sm:0,2000000000", "kshash", "-1294967296" },
    { "col:2000000000=1,1000000000=2;mk:sm:0,2000000000", "eshar", "-1294967293" },
    { "col:2000000000=1,1000000000=2;mk:sm:0,2000000000", "vsize", "1" },
};

static const Integer TN_ROWS_LEN = sizeof(TN_ROWS)/sizeof(TN_ROWS[0]);

TEST(TreeMapTest, WhatAWindowOfAWindowSaysAndDoes)
{
    for (Integer i = 0;  i < TN_ROWS_LEN;  i++) {
        State st;
        String trouble = Walk(TN_ROWS[i].spec, st);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        } else if (strncmp(TN_ROWS[i].ask, "do:", 3) == 0) {
            IInterface* which = st.view.Get() != nullptr ?
                    (IInterface*) st.view.Get() :
                    (IInterface*) st.map.Get();
            got = DoOp(which, TN_ROWS[i].ask + 3);
        } else {
            got = OneAnswer(st, TN_ROWS[i].ask);
        }
        String expected(TN_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected)) << "spec=" << TN_ROWS[i].spec
                << " ask=" << TN_ROWS[i].ask
                << " expected=" << TN_ROWS[i].answer
                << " got=" << got.string();
    }
}
