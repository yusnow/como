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
#include "como.util.ICollection.h"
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
using como::util::ICollection;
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
