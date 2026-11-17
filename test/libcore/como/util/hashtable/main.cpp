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
#include <como/util/AbstractList.h>
#include "como.util.ICollection.h"
#include "como.util.IDictionary.h"
#include "como.util.IEnumeration.h"
#include "como.util.IHashMap.h"
#include "como.util.IHashtable.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include <limits>
#include <cstdlib>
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
using como::core::IID_IIterable;
using como::util::IID_IList;
using como::util::IListIterator;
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

/**
 * What taking a pair out through a view is answered: the flag that says
 * whether there was one is optional - a caller that only wants it gone passes
 * nothing for it - and a key that is not there at all is the table's
 * NullPointerException, not a "no" of the view.
 */
TEST(HashtableTest, WhatTakingAPairOutThroughAViewIsAnswered)
{
    AutoPtr<IHashtable> table = NewHashtable();
    ASSERT_NE(nullptr, table.Get());
    EXPECT_EQ(NOERROR, table->Put(BoxInt(1), BoxInt(10)));

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, table->GetKeySet(keys));
    ASSERT_NE(nullptr, keys.Get());

    // A caller that wants no flag at all still gets the key taken out.
    EXPECT_EQ(NOERROR, keys->Remove(BoxInt(1), nullptr));

    Integer size = -1;
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size);

    // A key that is not there at all: java's table refuses the question.
    Boolean contained = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            keys->Remove(nullptr, &contained));

    // The set of pairs takes one out the same way, and a thing that is not a
    // pair is no pair of it (java answers false for it).
    EXPECT_EQ(NOERROR, table->Put(BoxInt(1), BoxInt(10)));
    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, table->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, entries->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());
    AutoPtr<IInterface> pair;
    EXPECT_EQ(NOERROR, it->Next(pair));
    ASSERT_NE(nullptr, pair.Get());

    EXPECT_EQ(NOERROR, entries->Remove(BoxInt(1), nullptr))
            << "a thing that is not a pair is no pair of it, and no refusal";

    Integer still = -1;
    EXPECT_EQ(NOERROR, table->GetSize(still));
    EXPECT_EQ(1, still);

    EXPECT_EQ(NOERROR, entries->Remove(pair, nullptr));
    EXPECT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(0, size);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

static const struct {
    const char* spec;
    const char* ask;
    const char* answer;
} HT_ROWS[] = {
    { "new", "str", "{}" },
    { "new", "size", "0" },
    { "new", "empty", "true" },
    { "new", "hash", "0" },
    { "new", "eqself", "true" },
    { "new", "it", "" },
    { "new", "ks", "" },
    { "new", "vs", "" },
    { "new", "ek", "" },
    { "new", "ev", "" },
    { "new", "get:0", "~" },
    { "new", "ck:0", "false" },
    { "new", "get:1", "~" },
    { "new", "ck:1", "false" },
    { "new", "get:2", "~" },
    { "new", "ck:2", "false" },
    { "new", "get:3", "~" },
    { "new", "ck:3", "false" },
    { "new", "get:5", "~" },
    { "new", "ck:5", "false" },
    { "new", "get:9", "~" },
    { "new", "ck:9", "false" },
    { "new", "get:11", "~" },
    { "new", "ck:11", "false" },
    { "new", "get:12", "~" },
    { "new", "ck:12", "false" },
    { "new", "get:22", "~" },
    { "new", "ck:22", "false" },
    { "new", "get:23", "~" },
    { "new", "ck:23", "false" },
    { "new", "get:100", "~" },
    { "new", "ck:100", "false" },
    { "new", "get:-1", "~" },
    { "new", "ck:-1", "false" },
    { "new", "get:~", "!NullPointerException" },
    { "new", "ck:~", "!NullPointerException" },
    { "new", "cv:10", "false" },
    { "new", "cn:10", "false" },
    { "new", "cv:20", "false" },
    { "new", "cn:20", "false" },
    { "new", "cv:30", "false" },
    { "new", "cn:30", "false" },
    { "new", "cv:99", "false" },
    { "new", "cn:99", "false" },
    { "new", "cv:0", "false" },
    { "new", "cn:0", "false" },
    { "new", "cv:50", "false" },
    { "new", "cn:50", "false" },
    { "new", "cv:100", "false" },
    { "new", "cn:100", "false" },
    { "new", "cv:-1", "false" },
    { "new", "cn:-1", "false" },
    { "new", "cv:~", "!NullPointerException" },
    { "new", "cn:~", "!NullPointerException" },
    { "new", "do:p:1=10", "~" },
    { "new", "do:p:~=10", "!NullPointerException" },
    { "new", "do:p:1=~", "!NullPointerException" },
    { "new", "do:rm:1", "~" },
    { "new", "do:rm:~", "!NullPointerException" },
    { "new", "do:cl", "done" },
    { "new", "do:pa:1=10", "done" },
    { "new", "do:pa:~", "!NullPointerException" },
    { "newc:0", "str", "{}" },
    { "newc:0", "size", "0" },
    { "newc:0", "empty", "true" },
    { "newc:0", "hash", "0" },
    { "newc:0", "eqself", "true" },
    { "newc:0", "it", "" },
    { "newc:0", "ks", "" },
    { "newc:0", "vs", "" },
    { "newc:0", "ek", "" },
    { "newc:0", "ev", "" },
    { "newc:0", "get:0", "~" },
    { "newc:0", "ck:0", "false" },
    { "newc:0", "get:1", "~" },
    { "newc:0", "ck:1", "false" },
    { "newc:0", "get:2", "~" },
    { "newc:0", "ck:2", "false" },
    { "newc:0", "get:3", "~" },
    { "newc:0", "ck:3", "false" },
    { "newc:0", "get:5", "~" },
    { "newc:0", "ck:5", "false" },
    { "newc:0", "get:9", "~" },
    { "newc:0", "ck:9", "false" },
    { "newc:0", "get:11", "~" },
    { "newc:0", "ck:11", "false" },
    { "newc:0", "get:12", "~" },
    { "newc:0", "ck:12", "false" },
    { "newc:0", "get:22", "~" },
    { "newc:0", "ck:22", "false" },
    { "newc:0", "get:23", "~" },
    { "newc:0", "ck:23", "false" },
    { "newc:0", "get:100", "~" },
    { "newc:0", "ck:100", "false" },
    { "newc:0", "get:-1", "~" },
    { "newc:0", "ck:-1", "false" },
    { "newc:0", "get:~", "!NullPointerException" },
    { "newc:0", "ck:~", "!NullPointerException" },
    { "newc:0", "cv:10", "false" },
    { "newc:0", "cn:10", "false" },
    { "newc:0", "cv:20", "false" },
    { "newc:0", "cn:20", "false" },
    { "newc:0", "cv:30", "false" },
    { "newc:0", "cn:30", "false" },
    { "newc:0", "cv:99", "false" },
    { "newc:0", "cn:99", "false" },
    { "newc:0", "cv:0", "false" },
    { "newc:0", "cn:0", "false" },
    { "newc:0", "cv:50", "false" },
    { "newc:0", "cn:50", "false" },
    { "newc:0", "cv:100", "false" },
    { "newc:0", "cn:100", "false" },
    { "newc:0", "cv:-1", "false" },
    { "newc:0", "cn:-1", "false" },
    { "newc:0", "cv:~", "!NullPointerException" },
    { "newc:0", "cn:~", "!NullPointerException" },
    { "newc:0", "do:p:1=10", "~" },
    { "newc:0", "do:p:~=10", "!NullPointerException" },
    { "newc:0", "do:p:1=~", "!NullPointerException" },
    { "newc:0", "do:rm:1", "~" },
    { "newc:0", "do:rm:~", "!NullPointerException" },
    { "newc:0", "do:cl", "done" },
    { "newc:0", "do:pa:1=10", "done" },
    { "newc:0", "do:pa:~", "!NullPointerException" },
    { "newc:1", "str", "{}" },
    { "newc:1", "size", "0" },
    { "newc:1", "empty", "true" },
    { "newc:1", "hash", "0" },
    { "newc:1", "eqself", "true" },
    { "newc:1", "it", "" },
    { "newc:1", "ks", "" },
    { "newc:1", "vs", "" },
    { "newc:1", "ek", "" },
    { "newc:1", "ev", "" },
    { "newc:1", "get:0", "~" },
    { "newc:1", "ck:0", "false" },
    { "newc:1", "get:1", "~" },
    { "newc:1", "ck:1", "false" },
    { "newc:1", "get:2", "~" },
    { "newc:1", "ck:2", "false" },
    { "newc:1", "get:3", "~" },
    { "newc:1", "ck:3", "false" },
    { "newc:1", "get:5", "~" },
    { "newc:1", "ck:5", "false" },
    { "newc:1", "get:9", "~" },
    { "newc:1", "ck:9", "false" },
    { "newc:1", "get:11", "~" },
    { "newc:1", "ck:11", "false" },
    { "newc:1", "get:12", "~" },
    { "newc:1", "ck:12", "false" },
    { "newc:1", "get:22", "~" },
    { "newc:1", "ck:22", "false" },
    { "newc:1", "get:23", "~" },
    { "newc:1", "ck:23", "false" },
    { "newc:1", "get:100", "~" },
    { "newc:1", "ck:100", "false" },
    { "newc:1", "get:-1", "~" },
    { "newc:1", "ck:-1", "false" },
    { "newc:1", "get:~", "!NullPointerException" },
    { "newc:1", "ck:~", "!NullPointerException" },
    { "newc:1", "cv:10", "false" },
    { "newc:1", "cn:10", "false" },
    { "newc:1", "cv:20", "false" },
    { "newc:1", "cn:20", "false" },
    { "newc:1", "cv:30", "false" },
    { "newc:1", "cn:30", "false" },
    { "newc:1", "cv:99", "false" },
    { "newc:1", "cn:99", "false" },
    { "newc:1", "cv:0", "false" },
    { "newc:1", "cn:0", "false" },
    { "newc:1", "cv:50", "false" },
    { "newc:1", "cn:50", "false" },
    { "newc:1", "cv:100", "false" },
    { "newc:1", "cn:100", "false" },
    { "newc:1", "cv:-1", "false" },
    { "newc:1", "cn:-1", "false" },
    { "newc:1", "cv:~", "!NullPointerException" },
    { "newc:1", "cn:~", "!NullPointerException" },
    { "newc:1", "do:p:1=10", "~" },
    { "newc:1", "do:p:~=10", "!NullPointerException" },
    { "newc:1", "do:p:1=~", "!NullPointerException" },
    { "newc:1", "do:rm:1", "~" },
    { "newc:1", "do:rm:~", "!NullPointerException" },
    { "newc:1", "do:cl", "done" },
    { "newc:1", "do:pa:1=10", "done" },
    { "newc:1", "do:pa:~", "!NullPointerException" },
    { "newc:11", "str", "{}" },
    { "newc:11", "size", "0" },
    { "newc:11", "empty", "true" },
    { "newc:11", "hash", "0" },
    { "newc:11", "eqself", "true" },
    { "newc:11", "it", "" },
    { "newc:11", "ks", "" },
    { "newc:11", "vs", "" },
    { "newc:11", "ek", "" },
    { "newc:11", "ev", "" },
    { "newc:11", "get:0", "~" },
    { "newc:11", "ck:0", "false" },
    { "newc:11", "get:1", "~" },
    { "newc:11", "ck:1", "false" },
    { "newc:11", "get:2", "~" },
    { "newc:11", "ck:2", "false" },
    { "newc:11", "get:3", "~" },
    { "newc:11", "ck:3", "false" },
    { "newc:11", "get:5", "~" },
    { "newc:11", "ck:5", "false" },
    { "newc:11", "get:9", "~" },
    { "newc:11", "ck:9", "false" },
    { "newc:11", "get:11", "~" },
    { "newc:11", "ck:11", "false" },
    { "newc:11", "get:12", "~" },
    { "newc:11", "ck:12", "false" },
    { "newc:11", "get:22", "~" },
    { "newc:11", "ck:22", "false" },
    { "newc:11", "get:23", "~" },
    { "newc:11", "ck:23", "false" },
    { "newc:11", "get:100", "~" },
    { "newc:11", "ck:100", "false" },
    { "newc:11", "get:-1", "~" },
    { "newc:11", "ck:-1", "false" },
    { "newc:11", "get:~", "!NullPointerException" },
    { "newc:11", "ck:~", "!NullPointerException" },
    { "newc:11", "cv:10", "false" },
    { "newc:11", "cn:10", "false" },
    { "newc:11", "cv:20", "false" },
    { "newc:11", "cn:20", "false" },
    { "newc:11", "cv:30", "false" },
    { "newc:11", "cn:30", "false" },
    { "newc:11", "cv:99", "false" },
    { "newc:11", "cn:99", "false" },
    { "newc:11", "cv:0", "false" },
    { "newc:11", "cn:0", "false" },
    { "newc:11", "cv:50", "false" },
    { "newc:11", "cn:50", "false" },
    { "newc:11", "cv:100", "false" },
    { "newc:11", "cn:100", "false" },
    { "newc:11", "cv:-1", "false" },
    { "newc:11", "cn:-1", "false" },
    { "newc:11", "cv:~", "!NullPointerException" },
    { "newc:11", "cn:~", "!NullPointerException" },
    { "newc:11", "do:p:1=10", "~" },
    { "newc:11", "do:p:~=10", "!NullPointerException" },
    { "newc:11", "do:p:1=~", "!NullPointerException" },
    { "newc:11", "do:rm:1", "~" },
    { "newc:11", "do:rm:~", "!NullPointerException" },
    { "newc:11", "do:cl", "done" },
    { "newc:11", "do:pa:1=10", "done" },
    { "newc:11", "do:pa:~", "!NullPointerException" },
    { "newc:-1", "str", "!IllegalArgumentException" },
    { "newc:-1", "size", "!IllegalArgumentException" },
    { "newc:-1", "empty", "!IllegalArgumentException" },
    { "newc:-1", "hash", "!IllegalArgumentException" },
    { "newc:-1", "eqself", "!IllegalArgumentException" },
    { "newc:-1", "it", "!IllegalArgumentException" },
    { "newc:-1", "ks", "!IllegalArgumentException" },
    { "newc:-1", "vs", "!IllegalArgumentException" },
    { "newc:-1", "ek", "!IllegalArgumentException" },
    { "newc:-1", "ev", "!IllegalArgumentException" },
    { "newc:-1", "get:0", "!IllegalArgumentException" },
    { "newc:-1", "ck:0", "!IllegalArgumentException" },
    { "newc:-1", "get:1", "!IllegalArgumentException" },
    { "newc:-1", "ck:1", "!IllegalArgumentException" },
    { "newc:-1", "get:2", "!IllegalArgumentException" },
    { "newc:-1", "ck:2", "!IllegalArgumentException" },
    { "newc:-1", "get:3", "!IllegalArgumentException" },
    { "newc:-1", "ck:3", "!IllegalArgumentException" },
    { "newc:-1", "get:5", "!IllegalArgumentException" },
    { "newc:-1", "ck:5", "!IllegalArgumentException" },
    { "newc:-1", "get:9", "!IllegalArgumentException" },
    { "newc:-1", "ck:9", "!IllegalArgumentException" },
    { "newc:-1", "get:11", "!IllegalArgumentException" },
    { "newc:-1", "ck:11", "!IllegalArgumentException" },
    { "newc:-1", "get:12", "!IllegalArgumentException" },
    { "newc:-1", "ck:12", "!IllegalArgumentException" },
    { "newc:-1", "get:22", "!IllegalArgumentException" },
    { "newc:-1", "ck:22", "!IllegalArgumentException" },
    { "newc:-1", "get:23", "!IllegalArgumentException" },
    { "newc:-1", "ck:23", "!IllegalArgumentException" },
    { "newc:-1", "get:100", "!IllegalArgumentException" },
    { "newc:-1", "ck:100", "!IllegalArgumentException" },
    { "newc:-1", "get:-1", "!IllegalArgumentException" },
    { "newc:-1", "ck:-1", "!IllegalArgumentException" },
    { "newc:-1", "get:~", "!IllegalArgumentException" },
    { "newc:-1", "ck:~", "!IllegalArgumentException" },
    { "newc:-1", "cv:10", "!IllegalArgumentException" },
    { "newc:-1", "cn:10", "!IllegalArgumentException" },
    { "newc:-1", "cv:20", "!IllegalArgumentException" },
    { "newc:-1", "cn:20", "!IllegalArgumentException" },
    { "newc:-1", "cv:30", "!IllegalArgumentException" },
    { "newc:-1", "cn:30", "!IllegalArgumentException" },
    { "newc:-1", "cv:99", "!IllegalArgumentException" },
    { "newc:-1", "cn:99", "!IllegalArgumentException" },
    { "newc:-1", "cv:0", "!IllegalArgumentException" },
    { "newc:-1", "cn:0", "!IllegalArgumentException" },
    { "newc:-1", "cv:50", "!IllegalArgumentException" },
    { "newc:-1", "cn:50", "!IllegalArgumentException" },
    { "newc:-1", "cv:100", "!IllegalArgumentException" },
    { "newc:-1", "cn:100", "!IllegalArgumentException" },
    { "newc:-1", "cv:-1", "!IllegalArgumentException" },
    { "newc:-1", "cn:-1", "!IllegalArgumentException" },
    { "newc:-1", "cv:~", "!IllegalArgumentException" },
    { "newc:-1", "cn:~", "!IllegalArgumentException" },
    { "newc:11,0.75", "str", "{}" },
    { "newc:11,0.75", "size", "0" },
    { "newc:11,0.75", "empty", "true" },
    { "newc:11,0.75", "hash", "0" },
    { "newc:11,0.75", "eqself", "true" },
    { "newc:11,0.75", "it", "" },
    { "newc:11,0.75", "ks", "" },
    { "newc:11,0.75", "vs", "" },
    { "newc:11,0.75", "ek", "" },
    { "newc:11,0.75", "ev", "" },
    { "newc:11,0.75", "get:0", "~" },
    { "newc:11,0.75", "ck:0", "false" },
    { "newc:11,0.75", "get:1", "~" },
    { "newc:11,0.75", "ck:1", "false" },
    { "newc:11,0.75", "get:2", "~" },
    { "newc:11,0.75", "ck:2", "false" },
    { "newc:11,0.75", "get:3", "~" },
    { "newc:11,0.75", "ck:3", "false" },
    { "newc:11,0.75", "get:5", "~" },
    { "newc:11,0.75", "ck:5", "false" },
    { "newc:11,0.75", "get:9", "~" },
    { "newc:11,0.75", "ck:9", "false" },
    { "newc:11,0.75", "get:11", "~" },
    { "newc:11,0.75", "ck:11", "false" },
    { "newc:11,0.75", "get:12", "~" },
    { "newc:11,0.75", "ck:12", "false" },
    { "newc:11,0.75", "get:22", "~" },
    { "newc:11,0.75", "ck:22", "false" },
    { "newc:11,0.75", "get:23", "~" },
    { "newc:11,0.75", "ck:23", "false" },
    { "newc:11,0.75", "get:100", "~" },
    { "newc:11,0.75", "ck:100", "false" },
    { "newc:11,0.75", "get:-1", "~" },
    { "newc:11,0.75", "ck:-1", "false" },
    { "newc:11,0.75", "get:~", "!NullPointerException" },
    { "newc:11,0.75", "ck:~", "!NullPointerException" },
    { "newc:11,0.75", "cv:10", "false" },
    { "newc:11,0.75", "cn:10", "false" },
    { "newc:11,0.75", "cv:20", "false" },
    { "newc:11,0.75", "cn:20", "false" },
    { "newc:11,0.75", "cv:30", "false" },
    { "newc:11,0.75", "cn:30", "false" },
    { "newc:11,0.75", "cv:99", "false" },
    { "newc:11,0.75", "cn:99", "false" },
    { "newc:11,0.75", "cv:0", "false" },
    { "newc:11,0.75", "cn:0", "false" },
    { "newc:11,0.75", "cv:50", "false" },
    { "newc:11,0.75", "cn:50", "false" },
    { "newc:11,0.75", "cv:100", "false" },
    { "newc:11,0.75", "cn:100", "false" },
    { "newc:11,0.75", "cv:-1", "false" },
    { "newc:11,0.75", "cn:-1", "false" },
    { "newc:11,0.75", "cv:~", "!NullPointerException" },
    { "newc:11,0.75", "cn:~", "!NullPointerException" },
    { "newc:11,0.75", "do:p:1=10", "~" },
    { "newc:11,0.75", "do:p:~=10", "!NullPointerException" },
    { "newc:11,0.75", "do:p:1=~", "!NullPointerException" },
    { "newc:11,0.75", "do:rm:1", "~" },
    { "newc:11,0.75", "do:rm:~", "!NullPointerException" },
    { "newc:11,0.75", "do:cl", "done" },
    { "newc:11,0.75", "do:pa:1=10", "done" },
    { "newc:11,0.75", "do:pa:~", "!NullPointerException" },
    { "newc:11,0", "str", "!IllegalArgumentException" },
    { "newc:11,0", "size", "!IllegalArgumentException" },
    { "newc:11,0", "empty", "!IllegalArgumentException" },
    { "newc:11,0", "hash", "!IllegalArgumentException" },
    { "newc:11,0", "eqself", "!IllegalArgumentException" },
    { "newc:11,0", "it", "!IllegalArgumentException" },
    { "newc:11,0", "ks", "!IllegalArgumentException" },
    { "newc:11,0", "vs", "!IllegalArgumentException" },
    { "newc:11,0", "ek", "!IllegalArgumentException" },
    { "newc:11,0", "ev", "!IllegalArgumentException" },
    { "newc:11,0", "get:0", "!IllegalArgumentException" },
    { "newc:11,0", "ck:0", "!IllegalArgumentException" },
    { "newc:11,0", "get:1", "!IllegalArgumentException" },
    { "newc:11,0", "ck:1", "!IllegalArgumentException" },
    { "newc:11,0", "get:2", "!IllegalArgumentException" },
    { "newc:11,0", "ck:2", "!IllegalArgumentException" },
    { "newc:11,0", "get:3", "!IllegalArgumentException" },
    { "newc:11,0", "ck:3", "!IllegalArgumentException" },
    { "newc:11,0", "get:5", "!IllegalArgumentException" },
    { "newc:11,0", "ck:5", "!IllegalArgumentException" },
    { "newc:11,0", "get:9", "!IllegalArgumentException" },
    { "newc:11,0", "ck:9", "!IllegalArgumentException" },
    { "newc:11,0", "get:11", "!IllegalArgumentException" },
    { "newc:11,0", "ck:11", "!IllegalArgumentException" },
    { "newc:11,0", "get:12", "!IllegalArgumentException" },
    { "newc:11,0", "ck:12", "!IllegalArgumentException" },
    { "newc:11,0", "get:22", "!IllegalArgumentException" },
    { "newc:11,0", "ck:22", "!IllegalArgumentException" },
    { "newc:11,0", "get:23", "!IllegalArgumentException" },
    { "newc:11,0", "ck:23", "!IllegalArgumentException" },
    { "newc:11,0", "get:100", "!IllegalArgumentException" },
    { "newc:11,0", "ck:100", "!IllegalArgumentException" },
    { "newc:11,0", "get:-1", "!IllegalArgumentException" },
    { "newc:11,0", "ck:-1", "!IllegalArgumentException" },
    { "newc:11,0", "get:~", "!IllegalArgumentException" },
    { "newc:11,0", "ck:~", "!IllegalArgumentException" },
    { "newc:11,0", "cv:10", "!IllegalArgumentException" },
    { "newc:11,0", "cn:10", "!IllegalArgumentException" },
    { "newc:11,0", "cv:20", "!IllegalArgumentException" },
    { "newc:11,0", "cn:20", "!IllegalArgumentException" },
    { "newc:11,0", "cv:30", "!IllegalArgumentException" },
    { "newc:11,0", "cn:30", "!IllegalArgumentException" },
    { "newc:11,0", "cv:99", "!IllegalArgumentException" },
    { "newc:11,0", "cn:99", "!IllegalArgumentException" },
    { "newc:11,0", "cv:0", "!IllegalArgumentException" },
    { "newc:11,0", "cn:0", "!IllegalArgumentException" },
    { "newc:11,0", "cv:50", "!IllegalArgumentException" },
    { "newc:11,0", "cn:50", "!IllegalArgumentException" },
    { "newc:11,0", "cv:100", "!IllegalArgumentException" },
    { "newc:11,0", "cn:100", "!IllegalArgumentException" },
    { "newc:11,0", "cv:-1", "!IllegalArgumentException" },
    { "newc:11,0", "cn:-1", "!IllegalArgumentException" },
    { "newc:11,0", "cv:~", "!IllegalArgumentException" },
    { "newc:11,0", "cn:~", "!IllegalArgumentException" },
    { "newc:11,-1", "str", "!IllegalArgumentException" },
    { "newc:11,-1", "size", "!IllegalArgumentException" },
    { "newc:11,-1", "empty", "!IllegalArgumentException" },
    { "newc:11,-1", "hash", "!IllegalArgumentException" },
    { "newc:11,-1", "eqself", "!IllegalArgumentException" },
    { "newc:11,-1", "it", "!IllegalArgumentException" },
    { "newc:11,-1", "ks", "!IllegalArgumentException" },
    { "newc:11,-1", "vs", "!IllegalArgumentException" },
    { "newc:11,-1", "ek", "!IllegalArgumentException" },
    { "newc:11,-1", "ev", "!IllegalArgumentException" },
    { "newc:11,-1", "get:0", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:0", "!IllegalArgumentException" },
    { "newc:11,-1", "get:1", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:1", "!IllegalArgumentException" },
    { "newc:11,-1", "get:2", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:2", "!IllegalArgumentException" },
    { "newc:11,-1", "get:3", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:3", "!IllegalArgumentException" },
    { "newc:11,-1", "get:5", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:5", "!IllegalArgumentException" },
    { "newc:11,-1", "get:9", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:9", "!IllegalArgumentException" },
    { "newc:11,-1", "get:11", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:11", "!IllegalArgumentException" },
    { "newc:11,-1", "get:12", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:12", "!IllegalArgumentException" },
    { "newc:11,-1", "get:22", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:22", "!IllegalArgumentException" },
    { "newc:11,-1", "get:23", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:23", "!IllegalArgumentException" },
    { "newc:11,-1", "get:100", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:100", "!IllegalArgumentException" },
    { "newc:11,-1", "get:-1", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:-1", "!IllegalArgumentException" },
    { "newc:11,-1", "get:~", "!IllegalArgumentException" },
    { "newc:11,-1", "ck:~", "!IllegalArgumentException" },
    { "newc:11,-1", "cv:10", "!IllegalArgumentException" },
    { "newc:11,-1", "cn:10", "!IllegalArgumentException" },
    { "newc:11,-1", "cv:20", "!IllegalArgumentException" },
    { "newc:11,-1", "cn:20", "!IllegalArgumentException" },
    { "newc:11,-1", "cv:30", "!IllegalArgumentException" },
    { "newc:11,-1", "cn:30", "!IllegalArgumentException" },
    { "newc:11,-1", "cv:99", "!IllegalArgumentException" },
    { "newc:11,-1", "cn:99", "!IllegalArgumentException" },
    { "newc:11,-1", "cv:0", "!IllegalArgumentException" },
    { "newc:11,-1", "cn:0", "!IllegalArgumentException" },
    { "newc:11,-1", "cv:50", "!IllegalArgumentException" },
    { "newc:11,-1", "cn:50", "!IllegalArgumentException" },
    { "newc:11,-1", "cv:100", "!IllegalArgumentException" },
    { "newc:11,-1", "cn:100", "!IllegalArgumentException" },
    { "newc:11,-1", "cv:-1", "!IllegalArgumentException" },
    { "newc:11,-1", "cn:-1", "!IllegalArgumentException" },
    { "newc:11,-1", "cv:~", "!IllegalArgumentException" },
    { "newc:11,-1", "cn:~", "!IllegalArgumentException" },
    { "newc:11,n", "str", "!IllegalArgumentException" },
    { "newc:11,n", "size", "!IllegalArgumentException" },
    { "newc:11,n", "empty", "!IllegalArgumentException" },
    { "newc:11,n", "hash", "!IllegalArgumentException" },
    { "newc:11,n", "eqself", "!IllegalArgumentException" },
    { "newc:11,n", "it", "!IllegalArgumentException" },
    { "newc:11,n", "ks", "!IllegalArgumentException" },
    { "newc:11,n", "vs", "!IllegalArgumentException" },
    { "newc:11,n", "ek", "!IllegalArgumentException" },
    { "newc:11,n", "ev", "!IllegalArgumentException" },
    { "newc:11,n", "get:0", "!IllegalArgumentException" },
    { "newc:11,n", "ck:0", "!IllegalArgumentException" },
    { "newc:11,n", "get:1", "!IllegalArgumentException" },
    { "newc:11,n", "ck:1", "!IllegalArgumentException" },
    { "newc:11,n", "get:2", "!IllegalArgumentException" },
    { "newc:11,n", "ck:2", "!IllegalArgumentException" },
    { "newc:11,n", "get:3", "!IllegalArgumentException" },
    { "newc:11,n", "ck:3", "!IllegalArgumentException" },
    { "newc:11,n", "get:5", "!IllegalArgumentException" },
    { "newc:11,n", "ck:5", "!IllegalArgumentException" },
    { "newc:11,n", "get:9", "!IllegalArgumentException" },
    { "newc:11,n", "ck:9", "!IllegalArgumentException" },
    { "newc:11,n", "get:11", "!IllegalArgumentException" },
    { "newc:11,n", "ck:11", "!IllegalArgumentException" },
    { "newc:11,n", "get:12", "!IllegalArgumentException" },
    { "newc:11,n", "ck:12", "!IllegalArgumentException" },
    { "newc:11,n", "get:22", "!IllegalArgumentException" },
    { "newc:11,n", "ck:22", "!IllegalArgumentException" },
    { "newc:11,n", "get:23", "!IllegalArgumentException" },
    { "newc:11,n", "ck:23", "!IllegalArgumentException" },
    { "newc:11,n", "get:100", "!IllegalArgumentException" },
    { "newc:11,n", "ck:100", "!IllegalArgumentException" },
    { "newc:11,n", "get:-1", "!IllegalArgumentException" },
    { "newc:11,n", "ck:-1", "!IllegalArgumentException" },
    { "newc:11,n", "get:~", "!IllegalArgumentException" },
    { "newc:11,n", "ck:~", "!IllegalArgumentException" },
    { "newc:11,n", "cv:10", "!IllegalArgumentException" },
    { "newc:11,n", "cn:10", "!IllegalArgumentException" },
    { "newc:11,n", "cv:20", "!IllegalArgumentException" },
    { "newc:11,n", "cn:20", "!IllegalArgumentException" },
    { "newc:11,n", "cv:30", "!IllegalArgumentException" },
    { "newc:11,n", "cn:30", "!IllegalArgumentException" },
    { "newc:11,n", "cv:99", "!IllegalArgumentException" },
    { "newc:11,n", "cn:99", "!IllegalArgumentException" },
    { "newc:11,n", "cv:0", "!IllegalArgumentException" },
    { "newc:11,n", "cn:0", "!IllegalArgumentException" },
    { "newc:11,n", "cv:50", "!IllegalArgumentException" },
    { "newc:11,n", "cn:50", "!IllegalArgumentException" },
    { "newc:11,n", "cv:100", "!IllegalArgumentException" },
    { "newc:11,n", "cn:100", "!IllegalArgumentException" },
    { "newc:11,n", "cv:-1", "!IllegalArgumentException" },
    { "newc:11,n", "cn:-1", "!IllegalArgumentException" },
    { "newc:11,n", "cv:~", "!IllegalArgumentException" },
    { "newc:11,n", "cn:~", "!IllegalArgumentException" },
    { "newc:11,2", "str", "{}" },
    { "newc:11,2", "size", "0" },
    { "newc:11,2", "empty", "true" },
    { "newc:11,2", "hash", "0" },
    { "newc:11,2", "eqself", "true" },
    { "newc:11,2", "it", "" },
    { "newc:11,2", "ks", "" },
    { "newc:11,2", "vs", "" },
    { "newc:11,2", "ek", "" },
    { "newc:11,2", "ev", "" },
    { "newc:11,2", "get:0", "~" },
    { "newc:11,2", "ck:0", "false" },
    { "newc:11,2", "get:1", "~" },
    { "newc:11,2", "ck:1", "false" },
    { "newc:11,2", "get:2", "~" },
    { "newc:11,2", "ck:2", "false" },
    { "newc:11,2", "get:3", "~" },
    { "newc:11,2", "ck:3", "false" },
    { "newc:11,2", "get:5", "~" },
    { "newc:11,2", "ck:5", "false" },
    { "newc:11,2", "get:9", "~" },
    { "newc:11,2", "ck:9", "false" },
    { "newc:11,2", "get:11", "~" },
    { "newc:11,2", "ck:11", "false" },
    { "newc:11,2", "get:12", "~" },
    { "newc:11,2", "ck:12", "false" },
    { "newc:11,2", "get:22", "~" },
    { "newc:11,2", "ck:22", "false" },
    { "newc:11,2", "get:23", "~" },
    { "newc:11,2", "ck:23", "false" },
    { "newc:11,2", "get:100", "~" },
    { "newc:11,2", "ck:100", "false" },
    { "newc:11,2", "get:-1", "~" },
    { "newc:11,2", "ck:-1", "false" },
    { "newc:11,2", "get:~", "!NullPointerException" },
    { "newc:11,2", "ck:~", "!NullPointerException" },
    { "newc:11,2", "cv:10", "false" },
    { "newc:11,2", "cn:10", "false" },
    { "newc:11,2", "cv:20", "false" },
    { "newc:11,2", "cn:20", "false" },
    { "newc:11,2", "cv:30", "false" },
    { "newc:11,2", "cn:30", "false" },
    { "newc:11,2", "cv:99", "false" },
    { "newc:11,2", "cn:99", "false" },
    { "newc:11,2", "cv:0", "false" },
    { "newc:11,2", "cn:0", "false" },
    { "newc:11,2", "cv:50", "false" },
    { "newc:11,2", "cn:50", "false" },
    { "newc:11,2", "cv:100", "false" },
    { "newc:11,2", "cn:100", "false" },
    { "newc:11,2", "cv:-1", "false" },
    { "newc:11,2", "cn:-1", "false" },
    { "newc:11,2", "cv:~", "!NullPointerException" },
    { "newc:11,2", "cn:~", "!NullPointerException" },
    { "newc:11,2", "do:p:1=10", "~" },
    { "newc:11,2", "do:p:~=10", "!NullPointerException" },
    { "newc:11,2", "do:p:1=~", "!NullPointerException" },
    { "newc:11,2", "do:rm:1", "~" },
    { "newc:11,2", "do:rm:~", "!NullPointerException" },
    { "newc:11,2", "do:cl", "done" },
    { "newc:11,2", "do:pa:1=10", "done" },
    { "newc:11,2", "do:pa:~", "!NullPointerException" },
    { "map:1=10,2=20", "str", "{2=20, 1=10}" },
    { "map:1=10,2=20", "size", "2" },
    { "map:1=10,2=20", "empty", "false" },
    { "map:1=10,2=20", "hash", "33" },
    { "map:1=10,2=20", "eqself", "true" },
    { "map:1=10,2=20", "it", "2=20,1=10" },
    { "map:1=10,2=20", "ks", "2,1" },
    { "map:1=10,2=20", "vs", "20,10" },
    { "map:1=10,2=20", "ek", "2,1" },
    { "map:1=10,2=20", "ev", "20,10" },
    { "map:1=10,2=20", "get:0", "~" },
    { "map:1=10,2=20", "ck:0", "false" },
    { "map:1=10,2=20", "get:1", "10" },
    { "map:1=10,2=20", "ck:1", "true" },
    { "map:1=10,2=20", "get:2", "20" },
    { "map:1=10,2=20", "ck:2", "true" },
    { "map:1=10,2=20", "get:3", "~" },
    { "map:1=10,2=20", "ck:3", "false" },
    { "map:1=10,2=20", "get:5", "~" },
    { "map:1=10,2=20", "ck:5", "false" },
    { "map:1=10,2=20", "get:9", "~" },
    { "map:1=10,2=20", "ck:9", "false" },
    { "map:1=10,2=20", "get:11", "~" },
    { "map:1=10,2=20", "ck:11", "false" },
    { "map:1=10,2=20", "get:12", "~" },
    { "map:1=10,2=20", "ck:12", "false" },
    { "map:1=10,2=20", "get:22", "~" },
    { "map:1=10,2=20", "ck:22", "false" },
    { "map:1=10,2=20", "get:23", "~" },
    { "map:1=10,2=20", "ck:23", "false" },
    { "map:1=10,2=20", "get:100", "~" },
    { "map:1=10,2=20", "ck:100", "false" },
    { "map:1=10,2=20", "get:-1", "~" },
    { "map:1=10,2=20", "ck:-1", "false" },
    { "map:1=10,2=20", "get:~", "!NullPointerException" },
    { "map:1=10,2=20", "ck:~", "!NullPointerException" },
    { "map:1=10,2=20", "cv:10", "true" },
    { "map:1=10,2=20", "cn:10", "true" },
    { "map:1=10,2=20", "cv:20", "true" },
    { "map:1=10,2=20", "cn:20", "true" },
    { "map:1=10,2=20", "cv:30", "false" },
    { "map:1=10,2=20", "cn:30", "false" },
    { "map:1=10,2=20", "cv:99", "false" },
    { "map:1=10,2=20", "cn:99", "false" },
    { "map:1=10,2=20", "cv:0", "false" },
    { "map:1=10,2=20", "cn:0", "false" },
    { "map:1=10,2=20", "cv:50", "false" },
    { "map:1=10,2=20", "cn:50", "false" },
    { "map:1=10,2=20", "cv:100", "false" },
    { "map:1=10,2=20", "cn:100", "false" },
    { "map:1=10,2=20", "cv:-1", "false" },
    { "map:1=10,2=20", "cn:-1", "false" },
    { "map:1=10,2=20", "cv:~", "!NullPointerException" },
    { "map:1=10,2=20", "cn:~", "!NullPointerException" },
    { "map:1=10,2=20", "do:p:1=10", "10" },
    { "map:1=10,2=20", "do:p:~=10", "!NullPointerException" },
    { "map:1=10,2=20", "do:p:1=~", "!NullPointerException" },
    { "map:1=10,2=20", "do:rm:1", "10" },
    { "map:1=10,2=20", "do:rm:~", "!NullPointerException" },
    { "map:1=10,2=20", "do:cl", "done" },
    { "map:1=10,2=20", "do:pa:1=10", "done" },
    { "map:1=10,2=20", "do:pa:~", "!NullPointerException" },
    { "map:", "str", "{}" },
    { "map:", "size", "0" },
    { "map:", "empty", "true" },
    { "map:", "hash", "0" },
    { "map:", "eqself", "true" },
    { "map:", "it", "" },
    { "map:", "ks", "" },
    { "map:", "vs", "" },
    { "map:", "ek", "" },
    { "map:", "ev", "" },
    { "map:", "get:0", "~" },
    { "map:", "ck:0", "false" },
    { "map:", "get:1", "~" },
    { "map:", "ck:1", "false" },
    { "map:", "get:2", "~" },
    { "map:", "ck:2", "false" },
    { "map:", "get:3", "~" },
    { "map:", "ck:3", "false" },
    { "map:", "get:5", "~" },
    { "map:", "ck:5", "false" },
    { "map:", "get:9", "~" },
    { "map:", "ck:9", "false" },
    { "map:", "get:11", "~" },
    { "map:", "ck:11", "false" },
    { "map:", "get:12", "~" },
    { "map:", "ck:12", "false" },
    { "map:", "get:22", "~" },
    { "map:", "ck:22", "false" },
    { "map:", "get:23", "~" },
    { "map:", "ck:23", "false" },
    { "map:", "get:100", "~" },
    { "map:", "ck:100", "false" },
    { "map:", "get:-1", "~" },
    { "map:", "ck:-1", "false" },
    { "map:", "get:~", "!NullPointerException" },
    { "map:", "ck:~", "!NullPointerException" },
    { "map:", "cv:10", "false" },
    { "map:", "cn:10", "false" },
    { "map:", "cv:20", "false" },
    { "map:", "cn:20", "false" },
    { "map:", "cv:30", "false" },
    { "map:", "cn:30", "false" },
    { "map:", "cv:99", "false" },
    { "map:", "cn:99", "false" },
    { "map:", "cv:0", "false" },
    { "map:", "cn:0", "false" },
    { "map:", "cv:50", "false" },
    { "map:", "cn:50", "false" },
    { "map:", "cv:100", "false" },
    { "map:", "cn:100", "false" },
    { "map:", "cv:-1", "false" },
    { "map:", "cn:-1", "false" },
    { "map:", "cv:~", "!NullPointerException" },
    { "map:", "cn:~", "!NullPointerException" },
    { "map:", "do:p:1=10", "~" },
    { "map:", "do:p:~=10", "!NullPointerException" },
    { "map:", "do:p:1=~", "!NullPointerException" },
    { "map:", "do:rm:1", "~" },
    { "map:", "do:rm:~", "!NullPointerException" },
    { "map:", "do:cl", "done" },
    { "map:", "do:pa:1=10", "done" },
    { "map:", "do:pa:~", "!NullPointerException" },
    { "map:~", "str", "!NullPointerException" },
    { "map:~", "size", "!NullPointerException" },
    { "map:~", "empty", "!NullPointerException" },
    { "map:~", "hash", "!NullPointerException" },
    { "map:~", "eqself", "!NullPointerException" },
    { "map:~", "it", "!NullPointerException" },
    { "map:~", "ks", "!NullPointerException" },
    { "map:~", "vs", "!NullPointerException" },
    { "map:~", "ek", "!NullPointerException" },
    { "map:~", "ev", "!NullPointerException" },
    { "map:~", "get:0", "!NullPointerException" },
    { "map:~", "ck:0", "!NullPointerException" },
    { "map:~", "get:1", "!NullPointerException" },
    { "map:~", "ck:1", "!NullPointerException" },
    { "map:~", "get:2", "!NullPointerException" },
    { "map:~", "ck:2", "!NullPointerException" },
    { "map:~", "get:3", "!NullPointerException" },
    { "map:~", "ck:3", "!NullPointerException" },
    { "map:~", "get:5", "!NullPointerException" },
    { "map:~", "ck:5", "!NullPointerException" },
    { "map:~", "get:9", "!NullPointerException" },
    { "map:~", "ck:9", "!NullPointerException" },
    { "map:~", "get:11", "!NullPointerException" },
    { "map:~", "ck:11", "!NullPointerException" },
    { "map:~", "get:12", "!NullPointerException" },
    { "map:~", "ck:12", "!NullPointerException" },
    { "map:~", "get:22", "!NullPointerException" },
    { "map:~", "ck:22", "!NullPointerException" },
    { "map:~", "get:23", "!NullPointerException" },
    { "map:~", "ck:23", "!NullPointerException" },
    { "map:~", "get:100", "!NullPointerException" },
    { "map:~", "ck:100", "!NullPointerException" },
    { "map:~", "get:-1", "!NullPointerException" },
    { "map:~", "ck:-1", "!NullPointerException" },
    { "map:~", "get:~", "!NullPointerException" },
    { "map:~", "ck:~", "!NullPointerException" },
    { "map:~", "cv:10", "!NullPointerException" },
    { "map:~", "cn:10", "!NullPointerException" },
    { "map:~", "cv:20", "!NullPointerException" },
    { "map:~", "cn:20", "!NullPointerException" },
    { "map:~", "cv:30", "!NullPointerException" },
    { "map:~", "cn:30", "!NullPointerException" },
    { "map:~", "cv:99", "!NullPointerException" },
    { "map:~", "cn:99", "!NullPointerException" },
    { "map:~", "cv:0", "!NullPointerException" },
    { "map:~", "cn:0", "!NullPointerException" },
    { "map:~", "cv:50", "!NullPointerException" },
    { "map:~", "cn:50", "!NullPointerException" },
    { "map:~", "cv:100", "!NullPointerException" },
    { "map:~", "cn:100", "!NullPointerException" },
    { "map:~", "cv:-1", "!NullPointerException" },
    { "map:~", "cn:-1", "!NullPointerException" },
    { "map:~", "cv:~", "!NullPointerException" },
    { "map:~", "cn:~", "!NullPointerException" },
    { "map:1=10,1=20", "str", "{1=20}" },
    { "map:1=10,1=20", "size", "1" },
    { "map:1=10,1=20", "empty", "false" },
    { "map:1=10,1=20", "hash", "21" },
    { "map:1=10,1=20", "eqself", "true" },
    { "map:1=10,1=20", "it", "1=20" },
    { "map:1=10,1=20", "ks", "1" },
    { "map:1=10,1=20", "vs", "20" },
    { "map:1=10,1=20", "ek", "1" },
    { "map:1=10,1=20", "ev", "20" },
    { "map:1=10,1=20", "get:0", "~" },
    { "map:1=10,1=20", "ck:0", "false" },
    { "map:1=10,1=20", "get:1", "20" },
    { "map:1=10,1=20", "ck:1", "true" },
    { "map:1=10,1=20", "get:2", "~" },
    { "map:1=10,1=20", "ck:2", "false" },
    { "map:1=10,1=20", "get:3", "~" },
    { "map:1=10,1=20", "ck:3", "false" },
    { "map:1=10,1=20", "get:5", "~" },
    { "map:1=10,1=20", "ck:5", "false" },
    { "map:1=10,1=20", "get:9", "~" },
    { "map:1=10,1=20", "ck:9", "false" },
    { "map:1=10,1=20", "get:11", "~" },
    { "map:1=10,1=20", "ck:11", "false" },
    { "map:1=10,1=20", "get:12", "~" },
    { "map:1=10,1=20", "ck:12", "false" },
    { "map:1=10,1=20", "get:22", "~" },
    { "map:1=10,1=20", "ck:22", "false" },
    { "map:1=10,1=20", "get:23", "~" },
    { "map:1=10,1=20", "ck:23", "false" },
    { "map:1=10,1=20", "get:100", "~" },
    { "map:1=10,1=20", "ck:100", "false" },
    { "map:1=10,1=20", "get:-1", "~" },
    { "map:1=10,1=20", "ck:-1", "false" },
    { "map:1=10,1=20", "get:~", "!NullPointerException" },
    { "map:1=10,1=20", "ck:~", "!NullPointerException" },
    { "map:1=10,1=20", "cv:10", "false" },
    { "map:1=10,1=20", "cn:10", "false" },
    { "map:1=10,1=20", "cv:20", "true" },
    { "map:1=10,1=20", "cn:20", "true" },
    { "map:1=10,1=20", "cv:30", "false" },
    { "map:1=10,1=20", "cn:30", "false" },
    { "map:1=10,1=20", "cv:99", "false" },
    { "map:1=10,1=20", "cn:99", "false" },
    { "map:1=10,1=20", "cv:0", "false" },
    { "map:1=10,1=20", "cn:0", "false" },
    { "map:1=10,1=20", "cv:50", "false" },
    { "map:1=10,1=20", "cn:50", "false" },
    { "map:1=10,1=20", "cv:100", "false" },
    { "map:1=10,1=20", "cn:100", "false" },
    { "map:1=10,1=20", "cv:-1", "false" },
    { "map:1=10,1=20", "cn:-1", "false" },
    { "map:1=10,1=20", "cv:~", "!NullPointerException" },
    { "map:1=10,1=20", "cn:~", "!NullPointerException" },
    { "map:1=10,1=20", "do:p:1=10", "20" },
    { "map:1=10,1=20", "do:p:~=10", "!NullPointerException" },
    { "map:1=10,1=20", "do:p:1=~", "!NullPointerException" },
    { "map:1=10,1=20", "do:rm:1", "20" },
    { "map:1=10,1=20", "do:rm:~", "!NullPointerException" },
    { "map:1=10,1=20", "do:cl", "done" },
    { "map:1=10,1=20", "do:pa:1=10", "done" },
    { "map:1=10,1=20", "do:pa:~", "!NullPointerException" },
    { "new;p:~=10", "str", "!NullPointerException" },
    { "new;p:~=10", "size", "!NullPointerException" },
    { "new;p:~=10", "empty", "!NullPointerException" },
    { "new;p:~=10", "hash", "!NullPointerException" },
    { "new;p:~=10", "eqself", "!NullPointerException" },
    { "new;p:~=10", "it", "!NullPointerException" },
    { "new;p:~=10", "ks", "!NullPointerException" },
    { "new;p:~=10", "vs", "!NullPointerException" },
    { "new;p:~=10", "ek", "!NullPointerException" },
    { "new;p:~=10", "ev", "!NullPointerException" },
    { "new;p:~=10", "get:0", "!NullPointerException" },
    { "new;p:~=10", "ck:0", "!NullPointerException" },
    { "new;p:~=10", "get:1", "!NullPointerException" },
    { "new;p:~=10", "ck:1", "!NullPointerException" },
    { "new;p:~=10", "get:2", "!NullPointerException" },
    { "new;p:~=10", "ck:2", "!NullPointerException" },
    { "new;p:~=10", "get:3", "!NullPointerException" },
    { "new;p:~=10", "ck:3", "!NullPointerException" },
    { "new;p:~=10", "get:5", "!NullPointerException" },
    { "new;p:~=10", "ck:5", "!NullPointerException" },
    { "new;p:~=10", "get:9", "!NullPointerException" },
    { "new;p:~=10", "ck:9", "!NullPointerException" },
    { "new;p:~=10", "get:11", "!NullPointerException" },
    { "new;p:~=10", "ck:11", "!NullPointerException" },
    { "new;p:~=10", "get:12", "!NullPointerException" },
    { "new;p:~=10", "ck:12", "!NullPointerException" },
    { "new;p:~=10", "get:22", "!NullPointerException" },
    { "new;p:~=10", "ck:22", "!NullPointerException" },
    { "new;p:~=10", "get:23", "!NullPointerException" },
    { "new;p:~=10", "ck:23", "!NullPointerException" },
    { "new;p:~=10", "get:100", "!NullPointerException" },
    { "new;p:~=10", "ck:100", "!NullPointerException" },
    { "new;p:~=10", "get:-1", "!NullPointerException" },
    { "new;p:~=10", "ck:-1", "!NullPointerException" },
    { "new;p:~=10", "get:~", "!NullPointerException" },
    { "new;p:~=10", "ck:~", "!NullPointerException" },
    { "new;p:~=10", "cv:10", "!NullPointerException" },
    { "new;p:~=10", "cn:10", "!NullPointerException" },
    { "new;p:~=10", "cv:20", "!NullPointerException" },
    { "new;p:~=10", "cn:20", "!NullPointerException" },
    { "new;p:~=10", "cv:30", "!NullPointerException" },
    { "new;p:~=10", "cn:30", "!NullPointerException" },
    { "new;p:~=10", "cv:99", "!NullPointerException" },
    { "new;p:~=10", "cn:99", "!NullPointerException" },
    { "new;p:~=10", "cv:0", "!NullPointerException" },
    { "new;p:~=10", "cn:0", "!NullPointerException" },
    { "new;p:~=10", "cv:50", "!NullPointerException" },
    { "new;p:~=10", "cn:50", "!NullPointerException" },
    { "new;p:~=10", "cv:100", "!NullPointerException" },
    { "new;p:~=10", "cn:100", "!NullPointerException" },
    { "new;p:~=10", "cv:-1", "!NullPointerException" },
    { "new;p:~=10", "cn:-1", "!NullPointerException" },
    { "new;p:~=10", "cv:~", "!NullPointerException" },
    { "new;p:~=10", "cn:~", "!NullPointerException" },
    { "new;p:1=~", "str", "!NullPointerException" },
    { "new;p:1=~", "size", "!NullPointerException" },
    { "new;p:1=~", "empty", "!NullPointerException" },
    { "new;p:1=~", "hash", "!NullPointerException" },
    { "new;p:1=~", "eqself", "!NullPointerException" },
    { "new;p:1=~", "it", "!NullPointerException" },
    { "new;p:1=~", "ks", "!NullPointerException" },
    { "new;p:1=~", "vs", "!NullPointerException" },
    { "new;p:1=~", "ek", "!NullPointerException" },
    { "new;p:1=~", "ev", "!NullPointerException" },
    { "new;p:1=~", "get:0", "!NullPointerException" },
    { "new;p:1=~", "ck:0", "!NullPointerException" },
    { "new;p:1=~", "get:1", "!NullPointerException" },
    { "new;p:1=~", "ck:1", "!NullPointerException" },
    { "new;p:1=~", "get:2", "!NullPointerException" },
    { "new;p:1=~", "ck:2", "!NullPointerException" },
    { "new;p:1=~", "get:3", "!NullPointerException" },
    { "new;p:1=~", "ck:3", "!NullPointerException" },
    { "new;p:1=~", "get:5", "!NullPointerException" },
    { "new;p:1=~", "ck:5", "!NullPointerException" },
    { "new;p:1=~", "get:9", "!NullPointerException" },
    { "new;p:1=~", "ck:9", "!NullPointerException" },
    { "new;p:1=~", "get:11", "!NullPointerException" },
    { "new;p:1=~", "ck:11", "!NullPointerException" },
    { "new;p:1=~", "get:12", "!NullPointerException" },
    { "new;p:1=~", "ck:12", "!NullPointerException" },
    { "new;p:1=~", "get:22", "!NullPointerException" },
    { "new;p:1=~", "ck:22", "!NullPointerException" },
    { "new;p:1=~", "get:23", "!NullPointerException" },
    { "new;p:1=~", "ck:23", "!NullPointerException" },
    { "new;p:1=~", "get:100", "!NullPointerException" },
    { "new;p:1=~", "ck:100", "!NullPointerException" },
    { "new;p:1=~", "get:-1", "!NullPointerException" },
    { "new;p:1=~", "ck:-1", "!NullPointerException" },
    { "new;p:1=~", "get:~", "!NullPointerException" },
    { "new;p:1=~", "ck:~", "!NullPointerException" },
    { "new;p:1=~", "cv:10", "!NullPointerException" },
    { "new;p:1=~", "cn:10", "!NullPointerException" },
    { "new;p:1=~", "cv:20", "!NullPointerException" },
    { "new;p:1=~", "cn:20", "!NullPointerException" },
    { "new;p:1=~", "cv:30", "!NullPointerException" },
    { "new;p:1=~", "cn:30", "!NullPointerException" },
    { "new;p:1=~", "cv:99", "!NullPointerException" },
    { "new;p:1=~", "cn:99", "!NullPointerException" },
    { "new;p:1=~", "cv:0", "!NullPointerException" },
    { "new;p:1=~", "cn:0", "!NullPointerException" },
    { "new;p:1=~", "cv:50", "!NullPointerException" },
    { "new;p:1=~", "cn:50", "!NullPointerException" },
    { "new;p:1=~", "cv:100", "!NullPointerException" },
    { "new;p:1=~", "cn:100", "!NullPointerException" },
    { "new;p:1=~", "cv:-1", "!NullPointerException" },
    { "new;p:1=~", "cn:-1", "!NullPointerException" },
    { "new;p:1=~", "cv:~", "!NullPointerException" },
    { "new;p:1=~", "cn:~", "!NullPointerException" },
    { "new;p:~=~", "str", "!NullPointerException" },
    { "new;p:~=~", "size", "!NullPointerException" },
    { "new;p:~=~", "empty", "!NullPointerException" },
    { "new;p:~=~", "hash", "!NullPointerException" },
    { "new;p:~=~", "eqself", "!NullPointerException" },
    { "new;p:~=~", "it", "!NullPointerException" },
    { "new;p:~=~", "ks", "!NullPointerException" },
    { "new;p:~=~", "vs", "!NullPointerException" },
    { "new;p:~=~", "ek", "!NullPointerException" },
    { "new;p:~=~", "ev", "!NullPointerException" },
    { "new;p:~=~", "get:0", "!NullPointerException" },
    { "new;p:~=~", "ck:0", "!NullPointerException" },
    { "new;p:~=~", "get:1", "!NullPointerException" },
    { "new;p:~=~", "ck:1", "!NullPointerException" },
    { "new;p:~=~", "get:2", "!NullPointerException" },
    { "new;p:~=~", "ck:2", "!NullPointerException" },
    { "new;p:~=~", "get:3", "!NullPointerException" },
    { "new;p:~=~", "ck:3", "!NullPointerException" },
    { "new;p:~=~", "get:5", "!NullPointerException" },
    { "new;p:~=~", "ck:5", "!NullPointerException" },
    { "new;p:~=~", "get:9", "!NullPointerException" },
    { "new;p:~=~", "ck:9", "!NullPointerException" },
    { "new;p:~=~", "get:11", "!NullPointerException" },
    { "new;p:~=~", "ck:11", "!NullPointerException" },
    { "new;p:~=~", "get:12", "!NullPointerException" },
    { "new;p:~=~", "ck:12", "!NullPointerException" },
    { "new;p:~=~", "get:22", "!NullPointerException" },
    { "new;p:~=~", "ck:22", "!NullPointerException" },
    { "new;p:~=~", "get:23", "!NullPointerException" },
    { "new;p:~=~", "ck:23", "!NullPointerException" },
    { "new;p:~=~", "get:100", "!NullPointerException" },
    { "new;p:~=~", "ck:100", "!NullPointerException" },
    { "new;p:~=~", "get:-1", "!NullPointerException" },
    { "new;p:~=~", "ck:-1", "!NullPointerException" },
    { "new;p:~=~", "get:~", "!NullPointerException" },
    { "new;p:~=~", "ck:~", "!NullPointerException" },
    { "new;p:~=~", "cv:10", "!NullPointerException" },
    { "new;p:~=~", "cn:10", "!NullPointerException" },
    { "new;p:~=~", "cv:20", "!NullPointerException" },
    { "new;p:~=~", "cn:20", "!NullPointerException" },
    { "new;p:~=~", "cv:30", "!NullPointerException" },
    { "new;p:~=~", "cn:30", "!NullPointerException" },
    { "new;p:~=~", "cv:99", "!NullPointerException" },
    { "new;p:~=~", "cn:99", "!NullPointerException" },
    { "new;p:~=~", "cv:0", "!NullPointerException" },
    { "new;p:~=~", "cn:0", "!NullPointerException" },
    { "new;p:~=~", "cv:50", "!NullPointerException" },
    { "new;p:~=~", "cn:50", "!NullPointerException" },
    { "new;p:~=~", "cv:100", "!NullPointerException" },
    { "new;p:~=~", "cn:100", "!NullPointerException" },
    { "new;p:~=~", "cv:-1", "!NullPointerException" },
    { "new;p:~=~", "cn:-1", "!NullPointerException" },
    { "new;p:~=~", "cv:~", "!NullPointerException" },
    { "new;p:~=~", "cn:~", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "str", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "size", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "empty", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "hash", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "eqself", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "it", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ks", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "vs", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ek", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ev", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:0", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:0", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:1", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:1", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:2", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:2", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:3", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:3", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:5", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:5", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:9", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:9", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:11", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:11", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:12", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:12", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:22", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:22", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:23", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:23", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:100", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:100", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:-1", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:-1", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:~", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:~", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cv:10", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cn:10", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cv:20", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cn:20", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cv:30", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cn:30", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cv:99", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cn:99", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cv:0", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cn:0", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cv:50", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cn:50", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cv:100", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cn:100", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cv:-1", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cn:-1", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cv:~", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "cn:~", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "str", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "size", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "empty", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "hash", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "eqself", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "it", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ks", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "vs", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ek", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ev", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:0", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:0", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:1", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:1", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:2", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:2", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:3", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:3", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:5", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:5", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:9", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:9", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:11", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:11", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:12", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:12", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:22", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:22", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:23", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:23", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:100", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:100", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:-1", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:-1", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:~", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:~", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cv:10", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cn:10", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cv:20", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cn:20", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cv:30", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cn:30", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cv:99", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cn:99", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cv:0", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cn:0", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cv:50", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cn:50", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cv:100", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cn:100", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cv:-1", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cn:-1", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cv:~", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rm:~", "str", "!NullPointerException" },
    { "new;p:1=10;rm:~", "size", "!NullPointerException" },
    { "new;p:1=10;rm:~", "empty", "!NullPointerException" },
    { "new;p:1=10;rm:~", "hash", "!NullPointerException" },
    { "new;p:1=10;rm:~", "eqself", "!NullPointerException" },
    { "new;p:1=10;rm:~", "it", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ks", "!NullPointerException" },
    { "new;p:1=10;rm:~", "vs", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ek", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ev", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:0", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:0", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:1", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:1", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:2", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:2", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:3", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:3", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:5", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:5", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:9", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:9", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:11", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:11", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:12", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:12", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:22", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:22", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:23", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:23", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:100", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:100", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:-1", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:-1", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:~", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cv:10", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cn:10", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cv:20", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cn:20", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cv:30", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cn:30", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cv:99", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cn:99", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cv:0", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cn:0", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cv:50", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cn:50", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cv:100", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cn:100", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cv:-1", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cn:-1", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rm:~", "cn:~", "!NullPointerException" },
    { "new;p:1=10", "str", "{1=10}" },
    { "new;p:1=10", "size", "1" },
    { "new;p:1=10", "empty", "false" },
    { "new;p:1=10", "hash", "11" },
    { "new;p:1=10", "eqself", "true" },
    { "new;p:1=10", "it", "1=10" },
    { "new;p:1=10", "ks", "1" },
    { "new;p:1=10", "vs", "10" },
    { "new;p:1=10", "ek", "1" },
    { "new;p:1=10", "ev", "10" },
    { "new;p:1=10", "get:0", "~" },
    { "new;p:1=10", "ck:0", "false" },
    { "new;p:1=10", "get:1", "10" },
    { "new;p:1=10", "ck:1", "true" },
    { "new;p:1=10", "get:2", "~" },
    { "new;p:1=10", "ck:2", "false" },
    { "new;p:1=10", "get:3", "~" },
    { "new;p:1=10", "ck:3", "false" },
    { "new;p:1=10", "get:5", "~" },
    { "new;p:1=10", "ck:5", "false" },
    { "new;p:1=10", "get:9", "~" },
    { "new;p:1=10", "ck:9", "false" },
    { "new;p:1=10", "get:11", "~" },
    { "new;p:1=10", "ck:11", "false" },
    { "new;p:1=10", "get:12", "~" },
    { "new;p:1=10", "ck:12", "false" },
    { "new;p:1=10", "get:22", "~" },
    { "new;p:1=10", "ck:22", "false" },
    { "new;p:1=10", "get:23", "~" },
    { "new;p:1=10", "ck:23", "false" },
    { "new;p:1=10", "get:100", "~" },
    { "new;p:1=10", "ck:100", "false" },
    { "new;p:1=10", "get:-1", "~" },
    { "new;p:1=10", "ck:-1", "false" },
    { "new;p:1=10", "get:~", "!NullPointerException" },
    { "new;p:1=10", "ck:~", "!NullPointerException" },
    { "new;p:1=10", "cv:10", "true" },
    { "new;p:1=10", "cn:10", "true" },
    { "new;p:1=10", "cv:20", "false" },
    { "new;p:1=10", "cn:20", "false" },
    { "new;p:1=10", "cv:30", "false" },
    { "new;p:1=10", "cn:30", "false" },
    { "new;p:1=10", "cv:99", "false" },
    { "new;p:1=10", "cn:99", "false" },
    { "new;p:1=10", "cv:0", "false" },
    { "new;p:1=10", "cn:0", "false" },
    { "new;p:1=10", "cv:50", "false" },
    { "new;p:1=10", "cn:50", "false" },
    { "new;p:1=10", "cv:100", "false" },
    { "new;p:1=10", "cn:100", "false" },
    { "new;p:1=10", "cv:-1", "false" },
    { "new;p:1=10", "cn:-1", "false" },
    { "new;p:1=10", "cv:~", "!NullPointerException" },
    { "new;p:1=10", "cn:~", "!NullPointerException" },
    { "new;p:1=10", "do:p:1=10", "10" },
    { "new;p:1=10", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10", "do:rm:1", "10" },
    { "new;p:1=10", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10", "do:cl", "done" },
    { "new;p:1=10", "do:pa:1=10", "done" },
    { "new;p:1=10", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;p:1=99", "str", "{1=99}" },
    { "new;p:1=10;p:1=99", "size", "1" },
    { "new;p:1=10;p:1=99", "empty", "false" },
    { "new;p:1=10;p:1=99", "hash", "98" },
    { "new;p:1=10;p:1=99", "eqself", "true" },
    { "new;p:1=10;p:1=99", "it", "1=99" },
    { "new;p:1=10;p:1=99", "ks", "1" },
    { "new;p:1=10;p:1=99", "vs", "99" },
    { "new;p:1=10;p:1=99", "ek", "1" },
    { "new;p:1=10;p:1=99", "ev", "99" },
    { "new;p:1=10;p:1=99", "get:0", "~" },
    { "new;p:1=10;p:1=99", "ck:0", "false" },
    { "new;p:1=10;p:1=99", "get:1", "99" },
    { "new;p:1=10;p:1=99", "ck:1", "true" },
    { "new;p:1=10;p:1=99", "get:2", "~" },
    { "new;p:1=10;p:1=99", "ck:2", "false" },
    { "new;p:1=10;p:1=99", "get:3", "~" },
    { "new;p:1=10;p:1=99", "ck:3", "false" },
    { "new;p:1=10;p:1=99", "get:5", "~" },
    { "new;p:1=10;p:1=99", "ck:5", "false" },
    { "new;p:1=10;p:1=99", "get:9", "~" },
    { "new;p:1=10;p:1=99", "ck:9", "false" },
    { "new;p:1=10;p:1=99", "get:11", "~" },
    { "new;p:1=10;p:1=99", "ck:11", "false" },
    { "new;p:1=10;p:1=99", "get:12", "~" },
    { "new;p:1=10;p:1=99", "ck:12", "false" },
    { "new;p:1=10;p:1=99", "get:22", "~" },
    { "new;p:1=10;p:1=99", "ck:22", "false" },
    { "new;p:1=10;p:1=99", "get:23", "~" },
    { "new;p:1=10;p:1=99", "ck:23", "false" },
    { "new;p:1=10;p:1=99", "get:100", "~" },
    { "new;p:1=10;p:1=99", "ck:100", "false" },
    { "new;p:1=10;p:1=99", "get:-1", "~" },
    { "new;p:1=10;p:1=99", "ck:-1", "false" },
    { "new;p:1=10;p:1=99", "get:~", "!NullPointerException" },
    { "new;p:1=10;p:1=99", "ck:~", "!NullPointerException" },
    { "new;p:1=10;p:1=99", "cv:10", "false" },
    { "new;p:1=10;p:1=99", "cn:10", "false" },
    { "new;p:1=10;p:1=99", "cv:20", "false" },
    { "new;p:1=10;p:1=99", "cn:20", "false" },
    { "new;p:1=10;p:1=99", "cv:30", "false" },
    { "new;p:1=10;p:1=99", "cn:30", "false" },
    { "new;p:1=10;p:1=99", "cv:99", "true" },
    { "new;p:1=10;p:1=99", "cn:99", "true" },
    { "new;p:1=10;p:1=99", "cv:0", "false" },
    { "new;p:1=10;p:1=99", "cn:0", "false" },
    { "new;p:1=10;p:1=99", "cv:50", "false" },
    { "new;p:1=10;p:1=99", "cn:50", "false" },
    { "new;p:1=10;p:1=99", "cv:100", "false" },
    { "new;p:1=10;p:1=99", "cn:100", "false" },
    { "new;p:1=10;p:1=99", "cv:-1", "false" },
    { "new;p:1=10;p:1=99", "cn:-1", "false" },
    { "new;p:1=10;p:1=99", "cv:~", "!NullPointerException" },
    { "new;p:1=10;p:1=99", "cn:~", "!NullPointerException" },
    { "new;p:1=10;p:1=99", "do:p:1=10", "99" },
    { "new;p:1=10;p:1=99", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;p:1=99", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;p:1=99", "do:rm:1", "99" },
    { "new;p:1=10;p:1=99", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;p:1=99", "do:cl", "done" },
    { "new;p:1=10;p:1=99", "do:pa:1=10", "done" },
    { "new;p:1=10;p:1=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;p:2=20;p:3=30", "str", "{3=30, 2=20, 1=10}" },
    { "new;p:1=10;p:2=20;p:3=30", "size", "3" },
    { "new;p:1=10;p:2=20;p:3=30", "empty", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "hash", "62" },
    { "new;p:1=10;p:2=20;p:3=30", "eqself", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "it", "3=30,2=20,1=10" },
    { "new;p:1=10;p:2=20;p:3=30", "ks", "3,2,1" },
    { "new;p:1=10;p:2=20;p:3=30", "vs", "30,20,10" },
    { "new;p:1=10;p:2=20;p:3=30", "ek", "3,2,1" },
    { "new;p:1=10;p:2=20;p:3=30", "ev", "30,20,10" },
    { "new;p:1=10;p:2=20;p:3=30", "get:0", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:0", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:1", "10" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:1", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "get:2", "20" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:2", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "get:3", "30" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:3", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "get:5", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:5", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:9", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:9", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:11", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:11", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:12", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:12", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:22", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:22", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:23", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:23", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:100", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:100", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:-1", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:-1", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:~", "!NullPointerException" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:~", "!NullPointerException" },
    { "new;p:1=10;p:2=20;p:3=30", "cv:10", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "cn:10", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "cv:20", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "cn:20", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "cv:30", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "cn:30", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "cv:99", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "cn:99", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "cv:0", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "cn:0", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "cv:50", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "cn:50", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "cv:100", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "cn:100", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "cv:-1", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "cn:-1", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "cv:~", "!NullPointerException" },
    { "new;p:1=10;p:2=20;p:3=30", "cn:~", "!NullPointerException" },
    { "new;p:1=10;p:2=20;p:3=30", "do:p:1=10", "10" },
    { "new;p:1=10;p:2=20;p:3=30", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;p:2=20;p:3=30", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;p:2=20;p:3=30", "do:rm:1", "10" },
    { "new;p:1=10;p:2=20;p:3=30", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;p:2=20;p:3=30", "do:cl", "done" },
    { "new;p:1=10;p:2=20;p:3=30", "do:pa:1=10", "done" },
    { "new;p:1=10;p:2=20;p:3=30", "do:pa:~", "!NullPointerException" },
    { "new;p:5=50;p:3=30;p:1=10", "str", "{5=50, 3=30, 1=10}" },
    { "new;p:5=50;p:3=30;p:1=10", "size", "3" },
    { "new;p:5=50;p:3=30;p:1=10", "empty", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "hash", "95" },
    { "new;p:5=50;p:3=30;p:1=10", "eqself", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "it", "5=50,3=30,1=10" },
    { "new;p:5=50;p:3=30;p:1=10", "ks", "5,3,1" },
    { "new;p:5=50;p:3=30;p:1=10", "vs", "50,30,10" },
    { "new;p:5=50;p:3=30;p:1=10", "ek", "5,3,1" },
    { "new;p:5=50;p:3=30;p:1=10", "ev", "50,30,10" },
    { "new;p:5=50;p:3=30;p:1=10", "get:0", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:0", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:1", "10" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:1", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "get:2", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:2", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:3", "30" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:3", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "get:5", "50" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:5", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "get:9", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:9", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:11", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:11", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:12", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:12", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:22", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:22", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:23", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:23", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:100", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:100", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:-1", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:-1", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:~", "!NullPointerException" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:~", "!NullPointerException" },
    { "new;p:5=50;p:3=30;p:1=10", "cv:10", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "cn:10", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "cv:20", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "cn:20", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "cv:30", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "cn:30", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "cv:99", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "cn:99", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "cv:0", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "cn:0", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "cv:50", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "cn:50", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "cv:100", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "cn:100", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "cv:-1", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "cn:-1", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "cv:~", "!NullPointerException" },
    { "new;p:5=50;p:3=30;p:1=10", "cn:~", "!NullPointerException" },
    { "new;p:5=50;p:3=30;p:1=10", "do:p:1=10", "10" },
    { "new;p:5=50;p:3=30;p:1=10", "do:p:~=10", "!NullPointerException" },
    { "new;p:5=50;p:3=30;p:1=10", "do:p:1=~", "!NullPointerException" },
    { "new;p:5=50;p:3=30;p:1=10", "do:rm:1", "10" },
    { "new;p:5=50;p:3=30;p:1=10", "do:rm:~", "!NullPointerException" },
    { "new;p:5=50;p:3=30;p:1=10", "do:cl", "done" },
    { "new;p:5=50;p:3=30;p:1=10", "do:pa:1=10", "done" },
    { "new;p:5=50;p:3=30;p:1=10", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rm:1", "str", "{}" },
    { "new;p:1=10;rm:1", "size", "0" },
    { "new;p:1=10;rm:1", "empty", "true" },
    { "new;p:1=10;rm:1", "hash", "0" },
    { "new;p:1=10;rm:1", "eqself", "true" },
    { "new;p:1=10;rm:1", "it", "" },
    { "new;p:1=10;rm:1", "ks", "" },
    { "new;p:1=10;rm:1", "vs", "" },
    { "new;p:1=10;rm:1", "ek", "" },
    { "new;p:1=10;rm:1", "ev", "" },
    { "new;p:1=10;rm:1", "get:0", "~" },
    { "new;p:1=10;rm:1", "ck:0", "false" },
    { "new;p:1=10;rm:1", "get:1", "~" },
    { "new;p:1=10;rm:1", "ck:1", "false" },
    { "new;p:1=10;rm:1", "get:2", "~" },
    { "new;p:1=10;rm:1", "ck:2", "false" },
    { "new;p:1=10;rm:1", "get:3", "~" },
    { "new;p:1=10;rm:1", "ck:3", "false" },
    { "new;p:1=10;rm:1", "get:5", "~" },
    { "new;p:1=10;rm:1", "ck:5", "false" },
    { "new;p:1=10;rm:1", "get:9", "~" },
    { "new;p:1=10;rm:1", "ck:9", "false" },
    { "new;p:1=10;rm:1", "get:11", "~" },
    { "new;p:1=10;rm:1", "ck:11", "false" },
    { "new;p:1=10;rm:1", "get:12", "~" },
    { "new;p:1=10;rm:1", "ck:12", "false" },
    { "new;p:1=10;rm:1", "get:22", "~" },
    { "new;p:1=10;rm:1", "ck:22", "false" },
    { "new;p:1=10;rm:1", "get:23", "~" },
    { "new;p:1=10;rm:1", "ck:23", "false" },
    { "new;p:1=10;rm:1", "get:100", "~" },
    { "new;p:1=10;rm:1", "ck:100", "false" },
    { "new;p:1=10;rm:1", "get:-1", "~" },
    { "new;p:1=10;rm:1", "ck:-1", "false" },
    { "new;p:1=10;rm:1", "get:~", "!NullPointerException" },
    { "new;p:1=10;rm:1", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rm:1", "cv:10", "false" },
    { "new;p:1=10;rm:1", "cn:10", "false" },
    { "new;p:1=10;rm:1", "cv:20", "false" },
    { "new;p:1=10;rm:1", "cn:20", "false" },
    { "new;p:1=10;rm:1", "cv:30", "false" },
    { "new;p:1=10;rm:1", "cn:30", "false" },
    { "new;p:1=10;rm:1", "cv:99", "false" },
    { "new;p:1=10;rm:1", "cn:99", "false" },
    { "new;p:1=10;rm:1", "cv:0", "false" },
    { "new;p:1=10;rm:1", "cn:0", "false" },
    { "new;p:1=10;rm:1", "cv:50", "false" },
    { "new;p:1=10;rm:1", "cn:50", "false" },
    { "new;p:1=10;rm:1", "cv:100", "false" },
    { "new;p:1=10;rm:1", "cn:100", "false" },
    { "new;p:1=10;rm:1", "cv:-1", "false" },
    { "new;p:1=10;rm:1", "cn:-1", "false" },
    { "new;p:1=10;rm:1", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rm:1", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rm:1", "do:p:1=10", "~" },
    { "new;p:1=10;rm:1", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;rm:1", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;rm:1", "do:rm:1", "~" },
    { "new;p:1=10;rm:1", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;rm:1", "do:cl", "done" },
    { "new;p:1=10;rm:1", "do:pa:1=10", "done" },
    { "new;p:1=10;rm:1", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rm:9", "str", "{1=10}" },
    { "new;p:1=10;rm:9", "size", "1" },
    { "new;p:1=10;rm:9", "empty", "false" },
    { "new;p:1=10;rm:9", "hash", "11" },
    { "new;p:1=10;rm:9", "eqself", "true" },
    { "new;p:1=10;rm:9", "it", "1=10" },
    { "new;p:1=10;rm:9", "ks", "1" },
    { "new;p:1=10;rm:9", "vs", "10" },
    { "new;p:1=10;rm:9", "ek", "1" },
    { "new;p:1=10;rm:9", "ev", "10" },
    { "new;p:1=10;rm:9", "get:0", "~" },
    { "new;p:1=10;rm:9", "ck:0", "false" },
    { "new;p:1=10;rm:9", "get:1", "10" },
    { "new;p:1=10;rm:9", "ck:1", "true" },
    { "new;p:1=10;rm:9", "get:2", "~" },
    { "new;p:1=10;rm:9", "ck:2", "false" },
    { "new;p:1=10;rm:9", "get:3", "~" },
    { "new;p:1=10;rm:9", "ck:3", "false" },
    { "new;p:1=10;rm:9", "get:5", "~" },
    { "new;p:1=10;rm:9", "ck:5", "false" },
    { "new;p:1=10;rm:9", "get:9", "~" },
    { "new;p:1=10;rm:9", "ck:9", "false" },
    { "new;p:1=10;rm:9", "get:11", "~" },
    { "new;p:1=10;rm:9", "ck:11", "false" },
    { "new;p:1=10;rm:9", "get:12", "~" },
    { "new;p:1=10;rm:9", "ck:12", "false" },
    { "new;p:1=10;rm:9", "get:22", "~" },
    { "new;p:1=10;rm:9", "ck:22", "false" },
    { "new;p:1=10;rm:9", "get:23", "~" },
    { "new;p:1=10;rm:9", "ck:23", "false" },
    { "new;p:1=10;rm:9", "get:100", "~" },
    { "new;p:1=10;rm:9", "ck:100", "false" },
    { "new;p:1=10;rm:9", "get:-1", "~" },
    { "new;p:1=10;rm:9", "ck:-1", "false" },
    { "new;p:1=10;rm:9", "get:~", "!NullPointerException" },
    { "new;p:1=10;rm:9", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rm:9", "cv:10", "true" },
    { "new;p:1=10;rm:9", "cn:10", "true" },
    { "new;p:1=10;rm:9", "cv:20", "false" },
    { "new;p:1=10;rm:9", "cn:20", "false" },
    { "new;p:1=10;rm:9", "cv:30", "false" },
    { "new;p:1=10;rm:9", "cn:30", "false" },
    { "new;p:1=10;rm:9", "cv:99", "false" },
    { "new;p:1=10;rm:9", "cn:99", "false" },
    { "new;p:1=10;rm:9", "cv:0", "false" },
    { "new;p:1=10;rm:9", "cn:0", "false" },
    { "new;p:1=10;rm:9", "cv:50", "false" },
    { "new;p:1=10;rm:9", "cn:50", "false" },
    { "new;p:1=10;rm:9", "cv:100", "false" },
    { "new;p:1=10;rm:9", "cn:100", "false" },
    { "new;p:1=10;rm:9", "cv:-1", "false" },
    { "new;p:1=10;rm:9", "cn:-1", "false" },
    { "new;p:1=10;rm:9", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rm:9", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rm:9", "do:p:1=10", "10" },
    { "new;p:1=10;rm:9", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;rm:9", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;rm:9", "do:rm:1", "10" },
    { "new;p:1=10;rm:9", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;rm:9", "do:cl", "done" },
    { "new;p:1=10;rm:9", "do:pa:1=10", "done" },
    { "new;p:1=10;rm:9", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "str", "{2=20, 1=99}" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "size", "2" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "empty", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "hash", "120" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "eqself", "true" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "it", "2=20,1=99" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ks", "2,1" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "vs", "20,99" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ek", "2,1" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ev", "20,99" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:0", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:0", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:1", "99" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:1", "true" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:2", "20" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:2", "true" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:3", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:3", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:5", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:5", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:9", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:9", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:11", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:11", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:12", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:12", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:22", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:22", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:23", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:23", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:100", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:100", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:-1", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:-1", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cv:10", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cn:10", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cv:20", "true" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cn:20", "true" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cv:30", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cn:30", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cv:99", "true" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cn:99", "true" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cv:0", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cn:0", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cv:50", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cn:50", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cv:100", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cn:100", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cv:-1", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cn:-1", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:p:1=10", "99" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:rm:1", "99" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:cl", "done" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl", "str", "{}" },
    { "new;p:1=10,2=20;cl", "size", "0" },
    { "new;p:1=10,2=20;cl", "empty", "true" },
    { "new;p:1=10,2=20;cl", "hash", "0" },
    { "new;p:1=10,2=20;cl", "eqself", "true" },
    { "new;p:1=10,2=20;cl", "it", "" },
    { "new;p:1=10,2=20;cl", "ks", "" },
    { "new;p:1=10,2=20;cl", "vs", "" },
    { "new;p:1=10,2=20;cl", "ek", "" },
    { "new;p:1=10,2=20;cl", "ev", "" },
    { "new;p:1=10,2=20;cl", "get:0", "~" },
    { "new;p:1=10,2=20;cl", "ck:0", "false" },
    { "new;p:1=10,2=20;cl", "get:1", "~" },
    { "new;p:1=10,2=20;cl", "ck:1", "false" },
    { "new;p:1=10,2=20;cl", "get:2", "~" },
    { "new;p:1=10,2=20;cl", "ck:2", "false" },
    { "new;p:1=10,2=20;cl", "get:3", "~" },
    { "new;p:1=10,2=20;cl", "ck:3", "false" },
    { "new;p:1=10,2=20;cl", "get:5", "~" },
    { "new;p:1=10,2=20;cl", "ck:5", "false" },
    { "new;p:1=10,2=20;cl", "get:9", "~" },
    { "new;p:1=10,2=20;cl", "ck:9", "false" },
    { "new;p:1=10,2=20;cl", "get:11", "~" },
    { "new;p:1=10,2=20;cl", "ck:11", "false" },
    { "new;p:1=10,2=20;cl", "get:12", "~" },
    { "new;p:1=10,2=20;cl", "ck:12", "false" },
    { "new;p:1=10,2=20;cl", "get:22", "~" },
    { "new;p:1=10,2=20;cl", "ck:22", "false" },
    { "new;p:1=10,2=20;cl", "get:23", "~" },
    { "new;p:1=10,2=20;cl", "ck:23", "false" },
    { "new;p:1=10,2=20;cl", "get:100", "~" },
    { "new;p:1=10,2=20;cl", "ck:100", "false" },
    { "new;p:1=10,2=20;cl", "get:-1", "~" },
    { "new;p:1=10,2=20;cl", "ck:-1", "false" },
    { "new;p:1=10,2=20;cl", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl", "cv:10", "false" },
    { "new;p:1=10,2=20;cl", "cn:10", "false" },
    { "new;p:1=10,2=20;cl", "cv:20", "false" },
    { "new;p:1=10,2=20;cl", "cn:20", "false" },
    { "new;p:1=10,2=20;cl", "cv:30", "false" },
    { "new;p:1=10,2=20;cl", "cn:30", "false" },
    { "new;p:1=10,2=20;cl", "cv:99", "false" },
    { "new;p:1=10,2=20;cl", "cn:99", "false" },
    { "new;p:1=10,2=20;cl", "cv:0", "false" },
    { "new;p:1=10,2=20;cl", "cn:0", "false" },
    { "new;p:1=10,2=20;cl", "cv:50", "false" },
    { "new;p:1=10,2=20;cl", "cn:50", "false" },
    { "new;p:1=10,2=20;cl", "cv:100", "false" },
    { "new;p:1=10,2=20;cl", "cn:100", "false" },
    { "new;p:1=10,2=20;cl", "cv:-1", "false" },
    { "new;p:1=10,2=20;cl", "cn:-1", "false" },
    { "new;p:1=10,2=20;cl", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl", "do:p:1=10", "~" },
    { "new;p:1=10,2=20;cl", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20;cl", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl", "do:rm:1", "~" },
    { "new;p:1=10,2=20;cl", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl", "do:cl", "done" },
    { "new;p:1=10,2=20;cl", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20;cl", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl;p:3=30", "str", "{3=30}" },
    { "new;p:1=10,2=20;cl;p:3=30", "size", "1" },
    { "new;p:1=10,2=20;cl;p:3=30", "empty", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "hash", "29" },
    { "new;p:1=10,2=20;cl;p:3=30", "eqself", "true" },
    { "new;p:1=10,2=20;cl;p:3=30", "it", "3=30" },
    { "new;p:1=10,2=20;cl;p:3=30", "ks", "3" },
    { "new;p:1=10,2=20;cl;p:3=30", "vs", "30" },
    { "new;p:1=10,2=20;cl;p:3=30", "ek", "3" },
    { "new;p:1=10,2=20;cl;p:3=30", "ev", "30" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:0", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:0", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:1", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:1", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:2", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:2", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:3", "30" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:3", "true" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:5", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:5", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:9", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:9", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:11", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:11", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:12", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:12", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:22", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:22", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:23", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:23", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:100", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:100", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:-1", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:-1", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl;p:3=30", "cv:10", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cn:10", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cv:20", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cn:20", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cv:30", "true" },
    { "new;p:1=10,2=20;cl;p:3=30", "cn:30", "true" },
    { "new;p:1=10,2=20;cl;p:3=30", "cv:99", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cn:99", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cv:0", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cn:0", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cv:50", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cn:50", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cv:100", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cn:100", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cv:-1", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cn:-1", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl;p:3=30", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:p:1=10", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:rm:1", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:cl", "done" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:3=30", "str", "{3=30, 2=20, 1=10}" },
    { "new;p:1=10,2=20;pa:3=30", "size", "3" },
    { "new;p:1=10,2=20;pa:3=30", "empty", "false" },
    { "new;p:1=10,2=20;pa:3=30", "hash", "62" },
    { "new;p:1=10,2=20;pa:3=30", "eqself", "true" },
    { "new;p:1=10,2=20;pa:3=30", "it", "3=30,2=20,1=10" },
    { "new;p:1=10,2=20;pa:3=30", "ks", "3,2,1" },
    { "new;p:1=10,2=20;pa:3=30", "vs", "30,20,10" },
    { "new;p:1=10,2=20;pa:3=30", "ek", "3,2,1" },
    { "new;p:1=10,2=20;pa:3=30", "ev", "30,20,10" },
    { "new;p:1=10,2=20;pa:3=30", "get:0", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:0", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:1", "10" },
    { "new;p:1=10,2=20;pa:3=30", "ck:1", "true" },
    { "new;p:1=10,2=20;pa:3=30", "get:2", "20" },
    { "new;p:1=10,2=20;pa:3=30", "ck:2", "true" },
    { "new;p:1=10,2=20;pa:3=30", "get:3", "30" },
    { "new;p:1=10,2=20;pa:3=30", "ck:3", "true" },
    { "new;p:1=10,2=20;pa:3=30", "get:5", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:5", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:9", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:9", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:11", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:11", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:12", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:12", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:22", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:22", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:23", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:23", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:100", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:100", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:-1", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:-1", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:3=30", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:3=30", "cv:10", "true" },
    { "new;p:1=10,2=20;pa:3=30", "cn:10", "true" },
    { "new;p:1=10,2=20;pa:3=30", "cv:20", "true" },
    { "new;p:1=10,2=20;pa:3=30", "cn:20", "true" },
    { "new;p:1=10,2=20;pa:3=30", "cv:30", "true" },
    { "new;p:1=10,2=20;pa:3=30", "cn:30", "true" },
    { "new;p:1=10,2=20;pa:3=30", "cv:99", "false" },
    { "new;p:1=10,2=20;pa:3=30", "cn:99", "false" },
    { "new;p:1=10,2=20;pa:3=30", "cv:0", "false" },
    { "new;p:1=10,2=20;pa:3=30", "cn:0", "false" },
    { "new;p:1=10,2=20;pa:3=30", "cv:50", "false" },
    { "new;p:1=10,2=20;pa:3=30", "cn:50", "false" },
    { "new;p:1=10,2=20;pa:3=30", "cv:100", "false" },
    { "new;p:1=10,2=20;pa:3=30", "cn:100", "false" },
    { "new;p:1=10,2=20;pa:3=30", "cv:-1", "false" },
    { "new;p:1=10,2=20;pa:3=30", "cn:-1", "false" },
    { "new;p:1=10,2=20;pa:3=30", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:3=30", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:3=30", "do:p:1=10", "10" },
    { "new;p:1=10,2=20;pa:3=30", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:3=30", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:3=30", "do:rm:1", "10" },
    { "new;p:1=10,2=20;pa:3=30", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:3=30", "do:cl", "done" },
    { "new;p:1=10,2=20;pa:3=30", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20;pa:3=30", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "str", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "size", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "empty", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "hash", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "eqself", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "it", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ks", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "vs", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ek", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ev", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:0", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:0", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:1", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:1", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:2", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:2", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:3", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:3", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:5", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:5", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:9", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:9", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:11", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:11", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:12", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:12", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:22", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:22", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:23", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:23", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:100", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:100", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:-1", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:-1", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cv:10", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cn:10", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cv:20", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cn:20", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cv:30", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cn:30", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cv:99", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cn:99", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cv:0", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cn:0", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cv:50", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cn:50", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cv:100", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cn:100", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cv:-1", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cn:-1", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:2=99", "str", "{2=99, 1=10}" },
    { "new;p:1=10,2=20;pa:2=99", "size", "2" },
    { "new;p:1=10,2=20;pa:2=99", "empty", "false" },
    { "new;p:1=10,2=20;pa:2=99", "hash", "108" },
    { "new;p:1=10,2=20;pa:2=99", "eqself", "true" },
    { "new;p:1=10,2=20;pa:2=99", "it", "2=99,1=10" },
    { "new;p:1=10,2=20;pa:2=99", "ks", "2,1" },
    { "new;p:1=10,2=20;pa:2=99", "vs", "99,10" },
    { "new;p:1=10,2=20;pa:2=99", "ek", "2,1" },
    { "new;p:1=10,2=20;pa:2=99", "ev", "99,10" },
    { "new;p:1=10,2=20;pa:2=99", "get:0", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:0", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:1", "10" },
    { "new;p:1=10,2=20;pa:2=99", "ck:1", "true" },
    { "new;p:1=10,2=20;pa:2=99", "get:2", "99" },
    { "new;p:1=10,2=20;pa:2=99", "ck:2", "true" },
    { "new;p:1=10,2=20;pa:2=99", "get:3", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:3", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:5", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:5", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:9", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:9", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:11", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:11", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:12", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:12", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:22", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:22", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:23", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:23", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:100", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:100", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:-1", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:-1", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:2=99", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:2=99", "cv:10", "true" },
    { "new;p:1=10,2=20;pa:2=99", "cn:10", "true" },
    { "new;p:1=10,2=20;pa:2=99", "cv:20", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cn:20", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cv:30", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cn:30", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cv:99", "true" },
    { "new;p:1=10,2=20;pa:2=99", "cn:99", "true" },
    { "new;p:1=10,2=20;pa:2=99", "cv:0", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cn:0", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cv:50", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cn:50", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cv:100", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cn:100", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cv:-1", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cn:-1", "false" },
    { "new;p:1=10,2=20;pa:2=99", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:2=99", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:2=99", "do:p:1=10", "10" },
    { "new;p:1=10,2=20;pa:2=99", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:2=99", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:2=99", "do:rm:1", "10" },
    { "new;p:1=10,2=20;pa:2=99", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:2=99", "do:cl", "done" },
    { "new;p:1=10,2=20;pa:2=99", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20;pa:2=99", "do:pa:~", "!NullPointerException" },
    { "map:1=10,2=20;p:3=30", "str", "{3=30, 2=20, 1=10}" },
    { "map:1=10,2=20;p:3=30", "size", "3" },
    { "map:1=10,2=20;p:3=30", "empty", "false" },
    { "map:1=10,2=20;p:3=30", "hash", "62" },
    { "map:1=10,2=20;p:3=30", "eqself", "true" },
    { "map:1=10,2=20;p:3=30", "it", "3=30,2=20,1=10" },
    { "map:1=10,2=20;p:3=30", "ks", "3,2,1" },
    { "map:1=10,2=20;p:3=30", "vs", "30,20,10" },
    { "map:1=10,2=20;p:3=30", "ek", "3,2,1" },
    { "map:1=10,2=20;p:3=30", "ev", "30,20,10" },
    { "map:1=10,2=20;p:3=30", "get:0", "~" },
    { "map:1=10,2=20;p:3=30", "ck:0", "false" },
    { "map:1=10,2=20;p:3=30", "get:1", "10" },
    { "map:1=10,2=20;p:3=30", "ck:1", "true" },
    { "map:1=10,2=20;p:3=30", "get:2", "20" },
    { "map:1=10,2=20;p:3=30", "ck:2", "true" },
    { "map:1=10,2=20;p:3=30", "get:3", "30" },
    { "map:1=10,2=20;p:3=30", "ck:3", "true" },
    { "map:1=10,2=20;p:3=30", "get:5", "~" },
    { "map:1=10,2=20;p:3=30", "ck:5", "false" },
    { "map:1=10,2=20;p:3=30", "get:9", "~" },
    { "map:1=10,2=20;p:3=30", "ck:9", "false" },
    { "map:1=10,2=20;p:3=30", "get:11", "~" },
    { "map:1=10,2=20;p:3=30", "ck:11", "false" },
    { "map:1=10,2=20;p:3=30", "get:12", "~" },
    { "map:1=10,2=20;p:3=30", "ck:12", "false" },
    { "map:1=10,2=20;p:3=30", "get:22", "~" },
    { "map:1=10,2=20;p:3=30", "ck:22", "false" },
    { "map:1=10,2=20;p:3=30", "get:23", "~" },
    { "map:1=10,2=20;p:3=30", "ck:23", "false" },
    { "map:1=10,2=20;p:3=30", "get:100", "~" },
    { "map:1=10,2=20;p:3=30", "ck:100", "false" },
    { "map:1=10,2=20;p:3=30", "get:-1", "~" },
    { "map:1=10,2=20;p:3=30", "ck:-1", "false" },
    { "map:1=10,2=20;p:3=30", "get:~", "!NullPointerException" },
    { "map:1=10,2=20;p:3=30", "ck:~", "!NullPointerException" },
    { "map:1=10,2=20;p:3=30", "cv:10", "true" },
    { "map:1=10,2=20;p:3=30", "cn:10", "true" },
    { "map:1=10,2=20;p:3=30", "cv:20", "true" },
    { "map:1=10,2=20;p:3=30", "cn:20", "true" },
    { "map:1=10,2=20;p:3=30", "cv:30", "true" },
    { "map:1=10,2=20;p:3=30", "cn:30", "true" },
    { "map:1=10,2=20;p:3=30", "cv:99", "false" },
    { "map:1=10,2=20;p:3=30", "cn:99", "false" },
    { "map:1=10,2=20;p:3=30", "cv:0", "false" },
    { "map:1=10,2=20;p:3=30", "cn:0", "false" },
    { "map:1=10,2=20;p:3=30", "cv:50", "false" },
    { "map:1=10,2=20;p:3=30", "cn:50", "false" },
    { "map:1=10,2=20;p:3=30", "cv:100", "false" },
    { "map:1=10,2=20;p:3=30", "cn:100", "false" },
    { "map:1=10,2=20;p:3=30", "cv:-1", "false" },
    { "map:1=10,2=20;p:3=30", "cn:-1", "false" },
    { "map:1=10,2=20;p:3=30", "cv:~", "!NullPointerException" },
    { "map:1=10,2=20;p:3=30", "cn:~", "!NullPointerException" },
    { "map:1=10,2=20;p:3=30", "do:p:1=10", "10" },
    { "map:1=10,2=20;p:3=30", "do:p:~=10", "!NullPointerException" },
    { "map:1=10,2=20;p:3=30", "do:p:1=~", "!NullPointerException" },
    { "map:1=10,2=20;p:3=30", "do:rm:1", "10" },
    { "map:1=10,2=20;p:3=30", "do:rm:~", "!NullPointerException" },
    { "map:1=10,2=20;p:3=30", "do:cl", "done" },
    { "map:1=10,2=20;p:3=30", "do:pa:1=10", "done" },
    { "map:1=10,2=20;p:3=30", "do:pa:~", "!NullPointerException" },
    { "map:1=10,2=20;rm:1", "str", "{2=20}" },
    { "map:1=10,2=20;rm:1", "size", "1" },
    { "map:1=10,2=20;rm:1", "empty", "false" },
    { "map:1=10,2=20;rm:1", "hash", "22" },
    { "map:1=10,2=20;rm:1", "eqself", "true" },
    { "map:1=10,2=20;rm:1", "it", "2=20" },
    { "map:1=10,2=20;rm:1", "ks", "2" },
    { "map:1=10,2=20;rm:1", "vs", "20" },
    { "map:1=10,2=20;rm:1", "ek", "2" },
    { "map:1=10,2=20;rm:1", "ev", "20" },
    { "map:1=10,2=20;rm:1", "get:0", "~" },
    { "map:1=10,2=20;rm:1", "ck:0", "false" },
    { "map:1=10,2=20;rm:1", "get:1", "~" },
    { "map:1=10,2=20;rm:1", "ck:1", "false" },
    { "map:1=10,2=20;rm:1", "get:2", "20" },
    { "map:1=10,2=20;rm:1", "ck:2", "true" },
    { "map:1=10,2=20;rm:1", "get:3", "~" },
    { "map:1=10,2=20;rm:1", "ck:3", "false" },
    { "map:1=10,2=20;rm:1", "get:5", "~" },
    { "map:1=10,2=20;rm:1", "ck:5", "false" },
    { "map:1=10,2=20;rm:1", "get:9", "~" },
    { "map:1=10,2=20;rm:1", "ck:9", "false" },
    { "map:1=10,2=20;rm:1", "get:11", "~" },
    { "map:1=10,2=20;rm:1", "ck:11", "false" },
    { "map:1=10,2=20;rm:1", "get:12", "~" },
    { "map:1=10,2=20;rm:1", "ck:12", "false" },
    { "map:1=10,2=20;rm:1", "get:22", "~" },
    { "map:1=10,2=20;rm:1", "ck:22", "false" },
    { "map:1=10,2=20;rm:1", "get:23", "~" },
    { "map:1=10,2=20;rm:1", "ck:23", "false" },
    { "map:1=10,2=20;rm:1", "get:100", "~" },
    { "map:1=10,2=20;rm:1", "ck:100", "false" },
    { "map:1=10,2=20;rm:1", "get:-1", "~" },
    { "map:1=10,2=20;rm:1", "ck:-1", "false" },
    { "map:1=10,2=20;rm:1", "get:~", "!NullPointerException" },
    { "map:1=10,2=20;rm:1", "ck:~", "!NullPointerException" },
    { "map:1=10,2=20;rm:1", "cv:10", "false" },
    { "map:1=10,2=20;rm:1", "cn:10", "false" },
    { "map:1=10,2=20;rm:1", "cv:20", "true" },
    { "map:1=10,2=20;rm:1", "cn:20", "true" },
    { "map:1=10,2=20;rm:1", "cv:30", "false" },
    { "map:1=10,2=20;rm:1", "cn:30", "false" },
    { "map:1=10,2=20;rm:1", "cv:99", "false" },
    { "map:1=10,2=20;rm:1", "cn:99", "false" },
    { "map:1=10,2=20;rm:1", "cv:0", "false" },
    { "map:1=10,2=20;rm:1", "cn:0", "false" },
    { "map:1=10,2=20;rm:1", "cv:50", "false" },
    { "map:1=10,2=20;rm:1", "cn:50", "false" },
    { "map:1=10,2=20;rm:1", "cv:100", "false" },
    { "map:1=10,2=20;rm:1", "cn:100", "false" },
    { "map:1=10,2=20;rm:1", "cv:-1", "false" },
    { "map:1=10,2=20;rm:1", "cn:-1", "false" },
    { "map:1=10,2=20;rm:1", "cv:~", "!NullPointerException" },
    { "map:1=10,2=20;rm:1", "cn:~", "!NullPointerException" },
    { "map:1=10,2=20;rm:1", "do:p:1=10", "~" },
    { "map:1=10,2=20;rm:1", "do:p:~=10", "!NullPointerException" },
    { "map:1=10,2=20;rm:1", "do:p:1=~", "!NullPointerException" },
    { "map:1=10,2=20;rm:1", "do:rm:1", "~" },
    { "map:1=10,2=20;rm:1", "do:rm:~", "!NullPointerException" },
    { "map:1=10,2=20;rm:1", "do:cl", "done" },
    { "map:1=10,2=20;rm:1", "do:pa:1=10", "done" },
    { "map:1=10,2=20;rm:1", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "str", "{8=80, 7=70, 6=60, 5=50, 4=40, 3=30, 2=20, 1=10}" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "size", "8" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "empty", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "hash", "372" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "eqself", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "it", "8=80,7=70,6=60,5=50,4=40,3=30,2=20,1=10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ks", "8,7,6,5,4,3,2,1" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "vs", "80,70,60,50,40,30,20,10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ek", "8,7,6,5,4,3,2,1" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ev", "80,70,60,50,40,30,20,10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:0", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:1", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:1", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:2", "20" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:2", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:3", "30" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:3", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:5", "50" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:5", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:9", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:9", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:11", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:11", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:12", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:12", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:22", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:22", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:23", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:23", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:100", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:100", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:-1", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cv:10", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cn:10", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cv:20", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cn:20", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cv:30", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cn:30", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cv:99", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cn:99", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cv:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cn:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cv:50", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cn:50", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cv:100", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cn:100", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cv:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cn:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "do:p:1=10", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "do:rm:1", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "do:cl", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "str", "{9=90, 8=80, 7=70, 6=60, 5=50, 4=40, 3=30, 2=20, 1=10}" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "size", "9" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "empty", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "hash", "455" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "eqself", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "it", "9=90,8=80,7=70,6=60,5=50,4=40,3=30,2=20,1=10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ks", "9,8,7,6,5,4,3,2,1" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "vs", "90,80,70,60,50,40,30,20,10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ek", "9,8,7,6,5,4,3,2,1" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ev", "90,80,70,60,50,40,30,20,10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:0", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:1", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:1", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:2", "20" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:2", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:3", "30" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:3", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:5", "50" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:5", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:9", "90" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:9", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:11", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:11", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:12", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:12", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:22", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:22", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:23", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:23", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:100", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:100", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:-1", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cv:10", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cn:10", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cv:20", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cn:20", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cv:30", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cn:30", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cv:99", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cn:99", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cv:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cn:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cv:50", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cn:50", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cv:100", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cn:100", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cv:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cn:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "do:p:1=10", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "do:rm:1", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "do:cl", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "str", "{12=120, 11=110, 10=100, 9=90, 8=80, 7=70, 6=60, 5=50, 4=40, 3=30, 2=20, 1=10}" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "size", "12" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "empty", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "hash", "782" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "eqself", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "it", "12=120,11=110,10=100,9=90,8=80,7=70,6=60,5=50,4=40,3=30,2=20,1=10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ks", "12,11,10,9,8,7,6,5,4,3,2,1" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "vs", "120,110,100,90,80,70,60,50,40,30,20,10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ek", "12,11,10,9,8,7,6,5,4,3,2,1" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ev", "120,110,100,90,80,70,60,50,40,30,20,10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:0", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:1", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:1", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:2", "20" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:2", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:3", "30" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:3", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:5", "50" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:5", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:9", "90" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:9", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:11", "110" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:11", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:12", "120" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:12", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:22", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:22", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:23", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:23", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:100", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:100", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:-1", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cv:10", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cn:10", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cv:20", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cn:20", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cv:30", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cn:30", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cv:99", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cn:99", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cv:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cn:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cv:50", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cn:50", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cv:100", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cn:100", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cv:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cn:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:p:1=10", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:rm:1", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:cl", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:pa:~", "!NullPointerException" },
    { "newc:1;p:1=10,2=20,3=30", "str", "{3=30, 2=20, 1=10}" },
    { "newc:1;p:1=10,2=20,3=30", "size", "3" },
    { "newc:1;p:1=10,2=20,3=30", "empty", "false" },
    { "newc:1;p:1=10,2=20,3=30", "hash", "62" },
    { "newc:1;p:1=10,2=20,3=30", "eqself", "true" },
    { "newc:1;p:1=10,2=20,3=30", "it", "3=30,2=20,1=10" },
    { "newc:1;p:1=10,2=20,3=30", "ks", "3,2,1" },
    { "newc:1;p:1=10,2=20,3=30", "vs", "30,20,10" },
    { "newc:1;p:1=10,2=20,3=30", "ek", "3,2,1" },
    { "newc:1;p:1=10,2=20,3=30", "ev", "30,20,10" },
    { "newc:1;p:1=10,2=20,3=30", "get:0", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:0", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:1", "10" },
    { "newc:1;p:1=10,2=20,3=30", "ck:1", "true" },
    { "newc:1;p:1=10,2=20,3=30", "get:2", "20" },
    { "newc:1;p:1=10,2=20,3=30", "ck:2", "true" },
    { "newc:1;p:1=10,2=20,3=30", "get:3", "30" },
    { "newc:1;p:1=10,2=20,3=30", "ck:3", "true" },
    { "newc:1;p:1=10,2=20,3=30", "get:5", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:5", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:9", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:9", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:11", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:11", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:12", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:12", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:22", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:22", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:23", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:23", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:100", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:100", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:-1", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:-1", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:~", "!NullPointerException" },
    { "newc:1;p:1=10,2=20,3=30", "ck:~", "!NullPointerException" },
    { "newc:1;p:1=10,2=20,3=30", "cv:10", "true" },
    { "newc:1;p:1=10,2=20,3=30", "cn:10", "true" },
    { "newc:1;p:1=10,2=20,3=30", "cv:20", "true" },
    { "newc:1;p:1=10,2=20,3=30", "cn:20", "true" },
    { "newc:1;p:1=10,2=20,3=30", "cv:30", "true" },
    { "newc:1;p:1=10,2=20,3=30", "cn:30", "true" },
    { "newc:1;p:1=10,2=20,3=30", "cv:99", "false" },
    { "newc:1;p:1=10,2=20,3=30", "cn:99", "false" },
    { "newc:1;p:1=10,2=20,3=30", "cv:0", "false" },
    { "newc:1;p:1=10,2=20,3=30", "cn:0", "false" },
    { "newc:1;p:1=10,2=20,3=30", "cv:50", "false" },
    { "newc:1;p:1=10,2=20,3=30", "cn:50", "false" },
    { "newc:1;p:1=10,2=20,3=30", "cv:100", "false" },
    { "newc:1;p:1=10,2=20,3=30", "cn:100", "false" },
    { "newc:1;p:1=10,2=20,3=30", "cv:-1", "false" },
    { "newc:1;p:1=10,2=20,3=30", "cn:-1", "false" },
    { "newc:1;p:1=10,2=20,3=30", "cv:~", "!NullPointerException" },
    { "newc:1;p:1=10,2=20,3=30", "cn:~", "!NullPointerException" },
    { "newc:1;p:1=10,2=20,3=30", "do:p:1=10", "10" },
    { "newc:1;p:1=10,2=20,3=30", "do:p:~=10", "!NullPointerException" },
    { "newc:1;p:1=10,2=20,3=30", "do:p:1=~", "!NullPointerException" },
    { "newc:1;p:1=10,2=20,3=30", "do:rm:1", "10" },
    { "newc:1;p:1=10,2=20,3=30", "do:rm:~", "!NullPointerException" },
    { "newc:1;p:1=10,2=20,3=30", "do:cl", "done" },
    { "newc:1;p:1=10,2=20,3=30", "do:pa:1=10", "done" },
    { "newc:1;p:1=10,2=20,3=30", "do:pa:~", "!NullPointerException" },
    { "newc:11,2;p:1=10,2=20", "str", "{2=20, 1=10}" },
    { "newc:11,2;p:1=10,2=20", "size", "2" },
    { "newc:11,2;p:1=10,2=20", "empty", "false" },
    { "newc:11,2;p:1=10,2=20", "hash", "33" },
    { "newc:11,2;p:1=10,2=20", "eqself", "true" },
    { "newc:11,2;p:1=10,2=20", "it", "2=20,1=10" },
    { "newc:11,2;p:1=10,2=20", "ks", "2,1" },
    { "newc:11,2;p:1=10,2=20", "vs", "20,10" },
    { "newc:11,2;p:1=10,2=20", "ek", "2,1" },
    { "newc:11,2;p:1=10,2=20", "ev", "20,10" },
    { "newc:11,2;p:1=10,2=20", "get:0", "~" },
    { "newc:11,2;p:1=10,2=20", "ck:0", "false" },
    { "newc:11,2;p:1=10,2=20", "get:1", "10" },
    { "newc:11,2;p:1=10,2=20", "ck:1", "true" },
    { "newc:11,2;p:1=10,2=20", "get:2", "20" },
    { "newc:11,2;p:1=10,2=20", "ck:2", "true" },
    { "newc:11,2;p:1=10,2=20", "get:3", "~" },
    { "newc:11,2;p:1=10,2=20", "ck:3", "false" },
    { "newc:11,2;p:1=10,2=20", "get:5", "~" },
    { "newc:11,2;p:1=10,2=20", "ck:5", "false" },
    { "newc:11,2;p:1=10,2=20", "get:9", "~" },
    { "newc:11,2;p:1=10,2=20", "ck:9", "false" },
    { "newc:11,2;p:1=10,2=20", "get:11", "~" },
    { "newc:11,2;p:1=10,2=20", "ck:11", "false" },
    { "newc:11,2;p:1=10,2=20", "get:12", "~" },
    { "newc:11,2;p:1=10,2=20", "ck:12", "false" },
    { "newc:11,2;p:1=10,2=20", "get:22", "~" },
    { "newc:11,2;p:1=10,2=20", "ck:22", "false" },
    { "newc:11,2;p:1=10,2=20", "get:23", "~" },
    { "newc:11,2;p:1=10,2=20", "ck:23", "false" },
    { "newc:11,2;p:1=10,2=20", "get:100", "~" },
    { "newc:11,2;p:1=10,2=20", "ck:100", "false" },
    { "newc:11,2;p:1=10,2=20", "get:-1", "~" },
    { "newc:11,2;p:1=10,2=20", "ck:-1", "false" },
    { "newc:11,2;p:1=10,2=20", "get:~", "!NullPointerException" },
    { "newc:11,2;p:1=10,2=20", "ck:~", "!NullPointerException" },
    { "newc:11,2;p:1=10,2=20", "cv:10", "true" },
    { "newc:11,2;p:1=10,2=20", "cn:10", "true" },
    { "newc:11,2;p:1=10,2=20", "cv:20", "true" },
    { "newc:11,2;p:1=10,2=20", "cn:20", "true" },
    { "newc:11,2;p:1=10,2=20", "cv:30", "false" },
    { "newc:11,2;p:1=10,2=20", "cn:30", "false" },
    { "newc:11,2;p:1=10,2=20", "cv:99", "false" },
    { "newc:11,2;p:1=10,2=20", "cn:99", "false" },
    { "newc:11,2;p:1=10,2=20", "cv:0", "false" },
    { "newc:11,2;p:1=10,2=20", "cn:0", "false" },
    { "newc:11,2;p:1=10,2=20", "cv:50", "false" },
    { "newc:11,2;p:1=10,2=20", "cn:50", "false" },
    { "newc:11,2;p:1=10,2=20", "cv:100", "false" },
    { "newc:11,2;p:1=10,2=20", "cn:100", "false" },
    { "newc:11,2;p:1=10,2=20", "cv:-1", "false" },
    { "newc:11,2;p:1=10,2=20", "cn:-1", "false" },
    { "newc:11,2;p:1=10,2=20", "cv:~", "!NullPointerException" },
    { "newc:11,2;p:1=10,2=20", "cn:~", "!NullPointerException" },
    { "newc:11,2;p:1=10,2=20", "do:p:1=10", "10" },
    { "newc:11,2;p:1=10,2=20", "do:p:~=10", "!NullPointerException" },
    { "newc:11,2;p:1=10,2=20", "do:p:1=~", "!NullPointerException" },
    { "newc:11,2;p:1=10,2=20", "do:rm:1", "10" },
    { "newc:11,2;p:1=10,2=20", "do:rm:~", "!NullPointerException" },
    { "newc:11,2;p:1=10,2=20", "do:cl", "done" },
    { "newc:11,2;p:1=10,2=20", "do:pa:1=10", "done" },
    { "newc:11,2;p:1=10,2=20", "do:pa:~", "!NullPointerException" },
    { "new;p:0=0;p:11=11;p:22=22", "str", "{22=22, 11=11, 0=0}" },
    { "new;p:0=0;p:11=11;p:22=22", "size", "3" },
    { "new;p:0=0;p:11=11;p:22=22", "empty", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "hash", "0" },
    { "new;p:0=0;p:11=11;p:22=22", "eqself", "true" },
    { "new;p:0=0;p:11=11;p:22=22", "it", "22=22,11=11,0=0" },
    { "new;p:0=0;p:11=11;p:22=22", "ks", "22,11,0" },
    { "new;p:0=0;p:11=11;p:22=22", "vs", "22,11,0" },
    { "new;p:0=0;p:11=11;p:22=22", "ek", "22,11,0" },
    { "new;p:0=0;p:11=11;p:22=22", "ev", "22,11,0" },
    { "new;p:0=0;p:11=11;p:22=22", "get:0", "0" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:0", "true" },
    { "new;p:0=0;p:11=11;p:22=22", "get:1", "~" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:1", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "get:2", "~" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:2", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "get:3", "~" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:3", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "get:5", "~" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:5", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "get:9", "~" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:9", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "get:11", "11" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:11", "true" },
    { "new;p:0=0;p:11=11;p:22=22", "get:12", "~" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:12", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "get:22", "22" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:22", "true" },
    { "new;p:0=0;p:11=11;p:22=22", "get:23", "~" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:23", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "get:100", "~" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:100", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "get:-1", "~" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:-1", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "get:~", "!NullPointerException" },
    { "new;p:0=0;p:11=11;p:22=22", "ck:~", "!NullPointerException" },
    { "new;p:0=0;p:11=11;p:22=22", "cv:10", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cn:10", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cv:20", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cn:20", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cv:30", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cn:30", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cv:99", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cn:99", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cv:0", "true" },
    { "new;p:0=0;p:11=11;p:22=22", "cn:0", "true" },
    { "new;p:0=0;p:11=11;p:22=22", "cv:50", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cn:50", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cv:100", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cn:100", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cv:-1", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cn:-1", "false" },
    { "new;p:0=0;p:11=11;p:22=22", "cv:~", "!NullPointerException" },
    { "new;p:0=0;p:11=11;p:22=22", "cn:~", "!NullPointerException" },
    { "new;p:0=0;p:11=11;p:22=22", "do:p:1=10", "~" },
    { "new;p:0=0;p:11=11;p:22=22", "do:p:~=10", "!NullPointerException" },
    { "new;p:0=0;p:11=11;p:22=22", "do:p:1=~", "!NullPointerException" },
    { "new;p:0=0;p:11=11;p:22=22", "do:rm:1", "~" },
    { "new;p:0=0;p:11=11;p:22=22", "do:rm:~", "!NullPointerException" },
    { "new;p:0=0;p:11=11;p:22=22", "do:cl", "done" },
    { "new;p:0=0;p:11=11;p:22=22", "do:pa:1=10", "done" },
    { "new;p:0=0;p:11=11;p:22=22", "do:pa:~", "!NullPointerException" },
    { "new;p:11=11;p:0=0;p:22=22", "str", "{22=22, 0=0, 11=11}" },
    { "new;p:11=11;p:0=0;p:22=22", "size", "3" },
    { "new;p:11=11;p:0=0;p:22=22", "empty", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "hash", "0" },
    { "new;p:11=11;p:0=0;p:22=22", "eqself", "true" },
    { "new;p:11=11;p:0=0;p:22=22", "it", "22=22,0=0,11=11" },
    { "new;p:11=11;p:0=0;p:22=22", "ks", "22,0,11" },
    { "new;p:11=11;p:0=0;p:22=22", "vs", "22,0,11" },
    { "new;p:11=11;p:0=0;p:22=22", "ek", "22,0,11" },
    { "new;p:11=11;p:0=0;p:22=22", "ev", "22,0,11" },
    { "new;p:11=11;p:0=0;p:22=22", "get:0", "0" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:0", "true" },
    { "new;p:11=11;p:0=0;p:22=22", "get:1", "~" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:1", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "get:2", "~" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:2", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "get:3", "~" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:3", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "get:5", "~" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:5", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "get:9", "~" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:9", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "get:11", "11" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:11", "true" },
    { "new;p:11=11;p:0=0;p:22=22", "get:12", "~" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:12", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "get:22", "22" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:22", "true" },
    { "new;p:11=11;p:0=0;p:22=22", "get:23", "~" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:23", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "get:100", "~" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:100", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "get:-1", "~" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:-1", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "get:~", "!NullPointerException" },
    { "new;p:11=11;p:0=0;p:22=22", "ck:~", "!NullPointerException" },
    { "new;p:11=11;p:0=0;p:22=22", "cv:10", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cn:10", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cv:20", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cn:20", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cv:30", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cn:30", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cv:99", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cn:99", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cv:0", "true" },
    { "new;p:11=11;p:0=0;p:22=22", "cn:0", "true" },
    { "new;p:11=11;p:0=0;p:22=22", "cv:50", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cn:50", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cv:100", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cn:100", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cv:-1", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cn:-1", "false" },
    { "new;p:11=11;p:0=0;p:22=22", "cv:~", "!NullPointerException" },
    { "new;p:11=11;p:0=0;p:22=22", "cn:~", "!NullPointerException" },
    { "new;p:11=11;p:0=0;p:22=22", "do:p:1=10", "~" },
    { "new;p:11=11;p:0=0;p:22=22", "do:p:~=10", "!NullPointerException" },
    { "new;p:11=11;p:0=0;p:22=22", "do:p:1=~", "!NullPointerException" },
    { "new;p:11=11;p:0=0;p:22=22", "do:rm:1", "~" },
    { "new;p:11=11;p:0=0;p:22=22", "do:rm:~", "!NullPointerException" },
    { "new;p:11=11;p:0=0;p:22=22", "do:cl", "done" },
    { "new;p:11=11;p:0=0;p:22=22", "do:pa:1=10", "done" },
    { "new;p:11=11;p:0=0;p:22=22", "do:pa:~", "!NullPointerException" },
    { "new;p:1=1;p:12=12;p:23=23", "str", "{23=23, 12=12, 1=1}" },
    { "new;p:1=1;p:12=12;p:23=23", "size", "3" },
    { "new;p:1=1;p:12=12;p:23=23", "empty", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "hash", "0" },
    { "new;p:1=1;p:12=12;p:23=23", "eqself", "true" },
    { "new;p:1=1;p:12=12;p:23=23", "it", "23=23,12=12,1=1" },
    { "new;p:1=1;p:12=12;p:23=23", "ks", "23,12,1" },
    { "new;p:1=1;p:12=12;p:23=23", "vs", "23,12,1" },
    { "new;p:1=1;p:12=12;p:23=23", "ek", "23,12,1" },
    { "new;p:1=1;p:12=12;p:23=23", "ev", "23,12,1" },
    { "new;p:1=1;p:12=12;p:23=23", "get:0", "~" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:0", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "get:1", "1" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:1", "true" },
    { "new;p:1=1;p:12=12;p:23=23", "get:2", "~" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:2", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "get:3", "~" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:3", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "get:5", "~" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:5", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "get:9", "~" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:9", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "get:11", "~" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:11", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "get:12", "12" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:12", "true" },
    { "new;p:1=1;p:12=12;p:23=23", "get:22", "~" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:22", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "get:23", "23" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:23", "true" },
    { "new;p:1=1;p:12=12;p:23=23", "get:100", "~" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:100", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "get:-1", "~" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:-1", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "get:~", "!NullPointerException" },
    { "new;p:1=1;p:12=12;p:23=23", "ck:~", "!NullPointerException" },
    { "new;p:1=1;p:12=12;p:23=23", "cv:10", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cn:10", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cv:20", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cn:20", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cv:30", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cn:30", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cv:99", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cn:99", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cv:0", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cn:0", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cv:50", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cn:50", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cv:100", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cn:100", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cv:-1", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cn:-1", "false" },
    { "new;p:1=1;p:12=12;p:23=23", "cv:~", "!NullPointerException" },
    { "new;p:1=1;p:12=12;p:23=23", "cn:~", "!NullPointerException" },
    { "new;p:1=1;p:12=12;p:23=23", "do:p:1=10", "1" },
    { "new;p:1=1;p:12=12;p:23=23", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=1;p:12=12;p:23=23", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=1;p:12=12;p:23=23", "do:rm:1", "1" },
    { "new;p:1=1;p:12=12;p:23=23", "do:rm:~", "!NullPointerException" },
    { "new;p:1=1;p:12=12;p:23=23", "do:cl", "done" },
    { "new;p:1=1;p:12=12;p:23=23", "do:pa:1=10", "done" },
    { "new;p:1=1;p:12=12;p:23=23", "do:pa:~", "!NullPointerException" },
    { "new;p:5=50,10=100,15=150,20=200", "str", "{10=100, 20=200, 5=50, 15=150}" },
    { "new;p:5=50,10=100,15=150,20=200", "size", "4" },
    { "new;p:5=50,10=100,15=150,20=200", "empty", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "hash", "538" },
    { "new;p:5=50,10=100,15=150,20=200", "eqself", "true" },
    { "new;p:5=50,10=100,15=150,20=200", "it", "10=100,20=200,5=50,15=150" },
    { "new;p:5=50,10=100,15=150,20=200", "ks", "10,20,5,15" },
    { "new;p:5=50,10=100,15=150,20=200", "vs", "100,200,50,150" },
    { "new;p:5=50,10=100,15=150,20=200", "ek", "10,20,5,15" },
    { "new;p:5=50,10=100,15=150,20=200", "ev", "100,200,50,150" },
    { "new;p:5=50,10=100,15=150,20=200", "get:0", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:0", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:1", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:1", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:2", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:2", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:3", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:3", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:5", "50" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:5", "true" },
    { "new;p:5=50,10=100,15=150,20=200", "get:9", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:9", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:11", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:11", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:12", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:12", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:22", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:22", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:23", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:23", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:100", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:100", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:-1", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:-1", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:~", "!NullPointerException" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:~", "!NullPointerException" },
    { "new;p:5=50,10=100,15=150,20=200", "cv:10", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cn:10", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cv:20", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cn:20", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cv:30", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cn:30", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cv:99", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cn:99", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cv:0", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cn:0", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cv:50", "true" },
    { "new;p:5=50,10=100,15=150,20=200", "cn:50", "true" },
    { "new;p:5=50,10=100,15=150,20=200", "cv:100", "true" },
    { "new;p:5=50,10=100,15=150,20=200", "cn:100", "true" },
    { "new;p:5=50,10=100,15=150,20=200", "cv:-1", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cn:-1", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "cv:~", "!NullPointerException" },
    { "new;p:5=50,10=100,15=150,20=200", "cn:~", "!NullPointerException" },
    { "new;p:5=50,10=100,15=150,20=200", "do:p:1=10", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "do:p:~=10", "!NullPointerException" },
    { "new;p:5=50,10=100,15=150,20=200", "do:p:1=~", "!NullPointerException" },
    { "new;p:5=50,10=100,15=150,20=200", "do:rm:1", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "do:rm:~", "!NullPointerException" },
    { "new;p:5=50,10=100,15=150,20=200", "do:cl", "done" },
    { "new;p:5=50,10=100,15=150,20=200", "do:pa:1=10", "done" },
    { "new;p:5=50,10=100,15=150,20=200", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "str", "{3=30, 2=99, 1=10}" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "size", "3" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "empty", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "hash", "137" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "eqself", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "it", "3=30,2=99,1=10" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ks", "3,2,1" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "vs", "30,99,10" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ek", "3,2,1" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ev", "30,99,10" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:0", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:0", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:1", "10" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:1", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:2", "99" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:2", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:3", "30" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:3", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:5", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:5", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:9", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:9", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:11", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:11", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:12", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:12", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:22", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:22", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:23", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:23", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:100", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:100", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:-1", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:-1", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cv:10", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cn:10", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cv:20", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cn:20", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cv:30", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cn:30", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cv:99", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cn:99", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cv:0", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cn:0", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cv:50", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cn:50", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cv:100", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cn:100", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cv:-1", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cn:-1", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:p:1=10", "10" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:rm:1", "10" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:cl", "done" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "str", "{3=30, 2=20, 1=99}" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "size", "3" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "empty", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "hash", "149" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "eqself", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "it", "3=30,2=20,1=99" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ks", "3,2,1" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "vs", "30,20,99" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ek", "3,2,1" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ev", "30,20,99" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:0", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:0", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:1", "99" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:1", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:2", "20" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:2", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:3", "30" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:3", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:5", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:5", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:9", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:9", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:11", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:11", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:12", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:12", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:22", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:22", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:23", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:23", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:100", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:100", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:-1", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:-1", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cv:10", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cn:10", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cv:20", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cn:20", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cv:30", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cn:30", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cv:99", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cn:99", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cv:0", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cn:0", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cv:50", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cn:50", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cv:100", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cn:100", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cv:-1", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cn:-1", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:p:1=10", "99" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:rm:1", "99" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:cl", "done" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:pa:~", "!NullPointerException" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "str", "{11=99, 22=22, 0=0}" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "size", "3" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "empty", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "hash", "104" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "eqself", "true" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "it", "11=99,22=22,0=0" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ks", "11,22,0" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "vs", "99,22,0" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ek", "11,22,0" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ev", "99,22,0" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:0", "0" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:0", "true" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:1", "~" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:1", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:2", "~" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:2", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:3", "~" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:3", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:5", "~" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:5", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:9", "~" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:9", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:11", "99" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:11", "true" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:12", "~" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:12", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:22", "22" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:22", "true" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:23", "~" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:23", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:100", "~" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:100", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:-1", "~" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:-1", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "get:~", "!NullPointerException" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "ck:~", "!NullPointerException" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cv:10", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cn:10", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cv:20", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cn:20", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cv:30", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cn:30", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cv:99", "true" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cn:99", "true" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cv:0", "true" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cn:0", "true" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cv:50", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cn:50", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cv:100", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cn:100", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cv:-1", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cn:-1", "false" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cv:~", "!NullPointerException" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "cn:~", "!NullPointerException" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "do:p:1=10", "~" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "do:p:~=10", "!NullPointerException" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "do:p:1=~", "!NullPointerException" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "do:rm:1", "~" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "do:rm:~", "!NullPointerException" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "do:cl", "done" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "do:pa:1=10", "done" },
    { "new;p:0=0,11=11,22=22;rm:11;p:11=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "str", "{10=100, 9=90, 8=80, 7=70, 6=60, 5=50, 4=40, 3=30, 25=250, 2=20, 1=10, 24=240}" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "size", "12" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "empty", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "hash", "1024" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "eqself", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "it", "10=100,9=90,8=80,7=70,6=60,5=50,4=40,3=30,25=250,2=20,1=10,24=240" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ks", "10,9,8,7,6,5,4,3,25,2,1,24" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "vs", "100,90,80,70,60,50,40,30,250,20,10,240" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ek", "10,9,8,7,6,5,4,3,25,2,1,24" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ev", "100,90,80,70,60,50,40,30,250,20,10,240" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:0", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:1", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:1", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:2", "20" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:2", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:3", "30" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:3", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:5", "50" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:5", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:9", "90" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:9", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:11", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:11", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:12", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:12", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:22", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:22", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:23", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:23", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:100", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:100", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:-1", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cv:10", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cn:10", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cv:20", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cn:20", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cv:30", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cn:30", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cv:99", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cn:99", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cv:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cn:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cv:50", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cn:50", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cv:100", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cn:100", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cv:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cn:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "do:p:1=10", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "do:rm:1", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "do:cl", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "str", "{10=100, 9=90, 8=80, 7=70, 6=60, 5=50, 4=40, 26=260, 3=30, 25=250, 2=20, 1=10, 24=240}" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "size", "13" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "empty", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "hash", "1310" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "eqself", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "it", "10=100,9=90,8=80,7=70,6=60,5=50,4=40,26=260,3=30,25=250,2=20,1=10,24=240" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ks", "10,9,8,7,6,5,4,26,3,25,2,1,24" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "vs", "100,90,80,70,60,50,40,260,30,250,20,10,240" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ek", "10,9,8,7,6,5,4,26,3,25,2,1,24" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ev", "100,90,80,70,60,50,40,260,30,250,20,10,240" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:0", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:1", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:1", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:2", "20" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:2", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:3", "30" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:3", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:5", "50" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:5", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:9", "90" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:9", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:11", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:11", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:12", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:12", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:22", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:22", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:23", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:23", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:100", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:100", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:-1", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "get:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "ck:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cv:10", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cn:10", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cv:20", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cn:20", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cv:30", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cn:30", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cv:99", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cn:99", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cv:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cn:0", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cv:50", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cn:50", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cv:100", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cn:100", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cv:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cn:-1", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cv:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "cn:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "do:p:1=10", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "do:rm:1", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "do:cl", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,24=240,25=250,26=260", "do:pa:~", "!NullPointerException" },
};


//---- What java answered, asked of this table ----------------------------

static const Integer HT_ROWS_LEN = sizeof(HT_ROWS)/sizeof(HT_ROWS[0]);

/** An ECode -> the name java gives it. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String("!OtherFailure");
}

static String SayNumber(
    /* [in] */ Integer v)
{
    return String::Format("%d", v);
}

static String SayLongNumber(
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

static String SayBoxedNumber(
    /* [in] */ IInterface* o)
{
    if (o == nullptr) {
        return String("~");
    }
    return SayNumber(CoreUtils::Unbox(IInteger::Probe(o)));
}

/** "1=10,2=20" builds a map; "~" is the one that is not there. */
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
            Integer len = q ? (Integer)(q - p) : (Integer)strlen(p);
            char buf[64];
            if (len >= (Integer)sizeof(buf)) {
                len = (Integer)sizeof(buf) - 1;
            }
            memcpy(buf, p, len);
            buf[len] = 0;
            char* eq = strchr(buf, '=');
            if (nullptr != eq) {
                *eq = 0;
                m->Put(BoxFromToken(buf), BoxFromToken(eq + 1));
            }
            if (!q) {
                break;
            }
            p = q + 1;
        }
    }
    out = IMap::Probe(m);
    return NOERROR;
}

/** One op applied to t. "" went through, "!Xxx" was refused, otherwise what
    it handed back. */
static String DoThis(
    /* [in] */ IHashtable* t,
    /* [in] */ const char* op)
{
    if (t == nullptr) {
        return String("");
    }
    const char* colon = strchr(op, ':');
    String tag = colon ? String(op, (Integer)(colon - op)) : String(op);
    String tail = colon ? String(colon + 1) : String("");
    if (tag.Equals(String("p")) || tag.Equals(String("rm"))) {
        String prev = String("");
        for (const char* p = tail.string(); ; ) {
            const char* q = strchr(p, ',');
            Integer len = q ? (Integer)(q - p) : (Integer)strlen(p);
            char buf[64];
            if (len >= (Integer)sizeof(buf)) {
                len = (Integer)sizeof(buf) - 1;
            }
            memcpy(buf, p, len);
            buf[len] = 0;
            AutoPtr<IInterface> was;
            ECode ec;
            if (tag.Equals(String("p"))) {
                // The key is what stands before the '='; nothing else of the
                // pair may be read as a number.
                char* eq = strchr(buf, '=');
                if (nullptr == eq) {
                    return String("!UnknownOp");
                }
                *eq = 0;
                ec = t->Put(BoxFromToken(buf), BoxFromToken(eq + 1), &was);
            } else {
                ec = t->Remove(BoxFromToken(buf), &was);
            }
            if (FAILED(ec)) {
                return NameOfWhatWentWrong(ec);
            }
            prev = SayBoxedNumber(was);
            if (!q) {
                break;
            }
            p = q + 1;
        }
        return prev;
    }
    if (tag.Equals(String("pa"))) {
        AutoPtr<IMap> m;
        ECode ec = MapOf(tail.string(), m);
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        ec = t->PutAll(m);
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        return String("");
    }
    if (tag.Equals(String("cl"))) {
        ECode ec = t->Clear();
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        return String("");
    }
    return String("");
}

/** Builds a Hashtable from a spec. "" all the way; "!Xxx" means some op was
    refused on the way. */
static String BuildThis(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<IHashtable>& out)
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
                ec = CHashtable::New(IID_IHashtable, (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOfWhatWentWrong(ec);
                }
            } else if (tag.Equals(String("newc"))) {
                Integer c = tail.IndexOf(',');
                if (c < 0) {
                    ec = CHashtable::New((Integer) atoi(tail.string()),
                            IID_IHashtable, (IInterface**)&out);
                } else {
                    String lf = tail.Substring(c + 1);
                    Float f = lf.Equals(String("n")) ?
                            std::numeric_limits<Float>::quiet_NaN() :
                            (Float) atof(lf.string());
                    ec = CHashtable::New(
                            (Integer) atoi(tail.Substring(0, c).string()), f,
                            IID_IHashtable, (IInterface**)&out);
                }
                if (FAILED(ec)) {
                    return NameOfWhatWentWrong(ec);
                }
            } else if (tag.Equals(String("map"))) {
                AutoPtr<IMap> m;
                ec = MapOf(tail.string(), m);
                if (FAILED(ec)) {
                    return NameOfWhatWentWrong(ec);
                }
                ec = CHashtable::New(m, IID_IHashtable, (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOfWhatWentWrong(ec);
                }
            } else {
                String r = DoThis(out, one.string());
                if (r.StartsWith(String("!"))) {
                    return r;
                }
            }
        }
        i = end < len ? end + 1 : len;
    }
    return String("");
}

/** What a walk hands back, in that order; pairs are written k=v. */
static String SayWalk(
    /* [in] */ IIterator* it,
    /* [in] */ Boolean pairs)
{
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
        IMapEntry* e = IMapEntry::Probe(obj);
        if (nullptr != e) {
            AutoPtr<IInterface> k;
            AutoPtr<IInterface> v;
            if (FAILED(e->GetKey(k)) || FAILED(e->GetValue(v))) {
                return String("!IteratorFailure");
            }
            out = out + SayBoxedNumber(k) + String("=") + SayBoxedNumber(v);
        } else {
            out = out + SayBoxedNumber(obj);
        }
    }
    return out;
}

/** What an enumeration hands back, in that order. */
static String SayEnumeration(
    /* [in] */ IEnumeration* en)
{
    String out = String("");
    Boolean has;
    while (true) {
        if (FAILED(en->HasMoreElements(has))) {
            return String("!EnumerationFailure");
        }
        if (!has) {
            break;
        }
        AutoPtr<IInterface> obj;
        if (FAILED(en->NextElement(obj))) {
            return String("!EnumerationFailure");
        }
        if (out.GetLength() > 0) {
            out = out + String(",");
        }
        IMapEntry* e = IMapEntry::Probe(obj);
        if (nullptr != e) {
            AutoPtr<IInterface> k;
            AutoPtr<IInterface> v;
            e->GetKey(k);
            e->GetValue(v);
            out = out + SayBoxedNumber(k) + String("=") + SayBoxedNumber(v);
        } else {
            out = out + SayBoxedNumber(obj);
        }
    }
    return out;
}

static String OneAnswer(
    /* [in] */ IHashtable* t,
    /* [in] */ const char* q)
{
    if (t == nullptr) {
        return String("!NoTable");
    }

    const char* colon = strchr(q, ':');
    String tag = colon ? String(q, (Integer)(colon - q)) : String(q);
    String tail = colon ? String(colon + 1) : String("");
    if (tag.Equals(String("str"))) {
        return Object::ToString((IInterface*) t);
    }
    if (tag.Equals(String("size"))) {
        Integer sz;
        if (FAILED(t->GetSize(sz))) {
            return String("!SizeFailure");
        }
        return SayNumber(sz);
    }
    if (tag.Equals(String("empty"))) {
        Boolean e;
        if (FAILED(t->IsEmpty(e))) {
            return String("!EmptyFailure");
        }
        return String(e ? "true" : "false");
    }
    if (tag.Equals(String("hash"))) {
        Long h;
        if (FAILED(t->GetHashCode(h))) {
            return String("!HashFailure");
        }
        return SayLongNumber(h);
    }
    if (tag.Equals(String("eqself"))) {
        Boolean same = false;
        ECode ec = t->Equals((IInterface*) t, same);
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        return String(same ? "true" : "false");
    }
    if (tag.Equals(String("it")) || tag.Equals(String("ks"))
            || tag.Equals(String("vs"))) {
        AutoPtr<ISet> keys;
        AutoPtr<ICollection> values;
        AutoPtr<ISet> entries;
        ECode ec = NOERROR;
        if (tag.Equals(String("it"))) {
            ec = t->GetEntrySet(entries);
        } else if (tag.Equals(String("ks"))) {
            ec = t->GetKeySet(keys);
        } else {
            ec = t->GetValues(values);
        }
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        AutoPtr<IIterator> it;
        ec = tag.Equals(String("vs")) ? values->GetIterator(it)
                : (tag.Equals(String("ks")) ? keys->GetIterator(it)
                        : entries->GetIterator(it));
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        return SayWalk(it, tag.Equals(String("it")));
    }
    if (tag.Equals(String("ek")) || tag.Equals(String("ev"))) {
        AutoPtr<IEnumeration> en;
        ECode ec = tag.Equals(String("ek")) ? t->GetKeys(en)
                : t->GetElements(en);
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        return SayEnumeration(en);
    }
    if (tag.Equals(String("get"))) {
        AutoPtr<IInterface> value;
        ECode ec = t->Get(BoxFromToken(tail.string()), value);
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        return SayBoxedNumber(value);
    }
    if (tag.Equals(String("ck"))) {
        Boolean r = false;
        ECode ec = t->ContainsKey(BoxFromToken(tail.string()), r);
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        return String(r ? "true" : "false");
    }
    if (tag.Equals(String("cv")) || tag.Equals(String("cn"))) {
        Boolean r = false;
        ECode ec = tag.Equals(String("cv"))
                ? t->ContainsValue(BoxFromToken(tail.string()), r)
                : t->Contains(BoxFromToken(tail.string()), r);
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        return String(r ? "true" : "false");
    }
    return String("!UnknownAsk");
}

/**
 * Every row of what java answered for a table that takes no key and no value
 * that is not there, /home/xilong/hd8t/tmp/jprobe/ht61.txt, asked of this one.
 */
TEST(HashtableTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes)
{
    for (Integer i = 0;  i < HT_ROWS_LEN;  i++) {
        AutoPtr<IHashtable> table;
        String trouble = BuildThis(HT_ROWS[i].spec, table);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        }
        else if (strncmp(HT_ROWS[i].ask, "do:", 3) == 0) {
            got = DoThis(table, HT_ROWS[i].ask + 3);
            if (got.GetLength() == 0) {
                got = String("done");
            }
        }
        else {
            got = OneAnswer(table, HT_ROWS[i].ask);
        }
        String expected(HT_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected))
                << "spec=" << HT_ROWS[i].spec
                << " ask=" << HT_ROWS[i].ask
                << " expected=" << HT_ROWS[i].answer
                << " got=" << got.string();
    }
}


//---- B204: what the key's own equals refuses comes out of the ask ----------
//
// containsKey/get/put/remove each ask the key in a bucket with its own
// equals, and what it refuses comes out of the ask.

namespace {

/** A key whose equals refuses, whatever it is asked about. */
class RefusingKey204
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
        /* [out] */ AutoPtr<IListIterator>& it) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetListIterator(
        /* [in] */ Integer index,
        /* [out] */ AutoPtr<IListIterator>& it) override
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

COMO_INTERFACE_IMPL_2(RefusingKey204, como::util::AbstractList, IList,
        IIterable);

static AutoPtr<IInterface> NewRefusingKey204()
{
    return static_cast<IInterface*>(static_cast<como::util::IList*>(
            new RefusingKey204()));
}

}  // namespace

TEST(HashtableTest, WhatTheKeysOwnEqualsRefusesComesOutOfContainsKey)
{
    AutoPtr<IHashtable> table;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IHashtable, (IInterface**)&table));
    AutoPtr<IInterface> key = NewRefusingKey204();
    AutoPtr<IInterface> value = CoreUtils::Box(1);
    AutoPtr<IInterface> gone;
    ASSERT_EQ(NOERROR, table->Put(key.Get(), value.Get(), &gone));

    AutoPtr<IInterface> asker = NewRefusingKey204();
    Boolean there = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            table->ContainsKey(asker.Get(), there));
}
#include "como/core/SyncObject.h"
using como::core::SyncObject;
using como::util::IMap;
using como::util::IID_IMap;

/**
 * A map that refuses the questions equality has to ask it: how many pairs
 * it holds, and what stands at a key. The pairs themselves are never given.
 */
class RefusingMap244
    : public SyncObject
    , public IMap
{
public:
    COMO_INTERFACE_DECL();

    ECode Clear() override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode ContainsKey(
        /* [in] */ IInterface* key,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode ContainsValue(
        /* [in] */ IInterface* value,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Equals(
        /* [in] */ IInterface* obj,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return NOERROR;
    }

    ECode Get(
        /* [in] */ IInterface* key,
        /* [out] */ AutoPtr<IInterface>& value) override
    {
        value = nullptr;
        return como::util::E_CONCURRENT_MODIFICATION_EXCEPTION;
    }

    ECode GetEntrySet(
        /* [out] */ AutoPtr<ISet>& entries) override
    {
        entries = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetHashCode(
        /* [out] */ Long& hash) override
    {
        hash = 0;
        return NOERROR;
    }

    ECode GetKeySet(
        /* [out] */ AutoPtr<ISet>& keys) override
    {
        keys = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode GetSize(
        /* [out] */ Integer& size) override
    {
        size = 1;
        return NOERROR;
    }

    ECode GetValues(
        /* [out] */ AutoPtr<ICollection>& values) override
    {
        values = nullptr;
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode IsEmpty(
        /* [out] */ Boolean& result) override
    {
        result = false;
        return NOERROR;
    }

    ECode Put(
        /* [in] */ IInterface* key,
        /* [in] */ IInterface* value,
        /* [out] */ IInterface** prevValue = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode PutAll(
        /* [in] */ IMap* m) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode PutIfAbsent(
        /* [in] */ IInterface* key,
        /* [in] */ IInterface* value,
        /* [out] */ IInterface** prevValue = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }

    ECode Remove(
        /* [in] */ IInterface* key,
        /* [out] */ IInterface** prevValue = nullptr) override
    {
        return E_UNSUPPORTED_OPERATION_EXCEPTION;
    }
};

COMO_INTERFACE_IMPL_1(RefusingMap244, SyncObject, IMap);

/**
 * B244: java's Map.equals asks the map it is given what stands at each key,
 * and a map that refuses has its refusal come out of the equals. What this
 * one answered was "not the same" out of a value nobody wrote - and while
 * the answer of Get was being dropped on the floor.
 */
TEST(HashtableTest, WhatARefusingMapComesOutOfEquals)
{
    AutoPtr<IHashtable> table;
    ASSERT_EQ(NOERROR, CHashtable::New(IID_IHashtable, (IInterface**)&table));
    ASSERT_EQ(NOERROR, table->Put(CoreUtils::Box(1), CoreUtils::Box(10)));

    AutoPtr<RefusingMap244> refusing = new RefusingMap244();

    Boolean same = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              table->Equals((IInterface*)(IMap*)refusing.Get(), same))
            << "the other map refuses and the equals says so";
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

TEST(HashtableTest, AViewHoldsTheTableButTheTableDoesNotHoldTheView)
{
    AutoPtr<IHashtable> map = NewHashtable();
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
