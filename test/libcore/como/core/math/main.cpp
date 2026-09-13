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
#include "como.core.IMath.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <limits.h>
#include <math.h>
#include <string.h>

using namespace como;
using namespace como::core;

/**
 * A static utility contract has no constructor in the CDL, so the
 * coclass is created through its generated factory.
 */
static AutoPtr<IMath> NewMath()
{
    AutoPtr<IMath> math;
    ECode ec = CMath::New(IID_IMath, (IInterface**)&math);
    EXPECT_EQ(NOERROR, ec);
    return math;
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

    AutoPtr<IMath> math = NewMath();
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
    AutoPtr<IMath> math = NewMath();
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
    AutoPtr<IMath> math = NewMath();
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
    AutoPtr<IMath> math = NewMath();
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
    AutoPtr<IMath> math = NewMath();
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
    AutoPtr<IMath> math = NewMath();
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
    AutoPtr<IMath> math = NewMath();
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
    AutoPtr<IMath> math = NewMath();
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
    AutoPtr<IMath> math = NewMath();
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

TEST(MathTest, TestSpecialValues)
{
    AutoPtr<IMath> math = NewMath();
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
    AutoPtr<IMath> math = NewMath();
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
        { "Max", 4 },           { "Min", 4 },       { "NextAfter", 1 },
        { "NextDown", 1 },      { "NextUp", 1 },    { "Pow", 1 },
        { "Random", 1 },        { "Rint", 1 },      { "Round", 2 },
        { "Signum", 2 },        { "Sin", 1 },       { "Sinh", 1 },
        { "Sqrt", 1 },          { "Tan", 1 },       { "Tanh", 1 },
        { "ToDegrees", 1 },     { "ToRadians", 1 }, { "Ulp", 2 },
    };
    static const Integer METHOD_NUMBER = sizeof(DECLARED_METHODS) /
            sizeof(DECLARED_METHODS[0]);
    static const Integer OVERLOAD_NUMBER = 59;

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

    Boolean found = false;
    for (Integer i = 0;  i < interfaceNumber;  i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        if (strcmp(interfaceName.string(), "IMath") != 0) {
            continue;
        }
        found = true;

        String interfaceNs;
        interfaces[i]->GetNamespace(interfaceNs);
        EXPECT_STREQ("como::core", interfaceNs.string());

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
    }

    EXPECT_TRUE(found) << "no IMath interface in the metadata of CMath";
}
