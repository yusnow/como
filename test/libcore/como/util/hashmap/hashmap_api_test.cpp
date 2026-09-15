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

// Contract tests of IHashMap, one test per behavior that
// libcore/cdl/como/util/IHashMap.cdl states: every method is asked for its
// normal answer and for the edge the contract calls out (a null key, a null
// value, an error code, a view that shares the table, a fail-fast iterator).
// The heavy data-volume cases live in hashmap_load_test.cpp.

#include "como.core.ICharSequence.h"
#include "como.core.IInteger.h"
#include "como.core.ILong.h"
#include "como.util.CHashMap.h"
#include "como.util.CSimpleEntry.h"
#include "como.util.ICollection.h"
#include "como.util.IHashMap.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include <como/core/CoreUtils.h>
#include <comosp.h>
#include <gtest/gtest.h>
#include <limits>

using como::core::CoreUtils;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::core::ICharSequence;
using como::core::IInteger;
using como::core::ILong;
using como::util::CHashMap;
using como::util::CSimpleEntry;
using como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::ICollection;
using como::util::IHashMap;
using como::util::IID_IHashMap;
using como::util::IID_IMap;
using como::util::IID_IMapEntry;
using como::util::IIterator;
using como::util::IMap;
using como::util::IMapEntry;
using como::util::ISet;

namespace {

AutoPtr<IHashMap> NewHashMap()
{
    AutoPtr<IHashMap> map;
    ECode ec = CHashMap::New(IID_IHashMap, (IInterface**)&map);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_NE(nullptr, map.Get());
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

String UnboxStr(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(ICharSequence::Probe(obj));
}

void PutStringPairs(
    /* [in] */ IHashMap* map,
    /* [in] */ Integer count)
{
    for (Integer i = 0;  i < count;  ++i) {
        map->Put(BoxStr(String::Format("k%d", i).string()),
                BoxStr(String::Format("v%d", i).string()));
    }
}

Integer CountEntries(
    /* [in] */ IHashMap* map)
{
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
        AutoPtr<IInterface> entry;
        it->Next(entry);
        EXPECT_NE(nullptr, IMapEntry::Probe(entry));
        ++count;
    }
    return count;
}

// A key whose hash is always the same, whatever the value of `index` is:
// CLong answers the low 32 bits of its value as its hash, so every key of
// this shape lands in the same bin and forces that bin to be held as a tree.
AutoPtr<ILong> CollidingKey(
    /* [in] */ Integer index,
    /* [in] */ Long hash = 0x5eed)
{
    return BoxLong(hash + (static_cast<Long>(index) << 32));
}

//-------------------------------------------------------------------------
// Put / Get / ContainsKey / ContainsValue / Remove / IsEmpty / GetSize
//-------------------------------------------------------------------------

TEST(HashMapApiTest, PutAnswersPreviousValueAndReplacesIt)
{
    AutoPtr<IHashMap> map = NewHashMap();

    AutoPtr<IInterface> prev;
    EXPECT_EQ(NOERROR, map->Put(BoxStr("key"), BoxInt(1), &prev));
    EXPECT_EQ(nullptr, prev.Get());

    AutoPtr<IInterface> value;
    map->Get(BoxStr("key"), value);
    EXPECT_EQ(1, UnboxInt(value));

    prev = nullptr;
    EXPECT_EQ(NOERROR, map->Put(BoxStr("key"), BoxInt(2), &prev));
    EXPECT_EQ(1, UnboxInt(prev));

    value = nullptr;
    map->Get(BoxStr("key"), value);
    EXPECT_EQ(2, UnboxInt(value));

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(1, size);

    // The caller may ignore prevValue altogether.
    EXPECT_EQ(NOERROR, map->Put(BoxStr("key"), BoxInt(3)));
    value = nullptr;
    map->Get(BoxStr("key"), value);
    EXPECT_EQ(3, UnboxInt(value));
}

TEST(HashMapApiTest, GetContainsKeyContainsValueIsEmptyAndGetSize)
{
    AutoPtr<IHashMap> map = NewHashMap();

    Boolean empty;
    map->IsEmpty(empty);
    EXPECT_TRUE(empty);

    map->Put(BoxStr("a"), BoxInt(1));
    map->Put(BoxStr("b"), BoxInt(2));
    map->Put(BoxStr("c"), BoxInt(3));

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(3, size);
    map->IsEmpty(empty);
    EXPECT_FALSE(empty);

    Boolean contains;
    map->ContainsKey(BoxStr("a"), contains);
    EXPECT_TRUE(contains);
    map->ContainsKey(BoxStr("zz"), contains);
    EXPECT_FALSE(contains);
    map->ContainsValue(BoxInt(2), contains);
    EXPECT_TRUE(contains);
    map->ContainsValue(BoxInt(200), contains);
    EXPECT_FALSE(contains);

    AutoPtr<IInterface> value;
    map->Get(BoxStr("no-such-key"), value);
    EXPECT_EQ(nullptr, value.Get());
    map->Get(nullptr, value);
    EXPECT_EQ(nullptr, value.Get());
}

TEST(HashMapApiTest, RemoveAnswersPreviousValueAndShrinksTheTable)
{
    AutoPtr<IHashMap> map = NewHashMap();
    map->Put(BoxStr("a"), BoxInt(1));
    map->Put(BoxStr("b"), BoxInt(2));

    AutoPtr<IInterface> prev;
    EXPECT_EQ(NOERROR, map->Remove(BoxStr("a"), &prev));
    EXPECT_EQ(1, UnboxInt(prev));

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(1, size);

    AutoPtr<IInterface> value;
    map->Get(BoxStr("a"), value);
    EXPECT_EQ(nullptr, value.Get());
    Boolean contains;
    map->ContainsKey(BoxStr("a"), contains);
    EXPECT_FALSE(contains);

    // Dropping a key that is not there answers nothing and changes nothing.
    prev = nullptr;
    EXPECT_EQ(NOERROR, map->Remove(BoxStr("zz"), &prev));
    EXPECT_EQ(nullptr, prev.Get());
    map->GetSize(size);
    EXPECT_EQ(1, size);

    EXPECT_EQ(NOERROR, map->Remove(BoxStr("b")));
    map->GetSize(size);
    EXPECT_EQ(0, size);
    Boolean empty;
    map->IsEmpty(empty);
    EXPECT_TRUE(empty);
}

TEST(HashMapApiTest, NullKeyAndNullValueAreAllowed)
{
    AutoPtr<IHashMap> map = NewHashMap();
    EXPECT_EQ(NOERROR, map->Put(nullptr, BoxStr("value-of-null-key")));
    EXPECT_EQ(NOERROR, map->Put(BoxStr("key-with-null-value"), nullptr));

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(2, size);

    Boolean contains;
    map->ContainsKey(nullptr, contains);
    EXPECT_TRUE(contains);
    map->ContainsValue(nullptr, contains);
    EXPECT_TRUE(contains);

    AutoPtr<IInterface> value;
    map->Get(nullptr, value);
    EXPECT_STREQ("value-of-null-key", UnboxStr(value).string());

    value = nullptr;
    map->Get(BoxStr("key-with-null-value"), value);
    EXPECT_EQ(nullptr, value.Get());

    // A null key is a key like any other: it is found, replaced and dropped.
    AutoPtr<IInterface> prev;
    map->Put(nullptr, BoxStr("replaced"), &prev);
    EXPECT_STREQ("value-of-null-key", UnboxStr(prev).string());

    prev = nullptr;
    map->Remove(nullptr, &prev);
    EXPECT_STREQ("replaced", UnboxStr(prev).string());
    map->GetSize(size);
    EXPECT_EQ(1, size);
    map->ContainsKey(nullptr, contains);
    EXPECT_FALSE(contains);
}

TEST(HashMapApiTest, PutIfAbsentKeepsTheValueThatIsAlreadyThere)
{
    AutoPtr<IHashMap> map = NewHashMap();

    AutoPtr<IInterface> prev;
    EXPECT_EQ(NOERROR, map->PutIfAbsent(BoxStr("k"), BoxStr("first"), &prev));
    EXPECT_EQ(nullptr, prev.Get());

    prev = nullptr;
    EXPECT_EQ(NOERROR, map->PutIfAbsent(BoxStr("k"), BoxStr("second"), &prev));
    EXPECT_STREQ("first", UnboxStr(prev).string());

    AutoPtr<IInterface> value;
    map->Get(BoxStr("k"), value);
    EXPECT_STREQ("first", UnboxStr(value).string());

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(1, size);

    // A key that holds nothing is a key that is not answered, so the new
    // value is stored and nothing is answered back.
    map->Put(BoxStr("n"), nullptr);
    prev = nullptr;
    EXPECT_EQ(NOERROR, map->PutIfAbsent(BoxStr("n"), BoxStr("late"), &prev));
    EXPECT_EQ(nullptr, prev.Get());
    value = nullptr;
    map->Get(BoxStr("n"), value);
    EXPECT_STREQ("late", UnboxStr(value).string());

    map->GetSize(size);
    EXPECT_EQ(2, size);
}

//-------------------------------------------------------------------------
// PutAll / Clone / Equals / GetHashCode / Clear
//-------------------------------------------------------------------------

TEST(HashMapApiTest, PutAllMergesReplacesAndRejectsNull)
{
    AutoPtr<IHashMap> source = NewHashMap();
    source->Put(BoxStr("a"), BoxInt(1));
    source->Put(BoxStr("b"), BoxInt(2));

    AutoPtr<IHashMap> target = NewHashMap();
    target->Put(BoxStr("b"), BoxInt(20));
    target->Put(BoxStr("c"), BoxInt(30));

    EXPECT_EQ(NOERROR, target->PutAll(IMap::Probe(source)));

    Integer size;
    target->GetSize(size);
    EXPECT_EQ(3, size);

    AutoPtr<IInterface> value;
    target->Get(BoxStr("a"), value);
    EXPECT_EQ(1, UnboxInt(value));
    value = nullptr;
    target->Get(BoxStr("b"), value);
    EXPECT_EQ(2, UnboxInt(value));       // the pair of m replaced this one
    value = nullptr;
    target->Get(BoxStr("c"), value);
    EXPECT_EQ(30, UnboxInt(value));

    // Nothing changes when the other table is empty or is this one.
    AutoPtr<IHashMap> empty = NewHashMap();
    EXPECT_EQ(NOERROR, target->PutAll(IMap::Probe(empty)));
    target->GetSize(size);
    EXPECT_EQ(3, size);
    EXPECT_EQ(NOERROR, target->PutAll(IMap::Probe(target)));
    target->GetSize(size);
    EXPECT_EQ(3, size);

    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, target->PutAll(nullptr));
}

TEST(HashMapApiTest, CloneIsEqualAndIndependent)
{
    AutoPtr<IHashMap> map = NewHashMap();
    map->Put(BoxStr("a"), BoxInt(1));
    map->Put(BoxStr("b"), BoxInt(2));
    map->Put(nullptr, BoxInt(3));

    AutoPtr<IHashMap> clone;
    ECode ec = map->Clone(IID_IHashMap, (IInterface**)&clone);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_NE(nullptr, clone.Get());
    EXPECT_NE(IInterface::Probe(map), IInterface::Probe(clone));

    Boolean equals;
    map->Equals(clone, equals);
    EXPECT_TRUE(equals);

    Long hash, cloneHash;
    map->GetHashCode(hash);
    clone->GetHashCode(cloneHash);
    EXPECT_EQ(hash, cloneHash);

    Integer size;
    clone->GetSize(size);
    EXPECT_EQ(3, size);

    AutoPtr<IInterface> value;
    clone->Get(nullptr, value);
    EXPECT_EQ(3, UnboxInt(value));

    // The pairs are shared, the tables are not.
    clone->Put(BoxStr("c"), BoxInt(4));
    clone->Remove(BoxStr("a"));
    map->GetSize(size);
    EXPECT_EQ(3, size);
    clone->GetSize(size);
    EXPECT_EQ(3, size);
    value = nullptr;
    map->Get(BoxStr("c"), value);
    EXPECT_EQ(nullptr, value.Get());
    value = nullptr;
    map->Get(BoxStr("a"), value);
    EXPECT_EQ(1, UnboxInt(value));

    // The copy is also reachable through the interface it was built with.
    AutoPtr<IMap> asMap;
    ec = map->Clone(IID_IMap, (IInterface**)&asMap);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_NE(nullptr, asMap.Get());
    IMap::Probe(asMap)->GetSize(size);
    EXPECT_EQ(3, size);
}

TEST(HashMapApiTest, EqualsIsTheEqualityOfMaps)
{
    AutoPtr<IHashMap> a = NewHashMap();
    AutoPtr<IHashMap> b = NewHashMap();
    a->Put(BoxStr("x"), BoxInt(1));
    a->Put(BoxStr("y"), BoxInt(2));
    b->Put(BoxStr("y"), BoxInt(2));      // a different order of insertion
    b->Put(BoxStr("x"), BoxInt(1));

    Boolean equals;
    a->Equals(b, equals);
    EXPECT_TRUE(equals);
    b->Equals(a, equals);
    EXPECT_TRUE(equals);
    a->Equals(a, equals);
    EXPECT_TRUE(equals);

    b->Put(BoxStr("z"), BoxInt(3));      // one pair too many
    a->Equals(b, equals);
    EXPECT_FALSE(equals);
    b->Remove(BoxStr("z"));

    b->Put(BoxStr("x"), BoxInt(9));      // the same key, another value
    a->Equals(b, equals);
    EXPECT_FALSE(equals);
    b->Put(BoxStr("x"), BoxInt(1));

    a->Equals(BoxInt(1), equals);        // not a table at all
    EXPECT_FALSE(equals);
    a->Equals(nullptr, equals);
    EXPECT_FALSE(equals);

    AutoPtr<IHashMap> empty1 = NewHashMap();
    AutoPtr<IHashMap> empty2 = NewHashMap();
    empty1->Equals(empty2, equals);
    EXPECT_TRUE(equals);
    empty1->Equals(a, equals);
    EXPECT_FALSE(equals);

    // A key that maps to a null value is not a key that is not there.
    AutoPtr<IHashMap> withNull = NewHashMap();
    withNull->Put(BoxStr("x"), BoxInt(1));
    withNull->Put(BoxStr("y"), nullptr);
    withNull->Equals(a, equals);
    EXPECT_FALSE(equals);
}

TEST(HashMapApiTest, GetHashCodeAgreesWithEquals)
{
    AutoPtr<IHashMap> a = NewHashMap();
    AutoPtr<IHashMap> b = NewHashMap();
    for (Integer i = 0;  i < 100;  ++i) {
        a->Put(BoxInt(i), BoxInt(i * 2));
    }
    for (Integer i = 99;  i >= 0;  --i) {
        b->Put(BoxInt(i), BoxInt(i * 2));
    }

    Boolean equals;
    a->Equals(b, equals);
    EXPECT_TRUE(equals);

    Long hashA, hashB;
    a->GetHashCode(hashA);
    b->GetHashCode(hashB);
    EXPECT_EQ(hashA, hashB);

    AutoPtr<IHashMap> empty1 = NewHashMap();
    AutoPtr<IHashMap> empty2 = NewHashMap();
    empty1->GetHashCode(hashA);
    empty2->GetHashCode(hashB);
    EXPECT_EQ(0, hashA);
    EXPECT_EQ(hashA, hashB);

    // Another pair makes another hash.
    a->Put(BoxStr("one-more"), BoxInt(1));
    a->GetHashCode(hashA);
    b->GetHashCode(hashB);
    EXPECT_NE(hashA, hashB);
}

TEST(HashMapApiTest, ClearEmptiesTheTableAndItCanBeUsedAgain)
{
    AutoPtr<IHashMap> map = NewHashMap();
    PutStringPairs(map, 100);

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(100, size);

    AutoPtr<ISet> keys;
    AutoPtr<ICollection> values;
    AutoPtr<ISet> entries;
    map->GetKeySet(keys);
    map->GetValues(values);
    map->GetEntrySet(entries);
    keys->GetSize(size);
    EXPECT_EQ(100, size);
    values->GetSize(size);
    EXPECT_EQ(100, size);
    entries->GetSize(size);
    EXPECT_EQ(100, size);

    EXPECT_EQ(NOERROR, map->Clear());
    map->GetSize(size);
    EXPECT_EQ(0, size);
    Boolean empty;
    map->IsEmpty(empty);
    EXPECT_TRUE(empty);
    keys->GetSize(size);
    EXPECT_EQ(0, size);
    values->GetSize(size);
    EXPECT_EQ(0, size);
    entries->GetSize(size);
    EXPECT_EQ(0, size);

    AutoPtr<IInterface> value;
    map->Get(BoxStr("k7"), value);
    EXPECT_EQ(nullptr, value.Get());
    EXPECT_EQ(0, CountEntries(map));

    map->Put(BoxStr("again"), BoxInt(7));
    map->GetSize(size);
    EXPECT_EQ(1, size);
    value = nullptr;
    map->Get(BoxStr("again"), value);
    EXPECT_EQ(7, UnboxInt(value));
}

//-------------------------------------------------------------------------
// The three views: GetKeySet, GetValues, GetEntrySet
//-------------------------------------------------------------------------

TEST(HashMapApiTest, KeySetSharesTheTable)
{
    AutoPtr<IHashMap> map = NewHashMap();
    map->Put(BoxStr("a"), BoxInt(1));
    map->Put(BoxStr("b"), BoxInt(2));
    map->Put(BoxStr("c"), BoxInt(3));

    AutoPtr<ISet> keys;
    map->GetKeySet(keys);

    Integer size;
    keys->GetSize(size);
    EXPECT_EQ(3, size);

    Boolean contains;
    keys->Contains(BoxStr("b"), contains);
    EXPECT_TRUE(contains);
    keys->Contains(BoxStr("zz"), contains);
    EXPECT_FALSE(contains);

    // Dropping a key from the set drops its pair from the table.
    Boolean contained = false;
    keys->Remove(BoxStr("b"), &contained);
    EXPECT_TRUE(contained);
    map->GetSize(size);
    EXPECT_EQ(2, size);
    AutoPtr<IInterface> value;
    map->Get(BoxStr("b"), value);
    EXPECT_EQ(nullptr, value.Get());

    contained = true;
    keys->Remove(BoxStr("b"), &contained);
    EXPECT_FALSE(contained);
    map->GetSize(size);
    EXPECT_EQ(2, size);

    // The set is a view, so the keys it walks are the ones left.
    AutoPtr<IIterator> it;
    keys->GetIterator(it);
    Integer count = 0;
    while (true) {
        Boolean hasNext = false;
        it->HasNext(hasNext);
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> key;
        it->Next(key);
        map->ContainsKey(key, contains);
        EXPECT_TRUE(contains);
        ++count;
    }
    EXPECT_EQ(2, count);

    keys->Clear();
    map->GetSize(size);
    EXPECT_EQ(0, size);
}

TEST(HashMapApiTest, ValuesSharesTheTable)
{
    AutoPtr<IHashMap> map = NewHashMap();
    map->Put(BoxStr("a"), BoxInt(1));
    map->Put(BoxStr("b"), BoxInt(2));
    map->Put(BoxStr("c"), BoxInt(3));

    AutoPtr<ICollection> values;
    map->GetValues(values);

    Integer size;
    values->GetSize(size);
    EXPECT_EQ(3, size);

    Boolean contains;
    values->Contains(BoxInt(2), contains);
    EXPECT_TRUE(contains);
    values->Contains(BoxInt(200), contains);
    EXPECT_FALSE(contains);

    AutoPtr<IIterator> it;
    values->GetIterator(it);
    Integer count = 0;
    Long sum = 0;
    while (true) {
        Boolean hasNext = false;
        it->HasNext(hasNext);
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> value;
        it->Next(value);
        sum += UnboxInt(value);
        ++count;
    }
    EXPECT_EQ(3, count);
    EXPECT_EQ(6, sum);

    // A collection of values drops one of them, and with it the pair.
    Boolean changed = false;
    values->Remove(BoxInt(2), &changed);
    EXPECT_TRUE(changed);
    map->GetSize(size);
    EXPECT_EQ(2, size);
    AutoPtr<IInterface> v;
    map->Get(BoxStr("b"), v);
    EXPECT_EQ(nullptr, v.Get());

    changed = true;
    values->Remove(BoxInt(2), &changed);
    EXPECT_FALSE(changed);

    values->Clear();
    map->GetSize(size);
    EXPECT_EQ(0, size);
}

TEST(HashMapApiTest, EntrySetSharesTheTable)
{
    AutoPtr<IHashMap> map = NewHashMap();
    map->Put(BoxStr("a"), BoxInt(1));
    map->Put(BoxStr("b"), BoxInt(2));
    map->Put(BoxStr("c"), BoxInt(3));

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);

    Integer size;
    entries->GetSize(size);
    EXPECT_EQ(3, size);

    // Every pair the walk answers is the pair the table holds.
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
        it->Next(obj);
        IMapEntry* entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry);
        AutoPtr<IInterface> key, value, stored;
        entry->GetKey(key);
        entry->GetValue(value);
        map->Get(key, stored);
        EXPECT_EQ(UnboxInt(value), UnboxInt(stored));
        ++count;
    }
    EXPECT_EQ(3, count);

    // An entry is found by the equality of its pair, not by identity.
    AutoPtr<IMapEntry> equalEntry;
    CSimpleEntry::New(BoxStr("a"), BoxInt(1), IID_IMapEntry,
            (IInterface**)&equalEntry);
    Boolean contains;
    entries->Contains(equalEntry, contains);
    EXPECT_TRUE(contains);

    AutoPtr<IMapEntry> otherValue;
    CSimpleEntry::New(BoxStr("a"), BoxInt(11), IID_IMapEntry,
            (IInterface**)&otherValue);
    entries->Contains(otherValue, contains);
    EXPECT_FALSE(contains);

    entries->Contains(BoxStr("a"), contains);
    EXPECT_FALSE(contains);

    entries->Clear();
    map->GetSize(size);
    EXPECT_EQ(0, size);
}

TEST(HashMapApiTest, EntrySetRemoveMatchesBothTheKeyAndTheValue)
{
    AutoPtr<IHashMap> map = NewHashMap();
    map->Put(BoxStr("a"), BoxStr("1"));
    map->Put(BoxStr("b"), BoxStr("2"));

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);

    // The key is there but holds another value, so no pair is dropped.
    AutoPtr<IMapEntry> wrongValue;
    CSimpleEntry::New(BoxStr("a"), BoxStr("9"), IID_IMapEntry,
            (IInterface**)&wrongValue);
    Boolean contained = true;
    entries->Remove(wrongValue, &contained);
    EXPECT_FALSE(contained);

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(2, size);

    // An entry equal to the pair drops it, and only it.
    AutoPtr<IMapEntry> equalEntry;
    CSimpleEntry::New(BoxStr("a"), BoxStr("1"), IID_IMapEntry,
            (IInterface**)&equalEntry);
    contained = false;
    entries->Remove(equalEntry, &contained);
    EXPECT_TRUE(contained);

    map->GetSize(size);
    EXPECT_EQ(1, size);
    AutoPtr<IInterface> value;
    map->Get(BoxStr("a"), value);
    EXPECT_EQ(nullptr, value.Get());
    value = nullptr;
    map->Get(BoxStr("b"), value);
    EXPECT_STREQ("2", UnboxStr(value).string());

    // Something that is not an entry at all is not removed.
    contained = true;
    entries->Remove(BoxStr("b"), &contained);
    EXPECT_FALSE(contained);
    map->GetSize(size);
    EXPECT_EQ(1, size);
}

TEST(HashMapApiTest, EntrySetSetValueWritesThroughToTheTable)
{
    AutoPtr<IHashMap> map = NewHashMap();
    map->Put(BoxStr("a"), BoxInt(1));
    map->Put(BoxStr("b"), BoxInt(2));

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);

    Integer rewritten = 0;
    while (true) {
        Boolean hasNext = false;
        it->HasNext(hasNext);
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> obj;
        it->Next(obj);
        IMapEntry* entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry);
        AutoPtr<IInterface> key, prev;
        entry->GetKey(key);
        EXPECT_EQ(NOERROR, entry->SetValue(BoxInt(100), &prev));
        EXPECT_NE(nullptr, prev.Get());
        AutoPtr<IInterface> value;
        map->Get(key, value);
        EXPECT_EQ(100, UnboxInt(value));
        ++rewritten;
    }
    EXPECT_EQ(2, rewritten);
}

//-------------------------------------------------------------------------
// Iterators
//-------------------------------------------------------------------------

TEST(HashMapApiTest, IteratorWalksEveryPairOnce)
{
    const Integer kCount = 500;
    AutoPtr<IHashMap> map = NewHashMap();
    for (Integer i = 0;  i < kCount;  ++i) {
        map->Put(BoxInt(i), BoxInt(i));
    }

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);

    Long sum = 0;
    Integer count = 0;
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
        EXPECT_EQ(UnboxInt(key), UnboxInt(value));
        sum += UnboxInt(key);
        ++count;
    }
    EXPECT_EQ(kCount, count);
    EXPECT_EQ(static_cast<Long>(kCount - 1) * kCount / 2, sum);
}

TEST(HashMapApiTest, IteratorRemoveDropsThePairItAnswered)
{
    AutoPtr<IHashMap> map = NewHashMap();
    PutStringPairs(map, 10);

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);

    Integer removed = 0;
    while (true) {
        Boolean hasNext = false;
        it->HasNext(hasNext);
        if (!hasNext) {
            break;
        }
        AutoPtr<IInterface> obj;
        it->Next(obj);
        IMapEntry* entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry);
        AutoPtr<IInterface> key;
        entry->GetKey(key);
        EXPECT_EQ(NOERROR, it->Remove());

        Integer size;
        map->GetSize(size);
        EXPECT_EQ(9 - removed, size);
        AutoPtr<IInterface> value;
        map->Get(key, value);
        EXPECT_EQ(nullptr, value.Get());
        ++removed;
    }
    EXPECT_EQ(10, removed);

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(0, size);
    Boolean empty;
    map->IsEmpty(empty);
    EXPECT_TRUE(empty);
}

TEST(HashMapApiTest, IteratorAnswersErrorsAtItsEnds)
{
    AutoPtr<IHashMap> map = NewHashMap();
    map->Put(BoxStr("a"), BoxInt(1));

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);

    // Removing before the walk has answered a pair is illegal.
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(NOERROR, it->Remove());

    // The pair that was answered is gone, so a second removal is illegal.
    EXPECT_EQ(E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    // And so is walking past the last pair.
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));

    Boolean hasNext;
    it->HasNext(hasNext);
    EXPECT_FALSE(hasNext);
}

TEST(HashMapApiTest, IteratorFailsFastWhenTheTableIsModified)
{
    AutoPtr<IHashMap> map = NewHashMap();
    PutStringPairs(map, 10);

    AutoPtr<ISet> entries;
    map->GetEntrySet(entries);
    AutoPtr<IIterator> it;
    entries->GetIterator(it);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));

    // A pair put into the table is a change the walk does not expect.
    EXPECT_EQ(NOERROR, map->Put(BoxStr("brand-new"), BoxInt(1)));
    EXPECT_EQ(E_CONCURRENT_MODIFICATION_EXCEPTION, it->Next(obj));

    // Replacing the value of a key that is already there is not.
    it = nullptr;
    entries->GetIterator(it);
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(NOERROR, map->Put(BoxStr("k0"), BoxInt(1)));
    EXPECT_EQ(NOERROR, it->Next(obj));

    // The keys and the values fail fast through the very same walk.
    AutoPtr<ISet> keys;
    map->GetKeySet(keys);
    AutoPtr<IIterator> keyIt;
    keys->GetIterator(keyIt);
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, keyIt->Next(key));
    EXPECT_EQ(NOERROR, map->Remove(BoxStr("k1")));
    EXPECT_EQ(E_CONCURRENT_MODIFICATION_EXCEPTION, keyIt->Next(key));
}

//-------------------------------------------------------------------------
// Constructors and keys of another type
//-------------------------------------------------------------------------

TEST(HashMapApiTest, ConstructorsCheckTheirArguments)
{
    AutoPtr<IHashMap> map;

    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CHashMap::New(-1, IID_IHashMap, (IInterface**)&map));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CHashMap::New(16, 0.0f, IID_IHashMap, (IInterface**)&map));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CHashMap::New(16, -1.0f, IID_IHashMap, (IInterface**)&map));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CHashMap::New(16, std::numeric_limits<Float>::quiet_NaN(),
                    IID_IHashMap, (IInterface**)&map));

    // A room of zero is legal, and a room that is too big is cut down.
    AutoPtr<IHashMap> zero;
    EXPECT_EQ(NOERROR, CHashMap::New(0, IID_IHashMap, (IInterface**)&zero));
    zero->Put(BoxStr("a"), BoxInt(1));
    Integer size;
    zero->GetSize(size);
    EXPECT_EQ(1, size);

    AutoPtr<IHashMap> huge;
    EXPECT_EQ(NOERROR, CHashMap::New(IInteger::MAX_VALUE, IID_IHashMap,
            (IInterface**)&huge));
    huge->Put(BoxStr("a"), BoxInt(1));
    huge->GetSize(size);
    EXPECT_EQ(1, size);

    // A load factor above one only puts the resize off.
    AutoPtr<IHashMap> lazy;
    EXPECT_EQ(NOERROR, CHashMap::New(4, 100.0f, IID_IHashMap,
            (IInterface**)&lazy));
    for (Integer i = 0;  i < 400;  ++i) {
        lazy->Put(BoxInt(i), BoxInt(i));
    }
    lazy->GetSize(size);
    EXPECT_EQ(400, size);
}

TEST(HashMapApiTest, CopyConstructorCopiesEveryPair)
{
    AutoPtr<IHashMap> source = NewHashMap();
    source->Put(BoxStr("a"), BoxInt(1));
    source->Put(BoxStr("b"), BoxInt(2));
    source->Put(nullptr, BoxInt(3));

    AutoPtr<IHashMap> copy;
    EXPECT_EQ(NOERROR, CHashMap::New(IMap::Probe(source), IID_IHashMap,
            (IInterface**)&copy));

    Integer size;
    copy->GetSize(size);
    EXPECT_EQ(3, size);

    Boolean equals;
    source->Equals(copy, equals);
    EXPECT_TRUE(equals);

    AutoPtr<IInterface> value;
    copy->Get(nullptr, value);
    EXPECT_EQ(3, UnboxInt(value));

    // The copy is a table of its own.
    copy->Put(BoxStr("d"), BoxInt(4));
    source->GetSize(size);
    EXPECT_EQ(3, size);
    source->Equals(copy, equals);
    EXPECT_FALSE(equals);
}

TEST(HashMapApiTest, AKeyOfAnotherTypeMatchesNothing)
{
    AutoPtr<IHashMap> map = NewHashMap();
    map->Put(BoxStr("1"), BoxStr("one"));
    map->Put(BoxInt(1), BoxStr("1"));

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(2, size);

    // A Long is neither the String nor the Integer that was put.
    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, map->Get(BoxLong(1), value));
    EXPECT_EQ(nullptr, value.Get());

    Boolean contains;
    map->ContainsKey(BoxLong(1), contains);
    EXPECT_FALSE(contains);
    map->ContainsValue(BoxLong(1), contains);
    EXPECT_FALSE(contains);

    EXPECT_EQ(NOERROR, map->Remove(BoxLong(1)));
    map->GetSize(size);
    EXPECT_EQ(2, size);
}

//-------------------------------------------------------------------------
// A bin held as a tree
//-------------------------------------------------------------------------

TEST(HashMapApiTest, CollidingKeysAreHeldAsATreeAndStayReachable)
{
    const Integer kCount = 2000;
    AutoPtr<IHashMap> map = NewHashMap();
    for (Integer i = 0;  i < kCount;  ++i) {
        map->Put(CollidingKey(i), CollidingKey(i));
    }

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(kCount, size);

    Boolean contains;
    for (Integer i = 0;  i < kCount;  ++i) {
        AutoPtr<IInterface> value;
        map->Get(CollidingKey(i), value);
        ASSERT_NE(nullptr, value.Get());
        EXPECT_EQ(static_cast<Long>(i), UnboxLong(value) >> 32);
    }
    map->ContainsKey(CollidingKey(kCount), contains);
    EXPECT_FALSE(contains);

    EXPECT_EQ(kCount, CountEntries(map));

    // Emptying a tree bin a half at a time keeps the rest of it reachable.
    for (Integer i = 0;  i < kCount;  i += 2) {
        AutoPtr<IInterface> prev;
        map->Remove(CollidingKey(i), &prev);
        ASSERT_NE(nullptr, prev.Get());
    }
    map->GetSize(size);
    EXPECT_EQ(kCount / 2, size);

    for (Integer i = 0;  i < kCount;  ++i) {
        AutoPtr<IInterface> value;
        map->Get(CollidingKey(i), value);
        if (i % 2 == 0) {
            EXPECT_EQ(nullptr, value.Get());
        }
        else {
            ASSERT_NE(nullptr, value.Get());
            EXPECT_EQ(static_cast<Long>(i), UnboxLong(value) >> 32);
        }
    }

    map->Clear();
    map->GetSize(size);
    EXPECT_EQ(0, size);
}

} // namespace
