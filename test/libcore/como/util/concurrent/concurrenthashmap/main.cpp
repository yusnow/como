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
#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include "como.util.CArrayList.h"
#include "como.util.IArrayList.h"
#include "como.util.CHashMap.h"
#include "como.util.IHashMap.h"
#include "como.util.concurrent.CConcurrentHashMap.h"
#include "como.util.concurrent.IConcurrentHashMap.h"
#include <como/util/AbstractList.h>
#include "como.util.ICollection.h"
#include "como.util.IEnumeration.h"
#include "como.util.IIterator.h"
#include "como.util.IMap.h"
#include "como.util.IMapEntry.h"
#include "como.util.ISet.h"
#include <comosp.h>
#include <limits>
#include <cstdlib>
#include <comoobj.h>
#include <comotypes.h>
#include <thread>
#include <atomic>
#include <string>
#include <test/gtest.h>

using namespace como;
using como::IObject;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::IID_ICharSequence;
using como::core::IID_IInteger;
using como::core::CInteger;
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
using como::util::CHashMap;
using como::util::IHashMap;
using como::util::IID_IHashMap;
using como::util::concurrent::IID_IConcurrentHashMap;
using como::core::IID_IIterable;
using como::util::IID_IList;
using como::util::IListIterator;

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

/**
 * The answer of the three argument Replace is optional in the cdl: a caller
 * that only wants the pair put in place asks for no answer at all. Nothing
 * may be written through a place that was not asked for, and the pair still
 * has to be replaced - java's replace always answers, so a caller here that
 * does not want the answer must not lose the work.
 */
TEST(CConcurrentHashMapTest, AReplaceThatIsNotAskedToAnswerIsNotWrittenThrough)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    AutoPtr<IInterface> key = CoreUtils::Box(String("k"));
    AutoPtr<IInterface> oldValue = CoreUtils::Box(String("old"));
    AutoPtr<IInterface> newValue = CoreUtils::Box(String("new"));
    map->Put(key, oldValue);

    // No place is given for the answer.
    ASSERT_EQ(NOERROR, map->Replace(key, oldValue, newValue));

    AutoPtr<IInterface> got;
    ASSERT_EQ(NOERROR, map->Get(key, got));
    ASSERT_TRUE(got != nullptr);
    EXPECT_STREQ("new", CoreUtils::Unbox(ICharSequence::Probe(got)).string());

    // The same when the key is not there, when there is nothing to compare
    // with, and when the pair no longer stands.
    ASSERT_EQ(NOERROR, map->Replace(CoreUtils::Box(String("absent")), oldValue, newValue));
    ASSERT_EQ(NOERROR, map->Replace(key, CoreUtils::Box(String("gone")), newValue));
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

TEST(ConcurrentHashMapTest, ManyKeysPutInAndHalfOfThemDropped)
{
    AutoPtr<IConcurrentHashMap> table;
    ASSERT_EQ(NOERROR, CConcurrentHashMap::New(
            strtol(getenv("CHM_CAP") ? getenv("CHM_CAP") : "0", nullptr, 10),
            IID_IConcurrentHashMap, (IInterface**)&table));
    ASSERT_NE(nullptr, table.Get());

    const Integer KEYS = strtol(getenv("CHM_KEYS") ? getenv("CHM_KEYS") : "320", nullptr, 10);
    // The map is worked on by a thread made here, and not by one made
    // some other way. A bin is locked by the monitor of the node at its
    // head, and a monitor is held by a thread this library has written
    // down as its owner; a thread it does not know cannot be written
    // down, and so cannot be one that locks a bin.
    class Worker
        : public Thread
    {
    public:
        Worker(
            /* [in] */ IConcurrentHashMap* table,
            /* [in] */ Integer keys)
            : mTable(table)
            , mKeys(keys) {}

        ECode Run() override
        {
            for (Integer j = 0; j < mKeys; j++) {
                AutoPtr<IInterface> key;
                AutoPtr<IInterface> value;
                CInteger::New(j, IID_IInteger, (IInterface**)&key);
                CInteger::New(j * 2, IID_IInteger, (IInterface**)&value);
                AutoPtr<IInterface> prev;
                EXPECT_EQ(NOERROR, mTable->Put(key, value, &prev)) << "key " << j;
                AutoPtr<IInterface> got;
                EXPECT_EQ(NOERROR, mTable->Get(key, got)) << "key " << j;
                if (nullptr == got) {
                    ADD_FAILURE() << "nothing came back for key " << j;
                    continue;
                }
                AutoPtr<IInteger> asNumber = IInteger::Probe(got);
                if (nullptr == asNumber) {
                    ADD_FAILURE() << "what came back for key " << j << " is not a number";
                    continue;
                }
                Integer answered = -1;
                EXPECT_EQ(NOERROR, asNumber->GetValue(answered)) << "key " << j;
                EXPECT_EQ(j * 2, answered) << "key " << j;
            }
            return NOERROR;
        }

    private:
        IConcurrentHashMap* mTable;
        Integer mKeys;
    };

    AutoPtr<Worker> worker = new Worker(table, KEYS);
    worker->Constructor();
    ASSERT_EQ(NOERROR, worker->Start());
    ASSERT_EQ(NOERROR, worker->Join(120000));

    Integer size = -1;
    ASSERT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(KEYS, size);

    for (Integer j = 0; j < KEYS; j += 2) {
        AutoPtr<IInterface> key;
        CInteger::New(j, IID_IInteger, (IInterface**)&key);
        AutoPtr<IInterface> prev;
        ASSERT_EQ(NOERROR, table->Remove(key, &prev)) << "key " << j;
        EXPECT_NE(nullptr, prev.Get()) << "key " << j;
    }
    size = -1;
    ASSERT_EQ(NOERROR, table->GetSize(size));
    EXPECT_EQ(KEYS / 2, size);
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

static const struct {
    const char* spec;
    const char* ask;
    const char* answer;
} CHM_ROWS[] = {
    { "new", "str", "{}" },
    { "new", "size", "0" },
    { "new", "mc", "0" },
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
    { "new", "get:16", "~" },
    { "new", "ck:16", "false" },
    { "new", "get:17", "~" },
    { "new", "ck:17", "false" },
    { "new", "get:32", "~" },
    { "new", "ck:32", "false" },
    { "new", "get:33", "~" },
    { "new", "ck:33", "false" },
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
    { "new", "do:rm2:1=10", "false" },
    { "new", "do:rm2:1=99", "false" },
    { "new", "do:rm2:1=~", "false" },
    { "new", "do:pia:1=10", "~" },
    { "new", "do:pia:1=~", "!NullPointerException" },
    { "new", "do:rp:1=99", "~" },
    { "new", "do:rp:9=99", "~" },
    { "new", "do:rp3:1,10,99", "false" },
    { "new", "do:rp3:1,~,99", "!NullPointerException" },
    { "new", "do:cl", "done" },
    { "new", "do:pa:1=10", "done" },
    { "new", "do:pa:~", "!NullPointerException" },
    { "newc:0", "str", "{}" },
    { "newc:0", "size", "0" },
    { "newc:0", "mc", "0" },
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
    { "newc:0", "get:16", "~" },
    { "newc:0", "ck:16", "false" },
    { "newc:0", "get:17", "~" },
    { "newc:0", "ck:17", "false" },
    { "newc:0", "get:32", "~" },
    { "newc:0", "ck:32", "false" },
    { "newc:0", "get:33", "~" },
    { "newc:0", "ck:33", "false" },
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
    { "newc:0", "do:rm2:1=10", "false" },
    { "newc:0", "do:rm2:1=99", "false" },
    { "newc:0", "do:rm2:1=~", "false" },
    { "newc:0", "do:pia:1=10", "~" },
    { "newc:0", "do:pia:1=~", "!NullPointerException" },
    { "newc:0", "do:rp:1=99", "~" },
    { "newc:0", "do:rp:9=99", "~" },
    { "newc:0", "do:rp3:1,10,99", "false" },
    { "newc:0", "do:rp3:1,~,99", "!NullPointerException" },
    { "newc:0", "do:cl", "done" },
    { "newc:0", "do:pa:1=10", "done" },
    { "newc:0", "do:pa:~", "!NullPointerException" },
    { "newc:1", "str", "{}" },
    { "newc:1", "size", "0" },
    { "newc:1", "mc", "0" },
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
    { "newc:1", "get:16", "~" },
    { "newc:1", "ck:16", "false" },
    { "newc:1", "get:17", "~" },
    { "newc:1", "ck:17", "false" },
    { "newc:1", "get:32", "~" },
    { "newc:1", "ck:32", "false" },
    { "newc:1", "get:33", "~" },
    { "newc:1", "ck:33", "false" },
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
    { "newc:1", "do:rm2:1=10", "false" },
    { "newc:1", "do:rm2:1=99", "false" },
    { "newc:1", "do:rm2:1=~", "false" },
    { "newc:1", "do:pia:1=10", "~" },
    { "newc:1", "do:pia:1=~", "!NullPointerException" },
    { "newc:1", "do:rp:1=99", "~" },
    { "newc:1", "do:rp:9=99", "~" },
    { "newc:1", "do:rp3:1,10,99", "false" },
    { "newc:1", "do:rp3:1,~,99", "!NullPointerException" },
    { "newc:1", "do:cl", "done" },
    { "newc:1", "do:pa:1=10", "done" },
    { "newc:1", "do:pa:~", "!NullPointerException" },
    { "newc:16", "str", "{}" },
    { "newc:16", "size", "0" },
    { "newc:16", "mc", "0" },
    { "newc:16", "empty", "true" },
    { "newc:16", "hash", "0" },
    { "newc:16", "eqself", "true" },
    { "newc:16", "it", "" },
    { "newc:16", "ks", "" },
    { "newc:16", "vs", "" },
    { "newc:16", "ek", "" },
    { "newc:16", "ev", "" },
    { "newc:16", "get:0", "~" },
    { "newc:16", "ck:0", "false" },
    { "newc:16", "get:1", "~" },
    { "newc:16", "ck:1", "false" },
    { "newc:16", "get:2", "~" },
    { "newc:16", "ck:2", "false" },
    { "newc:16", "get:3", "~" },
    { "newc:16", "ck:3", "false" },
    { "newc:16", "get:5", "~" },
    { "newc:16", "ck:5", "false" },
    { "newc:16", "get:9", "~" },
    { "newc:16", "ck:9", "false" },
    { "newc:16", "get:16", "~" },
    { "newc:16", "ck:16", "false" },
    { "newc:16", "get:17", "~" },
    { "newc:16", "ck:17", "false" },
    { "newc:16", "get:32", "~" },
    { "newc:16", "ck:32", "false" },
    { "newc:16", "get:33", "~" },
    { "newc:16", "ck:33", "false" },
    { "newc:16", "get:100", "~" },
    { "newc:16", "ck:100", "false" },
    { "newc:16", "get:-1", "~" },
    { "newc:16", "ck:-1", "false" },
    { "newc:16", "get:~", "!NullPointerException" },
    { "newc:16", "ck:~", "!NullPointerException" },
    { "newc:16", "cv:10", "false" },
    { "newc:16", "cn:10", "false" },
    { "newc:16", "cv:20", "false" },
    { "newc:16", "cn:20", "false" },
    { "newc:16", "cv:30", "false" },
    { "newc:16", "cn:30", "false" },
    { "newc:16", "cv:99", "false" },
    { "newc:16", "cn:99", "false" },
    { "newc:16", "cv:0", "false" },
    { "newc:16", "cn:0", "false" },
    { "newc:16", "cv:50", "false" },
    { "newc:16", "cn:50", "false" },
    { "newc:16", "cv:100", "false" },
    { "newc:16", "cn:100", "false" },
    { "newc:16", "cv:-1", "false" },
    { "newc:16", "cn:-1", "false" },
    { "newc:16", "cv:~", "!NullPointerException" },
    { "newc:16", "cn:~", "!NullPointerException" },
    { "newc:16", "do:p:1=10", "~" },
    { "newc:16", "do:p:~=10", "!NullPointerException" },
    { "newc:16", "do:p:1=~", "!NullPointerException" },
    { "newc:16", "do:rm:1", "~" },
    { "newc:16", "do:rm:~", "!NullPointerException" },
    { "newc:16", "do:rm2:1=10", "false" },
    { "newc:16", "do:rm2:1=99", "false" },
    { "newc:16", "do:rm2:1=~", "false" },
    { "newc:16", "do:pia:1=10", "~" },
    { "newc:16", "do:pia:1=~", "!NullPointerException" },
    { "newc:16", "do:rp:1=99", "~" },
    { "newc:16", "do:rp:9=99", "~" },
    { "newc:16", "do:rp3:1,10,99", "false" },
    { "newc:16", "do:rp3:1,~,99", "!NullPointerException" },
    { "newc:16", "do:cl", "done" },
    { "newc:16", "do:pa:1=10", "done" },
    { "newc:16", "do:pa:~", "!NullPointerException" },
    { "newc:-1", "str", "!IllegalArgumentException" },
    { "newc:-1", "size", "!IllegalArgumentException" },
    { "newc:-1", "mc", "!IllegalArgumentException" },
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
    { "newc:-1", "get:16", "!IllegalArgumentException" },
    { "newc:-1", "ck:16", "!IllegalArgumentException" },
    { "newc:-1", "get:17", "!IllegalArgumentException" },
    { "newc:-1", "ck:17", "!IllegalArgumentException" },
    { "newc:-1", "get:32", "!IllegalArgumentException" },
    { "newc:-1", "ck:32", "!IllegalArgumentException" },
    { "newc:-1", "get:33", "!IllegalArgumentException" },
    { "newc:-1", "ck:33", "!IllegalArgumentException" },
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
    { "newc:16,0.75", "str", "{}" },
    { "newc:16,0.75", "size", "0" },
    { "newc:16,0.75", "mc", "0" },
    { "newc:16,0.75", "empty", "true" },
    { "newc:16,0.75", "hash", "0" },
    { "newc:16,0.75", "eqself", "true" },
    { "newc:16,0.75", "it", "" },
    { "newc:16,0.75", "ks", "" },
    { "newc:16,0.75", "vs", "" },
    { "newc:16,0.75", "ek", "" },
    { "newc:16,0.75", "ev", "" },
    { "newc:16,0.75", "get:0", "~" },
    { "newc:16,0.75", "ck:0", "false" },
    { "newc:16,0.75", "get:1", "~" },
    { "newc:16,0.75", "ck:1", "false" },
    { "newc:16,0.75", "get:2", "~" },
    { "newc:16,0.75", "ck:2", "false" },
    { "newc:16,0.75", "get:3", "~" },
    { "newc:16,0.75", "ck:3", "false" },
    { "newc:16,0.75", "get:5", "~" },
    { "newc:16,0.75", "ck:5", "false" },
    { "newc:16,0.75", "get:9", "~" },
    { "newc:16,0.75", "ck:9", "false" },
    { "newc:16,0.75", "get:16", "~" },
    { "newc:16,0.75", "ck:16", "false" },
    { "newc:16,0.75", "get:17", "~" },
    { "newc:16,0.75", "ck:17", "false" },
    { "newc:16,0.75", "get:32", "~" },
    { "newc:16,0.75", "ck:32", "false" },
    { "newc:16,0.75", "get:33", "~" },
    { "newc:16,0.75", "ck:33", "false" },
    { "newc:16,0.75", "get:100", "~" },
    { "newc:16,0.75", "ck:100", "false" },
    { "newc:16,0.75", "get:-1", "~" },
    { "newc:16,0.75", "ck:-1", "false" },
    { "newc:16,0.75", "get:~", "!NullPointerException" },
    { "newc:16,0.75", "ck:~", "!NullPointerException" },
    { "newc:16,0.75", "cv:10", "false" },
    { "newc:16,0.75", "cn:10", "false" },
    { "newc:16,0.75", "cv:20", "false" },
    { "newc:16,0.75", "cn:20", "false" },
    { "newc:16,0.75", "cv:30", "false" },
    { "newc:16,0.75", "cn:30", "false" },
    { "newc:16,0.75", "cv:99", "false" },
    { "newc:16,0.75", "cn:99", "false" },
    { "newc:16,0.75", "cv:0", "false" },
    { "newc:16,0.75", "cn:0", "false" },
    { "newc:16,0.75", "cv:50", "false" },
    { "newc:16,0.75", "cn:50", "false" },
    { "newc:16,0.75", "cv:100", "false" },
    { "newc:16,0.75", "cn:100", "false" },
    { "newc:16,0.75", "cv:-1", "false" },
    { "newc:16,0.75", "cn:-1", "false" },
    { "newc:16,0.75", "cv:~", "!NullPointerException" },
    { "newc:16,0.75", "cn:~", "!NullPointerException" },
    { "newc:16,0.75", "do:p:1=10", "~" },
    { "newc:16,0.75", "do:p:~=10", "!NullPointerException" },
    { "newc:16,0.75", "do:p:1=~", "!NullPointerException" },
    { "newc:16,0.75", "do:rm:1", "~" },
    { "newc:16,0.75", "do:rm:~", "!NullPointerException" },
    { "newc:16,0.75", "do:rm2:1=10", "false" },
    { "newc:16,0.75", "do:rm2:1=99", "false" },
    { "newc:16,0.75", "do:rm2:1=~", "false" },
    { "newc:16,0.75", "do:pia:1=10", "~" },
    { "newc:16,0.75", "do:pia:1=~", "!NullPointerException" },
    { "newc:16,0.75", "do:rp:1=99", "~" },
    { "newc:16,0.75", "do:rp:9=99", "~" },
    { "newc:16,0.75", "do:rp3:1,10,99", "false" },
    { "newc:16,0.75", "do:rp3:1,~,99", "!NullPointerException" },
    { "newc:16,0.75", "do:cl", "done" },
    { "newc:16,0.75", "do:pa:1=10", "done" },
    { "newc:16,0.75", "do:pa:~", "!NullPointerException" },
    { "newc:16,0", "str", "!IllegalArgumentException" },
    { "newc:16,0", "size", "!IllegalArgumentException" },
    { "newc:16,0", "mc", "!IllegalArgumentException" },
    { "newc:16,0", "empty", "!IllegalArgumentException" },
    { "newc:16,0", "hash", "!IllegalArgumentException" },
    { "newc:16,0", "eqself", "!IllegalArgumentException" },
    { "newc:16,0", "it", "!IllegalArgumentException" },
    { "newc:16,0", "ks", "!IllegalArgumentException" },
    { "newc:16,0", "vs", "!IllegalArgumentException" },
    { "newc:16,0", "ek", "!IllegalArgumentException" },
    { "newc:16,0", "ev", "!IllegalArgumentException" },
    { "newc:16,0", "get:0", "!IllegalArgumentException" },
    { "newc:16,0", "ck:0", "!IllegalArgumentException" },
    { "newc:16,0", "get:1", "!IllegalArgumentException" },
    { "newc:16,0", "ck:1", "!IllegalArgumentException" },
    { "newc:16,0", "get:2", "!IllegalArgumentException" },
    { "newc:16,0", "ck:2", "!IllegalArgumentException" },
    { "newc:16,0", "get:3", "!IllegalArgumentException" },
    { "newc:16,0", "ck:3", "!IllegalArgumentException" },
    { "newc:16,0", "get:5", "!IllegalArgumentException" },
    { "newc:16,0", "ck:5", "!IllegalArgumentException" },
    { "newc:16,0", "get:9", "!IllegalArgumentException" },
    { "newc:16,0", "ck:9", "!IllegalArgumentException" },
    { "newc:16,0", "get:16", "!IllegalArgumentException" },
    { "newc:16,0", "ck:16", "!IllegalArgumentException" },
    { "newc:16,0", "get:17", "!IllegalArgumentException" },
    { "newc:16,0", "ck:17", "!IllegalArgumentException" },
    { "newc:16,0", "get:32", "!IllegalArgumentException" },
    { "newc:16,0", "ck:32", "!IllegalArgumentException" },
    { "newc:16,0", "get:33", "!IllegalArgumentException" },
    { "newc:16,0", "ck:33", "!IllegalArgumentException" },
    { "newc:16,0", "get:100", "!IllegalArgumentException" },
    { "newc:16,0", "ck:100", "!IllegalArgumentException" },
    { "newc:16,0", "get:-1", "!IllegalArgumentException" },
    { "newc:16,0", "ck:-1", "!IllegalArgumentException" },
    { "newc:16,0", "get:~", "!IllegalArgumentException" },
    { "newc:16,0", "ck:~", "!IllegalArgumentException" },
    { "newc:16,0", "cv:10", "!IllegalArgumentException" },
    { "newc:16,0", "cn:10", "!IllegalArgumentException" },
    { "newc:16,0", "cv:20", "!IllegalArgumentException" },
    { "newc:16,0", "cn:20", "!IllegalArgumentException" },
    { "newc:16,0", "cv:30", "!IllegalArgumentException" },
    { "newc:16,0", "cn:30", "!IllegalArgumentException" },
    { "newc:16,0", "cv:99", "!IllegalArgumentException" },
    { "newc:16,0", "cn:99", "!IllegalArgumentException" },
    { "newc:16,0", "cv:0", "!IllegalArgumentException" },
    { "newc:16,0", "cn:0", "!IllegalArgumentException" },
    { "newc:16,0", "cv:50", "!IllegalArgumentException" },
    { "newc:16,0", "cn:50", "!IllegalArgumentException" },
    { "newc:16,0", "cv:100", "!IllegalArgumentException" },
    { "newc:16,0", "cn:100", "!IllegalArgumentException" },
    { "newc:16,0", "cv:-1", "!IllegalArgumentException" },
    { "newc:16,0", "cn:-1", "!IllegalArgumentException" },
    { "newc:16,0", "cv:~", "!IllegalArgumentException" },
    { "newc:16,0", "cn:~", "!IllegalArgumentException" },
    { "newc:16,-1", "str", "!IllegalArgumentException" },
    { "newc:16,-1", "size", "!IllegalArgumentException" },
    { "newc:16,-1", "mc", "!IllegalArgumentException" },
    { "newc:16,-1", "empty", "!IllegalArgumentException" },
    { "newc:16,-1", "hash", "!IllegalArgumentException" },
    { "newc:16,-1", "eqself", "!IllegalArgumentException" },
    { "newc:16,-1", "it", "!IllegalArgumentException" },
    { "newc:16,-1", "ks", "!IllegalArgumentException" },
    { "newc:16,-1", "vs", "!IllegalArgumentException" },
    { "newc:16,-1", "ek", "!IllegalArgumentException" },
    { "newc:16,-1", "ev", "!IllegalArgumentException" },
    { "newc:16,-1", "get:0", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:0", "!IllegalArgumentException" },
    { "newc:16,-1", "get:1", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:1", "!IllegalArgumentException" },
    { "newc:16,-1", "get:2", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:2", "!IllegalArgumentException" },
    { "newc:16,-1", "get:3", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:3", "!IllegalArgumentException" },
    { "newc:16,-1", "get:5", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:5", "!IllegalArgumentException" },
    { "newc:16,-1", "get:9", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:9", "!IllegalArgumentException" },
    { "newc:16,-1", "get:16", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:16", "!IllegalArgumentException" },
    { "newc:16,-1", "get:17", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:17", "!IllegalArgumentException" },
    { "newc:16,-1", "get:32", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:32", "!IllegalArgumentException" },
    { "newc:16,-1", "get:33", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:33", "!IllegalArgumentException" },
    { "newc:16,-1", "get:100", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:100", "!IllegalArgumentException" },
    { "newc:16,-1", "get:-1", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:-1", "!IllegalArgumentException" },
    { "newc:16,-1", "get:~", "!IllegalArgumentException" },
    { "newc:16,-1", "ck:~", "!IllegalArgumentException" },
    { "newc:16,-1", "cv:10", "!IllegalArgumentException" },
    { "newc:16,-1", "cn:10", "!IllegalArgumentException" },
    { "newc:16,-1", "cv:20", "!IllegalArgumentException" },
    { "newc:16,-1", "cn:20", "!IllegalArgumentException" },
    { "newc:16,-1", "cv:30", "!IllegalArgumentException" },
    { "newc:16,-1", "cn:30", "!IllegalArgumentException" },
    { "newc:16,-1", "cv:99", "!IllegalArgumentException" },
    { "newc:16,-1", "cn:99", "!IllegalArgumentException" },
    { "newc:16,-1", "cv:0", "!IllegalArgumentException" },
    { "newc:16,-1", "cn:0", "!IllegalArgumentException" },
    { "newc:16,-1", "cv:50", "!IllegalArgumentException" },
    { "newc:16,-1", "cn:50", "!IllegalArgumentException" },
    { "newc:16,-1", "cv:100", "!IllegalArgumentException" },
    { "newc:16,-1", "cn:100", "!IllegalArgumentException" },
    { "newc:16,-1", "cv:-1", "!IllegalArgumentException" },
    { "newc:16,-1", "cn:-1", "!IllegalArgumentException" },
    { "newc:16,-1", "cv:~", "!IllegalArgumentException" },
    { "newc:16,-1", "cn:~", "!IllegalArgumentException" },
    { "newc:16,n", "str", "!IllegalArgumentException" },
    { "newc:16,n", "size", "!IllegalArgumentException" },
    { "newc:16,n", "mc", "!IllegalArgumentException" },
    { "newc:16,n", "empty", "!IllegalArgumentException" },
    { "newc:16,n", "hash", "!IllegalArgumentException" },
    { "newc:16,n", "eqself", "!IllegalArgumentException" },
    { "newc:16,n", "it", "!IllegalArgumentException" },
    { "newc:16,n", "ks", "!IllegalArgumentException" },
    { "newc:16,n", "vs", "!IllegalArgumentException" },
    { "newc:16,n", "ek", "!IllegalArgumentException" },
    { "newc:16,n", "ev", "!IllegalArgumentException" },
    { "newc:16,n", "get:0", "!IllegalArgumentException" },
    { "newc:16,n", "ck:0", "!IllegalArgumentException" },
    { "newc:16,n", "get:1", "!IllegalArgumentException" },
    { "newc:16,n", "ck:1", "!IllegalArgumentException" },
    { "newc:16,n", "get:2", "!IllegalArgumentException" },
    { "newc:16,n", "ck:2", "!IllegalArgumentException" },
    { "newc:16,n", "get:3", "!IllegalArgumentException" },
    { "newc:16,n", "ck:3", "!IllegalArgumentException" },
    { "newc:16,n", "get:5", "!IllegalArgumentException" },
    { "newc:16,n", "ck:5", "!IllegalArgumentException" },
    { "newc:16,n", "get:9", "!IllegalArgumentException" },
    { "newc:16,n", "ck:9", "!IllegalArgumentException" },
    { "newc:16,n", "get:16", "!IllegalArgumentException" },
    { "newc:16,n", "ck:16", "!IllegalArgumentException" },
    { "newc:16,n", "get:17", "!IllegalArgumentException" },
    { "newc:16,n", "ck:17", "!IllegalArgumentException" },
    { "newc:16,n", "get:32", "!IllegalArgumentException" },
    { "newc:16,n", "ck:32", "!IllegalArgumentException" },
    { "newc:16,n", "get:33", "!IllegalArgumentException" },
    { "newc:16,n", "ck:33", "!IllegalArgumentException" },
    { "newc:16,n", "get:100", "!IllegalArgumentException" },
    { "newc:16,n", "ck:100", "!IllegalArgumentException" },
    { "newc:16,n", "get:-1", "!IllegalArgumentException" },
    { "newc:16,n", "ck:-1", "!IllegalArgumentException" },
    { "newc:16,n", "get:~", "!IllegalArgumentException" },
    { "newc:16,n", "ck:~", "!IllegalArgumentException" },
    { "newc:16,n", "cv:10", "!IllegalArgumentException" },
    { "newc:16,n", "cn:10", "!IllegalArgumentException" },
    { "newc:16,n", "cv:20", "!IllegalArgumentException" },
    { "newc:16,n", "cn:20", "!IllegalArgumentException" },
    { "newc:16,n", "cv:30", "!IllegalArgumentException" },
    { "newc:16,n", "cn:30", "!IllegalArgumentException" },
    { "newc:16,n", "cv:99", "!IllegalArgumentException" },
    { "newc:16,n", "cn:99", "!IllegalArgumentException" },
    { "newc:16,n", "cv:0", "!IllegalArgumentException" },
    { "newc:16,n", "cn:0", "!IllegalArgumentException" },
    { "newc:16,n", "cv:50", "!IllegalArgumentException" },
    { "newc:16,n", "cn:50", "!IllegalArgumentException" },
    { "newc:16,n", "cv:100", "!IllegalArgumentException" },
    { "newc:16,n", "cn:100", "!IllegalArgumentException" },
    { "newc:16,n", "cv:-1", "!IllegalArgumentException" },
    { "newc:16,n", "cn:-1", "!IllegalArgumentException" },
    { "newc:16,n", "cv:~", "!IllegalArgumentException" },
    { "newc:16,n", "cn:~", "!IllegalArgumentException" },
    { "newc:16,0.75,1", "str", "{}" },
    { "newc:16,0.75,1", "size", "0" },
    { "newc:16,0.75,1", "mc", "0" },
    { "newc:16,0.75,1", "empty", "true" },
    { "newc:16,0.75,1", "hash", "0" },
    { "newc:16,0.75,1", "eqself", "true" },
    { "newc:16,0.75,1", "it", "" },
    { "newc:16,0.75,1", "ks", "" },
    { "newc:16,0.75,1", "vs", "" },
    { "newc:16,0.75,1", "ek", "" },
    { "newc:16,0.75,1", "ev", "" },
    { "newc:16,0.75,1", "get:0", "~" },
    { "newc:16,0.75,1", "ck:0", "false" },
    { "newc:16,0.75,1", "get:1", "~" },
    { "newc:16,0.75,1", "ck:1", "false" },
    { "newc:16,0.75,1", "get:2", "~" },
    { "newc:16,0.75,1", "ck:2", "false" },
    { "newc:16,0.75,1", "get:3", "~" },
    { "newc:16,0.75,1", "ck:3", "false" },
    { "newc:16,0.75,1", "get:5", "~" },
    { "newc:16,0.75,1", "ck:5", "false" },
    { "newc:16,0.75,1", "get:9", "~" },
    { "newc:16,0.75,1", "ck:9", "false" },
    { "newc:16,0.75,1", "get:16", "~" },
    { "newc:16,0.75,1", "ck:16", "false" },
    { "newc:16,0.75,1", "get:17", "~" },
    { "newc:16,0.75,1", "ck:17", "false" },
    { "newc:16,0.75,1", "get:32", "~" },
    { "newc:16,0.75,1", "ck:32", "false" },
    { "newc:16,0.75,1", "get:33", "~" },
    { "newc:16,0.75,1", "ck:33", "false" },
    { "newc:16,0.75,1", "get:100", "~" },
    { "newc:16,0.75,1", "ck:100", "false" },
    { "newc:16,0.75,1", "get:-1", "~" },
    { "newc:16,0.75,1", "ck:-1", "false" },
    { "newc:16,0.75,1", "get:~", "!NullPointerException" },
    { "newc:16,0.75,1", "ck:~", "!NullPointerException" },
    { "newc:16,0.75,1", "cv:10", "false" },
    { "newc:16,0.75,1", "cn:10", "false" },
    { "newc:16,0.75,1", "cv:20", "false" },
    { "newc:16,0.75,1", "cn:20", "false" },
    { "newc:16,0.75,1", "cv:30", "false" },
    { "newc:16,0.75,1", "cn:30", "false" },
    { "newc:16,0.75,1", "cv:99", "false" },
    { "newc:16,0.75,1", "cn:99", "false" },
    { "newc:16,0.75,1", "cv:0", "false" },
    { "newc:16,0.75,1", "cn:0", "false" },
    { "newc:16,0.75,1", "cv:50", "false" },
    { "newc:16,0.75,1", "cn:50", "false" },
    { "newc:16,0.75,1", "cv:100", "false" },
    { "newc:16,0.75,1", "cn:100", "false" },
    { "newc:16,0.75,1", "cv:-1", "false" },
    { "newc:16,0.75,1", "cn:-1", "false" },
    { "newc:16,0.75,1", "cv:~", "!NullPointerException" },
    { "newc:16,0.75,1", "cn:~", "!NullPointerException" },
    { "newc:16,0.75,1", "do:p:1=10", "~" },
    { "newc:16,0.75,1", "do:p:~=10", "!NullPointerException" },
    { "newc:16,0.75,1", "do:p:1=~", "!NullPointerException" },
    { "newc:16,0.75,1", "do:rm:1", "~" },
    { "newc:16,0.75,1", "do:rm:~", "!NullPointerException" },
    { "newc:16,0.75,1", "do:rm2:1=10", "false" },
    { "newc:16,0.75,1", "do:rm2:1=99", "false" },
    { "newc:16,0.75,1", "do:rm2:1=~", "false" },
    { "newc:16,0.75,1", "do:pia:1=10", "~" },
    { "newc:16,0.75,1", "do:pia:1=~", "!NullPointerException" },
    { "newc:16,0.75,1", "do:rp:1=99", "~" },
    { "newc:16,0.75,1", "do:rp:9=99", "~" },
    { "newc:16,0.75,1", "do:rp3:1,10,99", "false" },
    { "newc:16,0.75,1", "do:rp3:1,~,99", "!NullPointerException" },
    { "newc:16,0.75,1", "do:cl", "done" },
    { "newc:16,0.75,1", "do:pa:1=10", "done" },
    { "newc:16,0.75,1", "do:pa:~", "!NullPointerException" },
    { "newc:16,0.75,0", "str", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "size", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "mc", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "empty", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "hash", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "eqself", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "it", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ks", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "vs", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ek", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ev", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:0", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:0", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:1", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:1", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:2", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:2", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:3", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:3", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:5", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:5", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:9", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:9", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:16", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:16", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:17", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:17", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:32", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:32", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:33", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:33", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:100", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:100", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:-1", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:-1", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "get:~", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "ck:~", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cv:10", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cn:10", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cv:20", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cn:20", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cv:30", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cn:30", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cv:99", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cn:99", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cv:0", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cn:0", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cv:50", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cn:50", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cv:100", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cn:100", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cv:-1", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cn:-1", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cv:~", "!IllegalArgumentException" },
    { "newc:16,0.75,0", "cn:~", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "str", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "size", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "mc", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "empty", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "hash", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "eqself", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "it", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ks", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "vs", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ek", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ev", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:0", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:0", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:1", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:1", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:2", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:2", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:3", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:3", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:5", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:5", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:9", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:9", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:16", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:16", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:17", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:17", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:32", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:32", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:33", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:33", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:100", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:100", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:-1", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:-1", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "get:~", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "ck:~", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cv:10", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cn:10", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cv:20", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cn:20", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cv:30", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cn:30", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cv:99", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cn:99", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cv:0", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cn:0", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cv:50", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cn:50", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cv:100", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cn:100", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cv:-1", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cn:-1", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cv:~", "!IllegalArgumentException" },
    { "newc:16,0.75,-1", "cn:~", "!IllegalArgumentException" },
    { "map:1=10,2=20", "str", "{1=10, 2=20}" },
    { "map:1=10,2=20", "size", "2" },
    { "map:1=10,2=20", "mc", "2" },
    { "map:1=10,2=20", "empty", "false" },
    { "map:1=10,2=20", "hash", "33" },
    { "map:1=10,2=20", "eqself", "true" },
    { "map:1=10,2=20", "it", "1=10,2=20" },
    { "map:1=10,2=20", "ks", "1,2" },
    { "map:1=10,2=20", "vs", "10,20" },
    { "map:1=10,2=20", "ek", "1,2" },
    { "map:1=10,2=20", "ev", "10,20" },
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
    { "map:1=10,2=20", "get:16", "~" },
    { "map:1=10,2=20", "ck:16", "false" },
    { "map:1=10,2=20", "get:17", "~" },
    { "map:1=10,2=20", "ck:17", "false" },
    { "map:1=10,2=20", "get:32", "~" },
    { "map:1=10,2=20", "ck:32", "false" },
    { "map:1=10,2=20", "get:33", "~" },
    { "map:1=10,2=20", "ck:33", "false" },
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
    { "map:1=10,2=20", "do:rm2:1=10", "true" },
    { "map:1=10,2=20", "do:rm2:1=99", "false" },
    { "map:1=10,2=20", "do:rm2:1=~", "false" },
    { "map:1=10,2=20", "do:pia:1=10", "10" },
    { "map:1=10,2=20", "do:pia:1=~", "!NullPointerException" },
    { "map:1=10,2=20", "do:rp:1=99", "10" },
    { "map:1=10,2=20", "do:rp:9=99", "~" },
    { "map:1=10,2=20", "do:rp3:1,10,99", "true" },
    { "map:1=10,2=20", "do:rp3:1,~,99", "!NullPointerException" },
    { "map:1=10,2=20", "do:cl", "done" },
    { "map:1=10,2=20", "do:pa:1=10", "done" },
    { "map:1=10,2=20", "do:pa:~", "!NullPointerException" },
    { "map:", "str", "{}" },
    { "map:", "size", "0" },
    { "map:", "mc", "0" },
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
    { "map:", "get:16", "~" },
    { "map:", "ck:16", "false" },
    { "map:", "get:17", "~" },
    { "map:", "ck:17", "false" },
    { "map:", "get:32", "~" },
    { "map:", "ck:32", "false" },
    { "map:", "get:33", "~" },
    { "map:", "ck:33", "false" },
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
    { "map:", "do:rm2:1=10", "false" },
    { "map:", "do:rm2:1=99", "false" },
    { "map:", "do:rm2:1=~", "false" },
    { "map:", "do:pia:1=10", "~" },
    { "map:", "do:pia:1=~", "!NullPointerException" },
    { "map:", "do:rp:1=99", "~" },
    { "map:", "do:rp:9=99", "~" },
    { "map:", "do:rp3:1,10,99", "false" },
    { "map:", "do:rp3:1,~,99", "!NullPointerException" },
    { "map:", "do:cl", "done" },
    { "map:", "do:pa:1=10", "done" },
    { "map:", "do:pa:~", "!NullPointerException" },
    { "map:~", "str", "!NullPointerException" },
    { "map:~", "size", "!NullPointerException" },
    { "map:~", "mc", "!NullPointerException" },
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
    { "map:~", "get:16", "!NullPointerException" },
    { "map:~", "ck:16", "!NullPointerException" },
    { "map:~", "get:17", "!NullPointerException" },
    { "map:~", "ck:17", "!NullPointerException" },
    { "map:~", "get:32", "!NullPointerException" },
    { "map:~", "ck:32", "!NullPointerException" },
    { "map:~", "get:33", "!NullPointerException" },
    { "map:~", "ck:33", "!NullPointerException" },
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
    { "new;p:~=10", "str", "!NullPointerException" },
    { "new;p:~=10", "size", "!NullPointerException" },
    { "new;p:~=10", "mc", "!NullPointerException" },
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
    { "new;p:~=10", "get:16", "!NullPointerException" },
    { "new;p:~=10", "ck:16", "!NullPointerException" },
    { "new;p:~=10", "get:17", "!NullPointerException" },
    { "new;p:~=10", "ck:17", "!NullPointerException" },
    { "new;p:~=10", "get:32", "!NullPointerException" },
    { "new;p:~=10", "ck:32", "!NullPointerException" },
    { "new;p:~=10", "get:33", "!NullPointerException" },
    { "new;p:~=10", "ck:33", "!NullPointerException" },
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
    { "new;p:1=~", "mc", "!NullPointerException" },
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
    { "new;p:1=~", "get:16", "!NullPointerException" },
    { "new;p:1=~", "ck:16", "!NullPointerException" },
    { "new;p:1=~", "get:17", "!NullPointerException" },
    { "new;p:1=~", "ck:17", "!NullPointerException" },
    { "new;p:1=~", "get:32", "!NullPointerException" },
    { "new;p:1=~", "ck:32", "!NullPointerException" },
    { "new;p:1=~", "get:33", "!NullPointerException" },
    { "new;p:1=~", "ck:33", "!NullPointerException" },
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
    { "new;p:1=10;p:~=20", "str", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "size", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "mc", "!NullPointerException" },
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
    { "new;p:1=10;p:~=20", "get:16", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:16", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:17", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:17", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:32", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:32", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "get:33", "!NullPointerException" },
    { "new;p:1=10;p:~=20", "ck:33", "!NullPointerException" },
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
    { "new;p:1=10;p:2=~", "mc", "!NullPointerException" },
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
    { "new;p:1=10;p:2=~", "get:16", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:16", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:17", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:17", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:32", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:32", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "get:33", "!NullPointerException" },
    { "new;p:1=10;p:2=~", "ck:33", "!NullPointerException" },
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
    { "new;p:1=10;rm:~", "mc", "!NullPointerException" },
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
    { "new;p:1=10;rm:~", "get:16", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:16", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:17", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:17", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:32", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:32", "!NullPointerException" },
    { "new;p:1=10;rm:~", "get:33", "!NullPointerException" },
    { "new;p:1=10;rm:~", "ck:33", "!NullPointerException" },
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
    { "new;p:1=10", "mc", "1" },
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
    { "new;p:1=10", "get:16", "~" },
    { "new;p:1=10", "ck:16", "false" },
    { "new;p:1=10", "get:17", "~" },
    { "new;p:1=10", "ck:17", "false" },
    { "new;p:1=10", "get:32", "~" },
    { "new;p:1=10", "ck:32", "false" },
    { "new;p:1=10", "get:33", "~" },
    { "new;p:1=10", "ck:33", "false" },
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
    { "new;p:1=10", "do:rm2:1=10", "true" },
    { "new;p:1=10", "do:rm2:1=99", "false" },
    { "new;p:1=10", "do:rm2:1=~", "false" },
    { "new;p:1=10", "do:pia:1=10", "10" },
    { "new;p:1=10", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10", "do:rp:1=99", "10" },
    { "new;p:1=10", "do:rp:9=99", "~" },
    { "new;p:1=10", "do:rp3:1,10,99", "true" },
    { "new;p:1=10", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10", "do:cl", "done" },
    { "new;p:1=10", "do:pa:1=10", "done" },
    { "new;p:1=10", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;p:1=99", "str", "{1=99}" },
    { "new;p:1=10;p:1=99", "size", "1" },
    { "new;p:1=10;p:1=99", "mc", "1" },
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
    { "new;p:1=10;p:1=99", "get:16", "~" },
    { "new;p:1=10;p:1=99", "ck:16", "false" },
    { "new;p:1=10;p:1=99", "get:17", "~" },
    { "new;p:1=10;p:1=99", "ck:17", "false" },
    { "new;p:1=10;p:1=99", "get:32", "~" },
    { "new;p:1=10;p:1=99", "ck:32", "false" },
    { "new;p:1=10;p:1=99", "get:33", "~" },
    { "new;p:1=10;p:1=99", "ck:33", "false" },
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
    { "new;p:1=10;p:1=99", "do:rm2:1=10", "false" },
    { "new;p:1=10;p:1=99", "do:rm2:1=99", "true" },
    { "new;p:1=10;p:1=99", "do:rm2:1=~", "false" },
    { "new;p:1=10;p:1=99", "do:pia:1=10", "99" },
    { "new;p:1=10;p:1=99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;p:1=99", "do:rp:1=99", "99" },
    { "new;p:1=10;p:1=99", "do:rp:9=99", "~" },
    { "new;p:1=10;p:1=99", "do:rp3:1,10,99", "false" },
    { "new;p:1=10;p:1=99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;p:1=99", "do:cl", "done" },
    { "new;p:1=10;p:1=99", "do:pa:1=10", "done" },
    { "new;p:1=10;p:1=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;p:2=20;p:3=30", "str", "{1=10, 2=20, 3=30}" },
    { "new;p:1=10;p:2=20;p:3=30", "size", "3" },
    { "new;p:1=10;p:2=20;p:3=30", "mc", "3" },
    { "new;p:1=10;p:2=20;p:3=30", "empty", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "hash", "62" },
    { "new;p:1=10;p:2=20;p:3=30", "eqself", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "it", "1=10,2=20,3=30" },
    { "new;p:1=10;p:2=20;p:3=30", "ks", "1,2,3" },
    { "new;p:1=10;p:2=20;p:3=30", "vs", "10,20,30" },
    { "new;p:1=10;p:2=20;p:3=30", "ek", "1,2,3" },
    { "new;p:1=10;p:2=20;p:3=30", "ev", "10,20,30" },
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
    { "new;p:1=10;p:2=20;p:3=30", "get:16", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:16", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:17", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:17", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:32", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:32", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "get:33", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "ck:33", "false" },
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
    { "new;p:1=10;p:2=20;p:3=30", "do:rm2:1=10", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "do:rm2:1=99", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "do:rm2:1=~", "false" },
    { "new;p:1=10;p:2=20;p:3=30", "do:pia:1=10", "10" },
    { "new;p:1=10;p:2=20;p:3=30", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;p:2=20;p:3=30", "do:rp:1=99", "10" },
    { "new;p:1=10;p:2=20;p:3=30", "do:rp:9=99", "~" },
    { "new;p:1=10;p:2=20;p:3=30", "do:rp3:1,10,99", "true" },
    { "new;p:1=10;p:2=20;p:3=30", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;p:2=20;p:3=30", "do:cl", "done" },
    { "new;p:1=10;p:2=20;p:3=30", "do:pa:1=10", "done" },
    { "new;p:1=10;p:2=20;p:3=30", "do:pa:~", "!NullPointerException" },
    { "new;p:5=50;p:3=30;p:1=10", "str", "{1=10, 3=30, 5=50}" },
    { "new;p:5=50;p:3=30;p:1=10", "size", "3" },
    { "new;p:5=50;p:3=30;p:1=10", "mc", "3" },
    { "new;p:5=50;p:3=30;p:1=10", "empty", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "hash", "95" },
    { "new;p:5=50;p:3=30;p:1=10", "eqself", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "it", "1=10,3=30,5=50" },
    { "new;p:5=50;p:3=30;p:1=10", "ks", "1,3,5" },
    { "new;p:5=50;p:3=30;p:1=10", "vs", "10,30,50" },
    { "new;p:5=50;p:3=30;p:1=10", "ek", "1,3,5" },
    { "new;p:5=50;p:3=30;p:1=10", "ev", "10,30,50" },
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
    { "new;p:5=50;p:3=30;p:1=10", "get:16", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:16", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:17", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:17", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:32", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:32", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "get:33", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "ck:33", "false" },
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
    { "new;p:5=50;p:3=30;p:1=10", "do:rm2:1=10", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "do:rm2:1=99", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "do:rm2:1=~", "false" },
    { "new;p:5=50;p:3=30;p:1=10", "do:pia:1=10", "10" },
    { "new;p:5=50;p:3=30;p:1=10", "do:pia:1=~", "!NullPointerException" },
    { "new;p:5=50;p:3=30;p:1=10", "do:rp:1=99", "10" },
    { "new;p:5=50;p:3=30;p:1=10", "do:rp:9=99", "~" },
    { "new;p:5=50;p:3=30;p:1=10", "do:rp3:1,10,99", "true" },
    { "new;p:5=50;p:3=30;p:1=10", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:5=50;p:3=30;p:1=10", "do:cl", "done" },
    { "new;p:5=50;p:3=30;p:1=10", "do:pa:1=10", "done" },
    { "new;p:5=50;p:3=30;p:1=10", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rm:1", "str", "{}" },
    { "new;p:1=10;rm:1", "size", "0" },
    { "new;p:1=10;rm:1", "mc", "0" },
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
    { "new;p:1=10;rm:1", "get:16", "~" },
    { "new;p:1=10;rm:1", "ck:16", "false" },
    { "new;p:1=10;rm:1", "get:17", "~" },
    { "new;p:1=10;rm:1", "ck:17", "false" },
    { "new;p:1=10;rm:1", "get:32", "~" },
    { "new;p:1=10;rm:1", "ck:32", "false" },
    { "new;p:1=10;rm:1", "get:33", "~" },
    { "new;p:1=10;rm:1", "ck:33", "false" },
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
    { "new;p:1=10;rm:1", "do:rm2:1=10", "false" },
    { "new;p:1=10;rm:1", "do:rm2:1=99", "false" },
    { "new;p:1=10;rm:1", "do:rm2:1=~", "false" },
    { "new;p:1=10;rm:1", "do:pia:1=10", "~" },
    { "new;p:1=10;rm:1", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;rm:1", "do:rp:1=99", "~" },
    { "new;p:1=10;rm:1", "do:rp:9=99", "~" },
    { "new;p:1=10;rm:1", "do:rp3:1,10,99", "false" },
    { "new;p:1=10;rm:1", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;rm:1", "do:cl", "done" },
    { "new;p:1=10;rm:1", "do:pa:1=10", "done" },
    { "new;p:1=10;rm:1", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rm:9", "str", "{1=10}" },
    { "new;p:1=10;rm:9", "size", "1" },
    { "new;p:1=10;rm:9", "mc", "1" },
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
    { "new;p:1=10;rm:9", "get:16", "~" },
    { "new;p:1=10;rm:9", "ck:16", "false" },
    { "new;p:1=10;rm:9", "get:17", "~" },
    { "new;p:1=10;rm:9", "ck:17", "false" },
    { "new;p:1=10;rm:9", "get:32", "~" },
    { "new;p:1=10;rm:9", "ck:32", "false" },
    { "new;p:1=10;rm:9", "get:33", "~" },
    { "new;p:1=10;rm:9", "ck:33", "false" },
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
    { "new;p:1=10;rm:9", "do:rm2:1=10", "true" },
    { "new;p:1=10;rm:9", "do:rm2:1=99", "false" },
    { "new;p:1=10;rm:9", "do:rm2:1=~", "false" },
    { "new;p:1=10;rm:9", "do:pia:1=10", "10" },
    { "new;p:1=10;rm:9", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;rm:9", "do:rp:1=99", "10" },
    { "new;p:1=10;rm:9", "do:rp:9=99", "~" },
    { "new;p:1=10;rm:9", "do:rp3:1,10,99", "true" },
    { "new;p:1=10;rm:9", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;rm:9", "do:cl", "done" },
    { "new;p:1=10;rm:9", "do:pa:1=10", "done" },
    { "new;p:1=10;rm:9", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "str", "{1=99, 2=20}" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "size", "2" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "mc", "2" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "empty", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "hash", "120" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "eqself", "true" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "it", "1=99,2=20" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ks", "1,2" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "vs", "99,20" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ek", "1,2" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ev", "99,20" },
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
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:16", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:16", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:17", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:17", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:32", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:32", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "get:33", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "ck:33", "false" },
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
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:rm2:1=10", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:rm2:1=99", "true" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:rm2:1=~", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:pia:1=10", "99" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:rp:1=99", "99" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:rp:9=99", "~" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:rp3:1,10,99", "false" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:cl", "done" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20;rm:1;p:1=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl", "str", "{}" },
    { "new;p:1=10,2=20;cl", "size", "0" },
    { "new;p:1=10,2=20;cl", "mc", "0" },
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
    { "new;p:1=10,2=20;cl", "get:16", "~" },
    { "new;p:1=10,2=20;cl", "ck:16", "false" },
    { "new;p:1=10,2=20;cl", "get:17", "~" },
    { "new;p:1=10,2=20;cl", "ck:17", "false" },
    { "new;p:1=10,2=20;cl", "get:32", "~" },
    { "new;p:1=10,2=20;cl", "ck:32", "false" },
    { "new;p:1=10,2=20;cl", "get:33", "~" },
    { "new;p:1=10,2=20;cl", "ck:33", "false" },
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
    { "new;p:1=10,2=20;cl", "do:rm2:1=10", "false" },
    { "new;p:1=10,2=20;cl", "do:rm2:1=99", "false" },
    { "new;p:1=10,2=20;cl", "do:rm2:1=~", "false" },
    { "new;p:1=10,2=20;cl", "do:pia:1=10", "~" },
    { "new;p:1=10,2=20;cl", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl", "do:rp:1=99", "~" },
    { "new;p:1=10,2=20;cl", "do:rp:9=99", "~" },
    { "new;p:1=10,2=20;cl", "do:rp3:1,10,99", "false" },
    { "new;p:1=10,2=20;cl", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10,2=20;cl", "do:cl", "done" },
    { "new;p:1=10,2=20;cl", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20;cl", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl;p:3=30", "str", "{3=30}" },
    { "new;p:1=10,2=20;cl;p:3=30", "size", "1" },
    { "new;p:1=10,2=20;cl;p:3=30", "mc", "1" },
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
    { "new;p:1=10,2=20;cl;p:3=30", "get:16", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:16", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:17", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:17", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:32", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:32", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "get:33", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "ck:33", "false" },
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
    { "new;p:1=10,2=20;cl;p:3=30", "do:rm2:1=10", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:rm2:1=99", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:rm2:1=~", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:pia:1=10", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:rp:1=99", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:rp:9=99", "~" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:rp3:1,10,99", "false" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:cl", "done" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20;cl;p:3=30", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:3=30", "str", "{1=10, 2=20, 3=30}" },
    { "new;p:1=10,2=20;pa:3=30", "size", "3" },
    { "new;p:1=10,2=20;pa:3=30", "mc", "3" },
    { "new;p:1=10,2=20;pa:3=30", "empty", "false" },
    { "new;p:1=10,2=20;pa:3=30", "hash", "62" },
    { "new;p:1=10,2=20;pa:3=30", "eqself", "true" },
    { "new;p:1=10,2=20;pa:3=30", "it", "1=10,2=20,3=30" },
    { "new;p:1=10,2=20;pa:3=30", "ks", "1,2,3" },
    { "new;p:1=10,2=20;pa:3=30", "vs", "10,20,30" },
    { "new;p:1=10,2=20;pa:3=30", "ek", "1,2,3" },
    { "new;p:1=10,2=20;pa:3=30", "ev", "10,20,30" },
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
    { "new;p:1=10,2=20;pa:3=30", "get:16", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:16", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:17", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:17", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:32", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:32", "false" },
    { "new;p:1=10,2=20;pa:3=30", "get:33", "~" },
    { "new;p:1=10,2=20;pa:3=30", "ck:33", "false" },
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
    { "new;p:1=10,2=20;pa:3=30", "do:rm2:1=10", "true" },
    { "new;p:1=10,2=20;pa:3=30", "do:rm2:1=99", "false" },
    { "new;p:1=10,2=20;pa:3=30", "do:rm2:1=~", "false" },
    { "new;p:1=10,2=20;pa:3=30", "do:pia:1=10", "10" },
    { "new;p:1=10,2=20;pa:3=30", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:3=30", "do:rp:1=99", "10" },
    { "new;p:1=10,2=20;pa:3=30", "do:rp:9=99", "~" },
    { "new;p:1=10,2=20;pa:3=30", "do:rp3:1,10,99", "true" },
    { "new;p:1=10,2=20;pa:3=30", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:3=30", "do:cl", "done" },
    { "new;p:1=10,2=20;pa:3=30", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20;pa:3=30", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "str", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "size", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "mc", "!NullPointerException" },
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
    { "new;p:1=10,2=20;pa:~", "get:16", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:16", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:17", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:17", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:32", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:32", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "get:33", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:~", "ck:33", "!NullPointerException" },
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
    { "new;p:1=10,2=20;pa:2=99", "str", "{1=10, 2=99}" },
    { "new;p:1=10,2=20;pa:2=99", "size", "2" },
    { "new;p:1=10,2=20;pa:2=99", "mc", "2" },
    { "new;p:1=10,2=20;pa:2=99", "empty", "false" },
    { "new;p:1=10,2=20;pa:2=99", "hash", "108" },
    { "new;p:1=10,2=20;pa:2=99", "eqself", "true" },
    { "new;p:1=10,2=20;pa:2=99", "it", "1=10,2=99" },
    { "new;p:1=10,2=20;pa:2=99", "ks", "1,2" },
    { "new;p:1=10,2=20;pa:2=99", "vs", "10,99" },
    { "new;p:1=10,2=20;pa:2=99", "ek", "1,2" },
    { "new;p:1=10,2=20;pa:2=99", "ev", "10,99" },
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
    { "new;p:1=10,2=20;pa:2=99", "get:16", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:16", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:17", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:17", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:32", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:32", "false" },
    { "new;p:1=10,2=20;pa:2=99", "get:33", "~" },
    { "new;p:1=10,2=20;pa:2=99", "ck:33", "false" },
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
    { "new;p:1=10,2=20;pa:2=99", "do:rm2:1=10", "true" },
    { "new;p:1=10,2=20;pa:2=99", "do:rm2:1=99", "false" },
    { "new;p:1=10,2=20;pa:2=99", "do:rm2:1=~", "false" },
    { "new;p:1=10,2=20;pa:2=99", "do:pia:1=10", "10" },
    { "new;p:1=10,2=20;pa:2=99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:2=99", "do:rp:1=99", "10" },
    { "new;p:1=10,2=20;pa:2=99", "do:rp:9=99", "~" },
    { "new;p:1=10,2=20;pa:2=99", "do:rp3:1,10,99", "true" },
    { "new;p:1=10,2=20;pa:2=99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10,2=20;pa:2=99", "do:cl", "done" },
    { "new;p:1=10,2=20;pa:2=99", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20;pa:2=99", "do:pa:~", "!NullPointerException" },
    { "map:1=10,2=20;p:3=30", "str", "{1=10, 2=20, 3=30}" },
    { "map:1=10,2=20;p:3=30", "size", "3" },
    { "map:1=10,2=20;p:3=30", "mc", "3" },
    { "map:1=10,2=20;p:3=30", "empty", "false" },
    { "map:1=10,2=20;p:3=30", "hash", "62" },
    { "map:1=10,2=20;p:3=30", "eqself", "true" },
    { "map:1=10,2=20;p:3=30", "it", "1=10,2=20,3=30" },
    { "map:1=10,2=20;p:3=30", "ks", "1,2,3" },
    { "map:1=10,2=20;p:3=30", "vs", "10,20,30" },
    { "map:1=10,2=20;p:3=30", "ek", "1,2,3" },
    { "map:1=10,2=20;p:3=30", "ev", "10,20,30" },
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
    { "map:1=10,2=20;p:3=30", "get:16", "~" },
    { "map:1=10,2=20;p:3=30", "ck:16", "false" },
    { "map:1=10,2=20;p:3=30", "get:17", "~" },
    { "map:1=10,2=20;p:3=30", "ck:17", "false" },
    { "map:1=10,2=20;p:3=30", "get:32", "~" },
    { "map:1=10,2=20;p:3=30", "ck:32", "false" },
    { "map:1=10,2=20;p:3=30", "get:33", "~" },
    { "map:1=10,2=20;p:3=30", "ck:33", "false" },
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
    { "map:1=10,2=20;p:3=30", "do:rm2:1=10", "true" },
    { "map:1=10,2=20;p:3=30", "do:rm2:1=99", "false" },
    { "map:1=10,2=20;p:3=30", "do:rm2:1=~", "false" },
    { "map:1=10,2=20;p:3=30", "do:pia:1=10", "10" },
    { "map:1=10,2=20;p:3=30", "do:pia:1=~", "!NullPointerException" },
    { "map:1=10,2=20;p:3=30", "do:rp:1=99", "10" },
    { "map:1=10,2=20;p:3=30", "do:rp:9=99", "~" },
    { "map:1=10,2=20;p:3=30", "do:rp3:1,10,99", "true" },
    { "map:1=10,2=20;p:3=30", "do:rp3:1,~,99", "!NullPointerException" },
    { "map:1=10,2=20;p:3=30", "do:cl", "done" },
    { "map:1=10,2=20;p:3=30", "do:pa:1=10", "done" },
    { "map:1=10,2=20;p:3=30", "do:pa:~", "!NullPointerException" },
    { "map:1=10,2=20;rm:1", "str", "{2=20}" },
    { "map:1=10,2=20;rm:1", "size", "1" },
    { "map:1=10,2=20;rm:1", "mc", "1" },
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
    { "map:1=10,2=20;rm:1", "get:16", "~" },
    { "map:1=10,2=20;rm:1", "ck:16", "false" },
    { "map:1=10,2=20;rm:1", "get:17", "~" },
    { "map:1=10,2=20;rm:1", "ck:17", "false" },
    { "map:1=10,2=20;rm:1", "get:32", "~" },
    { "map:1=10,2=20;rm:1", "ck:32", "false" },
    { "map:1=10,2=20;rm:1", "get:33", "~" },
    { "map:1=10,2=20;rm:1", "ck:33", "false" },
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
    { "map:1=10,2=20;rm:1", "do:rm2:1=10", "false" },
    { "map:1=10,2=20;rm:1", "do:rm2:1=99", "false" },
    { "map:1=10,2=20;rm:1", "do:rm2:1=~", "false" },
    { "map:1=10,2=20;rm:1", "do:pia:1=10", "~" },
    { "map:1=10,2=20;rm:1", "do:pia:1=~", "!NullPointerException" },
    { "map:1=10,2=20;rm:1", "do:rp:1=99", "~" },
    { "map:1=10,2=20;rm:1", "do:rp:9=99", "~" },
    { "map:1=10,2=20;rm:1", "do:rp3:1,10,99", "false" },
    { "map:1=10,2=20;rm:1", "do:rp3:1,~,99", "!NullPointerException" },
    { "map:1=10,2=20;rm:1", "do:cl", "done" },
    { "map:1=10,2=20;rm:1", "do:pa:1=10", "done" },
    { "map:1=10,2=20;rm:1", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=10", "str", "{}" },
    { "new;p:1=10;rm2:1=10", "size", "0" },
    { "new;p:1=10;rm2:1=10", "mc", "0" },
    { "new;p:1=10;rm2:1=10", "empty", "true" },
    { "new;p:1=10;rm2:1=10", "hash", "0" },
    { "new;p:1=10;rm2:1=10", "eqself", "true" },
    { "new;p:1=10;rm2:1=10", "it", "" },
    { "new;p:1=10;rm2:1=10", "ks", "" },
    { "new;p:1=10;rm2:1=10", "vs", "" },
    { "new;p:1=10;rm2:1=10", "ek", "" },
    { "new;p:1=10;rm2:1=10", "ev", "" },
    { "new;p:1=10;rm2:1=10", "get:0", "~" },
    { "new;p:1=10;rm2:1=10", "ck:0", "false" },
    { "new;p:1=10;rm2:1=10", "get:1", "~" },
    { "new;p:1=10;rm2:1=10", "ck:1", "false" },
    { "new;p:1=10;rm2:1=10", "get:2", "~" },
    { "new;p:1=10;rm2:1=10", "ck:2", "false" },
    { "new;p:1=10;rm2:1=10", "get:3", "~" },
    { "new;p:1=10;rm2:1=10", "ck:3", "false" },
    { "new;p:1=10;rm2:1=10", "get:5", "~" },
    { "new;p:1=10;rm2:1=10", "ck:5", "false" },
    { "new;p:1=10;rm2:1=10", "get:9", "~" },
    { "new;p:1=10;rm2:1=10", "ck:9", "false" },
    { "new;p:1=10;rm2:1=10", "get:16", "~" },
    { "new;p:1=10;rm2:1=10", "ck:16", "false" },
    { "new;p:1=10;rm2:1=10", "get:17", "~" },
    { "new;p:1=10;rm2:1=10", "ck:17", "false" },
    { "new;p:1=10;rm2:1=10", "get:32", "~" },
    { "new;p:1=10;rm2:1=10", "ck:32", "false" },
    { "new;p:1=10;rm2:1=10", "get:33", "~" },
    { "new;p:1=10;rm2:1=10", "ck:33", "false" },
    { "new;p:1=10;rm2:1=10", "get:100", "~" },
    { "new;p:1=10;rm2:1=10", "ck:100", "false" },
    { "new;p:1=10;rm2:1=10", "get:-1", "~" },
    { "new;p:1=10;rm2:1=10", "ck:-1", "false" },
    { "new;p:1=10;rm2:1=10", "get:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=10", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=10", "cv:10", "false" },
    { "new;p:1=10;rm2:1=10", "cn:10", "false" },
    { "new;p:1=10;rm2:1=10", "cv:20", "false" },
    { "new;p:1=10;rm2:1=10", "cn:20", "false" },
    { "new;p:1=10;rm2:1=10", "cv:30", "false" },
    { "new;p:1=10;rm2:1=10", "cn:30", "false" },
    { "new;p:1=10;rm2:1=10", "cv:99", "false" },
    { "new;p:1=10;rm2:1=10", "cn:99", "false" },
    { "new;p:1=10;rm2:1=10", "cv:0", "false" },
    { "new;p:1=10;rm2:1=10", "cn:0", "false" },
    { "new;p:1=10;rm2:1=10", "cv:50", "false" },
    { "new;p:1=10;rm2:1=10", "cn:50", "false" },
    { "new;p:1=10;rm2:1=10", "cv:100", "false" },
    { "new;p:1=10;rm2:1=10", "cn:100", "false" },
    { "new;p:1=10;rm2:1=10", "cv:-1", "false" },
    { "new;p:1=10;rm2:1=10", "cn:-1", "false" },
    { "new;p:1=10;rm2:1=10", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=10", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=10", "do:p:1=10", "~" },
    { "new;p:1=10;rm2:1=10", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;rm2:1=10", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=10", "do:rm:1", "~" },
    { "new;p:1=10;rm2:1=10", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=10", "do:rm2:1=10", "false" },
    { "new;p:1=10;rm2:1=10", "do:rm2:1=99", "false" },
    { "new;p:1=10;rm2:1=10", "do:rm2:1=~", "false" },
    { "new;p:1=10;rm2:1=10", "do:pia:1=10", "~" },
    { "new;p:1=10;rm2:1=10", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=10", "do:rp:1=99", "~" },
    { "new;p:1=10;rm2:1=10", "do:rp:9=99", "~" },
    { "new;p:1=10;rm2:1=10", "do:rp3:1,10,99", "false" },
    { "new;p:1=10;rm2:1=10", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;rm2:1=10", "do:cl", "done" },
    { "new;p:1=10;rm2:1=10", "do:pa:1=10", "done" },
    { "new;p:1=10;rm2:1=10", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=99", "str", "{1=10}" },
    { "new;p:1=10;rm2:1=99", "size", "1" },
    { "new;p:1=10;rm2:1=99", "mc", "1" },
    { "new;p:1=10;rm2:1=99", "empty", "false" },
    { "new;p:1=10;rm2:1=99", "hash", "11" },
    { "new;p:1=10;rm2:1=99", "eqself", "true" },
    { "new;p:1=10;rm2:1=99", "it", "1=10" },
    { "new;p:1=10;rm2:1=99", "ks", "1" },
    { "new;p:1=10;rm2:1=99", "vs", "10" },
    { "new;p:1=10;rm2:1=99", "ek", "1" },
    { "new;p:1=10;rm2:1=99", "ev", "10" },
    { "new;p:1=10;rm2:1=99", "get:0", "~" },
    { "new;p:1=10;rm2:1=99", "ck:0", "false" },
    { "new;p:1=10;rm2:1=99", "get:1", "10" },
    { "new;p:1=10;rm2:1=99", "ck:1", "true" },
    { "new;p:1=10;rm2:1=99", "get:2", "~" },
    { "new;p:1=10;rm2:1=99", "ck:2", "false" },
    { "new;p:1=10;rm2:1=99", "get:3", "~" },
    { "new;p:1=10;rm2:1=99", "ck:3", "false" },
    { "new;p:1=10;rm2:1=99", "get:5", "~" },
    { "new;p:1=10;rm2:1=99", "ck:5", "false" },
    { "new;p:1=10;rm2:1=99", "get:9", "~" },
    { "new;p:1=10;rm2:1=99", "ck:9", "false" },
    { "new;p:1=10;rm2:1=99", "get:16", "~" },
    { "new;p:1=10;rm2:1=99", "ck:16", "false" },
    { "new;p:1=10;rm2:1=99", "get:17", "~" },
    { "new;p:1=10;rm2:1=99", "ck:17", "false" },
    { "new;p:1=10;rm2:1=99", "get:32", "~" },
    { "new;p:1=10;rm2:1=99", "ck:32", "false" },
    { "new;p:1=10;rm2:1=99", "get:33", "~" },
    { "new;p:1=10;rm2:1=99", "ck:33", "false" },
    { "new;p:1=10;rm2:1=99", "get:100", "~" },
    { "new;p:1=10;rm2:1=99", "ck:100", "false" },
    { "new;p:1=10;rm2:1=99", "get:-1", "~" },
    { "new;p:1=10;rm2:1=99", "ck:-1", "false" },
    { "new;p:1=10;rm2:1=99", "get:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=99", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=99", "cv:10", "true" },
    { "new;p:1=10;rm2:1=99", "cn:10", "true" },
    { "new;p:1=10;rm2:1=99", "cv:20", "false" },
    { "new;p:1=10;rm2:1=99", "cn:20", "false" },
    { "new;p:1=10;rm2:1=99", "cv:30", "false" },
    { "new;p:1=10;rm2:1=99", "cn:30", "false" },
    { "new;p:1=10;rm2:1=99", "cv:99", "false" },
    { "new;p:1=10;rm2:1=99", "cn:99", "false" },
    { "new;p:1=10;rm2:1=99", "cv:0", "false" },
    { "new;p:1=10;rm2:1=99", "cn:0", "false" },
    { "new;p:1=10;rm2:1=99", "cv:50", "false" },
    { "new;p:1=10;rm2:1=99", "cn:50", "false" },
    { "new;p:1=10;rm2:1=99", "cv:100", "false" },
    { "new;p:1=10;rm2:1=99", "cn:100", "false" },
    { "new;p:1=10;rm2:1=99", "cv:-1", "false" },
    { "new;p:1=10;rm2:1=99", "cn:-1", "false" },
    { "new;p:1=10;rm2:1=99", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=99", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=99", "do:p:1=10", "10" },
    { "new;p:1=10;rm2:1=99", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;rm2:1=99", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=99", "do:rm:1", "10" },
    { "new;p:1=10;rm2:1=99", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=99", "do:rm2:1=10", "true" },
    { "new;p:1=10;rm2:1=99", "do:rm2:1=99", "false" },
    { "new;p:1=10;rm2:1=99", "do:rm2:1=~", "false" },
    { "new;p:1=10;rm2:1=99", "do:pia:1=10", "10" },
    { "new;p:1=10;rm2:1=99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=99", "do:rp:1=99", "10" },
    { "new;p:1=10;rm2:1=99", "do:rp:9=99", "~" },
    { "new;p:1=10;rm2:1=99", "do:rp3:1,10,99", "true" },
    { "new;p:1=10;rm2:1=99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;rm2:1=99", "do:cl", "done" },
    { "new;p:1=10;rm2:1=99", "do:pa:1=10", "done" },
    { "new;p:1=10;rm2:1=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rm2:9=10", "str", "{1=10}" },
    { "new;p:1=10;rm2:9=10", "size", "1" },
    { "new;p:1=10;rm2:9=10", "mc", "1" },
    { "new;p:1=10;rm2:9=10", "empty", "false" },
    { "new;p:1=10;rm2:9=10", "hash", "11" },
    { "new;p:1=10;rm2:9=10", "eqself", "true" },
    { "new;p:1=10;rm2:9=10", "it", "1=10" },
    { "new;p:1=10;rm2:9=10", "ks", "1" },
    { "new;p:1=10;rm2:9=10", "vs", "10" },
    { "new;p:1=10;rm2:9=10", "ek", "1" },
    { "new;p:1=10;rm2:9=10", "ev", "10" },
    { "new;p:1=10;rm2:9=10", "get:0", "~" },
    { "new;p:1=10;rm2:9=10", "ck:0", "false" },
    { "new;p:1=10;rm2:9=10", "get:1", "10" },
    { "new;p:1=10;rm2:9=10", "ck:1", "true" },
    { "new;p:1=10;rm2:9=10", "get:2", "~" },
    { "new;p:1=10;rm2:9=10", "ck:2", "false" },
    { "new;p:1=10;rm2:9=10", "get:3", "~" },
    { "new;p:1=10;rm2:9=10", "ck:3", "false" },
    { "new;p:1=10;rm2:9=10", "get:5", "~" },
    { "new;p:1=10;rm2:9=10", "ck:5", "false" },
    { "new;p:1=10;rm2:9=10", "get:9", "~" },
    { "new;p:1=10;rm2:9=10", "ck:9", "false" },
    { "new;p:1=10;rm2:9=10", "get:16", "~" },
    { "new;p:1=10;rm2:9=10", "ck:16", "false" },
    { "new;p:1=10;rm2:9=10", "get:17", "~" },
    { "new;p:1=10;rm2:9=10", "ck:17", "false" },
    { "new;p:1=10;rm2:9=10", "get:32", "~" },
    { "new;p:1=10;rm2:9=10", "ck:32", "false" },
    { "new;p:1=10;rm2:9=10", "get:33", "~" },
    { "new;p:1=10;rm2:9=10", "ck:33", "false" },
    { "new;p:1=10;rm2:9=10", "get:100", "~" },
    { "new;p:1=10;rm2:9=10", "ck:100", "false" },
    { "new;p:1=10;rm2:9=10", "get:-1", "~" },
    { "new;p:1=10;rm2:9=10", "ck:-1", "false" },
    { "new;p:1=10;rm2:9=10", "get:~", "!NullPointerException" },
    { "new;p:1=10;rm2:9=10", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rm2:9=10", "cv:10", "true" },
    { "new;p:1=10;rm2:9=10", "cn:10", "true" },
    { "new;p:1=10;rm2:9=10", "cv:20", "false" },
    { "new;p:1=10;rm2:9=10", "cn:20", "false" },
    { "new;p:1=10;rm2:9=10", "cv:30", "false" },
    { "new;p:1=10;rm2:9=10", "cn:30", "false" },
    { "new;p:1=10;rm2:9=10", "cv:99", "false" },
    { "new;p:1=10;rm2:9=10", "cn:99", "false" },
    { "new;p:1=10;rm2:9=10", "cv:0", "false" },
    { "new;p:1=10;rm2:9=10", "cn:0", "false" },
    { "new;p:1=10;rm2:9=10", "cv:50", "false" },
    { "new;p:1=10;rm2:9=10", "cn:50", "false" },
    { "new;p:1=10;rm2:9=10", "cv:100", "false" },
    { "new;p:1=10;rm2:9=10", "cn:100", "false" },
    { "new;p:1=10;rm2:9=10", "cv:-1", "false" },
    { "new;p:1=10;rm2:9=10", "cn:-1", "false" },
    { "new;p:1=10;rm2:9=10", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rm2:9=10", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rm2:9=10", "do:p:1=10", "10" },
    { "new;p:1=10;rm2:9=10", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;rm2:9=10", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;rm2:9=10", "do:rm:1", "10" },
    { "new;p:1=10;rm2:9=10", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;rm2:9=10", "do:rm2:1=10", "true" },
    { "new;p:1=10;rm2:9=10", "do:rm2:1=99", "false" },
    { "new;p:1=10;rm2:9=10", "do:rm2:1=~", "false" },
    { "new;p:1=10;rm2:9=10", "do:pia:1=10", "10" },
    { "new;p:1=10;rm2:9=10", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;rm2:9=10", "do:rp:1=99", "10" },
    { "new;p:1=10;rm2:9=10", "do:rp:9=99", "~" },
    { "new;p:1=10;rm2:9=10", "do:rp3:1,10,99", "true" },
    { "new;p:1=10;rm2:9=10", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;rm2:9=10", "do:cl", "done" },
    { "new;p:1=10;rm2:9=10", "do:pa:1=10", "done" },
    { "new;p:1=10;rm2:9=10", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=~", "str", "{1=10}" },
    { "new;p:1=10;rm2:1=~", "size", "1" },
    { "new;p:1=10;rm2:1=~", "mc", "1" },
    { "new;p:1=10;rm2:1=~", "empty", "false" },
    { "new;p:1=10;rm2:1=~", "hash", "11" },
    { "new;p:1=10;rm2:1=~", "eqself", "true" },
    { "new;p:1=10;rm2:1=~", "it", "1=10" },
    { "new;p:1=10;rm2:1=~", "ks", "1" },
    { "new;p:1=10;rm2:1=~", "vs", "10" },
    { "new;p:1=10;rm2:1=~", "ek", "1" },
    { "new;p:1=10;rm2:1=~", "ev", "10" },
    { "new;p:1=10;rm2:1=~", "get:0", "~" },
    { "new;p:1=10;rm2:1=~", "ck:0", "false" },
    { "new;p:1=10;rm2:1=~", "get:1", "10" },
    { "new;p:1=10;rm2:1=~", "ck:1", "true" },
    { "new;p:1=10;rm2:1=~", "get:2", "~" },
    { "new;p:1=10;rm2:1=~", "ck:2", "false" },
    { "new;p:1=10;rm2:1=~", "get:3", "~" },
    { "new;p:1=10;rm2:1=~", "ck:3", "false" },
    { "new;p:1=10;rm2:1=~", "get:5", "~" },
    { "new;p:1=10;rm2:1=~", "ck:5", "false" },
    { "new;p:1=10;rm2:1=~", "get:9", "~" },
    { "new;p:1=10;rm2:1=~", "ck:9", "false" },
    { "new;p:1=10;rm2:1=~", "get:16", "~" },
    { "new;p:1=10;rm2:1=~", "ck:16", "false" },
    { "new;p:1=10;rm2:1=~", "get:17", "~" },
    { "new;p:1=10;rm2:1=~", "ck:17", "false" },
    { "new;p:1=10;rm2:1=~", "get:32", "~" },
    { "new;p:1=10;rm2:1=~", "ck:32", "false" },
    { "new;p:1=10;rm2:1=~", "get:33", "~" },
    { "new;p:1=10;rm2:1=~", "ck:33", "false" },
    { "new;p:1=10;rm2:1=~", "get:100", "~" },
    { "new;p:1=10;rm2:1=~", "ck:100", "false" },
    { "new;p:1=10;rm2:1=~", "get:-1", "~" },
    { "new;p:1=10;rm2:1=~", "ck:-1", "false" },
    { "new;p:1=10;rm2:1=~", "get:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=~", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=~", "cv:10", "true" },
    { "new;p:1=10;rm2:1=~", "cn:10", "true" },
    { "new;p:1=10;rm2:1=~", "cv:20", "false" },
    { "new;p:1=10;rm2:1=~", "cn:20", "false" },
    { "new;p:1=10;rm2:1=~", "cv:30", "false" },
    { "new;p:1=10;rm2:1=~", "cn:30", "false" },
    { "new;p:1=10;rm2:1=~", "cv:99", "false" },
    { "new;p:1=10;rm2:1=~", "cn:99", "false" },
    { "new;p:1=10;rm2:1=~", "cv:0", "false" },
    { "new;p:1=10;rm2:1=~", "cn:0", "false" },
    { "new;p:1=10;rm2:1=~", "cv:50", "false" },
    { "new;p:1=10;rm2:1=~", "cn:50", "false" },
    { "new;p:1=10;rm2:1=~", "cv:100", "false" },
    { "new;p:1=10;rm2:1=~", "cn:100", "false" },
    { "new;p:1=10;rm2:1=~", "cv:-1", "false" },
    { "new;p:1=10;rm2:1=~", "cn:-1", "false" },
    { "new;p:1=10;rm2:1=~", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=~", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=~", "do:p:1=10", "10" },
    { "new;p:1=10;rm2:1=~", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;rm2:1=~", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=~", "do:rm:1", "10" },
    { "new;p:1=10;rm2:1=~", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=~", "do:rm2:1=10", "true" },
    { "new;p:1=10;rm2:1=~", "do:rm2:1=99", "false" },
    { "new;p:1=10;rm2:1=~", "do:rm2:1=~", "false" },
    { "new;p:1=10;rm2:1=~", "do:pia:1=10", "10" },
    { "new;p:1=10;rm2:1=~", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;rm2:1=~", "do:rp:1=99", "10" },
    { "new;p:1=10;rm2:1=~", "do:rp:9=99", "~" },
    { "new;p:1=10;rm2:1=~", "do:rp3:1,10,99", "true" },
    { "new;p:1=10;rm2:1=~", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;rm2:1=~", "do:cl", "done" },
    { "new;p:1=10;rm2:1=~", "do:pa:1=10", "done" },
    { "new;p:1=10;rm2:1=~", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "str", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "size", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "mc", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "empty", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "hash", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "eqself", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "it", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ks", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "vs", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ek", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ev", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:0", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:0", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:1", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:1", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:2", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:2", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:3", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:3", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:5", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:5", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:9", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:9", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:16", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:16", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:17", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:17", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:32", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:32", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:33", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:33", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:100", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:100", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:-1", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:-1", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "get:~", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cv:10", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cn:10", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cv:20", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cn:20", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cv:30", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cn:30", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cv:99", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cn:99", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cv:0", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cn:0", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cv:50", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cn:50", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cv:100", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cn:100", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cv:-1", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cn:-1", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rm2:~=10", "cn:~", "!NullPointerException" },
    { "new;p:1=10;pia:1=99", "str", "{1=10}" },
    { "new;p:1=10;pia:1=99", "size", "1" },
    { "new;p:1=10;pia:1=99", "mc", "1" },
    { "new;p:1=10;pia:1=99", "empty", "false" },
    { "new;p:1=10;pia:1=99", "hash", "11" },
    { "new;p:1=10;pia:1=99", "eqself", "true" },
    { "new;p:1=10;pia:1=99", "it", "1=10" },
    { "new;p:1=10;pia:1=99", "ks", "1" },
    { "new;p:1=10;pia:1=99", "vs", "10" },
    { "new;p:1=10;pia:1=99", "ek", "1" },
    { "new;p:1=10;pia:1=99", "ev", "10" },
    { "new;p:1=10;pia:1=99", "get:0", "~" },
    { "new;p:1=10;pia:1=99", "ck:0", "false" },
    { "new;p:1=10;pia:1=99", "get:1", "10" },
    { "new;p:1=10;pia:1=99", "ck:1", "true" },
    { "new;p:1=10;pia:1=99", "get:2", "~" },
    { "new;p:1=10;pia:1=99", "ck:2", "false" },
    { "new;p:1=10;pia:1=99", "get:3", "~" },
    { "new;p:1=10;pia:1=99", "ck:3", "false" },
    { "new;p:1=10;pia:1=99", "get:5", "~" },
    { "new;p:1=10;pia:1=99", "ck:5", "false" },
    { "new;p:1=10;pia:1=99", "get:9", "~" },
    { "new;p:1=10;pia:1=99", "ck:9", "false" },
    { "new;p:1=10;pia:1=99", "get:16", "~" },
    { "new;p:1=10;pia:1=99", "ck:16", "false" },
    { "new;p:1=10;pia:1=99", "get:17", "~" },
    { "new;p:1=10;pia:1=99", "ck:17", "false" },
    { "new;p:1=10;pia:1=99", "get:32", "~" },
    { "new;p:1=10;pia:1=99", "ck:32", "false" },
    { "new;p:1=10;pia:1=99", "get:33", "~" },
    { "new;p:1=10;pia:1=99", "ck:33", "false" },
    { "new;p:1=10;pia:1=99", "get:100", "~" },
    { "new;p:1=10;pia:1=99", "ck:100", "false" },
    { "new;p:1=10;pia:1=99", "get:-1", "~" },
    { "new;p:1=10;pia:1=99", "ck:-1", "false" },
    { "new;p:1=10;pia:1=99", "get:~", "!NullPointerException" },
    { "new;p:1=10;pia:1=99", "ck:~", "!NullPointerException" },
    { "new;p:1=10;pia:1=99", "cv:10", "true" },
    { "new;p:1=10;pia:1=99", "cn:10", "true" },
    { "new;p:1=10;pia:1=99", "cv:20", "false" },
    { "new;p:1=10;pia:1=99", "cn:20", "false" },
    { "new;p:1=10;pia:1=99", "cv:30", "false" },
    { "new;p:1=10;pia:1=99", "cn:30", "false" },
    { "new;p:1=10;pia:1=99", "cv:99", "false" },
    { "new;p:1=10;pia:1=99", "cn:99", "false" },
    { "new;p:1=10;pia:1=99", "cv:0", "false" },
    { "new;p:1=10;pia:1=99", "cn:0", "false" },
    { "new;p:1=10;pia:1=99", "cv:50", "false" },
    { "new;p:1=10;pia:1=99", "cn:50", "false" },
    { "new;p:1=10;pia:1=99", "cv:100", "false" },
    { "new;p:1=10;pia:1=99", "cn:100", "false" },
    { "new;p:1=10;pia:1=99", "cv:-1", "false" },
    { "new;p:1=10;pia:1=99", "cn:-1", "false" },
    { "new;p:1=10;pia:1=99", "cv:~", "!NullPointerException" },
    { "new;p:1=10;pia:1=99", "cn:~", "!NullPointerException" },
    { "new;p:1=10;pia:1=99", "do:p:1=10", "10" },
    { "new;p:1=10;pia:1=99", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;pia:1=99", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;pia:1=99", "do:rm:1", "10" },
    { "new;p:1=10;pia:1=99", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;pia:1=99", "do:rm2:1=10", "true" },
    { "new;p:1=10;pia:1=99", "do:rm2:1=99", "false" },
    { "new;p:1=10;pia:1=99", "do:rm2:1=~", "false" },
    { "new;p:1=10;pia:1=99", "do:pia:1=10", "10" },
    { "new;p:1=10;pia:1=99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;pia:1=99", "do:rp:1=99", "10" },
    { "new;p:1=10;pia:1=99", "do:rp:9=99", "~" },
    { "new;p:1=10;pia:1=99", "do:rp3:1,10,99", "true" },
    { "new;p:1=10;pia:1=99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;pia:1=99", "do:cl", "done" },
    { "new;p:1=10;pia:1=99", "do:pa:1=10", "done" },
    { "new;p:1=10;pia:1=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;pia:2=20", "str", "{1=10, 2=20}" },
    { "new;p:1=10;pia:2=20", "size", "2" },
    { "new;p:1=10;pia:2=20", "mc", "2" },
    { "new;p:1=10;pia:2=20", "empty", "false" },
    { "new;p:1=10;pia:2=20", "hash", "33" },
    { "new;p:1=10;pia:2=20", "eqself", "true" },
    { "new;p:1=10;pia:2=20", "it", "1=10,2=20" },
    { "new;p:1=10;pia:2=20", "ks", "1,2" },
    { "new;p:1=10;pia:2=20", "vs", "10,20" },
    { "new;p:1=10;pia:2=20", "ek", "1,2" },
    { "new;p:1=10;pia:2=20", "ev", "10,20" },
    { "new;p:1=10;pia:2=20", "get:0", "~" },
    { "new;p:1=10;pia:2=20", "ck:0", "false" },
    { "new;p:1=10;pia:2=20", "get:1", "10" },
    { "new;p:1=10;pia:2=20", "ck:1", "true" },
    { "new;p:1=10;pia:2=20", "get:2", "20" },
    { "new;p:1=10;pia:2=20", "ck:2", "true" },
    { "new;p:1=10;pia:2=20", "get:3", "~" },
    { "new;p:1=10;pia:2=20", "ck:3", "false" },
    { "new;p:1=10;pia:2=20", "get:5", "~" },
    { "new;p:1=10;pia:2=20", "ck:5", "false" },
    { "new;p:1=10;pia:2=20", "get:9", "~" },
    { "new;p:1=10;pia:2=20", "ck:9", "false" },
    { "new;p:1=10;pia:2=20", "get:16", "~" },
    { "new;p:1=10;pia:2=20", "ck:16", "false" },
    { "new;p:1=10;pia:2=20", "get:17", "~" },
    { "new;p:1=10;pia:2=20", "ck:17", "false" },
    { "new;p:1=10;pia:2=20", "get:32", "~" },
    { "new;p:1=10;pia:2=20", "ck:32", "false" },
    { "new;p:1=10;pia:2=20", "get:33", "~" },
    { "new;p:1=10;pia:2=20", "ck:33", "false" },
    { "new;p:1=10;pia:2=20", "get:100", "~" },
    { "new;p:1=10;pia:2=20", "ck:100", "false" },
    { "new;p:1=10;pia:2=20", "get:-1", "~" },
    { "new;p:1=10;pia:2=20", "ck:-1", "false" },
    { "new;p:1=10;pia:2=20", "get:~", "!NullPointerException" },
    { "new;p:1=10;pia:2=20", "ck:~", "!NullPointerException" },
    { "new;p:1=10;pia:2=20", "cv:10", "true" },
    { "new;p:1=10;pia:2=20", "cn:10", "true" },
    { "new;p:1=10;pia:2=20", "cv:20", "true" },
    { "new;p:1=10;pia:2=20", "cn:20", "true" },
    { "new;p:1=10;pia:2=20", "cv:30", "false" },
    { "new;p:1=10;pia:2=20", "cn:30", "false" },
    { "new;p:1=10;pia:2=20", "cv:99", "false" },
    { "new;p:1=10;pia:2=20", "cn:99", "false" },
    { "new;p:1=10;pia:2=20", "cv:0", "false" },
    { "new;p:1=10;pia:2=20", "cn:0", "false" },
    { "new;p:1=10;pia:2=20", "cv:50", "false" },
    { "new;p:1=10;pia:2=20", "cn:50", "false" },
    { "new;p:1=10;pia:2=20", "cv:100", "false" },
    { "new;p:1=10;pia:2=20", "cn:100", "false" },
    { "new;p:1=10;pia:2=20", "cv:-1", "false" },
    { "new;p:1=10;pia:2=20", "cn:-1", "false" },
    { "new;p:1=10;pia:2=20", "cv:~", "!NullPointerException" },
    { "new;p:1=10;pia:2=20", "cn:~", "!NullPointerException" },
    { "new;p:1=10;pia:2=20", "do:p:1=10", "10" },
    { "new;p:1=10;pia:2=20", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;pia:2=20", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;pia:2=20", "do:rm:1", "10" },
    { "new;p:1=10;pia:2=20", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;pia:2=20", "do:rm2:1=10", "true" },
    { "new;p:1=10;pia:2=20", "do:rm2:1=99", "false" },
    { "new;p:1=10;pia:2=20", "do:rm2:1=~", "false" },
    { "new;p:1=10;pia:2=20", "do:pia:1=10", "10" },
    { "new;p:1=10;pia:2=20", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;pia:2=20", "do:rp:1=99", "10" },
    { "new;p:1=10;pia:2=20", "do:rp:9=99", "~" },
    { "new;p:1=10;pia:2=20", "do:rp3:1,10,99", "true" },
    { "new;p:1=10;pia:2=20", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;pia:2=20", "do:cl", "done" },
    { "new;p:1=10;pia:2=20", "do:pa:1=10", "done" },
    { "new;p:1=10;pia:2=20", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "str", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "size", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "mc", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "empty", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "hash", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "eqself", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "it", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ks", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "vs", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ek", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ev", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:0", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:0", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:1", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:1", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:2", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:2", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:3", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:3", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:5", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:5", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:9", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:9", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:16", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:16", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:17", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:17", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:32", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:32", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:33", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:33", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:100", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:100", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:-1", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:-1", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "get:~", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "ck:~", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cv:10", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cn:10", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cv:20", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cn:20", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cv:30", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cn:30", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cv:99", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cn:99", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cv:0", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cn:0", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cv:50", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cn:50", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cv:100", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cn:100", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cv:-1", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cn:-1", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cv:~", "!NullPointerException" },
    { "new;p:1=10;pia:~=99", "cn:~", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "str", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "size", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "mc", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "empty", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "hash", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "eqself", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "it", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ks", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "vs", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ek", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ev", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:0", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:0", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:1", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:1", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:2", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:2", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:3", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:3", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:5", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:5", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:9", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:9", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:16", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:16", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:17", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:17", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:32", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:32", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:33", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:33", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:100", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:100", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:-1", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:-1", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "get:~", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "ck:~", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cv:10", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cn:10", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cv:20", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cn:20", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cv:30", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cn:30", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cv:99", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cn:99", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cv:0", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cn:0", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cv:50", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cn:50", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cv:100", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cn:100", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cv:-1", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cn:-1", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cv:~", "!NullPointerException" },
    { "new;p:1=10;pia:2=~", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rp:1=99", "str", "{1=99}" },
    { "new;p:1=10;rp:1=99", "size", "1" },
    { "new;p:1=10;rp:1=99", "mc", "1" },
    { "new;p:1=10;rp:1=99", "empty", "false" },
    { "new;p:1=10;rp:1=99", "hash", "98" },
    { "new;p:1=10;rp:1=99", "eqself", "true" },
    { "new;p:1=10;rp:1=99", "it", "1=99" },
    { "new;p:1=10;rp:1=99", "ks", "1" },
    { "new;p:1=10;rp:1=99", "vs", "99" },
    { "new;p:1=10;rp:1=99", "ek", "1" },
    { "new;p:1=10;rp:1=99", "ev", "99" },
    { "new;p:1=10;rp:1=99", "get:0", "~" },
    { "new;p:1=10;rp:1=99", "ck:0", "false" },
    { "new;p:1=10;rp:1=99", "get:1", "99" },
    { "new;p:1=10;rp:1=99", "ck:1", "true" },
    { "new;p:1=10;rp:1=99", "get:2", "~" },
    { "new;p:1=10;rp:1=99", "ck:2", "false" },
    { "new;p:1=10;rp:1=99", "get:3", "~" },
    { "new;p:1=10;rp:1=99", "ck:3", "false" },
    { "new;p:1=10;rp:1=99", "get:5", "~" },
    { "new;p:1=10;rp:1=99", "ck:5", "false" },
    { "new;p:1=10;rp:1=99", "get:9", "~" },
    { "new;p:1=10;rp:1=99", "ck:9", "false" },
    { "new;p:1=10;rp:1=99", "get:16", "~" },
    { "new;p:1=10;rp:1=99", "ck:16", "false" },
    { "new;p:1=10;rp:1=99", "get:17", "~" },
    { "new;p:1=10;rp:1=99", "ck:17", "false" },
    { "new;p:1=10;rp:1=99", "get:32", "~" },
    { "new;p:1=10;rp:1=99", "ck:32", "false" },
    { "new;p:1=10;rp:1=99", "get:33", "~" },
    { "new;p:1=10;rp:1=99", "ck:33", "false" },
    { "new;p:1=10;rp:1=99", "get:100", "~" },
    { "new;p:1=10;rp:1=99", "ck:100", "false" },
    { "new;p:1=10;rp:1=99", "get:-1", "~" },
    { "new;p:1=10;rp:1=99", "ck:-1", "false" },
    { "new;p:1=10;rp:1=99", "get:~", "!NullPointerException" },
    { "new;p:1=10;rp:1=99", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rp:1=99", "cv:10", "false" },
    { "new;p:1=10;rp:1=99", "cn:10", "false" },
    { "new;p:1=10;rp:1=99", "cv:20", "false" },
    { "new;p:1=10;rp:1=99", "cn:20", "false" },
    { "new;p:1=10;rp:1=99", "cv:30", "false" },
    { "new;p:1=10;rp:1=99", "cn:30", "false" },
    { "new;p:1=10;rp:1=99", "cv:99", "true" },
    { "new;p:1=10;rp:1=99", "cn:99", "true" },
    { "new;p:1=10;rp:1=99", "cv:0", "false" },
    { "new;p:1=10;rp:1=99", "cn:0", "false" },
    { "new;p:1=10;rp:1=99", "cv:50", "false" },
    { "new;p:1=10;rp:1=99", "cn:50", "false" },
    { "new;p:1=10;rp:1=99", "cv:100", "false" },
    { "new;p:1=10;rp:1=99", "cn:100", "false" },
    { "new;p:1=10;rp:1=99", "cv:-1", "false" },
    { "new;p:1=10;rp:1=99", "cn:-1", "false" },
    { "new;p:1=10;rp:1=99", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rp:1=99", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rp:1=99", "do:p:1=10", "99" },
    { "new;p:1=10;rp:1=99", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;rp:1=99", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;rp:1=99", "do:rm:1", "99" },
    { "new;p:1=10;rp:1=99", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;rp:1=99", "do:rm2:1=10", "false" },
    { "new;p:1=10;rp:1=99", "do:rm2:1=99", "true" },
    { "new;p:1=10;rp:1=99", "do:rm2:1=~", "false" },
    { "new;p:1=10;rp:1=99", "do:pia:1=10", "99" },
    { "new;p:1=10;rp:1=99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;rp:1=99", "do:rp:1=99", "99" },
    { "new;p:1=10;rp:1=99", "do:rp:9=99", "~" },
    { "new;p:1=10;rp:1=99", "do:rp3:1,10,99", "false" },
    { "new;p:1=10;rp:1=99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;rp:1=99", "do:cl", "done" },
    { "new;p:1=10;rp:1=99", "do:pa:1=10", "done" },
    { "new;p:1=10;rp:1=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rp:9=99", "str", "{1=10}" },
    { "new;p:1=10;rp:9=99", "size", "1" },
    { "new;p:1=10;rp:9=99", "mc", "1" },
    { "new;p:1=10;rp:9=99", "empty", "false" },
    { "new;p:1=10;rp:9=99", "hash", "11" },
    { "new;p:1=10;rp:9=99", "eqself", "true" },
    { "new;p:1=10;rp:9=99", "it", "1=10" },
    { "new;p:1=10;rp:9=99", "ks", "1" },
    { "new;p:1=10;rp:9=99", "vs", "10" },
    { "new;p:1=10;rp:9=99", "ek", "1" },
    { "new;p:1=10;rp:9=99", "ev", "10" },
    { "new;p:1=10;rp:9=99", "get:0", "~" },
    { "new;p:1=10;rp:9=99", "ck:0", "false" },
    { "new;p:1=10;rp:9=99", "get:1", "10" },
    { "new;p:1=10;rp:9=99", "ck:1", "true" },
    { "new;p:1=10;rp:9=99", "get:2", "~" },
    { "new;p:1=10;rp:9=99", "ck:2", "false" },
    { "new;p:1=10;rp:9=99", "get:3", "~" },
    { "new;p:1=10;rp:9=99", "ck:3", "false" },
    { "new;p:1=10;rp:9=99", "get:5", "~" },
    { "new;p:1=10;rp:9=99", "ck:5", "false" },
    { "new;p:1=10;rp:9=99", "get:9", "~" },
    { "new;p:1=10;rp:9=99", "ck:9", "false" },
    { "new;p:1=10;rp:9=99", "get:16", "~" },
    { "new;p:1=10;rp:9=99", "ck:16", "false" },
    { "new;p:1=10;rp:9=99", "get:17", "~" },
    { "new;p:1=10;rp:9=99", "ck:17", "false" },
    { "new;p:1=10;rp:9=99", "get:32", "~" },
    { "new;p:1=10;rp:9=99", "ck:32", "false" },
    { "new;p:1=10;rp:9=99", "get:33", "~" },
    { "new;p:1=10;rp:9=99", "ck:33", "false" },
    { "new;p:1=10;rp:9=99", "get:100", "~" },
    { "new;p:1=10;rp:9=99", "ck:100", "false" },
    { "new;p:1=10;rp:9=99", "get:-1", "~" },
    { "new;p:1=10;rp:9=99", "ck:-1", "false" },
    { "new;p:1=10;rp:9=99", "get:~", "!NullPointerException" },
    { "new;p:1=10;rp:9=99", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rp:9=99", "cv:10", "true" },
    { "new;p:1=10;rp:9=99", "cn:10", "true" },
    { "new;p:1=10;rp:9=99", "cv:20", "false" },
    { "new;p:1=10;rp:9=99", "cn:20", "false" },
    { "new;p:1=10;rp:9=99", "cv:30", "false" },
    { "new;p:1=10;rp:9=99", "cn:30", "false" },
    { "new;p:1=10;rp:9=99", "cv:99", "false" },
    { "new;p:1=10;rp:9=99", "cn:99", "false" },
    { "new;p:1=10;rp:9=99", "cv:0", "false" },
    { "new;p:1=10;rp:9=99", "cn:0", "false" },
    { "new;p:1=10;rp:9=99", "cv:50", "false" },
    { "new;p:1=10;rp:9=99", "cn:50", "false" },
    { "new;p:1=10;rp:9=99", "cv:100", "false" },
    { "new;p:1=10;rp:9=99", "cn:100", "false" },
    { "new;p:1=10;rp:9=99", "cv:-1", "false" },
    { "new;p:1=10;rp:9=99", "cn:-1", "false" },
    { "new;p:1=10;rp:9=99", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rp:9=99", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rp:9=99", "do:p:1=10", "10" },
    { "new;p:1=10;rp:9=99", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;rp:9=99", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;rp:9=99", "do:rm:1", "10" },
    { "new;p:1=10;rp:9=99", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;rp:9=99", "do:rm2:1=10", "true" },
    { "new;p:1=10;rp:9=99", "do:rm2:1=99", "false" },
    { "new;p:1=10;rp:9=99", "do:rm2:1=~", "false" },
    { "new;p:1=10;rp:9=99", "do:pia:1=10", "10" },
    { "new;p:1=10;rp:9=99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;rp:9=99", "do:rp:1=99", "10" },
    { "new;p:1=10;rp:9=99", "do:rp:9=99", "~" },
    { "new;p:1=10;rp:9=99", "do:rp3:1,10,99", "true" },
    { "new;p:1=10;rp:9=99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;rp:9=99", "do:cl", "done" },
    { "new;p:1=10;rp:9=99", "do:pa:1=10", "done" },
    { "new;p:1=10;rp:9=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "str", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "size", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "mc", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "empty", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "hash", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "eqself", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "it", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ks", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "vs", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ek", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ev", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:0", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:0", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:1", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:1", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:2", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:2", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:3", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:3", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:5", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:5", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:9", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:9", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:16", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:16", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:17", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:17", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:32", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:32", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:33", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:33", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:100", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:100", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:-1", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:-1", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "get:~", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cv:10", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cn:10", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cv:20", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cn:20", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cv:30", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cn:30", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cv:99", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cn:99", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cv:0", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cn:0", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cv:50", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cn:50", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cv:100", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cn:100", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cv:-1", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cn:-1", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rp:~=99", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "str", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "size", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "mc", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "empty", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "hash", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "eqself", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "it", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ks", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "vs", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ek", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ev", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:0", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:0", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:1", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:1", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:2", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:2", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:3", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:3", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:5", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:5", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:9", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:9", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:16", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:16", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:17", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:17", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:32", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:32", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:33", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:33", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:100", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:100", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:-1", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:-1", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "get:~", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cv:10", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cn:10", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cv:20", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cn:20", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cv:30", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cn:30", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cv:99", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cn:99", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cv:0", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cn:0", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cv:50", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cn:50", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cv:100", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cn:100", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cv:-1", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cn:-1", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rp:1=~", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,99", "str", "{1=99}" },
    { "new;p:1=10;rp3:1,10,99", "size", "1" },
    { "new;p:1=10;rp3:1,10,99", "mc", "1" },
    { "new;p:1=10;rp3:1,10,99", "empty", "false" },
    { "new;p:1=10;rp3:1,10,99", "hash", "98" },
    { "new;p:1=10;rp3:1,10,99", "eqself", "true" },
    { "new;p:1=10;rp3:1,10,99", "it", "1=99" },
    { "new;p:1=10;rp3:1,10,99", "ks", "1" },
    { "new;p:1=10;rp3:1,10,99", "vs", "99" },
    { "new;p:1=10;rp3:1,10,99", "ek", "1" },
    { "new;p:1=10;rp3:1,10,99", "ev", "99" },
    { "new;p:1=10;rp3:1,10,99", "get:0", "~" },
    { "new;p:1=10;rp3:1,10,99", "ck:0", "false" },
    { "new;p:1=10;rp3:1,10,99", "get:1", "99" },
    { "new;p:1=10;rp3:1,10,99", "ck:1", "true" },
    { "new;p:1=10;rp3:1,10,99", "get:2", "~" },
    { "new;p:1=10;rp3:1,10,99", "ck:2", "false" },
    { "new;p:1=10;rp3:1,10,99", "get:3", "~" },
    { "new;p:1=10;rp3:1,10,99", "ck:3", "false" },
    { "new;p:1=10;rp3:1,10,99", "get:5", "~" },
    { "new;p:1=10;rp3:1,10,99", "ck:5", "false" },
    { "new;p:1=10;rp3:1,10,99", "get:9", "~" },
    { "new;p:1=10;rp3:1,10,99", "ck:9", "false" },
    { "new;p:1=10;rp3:1,10,99", "get:16", "~" },
    { "new;p:1=10;rp3:1,10,99", "ck:16", "false" },
    { "new;p:1=10;rp3:1,10,99", "get:17", "~" },
    { "new;p:1=10;rp3:1,10,99", "ck:17", "false" },
    { "new;p:1=10;rp3:1,10,99", "get:32", "~" },
    { "new;p:1=10;rp3:1,10,99", "ck:32", "false" },
    { "new;p:1=10;rp3:1,10,99", "get:33", "~" },
    { "new;p:1=10;rp3:1,10,99", "ck:33", "false" },
    { "new;p:1=10;rp3:1,10,99", "get:100", "~" },
    { "new;p:1=10;rp3:1,10,99", "ck:100", "false" },
    { "new;p:1=10;rp3:1,10,99", "get:-1", "~" },
    { "new;p:1=10;rp3:1,10,99", "ck:-1", "false" },
    { "new;p:1=10;rp3:1,10,99", "get:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,99", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,99", "cv:10", "false" },
    { "new;p:1=10;rp3:1,10,99", "cn:10", "false" },
    { "new;p:1=10;rp3:1,10,99", "cv:20", "false" },
    { "new;p:1=10;rp3:1,10,99", "cn:20", "false" },
    { "new;p:1=10;rp3:1,10,99", "cv:30", "false" },
    { "new;p:1=10;rp3:1,10,99", "cn:30", "false" },
    { "new;p:1=10;rp3:1,10,99", "cv:99", "true" },
    { "new;p:1=10;rp3:1,10,99", "cn:99", "true" },
    { "new;p:1=10;rp3:1,10,99", "cv:0", "false" },
    { "new;p:1=10;rp3:1,10,99", "cn:0", "false" },
    { "new;p:1=10;rp3:1,10,99", "cv:50", "false" },
    { "new;p:1=10;rp3:1,10,99", "cn:50", "false" },
    { "new;p:1=10;rp3:1,10,99", "cv:100", "false" },
    { "new;p:1=10;rp3:1,10,99", "cn:100", "false" },
    { "new;p:1=10;rp3:1,10,99", "cv:-1", "false" },
    { "new;p:1=10;rp3:1,10,99", "cn:-1", "false" },
    { "new;p:1=10;rp3:1,10,99", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,99", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,99", "do:p:1=10", "99" },
    { "new;p:1=10;rp3:1,10,99", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,99", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,99", "do:rm:1", "99" },
    { "new;p:1=10;rp3:1,10,99", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,99", "do:rm2:1=10", "false" },
    { "new;p:1=10;rp3:1,10,99", "do:rm2:1=99", "true" },
    { "new;p:1=10;rp3:1,10,99", "do:rm2:1=~", "false" },
    { "new;p:1=10;rp3:1,10,99", "do:pia:1=10", "99" },
    { "new;p:1=10;rp3:1,10,99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,99", "do:rp:1=99", "99" },
    { "new;p:1=10;rp3:1,10,99", "do:rp:9=99", "~" },
    { "new;p:1=10;rp3:1,10,99", "do:rp3:1,10,99", "false" },
    { "new;p:1=10;rp3:1,10,99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,99", "do:cl", "done" },
    { "new;p:1=10;rp3:1,10,99", "do:pa:1=10", "done" },
    { "new;p:1=10;rp3:1,10,99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,99,77", "str", "{1=10}" },
    { "new;p:1=10;rp3:1,99,77", "size", "1" },
    { "new;p:1=10;rp3:1,99,77", "mc", "1" },
    { "new;p:1=10;rp3:1,99,77", "empty", "false" },
    { "new;p:1=10;rp3:1,99,77", "hash", "11" },
    { "new;p:1=10;rp3:1,99,77", "eqself", "true" },
    { "new;p:1=10;rp3:1,99,77", "it", "1=10" },
    { "new;p:1=10;rp3:1,99,77", "ks", "1" },
    { "new;p:1=10;rp3:1,99,77", "vs", "10" },
    { "new;p:1=10;rp3:1,99,77", "ek", "1" },
    { "new;p:1=10;rp3:1,99,77", "ev", "10" },
    { "new;p:1=10;rp3:1,99,77", "get:0", "~" },
    { "new;p:1=10;rp3:1,99,77", "ck:0", "false" },
    { "new;p:1=10;rp3:1,99,77", "get:1", "10" },
    { "new;p:1=10;rp3:1,99,77", "ck:1", "true" },
    { "new;p:1=10;rp3:1,99,77", "get:2", "~" },
    { "new;p:1=10;rp3:1,99,77", "ck:2", "false" },
    { "new;p:1=10;rp3:1,99,77", "get:3", "~" },
    { "new;p:1=10;rp3:1,99,77", "ck:3", "false" },
    { "new;p:1=10;rp3:1,99,77", "get:5", "~" },
    { "new;p:1=10;rp3:1,99,77", "ck:5", "false" },
    { "new;p:1=10;rp3:1,99,77", "get:9", "~" },
    { "new;p:1=10;rp3:1,99,77", "ck:9", "false" },
    { "new;p:1=10;rp3:1,99,77", "get:16", "~" },
    { "new;p:1=10;rp3:1,99,77", "ck:16", "false" },
    { "new;p:1=10;rp3:1,99,77", "get:17", "~" },
    { "new;p:1=10;rp3:1,99,77", "ck:17", "false" },
    { "new;p:1=10;rp3:1,99,77", "get:32", "~" },
    { "new;p:1=10;rp3:1,99,77", "ck:32", "false" },
    { "new;p:1=10;rp3:1,99,77", "get:33", "~" },
    { "new;p:1=10;rp3:1,99,77", "ck:33", "false" },
    { "new;p:1=10;rp3:1,99,77", "get:100", "~" },
    { "new;p:1=10;rp3:1,99,77", "ck:100", "false" },
    { "new;p:1=10;rp3:1,99,77", "get:-1", "~" },
    { "new;p:1=10;rp3:1,99,77", "ck:-1", "false" },
    { "new;p:1=10;rp3:1,99,77", "get:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,99,77", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,99,77", "cv:10", "true" },
    { "new;p:1=10;rp3:1,99,77", "cn:10", "true" },
    { "new;p:1=10;rp3:1,99,77", "cv:20", "false" },
    { "new;p:1=10;rp3:1,99,77", "cn:20", "false" },
    { "new;p:1=10;rp3:1,99,77", "cv:30", "false" },
    { "new;p:1=10;rp3:1,99,77", "cn:30", "false" },
    { "new;p:1=10;rp3:1,99,77", "cv:99", "false" },
    { "new;p:1=10;rp3:1,99,77", "cn:99", "false" },
    { "new;p:1=10;rp3:1,99,77", "cv:0", "false" },
    { "new;p:1=10;rp3:1,99,77", "cn:0", "false" },
    { "new;p:1=10;rp3:1,99,77", "cv:50", "false" },
    { "new;p:1=10;rp3:1,99,77", "cn:50", "false" },
    { "new;p:1=10;rp3:1,99,77", "cv:100", "false" },
    { "new;p:1=10;rp3:1,99,77", "cn:100", "false" },
    { "new;p:1=10;rp3:1,99,77", "cv:-1", "false" },
    { "new;p:1=10;rp3:1,99,77", "cn:-1", "false" },
    { "new;p:1=10;rp3:1,99,77", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,99,77", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,99,77", "do:p:1=10", "10" },
    { "new;p:1=10;rp3:1,99,77", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;rp3:1,99,77", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,99,77", "do:rm:1", "10" },
    { "new;p:1=10;rp3:1,99,77", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,99,77", "do:rm2:1=10", "true" },
    { "new;p:1=10;rp3:1,99,77", "do:rm2:1=99", "false" },
    { "new;p:1=10;rp3:1,99,77", "do:rm2:1=~", "false" },
    { "new;p:1=10;rp3:1,99,77", "do:pia:1=10", "10" },
    { "new;p:1=10;rp3:1,99,77", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,99,77", "do:rp:1=99", "10" },
    { "new;p:1=10;rp3:1,99,77", "do:rp:9=99", "~" },
    { "new;p:1=10;rp3:1,99,77", "do:rp3:1,10,99", "true" },
    { "new;p:1=10;rp3:1,99,77", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;rp3:1,99,77", "do:cl", "done" },
    { "new;p:1=10;rp3:1,99,77", "do:pa:1=10", "done" },
    { "new;p:1=10;rp3:1,99,77", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rp3:9,10,99", "str", "{1=10}" },
    { "new;p:1=10;rp3:9,10,99", "size", "1" },
    { "new;p:1=10;rp3:9,10,99", "mc", "1" },
    { "new;p:1=10;rp3:9,10,99", "empty", "false" },
    { "new;p:1=10;rp3:9,10,99", "hash", "11" },
    { "new;p:1=10;rp3:9,10,99", "eqself", "true" },
    { "new;p:1=10;rp3:9,10,99", "it", "1=10" },
    { "new;p:1=10;rp3:9,10,99", "ks", "1" },
    { "new;p:1=10;rp3:9,10,99", "vs", "10" },
    { "new;p:1=10;rp3:9,10,99", "ek", "1" },
    { "new;p:1=10;rp3:9,10,99", "ev", "10" },
    { "new;p:1=10;rp3:9,10,99", "get:0", "~" },
    { "new;p:1=10;rp3:9,10,99", "ck:0", "false" },
    { "new;p:1=10;rp3:9,10,99", "get:1", "10" },
    { "new;p:1=10;rp3:9,10,99", "ck:1", "true" },
    { "new;p:1=10;rp3:9,10,99", "get:2", "~" },
    { "new;p:1=10;rp3:9,10,99", "ck:2", "false" },
    { "new;p:1=10;rp3:9,10,99", "get:3", "~" },
    { "new;p:1=10;rp3:9,10,99", "ck:3", "false" },
    { "new;p:1=10;rp3:9,10,99", "get:5", "~" },
    { "new;p:1=10;rp3:9,10,99", "ck:5", "false" },
    { "new;p:1=10;rp3:9,10,99", "get:9", "~" },
    { "new;p:1=10;rp3:9,10,99", "ck:9", "false" },
    { "new;p:1=10;rp3:9,10,99", "get:16", "~" },
    { "new;p:1=10;rp3:9,10,99", "ck:16", "false" },
    { "new;p:1=10;rp3:9,10,99", "get:17", "~" },
    { "new;p:1=10;rp3:9,10,99", "ck:17", "false" },
    { "new;p:1=10;rp3:9,10,99", "get:32", "~" },
    { "new;p:1=10;rp3:9,10,99", "ck:32", "false" },
    { "new;p:1=10;rp3:9,10,99", "get:33", "~" },
    { "new;p:1=10;rp3:9,10,99", "ck:33", "false" },
    { "new;p:1=10;rp3:9,10,99", "get:100", "~" },
    { "new;p:1=10;rp3:9,10,99", "ck:100", "false" },
    { "new;p:1=10;rp3:9,10,99", "get:-1", "~" },
    { "new;p:1=10;rp3:9,10,99", "ck:-1", "false" },
    { "new;p:1=10;rp3:9,10,99", "get:~", "!NullPointerException" },
    { "new;p:1=10;rp3:9,10,99", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rp3:9,10,99", "cv:10", "true" },
    { "new;p:1=10;rp3:9,10,99", "cn:10", "true" },
    { "new;p:1=10;rp3:9,10,99", "cv:20", "false" },
    { "new;p:1=10;rp3:9,10,99", "cn:20", "false" },
    { "new;p:1=10;rp3:9,10,99", "cv:30", "false" },
    { "new;p:1=10;rp3:9,10,99", "cn:30", "false" },
    { "new;p:1=10;rp3:9,10,99", "cv:99", "false" },
    { "new;p:1=10;rp3:9,10,99", "cn:99", "false" },
    { "new;p:1=10;rp3:9,10,99", "cv:0", "false" },
    { "new;p:1=10;rp3:9,10,99", "cn:0", "false" },
    { "new;p:1=10;rp3:9,10,99", "cv:50", "false" },
    { "new;p:1=10;rp3:9,10,99", "cn:50", "false" },
    { "new;p:1=10;rp3:9,10,99", "cv:100", "false" },
    { "new;p:1=10;rp3:9,10,99", "cn:100", "false" },
    { "new;p:1=10;rp3:9,10,99", "cv:-1", "false" },
    { "new;p:1=10;rp3:9,10,99", "cn:-1", "false" },
    { "new;p:1=10;rp3:9,10,99", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rp3:9,10,99", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rp3:9,10,99", "do:p:1=10", "10" },
    { "new;p:1=10;rp3:9,10,99", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=10;rp3:9,10,99", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=10;rp3:9,10,99", "do:rm:1", "10" },
    { "new;p:1=10;rp3:9,10,99", "do:rm:~", "!NullPointerException" },
    { "new;p:1=10;rp3:9,10,99", "do:rm2:1=10", "true" },
    { "new;p:1=10;rp3:9,10,99", "do:rm2:1=99", "false" },
    { "new;p:1=10;rp3:9,10,99", "do:rm2:1=~", "false" },
    { "new;p:1=10;rp3:9,10,99", "do:pia:1=10", "10" },
    { "new;p:1=10;rp3:9,10,99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10;rp3:9,10,99", "do:rp:1=99", "10" },
    { "new;p:1=10;rp3:9,10,99", "do:rp:9=99", "~" },
    { "new;p:1=10;rp3:9,10,99", "do:rp3:1,10,99", "true" },
    { "new;p:1=10;rp3:9,10,99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10;rp3:9,10,99", "do:cl", "done" },
    { "new;p:1=10;rp3:9,10,99", "do:pa:1=10", "done" },
    { "new;p:1=10;rp3:9,10,99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "str", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "size", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "mc", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "empty", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "hash", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "eqself", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "it", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ks", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "vs", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ek", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ev", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:0", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:0", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:2", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:2", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:3", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:3", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:5", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:5", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:9", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:9", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:16", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:16", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:17", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:17", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:32", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:32", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:33", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:33", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:100", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:100", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:-1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:-1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "get:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cv:10", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cn:10", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cv:20", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cn:20", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cv:30", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cn:30", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cv:99", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cn:99", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cv:0", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cn:0", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cv:50", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cn:50", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cv:100", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cn:100", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cv:-1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cn:-1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,~,99", "cn:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "str", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "size", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "mc", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "empty", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "hash", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "eqself", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "it", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ks", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "vs", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ek", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ev", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:0", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:0", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:2", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:2", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:3", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:3", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:5", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:5", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:9", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:9", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:16", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:16", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:17", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:17", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:32", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:32", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:33", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:33", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:100", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:100", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:-1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:-1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "get:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "ck:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cv:10", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cn:10", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cv:20", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cn:20", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cv:30", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cn:30", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cv:99", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cn:99", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cv:0", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cn:0", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cv:50", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cn:50", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cv:100", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cn:100", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cv:-1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cn:-1", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cv:~", "!NullPointerException" },
    { "new;p:1=10;rp3:1,10,~", "cn:~", "!NullPointerException" },
    { "new;rp3:1,10,99", "str", "{}" },
    { "new;rp3:1,10,99", "size", "0" },
    { "new;rp3:1,10,99", "mc", "0" },
    { "new;rp3:1,10,99", "empty", "true" },
    { "new;rp3:1,10,99", "hash", "0" },
    { "new;rp3:1,10,99", "eqself", "true" },
    { "new;rp3:1,10,99", "it", "" },
    { "new;rp3:1,10,99", "ks", "" },
    { "new;rp3:1,10,99", "vs", "" },
    { "new;rp3:1,10,99", "ek", "" },
    { "new;rp3:1,10,99", "ev", "" },
    { "new;rp3:1,10,99", "get:0", "~" },
    { "new;rp3:1,10,99", "ck:0", "false" },
    { "new;rp3:1,10,99", "get:1", "~" },
    { "new;rp3:1,10,99", "ck:1", "false" },
    { "new;rp3:1,10,99", "get:2", "~" },
    { "new;rp3:1,10,99", "ck:2", "false" },
    { "new;rp3:1,10,99", "get:3", "~" },
    { "new;rp3:1,10,99", "ck:3", "false" },
    { "new;rp3:1,10,99", "get:5", "~" },
    { "new;rp3:1,10,99", "ck:5", "false" },
    { "new;rp3:1,10,99", "get:9", "~" },
    { "new;rp3:1,10,99", "ck:9", "false" },
    { "new;rp3:1,10,99", "get:16", "~" },
    { "new;rp3:1,10,99", "ck:16", "false" },
    { "new;rp3:1,10,99", "get:17", "~" },
    { "new;rp3:1,10,99", "ck:17", "false" },
    { "new;rp3:1,10,99", "get:32", "~" },
    { "new;rp3:1,10,99", "ck:32", "false" },
    { "new;rp3:1,10,99", "get:33", "~" },
    { "new;rp3:1,10,99", "ck:33", "false" },
    { "new;rp3:1,10,99", "get:100", "~" },
    { "new;rp3:1,10,99", "ck:100", "false" },
    { "new;rp3:1,10,99", "get:-1", "~" },
    { "new;rp3:1,10,99", "ck:-1", "false" },
    { "new;rp3:1,10,99", "get:~", "!NullPointerException" },
    { "new;rp3:1,10,99", "ck:~", "!NullPointerException" },
    { "new;rp3:1,10,99", "cv:10", "false" },
    { "new;rp3:1,10,99", "cn:10", "false" },
    { "new;rp3:1,10,99", "cv:20", "false" },
    { "new;rp3:1,10,99", "cn:20", "false" },
    { "new;rp3:1,10,99", "cv:30", "false" },
    { "new;rp3:1,10,99", "cn:30", "false" },
    { "new;rp3:1,10,99", "cv:99", "false" },
    { "new;rp3:1,10,99", "cn:99", "false" },
    { "new;rp3:1,10,99", "cv:0", "false" },
    { "new;rp3:1,10,99", "cn:0", "false" },
    { "new;rp3:1,10,99", "cv:50", "false" },
    { "new;rp3:1,10,99", "cn:50", "false" },
    { "new;rp3:1,10,99", "cv:100", "false" },
    { "new;rp3:1,10,99", "cn:100", "false" },
    { "new;rp3:1,10,99", "cv:-1", "false" },
    { "new;rp3:1,10,99", "cn:-1", "false" },
    { "new;rp3:1,10,99", "cv:~", "!NullPointerException" },
    { "new;rp3:1,10,99", "cn:~", "!NullPointerException" },
    { "new;rp3:1,10,99", "do:p:1=10", "~" },
    { "new;rp3:1,10,99", "do:p:~=10", "!NullPointerException" },
    { "new;rp3:1,10,99", "do:p:1=~", "!NullPointerException" },
    { "new;rp3:1,10,99", "do:rm:1", "~" },
    { "new;rp3:1,10,99", "do:rm:~", "!NullPointerException" },
    { "new;rp3:1,10,99", "do:rm2:1=10", "false" },
    { "new;rp3:1,10,99", "do:rm2:1=99", "false" },
    { "new;rp3:1,10,99", "do:rm2:1=~", "false" },
    { "new;rp3:1,10,99", "do:pia:1=10", "~" },
    { "new;rp3:1,10,99", "do:pia:1=~", "!NullPointerException" },
    { "new;rp3:1,10,99", "do:rp:1=99", "~" },
    { "new;rp3:1,10,99", "do:rp:9=99", "~" },
    { "new;rp3:1,10,99", "do:rp3:1,10,99", "false" },
    { "new;rp3:1,10,99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;rp3:1,10,99", "do:cl", "done" },
    { "new;rp3:1,10,99", "do:pa:1=10", "done" },
    { "new;rp3:1,10,99", "do:pa:~", "!NullPointerException" },
    { "new;pia:1=10;pia:1=99", "str", "{1=10}" },
    { "new;pia:1=10;pia:1=99", "size", "1" },
    { "new;pia:1=10;pia:1=99", "mc", "1" },
    { "new;pia:1=10;pia:1=99", "empty", "false" },
    { "new;pia:1=10;pia:1=99", "hash", "11" },
    { "new;pia:1=10;pia:1=99", "eqself", "true" },
    { "new;pia:1=10;pia:1=99", "it", "1=10" },
    { "new;pia:1=10;pia:1=99", "ks", "1" },
    { "new;pia:1=10;pia:1=99", "vs", "10" },
    { "new;pia:1=10;pia:1=99", "ek", "1" },
    { "new;pia:1=10;pia:1=99", "ev", "10" },
    { "new;pia:1=10;pia:1=99", "get:0", "~" },
    { "new;pia:1=10;pia:1=99", "ck:0", "false" },
    { "new;pia:1=10;pia:1=99", "get:1", "10" },
    { "new;pia:1=10;pia:1=99", "ck:1", "true" },
    { "new;pia:1=10;pia:1=99", "get:2", "~" },
    { "new;pia:1=10;pia:1=99", "ck:2", "false" },
    { "new;pia:1=10;pia:1=99", "get:3", "~" },
    { "new;pia:1=10;pia:1=99", "ck:3", "false" },
    { "new;pia:1=10;pia:1=99", "get:5", "~" },
    { "new;pia:1=10;pia:1=99", "ck:5", "false" },
    { "new;pia:1=10;pia:1=99", "get:9", "~" },
    { "new;pia:1=10;pia:1=99", "ck:9", "false" },
    { "new;pia:1=10;pia:1=99", "get:16", "~" },
    { "new;pia:1=10;pia:1=99", "ck:16", "false" },
    { "new;pia:1=10;pia:1=99", "get:17", "~" },
    { "new;pia:1=10;pia:1=99", "ck:17", "false" },
    { "new;pia:1=10;pia:1=99", "get:32", "~" },
    { "new;pia:1=10;pia:1=99", "ck:32", "false" },
    { "new;pia:1=10;pia:1=99", "get:33", "~" },
    { "new;pia:1=10;pia:1=99", "ck:33", "false" },
    { "new;pia:1=10;pia:1=99", "get:100", "~" },
    { "new;pia:1=10;pia:1=99", "ck:100", "false" },
    { "new;pia:1=10;pia:1=99", "get:-1", "~" },
    { "new;pia:1=10;pia:1=99", "ck:-1", "false" },
    { "new;pia:1=10;pia:1=99", "get:~", "!NullPointerException" },
    { "new;pia:1=10;pia:1=99", "ck:~", "!NullPointerException" },
    { "new;pia:1=10;pia:1=99", "cv:10", "true" },
    { "new;pia:1=10;pia:1=99", "cn:10", "true" },
    { "new;pia:1=10;pia:1=99", "cv:20", "false" },
    { "new;pia:1=10;pia:1=99", "cn:20", "false" },
    { "new;pia:1=10;pia:1=99", "cv:30", "false" },
    { "new;pia:1=10;pia:1=99", "cn:30", "false" },
    { "new;pia:1=10;pia:1=99", "cv:99", "false" },
    { "new;pia:1=10;pia:1=99", "cn:99", "false" },
    { "new;pia:1=10;pia:1=99", "cv:0", "false" },
    { "new;pia:1=10;pia:1=99", "cn:0", "false" },
    { "new;pia:1=10;pia:1=99", "cv:50", "false" },
    { "new;pia:1=10;pia:1=99", "cn:50", "false" },
    { "new;pia:1=10;pia:1=99", "cv:100", "false" },
    { "new;pia:1=10;pia:1=99", "cn:100", "false" },
    { "new;pia:1=10;pia:1=99", "cv:-1", "false" },
    { "new;pia:1=10;pia:1=99", "cn:-1", "false" },
    { "new;pia:1=10;pia:1=99", "cv:~", "!NullPointerException" },
    { "new;pia:1=10;pia:1=99", "cn:~", "!NullPointerException" },
    { "new;pia:1=10;pia:1=99", "do:p:1=10", "10" },
    { "new;pia:1=10;pia:1=99", "do:p:~=10", "!NullPointerException" },
    { "new;pia:1=10;pia:1=99", "do:p:1=~", "!NullPointerException" },
    { "new;pia:1=10;pia:1=99", "do:rm:1", "10" },
    { "new;pia:1=10;pia:1=99", "do:rm:~", "!NullPointerException" },
    { "new;pia:1=10;pia:1=99", "do:rm2:1=10", "true" },
    { "new;pia:1=10;pia:1=99", "do:rm2:1=99", "false" },
    { "new;pia:1=10;pia:1=99", "do:rm2:1=~", "false" },
    { "new;pia:1=10;pia:1=99", "do:pia:1=10", "10" },
    { "new;pia:1=10;pia:1=99", "do:pia:1=~", "!NullPointerException" },
    { "new;pia:1=10;pia:1=99", "do:rp:1=99", "10" },
    { "new;pia:1=10;pia:1=99", "do:rp:9=99", "~" },
    { "new;pia:1=10;pia:1=99", "do:rp3:1,10,99", "true" },
    { "new;pia:1=10;pia:1=99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;pia:1=10;pia:1=99", "do:cl", "done" },
    { "new;pia:1=10;pia:1=99", "do:pa:1=10", "done" },
    { "new;pia:1=10;pia:1=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "str", "{1=10, 2=20, 3=30, 4=40, 5=50, 6=60, 7=70, 8=80, 9=90, 10=100, 11=110, 12=120}" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "size", "12" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "mc", "12" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "empty", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "hash", "782" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "eqself", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "it", "1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ks", "1,2,3,4,5,6,7,8,9,10,11,12" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "vs", "10,20,30,40,50,60,70,80,90,100,110,120" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ek", "1,2,3,4,5,6,7,8,9,10,11,12" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ev", "10,20,30,40,50,60,70,80,90,100,110,120" },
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
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:16", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:16", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:17", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:17", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:32", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:32", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "get:33", "~" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "ck:33", "false" },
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
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:rm2:1=10", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:rm2:1=99", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:rm2:1=~", "false" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:pia:1=10", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:rp:1=99", "10" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:rp:9=99", "90" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:rp3:1,10,99", "true" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:cl", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20,3=30,4=40,5=50,6=60,7=70,8=80,9=90,10=100,11=110,12=120", "do:pa:~", "!NullPointerException" },
    { "newc:1;p:1=10,2=20,3=30", "str", "{1=10, 2=20, 3=30}" },
    { "newc:1;p:1=10,2=20,3=30", "size", "3" },
    { "newc:1;p:1=10,2=20,3=30", "mc", "3" },
    { "newc:1;p:1=10,2=20,3=30", "empty", "false" },
    { "newc:1;p:1=10,2=20,3=30", "hash", "62" },
    { "newc:1;p:1=10,2=20,3=30", "eqself", "true" },
    { "newc:1;p:1=10,2=20,3=30", "it", "1=10,2=20,3=30" },
    { "newc:1;p:1=10,2=20,3=30", "ks", "1,2,3" },
    { "newc:1;p:1=10,2=20,3=30", "vs", "10,20,30" },
    { "newc:1;p:1=10,2=20,3=30", "ek", "1,2,3" },
    { "newc:1;p:1=10,2=20,3=30", "ev", "10,20,30" },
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
    { "newc:1;p:1=10,2=20,3=30", "get:16", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:16", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:17", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:17", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:32", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:32", "false" },
    { "newc:1;p:1=10,2=20,3=30", "get:33", "~" },
    { "newc:1;p:1=10,2=20,3=30", "ck:33", "false" },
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
    { "newc:1;p:1=10,2=20,3=30", "do:rm2:1=10", "true" },
    { "newc:1;p:1=10,2=20,3=30", "do:rm2:1=99", "false" },
    { "newc:1;p:1=10,2=20,3=30", "do:rm2:1=~", "false" },
    { "newc:1;p:1=10,2=20,3=30", "do:pia:1=10", "10" },
    { "newc:1;p:1=10,2=20,3=30", "do:pia:1=~", "!NullPointerException" },
    { "newc:1;p:1=10,2=20,3=30", "do:rp:1=99", "10" },
    { "newc:1;p:1=10,2=20,3=30", "do:rp:9=99", "~" },
    { "newc:1;p:1=10,2=20,3=30", "do:rp3:1,10,99", "true" },
    { "newc:1;p:1=10,2=20,3=30", "do:rp3:1,~,99", "!NullPointerException" },
    { "newc:1;p:1=10,2=20,3=30", "do:cl", "done" },
    { "newc:1;p:1=10,2=20,3=30", "do:pa:1=10", "done" },
    { "newc:1;p:1=10,2=20,3=30", "do:pa:~", "!NullPointerException" },
    { "newc:16,2;p:1=10,2=20", "str", "{1=10, 2=20}" },
    { "newc:16,2;p:1=10,2=20", "size", "2" },
    { "newc:16,2;p:1=10,2=20", "mc", "2" },
    { "newc:16,2;p:1=10,2=20", "empty", "false" },
    { "newc:16,2;p:1=10,2=20", "hash", "33" },
    { "newc:16,2;p:1=10,2=20", "eqself", "true" },
    { "newc:16,2;p:1=10,2=20", "it", "1=10,2=20" },
    { "newc:16,2;p:1=10,2=20", "ks", "1,2" },
    { "newc:16,2;p:1=10,2=20", "vs", "10,20" },
    { "newc:16,2;p:1=10,2=20", "ek", "1,2" },
    { "newc:16,2;p:1=10,2=20", "ev", "10,20" },
    { "newc:16,2;p:1=10,2=20", "get:0", "~" },
    { "newc:16,2;p:1=10,2=20", "ck:0", "false" },
    { "newc:16,2;p:1=10,2=20", "get:1", "10" },
    { "newc:16,2;p:1=10,2=20", "ck:1", "true" },
    { "newc:16,2;p:1=10,2=20", "get:2", "20" },
    { "newc:16,2;p:1=10,2=20", "ck:2", "true" },
    { "newc:16,2;p:1=10,2=20", "get:3", "~" },
    { "newc:16,2;p:1=10,2=20", "ck:3", "false" },
    { "newc:16,2;p:1=10,2=20", "get:5", "~" },
    { "newc:16,2;p:1=10,2=20", "ck:5", "false" },
    { "newc:16,2;p:1=10,2=20", "get:9", "~" },
    { "newc:16,2;p:1=10,2=20", "ck:9", "false" },
    { "newc:16,2;p:1=10,2=20", "get:16", "~" },
    { "newc:16,2;p:1=10,2=20", "ck:16", "false" },
    { "newc:16,2;p:1=10,2=20", "get:17", "~" },
    { "newc:16,2;p:1=10,2=20", "ck:17", "false" },
    { "newc:16,2;p:1=10,2=20", "get:32", "~" },
    { "newc:16,2;p:1=10,2=20", "ck:32", "false" },
    { "newc:16,2;p:1=10,2=20", "get:33", "~" },
    { "newc:16,2;p:1=10,2=20", "ck:33", "false" },
    { "newc:16,2;p:1=10,2=20", "get:100", "~" },
    { "newc:16,2;p:1=10,2=20", "ck:100", "false" },
    { "newc:16,2;p:1=10,2=20", "get:-1", "~" },
    { "newc:16,2;p:1=10,2=20", "ck:-1", "false" },
    { "newc:16,2;p:1=10,2=20", "get:~", "!NullPointerException" },
    { "newc:16,2;p:1=10,2=20", "ck:~", "!NullPointerException" },
    { "newc:16,2;p:1=10,2=20", "cv:10", "true" },
    { "newc:16,2;p:1=10,2=20", "cn:10", "true" },
    { "newc:16,2;p:1=10,2=20", "cv:20", "true" },
    { "newc:16,2;p:1=10,2=20", "cn:20", "true" },
    { "newc:16,2;p:1=10,2=20", "cv:30", "false" },
    { "newc:16,2;p:1=10,2=20", "cn:30", "false" },
    { "newc:16,2;p:1=10,2=20", "cv:99", "false" },
    { "newc:16,2;p:1=10,2=20", "cn:99", "false" },
    { "newc:16,2;p:1=10,2=20", "cv:0", "false" },
    { "newc:16,2;p:1=10,2=20", "cn:0", "false" },
    { "newc:16,2;p:1=10,2=20", "cv:50", "false" },
    { "newc:16,2;p:1=10,2=20", "cn:50", "false" },
    { "newc:16,2;p:1=10,2=20", "cv:100", "false" },
    { "newc:16,2;p:1=10,2=20", "cn:100", "false" },
    { "newc:16,2;p:1=10,2=20", "cv:-1", "false" },
    { "newc:16,2;p:1=10,2=20", "cn:-1", "false" },
    { "newc:16,2;p:1=10,2=20", "cv:~", "!NullPointerException" },
    { "newc:16,2;p:1=10,2=20", "cn:~", "!NullPointerException" },
    { "newc:16,2;p:1=10,2=20", "do:p:1=10", "10" },
    { "newc:16,2;p:1=10,2=20", "do:p:~=10", "!NullPointerException" },
    { "newc:16,2;p:1=10,2=20", "do:p:1=~", "!NullPointerException" },
    { "newc:16,2;p:1=10,2=20", "do:rm:1", "10" },
    { "newc:16,2;p:1=10,2=20", "do:rm:~", "!NullPointerException" },
    { "newc:16,2;p:1=10,2=20", "do:rm2:1=10", "true" },
    { "newc:16,2;p:1=10,2=20", "do:rm2:1=99", "false" },
    { "newc:16,2;p:1=10,2=20", "do:rm2:1=~", "false" },
    { "newc:16,2;p:1=10,2=20", "do:pia:1=10", "10" },
    { "newc:16,2;p:1=10,2=20", "do:pia:1=~", "!NullPointerException" },
    { "newc:16,2;p:1=10,2=20", "do:rp:1=99", "10" },
    { "newc:16,2;p:1=10,2=20", "do:rp:9=99", "~" },
    { "newc:16,2;p:1=10,2=20", "do:rp3:1,10,99", "true" },
    { "newc:16,2;p:1=10,2=20", "do:rp3:1,~,99", "!NullPointerException" },
    { "newc:16,2;p:1=10,2=20", "do:cl", "done" },
    { "newc:16,2;p:1=10,2=20", "do:pa:1=10", "done" },
    { "newc:16,2;p:1=10,2=20", "do:pa:~", "!NullPointerException" },
    { "new;p:0=0;p:16=16;p:32=32", "str", "{0=0, 16=16, 32=32}" },
    { "new;p:0=0;p:16=16;p:32=32", "size", "3" },
    { "new;p:0=0;p:16=16;p:32=32", "mc", "3" },
    { "new;p:0=0;p:16=16;p:32=32", "empty", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "hash", "0" },
    { "new;p:0=0;p:16=16;p:32=32", "eqself", "true" },
    { "new;p:0=0;p:16=16;p:32=32", "it", "0=0,16=16,32=32" },
    { "new;p:0=0;p:16=16;p:32=32", "ks", "0,16,32" },
    { "new;p:0=0;p:16=16;p:32=32", "vs", "0,16,32" },
    { "new;p:0=0;p:16=16;p:32=32", "ek", "0,16,32" },
    { "new;p:0=0;p:16=16;p:32=32", "ev", "0,16,32" },
    { "new;p:0=0;p:16=16;p:32=32", "get:0", "0" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:0", "true" },
    { "new;p:0=0;p:16=16;p:32=32", "get:1", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:1", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "get:2", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:2", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "get:3", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:3", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "get:5", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:5", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "get:9", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:9", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "get:16", "16" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:16", "true" },
    { "new;p:0=0;p:16=16;p:32=32", "get:17", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:17", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "get:32", "32" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:32", "true" },
    { "new;p:0=0;p:16=16;p:32=32", "get:33", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:33", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "get:100", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:100", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "get:-1", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:-1", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "get:~", "!NullPointerException" },
    { "new;p:0=0;p:16=16;p:32=32", "ck:~", "!NullPointerException" },
    { "new;p:0=0;p:16=16;p:32=32", "cv:10", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cn:10", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cv:20", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cn:20", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cv:30", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cn:30", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cv:99", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cn:99", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cv:0", "true" },
    { "new;p:0=0;p:16=16;p:32=32", "cn:0", "true" },
    { "new;p:0=0;p:16=16;p:32=32", "cv:50", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cn:50", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cv:100", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cn:100", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cv:-1", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cn:-1", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "cv:~", "!NullPointerException" },
    { "new;p:0=0;p:16=16;p:32=32", "cn:~", "!NullPointerException" },
    { "new;p:0=0;p:16=16;p:32=32", "do:p:1=10", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "do:p:~=10", "!NullPointerException" },
    { "new;p:0=0;p:16=16;p:32=32", "do:p:1=~", "!NullPointerException" },
    { "new;p:0=0;p:16=16;p:32=32", "do:rm:1", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "do:rm:~", "!NullPointerException" },
    { "new;p:0=0;p:16=16;p:32=32", "do:rm2:1=10", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "do:rm2:1=99", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "do:rm2:1=~", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "do:pia:1=10", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "do:pia:1=~", "!NullPointerException" },
    { "new;p:0=0;p:16=16;p:32=32", "do:rp:1=99", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "do:rp:9=99", "~" },
    { "new;p:0=0;p:16=16;p:32=32", "do:rp3:1,10,99", "false" },
    { "new;p:0=0;p:16=16;p:32=32", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:0=0;p:16=16;p:32=32", "do:cl", "done" },
    { "new;p:0=0;p:16=16;p:32=32", "do:pa:1=10", "done" },
    { "new;p:0=0;p:16=16;p:32=32", "do:pa:~", "!NullPointerException" },
    { "new;p:32=32;p:16=16;p:0=0", "str", "{32=32, 16=16, 0=0}" },
    { "new;p:32=32;p:16=16;p:0=0", "size", "3" },
    { "new;p:32=32;p:16=16;p:0=0", "mc", "3" },
    { "new;p:32=32;p:16=16;p:0=0", "empty", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "hash", "0" },
    { "new;p:32=32;p:16=16;p:0=0", "eqself", "true" },
    { "new;p:32=32;p:16=16;p:0=0", "it", "32=32,16=16,0=0" },
    { "new;p:32=32;p:16=16;p:0=0", "ks", "32,16,0" },
    { "new;p:32=32;p:16=16;p:0=0", "vs", "32,16,0" },
    { "new;p:32=32;p:16=16;p:0=0", "ek", "32,16,0" },
    { "new;p:32=32;p:16=16;p:0=0", "ev", "32,16,0" },
    { "new;p:32=32;p:16=16;p:0=0", "get:0", "0" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:0", "true" },
    { "new;p:32=32;p:16=16;p:0=0", "get:1", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:1", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "get:2", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:2", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "get:3", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:3", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "get:5", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:5", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "get:9", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:9", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "get:16", "16" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:16", "true" },
    { "new;p:32=32;p:16=16;p:0=0", "get:17", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:17", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "get:32", "32" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:32", "true" },
    { "new;p:32=32;p:16=16;p:0=0", "get:33", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:33", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "get:100", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:100", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "get:-1", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:-1", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "get:~", "!NullPointerException" },
    { "new;p:32=32;p:16=16;p:0=0", "ck:~", "!NullPointerException" },
    { "new;p:32=32;p:16=16;p:0=0", "cv:10", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cn:10", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cv:20", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cn:20", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cv:30", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cn:30", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cv:99", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cn:99", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cv:0", "true" },
    { "new;p:32=32;p:16=16;p:0=0", "cn:0", "true" },
    { "new;p:32=32;p:16=16;p:0=0", "cv:50", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cn:50", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cv:100", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cn:100", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cv:-1", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cn:-1", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "cv:~", "!NullPointerException" },
    { "new;p:32=32;p:16=16;p:0=0", "cn:~", "!NullPointerException" },
    { "new;p:32=32;p:16=16;p:0=0", "do:p:1=10", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "do:p:~=10", "!NullPointerException" },
    { "new;p:32=32;p:16=16;p:0=0", "do:p:1=~", "!NullPointerException" },
    { "new;p:32=32;p:16=16;p:0=0", "do:rm:1", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "do:rm:~", "!NullPointerException" },
    { "new;p:32=32;p:16=16;p:0=0", "do:rm2:1=10", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "do:rm2:1=99", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "do:rm2:1=~", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "do:pia:1=10", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "do:pia:1=~", "!NullPointerException" },
    { "new;p:32=32;p:16=16;p:0=0", "do:rp:1=99", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "do:rp:9=99", "~" },
    { "new;p:32=32;p:16=16;p:0=0", "do:rp3:1,10,99", "false" },
    { "new;p:32=32;p:16=16;p:0=0", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:32=32;p:16=16;p:0=0", "do:cl", "done" },
    { "new;p:32=32;p:16=16;p:0=0", "do:pa:1=10", "done" },
    { "new;p:32=32;p:16=16;p:0=0", "do:pa:~", "!NullPointerException" },
    { "new;p:1=1;p:17=17;p:33=33", "str", "{1=1, 17=17, 33=33}" },
    { "new;p:1=1;p:17=17;p:33=33", "size", "3" },
    { "new;p:1=1;p:17=17;p:33=33", "mc", "3" },
    { "new;p:1=1;p:17=17;p:33=33", "empty", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "hash", "0" },
    { "new;p:1=1;p:17=17;p:33=33", "eqself", "true" },
    { "new;p:1=1;p:17=17;p:33=33", "it", "1=1,17=17,33=33" },
    { "new;p:1=1;p:17=17;p:33=33", "ks", "1,17,33" },
    { "new;p:1=1;p:17=17;p:33=33", "vs", "1,17,33" },
    { "new;p:1=1;p:17=17;p:33=33", "ek", "1,17,33" },
    { "new;p:1=1;p:17=17;p:33=33", "ev", "1,17,33" },
    { "new;p:1=1;p:17=17;p:33=33", "get:0", "~" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:0", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "get:1", "1" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:1", "true" },
    { "new;p:1=1;p:17=17;p:33=33", "get:2", "~" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:2", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "get:3", "~" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:3", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "get:5", "~" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:5", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "get:9", "~" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:9", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "get:16", "~" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:16", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "get:17", "17" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:17", "true" },
    { "new;p:1=1;p:17=17;p:33=33", "get:32", "~" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:32", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "get:33", "33" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:33", "true" },
    { "new;p:1=1;p:17=17;p:33=33", "get:100", "~" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:100", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "get:-1", "~" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:-1", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "get:~", "!NullPointerException" },
    { "new;p:1=1;p:17=17;p:33=33", "ck:~", "!NullPointerException" },
    { "new;p:1=1;p:17=17;p:33=33", "cv:10", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cn:10", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cv:20", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cn:20", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cv:30", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cn:30", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cv:99", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cn:99", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cv:0", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cn:0", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cv:50", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cn:50", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cv:100", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cn:100", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cv:-1", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cn:-1", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "cv:~", "!NullPointerException" },
    { "new;p:1=1;p:17=17;p:33=33", "cn:~", "!NullPointerException" },
    { "new;p:1=1;p:17=17;p:33=33", "do:p:1=10", "1" },
    { "new;p:1=1;p:17=17;p:33=33", "do:p:~=10", "!NullPointerException" },
    { "new;p:1=1;p:17=17;p:33=33", "do:p:1=~", "!NullPointerException" },
    { "new;p:1=1;p:17=17;p:33=33", "do:rm:1", "1" },
    { "new;p:1=1;p:17=17;p:33=33", "do:rm:~", "!NullPointerException" },
    { "new;p:1=1;p:17=17;p:33=33", "do:rm2:1=10", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "do:rm2:1=99", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "do:rm2:1=~", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "do:pia:1=10", "1" },
    { "new;p:1=1;p:17=17;p:33=33", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=1;p:17=17;p:33=33", "do:rp:1=99", "1" },
    { "new;p:1=1;p:17=17;p:33=33", "do:rp:9=99", "~" },
    { "new;p:1=1;p:17=17;p:33=33", "do:rp3:1,10,99", "false" },
    { "new;p:1=1;p:17=17;p:33=33", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=1;p:17=17;p:33=33", "do:cl", "done" },
    { "new;p:1=1;p:17=17;p:33=33", "do:pa:1=10", "done" },
    { "new;p:1=1;p:17=17;p:33=33", "do:pa:~", "!NullPointerException" },
    { "new;p:5=50,10=100,15=150,20=200", "str", "{20=200, 5=50, 10=100, 15=150}" },
    { "new;p:5=50,10=100,15=150,20=200", "size", "4" },
    { "new;p:5=50,10=100,15=150,20=200", "mc", "4" },
    { "new;p:5=50,10=100,15=150,20=200", "empty", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "hash", "538" },
    { "new;p:5=50,10=100,15=150,20=200", "eqself", "true" },
    { "new;p:5=50,10=100,15=150,20=200", "it", "20=200,5=50,10=100,15=150" },
    { "new;p:5=50,10=100,15=150,20=200", "ks", "20,5,10,15" },
    { "new;p:5=50,10=100,15=150,20=200", "vs", "200,50,100,150" },
    { "new;p:5=50,10=100,15=150,20=200", "ek", "20,5,10,15" },
    { "new;p:5=50,10=100,15=150,20=200", "ev", "200,50,100,150" },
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
    { "new;p:5=50,10=100,15=150,20=200", "get:16", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:16", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:17", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:17", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:32", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:32", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "get:33", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "ck:33", "false" },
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
    { "new;p:5=50,10=100,15=150,20=200", "do:rm2:1=10", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "do:rm2:1=99", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "do:rm2:1=~", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "do:pia:1=10", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "do:pia:1=~", "!NullPointerException" },
    { "new;p:5=50,10=100,15=150,20=200", "do:rp:1=99", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "do:rp:9=99", "~" },
    { "new;p:5=50,10=100,15=150,20=200", "do:rp3:1,10,99", "false" },
    { "new;p:5=50,10=100,15=150,20=200", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:5=50,10=100,15=150,20=200", "do:cl", "done" },
    { "new;p:5=50,10=100,15=150,20=200", "do:pa:1=10", "done" },
    { "new;p:5=50,10=100,15=150,20=200", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "str", "{1=10, 2=99, 3=30}" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "size", "3" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "mc", "3" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "empty", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "hash", "137" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "eqself", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "it", "1=10,2=99,3=30" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ks", "1,2,3" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "vs", "10,99,30" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ek", "1,2,3" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ev", "10,99,30" },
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
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:16", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:16", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:17", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:17", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:32", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:32", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "get:33", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "ck:33", "false" },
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
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:rm2:1=10", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:rm2:1=99", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:rm2:1=~", "false" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:pia:1=10", "10" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:rp:1=99", "10" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:rp:9=99", "~" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:rp3:1,10,99", "true" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:cl", "done" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20,3=30;rm:2;p:2=99", "do:pa:~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "str", "{1=99, 2=20, 3=30}" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "size", "3" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "mc", "3" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "empty", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "hash", "149" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "eqself", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "it", "1=99,2=20,3=30" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ks", "1,2,3" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "vs", "99,20,30" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ek", "1,2,3" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ev", "99,20,30" },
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
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:16", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:16", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:17", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:17", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:32", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:32", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "get:33", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "ck:33", "false" },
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
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:rm2:1=10", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:rm2:1=99", "true" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:rm2:1=~", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:pia:1=10", "99" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:rp:1=99", "99" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:rp:9=99", "~" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:rp3:1,10,99", "false" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:cl", "done" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:pa:1=10", "done" },
    { "new;p:1=10,2=20,3=30;rm:1;p:1=99", "do:pa:~", "!NullPointerException" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "str", "{0=0, 32=32, 16=99}" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "size", "3" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "mc", "3" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "empty", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "hash", "115" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "eqself", "true" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "it", "0=0,32=32,16=99" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ks", "0,32,16" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "vs", "0,32,99" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ek", "0,32,16" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ev", "0,32,99" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:0", "0" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:0", "true" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:1", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:1", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:2", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:2", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:3", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:3", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:5", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:5", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:9", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:9", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:16", "99" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:16", "true" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:17", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:17", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:32", "32" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:32", "true" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:33", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:33", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:100", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:100", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:-1", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:-1", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "get:~", "!NullPointerException" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "ck:~", "!NullPointerException" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cv:10", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cn:10", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cv:20", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cn:20", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cv:30", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cn:30", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cv:99", "true" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cn:99", "true" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cv:0", "true" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cn:0", "true" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cv:50", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cn:50", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cv:100", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cn:100", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cv:-1", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cn:-1", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cv:~", "!NullPointerException" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "cn:~", "!NullPointerException" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:p:1=10", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:p:~=10", "!NullPointerException" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:p:1=~", "!NullPointerException" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:rm:1", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:rm:~", "!NullPointerException" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:rm2:1=10", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:rm2:1=99", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:rm2:1=~", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:pia:1=10", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:pia:1=~", "!NullPointerException" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:rp:1=99", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:rp:9=99", "~" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:rp3:1,10,99", "false" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:rp3:1,~,99", "!NullPointerException" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:cl", "done" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:pa:1=10", "done" },
    { "new;p:0=0,16=16,32=32;rm:16;p:16=99", "do:pa:~", "!NullPointerException" },
};


//---- What java answered, asked of this table ----------------------------

static const Integer CHM_ROWS_LEN = sizeof(CHM_ROWS)/sizeof(CHM_ROWS[0]);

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
    /* [in] */ IConcurrentHashMap* t,
    /* [in] */ const char* op)
{
    if (t == nullptr) {
        return String("");
    }
    String s = String(op);
    Integer colon = s.IndexOf(':');
    String tag = colon < 0 ? s : s.Substring(0, colon);
    String tail = colon < 0 ? String("") : s.Substring(colon + 1);
    if (tag.Equals(String("rm2"))) {
        Integer eq = tail.IndexOf('=');
        Boolean went = false;
        ECode ec = t->Remove(BoxFromToken(tail.Substring(0, eq).string()),
                BoxFromToken(tail.Substring(eq + 1).string()), &went);
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        return String(went ? "true" : "false");
    }
    if (tag.Equals(String("rp3"))) {
        String three[3];
        Integer seen = 0;
        Integer from = 0;
        while (seen < 3) {
            Integer comma = tail.IndexOf(',', from);
            three[seen++] = comma < 0 ? tail.Substring(from)
                    : tail.Substring(from, comma);
            if (comma < 0) {
                break;
            }
            from = comma + 1;
        }
        Boolean went = false;
        ECode ec = t->Replace(BoxFromToken(three[0].string()),
                BoxFromToken(three[1].string()),
                BoxFromToken(three[2].string()), &went);
        if (FAILED(ec)) {
            return NameOfWhatWentWrong(ec);
        }
        return String(went ? "true" : "false");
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
    if (tag.Equals(String("p")) || tag.Equals(String("rm"))
            || tag.Equals(String("pia")) || tag.Equals(String("rp"))) {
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
            char* eq = strchr(buf, '=');
            if (nullptr == eq) {
                ec = t->Remove(BoxFromToken(buf), &was);
            }
            else {
                // The key is what stands before the '='; nothing else of the
                // pair may be read as a number.
                *eq = 0;
                if (tag.Equals(String("p"))) {
                    ec = t->Put(BoxFromToken(buf), BoxFromToken(eq + 1), &was);
                } else if (tag.Equals(String("pia"))) {
                    ec = t->PutIfAbsent(BoxFromToken(buf),
                            BoxFromToken(eq + 1), &was);
                } else {
                    ec = t->Replace(BoxFromToken(buf),
                            BoxFromToken(eq + 1), &was);
                }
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
    return String("");
}

/** Builds a ConcurrentHashMap from a spec. "" all the way; "!Xxx" means some
    op was refused on the way. */
static String BuildThis(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<IConcurrentHashMap>& out)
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
                ec = CConcurrentHashMap::New(
                        IID_IConcurrentHashMap, (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOfWhatWentWrong(ec);
                }
            } else if (tag.Equals(String("newc"))) {
                Integer comma = tail.IndexOf(',');
                Integer cap = (Integer) atoi(
                        (comma < 0 ? tail : tail.Substring(0, comma)).string());
                if (comma < 0) {
                    ec = CConcurrentHashMap::New(cap,
                            IID_IConcurrentHashMap, (IInterface**)&out);
                } else {
                    Integer comma2 = tail.IndexOf(',', comma + 1);
                    String lfText = comma2 < 0 ? tail.Substring(comma + 1)
                            : tail.Substring(comma + 1, comma2);
                    Float f = lfText.Equals(String("n"))
                            ? std::numeric_limits<Float>::quiet_NaN()
                            : (Float) atof(lfText.string());
                    if (comma2 < 0) {
                        ec = CConcurrentHashMap::New(cap, f,
                                IID_IConcurrentHashMap, (IInterface**)&out);
                    } else {
                        ec = CConcurrentHashMap::New(cap, f,
                                (Integer) atoi(tail.Substring(comma2 + 1).string()),
                                IID_IConcurrentHashMap, (IInterface**)&out);
                    }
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
                ec = CConcurrentHashMap::New(m,
                        IID_IConcurrentHashMap, (IInterface**)&out);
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
    /* [in] */ IConcurrentHashMap* t,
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
    if (tag.Equals(String("mc"))) {
        Long count = 0;
        if (FAILED(t->GetMappingCount(count))) {
            return String("!MappingCountFailure");
        }
        return SayLongNumber(count);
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
        ECode ec = tag.Equals(String("ek")) ? t->Keys(en) : t->Elements(en);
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
 * Every row of what java answered for a table that several threads may use at
 * once, /home/xilong/hd8t/tmp/jprobe/chm62.txt, asked of this one.
 */
TEST(CConcurrentHashMapTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes)
{
    for (Integer i = 0;  i < CHM_ROWS_LEN;  i++) {
        AutoPtr<IConcurrentHashMap> table;
        String trouble = BuildThis(CHM_ROWS[i].spec, table);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        }
        else if (strncmp(CHM_ROWS[i].ask, "do:", 3) == 0) {
            got = DoThis(table, CHM_ROWS[i].ask + 3);
            if (got.GetLength() == 0) {
                got = String("done");
            }
        }
        else {
            got = OneAnswer(table, CHM_ROWS[i].ask);
        }
        String expected(CHM_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected))
                << "spec=" << CHM_ROWS[i].spec
                << " ask=" << CHM_ROWS[i].ask
                << " expected=" << CHM_ROWS[i].answer
                << " got=" << got.string();
    }
}

/**
 * Puts from many threads while the table is being made bigger, over and over:
 * every pair that was put in is answered afterwards, and the number the table
 * says it holds is the number that was put in.
 *
 * This is the shape of a failure that was seen once and then made to happen
 * again on purpose: four threads put 250 pairs each, all of them joined, and
 * then one key answered nothing while the count was still right. Made into a
 * hundred rounds it lost a pair in about half of the runs -- and what it caught
 * was a pass of the transfer moving a bin a second time and writing what it
 * made over what the pass that got there first had already written (see the
 * check inside the bin's lock in ConcurrentHashMap::Transfer(), which is
 * java's "if (tabAt(tab, i) == f)"). With that check in, fifty runs of this
 * round lose nothing; one pass would prove nothing, so a fresh table is made
 * and filled a hundred times.
 */
TEST(CConcurrentHashMapTest, PutsThatKeepItGrowingLoseNothing)
{
    const Integer THREADS = 8;
    const Integer EACH = 150;
    const Integer ROUNDS = 100;

    class _Putting
        : public Thread
    {
    public:
        _Putting(
            /* [in] */ IConcurrentHashMap* map,
            /* [in] */ Integer round,
            /* [in] */ Integer which,
            /* [in] */ Integer each)
            : mMap(map)
            , mRound(round)
            , mWhich(which)
            , mEach(each)
        {}

        ECode Run() override
        {
            for (Integer i = 0; i < mEach; i++) {
                String key(("r" + std::to_string(mRound) + "-t"
                        + std::to_string(mWhich) + "-" + std::to_string(i)).c_str());
                mMap->Put(CoreUtils::Box(String(key.string())),
                        CoreUtils::Box(String(std::to_string(i).c_str())));
            }
            return NOERROR;
        }

    private:
        IConcurrentHashMap* mMap;
        Integer mRound;
        Integer mWhich;
        Integer mEach;
    };

    for (Integer round = 0; round < ROUNDS; round++) {
        AutoPtr<IConcurrentHashMap> map;
        CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);
        ASSERT_TRUE(map != nullptr);

        AutoPtr<Thread> workers[THREADS];
        for (Integer t = 0; t < THREADS; t++) {
            AutoPtr<_Putting> one = new _Putting(map, round, t, EACH);
            ASSERT_EQ(NOERROR, one->Constructor());
            ASSERT_EQ(NOERROR, one->Start());
            workers[t] = one;
        }
        for (Integer t = 0; t < THREADS; t++) {
            ASSERT_EQ(NOERROR, workers[t]->Join());
        }

        Integer size = -1;
        EXPECT_EQ(NOERROR, map->GetSize(size));
        EXPECT_EQ(THREADS * EACH, size) << "round " << round;

        // Every pair, asked for once more by the thread that put it in.
        Integer missing = 0;
        for (Integer t = 0; t < THREADS; t++) {
            for (Integer i = 0; i < EACH; i++) {
                String key(("r" + std::to_string(round) + "-t"
                        + std::to_string(t) + "-" + std::to_string(i)).c_str());
                AutoPtr<IInterface> got;
                EXPECT_EQ(NOERROR, map->Get(CoreUtils::Box(String(key.string())), got));
                if (nullptr == got.Get()) {
                    missing++;
                    continue;
                }
                EXPECT_STREQ(std::to_string(i).c_str(),
                        CoreUtils::Unbox(ICharSequence::Probe(got)).string());
            }
        }
        EXPECT_EQ(0, missing) << "round " << round << ": a pair that was put in"
                << " is not to be found afterwards";
    }
}

//---- B276: the reference a slot is going to own is taken before the slot can
//     be seen to hold it ------------------------------------------------------
//
// A node that has just been swapped into a bucket is visible to every other
// thread at once, and one of them may take it out again and hand it to the
// limbo before the thread that put it there has raised its count. What keeps
// that from happening is that the count is raised BEFORE the swap (see
// CasTabAt/SetTabAt in ConcurrentHashMap.cpp). With the other order the last
// of those drops reaches zero while the bucket still points at the node, and
// the next reference taken on it is taken on memory nobody owns:
//
//   RefBase: IncStrong() called on 0x... after last strong ref
//   comort.so(RefBase::IncStrong) <- libcore.so(CasTabAt) <- PutVal
//
// This case has every thread putting pairs into and taking them out of its own
// four keys at once, so that a node is taken out while the thread that put it
// there is still on its way to raising the count.

namespace {

/** Puts pairs in and takes them out of a small set of buckets, at once. */
class MixedWorker276
    : public Thread
{
public:
    MixedWorker276(
        /* [in] */ IConcurrentHashMap* map,
        /* [in] */ Integer which,
        /* [in] */ Integer ops)
        : mMap(map)
        , mWhich(which)
        , mOps(ops)
    {}

    ECode Run() override
    {
        for (Integer i = 0; i < mOps; i++) {
            Integer k = mWhich * 4 + (i % 4);
            String key(("k" + std::to_string(k)).c_str());
            AutoPtr<IInterface> boxed = CoreUtils::Box(String(key.string()));
            if (0 == ((i + mWhich) % 3)) {
                AutoPtr<IInterface> was;
                mMap->Remove(boxed, &was);
            }
            else {
                AutoPtr<IInterface> ov;
                mMap->Put(boxed,
                        CoreUtils::Box(String(std::to_string(i).c_str())), &ov);
            }
        }
        return NOERROR;
    }

private:
    IConcurrentHashMap* mMap;
    Integer mWhich;
    Integer mOps;
};

/** Runs one round of that over a table of its own; answers the table. */
AutoPtr<IConcurrentHashMap> RunAMixedRound(
    /* [in] */ Integer threads,
    /* [in] */ Integer ops)
{
    AutoPtr<IConcurrentHashMap> map;
    CConcurrentHashMap::New(IID_IConcurrentHashMap, (IInterface**)&map);

    AutoPtr<Thread> workers[16];
    for (Integer t = 0; t < threads && t < 16; t++) {
        AutoPtr<MixedWorker276> one = new MixedWorker276(map, t, ops);
        one->Constructor();
        one->Start();
        workers[t] = one;
    }
    for (Integer t = 0; t < threads && t < 16; t++) {
        workers[t]->Join();
    }
    return map;
}

/** What the table counts, against what it can still be asked for. */
void AskWhatItCountsAndWhatItHolds(
    /* [in] */ IConcurrentHashMap* map,
    /* [in] */ Integer keys,
    /* [out] */ Integer& size,
    /* [out] */ Integer& present)
{
    size = -1;
    map->GetSize(size);
    present = 0;
    for (Integer k = 0; k < keys; k++) {
        String key(("k" + std::to_string(k)).c_str());
        Boolean there = false;
        map->ContainsKey(CoreUtils::Box(String(key.string())), there);
        if (there) {
            present++;
        }
    }
}

} // namespace

TEST(CConcurrentHashMapTest, PairsPutInAndTakenOutAtOnceFromTheSameBuckets)
{
    const Integer THREADS = 8;
    const Integer OPS = 400;
    const Integer ROUNDS = 40;

    for (Integer round = 0; round < ROUNDS; round++) {
        AutoPtr<IConcurrentHashMap> map = RunAMixedRound(THREADS, OPS);
        ASSERT_TRUE(map != nullptr);

        Integer size = -1;
        Integer present = 0;
        AskWhatItCountsAndWhatItHolds(map, THREADS * 4, size, present);
        /**
         * Every thread has stopped, so what is asked of it cannot come and go
         * any more: a table whose buckets still point at nodes nobody owns
         * answers with a crash long before this line (see the note above).
         */
        EXPECT_GE(present, 0) << "round " << round;
        EXPECT_GE(size, 0) << "round " << round;
    }
}

//---- B287: the bin a transfer looked at, then stepped over -----------------
//
// While a table is being moved into the next one, a bin is taken under its own
// lock and looked at once more: what was read before the lock was taken may
// have been moved by another pass in the meantime. When it no longer is the bin
// its head was, the pass has to come back to that bin - and it used to take a
// step forward instead (`advance = true`), so the bin was never looked at
// again and stayed in the old table, which is let go of at the end. The pairs
// in it were put in, and counted, and then were not there:
//
//   round 26: count says 22, 21 pairs can be found, 21 nodes in the table
//   B287LEFTOVER bins=1      (the old table still held one bin at commit)
//
// java's transfer() keeps the same check inside its synchronized block and
// does nothing more than look again ("if (tabAt(tab, i) == f)"), so the bin is
// retried rather than skipped.
//
// Same shape as above, and the question asked at the end is the one java
// answers exactly: once every thread has stopped, what the table counts has to
// be what it still holds.

TEST(CConcurrentHashMapTest,
        WhatItCountsIsWhatItCanStillBeAskedFor)
{
    const Integer THREADS = 8;
    const Integer OPS = 400;
    const Integer ROUNDS = 40;

    Integer mismatches = 0;
    for (Integer round = 0; round < ROUNDS; round++) {
        AutoPtr<IConcurrentHashMap> map = RunAMixedRound(THREADS, OPS);
        ASSERT_TRUE(map != nullptr);

        Integer size = -1;
        Integer present = 0;
        AskWhatItCountsAndWhatItHolds(map, THREADS * 4, size, present);
        if (present != size) {
            mismatches++;
        }
        EXPECT_EQ(present, size) << "round " << round
                << ": what it counts is not what it holds";
    }
    EXPECT_EQ(0, mismatches);
}

//---- B206: what the key refuses in a treeified bin -------------------------
//
// Nine keys of one hash tip a bin into a tree (the table has to hold
// MIN_TREEIFY_CAPACITY first - the fillers below bring it there), and the
// walk down the tree asks each key's own equals just the same: what it
// refuses comes out of the get.

namespace {

/** A key whose equals refuses, whatever it is asked about. */
class RefusingKey206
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

COMO_INTERFACE_IMPL_2(RefusingKey206, como::util::AbstractList, IList,
        IIterable);

/** A strict key of one fixed hash, so a bin of these treeifies. */
class StableKey206
    : public como::util::AbstractList
{
public:
    COMO_INTERFACE_DECL();

    StableKey206(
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
        StableKey206* that = (StableKey206*)como::util::IList::Probe(obj);
        if (nullptr == that) {
            result = false;
            return NOERROR;
        }
        result = mText.Equals(that->mText);
        return NOERROR;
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

private:
    String mText;
};

COMO_INTERFACE_IMPL_2(StableKey206, como::util::AbstractList, IList,
        IIterable);

static AutoPtr<IInterface> NewStableKey206(
    /* [in] */ const char* text)
{
    return static_cast<IInterface*>(static_cast<como::util::IList*>(
            new StableKey206(text)));
}

}  // namespace

TEST(ConcurrentHashMapTest, WhatTheKeysOwnEqualsRefusesComesOutOfATreeifiedBin)
{
    AutoPtr<IConcurrentHashMap> map;
    ASSERT_EQ(NOERROR, CConcurrentHashMap::New(IID_IConcurrentHashMap,
            (IInterface**)&map));
    AutoPtr<IInterface> gone;
    // The fillers bring the table up to MIN_TREEIFY_CAPACITY, so the nine
    // keys of one hash really do tip their bin into a tree.
    for (Integer i = 0; i < 64; i++) {
        AutoPtr<IInterface> fillerKey = CoreUtils::Box(1000 + i);
        AutoPtr<IInterface> fillerValue = CoreUtils::Box(i);
        ASSERT_EQ(NOERROR, map->Put(fillerKey.Get(), fillerValue.Get(), &gone));
    }
    for (Integer i = 0; i < 9; i++) {
        String text = "k" + String::ValueOf(i);
        AutoPtr<IInterface> key = NewStableKey206(text.string());
        AutoPtr<IInterface> value = CoreUtils::Box(i);
        ASSERT_EQ(NOERROR, map->Put(key.Get(), value.Get(), &gone));
    }

    AutoPtr<IInterface> asker = static_cast<IInterface*>(
            static_cast<como::util::IList*>(new RefusingKey206()));
    Boolean there = true;
    // The ask used to spin forever here (the tree walk took the read lock,
    // looked once, and came back round with the bin's first node still in
    // hand) and, once that was fixed, the key's own refusal was swallowed
    // into a plain "not there". Both are answered now: the ask comes back
    // with the refusal.
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            map->ContainsKey(asker.Get(), there));
}

// Removing many of them one by one has to hand back each old value: the
// B206 rewrite of the bin walk once dropped that delivery (size shrank,
// prev came back empty).
TEST(ConcurrentHashMapTest, RemovingManyKeepsHandingBackTheOldValues)
{
    AutoPtr<IConcurrentHashMap> table;
    ASSERT_EQ(NOERROR, CConcurrentHashMap::New(IID_IConcurrentHashMap,
            (IInterface**)&table));
    for (Integer j = 0; j < 512; j++) {
        AutoPtr<IInterface> key;
        CInteger::New(j, IID_IInteger, (IInterface**)&key);
        AutoPtr<IInterface> prev;
        ASSERT_EQ(NOERROR, table->Put(key.Get(), key.Get(), &prev));
    }
    Integer size = -1;
    ASSERT_EQ(NOERROR, IMap::Probe(table.Get())->GetSize(size));
    ASSERT_EQ(512, size);
    for (Integer j = 0; j < 8; j += 2) {
        AutoPtr<IInterface> key;
        CInteger::New(j, IID_IInteger, (IInterface**)&key);
        AutoPtr<IInterface> prev;
        ECode ec = table->Remove(key.Get(), &prev);
        fprintf(stderr, "DEBUG: remove %d ec=%d prev=%p\n", (int)j, (int)ec,
                (void*)prev.Get());
        EXPECT_EQ(NOERROR, ec);
        EXPECT_NE(nullptr, prev.Get());
    }
}
#include "como/core/SyncObject.h"

using como::core::SyncObject;
using como::util::IID_IMap;

/**
 * A map that refuses to say what stands at a key. How many pairs it holds
 * it answers plainly, so that the walk gets as far as the question that
 * refuses.
 */
class RefusingGetMap245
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
        return NOERROR;
    }

    ECode ContainsValue(
        /* [in] */ IInterface* value,
        /* [out] */ Boolean& result) override
    {
        result = false;
        return NOERROR;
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
        return NOERROR;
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
        return NOERROR;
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

COMO_INTERFACE_IMPL_1(RefusingGetMap245, SyncObject, IMap);

/**
 * B244: java's ConcurrentHashMap.equals asks the map it is given what
 * stands at each key, and a map that refuses has its refusal come out of
 * the equals. What this one answered was "not the same" out of a value
 * nobody wrote.
 */
TEST(ConcurrentHashMapTest, WhatARefusingMapComesOutOfEquals)
{
    AutoPtr<IConcurrentHashMap> map = Map5();
    ASSERT_NE(nullptr, map.Get());

    AutoPtr<RefusingGetMap245> refusing = new RefusingGetMap245();

    Boolean same = true;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
              map->Equals((IInterface*)(IMap*)refusing.Get(), same))
            << "the other map refuses and the equals says so";
}

//---- mutation testing: the capacities no case had built ------------------
//
// Two mutations of TableSizeFor left the whole binary green when this case was
// written: rounding up from c - 2 instead of c - 1 (which only shows at the
// smallest capacities - two places rounds up to two either way from three up)
// and stopping the fold at 8 bits (which only shows above 256 places). Neither
// capacity is built anywhere else here, so both are built and asked below.

TEST(CConcurrentHashMapTest, ATableOfTwoPlacesAndOnePastTwoHundredAndFiftySix)
{
    AutoPtr<IConcurrentHashMap> small;
    ASSERT_EQ(NOERROR, CConcurrentHashMap::New(2, IID_IConcurrentHashMap,
            (IInterface**)&small));
    for (Integer i = 1;  i <= 8;  i++) {
        EXPECT_EQ(NOERROR, small->Put(CoreUtils::Box(i), CoreUtils::Box(i * 10)));
    }
    Integer size = -1;
    EXPECT_EQ(NOERROR, small->GetSize(size));
    EXPECT_EQ(8, size);
    for (Integer i = 1;  i <= 8;  i++) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, small->Get(CoreUtils::Box(i), value));
        ASSERT_TRUE(value != nullptr) << "key " << i;
        Boolean same = false;
        EXPECT_EQ(NOERROR, IObject::Probe(value)->Equals(CoreUtils::Box(i * 10), same));
        EXPECT_TRUE(same) << "key " << i << " answers the wrong value";
    }

    AutoPtr<IConcurrentHashMap> big;
    ASSERT_EQ(NOERROR, CConcurrentHashMap::New(300, IID_IConcurrentHashMap,
            (IInterface**)&big));
    for (Integer i = 0;  i < 700;  i++) {
        EXPECT_EQ(NOERROR, big->Put(CoreUtils::Box(i), CoreUtils::Box(i * 2)));
    }
    Long count = -1;
    EXPECT_EQ(NOERROR, big->GetMappingCount(count));
    EXPECT_EQ(700ll, count);
    for (Integer i = 0;  i < 700;  i += 7) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, big->Get(CoreUtils::Box(i), value));
        ASSERT_TRUE(value != nullptr) << "key " << i;
        Boolean same = false;
        EXPECT_EQ(NOERROR, IObject::Probe(value)->Equals(CoreUtils::Box(i * 2), same));
        EXPECT_TRUE(same) << "key " << i << " answers the wrong value";
    }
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

/** A table to drive, made the way the cases make one. */
static AutoPtr<IConcurrentHashMap> NewConcurrentHashMap()
{
    AutoPtr<IConcurrentHashMap> map;
    EXPECT_EQ(NOERROR, CConcurrentHashMap::New(IID_IConcurrentHashMap,
            (IInterface**)&map));
    return map;
}

//---- The views a table answers do not keep it alive ------------------------
//
// A view holds the table it is a view of, so that a caller may keep the view
// after letting the table go. The table must not hold the view back: the two
// references would close a cycle that no count can break, and the table and
// everything in it would never be destroyed. While somebody holds the view,
// asking twice still answers that one.

TEST(CConcurrentHashMapTest, AViewHoldsTheTableButTheTableDoesNotHoldTheView)
{
    AutoPtr<IConcurrentHashMap> map = NewConcurrentHashMap();
    ASSERT_NE(nullptr, map.Get());
    EXPECT_EQ(NOERROR, map->Put(CoreUtils::Box(1), CoreUtils::Box(2)));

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

//---- A key that went through a tree comes out again ------------------------
//
// A bin holding eight keys of one hash, in a table large enough to allow it,
// is kept as a tree rather than as a chain. A key that lives in such a bin
// has to answer like any other: taken out by its key alone, and replaced by
// its key alone. The tree branch used to ask whether the value it found was
// nothing - which no pair of this table can be - so the pair stayed where it
// was and the caller was told there had been nothing there.

TEST(CConcurrentHashMapTest, AKeyThatWentThroughATreeComesOutAndIsReplaced)
{
    AutoPtr<IConcurrentHashMap> map;
    ASSERT_EQ(NOERROR, CConcurrentHashMap::New(IID_IConcurrentHashMap,
            (IInterface**)&map));

    // A bin is only allowed to become a tree once the table itself holds
    // MIN_TREEIFY_CAPACITY (64) slots; below that a crowded bin is grown.
    for (Integer i = 0; i < 64; i++) {
        ASSERT_EQ(NOERROR, map->Put(CoreUtils::Box(1000000 + i),
                CoreUtils::Box(i), nullptr));
    }

    // Every key of this family folds to one bin: the table takes
    // `h ^ (h >>> 16)` for the bucket, and `(s << 16) | (base ^ s)` folds to
    // `base` for every `s`.
    const Integer COUNT = 12;
    AutoPtr<IInterface> keys[COUNT];
    for (Integer i = 0; i < COUNT; i++) {
        keys[i] = CoreUtils::Box((i << 16) | (777 ^ i));
        ASSERT_EQ(NOERROR, map->Put(keys[i], CoreUtils::Box(i), nullptr));
    }

    AutoPtr<IInterface> gone;
    EXPECT_EQ(NOERROR, map->Remove(keys[3], &gone));
    ASSERT_NE(nullptr, gone.Get()) << "the value the key held comes back";
    EXPECT_EQ(3, CoreUtils::Unbox(IInteger::Probe(gone)));
    Boolean there = true;
    EXPECT_EQ(NOERROR, map->ContainsKey(keys[3], there));
    EXPECT_FALSE(there) << "the pair is really gone";

    AutoPtr<IInterface> before;
    EXPECT_EQ(NOERROR, map->Replace(keys[4], CoreUtils::Box(4444), &before));
    ASSERT_NE(nullptr, before.Get()) << "the value it held comes back";
    EXPECT_EQ(4, CoreUtils::Unbox(IInteger::Probe(before)));
    AutoPtr<IInterface> now;
    EXPECT_EQ(NOERROR, map->Get(keys[4], now));
    ASSERT_NE(nullptr, now.Get());
    EXPECT_EQ(4444, CoreUtils::Unbox(IInteger::Probe(now)));
}
