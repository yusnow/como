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
#include "como.util.CArrayList.h"
#include "como.util.CHashSet.h"
#include "como.util.ICollection.h"
#include "como.util.IHashSet.h"
#include "como.util.IIterator.h"
#include "como.util.ISet.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::IInteger;
using como::util::CArrayList;
using como::util::CHashSet;
using como::util::ICollection;
using como::util::IHashSet;
using como::util::IID_ICollection;
using como::util::IID_IHashSet;
using como::util::IIterator;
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

static AutoPtr<IHashSet> NewHashSet()
{
    AutoPtr<IHashSet> set;
    CHashSet::New(IID_IHashSet, (IInterface**)&set);
    return set;
}

/** Counts what an iterator hands back, and unboxes every element of it. */
static Integer CountByIterating(
    /* [in] */ ISet* set)
{
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, set->GetIterator(it));
    Integer count = 0;
    Boolean hasNext;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        EXPECT_NE(nullptr, obj.Get());
        ++count;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    return count;
}

TEST(HashSetTest, TestIsRegisteredAsHashSet)
{
    AutoPtr<IHashSet> set = NewHashSet();
    ASSERT_NE(nullptr, set.Get());

    // A hash set is also a plain set and a collection.
    EXPECT_NE(nullptr, ISet::Probe(set.Get()));
    EXPECT_NE(nullptr, ICollection::Probe(set.Get()));
}

TEST(HashSetTest, TestEveryConstructor)
{
    AutoPtr<IHashSet> empty;
    EXPECT_EQ(NOERROR, CHashSet::New(IID_IHashSet, (IInterface**)&empty));
    ASSERT_NE(nullptr, empty.Get());
    Boolean result;
    EXPECT_EQ(NOERROR, empty->IsEmpty(result));
    EXPECT_TRUE(result);

    // The set of a collection: the elements of the collection are the
    // elements of the set.
    AutoPtr<ICollection> source;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_ICollection, (IInterface**)&source));
    for (Integer i = 0;  i < 100;  ++i) {
        EXPECT_EQ(NOERROR, source->Add(BoxInt(i)));
    }
    AutoPtr<IHashSet> fromCollection;
    EXPECT_EQ(NOERROR, CHashSet::New(source, IID_IHashSet,
            (IInterface**)&fromCollection));
    ASSERT_NE(nullptr, fromCollection.Get());
    Integer size;
    EXPECT_EQ(NOERROR, fromCollection->GetSize(size));
    EXPECT_EQ(100, size);

    // The set of a stated room, of a stated room and load factor, and of a
    // stated room, load factor and dummy.
    AutoPtr<IHashSet> sized;
    EXPECT_EQ(NOERROR, CHashSet::New(1, IID_IHashSet, (IInterface**)&sized));
    ASSERT_NE(nullptr, sized.Get());
    EXPECT_EQ(NOERROR, sized->IsEmpty(result));
    EXPECT_TRUE(result);

    AutoPtr<IHashSet> loaded;
    EXPECT_EQ(NOERROR, CHashSet::New(2, 2.0f, IID_IHashSet,
            (IInterface**)&loaded));
    ASSERT_NE(nullptr, loaded.Get());
    EXPECT_EQ(NOERROR, loaded->IsEmpty(result));
    EXPECT_TRUE(result);

    AutoPtr<IHashSet> dummy;
    EXPECT_EQ(NOERROR, CHashSet::New(2, 2.0f, true, IID_IHashSet,
            (IInterface**)&dummy));
    ASSERT_NE(nullptr, dummy.Get());
    EXPECT_EQ(NOERROR, dummy->IsEmpty(result));
    EXPECT_TRUE(result);
}

TEST(HashSetTest, TestAddContainsAndRemove)
{
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    Boolean modified;
    EXPECT_EQ(NOERROR, asSet->Add(BoxInt(1), &modified));
    EXPECT_TRUE(modified);

    // An element that is in the set already is not a change.
    EXPECT_EQ(NOERROR, asSet->Add(BoxInt(1), &modified));
    EXPECT_FALSE(modified);

    Integer size;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(1, size);

    Boolean contained;
    EXPECT_EQ(NOERROR, asSet->Contains(BoxInt(1), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, asSet->Contains(BoxInt(2), contained));
    EXPECT_FALSE(contained);

    EXPECT_EQ(NOERROR, asSet->Remove(BoxInt(2), &contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, asSet->Remove(BoxInt(1), &contained));
    EXPECT_TRUE(contained);

    EXPECT_EQ(NOERROR, asSet->IsEmpty(contained));
    EXPECT_TRUE(contained);

    EXPECT_EQ(NOERROR, asSet->Add(BoxInt(7)));
    EXPECT_EQ(NOERROR, asSet->Clear());
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(0, size);
}

TEST(HashSetTest, TestNullIsAnElement)
{
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    EXPECT_EQ(NOERROR, asSet->Add(nullptr));

    Boolean contained;
    EXPECT_EQ(NOERROR, asSet->Contains(nullptr, contained));
    EXPECT_TRUE(contained);

    Integer size;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(1, size);

    EXPECT_EQ(NOERROR, asSet->Remove(nullptr, &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(0, size);
}

TEST(HashSetTest, TestIteratorRemovesElements)
{
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);
    for (Integer i = 0;  i < 200;  ++i) {
        EXPECT_EQ(NOERROR, asSet->Add(BoxInt(i)));
    }

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, asSet->GetIterator(it));
    Boolean hasNext;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        if (0 == UnboxInt(obj) % 2) {
            EXPECT_EQ(NOERROR, it->Remove());
        }
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }

    Integer size;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(100, size);
    for (Integer i = 1;  i < 200;  i += 2) {
        Boolean contained;
        EXPECT_EQ(NOERROR, asSet->Contains(BoxInt(i), contained));
        EXPECT_TRUE(contained) << "odd element " << i << " was dropped";
    }
    for (Integer i = 0;  i < 200;  i += 2) {
        Boolean contained;
        EXPECT_EQ(NOERROR, asSet->Contains(BoxInt(i), contained));
        EXPECT_FALSE(contained) << "even element " << i << " was kept";
    }
}

TEST(HashSetTest, TestBulkOperations)
{
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);
    for (Integer i = 0;  i < 50;  ++i) {
        EXPECT_EQ(NOERROR, asSet->Add(BoxInt(i)));
    }

    AutoPtr<ICollection> more;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_ICollection, (IInterface**)&more));
    for (Integer i = 50;  i < 60;  ++i) {
        EXPECT_EQ(NOERROR, more->Add(BoxInt(i)));
    }
    Boolean changed;
    EXPECT_EQ(NOERROR, asSet->AddAll(more, &changed));
    EXPECT_TRUE(changed);
    Integer size;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(60, size);

    Boolean result;
    EXPECT_EQ(NOERROR, asSet->ContainsAll(more, result));
    EXPECT_TRUE(result);

    // What is kept is what the given collection holds.
    EXPECT_EQ(NOERROR, asSet->RetainAll(more, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(10, size);
    EXPECT_EQ(NOERROR, asSet->RemoveAll(more, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asSet->IsEmpty(result));
    EXPECT_TRUE(result);

    // The elements of the set as an array.
    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(NOERROR, asSet->Add(BoxInt(i)));
    }
    Array<IInterface*> objs;
    EXPECT_EQ(NOERROR, asSet->ToArray(&objs));
    EXPECT_EQ(10, objs.GetLength());
    Long sum = 0;
    for (Integer i = 0;  i < objs.GetLength();  ++i) {
        sum += UnboxInt(objs[i]);
    }
    EXPECT_EQ(45LL, sum);
}

TEST(HashSetTest, TestEqualsAndHashCode)
{
    AutoPtr<IHashSet> one = NewHashSet();
    AutoPtr<IHashSet> two = NewHashSet();
    for (Integer i = 0;  i < 100;  ++i) {
        EXPECT_EQ(NOERROR, one->Add(BoxInt(i)));
        EXPECT_EQ(NOERROR, two->Add(BoxInt(i)));
    }

    Boolean result;
    EXPECT_EQ(NOERROR, one->Equals(two, result));
    EXPECT_TRUE(result);

    Long hashOne, hashTwo;
    EXPECT_EQ(NOERROR, one->GetHashCode(hashOne));
    EXPECT_EQ(NOERROR, two->GetHashCode(hashTwo));
    EXPECT_EQ(hashOne, hashTwo);

    // One element more, and the two are no longer the same set.
    EXPECT_EQ(NOERROR, two->Add(BoxInt(1000)));
    EXPECT_EQ(NOERROR, one->Equals(two, result));
    EXPECT_FALSE(result);

    // A set is never the same as the thing that is not a set.
    EXPECT_EQ(NOERROR, one->Equals(BoxInt(1), result));
    EXPECT_FALSE(result);
}

TEST(HashSetTest, TestLargeScaleAddRemoveAndWalk)
{
    const Integer count = 20000;
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    // The set is refitted more than once while it is filled.
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, asSet->Add(BoxInt(i)));
    }
    Integer size;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(count, size);
    EXPECT_EQ(count, CountByIterating(asSet));

    // Every element is still found, and every element is found once.
    Long sum = 0;
    for (Integer i = 0;  i < count;  ++i) {
        Boolean contained;
        EXPECT_EQ(NOERROR, asSet->Contains(BoxInt(i), contained));
        EXPECT_TRUE(contained) << "element " << i << " was dropped";
        sum += i;
    }

    // Dropping every other element leaves every other element in.
    for (Integer i = 0;  i < count;  i += 2) {
        Boolean contained;
        EXPECT_EQ(NOERROR, asSet->Remove(BoxInt(i), &contained));
        EXPECT_TRUE(contained);
    }
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(count / 2, size);
    EXPECT_EQ(count / 2, CountByIterating(asSet));

    Long kept = 0;
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, asSet->GetIterator(it));
    Boolean hasNext;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        kept += UnboxInt(obj);
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    Long oddSum = 0;
    for (Integer i = 1;  i < count;  i += 2) {
        oddSum += i;
    }
    EXPECT_EQ(oddSum, kept);

    EXPECT_EQ(NOERROR, asSet->Clear());
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(0, size);
}
