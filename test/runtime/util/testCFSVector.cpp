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

#include <cstdint>

// ComoFunctionSafetyObject.cpp is compiled into this binary: it is only
// compiled into comort.so when COMO_FUNCTION_SAFETY is enable, and CFSO_VECTOR
// is not exported from it in any case.
#include <ComoFunctionSafetyObject.h>

using namespace como;

/**
 * CFSO_VECTOR is the list every object that has an expiry is put into, and it
 * is a list of pointers it never asks anything of: what it does with them is
 * keep them, find them again and give them back. So what is put in it here can
 * be a number that is not none - a pointer to nothing at all is the one thing
 * it cannot be asked about, that being what an empty slot looks like - and
 * every question a caller has of it can be asked all the same.
 */
static ComoFunctionSafetyObject* EntryFor(int i)
{
    return reinterpret_cast<ComoFunctionSafetyObject*>(
                                static_cast<uintptr_t>(0x1000 + i * 16));
}

TEST(CFSVector, ANewOneIsEmpty)
{
    CFSO_VECTOR vector;

    EXPECT_EQ(-1, vector.cfso_find(EntryFor(0)));
    EXPECT_TRUE(nullptr == vector.cfso_get(0));
    EXPECT_TRUE(nullptr == vector.cfso_get(1));
}

/**
 * Which slot it went into is what cfso_push answers, and it used to answer 0
 * for every one of them that was not a slot given back: asked where its
 * object had gone, a caller was told the first one.
 */
TEST(CFSVector, WhereWhatWasPutInWent)
{
    CFSO_VECTOR vector;

    EXPECT_EQ(0, vector.cfso_push(EntryFor(0)));
    EXPECT_EQ(1, vector.cfso_push(EntryFor(1)));
    EXPECT_EQ(2, vector.cfso_push(EntryFor(2)));

    EXPECT_EQ(0, vector.cfso_find(EntryFor(0)));
    EXPECT_EQ(1, vector.cfso_find(EntryFor(1)));
    EXPECT_EQ(2, vector.cfso_find(EntryFor(2)));

    EXPECT_EQ(EntryFor(0), vector.cfso_get(0));
    EXPECT_EQ(EntryFor(1), vector.cfso_get(1));
    EXPECT_EQ(EntryFor(2), vector.cfso_get(2));
    EXPECT_TRUE(nullptr == vector.cfso_get(3));
}

/**
 * A slot that was given back is the one that is given out next.
 */
TEST(CFSVector, ASlotThatWasGivenBackIsTheOneGivenOutNext)
{
    CFSO_VECTOR vector;

    EXPECT_EQ(0, vector.cfso_push(EntryFor(0)));
    EXPECT_EQ(1, vector.cfso_push(EntryFor(1)));
    EXPECT_EQ(2, vector.cfso_push(EntryFor(2)));

    EXPECT_EQ(0, vector.cfso_del(1));
    EXPECT_TRUE(nullptr == vector.cfso_get(1));
    EXPECT_EQ(1, vector.cfso_push(EntryFor(3)));
    EXPECT_EQ(EntryFor(3), vector.cfso_get(1));

    EXPECT_EQ(0, vector.cfso_del(0));
    EXPECT_EQ(0, vector.cfso_push(EntryFor(4)));
    EXPECT_EQ(EntryFor(4), vector.cfso_get(0));

    /**
     * What is still in it is still what was put in it.
     */
    EXPECT_EQ(0, vector.cfso_find(EntryFor(4)));
    EXPECT_EQ(1, vector.cfso_find(EntryFor(3)));
    EXPECT_EQ(2, vector.cfso_find(EntryFor(2)));
    EXPECT_EQ(-1, vector.cfso_find(EntryFor(1)));
}

TEST(CFSVector, WhatIsAskedOfAPlaceItDoesNotHave)
{
    CFSO_VECTOR vector;

    EXPECT_EQ(-1, vector.cfso_del(0));

    EXPECT_EQ(0, vector.cfso_push(EntryFor(0)));

    EXPECT_EQ(-1, vector.cfso_del(1));
    EXPECT_EQ(0, vector.cfso_find(EntryFor(0)));
    EXPECT_TRUE(nullptr == vector.cfso_get(1));
}

/**
 * Three hundred is how many empty slots are written down, and there is
 * nowhere to write the one after that. Room is made by squeezing what is
 * still in it to the front, and the whole of what is behind them is room
 * again - nothing being given away, and nothing left behind in a slot no
 * one knows is free.
 */
TEST(CFSVector, MoreGivenBackThanThereIsRoomToWriteDown)
{
    CFSO_VECTOR vector;

    const int howMany = 400;
    const int givenBack = 301;

    for (int i = 0;  i < howMany;  i++) {
        EXPECT_EQ(i, vector.cfso_push(EntryFor(i)));
    }

    for (int i = 0;  i < givenBack;  i++) {
        EXPECT_EQ(0, vector.cfso_del(static_cast<unsigned int>(i)));
    }

    /**
     * What is left is the rest of them, in the order they were put in, and
     * moved to the front where there is room for them.
     */
    for (int i = givenBack;  i < howMany;  i++) {
        EXPECT_EQ(i - givenBack, vector.cfso_find(EntryFor(i)));
        EXPECT_EQ(EntryFor(i), vector.cfso_get(
                                static_cast<unsigned int>(i - givenBack)));
    }

    for (int i = 0;  i < givenBack;  i++) {
        EXPECT_EQ(-1, vector.cfso_find(EntryFor(i)));
    }

    /**
     * And the room that was made is the room that is given out next: one
     * more goes in at the end of what is there, not into a slot nobody can
     * say is free.
     */
    EXPECT_EQ(howMany - givenBack, vector.cfso_push(EntryFor(howMany)));
    EXPECT_EQ(EntryFor(howMany), vector.cfso_get(
                            static_cast<unsigned int>(howMany - givenBack)));

}

/**
 * What was squeezed once can be squeezed again: filled up a second time, and
 * more than there is room to write down given back out of that.
 */
TEST(CFSVector, SqueezedMoreThanOnce)
{
    CFSO_VECTOR vector;

    const int first = 400;
    const int second = 400;
    const int givenBack = 301;

    for (int i = 0;  i < first;  i++) {
        EXPECT_EQ(i, vector.cfso_push(EntryFor(i)));
    }
    for (int i = 0;  i < givenBack;  i++) {
        EXPECT_EQ(0, vector.cfso_del(static_cast<unsigned int>(i)));
    }

    // 99 of the first lot are left, at 0 .. 98; the second goes in after them
    for (int j = 0;  j < second;  j++) {
        EXPECT_EQ(99 + j, vector.cfso_push(EntryFor(1000 + j)));
    }

    for (int i = 0;  i < givenBack;  i++) {
        EXPECT_EQ(0, vector.cfso_del(static_cast<unsigned int>(i)));
    }

    /**
     * What is left is what is left of the second lot, and nothing at all of
     * the first: 99 of the first were at 0 .. 98 and 202 of the second were
     * at 99 .. 300, and every one of them was given back.
     */
    const int goneFromTheSecond = givenBack - 99;

    for (int j = goneFromTheSecond;  j < second;  j++) {
        EXPECT_EQ(j - goneFromTheSecond, vector.cfso_find(EntryFor(1000 + j)));
        EXPECT_EQ(EntryFor(1000 + j), vector.cfso_get(
                        static_cast<unsigned int>(j - goneFromTheSecond)));
    }
    EXPECT_TRUE(nullptr == vector.cfso_get(
                        static_cast<unsigned int>(second - goneFromTheSecond)));

    for (int i = 0;  i < first;  i++) {
        EXPECT_EQ(-1, vector.cfso_find(EntryFor(i)));
    }
}

/**
 * Taken out and put back in turn about, long enough to be more than the room
 * it was given at first: the room is asked for again, and what is answered
 * has to be what was put in.
 */
TEST(CFSVector, TakenOutAndPutBackInTurnAbout)
{
    CFSO_VECTOR vector;

    for (int round = 0;  round < 5000;  round++) {
        int where = vector.cfso_push(EntryFor(round));

        ASSERT_LE(0, where);
        EXPECT_EQ(EntryFor(round), vector.cfso_get(
                                        static_cast<unsigned int>(where)));
        EXPECT_EQ(where, vector.cfso_find(EntryFor(round)));

        EXPECT_EQ(0, vector.cfso_del(static_cast<unsigned int>(where)));
        EXPECT_EQ(-1, vector.cfso_find(EntryFor(round)));
    }
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);

    return RUN_ALL_TESTS();
}
