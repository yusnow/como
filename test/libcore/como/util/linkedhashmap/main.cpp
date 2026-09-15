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
#include "como.core.IInteger.h"
#include "como.util.CHashMap.h"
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
using como::core::IInteger;
using como::util::CHashMap;
using como::util::CLinkedHashMap;
using como::util::ICollection;
using como::util::IID_ILinkedHashMap;
using como::util::IID_IMap;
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
