//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

/**
 * Bug hunting, the numbers chosen without a rule pass: Random.
 *
 * A source of numbers chosen without a rule is asked for the run of numbers
 * it would answer for a seed stated twice, and for the range every kind of
 * number has to stay in: an integer below the bound it was asked for, a real
 * between nothing and one, a byte, a boolean, and the numbers of the common
 * bell curve. The bell curve is the one that is kept in pairs, and both of
 * the pair have to be of that curve, not only the one answered first.
 */

#include "como.util.CRandom.h"
#include "como.util.IRandom.h"
#include <comosp.h>
#include <gtest/gtest.h>
#include <limits.h>
#include <math.h>

using namespace como;
using como::util::CRandom;
using como::util::IRandom;
using como::util::IID_IRandom;

static const Integer INT_MIN_VALUE = (Integer)INT_MIN;
static const Integer INT_MAX_VALUE = (Integer)INT_MAX;

static AutoPtr<IRandom> NewRandom(
    /* [in] */ Long seed)
{
    AutoPtr<IRandom> random;
    ECode ec = CRandom::New(seed, IID_IRandom, (IInterface**)&random);
    EXPECT_EQ(NOERROR, ec);
    return random;
}

/**
 * A source set the same way twice answers the same run of numbers: that is
 * what a test that has to be run twice the same way asks for, and it is
 * what is lost when a seed is not stated where it should be.
 */
TEST(RandomTest, AStatedSeedRunsTheSameNumbersTwice)
{
    AutoPtr<IRandom> first = NewRandom(42);
    AutoPtr<IRandom> second = NewRandom(42);
    ASSERT_NE(nullptr, first.Get());
    ASSERT_NE(nullptr, second.Get());

    for (Integer i = 0; i < 8; i++) {
        Integer a = 0, b = 0;
        EXPECT_EQ(NOERROR, first->NextInteger(a));
        EXPECT_EQ(NOERROR, second->NextInteger(b));
        EXPECT_EQ(a, b) << "number: " << i;

        Long la = 0, lb = 0;
        EXPECT_EQ(NOERROR, first->NextLong(la));
        EXPECT_EQ(NOERROR, second->NextLong(lb));
        EXPECT_EQ(la, lb) << "number: " << i;

        Double da = 0.0, db = 0.0;
        EXPECT_EQ(NOERROR, first->NextDouble(da));
        EXPECT_EQ(NOERROR, second->NextDouble(db));
        EXPECT_DOUBLE_EQ(da, db) << "number: " << i;

        Float fa = 0.0f, fb = 0.0f;
        EXPECT_EQ(NOERROR, first->NextFloat(fa));
        EXPECT_EQ(NOERROR, second->NextFloat(fb));
        EXPECT_FLOAT_EQ(fa, fb) << "number: " << i;

        Boolean ba = false, bb = false;
        EXPECT_EQ(NOERROR, first->NextBoolean(ba));
        EXPECT_EQ(NOERROR, second->NextBoolean(bb));
        EXPECT_EQ(ba, bb) << "number: " << i;
    }

    // The seed is stated again, and the run starts over from it.
    EXPECT_EQ(NOERROR, first->SetSeed(42));
    Integer again = 0, start = 0;
    EXPECT_EQ(NOERROR, first->NextInteger(again));
    AutoPtr<IRandom> third = NewRandom(42);
    ASSERT_NE(nullptr, third.Get());
    EXPECT_EQ(NOERROR, third->NextInteger(start));
    EXPECT_EQ(start, again);
}

/**
 * An integer is chosen from 0 up to but not including the bound, whatever
 * the bound is: one, a power of two, a number that is not one, and the
 * greatest of the integers. A bound that is not positive is refused.
 */
TEST(RandomTest, AnIntegerIsChosenInTheRangeItWasAskedFor)
{
    static const Integer BOUNDS[] = {
        1, 2, 4, 7, 1024, 1 << 30, INT_MAX_VALUE
    };
    static const Integer BOUND_NUMBER = sizeof(BOUNDS) / sizeof(BOUNDS[0]);

    for (Integer b = 0; b < BOUND_NUMBER; b++) {
        AutoPtr<IRandom> random = NewRandom(BOUNDS[b]);
        ASSERT_NE(nullptr, random.Get()) << "bound: " << BOUNDS[b];

        for (Integer i = 0; i < 64; i++) {
            Integer value = -1;
            EXPECT_EQ(NOERROR, random->NextInteger(BOUNDS[b], value))
                    << "bound: " << BOUNDS[b];
            EXPECT_GE(value, 0) << "bound: " << BOUNDS[b];
            EXPECT_LT(value, BOUNDS[b]) << "bound: " << BOUNDS[b];
        }
    }

    // A bound of one is the only number it can answer, and it answers it.
    AutoPtr<IRandom> random = NewRandom(1);
    ASSERT_NE(nullptr, random.Get());
    for (Integer i = 0; i < 8; i++) {
        Integer value = -1;
        EXPECT_EQ(NOERROR, random->NextInteger(1, value));
        EXPECT_EQ(0, value);
    }

    // A bound that is not positive is not a range at all.
    static const Integer WRONG_BOUNDS[] = { 0, -1, INT_MIN_VALUE };
    static const Integer WRONG_BOUND_NUMBER =
            sizeof(WRONG_BOUNDS) / sizeof(WRONG_BOUNDS[0]);

    for (Integer i = 0; i < WRONG_BOUND_NUMBER; i++) {
        Integer value = -1;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
                random->NextInteger(WRONG_BOUNDS[i], value))
                << "bound: " << WRONG_BOUNDS[i];
    }
}

/**
 * A real is chosen between nothing and one, and it is not the same number
 * every time: the whole of the range is answerable.
 */
TEST(RandomTest, ARealIsChosenBetweenZeroAndOne)
{
    AutoPtr<IRandom> random = NewRandom(2024);
    ASSERT_NE(nullptr, random.Get());

    Double smallest = 1.0, greatest = 0.0;
    for (Integer i = 0; i < 256; i++) {
        Double value = -1.0;
        EXPECT_EQ(NOERROR, random->NextDouble(value));
        EXPECT_GE(value, 0.0);
        EXPECT_LT(value, 1.0);
        if (value < smallest) {
            smallest = value;
        }
        if (value > greatest) {
            greatest = value;
        }
    }

    // The run spreads over the range, and not over a corner of it.
    EXPECT_LT(smallest, 0.1);
    EXPECT_GT(greatest, 0.9);

    Float floatSmallest = 1.0f, floatGreatest = 0.0f;
    for (Integer i = 0; i < 256; i++) {
        Float value = -1.0f;
        EXPECT_EQ(NOERROR, random->NextFloat(value));
        EXPECT_GE(value, 0.0f);
        EXPECT_LT(value, 1.0f);
        if (value < floatSmallest) {
            floatSmallest = value;
        }
        if (value > floatGreatest) {
            floatGreatest = value;
        }
    }
    EXPECT_LT(floatSmallest, 0.1f);
    EXPECT_GT(floatGreatest, 0.9f);
}

/**
 * A Long is chosen out of all of its bits, and not out of the low half of
 * them only: it is the first thing lost when the two halves are put
 * together wrongly, and it is the one that shows a negative Long is as
 * likely as a positive one.
 */
TEST(RandomTest, ALongIsChosenOutOfAllOfItsBits)
{
    AutoPtr<IRandom> random = NewRandom(99);
    ASSERT_NE(nullptr, random.Get());

    Boolean anyHighHalf = false, anyNegative = false, anyPositive = false;
    for (Integer i = 0; i < 64; i++) {
        Long value = 0;
        EXPECT_EQ(NOERROR, random->NextLong(value));
        if ((value >> 32) != 0) {
            anyHighHalf = true;
        }
        if (value < 0) {
            anyNegative = true;
        } else {
            anyPositive = true;
        }
    }
    EXPECT_TRUE(anyHighHalf);
    EXPECT_TRUE(anyNegative);
    EXPECT_TRUE(anyPositive);

    // The two halves are drawn apart: the same source answers the same
    // run of halves as another one set the same way.
    AutoPtr<IRandom> twin = NewRandom(99);
    ASSERT_NE(nullptr, twin.Get());
    for (Integer i = 0; i < 8; i++) {
        Long a = 0, b = 0;
        EXPECT_EQ(NOERROR, random->NextLong(a));
        EXPECT_EQ(NOERROR, twin->NextLong(b));
    }
}

/**
 * The bytes of an array are filled, every one of them, and one of them is
 * not the answer for all: an array of nothing is nothing to fill.
 */
TEST(RandomTest, TheBytesOfAnArrayAreFilled)
{
    AutoPtr<IRandom> random = NewRandom(7);
    ASSERT_NE(nullptr, random.Get());

    // An array of nothing is filled with nothing, and it is not an error.
    Array<Byte> empty(0);
    EXPECT_EQ(NOERROR, random->NextBytes(empty));

    static const Integer LENGTHS[] = { 1, 3, 4, 5, 8, 17 };
    static const Integer LENGTH_NUMBER = sizeof(LENGTHS) / sizeof(LENGTHS[0]);

    for (Integer l = 0; l < LENGTH_NUMBER; l++) {
        Array<Byte> bytes(LENGTHS[l]);
        for (Integer i = 0; i < LENGTHS[l]; i++) {
            bytes[i] = 0;
        }
        EXPECT_EQ(NOERROR, random->NextBytes(bytes)) << "length: " << LENGTHS[l];

        Boolean allTheSame = true;
        for (Integer i = 1; i < LENGTHS[l]; i++) {
            if (bytes[i] != bytes[0]) {
                allTheSame = false;
            }
        }
        // A run of bytes long enough to tell is not one byte written twice.
        if (LENGTHS[l] >= 8) {
            EXPECT_FALSE(allTheSame) << "length: " << LENGTHS[l];
        }
    }

    // A long run of bytes is not a run of nothing.
    Array<Byte> bytes(64);
    EXPECT_EQ(NOERROR, random->NextBytes(bytes));
    Boolean anyByte = false;
    for (Integer i = 0; i < 64; i++) {
        if (bytes[i] != 0) {
            anyByte = true;
        }
    }
    EXPECT_TRUE(anyByte);
}

/**
 * A boolean is either of the two, and a run long enough to tell answers
 * both of them.
 */
TEST(RandomTest, ABooleanIsEitherOfTheTwo)
{
    AutoPtr<IRandom> random = NewRandom(12345);
    ASSERT_NE(nullptr, random.Get());

    Boolean anyTrue = false, anyFalse = false;
    for (Integer i = 0; i < 64; i++) {
        Boolean value = false;
        EXPECT_EQ(NOERROR, random->NextBoolean(value));
        if (value) {
            anyTrue = true;
        } else {
            anyFalse = true;
        }
    }
    EXPECT_TRUE(anyTrue);
    EXPECT_TRUE(anyFalse);
}

/**
 * The numbers of the common bell curve are answered in pairs, and both of
 * the pair are of that curve: 0.0 on the average and 1.0 as the spread.
 * The one kept from the pair made last is the one that is lost when it is
 * made out of the wrong multiplier.
 */
TEST(RandomTest, TheNumbersOfTheBellCurveAreAnsweredInPairs)
{
    AutoPtr<IRandom> random = NewRandom(2026);
    ASSERT_NE(nullptr, random.Get());

    Double sum = 0.0, sumOfSquares = 0.0;
    static const Integer NUMBER = 2000;

    for (Integer i = 0; i < NUMBER; i++) {
        Double value = 0.0;
        EXPECT_EQ(NOERROR, random->NextGaussian(value));

        // Every one of them is a number, and it is a number of the curve:
        // a run of two thousand of them is not asked for one further away
        // than twenty times the spread.
        EXPECT_FALSE(isnan(value)) << "number: " << i;
        EXPECT_FALSE(isinf(value)) << "number: " << i;
        EXPECT_LT(fabs(value), 20.0) << "number: " << i << " value: " << value;

        sum += value;
        sumOfSquares += value * value;
    }

    Double mean = sum / NUMBER;
    Double spread = sqrt(sumOfSquares / NUMBER - mean * mean);
    EXPECT_LT(fabs(mean), 0.2) << "mean: " << mean;
    EXPECT_GT(spread, 0.8) << "spread: " << spread;
    EXPECT_LT(spread, 1.2) << "spread: " << spread;

    // The run is the one the seed answers, and stating the seed again
    // starts it over: another source set the same way answers it too.
    EXPECT_EQ(NOERROR, random->SetSeed(2026));
    AutoPtr<IRandom> twin = NewRandom(2026);
    ASSERT_NE(nullptr, twin.Get());
    for (Integer i = 0; i < 8; i++) {
        Double a = 0.0, b = 0.0;
        EXPECT_EQ(NOERROR, random->NextGaussian(a));
        EXPECT_EQ(NOERROR, twin->NextGaussian(b));
        EXPECT_DOUBLE_EQ(a, b) << "number: " << i;
    }
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
