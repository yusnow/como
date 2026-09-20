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

#include "como.util.CSimpleEntry.h"
#include "como.util.CSimpleImmutableEntry.h"
#include "como.util.IMapEntry.h"
#include <comoobj.h>
#include "como.core.ICharSequence.h"
#include <como/core/CoreUtils.h>
#include <comosp.h>
#include <gtest/gtest.h>
#include <vector>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::util::CSimpleEntry;
using como::util::CSimpleImmutableEntry;
using como::util::IID_IMapEntry;
using como::util::IMapEntry;

static AutoPtr<IMapEntry> NewImmutableEntry(
    /* [in] */ IInterface* key,
    /* [in] */ IInterface* value)
{
    AutoPtr<IMapEntry> entry;
    CSimpleImmutableEntry::New(key, value, IID_IMapEntry, (IInterface**)&entry);
    return entry;
}

/** The string a boxed setting of an entry stands for. */
static String StrOf(
    /* [in] */ IInterface* obj)
{
    return CoreUtils::Unbox(ICharSequence::Probe(obj));
}

/** The strings of the answers are compared by what they say, not by where
 * they are held. */
static void ExpectSameString(
    /* [in] */ const String& expected,
    /* [in] */ const String& actual)
{
    EXPECT_TRUE(actual.Equals(expected)) << "was asked for ["
            << expected.string() << "] but answered [" << actual.string() << "]";
}

TEST(SimpleImmutableEntryTest, TestIsRegisteredAsSimpleImmutableEntry)
{
    AutoPtr<IMapEntry> entry = NewImmutableEntry(CoreUtils::Box(String("key")),
            CoreUtils::Box(String("value")));
    ASSERT_NE(nullptr, entry.Get());
    EXPECT_NE(nullptr, IMapEntry::Probe(entry.Get()));
}

TEST(SimpleImmutableEntryTest, TestEveryConstructor)
{
    // The entry of a key and a value of its own.
    AutoPtr<IMapEntry> own = NewImmutableEntry(CoreUtils::Box(String("key")),
            CoreUtils::Box(String("value")));
    ASSERT_NE(nullptr, own.Get());

    AutoPtr<IInterface> key, value;
    EXPECT_EQ(NOERROR, own->GetKey(key));
    EXPECT_EQ(NOERROR, own->GetValue(value));
    ExpectSameString(String("key"), StrOf(key));
    ExpectSameString(String("value"), StrOf(value));

    // The entry that is made of another entry holds what that one holds.
    AutoPtr<IMapEntry> made;
    EXPECT_EQ(NOERROR, CSimpleImmutableEntry::New(own, IID_IMapEntry,
            (IInterface**)&made));
    ASSERT_NE(nullptr, made.Get());
    AutoPtr<IInterface> madeKey, madeValue;
    EXPECT_EQ(NOERROR, made->GetKey(madeKey));
    EXPECT_EQ(NOERROR, made->GetValue(madeValue));
    ExpectSameString(String("key"), StrOf(madeKey));
    ExpectSameString(String("value"), StrOf(madeValue));
}

TEST(SimpleImmutableEntryTest, TestTheValueIsNeverChanged)
{
    AutoPtr<IMapEntry> entry = NewImmutableEntry(CoreUtils::Box(String("key")),
            CoreUtils::Box(String("value")));
    ASSERT_NE(nullptr, entry.Get());

    // The value of an entry that may not be changed is not changed, and
    // what is held is still answered for it.
    AutoPtr<IInterface> prev;
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, entry->SetValue(
            CoreUtils::Box(String("other")), &prev));

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, entry->GetValue(value));
    ExpectSameString(String("value"), StrOf(value));
}

TEST(SimpleImmutableEntryTest, TestEqualsAndHashCode)
{
    AutoPtr<IMapEntry> one = NewImmutableEntry(CoreUtils::Box(String("key")),
            CoreUtils::Box(String("value")));
    AutoPtr<IMapEntry> same = NewImmutableEntry(CoreUtils::Box(String("key")),
            CoreUtils::Box(String("value")));
    AutoPtr<IMapEntry> other = NewImmutableEntry(CoreUtils::Box(String("key")),
            CoreUtils::Box(String("other")));
    ASSERT_NE(nullptr, one.Get());
    ASSERT_NE(nullptr, same.Get());
    ASSERT_NE(nullptr, other.Get());

    // Two entries of the same key and the same value are the same entry.
    Boolean result;
    EXPECT_EQ(NOERROR, one->Equals(same, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, one->Equals(other, result));
    EXPECT_FALSE(result);

    Long oneHash, sameHash, otherHash;
    EXPECT_EQ(NOERROR, one->GetHashCode(oneHash));
    EXPECT_EQ(NOERROR, same->GetHashCode(sameHash));
    EXPECT_EQ(NOERROR, other->GetHashCode(otherHash));
    EXPECT_EQ(oneHash, sameHash);

    // An entry is named by its key and its value.
    String desc = Object::ToString(one.Get());
    EXPECT_FALSE(desc.IsEmpty());
}

TEST(SimpleImmutableEntryTest, TestLargeScaleEntries)
{
    const Integer count = 2000;
    std::vector<AutoPtr<IMapEntry>> entries;
    entries.reserve(count);
    for (Integer i = 0;  i < count;  ++i) {
        AutoPtr<IMapEntry> entry = NewImmutableEntry(
                CoreUtils::Box(String::Format("key-%d", i)),
                CoreUtils::Box(String::Format("value-%d", i)));
        ASSERT_NE(nullptr, entry.Get());
        entries.push_back(entry);
    }

    // Every one of them answers for the key and the value it was given.
    for (Integer i = 0;  i < count;  ++i) {
        AutoPtr<IMapEntry> entry = entries[i];
        ASSERT_NE(nullptr, entry.Get());
        AutoPtr<IInterface> key, value;
        EXPECT_EQ(NOERROR, entry->GetKey(key));
        EXPECT_EQ(NOERROR, entry->GetValue(value));
        ExpectSameString(String::Format("key-%d", i), StrOf(key));
        ExpectSameString(String::Format("value-%d", i), StrOf(value));
    }
}

/**
 * An entry that is not there is not one that another entry can be made
 * of: the entry is told about it rather than being made of nothing.
 */
TEST(SimpleImmutableEntryTest, TestAnEntryThatIsNotThereIsNotOneToBeMadeOf)
{
    AutoPtr<IMapEntry> made;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CSimpleImmutableEntry::New((IMapEntry*)nullptr, IID_IMapEntry,
                    (IInterface**)&made));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CSimpleEntry::New((IMapEntry*)nullptr, IID_IMapEntry,
                    (IInterface**)&made));
}

/**
 * Nothing is a key of an entry and nothing is a value of it: the entry is
 * made of them, it answers nothing for them, and two entries of nothing
 * are the same entry.
 */
TEST(SimpleImmutableEntryTest, TestNothingIsAKeyAndNothingIsAValue)
{
    AutoPtr<IMapEntry> entry = NewImmutableEntry(nullptr, nullptr);
    ASSERT_NE(nullptr, entry.Get());

    AutoPtr<IInterface> key = CoreUtils::Box(String("not nothing"));
    AutoPtr<IInterface> value = CoreUtils::Box(String("not nothing"));
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_EQ(NOERROR, entry->GetValue(value));
    EXPECT_EQ(nullptr, key.Get());
    EXPECT_EQ(nullptr, value.Get());

    // The hash of an entry of nothing is nought, and it is named by
    // nothing on either side of the mark between them.
    Long hash = -1;
    EXPECT_EQ(NOERROR, entry->GetHashCode(hash));
    EXPECT_EQ(0, hash);

    String desc = Object::ToString(entry.Get());
    ExpectSameString(String("null=null"), desc);

    // Two entries of nothing are the same entry.
    AutoPtr<IMapEntry> twin = NewImmutableEntry(nullptr, nullptr);
    ASSERT_NE(nullptr, twin.Get());
    Boolean same = false;
    EXPECT_EQ(NOERROR, entry->Equals(twin, same));
    EXPECT_TRUE(same);
}

/**
 * The entry is named by the key and the value of it, with the two of them
 * told apart by the mark between them.
 */
TEST(SimpleImmutableEntryTest, TestTheEntryIsNamedByItsKeyAndItsValue)
{
    AutoPtr<IMapEntry> entry = NewImmutableEntry(CoreUtils::Box(String("key")),
            CoreUtils::Box(String("value")));
    ASSERT_NE(nullptr, entry.Get());

    ExpectSameString(String("key=value"), Object::ToString(entry.Get()));

    // An entry of nothing as its value is named by the key and nothing.
    AutoPtr<IMapEntry> valueless = NewImmutableEntry(
            CoreUtils::Box(String("key")), nullptr);
    ASSERT_NE(nullptr, valueless.Get());
    ExpectSameString(String("key=null"), Object::ToString(valueless.Get()));
}

/**
 * The value of an entry that may be changed is changed, and what it held
 * before is answered for it; the value of one that may not be changed is
 * not, and it says so rather than answering as if it had been.
 */
TEST(SimpleImmutableEntryTest, TestTheValueOfAnEntryThatMayBeChanged)
{
    AutoPtr<IMapEntry> immutable = NewImmutableEntry(
            CoreUtils::Box(String("key")), CoreUtils::Box(String("value")));
    ASSERT_NE(nullptr, immutable.Get());

    AutoPtr<IMapEntry> mutable_;
    EXPECT_EQ(NOERROR, CSimpleEntry::New(CoreUtils::Box(String("key")),
            CoreUtils::Box(String("value")), IID_IMapEntry,
            (IInterface**)&mutable_));
    ASSERT_NE(nullptr, mutable_.Get());

    // The two of them are the same entry while they hold the same value.
    Boolean same = false;
    EXPECT_EQ(NOERROR, immutable->Equals(mutable_, same));
    EXPECT_TRUE(same);

    // What is put in the one that may be changed is answered for it, and
    // what it held before is handed back.
    AutoPtr<IInterface> previous;
    EXPECT_EQ(NOERROR, mutable_->SetValue(CoreUtils::Box(String("other")),
            &previous));
    ExpectSameString(String("value"), StrOf(previous));

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, mutable_->GetValue(value));
    ExpectSameString(String("other"), StrOf(value));

    // And the two of them are not the same entry any longer.
    EXPECT_EQ(NOERROR, immutable->Equals(mutable_, same));
    EXPECT_FALSE(same);

    // The one that may not be changed says so when it is asked to change
    // what it holds, and it holds what it did.
    previous = nullptr;
    EXPECT_EQ(como::E_UNSUPPORTED_OPERATION_EXCEPTION, immutable->SetValue(
            CoreUtils::Box(String("other")), &previous));
    EXPECT_EQ(nullptr, previous.Get());
    EXPECT_EQ(NOERROR, immutable->GetValue(value));
    ExpectSameString(String("value"), StrOf(value));
}

/**
 * Two entries of the same key and the same value are the same entry, and
 * the hash of an entry is made of the two of them; a thing that is not an
 * entry at all is not the same as one.
 */
TEST(SimpleImmutableEntryTest, TestTwoEntriesOfTheSameKeyAndValueAreTheSame)
{
    AutoPtr<IMapEntry> one = NewImmutableEntry(CoreUtils::Box(String("key")),
            CoreUtils::Box(String("value")));
    AutoPtr<IMapEntry> same = NewImmutableEntry(CoreUtils::Box(String("key")),
            CoreUtils::Box(String("value")));
    AutoPtr<IMapEntry> otherKey = NewImmutableEntry(
            CoreUtils::Box(String("other")), CoreUtils::Box(String("value")));
    AutoPtr<IMapEntry> otherValue = NewImmutableEntry(
            CoreUtils::Box(String("key")), CoreUtils::Box(String("other")));
    ASSERT_NE(nullptr, one.Get());
    ASSERT_NE(nullptr, same.Get());
    ASSERT_NE(nullptr, otherKey.Get());
    ASSERT_NE(nullptr, otherValue.Get());

    Boolean result = false;
    EXPECT_EQ(NOERROR, one->Equals(same, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, one->Equals(otherKey, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, one->Equals(otherValue, result));
    EXPECT_FALSE(result);

    // A thing that is not an entry at all is not the same as one, and an
    // entry is the same as itself.
    EXPECT_EQ(NOERROR, one->Equals(CoreUtils::Box(String("key")), result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, one->Equals(nullptr, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, one->Equals(one, result));
    EXPECT_TRUE(result);

    // The hash of an entry is made of the key and the value of it: it is
    // the same for two entries that are the same, and it is not the same
    // for one of a different value.
    Long oneHash = 0, sameHash = 0, otherHash = 0;
    EXPECT_EQ(NOERROR, one->GetHashCode(oneHash));
    EXPECT_EQ(NOERROR, same->GetHashCode(sameHash));
    EXPECT_EQ(NOERROR, otherValue->GetHashCode(otherHash));
    EXPECT_EQ(oneHash, sameHash);
    EXPECT_NE(oneHash, otherHash);
}

