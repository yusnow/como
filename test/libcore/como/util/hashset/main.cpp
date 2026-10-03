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
#include "como.core.ICloneable.h"
#include "como.core.IDouble.h"
#include "como.core.IInteger.h"
#include "como.core.ILong.h"
#include "como.util.CArrayList.h"
#include "como.util.CHashSet.h"
#include "como.util.ICollection.h"
#include "como.util.IHashSet.h"
#include "como.util.IIterator.h"
#include "como.util.ISet.h"
#include "libcore.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICloneable;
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
    Array<IInterface*>* objsHeld = nullptr;
    EXPECT_EQ(NOERROR, asSet->ToArray(&objsHeld));
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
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

/**
 * The clone of the set is a set of its own: it holds what the set it was
 * made from holds, and what is put in one of them is not put in the other
 * one.
 */
TEST(HashSetTest, TestTheCloneIsASetOfItsOwn)
{
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);
    ASSERT_NE(nullptr, asSet.Get());

    asSet->Add(BoxInt(1));
    asSet->Add(BoxInt(2));
    asSet->Add(BoxInt(3));

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(set);
    ASSERT_NE(nullptr, cloneable.Get());

    AutoPtr<IInterface> cloned;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_IHashSet, &cloned));
    AutoPtr<ISet> clone = ISet::Probe(cloned);
    ASSERT_NE(nullptr, clone.Get());
    EXPECT_NE(clone.Get(), asSet.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, clone->GetSize(size));
    EXPECT_EQ(3, size);

    Boolean contained = false;
    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, clone->Contains(BoxInt(i), contained));
        EXPECT_TRUE(contained);
    }

    // What is put in the clone is not put in the set it was made from,
    // nor the other way round.
    EXPECT_EQ(NOERROR, clone->Add(BoxInt(4)));
    EXPECT_EQ(NOERROR, asSet->Contains(BoxInt(4), contained));
    EXPECT_FALSE(contained);

    EXPECT_EQ(NOERROR, asSet->Add(BoxInt(5)));
    EXPECT_EQ(NOERROR, clone->Contains(BoxInt(5), contained));
    EXPECT_FALSE(contained);

    // And what is taken out of one of them stays in the other one.
    EXPECT_EQ(NOERROR, asSet->Remove(BoxInt(1), &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, clone->Contains(BoxInt(1), contained));
    EXPECT_TRUE(contained);
}

/**
 * The elements of the set are handed out as an array, and they are handed
 * out as what they are asked to be handed out as.
 */
TEST(HashSetTest, TestTheSetIsHandedOutAsAnArray)
{
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);
    ASSERT_NE(nullptr, asSet.Get());

    // A set of nothing is handed out as an array of nothing.
    Array<IInterface*> none;
    Array<IInterface*>* noneHeld = nullptr;
    EXPECT_EQ(NOERROR, asSet->ToArray(&noneHeld));
    if (nullptr != noneHeld) { none = *noneHeld; delete noneHeld; }
    EXPECT_EQ(0, none.GetLength());

    for (Integer i = 1;  i <= 3;  ++i) {
        asSet->Add(BoxInt(i));
    }

    Array<IInterface*> objs;
    Array<IInterface*>* objsHeld = nullptr;
    EXPECT_EQ(NOERROR, asSet->ToArray(&objsHeld));
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
    ASSERT_EQ(3, objs.GetLength());
    Long sum = 0;
    for (Integer i = 0;  i < objs.GetLength();  ++i) {
        sum += UnboxInt(objs[i]);
    }
    EXPECT_EQ(6LL, sum);

    Array<IInterface*> ints;
    Array<IInterface*>* intsHeld = nullptr;
    EXPECT_EQ(NOERROR, asSet->ToArray(como::core::IID_IInteger, &intsHeld));
    if (nullptr != intsHeld) { ints = *intsHeld; delete intsHeld; }
    ASSERT_EQ(3, ints.GetLength());
    sum = 0;
    for (Integer i = 0;  i < ints.GetLength();  ++i) {
        sum += UnboxInt(ints[i]);
    }
    EXPECT_EQ(6LL, sum);
}

/**
 * The set is described in words: the elements of it are named one after
 * another, and a set of no elements is named as one of none.
 */
TEST(HashSetTest, TestTheSetIsDescribed)
{
    AutoPtr<IHashSet> set = NewHashSet();
    ASSERT_NE(nullptr, set.Get());

    AutoPtr<IObject> object = IObject::Probe(set);
    ASSERT_NE(nullptr, object.Get());

    String desc;
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("[]", desc.string());

    AutoPtr<ISet> asSet = ISet::Probe(set);
    asSet->Add(BoxInt(1));
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("[1]", desc.string());

    asSet->Add(BoxInt(2));
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_EQ('[', desc.GetChar(0));
    EXPECT_EQ(']', desc.GetChar(desc.GetLength() - 1));
    EXPECT_GE(desc.IndexOf(String("1")), 0) << desc.string();
    EXPECT_GE(desc.IndexOf(String("2")), 0) << desc.string();
    EXPECT_GE(desc.IndexOf(String(", ")), 0) << desc.string();
}

/**
 * A walk of the set is broken by a change of it that the walk did not
 * make: the walk is told about the change rather than walking on over it.
 */
TEST(HashSetTest, TestTheWalkIsBrokenByAChangeOfTheSet)
{
    AutoPtr<IHashSet> set = NewHashSet();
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
    EXPECT_TRUE(hasNext);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));

    // An element put in while the walk stands still is a change of the
    // set that the walk is told about.
    EXPECT_EQ(NOERROR, asSet->Add(BoxInt(9)));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION, it->Next(obj));

    // The walk takes out what it hands back, and a walk that has taken
    // out everything walks no further.
    AutoPtr<IIterator> again;
    EXPECT_EQ(NOERROR, asSet->GetIterator(again));
    EXPECT_EQ(NOERROR, again->HasNext(hasNext));
    Integer walked = 0;
    while (hasNext) {
        AutoPtr<IInterface> element;
        EXPECT_EQ(NOERROR, again->Next(element));
        EXPECT_EQ(NOERROR, again->Remove());
        walked++;
        EXPECT_EQ(NOERROR, again->HasNext(hasNext));
    }
    EXPECT_EQ(6, walked);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(0, size);
}

/**
 * A walk of the set hands back what the set holds, and it is told of the
 * end of it: it hands back nothing more, and it takes out what it has
 * handed back and nothing else.
 */
TEST(HashSetTest, TestAWalkHandsBackWhatTheSetHoldsAndNoMore)
{
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);
    ASSERT_NE(nullptr, asSet.Get());

    // A set of no elements is walked in no steps at all: there is nothing
    // to hand back, and nothing to take out.
    AutoPtr<IIterator> none;
    EXPECT_EQ(NOERROR, asSet->GetIterator(none));
    ASSERT_NE(nullptr, none.Get());

    Boolean hasNext = true;
    EXPECT_EQ(NOERROR, none->HasNext(hasNext));
    EXPECT_FALSE(hasNext);

    AutoPtr<IInterface> obj;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, none->Next(obj));
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, none->Remove());

    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, asSet->Add(BoxInt(i)));
    }

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, asSet->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    // Nothing has been handed back yet, so there is nothing to take out.
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove());

    // Every element of the set is handed back, and each of them once.
    Integer sum = 0;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> element;
        EXPECT_EQ(NOERROR, it->Next(element));
        ASSERT_NE(nullptr, element.Get());
        sum += UnboxInt(element);
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(6, sum);

    // The end of the walk is told of: there is no more to hand back.
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(obj));

    // What was handed back last is taken out, and taking it out a second
    // time is not a thing that can be done.
    EXPECT_EQ(NOERROR, it->Remove());
    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(2, size);
    EXPECT_EQ(como::core::E_ILLEGAL_STATE_EXCEPTION, it->Remove());
}

/**
 * What is put into the set more than once is in it once: an element is put
 * in beside the ones that are in it already, and a collection that is not
 * there is not one that a set is made of.
 */
TEST(HashSetTest, TestWhatIsPutInMoreThanOnceIsInItOnce)
{
    // A collection that holds the same element ten times over, and nothing
    // twice over, makes a set of two elements.
    AutoPtr<ICollection> source;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_ICollection,
            (IInterface**)&source));
    ASSERT_NE(nullptr, source.Get());
    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(NOERROR, source->Add(BoxInt(1)));
    }
    EXPECT_EQ(NOERROR, source->Add(nullptr));
    EXPECT_EQ(NOERROR, source->Add(nullptr));

    AutoPtr<IHashSet> set;
    EXPECT_EQ(NOERROR, CHashSet::New(source, IID_IHashSet,
            (IInterface**)&set));
    ASSERT_NE(nullptr, set.Get());

    AutoPtr<ISet> asSet = ISet::Probe(set);
    ASSERT_NE(nullptr, asSet.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, asSet->Contains(BoxInt(1), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, asSet->Contains(nullptr, contained));
    EXPECT_TRUE(contained);

    // The elements of the collection are in the set already, so putting
    // them in again is not a change of it.
    Boolean changed = true;
    EXPECT_EQ(NOERROR, asSet->AddAll(source, &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(2, size);

    // A collection that is not there is not one that a set is made of.
    ICollection* noCollection = nullptr;
    AutoPtr<IHashSet> ofNothing;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CHashSet::New(noCollection, IID_IHashSet,
                    (IInterface**)&ofNothing));
}

/**
 * What is kept is what the set is asked to keep, and what is dropped is
 * what it is asked to drop: a set is told about a change of itself only
 * when it is changed.
 */
TEST(HashSetTest, TestTheSetIsToldOfAChangeOfItselfAndOfNothingElse)
{
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);
    ASSERT_NE(nullptr, asSet.Get());

    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(NOERROR, asSet->Add(BoxInt(i)));
    }

    // A collection of what the set holds already is put in without a
    // change of it, and keeping all of it keeps all of the set.
    AutoPtr<ICollection> same;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_ICollection, (IInterface**)&same));
    for (Integer i = 0;  i < 10;  ++i) {
        EXPECT_EQ(NOERROR, same->Add(BoxInt(i)));
    }

    Boolean changed = true;
    EXPECT_EQ(NOERROR, asSet->AddAll(same, &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, asSet->RetainAll(same, &changed));
    EXPECT_FALSE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(10, size);

    // Dropping what the set does not hold drops nothing, and it is not a
    // change of the set either.
    AutoPtr<ICollection> other;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_ICollection, (IInterface**)&other));
    for (Integer i = 100;  i < 110;  ++i) {
        EXPECT_EQ(NOERROR, other->Add(BoxInt(i)));
    }
    EXPECT_EQ(NOERROR, asSet->RemoveAll(other, &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(10, size);

    // A collection the set holds in part is not one it holds in whole.
    Boolean result = true;
    EXPECT_EQ(NOERROR, asSet->ContainsAll(other, result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, other->Add(BoxInt(1)));
    EXPECT_EQ(NOERROR, asSet->ContainsAll(other, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, asSet->ContainsAll(same, result));
    EXPECT_TRUE(result);

    // What is kept is what the set is asked to keep, and the rest of it is
    // dropped.
    AutoPtr<ICollection> keep;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_ICollection, (IInterface**)&keep));
    for (Integer i = 1;  i <= 3;  ++i) {
        EXPECT_EQ(NOERROR, keep->Add(BoxInt(i)));
    }
    EXPECT_EQ(NOERROR, asSet->RetainAll(keep, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(3, size);
    EXPECT_EQ(3, CountByIterating(asSet));
}

/**
 * A set of no elements holds nothing at all: it is asked for an element
 * and it does not have one, and it is emptied and kept without a change.
 */
TEST(HashSetTest, TestNothingIsAnElementOfASetOfNoElements)
{
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);
    ASSERT_NE(nullptr, asSet.Get());

    Boolean contained = true;
    EXPECT_EQ(NOERROR, asSet->Contains(BoxInt(1), contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, asSet->Contains(nullptr, contained));
    EXPECT_FALSE(contained);

    EXPECT_EQ(NOERROR, asSet->Remove(BoxInt(1), &contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, asSet->Remove(nullptr, &contained));
    EXPECT_FALSE(contained);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, asSet->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // Taking the elements of an empty collection out of it, and emptying
    // it, are not changes of it.
    AutoPtr<ICollection> none;
    EXPECT_EQ(NOERROR, CArrayList::New(IID_ICollection, (IInterface**)&none));
    Boolean changed = true;
    EXPECT_EQ(NOERROR, asSet->RemoveAll(none, &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, asSet->Clear());
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(0, size);

    // Two sets of no elements are the same set, and they answer a hash of
    // nothing.
    AutoPtr<IHashSet> other = NewHashSet();
    ASSERT_NE(nullptr, other.Get());
    Boolean equal = false;
    EXPECT_EQ(NOERROR, asSet->Equals(other, equal));
    EXPECT_TRUE(equal);
    EXPECT_EQ(NOERROR, asSet->Equals(nullptr, equal));
    EXPECT_FALSE(equal);

    Long hash = -1, otherHash = -2;
    EXPECT_EQ(NOERROR, asSet->GetHashCode(hash));
    EXPECT_EQ(NOERROR, other->GetHashCode(otherHash));
    EXPECT_EQ(0, hash);
    EXPECT_EQ(hash, otherHash);
}

/**
 * An element is told by what it is and not only by the number of it: the
 * number one is a different element for every one of the types it can be
 * held in.
 */
TEST(HashSetTest, TestAnElementIsToldByItsTypeAndItsNumber)
{
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);
    ASSERT_NE(nullptr, asSet.Get());

    AutoPtr<IInterface> oneInteger = BoxInt(1);
    AutoPtr<IInterface> oneLong = CoreUtils::Box((Long)1);
    AutoPtr<IInterface> oneDouble = CoreUtils::Box((Double)1.0);
    AutoPtr<IInterface> oneString = CoreUtils::Box(String("1"));

    EXPECT_EQ(NOERROR, asSet->Add(oneInteger));
    EXPECT_EQ(NOERROR, asSet->Add(oneLong));
    EXPECT_EQ(NOERROR, asSet->Add(oneDouble));
    EXPECT_EQ(NOERROR, asSet->Add(oneString));

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(4, size);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, asSet->Contains(oneInteger, contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, asSet->Contains(oneLong, contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, asSet->Contains(oneDouble, contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, asSet->Contains(oneString, contained));
    EXPECT_TRUE(contained);

    // The number one of a type that was not put in is not in the set.
    EXPECT_EQ(NOERROR, asSet->Contains(BoxInt(2), contained));
    EXPECT_FALSE(contained);
}

/**
 * An element is found by what it is and not by which one it is: what is
 * equal to an element of the set is that element, and putting it in is not
 * a change of the set.
 */
TEST(HashSetTest, TestAnElementIsFoundByWhatItIsAndNotByWhichOneItIs)
{
    AutoPtr<IHashSet> set = NewHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);
    ASSERT_NE(nullptr, asSet.Get());

    AutoPtr<IInterface> first = BoxInt(7);
    AutoPtr<IInterface> second = BoxInt(7);
    ASSERT_NE(first.Get(), second.Get());

    Boolean modified = false;
    EXPECT_EQ(NOERROR, asSet->Add(first, &modified));
    EXPECT_TRUE(modified);

    // The second one is the same element of the set as the first one, so
    // putting it in is not a change of it.
    EXPECT_EQ(NOERROR, asSet->Add(second, &modified));
    EXPECT_FALSE(modified);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(1, size);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, asSet->Contains(second, contained));
    EXPECT_TRUE(contained);

    // Taking the second one out takes the element out, and the first one
    // is not in the set any more.
    EXPECT_EQ(NOERROR, asSet->Remove(second, &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, asSet->Contains(first, contained));
    EXPECT_FALSE(contained);
}
