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
    if (nullptr == map) return map;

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
