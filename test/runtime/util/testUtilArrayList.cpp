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

#include <gtest/gtest.h>

#include <type_traits>

#include <comosp.h>
#include "arraylist.h"

using namespace como;

/**
 * ArrayList is what the runtime keeps its lists of workers, of death
 * recipients and of component paths in, and it had nothing that asked it a
 * question: it is a template, so only what a caller instantiates is ever
 * compiled, and a mistake in a part nobody calls is a mistake that waits.
 *
 * What it is asked about here is a pointer it does not own - DeleteFunc is
 * answered for nothing that is not a COM interface - so the entries can be
 * things on the stack, and the number of them that is still standing is a
 * thing this file can count for itself.
 */
struct Entry {
    int number;
};

static Entry entries[2000];

static ArrayList<Entry*>* MakeListFilledWith(Long howMany, Long initCap = 10)
{
    ArrayList<Entry*>* list = new ArrayList<Entry*>(initCap);

    for (Long i = 0;  i < howMany;  i++) {
        entries[i].number = static_cast<int>(i);
        EXPECT_TRUE(list->Add(&entries[i]));
    }

    return list;
}

TEST(ArrayList, WhatIsPutInIsWhatIsGotBack)
{
    ArrayList<Entry*> list;

    EXPECT_EQ(0, list.GetSize());
    EXPECT_TRUE(nullptr == list.Get(0));

    for (Long i = 0;  i < 3;  i++) {
        entries[i].number = static_cast<int>(i) + 100;
        EXPECT_TRUE(list.Add(&entries[i]));
    }

    EXPECT_EQ(3, list.GetSize());

    for (Long i = 0;  i < 3;  i++) {
        Entry* got = list.Get(i);

        ASSERT_TRUE(nullptr != got);
        EXPECT_EQ(static_cast<int>(i) + 100, got->number);
    }
}

TEST(ArrayList, MoreThanThereWasAskedForRoomForAtFirst)
{
    /**
     * Two is what it is given room for, and a thousand is what is put in it:
     * the room is asked for again as it runs out, and the entries it was
     * given first are still the entries it answers with after.
     */
    ArrayList<Entry*> list(2);

    for (Long i = 0;  i < 1000;  i++) {
        entries[i].number = static_cast<int>(i);
        EXPECT_TRUE(list.Add(&entries[i]));
    }

    EXPECT_EQ(1000, list.GetSize());

    for (Long i = 0;  i < 1000;  i++) {
        Entry* got = list.Get(i);

        ASSERT_TRUE(nullptr != got);
        EXPECT_EQ(&entries[i], got);
    }
}

TEST(ArrayList, WhatIsAskedOfAPlaceItDoesNotHave)
{
    ArrayList<Entry*>* list = MakeListFilledWith(5);

    EXPECT_TRUE(nullptr == list->Get(-1));
    EXPECT_TRUE(nullptr == list->Get(5));
    EXPECT_TRUE(nullptr == list->Get(6));
    EXPECT_TRUE(nullptr == list->Get(1000));

    delete list;
}

TEST(ArrayList, WhatTakingOneOutOfTheMiddleLeaves)
{
    ArrayList<Entry*>* list = MakeListFilledWith(5);

    // 0 1 2 3 4
    list->Remove(2);

    EXPECT_EQ(4, list->GetSize());
    EXPECT_EQ(&entries[0], list->Get(0));
    EXPECT_EQ(&entries[1], list->Get(1));
    EXPECT_EQ(&entries[3], list->Get(2));
    EXPECT_EQ(&entries[4], list->Get(3));
    EXPECT_TRUE(nullptr == list->Get(4));

    delete list;
}

TEST(ArrayList, WhatTakingTheFirstAndTheLastOutLeaves)
{
    ArrayList<Entry*>* list = MakeListFilledWith(4);

    list->Remove(0);

    EXPECT_EQ(3, list->GetSize());
    EXPECT_EQ(&entries[1], list->Get(0));
    EXPECT_EQ(&entries[2], list->Get(1));
    EXPECT_EQ(&entries[3], list->Get(2));

    list->Remove(list->GetSize() - 1);

    EXPECT_EQ(2, list->GetSize());
    EXPECT_EQ(&entries[1], list->Get(0));
    EXPECT_EQ(&entries[2], list->Get(1));

    delete list;
}

TEST(ArrayList, ATakenOutPlaceThatIsNotOneItHasIsLeftAlone)
{
    ArrayList<Entry*>* list = MakeListFilledWith(3);

    list->Remove(-1);
    EXPECT_EQ(3, list->GetSize());

    list->Remove(3);
    EXPECT_EQ(3, list->GetSize());

    EXPECT_EQ(&entries[0], list->Get(0));
    EXPECT_EQ(&entries[1], list->Get(1));
    EXPECT_EQ(&entries[2], list->Get(2));

    delete list;
}

TEST(ArrayList, WhatIsPutInAfterAllOfItWasTakenOut)
{
    ArrayList<Entry*> list(3);

    for (Long i = 0;  i < 3;  i++) {
        EXPECT_TRUE(list.Add(&entries[i]));
    }

    list.Remove(0);
    list.Remove(0);
    list.Remove(0);

    EXPECT_EQ(0, list.GetSize());

    for (Long i = 0;  i < 10;  i++) {
        EXPECT_TRUE(list.Add(&entries[i]));
    }

    EXPECT_EQ(10, list.GetSize());
    EXPECT_EQ(&entries[9], list.Get(9));
}

TEST(ArrayList, TakenOutAndPutBackInTurnAbout)
{
    ArrayList<Entry*> list(2);

    /**
     * A thousand rounds of two in, one out: the room is asked for again and
     * again, and what is answered has to be what was put in, in the order it
     * was put in.
     */
    for (Long round = 0;  round < 1000;  round++) {
        EXPECT_TRUE(list.Add(&entries[0]));
        EXPECT_TRUE(list.Add(&entries[1]));
        EXPECT_EQ(2, list.GetSize());
        EXPECT_EQ(&entries[0], list.Get(0));
        EXPECT_EQ(&entries[1], list.Get(1));

        list.Remove(1);
        list.Remove(0);

        EXPECT_EQ(0, list.GetSize());
    }
}

/**
 * The array is what this list owns and frees when it is gone, and nothing in
 * it says who else is holding it: two of them holding the same entries is two
 * of them freeing the same entries. So it is not given to be copied, and that
 * is what is written down here.
 */
TEST(ArrayList, NotGivenToBeCopied)
{
    EXPECT_FALSE(std::is_copy_constructible<ArrayList<Entry*>>::value);
    EXPECT_FALSE(std::is_copy_assignable<ArrayList<Entry*>>::value);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);

    return RUN_ALL_TESTS();
}
