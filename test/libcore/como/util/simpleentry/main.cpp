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
#include "como.util.CSimpleEntry.h"
#include "como.util.CSimpleImmutableEntry.h"
#include "como.util.IMapEntry.h"
#include "como.util.IMap.h"
#include "como.util.ISet.h"
#include "como.util.IIterator.h"
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::IInteger;
using como::util::CHashMap;
using como::util::CSimpleEntry;
using como::util::CSimpleImmutableEntry;
using como::util::IID_IMap;
using como::util::IID_IMapEntry;
using como::util::IIterator;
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

static AutoPtr<IMapEntry> NewSimpleEntry(
    /* [in] */ Integer key,
    /* [in] */ Integer value)
{
    AutoPtr<IMapEntry> entry;
    CSimpleEntry::New(BoxInt(key), BoxInt(value), IID_IMapEntry,
            (IInterface**)&entry);
    return entry;
}

static AutoPtr<IMapEntry> NewSimpleImmutableEntry(
    /* [in] */ Integer key,
    /* [in] */ Integer value)
{
    AutoPtr<IMapEntry> entry;
    CSimpleImmutableEntry::New(BoxInt(key), BoxInt(value), IID_IMapEntry,
            (IInterface**)&entry);
    return entry;
}

TEST(SimpleEntryTest, TestSimpleEntryHoldsItsKeyAndValue)
{
    AutoPtr<IMapEntry> entry = NewSimpleEntry(7, 70);
    ASSERT_NE(nullptr, entry.Get());

    AutoPtr<IInterface> key, value;
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_EQ(NOERROR, entry->GetValue(value));
    EXPECT_EQ(7, UnboxInt(key));
    EXPECT_EQ(70, UnboxInt(value));
}

TEST(SimpleEntryTest, TestSimpleEntryValueIsSet)
{
    AutoPtr<IMapEntry> entry = NewSimpleEntry(1, 10);

    AutoPtr<IInterface> prev;
    EXPECT_EQ(NOERROR, entry->SetValue(BoxInt(20), &prev));
    EXPECT_EQ(10, UnboxInt(prev));

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, entry->GetValue(value));
    EXPECT_EQ(20, UnboxInt(value));

    // The key of an entry is not the thing that is set.
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_EQ(1, UnboxInt(key));
}

TEST(SimpleEntryTest, TestSimpleImmutableEntryRefusesToSetItsValue)
{
    AutoPtr<IMapEntry> entry = NewSimpleImmutableEntry(1, 10);
    ASSERT_NE(nullptr, entry.Get());

    // An entry that may not be changed says so rather than change itself.
    AutoPtr<IInterface> prev;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION,
            entry->SetValue(BoxInt(20), &prev));

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, entry->GetValue(value));
    EXPECT_EQ(10, UnboxInt(value));
}

TEST(SimpleEntryTest, TestImmutableEntryIsBuiltOutOfAnEntry)
{
    AutoPtr<IMapEntry> source = NewSimpleEntry(3, 30);
    AutoPtr<IMapEntry> copy;
    EXPECT_EQ(NOERROR, CSimpleImmutableEntry::New(source, IID_IMapEntry,
            (IInterface**)&copy));
    ASSERT_NE(nullptr, copy.Get());

    AutoPtr<IInterface> key, value;
    EXPECT_EQ(NOERROR, copy->GetKey(key));
    EXPECT_EQ(NOERROR, copy->GetValue(value));
    EXPECT_EQ(3, UnboxInt(key));
    EXPECT_EQ(30, UnboxInt(value));

    // The copy is its own entry: the one it was made of does not change it.
    EXPECT_EQ(NOERROR, source->SetValue(BoxInt(300)));
    EXPECT_EQ(NOERROR, copy->GetValue(value));
    EXPECT_EQ(30, UnboxInt(value));
}

TEST(SimpleEntryTest, TestEqualsAndHashCode)
{
    AutoPtr<IMapEntry> one = NewSimpleEntry(1, 10);
    AutoPtr<IMapEntry> same = NewSimpleEntry(1, 10);
    AutoPtr<IMapEntry> otherValue = NewSimpleEntry(1, 11);
    AutoPtr<IMapEntry> otherKey = NewSimpleEntry(2, 10);
    AutoPtr<IMapEntry> immutableSame = NewSimpleImmutableEntry(1, 10);

    Boolean result;
    EXPECT_EQ(NOERROR, one->Equals(same, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, one->Equals(immutableSame, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, one->Equals(otherValue, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, one->Equals(otherKey, result));
    EXPECT_FALSE(result);

    // An entry is not the same as the thing that is not an entry.
    EXPECT_EQ(NOERROR, one->Equals(BoxInt(1), result));
    EXPECT_FALSE(result);

    Long hashOne, hashSame, hashOther;
    EXPECT_EQ(NOERROR, one->GetHashCode(hashOne));
    EXPECT_EQ(NOERROR, same->GetHashCode(hashSame));
    EXPECT_EQ(NOERROR, otherValue->GetHashCode(hashOther));
    EXPECT_EQ(hashOne, hashSame);
    EXPECT_NE(hashOne, hashOther);
}

TEST(SimpleEntryTest, TestEntriesOfAMapAreEntries)
{
    // The entries a map hands back are the entries of this coclass, and they
    // answer for the pair they hold.
    AutoPtr<IMap> map;
    EXPECT_EQ(NOERROR, CHashMap::New(IID_IMap, (IInterface**)&map));
    for (Integer i = 0;  i < 100;  ++i) {
        EXPECT_EQ(NOERROR, map->Put(BoxInt(i), BoxInt(i * 3)));
    }

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    Integer size;
    EXPECT_EQ(NOERROR, entries->GetSize(size));
    EXPECT_EQ(100, size);

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, entries->GetIterator(it));
    Long sum = 0;
    Boolean hasNext;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry.Get());
        AutoPtr<IInterface> key, value;
        EXPECT_EQ(NOERROR, entry->GetKey(key));
        EXPECT_EQ(NOERROR, entry->GetValue(value));
        EXPECT_EQ(UnboxInt(key) * 3, UnboxInt(value));
        sum += UnboxInt(key);
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(4950LL, sum);
}

TEST(SimpleEntryTest, TestToStringNamesThePair)
{
    AutoPtr<IMapEntry> entry = NewSimpleEntry(7, 70);
    String str = Object::ToString(entry);
    EXPECT_FALSE(str.IsEmpty());
    EXPECT_NE(-1, str.IndexOf("7")); 
    EXPECT_NE(-1, str.IndexOf("70"));
}

/**
 * The value of a pair may be made into nothing, which is what java's
 * AbstractMap.SimpleEntry answers: setValue takes whatever it is given and
 * answers what stood there before, and a value that is nothing is one a pair
 * may be made to map to. (An entry that may not be changed refuses the call
 * outright either way, whether or not it is asked to change into nothing.)
 */
TEST(SimpleEntryTest, TestTheValueMayBeMadeIntoNothing)
{
    AutoPtr<IMapEntry> entry = NewSimpleEntry(1, 10);

    AutoPtr<IInterface> prev;
    EXPECT_EQ(NOERROR, entry->SetValue(nullptr, &prev));
    EXPECT_EQ(10, UnboxInt(prev));

    AutoPtr<IInterface> value = BoxInt(-1);
    EXPECT_EQ(NOERROR, entry->GetValue(value));
    EXPECT_TRUE(nullptr == value.Get());

    // The key is still there, so it is not the pair it was before.
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_EQ(1, UnboxInt(key));

    AutoPtr<IMapEntry> other = NewSimpleEntry(1, 10);
    Boolean result = true;
    EXPECT_EQ(NOERROR, entry->Equals(other, result));
    EXPECT_FALSE(result);

    // And two pairs whose values are nothing are the same pair.
    AutoPtr<IMapEntry> nothing = NewSimpleEntry(1, 20);
    EXPECT_EQ(NOERROR, nothing->SetValue(nullptr));
    EXPECT_EQ(NOERROR, entry->Equals(nothing, result));
    EXPECT_TRUE(result);
    Long hashOne = -1, hashOther = -2;
    EXPECT_EQ(NOERROR, entry->GetHashCode(hashOne));
    EXPECT_EQ(NOERROR, nothing->GetHashCode(hashOther));
    EXPECT_EQ(hashOne, hashOther);

    // An entry that may not be changed refuses it, nothing or not.
    AutoPtr<IMapEntry> immutable = NewSimpleImmutableEntry(1, 10);
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, immutable->SetValue(nullptr));
}
