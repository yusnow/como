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

#include <como/core/CoreUtils.h>
#include <como/core/Thread.h>
#include "como.core.ICharSequence.h"
#include "como.core.IInteger.h"
#include "como.util.CArrayList.h"
#include "como.util.IArrayList.h"
#include "como.util.concurrent.CConcurrentHashMap.h"
#include "como.util.concurrent.IConcurrentHashMap.h"
#include "como.util.ICollection.h"
#include "como.util.IEnumeration.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include <comosp.h>
#include <comoobj.h>
#include <comotypes.h>
#include <string>
#include <test/gtest.h>

using namespace como;
using como::IObject;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::IID_ICharSequence;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::util::CArrayList;
using como::util::IArrayList;
using como::util::ICollection;
using como::util::IEnumeration;
using como::util::IID_IArrayList;
using como::util::IIterator;
using como::util::IMap;
using como::util::IMapEntry;
using como::util::ISet;
using como::util::concurrent::CConcurrentHashMap;
using como::util::concurrent::IConcurrentHashMap;
using como::core::Thread;
using como::util::concurrent::IID_IConcurrentHashMap;

TEST(CConcurrentHashMapTest, PutTest)
{
    AutoPtr<IConcurrentHashMap> map;
    ECode ec = CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    EXPECT_EQ(ec, NOERROR);
    AutoPtr<IInterface> ov;
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")), &ov);
    EXPECT_TRUE(ov == nullptr);
    Integer size;
    map->GetSize(size);
    EXPECT_EQ(size, 1);
    AutoPtr<IInterface> v;
    map->Get(CoreUtils::Box(String("Hello")), v);
    EXPECT_STREQ(CoreUtils::Unbox(ICharSequence::Probe(v)).string(), "World");
}

TEST(CConcurrentHashMapTest, PutOverwriteTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    AutoPtr<IInterface> ov;
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")), &ov);
    EXPECT_TRUE(ov == nullptr);

    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("Como")), &ov);
    ASSERT_TRUE(ov != nullptr);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(ov)).string());

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(1, size);

    AutoPtr<IInterface> v;
    map->Get(CoreUtils::Box(String("Hello")), v);
    EXPECT_STREQ("Como", CoreUtils::Unbox(ICharSequence::Probe(v)).string());
}

TEST(CConcurrentHashMapTest, NullKeyAndValueTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    // Neither a null key nor a null value is allowed
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              map->Put(nullptr, CoreUtils::Box(String("World"))));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              map->Put(CoreUtils::Box(String("Hello")), nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              map->PutIfAbsent(nullptr, CoreUtils::Box(String("World"))));

    Boolean result = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, map->ContainsKey(nullptr, result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, map->ContainsValue(nullptr, result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, map->Contains(nullptr, result));

    AutoPtr<IInterface> ov;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, map->Remove(nullptr, &ov));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              map->Replace(nullptr, CoreUtils::Box(String("Como")), &ov));

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(0, size);
}

TEST(CConcurrentHashMapTest, IsEmptyTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    Boolean empty = false;
    map->IsEmpty(empty);
    EXPECT_TRUE(empty);

    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    map->IsEmpty(empty);
    EXPECT_FALSE(empty);
}

TEST(CConcurrentHashMapTest, ContainsKeyTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    Boolean result = false;
    map->ContainsKey(CoreUtils::Box(String("Hello")), result);
    EXPECT_TRUE(result);

    map->ContainsKey(CoreUtils::Box(String("Como")), result);
    EXPECT_FALSE(result);
}

TEST(CConcurrentHashMapTest, ContainsValueTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    map->Put(CoreUtils::Box(String("Hi")), CoreUtils::Box(String("World")));

    Boolean result = false;
    map->ContainsValue(CoreUtils::Box(String("World")), result);
    EXPECT_TRUE(result);

    map->ContainsValue(CoreUtils::Box(String("Como")), result);
    EXPECT_FALSE(result);

    // Contains is the legacy spelling of ContainsValue
    map->Contains(CoreUtils::Box(String("World")), result);
    EXPECT_TRUE(result);
    map->Contains(CoreUtils::Box(String("Como")), result);
    EXPECT_FALSE(result);
}

TEST(CConcurrentHashMapTest, RemoveTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    map->Put(CoreUtils::Box(String("Hi")), CoreUtils::Box(String("Como")));

    AutoPtr<IInterface> ov;
    map->Remove(CoreUtils::Box(String("Hello")), &ov);
    ASSERT_TRUE(ov != nullptr);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(ov)).string());

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(1, size);

    Boolean result = true;
    map->ContainsKey(CoreUtils::Box(String("Hello")), result);
    EXPECT_FALSE(result);

    // Removing a key that is not there yields nothing at all
    map->Remove(CoreUtils::Box(String("Hello")), &ov);
    EXPECT_TRUE(ov == nullptr);
    map->GetSize(size);
    EXPECT_EQ(1, size);
}

TEST(CConcurrentHashMapTest, RemoveKeyValueTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    Boolean removed = true;
    map->Remove(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("Como")), &removed);
    EXPECT_FALSE(removed);

    map->Remove(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")), &removed);
    EXPECT_TRUE(removed);
    Integer size;
    map->GetSize(size);
    EXPECT_EQ(0, size);
}

TEST(CConcurrentHashMapTest, ReplaceTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    AutoPtr<IInterface> ov;
    map->Replace(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("Como")), &ov);
    ASSERT_TRUE(ov != nullptr);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(ov)).string());

    AutoPtr<IInterface> v;
    map->Get(CoreUtils::Box(String("Hello")), v);
    EXPECT_STREQ("Como", CoreUtils::Unbox(ICharSequence::Probe(v)).string());

    // Replacing a missing key does nothing
    map->Replace(CoreUtils::Box(String("Hi")), CoreUtils::Box(String("Como")), &ov);
    EXPECT_TRUE(ov == nullptr);
}

TEST(CConcurrentHashMapTest, ReplaceOldNewValueTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    Boolean replaced = false;
    map->Replace(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("Como")),
                 CoreUtils::Box(String("Hi")), &replaced);
    EXPECT_FALSE(replaced);

    map->Replace(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")),
                 CoreUtils::Box(String("Hi")), &replaced);
    EXPECT_TRUE(replaced);

    AutoPtr<IInterface> v;
    map->Get(CoreUtils::Box(String("Hello")), v);
    EXPECT_STREQ("Hi", CoreUtils::Unbox(ICharSequence::Probe(v)).string());
}

TEST(CConcurrentHashMapTest, PutIfAbsentTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    AutoPtr<IInterface> ov;
    map->PutIfAbsent(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")), &ov);
    EXPECT_TRUE(ov == nullptr);

    map->PutIfAbsent(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("Como")), &ov);
    ASSERT_TRUE(ov != nullptr);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(ov)).string());

    AutoPtr<IInterface> v;
    map->Get(CoreUtils::Box(String("Hello")), v);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(v)).string());
}

TEST(CConcurrentHashMapTest, ClearTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    map->Put(CoreUtils::Box(String("Hi")), CoreUtils::Box(String("Como")));

    EXPECT_EQ(NOERROR, map->Clear());
    Integer size;
    map->GetSize(size);
    EXPECT_EQ(0, size);
    Boolean empty = false;
    map->IsEmpty(empty);
    EXPECT_TRUE(empty);

    AutoPtr<IInterface> v;
    map->Get(CoreUtils::Box(String("Hello")), v);
    EXPECT_TRUE(v == nullptr);
}

TEST(CConcurrentHashMapTest, GetKeySetTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    map->Put(CoreUtils::Box(String("Hi")), CoreUtils::Box(String("Como")));

    AutoPtr<ISet> keys;
    EXPECT_EQ(NOERROR, map->GetKeySet(keys));
    ASSERT_TRUE(keys != nullptr);

    Integer size;
    keys->GetSize(size);
    EXPECT_EQ(2, size);

    Boolean result = false;
    keys->Contains(CoreUtils::Box(String("Hello")), result);
    EXPECT_TRUE(result);
    keys->Contains(CoreUtils::Box(String("Como")), result);
    EXPECT_FALSE(result);

    AutoPtr<IIterator> it;
    keys->GetIterator(it);
    Integer count = 0;
    Boolean hasNext = false;
    for (it->HasNext(hasNext); hasNext; it->HasNext(hasNext)) {
        AutoPtr<IInterface> obj;
        it->Next(obj);
        count++;
    }
    EXPECT_EQ(2, count);
}

TEST(CConcurrentHashMapTest, GetValuesTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    map->Put(CoreUtils::Box(String("Hi")), CoreUtils::Box(String("Como")));

    AutoPtr<ICollection> values;
    EXPECT_EQ(NOERROR, map->GetValues(values));
    ASSERT_TRUE(values != nullptr);

    Integer size;
    values->GetSize(size);
    EXPECT_EQ(2, size);

    Boolean result = false;
    values->Contains(CoreUtils::Box(String("World")), result);
    EXPECT_TRUE(result);
    values->Contains(CoreUtils::Box(String("Hello")), result);
    EXPECT_FALSE(result);
}

TEST(CConcurrentHashMapTest, GetEntrySetTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    AutoPtr<ISet> entries;
    EXPECT_EQ(NOERROR, map->GetEntrySet(entries));
    ASSERT_TRUE(entries != nullptr);

    Integer size;
    entries->GetSize(size);
    EXPECT_EQ(1, size);

    AutoPtr<IIterator> it;
    entries->GetIterator(it);
    Boolean hasNext = false;
    it->HasNext(hasNext);
    ASSERT_TRUE(hasNext);

    AutoPtr<IInterface> obj;
    it->Next(obj);
    AutoPtr<IMapEntry> e = IMapEntry::Probe(obj);
    ASSERT_TRUE(e != nullptr);

    AutoPtr<IInterface> k, v;
    e->GetKey(k);
    e->GetValue(v);
    EXPECT_STREQ("Hello", CoreUtils::Unbox(ICharSequence::Probe(k)).string());
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(v)).string());
}

TEST(CConcurrentHashMapTest, GetMappingCountTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    Long count = -1;
    map->GetMappingCount(count);
    EXPECT_EQ(0LL, count);

    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    map->Put(CoreUtils::Box(String("Hi")), CoreUtils::Box(String("Como")));
    map->GetMappingCount(count);
    EXPECT_EQ(2LL, count);
}

TEST(CConcurrentHashMapTest, KeysAndElementsTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    map->Put(CoreUtils::Box(String("Hi")), CoreUtils::Box(String("Como")));

    AutoPtr<IEnumeration> keys;
    EXPECT_EQ(NOERROR, map->Keys(keys));
    ASSERT_TRUE(keys != nullptr);

    Integer n = 0;
    Boolean hasMore = false;
    for (keys->HasMoreElements(hasMore); hasMore; keys->HasMoreElements(hasMore)) {
        AutoPtr<IInterface> obj;
        keys->NextElement(obj);
        ASSERT_TRUE(obj != nullptr);
        n++;
    }
    EXPECT_EQ(2, n);

    AutoPtr<IEnumeration> elements;
    EXPECT_EQ(NOERROR, map->Elements(elements));
    ASSERT_TRUE(elements != nullptr);

    n = 0;
    for (elements->HasMoreElements(hasMore); hasMore; elements->HasMoreElements(hasMore)) {
        AutoPtr<IInterface> obj;
        elements->NextElement(obj);
        ASSERT_TRUE(obj != nullptr);
        n++;
    }
    EXPECT_EQ(2, n);
}

TEST(CConcurrentHashMapTest, PutAllTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    AutoPtr<IConcurrentHashMap> other;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&other);
    other->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    other->Put(CoreUtils::Box(String("Hi")), CoreUtils::Box(String("Como")));

    EXPECT_EQ(NOERROR, map->PutAll(IMap::Probe(other)));
    Integer size;
    map->GetSize(size);
    EXPECT_EQ(2, size);

    AutoPtr<IInterface> v;
    map->Get(CoreUtils::Box(String("Hello")), v);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(v)).string());
    map->Get(CoreUtils::Box(String("Hi")), v);
    EXPECT_STREQ("Como", CoreUtils::Unbox(ICharSequence::Probe(v)).string());

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, map->PutAll(nullptr));
}

TEST(CConcurrentHashMapTest, EqualsTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    AutoPtr<IConcurrentHashMap> same;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&same);
    same->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    AutoPtr<IConcurrentHashMap> other;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&other);
    other->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("Como")));

    Boolean result = false;
    map->Equals(same, result);
    EXPECT_TRUE(result);

    map->Equals(other, result);
    EXPECT_FALSE(result);

    map->Equals(map, result);
    EXPECT_TRUE(result);
}

TEST(CConcurrentHashMapTest, GetHashCodeTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    Long empty = -1;
    map->GetHashCode(empty);
    EXPECT_EQ(0LL, empty);

    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    Long h1 = 0, h2 = 0;
    map->GetHashCode(h1);
    map->GetHashCode(h2);
    EXPECT_EQ(h1, h2);
    EXPECT_TRUE(h1 != 0);
}

TEST(CConcurrentHashMapTest, BulkPutAndResizeTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    // Far more entries than the initial table holds: exercises resizing, and
    // long enough chains to trigger the tree bin path as well.
    const Integer N = 2000;
    for (Integer i = 0; i < N; i++) {
        std::string ks = "key" + std::to_string(i);
        std::string vs = "value" + std::to_string(i);
        map->Put(CoreUtils::Box(String(ks.c_str())),
                 CoreUtils::Box(String(vs.c_str())));
    }

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(N, size);

    Long count = 0;
    map->GetMappingCount(count);
    EXPECT_EQ((Long)N, count);

    for (Integer i = 0; i < N; i++) {
        std::string ks = "key" + std::to_string(i);
        std::string vs = "value" + std::to_string(i);
        AutoPtr<IInterface> v;
        map->Get(CoreUtils::Box(String(ks.c_str())), v);
        ASSERT_TRUE(v != nullptr);
        EXPECT_STREQ(vs.c_str(), CoreUtils::Unbox(ICharSequence::Probe(v)).string());
    }

    for (Integer i = 0; i < N; i++) {
        std::string ks = "key" + std::to_string(i);
        AutoPtr<IInterface> ov;
        map->Remove(CoreUtils::Box(String(ks.c_str())), &ov);
        ASSERT_TRUE(ov != nullptr);
    }
    map->GetSize(size);
    EXPECT_EQ(0, size);
    Boolean empty = false;
    map->IsEmpty(empty);
    EXPECT_TRUE(empty);
}

TEST(CConcurrentHashMapTest, ContainsValueAsContainsTest)
{
    // The value that is looked for is the one that is in the map, and the
    // one that is not in it is not found.
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    Boolean result = false;
    EXPECT_EQ(NOERROR, map->Contains(CoreUtils::Box(String("World")), result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, map->Contains(CoreUtils::Box(String("Como")), result));
    EXPECT_FALSE(result);
}

TEST(CConcurrentHashMapTest, RemoveWithoutTheValueThatWasThereTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    // A key that is in the map is taken out of it, and one that is not in
    // it is not.
    EXPECT_EQ(NOERROR, map->Remove(CoreUtils::Box(String("Como"))));
    EXPECT_EQ(NOERROR, map->Remove(CoreUtils::Box(String("Hello"))));

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(0, size);

    AutoPtr<IInterface> v;
    map->Get(CoreUtils::Box(String("Hello")), v);
    EXPECT_TRUE(v == nullptr);
}

TEST(CConcurrentHashMapTest, ReplaceOfAKeyThatIsNotThereTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    // A key that is not in the map is not one that a value is put in the
    // place of.
    AutoPtr<IInterface> ov;
    EXPECT_EQ(NOERROR, map->Replace(CoreUtils::Box(String("Como")),
            CoreUtils::Box(String("Como")), &ov));
    EXPECT_TRUE(ov == nullptr);

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(1, size);

    AutoPtr<IInterface> v;
    map->Get(CoreUtils::Box(String("Como")), v);
    EXPECT_TRUE(v == nullptr);
}

TEST(CConcurrentHashMapTest, PutIfAbsentKeepsWhatIsThereTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    // Nothing is where the key is put for the first time, and what is
    // there is what is answered the second time.
    AutoPtr<IInterface> ov;
    EXPECT_EQ(NOERROR, map->PutIfAbsent(CoreUtils::Box(String("Hello")),
            CoreUtils::Box(String("World")), &ov));
    EXPECT_TRUE(ov == nullptr);

    EXPECT_EQ(NOERROR, map->PutIfAbsent(CoreUtils::Box(String("Hello")),
            CoreUtils::Box(String("Como")), &ov));
    ASSERT_TRUE(ov != nullptr);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(ov)).string());

    AutoPtr<IInterface> v;
    map->Get(CoreUtils::Box(String("Hello")), v);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(v)).string());

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(1, size);
}

TEST(CConcurrentHashMapTest, RemoveThroughTheKeysTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    map->Put(CoreUtils::Box(String("Hi")), CoreUtils::Box(String("Como")));

    // The keys are a set of their own, and taking a key out of them is
    // taking the setting out of the map.
    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, map->GetKeySet(keys));
    ASSERT_TRUE(keys != nullptr);

    Boolean changed = false;
    EXPECT_EQ(NOERROR, keys->Remove(CoreUtils::Box(String("Hi")), &changed));
    EXPECT_TRUE(changed);

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(1, size);

    Boolean hasKey = true;
    EXPECT_EQ(NOERROR, map->ContainsKey(CoreUtils::Box(String("Hi")), hasKey));
    EXPECT_FALSE(hasKey);

    // What is left of the keys is the key that is left in the map.
    keys->GetSize(size);
    EXPECT_EQ(1, size);
}

TEST(CConcurrentHashMapTest, TheValueOfAnEntryIsTheOneOfTheMapTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    AutoPtr<ISet> entries;
    ASSERT_EQ(NOERROR, map->GetEntrySet(entries));
    ASSERT_TRUE(entries != nullptr);

    AutoPtr<IIterator> it;
    entries->GetIterator(it);
    ASSERT_TRUE(it != nullptr);

    Boolean hasNext = false;
    ASSERT_EQ(NOERROR, it->HasNext(hasNext));
    ASSERT_TRUE(hasNext);

    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, it->Next(obj));

    AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
    ASSERT_TRUE(entry != nullptr);

    // What the entry stands for is the key of the map.
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, entry->GetKey(key));
    EXPECT_STREQ("Hello", CoreUtils::Unbox(ICharSequence::Probe(key)).string());

    // The value of the entry is written over, and the map answers with the
    // one that was written over it.
    AutoPtr<IInterface> old;
    EXPECT_EQ(NOERROR, entry->SetValue(CoreUtils::Box(String("Como")), &old));
    ASSERT_TRUE(old != nullptr);
    EXPECT_STREQ("World", CoreUtils::Unbox(ICharSequence::Probe(old)).string());

    AutoPtr<IInterface> v;
    map->Get(CoreUtils::Box(String("Hello")), v);
    EXPECT_STREQ("Como", CoreUtils::Unbox(ICharSequence::Probe(v)).string());
}

TEST(CConcurrentHashMapTest, ToStringTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    AutoPtr<IObject> object = IObject::Probe(map);
    ASSERT_TRUE(object != nullptr);

    String text;
    EXPECT_EQ(NOERROR, object->ToString(text));
    EXPECT_STREQ("{}", text.string());

    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));
    EXPECT_EQ(NOERROR, object->ToString(text));
    EXPECT_STREQ("{Hello=World}", text.string());
}

TEST(CConcurrentHashMapTest, EqualsOfWhatIsNotAMapTest)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    map->Put(CoreUtils::Box(String("Hello")), CoreUtils::Box(String("World")));

    // Nothing that is not a map is the same as a map, and nothing at all
    // is not one either.
    Boolean result = true;
    EXPECT_EQ(NOERROR, map->Equals(nullptr, result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, map->Equals(CoreUtils::Box(String("Hello")), result));
    EXPECT_FALSE(result);
}

TEST(CConcurrentHashMapTest, PutsFromManyThreadsAtOnceTest)
{
    /**
     * Every thread puts the keys of its own, and none of them is a key of
     * another: what is asked for is that every one of them is in the map
     * when all of them are done.
     */
    class _Thread
        : public Thread
    {
    public:
        _Thread(
            /* [in] */ IConcurrentHashMap* map,
            /* [in] */ Integer index,
            /* [in] */ Integer number)
            : mMap(map)
            , mIndex(index)
            , mNumber(number)
        {}

        ECode Run() override
        {
            for (Integer i = 0;  i < mNumber;  i++) {
                std::string key = "key" + std::to_string(mIndex) + "-" +
                        std::to_string(i);
                mMap->Put(CoreUtils::Box(String(key.c_str())),
                        CoreUtils::Box(String(std::to_string(i).c_str())));
            }
            return NOERROR;
        }

    private:
        IConcurrentHashMap* mMap;
        Integer mIndex;
        Integer mNumber;
    };

    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    const Integer threads = 4;
    const Integer number = 250;

    AutoPtr<Thread> workers[4];
    for (Integer i = 0;  i < threads;  i++) {
        AutoPtr<_Thread> worker = new _Thread(map, i, number);
        worker->Constructor();
        EXPECT_EQ(NOERROR, worker->Start());
        workers[i] = worker;
    }

    for (Integer i = 0;  i < threads;  i++) {
        EXPECT_EQ(NOERROR, workers[i]->Join());
    }

    Integer size;
    map->GetSize(size);
    EXPECT_EQ(threads * number, size);

    Long count = 0;
    map->GetMappingCount(count);
    EXPECT_EQ((Long)(threads * number), count);

    for (Integer i = 0;  i < threads;  i++) {
        for (Integer j = 0;  j < number;  j++) {
            std::string key = "key" + std::to_string(i) + "-" +
                    std::to_string(j);
            AutoPtr<IInterface> v;
            map->Get(CoreUtils::Box(String(key.c_str())), v);
            ASSERT_TRUE(v != nullptr) << key;
            EXPECT_STREQ(std::to_string(j).c_str(),
                    CoreUtils::Unbox(ICharSequence::Probe(v)).string());
        }
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       ConcurrentHashMapTest.java
//
// testHashCode, testGet, testKeySetToArray, testValuesToArray,
// testEntrySetToArray, testConstructor1, testConstructor2, testConstructor3,
// testConstructor4, testConstructor5, testGet_NullPointerException,
// testContainsKey_NullPointerException, testContainsValue_NullPointerException,
// testContains_NullPointerException, testPutIfAbsent1_NullPointerException,
// testPutIfAbsent2_NullPointerException, testReplace_NullPointerException,
// testReplaceValue_NullPointerException,
// testReplace2_NullPointerException,
// testReplaceValue2_NullPointerException,
// testReplaceValue3_NullPointerException,
// testRemove1_NullPointerException, testRemove2_NullPointerException,
// testRemove3, testSetValueWriteThrough.
//
// jsr166's map5() is keys 1..5 against values "A".."E", and is kept here.
// Every expectation was read off a JDK on this machine.
//
// Not carried over: testSerialization (there is no serialization here), and
// testComparableFamily / testGenericComparable / testGenericComparable2 /
// testMixedComparable, which all rest on Java's Comparable being used to
// break ties between colliding keys inside an over-full bin; this table has
// no such tie-breaking to test.
//--------------------------------------------------------------------------

/** A gathering that holds the things of the given array. */
static AutoPtr<ICollection> ArrayHolding(
    /* [in] */ const Array<IInterface*>& ar)
{
    AutoPtr<IArrayList> list;
    CArrayList::New(IID_IArrayList, (IInterface**)&list);
    for (Integer i = 0; i < ar.GetLength(); i++) {
        list->Add(ar[i]);
    }
    return ICollection::Probe(list);
}

static AutoPtr<IConcurrentHashMap> Map5()
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
    const char* values[] = { "A", "B", "C", "D", "E" };
    for (Integer i = 0; i < 5; i++) {
        map->Put(CoreUtils::Box(i + 1), CoreUtils::Box(String(values[i])));
    }
    return map;
}

/** What the given handle says, as text; empty when it is nothing. */
static String AsText(
    /* [in] */ IInterface* obj)
{
    AutoPtr<ICharSequence> said = ICharSequence::Probe(obj);
    return nullptr == said ? String("") : CoreUtils::Unbox(said);
}

/**
 * The hash of the table is the sum over its pairs of the hash of the key put
 * against the hash of the value (testHashCode).
 */
TEST(CConcurrentHashMapTest, TheHashIsWhatThePairsAddUpTo)
{
    AutoPtr<IConcurrentHashMap> map = Map5();

    AutoPtr<ISet> entries;
    ASSERT_EQ(NOERROR, map->GetEntrySet(entries));

    Long sum = 0;
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, entries->GetIterator(it));
    Boolean more;
    while (it->HasNext(more), more) {
        AutoPtr<IInterface> obj;
        ASSERT_EQ(NOERROR, it->Next(obj));
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
        ASSERT_NE(nullptr, entry.Get());
        AutoPtr<IInterface> k, v;
        entry->GetKey(k);
        entry->GetValue(v);
        sum += Object::GetHashCode(k) ^ Object::GetHashCode(v);
    }

    Long hash = -1;
    EXPECT_EQ(NOERROR, map->GetHashCode(hash));
    EXPECT_EQ(sum, hash);
}

/**
 * What is asked for at a key is what was put there; a key that is not there
 * answers nothing, and so does a table that is empty (testGet).
 */
TEST(CConcurrentHashMapTest, WhatIsAskedForAtAKeyItHolds)
{
    AutoPtr<IConcurrentHashMap> map = Map5();

    AutoPtr<IInterface> v;
    EXPECT_EQ(NOERROR, map->Get(CoreUtils::Box(1), v));
    EXPECT_STREQ("A", AsText(v).string());

    // Nothing is ever put against a key that is not in the table.
    EXPECT_EQ(NOERROR, map->Get(CoreUtils::Box(String("anything")), v));
    EXPECT_TRUE(nullptr == v);

    AutoPtr<IConcurrentHashMap> empty;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&empty);
    EXPECT_EQ(NOERROR, empty->Get(CoreUtils::Box(String("anything")), v));
    EXPECT_TRUE(nullptr == v);
}

/** The keys asked for as an array: all of them, and nothing else. */
TEST(CConcurrentHashMapTest, TheKeysAskedForAsAnArray)
{
    AutoPtr<IConcurrentHashMap> map = Map5();

    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, map->GetKeySet(keys));

    Array<IInterface*> ar;
    Array<IInterface*>* arHeld = nullptr;
    ASSERT_EQ(NOERROR, keys->ToArray(&arHeld));
    if (nullptr != arHeld) { ar = *arHeld; delete arHeld; }
    ASSERT_EQ(5, ar.GetLength());

    Boolean holds;
    EXPECT_EQ(NOERROR, keys->ContainsAll(ICollection::Probe(
            ArrayHolding(ar)), holds));
    EXPECT_TRUE(holds);

    // Putting something else in the array's place must break the answer.
    ar.Set(0, CoreUtils::Box(String("not a key")));
    EXPECT_EQ(NOERROR, keys->ContainsAll(ICollection::Probe(
            ArrayHolding(ar)), holds));
    EXPECT_FALSE(holds);
}

/** The values asked for as an array: all of them (testValuesToArray). */
TEST(CConcurrentHashMapTest, TheValuesAskedForAsAnArray)
{
    AutoPtr<IConcurrentHashMap> map = Map5();

    AutoPtr<ICollection> values;
    ASSERT_EQ(NOERROR, map->GetValues(values));

    Array<IInterface*> ar;
    Array<IInterface*>* arHeld = nullptr;
    ASSERT_EQ(NOERROR, values->ToArray(&arHeld));
    if (nullptr != arHeld) { ar = *arHeld; delete arHeld; }
    ASSERT_EQ(5, ar.GetLength());

    const char* expected[] = { "A", "B", "C", "D", "E" };
    for (Integer i = 0; i < 5; i++) {
        Boolean holds;
        EXPECT_EQ(NOERROR, values->Contains(CoreUtils::Box(String(expected[i])),
                holds));
        EXPECT_TRUE(holds);
    }
}

/** The pairs asked for as an array: each one is a pair of the table. */
TEST(CConcurrentHashMapTest, ThePairsAskedForAsAnArray)
{
    AutoPtr<IConcurrentHashMap> map = Map5();

    AutoPtr<ISet> entries;
    ASSERT_EQ(NOERROR, map->GetEntrySet(entries));

    Array<IInterface*> ar;
    Array<IInterface*>* arHeld = nullptr;
    ASSERT_EQ(NOERROR, entries->ToArray(&arHeld));
    if (nullptr != arHeld) { ar = *arHeld; delete arHeld; }
    ASSERT_EQ(5, ar.GetLength());

    for (Integer i = 0; i < 5; i++) {
        AutoPtr<IMapEntry> entry = IMapEntry::Probe(ar[i]);
        ASSERT_NE(nullptr, entry.Get());
        AutoPtr<IInterface> k, v;
        entry->GetKey(k);
        entry->GetValue(v);
        Boolean holds;
        EXPECT_EQ(NOERROR, map->ContainsKey(k, holds));
        EXPECT_TRUE(holds);
        EXPECT_EQ(NOERROR, map->ContainsValue(v, holds));
        EXPECT_TRUE(holds);
    }
}

/** A room that is less than nothing is refused (testConstructor1). */
TEST(CConcurrentHashMapTest, ARoomThatIsLessThanNothingIsRefused)
{
    AutoPtr<IConcurrentHashMap> map;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CConcurrentHashMap::New(-1, IID_IConcurrentHashMap,
                    (IInterface**)&map));
}

/**
 * A load factor or a number of concurrent hands that is not a positive number
 * is refused (testConstructor2, testConstructor3).
 */
TEST(CConcurrentHashMapTest, WhatIsAskedOfTheRoomAndTheHandsIsRefusedWhenItIsNotPositive)
{
    AutoPtr<IConcurrentHashMap> map;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CConcurrentHashMap::New(-1, 0.75f, IID_IConcurrentHashMap,
                    (IInterface**)&map));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CConcurrentHashMap::New(16, -1.0f, IID_IConcurrentHashMap,
                    (IInterface**)&map));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
            CConcurrentHashMap::New(16, 0.75f, -1, IID_IConcurrentHashMap,
                    (IInterface**)&map));

    // What is positive is taken in.
    EXPECT_EQ(NOERROR,
            CConcurrentHashMap::New(16, 0.75f, 1, IID_IConcurrentHashMap,
                    (IInterface**)&map));
    ASSERT_NE(nullptr, map.Get());
}

/**
 * Nothing in the place of a table to copy is refused (testConstructor4).
 */
TEST(CConcurrentHashMapTest, NothingInThePlaceOfATableToCopyIsRefused)
{
    AutoPtr<IConcurrentHashMap> map;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CConcurrentHashMap::New((IMap*)nullptr, IID_IConcurrentHashMap,
                    (IInterface**)&map));
}

/**
 * A table made from another holds what that one holds, and then goes its own
 * way (testConstructor5).
 */
TEST(CConcurrentHashMapTest, ATableMadeFromAnotherHoldsWhatThatOneHolds)
{
    AutoPtr<IConcurrentHashMap> map1 = Map5();

    AutoPtr<IConcurrentHashMap> map2;
    EXPECT_EQ(NOERROR, CConcurrentHashMap::New(IMap::Probe(map1),
            IID_IConcurrentHashMap, (IInterface**)&map2));
    ASSERT_NE(nullptr, map2.Get());

    Boolean same;
    EXPECT_EQ(NOERROR, map2->Equals(map1, same));
    EXPECT_TRUE(same);

    EXPECT_EQ(NOERROR, map2->Put(CoreUtils::Box(1),
            CoreUtils::Box(String("F"))));
    EXPECT_EQ(NOERROR, map2->Equals(map1, same));
    EXPECT_FALSE(same);
}

/**
 * A nothing in the place of a key is refused, whatever is asked with it
 * (testGet_NullPointerException, testContainsKey_NullPointerException,
 * testContainsValue_NullPointerException, testContains_NullPointerException,
 * testPut1_NullPointerException, testPutIfAbsent1_NullPointerException,
 * testReplace_NullPointerException, testReplaceValue_NullPointerException,
 * testRemove1_NullPointerException, testRemove2_NullPointerException).
 */
TEST(CConcurrentHashMapTest, ANothingInThePlaceOfAKeyIsRefused)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(5, IID_IConcurrentHashMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());
    EXPECT_EQ(NOERROR, map->Put(CoreUtils::Box(String("sadsdf")),
            CoreUtils::Box(String("asdads"))));

    Boolean result = true;
    AutoPtr<IInterface> v;
    AutoPtr<IInterface> prev;

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, map->Get(nullptr, v));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->ContainsKey(nullptr, result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->ContainsValue(nullptr, result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Contains(nullptr, result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Put(nullptr, CoreUtils::Box(String("whatever"))));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->PutIfAbsent(nullptr, CoreUtils::Box(String("whatever"))));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Replace(nullptr, CoreUtils::Box(String("whatever")), &prev));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Replace(nullptr, CoreUtils::Box(1),
                    CoreUtils::Box(String("whatever"))));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, map->Remove(nullptr, &prev));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Remove(nullptr, (IInterface*)CoreUtils::Box(
                    String("whatever")), &result));

    // None of that changed the table.
    Integer size;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * A nothing in the place of a value is refused too
 * (testPut2_NullPointerException, testPutIfAbsent2_NullPointerException,
 * testReplace2_NullPointerException,
 * testReplaceValue2_NullPointerException,
 * testReplaceValue3_NullPointerException).
 */
TEST(CConcurrentHashMapTest, ANothingInThePlaceOfAValueIsRefused)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(5, IID_IConcurrentHashMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());
    EXPECT_EQ(NOERROR, map->Put(CoreUtils::Box(String("sadsdf")),
            CoreUtils::Box(String("asdads"))));

    Boolean result = true;
    AutoPtr<IInterface> prev;

    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Put(CoreUtils::Box(String("whatever")), nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->PutIfAbsent(CoreUtils::Box(String("whatever")), nullptr));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Replace(CoreUtils::Box(String("whatever")), nullptr, &prev));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Replace(CoreUtils::Box(String("whatever")), nullptr,
                    CoreUtils::Box(String("A")), &result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Replace(CoreUtils::Box(String("whatever")),
                    CoreUtils::Box(1), nullptr, &result));

    Integer size;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * Letting go of a pair without naming the value that is there is answered
 * with 'no', and the pair stays: this table never holds a nothing, so a
 * nothing can never be the value that is there (testRemove3).
 */
TEST(CConcurrentHashMapTest, LettingGoOfAPairWithoutNamingTheValueThatIsThere)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(5, IID_IConcurrentHashMap, (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());
    EXPECT_EQ(NOERROR, map->Put(CoreUtils::Box(String("sadsdf")),
            CoreUtils::Box(String("asdads"))));

    Boolean result = true;
    EXPECT_EQ(NOERROR, map->Remove(CoreUtils::Box(String("sadsdf")),
            (IInterface*)nullptr, &result));
    EXPECT_FALSE(result);

    Integer size;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    // The same is true when the caller does not ask to be told the answer.
    EXPECT_EQ(NOERROR, map->Remove(CoreUtils::Box(String("sadsdf")),
            (IInterface*)nullptr, (Boolean*)nullptr));
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    // Naming a value that is not the one there is answered with 'no' too.
    result = true;
    EXPECT_EQ(NOERROR, map->Remove(CoreUtils::Box(String("sadsdf")),
            (IInterface*)CoreUtils::Box(String("something else")), &result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);

    // Naming the value that is there does let the pair go.
    result = false;
    EXPECT_EQ(NOERROR, map->Remove(CoreUtils::Box(String("sadsdf")),
            (IInterface*)CoreUtils::Box(String("asdads")), &result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * A value put through a pair of the entry set is put in the table itself
 * (testSetValueWriteThrough).
 */
TEST(CConcurrentHashMapTest, AValuePutThroughAPairOfTheEntrySet)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(2, 5.0f, 1, IID_IConcurrentHashMap,
            (IInterface**)&map);
    ASSERT_NE(nullptr, map.Get());

    Boolean empty;
    EXPECT_EQ(NOERROR, map->IsEmpty(empty));
    EXPECT_TRUE(empty);

    for (Integer i = 0; i < 20; i++) {
        EXPECT_EQ(NOERROR, map->Put(CoreUtils::Box(i), CoreUtils::Box(i)));
    }
    EXPECT_EQ(NOERROR, map->IsEmpty(empty));
    EXPECT_FALSE(empty);

    AutoPtr<ISet> entries;
    ASSERT_EQ(NOERROR, map->GetEntrySet(entries));
    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, entries->GetIterator(it));
    Boolean more = false;
    EXPECT_EQ(NOERROR, it->HasNext(more));
    ASSERT_TRUE(more);

    AutoPtr<IInterface> obj;
    ASSERT_EQ(NOERROR, it->Next(obj));
    AutoPtr<IMapEntry> entry = IMapEntry::Probe(obj);
    ASSERT_NE(nullptr, entry.Get());

    AutoPtr<IInterface> k;
    entry->GetKey(k);
    // Unless it happens to be the one that is taken out below, take a
    // possibly colliding key out first, which under some tables would make
    // the pair handed over a copy rather than the one in the table.
    if (!IInterface::Equals(k, (IInterface*)CoreUtils::Box(16))) {
        EXPECT_EQ(NOERROR, map->Remove(CoreUtils::Box(16)));
        EXPECT_EQ(NOERROR, entry->SetValue(CoreUtils::Box(String("XYZ")),
                nullptr));
        Boolean holds;
        EXPECT_EQ(NOERROR, map->ContainsValue(
                CoreUtils::Box(String("XYZ")), holds));
        EXPECT_TRUE(holds);

        // And the pair handed over now says the new value.
        AutoPtr<IInterface> now;
        EXPECT_EQ(NOERROR, entry->GetValue(now));
        EXPECT_STREQ("XYZ", AsText(now).string());
    }
}
//--------------------------------------------------------------------------
// Two more from the same file and its neighbours, both about a view of the
// table answering something other than what was asked of it.
//--------------------------------------------------------------------------

/**
 * The keys asked for as an array of an interface they do not answer are
 * answered as nothings, one for each key, and not as the keys themselves.
 */
TEST(CConcurrentHashMapTest, TheKeysAskedForAsAnArrayOfAnInterfaceTheyDoNotAnswer)
{
    AutoPtr<IConcurrentHashMap> map = Map5();

    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, map->GetKeySet(keys));

    Array<IInterface*> ar;
    Array<IInterface*>* arHeld = nullptr;
    ASSERT_EQ(NOERROR, keys->ToArray(IID_ICharSequence, &arHeld));
    if (nullptr != arHeld) { ar = *arHeld; delete arHeld; }
    ASSERT_EQ(5, ar.GetLength());

    for (Integer i = 0; i < ar.GetLength(); i++) {
        EXPECT_TRUE(nullptr == ar[i]) << i;
    }

    // Asked for as the interface they do answer, they come back as themselves.
    Array<IInterface*> ai;
    Array<IInterface*>* aiHeld = nullptr;
    ASSERT_EQ(NOERROR, keys->ToArray(IID_IInteger, &aiHeld));
    if (nullptr != aiHeld) { ai = *aiHeld; delete aiHeld; }
    ASSERT_EQ(5, ai.GetLength());
    for (Integer i = 0; i < ai.GetLength(); i++) {
        EXPECT_TRUE(nullptr != IInteger::Probe(ai[i]));
    }
}

/**
 * Nothing where a gathering of things is wanted is refused, whichever view of
 * the table is asked.
 */
TEST(CConcurrentHashMapTest, NothingWhereAGatheringIsWantedIsRefusedByEveryView)
{
    AutoPtr<IConcurrentHashMap> map = Map5();

    AutoPtr<ISet> keys;
    ASSERT_EQ(NOERROR, map->GetKeySet(keys));
    AutoPtr<ICollection> values;
    ASSERT_EQ(NOERROR, map->GetValues(values));
    AutoPtr<ISet> entries;
    ASSERT_EQ(NOERROR, map->GetEntrySet(entries));

    Boolean result = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            keys->ContainsAll(nullptr, result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            values->ContainsAll(nullptr, result));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            entries->ContainsAll(nullptr, result));

    // The two neighbours that did refuse it still do.
    Boolean changed = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            keys->RemoveAll(nullptr, &changed));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            keys->RetainAll(nullptr, &changed));

    Integer size;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(5, size);
}
