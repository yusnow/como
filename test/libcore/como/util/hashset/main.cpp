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

/* Batch 36: value-for-value against Android's java.util.HashSet.
   Oracle: and15/java/util/ - on top of the four files of batches 14
   and 15 (TreeMap / AbstractMap / AbstractSet /
   AbstractCollection) it adds HashSet / HashMap / LinkedHashMap /
   LinkedHashSet; nine classes, package renamed, one javac pass. The
   probe HS36.java gave 1846 rows. Generated by
   /home/xilong/hd8t/tmp/append_hs.py - do not edit by hand. */
#include <cstdlib>
#include <limits>
#include <string.h>
#include <comoobj.h>

namespace {

/** An ECode -> the name java gives it. */
static String NameOf(
    /* [in] */ ECode ec);

/** One op applied to s (Build needs it first, so it is said here). */
static String DoOp(
    /* [in] */ IHashSet* s,
    /* [in] */ const char* op);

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

/** One element out of "1,2,3", or "~" (not there). */
static AutoPtr<IInterface> BoxFromToken(
    /* [in] */ const char* tok)
{
    if (strcmp(tok, "~") == 0) {
        return nullptr;
    }
    return CoreUtils::Box((Integer) atoi(tok));
}

/** A boxed integer written out; "~" when it is not there. */
static String SayBoxed(
    /* [in] */ IInterface* o)
{
    if (o == nullptr) {
        return String("~");
    }
    return SayInt(CoreUtils::Unbox(IInteger::Probe(o)));
}

/**
 * "1,2,3" builds a collection; "~" is the one that is not there
 * (it hands back nullptr, and that is not a failure - asking it to
 * take a collection that is not there is what is being asked).
 */
static ECode ListOf(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<ICollection>& out)
{
    if (strcmp(spec, "~") == 0) {
        out = nullptr;
        return NOERROR;
    }
    AutoPtr<ICollection> c;
    FAIL_RETURN(CArrayList::New(IID_ICollection, (IInterface**)&c));
    if (spec[0] != 0) {
        for (const char* p = spec; ; ) {
            const char* q = strchr(p, ',');
            Integer len = q ? (Integer)(q - p) : (Integer)strlen(p);
            char buf[32];
            if (len >= (Integer)sizeof(buf)) {
                len = (Integer)sizeof(buf) - 1;
            }
            memcpy(buf, p, len);
            buf[len] = 0;
            FAIL_RETURN(c->Add(BoxFromToken(buf)));
            if (!q) {
                break;
            }
            p = q + 1;
        }
    }
    out = c;
    return NOERROR;
}

/** Builds a set from a spec. "" all the way; "!Xxx" means some op
    was refused on the way. */
static String Build(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<IHashSet>& out)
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
            if (tag.Equals(String("new"))) {
                ECode ec = CHashSet::New(IID_IHashSet, (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else if (tag.Equals(String("newc"))) {
                Integer c = tail.IndexOf(',');
                ECode ec;
                if (c < 0) {
                    ec = CHashSet::New((Integer) atoi(tail.string()),
                            IID_IHashSet, (IInterface**)&out);
                } else {
                    String lf = tail.Substring(c + 1);
                    Float f = lf.Equals(String("n")) ?
                            std::numeric_limits<Float>::quiet_NaN() :
                            (Float) atof(lf.string());
                    ec = CHashSet::New((Integer) atoi(tail.Substring(0, c).string()),
                            f, IID_IHashSet, (IInterface**)&out);
                }
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else if (tag.Equals(String("col"))) {
                AutoPtr<ICollection> src;
                ECode ec = ListOf(tail.string(), src);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
                ec = CHashSet::New(ICollection::Probe(src), IID_IHashSet,
                        (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else {
                String r = DoOp(out, one.string());
                if (r.StartsWith(String("!"))) {
                    return r;
                }
            }
        }
        i = end < len ? end + 1 : len;
    }
    return String("");
}

/** One op applied to s. "" went through, "!Xxx" was refused,
    otherwise what it handed back. */
static String DoOp(
    /* [in] */ IHashSet* s,
    /* [in] */ const char* op)
{
    if (s == nullptr) {
        return String("");
    }
    const char* colon = strchr(op, ':');
    String tag = colon ? String(op, (Integer)(colon - op)) : String(op);
    String tail = colon ? String(colon + 1) : String("");
    if (tag.Equals(String("a"))) {
        Boolean changed = false;
        for (const char* p = tail.string(); ; ) {
            const char* q = strchr(p, ',');
            Integer n = q ? (Integer)(q - p) : (Integer)strlen(p);
            char buf[32];
            if (n >= (Integer)sizeof(buf)) {
                n = (Integer)sizeof(buf) - 1;
            }
            memcpy(buf, p, n);
            buf[n] = 0;
            ECode ec = s->Add(BoxFromToken(buf), &changed);
            if (FAILED(ec)) {
                return NameOf(ec);
            }
            if (!q) {
                break;
            }
            p = q + 1;
        }
        return String(changed ? "true" : "false");
    }
    if (tag.Equals(String("rm"))) {
        Boolean changed = false;
        for (const char* p = tail.string(); ; ) {
            const char* q = strchr(p, ',');
            Integer n = q ? (Integer)(q - p) : (Integer)strlen(p);
            char buf[32];
            if (n >= (Integer)sizeof(buf)) {
                n = (Integer)sizeof(buf) - 1;
            }
            memcpy(buf, p, n);
            buf[n] = 0;
            ECode ec = s->Remove(BoxFromToken(buf), &changed);
            if (FAILED(ec)) {
                return NameOf(ec);
            }
            if (!q) {
                break;
            }
            p = q + 1;
        }
        return String(changed ? "true" : "false");
    }
    if (tag.Equals(String("ar")) || tag.Equals(String("rmal")) ||
            tag.Equals(String("ral"))) {
        AutoPtr<ICollection> c;
        ECode ec = ListOf(tail.string(), c);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        Boolean changed = false;
        if (tag.Equals(String("ar"))) {
            ec = s->AddAll(ICollection::Probe(c), &changed);
        } else if (tag.Equals(String("rmal"))) {
            ec = s->RemoveAll(ICollection::Probe(c), &changed);
        } else {
            ec = s->RetainAll(ICollection::Probe(c), &changed);
        }
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(changed ? "true" : "false");
    }
    if (tag.Equals(String("cl"))) {
        ECode ec = s->Clear();
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String("");
    }
    return String("");
}

/** Walks it once, writing every element out as text. */
static String SayWalk(
    /* [in] */ IHashSet* s)
{
    AutoPtr<IIterator> it;
    if (FAILED(s->GetIterator(it))) {
        return String("!IteratorFailure");
    }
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
        out = out + SayBoxed(obj);
    }
    return out;
}

/** Walks toArray once, writing every element out as text. */
static String SayArray(
    /* [in] */ IHashSet* s)
{
    AutoPtr<ICollection> c = ICollection::Probe(s);
    Array<IInterface*>* pHeld = nullptr;
    if (FAILED(c->ToArray(&pHeld))) {
        return String("!ArrayFailure");
    }
    Array<IInterface*> held;
    if (pHeld != nullptr) {
        held = *pHeld;
        delete pHeld;
    }
    String out = String("");
    Integer n = held.GetLength();
    for (Integer i = 0;  i < n;  i++) {
        if (i > 0) {
            out = out + String(",");
        }
        out = out + SayBoxed(held[i]);
    }
    return out;
}

/** The answer to one question about s. */
static String OneAnswer(
    /* [in] */ IHashSet* s,
    /* [in] */ const char* q)
{
    if (s == nullptr) {
        return String("!NoSet");
    }
    const char* colon = strchr(q, ':');
    String tag = colon ? String(q, (Integer)(colon - q)) : String(q);
    String tail = colon ? String(colon + 1) : String("");
    if (tag.Equals(String("str"))) {
        return Object::ToString((IInterface*) s);
    }
    if (tag.Equals(String("size"))) {
        Integer sz;
        if (FAILED(s->GetSize(sz))) {
            return String("!SizeFailure");
        }
        return SayInt(sz);
    }
    if (tag.Equals(String("empty"))) {
        Boolean e;
        if (FAILED(s->IsEmpty(e))) {
            return String("!EmptyFailure");
        }
        return String(e ? "true" : "false");
    }
    if (tag.Equals(String("hash"))) {
        Long h;
        if (FAILED(s->GetHashCode(h))) {
            return String("!HashFailure");
        }
        return SayLong(h);
    }
    if (tag.Equals(String("eqself"))) {
        Boolean same = false;
        ECode ec = s->Equals((IInterface*) s, same);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(same ? "true" : "false");
    }
    if (tag.Equals(String("it"))) {
        return SayWalk(s);
    }
    if (tag.Equals(String("ta"))) {
        return SayArray(s);
    }
    if (tag.Equals(String("has"))) {
        Boolean r = false;
        ECode ec = s->Contains(BoxFromToken(tail.string()), r);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    if (tag.Equals(String("cal"))) {
        AutoPtr<ICollection> c;
        ECode ec = ListOf(tail.string(), c);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        Boolean r = false;
        ec = s->ContainsAll(ICollection::Probe(c), r);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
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
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("!NoSuchElementException");
    }
    if (ec == como::core::E_CLASS_CAST_EXCEPTION) {
        return String("!ClassCastException");
    }
    return String("!OtherFailure");
}

}  // namespace

static const struct { const char* spec; const char* ask; const char* answer; } HS_ROWS[] = {
    { "new", "str", "[]" },
    { "new", "size", "0" },
    { "new", "empty", "true" },
    { "new", "hash", "0" },
    { "new", "it", "" },
    { "new", "ta", "" },
    { "new", "eqself", "true" },
    { "new", "has:0", "false" },
    { "new", "has:1", "false" },
    { "new", "has:2", "false" },
    { "new", "has:3", "false" },
    { "new", "has:4", "false" },
    { "new", "has:5", "false" },
    { "new", "has:9", "false" },
    { "new", "has:16", "false" },
    { "new", "has:17", "false" },
    { "new", "has:-1", "false" },
    { "new", "has:-2", "false" },
    { "new", "has:1000000", "false" },
    { "new", "has:21", "false" },
    { "new", "has:37", "false" },
    { "new", "has:64", "false" },
    { "new", "has:128", "false" },
    { "new", "has:30", "false" },
    { "new", "has:40", "false" },
    { "new", "cal:1,2", "false" },
    { "new", "cal:1,9", "false" },
    { "new", "cal:", "true" },
    { "new", "cal:~", "!NullPointerException" },
    { "new", "cal:1,2,3", "false" },
    { "new", "cal:2,3", "false" },
    { "new", "do:a:1", "true" },
    { "new", "do:a:~", "true" },
    { "new", "do:a:9", "true" },
    { "new", "do:rm:1", "false" },
    { "new", "do:rm:~", "false" },
    { "new", "do:rm:9", "false" },
    { "new", "do:cl", "done" },
    { "new", "do:ar:1,2", "true" },
    { "new", "do:ar:~", "!NullPointerException" },
    { "new", "do:rmal:1", "false" },
    { "new", "do:rmal:~", "!NullPointerException" },
    { "new", "do:ral:1", "false" },
    { "new", "do:ral:~", "!NullPointerException" },
    { "newc:0", "str", "[]" },
    { "newc:0", "size", "0" },
    { "newc:0", "empty", "true" },
    { "newc:0", "hash", "0" },
    { "newc:0", "it", "" },
    { "newc:0", "ta", "" },
    { "newc:0", "eqself", "true" },
    { "newc:0", "has:0", "false" },
    { "newc:0", "has:1", "false" },
    { "newc:0", "has:2", "false" },
    { "newc:0", "has:3", "false" },
    { "newc:0", "has:4", "false" },
    { "newc:0", "has:5", "false" },
    { "newc:0", "has:9", "false" },
    { "newc:0", "has:16", "false" },
    { "newc:0", "has:17", "false" },
    { "newc:0", "has:-1", "false" },
    { "newc:0", "has:-2", "false" },
    { "newc:0", "has:1000000", "false" },
    { "newc:0", "has:21", "false" },
    { "newc:0", "has:37", "false" },
    { "newc:0", "has:64", "false" },
    { "newc:0", "has:128", "false" },
    { "newc:0", "has:30", "false" },
    { "newc:0", "has:40", "false" },
    { "newc:0", "cal:1,2", "false" },
    { "newc:0", "cal:1,9", "false" },
    { "newc:0", "cal:", "true" },
    { "newc:0", "cal:~", "!NullPointerException" },
    { "newc:0", "cal:1,2,3", "false" },
    { "newc:0", "cal:2,3", "false" },
    { "newc:0", "do:a:1", "true" },
    { "newc:0", "do:a:~", "true" },
    { "newc:0", "do:a:9", "true" },
    { "newc:0", "do:rm:1", "false" },
    { "newc:0", "do:rm:~", "false" },
    { "newc:0", "do:rm:9", "false" },
    { "newc:0", "do:cl", "done" },
    { "newc:0", "do:ar:1,2", "true" },
    { "newc:0", "do:ar:~", "!NullPointerException" },
    { "newc:0", "do:rmal:1", "false" },
    { "newc:0", "do:rmal:~", "!NullPointerException" },
    { "newc:0", "do:ral:1", "false" },
    { "newc:0", "do:ral:~", "!NullPointerException" },
    { "newc:1", "str", "[]" },
    { "newc:1", "size", "0" },
    { "newc:1", "empty", "true" },
    { "newc:1", "hash", "0" },
    { "newc:1", "it", "" },
    { "newc:1", "ta", "" },
    { "newc:1", "eqself", "true" },
    { "newc:1", "has:0", "false" },
    { "newc:1", "has:1", "false" },
    { "newc:1", "has:2", "false" },
    { "newc:1", "has:3", "false" },
    { "newc:1", "has:4", "false" },
    { "newc:1", "has:5", "false" },
    { "newc:1", "has:9", "false" },
    { "newc:1", "has:16", "false" },
    { "newc:1", "has:17", "false" },
    { "newc:1", "has:-1", "false" },
    { "newc:1", "has:-2", "false" },
    { "newc:1", "has:1000000", "false" },
    { "newc:1", "has:21", "false" },
    { "newc:1", "has:37", "false" },
    { "newc:1", "has:64", "false" },
    { "newc:1", "has:128", "false" },
    { "newc:1", "has:30", "false" },
    { "newc:1", "has:40", "false" },
    { "newc:1", "cal:1,2", "false" },
    { "newc:1", "cal:1,9", "false" },
    { "newc:1", "cal:", "true" },
    { "newc:1", "cal:~", "!NullPointerException" },
    { "newc:1", "cal:1,2,3", "false" },
    { "newc:1", "cal:2,3", "false" },
    { "newc:1", "do:a:1", "true" },
    { "newc:1", "do:a:~", "true" },
    { "newc:1", "do:a:9", "true" },
    { "newc:1", "do:rm:1", "false" },
    { "newc:1", "do:rm:~", "false" },
    { "newc:1", "do:rm:9", "false" },
    { "newc:1", "do:cl", "done" },
    { "newc:1", "do:ar:1,2", "true" },
    { "newc:1", "do:ar:~", "!NullPointerException" },
    { "newc:1", "do:rmal:1", "false" },
    { "newc:1", "do:rmal:~", "!NullPointerException" },
    { "newc:1", "do:ral:1", "false" },
    { "newc:1", "do:ral:~", "!NullPointerException" },
    { "newc:16", "str", "[]" },
    { "newc:16", "size", "0" },
    { "newc:16", "empty", "true" },
    { "newc:16", "hash", "0" },
    { "newc:16", "it", "" },
    { "newc:16", "ta", "" },
    { "newc:16", "eqself", "true" },
    { "newc:16", "has:0", "false" },
    { "newc:16", "has:1", "false" },
    { "newc:16", "has:2", "false" },
    { "newc:16", "has:3", "false" },
    { "newc:16", "has:4", "false" },
    { "newc:16", "has:5", "false" },
    { "newc:16", "has:9", "false" },
    { "newc:16", "has:16", "false" },
    { "newc:16", "has:17", "false" },
    { "newc:16", "has:-1", "false" },
    { "newc:16", "has:-2", "false" },
    { "newc:16", "has:1000000", "false" },
    { "newc:16", "has:21", "false" },
    { "newc:16", "has:37", "false" },
    { "newc:16", "has:64", "false" },
    { "newc:16", "has:128", "false" },
    { "newc:16", "has:30", "false" },
    { "newc:16", "has:40", "false" },
    { "newc:16", "cal:1,2", "false" },
    { "newc:16", "cal:1,9", "false" },
    { "newc:16", "cal:", "true" },
    { "newc:16", "cal:~", "!NullPointerException" },
    { "newc:16", "cal:1,2,3", "false" },
    { "newc:16", "cal:2,3", "false" },
    { "newc:16", "do:a:1", "true" },
    { "newc:16", "do:a:~", "true" },
    { "newc:16", "do:a:9", "true" },
    { "newc:16", "do:rm:1", "false" },
    { "newc:16", "do:rm:~", "false" },
    { "newc:16", "do:rm:9", "false" },
    { "newc:16", "do:cl", "done" },
    { "newc:16", "do:ar:1,2", "true" },
    { "newc:16", "do:ar:~", "!NullPointerException" },
    { "newc:16", "do:rmal:1", "false" },
    { "newc:16", "do:rmal:~", "!NullPointerException" },
    { "newc:16", "do:ral:1", "false" },
    { "newc:16", "do:ral:~", "!NullPointerException" },
    { "newc:-1", "str", "!IllegalArgumentException" },
    { "newc:-1", "size", "!IllegalArgumentException" },
    { "newc:-1", "empty", "!IllegalArgumentException" },
    { "newc:-1", "hash", "!IllegalArgumentException" },
    { "newc:-1", "it", "!IllegalArgumentException" },
    { "newc:-1", "ta", "!IllegalArgumentException" },
    { "newc:-1", "eqself", "!IllegalArgumentException" },
    { "newc:-1", "has:0", "!IllegalArgumentException" },
    { "newc:-1", "has:1", "!IllegalArgumentException" },
    { "newc:-1", "has:2", "!IllegalArgumentException" },
    { "newc:-1", "has:3", "!IllegalArgumentException" },
    { "newc:-1", "has:4", "!IllegalArgumentException" },
    { "newc:-1", "has:5", "!IllegalArgumentException" },
    { "newc:-1", "has:9", "!IllegalArgumentException" },
    { "newc:-1", "has:16", "!IllegalArgumentException" },
    { "newc:-1", "has:17", "!IllegalArgumentException" },
    { "newc:-1", "has:-1", "!IllegalArgumentException" },
    { "newc:-1", "has:-2", "!IllegalArgumentException" },
    { "newc:-1", "has:1000000", "!IllegalArgumentException" },
    { "newc:-1", "has:21", "!IllegalArgumentException" },
    { "newc:-1", "has:37", "!IllegalArgumentException" },
    { "newc:-1", "has:64", "!IllegalArgumentException" },
    { "newc:-1", "has:128", "!IllegalArgumentException" },
    { "newc:-1", "has:30", "!IllegalArgumentException" },
    { "newc:-1", "has:40", "!IllegalArgumentException" },
    { "newc:-1", "cal:1,2", "!IllegalArgumentException" },
    { "newc:-1", "cal:1,9", "!IllegalArgumentException" },
    { "newc:-1", "cal:", "!IllegalArgumentException" },
    { "newc:-1", "cal:~", "!IllegalArgumentException" },
    { "newc:-1", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:-1", "cal:2,3", "!IllegalArgumentException" },
    { "newc:16,0.75", "str", "[]" },
    { "newc:16,0.75", "size", "0" },
    { "newc:16,0.75", "empty", "true" },
    { "newc:16,0.75", "hash", "0" },
    { "newc:16,0.75", "it", "" },
    { "newc:16,0.75", "ta", "" },
    { "newc:16,0.75", "eqself", "true" },
    { "newc:16,0.75", "has:0", "false" },
    { "newc:16,0.75", "has:1", "false" },
    { "newc:16,0.75", "has:2", "false" },
    { "newc:16,0.75", "has:3", "false" },
    { "newc:16,0.75", "has:4", "false" },
    { "newc:16,0.75", "has:5", "false" },
    { "newc:16,0.75", "has:9", "false" },
    { "newc:16,0.75", "has:16", "false" },
    { "newc:16,0.75", "has:17", "false" },
    { "newc:16,0.75", "has:-1", "false" },
    { "newc:16,0.75", "has:-2", "false" },
    { "newc:16,0.75", "has:1000000", "false" },
    { "newc:16,0.75", "has:21", "false" },
    { "newc:16,0.75", "has:37", "false" },
    { "newc:16,0.75", "has:64", "false" },
    { "newc:16,0.75", "has:128", "false" },
    { "newc:16,0.75", "has:30", "false" },
    { "newc:16,0.75", "has:40", "false" },
    { "newc:16,0.75", "cal:1,2", "false" },
    { "newc:16,0.75", "cal:1,9", "false" },
    { "newc:16,0.75", "cal:", "true" },
    { "newc:16,0.75", "cal:~", "!NullPointerException" },
    { "newc:16,0.75", "cal:1,2,3", "false" },
    { "newc:16,0.75", "cal:2,3", "false" },
    { "newc:16,0.75", "do:a:1", "true" },
    { "newc:16,0.75", "do:a:~", "true" },
    { "newc:16,0.75", "do:a:9", "true" },
    { "newc:16,0.75", "do:rm:1", "false" },
    { "newc:16,0.75", "do:rm:~", "false" },
    { "newc:16,0.75", "do:rm:9", "false" },
    { "newc:16,0.75", "do:cl", "done" },
    { "newc:16,0.75", "do:ar:1,2", "true" },
    { "newc:16,0.75", "do:ar:~", "!NullPointerException" },
    { "newc:16,0.75", "do:rmal:1", "false" },
    { "newc:16,0.75", "do:rmal:~", "!NullPointerException" },
    { "newc:16,0.75", "do:ral:1", "false" },
    { "newc:16,0.75", "do:ral:~", "!NullPointerException" },
    { "newc:16,0", "str", "!IllegalArgumentException" },
    { "newc:16,0", "size", "!IllegalArgumentException" },
    { "newc:16,0", "empty", "!IllegalArgumentException" },
    { "newc:16,0", "hash", "!IllegalArgumentException" },
    { "newc:16,0", "it", "!IllegalArgumentException" },
    { "newc:16,0", "ta", "!IllegalArgumentException" },
    { "newc:16,0", "eqself", "!IllegalArgumentException" },
    { "newc:16,0", "has:0", "!IllegalArgumentException" },
    { "newc:16,0", "has:1", "!IllegalArgumentException" },
    { "newc:16,0", "has:2", "!IllegalArgumentException" },
    { "newc:16,0", "has:3", "!IllegalArgumentException" },
    { "newc:16,0", "has:4", "!IllegalArgumentException" },
    { "newc:16,0", "has:5", "!IllegalArgumentException" },
    { "newc:16,0", "has:9", "!IllegalArgumentException" },
    { "newc:16,0", "has:16", "!IllegalArgumentException" },
    { "newc:16,0", "has:17", "!IllegalArgumentException" },
    { "newc:16,0", "has:-1", "!IllegalArgumentException" },
    { "newc:16,0", "has:-2", "!IllegalArgumentException" },
    { "newc:16,0", "has:1000000", "!IllegalArgumentException" },
    { "newc:16,0", "has:21", "!IllegalArgumentException" },
    { "newc:16,0", "has:37", "!IllegalArgumentException" },
    { "newc:16,0", "has:64", "!IllegalArgumentException" },
    { "newc:16,0", "has:128", "!IllegalArgumentException" },
    { "newc:16,0", "has:30", "!IllegalArgumentException" },
    { "newc:16,0", "has:40", "!IllegalArgumentException" },
    { "newc:16,0", "cal:1,2", "!IllegalArgumentException" },
    { "newc:16,0", "cal:1,9", "!IllegalArgumentException" },
    { "newc:16,0", "cal:", "!IllegalArgumentException" },
    { "newc:16,0", "cal:~", "!IllegalArgumentException" },
    { "newc:16,0", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:16,0", "cal:2,3", "!IllegalArgumentException" },
    { "newc:16,-1", "str", "!IllegalArgumentException" },
    { "newc:16,-1", "size", "!IllegalArgumentException" },
    { "newc:16,-1", "empty", "!IllegalArgumentException" },
    { "newc:16,-1", "hash", "!IllegalArgumentException" },
    { "newc:16,-1", "it", "!IllegalArgumentException" },
    { "newc:16,-1", "ta", "!IllegalArgumentException" },
    { "newc:16,-1", "eqself", "!IllegalArgumentException" },
    { "newc:16,-1", "has:0", "!IllegalArgumentException" },
    { "newc:16,-1", "has:1", "!IllegalArgumentException" },
    { "newc:16,-1", "has:2", "!IllegalArgumentException" },
    { "newc:16,-1", "has:3", "!IllegalArgumentException" },
    { "newc:16,-1", "has:4", "!IllegalArgumentException" },
    { "newc:16,-1", "has:5", "!IllegalArgumentException" },
    { "newc:16,-1", "has:9", "!IllegalArgumentException" },
    { "newc:16,-1", "has:16", "!IllegalArgumentException" },
    { "newc:16,-1", "has:17", "!IllegalArgumentException" },
    { "newc:16,-1", "has:-1", "!IllegalArgumentException" },
    { "newc:16,-1", "has:-2", "!IllegalArgumentException" },
    { "newc:16,-1", "has:1000000", "!IllegalArgumentException" },
    { "newc:16,-1", "has:21", "!IllegalArgumentException" },
    { "newc:16,-1", "has:37", "!IllegalArgumentException" },
    { "newc:16,-1", "has:64", "!IllegalArgumentException" },
    { "newc:16,-1", "has:128", "!IllegalArgumentException" },
    { "newc:16,-1", "has:30", "!IllegalArgumentException" },
    { "newc:16,-1", "has:40", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:1,2", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:1,9", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:~", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:16,-1", "cal:2,3", "!IllegalArgumentException" },
    { "newc:16,n", "str", "!IllegalArgumentException" },
    { "newc:16,n", "size", "!IllegalArgumentException" },
    { "newc:16,n", "empty", "!IllegalArgumentException" },
    { "newc:16,n", "hash", "!IllegalArgumentException" },
    { "newc:16,n", "it", "!IllegalArgumentException" },
    { "newc:16,n", "ta", "!IllegalArgumentException" },
    { "newc:16,n", "eqself", "!IllegalArgumentException" },
    { "newc:16,n", "has:0", "!IllegalArgumentException" },
    { "newc:16,n", "has:1", "!IllegalArgumentException" },
    { "newc:16,n", "has:2", "!IllegalArgumentException" },
    { "newc:16,n", "has:3", "!IllegalArgumentException" },
    { "newc:16,n", "has:4", "!IllegalArgumentException" },
    { "newc:16,n", "has:5", "!IllegalArgumentException" },
    { "newc:16,n", "has:9", "!IllegalArgumentException" },
    { "newc:16,n", "has:16", "!IllegalArgumentException" },
    { "newc:16,n", "has:17", "!IllegalArgumentException" },
    { "newc:16,n", "has:-1", "!IllegalArgumentException" },
    { "newc:16,n", "has:-2", "!IllegalArgumentException" },
    { "newc:16,n", "has:1000000", "!IllegalArgumentException" },
    { "newc:16,n", "has:21", "!IllegalArgumentException" },
    { "newc:16,n", "has:37", "!IllegalArgumentException" },
    { "newc:16,n", "has:64", "!IllegalArgumentException" },
    { "newc:16,n", "has:128", "!IllegalArgumentException" },
    { "newc:16,n", "has:30", "!IllegalArgumentException" },
    { "newc:16,n", "has:40", "!IllegalArgumentException" },
    { "newc:16,n", "cal:1,2", "!IllegalArgumentException" },
    { "newc:16,n", "cal:1,9", "!IllegalArgumentException" },
    { "newc:16,n", "cal:", "!IllegalArgumentException" },
    { "newc:16,n", "cal:~", "!IllegalArgumentException" },
    { "newc:16,n", "cal:1,2,3", "!IllegalArgumentException" },
    { "newc:16,n", "cal:2,3", "!IllegalArgumentException" },
    { "newc:16,2", "str", "[]" },
    { "newc:16,2", "size", "0" },
    { "newc:16,2", "empty", "true" },
    { "newc:16,2", "hash", "0" },
    { "newc:16,2", "it", "" },
    { "newc:16,2", "ta", "" },
    { "newc:16,2", "eqself", "true" },
    { "newc:16,2", "has:0", "false" },
    { "newc:16,2", "has:1", "false" },
    { "newc:16,2", "has:2", "false" },
    { "newc:16,2", "has:3", "false" },
    { "newc:16,2", "has:4", "false" },
    { "newc:16,2", "has:5", "false" },
    { "newc:16,2", "has:9", "false" },
    { "newc:16,2", "has:16", "false" },
    { "newc:16,2", "has:17", "false" },
    { "newc:16,2", "has:-1", "false" },
    { "newc:16,2", "has:-2", "false" },
    { "newc:16,2", "has:1000000", "false" },
    { "newc:16,2", "has:21", "false" },
    { "newc:16,2", "has:37", "false" },
    { "newc:16,2", "has:64", "false" },
    { "newc:16,2", "has:128", "false" },
    { "newc:16,2", "has:30", "false" },
    { "newc:16,2", "has:40", "false" },
    { "newc:16,2", "cal:1,2", "false" },
    { "newc:16,2", "cal:1,9", "false" },
    { "newc:16,2", "cal:", "true" },
    { "newc:16,2", "cal:~", "!NullPointerException" },
    { "newc:16,2", "cal:1,2,3", "false" },
    { "newc:16,2", "cal:2,3", "false" },
    { "newc:16,2", "do:a:1", "true" },
    { "newc:16,2", "do:a:~", "true" },
    { "newc:16,2", "do:a:9", "true" },
    { "newc:16,2", "do:rm:1", "false" },
    { "newc:16,2", "do:rm:~", "false" },
    { "newc:16,2", "do:rm:9", "false" },
    { "newc:16,2", "do:cl", "done" },
    { "newc:16,2", "do:ar:1,2", "true" },
    { "newc:16,2", "do:ar:~", "!NullPointerException" },
    { "newc:16,2", "do:rmal:1", "false" },
    { "newc:16,2", "do:rmal:~", "!NullPointerException" },
    { "newc:16,2", "do:ral:1", "false" },
    { "newc:16,2", "do:ral:~", "!NullPointerException" },
    { "col:1,2,3", "str", "[1, 2, 3]" },
    { "col:1,2,3", "size", "3" },
    { "col:1,2,3", "empty", "false" },
    { "col:1,2,3", "hash", "6" },
    { "col:1,2,3", "it", "1,2,3" },
    { "col:1,2,3", "ta", "1,2,3" },
    { "col:1,2,3", "eqself", "true" },
    { "col:1,2,3", "has:0", "false" },
    { "col:1,2,3", "has:1", "true" },
    { "col:1,2,3", "has:2", "true" },
    { "col:1,2,3", "has:3", "true" },
    { "col:1,2,3", "has:4", "false" },
    { "col:1,2,3", "has:5", "false" },
    { "col:1,2,3", "has:9", "false" },
    { "col:1,2,3", "has:16", "false" },
    { "col:1,2,3", "has:17", "false" },
    { "col:1,2,3", "has:-1", "false" },
    { "col:1,2,3", "has:-2", "false" },
    { "col:1,2,3", "has:1000000", "false" },
    { "col:1,2,3", "has:21", "false" },
    { "col:1,2,3", "has:37", "false" },
    { "col:1,2,3", "has:64", "false" },
    { "col:1,2,3", "has:128", "false" },
    { "col:1,2,3", "has:30", "false" },
    { "col:1,2,3", "has:40", "false" },
    { "col:1,2,3", "cal:1,2", "true" },
    { "col:1,2,3", "cal:1,9", "false" },
    { "col:1,2,3", "cal:", "true" },
    { "col:1,2,3", "cal:~", "!NullPointerException" },
    { "col:1,2,3", "cal:1,2,3", "true" },
    { "col:1,2,3", "cal:2,3", "true" },
    { "col:1,2,3", "do:a:1", "false" },
    { "col:1,2,3", "do:a:~", "true" },
    { "col:1,2,3", "do:a:9", "true" },
    { "col:1,2,3", "do:rm:1", "true" },
    { "col:1,2,3", "do:rm:~", "false" },
    { "col:1,2,3", "do:rm:9", "false" },
    { "col:1,2,3", "do:cl", "done" },
    { "col:1,2,3", "do:ar:1,2", "false" },
    { "col:1,2,3", "do:ar:~", "!NullPointerException" },
    { "col:1,2,3", "do:rmal:1", "true" },
    { "col:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "col:1,2,3", "do:ral:1", "true" },
    { "col:1,2,3", "do:ral:~", "!NullPointerException" },
    { "col:", "str", "[]" },
    { "col:", "size", "0" },
    { "col:", "empty", "true" },
    { "col:", "hash", "0" },
    { "col:", "it", "" },
    { "col:", "ta", "" },
    { "col:", "eqself", "true" },
    { "col:", "has:0", "false" },
    { "col:", "has:1", "false" },
    { "col:", "has:2", "false" },
    { "col:", "has:3", "false" },
    { "col:", "has:4", "false" },
    { "col:", "has:5", "false" },
    { "col:", "has:9", "false" },
    { "col:", "has:16", "false" },
    { "col:", "has:17", "false" },
    { "col:", "has:-1", "false" },
    { "col:", "has:-2", "false" },
    { "col:", "has:1000000", "false" },
    { "col:", "has:21", "false" },
    { "col:", "has:37", "false" },
    { "col:", "has:64", "false" },
    { "col:", "has:128", "false" },
    { "col:", "has:30", "false" },
    { "col:", "has:40", "false" },
    { "col:", "cal:1,2", "false" },
    { "col:", "cal:1,9", "false" },
    { "col:", "cal:", "true" },
    { "col:", "cal:~", "!NullPointerException" },
    { "col:", "cal:1,2,3", "false" },
    { "col:", "cal:2,3", "false" },
    { "col:", "do:a:1", "true" },
    { "col:", "do:a:~", "true" },
    { "col:", "do:a:9", "true" },
    { "col:", "do:rm:1", "false" },
    { "col:", "do:rm:~", "false" },
    { "col:", "do:rm:9", "false" },
    { "col:", "do:cl", "done" },
    { "col:", "do:ar:1,2", "true" },
    { "col:", "do:ar:~", "!NullPointerException" },
    { "col:", "do:rmal:1", "false" },
    { "col:", "do:rmal:~", "!NullPointerException" },
    { "col:", "do:ral:1", "false" },
    { "col:", "do:ral:~", "!NullPointerException" },
    { "col:~", "str", "!NullPointerException" },
    { "col:~", "size", "!NullPointerException" },
    { "col:~", "empty", "!NullPointerException" },
    { "col:~", "hash", "!NullPointerException" },
    { "col:~", "it", "!NullPointerException" },
    { "col:~", "ta", "!NullPointerException" },
    { "col:~", "eqself", "!NullPointerException" },
    { "col:~", "has:0", "!NullPointerException" },
    { "col:~", "has:1", "!NullPointerException" },
    { "col:~", "has:2", "!NullPointerException" },
    { "col:~", "has:3", "!NullPointerException" },
    { "col:~", "has:4", "!NullPointerException" },
    { "col:~", "has:5", "!NullPointerException" },
    { "col:~", "has:9", "!NullPointerException" },
    { "col:~", "has:16", "!NullPointerException" },
    { "col:~", "has:17", "!NullPointerException" },
    { "col:~", "has:-1", "!NullPointerException" },
    { "col:~", "has:-2", "!NullPointerException" },
    { "col:~", "has:1000000", "!NullPointerException" },
    { "col:~", "has:21", "!NullPointerException" },
    { "col:~", "has:37", "!NullPointerException" },
    { "col:~", "has:64", "!NullPointerException" },
    { "col:~", "has:128", "!NullPointerException" },
    { "col:~", "has:30", "!NullPointerException" },
    { "col:~", "has:40", "!NullPointerException" },
    { "col:~", "cal:1,2", "!NullPointerException" },
    { "col:~", "cal:1,9", "!NullPointerException" },
    { "col:~", "cal:", "!NullPointerException" },
    { "col:~", "cal:~", "!NullPointerException" },
    { "col:~", "cal:1,2,3", "!NullPointerException" },
    { "col:~", "cal:2,3", "!NullPointerException" },
    { "col:1,1,2", "str", "[1, 2]" },
    { "col:1,1,2", "size", "2" },
    { "col:1,1,2", "empty", "false" },
    { "col:1,1,2", "hash", "3" },
    { "col:1,1,2", "it", "1,2" },
    { "col:1,1,2", "ta", "1,2" },
    { "col:1,1,2", "eqself", "true" },
    { "col:1,1,2", "has:0", "false" },
    { "col:1,1,2", "has:1", "true" },
    { "col:1,1,2", "has:2", "true" },
    { "col:1,1,2", "has:3", "false" },
    { "col:1,1,2", "has:4", "false" },
    { "col:1,1,2", "has:5", "false" },
    { "col:1,1,2", "has:9", "false" },
    { "col:1,1,2", "has:16", "false" },
    { "col:1,1,2", "has:17", "false" },
    { "col:1,1,2", "has:-1", "false" },
    { "col:1,1,2", "has:-2", "false" },
    { "col:1,1,2", "has:1000000", "false" },
    { "col:1,1,2", "has:21", "false" },
    { "col:1,1,2", "has:37", "false" },
    { "col:1,1,2", "has:64", "false" },
    { "col:1,1,2", "has:128", "false" },
    { "col:1,1,2", "has:30", "false" },
    { "col:1,1,2", "has:40", "false" },
    { "col:1,1,2", "cal:1,2", "true" },
    { "col:1,1,2", "cal:1,9", "false" },
    { "col:1,1,2", "cal:", "true" },
    { "col:1,1,2", "cal:~", "!NullPointerException" },
    { "col:1,1,2", "cal:1,2,3", "false" },
    { "col:1,1,2", "cal:2,3", "false" },
    { "col:1,1,2", "do:a:1", "false" },
    { "col:1,1,2", "do:a:~", "true" },
    { "col:1,1,2", "do:a:9", "true" },
    { "col:1,1,2", "do:rm:1", "true" },
    { "col:1,1,2", "do:rm:~", "false" },
    { "col:1,1,2", "do:rm:9", "false" },
    { "col:1,1,2", "do:cl", "done" },
    { "col:1,1,2", "do:ar:1,2", "false" },
    { "col:1,1,2", "do:ar:~", "!NullPointerException" },
    { "col:1,1,2", "do:rmal:1", "true" },
    { "col:1,1,2", "do:rmal:~", "!NullPointerException" },
    { "col:1,1,2", "do:ral:1", "true" },
    { "col:1,1,2", "do:ral:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "str", "[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17]" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "size", "17" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "empty", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "hash", "153" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "it", "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "ta", "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "eqself", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:0", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:1", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:2", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:3", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:4", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:5", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:9", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:16", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:17", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:-1", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:-2", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:1000000", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:21", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:37", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:64", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:128", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:30", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "has:40", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "cal:1,2", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "cal:1,9", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "cal:", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "cal:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "cal:1,2,3", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "cal:2,3", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:a:1", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:a:~", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:a:9", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:rm:1", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:rm:~", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:rm:9", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:cl", "done" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:ar:1,2", "false" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:ar:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:rmal:1", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:rmal:~", "!NullPointerException" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:ral:1", "true" },
    { "col:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17", "do:ral:~", "!NullPointerException" },
    { "new;a:1", "str", "[1]" },
    { "new;a:1", "size", "1" },
    { "new;a:1", "empty", "false" },
    { "new;a:1", "hash", "1" },
    { "new;a:1", "it", "1" },
    { "new;a:1", "ta", "1" },
    { "new;a:1", "eqself", "true" },
    { "new;a:1", "has:0", "false" },
    { "new;a:1", "has:1", "true" },
    { "new;a:1", "has:2", "false" },
    { "new;a:1", "has:3", "false" },
    { "new;a:1", "has:4", "false" },
    { "new;a:1", "has:5", "false" },
    { "new;a:1", "has:9", "false" },
    { "new;a:1", "has:16", "false" },
    { "new;a:1", "has:17", "false" },
    { "new;a:1", "has:-1", "false" },
    { "new;a:1", "has:-2", "false" },
    { "new;a:1", "has:1000000", "false" },
    { "new;a:1", "has:21", "false" },
    { "new;a:1", "has:37", "false" },
    { "new;a:1", "has:64", "false" },
    { "new;a:1", "has:128", "false" },
    { "new;a:1", "has:30", "false" },
    { "new;a:1", "has:40", "false" },
    { "new;a:1", "cal:1,2", "false" },
    { "new;a:1", "cal:1,9", "false" },
    { "new;a:1", "cal:", "true" },
    { "new;a:1", "cal:~", "!NullPointerException" },
    { "new;a:1", "cal:1,2,3", "false" },
    { "new;a:1", "cal:2,3", "false" },
    { "new;a:1", "do:a:1", "false" },
    { "new;a:1", "do:a:~", "true" },
    { "new;a:1", "do:a:9", "true" },
    { "new;a:1", "do:rm:1", "true" },
    { "new;a:1", "do:rm:~", "false" },
    { "new;a:1", "do:rm:9", "false" },
    { "new;a:1", "do:cl", "done" },
    { "new;a:1", "do:ar:1,2", "true" },
    { "new;a:1", "do:ar:~", "!NullPointerException" },
    { "new;a:1", "do:rmal:1", "true" },
    { "new;a:1", "do:rmal:~", "!NullPointerException" },
    { "new;a:1", "do:ral:1", "false" },
    { "new;a:1", "do:ral:~", "!NullPointerException" },
    { "new;a:1;a:1", "str", "[1]" },
    { "new;a:1;a:1", "size", "1" },
    { "new;a:1;a:1", "empty", "false" },
    { "new;a:1;a:1", "hash", "1" },
    { "new;a:1;a:1", "it", "1" },
    { "new;a:1;a:1", "ta", "1" },
    { "new;a:1;a:1", "eqself", "true" },
    { "new;a:1;a:1", "has:0", "false" },
    { "new;a:1;a:1", "has:1", "true" },
    { "new;a:1;a:1", "has:2", "false" },
    { "new;a:1;a:1", "has:3", "false" },
    { "new;a:1;a:1", "has:4", "false" },
    { "new;a:1;a:1", "has:5", "false" },
    { "new;a:1;a:1", "has:9", "false" },
    { "new;a:1;a:1", "has:16", "false" },
    { "new;a:1;a:1", "has:17", "false" },
    { "new;a:1;a:1", "has:-1", "false" },
    { "new;a:1;a:1", "has:-2", "false" },
    { "new;a:1;a:1", "has:1000000", "false" },
    { "new;a:1;a:1", "has:21", "false" },
    { "new;a:1;a:1", "has:37", "false" },
    { "new;a:1;a:1", "has:64", "false" },
    { "new;a:1;a:1", "has:128", "false" },
    { "new;a:1;a:1", "has:30", "false" },
    { "new;a:1;a:1", "has:40", "false" },
    { "new;a:1;a:1", "cal:1,2", "false" },
    { "new;a:1;a:1", "cal:1,9", "false" },
    { "new;a:1;a:1", "cal:", "true" },
    { "new;a:1;a:1", "cal:~", "!NullPointerException" },
    { "new;a:1;a:1", "cal:1,2,3", "false" },
    { "new;a:1;a:1", "cal:2,3", "false" },
    { "new;a:1;a:1", "do:a:1", "false" },
    { "new;a:1;a:1", "do:a:~", "true" },
    { "new;a:1;a:1", "do:a:9", "true" },
    { "new;a:1;a:1", "do:rm:1", "true" },
    { "new;a:1;a:1", "do:rm:~", "false" },
    { "new;a:1;a:1", "do:rm:9", "false" },
    { "new;a:1;a:1", "do:cl", "done" },
    { "new;a:1;a:1", "do:ar:1,2", "true" },
    { "new;a:1;a:1", "do:ar:~", "!NullPointerException" },
    { "new;a:1;a:1", "do:rmal:1", "true" },
    { "new;a:1;a:1", "do:rmal:~", "!NullPointerException" },
    { "new;a:1;a:1", "do:ral:1", "false" },
    { "new;a:1;a:1", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3", "str", "[1, 2, 3]" },
    { "new;a:1,2,3", "size", "3" },
    { "new;a:1,2,3", "empty", "false" },
    { "new;a:1,2,3", "hash", "6" },
    { "new;a:1,2,3", "it", "1,2,3" },
    { "new;a:1,2,3", "ta", "1,2,3" },
    { "new;a:1,2,3", "eqself", "true" },
    { "new;a:1,2,3", "has:0", "false" },
    { "new;a:1,2,3", "has:1", "true" },
    { "new;a:1,2,3", "has:2", "true" },
    { "new;a:1,2,3", "has:3", "true" },
    { "new;a:1,2,3", "has:4", "false" },
    { "new;a:1,2,3", "has:5", "false" },
    { "new;a:1,2,3", "has:9", "false" },
    { "new;a:1,2,3", "has:16", "false" },
    { "new;a:1,2,3", "has:17", "false" },
    { "new;a:1,2,3", "has:-1", "false" },
    { "new;a:1,2,3", "has:-2", "false" },
    { "new;a:1,2,3", "has:1000000", "false" },
    { "new;a:1,2,3", "has:21", "false" },
    { "new;a:1,2,3", "has:37", "false" },
    { "new;a:1,2,3", "has:64", "false" },
    { "new;a:1,2,3", "has:128", "false" },
    { "new;a:1,2,3", "has:30", "false" },
    { "new;a:1,2,3", "has:40", "false" },
    { "new;a:1,2,3", "cal:1,2", "true" },
    { "new;a:1,2,3", "cal:1,9", "false" },
    { "new;a:1,2,3", "cal:", "true" },
    { "new;a:1,2,3", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3", "cal:1,2,3", "true" },
    { "new;a:1,2,3", "cal:2,3", "true" },
    { "new;a:1,2,3", "do:a:1", "false" },
    { "new;a:1,2,3", "do:a:~", "true" },
    { "new;a:1,2,3", "do:a:9", "true" },
    { "new;a:1,2,3", "do:rm:1", "true" },
    { "new;a:1,2,3", "do:rm:~", "false" },
    { "new;a:1,2,3", "do:rm:9", "false" },
    { "new;a:1,2,3", "do:cl", "done" },
    { "new;a:1,2,3", "do:ar:1,2", "false" },
    { "new;a:1,2,3", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3", "do:rmal:1", "true" },
    { "new;a:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3", "do:ral:1", "true" },
    { "new;a:1,2,3", "do:ral:~", "!NullPointerException" },
    { "new;a:3,1,2", "str", "[1, 2, 3]" },
    { "new;a:3,1,2", "size", "3" },
    { "new;a:3,1,2", "empty", "false" },
    { "new;a:3,1,2", "hash", "6" },
    { "new;a:3,1,2", "it", "1,2,3" },
    { "new;a:3,1,2", "ta", "1,2,3" },
    { "new;a:3,1,2", "eqself", "true" },
    { "new;a:3,1,2", "has:0", "false" },
    { "new;a:3,1,2", "has:1", "true" },
    { "new;a:3,1,2", "has:2", "true" },
    { "new;a:3,1,2", "has:3", "true" },
    { "new;a:3,1,2", "has:4", "false" },
    { "new;a:3,1,2", "has:5", "false" },
    { "new;a:3,1,2", "has:9", "false" },
    { "new;a:3,1,2", "has:16", "false" },
    { "new;a:3,1,2", "has:17", "false" },
    { "new;a:3,1,2", "has:-1", "false" },
    { "new;a:3,1,2", "has:-2", "false" },
    { "new;a:3,1,2", "has:1000000", "false" },
    { "new;a:3,1,2", "has:21", "false" },
    { "new;a:3,1,2", "has:37", "false" },
    { "new;a:3,1,2", "has:64", "false" },
    { "new;a:3,1,2", "has:128", "false" },
    { "new;a:3,1,2", "has:30", "false" },
    { "new;a:3,1,2", "has:40", "false" },
    { "new;a:3,1,2", "cal:1,2", "true" },
    { "new;a:3,1,2", "cal:1,9", "false" },
    { "new;a:3,1,2", "cal:", "true" },
    { "new;a:3,1,2", "cal:~", "!NullPointerException" },
    { "new;a:3,1,2", "cal:1,2,3", "true" },
    { "new;a:3,1,2", "cal:2,3", "true" },
    { "new;a:3,1,2", "do:a:1", "false" },
    { "new;a:3,1,2", "do:a:~", "true" },
    { "new;a:3,1,2", "do:a:9", "true" },
    { "new;a:3,1,2", "do:rm:1", "true" },
    { "new;a:3,1,2", "do:rm:~", "false" },
    { "new;a:3,1,2", "do:rm:9", "false" },
    { "new;a:3,1,2", "do:cl", "done" },
    { "new;a:3,1,2", "do:ar:1,2", "false" },
    { "new;a:3,1,2", "do:ar:~", "!NullPointerException" },
    { "new;a:3,1,2", "do:rmal:1", "true" },
    { "new;a:3,1,2", "do:rmal:~", "!NullPointerException" },
    { "new;a:3,1,2", "do:ral:1", "true" },
    { "new;a:3,1,2", "do:ral:~", "!NullPointerException" },
    { "new;a:~", "str", "[null]" },
    { "new;a:~", "size", "1" },
    { "new;a:~", "empty", "false" },
    { "new;a:~", "hash", "0" },
    { "new;a:~", "it", "~" },
    { "new;a:~", "ta", "~" },
    { "new;a:~", "eqself", "true" },
    { "new;a:~", "has:0", "false" },
    { "new;a:~", "has:1", "false" },
    { "new;a:~", "has:2", "false" },
    { "new;a:~", "has:3", "false" },
    { "new;a:~", "has:4", "false" },
    { "new;a:~", "has:5", "false" },
    { "new;a:~", "has:9", "false" },
    { "new;a:~", "has:16", "false" },
    { "new;a:~", "has:17", "false" },
    { "new;a:~", "has:-1", "false" },
    { "new;a:~", "has:-2", "false" },
    { "new;a:~", "has:1000000", "false" },
    { "new;a:~", "has:21", "false" },
    { "new;a:~", "has:37", "false" },
    { "new;a:~", "has:64", "false" },
    { "new;a:~", "has:128", "false" },
    { "new;a:~", "has:30", "false" },
    { "new;a:~", "has:40", "false" },
    { "new;a:~", "cal:1,2", "false" },
    { "new;a:~", "cal:1,9", "false" },
    { "new;a:~", "cal:", "true" },
    { "new;a:~", "cal:~", "!NullPointerException" },
    { "new;a:~", "cal:1,2,3", "false" },
    { "new;a:~", "cal:2,3", "false" },
    { "new;a:~", "do:a:1", "true" },
    { "new;a:~", "do:a:~", "false" },
    { "new;a:~", "do:a:9", "true" },
    { "new;a:~", "do:rm:1", "false" },
    { "new;a:~", "do:rm:~", "true" },
    { "new;a:~", "do:rm:9", "false" },
    { "new;a:~", "do:cl", "done" },
    { "new;a:~", "do:ar:1,2", "true" },
    { "new;a:~", "do:ar:~", "!NullPointerException" },
    { "new;a:~", "do:rmal:1", "false" },
    { "new;a:~", "do:rmal:~", "!NullPointerException" },
    { "new;a:~", "do:ral:1", "true" },
    { "new;a:~", "do:ral:~", "!NullPointerException" },
    { "new;a:1;a:~", "str", "[null, 1]" },
    { "new;a:1;a:~", "size", "2" },
    { "new;a:1;a:~", "empty", "false" },
    { "new;a:1;a:~", "hash", "1" },
    { "new;a:1;a:~", "it", "~,1" },
    { "new;a:1;a:~", "ta", "~,1" },
    { "new;a:1;a:~", "eqself", "true" },
    { "new;a:1;a:~", "has:0", "false" },
    { "new;a:1;a:~", "has:1", "true" },
    { "new;a:1;a:~", "has:2", "false" },
    { "new;a:1;a:~", "has:3", "false" },
    { "new;a:1;a:~", "has:4", "false" },
    { "new;a:1;a:~", "has:5", "false" },
    { "new;a:1;a:~", "has:9", "false" },
    { "new;a:1;a:~", "has:16", "false" },
    { "new;a:1;a:~", "has:17", "false" },
    { "new;a:1;a:~", "has:-1", "false" },
    { "new;a:1;a:~", "has:-2", "false" },
    { "new;a:1;a:~", "has:1000000", "false" },
    { "new;a:1;a:~", "has:21", "false" },
    { "new;a:1;a:~", "has:37", "false" },
    { "new;a:1;a:~", "has:64", "false" },
    { "new;a:1;a:~", "has:128", "false" },
    { "new;a:1;a:~", "has:30", "false" },
    { "new;a:1;a:~", "has:40", "false" },
    { "new;a:1;a:~", "cal:1,2", "false" },
    { "new;a:1;a:~", "cal:1,9", "false" },
    { "new;a:1;a:~", "cal:", "true" },
    { "new;a:1;a:~", "cal:~", "!NullPointerException" },
    { "new;a:1;a:~", "cal:1,2,3", "false" },
    { "new;a:1;a:~", "cal:2,3", "false" },
    { "new;a:1;a:~", "do:a:1", "false" },
    { "new;a:1;a:~", "do:a:~", "false" },
    { "new;a:1;a:~", "do:a:9", "true" },
    { "new;a:1;a:~", "do:rm:1", "true" },
    { "new;a:1;a:~", "do:rm:~", "true" },
    { "new;a:1;a:~", "do:rm:9", "false" },
    { "new;a:1;a:~", "do:cl", "done" },
    { "new;a:1;a:~", "do:ar:1,2", "true" },
    { "new;a:1;a:~", "do:ar:~", "!NullPointerException" },
    { "new;a:1;a:~", "do:rmal:1", "true" },
    { "new;a:1;a:~", "do:rmal:~", "!NullPointerException" },
    { "new;a:1;a:~", "do:ral:1", "true" },
    { "new;a:1;a:~", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:2", "str", "[1, 3]" },
    { "new;a:1,2,3;rm:2", "size", "2" },
    { "new;a:1,2,3;rm:2", "empty", "false" },
    { "new;a:1,2,3;rm:2", "hash", "4" },
    { "new;a:1,2,3;rm:2", "it", "1,3" },
    { "new;a:1,2,3;rm:2", "ta", "1,3" },
    { "new;a:1,2,3;rm:2", "eqself", "true" },
    { "new;a:1,2,3;rm:2", "has:0", "false" },
    { "new;a:1,2,3;rm:2", "has:1", "true" },
    { "new;a:1,2,3;rm:2", "has:2", "false" },
    { "new;a:1,2,3;rm:2", "has:3", "true" },
    { "new;a:1,2,3;rm:2", "has:4", "false" },
    { "new;a:1,2,3;rm:2", "has:5", "false" },
    { "new;a:1,2,3;rm:2", "has:9", "false" },
    { "new;a:1,2,3;rm:2", "has:16", "false" },
    { "new;a:1,2,3;rm:2", "has:17", "false" },
    { "new;a:1,2,3;rm:2", "has:-1", "false" },
    { "new;a:1,2,3;rm:2", "has:-2", "false" },
    { "new;a:1,2,3;rm:2", "has:1000000", "false" },
    { "new;a:1,2,3;rm:2", "has:21", "false" },
    { "new;a:1,2,3;rm:2", "has:37", "false" },
    { "new;a:1,2,3;rm:2", "has:64", "false" },
    { "new;a:1,2,3;rm:2", "has:128", "false" },
    { "new;a:1,2,3;rm:2", "has:30", "false" },
    { "new;a:1,2,3;rm:2", "has:40", "false" },
    { "new;a:1,2,3;rm:2", "cal:1,2", "false" },
    { "new;a:1,2,3;rm:2", "cal:1,9", "false" },
    { "new;a:1,2,3;rm:2", "cal:", "true" },
    { "new;a:1,2,3;rm:2", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:2", "cal:1,2,3", "false" },
    { "new;a:1,2,3;rm:2", "cal:2,3", "false" },
    { "new;a:1,2,3;rm:2", "do:a:1", "false" },
    { "new;a:1,2,3;rm:2", "do:a:~", "true" },
    { "new;a:1,2,3;rm:2", "do:a:9", "true" },
    { "new;a:1,2,3;rm:2", "do:rm:1", "true" },
    { "new;a:1,2,3;rm:2", "do:rm:~", "false" },
    { "new;a:1,2,3;rm:2", "do:rm:9", "false" },
    { "new;a:1,2,3;rm:2", "do:cl", "done" },
    { "new;a:1,2,3;rm:2", "do:ar:1,2", "true" },
    { "new;a:1,2,3;rm:2", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:2", "do:rmal:1", "true" },
    { "new;a:1,2,3;rm:2", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:2", "do:ral:1", "true" },
    { "new;a:1,2,3;rm:2", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:9", "str", "[1, 2, 3]" },
    { "new;a:1,2,3;rm:9", "size", "3" },
    { "new;a:1,2,3;rm:9", "empty", "false" },
    { "new;a:1,2,3;rm:9", "hash", "6" },
    { "new;a:1,2,3;rm:9", "it", "1,2,3" },
    { "new;a:1,2,3;rm:9", "ta", "1,2,3" },
    { "new;a:1,2,3;rm:9", "eqself", "true" },
    { "new;a:1,2,3;rm:9", "has:0", "false" },
    { "new;a:1,2,3;rm:9", "has:1", "true" },
    { "new;a:1,2,3;rm:9", "has:2", "true" },
    { "new;a:1,2,3;rm:9", "has:3", "true" },
    { "new;a:1,2,3;rm:9", "has:4", "false" },
    { "new;a:1,2,3;rm:9", "has:5", "false" },
    { "new;a:1,2,3;rm:9", "has:9", "false" },
    { "new;a:1,2,3;rm:9", "has:16", "false" },
    { "new;a:1,2,3;rm:9", "has:17", "false" },
    { "new;a:1,2,3;rm:9", "has:-1", "false" },
    { "new;a:1,2,3;rm:9", "has:-2", "false" },
    { "new;a:1,2,3;rm:9", "has:1000000", "false" },
    { "new;a:1,2,3;rm:9", "has:21", "false" },
    { "new;a:1,2,3;rm:9", "has:37", "false" },
    { "new;a:1,2,3;rm:9", "has:64", "false" },
    { "new;a:1,2,3;rm:9", "has:128", "false" },
    { "new;a:1,2,3;rm:9", "has:30", "false" },
    { "new;a:1,2,3;rm:9", "has:40", "false" },
    { "new;a:1,2,3;rm:9", "cal:1,2", "true" },
    { "new;a:1,2,3;rm:9", "cal:1,9", "false" },
    { "new;a:1,2,3;rm:9", "cal:", "true" },
    { "new;a:1,2,3;rm:9", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:9", "cal:1,2,3", "true" },
    { "new;a:1,2,3;rm:9", "cal:2,3", "true" },
    { "new;a:1,2,3;rm:9", "do:a:1", "false" },
    { "new;a:1,2,3;rm:9", "do:a:~", "true" },
    { "new;a:1,2,3;rm:9", "do:a:9", "true" },
    { "new;a:1,2,3;rm:9", "do:rm:1", "true" },
    { "new;a:1,2,3;rm:9", "do:rm:~", "false" },
    { "new;a:1,2,3;rm:9", "do:rm:9", "false" },
    { "new;a:1,2,3;rm:9", "do:cl", "done" },
    { "new;a:1,2,3;rm:9", "do:ar:1,2", "false" },
    { "new;a:1,2,3;rm:9", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:9", "do:rmal:1", "true" },
    { "new;a:1,2,3;rm:9", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:9", "do:ral:1", "true" },
    { "new;a:1,2,3;rm:9", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:~", "str", "[1, 2, 3]" },
    { "new;a:1,2,3;rm:~", "size", "3" },
    { "new;a:1,2,3;rm:~", "empty", "false" },
    { "new;a:1,2,3;rm:~", "hash", "6" },
    { "new;a:1,2,3;rm:~", "it", "1,2,3" },
    { "new;a:1,2,3;rm:~", "ta", "1,2,3" },
    { "new;a:1,2,3;rm:~", "eqself", "true" },
    { "new;a:1,2,3;rm:~", "has:0", "false" },
    { "new;a:1,2,3;rm:~", "has:1", "true" },
    { "new;a:1,2,3;rm:~", "has:2", "true" },
    { "new;a:1,2,3;rm:~", "has:3", "true" },
    { "new;a:1,2,3;rm:~", "has:4", "false" },
    { "new;a:1,2,3;rm:~", "has:5", "false" },
    { "new;a:1,2,3;rm:~", "has:9", "false" },
    { "new;a:1,2,3;rm:~", "has:16", "false" },
    { "new;a:1,2,3;rm:~", "has:17", "false" },
    { "new;a:1,2,3;rm:~", "has:-1", "false" },
    { "new;a:1,2,3;rm:~", "has:-2", "false" },
    { "new;a:1,2,3;rm:~", "has:1000000", "false" },
    { "new;a:1,2,3;rm:~", "has:21", "false" },
    { "new;a:1,2,3;rm:~", "has:37", "false" },
    { "new;a:1,2,3;rm:~", "has:64", "false" },
    { "new;a:1,2,3;rm:~", "has:128", "false" },
    { "new;a:1,2,3;rm:~", "has:30", "false" },
    { "new;a:1,2,3;rm:~", "has:40", "false" },
    { "new;a:1,2,3;rm:~", "cal:1,2", "true" },
    { "new;a:1,2,3;rm:~", "cal:1,9", "false" },
    { "new;a:1,2,3;rm:~", "cal:", "true" },
    { "new;a:1,2,3;rm:~", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:~", "cal:1,2,3", "true" },
    { "new;a:1,2,3;rm:~", "cal:2,3", "true" },
    { "new;a:1,2,3;rm:~", "do:a:1", "false" },
    { "new;a:1,2,3;rm:~", "do:a:~", "true" },
    { "new;a:1,2,3;rm:~", "do:a:9", "true" },
    { "new;a:1,2,3;rm:~", "do:rm:1", "true" },
    { "new;a:1,2,3;rm:~", "do:rm:~", "false" },
    { "new;a:1,2,3;rm:~", "do:rm:9", "false" },
    { "new;a:1,2,3;rm:~", "do:cl", "done" },
    { "new;a:1,2,3;rm:~", "do:ar:1,2", "false" },
    { "new;a:1,2,3;rm:~", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:~", "do:rmal:1", "true" },
    { "new;a:1,2,3;rm:~", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:~", "do:ral:1", "true" },
    { "new;a:1,2,3;rm:~", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;cl", "str", "[]" },
    { "new;a:1,2,3;cl", "size", "0" },
    { "new;a:1,2,3;cl", "empty", "true" },
    { "new;a:1,2,3;cl", "hash", "0" },
    { "new;a:1,2,3;cl", "it", "" },
    { "new;a:1,2,3;cl", "ta", "" },
    { "new;a:1,2,3;cl", "eqself", "true" },
    { "new;a:1,2,3;cl", "has:0", "false" },
    { "new;a:1,2,3;cl", "has:1", "false" },
    { "new;a:1,2,3;cl", "has:2", "false" },
    { "new;a:1,2,3;cl", "has:3", "false" },
    { "new;a:1,2,3;cl", "has:4", "false" },
    { "new;a:1,2,3;cl", "has:5", "false" },
    { "new;a:1,2,3;cl", "has:9", "false" },
    { "new;a:1,2,3;cl", "has:16", "false" },
    { "new;a:1,2,3;cl", "has:17", "false" },
    { "new;a:1,2,3;cl", "has:-1", "false" },
    { "new;a:1,2,3;cl", "has:-2", "false" },
    { "new;a:1,2,3;cl", "has:1000000", "false" },
    { "new;a:1,2,3;cl", "has:21", "false" },
    { "new;a:1,2,3;cl", "has:37", "false" },
    { "new;a:1,2,3;cl", "has:64", "false" },
    { "new;a:1,2,3;cl", "has:128", "false" },
    { "new;a:1,2,3;cl", "has:30", "false" },
    { "new;a:1,2,3;cl", "has:40", "false" },
    { "new;a:1,2,3;cl", "cal:1,2", "false" },
    { "new;a:1,2,3;cl", "cal:1,9", "false" },
    { "new;a:1,2,3;cl", "cal:", "true" },
    { "new;a:1,2,3;cl", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;cl", "cal:1,2,3", "false" },
    { "new;a:1,2,3;cl", "cal:2,3", "false" },
    { "new;a:1,2,3;cl", "do:a:1", "true" },
    { "new;a:1,2,3;cl", "do:a:~", "true" },
    { "new;a:1,2,3;cl", "do:a:9", "true" },
    { "new;a:1,2,3;cl", "do:rm:1", "false" },
    { "new;a:1,2,3;cl", "do:rm:~", "false" },
    { "new;a:1,2,3;cl", "do:rm:9", "false" },
    { "new;a:1,2,3;cl", "do:cl", "done" },
    { "new;a:1,2,3;cl", "do:ar:1,2", "true" },
    { "new;a:1,2,3;cl", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;cl", "do:rmal:1", "false" },
    { "new;a:1,2,3;cl", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;cl", "do:ral:1", "false" },
    { "new;a:1,2,3;cl", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:4,5", "str", "[1, 2, 3, 4, 5]" },
    { "new;a:1,2,3;ar:4,5", "size", "5" },
    { "new;a:1,2,3;ar:4,5", "empty", "false" },
    { "new;a:1,2,3;ar:4,5", "hash", "15" },
    { "new;a:1,2,3;ar:4,5", "it", "1,2,3,4,5" },
    { "new;a:1,2,3;ar:4,5", "ta", "1,2,3,4,5" },
    { "new;a:1,2,3;ar:4,5", "eqself", "true" },
    { "new;a:1,2,3;ar:4,5", "has:0", "false" },
    { "new;a:1,2,3;ar:4,5", "has:1", "true" },
    { "new;a:1,2,3;ar:4,5", "has:2", "true" },
    { "new;a:1,2,3;ar:4,5", "has:3", "true" },
    { "new;a:1,2,3;ar:4,5", "has:4", "true" },
    { "new;a:1,2,3;ar:4,5", "has:5", "true" },
    { "new;a:1,2,3;ar:4,5", "has:9", "false" },
    { "new;a:1,2,3;ar:4,5", "has:16", "false" },
    { "new;a:1,2,3;ar:4,5", "has:17", "false" },
    { "new;a:1,2,3;ar:4,5", "has:-1", "false" },
    { "new;a:1,2,3;ar:4,5", "has:-2", "false" },
    { "new;a:1,2,3;ar:4,5", "has:1000000", "false" },
    { "new;a:1,2,3;ar:4,5", "has:21", "false" },
    { "new;a:1,2,3;ar:4,5", "has:37", "false" },
    { "new;a:1,2,3;ar:4,5", "has:64", "false" },
    { "new;a:1,2,3;ar:4,5", "has:128", "false" },
    { "new;a:1,2,3;ar:4,5", "has:30", "false" },
    { "new;a:1,2,3;ar:4,5", "has:40", "false" },
    { "new;a:1,2,3;ar:4,5", "cal:1,2", "true" },
    { "new;a:1,2,3;ar:4,5", "cal:1,9", "false" },
    { "new;a:1,2,3;ar:4,5", "cal:", "true" },
    { "new;a:1,2,3;ar:4,5", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:4,5", "cal:1,2,3", "true" },
    { "new;a:1,2,3;ar:4,5", "cal:2,3", "true" },
    { "new;a:1,2,3;ar:4,5", "do:a:1", "false" },
    { "new;a:1,2,3;ar:4,5", "do:a:~", "true" },
    { "new;a:1,2,3;ar:4,5", "do:a:9", "true" },
    { "new;a:1,2,3;ar:4,5", "do:rm:1", "true" },
    { "new;a:1,2,3;ar:4,5", "do:rm:~", "false" },
    { "new;a:1,2,3;ar:4,5", "do:rm:9", "false" },
    { "new;a:1,2,3;ar:4,5", "do:cl", "done" },
    { "new;a:1,2,3;ar:4,5", "do:ar:1,2", "false" },
    { "new;a:1,2,3;ar:4,5", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:4,5", "do:rmal:1", "true" },
    { "new;a:1,2,3;ar:4,5", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:4,5", "do:ral:1", "true" },
    { "new;a:1,2,3;ar:4,5", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "str", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "size", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "empty", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "hash", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "it", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "ta", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "eqself", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:0", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:1", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:2", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:3", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:4", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:5", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:9", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:16", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:17", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:-1", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:-2", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:1000000", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:21", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:37", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:64", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:128", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:30", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:40", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:1,2", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:1,9", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:1,2,3", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:2,3", "!NullPointerException" },
    { "new;a:1,2,3;ar:2,3", "str", "[1, 2, 3]" },
    { "new;a:1,2,3;ar:2,3", "size", "3" },
    { "new;a:1,2,3;ar:2,3", "empty", "false" },
    { "new;a:1,2,3;ar:2,3", "hash", "6" },
    { "new;a:1,2,3;ar:2,3", "it", "1,2,3" },
    { "new;a:1,2,3;ar:2,3", "ta", "1,2,3" },
    { "new;a:1,2,3;ar:2,3", "eqself", "true" },
    { "new;a:1,2,3;ar:2,3", "has:0", "false" },
    { "new;a:1,2,3;ar:2,3", "has:1", "true" },
    { "new;a:1,2,3;ar:2,3", "has:2", "true" },
    { "new;a:1,2,3;ar:2,3", "has:3", "true" },
    { "new;a:1,2,3;ar:2,3", "has:4", "false" },
    { "new;a:1,2,3;ar:2,3", "has:5", "false" },
    { "new;a:1,2,3;ar:2,3", "has:9", "false" },
    { "new;a:1,2,3;ar:2,3", "has:16", "false" },
    { "new;a:1,2,3;ar:2,3", "has:17", "false" },
    { "new;a:1,2,3;ar:2,3", "has:-1", "false" },
    { "new;a:1,2,3;ar:2,3", "has:-2", "false" },
    { "new;a:1,2,3;ar:2,3", "has:1000000", "false" },
    { "new;a:1,2,3;ar:2,3", "has:21", "false" },
    { "new;a:1,2,3;ar:2,3", "has:37", "false" },
    { "new;a:1,2,3;ar:2,3", "has:64", "false" },
    { "new;a:1,2,3;ar:2,3", "has:128", "false" },
    { "new;a:1,2,3;ar:2,3", "has:30", "false" },
    { "new;a:1,2,3;ar:2,3", "has:40", "false" },
    { "new;a:1,2,3;ar:2,3", "cal:1,2", "true" },
    { "new;a:1,2,3;ar:2,3", "cal:1,9", "false" },
    { "new;a:1,2,3;ar:2,3", "cal:", "true" },
    { "new;a:1,2,3;ar:2,3", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:2,3", "cal:1,2,3", "true" },
    { "new;a:1,2,3;ar:2,3", "cal:2,3", "true" },
    { "new;a:1,2,3;ar:2,3", "do:a:1", "false" },
    { "new;a:1,2,3;ar:2,3", "do:a:~", "true" },
    { "new;a:1,2,3;ar:2,3", "do:a:9", "true" },
    { "new;a:1,2,3;ar:2,3", "do:rm:1", "true" },
    { "new;a:1,2,3;ar:2,3", "do:rm:~", "false" },
    { "new;a:1,2,3;ar:2,3", "do:rm:9", "false" },
    { "new;a:1,2,3;ar:2,3", "do:cl", "done" },
    { "new;a:1,2,3;ar:2,3", "do:ar:1,2", "false" },
    { "new;a:1,2,3;ar:2,3", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:2,3", "do:rmal:1", "true" },
    { "new;a:1,2,3;ar:2,3", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:2,3", "do:ral:1", "true" },
    { "new;a:1,2,3;ar:2,3", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:1,2", "str", "[3]" },
    { "new;a:1,2,3;rmal:1,2", "size", "1" },
    { "new;a:1,2,3;rmal:1,2", "empty", "false" },
    { "new;a:1,2,3;rmal:1,2", "hash", "3" },
    { "new;a:1,2,3;rmal:1,2", "it", "3" },
    { "new;a:1,2,3;rmal:1,2", "ta", "3" },
    { "new;a:1,2,3;rmal:1,2", "eqself", "true" },
    { "new;a:1,2,3;rmal:1,2", "has:0", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:1", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:2", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:3", "true" },
    { "new;a:1,2,3;rmal:1,2", "has:4", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:5", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:9", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:16", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:17", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:-1", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:-2", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:1000000", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:21", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:37", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:64", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:128", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:30", "false" },
    { "new;a:1,2,3;rmal:1,2", "has:40", "false" },
    { "new;a:1,2,3;rmal:1,2", "cal:1,2", "false" },
    { "new;a:1,2,3;rmal:1,2", "cal:1,9", "false" },
    { "new;a:1,2,3;rmal:1,2", "cal:", "true" },
    { "new;a:1,2,3;rmal:1,2", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:1,2", "cal:1,2,3", "false" },
    { "new;a:1,2,3;rmal:1,2", "cal:2,3", "false" },
    { "new;a:1,2,3;rmal:1,2", "do:a:1", "true" },
    { "new;a:1,2,3;rmal:1,2", "do:a:~", "true" },
    { "new;a:1,2,3;rmal:1,2", "do:a:9", "true" },
    { "new;a:1,2,3;rmal:1,2", "do:rm:1", "false" },
    { "new;a:1,2,3;rmal:1,2", "do:rm:~", "false" },
    { "new;a:1,2,3;rmal:1,2", "do:rm:9", "false" },
    { "new;a:1,2,3;rmal:1,2", "do:cl", "done" },
    { "new;a:1,2,3;rmal:1,2", "do:ar:1,2", "true" },
    { "new;a:1,2,3;rmal:1,2", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:1,2", "do:rmal:1", "false" },
    { "new;a:1,2,3;rmal:1,2", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:1,2", "do:ral:1", "true" },
    { "new;a:1,2,3;rmal:1,2", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "str", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "size", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "empty", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "hash", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "it", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "ta", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "eqself", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:0", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:1", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:2", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:3", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:4", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:5", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:9", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:16", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:17", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:-1", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:-2", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:1000000", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:21", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:37", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:64", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:128", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:30", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "has:40", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "cal:1,2", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "cal:1,9", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "cal:", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "cal:1,2,3", "!NullPointerException" },
    { "new;a:1,2,3;rmal:~", "cal:2,3", "!NullPointerException" },
    { "new;a:1,2,3;rmal:9", "str", "[1, 2, 3]" },
    { "new;a:1,2,3;rmal:9", "size", "3" },
    { "new;a:1,2,3;rmal:9", "empty", "false" },
    { "new;a:1,2,3;rmal:9", "hash", "6" },
    { "new;a:1,2,3;rmal:9", "it", "1,2,3" },
    { "new;a:1,2,3;rmal:9", "ta", "1,2,3" },
    { "new;a:1,2,3;rmal:9", "eqself", "true" },
    { "new;a:1,2,3;rmal:9", "has:0", "false" },
    { "new;a:1,2,3;rmal:9", "has:1", "true" },
    { "new;a:1,2,3;rmal:9", "has:2", "true" },
    { "new;a:1,2,3;rmal:9", "has:3", "true" },
    { "new;a:1,2,3;rmal:9", "has:4", "false" },
    { "new;a:1,2,3;rmal:9", "has:5", "false" },
    { "new;a:1,2,3;rmal:9", "has:9", "false" },
    { "new;a:1,2,3;rmal:9", "has:16", "false" },
    { "new;a:1,2,3;rmal:9", "has:17", "false" },
    { "new;a:1,2,3;rmal:9", "has:-1", "false" },
    { "new;a:1,2,3;rmal:9", "has:-2", "false" },
    { "new;a:1,2,3;rmal:9", "has:1000000", "false" },
    { "new;a:1,2,3;rmal:9", "has:21", "false" },
    { "new;a:1,2,3;rmal:9", "has:37", "false" },
    { "new;a:1,2,3;rmal:9", "has:64", "false" },
    { "new;a:1,2,3;rmal:9", "has:128", "false" },
    { "new;a:1,2,3;rmal:9", "has:30", "false" },
    { "new;a:1,2,3;rmal:9", "has:40", "false" },
    { "new;a:1,2,3;rmal:9", "cal:1,2", "true" },
    { "new;a:1,2,3;rmal:9", "cal:1,9", "false" },
    { "new;a:1,2,3;rmal:9", "cal:", "true" },
    { "new;a:1,2,3;rmal:9", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:9", "cal:1,2,3", "true" },
    { "new;a:1,2,3;rmal:9", "cal:2,3", "true" },
    { "new;a:1,2,3;rmal:9", "do:a:1", "false" },
    { "new;a:1,2,3;rmal:9", "do:a:~", "true" },
    { "new;a:1,2,3;rmal:9", "do:a:9", "true" },
    { "new;a:1,2,3;rmal:9", "do:rm:1", "true" },
    { "new;a:1,2,3;rmal:9", "do:rm:~", "false" },
    { "new;a:1,2,3;rmal:9", "do:rm:9", "false" },
    { "new;a:1,2,3;rmal:9", "do:cl", "done" },
    { "new;a:1,2,3;rmal:9", "do:ar:1,2", "false" },
    { "new;a:1,2,3;rmal:9", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:9", "do:rmal:1", "true" },
    { "new;a:1,2,3;rmal:9", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:9", "do:ral:1", "true" },
    { "new;a:1,2,3;rmal:9", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:1,2,3", "str", "[]" },
    { "new;a:1,2,3;rmal:1,2,3", "size", "0" },
    { "new;a:1,2,3;rmal:1,2,3", "empty", "true" },
    { "new;a:1,2,3;rmal:1,2,3", "hash", "0" },
    { "new;a:1,2,3;rmal:1,2,3", "it", "" },
    { "new;a:1,2,3;rmal:1,2,3", "ta", "" },
    { "new;a:1,2,3;rmal:1,2,3", "eqself", "true" },
    { "new;a:1,2,3;rmal:1,2,3", "has:0", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:1", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:2", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:3", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:4", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:5", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:9", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:16", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:17", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:-1", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:-2", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:1000000", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:21", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:37", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:64", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:128", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:30", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "has:40", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "cal:1,2", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "cal:1,9", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "cal:", "true" },
    { "new;a:1,2,3;rmal:1,2,3", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:1,2,3", "cal:1,2,3", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "cal:2,3", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "do:a:1", "true" },
    { "new;a:1,2,3;rmal:1,2,3", "do:a:~", "true" },
    { "new;a:1,2,3;rmal:1,2,3", "do:a:9", "true" },
    { "new;a:1,2,3;rmal:1,2,3", "do:rm:1", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "do:rm:~", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "do:rm:9", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "do:cl", "done" },
    { "new;a:1,2,3;rmal:1,2,3", "do:ar:1,2", "true" },
    { "new;a:1,2,3;rmal:1,2,3", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:1,2,3", "do:rmal:1", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:1,2,3", "do:ral:1", "false" },
    { "new;a:1,2,3;rmal:1,2,3", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2", "str", "[1, 2]" },
    { "new;a:1,2,3;ral:1,2", "size", "2" },
    { "new;a:1,2,3;ral:1,2", "empty", "false" },
    { "new;a:1,2,3;ral:1,2", "hash", "3" },
    { "new;a:1,2,3;ral:1,2", "it", "1,2" },
    { "new;a:1,2,3;ral:1,2", "ta", "1,2" },
    { "new;a:1,2,3;ral:1,2", "eqself", "true" },
    { "new;a:1,2,3;ral:1,2", "has:0", "false" },
    { "new;a:1,2,3;ral:1,2", "has:1", "true" },
    { "new;a:1,2,3;ral:1,2", "has:2", "true" },
    { "new;a:1,2,3;ral:1,2", "has:3", "false" },
    { "new;a:1,2,3;ral:1,2", "has:4", "false" },
    { "new;a:1,2,3;ral:1,2", "has:5", "false" },
    { "new;a:1,2,3;ral:1,2", "has:9", "false" },
    { "new;a:1,2,3;ral:1,2", "has:16", "false" },
    { "new;a:1,2,3;ral:1,2", "has:17", "false" },
    { "new;a:1,2,3;ral:1,2", "has:-1", "false" },
    { "new;a:1,2,3;ral:1,2", "has:-2", "false" },
    { "new;a:1,2,3;ral:1,2", "has:1000000", "false" },
    { "new;a:1,2,3;ral:1,2", "has:21", "false" },
    { "new;a:1,2,3;ral:1,2", "has:37", "false" },
    { "new;a:1,2,3;ral:1,2", "has:64", "false" },
    { "new;a:1,2,3;ral:1,2", "has:128", "false" },
    { "new;a:1,2,3;ral:1,2", "has:30", "false" },
    { "new;a:1,2,3;ral:1,2", "has:40", "false" },
    { "new;a:1,2,3;ral:1,2", "cal:1,2", "true" },
    { "new;a:1,2,3;ral:1,2", "cal:1,9", "false" },
    { "new;a:1,2,3;ral:1,2", "cal:", "true" },
    { "new;a:1,2,3;ral:1,2", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2", "cal:1,2,3", "false" },
    { "new;a:1,2,3;ral:1,2", "cal:2,3", "false" },
    { "new;a:1,2,3;ral:1,2", "do:a:1", "false" },
    { "new;a:1,2,3;ral:1,2", "do:a:~", "true" },
    { "new;a:1,2,3;ral:1,2", "do:a:9", "true" },
    { "new;a:1,2,3;ral:1,2", "do:rm:1", "true" },
    { "new;a:1,2,3;ral:1,2", "do:rm:~", "false" },
    { "new;a:1,2,3;ral:1,2", "do:rm:9", "false" },
    { "new;a:1,2,3;ral:1,2", "do:cl", "done" },
    { "new;a:1,2,3;ral:1,2", "do:ar:1,2", "false" },
    { "new;a:1,2,3;ral:1,2", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2", "do:rmal:1", "true" },
    { "new;a:1,2,3;ral:1,2", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2", "do:ral:1", "true" },
    { "new;a:1,2,3;ral:1,2", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "str", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "size", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "empty", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "hash", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "it", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "ta", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "eqself", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:0", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:1", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:2", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:3", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:4", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:5", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:9", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:16", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:17", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:-1", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:-2", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:1000000", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:21", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:37", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:64", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:128", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:30", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:40", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:1,2", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:1,9", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:1,2,3", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:2,3", "!NullPointerException" },
    { "new;a:1,2,3;ral:9", "str", "[]" },
    { "new;a:1,2,3;ral:9", "size", "0" },
    { "new;a:1,2,3;ral:9", "empty", "true" },
    { "new;a:1,2,3;ral:9", "hash", "0" },
    { "new;a:1,2,3;ral:9", "it", "" },
    { "new;a:1,2,3;ral:9", "ta", "" },
    { "new;a:1,2,3;ral:9", "eqself", "true" },
    { "new;a:1,2,3;ral:9", "has:0", "false" },
    { "new;a:1,2,3;ral:9", "has:1", "false" },
    { "new;a:1,2,3;ral:9", "has:2", "false" },
    { "new;a:1,2,3;ral:9", "has:3", "false" },
    { "new;a:1,2,3;ral:9", "has:4", "false" },
    { "new;a:1,2,3;ral:9", "has:5", "false" },
    { "new;a:1,2,3;ral:9", "has:9", "false" },
    { "new;a:1,2,3;ral:9", "has:16", "false" },
    { "new;a:1,2,3;ral:9", "has:17", "false" },
    { "new;a:1,2,3;ral:9", "has:-1", "false" },
    { "new;a:1,2,3;ral:9", "has:-2", "false" },
    { "new;a:1,2,3;ral:9", "has:1000000", "false" },
    { "new;a:1,2,3;ral:9", "has:21", "false" },
    { "new;a:1,2,3;ral:9", "has:37", "false" },
    { "new;a:1,2,3;ral:9", "has:64", "false" },
    { "new;a:1,2,3;ral:9", "has:128", "false" },
    { "new;a:1,2,3;ral:9", "has:30", "false" },
    { "new;a:1,2,3;ral:9", "has:40", "false" },
    { "new;a:1,2,3;ral:9", "cal:1,2", "false" },
    { "new;a:1,2,3;ral:9", "cal:1,9", "false" },
    { "new;a:1,2,3;ral:9", "cal:", "true" },
    { "new;a:1,2,3;ral:9", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:9", "cal:1,2,3", "false" },
    { "new;a:1,2,3;ral:9", "cal:2,3", "false" },
    { "new;a:1,2,3;ral:9", "do:a:1", "true" },
    { "new;a:1,2,3;ral:9", "do:a:~", "true" },
    { "new;a:1,2,3;ral:9", "do:a:9", "true" },
    { "new;a:1,2,3;ral:9", "do:rm:1", "false" },
    { "new;a:1,2,3;ral:9", "do:rm:~", "false" },
    { "new;a:1,2,3;ral:9", "do:rm:9", "false" },
    { "new;a:1,2,3;ral:9", "do:cl", "done" },
    { "new;a:1,2,3;ral:9", "do:ar:1,2", "true" },
    { "new;a:1,2,3;ral:9", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:9", "do:rmal:1", "false" },
    { "new;a:1,2,3;ral:9", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:9", "do:ral:1", "false" },
    { "new;a:1,2,3;ral:9", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2,3", "str", "[1, 2, 3]" },
    { "new;a:1,2,3;ral:1,2,3", "size", "3" },
    { "new;a:1,2,3;ral:1,2,3", "empty", "false" },
    { "new;a:1,2,3;ral:1,2,3", "hash", "6" },
    { "new;a:1,2,3;ral:1,2,3", "it", "1,2,3" },
    { "new;a:1,2,3;ral:1,2,3", "ta", "1,2,3" },
    { "new;a:1,2,3;ral:1,2,3", "eqself", "true" },
    { "new;a:1,2,3;ral:1,2,3", "has:0", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:1", "true" },
    { "new;a:1,2,3;ral:1,2,3", "has:2", "true" },
    { "new;a:1,2,3;ral:1,2,3", "has:3", "true" },
    { "new;a:1,2,3;ral:1,2,3", "has:4", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:5", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:9", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:16", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:17", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:-1", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:-2", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:1000000", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:21", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:37", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:64", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:128", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:30", "false" },
    { "new;a:1,2,3;ral:1,2,3", "has:40", "false" },
    { "new;a:1,2,3;ral:1,2,3", "cal:1,2", "true" },
    { "new;a:1,2,3;ral:1,2,3", "cal:1,9", "false" },
    { "new;a:1,2,3;ral:1,2,3", "cal:", "true" },
    { "new;a:1,2,3;ral:1,2,3", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2,3", "cal:1,2,3", "true" },
    { "new;a:1,2,3;ral:1,2,3", "cal:2,3", "true" },
    { "new;a:1,2,3;ral:1,2,3", "do:a:1", "false" },
    { "new;a:1,2,3;ral:1,2,3", "do:a:~", "true" },
    { "new;a:1,2,3;ral:1,2,3", "do:a:9", "true" },
    { "new;a:1,2,3;ral:1,2,3", "do:rm:1", "true" },
    { "new;a:1,2,3;ral:1,2,3", "do:rm:~", "false" },
    { "new;a:1,2,3;ral:1,2,3", "do:rm:9", "false" },
    { "new;a:1,2,3;ral:1,2,3", "do:cl", "done" },
    { "new;a:1,2,3;ral:1,2,3", "do:ar:1,2", "false" },
    { "new;a:1,2,3;ral:1,2,3", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2,3", "do:rmal:1", "true" },
    { "new;a:1,2,3;ral:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2,3", "do:ral:1", "true" },
    { "new;a:1,2,3;ral:1,2,3", "do:ral:~", "!NullPointerException" },
    { "col:1,2,3;ar:4,5", "str", "[1, 2, 3, 4, 5]" },
    { "col:1,2,3;ar:4,5", "size", "5" },
    { "col:1,2,3;ar:4,5", "empty", "false" },
    { "col:1,2,3;ar:4,5", "hash", "15" },
    { "col:1,2,3;ar:4,5", "it", "1,2,3,4,5" },
    { "col:1,2,3;ar:4,5", "ta", "1,2,3,4,5" },
    { "col:1,2,3;ar:4,5", "eqself", "true" },
    { "col:1,2,3;ar:4,5", "has:0", "false" },
    { "col:1,2,3;ar:4,5", "has:1", "true" },
    { "col:1,2,3;ar:4,5", "has:2", "true" },
    { "col:1,2,3;ar:4,5", "has:3", "true" },
    { "col:1,2,3;ar:4,5", "has:4", "true" },
    { "col:1,2,3;ar:4,5", "has:5", "true" },
    { "col:1,2,3;ar:4,5", "has:9", "false" },
    { "col:1,2,3;ar:4,5", "has:16", "false" },
    { "col:1,2,3;ar:4,5", "has:17", "false" },
    { "col:1,2,3;ar:4,5", "has:-1", "false" },
    { "col:1,2,3;ar:4,5", "has:-2", "false" },
    { "col:1,2,3;ar:4,5", "has:1000000", "false" },
    { "col:1,2,3;ar:4,5", "has:21", "false" },
    { "col:1,2,3;ar:4,5", "has:37", "false" },
    { "col:1,2,3;ar:4,5", "has:64", "false" },
    { "col:1,2,3;ar:4,5", "has:128", "false" },
    { "col:1,2,3;ar:4,5", "has:30", "false" },
    { "col:1,2,3;ar:4,5", "has:40", "false" },
    { "col:1,2,3;ar:4,5", "cal:1,2", "true" },
    { "col:1,2,3;ar:4,5", "cal:1,9", "false" },
    { "col:1,2,3;ar:4,5", "cal:", "true" },
    { "col:1,2,3;ar:4,5", "cal:~", "!NullPointerException" },
    { "col:1,2,3;ar:4,5", "cal:1,2,3", "true" },
    { "col:1,2,3;ar:4,5", "cal:2,3", "true" },
    { "col:1,2,3;ar:4,5", "do:a:1", "false" },
    { "col:1,2,3;ar:4,5", "do:a:~", "true" },
    { "col:1,2,3;ar:4,5", "do:a:9", "true" },
    { "col:1,2,3;ar:4,5", "do:rm:1", "true" },
    { "col:1,2,3;ar:4,5", "do:rm:~", "false" },
    { "col:1,2,3;ar:4,5", "do:rm:9", "false" },
    { "col:1,2,3;ar:4,5", "do:cl", "done" },
    { "col:1,2,3;ar:4,5", "do:ar:1,2", "false" },
    { "col:1,2,3;ar:4,5", "do:ar:~", "!NullPointerException" },
    { "col:1,2,3;ar:4,5", "do:rmal:1", "true" },
    { "col:1,2,3;ar:4,5", "do:rmal:~", "!NullPointerException" },
    { "col:1,2,3;ar:4,5", "do:ral:1", "true" },
    { "col:1,2,3;ar:4,5", "do:ral:~", "!NullPointerException" },
    { "col:1,2,3;rmal:1", "str", "[2, 3]" },
    { "col:1,2,3;rmal:1", "size", "2" },
    { "col:1,2,3;rmal:1", "empty", "false" },
    { "col:1,2,3;rmal:1", "hash", "5" },
    { "col:1,2,3;rmal:1", "it", "2,3" },
    { "col:1,2,3;rmal:1", "ta", "2,3" },
    { "col:1,2,3;rmal:1", "eqself", "true" },
    { "col:1,2,3;rmal:1", "has:0", "false" },
    { "col:1,2,3;rmal:1", "has:1", "false" },
    { "col:1,2,3;rmal:1", "has:2", "true" },
    { "col:1,2,3;rmal:1", "has:3", "true" },
    { "col:1,2,3;rmal:1", "has:4", "false" },
    { "col:1,2,3;rmal:1", "has:5", "false" },
    { "col:1,2,3;rmal:1", "has:9", "false" },
    { "col:1,2,3;rmal:1", "has:16", "false" },
    { "col:1,2,3;rmal:1", "has:17", "false" },
    { "col:1,2,3;rmal:1", "has:-1", "false" },
    { "col:1,2,3;rmal:1", "has:-2", "false" },
    { "col:1,2,3;rmal:1", "has:1000000", "false" },
    { "col:1,2,3;rmal:1", "has:21", "false" },
    { "col:1,2,3;rmal:1", "has:37", "false" },
    { "col:1,2,3;rmal:1", "has:64", "false" },
    { "col:1,2,3;rmal:1", "has:128", "false" },
    { "col:1,2,3;rmal:1", "has:30", "false" },
    { "col:1,2,3;rmal:1", "has:40", "false" },
    { "col:1,2,3;rmal:1", "cal:1,2", "false" },
    { "col:1,2,3;rmal:1", "cal:1,9", "false" },
    { "col:1,2,3;rmal:1", "cal:", "true" },
    { "col:1,2,3;rmal:1", "cal:~", "!NullPointerException" },
    { "col:1,2,3;rmal:1", "cal:1,2,3", "false" },
    { "col:1,2,3;rmal:1", "cal:2,3", "true" },
    { "col:1,2,3;rmal:1", "do:a:1", "true" },
    { "col:1,2,3;rmal:1", "do:a:~", "true" },
    { "col:1,2,3;rmal:1", "do:a:9", "true" },
    { "col:1,2,3;rmal:1", "do:rm:1", "false" },
    { "col:1,2,3;rmal:1", "do:rm:~", "false" },
    { "col:1,2,3;rmal:1", "do:rm:9", "false" },
    { "col:1,2,3;rmal:1", "do:cl", "done" },
    { "col:1,2,3;rmal:1", "do:ar:1,2", "true" },
    { "col:1,2,3;rmal:1", "do:ar:~", "!NullPointerException" },
    { "col:1,2,3;rmal:1", "do:rmal:1", "false" },
    { "col:1,2,3;rmal:1", "do:rmal:~", "!NullPointerException" },
    { "col:1,2,3;rmal:1", "do:ral:1", "true" },
    { "col:1,2,3;rmal:1", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "str", "[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16]" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "size", "16" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "empty", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "hash", "136" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "it", "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "ta", "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "eqself", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:0", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:2", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:4", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:5", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:16", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:17", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:-1", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:-2", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:1000000", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:21", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:37", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:64", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:128", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:30", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "has:40", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "cal:1,2", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "cal:1,9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "cal:", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "cal:1,2,3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "cal:2,3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:a:1", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:a:~", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:a:9", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:rm:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:rm:~", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:rm:9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:cl", "done" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:ar:1,2", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:rmal:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:ral:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "str", "[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20]" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "size", "20" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "empty", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "hash", "210" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "it", "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "ta", "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "eqself", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:0", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:2", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:4", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:5", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:16", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:17", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:-1", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:-2", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:1000000", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:21", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:37", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:64", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:128", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:30", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "has:40", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "cal:1,2", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "cal:1,9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "cal:", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "cal:1,2,3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "cal:2,3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:a:1", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:a:~", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:a:9", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:rm:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:rm:~", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:rm:9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:cl", "done" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:ar:1,2", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:rmal:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:ral:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20", "do:ral:~", "!NullPointerException" },
    { "new;a:16,32,48,64", "str", "[16, 32, 48, 64]" },
    { "new;a:16,32,48,64", "size", "4" },
    { "new;a:16,32,48,64", "empty", "false" },
    { "new;a:16,32,48,64", "hash", "160" },
    { "new;a:16,32,48,64", "it", "16,32,48,64" },
    { "new;a:16,32,48,64", "ta", "16,32,48,64" },
    { "new;a:16,32,48,64", "eqself", "true" },
    { "new;a:16,32,48,64", "has:0", "false" },
    { "new;a:16,32,48,64", "has:1", "false" },
    { "new;a:16,32,48,64", "has:2", "false" },
    { "new;a:16,32,48,64", "has:3", "false" },
    { "new;a:16,32,48,64", "has:4", "false" },
    { "new;a:16,32,48,64", "has:5", "false" },
    { "new;a:16,32,48,64", "has:9", "false" },
    { "new;a:16,32,48,64", "has:16", "true" },
    { "new;a:16,32,48,64", "has:17", "false" },
    { "new;a:16,32,48,64", "has:-1", "false" },
    { "new;a:16,32,48,64", "has:-2", "false" },
    { "new;a:16,32,48,64", "has:1000000", "false" },
    { "new;a:16,32,48,64", "has:21", "false" },
    { "new;a:16,32,48,64", "has:37", "false" },
    { "new;a:16,32,48,64", "has:64", "true" },
    { "new;a:16,32,48,64", "has:128", "false" },
    { "new;a:16,32,48,64", "has:30", "false" },
    { "new;a:16,32,48,64", "has:40", "false" },
    { "new;a:16,32,48,64", "cal:1,2", "false" },
    { "new;a:16,32,48,64", "cal:1,9", "false" },
    { "new;a:16,32,48,64", "cal:", "true" },
    { "new;a:16,32,48,64", "cal:~", "!NullPointerException" },
    { "new;a:16,32,48,64", "cal:1,2,3", "false" },
    { "new;a:16,32,48,64", "cal:2,3", "false" },
    { "new;a:16,32,48,64", "do:a:1", "true" },
    { "new;a:16,32,48,64", "do:a:~", "true" },
    { "new;a:16,32,48,64", "do:a:9", "true" },
    { "new;a:16,32,48,64", "do:rm:1", "false" },
    { "new;a:16,32,48,64", "do:rm:~", "false" },
    { "new;a:16,32,48,64", "do:rm:9", "false" },
    { "new;a:16,32,48,64", "do:cl", "done" },
    { "new;a:16,32,48,64", "do:ar:1,2", "true" },
    { "new;a:16,32,48,64", "do:ar:~", "!NullPointerException" },
    { "new;a:16,32,48,64", "do:rmal:1", "false" },
    { "new;a:16,32,48,64", "do:rmal:~", "!NullPointerException" },
    { "new;a:16,32,48,64", "do:ral:1", "true" },
    { "new;a:16,32,48,64", "do:ral:~", "!NullPointerException" },
    { "new;a:1,17,33", "str", "[1, 17, 33]" },
    { "new;a:1,17,33", "size", "3" },
    { "new;a:1,17,33", "empty", "false" },
    { "new;a:1,17,33", "hash", "51" },
    { "new;a:1,17,33", "it", "1,17,33" },
    { "new;a:1,17,33", "ta", "1,17,33" },
    { "new;a:1,17,33", "eqself", "true" },
    { "new;a:1,17,33", "has:0", "false" },
    { "new;a:1,17,33", "has:1", "true" },
    { "new;a:1,17,33", "has:2", "false" },
    { "new;a:1,17,33", "has:3", "false" },
    { "new;a:1,17,33", "has:4", "false" },
    { "new;a:1,17,33", "has:5", "false" },
    { "new;a:1,17,33", "has:9", "false" },
    { "new;a:1,17,33", "has:16", "false" },
    { "new;a:1,17,33", "has:17", "true" },
    { "new;a:1,17,33", "has:-1", "false" },
    { "new;a:1,17,33", "has:-2", "false" },
    { "new;a:1,17,33", "has:1000000", "false" },
    { "new;a:1,17,33", "has:21", "false" },
    { "new;a:1,17,33", "has:37", "false" },
    { "new;a:1,17,33", "has:64", "false" },
    { "new;a:1,17,33", "has:128", "false" },
    { "new;a:1,17,33", "has:30", "false" },
    { "new;a:1,17,33", "has:40", "false" },
    { "new;a:1,17,33", "cal:1,2", "false" },
    { "new;a:1,17,33", "cal:1,9", "false" },
    { "new;a:1,17,33", "cal:", "true" },
    { "new;a:1,17,33", "cal:~", "!NullPointerException" },
    { "new;a:1,17,33", "cal:1,2,3", "false" },
    { "new;a:1,17,33", "cal:2,3", "false" },
    { "new;a:1,17,33", "do:a:1", "false" },
    { "new;a:1,17,33", "do:a:~", "true" },
    { "new;a:1,17,33", "do:a:9", "true" },
    { "new;a:1,17,33", "do:rm:1", "true" },
    { "new;a:1,17,33", "do:rm:~", "false" },
    { "new;a:1,17,33", "do:rm:9", "false" },
    { "new;a:1,17,33", "do:cl", "done" },
    { "new;a:1,17,33", "do:ar:1,2", "true" },
    { "new;a:1,17,33", "do:ar:~", "!NullPointerException" },
    { "new;a:1,17,33", "do:rmal:1", "true" },
    { "new;a:1,17,33", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,17,33", "do:ral:1", "true" },
    { "new;a:1,17,33", "do:ral:~", "!NullPointerException" },
    { "new;a:5,21,37", "str", "[5, 21, 37]" },
    { "new;a:5,21,37", "size", "3" },
    { "new;a:5,21,37", "empty", "false" },
    { "new;a:5,21,37", "hash", "63" },
    { "new;a:5,21,37", "it", "5,21,37" },
    { "new;a:5,21,37", "ta", "5,21,37" },
    { "new;a:5,21,37", "eqself", "true" },
    { "new;a:5,21,37", "has:0", "false" },
    { "new;a:5,21,37", "has:1", "false" },
    { "new;a:5,21,37", "has:2", "false" },
    { "new;a:5,21,37", "has:3", "false" },
    { "new;a:5,21,37", "has:4", "false" },
    { "new;a:5,21,37", "has:5", "true" },
    { "new;a:5,21,37", "has:9", "false" },
    { "new;a:5,21,37", "has:16", "false" },
    { "new;a:5,21,37", "has:17", "false" },
    { "new;a:5,21,37", "has:-1", "false" },
    { "new;a:5,21,37", "has:-2", "false" },
    { "new;a:5,21,37", "has:1000000", "false" },
    { "new;a:5,21,37", "has:21", "true" },
    { "new;a:5,21,37", "has:37", "true" },
    { "new;a:5,21,37", "has:64", "false" },
    { "new;a:5,21,37", "has:128", "false" },
    { "new;a:5,21,37", "has:30", "false" },
    { "new;a:5,21,37", "has:40", "false" },
    { "new;a:5,21,37", "cal:1,2", "false" },
    { "new;a:5,21,37", "cal:1,9", "false" },
    { "new;a:5,21,37", "cal:", "true" },
    { "new;a:5,21,37", "cal:~", "!NullPointerException" },
    { "new;a:5,21,37", "cal:1,2,3", "false" },
    { "new;a:5,21,37", "cal:2,3", "false" },
    { "new;a:5,21,37", "do:a:1", "true" },
    { "new;a:5,21,37", "do:a:~", "true" },
    { "new;a:5,21,37", "do:a:9", "true" },
    { "new;a:5,21,37", "do:rm:1", "false" },
    { "new;a:5,21,37", "do:rm:~", "false" },
    { "new;a:5,21,37", "do:rm:9", "false" },
    { "new;a:5,21,37", "do:cl", "done" },
    { "new;a:5,21,37", "do:ar:1,2", "true" },
    { "new;a:5,21,37", "do:ar:~", "!NullPointerException" },
    { "new;a:5,21,37", "do:rmal:1", "false" },
    { "new;a:5,21,37", "do:rmal:~", "!NullPointerException" },
    { "new;a:5,21,37", "do:ral:1", "true" },
    { "new;a:5,21,37", "do:ral:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "str", "[-1, 0, -2, 1, 2]" },
    { "new;a:-1,-2,0,1,2", "size", "5" },
    { "new;a:-1,-2,0,1,2", "empty", "false" },
    { "new;a:-1,-2,0,1,2", "hash", "0" },
    { "new;a:-1,-2,0,1,2", "it", "-1,0,-2,1,2" },
    { "new;a:-1,-2,0,1,2", "ta", "-1,0,-2,1,2" },
    { "new;a:-1,-2,0,1,2", "eqself", "true" },
    { "new;a:-1,-2,0,1,2", "has:0", "true" },
    { "new;a:-1,-2,0,1,2", "has:1", "true" },
    { "new;a:-1,-2,0,1,2", "has:2", "true" },
    { "new;a:-1,-2,0,1,2", "has:3", "false" },
    { "new;a:-1,-2,0,1,2", "has:4", "false" },
    { "new;a:-1,-2,0,1,2", "has:5", "false" },
    { "new;a:-1,-2,0,1,2", "has:9", "false" },
    { "new;a:-1,-2,0,1,2", "has:16", "false" },
    { "new;a:-1,-2,0,1,2", "has:17", "false" },
    { "new;a:-1,-2,0,1,2", "has:-1", "true" },
    { "new;a:-1,-2,0,1,2", "has:-2", "true" },
    { "new;a:-1,-2,0,1,2", "has:1000000", "false" },
    { "new;a:-1,-2,0,1,2", "has:21", "false" },
    { "new;a:-1,-2,0,1,2", "has:37", "false" },
    { "new;a:-1,-2,0,1,2", "has:64", "false" },
    { "new;a:-1,-2,0,1,2", "has:128", "false" },
    { "new;a:-1,-2,0,1,2", "has:30", "false" },
    { "new;a:-1,-2,0,1,2", "has:40", "false" },
    { "new;a:-1,-2,0,1,2", "cal:1,2", "true" },
    { "new;a:-1,-2,0,1,2", "cal:1,9", "false" },
    { "new;a:-1,-2,0,1,2", "cal:", "true" },
    { "new;a:-1,-2,0,1,2", "cal:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "cal:1,2,3", "false" },
    { "new;a:-1,-2,0,1,2", "cal:2,3", "false" },
    { "new;a:-1,-2,0,1,2", "do:a:1", "false" },
    { "new;a:-1,-2,0,1,2", "do:a:~", "true" },
    { "new;a:-1,-2,0,1,2", "do:a:9", "true" },
    { "new;a:-1,-2,0,1,2", "do:rm:1", "true" },
    { "new;a:-1,-2,0,1,2", "do:rm:~", "false" },
    { "new;a:-1,-2,0,1,2", "do:rm:9", "false" },
    { "new;a:-1,-2,0,1,2", "do:cl", "done" },
    { "new;a:-1,-2,0,1,2", "do:ar:1,2", "false" },
    { "new;a:-1,-2,0,1,2", "do:ar:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "do:rmal:1", "true" },
    { "new;a:-1,-2,0,1,2", "do:rmal:~", "!NullPointerException" },
    { "new;a:-1,-2,0,1,2", "do:ral:1", "true" },
    { "new;a:-1,-2,0,1,2", "do:ral:~", "!NullPointerException" },
    { "new;a:1000000,1", "str", "[1, 1000000]" },
    { "new;a:1000000,1", "size", "2" },
    { "new;a:1000000,1", "empty", "false" },
    { "new;a:1000000,1", "hash", "1000001" },
    { "new;a:1000000,1", "it", "1,1000000" },
    { "new;a:1000000,1", "ta", "1,1000000" },
    { "new;a:1000000,1", "eqself", "true" },
    { "new;a:1000000,1", "has:0", "false" },
    { "new;a:1000000,1", "has:1", "true" },
    { "new;a:1000000,1", "has:2", "false" },
    { "new;a:1000000,1", "has:3", "false" },
    { "new;a:1000000,1", "has:4", "false" },
    { "new;a:1000000,1", "has:5", "false" },
    { "new;a:1000000,1", "has:9", "false" },
    { "new;a:1000000,1", "has:16", "false" },
    { "new;a:1000000,1", "has:17", "false" },
    { "new;a:1000000,1", "has:-1", "false" },
    { "new;a:1000000,1", "has:-2", "false" },
    { "new;a:1000000,1", "has:1000000", "true" },
    { "new;a:1000000,1", "has:21", "false" },
    { "new;a:1000000,1", "has:37", "false" },
    { "new;a:1000000,1", "has:64", "false" },
    { "new;a:1000000,1", "has:128", "false" },
    { "new;a:1000000,1", "has:30", "false" },
    { "new;a:1000000,1", "has:40", "false" },
    { "new;a:1000000,1", "cal:1,2", "false" },
    { "new;a:1000000,1", "cal:1,9", "false" },
    { "new;a:1000000,1", "cal:", "true" },
    { "new;a:1000000,1", "cal:~", "!NullPointerException" },
    { "new;a:1000000,1", "cal:1,2,3", "false" },
    { "new;a:1000000,1", "cal:2,3", "false" },
    { "new;a:1000000,1", "do:a:1", "false" },
    { "new;a:1000000,1", "do:a:~", "true" },
    { "new;a:1000000,1", "do:a:9", "true" },
    { "new;a:1000000,1", "do:rm:1", "true" },
    { "new;a:1000000,1", "do:rm:~", "false" },
    { "new;a:1000000,1", "do:rm:9", "false" },
    { "new;a:1000000,1", "do:cl", "done" },
    { "new;a:1000000,1", "do:ar:1,2", "true" },
    { "new;a:1000000,1", "do:ar:~", "!NullPointerException" },
    { "new;a:1000000,1", "do:rmal:1", "true" },
    { "new;a:1000000,1", "do:rmal:~", "!NullPointerException" },
    { "new;a:1000000,1", "do:ral:1", "true" },
    { "new;a:1000000,1", "do:ral:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "str", "[1, 2, 3, 4, 5]" },
    { "newc:1;a:1,2,3,4,5", "size", "5" },
    { "newc:1;a:1,2,3,4,5", "empty", "false" },
    { "newc:1;a:1,2,3,4,5", "hash", "15" },
    { "newc:1;a:1,2,3,4,5", "it", "1,2,3,4,5" },
    { "newc:1;a:1,2,3,4,5", "ta", "1,2,3,4,5" },
    { "newc:1;a:1,2,3,4,5", "eqself", "true" },
    { "newc:1;a:1,2,3,4,5", "has:0", "false" },
    { "newc:1;a:1,2,3,4,5", "has:1", "true" },
    { "newc:1;a:1,2,3,4,5", "has:2", "true" },
    { "newc:1;a:1,2,3,4,5", "has:3", "true" },
    { "newc:1;a:1,2,3,4,5", "has:4", "true" },
    { "newc:1;a:1,2,3,4,5", "has:5", "true" },
    { "newc:1;a:1,2,3,4,5", "has:9", "false" },
    { "newc:1;a:1,2,3,4,5", "has:16", "false" },
    { "newc:1;a:1,2,3,4,5", "has:17", "false" },
    { "newc:1;a:1,2,3,4,5", "has:-1", "false" },
    { "newc:1;a:1,2,3,4,5", "has:-2", "false" },
    { "newc:1;a:1,2,3,4,5", "has:1000000", "false" },
    { "newc:1;a:1,2,3,4,5", "has:21", "false" },
    { "newc:1;a:1,2,3,4,5", "has:37", "false" },
    { "newc:1;a:1,2,3,4,5", "has:64", "false" },
    { "newc:1;a:1,2,3,4,5", "has:128", "false" },
    { "newc:1;a:1,2,3,4,5", "has:30", "false" },
    { "newc:1;a:1,2,3,4,5", "has:40", "false" },
    { "newc:1;a:1,2,3,4,5", "cal:1,2", "true" },
    { "newc:1;a:1,2,3,4,5", "cal:1,9", "false" },
    { "newc:1;a:1,2,3,4,5", "cal:", "true" },
    { "newc:1;a:1,2,3,4,5", "cal:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "cal:1,2,3", "true" },
    { "newc:1;a:1,2,3,4,5", "cal:2,3", "true" },
    { "newc:1;a:1,2,3,4,5", "do:a:1", "false" },
    { "newc:1;a:1,2,3,4,5", "do:a:~", "true" },
    { "newc:1;a:1,2,3,4,5", "do:a:9", "true" },
    { "newc:1;a:1,2,3,4,5", "do:rm:1", "true" },
    { "newc:1;a:1,2,3,4,5", "do:rm:~", "false" },
    { "newc:1;a:1,2,3,4,5", "do:rm:9", "false" },
    { "newc:1;a:1,2,3,4,5", "do:cl", "done" },
    { "newc:1;a:1,2,3,4,5", "do:ar:1,2", "false" },
    { "newc:1;a:1,2,3,4,5", "do:ar:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "do:rmal:1", "true" },
    { "newc:1;a:1,2,3,4,5", "do:rmal:~", "!NullPointerException" },
    { "newc:1;a:1,2,3,4,5", "do:ral:1", "true" },
    { "newc:1;a:1,2,3,4,5", "do:ral:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "str", "[1, 2, 3]" },
    { "newc:16,2;a:1,2,3", "size", "3" },
    { "newc:16,2;a:1,2,3", "empty", "false" },
    { "newc:16,2;a:1,2,3", "hash", "6" },
    { "newc:16,2;a:1,2,3", "it", "1,2,3" },
    { "newc:16,2;a:1,2,3", "ta", "1,2,3" },
    { "newc:16,2;a:1,2,3", "eqself", "true" },
    { "newc:16,2;a:1,2,3", "has:0", "false" },
    { "newc:16,2;a:1,2,3", "has:1", "true" },
    { "newc:16,2;a:1,2,3", "has:2", "true" },
    { "newc:16,2;a:1,2,3", "has:3", "true" },
    { "newc:16,2;a:1,2,3", "has:4", "false" },
    { "newc:16,2;a:1,2,3", "has:5", "false" },
    { "newc:16,2;a:1,2,3", "has:9", "false" },
    { "newc:16,2;a:1,2,3", "has:16", "false" },
    { "newc:16,2;a:1,2,3", "has:17", "false" },
    { "newc:16,2;a:1,2,3", "has:-1", "false" },
    { "newc:16,2;a:1,2,3", "has:-2", "false" },
    { "newc:16,2;a:1,2,3", "has:1000000", "false" },
    { "newc:16,2;a:1,2,3", "has:21", "false" },
    { "newc:16,2;a:1,2,3", "has:37", "false" },
    { "newc:16,2;a:1,2,3", "has:64", "false" },
    { "newc:16,2;a:1,2,3", "has:128", "false" },
    { "newc:16,2;a:1,2,3", "has:30", "false" },
    { "newc:16,2;a:1,2,3", "has:40", "false" },
    { "newc:16,2;a:1,2,3", "cal:1,2", "true" },
    { "newc:16,2;a:1,2,3", "cal:1,9", "false" },
    { "newc:16,2;a:1,2,3", "cal:", "true" },
    { "newc:16,2;a:1,2,3", "cal:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "cal:1,2,3", "true" },
    { "newc:16,2;a:1,2,3", "cal:2,3", "true" },
    { "newc:16,2;a:1,2,3", "do:a:1", "false" },
    { "newc:16,2;a:1,2,3", "do:a:~", "true" },
    { "newc:16,2;a:1,2,3", "do:a:9", "true" },
    { "newc:16,2;a:1,2,3", "do:rm:1", "true" },
    { "newc:16,2;a:1,2,3", "do:rm:~", "false" },
    { "newc:16,2;a:1,2,3", "do:rm:9", "false" },
    { "newc:16,2;a:1,2,3", "do:cl", "done" },
    { "newc:16,2;a:1,2,3", "do:ar:1,2", "false" },
    { "newc:16,2;a:1,2,3", "do:ar:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "do:rmal:1", "true" },
    { "newc:16,2;a:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "newc:16,2;a:1,2,3", "do:ral:1", "true" },
    { "newc:16,2;a:1,2,3", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:1,2,3", "str", "[1, 2, 3]" },
    { "new;a:1,2,3;ar:1,2,3", "size", "3" },
    { "new;a:1,2,3;ar:1,2,3", "empty", "false" },
    { "new;a:1,2,3;ar:1,2,3", "hash", "6" },
    { "new;a:1,2,3;ar:1,2,3", "it", "1,2,3" },
    { "new;a:1,2,3;ar:1,2,3", "ta", "1,2,3" },
    { "new;a:1,2,3;ar:1,2,3", "eqself", "true" },
    { "new;a:1,2,3;ar:1,2,3", "has:0", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:1", "true" },
    { "new;a:1,2,3;ar:1,2,3", "has:2", "true" },
    { "new;a:1,2,3;ar:1,2,3", "has:3", "true" },
    { "new;a:1,2,3;ar:1,2,3", "has:4", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:5", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:9", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:16", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:17", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:-1", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:-2", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:1000000", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:21", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:37", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:64", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:128", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:30", "false" },
    { "new;a:1,2,3;ar:1,2,3", "has:40", "false" },
    { "new;a:1,2,3;ar:1,2,3", "cal:1,2", "true" },
    { "new;a:1,2,3;ar:1,2,3", "cal:1,9", "false" },
    { "new;a:1,2,3;ar:1,2,3", "cal:", "true" },
    { "new;a:1,2,3;ar:1,2,3", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:1,2,3", "cal:1,2,3", "true" },
    { "new;a:1,2,3;ar:1,2,3", "cal:2,3", "true" },
    { "new;a:1,2,3;ar:1,2,3", "do:a:1", "false" },
    { "new;a:1,2,3;ar:1,2,3", "do:a:~", "true" },
    { "new;a:1,2,3;ar:1,2,3", "do:a:9", "true" },
    { "new;a:1,2,3;ar:1,2,3", "do:rm:1", "true" },
    { "new;a:1,2,3;ar:1,2,3", "do:rm:~", "false" },
    { "new;a:1,2,3;ar:1,2,3", "do:rm:9", "false" },
    { "new;a:1,2,3;ar:1,2,3", "do:cl", "done" },
    { "new;a:1,2,3;ar:1,2,3", "do:ar:1,2", "false" },
    { "new;a:1,2,3;ar:1,2,3", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:1,2,3", "do:rmal:1", "true" },
    { "new;a:1,2,3;ar:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:1,2,3", "do:ral:1", "true" },
    { "new;a:1,2,3;ar:1,2,3", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "str", "[]" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "size", "0" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "empty", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "hash", "0" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "it", "" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "ta", "" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "eqself", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:0", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:1", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:2", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:3", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:4", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:5", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:9", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:16", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:17", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:-1", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:-2", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:1000000", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:21", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:37", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:64", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:128", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:30", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "has:40", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "cal:1,2", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "cal:1,9", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "cal:", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "cal:1,2,3", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "cal:2,3", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:a:1", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:a:~", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:a:9", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:rm:1", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:rm:~", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:rm:9", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:cl", "done" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:ar:1,2", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:rmal:1", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:ral:1", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "str", "[]" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "size", "0" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "empty", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "hash", "0" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "it", "" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "ta", "" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "eqself", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:0", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:1", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:2", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:3", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:4", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:5", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:9", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:16", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:17", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:-1", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:-2", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:1000000", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:21", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:37", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:64", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:128", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:30", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "has:40", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "cal:1,2", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "cal:1,9", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "cal:", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "cal:1,2,3", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "cal:2,3", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:a:1", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:a:~", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:a:9", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:rm:1", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:rm:~", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:rm:9", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:cl", "done" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:ar:1,2", "true" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:rmal:1", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:ral:1", "false" },
    { "new;a:1,2,3;rm:1;rm:2;rm:3;cl", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "str", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "size", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "empty", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "hash", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "it", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "ta", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "eqself", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:0", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:1", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:2", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:3", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:4", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:5", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:9", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:16", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:17", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:-1", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:-2", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:1000000", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:21", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:37", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:64", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:128", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:30", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "has:40", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:1,2", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:1,9", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:1,2,3", "!NullPointerException" },
    { "new;a:1,2,3;ar:~", "cal:2,3", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "str", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "size", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "empty", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "hash", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "it", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "ta", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "eqself", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:0", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:1", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:2", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:3", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:4", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:5", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:9", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:16", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:17", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:-1", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:-2", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:1000000", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:21", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:37", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:64", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:128", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:30", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "has:40", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:1,2", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:1,9", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:1,2,3", "!NullPointerException" },
    { "new;a:1,2,3;ral:~", "cal:2,3", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "str", "[448, 192, 0, 64, 128, 256, 320, 384, 512, 576, 640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280, 1, 2, 3, 4, 5]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "size", "26" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "empty", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hash", "13455" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "it", "448,192,0,64,128,256,320,384,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "ta", "448,192,0,64,128,256,320,384,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "eqself", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:0", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:2", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:3", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:4", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:5", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:16", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:17", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:-1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:-2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:1000000", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:21", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:37", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:64", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:128", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:30", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "has:40", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:1,2", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:1,9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:1,2,3", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "cal:2,3", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:~", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:a:9", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:~", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rm:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:cl", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ar:1,2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ar:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rmal:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:rmal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ral:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "do:ral:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "str", "[448, 192, 0, 64, 128, 256, 320, 384, 512, 576, 640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "size", "21" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "empty", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hash", "13440" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "it", "448,192,0,64,128,256,320,384,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "ta", "448,192,0,64,128,256,320,384,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "eqself", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:0", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:3", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:4", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:5", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:16", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:17", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:-1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:-2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:1000000", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:21", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:37", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:64", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:128", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:30", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "has:40", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,2", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:1,2,3", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "cal:2,3", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:~", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:a:9", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:~", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rm:9", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:cl", "done" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:1,2", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ar:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:1", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:rmal:~", "!NullPointerException" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:1", "true" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "str", "[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40]" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "size", "40" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "empty", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "hash", "820" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "it", "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "ta", "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "eqself", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:0", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:2", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:4", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:5", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:16", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:17", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:-1", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:-2", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:1000000", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:21", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:37", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:64", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:128", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:30", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "has:40", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "cal:1,2", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "cal:1,9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "cal:", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "cal:1,2,3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "cal:2,3", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:a:1", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:a:~", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:a:9", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:rm:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:rm:~", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:rm:9", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:cl", "done" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:ar:1,2", "false" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:rmal:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:ral:1", "true" },
    { "new;a:1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40", "do:ral:~", "!NullPointerException" },
    { "new;a:5,10,15,20,25,30", "str", "[20, 5, 25, 10, 30, 15]" },
    { "new;a:5,10,15,20,25,30", "size", "6" },
    { "new;a:5,10,15,20,25,30", "empty", "false" },
    { "new;a:5,10,15,20,25,30", "hash", "105" },
    { "new;a:5,10,15,20,25,30", "it", "20,5,25,10,30,15" },
    { "new;a:5,10,15,20,25,30", "ta", "20,5,25,10,30,15" },
    { "new;a:5,10,15,20,25,30", "eqself", "true" },
    { "new;a:5,10,15,20,25,30", "has:0", "false" },
    { "new;a:5,10,15,20,25,30", "has:1", "false" },
    { "new;a:5,10,15,20,25,30", "has:2", "false" },
    { "new;a:5,10,15,20,25,30", "has:3", "false" },
    { "new;a:5,10,15,20,25,30", "has:4", "false" },
    { "new;a:5,10,15,20,25,30", "has:5", "true" },
    { "new;a:5,10,15,20,25,30", "has:9", "false" },
    { "new;a:5,10,15,20,25,30", "has:16", "false" },
    { "new;a:5,10,15,20,25,30", "has:17", "false" },
    { "new;a:5,10,15,20,25,30", "has:-1", "false" },
    { "new;a:5,10,15,20,25,30", "has:-2", "false" },
    { "new;a:5,10,15,20,25,30", "has:1000000", "false" },
    { "new;a:5,10,15,20,25,30", "has:21", "false" },
    { "new;a:5,10,15,20,25,30", "has:37", "false" },
    { "new;a:5,10,15,20,25,30", "has:64", "false" },
    { "new;a:5,10,15,20,25,30", "has:128", "false" },
    { "new;a:5,10,15,20,25,30", "has:30", "true" },
    { "new;a:5,10,15,20,25,30", "has:40", "false" },
    { "new;a:5,10,15,20,25,30", "cal:1,2", "false" },
    { "new;a:5,10,15,20,25,30", "cal:1,9", "false" },
    { "new;a:5,10,15,20,25,30", "cal:", "true" },
    { "new;a:5,10,15,20,25,30", "cal:~", "!NullPointerException" },
    { "new;a:5,10,15,20,25,30", "cal:1,2,3", "false" },
    { "new;a:5,10,15,20,25,30", "cal:2,3", "false" },
    { "new;a:5,10,15,20,25,30", "do:a:1", "true" },
    { "new;a:5,10,15,20,25,30", "do:a:~", "true" },
    { "new;a:5,10,15,20,25,30", "do:a:9", "true" },
    { "new;a:5,10,15,20,25,30", "do:rm:1", "false" },
    { "new;a:5,10,15,20,25,30", "do:rm:~", "false" },
    { "new;a:5,10,15,20,25,30", "do:rm:9", "false" },
    { "new;a:5,10,15,20,25,30", "do:cl", "done" },
    { "new;a:5,10,15,20,25,30", "do:ar:1,2", "true" },
    { "new;a:5,10,15,20,25,30", "do:ar:~", "!NullPointerException" },
    { "new;a:5,10,15,20,25,30", "do:rmal:1", "false" },
    { "new;a:5,10,15,20,25,30", "do:rmal:~", "!NullPointerException" },
    { "new;a:5,10,15,20,25,30", "do:ral:1", "true" },
    { "new;a:5,10,15,20,25,30", "do:ral:~", "!NullPointerException" },
    { "newc:4,0.5;a:1,2,3,4,5", "str", "[1, 2, 3, 4, 5]" },
    { "newc:4,0.5;a:1,2,3,4,5", "size", "5" },
    { "newc:4,0.5;a:1,2,3,4,5", "empty", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "hash", "15" },
    { "newc:4,0.5;a:1,2,3,4,5", "it", "1,2,3,4,5" },
    { "newc:4,0.5;a:1,2,3,4,5", "ta", "1,2,3,4,5" },
    { "newc:4,0.5;a:1,2,3,4,5", "eqself", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:0", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:1", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:2", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:3", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:4", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:5", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:9", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:16", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:17", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:-1", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:-2", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:1000000", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:21", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:37", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:64", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:128", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:30", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "has:40", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "cal:1,2", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "cal:1,9", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "cal:", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "cal:~", "!NullPointerException" },
    { "newc:4,0.5;a:1,2,3,4,5", "cal:1,2,3", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "cal:2,3", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:a:1", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:a:~", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:a:9", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:rm:1", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:rm:~", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:rm:9", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:cl", "done" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:ar:1,2", "false" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:ar:~", "!NullPointerException" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:rmal:1", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:rmal:~", "!NullPointerException" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:ral:1", "true" },
    { "newc:4,0.5;a:1,2,3,4,5", "do:ral:~", "!NullPointerException" },
    { "newc:2,0.25;a:1,2,3", "str", "[1, 2, 3]" },
    { "newc:2,0.25;a:1,2,3", "size", "3" },
    { "newc:2,0.25;a:1,2,3", "empty", "false" },
    { "newc:2,0.25;a:1,2,3", "hash", "6" },
    { "newc:2,0.25;a:1,2,3", "it", "1,2,3" },
    { "newc:2,0.25;a:1,2,3", "ta", "1,2,3" },
    { "newc:2,0.25;a:1,2,3", "eqself", "true" },
    { "newc:2,0.25;a:1,2,3", "has:0", "false" },
    { "newc:2,0.25;a:1,2,3", "has:1", "true" },
    { "newc:2,0.25;a:1,2,3", "has:2", "true" },
    { "newc:2,0.25;a:1,2,3", "has:3", "true" },
    { "newc:2,0.25;a:1,2,3", "has:4", "false" },
    { "newc:2,0.25;a:1,2,3", "has:5", "false" },
    { "newc:2,0.25;a:1,2,3", "has:9", "false" },
    { "newc:2,0.25;a:1,2,3", "has:16", "false" },
    { "newc:2,0.25;a:1,2,3", "has:17", "false" },
    { "newc:2,0.25;a:1,2,3", "has:-1", "false" },
    { "newc:2,0.25;a:1,2,3", "has:-2", "false" },
    { "newc:2,0.25;a:1,2,3", "has:1000000", "false" },
    { "newc:2,0.25;a:1,2,3", "has:21", "false" },
    { "newc:2,0.25;a:1,2,3", "has:37", "false" },
    { "newc:2,0.25;a:1,2,3", "has:64", "false" },
    { "newc:2,0.25;a:1,2,3", "has:128", "false" },
    { "newc:2,0.25;a:1,2,3", "has:30", "false" },
    { "newc:2,0.25;a:1,2,3", "has:40", "false" },
    { "newc:2,0.25;a:1,2,3", "cal:1,2", "true" },
    { "newc:2,0.25;a:1,2,3", "cal:1,9", "false" },
    { "newc:2,0.25;a:1,2,3", "cal:", "true" },
    { "newc:2,0.25;a:1,2,3", "cal:~", "!NullPointerException" },
    { "newc:2,0.25;a:1,2,3", "cal:1,2,3", "true" },
    { "newc:2,0.25;a:1,2,3", "cal:2,3", "true" },
    { "newc:2,0.25;a:1,2,3", "do:a:1", "false" },
    { "newc:2,0.25;a:1,2,3", "do:a:~", "true" },
    { "newc:2,0.25;a:1,2,3", "do:a:9", "true" },
    { "newc:2,0.25;a:1,2,3", "do:rm:1", "true" },
    { "newc:2,0.25;a:1,2,3", "do:rm:~", "false" },
    { "newc:2,0.25;a:1,2,3", "do:rm:9", "false" },
    { "newc:2,0.25;a:1,2,3", "do:cl", "done" },
    { "newc:2,0.25;a:1,2,3", "do:ar:1,2", "false" },
    { "newc:2,0.25;a:1,2,3", "do:ar:~", "!NullPointerException" },
    { "newc:2,0.25;a:1,2,3", "do:rmal:1", "true" },
    { "newc:2,0.25;a:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "newc:2,0.25;a:1,2,3", "do:ral:1", "true" },
    { "newc:2,0.25;a:1,2,3", "do:ral:~", "!NullPointerException" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "str", "[1, 2, 3, 4, 5, 6, 7, 8, 9]" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "size", "9" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "empty", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "hash", "45" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "it", "1,2,3,4,5,6,7,8,9" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "ta", "1,2,3,4,5,6,7,8,9" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "eqself", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:0", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:1", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:2", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:3", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:4", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:5", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:9", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:16", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:17", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:-1", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:-2", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:1000000", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:21", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:37", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:64", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:128", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:30", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "has:40", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "cal:1,2", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "cal:1,9", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "cal:", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "cal:~", "!NullPointerException" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "cal:1,2,3", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "cal:2,3", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:a:1", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:a:~", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:a:9", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:rm:1", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:rm:~", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:rm:9", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:cl", "done" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:ar:1,2", "false" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:ar:~", "!NullPointerException" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:rmal:1", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:rmal:~", "!NullPointerException" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:ral:1", "true" },
    { "newc:8;a:1,2,3,4,5,6,7,8,9", "do:ral:~", "!NullPointerException" },
    { "newc:100,0.1;a:1,2,3", "str", "[1, 2, 3]" },
    { "newc:100,0.1;a:1,2,3", "size", "3" },
    { "newc:100,0.1;a:1,2,3", "empty", "false" },
    { "newc:100,0.1;a:1,2,3", "hash", "6" },
    { "newc:100,0.1;a:1,2,3", "it", "1,2,3" },
    { "newc:100,0.1;a:1,2,3", "ta", "1,2,3" },
    { "newc:100,0.1;a:1,2,3", "eqself", "true" },
    { "newc:100,0.1;a:1,2,3", "has:0", "false" },
    { "newc:100,0.1;a:1,2,3", "has:1", "true" },
    { "newc:100,0.1;a:1,2,3", "has:2", "true" },
    { "newc:100,0.1;a:1,2,3", "has:3", "true" },
    { "newc:100,0.1;a:1,2,3", "has:4", "false" },
    { "newc:100,0.1;a:1,2,3", "has:5", "false" },
    { "newc:100,0.1;a:1,2,3", "has:9", "false" },
    { "newc:100,0.1;a:1,2,3", "has:16", "false" },
    { "newc:100,0.1;a:1,2,3", "has:17", "false" },
    { "newc:100,0.1;a:1,2,3", "has:-1", "false" },
    { "newc:100,0.1;a:1,2,3", "has:-2", "false" },
    { "newc:100,0.1;a:1,2,3", "has:1000000", "false" },
    { "newc:100,0.1;a:1,2,3", "has:21", "false" },
    { "newc:100,0.1;a:1,2,3", "has:37", "false" },
    { "newc:100,0.1;a:1,2,3", "has:64", "false" },
    { "newc:100,0.1;a:1,2,3", "has:128", "false" },
    { "newc:100,0.1;a:1,2,3", "has:30", "false" },
    { "newc:100,0.1;a:1,2,3", "has:40", "false" },
    { "newc:100,0.1;a:1,2,3", "cal:1,2", "true" },
    { "newc:100,0.1;a:1,2,3", "cal:1,9", "false" },
    { "newc:100,0.1;a:1,2,3", "cal:", "true" },
    { "newc:100,0.1;a:1,2,3", "cal:~", "!NullPointerException" },
    { "newc:100,0.1;a:1,2,3", "cal:1,2,3", "true" },
    { "newc:100,0.1;a:1,2,3", "cal:2,3", "true" },
    { "newc:100,0.1;a:1,2,3", "do:a:1", "false" },
    { "newc:100,0.1;a:1,2,3", "do:a:~", "true" },
    { "newc:100,0.1;a:1,2,3", "do:a:9", "true" },
    { "newc:100,0.1;a:1,2,3", "do:rm:1", "true" },
    { "newc:100,0.1;a:1,2,3", "do:rm:~", "false" },
    { "newc:100,0.1;a:1,2,3", "do:rm:9", "false" },
    { "newc:100,0.1;a:1,2,3", "do:cl", "done" },
    { "newc:100,0.1;a:1,2,3", "do:ar:1,2", "false" },
    { "newc:100,0.1;a:1,2,3", "do:ar:~", "!NullPointerException" },
    { "newc:100,0.1;a:1,2,3", "do:rmal:1", "true" },
    { "newc:100,0.1;a:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "newc:100,0.1;a:1,2,3", "do:ral:1", "true" },
    { "newc:100,0.1;a:1,2,3", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "str", "[1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13]" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "size", "13" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "empty", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "hash", "91" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "it", "1,2,3,4,5,6,7,8,9,10,11,12,13" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "ta", "1,2,3,4,5,6,7,8,9,10,11,12,13" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "eqself", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:0", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:1", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:2", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:3", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:4", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:5", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:9", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:16", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:17", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:-1", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:-2", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:1000000", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:21", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:37", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:64", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:128", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:30", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "has:40", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "cal:1,2", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "cal:1,9", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "cal:", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "cal:1,2,3", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "cal:2,3", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:a:1", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:a:~", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:a:9", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:rm:1", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:rm:~", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:rm:9", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:cl", "done" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:ar:1,2", "false" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:rmal:1", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:ral:1", "true" },
    { "new;a:1,2,3;a:4,5,6,7,8,9,10,11,12,13", "do:ral:~", "!NullPointerException" },
    { "new;a:~;a:1;a:~", "str", "[null, 1]" },
    { "new;a:~;a:1;a:~", "size", "2" },
    { "new;a:~;a:1;a:~", "empty", "false" },
    { "new;a:~;a:1;a:~", "hash", "1" },
    { "new;a:~;a:1;a:~", "it", "~,1" },
    { "new;a:~;a:1;a:~", "ta", "~,1" },
    { "new;a:~;a:1;a:~", "eqself", "true" },
    { "new;a:~;a:1;a:~", "has:0", "false" },
    { "new;a:~;a:1;a:~", "has:1", "true" },
    { "new;a:~;a:1;a:~", "has:2", "false" },
    { "new;a:~;a:1;a:~", "has:3", "false" },
    { "new;a:~;a:1;a:~", "has:4", "false" },
    { "new;a:~;a:1;a:~", "has:5", "false" },
    { "new;a:~;a:1;a:~", "has:9", "false" },
    { "new;a:~;a:1;a:~", "has:16", "false" },
    { "new;a:~;a:1;a:~", "has:17", "false" },
    { "new;a:~;a:1;a:~", "has:-1", "false" },
    { "new;a:~;a:1;a:~", "has:-2", "false" },
    { "new;a:~;a:1;a:~", "has:1000000", "false" },
    { "new;a:~;a:1;a:~", "has:21", "false" },
    { "new;a:~;a:1;a:~", "has:37", "false" },
    { "new;a:~;a:1;a:~", "has:64", "false" },
    { "new;a:~;a:1;a:~", "has:128", "false" },
    { "new;a:~;a:1;a:~", "has:30", "false" },
    { "new;a:~;a:1;a:~", "has:40", "false" },
    { "new;a:~;a:1;a:~", "cal:1,2", "false" },
    { "new;a:~;a:1;a:~", "cal:1,9", "false" },
    { "new;a:~;a:1;a:~", "cal:", "true" },
    { "new;a:~;a:1;a:~", "cal:~", "!NullPointerException" },
    { "new;a:~;a:1;a:~", "cal:1,2,3", "false" },
    { "new;a:~;a:1;a:~", "cal:2,3", "false" },
    { "new;a:~;a:1;a:~", "do:a:1", "false" },
    { "new;a:~;a:1;a:~", "do:a:~", "false" },
    { "new;a:~;a:1;a:~", "do:a:9", "true" },
    { "new;a:~;a:1;a:~", "do:rm:1", "true" },
    { "new;a:~;a:1;a:~", "do:rm:~", "true" },
    { "new;a:~;a:1;a:~", "do:rm:9", "false" },
    { "new;a:~;a:1;a:~", "do:cl", "done" },
    { "new;a:~;a:1;a:~", "do:ar:1,2", "true" },
    { "new;a:~;a:1;a:~", "do:ar:~", "!NullPointerException" },
    { "new;a:~;a:1;a:~", "do:rmal:1", "true" },
    { "new;a:~;a:1;a:~", "do:rmal:~", "!NullPointerException" },
    { "new;a:~;a:1;a:~", "do:ral:1", "true" },
    { "new;a:~;a:1;a:~", "do:ral:~", "!NullPointerException" },
    { "col:1,2,3;ral:2", "str", "[2]" },
    { "col:1,2,3;ral:2", "size", "1" },
    { "col:1,2,3;ral:2", "empty", "false" },
    { "col:1,2,3;ral:2", "hash", "2" },
    { "col:1,2,3;ral:2", "it", "2" },
    { "col:1,2,3;ral:2", "ta", "2" },
    { "col:1,2,3;ral:2", "eqself", "true" },
    { "col:1,2,3;ral:2", "has:0", "false" },
    { "col:1,2,3;ral:2", "has:1", "false" },
    { "col:1,2,3;ral:2", "has:2", "true" },
    { "col:1,2,3;ral:2", "has:3", "false" },
    { "col:1,2,3;ral:2", "has:4", "false" },
    { "col:1,2,3;ral:2", "has:5", "false" },
    { "col:1,2,3;ral:2", "has:9", "false" },
    { "col:1,2,3;ral:2", "has:16", "false" },
    { "col:1,2,3;ral:2", "has:17", "false" },
    { "col:1,2,3;ral:2", "has:-1", "false" },
    { "col:1,2,3;ral:2", "has:-2", "false" },
    { "col:1,2,3;ral:2", "has:1000000", "false" },
    { "col:1,2,3;ral:2", "has:21", "false" },
    { "col:1,2,3;ral:2", "has:37", "false" },
    { "col:1,2,3;ral:2", "has:64", "false" },
    { "col:1,2,3;ral:2", "has:128", "false" },
    { "col:1,2,3;ral:2", "has:30", "false" },
    { "col:1,2,3;ral:2", "has:40", "false" },
    { "col:1,2,3;ral:2", "cal:1,2", "false" },
    { "col:1,2,3;ral:2", "cal:1,9", "false" },
    { "col:1,2,3;ral:2", "cal:", "true" },
    { "col:1,2,3;ral:2", "cal:~", "!NullPointerException" },
    { "col:1,2,3;ral:2", "cal:1,2,3", "false" },
    { "col:1,2,3;ral:2", "cal:2,3", "false" },
    { "col:1,2,3;ral:2", "do:a:1", "true" },
    { "col:1,2,3;ral:2", "do:a:~", "true" },
    { "col:1,2,3;ral:2", "do:a:9", "true" },
    { "col:1,2,3;ral:2", "do:rm:1", "false" },
    { "col:1,2,3;ral:2", "do:rm:~", "false" },
    { "col:1,2,3;ral:2", "do:rm:9", "false" },
    { "col:1,2,3;ral:2", "do:cl", "done" },
    { "col:1,2,3;ral:2", "do:ar:1,2", "true" },
    { "col:1,2,3;ral:2", "do:ar:~", "!NullPointerException" },
    { "col:1,2,3;ral:2", "do:rmal:1", "false" },
    { "col:1,2,3;ral:2", "do:rmal:~", "!NullPointerException" },
    { "col:1,2,3;ral:2", "do:ral:1", "true" },
    { "col:1,2,3;ral:2", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "str", "[1, 2, 3]" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "size", "3" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "empty", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "hash", "6" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "it", "1,2,3" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "ta", "1,2,3" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "eqself", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:0", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:1", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:2", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:3", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:4", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:5", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:9", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:16", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:17", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:-1", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:-2", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:1000000", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:21", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:37", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:64", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:128", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:30", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "has:40", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "cal:1,2", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "cal:1,9", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "cal:", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "cal:1,2,3", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "cal:2,3", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:a:1", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:a:~", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:a:9", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:rm:1", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:rm:~", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:rm:9", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:cl", "done" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:ar:1,2", "false" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:rmal:1", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:ral:1", "true" },
    { "new;a:1,2,3;rm:1,2,3;a:1,2,3", "do:ral:~", "!NullPointerException" },
};

static const Integer HS_ROWS_LEN = sizeof(HS_ROWS)/sizeof(HS_ROWS[0]);

TEST(HashSetTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes)
{
    for (Integer i = 0;  i < HS_ROWS_LEN;  i++) {
        AutoPtr<IHashSet> set;
        String trouble = Build(HS_ROWS[i].spec, set);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        } else if (strncmp(HS_ROWS[i].ask, "do:", 3) == 0) {
            got = DoOp(set, HS_ROWS[i].ask + 3);
            if (got.GetLength() == 0) {
                got = String("done");
            }
        } else {
            got = OneAnswer(set, HS_ROWS[i].ask);
        }
        String expected(HS_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected)) << "spec=" << HS_ROWS[i].spec
                << " ask=" << HS_ROWS[i].ask
                << " expected=" << HS_ROWS[i].answer
                << " got=" << got.string();
    }
}
