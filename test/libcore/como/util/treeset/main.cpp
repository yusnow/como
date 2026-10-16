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
#include "como.core.ICharSequence.h"
#include "como.util.IArrayList.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <comoobj.h>
#include <vector>
#include <string>
#include <cstdlib>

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

/* Batch 34: value-for-value against Android's java.util.TreeSet.
   Oracle: and15/java/util/{TreeSet,TreeMap,AbstractSet,AbstractMap,
   AbstractCollection}.java (package renamed + "import java.util.*;");
   probe TS34.java gave 5251 rows. Generated by
   /home/xilong/hd8t/tmp/append_ts.py - do not edit by hand. */
#include <cstdlib>
#include <string>
#include <vector>

using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;

namespace {

/** An ECode -> the name java gives it. */
static String NameOf(
    /* [in] */ ECode ec);

/**
 * String::ValueOf only takes a Char or an Array<Char>: hand it an
 * Integer and it silently reads the number as a code point - 0
 * comes out as an empty string, 3 as an invisible control
 * character. Numbers always go through Format.
 */
static String SayInt(
    /* [in] */ Integer v)
{
    return String::Format("%d", v);
}

static String SayLong(
    /* [in] */ Long v)
{
    return String::Format("%lld", v);
}

/** One integer out of "a:b:c" ("~" means null), boxed as IInterface*. */
static AutoPtr<IInterface> BoxFromToken(
    /* [in] */ const char* tok)
{
    if (strcmp(tok, "~") == 0) {
        return nullptr;
    }
    return BoxInt((Integer) atoi(tok));
}

/** "1,2,3" into an ICollection; "" means empty and "~" means null. */
static ECode CollectionOf(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<ICollection>& out)
{
    if (strcmp(spec, "~") == 0) {
        out = nullptr;
        return NOERROR;
    }
    AutoPtr<ICollection> c;
    FAIL_RETURN(CArrayList::New(IID_ICollection, (IInterface**)&c));
    if (spec[0] == 0) {
        out = c;
        return NOERROR;
    }
    AutoPtr<ICollection> c2 = ICollection::Probe(c);
    for (const char* p = spec; ; ) {
        const char* q = strchr(p, ',');
        Integer len = q ? (Integer)(q - p) : (Integer)strlen(p);
        if (len > 0) {
            char buf[16];
            if (len >= (Integer)sizeof(buf)) {
                len = (Integer)sizeof(buf) - 1;
            }
            memcpy(buf, p, len);
            buf[len] = 0;
            if (strcmp(buf, "~") == 0) {
                FAIL_RETURN(c2->Add(nullptr));
            } else {
                FAIL_RETURN(c2->Add(BoxInt((Integer) atoi(buf))));
            }
        }
        if (!q) {
            break;
        }
        p = q + 1;
    }
    out = c;
    return NOERROR;
}

/** One op applied to t (the base set or a view). Returns "" when it
    went through, "true"/"false" as its answer, "~" or a value for
    what the poll family hands back, and "!Xxx" when refused. */
static String DoOp(
    /* [in] */ IInterface* t,
    /* [in] */ const char* op)
{
    if (t == nullptr) {
        return String("");
    }
    ISet* s = ISet::Probe(t);
    ICollection* c = ICollection::Probe(t);
    INavigableSet* n = INavigableSet::Probe(t);
    const char* colon = strchr(op, ':');
    String tag = colon ? String(op, (Integer)(colon - op)) : String(op);
    String tail = colon ? String(colon + 1) : String("");
    if (tag.Equals(String("a"))) {
        AutoPtr<IInterface> v = BoxFromToken(tail.string());
        Boolean mod = false;
        ECode ec = c->Add(v, &mod);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(mod ? "true" : "false");
    }
    if (tag.Equals(String("aa"))) {
        AutoPtr<ICollection> src;
        ECode ec = CollectionOf(tail.string(), src);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        if (src.Get() == nullptr) {
            return String("!NullPointerException");
        }
        Boolean mod = false;
        ec = c->AddAll(ICollection::Probe(src), &mod);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(mod ? "true" : "false");
    }
    if (tag.Equals(String("rm"))) {
        AutoPtr<IInterface> v = BoxFromToken(tail.string());
        Boolean mod = false;
        ECode ec = c->Remove(v, &mod);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(mod ? "true" : "false");
    }
    if (tag.Equals(String("rma"))) {
        AutoPtr<ICollection> src;
        ECode ec = CollectionOf(tail.string(), src);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        if (src.Get() == nullptr) {
            return String("!NullPointerException");
        }
        Boolean mod = false;
        ec = c->RemoveAll(ICollection::Probe(src), &mod);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(mod ? "true" : "false");
    }
    if (tag.Equals(String("rt"))) {
        AutoPtr<ICollection> src;
        ECode ec = CollectionOf(tail.string(), src);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        if (src.Get() == nullptr) {
            return String("!NullPointerException");
        }
        Boolean mod = false;
        ec = c->RetainAll(ICollection::Probe(src), &mod);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(mod ? "true" : "false");
    }
    if (tag.Equals(String("cl"))) {
        ECode ec = c->Clear();
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String("done");
    }
    if (tag.Equals(String("pf"))) {
        AutoPtr<IInterface> out;
        ECode ec = n->PollFirst(out);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        if (out.Get() == nullptr) {
            return String("~");
        }
        return SayInt(UnboxInt(out));
    }
    if (tag.Equals(String("pl"))) {
        AutoPtr<IInterface> out;
        ECode ec = n->PollLast(out);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        if (out.Get() == nullptr) {
            return String("~");
        }
        return SayInt(UnboxInt(out));
    }
    return String("");
}

struct State {
    AutoPtr<ITreeSet> set;
    AutoPtr<INavigableSet> view;
};

/** Walks a spec over a freshly built set. Returns "" when every
    step went through; "!Xxx" means some op was refused, and then
    set / view is the one left from the last step that worked. */
static String Walk(
    /* [in] */ const char* spec,
    /* [out] */ State& st)
{
    st.set = nullptr;
    st.view = nullptr;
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
            if (tag.Equals(String("new"))) {
                AutoPtr<ITreeSet> ts;
                ECode ecNew = CTreeSet::New(IID_ITreeSet,
                        (IInterface**)&ts);
                if (FAILED(ecNew)) {
                    return String("!IllegalStateException");
                }
                st.set = ts;
            } else if (tag.Equals(String("col"))) {
                AutoPtr<ITreeSet> ts;
                ECode ecNew = CTreeSet::New(IID_ITreeSet,
                        (IInterface**)&ts);
                if (FAILED(ecNew)) {
                    return String("!IllegalStateException");
                }
                AutoPtr<ICollection> src;
                ECode ec = CollectionOf(tail.string(), src);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
                if (src.Get() == nullptr) {
                    return String("!NullPointerException");
                }
                ISet* ps = ISet::Probe(ts.Get());
                ec = ps->AddAll(ICollection::Probe(src), nullptr);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
                st.set = ts;
            } else if (tag.Equals(String("mk"))) {
                if (st.set.Get() == nullptr) {
                    return String("!IllegalStateException");
                }
                AutoPtr<INavigableSet> ns = INavigableSet::Probe(st.set.Get());
                ECode ec = NOERROR;
                if (tail.StartsWith(String("hs:"))) {
                    String p = tail.Substring(3);
                    Integer c = p.LastIndexOf(',');
                    AutoPtr<IInterface> v;
                    if (c < 0) {
                        v = BoxFromToken(p.string());
                        AutoPtr<ISortedSet> ss;
                        ec = ISortedSet::Probe(st.set.Get())->HeadSet(v, ss);
                        st.view = INavigableSet::Probe(ss);
                    } else {
                        v = BoxFromToken(p.Substring(0, c).string());
                        Boolean inc = strcmp(p.Substring(c + 1).string(), "true") == 0;
                        AutoPtr<INavigableSet> out;
                        ec = ns->HeadSet(v, inc, out);
                        st.view = out;
                    }
                } else if (tail.StartsWith(String("ts:"))) {
                    String p = tail.Substring(3);
                    Integer c = p.LastIndexOf(',');
                    AutoPtr<IInterface> v;
                    if (c < 0) {
                        v = BoxFromToken(p.string());
                        AutoPtr<ISortedSet> ss;
                        ec = ISortedSet::Probe(st.set.Get())->TailSet(v, ss);
                        st.view = INavigableSet::Probe(ss);
                    } else {
                        v = BoxFromToken(p.Substring(0, c).string());
                        Boolean inc = strcmp(p.Substring(c + 1).string(), "true") == 0;
                        AutoPtr<INavigableSet> out;
                        ec = ns->TailSet(v, inc, out);
                        st.view = out;
                    }
                } else if (tail.StartsWith(String("ss:"))) {
                    String p = tail.Substring(3);
                    Integer q = p.IndexOf(',');
                    Integer q2 = q < 0 ? -1 : p.IndexOf(',', q + 1);
                    AutoPtr<IInterface> v0, v1;
                    ECode ec2 = NOERROR;
                    AutoPtr<INavigableSet> out;
                    if (q2 < 0) {
                        v0 = BoxFromToken(p.Substring(0, q).string());
                        v1 = BoxFromToken(p.Substring(q + 1).string());
                        AutoPtr<ISortedSet> ss;
                        ec = ns->SubSet(v0, v1, ss);
                        st.view = INavigableSet::Probe(ss);
                    } else {
                        v0 = BoxFromToken(p.Substring(0, q).string());
                        String mid = p.Substring(q + 1, q2);
                        String rest = p.Substring(q2 + 1);
                        Integer r = rest.IndexOf(',');
                        Boolean fi = strcmp(mid.string(), "true") == 0;
                        Boolean ti = strcmp(rest.Substring(r + 1).string(), "true") == 0;
                        v1 = BoxFromToken(rest.Substring(0, r).string());
                        ec = ns->SubSet(v0, fi, v1, ti, out);
                        st.view = out;
                    }
                } else if (tail.Equals(String("ds"))) {
                    AutoPtr<INavigableSet> out;
                    ec = ns->DescendingSet(out);
                    st.view = out;
                }
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else if (tag.Equals(String("vo"))) {
                IInterface* which = st.view.Get() != nullptr ?
                        (IInterface*) st.view.Get() :
                        (IInterface*) st.set.Get();
                String r = DoOp(which, tail.string());
                if (r.StartsWith(String("!"))) {
                    return r;
                }
            } else {
                IInterface* which = (IInterface*) st.set.Get();
                String r = DoOp(which, one.string());
                if (r.StartsWith(String("!"))) {
                    return r;
                }
            }
        }
        i = end < len ? end + 1 : len;
    }
    return String("");
}

static String JoinAscending(
    /* [in] */ ISet* set)
{
    String out = String("");
    AutoPtr<IIterator> it;
    if (FAILED(set->GetIterator(it))) {
        return String("!IteratorFailure");
    }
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
        out = out + SayInt(UnboxInt(obj));
    }
    return out;
}

static String JoinDescending(
    /* [in] */ ISet* set)
{
    String out = String("");
    AutoPtr<INavigableSet> ns = INavigableSet::Probe(set);
    if (ns.Get() == nullptr) {
        return String("!NoDescending");
    }
    AutoPtr<IIterator> it;
    if (FAILED(ns->GetDescendingIterator(it))) {
        return String("!IteratorFailure");
    }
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
        out = out + SayInt(UnboxInt(obj));
    }
    return out;
}

static String JoinArray(
    /* [in] */ ISet* set)
{
    AutoPtr<ICollection> c = ICollection::Probe(set);
    Array<IInterface*>* pHeld = nullptr;
    if (FAILED(c->ToArray(&pHeld))) {
        return String("!ArrayFailure");
    }
    Array<IInterface*> held;
    if (pHeld != nullptr) {
        held = *pHeld;
        delete pHeld;
    }
    String out = String("[");
    Integer n = held.GetLength();
    for (Integer i = 0;  i < n;  i++) {
        if (i > 0) {
            out = out + String(", ");
        }
        out = out + SayInt(UnboxInt(held[i]));
    }
    out = out + String("]");
    return out;
}

/** The answer to one question about set / view. It does not
    look at trouble; Walk leaves trouble to the caller. */
static String OneAnswer(
    /* [in] */ State& st,
    /* [in] */ const char* q)
{
    const char* colon = strchr(q, ':');
    String tag = colon ? String(q, (Integer)(colon - q)) : String(q);
    String tail = colon ? String(colon + 1) : String("");
    Boolean onView = (tag.GetChar(0) == 'v') && st.view.Get() != nullptr;
    IInterface* which = onView ?
            (IInterface*) st.view.Get() :
            (IInterface*) st.set.Get();
    if (which == nullptr) {
        return String("!NoSet");
    }
    ISet* s = ISet::Probe(which);
    INavigableSet* n = INavigableSet::Probe(which);
    String bare = onView ? tag.Substring(1) : tag;
    (void) n;

    if (bare.Equals(String("str"))) {
        return Object::ToString(which);
    }
    if (bare.Equals(String("size"))) {
        Integer sz;
        if (FAILED(s->GetSize(sz))) {
            return String("!SizeFailure");
        }
        return SayInt(sz);
    }
    if (bare.Equals(String("empty"))) {
        Boolean e;
        if (FAILED(s->IsEmpty(e))) {
            return String("!EmptyFailure");
        }
        return String(e ? "true" : "false");
    }
    if (bare.Equals(String("hash"))) {
        Long h;
        if (FAILED(s->GetHashCode(h))) {
            return String("!HashFailure");
        }
        return SayLong(h);
    }
    if (bare.Equals(String("first"))) {
        AutoPtr<IInterface> out;
        ECode ec = ISortedSet::Probe(which)->First(out);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        if (out.Get() == nullptr) {
            return String("~");
        }
        return SayInt(UnboxInt(out));
    }
    if (bare.Equals(String("last"))) {
        AutoPtr<IInterface> out;
        ECode ec = ISortedSet::Probe(which)->Last(out);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        if (out.Get() == nullptr) {
            return String("~");
        }
        return SayInt(UnboxInt(out));
    }
    if (bare.Equals(String("ta"))) {
        return JoinArray(s);
    }
    if (bare.Equals(String("itn"))) {
        return JoinAscending(s);
    }
    if (bare.Equals(String("ith"))) {
        return JoinDescending(s);
    }
    if (bare.Equals(String("eqself"))) {
        Boolean same = false;
        ECode ec = s->Equals(which, same);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(same ? "true" : "false");
    }
    if (bare.Equals(String("has"))) {
        AutoPtr<IInterface> v = BoxFromToken(tail.string());
        Boolean has = false;
        ECode ec = s->Contains(v, has);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(has ? "true" : "false");
    }
    if (bare.Equals(String("hasall"))) {
        AutoPtr<ICollection> src;
        ECode ec = CollectionOf(tail.string(), src);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        if (src.Get() == nullptr) {
            return String("!NullPointerException");
        }
        Boolean all = false;
        ec = s->ContainsAll(ICollection::Probe(src), all);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(all ? "true" : "false");
    }
    if (bare.Equals(String("ceil")) || bare.Equals(String("floor")) ||
            bare.Equals(String("higher")) || bare.Equals(String("lower"))) {
        if (n == nullptr) {
            return String("!NotNavigable");
        }
        AutoPtr<IInterface> v = BoxFromToken(tail.string());
        AutoPtr<IInterface> out;
        ECode ec = NOERROR;
        if (bare.Equals(String("ceil"))) {
            ec = n->Ceiling(v, out);
        }
        else if (bare.Equals(String("floor"))) ec = n->Floor(v, out);
        else if (bare.Equals(String("higher"))) ec = n->Higher(v, out);
        else ec = n->Lower(v, out);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        if (out.Get() == nullptr) {
            return String("~");
        }
        return SayInt(UnboxInt(out));
    }
    return String("!UnknownAsk");
}

/** An ECode -> the name java gives it. */
static String NameOf(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("!NoSuchElementException");
    }
    if (ec == como::core::E_CLASS_CAST_EXCEPTION) {
        return String("!ClassCastException");
    }
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("!IndexOutOfBoundsException");
    }
    return String("!OtherFailure");
}

}  // namespace

static const struct { const char* spec; const char* ask; const char* answer; } TS_ROWS[] = {
    { "new", "str", "[]" },
    { "new", "size", "0" },
    { "new", "empty", "true" },
    { "new", "hash", "0" },
    { "new", "first", "!NoSuchElementException" },
    { "new", "last", "!NoSuchElementException" },
    { "new", "ta", "[]" },
    { "new", "itn", "" },
    { "new", "ith", "" },
    { "new", "eqself", "true" },
    { "new", "has:0", "false" },
    { "new", "ceil:0", "~" },
    { "new", "floor:0", "~" },
    { "new", "higher:0", "~" },
    { "new", "lower:0", "~" },
    { "new", "has:1", "false" },
    { "new", "ceil:1", "~" },
    { "new", "floor:1", "~" },
    { "new", "higher:1", "~" },
    { "new", "lower:1", "~" },
    { "new", "has:2", "false" },
    { "new", "ceil:2", "~" },
    { "new", "floor:2", "~" },
    { "new", "higher:2", "~" },
    { "new", "lower:2", "~" },
    { "new", "has:3", "false" },
    { "new", "ceil:3", "~" },
    { "new", "floor:3", "~" },
    { "new", "higher:3", "~" },
    { "new", "lower:3", "~" },
    { "new", "has:5", "false" },
    { "new", "ceil:5", "~" },
    { "new", "floor:5", "~" },
    { "new", "higher:5", "~" },
    { "new", "lower:5", "~" },
    { "new", "has:9", "false" },
    { "new", "ceil:9", "~" },
    { "new", "floor:9", "~" },
    { "new", "higher:9", "~" },
    { "new", "lower:9", "~" },
    { "new", "has:~", "!NullPointerException" },
    { "new", "ceil:~", "~" },
    { "new", "hasall:1,2", "false" },
    { "new", "hasall:9", "false" },
    { "new", "do:a:4", "true" },
    { "new", "do:a:2", "true" },
    { "new", "do:rm:2", "false" },
    { "new", "do:pf", "~" },
    { "new", "do:pl", "~" },
    { "new", "do:cl", "done" },
    { "new", "do:a:~", "!NullPointerException" },
    { "new", "do:rm:~", "!NullPointerException" },
    { "new", "do:aa:~", "!NullPointerException" },
    { "new", "do:rma:~", "!NullPointerException" },
    { "new", "do:rt:~", "!NullPointerException" },
    { "new;a:3", "str", "[3]" },
    { "new;a:3", "size", "1" },
    { "new;a:3", "empty", "false" },
    { "new;a:3", "hash", "3" },
    { "new;a:3", "first", "3" },
    { "new;a:3", "last", "3" },
    { "new;a:3", "ta", "[3]" },
    { "new;a:3", "itn", "3" },
    { "new;a:3", "ith", "3" },
    { "new;a:3", "eqself", "true" },
    { "new;a:3", "has:0", "false" },
    { "new;a:3", "ceil:0", "3" },
    { "new;a:3", "floor:0", "~" },
    { "new;a:3", "higher:0", "3" },
    { "new;a:3", "lower:0", "~" },
    { "new;a:3", "has:1", "false" },
    { "new;a:3", "ceil:1", "3" },
    { "new;a:3", "floor:1", "~" },
    { "new;a:3", "higher:1", "3" },
    { "new;a:3", "lower:1", "~" },
    { "new;a:3", "has:2", "false" },
    { "new;a:3", "ceil:2", "3" },
    { "new;a:3", "floor:2", "~" },
    { "new;a:3", "higher:2", "3" },
    { "new;a:3", "lower:2", "~" },
    { "new;a:3", "has:3", "true" },
    { "new;a:3", "ceil:3", "3" },
    { "new;a:3", "floor:3", "3" },
    { "new;a:3", "higher:3", "~" },
    { "new;a:3", "lower:3", "~" },
    { "new;a:3", "has:5", "false" },
    { "new;a:3", "ceil:5", "~" },
    { "new;a:3", "floor:5", "3" },
    { "new;a:3", "higher:5", "~" },
    { "new;a:3", "lower:5", "3" },
    { "new;a:3", "has:9", "false" },
    { "new;a:3", "ceil:9", "~" },
    { "new;a:3", "floor:9", "3" },
    { "new;a:3", "higher:9", "~" },
    { "new;a:3", "lower:9", "3" },
    { "new;a:3", "has:~", "!NullPointerException" },
    { "new;a:3", "ceil:~", "!NullPointerException" },
    { "new;a:3", "hasall:1,2", "false" },
    { "new;a:3", "hasall:9", "false" },
    { "new;a:3", "do:a:4", "true" },
    { "new;a:3", "do:a:2", "true" },
    { "new;a:3", "do:rm:2", "false" },
    { "new;a:3", "do:pf", "3" },
    { "new;a:3", "do:pl", "3" },
    { "new;a:3", "do:cl", "done" },
    { "new;a:3", "do:a:~", "!NullPointerException" },
    { "new;a:3", "do:rm:~", "!NullPointerException" },
    { "new;a:3", "do:aa:~", "!NullPointerException" },
    { "new;a:3", "do:rma:~", "!NullPointerException" },
    { "new;a:3", "do:rt:~", "!NullPointerException" },
    { "new;a:3;a:1;a:2", "str", "[1, 2, 3]" },
    { "new;a:3;a:1;a:2", "size", "3" },
    { "new;a:3;a:1;a:2", "empty", "false" },
    { "new;a:3;a:1;a:2", "hash", "6" },
    { "new;a:3;a:1;a:2", "first", "1" },
    { "new;a:3;a:1;a:2", "last", "3" },
    { "new;a:3;a:1;a:2", "ta", "[1, 2, 3]" },
    { "new;a:3;a:1;a:2", "itn", "1,2,3" },
    { "new;a:3;a:1;a:2", "ith", "3,2,1" },
    { "new;a:3;a:1;a:2", "eqself", "true" },
    { "new;a:3;a:1;a:2", "has:0", "false" },
    { "new;a:3;a:1;a:2", "ceil:0", "1" },
    { "new;a:3;a:1;a:2", "floor:0", "~" },
    { "new;a:3;a:1;a:2", "higher:0", "1" },
    { "new;a:3;a:1;a:2", "lower:0", "~" },
    { "new;a:3;a:1;a:2", "has:1", "true" },
    { "new;a:3;a:1;a:2", "ceil:1", "1" },
    { "new;a:3;a:1;a:2", "floor:1", "1" },
    { "new;a:3;a:1;a:2", "higher:1", "2" },
    { "new;a:3;a:1;a:2", "lower:1", "~" },
    { "new;a:3;a:1;a:2", "has:2", "true" },
    { "new;a:3;a:1;a:2", "ceil:2", "2" },
    { "new;a:3;a:1;a:2", "floor:2", "2" },
    { "new;a:3;a:1;a:2", "higher:2", "3" },
    { "new;a:3;a:1;a:2", "lower:2", "1" },
    { "new;a:3;a:1;a:2", "has:3", "true" },
    { "new;a:3;a:1;a:2", "ceil:3", "3" },
    { "new;a:3;a:1;a:2", "floor:3", "3" },
    { "new;a:3;a:1;a:2", "higher:3", "~" },
    { "new;a:3;a:1;a:2", "lower:3", "2" },
    { "new;a:3;a:1;a:2", "has:5", "false" },
    { "new;a:3;a:1;a:2", "ceil:5", "~" },
    { "new;a:3;a:1;a:2", "floor:5", "3" },
    { "new;a:3;a:1;a:2", "higher:5", "~" },
    { "new;a:3;a:1;a:2", "lower:5", "3" },
    { "new;a:3;a:1;a:2", "has:9", "false" },
    { "new;a:3;a:1;a:2", "ceil:9", "~" },
    { "new;a:3;a:1;a:2", "floor:9", "3" },
    { "new;a:3;a:1;a:2", "higher:9", "~" },
    { "new;a:3;a:1;a:2", "lower:9", "3" },
    { "new;a:3;a:1;a:2", "has:~", "!NullPointerException" },
    { "new;a:3;a:1;a:2", "ceil:~", "!NullPointerException" },
    { "new;a:3;a:1;a:2", "hasall:1,2", "true" },
    { "new;a:3;a:1;a:2", "hasall:9", "false" },
    { "new;a:3;a:1;a:2", "do:a:4", "true" },
    { "new;a:3;a:1;a:2", "do:a:2", "false" },
    { "new;a:3;a:1;a:2", "do:rm:2", "true" },
    { "new;a:3;a:1;a:2", "do:pf", "1" },
    { "new;a:3;a:1;a:2", "do:pl", "3" },
    { "new;a:3;a:1;a:2", "do:cl", "done" },
    { "new;a:3;a:1;a:2", "do:a:~", "!NullPointerException" },
    { "new;a:3;a:1;a:2", "do:rm:~", "!NullPointerException" },
    { "new;a:3;a:1;a:2", "do:aa:~", "!NullPointerException" },
    { "new;a:3;a:1;a:2", "do:rma:~", "!NullPointerException" },
    { "new;a:3;a:1;a:2", "do:rt:~", "!NullPointerException" },
    { "new;a:3;a:3", "str", "[3]" },
    { "new;a:3;a:3", "size", "1" },
    { "new;a:3;a:3", "empty", "false" },
    { "new;a:3;a:3", "hash", "3" },
    { "new;a:3;a:3", "first", "3" },
    { "new;a:3;a:3", "last", "3" },
    { "new;a:3;a:3", "ta", "[3]" },
    { "new;a:3;a:3", "itn", "3" },
    { "new;a:3;a:3", "ith", "3" },
    { "new;a:3;a:3", "eqself", "true" },
    { "new;a:3;a:3", "has:0", "false" },
    { "new;a:3;a:3", "ceil:0", "3" },
    { "new;a:3;a:3", "floor:0", "~" },
    { "new;a:3;a:3", "higher:0", "3" },
    { "new;a:3;a:3", "lower:0", "~" },
    { "new;a:3;a:3", "has:1", "false" },
    { "new;a:3;a:3", "ceil:1", "3" },
    { "new;a:3;a:3", "floor:1", "~" },
    { "new;a:3;a:3", "higher:1", "3" },
    { "new;a:3;a:3", "lower:1", "~" },
    { "new;a:3;a:3", "has:2", "false" },
    { "new;a:3;a:3", "ceil:2", "3" },
    { "new;a:3;a:3", "floor:2", "~" },
    { "new;a:3;a:3", "higher:2", "3" },
    { "new;a:3;a:3", "lower:2", "~" },
    { "new;a:3;a:3", "has:3", "true" },
    { "new;a:3;a:3", "ceil:3", "3" },
    { "new;a:3;a:3", "floor:3", "3" },
    { "new;a:3;a:3", "higher:3", "~" },
    { "new;a:3;a:3", "lower:3", "~" },
    { "new;a:3;a:3", "has:5", "false" },
    { "new;a:3;a:3", "ceil:5", "~" },
    { "new;a:3;a:3", "floor:5", "3" },
    { "new;a:3;a:3", "higher:5", "~" },
    { "new;a:3;a:3", "lower:5", "3" },
    { "new;a:3;a:3", "has:9", "false" },
    { "new;a:3;a:3", "ceil:9", "~" },
    { "new;a:3;a:3", "floor:9", "3" },
    { "new;a:3;a:3", "higher:9", "~" },
    { "new;a:3;a:3", "lower:9", "3" },
    { "new;a:3;a:3", "has:~", "!NullPointerException" },
    { "new;a:3;a:3", "ceil:~", "!NullPointerException" },
    { "new;a:3;a:3", "hasall:1,2", "false" },
    { "new;a:3;a:3", "hasall:9", "false" },
    { "new;a:3;a:3", "do:a:4", "true" },
    { "new;a:3;a:3", "do:a:2", "true" },
    { "new;a:3;a:3", "do:rm:2", "false" },
    { "new;a:3;a:3", "do:pf", "3" },
    { "new;a:3;a:3", "do:pl", "3" },
    { "new;a:3;a:3", "do:cl", "done" },
    { "new;a:3;a:3", "do:a:~", "!NullPointerException" },
    { "new;a:3;a:3", "do:rm:~", "!NullPointerException" },
    { "new;a:3;a:3", "do:aa:~", "!NullPointerException" },
    { "new;a:3;a:3", "do:rma:~", "!NullPointerException" },
    { "new;a:3;a:3", "do:rt:~", "!NullPointerException" },
    { "col:1,2,3", "str", "[1, 2, 3]" },
    { "col:1,2,3", "size", "3" },
    { "col:1,2,3", "empty", "false" },
    { "col:1,2,3", "hash", "6" },
    { "col:1,2,3", "first", "1" },
    { "col:1,2,3", "last", "3" },
    { "col:1,2,3", "ta", "[1, 2, 3]" },
    { "col:1,2,3", "itn", "1,2,3" },
    { "col:1,2,3", "ith", "3,2,1" },
    { "col:1,2,3", "eqself", "true" },
    { "col:1,2,3", "has:0", "false" },
    { "col:1,2,3", "ceil:0", "1" },
    { "col:1,2,3", "floor:0", "~" },
    { "col:1,2,3", "higher:0", "1" },
    { "col:1,2,3", "lower:0", "~" },
    { "col:1,2,3", "has:1", "true" },
    { "col:1,2,3", "ceil:1", "1" },
    { "col:1,2,3", "floor:1", "1" },
    { "col:1,2,3", "higher:1", "2" },
    { "col:1,2,3", "lower:1", "~" },
    { "col:1,2,3", "has:2", "true" },
    { "col:1,2,3", "ceil:2", "2" },
    { "col:1,2,3", "floor:2", "2" },
    { "col:1,2,3", "higher:2", "3" },
    { "col:1,2,3", "lower:2", "1" },
    { "col:1,2,3", "has:3", "true" },
    { "col:1,2,3", "ceil:3", "3" },
    { "col:1,2,3", "floor:3", "3" },
    { "col:1,2,3", "higher:3", "~" },
    { "col:1,2,3", "lower:3", "2" },
    { "col:1,2,3", "has:5", "false" },
    { "col:1,2,3", "ceil:5", "~" },
    { "col:1,2,3", "floor:5", "3" },
    { "col:1,2,3", "higher:5", "~" },
    { "col:1,2,3", "lower:5", "3" },
    { "col:1,2,3", "has:9", "false" },
    { "col:1,2,3", "ceil:9", "~" },
    { "col:1,2,3", "floor:9", "3" },
    { "col:1,2,3", "higher:9", "~" },
    { "col:1,2,3", "lower:9", "3" },
    { "col:1,2,3", "has:~", "!NullPointerException" },
    { "col:1,2,3", "ceil:~", "!NullPointerException" },
    { "col:1,2,3", "hasall:1,2", "true" },
    { "col:1,2,3", "hasall:9", "false" },
    { "col:1,2,3", "do:a:4", "true" },
    { "col:1,2,3", "do:a:2", "false" },
    { "col:1,2,3", "do:rm:2", "true" },
    { "col:1,2,3", "do:pf", "1" },
    { "col:1,2,3", "do:pl", "3" },
    { "col:1,2,3", "do:cl", "done" },
    { "col:1,2,3", "do:a:~", "!NullPointerException" },
    { "col:1,2,3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3", "do:aa:~", "!NullPointerException" },
    { "col:1,2,3", "do:rma:~", "!NullPointerException" },
    { "col:1,2,3", "do:rt:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "str", "[1, 2, 3, 4, 5]" },
    { "col:5,3,4,1,2", "size", "5" },
    { "col:5,3,4,1,2", "empty", "false" },
    { "col:5,3,4,1,2", "hash", "15" },
    { "col:5,3,4,1,2", "first", "1" },
    { "col:5,3,4,1,2", "last", "5" },
    { "col:5,3,4,1,2", "ta", "[1, 2, 3, 4, 5]" },
    { "col:5,3,4,1,2", "itn", "1,2,3,4,5" },
    { "col:5,3,4,1,2", "ith", "5,4,3,2,1" },
    { "col:5,3,4,1,2", "eqself", "true" },
    { "col:5,3,4,1,2", "has:0", "false" },
    { "col:5,3,4,1,2", "ceil:0", "1" },
    { "col:5,3,4,1,2", "floor:0", "~" },
    { "col:5,3,4,1,2", "higher:0", "1" },
    { "col:5,3,4,1,2", "lower:0", "~" },
    { "col:5,3,4,1,2", "has:1", "true" },
    { "col:5,3,4,1,2", "ceil:1", "1" },
    { "col:5,3,4,1,2", "floor:1", "1" },
    { "col:5,3,4,1,2", "higher:1", "2" },
    { "col:5,3,4,1,2", "lower:1", "~" },
    { "col:5,3,4,1,2", "has:2", "true" },
    { "col:5,3,4,1,2", "ceil:2", "2" },
    { "col:5,3,4,1,2", "floor:2", "2" },
    { "col:5,3,4,1,2", "higher:2", "3" },
    { "col:5,3,4,1,2", "lower:2", "1" },
    { "col:5,3,4,1,2", "has:3", "true" },
    { "col:5,3,4,1,2", "ceil:3", "3" },
    { "col:5,3,4,1,2", "floor:3", "3" },
    { "col:5,3,4,1,2", "higher:3", "4" },
    { "col:5,3,4,1,2", "lower:3", "2" },
    { "col:5,3,4,1,2", "has:5", "true" },
    { "col:5,3,4,1,2", "ceil:5", "5" },
    { "col:5,3,4,1,2", "floor:5", "5" },
    { "col:5,3,4,1,2", "higher:5", "~" },
    { "col:5,3,4,1,2", "lower:5", "4" },
    { "col:5,3,4,1,2", "has:9", "false" },
    { "col:5,3,4,1,2", "ceil:9", "~" },
    { "col:5,3,4,1,2", "floor:9", "5" },
    { "col:5,3,4,1,2", "higher:9", "~" },
    { "col:5,3,4,1,2", "lower:9", "5" },
    { "col:5,3,4,1,2", "has:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "ceil:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "hasall:1,2", "true" },
    { "col:5,3,4,1,2", "hasall:9", "false" },
    { "col:5,3,4,1,2", "do:a:4", "false" },
    { "col:5,3,4,1,2", "do:a:2", "false" },
    { "col:5,3,4,1,2", "do:rm:2", "true" },
    { "col:5,3,4,1,2", "do:pf", "1" },
    { "col:5,3,4,1,2", "do:pl", "5" },
    { "col:5,3,4,1,2", "do:cl", "done" },
    { "col:5,3,4,1,2", "do:a:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "do:rm:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "do:aa:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "do:rma:~", "!NullPointerException" },
    { "col:5,3,4,1,2", "do:rt:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "str", "[1, 2, 3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7", "size", "7" },
    { "col:1,2,3,4,5,6,7", "empty", "false" },
    { "col:1,2,3,4,5,6,7", "hash", "28" },
    { "col:1,2,3,4,5,6,7", "first", "1" },
    { "col:1,2,3,4,5,6,7", "last", "7" },
    { "col:1,2,3,4,5,6,7", "ta", "[1, 2, 3, 4, 5, 6, 7]" },
    { "col:1,2,3,4,5,6,7", "itn", "1,2,3,4,5,6,7" },
    { "col:1,2,3,4,5,6,7", "ith", "7,6,5,4,3,2,1" },
    { "col:1,2,3,4,5,6,7", "eqself", "true" },
    { "col:1,2,3,4,5,6,7", "has:0", "false" },
    { "col:1,2,3,4,5,6,7", "ceil:0", "1" },
    { "col:1,2,3,4,5,6,7", "floor:0", "~" },
    { "col:1,2,3,4,5,6,7", "higher:0", "1" },
    { "col:1,2,3,4,5,6,7", "lower:0", "~" },
    { "col:1,2,3,4,5,6,7", "has:1", "true" },
    { "col:1,2,3,4,5,6,7", "ceil:1", "1" },
    { "col:1,2,3,4,5,6,7", "floor:1", "1" },
    { "col:1,2,3,4,5,6,7", "higher:1", "2" },
    { "col:1,2,3,4,5,6,7", "lower:1", "~" },
    { "col:1,2,3,4,5,6,7", "has:2", "true" },
    { "col:1,2,3,4,5,6,7", "ceil:2", "2" },
    { "col:1,2,3,4,5,6,7", "floor:2", "2" },
    { "col:1,2,3,4,5,6,7", "higher:2", "3" },
    { "col:1,2,3,4,5,6,7", "lower:2", "1" },
    { "col:1,2,3,4,5,6,7", "has:3", "true" },
    { "col:1,2,3,4,5,6,7", "ceil:3", "3" },
    { "col:1,2,3,4,5,6,7", "floor:3", "3" },
    { "col:1,2,3,4,5,6,7", "higher:3", "4" },
    { "col:1,2,3,4,5,6,7", "lower:3", "2" },
    { "col:1,2,3,4,5,6,7", "has:5", "true" },
    { "col:1,2,3,4,5,6,7", "ceil:5", "5" },
    { "col:1,2,3,4,5,6,7", "floor:5", "5" },
    { "col:1,2,3,4,5,6,7", "higher:5", "6" },
    { "col:1,2,3,4,5,6,7", "lower:5", "4" },
    { "col:1,2,3,4,5,6,7", "has:9", "false" },
    { "col:1,2,3,4,5,6,7", "ceil:9", "~" },
    { "col:1,2,3,4,5,6,7", "floor:9", "7" },
    { "col:1,2,3,4,5,6,7", "higher:9", "~" },
    { "col:1,2,3,4,5,6,7", "lower:9", "7" },
    { "col:1,2,3,4,5,6,7", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "hasall:1,2", "true" },
    { "col:1,2,3,4,5,6,7", "hasall:9", "false" },
    { "col:1,2,3,4,5,6,7", "do:a:4", "false" },
    { "col:1,2,3,4,5,6,7", "do:a:2", "false" },
    { "col:1,2,3,4,5,6,7", "do:rm:2", "true" },
    { "col:1,2,3,4,5,6,7", "do:pf", "1" },
    { "col:1,2,3,4,5,6,7", "do:pl", "7" },
    { "col:1,2,3,4,5,6,7", "do:cl", "done" },
    { "col:1,2,3,4,5,6,7", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "do:aa:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "do:rma:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7", "do:rt:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "str", "[1, 3]" },
    { "col:1,2,3;rm:2", "size", "2" },
    { "col:1,2,3;rm:2", "empty", "false" },
    { "col:1,2,3;rm:2", "hash", "4" },
    { "col:1,2,3;rm:2", "first", "1" },
    { "col:1,2,3;rm:2", "last", "3" },
    { "col:1,2,3;rm:2", "ta", "[1, 3]" },
    { "col:1,2,3;rm:2", "itn", "1,3" },
    { "col:1,2,3;rm:2", "ith", "3,1" },
    { "col:1,2,3;rm:2", "eqself", "true" },
    { "col:1,2,3;rm:2", "has:0", "false" },
    { "col:1,2,3;rm:2", "ceil:0", "1" },
    { "col:1,2,3;rm:2", "floor:0", "~" },
    { "col:1,2,3;rm:2", "higher:0", "1" },
    { "col:1,2,3;rm:2", "lower:0", "~" },
    { "col:1,2,3;rm:2", "has:1", "true" },
    { "col:1,2,3;rm:2", "ceil:1", "1" },
    { "col:1,2,3;rm:2", "floor:1", "1" },
    { "col:1,2,3;rm:2", "higher:1", "3" },
    { "col:1,2,3;rm:2", "lower:1", "~" },
    { "col:1,2,3;rm:2", "has:2", "false" },
    { "col:1,2,3;rm:2", "ceil:2", "3" },
    { "col:1,2,3;rm:2", "floor:2", "1" },
    { "col:1,2,3;rm:2", "higher:2", "3" },
    { "col:1,2,3;rm:2", "lower:2", "1" },
    { "col:1,2,3;rm:2", "has:3", "true" },
    { "col:1,2,3;rm:2", "ceil:3", "3" },
    { "col:1,2,3;rm:2", "floor:3", "3" },
    { "col:1,2,3;rm:2", "higher:3", "~" },
    { "col:1,2,3;rm:2", "lower:3", "1" },
    { "col:1,2,3;rm:2", "has:5", "false" },
    { "col:1,2,3;rm:2", "ceil:5", "~" },
    { "col:1,2,3;rm:2", "floor:5", "3" },
    { "col:1,2,3;rm:2", "higher:5", "~" },
    { "col:1,2,3;rm:2", "lower:5", "3" },
    { "col:1,2,3;rm:2", "has:9", "false" },
    { "col:1,2,3;rm:2", "ceil:9", "~" },
    { "col:1,2,3;rm:2", "floor:9", "3" },
    { "col:1,2,3;rm:2", "higher:9", "~" },
    { "col:1,2,3;rm:2", "lower:9", "3" },
    { "col:1,2,3;rm:2", "has:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "hasall:1,2", "false" },
    { "col:1,2,3;rm:2", "hasall:9", "false" },
    { "col:1,2,3;rm:2", "do:a:4", "true" },
    { "col:1,2,3;rm:2", "do:a:2", "true" },
    { "col:1,2,3;rm:2", "do:rm:2", "false" },
    { "col:1,2,3;rm:2", "do:pf", "1" },
    { "col:1,2,3;rm:2", "do:pl", "3" },
    { "col:1,2,3;rm:2", "do:cl", "done" },
    { "col:1,2,3;rm:2", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "do:aa:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "do:rma:~", "!NullPointerException" },
    { "col:1,2,3;rm:2", "do:rt:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "str", "[1, 2, 3]" },
    { "col:1,2,3;rm:9", "size", "3" },
    { "col:1,2,3;rm:9", "empty", "false" },
    { "col:1,2,3;rm:9", "hash", "6" },
    { "col:1,2,3;rm:9", "first", "1" },
    { "col:1,2,3;rm:9", "last", "3" },
    { "col:1,2,3;rm:9", "ta", "[1, 2, 3]" },
    { "col:1,2,3;rm:9", "itn", "1,2,3" },
    { "col:1,2,3;rm:9", "ith", "3,2,1" },
    { "col:1,2,3;rm:9", "eqself", "true" },
    { "col:1,2,3;rm:9", "has:0", "false" },
    { "col:1,2,3;rm:9", "ceil:0", "1" },
    { "col:1,2,3;rm:9", "floor:0", "~" },
    { "col:1,2,3;rm:9", "higher:0", "1" },
    { "col:1,2,3;rm:9", "lower:0", "~" },
    { "col:1,2,3;rm:9", "has:1", "true" },
    { "col:1,2,3;rm:9", "ceil:1", "1" },
    { "col:1,2,3;rm:9", "floor:1", "1" },
    { "col:1,2,3;rm:9", "higher:1", "2" },
    { "col:1,2,3;rm:9", "lower:1", "~" },
    { "col:1,2,3;rm:9", "has:2", "true" },
    { "col:1,2,3;rm:9", "ceil:2", "2" },
    { "col:1,2,3;rm:9", "floor:2", "2" },
    { "col:1,2,3;rm:9", "higher:2", "3" },
    { "col:1,2,3;rm:9", "lower:2", "1" },
    { "col:1,2,3;rm:9", "has:3", "true" },
    { "col:1,2,3;rm:9", "ceil:3", "3" },
    { "col:1,2,3;rm:9", "floor:3", "3" },
    { "col:1,2,3;rm:9", "higher:3", "~" },
    { "col:1,2,3;rm:9", "lower:3", "2" },
    { "col:1,2,3;rm:9", "has:5", "false" },
    { "col:1,2,3;rm:9", "ceil:5", "~" },
    { "col:1,2,3;rm:9", "floor:5", "3" },
    { "col:1,2,3;rm:9", "higher:5", "~" },
    { "col:1,2,3;rm:9", "lower:5", "3" },
    { "col:1,2,3;rm:9", "has:9", "false" },
    { "col:1,2,3;rm:9", "ceil:9", "~" },
    { "col:1,2,3;rm:9", "floor:9", "3" },
    { "col:1,2,3;rm:9", "higher:9", "~" },
    { "col:1,2,3;rm:9", "lower:9", "3" },
    { "col:1,2,3;rm:9", "has:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "hasall:1,2", "true" },
    { "col:1,2,3;rm:9", "hasall:9", "false" },
    { "col:1,2,3;rm:9", "do:a:4", "true" },
    { "col:1,2,3;rm:9", "do:a:2", "false" },
    { "col:1,2,3;rm:9", "do:rm:2", "true" },
    { "col:1,2,3;rm:9", "do:pf", "1" },
    { "col:1,2,3;rm:9", "do:pl", "3" },
    { "col:1,2,3;rm:9", "do:cl", "done" },
    { "col:1,2,3;rm:9", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "do:aa:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "do:rma:~", "!NullPointerException" },
    { "col:1,2,3;rm:9", "do:rt:~", "!NullPointerException" },
    { "col:1,2,3;cl", "str", "[]" },
    { "col:1,2,3;cl", "size", "0" },
    { "col:1,2,3;cl", "empty", "true" },
    { "col:1,2,3;cl", "hash", "0" },
    { "col:1,2,3;cl", "first", "!NoSuchElementException" },
    { "col:1,2,3;cl", "last", "!NoSuchElementException" },
    { "col:1,2,3;cl", "ta", "[]" },
    { "col:1,2,3;cl", "itn", "" },
    { "col:1,2,3;cl", "ith", "" },
    { "col:1,2,3;cl", "eqself", "true" },
    { "col:1,2,3;cl", "has:0", "false" },
    { "col:1,2,3;cl", "ceil:0", "~" },
    { "col:1,2,3;cl", "floor:0", "~" },
    { "col:1,2,3;cl", "higher:0", "~" },
    { "col:1,2,3;cl", "lower:0", "~" },
    { "col:1,2,3;cl", "has:1", "false" },
    { "col:1,2,3;cl", "ceil:1", "~" },
    { "col:1,2,3;cl", "floor:1", "~" },
    { "col:1,2,3;cl", "higher:1", "~" },
    { "col:1,2,3;cl", "lower:1", "~" },
    { "col:1,2,3;cl", "has:2", "false" },
    { "col:1,2,3;cl", "ceil:2", "~" },
    { "col:1,2,3;cl", "floor:2", "~" },
    { "col:1,2,3;cl", "higher:2", "~" },
    { "col:1,2,3;cl", "lower:2", "~" },
    { "col:1,2,3;cl", "has:3", "false" },
    { "col:1,2,3;cl", "ceil:3", "~" },
    { "col:1,2,3;cl", "floor:3", "~" },
    { "col:1,2,3;cl", "higher:3", "~" },
    { "col:1,2,3;cl", "lower:3", "~" },
    { "col:1,2,3;cl", "has:5", "false" },
    { "col:1,2,3;cl", "ceil:5", "~" },
    { "col:1,2,3;cl", "floor:5", "~" },
    { "col:1,2,3;cl", "higher:5", "~" },
    { "col:1,2,3;cl", "lower:5", "~" },
    { "col:1,2,3;cl", "has:9", "false" },
    { "col:1,2,3;cl", "ceil:9", "~" },
    { "col:1,2,3;cl", "floor:9", "~" },
    { "col:1,2,3;cl", "higher:9", "~" },
    { "col:1,2,3;cl", "lower:9", "~" },
    { "col:1,2,3;cl", "has:~", "!NullPointerException" },
    { "col:1,2,3;cl", "ceil:~", "~" },
    { "col:1,2,3;cl", "hasall:1,2", "false" },
    { "col:1,2,3;cl", "hasall:9", "false" },
    { "col:1,2,3;cl", "do:a:4", "true" },
    { "col:1,2,3;cl", "do:a:2", "true" },
    { "col:1,2,3;cl", "do:rm:2", "false" },
    { "col:1,2,3;cl", "do:pf", "~" },
    { "col:1,2,3;cl", "do:pl", "~" },
    { "col:1,2,3;cl", "do:cl", "done" },
    { "col:1,2,3;cl", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;cl", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;cl", "do:aa:~", "!NullPointerException" },
    { "col:1,2,3;cl", "do:rma:~", "!NullPointerException" },
    { "col:1,2,3;cl", "do:rt:~", "!NullPointerException" },
    { "col:1,2,3;pf", "str", "[2, 3]" },
    { "col:1,2,3;pf", "size", "2" },
    { "col:1,2,3;pf", "empty", "false" },
    { "col:1,2,3;pf", "hash", "5" },
    { "col:1,2,3;pf", "first", "2" },
    { "col:1,2,3;pf", "last", "3" },
    { "col:1,2,3;pf", "ta", "[2, 3]" },
    { "col:1,2,3;pf", "itn", "2,3" },
    { "col:1,2,3;pf", "ith", "3,2" },
    { "col:1,2,3;pf", "eqself", "true" },
    { "col:1,2,3;pf", "has:0", "false" },
    { "col:1,2,3;pf", "ceil:0", "2" },
    { "col:1,2,3;pf", "floor:0", "~" },
    { "col:1,2,3;pf", "higher:0", "2" },
    { "col:1,2,3;pf", "lower:0", "~" },
    { "col:1,2,3;pf", "has:1", "false" },
    { "col:1,2,3;pf", "ceil:1", "2" },
    { "col:1,2,3;pf", "floor:1", "~" },
    { "col:1,2,3;pf", "higher:1", "2" },
    { "col:1,2,3;pf", "lower:1", "~" },
    { "col:1,2,3;pf", "has:2", "true" },
    { "col:1,2,3;pf", "ceil:2", "2" },
    { "col:1,2,3;pf", "floor:2", "2" },
    { "col:1,2,3;pf", "higher:2", "3" },
    { "col:1,2,3;pf", "lower:2", "~" },
    { "col:1,2,3;pf", "has:3", "true" },
    { "col:1,2,3;pf", "ceil:3", "3" },
    { "col:1,2,3;pf", "floor:3", "3" },
    { "col:1,2,3;pf", "higher:3", "~" },
    { "col:1,2,3;pf", "lower:3", "2" },
    { "col:1,2,3;pf", "has:5", "false" },
    { "col:1,2,3;pf", "ceil:5", "~" },
    { "col:1,2,3;pf", "floor:5", "3" },
    { "col:1,2,3;pf", "higher:5", "~" },
    { "col:1,2,3;pf", "lower:5", "3" },
    { "col:1,2,3;pf", "has:9", "false" },
    { "col:1,2,3;pf", "ceil:9", "~" },
    { "col:1,2,3;pf", "floor:9", "3" },
    { "col:1,2,3;pf", "higher:9", "~" },
    { "col:1,2,3;pf", "lower:9", "3" },
    { "col:1,2,3;pf", "has:~", "!NullPointerException" },
    { "col:1,2,3;pf", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;pf", "hasall:1,2", "false" },
    { "col:1,2,3;pf", "hasall:9", "false" },
    { "col:1,2,3;pf", "do:a:4", "true" },
    { "col:1,2,3;pf", "do:a:2", "false" },
    { "col:1,2,3;pf", "do:rm:2", "true" },
    { "col:1,2,3;pf", "do:pf", "2" },
    { "col:1,2,3;pf", "do:pl", "3" },
    { "col:1,2,3;pf", "do:cl", "done" },
    { "col:1,2,3;pf", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;pf", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;pf", "do:aa:~", "!NullPointerException" },
    { "col:1,2,3;pf", "do:rma:~", "!NullPointerException" },
    { "col:1,2,3;pf", "do:rt:~", "!NullPointerException" },
    { "col:1,2,3;pl", "str", "[1, 2]" },
    { "col:1,2,3;pl", "size", "2" },
    { "col:1,2,3;pl", "empty", "false" },
    { "col:1,2,3;pl", "hash", "3" },
    { "col:1,2,3;pl", "first", "1" },
    { "col:1,2,3;pl", "last", "2" },
    { "col:1,2,3;pl", "ta", "[1, 2]" },
    { "col:1,2,3;pl", "itn", "1,2" },
    { "col:1,2,3;pl", "ith", "2,1" },
    { "col:1,2,3;pl", "eqself", "true" },
    { "col:1,2,3;pl", "has:0", "false" },
    { "col:1,2,3;pl", "ceil:0", "1" },
    { "col:1,2,3;pl", "floor:0", "~" },
    { "col:1,2,3;pl", "higher:0", "1" },
    { "col:1,2,3;pl", "lower:0", "~" },
    { "col:1,2,3;pl", "has:1", "true" },
    { "col:1,2,3;pl", "ceil:1", "1" },
    { "col:1,2,3;pl", "floor:1", "1" },
    { "col:1,2,3;pl", "higher:1", "2" },
    { "col:1,2,3;pl", "lower:1", "~" },
    { "col:1,2,3;pl", "has:2", "true" },
    { "col:1,2,3;pl", "ceil:2", "2" },
    { "col:1,2,3;pl", "floor:2", "2" },
    { "col:1,2,3;pl", "higher:2", "~" },
    { "col:1,2,3;pl", "lower:2", "1" },
    { "col:1,2,3;pl", "has:3", "false" },
    { "col:1,2,3;pl", "ceil:3", "~" },
    { "col:1,2,3;pl", "floor:3", "2" },
    { "col:1,2,3;pl", "higher:3", "~" },
    { "col:1,2,3;pl", "lower:3", "2" },
    { "col:1,2,3;pl", "has:5", "false" },
    { "col:1,2,3;pl", "ceil:5", "~" },
    { "col:1,2,3;pl", "floor:5", "2" },
    { "col:1,2,3;pl", "higher:5", "~" },
    { "col:1,2,3;pl", "lower:5", "2" },
    { "col:1,2,3;pl", "has:9", "false" },
    { "col:1,2,3;pl", "ceil:9", "~" },
    { "col:1,2,3;pl", "floor:9", "2" },
    { "col:1,2,3;pl", "higher:9", "~" },
    { "col:1,2,3;pl", "lower:9", "2" },
    { "col:1,2,3;pl", "has:~", "!NullPointerException" },
    { "col:1,2,3;pl", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;pl", "hasall:1,2", "true" },
    { "col:1,2,3;pl", "hasall:9", "false" },
    { "col:1,2,3;pl", "do:a:4", "true" },
    { "col:1,2,3;pl", "do:a:2", "false" },
    { "col:1,2,3;pl", "do:rm:2", "true" },
    { "col:1,2,3;pl", "do:pf", "1" },
    { "col:1,2,3;pl", "do:pl", "2" },
    { "col:1,2,3;pl", "do:cl", "done" },
    { "col:1,2,3;pl", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;pl", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;pl", "do:aa:~", "!NullPointerException" },
    { "col:1,2,3;pl", "do:rma:~", "!NullPointerException" },
    { "col:1,2,3;pl", "do:rt:~", "!NullPointerException" },
    { "col:1,2,3;pf;pf", "str", "[3]" },
    { "col:1,2,3;pf;pf", "size", "1" },
    { "col:1,2,3;pf;pf", "empty", "false" },
    { "col:1,2,3;pf;pf", "hash", "3" },
    { "col:1,2,3;pf;pf", "first", "3" },
    { "col:1,2,3;pf;pf", "last", "3" },
    { "col:1,2,3;pf;pf", "ta", "[3]" },
    { "col:1,2,3;pf;pf", "itn", "3" },
    { "col:1,2,3;pf;pf", "ith", "3" },
    { "col:1,2,3;pf;pf", "eqself", "true" },
    { "col:1,2,3;pf;pf", "has:0", "false" },
    { "col:1,2,3;pf;pf", "ceil:0", "3" },
    { "col:1,2,3;pf;pf", "floor:0", "~" },
    { "col:1,2,3;pf;pf", "higher:0", "3" },
    { "col:1,2,3;pf;pf", "lower:0", "~" },
    { "col:1,2,3;pf;pf", "has:1", "false" },
    { "col:1,2,3;pf;pf", "ceil:1", "3" },
    { "col:1,2,3;pf;pf", "floor:1", "~" },
    { "col:1,2,3;pf;pf", "higher:1", "3" },
    { "col:1,2,3;pf;pf", "lower:1", "~" },
    { "col:1,2,3;pf;pf", "has:2", "false" },
    { "col:1,2,3;pf;pf", "ceil:2", "3" },
    { "col:1,2,3;pf;pf", "floor:2", "~" },
    { "col:1,2,3;pf;pf", "higher:2", "3" },
    { "col:1,2,3;pf;pf", "lower:2", "~" },
    { "col:1,2,3;pf;pf", "has:3", "true" },
    { "col:1,2,3;pf;pf", "ceil:3", "3" },
    { "col:1,2,3;pf;pf", "floor:3", "3" },
    { "col:1,2,3;pf;pf", "higher:3", "~" },
    { "col:1,2,3;pf;pf", "lower:3", "~" },
    { "col:1,2,3;pf;pf", "has:5", "false" },
    { "col:1,2,3;pf;pf", "ceil:5", "~" },
    { "col:1,2,3;pf;pf", "floor:5", "3" },
    { "col:1,2,3;pf;pf", "higher:5", "~" },
    { "col:1,2,3;pf;pf", "lower:5", "3" },
    { "col:1,2,3;pf;pf", "has:9", "false" },
    { "col:1,2,3;pf;pf", "ceil:9", "~" },
    { "col:1,2,3;pf;pf", "floor:9", "3" },
    { "col:1,2,3;pf;pf", "higher:9", "~" },
    { "col:1,2,3;pf;pf", "lower:9", "3" },
    { "col:1,2,3;pf;pf", "has:~", "!NullPointerException" },
    { "col:1,2,3;pf;pf", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;pf;pf", "hasall:1,2", "false" },
    { "col:1,2,3;pf;pf", "hasall:9", "false" },
    { "col:1,2,3;pf;pf", "do:a:4", "true" },
    { "col:1,2,3;pf;pf", "do:a:2", "true" },
    { "col:1,2,3;pf;pf", "do:rm:2", "false" },
    { "col:1,2,3;pf;pf", "do:pf", "3" },
    { "col:1,2,3;pf;pf", "do:pl", "3" },
    { "col:1,2,3;pf;pf", "do:cl", "done" },
    { "col:1,2,3;pf;pf", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;pf;pf", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;pf;pf", "do:aa:~", "!NullPointerException" },
    { "col:1,2,3;pf;pf", "do:rma:~", "!NullPointerException" },
    { "col:1,2,3;pf;pf", "do:rt:~", "!NullPointerException" },
    { "col:1,2;aa:3,4", "str", "[1, 2, 3, 4]" },
    { "col:1,2;aa:3,4", "size", "4" },
    { "col:1,2;aa:3,4", "empty", "false" },
    { "col:1,2;aa:3,4", "hash", "10" },
    { "col:1,2;aa:3,4", "first", "1" },
    { "col:1,2;aa:3,4", "last", "4" },
    { "col:1,2;aa:3,4", "ta", "[1, 2, 3, 4]" },
    { "col:1,2;aa:3,4", "itn", "1,2,3,4" },
    { "col:1,2;aa:3,4", "ith", "4,3,2,1" },
    { "col:1,2;aa:3,4", "eqself", "true" },
    { "col:1,2;aa:3,4", "has:0", "false" },
    { "col:1,2;aa:3,4", "ceil:0", "1" },
    { "col:1,2;aa:3,4", "floor:0", "~" },
    { "col:1,2;aa:3,4", "higher:0", "1" },
    { "col:1,2;aa:3,4", "lower:0", "~" },
    { "col:1,2;aa:3,4", "has:1", "true" },
    { "col:1,2;aa:3,4", "ceil:1", "1" },
    { "col:1,2;aa:3,4", "floor:1", "1" },
    { "col:1,2;aa:3,4", "higher:1", "2" },
    { "col:1,2;aa:3,4", "lower:1", "~" },
    { "col:1,2;aa:3,4", "has:2", "true" },
    { "col:1,2;aa:3,4", "ceil:2", "2" },
    { "col:1,2;aa:3,4", "floor:2", "2" },
    { "col:1,2;aa:3,4", "higher:2", "3" },
    { "col:1,2;aa:3,4", "lower:2", "1" },
    { "col:1,2;aa:3,4", "has:3", "true" },
    { "col:1,2;aa:3,4", "ceil:3", "3" },
    { "col:1,2;aa:3,4", "floor:3", "3" },
    { "col:1,2;aa:3,4", "higher:3", "4" },
    { "col:1,2;aa:3,4", "lower:3", "2" },
    { "col:1,2;aa:3,4", "has:5", "false" },
    { "col:1,2;aa:3,4", "ceil:5", "~" },
    { "col:1,2;aa:3,4", "floor:5", "4" },
    { "col:1,2;aa:3,4", "higher:5", "~" },
    { "col:1,2;aa:3,4", "lower:5", "4" },
    { "col:1,2;aa:3,4", "has:9", "false" },
    { "col:1,2;aa:3,4", "ceil:9", "~" },
    { "col:1,2;aa:3,4", "floor:9", "4" },
    { "col:1,2;aa:3,4", "higher:9", "~" },
    { "col:1,2;aa:3,4", "lower:9", "4" },
    { "col:1,2;aa:3,4", "has:~", "!NullPointerException" },
    { "col:1,2;aa:3,4", "ceil:~", "!NullPointerException" },
    { "col:1,2;aa:3,4", "hasall:1,2", "true" },
    { "col:1,2;aa:3,4", "hasall:9", "false" },
    { "col:1,2;aa:3,4", "do:a:4", "false" },
    { "col:1,2;aa:3,4", "do:a:2", "false" },
    { "col:1,2;aa:3,4", "do:rm:2", "true" },
    { "col:1,2;aa:3,4", "do:pf", "1" },
    { "col:1,2;aa:3,4", "do:pl", "4" },
    { "col:1,2;aa:3,4", "do:cl", "done" },
    { "col:1,2;aa:3,4", "do:a:~", "!NullPointerException" },
    { "col:1,2;aa:3,4", "do:rm:~", "!NullPointerException" },
    { "col:1,2;aa:3,4", "do:aa:~", "!NullPointerException" },
    { "col:1,2;aa:3,4", "do:rma:~", "!NullPointerException" },
    { "col:1,2;aa:3,4", "do:rt:~", "!NullPointerException" },
    { "col:1,2;aa:2,3", "str", "[1, 2, 3]" },
    { "col:1,2;aa:2,3", "size", "3" },
    { "col:1,2;aa:2,3", "empty", "false" },
    { "col:1,2;aa:2,3", "hash", "6" },
    { "col:1,2;aa:2,3", "first", "1" },
    { "col:1,2;aa:2,3", "last", "3" },
    { "col:1,2;aa:2,3", "ta", "[1, 2, 3]" },
    { "col:1,2;aa:2,3", "itn", "1,2,3" },
    { "col:1,2;aa:2,3", "ith", "3,2,1" },
    { "col:1,2;aa:2,3", "eqself", "true" },
    { "col:1,2;aa:2,3", "has:0", "false" },
    { "col:1,2;aa:2,3", "ceil:0", "1" },
    { "col:1,2;aa:2,3", "floor:0", "~" },
    { "col:1,2;aa:2,3", "higher:0", "1" },
    { "col:1,2;aa:2,3", "lower:0", "~" },
    { "col:1,2;aa:2,3", "has:1", "true" },
    { "col:1,2;aa:2,3", "ceil:1", "1" },
    { "col:1,2;aa:2,3", "floor:1", "1" },
    { "col:1,2;aa:2,3", "higher:1", "2" },
    { "col:1,2;aa:2,3", "lower:1", "~" },
    { "col:1,2;aa:2,3", "has:2", "true" },
    { "col:1,2;aa:2,3", "ceil:2", "2" },
    { "col:1,2;aa:2,3", "floor:2", "2" },
    { "col:1,2;aa:2,3", "higher:2", "3" },
    { "col:1,2;aa:2,3", "lower:2", "1" },
    { "col:1,2;aa:2,3", "has:3", "true" },
    { "col:1,2;aa:2,3", "ceil:3", "3" },
    { "col:1,2;aa:2,3", "floor:3", "3" },
    { "col:1,2;aa:2,3", "higher:3", "~" },
    { "col:1,2;aa:2,3", "lower:3", "2" },
    { "col:1,2;aa:2,3", "has:5", "false" },
    { "col:1,2;aa:2,3", "ceil:5", "~" },
    { "col:1,2;aa:2,3", "floor:5", "3" },
    { "col:1,2;aa:2,3", "higher:5", "~" },
    { "col:1,2;aa:2,3", "lower:5", "3" },
    { "col:1,2;aa:2,3", "has:9", "false" },
    { "col:1,2;aa:2,3", "ceil:9", "~" },
    { "col:1,2;aa:2,3", "floor:9", "3" },
    { "col:1,2;aa:2,3", "higher:9", "~" },
    { "col:1,2;aa:2,3", "lower:9", "3" },
    { "col:1,2;aa:2,3", "has:~", "!NullPointerException" },
    { "col:1,2;aa:2,3", "ceil:~", "!NullPointerException" },
    { "col:1,2;aa:2,3", "hasall:1,2", "true" },
    { "col:1,2;aa:2,3", "hasall:9", "false" },
    { "col:1,2;aa:2,3", "do:a:4", "true" },
    { "col:1,2;aa:2,3", "do:a:2", "false" },
    { "col:1,2;aa:2,3", "do:rm:2", "true" },
    { "col:1,2;aa:2,3", "do:pf", "1" },
    { "col:1,2;aa:2,3", "do:pl", "3" },
    { "col:1,2;aa:2,3", "do:cl", "done" },
    { "col:1,2;aa:2,3", "do:a:~", "!NullPointerException" },
    { "col:1,2;aa:2,3", "do:rm:~", "!NullPointerException" },
    { "col:1,2;aa:2,3", "do:aa:~", "!NullPointerException" },
    { "col:1,2;aa:2,3", "do:rma:~", "!NullPointerException" },
    { "col:1,2;aa:2,3", "do:rt:~", "!NullPointerException" },
    { "col:1,2,3,4;rma:2,3", "str", "[1, 4]" },
    { "col:1,2,3,4;rma:2,3", "size", "2" },
    { "col:1,2,3,4;rma:2,3", "empty", "false" },
    { "col:1,2,3,4;rma:2,3", "hash", "5" },
    { "col:1,2,3,4;rma:2,3", "first", "1" },
    { "col:1,2,3,4;rma:2,3", "last", "4" },
    { "col:1,2,3,4;rma:2,3", "ta", "[1, 4]" },
    { "col:1,2,3,4;rma:2,3", "itn", "1,4" },
    { "col:1,2,3,4;rma:2,3", "ith", "4,1" },
    { "col:1,2,3,4;rma:2,3", "eqself", "true" },
    { "col:1,2,3,4;rma:2,3", "has:0", "false" },
    { "col:1,2,3,4;rma:2,3", "ceil:0", "1" },
    { "col:1,2,3,4;rma:2,3", "floor:0", "~" },
    { "col:1,2,3,4;rma:2,3", "higher:0", "1" },
    { "col:1,2,3,4;rma:2,3", "lower:0", "~" },
    { "col:1,2,3,4;rma:2,3", "has:1", "true" },
    { "col:1,2,3,4;rma:2,3", "ceil:1", "1" },
    { "col:1,2,3,4;rma:2,3", "floor:1", "1" },
    { "col:1,2,3,4;rma:2,3", "higher:1", "4" },
    { "col:1,2,3,4;rma:2,3", "lower:1", "~" },
    { "col:1,2,3,4;rma:2,3", "has:2", "false" },
    { "col:1,2,3,4;rma:2,3", "ceil:2", "4" },
    { "col:1,2,3,4;rma:2,3", "floor:2", "1" },
    { "col:1,2,3,4;rma:2,3", "higher:2", "4" },
    { "col:1,2,3,4;rma:2,3", "lower:2", "1" },
    { "col:1,2,3,4;rma:2,3", "has:3", "false" },
    { "col:1,2,3,4;rma:2,3", "ceil:3", "4" },
    { "col:1,2,3,4;rma:2,3", "floor:3", "1" },
    { "col:1,2,3,4;rma:2,3", "higher:3", "4" },
    { "col:1,2,3,4;rma:2,3", "lower:3", "1" },
    { "col:1,2,3,4;rma:2,3", "has:5", "false" },
    { "col:1,2,3,4;rma:2,3", "ceil:5", "~" },
    { "col:1,2,3,4;rma:2,3", "floor:5", "4" },
    { "col:1,2,3,4;rma:2,3", "higher:5", "~" },
    { "col:1,2,3,4;rma:2,3", "lower:5", "4" },
    { "col:1,2,3,4;rma:2,3", "has:9", "false" },
    { "col:1,2,3,4;rma:2,3", "ceil:9", "~" },
    { "col:1,2,3,4;rma:2,3", "floor:9", "4" },
    { "col:1,2,3,4;rma:2,3", "higher:9", "~" },
    { "col:1,2,3,4;rma:2,3", "lower:9", "4" },
    { "col:1,2,3,4;rma:2,3", "has:~", "!NullPointerException" },
    { "col:1,2,3,4;rma:2,3", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4;rma:2,3", "hasall:1,2", "false" },
    { "col:1,2,3,4;rma:2,3", "hasall:9", "false" },
    { "col:1,2,3,4;rma:2,3", "do:a:4", "false" },
    { "col:1,2,3,4;rma:2,3", "do:a:2", "true" },
    { "col:1,2,3,4;rma:2,3", "do:rm:2", "false" },
    { "col:1,2,3,4;rma:2,3", "do:pf", "1" },
    { "col:1,2,3,4;rma:2,3", "do:pl", "4" },
    { "col:1,2,3,4;rma:2,3", "do:cl", "done" },
    { "col:1,2,3,4;rma:2,3", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4;rma:2,3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4;rma:2,3", "do:aa:~", "!NullPointerException" },
    { "col:1,2,3,4;rma:2,3", "do:rma:~", "!NullPointerException" },
    { "col:1,2,3,4;rma:2,3", "do:rt:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:2,3", "str", "[2, 3]" },
    { "col:1,2,3,4;rt:2,3", "size", "2" },
    { "col:1,2,3,4;rt:2,3", "empty", "false" },
    { "col:1,2,3,4;rt:2,3", "hash", "5" },
    { "col:1,2,3,4;rt:2,3", "first", "2" },
    { "col:1,2,3,4;rt:2,3", "last", "3" },
    { "col:1,2,3,4;rt:2,3", "ta", "[2, 3]" },
    { "col:1,2,3,4;rt:2,3", "itn", "2,3" },
    { "col:1,2,3,4;rt:2,3", "ith", "3,2" },
    { "col:1,2,3,4;rt:2,3", "eqself", "true" },
    { "col:1,2,3,4;rt:2,3", "has:0", "false" },
    { "col:1,2,3,4;rt:2,3", "ceil:0", "2" },
    { "col:1,2,3,4;rt:2,3", "floor:0", "~" },
    { "col:1,2,3,4;rt:2,3", "higher:0", "2" },
    { "col:1,2,3,4;rt:2,3", "lower:0", "~" },
    { "col:1,2,3,4;rt:2,3", "has:1", "false" },
    { "col:1,2,3,4;rt:2,3", "ceil:1", "2" },
    { "col:1,2,3,4;rt:2,3", "floor:1", "~" },
    { "col:1,2,3,4;rt:2,3", "higher:1", "2" },
    { "col:1,2,3,4;rt:2,3", "lower:1", "~" },
    { "col:1,2,3,4;rt:2,3", "has:2", "true" },
    { "col:1,2,3,4;rt:2,3", "ceil:2", "2" },
    { "col:1,2,3,4;rt:2,3", "floor:2", "2" },
    { "col:1,2,3,4;rt:2,3", "higher:2", "3" },
    { "col:1,2,3,4;rt:2,3", "lower:2", "~" },
    { "col:1,2,3,4;rt:2,3", "has:3", "true" },
    { "col:1,2,3,4;rt:2,3", "ceil:3", "3" },
    { "col:1,2,3,4;rt:2,3", "floor:3", "3" },
    { "col:1,2,3,4;rt:2,3", "higher:3", "~" },
    { "col:1,2,3,4;rt:2,3", "lower:3", "2" },
    { "col:1,2,3,4;rt:2,3", "has:5", "false" },
    { "col:1,2,3,4;rt:2,3", "ceil:5", "~" },
    { "col:1,2,3,4;rt:2,3", "floor:5", "3" },
    { "col:1,2,3,4;rt:2,3", "higher:5", "~" },
    { "col:1,2,3,4;rt:2,3", "lower:5", "3" },
    { "col:1,2,3,4;rt:2,3", "has:9", "false" },
    { "col:1,2,3,4;rt:2,3", "ceil:9", "~" },
    { "col:1,2,3,4;rt:2,3", "floor:9", "3" },
    { "col:1,2,3,4;rt:2,3", "higher:9", "~" },
    { "col:1,2,3,4;rt:2,3", "lower:9", "3" },
    { "col:1,2,3,4;rt:2,3", "has:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:2,3", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:2,3", "hasall:1,2", "false" },
    { "col:1,2,3,4;rt:2,3", "hasall:9", "false" },
    { "col:1,2,3,4;rt:2,3", "do:a:4", "true" },
    { "col:1,2,3,4;rt:2,3", "do:a:2", "false" },
    { "col:1,2,3,4;rt:2,3", "do:rm:2", "true" },
    { "col:1,2,3,4;rt:2,3", "do:pf", "2" },
    { "col:1,2,3,4;rt:2,3", "do:pl", "3" },
    { "col:1,2,3,4;rt:2,3", "do:cl", "done" },
    { "col:1,2,3,4;rt:2,3", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:2,3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:2,3", "do:aa:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:2,3", "do:rma:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:2,3", "do:rt:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:9", "str", "[]" },
    { "col:1,2,3,4;rt:9", "size", "0" },
    { "col:1,2,3,4;rt:9", "empty", "true" },
    { "col:1,2,3,4;rt:9", "hash", "0" },
    { "col:1,2,3,4;rt:9", "first", "!NoSuchElementException" },
    { "col:1,2,3,4;rt:9", "last", "!NoSuchElementException" },
    { "col:1,2,3,4;rt:9", "ta", "[]" },
    { "col:1,2,3,4;rt:9", "itn", "" },
    { "col:1,2,3,4;rt:9", "ith", "" },
    { "col:1,2,3,4;rt:9", "eqself", "true" },
    { "col:1,2,3,4;rt:9", "has:0", "false" },
    { "col:1,2,3,4;rt:9", "ceil:0", "~" },
    { "col:1,2,3,4;rt:9", "floor:0", "~" },
    { "col:1,2,3,4;rt:9", "higher:0", "~" },
    { "col:1,2,3,4;rt:9", "lower:0", "~" },
    { "col:1,2,3,4;rt:9", "has:1", "false" },
    { "col:1,2,3,4;rt:9", "ceil:1", "~" },
    { "col:1,2,3,4;rt:9", "floor:1", "~" },
    { "col:1,2,3,4;rt:9", "higher:1", "~" },
    { "col:1,2,3,4;rt:9", "lower:1", "~" },
    { "col:1,2,3,4;rt:9", "has:2", "false" },
    { "col:1,2,3,4;rt:9", "ceil:2", "~" },
    { "col:1,2,3,4;rt:9", "floor:2", "~" },
    { "col:1,2,3,4;rt:9", "higher:2", "~" },
    { "col:1,2,3,4;rt:9", "lower:2", "~" },
    { "col:1,2,3,4;rt:9", "has:3", "false" },
    { "col:1,2,3,4;rt:9", "ceil:3", "~" },
    { "col:1,2,3,4;rt:9", "floor:3", "~" },
    { "col:1,2,3,4;rt:9", "higher:3", "~" },
    { "col:1,2,3,4;rt:9", "lower:3", "~" },
    { "col:1,2,3,4;rt:9", "has:5", "false" },
    { "col:1,2,3,4;rt:9", "ceil:5", "~" },
    { "col:1,2,3,4;rt:9", "floor:5", "~" },
    { "col:1,2,3,4;rt:9", "higher:5", "~" },
    { "col:1,2,3,4;rt:9", "lower:5", "~" },
    { "col:1,2,3,4;rt:9", "has:9", "false" },
    { "col:1,2,3,4;rt:9", "ceil:9", "~" },
    { "col:1,2,3,4;rt:9", "floor:9", "~" },
    { "col:1,2,3,4;rt:9", "higher:9", "~" },
    { "col:1,2,3,4;rt:9", "lower:9", "~" },
    { "col:1,2,3,4;rt:9", "has:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:9", "ceil:~", "~" },
    { "col:1,2,3,4;rt:9", "hasall:1,2", "false" },
    { "col:1,2,3,4;rt:9", "hasall:9", "false" },
    { "col:1,2,3,4;rt:9", "do:a:4", "true" },
    { "col:1,2,3,4;rt:9", "do:a:2", "true" },
    { "col:1,2,3,4;rt:9", "do:rm:2", "false" },
    { "col:1,2,3,4;rt:9", "do:pf", "~" },
    { "col:1,2,3,4;rt:9", "do:pl", "~" },
    { "col:1,2,3,4;rt:9", "do:cl", "done" },
    { "col:1,2,3,4;rt:9", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:9", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:9", "do:aa:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:9", "do:rma:~", "!NullPointerException" },
    { "col:1,2,3,4;rt:9", "do:rt:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:3", "str", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:3", "size", "3" },
    { "col:3,1,2;mk:hs:3", "empty", "false" },
    { "col:3,1,2;mk:hs:3", "hash", "6" },
    { "col:3,1,2;mk:hs:3", "first", "1" },
    { "col:3,1,2;mk:hs:3", "last", "3" },
    { "col:3,1,2;mk:hs:3", "ta", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:3", "itn", "1,2,3" },
    { "col:3,1,2;mk:hs:3", "ith", "3,2,1" },
    { "col:3,1,2;mk:hs:3", "eqself", "true" },
    { "col:3,1,2;mk:hs:3", "has:0", "false" },
    { "col:3,1,2;mk:hs:3", "ceil:0", "1" },
    { "col:3,1,2;mk:hs:3", "floor:0", "~" },
    { "col:3,1,2;mk:hs:3", "higher:0", "1" },
    { "col:3,1,2;mk:hs:3", "lower:0", "~" },
    { "col:3,1,2;mk:hs:3", "has:1", "true" },
    { "col:3,1,2;mk:hs:3", "ceil:1", "1" },
    { "col:3,1,2;mk:hs:3", "floor:1", "1" },
    { "col:3,1,2;mk:hs:3", "higher:1", "2" },
    { "col:3,1,2;mk:hs:3", "lower:1", "~" },
    { "col:3,1,2;mk:hs:3", "has:2", "true" },
    { "col:3,1,2;mk:hs:3", "ceil:2", "2" },
    { "col:3,1,2;mk:hs:3", "floor:2", "2" },
    { "col:3,1,2;mk:hs:3", "higher:2", "3" },
    { "col:3,1,2;mk:hs:3", "lower:2", "1" },
    { "col:3,1,2;mk:hs:3", "has:3", "true" },
    { "col:3,1,2;mk:hs:3", "ceil:3", "3" },
    { "col:3,1,2;mk:hs:3", "floor:3", "3" },
    { "col:3,1,2;mk:hs:3", "higher:3", "~" },
    { "col:3,1,2;mk:hs:3", "lower:3", "2" },
    { "col:3,1,2;mk:hs:3", "has:5", "false" },
    { "col:3,1,2;mk:hs:3", "ceil:5", "~" },
    { "col:3,1,2;mk:hs:3", "floor:5", "3" },
    { "col:3,1,2;mk:hs:3", "higher:5", "~" },
    { "col:3,1,2;mk:hs:3", "lower:5", "3" },
    { "col:3,1,2;mk:hs:3", "has:9", "false" },
    { "col:3,1,2;mk:hs:3", "ceil:9", "~" },
    { "col:3,1,2;mk:hs:3", "floor:9", "3" },
    { "col:3,1,2;mk:hs:3", "higher:9", "~" },
    { "col:3,1,2;mk:hs:3", "lower:9", "3" },
    { "col:3,1,2;mk:hs:3", "has:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:3", "ceil:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:3", "hasall:1,2", "true" },
    { "col:3,1,2;mk:hs:3", "hasall:9", "false" },
    { "col:3,1,2;mk:hs:3", "vstr", "[1, 2]" },
    { "col:3,1,2;mk:hs:3", "vsize", "2" },
    { "col:3,1,2;mk:hs:3", "vempty", "false" },
    { "col:3,1,2;mk:hs:3", "vhash", "3" },
    { "col:3,1,2;mk:hs:3", "vfirst", "1" },
    { "col:3,1,2;mk:hs:3", "vlast", "2" },
    { "col:3,1,2;mk:hs:3", "vitn", "1,2" },
    { "col:3,1,2;mk:hs:3", "vith", "2,1" },
    { "col:3,1,2;mk:hs:3", "veqself", "true" },
    { "col:3,1,2;mk:hs:3", "vhas:0", "false" },
    { "col:3,1,2;mk:hs:3", "vceil:0", "1" },
    { "col:3,1,2;mk:hs:3", "vfloor:0", "~" },
    { "col:3,1,2;mk:hs:3", "vhigher:0", "1" },
    { "col:3,1,2;mk:hs:3", "vlower:0", "~" },
    { "col:3,1,2;mk:hs:3", "vhas:1", "true" },
    { "col:3,1,2;mk:hs:3", "vceil:1", "1" },
    { "col:3,1,2;mk:hs:3", "vfloor:1", "1" },
    { "col:3,1,2;mk:hs:3", "vhigher:1", "2" },
    { "col:3,1,2;mk:hs:3", "vlower:1", "~" },
    { "col:3,1,2;mk:hs:3", "vhas:2", "true" },
    { "col:3,1,2;mk:hs:3", "vceil:2", "2" },
    { "col:3,1,2;mk:hs:3", "vfloor:2", "2" },
    { "col:3,1,2;mk:hs:3", "vhigher:2", "~" },
    { "col:3,1,2;mk:hs:3", "vlower:2", "1" },
    { "col:3,1,2;mk:hs:3", "vhas:3", "false" },
    { "col:3,1,2;mk:hs:3", "vceil:3", "~" },
    { "col:3,1,2;mk:hs:3", "vfloor:3", "2" },
    { "col:3,1,2;mk:hs:3", "vhigher:3", "~" },
    { "col:3,1,2;mk:hs:3", "vlower:3", "2" },
    { "col:3,1,2;mk:hs:3", "vhas:5", "false" },
    { "col:3,1,2;mk:hs:3", "vceil:5", "~" },
    { "col:3,1,2;mk:hs:3", "vfloor:5", "2" },
    { "col:3,1,2;mk:hs:3", "vhigher:5", "~" },
    { "col:3,1,2;mk:hs:3", "vlower:5", "2" },
    { "col:3,1,2;mk:hs:3", "vhas:9", "false" },
    { "col:3,1,2;mk:hs:3", "vceil:9", "~" },
    { "col:3,1,2;mk:hs:3", "vfloor:9", "2" },
    { "col:3,1,2;mk:hs:3", "vhigher:9", "~" },
    { "col:3,1,2;mk:hs:3", "vlower:9", "2" },
    { "col:3,1,2;mk:hs:3", "vfirst", "1" },
    { "col:3,1,2;mk:hs:3", "vlast", "2" },
    { "col:3,1,2;mk:hs:3", "do:a:9", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hs:3", "do:a:0", "true" },
    { "col:3,1,2;mk:hs:3", "do:a:2", "false" },
    { "col:3,1,2;mk:hs:3", "do:rm:1", "true" },
    { "col:3,1,2;mk:hs:3", "do:cl", "done" },
    { "col:3,1,2;mk:hs:3", "do:pf", "1" },
    { "col:3,1,2;mk:hs:3", "do:pl", "2" },
    { "col:3,1,2;mk:hs:3", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hs:3", "do:a:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:3", "do:rm:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:3,true", "str", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:3,true", "size", "3" },
    { "col:3,1,2;mk:hs:3,true", "empty", "false" },
    { "col:3,1,2;mk:hs:3,true", "hash", "6" },
    { "col:3,1,2;mk:hs:3,true", "first", "1" },
    { "col:3,1,2;mk:hs:3,true", "last", "3" },
    { "col:3,1,2;mk:hs:3,true", "ta", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:3,true", "itn", "1,2,3" },
    { "col:3,1,2;mk:hs:3,true", "ith", "3,2,1" },
    { "col:3,1,2;mk:hs:3,true", "eqself", "true" },
    { "col:3,1,2;mk:hs:3,true", "has:0", "false" },
    { "col:3,1,2;mk:hs:3,true", "ceil:0", "1" },
    { "col:3,1,2;mk:hs:3,true", "floor:0", "~" },
    { "col:3,1,2;mk:hs:3,true", "higher:0", "1" },
    { "col:3,1,2;mk:hs:3,true", "lower:0", "~" },
    { "col:3,1,2;mk:hs:3,true", "has:1", "true" },
    { "col:3,1,2;mk:hs:3,true", "ceil:1", "1" },
    { "col:3,1,2;mk:hs:3,true", "floor:1", "1" },
    { "col:3,1,2;mk:hs:3,true", "higher:1", "2" },
    { "col:3,1,2;mk:hs:3,true", "lower:1", "~" },
    { "col:3,1,2;mk:hs:3,true", "has:2", "true" },
    { "col:3,1,2;mk:hs:3,true", "ceil:2", "2" },
    { "col:3,1,2;mk:hs:3,true", "floor:2", "2" },
    { "col:3,1,2;mk:hs:3,true", "higher:2", "3" },
    { "col:3,1,2;mk:hs:3,true", "lower:2", "1" },
    { "col:3,1,2;mk:hs:3,true", "has:3", "true" },
    { "col:3,1,2;mk:hs:3,true", "ceil:3", "3" },
    { "col:3,1,2;mk:hs:3,true", "floor:3", "3" },
    { "col:3,1,2;mk:hs:3,true", "higher:3", "~" },
    { "col:3,1,2;mk:hs:3,true", "lower:3", "2" },
    { "col:3,1,2;mk:hs:3,true", "has:5", "false" },
    { "col:3,1,2;mk:hs:3,true", "ceil:5", "~" },
    { "col:3,1,2;mk:hs:3,true", "floor:5", "3" },
    { "col:3,1,2;mk:hs:3,true", "higher:5", "~" },
    { "col:3,1,2;mk:hs:3,true", "lower:5", "3" },
    { "col:3,1,2;mk:hs:3,true", "has:9", "false" },
    { "col:3,1,2;mk:hs:3,true", "ceil:9", "~" },
    { "col:3,1,2;mk:hs:3,true", "floor:9", "3" },
    { "col:3,1,2;mk:hs:3,true", "higher:9", "~" },
    { "col:3,1,2;mk:hs:3,true", "lower:9", "3" },
    { "col:3,1,2;mk:hs:3,true", "has:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:3,true", "ceil:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:3,true", "hasall:1,2", "true" },
    { "col:3,1,2;mk:hs:3,true", "hasall:9", "false" },
    { "col:3,1,2;mk:hs:3,true", "vstr", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:3,true", "vsize", "3" },
    { "col:3,1,2;mk:hs:3,true", "vempty", "false" },
    { "col:3,1,2;mk:hs:3,true", "vhash", "6" },
    { "col:3,1,2;mk:hs:3,true", "vfirst", "1" },
    { "col:3,1,2;mk:hs:3,true", "vlast", "3" },
    { "col:3,1,2;mk:hs:3,true", "vitn", "1,2,3" },
    { "col:3,1,2;mk:hs:3,true", "vith", "3,2,1" },
    { "col:3,1,2;mk:hs:3,true", "veqself", "true" },
    { "col:3,1,2;mk:hs:3,true", "vhas:0", "false" },
    { "col:3,1,2;mk:hs:3,true", "vceil:0", "1" },
    { "col:3,1,2;mk:hs:3,true", "vfloor:0", "~" },
    { "col:3,1,2;mk:hs:3,true", "vhigher:0", "1" },
    { "col:3,1,2;mk:hs:3,true", "vlower:0", "~" },
    { "col:3,1,2;mk:hs:3,true", "vhas:1", "true" },
    { "col:3,1,2;mk:hs:3,true", "vceil:1", "1" },
    { "col:3,1,2;mk:hs:3,true", "vfloor:1", "1" },
    { "col:3,1,2;mk:hs:3,true", "vhigher:1", "2" },
    { "col:3,1,2;mk:hs:3,true", "vlower:1", "~" },
    { "col:3,1,2;mk:hs:3,true", "vhas:2", "true" },
    { "col:3,1,2;mk:hs:3,true", "vceil:2", "2" },
    { "col:3,1,2;mk:hs:3,true", "vfloor:2", "2" },
    { "col:3,1,2;mk:hs:3,true", "vhigher:2", "3" },
    { "col:3,1,2;mk:hs:3,true", "vlower:2", "1" },
    { "col:3,1,2;mk:hs:3,true", "vhas:3", "true" },
    { "col:3,1,2;mk:hs:3,true", "vceil:3", "3" },
    { "col:3,1,2;mk:hs:3,true", "vfloor:3", "3" },
    { "col:3,1,2;mk:hs:3,true", "vhigher:3", "~" },
    { "col:3,1,2;mk:hs:3,true", "vlower:3", "2" },
    { "col:3,1,2;mk:hs:3,true", "vhas:5", "false" },
    { "col:3,1,2;mk:hs:3,true", "vceil:5", "~" },
    { "col:3,1,2;mk:hs:3,true", "vfloor:5", "3" },
    { "col:3,1,2;mk:hs:3,true", "vhigher:5", "~" },
    { "col:3,1,2;mk:hs:3,true", "vlower:5", "3" },
    { "col:3,1,2;mk:hs:3,true", "vhas:9", "false" },
    { "col:3,1,2;mk:hs:3,true", "vceil:9", "~" },
    { "col:3,1,2;mk:hs:3,true", "vfloor:9", "3" },
    { "col:3,1,2;mk:hs:3,true", "vhigher:9", "~" },
    { "col:3,1,2;mk:hs:3,true", "vlower:9", "3" },
    { "col:3,1,2;mk:hs:3,true", "vfirst", "1" },
    { "col:3,1,2;mk:hs:3,true", "vlast", "3" },
    { "col:3,1,2;mk:hs:3,true", "do:a:9", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hs:3,true", "do:a:0", "true" },
    { "col:3,1,2;mk:hs:3,true", "do:a:2", "false" },
    { "col:3,1,2;mk:hs:3,true", "do:rm:1", "true" },
    { "col:3,1,2;mk:hs:3,true", "do:cl", "done" },
    { "col:3,1,2;mk:hs:3,true", "do:pf", "1" },
    { "col:3,1,2;mk:hs:3,true", "do:pl", "3" },
    { "col:3,1,2;mk:hs:3,true", "do:aa:2,3", "false" },
    { "col:3,1,2;mk:hs:3,true", "do:a:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:3,true", "do:rm:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:1", "str", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:1", "size", "3" },
    { "col:3,1,2;mk:hs:1", "empty", "false" },
    { "col:3,1,2;mk:hs:1", "hash", "6" },
    { "col:3,1,2;mk:hs:1", "first", "1" },
    { "col:3,1,2;mk:hs:1", "last", "3" },
    { "col:3,1,2;mk:hs:1", "ta", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:1", "itn", "1,2,3" },
    { "col:3,1,2;mk:hs:1", "ith", "3,2,1" },
    { "col:3,1,2;mk:hs:1", "eqself", "true" },
    { "col:3,1,2;mk:hs:1", "has:0", "false" },
    { "col:3,1,2;mk:hs:1", "ceil:0", "1" },
    { "col:3,1,2;mk:hs:1", "floor:0", "~" },
    { "col:3,1,2;mk:hs:1", "higher:0", "1" },
    { "col:3,1,2;mk:hs:1", "lower:0", "~" },
    { "col:3,1,2;mk:hs:1", "has:1", "true" },
    { "col:3,1,2;mk:hs:1", "ceil:1", "1" },
    { "col:3,1,2;mk:hs:1", "floor:1", "1" },
    { "col:3,1,2;mk:hs:1", "higher:1", "2" },
    { "col:3,1,2;mk:hs:1", "lower:1", "~" },
    { "col:3,1,2;mk:hs:1", "has:2", "true" },
    { "col:3,1,2;mk:hs:1", "ceil:2", "2" },
    { "col:3,1,2;mk:hs:1", "floor:2", "2" },
    { "col:3,1,2;mk:hs:1", "higher:2", "3" },
    { "col:3,1,2;mk:hs:1", "lower:2", "1" },
    { "col:3,1,2;mk:hs:1", "has:3", "true" },
    { "col:3,1,2;mk:hs:1", "ceil:3", "3" },
    { "col:3,1,2;mk:hs:1", "floor:3", "3" },
    { "col:3,1,2;mk:hs:1", "higher:3", "~" },
    { "col:3,1,2;mk:hs:1", "lower:3", "2" },
    { "col:3,1,2;mk:hs:1", "has:5", "false" },
    { "col:3,1,2;mk:hs:1", "ceil:5", "~" },
    { "col:3,1,2;mk:hs:1", "floor:5", "3" },
    { "col:3,1,2;mk:hs:1", "higher:5", "~" },
    { "col:3,1,2;mk:hs:1", "lower:5", "3" },
    { "col:3,1,2;mk:hs:1", "has:9", "false" },
    { "col:3,1,2;mk:hs:1", "ceil:9", "~" },
    { "col:3,1,2;mk:hs:1", "floor:9", "3" },
    { "col:3,1,2;mk:hs:1", "higher:9", "~" },
    { "col:3,1,2;mk:hs:1", "lower:9", "3" },
    { "col:3,1,2;mk:hs:1", "has:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:1", "ceil:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:1", "hasall:1,2", "true" },
    { "col:3,1,2;mk:hs:1", "hasall:9", "false" },
    { "col:3,1,2;mk:hs:1", "vstr", "[]" },
    { "col:3,1,2;mk:hs:1", "vsize", "0" },
    { "col:3,1,2;mk:hs:1", "vempty", "true" },
    { "col:3,1,2;mk:hs:1", "vhash", "0" },
    { "col:3,1,2;mk:hs:1", "vfirst", "!NoSuchElementException" },
    { "col:3,1,2;mk:hs:1", "vlast", "!NoSuchElementException" },
    { "col:3,1,2;mk:hs:1", "vitn", "" },
    { "col:3,1,2;mk:hs:1", "vith", "" },
    { "col:3,1,2;mk:hs:1", "veqself", "true" },
    { "col:3,1,2;mk:hs:1", "vhas:0", "false" },
    { "col:3,1,2;mk:hs:1", "vceil:0", "~" },
    { "col:3,1,2;mk:hs:1", "vfloor:0", "~" },
    { "col:3,1,2;mk:hs:1", "vhigher:0", "~" },
    { "col:3,1,2;mk:hs:1", "vlower:0", "~" },
    { "col:3,1,2;mk:hs:1", "vhas:1", "false" },
    { "col:3,1,2;mk:hs:1", "vceil:1", "~" },
    { "col:3,1,2;mk:hs:1", "vfloor:1", "~" },
    { "col:3,1,2;mk:hs:1", "vhigher:1", "~" },
    { "col:3,1,2;mk:hs:1", "vlower:1", "~" },
    { "col:3,1,2;mk:hs:1", "vhas:2", "false" },
    { "col:3,1,2;mk:hs:1", "vceil:2", "~" },
    { "col:3,1,2;mk:hs:1", "vfloor:2", "~" },
    { "col:3,1,2;mk:hs:1", "vhigher:2", "~" },
    { "col:3,1,2;mk:hs:1", "vlower:2", "~" },
    { "col:3,1,2;mk:hs:1", "vhas:3", "false" },
    { "col:3,1,2;mk:hs:1", "vceil:3", "~" },
    { "col:3,1,2;mk:hs:1", "vfloor:3", "~" },
    { "col:3,1,2;mk:hs:1", "vhigher:3", "~" },
    { "col:3,1,2;mk:hs:1", "vlower:3", "~" },
    { "col:3,1,2;mk:hs:1", "vhas:5", "false" },
    { "col:3,1,2;mk:hs:1", "vceil:5", "~" },
    { "col:3,1,2;mk:hs:1", "vfloor:5", "~" },
    { "col:3,1,2;mk:hs:1", "vhigher:5", "~" },
    { "col:3,1,2;mk:hs:1", "vlower:5", "~" },
    { "col:3,1,2;mk:hs:1", "vhas:9", "false" },
    { "col:3,1,2;mk:hs:1", "vceil:9", "~" },
    { "col:3,1,2;mk:hs:1", "vfloor:9", "~" },
    { "col:3,1,2;mk:hs:1", "vhigher:9", "~" },
    { "col:3,1,2;mk:hs:1", "vlower:9", "~" },
    { "col:3,1,2;mk:hs:1", "vfirst", "!NoSuchElementException" },
    { "col:3,1,2;mk:hs:1", "vlast", "!NoSuchElementException" },
    { "col:3,1,2;mk:hs:1", "do:a:9", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hs:1", "do:a:0", "true" },
    { "col:3,1,2;mk:hs:1", "do:a:2", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hs:1", "do:rm:1", "false" },
    { "col:3,1,2;mk:hs:1", "do:cl", "done" },
    { "col:3,1,2;mk:hs:1", "do:pf", "~" },
    { "col:3,1,2;mk:hs:1", "do:pl", "~" },
    { "col:3,1,2;mk:hs:1", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hs:1", "do:a:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:1", "do:rm:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:9", "str", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:9", "size", "3" },
    { "col:3,1,2;mk:hs:9", "empty", "false" },
    { "col:3,1,2;mk:hs:9", "hash", "6" },
    { "col:3,1,2;mk:hs:9", "first", "1" },
    { "col:3,1,2;mk:hs:9", "last", "3" },
    { "col:3,1,2;mk:hs:9", "ta", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:9", "itn", "1,2,3" },
    { "col:3,1,2;mk:hs:9", "ith", "3,2,1" },
    { "col:3,1,2;mk:hs:9", "eqself", "true" },
    { "col:3,1,2;mk:hs:9", "has:0", "false" },
    { "col:3,1,2;mk:hs:9", "ceil:0", "1" },
    { "col:3,1,2;mk:hs:9", "floor:0", "~" },
    { "col:3,1,2;mk:hs:9", "higher:0", "1" },
    { "col:3,1,2;mk:hs:9", "lower:0", "~" },
    { "col:3,1,2;mk:hs:9", "has:1", "true" },
    { "col:3,1,2;mk:hs:9", "ceil:1", "1" },
    { "col:3,1,2;mk:hs:9", "floor:1", "1" },
    { "col:3,1,2;mk:hs:9", "higher:1", "2" },
    { "col:3,1,2;mk:hs:9", "lower:1", "~" },
    { "col:3,1,2;mk:hs:9", "has:2", "true" },
    { "col:3,1,2;mk:hs:9", "ceil:2", "2" },
    { "col:3,1,2;mk:hs:9", "floor:2", "2" },
    { "col:3,1,2;mk:hs:9", "higher:2", "3" },
    { "col:3,1,2;mk:hs:9", "lower:2", "1" },
    { "col:3,1,2;mk:hs:9", "has:3", "true" },
    { "col:3,1,2;mk:hs:9", "ceil:3", "3" },
    { "col:3,1,2;mk:hs:9", "floor:3", "3" },
    { "col:3,1,2;mk:hs:9", "higher:3", "~" },
    { "col:3,1,2;mk:hs:9", "lower:3", "2" },
    { "col:3,1,2;mk:hs:9", "has:5", "false" },
    { "col:3,1,2;mk:hs:9", "ceil:5", "~" },
    { "col:3,1,2;mk:hs:9", "floor:5", "3" },
    { "col:3,1,2;mk:hs:9", "higher:5", "~" },
    { "col:3,1,2;mk:hs:9", "lower:5", "3" },
    { "col:3,1,2;mk:hs:9", "has:9", "false" },
    { "col:3,1,2;mk:hs:9", "ceil:9", "~" },
    { "col:3,1,2;mk:hs:9", "floor:9", "3" },
    { "col:3,1,2;mk:hs:9", "higher:9", "~" },
    { "col:3,1,2;mk:hs:9", "lower:9", "3" },
    { "col:3,1,2;mk:hs:9", "has:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:9", "ceil:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:9", "hasall:1,2", "true" },
    { "col:3,1,2;mk:hs:9", "hasall:9", "false" },
    { "col:3,1,2;mk:hs:9", "vstr", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:9", "vsize", "3" },
    { "col:3,1,2;mk:hs:9", "vempty", "false" },
    { "col:3,1,2;mk:hs:9", "vhash", "6" },
    { "col:3,1,2;mk:hs:9", "vfirst", "1" },
    { "col:3,1,2;mk:hs:9", "vlast", "3" },
    { "col:3,1,2;mk:hs:9", "vitn", "1,2,3" },
    { "col:3,1,2;mk:hs:9", "vith", "3,2,1" },
    { "col:3,1,2;mk:hs:9", "veqself", "true" },
    { "col:3,1,2;mk:hs:9", "vhas:0", "false" },
    { "col:3,1,2;mk:hs:9", "vceil:0", "1" },
    { "col:3,1,2;mk:hs:9", "vfloor:0", "~" },
    { "col:3,1,2;mk:hs:9", "vhigher:0", "1" },
    { "col:3,1,2;mk:hs:9", "vlower:0", "~" },
    { "col:3,1,2;mk:hs:9", "vhas:1", "true" },
    { "col:3,1,2;mk:hs:9", "vceil:1", "1" },
    { "col:3,1,2;mk:hs:9", "vfloor:1", "1" },
    { "col:3,1,2;mk:hs:9", "vhigher:1", "2" },
    { "col:3,1,2;mk:hs:9", "vlower:1", "~" },
    { "col:3,1,2;mk:hs:9", "vhas:2", "true" },
    { "col:3,1,2;mk:hs:9", "vceil:2", "2" },
    { "col:3,1,2;mk:hs:9", "vfloor:2", "2" },
    { "col:3,1,2;mk:hs:9", "vhigher:2", "3" },
    { "col:3,1,2;mk:hs:9", "vlower:2", "1" },
    { "col:3,1,2;mk:hs:9", "vhas:3", "true" },
    { "col:3,1,2;mk:hs:9", "vceil:3", "3" },
    { "col:3,1,2;mk:hs:9", "vfloor:3", "3" },
    { "col:3,1,2;mk:hs:9", "vhigher:3", "~" },
    { "col:3,1,2;mk:hs:9", "vlower:3", "2" },
    { "col:3,1,2;mk:hs:9", "vhas:5", "false" },
    { "col:3,1,2;mk:hs:9", "vceil:5", "~" },
    { "col:3,1,2;mk:hs:9", "vfloor:5", "3" },
    { "col:3,1,2;mk:hs:9", "vhigher:5", "~" },
    { "col:3,1,2;mk:hs:9", "vlower:5", "3" },
    { "col:3,1,2;mk:hs:9", "vhas:9", "false" },
    { "col:3,1,2;mk:hs:9", "vceil:9", "~" },
    { "col:3,1,2;mk:hs:9", "vfloor:9", "3" },
    { "col:3,1,2;mk:hs:9", "vhigher:9", "~" },
    { "col:3,1,2;mk:hs:9", "vlower:9", "3" },
    { "col:3,1,2;mk:hs:9", "vfirst", "1" },
    { "col:3,1,2;mk:hs:9", "vlast", "3" },
    { "col:3,1,2;mk:hs:9", "do:a:9", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hs:9", "do:a:0", "true" },
    { "col:3,1,2;mk:hs:9", "do:a:2", "false" },
    { "col:3,1,2;mk:hs:9", "do:rm:1", "true" },
    { "col:3,1,2;mk:hs:9", "do:cl", "done" },
    { "col:3,1,2;mk:hs:9", "do:pf", "1" },
    { "col:3,1,2;mk:hs:9", "do:pl", "3" },
    { "col:3,1,2;mk:hs:9", "do:aa:2,3", "false" },
    { "col:3,1,2;mk:hs:9", "do:a:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:9", "do:rm:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:0", "str", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:0", "size", "3" },
    { "col:3,1,2;mk:hs:0", "empty", "false" },
    { "col:3,1,2;mk:hs:0", "hash", "6" },
    { "col:3,1,2;mk:hs:0", "first", "1" },
    { "col:3,1,2;mk:hs:0", "last", "3" },
    { "col:3,1,2;mk:hs:0", "ta", "[1, 2, 3]" },
    { "col:3,1,2;mk:hs:0", "itn", "1,2,3" },
    { "col:3,1,2;mk:hs:0", "ith", "3,2,1" },
    { "col:3,1,2;mk:hs:0", "eqself", "true" },
    { "col:3,1,2;mk:hs:0", "has:0", "false" },
    { "col:3,1,2;mk:hs:0", "ceil:0", "1" },
    { "col:3,1,2;mk:hs:0", "floor:0", "~" },
    { "col:3,1,2;mk:hs:0", "higher:0", "1" },
    { "col:3,1,2;mk:hs:0", "lower:0", "~" },
    { "col:3,1,2;mk:hs:0", "has:1", "true" },
    { "col:3,1,2;mk:hs:0", "ceil:1", "1" },
    { "col:3,1,2;mk:hs:0", "floor:1", "1" },
    { "col:3,1,2;mk:hs:0", "higher:1", "2" },
    { "col:3,1,2;mk:hs:0", "lower:1", "~" },
    { "col:3,1,2;mk:hs:0", "has:2", "true" },
    { "col:3,1,2;mk:hs:0", "ceil:2", "2" },
    { "col:3,1,2;mk:hs:0", "floor:2", "2" },
    { "col:3,1,2;mk:hs:0", "higher:2", "3" },
    { "col:3,1,2;mk:hs:0", "lower:2", "1" },
    { "col:3,1,2;mk:hs:0", "has:3", "true" },
    { "col:3,1,2;mk:hs:0", "ceil:3", "3" },
    { "col:3,1,2;mk:hs:0", "floor:3", "3" },
    { "col:3,1,2;mk:hs:0", "higher:3", "~" },
    { "col:3,1,2;mk:hs:0", "lower:3", "2" },
    { "col:3,1,2;mk:hs:0", "has:5", "false" },
    { "col:3,1,2;mk:hs:0", "ceil:5", "~" },
    { "col:3,1,2;mk:hs:0", "floor:5", "3" },
    { "col:3,1,2;mk:hs:0", "higher:5", "~" },
    { "col:3,1,2;mk:hs:0", "lower:5", "3" },
    { "col:3,1,2;mk:hs:0", "has:9", "false" },
    { "col:3,1,2;mk:hs:0", "ceil:9", "~" },
    { "col:3,1,2;mk:hs:0", "floor:9", "3" },
    { "col:3,1,2;mk:hs:0", "higher:9", "~" },
    { "col:3,1,2;mk:hs:0", "lower:9", "3" },
    { "col:3,1,2;mk:hs:0", "has:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:0", "ceil:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:0", "hasall:1,2", "true" },
    { "col:3,1,2;mk:hs:0", "hasall:9", "false" },
    { "col:3,1,2;mk:hs:0", "vstr", "[]" },
    { "col:3,1,2;mk:hs:0", "vsize", "0" },
    { "col:3,1,2;mk:hs:0", "vempty", "true" },
    { "col:3,1,2;mk:hs:0", "vhash", "0" },
    { "col:3,1,2;mk:hs:0", "vfirst", "!NoSuchElementException" },
    { "col:3,1,2;mk:hs:0", "vlast", "!NoSuchElementException" },
    { "col:3,1,2;mk:hs:0", "vitn", "" },
    { "col:3,1,2;mk:hs:0", "vith", "" },
    { "col:3,1,2;mk:hs:0", "veqself", "true" },
    { "col:3,1,2;mk:hs:0", "vhas:0", "false" },
    { "col:3,1,2;mk:hs:0", "vceil:0", "~" },
    { "col:3,1,2;mk:hs:0", "vfloor:0", "~" },
    { "col:3,1,2;mk:hs:0", "vhigher:0", "~" },
    { "col:3,1,2;mk:hs:0", "vlower:0", "~" },
    { "col:3,1,2;mk:hs:0", "vhas:1", "false" },
    { "col:3,1,2;mk:hs:0", "vceil:1", "~" },
    { "col:3,1,2;mk:hs:0", "vfloor:1", "~" },
    { "col:3,1,2;mk:hs:0", "vhigher:1", "~" },
    { "col:3,1,2;mk:hs:0", "vlower:1", "~" },
    { "col:3,1,2;mk:hs:0", "vhas:2", "false" },
    { "col:3,1,2;mk:hs:0", "vceil:2", "~" },
    { "col:3,1,2;mk:hs:0", "vfloor:2", "~" },
    { "col:3,1,2;mk:hs:0", "vhigher:2", "~" },
    { "col:3,1,2;mk:hs:0", "vlower:2", "~" },
    { "col:3,1,2;mk:hs:0", "vhas:3", "false" },
    { "col:3,1,2;mk:hs:0", "vceil:3", "~" },
    { "col:3,1,2;mk:hs:0", "vfloor:3", "~" },
    { "col:3,1,2;mk:hs:0", "vhigher:3", "~" },
    { "col:3,1,2;mk:hs:0", "vlower:3", "~" },
    { "col:3,1,2;mk:hs:0", "vhas:5", "false" },
    { "col:3,1,2;mk:hs:0", "vceil:5", "~" },
    { "col:3,1,2;mk:hs:0", "vfloor:5", "~" },
    { "col:3,1,2;mk:hs:0", "vhigher:5", "~" },
    { "col:3,1,2;mk:hs:0", "vlower:5", "~" },
    { "col:3,1,2;mk:hs:0", "vhas:9", "false" },
    { "col:3,1,2;mk:hs:0", "vceil:9", "~" },
    { "col:3,1,2;mk:hs:0", "vfloor:9", "~" },
    { "col:3,1,2;mk:hs:0", "vhigher:9", "~" },
    { "col:3,1,2;mk:hs:0", "vlower:9", "~" },
    { "col:3,1,2;mk:hs:0", "vfirst", "!NoSuchElementException" },
    { "col:3,1,2;mk:hs:0", "vlast", "!NoSuchElementException" },
    { "col:3,1,2;mk:hs:0", "do:a:9", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hs:0", "do:a:0", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hs:0", "do:a:2", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hs:0", "do:rm:1", "false" },
    { "col:3,1,2;mk:hs:0", "do:cl", "done" },
    { "col:3,1,2;mk:hs:0", "do:pf", "~" },
    { "col:3,1,2;mk:hs:0", "do:pl", "~" },
    { "col:3,1,2;mk:hs:0", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:3,1,2;mk:hs:0", "do:a:~", "!NullPointerException" },
    { "col:3,1,2;mk:hs:0", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:2", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ts:2", "size", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "empty", "false" },
    { "col:1,2,3,4,5;mk:ts:2", "hash", "15" },
    { "col:1,2,3,4,5;mk:ts:2", "first", "1" },
    { "col:1,2,3,4,5;mk:ts:2", "last", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ts:2", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ts:2", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ts:2", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ts:2", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ts:2", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ts:2", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ts:2", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ts:2", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ts:2", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ts:2", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ts:2", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ts:2", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ts:2", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ts:2", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ts:2", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ts:2", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ts:2", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ts:2", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ts:2", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ts:2", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:2", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:2", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ts:2", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ts:2", "vstr", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ts:2", "vsize", "4" },
    { "col:1,2,3,4,5;mk:ts:2", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ts:2", "vhash", "14" },
    { "col:1,2,3,4,5;mk:ts:2", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "vlast", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "vitn", "2,3,4,5" },
    { "col:1,2,3,4,5;mk:ts:2", "vith", "5,4,3,2" },
    { "col:1,2,3,4,5;mk:ts:2", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ts:2", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ts:2", "vceil:0", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "vhigher:0", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ts:2", "vceil:1", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ts:2", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "vhigher:2", "3" },
    { "col:1,2,3,4,5;mk:ts:2", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ts:2", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ts:2", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ts:2", "vhigher:3", "4" },
    { "col:1,2,3,4,5;mk:ts:2", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:ts:2", "vceil:5", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "vfloor:5", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "vlower:5", "4" },
    { "col:1,2,3,4,5;mk:ts:2", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ts:2", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "vfloor:9", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ts:2", "vlower:9", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "vlast", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "do:a:9", "true" },
    { "col:1,2,3,4,5;mk:ts:2", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:2", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ts:2", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ts:2", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ts:2", "do:pf", "2" },
    { "col:1,2,3,4,5;mk:ts:2", "do:pl", "5" },
    { "col:1,2,3,4,5;mk:ts:2", "do:aa:2,3", "false" },
    { "col:1,2,3,4,5;mk:ts:2", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:2", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:2,false", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ts:2,false", "size", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "empty", "false" },
    { "col:1,2,3,4,5;mk:ts:2,false", "hash", "15" },
    { "col:1,2,3,4,5;mk:ts:2,false", "first", "1" },
    { "col:1,2,3,4,5;mk:ts:2,false", "last", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ts:2,false", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ts:2,false", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ts:2,false", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ts:2,false", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ts:2,false", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ts:2,false", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ts:2,false", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ts:2,false", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ts:2,false", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ts:2,false", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ts:2,false", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ts:2,false", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ts:2,false", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ts:2,false", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ts:2,false", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ts:2,false", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ts:2,false", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ts:2,false", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ts:2,false", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ts:2,false", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:2,false", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:2,false", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ts:2,false", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vstr", "[3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vsize", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhash", "12" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vfirst", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vlast", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vitn", "3,4,5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vith", "5,4,3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vceil:0", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhigher:0", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vceil:1", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhigher:1", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vceil:2", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vfloor:2", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhigher:2", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhigher:3", "4" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vlower:3", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vceil:5", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vfloor:5", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vlower:5", "4" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vfloor:9", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vlower:9", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vfirst", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "vlast", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "do:a:9", "true" },
    { "col:1,2,3,4,5;mk:ts:2,false", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:2,false", "do:a:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:2,false", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ts:2,false", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ts:2,false", "do:pf", "3" },
    { "col:1,2,3,4,5;mk:ts:2,false", "do:pl", "5" },
    { "col:1,2,3,4,5;mk:ts:2,false", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:2,false", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:2,false", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:5", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ts:5", "size", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "empty", "false" },
    { "col:1,2,3,4,5;mk:ts:5", "hash", "15" },
    { "col:1,2,3,4,5;mk:ts:5", "first", "1" },
    { "col:1,2,3,4,5;mk:ts:5", "last", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ts:5", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ts:5", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ts:5", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ts:5", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ts:5", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ts:5", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ts:5", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ts:5", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ts:5", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ts:5", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ts:5", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ts:5", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ts:5", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ts:5", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ts:5", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ts:5", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ts:5", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ts:5", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ts:5", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ts:5", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ts:5", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ts:5", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ts:5", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ts:5", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:5", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:5", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ts:5", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ts:5", "vstr", "[5]" },
    { "col:1,2,3,4,5;mk:ts:5", "vsize", "1" },
    { "col:1,2,3,4,5;mk:ts:5", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ts:5", "vhash", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vfirst", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vlast", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vitn", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vith", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ts:5", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ts:5", "vceil:0", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vhigher:0", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ts:5", "vceil:1", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vhigher:1", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:ts:5", "vceil:2", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vfloor:2", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vhigher:2", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:ts:5", "vceil:3", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vfloor:3", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vhigher:3", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vlower:3", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:ts:5", "vceil:5", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vfloor:5", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vlower:5", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ts:5", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vfloor:9", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ts:5", "vlower:9", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vfirst", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "vlast", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "do:a:9", "true" },
    { "col:1,2,3,4,5;mk:ts:5", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:5", "do:a:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:5", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ts:5", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ts:5", "do:pf", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "do:pl", "5" },
    { "col:1,2,3,4,5;mk:ts:5", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:5", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:5", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:0", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ts:0", "size", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "empty", "false" },
    { "col:1,2,3,4,5;mk:ts:0", "hash", "15" },
    { "col:1,2,3,4,5;mk:ts:0", "first", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "last", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ts:0", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ts:0", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ts:0", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ts:0", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ts:0", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ts:0", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ts:0", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ts:0", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ts:0", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ts:0", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ts:0", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ts:0", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ts:0", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ts:0", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:0", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:0", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ts:0", "vstr", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ts:0", "vsize", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ts:0", "vhash", "15" },
    { "col:1,2,3,4,5;mk:ts:0", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "vlast", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "vitn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ts:0", "vith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ts:0", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ts:0", "vceil:0", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "vhigher:0", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "vceil:1", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "vfloor:1", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:ts:0", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ts:0", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ts:0", "vhigher:2", "3" },
    { "col:1,2,3,4,5;mk:ts:0", "vlower:2", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ts:0", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ts:0", "vhigher:3", "4" },
    { "col:1,2,3,4,5;mk:ts:0", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:ts:0", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "vceil:5", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "vfloor:5", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "vlower:5", "4" },
    { "col:1,2,3,4,5;mk:ts:0", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ts:0", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "vfloor:9", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ts:0", "vlower:9", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "vlast", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "do:a:9", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ts:0", "do:rm:1", "true" },
    { "col:1,2,3,4,5;mk:ts:0", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ts:0", "do:pf", "1" },
    { "col:1,2,3,4,5;mk:ts:0", "do:pl", "5" },
    { "col:1,2,3,4,5;mk:ts:0", "do:aa:2,3", "false" },
    { "col:1,2,3,4,5;mk:ts:0", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:0", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,5", "size", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5", "empty", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "hash", "15" },
    { "col:1,2,3,4,5;mk:ss:2,5", "first", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5", "last", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,5", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ss:2,5", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ss:2,5", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vstr", "[2, 3, 4]" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vsize", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhash", "9" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vlast", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vitn", "2,3,4" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vith", "4,3,2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vceil:0", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhigher:0", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vceil:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhigher:2", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhigher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vfloor:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vlower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vfloor:9", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vlower:9", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "vlast", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ss:2,5", "do:pf", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5", "do:pl", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5", "do:aa:2,3", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "size", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "empty", "false" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "hash", "15" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "first", "1" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "last", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vstr", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vsize", "4" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhash", "14" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vlast", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vitn", "2,3,4,5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vith", "5,4,3,2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vceil:0", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhigher:0", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vceil:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhigher:2", "3" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhigher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vceil:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vfloor:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vlower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vfloor:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vlower:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "vlast", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "do:pf", "2" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "do:pl", "5" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "do:aa:2,3", "false" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,true,5,true", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "size", "5" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "empty", "false" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "hash", "15" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "first", "1" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "last", "5" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vstr", "[3, 4]" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vsize", "2" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhash", "7" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vfirst", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vlast", "4" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vitn", "3,4" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vith", "4,3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vceil:0", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhigher:0", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vceil:1", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhigher:1", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vceil:2", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vfloor:2", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhigher:2", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhigher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vlower:3", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vfloor:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vlower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vfloor:9", "4" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vlower:9", "4" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vfirst", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "vlast", "4" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "do:a:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "do:pf", "3" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "do:pl", "4" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,false,5,false", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:3,3", "size", "5" },
    { "col:1,2,3,4,5;mk:ss:3,3", "empty", "false" },
    { "col:1,2,3,4,5;mk:ss:3,3", "hash", "15" },
    { "col:1,2,3,4,5;mk:ss:3,3", "first", "1" },
    { "col:1,2,3,4,5;mk:ss:3,3", "last", "5" },
    { "col:1,2,3,4,5;mk:ss:3,3", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:3,3", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ss:3,3", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ss:3,3", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ss:3,3", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ss:3,3", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ss:3,3", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ss:3,3", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ss:3,3", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ss:3,3", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ss:3,3", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:3,3", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ss:3,3", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:3,3", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:3,3", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ss:3,3", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ss:3,3", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ss:3,3", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ss:3,3", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ss:3,3", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:3,3", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:3,3", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ss:3,3", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ss:3,3", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ss:3,3", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:3,3", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ss:3,3", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ss:3,3", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ss:3,3", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ss:3,3", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vsize", "0" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vempty", "true" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhash", "0" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vlast", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vitn", "" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vith", "" },
    { "col:1,2,3,4,5;mk:ss:3,3", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vceil:0", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhigher:0", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vceil:1", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhigher:1", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vceil:2", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vfloor:2", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhigher:2", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vceil:3", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vfloor:3", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhigher:3", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vlower:3", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vfloor:5", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vlower:5", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vfloor:9", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vlower:9", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "vlast", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "do:a:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ss:3,3", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ss:3,3", "do:pf", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "do:pl", "~" },
    { "col:1,2,3,4,5;mk:ss:3,3", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:3,3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "str", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "size", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "empty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "hash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "first", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "last", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "ta", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "itn", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "ith", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "eqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "has:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "ceil:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "floor:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "higher:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "lower:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "has:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "ceil:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "floor:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "higher:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "lower:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "has:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "ceil:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "floor:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "higher:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "lower:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "has:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "ceil:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "floor:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "higher:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "lower:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "has:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "ceil:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "floor:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "higher:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "lower:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "has:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "ceil:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "floor:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "higher:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "lower:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "has:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "ceil:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "hasall:1,2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:5,2", "hasall:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:1,5", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:1,5", "size", "5" },
    { "col:1,2,3,4,5;mk:ss:1,5", "empty", "false" },
    { "col:1,2,3,4,5;mk:ss:1,5", "hash", "15" },
    { "col:1,2,3,4,5;mk:ss:1,5", "first", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "last", "5" },
    { "col:1,2,3,4,5;mk:ss:1,5", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:1,5", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ss:1,5", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ss:1,5", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ss:1,5", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ss:1,5", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:1,5", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ss:1,5", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:1,5", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:1,5", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ss:1,5", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ss:1,5", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ss:1,5", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ss:1,5", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:1,5", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ss:1,5", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ss:1,5", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ss:1,5", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ss:1,5", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ss:1,5", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ss:1,5", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:1,5", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:1,5", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ss:1,5", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vstr", "[1, 2, 3, 4]" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vsize", "4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhash", "10" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vlast", "4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vitn", "1,2,3,4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vith", "4,3,2,1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vceil:0", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhigher:0", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vceil:1", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vfloor:1", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhigher:2", "3" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vlower:2", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhigher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vfloor:5", "4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vlower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vfloor:9", "4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vlower:9", "4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "vlast", "4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:1,5", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:1,5", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ss:1,5", "do:rm:1", "true" },
    { "col:1,2,3,4,5;mk:ss:1,5", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ss:1,5", "do:pf", "1" },
    { "col:1,2,3,4,5;mk:ss:1,5", "do:pl", "4" },
    { "col:1,2,3,4,5;mk:ss:1,5", "do:aa:2,3", "false" },
    { "col:1,2,3,4,5;mk:ss:1,5", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:1,5", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ds", "size", "5" },
    { "col:1,2,3,4,5;mk:ds", "empty", "false" },
    { "col:1,2,3,4,5;mk:ds", "hash", "15" },
    { "col:1,2,3,4,5;mk:ds", "first", "1" },
    { "col:1,2,3,4,5;mk:ds", "last", "5" },
    { "col:1,2,3,4,5;mk:ds", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ds", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ds", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ds", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ds", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ds", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ds", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ds", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ds", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ds", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ds", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ds", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ds", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ds", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ds", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ds", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ds", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ds", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ds", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ds", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ds", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ds", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ds", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ds", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ds", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ds", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ds", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ds", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ds", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ds", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ds", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ds", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ds", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ds", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ds", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ds", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ds", "vstr", "[5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:ds", "vsize", "5" },
    { "col:1,2,3,4,5;mk:ds", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ds", "vhash", "15" },
    { "col:1,2,3,4,5;mk:ds", "vfirst", "5" },
    { "col:1,2,3,4,5;mk:ds", "vlast", "1" },
    { "col:1,2,3,4,5;mk:ds", "vitn", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ds", "vith", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ds", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ds", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ds", "vceil:0", "~" },
    { "col:1,2,3,4,5;mk:ds", "vfloor:0", "1" },
    { "col:1,2,3,4,5;mk:ds", "vhigher:0", "~" },
    { "col:1,2,3,4,5;mk:ds", "vlower:0", "1" },
    { "col:1,2,3,4,5;mk:ds", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:ds", "vceil:1", "1" },
    { "col:1,2,3,4,5;mk:ds", "vfloor:1", "1" },
    { "col:1,2,3,4,5;mk:ds", "vhigher:1", "~" },
    { "col:1,2,3,4,5;mk:ds", "vlower:1", "2" },
    { "col:1,2,3,4,5;mk:ds", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ds", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ds", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ds", "vhigher:2", "1" },
    { "col:1,2,3,4,5;mk:ds", "vlower:2", "3" },
    { "col:1,2,3,4,5;mk:ds", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ds", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ds", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ds", "vhigher:3", "2" },
    { "col:1,2,3,4,5;mk:ds", "vlower:3", "4" },
    { "col:1,2,3,4,5;mk:ds", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:ds", "vceil:5", "5" },
    { "col:1,2,3,4,5;mk:ds", "vfloor:5", "5" },
    { "col:1,2,3,4,5;mk:ds", "vhigher:5", "4" },
    { "col:1,2,3,4,5;mk:ds", "vlower:5", "~" },
    { "col:1,2,3,4,5;mk:ds", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ds", "vceil:9", "5" },
    { "col:1,2,3,4,5;mk:ds", "vfloor:9", "~" },
    { "col:1,2,3,4,5;mk:ds", "vhigher:9", "5" },
    { "col:1,2,3,4,5;mk:ds", "vlower:9", "~" },
    { "col:1,2,3,4,5;mk:ds", "vfirst", "5" },
    { "col:1,2,3,4,5;mk:ds", "vlast", "1" },
    { "col:1,2,3,4,5;mk:ds", "do:a:9", "true" },
    { "col:1,2,3,4,5;mk:ds", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:ds", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ds", "do:rm:1", "true" },
    { "col:1,2,3,4,5;mk:ds", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ds", "do:pf", "5" },
    { "col:1,2,3,4,5;mk:ds", "do:pl", "1" },
    { "col:1,2,3,4,5;mk:ds", "do:aa:2,3", "false" },
    { "col:1,2,3,4,5;mk:ds", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;mk:ds", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:ds;mk:ds", "size", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "empty", "false" },
    { "col:1,2,3;mk:ds;mk:ds", "hash", "6" },
    { "col:1,2,3;mk:ds;mk:ds", "first", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "last", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "ta", "[1, 2, 3]" },
    { "col:1,2,3;mk:ds;mk:ds", "itn", "1,2,3" },
    { "col:1,2,3;mk:ds;mk:ds", "ith", "3,2,1" },
    { "col:1,2,3;mk:ds;mk:ds", "eqself", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "has:0", "false" },
    { "col:1,2,3;mk:ds;mk:ds", "ceil:0", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "floor:0", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "higher:0", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "lower:0", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "has:1", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "ceil:1", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "floor:1", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "higher:1", "2" },
    { "col:1,2,3;mk:ds;mk:ds", "lower:1", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "has:2", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "ceil:2", "2" },
    { "col:1,2,3;mk:ds;mk:ds", "floor:2", "2" },
    { "col:1,2,3;mk:ds;mk:ds", "higher:2", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "lower:2", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "has:3", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "ceil:3", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "floor:3", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "higher:3", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "lower:3", "2" },
    { "col:1,2,3;mk:ds;mk:ds", "has:5", "false" },
    { "col:1,2,3;mk:ds;mk:ds", "ceil:5", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "floor:5", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "higher:5", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "lower:5", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "has:9", "false" },
    { "col:1,2,3;mk:ds;mk:ds", "ceil:9", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "floor:9", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "higher:9", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "lower:9", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;mk:ds", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;mk:ds", "hasall:1,2", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "hasall:9", "false" },
    { "col:1,2,3;mk:ds;mk:ds", "vstr", "[3, 2, 1]" },
    { "col:1,2,3;mk:ds;mk:ds", "vsize", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "vempty", "false" },
    { "col:1,2,3;mk:ds;mk:ds", "vhash", "6" },
    { "col:1,2,3;mk:ds;mk:ds", "vfirst", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "vlast", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "vitn", "3,2,1" },
    { "col:1,2,3;mk:ds;mk:ds", "vith", "1,2,3" },
    { "col:1,2,3;mk:ds;mk:ds", "veqself", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "vhas:0", "false" },
    { "col:1,2,3;mk:ds;mk:ds", "vceil:0", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "vfloor:0", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "vhigher:0", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "vlower:0", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "vhas:1", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "vceil:1", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "vfloor:1", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "vhigher:1", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "vlower:1", "2" },
    { "col:1,2,3;mk:ds;mk:ds", "vhas:2", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "vceil:2", "2" },
    { "col:1,2,3;mk:ds;mk:ds", "vfloor:2", "2" },
    { "col:1,2,3;mk:ds;mk:ds", "vhigher:2", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "vlower:2", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "vhas:3", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "vceil:3", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "vfloor:3", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "vhigher:3", "2" },
    { "col:1,2,3;mk:ds;mk:ds", "vlower:3", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "vhas:5", "false" },
    { "col:1,2,3;mk:ds;mk:ds", "vceil:5", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "vfloor:5", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "vhigher:5", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "vlower:5", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "vhas:9", "false" },
    { "col:1,2,3;mk:ds;mk:ds", "vceil:9", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "vfloor:9", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "vhigher:9", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "vlower:9", "~" },
    { "col:1,2,3;mk:ds;mk:ds", "vfirst", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "vlast", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "do:a:9", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "do:a:0", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "do:a:2", "false" },
    { "col:1,2,3;mk:ds;mk:ds", "do:rm:1", "true" },
    { "col:1,2,3;mk:ds;mk:ds", "do:cl", "done" },
    { "col:1,2,3;mk:ds;mk:ds", "do:pf", "3" },
    { "col:1,2,3;mk:ds;mk:ds", "do:pl", "1" },
    { "col:1,2,3;mk:ds;mk:ds", "do:aa:2,3", "false" },
    { "col:1,2,3;mk:ds;mk:ds", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;mk:ds", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "size", "5" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "empty", "false" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "hash", "15" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "first", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "last", "5" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vstr", "[1, 2]" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vsize", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhash", "3" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vlast", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vitn", "1,2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vith", "2,1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vceil:0", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhigher:0", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vceil:1", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vfloor:1", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhigher:2", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vlower:2", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vceil:3", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vfloor:3", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhigher:3", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vfloor:5", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vlower:5", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vfloor:9", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vlower:9", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "vlast", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "do:rm:1", "true" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "do:pf", "1" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "do:pl", "2" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;mk:hs:3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "str", "[0, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "size", "6" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "empty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "hash", "15" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "first", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "last", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "ta", "[0, 1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "itn", "0,1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "ith", "5,4,3,2,1,0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "has:0", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "ceil:0", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "floor:0", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "has:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "lower:1", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "has:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vstr", "[0, 1, 2]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vsize", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhash", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vfirst", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vlast", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vitn", "0,1,2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vith", "2,1,0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhas:0", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vceil:0", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vfloor:0", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhigher:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vceil:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vfloor:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vlower:1", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhigher:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vlower:2", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vceil:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vfloor:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhigher:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vfloor:5", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vlower:5", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vfloor:9", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vlower:9", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vfirst", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "vlast", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "do:a:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "do:rm:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "do:pf", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "do:pl", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:0", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "size", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "empty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "hash", "15" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "first", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "last", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "has:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "has:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vstr", "[1, 2]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vsize", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhash", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vlast", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vitn", "1,2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vith", "2,1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vceil:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhigher:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vceil:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vfloor:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhigher:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vlower:2", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vceil:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vfloor:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhigher:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vfloor:5", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vlower:5", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vfloor:9", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vlower:9", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "vlast", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "do:rm:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "do:pf", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "do:pl", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:a:2", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "size", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "empty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "hash", "14" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "first", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "last", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "ta", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "itn", "2,3,4,5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "ith", "5,4,3,2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "ceil:0", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "higher:0", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "has:1", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "ceil:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "floor:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "has:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "lower:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "hasall:1,2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vstr", "[2]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vsize", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhash", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vlast", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vitn", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vith", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vceil:0", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhigher:0", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vceil:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhigher:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vceil:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vfloor:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhigher:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vfloor:5", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vlower:5", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vfloor:9", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vlower:9", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "vlast", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "do:pf", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "do:pl", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:rm:1", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "str", "[3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "size", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "empty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "hash", "12" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "first", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "last", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "ta", "[3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "itn", "3,4,5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "ith", "5,4,3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "ceil:0", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "higher:0", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "has:1", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "ceil:1", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "floor:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "higher:1", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "has:2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "ceil:2", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "floor:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "lower:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "lower:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "hasall:1,2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vsize", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vempty", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhash", "0" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vlast", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vitn", "" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vith", "" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vceil:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhigher:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vceil:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhigher:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vceil:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vfloor:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhigher:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vceil:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vfloor:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhigher:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vlower:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vfloor:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vlower:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vfloor:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vlower:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "vlast", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "do:a:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "do:pf", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "do:pl", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:cl", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "size", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "empty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "hash", "14" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "first", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "last", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "ta", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "itn", "2,3,4,5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "ith", "5,4,3,2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "ceil:0", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "higher:0", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "has:1", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "ceil:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "floor:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "has:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "lower:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "hasall:1,2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vstr", "[2]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vsize", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhash", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vlast", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vitn", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vith", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vceil:0", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhigher:0", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vceil:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhigher:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vceil:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vfloor:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhigher:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vfloor:5", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vlower:5", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vfloor:9", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vlower:9", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "vlast", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "do:pf", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "do:pl", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pf", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "str", "[1, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "size", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "empty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "hash", "13" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "first", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "last", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "ta", "[1, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "itn", "1,3,4,5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "ith", "5,4,3,1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "has:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "higher:1", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "has:2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "ceil:2", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "floor:2", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "lower:3", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "hasall:1,2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vstr", "[1]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vsize", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhash", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vlast", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vitn", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vith", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vceil:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhigher:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vceil:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vfloor:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhigher:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vceil:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vfloor:2", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhigher:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vlower:2", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vceil:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vfloor:3", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhigher:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vlower:3", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vfloor:5", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vlower:5", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vfloor:9", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vlower:9", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "vlast", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "do:a:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "do:rm:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "do:pf", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "do:pl", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:pl", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "str", "[1, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "size", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "empty", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "hash", "6" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "first", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "last", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "ta", "[1, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "itn", "1,5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "ith", "5,1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "higher:1", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "has:2", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "ceil:2", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "floor:2", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "higher:2", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "has:3", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "ceil:3", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "floor:3", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "higher:3", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "lower:3", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "lower:5", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "hasall:1,2", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vstr", "[]" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vsize", "0" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vempty", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhash", "0" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vlast", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vitn", "" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vith", "" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vceil:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhigher:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vceil:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhigher:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vceil:2", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vfloor:2", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhigher:2", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vceil:3", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vfloor:3", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhigher:3", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vlower:3", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vfloor:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vlower:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vfloor:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vlower:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "vlast", "!NoSuchElementException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "do:a:2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "do:pf", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "do:pl", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "do:aa:2,3", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:cl", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "str", "[1, 2, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "size", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "empty", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "hash", "12" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "first", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "last", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "ta", "[1, 2, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "itn", "1,2,4,5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "ith", "5,4,2,1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "higher:2", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "has:3", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "ceil:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "floor:3", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vstr", "[2, 4]" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vsize", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhash", "6" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vlast", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vitn", "2,4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vith", "4,2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vceil:0", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhigher:0", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vceil:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhigher:2", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vceil:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vfloor:3", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhigher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vfloor:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vlower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vfloor:9", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vlower:9", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "vlast", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "do:pf", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "do:pl", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "do:aa:2,3", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:rm:3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "str", "[1, 2, 3, 4, 5, 6]" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "size", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "empty", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "hash", "21" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "first", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "last", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "ta", "[1, 2, 3, 4, 5, 6]" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "itn", "1,2,3,4,5,6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "ith", "6,5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "higher:5", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "floor:9", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "lower:9", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vstr", "[6, 5, 4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vsize", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhash", "21" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vfirst", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vlast", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vitn", "6,5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vith", "1,2,3,4,5,6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vceil:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vfloor:0", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhigher:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vlower:0", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vceil:1", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vfloor:1", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhigher:1", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vlower:1", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhigher:2", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vlower:2", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhigher:3", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vlower:3", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vceil:5", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vfloor:5", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhigher:5", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vlower:5", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vceil:9", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vfloor:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vhigher:9", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vlower:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vfirst", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "vlast", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "do:a:9", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "do:rm:1", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "do:pf", "6" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "do:pl", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "do:aa:2,3", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:a:6", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "str", "[1, 2, 3, 4]" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "size", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "empty", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "hash", "10" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "first", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "last", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "ta", "[1, 2, 3, 4]" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "itn", "1,2,3,4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "ith", "4,3,2,1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "has:5", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "ceil:5", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "floor:5", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "floor:9", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "lower:9", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vstr", "[4, 3, 2, 1]" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vsize", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhash", "10" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vfirst", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vlast", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vitn", "4,3,2,1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vith", "1,2,3,4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vceil:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vfloor:0", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhigher:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vlower:0", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vceil:1", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vfloor:1", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhigher:1", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vlower:1", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhigher:2", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vlower:2", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhigher:3", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vlower:3", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vceil:5", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vfloor:5", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhigher:5", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vlower:5", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vceil:9", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vfloor:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vhigher:9", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vlower:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vfirst", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "vlast", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "do:a:9", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "do:rm:1", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "do:pf", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "do:pl", "1" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "do:aa:2,3", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:pf", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "str", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "size", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "empty", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "hash", "14" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "first", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "last", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "ta", "[2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "itn", "2,3,4,5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "ith", "5,4,3,2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "ceil:0", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "higher:0", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "has:1", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "ceil:1", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "floor:1", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "lower:2", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "hasall:1,2", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vstr", "[5, 4, 3, 2]" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vsize", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhash", "14" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vfirst", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vlast", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vitn", "5,4,3,2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vith", "2,3,4,5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vceil:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vfloor:0", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhigher:0", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vlower:0", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vceil:1", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vfloor:1", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhigher:1", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vlower:1", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhigher:2", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vlower:2", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhigher:3", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vlower:3", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vceil:5", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vfloor:5", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhigher:5", "4" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vlower:5", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vceil:9", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vfloor:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vhigher:9", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vlower:9", "~" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vfirst", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "vlast", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "do:a:9", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "do:pf", "5" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "do:pl", "2" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "do:aa:2,3", "false" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ds;vo:pl", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "str", "[1, 2, 3, 4, 5, 9]" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "size", "6" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "empty", "false" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "hash", "24" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "first", "1" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "last", "9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "ta", "[1, 2, 3, 4, 5, 9]" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "itn", "1,2,3,4,5,9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "ith", "9,5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "higher:5", "9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "has:9", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "ceil:9", "9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "floor:9", "9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "hasall:9", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vstr", "[3, 4, 5, 9]" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vsize", "4" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhash", "21" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vfirst", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vlast", "9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vitn", "3,4,5,9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vith", "9,5,4,3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vceil:0", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhigher:0", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vceil:1", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhigher:1", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhas:2", "false" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vceil:2", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vfloor:2", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhigher:2", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhigher:3", "4" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vlower:3", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhas:5", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vceil:5", "5" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vfloor:5", "5" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhigher:5", "9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vlower:5", "4" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhas:9", "true" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vceil:9", "9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vfloor:9", "9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vlower:9", "5" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vfirst", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "vlast", "9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "do:a:9", "false" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "do:a:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "do:pf", "3" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "do:pl", "9" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:9", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "str", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "size", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "empty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "hash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "first", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "last", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "ta", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "itn", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "ith", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "eqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "has:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "ceil:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "floor:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "higher:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "lower:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "has:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "ceil:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "floor:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "higher:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "lower:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "has:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "ceil:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "floor:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "higher:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "lower:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "has:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "ceil:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "floor:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "higher:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "lower:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "has:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "ceil:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "floor:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "higher:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "lower:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "has:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "ceil:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "floor:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "higher:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "lower:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "has:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "ceil:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "hasall:1,2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ts:3;vo:a:0", "hasall:9", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:2,2", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:ss:2,2", "size", "3" },
    { "col:1,2,3;mk:ss:2,2", "empty", "false" },
    { "col:1,2,3;mk:ss:2,2", "hash", "6" },
    { "col:1,2,3;mk:ss:2,2", "first", "1" },
    { "col:1,2,3;mk:ss:2,2", "last", "3" },
    { "col:1,2,3;mk:ss:2,2", "ta", "[1, 2, 3]" },
    { "col:1,2,3;mk:ss:2,2", "itn", "1,2,3" },
    { "col:1,2,3;mk:ss:2,2", "ith", "3,2,1" },
    { "col:1,2,3;mk:ss:2,2", "eqself", "true" },
    { "col:1,2,3;mk:ss:2,2", "has:0", "false" },
    { "col:1,2,3;mk:ss:2,2", "ceil:0", "1" },
    { "col:1,2,3;mk:ss:2,2", "floor:0", "~" },
    { "col:1,2,3;mk:ss:2,2", "higher:0", "1" },
    { "col:1,2,3;mk:ss:2,2", "lower:0", "~" },
    { "col:1,2,3;mk:ss:2,2", "has:1", "true" },
    { "col:1,2,3;mk:ss:2,2", "ceil:1", "1" },
    { "col:1,2,3;mk:ss:2,2", "floor:1", "1" },
    { "col:1,2,3;mk:ss:2,2", "higher:1", "2" },
    { "col:1,2,3;mk:ss:2,2", "lower:1", "~" },
    { "col:1,2,3;mk:ss:2,2", "has:2", "true" },
    { "col:1,2,3;mk:ss:2,2", "ceil:2", "2" },
    { "col:1,2,3;mk:ss:2,2", "floor:2", "2" },
    { "col:1,2,3;mk:ss:2,2", "higher:2", "3" },
    { "col:1,2,3;mk:ss:2,2", "lower:2", "1" },
    { "col:1,2,3;mk:ss:2,2", "has:3", "true" },
    { "col:1,2,3;mk:ss:2,2", "ceil:3", "3" },
    { "col:1,2,3;mk:ss:2,2", "floor:3", "3" },
    { "col:1,2,3;mk:ss:2,2", "higher:3", "~" },
    { "col:1,2,3;mk:ss:2,2", "lower:3", "2" },
    { "col:1,2,3;mk:ss:2,2", "has:5", "false" },
    { "col:1,2,3;mk:ss:2,2", "ceil:5", "~" },
    { "col:1,2,3;mk:ss:2,2", "floor:5", "3" },
    { "col:1,2,3;mk:ss:2,2", "higher:5", "~" },
    { "col:1,2,3;mk:ss:2,2", "lower:5", "3" },
    { "col:1,2,3;mk:ss:2,2", "has:9", "false" },
    { "col:1,2,3;mk:ss:2,2", "ceil:9", "~" },
    { "col:1,2,3;mk:ss:2,2", "floor:9", "3" },
    { "col:1,2,3;mk:ss:2,2", "higher:9", "~" },
    { "col:1,2,3;mk:ss:2,2", "lower:9", "3" },
    { "col:1,2,3;mk:ss:2,2", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:2,2", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:2,2", "hasall:1,2", "true" },
    { "col:1,2,3;mk:ss:2,2", "hasall:9", "false" },
    { "col:1,2,3;mk:ss:2,2", "vstr", "[]" },
    { "col:1,2,3;mk:ss:2,2", "vsize", "0" },
    { "col:1,2,3;mk:ss:2,2", "vempty", "true" },
    { "col:1,2,3;mk:ss:2,2", "vhash", "0" },
    { "col:1,2,3;mk:ss:2,2", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3;mk:ss:2,2", "vlast", "!NoSuchElementException" },
    { "col:1,2,3;mk:ss:2,2", "vitn", "" },
    { "col:1,2,3;mk:ss:2,2", "vith", "" },
    { "col:1,2,3;mk:ss:2,2", "veqself", "true" },
    { "col:1,2,3;mk:ss:2,2", "vhas:0", "false" },
    { "col:1,2,3;mk:ss:2,2", "vceil:0", "~" },
    { "col:1,2,3;mk:ss:2,2", "vfloor:0", "~" },
    { "col:1,2,3;mk:ss:2,2", "vhigher:0", "~" },
    { "col:1,2,3;mk:ss:2,2", "vlower:0", "~" },
    { "col:1,2,3;mk:ss:2,2", "vhas:1", "false" },
    { "col:1,2,3;mk:ss:2,2", "vceil:1", "~" },
    { "col:1,2,3;mk:ss:2,2", "vfloor:1", "~" },
    { "col:1,2,3;mk:ss:2,2", "vhigher:1", "~" },
    { "col:1,2,3;mk:ss:2,2", "vlower:1", "~" },
    { "col:1,2,3;mk:ss:2,2", "vhas:2", "false" },
    { "col:1,2,3;mk:ss:2,2", "vceil:2", "~" },
    { "col:1,2,3;mk:ss:2,2", "vfloor:2", "~" },
    { "col:1,2,3;mk:ss:2,2", "vhigher:2", "~" },
    { "col:1,2,3;mk:ss:2,2", "vlower:2", "~" },
    { "col:1,2,3;mk:ss:2,2", "vhas:3", "false" },
    { "col:1,2,3;mk:ss:2,2", "vceil:3", "~" },
    { "col:1,2,3;mk:ss:2,2", "vfloor:3", "~" },
    { "col:1,2,3;mk:ss:2,2", "vhigher:3", "~" },
    { "col:1,2,3;mk:ss:2,2", "vlower:3", "~" },
    { "col:1,2,3;mk:ss:2,2", "vhas:5", "false" },
    { "col:1,2,3;mk:ss:2,2", "vceil:5", "~" },
    { "col:1,2,3;mk:ss:2,2", "vfloor:5", "~" },
    { "col:1,2,3;mk:ss:2,2", "vhigher:5", "~" },
    { "col:1,2,3;mk:ss:2,2", "vlower:5", "~" },
    { "col:1,2,3;mk:ss:2,2", "vhas:9", "false" },
    { "col:1,2,3;mk:ss:2,2", "vceil:9", "~" },
    { "col:1,2,3;mk:ss:2,2", "vfloor:9", "~" },
    { "col:1,2,3;mk:ss:2,2", "vhigher:9", "~" },
    { "col:1,2,3;mk:ss:2,2", "vlower:9", "~" },
    { "col:1,2,3;mk:ss:2,2", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3;mk:ss:2,2", "vlast", "!NoSuchElementException" },
    { "col:1,2,3;mk:ss:2,2", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:2,2", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:2,2", "do:a:2", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:2,2", "do:rm:1", "false" },
    { "col:1,2,3;mk:ss:2,2", "do:cl", "done" },
    { "col:1,2,3;mk:ss:2,2", "do:pf", "~" },
    { "col:1,2,3;mk:ss:2,2", "do:pl", "~" },
    { "col:1,2,3;mk:ss:2,2", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:2,2", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:2,2", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,true,1,true", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:ss:1,true,1,true", "size", "3" },
    { "col:1,2,3;mk:ss:1,true,1,true", "empty", "false" },
    { "col:1,2,3;mk:ss:1,true,1,true", "hash", "6" },
    { "col:1,2,3;mk:ss:1,true,1,true", "first", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "last", "3" },
    { "col:1,2,3;mk:ss:1,true,1,true", "ta", "[1, 2, 3]" },
    { "col:1,2,3;mk:ss:1,true,1,true", "itn", "1,2,3" },
    { "col:1,2,3;mk:ss:1,true,1,true", "ith", "3,2,1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "eqself", "true" },
    { "col:1,2,3;mk:ss:1,true,1,true", "has:0", "false" },
    { "col:1,2,3;mk:ss:1,true,1,true", "ceil:0", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "floor:0", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "higher:0", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "lower:0", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "has:1", "true" },
    { "col:1,2,3;mk:ss:1,true,1,true", "ceil:1", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "floor:1", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "higher:1", "2" },
    { "col:1,2,3;mk:ss:1,true,1,true", "lower:1", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "has:2", "true" },
    { "col:1,2,3;mk:ss:1,true,1,true", "ceil:2", "2" },
    { "col:1,2,3;mk:ss:1,true,1,true", "floor:2", "2" },
    { "col:1,2,3;mk:ss:1,true,1,true", "higher:2", "3" },
    { "col:1,2,3;mk:ss:1,true,1,true", "lower:2", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "has:3", "true" },
    { "col:1,2,3;mk:ss:1,true,1,true", "ceil:3", "3" },
    { "col:1,2,3;mk:ss:1,true,1,true", "floor:3", "3" },
    { "col:1,2,3;mk:ss:1,true,1,true", "higher:3", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "lower:3", "2" },
    { "col:1,2,3;mk:ss:1,true,1,true", "has:5", "false" },
    { "col:1,2,3;mk:ss:1,true,1,true", "ceil:5", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "floor:5", "3" },
    { "col:1,2,3;mk:ss:1,true,1,true", "higher:5", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "lower:5", "3" },
    { "col:1,2,3;mk:ss:1,true,1,true", "has:9", "false" },
    { "col:1,2,3;mk:ss:1,true,1,true", "ceil:9", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "floor:9", "3" },
    { "col:1,2,3;mk:ss:1,true,1,true", "higher:9", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "lower:9", "3" },
    { "col:1,2,3;mk:ss:1,true,1,true", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,true,1,true", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,true,1,true", "hasall:1,2", "true" },
    { "col:1,2,3;mk:ss:1,true,1,true", "hasall:9", "false" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vstr", "[1]" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vsize", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vempty", "false" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhash", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vfirst", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vlast", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vitn", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vith", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "veqself", "true" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhas:0", "false" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vceil:0", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vfloor:0", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhigher:0", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vlower:0", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhas:1", "true" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vceil:1", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vfloor:1", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhigher:1", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vlower:1", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhas:2", "false" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vceil:2", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vfloor:2", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhigher:2", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vlower:2", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhas:3", "false" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vceil:3", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vfloor:3", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhigher:3", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vlower:3", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhas:5", "false" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vceil:5", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vfloor:5", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhigher:5", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vlower:5", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhas:9", "false" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vceil:9", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vfloor:9", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vhigher:9", "~" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vlower:9", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vfirst", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "vlast", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:1,true,1,true", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:1,true,1,true", "do:a:2", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:1,true,1,true", "do:rm:1", "true" },
    { "col:1,2,3;mk:ss:1,true,1,true", "do:cl", "done" },
    { "col:1,2,3;mk:ss:1,true,1,true", "do:pf", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "do:pl", "1" },
    { "col:1,2,3;mk:ss:1,true,1,true", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:1,true,1,true", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,true,1,true", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:ss:1,true,1,false", "size", "3" },
    { "col:1,2,3;mk:ss:1,true,1,false", "empty", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "hash", "6" },
    { "col:1,2,3;mk:ss:1,true,1,false", "first", "1" },
    { "col:1,2,3;mk:ss:1,true,1,false", "last", "3" },
    { "col:1,2,3;mk:ss:1,true,1,false", "ta", "[1, 2, 3]" },
    { "col:1,2,3;mk:ss:1,true,1,false", "itn", "1,2,3" },
    { "col:1,2,3;mk:ss:1,true,1,false", "ith", "3,2,1" },
    { "col:1,2,3;mk:ss:1,true,1,false", "eqself", "true" },
    { "col:1,2,3;mk:ss:1,true,1,false", "has:0", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "ceil:0", "1" },
    { "col:1,2,3;mk:ss:1,true,1,false", "floor:0", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "higher:0", "1" },
    { "col:1,2,3;mk:ss:1,true,1,false", "lower:0", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "has:1", "true" },
    { "col:1,2,3;mk:ss:1,true,1,false", "ceil:1", "1" },
    { "col:1,2,3;mk:ss:1,true,1,false", "floor:1", "1" },
    { "col:1,2,3;mk:ss:1,true,1,false", "higher:1", "2" },
    { "col:1,2,3;mk:ss:1,true,1,false", "lower:1", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "has:2", "true" },
    { "col:1,2,3;mk:ss:1,true,1,false", "ceil:2", "2" },
    { "col:1,2,3;mk:ss:1,true,1,false", "floor:2", "2" },
    { "col:1,2,3;mk:ss:1,true,1,false", "higher:2", "3" },
    { "col:1,2,3;mk:ss:1,true,1,false", "lower:2", "1" },
    { "col:1,2,3;mk:ss:1,true,1,false", "has:3", "true" },
    { "col:1,2,3;mk:ss:1,true,1,false", "ceil:3", "3" },
    { "col:1,2,3;mk:ss:1,true,1,false", "floor:3", "3" },
    { "col:1,2,3;mk:ss:1,true,1,false", "higher:3", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "lower:3", "2" },
    { "col:1,2,3;mk:ss:1,true,1,false", "has:5", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "ceil:5", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "floor:5", "3" },
    { "col:1,2,3;mk:ss:1,true,1,false", "higher:5", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "lower:5", "3" },
    { "col:1,2,3;mk:ss:1,true,1,false", "has:9", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "ceil:9", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "floor:9", "3" },
    { "col:1,2,3;mk:ss:1,true,1,false", "higher:9", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "lower:9", "3" },
    { "col:1,2,3;mk:ss:1,true,1,false", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "hasall:1,2", "true" },
    { "col:1,2,3;mk:ss:1,true,1,false", "hasall:9", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vstr", "[]" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vsize", "0" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vempty", "true" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhash", "0" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vlast", "!NoSuchElementException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vitn", "" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vith", "" },
    { "col:1,2,3;mk:ss:1,true,1,false", "veqself", "true" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhas:0", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vceil:0", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vfloor:0", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhigher:0", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vlower:0", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhas:1", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vceil:1", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vfloor:1", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhigher:1", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vlower:1", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhas:2", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vceil:2", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vfloor:2", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhigher:2", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vlower:2", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhas:3", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vceil:3", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vfloor:3", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhigher:3", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vlower:3", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhas:5", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vceil:5", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vfloor:5", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhigher:5", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vlower:5", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhas:9", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vceil:9", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vfloor:9", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vhigher:9", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vlower:9", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "vlast", "!NoSuchElementException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "do:a:2", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "do:rm:1", "false" },
    { "col:1,2,3;mk:ss:1,true,1,false", "do:cl", "done" },
    { "col:1,2,3;mk:ss:1,true,1,false", "do:pf", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "do:pl", "~" },
    { "col:1,2,3;mk:ss:1,true,1,false", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,true,1,false", "do:rm:~", "!NullPointerException" },
    { "col:2;mk:hs:2", "str", "[2]" },
    { "col:2;mk:hs:2", "size", "1" },
    { "col:2;mk:hs:2", "empty", "false" },
    { "col:2;mk:hs:2", "hash", "2" },
    { "col:2;mk:hs:2", "first", "2" },
    { "col:2;mk:hs:2", "last", "2" },
    { "col:2;mk:hs:2", "ta", "[2]" },
    { "col:2;mk:hs:2", "itn", "2" },
    { "col:2;mk:hs:2", "ith", "2" },
    { "col:2;mk:hs:2", "eqself", "true" },
    { "col:2;mk:hs:2", "has:0", "false" },
    { "col:2;mk:hs:2", "ceil:0", "2" },
    { "col:2;mk:hs:2", "floor:0", "~" },
    { "col:2;mk:hs:2", "higher:0", "2" },
    { "col:2;mk:hs:2", "lower:0", "~" },
    { "col:2;mk:hs:2", "has:1", "false" },
    { "col:2;mk:hs:2", "ceil:1", "2" },
    { "col:2;mk:hs:2", "floor:1", "~" },
    { "col:2;mk:hs:2", "higher:1", "2" },
    { "col:2;mk:hs:2", "lower:1", "~" },
    { "col:2;mk:hs:2", "has:2", "true" },
    { "col:2;mk:hs:2", "ceil:2", "2" },
    { "col:2;mk:hs:2", "floor:2", "2" },
    { "col:2;mk:hs:2", "higher:2", "~" },
    { "col:2;mk:hs:2", "lower:2", "~" },
    { "col:2;mk:hs:2", "has:3", "false" },
    { "col:2;mk:hs:2", "ceil:3", "~" },
    { "col:2;mk:hs:2", "floor:3", "2" },
    { "col:2;mk:hs:2", "higher:3", "~" },
    { "col:2;mk:hs:2", "lower:3", "2" },
    { "col:2;mk:hs:2", "has:5", "false" },
    { "col:2;mk:hs:2", "ceil:5", "~" },
    { "col:2;mk:hs:2", "floor:5", "2" },
    { "col:2;mk:hs:2", "higher:5", "~" },
    { "col:2;mk:hs:2", "lower:5", "2" },
    { "col:2;mk:hs:2", "has:9", "false" },
    { "col:2;mk:hs:2", "ceil:9", "~" },
    { "col:2;mk:hs:2", "floor:9", "2" },
    { "col:2;mk:hs:2", "higher:9", "~" },
    { "col:2;mk:hs:2", "lower:9", "2" },
    { "col:2;mk:hs:2", "has:~", "!NullPointerException" },
    { "col:2;mk:hs:2", "ceil:~", "!NullPointerException" },
    { "col:2;mk:hs:2", "hasall:1,2", "false" },
    { "col:2;mk:hs:2", "hasall:9", "false" },
    { "col:2;mk:hs:2", "vstr", "[]" },
    { "col:2;mk:hs:2", "vsize", "0" },
    { "col:2;mk:hs:2", "vempty", "true" },
    { "col:2;mk:hs:2", "vhash", "0" },
    { "col:2;mk:hs:2", "vfirst", "!NoSuchElementException" },
    { "col:2;mk:hs:2", "vlast", "!NoSuchElementException" },
    { "col:2;mk:hs:2", "vitn", "" },
    { "col:2;mk:hs:2", "vith", "" },
    { "col:2;mk:hs:2", "veqself", "true" },
    { "col:2;mk:hs:2", "vhas:0", "false" },
    { "col:2;mk:hs:2", "vceil:0", "~" },
    { "col:2;mk:hs:2", "vfloor:0", "~" },
    { "col:2;mk:hs:2", "vhigher:0", "~" },
    { "col:2;mk:hs:2", "vlower:0", "~" },
    { "col:2;mk:hs:2", "vhas:1", "false" },
    { "col:2;mk:hs:2", "vceil:1", "~" },
    { "col:2;mk:hs:2", "vfloor:1", "~" },
    { "col:2;mk:hs:2", "vhigher:1", "~" },
    { "col:2;mk:hs:2", "vlower:1", "~" },
    { "col:2;mk:hs:2", "vhas:2", "false" },
    { "col:2;mk:hs:2", "vceil:2", "~" },
    { "col:2;mk:hs:2", "vfloor:2", "~" },
    { "col:2;mk:hs:2", "vhigher:2", "~" },
    { "col:2;mk:hs:2", "vlower:2", "~" },
    { "col:2;mk:hs:2", "vhas:3", "false" },
    { "col:2;mk:hs:2", "vceil:3", "~" },
    { "col:2;mk:hs:2", "vfloor:3", "~" },
    { "col:2;mk:hs:2", "vhigher:3", "~" },
    { "col:2;mk:hs:2", "vlower:3", "~" },
    { "col:2;mk:hs:2", "vhas:5", "false" },
    { "col:2;mk:hs:2", "vceil:5", "~" },
    { "col:2;mk:hs:2", "vfloor:5", "~" },
    { "col:2;mk:hs:2", "vhigher:5", "~" },
    { "col:2;mk:hs:2", "vlower:5", "~" },
    { "col:2;mk:hs:2", "vhas:9", "false" },
    { "col:2;mk:hs:2", "vceil:9", "~" },
    { "col:2;mk:hs:2", "vfloor:9", "~" },
    { "col:2;mk:hs:2", "vhigher:9", "~" },
    { "col:2;mk:hs:2", "vlower:9", "~" },
    { "col:2;mk:hs:2", "vfirst", "!NoSuchElementException" },
    { "col:2;mk:hs:2", "vlast", "!NoSuchElementException" },
    { "col:2;mk:hs:2", "do:a:9", "!IllegalArgumentException" },
    { "col:2;mk:hs:2", "do:a:0", "true" },
    { "col:2;mk:hs:2", "do:a:2", "!IllegalArgumentException" },
    { "col:2;mk:hs:2", "do:rm:1", "false" },
    { "col:2;mk:hs:2", "do:cl", "done" },
    { "col:2;mk:hs:2", "do:pf", "~" },
    { "col:2;mk:hs:2", "do:pl", "~" },
    { "col:2;mk:hs:2", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:2;mk:hs:2", "do:a:~", "!NullPointerException" },
    { "col:2;mk:hs:2", "do:rm:~", "!NullPointerException" },
    { "col:2;mk:ts:2", "str", "[2]" },
    { "col:2;mk:ts:2", "size", "1" },
    { "col:2;mk:ts:2", "empty", "false" },
    { "col:2;mk:ts:2", "hash", "2" },
    { "col:2;mk:ts:2", "first", "2" },
    { "col:2;mk:ts:2", "last", "2" },
    { "col:2;mk:ts:2", "ta", "[2]" },
    { "col:2;mk:ts:2", "itn", "2" },
    { "col:2;mk:ts:2", "ith", "2" },
    { "col:2;mk:ts:2", "eqself", "true" },
    { "col:2;mk:ts:2", "has:0", "false" },
    { "col:2;mk:ts:2", "ceil:0", "2" },
    { "col:2;mk:ts:2", "floor:0", "~" },
    { "col:2;mk:ts:2", "higher:0", "2" },
    { "col:2;mk:ts:2", "lower:0", "~" },
    { "col:2;mk:ts:2", "has:1", "false" },
    { "col:2;mk:ts:2", "ceil:1", "2" },
    { "col:2;mk:ts:2", "floor:1", "~" },
    { "col:2;mk:ts:2", "higher:1", "2" },
    { "col:2;mk:ts:2", "lower:1", "~" },
    { "col:2;mk:ts:2", "has:2", "true" },
    { "col:2;mk:ts:2", "ceil:2", "2" },
    { "col:2;mk:ts:2", "floor:2", "2" },
    { "col:2;mk:ts:2", "higher:2", "~" },
    { "col:2;mk:ts:2", "lower:2", "~" },
    { "col:2;mk:ts:2", "has:3", "false" },
    { "col:2;mk:ts:2", "ceil:3", "~" },
    { "col:2;mk:ts:2", "floor:3", "2" },
    { "col:2;mk:ts:2", "higher:3", "~" },
    { "col:2;mk:ts:2", "lower:3", "2" },
    { "col:2;mk:ts:2", "has:5", "false" },
    { "col:2;mk:ts:2", "ceil:5", "~" },
    { "col:2;mk:ts:2", "floor:5", "2" },
    { "col:2;mk:ts:2", "higher:5", "~" },
    { "col:2;mk:ts:2", "lower:5", "2" },
    { "col:2;mk:ts:2", "has:9", "false" },
    { "col:2;mk:ts:2", "ceil:9", "~" },
    { "col:2;mk:ts:2", "floor:9", "2" },
    { "col:2;mk:ts:2", "higher:9", "~" },
    { "col:2;mk:ts:2", "lower:9", "2" },
    { "col:2;mk:ts:2", "has:~", "!NullPointerException" },
    { "col:2;mk:ts:2", "ceil:~", "!NullPointerException" },
    { "col:2;mk:ts:2", "hasall:1,2", "false" },
    { "col:2;mk:ts:2", "hasall:9", "false" },
    { "col:2;mk:ts:2", "vstr", "[2]" },
    { "col:2;mk:ts:2", "vsize", "1" },
    { "col:2;mk:ts:2", "vempty", "false" },
    { "col:2;mk:ts:2", "vhash", "2" },
    { "col:2;mk:ts:2", "vfirst", "2" },
    { "col:2;mk:ts:2", "vlast", "2" },
    { "col:2;mk:ts:2", "vitn", "2" },
    { "col:2;mk:ts:2", "vith", "2" },
    { "col:2;mk:ts:2", "veqself", "true" },
    { "col:2;mk:ts:2", "vhas:0", "false" },
    { "col:2;mk:ts:2", "vceil:0", "2" },
    { "col:2;mk:ts:2", "vfloor:0", "~" },
    { "col:2;mk:ts:2", "vhigher:0", "2" },
    { "col:2;mk:ts:2", "vlower:0", "~" },
    { "col:2;mk:ts:2", "vhas:1", "false" },
    { "col:2;mk:ts:2", "vceil:1", "2" },
    { "col:2;mk:ts:2", "vfloor:1", "~" },
    { "col:2;mk:ts:2", "vhigher:1", "2" },
    { "col:2;mk:ts:2", "vlower:1", "~" },
    { "col:2;mk:ts:2", "vhas:2", "true" },
    { "col:2;mk:ts:2", "vceil:2", "2" },
    { "col:2;mk:ts:2", "vfloor:2", "2" },
    { "col:2;mk:ts:2", "vhigher:2", "~" },
    { "col:2;mk:ts:2", "vlower:2", "~" },
    { "col:2;mk:ts:2", "vhas:3", "false" },
    { "col:2;mk:ts:2", "vceil:3", "~" },
    { "col:2;mk:ts:2", "vfloor:3", "2" },
    { "col:2;mk:ts:2", "vhigher:3", "~" },
    { "col:2;mk:ts:2", "vlower:3", "2" },
    { "col:2;mk:ts:2", "vhas:5", "false" },
    { "col:2;mk:ts:2", "vceil:5", "~" },
    { "col:2;mk:ts:2", "vfloor:5", "2" },
    { "col:2;mk:ts:2", "vhigher:5", "~" },
    { "col:2;mk:ts:2", "vlower:5", "2" },
    { "col:2;mk:ts:2", "vhas:9", "false" },
    { "col:2;mk:ts:2", "vceil:9", "~" },
    { "col:2;mk:ts:2", "vfloor:9", "2" },
    { "col:2;mk:ts:2", "vhigher:9", "~" },
    { "col:2;mk:ts:2", "vlower:9", "2" },
    { "col:2;mk:ts:2", "vfirst", "2" },
    { "col:2;mk:ts:2", "vlast", "2" },
    { "col:2;mk:ts:2", "do:a:9", "true" },
    { "col:2;mk:ts:2", "do:a:0", "!IllegalArgumentException" },
    { "col:2;mk:ts:2", "do:a:2", "false" },
    { "col:2;mk:ts:2", "do:rm:1", "false" },
    { "col:2;mk:ts:2", "do:cl", "done" },
    { "col:2;mk:ts:2", "do:pf", "2" },
    { "col:2;mk:ts:2", "do:pl", "2" },
    { "col:2;mk:ts:2", "do:aa:2,3", "true" },
    { "col:2;mk:ts:2", "do:a:~", "!NullPointerException" },
    { "col:2;mk:ts:2", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "size", "3" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "empty", "false" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "hash", "6" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "first", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "last", "3" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "ta", "[1, 2, 3]" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "itn", "1,2,3" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "ith", "3,2,1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "eqself", "true" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "has:0", "false" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "ceil:0", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "floor:0", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "higher:0", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "lower:0", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "has:1", "true" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "ceil:1", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "floor:1", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "higher:1", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "lower:1", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "has:2", "true" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "ceil:2", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "floor:2", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "higher:2", "3" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "lower:2", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "has:3", "true" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "ceil:3", "3" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "floor:3", "3" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "higher:3", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "lower:3", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "has:5", "false" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "ceil:5", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "floor:5", "3" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "higher:5", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "lower:5", "3" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "has:9", "false" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "ceil:9", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "floor:9", "3" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "higher:9", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "lower:9", "3" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "hasall:1,2", "true" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "hasall:9", "false" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vstr", "[1, 2]" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vsize", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vempty", "false" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhash", "3" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vfirst", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vlast", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vitn", "1,2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vith", "2,1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "veqself", "true" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhas:0", "false" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vceil:0", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vfloor:0", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhigher:0", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vlower:0", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhas:1", "true" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vceil:1", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vfloor:1", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhigher:1", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vlower:1", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhas:2", "true" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vceil:2", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vfloor:2", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhigher:2", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vlower:2", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhas:3", "false" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vceil:3", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vfloor:3", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhigher:3", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vlower:3", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhas:5", "false" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vceil:5", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vfloor:5", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhigher:5", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vlower:5", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhas:9", "false" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vceil:9", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vfloor:9", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vhigher:9", "~" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vlower:9", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vfirst", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "vlast", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "do:a:2", "false" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "do:rm:1", "true" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "do:cl", "done" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "do:pf", "1" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "do:pl", "2" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;mk:hs:2;mk:ss:1,3", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "str", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "size", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "empty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "hash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "first", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "last", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "ta", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "itn", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "ith", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "eqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "has:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "ceil:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "floor:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "higher:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "lower:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "has:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "ceil:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "floor:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "higher:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "lower:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "has:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "ceil:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "floor:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "higher:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "lower:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "has:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "ceil:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "floor:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "higher:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "lower:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "has:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "ceil:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "floor:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "higher:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "lower:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "has:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "ceil:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "floor:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "higher:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "lower:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "has:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "ceil:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "hasall:1,2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:5", "hasall:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "str", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "size", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "empty", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "hash", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "first", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "last", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "ta", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "itn", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "ith", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "eqself", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "has:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "ceil:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "floor:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "higher:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "lower:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "has:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "ceil:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "floor:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "higher:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "lower:1", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "has:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "ceil:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "floor:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "higher:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "lower:2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "has:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "ceil:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "floor:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "higher:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "lower:3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "has:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "ceil:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "floor:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "higher:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "lower:5", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "has:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "ceil:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "floor:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "higher:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "lower:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "has:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "ceil:~", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "hasall:1,2", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:1", "hasall:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "size", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "empty", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "hash", "15" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "first", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "last", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "eqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "has:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "has:1", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "has:2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "has:3", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "has:5", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "has:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vstr", "[2, 3, 4]" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vsize", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vempty", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhash", "9" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vlast", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vitn", "2,3,4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vith", "4,3,2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "veqself", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vceil:0", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhigher:0", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhas:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vceil:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vfloor:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhigher:2", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vlower:2", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhas:3", "true" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vceil:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vfloor:3", "3" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhigher:3", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vfloor:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vlower:5", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vfloor:9", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vlower:9", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vfirst", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "vlast", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "do:rm:1", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "do:pf", "2" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "do:pl", "4" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "do:aa:2,3", "false" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:ss:2,5;vo:a:4", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "size", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "empty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "hash", "15" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "first", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "last", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "ta", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "itn", "1,2,3,4,5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "ith", "5,4,3,2,1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "eqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "has:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "ceil:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "floor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "higher:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "lower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "has:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "ceil:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "floor:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "higher:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "lower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "has:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "ceil:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "floor:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "higher:2", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "lower:2", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "has:3", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "ceil:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "floor:3", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "higher:3", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "lower:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "has:5", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "ceil:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "floor:5", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "higher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "lower:5", "4" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "has:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "ceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "floor:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "higher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "lower:9", "5" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "has:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "ceil:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "hasall:1,2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "hasall:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vstr", "[1, 2]" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vsize", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vempty", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhash", "3" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vlast", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vitn", "1,2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vith", "2,1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "veqself", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhas:0", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vceil:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vfloor:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhigher:0", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vlower:0", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhas:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vceil:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vfloor:1", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhigher:1", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vlower:1", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhas:2", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vceil:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vfloor:2", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhigher:2", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vlower:2", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhas:3", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vceil:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vfloor:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhigher:3", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vlower:3", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhas:5", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vceil:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vfloor:5", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhigher:5", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vlower:5", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhas:9", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vceil:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vfloor:9", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vhigher:9", "~" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vlower:9", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vfirst", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "vlast", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "do:a:9", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "do:a:0", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "do:a:2", "false" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "do:rm:1", "true" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "do:cl", "done" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "do:pf", "1" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "do:pl", "2" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "do:a:~", "!NullPointerException" },
    { "col:1,2,3,4,5;mk:hs:3;vo:aa:1,2", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;vo:a:0", "str", "[0, 1, 2, 3]" },
    { "col:1,2,3;mk:ds;vo:a:0", "size", "4" },
    { "col:1,2,3;mk:ds;vo:a:0", "empty", "false" },
    { "col:1,2,3;mk:ds;vo:a:0", "hash", "6" },
    { "col:1,2,3;mk:ds;vo:a:0", "first", "0" },
    { "col:1,2,3;mk:ds;vo:a:0", "last", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "ta", "[0, 1, 2, 3]" },
    { "col:1,2,3;mk:ds;vo:a:0", "itn", "0,1,2,3" },
    { "col:1,2,3;mk:ds;vo:a:0", "ith", "3,2,1,0" },
    { "col:1,2,3;mk:ds;vo:a:0", "eqself", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "has:0", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "ceil:0", "0" },
    { "col:1,2,3;mk:ds;vo:a:0", "floor:0", "0" },
    { "col:1,2,3;mk:ds;vo:a:0", "higher:0", "1" },
    { "col:1,2,3;mk:ds;vo:a:0", "lower:0", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "has:1", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "ceil:1", "1" },
    { "col:1,2,3;mk:ds;vo:a:0", "floor:1", "1" },
    { "col:1,2,3;mk:ds;vo:a:0", "higher:1", "2" },
    { "col:1,2,3;mk:ds;vo:a:0", "lower:1", "0" },
    { "col:1,2,3;mk:ds;vo:a:0", "has:2", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "ceil:2", "2" },
    { "col:1,2,3;mk:ds;vo:a:0", "floor:2", "2" },
    { "col:1,2,3;mk:ds;vo:a:0", "higher:2", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "lower:2", "1" },
    { "col:1,2,3;mk:ds;vo:a:0", "has:3", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "ceil:3", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "floor:3", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "higher:3", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "lower:3", "2" },
    { "col:1,2,3;mk:ds;vo:a:0", "has:5", "false" },
    { "col:1,2,3;mk:ds;vo:a:0", "ceil:5", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "floor:5", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "higher:5", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "lower:5", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "has:9", "false" },
    { "col:1,2,3;mk:ds;vo:a:0", "ceil:9", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "floor:9", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "higher:9", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "lower:9", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;vo:a:0", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;vo:a:0", "hasall:1,2", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "hasall:9", "false" },
    { "col:1,2,3;mk:ds;vo:a:0", "vstr", "[3, 2, 1, 0]" },
    { "col:1,2,3;mk:ds;vo:a:0", "vsize", "4" },
    { "col:1,2,3;mk:ds;vo:a:0", "vempty", "false" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhash", "6" },
    { "col:1,2,3;mk:ds;vo:a:0", "vfirst", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "vlast", "0" },
    { "col:1,2,3;mk:ds;vo:a:0", "vitn", "3,2,1,0" },
    { "col:1,2,3;mk:ds;vo:a:0", "vith", "0,1,2,3" },
    { "col:1,2,3;mk:ds;vo:a:0", "veqself", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhas:0", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "vceil:0", "0" },
    { "col:1,2,3;mk:ds;vo:a:0", "vfloor:0", "0" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhigher:0", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "vlower:0", "1" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhas:1", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "vceil:1", "1" },
    { "col:1,2,3;mk:ds;vo:a:0", "vfloor:1", "1" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhigher:1", "0" },
    { "col:1,2,3;mk:ds;vo:a:0", "vlower:1", "2" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhas:2", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "vceil:2", "2" },
    { "col:1,2,3;mk:ds;vo:a:0", "vfloor:2", "2" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhigher:2", "1" },
    { "col:1,2,3;mk:ds;vo:a:0", "vlower:2", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhas:3", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "vceil:3", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "vfloor:3", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhigher:3", "2" },
    { "col:1,2,3;mk:ds;vo:a:0", "vlower:3", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhas:5", "false" },
    { "col:1,2,3;mk:ds;vo:a:0", "vceil:5", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "vfloor:5", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhigher:5", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "vlower:5", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhas:9", "false" },
    { "col:1,2,3;mk:ds;vo:a:0", "vceil:9", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "vfloor:9", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "vhigher:9", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "vlower:9", "~" },
    { "col:1,2,3;mk:ds;vo:a:0", "vfirst", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "vlast", "0" },
    { "col:1,2,3;mk:ds;vo:a:0", "do:a:9", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "do:a:0", "false" },
    { "col:1,2,3;mk:ds;vo:a:0", "do:a:2", "false" },
    { "col:1,2,3;mk:ds;vo:a:0", "do:rm:1", "true" },
    { "col:1,2,3;mk:ds;vo:a:0", "do:cl", "done" },
    { "col:1,2,3;mk:ds;vo:a:0", "do:pf", "3" },
    { "col:1,2,3;mk:ds;vo:a:0", "do:pl", "0" },
    { "col:1,2,3;mk:ds;vo:a:0", "do:aa:2,3", "false" },
    { "col:1,2,3;mk:ds;vo:a:0", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;vo:a:0", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;vo:rm:1", "str", "[2, 3]" },
    { "col:1,2,3;mk:ds;vo:rm:1", "size", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "empty", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "hash", "5" },
    { "col:1,2,3;mk:ds;vo:rm:1", "first", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "last", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "ta", "[2, 3]" },
    { "col:1,2,3;mk:ds;vo:rm:1", "itn", "2,3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "ith", "3,2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "eqself", "true" },
    { "col:1,2,3;mk:ds;vo:rm:1", "has:0", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "ceil:0", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "floor:0", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "higher:0", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "lower:0", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "has:1", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "ceil:1", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "floor:1", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "higher:1", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "lower:1", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "has:2", "true" },
    { "col:1,2,3;mk:ds;vo:rm:1", "ceil:2", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "floor:2", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "higher:2", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "lower:2", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "has:3", "true" },
    { "col:1,2,3;mk:ds;vo:rm:1", "ceil:3", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "floor:3", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "higher:3", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "lower:3", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "has:5", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "ceil:5", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "floor:5", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "higher:5", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "lower:5", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "has:9", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "ceil:9", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "floor:9", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "higher:9", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "lower:9", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;vo:rm:1", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;vo:rm:1", "hasall:1,2", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "hasall:9", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vstr", "[3, 2]" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vsize", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vempty", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhash", "5" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vfirst", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vlast", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vitn", "3,2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vith", "2,3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "veqself", "true" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhas:0", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vceil:0", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vfloor:0", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhigher:0", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vlower:0", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhas:1", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vceil:1", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vfloor:1", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhigher:1", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vlower:1", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhas:2", "true" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vceil:2", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vfloor:2", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhigher:2", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vlower:2", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhas:3", "true" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vceil:3", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vfloor:3", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhigher:3", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vlower:3", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhas:5", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vceil:5", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vfloor:5", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhigher:5", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vlower:5", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhas:9", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vceil:9", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vfloor:9", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vhigher:9", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vlower:9", "~" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vfirst", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "vlast", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "do:a:9", "true" },
    { "col:1,2,3;mk:ds;vo:rm:1", "do:a:0", "true" },
    { "col:1,2,3;mk:ds;vo:rm:1", "do:a:2", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "do:rm:1", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "do:cl", "done" },
    { "col:1,2,3;mk:ds;vo:rm:1", "do:pf", "3" },
    { "col:1,2,3;mk:ds;vo:rm:1", "do:pl", "2" },
    { "col:1,2,3;mk:ds;vo:rm:1", "do:aa:2,3", "false" },
    { "col:1,2,3;mk:ds;vo:rm:1", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;mk:ds;vo:rm:1", "do:rm:~", "!NullPointerException" },
    { "col:7;mk:hs:3", "str", "[7]" },
    { "col:7;mk:hs:3", "size", "1" },
    { "col:7;mk:hs:3", "empty", "false" },
    { "col:7;mk:hs:3", "hash", "7" },
    { "col:7;mk:hs:3", "first", "7" },
    { "col:7;mk:hs:3", "last", "7" },
    { "col:7;mk:hs:3", "ta", "[7]" },
    { "col:7;mk:hs:3", "itn", "7" },
    { "col:7;mk:hs:3", "ith", "7" },
    { "col:7;mk:hs:3", "eqself", "true" },
    { "col:7;mk:hs:3", "has:0", "false" },
    { "col:7;mk:hs:3", "ceil:0", "7" },
    { "col:7;mk:hs:3", "floor:0", "~" },
    { "col:7;mk:hs:3", "higher:0", "7" },
    { "col:7;mk:hs:3", "lower:0", "~" },
    { "col:7;mk:hs:3", "has:1", "false" },
    { "col:7;mk:hs:3", "ceil:1", "7" },
    { "col:7;mk:hs:3", "floor:1", "~" },
    { "col:7;mk:hs:3", "higher:1", "7" },
    { "col:7;mk:hs:3", "lower:1", "~" },
    { "col:7;mk:hs:3", "has:2", "false" },
    { "col:7;mk:hs:3", "ceil:2", "7" },
    { "col:7;mk:hs:3", "floor:2", "~" },
    { "col:7;mk:hs:3", "higher:2", "7" },
    { "col:7;mk:hs:3", "lower:2", "~" },
    { "col:7;mk:hs:3", "has:3", "false" },
    { "col:7;mk:hs:3", "ceil:3", "7" },
    { "col:7;mk:hs:3", "floor:3", "~" },
    { "col:7;mk:hs:3", "higher:3", "7" },
    { "col:7;mk:hs:3", "lower:3", "~" },
    { "col:7;mk:hs:3", "has:5", "false" },
    { "col:7;mk:hs:3", "ceil:5", "7" },
    { "col:7;mk:hs:3", "floor:5", "~" },
    { "col:7;mk:hs:3", "higher:5", "7" },
    { "col:7;mk:hs:3", "lower:5", "~" },
    { "col:7;mk:hs:3", "has:9", "false" },
    { "col:7;mk:hs:3", "ceil:9", "~" },
    { "col:7;mk:hs:3", "floor:9", "7" },
    { "col:7;mk:hs:3", "higher:9", "~" },
    { "col:7;mk:hs:3", "lower:9", "7" },
    { "col:7;mk:hs:3", "has:~", "!NullPointerException" },
    { "col:7;mk:hs:3", "ceil:~", "!NullPointerException" },
    { "col:7;mk:hs:3", "hasall:1,2", "false" },
    { "col:7;mk:hs:3", "hasall:9", "false" },
    { "col:7;mk:hs:3", "vstr", "[]" },
    { "col:7;mk:hs:3", "vsize", "0" },
    { "col:7;mk:hs:3", "vempty", "true" },
    { "col:7;mk:hs:3", "vhash", "0" },
    { "col:7;mk:hs:3", "vfirst", "!NoSuchElementException" },
    { "col:7;mk:hs:3", "vlast", "!NoSuchElementException" },
    { "col:7;mk:hs:3", "vitn", "" },
    { "col:7;mk:hs:3", "vith", "" },
    { "col:7;mk:hs:3", "veqself", "true" },
    { "col:7;mk:hs:3", "vhas:0", "false" },
    { "col:7;mk:hs:3", "vceil:0", "~" },
    { "col:7;mk:hs:3", "vfloor:0", "~" },
    { "col:7;mk:hs:3", "vhigher:0", "~" },
    { "col:7;mk:hs:3", "vlower:0", "~" },
    { "col:7;mk:hs:3", "vhas:1", "false" },
    { "col:7;mk:hs:3", "vceil:1", "~" },
    { "col:7;mk:hs:3", "vfloor:1", "~" },
    { "col:7;mk:hs:3", "vhigher:1", "~" },
    { "col:7;mk:hs:3", "vlower:1", "~" },
    { "col:7;mk:hs:3", "vhas:2", "false" },
    { "col:7;mk:hs:3", "vceil:2", "~" },
    { "col:7;mk:hs:3", "vfloor:2", "~" },
    { "col:7;mk:hs:3", "vhigher:2", "~" },
    { "col:7;mk:hs:3", "vlower:2", "~" },
    { "col:7;mk:hs:3", "vhas:3", "false" },
    { "col:7;mk:hs:3", "vceil:3", "~" },
    { "col:7;mk:hs:3", "vfloor:3", "~" },
    { "col:7;mk:hs:3", "vhigher:3", "~" },
    { "col:7;mk:hs:3", "vlower:3", "~" },
    { "col:7;mk:hs:3", "vhas:5", "false" },
    { "col:7;mk:hs:3", "vceil:5", "~" },
    { "col:7;mk:hs:3", "vfloor:5", "~" },
    { "col:7;mk:hs:3", "vhigher:5", "~" },
    { "col:7;mk:hs:3", "vlower:5", "~" },
    { "col:7;mk:hs:3", "vhas:9", "false" },
    { "col:7;mk:hs:3", "vceil:9", "~" },
    { "col:7;mk:hs:3", "vfloor:9", "~" },
    { "col:7;mk:hs:3", "vhigher:9", "~" },
    { "col:7;mk:hs:3", "vlower:9", "~" },
    { "col:7;mk:hs:3", "vfirst", "!NoSuchElementException" },
    { "col:7;mk:hs:3", "vlast", "!NoSuchElementException" },
    { "col:7;mk:hs:3", "do:a:9", "!IllegalArgumentException" },
    { "col:7;mk:hs:3", "do:a:0", "true" },
    { "col:7;mk:hs:3", "do:a:2", "true" },
    { "col:7;mk:hs:3", "do:rm:1", "false" },
    { "col:7;mk:hs:3", "do:cl", "done" },
    { "col:7;mk:hs:3", "do:pf", "~" },
    { "col:7;mk:hs:3", "do:pl", "~" },
    { "col:7;mk:hs:3", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:7;mk:hs:3", "do:a:~", "!NullPointerException" },
    { "col:7;mk:hs:3", "do:rm:~", "!NullPointerException" },
    { "col:7;mk:ts:9", "str", "[7]" },
    { "col:7;mk:ts:9", "size", "1" },
    { "col:7;mk:ts:9", "empty", "false" },
    { "col:7;mk:ts:9", "hash", "7" },
    { "col:7;mk:ts:9", "first", "7" },
    { "col:7;mk:ts:9", "last", "7" },
    { "col:7;mk:ts:9", "ta", "[7]" },
    { "col:7;mk:ts:9", "itn", "7" },
    { "col:7;mk:ts:9", "ith", "7" },
    { "col:7;mk:ts:9", "eqself", "true" },
    { "col:7;mk:ts:9", "has:0", "false" },
    { "col:7;mk:ts:9", "ceil:0", "7" },
    { "col:7;mk:ts:9", "floor:0", "~" },
    { "col:7;mk:ts:9", "higher:0", "7" },
    { "col:7;mk:ts:9", "lower:0", "~" },
    { "col:7;mk:ts:9", "has:1", "false" },
    { "col:7;mk:ts:9", "ceil:1", "7" },
    { "col:7;mk:ts:9", "floor:1", "~" },
    { "col:7;mk:ts:9", "higher:1", "7" },
    { "col:7;mk:ts:9", "lower:1", "~" },
    { "col:7;mk:ts:9", "has:2", "false" },
    { "col:7;mk:ts:9", "ceil:2", "7" },
    { "col:7;mk:ts:9", "floor:2", "~" },
    { "col:7;mk:ts:9", "higher:2", "7" },
    { "col:7;mk:ts:9", "lower:2", "~" },
    { "col:7;mk:ts:9", "has:3", "false" },
    { "col:7;mk:ts:9", "ceil:3", "7" },
    { "col:7;mk:ts:9", "floor:3", "~" },
    { "col:7;mk:ts:9", "higher:3", "7" },
    { "col:7;mk:ts:9", "lower:3", "~" },
    { "col:7;mk:ts:9", "has:5", "false" },
    { "col:7;mk:ts:9", "ceil:5", "7" },
    { "col:7;mk:ts:9", "floor:5", "~" },
    { "col:7;mk:ts:9", "higher:5", "7" },
    { "col:7;mk:ts:9", "lower:5", "~" },
    { "col:7;mk:ts:9", "has:9", "false" },
    { "col:7;mk:ts:9", "ceil:9", "~" },
    { "col:7;mk:ts:9", "floor:9", "7" },
    { "col:7;mk:ts:9", "higher:9", "~" },
    { "col:7;mk:ts:9", "lower:9", "7" },
    { "col:7;mk:ts:9", "has:~", "!NullPointerException" },
    { "col:7;mk:ts:9", "ceil:~", "!NullPointerException" },
    { "col:7;mk:ts:9", "hasall:1,2", "false" },
    { "col:7;mk:ts:9", "hasall:9", "false" },
    { "col:7;mk:ts:9", "vstr", "[]" },
    { "col:7;mk:ts:9", "vsize", "0" },
    { "col:7;mk:ts:9", "vempty", "true" },
    { "col:7;mk:ts:9", "vhash", "0" },
    { "col:7;mk:ts:9", "vfirst", "!NoSuchElementException" },
    { "col:7;mk:ts:9", "vlast", "!NoSuchElementException" },
    { "col:7;mk:ts:9", "vitn", "" },
    { "col:7;mk:ts:9", "vith", "" },
    { "col:7;mk:ts:9", "veqself", "true" },
    { "col:7;mk:ts:9", "vhas:0", "false" },
    { "col:7;mk:ts:9", "vceil:0", "~" },
    { "col:7;mk:ts:9", "vfloor:0", "~" },
    { "col:7;mk:ts:9", "vhigher:0", "~" },
    { "col:7;mk:ts:9", "vlower:0", "~" },
    { "col:7;mk:ts:9", "vhas:1", "false" },
    { "col:7;mk:ts:9", "vceil:1", "~" },
    { "col:7;mk:ts:9", "vfloor:1", "~" },
    { "col:7;mk:ts:9", "vhigher:1", "~" },
    { "col:7;mk:ts:9", "vlower:1", "~" },
    { "col:7;mk:ts:9", "vhas:2", "false" },
    { "col:7;mk:ts:9", "vceil:2", "~" },
    { "col:7;mk:ts:9", "vfloor:2", "~" },
    { "col:7;mk:ts:9", "vhigher:2", "~" },
    { "col:7;mk:ts:9", "vlower:2", "~" },
    { "col:7;mk:ts:9", "vhas:3", "false" },
    { "col:7;mk:ts:9", "vceil:3", "~" },
    { "col:7;mk:ts:9", "vfloor:3", "~" },
    { "col:7;mk:ts:9", "vhigher:3", "~" },
    { "col:7;mk:ts:9", "vlower:3", "~" },
    { "col:7;mk:ts:9", "vhas:5", "false" },
    { "col:7;mk:ts:9", "vceil:5", "~" },
    { "col:7;mk:ts:9", "vfloor:5", "~" },
    { "col:7;mk:ts:9", "vhigher:5", "~" },
    { "col:7;mk:ts:9", "vlower:5", "~" },
    { "col:7;mk:ts:9", "vhas:9", "false" },
    { "col:7;mk:ts:9", "vceil:9", "~" },
    { "col:7;mk:ts:9", "vfloor:9", "~" },
    { "col:7;mk:ts:9", "vhigher:9", "~" },
    { "col:7;mk:ts:9", "vlower:9", "~" },
    { "col:7;mk:ts:9", "vfirst", "!NoSuchElementException" },
    { "col:7;mk:ts:9", "vlast", "!NoSuchElementException" },
    { "col:7;mk:ts:9", "do:a:9", "true" },
    { "col:7;mk:ts:9", "do:a:0", "!IllegalArgumentException" },
    { "col:7;mk:ts:9", "do:a:2", "!IllegalArgumentException" },
    { "col:7;mk:ts:9", "do:rm:1", "false" },
    { "col:7;mk:ts:9", "do:cl", "done" },
    { "col:7;mk:ts:9", "do:pf", "~" },
    { "col:7;mk:ts:9", "do:pl", "~" },
    { "col:7;mk:ts:9", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:7;mk:ts:9", "do:a:~", "!NullPointerException" },
    { "col:7;mk:ts:9", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:ts:3,false", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:ts:3,false", "size", "3" },
    { "col:1,2,3;mk:ts:3,false", "empty", "false" },
    { "col:1,2,3;mk:ts:3,false", "hash", "6" },
    { "col:1,2,3;mk:ts:3,false", "first", "1" },
    { "col:1,2,3;mk:ts:3,false", "last", "3" },
    { "col:1,2,3;mk:ts:3,false", "ta", "[1, 2, 3]" },
    { "col:1,2,3;mk:ts:3,false", "itn", "1,2,3" },
    { "col:1,2,3;mk:ts:3,false", "ith", "3,2,1" },
    { "col:1,2,3;mk:ts:3,false", "eqself", "true" },
    { "col:1,2,3;mk:ts:3,false", "has:0", "false" },
    { "col:1,2,3;mk:ts:3,false", "ceil:0", "1" },
    { "col:1,2,3;mk:ts:3,false", "floor:0", "~" },
    { "col:1,2,3;mk:ts:3,false", "higher:0", "1" },
    { "col:1,2,3;mk:ts:3,false", "lower:0", "~" },
    { "col:1,2,3;mk:ts:3,false", "has:1", "true" },
    { "col:1,2,3;mk:ts:3,false", "ceil:1", "1" },
    { "col:1,2,3;mk:ts:3,false", "floor:1", "1" },
    { "col:1,2,3;mk:ts:3,false", "higher:1", "2" },
    { "col:1,2,3;mk:ts:3,false", "lower:1", "~" },
    { "col:1,2,3;mk:ts:3,false", "has:2", "true" },
    { "col:1,2,3;mk:ts:3,false", "ceil:2", "2" },
    { "col:1,2,3;mk:ts:3,false", "floor:2", "2" },
    { "col:1,2,3;mk:ts:3,false", "higher:2", "3" },
    { "col:1,2,3;mk:ts:3,false", "lower:2", "1" },
    { "col:1,2,3;mk:ts:3,false", "has:3", "true" },
    { "col:1,2,3;mk:ts:3,false", "ceil:3", "3" },
    { "col:1,2,3;mk:ts:3,false", "floor:3", "3" },
    { "col:1,2,3;mk:ts:3,false", "higher:3", "~" },
    { "col:1,2,3;mk:ts:3,false", "lower:3", "2" },
    { "col:1,2,3;mk:ts:3,false", "has:5", "false" },
    { "col:1,2,3;mk:ts:3,false", "ceil:5", "~" },
    { "col:1,2,3;mk:ts:3,false", "floor:5", "3" },
    { "col:1,2,3;mk:ts:3,false", "higher:5", "~" },
    { "col:1,2,3;mk:ts:3,false", "lower:5", "3" },
    { "col:1,2,3;mk:ts:3,false", "has:9", "false" },
    { "col:1,2,3;mk:ts:3,false", "ceil:9", "~" },
    { "col:1,2,3;mk:ts:3,false", "floor:9", "3" },
    { "col:1,2,3;mk:ts:3,false", "higher:9", "~" },
    { "col:1,2,3;mk:ts:3,false", "lower:9", "3" },
    { "col:1,2,3;mk:ts:3,false", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:ts:3,false", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;mk:ts:3,false", "hasall:1,2", "true" },
    { "col:1,2,3;mk:ts:3,false", "hasall:9", "false" },
    { "col:1,2,3;mk:ts:3,false", "vstr", "[]" },
    { "col:1,2,3;mk:ts:3,false", "vsize", "0" },
    { "col:1,2,3;mk:ts:3,false", "vempty", "true" },
    { "col:1,2,3;mk:ts:3,false", "vhash", "0" },
    { "col:1,2,3;mk:ts:3,false", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3;mk:ts:3,false", "vlast", "!NoSuchElementException" },
    { "col:1,2,3;mk:ts:3,false", "vitn", "" },
    { "col:1,2,3;mk:ts:3,false", "vith", "" },
    { "col:1,2,3;mk:ts:3,false", "veqself", "true" },
    { "col:1,2,3;mk:ts:3,false", "vhas:0", "false" },
    { "col:1,2,3;mk:ts:3,false", "vceil:0", "~" },
    { "col:1,2,3;mk:ts:3,false", "vfloor:0", "~" },
    { "col:1,2,3;mk:ts:3,false", "vhigher:0", "~" },
    { "col:1,2,3;mk:ts:3,false", "vlower:0", "~" },
    { "col:1,2,3;mk:ts:3,false", "vhas:1", "false" },
    { "col:1,2,3;mk:ts:3,false", "vceil:1", "~" },
    { "col:1,2,3;mk:ts:3,false", "vfloor:1", "~" },
    { "col:1,2,3;mk:ts:3,false", "vhigher:1", "~" },
    { "col:1,2,3;mk:ts:3,false", "vlower:1", "~" },
    { "col:1,2,3;mk:ts:3,false", "vhas:2", "false" },
    { "col:1,2,3;mk:ts:3,false", "vceil:2", "~" },
    { "col:1,2,3;mk:ts:3,false", "vfloor:2", "~" },
    { "col:1,2,3;mk:ts:3,false", "vhigher:2", "~" },
    { "col:1,2,3;mk:ts:3,false", "vlower:2", "~" },
    { "col:1,2,3;mk:ts:3,false", "vhas:3", "false" },
    { "col:1,2,3;mk:ts:3,false", "vceil:3", "~" },
    { "col:1,2,3;mk:ts:3,false", "vfloor:3", "~" },
    { "col:1,2,3;mk:ts:3,false", "vhigher:3", "~" },
    { "col:1,2,3;mk:ts:3,false", "vlower:3", "~" },
    { "col:1,2,3;mk:ts:3,false", "vhas:5", "false" },
    { "col:1,2,3;mk:ts:3,false", "vceil:5", "~" },
    { "col:1,2,3;mk:ts:3,false", "vfloor:5", "~" },
    { "col:1,2,3;mk:ts:3,false", "vhigher:5", "~" },
    { "col:1,2,3;mk:ts:3,false", "vlower:5", "~" },
    { "col:1,2,3;mk:ts:3,false", "vhas:9", "false" },
    { "col:1,2,3;mk:ts:3,false", "vceil:9", "~" },
    { "col:1,2,3;mk:ts:3,false", "vfloor:9", "~" },
    { "col:1,2,3;mk:ts:3,false", "vhigher:9", "~" },
    { "col:1,2,3;mk:ts:3,false", "vlower:9", "~" },
    { "col:1,2,3;mk:ts:3,false", "vfirst", "!NoSuchElementException" },
    { "col:1,2,3;mk:ts:3,false", "vlast", "!NoSuchElementException" },
    { "col:1,2,3;mk:ts:3,false", "do:a:9", "true" },
    { "col:1,2,3;mk:ts:3,false", "do:a:0", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ts:3,false", "do:a:2", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ts:3,false", "do:rm:1", "false" },
    { "col:1,2,3;mk:ts:3,false", "do:cl", "done" },
    { "col:1,2,3;mk:ts:3,false", "do:pf", "~" },
    { "col:1,2,3;mk:ts:3,false", "do:pl", "~" },
    { "col:1,2,3;mk:ts:3,false", "do:aa:2,3", "!IllegalArgumentException" },
    { "col:1,2,3;mk:ts:3,false", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;mk:ts:3,false", "do:rm:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "str", "[1, 2, 3]" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "size", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "empty", "false" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "hash", "6" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "first", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "last", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "ta", "[1, 2, 3]" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "itn", "1,2,3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "ith", "3,2,1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "eqself", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "has:0", "false" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "ceil:0", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "floor:0", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "higher:0", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "lower:0", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "has:1", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "ceil:1", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "floor:1", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "higher:1", "2" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "lower:1", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "has:2", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "ceil:2", "2" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "floor:2", "2" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "higher:2", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "lower:2", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "has:3", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "ceil:3", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "floor:3", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "higher:3", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "lower:3", "2" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "has:5", "false" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "ceil:5", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "floor:5", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "higher:5", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "lower:5", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "has:9", "false" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "ceil:9", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "floor:9", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "higher:9", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "lower:9", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "has:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "ceil:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "hasall:1,2", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "hasall:9", "false" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vstr", "[3, 2, 1]" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vsize", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vempty", "false" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhash", "6" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vfirst", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vlast", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vitn", "3,2,1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vith", "1,2,3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "veqself", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhas:0", "false" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vceil:0", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vfloor:0", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhigher:0", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vlower:0", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhas:1", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vceil:1", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vfloor:1", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhigher:1", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vlower:1", "2" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhas:2", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vceil:2", "2" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vfloor:2", "2" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhigher:2", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vlower:2", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhas:3", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vceil:3", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vfloor:3", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhigher:3", "2" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vlower:3", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhas:5", "false" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vceil:5", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vfloor:5", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhigher:5", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vlower:5", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhas:9", "false" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vceil:9", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vfloor:9", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vhigher:9", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vlower:9", "~" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vfirst", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "vlast", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "do:a:9", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "do:a:0", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "do:a:2", "false" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "do:rm:1", "true" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "do:cl", "done" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "do:pf", "3" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "do:pl", "1" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "do:aa:2,3", "false" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "do:a:~", "!NullPointerException" },
    { "col:1,2,3;mk:ss:1,3;mk:ds", "do:rm:~", "!NullPointerException" },
};

static const Integer TS_ROWS_LEN = sizeof(TS_ROWS)/sizeof(TS_ROWS[0]);

TEST(TreeSetTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes)
{
    for (Integer i = 0;  i < TS_ROWS_LEN;  i++) {
        State st;
        String trouble = Walk(TS_ROWS[i].spec, st);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        } else if (strncmp(TS_ROWS[i].ask, "do:", 3) == 0) {
            IInterface* which = st.view.Get() != nullptr ?
                    (IInterface*) st.view.Get() :
                    (IInterface*) st.set.Get();
            String r = DoOp(which, TS_ROWS[i].ask + 3);
            got = r;
        } else {
            got = OneAnswer(st, TS_ROWS[i].ask);
        }
        String expected(TS_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected)) << "spec=" << TS_ROWS[i].spec
                << " ask=" << TS_ROWS[i].ask
                << " expected=" << TS_ROWS[i].answer
                << " got=" << got.string();
    }
}
