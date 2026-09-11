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
#include "como.util.CLinkedHashSet.h"
#include "como.util.ICollection.h"
#include "como.util.IIterator.h"
#include "como.util.ILinkedHashSet.h"
#include "como.util.ISet.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::core::CoreUtils;
using como::core::ICharSequence;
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

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
