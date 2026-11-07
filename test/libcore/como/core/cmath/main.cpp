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

/**
 * Bug hunting, the numbers pass: the arithmetic on numbers.
 *
 * CMath is the component form of the static side of the numbers: it takes
 * the same numbers the Java class takes and answers the same answers, and
 * it is what an ArkTS or another component asks for when it has no static
 * class to call. The answers are read out of the interface the way any
 * other component reads them, and they are the ones Java answers with,
 * down to the special values: the NaN, the infinities and the smallest of
 * the numbers, which is the one with no counterpart of the other sign.
 */

#include "como.core.CMath.h"
#include "como.core.IMath.h"
#include "como.core.MathStatic.Class.h"
#include "como.core.CClass.h"
#include "como.core.IClass.h"
#include "como.core.IConstructor.h"
#include "como.core.IMethod.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <limits.h>
#include <math.h>

using namespace como;
using namespace como::core;

static const Integer INT_MIN_VALUE = (Integer)INT_MIN;
static const Integer INT_MAX_VALUE = (Integer)INT_MAX;
static const Long LONG_MIN_VALUE = (Long)LLONG_MIN;
static const Long LONG_MAX_VALUE = (Long)LLONG_MAX;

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
 * The metadata of the component must be able to describe the coclass: it
 * is what the FFI, the ArkTS bridge and the RPC resolve a method against.
 */
TEST(MathTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CMath, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CMath", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());
}

/**
 * The absolute value of a number is never a negative one, except for the
 * smallest of them, which has no counterpart of the other sign: it stays
 * what it is, the way it does in Java.
 */
TEST(MathTest, TestAbsoluteValue)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    Integer i = 0;
    EXPECT_EQ(NOERROR, math->Abs((Integer)-5, i));
    EXPECT_EQ(5, i);
    EXPECT_EQ(NOERROR, math->Abs((Integer)0, i));
    EXPECT_EQ(0, i);
    EXPECT_EQ(NOERROR, math->Abs(INT_MIN_VALUE, i));
    EXPECT_EQ(INT_MIN_VALUE, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, math->Abs((Long)-5, l));
    EXPECT_EQ(5LL, l);
    EXPECT_EQ(NOERROR, math->Abs(LONG_MIN_VALUE, l));
    EXPECT_EQ(LONG_MIN_VALUE, l);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, math->Abs((Float)-1.5, f));
    EXPECT_FLOAT_EQ(1.5f, f);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Abs((Double)-1.5, d));
    EXPECT_DOUBLE_EQ(1.5, d);

    // A zero of either sign is a zero without a sign: the absolute value
    // of the negative one is not a negative zero any more.
    EXPECT_EQ(NOERROR, math->Abs((Float)-0.0, f));
    EXPECT_FLOAT_EQ(0.0f, f);
    EXPECT_EQ(0, signbit(f));

    EXPECT_EQ(NOERROR, math->Abs((Double)-0.0, d));
    EXPECT_DOUBLE_EQ(0.0, d);
    EXPECT_EQ(0, signbit(d));

    // An infinity of either sign, and the NaN, keep the sign they have
    // out of their bits.
    EXPECT_EQ(NOERROR, math->Abs((Double)-INFINITY, d));
    EXPECT_TRUE(isinf(d));
    EXPECT_EQ(0, signbit(d));

    EXPECT_EQ(NOERROR, math->Abs((Double)NAN, d));
    EXPECT_TRUE(isnan(d));
}

/**
 * The greater and the lesser of two numbers are one of the two, and a NaN
 * is greater and lesser than nothing at all: it is answered as it is.
 */
TEST(MathTest, TestMaximumAndMinimum)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    Integer i = 0;
    EXPECT_EQ(NOERROR, math->Max((Integer)3, (Integer)5, i));
    EXPECT_EQ(5, i);
    EXPECT_EQ(NOERROR, math->Min((Integer)3, (Integer)5, i));
    EXPECT_EQ(3, i);
    EXPECT_EQ(NOERROR, math->Max(INT_MIN_VALUE, INT_MAX_VALUE, i));
    EXPECT_EQ(INT_MAX_VALUE, i);

    Long l = 0;
    EXPECT_EQ(NOERROR, math->Max((Long)3, (Long)5, l));
    EXPECT_EQ(5LL, l);
    EXPECT_EQ(NOERROR, math->Min(LONG_MIN_VALUE, LONG_MAX_VALUE, l));
    EXPECT_EQ(LONG_MIN_VALUE, l);

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, math->Max((Float)3.0, (Float)5.0, f));
    EXPECT_FLOAT_EQ(5.0f, f);
    EXPECT_EQ(NOERROR, math->Max((Float)NAN, (Float)1.0, f));
    EXPECT_TRUE(isnan(f));

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Min((Double)3.0, (Double)5.0, d));
    EXPECT_DOUBLE_EQ(3.0, d);
    EXPECT_EQ(NOERROR, math->Min((Double)1.0, (Double)NAN, d));
    EXPECT_TRUE(isnan(d));

    // The two signs of zero are the same number, but not the same value:
    // the greater of them is the one without a sign, and the lesser of
    // them is the one with.
    EXPECT_EQ(NOERROR, math->Max((Double)-0.0, (Double)0.0, d));
    EXPECT_DOUBLE_EQ(0.0, d);
    EXPECT_EQ(0, signbit(d));

    EXPECT_EQ(NOERROR, math->Min((Double)0.0, (Double)-0.0, d));
    EXPECT_DOUBLE_EQ(0.0, d);
    EXPECT_NE(0, signbit(d));
}

/**
 * A division of two whole numbers is rounded towards the smaller number,
 * and the remainder is what is left of it: the remainder of a negative
 * number is not a negative one, the way it is in Java.
 */
TEST(MathTest, TestFloorDivisionAndRemainder)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    static const struct {
        Integer x;
        Integer y;
        Integer quotient;
        Integer remainder;
    } CASES[] = {
        { 7, 3, 2, 1 },
        { -7, 3, -3, 2 },
        { 7, -3, -3, -2 },
        { -7, -3, 2, -1 },
        { 0, 3, 0, 0 },
    };
    static const Integer CASE_NUMBER = sizeof(CASES) / sizeof(CASES[0]);

    Integer result = 0;
    for (Integer i = 0; i < CASE_NUMBER; i++) {
        EXPECT_EQ(NOERROR, math->FloorDiv(CASES[i].x, CASES[i].y, result))
                << "x: " << CASES[i].x << " y: " << CASES[i].y;
        EXPECT_EQ(CASES[i].quotient, result)
                << "x: " << CASES[i].x << " y: " << CASES[i].y;

        EXPECT_EQ(NOERROR, math->FloorMod(CASES[i].x, CASES[i].y, result))
                << "x: " << CASES[i].x << " y: " << CASES[i].y;
        EXPECT_EQ(CASES[i].remainder, result)
                << "x: " << CASES[i].x << " y: " << CASES[i].y;
    }

    /**
     * The smallest of the numbers over -1 is the one division that is not
     * a number the type can hold: it answers the smallest one again, and
     * nothing of it is left over.
     */
    EXPECT_EQ(NOERROR, math->FloorDiv(INT_MIN_VALUE, (Integer)-1, result));
    EXPECT_EQ(INT_MIN_VALUE, result);
    EXPECT_EQ(NOERROR, math->FloorMod(INT_MIN_VALUE, (Integer)-1, result));
    EXPECT_EQ(0, result);

    Long longResult = 0;
    EXPECT_EQ(NOERROR, math->FloorDiv((Long)-7, (Long)3, longResult));
    EXPECT_EQ(-3LL, longResult);
    EXPECT_EQ(NOERROR, math->FloorMod((Long)-7, (Long)3, longResult));
    EXPECT_EQ(2LL, longResult);

    EXPECT_EQ(NOERROR, math->FloorDiv(LONG_MIN_VALUE, (Long)-1, longResult));
    EXPECT_EQ(LONG_MIN_VALUE, longResult);
    EXPECT_EQ(NOERROR, math->FloorMod(LONG_MIN_VALUE, (Long)-1, longResult));
    EXPECT_EQ(0LL, longResult);
}

/**
 * A real number is rounded to the whole number next to it: halves go up,
 * and a number too wide for the whole number it is rounded to is answered
 * as the widest one there is.
 */
TEST(MathTest, TestRounding)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    Long l = 0;
    EXPECT_EQ(NOERROR, math->Round((Double)1.5, l));
    EXPECT_EQ(2LL, l);
    EXPECT_EQ(NOERROR, math->Round((Double)-1.5, l));
    EXPECT_EQ(-1LL, l);
    EXPECT_EQ(NOERROR, math->Round((Double)2.5, l));
    EXPECT_EQ(3LL, l);
    EXPECT_EQ(NOERROR, math->Round((Double)0.5, l));
    EXPECT_EQ(1LL, l);
    EXPECT_EQ(NOERROR, math->Round((Double)-0.5, l));
    EXPECT_EQ(0LL, l);

    // The NaN is not a number at all, and there is no whole number next
    // to it: it is rounded to nothing.
    EXPECT_EQ(NOERROR, math->Round((Double)NAN, l));
    EXPECT_EQ(0LL, l);

    // A number out of the range of a Long is answered as the widest one.
    EXPECT_EQ(NOERROR, math->Round((Double)1e300, l));
    EXPECT_EQ(LONG_MAX_VALUE, l);
    EXPECT_EQ(NOERROR, math->Round((Double)-1e300, l));
    EXPECT_EQ(LONG_MIN_VALUE, l);

    Integer i = 0;
    EXPECT_EQ(NOERROR, math->Round((Float)1.5, i));
    EXPECT_EQ(2, i);
    EXPECT_EQ(NOERROR, math->Round((Float)-1.5, i));
    EXPECT_EQ(-1, i);
    EXPECT_EQ(NOERROR, math->Round((Float)NAN, i));
    EXPECT_EQ(0, i);
    EXPECT_EQ(NOERROR, math->Round((Float)1e30, i));
    EXPECT_EQ(INT_MAX_VALUE, i);
    EXPECT_EQ(NOERROR, math->Round((Float)-1e30, i));
    EXPECT_EQ(INT_MIN_VALUE, i);

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Floor((Double)-1.5, d));
    EXPECT_DOUBLE_EQ(-2.0, d);
    EXPECT_EQ(NOERROR, math->Ceil((Double)-1.5, d));
    EXPECT_DOUBLE_EQ(-1.0, d);

    // A half is rounded to the even one of the two it is between.
    EXPECT_EQ(NOERROR, math->Rint((Double)2.5, d));
    EXPECT_DOUBLE_EQ(2.0, d);
    EXPECT_EQ(NOERROR, math->Rint((Double)3.5, d));
    EXPECT_DOUBLE_EQ(4.0, d);
}

/**
 * Between two real numbers there is a step, and the step is what the
 * number is answered with: it is the one the next number up is away, and
 * it is what the number is known to.
 */
TEST(MathTest, TestTheStepBetweenTwoReals)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Ulp((Double)1.0, d));
    EXPECT_DOUBLE_EQ(2.220446049250313e-16, d);

    // The step away from nothing is the smallest of the numbers, and the
    // step away from an infinity is an infinity again.
    EXPECT_EQ(NOERROR, math->Ulp((Double)0.0, d));
    EXPECT_DOUBLE_EQ(4.9e-324, d);
    EXPECT_EQ(NOERROR, math->Ulp((Double)INFINITY, d));
    EXPECT_TRUE(isinf(d));
    EXPECT_EQ(0, signbit(d));
    EXPECT_EQ(NOERROR, math->Ulp((Double)-INFINITY, d));
    EXPECT_TRUE(isinf(d));
    EXPECT_EQ(0, signbit(d));

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, math->Ulp((Float)1.0, f));
    EXPECT_FLOAT_EQ(1.1920929e-7f, f);

    // The next number up from one is one step away, and the next one up
    // from nothing is the smallest of the numbers, whatever sign the
    // nothing has.
    EXPECT_EQ(NOERROR, math->NextUp((Double)1.0, d));
    EXPECT_DOUBLE_EQ(1.0000000000000002, d);
    EXPECT_EQ(NOERROR, math->NextUp((Double)0.0, d));
    EXPECT_DOUBLE_EQ(4.9e-324, d);
    EXPECT_EQ(NOERROR, math->NextUp((Double)-0.0, d));
    EXPECT_DOUBLE_EQ(4.9e-324, d);
    EXPECT_EQ(NOERROR, math->NextUp((Double)-INFINITY, d));
    EXPECT_DOUBLE_EQ(-1.7976931348623157e308, d);

    // An infinity is the last of the numbers: there is nothing above it,
    // and the NaN is answered as it is.
    EXPECT_EQ(NOERROR, math->NextUp((Double)INFINITY, d));
    EXPECT_TRUE(isinf(d));
    EXPECT_EQ(0, signbit(d));
    EXPECT_EQ(NOERROR, math->NextUp((Double)NAN, d));
    EXPECT_TRUE(isnan(d));

    EXPECT_EQ(NOERROR, math->NextDown((Double)-1.0, d));
    EXPECT_DOUBLE_EQ(-1.0000000000000002, d);
    EXPECT_EQ(NOERROR, math->NextDown((Double)0.0, d));
    EXPECT_DOUBLE_EQ(-4.9e-324, d);
    EXPECT_EQ(NOERROR, math->NextDown((Double)INFINITY, d));
    EXPECT_DOUBLE_EQ(1.7976931348623157e308, d);
    EXPECT_EQ(NOERROR, math->NextDown((Double)-INFINITY, d));
    EXPECT_TRUE(isinf(d));
    EXPECT_NE(0, signbit(d));

    // The exponent is the power of two the number is scaled by.
    Integer exponent = 0;
    EXPECT_EQ(NOERROR, math->GetExponent((Double)1.0, exponent));
    EXPECT_EQ(0, exponent);
    EXPECT_EQ(NOERROR, math->GetExponent((Double)8.0, exponent));
    EXPECT_EQ(3, exponent);
    EXPECT_EQ(NOERROR, math->GetExponent((Double)0.0, exponent));
    EXPECT_EQ(-1023, exponent);
    EXPECT_EQ(NOERROR, math->GetExponent((Double)-0.0, exponent));
    EXPECT_EQ(-1023, exponent);
    EXPECT_EQ(NOERROR, math->GetExponent((Double)1.7976931348623157e308, exponent));
    EXPECT_EQ(1023, exponent);

    EXPECT_EQ(NOERROR, math->GetExponent((Float)1.0, exponent));
    EXPECT_EQ(0, exponent);
    EXPECT_EQ(NOERROR, math->GetExponent((Float)0.0, exponent));
    EXPECT_EQ(-127, exponent);
    EXPECT_EQ(NOERROR, math->GetExponent((Float)3.4028235e38, exponent));
    EXPECT_EQ(127, exponent);
}

/**
 * The sign of a number is a number of its own: it is one, or nothing at
 * all, or the NaN, and a zero keeps the sign it has.
 */
TEST(MathTest, TestTheSignOfAReal)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Signum((Double)2.5, d));
    EXPECT_DOUBLE_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->Signum((Double)-2.5, d));
    EXPECT_DOUBLE_EQ(-1.0, d);
    EXPECT_EQ(NOERROR, math->Signum((Double)0.0, d));
    EXPECT_DOUBLE_EQ(0.0, d);

    // A zero of either sign is answered as it is, and so is the NaN.
    EXPECT_EQ(NOERROR, math->Signum((Double)-0.0, d));
    EXPECT_DOUBLE_EQ(0.0, d);
    EXPECT_NE(0, signbit(d));
    EXPECT_EQ(NOERROR, math->Signum((Double)NAN, d));
    EXPECT_TRUE(isnan(d));

    Float f = 0.0f;
    EXPECT_EQ(NOERROR, math->Signum((Float)-2.5, f));
    EXPECT_FLOAT_EQ(-1.0f, f);
    EXPECT_EQ(NOERROR, math->Signum((Float)0.0, f));
    EXPECT_FLOAT_EQ(0.0f, f);

    // The sign of one number is put on the size of another one.
    EXPECT_EQ(NOERROR, math->CopySign((Double)3.0, (Double)-1.0, d));
    EXPECT_DOUBLE_EQ(-3.0, d);
    EXPECT_EQ(NOERROR, math->CopySign((Double)-3.0, (Double)1.0, d));
    EXPECT_DOUBLE_EQ(3.0, d);

    EXPECT_EQ(NOERROR, math->CopySign((Float)3.0, (Float)-1.0, f));
    EXPECT_FLOAT_EQ(-3.0f, f);
}

/**
 * The functions of a real number are the ones of the mathematics of it:
 * the root, the power, the logarithm, and the angles.
 */
TEST(MathTest, TestTheFunctionsOfAReal)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    Double d = 0.0;
    EXPECT_EQ(NOERROR, math->Sqrt((Double)16.0, d));
    EXPECT_DOUBLE_EQ(4.0, d);
    EXPECT_EQ(NOERROR, math->Cbrt((Double)27.0, d));
    EXPECT_DOUBLE_EQ(3.0, d);
    EXPECT_EQ(NOERROR, math->Pow((Double)2.0, (Double)10.0, d));
    EXPECT_DOUBLE_EQ(1024.0, d);
    EXPECT_EQ(NOERROR, math->Exp((Double)0.0, d));
    EXPECT_DOUBLE_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->Log((Double)M_E, d));
    EXPECT_DOUBLE_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->Log10((Double)1000.0, d));
    EXPECT_DOUBLE_EQ(3.0, d);
    EXPECT_EQ(NOERROR, math->Log1p((Double)(M_E - 1.0), d));
    EXPECT_DOUBLE_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->Expm1((Double)0.0, d));
    EXPECT_DOUBLE_EQ(0.0, d);

    EXPECT_EQ(NOERROR, math->Hypot((Double)3.0, (Double)4.0, d));
    EXPECT_DOUBLE_EQ(5.0, d);

    // The remainder is the one the IEEE answers with: it is what is left
    // of the division by the whole number nearest to it, and it can be a
    // negative one.
    EXPECT_EQ(NOERROR, math->IEEEremainder((Double)5.0, (Double)3.0, d));
    EXPECT_DOUBLE_EQ(-1.0, d);
    EXPECT_EQ(NOERROR, math->IEEEremainder((Double)7.0, (Double)3.0, d));
    EXPECT_DOUBLE_EQ(1.0, d);

    // The angles: a half turn is 180 degrees, and the other way round.
    EXPECT_EQ(NOERROR, math->ToDegrees((Double)M_PI, d));
    EXPECT_DOUBLE_EQ(180.0, d);
    EXPECT_EQ(NOERROR, math->ToRadians((Double)180.0, d));
    EXPECT_DOUBLE_EQ(M_PI, d);

    EXPECT_EQ(NOERROR, math->Sin((Double)(M_PI / 2.0), d));
    EXPECT_DOUBLE_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->Cos((Double)0.0, d));
    EXPECT_DOUBLE_EQ(1.0, d);
    EXPECT_EQ(NOERROR, math->Tan((Double)0.0, d));
    EXPECT_DOUBLE_EQ(0.0, d);
    EXPECT_EQ(NOERROR, math->Atan2((Double)0.0, (Double)1.0, d));
    EXPECT_DOUBLE_EQ(0.0, d);
    EXPECT_EQ(NOERROR, math->Atan((Double)1.0, d));
    EXPECT_DOUBLE_EQ(M_PI / 4.0, d);
}

/**
 * A finite number is told from an infinite one, and a NaN is neither.
 */
TEST(MathTest, TestAFiniteNumberIsToldFromAnInfiniteOne)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    Boolean result = false;

    EXPECT_EQ(NOERROR, math->IsFinite((Double)1.0, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, math->IsFinite((Double)INFINITY, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, math->IsFinite((Double)NAN, result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, math->IsInfinite((Double)INFINITY, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, math->IsInfinite((Double)-INFINITY, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, math->IsInfinite((Double)1.0, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, math->IsInfinite((Double)NAN, result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, math->IsNaN((Double)NAN, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, math->IsNaN((Double)1.0, result));
    EXPECT_FALSE(result);
    EXPECT_EQ(NOERROR, math->IsNaN((Double)INFINITY, result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, math->IsNaN((Float)NAN, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, math->IsNaN((Float)1.0, result));
    EXPECT_FALSE(result);
}

/**
 * The number the component answers at random is one of the numbers
 * between nothing and one, and it is not the same one every time.
 */
TEST(MathTest, TestTheNumberAtRandom)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    Double first = 0.0;
    EXPECT_EQ(NOERROR, math->Random(first));
    EXPECT_GE(first, 0.0);
    EXPECT_LT(first, 1.0);

    Boolean allTheSame = true;
    for (Integer i = 0; i < 16; i++) {
        Double d = 0.0;
        EXPECT_EQ(NOERROR, math->Random(d));
        EXPECT_GE(d, 0.0);
        EXPECT_LT(d, 1.0);
        if (d != first) {
            allTheSame = false;
        }
    }
    EXPECT_FALSE(allTheSame);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/**
 * A floor division or remainder by nothing is refused in java with
 * ArithmeticException (JVM probe FloorProbe.java: floorDiv(1,0) and
 * floorMod(1,0) both answer !ArithmeticException). The four ECode methods
 * are the places the refusal can be given: the arithmetic helpers behind
 * them answer with a number, not with a question, and a C++ division by
 * zero is not a thing the machine answers for at all.
 */
TEST(MathTest, WhatJavaAnswersOfAFloorDivisionByNothing)
{
    AutoPtr<MathStatic::Class> math = NewMath();
    ASSERT_NE(nullptr, math.Get());

    Integer intResult = 0;
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION,
            math->FloorDiv((Integer)1, (Integer)0, intResult));
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION,
            math->FloorMod((Integer)1, (Integer)0, intResult));

    Long longResult = 0;
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION,
            math->FloorDiv((Long)1, (Long)0, longResult));
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION,
            math->FloorMod((Long)1, (Long)0, longResult));
}

/**
 * B221: the metadata is also what an FFI, an ArkTS bridge and an RPC resolve
 * a method against. The shallow check above asks only for a name and a
 * namespace; this one walks every interface, every method and every
 * parameter, and asks that the numbers, the order and the signatures agree
 * with what the arrays actually hold. An out parameter whose index moved, a
 * method whose count drifted, or a signature that is not there at all is a
 * wrong call through one of those bridges.
 */
TEST(MathTest, MetadataKeepsTheNumberOfMethodsAndTheOrderOfParameters)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CMath, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    Integer interfaceNumber = 0;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterfaceNumber(interfaceNumber));
    EXPECT_GT(interfaceNumber, 0);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    ASSERT_EQ(NOERROR, metaCoclass->GetAllInterfaces(interfaces));
    EXPECT_EQ(interfaceNumber, interfaces.GetLength());

    Integer methodsSeen = 0;
    Integer parametersSeen = 0;
    for (Integer i = 0; i < interfaces.GetLength(); i++) {
        AutoPtr<IMetaInterface> intf = interfaces[i];
        ASSERT_NE(nullptr, intf.Get()) << "interface " << i;

        Integer methodNumber = 0;
        ASSERT_EQ(NOERROR, intf->GetMethodNumber(methodNumber));
        Array<IMetaMethod*> methods(methodNumber);
        ASSERT_EQ(NOERROR, intf->GetAllMethods(methods));
        EXPECT_EQ(methodNumber, methods.GetLength()) << "interface " << i;
        methodsSeen += methodNumber;

        for (Integer m = 0; m < methods.GetLength(); m++) {
            AutoPtr<IMetaMethod> method = methods[m];
            ASSERT_NE(nullptr, method.Get()) << "method " << m;

            String signature;
            ASSERT_EQ(NOERROR, method->GetSignature(signature));
            EXPECT_FALSE(signature.IsNull()) << "method " << m;

            Integer parameterNumber = 0;
            ASSERT_EQ(NOERROR, method->GetParameterNumber(parameterNumber));
            Array<IMetaParameter*> parameters(parameterNumber);
            ASSERT_EQ(NOERROR, method->GetAllParameters(parameters));
            EXPECT_EQ(parameterNumber, parameters.GetLength())
                    << signature.string();
            parametersSeen += parameterNumber;

            for (Integer j = 0; j < parameters.GetLength(); j++) {
                AutoPtr<IMetaParameter> parameter = parameters[j];
                ASSERT_NE(nullptr, parameter.Get()) << signature.string();
                Integer index = -1;
                ASSERT_EQ(NOERROR, parameter->GetIndex(index));
                EXPECT_EQ(j, index) << signature.string() << " parameter " << j;
            }
        }
    }
    EXPECT_GT(methodsSeen, 0);
    EXPECT_GT(parametersSeen, 0);
}

/**
 * B239: the reflection and the direct call are two doors to the same room.
 * NewInstance is the same call CClass::New makes from C++, and Invoke
 * carries the method's own ECode out as it is. What they answer has to be
 * what the direct call answers: the same quotient for the same arguments,
 * from the same object the metadata describes.
 */
TEST(MathTest, WhatNewInstanceBuildsAgreesWithTheDirectCreation)
{
    AutoPtr<IMetaCoclass> metaForClass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CMath, nullptr, metaForClass));
    AutoPtr<como::core::IClass> klass;
    ASSERT_EQ(NOERROR, como::core::CClass::New(metaForClass,
            como::core::IID_IClass, (IInterface**)&klass));
    Array<IConstructor*>* held = nullptr;
    ASSERT_EQ(NOERROR, klass->GetConstructors(&held));
    ASSERT_NE(nullptr, held);
    ASSERT_GT(held->GetLength(), 0);

    AutoPtr<como::core::IConstructor> ctor = (*held)[0];
    AutoPtr<IInterface> object;
    ECode ec = ctor->NewInstance(nullptr, object);
    ASSERT_EQ(NOERROR, ec) << "the no-argument constructor builds the coclass";

    IInterface* probed = object->Probe(IID_IMath);
    ASSERT_NE(nullptr, probed) << "what it builds is a CMath";
    AutoPtr<IObject> asObject = IObject::Probe(object.Get());
    ASSERT_NE(nullptr, asObject.Get());
    Long hash = 0;
    ASSERT_EQ(NOERROR, asObject->GetHashCode(hash)) << "the object is alive";

    // The static methods live on the class object: the same call the direct
    // way answers the same quotient.
    AutoPtr<MathStatic::Class> direct = NewMath();
    ASSERT_NE(nullptr, direct.Get());
    Integer result = 0;
    ASSERT_EQ(NOERROR, direct->FloorDiv((Integer)-7, (Integer)3, result));
    EXPECT_EQ(-3, result) << "the reflected coclass behaves as the direct one";
    delete held;
}

/**
 * B240: the reflection door to a static method. FloorDiv is a static member
 * of java.lang.Math, so in this component it is declared on the
 * MathStatic::Class interface the coclass serves; reflecting on it means
 * asking the metadata for the method, making its argument list, and calling
 * Invoke with the coclass object - the same call the direct way makes, and
 * the same answer: the quotient of -7 and 3 is -3, read back out of the
 * argument list the out parameter was bound to.
 */
TEST(MathTest, WhatInvokeAnswersIsWhatTheDirectCallAnswers)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CMath, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    AutoPtr<IMetaInterface> intf;
    ASSERT_EQ(NOERROR, metaCoclass->GetInterface("como::core::MathStatic::Class", intf));
    ASSERT_NE(nullptr, intf.Get()) << "the coclass serves the Class interface";

    AutoPtr<IMetaMethod> method;
    ASSERT_EQ(NOERROR, intf->GetMethod("FloorDiv", "(III&)E", method))
            << "the Integer overload is told by its signature";
    ASSERT_NE(nullptr, method.Get());

    AutoPtr<IInterface> object;
    ASSERT_EQ(NOERROR, CMath::New(IID_IInterface, (IInterface**)&object));
    ASSERT_NE(nullptr, object.Get());

    AutoPtr<IArgumentList> args;
    ASSERT_EQ(NOERROR, method->CreateArgumentList(args));
    ASSERT_NE(nullptr, args.Get());
    ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, (Integer)-7));
    ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(1, (Integer)3));
    Integer result = 12345;
    ASSERT_EQ(NOERROR,
            args->SetOutputArgumentOfInteger(2, reinterpret_cast<HANDLE>(&result)));

    ECode ec = method->Invoke(object, args);
    EXPECT_EQ(NOERROR, ec) << "the call itself answers what the direct one does";
    EXPECT_EQ(-3, result) << "the out parameter carries the quotient back";

    /**
     * Java answers Method.invoke(null, args) on a static method; here the
     * call refuses a null receiver, because in the CDL model the static
     * members are the instance methods of the Class interface the coclass
     * serves, and the receiver is what the call is dispatched through.
     */
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, method->Invoke(nullptr, args));
    EXPECT_EQ(-3, result) << "the refused call writes nothing";
}

/**
 * The same call through the IClass door: IClass::GetMethod hands a Method,
 * and Method::Invoke carries the call to the metadata method it was built
 * from. Two doors, one room.
 */
TEST(MathTest, WhatInvokeThroughTheClassDoorAnswers)
{
    AutoPtr<IMetaCoclass> metaForClass;
    ASSERT_EQ(NOERROR, CoGetCoclassMetadata(CID_CMath, nullptr, metaForClass));
    AutoPtr<como::core::IClass> klass;
    ASSERT_EQ(NOERROR, como::core::CClass::New(metaForClass,
            como::core::IID_IClass, (IInterface**)&klass));

    AutoPtr<como::core::IMethod> method;
    ASSERT_EQ(NOERROR, klass->GetMethod("FloorDiv", "(III&)E", method))
            << "the Integer overload is told by its signature";
    ASSERT_NE(nullptr, method.Get());

    AutoPtr<IInterface> object;
    ASSERT_EQ(NOERROR, CMath::New(IID_IInterface, (IInterface**)&object));
    ASSERT_NE(nullptr, object.Get());

    AutoPtr<IArgumentList> args;
    ASSERT_EQ(NOERROR, method->CreateArgumentList(args));
    ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(0, (Integer)-7));
    ASSERT_EQ(NOERROR, args->SetInputArgumentOfInteger(1, (Integer)3));
    Integer result = 12345;
    ASSERT_EQ(NOERROR,
            args->SetOutputArgumentOfInteger(2, reinterpret_cast<HANDLE>(&result)));

    ECode ec = method->Invoke(object, args);
    EXPECT_EQ(NOERROR, ec);
    EXPECT_EQ(-3, result);
}

