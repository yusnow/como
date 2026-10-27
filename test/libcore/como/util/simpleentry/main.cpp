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

//---- What java answers to a scripted run over an entry ----

using como::util::CHashMap;
using como::util::CSimpleEntry;
using como::util::CSimpleImmutableEntry;
using como::util::IID_IMapEntry;
using como::util::IIterator;
using como::util::IMap;
using como::util::IMapEntry;
using como::util::ISet;

/** The name java gives to what a call was refused with. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::E_UNSUPPORTED_OPERATION_EXCEPTION) {
        return String("UnsupportedOperationException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    return String::Format("%d", ec);
}

static void AppendAnswer(
    /* [in, out] */ String& out,
    /* [in] */ const String& answer)
{
    if (out.GetLength() > 0) {
        out += String("|");
    }
    out += answer;
}

static void AppendDone(
    /* [in, out] */ String& out)
{
    AppendAnswer(out, String("-"));
}

/** What one thing says of itself, or ~ when there is none. */
static String TextOf(
    /* [in] */ IInterface* obj)
{
    return (nullptr == obj) ? String("~") : Object::ToString(obj);
}

static void AppendOne(
    /* [in, out] */ String& out,
    /* [in] */ ECode ec,
    /* [in] */ IInterface* obj)
{
    if (FAILED(ec)) {
        AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
    }
    else {
        AppendAnswer(out, TextOf(obj));
    }
}

static AutoPtr<IInterface> BoxedIn(
    /* [in] */ const String& token)
{
    if (token.Equals("~")) {
        return nullptr;
    }
    return CoreUtils::Box(atoi(token.string()));
}

/** What comes before and after the comma of a `k,v` step. */
static String After(
    /* [in] */ const String& text,
    /* [in] */ Integer comma)
{
    return text.Substring(comma + 1, text.GetLength());
}

/**
 * One scripted run over an entry, answered the way the java probe answers it.
 */
static String AskOfAnEntry(
    /* [in] */ const char* row)
{
    AutoPtr<IMapEntry> entry;
    AutoPtr<IMap> map;
    AutoPtr<IIterator> entries;
    String out;

    String all(row);
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        Integer colon = step.IndexOf(":");
        String op = (colon < 0) ? step : step.Substring(0, colon);
        String rest = (colon < 0) ? String("")
                                  : step.Substring(colon + 1, step.GetLength());

        if (op.Equals("n") || op.Equals("ni")) {
            Integer comma = rest.IndexOf(",");
            AutoPtr<IInterface> key = BoxedIn(rest.Substring(0, comma));
            AutoPtr<IInterface> value = BoxedIn(After(rest, comma));
            entry = nullptr;
            ECode ec = op.Equals("n")
                    ? CSimpleEntry::New(key, value, IID_IMapEntry, (IInterface**)&entry)
                    : CSimpleImmutableEntry::New(key, value, IID_IMapEntry, (IInterface**)&entry);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String("-"));
            continue;
        }
        if (op.Equals("hm")) {
            map = nullptr;
            entries = nullptr;
            ECode ec = CHashMap::New(IID_IMap, (IInterface**)&map);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
                continue;
            }
            Integer at = 0;
            while (at < rest.GetLength()) {
                Integer first = rest.IndexOf(",", at);
                if (first < 0) {
                    break;
                }
                Integer second = rest.IndexOf(",", first + 1);
                if (second < 0) {
                    second = rest.GetLength();
                }
                AutoPtr<IInterface> key = BoxedIn(rest.Substring(at, first));
                AutoPtr<IInterface> value = BoxedIn(rest.Substring(first + 1, second));
                map->Put(key, value);
                at = second + 1;
            }
            AppendDone(out);
            continue;
        }
        if (op.Equals("es")) {
            entries = nullptr;
            AutoPtr<ISet> set;
            ECode ec = map->GetEntrySet(set);
            if (FAILED(ec) || (nullptr == set.Get())) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
                continue;
            }
            ec = set->GetIterator(entries);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String("-"));
            continue;
        }
        if (op.Equals("en")) {
            AutoPtr<IInterface> one;
            ECode ec = entries->Next(one);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
                continue;
            }
            entry = IMapEntry::Probe(one);
            AppendDone(out);
            continue;
        }
        if (op.Equals("get")) {
            AutoPtr<IInterface> value;
            ECode ec = map->Get(BoxedIn(rest), value);
            AppendOne(out, ec, value.Get());
            continue;
        }

        if (nullptr == entry.Get()) {
            AppendAnswer(out, String("!NullPointerException"));
            continue;
        }

        if (op.Equals("ncopy")) {
            IMapEntry* was = entry.Get();
            AutoPtr<IMapEntry> copy;
            ECode ec = CSimpleEntry::New(was, IID_IMapEntry, (IInterface**)&copy);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String("-"));
            if (SUCCEEDED(ec)) {
                entry = copy;
            }
        }
        else if (op.Equals("gk")) {
            AutoPtr<IInterface> key;
            ECode ec = entry->GetKey(key);
            AppendOne(out, ec, key.Get());
        }
        else if (op.Equals("gv")) {
            AutoPtr<IInterface> value;
            ECode ec = entry->GetValue(value);
            AppendOne(out, ec, value.Get());
        }
        else if (op.Equals("str")) {
            String text;
            ECode ec = IObject::Probe(entry.Get())->ToString(text);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec) : text);
        }
        else if (op.Equals("hc")) {
            Long hash = 0;
            ECode ec = entry->GetHashCode(hash);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : String::Format("%lld", hash));
        }
        else if (op.Equals("sv")) {
            IInterface* prev = nullptr;
            ECode ec = entry->SetValue(BoxedIn(rest), &prev);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
            }
            else {
                AppendAnswer(out, TextOf(prev));
            }
            if (nullptr != prev) {
                prev->Release();
            }
        }
        else if (op.Equals("eq") || op.Equals("eqi")) {
            Integer comma = rest.IndexOf(",");
            AutoPtr<IInterface> key = BoxedIn(rest.Substring(0, comma));
            AutoPtr<IInterface> value = BoxedIn(After(rest, comma));
            AutoPtr<IMapEntry> other;
            ECode ec = op.Equals("eq")
                    ? CSimpleEntry::New(key, value, IID_IMapEntry, (IInterface**)&other)
                    : CSimpleImmutableEntry::New(key, value, IID_IMapEntry, (IInterface**)&other);
            if (FAILED(ec)) {
                AppendAnswer(out, String("!") + NameOfWhatWentWrong(ec));
                continue;
            }
            Boolean isEqual = false;
            ec = entry->Equals(other, isEqual);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : (isEqual ? String("true") : String("false")));
        }
        else if (op.Equals("eqn")) {
            Boolean isEqual = false;
            ECode ec = entry->Equals(CoreUtils::Box(1), isEqual);
            AppendAnswer(out, FAILED(ec) ? String("!") + NameOfWhatWentWrong(ec)
                                         : (isEqual ? String("true") : String("false")));
        }
        else {
            AppendAnswer(out, String("!RuntimeException"));
        }
    }

    return out;
}

struct WhatJavaAnsweredOfAnEntry {
    const char* spec;
    const char* answers;
};

static const WhatJavaAnsweredOfAnEntry JAVA_ANSWERED_OF_AN_ENTRY[] = {
    { "n:1,2;gk;gv;str;hc", "-|1|2|1=2|3" },
    { "n:1,2;sv:3;gv;str;hc", "-|2|3|1=3|2" },
    { "ni:1,2;gk;gv;str;hc", "-|1|2|1=2|3" },
    { "ni:1,2;sv:3;gv;str;hc", "-|!UnsupportedOperationException|2|1=2|3" },
    { "n:1,2;eq:1,2;eq:1,3;eqi:1,2;eqn", "-|true|false|true|false" },
    { "ni:1,2;eq:1,2;eqi:1,2;eqn", "-|true|true|false" },
    { "n:1,2;eq:2,1", "-|false" },
    { "n:~,~;gk;gv;str;hc;eq:~,~", "-|~|~|null=null|0|true" },
    { "n:1,2;ncopy;gk;gv;str;eq:1,2", "-|-|1|2|1=2|true" },
    { "n:3,4;sv:~;gv;str;hc", "-|4|~|3=null|3" },
    { "ni:~,~;gk;gv;str;hc", "-|~|~|null=null|0" },
    { "hm:1,2,3,4;get:1;get:3", "-|2|4" },
    { "hm:1,2;es;en;gk;gv;str;sv:9;get:1", "-|-|-|1|2|1=2|2|9" },
    { "hm:1,2;es;en;sv:9;str;hc", "-|-|-|2|1=9|8" },
    { "hm:1,2,3,4;es;en;en;gk;gv", "-|-|-|-|3|4" },
    { "n:5,6;hc;ni:5,6;hc", "-|3|-|3" },
    { "n:-1,0;hc;str", "-|-1|-1=0" },
};

#define HOW_MANY_JAVA_ANSWERS_OF_AN_ENTRY \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_AN_ENTRY) / sizeof(JAVA_ANSWERED_OF_AN_ENTRY[0])))

TEST(SimpleEntryTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERS_OF_AN_ENTRY;  i++) {
        String got = AskOfAnEntry(JAVA_ANSWERED_OF_AN_ENTRY[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_AN_ENTRY[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_AN_ENTRY[i].spec;
    }
}
