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
#include "como.core.ICharSequence.h"
#include "como.core.ICloneable.h"
#include "como.core.IInteger.h"
#include "como.util.CLinkedHashSet.h"
#include "como.util.CArrayList.h"
#include "como.util.ICollection.h"
#include <limits>
#include <cstdlib>
#include <comoobj.h>
#include "como.util.IIterator.h"
#include "como.util.ILinkedHashSet.h"
#include "como.util.ISet.h"
#include "libcore.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
using como::core::ICloneable;
using como::core::IID_ICharSequence;
using como::core::IInteger;
using como::util::CLinkedHashSet;
using como::util::CArrayList;
using como::util::ICollection;
using como::util::IID_ICollection;
using como::util::IID_ILinkedHashSet;
using como::util::IIterator;
using como::util::ILinkedHashSet;
using como::util::ISet;

static AutoPtr<ILinkedHashSet> NewLinkedHashSet()
{
    AutoPtr<ILinkedHashSet> set;
    CLinkedHashSet::New(IID_ILinkedHashSet, (IInterface**)&set);
    return set;
}

static AutoPtr<IInterface> BoxStr(
    /* [in] */ const String& str)
{
    return CoreUtils::Box(str);
}

/**
 * Checks that the set holds exactly the expected elements and that iterating it
 * hands them back in exactly the expected order.
 */
static void AssertIterationOrder(
    /* [in] */ ISet* set,
    /* [in] */ const Array<String>& expected)
{
    Integer size;
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(expected.GetLength(), size);

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, set->GetIterator(it));

    Integer index = 0;
    Boolean hasNext;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        ASSERT_TRUE(index < expected.GetLength()) << "unexpected element " << index;
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        EXPECT_STREQ(expected[index].string(),
                CoreUtils::Unbox(ICharSequence::Probe(obj)).string())
                << "element " << index << " is out of order";
        index++;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(expected.GetLength(), index);
}

TEST(LinkedHashSetTest, TestIsRegisteredAsLinkedHashSet)
{
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    EXPECT_TRUE(set != nullptr);

    // A linked hash set is also a plain set and a collection.
    EXPECT_NE(nullptr, ISet::Probe(set.Get()));
    EXPECT_NE(nullptr, ICollection::Probe(set.Get()));
}

TEST(LinkedHashSetTest, TestIterationKeepsInsertionOrder)
{
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    asSet->Add(CoreUtils::Box(String("one")));
    asSet->Add(CoreUtils::Box(String("two")));
    asSet->Add(CoreUtils::Box(String("three")));

    Array<String> expected{ String("one"), String("two"), String("three") };
    AssertIterationOrder(asSet, expected);
}

TEST(LinkedHashSetTest, TestAddingAnElementTwiceKeepsItsPosition)
{
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    Boolean modified;
    asSet->Add(CoreUtils::Box(String("one")), &modified);
    EXPECT_TRUE(modified);
    asSet->Add(CoreUtils::Box(String("two")), &modified);
    EXPECT_TRUE(modified);

    // Reinserting an element which is already present is a no-op, and it does
    // not move the element to the end either, exactly as in Java.
    modified = false;
    asSet->Add(CoreUtils::Box(String("one")), &modified);
    EXPECT_FALSE(modified);

    Array<String> expected{ String("one"), String("two") };
    AssertIterationOrder(asSet, expected);
}

TEST(LinkedHashSetTest, TestRemoveAndReAddMovesElementToTheEnd)
{
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    asSet->Add(CoreUtils::Box(String("one")));
    asSet->Add(CoreUtils::Box(String("two")));
    asSet->Add(CoreUtils::Box(String("three")));

    Boolean contained;
    EXPECT_EQ(NOERROR, asSet->Remove(CoreUtils::Box(String("two")), &contained));
    EXPECT_TRUE(contained);

    Boolean changed;
    EXPECT_EQ(NOERROR, asSet->Add(CoreUtils::Box(String("two")), &changed));
    EXPECT_TRUE(changed);

    Array<String> expected{ String("one"), String("three"), String("two") };
    AssertIterationOrder(asSet, expected);
}

TEST(LinkedHashSetTest, TestConstructorFromCollectionKeepsOrder)
{
    AutoPtr<ILinkedHashSet> source = NewLinkedHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(source);
    asSet->Add(CoreUtils::Box(String("b")));
    asSet->Add(CoreUtils::Box(String("a")));
    asSet->Add(CoreUtils::Box(String("c")));

    AutoPtr<ILinkedHashSet> copy;
    EXPECT_EQ(NOERROR, CLinkedHashSet::New(ICollection::Probe(asSet),
            IID_ILinkedHashSet, (IInterface**)&copy));
    EXPECT_TRUE(copy != nullptr);

    Array<String> expected{ String("b"), String("a"), String("c") };
    AssertIterationOrder(ISet::Probe(copy), expected);
}

/**
 * Every way of making the set makes one: of nothing, of a stated room, of
 * a stated room and load factor, and of another collection, whose elements
 * are held in the order that collection walks them. A room that is not a
 * number of places, a load factor of no load, and a collection that is not
 * there at all are refused.
 */
TEST(LinkedHashSetTest, TestEveryConstructor)
{
    AutoPtr<ILinkedHashSet> plain = NewLinkedHashSet();
    ASSERT_TRUE(plain != nullptr);
    AutoPtr<ISet> asSet = ISet::Probe(plain);
    ASSERT_TRUE(asSet != nullptr);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, asSet->IsEmpty(empty));
    EXPECT_TRUE(empty);

    AutoPtr<ILinkedHashSet> sized;
    EXPECT_EQ(NOERROR, CLinkedHashSet::New(8, IID_ILinkedHashSet,
            (IInterface**)&sized));
    ASSERT_TRUE(sized != nullptr);
    EXPECT_EQ(NOERROR, ISet::Probe(sized)->GetSize(size));
    EXPECT_EQ(0, size);

    AutoPtr<ILinkedHashSet> loaded;
    EXPECT_EQ(NOERROR, CLinkedHashSet::New(8, 0.5f, IID_ILinkedHashSet,
            (IInterface**)&loaded));
    ASSERT_TRUE(loaded != nullptr);
    EXPECT_EQ(NOERROR, ISet::Probe(loaded)->GetSize(size));
    EXPECT_EQ(0, size);

    // A room of less than no places, and a load factor of no load at all,
    // are not a set that can be made.
    AutoPtr<ILinkedHashSet> refused;
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, CLinkedHashSet::New(-1,
            IID_ILinkedHashSet, (IInterface**)&refused));
    EXPECT_EQ(como::E_ILLEGAL_ARGUMENT_EXCEPTION, CLinkedHashSet::New(8, 0.0f,
            IID_ILinkedHashSet, (IInterface**)&refused));

    // A collection that is not there is not one to be the set of.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, CLinkedHashSet::New(
            (ICollection*)nullptr, IID_ILinkedHashSet, (IInterface**)&refused));
}

/**
 * What is put in the set is in it, and what is not put in it is not: both
 * are answered for, and what is taken out of it is not in it any longer.
 */
TEST(LinkedHashSetTest, TestWhatIsPutInIsInItAndNothingElse)
{
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    EXPECT_EQ(NOERROR, asSet->Add(BoxStr(String("one"))));
    EXPECT_EQ(NOERROR, asSet->Add(BoxStr(String("two"))));

    Boolean contained = false;
    EXPECT_EQ(NOERROR, asSet->Contains(BoxStr(String("one")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, asSet->Contains(BoxStr(String("two")), contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, asSet->Contains(BoxStr(String("nine")), contained));
    EXPECT_FALSE(contained);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(2, size);
    Boolean empty = true;
    EXPECT_EQ(NOERROR, asSet->IsEmpty(empty));
    EXPECT_FALSE(empty);

    // Taking out what is not in the set is answered with a no, and it
    // leaves the set as it was.
    EXPECT_EQ(NOERROR, asSet->Remove(BoxStr(String("nine")), &contained));
    EXPECT_FALSE(contained);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(2, size);

    EXPECT_EQ(NOERROR, asSet->Remove(BoxStr(String("one")), &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, asSet->Contains(BoxStr(String("one")), contained));
    EXPECT_FALSE(contained);

    // Everything is dropped out of the set at once.
    EXPECT_EQ(NOERROR, asSet->Clear());
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(0, size);
    EXPECT_EQ(NOERROR, asSet->IsEmpty(empty));
    EXPECT_TRUE(empty);
}

/**
 * The walk of the set takes out what it hands back when it is asked to,
 * and the rest of the walk goes on in the order the set was filled in. A
 * change of the set that the walk did not make is one the walk is told
 * about rather than walking on over it.
 */
TEST(LinkedHashSetTest, TestTheWalkTakesOutWhatItHandsBack)
{
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    asSet->Add(BoxStr(String("one")));
    asSet->Add(BoxStr(String("two")));
    asSet->Add(BoxStr(String("three")));

    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, asSet->GetIterator(it));
    ASSERT_TRUE(it != nullptr);

    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_TRUE(hasNext);
    AutoPtr<IInterface> obj;
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_STREQ("one",
            CoreUtils::Unbox(ICharSequence::Probe(obj)).string());

    // What the walk hands back is taken out of the set by the walk
    // itself, and the walk goes on to the element after it.
    EXPECT_EQ(NOERROR, it->Remove());
    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(2, size);

    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    EXPECT_TRUE(hasNext);
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_STREQ("two",
            CoreUtils::Unbox(ICharSequence::Probe(obj)).string());

    // Putting an element in while the walk stands still is a change of
    // the set that the walk is told about.
    EXPECT_EQ(NOERROR, asSet->Add(BoxStr(String("four"))));
    EXPECT_EQ(como::util::E_CONCURRENT_MODIFICATION_EXCEPTION, it->Next(obj));

    Array<String> expected{ String("two"), String("three"), String("four") };
    AssertIterationOrder(asSet, expected);
}

/**
 * The elements of the set are handed out as an array, in the order the set
 * was filled in, and they are handed out as what they are asked to be
 * handed out as.
 */
TEST(LinkedHashSetTest, TestTheSetIsHandedOutAsAnArray)
{
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    asSet->Add(BoxStr(String("one")));
    asSet->Add(BoxStr(String("two")));
    asSet->Add(BoxStr(String("three")));

    Array<IInterface*> objs;
    Array<IInterface*>* objsHeld = nullptr;
    EXPECT_EQ(NOERROR, asSet->ToArray(&objsHeld));
    if (nullptr != objsHeld) { objs = *objsHeld; delete objsHeld; }
    ASSERT_EQ(3, objs.GetLength());
    EXPECT_STREQ("one",
            CoreUtils::Unbox(ICharSequence::Probe(objs[0])).string());
    EXPECT_STREQ("two",
            CoreUtils::Unbox(ICharSequence::Probe(objs[1])).string());
    EXPECT_STREQ("three",
            CoreUtils::Unbox(ICharSequence::Probe(objs[2])).string());

    // The same elements are handed out as the characters they hold.
    Array<IInterface*> strs;
    Array<IInterface*>* strsHeld = nullptr;
    EXPECT_EQ(NOERROR, asSet->ToArray(IID_ICharSequence, &strsHeld));
    if (nullptr != strsHeld) { strs = *strsHeld; delete strsHeld; }
    ASSERT_EQ(3, strs.GetLength());
    EXPECT_STREQ("one",
            CoreUtils::Unbox(ICharSequence::Probe(strs[0])).string());
    EXPECT_STREQ("three",
            CoreUtils::Unbox(ICharSequence::Probe(strs[2])).string());
}

/**
 * Two sets of the same elements are the same set, whatever order the two
 * of them hold them in, and the hash of a set is made of the elements it
 * holds; a thing that is not a set is not the same as one.
 */
TEST(LinkedHashSetTest, TestTwoSetsOfTheSameElementsAreEqual)
{
    AutoPtr<ILinkedHashSet> one = NewLinkedHashSet();
    AutoPtr<ILinkedHashSet> two = NewLinkedHashSet();
    AutoPtr<ISet> asOne = ISet::Probe(one);
    AutoPtr<ISet> asTwo = ISet::Probe(two);

    // A set of nothing is the same as another set of nothing, and the
    // hash of nothing is nought.
    Boolean same = false;
    EXPECT_EQ(NOERROR, asOne->Equals(asTwo, same));
    EXPECT_TRUE(same);
    Long hash = -1;
    EXPECT_EQ(NOERROR, asOne->GetHashCode(hash));
    EXPECT_EQ(0, hash);

    asOne->Add(BoxStr(String("one")));
    asOne->Add(BoxStr(String("two")));

    // The same elements put in the other way round are the same set.
    asTwo->Add(BoxStr(String("two")));
    asTwo->Add(BoxStr(String("one")));

    EXPECT_EQ(NOERROR, asOne->Equals(asTwo, same));
    EXPECT_TRUE(same);

    Long oneHash = 0, twoHash = 0;
    EXPECT_EQ(NOERROR, asOne->GetHashCode(oneHash));
    EXPECT_EQ(NOERROR, asTwo->GetHashCode(twoHash));
    EXPECT_EQ(oneHash, twoHash);
    EXPECT_NE(0, oneHash);

    // An element that is in one of them and not the other one, and the
    // two are not the same set.
    asTwo->Add(BoxStr(String("three")));
    EXPECT_EQ(NOERROR, asOne->Equals(asTwo, same));
    EXPECT_FALSE(same);
    EXPECT_EQ(NOERROR, asTwo->GetHashCode(twoHash));
    EXPECT_NE(oneHash, twoHash);

    // A thing that is not a set at all is not the same as one, and a set
    // is the same as itself.
    EXPECT_EQ(NOERROR, asOne->Equals(BoxStr(String("one")), same));
    EXPECT_FALSE(same);
    EXPECT_EQ(NOERROR, asOne->Equals(asOne, same));
    EXPECT_TRUE(same);
}

/**
 * The whole of another collection is put in the set, and the whole of it
 * is taken out again; what is kept of it is what the other one holds too.
 */
TEST(LinkedHashSetTest, TestTheWholeOfACollectionIsPutInAndTakenOut)
{
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);
    asSet->Add(BoxStr(String("one")));
    asSet->Add(BoxStr(String("two")));

    AutoPtr<ILinkedHashSet> other = NewLinkedHashSet();
    AutoPtr<ISet> asOther = ISet::Probe(other);
    asOther->Add(BoxStr(String("two")));
    asOther->Add(BoxStr(String("three")));
    asOther->Add(BoxStr(String("four")));

    Boolean changed = false;
    EXPECT_EQ(NOERROR, asSet->AddAll(ICollection::Probe(asOther), &changed));
    EXPECT_TRUE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(4, size);

    // The elements that were put in are the last ones of the walk, in the
    // order the other collection held them.
    Array<String> expected{ String("one"), String("two"), String("three"),
                            String("four") };
    AssertIterationOrder(asSet, expected);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, asSet->ContainsAll(ICollection::Probe(asOther),
            contained));
    EXPECT_TRUE(contained);

    // What is taken out is what the other collection holds, and what is
    // left is what it does not.
    EXPECT_EQ(NOERROR, asSet->RemoveAll(ICollection::Probe(asOther), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(1, size);

    // Putting back what was taken out and keeping only what the other
    // collection holds leaves the set holding those alone.
    asSet->Add(BoxStr(String("three")));
    EXPECT_EQ(NOERROR, asSet->RetainAll(ICollection::Probe(asOther), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(1, size);
    EXPECT_EQ(NOERROR, asSet->Contains(BoxStr(String("three")), contained));
    EXPECT_TRUE(contained);
}

/**
 * Nothing is an element of the set: it is put in it, it is answered for,
 * it is walked as itself and it is taken out of it.
 */
TEST(LinkedHashSetTest, TestNothingIsAnElementOfTheSet)
{
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    Boolean changed = false;
    EXPECT_EQ(NOERROR, asSet->Add(nullptr, &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, asSet->Add(BoxStr(String("one")), &changed));
    EXPECT_TRUE(changed);

    // Putting nothing in a second time is nothing new to the set.
    EXPECT_EQ(NOERROR, asSet->Add(nullptr, &changed));
    EXPECT_FALSE(changed);

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean contained = false;
    EXPECT_EQ(NOERROR, asSet->Contains(nullptr, contained));
    EXPECT_TRUE(contained);

    // The walk of the set hands nothing back as itself, in the place it
    // was put in.
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, asSet->GetIterator(it));
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    ASSERT_TRUE(hasNext);
    AutoPtr<IInterface> obj = BoxStr(String("not nothing"));
    EXPECT_EQ(NOERROR, it->Next(obj));
    EXPECT_EQ(nullptr, obj.Get());

    EXPECT_EQ(NOERROR, asSet->Remove(nullptr, &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(1, size);
}

/**
 * The clone of the set is a set of its own: it holds what the set it was
 * made from holds, and in the same order, and what is put in one of them
 * is not put in the other one.
 */
TEST(LinkedHashSetTest, TestTheCloneIsASetOfItsOwn)
{
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);
    asSet->Add(BoxStr(String("one")));
    asSet->Add(BoxStr(String("two")));
    asSet->Add(BoxStr(String("three")));

    AutoPtr<ICloneable> cloneable = ICloneable::Probe(set);
    ASSERT_TRUE(cloneable != nullptr);

    AutoPtr<IInterface> cloned;
    EXPECT_EQ(NOERROR, cloneable->Clone(IID_ILinkedHashSet, &cloned));
    AutoPtr<ISet> clone = ISet::Probe(cloned);
    ASSERT_TRUE(clone != nullptr);
    EXPECT_NE(clone.Get(), asSet.Get());

    // The clone holds the elements in the order the set held them.
    Array<String> expected{ String("one"), String("two"), String("three") };
    AssertIterationOrder(clone, expected);

    // What is put in the clone is not put in the set it was made from,
    // nor the other way round.
    EXPECT_EQ(NOERROR, clone->Add(BoxStr(String("four"))));
    Boolean contained = true;
    EXPECT_EQ(NOERROR, asSet->Contains(BoxStr(String("four")), contained));
    EXPECT_FALSE(contained);

    EXPECT_EQ(NOERROR, asSet->Add(BoxStr(String("five"))));
    EXPECT_EQ(NOERROR, clone->Contains(BoxStr(String("five")), contained));
    EXPECT_FALSE(contained);

    // And what is taken out of one of them stays in the other one.
    EXPECT_EQ(NOERROR, ISet::Probe(set)->Remove(BoxStr(String("one")),
            &contained));
    EXPECT_TRUE(contained);
    EXPECT_EQ(NOERROR, clone->Contains(BoxStr(String("one")), contained));
    EXPECT_TRUE(contained);
}

/**
 * The set is described in words: the elements of it are named one after
 * another in the order it holds them, and a set of no elements is named as
 * one of none.
 */
TEST(LinkedHashSetTest, TestTheSetIsDescribed)
{
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    AutoPtr<IObject> object = IObject::Probe(set);
    ASSERT_TRUE(object != nullptr);

    String desc;
    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("[]", desc.string());

    AutoPtr<ISet> asSet = ISet::Probe(set);
    asSet->Add(BoxStr(String("one")));
    asSet->Add(BoxStr(String("two")));

    EXPECT_EQ(NOERROR, object->ToString(desc));
    EXPECT_STREQ("[one, two]", desc.string());
}

/**
 * The set is refitted more than once while it is filled, and the walk of
 * it is still the order it was filled in; what is taken out of it is not
 * walked over again.
 */
TEST(LinkedHashSetTest, TestTheSetIsFilledBeyondItsRoom)
{
    const Integer count = 3000;
    AutoPtr<ILinkedHashSet> set = NewLinkedHashSet();
    AutoPtr<ISet> asSet = ISet::Probe(set);

    for (Integer i = 0;  i < count;  ++i) {
        EXPECT_EQ(NOERROR, asSet->Add(CoreUtils::Box(i)));
    }

    Integer size = -1;
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(count, size);

    // The walk of a set of thousands is the order it was filled in.
    AutoPtr<IIterator> it;
    EXPECT_EQ(NOERROR, asSet->GetIterator(it));
    Integer walked = 0;
    Boolean hasNext = false;
    EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, it->Next(obj));
        EXPECT_EQ(walked, CoreUtils::Unbox(IInteger::Probe(obj)))
                << "element " << walked << " is out of order";
        walked++;
        EXPECT_EQ(NOERROR, it->HasNext(hasNext));
    }
    EXPECT_EQ(count, walked);

    // Every third element is taken out, and the rest of them are walked
    // in the order they were put in.
    Integer kept = 0;
    for (Integer i = 0;  i < count;  ++i) {
        if (i % 3 == 0) {
            Boolean contained = false;
            EXPECT_EQ(NOERROR, asSet->Remove(CoreUtils::Box(i), &contained));
            EXPECT_TRUE(contained);
        } else {
            kept++;
        }
    }
    EXPECT_EQ(NOERROR, asSet->GetSize(size));
    EXPECT_EQ(kept, size);

    AutoPtr<IIterator> again;
    EXPECT_EQ(NOERROR, asSet->GetIterator(again));
    walked = 0;
    Integer previous = -1;
    EXPECT_EQ(NOERROR, again->HasNext(hasNext));
    while (hasNext) {
        AutoPtr<IInterface> obj;
        EXPECT_EQ(NOERROR, again->Next(obj));
        Integer element = CoreUtils::Unbox(IInteger::Probe(obj));
        EXPECT_NE(0, element % 3) << "an element that was taken out is walked";
        EXPECT_GT(element, previous) << "the walk is not the order of filling";
        previous = element;
        walked++;
        EXPECT_EQ(NOERROR, again->HasNext(hasNext));
    }
    EXPECT_EQ(kept, walked);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

static const struct {
    const char* spec;
    const char* ask;
    const char* answer;
} LHS_ROWS[] = {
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
    { "new;a:3,1,2", "str", "[3, 1, 2]" },
    { "new;a:3,1,2", "size", "3" },
    { "new;a:3,1,2", "empty", "false" },
    { "new;a:3,1,2", "hash", "6" },
    { "new;a:3,1,2", "it", "3,1,2" },
    { "new;a:3,1,2", "ta", "3,1,2" },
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
    { "new;a:1;a:~", "str", "[1, null]" },
    { "new;a:1;a:~", "size", "2" },
    { "new;a:1;a:~", "empty", "false" },
    { "new;a:1;a:~", "hash", "1" },
    { "new;a:1;a:~", "it", "1,~" },
    { "new;a:1;a:~", "ta", "1,~" },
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
    { "new;a:-1,-2,0,1,2", "str", "[-1, -2, 0, 1, 2]" },
    { "new;a:-1,-2,0,1,2", "size", "5" },
    { "new;a:-1,-2,0,1,2", "empty", "false" },
    { "new;a:-1,-2,0,1,2", "hash", "0" },
    { "new;a:-1,-2,0,1,2", "it", "-1,-2,0,1,2" },
    { "new;a:-1,-2,0,1,2", "ta", "-1,-2,0,1,2" },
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
    { "new;a:1000000,1", "str", "[1000000, 1]" },
    { "new;a:1000000,1", "size", "2" },
    { "new;a:1000000,1", "empty", "false" },
    { "new;a:1000000,1", "hash", "1000001" },
    { "new;a:1000000,1", "it", "1000000,1" },
    { "new;a:1000000,1", "ta", "1000000,1" },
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
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "str", "[0, 64, 128, 192, 256, 320, 384, 448, 512, 576, 640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280, 1, 2, 3, 4, 5]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "size", "26" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "empty", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "hash", "13455" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "it", "0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5", "ta", "0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280,1,2,3,4,5" },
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
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "str", "[0, 64, 128, 192, 256, 320, 384, 448, 512, 576, 640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280]" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "size", "21" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "empty", "false" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "hash", "13440" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "it", "0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280" },
    { "new;a:0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280", "ta", "0,64,128,192,256,320,384,448,512,576,640,704,768,832,896,960,1024,1088,1152,1216,1280" },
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
    { "new;a:5,10,15,20,25,30", "str", "[5, 10, 15, 20, 25, 30]" },
    { "new;a:5,10,15,20,25,30", "size", "6" },
    { "new;a:5,10,15,20,25,30", "empty", "false" },
    { "new;a:5,10,15,20,25,30", "hash", "105" },
    { "new;a:5,10,15,20,25,30", "it", "5,10,15,20,25,30" },
    { "new;a:5,10,15,20,25,30", "ta", "5,10,15,20,25,30" },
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
    { "new;a:1,2,3;rm:1;a:1", "str", "[2, 3, 1]" },
    { "new;a:1,2,3;rm:1;a:1", "size", "3" },
    { "new;a:1,2,3;rm:1;a:1", "empty", "false" },
    { "new;a:1,2,3;rm:1;a:1", "hash", "6" },
    { "new;a:1,2,3;rm:1;a:1", "it", "2,3,1" },
    { "new;a:1,2,3;rm:1;a:1", "ta", "2,3,1" },
    { "new;a:1,2,3;rm:1;a:1", "eqself", "true" },
    { "new;a:1,2,3;rm:1;a:1", "has:0", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:1", "true" },
    { "new;a:1,2,3;rm:1;a:1", "has:2", "true" },
    { "new;a:1,2,3;rm:1;a:1", "has:3", "true" },
    { "new;a:1,2,3;rm:1;a:1", "has:4", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:5", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:9", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:16", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:17", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:-1", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:-2", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:1000000", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:21", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:37", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:64", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:128", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:30", "false" },
    { "new;a:1,2,3;rm:1;a:1", "has:40", "false" },
    { "new;a:1,2,3;rm:1;a:1", "cal:1,2", "true" },
    { "new;a:1,2,3;rm:1;a:1", "cal:1,9", "false" },
    { "new;a:1,2,3;rm:1;a:1", "cal:", "true" },
    { "new;a:1,2,3;rm:1;a:1", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;a:1", "cal:1,2,3", "true" },
    { "new;a:1,2,3;rm:1;a:1", "cal:2,3", "true" },
    { "new;a:1,2,3;rm:1;a:1", "do:a:1", "false" },
    { "new;a:1,2,3;rm:1;a:1", "do:a:~", "true" },
    { "new;a:1,2,3;rm:1;a:1", "do:a:9", "true" },
    { "new;a:1,2,3;rm:1;a:1", "do:rm:1", "true" },
    { "new;a:1,2,3;rm:1;a:1", "do:rm:~", "false" },
    { "new;a:1,2,3;rm:1;a:1", "do:rm:9", "false" },
    { "new;a:1,2,3;rm:1;a:1", "do:cl", "done" },
    { "new;a:1,2,3;rm:1;a:1", "do:ar:1,2", "false" },
    { "new;a:1,2,3;rm:1;a:1", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;a:1", "do:rmal:1", "true" },
    { "new;a:1,2,3;rm:1;a:1", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;a:1", "do:ral:1", "true" },
    { "new;a:1,2,3;rm:1;a:1", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:2;a:2", "str", "[1, 3, 2]" },
    { "new;a:1,2,3;rm:2;a:2", "size", "3" },
    { "new;a:1,2,3;rm:2;a:2", "empty", "false" },
    { "new;a:1,2,3;rm:2;a:2", "hash", "6" },
    { "new;a:1,2,3;rm:2;a:2", "it", "1,3,2" },
    { "new;a:1,2,3;rm:2;a:2", "ta", "1,3,2" },
    { "new;a:1,2,3;rm:2;a:2", "eqself", "true" },
    { "new;a:1,2,3;rm:2;a:2", "has:0", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:1", "true" },
    { "new;a:1,2,3;rm:2;a:2", "has:2", "true" },
    { "new;a:1,2,3;rm:2;a:2", "has:3", "true" },
    { "new;a:1,2,3;rm:2;a:2", "has:4", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:5", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:9", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:16", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:17", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:-1", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:-2", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:1000000", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:21", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:37", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:64", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:128", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:30", "false" },
    { "new;a:1,2,3;rm:2;a:2", "has:40", "false" },
    { "new;a:1,2,3;rm:2;a:2", "cal:1,2", "true" },
    { "new;a:1,2,3;rm:2;a:2", "cal:1,9", "false" },
    { "new;a:1,2,3;rm:2;a:2", "cal:", "true" },
    { "new;a:1,2,3;rm:2;a:2", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:2;a:2", "cal:1,2,3", "true" },
    { "new;a:1,2,3;rm:2;a:2", "cal:2,3", "true" },
    { "new;a:1,2,3;rm:2;a:2", "do:a:1", "false" },
    { "new;a:1,2,3;rm:2;a:2", "do:a:~", "true" },
    { "new;a:1,2,3;rm:2;a:2", "do:a:9", "true" },
    { "new;a:1,2,3;rm:2;a:2", "do:rm:1", "true" },
    { "new;a:1,2,3;rm:2;a:2", "do:rm:~", "false" },
    { "new;a:1,2,3;rm:2;a:2", "do:rm:9", "false" },
    { "new;a:1,2,3;rm:2;a:2", "do:cl", "done" },
    { "new;a:1,2,3;rm:2;a:2", "do:ar:1,2", "false" },
    { "new;a:1,2,3;rm:2;a:2", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:2;a:2", "do:rmal:1", "true" },
    { "new;a:1,2,3;rm:2;a:2", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:2;a:2", "do:ral:1", "true" },
    { "new;a:1,2,3;rm:2;a:2", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:3;a:3", "str", "[1, 2, 3]" },
    { "new;a:1,2,3;rm:3;a:3", "size", "3" },
    { "new;a:1,2,3;rm:3;a:3", "empty", "false" },
    { "new;a:1,2,3;rm:3;a:3", "hash", "6" },
    { "new;a:1,2,3;rm:3;a:3", "it", "1,2,3" },
    { "new;a:1,2,3;rm:3;a:3", "ta", "1,2,3" },
    { "new;a:1,2,3;rm:3;a:3", "eqself", "true" },
    { "new;a:1,2,3;rm:3;a:3", "has:0", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:1", "true" },
    { "new;a:1,2,3;rm:3;a:3", "has:2", "true" },
    { "new;a:1,2,3;rm:3;a:3", "has:3", "true" },
    { "new;a:1,2,3;rm:3;a:3", "has:4", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:5", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:9", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:16", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:17", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:-1", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:-2", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:1000000", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:21", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:37", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:64", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:128", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:30", "false" },
    { "new;a:1,2,3;rm:3;a:3", "has:40", "false" },
    { "new;a:1,2,3;rm:3;a:3", "cal:1,2", "true" },
    { "new;a:1,2,3;rm:3;a:3", "cal:1,9", "false" },
    { "new;a:1,2,3;rm:3;a:3", "cal:", "true" },
    { "new;a:1,2,3;rm:3;a:3", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:3;a:3", "cal:1,2,3", "true" },
    { "new;a:1,2,3;rm:3;a:3", "cal:2,3", "true" },
    { "new;a:1,2,3;rm:3;a:3", "do:a:1", "false" },
    { "new;a:1,2,3;rm:3;a:3", "do:a:~", "true" },
    { "new;a:1,2,3;rm:3;a:3", "do:a:9", "true" },
    { "new;a:1,2,3;rm:3;a:3", "do:rm:1", "true" },
    { "new;a:1,2,3;rm:3;a:3", "do:rm:~", "false" },
    { "new;a:1,2,3;rm:3;a:3", "do:rm:9", "false" },
    { "new;a:1,2,3;rm:3;a:3", "do:cl", "done" },
    { "new;a:1,2,3;rm:3;a:3", "do:ar:1,2", "false" },
    { "new;a:1,2,3;rm:3;a:3", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:3;a:3", "do:rmal:1", "true" },
    { "new;a:1,2,3;rm:3;a:3", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:3;a:3", "do:ral:1", "true" },
    { "new;a:1,2,3;rm:3;a:3", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;a:9", "str", "[2, 3, 9]" },
    { "new;a:1,2,3;rm:1;a:9", "size", "3" },
    { "new;a:1,2,3;rm:1;a:9", "empty", "false" },
    { "new;a:1,2,3;rm:1;a:9", "hash", "14" },
    { "new;a:1,2,3;rm:1;a:9", "it", "2,3,9" },
    { "new;a:1,2,3;rm:1;a:9", "ta", "2,3,9" },
    { "new;a:1,2,3;rm:1;a:9", "eqself", "true" },
    { "new;a:1,2,3;rm:1;a:9", "has:0", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:1", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:2", "true" },
    { "new;a:1,2,3;rm:1;a:9", "has:3", "true" },
    { "new;a:1,2,3;rm:1;a:9", "has:4", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:5", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:9", "true" },
    { "new;a:1,2,3;rm:1;a:9", "has:16", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:17", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:-1", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:-2", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:1000000", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:21", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:37", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:64", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:128", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:30", "false" },
    { "new;a:1,2,3;rm:1;a:9", "has:40", "false" },
    { "new;a:1,2,3;rm:1;a:9", "cal:1,2", "false" },
    { "new;a:1,2,3;rm:1;a:9", "cal:1,9", "false" },
    { "new;a:1,2,3;rm:1;a:9", "cal:", "true" },
    { "new;a:1,2,3;rm:1;a:9", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;a:9", "cal:1,2,3", "false" },
    { "new;a:1,2,3;rm:1;a:9", "cal:2,3", "true" },
    { "new;a:1,2,3;rm:1;a:9", "do:a:1", "true" },
    { "new;a:1,2,3;rm:1;a:9", "do:a:~", "true" },
    { "new;a:1,2,3;rm:1;a:9", "do:a:9", "false" },
    { "new;a:1,2,3;rm:1;a:9", "do:rm:1", "false" },
    { "new;a:1,2,3;rm:1;a:9", "do:rm:~", "false" },
    { "new;a:1,2,3;rm:1;a:9", "do:rm:9", "true" },
    { "new;a:1,2,3;rm:1;a:9", "do:cl", "done" },
    { "new;a:1,2,3;rm:1;a:9", "do:ar:1,2", "true" },
    { "new;a:1,2,3;rm:1;a:9", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;a:9", "do:rmal:1", "false" },
    { "new;a:1,2,3;rm:1;a:9", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rm:1;a:9", "do:ral:1", "true" },
    { "new;a:1,2,3;rm:1;a:9", "do:ral:~", "!NullPointerException" },
    { "col:3,1,2", "str", "[3, 1, 2]" },
    { "col:3,1,2", "size", "3" },
    { "col:3,1,2", "empty", "false" },
    { "col:3,1,2", "hash", "6" },
    { "col:3,1,2", "it", "3,1,2" },
    { "col:3,1,2", "ta", "3,1,2" },
    { "col:3,1,2", "eqself", "true" },
    { "col:3,1,2", "has:0", "false" },
    { "col:3,1,2", "has:1", "true" },
    { "col:3,1,2", "has:2", "true" },
    { "col:3,1,2", "has:3", "true" },
    { "col:3,1,2", "has:4", "false" },
    { "col:3,1,2", "has:5", "false" },
    { "col:3,1,2", "has:9", "false" },
    { "col:3,1,2", "has:16", "false" },
    { "col:3,1,2", "has:17", "false" },
    { "col:3,1,2", "has:-1", "false" },
    { "col:3,1,2", "has:-2", "false" },
    { "col:3,1,2", "has:1000000", "false" },
    { "col:3,1,2", "has:21", "false" },
    { "col:3,1,2", "has:37", "false" },
    { "col:3,1,2", "has:64", "false" },
    { "col:3,1,2", "has:128", "false" },
    { "col:3,1,2", "has:30", "false" },
    { "col:3,1,2", "has:40", "false" },
    { "col:3,1,2", "cal:1,2", "true" },
    { "col:3,1,2", "cal:1,9", "false" },
    { "col:3,1,2", "cal:", "true" },
    { "col:3,1,2", "cal:~", "!NullPointerException" },
    { "col:3,1,2", "cal:1,2,3", "true" },
    { "col:3,1,2", "cal:2,3", "true" },
    { "col:3,1,2", "do:a:1", "false" },
    { "col:3,1,2", "do:a:~", "true" },
    { "col:3,1,2", "do:a:9", "true" },
    { "col:3,1,2", "do:rm:1", "true" },
    { "col:3,1,2", "do:rm:~", "false" },
    { "col:3,1,2", "do:rm:9", "false" },
    { "col:3,1,2", "do:cl", "done" },
    { "col:3,1,2", "do:ar:1,2", "false" },
    { "col:3,1,2", "do:ar:~", "!NullPointerException" },
    { "col:3,1,2", "do:rmal:1", "true" },
    { "col:3,1,2", "do:rmal:~", "!NullPointerException" },
    { "col:3,1,2", "do:ral:1", "true" },
    { "col:3,1,2", "do:ral:~", "!NullPointerException" },
    { "col:5,4,3,2,1", "str", "[5, 4, 3, 2, 1]" },
    { "col:5,4,3,2,1", "size", "5" },
    { "col:5,4,3,2,1", "empty", "false" },
    { "col:5,4,3,2,1", "hash", "15" },
    { "col:5,4,3,2,1", "it", "5,4,3,2,1" },
    { "col:5,4,3,2,1", "ta", "5,4,3,2,1" },
    { "col:5,4,3,2,1", "eqself", "true" },
    { "col:5,4,3,2,1", "has:0", "false" },
    { "col:5,4,3,2,1", "has:1", "true" },
    { "col:5,4,3,2,1", "has:2", "true" },
    { "col:5,4,3,2,1", "has:3", "true" },
    { "col:5,4,3,2,1", "has:4", "true" },
    { "col:5,4,3,2,1", "has:5", "true" },
    { "col:5,4,3,2,1", "has:9", "false" },
    { "col:5,4,3,2,1", "has:16", "false" },
    { "col:5,4,3,2,1", "has:17", "false" },
    { "col:5,4,3,2,1", "has:-1", "false" },
    { "col:5,4,3,2,1", "has:-2", "false" },
    { "col:5,4,3,2,1", "has:1000000", "false" },
    { "col:5,4,3,2,1", "has:21", "false" },
    { "col:5,4,3,2,1", "has:37", "false" },
    { "col:5,4,3,2,1", "has:64", "false" },
    { "col:5,4,3,2,1", "has:128", "false" },
    { "col:5,4,3,2,1", "has:30", "false" },
    { "col:5,4,3,2,1", "has:40", "false" },
    { "col:5,4,3,2,1", "cal:1,2", "true" },
    { "col:5,4,3,2,1", "cal:1,9", "false" },
    { "col:5,4,3,2,1", "cal:", "true" },
    { "col:5,4,3,2,1", "cal:~", "!NullPointerException" },
    { "col:5,4,3,2,1", "cal:1,2,3", "true" },
    { "col:5,4,3,2,1", "cal:2,3", "true" },
    { "col:5,4,3,2,1", "do:a:1", "false" },
    { "col:5,4,3,2,1", "do:a:~", "true" },
    { "col:5,4,3,2,1", "do:a:9", "true" },
    { "col:5,4,3,2,1", "do:rm:1", "true" },
    { "col:5,4,3,2,1", "do:rm:~", "false" },
    { "col:5,4,3,2,1", "do:rm:9", "false" },
    { "col:5,4,3,2,1", "do:cl", "done" },
    { "col:5,4,3,2,1", "do:ar:1,2", "false" },
    { "col:5,4,3,2,1", "do:ar:~", "!NullPointerException" },
    { "col:5,4,3,2,1", "do:rmal:1", "true" },
    { "col:5,4,3,2,1", "do:rmal:~", "!NullPointerException" },
    { "col:5,4,3,2,1", "do:ral:1", "true" },
    { "col:5,4,3,2,1", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:2;a:2", "str", "[1, 3, 2]" },
    { "new;a:1,2,3;rmal:2;a:2", "size", "3" },
    { "new;a:1,2,3;rmal:2;a:2", "empty", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "hash", "6" },
    { "new;a:1,2,3;rmal:2;a:2", "it", "1,3,2" },
    { "new;a:1,2,3;rmal:2;a:2", "ta", "1,3,2" },
    { "new;a:1,2,3;rmal:2;a:2", "eqself", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "has:0", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:1", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "has:2", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "has:3", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "has:4", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:5", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:9", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:16", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:17", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:-1", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:-2", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:1000000", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:21", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:37", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:64", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:128", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:30", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "has:40", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "cal:1,2", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "cal:1,9", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "cal:", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:2;a:2", "cal:1,2,3", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "cal:2,3", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "do:a:1", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "do:a:~", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "do:a:9", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "do:rm:1", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "do:rm:~", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "do:rm:9", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "do:cl", "done" },
    { "new;a:1,2,3;rmal:2;a:2", "do:ar:1,2", "false" },
    { "new;a:1,2,3;rmal:2;a:2", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:2;a:2", "do:rmal:1", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;rmal:2;a:2", "do:ral:1", "true" },
    { "new;a:1,2,3;rmal:2;a:2", "do:ral:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2;a:1", "str", "[1, 2]" },
    { "new;a:1,2,3;ral:1,2;a:1", "size", "2" },
    { "new;a:1,2,3;ral:1,2;a:1", "empty", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "hash", "3" },
    { "new;a:1,2,3;ral:1,2;a:1", "it", "1,2" },
    { "new;a:1,2,3;ral:1,2;a:1", "ta", "1,2" },
    { "new;a:1,2,3;ral:1,2;a:1", "eqself", "true" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:0", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:1", "true" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:2", "true" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:3", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:4", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:5", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:9", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:16", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:17", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:-1", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:-2", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:1000000", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:21", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:37", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:64", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:128", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:30", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "has:40", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "cal:1,2", "true" },
    { "new;a:1,2,3;ral:1,2;a:1", "cal:1,9", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "cal:", "true" },
    { "new;a:1,2,3;ral:1,2;a:1", "cal:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2;a:1", "cal:1,2,3", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "cal:2,3", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:a:1", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:a:~", "true" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:a:9", "true" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:rm:1", "true" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:rm:~", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:rm:9", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:cl", "done" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:ar:1,2", "false" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:ar:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:rmal:1", "true" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:rmal:~", "!NullPointerException" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:ral:1", "true" },
    { "new;a:1,2,3;ral:1,2;a:1", "do:ral:~", "!NullPointerException" },
    { "newc:16,0.75;a:5,3,1,9,17", "str", "[5, 3, 1, 9, 17]" },
    { "newc:16,0.75;a:5,3,1,9,17", "size", "5" },
    { "newc:16,0.75;a:5,3,1,9,17", "empty", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "hash", "35" },
    { "newc:16,0.75;a:5,3,1,9,17", "it", "5,3,1,9,17" },
    { "newc:16,0.75;a:5,3,1,9,17", "ta", "5,3,1,9,17" },
    { "newc:16,0.75;a:5,3,1,9,17", "eqself", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:0", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:1", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:2", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:3", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:4", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:5", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:9", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:16", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:17", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:-1", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:-2", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:1000000", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:21", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:37", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:64", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:128", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:30", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "has:40", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "cal:1,2", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "cal:1,9", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "cal:", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "cal:~", "!NullPointerException" },
    { "newc:16,0.75;a:5,3,1,9,17", "cal:1,2,3", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "cal:2,3", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:a:1", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:a:~", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:a:9", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:rm:1", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:rm:~", "false" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:rm:9", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:cl", "done" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:ar:1,2", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:ar:~", "!NullPointerException" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:rmal:1", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:rmal:~", "!NullPointerException" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:ral:1", "true" },
    { "newc:16,0.75;a:5,3,1,9,17", "do:ral:~", "!NullPointerException" },
    { "newc:4,0.5;a:9,5,1,17,3", "str", "[9, 5, 1, 17, 3]" },
    { "newc:4,0.5;a:9,5,1,17,3", "size", "5" },
    { "newc:4,0.5;a:9,5,1,17,3", "empty", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "hash", "35" },
    { "newc:4,0.5;a:9,5,1,17,3", "it", "9,5,1,17,3" },
    { "newc:4,0.5;a:9,5,1,17,3", "ta", "9,5,1,17,3" },
    { "newc:4,0.5;a:9,5,1,17,3", "eqself", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:0", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:1", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:2", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:3", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:4", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:5", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:9", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:16", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:17", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:-1", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:-2", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:1000000", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:21", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:37", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:64", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:128", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:30", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "has:40", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "cal:1,2", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "cal:1,9", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "cal:", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "cal:~", "!NullPointerException" },
    { "newc:4,0.5;a:9,5,1,17,3", "cal:1,2,3", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "cal:2,3", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:a:1", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:a:~", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:a:9", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:rm:1", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:rm:~", "false" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:rm:9", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:cl", "done" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:ar:1,2", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:ar:~", "!NullPointerException" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:rmal:1", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:rmal:~", "!NullPointerException" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:ral:1", "true" },
    { "newc:4,0.5;a:9,5,1,17,3", "do:ral:~", "!NullPointerException" },
    { "newc:16,2;a:17,9,5,3,1", "str", "[17, 9, 5, 3, 1]" },
    { "newc:16,2;a:17,9,5,3,1", "size", "5" },
    { "newc:16,2;a:17,9,5,3,1", "empty", "false" },
    { "newc:16,2;a:17,9,5,3,1", "hash", "35" },
    { "newc:16,2;a:17,9,5,3,1", "it", "17,9,5,3,1" },
    { "newc:16,2;a:17,9,5,3,1", "ta", "17,9,5,3,1" },
    { "newc:16,2;a:17,9,5,3,1", "eqself", "true" },
    { "newc:16,2;a:17,9,5,3,1", "has:0", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:1", "true" },
    { "newc:16,2;a:17,9,5,3,1", "has:2", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:3", "true" },
    { "newc:16,2;a:17,9,5,3,1", "has:4", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:5", "true" },
    { "newc:16,2;a:17,9,5,3,1", "has:9", "true" },
    { "newc:16,2;a:17,9,5,3,1", "has:16", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:17", "true" },
    { "newc:16,2;a:17,9,5,3,1", "has:-1", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:-2", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:1000000", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:21", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:37", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:64", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:128", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:30", "false" },
    { "newc:16,2;a:17,9,5,3,1", "has:40", "false" },
    { "newc:16,2;a:17,9,5,3,1", "cal:1,2", "false" },
    { "newc:16,2;a:17,9,5,3,1", "cal:1,9", "true" },
    { "newc:16,2;a:17,9,5,3,1", "cal:", "true" },
    { "newc:16,2;a:17,9,5,3,1", "cal:~", "!NullPointerException" },
    { "newc:16,2;a:17,9,5,3,1", "cal:1,2,3", "false" },
    { "newc:16,2;a:17,9,5,3,1", "cal:2,3", "false" },
    { "newc:16,2;a:17,9,5,3,1", "do:a:1", "false" },
    { "newc:16,2;a:17,9,5,3,1", "do:a:~", "true" },
    { "newc:16,2;a:17,9,5,3,1", "do:a:9", "false" },
    { "newc:16,2;a:17,9,5,3,1", "do:rm:1", "true" },
    { "newc:16,2;a:17,9,5,3,1", "do:rm:~", "false" },
    { "newc:16,2;a:17,9,5,3,1", "do:rm:9", "true" },
    { "newc:16,2;a:17,9,5,3,1", "do:cl", "done" },
    { "newc:16,2;a:17,9,5,3,1", "do:ar:1,2", "true" },
    { "newc:16,2;a:17,9,5,3,1", "do:ar:~", "!NullPointerException" },
    { "newc:16,2;a:17,9,5,3,1", "do:rmal:1", "true" },
    { "newc:16,2;a:17,9,5,3,1", "do:rmal:~", "!NullPointerException" },
    { "newc:16,2;a:17,9,5,3,1", "do:ral:1", "true" },
    { "newc:16,2;a:17,9,5,3,1", "do:ral:~", "!NullPointerException" },
};


//---- What java answered, asked of this set ------------------------------

static const Integer LHS_ROWS_LEN = sizeof(LHS_ROWS)/sizeof(LHS_ROWS[0]);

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

/** "1" -> a boxed 1; "~" is the handle that is not there. */
static AutoPtr<IInterface> BoxFromToken(
    /* [in] */ const char* t)
{
    if (strcmp(t, "~") == 0) {
        return AutoPtr<IInterface>(nullptr);
    }
    return CoreUtils::Box((Integer) atoi(t));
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

/** "1,2,3" builds a CArrayList; "~" is the one not there. */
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

/** One op applied to s. "" went through, "!Xxx" was refused, otherwise
    what it handed back. */
static String DoOp(
    /* [in] */ ISet* s,
    /* [in] */ const char* op)
{
    if (s == nullptr) {
        return String("");
    }
    const char* colon = strchr(op, ':');
    String tag = colon ? String(op, (Integer)(colon - op)) : String(op);
    String tail = colon ? String(colon + 1) : String("");
    if (tag.Equals(String("a"))) {
        String prev = String("");
        for (const char* p = tail.string(); ; ) {
            const char* q = strchr(p, ',');
            Integer len = q ? (Integer)(q - p) : (Integer)strlen(p);
            char buf[32];
            if (len >= (Integer)sizeof(buf)) {
                len = (Integer)sizeof(buf) - 1;
            }
            memcpy(buf, p, len);
            buf[len] = 0;
            Boolean changed = false;
            ECode ec = s->Add(BoxFromToken(buf), &changed);
            if (FAILED(ec)) {
                return NameOf(ec);
            }
            prev = String(changed ? "true" : "false");
            if (!q) {
                break;
            }
            p = q + 1;
        }
        return prev;
    }
    if (tag.Equals(String("rm"))) {
        String prev = String("");
        for (const char* p = tail.string(); ; ) {
            const char* q = strchr(p, ',');
            Integer len = q ? (Integer)(q - p) : (Integer)strlen(p);
            char buf[32];
            if (len >= (Integer)sizeof(buf)) {
                len = (Integer)sizeof(buf) - 1;
            }
            memcpy(buf, p, len);
            buf[len] = 0;
            Boolean contained = false;
            ECode ec = s->Remove(BoxFromToken(buf), &contained);
            if (FAILED(ec)) {
                return NameOf(ec);
            }
            prev = String(contained ? "true" : "false");
            if (!q) {
                break;
            }
            p = q + 1;
        }
        return prev;
    }
    if (tag.Equals(String("ar")) || tag.Equals(String("rmal"))
            || tag.Equals(String("ral"))) {
        AutoPtr<ICollection> c;
        ECode ec = ListOf(tail.string(), c);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        Boolean changed = false;
        if (tag.Equals(String("ar"))) {
            ec = s->AddAll(c, &changed);
        } else if (tag.Equals(String("rmal"))) {
            ec = s->RemoveAll(c, &changed);
        } else {
            ec = s->RetainAll(c, &changed);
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

/** Builds a LinkedHashSet from a spec. "" all the way; "!Xxx" means some op
    was refused on the way. */
static String Build(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<ILinkedHashSet>& out)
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
                ec = CLinkedHashSet::New(IID_ILinkedHashSet, (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else if (tag.Equals(String("newc"))) {
                Integer c = tail.IndexOf(',');
                if (c < 0) {
                    ec = CLinkedHashSet::New((Integer) atoi(tail.string()),
                            IID_ILinkedHashSet, (IInterface**)&out);
                } else {
                    String lf = tail.Substring(c + 1);
                    Float f = lf.Equals(String("n")) ?
                            std::numeric_limits<Float>::quiet_NaN() :
                            (Float) atof(lf.string());
                    ec = CLinkedHashSet::New(
                            (Integer) atoi(tail.Substring(0, c).string()), f,
                            IID_ILinkedHashSet, (IInterface**)&out);
                }
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else if (tag.Equals(String("col"))) {
                AutoPtr<ICollection> src;
                ec = ListOf(tail.string(), src);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
                ec = CLinkedHashSet::New(src, IID_ILinkedHashSet,
                        (IInterface**)&out);
                if (FAILED(ec)) {
                    return NameOf(ec);
                }
            } else {
                String r = DoOp(ISet::Probe(out), one.string());
                if (r.StartsWith(String("!"))) {
                    return r;
                }
            }
        }
        i = end < len ? end + 1 : len;
    }
    return String("");
}

/** What a walk over s hands back, in that order. */
static String SayWalk(
    /* [in] */ ISet* s)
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

/** What s hands out as an array, in that order. */
static String SayArray(
    /* [in] */ ISet* s)
{
    Array<IInterface*>* held = nullptr;
    if (FAILED(s->ToArray(&held))) {
        return String("!ToArrayFailure");
    }
    Array<IInterface*> objs;
    if (nullptr != held) {
        objs = *held;
        delete held;
    }
    String out = String("");
    for (Integer i = 0; i < objs.GetLength(); i++) {
        if (out.GetLength() > 0) {
            out = out + String(",");
        }
        out = out + SayBoxed(objs[i]);
    }
    return out;
}

static String OneAnswer(
    /* [in] */ ISet* s,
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
        ec = s->ContainsAll(c, r);
        if (FAILED(ec)) {
            return NameOf(ec);
        }
        return String(r ? "true" : "false");
    }
    return String("!UnknownAsk");
}

/**
 * Every row of what java answered for a set that keeps the order its elements
 * were put in, /home/xilong/hd8t/tmp/jprobe/lhs60.txt, asked of this one.
 */
TEST(LinkedHashSetTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes)
{
    for (Integer i = 0;  i < LHS_ROWS_LEN;  i++) {
        AutoPtr<ILinkedHashSet> set;
        String trouble = Build(LHS_ROWS[i].spec, set);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        }
        else if (strncmp(LHS_ROWS[i].ask, "do:", 3) == 0) {
            got = DoOp(ISet::Probe(set), LHS_ROWS[i].ask + 3);
            if (got.GetLength() == 0) {
                got = String("done");
            }
        }
        else {
            got = OneAnswer(ISet::Probe(set), LHS_ROWS[i].ask);
        }
        String expected(LHS_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected))
                << "spec=" << LHS_ROWS[i].spec
                << " ask=" << LHS_ROWS[i].ask
                << " expected=" << LHS_ROWS[i].answer
                << " got=" << got.string();
    }
}

