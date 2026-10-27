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
#include "como.util.CArrayList.h"
#include "como.util.ICollection.h"
#include "como.util.IHashMap.h"
#include <limits>
#include <cstdlib>
#include <comoobj.h>
#include "como.util.ILinkedHashMap.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include <como/util/LinkedHashMap.h>
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICloneable;
using como::core::IInteger;
using como::util::CHashMap;
using como::util::CLinkedHashMap;
using como::util::CSimpleEntry;
using como::util::CArrayList;
using como::util::ICollection;
using como::util::IHashMap;
using como::util::IID_ICollection;
using como::util::IID_IHashMap;
using como::util::IID_ILinkedHashMap;
using como::util::IID_IMap;
using como::util::IID_IMapEntry;
using como::util::IIterator;
using como::util::ILinkedHashMap;
using como::util::LinkedHashMap;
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

static const struct {
    const char* spec;
    const char* ask;
    const char* answer;
} LHM_ROWS[] = {
    { "new", "str", "{}" },
    { "new", "size", "0" },
    { "new", "empty", "true" },
    { "new", "hash", "0" },
    { "new", "eldest", "~" },
    { "new", "it", "" },
    { "new", "kits", "" },
    { "new", "vis", "" },
    { "new", "es", "[]" },
    { "new", "ks", "[]" },
    { "new", "vs", "[]" },
    { "new", "eqself", "true" },
    { "new", "has:0", "false" },
    { "new", "has:1", "false" },
    { "new", "has:2", "false" },
    { "new", "has:3", "false" },
    { "new", "has:4", "false" },
    { "new", "has:5", "false" },
    { "new", "has:9", "false" },
    { "new", "has:16", "false" },
    { "new", "has:17", "false" },
    { "new", "has:-1", "false" },
    { "new", "has:-2", "false" },
    { "new", "has:1000000", "false" },
    { "new", "hasv:0", "false" },
    { "new", "hasv:10", "false" },
    { "new", "hasv:20", "false" },
    { "new", "hasv:30", "false" },
    { "new", "hasv:100", "false" },
    { "new", "hasv:101", "false" },
    { "new", "hasv:9", "false" },
    { "new", "hasv:~", "false" },
    { "new", "hasv:5", "false" },
    { "new", "cal:1,2", "false" },
    { "new", "cal:1,9", "false" },
    { "new", "cal:", "true" },
    { "new", "cal:~", "!NullPointerException" },
    { "new", "cal:1,2,3", "false" },
    { "new", "do:a:1=10", "~" },
    { "new", "do:a:1=10#after", "1=10 / 1=10" },
    { "new", "do:a:9=90", "~" },
    { "new", "do:a:9=90#after", "9=90 / 9=90" },
    { "new", "do:a:1=99", "~" },
    { "new", "do:a:1=99#after", "1=99 / 1=99" },
    { "new", "do:rm:1", "~" },
    { "new", "do:rm:1#after", " / ~" },
    { "new", "do:rm:9", "~" },
    { "new", "do:rm:9#after", " / ~" },
    { "new", "do:rm:~", "~" },
    { "new", "do:rm:~#after", " / ~" },
    { "new", "do:get:1", "~" },
    { "new", "do:get:1#after", " / ~" },
    { "new", "do:get:2", "~" },
    { "new", "do:get:2#after", " / ~" },
    { "new", "do:get:9", "~" },
    { "new", "do:get:9#after", " / ~" },
    { "new", "do:get:~", "~" },
    { "new", "do:get:~#after", " / ~" },
    { "new", "do:has:1", "false" },
    { "new", "do:has:1#after", " / ~" },
    { "new", "do:has:2", "false" },
    { "new", "do:has:2#after", " / ~" },
    { "new", "do:has:9", "false" },
    { "new", "do:has:9#after", " / ~" },
    { "new", "do:ar:1=10,2=20", "done" },
    { "new", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "new", "do:ar:~", "!NullPointerException" },
    { "new", "do:ar:~#after", "!NullPointerException" },
    { "new", "do:ar:3=30,1=11", "done" },
    { "new", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "new", "do:pia:1=20", "~" },
    { "new", "do:pia:1=20#after", "1=20 / 1=20" },
    { "new", "do:pia:5=50", "~" },
    { "new", "do:pia:5=50#after", "5=50 / 5=50" },
    { "new", "do:rmal:1", "false" },
    { "new", "do:rmal:1#after", " / ~" },
    { "new", "do:rmal:~", "!NullPointerException" },
    { "new", "do:rmal:~#after", "!NullPointerException" },
    { "new", "do:ral:1", "false" },
    { "new", "do:ral:1#after", " / ~" },
    { "new", "do:ral:~", "!NullPointerException" },
    { "new", "do:ral:~#after", "!NullPointerException" },
    { "new", "do:cl", "done" },
    { "new", "do:cl#after", " / ~" },
    { "newc:0", "str", "{}" },
    { "newc:0", "size", "0" },
    { "newc:0", "empty", "true" },
    { "newc:0", "hash", "0" },
    { "newc:0", "eldest", "~" },
    { "newc:0", "it", "" },
    { "newc:0", "kits", "" },
    { "newc:0", "vis", "" },
    { "newc:0", "es", "[]" },
    { "newc:0", "ks", "[]" },
    { "newc:0", "vs", "[]" },
    { "newc:0", "eqself", "true" },
    { "newc:0", "has:0", "false" },
    { "newc:0", "has:1", "false" },
    { "newc:0", "has:2", "false" },
    { "newc:0", "has:3", "false" },
    { "newc:0", "has:4", "false" },
    { "newc:0", "has:5", "false" },
    { "newc:0", "has:9", "false" },
    { "newc:0", "has:16", "false" },
    { "newc:0", "has:17", "false" },
    { "newc:0", "has:-1", "false" },
    { "newc:0", "has:-2", "false" },
    { "newc:0", "has:1000000", "false" },
    { "newc:0", "hasv:0", "false" },
    { "newc:0", "hasv:10", "false" },
    { "newc:0", "hasv:20", "false" },
    { "newc:0", "hasv:30", "false" },
    { "newc:0", "hasv:100", "false" },
    { "newc:0", "hasv:101", "false" },
    { "newc:0", "hasv:9", "false" },
    { "newc:0", "hasv:~", "false" },
    { "newc:0", "hasv:5", "false" },
    { "newc:0", "cal:1,2", "false" },
    { "newc:0", "cal:1,9", "false" },
    { "newc:0", "cal:", "true" },
    { "newc:0", "cal:~", "!NullPointerException" },
    { "newc:0", "cal:1,2,3", "false" },
    { "newc:0", "do:a:1=10", "~" },
    { "newc:0", "do:a:1=10#after", "1=10 / 1=10" },
    { "newc:0", "do:a:9=90", "~" },
    { "newc:0", "do:a:9=90#after", "9=90 / 9=90" },
    { "newc:0", "do:a:1=99", "~" },
    { "newc:0", "do:a:1=99#after", "1=99 / 1=99" },
    { "newc:0", "do:rm:1", "~" },
    { "newc:0", "do:rm:1#after", " / ~" },
    { "newc:0", "do:rm:9", "~" },
    { "newc:0", "do:rm:9#after", " / ~" },
    { "newc:0", "do:rm:~", "~" },
    { "newc:0", "do:rm:~#after", " / ~" },
    { "newc:0", "do:get:1", "~" },
    { "newc:0", "do:get:1#after", " / ~" },
    { "newc:0", "do:get:2", "~" },
    { "newc:0", "do:get:2#after", " / ~" },
    { "newc:0", "do:get:9", "~" },
    { "newc:0", "do:get:9#after", " / ~" },
    { "newc:0", "do:get:~", "~" },
    { "newc:0", "do:get:~#after", " / ~" },
    { "newc:0", "do:has:1", "false" },
    { "newc:0", "do:has:1#after", " / ~" },
    { "newc:0", "do:has:2", "false" },
    { "newc:0", "do:has:2#after", " / ~" },
    { "newc:0", "do:has:9", "false" },
    { "newc:0", "do:has:9#after", " / ~" },
    { "newc:0", "do:ar:1=10,2=20", "done" },
    { "newc:0", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "newc:0", "do:ar:~", "!NullPointerException" },
    { "newc:0", "do:ar:~#after", "!NullPointerException" },
    { "newc:0", "do:ar:3=30,1=11", "done" },
    { "newc:0", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "newc:0", "do:pia:1=20", "~" },
    { "newc:0", "do:pia:1=20#after", "1=20 / 1=20" },
    { "newc:0", "do:pia:5=50", "~" },
    { "newc:0", "do:pia:5=50#after", "5=50 / 5=50" },
    { "newc:0", "do:rmal:1", "false" },
    { "newc:0", "do:rmal:1#after", " / ~" },
    { "newc:0", "do:rmal:~", "!NullPointerException" },
    { "newc:0", "do:rmal:~#after", "!NullPointerException" },
    { "newc:0", "do:ral:1", "false" },
    { "newc:0", "do:ral:1#after", " / ~" },
    { "newc:0", "do:ral:~", "!NullPointerException" },
    { "newc:0", "do:ral:~#after", "!NullPointerException" },
    { "newc:0", "do:cl", "done" },
    { "newc:0", "do:cl#after", " / ~" },
    { "newc:1", "str", "{}" },
    { "newc:1", "size", "0" },
    { "newc:1", "empty", "true" },
    { "newc:1", "hash", "0" },
    { "newc:1", "eldest", "~" },
    { "newc:1", "it", "" },
    { "newc:1", "kits", "" },
    { "newc:1", "vis", "" },
    { "newc:1", "es", "[]" },
    { "newc:1", "ks", "[]" },
    { "newc:1", "vs", "[]" },
    { "newc:1", "eqself", "true" },
    { "newc:1", "has:0", "false" },
    { "newc:1", "has:1", "false" },
    { "newc:1", "has:2", "false" },
    { "newc:1", "has:3", "false" },
    { "newc:1", "has:4", "false" },
    { "newc:1", "has:5", "false" },
    { "newc:1", "has:9", "false" },
    { "newc:1", "has:16", "false" },
    { "newc:1", "has:17", "false" },
    { "newc:1", "has:-1", "false" },
    { "newc:1", "has:-2", "false" },
    { "newc:1", "has:1000000", "false" },
    { "newc:1", "hasv:0", "false" },
    { "newc:1", "hasv:10", "false" },
    { "newc:1", "hasv:20", "false" },
    { "newc:1", "hasv:30", "false" },
    { "newc:1", "hasv:100", "false" },
    { "newc:1", "hasv:101", "false" },
    { "newc:1", "hasv:9", "false" },
    { "newc:1", "hasv:~", "false" },
    { "newc:1", "hasv:5", "false" },
    { "newc:1", "cal:1,2", "false" },
    { "newc:1", "cal:1,9", "false" },
    { "newc:1", "cal:", "true" },
    { "newc:1", "cal:~", "!NullPointerException" },
    { "newc:1", "cal:1,2,3", "false" },
    { "newc:1", "do:a:1=10", "~" },
    { "newc:1", "do:a:1=10#after", "1=10 / 1=10" },
    { "newc:1", "do:a:9=90", "~" },
    { "newc:1", "do:a:9=90#after", "9=90 / 9=90" },
    { "newc:1", "do:a:1=99", "~" },
    { "newc:1", "do:a:1=99#after", "1=99 / 1=99" },
    { "newc:1", "do:rm:1", "~" },
    { "newc:1", "do:rm:1#after", " / ~" },
    { "newc:1", "do:rm:9", "~" },
    { "newc:1", "do:rm:9#after", " / ~" },
    { "newc:1", "do:rm:~", "~" },
    { "newc:1", "do:rm:~#after", " / ~" },
    { "newc:1", "do:get:1", "~" },
    { "newc:1", "do:get:1#after", " / ~" },
    { "newc:1", "do:get:2", "~" },
    { "newc:1", "do:get:2#after", " / ~" },
    { "newc:1", "do:get:9", "~" },
    { "newc:1", "do:get:9#after", " / ~" },
    { "newc:1", "do:get:~", "~" },
    { "newc:1", "do:get:~#after", " / ~" },
    { "newc:1", "do:has:1", "false" },
    { "newc:1", "do:has:1#after", " / ~" },
    { "newc:1", "do:has:2", "false" },
    { "newc:1", "do:has:2#after", " / ~" },
    { "newc:1", "do:has:9", "false" },
    { "newc:1", "do:has:9#after", " / ~" },
    { "newc:1", "do:ar:1=10,2=20", "done" },
    { "newc:1", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "newc:1", "do:ar:~", "!NullPointerException" },
    { "newc:1", "do:ar:~#after", "!NullPointerException" },
    { "newc:1", "do:ar:3=30,1=11", "done" },
    { "newc:1", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "newc:1", "do:pia:1=20", "~" },
    { "newc:1", "do:pia:1=20#after", "1=20 / 1=20" },
    { "newc:1", "do:pia:5=50", "~" },
    { "newc:1", "do:pia:5=50#after", "5=50 / 5=50" },
    { "newc:1", "do:rmal:1", "false" },
    { "newc:1", "do:rmal:1#after", " / ~" },
    { "newc:1", "do:rmal:~", "!NullPointerException" },
    { "newc:1", "do:rmal:~#after", "!NullPointerException" },
    { "newc:1", "do:ral:1", "false" },
    { "newc:1", "do:ral:1#after", " / ~" },
    { "newc:1", "do:ral:~", "!NullPointerException" },
    { "newc:1", "do:ral:~#after", "!NullPointerException" },
    { "newc:1", "do:cl", "done" },
    { "newc:1", "do:cl#after", " / ~" },
    { "newc:16", "str", "{}" },
    { "newc:16", "size", "0" },
    { "newc:16", "empty", "true" },
    { "newc:16", "hash", "0" },
    { "newc:16", "eldest", "~" },
    { "newc:16", "it", "" },
    { "newc:16", "kits", "" },
    { "newc:16", "vis", "" },
    { "newc:16", "es", "[]" },
    { "newc:16", "ks", "[]" },
    { "newc:16", "vs", "[]" },
    { "newc:16", "eqself", "true" },
    { "newc:16", "has:0", "false" },
    { "newc:16", "has:1", "false" },
    { "newc:16", "has:2", "false" },
    { "newc:16", "has:3", "false" },
    { "newc:16", "has:4", "false" },
    { "newc:16", "has:5", "false" },
    { "newc:16", "has:9", "false" },
    { "newc:16", "has:16", "false" },
    { "newc:16", "has:17", "false" },
    { "newc:16", "has:-1", "false" },
    { "newc:16", "has:-2", "false" },
    { "newc:16", "has:1000000", "false" },
    { "newc:16", "hasv:0", "false" },
    { "newc:16", "hasv:10", "false" },
    { "newc:16", "hasv:20", "false" },
    { "newc:16", "hasv:30", "false" },
    { "newc:16", "hasv:100", "false" },
    { "newc:16", "hasv:101", "false" },
    { "newc:16", "hasv:9", "false" },
    { "newc:16", "hasv:~", "false" },
    { "newc:16", "hasv:5", "false" },
    { "newc:16", "cal:1,2", "false" },
    { "newc:16", "cal:1,9", "false" },
    { "newc:16", "cal:", "true" },
    { "newc:16", "cal:~", "!NullPointerException" },
    { "newc:16", "cal:1,2,3", "false" },
    { "newc:16", "do:a:1=10", "~" },
    { "newc:16", "do:a:1=10#after", "1=10 / 1=10" },
    { "newc:16", "do:a:9=90", "~" },
    { "newc:16", "do:a:9=90#after", "9=90 / 9=90" },
    { "newc:16", "do:a:1=99", "~" },
    { "newc:16", "do:a:1=99#after", "1=99 / 1=99" },
    { "newc:16", "do:rm:1", "~" },
    { "newc:16", "do:rm:1#after", " / ~" },
    { "newc:16", "do:rm:9", "~" },
    { "newc:16", "do:rm:9#after", " / ~" },
    { "newc:16", "do:rm:~", "~" },
    { "newc:16", "do:rm:~#after", " / ~" },
    { "newc:16", "do:get:1", "~" },
    { "newc:16", "do:get:1#after", " / ~" },
    { "newc:16", "do:get:2", "~" },
    { "newc:16", "do:get:2#after", " / ~" },
    { "newc:16", "do:get:9", "~" },
    { "newc:16", "do:get:9#after", " / ~" },
    { "newc:16", "do:get:~", "~" },
    { "newc:16", "do:get:~#after", " / ~" },
    { "newc:16", "do:has:1", "false" },
    { "newc:16", "do:has:1#after", " / ~" },
    { "newc:16", "do:has:2", "false" },
    { "newc:16", "do:has:2#after", " / ~" },
    { "newc:16", "do:has:9", "false" },
    { "newc:16", "do:has:9#after", " / ~" },
    { "newc:16", "do:ar:1=10,2=20", "done" },
    { "newc:16", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "newc:16", "do:ar:~", "!NullPointerException" },
    { "newc:16", "do:ar:~#after", "!NullPointerException" },
    { "newc:16", "do:ar:3=30,1=11", "done" },
    { "newc:16", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "newc:16", "do:pia:1=20", "~" },
    { "newc:16", "do:pia:1=20#after", "1=20 / 1=20" },
    { "newc:16", "do:pia:5=50", "~" },
    { "newc:16", "do:pia:5=50#after", "5=50 / 5=50" },
    { "newc:16", "do:rmal:1", "false" },
    { "newc:16", "do:rmal:1#after", " / ~" },
    { "newc:16", "do:rmal:~", "!NullPointerException" },
    { "newc:16", "do:rmal:~#after", "!NullPointerException" },
    { "newc:16", "do:ral:1", "false" },
    { "newc:16", "do:ral:1#after", " / ~" },
    { "newc:16", "do:ral:~", "!NullPointerException" },
    { "newc:16", "do:ral:~#after", "!NullPointerException" },
    { "newc:16", "do:cl", "done" },
    { "newc:16", "do:cl#after", " / ~" },
    { "newc:-1", "str", "!IllegalArgumentException" },
    { "newc:-1", "size", "!IllegalArgumentException" },
    { "newc:-1", "empty", "!IllegalArgumentException" },
    { "newc:-1", "hash", "!IllegalArgumentException" },
    { "newc:-1", "eldest", "!IllegalArgumentException" },
    { "newc:-1", "it", "!IllegalArgumentException" },
    { "newc:-1", "kits", "!IllegalArgumentException" },
    { "newc:-1", "vis", "!IllegalArgumentException" },
    { "newc:-1", "es", "!IllegalArgumentException" },
    { "newc:-1", "ks", "!IllegalArgumentException" },
    { "newc:-1", "vs", "!IllegalArgumentException" },
    { "newc:-1", "eqself", "!IllegalArgumentException" },
    { "newc:-1", "has:0", "!IllegalArgumentException" },
    { "newc:-1", "has:1", "!IllegalArgumentException" },
    { "newc:-1", "has:2", "!IllegalArgumentException" },
    { "newc:-1", "has:3", "!IllegalArgumentException" },
    { "newc:-1", "has:4", "!IllegalArgumentException" },
    { "newc:-1", "has:5", "!IllegalArgumentException" },
    { "newc:-1", "has:9", "!IllegalArgumentException" },
    { "newc:-1", "has:16", "!IllegalArgumentException" },
    { "newc:-1", "has:17", "!IllegalArgumentException" },
    { "newc:-1", "has:-1", "!IllegalArgumentException" },
    { "newc:-1", "has:-2", "!IllegalArgumentException" },
    { "newc:-1", "has:1000000", "!IllegalArgumentException" },
    { "newc:-1", "hasv:0", "!IllegalArgumentException" },
    { "newc:-1", "hasv:10", "!IllegalArgumentException" },
    { "newc:-1", "hasv:20", "!IllegalArgumentException" },
    { "newc:-1", "hasv:30", "!IllegalArgumentException" },
    { "newc:-1", "hasv:100", "!IllegalArgumentException" },
    { "newc:-1", "hasv:101", "!IllegalArgumentException" },
    { "newc:-1", "hasv:9", "!IllegalArgumentException" },
    { "newc:-1", "hasv:~", "!IllegalArgumentException" },
    { "newc:-1", "hasv:5", "!IllegalArgumentException" },
    { "newc:-1", "cal:1,2", "!IllegalArgumentException" },
    { "newc:-1", "cal:1,9", "!IllegalArgumentException" },
    { "newc:-1", "cal:", "!IllegalArgumentException" },
    { "newc:-1", "cal:~", "!IllegalArgumentException" },
    { "newc:-1", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:16,0.75", "str", "{}" },
    { "newc:16,0.75", "size", "0" },
    { "newc:16,0.75", "empty", "true" },
    { "newc:16,0.75", "hash", "0" },
    { "newc:16,0.75", "eldest", "~" },
    { "newc:16,0.75", "it", "" },
    { "newc:16,0.75", "kits", "" },
    { "newc:16,0.75", "vis", "" },
    { "newc:16,0.75", "es", "[]" },
    { "newc:16,0.75", "ks", "[]" },
    { "newc:16,0.75", "vs", "[]" },
    { "newc:16,0.75", "eqself", "true" },
    { "newc:16,0.75", "has:0", "false" },
    { "newc:16,0.75", "has:1", "false" },
    { "newc:16,0.75", "has:2", "false" },
    { "newc:16,0.75", "has:3", "false" },
    { "newc:16,0.75", "has:4", "false" },
    { "newc:16,0.75", "has:5", "false" },
    { "newc:16,0.75", "has:9", "false" },
    { "newc:16,0.75", "has:16", "false" },
    { "newc:16,0.75", "has:17", "false" },
    { "newc:16,0.75", "has:-1", "false" },
    { "newc:16,0.75", "has:-2", "false" },
    { "newc:16,0.75", "has:1000000", "false" },
    { "newc:16,0.75", "hasv:0", "false" },
    { "newc:16,0.75", "hasv:10", "false" },
    { "newc:16,0.75", "hasv:20", "false" },
    { "newc:16,0.75", "hasv:30", "false" },
    { "newc:16,0.75", "hasv:100", "false" },
    { "newc:16,0.75", "hasv:101", "false" },
    { "newc:16,0.75", "hasv:9", "false" },
    { "newc:16,0.75", "hasv:~", "false" },
    { "newc:16,0.75", "hasv:5", "false" },
    { "newc:16,0.75", "cal:1,2", "false" },
    { "newc:16,0.75", "cal:1,9", "false" },
    { "newc:16,0.75", "cal:", "true" },
    { "newc:16,0.75", "cal:~", "!NullPointerException" },
    { "newc:16,0.75", "cal:1,2,3", "false" },
    { "newc:16,0.75", "do:a:1=10", "~" },
    { "newc:16,0.75", "do:a:1=10#after", "1=10 / 1=10" },
    { "newc:16,0.75", "do:a:9=90", "~" },
    { "newc:16,0.75", "do:a:9=90#after", "9=90 / 9=90" },
    { "newc:16,0.75", "do:a:1=99", "~" },
    { "newc:16,0.75", "do:a:1=99#after", "1=99 / 1=99" },
    { "newc:16,0.75", "do:rm:1", "~" },
    { "newc:16,0.75", "do:rm:1#after", " / ~" },
    { "newc:16,0.75", "do:rm:9", "~" },
    { "newc:16,0.75", "do:rm:9#after", " / ~" },
    { "newc:16,0.75", "do:rm:~", "~" },
    { "newc:16,0.75", "do:rm:~#after", " / ~" },
    { "newc:16,0.75", "do:get:1", "~" },
    { "newc:16,0.75", "do:get:1#after", " / ~" },
    { "newc:16,0.75", "do:get:2", "~" },
    { "newc:16,0.75", "do:get:2#after", " / ~" },
    { "newc:16,0.75", "do:get:9", "~" },
    { "newc:16,0.75", "do:get:9#after", " / ~" },
    { "newc:16,0.75", "do:get:~", "~" },
    { "newc:16,0.75", "do:get:~#after", " / ~" },
    { "newc:16,0.75", "do:has:1", "false" },
    { "newc:16,0.75", "do:has:1#after", " / ~" },
    { "newc:16,0.75", "do:has:2", "false" },
    { "newc:16,0.75", "do:has:2#after", " / ~" },
    { "newc:16,0.75", "do:has:9", "false" },
    { "newc:16,0.75", "do:has:9#after", " / ~" },
    { "newc:16,0.75", "do:ar:1=10,2=20", "done" },
    { "newc:16,0.75", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "newc:16,0.75", "do:ar:~", "!NullPointerException" },
    { "newc:16,0.75", "do:ar:~#after", "!NullPointerException" },
    { "newc:16,0.75", "do:ar:3=30,1=11", "done" },
    { "newc:16,0.75", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "newc:16,0.75", "do:pia:1=20", "~" },
    { "newc:16,0.75", "do:pia:1=20#after", "1=20 / 1=20" },
    { "newc:16,0.75", "do:pia:5=50", "~" },
    { "newc:16,0.75", "do:pia:5=50#after", "5=50 / 5=50" },
    { "newc:16,0.75", "do:rmal:1", "false" },
    { "newc:16,0.75", "do:rmal:1#after", " / ~" },
    { "newc:16,0.75", "do:rmal:~", "!NullPointerException" },
    { "newc:16,0.75", "do:rmal:~#after", "!NullPointerException" },
    { "newc:16,0.75", "do:ral:1", "false" },
    { "newc:16,0.75", "do:ral:1#after", " / ~" },
    { "newc:16,0.75", "do:ral:~", "!NullPointerException" },
    { "newc:16,0.75", "do:ral:~#after", "!NullPointerException" },
    { "newc:16,0.75", "do:cl", "done" },
    { "newc:16,0.75", "do:cl#after", " / ~" },
    { "newc:16,0", "str", "!IllegalArgumentException" },
    { "newc:16,0", "size", "!IllegalArgumentException" },
    { "newc:16,0", "empty", "!IllegalArgumentException" },
    { "newc:16,0", "hash", "!IllegalArgumentException" },
    { "newc:16,0", "eldest", "!IllegalArgumentException" },
    { "newc:16,0", "it", "!IllegalArgumentException" },
    { "newc:16,0", "kits", "!IllegalArgumentException" },
    { "newc:16,0", "vis", "!IllegalArgumentException" },
    { "newc:16,0", "es", "!IllegalArgumentException" },
    { "newc:16,0", "ks", "!IllegalArgumentException" },
    { "newc:16,0", "vs", "!IllegalArgumentException" },
    { "newc:16,0", "eqself", "!IllegalArgumentException" },
    { "newc:16,0", "has:0", "!IllegalArgumentException" },
    { "newc:16,0", "has:1", "!IllegalArgumentException" },
    { "newc:16,0", "has:2", "!IllegalArgumentException" },
    { "newc:16,0", "has:3", "!IllegalArgumentException" },
    { "newc:16,0", "has:4", "!IllegalArgumentException" },
    { "newc:16,0", "has:5", "!IllegalArgumentException" },
    { "newc:16,0", "has:9", "!IllegalArgumentException" },
    { "newc:16,0", "has:16", "!IllegalArgumentException" },
    { "newc:16,0", "has:17", "!IllegalArgumentException" },
    { "newc:16,0", "has:-1", "!IllegalArgumentException" },
    { "newc:16,0", "has:-2", "!IllegalArgumentException" },
    { "newc:16,0", "has:1000000", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:0", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:10", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:20", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:30", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:100", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:101", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:9", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:~", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:5", "!IllegalArgumentException" },
    { "newc:16,0", "cal:1,2", "!IllegalArgumentException" },
    { "newc:16,0", "cal:1,9", "!IllegalArgumentException" },
    { "newc:16,0", "cal:", "!IllegalArgumentException" },
    { "newc:16,0", "cal:~", "!IllegalArgumentException" },
    { "newc:16,0", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:16,-1", "str", "!IllegalArgumentException" },
    { "newc:16,-1", "size", "!IllegalArgumentException" },
    { "newc:16,-1", "empty", "!IllegalArgumentException" },
    { "newc:16,-1", "hash", "!IllegalArgumentException" },
    { "newc:16,-1", "eldest", "!IllegalArgumentException" },
    { "newc:16,-1", "it", "!IllegalArgumentException" },
    { "newc:16,-1", "kits", "!IllegalArgumentException" },
    { "newc:16,-1", "vis", "!IllegalArgumentException" },
    { "newc:16,-1", "es", "!IllegalArgumentException" },
    { "newc:16,-1", "ks", "!IllegalArgumentException" },
    { "newc:16,-1", "vs", "!IllegalArgumentException" },
    { "newc:16,-1", "eqself", "!IllegalArgumentException" },
    { "newc:16,-1", "has:0", "!IllegalArgumentException" },
    { "newc:16,-1", "has:1", "!IllegalArgumentException" },
    { "newc:16,-1", "has:2", "!IllegalArgumentException" },
    { "newc:16,-1", "has:3", "!IllegalArgumentException" },
    { "newc:16,-1", "has:4", "!IllegalArgumentException" },
    { "newc:16,-1", "has:5", "!IllegalArgumentException" },
    { "newc:16,-1", "has:9", "!IllegalArgumentException" },
    { "newc:16,-1", "has:16", "!IllegalArgumentException" },
    { "newc:16,-1", "has:17", "!IllegalArgumentException" },
    { "newc:16,-1", "has:-1", "!IllegalArgumentException" },
    { "newc:16,-1", "has:-2", "!IllegalArgumentException" },
    { "newc:16,-1", "has:1000000", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:0", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:10", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:20", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:30", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:100", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:101", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:9", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:~", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:5", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:1,2", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:1,9", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:~", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:16,n", "str", "!IllegalArgumentException" },
    { "newc:16,n", "size", "!IllegalArgumentException" },
    { "newc:16,n", "empty", "!IllegalArgumentException" },
    { "newc:16,n", "hash", "!IllegalArgumentException" },
    { "newc:16,n", "eldest", "!IllegalArgumentException" },
    { "newc:16,n", "it", "!IllegalArgumentException" },
    { "newc:16,n", "kits", "!IllegalArgumentException" },
    { "newc:16,n", "vis", "!IllegalArgumentException" },
    { "newc:16,n", "es", "!IllegalArgumentException" },
    { "newc:16,n", "ks", "!IllegalArgumentException" },
    { "newc:16,n", "vs", "!IllegalArgumentException" },
    { "newc:16,n", "eqself", "!IllegalArgumentException" },
    { "newc:16,n", "has:0", "!IllegalArgumentException" },
    { "newc:16,n", "has:1", "!IllegalArgumentException" },
    { "newc:16,n", "has:2", "!IllegalArgumentException" },
    { "newc:16,n", "has:3", "!IllegalArgumentException" },
    { "newc:16,n", "has:4", "!IllegalArgumentException" },
    { "newc:16,n", "has:5", "!IllegalArgumentException" },
    { "newc:16,n", "has:9", "!IllegalArgumentException" },
    { "newc:16,n", "has:16", "!IllegalArgumentException" },
    { "newc:16,n", "has:17", "!IllegalArgumentException" },
    { "newc:16,n", "has:-1", "!IllegalArgumentException" },
    { "newc:16,n", "has:-2", "!IllegalArgumentException" },
    { "newc:16,n", "has:1000000", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:0", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:10", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:20", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:30", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:100", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:101", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:9", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:~", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:5", "!IllegalArgumentException" },
    { "newc:16,n", "cal:1,2", "!IllegalArgumentException" },
    { "newc:16,n", "cal:1,9", "!IllegalArgumentException" },
    { "newc:16,n", "cal:", "!IllegalArgumentException" },
    { "newc:16,n", "cal:~", "!IllegalArgumentException" },
    { "newc:16,n", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:16,2", "str", "{}" },
    { "newc:16,2", "size", "0" },
    { "newc:16,2", "empty", "true" },
    { "newc:16,2", "hash", "0" },
    { "newc:16,2", "eldest", "~" },
    { "newc:16,2", "it", "" },
    { "newc:16,2", "kits", "" },
    { "newc:16,2", "vis", "" },
    { "newc:16,2", "es", "[]" },
    { "newc:16,2", "ks", "[]" },
    { "newc:16,2", "vs", "[]" },
    { "newc:16,2", "eqself", "true" },
    { "newc:16,2", "has:0", "false" },
    { "newc:16,2", "has:1", "false" },
    { "newc:16,2", "has:2", "false" },
    { "newc:16,2", "has:3", "false" },
    { "newc:16,2", "has:4", "false" },
    { "newc:16,2", "has:5", "false" },
    { "newc:16,2", "has:9", "false" },
    { "newc:16,2", "has:16", "false" },
    { "newc:16,2", "has:17", "false" },
    { "newc:16,2", "has:-1", "false" },
    { "newc:16,2", "has:-2", "false" },
    { "newc:16,2", "has:1000000", "false" },
    { "newc:16,2", "hasv:0", "false" },
    { "newc:16,2", "hasv:10", "false" },
    { "newc:16,2", "hasv:20", "false" },
    { "newc:16,2", "hasv:30", "false" },
    { "newc:16,2", "hasv:100", "false" },
    { "newc:16,2", "hasv:101", "false" },
    { "newc:16,2", "hasv:9", "false" },
    { "newc:16,2", "hasv:~", "false" },
    { "newc:16,2", "hasv:5", "false" },
    { "newc:16,2", "cal:1,2", "false" },
    { "newc:16,2", "cal:1,9", "false" },
    { "newc:16,2", "cal:", "true" },
    { "newc:16,2", "cal:~", "!NullPointerException" },
    { "newc:16,2", "cal:1,2,3", "false" },
    { "newc:16,2", "do:a:1=10", "~" },
    { "newc:16,2", "do:a:1=10#after", "1=10 / 1=10" },
    { "newc:16,2", "do:a:9=90", "~" },
    { "newc:16,2", "do:a:9=90#after", "9=90 / 9=90" },
    { "newc:16,2", "do:a:1=99", "~" },
    { "newc:16,2", "do:a:1=99#after", "1=99 / 1=99" },
    { "newc:16,2", "do:rm:1", "~" },
    { "newc:16,2", "do:rm:1#after", " / ~" },
    { "newc:16,2", "do:rm:9", "~" },
    { "newc:16,2", "do:rm:9#after", " / ~" },
    { "newc:16,2", "do:rm:~", "~" },
    { "newc:16,2", "do:rm:~#after", " / ~" },
    { "newc:16,2", "do:get:1", "~" },
    { "newc:16,2", "do:get:1#after", " / ~" },
    { "newc:16,2", "do:get:2", "~" },
    { "newc:16,2", "do:get:2#after", " / ~" },
    { "newc:16,2", "do:get:9", "~" },
    { "newc:16,2", "do:get:9#after", " / ~" },
    { "newc:16,2", "do:get:~", "~" },
    { "newc:16,2", "do:get:~#after", " / ~" },
    { "newc:16,2", "do:has:1", "false" },
    { "newc:16,2", "do:has:1#after", " / ~" },
    { "newc:16,2", "do:has:2", "false" },
    { "newc:16,2", "do:has:2#after", " / ~" },
    { "newc:16,2", "do:has:9", "false" },
    { "newc:16,2", "do:has:9#after", " / ~" },
    { "newc:16,2", "do:ar:1=10,2=20", "done" },
    { "newc:16,2", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "newc:16,2", "do:ar:~", "!NullPointerException" },
    { "newc:16,2", "do:ar:~#after", "!NullPointerException" },
    { "newc:16,2", "do:ar:3=30,1=11", "done" },
    { "newc:16,2", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "newc:16,2", "do:pia:1=20", "~" },
    { "newc:16,2", "do:pia:1=20#after", "1=20 / 1=20" },
    { "newc:16,2", "do:pia:5=50", "~" },
    { "newc:16,2", "do:pia:5=50#after", "5=50 / 5=50" },
    { "newc:16,2", "do:rmal:1", "false" },
    { "newc:16,2", "do:rmal:1#after", " / ~" },
    { "newc:16,2", "do:rmal:~", "!NullPointerException" },
    { "newc:16,2", "do:rmal:~#after", "!NullPointerException" },
    { "newc:16,2", "do:ral:1", "false" },
    { "newc:16,2", "do:ral:1#after", " / ~" },
    { "newc:16,2", "do:ral:~", "!NullPointerException" },
    { "newc:16,2", "do:ral:~#after", "!NullPointerException" },
    { "newc:16,2", "do:cl", "done" },
    { "newc:16,2", "do:cl#after", " / ~" },
    { "newa:16,0.75", "str", "{}" },
    { "newa:16,0.75", "size", "0" },
    { "newa:16,0.75", "empty", "true" },
    { "newa:16,0.75", "hash", "0" },
    { "newa:16,0.75", "eldest", "~" },
    { "newa:16,0.75", "it", "" },
    { "newa:16,0.75", "kits", "" },
    { "newa:16,0.75", "vis", "" },
    { "newa:16,0.75", "es", "[]" },
    { "newa:16,0.75", "ks", "[]" },
    { "newa:16,0.75", "vs", "[]" },
    { "newa:16,0.75", "eqself", "true" },
    { "newa:16,0.75", "has:0", "false" },
    { "newa:16,0.75", "has:1", "false" },
    { "newa:16,0.75", "has:2", "false" },
    { "newa:16,0.75", "has:3", "false" },
    { "newa:16,0.75", "has:4", "false" },
    { "newa:16,0.75", "has:5", "false" },
    { "newa:16,0.75", "has:9", "false" },
    { "newa:16,0.75", "has:16", "false" },
    { "newa:16,0.75", "has:17", "false" },
    { "newa:16,0.75", "has:-1", "false" },
    { "newa:16,0.75", "has:-2", "false" },
    { "newa:16,0.75", "has:1000000", "false" },
    { "newa:16,0.75", "hasv:0", "false" },
    { "newa:16,0.75", "hasv:10", "false" },
    { "newa:16,0.75", "hasv:20", "false" },
    { "newa:16,0.75", "hasv:30", "false" },
    { "newa:16,0.75", "hasv:100", "false" },
    { "newa:16,0.75", "hasv:101", "false" },
    { "newa:16,0.75", "hasv:9", "false" },
    { "newa:16,0.75", "hasv:~", "false" },
    { "newa:16,0.75", "hasv:5", "false" },
    { "newa:16,0.75", "cal:1,2", "false" },
    { "newa:16,0.75", "cal:1,9", "false" },
    { "newa:16,0.75", "cal:", "true" },
    { "newa:16,0.75", "cal:~", "!NullPointerException" },
    { "newa:16,0.75", "cal:1,2,3", "false" },
    { "newa:16,0.75", "do:a:1=10", "~" },
    { "newa:16,0.75", "do:a:1=10#after", "1=10 / 1=10" },
    { "newa:16,0.75", "do:a:9=90", "~" },
    { "newa:16,0.75", "do:a:9=90#after", "9=90 / 9=90" },
    { "newa:16,0.75", "do:a:1=99", "~" },
    { "newa:16,0.75", "do:a:1=99#after", "1=99 / 1=99" },
    { "newa:16,0.75", "do:rm:1", "~" },
    { "newa:16,0.75", "do:rm:1#after", " / ~" },
    { "newa:16,0.75", "do:rm:9", "~" },
    { "newa:16,0.75", "do:rm:9#after", " / ~" },
    { "newa:16,0.75", "do:rm:~", "~" },
    { "newa:16,0.75", "do:rm:~#after", " / ~" },
    { "newa:16,0.75", "do:get:1", "~" },
    { "newa:16,0.75", "do:get:1#after", " / ~" },
    { "newa:16,0.75", "do:get:2", "~" },
    { "newa:16,0.75", "do:get:2#after", " / ~" },
    { "newa:16,0.75", "do:get:9", "~" },
    { "newa:16,0.75", "do:get:9#after", " / ~" },
    { "newa:16,0.75", "do:get:~", "~" },
    { "newa:16,0.75", "do:get:~#after", " / ~" },
    { "newa:16,0.75", "do:has:1", "false" },
    { "newa:16,0.75", "do:has:1#after", " / ~" },
    { "newa:16,0.75", "do:has:2", "false" },
    { "newa:16,0.75", "do:has:2#after", " / ~" },
    { "newa:16,0.75", "do:has:9", "false" },
    { "newa:16,0.75", "do:has:9#after", " / ~" },
    { "newa:16,0.75", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "newa:16,0.75", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "newa:16,0.75", "do:pia:1=20", "~" },
    { "newa:16,0.75", "do:pia:1=20#after", "1=20 / 1=20" },
    { "newa:16,0.75", "do:pia:5=50", "~" },
    { "newa:16,0.75", "do:pia:5=50#after", "5=50 / 5=50" },
    { "newa:16,0.75", "do:rmal:1", "false" },
    { "newa:16,0.75", "do:rmal:1#after", " / ~" },
    { "newa:16,0.75", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75", "do:ral:1", "false" },
    { "newa:16,0.75", "do:ral:1#after", " / ~" },
    { "newa:16,0.75", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75", "do:cl", "done" },
    { "newa:16,0.75", "do:cl#after", " / ~" },
    { "newa:1,0.75", "str", "{}" },
    { "newa:1,0.75", "size", "0" },
    { "newa:1,0.75", "empty", "true" },
    { "newa:1,0.75", "hash", "0" },
    { "newa:1,0.75", "eldest", "~" },
    { "newa:1,0.75", "it", "" },
    { "newa:1,0.75", "kits", "" },
    { "newa:1,0.75", "vis", "" },
    { "newa:1,0.75", "es", "[]" },
    { "newa:1,0.75", "ks", "[]" },
    { "newa:1,0.75", "vs", "[]" },
    { "newa:1,0.75", "eqself", "true" },
    { "newa:1,0.75", "has:0", "false" },
    { "newa:1,0.75", "has:1", "false" },
    { "newa:1,0.75", "has:2", "false" },
    { "newa:1,0.75", "has:3", "false" },
    { "newa:1,0.75", "has:4", "false" },
    { "newa:1,0.75", "has:5", "false" },
    { "newa:1,0.75", "has:9", "false" },
    { "newa:1,0.75", "has:16", "false" },
    { "newa:1,0.75", "has:17", "false" },
    { "newa:1,0.75", "has:-1", "false" },
    { "newa:1,0.75", "has:-2", "false" },
    { "newa:1,0.75", "has:1000000", "false" },
    { "newa:1,0.75", "hasv:0", "false" },
    { "newa:1,0.75", "hasv:10", "false" },
    { "newa:1,0.75", "hasv:20", "false" },
    { "newa:1,0.75", "hasv:30", "false" },
    { "newa:1,0.75", "hasv:100", "false" },
    { "newa:1,0.75", "hasv:101", "false" },
    { "newa:1,0.75", "hasv:9", "false" },
    { "newa:1,0.75", "hasv:~", "false" },
    { "newa:1,0.75", "hasv:5", "false" },
    { "newa:1,0.75", "cal:1,2", "false" },
    { "newa:1,0.75", "cal:1,9", "false" },
    { "newa:1,0.75", "cal:", "true" },
    { "newa:1,0.75", "cal:~", "!NullPointerException" },
    { "newa:1,0.75", "cal:1,2,3", "false" },
    { "newa:1,0.75", "do:a:1=10", "~" },
    { "newa:1,0.75", "do:a:1=10#after", "1=10 / 1=10" },
    { "newa:1,0.75", "do:a:9=90", "~" },
    { "newa:1,0.75", "do:a:9=90#after", "9=90 / 9=90" },
    { "newa:1,0.75", "do:a:1=99", "~" },
    { "newa:1,0.75", "do:a:1=99#after", "1=99 / 1=99" },
    { "newa:1,0.75", "do:rm:1", "~" },
    { "newa:1,0.75", "do:rm:1#after", " / ~" },
    { "newa:1,0.75", "do:rm:9", "~" },
    { "newa:1,0.75", "do:rm:9#after", " / ~" },
    { "newa:1,0.75", "do:rm:~", "~" },
    { "newa:1,0.75", "do:rm:~#after", " / ~" },
    { "newa:1,0.75", "do:get:1", "~" },
    { "newa:1,0.75", "do:get:1#after", " / ~" },
    { "newa:1,0.75", "do:get:2", "~" },
    { "newa:1,0.75", "do:get:2#after", " / ~" },
    { "newa:1,0.75", "do:get:9", "~" },
    { "newa:1,0.75", "do:get:9#after", " / ~" },
    { "newa:1,0.75", "do:get:~", "~" },
    { "newa:1,0.75", "do:get:~#after", " / ~" },
    { "newa:1,0.75", "do:has:1", "false" },
    { "newa:1,0.75", "do:has:1#after", " / ~" },
    { "newa:1,0.75", "do:has:2", "false" },
    { "newa:1,0.75", "do:has:2#after", " / ~" },
    { "newa:1,0.75", "do:has:9", "false" },
    { "newa:1,0.75", "do:has:9#after", " / ~" },
    { "newa:1,0.75", "do:ar:1=10,2=20", "done" },
    { "newa:1,0.75", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "newa:1,0.75", "do:ar:~", "!NullPointerException" },
    { "newa:1,0.75", "do:ar:~#after", "!NullPointerException" },
    { "newa:1,0.75", "do:ar:3=30,1=11", "done" },
    { "newa:1,0.75", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "newa:1,0.75", "do:pia:1=20", "~" },
    { "newa:1,0.75", "do:pia:1=20#after", "1=20 / 1=20" },
    { "newa:1,0.75", "do:pia:5=50", "~" },
    { "newa:1,0.75", "do:pia:5=50#after", "5=50 / 5=50" },
    { "newa:1,0.75", "do:rmal:1", "false" },
    { "newa:1,0.75", "do:rmal:1#after", " / ~" },
    { "newa:1,0.75", "do:rmal:~", "!NullPointerException" },
    { "newa:1,0.75", "do:rmal:~#after", "!NullPointerException" },
    { "newa:1,0.75", "do:ral:1", "false" },
    { "newa:1,0.75", "do:ral:1#after", " / ~" },
    { "newa:1,0.75", "do:ral:~", "!NullPointerException" },
    { "newa:1,0.75", "do:ral:~#after", "!NullPointerException" },
    { "newa:1,0.75", "do:cl", "done" },
    { "newa:1,0.75", "do:cl#after", " / ~" },
    { "col:1=10,2=20", "str", "{1=10, 2=20}" },
    { "col:1=10,2=20", "size", "2" },
    { "col:1=10,2=20", "empty", "false" },
    { "col:1=10,2=20", "hash", "33" },
    { "col:1=10,2=20", "eldest", "1=10" },
    { "col:1=10,2=20", "it", "1=10,2=20" },
    { "col:1=10,2=20", "kits", "1,2" },
    { "col:1=10,2=20", "vis", "10,20" },
    { "col:1=10,2=20", "es", "[1=10, 2=20]" },
    { "col:1=10,2=20", "ks", "[1, 2]" },
    { "col:1=10,2=20", "vs", "[10, 20]" },
    { "col:1=10,2=20", "eqself", "true" },
    { "col:1=10,2=20", "has:0", "false" },
    { "col:1=10,2=20", "has:1", "true" },
    { "col:1=10,2=20", "has:2", "true" },
    { "col:1=10,2=20", "has:3", "false" },
    { "col:1=10,2=20", "has:4", "false" },
    { "col:1=10,2=20", "has:5", "false" },
    { "col:1=10,2=20", "has:9", "false" },
    { "col:1=10,2=20", "has:16", "false" },
    { "col:1=10,2=20", "has:17", "false" },
    { "col:1=10,2=20", "has:-1", "false" },
    { "col:1=10,2=20", "has:-2", "false" },
    { "col:1=10,2=20", "has:1000000", "false" },
    { "col:1=10,2=20", "hasv:0", "false" },
    { "col:1=10,2=20", "hasv:10", "true" },
    { "col:1=10,2=20", "hasv:20", "true" },
    { "col:1=10,2=20", "hasv:30", "false" },
    { "col:1=10,2=20", "hasv:100", "false" },
    { "col:1=10,2=20", "hasv:101", "false" },
    { "col:1=10,2=20", "hasv:9", "false" },
    { "col:1=10,2=20", "hasv:~", "false" },
    { "col:1=10,2=20", "hasv:5", "false" },
    { "col:1=10,2=20", "cal:1,2", "true" },
    { "col:1=10,2=20", "cal:1,9", "false" },
    { "col:1=10,2=20", "cal:", "true" },
    { "col:1=10,2=20", "cal:~", "!NullPointerException" },
    { "col:1=10,2=20", "cal:1,2,3", "false" },
    { "col:1=10,2=20", "do:a:1=10", "10" },
    { "col:1=10,2=20", "do:a:1=10#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:a:9=90", "~" },
    { "col:1=10,2=20", "do:a:9=90#after", "1=10,2=20,9=90 / 1=10" },
    { "col:1=10,2=20", "do:a:1=99", "10" },
    { "col:1=10,2=20", "do:a:1=99#after", "1=99,2=20 / 1=99" },
    { "col:1=10,2=20", "do:rm:1", "10" },
    { "col:1=10,2=20", "do:rm:1#after", "2=20 / 2=20" },
    { "col:1=10,2=20", "do:rm:9", "~" },
    { "col:1=10,2=20", "do:rm:9#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:rm:~", "~" },
    { "col:1=10,2=20", "do:rm:~#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:get:1", "10" },
    { "col:1=10,2=20", "do:get:1#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:get:2", "20" },
    { "col:1=10,2=20", "do:get:2#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:get:9", "~" },
    { "col:1=10,2=20", "do:get:9#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:get:~", "~" },
    { "col:1=10,2=20", "do:get:~#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:has:1", "true" },
    { "col:1=10,2=20", "do:has:1#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:has:2", "true" },
    { "col:1=10,2=20", "do:has:2#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:has:9", "false" },
    { "col:1=10,2=20", "do:has:9#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:ar:1=10,2=20", "done" },
    { "col:1=10,2=20", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:ar:~", "!NullPointerException" },
    { "col:1=10,2=20", "do:ar:~#after", "!NullPointerException" },
    { "col:1=10,2=20", "do:ar:3=30,1=11", "done" },
    { "col:1=10,2=20", "do:ar:3=30,1=11#after", "1=11,2=20,3=30 / 1=11" },
    { "col:1=10,2=20", "do:pia:1=20", "10" },
    { "col:1=10,2=20", "do:pia:1=20#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:pia:5=50", "~" },
    { "col:1=10,2=20", "do:pia:5=50#after", "1=10,2=20,5=50 / 1=10" },
    { "col:1=10,2=20", "do:rmal:1", "false" },
    { "col:1=10,2=20", "do:rmal:1#after", "1=10,2=20 / 1=10" },
    { "col:1=10,2=20", "do:rmal:~", "!NullPointerException" },
    { "col:1=10,2=20", "do:rmal:~#after", "!NullPointerException" },
    { "col:1=10,2=20", "do:ral:1", "true" },
    { "col:1=10,2=20", "do:ral:1#after", " / ~" },
    { "col:1=10,2=20", "do:ral:~", "!NullPointerException" },
    { "col:1=10,2=20", "do:ral:~#after", "!NullPointerException" },
    { "col:1=10,2=20", "do:cl", "done" },
    { "col:1=10,2=20", "do:cl#after", " / ~" },
    { "col:1=10,1=20", "str", "{1=20}" },
    { "col:1=10,1=20", "size", "1" },
    { "col:1=10,1=20", "empty", "false" },
    { "col:1=10,1=20", "hash", "21" },
    { "col:1=10,1=20", "eldest", "1=20" },
    { "col:1=10,1=20", "it", "1=20" },
    { "col:1=10,1=20", "kits", "1" },
    { "col:1=10,1=20", "vis", "20" },
    { "col:1=10,1=20", "es", "[1=20]" },
    { "col:1=10,1=20", "ks", "[1]" },
    { "col:1=10,1=20", "vs", "[20]" },
    { "col:1=10,1=20", "eqself", "true" },
    { "col:1=10,1=20", "has:0", "false" },
    { "col:1=10,1=20", "has:1", "true" },
    { "col:1=10,1=20", "has:2", "false" },
    { "col:1=10,1=20", "has:3", "false" },
    { "col:1=10,1=20", "has:4", "false" },
    { "col:1=10,1=20", "has:5", "false" },
    { "col:1=10,1=20", "has:9", "false" },
    { "col:1=10,1=20", "has:16", "false" },
    { "col:1=10,1=20", "has:17", "false" },
    { "col:1=10,1=20", "has:-1", "false" },
    { "col:1=10,1=20", "has:-2", "false" },
    { "col:1=10,1=20", "has:1000000", "false" },
    { "col:1=10,1=20", "hasv:0", "false" },
    { "col:1=10,1=20", "hasv:10", "false" },
    { "col:1=10,1=20", "hasv:20", "true" },
    { "col:1=10,1=20", "hasv:30", "false" },
    { "col:1=10,1=20", "hasv:100", "false" },
    { "col:1=10,1=20", "hasv:101", "false" },
    { "col:1=10,1=20", "hasv:9", "false" },
    { "col:1=10,1=20", "hasv:~", "false" },
    { "col:1=10,1=20", "hasv:5", "false" },
    { "col:1=10,1=20", "cal:1,2", "false" },
    { "col:1=10,1=20", "cal:1,9", "false" },
    { "col:1=10,1=20", "cal:", "true" },
    { "col:1=10,1=20", "cal:~", "!NullPointerException" },
    { "col:1=10,1=20", "cal:1,2,3", "false" },
    { "col:1=10,1=20", "do:a:1=10", "20" },
    { "col:1=10,1=20", "do:a:1=10#after", "1=10 / 1=10" },
    { "col:1=10,1=20", "do:a:9=90", "~" },
    { "col:1=10,1=20", "do:a:9=90#after", "1=20,9=90 / 1=20" },
    { "col:1=10,1=20", "do:a:1=99", "20" },
    { "col:1=10,1=20", "do:a:1=99#after", "1=99 / 1=99" },
    { "col:1=10,1=20", "do:rm:1", "20" },
    { "col:1=10,1=20", "do:rm:1#after", " / ~" },
    { "col:1=10,1=20", "do:rm:9", "~" },
    { "col:1=10,1=20", "do:rm:9#after", "1=20 / 1=20" },
    { "col:1=10,1=20", "do:rm:~", "~" },
    { "col:1=10,1=20", "do:rm:~#after", "1=20 / 1=20" },
    { "col:1=10,1=20", "do:get:1", "20" },
    { "col:1=10,1=20", "do:get:1#after", "1=20 / 1=20" },
    { "col:1=10,1=20", "do:get:2", "~" },
    { "col:1=10,1=20", "do:get:2#after", "1=20 / 1=20" },
    { "col:1=10,1=20", "do:get:9", "~" },
    { "col:1=10,1=20", "do:get:9#after", "1=20 / 1=20" },
    { "col:1=10,1=20", "do:get:~", "~" },
    { "col:1=10,1=20", "do:get:~#after", "1=20 / 1=20" },
    { "col:1=10,1=20", "do:has:1", "true" },
    { "col:1=10,1=20", "do:has:1#after", "1=20 / 1=20" },
    { "col:1=10,1=20", "do:has:2", "false" },
    { "col:1=10,1=20", "do:has:2#after", "1=20 / 1=20" },
    { "col:1=10,1=20", "do:has:9", "false" },
    { "col:1=10,1=20", "do:has:9#after", "1=20 / 1=20" },
    { "col:1=10,1=20", "do:ar:1=10,2=20", "done" },
    { "col:1=10,1=20", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "col:1=10,1=20", "do:ar:~", "!NullPointerException" },
    { "col:1=10,1=20", "do:ar:~#after", "!NullPointerException" },
    { "col:1=10,1=20", "do:ar:3=30,1=11", "done" },
    { "col:1=10,1=20", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "col:1=10,1=20", "do:pia:1=20", "20" },
    { "col:1=10,1=20", "do:pia:1=20#after", "1=20 / 1=20" },
    { "col:1=10,1=20", "do:pia:5=50", "~" },
    { "col:1=10,1=20", "do:pia:5=50#after", "1=20,5=50 / 1=20" },
    { "col:1=10,1=20", "do:rmal:1", "false" },
    { "col:1=10,1=20", "do:rmal:1#after", "1=20 / 1=20" },
    { "col:1=10,1=20", "do:rmal:~", "!NullPointerException" },
    { "col:1=10,1=20", "do:rmal:~#after", "!NullPointerException" },
    { "col:1=10,1=20", "do:ral:1", "true" },
    { "col:1=10,1=20", "do:ral:1#after", " / ~" },
    { "col:1=10,1=20", "do:ral:~", "!NullPointerException" },
    { "col:1=10,1=20", "do:ral:~#after", "!NullPointerException" },
    { "col:1=10,1=20", "do:cl", "done" },
    { "col:1=10,1=20", "do:cl#after", " / ~" },
    { "col:", "str", "{}" },
    { "col:", "size", "0" },
    { "col:", "empty", "true" },
    { "col:", "hash", "0" },
    { "col:", "eldest", "~" },
    { "col:", "it", "" },
    { "col:", "kits", "" },
    { "col:", "vis", "" },
    { "col:", "es", "[]" },
    { "col:", "ks", "[]" },
    { "col:", "vs", "[]" },
    { "col:", "eqself", "true" },
    { "col:", "has:0", "false" },
    { "col:", "has:1", "false" },
    { "col:", "has:2", "false" },
    { "col:", "has:3", "false" },
    { "col:", "has:4", "false" },
    { "col:", "has:5", "false" },
    { "col:", "has:9", "false" },
    { "col:", "has:16", "false" },
    { "col:", "has:17", "false" },
    { "col:", "has:-1", "false" },
    { "col:", "has:-2", "false" },
    { "col:", "has:1000000", "false" },
    { "col:", "hasv:0", "false" },
    { "col:", "hasv:10", "false" },
    { "col:", "hasv:20", "false" },
    { "col:", "hasv:30", "false" },
    { "col:", "hasv:100", "false" },
    { "col:", "hasv:101", "false" },
    { "col:", "hasv:9", "false" },
    { "col:", "hasv:~", "false" },
    { "col:", "hasv:5", "false" },
    { "col:", "cal:1,2", "false" },
    { "col:", "cal:1,9", "false" },
    { "col:", "cal:", "true" },
    { "col:", "cal:~", "!NullPointerException" },
    { "col:", "cal:1,2,3", "false" },
    { "col:", "do:a:1=10", "~" },
    { "col:", "do:a:1=10#after", "1=10 / 1=10" },
    { "col:", "do:a:9=90", "~" },
    { "col:", "do:a:9=90#after", "9=90 / 9=90" },
    { "col:", "do:a:1=99", "~" },
    { "col:", "do:a:1=99#after", "1=99 / 1=99" },
    { "col:", "do:rm:1", "~" },
    { "col:", "do:rm:1#after", " / ~" },
    { "col:", "do:rm:9", "~" },
    { "col:", "do:rm:9#after", " / ~" },
    { "col:", "do:rm:~", "~" },
    { "col:", "do:rm:~#after", " / ~" },
    { "col:", "do:get:1", "~" },
    { "col:", "do:get:1#after", " / ~" },
    { "col:", "do:get:2", "~" },
    { "col:", "do:get:2#after", " / ~" },
    { "col:", "do:get:9", "~" },
    { "col:", "do:get:9#after", " / ~" },
    { "col:", "do:get:~", "~" },
    { "col:", "do:get:~#after", " / ~" },
    { "col:", "do:has:1", "false" },
    { "col:", "do:has:1#after", " / ~" },
    { "col:", "do:has:2", "false" },
    { "col:", "do:has:2#after", " / ~" },
    { "col:", "do:has:9", "false" },
    { "col:", "do:has:9#after", " / ~" },
    { "col:", "do:ar:1=10,2=20", "done" },
    { "col:", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "col:", "do:ar:~", "!NullPointerException" },
    { "col:", "do:ar:~#after", "!NullPointerException" },
    { "col:", "do:ar:3=30,1=11", "done" },
    { "col:", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "col:", "do:pia:1=20", "~" },
    { "col:", "do:pia:1=20#after", "1=20 / 1=20" },
    { "col:", "do:pia:5=50", "~" },
    { "col:", "do:pia:5=50#after", "5=50 / 5=50" },
    { "col:", "do:rmal:1", "false" },
    { "col:", "do:rmal:1#after", " / ~" },
    { "col:", "do:rmal:~", "!NullPointerException" },
    { "col:", "do:rmal:~#after", "!NullPointerException" },
    { "col:", "do:ral:1", "false" },
    { "col:", "do:ral:1#after", " / ~" },
    { "col:", "do:ral:~", "!NullPointerException" },
    { "col:", "do:ral:~#after", "!NullPointerException" },
    { "col:", "do:cl", "done" },
    { "col:", "do:cl#after", " / ~" },
    { "col:~", "str", "!NullPointerException" },
    { "col:~", "size", "!NullPointerException" },
    { "col:~", "empty", "!NullPointerException" },
    { "col:~", "hash", "!NullPointerException" },
    { "col:~", "eldest", "!NullPointerException" },
    { "col:~", "it", "!NullPointerException" },
    { "col:~", "kits", "!NullPointerException" },
    { "col:~", "vis", "!NullPointerException" },
    { "col:~", "es", "!NullPointerException" },
    { "col:~", "ks", "!NullPointerException" },
    { "col:~", "vs", "!NullPointerException" },
    { "col:~", "eqself", "!NullPointerException" },
    { "col:~", "has:0", "!NullPointerException" },
    { "col:~", "has:1", "!NullPointerException" },
    { "col:~", "has:2", "!NullPointerException" },
    { "col:~", "has:3", "!NullPointerException" },
    { "col:~", "has:4", "!NullPointerException" },
    { "col:~", "has:5", "!NullPointerException" },
    { "col:~", "has:9", "!NullPointerException" },
    { "col:~", "has:16", "!NullPointerException" },
    { "col:~", "has:17", "!NullPointerException" },
    { "col:~", "has:-1", "!NullPointerException" },
    { "col:~", "has:-2", "!NullPointerException" },
    { "col:~", "has:1000000", "!NullPointerException" },
    { "col:~", "hasv:0", "!NullPointerException" },
    { "col:~", "hasv:10", "!NullPointerException" },
    { "col:~", "hasv:20", "!NullPointerException" },
    { "col:~", "hasv:30", "!NullPointerException" },
    { "col:~", "hasv:100", "!NullPointerException" },
    { "col:~", "hasv:101", "!NullPointerException" },
    { "col:~", "hasv:9", "!NullPointerException" },
    { "col:~", "hasv:~", "!NullPointerException" },
    { "col:~", "hasv:5", "!NullPointerException" },
    { "col:~", "cal:1,2", "!NullPointerException" },
    { "col:~", "cal:1,9", "!NullPointerException" },
    { "col:~", "cal:", "!NullPointerException" },
    { "col:~", "cal:~", "!NullPointerException" },
    { "col:~", "cal:1,2,3", "!NullPointerException" },
    { "new;a:1=10", "str", "{1=10}" },
    { "new;a:1=10", "size", "1" },
    { "new;a:1=10", "empty", "false" },
    { "new;a:1=10", "hash", "11" },
    { "new;a:1=10", "eldest", "1=10" },
    { "new;a:1=10", "it", "1=10" },
    { "new;a:1=10", "kits", "1" },
    { "new;a:1=10", "vis", "10" },
    { "new;a:1=10", "es", "[1=10]" },
    { "new;a:1=10", "ks", "[1]" },
    { "new;a:1=10", "vs", "[10]" },
    { "new;a:1=10", "eqself", "true" },
    { "new;a:1=10", "has:0", "false" },
    { "new;a:1=10", "has:1", "true" },
    { "new;a:1=10", "has:2", "false" },
    { "new;a:1=10", "has:3", "false" },
    { "new;a:1=10", "has:4", "false" },
    { "new;a:1=10", "has:5", "false" },
    { "new;a:1=10", "has:9", "false" },
    { "new;a:1=10", "has:16", "false" },
    { "new;a:1=10", "has:17", "false" },
    { "new;a:1=10", "has:-1", "false" },
    { "new;a:1=10", "has:-2", "false" },
    { "new;a:1=10", "has:1000000", "false" },
    { "new;a:1=10", "hasv:0", "false" },
    { "new;a:1=10", "hasv:10", "true" },
    { "new;a:1=10", "hasv:20", "false" },
    { "new;a:1=10", "hasv:30", "false" },
    { "new;a:1=10", "hasv:100", "false" },
    { "new;a:1=10", "hasv:101", "false" },
    { "new;a:1=10", "hasv:9", "false" },
    { "new;a:1=10", "hasv:~", "false" },
    { "new;a:1=10", "hasv:5", "false" },
    { "new;a:1=10", "cal:1,2", "false" },
    { "new;a:1=10", "cal:1,9", "false" },
    { "new;a:1=10", "cal:", "true" },
    { "new;a:1=10", "cal:~", "!NullPointerException" },
    { "new;a:1=10", "cal:1,2,3", "false" },
    { "new;a:1=10", "do:a:1=10", "10" },
    { "new;a:1=10", "do:a:1=10#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:a:9=90", "~" },
    { "new;a:1=10", "do:a:9=90#after", "1=10,9=90 / 1=10" },
    { "new;a:1=10", "do:a:1=99", "10" },
    { "new;a:1=10", "do:a:1=99#after", "1=99 / 1=99" },
    { "new;a:1=10", "do:rm:1", "10" },
    { "new;a:1=10", "do:rm:1#after", " / ~" },
    { "new;a:1=10", "do:rm:9", "~" },
    { "new;a:1=10", "do:rm:9#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:rm:~", "~" },
    { "new;a:1=10", "do:rm:~#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:get:1", "10" },
    { "new;a:1=10", "do:get:1#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:get:2", "~" },
    { "new;a:1=10", "do:get:2#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:get:9", "~" },
    { "new;a:1=10", "do:get:9#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:get:~", "~" },
    { "new;a:1=10", "do:get:~#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:has:1", "true" },
    { "new;a:1=10", "do:has:1#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:has:2", "false" },
    { "new;a:1=10", "do:has:2#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:has:9", "false" },
    { "new;a:1=10", "do:has:9#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=10", "do:ar:3=30,1=11", "done" },
    { "new;a:1=10", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "new;a:1=10", "do:pia:1=20", "10" },
    { "new;a:1=10", "do:pia:1=20#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:pia:5=50", "~" },
    { "new;a:1=10", "do:pia:5=50#after", "1=10,5=50 / 1=10" },
    { "new;a:1=10", "do:rmal:1", "false" },
    { "new;a:1=10", "do:rmal:1#after", "1=10 / 1=10" },
    { "new;a:1=10", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=10", "do:ral:1", "true" },
    { "new;a:1=10", "do:ral:1#after", " / ~" },
    { "new;a:1=10", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=10", "do:cl", "done" },
    { "new;a:1=10", "do:cl#after", " / ~" },
    { "new;a:1=10,2=20,3=30", "str", "{1=10, 2=20, 3=30}" },
    { "new;a:1=10,2=20,3=30", "size", "3" },
    { "new;a:1=10,2=20,3=30", "empty", "false" },
    { "new;a:1=10,2=20,3=30", "hash", "62" },
    { "new;a:1=10,2=20,3=30", "eldest", "1=10" },
    { "new;a:1=10,2=20,3=30", "it", "1=10,2=20,3=30" },
    { "new;a:1=10,2=20,3=30", "kits", "1,2,3" },
    { "new;a:1=10,2=20,3=30", "vis", "10,20,30" },
    { "new;a:1=10,2=20,3=30", "es", "[1=10, 2=20, 3=30]" },
    { "new;a:1=10,2=20,3=30", "ks", "[1, 2, 3]" },
    { "new;a:1=10,2=20,3=30", "vs", "[10, 20, 30]" },
    { "new;a:1=10,2=20,3=30", "eqself", "true" },
    { "new;a:1=10,2=20,3=30", "has:0", "false" },
    { "new;a:1=10,2=20,3=30", "has:1", "true" },
    { "new;a:1=10,2=20,3=30", "has:2", "true" },
    { "new;a:1=10,2=20,3=30", "has:3", "true" },
    { "new;a:1=10,2=20,3=30", "has:4", "false" },
    { "new;a:1=10,2=20,3=30", "has:5", "false" },
    { "new;a:1=10,2=20,3=30", "has:9", "false" },
    { "new;a:1=10,2=20,3=30", "has:16", "false" },
    { "new;a:1=10,2=20,3=30", "has:17", "false" },
    { "new;a:1=10,2=20,3=30", "has:-1", "false" },
    { "new;a:1=10,2=20,3=30", "has:-2", "false" },
    { "new;a:1=10,2=20,3=30", "has:1000000", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:0", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:10", "true" },
    { "new;a:1=10,2=20,3=30", "hasv:20", "true" },
    { "new;a:1=10,2=20,3=30", "hasv:30", "true" },
    { "new;a:1=10,2=20,3=30", "hasv:100", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:101", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:9", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:~", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:5", "false" },
    { "new;a:1=10,2=20,3=30", "cal:1,2", "true" },
    { "new;a:1=10,2=20,3=30", "cal:1,9", "false" },
    { "new;a:1=10,2=20,3=30", "cal:", "true" },
    { "new;a:1=10,2=20,3=30", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30", "cal:1,2,3", "true" },
    { "new;a:1=10,2=20,3=30", "do:a:1=10", "10" },
    { "new;a:1=10,2=20,3=30", "do:a:1=10#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:a:9=90", "~" },
    { "new;a:1=10,2=20,3=30", "do:a:9=90#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:a:1=99", "10" },
    { "new;a:1=10,2=20,3=30", "do:a:1=99#after", "1=99,2=20,3=30 / 1=99" },
    { "new;a:1=10,2=20,3=30", "do:rm:1", "10" },
    { "new;a:1=10,2=20,3=30", "do:rm:1#after", "2=20,3=30 / 2=20" },
    { "new;a:1=10,2=20,3=30", "do:rm:9", "~" },
    { "new;a:1=10,2=20,3=30", "do:rm:9#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:rm:~", "~" },
    { "new;a:1=10,2=20,3=30", "do:rm:~#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:get:1", "10" },
    { "new;a:1=10,2=20,3=30", "do:get:1#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:get:2", "20" },
    { "new;a:1=10,2=20,3=30", "do:get:2#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:get:9", "~" },
    { "new;a:1=10,2=20,3=30", "do:get:9#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:get:~", "~" },
    { "new;a:1=10,2=20,3=30", "do:get:~#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:has:1", "true" },
    { "new;a:1=10,2=20,3=30", "do:has:1#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:has:2", "true" },
    { "new;a:1=10,2=20,3=30", "do:has:2#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:has:9", "false" },
    { "new;a:1=10,2=20,3=30", "do:has:9#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20,3=30", "do:ar:1=10,2=20#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30", "do:ar:3=30,1=11", "done" },
    { "new;a:1=10,2=20,3=30", "do:ar:3=30,1=11#after", "1=11,2=20,3=30 / 1=11" },
    { "new;a:1=10,2=20,3=30", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20,3=30", "do:pia:1=20#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20,3=30", "do:pia:5=50#after", "1=10,2=20,3=30,5=50 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:rmal:1", "false" },
    { "new;a:1=10,2=20,3=30", "do:rmal:1#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30", "do:ral:1", "true" },
    { "new;a:1=10,2=20,3=30", "do:ral:1#after", " / ~" },
    { "new;a:1=10,2=20,3=30", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30", "do:cl", "done" },
    { "new;a:1=10,2=20,3=30", "do:cl#after", " / ~" },
    { "new;a:3=30,1=10,2=20", "str", "{3=30, 1=10, 2=20}" },
    { "new;a:3=30,1=10,2=20", "size", "3" },
    { "new;a:3=30,1=10,2=20", "empty", "false" },
    { "new;a:3=30,1=10,2=20", "hash", "62" },
    { "new;a:3=30,1=10,2=20", "eldest", "3=30" },
    { "new;a:3=30,1=10,2=20", "it", "3=30,1=10,2=20" },
    { "new;a:3=30,1=10,2=20", "kits", "3,1,2" },
    { "new;a:3=30,1=10,2=20", "vis", "30,10,20" },
    { "new;a:3=30,1=10,2=20", "es", "[3=30, 1=10, 2=20]" },
    { "new;a:3=30,1=10,2=20", "ks", "[3, 1, 2]" },
    { "new;a:3=30,1=10,2=20", "vs", "[30, 10, 20]" },
    { "new;a:3=30,1=10,2=20", "eqself", "true" },
    { "new;a:3=30,1=10,2=20", "has:0", "false" },
    { "new;a:3=30,1=10,2=20", "has:1", "true" },
    { "new;a:3=30,1=10,2=20", "has:2", "true" },
    { "new;a:3=30,1=10,2=20", "has:3", "true" },
    { "new;a:3=30,1=10,2=20", "has:4", "false" },
    { "new;a:3=30,1=10,2=20", "has:5", "false" },
    { "new;a:3=30,1=10,2=20", "has:9", "false" },
    { "new;a:3=30,1=10,2=20", "has:16", "false" },
    { "new;a:3=30,1=10,2=20", "has:17", "false" },
    { "new;a:3=30,1=10,2=20", "has:-1", "false" },
    { "new;a:3=30,1=10,2=20", "has:-2", "false" },
    { "new;a:3=30,1=10,2=20", "has:1000000", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:0", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:10", "true" },
    { "new;a:3=30,1=10,2=20", "hasv:20", "true" },
    { "new;a:3=30,1=10,2=20", "hasv:30", "true" },
    { "new;a:3=30,1=10,2=20", "hasv:100", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:101", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:9", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:~", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:5", "false" },
    { "new;a:3=30,1=10,2=20", "cal:1,2", "true" },
    { "new;a:3=30,1=10,2=20", "cal:1,9", "false" },
    { "new;a:3=30,1=10,2=20", "cal:", "true" },
    { "new;a:3=30,1=10,2=20", "cal:~", "!NullPointerException" },
    { "new;a:3=30,1=10,2=20", "cal:1,2,3", "true" },
    { "new;a:3=30,1=10,2=20", "do:a:1=10", "10" },
    { "new;a:3=30,1=10,2=20", "do:a:1=10#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:a:9=90", "~" },
    { "new;a:3=30,1=10,2=20", "do:a:9=90#after", "3=30,1=10,2=20,9=90 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:a:1=99", "10" },
    { "new;a:3=30,1=10,2=20", "do:a:1=99#after", "3=30,1=99,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:rm:1", "10" },
    { "new;a:3=30,1=10,2=20", "do:rm:1#after", "3=30,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:rm:9", "~" },
    { "new;a:3=30,1=10,2=20", "do:rm:9#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:rm:~", "~" },
    { "new;a:3=30,1=10,2=20", "do:rm:~#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:get:1", "10" },
    { "new;a:3=30,1=10,2=20", "do:get:1#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:get:2", "20" },
    { "new;a:3=30,1=10,2=20", "do:get:2#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:get:9", "~" },
    { "new;a:3=30,1=10,2=20", "do:get:9#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:get:~", "~" },
    { "new;a:3=30,1=10,2=20", "do:get:~#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:has:1", "true" },
    { "new;a:3=30,1=10,2=20", "do:has:1#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:has:2", "true" },
    { "new;a:3=30,1=10,2=20", "do:has:2#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:has:9", "false" },
    { "new;a:3=30,1=10,2=20", "do:has:9#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:ar:1=10,2=20", "done" },
    { "new;a:3=30,1=10,2=20", "do:ar:1=10,2=20#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:ar:~", "!NullPointerException" },
    { "new;a:3=30,1=10,2=20", "do:ar:~#after", "!NullPointerException" },
    { "new;a:3=30,1=10,2=20", "do:ar:3=30,1=11", "done" },
    { "new;a:3=30,1=10,2=20", "do:ar:3=30,1=11#after", "3=30,1=11,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:pia:1=20", "10" },
    { "new;a:3=30,1=10,2=20", "do:pia:1=20#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:pia:5=50", "~" },
    { "new;a:3=30,1=10,2=20", "do:pia:5=50#after", "3=30,1=10,2=20,5=50 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:rmal:1", "false" },
    { "new;a:3=30,1=10,2=20", "do:rmal:1#after", "3=30,1=10,2=20 / 3=30" },
    { "new;a:3=30,1=10,2=20", "do:rmal:~", "!NullPointerException" },
    { "new;a:3=30,1=10,2=20", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:3=30,1=10,2=20", "do:ral:1", "true" },
    { "new;a:3=30,1=10,2=20", "do:ral:1#after", " / ~" },
    { "new;a:3=30,1=10,2=20", "do:ral:~", "!NullPointerException" },
    { "new;a:3=30,1=10,2=20", "do:ral:~#after", "!NullPointerException" },
    { "new;a:3=30,1=10,2=20", "do:cl", "done" },
    { "new;a:3=30,1=10,2=20", "do:cl#after", " / ~" },
    { "new;a:~=~", "str", "{null=null}" },
    { "new;a:~=~", "size", "1" },
    { "new;a:~=~", "empty", "false" },
    { "new;a:~=~", "hash", "0" },
    { "new;a:~=~", "eldest", "~=~" },
    { "new;a:~=~", "it", "~=~" },
    { "new;a:~=~", "kits", "~" },
    { "new;a:~=~", "vis", "~" },
    { "new;a:~=~", "es", "[null=null]" },
    { "new;a:~=~", "ks", "[null]" },
    { "new;a:~=~", "vs", "[null]" },
    { "new;a:~=~", "eqself", "true" },
    { "new;a:~=~", "has:0", "false" },
    { "new;a:~=~", "has:1", "false" },
    { "new;a:~=~", "has:2", "false" },
    { "new;a:~=~", "has:3", "false" },
    { "new;a:~=~", "has:4", "false" },
    { "new;a:~=~", "has:5", "false" },
    { "new;a:~=~", "has:9", "false" },
    { "new;a:~=~", "has:16", "false" },
    { "new;a:~=~", "has:17", "false" },
    { "new;a:~=~", "has:-1", "false" },
    { "new;a:~=~", "has:-2", "false" },
    { "new;a:~=~", "has:1000000", "false" },
    { "new;a:~=~", "hasv:0", "false" },
    { "new;a:~=~", "hasv:10", "false" },
    { "new;a:~=~", "hasv:20", "false" },
    { "new;a:~=~", "hasv:30", "false" },
    { "new;a:~=~", "hasv:100", "false" },
    { "new;a:~=~", "hasv:101", "false" },
    { "new;a:~=~", "hasv:9", "false" },
    { "new;a:~=~", "hasv:~", "true" },
    { "new;a:~=~", "hasv:5", "false" },
    { "new;a:~=~", "cal:1,2", "false" },
    { "new;a:~=~", "cal:1,9", "false" },
    { "new;a:~=~", "cal:", "true" },
    { "new;a:~=~", "cal:~", "!NullPointerException" },
    { "new;a:~=~", "cal:1,2,3", "false" },
    { "new;a:~=~", "do:a:1=10", "~" },
    { "new;a:~=~", "do:a:1=10#after", "~=~,1=10 / ~=~" },
    { "new;a:~=~", "do:a:9=90", "~" },
    { "new;a:~=~", "do:a:9=90#after", "~=~,9=90 / ~=~" },
    { "new;a:~=~", "do:a:1=99", "~" },
    { "new;a:~=~", "do:a:1=99#after", "~=~,1=99 / ~=~" },
    { "new;a:~=~", "do:rm:1", "~" },
    { "new;a:~=~", "do:rm:1#after", "~=~ / ~=~" },
    { "new;a:~=~", "do:rm:9", "~" },
    { "new;a:~=~", "do:rm:9#after", "~=~ / ~=~" },
    { "new;a:~=~", "do:rm:~", "~" },
    { "new;a:~=~", "do:rm:~#after", " / ~" },
    { "new;a:~=~", "do:get:1", "~" },
    { "new;a:~=~", "do:get:1#after", "~=~ / ~=~" },
    { "new;a:~=~", "do:get:2", "~" },
    { "new;a:~=~", "do:get:2#after", "~=~ / ~=~" },
    { "new;a:~=~", "do:get:9", "~" },
    { "new;a:~=~", "do:get:9#after", "~=~ / ~=~" },
    { "new;a:~=~", "do:get:~", "~" },
    { "new;a:~=~", "do:get:~#after", "~=~ / ~=~" },
    { "new;a:~=~", "do:has:1", "false" },
    { "new;a:~=~", "do:has:1#after", "~=~ / ~=~" },
    { "new;a:~=~", "do:has:2", "false" },
    { "new;a:~=~", "do:has:2#after", "~=~ / ~=~" },
    { "new;a:~=~", "do:has:9", "false" },
    { "new;a:~=~", "do:has:9#after", "~=~ / ~=~" },
    { "new;a:~=~", "do:ar:1=10,2=20", "done" },
    { "new;a:~=~", "do:ar:1=10,2=20#after", "~=~,1=10,2=20 / ~=~" },
    { "new;a:~=~", "do:ar:~", "!NullPointerException" },
    { "new;a:~=~", "do:ar:~#after", "!NullPointerException" },
    { "new;a:~=~", "do:ar:3=30,1=11", "done" },
    { "new;a:~=~", "do:ar:3=30,1=11#after", "~=~,1=11,3=30 / ~=~" },
    { "new;a:~=~", "do:pia:1=20", "~" },
    { "new;a:~=~", "do:pia:1=20#after", "~=~,1=20 / ~=~" },
    { "new;a:~=~", "do:pia:5=50", "~" },
    { "new;a:~=~", "do:pia:5=50#after", "~=~,5=50 / ~=~" },
    { "new;a:~=~", "do:rmal:1", "false" },
    { "new;a:~=~", "do:rmal:1#after", "~=~ / ~=~" },
    { "new;a:~=~", "do:rmal:~", "!NullPointerException" },
    { "new;a:~=~", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:~=~", "do:ral:1", "true" },
    { "new;a:~=~", "do:ral:1#after", " / ~" },
    { "new;a:~=~", "do:ral:~", "!NullPointerException" },
    { "new;a:~=~", "do:ral:~#after", "!NullPointerException" },
    { "new;a:~=~", "do:cl", "done" },
    { "new;a:~=~", "do:cl#after", " / ~" },
    { "new;a:1=~", "str", "{1=null}" },
    { "new;a:1=~", "size", "1" },
    { "new;a:1=~", "empty", "false" },
    { "new;a:1=~", "hash", "1" },
    { "new;a:1=~", "eldest", "1=~" },
    { "new;a:1=~", "it", "1=~" },
    { "new;a:1=~", "kits", "1" },
    { "new;a:1=~", "vis", "~" },
    { "new;a:1=~", "es", "[1=null]" },
    { "new;a:1=~", "ks", "[1]" },
    { "new;a:1=~", "vs", "[null]" },
    { "new;a:1=~", "eqself", "true" },
    { "new;a:1=~", "has:0", "false" },
    { "new;a:1=~", "has:1", "true" },
    { "new;a:1=~", "has:2", "false" },
    { "new;a:1=~", "has:3", "false" },
    { "new;a:1=~", "has:4", "false" },
    { "new;a:1=~", "has:5", "false" },
    { "new;a:1=~", "has:9", "false" },
    { "new;a:1=~", "has:16", "false" },
    { "new;a:1=~", "has:17", "false" },
    { "new;a:1=~", "has:-1", "false" },
    { "new;a:1=~", "has:-2", "false" },
    { "new;a:1=~", "has:1000000", "false" },
    { "new;a:1=~", "hasv:0", "false" },
    { "new;a:1=~", "hasv:10", "false" },
    { "new;a:1=~", "hasv:20", "false" },
    { "new;a:1=~", "hasv:30", "false" },
    { "new;a:1=~", "hasv:100", "false" },
    { "new;a:1=~", "hasv:101", "false" },
    { "new;a:1=~", "hasv:9", "false" },
    { "new;a:1=~", "hasv:~", "true" },
    { "new;a:1=~", "hasv:5", "false" },
    { "new;a:1=~", "cal:1,2", "false" },
    { "new;a:1=~", "cal:1,9", "false" },
    { "new;a:1=~", "cal:", "true" },
    { "new;a:1=~", "cal:~", "!NullPointerException" },
    { "new;a:1=~", "cal:1,2,3", "false" },
    { "new;a:1=~", "do:a:1=10", "~" },
    { "new;a:1=~", "do:a:1=10#after", "1=10 / 1=10" },
    { "new;a:1=~", "do:a:9=90", "~" },
    { "new;a:1=~", "do:a:9=90#after", "1=~,9=90 / 1=~" },
    { "new;a:1=~", "do:a:1=99", "~" },
    { "new;a:1=~", "do:a:1=99#after", "1=99 / 1=99" },
    { "new;a:1=~", "do:rm:1", "~" },
    { "new;a:1=~", "do:rm:1#after", " / ~" },
    { "new;a:1=~", "do:rm:9", "~" },
    { "new;a:1=~", "do:rm:9#after", "1=~ / 1=~" },
    { "new;a:1=~", "do:rm:~", "~" },
    { "new;a:1=~", "do:rm:~#after", "1=~ / 1=~" },
    { "new;a:1=~", "do:get:1", "~" },
    { "new;a:1=~", "do:get:1#after", "1=~ / 1=~" },
    { "new;a:1=~", "do:get:2", "~" },
    { "new;a:1=~", "do:get:2#after", "1=~ / 1=~" },
    { "new;a:1=~", "do:get:9", "~" },
    { "new;a:1=~", "do:get:9#after", "1=~ / 1=~" },
    { "new;a:1=~", "do:get:~", "~" },
    { "new;a:1=~", "do:get:~#after", "1=~ / 1=~" },
    { "new;a:1=~", "do:has:1", "true" },
    { "new;a:1=~", "do:has:1#after", "1=~ / 1=~" },
    { "new;a:1=~", "do:has:2", "false" },
    { "new;a:1=~", "do:has:2#after", "1=~ / 1=~" },
    { "new;a:1=~", "do:has:9", "false" },
    { "new;a:1=~", "do:has:9#after", "1=~ / 1=~" },
    { "new;a:1=~", "do:ar:1=10,2=20", "done" },
    { "new;a:1=~", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "new;a:1=~", "do:ar:~", "!NullPointerException" },
    { "new;a:1=~", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=~", "do:ar:3=30,1=11", "done" },
    { "new;a:1=~", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "new;a:1=~", "do:pia:1=20", "~" },
    { "new;a:1=~", "do:pia:1=20#after", "1=20 / 1=20" },
    { "new;a:1=~", "do:pia:5=50", "~" },
    { "new;a:1=~", "do:pia:5=50#after", "1=~,5=50 / 1=~" },
    { "new;a:1=~", "do:rmal:1", "false" },
    { "new;a:1=~", "do:rmal:1#after", "1=~ / 1=~" },
    { "new;a:1=~", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=~", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=~", "do:ral:1", "true" },
    { "new;a:1=~", "do:ral:1#after", " / ~" },
    { "new;a:1=~", "do:ral:~", "!NullPointerException" },
    { "new;a:1=~", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=~", "do:cl", "done" },
    { "new;a:1=~", "do:cl#after", " / ~" },
    { "new;a:1=10;a:1=20", "str", "{1=20}" },
    { "new;a:1=10;a:1=20", "size", "1" },
    { "new;a:1=10;a:1=20", "empty", "false" },
    { "new;a:1=10;a:1=20", "hash", "21" },
    { "new;a:1=10;a:1=20", "eldest", "1=20" },
    { "new;a:1=10;a:1=20", "it", "1=20" },
    { "new;a:1=10;a:1=20", "kits", "1" },
    { "new;a:1=10;a:1=20", "vis", "20" },
    { "new;a:1=10;a:1=20", "es", "[1=20]" },
    { "new;a:1=10;a:1=20", "ks", "[1]" },
    { "new;a:1=10;a:1=20", "vs", "[20]" },
    { "new;a:1=10;a:1=20", "eqself", "true" },
    { "new;a:1=10;a:1=20", "has:0", "false" },
    { "new;a:1=10;a:1=20", "has:1", "true" },
    { "new;a:1=10;a:1=20", "has:2", "false" },
    { "new;a:1=10;a:1=20", "has:3", "false" },
    { "new;a:1=10;a:1=20", "has:4", "false" },
    { "new;a:1=10;a:1=20", "has:5", "false" },
    { "new;a:1=10;a:1=20", "has:9", "false" },
    { "new;a:1=10;a:1=20", "has:16", "false" },
    { "new;a:1=10;a:1=20", "has:17", "false" },
    { "new;a:1=10;a:1=20", "has:-1", "false" },
    { "new;a:1=10;a:1=20", "has:-2", "false" },
    { "new;a:1=10;a:1=20", "has:1000000", "false" },
    { "new;a:1=10;a:1=20", "hasv:0", "false" },
    { "new;a:1=10;a:1=20", "hasv:10", "false" },
    { "new;a:1=10;a:1=20", "hasv:20", "true" },
    { "new;a:1=10;a:1=20", "hasv:30", "false" },
    { "new;a:1=10;a:1=20", "hasv:100", "false" },
    { "new;a:1=10;a:1=20", "hasv:101", "false" },
    { "new;a:1=10;a:1=20", "hasv:9", "false" },
    { "new;a:1=10;a:1=20", "hasv:~", "false" },
    { "new;a:1=10;a:1=20", "hasv:5", "false" },
    { "new;a:1=10;a:1=20", "cal:1,2", "false" },
    { "new;a:1=10;a:1=20", "cal:1,9", "false" },
    { "new;a:1=10;a:1=20", "cal:", "true" },
    { "new;a:1=10;a:1=20", "cal:~", "!NullPointerException" },
    { "new;a:1=10;a:1=20", "cal:1,2,3", "false" },
    { "new;a:1=10;a:1=20", "do:a:1=10", "20" },
    { "new;a:1=10;a:1=20", "do:a:1=10#after", "1=10 / 1=10" },
    { "new;a:1=10;a:1=20", "do:a:9=90", "~" },
    { "new;a:1=10;a:1=20", "do:a:9=90#after", "1=20,9=90 / 1=20" },
    { "new;a:1=10;a:1=20", "do:a:1=99", "20" },
    { "new;a:1=10;a:1=20", "do:a:1=99#after", "1=99 / 1=99" },
    { "new;a:1=10;a:1=20", "do:rm:1", "20" },
    { "new;a:1=10;a:1=20", "do:rm:1#after", " / ~" },
    { "new;a:1=10;a:1=20", "do:rm:9", "~" },
    { "new;a:1=10;a:1=20", "do:rm:9#after", "1=20 / 1=20" },
    { "new;a:1=10;a:1=20", "do:rm:~", "~" },
    { "new;a:1=10;a:1=20", "do:rm:~#after", "1=20 / 1=20" },
    { "new;a:1=10;a:1=20", "do:get:1", "20" },
    { "new;a:1=10;a:1=20", "do:get:1#after", "1=20 / 1=20" },
    { "new;a:1=10;a:1=20", "do:get:2", "~" },
    { "new;a:1=10;a:1=20", "do:get:2#after", "1=20 / 1=20" },
    { "new;a:1=10;a:1=20", "do:get:9", "~" },
    { "new;a:1=10;a:1=20", "do:get:9#after", "1=20 / 1=20" },
    { "new;a:1=10;a:1=20", "do:get:~", "~" },
    { "new;a:1=10;a:1=20", "do:get:~#after", "1=20 / 1=20" },
    { "new;a:1=10;a:1=20", "do:has:1", "true" },
    { "new;a:1=10;a:1=20", "do:has:1#after", "1=20 / 1=20" },
    { "new;a:1=10;a:1=20", "do:has:2", "false" },
    { "new;a:1=10;a:1=20", "do:has:2#after", "1=20 / 1=20" },
    { "new;a:1=10;a:1=20", "do:has:9", "false" },
    { "new;a:1=10;a:1=20", "do:has:9#after", "1=20 / 1=20" },
    { "new;a:1=10;a:1=20", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10;a:1=20", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10;a:1=20", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10;a:1=20", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=10;a:1=20", "do:ar:3=30,1=11", "done" },
    { "new;a:1=10;a:1=20", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "new;a:1=10;a:1=20", "do:pia:1=20", "20" },
    { "new;a:1=10;a:1=20", "do:pia:1=20#after", "1=20 / 1=20" },
    { "new;a:1=10;a:1=20", "do:pia:5=50", "~" },
    { "new;a:1=10;a:1=20", "do:pia:5=50#after", "1=20,5=50 / 1=20" },
    { "new;a:1=10;a:1=20", "do:rmal:1", "false" },
    { "new;a:1=10;a:1=20", "do:rmal:1#after", "1=20 / 1=20" },
    { "new;a:1=10;a:1=20", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10;a:1=20", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=10;a:1=20", "do:ral:1", "true" },
    { "new;a:1=10;a:1=20", "do:ral:1#after", " / ~" },
    { "new;a:1=10;a:1=20", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10;a:1=20", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=10;a:1=20", "do:cl", "done" },
    { "new;a:1=10;a:1=20", "do:cl#after", " / ~" },
    { "new;a:1=10,2=20;rm:1", "str", "{2=20}" },
    { "new;a:1=10,2=20;rm:1", "size", "1" },
    { "new;a:1=10,2=20;rm:1", "empty", "false" },
    { "new;a:1=10,2=20;rm:1", "hash", "22" },
    { "new;a:1=10,2=20;rm:1", "eldest", "2=20" },
    { "new;a:1=10,2=20;rm:1", "it", "2=20" },
    { "new;a:1=10,2=20;rm:1", "kits", "2" },
    { "new;a:1=10,2=20;rm:1", "vis", "20" },
    { "new;a:1=10,2=20;rm:1", "es", "[2=20]" },
    { "new;a:1=10,2=20;rm:1", "ks", "[2]" },
    { "new;a:1=10,2=20;rm:1", "vs", "[20]" },
    { "new;a:1=10,2=20;rm:1", "eqself", "true" },
    { "new;a:1=10,2=20;rm:1", "has:0", "false" },
    { "new;a:1=10,2=20;rm:1", "has:1", "false" },
    { "new;a:1=10,2=20;rm:1", "has:2", "true" },
    { "new;a:1=10,2=20;rm:1", "has:3", "false" },
    { "new;a:1=10,2=20;rm:1", "has:4", "false" },
    { "new;a:1=10,2=20;rm:1", "has:5", "false" },
    { "new;a:1=10,2=20;rm:1", "has:9", "false" },
    { "new;a:1=10,2=20;rm:1", "has:16", "false" },
    { "new;a:1=10,2=20;rm:1", "has:17", "false" },
    { "new;a:1=10,2=20;rm:1", "has:-1", "false" },
    { "new;a:1=10,2=20;rm:1", "has:-2", "false" },
    { "new;a:1=10,2=20;rm:1", "has:1000000", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:0", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:10", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:20", "true" },
    { "new;a:1=10,2=20;rm:1", "hasv:30", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:100", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:101", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:9", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:~", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:5", "false" },
    { "new;a:1=10,2=20;rm:1", "cal:1,2", "false" },
    { "new;a:1=10,2=20;rm:1", "cal:1,9", "false" },
    { "new;a:1=10,2=20;rm:1", "cal:", "true" },
    { "new;a:1=10,2=20;rm:1", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:1", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;rm:1", "do:a:1=10", "~" },
    { "new;a:1=10,2=20;rm:1", "do:a:1=10#after", "2=20,1=10 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;rm:1", "do:a:9=90#after", "2=20,9=90 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:a:1=99", "~" },
    { "new;a:1=10,2=20;rm:1", "do:a:1=99#after", "2=20,1=99 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:rm:1", "~" },
    { "new;a:1=10,2=20;rm:1", "do:rm:1#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:rm:9", "~" },
    { "new;a:1=10,2=20;rm:1", "do:rm:9#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:rm:~", "~" },
    { "new;a:1=10,2=20;rm:1", "do:rm:~#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:get:1", "~" },
    { "new;a:1=10,2=20;rm:1", "do:get:1#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:get:2", "20" },
    { "new;a:1=10,2=20;rm:1", "do:get:2#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:get:9", "~" },
    { "new;a:1=10,2=20;rm:1", "do:get:9#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:get:~", "~" },
    { "new;a:1=10,2=20;rm:1", "do:get:~#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:has:1", "false" },
    { "new;a:1=10,2=20;rm:1", "do:has:1#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:has:2", "true" },
    { "new;a:1=10,2=20;rm:1", "do:has:2#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:has:9", "false" },
    { "new;a:1=10,2=20;rm:1", "do:has:9#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;rm:1", "do:ar:1=10,2=20#after", "2=20,1=10 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:1", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:1", "do:ar:3=30,1=11", "done" },
    { "new;a:1=10,2=20;rm:1", "do:ar:3=30,1=11#after", "2=20,1=11,3=30 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:pia:1=20", "~" },
    { "new;a:1=10,2=20;rm:1", "do:pia:1=20#after", "2=20,1=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;rm:1", "do:pia:5=50#after", "2=20,5=50 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;rm:1", "do:rmal:1#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rm:1", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:1", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:1", "do:ral:1", "true" },
    { "new;a:1=10,2=20;rm:1", "do:ral:1#after", " / ~" },
    { "new;a:1=10,2=20;rm:1", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:1", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:1", "do:cl", "done" },
    { "new;a:1=10,2=20;rm:1", "do:cl#after", " / ~" },
    { "new;a:1=10,2=20,3=30;rm:2", "str", "{1=10, 3=30}" },
    { "new;a:1=10,2=20,3=30;rm:2", "size", "2" },
    { "new;a:1=10,2=20,3=30;rm:2", "empty", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "hash", "40" },
    { "new;a:1=10,2=20,3=30;rm:2", "eldest", "1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "it", "1=10,3=30" },
    { "new;a:1=10,2=20,3=30;rm:2", "kits", "1,3" },
    { "new;a:1=10,2=20,3=30;rm:2", "vis", "10,30" },
    { "new;a:1=10,2=20,3=30;rm:2", "es", "[1=10, 3=30]" },
    { "new;a:1=10,2=20,3=30;rm:2", "ks", "[1, 3]" },
    { "new;a:1=10,2=20,3=30;rm:2", "vs", "[10, 30]" },
    { "new;a:1=10,2=20,3=30;rm:2", "eqself", "true" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:0", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:1", "true" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:2", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:3", "true" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:4", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:5", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:9", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:16", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:17", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:-1", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:-2", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "has:1000000", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "hasv:0", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "hasv:10", "true" },
    { "new;a:1=10,2=20,3=30;rm:2", "hasv:20", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "hasv:30", "true" },
    { "new;a:1=10,2=20,3=30;rm:2", "hasv:100", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "hasv:101", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "hasv:9", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "hasv:~", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "hasv:5", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "cal:1,2", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "cal:1,9", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "cal:", "true" },
    { "new;a:1=10,2=20,3=30;rm:2", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30;rm:2", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:a:1=10", "10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:a:1=10#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:a:9=90", "~" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:a:9=90#after", "1=10,3=30,9=90 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:a:1=99", "10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:a:1=99#after", "1=99,3=30 / 1=99" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:rm:1", "10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:rm:1#after", "3=30 / 3=30" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:rm:9", "~" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:rm:9#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:rm:~", "~" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:rm:~#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:get:1", "10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:get:1#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:get:2", "~" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:get:2#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:get:9", "~" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:get:9#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:get:~", "~" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:get:~#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:has:1", "true" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:has:1#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:has:2", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:has:2#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:has:9", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:has:9#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:ar:1=10,2=20#after", "1=10,3=30,2=20 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:ar:3=30,1=11", "done" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:pia:1=20#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:pia:5=50#after", "1=10,3=30,5=50 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:rmal:1", "false" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:rmal:1#after", "1=10,3=30 / 1=10" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:ral:1", "true" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:ral:1#after", " / ~" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:cl", "done" },
    { "new;a:1=10,2=20,3=30;rm:2", "do:cl#after", " / ~" },
    { "new;a:1=10,2=20;cl", "str", "{}" },
    { "new;a:1=10,2=20;cl", "size", "0" },
    { "new;a:1=10,2=20;cl", "empty", "true" },
    { "new;a:1=10,2=20;cl", "hash", "0" },
    { "new;a:1=10,2=20;cl", "eldest", "~" },
    { "new;a:1=10,2=20;cl", "it", "" },
    { "new;a:1=10,2=20;cl", "kits", "" },
    { "new;a:1=10,2=20;cl", "vis", "" },
    { "new;a:1=10,2=20;cl", "es", "[]" },
    { "new;a:1=10,2=20;cl", "ks", "[]" },
    { "new;a:1=10,2=20;cl", "vs", "[]" },
    { "new;a:1=10,2=20;cl", "eqself", "true" },
    { "new;a:1=10,2=20;cl", "has:0", "false" },
    { "new;a:1=10,2=20;cl", "has:1", "false" },
    { "new;a:1=10,2=20;cl", "has:2", "false" },
    { "new;a:1=10,2=20;cl", "has:3", "false" },
    { "new;a:1=10,2=20;cl", "has:4", "false" },
    { "new;a:1=10,2=20;cl", "has:5", "false" },
    { "new;a:1=10,2=20;cl", "has:9", "false" },
    { "new;a:1=10,2=20;cl", "has:16", "false" },
    { "new;a:1=10,2=20;cl", "has:17", "false" },
    { "new;a:1=10,2=20;cl", "has:-1", "false" },
    { "new;a:1=10,2=20;cl", "has:-2", "false" },
    { "new;a:1=10,2=20;cl", "has:1000000", "false" },
    { "new;a:1=10,2=20;cl", "hasv:0", "false" },
    { "new;a:1=10,2=20;cl", "hasv:10", "false" },
    { "new;a:1=10,2=20;cl", "hasv:20", "false" },
    { "new;a:1=10,2=20;cl", "hasv:30", "false" },
    { "new;a:1=10,2=20;cl", "hasv:100", "false" },
    { "new;a:1=10,2=20;cl", "hasv:101", "false" },
    { "new;a:1=10,2=20;cl", "hasv:9", "false" },
    { "new;a:1=10,2=20;cl", "hasv:~", "false" },
    { "new;a:1=10,2=20;cl", "hasv:5", "false" },
    { "new;a:1=10,2=20;cl", "cal:1,2", "false" },
    { "new;a:1=10,2=20;cl", "cal:1,9", "false" },
    { "new;a:1=10,2=20;cl", "cal:", "true" },
    { "new;a:1=10,2=20;cl", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;cl", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;cl", "do:a:1=10", "~" },
    { "new;a:1=10,2=20;cl", "do:a:1=10#after", "1=10 / 1=10" },
    { "new;a:1=10,2=20;cl", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;cl", "do:a:9=90#after", "9=90 / 9=90" },
    { "new;a:1=10,2=20;cl", "do:a:1=99", "~" },
    { "new;a:1=10,2=20;cl", "do:a:1=99#after", "1=99 / 1=99" },
    { "new;a:1=10,2=20;cl", "do:rm:1", "~" },
    { "new;a:1=10,2=20;cl", "do:rm:1#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:rm:9", "~" },
    { "new;a:1=10,2=20;cl", "do:rm:9#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:rm:~", "~" },
    { "new;a:1=10,2=20;cl", "do:rm:~#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:get:1", "~" },
    { "new;a:1=10,2=20;cl", "do:get:1#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:get:2", "~" },
    { "new;a:1=10,2=20;cl", "do:get:2#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:get:9", "~" },
    { "new;a:1=10,2=20;cl", "do:get:9#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:get:~", "~" },
    { "new;a:1=10,2=20;cl", "do:get:~#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:has:1", "false" },
    { "new;a:1=10,2=20;cl", "do:has:1#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:has:2", "false" },
    { "new;a:1=10,2=20;cl", "do:has:2#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:has:9", "false" },
    { "new;a:1=10,2=20;cl", "do:has:9#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;cl", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;cl", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;cl", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;cl", "do:ar:3=30,1=11", "done" },
    { "new;a:1=10,2=20;cl", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "new;a:1=10,2=20;cl", "do:pia:1=20", "~" },
    { "new;a:1=10,2=20;cl", "do:pia:1=20#after", "1=20 / 1=20" },
    { "new;a:1=10,2=20;cl", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;cl", "do:pia:5=50#after", "5=50 / 5=50" },
    { "new;a:1=10,2=20;cl", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;cl", "do:rmal:1#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;cl", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;cl", "do:ral:1", "false" },
    { "new;a:1=10,2=20;cl", "do:ral:1#after", " / ~" },
    { "new;a:1=10,2=20;cl", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;cl", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;cl", "do:cl", "done" },
    { "new;a:1=10,2=20;cl", "do:cl#after", " / ~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "str", "{1=10, 2=20, 3=30, 4=40}" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "size", "4" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "empty", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hash", "106" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "eldest", "1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "it", "1=10,2=20,3=30,4=40" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "kits", "1,2,3,4" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "vis", "10,20,30,40" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "es", "[1=10, 2=20, 3=30, 4=40]" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "ks", "[1, 2, 3, 4]" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "vs", "[10, 20, 30, 40]" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "eqself", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:0", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:1", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:2", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:3", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:4", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:5", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:9", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:16", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:17", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:-1", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:-2", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:1000000", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:0", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:10", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:20", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:30", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:100", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:101", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:9", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:~", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:5", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "cal:1,2", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "cal:1,9", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "cal:", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "cal:1,2,3", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:a:1=10", "10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:a:1=10#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:a:9=90#after", "1=10,2=20,3=30,4=40,9=90 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:a:1=99", "10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:a:1=99#after", "1=99,2=20,3=30,4=40 / 1=99" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rm:1", "10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rm:1#after", "2=20,3=30,4=40 / 2=20" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rm:9", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rm:9#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rm:~", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rm:~#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:get:1", "10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:get:1#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:get:2", "20" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:get:2#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:get:9", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:get:9#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:get:~", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:get:~#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:has:1", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:has:1#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:has:2", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:has:2#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:has:9", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:has:9#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ar:1=10,2=20#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ar:3=30,1=11", "done" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ar:3=30,1=11#after", "1=11,2=20,3=30,4=40 / 1=11" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:pia:1=20#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:pia:5=50#after", "1=10,2=20,3=30,4=40,5=50 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rmal:1#after", "1=10,2=20,3=30,4=40 / 1=10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ral:1", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ral:1#after", " / ~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:cl", "done" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:cl#after", " / ~" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "str", "{1=10, 2=99, 3=30}" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "size", "3" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "empty", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "hash", "137" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "eldest", "1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "it", "1=10,2=99,3=30" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "kits", "1,2,3" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "vis", "10,99,30" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "es", "[1=10, 2=99, 3=30]" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "ks", "[1, 2, 3]" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "vs", "[10, 99, 30]" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "eqself", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:0", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:1", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:2", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:3", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:4", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:5", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:9", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:16", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:17", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:-1", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:-2", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "has:1000000", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "hasv:0", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "hasv:10", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "hasv:20", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "hasv:30", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "hasv:100", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "hasv:101", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "hasv:9", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "hasv:~", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "hasv:5", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "cal:1,2", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "cal:1,9", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "cal:", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "cal:1,2,3", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:a:1=10", "10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:a:1=10#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:a:9=90#after", "1=10,2=99,3=30,9=90 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:a:1=99", "10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:a:1=99#after", "1=99,2=99,3=30 / 1=99" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:rm:1", "10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:rm:1#after", "2=99,3=30 / 2=99" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:rm:9", "~" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:rm:9#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:rm:~", "~" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:rm:~#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:get:1", "10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:get:1#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:get:2", "99" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:get:2#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:get:9", "~" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:get:9#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:get:~", "~" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:get:~#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:has:1", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:has:1#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:has:2", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:has:2#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:has:9", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:has:9#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:ar:1=10,2=20#after", "1=10,2=20,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:ar:3=30,1=11", "done" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:ar:3=30,1=11#after", "1=11,2=99,3=30 / 1=11" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:pia:1=20#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:pia:5=50#after", "1=10,2=99,3=30,5=50 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:rmal:1#after", "1=10,2=99,3=30 / 1=10" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:ral:1", "true" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:ral:1#after", " / ~" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:cl", "done" },
    { "new;a:1=10,2=20;ar:2=99,3=30", "do:cl#after", " / ~" },
    { "new;a:1=10,2=20;rmal:1,2", "str", "{1=10, 2=20}" },
    { "new;a:1=10,2=20;rmal:1,2", "size", "2" },
    { "new;a:1=10,2=20;rmal:1,2", "empty", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hash", "33" },
    { "new;a:1=10,2=20;rmal:1,2", "eldest", "1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "it", "1=10,2=20" },
    { "new;a:1=10,2=20;rmal:1,2", "kits", "1,2" },
    { "new;a:1=10,2=20;rmal:1,2", "vis", "10,20" },
    { "new;a:1=10,2=20;rmal:1,2", "es", "[1=10, 2=20]" },
    { "new;a:1=10,2=20;rmal:1,2", "ks", "[1, 2]" },
    { "new;a:1=10,2=20;rmal:1,2", "vs", "[10, 20]" },
    { "new;a:1=10,2=20;rmal:1,2", "eqself", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "has:0", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "has:1", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "has:2", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "has:3", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "has:4", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "has:5", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "has:9", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "has:16", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "has:17", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "has:-1", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "has:-2", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "has:1000000", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:0", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:10", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:20", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:30", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:100", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:101", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:9", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:~", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:5", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "cal:1,2", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "cal:1,9", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "cal:", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:1,2", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "do:a:1=10", "10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:a:1=10#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:a:9=90#after", "1=10,2=20,9=90 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:a:1=99", "10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:a:1=99#after", "1=99,2=20 / 1=99" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rm:1", "10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rm:1#after", "2=20 / 2=20" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rm:9", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rm:9#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rm:~", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rm:~#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:get:1", "10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:get:1#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:get:2", "20" },
    { "new;a:1=10,2=20;rmal:1,2", "do:get:2#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:get:9", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:get:9#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:get:~", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:get:~#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:has:1", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "do:has:1#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:has:2", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "do:has:2#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:has:9", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "do:has:9#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ar:3=30,1=11", "done" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ar:3=30,1=11#after", "1=11,2=20,3=30 / 1=11" },
    { "new;a:1=10,2=20;rmal:1,2", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:pia:1=20#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:pia:5=50#after", "1=10,2=20,5=50 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rmal:1#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ral:1", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ral:1#after", " / ~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:1,2", "do:cl", "done" },
    { "new;a:1=10,2=20;rmal:1,2", "do:cl#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "str", "{}" },
    { "new;a:1=10,2=20;ral:1", "size", "0" },
    { "new;a:1=10,2=20;ral:1", "empty", "true" },
    { "new;a:1=10,2=20;ral:1", "hash", "0" },
    { "new;a:1=10,2=20;ral:1", "eldest", "~" },
    { "new;a:1=10,2=20;ral:1", "it", "" },
    { "new;a:1=10,2=20;ral:1", "kits", "" },
    { "new;a:1=10,2=20;ral:1", "vis", "" },
    { "new;a:1=10,2=20;ral:1", "es", "[]" },
    { "new;a:1=10,2=20;ral:1", "ks", "[]" },
    { "new;a:1=10,2=20;ral:1", "vs", "[]" },
    { "new;a:1=10,2=20;ral:1", "eqself", "true" },
    { "new;a:1=10,2=20;ral:1", "has:0", "false" },
    { "new;a:1=10,2=20;ral:1", "has:1", "false" },
    { "new;a:1=10,2=20;ral:1", "has:2", "false" },
    { "new;a:1=10,2=20;ral:1", "has:3", "false" },
    { "new;a:1=10,2=20;ral:1", "has:4", "false" },
    { "new;a:1=10,2=20;ral:1", "has:5", "false" },
    { "new;a:1=10,2=20;ral:1", "has:9", "false" },
    { "new;a:1=10,2=20;ral:1", "has:16", "false" },
    { "new;a:1=10,2=20;ral:1", "has:17", "false" },
    { "new;a:1=10,2=20;ral:1", "has:-1", "false" },
    { "new;a:1=10,2=20;ral:1", "has:-2", "false" },
    { "new;a:1=10,2=20;ral:1", "has:1000000", "false" },
    { "new;a:1=10,2=20;ral:1", "hasv:0", "false" },
    { "new;a:1=10,2=20;ral:1", "hasv:10", "false" },
    { "new;a:1=10,2=20;ral:1", "hasv:20", "false" },
    { "new;a:1=10,2=20;ral:1", "hasv:30", "false" },
    { "new;a:1=10,2=20;ral:1", "hasv:100", "false" },
    { "new;a:1=10,2=20;ral:1", "hasv:101", "false" },
    { "new;a:1=10,2=20;ral:1", "hasv:9", "false" },
    { "new;a:1=10,2=20;ral:1", "hasv:~", "false" },
    { "new;a:1=10,2=20;ral:1", "hasv:5", "false" },
    { "new;a:1=10,2=20;ral:1", "cal:1,2", "false" },
    { "new;a:1=10,2=20;ral:1", "cal:1,9", "false" },
    { "new;a:1=10,2=20;ral:1", "cal:", "true" },
    { "new;a:1=10,2=20;ral:1", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:1", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;ral:1", "do:a:1=10", "~" },
    { "new;a:1=10,2=20;ral:1", "do:a:1=10#after", "1=10 / 1=10" },
    { "new;a:1=10,2=20;ral:1", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;ral:1", "do:a:9=90#after", "9=90 / 9=90" },
    { "new;a:1=10,2=20;ral:1", "do:a:1=99", "~" },
    { "new;a:1=10,2=20;ral:1", "do:a:1=99#after", "1=99 / 1=99" },
    { "new;a:1=10,2=20;ral:1", "do:rm:1", "~" },
    { "new;a:1=10,2=20;ral:1", "do:rm:1#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:rm:9", "~" },
    { "new;a:1=10,2=20;ral:1", "do:rm:9#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:rm:~", "~" },
    { "new;a:1=10,2=20;ral:1", "do:rm:~#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:get:1", "~" },
    { "new;a:1=10,2=20;ral:1", "do:get:1#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:get:2", "~" },
    { "new;a:1=10,2=20;ral:1", "do:get:2#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:get:9", "~" },
    { "new;a:1=10,2=20;ral:1", "do:get:9#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:get:~", "~" },
    { "new;a:1=10,2=20;ral:1", "do:get:~#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:has:1", "false" },
    { "new;a:1=10,2=20;ral:1", "do:has:1#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:has:2", "false" },
    { "new;a:1=10,2=20;ral:1", "do:has:2#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:has:9", "false" },
    { "new;a:1=10,2=20;ral:1", "do:has:9#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;ral:1", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10,2=20;ral:1", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:1", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:1", "do:ar:3=30,1=11", "done" },
    { "new;a:1=10,2=20;ral:1", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "new;a:1=10,2=20;ral:1", "do:pia:1=20", "~" },
    { "new;a:1=10,2=20;ral:1", "do:pia:1=20#after", "1=20 / 1=20" },
    { "new;a:1=10,2=20;ral:1", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;ral:1", "do:pia:5=50#after", "5=50 / 5=50" },
    { "new;a:1=10,2=20;ral:1", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;ral:1", "do:rmal:1#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:1", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:1", "do:ral:1", "false" },
    { "new;a:1=10,2=20;ral:1", "do:ral:1#after", " / ~" },
    { "new;a:1=10,2=20;ral:1", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:1", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:1", "do:cl", "done" },
    { "new;a:1=10,2=20;ral:1", "do:cl#after", " / ~" },
    { "new;a:1=10;pia:1=20", "str", "{1=10}" },
    { "new;a:1=10;pia:1=20", "size", "1" },
    { "new;a:1=10;pia:1=20", "empty", "false" },
    { "new;a:1=10;pia:1=20", "hash", "11" },
    { "new;a:1=10;pia:1=20", "eldest", "1=10" },
    { "new;a:1=10;pia:1=20", "it", "1=10" },
    { "new;a:1=10;pia:1=20", "kits", "1" },
    { "new;a:1=10;pia:1=20", "vis", "10" },
    { "new;a:1=10;pia:1=20", "es", "[1=10]" },
    { "new;a:1=10;pia:1=20", "ks", "[1]" },
    { "new;a:1=10;pia:1=20", "vs", "[10]" },
    { "new;a:1=10;pia:1=20", "eqself", "true" },
    { "new;a:1=10;pia:1=20", "has:0", "false" },
    { "new;a:1=10;pia:1=20", "has:1", "true" },
    { "new;a:1=10;pia:1=20", "has:2", "false" },
    { "new;a:1=10;pia:1=20", "has:3", "false" },
    { "new;a:1=10;pia:1=20", "has:4", "false" },
    { "new;a:1=10;pia:1=20", "has:5", "false" },
    { "new;a:1=10;pia:1=20", "has:9", "false" },
    { "new;a:1=10;pia:1=20", "has:16", "false" },
    { "new;a:1=10;pia:1=20", "has:17", "false" },
    { "new;a:1=10;pia:1=20", "has:-1", "false" },
    { "new;a:1=10;pia:1=20", "has:-2", "false" },
    { "new;a:1=10;pia:1=20", "has:1000000", "false" },
    { "new;a:1=10;pia:1=20", "hasv:0", "false" },
    { "new;a:1=10;pia:1=20", "hasv:10", "true" },
    { "new;a:1=10;pia:1=20", "hasv:20", "false" },
    { "new;a:1=10;pia:1=20", "hasv:30", "false" },
    { "new;a:1=10;pia:1=20", "hasv:100", "false" },
    { "new;a:1=10;pia:1=20", "hasv:101", "false" },
    { "new;a:1=10;pia:1=20", "hasv:9", "false" },
    { "new;a:1=10;pia:1=20", "hasv:~", "false" },
    { "new;a:1=10;pia:1=20", "hasv:5", "false" },
    { "new;a:1=10;pia:1=20", "cal:1,2", "false" },
    { "new;a:1=10;pia:1=20", "cal:1,9", "false" },
    { "new;a:1=10;pia:1=20", "cal:", "true" },
    { "new;a:1=10;pia:1=20", "cal:~", "!NullPointerException" },
    { "new;a:1=10;pia:1=20", "cal:1,2,3", "false" },
    { "new;a:1=10;pia:1=20", "do:a:1=10", "10" },
    { "new;a:1=10;pia:1=20", "do:a:1=10#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:a:9=90", "~" },
    { "new;a:1=10;pia:1=20", "do:a:9=90#after", "1=10,9=90 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:a:1=99", "10" },
    { "new;a:1=10;pia:1=20", "do:a:1=99#after", "1=99 / 1=99" },
    { "new;a:1=10;pia:1=20", "do:rm:1", "10" },
    { "new;a:1=10;pia:1=20", "do:rm:1#after", " / ~" },
    { "new;a:1=10;pia:1=20", "do:rm:9", "~" },
    { "new;a:1=10;pia:1=20", "do:rm:9#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:rm:~", "~" },
    { "new;a:1=10;pia:1=20", "do:rm:~#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:get:1", "10" },
    { "new;a:1=10;pia:1=20", "do:get:1#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:get:2", "~" },
    { "new;a:1=10;pia:1=20", "do:get:2#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:get:9", "~" },
    { "new;a:1=10;pia:1=20", "do:get:9#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:get:~", "~" },
    { "new;a:1=10;pia:1=20", "do:get:~#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:has:1", "true" },
    { "new;a:1=10;pia:1=20", "do:has:1#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:has:2", "false" },
    { "new;a:1=10;pia:1=20", "do:has:2#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:has:9", "false" },
    { "new;a:1=10;pia:1=20", "do:has:9#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10;pia:1=20", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10;pia:1=20", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1=10;pia:1=20", "do:ar:3=30,1=11", "done" },
    { "new;a:1=10;pia:1=20", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "new;a:1=10;pia:1=20", "do:pia:1=20", "10" },
    { "new;a:1=10;pia:1=20", "do:pia:1=20#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:pia:5=50", "~" },
    { "new;a:1=10;pia:1=20", "do:pia:5=50#after", "1=10,5=50 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:rmal:1", "false" },
    { "new;a:1=10;pia:1=20", "do:rmal:1#after", "1=10 / 1=10" },
    { "new;a:1=10;pia:1=20", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10;pia:1=20", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1=10;pia:1=20", "do:ral:1", "true" },
    { "new;a:1=10;pia:1=20", "do:ral:1#after", " / ~" },
    { "new;a:1=10;pia:1=20", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10;pia:1=20", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1=10;pia:1=20", "do:cl", "done" },
    { "new;a:1=10;pia:1=20", "do:cl#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "str", "{1=10, 2=20, 3=30}" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "size", "3" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "empty", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "hash", "62" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "eldest", "1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "it", "1=10,2=20,3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "kits", "1,2,3" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "vis", "10,20,30" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "es", "[1=10, 2=20, 3=30]" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "ks", "[1, 2, 3]" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "vs", "[10, 20, 30]" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "eqself", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:4", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:16", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:17", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:-1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:-2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "has:1000000", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "hasv:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "hasv:10", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "hasv:20", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "hasv:30", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "hasv:100", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "hasv:101", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "hasv:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "hasv:~", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "hasv:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "cal:1,2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "cal:1,9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "cal:", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "cal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "cal:1,2,3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:a:1=10", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:a:1=10#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:a:9=90", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:a:9=90#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:a:1=99", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:a:1=99#after", "2=20,3=30,1=99 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:rm:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:rm:1#after", "2=20,3=30 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:rm:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:rm:9#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:rm:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:rm:~#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:get:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:get:1#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:get:2", "20" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:get:2#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:get:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:get:9#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:get:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:get:~#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:has:1#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:has:2#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:has:9#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:ar:1=10,2=20#after", "3=30,1=10,2=20 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:ar:3=30,1=11#after", "2=20,1=11,3=30 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:pia:1=20", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:pia:1=20#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:pia:5=50", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:pia:5=50#after", "1=10,2=20,3=30,5=50 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:rmal:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:rmal:1#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:ral:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:ral:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:cl", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30", "do:cl#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "str", "{2=20, 3=30, 1=10}" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "size", "3" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "empty", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "hash", "62" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "eldest", "2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "it", "2=20,3=30,1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "kits", "2,3,1" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "vis", "20,30,10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "es", "[2=20, 3=30, 1=10]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "ks", "[2, 3, 1]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "vs", "[20, 30, 10]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "eqself", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:4", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:16", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:17", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:-1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:-2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "has:1000000", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "hasv:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "hasv:10", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "hasv:20", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "hasv:30", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "hasv:100", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "hasv:101", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "hasv:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "hasv:~", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "hasv:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "cal:1,2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "cal:1,9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "cal:", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "cal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "cal:1,2,3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:a:1=10", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:a:1=10#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:a:9=90", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:a:9=90#after", "2=20,3=30,1=10,9=90 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:a:1=99", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:a:1=99#after", "2=20,3=30,1=99 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:rm:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:rm:1#after", "2=20,3=30 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:rm:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:rm:9#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:rm:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:rm:~#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:get:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:get:1#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:get:2", "20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:get:2#after", "3=30,1=10,2=20 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:get:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:get:9#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:get:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:get:~#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:has:1#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:has:2#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:has:9#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:ar:1=10,2=20#after", "3=30,1=10,2=20 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:ar:3=30,1=11#after", "2=20,1=11,3=30 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:pia:1=20", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:pia:1=20#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:pia:5=50", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:pia:5=50#after", "2=20,3=30,1=10,5=50 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:rmal:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:rmal:1#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:ral:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:ral:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:cl", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:1", "do:cl#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "str", "{1=10, 3=30, 2=20}" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "size", "3" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "empty", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "hash", "62" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "eldest", "1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "it", "1=10,3=30,2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "kits", "1,3,2" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "vis", "10,30,20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "es", "[1=10, 3=30, 2=20]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "ks", "[1, 3, 2]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "vs", "[10, 30, 20]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "eqself", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:4", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:16", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:17", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:-1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:-2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "has:1000000", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "hasv:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "hasv:10", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "hasv:20", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "hasv:30", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "hasv:100", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "hasv:101", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "hasv:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "hasv:~", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "hasv:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "cal:1,2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "cal:1,9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "cal:", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "cal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "cal:1,2,3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:a:1=10", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:a:1=10#after", "3=30,2=20,1=10 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:a:9=90", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:a:9=90#after", "1=10,3=30,2=20,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:a:1=99", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:a:1=99#after", "3=30,2=20,1=99 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:rm:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:rm:1#after", "3=30,2=20 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:rm:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:rm:9#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:rm:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:rm:~#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:get:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:get:1#after", "3=30,2=20,1=10 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:get:2", "20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:get:2#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:get:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:get:9#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:get:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:get:~#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:has:1#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:has:2#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:has:9#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:ar:1=10,2=20#after", "3=30,1=10,2=20 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:ar:3=30,1=11#after", "2=20,1=11,3=30 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:pia:1=20", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:pia:1=20#after", "3=30,2=20,1=10 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:pia:5=50", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:pia:5=50#after", "1=10,3=30,2=20,5=50 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:rmal:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:rmal:1#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:ral:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:ral:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:cl", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:2", "do:cl#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "str", "{1=10, 2=20, 3=30}" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "size", "3" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "empty", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "hash", "62" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "eldest", "1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "it", "1=10,2=20,3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "kits", "1,2,3" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "vis", "10,20,30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "es", "[1=10, 2=20, 3=30]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "ks", "[1, 2, 3]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "vs", "[10, 20, 30]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "eqself", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:4", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:16", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:17", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:-1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:-2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "has:1000000", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "hasv:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "hasv:10", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "hasv:20", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "hasv:30", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "hasv:100", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "hasv:101", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "hasv:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "hasv:~", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "hasv:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "cal:1,2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "cal:1,9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "cal:", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "cal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "cal:1,2,3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:a:1=10", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:a:1=10#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:a:9=90", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:a:9=90#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:a:1=99", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:a:1=99#after", "2=20,3=30,1=99 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:rm:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:rm:1#after", "2=20,3=30 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:rm:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:rm:9#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:rm:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:rm:~#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:get:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:get:1#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:get:2", "20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:get:2#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:get:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:get:9#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:get:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:get:~#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:has:1#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:has:2#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:has:9#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:ar:1=10,2=20#after", "3=30,1=10,2=20 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:ar:3=30,1=11#after", "2=20,1=11,3=30 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:pia:1=20", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:pia:1=20#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:pia:5=50", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:pia:5=50#after", "1=10,2=20,3=30,5=50 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:rmal:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:rmal:1#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:ral:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:ral:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:cl", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;get:9", "do:cl#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "str", "{1=10, 3=30, 2=99}" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "size", "3" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "empty", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "hash", "137" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "eldest", "1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "it", "1=10,3=30,2=99" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "kits", "1,3,2" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "vis", "10,30,99" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "es", "[1=10, 3=30, 2=99]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "ks", "[1, 3, 2]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "vs", "[10, 30, 99]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "eqself", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:4", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:16", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:17", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:-1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:-2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "has:1000000", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "hasv:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "hasv:10", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "hasv:20", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "hasv:30", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "hasv:100", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "hasv:101", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "hasv:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "hasv:~", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "hasv:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "cal:1,2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "cal:1,9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "cal:", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "cal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "cal:1,2,3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:a:1=10", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:a:1=10#after", "3=30,2=99,1=10 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:a:9=90", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:a:9=90#after", "1=10,3=30,2=99,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:a:1=99", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:a:1=99#after", "3=30,2=99,1=99 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:rm:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:rm:1#after", "3=30,2=99 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:rm:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:rm:9#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:rm:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:rm:~#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:get:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:get:1#after", "3=30,2=99,1=10 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:get:2", "99" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:get:2#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:get:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:get:9#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:get:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:get:~#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:has:1#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:has:2#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:has:9#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:ar:1=10,2=20#after", "3=30,1=10,2=20 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:ar:3=30,1=11#after", "2=99,1=11,3=30 / 2=99" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:pia:1=20", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:pia:1=20#after", "3=30,2=99,1=10 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:pia:5=50", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:pia:5=50#after", "1=10,3=30,2=99,5=50 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:rmal:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:rmal:1#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:ral:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:ral:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:cl", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:2=99", "do:cl#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "str", "{1=10, 2=20, 3=30, 9=90}" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "size", "4" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "empty", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "hash", "145" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "eldest", "1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "it", "1=10,2=20,3=30,9=90" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "kits", "1,2,3,9" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "vis", "10,20,30,90" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "es", "[1=10, 2=20, 3=30, 9=90]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "ks", "[1, 2, 3, 9]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "vs", "[10, 20, 30, 90]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "eqself", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:4", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:9", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:16", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:17", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:-1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:-2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "has:1000000", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "hasv:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "hasv:10", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "hasv:20", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "hasv:30", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "hasv:100", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "hasv:101", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "hasv:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "hasv:~", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "hasv:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "cal:1,2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "cal:1,9", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "cal:", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "cal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "cal:1,2,3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:a:1=10", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:a:1=10#after", "2=20,3=30,9=90,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:a:9=90", "90" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:a:9=90#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:a:1=99", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:a:1=99#after", "2=20,3=30,9=90,1=99 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:rm:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:rm:1#after", "2=20,3=30,9=90 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:rm:9", "90" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:rm:9#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:rm:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:rm:~#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:get:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:get:1#after", "2=20,3=30,9=90,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:get:2", "20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:get:2#after", "1=10,3=30,9=90,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:get:9", "90" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:get:9#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:get:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:get:~#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:has:1#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:has:2#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:has:9", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:has:9#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:ar:1=10,2=20#after", "3=30,9=90,1=10,2=20 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:ar:3=30,1=11#after", "2=20,9=90,1=11,3=30 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:pia:1=20", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:pia:1=20#after", "2=20,3=30,9=90,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:pia:5=50", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:pia:5=50#after", "1=10,2=20,3=30,9=90,5=50 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:rmal:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:rmal:1#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:ral:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:ral:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:cl", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;a:9=90", "do:cl#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "str", "{1=10, 2=20, 3=30}" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "size", "3" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "empty", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "hash", "62" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "eldest", "1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "it", "1=10,2=20,3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "kits", "1,2,3" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "vis", "10,20,30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "es", "[1=10, 2=20, 3=30]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "ks", "[1, 2, 3]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "vs", "[10, 20, 30]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "eqself", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:4", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:16", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:17", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:-1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:-2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "has:1000000", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "hasv:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "hasv:10", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "hasv:20", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "hasv:30", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "hasv:100", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "hasv:101", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "hasv:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "hasv:~", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "hasv:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "cal:1,2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "cal:1,9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "cal:", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "cal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "cal:1,2,3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:a:1=10", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:a:1=10#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:a:9=90", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:a:9=90#after", "1=10,2=20,3=30,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:a:1=99", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:a:1=99#after", "2=20,3=30,1=99 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:rm:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:rm:1#after", "2=20,3=30 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:rm:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:rm:9#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:rm:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:rm:~#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:get:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:get:1#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:get:2", "20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:get:2#after", "1=10,3=30,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:get:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:get:9#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:get:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:get:~#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:has:1#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:has:2#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:has:9#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:ar:1=10,2=20#after", "3=30,1=10,2=20 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:ar:3=30,1=11#after", "2=20,1=11,3=30 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:pia:1=20", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:pia:1=20#after", "2=20,3=30,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:pia:5=50", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:pia:5=50#after", "1=10,2=20,3=30,5=50 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:rmal:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:rmal:1#after", "1=10,2=20,3=30 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:ral:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:ral:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:cl", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;has:2", "do:cl#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "str", "{1=10, 3=30, 2=99}" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "size", "3" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "empty", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "hash", "137" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "eldest", "1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "it", "1=10,3=30,2=99" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "kits", "1,3,2" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "vis", "10,30,99" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "es", "[1=10, 3=30, 2=99]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "ks", "[1, 3, 2]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "vs", "[10, 30, 99]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "eqself", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:4", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:16", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:17", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:-1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:-2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "has:1000000", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "hasv:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "hasv:10", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "hasv:20", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "hasv:30", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "hasv:100", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "hasv:101", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "hasv:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "hasv:~", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "hasv:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "cal:1,2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "cal:1,9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "cal:", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "cal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "cal:1,2,3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:a:1=10", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:a:1=10#after", "3=30,2=99,1=10 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:a:9=90", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:a:9=90#after", "1=10,3=30,2=99,9=90 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:a:1=99", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:a:1=99#after", "3=30,2=99,1=99 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:rm:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:rm:1#after", "3=30,2=99 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:rm:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:rm:9#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:rm:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:rm:~#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:get:1", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:get:1#after", "3=30,2=99,1=10 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:get:2", "99" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:get:2#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:get:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:get:9#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:get:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:get:~#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:has:1#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:has:2#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:has:9#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:ar:1=10,2=20#after", "3=30,1=10,2=20 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:ar:3=30,1=11#after", "2=99,1=11,3=30 / 2=99" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:pia:1=20", "10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:pia:1=20#after", "3=30,2=99,1=10 / 3=30" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:pia:5=50", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:pia:5=50#after", "1=10,3=30,2=99,5=50 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:rmal:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:rmal:1#after", "1=10,3=30,2=99 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:ral:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:ral:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:cl", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;rm:2;a:2=99", "do:cl#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "str", "{2=20, 1=11, 3=33}" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "size", "3" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "empty", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "hash", "66" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "eldest", "2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "it", "2=20,1=11,3=33" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "kits", "2,1,3" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "vis", "20,11,33" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "es", "[2=20, 1=11, 3=33]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "ks", "[2, 1, 3]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "vs", "[20, 11, 33]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "eqself", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:4", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:16", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:17", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:-1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:-2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "has:1000000", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "hasv:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "hasv:10", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "hasv:20", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "hasv:30", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "hasv:100", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "hasv:101", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "hasv:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "hasv:~", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "hasv:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "cal:1,2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "cal:1,9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "cal:", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "cal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "cal:1,2,3", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:a:1=10", "11" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:a:1=10#after", "2=20,3=33,1=10 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:a:9=90", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:a:9=90#after", "2=20,1=11,3=33,9=90 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:a:1=99", "11" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:a:1=99#after", "2=20,3=33,1=99 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:rm:1", "11" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:rm:1#after", "2=20,3=33 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:rm:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:rm:9#after", "2=20,1=11,3=33 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:rm:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:rm:~#after", "2=20,1=11,3=33 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:get:1", "11" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:get:1#after", "2=20,3=33,1=11 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:get:2", "20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:get:2#after", "1=11,3=33,2=20 / 1=11" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:get:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:get:9#after", "2=20,1=11,3=33 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:get:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:get:~#after", "2=20,1=11,3=33 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:has:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:has:1#after", "2=20,1=11,3=33 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:has:2", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:has:2#after", "2=20,1=11,3=33 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:has:9#after", "2=20,1=11,3=33 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:ar:1=10,2=20#after", "3=33,1=10,2=20 / 3=33" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:ar:3=30,1=11#after", "2=20,1=11,3=30 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:pia:1=20", "11" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:pia:1=20#after", "2=20,3=33,1=11 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:pia:5=50", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:pia:5=50#after", "2=20,1=11,3=33,5=50 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:rmal:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:rmal:1#after", "2=20,1=11,3=33 / 2=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:ral:1", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:ral:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:cl", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;ar:1=11,3=33", "do:cl#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "str", "{}" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "size", "0" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "empty", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "hash", "0" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "eldest", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "it", "" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "kits", "" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "vis", "" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "es", "[]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "ks", "[]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "vs", "[]" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "eqself", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:3", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:4", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:16", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:17", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:-1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:-2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "has:1000000", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "hasv:0", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "hasv:10", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "hasv:20", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "hasv:30", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "hasv:100", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "hasv:101", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "hasv:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "hasv:~", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "hasv:5", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "cal:1,2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "cal:1,9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "cal:", "true" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "cal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "cal:1,2,3", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:a:1=10", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:a:1=10#after", "1=10 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:a:9=90", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:a:9=90#after", "9=90 / 9=90" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:a:1=99", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:a:1=99#after", "1=99 / 1=99" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:rm:1", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:rm:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:rm:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:rm:9#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:rm:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:rm:~#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:get:1", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:get:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:get:2", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:get:2#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:get:9", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:get:9#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:get:~", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:get:~#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:has:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:has:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:has:2", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:has:2#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:has:9", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:has:9#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:ar:1=10,2=20#after", "1=10,2=20 / 1=10" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:ar:3=30,1=11#after", "1=11,3=30 / 1=11" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:pia:1=20", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:pia:1=20#after", "1=20 / 1=20" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:pia:5=50", "~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:pia:5=50#after", "5=50 / 5=50" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:rmal:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:rmal:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:ral:1", "false" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:ral:1#after", " / ~" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:cl", "done" },
    { "newa:16,0.75;a:1=10,2=20,3=30;cl", "do:cl#after", " / ~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "str", "{0=100, 64=164, 128=228, 192=292, 256=356, 320=420, 384=484, 448=548, 512=612, 576=676, 640=740, 704=804, 768=868, 832=932, 896=996, 960=1060, 1024=1124, 1088=1188, 1152=1252, 1216=1316, 1280=1380, 1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "size", "26" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "empty", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hash", "7224" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "eldest", "0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "it", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "kits", "0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "vis", "100,164,228,292,356,420,484,548,612,676,740,804,868,932,996,1060,1124,1188,1252,1316,1380,101,102,103,104,105" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "es", "[0=100, 64=164, 128=228, 192=292, 256=356, 320=420, 384=484, 448=548, 512=612, 576=676, 640=740, 704=804, 768=868, 832=932, 896=996, 960=1060, 1024=1124, 1088=1188, 1152=1252, 1216=1316, 1280=1380, 1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "ks", "[0, 64, 128, 192, 256, 320, 384, 448, 512, 576, 640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280, 1, 2, 3, 4, 5]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "vs", "[100, 164, 228, 292, 356, 420, 484, 548, 612, 676, 740, 804, 868, 932, 996, 1060, 1124, 1188, 1252, 1316, 1380, 101, 102, 103, 104, 105]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "eqself", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:0", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:2", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:3", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:4", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:5", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:16", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:17", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:-1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:-2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:1000000", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:0", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:10", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:20", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:30", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:100", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:101", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:~", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:5", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:1,2", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:1,9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:1,2,3", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:1=10", "101" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:1=10#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=10,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:9=90", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:9=90#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105,9=90 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:1=99", "101" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:1=99#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=99,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:1", "101" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:9", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:9#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:~", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:~#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:get:1", "101" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:get:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:get:2", "102" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:get:2#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:get:9", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:get:9#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:get:~", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:get:~#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:has:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:has:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:has:2", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:has:2#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:has:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:has:9#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ar:1=10,2=20", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ar:1=10,2=20#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=10,2=20,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ar:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ar:~#after", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ar:3=30,1=11", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ar:3=30,1=11#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=11,2=102,3=30,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:pia:1=20", "101" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:pia:1=20#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:pia:5=50", "105" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:pia:5=50#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rmal:1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rmal:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rmal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ral:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ral:1#after", " / ~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ral:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ral:~#after", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:cl", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:cl#after", " / ~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "str", "{0=100, 64=164, 128=228, 192=292, 256=356, 320=420, 384=484, 448=548, 512=612, 576=676, 640=740, 704=804, 768=868, 832=932, 896=996, 960=1060, 1024=1124, 1088=1188, 1152=1252, 1216=1316, 1280=1380}" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "size", "21" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "empty", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hash", "6708" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "eldest", "0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "it", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "kits", "0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "vis", "100,164,228,292,356,420,484,548,612,676,740,804,868,932,996,1060,1124,1188,1252,1316,1380" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "es", "[0=100, 64=164, 128=228, 192=292, 256=356, 320=420, 384=484, 448=548, 512=612, 576=676, 640=740, 704=804, 768=868, 832=932, 896=996, 960=1060, 1024=1124, 1088=1188, 1152=1252, 1216=1316, 1280=1380]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "ks", "[0, 64, 128, 192, 256, 320, 384, 448, 512, 576, 640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "vs", "[100, 164, 228, 292, 356, 420, 484, 548, 612, 676, 740, 804, 868, 932, 996, 1060, 1124, 1188, 1252, 1316, 1380]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "eqself", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:0", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:3", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:4", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:5", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:16", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:17", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:-1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:-2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:1000000", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:0", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:10", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:20", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:30", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:100", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:101", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:~", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:5", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,2,3", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:1=10", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:1=10#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=10 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:9=90", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:9=90#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,9=90 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:1=99", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:1=99#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=99 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:1", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:9", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:9#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:~", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:~#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:1", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:2", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:2#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:9", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:9#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:~", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:~#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:2#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:9#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:1=10,2=20", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:1=10,2=20#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=10,2=20 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:~#after", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:3=30,1=11", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:3=30,1=11#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=11,3=30 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:pia:1=20", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:pia:1=20#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=20 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:pia:5=50", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:pia:5=50#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,5=50 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:1#after", " / ~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:~#after", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:cl", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:cl#after", " / ~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "str", "{0=100, 64=164, 128=228, 192=292, 256=356, 320=420, 384=484, 448=548, 512=612, 576=676, 640=740, 704=804, 768=868, 832=932, 896=996, 960=1060, 1024=1124, 1088=1188, 1152=1252, 1216=1316, 1280=1380}" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "size", "21" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "empty", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hash", "6708" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "eldest", "0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "it", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "kits", "0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "vis", "100,164,228,292,356,420,484,548,612,676,740,804,868,932,996,1060,1124,1188,1252,1316,1380" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "es", "[0=100, 64=164, 128=228, 192=292, 256=356, 320=420, 384=484, 448=548, 512=612, 576=676, 640=740, 704=804, 768=868, 832=932, 896=996, 960=1060, 1024=1124, 1088=1188, 1152=1252, 1216=1316, 1280=1380]" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "ks", "[0, 64, 128, 192, 256, 320, 384, 448, 512, 576, 640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280]" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "vs", "[100, 164, 228, 292, 356, 420, 484, 548, 612, 676, 740, 804, 868, 932, 996, 1060, 1124, 1188, 1252, 1316, 1380]" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "eqself", "true" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:0", "true" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:1", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:2", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:3", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:4", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:5", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:9", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:16", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:17", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:-1", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:-2", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:1000000", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:0", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:10", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:20", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:30", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:100", "true" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:101", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:9", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:~", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:5", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,2", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,9", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:", "true" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:~", "!NullPointerException" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,2,3", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:1=10", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:1=10#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=10 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:9=90", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:9=90#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,9=90 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:1=99", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:1=99#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=99 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:1", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:9", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:9#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:~", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:~#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:1", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:2", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:2#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:9", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:9#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:~", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:get:~#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:1", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:2", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:2#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:9", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:has:9#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:1=10,2=20", "done" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:1=10,2=20#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=10,2=20 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:~", "!NullPointerException" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:3=30,1=11", "done" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:3=30,1=11#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=11,3=30 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:pia:1=20", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:pia:1=20#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=20 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:pia:5=50", "~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:pia:5=50#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,5=50 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:1", "false" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:1#after", "0=100,64=164,128=228,192=292,256=356,320=420,384=484,448=548,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380 / 0=100" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:~", "!NullPointerException" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:1", "true" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:1#after", " / ~" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:~", "!NullPointerException" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:~#after", "!NullPointerException" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:cl", "done" },
    { "newa:16,0.75;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:cl#after", " / ~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109, 10=110, 11=111, 12=112, 13=113, 14=114, 15=115, 16=116, 17=117, 18=118, 19=119, 20=120, 21=121, 22=122, 23=123, 24=124, 25=125, 26=126, 27=127, 28=128, 29=129, 30=130, 31=131, 32=132}" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "size", "32" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "empty", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hash", "3648" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "eldest", "1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "it", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "kits", "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "vis", "101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127,128,129,130,131,132" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "es", "[1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109, 10=110, 11=111, 12=112, 13=113, 14=114, 15=115, 16=116, 17=117, 18=118, 19=119, 20=120, 21=121, 22=122, 23=123, 24=124, 25=125, 26=126, 27=127, 28=128, 29=129, 30=130, 31=131, 32=132]" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "ks", "[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32]" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "vs", "[101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132]" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "eqself", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:0", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:2", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:4", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:5", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:16", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:17", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:-1", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:-2", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:1000000", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:0", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:10", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:20", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:30", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:100", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:101", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:9", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:~", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:5", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "cal:1,2", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "cal:1,9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "cal:", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "cal:1,2,3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:a:1=10", "101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:a:1=10#after", "1=10,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=10" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:a:9=90", "109" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:a:9=90#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=90,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:a:1=99", "101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:a:1=99#after", "1=99,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=99" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rm:1", "101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rm:1#after", "2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 2=102" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rm:9", "109" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rm:9#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rm:~", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rm:~#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:get:1", "101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:get:1#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:get:2", "102" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:get:2#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:get:9", "109" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:get:9#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:get:~", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:get:~#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:has:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:has:1#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:has:2", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:has:2#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:has:9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:has:9#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ar:1=10,2=20", "done" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ar:1=10,2=20#after", "1=10,2=20,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=10" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ar:~#after", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ar:3=30,1=11", "done" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ar:3=30,1=11#after", "1=11,2=102,3=30,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=11" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:pia:1=20", "101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:pia:1=20#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:pia:5=50", "105" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:pia:5=50#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rmal:1", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rmal:1#after", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132 / 1=101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ral:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ral:1#after", " / ~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ral:~#after", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:cl", "done" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:cl#after", " / ~" },
    { "newc:1;a:1,2,3,4,5", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "newc:1;a:1,2,3,4,5", "size", "5" },
    { "newc:1;a:1,2,3,4,5", "empty", "false" },
    { "newc:1;a:1,2,3,4,5", "hash", "516" },
    { "newc:1;a:1,2,3,4,5", "eldest", "1=101" },
    { "newc:1;a:1,2,3,4,5", "it", "1=101,2=102,3=103,4=104,5=105" },
    { "newc:1;a:1,2,3,4,5", "kits", "1,2,3,4,5" },
    { "newc:1;a:1,2,3,4,5", "vis", "101,102,103,104,105" },
    { "newc:1;a:1,2,3,4,5", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "newc:1;a:1,2,3,4,5", "ks", "[1, 2, 3, 4, 5]" },
    { "newc:1;a:1,2,3,4,5", "vs", "[101, 102, 103, 104, 105]" },
    { "newc:1;a:1,2,3,4,5", "eqself", "true" },
    { "newc:1;a:1,2,3,4,5", "has:0", "false" },
    { "newc:1;a:1,2,3,4,5", "has:1", "true" },
    { "newc:1;a:1,2,3,4,5", "has:2", "true" },
    { "newc:1;a:1,2,3,4,5", "has:3", "true" },
    { "newc:1;a:1,2,3,4,5", "has:4", "true" },
    { "newc:1;a:1,2,3,4,5", "has:5", "true" },
    { "newc:1;a:1,2,3,4,5", "has:9", "false" },
    { "newc:1;a:1,2,3,4,5", "has:16", "false" },
    { "newc:1;a:1,2,3,4,5", "has:17", "false" },
    { "newc:1;a:1,2,3,4,5", "has:-1", "false" },
    { "newc:1;a:1,2,3,4,5", "has:-2", "false" },
    { "newc:1;a:1,2,3,4,5", "has:1000000", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:0", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:10", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:20", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:30", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:100", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:101", "true" },
    { "newc:1;a:1,2,3,4,5", "hasv:9", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:~", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:5", "false" },
    { "newc:1;a:1,2,3,4,5", "cal:1,2", "true" },
    { "newc:1;a:1,2,3,4,5", "cal:1,9", "false" },
    { "newc:1;a:1,2,3,4,5", "cal:", "true" },
    { "newc:1;a:1,2,3,4,5", "cal:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "cal:1,2,3", "true" },
    { "newc:1;a:1,2,3,4,5", "do:a:1=10", "101" },
    { "newc:1;a:1,2,3,4,5", "do:a:1=10#after", "1=10,2=102,3=103,4=104,5=105 / 1=10" },
    { "newc:1;a:1,2,3,4,5", "do:a:9=90", "~" },
    { "newc:1;a:1,2,3,4,5", "do:a:9=90#after", "1=101,2=102,3=103,4=104,5=105,9=90 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:a:1=99", "101" },
    { "newc:1;a:1,2,3,4,5", "do:a:1=99#after", "1=99,2=102,3=103,4=104,5=105 / 1=99" },
    { "newc:1;a:1,2,3,4,5", "do:rm:1", "101" },
    { "newc:1;a:1,2,3,4,5", "do:rm:1#after", "2=102,3=103,4=104,5=105 / 2=102" },
    { "newc:1;a:1,2,3,4,5", "do:rm:9", "~" },
    { "newc:1;a:1,2,3,4,5", "do:rm:9#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:rm:~", "~" },
    { "newc:1;a:1,2,3,4,5", "do:rm:~#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:get:1", "101" },
    { "newc:1;a:1,2,3,4,5", "do:get:1#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:get:2", "102" },
    { "newc:1;a:1,2,3,4,5", "do:get:2#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:get:9", "~" },
    { "newc:1;a:1,2,3,4,5", "do:get:9#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:get:~", "~" },
    { "newc:1;a:1,2,3,4,5", "do:get:~#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:has:1", "true" },
    { "newc:1;a:1,2,3,4,5", "do:has:1#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:has:2", "true" },
    { "newc:1;a:1,2,3,4,5", "do:has:2#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:has:9", "false" },
    { "newc:1;a:1,2,3,4,5", "do:has:9#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:ar:1=10,2=20", "done" },
    { "newc:1;a:1,2,3,4,5", "do:ar:1=10,2=20#after", "1=10,2=20,3=103,4=104,5=105 / 1=10" },
    { "newc:1;a:1,2,3,4,5", "do:ar:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "do:ar:~#after", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "do:ar:3=30,1=11", "done" },
    { "newc:1;a:1,2,3,4,5", "do:ar:3=30,1=11#after", "1=11,2=102,3=30,4=104,5=105 / 1=11" },
    { "newc:1;a:1,2,3,4,5", "do:pia:1=20", "101" },
    { "newc:1;a:1,2,3,4,5", "do:pia:1=20#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:pia:5=50", "105" },
    { "newc:1;a:1,2,3,4,5", "do:pia:5=50#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:rmal:1", "false" },
    { "newc:1;a:1,2,3,4,5", "do:rmal:1#after", "1=101,2=102,3=103,4=104,5=105 / 1=101" },
    { "newc:1;a:1,2,3,4,5", "do:rmal:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "do:rmal:~#after", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "do:ral:1", "true" },
    { "newc:1;a:1,2,3,4,5", "do:ral:1#after", " / ~" },
    { "newc:1;a:1,2,3,4,5", "do:ral:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "do:ral:~#after", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "do:cl", "done" },
    { "newc:1;a:1,2,3,4,5", "do:cl#after", " / ~" },
    { "newc:16,2;a:1,2,3", "str", "{1=101, 2=102, 3=103}" },
    { "newc:16,2;a:1,2,3", "size", "3" },
    { "newc:16,2;a:1,2,3", "empty", "false" },
    { "newc:16,2;a:1,2,3", "hash", "300" },
    { "newc:16,2;a:1,2,3", "eldest", "1=101" },
    { "newc:16,2;a:1,2,3", "it", "1=101,2=102,3=103" },
    { "newc:16,2;a:1,2,3", "kits", "1,2,3" },
    { "newc:16,2;a:1,2,3", "vis", "101,102,103" },
    { "newc:16,2;a:1,2,3", "es", "[1=101, 2=102, 3=103]" },
    { "newc:16,2;a:1,2,3", "ks", "[1, 2, 3]" },
    { "newc:16,2;a:1,2,3", "vs", "[101, 102, 103]" },
    { "newc:16,2;a:1,2,3", "eqself", "true" },
    { "newc:16,2;a:1,2,3", "has:0", "false" },
    { "newc:16,2;a:1,2,3", "has:1", "true" },
    { "newc:16,2;a:1,2,3", "has:2", "true" },
    { "newc:16,2;a:1,2,3", "has:3", "true" },
    { "newc:16,2;a:1,2,3", "has:4", "false" },
    { "newc:16,2;a:1,2,3", "has:5", "false" },
    { "newc:16,2;a:1,2,3", "has:9", "false" },
    { "newc:16,2;a:1,2,3", "has:16", "false" },
    { "newc:16,2;a:1,2,3", "has:17", "false" },
    { "newc:16,2;a:1,2,3", "has:-1", "false" },
    { "newc:16,2;a:1,2,3", "has:-2", "false" },
    { "newc:16,2;a:1,2,3", "has:1000000", "false" },
    { "newc:16,2;a:1,2,3", "hasv:0", "false" },
    { "newc:16,2;a:1,2,3", "hasv:10", "false" },
    { "newc:16,2;a:1,2,3", "hasv:20", "false" },
    { "newc:16,2;a:1,2,3", "hasv:30", "false" },
    { "newc:16,2;a:1,2,3", "hasv:100", "false" },
    { "newc:16,2;a:1,2,3", "hasv:101", "true" },
    { "newc:16,2;a:1,2,3", "hasv:9", "false" },
    { "newc:16,2;a:1,2,3", "hasv:~", "false" },
    { "newc:16,2;a:1,2,3", "hasv:5", "false" },
    { "newc:16,2;a:1,2,3", "cal:1,2", "true" },
    { "newc:16,2;a:1,2,3", "cal:1,9", "false" },
    { "newc:16,2;a:1,2,3", "cal:", "true" },
    { "newc:16,2;a:1,2,3", "cal:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "cal:1,2,3", "true" },
    { "newc:16,2;a:1,2,3", "do:a:1=10", "101" },
    { "newc:16,2;a:1,2,3", "do:a:1=10#after", "1=10,2=102,3=103 / 1=10" },
    { "newc:16,2;a:1,2,3", "do:a:9=90", "~" },
    { "newc:16,2;a:1,2,3", "do:a:9=90#after", "1=101,2=102,3=103,9=90 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:a:1=99", "101" },
    { "newc:16,2;a:1,2,3", "do:a:1=99#after", "1=99,2=102,3=103 / 1=99" },
    { "newc:16,2;a:1,2,3", "do:rm:1", "101" },
    { "newc:16,2;a:1,2,3", "do:rm:1#after", "2=102,3=103 / 2=102" },
    { "newc:16,2;a:1,2,3", "do:rm:9", "~" },
    { "newc:16,2;a:1,2,3", "do:rm:9#after", "1=101,2=102,3=103 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:rm:~", "~" },
    { "newc:16,2;a:1,2,3", "do:rm:~#after", "1=101,2=102,3=103 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:get:1", "101" },
    { "newc:16,2;a:1,2,3", "do:get:1#after", "1=101,2=102,3=103 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:get:2", "102" },
    { "newc:16,2;a:1,2,3", "do:get:2#after", "1=101,2=102,3=103 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:get:9", "~" },
    { "newc:16,2;a:1,2,3", "do:get:9#after", "1=101,2=102,3=103 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:get:~", "~" },
    { "newc:16,2;a:1,2,3", "do:get:~#after", "1=101,2=102,3=103 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:has:1", "true" },
    { "newc:16,2;a:1,2,3", "do:has:1#after", "1=101,2=102,3=103 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:has:2", "true" },
    { "newc:16,2;a:1,2,3", "do:has:2#after", "1=101,2=102,3=103 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:has:9", "false" },
    { "newc:16,2;a:1,2,3", "do:has:9#after", "1=101,2=102,3=103 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:ar:1=10,2=20", "done" },
    { "newc:16,2;a:1,2,3", "do:ar:1=10,2=20#after", "1=10,2=20,3=103 / 1=10" },
    { "newc:16,2;a:1,2,3", "do:ar:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "do:ar:~#after", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "do:ar:3=30,1=11", "done" },
    { "newc:16,2;a:1,2,3", "do:ar:3=30,1=11#after", "1=11,2=102,3=30 / 1=11" },
    { "newc:16,2;a:1,2,3", "do:pia:1=20", "101" },
    { "newc:16,2;a:1,2,3", "do:pia:1=20#after", "1=101,2=102,3=103 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:pia:5=50", "~" },
    { "newc:16,2;a:1,2,3", "do:pia:5=50#after", "1=101,2=102,3=103,5=50 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:rmal:1", "false" },
    { "newc:16,2;a:1,2,3", "do:rmal:1#after", "1=101,2=102,3=103 / 1=101" },
    { "newc:16,2;a:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "do:rmal:~#after", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "do:ral:1", "true" },
    { "newc:16,2;a:1,2,3", "do:ral:1#after", " / ~" },
    { "newc:16,2;a:1,2,3", "do:ral:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "do:ral:~#after", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "do:cl", "done" },
    { "newc:16,2;a:1,2,3", "do:cl#after", " / ~" },
    { "new;a:-1,-2,0,1,2", "str", "{-1=99, -2=98, 0=100, 1=101, 2=102}" },
    { "new;a:-1,-2,0,1,2", "size", "5" },
    { "new;a:-1,-2,0,1,2", "empty", "false" },
    { "new;a:-1,-2,0,1,2", "hash", "100" },
    { "new;a:-1,-2,0,1,2", "eldest", "-1=99" },
    { "new;a:-1,-2,0,1,2", "it", "-1=99,-2=98,0=100,1=101,2=102" },
    { "new;a:-1,-2,0,1,2", "kits", "-1,-2,0,1,2" },
    { "new;a:-1,-2,0,1,2", "vis", "99,98,100,101,102" },
    { "new;a:-1,-2,0,1,2", "es", "[-1=99, -2=98, 0=100, 1=101, 2=102]" },
    { "new;a:-1,-2,0,1,2", "ks", "[-1, -2, 0, 1, 2]" },
    { "new;a:-1,-2,0,1,2", "vs", "[99, 98, 100, 101, 102]" },
    { "new;a:-1,-2,0,1,2", "eqself", "true" },
    { "new;a:-1,-2,0,1,2", "has:0", "true" },
    { "new;a:-1,-2,0,1,2", "has:1", "true" },
    { "new;a:-1,-2,0,1,2", "has:2", "true" },
    { "new;a:-1,-2,0,1,2", "has:3", "false" },
    { "new;a:-1,-2,0,1,2", "has:4", "false" },
    { "new;a:-1,-2,0,1,2", "has:5", "false" },
    { "new;a:-1,-2,0,1,2", "has:9", "false" },
    { "new;a:-1,-2,0,1,2", "has:16", "false" },
    { "new;a:-1,-2,0,1,2", "has:17", "false" },
    { "new;a:-1,-2,0,1,2", "has:-1", "true" },
    { "new;a:-1,-2,0,1,2", "has:-2", "true" },
    { "new;a:-1,-2,0,1,2", "has:1000000", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:0", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:10", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:20", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:30", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:100", "true" },
    { "new;a:-1,-2,0,1,2", "hasv:101", "true" },
    { "new;a:-1,-2,0,1,2", "hasv:9", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:~", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:5", "false" },
    { "new;a:-1,-2,0,1,2", "cal:1,2", "true" },
    { "new;a:-1,-2,0,1,2", "cal:1,9", "false" },
    { "new;a:-1,-2,0,1,2", "cal:", "true" },
    { "new;a:-1,-2,0,1,2", "cal:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "cal:1,2,3", "false" },
    { "new;a:-1,-2,0,1,2", "do:a:1=10", "101" },
    { "new;a:-1,-2,0,1,2", "do:a:1=10#after", "-1=99,-2=98,0=100,1=10,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:a:9=90", "~" },
    { "new;a:-1,-2,0,1,2", "do:a:9=90#after", "-1=99,-2=98,0=100,1=101,2=102,9=90 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:a:1=99", "101" },
    { "new;a:-1,-2,0,1,2", "do:a:1=99#after", "-1=99,-2=98,0=100,1=99,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:rm:1", "101" },
    { "new;a:-1,-2,0,1,2", "do:rm:1#after", "-1=99,-2=98,0=100,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:rm:9", "~" },
    { "new;a:-1,-2,0,1,2", "do:rm:9#after", "-1=99,-2=98,0=100,1=101,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:rm:~", "~" },
    { "new;a:-1,-2,0,1,2", "do:rm:~#after", "-1=99,-2=98,0=100,1=101,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:get:1", "101" },
    { "new;a:-1,-2,0,1,2", "do:get:1#after", "-1=99,-2=98,0=100,1=101,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:get:2", "102" },
    { "new;a:-1,-2,0,1,2", "do:get:2#after", "-1=99,-2=98,0=100,1=101,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:get:9", "~" },
    { "new;a:-1,-2,0,1,2", "do:get:9#after", "-1=99,-2=98,0=100,1=101,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:get:~", "~" },
    { "new;a:-1,-2,0,1,2", "do:get:~#after", "-1=99,-2=98,0=100,1=101,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:has:1", "true" },
    { "new;a:-1,-2,0,1,2", "do:has:1#after", "-1=99,-2=98,0=100,1=101,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:has:2", "true" },
    { "new;a:-1,-2,0,1,2", "do:has:2#after", "-1=99,-2=98,0=100,1=101,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:has:9", "false" },
    { "new;a:-1,-2,0,1,2", "do:has:9#after", "-1=99,-2=98,0=100,1=101,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:ar:1=10,2=20", "done" },
    { "new;a:-1,-2,0,1,2", "do:ar:1=10,2=20#after", "-1=99,-2=98,0=100,1=10,2=20 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:ar:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "do:ar:~#after", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "do:ar:3=30,1=11", "done" },
    { "new;a:-1,-2,0,1,2", "do:ar:3=30,1=11#after", "-1=99,-2=98,0=100,1=11,2=102,3=30 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:pia:1=20", "101" },
    { "new;a:-1,-2,0,1,2", "do:pia:1=20#after", "-1=99,-2=98,0=100,1=101,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:pia:5=50", "~" },
    { "new;a:-1,-2,0,1,2", "do:pia:5=50#after", "-1=99,-2=98,0=100,1=101,2=102,5=50 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:rmal:1", "false" },
    { "new;a:-1,-2,0,1,2", "do:rmal:1#after", "-1=99,-2=98,0=100,1=101,2=102 / -1=99" },
    { "new;a:-1,-2,0,1,2", "do:rmal:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "do:rmal:~#after", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "do:ral:1", "true" },
    { "new;a:-1,-2,0,1,2", "do:ral:1#after", " / ~" },
    { "new;a:-1,-2,0,1,2", "do:ral:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "do:ral:~#after", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "do:cl", "done" },
    { "new;a:-1,-2,0,1,2", "do:cl#after", " / ~" },
};


//---- What java answered, asked of this table ----------------------------

static const Integer LHM_ROWS_LEN = sizeof(LHM_ROWS)/sizeof(LHM_ROWS[0]);

/** An ECode -> the name java gives it. */
static String NameOf(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("!NoSuchElementException");
    }
    if (ec == como::core::E_CLASS_CAST_EXCEPTION) {
        return String("!ClassCastException");
    }
    return String("!OtherFailure");
}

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

/** "1" -> a boxed 1; "~" is the handle that is not there. */
static AutoPtr<IInterface> BoxFromToken(
    /* [in] */ const char* t)
{
    if (strcmp(t, "~") == 0) {
        return AutoPtr<IInterface>(nullptr);
    }
    return CoreUtils::Box((Integer) atoi(t));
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

/** "1=10,2=20" builds the table a pair is put into; "~" is the one not there. */
static ECode MapOf(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<IMap>& out)
{
    if (strcmp(spec, "~") == 0) {
        out = nullptr;
        return NOERROR;
    }
    AutoPtr<IHashMap> m;
    FAIL_RETURN(CHashMap::New(IID_IHashMap, (IInterface**)&m));
    if (spec[0] != 0) {
        for (const char* p = spec; ; ) {
            const char* q = strchr(p, ',');
            const char* e = strchr(p, '=');
            Integer plen = q ? (Integer)(q - p) : (Integer)strlen(p);
            if (e != nullptr && (q == nullptr || e < q)) {
                plen = (Integer)(e - p);
            }
            char kbuf[32];
            if (plen >= (Integer)sizeof(kbuf)) {
                plen = (Integer)sizeof(kbuf) - 1;
            }
            memcpy(kbuf, p, plen);
            kbuf[plen] = 0;
            AutoPtr<IInterface> k = BoxFromToken(kbuf);
            AutoPtr<IInterface> val;
            if (e == nullptr) {
                Integer iv = (k == nullptr) ? 0 : CoreUtils::Unbox(IInteger::Probe(k));
                val = CoreUtils::Box(iv + 100);
            } else {
                const char* vstart = e + 1;
                const char* vend = q ? q : vstart + strlen(vstart);
                Integer vlen = (Integer)(vend - vstart);
                char vbuf[32];
                if (vlen >= (Integer)sizeof(vbuf)) {
                    vlen = (Integer)sizeof(vbuf) - 1;
                }
                memcpy(vbuf, vstart, vlen);
                vbuf[vlen] = 0;
                val = BoxFromToken(vbuf);
            }
            FAIL_RETURN(m->Put(k, val, nullptr));
            if (!q) {
                break;
            }
            p = q + 1;
        }
    }
    out = IMap::Probe(m);
    return NOERROR;
}

/** "1,2,3" builds a CArrayList; "~" is the one not there. */
static ECode ListOf(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<ICollection>& out)
{
    if (strcmp(spec, "~") == 0) {
        out = nullptr;
        return NOERROR;
    }
    AutoPtr<ICollection> c;
    FAIL_RETURN(CArrayList::New(IID_ICollection, (IInterface**)&c));
    if (spec[0] != 0) {
        for (const char* p = spec; ; ) {
            const char* q = strchr(p, ',');
            Integer len = q ? (Integer)(q - p) : (Integer)strlen(p);
            char buf[32];
            if (len >= (Integer)sizeof(buf)) {
                len = (Integer)sizeof(buf) - 1;
            }
            memcpy(buf, p, len);
            buf[len] = 0;
            FAIL_RETURN(c->Add(BoxFromToken(buf)));
            if (!q) {
                break;
            }
            p = q + 1;
        }
    }
    out = c;
    return NOERROR;
}

/** One op applied to m. "" went through, "!Xxx" was refused, otherwise
    what it handed back. */
static String DoOp(
    /* [in] */ IMap* m,
    /* [in] */ const char* op)
{
    if (m == nullptr) {
        return String("");
    }
    const char* colon = strchr(op, ':');
    String tag = colon ? String(op, (Integer)(colon - op)) : String(op);
    String tail = colon ? String(colon + 1) : String("");
    if (tag.Equals(String("a"))) {
        String prev = String("");
        for (const char* p = tail.string(); ; ) {
            const char* q = strchr(p, ',');
            const char* e = strchr(p, '=');
            const char* sep = (q != nullptr && (e == nullptr || q < e)) ? q : e;
            Integer plen = sep ? (Integer)(sep - p) : (Integer)strlen(p);
            char kbuf[32];
            if (plen >= (Integer)sizeof(kbuf)) {
                plen = (Integer)sizeof(kbuf) - 1;
            }
            memcpy(kbuf, p, plen);
            kbuf[plen] = 0;
            AutoPtr<IInterface> k = BoxFromToken(kbuf);
            AutoPtr<IInterface> val;
            if (e == nullptr || (q != nullptr && q < e)) {
                Integer iv = (k == nullptr) ? 0 : CoreUtils::Unbox(IInteger::Probe(k));
                val = CoreUtils::Box(iv + 100);
            } else {
                const char* vstart = e + 1;
                const char* vend = q ? q : vstart + strlen(vstart);
                Integer vlen = (Integer)(vend - vstart);
                char vbuf[32];
                if (vlen >= (Integer)sizeof(vbuf)) {
                    vlen = (Integer)sizeof(vbuf) - 1;
                }
                memcpy(vbuf, vstart, vlen);
                vbuf[vlen] = 0;
                val = BoxFromToken(vbuf);
            }
            AutoPtr<IInterface> pv;
            ECode ec = m->Put(k, val, &pv);
            if (FAILED(ec)) {
                return NameOf(ec);
            }
            prev = SayBoxed(pv);
            if (!q) {
                break;
            }
            p = q + 1;
        }
        return prev;
    }
    if (tag.Equals(String("rm"))) {
        String prev = String("");
        for (const char* p = tail.string(); ; ) {
            const char* q = strchr(p, ',');
            Integer len = q ? (Integer)(q - p) : (Integer)strlen(p);
            char buf[32];
            if (len >= (Integer)sizeof(buf)) {
                len = (Integer)sizeof(buf) - 1;
            }
            memcpy(buf, p, len);
            buf[len] = 0;
            AutoPtr<IInterface> pv;
            ECode ec = m->Remove(BoxFromToken(buf), &pv);
            if (FAILED(ec)) {
                return NameOf(ec);
            }
            prev = SayBoxed(pv);
            if (!q) {
                break;
            }
            p = q + 1;
        }
        return prev;
    }
    if (tag.Equals(String("get"))) {
        // Reading a pair out is a use of it, and this table may be one that
        // keeps the order of the last use.
        AutoPtr<IInterface> v;
        ECode ec = m->Get(BoxFromToken(tail.string()), v);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(v);
    }
    if (tag.Equals(String("has"))) {
        // Asking whether a key is there is not a use of it, and does not
        // move it.
        Boolean r = false;
        ECode ec = m->ContainsKey(BoxFromToken(tail.string()), r);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    if (tag.Equals(String("pia"))) {
        const char* e = strchr(tail.string(), '=');
        AutoPtr<IInterface> k;
        AutoPtr<IInterface> val;
        if (e == nullptr) {
            k = BoxFromToken(tail.string());
            Integer iv = (k == nullptr) ? 0 : CoreUtils::Unbox(IInteger::Probe(k));
            val = CoreUtils::Box(iv + 100);
        } else {
            Integer klen = (Integer)(e - tail.string());
            char kbuf[32];
            if (klen >= (Integer)sizeof(kbuf)) {
                klen = (Integer)sizeof(kbuf) - 1;
            }
            memcpy(kbuf, tail.string(), klen);
            kbuf[klen] = 0;
            k = BoxFromToken(kbuf);
            val = BoxFromToken(e + 1);
        }
        AutoPtr<IInterface> pv;
        ECode ec = m->PutIfAbsent(k, val, &pv);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(pv);
    }
    if (tag.Equals(String("ar"))) {
        AutoPtr<IMap> src;
        ECode ec = MapOf(tail.string(), src);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        ec = m->PutAll(IMap::Probe(src));
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String("");
    }
    if (tag.Equals(String("rmal")) || tag.Equals(String("ral"))) {
        AutoPtr<ICollection> c;
        ECode ec = ListOf(tail.string(), c);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        AutoPtr<ICollection> vs;
        if (FAILED(m->GetValues(vs))) {
            return String("!GetValuesFailure");
        }
        Boolean changed = false;
        if (tag.Equals(String("rmal"))) {
            ec = vs->RemoveAll(c.Get(), &changed);
        } else {
            ec = vs->RetainAll(c.Get(), &changed);
        }
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(changed ? "true" : "false");
    }
    if (tag.Equals(String("cl"))) {
        ECode ec = m->Clear();
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String("");
    }
    return String("");
}

/** Builds a LinkedHashMap from a spec. "" all the way; "!Xxx" means some op
    was refused on the way. */
static String Build(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<ILinkedHashMap>& out)
{
    out = nullptr;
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
            ECode ec;
            if (tag.Equals(String("new"))) {
                ec = CLinkedHashMap::New(IID_ILinkedHashMap, (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else if (tag.Equals(String("newc"))) {
                Integer c = tail.IndexOf(',');
                if (c < 0) {
                    ec = CLinkedHashMap::New((Integer) atoi(tail.string()),
                            IID_ILinkedHashMap, (IInterface**)&out);
                } else {
                    String lf = tail.Substring(c + 1);
                    Float f = lf.Equals(String("n")) ?
                            std::numeric_limits<Float>::quiet_NaN() :
                            (Float) atof(lf.string());
                    ec = CLinkedHashMap::New(
                            (Integer) atoi(tail.Substring(0, c).string()), f,
                            IID_ILinkedHashMap, (IInterface**)&out);
                }
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else if (tag.Equals(String("newa"))) {
                // The table that keeps the order of the last use: the fourth
                // thing told to it is true.
                Integer c = tail.IndexOf(',');
                String lf = tail.Substring(c + 1);
                Float f = lf.Equals(String("n")) ?
                        std::numeric_limits<Float>::quiet_NaN() :
                        (Float) atof(lf.string());
                ec = CLinkedHashMap::New(
                        (Integer) atoi(tail.Substring(0, c).string()), f, true,
                        IID_ILinkedHashMap, (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else if (tag.Equals(String("col"))) {
                AutoPtr<IMap> src;
                ec = MapOf(tail.string(), src);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
                ec = CLinkedHashMap::New(IMap::Probe(src), IID_ILinkedHashMap,
                        (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else {
                String r = DoOp(IMap::Probe(out), one.string());
                if (r.StartsWith(String("!"))) {
                    return r;
                }
            }
        }
        i = end < len ? end + 1 : len;
    }
    return String("");
}

static String SayWalkEntry(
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
        IMapEntry* e = IMapEntry::Probe(obj);
        AutoPtr<IInterface> k, v;
        if (e == nullptr
                || FAILED(e->GetKey(k))
                || FAILED(e->GetValue(v))) {
            return String("!EntryFailure");
        }
        if (out.GetLength() > 0) {
            out = out + String(",");
        }
        out = out + SayBoxed(k) + String("=") + SayBoxed(v);
    }
    return out;
}

static String SayWalkIt(
    /* [in] */ ICollection* c)
{
    if (c == nullptr) {
        return String("!NoCollection");
    }
    AutoPtr<IIterator> it;
    if (FAILED(c->GetIterator(it))) {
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
        out = out + SayBoxed(obj);
    }
    return out;
}

/** The oldest pair of m, written "k=v"; "~" when it holds none. */
static String SayEldest(
    /* [in] */ ILinkedHashMap* m)
{
    AutoPtr<IMapEntry> e;
    if (FAILED(m->GetEldest(e))) {
        return String("!EldestFailure");
    }
    if (e == nullptr) {
        return String("~");
    }
    AutoPtr<IInterface> k, v;
    if (FAILED(e->GetKey(k)) || FAILED(e->GetValue(v))) {
        return String("!EntryFailure");
    }
    return SayBoxed(k) + String("=") + SayBoxed(v);
}

static String OneAnswer(
    /* [in] */ IMap* m,
    /* [in] */ const char* q)
{
    if (m == nullptr) {
        return String("!NoMap");
    }

    const char* colon = strchr(q, ':');
    String tag = colon ? String(q, (Integer)(colon - q)) : String(q);
    String tail = colon ? String(colon + 1) : String("");
    if (tag.Equals(String("str"))) {
        return Object::ToString((IInterface*) m);
    }
    if (tag.Equals(String("size"))) {
        Integer sz;
        if (FAILED(m->GetSize(sz))) {
            return String("!SizeFailure");
        }
        return SayInt(sz);
    }
    if (tag.Equals(String("empty"))) {
        Boolean e;
        if (FAILED(m->IsEmpty(e))) {
            return String("!EmptyFailure");
        }
        return String(e ? "true" : "false");
    }
    if (tag.Equals(String("hash"))) {
        Long h;
        if (FAILED(m->GetHashCode(h))) {
            return String("!HashFailure");
        }
        return SayLong(h);
    }
    if (tag.Equals(String("eqself"))) {
        Boolean same = false;
        ECode ec = m->Equals((IInterface*) m, same);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(same ? "true" : "false");
    }
    if (tag.Equals(String("eldest"))) {
        return SayEldest(ILinkedHashMap::Probe(m));
    }
    if (tag.Equals(String("it"))) {
        return SayWalkEntry(m);
    }
    if (tag.Equals(String("kits"))) {
        AutoPtr<ISet> ks;
        if (FAILED(m->GetKeySet(ks))) {
            return String("!KeySetFailure");
        }
        return SayWalkIt(ICollection::Probe((IInterface*)ks.Get()));
    }
    if (tag.Equals(String("vis"))) {
        AutoPtr<ICollection> vs;
        if (FAILED(m->GetValues(vs))) {
            return String("!ValuesFailure");
        }
        return SayWalkIt(vs);
    }
    if (tag.Equals(String("es"))) {
        AutoPtr<ISet> es;
        if (FAILED(m->GetEntrySet(es))) {
            return String("!EntrySetFailure");
        }
        return Object::ToString((IInterface*) es.Get());
    }
    if (tag.Equals(String("ks"))) {
        AutoPtr<ISet> ks;
        if (FAILED(m->GetKeySet(ks))) {
            return String("!KeySetFailure");
        }
        return Object::ToString((IInterface*) ks.Get());
    }
    if (tag.Equals(String("vs"))) {
        AutoPtr<ICollection> vs;
        if (FAILED(m->GetValues(vs))) {
            return String("!ValuesFailure");
        }
        return Object::ToString((IInterface*) vs.Get());
    }
    if (tag.Equals(String("has"))) {
        Boolean r = false;
        ECode ec = m->ContainsKey(BoxFromToken(tail.string()), r);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    if (tag.Equals(String("hasv"))) {
        Boolean r = false;
        ECode ec = m->ContainsValue(BoxFromToken(tail.string()), r);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    if (tag.Equals(String("cal"))) {
        AutoPtr<ICollection> c;
        ECode ec = ListOf(tail.string(), c);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        AutoPtr<ISet> ks;
        if (FAILED(m->GetKeySet(ks))) {
            return String("!KeySetFailure");
        }
        Boolean r = false;
        ec = ks->ContainsAll(ICollection::Probe((IInterface*)c.Get()), r);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    return String("!UnknownAsk");
}

/**
 * Every row of what java answered for a table of pairs that keeps the order
 * they were put in, /home/xilong/hd8t/tmp/jprobe/lhm59.txt, asked of this one.
 */
TEST(LinkedHashMapTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes)
{
    for (Integer i = 0;  i < LHM_ROWS_LEN;  i++) {
        AutoPtr<ILinkedHashMap> map;
        String trouble = Build(LHM_ROWS[i].spec, map);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        }
        else if (strncmp(LHM_ROWS[i].ask, "do:", 3) == 0) {
            String what = String(LHM_ROWS[i].ask + 3);
            Integer hash = what.IndexOf("#after");
            if (hash >= 0) {
                // What the table looks like once the thing has been done to it.
                String r = DoOp(IMap::Probe(map), what.Substring(0, hash).string());
                if (r.StartsWith(String("!"))) {
                    got = r;
                }
                else {
                    got = SayWalkEntry(IMap::Probe(map)) + String(" / ")
                            + SayEldest(map);
                }
            }
            else {
                got = DoOp(IMap::Probe(map), what.string());
                if (got.GetLength() == 0) {
                    got = String("done");
                }
            }
        }
        else {
            got = OneAnswer(IMap::Probe(map), LHM_ROWS[i].ask);
        }
        String expected(LHM_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected))
                << "spec=" << LHM_ROWS[i].spec
                << " ask=" << LHM_ROWS[i].ask
                << " expected=" << LHM_ROWS[i].answer
                << " got=" << got.string();
    }
}


/**
 * A table that lets the eldest pair go of once it holds more than two. java's
 * LinkedHashMap does this through removeEldestEntry, which a subclass answers -
 * and that path had no test at all, the base one always answering "no".
 */
class MapThatKeepsOnlyTwo
    : public LinkedHashMap
{
public:
    COMO_INTERFACE_DECL()

    Boolean RemoveEldestEntry(
        /* [in] */ IMapEntry* eldest) override
    {
        Integer size = -1;
        GetSize(size);
        return size > 2;
    }

    // Nothing is asked to make a copy of this one.
    ECode Clone(
        /* [in] */ const InterfaceID& iid,
        /* [out] */ IInterface** object) override
    {
        return como::E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(MapThatKeepsOnlyTwo, LinkedHashMap, ILinkedHashMap);

TEST(LinkedHashMapTest, TheEldestIsLetGoOfWhenTheTableSaysTo)
{
    AutoPtr<MapThatKeepsOnlyTwo> made = new MapThatKeepsOnlyTwo();
    ASSERT_NE(nullptr, made.Get());
    AutoPtr<IMap> map = IMap::Probe((IInterface*)(IMap*)made.Get());
    ASSERT_NE(nullptr, map.Get());

    for (Integer i = 1; i <= 4; i++) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(i * 10)));
        Integer size = -1;
        EXPECT_EQ(NOERROR, map->GetSize(size));
        EXPECT_EQ((i < 2) ? i : 2, size) << "after " << i << " pairs";
    }

    // The first two went: what is left is the last two, in that order.
    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, map->Get(BoxInt(1), value));
    EXPECT_EQ(nullptr, value.Get()) << "the eldest pair was let go of";
    EXPECT_EQ(NOERROR, map->Get(BoxInt(3), value));
    EXPECT_EQ(30, UnboxInt(value));

    Array<Integer> keys = WalkKeys(map);
    ASSERT_EQ(2, keys.GetLength());
    EXPECT_EQ(3, keys[0]);
    EXPECT_EQ(4, keys[1]);

    // A pair that is already there is put in place: nothing is let go of and
    // the order stays as it was.
    EXPECT_EQ(NOERROR, map->Put(BoxInt(3), BoxInt(33)));
    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);
    keys = WalkKeys(map);
    ASSERT_EQ(2, keys.GetLength());
    EXPECT_EQ(3, keys[0]);
    EXPECT_EQ(4, keys[1]);
    EXPECT_EQ(NOERROR, map->Get(BoxInt(3), value));
    EXPECT_EQ(33, UnboxInt(value));
}

//---- What java answers to a scripted run over a map that keeps the last read last ----

using como::util::IIterator;
using como::util::IMap;
using como::util::ISet;

/** The keys of the map in the order it walks them, as `1,2,3`. */
static String KeysInOrderOf(
    /* [in] */ IMap* map)
{
    AutoPtr<ISet> keys;
    if (FAILED(map->GetKeySet(keys)) || (nullptr == keys.Get())) {
        return String("?");
    }

    AutoPtr<IIterator> it;
    if (FAILED(keys->GetIterator(it)) || (nullptr == it.Get())) {
        return String("?");
    }

    String seen("");
    Boolean more = false;
    while (it->HasNext(more), more) {
        AutoPtr<IInterface> one;
        if (FAILED(it->Next(one))) {
            return String("?");
        }
        if (seen.GetLength() > 0) {
            seen += String(",");
        }
        seen += Object::ToString(one);
    }

    return (seen.GetLength() == 0) ? String("-") : seen;
}

/**
 * One scripted run over a map, answered the way the java probe answers it.
 */
static String AskOfAMapThatKeepsTheLastReadLast(
    /* [in] */ const char* row)
{
    AutoPtr<IMap> map;
    String out;

    auto answer = [&out](const String& one) {
        if (out.GetLength() > 0) {
            out += String("|");
        }
        out += one;
    };
    auto refusal = [&answer](ECode ec) {
        if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
            answer(String("!NullPointerException"));
        }
        else {
            answer(String::Format("!%d", ec));
        }
    };
    auto outcome = [&answer, &refusal](ECode ec) {
        if (FAILED(ec)) {
            refusal(ec);
        }
        else {
            answer(String("-"));
        }
    };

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

        if (op.Equals("m") || op.Equals("p")) {
            map = nullptr;
            ECode ec = op.Equals("m")
                    ? CLinkedHashMap::New(16, 0.75f, true, IID_IMap, (IInterface**)&map)
                    : CLinkedHashMap::New(IID_IMap, (IInterface**)&map);
            outcome(ec);
            continue;
        }

        if (nullptr == map.Get()) {
            answer(String("!NullPointerException"));
            continue;
        }

        if (op.Equals("ord")) {
            answer(KeysInOrderOf(map));
            continue;
        }

        if (op.Equals("mp")) {
            Integer comma = rest.IndexOf(",");
            AutoPtr<IInterface> key = CoreUtils::Box(atoi(rest.Substring(0, comma).string()));
            AutoPtr<IInterface> value =
                    CoreUtils::Box(atoi(rest.Substring(comma + 1, rest.GetLength()).string()));
            AutoPtr<IInterface> prev;
            ECode ec = map->Put(key, value, &prev);
            outcome(ec);
            continue;
        }

        AutoPtr<IInterface> key = rest.Equals("~") ? nullptr
                                                   : CoreUtils::Box(atoi(rest.string()));
        if (op.Equals("pia")) {
            Integer comma = rest.IndexOf(",");
            AutoPtr<IInterface> theKey = CoreUtils::Box(atoi(rest.Substring(0, comma).string()));
            AutoPtr<IInterface> value =
                    CoreUtils::Box(atoi(rest.Substring(comma + 1, rest.GetLength()).string()));
            AutoPtr<IInterface> prev;
            ECode ec = map->PutIfAbsent(theKey, value, &prev);
            if (FAILED(ec)) {
                refusal(ec);
            }
            else {
                answer((nullptr == prev.Get()) ? String("~") : Object::ToString(prev));
            }
        }
        else if (op.Equals("get")) {
            AutoPtr<IInterface> value;
            ECode ec = map->Get(key, value);
            if (FAILED(ec)) {
                refusal(ec);
            }
            else {
                answer((nullptr == value.Get()) ? String("~") : Object::ToString(value));
            }
        }
        else if (op.Equals("ck") || op.Equals("cv")) {
            Boolean held = false;
            ECode ec = op.Equals("ck") ? map->ContainsKey(key, held)
                                       : map->ContainsValue(key, held);
            if (FAILED(ec)) {
                refusal(ec);
            }
            else {
                answer(held ? String("true") : String("false"));
            }
        }
        else if (op.Equals("rm")) {
            AutoPtr<IInterface> prev;
            ECode ec = map->Remove(key, &prev);
            if (FAILED(ec)) {
                refusal(ec);
            }
            else {
                answer((nullptr == prev.Get()) ? String("~") : Object::ToString(prev));
            }
        }
        else {
            answer(String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfAMapThatKeepsTheLastReadLast {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfAMapThatKeepsTheLastReadLast
        JAVA_ANSWERED_OF_A_MAP_THAT_KEEPS_THE_LAST_READ_LAST[] = {
    { "m;ord", "-|-" },
    { "m;mp:1,10;mp:2,20;mp:3,30;ord", "-|-|-|-|1,2,3" },
    { "m;mp:1,10;mp:2,20;mp:3,30;get:1;ord;get:2;ord", "-|-|-|-|10|2,3,1|20|3,1,2" },
    { "m;mp:1,10;mp:2,20;mp:3,30;get:9;ord;get:2;ord", "-|-|-|-|~|1,2,3|20|1,3,2" },
    { "m;mp:1,10;mp:2,20;mp:3,30;pia:2,99;ord", "-|-|-|-|20|1,3,2" },
    { "m;mp:1,10;mp:2,20;mp:3,30;pia:7,70;ord", "-|-|-|-|~|1,2,3,7" },
    { "m;mp:1,10;mp:2,20;mp:3,30;mp:3,31;ord;mp:1,11;ord", "-|-|-|-|-|1,2,3|-|2,3,1" },
    { "m;mp:1,10;mp:2,20;mp:3,30;ck:1;ord;cv:10;ord", "-|-|-|-|true|1,2,3|true|1,2,3" },
    { "m;mp:1,10;mp:2,20;mp:3,30;rm:3;ord;mp:3,30;ord", "-|-|-|-|30|1,2|-|1,2,3" },
    { "m;mp:1,10;rm:9;ord", "-|-|~|1" },
    { "m;mp:1,10;get:1;get:1;ord", "-|-|10|10|1" },
    { "p;mp:1,10;mp:2,20;mp:3,30;get:1;mp:3,31;ord", "-|-|-|-|10|-|1,2,3" },
    { "m;mp:1,10;mp:2,20;get:2;mp:3,30;get:1;ord;get:3;ord", "-|-|-|20|-|10|2,3,1|30|2,1,3" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_A_MAP_THAT_KEEPS_THE_LAST_READ_LAST \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_MAP_THAT_KEEPS_THE_LAST_READ_LAST) / \
               sizeof(JAVA_ANSWERED_OF_A_MAP_THAT_KEEPS_THE_LAST_READ_LAST[0])))

TEST(LinkedHashMapTest, WhatJavaAnswersToEachOfTheseRunsInAccessOrder)
{
    for (Integer i = 0;
            i < HOW_MANY_JAVA_ANSWERS_OF_A_MAP_THAT_KEEPS_THE_LAST_READ_LAST;  i++) {
        String got = AskOfAMapThatKeepsTheLastReadLast(
                JAVA_ANSWERED_OF_A_MAP_THAT_KEEPS_THE_LAST_READ_LAST[i].spec);
        EXPECT_STREQ(
                JAVA_ANSWERED_OF_A_MAP_THAT_KEEPS_THE_LAST_READ_LAST[i].answers, got.string())
                << "the run: "
                << JAVA_ANSWERED_OF_A_MAP_THAT_KEEPS_THE_LAST_READ_LAST[i].spec;
    }
}


//---- What java answers to a scripted run over a map that drops the eldest ----

using como::util::IID_IMap;

namespace {

/**
 * A map that holds no more than a given number of pairs, dropping the eldest
 * when another goes in - java's own way of writing the least recently read
 * cache, whose subclasses answer RemoveEldestEntry with `size() > cap`.
 */
class CappedMap
    : public LinkedHashMap
{
public:
    CappedMap(
        /* [in] */ Integer cap)
        : mCap(cap)
    {}

    /**
     * Nothing here clones itself: this fixture is not the coclass, which knows
     * how to make a copy of the map it belongs to.
     */
    ECode Clone(
        /* [in] */ const InterfaceID& iid,
        /* [out] */ IInterface** object) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

protected:
    Boolean RemoveEldestEntry(
        /* [in] */ IMapEntry* eldest) override
    {
        Integer size = 0;
        GetSize(size);
        return size > mCap;
    }

private:
    Integer mCap;
};

} // anonymous namespace

/**
 * One scripted run over a capped map, answered the way the java probe answers
 * it.
 */
static String AskOfAMapThatDropsTheEldest(
    /* [in] */ const char* row)
{
    AutoPtr<IMap> map;
    String out;

    auto answer = [&out](const String& one) {
        if (out.GetLength() > 0) {
            out += String("|");
        }
        out += one;
    };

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

        if (op.Equals("c")) {
            map = nullptr;
            CappedMap* capped = new CappedMap(atoi(rest.string()));
            if (nullptr == capped) {
                answer(String("!OutOfMemory"));
                continue;
            }
            ECode ec = capped->Constructor(16, 0.75f, true);
            if (FAILED(ec)) {
                answer(String::Format("!%d", ec));
                continue;
            }
            map = capped;
            answer(String("-"));
            continue;
        }

        if (nullptr == map.Get()) {
            answer(String("!NullPointerException"));
            continue;
        }

        if (op.Equals("ord")) {
            answer(KeysInOrderOf(map));
            continue;
        }

        if (op.Equals("sz")) {
            Integer size = -1;
            ECode ec = map->GetSize(size);
            answer(FAILED(ec) ? String::Format("!%d", ec) : String::Format("%d", size));
            continue;
        }

        if (op.Equals("mp")) {
            Integer comma = rest.IndexOf(",");
            AutoPtr<IInterface> key = CoreUtils::Box(atoi(rest.Substring(0, comma).string()));
            AutoPtr<IInterface> value =
                    CoreUtils::Box(atoi(rest.Substring(comma + 1, rest.GetLength()).string()));
            AutoPtr<IInterface> prev;
            ECode ec = map->Put(key, value, &prev);
            answer(FAILED(ec) ? String::Format("!%d", ec) : String("-"));
            continue;
        }

        AutoPtr<IInterface> key = CoreUtils::Box(atoi(rest.string()));
        if (op.Equals("pia")) {
            Integer comma = rest.IndexOf(",");
            AutoPtr<IInterface> theKey = CoreUtils::Box(atoi(rest.Substring(0, comma).string()));
            AutoPtr<IInterface> value =
                    CoreUtils::Box(atoi(rest.Substring(comma + 1, rest.GetLength()).string()));
            AutoPtr<IInterface> prev;
            ECode ec = map->PutIfAbsent(theKey, value, &prev);
            if (FAILED(ec)) {
                answer(String::Format("!%d", ec));
            }
            else {
                answer((nullptr == prev.Get()) ? String("~") : Object::ToString(prev));
            }
        }
        else if (op.Equals("get")) {
            AutoPtr<IInterface> value;
            ECode ec = map->Get(key, value);
            if (FAILED(ec)) {
                answer(String::Format("!%d", ec));
            }
            else {
                answer((nullptr == value.Get()) ? String("~") : Object::ToString(value));
            }
        }
        else if (op.Equals("rm")) {
            AutoPtr<IInterface> prev;
            ECode ec = map->Remove(key, &prev);
            if (FAILED(ec)) {
                answer(String::Format("!%d", ec));
            }
            else {
                answer((nullptr == prev.Get()) ? String("~") : Object::ToString(prev));
            }
        }
        else {
            answer(String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfAMapThatDropsTheEldest {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfAMapThatDropsTheEldest
        JAVA_ANSWERED_OF_A_MAP_THAT_DROPS_THE_ELDEST[] = {
    { "c:3;mp:1,10;mp:2,20;mp:3,30;ord;sz", "-|-|-|-|1,2,3|3" },
    { "c:3;mp:1,10;mp:2,20;mp:3,30;mp:4,40;ord;sz;get:1", "-|-|-|-|-|2,3,4|3|~" },
    { "c:3;mp:1,10;mp:2,20;mp:3,30;mp:4,40;get:2;ord", "-|-|-|-|-|20|3,4,2" },
    { "c:3;mp:1,10;mp:2,20;mp:3,30;mp:4,40;get:2;mp:5,50;ord;sz;get:3", "-|-|-|-|-|20|-|4,2,5|3|~" },
    { "c:3;mp:1,10;mp:2,20;mp:3,30;mp:4,40;get:2;mp:5,50;mp:5,51;ord;sz;get:5", "-|-|-|-|-|20|-|-|4,2,5|3|51" },
    { "c:3;mp:1,10;mp:2,20;mp:3,30;mp:4,40;get:2;mp:5,50;get:9;ord", "-|-|-|-|-|20|-|~|4,2,5" },
    { "c:3;mp:1,10;mp:2,20;mp:3,30;mp:4,40;get:2;mp:5,50;pia:2,99;ord", "-|-|-|-|-|20|-|20|4,5,2" },
    { "c:3;mp:1,10;mp:2,20;mp:3,30;mp:4,40;get:2;mp:5,50;rm:4;mp:6,60;ord;sz", "-|-|-|-|-|20|-|40|-|2,5,6|3" },
    { "c:10;mp:1,10;mp:2,20;ord;sz", "-|-|-|1,2|2" },
    { "c:2;mp:1,10;mp:2,20;mp:3,30;ord;sz;get:1;get:2;ord", "-|-|-|-|2,3|2|~|20|3,2" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_A_MAP_THAT_DROPS_THE_ELDEST \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_MAP_THAT_DROPS_THE_ELDEST) / \
               sizeof(JAVA_ANSWERED_OF_A_MAP_THAT_DROPS_THE_ELDEST[0])))

TEST(LinkedHashMapTest, WhatJavaAnswersToEachOfTheseRunsWithACappedMap)
{
    for (Integer i = 0;
            i < HOW_MANY_JAVA_ANSWERS_OF_A_MAP_THAT_DROPS_THE_ELDEST;  i++) {
        String got = AskOfAMapThatDropsTheEldest(
                JAVA_ANSWERED_OF_A_MAP_THAT_DROPS_THE_ELDEST[i].spec);
        EXPECT_STREQ(
                JAVA_ANSWERED_OF_A_MAP_THAT_DROPS_THE_ELDEST[i].answers, got.string())
                << "the run: "
                << JAVA_ANSWERED_OF_A_MAP_THAT_DROPS_THE_ELDEST[i].spec;
    }
}
