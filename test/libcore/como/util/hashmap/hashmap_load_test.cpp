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

// Load tests of IHashMap: the same contract as hashmap_api_test.cpp, but
// asked of tables that are big enough to be resized more than once, to hold
// bins as trees, and to make a slow answer show up as a slow test.

#include "como.core.ICharSequence.h"
#include "como.core.IInteger.h"
#include "como.core.ILong.h"
#include "como.util.CHashMap.h"
#include "como.util.ICollection.h"
#include "como.util.IHashMap.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include <como/core/CoreUtils.h>
#include <comosp.h>
#include <gtest/gtest.h>
#include <cstdio>
#include <ctime>
#include <vector>

using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::IInteger;
using como::core::ILong;
using como::util::CHashMap;
using como::util::ICollection;
using como::util::IHashMap;
using como::util::IID_IHashMap;
using como::util::IID_IMap;
using como::util::IIterator;
using como::util::IMap;
using como::util::IMapEntry;
using como::util::ISet;

namespace {

// The sizes below are the load the table is asked to carry. They are kept
// in one place so that the whole run stays in the order of a few seconds
// while still crossing every resize and every treeify threshold.
const Integer kPutGetCount = 100000;
const Integer kRemoveCount = 100000;
const Integer kViewCount = 60000;
const Integer kIteratorCount = 50000;
const Integer kCollisionCount = 20000;
const Integer kCloneCount = 50000;
const Integer kChurnKeys = 20000;
const Integer kChurnOps = 100000;
const Integer kClearCount = 50000;
const Integer kClearRounds = 3;

class Timer
{
public:
    explicit Timer(
        /* [in] */ const char* what)
        : mWhat(what)
        , mStart(clock())
    {}

    ~Timer()
    {
        printf("    %s: %.2f s\n", mWhat,
                (clock() - mStart) / static_cast<double>(CLOCKS_PER_SEC));
    }

private:
    const char* mWhat;
    clock_t mStart;
};

AutoPtr<IHashMap> NewHashMap()
{
    AutoPtr<IHashMap> map;
    ECode ec = CHashMap::New(IID_IHashMap, (IInterface**)&map);
    EXPECT_EQ(NOERROR, ec);
    return map;
}

AutoPtr<IInteger> BoxInt(
    /* [in] */ Integer value)
{
    return CoreUtils::Box(value);
}

AutoPtr<ILong> BoxLong(
    /* [in] */ Long value)
{
    return CoreUtils::Box(value);
}

AutoPtr<ICharSequence> BoxStr(
    /* [in] */ const char* str)
{
    return CoreUtils::Box(String(str));
}

Integer UnboxInt(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(IInteger::Probe(obj));
}

Long UnboxLong(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(ILong::Probe(obj));
}

// CLong answers the low 32 bits of its value as its hash, so every key of
// this shape lands in the same bin, however big the table has grown.
AutoPtr<ILong> CollidingKey(
    /* [in] */ Integer index,
    /* [in] */ Long hash = 0x10ad)
{
    return BoxLong(hash + (static_cast<Long>(index) << 32));
}

void FillIntegerPairs(
    /* [in] */ IHashMap* map,
    /* [in] */ Integer count)
{
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(i * 2)));
    }
}

//-------------------------------------------------------------------------

TEST(HashMapLoadTest, LargeScalePutAndGet)
{
    Timer timer("put and get 100000 pairs");
    AutoPtr<IHashMap> map = NewHashMap();

    for (Integer i = 0;  i < kPutGetCount;  ++i) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(i * 2)));
    }

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(kPutGetCount, size);

    Long sum = 0;
    for (Integer i = 0;  i < kPutGetCount;  ++i) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, map->Get(BoxInt(i), value));
        ASSERT_NE(nullptr, value.Get());
        EXPECT_EQ(i * 2, UnboxInt(value));
        sum += UnboxInt(value);
    }
    EXPECT_EQ(static_cast<Long>(kPutGetCount - 1) * kPutGetCount, sum);

    Boolean contains;
    for (Integer i = 0;  i < kPutGetCount;  i += 997) {
        map->ContainsKey(BoxInt(i), contains);
        EXPECT_TRUE(contains);
        map->ContainsValue(BoxInt(i * 2), contains);
        EXPECT_TRUE(contains);
    }
    map->ContainsKey(BoxInt(kPutGetCount), contains);
    EXPECT_FALSE(contains);
    map->ContainsValue(BoxInt(-1), contains);
    EXPECT_FALSE(contains);
}

TEST(HashMapLoadTest, LargeScaleRemoveAndWalk)
{
    Timer timer("remove 100000 pairs and walk the rest");
    AutoPtr<IHashMap> map = NewHashMap();
    FillIntegerPairs(map, kRemoveCount);

    for (Integer i = 0;  i < kRemoveCount;  i += 2) {
        AutoPtr<IInterface> prev;
        EXPECT_EQ(NOERROR, map->Remove(BoxInt(i), &prev));
        ASSERT_NE(nullptr, prev.Get());
        EXPECT_EQ(i * 2, UnboxInt(prev));
    }

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(kRemoveCount / 2, size);

    for (Integer i = 0;  i < kRemoveCount;  ++i) {
        AutoPtr<IInterface> value;
        map->Get(BoxInt(i), value);
        if (i % 2 == 0) {
            EXPECT_EQ(nullptr, value.Get());
        }
        else {
            ASSERT_NE(nullptr, value.Get());
            EXPECT_EQ(i * 2, UnboxInt(value));
        }
    }

    // The walk answers the pairs that are left, and only those.
    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);
    Integer count = 0;
    Long sum = 0;
    while (true) {
        Boolean hasNext = false;
        it->HasNext(hasNext);
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        IMapEntry* entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry);
        AutoPtr<IInterface> key, value;
        entry->GetKey(key);
        entry->GetValue(value);
        EXPECT_EQ(UnboxInt(key) * 2, UnboxInt(value));
        EXPECT_EQ(1, UnboxInt(key) % 2);
        sum += UnboxInt(key);
        ++count;
    }
    EXPECT_EQ(kRemoveCount / 2, count);
    EXPECT_EQ(static_cast<Long>(kRemoveCount / 2) * (kRemoveCount / 2), sum);
}

TEST(HashMapLoadTest, LargeScaleKeySetAndValues)
{
    Timer timer("walk 60000 keys and values, drop 10000 keys");
    AutoPtr<IHashMap> map = NewHashMap();
    FillIntegerPairs(map, kViewCount);

    AutoPtr<ISet> keys;
    AutoPtr<ICollection> values;
    map->GetKeySet(keys);
    map->GetValues(values);

    Integer size;
    keys->GetSize(size);
    EXPECT_EQ(kViewCount, size);
    values->GetSize(size);
    EXPECT_EQ(kViewCount, size);

    Boolean contains;
    for (Integer i = 0;  i < kViewCount;  i += 499) {
        keys->Contains(BoxInt(i), contains);
        EXPECT_TRUE(contains);
        values->Contains(BoxInt(i * 2), contains);
        EXPECT_TRUE(contains);
    }
    keys->Contains(BoxInt(kViewCount), contains);
    EXPECT_FALSE(contains);

    AutoPtr<IIterator> keyIt;
    keys->GetIterator(keyIt);
    Long keySum = 0;
    Integer keyCount = 0;
    while (true) {
        Boolean hasNext = false;
        keyIt->HasNext(hasNext);
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> key;
        EXPECT_EQ(NOERROR, keyIt->Next(key));
        keySum += UnboxInt(key);
        ++keyCount;
    }
    EXPECT_EQ(kViewCount, keyCount);
    EXPECT_EQ(static_cast<Long>(kViewCount - 1) * kViewCount / 2, keySum);

    AutoPtr<IIterator> valueIt;
    values->GetIterator(valueIt);
    Integer valueCount = 0;
    while (true) {
        Boolean hasNext = false;
        valueIt->HasNext(hasNext);
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, valueIt->Next(value));
        ++valueCount;
    }
    EXPECT_EQ(kViewCount, valueCount);

    // Dropping keys through the set drops the pairs of the table.
    for (Integer i = 0;  i < 10000;  ++i) {
        Boolean contained = false;
        EXPECT_EQ(NOERROR, keys->Remove(BoxInt(i), &contained));
        EXPECT_TRUE(contained);
    }
    map->GetSize(size);
    EXPECT_EQ(kViewCount - 10000, size);
    for (Integer i = 0;  i < 10000;  ++i) {
        AutoPtr<IInterface> value;
        map->Get(BoxInt(i), value);
        EXPECT_EQ(nullptr, value.Get());
    }
    for (Integer i = 10000;  i < kViewCount;  i += 499) {
        AutoPtr<IInterface> value;
        map->Get(BoxInt(i), value);
        ASSERT_NE(nullptr, value.Get());
        EXPECT_EQ(i * 2, UnboxInt(value));
    }
}

TEST(HashMapLoadTest, LargeScaleEntrySetWalkAndRemoval)
{
    Timer timer("walk 50000 pairs and drop every seventh");
    AutoPtr<IHashMap> map = NewHashMap();
    FillIntegerPairs(map, kIteratorCount);

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);

    std::vector<Boolean> dropped(kIteratorCount, false);
    Integer seen = 0;
    Integer removed = 0;
    while (true) {
        Boolean hasNext = false;
        it->HasNext(hasNext);
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        IMapEntry* entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry);
        AutoPtr<IInterface> key, value;
        entry->GetKey(key);
        entry->GetValue(value);
        EXPECT_EQ(UnboxInt(key) * 2, UnboxInt(value));
        ++seen;

        if (seen % 7 == 0) {
            EXPECT_EQ(NOERROR, it->Remove());
            dropped[UnboxInt(key)] = true;
            ++removed;
        }
    }
    EXPECT_EQ(kIteratorCount, seen);

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(kIteratorCount - removed, size);

    for (Integer i = 0;  i < kIteratorCount;  ++i) {
        AutoPtr<IInterface> value;
        map->Get(BoxInt(i), value);
        if (dropped[i]) {
            EXPECT_EQ(nullptr, value.Get());
        }
        else {
            ASSERT_NE(nullptr, value.Get());
            EXPECT_EQ(i * 2, UnboxInt(value));
        }
    }
}

TEST(HashMapLoadTest, LargeScaleCollidingKeysForceTreeBins)
{
    Timer timer("put, walk and drop 20000 keys of one hash");
    AutoPtr<IHashMap> map = NewHashMap();
    for (Integer i = 0;  i < kCollisionCount;  ++i) {
        EXPECT_EQ(NOERROR, map->Put(CollidingKey(i), CollidingKey(i)));
    }

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(kCollisionCount, size);

    // Every one of them is still answered, wherever it sits in the tree.
    for (Integer i = 0;  i < kCollisionCount;  ++i) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, map->Get(CollidingKey(i), value));
        ASSERT_NE(nullptr, value.Get());
        EXPECT_EQ(static_cast<Long>(i), UnboxLong(value) >> 32);
    }

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);
    Integer count = 0;
    while (true) {
        Boolean hasNext = false;
        it->HasNext(hasNext);
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        ASSERT_NE(nullptr, IMapEntry::Probe(obj));
        ++count;
    }
    EXPECT_EQ(kCollisionCount, count);

    // Emptying the tree bin leaves a table that answers nothing at all.
    for (Integer i = 0;  i < kCollisionCount;  ++i) {
        AutoPtr<IInterface> prev;
        EXPECT_EQ(NOERROR, map->Remove(CollidingKey(i), &prev));
        ASSERT_NE(nullptr, prev.Get());
    }
    map->GetSize(size);
    EXPECT_EQ(0, size);
    Boolean empty;
    map->IsEmpty(empty);
    EXPECT_TRUE(empty);
    for (Integer i = 0;  i < kCollisionCount;  i += 97) {
        AutoPtr<IInterface> value;
        map->Get(CollidingKey(i), value);
        EXPECT_EQ(nullptr, value.Get());
    }
}

TEST(HashMapLoadTest, LargeScaleCloneEqualsPutAllAndHashCode)
{
    Timer timer("clone, compare and copy 50000 pairs");
    AutoPtr<IHashMap> map = NewHashMap();
    FillIntegerPairs(map, kCloneCount);

    AutoPtr<IHashMap> clone;
    EXPECT_EQ(NOERROR, map->Clone(IID_IHashMap, (IInterface**)&clone));
    ASSERT_NE(nullptr, clone.Get());

    Integer size;
    clone->GetSize(size);
    EXPECT_EQ(kCloneCount, size);

    Boolean equals;
    map->Equals(clone, equals);
    EXPECT_TRUE(equals);

    Long hash, cloneHash;
    map->GetHashCode(hash);
    clone->GetHashCode(cloneHash);
    EXPECT_EQ(hash, cloneHash);

    AutoPtr<IHashMap> copy = NewHashMap();
    EXPECT_EQ(NOERROR, copy->PutAll(IMap::Probe(map)));
    copy->GetSize(size);
    EXPECT_EQ(kCloneCount, size);
    map->Equals(copy, equals);
    EXPECT_TRUE(equals);
    copy->GetHashCode(cloneHash);
    EXPECT_EQ(hash, cloneHash);

    AutoPtr<IHashMap> byConstructor;
    EXPECT_EQ(NOERROR, CHashMap::New(IMap::Probe(map), IID_IHashMap,
            (IInterface**)&byConstructor));
    byConstructor->GetSize(size);
    EXPECT_EQ(kCloneCount, size);
    map->Equals(byConstructor, equals);
    EXPECT_TRUE(equals);

    // The three of them answer the same value for every key.
    for (Integer i = 0;  i < kCloneCount;  i += 499) {
        AutoPtr<IInterface> v1, v2, v3;
        map->Get(BoxInt(i), v1);
        clone->Get(BoxInt(i), v2);
        copy->Get(BoxInt(i), v3);
        EXPECT_EQ(i * 2, UnboxInt(v1));
        EXPECT_EQ(i * 2, UnboxInt(v2));
        EXPECT_EQ(i * 2, UnboxInt(v3));
    }

    // And they are three tables, not one.
    clone->Put(BoxStr("only-in-clone"), BoxInt(1));
    map->Equals(clone, equals);
    EXPECT_FALSE(equals);
}

TEST(HashMapLoadTest, LargeScaleChurnOfPutAndRemove)
{
    Timer timer("100000 puts and removes over 20000 keys");
    AutoPtr<IHashMap> map = NewHashMap();
    FillIntegerPairs(map, kChurnKeys / 2);

    // The test keeps its own book of what the table should hold, so that
    // every answer of the table can be checked against it.
    std::vector<Integer> expected(kChurnKeys, 0);
    std::vector<Boolean> present(kChurnKeys, false);
    for (Integer i = 0;  i < kChurnKeys / 2;  ++i) {
        expected[i] = i * 2;
        present[i] = true;
    }
    Integer expectedSize = kChurnKeys / 2;

    for (Integer op = 0;  op < kChurnOps;  ++op) {
        Integer key = (op * 7919) % kChurnKeys;
        Integer kind = op % 3;
        AutoPtr<IInterface> prev;

        if (kind == 0) {
            // Put answers the value it replaces, or nothing when the key
            // was not there.
            EXPECT_EQ(NOERROR, map->Put(BoxInt(key), BoxInt(op), &prev));
            if (present[key]) {
                EXPECT_EQ(expected[key], UnboxInt(prev));
            }
            else {
                EXPECT_EQ(nullptr, prev.Get());
                present[key] = true;
                ++expectedSize;
            }
            expected[key] = op;
        }
        else if (kind == 1) {
            // Remove answers the value it drops, or nothing.
            EXPECT_EQ(NOERROR, map->Remove(BoxInt(key), &prev));
            if (present[key]) {
                ASSERT_NE(nullptr, prev.Get());
                EXPECT_EQ(expected[key], UnboxInt(prev));
                present[key] = false;
                --expectedSize;
            }
            else {
                EXPECT_EQ(nullptr, prev.Get());
            }
        }
        else {
            // Drop the pair and put it back in one breath.
            EXPECT_EQ(NOERROR, map->Remove(BoxInt(key), &prev));
            if (present[key]) {
                ASSERT_NE(nullptr, prev.Get());
                EXPECT_EQ(expected[key], UnboxInt(prev));
                present[key] = false;
                --expectedSize;
            }
            else {
                EXPECT_EQ(nullptr, prev.Get());
            }
            prev = nullptr;
            EXPECT_EQ(NOERROR, map->Put(BoxInt(key), BoxInt(op), &prev));
            EXPECT_EQ(nullptr, prev.Get());
            present[key] = true;
            ++expectedSize;
            expected[key] = op;
        }
    }

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(expectedSize, size);

    for (Integer i = 0;  i < kChurnKeys;  ++i) {
        AutoPtr<IInterface> value;
        map->Get(BoxInt(i), value);
        if (present[i]) {
            ASSERT_NE(nullptr, value.Get());
            EXPECT_EQ(expected[i], UnboxInt(value));
        }
        else {
            EXPECT_EQ(nullptr, value.Get());
        }
    }
}

TEST(HashMapLoadTest, LargeScaleClearAndReuse)
{
    Timer timer("fill and clear 50000 pairs three times");
    AutoPtr<IHashMap> map = NewHashMap();

    for (Integer round = 0;  round < kClearRounds;  ++round) {
        FillIntegerPairs(map, kClearCount);

        Integer size;
        map->GetSize(size);
        EXPECT_EQ(kClearCount, size);

        for (Integer i = 0;  i < kClearCount;  i += 499) {
            AutoPtr<IInterface> value;
            map->Get(BoxInt(i), value);
            ASSERT_NE(nullptr, value.Get());
            EXPECT_EQ(i * 2, UnboxInt(value));
        }

        EXPECT_EQ(NOERROR, map->Clear());
        map->GetSize(size);
        EXPECT_EQ(0, size);
        Boolean empty;
        map->IsEmpty(empty);
        EXPECT_TRUE(empty);
        for (Integer i = 0;  i < kClearCount;  i += 499) {
            AutoPtr<IInterface> value;
            map->Get(BoxInt(i), value);
            EXPECT_EQ(nullptr, value.Get());
        }

        // The table that was emptied is a table that can be filled again.
        EXPECT_EQ(NOERROR, map->Put(BoxStr("reused"), BoxInt(round)));
        map->GetSize(size);
        EXPECT_EQ(1, size);
        EXPECT_EQ(NOERROR, map->Clear());
    }
}

} // namespace
