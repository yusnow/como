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

// Load tests of IHashtable: every call of the contract is asked of tables
// that are big enough to be rehashed more than once, to carry bins that
// hold long chains, and to make a slow answer show up as a slow test. The
// small cases of the contract stay in main.cpp; what is here is the load
// that only a table which has been grown, rehashed, walked and emptied
// many times over can carry.

#include "como.core.ICharSequence.h"
#include "como.core.ICloneable.h"
#include "como.core.IInteger.h"
#include "como.core.ILong.h"
#include "como.util.CHashtable.h"
#include "como.util.ICollection.h"
#include "como.util.IEnumeration.h"
#include "como.util.IHashtable.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include <como/core/CoreUtils.h>
#include <comosp.h>
#include <gtest/gtest.h>
#include <como/core/Thread.h>
#include <cstdio>
#include <ctime>
#include <set>
#include <vector>

using como::E_UNSUPPORTED_OPERATION_EXCEPTION;
using como::core::CoreUtils;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::ICharSequence;
using como::core::ICloneable;
using como::core::IInteger;
using como::core::ILong;
using como::core::Thread;
using como::util::CHashtable;
using como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::ICollection;
using como::util::IEnumeration;
using como::util::IHashtable;
using como::util::IID_IHashtable;
using como::util::IIterator;
using como::util::IMap;
using como::util::IMapEntry;
using como::util::ISet;

namespace {

// The sizes below are the load the table is asked to carry. They are kept
// in one place so that the whole run stays in the order of a few seconds
// while still crossing every rehash, every bin and every chain length.
const Integer kPutGetCount = 200000;
const Integer kRemoveCount = 200000;
const Integer kEnumCount = 100000;
const Integer kViewCount = 100000;
const Integer kIteratorCount = 100000;
const Integer kCollisionCount = 6000;
const Integer kCloneCount = 100000;
const Integer kChurnKeys = 20000;
const Integer kChurnOps = 200000;
const Integer kClearCount = 100000;
const Integer kClearRounds = 3;
const Integer kShapeCount = 50000;
const Integer kStringCount = 100000;
const Integer kThreadCount = 100000;
const Integer kThreadNumber = 4;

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

AutoPtr<IHashtable> NewHashtable()
{
    AutoPtr<IHashtable> ht;
    ECode ec = CHashtable::New(IID_IHashtable, (IInterface**)&ht);
    EXPECT_EQ(NOERROR, ec);
    return ht;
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

String KeyString(
    /* [in] */ Integer index)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "key-%d", static_cast<int>(index));
    return String(buf);
}

// CLong answers the low 32 bits of its value as its hash, so every key of
// this shape lands in the same bin, however big the table has grown. A
// CHashtable never turns such a bin into a tree, so the bin stays a chain
// that is as long as the number of keys put in it.
AutoPtr<ILong> CollidingKey(
    /* [in] */ Integer index,
    /* [in] */ Long hash = 0x10ad)
{
    return BoxLong(hash + (static_cast<Long>(index) << 32));
}

void FillIntegerPairs(
    /* [in] */ IHashtable* ht,
    /* [in] */ Integer count)
{
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, ht->Put(BoxInt(i), BoxInt(i * 2)));
    }
}

// Walks an enumeration to its end and answers what it handed out.
Integer DrainEnumeration(
    /* [in] */ IEnumeration* en,
    /* [out] */ Long* sum = nullptr)
{
    Integer count = 0;
    while (true) {
        Boolean hasMore = false;
        EXPECT_EQ(NOERROR, en->HasMoreElements(hasMore));
        if (!hasMore) {
            break;
        }
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, en->NextElement(obj));
        EXPECT_NE(nullptr, obj.Get());
        if (nullptr == obj.Get()) {
            break;
        }
        if (nullptr != sum) {
            *sum += UnboxInt(obj);
        }
        ++count;
    }
    return count;
}

//-------------------------------------------------------------------------

TEST(HashtableLoadTest, LargeScalePutAndGet)
{
    Timer timer("put and get 200000 pairs");
    AutoPtr<IHashtable> ht = NewHashtable();

    for (Integer i = 0;  i < kPutGetCount;  ++i) {
        EXPECT_EQ(NOERROR, ht->Put(BoxInt(i), BoxInt(i * 2)));
    }

    Integer size;
    ht->GetSize(size);
    EXPECT_EQ(kPutGetCount, size);
    Boolean empty;
    ht->IsEmpty(empty);
    EXPECT_FALSE(empty);

    Long sum = 0;
    for (Integer i = 0;  i < kPutGetCount;  ++i) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, ht->Get(BoxInt(i), value));
        ASSERT_NE(nullptr, value.Get());
        EXPECT_EQ(i * 2, UnboxInt(value));
        sum += UnboxInt(value);
    }
    EXPECT_EQ(static_cast<Long>(kPutGetCount - 1) * kPutGetCount, sum);

    Boolean contains;
    for (Integer i = 0;  i < kPutGetCount;  i += 997) {
        ht->ContainsKey(BoxInt(i), contains);
        EXPECT_TRUE(contains);
    }
    ht->ContainsKey(BoxInt(kPutGetCount), contains);
    EXPECT_FALSE(contains);

    // Contains walks every pair, so it is asked of a few values only.
    for (Integer i = 0;  i < kPutGetCount;  i += 4999) {
        ht->Contains(BoxInt(i * 2), contains);
        EXPECT_TRUE(contains);
        ht->ContainsValue(BoxInt(i * 2), contains);
        EXPECT_TRUE(contains);
    }
    ht->Contains(BoxInt(-1), contains);
    EXPECT_FALSE(contains);
    ht->ContainsValue(BoxInt(-1), contains);
    EXPECT_FALSE(contains);

    // Putting a key that is there answers the value it replaces.
    for (Integer i = 0;  i < kPutGetCount;  i += 997) {
        AutoPtr<IInterface> prev;
        EXPECT_EQ(NOERROR, ht->Put(BoxInt(i), BoxInt(i * 3), &prev));
        ASSERT_NE(nullptr, prev.Get());
        EXPECT_EQ(i * 2, UnboxInt(prev));
        prev = nullptr;
        EXPECT_EQ(NOERROR, ht->Put(BoxInt(i), BoxInt(i * 2), &prev));
        EXPECT_EQ(i * 3, UnboxInt(prev));
    }
    ht->GetSize(size);
    EXPECT_EQ(kPutGetCount, size);
}

TEST(HashtableLoadTest, LargeScaleRemoveAndWalk)
{
    Timer timer("remove 200000 pairs and walk the rest");
    AutoPtr<IHashtable> ht = NewHashtable();
    FillIntegerPairs(ht, kRemoveCount);

    for (Integer i = 0;  i < kRemoveCount;  i += 2) {
        AutoPtr<IInterface> prev;
        EXPECT_EQ(NOERROR, ht->Remove(BoxInt(i), &prev));
        ASSERT_NE(nullptr, prev.Get());
        EXPECT_EQ(i * 2, UnboxInt(prev));
    }

    Integer size;
    ht->GetSize(size);
    EXPECT_EQ(kRemoveCount / 2, size);

    for (Integer i = 0;  i < kRemoveCount;  ++i) {
        AutoPtr<IInterface> value;
        ht->Get(BoxInt(i), value);
        if (i % 2 == 0) {
            EXPECT_EQ(nullptr, value.Get());
        }
        else {
            ASSERT_NE(nullptr, value.Get());
            EXPECT_EQ(i * 2, UnboxInt(value));
        }
    }

    // The walk of the pairs answers those that are left, and only those.
    AutoPtr<ISet> entries;
    ht->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);
    Integer count = 0;
    Long keySum = 0;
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
        keySum += UnboxInt(key);
        ++count;
    }
    EXPECT_EQ(kRemoveCount / 2, count);
    EXPECT_EQ(static_cast<Long>(kRemoveCount / 2) * (kRemoveCount / 2), keySum);

    // Removing what is not there answers nothing and changes nothing.
    for (Integer i = 0;  i < kRemoveCount;  i += 2) {
        AutoPtr<IInterface> prev;
        EXPECT_EQ(NOERROR, ht->Remove(BoxInt(i), &prev));
        EXPECT_EQ(nullptr, prev.Get());
    }
    ht->GetSize(size);
    EXPECT_EQ(kRemoveCount / 2, size);
}

TEST(HashtableLoadTest, LargeScaleEnumerations)
{
    Timer timer("walk 100000 keys and 100000 values as enumerations");
    AutoPtr<IHashtable> ht = NewHashtable();
    FillIntegerPairs(ht, kEnumCount);

    AutoPtr<IEnumeration> keys;
    EXPECT_EQ(NOERROR, ht->GetKeys(keys));
    Long keySum = 0;
    Integer keyCount = DrainEnumeration(keys, &keySum);
    EXPECT_EQ(kEnumCount, keyCount);
    EXPECT_EQ(static_cast<Long>(kEnumCount - 1) * kEnumCount / 2, keySum);

    AutoPtr<IEnumeration> elements;
    EXPECT_EQ(NOERROR, ht->GetElements(elements));
    Long valueSum = 0;
    Integer valueCount = DrainEnumeration(elements, &valueSum);
    EXPECT_EQ(kEnumCount, valueCount);
    EXPECT_EQ(static_cast<Long>(kEnumCount - 1) * kEnumCount, valueSum);

    // An enumeration that has no element left answers no more elements.
    Boolean hasMore = true;
    keys->HasMoreElements(hasMore);
    EXPECT_FALSE(hasMore);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, keys->NextElement(obj));
    EXPECT_EQ(nullptr, obj.Get());

    // The IDictionary walks are enumerations, so they do not drop pairs.
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, IIterator::Probe(keys)->Remove());

    // An empty table answers the empty enumeration rather than none.
    EXPECT_EQ(NOERROR, ht->Clear());
    AutoPtr<IEnumeration> noKeys;
    EXPECT_EQ(NOERROR, ht->GetKeys(noKeys));
    ASSERT_NE(nullptr, noKeys.Get());
    EXPECT_EQ(0, DrainEnumeration(noKeys));
    AutoPtr<IEnumeration> noElements;
    EXPECT_EQ(NOERROR, ht->GetElements(noElements));
    ASSERT_NE(nullptr, noElements.Get());
    EXPECT_EQ(0, DrainEnumeration(noElements));
}

TEST(HashtableLoadTest, LargeScaleKeySetAndValues)
{
    Timer timer("walk 100000 keys and values, drop 10000 keys");
    AutoPtr<IHashtable> ht = NewHashtable();
    FillIntegerPairs(ht, kViewCount);

    AutoPtr<ISet> keys;
    AutoPtr<ICollection> values;
    ht->GetKeySet(keys);
    ht->GetValues(values);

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
    values->Contains(BoxInt(-1), contains);
    EXPECT_FALSE(contains);

    // The views share the table: dropping a key of the set drops its pair.
    for (Integer i = 0;  i < 10000;  ++i) {
        Boolean dropped = false;
        EXPECT_EQ(NOERROR, keys->Remove(BoxInt(i), &dropped));
        EXPECT_TRUE(dropped);
    }
    ht->GetSize(size);
    EXPECT_EQ(kViewCount - 10000, size);
    keys->GetSize(size);
    EXPECT_EQ(kViewCount - 10000, size);
    values->GetSize(size);
    EXPECT_EQ(kViewCount - 10000, size);

    for (Integer i = 0;  i < 10000;  ++i) {
        AutoPtr<IInterface> value;
        ht->Get(BoxInt(i), value);
        EXPECT_EQ(nullptr, value.Get());
    }
    for (Integer i = 10000;  i < kViewCount;  i += 499) {
        AutoPtr<IInterface> value;
        ht->Get(BoxInt(i), value);
        ASSERT_NE(nullptr, value.Get());
        EXPECT_EQ(i * 2, UnboxInt(value));
    }

    // Clearing a view empties the table behind it.
    EXPECT_EQ(NOERROR, values->Clear());
    ht->GetSize(size);
    EXPECT_EQ(0, size);
    Boolean empty;
    ht->IsEmpty(empty);
    EXPECT_TRUE(empty);

    // The views are the same objects every time the table is asked.
    AutoPtr<ISet> keysAgain;
    ht->GetKeySet(keysAgain);
    EXPECT_EQ(IInterface::Probe(keys), IInterface::Probe(keysAgain));
}

TEST(HashtableLoadTest, LargeScaleEntrySetWalkAndRemoval)
{
    Timer timer("walk 100000 pairs and drop every seventh");
    AutoPtr<IHashtable> ht = NewHashtable();
    FillIntegerPairs(ht, kIteratorCount);

    AutoPtr<ISet> entries;
    ht->GetEntrySet(entries);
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
    ht->GetSize(size);
    EXPECT_EQ(kIteratorCount - removed, size);

    for (Integer i = 0;  i < kIteratorCount;  ++i) {
        AutoPtr<IInterface> value;
        ht->Get(BoxInt(i), value);
        if (dropped[i]) {
            EXPECT_EQ(nullptr, value.Get());
        }
        else {
            ASSERT_NE(nullptr, value.Get());
            EXPECT_EQ(i * 2, UnboxInt(value));
        }
    }

    // Dropping the pairs through the set of entries works as well.
    AutoPtr<ISet> entriesAgain;
    ht->GetEntrySet(entriesAgain);
    EXPECT_EQ(NOERROR, entriesAgain->Clear());
    ht->GetSize(size);
    EXPECT_EQ(0, size);
}

TEST(HashtableLoadTest, LargeScaleCollidingKeysShareOneBin)
{
    Timer timer("put, walk and drop 6000 keys of one hash");
    AutoPtr<IHashtable> ht = NewHashtable();
    for (Integer i = 0;  i < kCollisionCount;  ++i) {
        EXPECT_EQ(NOERROR, ht->Put(CollidingKey(i), CollidingKey(i)));
    }

    Integer size;
    ht->GetSize(size);
    EXPECT_EQ(kCollisionCount, size);

    // Every one of them is answered, wherever it sits in the chain.
    for (Integer i = 0;  i < kCollisionCount;  ++i) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, ht->Get(CollidingKey(i), value));
        ASSERT_NE(nullptr, value.Get());
        EXPECT_EQ(static_cast<Long>(i), UnboxLong(value) >> 32);
    }

    Boolean contains;
    ht->ContainsKey(CollidingKey(kCollisionCount - 1), contains);
    EXPECT_TRUE(contains);
    ht->ContainsKey(CollidingKey(kCollisionCount), contains);
    EXPECT_FALSE(contains);

    // The walk answers every pair of the chain, once each.
    AutoPtr<ISet> entries;
    ht->GetEntrySet(entries);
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

    AutoPtr<IEnumeration> keys;
    EXPECT_EQ(NOERROR, ht->GetKeys(keys));
    EXPECT_EQ(kCollisionCount, DrainEnumeration(keys));

    // Emptying the chain leaves a table that answers nothing at all.
    for (Integer i = 0;  i < kCollisionCount;  ++i) {
        AutoPtr<IInterface> prev;
        EXPECT_EQ(NOERROR, ht->Remove(CollidingKey(i), &prev));
        ASSERT_NE(nullptr, prev.Get());
    }
    ht->GetSize(size);
    EXPECT_EQ(0, size);
    Boolean empty;
    ht->IsEmpty(empty);
    EXPECT_TRUE(empty);
    for (Integer i = 0;  i < kCollisionCount;  i += 97) {
        AutoPtr<IInterface> value;
        ht->Get(CollidingKey(i), value);
        EXPECT_EQ(nullptr, value.Get());
    }
}

TEST(HashtableLoadTest, LargeScaleCloneEqualsPutAllAndHashCode)
{
    Timer timer("clone, compare and copy 100000 pairs");
    AutoPtr<IHashtable> ht = NewHashtable();
    FillIntegerPairs(ht, kCloneCount);

    AutoPtr<IHashtable> clone;
    EXPECT_EQ(NOERROR, ICloneable::Probe(ht)->Clone(IID_IHashtable,
            (IInterface**)&clone));
    ASSERT_NE(nullptr, clone.Get());

    Integer size;
    clone->GetSize(size);
    EXPECT_EQ(kCloneCount, size);

    Boolean equals;
    ht->Equals(clone, equals);
    EXPECT_TRUE(equals);
    clone->Equals(ht, equals);
    EXPECT_TRUE(equals);

    Long hash, cloneHash;
    ht->GetHashCode(hash);
    clone->GetHashCode(cloneHash);
    EXPECT_EQ(hash, cloneHash);
    EXPECT_TRUE(hash != 0);

    AutoPtr<IHashtable> copy = NewHashtable();
    EXPECT_EQ(NOERROR, copy->PutAll(IMap::Probe(ht)));
    copy->GetSize(size);
    EXPECT_EQ(kCloneCount, size);
    ht->Equals(copy, equals);
    EXPECT_TRUE(equals);
    copy->GetHashCode(cloneHash);
    EXPECT_EQ(hash, cloneHash);

    AutoPtr<IHashtable> byConstructor;
    EXPECT_EQ(NOERROR, CHashtable::New(IMap::Probe(ht), IID_IHashtable,
            (IInterface**)&byConstructor));
    byConstructor->GetSize(size);
    EXPECT_EQ(kCloneCount, size);
    ht->Equals(byConstructor, equals);
    EXPECT_TRUE(equals);
    byConstructor->GetHashCode(cloneHash);
    EXPECT_EQ(hash, cloneHash);

    // The three of them answer the same value for every key.
    for (Integer i = 0;  i < kCloneCount;  i += 499) {
        AutoPtr<IInterface> v1, v2, v3;
        ht->Get(BoxInt(i), v1);
        clone->Get(BoxInt(i), v2);
        copy->Get(BoxInt(i), v3);
        EXPECT_EQ(i * 2, UnboxInt(v1));
        EXPECT_EQ(i * 2, UnboxInt(v2));
        EXPECT_EQ(i * 2, UnboxInt(v3));
    }

    // And they are three tables, not one.
    EXPECT_EQ(NOERROR, clone->Put(BoxStr("only-in-clone"), BoxInt(1)));
    ht->Equals(clone, equals);
    EXPECT_FALSE(equals);
    clone->GetHashCode(cloneHash);
    EXPECT_NE(hash, cloneHash);

    AutoPtr<IHashtable> other = NewHashtable();
    FillIntegerPairs(other, kCloneCount);
    other->Put(BoxInt(0), BoxInt(1));
    ht->Equals(other, equals);
    EXPECT_FALSE(equals);
    other->GetSize(size);
    EXPECT_EQ(kCloneCount, size);
    AutoPtr<IHashtable> shorter = NewHashtable();
    FillIntegerPairs(shorter, kCloneCount - 1);
    ht->Equals(shorter, equals);
    EXPECT_FALSE(equals);
}

TEST(HashtableLoadTest, LargeScaleChurnOfPutAndRemove)
{
    Timer timer("200000 puts and removes over 20000 keys");
    AutoPtr<IHashtable> ht = NewHashtable();
    FillIntegerPairs(ht, kChurnKeys / 2);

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
            EXPECT_EQ(NOERROR, ht->Put(BoxInt(key), BoxInt(op), &prev));
            if (present[key]) {
                ASSERT_NE(nullptr, prev.Get());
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
            EXPECT_EQ(NOERROR, ht->Remove(BoxInt(key), &prev));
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
            EXPECT_EQ(NOERROR, ht->Remove(BoxInt(key), &prev));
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
            EXPECT_EQ(NOERROR, ht->Put(BoxInt(key), BoxInt(op), &prev));
            EXPECT_EQ(nullptr, prev.Get());
            present[key] = true;
            ++expectedSize;
            expected[key] = op;
        }
    }

    Integer size;
    ht->GetSize(size);
    EXPECT_EQ(expectedSize, size);

    for (Integer i = 0;  i < kChurnKeys;  ++i) {
        AutoPtr<IInterface> value;
        ht->Get(BoxInt(i), value);
        if (present[i]) {
            ASSERT_NE(nullptr, value.Get());
            EXPECT_EQ(expected[i], UnboxInt(value));
        }
        else {
            EXPECT_EQ(nullptr, value.Get());
        }
    }
}

TEST(HashtableLoadTest, LargeScaleClearAndReuse)
{
    Timer timer("fill and clear 100000 pairs three times");
    AutoPtr<IHashtable> ht = NewHashtable();

    for (Integer round = 0;  round < kClearRounds;  ++round) {
        FillIntegerPairs(ht, kClearCount);

        Integer size;
        ht->GetSize(size);
        EXPECT_EQ(kClearCount, size);

        for (Integer i = 0;  i < kClearCount;  i += 499) {
            AutoPtr<IInterface> value;
            ht->Get(BoxInt(i), value);
            ASSERT_NE(nullptr, value.Get());
            EXPECT_EQ(i * 2, UnboxInt(value));
        }

        EXPECT_EQ(NOERROR, ht->Clear());
        ht->GetSize(size);
        EXPECT_EQ(0, size);
        Boolean empty;
        ht->IsEmpty(empty);
        EXPECT_TRUE(empty);
        for (Integer i = 0;  i < kClearCount;  i += 499) {
            AutoPtr<IInterface> value;
            ht->Get(BoxInt(i), value);
            EXPECT_EQ(nullptr, value.Get());
        }

        // The table that was emptied is a table that can be filled again.
        EXPECT_EQ(NOERROR, ht->Put(BoxStr("reused"), BoxInt(round)));
        ht->GetSize(size);
        EXPECT_EQ(1, size);
        EXPECT_EQ(NOERROR, ht->Clear());
    }
}

// A table is grown by rehash rather than by being given its size, so the
// shapes below are the ones that force a rehash at every point of the fill:
// a table of one bin, the default one, one that is asked to grow early and
// one that is asked to grow late.
TEST(HashtableLoadTest, LargeScaleRehashOfEveryShape)
{
    Timer timer("fill 50000 pairs into four shapes of table");
    const Integer capacities[] = { 1, 11, 1000, 2 };
    const Float loadFactors[] = { 0.75f, 0.75f, 1.0f, 0.25f };

    for (Integer shape = 0;  shape < 4;  ++shape) {
        AutoPtr<IHashtable> ht;
        EXPECT_EQ(NOERROR, CHashtable::New(capacities[shape], loadFactors[shape],
                IID_IHashtable, (IInterface**)&ht));

        for (Integer i = 0;  i < kShapeCount;  ++i) {
            EXPECT_EQ(NOERROR, ht->Put(BoxInt(i), BoxInt(i * 2)));
        }

        Integer size;
        ht->GetSize(size);
        EXPECT_EQ(kShapeCount, size);

        // Not one pair may be lost on the way from the small table to the
        // big one, whichever bin it sat in.
        Long sum = 0;
        for (Integer i = 0;  i < kShapeCount;  ++i) {
            AutoPtr<IInterface> value;
            EXPECT_EQ(NOERROR, ht->Get(BoxInt(i), value));
            ASSERT_NE(nullptr, value.Get());
            EXPECT_EQ(i * 2, UnboxInt(value));
            sum += UnboxInt(value);
        }
        EXPECT_EQ(static_cast<Long>(kShapeCount - 1) * kShapeCount, sum);

        AutoPtr<IEnumeration> keys;
        EXPECT_EQ(NOERROR, ht->GetKeys(keys));
        Long keySum = 0;
        EXPECT_EQ(kShapeCount, DrainEnumeration(keys, &keySum));
        EXPECT_EQ(static_cast<Long>(kShapeCount - 1) * kShapeCount / 2, keySum);

        // And a table that was grown can be emptied again.
        for (Integer i = 0;  i < kShapeCount;  ++i) {
            AutoPtr<IInterface> prev;
            EXPECT_EQ(NOERROR, ht->Remove(BoxInt(i), &prev));
            ASSERT_NE(nullptr, prev.Get());
        }
        ht->GetSize(size);
        EXPECT_EQ(0, size);
    }

    // The shape may also be named after the map the table is built from.
    AutoPtr<IHashtable> source = NewHashtable();
    FillIntegerPairs(source, kShapeCount);
    AutoPtr<IHashtable> fromMap;
    EXPECT_EQ(NOERROR, CHashtable::New(IMap::Probe(source), IID_IHashtable,
            (IInterface**)&fromMap));
    Integer size;
    fromMap->GetSize(size);
    EXPECT_EQ(kShapeCount, size);
    for (Integer i = 0;  i < kShapeCount;  i += 499) {
        AutoPtr<IInterface> value;
        fromMap->Get(BoxInt(i), value);
        ASSERT_NE(nullptr, value.Get());
        EXPECT_EQ(i * 2, UnboxInt(value));
    }
}

TEST(HashtableLoadTest, LargeScaleStringKeys)
{
    Timer timer("put, get and drop 100000 pairs of text keys");
    AutoPtr<IHashtable> ht = NewHashtable();

    for (Integer i = 0;  i < kStringCount;  ++i) {
        EXPECT_EQ(NOERROR, ht->Put(CoreUtils::Box(KeyString(i)), BoxInt(i)));
    }

    Integer size;
    ht->GetSize(size);
    EXPECT_EQ(kStringCount, size);

    for (Integer i = 0;  i < kStringCount;  i += 97) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, ht->Get(CoreUtils::Box(KeyString(i)), value));
        ASSERT_NE(nullptr, value.Get());
        EXPECT_EQ(i, UnboxInt(value));
    }

    Boolean contains;
    ht->ContainsKey(CoreUtils::Box(KeyString(kStringCount)), contains);
    EXPECT_FALSE(contains);
    ht->ContainsKey(BoxStr("key-1000000"), contains);
    EXPECT_FALSE(contains);

    AutoPtr<IEnumeration> keys;
    EXPECT_EQ(NOERROR, ht->GetKeys(keys));
    std::set<std::string> walked;
    while (true) {
        Boolean hasMore = false;
        keys->HasMoreElements(hasMore);
        if (!hasMore) {
            break;
        }
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, keys->NextElement(obj));
        ICharSequence* key = ICharSequence::Probe(obj);
        ASSERT_NE(nullptr, key);
        walked.insert(CoreUtils::Unbox(key).string());
    }
    // Every key is walked once, and only the keys that were put in are.
    EXPECT_EQ(static_cast<size_t>(kStringCount), walked.size());
    EXPECT_EQ(1u, walked.count("key-0"));
    EXPECT_EQ(1u, walked.count("key-49999"));
    EXPECT_EQ(0u, walked.count("key-1000000"));

    for (Integer i = 0;  i < kStringCount;  ++i) {
        AutoPtr<IInterface> prev;
        EXPECT_EQ(NOERROR, ht->Remove(CoreUtils::Box(KeyString(i)), &prev));
        ASSERT_NE(nullptr, prev.Get());
    }
    ht->GetSize(size);
    EXPECT_EQ(0, size);
}

// A walk that is answered while the table is changed under it has to say
// so rather than answer pairs that are no longer there.
TEST(HashtableLoadTest, ConcurrentModificationIsDetected)
{
    AutoPtr<IHashtable> ht = NewHashtable();
    FillIntegerPairs(ht, 1000);

    AutoPtr<ISet> entries;
    ht->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);

    Boolean hasNext = false;
    it->HasNext(hasNext);
    ASSERT_TRUE(hasNext);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));

    EXPECT_EQ(NOERROR, ht->Put(BoxInt(-1), BoxInt(-1)));
    EXPECT_EQ(E_CONCURRENT_MODIFICATION_EXCEPTION, it->Next(obj));

    // Removing through the walk keeps it in step with the table.
    AutoPtr<IIterator> it2;
    entries->GetIterator(it2);
    it2->HasNext(hasNext);
    ASSERT_TRUE(hasNext);
    EXPECT_EQ(NOERROR, it2->Next(obj));
    EXPECT_EQ(NOERROR, it2->Remove());
    Integer size;
    ht->GetSize(size);
    EXPECT_EQ(1000, size);

    // The IDictionary walks are enumerations: they drop no pair at all.
    AutoPtr<IEnumeration> keys;
    EXPECT_EQ(NOERROR, ht->GetKeys(keys));
    AutoPtr<IInterface> element;
    EXPECT_EQ(NOERROR, keys->NextElement(element));
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, IIterator::Probe(keys)->Remove());
}

// Neither a null key nor a null value is a pair of this table, and asking
// with one is an error rather than an answer.
TEST(HashtableLoadTest, NullKeysAndValuesAreRejected)
{
    AutoPtr<IHashtable> ht = NewHashtable();
    FillIntegerPairs(ht, 100);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ht->Put(nullptr, BoxInt(1)));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ht->Put(BoxInt(1), nullptr));

    AutoPtr<IInterface> value;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ht->Get(nullptr, value));
    EXPECT_EQ(nullptr, value.Get());

    Boolean contains;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ht->ContainsKey(nullptr, contains));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ht->Contains(nullptr, contains));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ht->ContainsValue(nullptr, contains));

    AutoPtr<IInterface> prev;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ht->Remove(nullptr, &prev));
    EXPECT_EQ(nullptr, prev.Get());

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, ht->PutAll(nullptr));

    // The table was left as it was by every one of those.
    Integer size;
    ht->GetSize(size);
    EXPECT_EQ(100, size);
    for (Integer i = 0;  i < 100;  ++i) {
        AutoPtr<IInterface> v;
        EXPECT_EQ(NOERROR, ht->Get(BoxInt(i), v));
        ASSERT_NE(nullptr, v.Get());
        EXPECT_EQ(i * 2, UnboxInt(v));
    }
}

// The threads of the table are COMO threads: a thread that was not seen
// by the runtime is not one that may call a component at all.
class TableFiller
    : public Thread
{
public:
    TableFiller(
        /* [in] */ IHashtable* table,
        /* [in] */ std::vector<AutoPtr<IInteger>>* keys,
        /* [in] */ std::vector<AutoPtr<IInteger>>* values,
        /* [in] */ Integer from,
        /* [in] */ Integer count)
        : mTable(table)
        , mKeys(keys)
        , mValues(values)
        , mFrom(from)
        , mCount(count)
    {}

    ECode Run() override
    {
        for (Integer i = 0;  i < mCount;  ++i) {
            Integer key = mFrom + i;
            if (NOERROR != mTable->Put((*mKeys)[key], (*mValues)[key])) {
                ++mFailures;
            }
        }
        for (Integer i = 0;  i < mCount;  ++i) {
            Integer key = mFrom + i;
            AutoPtr<IInterface> value;
            if (NOERROR != mTable->Get((*mKeys)[key], value)) {
                ++mFailures;
            }
            else if (key * 2 != UnboxInt(value)) {
                ++mFailures;
            }
        }
        return NOERROR;
    }

public:
    Integer mFailures = 0;

private:
    IHashtable* mTable;
    std::vector<AutoPtr<IInteger>>* mKeys;
    std::vector<AutoPtr<IInteger>>* mValues;
    Integer mFrom;
    Integer mCount;
};

class TableWalker
    : public Thread
{
public:
    TableWalker(
        /* [in] */ IHashtable* table,
        /* [in] */ Integer expectedCount,
        /* [in] */ Long expectedSum)
        : mTable(table)
        , mExpectedCount(expectedCount)
        , mExpectedSum(expectedSum)
    {}

    ECode Run() override
    {
        AutoPtr<IEnumeration> elements;
        if (NOERROR != mTable->GetElements(elements)) {
            ++mFailures;
            return NOERROR;
        }

        Long valueSum = 0;
        Integer count = 0;
        while (true) {
            Boolean hasMore = false;
            if (NOERROR != elements->HasMoreElements(hasMore)) {
                ++mFailures;
                break;
            }
            if (!hasMore) {
                break;
            }
            AutoPtr<IInterface> obj;
            if (NOERROR != elements->NextElement(obj) || nullptr == obj.Get()) {
                ++mFailures;
                break;
            }
            valueSum += UnboxInt(obj);
            ++count;
        }
        if (mExpectedCount != count || mExpectedSum != valueSum) {
            ++mFailures;
        }
        return NOERROR;
    }

public:
    Integer mFailures = 0;

private:
    IHashtable* mTable;
    Integer mExpectedCount;
    Long mExpectedSum;
};

// Every call of the table is synchronized on it, so more than one thread
// may work on one table without a lock of its own around it. Each thread
// is given a range of keys of its own, so that what the table has to hold
// when the threads are done is known beforehand.
//
// DISABLED: the synchronized calls are answered by the NativeMonitor of
// the runtime, and a monitor that is asked for from a thread the runtime
// did not start is held by nobody at all:
//
//     unlock of monitor owned by '(null)' on object of type
//     'como::utilCHashtable' (where now the monitor appears unowned)
//     on thread '(null)'
//
// The case is kept here: it is the one to run once the monitor knows the
// thread that owns it, and until then it is not run by the suite.
TEST(HashtableLoadTest, DISABLED_LargeScalePutFromSeveralThreads)
{
    Timer timer("put 100000 pairs from four threads at once");
    AutoPtr<IHashtable> ht = NewHashtable();
    const Integer perThread = kThreadCount / kThreadNumber;

    // The keys and the values are boxed before the threads are let loose,
    // so that the table is the only thing the threads share.
    std::vector<AutoPtr<IInteger>> boxedKeys(kThreadCount);
    std::vector<AutoPtr<IInteger>> boxedValues(kThreadCount);
    for (Integer i = 0;  i < kThreadCount;  ++i) {
        boxedKeys[i] = BoxInt(i);
        boxedValues[i] = BoxInt(i * 2);
    }

    // The answers of the table are counted in the thread that asks for
    // them rather than asserted there: what is asserted once the threads
    // are done is the count of the answers that were not the ones asked
    // for.
    std::vector<AutoPtr<TableFiller>> fillers;
    fillers.reserve(kThreadNumber);
    for (Integer t = 0;  t < kThreadNumber;  ++t) {
        AutoPtr<TableFiller> filler = new TableFiller(ht, &boxedKeys,
                &boxedValues, t * perThread, perThread);
        EXPECT_EQ(NOERROR, filler->Constructor());
        EXPECT_EQ(NOERROR, filler->Start());
        fillers.push_back(filler);
    }
    Integer failures = 0;
    for (AutoPtr<TableFiller>& filler : fillers) {
        EXPECT_EQ(NOERROR, filler->Join());
        failures += filler->mFailures;
    }
    EXPECT_EQ(0, failures);

    Integer size;
    ht->GetSize(size);
    EXPECT_EQ(perThread * kThreadNumber, size);

    Long sum = 0;
    for (Integer i = 0;  i < perThread * kThreadNumber;  ++i) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, ht->Get(BoxInt(i), value));
        ASSERT_NE(nullptr, value.Get());
        EXPECT_EQ(i * 2, UnboxInt(value));
        sum += UnboxInt(value);
    }
    EXPECT_EQ(static_cast<Long>(kThreadCount - 1) * kThreadCount, sum);

    // The pairs four threads put in are the pairs one walk answers.
    AutoPtr<IEnumeration> keys;
    EXPECT_EQ(NOERROR, ht->GetKeys(keys));
    Long keySum = 0;
    EXPECT_EQ(perThread * kThreadNumber, DrainEnumeration(keys, &keySum));
    EXPECT_EQ(static_cast<Long>(kThreadCount - 1) * kThreadCount / 2, keySum);

    // And the same table answers several walks at once.
    std::vector<AutoPtr<TableWalker>> walkers;
    walkers.reserve(kThreadNumber);
    for (Integer t = 0;  t < kThreadNumber;  ++t) {
        AutoPtr<TableWalker> walker = new TableWalker(ht, kThreadCount,
                static_cast<Long>(kThreadCount - 1) * kThreadCount);
        EXPECT_EQ(NOERROR, walker->Constructor());
        EXPECT_EQ(NOERROR, walker->Start());
        walkers.push_back(walker);
    }
    Integer walkFailures = 0;
    for (AutoPtr<TableWalker>& walker : walkers) {
        EXPECT_EQ(NOERROR, walker->Join());
        walkFailures += walker->mFailures;
    }
    EXPECT_EQ(0, walkFailures);
}

} // namespace
