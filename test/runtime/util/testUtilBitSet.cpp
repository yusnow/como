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

#include "BitSet.h"

/**
 * BitSet32 and BitSet64 are structs of no namespace: this is a file of
 * Android's that was taken as it stood.
 */

/**
 * BitSet32 / BitSet64 had no test of their own, and could not have had one
 * from outside: the header ended with an `int main()` of its own, so every
 * translation unit that asked for these bits was given an entry point of
 * somebody else's. It is the first thing this file is here for.
 */

//-------------------------------------------------------------------------
// BitSet32
//-------------------------------------------------------------------------

TEST(BitSet32, ANewOneIsEmptyAndHasNoBitMarked)
{
    BitSet32 set;

    EXPECT_EQ(0u, set.value);
    EXPECT_EQ(0u, set.count());
    EXPECT_TRUE(set.isEmpty());
    EXPECT_FALSE(set.isFull());

    for (uint32_t n = 0;  n < 32;  n++) {
        EXPECT_FALSE(set.hasBit(n));
    }
}

TEST(BitSet32, WhichBitAValueStandsFor)
{
    EXPECT_EQ(0x80000000UL, BitSet32::valueForBit(0));
    EXPECT_EQ(0x00000001UL, BitSet32::valueForBit(31));
    EXPECT_EQ(0x00000002UL, BitSet32::valueForBit(30));
}

TEST(BitSet32, WhatIsMarkedIsThereAndWhatIsClearedIsNot)
{
    BitSet32 set;

    set.markBit(0);
    set.markBit(7);
    set.markBit(31);

    EXPECT_EQ(3u, set.count());
    EXPECT_FALSE(set.isEmpty());
    EXPECT_TRUE(set.hasBit(0));
    EXPECT_TRUE(set.hasBit(7));
    EXPECT_TRUE(set.hasBit(31));
    EXPECT_FALSE(set.hasBit(1));

    set.clearBit(7);

    EXPECT_EQ(2u, set.count());
    EXPECT_FALSE(set.hasBit(7));
    EXPECT_TRUE(set.hasBit(0));
    EXPECT_TRUE(set.hasBit(31));

    set.clear();

    EXPECT_EQ(0u, set.count());
    EXPECT_TRUE(set.isEmpty());
}

TEST(BitSet32, TheFirstAndTheLastOfWhatIsMarked)
{
    BitSet32 set;

    set.markBit(5);
    set.markBit(9);
    set.markBit(30);

    EXPECT_EQ(5u, set.firstMarkedBit());
    EXPECT_EQ(30u, set.lastMarkedBit());
    EXPECT_EQ(0u, set.firstUnmarkedBit());

    set.clearBit(5);

    EXPECT_EQ(9u, set.firstMarkedBit());
    EXPECT_EQ(30u, set.lastMarkedBit());
}

TEST(BitSet32, TheFirstUnmarkedBitIsMarkedAndTheFirstMarkedBitIsCleared)
{
    BitSet32 set;

    // Every bit is taken in turn, in the order they are numbered.
    for (uint32_t n = 0;  n < 32;  n++) {
        EXPECT_EQ(n, set.markFirstUnmarkedBit());
        EXPECT_EQ(n + 1, set.count());
    }

    EXPECT_TRUE(set.isFull());
    EXPECT_EQ(32u, set.count());

    for (uint32_t n = 0;  n < 32;  n++) {
        EXPECT_EQ(n, set.clearFirstMarkedBit());
        EXPECT_EQ(31u - n, set.count());
    }

    EXPECT_TRUE(set.isEmpty());

    set.markBit(3);
    set.markBit(4);

    EXPECT_EQ(4u, set.clearLastMarkedBit());
    EXPECT_FALSE(set.hasBit(4));
    EXPECT_TRUE(set.hasBit(3));
    EXPECT_EQ(3u, set.clearLastMarkedBit());
    EXPECT_TRUE(set.isEmpty());
}

TEST(BitSet32, HowManyAreMarkedBeforeTheOneAskedAbout)
{
    BitSet32 set;

    set.markBit(3);
    set.markBit(7);
    set.markBit(20);

    EXPECT_EQ(0u, set.getIndexOfBit(0));
    EXPECT_EQ(0u, set.getIndexOfBit(3));
    EXPECT_EQ(1u, set.getIndexOfBit(4));
    EXPECT_EQ(1u, set.getIndexOfBit(7));
    EXPECT_EQ(2u, set.getIndexOfBit(8));
    EXPECT_EQ(2u, set.getIndexOfBit(20));
    EXPECT_EQ(3u, set.getIndexOfBit(21));
}

TEST(BitSet32, AndOrAndWhatIsTheSameAsWhat)
{
    BitSet32 a(0x0000000fUL);
    BitSet32 b(0x000000f0UL);

    EXPECT_TRUE(a != b);
    EXPECT_FALSE(a == b);

    EXPECT_EQ(0x00000000UL, (a & b).value);
    EXPECT_EQ(0x000000ffUL, (a | b).value);

    a |= b;

    EXPECT_EQ(0x000000ffUL, a.value);
    EXPECT_TRUE(a == BitSet32(0x000000ffUL));

    a &= b;

    EXPECT_EQ(0x000000f0UL, a.value);
}

//-------------------------------------------------------------------------
// BitSet64
//-------------------------------------------------------------------------

TEST(BitSet64, ANewOneIsEmptyAndHasNoBitMarked)
{
    BitSet64 set;

    EXPECT_EQ(0ULL, set.value);
    EXPECT_EQ(0u, set.count());
    EXPECT_TRUE(set.isEmpty());
    EXPECT_FALSE(set.isFull());

    for (uint32_t n = 0;  n < 64;  n++) {
        EXPECT_FALSE(set.hasBit(n));
    }
}

TEST(BitSet64, WhichBitAValueStandsFor)
{
    EXPECT_EQ(0x8000000000000000ULL, BitSet64::valueForBit(0));
    EXPECT_EQ(0x0000000000000001ULL, BitSet64::valueForBit(63));
    EXPECT_EQ(0x0000000000000002ULL, BitSet64::valueForBit(62));
}

TEST(BitSet64, WhatIsMarkedIsThereAndWhatIsClearedIsNot)
{
    BitSet64 set;

    set.markBit(0);
    set.markBit(31);
    set.markBit(32);
    set.markBit(63);

    EXPECT_EQ(4u, set.count());
    EXPECT_TRUE(set.hasBit(0));
    EXPECT_TRUE(set.hasBit(31));
    EXPECT_TRUE(set.hasBit(32));
    EXPECT_TRUE(set.hasBit(63));
    EXPECT_FALSE(set.hasBit(30));
    EXPECT_FALSE(set.hasBit(33));

    set.clearBit(31);

    EXPECT_EQ(3u, set.count());
    EXPECT_FALSE(set.hasBit(31));
}

TEST(BitSet64, TheFirstAndTheLastOfWhatIsMarked)
{
    BitSet64 set;

    set.markBit(40);
    set.markBit(63);

    EXPECT_EQ(40u, set.firstMarkedBit());
    EXPECT_EQ(63u, set.lastMarkedBit());

    set.markBit(0);

    EXPECT_EQ(0u, set.firstMarkedBit());
    EXPECT_EQ(63u, set.lastMarkedBit());
    EXPECT_EQ(1u, set.firstUnmarkedBit());
}

TEST(BitSet64, TheFirstUnmarkedBitIsMarkedAndTheFirstMarkedBitIsCleared)
{
    BitSet64 set;

    for (uint32_t n = 0;  n < 64;  n++) {
        EXPECT_EQ(n, set.markFirstUnmarkedBit());
        EXPECT_EQ(n + 1, set.count());
    }

    EXPECT_TRUE(set.isFull());
    EXPECT_EQ(64u, set.count());

    for (uint32_t n = 0;  n < 64;  n++) {
        EXPECT_EQ(n, set.clearFirstMarkedBit());
        EXPECT_EQ(63u - n, set.count());
    }

    EXPECT_TRUE(set.isEmpty());

    set.markBit(10);
    set.markBit(50);

    EXPECT_EQ(50u, set.clearLastMarkedBit());
    EXPECT_TRUE(set.hasBit(10));
    EXPECT_EQ(10u, set.clearLastMarkedBit());
    EXPECT_TRUE(set.isEmpty());
}

TEST(BitSet64, HowManyAreMarkedBeforeTheOneAskedAbout)
{
    BitSet64 set;

    set.markBit(3);
    set.markBit(7);
    set.markBit(63);

    EXPECT_EQ(0u, set.getIndexOfBit(3));
    EXPECT_EQ(1u, set.getIndexOfBit(4));
    EXPECT_EQ(1u, set.getIndexOfBit(7));
    EXPECT_EQ(2u, set.getIndexOfBit(8));
    EXPECT_EQ(2u, set.getIndexOfBit(63));
}

TEST(BitSet64, AndOrAndWhatIsTheSameAsWhat)
{
    BitSet64 a(0x00000000000000ffULL);
    BitSet64 b(0xff00000000000000ULL);

    EXPECT_TRUE(a != b);

    EXPECT_EQ(0x0000000000000000ULL, (a & b).value);
    EXPECT_EQ(0xff000000000000ffULL, (a | b).value);

    a |= b;

    EXPECT_TRUE(a == BitSet64(0xff000000000000ffULL));
}

//-------------------------------------------------------------------------
// The static forms, which are what most callers of this ask
//-------------------------------------------------------------------------

TEST(BitSet, TheSameQuestionAskedOfAWordInsteadOfASet)
{
    uint32_t word32 = 0;

    EXPECT_FALSE(BitSet32::hasBit(word32, 4));
    BitSet32::markBit(word32, 4);
    EXPECT_TRUE(BitSet32::hasBit(word32, 4));
    EXPECT_EQ(1u, BitSet32::count(word32));
    EXPECT_EQ(4u, BitSet32::firstMarkedBit(word32));
    BitSet32::clearBit(word32, 4);
    EXPECT_TRUE(BitSet32::isEmpty(word32));

    uint64_t word64 = 0;

    BitSet64::markBit(word64, 60);
    EXPECT_TRUE(BitSet64::hasBit(word64, 60));
    EXPECT_EQ(60u, BitSet64::firstMarkedBit(word64));
    EXPECT_EQ(60u, BitSet64::lastMarkedBit(word64));
    BitSet64::clear(word64);
    EXPECT_TRUE(BitSet64::isEmpty(word64));
}

/**
 * What is asked of a bit that is not in the set.
 *
 * A shift by the whole width of the word - 32 in a set of 32 - is not a shift:
 * what it asks for is undefined, and on the machines this runs on it came back
 * as a shift by n % 32, so marking bit 32 marked bit 0 and said nothing about
 * the asking. A bit the set does not have has no value, cannot be marked, and
 * what stands before the end of the set is the whole of it.
 */
TEST(BitSet32, ABitTheSetDoesNotHaveHasNoValueAndCannotBeMarked)
{
    EXPECT_EQ(0UL, BitSet32::valueForBit(32));
    EXPECT_EQ(0UL, BitSet32::valueForBit(33));
    EXPECT_EQ(0UL, BitSet32::valueForBit((uint32_t)-1));

    BitSet32 set;

    set.markBit(32);
    EXPECT_EQ(0u, set.count()) << "what was marked was not bit 32";
    EXPECT_FALSE(set.hasBit(32));
    EXPECT_FALSE(set.hasBit(0)) << "the shift came back as a shift by 0";

    set.clearBit(32);           // asking it of that bit is harmless too
    EXPECT_EQ(0u, set.count());

    set.markBit(3);
    EXPECT_EQ(1u, set.count());
    EXPECT_EQ(0u, set.getIndexOfBit(0));
    EXPECT_EQ(1u, set.getIndexOfBit(4));
    EXPECT_EQ(1u, set.getIndexOfBit(32)) << "all of the set stands before its end";
    EXPECT_EQ(1u, set.getIndexOfBit((uint32_t)-1));
}

TEST(BitSet64, ABitTheSetDoesNotHaveHasNoValueAndCannotBeMarked)
{
    EXPECT_EQ(0ULL, BitSet64::valueForBit(64));
    EXPECT_EQ(0ULL, BitSet64::valueForBit(65));
    EXPECT_EQ(0ULL, BitSet64::valueForBit((uint32_t)-1));

    BitSet64 set;

    set.markBit(64);
    EXPECT_EQ(0u, set.count()) << "what was marked was not bit 64";
    EXPECT_FALSE(set.hasBit(64));
    EXPECT_FALSE(set.hasBit(0)) << "the shift came back as a shift by 0";

    set.clearBit(64);
    EXPECT_EQ(0u, set.count());

    set.markBit(63);
    EXPECT_EQ(1u, set.count());
    EXPECT_EQ(1u, set.getIndexOfBit(64)) << "all of the set stands before its end";
    EXPECT_EQ(1u, set.getIndexOfBit((uint32_t)-1));
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);

    return RUN_ALL_TESTS();
}
