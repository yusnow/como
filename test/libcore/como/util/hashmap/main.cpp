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
#include "como.core.ICharSequence.h"
#include "como.core.ICloneable.h"
#include "como.core.IDouble.h"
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
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::ICloneable;
using como::core::IDouble;
using como::core::IInteger;
using como::core::ILong;
using como::util::CHashMap;
using como::util::CSimpleEntry;
using como::util::ICollection;
using como::util::IHashMap;
using como::util::IID_IHashMap;
using como::util::IID_IMapEntry;
using como::util::IIterator;
using como::util::IMap;
using como::util::IMapEntry;
using como::Object;
using como::util::ISet;

static AutoPtr<IInterface> BoxString(
    /* [in] */ const String& str)
{
    return CoreUtils::Box(str);
}

static String UnboxString(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(ICharSequence::Probe(obj));
}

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

static AutoPtr<IHashMap> NewHashMap()
{
    AutoPtr<IHashMap> map;
    ECode ec = CHashMap::New(IID_IHashMap, (IInterface**)&map);
    EXPECT_EQ(NOERROR, ec);
    return map;
}

/** Counts what an iterator of a set hands back. */
static Integer CountOf(
    /* [in] */ ISet* set)
{
    AutoPtr<IIterator> it;
    set->GetIterator(it);
    // Not ASSERT: what is asked of the set here has to be said without
    // leaving the counting half done.
    EXPECT_NE(nullptr, it.Get());
    if (nullptr == it.Get()) {
        return -1;
    }

    Integer count = 0;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        EXPECT_NE(nullptr, obj.Get());
        count++;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    return count;
}

/** Counts what an iterator of a collection hands back. */
static Integer CountOf(
    /* [in] */ ICollection* collection)
{
    AutoPtr<IIterator> it;
    collection->GetIterator(it);
    EXPECT_NE(nullptr, it.Get());
    if (nullptr == it.Get()) {
        return -1;
    }

    Integer count = 0;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        EXPECT_NE(nullptr, obj.Get());
        count++;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    return count;
}

/**
 * The metadata of the component must be able to describe the coclass: it
 * is what the FFI and the RPC resolve a method against. A table is also a
 * plain map, and it is empty when it is made.
 */
TEST(HashMapTest, TestIsRegisteredAsHashMap)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    EXPECT_NE(nullptr, IMap::Probe(map.Get()));

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);

    Boolean empty = false;
    EXPECT_EQ(NOERROR, map->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // A table of a stated room, of a stated room and load factor, and of
    // another table, are empty tables as well.
    AutoPtr<IHashMap> sized;
    EXPECT_EQ(NOERROR, CHashMap::New(1, IID_IHashMap, (IInterface**)&sized));
    ASSERT_NE(nullptr, sized.Get());
    EXPECT_EQ(NOERROR, sized->IsEmpty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<IHashMap> loaded;
    EXPECT_EQ(NOERROR, CHashMap::New(2, 2.0f, IID_IHashMap,
            (IInterface**)&loaded));
    ASSERT_NE(nullptr, loaded.Get());
    EXPECT_EQ(NOERROR, loaded->IsEmpty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<IHashMap> copy;
    EXPECT_EQ(NOERROR, CHashMap::New(IMap::Probe(map), IID_IHashMap,
            (IInterface**)&copy));
    ASSERT_NE(nullptr, copy.Get());
    EXPECT_EQ(NOERROR, copy->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // A room that is not one, and a load factor that is not one, are not
    // the making of a table.
    AutoPtr<IHashMap> wrongRoom;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CHashMap::New(-1, IID_IHashMap,
            (IInterface**)&wrongRoom));

    AutoPtr<IHashMap> wrongFactor;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CHashMap::New(2, 0.0f, IID_IHashMap,
            (IInterface**)&wrongFactor));
}

/**
 * What is put in the table under a key is what is answered for it, and it
 * is answered until the key is dropped: a second put under the same key
 * takes the place of the first one, and the value it takes the place of is
 * the one the caller is answered with.
 */
TEST(HashMapTest, TestPutGetReplaceAndRemove)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<IInterface> key = BoxString(String("IInteger::MAX_VALUE"));
    AutoPtr<IInterface> value = BoxString(String("0x7fffffff"));

    AutoPtr<IInterface> prevValue;
    EXPECT_EQ(NOERROR, map->Put(key, value, &prevValue));
    EXPECT_EQ(nullptr, prevValue.Get());

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, map->Get(key, got));
    ASSERT_NE(nullptr, got.Get());
    EXPECT_STREQ("0x7fffffff", UnboxString(got).string());

    Boolean contains = false;
    EXPECT_EQ(NOERROR, map->ContainsKey(key, contains));
    EXPECT_TRUE(contains);

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    // The second value takes the place of the first one, and the first one
    // is answered to the caller.
    AutoPtr<IInterface> nextValue = BoxString(String("2147483647"));
    prevValue = nullptr;
    EXPECT_EQ(NOERROR, map->Put(key, nextValue, &prevValue));
    ASSERT_NE(nullptr, prevValue.Get());
    EXPECT_STREQ("0x7fffffff", UnboxString(prevValue).string());

    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    got = nullptr;
    EXPECT_EQ(NOERROR, map->Get(key, got));
    EXPECT_STREQ("2147483647", UnboxString(got).string());

    // Dropping the key answers the value that was there, and the key is
    // not in the table any more.
    AutoPtr<IInterface> removed;
    EXPECT_EQ(NOERROR, map->Remove(key, &removed));
    ASSERT_NE(nullptr, removed.Get());
    EXPECT_STREQ("2147483647", UnboxString(removed).string());

    EXPECT_EQ(NOERROR, map->ContainsKey(key, contains));
    EXPECT_FALSE(contains);
    got = value;
    EXPECT_EQ(NOERROR, map->Get(key, got));
    EXPECT_EQ(nullptr, got.Get());

    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, map->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // Dropping a key that is not there answers nothing at all, and it is
    // not an error.
    AutoPtr<IInterface> nothing;
    EXPECT_EQ(NOERROR, map->Remove(key, &nothing));
    EXPECT_EQ(nullptr, nothing.Get());
}

/**
 * A key of nothing and a value of nothing are put in the table the way the
 * contract of Put says they are: a key of nothing is one key of its own,
 * and finding one is not the same as finding a key whose value is nothing.
 */
TEST(HashMapTest, TestNoKeyAndNoValueArePutIn)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<IInterface> value = BoxString(String("nothing"));
    EXPECT_EQ(NOERROR, map->Put(nullptr, value));

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, map->Get(nullptr, got));
    ASSERT_NE(nullptr, got.Get());
    EXPECT_STREQ("nothing", UnboxString(got).string());

    Boolean contains = false;
    EXPECT_EQ(NOERROR, map->ContainsKey(nullptr, contains));
    EXPECT_TRUE(contains);

    // A value of nothing under a key that is one: the key is in the table,
    // and what it maps to is nothing.
    AutoPtr<IInterface> key = BoxString(String("key"));
    EXPECT_EQ(NOERROR, map->Put(key, nullptr));
    EXPECT_EQ(NOERROR, map->ContainsKey(key, contains));
    EXPECT_TRUE(contains);

    got = value;
    EXPECT_EQ(NOERROR, map->Get(key, got));
    EXPECT_EQ(nullptr, got.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);

    // A value of nothing is a value of the table, and it is found by it.
    EXPECT_EQ(NOERROR, map->ContainsValue(nullptr, contains));
    EXPECT_TRUE(contains);

    // The key of nothing is dropped like any other one.
    AutoPtr<IInterface> removed;
    EXPECT_EQ(NOERROR, map->Remove(nullptr, &removed));
    ASSERT_NE(nullptr, removed.Get());
    EXPECT_STREQ("nothing", UnboxString(removed).string());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * Two keys that hash the same are told apart by what they are, and both of
 * them keep the value they were given: the walk of a place in the table is
 * what tells them apart, and it is the first thing lost when a place is
 * walked by the hash alone.
 */
TEST(HashMapTest, TestTwoKeysOfTheSameHashAreToldApart)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    // "Aa" and "BB" are two keys that hash the same: 2112 in Java.
    AutoPtr<IInterface> first = BoxString(String("Aa"));
    AutoPtr<IInterface> second = BoxString(String("BB"));
    EXPECT_EQ(NOERROR, map->Put(first, BoxString(String("first"))));
    EXPECT_EQ(NOERROR, map->Put(second, BoxString(String("second"))));

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, map->Get(first, got));
    EXPECT_STREQ("first", UnboxString(got).string());

    got = nullptr;
    EXPECT_EQ(NOERROR, map->Get(second, got));
    EXPECT_STREQ("second", UnboxString(got).string());

    // Dropping one of them leaves the other one alone.
    EXPECT_EQ(NOERROR, map->Remove(first));
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    got = nullptr;
    EXPECT_EQ(NOERROR, map->Get(second, got));
    EXPECT_STREQ("second", UnboxString(got).string());

    Boolean contains = false;
    EXPECT_EQ(NOERROR, map->ContainsKey(first, contains));
    EXPECT_FALSE(contains);
}

/**
 * A key is told by what it is and not only by the number of it: the number
 * one is a different key for every one of the types it can be held in.
 */
TEST(HashMapTest, TestAKeyIsToldByItsTypeAndItsNumber)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<IInterface> oneInteger = BoxInt(1);
    AutoPtr<IInterface> oneLong = CoreUtils::Box((Long)1);
    AutoPtr<IInterface> oneDouble = CoreUtils::Box((Double)1.0);
    AutoPtr<IInterface> oneString = BoxString(String("1"));

    EXPECT_EQ(NOERROR, map->Put(oneInteger, BoxString(String("integer"))));
    EXPECT_EQ(NOERROR, map->Put(oneLong, BoxString(String("long"))));
    EXPECT_EQ(NOERROR, map->Put(oneDouble, BoxString(String("double"))));
    EXPECT_EQ(NOERROR, map->Put(oneString, BoxString(String("string"))));

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(4, size);

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, map->Get(oneInteger, got));
    EXPECT_STREQ("integer", UnboxString(got).string());
    got = nullptr;
    EXPECT_EQ(NOERROR, map->Get(oneLong, got));
    EXPECT_STREQ("long", UnboxString(got).string());
    got = nullptr;
    EXPECT_EQ(NOERROR, map->Get(oneDouble, got));
    EXPECT_STREQ("double", UnboxString(got).string());
    got = nullptr;
    EXPECT_EQ(NOERROR, map->Get(oneString, got));
    EXPECT_STREQ("string", UnboxString(got).string());
}

/**
 * Every pair of a table of many is kept: the table is made wider as it
 * fills, and what was put in before the widening is still answered for.
 */
TEST(HashMapTest, TestManyEntriesAreKept)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    static const Integer NUMBER = 256;

    for (Integer i = 0; i < NUMBER; i++) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(i * 10)));
    }

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(NUMBER, size);

    for (Integer i = 0; i < NUMBER; i++) {
        AutoPtr<IInterface> got;
        EXPECT_EQ(NOERROR, map->Get(BoxInt(i), got)) << "key: " << i;
        ASSERT_NE(nullptr, got.Get()) << "key: " << i;
        EXPECT_EQ(i * 10, UnboxInt(got)) << "key: " << i;
    }

    // The keys are dropped one by one, and the table is empty at the end
    // of it.
    for (Integer i = 0; i < NUMBER; i++) {
        AutoPtr<IInterface> removed;
        EXPECT_EQ(NOERROR, map->Remove(BoxInt(i), &removed)) << "key: " << i;
        ASSERT_NE(nullptr, removed.Get()) << "key: " << i;
        EXPECT_EQ(i * 10, UnboxInt(removed)) << "key: " << i;

        Integer left = -1;
        EXPECT_EQ(NOERROR, map->GetSize(left));
        EXPECT_EQ(NUMBER - i - 1, left);
    }

    Boolean empty = false;
    EXPECT_EQ(NOERROR, map->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/**
 * The keys, the values and the pairs of the table are the table itself:
 * they are the same size, they are walked in whole, and a key dropped out
 * of the set of the keys is dropped out of the table.
 */
TEST(HashMapTest, TestTheKeysTheValuesAndThePairsAreTheTable)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    static const Integer NUMBER = 8;

    for (Integer i = 0; i < NUMBER; i++) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxString(String::Format(
                "value %d", i))));
    }

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());
    Integer keySize = -1;
    EXPECT_EQ(NOERROR, keys->GetSize(keySize));
    EXPECT_EQ(NUMBER, keySize);
    EXPECT_EQ(NUMBER, CountOf(keys));

    AutoPtr<ICollection> values;
    EXPECT_EQ(NOERROR, map->GetValues(values));
    ASSERT_NE(nullptr, values.Get());
    Integer valueSize = -1;
    EXPECT_EQ(NOERROR, values->GetSize(valueSize));
    EXPECT_EQ(NUMBER, valueSize);
    EXPECT_EQ(NUMBER, CountOf(values));

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());
    Integer entrySize = -1;
    EXPECT_EQ(NOERROR, entries->GetSize(entrySize));
    EXPECT_EQ(NUMBER, entrySize);

    // Every pair hands back the key it is under and the value it holds.
    AutoPtr<IIterator> it;
    entries->GetIterator(it);
    ASSERT_NE(nullptr, it.Get());
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    Integer counted = 0;
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        IMapEntry* entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry);

        AutoPtr<IInterface> key, value;
        EXPECT_EQ(NOERROR, entry->GetKey(key));
        EXPECT_EQ(NOERROR, entry->GetValue(value));
        ASSERT_NE(nullptr, key.Get());
        ASSERT_NE(nullptr, value.Get());

        Integer number = UnboxInt(key);
        EXPECT_GE(number, 0);
        EXPECT_LT(number, NUMBER);

        String expected = String::Format("value %d", number);
        EXPECT_STREQ(expected.string(), UnboxString(value).string());
        counted++;

        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(NUMBER, counted);

    // A key dropped out of the set of the keys is dropped out of the
    // table, and out of the values with it.
    Boolean modified = false;
    EXPECT_EQ(NOERROR, keys->Remove(BoxInt(3), &modified));
    EXPECT_TRUE(modified);

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(NUMBER - 1, size);

    Boolean contains = false;
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxInt(3), contains));
    EXPECT_FALSE(contains);
    EXPECT_EQ(NOERROR, map->ContainsValue(BoxString(String("value 3")),
            contains));
    EXPECT_FALSE(contains);
}

/**
 * Every pair of another table is made a pair of this one, and a pair this
 * table has already takes the value of the other one.
 */
TEST(HashMapTest, TestEverythingIsPutInFromAnotherTable)
{
    AutoPtr<IHashMap> source = NewHashMap();
    AutoPtr<IHashMap> destination = NewHashMap();
    ASSERT_NE(nullptr, source.Get());
    ASSERT_NE(nullptr, destination.Get());

    EXPECT_EQ(NOERROR, source->Put(BoxString(String("one")), BoxInt(1)));
    EXPECT_EQ(NOERROR, source->Put(BoxString(String("two")), BoxInt(2)));

    // This one has the first of them already, with another value.
    EXPECT_EQ(NOERROR, destination->Put(BoxString(String("one")), BoxInt(11)));

    EXPECT_EQ(NOERROR, destination->PutAll(IMap::Probe(source)));

    Integer size = -1;
    EXPECT_EQ(NOERROR, destination->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, destination->Get(BoxString(String("one")), got));
    EXPECT_EQ(1, UnboxInt(got));
    got = nullptr;
    EXPECT_EQ(NOERROR, destination->Get(BoxString(String("two")), got));
    EXPECT_EQ(2, UnboxInt(got));

    // The table the pairs are read out of is not changed by it.
    EXPECT_EQ(NOERROR, source->GetSize(size));
    EXPECT_EQ(2, size);

    // A table of nothing is not one to put the pairs of.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            destination->PutAll(nullptr));
}

/**
 * A value is put in only when the key is not there yet, and the value the
 * caller is answered with is the one the key maps to afterwards.
 */
TEST(HashMapTest, TestAValueIsPutInOnlyWhenItIsNotThere)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<IInterface> key = BoxString(String("key"));
    AutoPtr<IInterface> first = BoxString(String("first"));

    AutoPtr<IInterface> prevValue;
    EXPECT_EQ(NOERROR, map->PutIfAbsent(key, first, &prevValue));
    EXPECT_EQ(nullptr, prevValue.Get());

    AutoPtr<IInterface> second = BoxString(String("second"));
    prevValue = nullptr;
    EXPECT_EQ(NOERROR, map->PutIfAbsent(key, second, &prevValue));
    ASSERT_NE(nullptr, prevValue.Get());
    EXPECT_STREQ("first", UnboxString(prevValue).string());

    // It is the first one that stays in the table.
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, map->Get(key, got));
    EXPECT_STREQ("first", UnboxString(got).string());

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * The table is emptied, and a value is found in it by what it is rather
 * than by the key it is under.
 */
TEST(HashMapTest, TestTheTableIsEmptiedAndAValueIsFoundInIt)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    EXPECT_EQ(NOERROR, map->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, map->Put(BoxInt(2), BoxString(String("one"))));

    // Two keys map to the same value, and it is found by either of them.
    Boolean contains = false;
    EXPECT_EQ(NOERROR, map->ContainsValue(BoxString(String("one")), contains));
    EXPECT_TRUE(contains);
    EXPECT_EQ(NOERROR, map->ContainsValue(BoxString(String("two")), contains));
    EXPECT_FALSE(contains);

    EXPECT_EQ(NOERROR, map->Clear());

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, map->IsEmpty(empty));
    EXPECT_TRUE(empty);

    EXPECT_EQ(NOERROR, map->ContainsValue(BoxString(String("one")), contains));
    EXPECT_FALSE(contains);

    // The empty table is filled again, and what is put in it is answered
    // for.
    EXPECT_EQ(NOERROR, map->Put(BoxInt(3), BoxString(String("three"))));
    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, map->Get(BoxInt(3), got));
    EXPECT_STREQ("three", UnboxString(got).string());
}

/**
 * Two tables of the same pairs are the same table, whatever order the pairs
 * were put in, and they answer the same hash: a table of another pair, and
 * something that is not a table at all, are not this table.
 */
TEST(HashMapTest, TestTwoTablesOfTheSamePairsAreEqual)
{
    AutoPtr<IHashMap> first = NewHashMap();
    AutoPtr<IHashMap> second = NewHashMap();
    ASSERT_NE(nullptr, first.Get());
    ASSERT_NE(nullptr, second.Get());

    EXPECT_EQ(NOERROR, first->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, first->Put(BoxInt(2), BoxString(String("two"))));

    // The same pairs, put in the other order.
    EXPECT_EQ(NOERROR, second->Put(BoxInt(2), BoxString(String("two"))));
    EXPECT_EQ(NOERROR, second->Put(BoxInt(1), BoxString(String("one"))));

    Boolean equal = false;
    EXPECT_EQ(NOERROR, first->Equals(second, equal));
    EXPECT_TRUE(equal);
    EXPECT_EQ(NOERROR, second->Equals(first, equal));
    EXPECT_TRUE(equal);

    Long firstHash = 0, secondHash = 0;
    EXPECT_EQ(NOERROR, first->GetHashCode(firstHash));
    EXPECT_EQ(NOERROR, second->GetHashCode(secondHash));
    EXPECT_EQ(firstHash, secondHash);

    // A pair that is not the same makes a table that is not the same.
    AutoPtr<IHashMap> other = NewHashMap();
    ASSERT_NE(nullptr, other.Get());
    EXPECT_EQ(NOERROR, other->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, other->Put(BoxInt(2), BoxString(String("TWO"))));
    EXPECT_EQ(NOERROR, first->Equals(other, equal));
    EXPECT_FALSE(equal);

    // A table of fewer pairs, and something that is not a table at all.
    AutoPtr<IHashMap> fewer = NewHashMap();
    ASSERT_NE(nullptr, fewer.Get());
    EXPECT_EQ(NOERROR, fewer->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, first->Equals(fewer, equal));
    EXPECT_FALSE(equal);

    EXPECT_EQ(NOERROR, first->Equals(nullptr, equal));
    EXPECT_FALSE(equal);
    EXPECT_EQ(NOERROR, first->Equals(BoxInt(1), equal));
    EXPECT_FALSE(equal);

    // It is equal to itself, and its hash does not change.
    EXPECT_EQ(NOERROR, first->Equals(first, equal));
    EXPECT_TRUE(equal);
    Long again = 0;
    EXPECT_EQ(NOERROR, first->GetHashCode(again));
    EXPECT_EQ(firstHash, again);
}

/**
 * The clone of a table is a table of its own: it holds the same pairs, and
 * a pair put in one of the two is not a pair of the other.
 */
TEST(HashMapTest, TestTheCloneIsATableOfItsOwn)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    EXPECT_EQ(NOERROR, map->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, map->Put(BoxInt(2), BoxString(String("two"))));

    AutoPtr<IInterface> cloned;
    map->Clone(IID_IHashMap, &cloned);
    IHashMap* clone = IHashMap::Probe(cloned);
    ASSERT_NE(nullptr, clone);
    EXPECT_NE(clone, (IHashMap*)map.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean equal = false;
    EXPECT_EQ(NOERROR, map->Equals(clone, equal));
    EXPECT_TRUE(equal);

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, clone->Get(BoxInt(1), got));
    EXPECT_STREQ("one", UnboxString(got).string());

    // A pair put in the clone is not a pair of the table it was made from,
    // and the other way round.
    EXPECT_EQ(NOERROR, clone->Put(BoxInt(3), BoxString(String("three"))));

    Integer cloneSize = -1;
    EXPECT_EQ(NOERROR, clone->GetSize(cloneSize));
    EXPECT_EQ(3, cloneSize);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean contains = false;
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxInt(3), contains));
    EXPECT_FALSE(contains);

    EXPECT_EQ(NOERROR, map->Put(BoxInt(4), BoxString(String("four"))));
    EXPECT_EQ(NOERROR, clone->ContainsKey(BoxInt(4), contains));
    EXPECT_FALSE(contains);

    // Dropping a pair out of either of the two leaves the other one whole.
    EXPECT_EQ(NOERROR, clone->Remove(BoxInt(1)));
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxInt(1), contains));
    EXPECT_TRUE(contains);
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
 * The keys, the values and the pairs of the table are the table itself and
 * not a copy of it: what is asked of them is asked of the table, and what
 * is done to them is done to the table.
 */
TEST(HashMapTest, TestTheViewsAreTheTableTheyAreViewsOf)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    EXPECT_EQ(NOERROR, map->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, map->Put(BoxInt(2), BoxString(String("two"))));

    AutoPtr<ISet> keys;
    AutoPtr<ICollection> values;
    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    EXPECT_EQ(NOERROR, map->GetValues(values));
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    ASSERT_NE(nullptr, keys.Get());
    ASSERT_NE(nullptr, values.Get());
    ASSERT_NE(nullptr, entries.Get());

    // A key and a value the table has are in the views of it, and ones it
    // has not are not.
    Boolean contains = false;
    EXPECT_EQ(NOERROR, keys->Contains(BoxInt(2), contains));
    EXPECT_TRUE(contains);
    EXPECT_EQ(NOERROR, keys->Contains(BoxInt(3), contains));
    EXPECT_FALSE(contains);

    EXPECT_EQ(NOERROR, values->Contains(BoxString(String("two")), contains));
    EXPECT_TRUE(contains);
    EXPECT_EQ(NOERROR, values->Contains(BoxString(String("three")), contains));
    EXPECT_FALSE(contains);

    // A pair the key does not hold is not a pair of the table.
    AutoPtr<IMapEntry> wrong = NewEntry(BoxInt(1), BoxString(String("ONE")));
    EXPECT_EQ(NOERROR, entries->Contains(wrong, contains));
    EXPECT_FALSE(contains);

    // A key that is not there is not dropped, and it is said so.
    Boolean modified = true;
    EXPECT_EQ(NOERROR, keys->Remove(BoxInt(3), &modified));
    EXPECT_FALSE(modified);

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);

    // The values are emptied through the collection of them, and the
    // table is empty with them.
    EXPECT_EQ(NOERROR, values->Clear());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, keys->IsEmpty(empty));
    EXPECT_TRUE(empty);
    EXPECT_EQ(NOERROR, entries->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // The keys are emptied through the set of them, and the pairs through
    // the set of the pairs, and it is the same table every time.
    EXPECT_EQ(NOERROR, map->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, map->Put(BoxInt(2), BoxString(String("two"))));
    EXPECT_EQ(NOERROR, keys->Clear());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);

    EXPECT_EQ(NOERROR, map->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, entries->Clear());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);

    // The table is filled again, and what is put in it is answered for by
    // the views as well.
    EXPECT_EQ(NOERROR, map->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, keys->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, values->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, entries->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * A pair is dropped out of the set of the pairs only with the value it
 * holds: a pair of the same key and another value is not a pair of the
 * table, and neither is something that is not a pair at all.
 */
TEST(HashMapTest, TestAPairIsDroppedOnlyWithTheValueItHolds)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    EXPECT_EQ(NOERROR, map->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, map->Put(BoxInt(2), BoxString(String("two"))));

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    // The pair the table holds is a pair of the set of the pairs.
    AutoPtr<IMapEntry> held = NewEntry(BoxInt(1), BoxString(String("one")));
    Boolean contains = false;
    EXPECT_EQ(NOERROR, entries->Contains(held, contains));
    EXPECT_TRUE(contains);

    // A pair of another value is not: nothing is dropped for it.
    AutoPtr<IMapEntry> other = NewEntry(BoxInt(1), BoxString(String("ONE")));
    Boolean modified = true;
    EXPECT_EQ(NOERROR, entries->Remove(other, &modified));
    EXPECT_FALSE(modified);

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);

    // The pair of the value the key holds is dropped, and the pair is not
    // in the table any more.
    EXPECT_EQ(NOERROR, entries->Remove(held, &modified));
    EXPECT_TRUE(modified);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, map->Get(BoxInt(1), got));
    EXPECT_EQ(nullptr, got.Get());
    got = nullptr;
    EXPECT_EQ(NOERROR, map->Get(BoxInt(2), got));
    EXPECT_STREQ("two", UnboxString(got).string());

    // What is not a pair at all is not dropped either, and dropping it is
    // not an error.
    EXPECT_EQ(NOERROR, entries->Remove(BoxInt(2), &modified));
    EXPECT_FALSE(modified);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * The walk of the table hands back what the table holds, and it is told of
 * the end of it: it hands back nothing more, and it drops what it has
 * handed back and nothing else. A pair put in while the walk is walked is
 * told of rather than walked over.
 */
TEST(HashMapTest, TestTheWalkHandsBackWhatTheTableHoldsAndNoMore)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    // A table of nothing is walked in no steps at all: there is nothing to
    // hand back, and nothing to drop.
    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());

    AutoPtr<IIterator> emptyWalk;
    EXPECT_EQ(NOERROR, keys->GetIterator(emptyWalk));
    ASSERT_NE(nullptr, emptyWalk.Get());

    Boolean hasNext = true;
    EXPECT_EQ(NOERROR, emptyWalk->HasNext(hasNext));
    EXPECT_FALSE(hasNext);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, emptyWalk->Next(obj));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, emptyWalk->Remove());

    for (Integer i = 1; i <= 3; i++) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, keys->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    // Nothing has been handed back yet, so there is nothing to drop.
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    // Every key of the table is handed back, and each of them once.
    Integer sum = 0;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> key;
        EXPECT_EQ(NOERROR, it->Next(key));
        ASSERT_NE(nullptr, key.Get());
        sum += UnboxInt(key);
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(6, sum);

    // The end of the walk is told of: there is no more to hand back.
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));

    // What was handed back last is dropped, and dropping it a second time
    // is not a thing that can be done.
    EXPECT_EQ(NOERROR, it->Remove());
    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    // A pair put in while the walk is walked is told of by the walk.
    EXPECT_EQ(NOERROR, map->Put(BoxInt(4), BoxInt(40)));

    AutoPtr<IIterator> another;
    EXPECT_EQ(NOERROR, keys->GetIterator(another));
    ASSERT_NE(nullptr, another.Get());
    EXPECT_EQ(NOERROR, another->Next(obj));
    EXPECT_EQ(NOERROR, map->Put(BoxInt(5), BoxInt(50)));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            another->Next(obj));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            another->Remove());
}

/**
 * The value of a pair is set through the pair: the pair the walk of the
 * set of the pairs hands back is the pair the table holds, and the value
 * it is given is the value the key maps to afterwards.
 */
TEST(HashMapTest, TestTheValueOfAPairIsSetThroughThePair)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    EXPECT_EQ(NOERROR, map->Put(BoxInt(1), BoxString(String("one"))));

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, entries->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    IMapEntry* entry = IMapEntry::Probe(obj);
    ASSERT_NE(nullptr, entry);

    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_EQ(1, UnboxInt(key));

    // The value of the pair is the one the key maps to, and setting
    // another one answers the value that was there.
    AutoPtr<IInterface> prevValue;
    EXPECT_EQ(NOERROR, entry->SetValue(BoxString(String("ONE")), &prevValue));
    ASSERT_NE(nullptr, prevValue.Get());
    EXPECT_STREQ("one", UnboxString(prevValue).string());

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, map->Get(BoxInt(1), got));
    EXPECT_STREQ("ONE", UnboxString(got).string());

    // Setting a value is not putting a pair in: the table holds as many
    // pairs as it did, and the walk of it is not told of it.
    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, it->Remove());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);

    // A pair of the same key and the same value is this pair, and it
    // answers the same hash.
    AutoPtr<IMapEntry> same = NewEntry(BoxInt(1), BoxString(String("ONE")));
    Boolean equal = false;
    EXPECT_EQ(NOERROR, same->Equals(obj, equal));
    EXPECT_TRUE(equal);

    Long hash = 0, sameHash = 0;
    EXPECT_EQ(NOERROR, entry->GetHashCode(hash));
    EXPECT_EQ(NOERROR, same->GetHashCode(sameHash));
    EXPECT_EQ(hash, sameHash);
}

/**
 * The table is described in words: the pairs of it are named one after
 * another, and a table of no pairs is named as one of none.
 */
TEST(HashMapTest, TestTheTableIsDescribed)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<IObject> object = IObject::Probe(map);
    ASSERT_NE(nullptr, object.Get());

    String desc;
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("{}", desc.string());

    // One pair is named by the key it is under and the value it holds,
    // and the words are written between the brackets of a table.
    EXPECT_EQ(NOERROR, map->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("{1=one}", desc.string());

    // A pair of a value of nothing is named with a value of nothing, and
    // the pairs are named one after another.
    EXPECT_EQ(NOERROR, map->Put(BoxInt(2), nullptr));
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_TRUE(desc.Equals(String("{1=one, 2=null}")) ||
                desc.Equals(String("{2=null, 1=one}")));
}

/**
 * A table is made of another one, of the pairs the other one holds and of
 * no others: a key of nothing is a pair of its own in the making of it
 * too. A table that is not there is not one that a table is made of.
 */
TEST(HashMapTest, TestTheTableIsMadeOfAnotherTable)
{
    AutoPtr<IHashMap> source = NewHashMap();
    ASSERT_NE(nullptr, source.Get());

    EXPECT_EQ(NOERROR, source->Put(BoxInt(1), BoxString(String("one"))));
    EXPECT_EQ(NOERROR, source->Put(nullptr, BoxString(String("nothing"))));

    AutoPtr<IHashMap> copy;
    EXPECT_EQ(NOERROR, CHashMap::New(IMap::Probe(source), IID_IHashMap,
            (IInterface**)&copy));
    ASSERT_NE(nullptr, copy.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, copy->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, copy->Get(BoxInt(1), got));
    EXPECT_STREQ("one", UnboxString(got).string());
    got = nullptr;
    EXPECT_EQ(NOERROR, copy->Get(nullptr, got));
    EXPECT_STREQ("nothing", UnboxString(got).string());

    Boolean equal = false;
    EXPECT_EQ(NOERROR, copy->Equals(source, equal));
    EXPECT_TRUE(equal);

    // A table that is not there is not one that another table is made of.
    IMap* noTable = nullptr;
    AutoPtr<IHashMap> ofNothing;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CHashMap::New(noTable, IID_IHashMap, (IInterface**)&ofNothing));

    // The pairs of a table are put in the table itself, and nothing is
    // put in and nothing is dropped by it.
    EXPECT_EQ(NOERROR, copy->PutAll(IMap::Probe(copy)));
    EXPECT_EQ(NOERROR, copy->GetSize(size));
    EXPECT_EQ(2, size);

    // The pairs of a table of none are put in, and nothing is put in with
    // them.
    AutoPtr<IHashMap> none = NewHashMap();
    EXPECT_EQ(NOERROR, copy->PutAll(IMap::Probe(none)));
    EXPECT_EQ(NOERROR, copy->GetSize(size));
    EXPECT_EQ(2, size);

    // The pairs of this one are put in the other one: the pairs are the
    // same, and the table it was made of is not changed by it.
    EXPECT_EQ(NOERROR, source->PutAll(IMap::Probe(copy)));
    EXPECT_EQ(NOERROR, source->GetSize(size));
    EXPECT_EQ(2, size);
    EXPECT_EQ(NOERROR, copy->Equals(source, equal));
    EXPECT_TRUE(equal);
}

/**
 * The table is made wider as it fills, and what was put in before the
 * widening is answered for after it: the pairs are walked in whole, and
 * the ones dropped out of the walk are out of the table.
 */
TEST(HashMapTest, TestTheTableIsFilledBeyondItsRoom)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    static const Integer NUMBER = 3000;

    for (Integer i = 0; i < NUMBER; i++) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(i * 2)));
    }

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(NUMBER, size);

    for (Integer i = 0; i < NUMBER; i++) {
        AutoPtr<IInterface> got;
        EXPECT_EQ(NOERROR, map->Get(BoxInt(i), got)) << "key: " << i;
        ASSERT_NE(nullptr, got.Get()) << "key: " << i;
        EXPECT_EQ(i * 2, UnboxInt(got)) << "key: " << i;
    }

    // The keys, the values and the pairs are walked in whole.
    AutoPtr<ISet> keys;
    AutoPtr<ICollection> values;
    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    EXPECT_EQ(NOERROR, map->GetValues(values));
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    EXPECT_EQ(NUMBER, CountOf(keys));
    EXPECT_EQ(NUMBER, CountOf(values));
    EXPECT_EQ(NUMBER, CountOf(entries));

    // Every other pair is dropped out of the walk of the keys, and it is
    // out of the table with it.
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, keys->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Integer dropped = 0;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> key;
        EXPECT_EQ(NOERROR, it->Next(key));
        ASSERT_NE(nullptr, key.Get());
        if ((UnboxInt(key) % 2) == 0) {
            EXPECT_EQ(NOERROR, it->Remove());
            dropped++;
        }
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(NUMBER / 2, dropped);

    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(NUMBER - dropped, size);

    for (Integer i = 0; i < NUMBER; i++) {
        Boolean contains = false;
        EXPECT_EQ(NOERROR, map->ContainsKey(BoxInt(i), contains));
        EXPECT_EQ((i % 2) == 1, contains) << "key: " << i;
    }

    // What is left is dropped out of the table as a whole.
    EXPECT_EQ(NOERROR, map->Clear());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(0, CountOf(keys));
    EXPECT_EQ(0, CountOf(entries));
}

/**
 * The clone of a table is a table of its own: it is made of the pairs the
 * table holds, and it is not the table it was made of. A table of no pairs
 * is cloned into a table of no pairs.
 */
TEST(HashMapTest, TestTheCloneIsMadeByTheTableAndNotSharedWithIt)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(map);
    ASSERT_NE(nullptr, cloneable.Get());

    AutoPtr<IInterface> cloned;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_IHashMap, &cloned));
    IHashMap* emptyClone = IHashMap::Probe(cloned);
    ASSERT_NE(nullptr, emptyClone);

    Integer size = -1;
    EXPECT_EQ(NOERROR, emptyClone->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, emptyClone->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // A key of nothing and a value of nothing are cloned like any other
    // pair: the clone holds them, and it holds them of its own.
    EXPECT_EQ(NOERROR, map->Put(nullptr, nullptr));
    EXPECT_EQ(NOERROR, map->Put(BoxInt(1), BoxString(String("one"))));

    cloned = nullptr;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_IHashMap, &cloned));
    IHashMap* clone = IHashMap::Probe(cloned);
    ASSERT_NE(nullptr, clone);
    EXPECT_NE(clone, (IHashMap*)map.Get());

    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean contains = false;
    EXPECT_EQ(NOERROR, clone->ContainsKey(nullptr, contains));
    EXPECT_TRUE(contains);
    EXPECT_EQ(NOERROR, clone->ContainsValue(nullptr, contains));
    EXPECT_TRUE(contains);

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, clone->Get(BoxInt(1), got));
    EXPECT_STREQ("one", UnboxString(got).string());

    // Two tables of the same pairs answer the same hash.
    Long hash = 0, cloneHash = 0;
    EXPECT_EQ(NOERROR, map->GetHashCode(hash));
    EXPECT_EQ(NOERROR, clone->GetHashCode(cloneHash));
    EXPECT_EQ(hash, cloneHash);

    // A pair dropped out of one of the two is not dropped out of the
    // other, and the same is true of a pair put in one of them.
    EXPECT_EQ(NOERROR, clone->Remove(nullptr));
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, map->ContainsKey(nullptr, contains));
    EXPECT_TRUE(contains);

    EXPECT_EQ(NOERROR, map->Put(BoxInt(2), BoxString(String("two"))));
    EXPECT_EQ(NOERROR, clone->ContainsKey(BoxInt(2), contains));
    EXPECT_FALSE(contains);

    // The table holds the pair of nothing, the one it was made with and
    // the one that was put in after the clone was made.
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(3, size);
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(1, size);
}


//-----------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/HashMapTest.java
//
// Each one says which Android test method it came from.
//-----------------------------------------------------------------------------

/** Android HashMapTest.test_toString */
TEST(HashMapTest, ATableThatHoldsItselfSaysSoInsteadOfGoingOnForever)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    EXPECT_EQ(NOERROR, map->Put(IMap::Probe(map), IMap::Probe(map)));

    String said = Object::ToString(map);
    EXPECT_LE(0, said.IndexOf("(this")) << said.string();

    /**
     * A map holding itself holds itself alive, so the two of them would stay
     * for as long as the process does. Nothing of the sort asked about here,
     * so the map is emptied and lets go of it.
     */
    EXPECT_EQ(NOERROR, map->Clear());
}

/**
 * Android HashMapTest.test_Map_Entry_hashCode: what a table hashes to is the
 * sum of what its pairs hash to, and what a pair hashes to is the hash of its
 * key taken with the hash of its value (HARMONY-403).
 */
TEST(HashMapTest, TheHashOfATableIsTheSumOfTheHashesOfItsPairs)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    for (Integer i = 0; i < 6; i++) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(i * 100)));
    }

    Long added = 0;
    AutoPtr<ISet> pairs;
    EXPECT_EQ(NOERROR, map->GetEntrySet(pairs));
    ASSERT_NE(nullptr, pairs.Get());

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, pairs->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        AutoPtr<IMapEntry> pair = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, pair.Get());
        AutoPtr<IInterface> key;
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, pair->GetKey(key));
        EXPECT_EQ(NOERROR, pair->GetValue(value));
        added += Object::GetHashCode(key) ^ Object::GetHashCode(value);
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }

    Long hash = -1;
    EXPECT_EQ(NOERROR, map->GetHashCode(hash));
    EXPECT_EQ(added, hash)
            << "a table is asked for one number, and its pairs add up to"
            << " another";
}

/** Android HashMapTest.test_removeLjava_lang_Object */
TEST(HashMapTest, WhatIsTakenOutIsHandedBackAndTheKeyIsGone)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    for (Integer i = 0; i < 5; i++) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<IInterface> takenOut;
    EXPECT_EQ(NOERROR, map->Remove(BoxInt(3), &takenOut));
    EXPECT_EQ(30, UnboxInt(takenOut));

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(4, size);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, map->Get(BoxInt(3), value));
    EXPECT_EQ(nullptr, value.Get());

    // A key that is not in it: nothing is handed back, and nothing refused.
    takenOut = BoxInt(-1);
    EXPECT_EQ(NOERROR, map->Remove(BoxInt(99), &takenOut));
    EXPECT_EQ(nullptr, takenOut.Get());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(4, size);
}

/**
 * Android HashMapTest.test_removeLjava_lang_Object and
 * test_getLjava_lang_Object: a key that is nothing and a key that is the
 * number zero are two keys, and they stand next to each other - both of them
 * are asked for by the same hash.
 */
TEST(HashMapTest, AKeyOfNothingAndAKeyOfZeroAreToldApart)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    EXPECT_EQ(NOERROR, map->Put(nullptr, BoxInt(100)));
    EXPECT_EQ(NOERROR, map->Put(BoxInt(0), BoxInt(200)));

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    ASSERT_EQ(2, size);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, map->Get(nullptr, value));
    EXPECT_EQ(100, UnboxInt(value)) << "asked for the key that is nothing";
    value = nullptr;
    EXPECT_EQ(NOERROR, map->Get(BoxInt(0), value));
    EXPECT_EQ(200, UnboxInt(value)) << "asked for the key that is zero";

    // Taking the zero out leaves the nothing standing.
    AutoPtr<IInterface> takenOut;
    EXPECT_EQ(NOERROR, map->Remove(BoxInt(0), &takenOut));
    EXPECT_EQ(200, UnboxInt(takenOut));
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);
    value = nullptr;
    EXPECT_EQ(NOERROR, map->Get(nullptr, value));
    EXPECT_EQ(100, UnboxInt(value));

    takenOut = nullptr;
    EXPECT_EQ(NOERROR, map->Remove(nullptr, &takenOut));
    EXPECT_EQ(100, UnboxInt(takenOut));
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
}

/** Android HashMapTest.test_values */
TEST(HashMapTest, TheCollectionOfTheValuesIsTheTableItComesFrom)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    for (Integer i = 0; i < 10; i++) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(100 + i)));
    }

    AutoPtr<ICollection> values;
    EXPECT_EQ(NOERROR, map->GetValues(values));
    ASSERT_NE(nullptr, values.Get());

    Integer size = -1, count = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(NOERROR, values->GetSize(count));
    EXPECT_EQ(size, count);

    for (Integer i = 0; i < 10; i++) {
        Boolean contains = false;
        EXPECT_EQ(NOERROR, values->Contains(BoxInt(100 + i), contains));
        EXPECT_TRUE(contains) << "value: " << (100 + i);
    }

    // What is taken out of the values is taken out of the table.
    Boolean changed = false;
    EXPECT_EQ(NOERROR, values->Remove(BoxInt(103), &changed));
    EXPECT_TRUE(changed);

    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(9, size);

    Boolean holds = true;
    EXPECT_EQ(NOERROR, map->ContainsValue(BoxInt(103), holds));
    EXPECT_FALSE(holds);
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxInt(3), holds));
    EXPECT_FALSE(holds);
    EXPECT_EQ(NOERROR, map->ContainsKey(BoxInt(4), holds));
    EXPECT_TRUE(holds);
}

/** Android HashMapTest.test_entrySetEquals */
TEST(HashMapTest, TwoTablesOfTheSamePairsHaveTheSameSetOfPairs)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    for (Integer i = 0; i < 5; i++) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<IHashMap> made;
    EXPECT_EQ(NOERROR, CHashMap::New(IMap::Probe(map), IID_IHashMap,
            (IInterface**)&made));
    ASSERT_NE(nullptr, made.Get());

    AutoPtr<ISet> pairs;
    EXPECT_EQ(NOERROR, map->GetEntrySet(pairs));
    AutoPtr<ISet> pairsOfTheOther;
    EXPECT_EQ(NOERROR, made->GetEntrySet(pairsOfTheOther));
    ASSERT_NE(nullptr, pairs.Get());
    ASSERT_NE(nullptr, pairsOfTheOther.Get());

    Boolean alike = false;
    EXPECT_EQ(NOERROR, pairs->Equals(pairsOfTheOther, alike));
    EXPECT_TRUE(alike) << "two tables of the same pairs";

    // One pair more in the other, and the two sets of pairs are not alike.
    EXPECT_EQ(NOERROR, made->Put(BoxInt(99), BoxInt(990)));
    EXPECT_EQ(NOERROR, pairs->Equals(pairsOfTheOther, alike));
    EXPECT_FALSE(alike);
}

/** Android HashMapTest.test_removeFromViews */
TEST(HashMapTest, WhatIsTakenOutOfTheViewsIsTakenOutOfTheTable)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    // Two pairs whose value is nothing at all.
    EXPECT_EQ(NOERROR, map->Put(BoxString("A"), nullptr));
    EXPECT_EQ(NOERROR, map->Put(BoxString("B"), nullptr));

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());

    Boolean contained = false;
    EXPECT_EQ(NOERROR, keys->Remove(BoxString("A"), &contained));
    EXPECT_TRUE(contained);

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    /**
     * The pair taken out of the set of pairs is one whose value is nothing at
     * all: what is asked for is the key and the value together, and nothing
     * is a value that can be asked for.
     */
    AutoPtr<IHashMap> other = NewHashMap();
    ASSERT_NE(nullptr, other.Get());
    EXPECT_EQ(NOERROR, other->Put(BoxString("B"), nullptr));

    AutoPtr<ISet> pairsOfTheOther;
    EXPECT_EQ(NOERROR, other->GetEntrySet(pairsOfTheOther));
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, pairsOfTheOther->GetIterator(it));
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    ASSERT_TRUE(hasNext);
    AutoPtr<IInterface> pair;
    EXPECT_EQ(NOERROR, it->Next(pair));

    AutoPtr<ISet> pairs;
    EXPECT_EQ(NOERROR, map->GetEntrySet(pairs));
    contained = false;
    EXPECT_EQ(NOERROR, pairs->Remove(pair, &contained));
    EXPECT_TRUE(contained) << "the pair whose value is nothing was not taken"
            << " out";

    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Android HashMapTest.test_putAllLjava_util_Map_Resize: what is put in from
 * another table is put in with room made for it - the table grows while it is
 * being filled, and every pair of both of them is still to be found.
 */
TEST(HashMapTest, WhatIsPutInFromAnotherTableIsPutInWithRoomMadeForIt)
{
    const Integer MID = 10000;
    const Integer HI = 30000;

    AutoPtr<IHashMap> map = NewHashMap();
    AutoPtr<IHashMap> other = NewHashMap();
    ASSERT_NE(nullptr, map.Get());
    ASSERT_NE(nullptr, other.Get());

    for (Integer i = 0; i < MID; i++) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(i)));
    }
    for (Integer i = MID; i < HI; i++) {
        EXPECT_EQ(NOERROR, other->Put(BoxInt(i), BoxInt(i)));
    }

    EXPECT_EQ(NOERROR, map->PutAll(IMap::Probe(other)));

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(HI, size);

    AutoPtr<IInterface> value;
    for (Integer i = 0; i < HI; i++) {
        value = nullptr;
        EXPECT_EQ(NOERROR, map->Get(BoxInt(i), value)) << "key: " << i;
        EXPECT_EQ(i, UnboxInt(value)) << "key: " << i;
    }
}

/**
 * Android HashMapTest.test_ConstructorLjava_util_Map: what a table is made of
 * is what the other one holds - and a key that is nothing, or a value that is
 * nothing, is something a table can hold as well as any other.
 */
TEST(HashMapTest, ATableMadeOfAnotherTableHoldsNothingAsWellAsSomething)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());

    EXPECT_EQ(NOERROR, map->Put(nullptr, nullptr));
    EXPECT_EQ(NOERROR, map->Put(BoxInt(0), BoxInt(1)));
    EXPECT_EQ(NOERROR, map->Put(BoxString("k"), nullptr));

    AutoPtr<IHashMap> made;
    EXPECT_EQ(NOERROR, CHashMap::New(IMap::Probe(map), IID_IHashMap,
            (IInterface**)&made));
    ASSERT_NE(nullptr, made.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, made->GetSize(size));
    EXPECT_EQ(3, size);

    Boolean holds = false;
    EXPECT_EQ(NOERROR, made->ContainsKey(nullptr, holds));
    EXPECT_TRUE(holds) << "the key that is nothing";
    EXPECT_EQ(NOERROR, made->ContainsKey(BoxInt(0), holds));
    EXPECT_TRUE(holds);
    EXPECT_EQ(NOERROR, made->ContainsKey(BoxString("k"), holds));
    EXPECT_TRUE(holds) << "the key whose value is nothing";

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, made->Get(BoxInt(0), value));
    EXPECT_EQ(1, UnboxInt(value));
    value = BoxInt(-1);
    EXPECT_EQ(NOERROR, made->Get(nullptr, value));
    EXPECT_EQ(nullptr, value.Get());
    value = BoxInt(-1);
    EXPECT_EQ(NOERROR, made->Get(BoxString("k"), value));
    EXPECT_EQ(nullptr, value.Get());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
