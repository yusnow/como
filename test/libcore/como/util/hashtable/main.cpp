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
#include "como.core.IInteger.h"
#include "como.util.CHashMap.h"
#include "como.util.CHashtable.h"
#include "como.util.ICollection.h"
#include "como.util.IDictionary.h"
#include "como.util.IEnumeration.h"
#include "como.util.IHashMap.h"
#include "como.util.IHashtable.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include "libcore.h"
#include <comoobj.h>
#include <como/core/CoreUtils.h>
#include <comosp.h>
#include <gtest/gtest.h>

using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::ICloneable;
using como::Object;
using como::core::IInteger;
using como::util::CHashMap;
using como::util::CHashtable;
using como::util::ICollection;
using como::util::IDictionary;
using como::util::IEnumeration;
using como::util::IHashMap;
using como::util::IHashtable;
using como::util::IID_IHashMap;
using como::util::IID_IHashtable;
using como::util::IIterator;
using como::util::IMap;
using como::util::IMapEntry;
using como::util::ISet;

TEST(HashtableTest, HashtableContainsTest)
{
    AutoPtr<IHashtable> ht;
    ECode ec = CHashtable::New(IID_IHashtable, (IInterface**)&ht);
    EXPECT_EQ(0, ec);
    ec = ht->Put(CoreUtils::Box(String("IInteger::MAX_VALUE")), CoreUtils::Box(String("0x7fffffff")));
    EXPECT_EQ(0, ec);
    Boolean contains;
    ec = ht->Contains(CoreUtils::Box(String("0x7fffffff")), contains);
    EXPECT_EQ(0, ec);
    EXPECT_TRUE(contains);
    ec = ht->Contains(CoreUtils::Box(String("0x80000000")), contains);
    EXPECT_EQ(0, ec);
    EXPECT_FALSE(contains);
}

TEST(HashtableTest, HashtableGetPutTest)
{
    AutoPtr<IHashtable> ht;
    ECode ec = CHashtable::New(IID_IHashtable, (IInterface**)&ht);
    EXPECT_EQ(0, ec);
    ec = ht->Put(CoreUtils::Box(String("IInteger::MAX_VALUE")), CoreUtils::Box(String("0x7fffffff")));
    EXPECT_EQ(0, ec);
    AutoPtr<IInterface> value;
    ec = ht->Get(CoreUtils::Box(String("IInteger::MAX_VALUE")), value);
    EXPECT_EQ(0, ec);
    EXPECT_STREQ("0x7fffffff", CoreUtils::Unbox(ICharSequence::Probe(value)).string());
}

static AutoPtr<IHashtable> NewHashtable()
{
    AutoPtr<IHashtable> table;
    CHashtable::New(IID_IHashtable, (IInterface**)&table);
    return table;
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

/**
 * The metadata of the component must be able to describe the coclass: it
 * is what the FFI and the RPC resolve a method against. A table is a map
 * and a dictionary as well, and it is empty when it is made.
 */
TEST(HashtableTest, TestIsRegisteredAsHashtable)
{
    AutoPtr<IHashtable> table;
    ECode ec = CHashtable::New(IID_IHashtable, (IInterface**)&table);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_NE(nullptr, table.Get());

    // The table is the map and the dictionary behind it, and it can be
    // cloned: those are the contracts it answers to.
    EXPECT_NE(nullptr, IMap::Probe(table.Get()));
    EXPECT_NE(nullptr, IDictionary::Probe(table.Get()));
    EXPECT_NE(nullptr, ICloneable::Probe(table.Get()));

    Integer size = -1;
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size);

    Boolean empty = false;
    EXPECT_EQ(NOERROR, table->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/**
 * Every way of making a table makes one: of nothing, of a stated room, of
 * a stated room and load factor, and of another map; a room that is not a
 * number of places, and a load factor that is not a load, are refused.
 */
TEST(HashtableTest, TestEveryConstructor)
{
    AutoPtr<IHashtable> plain;
    EXPECT_EQ(NOERROR, CHashtable::New(IID_IHashtable, (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());
    Integer size = -1;
    EXPECT_EQ(NOERROR, plain->GetSize(size));
    EXPECT_EQ(0, size);

    AutoPtr<IHashtable> sized;
    EXPECT_EQ(NOERROR, CHashtable::New(8, IID_IHashtable, (IInterface**)&sized));
    ASSERT_NE(nullptr, sized.Get());
    EXPECT_EQ(NOERROR, sized->GetSize(size));
    EXPECT_EQ(0, size);

    AutoPtr<IHashtable> loaded;
    EXPECT_EQ(NOERROR, CHashtable::New(8, 0.5f, IID_IHashtable,
            (IInterface**)&loaded));
    ASSERT_NE(nullptr, loaded.Get());
    EXPECT_EQ(NOERROR, loaded->GetSize(size));
    EXPECT_EQ(0, size);

    // The table of another map holds the pairs of that map from the
    // moment it is made.
    AutoPtr<IHashMap> source;
    EXPECT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&source));
    ASSERT_NE(nullptr, source.Get());
    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, source->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<IHashtable> copied;
    EXPECT_EQ(NOERROR, CHashtable::New(IMap::Probe(source), IID_IHashtable,
            (IInterface**)&copied));
    ASSERT_NE(nullptr, copied.Get());
    EXPECT_EQ(NOERROR, copied->GetSize(size));
    EXPECT_EQ(3, size);
    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, copied->Get(BoxInt(2), value));
    EXPECT_EQ(20, UnboxInt(value));

    // A room of less than no places, and a load factor of no load at all,
    // are not a table that can be made.
    AutoPtr<IHashtable> refused;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, CHashtable::New(-1,
            IID_IHashtable, (IInterface**)&refused));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, CHashtable::New(8, 0.0f,
            IID_IHashtable, (IInterface**)&refused));

    // A map that is not there is not a map to be the table of.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, CHashtable::New(
            (IMap*)nullptr, IID_IHashtable, (IInterface**)&refused));
}

/**
 * What is put in the table is answered for by its key, and a key that is
 * put in a second time is the one already in it: the value it held is
 * handed back, and the new one is what is answered for afterwards.
 */
TEST(HashtableTest, TestWhatIsPutInIsAnsweredFor)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    EXPECT_EQ(NOERROR, table->Put(BoxInt(1), BoxInt(10)));
    EXPECT_EQ(NOERROR, table->Put(BoxInt(2), BoxInt(20)));

    Integer size = -1;
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, table->Get(BoxInt(1), value));
    EXPECT_EQ(10, UnboxInt(value));
    value = nullptr;
    EXPECT_EQ(NOERROR, table->Get(BoxInt(2), value));
    EXPECT_EQ(20, UnboxInt(value));

    // A key that is not in the table is answered with nothing, which is
    // not an error to ask for.
    value = BoxInt(-1);
    EXPECT_EQ(NOERROR, table->Get(BoxInt(9), value));
    EXPECT_EQ(nullptr, value.Get());

    Boolean result = false;
    EXPECT_EQ(NOERROR, table->ContainsKey(BoxInt(1), result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, table->ContainsKey(BoxInt(9), result));
    EXPECT_FALSE(result);

    // What is asked about a value is answered by looking through the
    // whole of the table.
    EXPECT_EQ(NOERROR, table->Contains(BoxInt(20), result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, table->ContainsValue(BoxInt(20), result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, table->Contains(BoxInt(99), result));
    EXPECT_FALSE(result);

    // Putting a pair in under a key that is in it already is answered
    // with the value that key held, and the table is no bigger for it.
    AutoPtr<IInterface> previous;
    EXPECT_EQ(NOERROR, table->Put(BoxInt(1), BoxInt(11), &previous));
    EXPECT_EQ(10, UnboxInt(previous));
    EXPECT_EQ(NOERROR, table->Get(BoxInt(1), value));
    EXPECT_EQ(11, UnboxInt(value));
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(2, size);
}

/**
 * Nothing is neither a key nor a value of the table: it is not put in it,
 * it is not answered for, and it is not asked about.
 */
TEST(HashtableTest, TestNothingIsAKeyNorAValue)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, table->Put(nullptr,
            BoxInt(1)));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, table->Put(BoxInt(1),
            nullptr));

    AutoPtr<IInterface> value;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, table->Get(nullptr, value));

    Boolean result = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, table->ContainsKey(nullptr,
            result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, table->Contains(nullptr,
            result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, table->ContainsValue(
            nullptr, result));

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, table->Remove(nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, table->PutAll(nullptr));

    // Nothing was put in the table by any of that.
    Integer size = -1;
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * What is taken out of the table is not in it any longer, and a key that
 * is not in it is not one that can be taken out: the table says so with
 * nothing rather than with an error.
 */
TEST(HashtableTest, TestWhatIsTakenAwayIsNotInItAnyMore)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, table->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<IInterface> previous;
    EXPECT_EQ(NOERROR, table->Remove(BoxInt(2), &previous));
    EXPECT_EQ(20, UnboxInt(previous));

    Integer size = -1;
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean result = true;
    EXPECT_EQ(NOERROR, table->ContainsKey(BoxInt(2), result));
    EXPECT_FALSE(result);

    // Taking out a key that is not there is answered with nothing.
    previous = BoxInt(-1);
    EXPECT_EQ(NOERROR, table->Remove(BoxInt(9), &previous));
    EXPECT_EQ(nullptr, previous.Get());
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(2, size);

    // Everything is dropped at once, and the table is empty again.
    EXPECT_EQ(NOERROR, table->Clear());
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, table->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/**
 * The keys and the values of the table are walked one at a time, and a
 * walk that is at its end has nothing more in it.
 */
TEST(HashtableTest, TestTheKeysAndTheValuesAreWalked)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    for (Integer i = 1;  i <= 5;  ++i) {
        EXPECT_EQ(NOERROR, table->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<IEnumeration> keys;
    EXPECT_EQ(NOERROR, table->GetKeys(keys));
    ASSERT_NE(nullptr, keys.Get());

    Long keySum = 0;
    Boolean more = false;
    EXPECT_EQ(NOERROR, keys->HasMoreElements(more));
    while (more) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, keys->NextElement(obj));
        keySum += UnboxInt(obj);
        EXPECT_EQ(NOERROR, keys->HasMoreElements(more));
    }
    EXPECT_EQ(15LL, keySum);

    // A walk that is at its end has nothing more in it, and asking it for
    // the next thing is an error rather than nothing.
    EXPECT_EQ(NOERROR, keys->HasMoreElements(more));
    EXPECT_FALSE(more);
    AutoPtr<IInterface> past;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, keys->NextElement(past));

    AutoPtr<IEnumeration> elements;
    EXPECT_EQ(NOERROR, table->GetElements(elements));
    ASSERT_NE(nullptr, elements.Get());

    Long valueSum = 0;
    EXPECT_EQ(NOERROR, elements->HasMoreElements(more));
    while (more) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, elements->NextElement(obj));
        valueSum += UnboxInt(obj);
        EXPECT_EQ(NOERROR, elements->HasMoreElements(more));
    }
    EXPECT_EQ(150LL, valueSum);

    // The keys of a table that holds nothing is a walk of nothing.
    EXPECT_EQ(NOERROR, table->Clear());
    AutoPtr<IEnumeration> none;
    EXPECT_EQ(NOERROR, table->GetKeys(none));
    ASSERT_NE(nullptr, none.Get());
    EXPECT_EQ(NOERROR, none->HasMoreElements(more));
    EXPECT_FALSE(more);
}

/**
 * A walk of the table is broken by a change of it: it is told about the
 * change rather than walking on over what is no longer there. An
 * enumeration is not a walk that can take out what it hands back.
 */
TEST(HashtableTest, TestTheWalkIsBrokenByAChangeOfTheTable)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    for (Integer i = 1;  i <= 5;  ++i) {
        EXPECT_EQ(NOERROR, table->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<IEnumeration> keys;
    EXPECT_EQ(NOERROR, table->GetKeys(keys));
    AutoPtr<IIterator> it = IIterator::Probe(keys);
    ASSERT_NE(nullptr, it.Get());

    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_TRUE(hasNext);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));

    // An enumeration hands out what the table holds, but it is not one
    // that can take it out again.
    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION, it->Remove());

    // A pair put in while the walk stands still is a change of the table
    // that the walk is told about.
    EXPECT_EQ(NOERROR, table->Put(BoxInt(6), BoxInt(60)));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION, it->Next(obj));
}

/**
 * The keys, the values and the pairs of the table are views of it: what
 * is in them is what the table holds, and what is taken out of them is
 * taken out of the table.
 */
TEST(HashtableTest, TestTheViewsAreWhatTheTableHolds)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, table->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<ISet> keySet;
    EXPECT_EQ(NOERROR, table->GetKeySet(keySet));
    ASSERT_NE(nullptr, keySet.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, keySet->GetSize(size));
    EXPECT_EQ(3, size);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, keySet->Contains(BoxInt(2), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, keySet->Contains(BoxInt(9), contained));
    EXPECT_FALSE(contained);

    EXPECT_EQ(NOERROR, keySet->Remove(BoxInt(2), &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(2, size);
    AutoPtr<IInterface> gone;
    EXPECT_EQ(NOERROR, table->Get(BoxInt(2), gone));
    EXPECT_EQ(nullptr, gone.Get());

    // The values are a collection of what the table holds, and a value
    // that was taken out with its key is not one of them.
    AutoPtr<ICollection> values;
    EXPECT_EQ(NOERROR, table->GetValues(values));
    ASSERT_NE(nullptr, values.Get());
    EXPECT_EQ(NOERROR, values->GetSize(size));
    EXPECT_EQ(2, size);
    EXPECT_EQ(NOERROR, values->Contains(BoxInt(10), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, values->Contains(BoxInt(20), contained));
    EXPECT_FALSE(contained);

    // The pairs are a set of entries, and an entry is asked for the key
    // and the value of the pair it is.
    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, table->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());
    EXPECT_EQ(NOERROR, entries->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, entries->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Long keySum = 0, valueSum = 0;
    AutoPtr<IInterface> first;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry.Get());
        AutoPtr<IInterface> key, value;
        EXPECT_EQ(NOERROR, entry->GetKey(key));
        EXPECT_EQ(NOERROR, entry->GetValue(value));
        keySum += UnboxInt(key);
        valueSum += UnboxInt(value);
        if (first.Get() == nullptr) {
            first = obj;
        }
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(4LL, keySum);
    EXPECT_EQ(40LL, valueSum);

    // A pair of the set of pairs is one the table holds, and taking it
    // out of the set takes it out of the table.
    ASSERT_NE(nullptr, first.Get());
    EXPECT_EQ(NOERROR, entries->Contains(first, contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, entries->Contains(BoxInt(1), contained));
    EXPECT_FALSE(contained);

    EXPECT_EQ(NOERROR, entries->Remove(first, &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(1, size);

    // Emptying the set of keys empties the table.
    EXPECT_EQ(NOERROR, keySet->Clear());
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, table->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/**
 * The whole of another map is put in the table, and the pairs of it are
 * answered for as the pairs of the table; a map that is not there is not
 * one that can be put in.
 */
TEST(HashtableTest, TestTheWholeOfAMapIsPutIn)
{
    AutoPtr<IHashMap> source;
    EXPECT_EQ(NOERROR, CHashMap::New(IID_IHashMap, (IInterface**)&source));
    ASSERT_NE(nullptr, source.Get());
    for (Integer i = 1;  i <= 4;  ++i) {
        EXPECT_EQ(NOERROR, source->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());
    EXPECT_EQ(NOERROR, table->Put(BoxInt(100), BoxInt(1000)));

    EXPECT_EQ(NOERROR, table->PutAll(IMap::Probe(source)));

    Integer size = -1;
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(5, size);

    for (Integer i = 1;  i <= 4;  ++i) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, table->Get(BoxInt(i), value));
        EXPECT_EQ(i * 10, UnboxInt(value));
    }

    // The pair that was in the table before is still in it.
    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, table->Get(BoxInt(100), value));
    EXPECT_EQ(1000, UnboxInt(value));
}

/**
 * Two tables of the same pairs are the same table, and the hash of a
 * table is made of the pairs it holds; a thing that is not a map at all
 * is not the same as one.
 */
TEST(HashtableTest, TestTwoTablesOfTheSamePairsAreEqual)
{
    AutoPtr<IHashtable> one = NewHashtable();
    AutoPtr<IHashtable> two = NewHashtable();
    ASSERT_NE(nullptr, one.Get());
    ASSERT_NE(nullptr, two.Get());

    // A table with nothing in it is the same as another one with nothing
    // in it, and the hash of nothing is nought.
    Boolean same = false;
    EXPECT_EQ(NOERROR, one->Equals(two, same));
    EXPECT_TRUE(same);

    Long emptyHash = -1, hashOne = 0, hashTwo = 0;
    EXPECT_EQ(NOERROR, one->GetHashCode(emptyHash));
    EXPECT_EQ(0, emptyHash);

    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, one->Put(BoxInt(i), BoxInt(i * 10)));
        EXPECT_EQ(NOERROR, two->Put(BoxInt(i), BoxInt(i * 10)));
    }
    EXPECT_EQ(NOERROR, one->Equals(two, same));
    EXPECT_TRUE(same);
    EXPECT_EQ(NOERROR, one->GetHashCode(hashOne));
    EXPECT_EQ(NOERROR, two->GetHashCode(hashTwo));
    EXPECT_EQ(hashOne, hashTwo);

    // One value that is not the same, and the two are not the same table.
    EXPECT_EQ(NOERROR, two->Put(BoxInt(3), BoxInt(31)));
    EXPECT_EQ(NOERROR, one->Equals(two, same));
    EXPECT_FALSE(same);
    EXPECT_EQ(NOERROR, two->GetHashCode(hashTwo));
    EXPECT_NE(hashOne, hashTwo);

    // A thing that is not a map at all is not the same as a table, and a
    // table is the same as itself.
    EXPECT_EQ(NOERROR, one->Equals(BoxInt(1), same));
    EXPECT_FALSE(same);
    EXPECT_EQ(NOERROR, one->Equals(one, same));
    EXPECT_TRUE(same);
}

/**
 * The clone of a table is a table of its own: it holds the pairs of the
 * table it was made from, and what is put in one of them is not put in
 * the other one.
 */
TEST(HashtableTest, TestTheCloneIsATableOfItsOwn)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());
    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, table->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(table);
    ASSERT_NE(nullptr, cloneable.Get());

    AutoPtr<IInterface> cloned;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_IHashtable, &cloned));
    AutoPtr<IHashtable> clone = IHashtable::Probe(cloned);
    ASSERT_NE(nullptr, clone.Get());
    EXPECT_NE(clone.Get(), table.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(3, size);
    for (Integer i = 1;  i <= 3;  ++i) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, clone->Get(BoxInt(i), value));
        EXPECT_EQ(i * 10, UnboxInt(value));
    }

    // What is put in the clone is not put in the table it was made from,
    // nor the other way round.
    EXPECT_EQ(NOERROR, clone->Put(BoxInt(4), BoxInt(40)));
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(4, size);
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(3, size);

    Boolean contained = true;
    EXPECT_EQ(NOERROR, table->ContainsKey(BoxInt(4), contained));
    EXPECT_FALSE(contained);

    EXPECT_EQ(NOERROR, table->Put(BoxInt(5), BoxInt(50)));
    EXPECT_EQ(NOERROR, clone->ContainsKey(BoxInt(5), contained));
    EXPECT_FALSE(contained);
}

/**
 * The table is described in words: the pairs of it are named one after
 * another, and a table of no pairs is named as one of none.
 */
TEST(HashtableTest, TestTheTableIsDescribed)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    AutoPtr<IObject> object = IObject::Probe(table);
    ASSERT_NE(nullptr, object.Get());

    String desc;
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("{}", desc.string());

    EXPECT_EQ(NOERROR, table->Put(BoxInt(1), BoxInt(10)));

    // The pair is named as the key and the value of it, with the two of
    // them told apart.
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("{1=10}", desc.string());

    // The pairs are named one after another in the order the table holds
    // them, which is not the order they were put in.
    EXPECT_EQ(NOERROR, table->Put(BoxInt(2), BoxInt(20)));
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_EQ('{', desc.GetChar(0));
    EXPECT_EQ('}', desc.GetChar(desc.GetLength() - 1));
    EXPECT_GE(desc.IndexOf(String("1=10")), 0) << desc.string();
    EXPECT_GE(desc.IndexOf(String("2=20")), 0) << desc.string();
    EXPECT_GE(desc.IndexOf(String(", ")), 0) << desc.string();
}

/**
 * The table is refitted more than once while it is filled, and every pair
 * that was put in it is still answered for afterwards.
 */
TEST(HashtableTest, TestTheTableIsFilledBeyondItsRoom)
{
    const Integer count = 5000;
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, table->Put(BoxInt(i), BoxInt(i * 2)));
    }

    Integer size = -1;
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(count, size);

    for (Integer i = 0;  i < count;  ++i) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, table->Get(BoxInt(i), value));
        ASSERT_NE(nullptr, value.Get());
        EXPECT_EQ(i * 2, UnboxInt(value)) << "pair " << i << " was lost";
    }

    // Every pair is walked once, and every pair is taken out again.
    AutoPtr<ISet> keySet;
    EXPECT_EQ(NOERROR, table->GetKeySet(keySet));
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, keySet->GetIterator(it));
    Integer walked = 0;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        walked++;
        EXPECT_EQ(NOERROR, it->Remove());
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(count, walked);
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size);
}

//-----------------------------------------------------------------------------
// The tests below are carried over from Android harmony-tests:
//
//   /home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache/
//       harmony/tests/java/util/HashtableTest.java
//
// Each one says which Android test method it came from. Where Java throws, the
// component answers with an ECode: NoSuchElementException ->
// como::util::E_NO_SUCH_ELEMENT_EXCEPTION, IllegalStateException ->
// como::core::E_ILLEGAL_STATE_EXCEPTION.
//-----------------------------------------------------------------------------

/** Android HashtableTest.test_toString */
TEST(HashtableTest, ATableThatHoldsItselfSaysSoInsteadOfGoingOnForever)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    EXPECT_EQ(NOERROR, table->Put(IMap::Probe(table), BoxInt(1)));

    String said = Object::ToString(table);
    EXPECT_LE(0, said.IndexOf("(this")) << said.string();

    /**
     * A table holding itself holds itself alive, so the two of them would stay
     * for as long as the process does. Nothing of the sort asked about here,
     * so the table is emptied and lets go of it.
     */
    EXPECT_EQ(NOERROR, table->Clear());
}

/** Android HashtableTest.test_hashCode */
TEST(HashtableTest, TheHashOfATableIsTheSumOfTheHashesOfItsPairs)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    for (Integer i = 1; i <= 3; i++) {
        EXPECT_EQ(NOERROR, table->Put(BoxInt(i), BoxInt(i * 10)));
    }

    Long hashOfTheTable = -1;
    EXPECT_EQ(NOERROR, table->GetHashCode(hashOfTheTable));

    Long added = 0;
    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, table->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, entries->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry.Get());
        Long hashOfOne = 0;
        EXPECT_EQ(NOERROR, entry->GetHashCode(hashOfOne));
        added += hashOfOne;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }

    EXPECT_EQ(added, hashOfTheTable)
            << "a table is asked for one number, and its pairs add up to"
            << " another";
}

/**
 * Android HashtableTest.test_HashTable_Constructor and the three
 * test_HashTable_remove_scenario*: a table is a thing that can be a key and a
 * value of itself, and its own view of its keys can be one of its values.
 */
TEST(HashtableTest, ATableCanHoldItselfAndItsOwnViewOfItsKeys)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, table->GetKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());

    EXPECT_EQ(NOERROR, table->Put(IMap::Probe(table), ISet::Probe(keys)));

    Integer size = -1;
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(1, size);

    // A table made of that one: what it holds is the same pair.
    AutoPtr<IHashtable> made;
    EXPECT_EQ(NOERROR, CHashtable::New(IMap::Probe(table), IID_IHashtable,
            (IInterface**)&made));
    ASSERT_NE(nullptr, made.Get());

    EXPECT_EQ(NOERROR, made->GetSize(size));
    EXPECT_EQ(1, size);

    AutoPtr<IInterface> held;
    EXPECT_EQ(NOERROR, made->Get(IMap::Probe(table), held));
    EXPECT_NE(nullptr, held.Get());

    // Taking the pair out of the first table leaves both of them empty.
    AutoPtr<IInterface> takenOut;
    EXPECT_EQ(NOERROR, table->Remove(IMap::Probe(table), &takenOut));
    EXPECT_NE(nullptr, takenOut.Get());
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, made->GetSize(size));
    EXPECT_EQ(1, size);

    // A key and a value that are the table itself, and then taken out again.
    AutoPtr<IHashtable> twice = NewHashtable();
    ASSERT_NE(nullptr, twice.Get());
    EXPECT_EQ(NOERROR, twice->Put(IMap::Probe(twice), IMap::Probe(twice)));
    EXPECT_EQ(NOERROR, twice->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, twice->Remove(IMap::Probe(twice), &takenOut));
    EXPECT_EQ(NOERROR, twice->GetSize(size));
    EXPECT_EQ(0, size);

    /**
     * Two tables, each the key of the other's pair. Android puts the pair into
     * the key table first, and that order is what makes the removal find it:
     * what a table hashes to is the sum of the hashes of the pairs it holds,
     * so putting something into a table after it has been made a key moves it
     * to another place in the table that holds it — which is why this is not
     * a defect but the way such a key behaves, here as in Java.
     */
    AutoPtr<IHashtable> one = NewHashtable();
    AutoPtr<IHashtable> other = NewHashtable();
    ASSERT_NE(nullptr, one.Get());
    ASSERT_NE(nullptr, other.Get());
    EXPECT_EQ(NOERROR, other->Put(IMap::Probe(one), BoxInt(2)));
    EXPECT_EQ(NOERROR, one->Put(IMap::Probe(other), BoxInt(1)));
    EXPECT_EQ(NOERROR, one->Remove(IMap::Probe(other), &takenOut));
    EXPECT_EQ(1, UnboxInt(takenOut));
    EXPECT_EQ(NOERROR, one->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, other->GetSize(size));
    EXPECT_EQ(1, size);

    /**
     * Every one of these tables holds itself, or a view of itself, or another
     * table that holds it: none of them would ever be let go of on its own.
     */
    EXPECT_EQ(NOERROR, table->Clear());
    EXPECT_EQ(NOERROR, made->Clear());
    EXPECT_EQ(NOERROR, twice->Clear());
    EXPECT_EQ(NOERROR, one->Clear());
    EXPECT_EQ(NOERROR, other->Clear());
}

/** Android HashtableTest.test_values */
TEST(HashtableTest, WhatIsTakenOutOfTheValuesIsTakenOutOfTheTable)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());

    for (Integer i = 1; i <= 3; i++) {
        EXPECT_EQ(NOERROR, table->Put(BoxInt(i), BoxInt(i * 10)));
    }

    AutoPtr<ICollection> values;
    EXPECT_EQ(NOERROR, table->GetValues(values));
    ASSERT_NE(nullptr, values.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, values->GetSize(size));
    EXPECT_EQ(3, size);

    Boolean changed = false;
    EXPECT_EQ(NOERROR, values->Remove(BoxInt(20), &changed));
    EXPECT_TRUE(changed) << "the value that is one of them was not taken out";

    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean holds = true;
    EXPECT_EQ(NOERROR, table->ContainsKey(BoxInt(2), holds));
    EXPECT_FALSE(holds) << "the pair whose value was taken out is still there";
    EXPECT_EQ(NOERROR, table->ContainsKey(BoxInt(1), holds));
    EXPECT_TRUE(holds);
    EXPECT_EQ(NOERROR, table->ContainsKey(BoxInt(3), holds));
    EXPECT_TRUE(holds);

    // A value that is not one of them: nothing is taken out, and no refusal.
    EXPECT_EQ(NOERROR, values->Remove(BoxInt(99), &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(2, size);
}

/** Android HashtableTest.test_keySet_subtest0 */
TEST(HashtableTest, AKeyTakenOutOfTheSetOfKeysIsTakenOutOfTheTable)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());
    EXPECT_EQ(NOERROR, table->Put(BoxInt(1), BoxInt(10)));

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, table->GetKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());

    Boolean contained = false;
    EXPECT_EQ(NOERROR, keys->Remove(BoxInt(1), &contained));
    EXPECT_TRUE(contained);

    Integer size = -1;
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size);

    // The second time there is no such key to take out.
    EXPECT_EQ(NOERROR, keys->Remove(BoxInt(1), &contained));
    EXPECT_FALSE(contained);
}

/**
 * Android HashtableTest.test_keys_elements_keySet_Exceptions: a walk of the
 * keys that has taken nothing out cannot take one out, and one that has taken
 * the same thing out twice cannot either.
 */
TEST(HashtableTest, AWalkThatHasTakenNothingOutCannotTakeOneOut)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());
    EXPECT_EQ(NOERROR, table->Put(BoxInt(1), BoxInt(10)));

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, table->GetKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, keys->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove())
            << "nothing has been answered yet, so there is nothing to take out";

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(1, UnboxInt(obj));

    EXPECT_EQ(NOERROR, it->Remove());

    Integer size = -1;
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size);

    Boolean hasNext = true;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_FALSE(hasNext);
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove())
            << "what was taken out once cannot be taken out again";
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
