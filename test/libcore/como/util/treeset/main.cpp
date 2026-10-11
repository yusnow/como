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
#include "como.core.ICloneable.h"
#include "como.core.IInteger.h"
#include "como.util.INavigableSet.h"
#include "como.util.ISet.h"
#include "como.util.ISortedSet.h"
#include "como.util.ITreeSet.h"
#include "como.util.IIterator.h"
#include "libcore.h"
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
using como::core::ICloneable;
using como::core::IInteger;
using como::core::IID_IInteger;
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
    EXPECT_EQ(NOERROR, ISet::Probe(set)->GetSize(size));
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

/**
 * An end of a set that holds nothing is not there to be answered for: the
 * first and the last of it are errors to ask for, and what is taken from
 * either end of it is nothing.
 */
TEST(TreeSetTest, TestAnEndOfAnEmptySetIsNotThere)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());
    AutoPtr<INavigableSet> navigable = INavigableSet::Probe(set);
    ASSERT_NE(nullptr, navigable.Get());

    AutoPtr<IInterface> obj = BoxInt(-1);
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, ISortedSet::Probe(navigable)->First(obj));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, ISortedSet::Probe(navigable)->Last(obj));

    // What is taken from an end of an empty set is nothing, and it is not
    // an error to ask for it.
    obj = BoxInt(-1);
    EXPECT_EQ(NOERROR, navigable->PollFirst(obj));
    EXPECT_EQ(nullptr, obj.Get());
    obj = BoxInt(-1);
    EXPECT_EQ(NOERROR, navigable->PollLast(obj));
    EXPECT_EQ(nullptr, obj.Get());

    // What is sought near an element that is in the set is answered with
    // nothing when there is no such element in it.
    ISet::Probe(set)->Add(BoxInt(0));

    AutoPtr<IInterface> found = BoxInt(-1);
    EXPECT_EQ(NOERROR, navigable->Higher(BoxInt(0), found));
    EXPECT_EQ(nullptr, found.Get());
    found = BoxInt(-1);
    EXPECT_EQ(NOERROR, navigable->Lower(BoxInt(0), found));
    EXPECT_EQ(nullptr, found.Get());
    found = BoxInt(-1);
    EXPECT_EQ(NOERROR, navigable->Ceiling(BoxInt(1), found));
    EXPECT_EQ(nullptr, found.Get());
    found = BoxInt(-1);
    EXPECT_EQ(NOERROR, navigable->Floor(BoxInt(-1), found));
    EXPECT_EQ(nullptr, found.Get());
}

/**
 * What is sought near an element of the set is the one nearest to it in
 * the order of the set: the least one that is not less than it, the
 * greatest one that is not greater than it, and the ones either side of
 * it, whether that element is in the set or not.
 */
TEST(TreeSetTest, TestWhatIsSoughtIsTheNearestOneInOrder)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());
    AutoPtr<INavigableSet> navigable = INavigableSet::Probe(set);
    ASSERT_NE(nullptr, navigable.Get());

    for (Integer i = 0;  i < 10;  i += 2) {
        ISet::Probe(set)->Add(BoxInt(i));
    }

    // What is sought that is in the set is itself.
    AutoPtr<IInterface> found;
    EXPECT_EQ(NOERROR, navigable->Ceiling(BoxInt(4), found));
    EXPECT_EQ(4, UnboxInt(found));
    found = nullptr;
    EXPECT_EQ(NOERROR, navigable->Floor(BoxInt(4), found));
    EXPECT_EQ(4, UnboxInt(found));

    // What is either side of it is the next one along in that direction.
    found = nullptr;
    EXPECT_EQ(NOERROR, navigable->Higher(BoxInt(4), found));
    EXPECT_EQ(6, UnboxInt(found));
    found = nullptr;
    EXPECT_EQ(NOERROR, navigable->Lower(BoxInt(4), found));
    EXPECT_EQ(2, UnboxInt(found));

    // What is sought that is not in the set is the one nearest to it in
    // that direction.
    found = nullptr;
    EXPECT_EQ(NOERROR, navigable->Ceiling(BoxInt(5), found));
    EXPECT_EQ(6, UnboxInt(found));
    found = nullptr;
    EXPECT_EQ(NOERROR, navigable->Floor(BoxInt(5), found));
    EXPECT_EQ(4, UnboxInt(found));
    found = nullptr;
    EXPECT_EQ(NOERROR, navigable->Higher(BoxInt(5), found));
    EXPECT_EQ(6, UnboxInt(found));
    found = nullptr;
    EXPECT_EQ(NOERROR, navigable->Lower(BoxInt(5), found));
    EXPECT_EQ(4, UnboxInt(found));
}

/**
 * The set is walked from the end of it to the start of it, and the set
 * turned the other way round is a set of its own whose ends are the other
 * way round and whose walk goes the other way.
 */
TEST(TreeSetTest, TestTheSetIsWalkedEitherWayRound)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());
    AutoPtr<INavigableSet> navigable = INavigableSet::Probe(set);
    ASSERT_NE(nullptr, navigable.Get());

    for (Integer i = 0;  i < 5;  ++i) {
        ISet::Probe(set)->Add(BoxInt(i));
    }

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, navigable->GetDescendingIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Integer walked = 0;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(4 - walked, UnboxInt(obj));
        walked++;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(5, walked);

    // The set turned the other way round answers the other of its ends
    // for its first and its last.
    AutoPtr<INavigableSet> descending;
    EXPECT_EQ(NOERROR, navigable->DescendingSet(descending));
    ASSERT_NE(nullptr, descending.Get());

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, ISortedSet::Probe(descending)->First(obj));
    EXPECT_EQ(4, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, ISortedSet::Probe(descending)->Last(obj));
    EXPECT_EQ(0, UnboxInt(obj));

    Integer size = -1;
    EXPECT_EQ(NOERROR, ISet::Probe(descending)->GetSize(size));
    EXPECT_EQ(5, size);

    // Its walk is the walk of the set the other way round.
    AutoPtr<IIterator> back;
    EXPECT_EQ(NOERROR, descending->GetIterator(back));
    ASSERT_NE(nullptr, back.Get());
    walked = 0;
    EXPECT_EQ(NOERROR, back->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj2;
        EXPECT_EQ(NOERROR, back->Next(obj2));
        EXPECT_EQ(4 - walked, UnboxInt(obj2));
        walked++;
        EXPECT_EQ(NOERROR, back->HasNext(hasNext));
    }
    EXPECT_EQ(5, walked);

    // What is put in the one is put in the other one, for the two of them
    // are one set.
    EXPECT_EQ(NOERROR, ISet::Probe(descending)->Add(BoxInt(9)));
    EXPECT_EQ(NOERROR, ISortedSet::Probe(descending)->First(obj));
    EXPECT_EQ(9, UnboxInt(obj));
    Boolean contained = false;
    EXPECT_EQ(NOERROR, ISet::Probe(set)->Contains(BoxInt(9), contained));
    EXPECT_TRUE(contained);
}

/**
 * A part of the set is a window on the set: it answers for what the set
 * holds between the two ends of it, what is put in it is put in the set,
 * and what is taken out of it is taken out of the set.
 */
TEST(TreeSetTest, TestAPartOfTheSetIsAWindowOnIt)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());
    AutoPtr<INavigableSet> navigable = INavigableSet::Probe(set);
    ASSERT_NE(nullptr, navigable.Get());

    for (Integer i = 0;  i <= 10;  ++i) {
        ISet::Probe(set)->Add(BoxInt(i));
    }

    // The part of the set from one element up to another one holds what
    // is between them, with the ends taken in or left out as they are
    // asked for.
    AutoPtr<INavigableSet> middle;
    EXPECT_EQ(NOERROR, navigable->SubSet(BoxInt(3), true, BoxInt(7), false,
            middle));
    ASSERT_NE(nullptr, middle.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, ISet::Probe(middle)->GetSize(size));
    EXPECT_EQ(4, size);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, ISortedSet::Probe(middle)->First(obj));
    EXPECT_EQ(3, UnboxInt(obj));
    obj = nullptr;
    EXPECT_EQ(NOERROR, ISortedSet::Probe(middle)->Last(obj));
    EXPECT_EQ(6, UnboxInt(obj));

    // What is put in the part is put in the set, when it is in the part;
    // what is not in it is refused.
    EXPECT_EQ(NOERROR, ISet::Probe(middle)->Add(BoxInt(5)));
    Boolean contained = false;
    EXPECT_EQ(NOERROR, ISet::Probe(set)->Contains(BoxInt(5), contained));
    EXPECT_TRUE(contained);

    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION,
            ISet::Probe(middle)->Add(BoxInt(20)));

    // What is taken out of the part is taken out of the set.
    EXPECT_EQ(NOERROR, ISet::Probe(middle)->Remove(BoxInt(3), &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, ISet::Probe(set)->Contains(BoxInt(3), contained));
    EXPECT_FALSE(contained);

    // The part of the set before an element, and the part of it from an
    // element on, are windows on it in the same way.
    AutoPtr<INavigableSet> head;
    EXPECT_EQ(NOERROR, navigable->HeadSet(BoxInt(2), true, head));
    ASSERT_NE(nullptr, head.Get());
    EXPECT_EQ(NOERROR, ISet::Probe(head)->GetSize(size));
    EXPECT_EQ(3, size);

    AutoPtr<INavigableSet> tail;
    EXPECT_EQ(NOERROR, navigable->TailSet(BoxInt(9), true, tail));
    ASSERT_NE(nullptr, tail.Get());
    EXPECT_EQ(NOERROR, ISet::Probe(tail)->GetSize(size));
    EXPECT_EQ(2, size);

    // Emptying the window empties what it is a window of.
    AutoPtr<INavigableSet> all;
    EXPECT_EQ(NOERROR, navigable->HeadSet(BoxInt(11), true, all));
    ASSERT_NE(nullptr, all.Get());
    EXPECT_EQ(NOERROR, ISet::Probe(all)->Clear());
    EXPECT_EQ(NOERROR, ISet::Probe(set)->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * Nothing is not an element of the set: it cannot be compared with what
 * the set holds, so it is not put in it, it is not answered for and it is
 * not taken out of it.
 */
TEST(TreeSetTest, TestNothingIsNotAnElementOfTheSet)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());
    ISet::Probe(set)->Add(BoxInt(1));

    Boolean changed = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, ISet::Probe(set)->Add(nullptr,
            &changed));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, ISet::Probe(set)->Remove(nullptr,
            &changed));

    Boolean contained = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, ISet::Probe(set)->Contains(nullptr,
            contained));

    // Nothing was put in the set, nor taken out of it.
    Integer size = -1;
    EXPECT_EQ(NOERROR, ISet::Probe(set)->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * The elements of the set are handed out as an array, in the order the set
 * holds them, and they are handed out as what they are asked to be handed
 * out as.
 */
TEST(TreeSetTest, TestTheSetIsHandedOutAsAnArray)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());
    ISet::Probe(set)->Add(BoxInt(3));
    ISet::Probe(set)->Add(BoxInt(1));
    ISet::Probe(set)->Add(BoxInt(2));

    AutoPtr<ISet> asSet = ISet::Probe(set);
    ASSERT_NE(nullptr, asSet.Get());

    Array<IInterface*> objs;
    Array<IInterface*>* objsHeld = nullptr;
    EXPECT_EQ(NOERROR, asSet->ToArray(&objsHeld));
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
    ASSERT_EQ(3, objs.GetLength());
    EXPECT_EQ(1, UnboxInt(objs[0]));
    EXPECT_EQ(2, UnboxInt(objs[1]));
    EXPECT_EQ(3, UnboxInt(objs[2]));

    Array<IInterface*> ints;
    Array<IInterface*>* intsHeld = nullptr;
    EXPECT_EQ(NOERROR, asSet->ToArray(como::core::IID_IInteger, &intsHeld));
    if (nullptr != intsHeld) { ints = *intsHeld; delete intsHeld; }
    ASSERT_EQ(3, ints.GetLength());
    EXPECT_EQ(1, UnboxInt(ints[0]));
    EXPECT_EQ(3, UnboxInt(ints[2]));
}

/**
 * The whole of another collection is put in the set, and the whole of it
 * is taken out again; what is kept of it is what the other one holds too.
 */
TEST(TreeSetTest, TestTheWholeOfACollectionIsPutInAndTakenOut)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());
    AutoPtr<ISet> asSet = ISet::Probe(set);
    ASSERT_NE(nullptr, asSet.Get());

    asSet->Add(BoxInt(0));
    asSet->Add(BoxInt(2));

    AutoPtr<ITreeSet> other = NewTreeSet();
    AutoPtr<ISet> asOther = ISet::Probe(other);
    asOther->Add(BoxInt(2));
    asOther->Add(BoxInt(4));
    asOther->Add(BoxInt(6));

    Boolean changed = false;
    EXPECT_EQ(NOERROR, asSet->AddAll(ICollection::Probe(asOther), &changed));
    EXPECT_TRUE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(4, size);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, asSet->ContainsAll(ICollection::Probe(asOther),
            contained));
    EXPECT_TRUE(contained);

    // A collection of nothing is nothing new to the set.
    AutoPtr<ITreeSet> none = NewTreeSet();
    EXPECT_EQ(NOERROR, asSet->AddAll(ICollection::Probe(none), &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(4, size);

    // What is taken out is what the other collection holds, and what is
    // kept is what it holds too.
    EXPECT_EQ(NOERROR, asSet->RemoveAll(ICollection::Probe(asOther), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(1, size);

    asSet->Add(BoxInt(4));
    EXPECT_EQ(NOERROR, asSet->RetainAll(ICollection::Probe(asOther), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, asSet->Contains(BoxInt(4), contained));
    EXPECT_TRUE(contained);

    // A collection that is not there is not one that can be put in.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, asSet->AddAll(nullptr));
}

/**
 * The walk of the set takes out what it hands back, and a change of the
 * set that the walk did not make is one the walk is told about rather than
 * walking on over it.
 */
TEST(TreeSetTest, TestTheWalkTakesOutWhatItHandsBack)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());
    AutoPtr<ISet> asSet = ISet::Probe(set);
    ASSERT_NE(nullptr, asSet.Get());

    for (Integer i = 0;  i < 5;  ++i) {
        asSet->Add(BoxInt(i));
    }

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, asSet->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    Integer walked = 0;
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(walked, UnboxInt(obj));
        walked++;
        EXPECT_EQ(NOERROR, it->Remove());
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(5, walked);
    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(0, size);

    // A change of the set that the walk did not make is one the walk is
    // told about.
    asSet->Add(BoxInt(1));
    AutoPtr<IIterator> stale;
    EXPECT_EQ(NOERROR, asSet->GetIterator(stale));
    EXPECT_EQ(NOERROR, asSet->Add(BoxInt(2)));
    AutoPtr<IInterface> obj;
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION,
            stale->Next(obj));

    // A walk of a set that holds nothing has nothing in it.
    AutoPtr<ITreeSet> none = NewTreeSet();
    AutoPtr<IIterator> empty;
    EXPECT_EQ(NOERROR, ISet::Probe(none)->GetIterator(empty));
    EXPECT_EQ(NOERROR, empty->HasNext(hasNext));
    EXPECT_FALSE(hasNext);
}

/**
 * The clone of the set is a set of its own: it holds what the set it was
 * made from holds, in the same order, and what is put in one of them is
 * not put in the other one.
 */
TEST(TreeSetTest, TestTheCloneIsASetOfItsOwn)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());
    ISet::Probe(set)->Add(BoxInt(3));
    ISet::Probe(set)->Add(BoxInt(1));
    ISet::Probe(set)->Add(BoxInt(2));

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(set);
    ASSERT_NE(nullptr, cloneable.Get());

    AutoPtr<IInterface> cloned;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_ITreeSet, &cloned));
    AutoPtr<ITreeSet> clone = ITreeSet::Probe(cloned);
    ASSERT_NE(nullptr, clone.Get());
    EXPECT_NE(clone.Get(), set.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, ISet::Probe(clone)->GetSize(size));
    EXPECT_EQ(3, size);

    // The clone holds the elements in the order the set held them.
    Array<Integer> walked = Walk(ISet::Probe(clone));
    ASSERT_EQ(3, walked.GetLength());
    EXPECT_EQ(1, walked[0]);
    EXPECT_EQ(2, walked[1]);
    EXPECT_EQ(3, walked[2]);

    // What is put in the clone is not put in the set it was made from,
    // nor the other way round.
    ISet::Probe(clone)->Add(BoxInt(9));
    Boolean contained = true;
    EXPECT_EQ(NOERROR, ISet::Probe(set)->Contains(BoxInt(9), contained));
    EXPECT_FALSE(contained);

    ISet::Probe(set)->Add(BoxInt(8));
    EXPECT_EQ(NOERROR, ISet::Probe(clone)->Contains(BoxInt(8), contained));
    EXPECT_FALSE(contained);
}

/**
 * The set is described in words: the elements of it are named one after
 * another in the order it holds them, and a set of no elements is named as
 * one of none.
 */
TEST(TreeSetTest, TestTheSetIsDescribed)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());

    AutoPtr<IObject> object = IObject::Probe(set);
    ASSERT_NE(nullptr, object.Get());

    String desc;
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("[]", desc.string());

    ISet::Probe(set)->Add(BoxInt(3));
    ISet::Probe(set)->Add(BoxInt(1));
    ISet::Probe(set)->Add(BoxInt(2));
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("[1, 2, 3]", desc.string());
}

//-------------------------------------------------------------------------
// A part of the set asked for with one end missing.
//
// TreeMap::SubMap / HeadMap / TailMap refuse an end that is nothing: their
// first lines are "if the key is nothing, E_NULL_POINTER_EXCEPTION". Inside
// the map, "nothing" means unbounded, so the public calls have to say no to
// it - that distinction is what separates the outside view from the inside
// one, and Java draws the same line (TreeMap.headMap(null) throws
// NullPointerException).
//
// TreeSet hands the request straight to the map without asking what came
// back, so something that ought to be refused is answered NOERROR instead,
// and what it hands over is a TreeSet whose map is nothing at all.
//-------------------------------------------------------------------------

TEST(TreeSetTest, APartOfTheSetAskedForWithOneEndMissingIsRefused)
{
    AutoPtr<ITreeSet> set = NewTreeSet();
    ASSERT_NE(nullptr, set.Get());
    for (Integer i = 0; i < 10; ++i) {
        ASSERT_EQ(NOERROR, ISet::Probe(set)->Add(BoxInt(i)));
    }

    AutoPtr<ISortedSet> asSortedSet = ISortedSet::Probe(set);
    ASSERT_NE(nullptr, asSortedSet.Get());
    AutoPtr<INavigableSet> asNavigable = INavigableSet::Probe(set);
    ASSERT_NE(nullptr, asNavigable.Get());

    AutoPtr<ISortedSet> sortedView;
    AutoPtr<INavigableSet> navigableView;

    // The three sorted-set views, asked for with an end that is nothing.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asSortedSet->HeadSet(nullptr, sortedView))
            << "a head set reaching up to nothing in particular";
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asSortedSet->TailSet(nullptr, sortedView))
            << "a tail set reaching down to nothing in particular";
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asSortedSet->SubSet(nullptr, BoxInt(5), sortedView))
            << "a sub set beginning nowhere in particular";
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asSortedSet->SubSet(BoxInt(5), nullptr, sortedView))
            << "a sub set ending nowhere in particular";

    // The navigable ones also say which end is included, but neither end
    // is allowed to be nothing either.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asNavigable->HeadSet(nullptr, true, navigableView))
            << "a head set reaching up to nothing, that end included";
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asNavigable->TailSet(nullptr, true, navigableView))
            << "a tail set reaching down to nothing, that end included";
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asNavigable->SubSet(nullptr, true, BoxInt(5), true, navigableView))
            << "a sub set beginning nowhere in particular";
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            asNavigable->SubSet(BoxInt(5), true, nullptr, true, navigableView))
            << "a sub set ending nowhere in particular";

    // Being refused changes nothing. The set is still the ten numbers it
    // was, and a part of it asked for properly is still made.
    Integer size = -1;
    EXPECT_EQ(NOERROR, ISet::Probe(set)->GetSize(size));
    EXPECT_EQ(10, size) << "the set itself is untouched by being refused";

    AutoPtr<ISortedSet> stillWorks;
    EXPECT_EQ(NOERROR, asSortedSet->SubSet(BoxInt(3), BoxInt(6), stillWorks));
    ASSERT_NE(nullptr, stillWorks.Get());
    EXPECT_EQ(NOERROR, ISet::Probe(stillWorks)->GetSize(size));
    EXPECT_EQ(3, size) << "3, 4, 5";
}

//-------------------------------------------------------------------------
// What a TreeSet answers when it is asked whether it is another.
//
// These follow java/util/AbstractSet.equals and .hashCode, which TreeSet
// inherits; harmony-tests TreeSetTest.test_equals is not among the cases
// migrated so far. Set equality is not list equality: it asks only for the
// same SIZE and that it CONTAIN EVERY ONE of the other's elements, so the
// order the elements are kept in cannot enter into it - whereas for a list
// that order was the whole of it.
//-------------------------------------------------------------------------

/** Whether one object answers that it is the same as another. */
static ECode AskWhetherSame(
    /* [in] */ IInterface* one,
    /* [in] */ IInterface* other,
    /* [out] */ Boolean& same)
{
    AutoPtr<IObject> first = IObject::Probe(one);
    if (nullptr == first.Get()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return first->Equals(other, same);
}

/** The number an object hashes to. */
static ECode HashOf(
    /* [in] */ IInterface* obj,
    /* [out] */ Long& hash)
{
    AutoPtr<IObject> object = IObject::Probe(obj);
    if (nullptr == object.Get()) {
        return como::core::E_NULL_POINTER_EXCEPTION;
    }
    return object->GetHashCode(hash);
}

TEST(TreeSetTest, WhatATreeSetAnswersWhenAskedWhetherItIsAnother)
{
    AutoPtr<ITreeSet> numbers = NewTreeSet();
    ASSERT_NE(nullptr, numbers.Get());
    for (Integer i = 0; i < 5; ++i) {
        ASSERT_EQ(NOERROR, ISet::Probe(numbers)->Add(BoxInt(i)));  // 0 1 2 3 4
    }

    // The same five numbers, put in backwards. Another set is another
    // object, but a set keeps no order to differ in - so these two answer
    // that they are one and the same.
    AutoPtr<ITreeSet> backwards = NewTreeSet();
    ASSERT_NE(nullptr, backwards.Get());
    for (Integer i = 4; i >= 0; --i) {
        ASSERT_EQ(NOERROR, ISet::Probe(backwards)->Add(BoxInt(i)));
    }

    Boolean same = false;
    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, backwards, same));
    EXPECT_TRUE(same) << "a set keeps no order, so order cannot set it apart";

    Long hash = -1, backwardsHash = -2;
    ASSERT_EQ(NOERROR, HashOf(numbers, hash));
    ASSERT_EQ(NOERROR, HashOf(backwards, backwardsHash));
    EXPECT_EQ(hash, backwardsHash) << "and therefore hashes alike";

    // A set's hash sums the hashes of the elements it holds, beginning at
    // nothing - so a set holding nothing hashes to nothing. That is how it
    // differs from a list, whose hash begins at one.
    AutoPtr<ITreeSet> empty = NewTreeSet();
    ASSERT_NE(nullptr, empty.Get());

    AutoPtr<ITreeSet> alsoEmpty = NewTreeSet();
    ASSERT_NE(nullptr, alsoEmpty.Get());

    Long emptyHash = -3;
    ASSERT_EQ(NOERROR, HashOf(empty, emptyHash));
    EXPECT_EQ(0, emptyHash) << "what a set holding nothing hashes to";
    EXPECT_EQ(NOERROR, AskWhetherSame(empty, alsoEmpty, same));
    EXPECT_TRUE(same) << "a set holding nothing is the same as another";

    // Size comes first: holding four of the five is not the same set, even
    // though every element it does hold is one of this one's.
    AutoPtr<ITreeSet> fewer = NewTreeSet();
    ASSERT_NE(nullptr, fewer.Get());
    for (Integer i = 0; i < 4; ++i) {
        ASSERT_EQ(NOERROR, ISet::Probe(fewer)->Add(BoxInt(i)));
    }
    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, fewer, same));
    EXPECT_FALSE(same) << "a smaller set is not the same set";
    EXPECT_EQ(NOERROR, AskWhetherSame(fewer, numbers, same));
    EXPECT_FALSE(same) << "and neither way round";

    // Nor is one that holds a number this one does not.
    AutoPtr<ITreeSet> wider = NewTreeSet();
    ASSERT_NE(nullptr, wider.Get());
    for (Integer i = 0; i < 5; ++i) {
        ASSERT_EQ(NOERROR, ISet::Probe(wider)->Add(BoxInt(i)));
    }
    ASSERT_EQ(NOERROR, ISet::Probe(wider)->Add(BoxInt(99)));
    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, wider, same));
    EXPECT_FALSE(same) << "a set holding one more is not the same set";

    // Nothing at all is no set, and neither is a number.
    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, nullptr, same));
    EXPECT_FALSE(same) << "a set is not the same as nothing";
    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, BoxInt(0), same));
    EXPECT_FALSE(same) << "a set is not the same as a number";

    EXPECT_EQ(NOERROR, AskWhetherSame(numbers, numbers, same));
    EXPECT_TRUE(same) << "a set is the same as itself";
}
