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
#include <como/util/AbstractMap.h>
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
using como::util::AbstractMap;
using como::util::IID_IMap;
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

/* Batch 37: value-for-value against Android's java.util.HashMap.
   Oracle number 15 (the same and15 base as numbers 14, 16 and 17)
   - on top of TreeMap / AbstractMap / AbstractSet /
   AbstractCollection it adds HashMap / HashSet / LinkedHashMap /
   LinkedHashSet, four files with the package renamed; nine
   classes, one javac pass. The probe HM37.java gave 3640 rows.
   Generated by /home/xilong/hd8t/tmp/append_hm.py - do not edit
   by hand. */
#include <cstdlib>
#include <limits>
#include <string.h>
#include "como.util.CArrayList.h"
#include <como/util/AbstractList.h>
#include <comoobj.h>

using como::util::CArrayList;
using como::util::IID_IList;
using como::core::IID_IIterable;
using como::util::IID_ICollection;

namespace {

/** An ECode -> the name java gives it. */
static String NameOf(
    /* [in] */ ECode ec);

/** One op applied to m (Build needs it first, so it is said here). */
static String DoOp(
    /* [in] */ IHashMap* m,
    /* [in] */ const char* op);

/** Walks the entry set once, writing every pair as k=v. */
static String SayWalkEntry(
    /* [in] */ IHashMap* m);

/** Walks keySet / values once. */
static String SayWalkIt(
    /* [in] */ ICollection* c);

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

/** One element out of "1,2,3"; "~" is the one not there. */
static AutoPtr<IInterface> BoxFromToken(
    /* [in] */ const char* tok)
{
    if (strcmp(tok, "~") == 0) {
        return nullptr;
    }
    return CoreUtils::Box((Integer) atoi(tok));
}

/** "1=2,3=4" builds a HashMap; "~" is the one not there
    (hands back nullptr). */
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

/** A boxed integer written out; "~" when it is not there. */
static String SayBoxed(
    /* [in] */ IInterface* o)
{
    if (o == nullptr) {
        return String("~");
    }
    return SayInt(CoreUtils::Unbox(IInteger::Probe(o)));
}

/** Builds a HashMap from a spec. "" all the way; "!Xxx" means
    some op was refused on the way. */
static String Build(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<IHashMap>& out)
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
                ec = CHashMap::New(IID_IHashMap, (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else if (tag.Equals(String("newc"))) {
                Integer c = tail.IndexOf(',');
                if (c < 0) {
                    ec = CHashMap::New((Integer) atoi(tail.string()),
                            IID_IHashMap, (IInterface**)&out);
                } else {
                    String lf = tail.Substring(c + 1);
                    Float f = lf.Equals(String("n")) ?
                            std::numeric_limits<Float>::quiet_NaN() :
                            (Float) atof(lf.string());
                    ec = CHashMap::New((Integer) atoi(tail.Substring(0, c).string()),
                            f, IID_IHashMap, (IInterface**)&out);
                }
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else if (tag.Equals(String("col"))) {
                AutoPtr<IMap> src;
                ec = MapOf(tail.string(), src);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
                ec = CHashMap::New(IMap::Probe(src), IID_IHashMap,
                        (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else {
                String r = DoOp(out, one.string());
                if (r.StartsWith(String("!"))) {
                    return r;
                }
            }
        }
        i = end < len ? end + 1 : len;
    }
    return String("");
}

/** One op applied to m. "" went through, "!Xxx" was refused,
    otherwise what it handed back. */
static String DoOp(
    /* [in] */ IHashMap* m,
    /* [in] */ const char* op)
{
    if (m == nullptr) {
        return String("");
    }
    const char* colon = strchr(op, ':');
    String tag = colon ? String(op, (Integer)(colon - op)) : String(op);
    String tail = colon ? String(colon + 1) : String("");
    if (tag.Equals(String("a"))) {
        // a:1=10,2=20 - a run of puts; the last value may be left out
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
    if (tag.Equals(String("cl")) || tag.Equals(String("clr"))) {
        ECode ec = m->Clear();
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String("");
    }
    return String("");
}

static String SayWalkEntry(
    /* [in] */ IHashMap* m)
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

static String OneAnswer(
    /* [in] */ IHashMap* m,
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
    if (tag.Equals(String("get"))) {
        AutoPtr<IInterface> v;
        ECode ec = m->Get(BoxFromToken(tail.string()), v);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return SayBoxed(v);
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

}  // namespace

static const struct { const char* spec; const char* ask; const char* answer; } HM_ROWS[] = {
    { "new", "str", "{}" },
    { "new", "size", "0" },
    { "new", "empty", "true" },
    { "new", "hash", "0" },
    { "new", "it", "" },
    { "new", "kits", "" },
    { "new", "vis", "" },
    { "new", "es", "[]" },
    { "new", "ks", "[]" },
    { "new", "vs", "[]" },
    { "new", "eqself", "true" },
    { "new", "has:0", "false" },
    { "new", "get:0", "~" },
    { "new", "has:1", "false" },
    { "new", "get:1", "~" },
    { "new", "has:2", "false" },
    { "new", "get:2", "~" },
    { "new", "has:3", "false" },
    { "new", "get:3", "~" },
    { "new", "has:4", "false" },
    { "new", "get:4", "~" },
    { "new", "has:5", "false" },
    { "new", "get:5", "~" },
    { "new", "has:9", "false" },
    { "new", "get:9", "~" },
    { "new", "has:16", "false" },
    { "new", "get:16", "~" },
    { "new", "has:17", "false" },
    { "new", "get:17", "~" },
    { "new", "has:-1", "false" },
    { "new", "get:-1", "~" },
    { "new", "has:-2", "false" },
    { "new", "get:-2", "~" },
    { "new", "has:1000000", "false" },
    { "new", "get:1000000", "~" },
    { "new", "has:21", "false" },
    { "new", "get:21", "~" },
    { "new", "has:37", "false" },
    { "new", "get:37", "~" },
    { "new", "has:64", "false" },
    { "new", "get:64", "~" },
    { "new", "has:128", "false" },
    { "new", "get:128", "~" },
    { "new", "has:30", "false" },
    { "new", "get:30", "~" },
    { "new", "hasv:0", "false" },
    { "new", "hasv:10", "false" },
    { "new", "hasv:20", "false" },
    { "new", "hasv:30", "false" },
    { "new", "hasv:100", "false" },
    { "new", "hasv:101", "false" },
    { "new", "hasv:9", "false" },
    { "new", "hasv:~", "false" },
    { "new", "hasv:5", "false" },
    { "new", "hasv:1000000", "false" },
    { "new", "cal:1,2", "false" },
    { "new", "cal:1,9", "false" },
    { "new", "cal:", "true" },
    { "new", "cal:~", "!NullPointerException" },
    { "new", "cal:1,2,3", "false" },
    { "new", "do:a:1=10", "~" },
    { "new", "do:a:~=~", "~" },
    { "new", "do:a:9=90", "~" },
    { "new", "do:rm:1", "~" },
    { "new", "do:rm:~", "~" },
    { "new", "do:rm:9", "~" },
    { "new", "do:ar:1=10,2=20", "done" },
    { "new", "do:ar:~", "!NullPointerException" },
    { "new", "do:pia:1=20", "~" },
    { "new", "do:pia:5=50", "~" },
    { "new", "do:pia:~=~", "~" },
    { "new", "do:rmal:1", "false" },
    { "new", "do:rmal:~", "!NullPointerException" },
    { "new", "do:ral:1", "false" },
    { "new", "do:ral:~", "!NullPointerException" },
    { "new", "do:cl", "done" },
    { "newc:0", "str", "{}" },
    { "newc:0", "size", "0" },
    { "newc:0", "empty", "true" },
    { "newc:0", "hash", "0" },
    { "newc:0", "it", "" },
    { "newc:0", "kits", "" },
    { "newc:0", "vis", "" },
    { "newc:0", "es", "[]" },
    { "newc:0", "ks", "[]" },
    { "newc:0", "vs", "[]" },
    { "newc:0", "eqself", "true" },
    { "newc:0", "has:0", "false" },
    { "newc:0", "get:0", "~" },
    { "newc:0", "has:1", "false" },
    { "newc:0", "get:1", "~" },
    { "newc:0", "has:2", "false" },
    { "newc:0", "get:2", "~" },
    { "newc:0", "has:3", "false" },
    { "newc:0", "get:3", "~" },
    { "newc:0", "has:4", "false" },
    { "newc:0", "get:4", "~" },
    { "newc:0", "has:5", "false" },
    { "newc:0", "get:5", "~" },
    { "newc:0", "has:9", "false" },
    { "newc:0", "get:9", "~" },
    { "newc:0", "has:16", "false" },
    { "newc:0", "get:16", "~" },
    { "newc:0", "has:17", "false" },
    { "newc:0", "get:17", "~" },
    { "newc:0", "has:-1", "false" },
    { "newc:0", "get:-1", "~" },
    { "newc:0", "has:-2", "false" },
    { "newc:0", "get:-2", "~" },
    { "newc:0", "has:1000000", "false" },
    { "newc:0", "get:1000000", "~" },
    { "newc:0", "has:21", "false" },
    { "newc:0", "get:21", "~" },
    { "newc:0", "has:37", "false" },
    { "newc:0", "get:37", "~" },
    { "newc:0", "has:64", "false" },
    { "newc:0", "get:64", "~" },
    { "newc:0", "has:128", "false" },
    { "newc:0", "get:128", "~" },
    { "newc:0", "has:30", "false" },
    { "newc:0", "get:30", "~" },
    { "newc:0", "hasv:0", "false" },
    { "newc:0", "hasv:10", "false" },
    { "newc:0", "hasv:20", "false" },
    { "newc:0", "hasv:30", "false" },
    { "newc:0", "hasv:100", "false" },
    { "newc:0", "hasv:101", "false" },
    { "newc:0", "hasv:9", "false" },
    { "newc:0", "hasv:~", "false" },
    { "newc:0", "hasv:5", "false" },
    { "newc:0", "hasv:1000000", "false" },
    { "newc:0", "cal:1,2", "false" },
    { "newc:0", "cal:1,9", "false" },
    { "newc:0", "cal:", "true" },
    { "newc:0", "cal:~", "!NullPointerException" },
    { "newc:0", "cal:1,2,3", "false" },
    { "newc:0", "do:a:1=10", "~" },
    { "newc:0", "do:a:~=~", "~" },
    { "newc:0", "do:a:9=90", "~" },
    { "newc:0", "do:rm:1", "~" },
    { "newc:0", "do:rm:~", "~" },
    { "newc:0", "do:rm:9", "~" },
    { "newc:0", "do:ar:1=10,2=20", "done" },
    { "newc:0", "do:ar:~", "!NullPointerException" },
    { "newc:0", "do:pia:1=20", "~" },
    { "newc:0", "do:pia:5=50", "~" },
    { "newc:0", "do:pia:~=~", "~" },
    { "newc:0", "do:rmal:1", "false" },
    { "newc:0", "do:rmal:~", "!NullPointerException" },
    { "newc:0", "do:ral:1", "false" },
    { "newc:0", "do:ral:~", "!NullPointerException" },
    { "newc:0", "do:cl", "done" },
    { "newc:1", "str", "{}" },
    { "newc:1", "size", "0" },
    { "newc:1", "empty", "true" },
    { "newc:1", "hash", "0" },
    { "newc:1", "it", "" },
    { "newc:1", "kits", "" },
    { "newc:1", "vis", "" },
    { "newc:1", "es", "[]" },
    { "newc:1", "ks", "[]" },
    { "newc:1", "vs", "[]" },
    { "newc:1", "eqself", "true" },
    { "newc:1", "has:0", "false" },
    { "newc:1", "get:0", "~" },
    { "newc:1", "has:1", "false" },
    { "newc:1", "get:1", "~" },
    { "newc:1", "has:2", "false" },
    { "newc:1", "get:2", "~" },
    { "newc:1", "has:3", "false" },
    { "newc:1", "get:3", "~" },
    { "newc:1", "has:4", "false" },
    { "newc:1", "get:4", "~" },
    { "newc:1", "has:5", "false" },
    { "newc:1", "get:5", "~" },
    { "newc:1", "has:9", "false" },
    { "newc:1", "get:9", "~" },
    { "newc:1", "has:16", "false" },
    { "newc:1", "get:16", "~" },
    { "newc:1", "has:17", "false" },
    { "newc:1", "get:17", "~" },
    { "newc:1", "has:-1", "false" },
    { "newc:1", "get:-1", "~" },
    { "newc:1", "has:-2", "false" },
    { "newc:1", "get:-2", "~" },
    { "newc:1", "has:1000000", "false" },
    { "newc:1", "get:1000000", "~" },
    { "newc:1", "has:21", "false" },
    { "newc:1", "get:21", "~" },
    { "newc:1", "has:37", "false" },
    { "newc:1", "get:37", "~" },
    { "newc:1", "has:64", "false" },
    { "newc:1", "get:64", "~" },
    { "newc:1", "has:128", "false" },
    { "newc:1", "get:128", "~" },
    { "newc:1", "has:30", "false" },
    { "newc:1", "get:30", "~" },
    { "newc:1", "hasv:0", "false" },
    { "newc:1", "hasv:10", "false" },
    { "newc:1", "hasv:20", "false" },
    { "newc:1", "hasv:30", "false" },
    { "newc:1", "hasv:100", "false" },
    { "newc:1", "hasv:101", "false" },
    { "newc:1", "hasv:9", "false" },
    { "newc:1", "hasv:~", "false" },
    { "newc:1", "hasv:5", "false" },
    { "newc:1", "hasv:1000000", "false" },
    { "newc:1", "cal:1,2", "false" },
    { "newc:1", "cal:1,9", "false" },
    { "newc:1", "cal:", "true" },
    { "newc:1", "cal:~", "!NullPointerException" },
    { "newc:1", "cal:1,2,3", "false" },
    { "newc:1", "do:a:1=10", "~" },
    { "newc:1", "do:a:~=~", "~" },
    { "newc:1", "do:a:9=90", "~" },
    { "newc:1", "do:rm:1", "~" },
    { "newc:1", "do:rm:~", "~" },
    { "newc:1", "do:rm:9", "~" },
    { "newc:1", "do:ar:1=10,2=20", "done" },
    { "newc:1", "do:ar:~", "!NullPointerException" },
    { "newc:1", "do:pia:1=20", "~" },
    { "newc:1", "do:pia:5=50", "~" },
    { "newc:1", "do:pia:~=~", "~" },
    { "newc:1", "do:rmal:1", "false" },
    { "newc:1", "do:rmal:~", "!NullPointerException" },
    { "newc:1", "do:ral:1", "false" },
    { "newc:1", "do:ral:~", "!NullPointerException" },
    { "newc:1", "do:cl", "done" },
    { "newc:16", "str", "{}" },
    { "newc:16", "size", "0" },
    { "newc:16", "empty", "true" },
    { "newc:16", "hash", "0" },
    { "newc:16", "it", "" },
    { "newc:16", "kits", "" },
    { "newc:16", "vis", "" },
    { "newc:16", "es", "[]" },
    { "newc:16", "ks", "[]" },
    { "newc:16", "vs", "[]" },
    { "newc:16", "eqself", "true" },
    { "newc:16", "has:0", "false" },
    { "newc:16", "get:0", "~" },
    { "newc:16", "has:1", "false" },
    { "newc:16", "get:1", "~" },
    { "newc:16", "has:2", "false" },
    { "newc:16", "get:2", "~" },
    { "newc:16", "has:3", "false" },
    { "newc:16", "get:3", "~" },
    { "newc:16", "has:4", "false" },
    { "newc:16", "get:4", "~" },
    { "newc:16", "has:5", "false" },
    { "newc:16", "get:5", "~" },
    { "newc:16", "has:9", "false" },
    { "newc:16", "get:9", "~" },
    { "newc:16", "has:16", "false" },
    { "newc:16", "get:16", "~" },
    { "newc:16", "has:17", "false" },
    { "newc:16", "get:17", "~" },
    { "newc:16", "has:-1", "false" },
    { "newc:16", "get:-1", "~" },
    { "newc:16", "has:-2", "false" },
    { "newc:16", "get:-2", "~" },
    { "newc:16", "has:1000000", "false" },
    { "newc:16", "get:1000000", "~" },
    { "newc:16", "has:21", "false" },
    { "newc:16", "get:21", "~" },
    { "newc:16", "has:37", "false" },
    { "newc:16", "get:37", "~" },
    { "newc:16", "has:64", "false" },
    { "newc:16", "get:64", "~" },
    { "newc:16", "has:128", "false" },
    { "newc:16", "get:128", "~" },
    { "newc:16", "has:30", "false" },
    { "newc:16", "get:30", "~" },
    { "newc:16", "hasv:0", "false" },
    { "newc:16", "hasv:10", "false" },
    { "newc:16", "hasv:20", "false" },
    { "newc:16", "hasv:30", "false" },
    { "newc:16", "hasv:100", "false" },
    { "newc:16", "hasv:101", "false" },
    { "newc:16", "hasv:9", "false" },
    { "newc:16", "hasv:~", "false" },
    { "newc:16", "hasv:5", "false" },
    { "newc:16", "hasv:1000000", "false" },
    { "newc:16", "cal:1,2", "false" },
    { "newc:16", "cal:1,9", "false" },
    { "newc:16", "cal:", "true" },
    { "newc:16", "cal:~", "!NullPointerException" },
    { "newc:16", "cal:1,2,3", "false" },
    { "newc:16", "do:a:1=10", "~" },
    { "newc:16", "do:a:~=~", "~" },
    { "newc:16", "do:a:9=90", "~" },
    { "newc:16", "do:rm:1", "~" },
    { "newc:16", "do:rm:~", "~" },
    { "newc:16", "do:rm:9", "~" },
    { "newc:16", "do:ar:1=10,2=20", "done" },
    { "newc:16", "do:ar:~", "!NullPointerException" },
    { "newc:16", "do:pia:1=20", "~" },
    { "newc:16", "do:pia:5=50", "~" },
    { "newc:16", "do:pia:~=~", "~" },
    { "newc:16", "do:rmal:1", "false" },
    { "newc:16", "do:rmal:~", "!NullPointerException" },
    { "newc:16", "do:ral:1", "false" },
    { "newc:16", "do:ral:~", "!NullPointerException" },
    { "newc:16", "do:cl", "done" },
    { "newc:-1", "str", "!IllegalArgumentException" },
    { "newc:-1", "size", "!IllegalArgumentException" },
    { "newc:-1", "empty", "!IllegalArgumentException" },
    { "newc:-1", "hash", "!IllegalArgumentException" },
    { "newc:-1", "it", "!IllegalArgumentException" },
    { "newc:-1", "kits", "!IllegalArgumentException" },
    { "newc:-1", "vis", "!IllegalArgumentException" },
    { "newc:-1", "es", "!IllegalArgumentException" },
    { "newc:-1", "ks", "!IllegalArgumentException" },
    { "newc:-1", "vs", "!IllegalArgumentException" },
    { "newc:-1", "eqself", "!IllegalArgumentException" },
    { "newc:-1", "has:0", "!IllegalArgumentException" },
    { "newc:-1", "get:0", "!IllegalArgumentException" },
    { "newc:-1", "has:1", "!IllegalArgumentException" },
    { "newc:-1", "get:1", "!IllegalArgumentException" },
    { "newc:-1", "has:2", "!IllegalArgumentException" },
    { "newc:-1", "get:2", "!IllegalArgumentException" },
    { "newc:-1", "has:3", "!IllegalArgumentException" },
    { "newc:-1", "get:3", "!IllegalArgumentException" },
    { "newc:-1", "has:4", "!IllegalArgumentException" },
    { "newc:-1", "get:4", "!IllegalArgumentException" },
    { "newc:-1", "has:5", "!IllegalArgumentException" },
    { "newc:-1", "get:5", "!IllegalArgumentException" },
    { "newc:-1", "has:9", "!IllegalArgumentException" },
    { "newc:-1", "get:9", "!IllegalArgumentException" },
    { "newc:-1", "has:16", "!IllegalArgumentException" },
    { "newc:-1", "get:16", "!IllegalArgumentException" },
    { "newc:-1", "has:17", "!IllegalArgumentException" },
    { "newc:-1", "get:17", "!IllegalArgumentException" },
    { "newc:-1", "has:-1", "!IllegalArgumentException" },
    { "newc:-1", "get:-1", "!IllegalArgumentException" },
    { "newc:-1", "has:-2", "!IllegalArgumentException" },
    { "newc:-1", "get:-2", "!IllegalArgumentException" },
    { "newc:-1", "has:1000000", "!IllegalArgumentException" },
    { "newc:-1", "get:1000000", "!IllegalArgumentException" },
    { "newc:-1", "has:21", "!IllegalArgumentException" },
    { "newc:-1", "get:21", "!IllegalArgumentException" },
    { "newc:-1", "has:37", "!IllegalArgumentException" },
    { "newc:-1", "get:37", "!IllegalArgumentException" },
    { "newc:-1", "has:64", "!IllegalArgumentException" },
    { "newc:-1", "get:64", "!IllegalArgumentException" },
    { "newc:-1", "has:128", "!IllegalArgumentException" },
    { "newc:-1", "get:128", "!IllegalArgumentException" },
    { "newc:-1", "has:30", "!IllegalArgumentException" },
    { "newc:-1", "get:30", "!IllegalArgumentException" },
    { "newc:-1", "hasv:0", "!IllegalArgumentException" },
    { "newc:-1", "hasv:10", "!IllegalArgumentException" },
    { "newc:-1", "hasv:20", "!IllegalArgumentException" },
    { "newc:-1", "hasv:30", "!IllegalArgumentException" },
    { "newc:-1", "hasv:100", "!IllegalArgumentException" },
    { "newc:-1", "hasv:101", "!IllegalArgumentException" },
    { "newc:-1", "hasv:9", "!IllegalArgumentException" },
    { "newc:-1", "hasv:~", "!IllegalArgumentException" },
    { "newc:-1", "hasv:5", "!IllegalArgumentException" },
    { "newc:-1", "hasv:1000000", "!IllegalArgumentException" },
    { "newc:-1", "cal:1,2", "!IllegalArgumentException" },
    { "newc:-1", "cal:1,9", "!IllegalArgumentException" },
    { "newc:-1", "cal:", "!IllegalArgumentException" },
    { "newc:-1", "cal:~", "!IllegalArgumentException" },
    { "newc:-1", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:16,0.75", "str", "{}" },
    { "newc:16,0.75", "size", "0" },
    { "newc:16,0.75", "empty", "true" },
    { "newc:16,0.75", "hash", "0" },
    { "newc:16,0.75", "it", "" },
    { "newc:16,0.75", "kits", "" },
    { "newc:16,0.75", "vis", "" },
    { "newc:16,0.75", "es", "[]" },
    { "newc:16,0.75", "ks", "[]" },
    { "newc:16,0.75", "vs", "[]" },
    { "newc:16,0.75", "eqself", "true" },
    { "newc:16,0.75", "has:0", "false" },
    { "newc:16,0.75", "get:0", "~" },
    { "newc:16,0.75", "has:1", "false" },
    { "newc:16,0.75", "get:1", "~" },
    { "newc:16,0.75", "has:2", "false" },
    { "newc:16,0.75", "get:2", "~" },
    { "newc:16,0.75", "has:3", "false" },
    { "newc:16,0.75", "get:3", "~" },
    { "newc:16,0.75", "has:4", "false" },
    { "newc:16,0.75", "get:4", "~" },
    { "newc:16,0.75", "has:5", "false" },
    { "newc:16,0.75", "get:5", "~" },
    { "newc:16,0.75", "has:9", "false" },
    { "newc:16,0.75", "get:9", "~" },
    { "newc:16,0.75", "has:16", "false" },
    { "newc:16,0.75", "get:16", "~" },
    { "newc:16,0.75", "has:17", "false" },
    { "newc:16,0.75", "get:17", "~" },
    { "newc:16,0.75", "has:-1", "false" },
    { "newc:16,0.75", "get:-1", "~" },
    { "newc:16,0.75", "has:-2", "false" },
    { "newc:16,0.75", "get:-2", "~" },
    { "newc:16,0.75", "has:1000000", "false" },
    { "newc:16,0.75", "get:1000000", "~" },
    { "newc:16,0.75", "has:21", "false" },
    { "newc:16,0.75", "get:21", "~" },
    { "newc:16,0.75", "has:37", "false" },
    { "newc:16,0.75", "get:37", "~" },
    { "newc:16,0.75", "has:64", "false" },
    { "newc:16,0.75", "get:64", "~" },
    { "newc:16,0.75", "has:128", "false" },
    { "newc:16,0.75", "get:128", "~" },
    { "newc:16,0.75", "has:30", "false" },
    { "newc:16,0.75", "get:30", "~" },
    { "newc:16,0.75", "hasv:0", "false" },
    { "newc:16,0.75", "hasv:10", "false" },
    { "newc:16,0.75", "hasv:20", "false" },
    { "newc:16,0.75", "hasv:30", "false" },
    { "newc:16,0.75", "hasv:100", "false" },
    { "newc:16,0.75", "hasv:101", "false" },
    { "newc:16,0.75", "hasv:9", "false" },
    { "newc:16,0.75", "hasv:~", "false" },
    { "newc:16,0.75", "hasv:5", "false" },
    { "newc:16,0.75", "hasv:1000000", "false" },
    { "newc:16,0.75", "cal:1,2", "false" },
    { "newc:16,0.75", "cal:1,9", "false" },
    { "newc:16,0.75", "cal:", "true" },
    { "newc:16,0.75", "cal:~", "!NullPointerException" },
    { "newc:16,0.75", "cal:1,2,3", "false" },
    { "newc:16,0.75", "do:a:1=10", "~" },
    { "newc:16,0.75", "do:a:~=~", "~" },
    { "newc:16,0.75", "do:a:9=90", "~" },
    { "newc:16,0.75", "do:rm:1", "~" },
    { "newc:16,0.75", "do:rm:~", "~" },
    { "newc:16,0.75", "do:rm:9", "~" },
    { "newc:16,0.75", "do:ar:1=10,2=20", "done" },
    { "newc:16,0.75", "do:ar:~", "!NullPointerException" },
    { "newc:16,0.75", "do:pia:1=20", "~" },
    { "newc:16,0.75", "do:pia:5=50", "~" },
    { "newc:16,0.75", "do:pia:~=~", "~" },
    { "newc:16,0.75", "do:rmal:1", "false" },
    { "newc:16,0.75", "do:rmal:~", "!NullPointerException" },
    { "newc:16,0.75", "do:ral:1", "false" },
    { "newc:16,0.75", "do:ral:~", "!NullPointerException" },
    { "newc:16,0.75", "do:cl", "done" },
    { "newc:16,0", "str", "!IllegalArgumentException" },
    { "newc:16,0", "size", "!IllegalArgumentException" },
    { "newc:16,0", "empty", "!IllegalArgumentException" },
    { "newc:16,0", "hash", "!IllegalArgumentException" },
    { "newc:16,0", "it", "!IllegalArgumentException" },
    { "newc:16,0", "kits", "!IllegalArgumentException" },
    { "newc:16,0", "vis", "!IllegalArgumentException" },
    { "newc:16,0", "es", "!IllegalArgumentException" },
    { "newc:16,0", "ks", "!IllegalArgumentException" },
    { "newc:16,0", "vs", "!IllegalArgumentException" },
    { "newc:16,0", "eqself", "!IllegalArgumentException" },
    { "newc:16,0", "has:0", "!IllegalArgumentException" },
    { "newc:16,0", "get:0", "!IllegalArgumentException" },
    { "newc:16,0", "has:1", "!IllegalArgumentException" },
    { "newc:16,0", "get:1", "!IllegalArgumentException" },
    { "newc:16,0", "has:2", "!IllegalArgumentException" },
    { "newc:16,0", "get:2", "!IllegalArgumentException" },
    { "newc:16,0", "has:3", "!IllegalArgumentException" },
    { "newc:16,0", "get:3", "!IllegalArgumentException" },
    { "newc:16,0", "has:4", "!IllegalArgumentException" },
    { "newc:16,0", "get:4", "!IllegalArgumentException" },
    { "newc:16,0", "has:5", "!IllegalArgumentException" },
    { "newc:16,0", "get:5", "!IllegalArgumentException" },
    { "newc:16,0", "has:9", "!IllegalArgumentException" },
    { "newc:16,0", "get:9", "!IllegalArgumentException" },
    { "newc:16,0", "has:16", "!IllegalArgumentException" },
    { "newc:16,0", "get:16", "!IllegalArgumentException" },
    { "newc:16,0", "has:17", "!IllegalArgumentException" },
    { "newc:16,0", "get:17", "!IllegalArgumentException" },
    { "newc:16,0", "has:-1", "!IllegalArgumentException" },
    { "newc:16,0", "get:-1", "!IllegalArgumentException" },
    { "newc:16,0", "has:-2", "!IllegalArgumentException" },
    { "newc:16,0", "get:-2", "!IllegalArgumentException" },
    { "newc:16,0", "has:1000000", "!IllegalArgumentException" },
    { "newc:16,0", "get:1000000", "!IllegalArgumentException" },
    { "newc:16,0", "has:21", "!IllegalArgumentException" },
    { "newc:16,0", "get:21", "!IllegalArgumentException" },
    { "newc:16,0", "has:37", "!IllegalArgumentException" },
    { "newc:16,0", "get:37", "!IllegalArgumentException" },
    { "newc:16,0", "has:64", "!IllegalArgumentException" },
    { "newc:16,0", "get:64", "!IllegalArgumentException" },
    { "newc:16,0", "has:128", "!IllegalArgumentException" },
    { "newc:16,0", "get:128", "!IllegalArgumentException" },
    { "newc:16,0", "has:30", "!IllegalArgumentException" },
    { "newc:16,0", "get:30", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:0", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:10", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:20", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:30", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:100", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:101", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:9", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:~", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:5", "!IllegalArgumentException" },
    { "newc:16,0", "hasv:1000000", "!IllegalArgumentException" },
    { "newc:16,0", "cal:1,2", "!IllegalArgumentException" },
    { "newc:16,0", "cal:1,9", "!IllegalArgumentException" },
    { "newc:16,0", "cal:", "!IllegalArgumentException" },
    { "newc:16,0", "cal:~", "!IllegalArgumentException" },
    { "newc:16,0", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:16,-1", "str", "!IllegalArgumentException" },
    { "newc:16,-1", "size", "!IllegalArgumentException" },
    { "newc:16,-1", "empty", "!IllegalArgumentException" },
    { "newc:16,-1", "hash", "!IllegalArgumentException" },
    { "newc:16,-1", "it", "!IllegalArgumentException" },
    { "newc:16,-1", "kits", "!IllegalArgumentException" },
    { "newc:16,-1", "vis", "!IllegalArgumentException" },
    { "newc:16,-1", "es", "!IllegalArgumentException" },
    { "newc:16,-1", "ks", "!IllegalArgumentException" },
    { "newc:16,-1", "vs", "!IllegalArgumentException" },
    { "newc:16,-1", "eqself", "!IllegalArgumentException" },
    { "newc:16,-1", "has:0", "!IllegalArgumentException" },
    { "newc:16,-1", "get:0", "!IllegalArgumentException" },
    { "newc:16,-1", "has:1", "!IllegalArgumentException" },
    { "newc:16,-1", "get:1", "!IllegalArgumentException" },
    { "newc:16,-1", "has:2", "!IllegalArgumentException" },
    { "newc:16,-1", "get:2", "!IllegalArgumentException" },
    { "newc:16,-1", "has:3", "!IllegalArgumentException" },
    { "newc:16,-1", "get:3", "!IllegalArgumentException" },
    { "newc:16,-1", "has:4", "!IllegalArgumentException" },
    { "newc:16,-1", "get:4", "!IllegalArgumentException" },
    { "newc:16,-1", "has:5", "!IllegalArgumentException" },
    { "newc:16,-1", "get:5", "!IllegalArgumentException" },
    { "newc:16,-1", "has:9", "!IllegalArgumentException" },
    { "newc:16,-1", "get:9", "!IllegalArgumentException" },
    { "newc:16,-1", "has:16", "!IllegalArgumentException" },
    { "newc:16,-1", "get:16", "!IllegalArgumentException" },
    { "newc:16,-1", "has:17", "!IllegalArgumentException" },
    { "newc:16,-1", "get:17", "!IllegalArgumentException" },
    { "newc:16,-1", "has:-1", "!IllegalArgumentException" },
    { "newc:16,-1", "get:-1", "!IllegalArgumentException" },
    { "newc:16,-1", "has:-2", "!IllegalArgumentException" },
    { "newc:16,-1", "get:-2", "!IllegalArgumentException" },
    { "newc:16,-1", "has:1000000", "!IllegalArgumentException" },
    { "newc:16,-1", "get:1000000", "!IllegalArgumentException" },
    { "newc:16,-1", "has:21", "!IllegalArgumentException" },
    { "newc:16,-1", "get:21", "!IllegalArgumentException" },
    { "newc:16,-1", "has:37", "!IllegalArgumentException" },
    { "newc:16,-1", "get:37", "!IllegalArgumentException" },
    { "newc:16,-1", "has:64", "!IllegalArgumentException" },
    { "newc:16,-1", "get:64", "!IllegalArgumentException" },
    { "newc:16,-1", "has:128", "!IllegalArgumentException" },
    { "newc:16,-1", "get:128", "!IllegalArgumentException" },
    { "newc:16,-1", "has:30", "!IllegalArgumentException" },
    { "newc:16,-1", "get:30", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:0", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:10", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:20", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:30", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:100", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:101", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:9", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:~", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:5", "!IllegalArgumentException" },
    { "newc:16,-1", "hasv:1000000", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:1,2", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:1,9", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:~", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:16,n", "str", "!IllegalArgumentException" },
    { "newc:16,n", "size", "!IllegalArgumentException" },
    { "newc:16,n", "empty", "!IllegalArgumentException" },
    { "newc:16,n", "hash", "!IllegalArgumentException" },
    { "newc:16,n", "it", "!IllegalArgumentException" },
    { "newc:16,n", "kits", "!IllegalArgumentException" },
    { "newc:16,n", "vis", "!IllegalArgumentException" },
    { "newc:16,n", "es", "!IllegalArgumentException" },
    { "newc:16,n", "ks", "!IllegalArgumentException" },
    { "newc:16,n", "vs", "!IllegalArgumentException" },
    { "newc:16,n", "eqself", "!IllegalArgumentException" },
    { "newc:16,n", "has:0", "!IllegalArgumentException" },
    { "newc:16,n", "get:0", "!IllegalArgumentException" },
    { "newc:16,n", "has:1", "!IllegalArgumentException" },
    { "newc:16,n", "get:1", "!IllegalArgumentException" },
    { "newc:16,n", "has:2", "!IllegalArgumentException" },
    { "newc:16,n", "get:2", "!IllegalArgumentException" },
    { "newc:16,n", "has:3", "!IllegalArgumentException" },
    { "newc:16,n", "get:3", "!IllegalArgumentException" },
    { "newc:16,n", "has:4", "!IllegalArgumentException" },
    { "newc:16,n", "get:4", "!IllegalArgumentException" },
    { "newc:16,n", "has:5", "!IllegalArgumentException" },
    { "newc:16,n", "get:5", "!IllegalArgumentException" },
    { "newc:16,n", "has:9", "!IllegalArgumentException" },
    { "newc:16,n", "get:9", "!IllegalArgumentException" },
    { "newc:16,n", "has:16", "!IllegalArgumentException" },
    { "newc:16,n", "get:16", "!IllegalArgumentException" },
    { "newc:16,n", "has:17", "!IllegalArgumentException" },
    { "newc:16,n", "get:17", "!IllegalArgumentException" },
    { "newc:16,n", "has:-1", "!IllegalArgumentException" },
    { "newc:16,n", "get:-1", "!IllegalArgumentException" },
    { "newc:16,n", "has:-2", "!IllegalArgumentException" },
    { "newc:16,n", "get:-2", "!IllegalArgumentException" },
    { "newc:16,n", "has:1000000", "!IllegalArgumentException" },
    { "newc:16,n", "get:1000000", "!IllegalArgumentException" },
    { "newc:16,n", "has:21", "!IllegalArgumentException" },
    { "newc:16,n", "get:21", "!IllegalArgumentException" },
    { "newc:16,n", "has:37", "!IllegalArgumentException" },
    { "newc:16,n", "get:37", "!IllegalArgumentException" },
    { "newc:16,n", "has:64", "!IllegalArgumentException" },
    { "newc:16,n", "get:64", "!IllegalArgumentException" },
    { "newc:16,n", "has:128", "!IllegalArgumentException" },
    { "newc:16,n", "get:128", "!IllegalArgumentException" },
    { "newc:16,n", "has:30", "!IllegalArgumentException" },
    { "newc:16,n", "get:30", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:0", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:10", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:20", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:30", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:100", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:101", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:9", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:~", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:5", "!IllegalArgumentException" },
    { "newc:16,n", "hasv:1000000", "!IllegalArgumentException" },
    { "newc:16,n", "cal:1,2", "!IllegalArgumentException" },
    { "newc:16,n", "cal:1,9", "!IllegalArgumentException" },
    { "newc:16,n", "cal:", "!IllegalArgumentException" },
    { "newc:16,n", "cal:~", "!IllegalArgumentException" },
    { "newc:16,n", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:16,2", "str", "{}" },
    { "newc:16,2", "size", "0" },
    { "newc:16,2", "empty", "true" },
    { "newc:16,2", "hash", "0" },
    { "newc:16,2", "it", "" },
    { "newc:16,2", "kits", "" },
    { "newc:16,2", "vis", "" },
    { "newc:16,2", "es", "[]" },
    { "newc:16,2", "ks", "[]" },
    { "newc:16,2", "vs", "[]" },
    { "newc:16,2", "eqself", "true" },
    { "newc:16,2", "has:0", "false" },
    { "newc:16,2", "get:0", "~" },
    { "newc:16,2", "has:1", "false" },
    { "newc:16,2", "get:1", "~" },
    { "newc:16,2", "has:2", "false" },
    { "newc:16,2", "get:2", "~" },
    { "newc:16,2", "has:3", "false" },
    { "newc:16,2", "get:3", "~" },
    { "newc:16,2", "has:4", "false" },
    { "newc:16,2", "get:4", "~" },
    { "newc:16,2", "has:5", "false" },
    { "newc:16,2", "get:5", "~" },
    { "newc:16,2", "has:9", "false" },
    { "newc:16,2", "get:9", "~" },
    { "newc:16,2", "has:16", "false" },
    { "newc:16,2", "get:16", "~" },
    { "newc:16,2", "has:17", "false" },
    { "newc:16,2", "get:17", "~" },
    { "newc:16,2", "has:-1", "false" },
    { "newc:16,2", "get:-1", "~" },
    { "newc:16,2", "has:-2", "false" },
    { "newc:16,2", "get:-2", "~" },
    { "newc:16,2", "has:1000000", "false" },
    { "newc:16,2", "get:1000000", "~" },
    { "newc:16,2", "has:21", "false" },
    { "newc:16,2", "get:21", "~" },
    { "newc:16,2", "has:37", "false" },
    { "newc:16,2", "get:37", "~" },
    { "newc:16,2", "has:64", "false" },
    { "newc:16,2", "get:64", "~" },
    { "newc:16,2", "has:128", "false" },
    { "newc:16,2", "get:128", "~" },
    { "newc:16,2", "has:30", "false" },
    { "newc:16,2", "get:30", "~" },
    { "newc:16,2", "hasv:0", "false" },
    { "newc:16,2", "hasv:10", "false" },
    { "newc:16,2", "hasv:20", "false" },
    { "newc:16,2", "hasv:30", "false" },
    { "newc:16,2", "hasv:100", "false" },
    { "newc:16,2", "hasv:101", "false" },
    { "newc:16,2", "hasv:9", "false" },
    { "newc:16,2", "hasv:~", "false" },
    { "newc:16,2", "hasv:5", "false" },
    { "newc:16,2", "hasv:1000000", "false" },
    { "newc:16,2", "cal:1,2", "false" },
    { "newc:16,2", "cal:1,9", "false" },
    { "newc:16,2", "cal:", "true" },
    { "newc:16,2", "cal:~", "!NullPointerException" },
    { "newc:16,2", "cal:1,2,3", "false" },
    { "newc:16,2", "do:a:1=10", "~" },
    { "newc:16,2", "do:a:~=~", "~" },
    { "newc:16,2", "do:a:9=90", "~" },
    { "newc:16,2", "do:rm:1", "~" },
    { "newc:16,2", "do:rm:~", "~" },
    { "newc:16,2", "do:rm:9", "~" },
    { "newc:16,2", "do:ar:1=10,2=20", "done" },
    { "newc:16,2", "do:ar:~", "!NullPointerException" },
    { "newc:16,2", "do:pia:1=20", "~" },
    { "newc:16,2", "do:pia:5=50", "~" },
    { "newc:16,2", "do:pia:~=~", "~" },
    { "newc:16,2", "do:rmal:1", "false" },
    { "newc:16,2", "do:rmal:~", "!NullPointerException" },
    { "newc:16,2", "do:ral:1", "false" },
    { "newc:16,2", "do:ral:~", "!NullPointerException" },
    { "newc:16,2", "do:cl", "done" },
    { "col:1=10,2=20", "str", "{1=10, 2=20}" },
    { "col:1=10,2=20", "size", "2" },
    { "col:1=10,2=20", "empty", "false" },
    { "col:1=10,2=20", "hash", "33" },
    { "col:1=10,2=20", "it", "1=10,2=20" },
    { "col:1=10,2=20", "kits", "1,2" },
    { "col:1=10,2=20", "vis", "10,20" },
    { "col:1=10,2=20", "es", "[1=10, 2=20]" },
    { "col:1=10,2=20", "ks", "[1, 2]" },
    { "col:1=10,2=20", "vs", "[10, 20]" },
    { "col:1=10,2=20", "eqself", "true" },
    { "col:1=10,2=20", "has:0", "false" },
    { "col:1=10,2=20", "get:0", "~" },
    { "col:1=10,2=20", "has:1", "true" },
    { "col:1=10,2=20", "get:1", "10" },
    { "col:1=10,2=20", "has:2", "true" },
    { "col:1=10,2=20", "get:2", "20" },
    { "col:1=10,2=20", "has:3", "false" },
    { "col:1=10,2=20", "get:3", "~" },
    { "col:1=10,2=20", "has:4", "false" },
    { "col:1=10,2=20", "get:4", "~" },
    { "col:1=10,2=20", "has:5", "false" },
    { "col:1=10,2=20", "get:5", "~" },
    { "col:1=10,2=20", "has:9", "false" },
    { "col:1=10,2=20", "get:9", "~" },
    { "col:1=10,2=20", "has:16", "false" },
    { "col:1=10,2=20", "get:16", "~" },
    { "col:1=10,2=20", "has:17", "false" },
    { "col:1=10,2=20", "get:17", "~" },
    { "col:1=10,2=20", "has:-1", "false" },
    { "col:1=10,2=20", "get:-1", "~" },
    { "col:1=10,2=20", "has:-2", "false" },
    { "col:1=10,2=20", "get:-2", "~" },
    { "col:1=10,2=20", "has:1000000", "false" },
    { "col:1=10,2=20", "get:1000000", "~" },
    { "col:1=10,2=20", "has:21", "false" },
    { "col:1=10,2=20", "get:21", "~" },
    { "col:1=10,2=20", "has:37", "false" },
    { "col:1=10,2=20", "get:37", "~" },
    { "col:1=10,2=20", "has:64", "false" },
    { "col:1=10,2=20", "get:64", "~" },
    { "col:1=10,2=20", "has:128", "false" },
    { "col:1=10,2=20", "get:128", "~" },
    { "col:1=10,2=20", "has:30", "false" },
    { "col:1=10,2=20", "get:30", "~" },
    { "col:1=10,2=20", "hasv:0", "false" },
    { "col:1=10,2=20", "hasv:10", "true" },
    { "col:1=10,2=20", "hasv:20", "true" },
    { "col:1=10,2=20", "hasv:30", "false" },
    { "col:1=10,2=20", "hasv:100", "false" },
    { "col:1=10,2=20", "hasv:101", "false" },
    { "col:1=10,2=20", "hasv:9", "false" },
    { "col:1=10,2=20", "hasv:~", "false" },
    { "col:1=10,2=20", "hasv:5", "false" },
    { "col:1=10,2=20", "hasv:1000000", "false" },
    { "col:1=10,2=20", "cal:1,2", "true" },
    { "col:1=10,2=20", "cal:1,9", "false" },
    { "col:1=10,2=20", "cal:", "true" },
    { "col:1=10,2=20", "cal:~", "!NullPointerException" },
    { "col:1=10,2=20", "cal:1,2,3", "false" },
    { "col:1=10,2=20", "do:a:1=10", "10" },
    { "col:1=10,2=20", "do:a:~=~", "~" },
    { "col:1=10,2=20", "do:a:9=90", "~" },
    { "col:1=10,2=20", "do:rm:1", "10" },
    { "col:1=10,2=20", "do:rm:~", "~" },
    { "col:1=10,2=20", "do:rm:9", "~" },
    { "col:1=10,2=20", "do:ar:1=10,2=20", "done" },
    { "col:1=10,2=20", "do:ar:~", "!NullPointerException" },
    { "col:1=10,2=20", "do:pia:1=20", "10" },
    { "col:1=10,2=20", "do:pia:5=50", "~" },
    { "col:1=10,2=20", "do:pia:~=~", "~" },
    { "col:1=10,2=20", "do:rmal:1", "false" },
    { "col:1=10,2=20", "do:rmal:~", "!NullPointerException" },
    { "col:1=10,2=20", "do:ral:1", "true" },
    { "col:1=10,2=20", "do:ral:~", "!NullPointerException" },
    { "col:1=10,2=20", "do:cl", "done" },
    { "col:1=10,1=20", "str", "{1=20}" },
    { "col:1=10,1=20", "size", "1" },
    { "col:1=10,1=20", "empty", "false" },
    { "col:1=10,1=20", "hash", "21" },
    { "col:1=10,1=20", "it", "1=20" },
    { "col:1=10,1=20", "kits", "1" },
    { "col:1=10,1=20", "vis", "20" },
    { "col:1=10,1=20", "es", "[1=20]" },
    { "col:1=10,1=20", "ks", "[1]" },
    { "col:1=10,1=20", "vs", "[20]" },
    { "col:1=10,1=20", "eqself", "true" },
    { "col:1=10,1=20", "has:0", "false" },
    { "col:1=10,1=20", "get:0", "~" },
    { "col:1=10,1=20", "has:1", "true" },
    { "col:1=10,1=20", "get:1", "20" },
    { "col:1=10,1=20", "has:2", "false" },
    { "col:1=10,1=20", "get:2", "~" },
    { "col:1=10,1=20", "has:3", "false" },
    { "col:1=10,1=20", "get:3", "~" },
    { "col:1=10,1=20", "has:4", "false" },
    { "col:1=10,1=20", "get:4", "~" },
    { "col:1=10,1=20", "has:5", "false" },
    { "col:1=10,1=20", "get:5", "~" },
    { "col:1=10,1=20", "has:9", "false" },
    { "col:1=10,1=20", "get:9", "~" },
    { "col:1=10,1=20", "has:16", "false" },
    { "col:1=10,1=20", "get:16", "~" },
    { "col:1=10,1=20", "has:17", "false" },
    { "col:1=10,1=20", "get:17", "~" },
    { "col:1=10,1=20", "has:-1", "false" },
    { "col:1=10,1=20", "get:-1", "~" },
    { "col:1=10,1=20", "has:-2", "false" },
    { "col:1=10,1=20", "get:-2", "~" },
    { "col:1=10,1=20", "has:1000000", "false" },
    { "col:1=10,1=20", "get:1000000", "~" },
    { "col:1=10,1=20", "has:21", "false" },
    { "col:1=10,1=20", "get:21", "~" },
    { "col:1=10,1=20", "has:37", "false" },
    { "col:1=10,1=20", "get:37", "~" },
    { "col:1=10,1=20", "has:64", "false" },
    { "col:1=10,1=20", "get:64", "~" },
    { "col:1=10,1=20", "has:128", "false" },
    { "col:1=10,1=20", "get:128", "~" },
    { "col:1=10,1=20", "has:30", "false" },
    { "col:1=10,1=20", "get:30", "~" },
    { "col:1=10,1=20", "hasv:0", "false" },
    { "col:1=10,1=20", "hasv:10", "false" },
    { "col:1=10,1=20", "hasv:20", "true" },
    { "col:1=10,1=20", "hasv:30", "false" },
    { "col:1=10,1=20", "hasv:100", "false" },
    { "col:1=10,1=20", "hasv:101", "false" },
    { "col:1=10,1=20", "hasv:9", "false" },
    { "col:1=10,1=20", "hasv:~", "false" },
    { "col:1=10,1=20", "hasv:5", "false" },
    { "col:1=10,1=20", "hasv:1000000", "false" },
    { "col:1=10,1=20", "cal:1,2", "false" },
    { "col:1=10,1=20", "cal:1,9", "false" },
    { "col:1=10,1=20", "cal:", "true" },
    { "col:1=10,1=20", "cal:~", "!NullPointerException" },
    { "col:1=10,1=20", "cal:1,2,3", "false" },
    { "col:1=10,1=20", "do:a:1=10", "20" },
    { "col:1=10,1=20", "do:a:~=~", "~" },
    { "col:1=10,1=20", "do:a:9=90", "~" },
    { "col:1=10,1=20", "do:rm:1", "20" },
    { "col:1=10,1=20", "do:rm:~", "~" },
    { "col:1=10,1=20", "do:rm:9", "~" },
    { "col:1=10,1=20", "do:ar:1=10,2=20", "done" },
    { "col:1=10,1=20", "do:ar:~", "!NullPointerException" },
    { "col:1=10,1=20", "do:pia:1=20", "20" },
    { "col:1=10,1=20", "do:pia:5=50", "~" },
    { "col:1=10,1=20", "do:pia:~=~", "~" },
    { "col:1=10,1=20", "do:rmal:1", "false" },
    { "col:1=10,1=20", "do:rmal:~", "!NullPointerException" },
    { "col:1=10,1=20", "do:ral:1", "true" },
    { "col:1=10,1=20", "do:ral:~", "!NullPointerException" },
    { "col:1=10,1=20", "do:cl", "done" },
    { "col:", "str", "{}" },
    { "col:", "size", "0" },
    { "col:", "empty", "true" },
    { "col:", "hash", "0" },
    { "col:", "it", "" },
    { "col:", "kits", "" },
    { "col:", "vis", "" },
    { "col:", "es", "[]" },
    { "col:", "ks", "[]" },
    { "col:", "vs", "[]" },
    { "col:", "eqself", "true" },
    { "col:", "has:0", "false" },
    { "col:", "get:0", "~" },
    { "col:", "has:1", "false" },
    { "col:", "get:1", "~" },
    { "col:", "has:2", "false" },
    { "col:", "get:2", "~" },
    { "col:", "has:3", "false" },
    { "col:", "get:3", "~" },
    { "col:", "has:4", "false" },
    { "col:", "get:4", "~" },
    { "col:", "has:5", "false" },
    { "col:", "get:5", "~" },
    { "col:", "has:9", "false" },
    { "col:", "get:9", "~" },
    { "col:", "has:16", "false" },
    { "col:", "get:16", "~" },
    { "col:", "has:17", "false" },
    { "col:", "get:17", "~" },
    { "col:", "has:-1", "false" },
    { "col:", "get:-1", "~" },
    { "col:", "has:-2", "false" },
    { "col:", "get:-2", "~" },
    { "col:", "has:1000000", "false" },
    { "col:", "get:1000000", "~" },
    { "col:", "has:21", "false" },
    { "col:", "get:21", "~" },
    { "col:", "has:37", "false" },
    { "col:", "get:37", "~" },
    { "col:", "has:64", "false" },
    { "col:", "get:64", "~" },
    { "col:", "has:128", "false" },
    { "col:", "get:128", "~" },
    { "col:", "has:30", "false" },
    { "col:", "get:30", "~" },
    { "col:", "hasv:0", "false" },
    { "col:", "hasv:10", "false" },
    { "col:", "hasv:20", "false" },
    { "col:", "hasv:30", "false" },
    { "col:", "hasv:100", "false" },
    { "col:", "hasv:101", "false" },
    { "col:", "hasv:9", "false" },
    { "col:", "hasv:~", "false" },
    { "col:", "hasv:5", "false" },
    { "col:", "hasv:1000000", "false" },
    { "col:", "cal:1,2", "false" },
    { "col:", "cal:1,9", "false" },
    { "col:", "cal:", "true" },
    { "col:", "cal:~", "!NullPointerException" },
    { "col:", "cal:1,2,3", "false" },
    { "col:", "do:a:1=10", "~" },
    { "col:", "do:a:~=~", "~" },
    { "col:", "do:a:9=90", "~" },
    { "col:", "do:rm:1", "~" },
    { "col:", "do:rm:~", "~" },
    { "col:", "do:rm:9", "~" },
    { "col:", "do:ar:1=10,2=20", "done" },
    { "col:", "do:ar:~", "!NullPointerException" },
    { "col:", "do:pia:1=20", "~" },
    { "col:", "do:pia:5=50", "~" },
    { "col:", "do:pia:~=~", "~" },
    { "col:", "do:rmal:1", "false" },
    { "col:", "do:rmal:~", "!NullPointerException" },
    { "col:", "do:ral:1", "false" },
    { "col:", "do:ral:~", "!NullPointerException" },
    { "col:", "do:cl", "done" },
    { "col:~", "str", "!NullPointerException" },
    { "col:~", "size", "!NullPointerException" },
    { "col:~", "empty", "!NullPointerException" },
    { "col:~", "hash", "!NullPointerException" },
    { "col:~", "it", "!NullPointerException" },
    { "col:~", "kits", "!NullPointerException" },
    { "col:~", "vis", "!NullPointerException" },
    { "col:~", "es", "!NullPointerException" },
    { "col:~", "ks", "!NullPointerException" },
    { "col:~", "vs", "!NullPointerException" },
    { "col:~", "eqself", "!NullPointerException" },
    { "col:~", "has:0", "!NullPointerException" },
    { "col:~", "get:0", "!NullPointerException" },
    { "col:~", "has:1", "!NullPointerException" },
    { "col:~", "get:1", "!NullPointerException" },
    { "col:~", "has:2", "!NullPointerException" },
    { "col:~", "get:2", "!NullPointerException" },
    { "col:~", "has:3", "!NullPointerException" },
    { "col:~", "get:3", "!NullPointerException" },
    { "col:~", "has:4", "!NullPointerException" },
    { "col:~", "get:4", "!NullPointerException" },
    { "col:~", "has:5", "!NullPointerException" },
    { "col:~", "get:5", "!NullPointerException" },
    { "col:~", "has:9", "!NullPointerException" },
    { "col:~", "get:9", "!NullPointerException" },
    { "col:~", "has:16", "!NullPointerException" },
    { "col:~", "get:16", "!NullPointerException" },
    { "col:~", "has:17", "!NullPointerException" },
    { "col:~", "get:17", "!NullPointerException" },
    { "col:~", "has:-1", "!NullPointerException" },
    { "col:~", "get:-1", "!NullPointerException" },
    { "col:~", "has:-2", "!NullPointerException" },
    { "col:~", "get:-2", "!NullPointerException" },
    { "col:~", "has:1000000", "!NullPointerException" },
    { "col:~", "get:1000000", "!NullPointerException" },
    { "col:~", "has:21", "!NullPointerException" },
    { "col:~", "get:21", "!NullPointerException" },
    { "col:~", "has:37", "!NullPointerException" },
    { "col:~", "get:37", "!NullPointerException" },
    { "col:~", "has:64", "!NullPointerException" },
    { "col:~", "get:64", "!NullPointerException" },
    { "col:~", "has:128", "!NullPointerException" },
    { "col:~", "get:128", "!NullPointerException" },
    { "col:~", "has:30", "!NullPointerException" },
    { "col:~", "get:30", "!NullPointerException" },
    { "col:~", "hasv:0", "!NullPointerException" },
    { "col:~", "hasv:10", "!NullPointerException" },
    { "col:~", "hasv:20", "!NullPointerException" },
    { "col:~", "hasv:30", "!NullPointerException" },
    { "col:~", "hasv:100", "!NullPointerException" },
    { "col:~", "hasv:101", "!NullPointerException" },
    { "col:~", "hasv:9", "!NullPointerException" },
    { "col:~", "hasv:~", "!NullPointerException" },
    { "col:~", "hasv:5", "!NullPointerException" },
    { "col:~", "hasv:1000000", "!NullPointerException" },
    { "col:~", "cal:1,2", "!NullPointerException" },
    { "col:~", "cal:1,9", "!NullPointerException" },
    { "col:~", "cal:", "!NullPointerException" },
    { "col:~", "cal:~", "!NullPointerException" },
    { "col:~", "cal:1,2,3", "!NullPointerException" },
    { "new;a:1=10", "str", "{1=10}" },
    { "new;a:1=10", "size", "1" },
    { "new;a:1=10", "empty", "false" },
    { "new;a:1=10", "hash", "11" },
    { "new;a:1=10", "it", "1=10" },
    { "new;a:1=10", "kits", "1" },
    { "new;a:1=10", "vis", "10" },
    { "new;a:1=10", "es", "[1=10]" },
    { "new;a:1=10", "ks", "[1]" },
    { "new;a:1=10", "vs", "[10]" },
    { "new;a:1=10", "eqself", "true" },
    { "new;a:1=10", "has:0", "false" },
    { "new;a:1=10", "get:0", "~" },
    { "new;a:1=10", "has:1", "true" },
    { "new;a:1=10", "get:1", "10" },
    { "new;a:1=10", "has:2", "false" },
    { "new;a:1=10", "get:2", "~" },
    { "new;a:1=10", "has:3", "false" },
    { "new;a:1=10", "get:3", "~" },
    { "new;a:1=10", "has:4", "false" },
    { "new;a:1=10", "get:4", "~" },
    { "new;a:1=10", "has:5", "false" },
    { "new;a:1=10", "get:5", "~" },
    { "new;a:1=10", "has:9", "false" },
    { "new;a:1=10", "get:9", "~" },
    { "new;a:1=10", "has:16", "false" },
    { "new;a:1=10", "get:16", "~" },
    { "new;a:1=10", "has:17", "false" },
    { "new;a:1=10", "get:17", "~" },
    { "new;a:1=10", "has:-1", "false" },
    { "new;a:1=10", "get:-1", "~" },
    { "new;a:1=10", "has:-2", "false" },
    { "new;a:1=10", "get:-2", "~" },
    { "new;a:1=10", "has:1000000", "false" },
    { "new;a:1=10", "get:1000000", "~" },
    { "new;a:1=10", "has:21", "false" },
    { "new;a:1=10", "get:21", "~" },
    { "new;a:1=10", "has:37", "false" },
    { "new;a:1=10", "get:37", "~" },
    { "new;a:1=10", "has:64", "false" },
    { "new;a:1=10", "get:64", "~" },
    { "new;a:1=10", "has:128", "false" },
    { "new;a:1=10", "get:128", "~" },
    { "new;a:1=10", "has:30", "false" },
    { "new;a:1=10", "get:30", "~" },
    { "new;a:1=10", "hasv:0", "false" },
    { "new;a:1=10", "hasv:10", "true" },
    { "new;a:1=10", "hasv:20", "false" },
    { "new;a:1=10", "hasv:30", "false" },
    { "new;a:1=10", "hasv:100", "false" },
    { "new;a:1=10", "hasv:101", "false" },
    { "new;a:1=10", "hasv:9", "false" },
    { "new;a:1=10", "hasv:~", "false" },
    { "new;a:1=10", "hasv:5", "false" },
    { "new;a:1=10", "hasv:1000000", "false" },
    { "new;a:1=10", "cal:1,2", "false" },
    { "new;a:1=10", "cal:1,9", "false" },
    { "new;a:1=10", "cal:", "true" },
    { "new;a:1=10", "cal:~", "!NullPointerException" },
    { "new;a:1=10", "cal:1,2,3", "false" },
    { "new;a:1=10", "do:a:1=10", "10" },
    { "new;a:1=10", "do:a:~=~", "~" },
    { "new;a:1=10", "do:a:9=90", "~" },
    { "new;a:1=10", "do:rm:1", "10" },
    { "new;a:1=10", "do:rm:~", "~" },
    { "new;a:1=10", "do:rm:9", "~" },
    { "new;a:1=10", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10", "do:pia:1=20", "10" },
    { "new;a:1=10", "do:pia:5=50", "~" },
    { "new;a:1=10", "do:pia:~=~", "~" },
    { "new;a:1=10", "do:rmal:1", "false" },
    { "new;a:1=10", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10", "do:ral:1", "true" },
    { "new;a:1=10", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10", "do:cl", "done" },
    { "new;a:1=10;a:1=20", "str", "{1=20}" },
    { "new;a:1=10;a:1=20", "size", "1" },
    { "new;a:1=10;a:1=20", "empty", "false" },
    { "new;a:1=10;a:1=20", "hash", "21" },
    { "new;a:1=10;a:1=20", "it", "1=20" },
    { "new;a:1=10;a:1=20", "kits", "1" },
    { "new;a:1=10;a:1=20", "vis", "20" },
    { "new;a:1=10;a:1=20", "es", "[1=20]" },
    { "new;a:1=10;a:1=20", "ks", "[1]" },
    { "new;a:1=10;a:1=20", "vs", "[20]" },
    { "new;a:1=10;a:1=20", "eqself", "true" },
    { "new;a:1=10;a:1=20", "has:0", "false" },
    { "new;a:1=10;a:1=20", "get:0", "~" },
    { "new;a:1=10;a:1=20", "has:1", "true" },
    { "new;a:1=10;a:1=20", "get:1", "20" },
    { "new;a:1=10;a:1=20", "has:2", "false" },
    { "new;a:1=10;a:1=20", "get:2", "~" },
    { "new;a:1=10;a:1=20", "has:3", "false" },
    { "new;a:1=10;a:1=20", "get:3", "~" },
    { "new;a:1=10;a:1=20", "has:4", "false" },
    { "new;a:1=10;a:1=20", "get:4", "~" },
    { "new;a:1=10;a:1=20", "has:5", "false" },
    { "new;a:1=10;a:1=20", "get:5", "~" },
    { "new;a:1=10;a:1=20", "has:9", "false" },
    { "new;a:1=10;a:1=20", "get:9", "~" },
    { "new;a:1=10;a:1=20", "has:16", "false" },
    { "new;a:1=10;a:1=20", "get:16", "~" },
    { "new;a:1=10;a:1=20", "has:17", "false" },
    { "new;a:1=10;a:1=20", "get:17", "~" },
    { "new;a:1=10;a:1=20", "has:-1", "false" },
    { "new;a:1=10;a:1=20", "get:-1", "~" },
    { "new;a:1=10;a:1=20", "has:-2", "false" },
    { "new;a:1=10;a:1=20", "get:-2", "~" },
    { "new;a:1=10;a:1=20", "has:1000000", "false" },
    { "new;a:1=10;a:1=20", "get:1000000", "~" },
    { "new;a:1=10;a:1=20", "has:21", "false" },
    { "new;a:1=10;a:1=20", "get:21", "~" },
    { "new;a:1=10;a:1=20", "has:37", "false" },
    { "new;a:1=10;a:1=20", "get:37", "~" },
    { "new;a:1=10;a:1=20", "has:64", "false" },
    { "new;a:1=10;a:1=20", "get:64", "~" },
    { "new;a:1=10;a:1=20", "has:128", "false" },
    { "new;a:1=10;a:1=20", "get:128", "~" },
    { "new;a:1=10;a:1=20", "has:30", "false" },
    { "new;a:1=10;a:1=20", "get:30", "~" },
    { "new;a:1=10;a:1=20", "hasv:0", "false" },
    { "new;a:1=10;a:1=20", "hasv:10", "false" },
    { "new;a:1=10;a:1=20", "hasv:20", "true" },
    { "new;a:1=10;a:1=20", "hasv:30", "false" },
    { "new;a:1=10;a:1=20", "hasv:100", "false" },
    { "new;a:1=10;a:1=20", "hasv:101", "false" },
    { "new;a:1=10;a:1=20", "hasv:9", "false" },
    { "new;a:1=10;a:1=20", "hasv:~", "false" },
    { "new;a:1=10;a:1=20", "hasv:5", "false" },
    { "new;a:1=10;a:1=20", "hasv:1000000", "false" },
    { "new;a:1=10;a:1=20", "cal:1,2", "false" },
    { "new;a:1=10;a:1=20", "cal:1,9", "false" },
    { "new;a:1=10;a:1=20", "cal:", "true" },
    { "new;a:1=10;a:1=20", "cal:~", "!NullPointerException" },
    { "new;a:1=10;a:1=20", "cal:1,2,3", "false" },
    { "new;a:1=10;a:1=20", "do:a:1=10", "20" },
    { "new;a:1=10;a:1=20", "do:a:~=~", "~" },
    { "new;a:1=10;a:1=20", "do:a:9=90", "~" },
    { "new;a:1=10;a:1=20", "do:rm:1", "20" },
    { "new;a:1=10;a:1=20", "do:rm:~", "~" },
    { "new;a:1=10;a:1=20", "do:rm:9", "~" },
    { "new;a:1=10;a:1=20", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10;a:1=20", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10;a:1=20", "do:pia:1=20", "20" },
    { "new;a:1=10;a:1=20", "do:pia:5=50", "~" },
    { "new;a:1=10;a:1=20", "do:pia:~=~", "~" },
    { "new;a:1=10;a:1=20", "do:rmal:1", "false" },
    { "new;a:1=10;a:1=20", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10;a:1=20", "do:ral:1", "true" },
    { "new;a:1=10;a:1=20", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10;a:1=20", "do:cl", "done" },
    { "new;a:1=10,2=20,3=30", "str", "{1=10, 2=20, 3=30}" },
    { "new;a:1=10,2=20,3=30", "size", "3" },
    { "new;a:1=10,2=20,3=30", "empty", "false" },
    { "new;a:1=10,2=20,3=30", "hash", "62" },
    { "new;a:1=10,2=20,3=30", "it", "1=10,2=20,3=30" },
    { "new;a:1=10,2=20,3=30", "kits", "1,2,3" },
    { "new;a:1=10,2=20,3=30", "vis", "10,20,30" },
    { "new;a:1=10,2=20,3=30", "es", "[1=10, 2=20, 3=30]" },
    { "new;a:1=10,2=20,3=30", "ks", "[1, 2, 3]" },
    { "new;a:1=10,2=20,3=30", "vs", "[10, 20, 30]" },
    { "new;a:1=10,2=20,3=30", "eqself", "true" },
    { "new;a:1=10,2=20,3=30", "has:0", "false" },
    { "new;a:1=10,2=20,3=30", "get:0", "~" },
    { "new;a:1=10,2=20,3=30", "has:1", "true" },
    { "new;a:1=10,2=20,3=30", "get:1", "10" },
    { "new;a:1=10,2=20,3=30", "has:2", "true" },
    { "new;a:1=10,2=20,3=30", "get:2", "20" },
    { "new;a:1=10,2=20,3=30", "has:3", "true" },
    { "new;a:1=10,2=20,3=30", "get:3", "30" },
    { "new;a:1=10,2=20,3=30", "has:4", "false" },
    { "new;a:1=10,2=20,3=30", "get:4", "~" },
    { "new;a:1=10,2=20,3=30", "has:5", "false" },
    { "new;a:1=10,2=20,3=30", "get:5", "~" },
    { "new;a:1=10,2=20,3=30", "has:9", "false" },
    { "new;a:1=10,2=20,3=30", "get:9", "~" },
    { "new;a:1=10,2=20,3=30", "has:16", "false" },
    { "new;a:1=10,2=20,3=30", "get:16", "~" },
    { "new;a:1=10,2=20,3=30", "has:17", "false" },
    { "new;a:1=10,2=20,3=30", "get:17", "~" },
    { "new;a:1=10,2=20,3=30", "has:-1", "false" },
    { "new;a:1=10,2=20,3=30", "get:-1", "~" },
    { "new;a:1=10,2=20,3=30", "has:-2", "false" },
    { "new;a:1=10,2=20,3=30", "get:-2", "~" },
    { "new;a:1=10,2=20,3=30", "has:1000000", "false" },
    { "new;a:1=10,2=20,3=30", "get:1000000", "~" },
    { "new;a:1=10,2=20,3=30", "has:21", "false" },
    { "new;a:1=10,2=20,3=30", "get:21", "~" },
    { "new;a:1=10,2=20,3=30", "has:37", "false" },
    { "new;a:1=10,2=20,3=30", "get:37", "~" },
    { "new;a:1=10,2=20,3=30", "has:64", "false" },
    { "new;a:1=10,2=20,3=30", "get:64", "~" },
    { "new;a:1=10,2=20,3=30", "has:128", "false" },
    { "new;a:1=10,2=20,3=30", "get:128", "~" },
    { "new;a:1=10,2=20,3=30", "has:30", "false" },
    { "new;a:1=10,2=20,3=30", "get:30", "~" },
    { "new;a:1=10,2=20,3=30", "hasv:0", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:10", "true" },
    { "new;a:1=10,2=20,3=30", "hasv:20", "true" },
    { "new;a:1=10,2=20,3=30", "hasv:30", "true" },
    { "new;a:1=10,2=20,3=30", "hasv:100", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:101", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:9", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:~", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:5", "false" },
    { "new;a:1=10,2=20,3=30", "hasv:1000000", "false" },
    { "new;a:1=10,2=20,3=30", "cal:1,2", "true" },
    { "new;a:1=10,2=20,3=30", "cal:1,9", "false" },
    { "new;a:1=10,2=20,3=30", "cal:", "true" },
    { "new;a:1=10,2=20,3=30", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30", "cal:1,2,3", "true" },
    { "new;a:1=10,2=20,3=30", "do:a:1=10", "10" },
    { "new;a:1=10,2=20,3=30", "do:a:~=~", "~" },
    { "new;a:1=10,2=20,3=30", "do:a:9=90", "~" },
    { "new;a:1=10,2=20,3=30", "do:rm:1", "10" },
    { "new;a:1=10,2=20,3=30", "do:rm:~", "~" },
    { "new;a:1=10,2=20,3=30", "do:rm:9", "~" },
    { "new;a:1=10,2=20,3=30", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20,3=30", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20,3=30", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20,3=30", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20,3=30", "do:rmal:1", "false" },
    { "new;a:1=10,2=20,3=30", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30", "do:ral:1", "true" },
    { "new;a:1=10,2=20,3=30", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20,3=30", "do:cl", "done" },
    { "new;a:3=30,1=10,2=20", "str", "{1=10, 2=20, 3=30}" },
    { "new;a:3=30,1=10,2=20", "size", "3" },
    { "new;a:3=30,1=10,2=20", "empty", "false" },
    { "new;a:3=30,1=10,2=20", "hash", "62" },
    { "new;a:3=30,1=10,2=20", "it", "1=10,2=20,3=30" },
    { "new;a:3=30,1=10,2=20", "kits", "1,2,3" },
    { "new;a:3=30,1=10,2=20", "vis", "10,20,30" },
    { "new;a:3=30,1=10,2=20", "es", "[1=10, 2=20, 3=30]" },
    { "new;a:3=30,1=10,2=20", "ks", "[1, 2, 3]" },
    { "new;a:3=30,1=10,2=20", "vs", "[10, 20, 30]" },
    { "new;a:3=30,1=10,2=20", "eqself", "true" },
    { "new;a:3=30,1=10,2=20", "has:0", "false" },
    { "new;a:3=30,1=10,2=20", "get:0", "~" },
    { "new;a:3=30,1=10,2=20", "has:1", "true" },
    { "new;a:3=30,1=10,2=20", "get:1", "10" },
    { "new;a:3=30,1=10,2=20", "has:2", "true" },
    { "new;a:3=30,1=10,2=20", "get:2", "20" },
    { "new;a:3=30,1=10,2=20", "has:3", "true" },
    { "new;a:3=30,1=10,2=20", "get:3", "30" },
    { "new;a:3=30,1=10,2=20", "has:4", "false" },
    { "new;a:3=30,1=10,2=20", "get:4", "~" },
    { "new;a:3=30,1=10,2=20", "has:5", "false" },
    { "new;a:3=30,1=10,2=20", "get:5", "~" },
    { "new;a:3=30,1=10,2=20", "has:9", "false" },
    { "new;a:3=30,1=10,2=20", "get:9", "~" },
    { "new;a:3=30,1=10,2=20", "has:16", "false" },
    { "new;a:3=30,1=10,2=20", "get:16", "~" },
    { "new;a:3=30,1=10,2=20", "has:17", "false" },
    { "new;a:3=30,1=10,2=20", "get:17", "~" },
    { "new;a:3=30,1=10,2=20", "has:-1", "false" },
    { "new;a:3=30,1=10,2=20", "get:-1", "~" },
    { "new;a:3=30,1=10,2=20", "has:-2", "false" },
    { "new;a:3=30,1=10,2=20", "get:-2", "~" },
    { "new;a:3=30,1=10,2=20", "has:1000000", "false" },
    { "new;a:3=30,1=10,2=20", "get:1000000", "~" },
    { "new;a:3=30,1=10,2=20", "has:21", "false" },
    { "new;a:3=30,1=10,2=20", "get:21", "~" },
    { "new;a:3=30,1=10,2=20", "has:37", "false" },
    { "new;a:3=30,1=10,2=20", "get:37", "~" },
    { "new;a:3=30,1=10,2=20", "has:64", "false" },
    { "new;a:3=30,1=10,2=20", "get:64", "~" },
    { "new;a:3=30,1=10,2=20", "has:128", "false" },
    { "new;a:3=30,1=10,2=20", "get:128", "~" },
    { "new;a:3=30,1=10,2=20", "has:30", "false" },
    { "new;a:3=30,1=10,2=20", "get:30", "~" },
    { "new;a:3=30,1=10,2=20", "hasv:0", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:10", "true" },
    { "new;a:3=30,1=10,2=20", "hasv:20", "true" },
    { "new;a:3=30,1=10,2=20", "hasv:30", "true" },
    { "new;a:3=30,1=10,2=20", "hasv:100", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:101", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:9", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:~", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:5", "false" },
    { "new;a:3=30,1=10,2=20", "hasv:1000000", "false" },
    { "new;a:3=30,1=10,2=20", "cal:1,2", "true" },
    { "new;a:3=30,1=10,2=20", "cal:1,9", "false" },
    { "new;a:3=30,1=10,2=20", "cal:", "true" },
    { "new;a:3=30,1=10,2=20", "cal:~", "!NullPointerException" },
    { "new;a:3=30,1=10,2=20", "cal:1,2,3", "true" },
    { "new;a:3=30,1=10,2=20", "do:a:1=10", "10" },
    { "new;a:3=30,1=10,2=20", "do:a:~=~", "~" },
    { "new;a:3=30,1=10,2=20", "do:a:9=90", "~" },
    { "new;a:3=30,1=10,2=20", "do:rm:1", "10" },
    { "new;a:3=30,1=10,2=20", "do:rm:~", "~" },
    { "new;a:3=30,1=10,2=20", "do:rm:9", "~" },
    { "new;a:3=30,1=10,2=20", "do:ar:1=10,2=20", "done" },
    { "new;a:3=30,1=10,2=20", "do:ar:~", "!NullPointerException" },
    { "new;a:3=30,1=10,2=20", "do:pia:1=20", "10" },
    { "new;a:3=30,1=10,2=20", "do:pia:5=50", "~" },
    { "new;a:3=30,1=10,2=20", "do:pia:~=~", "~" },
    { "new;a:3=30,1=10,2=20", "do:rmal:1", "false" },
    { "new;a:3=30,1=10,2=20", "do:rmal:~", "!NullPointerException" },
    { "new;a:3=30,1=10,2=20", "do:ral:1", "true" },
    { "new;a:3=30,1=10,2=20", "do:ral:~", "!NullPointerException" },
    { "new;a:3=30,1=10,2=20", "do:cl", "done" },
    { "new;a:~=~", "str", "{null=null}" },
    { "new;a:~=~", "size", "1" },
    { "new;a:~=~", "empty", "false" },
    { "new;a:~=~", "hash", "0" },
    { "new;a:~=~", "it", "~=~" },
    { "new;a:~=~", "kits", "~" },
    { "new;a:~=~", "vis", "~" },
    { "new;a:~=~", "es", "[null=null]" },
    { "new;a:~=~", "ks", "[null]" },
    { "new;a:~=~", "vs", "[null]" },
    { "new;a:~=~", "eqself", "true" },
    { "new;a:~=~", "has:0", "false" },
    { "new;a:~=~", "get:0", "~" },
    { "new;a:~=~", "has:1", "false" },
    { "new;a:~=~", "get:1", "~" },
    { "new;a:~=~", "has:2", "false" },
    { "new;a:~=~", "get:2", "~" },
    { "new;a:~=~", "has:3", "false" },
    { "new;a:~=~", "get:3", "~" },
    { "new;a:~=~", "has:4", "false" },
    { "new;a:~=~", "get:4", "~" },
    { "new;a:~=~", "has:5", "false" },
    { "new;a:~=~", "get:5", "~" },
    { "new;a:~=~", "has:9", "false" },
    { "new;a:~=~", "get:9", "~" },
    { "new;a:~=~", "has:16", "false" },
    { "new;a:~=~", "get:16", "~" },
    { "new;a:~=~", "has:17", "false" },
    { "new;a:~=~", "get:17", "~" },
    { "new;a:~=~", "has:-1", "false" },
    { "new;a:~=~", "get:-1", "~" },
    { "new;a:~=~", "has:-2", "false" },
    { "new;a:~=~", "get:-2", "~" },
    { "new;a:~=~", "has:1000000", "false" },
    { "new;a:~=~", "get:1000000", "~" },
    { "new;a:~=~", "has:21", "false" },
    { "new;a:~=~", "get:21", "~" },
    { "new;a:~=~", "has:37", "false" },
    { "new;a:~=~", "get:37", "~" },
    { "new;a:~=~", "has:64", "false" },
    { "new;a:~=~", "get:64", "~" },
    { "new;a:~=~", "has:128", "false" },
    { "new;a:~=~", "get:128", "~" },
    { "new;a:~=~", "has:30", "false" },
    { "new;a:~=~", "get:30", "~" },
    { "new;a:~=~", "hasv:0", "false" },
    { "new;a:~=~", "hasv:10", "false" },
    { "new;a:~=~", "hasv:20", "false" },
    { "new;a:~=~", "hasv:30", "false" },
    { "new;a:~=~", "hasv:100", "false" },
    { "new;a:~=~", "hasv:101", "false" },
    { "new;a:~=~", "hasv:9", "false" },
    { "new;a:~=~", "hasv:~", "true" },
    { "new;a:~=~", "hasv:5", "false" },
    { "new;a:~=~", "hasv:1000000", "false" },
    { "new;a:~=~", "cal:1,2", "false" },
    { "new;a:~=~", "cal:1,9", "false" },
    { "new;a:~=~", "cal:", "true" },
    { "new;a:~=~", "cal:~", "!NullPointerException" },
    { "new;a:~=~", "cal:1,2,3", "false" },
    { "new;a:~=~", "do:a:1=10", "~" },
    { "new;a:~=~", "do:a:~=~", "~" },
    { "new;a:~=~", "do:a:9=90", "~" },
    { "new;a:~=~", "do:rm:1", "~" },
    { "new;a:~=~", "do:rm:~", "~" },
    { "new;a:~=~", "do:rm:9", "~" },
    { "new;a:~=~", "do:ar:1=10,2=20", "done" },
    { "new;a:~=~", "do:ar:~", "!NullPointerException" },
    { "new;a:~=~", "do:pia:1=20", "~" },
    { "new;a:~=~", "do:pia:5=50", "~" },
    { "new;a:~=~", "do:pia:~=~", "~" },
    { "new;a:~=~", "do:rmal:1", "false" },
    { "new;a:~=~", "do:rmal:~", "!NullPointerException" },
    { "new;a:~=~", "do:ral:1", "true" },
    { "new;a:~=~", "do:ral:~", "!NullPointerException" },
    { "new;a:~=~", "do:cl", "done" },
    { "new;a:1=~", "str", "{1=null}" },
    { "new;a:1=~", "size", "1" },
    { "new;a:1=~", "empty", "false" },
    { "new;a:1=~", "hash", "1" },
    { "new;a:1=~", "it", "1=~" },
    { "new;a:1=~", "kits", "1" },
    { "new;a:1=~", "vis", "~" },
    { "new;a:1=~", "es", "[1=null]" },
    { "new;a:1=~", "ks", "[1]" },
    { "new;a:1=~", "vs", "[null]" },
    { "new;a:1=~", "eqself", "true" },
    { "new;a:1=~", "has:0", "false" },
    { "new;a:1=~", "get:0", "~" },
    { "new;a:1=~", "has:1", "true" },
    { "new;a:1=~", "get:1", "~" },
    { "new;a:1=~", "has:2", "false" },
    { "new;a:1=~", "get:2", "~" },
    { "new;a:1=~", "has:3", "false" },
    { "new;a:1=~", "get:3", "~" },
    { "new;a:1=~", "has:4", "false" },
    { "new;a:1=~", "get:4", "~" },
    { "new;a:1=~", "has:5", "false" },
    { "new;a:1=~", "get:5", "~" },
    { "new;a:1=~", "has:9", "false" },
    { "new;a:1=~", "get:9", "~" },
    { "new;a:1=~", "has:16", "false" },
    { "new;a:1=~", "get:16", "~" },
    { "new;a:1=~", "has:17", "false" },
    { "new;a:1=~", "get:17", "~" },
    { "new;a:1=~", "has:-1", "false" },
    { "new;a:1=~", "get:-1", "~" },
    { "new;a:1=~", "has:-2", "false" },
    { "new;a:1=~", "get:-2", "~" },
    { "new;a:1=~", "has:1000000", "false" },
    { "new;a:1=~", "get:1000000", "~" },
    { "new;a:1=~", "has:21", "false" },
    { "new;a:1=~", "get:21", "~" },
    { "new;a:1=~", "has:37", "false" },
    { "new;a:1=~", "get:37", "~" },
    { "new;a:1=~", "has:64", "false" },
    { "new;a:1=~", "get:64", "~" },
    { "new;a:1=~", "has:128", "false" },
    { "new;a:1=~", "get:128", "~" },
    { "new;a:1=~", "has:30", "false" },
    { "new;a:1=~", "get:30", "~" },
    { "new;a:1=~", "hasv:0", "false" },
    { "new;a:1=~", "hasv:10", "false" },
    { "new;a:1=~", "hasv:20", "false" },
    { "new;a:1=~", "hasv:30", "false" },
    { "new;a:1=~", "hasv:100", "false" },
    { "new;a:1=~", "hasv:101", "false" },
    { "new;a:1=~", "hasv:9", "false" },
    { "new;a:1=~", "hasv:~", "true" },
    { "new;a:1=~", "hasv:5", "false" },
    { "new;a:1=~", "hasv:1000000", "false" },
    { "new;a:1=~", "cal:1,2", "false" },
    { "new;a:1=~", "cal:1,9", "false" },
    { "new;a:1=~", "cal:", "true" },
    { "new;a:1=~", "cal:~", "!NullPointerException" },
    { "new;a:1=~", "cal:1,2,3", "false" },
    { "new;a:1=~", "do:a:1=10", "~" },
    { "new;a:1=~", "do:a:~=~", "~" },
    { "new;a:1=~", "do:a:9=90", "~" },
    { "new;a:1=~", "do:rm:1", "~" },
    { "new;a:1=~", "do:rm:~", "~" },
    { "new;a:1=~", "do:rm:9", "~" },
    { "new;a:1=~", "do:ar:1=10,2=20", "done" },
    { "new;a:1=~", "do:ar:~", "!NullPointerException" },
    { "new;a:1=~", "do:pia:1=20", "~" },
    { "new;a:1=~", "do:pia:5=50", "~" },
    { "new;a:1=~", "do:pia:~=~", "~" },
    { "new;a:1=~", "do:rmal:1", "false" },
    { "new;a:1=~", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=~", "do:ral:1", "true" },
    { "new;a:1=~", "do:ral:~", "!NullPointerException" },
    { "new;a:1=~", "do:cl", "done" },
    { "new;a:1=10;rm:1", "str", "{}" },
    { "new;a:1=10;rm:1", "size", "0" },
    { "new;a:1=10;rm:1", "empty", "true" },
    { "new;a:1=10;rm:1", "hash", "0" },
    { "new;a:1=10;rm:1", "it", "" },
    { "new;a:1=10;rm:1", "kits", "" },
    { "new;a:1=10;rm:1", "vis", "" },
    { "new;a:1=10;rm:1", "es", "[]" },
    { "new;a:1=10;rm:1", "ks", "[]" },
    { "new;a:1=10;rm:1", "vs", "[]" },
    { "new;a:1=10;rm:1", "eqself", "true" },
    { "new;a:1=10;rm:1", "has:0", "false" },
    { "new;a:1=10;rm:1", "get:0", "~" },
    { "new;a:1=10;rm:1", "has:1", "false" },
    { "new;a:1=10;rm:1", "get:1", "~" },
    { "new;a:1=10;rm:1", "has:2", "false" },
    { "new;a:1=10;rm:1", "get:2", "~" },
    { "new;a:1=10;rm:1", "has:3", "false" },
    { "new;a:1=10;rm:1", "get:3", "~" },
    { "new;a:1=10;rm:1", "has:4", "false" },
    { "new;a:1=10;rm:1", "get:4", "~" },
    { "new;a:1=10;rm:1", "has:5", "false" },
    { "new;a:1=10;rm:1", "get:5", "~" },
    { "new;a:1=10;rm:1", "has:9", "false" },
    { "new;a:1=10;rm:1", "get:9", "~" },
    { "new;a:1=10;rm:1", "has:16", "false" },
    { "new;a:1=10;rm:1", "get:16", "~" },
    { "new;a:1=10;rm:1", "has:17", "false" },
    { "new;a:1=10;rm:1", "get:17", "~" },
    { "new;a:1=10;rm:1", "has:-1", "false" },
    { "new;a:1=10;rm:1", "get:-1", "~" },
    { "new;a:1=10;rm:1", "has:-2", "false" },
    { "new;a:1=10;rm:1", "get:-2", "~" },
    { "new;a:1=10;rm:1", "has:1000000", "false" },
    { "new;a:1=10;rm:1", "get:1000000", "~" },
    { "new;a:1=10;rm:1", "has:21", "false" },
    { "new;a:1=10;rm:1", "get:21", "~" },
    { "new;a:1=10;rm:1", "has:37", "false" },
    { "new;a:1=10;rm:1", "get:37", "~" },
    { "new;a:1=10;rm:1", "has:64", "false" },
    { "new;a:1=10;rm:1", "get:64", "~" },
    { "new;a:1=10;rm:1", "has:128", "false" },
    { "new;a:1=10;rm:1", "get:128", "~" },
    { "new;a:1=10;rm:1", "has:30", "false" },
    { "new;a:1=10;rm:1", "get:30", "~" },
    { "new;a:1=10;rm:1", "hasv:0", "false" },
    { "new;a:1=10;rm:1", "hasv:10", "false" },
    { "new;a:1=10;rm:1", "hasv:20", "false" },
    { "new;a:1=10;rm:1", "hasv:30", "false" },
    { "new;a:1=10;rm:1", "hasv:100", "false" },
    { "new;a:1=10;rm:1", "hasv:101", "false" },
    { "new;a:1=10;rm:1", "hasv:9", "false" },
    { "new;a:1=10;rm:1", "hasv:~", "false" },
    { "new;a:1=10;rm:1", "hasv:5", "false" },
    { "new;a:1=10;rm:1", "hasv:1000000", "false" },
    { "new;a:1=10;rm:1", "cal:1,2", "false" },
    { "new;a:1=10;rm:1", "cal:1,9", "false" },
    { "new;a:1=10;rm:1", "cal:", "true" },
    { "new;a:1=10;rm:1", "cal:~", "!NullPointerException" },
    { "new;a:1=10;rm:1", "cal:1,2,3", "false" },
    { "new;a:1=10;rm:1", "do:a:1=10", "~" },
    { "new;a:1=10;rm:1", "do:a:~=~", "~" },
    { "new;a:1=10;rm:1", "do:a:9=90", "~" },
    { "new;a:1=10;rm:1", "do:rm:1", "~" },
    { "new;a:1=10;rm:1", "do:rm:~", "~" },
    { "new;a:1=10;rm:1", "do:rm:9", "~" },
    { "new;a:1=10;rm:1", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10;rm:1", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10;rm:1", "do:pia:1=20", "~" },
    { "new;a:1=10;rm:1", "do:pia:5=50", "~" },
    { "new;a:1=10;rm:1", "do:pia:~=~", "~" },
    { "new;a:1=10;rm:1", "do:rmal:1", "false" },
    { "new;a:1=10;rm:1", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10;rm:1", "do:ral:1", "false" },
    { "new;a:1=10;rm:1", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10;rm:1", "do:cl", "done" },
    { "new;a:1=10,2=20;rm:1", "str", "{2=20}" },
    { "new;a:1=10,2=20;rm:1", "size", "1" },
    { "new;a:1=10,2=20;rm:1", "empty", "false" },
    { "new;a:1=10,2=20;rm:1", "hash", "22" },
    { "new;a:1=10,2=20;rm:1", "it", "2=20" },
    { "new;a:1=10,2=20;rm:1", "kits", "2" },
    { "new;a:1=10,2=20;rm:1", "vis", "20" },
    { "new;a:1=10,2=20;rm:1", "es", "[2=20]" },
    { "new;a:1=10,2=20;rm:1", "ks", "[2]" },
    { "new;a:1=10,2=20;rm:1", "vs", "[20]" },
    { "new;a:1=10,2=20;rm:1", "eqself", "true" },
    { "new;a:1=10,2=20;rm:1", "has:0", "false" },
    { "new;a:1=10,2=20;rm:1", "get:0", "~" },
    { "new;a:1=10,2=20;rm:1", "has:1", "false" },
    { "new;a:1=10,2=20;rm:1", "get:1", "~" },
    { "new;a:1=10,2=20;rm:1", "has:2", "true" },
    { "new;a:1=10,2=20;rm:1", "get:2", "20" },
    { "new;a:1=10,2=20;rm:1", "has:3", "false" },
    { "new;a:1=10,2=20;rm:1", "get:3", "~" },
    { "new;a:1=10,2=20;rm:1", "has:4", "false" },
    { "new;a:1=10,2=20;rm:1", "get:4", "~" },
    { "new;a:1=10,2=20;rm:1", "has:5", "false" },
    { "new;a:1=10,2=20;rm:1", "get:5", "~" },
    { "new;a:1=10,2=20;rm:1", "has:9", "false" },
    { "new;a:1=10,2=20;rm:1", "get:9", "~" },
    { "new;a:1=10,2=20;rm:1", "has:16", "false" },
    { "new;a:1=10,2=20;rm:1", "get:16", "~" },
    { "new;a:1=10,2=20;rm:1", "has:17", "false" },
    { "new;a:1=10,2=20;rm:1", "get:17", "~" },
    { "new;a:1=10,2=20;rm:1", "has:-1", "false" },
    { "new;a:1=10,2=20;rm:1", "get:-1", "~" },
    { "new;a:1=10,2=20;rm:1", "has:-2", "false" },
    { "new;a:1=10,2=20;rm:1", "get:-2", "~" },
    { "new;a:1=10,2=20;rm:1", "has:1000000", "false" },
    { "new;a:1=10,2=20;rm:1", "get:1000000", "~" },
    { "new;a:1=10,2=20;rm:1", "has:21", "false" },
    { "new;a:1=10,2=20;rm:1", "get:21", "~" },
    { "new;a:1=10,2=20;rm:1", "has:37", "false" },
    { "new;a:1=10,2=20;rm:1", "get:37", "~" },
    { "new;a:1=10,2=20;rm:1", "has:64", "false" },
    { "new;a:1=10,2=20;rm:1", "get:64", "~" },
    { "new;a:1=10,2=20;rm:1", "has:128", "false" },
    { "new;a:1=10,2=20;rm:1", "get:128", "~" },
    { "new;a:1=10,2=20;rm:1", "has:30", "false" },
    { "new;a:1=10,2=20;rm:1", "get:30", "~" },
    { "new;a:1=10,2=20;rm:1", "hasv:0", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:10", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:20", "true" },
    { "new;a:1=10,2=20;rm:1", "hasv:30", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:100", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:101", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:9", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:~", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:5", "false" },
    { "new;a:1=10,2=20;rm:1", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;rm:1", "cal:1,2", "false" },
    { "new;a:1=10,2=20;rm:1", "cal:1,9", "false" },
    { "new;a:1=10,2=20;rm:1", "cal:", "true" },
    { "new;a:1=10,2=20;rm:1", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:1", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;rm:1", "do:a:1=10", "~" },
    { "new;a:1=10,2=20;rm:1", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;rm:1", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;rm:1", "do:rm:1", "~" },
    { "new;a:1=10,2=20;rm:1", "do:rm:~", "~" },
    { "new;a:1=10,2=20;rm:1", "do:rm:9", "~" },
    { "new;a:1=10,2=20;rm:1", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;rm:1", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:1", "do:pia:1=20", "~" },
    { "new;a:1=10,2=20;rm:1", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;rm:1", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;rm:1", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;rm:1", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:1", "do:ral:1", "true" },
    { "new;a:1=10,2=20;rm:1", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:1", "do:cl", "done" },
    { "new;a:1=10,2=20;rm:9", "str", "{1=10, 2=20}" },
    { "new;a:1=10,2=20;rm:9", "size", "2" },
    { "new;a:1=10,2=20;rm:9", "empty", "false" },
    { "new;a:1=10,2=20;rm:9", "hash", "33" },
    { "new;a:1=10,2=20;rm:9", "it", "1=10,2=20" },
    { "new;a:1=10,2=20;rm:9", "kits", "1,2" },
    { "new;a:1=10,2=20;rm:9", "vis", "10,20" },
    { "new;a:1=10,2=20;rm:9", "es", "[1=10, 2=20]" },
    { "new;a:1=10,2=20;rm:9", "ks", "[1, 2]" },
    { "new;a:1=10,2=20;rm:9", "vs", "[10, 20]" },
    { "new;a:1=10,2=20;rm:9", "eqself", "true" },
    { "new;a:1=10,2=20;rm:9", "has:0", "false" },
    { "new;a:1=10,2=20;rm:9", "get:0", "~" },
    { "new;a:1=10,2=20;rm:9", "has:1", "true" },
    { "new;a:1=10,2=20;rm:9", "get:1", "10" },
    { "new;a:1=10,2=20;rm:9", "has:2", "true" },
    { "new;a:1=10,2=20;rm:9", "get:2", "20" },
    { "new;a:1=10,2=20;rm:9", "has:3", "false" },
    { "new;a:1=10,2=20;rm:9", "get:3", "~" },
    { "new;a:1=10,2=20;rm:9", "has:4", "false" },
    { "new;a:1=10,2=20;rm:9", "get:4", "~" },
    { "new;a:1=10,2=20;rm:9", "has:5", "false" },
    { "new;a:1=10,2=20;rm:9", "get:5", "~" },
    { "new;a:1=10,2=20;rm:9", "has:9", "false" },
    { "new;a:1=10,2=20;rm:9", "get:9", "~" },
    { "new;a:1=10,2=20;rm:9", "has:16", "false" },
    { "new;a:1=10,2=20;rm:9", "get:16", "~" },
    { "new;a:1=10,2=20;rm:9", "has:17", "false" },
    { "new;a:1=10,2=20;rm:9", "get:17", "~" },
    { "new;a:1=10,2=20;rm:9", "has:-1", "false" },
    { "new;a:1=10,2=20;rm:9", "get:-1", "~" },
    { "new;a:1=10,2=20;rm:9", "has:-2", "false" },
    { "new;a:1=10,2=20;rm:9", "get:-2", "~" },
    { "new;a:1=10,2=20;rm:9", "has:1000000", "false" },
    { "new;a:1=10,2=20;rm:9", "get:1000000", "~" },
    { "new;a:1=10,2=20;rm:9", "has:21", "false" },
    { "new;a:1=10,2=20;rm:9", "get:21", "~" },
    { "new;a:1=10,2=20;rm:9", "has:37", "false" },
    { "new;a:1=10,2=20;rm:9", "get:37", "~" },
    { "new;a:1=10,2=20;rm:9", "has:64", "false" },
    { "new;a:1=10,2=20;rm:9", "get:64", "~" },
    { "new;a:1=10,2=20;rm:9", "has:128", "false" },
    { "new;a:1=10,2=20;rm:9", "get:128", "~" },
    { "new;a:1=10,2=20;rm:9", "has:30", "false" },
    { "new;a:1=10,2=20;rm:9", "get:30", "~" },
    { "new;a:1=10,2=20;rm:9", "hasv:0", "false" },
    { "new;a:1=10,2=20;rm:9", "hasv:10", "true" },
    { "new;a:1=10,2=20;rm:9", "hasv:20", "true" },
    { "new;a:1=10,2=20;rm:9", "hasv:30", "false" },
    { "new;a:1=10,2=20;rm:9", "hasv:100", "false" },
    { "new;a:1=10,2=20;rm:9", "hasv:101", "false" },
    { "new;a:1=10,2=20;rm:9", "hasv:9", "false" },
    { "new;a:1=10,2=20;rm:9", "hasv:~", "false" },
    { "new;a:1=10,2=20;rm:9", "hasv:5", "false" },
    { "new;a:1=10,2=20;rm:9", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;rm:9", "cal:1,2", "true" },
    { "new;a:1=10,2=20;rm:9", "cal:1,9", "false" },
    { "new;a:1=10,2=20;rm:9", "cal:", "true" },
    { "new;a:1=10,2=20;rm:9", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:9", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;rm:9", "do:a:1=10", "10" },
    { "new;a:1=10,2=20;rm:9", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;rm:9", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;rm:9", "do:rm:1", "10" },
    { "new;a:1=10,2=20;rm:9", "do:rm:~", "~" },
    { "new;a:1=10,2=20;rm:9", "do:rm:9", "~" },
    { "new;a:1=10,2=20;rm:9", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;rm:9", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:9", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20;rm:9", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;rm:9", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;rm:9", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;rm:9", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:9", "do:ral:1", "true" },
    { "new;a:1=10,2=20;rm:9", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:9", "do:cl", "done" },
    { "new;a:1=10,2=20;rm:~", "str", "{1=10, 2=20}" },
    { "new;a:1=10,2=20;rm:~", "size", "2" },
    { "new;a:1=10,2=20;rm:~", "empty", "false" },
    { "new;a:1=10,2=20;rm:~", "hash", "33" },
    { "new;a:1=10,2=20;rm:~", "it", "1=10,2=20" },
    { "new;a:1=10,2=20;rm:~", "kits", "1,2" },
    { "new;a:1=10,2=20;rm:~", "vis", "10,20" },
    { "new;a:1=10,2=20;rm:~", "es", "[1=10, 2=20]" },
    { "new;a:1=10,2=20;rm:~", "ks", "[1, 2]" },
    { "new;a:1=10,2=20;rm:~", "vs", "[10, 20]" },
    { "new;a:1=10,2=20;rm:~", "eqself", "true" },
    { "new;a:1=10,2=20;rm:~", "has:0", "false" },
    { "new;a:1=10,2=20;rm:~", "get:0", "~" },
    { "new;a:1=10,2=20;rm:~", "has:1", "true" },
    { "new;a:1=10,2=20;rm:~", "get:1", "10" },
    { "new;a:1=10,2=20;rm:~", "has:2", "true" },
    { "new;a:1=10,2=20;rm:~", "get:2", "20" },
    { "new;a:1=10,2=20;rm:~", "has:3", "false" },
    { "new;a:1=10,2=20;rm:~", "get:3", "~" },
    { "new;a:1=10,2=20;rm:~", "has:4", "false" },
    { "new;a:1=10,2=20;rm:~", "get:4", "~" },
    { "new;a:1=10,2=20;rm:~", "has:5", "false" },
    { "new;a:1=10,2=20;rm:~", "get:5", "~" },
    { "new;a:1=10,2=20;rm:~", "has:9", "false" },
    { "new;a:1=10,2=20;rm:~", "get:9", "~" },
    { "new;a:1=10,2=20;rm:~", "has:16", "false" },
    { "new;a:1=10,2=20;rm:~", "get:16", "~" },
    { "new;a:1=10,2=20;rm:~", "has:17", "false" },
    { "new;a:1=10,2=20;rm:~", "get:17", "~" },
    { "new;a:1=10,2=20;rm:~", "has:-1", "false" },
    { "new;a:1=10,2=20;rm:~", "get:-1", "~" },
    { "new;a:1=10,2=20;rm:~", "has:-2", "false" },
    { "new;a:1=10,2=20;rm:~", "get:-2", "~" },
    { "new;a:1=10,2=20;rm:~", "has:1000000", "false" },
    { "new;a:1=10,2=20;rm:~", "get:1000000", "~" },
    { "new;a:1=10,2=20;rm:~", "has:21", "false" },
    { "new;a:1=10,2=20;rm:~", "get:21", "~" },
    { "new;a:1=10,2=20;rm:~", "has:37", "false" },
    { "new;a:1=10,2=20;rm:~", "get:37", "~" },
    { "new;a:1=10,2=20;rm:~", "has:64", "false" },
    { "new;a:1=10,2=20;rm:~", "get:64", "~" },
    { "new;a:1=10,2=20;rm:~", "has:128", "false" },
    { "new;a:1=10,2=20;rm:~", "get:128", "~" },
    { "new;a:1=10,2=20;rm:~", "has:30", "false" },
    { "new;a:1=10,2=20;rm:~", "get:30", "~" },
    { "new;a:1=10,2=20;rm:~", "hasv:0", "false" },
    { "new;a:1=10,2=20;rm:~", "hasv:10", "true" },
    { "new;a:1=10,2=20;rm:~", "hasv:20", "true" },
    { "new;a:1=10,2=20;rm:~", "hasv:30", "false" },
    { "new;a:1=10,2=20;rm:~", "hasv:100", "false" },
    { "new;a:1=10,2=20;rm:~", "hasv:101", "false" },
    { "new;a:1=10,2=20;rm:~", "hasv:9", "false" },
    { "new;a:1=10,2=20;rm:~", "hasv:~", "false" },
    { "new;a:1=10,2=20;rm:~", "hasv:5", "false" },
    { "new;a:1=10,2=20;rm:~", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;rm:~", "cal:1,2", "true" },
    { "new;a:1=10,2=20;rm:~", "cal:1,9", "false" },
    { "new;a:1=10,2=20;rm:~", "cal:", "true" },
    { "new;a:1=10,2=20;rm:~", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:~", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;rm:~", "do:a:1=10", "10" },
    { "new;a:1=10,2=20;rm:~", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;rm:~", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;rm:~", "do:rm:1", "10" },
    { "new;a:1=10,2=20;rm:~", "do:rm:~", "~" },
    { "new;a:1=10,2=20;rm:~", "do:rm:9", "~" },
    { "new;a:1=10,2=20;rm:~", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;rm:~", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:~", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20;rm:~", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;rm:~", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;rm:~", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;rm:~", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:~", "do:ral:1", "true" },
    { "new;a:1=10,2=20;rm:~", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rm:~", "do:cl", "done" },
    { "new;a:1=10,2=20;cl", "str", "{}" },
    { "new;a:1=10,2=20;cl", "size", "0" },
    { "new;a:1=10,2=20;cl", "empty", "true" },
    { "new;a:1=10,2=20;cl", "hash", "0" },
    { "new;a:1=10,2=20;cl", "it", "" },
    { "new;a:1=10,2=20;cl", "kits", "" },
    { "new;a:1=10,2=20;cl", "vis", "" },
    { "new;a:1=10,2=20;cl", "es", "[]" },
    { "new;a:1=10,2=20;cl", "ks", "[]" },
    { "new;a:1=10,2=20;cl", "vs", "[]" },
    { "new;a:1=10,2=20;cl", "eqself", "true" },
    { "new;a:1=10,2=20;cl", "has:0", "false" },
    { "new;a:1=10,2=20;cl", "get:0", "~" },
    { "new;a:1=10,2=20;cl", "has:1", "false" },
    { "new;a:1=10,2=20;cl", "get:1", "~" },
    { "new;a:1=10,2=20;cl", "has:2", "false" },
    { "new;a:1=10,2=20;cl", "get:2", "~" },
    { "new;a:1=10,2=20;cl", "has:3", "false" },
    { "new;a:1=10,2=20;cl", "get:3", "~" },
    { "new;a:1=10,2=20;cl", "has:4", "false" },
    { "new;a:1=10,2=20;cl", "get:4", "~" },
    { "new;a:1=10,2=20;cl", "has:5", "false" },
    { "new;a:1=10,2=20;cl", "get:5", "~" },
    { "new;a:1=10,2=20;cl", "has:9", "false" },
    { "new;a:1=10,2=20;cl", "get:9", "~" },
    { "new;a:1=10,2=20;cl", "has:16", "false" },
    { "new;a:1=10,2=20;cl", "get:16", "~" },
    { "new;a:1=10,2=20;cl", "has:17", "false" },
    { "new;a:1=10,2=20;cl", "get:17", "~" },
    { "new;a:1=10,2=20;cl", "has:-1", "false" },
    { "new;a:1=10,2=20;cl", "get:-1", "~" },
    { "new;a:1=10,2=20;cl", "has:-2", "false" },
    { "new;a:1=10,2=20;cl", "get:-2", "~" },
    { "new;a:1=10,2=20;cl", "has:1000000", "false" },
    { "new;a:1=10,2=20;cl", "get:1000000", "~" },
    { "new;a:1=10,2=20;cl", "has:21", "false" },
    { "new;a:1=10,2=20;cl", "get:21", "~" },
    { "new;a:1=10,2=20;cl", "has:37", "false" },
    { "new;a:1=10,2=20;cl", "get:37", "~" },
    { "new;a:1=10,2=20;cl", "has:64", "false" },
    { "new;a:1=10,2=20;cl", "get:64", "~" },
    { "new;a:1=10,2=20;cl", "has:128", "false" },
    { "new;a:1=10,2=20;cl", "get:128", "~" },
    { "new;a:1=10,2=20;cl", "has:30", "false" },
    { "new;a:1=10,2=20;cl", "get:30", "~" },
    { "new;a:1=10,2=20;cl", "hasv:0", "false" },
    { "new;a:1=10,2=20;cl", "hasv:10", "false" },
    { "new;a:1=10,2=20;cl", "hasv:20", "false" },
    { "new;a:1=10,2=20;cl", "hasv:30", "false" },
    { "new;a:1=10,2=20;cl", "hasv:100", "false" },
    { "new;a:1=10,2=20;cl", "hasv:101", "false" },
    { "new;a:1=10,2=20;cl", "hasv:9", "false" },
    { "new;a:1=10,2=20;cl", "hasv:~", "false" },
    { "new;a:1=10,2=20;cl", "hasv:5", "false" },
    { "new;a:1=10,2=20;cl", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;cl", "cal:1,2", "false" },
    { "new;a:1=10,2=20;cl", "cal:1,9", "false" },
    { "new;a:1=10,2=20;cl", "cal:", "true" },
    { "new;a:1=10,2=20;cl", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;cl", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;cl", "do:a:1=10", "~" },
    { "new;a:1=10,2=20;cl", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;cl", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;cl", "do:rm:1", "~" },
    { "new;a:1=10,2=20;cl", "do:rm:~", "~" },
    { "new;a:1=10,2=20;cl", "do:rm:9", "~" },
    { "new;a:1=10,2=20;cl", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;cl", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;cl", "do:pia:1=20", "~" },
    { "new;a:1=10,2=20;cl", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;cl", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;cl", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;cl", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;cl", "do:ral:1", "false" },
    { "new;a:1=10,2=20;cl", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;cl", "do:cl", "done" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "str", "{1=10, 2=20, 3=30, 4=40}" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "size", "4" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "empty", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hash", "106" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "it", "1=10,2=20,3=30,4=40" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "kits", "1,2,3,4" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "vis", "10,20,30,40" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "es", "[1=10, 2=20, 3=30, 4=40]" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "ks", "[1, 2, 3, 4]" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "vs", "[10, 20, 30, 40]" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "eqself", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:0", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:0", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:1", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:1", "10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:2", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:2", "20" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:3", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:3", "30" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:4", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:4", "40" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:5", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:5", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:9", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:9", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:16", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:16", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:17", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:17", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:-1", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:-1", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:-2", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:-2", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:1000000", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:1000000", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:21", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:21", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:37", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:37", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:64", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:64", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:128", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:128", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "has:30", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "get:30", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:0", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:10", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:20", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:30", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:100", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:101", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:9", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:~", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:5", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "cal:1,2", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "cal:1,9", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "cal:", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "cal:1,2,3", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:a:1=10", "10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rm:1", "10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rm:~", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rm:9", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ral:1", "true" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:3=30,4=40", "do:cl", "done" },
    { "new;a:1=10,2=20;ar:~", "str", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "size", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "empty", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "hash", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "it", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "kits", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "vis", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "es", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "ks", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "vs", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "eqself", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:0", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:0", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:1", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:1", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:2", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:2", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:3", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:3", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:4", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:4", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:5", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:5", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:9", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:9", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:16", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:16", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:17", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:17", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:-1", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:-1", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:-2", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:-2", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:1000000", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:1000000", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:21", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:21", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:37", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:37", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:64", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:64", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:128", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:128", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "has:30", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "get:30", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "hasv:0", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "hasv:10", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "hasv:20", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "hasv:30", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "hasv:100", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "hasv:101", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "hasv:9", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "hasv:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "hasv:5", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "hasv:1000000", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "cal:1,2", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "cal:1,9", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "cal:", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:~", "cal:1,2,3", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "str", "{1=10, 2=20, 3=30}" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "size", "3" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "empty", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "hash", "62" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "it", "1=10,2=20,3=30" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "kits", "1,2,3" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "vis", "10,20,30" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "es", "[1=10, 2=20, 3=30]" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "ks", "[1, 2, 3]" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "vs", "[10, 20, 30]" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "eqself", "true" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:0", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:0", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:1", "true" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:1", "10" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:2", "true" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:2", "20" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:3", "true" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:3", "30" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:4", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:4", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:5", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:5", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:9", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:9", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:16", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:16", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:17", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:17", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:-1", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:-1", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:-2", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:-2", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:1000000", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:1000000", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:21", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:21", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:37", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:37", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:64", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:64", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:128", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:128", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "has:30", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "get:30", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "hasv:0", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "hasv:10", "true" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "hasv:20", "true" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "hasv:30", "true" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "hasv:100", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "hasv:101", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "hasv:9", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "hasv:~", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "hasv:5", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "cal:1,2", "true" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "cal:1,9", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "cal:", "true" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "cal:1,2,3", "true" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:a:1=10", "10" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:rm:1", "10" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:rm:~", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:rm:9", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:ral:1", "true" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:2=20,3=30", "do:cl", "done" },
    { "new;a:1=10,2=20;rmal:1,2", "str", "{1=10, 2=20}" },
    { "new;a:1=10,2=20;rmal:1,2", "size", "2" },
    { "new;a:1=10,2=20;rmal:1,2", "empty", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hash", "33" },
    { "new;a:1=10,2=20;rmal:1,2", "it", "1=10,2=20" },
    { "new;a:1=10,2=20;rmal:1,2", "kits", "1,2" },
    { "new;a:1=10,2=20;rmal:1,2", "vis", "10,20" },
    { "new;a:1=10,2=20;rmal:1,2", "es", "[1=10, 2=20]" },
    { "new;a:1=10,2=20;rmal:1,2", "ks", "[1, 2]" },
    { "new;a:1=10,2=20;rmal:1,2", "vs", "[10, 20]" },
    { "new;a:1=10,2=20;rmal:1,2", "eqself", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "has:0", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:0", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:1", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "get:1", "10" },
    { "new;a:1=10,2=20;rmal:1,2", "has:2", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "get:2", "20" },
    { "new;a:1=10,2=20;rmal:1,2", "has:3", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:3", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:4", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:4", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:5", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:5", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:9", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:9", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:16", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:16", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:17", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:17", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:-1", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:-1", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:-2", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:-2", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:1000000", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:1000000", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:21", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:21", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:37", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:37", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:64", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:64", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:128", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:128", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "has:30", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "get:30", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:0", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:10", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:20", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:30", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:100", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:101", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:9", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:~", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:5", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "cal:1,2", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "cal:1,9", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "cal:", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:1,2", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "do:a:1=10", "10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rm:1", "10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rm:~", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rm:9", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:1,2", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20;rmal:1,2", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;rmal:1,2", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ral:1", "true" },
    { "new;a:1=10,2=20;rmal:1,2", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:1,2", "do:cl", "done" },
    { "new;a:1=10,2=20;rmal:~", "str", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "size", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "empty", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "hash", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "it", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "kits", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "vis", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "es", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "ks", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "vs", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "eqself", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:0", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:0", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:1", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:1", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:2", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:2", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:3", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:3", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:4", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:4", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:5", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:5", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:9", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:9", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:16", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:16", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:17", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:17", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:-1", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:-1", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:-2", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:-2", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:1000000", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:1000000", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:21", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:21", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:37", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:37", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:64", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:64", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:128", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:128", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "has:30", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "get:30", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "hasv:0", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "hasv:10", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "hasv:20", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "hasv:30", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "hasv:100", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "hasv:101", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "hasv:9", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "hasv:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "hasv:5", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "hasv:1000000", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "cal:1,2", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "cal:1,9", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "cal:", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:~", "cal:1,2,3", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:9", "str", "{1=10, 2=20}" },
    { "new;a:1=10,2=20;rmal:9", "size", "2" },
    { "new;a:1=10,2=20;rmal:9", "empty", "false" },
    { "new;a:1=10,2=20;rmal:9", "hash", "33" },
    { "new;a:1=10,2=20;rmal:9", "it", "1=10,2=20" },
    { "new;a:1=10,2=20;rmal:9", "kits", "1,2" },
    { "new;a:1=10,2=20;rmal:9", "vis", "10,20" },
    { "new;a:1=10,2=20;rmal:9", "es", "[1=10, 2=20]" },
    { "new;a:1=10,2=20;rmal:9", "ks", "[1, 2]" },
    { "new;a:1=10,2=20;rmal:9", "vs", "[10, 20]" },
    { "new;a:1=10,2=20;rmal:9", "eqself", "true" },
    { "new;a:1=10,2=20;rmal:9", "has:0", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:0", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:1", "true" },
    { "new;a:1=10,2=20;rmal:9", "get:1", "10" },
    { "new;a:1=10,2=20;rmal:9", "has:2", "true" },
    { "new;a:1=10,2=20;rmal:9", "get:2", "20" },
    { "new;a:1=10,2=20;rmal:9", "has:3", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:3", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:4", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:4", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:5", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:5", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:9", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:9", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:16", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:16", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:17", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:17", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:-1", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:-1", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:-2", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:-2", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:1000000", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:1000000", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:21", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:21", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:37", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:37", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:64", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:64", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:128", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:128", "~" },
    { "new;a:1=10,2=20;rmal:9", "has:30", "false" },
    { "new;a:1=10,2=20;rmal:9", "get:30", "~" },
    { "new;a:1=10,2=20;rmal:9", "hasv:0", "false" },
    { "new;a:1=10,2=20;rmal:9", "hasv:10", "true" },
    { "new;a:1=10,2=20;rmal:9", "hasv:20", "true" },
    { "new;a:1=10,2=20;rmal:9", "hasv:30", "false" },
    { "new;a:1=10,2=20;rmal:9", "hasv:100", "false" },
    { "new;a:1=10,2=20;rmal:9", "hasv:101", "false" },
    { "new;a:1=10,2=20;rmal:9", "hasv:9", "false" },
    { "new;a:1=10,2=20;rmal:9", "hasv:~", "false" },
    { "new;a:1=10,2=20;rmal:9", "hasv:5", "false" },
    { "new;a:1=10,2=20;rmal:9", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;rmal:9", "cal:1,2", "true" },
    { "new;a:1=10,2=20;rmal:9", "cal:1,9", "false" },
    { "new;a:1=10,2=20;rmal:9", "cal:", "true" },
    { "new;a:1=10,2=20;rmal:9", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:9", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;rmal:9", "do:a:1=10", "10" },
    { "new;a:1=10,2=20;rmal:9", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;rmal:9", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;rmal:9", "do:rm:1", "10" },
    { "new;a:1=10,2=20;rmal:9", "do:rm:~", "~" },
    { "new;a:1=10,2=20;rmal:9", "do:rm:9", "~" },
    { "new;a:1=10,2=20;rmal:9", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;rmal:9", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:9", "do:pia:1=20", "10" },
    { "new;a:1=10,2=20;rmal:9", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;rmal:9", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;rmal:9", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;rmal:9", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:9", "do:ral:1", "true" },
    { "new;a:1=10,2=20;rmal:9", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;rmal:9", "do:cl", "done" },
    { "new;a:1=10,2=20;ral:1,2", "str", "{}" },
    { "new;a:1=10,2=20;ral:1,2", "size", "0" },
    { "new;a:1=10,2=20;ral:1,2", "empty", "true" },
    { "new;a:1=10,2=20;ral:1,2", "hash", "0" },
    { "new;a:1=10,2=20;ral:1,2", "it", "" },
    { "new;a:1=10,2=20;ral:1,2", "kits", "" },
    { "new;a:1=10,2=20;ral:1,2", "vis", "" },
    { "new;a:1=10,2=20;ral:1,2", "es", "[]" },
    { "new;a:1=10,2=20;ral:1,2", "ks", "[]" },
    { "new;a:1=10,2=20;ral:1,2", "vs", "[]" },
    { "new;a:1=10,2=20;ral:1,2", "eqself", "true" },
    { "new;a:1=10,2=20;ral:1,2", "has:0", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:0", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:1", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:1", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:2", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:2", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:3", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:3", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:4", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:4", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:5", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:5", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:9", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:9", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:16", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:16", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:17", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:17", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:-1", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:-1", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:-2", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:-2", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:1000000", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:1000000", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:21", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:21", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:37", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:37", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:64", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:64", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:128", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:128", "~" },
    { "new;a:1=10,2=20;ral:1,2", "has:30", "false" },
    { "new;a:1=10,2=20;ral:1,2", "get:30", "~" },
    { "new;a:1=10,2=20;ral:1,2", "hasv:0", "false" },
    { "new;a:1=10,2=20;ral:1,2", "hasv:10", "false" },
    { "new;a:1=10,2=20;ral:1,2", "hasv:20", "false" },
    { "new;a:1=10,2=20;ral:1,2", "hasv:30", "false" },
    { "new;a:1=10,2=20;ral:1,2", "hasv:100", "false" },
    { "new;a:1=10,2=20;ral:1,2", "hasv:101", "false" },
    { "new;a:1=10,2=20;ral:1,2", "hasv:9", "false" },
    { "new;a:1=10,2=20;ral:1,2", "hasv:~", "false" },
    { "new;a:1=10,2=20;ral:1,2", "hasv:5", "false" },
    { "new;a:1=10,2=20;ral:1,2", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;ral:1,2", "cal:1,2", "false" },
    { "new;a:1=10,2=20;ral:1,2", "cal:1,9", "false" },
    { "new;a:1=10,2=20;ral:1,2", "cal:", "true" },
    { "new;a:1=10,2=20;ral:1,2", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:1,2", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;ral:1,2", "do:a:1=10", "~" },
    { "new;a:1=10,2=20;ral:1,2", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;ral:1,2", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;ral:1,2", "do:rm:1", "~" },
    { "new;a:1=10,2=20;ral:1,2", "do:rm:~", "~" },
    { "new;a:1=10,2=20;ral:1,2", "do:rm:9", "~" },
    { "new;a:1=10,2=20;ral:1,2", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;ral:1,2", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:1,2", "do:pia:1=20", "~" },
    { "new;a:1=10,2=20;ral:1,2", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;ral:1,2", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;ral:1,2", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;ral:1,2", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:1,2", "do:ral:1", "false" },
    { "new;a:1=10,2=20;ral:1,2", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:1,2", "do:cl", "done" },
    { "new;a:1=10,2=20;ral:~", "str", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "size", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "empty", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "hash", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "it", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "kits", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "vis", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "es", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "ks", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "vs", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "eqself", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:0", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:0", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:1", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:1", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:2", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:2", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:3", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:3", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:4", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:4", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:5", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:5", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:9", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:9", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:16", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:16", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:17", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:17", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:-1", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:-1", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:-2", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:-2", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:1000000", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:1000000", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:21", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:21", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:37", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:37", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:64", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:64", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:128", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:128", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "has:30", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "get:30", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "hasv:0", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "hasv:10", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "hasv:20", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "hasv:30", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "hasv:100", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "hasv:101", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "hasv:9", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "hasv:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "hasv:5", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "hasv:1000000", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "cal:1,2", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "cal:1,9", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "cal:", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:~", "cal:1,2,3", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:9", "str", "{}" },
    { "new;a:1=10,2=20;ral:9", "size", "0" },
    { "new;a:1=10,2=20;ral:9", "empty", "true" },
    { "new;a:1=10,2=20;ral:9", "hash", "0" },
    { "new;a:1=10,2=20;ral:9", "it", "" },
    { "new;a:1=10,2=20;ral:9", "kits", "" },
    { "new;a:1=10,2=20;ral:9", "vis", "" },
    { "new;a:1=10,2=20;ral:9", "es", "[]" },
    { "new;a:1=10,2=20;ral:9", "ks", "[]" },
    { "new;a:1=10,2=20;ral:9", "vs", "[]" },
    { "new;a:1=10,2=20;ral:9", "eqself", "true" },
    { "new;a:1=10,2=20;ral:9", "has:0", "false" },
    { "new;a:1=10,2=20;ral:9", "get:0", "~" },
    { "new;a:1=10,2=20;ral:9", "has:1", "false" },
    { "new;a:1=10,2=20;ral:9", "get:1", "~" },
    { "new;a:1=10,2=20;ral:9", "has:2", "false" },
    { "new;a:1=10,2=20;ral:9", "get:2", "~" },
    { "new;a:1=10,2=20;ral:9", "has:3", "false" },
    { "new;a:1=10,2=20;ral:9", "get:3", "~" },
    { "new;a:1=10,2=20;ral:9", "has:4", "false" },
    { "new;a:1=10,2=20;ral:9", "get:4", "~" },
    { "new;a:1=10,2=20;ral:9", "has:5", "false" },
    { "new;a:1=10,2=20;ral:9", "get:5", "~" },
    { "new;a:1=10,2=20;ral:9", "has:9", "false" },
    { "new;a:1=10,2=20;ral:9", "get:9", "~" },
    { "new;a:1=10,2=20;ral:9", "has:16", "false" },
    { "new;a:1=10,2=20;ral:9", "get:16", "~" },
    { "new;a:1=10,2=20;ral:9", "has:17", "false" },
    { "new;a:1=10,2=20;ral:9", "get:17", "~" },
    { "new;a:1=10,2=20;ral:9", "has:-1", "false" },
    { "new;a:1=10,2=20;ral:9", "get:-1", "~" },
    { "new;a:1=10,2=20;ral:9", "has:-2", "false" },
    { "new;a:1=10,2=20;ral:9", "get:-2", "~" },
    { "new;a:1=10,2=20;ral:9", "has:1000000", "false" },
    { "new;a:1=10,2=20;ral:9", "get:1000000", "~" },
    { "new;a:1=10,2=20;ral:9", "has:21", "false" },
    { "new;a:1=10,2=20;ral:9", "get:21", "~" },
    { "new;a:1=10,2=20;ral:9", "has:37", "false" },
    { "new;a:1=10,2=20;ral:9", "get:37", "~" },
    { "new;a:1=10,2=20;ral:9", "has:64", "false" },
    { "new;a:1=10,2=20;ral:9", "get:64", "~" },
    { "new;a:1=10,2=20;ral:9", "has:128", "false" },
    { "new;a:1=10,2=20;ral:9", "get:128", "~" },
    { "new;a:1=10,2=20;ral:9", "has:30", "false" },
    { "new;a:1=10,2=20;ral:9", "get:30", "~" },
    { "new;a:1=10,2=20;ral:9", "hasv:0", "false" },
    { "new;a:1=10,2=20;ral:9", "hasv:10", "false" },
    { "new;a:1=10,2=20;ral:9", "hasv:20", "false" },
    { "new;a:1=10,2=20;ral:9", "hasv:30", "false" },
    { "new;a:1=10,2=20;ral:9", "hasv:100", "false" },
    { "new;a:1=10,2=20;ral:9", "hasv:101", "false" },
    { "new;a:1=10,2=20;ral:9", "hasv:9", "false" },
    { "new;a:1=10,2=20;ral:9", "hasv:~", "false" },
    { "new;a:1=10,2=20;ral:9", "hasv:5", "false" },
    { "new;a:1=10,2=20;ral:9", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;ral:9", "cal:1,2", "false" },
    { "new;a:1=10,2=20;ral:9", "cal:1,9", "false" },
    { "new;a:1=10,2=20;ral:9", "cal:", "true" },
    { "new;a:1=10,2=20;ral:9", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:9", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;ral:9", "do:a:1=10", "~" },
    { "new;a:1=10,2=20;ral:9", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;ral:9", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;ral:9", "do:rm:1", "~" },
    { "new;a:1=10,2=20;ral:9", "do:rm:~", "~" },
    { "new;a:1=10,2=20;ral:9", "do:rm:9", "~" },
    { "new;a:1=10,2=20;ral:9", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;ral:9", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:9", "do:pia:1=20", "~" },
    { "new;a:1=10,2=20;ral:9", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;ral:9", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;ral:9", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;ral:9", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:9", "do:ral:1", "false" },
    { "new;a:1=10,2=20;ral:9", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ral:9", "do:cl", "done" },
    { "new;a:1=10;pia:1=20", "str", "{1=10}" },
    { "new;a:1=10;pia:1=20", "size", "1" },
    { "new;a:1=10;pia:1=20", "empty", "false" },
    { "new;a:1=10;pia:1=20", "hash", "11" },
    { "new;a:1=10;pia:1=20", "it", "1=10" },
    { "new;a:1=10;pia:1=20", "kits", "1" },
    { "new;a:1=10;pia:1=20", "vis", "10" },
    { "new;a:1=10;pia:1=20", "es", "[1=10]" },
    { "new;a:1=10;pia:1=20", "ks", "[1]" },
    { "new;a:1=10;pia:1=20", "vs", "[10]" },
    { "new;a:1=10;pia:1=20", "eqself", "true" },
    { "new;a:1=10;pia:1=20", "has:0", "false" },
    { "new;a:1=10;pia:1=20", "get:0", "~" },
    { "new;a:1=10;pia:1=20", "has:1", "true" },
    { "new;a:1=10;pia:1=20", "get:1", "10" },
    { "new;a:1=10;pia:1=20", "has:2", "false" },
    { "new;a:1=10;pia:1=20", "get:2", "~" },
    { "new;a:1=10;pia:1=20", "has:3", "false" },
    { "new;a:1=10;pia:1=20", "get:3", "~" },
    { "new;a:1=10;pia:1=20", "has:4", "false" },
    { "new;a:1=10;pia:1=20", "get:4", "~" },
    { "new;a:1=10;pia:1=20", "has:5", "false" },
    { "new;a:1=10;pia:1=20", "get:5", "~" },
    { "new;a:1=10;pia:1=20", "has:9", "false" },
    { "new;a:1=10;pia:1=20", "get:9", "~" },
    { "new;a:1=10;pia:1=20", "has:16", "false" },
    { "new;a:1=10;pia:1=20", "get:16", "~" },
    { "new;a:1=10;pia:1=20", "has:17", "false" },
    { "new;a:1=10;pia:1=20", "get:17", "~" },
    { "new;a:1=10;pia:1=20", "has:-1", "false" },
    { "new;a:1=10;pia:1=20", "get:-1", "~" },
    { "new;a:1=10;pia:1=20", "has:-2", "false" },
    { "new;a:1=10;pia:1=20", "get:-2", "~" },
    { "new;a:1=10;pia:1=20", "has:1000000", "false" },
    { "new;a:1=10;pia:1=20", "get:1000000", "~" },
    { "new;a:1=10;pia:1=20", "has:21", "false" },
    { "new;a:1=10;pia:1=20", "get:21", "~" },
    { "new;a:1=10;pia:1=20", "has:37", "false" },
    { "new;a:1=10;pia:1=20", "get:37", "~" },
    { "new;a:1=10;pia:1=20", "has:64", "false" },
    { "new;a:1=10;pia:1=20", "get:64", "~" },
    { "new;a:1=10;pia:1=20", "has:128", "false" },
    { "new;a:1=10;pia:1=20", "get:128", "~" },
    { "new;a:1=10;pia:1=20", "has:30", "false" },
    { "new;a:1=10;pia:1=20", "get:30", "~" },
    { "new;a:1=10;pia:1=20", "hasv:0", "false" },
    { "new;a:1=10;pia:1=20", "hasv:10", "true" },
    { "new;a:1=10;pia:1=20", "hasv:20", "false" },
    { "new;a:1=10;pia:1=20", "hasv:30", "false" },
    { "new;a:1=10;pia:1=20", "hasv:100", "false" },
    { "new;a:1=10;pia:1=20", "hasv:101", "false" },
    { "new;a:1=10;pia:1=20", "hasv:9", "false" },
    { "new;a:1=10;pia:1=20", "hasv:~", "false" },
    { "new;a:1=10;pia:1=20", "hasv:5", "false" },
    { "new;a:1=10;pia:1=20", "hasv:1000000", "false" },
    { "new;a:1=10;pia:1=20", "cal:1,2", "false" },
    { "new;a:1=10;pia:1=20", "cal:1,9", "false" },
    { "new;a:1=10;pia:1=20", "cal:", "true" },
    { "new;a:1=10;pia:1=20", "cal:~", "!NullPointerException" },
    { "new;a:1=10;pia:1=20", "cal:1,2,3", "false" },
    { "new;a:1=10;pia:1=20", "do:a:1=10", "10" },
    { "new;a:1=10;pia:1=20", "do:a:~=~", "~" },
    { "new;a:1=10;pia:1=20", "do:a:9=90", "~" },
    { "new;a:1=10;pia:1=20", "do:rm:1", "10" },
    { "new;a:1=10;pia:1=20", "do:rm:~", "~" },
    { "new;a:1=10;pia:1=20", "do:rm:9", "~" },
    { "new;a:1=10;pia:1=20", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10;pia:1=20", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10;pia:1=20", "do:pia:1=20", "10" },
    { "new;a:1=10;pia:1=20", "do:pia:5=50", "~" },
    { "new;a:1=10;pia:1=20", "do:pia:~=~", "~" },
    { "new;a:1=10;pia:1=20", "do:rmal:1", "false" },
    { "new;a:1=10;pia:1=20", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10;pia:1=20", "do:ral:1", "true" },
    { "new;a:1=10;pia:1=20", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10;pia:1=20", "do:cl", "done" },
    { "new;a:1=10;pia:2=20", "str", "{1=10, 2=20}" },
    { "new;a:1=10;pia:2=20", "size", "2" },
    { "new;a:1=10;pia:2=20", "empty", "false" },
    { "new;a:1=10;pia:2=20", "hash", "33" },
    { "new;a:1=10;pia:2=20", "it", "1=10,2=20" },
    { "new;a:1=10;pia:2=20", "kits", "1,2" },
    { "new;a:1=10;pia:2=20", "vis", "10,20" },
    { "new;a:1=10;pia:2=20", "es", "[1=10, 2=20]" },
    { "new;a:1=10;pia:2=20", "ks", "[1, 2]" },
    { "new;a:1=10;pia:2=20", "vs", "[10, 20]" },
    { "new;a:1=10;pia:2=20", "eqself", "true" },
    { "new;a:1=10;pia:2=20", "has:0", "false" },
    { "new;a:1=10;pia:2=20", "get:0", "~" },
    { "new;a:1=10;pia:2=20", "has:1", "true" },
    { "new;a:1=10;pia:2=20", "get:1", "10" },
    { "new;a:1=10;pia:2=20", "has:2", "true" },
    { "new;a:1=10;pia:2=20", "get:2", "20" },
    { "new;a:1=10;pia:2=20", "has:3", "false" },
    { "new;a:1=10;pia:2=20", "get:3", "~" },
    { "new;a:1=10;pia:2=20", "has:4", "false" },
    { "new;a:1=10;pia:2=20", "get:4", "~" },
    { "new;a:1=10;pia:2=20", "has:5", "false" },
    { "new;a:1=10;pia:2=20", "get:5", "~" },
    { "new;a:1=10;pia:2=20", "has:9", "false" },
    { "new;a:1=10;pia:2=20", "get:9", "~" },
    { "new;a:1=10;pia:2=20", "has:16", "false" },
    { "new;a:1=10;pia:2=20", "get:16", "~" },
    { "new;a:1=10;pia:2=20", "has:17", "false" },
    { "new;a:1=10;pia:2=20", "get:17", "~" },
    { "new;a:1=10;pia:2=20", "has:-1", "false" },
    { "new;a:1=10;pia:2=20", "get:-1", "~" },
    { "new;a:1=10;pia:2=20", "has:-2", "false" },
    { "new;a:1=10;pia:2=20", "get:-2", "~" },
    { "new;a:1=10;pia:2=20", "has:1000000", "false" },
    { "new;a:1=10;pia:2=20", "get:1000000", "~" },
    { "new;a:1=10;pia:2=20", "has:21", "false" },
    { "new;a:1=10;pia:2=20", "get:21", "~" },
    { "new;a:1=10;pia:2=20", "has:37", "false" },
    { "new;a:1=10;pia:2=20", "get:37", "~" },
    { "new;a:1=10;pia:2=20", "has:64", "false" },
    { "new;a:1=10;pia:2=20", "get:64", "~" },
    { "new;a:1=10;pia:2=20", "has:128", "false" },
    { "new;a:1=10;pia:2=20", "get:128", "~" },
    { "new;a:1=10;pia:2=20", "has:30", "false" },
    { "new;a:1=10;pia:2=20", "get:30", "~" },
    { "new;a:1=10;pia:2=20", "hasv:0", "false" },
    { "new;a:1=10;pia:2=20", "hasv:10", "true" },
    { "new;a:1=10;pia:2=20", "hasv:20", "true" },
    { "new;a:1=10;pia:2=20", "hasv:30", "false" },
    { "new;a:1=10;pia:2=20", "hasv:100", "false" },
    { "new;a:1=10;pia:2=20", "hasv:101", "false" },
    { "new;a:1=10;pia:2=20", "hasv:9", "false" },
    { "new;a:1=10;pia:2=20", "hasv:~", "false" },
    { "new;a:1=10;pia:2=20", "hasv:5", "false" },
    { "new;a:1=10;pia:2=20", "hasv:1000000", "false" },
    { "new;a:1=10;pia:2=20", "cal:1,2", "true" },
    { "new;a:1=10;pia:2=20", "cal:1,9", "false" },
    { "new;a:1=10;pia:2=20", "cal:", "true" },
    { "new;a:1=10;pia:2=20", "cal:~", "!NullPointerException" },
    { "new;a:1=10;pia:2=20", "cal:1,2,3", "false" },
    { "new;a:1=10;pia:2=20", "do:a:1=10", "10" },
    { "new;a:1=10;pia:2=20", "do:a:~=~", "~" },
    { "new;a:1=10;pia:2=20", "do:a:9=90", "~" },
    { "new;a:1=10;pia:2=20", "do:rm:1", "10" },
    { "new;a:1=10;pia:2=20", "do:rm:~", "~" },
    { "new;a:1=10;pia:2=20", "do:rm:9", "~" },
    { "new;a:1=10;pia:2=20", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10;pia:2=20", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10;pia:2=20", "do:pia:1=20", "10" },
    { "new;a:1=10;pia:2=20", "do:pia:5=50", "~" },
    { "new;a:1=10;pia:2=20", "do:pia:~=~", "~" },
    { "new;a:1=10;pia:2=20", "do:rmal:1", "false" },
    { "new;a:1=10;pia:2=20", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10;pia:2=20", "do:ral:1", "true" },
    { "new;a:1=10;pia:2=20", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10;pia:2=20", "do:cl", "done" },
    { "new;a:1=10;pia:~=~", "str", "{null=null, 1=10}" },
    { "new;a:1=10;pia:~=~", "size", "2" },
    { "new;a:1=10;pia:~=~", "empty", "false" },
    { "new;a:1=10;pia:~=~", "hash", "11" },
    { "new;a:1=10;pia:~=~", "it", "~=~,1=10" },
    { "new;a:1=10;pia:~=~", "kits", "~,1" },
    { "new;a:1=10;pia:~=~", "vis", "~,10" },
    { "new;a:1=10;pia:~=~", "es", "[null=null, 1=10]" },
    { "new;a:1=10;pia:~=~", "ks", "[null, 1]" },
    { "new;a:1=10;pia:~=~", "vs", "[null, 10]" },
    { "new;a:1=10;pia:~=~", "eqself", "true" },
    { "new;a:1=10;pia:~=~", "has:0", "false" },
    { "new;a:1=10;pia:~=~", "get:0", "~" },
    { "new;a:1=10;pia:~=~", "has:1", "true" },
    { "new;a:1=10;pia:~=~", "get:1", "10" },
    { "new;a:1=10;pia:~=~", "has:2", "false" },
    { "new;a:1=10;pia:~=~", "get:2", "~" },
    { "new;a:1=10;pia:~=~", "has:3", "false" },
    { "new;a:1=10;pia:~=~", "get:3", "~" },
    { "new;a:1=10;pia:~=~", "has:4", "false" },
    { "new;a:1=10;pia:~=~", "get:4", "~" },
    { "new;a:1=10;pia:~=~", "has:5", "false" },
    { "new;a:1=10;pia:~=~", "get:5", "~" },
    { "new;a:1=10;pia:~=~", "has:9", "false" },
    { "new;a:1=10;pia:~=~", "get:9", "~" },
    { "new;a:1=10;pia:~=~", "has:16", "false" },
    { "new;a:1=10;pia:~=~", "get:16", "~" },
    { "new;a:1=10;pia:~=~", "has:17", "false" },
    { "new;a:1=10;pia:~=~", "get:17", "~" },
    { "new;a:1=10;pia:~=~", "has:-1", "false" },
    { "new;a:1=10;pia:~=~", "get:-1", "~" },
    { "new;a:1=10;pia:~=~", "has:-2", "false" },
    { "new;a:1=10;pia:~=~", "get:-2", "~" },
    { "new;a:1=10;pia:~=~", "has:1000000", "false" },
    { "new;a:1=10;pia:~=~", "get:1000000", "~" },
    { "new;a:1=10;pia:~=~", "has:21", "false" },
    { "new;a:1=10;pia:~=~", "get:21", "~" },
    { "new;a:1=10;pia:~=~", "has:37", "false" },
    { "new;a:1=10;pia:~=~", "get:37", "~" },
    { "new;a:1=10;pia:~=~", "has:64", "false" },
    { "new;a:1=10;pia:~=~", "get:64", "~" },
    { "new;a:1=10;pia:~=~", "has:128", "false" },
    { "new;a:1=10;pia:~=~", "get:128", "~" },
    { "new;a:1=10;pia:~=~", "has:30", "false" },
    { "new;a:1=10;pia:~=~", "get:30", "~" },
    { "new;a:1=10;pia:~=~", "hasv:0", "false" },
    { "new;a:1=10;pia:~=~", "hasv:10", "true" },
    { "new;a:1=10;pia:~=~", "hasv:20", "false" },
    { "new;a:1=10;pia:~=~", "hasv:30", "false" },
    { "new;a:1=10;pia:~=~", "hasv:100", "false" },
    { "new;a:1=10;pia:~=~", "hasv:101", "false" },
    { "new;a:1=10;pia:~=~", "hasv:9", "false" },
    { "new;a:1=10;pia:~=~", "hasv:~", "true" },
    { "new;a:1=10;pia:~=~", "hasv:5", "false" },
    { "new;a:1=10;pia:~=~", "hasv:1000000", "false" },
    { "new;a:1=10;pia:~=~", "cal:1,2", "false" },
    { "new;a:1=10;pia:~=~", "cal:1,9", "false" },
    { "new;a:1=10;pia:~=~", "cal:", "true" },
    { "new;a:1=10;pia:~=~", "cal:~", "!NullPointerException" },
    { "new;a:1=10;pia:~=~", "cal:1,2,3", "false" },
    { "new;a:1=10;pia:~=~", "do:a:1=10", "10" },
    { "new;a:1=10;pia:~=~", "do:a:~=~", "~" },
    { "new;a:1=10;pia:~=~", "do:a:9=90", "~" },
    { "new;a:1=10;pia:~=~", "do:rm:1", "10" },
    { "new;a:1=10;pia:~=~", "do:rm:~", "~" },
    { "new;a:1=10;pia:~=~", "do:rm:9", "~" },
    { "new;a:1=10;pia:~=~", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10;pia:~=~", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10;pia:~=~", "do:pia:1=20", "10" },
    { "new;a:1=10;pia:~=~", "do:pia:5=50", "~" },
    { "new;a:1=10;pia:~=~", "do:pia:~=~", "~" },
    { "new;a:1=10;pia:~=~", "do:rmal:1", "false" },
    { "new;a:1=10;pia:~=~", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10;pia:~=~", "do:ral:1", "true" },
    { "new;a:1=10;pia:~=~", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10;pia:~=~", "do:cl", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "str", "{448=548, 192=292, 0=100, 64=164, 128=228, 256=356, 320=420, 384=484, 512=612, 576=676, 640=740, 704=804, 768=868, 832=932, 896=996, 960=1060, 1024=1124, 1088=1188, 1152=1252, 1216=1316, 1280=1380, 1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "size", "26" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "empty", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hash", "7224" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "it", "448=548,192=292,0=100,64=164,128=228,256=356,320=420,384=484,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380,1=101,2=102,3=103,4=104,5=105" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "kits", "448,192,0,64,128,256,320,384,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "vis", "548,292,100,164,228,356,420,484,612,676,740,804,868,932,996,1060,1124,1188,1252,1316,1380,101,102,103,104,105" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "es", "[448=548, 192=292, 0=100, 64=164, 128=228, 256=356, 320=420, 384=484, 512=612, 576=676, 640=740, 704=804, 768=868, 832=932, 896=996, 960=1060, 1024=1124, 1088=1188, 1152=1252, 1216=1316, 1280=1380, 1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "ks", "[448, 192, 0, 64, 128, 256, 320, 384, 512, 576, 640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280, 1, 2, 3, 4, 5]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "vs", "[548, 292, 100, 164, 228, 356, 420, 484, 612, 676, 740, 804, 868, 932, 996, 1060, 1124, 1188, 1252, 1316, 1380, 101, 102, 103, 104, 105]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "eqself", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:0", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:0", "100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:1", "101" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:2", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:2", "102" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:3", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:3", "103" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:4", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:4", "104" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:5", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:5", "105" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:9", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:16", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:16", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:17", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:17", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:-1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:-1", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:-2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:-2", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:1000000", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:1000000", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:21", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:21", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:37", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:37", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:64", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:64", "164" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:128", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:128", "228" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:30", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "get:30", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:0", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:10", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:20", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:30", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:100", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:101", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:~", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:5", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hasv:1000000", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:1,2", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:1,9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:1,2,3", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:1=10", "101" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:~=~", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:9=90", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:1", "101" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:~", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:9", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ar:1=10,2=20", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ar:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:pia:1=20", "101" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:pia:5=50", "105" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:pia:~=~", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rmal:1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rmal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ral:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ral:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:cl", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "str", "{448=548, 192=292, 0=100, 64=164, 128=228, 256=356, 320=420, 384=484, 512=612, 576=676, 640=740, 704=804, 768=868, 832=932, 896=996, 960=1060, 1024=1124, 1088=1188, 1152=1252, 1216=1316, 1280=1380}" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "size", "21" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "empty", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hash", "6708" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "it", "448=548,192=292,0=100,64=164,128=228,256=356,320=420,384=484,512=612,576=676,640=740,704=804,768=868,832=932,896=996,960=1060,1024=1124,1088=1188,1152=1252,1216=1316,1280=1380" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "kits", "448,192,0,64,128,256,320,384,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "vis", "548,292,100,164,228,356,420,484,612,676,740,804,868,932,996,1060,1124,1188,1252,1316,1380" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "es", "[448=548, 192=292, 0=100, 64=164, 128=228, 256=356, 320=420, 384=484, 512=612, 576=676, 640=740, 704=804, 768=868, 832=932, 896=996, 960=1060, 1024=1124, 1088=1188, 1152=1252, 1216=1316, 1280=1380]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "ks", "[448, 192, 0, 64, 128, 256, 320, 384, 512, 576, 640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "vs", "[548, 292, 100, 164, 228, 356, 420, 484, 612, 676, 740, 804, 868, 932, 996, 1060, 1124, 1188, 1252, 1316, 1380]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "eqself", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:0", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:0", "100" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:1", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:2", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:3", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:3", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:4", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:4", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:5", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:5", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:9", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:16", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:16", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:17", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:17", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:-1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:-1", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:-2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:-2", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:1000000", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:1000000", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:21", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:21", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:37", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:37", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:64", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:64", "164" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:128", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:128", "228" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:30", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "get:30", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:0", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:10", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:20", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:30", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:100", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:101", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:~", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:5", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hasv:1000000", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,2,3", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:1=10", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:~=~", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:9=90", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:1", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:~", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:9", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:1=10,2=20", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:pia:1=20", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:pia:5=50", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:pia:~=~", "~" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:cl", "done" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109, 10=110, 11=111, 12=112, 13=113, 14=114, 15=115, 16=116, 17=117, 18=118, 19=119, 20=120, 21=121, 22=122, 23=123, 24=124, 25=125, 26=126, 27=127, 28=128, 29=129, 30=130, 31=131, 32=132}" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "size", "32" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "empty", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hash", "3648" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "it", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109,10=110,11=111,12=112,13=113,14=114,15=115,16=116,17=117,18=118,19=119,20=120,21=121,22=122,23=123,24=124,25=125,26=126,27=127,28=128,29=129,30=130,31=131,32=132" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "kits", "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "vis", "101,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,122,123,124,125,126,127,128,129,130,131,132" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "es", "[1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109, 10=110, 11=111, 12=112, 13=113, 14=114, 15=115, 16=116, 17=117, 18=118, 19=119, 20=120, 21=121, 22=122, 23=123, 24=124, 25=125, 26=126, 27=127, 28=128, 29=129, 30=130, 31=131, 32=132]" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "ks", "[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32]" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "vs", "[101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132]" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "eqself", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:0", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:0", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:1", "101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:2", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:2", "102" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:3", "103" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:4", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:4", "104" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:5", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:5", "105" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:9", "109" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:16", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:16", "116" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:17", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:17", "117" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:-1", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:-1", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:-2", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:-2", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:1000000", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:1000000", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:21", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:21", "121" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:37", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:37", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:64", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:64", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:128", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:128", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "has:30", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "get:30", "130" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:0", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:10", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:20", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:30", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:100", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:101", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:9", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:~", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:5", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "hasv:1000000", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "cal:1,2", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "cal:1,9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "cal:", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "cal:1,2,3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:a:1=10", "101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:a:~=~", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:a:9=90", "109" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rm:1", "101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rm:~", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rm:9", "109" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ar:1=10,2=20", "done" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:pia:1=20", "101" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:pia:5=50", "105" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:pia:~=~", "~" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rmal:1", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ral:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32", "do:cl", "done" },
    { "new;a:5,10,15,20,25,30", "str", "{20=120, 5=105, 25=125, 10=110, 30=130, 15=115}" },
    { "new;a:5,10,15,20,25,30", "size", "6" },
    { "new;a:5,10,15,20,25,30", "empty", "false" },
    { "new;a:5,10,15,20,25,30", "hash", "696" },
    { "new;a:5,10,15,20,25,30", "it", "20=120,5=105,25=125,10=110,30=130,15=115" },
    { "new;a:5,10,15,20,25,30", "kits", "20,5,25,10,30,15" },
    { "new;a:5,10,15,20,25,30", "vis", "120,105,125,110,130,115" },
    { "new;a:5,10,15,20,25,30", "es", "[20=120, 5=105, 25=125, 10=110, 30=130, 15=115]" },
    { "new;a:5,10,15,20,25,30", "ks", "[20, 5, 25, 10, 30, 15]" },
    { "new;a:5,10,15,20,25,30", "vs", "[120, 105, 125, 110, 130, 115]" },
    { "new;a:5,10,15,20,25,30", "eqself", "true" },
    { "new;a:5,10,15,20,25,30", "has:0", "false" },
    { "new;a:5,10,15,20,25,30", "get:0", "~" },
    { "new;a:5,10,15,20,25,30", "has:1", "false" },
    { "new;a:5,10,15,20,25,30", "get:1", "~" },
    { "new;a:5,10,15,20,25,30", "has:2", "false" },
    { "new;a:5,10,15,20,25,30", "get:2", "~" },
    { "new;a:5,10,15,20,25,30", "has:3", "false" },
    { "new;a:5,10,15,20,25,30", "get:3", "~" },
    { "new;a:5,10,15,20,25,30", "has:4", "false" },
    { "new;a:5,10,15,20,25,30", "get:4", "~" },
    { "new;a:5,10,15,20,25,30", "has:5", "true" },
    { "new;a:5,10,15,20,25,30", "get:5", "105" },
    { "new;a:5,10,15,20,25,30", "has:9", "false" },
    { "new;a:5,10,15,20,25,30", "get:9", "~" },
    { "new;a:5,10,15,20,25,30", "has:16", "false" },
    { "new;a:5,10,15,20,25,30", "get:16", "~" },
    { "new;a:5,10,15,20,25,30", "has:17", "false" },
    { "new;a:5,10,15,20,25,30", "get:17", "~" },
    { "new;a:5,10,15,20,25,30", "has:-1", "false" },
    { "new;a:5,10,15,20,25,30", "get:-1", "~" },
    { "new;a:5,10,15,20,25,30", "has:-2", "false" },
    { "new;a:5,10,15,20,25,30", "get:-2", "~" },
    { "new;a:5,10,15,20,25,30", "has:1000000", "false" },
    { "new;a:5,10,15,20,25,30", "get:1000000", "~" },
    { "new;a:5,10,15,20,25,30", "has:21", "false" },
    { "new;a:5,10,15,20,25,30", "get:21", "~" },
    { "new;a:5,10,15,20,25,30", "has:37", "false" },
    { "new;a:5,10,15,20,25,30", "get:37", "~" },
    { "new;a:5,10,15,20,25,30", "has:64", "false" },
    { "new;a:5,10,15,20,25,30", "get:64", "~" },
    { "new;a:5,10,15,20,25,30", "has:128", "false" },
    { "new;a:5,10,15,20,25,30", "get:128", "~" },
    { "new;a:5,10,15,20,25,30", "has:30", "true" },
    { "new;a:5,10,15,20,25,30", "get:30", "130" },
    { "new;a:5,10,15,20,25,30", "hasv:0", "false" },
    { "new;a:5,10,15,20,25,30", "hasv:10", "false" },
    { "new;a:5,10,15,20,25,30", "hasv:20", "false" },
    { "new;a:5,10,15,20,25,30", "hasv:30", "false" },
    { "new;a:5,10,15,20,25,30", "hasv:100", "false" },
    { "new;a:5,10,15,20,25,30", "hasv:101", "false" },
    { "new;a:5,10,15,20,25,30", "hasv:9", "false" },
    { "new;a:5,10,15,20,25,30", "hasv:~", "false" },
    { "new;a:5,10,15,20,25,30", "hasv:5", "false" },
    { "new;a:5,10,15,20,25,30", "hasv:1000000", "false" },
    { "new;a:5,10,15,20,25,30", "cal:1,2", "false" },
    { "new;a:5,10,15,20,25,30", "cal:1,9", "false" },
    { "new;a:5,10,15,20,25,30", "cal:", "true" },
    { "new;a:5,10,15,20,25,30", "cal:~", "!NullPointerException" },
    { "new;a:5,10,15,20,25,30", "cal:1,2,3", "false" },
    { "new;a:5,10,15,20,25,30", "do:a:1=10", "~" },
    { "new;a:5,10,15,20,25,30", "do:a:~=~", "~" },
    { "new;a:5,10,15,20,25,30", "do:a:9=90", "~" },
    { "new;a:5,10,15,20,25,30", "do:rm:1", "~" },
    { "new;a:5,10,15,20,25,30", "do:rm:~", "~" },
    { "new;a:5,10,15,20,25,30", "do:rm:9", "~" },
    { "new;a:5,10,15,20,25,30", "do:ar:1=10,2=20", "done" },
    { "new;a:5,10,15,20,25,30", "do:ar:~", "!NullPointerException" },
    { "new;a:5,10,15,20,25,30", "do:pia:1=20", "~" },
    { "new;a:5,10,15,20,25,30", "do:pia:5=50", "105" },
    { "new;a:5,10,15,20,25,30", "do:pia:~=~", "~" },
    { "new;a:5,10,15,20,25,30", "do:rmal:1", "false" },
    { "new;a:5,10,15,20,25,30", "do:rmal:~", "!NullPointerException" },
    { "new;a:5,10,15,20,25,30", "do:ral:1", "true" },
    { "new;a:5,10,15,20,25,30", "do:ral:~", "!NullPointerException" },
    { "new;a:5,10,15,20,25,30", "do:cl", "done" },
    { "newc:1;a:1,2,3,4,5", "str", "{1=101, 2=102, 3=103, 4=104, 5=105}" },
    { "newc:1;a:1,2,3,4,5", "size", "5" },
    { "newc:1;a:1,2,3,4,5", "empty", "false" },
    { "newc:1;a:1,2,3,4,5", "hash", "516" },
    { "newc:1;a:1,2,3,4,5", "it", "1=101,2=102,3=103,4=104,5=105" },
    { "newc:1;a:1,2,3,4,5", "kits", "1,2,3,4,5" },
    { "newc:1;a:1,2,3,4,5", "vis", "101,102,103,104,105" },
    { "newc:1;a:1,2,3,4,5", "es", "[1=101, 2=102, 3=103, 4=104, 5=105]" },
    { "newc:1;a:1,2,3,4,5", "ks", "[1, 2, 3, 4, 5]" },
    { "newc:1;a:1,2,3,4,5", "vs", "[101, 102, 103, 104, 105]" },
    { "newc:1;a:1,2,3,4,5", "eqself", "true" },
    { "newc:1;a:1,2,3,4,5", "has:0", "false" },
    { "newc:1;a:1,2,3,4,5", "get:0", "~" },
    { "newc:1;a:1,2,3,4,5", "has:1", "true" },
    { "newc:1;a:1,2,3,4,5", "get:1", "101" },
    { "newc:1;a:1,2,3,4,5", "has:2", "true" },
    { "newc:1;a:1,2,3,4,5", "get:2", "102" },
    { "newc:1;a:1,2,3,4,5", "has:3", "true" },
    { "newc:1;a:1,2,3,4,5", "get:3", "103" },
    { "newc:1;a:1,2,3,4,5", "has:4", "true" },
    { "newc:1;a:1,2,3,4,5", "get:4", "104" },
    { "newc:1;a:1,2,3,4,5", "has:5", "true" },
    { "newc:1;a:1,2,3,4,5", "get:5", "105" },
    { "newc:1;a:1,2,3,4,5", "has:9", "false" },
    { "newc:1;a:1,2,3,4,5", "get:9", "~" },
    { "newc:1;a:1,2,3,4,5", "has:16", "false" },
    { "newc:1;a:1,2,3,4,5", "get:16", "~" },
    { "newc:1;a:1,2,3,4,5", "has:17", "false" },
    { "newc:1;a:1,2,3,4,5", "get:17", "~" },
    { "newc:1;a:1,2,3,4,5", "has:-1", "false" },
    { "newc:1;a:1,2,3,4,5", "get:-1", "~" },
    { "newc:1;a:1,2,3,4,5", "has:-2", "false" },
    { "newc:1;a:1,2,3,4,5", "get:-2", "~" },
    { "newc:1;a:1,2,3,4,5", "has:1000000", "false" },
    { "newc:1;a:1,2,3,4,5", "get:1000000", "~" },
    { "newc:1;a:1,2,3,4,5", "has:21", "false" },
    { "newc:1;a:1,2,3,4,5", "get:21", "~" },
    { "newc:1;a:1,2,3,4,5", "has:37", "false" },
    { "newc:1;a:1,2,3,4,5", "get:37", "~" },
    { "newc:1;a:1,2,3,4,5", "has:64", "false" },
    { "newc:1;a:1,2,3,4,5", "get:64", "~" },
    { "newc:1;a:1,2,3,4,5", "has:128", "false" },
    { "newc:1;a:1,2,3,4,5", "get:128", "~" },
    { "newc:1;a:1,2,3,4,5", "has:30", "false" },
    { "newc:1;a:1,2,3,4,5", "get:30", "~" },
    { "newc:1;a:1,2,3,4,5", "hasv:0", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:10", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:20", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:30", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:100", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:101", "true" },
    { "newc:1;a:1,2,3,4,5", "hasv:9", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:~", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:5", "false" },
    { "newc:1;a:1,2,3,4,5", "hasv:1000000", "false" },
    { "newc:1;a:1,2,3,4,5", "cal:1,2", "true" },
    { "newc:1;a:1,2,3,4,5", "cal:1,9", "false" },
    { "newc:1;a:1,2,3,4,5", "cal:", "true" },
    { "newc:1;a:1,2,3,4,5", "cal:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "cal:1,2,3", "true" },
    { "newc:1;a:1,2,3,4,5", "do:a:1=10", "101" },
    { "newc:1;a:1,2,3,4,5", "do:a:~=~", "~" },
    { "newc:1;a:1,2,3,4,5", "do:a:9=90", "~" },
    { "newc:1;a:1,2,3,4,5", "do:rm:1", "101" },
    { "newc:1;a:1,2,3,4,5", "do:rm:~", "~" },
    { "newc:1;a:1,2,3,4,5", "do:rm:9", "~" },
    { "newc:1;a:1,2,3,4,5", "do:ar:1=10,2=20", "done" },
    { "newc:1;a:1,2,3,4,5", "do:ar:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "do:pia:1=20", "101" },
    { "newc:1;a:1,2,3,4,5", "do:pia:5=50", "105" },
    { "newc:1;a:1,2,3,4,5", "do:pia:~=~", "~" },
    { "newc:1;a:1,2,3,4,5", "do:rmal:1", "false" },
    { "newc:1;a:1,2,3,4,5", "do:rmal:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "do:ral:1", "true" },
    { "newc:1;a:1,2,3,4,5", "do:ral:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "do:cl", "done" },
    { "newc:16,2;a:1,2,3", "str", "{1=101, 2=102, 3=103}" },
    { "newc:16,2;a:1,2,3", "size", "3" },
    { "newc:16,2;a:1,2,3", "empty", "false" },
    { "newc:16,2;a:1,2,3", "hash", "300" },
    { "newc:16,2;a:1,2,3", "it", "1=101,2=102,3=103" },
    { "newc:16,2;a:1,2,3", "kits", "1,2,3" },
    { "newc:16,2;a:1,2,3", "vis", "101,102,103" },
    { "newc:16,2;a:1,2,3", "es", "[1=101, 2=102, 3=103]" },
    { "newc:16,2;a:1,2,3", "ks", "[1, 2, 3]" },
    { "newc:16,2;a:1,2,3", "vs", "[101, 102, 103]" },
    { "newc:16,2;a:1,2,3", "eqself", "true" },
    { "newc:16,2;a:1,2,3", "has:0", "false" },
    { "newc:16,2;a:1,2,3", "get:0", "~" },
    { "newc:16,2;a:1,2,3", "has:1", "true" },
    { "newc:16,2;a:1,2,3", "get:1", "101" },
    { "newc:16,2;a:1,2,3", "has:2", "true" },
    { "newc:16,2;a:1,2,3", "get:2", "102" },
    { "newc:16,2;a:1,2,3", "has:3", "true" },
    { "newc:16,2;a:1,2,3", "get:3", "103" },
    { "newc:16,2;a:1,2,3", "has:4", "false" },
    { "newc:16,2;a:1,2,3", "get:4", "~" },
    { "newc:16,2;a:1,2,3", "has:5", "false" },
    { "newc:16,2;a:1,2,3", "get:5", "~" },
    { "newc:16,2;a:1,2,3", "has:9", "false" },
    { "newc:16,2;a:1,2,3", "get:9", "~" },
    { "newc:16,2;a:1,2,3", "has:16", "false" },
    { "newc:16,2;a:1,2,3", "get:16", "~" },
    { "newc:16,2;a:1,2,3", "has:17", "false" },
    { "newc:16,2;a:1,2,3", "get:17", "~" },
    { "newc:16,2;a:1,2,3", "has:-1", "false" },
    { "newc:16,2;a:1,2,3", "get:-1", "~" },
    { "newc:16,2;a:1,2,3", "has:-2", "false" },
    { "newc:16,2;a:1,2,3", "get:-2", "~" },
    { "newc:16,2;a:1,2,3", "has:1000000", "false" },
    { "newc:16,2;a:1,2,3", "get:1000000", "~" },
    { "newc:16,2;a:1,2,3", "has:21", "false" },
    { "newc:16,2;a:1,2,3", "get:21", "~" },
    { "newc:16,2;a:1,2,3", "has:37", "false" },
    { "newc:16,2;a:1,2,3", "get:37", "~" },
    { "newc:16,2;a:1,2,3", "has:64", "false" },
    { "newc:16,2;a:1,2,3", "get:64", "~" },
    { "newc:16,2;a:1,2,3", "has:128", "false" },
    { "newc:16,2;a:1,2,3", "get:128", "~" },
    { "newc:16,2;a:1,2,3", "has:30", "false" },
    { "newc:16,2;a:1,2,3", "get:30", "~" },
    { "newc:16,2;a:1,2,3", "hasv:0", "false" },
    { "newc:16,2;a:1,2,3", "hasv:10", "false" },
    { "newc:16,2;a:1,2,3", "hasv:20", "false" },
    { "newc:16,2;a:1,2,3", "hasv:30", "false" },
    { "newc:16,2;a:1,2,3", "hasv:100", "false" },
    { "newc:16,2;a:1,2,3", "hasv:101", "true" },
    { "newc:16,2;a:1,2,3", "hasv:9", "false" },
    { "newc:16,2;a:1,2,3", "hasv:~", "false" },
    { "newc:16,2;a:1,2,3", "hasv:5", "false" },
    { "newc:16,2;a:1,2,3", "hasv:1000000", "false" },
    { "newc:16,2;a:1,2,3", "cal:1,2", "true" },
    { "newc:16,2;a:1,2,3", "cal:1,9", "false" },
    { "newc:16,2;a:1,2,3", "cal:", "true" },
    { "newc:16,2;a:1,2,3", "cal:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "cal:1,2,3", "true" },
    { "newc:16,2;a:1,2,3", "do:a:1=10", "101" },
    { "newc:16,2;a:1,2,3", "do:a:~=~", "~" },
    { "newc:16,2;a:1,2,3", "do:a:9=90", "~" },
    { "newc:16,2;a:1,2,3", "do:rm:1", "101" },
    { "newc:16,2;a:1,2,3", "do:rm:~", "~" },
    { "newc:16,2;a:1,2,3", "do:rm:9", "~" },
    { "newc:16,2;a:1,2,3", "do:ar:1=10,2=20", "done" },
    { "newc:16,2;a:1,2,3", "do:ar:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "do:pia:1=20", "101" },
    { "newc:16,2;a:1,2,3", "do:pia:5=50", "~" },
    { "newc:16,2;a:1,2,3", "do:pia:~=~", "~" },
    { "newc:16,2;a:1,2,3", "do:rmal:1", "false" },
    { "newc:16,2;a:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "do:ral:1", "true" },
    { "newc:16,2;a:1,2,3", "do:ral:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "do:cl", "done" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "str", "{1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109}" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "size", "9" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "empty", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hash", "932" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "it", "1=101,2=102,3=103,4=104,5=105,6=106,7=107,8=108,9=109" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "kits", "1,2,3,4,5,6,7,8,9" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "vis", "101,102,103,104,105,106,107,108,109" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "es", "[1=101, 2=102, 3=103, 4=104, 5=105, 6=106, 7=107, 8=108, 9=109]" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "ks", "[1, 2, 3, 4, 5, 6, 7, 8, 9]" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "vs", "[101, 102, 103, 104, 105, 106, 107, 108, 109]" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "eqself", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:0", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:0", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:1", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:1", "101" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:2", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:2", "102" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:3", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:3", "103" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:4", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:4", "104" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:5", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:5", "105" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:9", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:9", "109" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:16", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:16", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:17", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:17", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:-1", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:-1", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:-2", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:-2", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:1000000", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:1000000", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:21", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:21", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:37", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:37", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:64", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:64", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:128", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:128", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:30", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "get:30", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hasv:0", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hasv:10", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hasv:20", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hasv:30", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hasv:100", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hasv:101", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hasv:9", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hasv:~", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hasv:5", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hasv:1000000", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "cal:1,2", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "cal:1,9", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "cal:", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "cal:~", "!NullPointerException" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "cal:1,2,3", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:a:1=10", "101" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:a:~=~", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:a:9=90", "109" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:rm:1", "101" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:rm:~", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:rm:9", "109" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:ar:1=10,2=20", "done" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:ar:~", "!NullPointerException" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:pia:1=20", "101" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:pia:5=50", "105" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:pia:~=~", "~" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:rmal:1", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:rmal:~", "!NullPointerException" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:ral:1", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:ral:~", "!NullPointerException" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:cl", "done" },
    { "newc:100,0.1;a:1,2,3", "str", "{1=101, 2=102, 3=103}" },
    { "newc:100,0.1;a:1,2,3", "size", "3" },
    { "newc:100,0.1;a:1,2,3", "empty", "false" },
    { "newc:100,0.1;a:1,2,3", "hash", "300" },
    { "newc:100,0.1;a:1,2,3", "it", "1=101,2=102,3=103" },
    { "newc:100,0.1;a:1,2,3", "kits", "1,2,3" },
    { "newc:100,0.1;a:1,2,3", "vis", "101,102,103" },
    { "newc:100,0.1;a:1,2,3", "es", "[1=101, 2=102, 3=103]" },
    { "newc:100,0.1;a:1,2,3", "ks", "[1, 2, 3]" },
    { "newc:100,0.1;a:1,2,3", "vs", "[101, 102, 103]" },
    { "newc:100,0.1;a:1,2,3", "eqself", "true" },
    { "newc:100,0.1;a:1,2,3", "has:0", "false" },
    { "newc:100,0.1;a:1,2,3", "get:0", "~" },
    { "newc:100,0.1;a:1,2,3", "has:1", "true" },
    { "newc:100,0.1;a:1,2,3", "get:1", "101" },
    { "newc:100,0.1;a:1,2,3", "has:2", "true" },
    { "newc:100,0.1;a:1,2,3", "get:2", "102" },
    { "newc:100,0.1;a:1,2,3", "has:3", "true" },
    { "newc:100,0.1;a:1,2,3", "get:3", "103" },
    { "newc:100,0.1;a:1,2,3", "has:4", "false" },
    { "newc:100,0.1;a:1,2,3", "get:4", "~" },
    { "newc:100,0.1;a:1,2,3", "has:5", "false" },
    { "newc:100,0.1;a:1,2,3", "get:5", "~" },
    { "newc:100,0.1;a:1,2,3", "has:9", "false" },
    { "newc:100,0.1;a:1,2,3", "get:9", "~" },
    { "newc:100,0.1;a:1,2,3", "has:16", "false" },
    { "newc:100,0.1;a:1,2,3", "get:16", "~" },
    { "newc:100,0.1;a:1,2,3", "has:17", "false" },
    { "newc:100,0.1;a:1,2,3", "get:17", "~" },
    { "newc:100,0.1;a:1,2,3", "has:-1", "false" },
    { "newc:100,0.1;a:1,2,3", "get:-1", "~" },
    { "newc:100,0.1;a:1,2,3", "has:-2", "false" },
    { "newc:100,0.1;a:1,2,3", "get:-2", "~" },
    { "newc:100,0.1;a:1,2,3", "has:1000000", "false" },
    { "newc:100,0.1;a:1,2,3", "get:1000000", "~" },
    { "newc:100,0.1;a:1,2,3", "has:21", "false" },
    { "newc:100,0.1;a:1,2,3", "get:21", "~" },
    { "newc:100,0.1;a:1,2,3", "has:37", "false" },
    { "newc:100,0.1;a:1,2,3", "get:37", "~" },
    { "newc:100,0.1;a:1,2,3", "has:64", "false" },
    { "newc:100,0.1;a:1,2,3", "get:64", "~" },
    { "newc:100,0.1;a:1,2,3", "has:128", "false" },
    { "newc:100,0.1;a:1,2,3", "get:128", "~" },
    { "newc:100,0.1;a:1,2,3", "has:30", "false" },
    { "newc:100,0.1;a:1,2,3", "get:30", "~" },
    { "newc:100,0.1;a:1,2,3", "hasv:0", "false" },
    { "newc:100,0.1;a:1,2,3", "hasv:10", "false" },
    { "newc:100,0.1;a:1,2,3", "hasv:20", "false" },
    { "newc:100,0.1;a:1,2,3", "hasv:30", "false" },
    { "newc:100,0.1;a:1,2,3", "hasv:100", "false" },
    { "newc:100,0.1;a:1,2,3", "hasv:101", "true" },
    { "newc:100,0.1;a:1,2,3", "hasv:9", "false" },
    { "newc:100,0.1;a:1,2,3", "hasv:~", "false" },
    { "newc:100,0.1;a:1,2,3", "hasv:5", "false" },
    { "newc:100,0.1;a:1,2,3", "hasv:1000000", "false" },
    { "newc:100,0.1;a:1,2,3", "cal:1,2", "true" },
    { "newc:100,0.1;a:1,2,3", "cal:1,9", "false" },
    { "newc:100,0.1;a:1,2,3", "cal:", "true" },
    { "newc:100,0.1;a:1,2,3", "cal:~", "!NullPointerException" },
    { "newc:100,0.1;a:1,2,3", "cal:1,2,3", "true" },
    { "newc:100,0.1;a:1,2,3", "do:a:1=10", "101" },
    { "newc:100,0.1;a:1,2,3", "do:a:~=~", "~" },
    { "newc:100,0.1;a:1,2,3", "do:a:9=90", "~" },
    { "newc:100,0.1;a:1,2,3", "do:rm:1", "101" },
    { "newc:100,0.1;a:1,2,3", "do:rm:~", "~" },
    { "newc:100,0.1;a:1,2,3", "do:rm:9", "~" },
    { "newc:100,0.1;a:1,2,3", "do:ar:1=10,2=20", "done" },
    { "newc:100,0.1;a:1,2,3", "do:ar:~", "!NullPointerException" },
    { "newc:100,0.1;a:1,2,3", "do:pia:1=20", "101" },
    { "newc:100,0.1;a:1,2,3", "do:pia:5=50", "~" },
    { "newc:100,0.1;a:1,2,3", "do:pia:~=~", "~" },
    { "newc:100,0.1;a:1,2,3", "do:rmal:1", "false" },
    { "newc:100,0.1;a:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "newc:100,0.1;a:1,2,3", "do:ral:1", "true" },
    { "newc:100,0.1;a:1,2,3", "do:ral:~", "!NullPointerException" },
    { "newc:100,0.1;a:1,2,3", "do:cl", "done" },
    { "new;a:-1,-2,0,1,2", "str", "{-1=99, 0=100, -2=98, 1=101, 2=102}" },
    { "new;a:-1,-2,0,1,2", "size", "5" },
    { "new;a:-1,-2,0,1,2", "empty", "false" },
    { "new;a:-1,-2,0,1,2", "hash", "100" },
    { "new;a:-1,-2,0,1,2", "it", "-1=99,0=100,-2=98,1=101,2=102" },
    { "new;a:-1,-2,0,1,2", "kits", "-1,0,-2,1,2" },
    { "new;a:-1,-2,0,1,2", "vis", "99,100,98,101,102" },
    { "new;a:-1,-2,0,1,2", "es", "[-1=99, 0=100, -2=98, 1=101, 2=102]" },
    { "new;a:-1,-2,0,1,2", "ks", "[-1, 0, -2, 1, 2]" },
    { "new;a:-1,-2,0,1,2", "vs", "[99, 100, 98, 101, 102]" },
    { "new;a:-1,-2,0,1,2", "eqself", "true" },
    { "new;a:-1,-2,0,1,2", "has:0", "true" },
    { "new;a:-1,-2,0,1,2", "get:0", "100" },
    { "new;a:-1,-2,0,1,2", "has:1", "true" },
    { "new;a:-1,-2,0,1,2", "get:1", "101" },
    { "new;a:-1,-2,0,1,2", "has:2", "true" },
    { "new;a:-1,-2,0,1,2", "get:2", "102" },
    { "new;a:-1,-2,0,1,2", "has:3", "false" },
    { "new;a:-1,-2,0,1,2", "get:3", "~" },
    { "new;a:-1,-2,0,1,2", "has:4", "false" },
    { "new;a:-1,-2,0,1,2", "get:4", "~" },
    { "new;a:-1,-2,0,1,2", "has:5", "false" },
    { "new;a:-1,-2,0,1,2", "get:5", "~" },
    { "new;a:-1,-2,0,1,2", "has:9", "false" },
    { "new;a:-1,-2,0,1,2", "get:9", "~" },
    { "new;a:-1,-2,0,1,2", "has:16", "false" },
    { "new;a:-1,-2,0,1,2", "get:16", "~" },
    { "new;a:-1,-2,0,1,2", "has:17", "false" },
    { "new;a:-1,-2,0,1,2", "get:17", "~" },
    { "new;a:-1,-2,0,1,2", "has:-1", "true" },
    { "new;a:-1,-2,0,1,2", "get:-1", "99" },
    { "new;a:-1,-2,0,1,2", "has:-2", "true" },
    { "new;a:-1,-2,0,1,2", "get:-2", "98" },
    { "new;a:-1,-2,0,1,2", "has:1000000", "false" },
    { "new;a:-1,-2,0,1,2", "get:1000000", "~" },
    { "new;a:-1,-2,0,1,2", "has:21", "false" },
    { "new;a:-1,-2,0,1,2", "get:21", "~" },
    { "new;a:-1,-2,0,1,2", "has:37", "false" },
    { "new;a:-1,-2,0,1,2", "get:37", "~" },
    { "new;a:-1,-2,0,1,2", "has:64", "false" },
    { "new;a:-1,-2,0,1,2", "get:64", "~" },
    { "new;a:-1,-2,0,1,2", "has:128", "false" },
    { "new;a:-1,-2,0,1,2", "get:128", "~" },
    { "new;a:-1,-2,0,1,2", "has:30", "false" },
    { "new;a:-1,-2,0,1,2", "get:30", "~" },
    { "new;a:-1,-2,0,1,2", "hasv:0", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:10", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:20", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:30", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:100", "true" },
    { "new;a:-1,-2,0,1,2", "hasv:101", "true" },
    { "new;a:-1,-2,0,1,2", "hasv:9", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:~", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:5", "false" },
    { "new;a:-1,-2,0,1,2", "hasv:1000000", "false" },
    { "new;a:-1,-2,0,1,2", "cal:1,2", "true" },
    { "new;a:-1,-2,0,1,2", "cal:1,9", "false" },
    { "new;a:-1,-2,0,1,2", "cal:", "true" },
    { "new;a:-1,-2,0,1,2", "cal:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "cal:1,2,3", "false" },
    { "new;a:-1,-2,0,1,2", "do:a:1=10", "101" },
    { "new;a:-1,-2,0,1,2", "do:a:~=~", "~" },
    { "new;a:-1,-2,0,1,2", "do:a:9=90", "~" },
    { "new;a:-1,-2,0,1,2", "do:rm:1", "101" },
    { "new;a:-1,-2,0,1,2", "do:rm:~", "~" },
    { "new;a:-1,-2,0,1,2", "do:rm:9", "~" },
    { "new;a:-1,-2,0,1,2", "do:ar:1=10,2=20", "done" },
    { "new;a:-1,-2,0,1,2", "do:ar:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "do:pia:1=20", "101" },
    { "new;a:-1,-2,0,1,2", "do:pia:5=50", "~" },
    { "new;a:-1,-2,0,1,2", "do:pia:~=~", "~" },
    { "new;a:-1,-2,0,1,2", "do:rmal:1", "false" },
    { "new;a:-1,-2,0,1,2", "do:rmal:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "do:ral:1", "true" },
    { "new;a:-1,-2,0,1,2", "do:ral:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "do:cl", "done" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "str", "{1=30, 2=40}" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "size", "2" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "empty", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "hash", "73" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "it", "1=30,2=40" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "kits", "1,2" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "vis", "30,40" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "es", "[1=30, 2=40]" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "ks", "[1, 2]" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "vs", "[30, 40]" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "eqself", "true" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:0", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:0", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:1", "true" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:1", "30" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:2", "true" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:2", "40" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:3", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:3", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:4", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:4", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:5", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:5", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:9", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:9", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:16", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:16", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:17", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:17", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:-1", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:-1", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:-2", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:-2", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:1000000", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:1000000", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:21", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:21", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:37", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:37", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:64", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:64", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:128", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:128", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "has:30", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "get:30", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "hasv:0", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "hasv:10", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "hasv:20", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "hasv:30", "true" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "hasv:100", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "hasv:101", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "hasv:9", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "hasv:~", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "hasv:5", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "cal:1,2", "true" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "cal:1,9", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "cal:", "true" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "cal:1,2,3", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:a:1=10", "30" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:rm:1", "30" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:rm:~", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:rm:9", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:pia:1=20", "30" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:ral:1", "true" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:1=30,2=40", "do:cl", "done" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "str", "{1=30, 2=20, 3=40}" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "size", "3" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "empty", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "hash", "96" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "it", "1=30,2=20,3=40" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "kits", "1,2,3" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "vis", "30,20,40" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "es", "[1=30, 2=20, 3=40]" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "ks", "[1, 2, 3]" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "vs", "[30, 20, 40]" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "eqself", "true" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:0", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:0", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:1", "true" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:1", "30" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:2", "true" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:2", "20" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:3", "true" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:3", "40" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:4", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:4", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:5", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:5", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:9", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:9", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:16", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:16", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:17", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:17", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:-1", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:-1", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:-2", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:-2", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:1000000", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:1000000", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:21", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:21", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:37", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:37", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:64", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:64", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:128", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:128", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "has:30", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "get:30", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "hasv:0", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "hasv:10", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "hasv:20", "true" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "hasv:30", "true" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "hasv:100", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "hasv:101", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "hasv:9", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "hasv:~", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "hasv:5", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "hasv:1000000", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "cal:1,2", "true" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "cal:1,9", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "cal:", "true" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "cal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "cal:1,2,3", "true" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:a:1=10", "30" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:a:~=~", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:a:9=90", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:rm:1", "30" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:rm:~", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:rm:9", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:ar:1=10,2=20", "done" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:ar:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:pia:1=20", "30" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:pia:5=50", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:pia:~=~", "~" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:rmal:1", "false" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:rmal:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:ral:1", "true" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:ral:~", "!NullPointerException" },
    { "new;a:1=10,2=20;ar:1=30,3=40", "do:cl", "done" },
};

static const Integer HM_ROWS_LEN = sizeof(HM_ROWS)/sizeof(HM_ROWS[0]);

TEST(HashMapTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes)
{
    for (Integer i = 0;  i < HM_ROWS_LEN;  i++) {
        AutoPtr<IHashMap> map;
        String trouble = Build(HM_ROWS[i].spec, map);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        } else if (strncmp(HM_ROWS[i].ask, "do:", 3) == 0) {
            got = DoOp(map, HM_ROWS[i].ask + 3);
            if (got.GetLength() == 0) {
                got = String("done");
            }
        } else {
            got = OneAnswer(map, HM_ROWS[i].ask);
        }
        String expected(HM_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected)) << "spec=" << HM_ROWS[i].spec
                << " ask=" << HM_ROWS[i].ask
                << " expected=" << HM_ROWS[i].answer
                << " got=" << got.string();
    }
}

/**
 * A map that says it holds pairs but hands over nowhere to read them from.
 * java's putMapEntries asks m.size() and then walks m.entrySet(), so a map
 * that answers nothing there is answered with a NullPointerException; this
 * library used to answer "done" and copy nothing.
 */
class MapWithoutAnEntrySet
    : public AbstractMap
{
public:
    COMO_INTERFACE_DECL()

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 2;
        fprintf(stderr, "STUB GetSize\n");
        return NOERROR;
    }

    ECode GetEntrySet(
        /* [out] */ AutoPtr<ISet>& entries) override
    {
        entries = nullptr;
        fprintf(stderr, "STUB GetEntrySet\n");
        return NOERROR;
    }
};

COMO_INTERFACE_IMPL_1(MapWithoutAnEntrySet, AbstractMap, IMap);

/**
 * A map that says it holds pairs but cannot hand over the place they are read
 * from: what it answers is the answer the caller gets, not "done".
 */
class MapThatCannotHandOverItsPairs
    : public AbstractMap
{
public:
    COMO_INTERFACE_DECL()

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 3;
        return NOERROR;
    }

    ECode GetEntrySet(
        /* [out] */ AutoPtr<ISet>& entries) override
    {
        entries = nullptr;
        return como::E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(MapThatCannotHandOverItsPairs, AbstractMap, IMap);

TEST(HashMapTest, AMapWithNowhereToReadItsPairsFromIsRefused)
{
    AutoPtr<IHashMap> hash;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&hash));
    AutoPtr<IMap> destination = IMap::Probe(hash);
    ASSERT_NE(nullptr, destination.Get());

    AutoPtr<MapWithoutAnEntrySet> odd = new MapWithoutAnEntrySet();
    ASSERT_NE(nullptr, odd.Get());

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            destination->PutAll(odd.Get()));
    Integer size = -1;
    EXPECT_EQ(NOERROR, destination->GetSize(size));
    EXPECT_EQ(0, size) << "nothing was copied";

    // Nor is a table made out of one.
    AutoPtr<IHashMap> made;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CHashMap::New(odd.Get(), IID_IHashMap, (IInterface**)&made));
    EXPECT_EQ(nullptr, made.Get());

    // And what a map answers when it cannot hand its pairs over is the answer
    // the caller gets, not "done".
    AutoPtr<MapThatCannotHandOverItsPairs> refused = new MapThatCannotHandOverItsPairs();
    ASSERT_NE(nullptr, refused.Get());
    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION,
            destination->PutAll(refused.Get()));
    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION,
            CHashMap::New(refused.Get(), IID_IHashMap, (IInterface**)&made));
}

/**
 * What the base class itself does with a map that hands over nothing: every
 * walk of it asks this library for the pairs and finds nothing there, which is
 * a NullPointerException in java - followed into, it was a segmentation fault.
 */
TEST(HashMapTest, WhatTheBaseClassDoesWithAMapThatHandsOverNothing)
{
    AutoPtr<MapWithoutAnEntrySet> odd = new MapWithoutAnEntrySet();
    ASSERT_NE(nullptr, odd.Get());

    AutoPtr<IHashMap> hash;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&hash));
    AutoPtr<IMap> other = IMap::Probe(hash);
    ASSERT_NE(nullptr, other.Get());

    AutoPtr<IObject> object = IObject::Probe((IInterface*)(IMap*)odd.Get());
    ASSERT_NE(nullptr, object.Get());
    Long hashCode = 0;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, object->GetHashCode(hashCode));

    String text;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, object->ToString(text));

    Boolean answer = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            odd->ContainsKey(nullptr, answer));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            odd->ContainsValue(nullptr, answer));

    AutoPtr<IInterface> value;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, odd->Get(nullptr, value));

    // A table of nothing put in is nothing to put in, and one that holds
    // another count is not equal without walking anything: both are answered
    // without reading the pairs.
    Boolean same = true;
    EXPECT_EQ(NOERROR, odd->Equals(other, same));
    EXPECT_FALSE(same);
    EXPECT_EQ(NOERROR, odd->PutAll(other));

    // Once the counts agree the pairs have to be read, and there are none to
    // read: that is where the refusal is.
    AutoPtr<IHashMap> twin;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&twin));
    EXPECT_EQ(NOERROR, twin->Put(BoxString(String("one")), BoxInt(1)));
    EXPECT_EQ(NOERROR, twin->Put(BoxString(String("two")), BoxInt(2)));
    AutoPtr<IMap> twoPairs = IMap::Probe(twin);
    ASSERT_NE(nullptr, twoPairs.Get());
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, odd->Equals(twoPairs, same));

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, odd->Clear());
}

//---- B195: what the text of a whole map is built from ---------------------
//
// java's Map.hashCode() adds up the hash of every entry, and an entry's hash
// is the key's hash turned against the value's hash. The integers here hash
// to themselves, so two pairs stand for an arithmetical answer the test can
// spell out.
TEST(HashMapTest, MapHashCodeIsTheSumOfTheEntryHashes)
{
    AutoPtr<IHashMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&map));
    AutoPtr<IInterface> k1 = CoreUtils::Box(1);
    AutoPtr<IInterface> v1 = CoreUtils::Box(10);
    AutoPtr<IInterface> k2 = CoreUtils::Box(2);
    AutoPtr<IInterface> v2 = CoreUtils::Box(20);
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(k1.Get(), v1.Get(), &gone));
    ASSERT_EQ(NOERROR, map->Put(k2.Get(), v2.Get(), &gone));

    Long hash = -1;
    ASSERT_EQ(NOERROR, map->GetHashCode(hash));
    // (1 ^ 10) + (2 ^ 20) = 11 + 22
    EXPECT_EQ(33L, hash);
}

//---- B202: what the named value's own equals refuses comes out of the ask --
//
// containsValue asks the value the caller names with its own equals, and
// what it refuses comes out of the ask. The value here is one that refuses
// on purpose.

namespace {

/** A list value whose equals refuses, whatever it is asked about. */
class RefusingValue202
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

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [out] */ AutoPtr<como::util::IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<como::util::IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_2(RefusingValue202, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(HashMapTest, WhatTheNamedValueRefusesComesOutOfContainsValue)
{
    AutoPtr<IHashMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&map));
    AutoPtr<IInterface> k = CoreUtils::Box(1);
    AutoPtr<IInterface> in = static_cast<IInterface*>(
            static_cast<como::util::IList*>(new RefusingValue202()));
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(k.Get(), in.Get(), &gone));

    AutoPtr<IInterface> named = static_cast<IInterface*>(
            static_cast<como::util::IList*>(new RefusingValue202()));
    Boolean there = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            map->ContainsValue(named.Get(), there));
}

//---- B203: what a key refuses, and what a chain loses ----------------------
//
// Two asks here. One: the map asks each key's own equals when it looks one
// up, and what it refuses comes out of the ask. Two: when several keys land
// in one bucket, the walk down the chain has to keep hold of the link before
// the one taken out, or the rest of the chain is cut off the map.

namespace {

/**
 * A key whose hash is always the same (so every one of these lands in one
 * bucket) and whose equals is strict: two of these are the same only when
 * their texts are.
 */
class StableKey203
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    StableKey203(
        /* [in] */ const char* text)
        : mText(text) {}

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        hash = 1;
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        StableKey203* that = (StableKey203*)como::util::IList::Probe(obj);
        if (nullptr == that) {
            result = false;
            return NOERROR;
        }
        result = mText.Equals(that->mText);
        return NOERROR;
    }

    ECode ToString(
        /* [out] */ String& desc) override
    {
        desc = mText;
        return NOERROR;
    }

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [out] */ AutoPtr<como::util::IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<como::util::IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }

private:
    String mText;
};

COMO_INTERFACE_IMPL_2(StableKey203, como::util::AbstractList, IList,
        IIterable);

static AutoPtr<IInterface> NewStableKey203(
    /* [in] */ const char* text)
{
    return static_cast<IInterface*>(static_cast<como::util::IList*>(
            new StableKey203(text)));
}

/** A key whose equals refuses, whatever it is asked about. */
class RefusingKey203
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        hash = 1;
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode GetIterator(
        /* [out] */ AutoPtr<IIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [out] */ AutoPtr<como::util::IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<como::util::IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 0;
        return NOERROR;
    }

    ECode Get(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IInterface>& element) override
    {
        return como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_2(RefusingKey203, como::util::AbstractList, IList,
        IIterable);

}  // namespace

TEST(HashMapTest, WhatTheKeysOwnEqualsRefusesComesOutOfGet)
{
    AutoPtr<IHashMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&map));
    AutoPtr<IInterface> key = NewStableKey203("one");
    AutoPtr<IInterface> in = static_cast<IInterface*>(
            static_cast<como::util::IList*>(new RefusingKey203()));
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(key.Get(), in.Get(), &gone));

    AutoPtr<IInterface> asker = static_cast<IInterface*>(
            static_cast<como::util::IList*>(new RefusingKey203()));
    AutoPtr<IInterface> out;
    out = nullptr;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            map->Get(asker.Get(), out));
}

TEST(HashMapTest, TakingTheMiddleOfAChainKeepsTheRest)
{
    AutoPtr<IHashMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&map));
    AutoPtr<IInterface> ka = NewStableKey203("a");
    AutoPtr<IInterface> kb = NewStableKey203("b");
    AutoPtr<IInterface> kc = NewStableKey203("c");
    AutoPtr<IInterface> va = CoreUtils::Box(1);
    AutoPtr<IInterface> vb = CoreUtils::Box(2);
    AutoPtr<IInterface> vc = CoreUtils::Box(3);
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, map->Put(ka.Get(), va.Get(), &gone));
    ASSERT_EQ(NOERROR, map->Put(kb.Get(), vb.Get(), &gone));
    ASSERT_EQ(NOERROR, map->Put(kc.Get(), vc.Get(), &gone));

    // c stands two links behind a: taking the tail out walks the chain with
    // the head held as the link before it, and the walk has to keep step - or
    // the link before c still points at it, and b is cut off the map with it.
    EXPECT_EQ(NOERROR, map->Remove(kc.Get(), &gone));

    Integer size = -1;
    ASSERT_EQ(NOERROR, IMap::Probe(map.Get())->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> found;
    ASSERT_EQ(NOERROR, map->Get(ka.Get(), found));
    EXPECT_NE(nullptr, found.Get()) << "a survives";
    ASSERT_EQ(NOERROR, map->Get(kb.Get(), found));
    EXPECT_NE(nullptr, found.Get()) << "b survives the tail taken out";
}

//---- B205: what the key refuses in a treeified bucket ----------------------
//
// Eight keys of one hash turn a bin into a tree, and the walk down the tree
// asks each key's own equals just the same - what it refuses comes out of
// the ask.

TEST(HashMapTest, WhatTheKeysOwnEqualsRefusesComesOutOfATreeifiedBucket)
{
    AutoPtr<IHashMap> map;
    ASSERT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&map));
    AutoPtr<IInterface> gone;
    // A bin only turns into a tree once the table itself holds
    // MIN_TREEIFY_CAPACITY (64) slots: the filler keys below bring the table
    // up to that, so the eight keys of one hash really do treeify.
    for (Integer i = 0; i < 64; i++) {
        AutoPtr<IInterface> fillerKey = CoreUtils::Box(1000 + i);
        AutoPtr<IInterface> fillerValue = CoreUtils::Box(i);
        ASSERT_EQ(NOERROR, map->Put(fillerKey.Get(), fillerValue.Get(), &gone));
    }
    // Nine keys of one hash: the bin holds eight before the ninth tips it
    // into a tree (TREEIFY_THRESHOLD is the length the chain reaches).
    for (Integer i = 0; i < 9; i++) {
        String text = "k" + String::ValueOf(i);
        AutoPtr<IInterface> key = static_cast<IInterface*>(
                static_cast<como::util::IList*>(new StableKey203(text.string())));
        AutoPtr<IInterface> value = CoreUtils::Box(i);
        ASSERT_EQ(NOERROR, map->Put(key.Get(), value.Get(), &gone));
    }

    AutoPtr<IInterface> asker = static_cast<IInterface*>(
            static_cast<como::util::IList*>(new RefusingKey203()));
    AutoPtr<IInterface> out;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            map->Get(asker.Get(), out));
}

/**
 * How many references an object has, read without leaving one of its own:
 * AddRef answers the count after the one it takes, and the Release that
 * follows puts that one back.
 */
static Integer ReferencesTo(
    /* [in] */ IInterface* object)
{
    Integer taken = object->AddRef();
    object->Release();
    return taken - 1;
}

//---- The views a table answers do not keep it alive ------------------------
//
// A view holds the table it is a view of, so that a caller may keep the view
// after letting the table go. The table must not hold the view back: the two
// references would close a cycle that no count can break, and the table and
// everything in it would never be destroyed. While somebody holds the view,
// asking twice still answers that one.

TEST(HashMapTest, AViewHoldsTheTableButTheTableDoesNotHoldTheView)
{
    AutoPtr<IHashMap> map = NewHashMap();
    ASSERT_NE(nullptr, map.Get());
    EXPECT_EQ(NOERROR, map->Put(BoxInt(1), BoxInt(2)));

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());
    // The caller's reference and the view's.
    EXPECT_EQ(2, ReferencesTo(map.Get()));

    // While it is held, the same view is answered again.
    AutoPtr<ISet> again;
    EXPECT_EQ(NOERROR, map->GetKeySet(again));
    EXPECT_EQ((IInterface*)keys.Get(), (IInterface*)again.Get());

    // Letting the views go lets the table go with them.
    keys = nullptr;
    again = nullptr;
    EXPECT_EQ(1, ReferencesTo(map.Get()));
}
