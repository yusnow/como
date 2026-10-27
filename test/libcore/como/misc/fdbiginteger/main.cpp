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

//-------------------------------------------------------------------------
// What java answers to a run of asks over one FDBigInteger. The separators in
// the table below split the answers, one per step of the run. A made number
// names its parts as seed_figures_first_howMany, the figures being hex pairs
// standing for the decimal digits '0'..'9' (0x30..0x39), which is the way
// FloatingDecimal gathers a decimal fraction into one whole number.
//-------------------------------------------------------------------------

/** One row of the table below. */
struct WhatJavaAnsweredOfAnFDBigInteger {
    const char* spec;
    const char* answers;
};

/** A number read from a run of hexadecimal digits. */
static Long NumberInTheText(
    /* [in] */ const String& text,
    /* [in] */ Integer radix)
{
    return strtoll(text.string(), nullptr, radix);
}

/** The parts of a run, cut at the underscores. */
static std::vector<String> PartsOfTheRun(
    /* [in] */ const String& rest)
{
    std::vector<String> p;
    Integer at = 0;
    for (Integer i = 0;  i <= rest.GetLength();  i++) {
        if ((i == rest.GetLength()) || (rest[i] == '_')) {
            p.push_back(String(rest.Substring(at, i)));
            at = i + 1;
        }
    }
    return p;
}

/** The number a step names, or nullptr when it names no number. */
static AutoPtr<IFDBigInteger> MadeOfTheRun(
    /* [in] */ const String& rest)
{
    std::vector<String> p = PartsOfTheRun(rest);
    if (p.size() != 4) {
        return nullptr;
    }
    String digits = String("");
    for (Integer i = 0;  i < p[1].GetLength();  i++) {
        if (p[1][i] != ',') {
            digits += p[1].Substring(i, i + 1);
        }
    }
    Array<Char> figures(digits.GetLength() / 2);
    for (Integer i = 0;  i < figures.GetLength();  i++) {
        String one = digits.Substring(2 * i, 2 * i + 2);
        figures[i] = (Char)strtoul(one.string(), nullptr, 16);
    }
    AutoPtr<FDBigInteger> value = new FDBigInteger();
    if (FAILED(value->Constructor(NumberInTheText(p[0], 16), figures,
            (Integer)NumberInTheText(p[2], 16),
            (Integer)NumberInTheText(p[3], 16)))) {
        return nullptr;
    }
    return value;
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal92(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** One step of the run, answering the value the run has reached. */
static AutoPtr<IFDBigInteger> StepOfAnFDBigInteger(
    /* [in] */ AutoPtr<IFDBigInteger> cur,
    /* [in] */ const String& step,
    /* [in, out] */ String& answer)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
            : step.Substring(colon + 1, step.GetLength());

    if (op.Equals("mk")) {
        AutoPtr<IFDBigInteger> made = MadeOfTheRun(rest);
        cur = made;
        answer = (made == nullptr) ? String("!NoSuchElementException")
                : DecOf(made);
        return cur;
    }
    if (op.Equals("vp")) {
        std::vector<String> p = PartsOfTheRun(rest);
        cur = FDBigInteger::ValueOfPow52((Integer)NumberInTheText(p[0], 16),
                                         (Integer)NumberInTheText(p[1], 16));
        answer = DecOf(cur);
        return cur;
    }
    if (op.Equals("vm")) {
        std::vector<String> p = PartsOfTheRun(rest);
        if (p.size() != 3) {
            answer = String("!NumberFormatException");
            return nullptr;
        }
        cur = FDBigInteger::ValueOfMulPow52(NumberInTheText(p[0], 16),
                                            (Integer)NumberInTheText(p[1], 16),
                                            (Integer)NumberInTheText(p[2], 16));
        answer = DecOf(cur);
        return cur;
    }

    if (cur == nullptr) {
        // java answers a NullPointerException for every ask of no number
        answer = String("!NullPointerException");
        return nullptr;
    }

    AutoPtr<IFDBigInteger> other;
    AutoPtr<IFDBigInteger> given;
    ECode ec = NOERROR;
    Integer number = 0;

    if (op.Equals("dec")) {
        answer = DecOf(cur);
        return cur;
    }
    else if (op.Equals("hx")) {
        String text;
        ec = cur->ToHexString(text);
        if (SUCCEEDED(ec)) {
            answer = text;
            return cur;
        }
    }
    else if (op.Equals("tb")) {
        AutoPtr<IBigInteger> whole;
        ec = cur->ToBigInteger(whole);
        if (SUCCEEDED(ec)) {
            whole->ToString(10, answer);
            return cur;
        }
    }
    else if (op.Equals("nb") || op.Equals("bias")) {
        ec = cur->GetNormalizationBias(number);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", number);
            return cur;
        }
    }
    else if (op.Equals("cmp")) {
        other = MadeOfTheRun(rest);
        if (other == nullptr) {
            answer = String("!NoSuchElementException");
            return cur;
        }
        ec = cur->Cmp(other, number);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", number);
            return cur;
        }
    }
    else if (op.Equals("cmpv")) {
        std::vector<String> p = PartsOfTheRun(rest);
        other = FDBigInteger::ValueOfPow52((Integer)NumberInTheText(p[0], 16),
                                          (Integer)NumberInTheText(p[1], 16));
        ec = cur->Cmp(other, number);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", number);
            return cur;
        }
    }
    else if (op.Equals("cp52")) {
        std::vector<String> p = PartsOfTheRun(rest);
        ec = cur->CmpPow52((Integer)NumberInTheText(p[0], 16),
                           (Integer)NumberInTheText(p[1], 16), number);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", number);
            return cur;
        }
    }
    else if (op.Equals("aac")) {
        Integer cut = rest.IndexOf('/');
        AutoPtr<IFDBigInteger> x = MadeOfTheRun(rest.Substring(0, cut));
        AutoPtr<IFDBigInteger> y = MadeOfTheRun(
                rest.Substring(cut + 1, rest.GetLength()));
        if ((x == nullptr) || (y == nullptr)) {
            answer = String("!NoSuchElementException");
            return cur;
        }
        ec = cur->AddAndCmp(x, y, number);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", number);
            return cur;
        }
    }
    else if (op.Equals("sl")) {
        // java reads this one in ten
        ec = cur->LeftShift((Integer)NumberInTheText(rest, 10), given);
        if (SUCCEEDED(ec)) {
            answer = (given == cur) ? String("same") : String("-");
            return given;
        }
    }
    else if (op.Equals("mi")) {
        cur->MakeImmutable();
        answer = String("done");
        return cur;
    }
    else if (op.Equals("md")) {
        ec = cur->MultBy10(given);
        if (SUCCEEDED(ec)) {
            answer = (given == cur) ? String("same") : String("-");
            return given;
        }
    }
    else if (op.Equals("mp")) {
        std::vector<String> p = PartsOfTheRun(rest);
        ec = cur->MultByPow52((Integer)NumberInTheText(p[0], 16),
                              (Integer)NumberInTheText(p[1], 16), given);
        if (SUCCEEDED(ec)) {
            answer = (given == cur) ? String("same") : String("-");
            return given;
        }
    }
    else if (op.Equals("lis")) {
        other = MadeOfTheRun(rest);
        if (other == nullptr) {
            answer = String("!NoSuchElementException");
            return cur;
        }
        ec = cur->LeftInplaceSub(other, given);
        if (SUCCEEDED(ec)) {
            answer = (given == nullptr) ? String("none") : DecOf(given);
            // java hands back the minuend and leaves the run on it
            return cur;
        }
    }
    else if (op.Equals("ris")) {
        other = MadeOfTheRun(rest);
        if (other == nullptr) {
            answer = String("!NoSuchElementException");
            return cur;
        }
        ec = cur->RightInplaceSub(other, given);
        if (SUCCEEDED(ec)) {
            answer = (given == nullptr) ? String("none") : DecOf(given);
            // java works the answer into the subtrahend, so the run stays
            // on the minuend
            return cur;
        }
    }
    else if (op.Equals("qri")) {
        other = MadeOfTheRun(rest);
        if (other == nullptr) {
            answer = String("!NoSuchElementException");
            return cur;
        }
        ec = cur->QuoRemIteration(other, number);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", number);
            return cur;
        }
    }
    else {
        answer = String("!RuntimeException");
        return cur;
    }

    answer = NameOfTheRefusal92(ec);
    return cur;
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfAnFDBigInteger(
    /* [in] */ const char* row)
{
    String out;
    String all(row);
    AutoPtr<IFDBigInteger> cur;
    Integer from = 0;
    while (from <= all.GetLength()) {
        Integer semi = all.IndexOf(";", from);
        if (semi < 0) {
            semi = all.GetLength();
        }
        String step = all.Substring(from, semi);
        from = semi + 1;
        if (step.GetLength() == 0) {
            continue;
        }

        String answer;
        cur = StepOfAnFDBigInteger(cur, step, answer);

        if (out.GetLength() > 0) {
            out += String("|");
        }
        out += answer;
    }
    return out;
}

static const WhatJavaAnsweredOfAnFDBigInteger JAVA_ANSWERED_OF_AN_FDBIGINT[] = {
    { "mk:0_30_0_1;dec;hx", "0|0|0" },
    { "mk:0_313233_0_3;dec;hx", "123|123|0000007b" },
    { "mk:0_31303030_0_4;dec;hx;nb", "1000|1000|000003e8|18" },
    { "mk:0_31303031_0_4;dec;hx;nb", "1001|1001|000003e9|18" },
    { "mk:123_3030343536_0_5;dec;hx", "29100456|29100456|01bc09a8" },
    { "mk:0_303037_0_3;dec;nb", "7|7|25" },
    { "mk:0_373030_0_3;dec;nb", "700|700|18" },
    { "mk:0_31_2_1;dec;hx", "0|0|0" },
    { "mk:0_313233_1_2;dec;hx", "2|2|00000002" },
    { "mk:2_31_1_1;dec;hx", "2|2|00000002" },
    { "vp:0_0;dec;hx", "1|1|00000001" },
    { "vp:1_0;dec;nb", "5|5|25" },
    { "vp:0_1;dec;nb", "2|2|26" },
    { "vp:3_5;dec;tb", "4000|4000|4000" },
    { "vp:1_53;dec;hx", "48357032784585166988247040|48357032784585166988247040|002800000000000000000000" },
    { "vp:153_0;dec;tb", "892958899439277329856080897113547624571804683455311454074317065021587996802139215371443767078259398163424261213573459556422297939284311524317220541726594720285557826075066610162856124767931270441896629552758213321794755756855010986328125|892958899439277329856080897113547624571804683455311454074317065021587996802139215371443767078259398163424261213573459556422297939284311524317220541726594720285557826075066610162856124767931270441896629552758213321794755756855010986328125|892958899439277329856080897113547624571804683455311454074317065021587996802139215371443767078259398163424261213573459556422297939284311524317220541726594720285557826075066610162856124767931270441896629552758213321794755756855010986328125" },
    { "vp:0_3e8;dec", "10715086071862673209484250490600018105614048117055336074437503883703510511249361224931983788156958581275946729175531468251871452856923140435984577574698574803934567774824230985421074605062371141877954182153046474983581941267398767559165543946077062914571196477686542167660429831652624386837205668069376|10715086071862673209484250490600018105614048117055336074437503883703510511249361224931983788156958581275946729175531468251871452856923140435984577574698574803934567774824230985421074605062371141877954182153046474983581941267398767559165543946077062914571196477686542167660429831652624386837205668069376" },
    { "vm:7b_0_0;dec;hx;tb", "123|123|0000007b|123" },
    { "vm:ffffffffffff_0_0;hx;tb", "281474976710655|0000ffffffffffff|281474976710655" },
    { "vm:7b_2_3;dec;nb", "24600|24600|13" },
    { "vm:0_d_1", "0" },
    { "vm:ffffffff_0_0;nb;dec", "4294967295|28|4294967295" },
    { "vm:3fffffff_0_0;nb", "1073741823|30" },
    { "vm:fffffff_0_0;nb", "268435455|0" },
    { "vm:1_0_1f;nb", "2147483648|28" },
    { "mk:0_313233_0_3;nb;sl:10;", "123|21|same" },
    { "mk:0_313233_0_3;sl:22;sl:21;sl:0;dec;nb", "123|same|same|same|1081919441731584|10" },
    { "mk:0_313233_0_3;mi;sl:40;sl:40;dec;nb", "123|done|-|same|148697875812599388488859648|5" },
    { "mk:0_313233_0_3;mi;sl:32;dec;nb;hx", "123|done|-|528280977408|21|0000007b00000000" },
    { "mk:0_393939_0_3;sl:24;sl:24;sl:24;dec;nb", "999|same|same|same|4717644116386775568482304|10" },
    { "mk:0_31_0_1;sl:20;tb;sl:28;tb", "1|same|1048576|same|281474976710656" },
    { "mk:0_31303234_0_4;nb;sl:0;dec", "1024|17|same|1024" },
    { "mk:0_31303234_0_4;mi;md;dec;nb", "1024|done|-|10240|14" },
    { "mk:123_00_0_1;md;md;dec;hx", "4294970158|same|same|429497015800|0000006400045df8" },
    { "mk:0_31_0_1;mp:2_3;dec;tb", "1|-|200|200" },
    { "mk:0_31_0_1;mi;mp:d_a;hx", "1|done|-|0000012309ce5400" },
    { "mk:0_3831_0_2;qri:0_39_0_1;qri:0_39_0_1;qri:0_39_0_1", "81|9|0|0" },
    { "mk:0_3831_0_2;mi;qri:0_39_0_1", "81|done|9" },
    { "mk:0_313030_0_3;qri:0_33_0_1;qri:0_33_0_1;dec", "100|33|3|10" },
    { "mk:0_31_0_1;qri:0_32_0_1", "1|0" },
    { "mk:0_35463545313030_0_7;bias", "7271100|5" },
    { "mk:0_313233_0_3;bias;mi;tb", "123|21|done|123" },
    { "mk:0_31303030_0_4;lis:0_31_0_1;dec;nb", "1000|999|999|18" },
    { "mk:0_31303030_0_4;lis:0_393939_0_3;dec;nb", "1000|1|1|27" },
    { "mk:0_31303030_0_4;lis:0_31303030_0_4;dec;hx", "1000|0|0|0" },
    { "mk:0_31303030_0_4;lis:0_31303031_0_4", "1000|4294967295" },
    { "mk:0_38353839393334353932_0_a;lis:0_34323934393637333033_0_a;dec;nb", "8589934592|4294967289|4294967289|28" },
    { "mk:0_31303030_0_4;mi;ris:0_393939_0_3;dec;nb", "1000|done|1|1000|18" },
    { "mk:0_31303030_0_4;mi;ris:0_31303031_0_4;dec", "1000|done|4294967295|1000" },
    { "mk:0_31303030_0_4;mi;ris:0_31_0_1;dec;nb", "1000|done|999|1000|18" },
    { "mk:0_31303030,30_0_5;mi;ris:0_31_0_1;dec", "10000|done|9999|10000" },
    { "mk:0_313030_0_3;cmp:0_31_0_1;cmp:0_313030_0_3;cmp:0_31303030_0_4", "100|1|0|-1" },
    { "mk:0_313030_0_3;cp52:0_0;cp52:1_0;cp52:3_5;cp52:0_20;cp52:0_1f", "100|1|1|-1|-1|-1" },
    { "mk:0_313233_0_3;aac:0_31_0_1/0_31_0_1;aac:0_3530_0_2/0_3530_0_2;aac:0_30_0_1/0_30_0_1", "123|1|1|1" },
    { "mk:0_31_0_1;cmpv:0_0;dec;hx", "1|0|1|00000001" },
    { "mk:0_30_0_1;hx;nb;sl:5;tb", "0|0|!IllegalArgumentException|same|0" },
    { "mk:0_323535_0_3;hx;tb", "255|000000ff|255" },
    { "mk:0_313233343536373839_0_9;hx;tb;dec", "123456789|075bcd15|123456789|123456789" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_AN_FDBIGINT \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_AN_FDBIGINT) / \
               sizeof(JAVA_ANSWERED_OF_AN_FDBIGINT[0])))

TEST(FDBigIntegerTest, WhatJavaAnswersToEachOfTheseRuns)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_AN_FDBIGINT;  i++) {
        String got = AskOfAnFDBigInteger(JAVA_ANSWERED_OF_AN_FDBIGINT[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_AN_FDBIGINT[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_AN_FDBIGINT[i].spec;
    }
}

