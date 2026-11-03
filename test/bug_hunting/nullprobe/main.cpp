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

// What is answered when a null pointer is handed to a public API: a
// collection, a builder, a MessageFormat and a TimeZone.
//
// These were written as a probe first: each case handed a null pointer to a
// public API and printed what came back, with nothing asserted, to find out
// whether any of them fell over. None did - every one of them either answered
// with E_NULL_POINTER_EXCEPTION or took the null in, and which of the two it
// was followed Java in every case. What was printed is now what is asserted.
//
// The cases that answer NOERROR are not here as padding: they are what shows
// that a null is a lawful element of a HashSet, a LinkedList, a Vector, a
// StringBuilder and a HashMap, and that the cases asking for a
// NullPointerException are asking for it of something that answers.

#include <comoobj.h>
#include <comosp.h>

#include <gtest/gtest.h>

#include "libcore.h"
#include "como/core/CoreUtils.h"
#include "como.core.CStringBuilder.h"
#include "como.core.CStringBuffer.h"
#include "como.core.IStringBuilder.h"
#include "como.core.IStringBuffer.h"
#include "como.text.CMessageFormat.h"
#include "como.text.IMessageFormat.h"
#include "como.util.CSimpleTimeZone.h"
#include "como.util.ISimpleTimeZone.h"
#include "como.util.ITimeZone.h"
#include "como.math.CBigInteger.h"
#include "como.math.IBigInteger.h"
#include "como.util.CLinkedList.h"
#include "como.util.ILinkedList.h"
#include "como.util.CStack.h"
#include "como.util.IStack.h"
#include "como.util.ISortedMap.h"
#include "como.util.INavigableMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.CArrayList.h"
#include "como.util.CHashMap.h"
#include "como.util.CHashSet.h"
#include "como.util.CHashtable.h"
#include "como.util.CLinkedList.h"
#include "como.util.CProperties.h"
#include "como.math.CBigDecimal.h"
#include "como.math.IBigDecimal.h"
#include "como.text.CChoiceFormat.h"
#include "como.text.IChoiceFormat.h"
#include "como.text.INumberFormat.h"
#include "como.core.INumber.h"
#include "como.util.CLocale.h"
#include <como/util/LocaleFactory.h>
#include "como.util.CTreeMap.h"
#include "como.util.CTreeSet.h"
#include "como.io.CFile.h"
#include "como.io.IFile.h"
#include "como.net.IURI.h"
#include "como.util.IComparator.h"
#include "como.util.ILocale.h"
#include <como/util/Collections.h>
#include <como/util/TimeZone.h>
#include "como.util.CVector.h"
#include "como.util.IArrayList.h"
#include "como.util.ICollection.h"
#include "como.util.IHashMap.h"
#include "como.util.IHashSet.h"
#include "como.util.IHashtable.h"
#include "como.util.ILinkedList.h"
#include "como.util.IList.h"
#include "como.util.IMap.h"
#include "como.util.IProperties.h"
#include "como.util.ISet.h"
#include "como.util.ITreeMap.h"
#include "como.util.ITreeSet.h"
#include "como.util.IVector.h"

using namespace como;

using como::core::CStringBuilder;
using como::core::CStringBuffer;
using como::core::ICharSequence;
using como::core::IID_IStringBuilder;
using como::core::IID_IStringBuffer;
using como::core::IStringBuilder;
using como::core::IStringBuffer;
using como::text::CMessageFormat;
using como::text::IID_IMessageFormat;
using como::text::IMessageFormat;
using como::text::CChoiceFormat;
using como::text::IID_IChoiceFormat;
using como::text::IChoiceFormat;
using como::text::INumberFormat;
using como::core::INumber;
using como::util::CSimpleTimeZone;
using como::util::IID_ISimpleTimeZone;
using como::util::ITimeZone;
using como::math::CBigInteger;
using como::math::IID_IBigInteger;
using como::math::IBigInteger;
using como::math::CBigDecimal;
using como::math::IID_IBigDecimal;
using como::math::IBigDecimal;
using como::util::Collections;
using como::util::TimeZone;
using como::util::CLocale;
using como::util::LocaleFactory;
using como::util::IID_ILocale;
using como::util::ILocale;
using como::util::IComparator;
using como::util::ISortedSet;
using como::util::IID_ISortedSet;
using como::io::CFile;
using como::io::IID_IFile;
using como::net::IURI;
using como::util::CLinkedList;
using como::util::IID_ILinkedList;
using como::util::ILinkedList;
using como::util::CStack;
using como::util::IID_IStack;
using como::util::IStack;
using como::util::IID_ISortedMap;
using como::util::ISortedMap;
using como::util::IID_INavigableMap;
using como::util::INavigableMap;
using como::util::IMapEntry;
using como::util::E_EMPTY_STACK_EXCEPTION;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::CArrayList;
using como::util::CHashMap;
using como::util::CHashSet;
using como::util::CHashtable;
using como::util::CLinkedList;
using como::util::CProperties;
using como::util::CTreeMap;
using como::util::CTreeSet;
using como::util::CVector;
using como::util::ICollection;
using como::util::IID_IArrayList;
using como::util::IID_IHashMap;
using como::util::IID_IHashSet;
using como::util::IID_IHashtable;
using como::util::IID_ILinkedList;
using como::util::IID_IProperties;
using como::util::IID_ITreeMap;
using como::util::IID_ITreeSet;
using como::util::IID_IVector;
using como::util::ILinkedList;
using como::util::IMap;
using como::util::ISet;
using como::util::IVector;

static AutoPtr<IInterface> NewOf(
    /* [in] */ ECode (*factory)(const InterfaceID&, IInterface**),
    /* [in] */ const InterfaceID& iid)
{
    AutoPtr<IInterface> o;
    factory(iid, (IInterface**)&o);
    return o;
}

static AutoPtr<IInterface> AnElement()
{
    return como::core::CoreUtils::Box(Integer(1));
}

//-------------------------------------------------------------------------
// A sorted map asked for a key that is not there: java.util.TreeMap.getEntry
// answers a null key with a NullPointerException when there is no comparator,
// and so do put, containsKey, remove and putAll, all of which reach it.
//-------------------------------------------------------------------------

TEST(CollectionNullArgument, TreeMapGet)
{
    AutoPtr<IInterface> o = NewOf(&CTreeMap::New, IID_ITreeMap);
    AutoPtr<IMap> m = IMap::Probe(o);
    AutoPtr<IInterface> v;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->Get(nullptr, v));
}

TEST(CollectionNullArgument, TreeMapPut)
{
    AutoPtr<IInterface> o = NewOf(&CTreeMap::New, IID_ITreeMap);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->Put(nullptr, AnElement()));
}

TEST(CollectionNullArgument, TreeMapContainsKey)
{
    AutoPtr<IInterface> o = NewOf(&CTreeMap::New, IID_ITreeMap);
    AutoPtr<IMap> m = IMap::Probe(o);
    Boolean b = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->ContainsKey(nullptr, b));
}

TEST(CollectionNullArgument, TreeMapRemove)
{
    AutoPtr<IInterface> o = NewOf(&CTreeMap::New, IID_ITreeMap);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->Remove(nullptr));
}

TEST(CollectionNullArgument, TreeMapPutAll)
{
    AutoPtr<IInterface> o = NewOf(&CTreeMap::New, IID_ITreeMap);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->PutAll(nullptr));
}

// The same question asked of a map that has an entry to compare against,
// which is the other way through getEntry.
TEST(CollectionNullArgument, TreeMapGetWithAnEntry)
{
    AutoPtr<IInterface> o = NewOf(&CTreeMap::New, IID_ITreeMap);
    AutoPtr<IMap> m = IMap::Probe(o);
    m->Put(AnElement(), AnElement());
    AutoPtr<IInterface> v;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->Get(nullptr, v));
}

//-------------------------------------------------------------------------
// TreeSet, which is a TreeMap underneath: java.util.TreeSet.add hands the
// element to that map as a key, and a null key is refused there.
//-------------------------------------------------------------------------

TEST(CollectionNullArgument, TreeSetAdd)
{
    AutoPtr<IInterface> o = NewOf(&CTreeSet::New, IID_ITreeSet);
    AutoPtr<ISet> s = ISet::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, s->Add(nullptr));
}

TEST(CollectionNullArgument, TreeSetContains)
{
    AutoPtr<IInterface> o = NewOf(&CTreeSet::New, IID_ITreeSet);
    AutoPtr<ISet> s = ISet::Probe(o);
    Boolean b = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, s->Contains(nullptr, b));
}

TEST(CollectionNullArgument, TreeSetRemove)
{
    AutoPtr<IInterface> o = NewOf(&CTreeSet::New, IID_ITreeSet);
    AutoPtr<ISet> s = ISet::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, s->Remove(nullptr));
}

//-------------------------------------------------------------------------
// Hashtable, and Properties which is one underneath: java.util.Hashtable.put
// answers a null value with a NullPointerException outright, and a null key
// is refused by the hash that is taken of it.
//-------------------------------------------------------------------------

TEST(CollectionNullArgument, HashtablePut)
{
    AutoPtr<IInterface> o = NewOf(&CHashtable::New, IID_IHashtable);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->Put(nullptr, AnElement()));
}

TEST(CollectionNullArgument, HashtablePutNullValue)
{
    AutoPtr<IInterface> o = NewOf(&CHashtable::New, IID_IHashtable);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->Put(AnElement(), nullptr));
}

TEST(CollectionNullArgument, HashtableGet)
{
    AutoPtr<IInterface> o = NewOf(&CHashtable::New, IID_IHashtable);
    AutoPtr<IMap> m = IMap::Probe(o);
    AutoPtr<IInterface> v;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->Get(nullptr, v));
}

TEST(CollectionNullArgument, HashtableContainsKey)
{
    AutoPtr<IInterface> o = NewOf(&CHashtable::New, IID_IHashtable);
    AutoPtr<IMap> m = IMap::Probe(o);
    Boolean b = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->ContainsKey(nullptr, b));
}

TEST(CollectionNullArgument, HashtableRemove)
{
    AutoPtr<IInterface> o = NewOf(&CHashtable::New, IID_IHashtable);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->Remove(nullptr));
}

TEST(CollectionNullArgument, HashtablePutAll)
{
    AutoPtr<IInterface> o = NewOf(&CHashtable::New, IID_IHashtable);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->PutAll(nullptr));
}

TEST(CollectionNullArgument, PropertiesPut)
{
    AutoPtr<IInterface> o = NewOf(&CProperties::New, IID_IProperties);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->Put(nullptr, AnElement()));
}

TEST(CollectionNullArgument, PropertiesPutNullValue)
{
    AutoPtr<IInterface> o = NewOf(&CProperties::New, IID_IProperties);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->Put(AnElement(), nullptr));
}

TEST(CollectionNullArgument, PropertiesGet)
{
    AutoPtr<IInterface> o = NewOf(&CProperties::New, IID_IProperties);
    AutoPtr<IMap> m = IMap::Probe(o);
    AutoPtr<IInterface> v;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, m->Get(nullptr, v));
}

//-------------------------------------------------------------------------
// Handed no collection at all: java.util.AbstractCollection reads the
// collection - addAll takes c.toArray() and containsAll walks it - so both
// answer a null with a NullPointerException.
//-------------------------------------------------------------------------

TEST(CollectionNullArgument, LinkedListAddAll)
{
    AutoPtr<IInterface> o = NewOf(&CLinkedList::New, IID_ILinkedList);
    AutoPtr<ILinkedList> l = ILinkedList::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, l->AddAll(nullptr));
}

TEST(CollectionNullArgument, LinkedListAddAllIndexed)
{
    AutoPtr<IInterface> o = NewOf(&CLinkedList::New, IID_ILinkedList);
    AutoPtr<ILinkedList> l = ILinkedList::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, l->AddAll(0, nullptr));
}

TEST(CollectionNullArgument, LinkedListContainsAll)
{
    AutoPtr<IInterface> o = NewOf(&CLinkedList::New, IID_ILinkedList);
    AutoPtr<ICollection> l = ICollection::Probe(o);
    Boolean b = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, l->ContainsAll(nullptr, b));
}

TEST(CollectionNullArgument, VectorAddAll)
{
    AutoPtr<IInterface> o = NewOf(&CVector::New, IID_IVector);
    AutoPtr<ICollection> v = ICollection::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, v->AddAll(nullptr));
}

TEST(CollectionNullArgument, VectorContainsAll)
{
    AutoPtr<IInterface> o = NewOf(&CVector::New, IID_IVector);
    AutoPtr<ICollection> v = ICollection::Probe(o);
    Boolean b = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, v->ContainsAll(nullptr, b));
}

TEST(CollectionNullArgument, ArrayListAddAll)
{
    AutoPtr<IInterface> o = NewOf(&CArrayList::New, IID_IArrayList);
    AutoPtr<ICollection> a = ICollection::Probe(o);
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, a->AddAll(nullptr));
}

TEST(CollectionNullArgument, ArrayListContainsAll)
{
    AutoPtr<IInterface> o = NewOf(&CArrayList::New, IID_IArrayList);
    AutoPtr<ICollection> a = ICollection::Probe(o);
    Boolean b = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, a->ContainsAll(nullptr, b));
}

//-------------------------------------------------------------------------
// And what is taken in rather than refused: a null is a lawful element of a
// HashSet, a LinkedList and a Vector, a lawful key and a lawful value of a
// HashMap, and - the keys being what a TreeMap compares, not the values - a
// lawful value of a TreeMap.
//-------------------------------------------------------------------------

TEST(CollectionNullArgument, HashSetAddTakesANullElement)
{
    AutoPtr<IInterface> o = NewOf(&CHashSet::New, IID_IHashSet);
    AutoPtr<ICollection> s = ICollection::Probe(o);
    EXPECT_EQ(NOERROR, s->Add(nullptr));
}

TEST(CollectionNullArgument, LinkedListAddTakesANullElement)
{
    AutoPtr<IInterface> o = NewOf(&CLinkedList::New, IID_ILinkedList);
    AutoPtr<ILinkedList> l = ILinkedList::Probe(o);
    EXPECT_EQ(NOERROR, l->Add(nullptr));
}

TEST(CollectionNullArgument, VectorAddTakesANullElement)
{
    AutoPtr<IInterface> o = NewOf(&CVector::New, IID_IVector);
    AutoPtr<ICollection> v = ICollection::Probe(o);
    EXPECT_EQ(NOERROR, v->Add(nullptr));
}

TEST(CollectionNullArgument, HashMapPutTakesANullKey)
{
    AutoPtr<IInterface> o = NewOf(&CHashMap::New, IID_IHashMap);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(NOERROR, m->Put(nullptr, AnElement()));
}

TEST(CollectionNullArgument, HashMapPutTakesANullValue)
{
    AutoPtr<IInterface> o = NewOf(&CHashMap::New, IID_IHashMap);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(NOERROR, m->Put(AnElement(), nullptr));
}

TEST(CollectionNullArgument, TreeMapPutTakesANullValue)
{
    AutoPtr<IInterface> o = NewOf(&CTreeMap::New, IID_ITreeMap);
    AutoPtr<IMap> m = IMap::Probe(o);
    EXPECT_EQ(NOERROR, m->Put(AnElement(), nullptr));
}

//-------------------------------------------------------------------------
// A builder asked to append nothing: java.util.AbstractStringBuilder answers
// a null CharSequence with appendNull, so "null" is what goes in and there is
// no failure to report. An Object, and a StringBuffer, are treated the same.
//-------------------------------------------------------------------------

static AutoPtr<IStringBuilder> ABuilder()
{
    AutoPtr<IInterface> o;
    CStringBuilder::New(IID_IStringBuilder, (IInterface**)&o);
    return IStringBuilder::Probe(o);
}

TEST(BuilderNullArgument, AppendTakesANullObject)
{
    AutoPtr<IStringBuilder> b = ABuilder();
    EXPECT_EQ(NOERROR, b->Append((IInterface*)nullptr));
}

TEST(BuilderNullArgument, AppendTakesANullSequence)
{
    AutoPtr<IStringBuilder> b = ABuilder();
    EXPECT_EQ(NOERROR, b->Append((ICharSequence*)nullptr));
}

TEST(BuilderNullArgument, AppendTakesANullStringBuffer)
{
    AutoPtr<IStringBuilder> b = ABuilder();
    EXPECT_EQ(NOERROR, b->Append((IStringBuffer*)nullptr));
}

TEST(BuilderNullArgument, InsertTakesANullObject)
{
    AutoPtr<IStringBuilder> b = ABuilder();
    EXPECT_EQ(NOERROR, b->Insert(0, (IInterface*)nullptr));
}

TEST(BuilderNullArgument, InsertTakesANullSequence)
{
    AutoPtr<IStringBuilder> b = ABuilder();
    EXPECT_EQ(NOERROR, b->Insert(0, (ICharSequence*)nullptr));
}

TEST(BuilderNullArgument, StringBufferAppendTakesANullObject)
{
    AutoPtr<IInterface> o;
    CStringBuffer::New(IID_IStringBuffer, (IInterface**)&o);
    AutoPtr<IStringBuffer> b = IStringBuffer::Probe(o);
    EXPECT_EQ(NOERROR, b->Append((IInterface*)nullptr));
}

//-------------------------------------------------------------------------
// MessageFormat: setLocale (MessageFormat.java:402) and setFormat (:696)
// only store what they are given, so a null goes in and nothing is asked of
// it. Subformat is the other way about: :1244 reads result.length() first
// thing, so there is nothing to format a null result into, and parse reads
// pos.index (:970), so there is no parsing without one.
//-------------------------------------------------------------------------

static AutoPtr<IMessageFormat> AMessageFormat()
{
    AutoPtr<IInterface> o;
    CMessageFormat::New(String("{0}"), IID_IMessageFormat, (IInterface**)&o);
    return IMessageFormat::Probe(o);
}

TEST(MessageFormatNullArgument, SetLocaleTakesANull)
{
    AutoPtr<IMessageFormat> f = AMessageFormat();
    EXPECT_EQ(NOERROR, f->SetLocale(nullptr));
}

TEST(MessageFormatNullArgument, SetFormatTakesANull)
{
    AutoPtr<IMessageFormat> f = AMessageFormat();
    EXPECT_EQ(NOERROR, f->SetFormat(0, nullptr));
}

TEST(MessageFormatNullArgument, SetFormatByArgumentIndexTakesANull)
{
    AutoPtr<IMessageFormat> f = AMessageFormat();
    EXPECT_EQ(NOERROR, f->SetFormatByArgumentIndex(0, nullptr));
}

TEST(MessageFormatNullArgument, FormatNeedsAResult)
{
    AutoPtr<IMessageFormat> f = AMessageFormat();
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              f->Format(AnElement(), nullptr, nullptr));
}

TEST(MessageFormatNullArgument, ParseObjectNeedsAPosition)
{
    AutoPtr<IMessageFormat> f = AMessageFormat();
    AutoPtr<IInterface> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              f->ParseObject(String("x"), nullptr, r));
}

//-------------------------------------------------------------------------
// TimeZone: hasSameRules answers false of a zone that is not there - it is
// written as "other != null && ..." (TimeZone.java:754), and SimpleTimeZone
// asks whether the other is one of its own (:917) - and a locale that is not
// there is answered with the default one (:132). inDaylightTime is the one
// that reads its argument, at :862, where date.getTime() is taken.
//-------------------------------------------------------------------------

static AutoPtr<ITimeZone> ATimeZone()
{
    AutoPtr<IInterface> o;
    CSimpleTimeZone::New(0, String("Asia/Shanghai"), IID_ISimpleTimeZone, (IInterface**)&o);
    return ITimeZone::Probe(o);
}

TEST(TimeZoneNullArgument, HasSameRulesAnswersFalseOfNothing)
{
    AutoPtr<ITimeZone> z = ATimeZone();
    Boolean b = true;
    EXPECT_EQ(NOERROR, z->HasSameRules(nullptr, b));
    EXPECT_FALSE(b);
}

TEST(TimeZoneNullArgument, InDaylightTimeNeedsADate)
{
    AutoPtr<ITimeZone> z = ATimeZone();
    Boolean b = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, z->InDaylightTime(nullptr, b));
}

TEST(TimeZoneNullArgument, GetDisplayNameTakesANullLocale)
{
    AutoPtr<ITimeZone> z = ATimeZone();
    String n;
    EXPECT_EQ(NOERROR, z->GetDisplayName(nullptr, n));
}

//-------------------------------------------------------------------------
// BigInteger, handed a null where another BigInteger should be. Every one of
// these reads its argument before anything else - add reads value.getBigInt()
// (java/math/BigInteger.java:418), and reads value.prepareJavaRepresentation()
// (:688), mod reads m.signum() (:1013) - so a null is a NullPointerException
// and not a crash. Before this was fixed, thirteen of them were a crash.
//
// min and max are here as well, though they were already right: they ask
// compareTo, which is where their NullPointerException comes from.
//-------------------------------------------------------------------------

static AutoPtr<IBigInteger> ABigInteger()
{
    AutoPtr<IInterface> o;
    CBigInteger::New(String("12"), IID_IBigInteger, (IInterface**)&o);
    return IBigInteger::Probe(o);
}

TEST(BigIntegerNullArgument, Add)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->Add(nullptr, r));
}

TEST(BigIntegerNullArgument, Subtract)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->Subtract(nullptr, r));
}

TEST(BigIntegerNullArgument, Multiply)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->Multiply(nullptr, r));
}

TEST(BigIntegerNullArgument, Divide)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->Divide(nullptr, r));
}

TEST(BigIntegerNullArgument, Remainder)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->Remainder(nullptr, r));
}

TEST(BigIntegerNullArgument, DivideAndRemainder)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    Array<IBigInteger*>* a = nullptr;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->DivideAndRemainder(nullptr, &a));
}

TEST(BigIntegerNullArgument, Mod)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->Mod(nullptr, r));
}

TEST(BigIntegerNullArgument, ModInverse)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->ModInverse(nullptr, r));
}

TEST(BigIntegerNullArgument, ModPow)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->ModPow(nullptr, nullptr, r));
}

TEST(BigIntegerNullArgument, Gcd)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->Gcd(nullptr, r));
}

TEST(BigIntegerNullArgument, Min)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->Min(nullptr, r));
}

TEST(BigIntegerNullArgument, Max)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->Max(nullptr, r));
}

TEST(BigIntegerNullArgument, And)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->And(nullptr, r));
}

TEST(BigIntegerNullArgument, Or)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->Or(nullptr, r));
}

TEST(BigIntegerNullArgument, Xor)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->Xor(nullptr, r));
}

TEST(BigIntegerNullArgument, AndNot)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, bi->AndNot(nullptr, r));
}

// What the cases above are not saying: that a BigInteger which is there is
// still added to. The one below is the reason to believe the thirteen checks
// went in front of the work and not instead of it.
TEST(BigIntegerNullArgument, AddTakesABigIntegerThatIsThere)
{
    AutoPtr<IBigInteger> bi = ABigInteger();
    AutoPtr<IInterface> o;
    CBigInteger::New(String("30"), IID_IBigInteger, (IInterface**)&o);
    AutoPtr<IBigInteger> r;
    EXPECT_EQ(NOERROR, bi->Add(IBigInteger::Probe(o), r));
    ASSERT_TRUE(r != nullptr);
    String s;
    EXPECT_EQ(NOERROR, r->ToString(10, s));
    EXPECT_STREQ("42", s.string());
}

//-------------------------------------------------------------------------
// An empty container asked for the one thing it does not have.
//
// java.util.LinkedList.getFirst throws a NoSuchElementException when there is
// no first, and its element and pop come to the same place; but peek answers
// null instead, and that is the pair worth keeping in view - it is what shows
// these are asking about containers that answer rather than containers that
// fall over. An empty Stack answers EmptyStackException for both peek and pop.
//-------------------------------------------------------------------------

TEST(EmptyContainerTest, TreeMapFirstKey)
{
    AutoPtr<IInterface> o = NewOf(&CTreeMap::New, IID_ITreeMap);
    AutoPtr<IInterface> k;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, ISortedMap::Probe(o)->FirstKey(k));
}

TEST(EmptyContainerTest, TreeMapLastKey)
{
    AutoPtr<IInterface> o = NewOf(&CTreeMap::New, IID_ITreeMap);
    AutoPtr<IInterface> k;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, ISortedMap::Probe(o)->LastKey(k));
}

TEST(EmptyContainerTest, LinkedListGetFirst)
{
    AutoPtr<IInterface> o = NewOf(&CLinkedList::New, IID_ILinkedList);
    AutoPtr<IInterface> e;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, ILinkedList::Probe(o)->GetFirst(e));
}

TEST(EmptyContainerTest, LinkedListGetLast)
{
    AutoPtr<IInterface> o = NewOf(&CLinkedList::New, IID_ILinkedList);
    AutoPtr<IInterface> e;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, ILinkedList::Probe(o)->GetLast(e));
}

TEST(EmptyContainerTest, LinkedListRemoveFirst)
{
    AutoPtr<IInterface> o = NewOf(&CLinkedList::New, IID_ILinkedList);
    AutoPtr<IInterface> e;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION,
              ILinkedList::Probe(o)->RemoveFirst((IInterface**)&e));
}

TEST(EmptyContainerTest, LinkedListRemoveLast)
{
    AutoPtr<IInterface> o = NewOf(&CLinkedList::New, IID_ILinkedList);
    AutoPtr<IInterface> e;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION,
              ILinkedList::Probe(o)->RemoveLast((IInterface**)&e));
}

TEST(EmptyContainerTest, LinkedListElement)
{
    AutoPtr<IInterface> o = NewOf(&CLinkedList::New, IID_ILinkedList);
    AutoPtr<IInterface> e;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, ILinkedList::Probe(o)->Element(e));
}

TEST(EmptyContainerTest, LinkedListPeek)
{
    // Not like the rest of them: peek answers nothing rather than refusing.
    AutoPtr<IInterface> o = NewOf(&CLinkedList::New, IID_ILinkedList);
    AutoPtr<IInterface> e = AnElement();
    EXPECT_EQ(NOERROR, ILinkedList::Probe(o)->Peek(e));
    EXPECT_TRUE(e == nullptr);
}

TEST(EmptyContainerTest, LinkedListPop)
{
    AutoPtr<IInterface> o = NewOf(&CLinkedList::New, IID_ILinkedList);
    AutoPtr<IInterface> e;
    EXPECT_EQ(E_NO_SUCH_ELEMENT_EXCEPTION, ILinkedList::Probe(o)->Pop(e));
}

TEST(EmptyContainerTest, StackPeek)
{
    AutoPtr<IInterface> o = NewOf(&CStack::New, IID_IStack);
    AutoPtr<IInterface> e;
    EXPECT_EQ(E_EMPTY_STACK_EXCEPTION, IStack::Probe(o)->Peek(e));
}

TEST(EmptyContainerTest, StackPop)
{
    AutoPtr<IInterface> o = NewOf(&CStack::New, IID_IStack);
    AutoPtr<IInterface> e;
    EXPECT_EQ(E_EMPTY_STACK_EXCEPTION, IStack::Probe(o)->Pop(e));
}

//-------------------------------------------------------------------------
// A TreeMap asked to place a key that is not there. Each of these compares
// the key it was given against the keys it holds, and a null key is refused
// before any comparing is done: java.util.TreeMap says so of lowerEntry and
// the rest of them, and the ones that say it only in passing reach it the
// same way, through compare.
//
// headMap and tailMap were not doing this. They build a NavigableSubMap with
// one end left open, so the type check Java makes is compare(hi, hi) for one
// and compare(lo, lo) for the other - still a comparison, still a refusal of
// a null - and como was letting a null through into the sub map instead.
//-------------------------------------------------------------------------

static AutoPtr<INavigableMap> ANavigableMap()
{
    return INavigableMap::Probe(NewOf(&CTreeMap::New, IID_ITreeMap));
}

static AutoPtr<IInterface> AKey(
    Integer v)
{
    return como::core::CoreUtils::Box(v);
}

/**
 * A TreeMap holding one key. The four entries a NavigableMap is asked for
 * here are found by comparing the given key against the keys it holds, so on
 * a map that holds nothing there is nothing to compare against and java
 * answers that there is none rather than refusing the key: the java one
 * reaches its compare() from inside the same walk, and so never reaches it at
 * all when the map is empty. What is refused is the comparison, not the
 * question. These cases are about the refusal, so they ask a map that does
 * have to compare.
 */
static AutoPtr<INavigableMap> ANavigableMapHoldingOne()
{
    AutoPtr<INavigableMap> m = ANavigableMap();
    IMap::Probe(m)->Put(AKey(1), AKey(1));
    return m;
}

TEST(TreeMapNullKey, LowerEntry)
{
    AutoPtr<IMapEntry> e;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMapHoldingOne()->LowerEntry(nullptr, e));
}

TEST(TreeMapNullKey, LowerKey)
{
    AutoPtr<IInterface> k;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMapHoldingOne()->LowerKey(nullptr, k));
}

TEST(TreeMapNullKey, FloorEntry)
{
    AutoPtr<IMapEntry> e;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMapHoldingOne()->FloorEntry(nullptr, e));
}

TEST(TreeMapNullKey, FloorKey)
{
    AutoPtr<IInterface> k;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMapHoldingOne()->FloorKey(nullptr, k));
}

TEST(TreeMapNullKey, CeilingEntry)
{
    AutoPtr<IMapEntry> e;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMapHoldingOne()->CeilingEntry(nullptr, e));
}

TEST(TreeMapNullKey, CeilingKey)
{
    AutoPtr<IInterface> k;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMapHoldingOne()->CeilingKey(nullptr, k));
}

TEST(TreeMapNullKey, HigherEntry)
{
    AutoPtr<IMapEntry> e;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMapHoldingOne()->HigherEntry(nullptr, e));
}

TEST(TreeMapNullKey, HigherKey)
{
    AutoPtr<IInterface> k;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMapHoldingOne()->HigherKey(nullptr, k));
}

TEST(TreeMapNullKey, HeadMap)
{
    AutoPtr<ISortedMap> m;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMap()->HeadMap(nullptr, m));
}

TEST(TreeMapNullKey, HeadMapInclusive)
{
    AutoPtr<INavigableMap> m;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMap()->HeadMap(nullptr, true, m));
}

TEST(TreeMapNullKey, TailMap)
{
    AutoPtr<ISortedMap> m;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMap()->TailMap(nullptr, m));
}

TEST(TreeMapNullKey, TailMapInclusive)
{
    AutoPtr<INavigableMap> m;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMap()->TailMap(nullptr, true, m));
}

TEST(TreeMapNullKey, SubMap)
{
    AutoPtr<ISortedMap> m;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMap()->SubMap(nullptr, nullptr, m));
}

TEST(TreeMapNullKey, SubMapInclusive)
{
    AutoPtr<INavigableMap> m;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              ANavigableMap()->SubMap(nullptr, true, nullptr, false, m));
}

//-------------------------------------------------------------------------
// What the cases above are not saying: that a key which is there still gets
// a head map and a tail map made of it. The check went in front of the work,
// and these are what say so.
//-------------------------------------------------------------------------

TEST(TreeMapNullKey, HeadMapTakesAKeyThatIsThere)
{
    AutoPtr<INavigableMap> nav = ANavigableMap();
    AutoPtr<IMap> map = IMap::Probe(nav);
    for (Integer i = 1; i <= 5; ++i) {
        ASSERT_EQ(NOERROR, map->Put(AKey(i), AKey(i)));
    }

    AutoPtr<INavigableMap> head;
    EXPECT_EQ(NOERROR, nav->HeadMap(AKey(3), true, head));
    ASSERT_TRUE(head != nullptr);

    Integer size;
    ASSERT_EQ(NOERROR, IMap::Probe(head)->GetSize(size));
    EXPECT_EQ(3, size) << "a head map of {1..5} up to and including 3";
}

TEST(TreeMapNullKey, TailMapTakesAKeyThatIsThere)
{
    AutoPtr<INavigableMap> nav = ANavigableMap();
    AutoPtr<IMap> map = IMap::Probe(nav);
    for (Integer i = 1; i <= 5; ++i) {
        ASSERT_EQ(NOERROR, map->Put(AKey(i), AKey(i)));
    }

    AutoPtr<INavigableMap> tail;
    EXPECT_EQ(NOERROR, nav->TailMap(AKey(3), true, tail));
    ASSERT_TRUE(tail != nullptr);

    Integer size;
    ASSERT_EQ(NOERROR, IMap::Probe(tail)->GetSize(size));
    EXPECT_EQ(3, size) << "a tail map of {1..5} from 3 onwards";
}

//-------------------------------------------------------------------------
// Public entries handed a null where java reads an operand first thing: the
// JVM answers a NullPointerException (probes NP.java, test/libcore/probes),
// and equals(null) is false. Before these were written, BigDecimal::Add
// answered a crash, File(URI) dereferenced the null, TreeSet(SortedSet)
// dereferenced the null, and the comparator Equals family dereferenced it.
//-------------------------------------------------------------------------

TEST(PublicEntryNullArgument, BigDecimalAddNull)
{
    AutoPtr<IBigDecimal> a;
    EXPECT_EQ(NOERROR, CBigDecimal::New(String("1.5"), IID_IBigDecimal,
            (IInterface**)&a));
    AutoPtr<IBigDecimal> result;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, a->Add(nullptr, result));
    EXPECT_TRUE(result == nullptr);
}

TEST(PublicEntryNullArgument, BigDecimalAddNullWithContext)
{
    AutoPtr<IBigDecimal> a;
    EXPECT_EQ(NOERROR, CBigDecimal::New(String("1.5"), IID_IBigDecimal,
            (IInterface**)&a));
    AutoPtr<IBigDecimal> result;
    // java reads augend and mc before either is used: both are refused.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            a->Add(nullptr, nullptr, result));
    EXPECT_TRUE(result == nullptr);
}

TEST(PublicEntryNullArgument, BigDecimalAddContextOfNothing)
{
    AutoPtr<IBigDecimal> a;
    EXPECT_EQ(NOERROR, CBigDecimal::New(String("1.5"), IID_IBigDecimal,
            (IInterface**)&a));
    AutoPtr<IBigDecimal> b;
    EXPECT_EQ(NOERROR, CBigDecimal::New(String("2.5"), IID_IBigDecimal,
            (IInterface**)&b));
    AutoPtr<IBigDecimal> result;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            a->Add(b, nullptr, result));
    EXPECT_TRUE(result == nullptr);
}

TEST(PublicEntryNullArgument, BigDecimalAddStillAdds)
{
    // The guard asks before it refuses: the real sum still comes out.
    AutoPtr<IBigDecimal> a;
    EXPECT_EQ(NOERROR, CBigDecimal::New(String("1.5"), IID_IBigDecimal,
            (IInterface**)&a));
    AutoPtr<IBigDecimal> b;
    EXPECT_EQ(NOERROR, CBigDecimal::New(String("2.5"), IID_IBigDecimal,
            (IInterface**)&b));
    AutoPtr<IBigDecimal> result;
    EXPECT_EQ(NOERROR, a->Add(b, result));
    ASSERT_TRUE(result != nullptr);
    String s;
    EXPECT_EQ(NOERROR, result->ToPlainString(s));
    EXPECT_TRUE(s.Equals("4.0")) << "the sum stands as: " << s.string();
}

TEST(PublicEntryNullArgument, AFileOfANullUriIsRefused)
{
    AutoPtr<IInterface> o;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CFile::New((IURI*)nullptr, IID_IFile, (IInterface**)&o));
    EXPECT_TRUE(o == nullptr);
}

TEST(PublicEntryNullArgument, ATreeSetOfANullSortedSetIsRefused)
{
    AutoPtr<IInterface> o;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CTreeSet::New((ISortedSet*)nullptr, IID_ITreeSet,
                    (IInterface**)&o));
    EXPECT_TRUE(o == nullptr);
}

// The zone that comes from the tzdata is a ZoneInfo, not a SimpleTimeZone:
// the same question asked of the other one of the pair.
TEST(PublicEntryNullArgument, AZoneInfoNeedsADateToo)
{
    AutoPtr<ITimeZone> zone;
    ASSERT_EQ(NOERROR, TimeZone::GetTimeZone(String("Asia/Shanghai"), &zone));
    {
        CoclassID cid;
        IObject::Probe(zone.Get())->GetCoclassID(cid);
        fprintf(stderr, "ZONE-CID: ");
        for (int i = 0; i < 16; i++) fprintf(stderr, "%02x", ((unsigned char*)&cid)[i]);
        fprintf(stderr, "\n");
    }
    ASSERT_TRUE(zone != nullptr);
    Boolean b = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            zone->InDaylightTime(nullptr, b));
}

TEST(PublicEntryNullArgument, AReverseComparatorEqualsNothing)
{
    AutoPtr<IComparator> reversed = Collections::ReverseOrder();
    ASSERT_TRUE(reversed != nullptr);
    AutoPtr<IComparator> twice = Collections::ReverseOrder(reversed);
    ASSERT_TRUE(twice != nullptr);
    Boolean same = true;
    // Equals is asked on the IObject face, where the virtual lives.
    EXPECT_EQ(NOERROR, IObject::Probe(twice)->Equals(nullptr, same));
    EXPECT_FALSE(same);
}

TEST(PublicEntryNullArgument, ALocaleKeyEqualsNothing)
{
    // Locale::Equals walks its BaseLocale with the same question.
    AutoPtr<ILocale> locale;
    ASSERT_EQ(NOERROR, LocaleFactory::GetENGLISH(&locale));
    ASSERT_TRUE(locale != nullptr);
    Boolean same = true;
    // Equals is asked on the IObject face, where the virtual lives.
    EXPECT_EQ(NOERROR, IObject::Probe(locale)->Equals(nullptr, same));
    EXPECT_FALSE(same);
}

// ChoiceFormat::Parse was the one of the four formats that dereferenced a
// null ParsePosition instead of refusing it; the other three already did.
TEST(PublicEntryNullArgument, ChoiceFormatParseNeedsAPosition)
{
    AutoPtr<IChoiceFormat> format;
    ASSERT_EQ(NOERROR, CChoiceFormat::New(String("-1#minus|0#zero|1#one"),
            IID_IChoiceFormat, (IInterface**)&format));
    ASSERT_TRUE(format != nullptr);
    AutoPtr<INumberFormat> byNumber = INumberFormat::Probe(format);
    ASSERT_TRUE(byNumber != nullptr);
    AutoPtr<INumber> number;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            byNumber->Parse(String("zero"), nullptr, number));
    EXPECT_TRUE(number == nullptr);
}
