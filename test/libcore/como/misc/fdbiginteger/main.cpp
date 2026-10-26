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

#include "como/misc/FDBigInteger.h"
#include <gtest/gtest.h>

using namespace como;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::misc::FDBigInteger;
using como::misc::IFDBigInteger;

// The decimal and hexadecimal faces of a value, as FDBigInteger renders them.
// Saying what a value is in figures belongs to the class rather than to the
// interface, which is why this looks at it through the class.
static String DecOf(
    /* [in] */ IFDBigInteger* value)
{
    String str;
    static_cast<FDBigInteger*>(value)->ToString(str);
    return str;
}

static String HexOf(
    /* [in] */ IFDBigInteger* value)
{
    String str;
    value->ToHexString(str);
    return str;
}

// A value made from a Long seed followed by a run of decimal figures, the way
// FloatingDecimal gathers a decimal fraction into one whole number.
static AutoPtr<FDBigInteger> MakeFromDigits(
    /* [in] */ Long lValue,
    /* [in] */ const String& decimals)
{
    Array<Char> digits = decimals.GetChars();
    AutoPtr<FDBigInteger> value = new FDBigInteger();
    EXPECT_EQ(NOERROR, value->Constructor(lValue, digits, 0, digits.GetLength()));
    return value;
}

static Boolean SameInstance(
    /* [in] */ IFDBigInteger* one,
    /* [in] */ IFDBigInteger* other)
{
    return one == other;
}

TEST(FDBigIntegerTest, TestMakeFromDigits)
{
    AutoPtr<FDBigInteger> value = MakeFromDigits(0LL, String("123456789"));
    EXPECT_STREQ("123456789", DecOf(value));

    // Five figures at a time are folded into the value, the rest by its own
    // factor, so anything longer than one group exercises both halves.
    value = MakeFromDigits(0LL, String("1000000000000000000000000"));
    EXPECT_STREQ("1000000000000000000000000", DecOf(value));

    value = MakeFromDigits(0LL, String("0000123"));
    EXPECT_STREQ("123", DecOf(value));
}

TEST(FDBigIntegerTest, TestMakeFromDigitsSeededWithLong)
{
    // The Long is the value already gathered; the figures are appended to it.
    AutoPtr<FDBigInteger> value = MakeFromDigits(1000000000LL, String("5"));
    EXPECT_STREQ("10000000005", DecOf(value));

    value = MakeFromDigits(7LL, String(""));
    EXPECT_STREQ("7", DecOf(value));

    value = MakeFromDigits(0LL, String(""));
    EXPECT_STREQ("0", DecOf(value));
    EXPECT_STREQ("0", HexOf(value));
}

TEST(FDBigIntegerTest, TestValueOfPow52)
{
    struct PowCase {
        Integer p5;
        Integer p2;
        const char* expected;
    };
    const PowCase cases[] = {
        {0, 0, "1"},
        {0, 1, "2"},
        {0, 5, "32"},
        {0, 32, "4294967296"},
        {0, 33, "8589934592"},
        {0, 64, "18446744073709551616"},
        {1, 0, "5"},
        {1, 5, "160"},
        {1, 32, "21474836480"},
        {2, 3, "200"},
        {3, 0, "125"},
        {5, 10, "3200000"},
        {12, 0, "244140625"},
        {13, 0, "1220703125"},
        {15, 7, "3906250000000"},
        {20, 0, "95367431640625"},
    };
    for (const PowCase& c : cases) {
        AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfPow52(c.p5, c.p2);
        ASSERT_FALSE(value == nullptr) << c.p5 << " " << c.p2;
        EXPECT_STREQ(c.expected, DecOf(value)) << c.p5 << " " << c.p2;
    }
}

TEST(FDBigIntegerTest, TestValueOfPow52BeyondSmallCache)
{
    // SMALL_5_POW holds 5^0..5^12: anything past that goes through the cache
    // of Big5pow values, and p5 == MAX_FIVE_POW through the recursive case.
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfPow52(339, 0);
    ASSERT_FALSE(value == nullptr);
    EXPECT_STREQ(
        "8929588994392773298560808971135476245718046834553114540743170650215879"
        "968021392153714437670782593981634242612135734595564222979392843115243"
        "17220541726594720285557826075066610162856124767931270441896629552758213321794755756855010986328125",
        DecOf(value));

    value = FDBigInteger::ValueOfPow52(340, 3);
    ASSERT_FALSE(value == nullptr);
    EXPECT_STREQ(
        "3571835597757109319424323588454190498287218733821245816297268260086351"
        "987208556861485775068313037592653697044854293838225689191757137246097"
        "2688821669063788811422313043002664406514244990717250817675865182110328532871790230274200439453125000",
        DecOf(value));
}

TEST(FDBigIntegerTest, TestValueOfMulPow52)
{
    struct MulCase {
        Long value;
        Integer p5;
        Integer p2;
        const char* expected;
    };
    const MulCase cases[] = {
        {0LL, 0, 0, "0"},
        {1LL, 0, 0, "1"},
        {9LL, 0, 0, "9"},
        {7LL, 2, 3, "1400"},
        {9LL, 0, 5, "288"},
        {9LL, 0, 32, "38654705664"},
        {3LL, 14, 0, "18310546875"},
        {4611686018427387904LL, 0, 0, "4611686018427387904"},
        {123456789LL, 5, 7, "49382715600000"},
        {5LL, 13, 20, "6400000000000000"},
    };
    for (const MulCase& c : cases) {
        AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfMulPow52(c.value, c.p5, c.p2);
        ASSERT_FALSE(value == nullptr) << c.value << " " << c.p5 << " " << c.p2;
        EXPECT_STREQ(c.expected, DecOf(value)) << c.value << " " << c.p5 << " " << c.p2;
    }
}

TEST(FDBigIntegerTest, TestGetZERO)
{
    AutoPtr<IFDBigInteger> zero = FDBigInteger::GetZERO();
    ASSERT_FALSE(zero == nullptr);
    EXPECT_STREQ("0", DecOf(zero));
    EXPECT_STREQ("0", HexOf(zero));

    // Nothing may change the zero value: an operation on it hands it back.
    AutoPtr<IFDBigInteger> value;
    EXPECT_EQ(NOERROR, zero->MultBy10(value));
    EXPECT_TRUE(SameInstance(zero, value));

    value = nullptr;
    EXPECT_EQ(NOERROR, zero->LeftShift(5, value));
    EXPECT_TRUE(SameInstance(zero, value));

    value = nullptr;
    EXPECT_EQ(NOERROR, zero->MultByPow52(3, 4, value));
    EXPECT_TRUE(SameInstance(zero, value));
}

TEST(FDBigIntegerTest, TestGetNormalizationBias)
{
    struct BiasCase {
        Long topWord;
        Integer expected;
    };
    const BiasCase cases[] = {
        {1LL, 27},
        {2LL, 26},
        {4LL, 25},
        {0x04000000LL, 1},
        {0x0FFFFFFFLL, 0},
        {0x10000000LL, 31},
        {0x40000000LL, 29},
        {0x80000000LL, 28},
    };
    for (const BiasCase& c : cases) {
        AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfMulPow52(c.topWord, 0, 0);
        ASSERT_FALSE(value == nullptr);
        Integer bias;
        EXPECT_EQ(NOERROR, value->GetNormalizationBias(bias));
        EXPECT_EQ(c.expected, bias) << c.topWord;
    }
}

TEST(FDBigIntegerTest, TestGetNormalizationBiasOfZero)
{
    Integer bias;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, FDBigInteger::GetZERO()->GetNormalizationBias(bias));
}

TEST(FDBigIntegerTest, TestLeftShift)
{
    struct ShiftCase {
        Long base;
        Integer shift;
        const char* expected;
    };
    const ShiftCase cases[] = {
        {1LL, 4, "16"},
        {1LL, 31, "2147483648"},
        {1LL, 32, "4294967296"},
        {1LL, 33, "8589934592"},
        {1LL, 64, "18446744073709551616"},
        {3LL, 40, "3298534883328"},
        {5LL, 5, "160"},
    };
    for (const ShiftCase& c : cases) {
        AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfMulPow52(c.base, 0, 0);
        ASSERT_FALSE(value == nullptr);
        AutoPtr<IFDBigInteger> shifted;
        EXPECT_EQ(NOERROR, value->LeftShift(c.shift, shifted));
        EXPECT_STREQ(c.expected, DecOf(shifted)) << c.base << " " << c.shift;
    }
}

TEST(FDBigIntegerTest, TestLeftShiftByNothingReturnsThis)
{
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfMulPow52(123LL, 0, 0);
    AutoPtr<IFDBigInteger> shifted;
    EXPECT_EQ(NOERROR, value->LeftShift(0, shifted));
    EXPECT_TRUE(SameInstance(value, shifted));
    EXPECT_STREQ("123", DecOf(value));
}

TEST(FDBigIntegerTest, TestLeftShiftOfImmutableKeepsThis)
{
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfMulPow52(3LL, 0, 0);
    EXPECT_EQ(NOERROR, value->MakeImmutable());

    // A value made unchangeable is shared, so the shift has to hand back a
    // new one and leave this one alone.
    AutoPtr<IFDBigInteger> shifted;
    EXPECT_EQ(NOERROR, value->LeftShift(40, shifted));
    EXPECT_FALSE(SameInstance(value, shifted));
    EXPECT_STREQ("3", DecOf(value));
    EXPECT_STREQ("3298534883328", DecOf(shifted));

    // The word-only case takes its own branch in the same situation.
    AutoPtr<IFDBigInteger> wordShifted;
    EXPECT_EQ(NOERROR, value->LeftShift(32, wordShifted));
    EXPECT_FALSE(SameInstance(value, wordShifted));
    EXPECT_STREQ("3", DecOf(value));
    EXPECT_STREQ("12884901888", DecOf(wordShifted));
}

TEST(FDBigIntegerTest, TestMultBy10)
{
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfMulPow52(123LL, 0, 0);
    AutoPtr<IFDBigInteger> product;
    EXPECT_EQ(NOERROR, value->MultBy10(product));
    EXPECT_STREQ("1230", DecOf(product));

    // A carry out of the last word grows the value by one word.
    value = FDBigInteger::ValueOfMulPow52(0xFFFFFFFFLL, 0, 0);
    ASSERT_STREQ("4294967295", DecOf(value));
    product = nullptr;
    EXPECT_EQ(NOERROR, value->MultBy10(product));
    EXPECT_STREQ("42949672950", DecOf(product));
}

TEST(FDBigIntegerTest, TestMultBy10OfImmutableKeepsThis)
{
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfMulPow52(123LL, 0, 0);
    EXPECT_EQ(NOERROR, value->MakeImmutable());

    AutoPtr<IFDBigInteger> product;
    EXPECT_EQ(NOERROR, value->MultBy10(product));
    EXPECT_FALSE(SameInstance(value, product));
    EXPECT_STREQ("123", DecOf(value));
    EXPECT_STREQ("1230", DecOf(product));
}

TEST(FDBigIntegerTest, TestMultByPow52)
{
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfPow52(1, 0);
    AutoPtr<IFDBigInteger> product;
    EXPECT_EQ(NOERROR, value->MultByPow52(3, 10, product));
    EXPECT_STREQ("640000", DecOf(product));

    // p5 == 0 leaves nothing but the shift to do.
    value = FDBigInteger::ValueOfPow52(1, 0);
    product = nullptr;
    EXPECT_EQ(NOERROR, value->MultByPow52(0, 5, product));
    EXPECT_STREQ("160", DecOf(product));

    // 5^14 is past the small powers, so the multiplication goes through
    // another value rather than a single word.
    value = FDBigInteger::ValueOfMulPow52(3LL, 0, 0);
    product = nullptr;
    EXPECT_EQ(NOERROR, value->MultByPow52(14, 0, product));
    EXPECT_STREQ("18310546875", DecOf(product));
}

TEST(FDBigIntegerTest, TestCmp)
{
    AutoPtr<IFDBigInteger> one = FDBigInteger::ValueOfPow52(0, 0);
    AutoPtr<IFDBigInteger> two = FDBigInteger::ValueOfPow52(0, 1);
    AutoPtr<IFDBigInteger> anotherFive = FDBigInteger::ValueOfPow52(1, 0);
    AutoPtr<IFDBigInteger> five = FDBigInteger::ValueOfPow52(1, 0);

    Integer result;
    EXPECT_EQ(NOERROR, five->Cmp(anotherFive, result));
    EXPECT_EQ(0, result);
    EXPECT_EQ(NOERROR, one->Cmp(two, result));
    EXPECT_EQ(-1, result);
    EXPECT_EQ(NOERROR, two->Cmp(one, result));
    EXPECT_EQ(1, result);

    // Values whose leading zeros sit in the offset of one and in the words of
    // the other are compared by size first, then word by word.
    AutoPtr<IFDBigInteger> high = FDBigInteger::ValueOfPow52(0, 70);
    AutoPtr<IFDBigInteger> low = FDBigInteger::ValueOfPow52(0, 64);
    EXPECT_EQ(NOERROR, high->Cmp(low, result));
    EXPECT_EQ(1, result);
    EXPECT_EQ(NOERROR, low->Cmp(high, result));
    EXPECT_EQ(-1, result);
}

TEST(FDBigIntegerTest, TestCmpOfZeroAndOfNothing)
{
    Integer result;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, FDBigInteger::GetZERO()->Cmp(nullptr, result));

    EXPECT_EQ(NOERROR, FDBigInteger::GetZERO()->Cmp(FDBigInteger::GetZERO(), result));
    EXPECT_EQ(0, result);
    EXPECT_EQ(NOERROR, FDBigInteger::GetZERO()->Cmp(FDBigInteger::ValueOfPow52(0, 1), result));
    EXPECT_EQ(-1, result);
}

TEST(FDBigIntegerTest, TestCmpPow52)
{
    // Standing against 5^p5 * 2^p2 has to agree with standing against the
    // value that pair makes on its own.
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfPow52(3, 5);
    ASSERT_STREQ("4000", DecOf(value));

    Integer result;
    EXPECT_EQ(NOERROR, value->CmpPow52(3, 5, result));
    EXPECT_EQ(0, result);
    EXPECT_EQ(NOERROR, value->CmpPow52(3, 6, result));
    EXPECT_EQ(-1, result);
    EXPECT_EQ(NOERROR, value->CmpPow52(2, 5, result));
    EXPECT_EQ(1, result);

    // p5 == 0 answers without building the other value at all.
    value = FDBigInteger::ValueOfPow52(0, 10);
    EXPECT_EQ(NOERROR, value->CmpPow52(0, 10, result));
    EXPECT_EQ(0, result);
    EXPECT_EQ(NOERROR, value->CmpPow52(0, 11, result));
    EXPECT_EQ(-1, result);
    EXPECT_EQ(NOERROR, value->CmpPow52(0, 9, result));
    EXPECT_EQ(1, result);
}

TEST(FDBigIntegerTest, TestAddAndCmp)
{
    AutoPtr<IFDBigInteger> hundred = FDBigInteger::ValueOfMulPow52(100LL, 0, 0);
    AutoPtr<IFDBigInteger> forty = FDBigInteger::ValueOfMulPow52(40LL, 0, 0);
    AutoPtr<IFDBigInteger> sixty = FDBigInteger::ValueOfMulPow52(60LL, 0, 0);
    AutoPtr<IFDBigInteger> threeHundred = FDBigInteger::ValueOfMulPow52(300LL, 0, 0);

    Integer result;
    EXPECT_EQ(NOERROR, hundred->AddAndCmp(forty, sixty, result));
    EXPECT_EQ(0, result);
    EXPECT_EQ(NOERROR, hundred->AddAndCmp(forty, forty, result));
    EXPECT_EQ(1, result);
    EXPECT_EQ(NOERROR, hundred->AddAndCmp(threeHundred, threeHundred, result));
    EXPECT_EQ(-1, result);

    // Against two values of no size, everything that has any size is greater.
    AutoPtr<IFDBigInteger> zero = FDBigInteger::GetZERO();
    EXPECT_EQ(NOERROR, hundred->AddAndCmp(zero, zero, result));
    EXPECT_EQ(1, result);
    EXPECT_EQ(NOERROR, zero->AddAndCmp(zero, zero, result));
    EXPECT_EQ(0, result);
}

TEST(FDBigIntegerTest, TestAddAndCmpOfNothing)
{
    Integer result;
    AutoPtr<IFDBigInteger> hundred = FDBigInteger::ValueOfMulPow52(100LL, 0, 0);
    AutoPtr<IFDBigInteger> forty = FDBigInteger::ValueOfMulPow52(40LL, 0, 0);
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, hundred->AddAndCmp(nullptr, forty, result));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, hundred->AddAndCmp(forty, nullptr, result));
}

TEST(FDBigIntegerTest, TestLeftInplaceSub)
{
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfMulPow52(1000LL, 0, 0);
    AutoPtr<IFDBigInteger> difference;
    EXPECT_EQ(NOERROR, value->LeftInplaceSub(FDBigInteger::ValueOfMulPow52(1LL, 0, 0), difference));
    EXPECT_STREQ("999", DecOf(difference));
    // Writable by default, so this very value is the one that was changed.
    EXPECT_TRUE(SameInstance(value, difference));
    EXPECT_STREQ("999", DecOf(value));
}

TEST(FDBigIntegerTest, TestLeftInplaceSubOfImmutableKeepsThis)
{
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfMulPow52(1000LL, 0, 0);
    EXPECT_EQ(NOERROR, value->MakeImmutable());

    AutoPtr<IFDBigInteger> difference;
    EXPECT_EQ(NOERROR, value->LeftInplaceSub(FDBigInteger::ValueOfMulPow52(1LL, 0, 0), difference));
    EXPECT_FALSE(SameInstance(value, difference));
    EXPECT_STREQ("1000", DecOf(value));
    EXPECT_STREQ("999", DecOf(difference));
}

TEST(FDBigIntegerTest, TestLeftInplaceSubOfNothing)
{
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfMulPow52(1000LL, 0, 0);
    AutoPtr<IFDBigInteger> difference;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, value->LeftInplaceSub(nullptr, difference));
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, value->RightInplaceSub(nullptr, difference));
}

TEST(FDBigIntegerTest, TestRightInplaceSub)
{
    // The answer is written into the smaller value, which the caller may then
    // go on reusing; the one asked keeps what it had.
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfPow52(0, 33);
    AutoPtr<IFDBigInteger> subtrahend = FDBigInteger::ValueOfMulPow52(5LL, 0, 0);
    AutoPtr<IFDBigInteger> difference;
    EXPECT_EQ(NOERROR, value->RightInplaceSub(subtrahend, difference));
    EXPECT_STREQ("8589934587", DecOf(difference));
    EXPECT_STREQ("8589934592", DecOf(value));
    EXPECT_TRUE(SameInstance(subtrahend, difference));

    // One made unchangeable cannot be written into, so a copy carries the
    // answer and this five is left in peace.
    value = FDBigInteger::ValueOfPow52(0, 33);
    AutoPtr<IFDBigInteger> kept = FDBigInteger::ValueOfMulPow52(5LL, 0, 0);
    EXPECT_EQ(NOERROR, kept->MakeImmutable());
    difference = nullptr;
    EXPECT_EQ(NOERROR, value->RightInplaceSub(kept, difference));
    EXPECT_FALSE(SameInstance(kept, difference));
    EXPECT_STREQ("8589934587", DecOf(difference));
    EXPECT_STREQ("5", DecOf(kept));
}

TEST(FDBigIntegerTest, TestQuoRemIteration)
{
    // One round of dividing b by s: the answer is the next figure, and what is
    // left goes on into the next round times ten.
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfMulPow52(71LL, 0, 64);
    AutoPtr<IFDBigInteger> divisor = FDBigInteger::ValueOfMulPow52(30LL, 0, 64);

    Integer q;
    EXPECT_EQ(NOERROR, value->QuoRemIteration(divisor, q));
    EXPECT_EQ(2, q);
    EXPECT_STREQ("2029141848108050677760", DecOf(value));

    // Dividing that away leaves nothing behind.
    value = FDBigInteger::ValueOfMulPow52(3LL, 0, 64);
    divisor = FDBigInteger::ValueOfMulPow52(1LL, 0, 64);
    EXPECT_EQ(NOERROR, value->QuoRemIteration(divisor, q));
    EXPECT_EQ(3, q);
    EXPECT_STREQ("0", DecOf(value));
}

TEST(FDBigIntegerTest, TestQuoRemIterationOfSmallerValue)
{
    // Too small to divide at all: no figure comes of it, and what there is
    // merely shifts up one decimal place.
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfPow52(0, 10);
    AutoPtr<IFDBigInteger> divisor = FDBigInteger::ValueOfPow52(0, 40);
    ASSERT_STREQ("1024", DecOf(value));

    Integer q;
    EXPECT_EQ(NOERROR, value->QuoRemIteration(divisor, q));
    EXPECT_EQ(0, q);
    EXPECT_STREQ("10240", DecOf(value));
}

TEST(FDBigIntegerTest, TestQuoRemIterationOfDisparateValues)
{
    Integer q;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
              FDBigInteger::ValueOfPow52(0, 40)->QuoRemIteration(nullptr, q));

    // Only values of the same size may be divided one into the other.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              FDBigInteger::ValueOfPow52(0, 40)->QuoRemIteration(
                  FDBigInteger::ValueOfPow52(0, 10), q));
}

TEST(FDBigIntegerTest, TestToHexString)
{
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfPow52(0, 0);
    EXPECT_STREQ("00000001", HexOf(value));

    value = FDBigInteger::ValueOfMulPow52(0xFFFFFFFFLL, 0, 0);
    EXPECT_STREQ("ffffffff", HexOf(value));

    // Every word of the offset is written out as well.
    value = FDBigInteger::ValueOfPow52(0, 64);
    EXPECT_STREQ("000000010000000000000000", HexOf(value));
}

/**
 * The two ends the figures are read between come from the caller, and an end
 * that is not one of the figures' own has them read from outside the array.
 * Brackets answer that with a stand-in rather than refuse, so before the ends
 * were checked the reading went on quietly past both of them and the number
 * that came out was one nobody gave, the caller still being told the call was
 * made. What Java answers there is ArrayIndexOutOfBoundsException: there is no
 * element to read. Here there is an element to read and it is nothing, so the
 * call is answered instead of the reading.
 *
 * A caller that asks for no figure at all asks nothing of the array, so it is
 * let through whatever the array is - which is what Java does too, its loops
 * stepping not once.
 */
TEST(FDBigIntegerTest, TestMakeFromDigitsRefusesFiguresThatAreNotThere)
{
    Array<Char> digits = String("123").GetChars();
    ASSERT_EQ(3, digits.GetLength());

    AutoPtr<FDBigInteger> value = new FDBigInteger();

    // More figures asked for than the array holds. Before the ends were
    // checked this answered NOERROR and a number made of a hundred figures.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              value->Constructor(0LL, digits, 0, 100));

    // Beginning before the first of the figures.
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              value->Constructor(0LL, digits, -1, 3));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION,
              value->Constructor(0LL, digits, -1, 0));

    // Figures read out of an array that is not there at all.
    Array<Char> none;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION,
              value->Constructor(0LL, none, 0, 5));

    // No figure asked for: neither end can be outside an array that is never
    // read, so what the number is, is the Long it was seeded with.
    value = new FDBigInteger();
    EXPECT_EQ(NOERROR, value->Constructor(7LL, none, 5, 5));
    EXPECT_STREQ("7", DecOf(value));

    value = new FDBigInteger();
    EXPECT_EQ(NOERROR, value->Constructor(7LL, none, 4, 3));
    EXPECT_STREQ("7", DecOf(value));

    // And the last figure the array does hold is still read as its own.
    value = new FDBigInteger();
    EXPECT_EQ(NOERROR, value->Constructor(0LL, digits, 0, 3));
    EXPECT_STREQ("123", DecOf(value));

    // As is a figure from the middle of them.
    value = new FDBigInteger();
    EXPECT_EQ(NOERROR, value->Constructor(0LL, digits, 1, 3));
    EXPECT_STREQ("23", DecOf(value));
}

TEST(FDBigIntegerTest, TestToBigInteger)
{
    // What the value says it is has to be what it is as another number.
    AutoPtr<IFDBigInteger> value = FDBigInteger::ValueOfPow52(0, 70);
    EXPECT_STREQ("1180591620717411303424", DecOf(value));

    value = FDBigInteger::ValueOfPow52(15, 7);
    EXPECT_STREQ("3906250000000", DecOf(value));

    AutoPtr<IFDBigInteger> big = FDBigInteger::ValueOfMulPow52(123456789LL, 5, 7);
    EXPECT_STREQ("49382715600000", DecOf(big));
}
