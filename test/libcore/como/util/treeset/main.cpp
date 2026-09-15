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
#include "como.util.CArrayList.h"
#include "como.util.CTreeSet.h"
#include "como.util.IComparator.h"
#include "como.util.ICollection.h"
#include "como.core.IInteger.h"
#include "como.util.INavigableSet.h"
#include "como.util.ISet.h"
#include "como.util.ISortedSet.h"
#include "como.util.ITreeSet.h"
#include "como.util.IIterator.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::util::CArrayList;
using como::util::CTreeSet;
using como::util::IComparator;
using como::util::ICollection;
using como::util::IID_ICollection;
using como::util::IID_ISortedSet;
using como::util::IID_ITreeSet;
using como::core::IInteger;
using como::util::INavigableSet;
using como::util::ISet;
using como::util::ISortedSet;
using como::util::ITreeSet;
using como::util::IIterator;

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

static AutoPtr<ITreeSet> NewTreeSet()
{
    AutoPtr<ITreeSet> set;
    CTreeSet::New(IID_ITreeSet, (IInterface**)&set);
    return set;
}

/** Walks the set and hands back the elements it met, in the order it met them. */
static Array<Integer> Walk(
    /* [in] */ ISet* set)
{
    Integer size;
    EXPECT_EQ(NOERROR, set->GetSize(size));
    Array<Integer> met(size);

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, set->GetIterator(it));
    Integer index = 0;
    Boolean hasNext;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        if (index < size) {
            met.Set(index, UnboxInt(obj));
        }
        ++index;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(size, index);
    return met;
}

TEST(TreeSetTest, TestIsRegisteredAsTreeSet)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());

    EXPECT_NE(nullptr, ISet::Probe(set.Get()));
    EXPECT_NE(nullptr, ISortedSet::Probe(set.Get()));
    EXPECT_NE(nullptr, INavigableSet::Probe(set.Get()));
}

TEST(TreeSetTest, TestEveryConstructor)
{
    AutoPtr<ITreeSet> empty;
    EXPECT_EQ(NOERROR, CTreeSet::New(IID_ITreeSet, (IInterface**)&empty));
    ASSERT_NE(nullptr, empty.Get());
    Boolean result;
    EXPECT_EQ(NOERROR, ISet::Probe(empty)->IsEmpty(result));
    EXPECT_TRUE(result);

    // The set of the elements of a collection.
    AutoPtr<ICollection> source;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_ICollection, (IInterface**)&source));
    for (Integer i = 0;  i < 100;  ++i) {
        EXPECT_EQ(NOERROR, source->Add(BoxInt(i)));
    }
    AutoPtr<ITreeSet> fromCollection;
    EXPECT_EQ(NOERROR, CTreeSet::New(source, IID_ITreeSet,
            (IInterface**)&fromCollection));
    ASSERT_NE(nullptr, fromCollection.Get());
    Integer size;
    EXPECT_EQ(NOERROR, ISet::Probe(fromCollection)->GetSize(size));
    EXPECT_EQ(100, size);

    // The set of the elements of a sorted set keeps the order of that set.
    AutoPtr<ISortedSet> asSortedSet = ISortedSet::Probe(fromCollection);
    ASSERT_NE(nullptr, asSortedSet.Get());
    AutoPtr<ITreeSet> fromSortedSet;
    EXPECT_EQ(NOERROR, CTreeSet::New(asSortedSet, IID_ITreeSet,
            (IInterface**)&fromSortedSet));
    ASSERT_NE(nullptr, fromSortedSet.Get());
    EXPECT_EQ(NOERROR, ISet::Probe(fromSortedSet)->GetSize(size));
    EXPECT_EQ(100, size);

    // The set whose order is the order of a stated comparator: no
    // comparator at all is the order of the elements themselves.
    AutoPtr<ITreeSet> fromComparator;
    EXPECT_EQ(NOERROR, CTreeSet::New((IComparator*)nullptr, IID_ITreeSet,
            (IInterface**)&fromComparator));
    ASSERT_NE(nullptr, fromComparator.Get());
    EXPECT_EQ(NOERROR, ISet::Probe(fromComparator)->IsEmpty(result));
    EXPECT_TRUE(result);
    for (Integer i = 10;  i > 0;  --i) {
        EXPECT_EQ(NOERROR, ISet::Probe(fromComparator)->Add(BoxInt(i)));
    }
    Array<Integer> met = Walk(ISet::Probe(fromComparator));
    ASSERT_EQ(10, met.GetLength());
    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(i + 1, met[i]) << "element " << i << " is out of order";
    }
}

TEST(TreeSetTest, TestElementsAreInOrder)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    // The elements are put in out of order, and are walked in order.
    const Integer given[] = { 50, 10, 90, 30, 70, 20, 80, 40, 60, 0 };
    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(NOERROR, asSet->Add(BoxInt(given[i])));
    }

    Array<Integer> met = Walk(asSet);
    ASSERT_EQ(10, met.GetLength());
    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(i * 10, met[i]) << "element " << i << " is out of order";
    }

    AutoPtr<ISortedSet> asSortedSet = ISortedSet::Probe(set);
    AutoPtr<IInterface> first, last;
    EXPECT_EQ(NOERROR, asSortedSet->First(first));
    EXPECT_EQ(NOERROR, asSortedSet->Last(last));
    EXPECT_EQ(0, UnboxInt(first));
    EXPECT_EQ(90, UnboxInt(last));

    // The order of a set that was given no comparator is the order of the
    // elements themselves.
    AutoPtr<IComparator> comparator;
    EXPECT_EQ(NOERROR, asSortedSet->Comparator(comparator));
    EXPECT_EQ(nullptr, comparator.Get());
}

TEST(TreeSetTest, TestSubSets)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    AutoPtr<ISortedSet> asSortedSet = ISortedSet::Probe(set);
    for (Integer i = 0;  i < 20;  ++i) {
        EXPECT_EQ(NOERROR, asSortedSet->Add(BoxInt(i)));
    }

    AutoPtr<ISortedSet> head, sub, tail;
    EXPECT_EQ(NOERROR, asSortedSet->HeadSet(BoxInt(5), head));
    EXPECT_EQ(NOERROR, asSortedSet->SubSet(BoxInt(5), BoxInt(10), sub));
    EXPECT_EQ(NOERROR, asSortedSet->TailSet(BoxInt(15), tail));

    Integer size;
    EXPECT_EQ(NOERROR, ISet::Probe(head)->GetSize(size));
    EXPECT_EQ(5, size);
    EXPECT_EQ(NOERROR, ISet::Probe(sub)->GetSize(size));
    EXPECT_EQ(5, size);
    EXPECT_EQ(NOERROR, ISet::Probe(tail)->GetSize(size));
    EXPECT_EQ(5, size);

    Array<Integer> met = Walk(ISet::Probe(sub));
    ASSERT_EQ(5, met.GetLength());
    for (Integer i = 0;  i < 5;  ++i) {
        EXPECT_EQ(i + 5, met[i]);
    }
}

TEST(TreeSetTest, TestNavigableOperations)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    AutoPtr<INavigableSet> asNavigableSet = INavigableSet::Probe(set);
    ASSERT_NE(nullptr, asNavigableSet.Get());
    for (Integer i = 0;  i < 20;  i += 2) {
        EXPECT_EQ(NOERROR, ISet::Probe(set)->Add(BoxInt(i)));
    }

    // One that is in the set is itself.
    AutoPtr<IInterface> found;
    EXPECT_EQ(NOERROR, asNavigableSet->Ceiling(BoxInt(5), found));
    EXPECT_EQ(6, UnboxInt(found));
    EXPECT_EQ(NOERROR, asNavigableSet->Floor(BoxInt(5), found));
    EXPECT_EQ(4, UnboxInt(found));
    EXPECT_EQ(NOERROR, asNavigableSet->Higher(BoxInt(6), found));
    EXPECT_EQ(8, UnboxInt(found));
    EXPECT_EQ(NOERROR, asNavigableSet->Lower(BoxInt(6), found));
    EXPECT_EQ(4, UnboxInt(found));

    // The ends of the set are dropped as they are handed back.
    EXPECT_EQ(NOERROR, asNavigableSet->PollFirst(found));
    EXPECT_EQ(0, UnboxInt(found));
    EXPECT_EQ(NOERROR, asNavigableSet->PollLast(found));
    EXPECT_EQ(18, UnboxInt(found));

    Integer size;
    EXPECT_EQ(NOERROR, ISet::Probe(set)->GetSize(size));
    EXPECT_EQ(8, size);
}

TEST(TreeSetTest, TestDuplicatesAreDroppedAndElementsRemoved)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    Boolean modified;
    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(NOERROR, asSet->Add(BoxInt(1), &modified));
        EXPECT_EQ(0 == i, modified);
    }
    Integer size;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(1, size);

    for (Integer i = 0;  i < 1000;  ++i) {
        EXPECT_EQ(NOERROR, asSet->Add(BoxInt(i)));
    }
    for (Integer i = 0;  i < 1000;  i += 3) {
        Boolean contained;
        EXPECT_EQ(NOERROR, asSet->Remove(BoxInt(i), &contained));
        EXPECT_TRUE(contained);
    }
    // A third of a thousand is three hundred and thirty four elements.
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(666, size);
}

TEST(TreeSetTest, TestLargeScaleAddWalkAndClear)
{
    const Integer count = 20000;
    AutoPtr<ITreeSet> set = NewTreeSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    // The elements are put in in an order that is not the order they are
    // walked in.
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, asSet->Add(BoxInt((i * 7919) % count)));
    }
    Integer size;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(count, size);

    Array<Integer> met = Walk(asSet);
    ASSERT_EQ(count, met.GetLength());
    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(i, met[i]) << "element " << i << " is out of order";
    }

    AutoPtr<ISortedSet> asSortedSet = ISortedSet::Probe(set);
    AutoPtr<IInterface> first, last;
    EXPECT_EQ(NOERROR, asSortedSet->First(first));
    EXPECT_EQ(NOERROR, asSortedSet->Last(last));
    EXPECT_EQ(0, UnboxInt(first));
    EXPECT_EQ(count - 1, UnboxInt(last));

    for (Integer i = 0;  i < count;  ++i) {
        Boolean contained;
        EXPECT_EQ(NOERROR, asSet->Contains(BoxInt(i), contained));
        EXPECT_TRUE(contained) << "element " << i << " was dropped";
    }

    EXPECT_EQ(NOERROR, asSet->Clear());
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(0, size);
}
