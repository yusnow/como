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

#include "como.core.ICharSequence.h"
#include "como.core.IInteger.h"
#include "como.util.ICollection.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include <como/core/CoreUtils.h>
#include <como/util/IdentityHashMap.h>
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using namespace como::util;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::IInteger;

static AutoPtr<IInterface> BoxInt(
    /* [in] */ Integer value)
{
    return CoreUtils::Box(value);
}

static Integer IntOf(
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        return -1;
    }
    AutoPtr<IInteger> integer = IInteger::Probe(obj);
    if (nullptr == integer) {
        return -1;
    }
    Integer value = -1;
    integer->GetValue(value);
    return value;
}

static AutoPtr<IInterface> BoxString(
    /* [in] */ const String& text)
{
    return CoreUtils::Box(text);
}

/**
 * java's IdentityHashMap holds null as a key: `put(null, v)` makes one pair,
 * `size()` answers one, and `get(null)` answers v. The stand-in the table uses
 * for an empty place must not be mistaken for the key itself.
 */
TEST(IdentityHashMapTest, NothingIsAKeyAsWell)
{
    AutoPtr<IdentityHashMap> map = new IdentityHashMap();
    AutoPtr<IInterface> one = BoxInt(1);

    ASSERT_EQ(NOERROR, map->Put(nullptr, one, nullptr));

    Integer size = -1;
    ASSERT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    Boolean there = false;
    ASSERT_EQ(NOERROR, map->ContainsKey(nullptr, there));
    EXPECT_TRUE(there);

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, map->Get(nullptr, got));
    EXPECT_EQ(one.Get(), got.Get());

    /* Putting it again is one pair with another value, not two pairs. */
    AutoPtr<IInterface> two = BoxInt(2);
    AutoPtr<IInterface> previous;
    ASSERT_EQ(NOERROR, map->Put(nullptr, two, (IInterface**)&previous));
    EXPECT_EQ(one.Get(), previous.Get());

    ASSERT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    got = nullptr;
    ASSERT_EQ(NOERROR, map->Get(nullptr, got));
    EXPECT_EQ(two.Get(), got.Get());

    /* The walk over the pairs answers the pair as well. */
    AutoPtr<ISet> entries;
    ASSERT_EQ(NOERROR, map->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    Integer pairs = -1;
    ASSERT_EQ(NOERROR, entries->GetSize(pairs));
    EXPECT_EQ(1, pairs);

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, entries->GetIterator(it));
    Boolean hasNext = false;
    ASSERT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_TRUE(hasNext);

    AutoPtr<IInterface> onePair;
    ASSERT_EQ(NOERROR, it->Next(onePair));
    AutoPtr<IMapEntry> entry = IMapEntry::Probe(onePair);
    ASSERT_NE(nullptr, entry.Get());

    AutoPtr<IInterface> key, value;
    ASSERT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_EQ(nullptr, key.Get());
    ASSERT_EQ(NOERROR, entry->GetValue(value));
    EXPECT_EQ(two.Get(), value.Get());

    /* And it goes like any other pair. */
    AutoPtr<IInterface> taken;
    ASSERT_EQ(NOERROR, map->Remove(nullptr, (IInterface**)&taken));
    EXPECT_EQ(two.Get(), taken.Get());

    ASSERT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);

    ASSERT_EQ(NOERROR, map->ContainsKey(nullptr, there));
    EXPECT_FALSE(there);
}

/**
 * Two things that are equal to each other but are not one object stand as two
 * keys, and each keeps its own value.
 */
TEST(IdentityHashMapTest, TwoEqualThingsStandAsTwoKeys)
{
    AutoPtr<IdentityHashMap> map = new IdentityHashMap();
    AutoPtr<IInterface> first = BoxString("same");
    AutoPtr<IInterface> second = BoxString("same");

    ASSERT_NE(first.Get(), second.Get());
    ASSERT_EQ(NOERROR, map->Put(first.Get(), BoxInt(1), nullptr));
    ASSERT_EQ(NOERROR, map->Put(second.Get(), BoxInt(2), nullptr));

    Integer size = -1;
    ASSERT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, map->Get(first.Get(), got));
    EXPECT_EQ(1, IntOf(got.Get()));

    got = nullptr;
    ASSERT_EQ(NOERROR, map->Get(second.Get(), got));
    EXPECT_EQ(2, IntOf(got.Get()));
}

/**
 * A pair taken out does not hide the ones that were put in after it and that
 * had probed past it: the run is closed when the pair goes.
 */
TEST(IdentityHashMapTest, TakingOneOutDoesNotHideTheOthers)
{
    AutoPtr<IdentityHashMap> map = new IdentityHashMap();
    const Integer HOW_MANY = 200;
    AutoPtr<IInterface> keys[HOW_MANY];

    for (Integer i = 0; i < HOW_MANY; i++) {
        keys[i] = BoxInt(i);
        ASSERT_EQ(NOERROR, map->Put(keys[i].Get(), BoxInt(i * 3), nullptr));
    }

    Integer size = -1;
    ASSERT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(HOW_MANY, size);

    /* Every other one goes. */
    for (Integer i = 0; i < HOW_MANY; i += 2) {
        AutoPtr<IInterface> taken;
        ASSERT_EQ(NOERROR, map->Remove(keys[i].Get(), (IInterface**)&taken));
        EXPECT_EQ(i * 3, IntOf(taken.Get()));
    }

    ASSERT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(HOW_MANY / 2, size);

    /* What still stands is found where it was put. */
    for (Integer i = 1; i < HOW_MANY; i += 2) {
        AutoPtr<IInterface> got;
        ASSERT_EQ(NOERROR, map->Get(keys[i].Get(), got));
        EXPECT_EQ(i * 3, IntOf(got.Get()));
    }

    /* And what went is not answered. */
    for (Integer i = 0; i < HOW_MANY; i += 2) {
        AutoPtr<IInterface> got;
        ASSERT_EQ(NOERROR, map->Get(keys[i].Get(), got));
        EXPECT_EQ(nullptr, got.Get());
    }
}

/**
 * The pairs of a map are the map's own: the set it hands out is not one a pair
 * can be put into, which is what java answers as well.
 */
TEST(IdentityHashMapTest, ThePairsCannotBePutIntoTheSet)
{
    AutoPtr<IdentityHashMap> map = new IdentityHashMap();
    ASSERT_EQ(NOERROR, map->Put(BoxInt(7), BoxInt(8), nullptr));

    AutoPtr<ISet> entries;
    ASSERT_EQ(NOERROR, map->GetEntrySet(entries));
    ASSERT_NE(nullptr, entries.Get());

    AutoPtr<ISet> other;
    ASSERT_EQ(NOERROR, map->GetEntrySet(other));

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, entries->GetIterator(it));
    AutoPtr<IInterface> one;
    ASSERT_EQ(NOERROR, it->Next(one));

    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION, other->Add(one.Get()));
}

/**
 * Setting a value through a pair sets it in the map, which is what a pair of
 * this map is for.
 */
TEST(IdentityHashMapTest, AValueSetThroughAPairLandsInTheMap)
{
    AutoPtr<IdentityHashMap> map = new IdentityHashMap();
    AutoPtr<IInterface> key = BoxInt(11);
    ASSERT_EQ(NOERROR, map->Put(key.Get(), BoxInt(12), nullptr));

    AutoPtr<ISet> entries;
    ASSERT_EQ(NOERROR, map->GetEntrySet(entries));
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, entries->GetIterator(it));
    AutoPtr<IInterface> one;
    ASSERT_EQ(NOERROR, it->Next(one));
    AutoPtr<IMapEntry> entry = IMapEntry::Probe(one);
    ASSERT_NE(nullptr, entry.Get());

    AutoPtr<IInterface> previous;
    ASSERT_EQ(NOERROR, entry->SetValue(BoxInt(13), (IInterface**)&previous));
    EXPECT_EQ(12, IntOf(previous.Get()));

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, map->Get(key.Get(), got));
    EXPECT_EQ(13, IntOf(got.Get()));
}

/**
 * What is put in is let go of only when the pair goes: the map keeps what it
 * was given, a caller that lets go of its own reference does not take the
 * value out of the map with it.
 */
TEST(IdentityHashMapTest, TheMapKeepsWhatItWasGiven)
{
    AutoPtr<IdentityHashMap> map = new IdentityHashMap();
    AutoPtr<IInterface> key = BoxInt(21);
    AutoPtr<IInterface> value = BoxInt(22);

    ASSERT_EQ(NOERROR, map->Put(key.Get(), value.Get(), nullptr));

    /* The caller's own reference on the value is let go of; the key stays, a
       table of this kind being asked by the object it was given. */
    value = nullptr;

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, map->Get(key.Get(), got));
    EXPECT_EQ(22, IntOf(got.Get()));
}
