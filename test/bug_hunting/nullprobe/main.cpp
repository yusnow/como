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

// What a collection answers when it is handed a null pointer.
//
// These were written as a probe first: each case handed a null pointer to a
// public API and printed what came back, with nothing asserted, to find out
// whether any of them fell over. None did - every one of them either answered
// with E_NULL_POINTER_EXCEPTION or took the null in, and which of the two it
// was followed Java in every case. What was printed is now what is asserted.
//
// The cases that answer NOERROR are not here as padding: they are what shows
// that a null element is a lawful element of a HashSet, a LinkedList, a
// Vector, a HashMap and a TreeMap's values, and that the cases asking for a
// NullPointerException are asking for it of something that answers.

#include <comoobj.h>
#include <comosp.h>

#include <gtest/gtest.h>

#include "como/core/CoreUtils.h"
#include "como.util.CArrayList.h"
#include "como.util.CHashMap.h"
#include "como.util.CHashSet.h"
#include "como.util.CHashtable.h"
#include "como.util.CLinkedList.h"
#include "como.util.CProperties.h"
#include "como.util.CTreeMap.h"
#include "como.util.CTreeSet.h"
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
