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

#include "como.core.CMath.h"
#include "como/core/Math.h"
#include <vector>
#include "como.core.IMath.h"
#include "como.core.MathStatic.Class.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <limits.h>
#include <math.h>
#include <limits>
#include <stdint.h>
#include <string.h>

using namespace como;
using namespace como::core;
using como::core::Math;

/**
 * A static utility contract has no constructor in the CDL, so the
 * coclass is created through its generated factory.
 */
/*
 * The elementary functions are static members of java.lang.Math, so
 * they are reached through the Class interface the coclass serves:
 * one object is made, and it is asked for that interface. The
 * object itself still serves IMath, which is left with E and PI.
 */
static AutoPtr<MathStatic::Class> NewMath()
{
    AutoPtr<IMath> object;
    ECode ec = CMath::New(IID_IMath, (IInterface**)&object);
    EXPECT_EQ(NOERROR, ec);
    return MathStatic::Class::Probe(object.Get());
}

/**
 * The constants of the contract are metadata, not an implementation
 * detail. The code generator used to print a value written in decimal
 * notation with 6 digits after the point only, so that a client reading
 * the contract compiled 3.141593 from a declared 3.141592653589793.
 * These two assertions are the ones that keep that from coming back.
 */
TEST(MathTest, TestContractConstants)
{
    EXPECT_EQ(2.718281828459045, IMath::E);
    EXPECT_EQ(3.141592653589793, IMath::PI);

    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    /** The identity that ties the two constants to each other. */
    Double degrees = 0.0;
    EXPECT_EQ(NOERROR, math->ToDegrees(IMath::PI, degrees));
    EXPECT_DOUBLE_EQ(180.0, degrees);

    Double radians = 0.0;
    EXPECT_EQ(NOERROR, math->ToRadians(180.0, radians));
    EXPECT_EQ(IMath::PI, radians);
}

TEST(MathTest, TestAbs)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Integer i = 0;
    EXPECT_EQ(NOERROR, math->Abs(-7, i));
    EXPECT_EQ(7, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, math->Abs((Long)-7, l));
    EXPECT_EQ((Long)7, l);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, math->Abs(-7.5f, f));
    EXPECT_FLOAT_EQ(7.5f, f);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Abs(-7.5, d));
    EXPECT_DOUBLE_EQ(7.5, d);

    /*
     * abs of the smallest Integer has no positive counterpart, it stays
     * negative, exactly as it does in Java.
     */
    EXPECT_EQ(NOERROR, math->Abs(INT_MIN, i));
    EXPECT_EQ(INT_MIN, i);

    /** The sign of a zero is observable, abs has to clear it. */
    EXPECT_EQ(NOERROR, math->Abs(-0.0, d));
    EXPECT_EQ(0, signbit(d));

    EXPECT_EQ(NOERROR, math->Abs(-0.0f, f));
    EXPECT_EQ(0, signbit(f));
}

TEST(MathTest, TestSignum)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Signum(-3.5, d));
    EXPECT_EQ(-1.0, d);

    EXPECT_EQ(NOERROR, math->Signum(3.5, d));
    EXPECT_EQ(1.0, d);

    EXPECT_EQ(NOERROR, math->Signum(0.0, d));
    EXPECT_EQ(0.0, d);
    EXPECT_EQ(0, signbit(d));

    // the sign of a zero survives, it is the difference between the
    // two sides of the limit
    EXPECT_EQ(NOERROR, math->Signum(-0.0, d));
    EXPECT_EQ(0.0, d);
    EXPECT_EQ(1, signbit(d));

    // NaN in, NaN out
    EXPECT_EQ(NOERROR, math->Signum(NAN, d));
    EXPECT_EQ(1, isnan(d));

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, math->Signum(-3.5f, f));
    EXPECT_FLOAT_EQ(-1.0f, f);
}

TEST(MathTest, TestMinMax)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Integer i = 0;
    EXPECT_EQ(NOERROR, math->Min(-3, 5, i));
    EXPECT_EQ(-3, i);
    EXPECT_EQ(NOERROR, math->Max(-3, 5, i));
    EXPECT_EQ(5, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, math->Min((Long)-3, (Long)5, l));
    EXPECT_EQ((Long)-3, l);
    EXPECT_EQ(NOERROR, math->Max((Long)-3, (Long)5, l));
    EXPECT_EQ((Long)5, l);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, math->Min(-3.5f, 5.5f, f));
    EXPECT_FLOAT_EQ(-3.5f, f);
    EXPECT_EQ(NOERROR, math->Max(-3.5f, 5.5f, f));
    EXPECT_FLOAT_EQ(5.5f, f);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Min(-3.5, 5.5, d));
    EXPECT_DOUBLE_EQ(-3.5, d);
    EXPECT_EQ(NOERROR, math->Max(-3.5, 5.5, d));
    EXPECT_DOUBLE_EQ(5.5, d);

    /*
     * A NaN propagates through both, a comparison with it is false so
     * the answer cannot be the other operand.
     */
    EXPECT_EQ(NOERROR, math->Min(NAN, 1.0, d));
    EXPECT_EQ(1, isnan(d));
    EXPECT_EQ(NOERROR, math->Min(1.0, NAN, d));
    EXPECT_EQ(1, isnan(d));
    EXPECT_EQ(NOERROR, math->Max(NAN, 1.0, d));
    EXPECT_EQ(1, isnan(d));
    EXPECT_EQ(NOERROR, math->Max(1.0, NAN, d));
    EXPECT_EQ(1, isnan(d));

    EXPECT_EQ(NOERROR, math->Min(NAN, 1.0f, f));
    EXPECT_EQ(1, isnan(f));
    EXPECT_EQ(NOERROR, math->Min(1.0f, NAN, f));
    EXPECT_EQ(1, isnan(f));
    EXPECT_EQ(NOERROR, math->Max(NAN, 1.0f, f));
    EXPECT_EQ(1, isnan(f));
    EXPECT_EQ(NOERROR, math->Max(1.0f, NAN, f));
    EXPECT_EQ(1, isnan(f));

    /* -0.0 is smaller than 0.0 even though they compare equal. */
    EXPECT_EQ(NOERROR, math->Min(0.0, -0.0, d));
    EXPECT_EQ(1, signbit(d));
    EXPECT_EQ(NOERROR, math->Max(0.0, -0.0, d));
    EXPECT_EQ(0, signbit(d));
    EXPECT_EQ(NOERROR, math->Min(0.0f, -0.0f, f));
    EXPECT_EQ(1, signbit(f));
    EXPECT_EQ(NOERROR, math->Max(0.0f, -0.0f, f));
    EXPECT_EQ(0, signbit(f));
}

TEST(MathTest, TestTrigonometry)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Sin(0.0, d));
    EXPECT_EQ(0.0, d);
    EXPECT_EQ(NOERROR, math->Cos(0.0, d));
    EXPECT_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->Tan(0.0, d));
    EXPECT_EQ(0.0, d);

    EXPECT_EQ(NOERROR, math->Sin(IMath::PI / 2, d));
    EXPECT_DOUBLE_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->Cos(IMath::PI, d));
    EXPECT_DOUBLE_EQ(-1.0, d);

    EXPECT_EQ(NOERROR, math->Asin(1.0, d));
    EXPECT_DOUBLE_EQ(IMath::PI / 2, d);
    EXPECT_EQ(NOERROR, math->Acos(1.0, d));
    EXPECT_EQ(0.0, d);
    EXPECT_EQ(NOERROR, math->Atan(1.0, d));
    EXPECT_DOUBLE_EQ(IMath::PI / 4, d);
    EXPECT_EQ(NOERROR, math->Atan2(0.0, -1.0, d));
    EXPECT_DOUBLE_EQ(IMath::PI, d);

    EXPECT_EQ(NOERROR, math->Sinh(0.0, d));
    EXPECT_EQ(0.0, d);
    EXPECT_EQ(NOERROR, math->Cosh(0.0, d));
    EXPECT_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->Tanh(0.0, d));
    EXPECT_EQ(0.0, d);

    /*
     * The fundamental identity holds for every angle, which is a much
     * stronger statement than a table of reference values. 1e-15 is
     * about four units in the last place of 1.0.
     */
    static const Double ANGLES[] = { 0.1, 1.0, -2.5, 100.0, 1.0e6 };
    for (Integer k = 0;  k < 5;  k++) {
        Double sine = 0.0;
        Double cosine = 0.0;
        ASSERT_EQ(NOERROR, math->Sin(ANGLES[k], sine));
        ASSERT_EQ(NOERROR, math->Cos(ANGLES[k], cosine));
        EXPECT_NEAR(1.0, sine * sine + cosine * cosine, 1e-15)
                << "angle: " << ANGLES[k];
    }
}

TEST(MathTest, TestExponentialAndLogarithm)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Exp(0.0, d));
    EXPECT_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->Exp(1.0, d));
    EXPECT_DOUBLE_EQ(IMath::E, d);
    EXPECT_EQ(NOERROR, math->Log(IMath::E, d));
    EXPECT_DOUBLE_EQ(1.0, d);

    EXPECT_EQ(NOERROR, math->Log10(1000.0, d));
    EXPECT_DOUBLE_EQ(3.0, d);
    EXPECT_EQ(NOERROR, math->Log1p(0.0, d));
    EXPECT_EQ(0.0, d);
    EXPECT_EQ(NOERROR, math->Expm1(0.0, d));
    EXPECT_EQ(0.0, d);

    EXPECT_EQ(NOERROR, math->Sqrt(4.0, d));
    EXPECT_EQ(2.0, d);
    EXPECT_EQ(NOERROR, math->Sqrt(-1.0, d));
    EXPECT_EQ(1, isnan(d));

    EXPECT_EQ(NOERROR, math->Cbrt(27.0, d));
    EXPECT_DOUBLE_EQ(3.0, d);
    EXPECT_EQ(NOERROR, math->Cbrt(-8.0, d));
    EXPECT_DOUBLE_EQ(-2.0, d);

    EXPECT_EQ(NOERROR, math->Pow(2.0, 10.0, d));
    EXPECT_EQ(1024.0, d);
    EXPECT_EQ(NOERROR, math->Pow(0.0, 0.0, d));
    EXPECT_EQ(1.0, d);

    EXPECT_EQ(NOERROR, math->Hypot(3.0, 4.0, d));
    EXPECT_EQ(5.0, d);

    /** log is the inverse of exp over the whole range. */
    static const Double EXPONENTS[] = { -10.0, -0.5, 0.5, 10.0, 700.0 };
    for (Integer k = 0;  k < 5;  k++) {
        Double exponential = 0.0;
        Double logarithm = 0.0;
        ASSERT_EQ(NOERROR, math->Exp(EXPONENTS[k], exponential));
        ASSERT_EQ(NOERROR, math->Log(exponential, logarithm));
        EXPECT_DOUBLE_EQ(EXPONENTS[k], logarithm);
    }
}

TEST(MathTest, TestRounding)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Ceil(1.2, d));
    EXPECT_EQ(2.0, d);
    EXPECT_EQ(NOERROR, math->Ceil(-1.2, d));
    EXPECT_EQ(-1.0, d);
    EXPECT_EQ(NOERROR, math->Floor(1.8, d));
    EXPECT_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->Floor(-1.8, d));
    EXPECT_EQ(-2.0, d);

    /*
     * rint follows the current rounding mode, which is round half to
     * even by default, while round breaks a tie away from zero.
     */
    EXPECT_EQ(NOERROR, math->Rint(2.5, d));
    EXPECT_EQ(2.0, d);
    EXPECT_EQ(NOERROR, math->Rint(3.5, d));
    EXPECT_EQ(4.0, d);
    EXPECT_EQ(NOERROR, math->Rint(-2.5, d));
    EXPECT_EQ(-2.0, d);

    Long l = 0;
    EXPECT_EQ(NOERROR, math->Round(2.5, l));
    EXPECT_EQ((Long)3, l);
    EXPECT_EQ(NOERROR, math->Round(-2.5, l));
    EXPECT_EQ((Long)-2, l);
    EXPECT_EQ(NOERROR, math->Round(2.4, l));
    EXPECT_EQ((Long)2, l);

    // a NaN has no nearest integer, Java answers zero
    EXPECT_EQ(NOERROR, math->Round((Double)NAN, l));
    EXPECT_EQ((Long)0, l);

    Integer i = 0;
    EXPECT_EQ(NOERROR, math->Round(2.5f, i));
    EXPECT_EQ(3, i);
    EXPECT_EQ(NOERROR, math->Round(-2.5f, i));
    EXPECT_EQ(-2, i);
}

TEST(MathTest, TestIeeeRemainderAndBits)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->IEEEremainder(5.0, 2.0, d));
    EXPECT_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->IEEEremainder(5.0, 3.0, d));
    EXPECT_EQ(-1.0, d);

    EXPECT_EQ(NOERROR, math->CopySign(3.0, -4.0, d));
    EXPECT_EQ(-3.0, d);
    EXPECT_EQ(NOERROR, math->CopySign(-3.0, 4.0, d));
    EXPECT_EQ(3.0, d);
    EXPECT_EQ(NOERROR, math->CopySign(3.0, -0.0, d));
    EXPECT_EQ(-3.0, d);

    /*
     * Only the sign of the second argument takes part in the result:
     * its significand must not leak into the magnitude.
     */
    EXPECT_EQ(NOERROR, math->CopySign(1.0, 2.5, d));
    EXPECT_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->CopySign(1.0, -2.5, d));
    EXPECT_EQ(-1.0, d);
    EXPECT_EQ(NOERROR, math->CopySign(0.0, -1.0, d));
    EXPECT_EQ(1, signbit(d));
    EXPECT_EQ(NOERROR, math->CopySign(-0.0, 1.0, d));
    EXPECT_EQ(0, signbit(d));

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, math->CopySign(3.0f, -4.0f, f));
    EXPECT_FLOAT_EQ(-3.0f, f);

    /*
     * The exponent is the unbiased one, and the special values keep the
     * raw exponent field: an infinity holds 0x7FF (1024) and a zero or
     * a subnormal holds 0 (-1023).
     */
    Integer e = 0;
    EXPECT_EQ(NOERROR, math->GetExponent(1.0, e));
    EXPECT_EQ(0, e);
    EXPECT_EQ(NOERROR, math->GetExponent(2.0, e));
    EXPECT_EQ(1, e);
    EXPECT_EQ(NOERROR, math->GetExponent(1024.0, e));
    EXPECT_EQ(10, e);
    EXPECT_EQ(NOERROR, math->GetExponent(0.0, e));
    EXPECT_EQ(-1023, e);
    EXPECT_EQ(NOERROR, math->GetExponent(ldexp(1.0, -1074), e));
    EXPECT_EQ(-1023, e);
    EXPECT_EQ(NOERROR, math->GetExponent((Double)INFINITY, e));
    EXPECT_EQ(1024, e);
    EXPECT_EQ(NOERROR, math->GetExponent((Double)NAN, e));
    EXPECT_EQ(1024, e);

    EXPECT_EQ(NOERROR, math->GetExponent(1.0f, e));
    EXPECT_EQ(0, e);
    EXPECT_EQ(NOERROR, math->GetExponent(0.0f, e));
    EXPECT_EQ(-127, e);
    EXPECT_EQ(NOERROR, math->GetExponent((Float)INFINITY, e));
    EXPECT_EQ(128, e);
    EXPECT_EQ(NOERROR, math->GetExponent(-2.0f, e));
    EXPECT_EQ(1, e);

    /* a unit in the last place is a spacing, not an epsilon */
    EXPECT_EQ(NOERROR, math->Ulp(1.0, d));
    EXPECT_EQ(ldexp(1.0, -52), d);
    EXPECT_EQ(NOERROR, math->Ulp(-1.0, d));
    EXPECT_EQ(ldexp(1.0, -52), d);
    EXPECT_EQ(NOERROR, math->Ulp(0.0, d));
    EXPECT_EQ(ldexp(1.0, -1074), d);
    EXPECT_EQ(NOERROR, math->Ulp((Float)1.0f, f));
    EXPECT_FLOAT_EQ(ldexp(1.0f, -23), f);

    EXPECT_EQ(NOERROR, math->NextUp(0.0, d));
    EXPECT_EQ(ldexp(1.0, -1074), d);
    EXPECT_EQ(NOERROR, math->NextDown(0.0, d));
    EXPECT_EQ(-ldexp(1.0, -1074), d);
    EXPECT_EQ(NOERROR, math->NextUp(1.0, d));
    EXPECT_EQ(1.0 + ldexp(1.0, -52), d);
    EXPECT_EQ(NOERROR, math->NextAfter(1.0, 2.0, d));
    EXPECT_EQ(1.0 + ldexp(1.0, -52), d);
    EXPECT_EQ(NOERROR, math->NextAfter(1.0, 1.0, d));
    EXPECT_EQ(1.0, d);
}

TEST(MathTest, TestIntegerDivision)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Integer i = 0;
    EXPECT_EQ(NOERROR, math->FloorDiv(-7, 3, i));
    EXPECT_EQ(-3, i);
    EXPECT_EQ(NOERROR, math->FloorMod(-7, 3, i));
    EXPECT_EQ(2, i);
    EXPECT_EQ(NOERROR, math->FloorDiv(7, -3, i));
    EXPECT_EQ(-3, i);
    EXPECT_EQ(NOERROR, math->FloorMod(7, -3, i));
    EXPECT_EQ(-2, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, math->FloorDiv((Long)-7, (Long)3, l));
    EXPECT_EQ((Long)-3, l);
    EXPECT_EQ(NOERROR, math->FloorMod((Long)-7, (Long)3, l));
    EXPECT_EQ((Long)2, l);

    /*
     * The two of them are defined by a single identity, and the
     * remainder always takes the sign of the divisor, which is what
     * makes them different from the C operators.
     */
    for (Integer a = -7;  a <= 7;  a++) {
        for (Integer b = -4;  b <= 4;  b++) {
            if (b == 0) {
                continue;
            }
            Integer quotient = 0;
            Integer remainder = 0;
            ASSERT_EQ(NOERROR, math->FloorDiv(a, b, quotient)) << a << "/" << b;
            ASSERT_EQ(NOERROR, math->FloorMod(a, b, remainder)) << a << "/" << b;
            EXPECT_EQ(a, quotient * b + remainder) << a << "/" << b;
            if (b > 0) {
                EXPECT_GE(remainder, 0) << a << "/" << b;
                EXPECT_LT(remainder, b) << a << "/" << b;
            }
            else {
                EXPECT_LE(remainder, 0) << a << "/" << b;
                EXPECT_GT(remainder, b) << a << "/" << b;
            }
        }
    }
}

/*--------------------------------------------------------------------------
 * The whole-number divisions at the edges of the type.
 *
 * java works both of them out through a product, and at these two edges that
 * product is not a value the type can hold: 2147483647 with a divisor of -2
 * asks for 2147483648, and the smallest value over -1 asks for the same. The
 * answers below are java's (jprobe FD), and the reason this case exists is
 * that the product used to be written out in full: in the tree with the
 * undefined-behaviour sanitizer, asking floorMod(2147483647, -4) reported
 *
 *     Math.h:740:31: runtime error: signed integer overflow: -4 * -536870912
 *     Math.h:740:33: runtime error: signed integer overflow: 2147483647 - -2147483648
 *
 * which is a product the compiler may do anything it likes with. Both
 * divisions now ask the remainder instead.
 *------------------------------------------------------------------------*/
TEST(MathTest, TheWholeNumberDivisionsAtTheEdgesOfTheType)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    Integer i = 0;
    EXPECT_EQ(NOERROR, math->FloorDiv((Integer)0x7fffffff, -2, i));
    EXPECT_EQ(-1073741824, i);
    EXPECT_EQ(NOERROR, math->FloorMod((Integer)0x7fffffff, -2, i));
    EXPECT_EQ(-1, i);
    EXPECT_EQ(NOERROR, math->FloorDiv((Integer)0x7fffffff, -4, i));
    EXPECT_EQ(-536870912, i);
    EXPECT_EQ(NOERROR, math->FloorMod((Integer)0x7fffffff, -4, i));
    EXPECT_EQ(-1, i);
    EXPECT_EQ(NOERROR, math->FloorDiv((Integer)0x80000000, -1, i));
    EXPECT_EQ((Integer)0x80000000, i);
    EXPECT_EQ(NOERROR, math->FloorMod((Integer)0x80000000, -1, i));
    EXPECT_EQ(0, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, math->FloorDiv((Long)0x7fffffffffffffffll, (Long)-2, l));
    EXPECT_EQ((Long)0xc000000000000000ll, l);
    EXPECT_EQ(NOERROR, math->FloorMod((Long)0x7fffffffffffffffll, (Long)-2, l));
    EXPECT_EQ((Long)-1, l);
    EXPECT_EQ(NOERROR, math->FloorDiv((Long)0x8000000000000000ll, (Long)-1, l));
    EXPECT_EQ((Long)0x8000000000000000ll, l);
    EXPECT_EQ(NOERROR, math->FloorMod((Long)0x8000000000000000ll, (Long)-1, l));
    EXPECT_EQ((Long)0, l);
}

TEST(MathTest, TestSpecialValues)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Boolean b = false;
    EXPECT_EQ(NOERROR, math->IsNaN((Double)NAN, b));
    EXPECT_TRUE(b);
    EXPECT_EQ(NOERROR, math->IsNaN(1.0, b));
    EXPECT_FALSE(b);
    EXPECT_EQ(NOERROR, math->IsNaN((Float)NAN, b));
    EXPECT_TRUE(b);

    EXPECT_EQ(NOERROR, math->IsInfinite((Double)INFINITY, b));
    EXPECT_TRUE(b);
    EXPECT_EQ(NOERROR, math->IsInfinite(1.0, b));
    EXPECT_FALSE(b);

    EXPECT_EQ(NOERROR, math->IsFinite(1.0, b));
    EXPECT_TRUE(b);
    EXPECT_EQ(NOERROR, math->IsFinite((Double)INFINITY, b));
    EXPECT_FALSE(b);
    EXPECT_EQ(NOERROR, math->IsFinite((Double)NAN, b));
    EXPECT_FALSE(b);
}

TEST(MathTest, TestRandom)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Double first = -1.0;
    Boolean belowHalf = false;
    Boolean aboveHalf = false;
    for (Integer k = 0;  k < 1000;  k++) {
        Double d = -1.0;
        ASSERT_EQ(NOERROR, math->Random(d)) << "draw: " << k;

        /* the contract of random() is a value in [0.0, 1.0) */
        ASSERT_GE(d, 0.0) << "draw: " << k;
        ASSERT_LT(d, 1.0) << "draw: " << k;

        if (first < 0.0) {
            first = d;
        }
        belowHalf = belowHalf || (d < 0.5);
        aboveHalf = aboveHalf || (d >= 0.5);
    }

    /* a constant sequence would pass the range check above */
    EXPECT_GE(first, 0.0);
    EXPECT_TRUE(belowHalf);
    EXPECT_TRUE(aboveHalf);
}

/**
 * The metadata is what the FFI, the ArkTS bridge and the RPC read to
 * resolve a method, so every declared method and every constant of the
 * contract has to be described by it, with the value it was declared
 * with.
 */
TEST(MathTest, TestMetadata)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    ECode ec = CoGetCoclassMetadata(CID_CMath, nullptr, metaCoclass);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(metaCoclass != nullptr);

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CMath", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    ASSERT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    /** Every declared method, with the number of its overloads. */
    struct MethodCase {
        const char* mName;
        Integer mOverloadNumber;
    };
    static const MethodCase DECLARED_METHODS[] = {
        { "Abs", 4 },           { "Acos", 1 },      { "Asin", 1 },
        { "Atan", 1 },          { "Atan2", 1 },     { "Cbrt", 1 },
        { "Ceil", 1 },          { "CopySign", 2 },  { "Cos", 1 },
        { "Cosh", 1 },          { "Exp", 1 },       { "Expm1", 1 },
        { "Floor", 1 },         { "FloorDiv", 2 },  { "FloorMod", 2 },
        { "GetExponent", 2 },   { "Hypot", 1 },     { "IEEEremainder", 1 },
        { "IsFinite", 1 },      { "IsInfinite", 1 },{ "IsNaN", 2 },
        { "Log", 1 },           { "Log10", 1 },     { "Log1p", 1 },
        { "Max", 4 },           { "Min", 4 },       { "NextAfter", 2 },
        { "NextDown", 2 },      { "NextUp", 2 },    { "Pow", 1 },
        { "Random", 1 },        { "Rint", 1 },      { "Round", 2 },
        { "Scalb", 2 },
        { "Signum", 2 },        { "Sin", 1 },       { "Sinh", 1 },
        { "Sqrt", 1 },          { "Tan", 1 },       { "Tanh", 1 },
        { "ToDegrees", 1 },     { "ToRadians", 1 }, { "Ulp", 2 },
    };
    static const Integer METHOD_NUMBER = sizeof(DECLARED_METHODS) /
            sizeof(DECLARED_METHODS[0]);
    static const Integer OVERLOAD_NUMBER = 64;

    /** The constants of the contract, with the value they were declared with. */
    struct ConstantCase {
        const char* mName;
        Double mValue;
    };
    static const ConstantCase CONSTANTS[] = {
        { "E",  2.718281828459045 },
        { "PI", 3.141592653589793 },
    };
    static const Integer CONSTANT_NUMBER = sizeof(CONSTANTS) /
            sizeof(CONSTANTS[0]);

    /*
     * The constants are declared on IMath and the methods on the interface
     * COMO sets aside for the statics of a coclass, Class in the namespace
     * of this one. The metadata has to be able to describe both: it is what
     * the FFI, the ArkTS bridge and the RPC resolve a method against.
     */
    Boolean foundConstants = false;
    Boolean foundMethods = false;
    for (Integer i = 0;  i < interfaceNumber;  i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);

        String interfaceNs;
        interfaces[i]->GetNamespace(interfaceNs);

        if (strcmp(interfaceName.string(), "IMath") == 0) {
            foundConstants = true;
            EXPECT_STREQ("como::core", interfaceNs.string());

            /*
             * Nothing of java.lang.Math is answered here any more: every
             * method of it is a member of the Class interface, which is what
             * keeps them from being taken for methods that are answered
             * about an object of their own.
             */
            Integer declaredNumber = 0;
            interfaces[i]->GetDeclaredMethodNumber(declaredNumber);
            EXPECT_EQ(0, declaredNumber);

            Integer constantNumber = 0;
            interfaces[i]->GetConstantNumber(constantNumber);
            EXPECT_GE(constantNumber, CONSTANT_NUMBER);

            for (Integer k = 0;  k < CONSTANT_NUMBER;  k++) {
                AutoPtr<IMetaConstant> constant;
                EXPECT_EQ(NOERROR, interfaces[i]->GetConstant(
                        String(CONSTANTS[k].mName), constant))
                        << "constant: " << CONSTANTS[k].mName;
                ASSERT_TRUE(constant != nullptr)
                        << "constant: " << CONSTANTS[k].mName;

                AutoPtr<IMetaValue> metaValue;
                EXPECT_EQ(NOERROR, constant->GetValue(metaValue))
                        << "constant: " << CONSTANTS[k].mName;
                ASSERT_TRUE(metaValue != nullptr)
                        << "constant: " << CONSTANTS[k].mName;

                Double value = 0.0;
                EXPECT_EQ(NOERROR, metaValue->GetDoubleValue(value))
                        << "constant: " << CONSTANTS[k].mName;
                EXPECT_EQ(CONSTANTS[k].mValue, value)
                        << "constant: " << CONSTANTS[k].mName;
            }
            continue;
        }

        if ((strcmp(interfaceName.string(), "Class") != 0) ||
                (strcmp(interfaceNs.string(), "como::core::MathStatic") != 0)) {
            continue;
        }
        foundMethods = true;

        Integer declaredNumber = 0;
        interfaces[i]->GetDeclaredMethodNumber(declaredNumber);
        EXPECT_EQ(OVERLOAD_NUMBER, declaredNumber);

        Array<IMetaMethod*> methods(declaredNumber);
        ASSERT_GE(declaredNumber, 1);
        interfaces[i]->GetDeclaredMethods(methods);
        ASSERT_EQ(declaredNumber, methods.GetLength());

        Array<Integer> overloads(METHOD_NUMBER);
        for (Integer m = 0;  m < METHOD_NUMBER;  m++) {
            overloads[m] = 0;
        }
        for (Integer m = 0;  m < methods.GetLength();  m++) {
            String methodName;
            methods[m]->GetName(methodName);

            Boolean declared = false;
            for (Integer d = 0;  d < METHOD_NUMBER;  d++) {
                if (strcmp(methodName.string(), DECLARED_METHODS[d].mName) == 0) {
                    overloads[d] = overloads[d] + 1;
                    declared = true;
                    break;
                }
            }
            EXPECT_TRUE(declared) << "unexpected method: " << methodName.string();
        }
        for (Integer d = 0;  d < METHOD_NUMBER;  d++) {
            EXPECT_EQ(DECLARED_METHODS[d].mOverloadNumber, overloads[d])
                    << "method: " << DECLARED_METHODS[d].mName;
        }
    }

    EXPECT_TRUE(foundConstants) << "no IMath interface in the metadata of CMath";
    EXPECT_TRUE(foundMethods) << "no Class interface in the metadata of CMath";
}

//-------------------------------------------------------------------------
// The edges of the arithmetic. These follow harmony-tests
// java/lang/MathTest: test_minDD / test_maxDD (which compare the written
// forms of the answers because -0.0 and +0.0 are equal to each other and a
// NaN is equal to nothing), test_signum_D, test_roundD and test_copySign_DD.
//
// The thing being asked of each of these is not the arithmetic so much as
// what the answer is when the arithmetic has no answer to give: the least
// Integer has no absolute value that fits in an Integer, and a NaN asked
// for its minimum or its sign is answered with a NaN.
//-------------------------------------------------------------------------

TEST(MathTest, TheLeastIntegerHasNoAbsoluteValueThatFits)
{
    // Math.abs answers the least Integer unchanged: there is no Integer
    // that is minus that. The same is true of the least Long.
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Integer ia;
    ASSERT_EQ(NOERROR, math->Abs(INT32_MIN, ia));
    EXPECT_EQ(INT32_MIN, ia) << "abs of the least Integer";
    EXPECT_TRUE(ia < 0) << "the absolute value of the least Integer is negative";

    Long la;
    ASSERT_EQ(NOERROR, math->Abs(INT64_MIN, la));
    EXPECT_EQ(INT64_MIN, la) << "abs of the least Long";
    EXPECT_TRUE(la < 0) << "the absolute value of the least Long is negative";

    // Zero with a sign on it loses the sign, and a NaN stays a NaN.
    Double d;
    ASSERT_EQ(NOERROR, math->Abs(-0.0, d));
    EXPECT_EQ(0.0, d);
    EXPECT_FALSE(std::signbit(d)) << "abs of -0.0 is +0.0";

    ASSERT_EQ(NOERROR, math->Abs(-5.0, d));
    EXPECT_EQ(5.0, d);

    Double nan = std::numeric_limits<Double>::quiet_NaN();
    ASSERT_EQ(NOERROR, math->Abs(nan, d));
    EXPECT_TRUE(d != d) << "abs of a NaN is a NaN";
}

TEST(MathTest, TheLeastOfTwoNumbersWhereOneIsNotANumber)
{
    // Where one of the two is not a number, the answer is not a number.
    // That is the whole of what min and max have to say about a NaN, and
    // it holds whichever of the two it is.
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Double nan = std::numeric_limits<Double>::quiet_NaN();
    Double d;

    ASSERT_EQ(NOERROR, math->Min(nan, 1.0, d));
    EXPECT_TRUE(d != d) << "min(NaN, 1.0)";
    ASSERT_EQ(NOERROR, math->Min(1.0, nan, d));
    EXPECT_TRUE(d != d) << "min(1.0, NaN)";
    ASSERT_EQ(NOERROR, math->Max(nan, 1.0, d));
    EXPECT_TRUE(d != d) << "max(NaN, 1.0)";
    ASSERT_EQ(NOERROR, math->Max(1.0, nan, d));
    EXPECT_TRUE(d != d) << "max(1.0, NaN)";
}

TEST(MathTest, TheLeastAndGreatestOfTheTwoZeros)
{
    // test_minDD and test_maxDD compare the written forms of the answers,
    // because 0.0 and -0.0 are equal to each other and only their bits tell
    // them apart: the least of the two is the one with the sign on it, and
    // the greatest is the one without.
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Double d;
    ASSERT_EQ(NOERROR, math->Min(0.0, -0.0, d));
    EXPECT_TRUE(std::signbit(d)) << "min(0.0, -0.0) is -0.0";
    ASSERT_EQ(NOERROR, math->Min(-0.0, 0.0, d));
    EXPECT_TRUE(std::signbit(d)) << "min(-0.0, 0.0) is -0.0";

    ASSERT_EQ(NOERROR, math->Max(0.0, -0.0, d));
    EXPECT_FALSE(std::signbit(d)) << "max(0.0, -0.0) is +0.0";
    ASSERT_EQ(NOERROR, math->Max(-0.0, 0.0, d));
    EXPECT_FALSE(std::signbit(d)) << "max(-0.0, 0.0) is +0.0";

    Float f;
    ASSERT_EQ(NOERROR, math->Min(0.0f, -0.0f, f));
    EXPECT_TRUE(std::signbit(f)) << "min(0.0f, -0.0f) is -0.0f";
    ASSERT_EQ(NOERROR, math->Max(0.0f, -0.0f, f));
    EXPECT_FALSE(std::signbit(f)) << "max(0.0f, -0.0f) is +0.0f";
}

TEST(MathTest, WhatIsAskedOfTheSignOfANumber)
{
    // test_signum_D: a NaN has no sign, so what is asked for its sign is a
    // NaN; and the sign of zero is zero, keeping the sign it was given.
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Double nan = std::numeric_limits<Double>::quiet_NaN();
    Double d;
    ASSERT_EQ(NOERROR, math->Signum(nan, d));
    EXPECT_TRUE(d != d) << "signum of a NaN is a NaN";

    ASSERT_EQ(NOERROR, math->Signum(0.0, d));
    EXPECT_EQ(0.0, d);
    EXPECT_FALSE(std::signbit(d)) << "signum(0.0) is +0.0";

    ASSERT_EQ(NOERROR, math->Signum(-0.0, d));
    EXPECT_EQ(0.0, d);
    EXPECT_TRUE(std::signbit(d)) << "signum(-0.0) is -0.0";

    ASSERT_EQ(NOERROR, math->Signum(-5.0, d));
    EXPECT_EQ(-1.0, d);
    ASSERT_EQ(NOERROR, math->Signum(5.0, d));
    EXPECT_EQ(1.0, d);
}

TEST(MathTest, RoundingGoesTowardsTheGreaterNumber)
{
    // test_roundD asks for -90.89 rounded and is told -91: rounding is
    // floor(x + 0.5), so the halves go up and the negative halves go up
    // too, which is why -90.89 (whose half is -90.5 and a little less) is
    // -91 and not -90.
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Long l;
    ASSERT_EQ(NOERROR, math->Round(-90.89, l));
    EXPECT_EQ(-91LL, l) << "round(-90.89)";

    ASSERT_EQ(NOERROR, math->Round(0.5, l));
    EXPECT_EQ(1LL, l) << "round(0.5)";
    ASSERT_EQ(NOERROR, math->Round(-0.5, l));
    EXPECT_EQ(0LL, l) << "round(-0.5)";
    ASSERT_EQ(NOERROR, math->Round(-1.5, l));
    EXPECT_EQ(-1LL, l) << "round(-1.5)";

    // A NaN rounds to nothing at all, and a value too great for a Long is
    // answered as the greatest Long there is.
    Double nan = std::numeric_limits<Double>::quiet_NaN();
    ASSERT_EQ(NOERROR, math->Round(nan, l));
    EXPECT_EQ(0LL, l) << "round of a NaN";

    ASSERT_EQ(NOERROR, math->Round(std::numeric_limits<Double>::infinity(), l));
    EXPECT_EQ(INT64_MAX, l) << "round of an endless value";
    ASSERT_EQ(NOERROR, math->Round(-std::numeric_limits<Double>::infinity(), l));
    EXPECT_EQ(INT64_MIN, l) << "round of an endless value the other way";
}

TEST(MathTest, AFloorThatGoesDownRatherThanTowardsZero)
{
    // floorDiv and floorMod go with the floor of the quotient, so the
    // remainder carries the sign of the divisor rather than of the dividend
    // - which is what an ordinary % does not do.
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    struct Case { Integer x, y, div, mod; };
    Case cases[] = {
        {  7,  3,  2,  1 },
        { -7,  3, -3,  2 },
        {  7, -3, -3, -2 },
        { -7, -3,  2, -1 },
    };

    for (Integer i = 0; i < 4; ++i) {
        const Case& c = cases[i];
        Integer dv, md;
        ASSERT_EQ(NOERROR, math->FloorDiv(c.x, c.y, dv)) << "case " << i;
        ASSERT_EQ(NOERROR, math->FloorMod(c.x, c.y, md)) << "case " << i;
        EXPECT_EQ(c.div, dv) << "floorDiv(" << c.x << ", " << c.y << ")";
        EXPECT_EQ(c.mod, md) << "floorMod(" << c.x << ", " << c.y << ")";
        // The two always agree: x == floorDiv(x,y)*y + floorMod(x,y).
        EXPECT_EQ(c.x, dv * c.y + md) << "the two agree, case " << i;
    }
}

TEST(MathTest, ASignTakenFromOneNumberAndGivenToAnother)
{
    // test_copySign_DD walks a table of values and asks for each one's
    // magnitude to be given the sign of every other. The two ends are the
    // interesting ones: a NaN has a sign all the same, and so does zero.
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    Double values[] = {
         std::numeric_limits<Double>::infinity(),
         std::numeric_limits<Double>::max(),
         2.3,
         std::numeric_limits<Double>::min(),
         0.0,
        -0.0,
        -std::numeric_limits<Double>::min(),
        -4.5,
        -std::numeric_limits<Double>::max(),
        -std::numeric_limits<Double>::infinity(),
    };
    const Integer n = 10;

    for (Integer i = 0; i < n; ++i) {
        for (Integer j = 0; j < n; ++j) {
            Double d;
            ASSERT_EQ(NOERROR, math->CopySign(values[i], values[j], d))
                    << "i=" << i << " j=" << j;
            // The magnitude is the first one's, the sign the second's.
            EXPECT_EQ(std::fabs(values[i]), std::fabs(d))
                    << "magnitude, i=" << i << " j=" << j;
            EXPECT_EQ(std::signbit(values[j]), std::signbit(d))
                    << "sign, i=" << i << " j=" << j;
        }
    }

    Double nan = std::numeric_limits<Double>::quiet_NaN();
    Double d;
    ASSERT_EQ(NOERROR, math->CopySign(1.0, nan, d));
    EXPECT_EQ(1.0, d) << "a NaN sign is taken as a positive one";
    ASSERT_EQ(NOERROR, math->CopySign(1.0, -nan, d));
    EXPECT_EQ(-1.0, d) << "a NaN with a sign on it gives that sign";
}

TEST(MathTest, TiesAreSettledTowardsTheEvenNumber)
{
    // rint settles a half towards whichever of the two neighbours is even,
    // which is why 0.5 goes down and 1.5 goes up.
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_TRUE(math != nullptr);

    struct Case { Double in, want; };
    Case cases[] = {
        {  0.5,  0.0 },
        {  1.5,  2.0 },
        {  2.5,  2.0 },
        {  3.5,  4.0 },
        { -0.5, -0.0 },
        { -1.5, -2.0 },
    };
    for (Integer i = 0; i < 6; ++i) {
        Double d;
        ASSERT_EQ(NOERROR, math->Rint(cases[i].in, d)) << "case " << i;
        EXPECT_EQ(cases[i].want, d) << "rint(" << cases[i].in << ")";
        if (cases[i].want == 0.0) {
            EXPECT_EQ(std::signbit(cases[i].want), std::signbit(d))
                    << "the sign of the zero, case " << i;
        }
    }
}

/*--------------------------------------------------------------------------
 * What java answers of a number, of a pair of them, and of the whole-number
 * divisions.
 *
 * Only what the language pins down exactly is asked here: the sign and the
 * rounding of a number, the two neighbours of it, its ulp, its exponent, the
 * square root, the two conversions of an angle, and the whole-number division
 * that rounds downwards. The sine, the logarithm and the like are left out on
 * purpose: they are answered by whatever the machine's library answers, and a
 * difference in the last place there is not this library's doing.
 *------------------------------------------------------------------------*/

/** One number and what java answers of it. */
struct AnsweredOfANumber {
    const char* figures;
    const char* answers;
};

/** One whole number and what java answers of it. */
struct AnsweredOfAWhole {
    const char* figures;
    const char* answers;
};

/** One number taken with another and what java answers. */
struct AnsweredOfAPair105 {
    const char* figures;
    const char* answers;
};

/** The figures of a number, as java writes them. */
static String BitsOfADouble105(
    /* [in] */ Double value)
{
    return String::Format("%llx", (unsigned long long)Math::DoubleToRawLongBits(value));
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal105(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_ARITHMETIC_EXCEPTION) {
        return String("!ArithmeticException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** What java answers of one number. */
static String AskOfOneNumber(
    /* [in] */ Double value)
{
    AutoPtr<MathStatic::Class> cls = NewMath();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }

    std::vector<String> answers;
    ECode ec = NOERROR;
    Double one = 0.0;
    Float single = 0.0f;
    Long wide = 0;
    Integer number = 0;

    ec = cls->Abs(value, one);
    answers.push_back(SUCCEEDED(ec) ? BitsOfADouble105(one) : NameOfTheRefusal105(ec));

    single = (Float)value;
    answers.push_back(String::Format("%x",
            (unsigned int)Math::FloatToRawIntegerBits(single)));

    ec = cls->Ceil(value, one);
    answers.push_back(SUCCEEDED(ec) ? BitsOfADouble105(one) : NameOfTheRefusal105(ec));
    ec = cls->Floor(value, one);
    answers.push_back(SUCCEEDED(ec) ? BitsOfADouble105(one) : NameOfTheRefusal105(ec));
    ec = cls->Rint(value, one);
    answers.push_back(SUCCEEDED(ec) ? BitsOfADouble105(one) : NameOfTheRefusal105(ec));

    ec = cls->Round(value, wide);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", wide)
            : NameOfTheRefusal105(ec));

    ec = cls->Signum(value, one);
    answers.push_back(SUCCEEDED(ec) ? BitsOfADouble105(one) : NameOfTheRefusal105(ec));
    ec = cls->Ulp(value, one);
    answers.push_back(SUCCEEDED(ec) ? BitsOfADouble105(one) : NameOfTheRefusal105(ec));
    ec = cls->NextUp(value, one);
    answers.push_back(SUCCEEDED(ec) ? BitsOfADouble105(one) : NameOfTheRefusal105(ec));
    ec = cls->NextDown(value, one);
    answers.push_back(SUCCEEDED(ec) ? BitsOfADouble105(one) : NameOfTheRefusal105(ec));

    ec = cls->GetExponent(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal105(ec));

    ec = cls->Sqrt(value, one);
    answers.push_back(SUCCEEDED(ec) ? BitsOfADouble105(one) : NameOfTheRefusal105(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

/** What java answers of one whole number. */
static String AskOfOneWhole(
    /* [in] */ Integer value)
{
    AutoPtr<MathStatic::Class> cls = NewMath();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }

    std::vector<String> answers;
    ECode ec = NOERROR;
    Integer number = 0;
    Long wide = 0;

    ec = cls->Abs(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal105(ec));
    ec = cls->Max(value, 0, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal105(ec));
    ec = cls->Min(value, 0, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal105(ec));

    const Integer divisors[] = {4, -4, 0};
    for (Integer i = 0;  i < 3;  i++) {
        number = 0;
        ec = cls->FloorDiv(value, divisors[i], number);
        answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal105(ec));
        number = 0;
        ec = cls->FloorMod(value, divisors[i], number);
        answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal105(ec));
    }

    Long asWide = (Long)value;
    ec = cls->Abs(asWide, wide);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", wide)
            : NameOfTheRefusal105(ec));
    ec = cls->FloorDiv(asWide, (Long)4, wide);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", wide)
            : NameOfTheRefusal105(ec));
    ec = cls->FloorMod(asWide, (Long)4, wide);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", wide)
            : NameOfTheRefusal105(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

/** What java answers of one number taken with another. */
static String AskOfAPair105(
    /* [in] */ Long figures)
{
    AutoPtr<MathStatic::Class> cls = NewMath();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }
    Double value = Math::LongBitsToDouble(figures);

    std::vector<String> answers;
    ECode ec = NOERROR;
    Double one = 0.0;

    ec = cls->IEEEremainder(value, 3.0, one);
    answers.push_back(SUCCEEDED(ec) ? BitsOfADouble105(one) : NameOfTheRefusal105(ec));
    ec = cls->CopySign(value, -1.0, one);
    answers.push_back(SUCCEEDED(ec) ? BitsOfADouble105(one) : NameOfTheRefusal105(ec));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

static const AnsweredOfANumber ANSWERED_OF_EACH_NUMBER[] = {
    { "0", "0|0|0|0|0|0|0|1|1|8000000000000001|-1023|0" },
    { "8000000000000000", "0|80000000|8000000000000000|8000000000000000|8000000000000000|0|8000000000000000|1|1|8000000000000001|-1023|8000000000000000" },
    { "3ff0000000000000", "3ff0000000000000|3f800000|3ff0000000000000|3ff0000000000000|3ff0000000000000|1|3ff0000000000000|3cb0000000000000|3ff0000000000001|3fefffffffffffff|0|3ff0000000000000" },
    { "bff0000000000000", "3ff0000000000000|bf800000|bff0000000000000|bff0000000000000|bff0000000000000|-1|bff0000000000000|3cb0000000000000|bfefffffffffffff|bff0000000000001|0|fff8000000000000" },
    { "3fe0000000000000", "3fe0000000000000|3f000000|3ff0000000000000|0|0|1|3ff0000000000000|3ca0000000000000|3fe0000000000001|3fdfffffffffffff|-1|3fe6a09e667f3bcd" },
    { "4004000000000000", "4004000000000000|40200000|4008000000000000|4000000000000000|4000000000000000|3|3ff0000000000000|3cc0000000000000|4004000000000001|4003ffffffffffff|1|3ff94c583ada5b53" },
    { "c00c000000000000", "400c000000000000|c0600000|c008000000000000|c010000000000000|c010000000000000|-3|bff0000000000000|3cc0000000000000|c00bffffffffffff|c00c000000000001|1|fff8000000000000" },
    { "7fefffffffffffff", "7fefffffffffffff|7f800000|7fefffffffffffff|7fefffffffffffff|7fefffffffffffff|9223372036854775807|3ff0000000000000|7ca0000000000000|7ff0000000000000|7feffffffffffffe|1023|5fefffffffffffff" },
    { "ffefffffffffffff", "7fefffffffffffff|ff800000|ffefffffffffffff|ffefffffffffffff|ffefffffffffffff|-9223372036854775808|bff0000000000000|7ca0000000000000|ffeffffffffffffe|fff0000000000000|1023|fff8000000000000" },
    { "10000000000000", "10000000000000|0|3ff0000000000000|0|0|0|3ff0000000000000|1|10000000000001|fffffffffffff|-1022|2000000000000000" },
    { "1", "1|0|3ff0000000000000|0|0|0|3ff0000000000000|1|2|0|-1023|1e60000000000000" },
    { "7ff0000000000000", "7ff0000000000000|7f800000|7ff0000000000000|7ff0000000000000|7ff0000000000000|9223372036854775807|3ff0000000000000|7ff0000000000000|7ff0000000000000|7fefffffffffffff|1024|7ff0000000000000" },
    { "fff0000000000000", "7ff0000000000000|ff800000|fff0000000000000|fff0000000000000|fff0000000000000|-9223372036854775808|bff0000000000000|7ff0000000000000|ffefffffffffffff|fff0000000000000|1024|fff8000000000000" },
    { "7ff8000000000000", "7ff8000000000000|7fc00000|7ff8000000000000|7ff8000000000000|7ff8000000000000|0|7ff8000000000000|7ff8000000000000|7ff8000000000000|7ff8000000000000|1024|7ff8000000000000" },
    { "400921fb54442d18", "400921fb54442d18|40490fdb|4010000000000000|4008000000000000|4008000000000000|3|3ff0000000000000|3cc0000000000000|400921fb54442d19|400921fb54442d17|1|3ffc5bf891b4ef6a" },
    { "c00921fb54442d18", "400921fb54442d18|c0490fdb|c008000000000000|c010000000000000|c008000000000000|-3|bff0000000000000|3cc0000000000000|c00921fb54442d17|c00921fb54442d19|1|fff8000000000000" },
    { "7e37e43c8800759c", "7e37e43c8800759c|7f800000|7e37e43c8800759c|7e37e43c8800759c|7e37e43c8800759c|9223372036854775807|3ff0000000000000|7af0000000000000|7e37e43c8800759d|7e37e43c8800759b|996|5f138d352e5096af" },
    { "54b249ad2594c37d", "54b249ad2594c37d|7f800000|54b249ad2594c37d|54b249ad2594c37d|54b249ad2594c37d|9223372036854775807|3ff0000000000000|5170000000000000|54b249ad2594c37e|54b249ad2594c37c|332|4a511b0ec57e649a" },
    { "4008000000000000", "4008000000000000|40400000|4008000000000000|4008000000000000|4008000000000000|3|3ff0000000000000|3cc0000000000000|4008000000000001|4007ffffffffffff|1|3ffbb67ae8584caa" },
    { "c008000000000000", "4008000000000000|c0400000|c008000000000000|c008000000000000|c008000000000000|-3|bff0000000000000|3cc0000000000000|c007ffffffffffff|c008000000000001|1|fff8000000000000" },
    { "4330000000000000", "4330000000000000|59800000|4330000000000000|4330000000000000|4330000000000000|4503599627370496|3ff0000000000000|3ff0000000000000|4330000000000001|432fffffffffffff|52|4190000000000000" },
    { "3ff8000000000000", "3ff8000000000000|3fc00000|4000000000000000|3ff0000000000000|4000000000000000|2|3ff0000000000000|3cb0000000000000|3ff8000000000001|3ff7ffffffffffff|0|3ff3988e1409212e" },
};

static const AnsweredOfAWhole ANSWERED_OF_EACH_WHOLE[] = {
    { "0", "0|0|0|0|0|0|0|!ArithmeticException|!ArithmeticException|0|0|0" },
    { "1", "1|1|0|0|1|-1|-3|!ArithmeticException|!ArithmeticException|1|0|1" },
    { "ffffffff", "1|0|-1|-1|3|0|-1|!ArithmeticException|!ArithmeticException|1|-1|3" },
    { "7", "7|7|0|1|3|-2|-1|!ArithmeticException|!ArithmeticException|7|1|3" },
    { "fffffff9", "7|0|-7|-2|1|1|-3|!ArithmeticException|!ArithmeticException|7|-2|1" },
    { "6", "6|6|0|1|2|-2|-2|!ArithmeticException|!ArithmeticException|6|1|2" },
    { "fffffffa", "6|0|-6|-2|2|1|-2|!ArithmeticException|!ArithmeticException|6|-2|2" },
    { "7fffffff", "2147483647|2147483647|0|536870911|3|-536870912|-1|!ArithmeticException|!ArithmeticException|2147483647|536870911|3" },
    { "80000000", "-2147483648|0|-2147483648|-536870912|0|536870912|0|!ArithmeticException|!ArithmeticException|2147483648|-536870912|0" },
    { "64", "100|100|0|25|0|-25|0|!ArithmeticException|!ArithmeticException|100|25|0" },
    { "ffffff9c", "100|0|-100|-25|0|25|0|!ArithmeticException|!ArithmeticException|100|-25|0" },
};

static const AnsweredOfAPair105 ANSWERED_OF_EACH_PAIR105[] = {
    { "4008000000000000", "0|c008000000000000" },
    { "4000000000000000", "bff0000000000000|c000000000000000" },
    { "c008000000000000", "8000000000000000|c008000000000000" },
    { "4000000000000000", "bff0000000000000|c000000000000000" },
    { "400921fb54442d18", "3fc21fb54442d180|c00921fb54442d18" },
    { "4000000000000000", "bff0000000000000|c000000000000000" },
    { "3ff0000000000000", "3ff0000000000000|bff0000000000000" },
    { "bff0000000000000", "bff0000000000000|bff0000000000000" },
    { "7ff8000000000000", "7ff8000000000000|fff8000000000000" },
    { "3ff0000000000000", "3ff0000000000000|bff0000000000000" },
};

#define HOW_MANY_ANSWERED_OF_A_NUMBER \
    ((Integer)(sizeof(ANSWERED_OF_EACH_NUMBER) / sizeof(ANSWERED_OF_EACH_NUMBER[0])))

#define HOW_MANY_ANSWERED_OF_A_WHOLE \
    ((Integer)(sizeof(ANSWERED_OF_EACH_WHOLE) / sizeof(ANSWERED_OF_EACH_WHOLE[0])))

#define HOW_MANY_ANSWERED_OF_A_PAIR105 \
    ((Integer)(sizeof(ANSWERED_OF_EACH_PAIR105) / sizeof(ANSWERED_OF_EACH_PAIR105[0])))

TEST(MathTest, WhatJavaAnswersOfEachNumberAndOfEachWhole)
{
    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_NUMBER;  i++) {
        const AnsweredOfANumber& row = ANSWERED_OF_EACH_NUMBER[i];
        Long figures = (Long)strtoull(row.figures, nullptr, 16);
        String got = AskOfOneNumber(Math::LongBitsToDouble(figures));
        EXPECT_STREQ(row.answers, got.string()) << "the number: " << row.figures;
    }

    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_WHOLE;  i++) {
        const AnsweredOfAWhole& row = ANSWERED_OF_EACH_WHOLE[i];
        Integer value = (Integer)strtol(row.figures, nullptr, 16);
        String got = AskOfOneWhole(value);
        EXPECT_STREQ(row.answers, got.string()) << "the whole number: " << row.figures;
    }

    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_PAIR105;  i++) {
        const AnsweredOfAPair105& row = ANSWERED_OF_EACH_PAIR105[i];
        Long figures = (Long)strtoull(row.figures, nullptr, 16);
        String got = AskOfAPair105(figures);
        EXPECT_STREQ(row.answers, got.string()) << "the pair: " << row.figures;
    }
}



/*--------------------------------------------------------------------------
 * The floats next to a float, and the float next to one in the direction of a
 * double.
 *
 * java.lang.Math has nextUp(float), nextDown(float) and nextAfter(float,
 * double), and the first two are not the double answers narrowed: the
 * neighbour of 1.0f is 1.0000001f, a distance no double narrowed to a float
 * can hold, while the neighbour of 1.0d is a distance a float cannot hold at
 * all. The third one takes the direction as a double so that it may stand
 * between two floats, and the two of them being the same number answers the
 * second one narrowed - which is how the sign of a zero is kept.
 *
 * The answers are read from test/libcore/probes/core/math/NF142.java, which
 * prints the bits of every float it is asked about: two spellings of one value
 * are one answer, one bit in the last place is not.
 *------------------------------------------------------------------------*/

/** One float and the two floats next to it. */
struct NeighboursOfAFloat {
    const char* figures;
    const char* above;
    const char* below;
};

/** A float, the double that says which way to go, and the float next to it. */
struct AFloatTowardsADouble {
    const char* start;
    const char* direction;
    const char* answer;
};

/**
 * The zeros, the smallest and the largest of each kind, both infinities, a
 * NaN and three ordinary numbers. The largest subnormal and the smallest
 * normal are the pair that tells a neighbour from an increment.
 */
static const NeighboursOfAFloat NEIGHBOURS_OF_A_FLOAT[] = {
    { "00000000", "00000001", "80000001" },
    { "80000000", "00000001", "80000001" },
    { "00000001", "00000002", "00000000" },
    { "80000001", "80000000", "80000002" },
    { "007fffff", "00800000", "007ffffe" },
    { "00800000", "00800001", "007fffff" },
    { "3f800000", "3f800001", "3f7fffff" },
    { "bf800000", "bf7fffff", "bf800001" },
    { "7f7fffff", "7f800000", "7f7ffffe" },
    { "ff7fffff", "ff7ffffe", "ff800000" },
    { "7f800000", "7f800000", "7f7fffff" },
    { "ff800000", "ff7fffff", "ff800000" },
    { "7fc00000", "7fc00000", "7fc00000" },
    { "40490fdb", "40490fdc", "40490fda" },
    { "41200000", "41200001", "411fffff" },
    { "42f6e979", "42f6e97a", "42f6e978" },
};

static const AFloatTowardsADouble A_FLOAT_TOWARDS_A_DOUBLE[] = {
    { "3f800000", "4000000000000000", "3f800001" },
    { "3f800000", "3ff0000000000000", "3f800000" },
    { "3f800000", "0000000000000000", "3f7fffff" },
    { "3f800000", "bff0000000000000", "3f7fffff" },
    { "00000000", "8000000000000000", "80000000" },
    { "80000000", "0000000000000000", "00000000" },
    { "00000000", "01a56e1fc2f8f359", "00000001" },
    { "00000000", "81a56e1fc2f8f359", "80000001" },
    { "00000000", "7e37e43c8800759c", "00000001" },
    { "7f7fffff", "7e37e43c8800759c", "7f800000" },
    { "ff7fffff", "fe37e43c8800759c", "ff800000" },
    { "00000001", "0000000000000000", "00000000" },
    { "3f800000", "7ff8000000000000", "7fc00000" },
    { "7fc00000", "3ff0000000000000", "7fc00000" },
    { "7f800000", "0000000000000000", "7f7fffff" },
    { "ff800000", "0000000000000000", "ff7fffff" },
};

#define HOW_MANY_NEIGHBOURS_OF_A_FLOAT \
    ((Integer)(sizeof(NEIGHBOURS_OF_A_FLOAT) / sizeof(NEIGHBOURS_OF_A_FLOAT[0])))

#define HOW_MANY_A_FLOAT_TOWARDS_A_DOUBLE \
    ((Integer)(sizeof(A_FLOAT_TOWARDS_A_DOUBLE) / sizeof(A_FLOAT_TOWARDS_A_DOUBLE[0])))

/** The figures of a float, as the probe writes them. */
static Integer FiguresOfAFloat(
    /* [in] */ const char* figures)
{
    return (Integer)strtoul(figures, nullptr, 16);
}

TEST(MathTest, TheFloatNextToOneOfThemAndTheOneTowardsADouble)
{
    AutoPtr<MathStatic::Class> cls = NewMath();
    ASSERT_NE(nullptr, cls.Get());

    for (Integer i = 0;  i < HOW_MANY_NEIGHBOURS_OF_A_FLOAT;  i++) {
        const NeighboursOfAFloat& row = NEIGHBOURS_OF_A_FLOAT[i];
        Float value = Math::IntegerBitsToFloat(FiguresOfAFloat(row.figures));
        Float got = 0.0f;

        ASSERT_EQ(NOERROR, cls->NextUp(value, got)) << "nextUp of " << row.figures;
        EXPECT_EQ(FiguresOfAFloat(row.above), Math::FloatToRawIntegerBits(got))
                << "nextUp of " << row.figures;

        got = 0.0f;
        ASSERT_EQ(NOERROR, cls->NextDown(value, got)) << "nextDown of " << row.figures;
        EXPECT_EQ(FiguresOfAFloat(row.below), Math::FloatToRawIntegerBits(got))
                << "nextDown of " << row.figures;
    }

    for (Integer i = 0;  i < HOW_MANY_A_FLOAT_TOWARDS_A_DOUBLE;  i++) {
        const AFloatTowardsADouble& row = A_FLOAT_TOWARDS_A_DOUBLE[i];
        Float start = Math::IntegerBitsToFloat(FiguresOfAFloat(row.start));
        Double direction = Math::LongBitsToDouble((Long)strtoull(row.direction, nullptr, 16));
        Float got = 0.0f;

        ASSERT_EQ(NOERROR, cls->NextAfter(start, direction, got))
                << "nextAfter of " << row.start << " towards " << row.direction;
        EXPECT_EQ(FiguresOfAFloat(row.answer), Math::FloatToRawIntegerBits(got))
                << "nextAfter of " << row.start << " towards " << row.direction;
    }
}


/*--------------------------------------------------------------------------
 * The two whole-number scalings, java.lang.Math.scalb(double, int) and
 * scalb(float, int).
 *
 * java writes both out instead of handing them to the platform, and the
 * details are the point: the scale factor is clamped before it is used (2099
 * for the double one, 278 for the float one), the clamping is done in two
 * stages so that scaling down rounds at most once, and the float one is
 * worked out in a double and narrowed at the end - which is one rounding, so
 * the answer is the float that a single correctly rounded multiply gives.
 * None of that follows from an ldexp, which takes an exponent with no clamp
 * and rounds a float in a float.
 *
 * The rows are read off test/libcore/probes/core/math/SC143.java, and every
 * answer is compared as bits: a zero keeps its sign, a NaN keeps its payload.
 *------------------------------------------------------------------------*/

/** A double, the power of two it is scaled by, and the double that comes out. */
struct ADoubleScaled {
    const char* figures;
    Integer scaleFactor;
    const char* answer;
};

/** A float, the power of two it is scaled by, and the float that comes out. */
struct AFloatScaled {
    const char* figures;
    Integer scaleFactor;
    const char* answer;
};

/**
 * The specials, the two edges of each kind of value and the ordinary numbers,
 * each against the scales that matter: none, one either way, the two stages
 * of the scaling down (512 and 513 for the double one, 149 and 150 for the
 * float one), the clamp itself and one past it, and the two ends of Integer.
 */
static const ADoubleScaled A_DOUBLE_SCALED[] = {
    { "7ff8000000000000", 0, "7ff8000000000000" },
    { "7ff8000000000000", 1, "7ff8000000000000" },
    { "7ff8000000000000", -1, "7ff8000000000000" },
    { "7ff8000000000000", 2, "7ff8000000000000" },
    { "7ff8000000000000", -2, "7ff8000000000000" },
    { "7ff8000000000000", 54, "7ff8000000000000" },
    { "7ff8000000000000", -54, "7ff8000000000000" },
    { "7ff8000000000000", 512, "7ff8000000000000" },
    { "7ff8000000000000", -512, "7ff8000000000000" },
    { "7ff8000000000000", 513, "7ff8000000000000" },
    { "7ff8000000000000", -513, "7ff8000000000000" },
    { "7ff8000000000000", 1022, "7ff8000000000000" },
    { "7ff8000000000000", -1022, "7ff8000000000000" },
    { "7ff8000000000000", 1023, "7ff8000000000000" },
    { "7ff8000000000000", -1023, "7ff8000000000000" },
    { "7ff8000000000000", 1024, "7ff8000000000000" },
    { "7ff8000000000000", -1024, "7ff8000000000000" },
    { "7ff8000000000000", 2099, "7ff8000000000000" },
    { "7ff8000000000000", -2099, "7ff8000000000000" },
    { "7ff8000000000000", 2100, "7ff8000000000000" },
    { "7ff8000000000000", -2100, "7ff8000000000000" },
    { "7ff8000000000000", 2147483647, "7ff8000000000000" },
    { "7ff8000000000000", -2147483647 - 1, "7ff8000000000000" },
    { "7ff0000000000000", 0, "7ff0000000000000" },
    { "7ff0000000000000", 1, "7ff0000000000000" },
    { "7ff0000000000000", -1, "7ff0000000000000" },
    { "7ff0000000000000", 2, "7ff0000000000000" },
    { "7ff0000000000000", -2, "7ff0000000000000" },
    { "7ff0000000000000", 54, "7ff0000000000000" },
    { "7ff0000000000000", -54, "7ff0000000000000" },
    { "7ff0000000000000", 512, "7ff0000000000000" },
    { "7ff0000000000000", -512, "7ff0000000000000" },
    { "7ff0000000000000", 513, "7ff0000000000000" },
    { "7ff0000000000000", -513, "7ff0000000000000" },
    { "7ff0000000000000", 1022, "7ff0000000000000" },
    { "7ff0000000000000", -1022, "7ff0000000000000" },
    { "7ff0000000000000", 1023, "7ff0000000000000" },
    { "7ff0000000000000", -1023, "7ff0000000000000" },
    { "7ff0000000000000", 1024, "7ff0000000000000" },
    { "7ff0000000000000", -1024, "7ff0000000000000" },
    { "7ff0000000000000", 2099, "7ff0000000000000" },
    { "7ff0000000000000", -2099, "7ff0000000000000" },
    { "7ff0000000000000", 2100, "7ff0000000000000" },
    { "7ff0000000000000", -2100, "7ff0000000000000" },
    { "7ff0000000000000", 2147483647, "7ff0000000000000" },
    { "7ff0000000000000", -2147483647 - 1, "7ff0000000000000" },
    { "fff0000000000000", 0, "fff0000000000000" },
    { "fff0000000000000", 1, "fff0000000000000" },
    { "fff0000000000000", -1, "fff0000000000000" },
    { "fff0000000000000", 2, "fff0000000000000" },
    { "fff0000000000000", -2, "fff0000000000000" },
    { "fff0000000000000", 54, "fff0000000000000" },
    { "fff0000000000000", -54, "fff0000000000000" },
    { "fff0000000000000", 512, "fff0000000000000" },
    { "fff0000000000000", -512, "fff0000000000000" },
    { "fff0000000000000", 513, "fff0000000000000" },
    { "fff0000000000000", -513, "fff0000000000000" },
    { "fff0000000000000", 1022, "fff0000000000000" },
    { "fff0000000000000", -1022, "fff0000000000000" },
    { "fff0000000000000", 1023, "fff0000000000000" },
    { "fff0000000000000", -1023, "fff0000000000000" },
    { "fff0000000000000", 1024, "fff0000000000000" },
    { "fff0000000000000", -1024, "fff0000000000000" },
    { "fff0000000000000", 2099, "fff0000000000000" },
    { "fff0000000000000", -2099, "fff0000000000000" },
    { "fff0000000000000", 2100, "fff0000000000000" },
    { "fff0000000000000", -2100, "fff0000000000000" },
    { "fff0000000000000", 2147483647, "fff0000000000000" },
    { "fff0000000000000", -2147483647 - 1, "fff0000000000000" },
    { "0000000000000000", 0, "0000000000000000" },
    { "0000000000000000", 1, "0000000000000000" },
    { "0000000000000000", -1, "0000000000000000" },
    { "0000000000000000", 2, "0000000000000000" },
    { "0000000000000000", -2, "0000000000000000" },
    { "0000000000000000", 54, "0000000000000000" },
    { "0000000000000000", -54, "0000000000000000" },
    { "0000000000000000", 512, "0000000000000000" },
    { "0000000000000000", -512, "0000000000000000" },
    { "0000000000000000", 513, "0000000000000000" },
    { "0000000000000000", -513, "0000000000000000" },
    { "0000000000000000", 1022, "0000000000000000" },
    { "0000000000000000", -1022, "0000000000000000" },
    { "0000000000000000", 1023, "0000000000000000" },
    { "0000000000000000", -1023, "0000000000000000" },
    { "0000000000000000", 1024, "0000000000000000" },
    { "0000000000000000", -1024, "0000000000000000" },
    { "0000000000000000", 2099, "0000000000000000" },
    { "0000000000000000", -2099, "0000000000000000" },
    { "0000000000000000", 2100, "0000000000000000" },
    { "0000000000000000", -2100, "0000000000000000" },
    { "0000000000000000", 2147483647, "0000000000000000" },
    { "0000000000000000", -2147483647 - 1, "0000000000000000" },
    { "8000000000000000", 0, "8000000000000000" },
    { "8000000000000000", 1, "8000000000000000" },
    { "8000000000000000", -1, "8000000000000000" },
    { "8000000000000000", 2, "8000000000000000" },
    { "8000000000000000", -2, "8000000000000000" },
    { "8000000000000000", 54, "8000000000000000" },
    { "8000000000000000", -54, "8000000000000000" },
    { "8000000000000000", 512, "8000000000000000" },
    { "8000000000000000", -512, "8000000000000000" },
    { "8000000000000000", 513, "8000000000000000" },
    { "8000000000000000", -513, "8000000000000000" },
    { "8000000000000000", 1022, "8000000000000000" },
    { "8000000000000000", -1022, "8000000000000000" },
    { "8000000000000000", 1023, "8000000000000000" },
    { "8000000000000000", -1023, "8000000000000000" },
    { "8000000000000000", 1024, "8000000000000000" },
    { "8000000000000000", -1024, "8000000000000000" },
    { "8000000000000000", 2099, "8000000000000000" },
    { "8000000000000000", -2099, "8000000000000000" },
    { "8000000000000000", 2100, "8000000000000000" },
    { "8000000000000000", -2100, "8000000000000000" },
    { "8000000000000000", 2147483647, "8000000000000000" },
    { "8000000000000000", -2147483647 - 1, "8000000000000000" },
    { "0000000000000001", 0, "0000000000000001" },
    { "0000000000000001", 1, "0000000000000002" },
    { "0000000000000001", -1, "0000000000000000" },
    { "0000000000000001", 2, "0000000000000004" },
    { "0000000000000001", -2, "0000000000000000" },
    { "0000000000000001", 54, "0030000000000000" },
    { "0000000000000001", -54, "0000000000000000" },
    { "0000000000000001", 512, "1cd0000000000000" },
    { "0000000000000001", -512, "0000000000000000" },
    { "0000000000000001", 513, "1ce0000000000000" },
    { "0000000000000001", -513, "0000000000000000" },
    { "0000000000000001", 1022, "3cb0000000000000" },
    { "0000000000000001", -1022, "0000000000000000" },
    { "0000000000000001", 1023, "3cc0000000000000" },
    { "0000000000000001", -1023, "0000000000000000" },
    { "0000000000000001", 1024, "3cd0000000000000" },
    { "0000000000000001", -1024, "0000000000000000" },
    { "0000000000000001", 2099, "7ff0000000000000" },
    { "0000000000000001", -2099, "0000000000000000" },
    { "0000000000000001", 2100, "7ff0000000000000" },
    { "0000000000000001", -2100, "0000000000000000" },
    { "0000000000000001", 2147483647, "7ff0000000000000" },
    { "0000000000000001", -2147483647 - 1, "0000000000000000" },
    { "000fffffffffffff", 0, "000fffffffffffff" },
    { "000fffffffffffff", 1, "001ffffffffffffe" },
    { "000fffffffffffff", -1, "0008000000000000" },
    { "000fffffffffffff", 2, "002ffffffffffffe" },
    { "000fffffffffffff", -2, "0004000000000000" },
    { "000fffffffffffff", 54, "036ffffffffffffe" },
    { "000fffffffffffff", -54, "0000000000000000" },
    { "000fffffffffffff", 512, "200ffffffffffffe" },
    { "000fffffffffffff", -512, "0000000000000000" },
    { "000fffffffffffff", 513, "201ffffffffffffe" },
    { "000fffffffffffff", -513, "0000000000000000" },
    { "000fffffffffffff", 1022, "3feffffffffffffe" },
    { "000fffffffffffff", -1022, "0000000000000000" },
    { "000fffffffffffff", 1023, "3ffffffffffffffe" },
    { "000fffffffffffff", -1023, "0000000000000000" },
    { "000fffffffffffff", 1024, "400ffffffffffffe" },
    { "000fffffffffffff", -1024, "0000000000000000" },
    { "000fffffffffffff", 2099, "7ff0000000000000" },
    { "000fffffffffffff", -2099, "0000000000000000" },
    { "000fffffffffffff", 2100, "7ff0000000000000" },
    { "000fffffffffffff", -2100, "0000000000000000" },
    { "000fffffffffffff", 2147483647, "7ff0000000000000" },
    { "000fffffffffffff", -2147483647 - 1, "0000000000000000" },
    { "0010000000000000", 0, "0010000000000000" },
    { "0010000000000000", 1, "0020000000000000" },
    { "0010000000000000", -1, "0008000000000000" },
    { "0010000000000000", 2, "0030000000000000" },
    { "0010000000000000", -2, "0004000000000000" },
    { "0010000000000000", 54, "0370000000000000" },
    { "0010000000000000", -54, "0000000000000000" },
    { "0010000000000000", 512, "2010000000000000" },
    { "0010000000000000", -512, "0000000000000000" },
    { "0010000000000000", 513, "2020000000000000" },
    { "0010000000000000", -513, "0000000000000000" },
    { "0010000000000000", 1022, "3ff0000000000000" },
    { "0010000000000000", -1022, "0000000000000000" },
    { "0010000000000000", 1023, "4000000000000000" },
    { "0010000000000000", -1023, "0000000000000000" },
    { "0010000000000000", 1024, "4010000000000000" },
    { "0010000000000000", -1024, "0000000000000000" },
    { "0010000000000000", 2099, "7ff0000000000000" },
    { "0010000000000000", -2099, "0000000000000000" },
    { "0010000000000000", 2100, "7ff0000000000000" },
    { "0010000000000000", -2100, "0000000000000000" },
    { "0010000000000000", 2147483647, "7ff0000000000000" },
    { "0010000000000000", -2147483647 - 1, "0000000000000000" },
    { "3ff0000000000000", 0, "3ff0000000000000" },
    { "3ff0000000000000", 1, "4000000000000000" },
    { "3ff0000000000000", -1, "3fe0000000000000" },
    { "3ff0000000000000", 2, "4010000000000000" },
    { "3ff0000000000000", -2, "3fd0000000000000" },
    { "3ff0000000000000", 54, "4350000000000000" },
    { "3ff0000000000000", -54, "3c90000000000000" },
    { "3ff0000000000000", 512, "5ff0000000000000" },
    { "3ff0000000000000", -512, "1ff0000000000000" },
    { "3ff0000000000000", 513, "6000000000000000" },
    { "3ff0000000000000", -513, "1fe0000000000000" },
    { "3ff0000000000000", 1022, "7fd0000000000000" },
    { "3ff0000000000000", -1022, "0010000000000000" },
    { "3ff0000000000000", 1023, "7fe0000000000000" },
    { "3ff0000000000000", -1023, "0008000000000000" },
    { "3ff0000000000000", 1024, "7ff0000000000000" },
    { "3ff0000000000000", -1024, "0004000000000000" },
    { "3ff0000000000000", 2099, "7ff0000000000000" },
    { "3ff0000000000000", -2099, "0000000000000000" },
    { "3ff0000000000000", 2100, "7ff0000000000000" },
    { "3ff0000000000000", -2100, "0000000000000000" },
    { "3ff0000000000000", 2147483647, "7ff0000000000000" },
    { "3ff0000000000000", -2147483647 - 1, "0000000000000000" },
    { "bff0000000000000", 0, "bff0000000000000" },
    { "bff0000000000000", 1, "c000000000000000" },
    { "bff0000000000000", -1, "bfe0000000000000" },
    { "bff0000000000000", 2, "c010000000000000" },
    { "bff0000000000000", -2, "bfd0000000000000" },
    { "bff0000000000000", 54, "c350000000000000" },
    { "bff0000000000000", -54, "bc90000000000000" },
    { "bff0000000000000", 512, "dff0000000000000" },
    { "bff0000000000000", -512, "9ff0000000000000" },
    { "bff0000000000000", 513, "e000000000000000" },
    { "bff0000000000000", -513, "9fe0000000000000" },
    { "bff0000000000000", 1022, "ffd0000000000000" },
    { "bff0000000000000", -1022, "8010000000000000" },
    { "bff0000000000000", 1023, "ffe0000000000000" },
    { "bff0000000000000", -1023, "8008000000000000" },
    { "bff0000000000000", 1024, "fff0000000000000" },
    { "bff0000000000000", -1024, "8004000000000000" },
    { "bff0000000000000", 2099, "fff0000000000000" },
    { "bff0000000000000", -2099, "8000000000000000" },
    { "bff0000000000000", 2100, "fff0000000000000" },
    { "bff0000000000000", -2100, "8000000000000000" },
    { "bff0000000000000", 2147483647, "fff0000000000000" },
    { "bff0000000000000", -2147483647 - 1, "8000000000000000" },
    { "3ff0000000000002", 0, "3ff0000000000002" },
    { "3ff0000000000002", 1, "4000000000000002" },
    { "3ff0000000000002", -1, "3fe0000000000002" },
    { "3ff0000000000002", 2, "4010000000000002" },
    { "3ff0000000000002", -2, "3fd0000000000002" },
    { "3ff0000000000002", 54, "4350000000000002" },
    { "3ff0000000000002", -54, "3c90000000000002" },
    { "3ff0000000000002", 512, "5ff0000000000002" },
    { "3ff0000000000002", -512, "1ff0000000000002" },
    { "3ff0000000000002", 513, "6000000000000002" },
    { "3ff0000000000002", -513, "1fe0000000000002" },
    { "3ff0000000000002", 1022, "7fd0000000000002" },
    { "3ff0000000000002", -1022, "0010000000000002" },
    { "3ff0000000000002", 1023, "7fe0000000000002" },
    { "3ff0000000000002", -1023, "0008000000000001" },
    { "3ff0000000000002", 1024, "7ff0000000000000" },
    { "3ff0000000000002", -1024, "0004000000000000" },
    { "3ff0000000000002", 2099, "7ff0000000000000" },
    { "3ff0000000000002", -2099, "0000000000000000" },
    { "3ff0000000000002", 2100, "7ff0000000000000" },
    { "3ff0000000000002", -2100, "0000000000000000" },
    { "3ff0000000000002", 2147483647, "7ff0000000000000" },
    { "3ff0000000000002", -2147483647 - 1, "0000000000000000" },
    { "7fefffffffffffff", 0, "7fefffffffffffff" },
    { "7fefffffffffffff", 1, "7ff0000000000000" },
    { "7fefffffffffffff", -1, "7fdfffffffffffff" },
    { "7fefffffffffffff", 2, "7ff0000000000000" },
    { "7fefffffffffffff", -2, "7fcfffffffffffff" },
    { "7fefffffffffffff", 54, "7ff0000000000000" },
    { "7fefffffffffffff", -54, "7c8fffffffffffff" },
    { "7fefffffffffffff", 512, "7ff0000000000000" },
    { "7fefffffffffffff", -512, "5fefffffffffffff" },
    { "7fefffffffffffff", 513, "7ff0000000000000" },
    { "7fefffffffffffff", -513, "5fdfffffffffffff" },
    { "7fefffffffffffff", 1022, "7ff0000000000000" },
    { "7fefffffffffffff", -1022, "400fffffffffffff" },
    { "7fefffffffffffff", 1023, "7ff0000000000000" },
    { "7fefffffffffffff", -1023, "3fffffffffffffff" },
    { "7fefffffffffffff", 1024, "7ff0000000000000" },
    { "7fefffffffffffff", -1024, "3fefffffffffffff" },
    { "7fefffffffffffff", 2099, "7ff0000000000000" },
    { "7fefffffffffffff", -2099, "0000000000000000" },
    { "7fefffffffffffff", 2100, "7ff0000000000000" },
    { "7fefffffffffffff", -2100, "0000000000000000" },
    { "7fefffffffffffff", 2147483647, "7ff0000000000000" },
    { "7fefffffffffffff", -2147483647 - 1, "0000000000000000" },
    { "ffefffffffffffff", 0, "ffefffffffffffff" },
    { "ffefffffffffffff", 1, "fff0000000000000" },
    { "ffefffffffffffff", -1, "ffdfffffffffffff" },
    { "ffefffffffffffff", 2, "fff0000000000000" },
    { "ffefffffffffffff", -2, "ffcfffffffffffff" },
    { "ffefffffffffffff", 54, "fff0000000000000" },
    { "ffefffffffffffff", -54, "fc8fffffffffffff" },
    { "ffefffffffffffff", 512, "fff0000000000000" },
    { "ffefffffffffffff", -512, "dfefffffffffffff" },
    { "ffefffffffffffff", 513, "fff0000000000000" },
    { "ffefffffffffffff", -513, "dfdfffffffffffff" },
    { "ffefffffffffffff", 1022, "fff0000000000000" },
    { "ffefffffffffffff", -1022, "c00fffffffffffff" },
    { "ffefffffffffffff", 1023, "fff0000000000000" },
    { "ffefffffffffffff", -1023, "bfffffffffffffff" },
    { "ffefffffffffffff", 1024, "fff0000000000000" },
    { "ffefffffffffffff", -1024, "bfefffffffffffff" },
    { "ffefffffffffffff", 2099, "fff0000000000000" },
    { "ffefffffffffffff", -2099, "8000000000000000" },
    { "ffefffffffffffff", 2100, "fff0000000000000" },
    { "ffefffffffffffff", -2100, "8000000000000000" },
    { "ffefffffffffffff", 2147483647, "fff0000000000000" },
    { "ffefffffffffffff", -2147483647 - 1, "8000000000000000" },
    { "0000000000000002", 0, "0000000000000002" },
    { "0000000000000002", 1, "0000000000000004" },
    { "0000000000000002", -1, "0000000000000001" },
    { "0000000000000002", 2, "0000000000000008" },
    { "0000000000000002", -2, "0000000000000000" },
    { "0000000000000002", 54, "0040000000000000" },
    { "0000000000000002", -54, "0000000000000000" },
    { "0000000000000002", 512, "1ce0000000000000" },
    { "0000000000000002", -512, "0000000000000000" },
    { "0000000000000002", 513, "1cf0000000000000" },
    { "0000000000000002", -513, "0000000000000000" },
    { "0000000000000002", 1022, "3cc0000000000000" },
    { "0000000000000002", -1022, "0000000000000000" },
    { "0000000000000002", 1023, "3cd0000000000000" },
    { "0000000000000002", -1023, "0000000000000000" },
    { "0000000000000002", 1024, "3ce0000000000000" },
    { "0000000000000002", -1024, "0000000000000000" },
    { "0000000000000002", 2099, "7ff0000000000000" },
    { "0000000000000002", -2099, "0000000000000000" },
    { "0000000000000002", 2100, "7ff0000000000000" },
    { "0000000000000002", -2100, "0000000000000000" },
    { "0000000000000002", 2147483647, "7ff0000000000000" },
    { "0000000000000002", -2147483647 - 1, "0000000000000000" },
};

static const AFloatScaled A_FLOAT_SCALED[] = {
    { "7fc00000", 0, "7fc00000" },
    { "7fc00000", 1, "7fc00000" },
    { "7fc00000", -1, "7fc00000" },
    { "7fc00000", 2, "7fc00000" },
    { "7fc00000", -2, "7fc00000" },
    { "7fc00000", 24, "7fc00000" },
    { "7fc00000", -24, "7fc00000" },
    { "7fc00000", 127, "7fc00000" },
    { "7fc00000", -127, "7fc00000" },
    { "7fc00000", 128, "7fc00000" },
    { "7fc00000", -128, "7fc00000" },
    { "7fc00000", 149, "7fc00000" },
    { "7fc00000", -149, "7fc00000" },
    { "7fc00000", 150, "7fc00000" },
    { "7fc00000", -150, "7fc00000" },
    { "7fc00000", 277, "7fc00000" },
    { "7fc00000", -277, "7fc00000" },
    { "7fc00000", 278, "7fc00000" },
    { "7fc00000", -278, "7fc00000" },
    { "7fc00000", 279, "7fc00000" },
    { "7fc00000", -279, "7fc00000" },
    { "7fc00000", 2147483647, "7fc00000" },
    { "7fc00000", -2147483647 - 1, "7fc00000" },
    { "7f800000", 0, "7f800000" },
    { "7f800000", 1, "7f800000" },
    { "7f800000", -1, "7f800000" },
    { "7f800000", 2, "7f800000" },
    { "7f800000", -2, "7f800000" },
    { "7f800000", 24, "7f800000" },
    { "7f800000", -24, "7f800000" },
    { "7f800000", 127, "7f800000" },
    { "7f800000", -127, "7f800000" },
    { "7f800000", 128, "7f800000" },
    { "7f800000", -128, "7f800000" },
    { "7f800000", 149, "7f800000" },
    { "7f800000", -149, "7f800000" },
    { "7f800000", 150, "7f800000" },
    { "7f800000", -150, "7f800000" },
    { "7f800000", 277, "7f800000" },
    { "7f800000", -277, "7f800000" },
    { "7f800000", 278, "7f800000" },
    { "7f800000", -278, "7f800000" },
    { "7f800000", 279, "7f800000" },
    { "7f800000", -279, "7f800000" },
    { "7f800000", 2147483647, "7f800000" },
    { "7f800000", -2147483647 - 1, "7f800000" },
    { "ff800000", 0, "ff800000" },
    { "ff800000", 1, "ff800000" },
    { "ff800000", -1, "ff800000" },
    { "ff800000", 2, "ff800000" },
    { "ff800000", -2, "ff800000" },
    { "ff800000", 24, "ff800000" },
    { "ff800000", -24, "ff800000" },
    { "ff800000", 127, "ff800000" },
    { "ff800000", -127, "ff800000" },
    { "ff800000", 128, "ff800000" },
    { "ff800000", -128, "ff800000" },
    { "ff800000", 149, "ff800000" },
    { "ff800000", -149, "ff800000" },
    { "ff800000", 150, "ff800000" },
    { "ff800000", -150, "ff800000" },
    { "ff800000", 277, "ff800000" },
    { "ff800000", -277, "ff800000" },
    { "ff800000", 278, "ff800000" },
    { "ff800000", -278, "ff800000" },
    { "ff800000", 279, "ff800000" },
    { "ff800000", -279, "ff800000" },
    { "ff800000", 2147483647, "ff800000" },
    { "ff800000", -2147483647 - 1, "ff800000" },
    { "00000000", 0, "00000000" },
    { "00000000", 1, "00000000" },
    { "00000000", -1, "00000000" },
    { "00000000", 2, "00000000" },
    { "00000000", -2, "00000000" },
    { "00000000", 24, "00000000" },
    { "00000000", -24, "00000000" },
    { "00000000", 127, "00000000" },
    { "00000000", -127, "00000000" },
    { "00000000", 128, "00000000" },
    { "00000000", -128, "00000000" },
    { "00000000", 149, "00000000" },
    { "00000000", -149, "00000000" },
    { "00000000", 150, "00000000" },
    { "00000000", -150, "00000000" },
    { "00000000", 277, "00000000" },
    { "00000000", -277, "00000000" },
    { "00000000", 278, "00000000" },
    { "00000000", -278, "00000000" },
    { "00000000", 279, "00000000" },
    { "00000000", -279, "00000000" },
    { "00000000", 2147483647, "00000000" },
    { "00000000", -2147483647 - 1, "00000000" },
    { "80000000", 0, "80000000" },
    { "80000000", 1, "80000000" },
    { "80000000", -1, "80000000" },
    { "80000000", 2, "80000000" },
    { "80000000", -2, "80000000" },
    { "80000000", 24, "80000000" },
    { "80000000", -24, "80000000" },
    { "80000000", 127, "80000000" },
    { "80000000", -127, "80000000" },
    { "80000000", 128, "80000000" },
    { "80000000", -128, "80000000" },
    { "80000000", 149, "80000000" },
    { "80000000", -149, "80000000" },
    { "80000000", 150, "80000000" },
    { "80000000", -150, "80000000" },
    { "80000000", 277, "80000000" },
    { "80000000", -277, "80000000" },
    { "80000000", 278, "80000000" },
    { "80000000", -278, "80000000" },
    { "80000000", 279, "80000000" },
    { "80000000", -279, "80000000" },
    { "80000000", 2147483647, "80000000" },
    { "80000000", -2147483647 - 1, "80000000" },
    { "00000001", 0, "00000001" },
    { "00000001", 1, "00000002" },
    { "00000001", -1, "00000000" },
    { "00000001", 2, "00000004" },
    { "00000001", -2, "00000000" },
    { "00000001", 24, "01000000" },
    { "00000001", -24, "00000000" },
    { "00000001", 127, "34800000" },
    { "00000001", -127, "00000000" },
    { "00000001", 128, "35000000" },
    { "00000001", -128, "00000000" },
    { "00000001", 149, "3f800000" },
    { "00000001", -149, "00000000" },
    { "00000001", 150, "40000000" },
    { "00000001", -150, "00000000" },
    { "00000001", 277, "7f800000" },
    { "00000001", -277, "00000000" },
    { "00000001", 278, "7f800000" },
    { "00000001", -278, "00000000" },
    { "00000001", 279, "7f800000" },
    { "00000001", -279, "00000000" },
    { "00000001", 2147483647, "7f800000" },
    { "00000001", -2147483647 - 1, "00000000" },
    { "007fffff", 0, "007fffff" },
    { "007fffff", 1, "00fffffe" },
    { "007fffff", -1, "00400000" },
    { "007fffff", 2, "017ffffe" },
    { "007fffff", -2, "00200000" },
    { "007fffff", 24, "0c7ffffe" },
    { "007fffff", -24, "00000000" },
    { "007fffff", 127, "3ffffffe" },
    { "007fffff", -127, "00000000" },
    { "007fffff", 128, "407ffffe" },
    { "007fffff", -128, "00000000" },
    { "007fffff", 149, "4afffffe" },
    { "007fffff", -149, "00000000" },
    { "007fffff", 150, "4b7ffffe" },
    { "007fffff", -150, "00000000" },
    { "007fffff", 277, "7f800000" },
    { "007fffff", -277, "00000000" },
    { "007fffff", 278, "7f800000" },
    { "007fffff", -278, "00000000" },
    { "007fffff", 279, "7f800000" },
    { "007fffff", -279, "00000000" },
    { "007fffff", 2147483647, "7f800000" },
    { "007fffff", -2147483647 - 1, "00000000" },
    { "00800000", 0, "00800000" },
    { "00800000", 1, "01000000" },
    { "00800000", -1, "00400000" },
    { "00800000", 2, "01800000" },
    { "00800000", -2, "00200000" },
    { "00800000", 24, "0c800000" },
    { "00800000", -24, "00000000" },
    { "00800000", 127, "40000000" },
    { "00800000", -127, "00000000" },
    { "00800000", 128, "40800000" },
    { "00800000", -128, "00000000" },
    { "00800000", 149, "4b000000" },
    { "00800000", -149, "00000000" },
    { "00800000", 150, "4b800000" },
    { "00800000", -150, "00000000" },
    { "00800000", 277, "7f800000" },
    { "00800000", -277, "00000000" },
    { "00800000", 278, "7f800000" },
    { "00800000", -278, "00000000" },
    { "00800000", 279, "7f800000" },
    { "00800000", -279, "00000000" },
    { "00800000", 2147483647, "7f800000" },
    { "00800000", -2147483647 - 1, "00000000" },
    { "3f800000", 0, "3f800000" },
    { "3f800000", 1, "40000000" },
    { "3f800000", -1, "3f000000" },
    { "3f800000", 2, "40800000" },
    { "3f800000", -2, "3e800000" },
    { "3f800000", 24, "4b800000" },
    { "3f800000", -24, "33800000" },
    { "3f800000", 127, "7f000000" },
    { "3f800000", -127, "00400000" },
    { "3f800000", 128, "7f800000" },
    { "3f800000", -128, "00200000" },
    { "3f800000", 149, "7f800000" },
    { "3f800000", -149, "00000001" },
    { "3f800000", 150, "7f800000" },
    { "3f800000", -150, "00000000" },
    { "3f800000", 277, "7f800000" },
    { "3f800000", -277, "00000000" },
    { "3f800000", 278, "7f800000" },
    { "3f800000", -278, "00000000" },
    { "3f800000", 279, "7f800000" },
    { "3f800000", -279, "00000000" },
    { "3f800000", 2147483647, "7f800000" },
    { "3f800000", -2147483647 - 1, "00000000" },
    { "bf800000", 0, "bf800000" },
    { "bf800000", 1, "c0000000" },
    { "bf800000", -1, "bf000000" },
    { "bf800000", 2, "c0800000" },
    { "bf800000", -2, "be800000" },
    { "bf800000", 24, "cb800000" },
    { "bf800000", -24, "b3800000" },
    { "bf800000", 127, "ff000000" },
    { "bf800000", -127, "80400000" },
    { "bf800000", 128, "ff800000" },
    { "bf800000", -128, "80200000" },
    { "bf800000", 149, "ff800000" },
    { "bf800000", -149, "80000001" },
    { "bf800000", 150, "ff800000" },
    { "bf800000", -150, "80000000" },
    { "bf800000", 277, "ff800000" },
    { "bf800000", -277, "80000000" },
    { "bf800000", 278, "ff800000" },
    { "bf800000", -278, "80000000" },
    { "bf800000", 279, "ff800000" },
    { "bf800000", -279, "80000000" },
    { "bf800000", 2147483647, "ff800000" },
    { "bf800000", -2147483647 - 1, "80000000" },
    { "3f800001", 0, "3f800001" },
    { "3f800001", 1, "40000001" },
    { "3f800001", -1, "3f000001" },
    { "3f800001", 2, "40800001" },
    { "3f800001", -2, "3e800001" },
    { "3f800001", 24, "4b800001" },
    { "3f800001", -24, "33800001" },
    { "3f800001", 127, "7f000001" },
    { "3f800001", -127, "00400000" },
    { "3f800001", 128, "7f800000" },
    { "3f800001", -128, "00200000" },
    { "3f800001", 149, "7f800000" },
    { "3f800001", -149, "00000001" },
    { "3f800001", 150, "7f800000" },
    { "3f800001", -150, "00000001" },
    { "3f800001", 277, "7f800000" },
    { "3f800001", -277, "00000000" },
    { "3f800001", 278, "7f800000" },
    { "3f800001", -278, "00000000" },
    { "3f800001", 279, "7f800000" },
    { "3f800001", -279, "00000000" },
    { "3f800001", 2147483647, "7f800000" },
    { "3f800001", -2147483647 - 1, "00000000" },
    { "7f7fffff", 0, "7f7fffff" },
    { "7f7fffff", 1, "7f800000" },
    { "7f7fffff", -1, "7effffff" },
    { "7f7fffff", 2, "7f800000" },
    { "7f7fffff", -2, "7e7fffff" },
    { "7f7fffff", 24, "7f800000" },
    { "7f7fffff", -24, "737fffff" },
    { "7f7fffff", 127, "7f800000" },
    { "7f7fffff", -127, "3fffffff" },
    { "7f7fffff", 128, "7f800000" },
    { "7f7fffff", -128, "3f7fffff" },
    { "7f7fffff", 149, "7f800000" },
    { "7f7fffff", -149, "34ffffff" },
    { "7f7fffff", 150, "7f800000" },
    { "7f7fffff", -150, "347fffff" },
    { "7f7fffff", 277, "7f800000" },
    { "7f7fffff", -277, "00000001" },
    { "7f7fffff", 278, "7f800000" },
    { "7f7fffff", -278, "00000000" },
    { "7f7fffff", 279, "7f800000" },
    { "7f7fffff", -279, "00000000" },
    { "7f7fffff", 2147483647, "7f800000" },
    { "7f7fffff", -2147483647 - 1, "00000000" },
    { "ff7fffff", 0, "ff7fffff" },
    { "ff7fffff", 1, "ff800000" },
    { "ff7fffff", -1, "feffffff" },
    { "ff7fffff", 2, "ff800000" },
    { "ff7fffff", -2, "fe7fffff" },
    { "ff7fffff", 24, "ff800000" },
    { "ff7fffff", -24, "f37fffff" },
    { "ff7fffff", 127, "ff800000" },
    { "ff7fffff", -127, "bfffffff" },
    { "ff7fffff", 128, "ff800000" },
    { "ff7fffff", -128, "bf7fffff" },
    { "ff7fffff", 149, "ff800000" },
    { "ff7fffff", -149, "b4ffffff" },
    { "ff7fffff", 150, "ff800000" },
    { "ff7fffff", -150, "b47fffff" },
    { "ff7fffff", 277, "ff800000" },
    { "ff7fffff", -277, "80000001" },
    { "ff7fffff", 278, "ff800000" },
    { "ff7fffff", -278, "80000000" },
    { "ff7fffff", 279, "ff800000" },
    { "ff7fffff", -279, "80000000" },
    { "ff7fffff", 2147483647, "ff800000" },
    { "ff7fffff", -2147483647 - 1, "80000000" },
    { "00000003", 0, "00000003" },
    { "00000003", 1, "00000006" },
    { "00000003", -1, "00000002" },
    { "00000003", 2, "0000000c" },
    { "00000003", -2, "00000001" },
    { "00000003", 24, "01c00000" },
    { "00000003", -24, "00000000" },
    { "00000003", 127, "35400000" },
    { "00000003", -127, "00000000" },
    { "00000003", 128, "35c00000" },
    { "00000003", -128, "00000000" },
    { "00000003", 149, "40400000" },
    { "00000003", -149, "00000000" },
    { "00000003", 150, "40c00000" },
    { "00000003", -150, "00000000" },
    { "00000003", 277, "7f800000" },
    { "00000003", -277, "00000000" },
    { "00000003", 278, "7f800000" },
    { "00000003", -278, "00000000" },
    { "00000003", 279, "7f800000" },
    { "00000003", -279, "00000000" },
    { "00000003", 2147483647, "7f800000" },
    { "00000003", -2147483647 - 1, "00000000" },
};

#define HOW_MANY_A_DOUBLE_SCALED \
    ((Integer)(sizeof(A_DOUBLE_SCALED) / sizeof(A_DOUBLE_SCALED[0])))

#define HOW_MANY_A_FLOAT_SCALED \
    ((Integer)(sizeof(A_FLOAT_SCALED) / sizeof(A_FLOAT_SCALED[0])))

TEST(MathTest, ThePowerOfTwoScalingsOfBothKinds)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    for (Integer i = 0;  i < HOW_MANY_A_DOUBLE_SCALED;  i++) {
        const ADoubleScaled& row = A_DOUBLE_SCALED[i];
        Double d = Math::LongBitsToDouble((Long)strtoull(row.figures, nullptr, 16));
        Double got = 0.0;

        ASSERT_EQ(NOERROR, math->Scalb(d, row.scaleFactor, got))
                << row.figures << " scaled by " << row.scaleFactor;
        EXPECT_EQ((Long)strtoull(row.answer, nullptr, 16), Math::DoubleToRawLongBits(got))
                << row.figures << " scaled by " << row.scaleFactor;
    }

    for (Integer i = 0;  i < HOW_MANY_A_FLOAT_SCALED;  i++) {
        const AFloatScaled& row = A_FLOAT_SCALED[i];
        Float f = Math::IntegerBitsToFloat(FiguresOfAFloat(row.figures));
        Float got = 0.0f;

        ASSERT_EQ(NOERROR, math->Scalb(f, row.scaleFactor, got))
                << row.figures << " scaled by " << row.scaleFactor;
        EXPECT_EQ(FiguresOfAFloat(row.answer), Math::FloatToRawIntegerBits(got))
                << row.figures << " scaled by " << row.scaleFactor;
    }
}
/*
 * What java answers for the rounding and the bit-twiddling of java.lang.Math.
 * The numbers are given by their bits, so that the same number is asked about
 * here as the one java was asked about.
 */
static Long BitsOfDouble(Double value)
{
    Long bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static Double DoubleOfBits(unsigned long long bits)
{
    Double value = 0.0;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static unsigned int BitsOfFloat(Float value)
{
    unsigned int bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static Float FloatOfBits(unsigned int bits)
{
    Float value = 0.0f;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

struct MathRoundOfDouble {
    unsigned long long bits;
    Long rounded;
};

static const MathRoundOfDouble kJavaAnsweredOfARound[] = {
    { 0x0000000000000000ULL, 0 },
    { 0x8000000000000000ULL, 0 },
    { 0x3fe0000000000000ULL, 1 },
    { 0xbfe0000000000000ULL, 0 },
    { 0x3ff8000000000000ULL, 2 },
    { 0xbff8000000000000ULL, -1 },
    { 0x4004000000000000ULL, 3 },
    { 0xc004000000000000ULL, -2 },
    { 0x3fdfffffffffffffULL, 0 },
    { 0x432fffffffffffffULL, 4503599627370496LL },
    { 0x4415af1d78b58c40ULL, 9223372036854775807LL },
    { 0xc415af1d78b58c40ULL, LONG_MIN },
    { 0x00000000000007e8ULL, 0 },
    { 0x7ff8000000000000ULL, 0 },
    { 0x7ff0000000000000ULL, 9223372036854775807LL },
    { 0xfff0000000000000ULL, LONG_MIN },
    { 0x3ff0000000000000ULL, 1 },
    { 0x3fefffffffffffffULL, 1 }
};

TEST(MathTest, WhatJavaAnswersAsTheRoundOfADouble)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    for (Integer i = 0;  i < (Integer)(sizeof(kJavaAnsweredOfARound) /
            sizeof(kJavaAnsweredOfARound[0]));  i++) {
        Long rounded = 0;
        EXPECT_EQ(NOERROR, math->Round(DoubleOfBits(kJavaAnsweredOfARound[i].bits), rounded))
                << "the bits: " << kJavaAnsweredOfARound[i].bits;
        EXPECT_EQ(kJavaAnsweredOfARound[i].rounded, rounded)
                << "the bits: " << kJavaAnsweredOfARound[i].bits;
    }
}

struct MathRoundOfFloat {
    unsigned int bits;
    Integer rounded;
};

static const MathRoundOfFloat kJavaAnsweredOfAFloatRound[] = {
    { 0x00000000U, 0 },
    { 0x80000000U, 0 },
    { 0x3f000000U, 1 },
    { 0xbf000000U, 0 },
    { 0x3fc00000U, 2 },
    { 0xbfc00000U, -1 },
    { 0x4b000000U, 8388608 },
    { 0x501502f9U, 2147483647 },
    { 0x7fc00000U, 0 },
    { 0x7f800000U, 2147483647 },
    { 0xff800000U, INT_MIN },
    { 0x3effffffU, 0 }
};

TEST(MathTest, WhatJavaAnswersAsTheRoundOfAFloat)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    for (Integer i = 0;  i < (Integer)(sizeof(kJavaAnsweredOfAFloatRound) /
            sizeof(kJavaAnsweredOfAFloatRound[0]));  i++) {
        Integer rounded = 0;
        EXPECT_EQ(NOERROR, math->Round(FloatOfBits(kJavaAnsweredOfAFloatRound[i].bits), rounded))
                << "the bits: " << kJavaAnsweredOfAFloatRound[i].bits;
        EXPECT_EQ(kJavaAnsweredOfAFloatRound[i].rounded, rounded)
                << "the bits: " << kJavaAnsweredOfAFloatRound[i].bits;
    }
}

struct MathFloorOfAQuotient {
    Integer dividend;
    Integer divisor;
    Integer quotient;
    Integer remainder;
};

static const MathFloorOfAQuotient kJavaAnsweredOfAFloor[] = {
    { 7, 3, 2, 1 },
    { -7, 3, -3, 2 },
    { 7, -3, -3, -2 },
    { -7, -3, 2, -1 },
    { INT_MIN, -1, INT_MIN, 0 },
    { INT_MIN, 1, INT_MIN, 0 },
    { 0, -1, 0, 0 },
    { 5, 5, 1, 0 }
};

TEST(MathTest, WhatJavaAnswersAsTheFloorOfAQuotient)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    for (Integer i = 0;  i < (Integer)(sizeof(kJavaAnsweredOfAFloor) /
            sizeof(kJavaAnsweredOfAFloor[0]));  i++) {
        Integer value = 0;
        EXPECT_EQ(NOERROR, math->FloorDiv(kJavaAnsweredOfAFloor[i].dividend,
                kJavaAnsweredOfAFloor[i].divisor, value))
                << "the dividend: " << kJavaAnsweredOfAFloor[i].dividend;
        EXPECT_EQ(kJavaAnsweredOfAFloor[i].quotient, value)
                << "the dividend: " << kJavaAnsweredOfAFloor[i].dividend;
        EXPECT_EQ(NOERROR, math->FloorMod(kJavaAnsweredOfAFloor[i].dividend,
                kJavaAnsweredOfAFloor[i].divisor, value))
                << "the dividend: " << kJavaAnsweredOfAFloor[i].dividend;
        EXPECT_EQ(kJavaAnsweredOfAFloor[i].remainder, value)
                << "the dividend: " << kJavaAnsweredOfAFloor[i].dividend;
    }
}

struct MathFloorOfALongQuotient {
    Long dividend;
    Long divisor;
    Long quotient;
    Long remainder;
};

static const MathFloorOfALongQuotient kJavaAnsweredOfALongFloor[] = {
    { 7LL, 3LL, 2LL, 1LL },
    { -7LL, 3LL, -3LL, 2LL },
    { 7LL, -3LL, -3LL, -2LL },
    { -7LL, -3LL, 2LL, -1LL },
    { LONG_MIN, -1LL, LONG_MIN, 0LL },
    { LONG_MIN, 1LL, LONG_MIN, 0LL },
    { 0LL, -1LL, 0LL, 0LL },
    { 5LL, 5LL, 1LL, 0LL }
};

TEST(MathTest, WhatJavaAnswersAsTheFloorOfALongQuotient)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    for (Integer i = 0;  i < (Integer)(sizeof(kJavaAnsweredOfALongFloor) /
            sizeof(kJavaAnsweredOfALongFloor[0]));  i++) {
        Long value = 0;
        EXPECT_EQ(NOERROR, math->FloorDiv(kJavaAnsweredOfALongFloor[i].dividend,
                kJavaAnsweredOfALongFloor[i].divisor, value))
                << "the dividend: " << kJavaAnsweredOfALongFloor[i].dividend;
        EXPECT_EQ(kJavaAnsweredOfALongFloor[i].quotient, value)
                << "the dividend: " << kJavaAnsweredOfALongFloor[i].dividend;
        EXPECT_EQ(NOERROR, math->FloorMod(kJavaAnsweredOfALongFloor[i].dividend,
                kJavaAnsweredOfALongFloor[i].divisor, value))
                << "the dividend: " << kJavaAnsweredOfALongFloor[i].dividend;
        EXPECT_EQ(kJavaAnsweredOfALongFloor[i].remainder, value)
                << "the dividend: " << kJavaAnsweredOfALongFloor[i].dividend;
    }
}

TEST(MathTest, WhatJavaAnswersAsTheBitsOfTheseDoubles)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    Double got = 0.0;
    Long gotBits = 0;
    Integer gotExponent = 0;

    // What is left of a number after the sign is taken off, and what the two
    // ends of the pair answer when one of them is a nothing.
    ASSERT_EQ(NOERROR, math->Abs(-0.0, got));
    EXPECT_EQ(0x0000000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Max(-0.0, 0.0, got));
    EXPECT_EQ(0x0000000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Min(-0.0, 0.0, got));
    EXPECT_EQ(0x8000000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Max(DoubleOfBits(0x7ff8000000000000ULL), 1.0, got));
    EXPECT_EQ(0x7ff8000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Min(1.0, DoubleOfBits(0x7ff8000000000000ULL), got));
    EXPECT_EQ(0x7ff8000000000000ULL, (unsigned long long)BitsOfDouble(got));

    // The sign of one number put on another, nothing included.
    ASSERT_EQ(NOERROR, math->CopySign(1.0, -0.0, got));
    EXPECT_EQ(0xbff0000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->CopySign(-1.0, 0.0, got));
    EXPECT_EQ(0x3ff0000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->CopySign(DoubleOfBits(0x7ff8000000000000ULL), -1.0, got));
    // The sign of the nothing that comes out is the sign that was asked for,
    // which is not the same number of bits as the one that went in.
    EXPECT_EQ(0xfff8000000000000ULL, (unsigned long long)BitsOfDouble(got));

    // The number that stands next to this one on the way to that one.
    ASSERT_EQ(NOERROR, math->NextAfter(1.0, 2.0, got));
    EXPECT_EQ(0x3ff0000000000001ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->NextAfter(0.0, 1.0, got));
    EXPECT_EQ(0x0000000000000001ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->NextAfter(-0.0, 0.0, got));
    EXPECT_EQ(0x0000000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->NextAfter(DoubleOfBits(0x7fefffffffffffffULL),
            DoubleOfBits(0x7ff0000000000000ULL), got));
    EXPECT_EQ(0x7ff0000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->NextUp(0.0, got));
    EXPECT_EQ(0x0000000000000001ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->NextDown(0.0, got));
    EXPECT_EQ(0x8000000000000001ULL, (unsigned long long)BitsOfDouble(got));

    // How far apart the neighbours of this one are, nothing and the ends
    // included.
    ASSERT_EQ(NOERROR, math->Ulp(0.0, got));
    EXPECT_EQ(0x0000000000000001ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Ulp(-0.0, got));
    EXPECT_EQ(0x0000000000000001ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Ulp(DoubleOfBits(0x7ff8000000000000ULL), got));
    EXPECT_EQ(0x7ff8000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Ulp(DoubleOfBits(0x7ff0000000000000ULL), got));
    EXPECT_EQ(0x7ff0000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Ulp(1.0, got));
    EXPECT_EQ(0x3cb0000000000000ULL, (unsigned long long)BitsOfDouble(got));

    // What is left of a division that is rounded to the nearest whole.
    ASSERT_EQ(NOERROR, math->IEEEremainder(5.0, 3.0, got));
    EXPECT_EQ(0xbff0000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->IEEEremainder(-5.0, 3.0, got));
    EXPECT_EQ(0x3ff0000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->IEEEremainder(5.0, 0.0, got));
    EXPECT_EQ(0xfff8000000000000ULL, (unsigned long long)BitsOfDouble(got));

    // And the three ways of taking a whole out of a number: -0.0 comes back
    // from all of them, and rint goes to the even one.
    ASSERT_EQ(NOERROR, math->Ceil(-0.5, got));
    EXPECT_EQ(0x8000000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Floor(-0.5, got));
    EXPECT_EQ(0xbff0000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Rint(2.5, got));
    EXPECT_EQ(0x4000000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Ceil(-0.0, got));
    EXPECT_EQ(0x8000000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Floor(-0.0, got));
    EXPECT_EQ(0x8000000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Rint(-0.5, got));
    EXPECT_EQ(0x8000000000000000ULL, (unsigned long long)BitsOfDouble(got));

    // The sign of a number, with nothing answering nothing.
    ASSERT_EQ(NOERROR, math->Signum(-0.0, got));
    EXPECT_EQ(0x8000000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Signum(DoubleOfBits(0x7ff8000000000000ULL), got));
    EXPECT_EQ(0x7ff8000000000000ULL, (unsigned long long)BitsOfDouble(got));
    ASSERT_EQ(NOERROR, math->Signum(-3.0, got));
    EXPECT_EQ(0xbff0000000000000ULL, (unsigned long long)BitsOfDouble(got));

    // The exponent a number is written with, which is not the same as its
    // power of two once it is a small one.
    ASSERT_EQ(NOERROR, math->GetExponent(1.0, gotExponent));
    EXPECT_EQ(0, gotExponent);
    ASSERT_EQ(NOERROR, math->GetExponent(0.5, gotExponent));
    EXPECT_EQ(-1, gotExponent);
    ASSERT_EQ(NOERROR, math->GetExponent(0.0, gotExponent));
    EXPECT_EQ(-1023, gotExponent);
    ASSERT_EQ(NOERROR, math->GetExponent(-0.0, gotExponent));
    EXPECT_EQ(-1023, gotExponent);
    ASSERT_EQ(NOERROR, math->GetExponent(DoubleOfBits(0x7ff8000000000000ULL), gotExponent));
    EXPECT_EQ(1024, gotExponent);
    ASSERT_EQ(NOERROR, math->GetExponent(DoubleOfBits(0x7ff0000000000000ULL), gotExponent));
    EXPECT_EQ(1024, gotExponent);
    ASSERT_EQ(NOERROR, math->GetExponent(0.0f, gotExponent));
    EXPECT_EQ(-127, gotExponent);

    // A whole that cannot hold what it is given is cut at the ends, not
    // wrapped.
    ASSERT_EQ(NOERROR, math->Abs(INT_MIN, gotExponent));
    EXPECT_EQ(INT_MIN, gotExponent);
    Long longValue = 0;
    ASSERT_EQ(NOERROR, math->Abs((Long)LONG_MIN, longValue));
    EXPECT_EQ(LONG_MIN, longValue);

    (void)gotBits;
}
/*
 * What java answers as the two ways between degrees and radians, by the bits of
 * the number and of each answer. The ratio of the two is what java multiplies
 * by, so that the last digit of the answer is the one it answers as well.
 */
struct MathAngleCase {
    unsigned long long degrees;
    unsigned long long radians;
    unsigned long long backToDegrees;
};

static const MathAngleCase kJavaAnsweredOfAnAngle[] = {
    { 0x0000000000000000ULL, 0x0000000000000000ULL, 0x0000000000000000ULL },
    { 0x8000000000000000ULL, 0x8000000000000000ULL, 0x8000000000000000ULL },
    { 0x3ff0000000000000ULL, 0x3f91df46a2529d39ULL, 0x404ca5dc1a63c1f8ULL },
    { 0xbff0000000000000ULL, 0xbf91df46a2529d39ULL, 0xc04ca5dc1a63c1f8ULL },
    { 0x4046800000000000ULL, 0x3fe921fb54442d18ULL, 0x40a4249ec28e2462ULL },
    { 0x4056800000000000ULL, 0x3ff921fb54442d18ULL, 0x40b4249ec28e2462ULL },
    { 0x4066800000000000ULL, 0x400921fb54442d18ULL, 0x40c4249ec28e2462ULL },
    { 0x4076800000000000ULL, 0x401921fb54442d18ULL, 0x40d4249ec28e2462ULL },
    { 0xc066800000000000ULL, 0xc00921fb54442d18ULL, 0xc0c4249ec28e2462ULL },
    { 0x4008000000000000ULL, 0x3faacee9f37bebd6ULL, 0x40657c6513cad17aULL },
    { 0x7e37e43c8800759cULL, 0x7ddaafe6d51317bbULL, 0x7e95638a23f1bc66ULL },
    { 0x01a56e1fc2f8f359ULL, 0x0147f00f350a8dddULL, 0x02032f6f0525cd6bULL },
    { 0x00000000000007e8ULL, 0x0000000000000023ULL, 0x000000000001c4ffULL },
    { 0x7ff8000000000000ULL, 0x7ff8000000000000ULL, 0x7ff8000000000000ULL },
    { 0x7ff0000000000000ULL, 0x7ff0000000000000ULL, 0x7ff0000000000000ULL },
    { 0xfff0000000000000ULL, 0xfff0000000000000ULL, 0xfff0000000000000ULL },
    { 0x3fb999999999999aULL, 0x3f5c987103b761f5ULL, 0x4016eb167b830194ULL },
    { 0x40934a456d5cfaadULL, 0x40358c1a147a61d9ULL, 0x40f144f864330dc0ULL },
    { 0x78dc9d8b3d1cc268ULL, 0x787ff6b609225d26ULL, 0x79399e2afe22c088ULL },
    { 0x3765a806006f4597ULL, 0x370830bbceeb9962ULL, 0x37c363449458e598ULL },
    { 0xe1886fbb935fa5daULL, 0xe12b4bb873a9c207ULL, 0xe1e5e06c547421b3ULL },
    { 0x9c3a48ce9260cea1ULL, 0x9bdd5c2643cfa427ULL, 0x9c9787f0f370beb9ULL },
    { 0xe0f97869c8a2b29cULL, 0xe09c735f18beb99dULL, 0xe156cd60a1d9636eULL },
    { 0x59f049c437684abbULL, 0x599231ac819c7c2dULL, 0x5a4d29f029994ce2ULL },
};

TEST(MathTest, WhatJavaAnswersAsTheAngleOfTheseDegrees)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    for (Integer i = 0;  i < (Integer)(sizeof(kJavaAnsweredOfAnAngle) /
            sizeof(kJavaAnsweredOfAnAngle[0]));  i++) {
        Double degrees = DoubleOfBits(kJavaAnsweredOfAnAngle[i].degrees);
        Double radians = 0.0;
        EXPECT_EQ(NOERROR, math->ToRadians(degrees, radians))
                << "the degrees: " << kJavaAnsweredOfAnAngle[i].degrees;
        EXPECT_EQ(kJavaAnsweredOfAnAngle[i].radians, (unsigned long long)BitsOfDouble(radians))
                << "the degrees: " << kJavaAnsweredOfAnAngle[i].degrees;
        Double back = 0.0;
        EXPECT_EQ(NOERROR, math->ToDegrees(degrees, back))
                << "the degrees: " << kJavaAnsweredOfAnAngle[i].degrees;
        EXPECT_EQ(kJavaAnsweredOfAnAngle[i].backToDegrees, (unsigned long long)BitsOfDouble(back))
                << "the degrees: " << kJavaAnsweredOfAnAngle[i].degrees;
    }
}
/*
 * What java answers as the scaling of a number by a power of two, by the bits
 * of the number and of the answer. java works the scaling out in two stages so
 * that one rounding at most happens; this keeps the same answers askable.
 */
struct MathScaleOfDouble {
    unsigned long long bits;
    Integer scaleFactor;
    unsigned long long scaled;
};

static const MathScaleOfDouble kJavaAnsweredOfAScale[] = {
    { 0x0000000000000000ULL, 0, 0x0000000000000000ULL },
    { 0x0000000000000000ULL, 1, 0x0000000000000000ULL },
    { 0x0000000000000000ULL, -1, 0x0000000000000000ULL },
    { 0x0000000000000000ULL, 512, 0x0000000000000000ULL },
    { 0x0000000000000000ULL, -512, 0x0000000000000000ULL },
    { 0x0000000000000000ULL, 2099, 0x0000000000000000ULL },
    { 0x0000000000000000ULL, -2099, 0x0000000000000000ULL },
    { 0x0000000000000000ULL, 1074, 0x0000000000000000ULL },
    { 0x0000000000000000ULL, -1075, 0x0000000000000000ULL },
    { 0x0000000000000000ULL, -2147483648, 0x0000000000000000ULL },
    { 0x0000000000000000ULL, 2147483647, 0x0000000000000000ULL },
    { 0x8000000000000000ULL, 0, 0x8000000000000000ULL },
    { 0x8000000000000000ULL, 1, 0x8000000000000000ULL },
    { 0x8000000000000000ULL, -1, 0x8000000000000000ULL },
    { 0x8000000000000000ULL, 512, 0x8000000000000000ULL },
    { 0x8000000000000000ULL, -512, 0x8000000000000000ULL },
    { 0x8000000000000000ULL, 2099, 0x8000000000000000ULL },
    { 0x8000000000000000ULL, -2099, 0x8000000000000000ULL },
    { 0x8000000000000000ULL, 1074, 0x8000000000000000ULL },
    { 0x8000000000000000ULL, -1075, 0x8000000000000000ULL },
    { 0x8000000000000000ULL, -2147483648, 0x8000000000000000ULL },
    { 0x8000000000000000ULL, 2147483647, 0x8000000000000000ULL },
    { 0x3ff0000000000000ULL, 0, 0x3ff0000000000000ULL },
    { 0x3ff0000000000000ULL, 1, 0x4000000000000000ULL },
    { 0x3ff0000000000000ULL, -1, 0x3fe0000000000000ULL },
    { 0x3ff0000000000000ULL, 512, 0x5ff0000000000000ULL },
    { 0x3ff0000000000000ULL, -512, 0x1ff0000000000000ULL },
    { 0x3ff0000000000000ULL, 2099, 0x7ff0000000000000ULL },
    { 0x3ff0000000000000ULL, -2099, 0x0000000000000000ULL },
    { 0x3ff0000000000000ULL, 1074, 0x7ff0000000000000ULL },
    { 0x3ff0000000000000ULL, -1075, 0x0000000000000000ULL },
    { 0x3ff0000000000000ULL, -2147483648, 0x0000000000000000ULL },
    { 0x3ff0000000000000ULL, 2147483647, 0x7ff0000000000000ULL },
    { 0xbff0000000000000ULL, 0, 0xbff0000000000000ULL },
    { 0xbff0000000000000ULL, 1, 0xc000000000000000ULL },
    { 0xbff0000000000000ULL, -1, 0xbfe0000000000000ULL },
    { 0xbff0000000000000ULL, 512, 0xdff0000000000000ULL },
    { 0xbff0000000000000ULL, -512, 0x9ff0000000000000ULL },
    { 0xbff0000000000000ULL, 2099, 0xfff0000000000000ULL },
    { 0xbff0000000000000ULL, -2099, 0x8000000000000000ULL },
    { 0xbff0000000000000ULL, 1074, 0xfff0000000000000ULL },
    { 0xbff0000000000000ULL, -1075, 0x8000000000000000ULL },
    { 0xbff0000000000000ULL, -2147483648, 0x8000000000000000ULL },
    { 0xbff0000000000000ULL, 2147483647, 0xfff0000000000000ULL },
    { 0x4004000000000000ULL, 0, 0x4004000000000000ULL },
    { 0x4004000000000000ULL, 1, 0x4014000000000000ULL },
    { 0x4004000000000000ULL, -1, 0x3ff4000000000000ULL },
    { 0x4004000000000000ULL, 512, 0x6004000000000000ULL },
    { 0x4004000000000000ULL, -512, 0x2004000000000000ULL },
    { 0x4004000000000000ULL, 2099, 0x7ff0000000000000ULL },
    { 0x4004000000000000ULL, -2099, 0x0000000000000000ULL },
    { 0x4004000000000000ULL, 1074, 0x7ff0000000000000ULL },
    { 0x4004000000000000ULL, -1075, 0x0000000000000001ULL },
    { 0x4004000000000000ULL, -2147483648, 0x0000000000000000ULL },
    { 0x4004000000000000ULL, 2147483647, 0x7ff0000000000000ULL },
    { 0x0000000000000001ULL, 0, 0x0000000000000001ULL },
    { 0x0000000000000001ULL, 1, 0x0000000000000002ULL },
    { 0x0000000000000001ULL, -1, 0x0000000000000000ULL },
    { 0x0000000000000001ULL, 512, 0x1cd0000000000000ULL },
    { 0x0000000000000001ULL, -512, 0x0000000000000000ULL },
    { 0x0000000000000001ULL, 2099, 0x7ff0000000000000ULL },
    { 0x0000000000000001ULL, -2099, 0x0000000000000000ULL },
    { 0x0000000000000001ULL, 1074, 0x3ff0000000000000ULL },
    { 0x0000000000000001ULL, -1075, 0x0000000000000000ULL },
    { 0x0000000000000001ULL, -2147483648, 0x0000000000000000ULL },
    { 0x0000000000000001ULL, 2147483647, 0x7ff0000000000000ULL },
    { 0x00000000000007e8ULL, 0, 0x00000000000007e8ULL },
    { 0x00000000000007e8ULL, 1, 0x0000000000000fd0ULL },
    { 0x00000000000007e8ULL, -1, 0x00000000000003f4ULL },
    { 0x00000000000007e8ULL, 512, 0x1d7fa00000000000ULL },
    { 0x00000000000007e8ULL, -512, 0x0000000000000000ULL },
    { 0x00000000000007e8ULL, 2099, 0x7ff0000000000000ULL },
    { 0x00000000000007e8ULL, -2099, 0x0000000000000000ULL },
    { 0x00000000000007e8ULL, 1074, 0x409fa00000000000ULL },
    { 0x00000000000007e8ULL, -1075, 0x0000000000000000ULL },
    { 0x00000000000007e8ULL, -2147483648, 0x0000000000000000ULL },
    { 0x00000000000007e8ULL, 2147483647, 0x7ff0000000000000ULL },
    { 0x7fefffffffffffffULL, 0, 0x7fefffffffffffffULL },
    { 0x7fefffffffffffffULL, 1, 0x7ff0000000000000ULL },
    { 0x7fefffffffffffffULL, -1, 0x7fdfffffffffffffULL },
    { 0x7fefffffffffffffULL, 512, 0x7ff0000000000000ULL },
    { 0x7fefffffffffffffULL, -512, 0x5fefffffffffffffULL },
    { 0x7fefffffffffffffULL, 2099, 0x7ff0000000000000ULL },
    { 0x7fefffffffffffffULL, -2099, 0x0000000000000000ULL },
    { 0x7fefffffffffffffULL, 1074, 0x7ff0000000000000ULL },
    { 0x7fefffffffffffffULL, -1075, 0x3cbfffffffffffffULL },
    { 0x7fefffffffffffffULL, -2147483648, 0x0000000000000000ULL },
    { 0x7fefffffffffffffULL, 2147483647, 0x7ff0000000000000ULL },
    { 0x7fe1ccf385ebc8a0ULL, 0, 0x7fe1ccf385ebc8a0ULL },
    { 0x7fe1ccf385ebc8a0ULL, 1, 0x7ff0000000000000ULL },
    { 0x7fe1ccf385ebc8a0ULL, -1, 0x7fd1ccf385ebc8a0ULL },
    { 0x7fe1ccf385ebc8a0ULL, 512, 0x7ff0000000000000ULL },
    { 0x7fe1ccf385ebc8a0ULL, -512, 0x5fe1ccf385ebc8a0ULL },
    { 0x7fe1ccf385ebc8a0ULL, 2099, 0x7ff0000000000000ULL },
    { 0x7fe1ccf385ebc8a0ULL, -2099, 0x0000000000000000ULL },
    { 0x7fe1ccf385ebc8a0ULL, 1074, 0x7ff0000000000000ULL },
    { 0x7fe1ccf385ebc8a0ULL, -1075, 0x3cb1ccf385ebc8a0ULL },
    { 0x7fe1ccf385ebc8a0ULL, -2147483648, 0x0000000000000000ULL },
    { 0x7fe1ccf385ebc8a0ULL, 2147483647, 0x7ff0000000000000ULL },
    { 0x7ff8000000000000ULL, 0, 0x7ff8000000000000ULL },
    { 0x7ff8000000000000ULL, 1, 0x7ff8000000000000ULL },
    { 0x7ff8000000000000ULL, -1, 0x7ff8000000000000ULL },
    { 0x7ff8000000000000ULL, 512, 0x7ff8000000000000ULL },
    { 0x7ff8000000000000ULL, -512, 0x7ff8000000000000ULL },
    { 0x7ff8000000000000ULL, 2099, 0x7ff8000000000000ULL },
    { 0x7ff8000000000000ULL, -2099, 0x7ff8000000000000ULL },
    { 0x7ff8000000000000ULL, 1074, 0x7ff8000000000000ULL },
    { 0x7ff8000000000000ULL, -1075, 0x7ff8000000000000ULL },
    { 0x7ff8000000000000ULL, -2147483648, 0x7ff8000000000000ULL },
    { 0x7ff8000000000000ULL, 2147483647, 0x7ff8000000000000ULL },
    { 0x7ff0000000000000ULL, 0, 0x7ff0000000000000ULL },
    { 0x7ff0000000000000ULL, 1, 0x7ff0000000000000ULL },
    { 0x7ff0000000000000ULL, -1, 0x7ff0000000000000ULL },
    { 0x7ff0000000000000ULL, 512, 0x7ff0000000000000ULL },
    { 0x7ff0000000000000ULL, -512, 0x7ff0000000000000ULL },
    { 0x7ff0000000000000ULL, 2099, 0x7ff0000000000000ULL },
    { 0x7ff0000000000000ULL, -2099, 0x7ff0000000000000ULL },
    { 0x7ff0000000000000ULL, 1074, 0x7ff0000000000000ULL },
    { 0x7ff0000000000000ULL, -1075, 0x7ff0000000000000ULL },
    { 0x7ff0000000000000ULL, -2147483648, 0x7ff0000000000000ULL },
    { 0x7ff0000000000000ULL, 2147483647, 0x7ff0000000000000ULL },
    { 0xfff0000000000000ULL, 0, 0xfff0000000000000ULL },
    { 0xfff0000000000000ULL, 1, 0xfff0000000000000ULL },
    { 0xfff0000000000000ULL, -1, 0xfff0000000000000ULL },
    { 0xfff0000000000000ULL, 512, 0xfff0000000000000ULL },
    { 0xfff0000000000000ULL, -512, 0xfff0000000000000ULL },
    { 0xfff0000000000000ULL, 2099, 0xfff0000000000000ULL },
    { 0xfff0000000000000ULL, -2099, 0xfff0000000000000ULL },
    { 0xfff0000000000000ULL, 1074, 0xfff0000000000000ULL },
    { 0xfff0000000000000ULL, -1075, 0xfff0000000000000ULL },
    { 0xfff0000000000000ULL, -2147483648, 0xfff0000000000000ULL },
    { 0xfff0000000000000ULL, 2147483647, 0xfff0000000000000ULL },
};

struct MathScaleOfFloat {
    unsigned int bits;
    Integer scaleFactor;
    unsigned int scaled;
};

static const MathScaleOfFloat kJavaAnsweredOfAFloatScale[] = {
    { 0x00000000U, 0, 0x00000000U },
    { 0x00000000U, 1, 0x00000000U },
    { 0x00000000U, -1, 0x00000000U },
    { 0x00000000U, 512, 0x00000000U },
    { 0x00000000U, -512, 0x00000000U },
    { 0x00000000U, 278, 0x00000000U },
    { 0x00000000U, -278, 0x00000000U },
    { 0x00000000U, 149, 0x00000000U },
    { 0x00000000U, -150, 0x00000000U },
    { 0x00000000U, -2147483648, 0x00000000U },
    { 0x00000000U, 2147483647, 0x00000000U },
    { 0x80000000U, 0, 0x80000000U },
    { 0x80000000U, 1, 0x80000000U },
    { 0x80000000U, -1, 0x80000000U },
    { 0x80000000U, 512, 0x80000000U },
    { 0x80000000U, -512, 0x80000000U },
    { 0x80000000U, 278, 0x80000000U },
    { 0x80000000U, -278, 0x80000000U },
    { 0x80000000U, 149, 0x80000000U },
    { 0x80000000U, -150, 0x80000000U },
    { 0x80000000U, -2147483648, 0x80000000U },
    { 0x80000000U, 2147483647, 0x80000000U },
    { 0x3f800000U, 0, 0x3f800000U },
    { 0x3f800000U, 1, 0x40000000U },
    { 0x3f800000U, -1, 0x3f000000U },
    { 0x3f800000U, 512, 0x7f800000U },
    { 0x3f800000U, -512, 0x00000000U },
    { 0x3f800000U, 278, 0x7f800000U },
    { 0x3f800000U, -278, 0x00000000U },
    { 0x3f800000U, 149, 0x7f800000U },
    { 0x3f800000U, -150, 0x00000000U },
    { 0x3f800000U, -2147483648, 0x00000000U },
    { 0x3f800000U, 2147483647, 0x7f800000U },
    { 0xbf800000U, 0, 0xbf800000U },
    { 0xbf800000U, 1, 0xc0000000U },
    { 0xbf800000U, -1, 0xbf000000U },
    { 0xbf800000U, 512, 0xff800000U },
    { 0xbf800000U, -512, 0x80000000U },
    { 0xbf800000U, 278, 0xff800000U },
    { 0xbf800000U, -278, 0x80000000U },
    { 0xbf800000U, 149, 0xff800000U },
    { 0xbf800000U, -150, 0x80000000U },
    { 0xbf800000U, -2147483648, 0x80000000U },
    { 0xbf800000U, 2147483647, 0xff800000U },
    { 0x00000001U, 0, 0x00000001U },
    { 0x00000001U, 1, 0x00000002U },
    { 0x00000001U, -1, 0x00000000U },
    { 0x00000001U, 512, 0x7f800000U },
    { 0x00000001U, -512, 0x00000000U },
    { 0x00000001U, 278, 0x7f800000U },
    { 0x00000001U, -278, 0x00000000U },
    { 0x00000001U, 149, 0x3f800000U },
    { 0x00000001U, -150, 0x00000000U },
    { 0x00000001U, -2147483648, 0x00000000U },
    { 0x00000001U, 2147483647, 0x7f800000U },
    { 0x7f7fffffU, 0, 0x7f7fffffU },
    { 0x7f7fffffU, 1, 0x7f800000U },
    { 0x7f7fffffU, -1, 0x7effffffU },
    { 0x7f7fffffU, 512, 0x7f800000U },
    { 0x7f7fffffU, -512, 0x00000000U },
    { 0x7f7fffffU, 278, 0x7f800000U },
    { 0x7f7fffffU, -278, 0x00000000U },
    { 0x7f7fffffU, 149, 0x7f800000U },
    { 0x7f7fffffU, -150, 0x347fffffU },
    { 0x7f7fffffU, -2147483648, 0x00000000U },
    { 0x7f7fffffU, 2147483647, 0x7f800000U },
    { 0x7fc00000U, 0, 0x7fc00000U },
    { 0x7fc00000U, 1, 0x7fc00000U },
    { 0x7fc00000U, -1, 0x7fc00000U },
    { 0x7fc00000U, 512, 0x7fc00000U },
    { 0x7fc00000U, -512, 0x7fc00000U },
    { 0x7fc00000U, 278, 0x7fc00000U },
    { 0x7fc00000U, -278, 0x7fc00000U },
    { 0x7fc00000U, 149, 0x7fc00000U },
    { 0x7fc00000U, -150, 0x7fc00000U },
    { 0x7fc00000U, -2147483648, 0x7fc00000U },
    { 0x7fc00000U, 2147483647, 0x7fc00000U },
    { 0x7f800000U, 0, 0x7f800000U },
    { 0x7f800000U, 1, 0x7f800000U },
    { 0x7f800000U, -1, 0x7f800000U },
    { 0x7f800000U, 512, 0x7f800000U },
    { 0x7f800000U, -512, 0x7f800000U },
    { 0x7f800000U, 278, 0x7f800000U },
    { 0x7f800000U, -278, 0x7f800000U },
    { 0x7f800000U, 149, 0x7f800000U },
    { 0x7f800000U, -150, 0x7f800000U },
    { 0x7f800000U, -2147483648, 0x7f800000U },
    { 0x7f800000U, 2147483647, 0x7f800000U },
    { 0xff800000U, 0, 0xff800000U },
    { 0xff800000U, 1, 0xff800000U },
    { 0xff800000U, -1, 0xff800000U },
    { 0xff800000U, 512, 0xff800000U },
    { 0xff800000U, -512, 0xff800000U },
    { 0xff800000U, 278, 0xff800000U },
    { 0xff800000U, -278, 0xff800000U },
    { 0xff800000U, 149, 0xff800000U },
    { 0xff800000U, -150, 0xff800000U },
    { 0xff800000U, -2147483648, 0xff800000U },
    { 0xff800000U, 2147483647, 0xff800000U },
};

TEST(MathTest, WhatJavaAnswersAsTheScaleOfThese)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    for (Integer i = 0;  i < (Integer)(sizeof(kJavaAnsweredOfAScale) /
            sizeof(kJavaAnsweredOfAScale[0]));  i++) {
        Double got = 0.0;
        EXPECT_EQ(NOERROR, math->Scalb(DoubleOfBits(kJavaAnsweredOfAScale[i].bits),
                kJavaAnsweredOfAScale[i].scaleFactor, got))
                << "the bits: " << kJavaAnsweredOfAScale[i].bits
                << " scaled by " << kJavaAnsweredOfAScale[i].scaleFactor;
        EXPECT_EQ(kJavaAnsweredOfAScale[i].scaled, (unsigned long long)BitsOfDouble(got))
                << "the bits: " << kJavaAnsweredOfAScale[i].bits
                << " scaled by " << kJavaAnsweredOfAScale[i].scaleFactor;
    }
    for (Integer i = 0;  i < (Integer)(sizeof(kJavaAnsweredOfAFloatScale) /
            sizeof(kJavaAnsweredOfAFloatScale[0]));  i++) {
        Float got = 0.0f;
        EXPECT_EQ(NOERROR, math->Scalb(FloatOfBits(kJavaAnsweredOfAFloatScale[i].bits),
                kJavaAnsweredOfAFloatScale[i].scaleFactor, got))
                << "the bits: " << kJavaAnsweredOfAFloatScale[i].bits
                << " scaled by " << kJavaAnsweredOfAFloatScale[i].scaleFactor;
        EXPECT_EQ(kJavaAnsweredOfAFloatScale[i].scaled, (unsigned int)BitsOfFloat(got))
                << "the bits: " << kJavaAnsweredOfAFloatScale[i].bits
                << " scaled by " << kJavaAnsweredOfAFloatScale[i].scaleFactor;
    }
}

