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

#include "como/core/CoreUtils.h"
#include "como.core.ICloneable.h"
#include "como.core.IInteger.h"
#include "como.util.CHashMap.h"
#include "como.util.CSimpleEntry.h"
#include "como.util.CLinkedHashMap.h"
#include "como.util.ICollection.h"
#include "como.util.ILinkedHashMap.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICloneable;
using como::core::IInteger;
using como::util::CHashMap;
using como::util::CLinkedHashMap;
using como::util::CSimpleEntry;
using como::util::ICollection;
using como::util::IID_ILinkedHashMap;
using como::util::IID_IMap;
using como::util::IID_IMapEntry;
using como::util::IIterator;
using como::util::ILinkedHashMap;
using como::util::IMap;
using como::util::IMapEntry;
using como::util::ISet;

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

static AutoPtr<ILinkedHashMap> NewLinkedHashMap()
{
    AutoPtr<ILinkedHashMap> map;
    CLinkedHashMap::New(IID_ILinkedHashMap, (IInterface**)&map);
    return map;
}

/** Walks the entries of the map and unboxes the key of every one of them. */
static Array<Integer> WalkKeys(
    /* [in] */ IMap* map)
{
    Integer size;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    Array<Integer> met(size);

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, entries->GetIterator(it));

    Integer index = 0;
    Boolean hasNext;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
        EXPECT_NE(nullptr, entry.Get());
        if (nullptr == entry.Get()) {
            break;
        }
        AutoPtr<IInterface> key;
        EXPECT_EQ(NOERROR, entry->GetKey(key));
        if (index < size) {
            met.Set(index, UnboxInt(key));
        }
        ++index;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(size, index);
    return met;
}

TEST(LinkedHashMapTest, TestIsRegisteredAsLinkedHashMap)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    ASSERT_NE(nullptr, map.Get());

    // A linked hash map is also a plain map.
    EXPECT_NE(nullptr, IMap::Probe(map.Get()));
}

TEST(LinkedHashMapTest, TestEveryConstructor)
{
    AutoPtr<ILinkedHashMap> empty;
    EXPECT_EQ(NOERROR, CLinkedHashMap::New(IID_ILinkedHashMap,
            (IInterface**)&empty));
    ASSERT_NE(nullptr, empty.Get());
    Boolean result;
    EXPECT_EQ(NOERROR, IMap::Probe(empty)->IsEmpty(result));
    EXPECT_TRUE(result);

    AutoPtr<ILinkedHashMap> sized;
    EXPECT_EQ(NOERROR, CLinkedHashMap::New(1, IID_ILinkedHashMap,
            (IInterface**)&sized));
    ASSERT_NE(nullptr, sized.Get());
    EXPECT_EQ(NOERROR, IMap::Probe(sized)->IsEmpty(result));
    EXPECT_TRUE(result);

    AutoPtr<ILinkedHashMap> loaded;
    EXPECT_EQ(NOERROR, CLinkedHashMap::New(2, 2.0f, IID_ILinkedHashMap,
            (IInterface**)&loaded));
    ASSERT_NE(nullptr, loaded.Get());
    EXPECT_EQ(NOERROR, IMap::Probe(loaded)->IsEmpty(result));
    EXPECT_TRUE(result);

    // The last of the four states whether the order of the map is the order
    // the entries were put in or the order they were asked for.
    AutoPtr<ILinkedHashMap> byAccess;
    EXPECT_EQ(NOERROR, CLinkedHashMap::New(2, 2.0f, true, IID_ILinkedHashMap,
            (IInterface**)&byAccess));
    ASSERT_NE(nullptr, byAccess.Get());
    EXPECT_EQ(NOERROR, IMap::Probe(byAccess)->IsEmpty(result));
    EXPECT_TRUE(result);

    // The map of the pairs of a map.
    AutoPtr<IMap> source;
    EXPECT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&source));
    for (Integer i = 0;  i < 100;  ++i) {
        EXPECT_EQ(NOERROR, source->Put(BoxInt(i), BoxInt(i * 2)));
    }
    AutoPtr<ILinkedHashMap> fromMap;
    EXPECT_EQ(NOERROR, CLinkedHashMap::New(source, IID_ILinkedHashMap,
            (IInterface**)&fromMap));
    ASSERT_NE(nullptr, fromMap.Get());
    Integer size;
    EXPECT_EQ(NOERROR, IMap::Probe(fromMap)->GetSize(size));
    EXPECT_EQ(100, size);
}

TEST(LinkedHashMapTest, TestIterationKeepsInsertionOrder)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);

    const Integer given[] = { 50, 10, 90, 30, 70, 20, 80, 40, 60, 0 };
    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(NOERROR, asMap->Put(BoxInt(given[i]), BoxInt(given[i] * 2)));
    }

    Array<Integer> met = WalkKeys(asMap);
    ASSERT_EQ(10, met.GetLength());
    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(given[i], met[i]) << "entry " << i << " is out of order";
    }

    // Putting a value to a key that is in the map already does not move it.
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(50), BoxInt(-1)));
    met = WalkKeys(asMap);
    ASSERT_EQ(10, met.GetLength());
    EXPECT_EQ(50, met[0]);

    // A key that was dropped and put in again is at the end.
    EXPECT_EQ(NOERROR, asMap->Remove(BoxInt(10)));
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(10), BoxInt(20)));
    met = WalkKeys(asMap);
    ASSERT_EQ(10, met.GetLength());
    EXPECT_EQ(10, met[9]);
}

TEST(LinkedHashMapTest, TestAccessOrderMovesEntriesToTheEnd)
{
    // The order of this map is the order its entries were asked for.
    AutoPtr<ILinkedHashMap> map;
    EXPECT_EQ(NOERROR, CLinkedHashMap::New(16, 0.75f, true,
            IID_ILinkedHashMap, (IInterface**)&map));
    AutoPtr<IMap> asMap = IMap::Probe(map);
    for (Integer i = 0;  i < 5;  ++i) {
        EXPECT_EQ(NOERROR, asMap->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(0), value));
    EXPECT_EQ(0, UnboxInt(value));

    // The entry that was asked for last is the entry that is walked last.
    Array<Integer> met = WalkKeys(asMap);
    ASSERT_EQ(5, met.GetLength());
    EXPECT_EQ(0, met[4]);
    EXPECT_EQ(1, met[0]);

    // And the one that was put in first is the one that is walked first.
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(2), value));
    met = WalkKeys(asMap);
    ASSERT_EQ(5, met.GetLength());
    EXPECT_EQ(2, met[4]);
    EXPECT_EQ(1, met[0]);
}

TEST(LinkedHashMapTest, TestGetEldest)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);

    // The eldest entry of a map that holds no entry at all is no entry.
    AutoPtr<IMapEntry> eldest;
    EXPECT_EQ(NOERROR, map->GetEldest(eldest));
    EXPECT_EQ(nullptr, eldest.Get());

    AutoPtr<IInterface> key;
    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(NOERROR, asMap->Put(BoxInt(i), BoxInt(i * 2)));
    }
    EXPECT_EQ(NOERROR, map->GetEldest(eldest));
    ASSERT_NE(nullptr, eldest.Get());
    EXPECT_EQ(NOERROR, eldest->GetKey(key));
    EXPECT_EQ(0, UnboxInt(key));

    // Once the eldest entry is dropped, the one put in after it is eldest.
    EXPECT_EQ(NOERROR, asMap->Remove(BoxInt(0)));
    EXPECT_EQ(NOERROR, map->GetEldest(eldest));
    ASSERT_NE(nullptr, eldest.Get());
    EXPECT_EQ(NOERROR, eldest->GetKey(key));
    EXPECT_EQ(1, UnboxInt(key));

    EXPECT_EQ(NOERROR, asMap->Clear());
    EXPECT_EQ(NOERROR, map->GetEldest(eldest));
    EXPECT_EQ(nullptr, eldest.Get());
}

TEST(LinkedHashMapTest, TestPutReplaceAndRemove)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);

    AutoPtr<IInterface> prev;
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(1), BoxInt(10), &prev));
    EXPECT_EQ(nullptr, prev.Get());
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(1), BoxInt(20), &prev));
    EXPECT_EQ(10, UnboxInt(prev));

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(1), value));
    EXPECT_EQ(20, UnboxInt(value));

    Boolean result;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(BoxInt(1), result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, asMap->ContainsValue(BoxInt(20), result));
    EXPECT_TRUE(result);

    AutoPtr<IInterface> removed;
    EXPECT_EQ(NOERROR, asMap->Remove(BoxInt(1), &removed));
    EXPECT_EQ(20, UnboxInt(removed));
    EXPECT_EQ(NOERROR, asMap->IsEmpty(result));
    EXPECT_TRUE(result);
}

TEST(LinkedHashMapTest, TestLargeScalePutWalkAndRemove)
{
    const Integer count = 10000;
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);

    // The map is refitted more than once while it is filled, and the walk
    // is in the order the pairs were put in all the same.
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, asMap->Put(BoxInt(i), BoxInt(i * 2)));
    }
    Integer size;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(count, size);

    Array<Integer> met = WalkKeys(asMap);
    ASSERT_EQ(count, met.GetLength());
    Long sum = 0;
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(i, met[i]) << "entry " << i << " is out of order";
        sum += i;
    }
    EXPECT_EQ(static_cast<Long>(count - 1) * count / 2, sum);

    for (Integer i = 0;  i < count;  ++i) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, asMap->Get(BoxInt(i), value));
        EXPECT_EQ(i * 2, UnboxInt(value));
    }

    // Every other pair is dropped, and the pairs that are left are still
    // walked in the order they were put in.
    for (Integer i = 0;  i < count;  i += 2) {
        EXPECT_EQ(NOERROR, asMap->Remove(BoxInt(i)));
    }
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(count / 2, size);

    met = WalkKeys(asMap);
    ASSERT_EQ(count / 2, met.GetLength());
    for (Integer i = 0;  i < count / 2;  ++i) {
        EXPECT_EQ(i * 2 + 1, met[i]) << "entry " << i << " is out of order";
    }
}
TEST(LinkedHashMapTest, TestRemoveLeavesNothingBehind)
{
    const Integer count = 10;
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, asMap->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<IInterface> prev;
    EXPECT_EQ(NOERROR, asMap->Remove(BoxInt(3), &prev));
    EXPECT_EQ(30, UnboxInt(prev));

    Integer size;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(9, size);

    Boolean contained;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(BoxInt(3), contained));
    EXPECT_FALSE(contained);

    Array<Integer> met = WalkKeys(asMap);
    ASSERT_EQ(9, met.GetLength());
    for (Integer k : met) {
        EXPECT_NE(3, k);
    }

    // Taking the same key away again changes nothing.
    prev = nullptr;
    EXPECT_EQ(NOERROR, asMap->Remove(BoxInt(3), &prev));
    EXPECT_EQ(nullptr, prev.Get());
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(9, size);

    // Every entry goes away, and the map is left empty and reusable.
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, asMap->Remove(BoxInt(i)));
    }
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty;
    EXPECT_EQ(NOERROR, asMap->IsEmpty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<IMapEntry> eldest;
    EXPECT_EQ(NOERROR, map->GetEldest(eldest));
    EXPECT_EQ(nullptr, eldest.Get());

    met = WalkKeys(asMap);
    EXPECT_EQ(0, met.GetLength());

    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(1), BoxInt(10)));
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(1, size);
    met = WalkKeys(asMap);
    ASSERT_EQ(1, met.GetLength());
    EXPECT_EQ(1, met[0]);
}
TEST(LinkedHashMapTest, TestRemoveFromTheViewsOfTheMap)
{
    const Integer count = 10;
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, asMap->Put(BoxInt(i), BoxInt(i * 10)));
    }

    // Taking a key away from the set of keys takes the pair away from the map.
    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, asMap->GetKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());
    Boolean contained;
    EXPECT_EQ(NOERROR, keys->Remove(BoxInt(4), &contained));
    EXPECT_TRUE(contained);

    Integer size;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(9, size);
    EXPECT_EQ(NOERROR, asMap->ContainsKey(BoxInt(4), contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, keys->Remove(BoxInt(4), &contained));
    EXPECT_FALSE(contained);

    // The walk of the map is in the order the pairs were put in, and the
    // pair that was taken away is not walked over.
    Array<Integer> met = WalkKeys(asMap);
    ASSERT_EQ(9, met.GetLength());
    for (Integer i = 0;  i < met.GetLength();  ++i) {
        EXPECT_EQ(i < 4 ? i : i + 1, met[i]);
    }

    // Every key of the set of keys is taken away by the iterator of the set.
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, keys->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());
    Boolean hasNext;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> key;
        EXPECT_EQ(NOERROR, it->Next(key));
        EXPECT_EQ(NOERROR, it->Remove());
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(0, size);

    AutoPtr<IMapEntry> eldest;
    EXPECT_EQ(NOERROR, map->GetEldest(eldest));
    EXPECT_EQ(nullptr, eldest.Get());
}
static AutoPtr<IMapEntry> NewEntry(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value)
{
    AutoPtr<IMapEntry> entry;
    CSimpleEntry::New(key, value, IID_IMapEntry, (IInterface**)&entry);
    return entry;
}

/**
 * The clone of the map is a map of its own: it is made of the pairs the map
 * holds, in the order the map holds them, and it is not the map it was made
 * of.
 */
TEST(LinkedHashMapTest, TestTheCloneIsAMapOfItsOwn)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, asMap.Get());

    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, asMap->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(map);
    ASSERT_NE(nullptr, cloneable.Get());

    AutoPtr<IInterface> cloned;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_ILinkedHashMap, &cloned));
    AutoPtr<IMap> clone = IMap::Probe(cloned);
    ASSERT_NE(nullptr, clone.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(3, size);

    Array<Integer> met = WalkKeys(clone);
    ASSERT_EQ(3, met.GetLength());
    EXPECT_EQ(1, met[0]);
    EXPECT_EQ(2, met[1]);
    EXPECT_EQ(3, met[2]);

    // What is put in the map after the clone was made is not put in the
    // clone: the walk of the clone is the walk of the pairs of the clone.
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(4), BoxInt(40)));
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(3, size);
    met = WalkKeys(clone);
    ASSERT_EQ(3, met.GetLength());
    EXPECT_EQ(1, met[0]);
    EXPECT_EQ(2, met[1]);
    EXPECT_EQ(3, met[2]);

    // What is dropped out of the map after the clone was made is not
    // dropped out of the clone either.
    EXPECT_EQ(NOERROR, asMap->Remove(BoxInt(1)));
    met = WalkKeys(clone);
    ASSERT_EQ(3, met.GetLength());
    EXPECT_EQ(1, met[0]);
    EXPECT_EQ(2, met[1]);
    EXPECT_EQ(3, met[2]);

    // The eldest of the clone is the eldest of the pairs of the clone.
    AutoPtr<IMapEntry> eldest;
    EXPECT_EQ(NOERROR, ILinkedHashMap::Probe(cloned.Get())->GetEldest(eldest));
    ASSERT_NE(nullptr, eldest.Get());
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, eldest->GetKey(key));
    EXPECT_EQ(1, UnboxInt(key));

    // Two maps of the same pairs are the same map, and the clone is one of
    // its own pairs.
    Boolean equal = false;
    EXPECT_EQ(NOERROR, clone->Equals(clone, equal));
    EXPECT_TRUE(equal);

    // What is put in the clone is not put in the map, and the walk of the
    // map is the walk of the pairs that were left in it.
    EXPECT_EQ(NOERROR, clone->Put(BoxInt(5), BoxInt(50)));
    Boolean contained = false;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(BoxInt(5), contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(4, size);

    met = WalkKeys(asMap);
    ASSERT_EQ(3, met.GetLength());
    EXPECT_EQ(2, met[0]);
    EXPECT_EQ(3, met[1]);
    EXPECT_EQ(4, met[2]);
}

/**
 * A pair is dropped out of the set of the pairs only with the value it
 * holds, and what is not a pair at all is not dropped out of it.
 */
TEST(LinkedHashMapTest, TestAPairIsDroppedOutOfTheSetOfThePairs)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, asMap.Get());

    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(1), BoxInt(10)));
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(2), BoxInt(20)));

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, asMap->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    AutoPtr<IMapEntry> held = NewEntry(BoxInt(1), BoxInt(10));
    Boolean contained = false;
    EXPECT_EQ(NOERROR, entries->Contains(held, contained));
    EXPECT_TRUE(contained);

    // A pair of another value than the one the key holds is not a pair of
    // the map, and nothing is dropped for it.
    AutoPtr<IMapEntry> other = NewEntry(BoxInt(1), BoxInt(-1));
    Boolean modified = true;
    EXPECT_EQ(NOERROR, entries->Remove(other, &modified));
    EXPECT_FALSE(modified);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(2, size);

    // The pair of the value the key holds is dropped, and the key is not
    // in the map any more.
    EXPECT_EQ(NOERROR, entries->Remove(held, &modified));
    EXPECT_TRUE(modified);
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(1, size);

    EXPECT_EQ(NOERROR, asMap->ContainsKey(BoxInt(1), contained));
    EXPECT_FALSE(contained);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(2), value));
    EXPECT_EQ(20, UnboxInt(value));

    // What is not a pair at all is not dropped, and it does not take the
    // pair of the same key out of the map with it.
    EXPECT_EQ(NOERROR, entries->Remove(BoxInt(2), &modified));
    EXPECT_FALSE(modified);
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, asMap->ContainsKey(BoxInt(2), contained));
    EXPECT_TRUE(contained);
}

/**
 * A walk of the map hands back what the map holds, in the order it holds
 * it, and it is told of the end of it: it hands back nothing more, and it
 * takes out what it has handed back and nothing else.
 */
TEST(LinkedHashMapTest, TestTheWalkHandsBackWhatTheMapHoldsAndNoMore)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, asMap.Get());

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, asMap->GetKeySet(keys));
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

    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, asMap->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, keys->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    // Nothing has been handed back yet, so there is nothing to take out.
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    // The keys are handed back in the order they were put in.
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    Integer walked = 0;
    while (hasNext) {
        AutoPtr<IInterface> key;
        EXPECT_EQ(NOERROR, it->Next(key));
        EXPECT_EQ(++walked, UnboxInt(key));
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(3, walked);

    // The end of the walk is told of: there is no more to hand back.
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));

    // What was handed back last is taken out, and taking it out a second
    // time is not a thing that can be done.
    EXPECT_EQ(NOERROR, it->Remove());
    Integer size = -1;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(2, size);
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    // A pair put in while the walk is walked is told of by the walk.
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(4), BoxInt(40)));

    AutoPtr<IIterator> another;
    EXPECT_EQ(NOERROR, keys->GetIterator(another));
    ASSERT_NE(nullptr, another.Get());
    EXPECT_EQ(NOERROR, another->Next(obj));
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(5), BoxInt(50)));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            another->Next(obj));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            another->Remove());
}

/**
 * A key of nothing and a value of nothing are put in the map like any other
 * pair: the key of nothing is one key of its own, and finding a pair of a
 * value of nothing is not the same as finding no pair at all.
 */
TEST(LinkedHashMapTest, TestAKeyOfNothingAndAValueOfNothingArePutIn)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, asMap.Get());

    EXPECT_EQ(NOERROR, asMap->Put(nullptr, BoxInt(0)));
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(1), nullptr));

    Integer size = -1;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(nullptr, contained));
    EXPECT_TRUE(contained);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, asMap->Get(nullptr, value));
    EXPECT_EQ(0, UnboxInt(value));

    value = BoxInt(-1);
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(1), value));
    EXPECT_EQ(nullptr, value.Get());

    // A value of nothing is a value of the map, and it is found by it.
    EXPECT_EQ(NOERROR, asMap->ContainsValue(nullptr, contained));
    EXPECT_TRUE(contained);

    // The pairs are walked in the order they were put in, and the key of
    // nothing is walked in its turn.
    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, asMap->GetKeySet(keys));
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, keys->GetIterator(it));
    AutoPtr<IInterface> first;
    EXPECT_EQ(NOERROR, it->Next(first));
    EXPECT_EQ(nullptr, first.Get());
    AutoPtr<IInterface> second;
    EXPECT_EQ(NOERROR, it->Next(second));
    EXPECT_EQ(1, UnboxInt(second));

    // The key of nothing is dropped like any other key, and the value of
    // nothing is still a value of the map.
    EXPECT_EQ(NOERROR, asMap->Remove(nullptr));
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, asMap->ContainsValue(nullptr, contained));
    EXPECT_TRUE(contained);

    EXPECT_EQ(NOERROR, asMap->Remove(BoxInt(1)));
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, asMap->ContainsValue(nullptr, contained));
    EXPECT_FALSE(contained);
}

/**
 * Every pair of another map is made a pair of this one: a pair this map has
 * already takes the value of the other one and keeps the place it has, and
 * a pair it has not is put in at the end.
 */
TEST(LinkedHashMapTest, TestEverythingIsPutInFromAnotherMap)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, asMap.Get());

    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(1), BoxInt(10)));
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(2), BoxInt(20)));

    AutoPtr<IMap> source;
    EXPECT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&source));
    ASSERT_NE(nullptr, source.Get());
    EXPECT_EQ(NOERROR, source->Put(BoxInt(2), BoxInt(200)));
    EXPECT_EQ(NOERROR, source->Put(BoxInt(3), BoxInt(30)));

    EXPECT_EQ(NOERROR, asMap->PutAll(source));

    Integer size = -1;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(3, size);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(1), value));
    EXPECT_EQ(10, UnboxInt(value));
    value = nullptr;
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(2), value));
    EXPECT_EQ(200, UnboxInt(value));
    value = nullptr;
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(3), value));
    EXPECT_EQ(30, UnboxInt(value));

    // The pair that was in the map already keeps the place it has, and the
    // one that was not is put in at the end.
    Array<Integer> met = WalkKeys(asMap);
    ASSERT_EQ(3, met.GetLength());
    EXPECT_EQ(1, met[0]);
    EXPECT_EQ(2, met[1]);
    EXPECT_EQ(3, met[2]);

    // A map that is not there is not one to put the pairs of.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, asMap->PutAll(nullptr));

    // The pairs of a map of none are put in, and nothing is put in with
    // them.
    AutoPtr<IMap> none;
    EXPECT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&none));
    EXPECT_EQ(NOERROR, asMap->PutAll(none));
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(3, size);
}

/**
 * A value is put in only when the key is not there yet, and the value the
 * caller is answered with is the one the key maps to afterwards. Putting a
 * pair in again does not move the pair that is in the map.
 */
TEST(LinkedHashMapTest, TestAValueIsPutInOnlyWhenItIsNotThere)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, asMap.Get());

    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(1), BoxInt(10)));
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(2), BoxInt(20)));

    AutoPtr<IInterface> prev;
    EXPECT_EQ(NOERROR, asMap->PutIfAbsent(BoxInt(1), BoxInt(100), &prev));
    EXPECT_EQ(10, UnboxInt(prev));

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(1), value));
    EXPECT_EQ(10, UnboxInt(value));

    prev = nullptr;
    EXPECT_EQ(NOERROR, asMap->PutIfAbsent(BoxInt(3), BoxInt(30), &prev));
    EXPECT_EQ(nullptr, prev.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(3, size);

    // The pair that is in the map already keeps the place it has: putting
    // a value to its key again does not move it to the end.
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(1), BoxInt(111)));
    Array<Integer> met = WalkKeys(asMap);
    ASSERT_EQ(3, met.GetLength());
    EXPECT_EQ(1, met[0]);
    EXPECT_EQ(2, met[1]);
    EXPECT_EQ(3, met[2]);

    value = nullptr;
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(1), value));
    EXPECT_EQ(111, UnboxInt(value));
}

/**
 * The map is described in words: the pairs of it are named one after
 * another, in the order it holds them.
 */
TEST(LinkedHashMapTest, TestTheMapIsDescribed)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, asMap.Get());

    AutoPtr<IObject> object = IObject::Probe(map);
    ASSERT_NE(nullptr, object.Get());

    String desc;
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("{}", desc.string());

    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(1), BoxInt(10)));
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("{1=10}", desc.string());

    // The pairs are named in the order they were put in, and not in the
    // order of the numbers of the keys.
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(3), BoxInt(30)));
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(2), BoxInt(20)));
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("{1=10, 3=30, 2=20}", desc.string());
}

/**
 * Two maps of the same pairs are the same map, whatever order the pairs
 * were put in, and they answer the same hash: the walk of each of them is
 * in the order its own pairs were put in all the same.
 */
TEST(LinkedHashMapTest, TestTwoMapsOfTheSamePairsAreEqual)
{
    AutoPtr<ILinkedHashMap> one = NewLinkedHashMap();
    AutoPtr<ILinkedHashMap> two = NewLinkedHashMap();
    AutoPtr<IMap> first = IMap::Probe(one);
    AutoPtr<IMap> second = IMap::Probe(two);
    ASSERT_NE(nullptr, first.Get());
    ASSERT_NE(nullptr, second.Get());

    EXPECT_EQ(NOERROR, first->Put(BoxInt(1), BoxInt(10)));
    EXPECT_EQ(NOERROR, first->Put(BoxInt(2), BoxInt(20)));
    EXPECT_EQ(NOERROR, first->Put(BoxInt(3), BoxInt(30)));

    // The same pairs, put in the other order.
    EXPECT_EQ(NOERROR, second->Put(BoxInt(3), BoxInt(30)));
    EXPECT_EQ(NOERROR, second->Put(BoxInt(1), BoxInt(10)));
    EXPECT_EQ(NOERROR, second->Put(BoxInt(2), BoxInt(20)));

    Boolean equal = false;
    EXPECT_EQ(NOERROR, first->Equals(second, equal));
    EXPECT_TRUE(equal);
    EXPECT_EQ(NOERROR, second->Equals(first, equal));
    EXPECT_TRUE(equal);

    Long hash = 0, otherHash = 0;
    EXPECT_EQ(NOERROR, first->GetHashCode(hash));
    EXPECT_EQ(NOERROR, second->GetHashCode(otherHash));
    EXPECT_EQ(hash, otherHash);

    // Each of the two is walked in the order its own pairs were put in.
    Array<Integer> met = WalkKeys(first);
    ASSERT_EQ(3, met.GetLength());
    EXPECT_EQ(1, met[0]);
    EXPECT_EQ(2, met[1]);
    EXPECT_EQ(3, met[2]);

    met = WalkKeys(second);
    ASSERT_EQ(3, met.GetLength());
    EXPECT_EQ(3, met[0]);
    EXPECT_EQ(1, met[1]);
    EXPECT_EQ(2, met[2]);

    // A map of another value, and a map of fewer pairs, are not this map.
    AutoPtr<ILinkedHashMap> other = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(other);
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(1), BoxInt(-10)));
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(2), BoxInt(20)));
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(3), BoxInt(30)));
    EXPECT_EQ(NOERROR, first->Equals(asMap, equal));
    EXPECT_FALSE(equal);

    AutoPtr<ILinkedHashMap> fewer = NewLinkedHashMap();
    AutoPtr<IMap> fewerMap = IMap::Probe(fewer);
    EXPECT_EQ(NOERROR, fewerMap->Put(BoxInt(1), BoxInt(10)));
    EXPECT_EQ(NOERROR, first->Equals(fewerMap, equal));
    EXPECT_FALSE(equal);

    // It is equal to itself, and its hash does not change.
    EXPECT_EQ(NOERROR, first->Equals(first, equal));
    EXPECT_TRUE(equal);
    Long again = 0;
    EXPECT_EQ(NOERROR, first->GetHashCode(again));
    EXPECT_EQ(hash, again);
}

/**
 * The order of a map that was told to keep the order its pairs were asked
 * for is the order they were asked for: a pair is asked for by being given
 * a value again as well as by being read, and one that is asked about
 * without being found is not moved at all.
 */
TEST(LinkedHashMapTest, TestThePairsAreAskedForAndWalkedInThatOrder)
{
    AutoPtr<ILinkedHashMap> map;
    EXPECT_EQ(NOERROR, CLinkedHashMap::New(16, 0.75f, true,
            IID_ILinkedHashMap, (IInterface**)&map));
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, asMap.Get());

    for (Integer i = 0;  i < 5;  ++i) {
        EXPECT_EQ(NOERROR, asMap->Put(BoxInt(i), BoxInt(i * 10)));
    }

    // A pair that is asked about without being found is not moved, and
    // neither is one that is only asked whether it is there.
    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(99), value));
    EXPECT_EQ(nullptr, value.Get());

    Boolean contained = false;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(BoxInt(1), contained));
    EXPECT_TRUE(contained);

    Array<Integer> met = WalkKeys(asMap);
    ASSERT_EQ(5, met.GetLength());
    for (Integer i = 0;  i < 5;  ++i) {
        EXPECT_EQ(i, met[i]) << "entry " << i << " is out of order";
    }

    // A pair that is given a value again is asked for, and it is walked
    // last of all.
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(0), BoxInt(-1)));
    met = WalkKeys(asMap);
    ASSERT_EQ(5, met.GetLength());
    EXPECT_EQ(1, met[0]);
    EXPECT_EQ(2, met[1]);
    EXPECT_EQ(3, met[2]);
    EXPECT_EQ(4, met[3]);
    EXPECT_EQ(0, met[4]);

    // The eldest pair is the one that was asked for least recently.
    AutoPtr<IMapEntry> eldest;
    EXPECT_EQ(NOERROR, map->GetEldest(eldest));
    ASSERT_NE(nullptr, eldest.Get());
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, eldest->GetKey(key));
    EXPECT_EQ(1, UnboxInt(key));

    // A pair that is asked for is asked for again and again: it is walked
    // last every time.
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(3), value));
    EXPECT_EQ(30, UnboxInt(value));
    met = WalkKeys(asMap);
    ASSERT_EQ(5, met.GetLength());
    EXPECT_EQ(3, met[4]);
}


//-----------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/LinkedHashMapTest.java
//
// Each one says which Android test method it came from.
//-----------------------------------------------------------------------------

/**
 * Android LinkedHashMapTest.test_getLjava_lang_Object,
 * test_putLjava_lang_ObjectLjava_lang_Object and
 * test_containsKeyLjava_lang_Object: a key that is nothing and a key that is
 * the number zero are two keys, and they stand next to each other - both of
 * them are asked for by the same hash.
 */
TEST(LinkedHashMapTest, AKeyOfNothingAndAKeyOfZeroAreToldApart)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, map.Get());

    EXPECT_EQ(NOERROR, asMap->Put(nullptr, BoxInt(100)));
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(0), BoxInt(200)));

    Integer size = -1;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    ASSERT_EQ(2, size);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, asMap->Get(nullptr, value));
    EXPECT_EQ(100, UnboxInt(value)) << "asked for the key that is nothing";
    value = nullptr;
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(0), value));
    EXPECT_EQ(200, UnboxInt(value)) << "asked for the key that is zero";

    Boolean holds = false;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(nullptr, holds));
    EXPECT_TRUE(holds);
    EXPECT_EQ(NOERROR, asMap->ContainsKey(BoxInt(0), holds));
    EXPECT_TRUE(holds);

    // Taking the zero out leaves the nothing standing.
    AutoPtr<IInterface> takenOut;
    EXPECT_EQ(NOERROR, asMap->Remove(BoxInt(0), &takenOut));
    EXPECT_EQ(200, UnboxInt(takenOut));
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, asMap->ContainsKey(nullptr, holds));
    EXPECT_TRUE(holds);
    EXPECT_EQ(NOERROR, asMap->ContainsKey(BoxInt(0), holds));
    EXPECT_FALSE(holds);
}

/**
 * Android LinkedHashMapTest.test_entrySetRemove: a pair is dropped out of the
 * set of the pairs by another pair that is alike, and a pair whose key is
 * nothing is one that can be dropped that way.
 */
TEST(LinkedHashMapTest, APairWhoseKeyIsNothingIsDroppedOutOfTheSetOfPairs)
{
    AutoPtr<ILinkedHashMap> map = NewLinkedHashMap();
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, map.Get());

    EXPECT_EQ(NOERROR, asMap->Put(nullptr, BoxInt(1)));
    EXPECT_EQ(NOERROR, asMap->Put(BoxInt(2), BoxInt(3)));

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, asMap->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    Boolean dropped = false;
    EXPECT_EQ(NOERROR, entries->Remove(NewEntry(nullptr, BoxInt(1)),
            &dropped));
    EXPECT_TRUE(dropped) << "the pair that is alike was not dropped";

    Integer size = -1;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(1, size);

    // A pair that is not alike - the same key, another value - drops nothing.
    EXPECT_EQ(NOERROR, entries->Remove(NewEntry(nullptr, BoxInt(99)),
            &dropped));
    EXPECT_FALSE(dropped);
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(1, size);

    Boolean holds = false;
    EXPECT_EQ(NOERROR, asMap->ContainsKey(BoxInt(2), holds));
    EXPECT_TRUE(holds);
    EXPECT_EQ(NOERROR, asMap->ContainsKey(nullptr, holds));
    EXPECT_FALSE(holds);
}

/**
 * Android LinkedHashMapTest.test_ordered_entrySet: reading pairs out of a map
 * that keeps them in the order they were last asked for does not break a walk
 * that is already under way - the walk goes on over the pairs in the order
 * they stand then, which need not be the order they stood when it began.
 */
/**
 * Android LinkedHashMapTest.test_ordered_entrySet: a hundred pairs are walked
 * in the order they were put in; then the even ones are read out, which in a
 * map that keeps the order of reading moves them behind the others; and the
 * walk taken after that hands back the odd ones first and the even ones
 * behind them.
 *
 * What it does not do is read while a walk is under way: reading moves pairs,
 * and a walk that is under way is broken by it - here as in Java, where
 * afterNodeAccess says ++modCount too. That is what a map that keeps the order
 * of reading is, not a defect.
 */
TEST(LinkedHashMapTest, ThePairsAreWalkedInTheOrderTheyWereLastAskedFor)
{
    const Integer NUMBER = 100;

    AutoPtr<ILinkedHashMap> map;
    EXPECT_EQ(NOERROR, CLinkedHashMap::New(200, 0.75f, true,
            IID_ILinkedHashMap, (IInterface**)&map));
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, map.Get());

    for (Integer i = 0; i < NUMBER; i++) {
        EXPECT_EQ(NOERROR, asMap->Put(BoxInt(i), BoxInt(i)));
    }

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, asMap->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    Integer size = -1, walked = -1;
    EXPECT_EQ(NOERROR, asMap->GetSize(size));
    EXPECT_EQ(NOERROR, entries->GetSize(walked));
    EXPECT_EQ(size, walked);

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, entries->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    for (Integer i = 0; hasNext; i++) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry.Get());
        AutoPtr<IInterface> key;
        EXPECT_EQ(NOERROR, entry->GetKey(key));
        EXPECT_EQ(i, UnboxInt(key)) << "walked " << i;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }

    // Reading the even ones moves them behind the others.
    for (Integer i = 0; i < NUMBER; i += 2) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, asMap->Get(BoxInt(i), value));
        EXPECT_EQ(i, UnboxInt(value));
    }

    // A walk taken after that: the odd ones, then the even ones.
    AutoPtr<ISet> entriesAgain;
    EXPECT_EQ(NOERROR, asMap->GetEntrySet(entriesAgain));
    ASSERT_NE(nullptr, entriesAgain.Get());

    AutoPtr<IIterator> walk;
    EXPECT_EQ(NOERROR, entriesAgain->GetIterator(walk));
    ASSERT_NE(nullptr, walk.Get());

    EXPECT_EQ(NOERROR, walk->HasNext(hasNext));
    for (Integer i = 1; i < NUMBER && hasNext; i += 2) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, walk->Next(obj));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry.Get());
        AutoPtr<IInterface> key;
        EXPECT_EQ(NOERROR, entry->GetKey(key));
        EXPECT_EQ(i, UnboxInt(key)) << "the odd ones, at " << i;
        EXPECT_EQ(NOERROR, walk->HasNext(hasNext));
    }
    for (Integer i = 0; i < NUMBER && hasNext; i += 2) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, walk->Next(obj));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry.Get());
        AutoPtr<IInterface> key;
        EXPECT_EQ(NOERROR, entry->GetKey(key));
        EXPECT_EQ(i, UnboxInt(key)) << "the even ones, at " << i;
        EXPECT_EQ(NOERROR, walk->HasNext(hasNext));
    }
    EXPECT_FALSE(hasNext) << "there were pairs left to walk";
}

TEST(LinkedHashMapTest, TheCloneOfAMapThatKeepsTheOrderOfReadingKeepsItsOwn)
{
    AutoPtr<ILinkedHashMap> map;
    EXPECT_EQ(NOERROR, CLinkedHashMap::New(10, 0.75f, true,
            IID_ILinkedHashMap, (IInterface**)&map));
    AutoPtr<IMap> asMap = IMap::Probe(map);
    ASSERT_NE(nullptr, map.Get());

    for (Integer i = 0; i < 5; i++) {
        EXPECT_EQ(NOERROR, asMap->Put(BoxInt(i), BoxInt(i * 10)));
    }

    // Reading the first pair moves it to the end.
    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(0), value));
    Array<Integer> met = WalkKeys(asMap);
    ASSERT_EQ(5, met.GetLength());
    EXPECT_EQ(0, met[4]);

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(map);
    ASSERT_NE(nullptr, cloneable.Get());

    AutoPtr<IInterface> made;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_ILinkedHashMap, &made));
    AutoPtr<ILinkedHashMap> clone = ILinkedHashMap::Probe(made);
    AutoPtr<IMap> asClone = IMap::Probe(clone);
    ASSERT_NE(nullptr, clone.Get());
    EXPECT_NE(clone.Get(), map.Get());

    Array<Integer> metInTheClone = WalkKeys(asClone);
    ASSERT_EQ(5, metInTheClone.GetLength());
    for (Integer i = 0; i < 5; i++) {
        EXPECT_EQ(met[i], metInTheClone[i]) << "index: " << i;
    }

    // What is read out of the map afterwards moves pairs in the map alone.
    EXPECT_EQ(NOERROR, asMap->Get(BoxInt(1), value));
    met = WalkKeys(asMap);
    ASSERT_EQ(5, met.GetLength());
    EXPECT_EQ(1, met[4]);

    metInTheClone = WalkKeys(asClone);
    ASSERT_EQ(5, metInTheClone.GetLength());
    EXPECT_EQ(0, metInTheClone[4])
            << "a pair moved in the clone though nothing was read out of it";
    EXPECT_EQ(1, metInTheClone[0]);

    // And the other way round.
    EXPECT_EQ(NOERROR, asClone->Get(BoxInt(2), value));
    metInTheClone = WalkKeys(asClone);
    ASSERT_EQ(5, metInTheClone.GetLength());
    EXPECT_EQ(2, metInTheClone[4]);
    met = WalkKeys(asMap);
    ASSERT_EQ(5, met.GetLength());
    EXPECT_EQ(1, met[4]);
}
