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

#include <como/core/Math.h>
#include <como/core/StringUtils.h>
#include "como/math/BigDecimalFactory.h"
#include "como/math/BigIntegerFactory.h"
#include "como.core.IComparable.h"
#include "como.core.IInteger.h"
#include "como.core.ILong.h"
#include "como.math.CBigDecimal.h"
#include "como.math.CMathContext.h"
#include "como.math.IBigDecimal.h"
#include "como.math.IBigInteger.h"
#include "como.math.IMathContext.h"
#include <comoobj.h>
#include <comosp.h>
#include <functional>
#include <gtest/gtest.h>

using como::Object;
using como::core::E_ARITHMETIC_EXCEPTION;
using como::core::IComparable;
using como::core::IInteger;
using como::core::ILong;
using como::core::Math;
using como::core::StringUtils;
using como::math::BigDecimalFactory;
using como::math::BigIntegerFactory;
using como::math::CBigDecimal;
using como::math::CMathContext;
using como::math::IMathContext;
using como::math::IBigDecimal;
using como::math::IBigInteger;
using como::math::IID_IBigDecimal;
using como::math::IID_IMathContext;
using como::math::IMathContext;
using como::math::RoundingMode;
using como::IObject;
using como::IObject;

void AssertPrecision(
    /* [in] */ Integer expectedPrecision,
    /* [in] */ const String& value)
{
    AutoPtr<IBigDecimal> parsed;
    CBigDecimal::New(value, IID_IBigDecimal, (IInterface**)&parsed);
    Integer precision;
    parsed->Precision(precision);
    EXPECT_EQ(expectedPrecision, precision);

    AutoPtr<IBigDecimal> ONE;
    BigDecimalFactory::GetONE(ONE);
    AutoPtr<IBigDecimal> computed;
    parsed->Divide(ONE, computed);
    computed->Precision(precision);
    EXPECT_EQ(expectedPrecision, precision);
}

TEST(BigDecimalTest, TestGetPrecision)
{
    AssertPrecision(1, String("0"));
    AssertPrecision(1, String("0.9"));
    AssertPrecision(16, String("0.9999999999999999"));
    AssertPrecision(16, String("9999999999999999"));
    AssertPrecision(19, String("1000000000000000000"));
    AssertPrecision(19, String("1000000000000000001"));
    AssertPrecision(19, String("-1000000000000000001"));
    AssertPrecision(19, String("-1000000000000000000"));

    String tenNines("9999999999");
    String fiftyNines = tenNines + tenNines + tenNines + tenNines + tenNines;
    AssertPrecision(10, String("0.") + tenNines);
    AssertPrecision(50, String("0.") + fiftyNines);
    AssertPrecision(250, String("0.") + fiftyNines + fiftyNines + fiftyNines + fiftyNines + fiftyNines);
    AssertPrecision(10, tenNines);
    AssertPrecision(50, fiftyNines);
    AssertPrecision(250, fiftyNines + fiftyNines + fiftyNines + fiftyNines + fiftyNines);

    // test these special cases because we know precision() uses longs internally
    String maxLong = StringUtils::ToString(ILong::MAX_VALUE);
    AssertPrecision(maxLong.GetLength(), maxLong);
    String minLong = StringUtils::ToString(ILong::MIN_VALUE);
    AssertPrecision(minLong.GetLength() - 1, minLong);
}

TEST(BigDecimalTest, TestRound)
{
    AutoPtr<IBigDecimal> bigDecimal;
    CBigDecimal::New(String("0.999999999999999"), IID_IBigDecimal, (IInterface**)&bigDecimal);
    AutoPtr<IMathContext> mc;
    CMathContext::New(2, RoundingMode::FLOOR, IID_IMathContext, (IInterface**)&mc);
    AutoPtr<IBigDecimal> rounded;
    bigDecimal->Round(mc, rounded);
    EXPECT_STREQ("0.99", Object::ToString(rounded).string());
}

TEST(BigDecimalTest, TestPrecisionFromString)
{
    AutoPtr<IBigDecimal> a;
    CBigDecimal::New(String("-0.011111111111111111111"), IID_IBigDecimal, (IInterface**)&a);
    AutoPtr<IBigDecimal> ONE;
    BigDecimalFactory::GetONE(ONE);
    AutoPtr<IBigDecimal> b;
    a->Multiply(ONE, b);

    EXPECT_STREQ("-0.011111111111111111111", Object::ToString(a).string());
    EXPECT_STREQ("-0.011111111111111111111", Object::ToString(b).string());

    Integer precision;
    a->Precision(precision);
    EXPECT_EQ(20, precision);
    b->Precision(precision);
    EXPECT_EQ(20, precision);

    Integer scale;
    a->Scale(scale);
    EXPECT_EQ(21, scale);
    EXPECT_EQ(21, scale);

    AutoPtr<IBigInteger> aBI, bBI;
    a->UnscaledValue(aBI);
    b->UnscaledValue(bBI);
    EXPECT_STREQ("-11111111111111111111", Object::ToString(aBI).string());
    EXPECT_STREQ("-11111111111111111111", Object::ToString(bBI).string());

    EXPECT_TRUE(Object::Equals(a, b));
    EXPECT_TRUE(Object::Equals(b, a));

    AutoPtr<IBigDecimal> bd;
    a->Subtract(b, bd);
    Integer sign;
    bd->Signum(sign);
    EXPECT_EQ(0, sign);
    Integer comp;
    IComparable::Probe(a)->CompareTo(b, comp);
    EXPECT_EQ(0, comp);
}

TEST(BigDecimalTest, TestPrecisionFromStringSimplePowersOfTen)
{
    AutoPtr<IBigInteger> V_10, V_1, V1, V10;
    BigIntegerFactory::ValueOf(-10, V_10);
    BigIntegerFactory::ValueOf(-1, V_1);
    BigIntegerFactory::ValueOf(10, V10);
    BigIntegerFactory::ValueOf(1, V1);

    AutoPtr<IBigDecimal> lBD, rBD;
    CBigDecimal::New(V_10, 1, IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("-1.0"), IID_IBigDecimal, (IInterface**)&rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = nullptr;
    CBigDecimal::New(V_1, 1, IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("-0.1"), IID_IBigDecimal, (IInterface**)&rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = nullptr;
    CBigDecimal::New(V_1, -1, IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("-1E+1"), IID_IBigDecimal, (IInterface**)&rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = nullptr;
    CBigDecimal::New(V10, 1, IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("1.0"), IID_IBigDecimal, (IInterface**)&rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = nullptr;
    CBigDecimal::New(V1, 0, IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("1"), IID_IBigDecimal, (IInterface**)&rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = nullptr;
    CBigDecimal::New(String("1.0"), IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("1"), IID_IBigDecimal, (IInterface**)&rBD);
    EXPECT_FALSE(Object::Equals(lBD, rBD));
}

TEST(BigDecimalTest, Test54580)
{
    AutoPtr<IBigDecimal> a;
    CBigDecimal::New(String("1.200002"), IID_IBigDecimal, (IInterface**)&a);
    String str;
    a->ToPlainString(str);
    EXPECT_STREQ("1.200002", str.string());

    AutoPtr<IMathContext> mc;
    CMathContext::New(3, RoundingMode::HALF_UP, IID_IMathContext, (IInterface**)&mc);
    AutoPtr<IBigDecimal> abs;
    a->Abs(mc, abs);
    abs->ToPlainString(str);
    EXPECT_STREQ("1.20", str.string());

    a->ToPlainString(str);
    EXPECT_STREQ("1.200002", str.string());
}

TEST(BigDecimalTest, Test191227)
{
    AutoPtr<IBigDecimal> tempBD;
    AutoPtr<IBigDecimal> zero;
    BigDecimalFactory::GetZERO(zero);
    zero->SetScale(2, RoundingMode::HALF_EVEN, zero);

    AutoPtr<IBigDecimal> other;
    BigDecimalFactory::ValueOf(999999998000000001.00, other);
    other->SetScale(2, RoundingMode::HALF_EVEN, other);

    EXPECT_FALSE(Object::Equals(zero, other));
    EXPECT_FALSE(Object::Equals(other, zero));
}

void CheckDivide(
    /* [in] */ const String& expected,
    /* [in] */ Long n,
    /* [in] */ Long d,
    /* [in] */ Integer scale,
    /* [in] */ RoundingMode rm)
{
    AutoPtr<IBigDecimal> expBD;
    CBigDecimal::New(expected, IID_IBigDecimal, (IInterface**)&expBD);
    AutoPtr<IBigDecimal> dividend;
    CBigDecimal::New(n, IID_IBigDecimal, (IInterface**)&dividend);
    AutoPtr<IBigDecimal> divisor;
    CBigDecimal::New(d, IID_IBigDecimal, (IInterface**)&divisor);
    AutoPtr<IBigDecimal> result;
    dividend->Divide(divisor, scale, rm, result);
    EXPECT_TRUE(Object::Equals(expBD, result));
}

TEST(BigDecimalTest, TestDivideRounding)
{
    CheckDivide(String("0"), 1, ILong::MIN_VALUE, 0, RoundingMode::DOWN);
    CheckDivide(String("-1"), 1, ILong::MIN_VALUE, 0, RoundingMode::UP);
    CheckDivide(String("-1"), 1, ILong::MIN_VALUE, 0, RoundingMode::FLOOR);
    CheckDivide(String("0"), 1, ILong::MIN_VALUE, 0, RoundingMode::CEILING);
    CheckDivide(String("0"), 1, ILong::MIN_VALUE, 0, RoundingMode::HALF_EVEN);
    CheckDivide(String("0"), 1, ILong::MIN_VALUE, 0, RoundingMode::HALF_UP);
    CheckDivide(String("0"), 1, ILong::MIN_VALUE, 0, RoundingMode::HALF_DOWN);

    CheckDivide(String("1"), ILong::MAX_VALUE, ILong::MAX_VALUE / 2 + 1, 0, RoundingMode::DOWN);
    CheckDivide(String("2"), ILong::MAX_VALUE, ILong::MAX_VALUE / 2, 0, RoundingMode::DOWN);
    CheckDivide(String("0.50"), ILong::MAX_VALUE / 2, ILong::MAX_VALUE, 2, RoundingMode::HALF_UP);
    CheckDivide(String("0.50"), ILong::MIN_VALUE / 2, ILong::MIN_VALUE, 2, RoundingMode::HALF_UP);
    CheckDivide(String("0.5000"), ILong::MIN_VALUE / 2, ILong::MIN_VALUE, 4, RoundingMode::HALF_UP);

    CheckDivide(String("0"), ILong::MIN_VALUE / 2 + 1, ILong::MIN_VALUE, 0, RoundingMode::HALF_UP);
    CheckDivide(String("1"), ILong::MIN_VALUE / 2, ILong::MIN_VALUE, 0, RoundingMode::HALF_UP);
    CheckDivide(String("0"), ILong::MIN_VALUE / 2, ILong::MIN_VALUE, 0, RoundingMode::HALF_DOWN);
    CheckDivide(String("1"), ILong::MIN_VALUE / 2 - 1, ILong::MIN_VALUE, 0, RoundingMode::HALF_DOWN);
}

TEST(BigDecimalTest, TestDivideRoundingSign)
{
    // positive dividend and divisor, even/odd values
    CheckDivide(String("0"), 49, 100, 0, RoundingMode::HALF_UP);
    CheckDivide(String("1"), 50, 100, 0, RoundingMode::HALF_UP);
    CheckDivide(String("1"), 51, 101, 0, RoundingMode::HALF_UP);
    CheckDivide(String("0"), 50, 101, 0, RoundingMode::HALF_UP);
    CheckDivide(String("0"), ILong::MAX_VALUE / 2, ILong::MAX_VALUE, 0, RoundingMode::HALF_UP);

    // Same with negative dividend and divisor
    CheckDivide(String("0"), -49, -100, 0, RoundingMode::HALF_UP);
    CheckDivide(String("1"), -50, -100, 0, RoundingMode::HALF_UP);
    CheckDivide(String("1"), -51, -101, 0, RoundingMode::HALF_UP);
    CheckDivide(String("0"), -50, -101, 0, RoundingMode::HALF_UP);
    CheckDivide(String("0"), -(ILong::MAX_VALUE / 2), -ILong::MAX_VALUE, 0, RoundingMode::HALF_UP);

    // Same with negative dividend
    CheckDivide(String("0"), -49, 100, 0, RoundingMode::HALF_UP);
    CheckDivide(String("-1"), -50, 100, 0, RoundingMode::HALF_UP);
    CheckDivide(String("-1"), -51, 101, 0, RoundingMode::HALF_UP);
    CheckDivide(String("0"), -50, 101, 0, RoundingMode::HALF_UP);
    CheckDivide(String("0"), -(ILong::MAX_VALUE / 2), ILong::MAX_VALUE, 0, RoundingMode::HALF_UP);

    // Same with negative divisor
    CheckDivide(String("0"), 49, -100, 0, RoundingMode::HALF_UP);
    CheckDivide(String("-1"), 50, -100, 0, RoundingMode::HALF_UP);
    CheckDivide(String("-1"), 51, -101, 0, RoundingMode::HALF_UP);
    CheckDivide(String("0"), 50, -101, 0, RoundingMode::HALF_UP);
    CheckDivide(String("0"), ILong::MAX_VALUE / 2, -ILong::MAX_VALUE, 0, RoundingMode::HALF_UP);
}

TEST(BigDecimalTest, TestDivideByOne)
{
    Array<Long> dividends{
        ILong::MIN_VALUE,
        ILong::MIN_VALUE + 1,
        ILong::MAX_VALUE,
        ILong::MAX_VALUE - 1,
        0,
        -1,
        1,
        10, 43, 314159265358979323LL, // arbitrary values
    };
    for (Integer i = 0; i < dividends.GetLength(); ++i) {
        Long dividend = dividends[i];
        String expected = StringUtils::ToString(dividend);
        CheckDivide(expected, dividend, 1, 0, RoundingMode::UNNECESSARY);
    }
}

void CheckNegate(
    /* [in] */ IBigDecimal* a,
    /* [in] */ IBigDecimal* b)
{
    if (!Object::ToString(a).Equals("0")) {
        EXPECT_FALSE(Object::Equals(a, b));
    }
    AutoPtr<IBigDecimal> neg;
    a->Negate(neg);
    EXPECT_TRUE(Object::Equals(neg, b));
    b->Negate(neg);
    EXPECT_TRUE(Object::Equals(a, neg));
    a->Negate(neg);
    AutoPtr<IBigDecimal> neg2;
    neg->Negate(neg2);
    EXPECT_TRUE(Object::Equals(a, neg2));
}

TEST(BigDecimalTest, TestNegate)
{
    AutoPtr<IBigDecimal> v1, v2;
    BigDecimalFactory::ValueOf(0LL, v1);
    BigDecimalFactory::ValueOf(0LL, v2);
    CheckNegate(v1, v2);

    BigDecimalFactory::ValueOf(1LL, v1);
    BigDecimalFactory::ValueOf(-1LL, v2);
    CheckNegate(v1, v2);

    BigDecimalFactory::ValueOf(43LL, v1);
    BigDecimalFactory::ValueOf(-43LL, v2);
    CheckNegate(v1, v2);

    BigDecimalFactory::ValueOf(ILong::MAX_VALUE, v1);
    BigDecimalFactory::ValueOf(-ILong::MAX_VALUE, v2);
    CheckNegate(v1, v2);

    v1 = v2 = nullptr;
    CBigDecimal::New(String("9223372036854775808"), IID_IBigDecimal, (IInterface**)&v1);
    CBigDecimal::New(ILong::MIN_VALUE, IID_IBigDecimal, (IInterface**)&v2);
    CheckNegate(v1, v2);

    v1 = v2 = nullptr;
    CBigDecimal::New(String("342343243546465623424321423112321.43243434343412321"),
            IID_IBigDecimal, (IInterface**)&v1);
    CBigDecimal::New(String("-342343243546465623424321423112321.43243434343412321"),
            IID_IBigDecimal, (IInterface**)&v2);
    CheckNegate(v1, v2);
}

void AssertSum(
    /* [in] */ const String& expectedSumAsString,
    /* [in] */ Long a,
    /* [in] */ Long b)
{
    if (a == ILong::MIN_VALUE || b == ILong::MIN_VALUE) {
        // - (Long.MIN_VALUE) can't be represented as a long, so don't allow it here.
        printf("Long.MIN_VALUE not allowed\n");
        EXPECT_TRUE(false);
    }
    AutoPtr<IBigDecimal> bigA, bigB;
    AutoPtr<IBigDecimal> bigMinusA, bigMinusB;
    BigDecimalFactory::ValueOf(a, bigA);
    BigDecimalFactory::ValueOf(b, bigB);
    BigDecimalFactory::ValueOf(-a, bigMinusA);
    BigDecimalFactory::ValueOf(-b, bigMinusB);

    AutoPtr<IBigDecimal> result;
    bigA->Add(bigB, result);
    EXPECT_STREQ(expectedSumAsString.string(), Object::ToString(result).string());

    bigB->Add(bigA, result);
    EXPECT_STREQ(expectedSumAsString.string(), Object::ToString(result).string());

    bigA->Subtract(bigMinusB, result);
    EXPECT_STREQ(expectedSumAsString.string(), Object::ToString(result).string());

    bigB->Subtract(bigMinusA, result);
    EXPECT_STREQ(expectedSumAsString.string(), Object::ToString(result).string());
}

TEST(BigDecimalTest, TestAddAndSubtractNear64BitOverflow)
{
    EXPECT_STREQ("-9223372036854775808", StringUtils::ToString(ILong::MIN_VALUE).string());
    EXPECT_STREQ("9223372036854775807", StringUtils::ToString(ILong::MAX_VALUE).string());

    // Exactly MIN_VALUE and MAX_VALUE
    AssertSum(String("-9223372036854775808"), -(1LL << 62LL), -(1LL << 62LL));
    AssertSum(String("9223372036854775807"), (1LL << 62LL) - 1LL, 1LL << 62LL);

    // One beyond MIN_VALUE and MAX_VALUE
    AssertSum(String("-9223372036854775809"), -(1LL << 62LL), -(1LL << 62LL) - 1);
    AssertSum(String("-9223372036854775809"), ILong::MIN_VALUE + 1, -2);
    AssertSum(String("9223372036854775808"), 1LL << 62LL, 1LL << 62LL);
    AssertSum(String("9223372036854775808"), ILong::MAX_VALUE, 1);
}

TEST(BigDecimalTest, TestDivideAvoids64bitOverflow)
{
    AutoPtr<IBigDecimal> minLong;
    CBigDecimal::New(String("-9223372036854775808"), IID_IBigDecimal, (IInterface**)&minLong);

    AutoPtr<IBigDecimal> lBD, rBD, dividend, divisor;
    CBigDecimal::New(String("9223372036854775808"), IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("-1"), IID_IBigDecimal, (IInterface**)&divisor);
    minLong->Divide(divisor, 0, RoundingMode::UNNECESSARY, rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = divisor = nullptr;
    CBigDecimal::New(String("9223372036854775808"), IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("-922337203685477580.8"), IID_IBigDecimal, (IInterface**)&dividend);
    CBigDecimal::New(String("-0.1"), IID_IBigDecimal, (IInterface**)&divisor);
    dividend->Divide(divisor, 0, RoundingMode::UNNECESSARY, rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = dividend = divisor = nullptr;
    CBigDecimal::New(String("9223372036854775808"), IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("-92233720368547758080"), IID_IBigDecimal, (IInterface**)&dividend);
    CBigDecimal::New(String("-1E+1"), IID_IBigDecimal, (IInterface**)&divisor);
    dividend->Divide(divisor, 0, RoundingMode::UNNECESSARY, rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = dividend = divisor = nullptr;
    CBigDecimal::New(String("922337203685477580.8"), IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("-1E+1"), IID_IBigDecimal, (IInterface**)&divisor);
    minLong->Divide(divisor, 1, RoundingMode::UNNECESSARY, rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = dividend = divisor = nullptr;
    CBigDecimal::New(String("9223372036854775808.0"), IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("-1"), IID_IBigDecimal, (IInterface**)&divisor);
    minLong->Divide(divisor, 1, RoundingMode::UNNECESSARY, rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = dividend = divisor = nullptr;
    CBigDecimal::New(String("9223372036854775808"), IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("-1.0"), IID_IBigDecimal, (IInterface**)&divisor);
    minLong->Divide(divisor, 0, RoundingMode::UNNECESSARY, rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = dividend = divisor = nullptr;
    CBigDecimal::New(String("9223372036854775808.0"), IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("-1.0"), IID_IBigDecimal, (IInterface**)&divisor);
    minLong->Divide(divisor, 1, RoundingMode::UNNECESSARY, rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));

    lBD = rBD = dividend = divisor = nullptr;
    CBigDecimal::New(String("9223372036854775808"), IID_IBigDecimal, (IInterface**)&lBD);
    CBigDecimal::New(String("-4611686018427387904"), IID_IBigDecimal, (IInterface**)&dividend);
    CBigDecimal::New(String("-5E-1"), IID_IBigDecimal, (IInterface**)&divisor);
    dividend->Divide(divisor, 0, RoundingMode::UNNECESSARY, rBD);
    EXPECT_TRUE(Object::Equals(lBD, rBD));
}

void CheckCommonOperations(
    /* [in] */ Long value)
{
    if (value % 2 != 0) {
        printf("Expected even value, got %lld\n", value);
        EXPECT_TRUE(false);
    }
    AutoPtr<IBigDecimal> bigHalfValue, bigValue, two;
    BigDecimalFactory::ValueOf(value / 2, bigHalfValue);
    BigDecimalFactory::ValueOf(value, bigValue);
    BigDecimalFactory::ValueOf(2LL, two);

    AutoPtr<IBigDecimal> result;
    bigHalfValue->Multiply(two, result);
    EXPECT_TRUE(Object::Equals(bigValue, result));

    bigHalfValue->Add(bigHalfValue, result);
    EXPECT_TRUE(Object::Equals(bigValue, result));

    bigValue->Subtract(bigHalfValue, result);
    EXPECT_TRUE(Object::Equals(bigHalfValue, result));

    bigValue->Divide(two, RoundingMode::UNNECESSARY, result);
    EXPECT_TRUE(Object::Equals(bigHalfValue, result));

    if (value != 0) {
        bigValue->Divide(bigHalfValue, RoundingMode::UNNECESSARY, result);
        EXPECT_TRUE(Object::Equals(two, result));
    }
}

TEST(BigDecimalTest, TestCommonOperationsHalfOfEvenLongValue)
{
    CheckCommonOperations(0);
    CheckCommonOperations(2);
    CheckCommonOperations(-2);
    CheckCommonOperations(ILong::MIN_VALUE);
    CheckCommonOperations(1LL << 62LL);
    CheckCommonOperations(-(1LL << 62LL));

    /*
     * The shifts wrap around, which is what gives 0: shifting a negative value
     * is not a value the type can hold, so it is written out as the value it
     * comes to.
     */
    CheckCommonOperations(0);

    CheckCommonOperations(ILong::MAX_VALUE - 1);
}

void CheckMultiplyConsistentWithLong(
    /* [in] */ Long a,
    /* [in] */ Long b)
{
    if (a != 0 && b != 0 && Math::Abs(ILong::MAX_VALUE / 2) <= Math::Abs(b)) {
        printf("Multiplication might overflow: %lld * %lld", a, b);
        EXPECT_TRUE(false);
    }
    Long expectedResult = a * b;

    AutoPtr<IBigDecimal> va, vb, result;
    BigDecimalFactory::ValueOf(a, va);
    BigDecimalFactory::ValueOf(b, vb);
    va->Multiply(vb, result);
    EXPECT_STREQ(StringUtils::ToString(expectedResult).string(), Object::ToString(result).string());

    BigDecimalFactory::ValueOf(a, 2, va);
    BigDecimalFactory::ValueOf(b, 3, vb);
    va->Multiply(vb, result);
    AutoPtr<IBigDecimal> vexp;
    BigDecimalFactory::ValueOf(expectedResult, 5, vexp);
    EXPECT_TRUE(Object::Equals(vexp, result));
}

TEST(BigDecimalTest, TestMultiplyConsistentWithLong)
{
    CheckMultiplyConsistentWithLong(0, 0);
    CheckMultiplyConsistentWithLong(0, 1);
    CheckMultiplyConsistentWithLong(1, 1);
    CheckMultiplyConsistentWithLong(2, 3);
    CheckMultiplyConsistentWithLong(123, 456);
    CheckMultiplyConsistentWithLong(9, 9);
    CheckMultiplyConsistentWithLong(34545, 3423421);
    CheckMultiplyConsistentWithLong(5465653, 342343234568LL);
    CheckMultiplyConsistentWithLong(IInteger::MAX_VALUE, IInteger::MAX_VALUE);
    CheckMultiplyConsistentWithLong((1LL << 40) + 454LL, 34324);
}

TEST(BigDecimalTest, TestMultiplyNear64BitOverflowScaled)
{
    AutoPtr<IBigDecimal> v1, v2, result;
    // -((2^31) / 100) * (-2/10) == (2^64)/1000
    BigDecimalFactory::ValueOf(-(1LL << 62LL), 2, v1);
    BigDecimalFactory::ValueOf(-2, 1, v2);
    v1->Multiply(v2, result);
    EXPECT_STREQ("9223372036854775.808", Object::ToString(result).string());

    // -((2^31) / 100) * (2/10) == -(2^64)/1000
    BigDecimalFactory::ValueOf(-(1LL << 62LL), 2, v1);
    BigDecimalFactory::ValueOf(2, 1, v2);
    v1->Multiply(v2, result);
    EXPECT_STREQ("-9223372036854775.808", Object::ToString(result).string());

    // -((2^31) * 100) * (-2/10) == (2^64) * 10
    AutoPtr<IBigDecimal> lBD;
    CBigDecimal::New(String("9223372036854775808E1"), IID_IBigDecimal, (IInterface**)&lBD);
    BigDecimalFactory::ValueOf(-(1LL << 62LL), -2, v1);
    BigDecimalFactory::ValueOf(-2, 1, v2);
    v1->Multiply(v2, result);
    EXPECT_TRUE(Object::Equals(lBD, result));
}

AutoPtr<IBigDecimal> BigMultiply(
    /* [in] */ Long a,
    /* [in] */ Long b)
{
    AutoPtr<IBigDecimal> bigA, bigB, result;
    BigDecimalFactory::ValueOf(a, bigA);
    BigDecimalFactory::ValueOf(b, bigB);
    bigA->Multiply(bigB, result);
    AutoPtr<IBigDecimal> rBD;
    bigB->Multiply(bigA, rBD);
    EXPECT_TRUE(Object::Equals(result, rBD));
    return result;
}

TEST(BigDecimalTest, TestMultiplyNear64BitOverflowPositive)
{
    // Results of exactly +2^63, which doesn't fit into a long even though -2^63 does
    EXPECT_STREQ("9223372036854775808", Object::ToString(BigMultiply(ILong::MIN_VALUE, -1)).string());
    EXPECT_STREQ("9223372036854775808", Object::ToString(BigMultiply(ILong::MIN_VALUE / 2, -2)).string());
    EXPECT_STREQ("9223372036854775808", Object::ToString(BigMultiply(-(ILong::MIN_VALUE / 2), 2)).string());
    EXPECT_STREQ("9223372036854775808", Object::ToString(BigMultiply(1LL << 31, 1LL << 32)).string());
    EXPECT_STREQ("9223372036854775808", Object::ToString(BigMultiply(-(1LL << 31), -(1LL << 32))).string());

    // Results near but not exactly +2^63
    EXPECT_STREQ("9223372036854775806", Object::ToString(BigMultiply(2147483647LL, 4294967298LL)).string());
    EXPECT_STREQ("9223372036854775807", Object::ToString(BigMultiply(ILong::MAX_VALUE, 1)).string());
    EXPECT_STREQ("9223372036854775807", Object::ToString(BigMultiply(42128471623LL, 218934409LL)).string());
    EXPECT_STREQ("9223372036854775809", Object::ToString(BigMultiply(77158673929LL, 119537721LL)).string());
    EXPECT_STREQ("9223372036854775810", Object::ToString(BigMultiply((1LL << 62LL) + 1, 2)).string());
}

TEST(BigDecimalTest, TestMultiplyNear64BitOverflowNegative)
{
    EXPECT_STREQ("-9223372036854775808", Object::ToString(BigMultiply(ILong::MIN_VALUE, 1)).string());
    EXPECT_STREQ("-9223372036854775808", Object::ToString(BigMultiply(ILong::MIN_VALUE / 2, 2)).string());
    EXPECT_STREQ("-9223372036854775808", Object::ToString(BigMultiply(-(1LL << 31), 1LL << 32)).string());
    EXPECT_STREQ("-9223372036854775807", Object::ToString(BigMultiply(-42128471623LL, 218934409LL)).string());
    EXPECT_STREQ("-9223372036854775810", Object::ToString(BigMultiply(-(ILong::MIN_VALUE / 2) + 1, -2)).string());
}

TEST(BigDecimalTest, TestSetScaleBeyond64Bits)
{
    /*
     * The unscaled value of the result does not fit in a Long, so SetScale()
     * has to take the BigInteger path. What tells it to is the bit length of
     * the power of ten, which has to be the length of the Long power, not of
     * the power cut down to an Integer.
     */
    AutoPtr<IBigDecimal> bd;
    CBigDecimal::New(String("999999998"), IID_IBigDecimal, (IInterface**)&bd);

    AutoPtr<IBigDecimal> scaled;
    bd->SetScale(11, RoundingMode::UNNECESSARY, scaled);
    EXPECT_STREQ("999999998.00000000000", Object::ToString(scaled).string());
}

//=== BEGIN GENERATED BIGDECIMAL CASES ===
struct BigDecimalCase {
    const char* a;
    const char* b;
    const char* unscaled;
    Integer scale;
    const char* plain;
};

struct BigDecimalRoundCase {
    const char* a;
    Integer scale;
    RoundingMode mode;
    const char* unscaled;
    Integer expectedScale;
    const char* plain;
};

struct BigDecimalContextCase {
    const char* a;
    const char* b;
    Integer precision;
    RoundingMode mode;
    const char* unscaled;
    Integer scale;
    const char* plain;
};

struct BigDecimalUnaryCase {
    const char* a;
    const char* unscaled;
    Integer scale;
    const char* plain;
};

struct BigDecimalScaleCase {
    const char* a;
    const char* b;
    Integer scale;
    RoundingMode mode;
    const char* unscaled;
    Integer expectedScale;
    const char* plain;
};

struct BigDecimalDivideModeCase {
    const char* a;
    const char* b;
    RoundingMode mode;
    const char* unscaled;
    Integer scale;
    const char* plain;
};

struct BigDecimalSetScaleCase {
    const char* a;
    Integer scale;
    const char* unscaled;
    Integer expectedScale;
    const char* plain;
};

struct BigDecimalMoveCase {
    const char* a;
    Integer n;
    const char* unscaled;
    Integer scale;
    const char* plain;
};

struct BigDecimalPowCase {
    const char* a;
    Integer n;
    const char* unscaled;
    Integer scale;
    const char* plain;
};






static AutoPtr<IBigDecimal> MakeBigDecimal(
    /* [in] */ const char* value)
{
    AutoPtr<IBigDecimal> bd;
    ECode ec = CBigDecimal::New(String(value), IID_IBigDecimal, (IInterface**)&bd);
    EXPECT_EQ(NOERROR, ec) << "value: " << value;
    return bd;
}

static AutoPtr<IMathContext> MakeMathContext(
    /* [in] */ Integer precision,
    /* [in] */ RoundingMode mode)
{
    AutoPtr<IMathContext> mc;
    ECode ec = CMathContext::New(precision, mode, IID_IMathContext, (IInterface**)&mc);
    EXPECT_EQ(NOERROR, ec);
    return mc;
}

static void CheckBigDecimal(
    /* [in] */ IBigDecimal* bd,
    /* [in] */ const char* expectedUnscaled,
    /* [in] */ Integer expectedScale,
    /* [in] */ const char* expectedPlain,
    /* [in] */ const String& what)
{
    AutoPtr<IBigInteger> unscaled;
    bd->UnscaledValue(unscaled);
    String gotUnscaled = Object::ToString(unscaled);
    EXPECT_STREQ(expectedUnscaled, gotUnscaled.string()) << "unscaled value of " << what.string();

    Integer gotScale = -12345;
    bd->Scale(gotScale);
    EXPECT_EQ(expectedScale, gotScale) << "scale of " << what.string();

    String gotPlain;
    bd->ToPlainString(gotPlain);
    EXPECT_STREQ(expectedPlain, gotPlain.string()) << "toPlainString of " << what.string();
}

static void CheckBinary(
    /* [in] */ const char* opName,
    /* [in] */ const BigDecimalCase* cases,
    /* [in] */ Integer count,
    /* [in] */ const std::function<ECode(IBigDecimal*, IBigDecimal*, AutoPtr<IBigDecimal>&)>& op)
{
    for (Integer i = 0; i < count; ++i) {
        const BigDecimalCase& c = cases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> b = MakeBigDecimal(c.b);
        AutoPtr<IBigDecimal> r;
        ECode ec = op(a, b, r);
        EXPECT_EQ(NOERROR, ec) << opName << "(" << c.a << ", " << c.b << ")";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.scale, c.plain,
                        String::Format("%s(%s, %s)", opName, c.a, c.b));
    }
}

static void CheckUnary(
    /* [in] */ const char* opName,
    /* [in] */ const BigDecimalUnaryCase* cases,
    /* [in] */ Integer count,
    /* [in] */ const std::function<ECode(IBigDecimal*, AutoPtr<IBigDecimal>&)>& op)
{
    for (Integer i = 0; i < count; ++i) {
        const BigDecimalUnaryCase& c = cases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> r;
        ECode ec = op(a, r);
        EXPECT_EQ(NOERROR, ec) << opName << "(" << c.a << ")";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.scale, c.plain,
                        String::Format("%s(%s)", opName, c.a));
    }
}

#define BIGDECIMAL_CASE_COUNT(a) (Integer)(sizeof(a) / sizeof((a)[0]))

static const BigDecimalCase kAddCases[] = {
    { "0", "-0.1", "-1", 1, "-0.1" },
    { "0.00", "0.5", "50", 2, "0.50" },
    { "0.00", "2.5", "250", 2, "2.50" },
    { "0.00", "0.000001", "1", 6, "0.000001" },
    { "1", "-0.5", "5", 1, "0.5" },
    { "1", "100.00", "10100", 2, "101.00" },
    { "1", "10.01", "1101", 2, "11.01" },
    { "-1", "1.5", "5", 1, "0.5" },
    { "-1", "2.675", "1675", 3, "1.675" },
    { "-1", "-2", "-3", 0, "-3" },
    { "1.0", "-1.5", "-5", 1, "-0.5" },
    { "1.0", "-7", "-60", 1, "-6.0" },
    { "1.0", "0.5", "15", 1, "1.5" },
    { "-1.00", "2.5", "150", 2, "1.50" },
    { "-1.00", "-1.05", "-205", 2, "-2.05" },
    { "-1.00", "-0.000001", "-1000001", 6, "-1.000001" },
    { "0.1", "-2.5", "-24", 1, "-2.4" },
    { "0.1", "1.000", "1100", 3, "1.100" },
    { "0.1", "-10.01", "-991", 2, "-9.91" },
    { "-0.1", "3.14159", "304159", 5, "3.04159" },
    { "-0.1", "10", "99", 1, "9.9" },
    { "-0.1", "3", "29", 1, "2.9" },
    { "0.5", "-3.14159", "-264159", 5, "-2.64159" },
    { "0.5", "1.0", "15", 1, "1.5" },
    { "0.5", "-0.5", "0", 1, "0.0" },
    { "-0.5", "100", "995", 1, "99.5" },
    { "-0.5", "-0.5", "-10", 1, "-1.0" },
    { "-0.5", "1E+3", "9995", 1, "999.5" },
    { "1.5", "100.00", "10150", 2, "101.50" },
    { "1.5", "3.14159", "464159", 5, "4.64159" },
    { "1.5", "1.05", "255", 2, "2.55" },
    { "-1.5", "0.000001", "-1499999", 6, "-1.499999" },
    { "-1.5", "-0.000001", "-1500001", 6, "-1.500001" },
    { "-1.5", "10", "85", 1, "8.5" },
    { "2.5", "-0.000001", "2499999", 6, "2.499999" },
    { "2.5", "12345678901234567890.12345", "1234567890123456789262345", 5, "12345678901234567892.62345" },
    { "2.5", "1.5", "40", 1, "4.0" },
    { "-2.5", "1E+3", "9975", 1, "997.5" },
    { "-2.5", "10.01", "751", 2, "7.51" },
    { "-2.5", "-1E-5", "-250001", 5, "-2.50001" },
    { "3.14159", "-1E-5", "314158", 5, "3.14158" },
    { "3.14159", "0.000000000000000000001", "3141590000000000000001", 21, "3.141590000000000000001" },
    { "3.14159", "-1.05", "209159", 5, "2.09159" },
    { "-3.14159", "2.675", "-46659", 5, "-0.46659" },
    { "-3.14159", "2", "-114159", 5, "-1.14159" },
};

static const BigDecimalCase kSubtractCases[] = {
    { "0", "-0.1", "1", 1, "0.1" },
    { "0.00", "0.5", "-50", 2, "-0.50" },
    { "0.00", "2.5", "-250", 2, "-2.50" },
    { "0.00", "0.000001", "-1", 6, "-0.000001" },
    { "1", "-0.5", "15", 1, "1.5" },
    { "1", "100.00", "-9900", 2, "-99.00" },
    { "1", "10.01", "-901", 2, "-9.01" },
    { "-1", "1.5", "-25", 1, "-2.5" },
    { "-1", "2.675", "-3675", 3, "-3.675" },
    { "-1", "-2", "1", 0, "1" },
    { "1.0", "-1.5", "25", 1, "2.5" },
    { "1.0", "-7", "80", 1, "8.0" },
    { "1.0", "0.5", "5", 1, "0.5" },
    { "-1.00", "2.5", "-350", 2, "-3.50" },
    { "-1.00", "-1.05", "5", 2, "0.05" },
    { "-1.00", "-0.000001", "-999999", 6, "-0.999999" },
    { "0.1", "-2.5", "26", 1, "2.6" },
    { "0.1", "1.000", "-900", 3, "-0.900" },
    { "0.1", "-10.01", "1011", 2, "10.11" },
    { "-0.1", "3.14159", "-324159", 5, "-3.24159" },
    { "-0.1", "10", "-101", 1, "-10.1" },
    { "-0.1", "3", "-31", 1, "-3.1" },
    { "0.5", "-3.14159", "364159", 5, "3.64159" },
    { "0.5", "1.0", "-5", 1, "-0.5" },
    { "0.5", "-0.5", "10", 1, "1.0" },
    { "-0.5", "100", "-1005", 1, "-100.5" },
    { "-0.5", "-0.5", "0", 1, "0.0" },
    { "-0.5", "1E+3", "-10005", 1, "-1000.5" },
    { "1.5", "100.00", "-9850", 2, "-98.50" },
    { "1.5", "3.14159", "-164159", 5, "-1.64159" },
    { "1.5", "1.05", "45", 2, "0.45" },
    { "-1.5", "0.000001", "-1500001", 6, "-1.500001" },
    { "-1.5", "-0.000001", "-1499999", 6, "-1.499999" },
    { "-1.5", "10", "-115", 1, "-11.5" },
    { "2.5", "-0.000001", "2500001", 6, "2.500001" },
    { "2.5", "12345678901234567890.12345", "-1234567890123456788762345", 5, "-12345678901234567887.62345" },
    { "2.5", "1.5", "10", 1, "1.0" },
    { "-2.5", "1E+3", "-10025", 1, "-1002.5" },
    { "-2.5", "10.01", "-1251", 2, "-12.51" },
    { "-2.5", "-1E-5", "-249999", 5, "-2.49999" },
    { "3.14159", "-1E-5", "314160", 5, "3.14160" },
    { "3.14159", "0.000000000000000000001", "3141589999999999999999", 21, "3.141589999999999999999" },
    { "3.14159", "-1.05", "419159", 5, "4.19159" },
    { "-3.14159", "2.675", "-581659", 5, "-5.81659" },
    { "-3.14159", "2", "-514159", 5, "-5.14159" },
};

static const BigDecimalCase kMultiplyCases[] = {
    { "0", "-0.1", "0", 1, "0.0" },
    { "0.00", "0.5", "0", 3, "0.000" },
    { "0.00", "2.5", "0", 3, "0.000" },
    { "0.00", "0.000001", "0", 8, "0.00000000" },
    { "1", "-0.5", "-5", 1, "-0.5" },
    { "1", "100.00", "10000", 2, "100.00" },
    { "1", "10.01", "1001", 2, "10.01" },
    { "-1", "1.5", "-15", 1, "-1.5" },
    { "-1", "2.675", "-2675", 3, "-2.675" },
    { "-1", "-2", "2", 0, "2" },
    { "1.0", "-1.5", "-150", 2, "-1.50" },
    { "1.0", "-7", "-70", 1, "-7.0" },
    { "1.0", "0.5", "50", 2, "0.50" },
    { "-1.00", "2.5", "-2500", 3, "-2.500" },
    { "-1.00", "-1.05", "10500", 4, "1.0500" },
    { "-1.00", "-0.000001", "100", 8, "0.00000100" },
    { "0.1", "-2.5", "-25", 2, "-0.25" },
    { "0.1", "1.000", "1000", 4, "0.1000" },
    { "0.1", "-10.01", "-1001", 3, "-1.001" },
    { "-0.1", "3.14159", "-314159", 6, "-0.314159" },
    { "-0.1", "10", "-10", 1, "-1.0" },
    { "-0.1", "3", "-3", 1, "-0.3" },
    { "0.5", "-3.14159", "-1570795", 6, "-1.570795" },
    { "0.5", "1.0", "50", 2, "0.50" },
    { "0.5", "-0.5", "-25", 2, "-0.25" },
    { "-0.5", "100", "-500", 1, "-50.0" },
    { "-0.5", "-0.5", "25", 2, "0.25" },
    { "-0.5", "1E+3", "-5", -2, "-500" },
    { "1.5", "100.00", "150000", 3, "150.000" },
    { "1.5", "3.14159", "4712385", 6, "4.712385" },
    { "1.5", "1.05", "1575", 3, "1.575" },
    { "-1.5", "0.000001", "-15", 7, "-0.0000015" },
    { "-1.5", "-0.000001", "15", 7, "0.0000015" },
    { "-1.5", "10", "-150", 1, "-15.0" },
    { "2.5", "-0.000001", "-25", 7, "-0.0000025" },
    { "2.5", "12345678901234567890.12345", "30864197253086419725308625", 6, "30864197253086419725.308625" },
    { "2.5", "1.5", "375", 2, "3.75" },
    { "-2.5", "1E+3", "-25", -2, "-2500" },
    { "-2.5", "10.01", "-25025", 3, "-25.025" },
    { "-2.5", "-1E-5", "25", 6, "0.000025" },
    { "3.14159", "-1E-5", "-314159", 10, "-0.0000314159" },
    { "3.14159", "0.000000000000000000001", "314159", 26, "0.00000000000000000000314159" },
    { "3.14159", "-1.05", "-32986695", 7, "-3.2986695" },
    { "-3.14159", "2.675", "-840375325", 8, "-8.40375325" },
    { "-3.14159", "2", "-628318", 5, "-6.28318" },
};

static const BigDecimalCase kRemainderCases[] = {
    { "-1", "-2", "-1", 0, "-1" },
    { "1.0", "-1.5", "10", 1, "1.0" },
    { "1.0", "0.5", "0", 1, "0.0" },
    { "-1.00", "-1.05", "-100", 2, "-1.00" },
    { "0.1", "-2.5", "1", 1, "0.1" },
    { "0.5", "1.0", "5", 1, "0.5" },
    { "0.5", "-0.5", "0", 1, "0.0" },
    { "-0.5", "-0.5", "0", 1, "0.0" },
    { "2.5", "1.5", "10", 1, "1.0" },
    { "3.14159", "-1E-5", "0", 5, "0.00000" },
};

static const BigDecimalScaleCase kDivideScaleCases[] = {
    { "0", "-0.1", 0, RoundingMode::UP, "0", 0, "0" },
    { "0", "-0.1", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "0", "-0.1", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "0", "-0.1", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "0", "-0.1", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "0", "-0.1", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "0", "-0.1", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "0", "-0.1", 4, RoundingMode::UP, "0", 4, "0.0000" },
    { "0", "-0.1", 4, RoundingMode::DOWN, "0", 4, "0.0000" },
    { "0", "-0.1", 4, RoundingMode::CEILING, "0", 4, "0.0000" },
    { "0", "-0.1", 4, RoundingMode::FLOOR, "0", 4, "0.0000" },
    { "0", "-0.1", 4, RoundingMode::HALF_UP, "0", 4, "0.0000" },
    { "0", "-0.1", 4, RoundingMode::HALF_DOWN, "0", 4, "0.0000" },
    { "0", "-0.1", 4, RoundingMode::HALF_EVEN, "0", 4, "0.0000" },
    { "0.00", "0.5", 0, RoundingMode::UP, "0", 0, "0" },
    { "0.00", "0.5", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "0.00", "0.5", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "0.00", "0.5", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "0.00", "0.5", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "0.00", "0.5", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "0.00", "0.5", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "0.00", "0.5", 4, RoundingMode::UP, "0", 4, "0.0000" },
    { "0.00", "0.5", 4, RoundingMode::DOWN, "0", 4, "0.0000" },
    { "0.00", "0.5", 4, RoundingMode::CEILING, "0", 4, "0.0000" },
    { "0.00", "0.5", 4, RoundingMode::FLOOR, "0", 4, "0.0000" },
    { "0.00", "0.5", 4, RoundingMode::HALF_UP, "0", 4, "0.0000" },
    { "0.00", "0.5", 4, RoundingMode::HALF_DOWN, "0", 4, "0.0000" },
    { "0.00", "0.5", 4, RoundingMode::HALF_EVEN, "0", 4, "0.0000" },
    { "0.00", "2.5", 0, RoundingMode::UP, "0", 0, "0" },
    { "0.00", "2.5", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "0.00", "2.5", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "0.00", "2.5", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "0.00", "2.5", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "0.00", "2.5", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "0.00", "2.5", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "0.00", "2.5", 4, RoundingMode::UP, "0", 4, "0.0000" },
    { "0.00", "2.5", 4, RoundingMode::DOWN, "0", 4, "0.0000" },
    { "0.00", "2.5", 4, RoundingMode::CEILING, "0", 4, "0.0000" },
    { "0.00", "2.5", 4, RoundingMode::FLOOR, "0", 4, "0.0000" },
    { "0.00", "2.5", 4, RoundingMode::HALF_UP, "0", 4, "0.0000" },
    { "0.00", "2.5", 4, RoundingMode::HALF_DOWN, "0", 4, "0.0000" },
    { "0.00", "2.5", 4, RoundingMode::HALF_EVEN, "0", 4, "0.0000" },
    { "0.00", "0.000001", 0, RoundingMode::UP, "0", 0, "0" },
    { "0.00", "0.000001", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "0.00", "0.000001", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "0.00", "0.000001", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "0.00", "0.000001", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "0.00", "0.000001", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "0.00", "0.000001", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "0.00", "0.000001", 4, RoundingMode::UP, "0", 4, "0.0000" },
    { "0.00", "0.000001", 4, RoundingMode::DOWN, "0", 4, "0.0000" },
    { "0.00", "0.000001", 4, RoundingMode::CEILING, "0", 4, "0.0000" },
    { "0.00", "0.000001", 4, RoundingMode::FLOOR, "0", 4, "0.0000" },
    { "0.00", "0.000001", 4, RoundingMode::HALF_UP, "0", 4, "0.0000" },
    { "0.00", "0.000001", 4, RoundingMode::HALF_DOWN, "0", 4, "0.0000" },
    { "0.00", "0.000001", 4, RoundingMode::HALF_EVEN, "0", 4, "0.0000" },
    { "1", "-0.5", 0, RoundingMode::UP, "-2", 0, "-2" },
    { "1", "-0.5", 0, RoundingMode::DOWN, "-2", 0, "-2" },
    { "1", "-0.5", 0, RoundingMode::CEILING, "-2", 0, "-2" },
    { "1", "-0.5", 0, RoundingMode::FLOOR, "-2", 0, "-2" },
    { "1", "-0.5", 0, RoundingMode::HALF_UP, "-2", 0, "-2" },
    { "1", "-0.5", 0, RoundingMode::HALF_DOWN, "-2", 0, "-2" },
    { "1", "-0.5", 0, RoundingMode::HALF_EVEN, "-2", 0, "-2" },
    { "1", "-0.5", 4, RoundingMode::UP, "-20000", 4, "-2.0000" },
    { "1", "-0.5", 4, RoundingMode::DOWN, "-20000", 4, "-2.0000" },
    { "1", "-0.5", 4, RoundingMode::CEILING, "-20000", 4, "-2.0000" },
    { "1", "-0.5", 4, RoundingMode::FLOOR, "-20000", 4, "-2.0000" },
    { "1", "-0.5", 4, RoundingMode::HALF_UP, "-20000", 4, "-2.0000" },
    { "1", "-0.5", 4, RoundingMode::HALF_DOWN, "-20000", 4, "-2.0000" },
    { "1", "-0.5", 4, RoundingMode::HALF_EVEN, "-20000", 4, "-2.0000" },
    { "1", "100.00", 0, RoundingMode::UP, "1", 0, "1" },
    { "1", "100.00", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "1", "100.00", 0, RoundingMode::CEILING, "1", 0, "1" },
    { "1", "100.00", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "1", "100.00", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "1", "100.00", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "1", "100.00", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "1", "100.00", 4, RoundingMode::UP, "100", 4, "0.0100" },
    { "1", "100.00", 4, RoundingMode::DOWN, "100", 4, "0.0100" },
    { "1", "100.00", 4, RoundingMode::CEILING, "100", 4, "0.0100" },
    { "1", "100.00", 4, RoundingMode::FLOOR, "100", 4, "0.0100" },
    { "1", "100.00", 4, RoundingMode::HALF_UP, "100", 4, "0.0100" },
    { "1", "100.00", 4, RoundingMode::HALF_DOWN, "100", 4, "0.0100" },
    { "1", "100.00", 4, RoundingMode::HALF_EVEN, "100", 4, "0.0100" },
    { "1", "10.01", 0, RoundingMode::UP, "1", 0, "1" },
    { "1", "10.01", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "1", "10.01", 0, RoundingMode::CEILING, "1", 0, "1" },
    { "1", "10.01", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "1", "10.01", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "1", "10.01", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "1", "10.01", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "1", "10.01", 4, RoundingMode::UP, "1000", 4, "0.1000" },
    { "1", "10.01", 4, RoundingMode::DOWN, "999", 4, "0.0999" },
    { "1", "10.01", 4, RoundingMode::CEILING, "1000", 4, "0.1000" },
    { "1", "10.01", 4, RoundingMode::FLOOR, "999", 4, "0.0999" },
    { "1", "10.01", 4, RoundingMode::HALF_UP, "999", 4, "0.0999" },
    { "1", "10.01", 4, RoundingMode::HALF_DOWN, "999", 4, "0.0999" },
    { "1", "10.01", 4, RoundingMode::HALF_EVEN, "999", 4, "0.0999" },
    { "-1", "1.5", 0, RoundingMode::UP, "-1", 0, "-1" },
    { "-1", "1.5", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "-1", "1.5", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "-1", "1.5", 0, RoundingMode::FLOOR, "-1", 0, "-1" },
    { "-1", "1.5", 0, RoundingMode::HALF_UP, "-1", 0, "-1" },
    { "-1", "1.5", 0, RoundingMode::HALF_DOWN, "-1", 0, "-1" },
    { "-1", "1.5", 0, RoundingMode::HALF_EVEN, "-1", 0, "-1" },
    { "-1", "1.5", 4, RoundingMode::UP, "-6667", 4, "-0.6667" },
    { "-1", "1.5", 4, RoundingMode::DOWN, "-6666", 4, "-0.6666" },
    { "-1", "1.5", 4, RoundingMode::CEILING, "-6666", 4, "-0.6666" },
    { "-1", "1.5", 4, RoundingMode::FLOOR, "-6667", 4, "-0.6667" },
    { "-1", "1.5", 4, RoundingMode::HALF_UP, "-6667", 4, "-0.6667" },
    { "-1", "1.5", 4, RoundingMode::HALF_DOWN, "-6667", 4, "-0.6667" },
    { "-1", "1.5", 4, RoundingMode::HALF_EVEN, "-6667", 4, "-0.6667" },
    { "-1", "2.675", 0, RoundingMode::UP, "-1", 0, "-1" },
    { "-1", "2.675", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "-1", "2.675", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "-1", "2.675", 0, RoundingMode::FLOOR, "-1", 0, "-1" },
    { "-1", "2.675", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "-1", "2.675", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "-1", "2.675", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "-1", "2.675", 4, RoundingMode::UP, "-3739", 4, "-0.3739" },
    { "-1", "2.675", 4, RoundingMode::DOWN, "-3738", 4, "-0.3738" },
    { "-1", "2.675", 4, RoundingMode::CEILING, "-3738", 4, "-0.3738" },
    { "-1", "2.675", 4, RoundingMode::FLOOR, "-3739", 4, "-0.3739" },
    { "-1", "2.675", 4, RoundingMode::HALF_UP, "-3738", 4, "-0.3738" },
    { "-1", "2.675", 4, RoundingMode::HALF_DOWN, "-3738", 4, "-0.3738" },
    { "-1", "2.675", 4, RoundingMode::HALF_EVEN, "-3738", 4, "-0.3738" },
    { "-1", "-2", 0, RoundingMode::UP, "1", 0, "1" },
    { "-1", "-2", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "-1", "-2", 0, RoundingMode::CEILING, "1", 0, "1" },
    { "-1", "-2", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "-1", "-2", 0, RoundingMode::HALF_UP, "1", 0, "1" },
    { "-1", "-2", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "-1", "-2", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "-1", "-2", 4, RoundingMode::UP, "5000", 4, "0.5000" },
    { "-1", "-2", 4, RoundingMode::DOWN, "5000", 4, "0.5000" },
    { "-1", "-2", 4, RoundingMode::CEILING, "5000", 4, "0.5000" },
    { "-1", "-2", 4, RoundingMode::FLOOR, "5000", 4, "0.5000" },
    { "-1", "-2", 4, RoundingMode::HALF_UP, "5000", 4, "0.5000" },
    { "-1", "-2", 4, RoundingMode::HALF_DOWN, "5000", 4, "0.5000" },
    { "-1", "-2", 4, RoundingMode::HALF_EVEN, "5000", 4, "0.5000" },
    { "1.0", "-1.5", 0, RoundingMode::UP, "-1", 0, "-1" },
    { "1.0", "-1.5", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "1.0", "-1.5", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "1.0", "-1.5", 0, RoundingMode::FLOOR, "-1", 0, "-1" },
    { "1.0", "-1.5", 0, RoundingMode::HALF_UP, "-1", 0, "-1" },
    { "1.0", "-1.5", 0, RoundingMode::HALF_DOWN, "-1", 0, "-1" },
    { "1.0", "-1.5", 0, RoundingMode::HALF_EVEN, "-1", 0, "-1" },
    { "1.0", "-1.5", 4, RoundingMode::UP, "-6667", 4, "-0.6667" },
    { "1.0", "-1.5", 4, RoundingMode::DOWN, "-6666", 4, "-0.6666" },
    { "1.0", "-1.5", 4, RoundingMode::CEILING, "-6666", 4, "-0.6666" },
    { "1.0", "-1.5", 4, RoundingMode::FLOOR, "-6667", 4, "-0.6667" },
    { "1.0", "-1.5", 4, RoundingMode::HALF_UP, "-6667", 4, "-0.6667" },
    { "1.0", "-1.5", 4, RoundingMode::HALF_DOWN, "-6667", 4, "-0.6667" },
    { "1.0", "-1.5", 4, RoundingMode::HALF_EVEN, "-6667", 4, "-0.6667" },
    { "1.0", "-7", 0, RoundingMode::UP, "-1", 0, "-1" },
    { "1.0", "-7", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "1.0", "-7", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "1.0", "-7", 0, RoundingMode::FLOOR, "-1", 0, "-1" },
    { "1.0", "-7", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "1.0", "-7", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "1.0", "-7", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "1.0", "-7", 4, RoundingMode::UP, "-1429", 4, "-0.1429" },
    { "1.0", "-7", 4, RoundingMode::DOWN, "-1428", 4, "-0.1428" },
    { "1.0", "-7", 4, RoundingMode::CEILING, "-1428", 4, "-0.1428" },
    { "1.0", "-7", 4, RoundingMode::FLOOR, "-1429", 4, "-0.1429" },
    { "1.0", "-7", 4, RoundingMode::HALF_UP, "-1429", 4, "-0.1429" },
    { "1.0", "-7", 4, RoundingMode::HALF_DOWN, "-1429", 4, "-0.1429" },
    { "1.0", "-7", 4, RoundingMode::HALF_EVEN, "-1429", 4, "-0.1429" },
};


static const BigDecimalDivideModeCase kDivideModeCases[] = {
    { "0", "-0.1", RoundingMode::UP, "0", 0, "0" },
    { "0", "-0.1", RoundingMode::DOWN, "0", 0, "0" },
    { "0", "-0.1", RoundingMode::CEILING, "0", 0, "0" },
    { "0", "-0.1", RoundingMode::FLOOR, "0", 0, "0" },
    { "0", "-0.1", RoundingMode::HALF_UP, "0", 0, "0" },
    { "0", "-0.1", RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "0", "-0.1", RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "0.00", "0.5", RoundingMode::UP, "0", 2, "0.00" },
    { "0.00", "0.5", RoundingMode::DOWN, "0", 2, "0.00" },
    { "0.00", "0.5", RoundingMode::CEILING, "0", 2, "0.00" },
    { "0.00", "0.5", RoundingMode::FLOOR, "0", 2, "0.00" },
    { "0.00", "0.5", RoundingMode::HALF_UP, "0", 2, "0.00" },
    { "0.00", "0.5", RoundingMode::HALF_DOWN, "0", 2, "0.00" },
    { "0.00", "0.5", RoundingMode::HALF_EVEN, "0", 2, "0.00" },
    { "0.00", "2.5", RoundingMode::UP, "0", 2, "0.00" },
    { "0.00", "2.5", RoundingMode::DOWN, "0", 2, "0.00" },
    { "0.00", "2.5", RoundingMode::CEILING, "0", 2, "0.00" },
    { "0.00", "2.5", RoundingMode::FLOOR, "0", 2, "0.00" },
    { "0.00", "2.5", RoundingMode::HALF_UP, "0", 2, "0.00" },
    { "0.00", "2.5", RoundingMode::HALF_DOWN, "0", 2, "0.00" },
    { "0.00", "2.5", RoundingMode::HALF_EVEN, "0", 2, "0.00" },
    { "0.00", "0.000001", RoundingMode::UP, "0", 2, "0.00" },
    { "0.00", "0.000001", RoundingMode::DOWN, "0", 2, "0.00" },
    { "0.00", "0.000001", RoundingMode::CEILING, "0", 2, "0.00" },
    { "0.00", "0.000001", RoundingMode::FLOOR, "0", 2, "0.00" },
    { "0.00", "0.000001", RoundingMode::HALF_UP, "0", 2, "0.00" },
    { "0.00", "0.000001", RoundingMode::HALF_DOWN, "0", 2, "0.00" },
    { "0.00", "0.000001", RoundingMode::HALF_EVEN, "0", 2, "0.00" },
    { "1", "-0.5", RoundingMode::UP, "-2", 0, "-2" },
    { "1", "-0.5", RoundingMode::DOWN, "-2", 0, "-2" },
    { "1", "-0.5", RoundingMode::CEILING, "-2", 0, "-2" },
    { "1", "-0.5", RoundingMode::FLOOR, "-2", 0, "-2" },
    { "1", "-0.5", RoundingMode::HALF_UP, "-2", 0, "-2" },
    { "1", "-0.5", RoundingMode::HALF_DOWN, "-2", 0, "-2" },
    { "1", "-0.5", RoundingMode::HALF_EVEN, "-2", 0, "-2" },
    { "1", "100.00", RoundingMode::UP, "1", 0, "1" },
    { "1", "100.00", RoundingMode::DOWN, "0", 0, "0" },
    { "1", "100.00", RoundingMode::CEILING, "1", 0, "1" },
    { "1", "100.00", RoundingMode::FLOOR, "0", 0, "0" },
    { "1", "100.00", RoundingMode::HALF_UP, "0", 0, "0" },
    { "1", "100.00", RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "1", "100.00", RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "1", "10.01", RoundingMode::UP, "1", 0, "1" },
    { "1", "10.01", RoundingMode::DOWN, "0", 0, "0" },
    { "1", "10.01", RoundingMode::CEILING, "1", 0, "1" },
    { "1", "10.01", RoundingMode::FLOOR, "0", 0, "0" },
    { "1", "10.01", RoundingMode::HALF_UP, "0", 0, "0" },
    { "1", "10.01", RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "1", "10.01", RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "-1", "1.5", RoundingMode::UP, "-1", 0, "-1" },
    { "-1", "1.5", RoundingMode::DOWN, "0", 0, "0" },
    { "-1", "1.5", RoundingMode::CEILING, "0", 0, "0" },
    { "-1", "1.5", RoundingMode::FLOOR, "-1", 0, "-1" },
    { "-1", "1.5", RoundingMode::HALF_UP, "-1", 0, "-1" },
    { "-1", "1.5", RoundingMode::HALF_DOWN, "-1", 0, "-1" },
    { "-1", "1.5", RoundingMode::HALF_EVEN, "-1", 0, "-1" },
    { "-1", "2.675", RoundingMode::UP, "-1", 0, "-1" },
    { "-1", "2.675", RoundingMode::DOWN, "0", 0, "0" },
    { "-1", "2.675", RoundingMode::CEILING, "0", 0, "0" },
    { "-1", "2.675", RoundingMode::FLOOR, "-1", 0, "-1" },
    { "-1", "2.675", RoundingMode::HALF_UP, "0", 0, "0" },
    { "-1", "2.675", RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "-1", "2.675", RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "-1", "-2", RoundingMode::UP, "1", 0, "1" },
    { "-1", "-2", RoundingMode::DOWN, "0", 0, "0" },
    { "-1", "-2", RoundingMode::CEILING, "1", 0, "1" },
    { "-1", "-2", RoundingMode::FLOOR, "0", 0, "0" },
    { "-1", "-2", RoundingMode::HALF_UP, "1", 0, "1" },
    { "-1", "-2", RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "-1", "-2", RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "1.0", "-1.5", RoundingMode::UP, "-7", 1, "-0.7" },
    { "1.0", "-1.5", RoundingMode::DOWN, "-6", 1, "-0.6" },
    { "1.0", "-1.5", RoundingMode::CEILING, "-6", 1, "-0.6" },
    { "1.0", "-1.5", RoundingMode::FLOOR, "-7", 1, "-0.7" },
    { "1.0", "-1.5", RoundingMode::HALF_UP, "-7", 1, "-0.7" },
    { "1.0", "-1.5", RoundingMode::HALF_DOWN, "-7", 1, "-0.7" },
    { "1.0", "-1.5", RoundingMode::HALF_EVEN, "-7", 1, "-0.7" },
    { "1.0", "-7", RoundingMode::UP, "-2", 1, "-0.2" },
    { "1.0", "-7", RoundingMode::DOWN, "-1", 1, "-0.1" },
    { "1.0", "-7", RoundingMode::CEILING, "-1", 1, "-0.1" },
    { "1.0", "-7", RoundingMode::FLOOR, "-2", 1, "-0.2" },
    { "1.0", "-7", RoundingMode::HALF_UP, "-1", 1, "-0.1" },
    { "1.0", "-7", RoundingMode::HALF_DOWN, "-1", 1, "-0.1" },
    { "1.0", "-7", RoundingMode::HALF_EVEN, "-1", 1, "-0.1" },
};


static const BigDecimalContextCase kDivideContextCases[] = {
    { "0", "-0.1", 2, RoundingMode::UP, "0", -1, "0" },
    { "0", "-0.1", 2, RoundingMode::DOWN, "0", -1, "0" },
    { "0", "-0.1", 2, RoundingMode::CEILING, "0", -1, "0" },
    { "0", "-0.1", 2, RoundingMode::FLOOR, "0", -1, "0" },
    { "0", "-0.1", 2, RoundingMode::HALF_UP, "0", -1, "0" },
    { "0", "-0.1", 2, RoundingMode::HALF_DOWN, "0", -1, "0" },
    { "0", "-0.1", 2, RoundingMode::HALF_EVEN, "0", -1, "0" },
    { "0", "-0.1", 9, RoundingMode::UP, "0", -1, "0" },
    { "0", "-0.1", 9, RoundingMode::DOWN, "0", -1, "0" },
    { "0", "-0.1", 9, RoundingMode::CEILING, "0", -1, "0" },
    { "0", "-0.1", 9, RoundingMode::FLOOR, "0", -1, "0" },
    { "0", "-0.1", 9, RoundingMode::HALF_UP, "0", -1, "0" },
    { "0", "-0.1", 9, RoundingMode::HALF_DOWN, "0", -1, "0" },
    { "0", "-0.1", 9, RoundingMode::HALF_EVEN, "0", -1, "0" },
    { "0.00", "0.5", 2, RoundingMode::UP, "0", 1, "0.0" },
    { "0.00", "0.5", 2, RoundingMode::DOWN, "0", 1, "0.0" },
    { "0.00", "0.5", 2, RoundingMode::CEILING, "0", 1, "0.0" },
    { "0.00", "0.5", 2, RoundingMode::FLOOR, "0", 1, "0.0" },
    { "0.00", "0.5", 2, RoundingMode::HALF_UP, "0", 1, "0.0" },
    { "0.00", "0.5", 2, RoundingMode::HALF_DOWN, "0", 1, "0.0" },
    { "0.00", "0.5", 2, RoundingMode::HALF_EVEN, "0", 1, "0.0" },
    { "0.00", "0.5", 9, RoundingMode::UP, "0", 1, "0.0" },
    { "0.00", "0.5", 9, RoundingMode::DOWN, "0", 1, "0.0" },
    { "0.00", "0.5", 9, RoundingMode::CEILING, "0", 1, "0.0" },
    { "0.00", "0.5", 9, RoundingMode::FLOOR, "0", 1, "0.0" },
    { "0.00", "0.5", 9, RoundingMode::HALF_UP, "0", 1, "0.0" },
    { "0.00", "0.5", 9, RoundingMode::HALF_DOWN, "0", 1, "0.0" },
    { "0.00", "0.5", 9, RoundingMode::HALF_EVEN, "0", 1, "0.0" },
    { "0.00", "2.5", 2, RoundingMode::UP, "0", 1, "0.0" },
    { "0.00", "2.5", 2, RoundingMode::DOWN, "0", 1, "0.0" },
    { "0.00", "2.5", 2, RoundingMode::CEILING, "0", 1, "0.0" },
    { "0.00", "2.5", 2, RoundingMode::FLOOR, "0", 1, "0.0" },
    { "0.00", "2.5", 2, RoundingMode::HALF_UP, "0", 1, "0.0" },
    { "0.00", "2.5", 2, RoundingMode::HALF_DOWN, "0", 1, "0.0" },
    { "0.00", "2.5", 2, RoundingMode::HALF_EVEN, "0", 1, "0.0" },
    { "0.00", "2.5", 9, RoundingMode::UP, "0", 1, "0.0" },
    { "0.00", "2.5", 9, RoundingMode::DOWN, "0", 1, "0.0" },
    { "0.00", "2.5", 9, RoundingMode::CEILING, "0", 1, "0.0" },
    { "0.00", "2.5", 9, RoundingMode::FLOOR, "0", 1, "0.0" },
    { "0.00", "2.5", 9, RoundingMode::HALF_UP, "0", 1, "0.0" },
    { "0.00", "2.5", 9, RoundingMode::HALF_DOWN, "0", 1, "0.0" },
    { "0.00", "2.5", 9, RoundingMode::HALF_EVEN, "0", 1, "0.0" },
    { "0.00", "0.000001", 2, RoundingMode::UP, "0", -4, "0" },
    { "0.00", "0.000001", 2, RoundingMode::DOWN, "0", -4, "0" },
    { "0.00", "0.000001", 2, RoundingMode::CEILING, "0", -4, "0" },
    { "0.00", "0.000001", 2, RoundingMode::FLOOR, "0", -4, "0" },
    { "0.00", "0.000001", 2, RoundingMode::HALF_UP, "0", -4, "0" },
    { "0.00", "0.000001", 2, RoundingMode::HALF_DOWN, "0", -4, "0" },
    { "0.00", "0.000001", 2, RoundingMode::HALF_EVEN, "0", -4, "0" },
    { "0.00", "0.000001", 9, RoundingMode::UP, "0", -4, "0" },
    { "0.00", "0.000001", 9, RoundingMode::DOWN, "0", -4, "0" },
    { "0.00", "0.000001", 9, RoundingMode::CEILING, "0", -4, "0" },
    { "0.00", "0.000001", 9, RoundingMode::FLOOR, "0", -4, "0" },
    { "0.00", "0.000001", 9, RoundingMode::HALF_UP, "0", -4, "0" },
    { "0.00", "0.000001", 9, RoundingMode::HALF_DOWN, "0", -4, "0" },
    { "0.00", "0.000001", 9, RoundingMode::HALF_EVEN, "0", -4, "0" },
    { "1", "-0.5", 2, RoundingMode::UP, "-2", 0, "-2" },
    { "1", "-0.5", 2, RoundingMode::DOWN, "-2", 0, "-2" },
    { "1", "-0.5", 2, RoundingMode::CEILING, "-2", 0, "-2" },
    { "1", "-0.5", 2, RoundingMode::FLOOR, "-2", 0, "-2" },
    { "1", "-0.5", 2, RoundingMode::HALF_UP, "-2", 0, "-2" },
    { "1", "-0.5", 2, RoundingMode::HALF_DOWN, "-2", 0, "-2" },
    { "1", "-0.5", 2, RoundingMode::HALF_EVEN, "-2", 0, "-2" },
    { "1", "-0.5", 9, RoundingMode::UP, "-2", 0, "-2" },
    { "1", "-0.5", 9, RoundingMode::DOWN, "-2", 0, "-2" },
    { "1", "-0.5", 9, RoundingMode::CEILING, "-2", 0, "-2" },
    { "1", "-0.5", 9, RoundingMode::FLOOR, "-2", 0, "-2" },
    { "1", "-0.5", 9, RoundingMode::HALF_UP, "-2", 0, "-2" },
    { "1", "-0.5", 9, RoundingMode::HALF_DOWN, "-2", 0, "-2" },
    { "1", "-0.5", 9, RoundingMode::HALF_EVEN, "-2", 0, "-2" },
    { "1", "100.00", 2, RoundingMode::UP, "1", 2, "0.01" },
    { "1", "100.00", 2, RoundingMode::DOWN, "1", 2, "0.01" },
    { "1", "100.00", 2, RoundingMode::CEILING, "1", 2, "0.01" },
    { "1", "100.00", 2, RoundingMode::FLOOR, "1", 2, "0.01" },
    { "1", "100.00", 2, RoundingMode::HALF_UP, "1", 2, "0.01" },
    { "1", "100.00", 2, RoundingMode::HALF_DOWN, "1", 2, "0.01" },
    { "1", "100.00", 2, RoundingMode::HALF_EVEN, "1", 2, "0.01" },
    { "1", "100.00", 9, RoundingMode::UP, "1", 2, "0.01" },
    { "1", "100.00", 9, RoundingMode::DOWN, "1", 2, "0.01" },
    { "1", "100.00", 9, RoundingMode::CEILING, "1", 2, "0.01" },
    { "1", "100.00", 9, RoundingMode::FLOOR, "1", 2, "0.01" },
    { "1", "100.00", 9, RoundingMode::HALF_UP, "1", 2, "0.01" },
    { "1", "100.00", 9, RoundingMode::HALF_DOWN, "1", 2, "0.01" },
    { "1", "100.00", 9, RoundingMode::HALF_EVEN, "1", 2, "0.01" },
    { "1", "10.01", 2, RoundingMode::UP, "10", 2, "0.10" },
    { "1", "10.01", 2, RoundingMode::DOWN, "99", 3, "0.099" },
    { "1", "10.01", 2, RoundingMode::CEILING, "10", 2, "0.10" },
    { "1", "10.01", 2, RoundingMode::FLOOR, "99", 3, "0.099" },
    { "1", "10.01", 2, RoundingMode::HALF_UP, "10", 2, "0.10" },
    { "1", "10.01", 2, RoundingMode::HALF_DOWN, "10", 2, "0.10" },
    { "1", "10.01", 2, RoundingMode::HALF_EVEN, "10", 2, "0.10" },
    { "1", "10.01", 9, RoundingMode::UP, "999001000", 10, "0.0999001000" },
    { "1", "10.01", 9, RoundingMode::DOWN, "999000999", 10, "0.0999000999" },
    { "1", "10.01", 9, RoundingMode::CEILING, "999001000", 10, "0.0999001000" },
    { "1", "10.01", 9, RoundingMode::FLOOR, "999000999", 10, "0.0999000999" },
    { "1", "10.01", 9, RoundingMode::HALF_UP, "999000999", 10, "0.0999000999" },
    { "1", "10.01", 9, RoundingMode::HALF_DOWN, "999000999", 10, "0.0999000999" },
    { "1", "10.01", 9, RoundingMode::HALF_EVEN, "999000999", 10, "0.0999000999" },
    { "-1", "1.5", 2, RoundingMode::UP, "-67", 2, "-0.67" },
    { "-1", "1.5", 2, RoundingMode::DOWN, "-66", 2, "-0.66" },
    { "-1", "1.5", 2, RoundingMode::CEILING, "-66", 2, "-0.66" },
    { "-1", "1.5", 2, RoundingMode::FLOOR, "-67", 2, "-0.67" },
    { "-1", "1.5", 2, RoundingMode::HALF_UP, "-67", 2, "-0.67" },
    { "-1", "1.5", 2, RoundingMode::HALF_DOWN, "-67", 2, "-0.67" },
    { "-1", "1.5", 2, RoundingMode::HALF_EVEN, "-67", 2, "-0.67" },
    { "-1", "1.5", 9, RoundingMode::UP, "-666666667", 9, "-0.666666667" },
    { "-1", "1.5", 9, RoundingMode::DOWN, "-666666666", 9, "-0.666666666" },
    { "-1", "1.5", 9, RoundingMode::CEILING, "-666666666", 9, "-0.666666666" },
    { "-1", "1.5", 9, RoundingMode::FLOOR, "-666666667", 9, "-0.666666667" },
    { "-1", "1.5", 9, RoundingMode::HALF_UP, "-666666667", 9, "-0.666666667" },
    { "-1", "1.5", 9, RoundingMode::HALF_DOWN, "-666666667", 9, "-0.666666667" },
    { "-1", "1.5", 9, RoundingMode::HALF_EVEN, "-666666667", 9, "-0.666666667" },
    { "-1", "2.675", 2, RoundingMode::UP, "-38", 2, "-0.38" },
    { "-1", "2.675", 2, RoundingMode::DOWN, "-37", 2, "-0.37" },
    { "-1", "2.675", 2, RoundingMode::CEILING, "-37", 2, "-0.37" },
    { "-1", "2.675", 2, RoundingMode::FLOOR, "-38", 2, "-0.38" },
    { "-1", "2.675", 2, RoundingMode::HALF_UP, "-37", 2, "-0.37" },
    { "-1", "2.675", 2, RoundingMode::HALF_DOWN, "-37", 2, "-0.37" },
    { "-1", "2.675", 2, RoundingMode::HALF_EVEN, "-37", 2, "-0.37" },
    { "-1", "2.675", 9, RoundingMode::UP, "-373831776", 9, "-0.373831776" },
    { "-1", "2.675", 9, RoundingMode::DOWN, "-373831775", 9, "-0.373831775" },
    { "-1", "2.675", 9, RoundingMode::CEILING, "-373831775", 9, "-0.373831775" },
    { "-1", "2.675", 9, RoundingMode::FLOOR, "-373831776", 9, "-0.373831776" },
    { "-1", "2.675", 9, RoundingMode::HALF_UP, "-373831776", 9, "-0.373831776" },
    { "-1", "2.675", 9, RoundingMode::HALF_DOWN, "-373831776", 9, "-0.373831776" },
    { "-1", "2.675", 9, RoundingMode::HALF_EVEN, "-373831776", 9, "-0.373831776" },
    { "-1", "-2", 2, RoundingMode::UP, "5", 1, "0.5" },
    { "-1", "-2", 2, RoundingMode::DOWN, "5", 1, "0.5" },
    { "-1", "-2", 2, RoundingMode::CEILING, "5", 1, "0.5" },
    { "-1", "-2", 2, RoundingMode::FLOOR, "5", 1, "0.5" },
    { "-1", "-2", 2, RoundingMode::HALF_UP, "5", 1, "0.5" },
    { "-1", "-2", 2, RoundingMode::HALF_DOWN, "5", 1, "0.5" },
    { "-1", "-2", 2, RoundingMode::HALF_EVEN, "5", 1, "0.5" },
    { "-1", "-2", 9, RoundingMode::UP, "5", 1, "0.5" },
    { "-1", "-2", 9, RoundingMode::DOWN, "5", 1, "0.5" },
    { "-1", "-2", 9, RoundingMode::CEILING, "5", 1, "0.5" },
    { "-1", "-2", 9, RoundingMode::FLOOR, "5", 1, "0.5" },
    { "-1", "-2", 9, RoundingMode::HALF_UP, "5", 1, "0.5" },
    { "-1", "-2", 9, RoundingMode::HALF_DOWN, "5", 1, "0.5" },
    { "-1", "-2", 9, RoundingMode::HALF_EVEN, "5", 1, "0.5" },
};

static const BigDecimalContextCase kAddContextCases[] = {
    { "0", "-0.1", 2, RoundingMode::UP, "-1", 1, "-0.1" },
    { "0", "-0.1", 2, RoundingMode::DOWN, "-1", 1, "-0.1" },
    { "0", "-0.1", 2, RoundingMode::CEILING, "-1", 1, "-0.1" },
    { "0", "-0.1", 2, RoundingMode::FLOOR, "-1", 1, "-0.1" },
    { "0", "-0.1", 2, RoundingMode::HALF_UP, "-1", 1, "-0.1" },
    { "0", "-0.1", 2, RoundingMode::HALF_DOWN, "-1", 1, "-0.1" },
    { "0", "-0.1", 2, RoundingMode::HALF_EVEN, "-1", 1, "-0.1" },
    { "0", "-0.1", 9, RoundingMode::UP, "-1", 1, "-0.1" },
    { "0", "-0.1", 9, RoundingMode::DOWN, "-1", 1, "-0.1" },
    { "0", "-0.1", 9, RoundingMode::CEILING, "-1", 1, "-0.1" },
    { "0", "-0.1", 9, RoundingMode::FLOOR, "-1", 1, "-0.1" },
    { "0", "-0.1", 9, RoundingMode::HALF_UP, "-1", 1, "-0.1" },
    { "0", "-0.1", 9, RoundingMode::HALF_DOWN, "-1", 1, "-0.1" },
    { "0", "-0.1", 9, RoundingMode::HALF_EVEN, "-1", 1, "-0.1" },
    { "0.00", "0.5", 2, RoundingMode::UP, "50", 2, "0.50" },
    { "0.00", "0.5", 2, RoundingMode::DOWN, "50", 2, "0.50" },
    { "0.00", "0.5", 2, RoundingMode::CEILING, "50", 2, "0.50" },
    { "0.00", "0.5", 2, RoundingMode::FLOOR, "50", 2, "0.50" },
    { "0.00", "0.5", 2, RoundingMode::HALF_UP, "50", 2, "0.50" },
    { "0.00", "0.5", 2, RoundingMode::HALF_DOWN, "50", 2, "0.50" },
    { "0.00", "0.5", 2, RoundingMode::HALF_EVEN, "50", 2, "0.50" },
    { "0.00", "0.5", 9, RoundingMode::UP, "50", 2, "0.50" },
    { "0.00", "0.5", 9, RoundingMode::DOWN, "50", 2, "0.50" },
    { "0.00", "0.5", 9, RoundingMode::CEILING, "50", 2, "0.50" },
    { "0.00", "0.5", 9, RoundingMode::FLOOR, "50", 2, "0.50" },
    { "0.00", "0.5", 9, RoundingMode::HALF_UP, "50", 2, "0.50" },
    { "0.00", "0.5", 9, RoundingMode::HALF_DOWN, "50", 2, "0.50" },
    { "0.00", "0.5", 9, RoundingMode::HALF_EVEN, "50", 2, "0.50" },
    { "0.00", "2.5", 2, RoundingMode::UP, "25", 1, "2.5" },
    { "0.00", "2.5", 2, RoundingMode::DOWN, "25", 1, "2.5" },
    { "0.00", "2.5", 2, RoundingMode::CEILING, "25", 1, "2.5" },
    { "0.00", "2.5", 2, RoundingMode::FLOOR, "25", 1, "2.5" },
    { "0.00", "2.5", 2, RoundingMode::HALF_UP, "25", 1, "2.5" },
    { "0.00", "2.5", 2, RoundingMode::HALF_DOWN, "25", 1, "2.5" },
    { "0.00", "2.5", 2, RoundingMode::HALF_EVEN, "25", 1, "2.5" },
    { "0.00", "2.5", 9, RoundingMode::UP, "250", 2, "2.50" },
    { "0.00", "2.5", 9, RoundingMode::DOWN, "250", 2, "2.50" },
    { "0.00", "2.5", 9, RoundingMode::CEILING, "250", 2, "2.50" },
    { "0.00", "2.5", 9, RoundingMode::FLOOR, "250", 2, "2.50" },
    { "0.00", "2.5", 9, RoundingMode::HALF_UP, "250", 2, "2.50" },
    { "0.00", "2.5", 9, RoundingMode::HALF_DOWN, "250", 2, "2.50" },
    { "0.00", "2.5", 9, RoundingMode::HALF_EVEN, "250", 2, "2.50" },
    { "0.00", "0.000001", 2, RoundingMode::UP, "1", 6, "0.000001" },
    { "0.00", "0.000001", 2, RoundingMode::DOWN, "1", 6, "0.000001" },
    { "0.00", "0.000001", 2, RoundingMode::CEILING, "1", 6, "0.000001" },
    { "0.00", "0.000001", 2, RoundingMode::FLOOR, "1", 6, "0.000001" },
    { "0.00", "0.000001", 2, RoundingMode::HALF_UP, "1", 6, "0.000001" },
    { "0.00", "0.000001", 2, RoundingMode::HALF_DOWN, "1", 6, "0.000001" },
    { "0.00", "0.000001", 2, RoundingMode::HALF_EVEN, "1", 6, "0.000001" },
    { "0.00", "0.000001", 9, RoundingMode::UP, "1", 6, "0.000001" },
    { "0.00", "0.000001", 9, RoundingMode::DOWN, "1", 6, "0.000001" },
    { "0.00", "0.000001", 9, RoundingMode::CEILING, "1", 6, "0.000001" },
    { "0.00", "0.000001", 9, RoundingMode::FLOOR, "1", 6, "0.000001" },
    { "0.00", "0.000001", 9, RoundingMode::HALF_UP, "1", 6, "0.000001" },
    { "0.00", "0.000001", 9, RoundingMode::HALF_DOWN, "1", 6, "0.000001" },
    { "0.00", "0.000001", 9, RoundingMode::HALF_EVEN, "1", 6, "0.000001" },
    { "1", "-0.5", 2, RoundingMode::UP, "5", 1, "0.5" },
    { "1", "-0.5", 2, RoundingMode::DOWN, "5", 1, "0.5" },
    { "1", "-0.5", 2, RoundingMode::CEILING, "5", 1, "0.5" },
    { "1", "-0.5", 2, RoundingMode::FLOOR, "5", 1, "0.5" },
    { "1", "-0.5", 2, RoundingMode::HALF_UP, "5", 1, "0.5" },
    { "1", "-0.5", 2, RoundingMode::HALF_DOWN, "5", 1, "0.5" },
    { "1", "-0.5", 2, RoundingMode::HALF_EVEN, "5", 1, "0.5" },
    { "1", "-0.5", 9, RoundingMode::UP, "5", 1, "0.5" },
    { "1", "-0.5", 9, RoundingMode::DOWN, "5", 1, "0.5" },
    { "1", "-0.5", 9, RoundingMode::CEILING, "5", 1, "0.5" },
    { "1", "-0.5", 9, RoundingMode::FLOOR, "5", 1, "0.5" },
    { "1", "-0.5", 9, RoundingMode::HALF_UP, "5", 1, "0.5" },
    { "1", "-0.5", 9, RoundingMode::HALF_DOWN, "5", 1, "0.5" },
    { "1", "-0.5", 9, RoundingMode::HALF_EVEN, "5", 1, "0.5" },
    { "1", "100.00", 2, RoundingMode::UP, "11", -1, "110" },
    { "1", "100.00", 2, RoundingMode::DOWN, "10", -1, "100" },
    { "1", "100.00", 2, RoundingMode::CEILING, "11", -1, "110" },
    { "1", "100.00", 2, RoundingMode::FLOOR, "10", -1, "100" },
    { "1", "100.00", 2, RoundingMode::HALF_UP, "10", -1, "100" },
    { "1", "100.00", 2, RoundingMode::HALF_DOWN, "10", -1, "100" },
    { "1", "100.00", 2, RoundingMode::HALF_EVEN, "10", -1, "100" },
    { "1", "100.00", 9, RoundingMode::UP, "10100", 2, "101.00" },
    { "1", "100.00", 9, RoundingMode::DOWN, "10100", 2, "101.00" },
    { "1", "100.00", 9, RoundingMode::CEILING, "10100", 2, "101.00" },
    { "1", "100.00", 9, RoundingMode::FLOOR, "10100", 2, "101.00" },
    { "1", "100.00", 9, RoundingMode::HALF_UP, "10100", 2, "101.00" },
    { "1", "100.00", 9, RoundingMode::HALF_DOWN, "10100", 2, "101.00" },
    { "1", "100.00", 9, RoundingMode::HALF_EVEN, "10100", 2, "101.00" },
    { "1", "10.01", 2, RoundingMode::UP, "12", 0, "12" },
    { "1", "10.01", 2, RoundingMode::DOWN, "11", 0, "11" },
    { "1", "10.01", 2, RoundingMode::CEILING, "12", 0, "12" },
    { "1", "10.01", 2, RoundingMode::FLOOR, "11", 0, "11" },
    { "1", "10.01", 2, RoundingMode::HALF_UP, "11", 0, "11" },
    { "1", "10.01", 2, RoundingMode::HALF_DOWN, "11", 0, "11" },
    { "1", "10.01", 2, RoundingMode::HALF_EVEN, "11", 0, "11" },
    { "1", "10.01", 9, RoundingMode::UP, "1101", 2, "11.01" },
    { "1", "10.01", 9, RoundingMode::DOWN, "1101", 2, "11.01" },
    { "1", "10.01", 9, RoundingMode::CEILING, "1101", 2, "11.01" },
    { "1", "10.01", 9, RoundingMode::FLOOR, "1101", 2, "11.01" },
    { "1", "10.01", 9, RoundingMode::HALF_UP, "1101", 2, "11.01" },
    { "1", "10.01", 9, RoundingMode::HALF_DOWN, "1101", 2, "11.01" },
    { "1", "10.01", 9, RoundingMode::HALF_EVEN, "1101", 2, "11.01" },
    { "-1", "1.5", 2, RoundingMode::UP, "5", 1, "0.5" },
    { "-1", "1.5", 2, RoundingMode::DOWN, "5", 1, "0.5" },
    { "-1", "1.5", 2, RoundingMode::CEILING, "5", 1, "0.5" },
    { "-1", "1.5", 2, RoundingMode::FLOOR, "5", 1, "0.5" },
    { "-1", "1.5", 2, RoundingMode::HALF_UP, "5", 1, "0.5" },
    { "-1", "1.5", 2, RoundingMode::HALF_DOWN, "5", 1, "0.5" },
    { "-1", "1.5", 2, RoundingMode::HALF_EVEN, "5", 1, "0.5" },
    { "-1", "1.5", 9, RoundingMode::UP, "5", 1, "0.5" },
    { "-1", "1.5", 9, RoundingMode::DOWN, "5", 1, "0.5" },
    { "-1", "1.5", 9, RoundingMode::CEILING, "5", 1, "0.5" },
    { "-1", "1.5", 9, RoundingMode::FLOOR, "5", 1, "0.5" },
    { "-1", "1.5", 9, RoundingMode::HALF_UP, "5", 1, "0.5" },
    { "-1", "1.5", 9, RoundingMode::HALF_DOWN, "5", 1, "0.5" },
    { "-1", "1.5", 9, RoundingMode::HALF_EVEN, "5", 1, "0.5" },
    { "-1", "2.675", 2, RoundingMode::UP, "17", 1, "1.7" },
    { "-1", "2.675", 2, RoundingMode::DOWN, "16", 1, "1.6" },
    { "-1", "2.675", 2, RoundingMode::CEILING, "17", 1, "1.7" },
    { "-1", "2.675", 2, RoundingMode::FLOOR, "16", 1, "1.6" },
    { "-1", "2.675", 2, RoundingMode::HALF_UP, "17", 1, "1.7" },
    { "-1", "2.675", 2, RoundingMode::HALF_DOWN, "17", 1, "1.7" },
    { "-1", "2.675", 2, RoundingMode::HALF_EVEN, "17", 1, "1.7" },
    { "-1", "2.675", 9, RoundingMode::UP, "1675", 3, "1.675" },
    { "-1", "2.675", 9, RoundingMode::DOWN, "1675", 3, "1.675" },
    { "-1", "2.675", 9, RoundingMode::CEILING, "1675", 3, "1.675" },
    { "-1", "2.675", 9, RoundingMode::FLOOR, "1675", 3, "1.675" },
    { "-1", "2.675", 9, RoundingMode::HALF_UP, "1675", 3, "1.675" },
    { "-1", "2.675", 9, RoundingMode::HALF_DOWN, "1675", 3, "1.675" },
    { "-1", "2.675", 9, RoundingMode::HALF_EVEN, "1675", 3, "1.675" },
    { "-1", "-2", 2, RoundingMode::UP, "-3", 0, "-3" },
    { "-1", "-2", 2, RoundingMode::DOWN, "-3", 0, "-3" },
    { "-1", "-2", 2, RoundingMode::CEILING, "-3", 0, "-3" },
    { "-1", "-2", 2, RoundingMode::FLOOR, "-3", 0, "-3" },
    { "-1", "-2", 2, RoundingMode::HALF_UP, "-3", 0, "-3" },
    { "-1", "-2", 2, RoundingMode::HALF_DOWN, "-3", 0, "-3" },
    { "-1", "-2", 2, RoundingMode::HALF_EVEN, "-3", 0, "-3" },
    { "-1", "-2", 9, RoundingMode::UP, "-3", 0, "-3" },
    { "-1", "-2", 9, RoundingMode::DOWN, "-3", 0, "-3" },
    { "-1", "-2", 9, RoundingMode::CEILING, "-3", 0, "-3" },
    { "-1", "-2", 9, RoundingMode::FLOOR, "-3", 0, "-3" },
    { "-1", "-2", 9, RoundingMode::HALF_UP, "-3", 0, "-3" },
    { "-1", "-2", 9, RoundingMode::HALF_DOWN, "-3", 0, "-3" },
    { "-1", "-2", 9, RoundingMode::HALF_EVEN, "-3", 0, "-3" },
};

static const BigDecimalContextCase kMultiplyContextCases[] = {
    { "0", "-0.1", 2, RoundingMode::UP, "0", 1, "0.0" },
    { "0", "-0.1", 2, RoundingMode::DOWN, "0", 1, "0.0" },
    { "0", "-0.1", 2, RoundingMode::CEILING, "0", 1, "0.0" },
    { "0", "-0.1", 2, RoundingMode::FLOOR, "0", 1, "0.0" },
    { "0", "-0.1", 2, RoundingMode::HALF_UP, "0", 1, "0.0" },
    { "0", "-0.1", 2, RoundingMode::HALF_DOWN, "0", 1, "0.0" },
    { "0", "-0.1", 2, RoundingMode::HALF_EVEN, "0", 1, "0.0" },
    { "0", "-0.1", 9, RoundingMode::UP, "0", 1, "0.0" },
    { "0", "-0.1", 9, RoundingMode::DOWN, "0", 1, "0.0" },
    { "0", "-0.1", 9, RoundingMode::CEILING, "0", 1, "0.0" },
    { "0", "-0.1", 9, RoundingMode::FLOOR, "0", 1, "0.0" },
    { "0", "-0.1", 9, RoundingMode::HALF_UP, "0", 1, "0.0" },
    { "0", "-0.1", 9, RoundingMode::HALF_DOWN, "0", 1, "0.0" },
    { "0", "-0.1", 9, RoundingMode::HALF_EVEN, "0", 1, "0.0" },
    { "0.00", "0.5", 2, RoundingMode::UP, "0", 3, "0.000" },
    { "0.00", "0.5", 2, RoundingMode::DOWN, "0", 3, "0.000" },
    { "0.00", "0.5", 2, RoundingMode::CEILING, "0", 3, "0.000" },
    { "0.00", "0.5", 2, RoundingMode::FLOOR, "0", 3, "0.000" },
    { "0.00", "0.5", 2, RoundingMode::HALF_UP, "0", 3, "0.000" },
    { "0.00", "0.5", 2, RoundingMode::HALF_DOWN, "0", 3, "0.000" },
    { "0.00", "0.5", 2, RoundingMode::HALF_EVEN, "0", 3, "0.000" },
    { "0.00", "0.5", 9, RoundingMode::UP, "0", 3, "0.000" },
    { "0.00", "0.5", 9, RoundingMode::DOWN, "0", 3, "0.000" },
    { "0.00", "0.5", 9, RoundingMode::CEILING, "0", 3, "0.000" },
    { "0.00", "0.5", 9, RoundingMode::FLOOR, "0", 3, "0.000" },
    { "0.00", "0.5", 9, RoundingMode::HALF_UP, "0", 3, "0.000" },
    { "0.00", "0.5", 9, RoundingMode::HALF_DOWN, "0", 3, "0.000" },
    { "0.00", "0.5", 9, RoundingMode::HALF_EVEN, "0", 3, "0.000" },
    { "0.00", "2.5", 2, RoundingMode::UP, "0", 3, "0.000" },
    { "0.00", "2.5", 2, RoundingMode::DOWN, "0", 3, "0.000" },
    { "0.00", "2.5", 2, RoundingMode::CEILING, "0", 3, "0.000" },
    { "0.00", "2.5", 2, RoundingMode::FLOOR, "0", 3, "0.000" },
    { "0.00", "2.5", 2, RoundingMode::HALF_UP, "0", 3, "0.000" },
    { "0.00", "2.5", 2, RoundingMode::HALF_DOWN, "0", 3, "0.000" },
    { "0.00", "2.5", 2, RoundingMode::HALF_EVEN, "0", 3, "0.000" },
    { "0.00", "2.5", 9, RoundingMode::UP, "0", 3, "0.000" },
    { "0.00", "2.5", 9, RoundingMode::DOWN, "0", 3, "0.000" },
    { "0.00", "2.5", 9, RoundingMode::CEILING, "0", 3, "0.000" },
    { "0.00", "2.5", 9, RoundingMode::FLOOR, "0", 3, "0.000" },
    { "0.00", "2.5", 9, RoundingMode::HALF_UP, "0", 3, "0.000" },
    { "0.00", "2.5", 9, RoundingMode::HALF_DOWN, "0", 3, "0.000" },
    { "0.00", "2.5", 9, RoundingMode::HALF_EVEN, "0", 3, "0.000" },
    { "0.00", "0.000001", 2, RoundingMode::UP, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 2, RoundingMode::DOWN, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 2, RoundingMode::CEILING, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 2, RoundingMode::FLOOR, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 2, RoundingMode::HALF_UP, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 2, RoundingMode::HALF_DOWN, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 2, RoundingMode::HALF_EVEN, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 9, RoundingMode::UP, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 9, RoundingMode::DOWN, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 9, RoundingMode::CEILING, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 9, RoundingMode::FLOOR, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 9, RoundingMode::HALF_UP, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 9, RoundingMode::HALF_DOWN, "0", 8, "0.00000000" },
    { "0.00", "0.000001", 9, RoundingMode::HALF_EVEN, "0", 8, "0.00000000" },
    { "1", "-0.5", 2, RoundingMode::UP, "-5", 1, "-0.5" },
    { "1", "-0.5", 2, RoundingMode::DOWN, "-5", 1, "-0.5" },
    { "1", "-0.5", 2, RoundingMode::CEILING, "-5", 1, "-0.5" },
    { "1", "-0.5", 2, RoundingMode::FLOOR, "-5", 1, "-0.5" },
    { "1", "-0.5", 2, RoundingMode::HALF_UP, "-5", 1, "-0.5" },
    { "1", "-0.5", 2, RoundingMode::HALF_DOWN, "-5", 1, "-0.5" },
    { "1", "-0.5", 2, RoundingMode::HALF_EVEN, "-5", 1, "-0.5" },
    { "1", "-0.5", 9, RoundingMode::UP, "-5", 1, "-0.5" },
    { "1", "-0.5", 9, RoundingMode::DOWN, "-5", 1, "-0.5" },
    { "1", "-0.5", 9, RoundingMode::CEILING, "-5", 1, "-0.5" },
    { "1", "-0.5", 9, RoundingMode::FLOOR, "-5", 1, "-0.5" },
    { "1", "-0.5", 9, RoundingMode::HALF_UP, "-5", 1, "-0.5" },
    { "1", "-0.5", 9, RoundingMode::HALF_DOWN, "-5", 1, "-0.5" },
    { "1", "-0.5", 9, RoundingMode::HALF_EVEN, "-5", 1, "-0.5" },
    { "1", "100.00", 2, RoundingMode::UP, "10", -1, "100" },
    { "1", "100.00", 2, RoundingMode::DOWN, "10", -1, "100" },
    { "1", "100.00", 2, RoundingMode::CEILING, "10", -1, "100" },
    { "1", "100.00", 2, RoundingMode::FLOOR, "10", -1, "100" },
    { "1", "100.00", 2, RoundingMode::HALF_UP, "10", -1, "100" },
    { "1", "100.00", 2, RoundingMode::HALF_DOWN, "10", -1, "100" },
    { "1", "100.00", 2, RoundingMode::HALF_EVEN, "10", -1, "100" },
    { "1", "100.00", 9, RoundingMode::UP, "10000", 2, "100.00" },
    { "1", "100.00", 9, RoundingMode::DOWN, "10000", 2, "100.00" },
    { "1", "100.00", 9, RoundingMode::CEILING, "10000", 2, "100.00" },
    { "1", "100.00", 9, RoundingMode::FLOOR, "10000", 2, "100.00" },
    { "1", "100.00", 9, RoundingMode::HALF_UP, "10000", 2, "100.00" },
    { "1", "100.00", 9, RoundingMode::HALF_DOWN, "10000", 2, "100.00" },
    { "1", "100.00", 9, RoundingMode::HALF_EVEN, "10000", 2, "100.00" },
    { "1", "10.01", 2, RoundingMode::UP, "11", 0, "11" },
    { "1", "10.01", 2, RoundingMode::DOWN, "10", 0, "10" },
    { "1", "10.01", 2, RoundingMode::CEILING, "11", 0, "11" },
    { "1", "10.01", 2, RoundingMode::FLOOR, "10", 0, "10" },
    { "1", "10.01", 2, RoundingMode::HALF_UP, "10", 0, "10" },
    { "1", "10.01", 2, RoundingMode::HALF_DOWN, "10", 0, "10" },
    { "1", "10.01", 2, RoundingMode::HALF_EVEN, "10", 0, "10" },
    { "1", "10.01", 9, RoundingMode::UP, "1001", 2, "10.01" },
    { "1", "10.01", 9, RoundingMode::DOWN, "1001", 2, "10.01" },
    { "1", "10.01", 9, RoundingMode::CEILING, "1001", 2, "10.01" },
    { "1", "10.01", 9, RoundingMode::FLOOR, "1001", 2, "10.01" },
    { "1", "10.01", 9, RoundingMode::HALF_UP, "1001", 2, "10.01" },
    { "1", "10.01", 9, RoundingMode::HALF_DOWN, "1001", 2, "10.01" },
    { "1", "10.01", 9, RoundingMode::HALF_EVEN, "1001", 2, "10.01" },
    { "-1", "1.5", 2, RoundingMode::UP, "-15", 1, "-1.5" },
    { "-1", "1.5", 2, RoundingMode::DOWN, "-15", 1, "-1.5" },
    { "-1", "1.5", 2, RoundingMode::CEILING, "-15", 1, "-1.5" },
    { "-1", "1.5", 2, RoundingMode::FLOOR, "-15", 1, "-1.5" },
    { "-1", "1.5", 2, RoundingMode::HALF_UP, "-15", 1, "-1.5" },
    { "-1", "1.5", 2, RoundingMode::HALF_DOWN, "-15", 1, "-1.5" },
    { "-1", "1.5", 2, RoundingMode::HALF_EVEN, "-15", 1, "-1.5" },
    { "-1", "1.5", 9, RoundingMode::UP, "-15", 1, "-1.5" },
    { "-1", "1.5", 9, RoundingMode::DOWN, "-15", 1, "-1.5" },
    { "-1", "1.5", 9, RoundingMode::CEILING, "-15", 1, "-1.5" },
    { "-1", "1.5", 9, RoundingMode::FLOOR, "-15", 1, "-1.5" },
    { "-1", "1.5", 9, RoundingMode::HALF_UP, "-15", 1, "-1.5" },
    { "-1", "1.5", 9, RoundingMode::HALF_DOWN, "-15", 1, "-1.5" },
    { "-1", "1.5", 9, RoundingMode::HALF_EVEN, "-15", 1, "-1.5" },
    { "-1", "2.675", 2, RoundingMode::UP, "-27", 1, "-2.7" },
    { "-1", "2.675", 2, RoundingMode::DOWN, "-26", 1, "-2.6" },
    { "-1", "2.675", 2, RoundingMode::CEILING, "-26", 1, "-2.6" },
    { "-1", "2.675", 2, RoundingMode::FLOOR, "-27", 1, "-2.7" },
    { "-1", "2.675", 2, RoundingMode::HALF_UP, "-27", 1, "-2.7" },
    { "-1", "2.675", 2, RoundingMode::HALF_DOWN, "-27", 1, "-2.7" },
    { "-1", "2.675", 2, RoundingMode::HALF_EVEN, "-27", 1, "-2.7" },
    { "-1", "2.675", 9, RoundingMode::UP, "-2675", 3, "-2.675" },
    { "-1", "2.675", 9, RoundingMode::DOWN, "-2675", 3, "-2.675" },
    { "-1", "2.675", 9, RoundingMode::CEILING, "-2675", 3, "-2.675" },
    { "-1", "2.675", 9, RoundingMode::FLOOR, "-2675", 3, "-2.675" },
    { "-1", "2.675", 9, RoundingMode::HALF_UP, "-2675", 3, "-2.675" },
    { "-1", "2.675", 9, RoundingMode::HALF_DOWN, "-2675", 3, "-2.675" },
    { "-1", "2.675", 9, RoundingMode::HALF_EVEN, "-2675", 3, "-2.675" },
    { "-1", "-2", 2, RoundingMode::UP, "2", 0, "2" },
    { "-1", "-2", 2, RoundingMode::DOWN, "2", 0, "2" },
    { "-1", "-2", 2, RoundingMode::CEILING, "2", 0, "2" },
    { "-1", "-2", 2, RoundingMode::FLOOR, "2", 0, "2" },
    { "-1", "-2", 2, RoundingMode::HALF_UP, "2", 0, "2" },
    { "-1", "-2", 2, RoundingMode::HALF_DOWN, "2", 0, "2" },
    { "-1", "-2", 2, RoundingMode::HALF_EVEN, "2", 0, "2" },
    { "-1", "-2", 9, RoundingMode::UP, "2", 0, "2" },
    { "-1", "-2", 9, RoundingMode::DOWN, "2", 0, "2" },
    { "-1", "-2", 9, RoundingMode::CEILING, "2", 0, "2" },
    { "-1", "-2", 9, RoundingMode::FLOOR, "2", 0, "2" },
    { "-1", "-2", 9, RoundingMode::HALF_UP, "2", 0, "2" },
    { "-1", "-2", 9, RoundingMode::HALF_DOWN, "2", 0, "2" },
    { "-1", "-2", 9, RoundingMode::HALF_EVEN, "2", 0, "2" },
};

static const BigDecimalRoundCase kSetScaleCases[] = {
    { "0.00", 0, RoundingMode::UP, "0", 0, "0" },
    { "0.00", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "0.00", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "0.00", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "0.00", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "0.00", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "0.00", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "0.00", 1, RoundingMode::UP, "0", 1, "0.0" },
    { "0.00", 1, RoundingMode::DOWN, "0", 1, "0.0" },
    { "0.00", 1, RoundingMode::CEILING, "0", 1, "0.0" },
    { "0.00", 1, RoundingMode::FLOOR, "0", 1, "0.0" },
    { "0.00", 1, RoundingMode::HALF_UP, "0", 1, "0.0" },
    { "0.00", 1, RoundingMode::HALF_DOWN, "0", 1, "0.0" },
    { "0.00", 1, RoundingMode::HALF_EVEN, "0", 1, "0.0" },
    { "1.0", 0, RoundingMode::UP, "1", 0, "1" },
    { "1.0", 0, RoundingMode::DOWN, "1", 0, "1" },
    { "1.0", 0, RoundingMode::CEILING, "1", 0, "1" },
    { "1.0", 0, RoundingMode::FLOOR, "1", 0, "1" },
    { "1.0", 0, RoundingMode::HALF_UP, "1", 0, "1" },
    { "1.0", 0, RoundingMode::HALF_DOWN, "1", 0, "1" },
    { "1.0", 0, RoundingMode::HALF_EVEN, "1", 0, "1" },
    { "-1.00", 0, RoundingMode::UP, "-1", 0, "-1" },
    { "-1.00", 0, RoundingMode::DOWN, "-1", 0, "-1" },
    { "-1.00", 0, RoundingMode::CEILING, "-1", 0, "-1" },
    { "-1.00", 0, RoundingMode::FLOOR, "-1", 0, "-1" },
    { "-1.00", 0, RoundingMode::HALF_UP, "-1", 0, "-1" },
    { "-1.00", 0, RoundingMode::HALF_DOWN, "-1", 0, "-1" },
    { "-1.00", 0, RoundingMode::HALF_EVEN, "-1", 0, "-1" },
    { "-1.00", 1, RoundingMode::UP, "-10", 1, "-1.0" },
    { "-1.00", 1, RoundingMode::DOWN, "-10", 1, "-1.0" },
    { "-1.00", 1, RoundingMode::CEILING, "-10", 1, "-1.0" },
    { "-1.00", 1, RoundingMode::FLOOR, "-10", 1, "-1.0" },
    { "-1.00", 1, RoundingMode::HALF_UP, "-10", 1, "-1.0" },
    { "-1.00", 1, RoundingMode::HALF_DOWN, "-10", 1, "-1.0" },
    { "-1.00", 1, RoundingMode::HALF_EVEN, "-10", 1, "-1.0" },
    { "0.1", 0, RoundingMode::UP, "1", 0, "1" },
    { "0.1", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "0.1", 0, RoundingMode::CEILING, "1", 0, "1" },
    { "0.1", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "0.1", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "0.1", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "0.1", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "-0.1", 0, RoundingMode::UP, "-1", 0, "-1" },
    { "-0.1", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "-0.1", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "-0.1", 0, RoundingMode::FLOOR, "-1", 0, "-1" },
    { "-0.1", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "-0.1", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "-0.1", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "0.5", 0, RoundingMode::UP, "1", 0, "1" },
    { "0.5", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "0.5", 0, RoundingMode::CEILING, "1", 0, "1" },
    { "0.5", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "0.5", 0, RoundingMode::HALF_UP, "1", 0, "1" },
    { "0.5", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "0.5", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "-0.5", 0, RoundingMode::UP, "-1", 0, "-1" },
    { "-0.5", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "-0.5", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "-0.5", 0, RoundingMode::FLOOR, "-1", 0, "-1" },
    { "-0.5", 0, RoundingMode::HALF_UP, "-1", 0, "-1" },
    { "-0.5", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "-0.5", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "1.5", 0, RoundingMode::UP, "2", 0, "2" },
    { "1.5", 0, RoundingMode::DOWN, "1", 0, "1" },
    { "1.5", 0, RoundingMode::CEILING, "2", 0, "2" },
    { "1.5", 0, RoundingMode::FLOOR, "1", 0, "1" },
    { "1.5", 0, RoundingMode::HALF_UP, "2", 0, "2" },
    { "1.5", 0, RoundingMode::HALF_DOWN, "1", 0, "1" },
    { "1.5", 0, RoundingMode::HALF_EVEN, "2", 0, "2" },
    { "-1.5", 0, RoundingMode::UP, "-2", 0, "-2" },
    { "-1.5", 0, RoundingMode::DOWN, "-1", 0, "-1" },
    { "-1.5", 0, RoundingMode::CEILING, "-1", 0, "-1" },
    { "-1.5", 0, RoundingMode::FLOOR, "-2", 0, "-2" },
    { "-1.5", 0, RoundingMode::HALF_UP, "-2", 0, "-2" },
    { "-1.5", 0, RoundingMode::HALF_DOWN, "-1", 0, "-1" },
    { "-1.5", 0, RoundingMode::HALF_EVEN, "-2", 0, "-2" },
    { "2.5", 0, RoundingMode::UP, "3", 0, "3" },
    { "2.5", 0, RoundingMode::DOWN, "2", 0, "2" },
    { "2.5", 0, RoundingMode::CEILING, "3", 0, "3" },
    { "2.5", 0, RoundingMode::FLOOR, "2", 0, "2" },
    { "2.5", 0, RoundingMode::HALF_UP, "3", 0, "3" },
    { "2.5", 0, RoundingMode::HALF_DOWN, "2", 0, "2" },
    { "2.5", 0, RoundingMode::HALF_EVEN, "2", 0, "2" },
    { "-2.5", 0, RoundingMode::UP, "-3", 0, "-3" },
    { "-2.5", 0, RoundingMode::DOWN, "-2", 0, "-2" },
    { "-2.5", 0, RoundingMode::CEILING, "-2", 0, "-2" },
    { "-2.5", 0, RoundingMode::FLOOR, "-3", 0, "-3" },
    { "-2.5", 0, RoundingMode::HALF_UP, "-3", 0, "-3" },
    { "-2.5", 0, RoundingMode::HALF_DOWN, "-2", 0, "-2" },
    { "-2.5", 0, RoundingMode::HALF_EVEN, "-2", 0, "-2" },
    { "3.14159", 0, RoundingMode::UP, "4", 0, "4" },
    { "3.14159", 0, RoundingMode::DOWN, "3", 0, "3" },
    { "3.14159", 0, RoundingMode::CEILING, "4", 0, "4" },
    { "3.14159", 0, RoundingMode::FLOOR, "3", 0, "3" },
    { "3.14159", 0, RoundingMode::HALF_UP, "3", 0, "3" },
    { "3.14159", 0, RoundingMode::HALF_DOWN, "3", 0, "3" },
    { "3.14159", 0, RoundingMode::HALF_EVEN, "3", 0, "3" },
    { "3.14159", 1, RoundingMode::UP, "32", 1, "3.2" },
    { "3.14159", 1, RoundingMode::DOWN, "31", 1, "3.1" },
    { "3.14159", 1, RoundingMode::CEILING, "32", 1, "3.2" },
    { "3.14159", 1, RoundingMode::FLOOR, "31", 1, "3.1" },
    { "3.14159", 1, RoundingMode::HALF_UP, "31", 1, "3.1" },
    { "3.14159", 1, RoundingMode::HALF_DOWN, "31", 1, "3.1" },
    { "3.14159", 1, RoundingMode::HALF_EVEN, "31", 1, "3.1" },
    { "3.14159", 2, RoundingMode::UP, "315", 2, "3.15" },
    { "3.14159", 2, RoundingMode::DOWN, "314", 2, "3.14" },
    { "3.14159", 2, RoundingMode::CEILING, "315", 2, "3.15" },
    { "3.14159", 2, RoundingMode::FLOOR, "314", 2, "3.14" },
    { "3.14159", 2, RoundingMode::HALF_UP, "314", 2, "3.14" },
    { "3.14159", 2, RoundingMode::HALF_DOWN, "314", 2, "3.14" },
    { "3.14159", 2, RoundingMode::HALF_EVEN, "314", 2, "3.14" },
    { "-3.14159", 0, RoundingMode::UP, "-4", 0, "-4" },
    { "-3.14159", 0, RoundingMode::DOWN, "-3", 0, "-3" },
    { "-3.14159", 0, RoundingMode::CEILING, "-3", 0, "-3" },
    { "-3.14159", 0, RoundingMode::FLOOR, "-4", 0, "-4" },
    { "-3.14159", 0, RoundingMode::HALF_UP, "-3", 0, "-3" },
    { "-3.14159", 0, RoundingMode::HALF_DOWN, "-3", 0, "-3" },
    { "-3.14159", 0, RoundingMode::HALF_EVEN, "-3", 0, "-3" },
    { "-3.14159", 1, RoundingMode::UP, "-32", 1, "-3.2" },
    { "-3.14159", 1, RoundingMode::DOWN, "-31", 1, "-3.1" },
    { "-3.14159", 1, RoundingMode::CEILING, "-31", 1, "-3.1" },
    { "-3.14159", 1, RoundingMode::FLOOR, "-32", 1, "-3.2" },
    { "-3.14159", 1, RoundingMode::HALF_UP, "-31", 1, "-3.1" },
    { "-3.14159", 1, RoundingMode::HALF_DOWN, "-31", 1, "-3.1" },
    { "-3.14159", 1, RoundingMode::HALF_EVEN, "-31", 1, "-3.1" },
    { "-3.14159", 2, RoundingMode::UP, "-315", 2, "-3.15" },
    { "-3.14159", 2, RoundingMode::DOWN, "-314", 2, "-3.14" },
    { "-3.14159", 2, RoundingMode::CEILING, "-314", 2, "-3.14" },
    { "-3.14159", 2, RoundingMode::FLOOR, "-315", 2, "-3.15" },
    { "-3.14159", 2, RoundingMode::HALF_UP, "-314", 2, "-3.14" },
    { "-3.14159", 2, RoundingMode::HALF_DOWN, "-314", 2, "-3.14" },
    { "-3.14159", 2, RoundingMode::HALF_EVEN, "-314", 2, "-3.14" },
    { "100.00", 0, RoundingMode::UP, "100", 0, "100" },
    { "100.00", 0, RoundingMode::DOWN, "100", 0, "100" },
    { "100.00", 0, RoundingMode::CEILING, "100", 0, "100" },
    { "100.00", 0, RoundingMode::FLOOR, "100", 0, "100" },
    { "100.00", 0, RoundingMode::HALF_UP, "100", 0, "100" },
    { "100.00", 0, RoundingMode::HALF_DOWN, "100", 0, "100" },
    { "100.00", 0, RoundingMode::HALF_EVEN, "100", 0, "100" },
    { "100.00", 1, RoundingMode::UP, "1000", 1, "100.0" },
    { "100.00", 1, RoundingMode::DOWN, "1000", 1, "100.0" },
    { "100.00", 1, RoundingMode::CEILING, "1000", 1, "100.0" },
    { "100.00", 1, RoundingMode::FLOOR, "1000", 1, "100.0" },
    { "100.00", 1, RoundingMode::HALF_UP, "1000", 1, "100.0" },
    { "100.00", 1, RoundingMode::HALF_DOWN, "1000", 1, "100.0" },
    { "100.00", 1, RoundingMode::HALF_EVEN, "1000", 1, "100.0" },
    { "0.000001", 0, RoundingMode::UP, "1", 0, "1" },
    { "0.000001", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "0.000001", 0, RoundingMode::CEILING, "1", 0, "1" },
    { "0.000001", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "0.000001", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "0.000001", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "0.000001", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "0.000001", 1, RoundingMode::UP, "1", 1, "0.1" },
    { "0.000001", 1, RoundingMode::DOWN, "0", 1, "0.0" },
    { "0.000001", 1, RoundingMode::CEILING, "1", 1, "0.1" },
    { "0.000001", 1, RoundingMode::FLOOR, "0", 1, "0.0" },
    { "0.000001", 1, RoundingMode::HALF_UP, "0", 1, "0.0" },
    { "0.000001", 1, RoundingMode::HALF_DOWN, "0", 1, "0.0" },
    { "0.000001", 1, RoundingMode::HALF_EVEN, "0", 1, "0.0" },
    { "0.000001", 2, RoundingMode::UP, "1", 2, "0.01" },
    { "0.000001", 2, RoundingMode::DOWN, "0", 2, "0.00" },
    { "0.000001", 2, RoundingMode::CEILING, "1", 2, "0.01" },
    { "0.000001", 2, RoundingMode::FLOOR, "0", 2, "0.00" },
    { "0.000001", 2, RoundingMode::HALF_UP, "0", 2, "0.00" },
    { "0.000001", 2, RoundingMode::HALF_DOWN, "0", 2, "0.00" },
    { "0.000001", 2, RoundingMode::HALF_EVEN, "0", 2, "0.00" },
    { "0.000001", 5, RoundingMode::UP, "1", 5, "0.00001" },
    { "0.000001", 5, RoundingMode::DOWN, "0", 5, "0.00000" },
    { "0.000001", 5, RoundingMode::CEILING, "1", 5, "0.00001" },
    { "0.000001", 5, RoundingMode::FLOOR, "0", 5, "0.00000" },
    { "0.000001", 5, RoundingMode::HALF_UP, "0", 5, "0.00000" },
    { "0.000001", 5, RoundingMode::HALF_DOWN, "0", 5, "0.00000" },
    { "0.000001", 5, RoundingMode::HALF_EVEN, "0", 5, "0.00000" },
    { "-0.000001", 0, RoundingMode::UP, "-1", 0, "-1" },
    { "-0.000001", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "-0.000001", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "-0.000001", 0, RoundingMode::FLOOR, "-1", 0, "-1" },
    { "-0.000001", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "-0.000001", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "-0.000001", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "-0.000001", 1, RoundingMode::UP, "-1", 1, "-0.1" },
    { "-0.000001", 1, RoundingMode::DOWN, "0", 1, "0.0" },
    { "-0.000001", 1, RoundingMode::CEILING, "0", 1, "0.0" },
    { "-0.000001", 1, RoundingMode::FLOOR, "-1", 1, "-0.1" },
    { "-0.000001", 1, RoundingMode::HALF_UP, "0", 1, "0.0" },
    { "-0.000001", 1, RoundingMode::HALF_DOWN, "0", 1, "0.0" },
    { "-0.000001", 1, RoundingMode::HALF_EVEN, "0", 1, "0.0" },
    { "-0.000001", 2, RoundingMode::UP, "-1", 2, "-0.01" },
    { "-0.000001", 2, RoundingMode::DOWN, "0", 2, "0.00" },
    { "-0.000001", 2, RoundingMode::CEILING, "0", 2, "0.00" },
    { "-0.000001", 2, RoundingMode::FLOOR, "-1", 2, "-0.01" },
    { "-0.000001", 2, RoundingMode::HALF_UP, "0", 2, "0.00" },
    { "-0.000001", 2, RoundingMode::HALF_DOWN, "0", 2, "0.00" },
    { "-0.000001", 2, RoundingMode::HALF_EVEN, "0", 2, "0.00" },
    { "-0.000001", 5, RoundingMode::UP, "-1", 5, "-0.00001" },
    { "-0.000001", 5, RoundingMode::DOWN, "0", 5, "0.00000" },
    { "-0.000001", 5, RoundingMode::CEILING, "0", 5, "0.00000" },
    { "-0.000001", 5, RoundingMode::FLOOR, "-1", 5, "-0.00001" },
    { "-0.000001", 5, RoundingMode::HALF_UP, "0", 5, "0.00000" },
    { "-0.000001", 5, RoundingMode::HALF_DOWN, "0", 5, "0.00000" },
    { "-0.000001", 5, RoundingMode::HALF_EVEN, "0", 5, "0.00000" },
    { "-1E-5", 0, RoundingMode::UP, "-1", 0, "-1" },
    { "-1E-5", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "-1E-5", 0, RoundingMode::CEILING, "0", 0, "0" },
    { "-1E-5", 0, RoundingMode::FLOOR, "-1", 0, "-1" },
    { "-1E-5", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "-1E-5", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "-1E-5", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "-1E-5", 1, RoundingMode::UP, "-1", 1, "-0.1" },
    { "-1E-5", 1, RoundingMode::DOWN, "0", 1, "0.0" },
    { "-1E-5", 1, RoundingMode::CEILING, "0", 1, "0.0" },
    { "-1E-5", 1, RoundingMode::FLOOR, "-1", 1, "-0.1" },
    { "-1E-5", 1, RoundingMode::HALF_UP, "0", 1, "0.0" },
    { "-1E-5", 1, RoundingMode::HALF_DOWN, "0", 1, "0.0" },
    { "-1E-5", 1, RoundingMode::HALF_EVEN, "0", 1, "0.0" },
    { "-1E-5", 2, RoundingMode::UP, "-1", 2, "-0.01" },
    { "-1E-5", 2, RoundingMode::DOWN, "0", 2, "0.00" },
    { "-1E-5", 2, RoundingMode::CEILING, "0", 2, "0.00" },
    { "-1E-5", 2, RoundingMode::FLOOR, "-1", 2, "-0.01" },
    { "-1E-5", 2, RoundingMode::HALF_UP, "0", 2, "0.00" },
    { "-1E-5", 2, RoundingMode::HALF_DOWN, "0", 2, "0.00" },
    { "-1E-5", 2, RoundingMode::HALF_EVEN, "0", 2, "0.00" },
    { "2.675", 0, RoundingMode::UP, "3", 0, "3" },
    { "2.675", 0, RoundingMode::DOWN, "2", 0, "2" },
    { "2.675", 0, RoundingMode::CEILING, "3", 0, "3" },
    { "2.675", 0, RoundingMode::FLOOR, "2", 0, "2" },
    { "2.675", 0, RoundingMode::HALF_UP, "3", 0, "3" },
    { "2.675", 0, RoundingMode::HALF_DOWN, "3", 0, "3" },
    { "2.675", 0, RoundingMode::HALF_EVEN, "3", 0, "3" },
    { "2.675", 1, RoundingMode::UP, "27", 1, "2.7" },
    { "2.675", 1, RoundingMode::DOWN, "26", 1, "2.6" },
    { "2.675", 1, RoundingMode::CEILING, "27", 1, "2.7" },
    { "2.675", 1, RoundingMode::FLOOR, "26", 1, "2.6" },
    { "2.675", 1, RoundingMode::HALF_UP, "27", 1, "2.7" },
    { "2.675", 1, RoundingMode::HALF_DOWN, "27", 1, "2.7" },
    { "2.675", 1, RoundingMode::HALF_EVEN, "27", 1, "2.7" },
    { "2.675", 2, RoundingMode::UP, "268", 2, "2.68" },
    { "2.675", 2, RoundingMode::DOWN, "267", 2, "2.67" },
    { "2.675", 2, RoundingMode::CEILING, "268", 2, "2.68" },
    { "2.675", 2, RoundingMode::FLOOR, "267", 2, "2.67" },
    { "2.675", 2, RoundingMode::HALF_UP, "268", 2, "2.68" },
    { "2.675", 2, RoundingMode::HALF_DOWN, "267", 2, "2.67" },
    { "2.675", 2, RoundingMode::HALF_EVEN, "268", 2, "2.68" },
    { "-2.675", 0, RoundingMode::UP, "-3", 0, "-3" },
    { "-2.675", 0, RoundingMode::DOWN, "-2", 0, "-2" },
    { "-2.675", 0, RoundingMode::CEILING, "-2", 0, "-2" },
    { "-2.675", 0, RoundingMode::FLOOR, "-3", 0, "-3" },
    { "-2.675", 0, RoundingMode::HALF_UP, "-3", 0, "-3" },
    { "-2.675", 0, RoundingMode::HALF_DOWN, "-3", 0, "-3" },
    { "-2.675", 0, RoundingMode::HALF_EVEN, "-3", 0, "-3" },
    { "-2.675", 1, RoundingMode::UP, "-27", 1, "-2.7" },
    { "-2.675", 1, RoundingMode::DOWN, "-26", 1, "-2.6" },
    { "-2.675", 1, RoundingMode::CEILING, "-26", 1, "-2.6" },
    { "-2.675", 1, RoundingMode::FLOOR, "-27", 1, "-2.7" },
    { "-2.675", 1, RoundingMode::HALF_UP, "-27", 1, "-2.7" },
    { "-2.675", 1, RoundingMode::HALF_DOWN, "-27", 1, "-2.7" },
    { "-2.675", 1, RoundingMode::HALF_EVEN, "-27", 1, "-2.7" },
    { "-2.675", 2, RoundingMode::UP, "-268", 2, "-2.68" },
    { "-2.675", 2, RoundingMode::DOWN, "-267", 2, "-2.67" },
    { "-2.675", 2, RoundingMode::CEILING, "-267", 2, "-2.67" },
    { "-2.675", 2, RoundingMode::FLOOR, "-268", 2, "-2.68" },
    { "-2.675", 2, RoundingMode::HALF_UP, "-268", 2, "-2.68" },
    { "-2.675", 2, RoundingMode::HALF_DOWN, "-267", 2, "-2.67" },
    { "-2.675", 2, RoundingMode::HALF_EVEN, "-268", 2, "-2.68" },
    { "12345678901234567890.12345", 0, RoundingMode::UP, "12345678901234567891", 0, "12345678901234567891" },
    { "12345678901234567890.12345", 0, RoundingMode::DOWN, "12345678901234567890", 0, "12345678901234567890" },
    { "12345678901234567890.12345", 0, RoundingMode::CEILING, "12345678901234567891", 0, "12345678901234567891" },
    { "12345678901234567890.12345", 0, RoundingMode::FLOOR, "12345678901234567890", 0, "12345678901234567890" },
    { "12345678901234567890.12345", 0, RoundingMode::HALF_UP, "12345678901234567890", 0, "12345678901234567890" },
    { "12345678901234567890.12345", 0, RoundingMode::HALF_DOWN, "12345678901234567890", 0, "12345678901234567890" },
    { "12345678901234567890.12345", 0, RoundingMode::HALF_EVEN, "12345678901234567890", 0, "12345678901234567890" },
    { "12345678901234567890.12345", 1, RoundingMode::UP, "123456789012345678902", 1, "12345678901234567890.2" },
    { "12345678901234567890.12345", 1, RoundingMode::DOWN, "123456789012345678901", 1, "12345678901234567890.1" },
    { "12345678901234567890.12345", 1, RoundingMode::CEILING, "123456789012345678902", 1, "12345678901234567890.2" },
    { "12345678901234567890.12345", 1, RoundingMode::FLOOR, "123456789012345678901", 1, "12345678901234567890.1" },
    { "12345678901234567890.12345", 1, RoundingMode::HALF_UP, "123456789012345678901", 1, "12345678901234567890.1" },
    { "12345678901234567890.12345", 1, RoundingMode::HALF_DOWN, "123456789012345678901", 1, "12345678901234567890.1" },
    { "12345678901234567890.12345", 1, RoundingMode::HALF_EVEN, "123456789012345678901", 1, "12345678901234567890.1" },
    { "12345678901234567890.12345", 2, RoundingMode::UP, "1234567890123456789013", 2, "12345678901234567890.13" },
    { "12345678901234567890.12345", 2, RoundingMode::DOWN, "1234567890123456789012", 2, "12345678901234567890.12" },
    { "12345678901234567890.12345", 2, RoundingMode::CEILING, "1234567890123456789013", 2, "12345678901234567890.13" },
    { "12345678901234567890.12345", 2, RoundingMode::FLOOR, "1234567890123456789012", 2, "12345678901234567890.12" },
    { "12345678901234567890.12345", 2, RoundingMode::HALF_UP, "1234567890123456789012", 2, "12345678901234567890.12" },
    { "12345678901234567890.12345", 2, RoundingMode::HALF_DOWN, "1234567890123456789012", 2, "12345678901234567890.12" },
    { "12345678901234567890.12345", 2, RoundingMode::HALF_EVEN, "1234567890123456789012", 2, "12345678901234567890.12" },
    { "-99999999999999999999.99999", 0, RoundingMode::UP, "-100000000000000000000", 0, "-100000000000000000000" },
    { "-99999999999999999999.99999", 0, RoundingMode::DOWN, "-99999999999999999999", 0, "-99999999999999999999" },
    { "-99999999999999999999.99999", 0, RoundingMode::CEILING, "-99999999999999999999", 0, "-99999999999999999999" },
    { "-99999999999999999999.99999", 0, RoundingMode::FLOOR, "-100000000000000000000", 0, "-100000000000000000000" },
    { "-99999999999999999999.99999", 0, RoundingMode::HALF_UP, "-100000000000000000000", 0, "-100000000000000000000" },
    { "-99999999999999999999.99999", 0, RoundingMode::HALF_DOWN, "-100000000000000000000", 0, "-100000000000000000000" },
    { "-99999999999999999999.99999", 0, RoundingMode::HALF_EVEN, "-100000000000000000000", 0, "-100000000000000000000" },
    { "-99999999999999999999.99999", 1, RoundingMode::UP, "-1000000000000000000000", 1, "-100000000000000000000.0" },
    { "-99999999999999999999.99999", 1, RoundingMode::DOWN, "-999999999999999999999", 1, "-99999999999999999999.9" },
    { "-99999999999999999999.99999", 1, RoundingMode::CEILING, "-999999999999999999999", 1, "-99999999999999999999.9" },
    { "-99999999999999999999.99999", 1, RoundingMode::FLOOR, "-1000000000000000000000", 1, "-100000000000000000000.0" },
    { "-99999999999999999999.99999", 1, RoundingMode::HALF_UP, "-1000000000000000000000", 1, "-100000000000000000000.0" },
    { "-99999999999999999999.99999", 1, RoundingMode::HALF_DOWN, "-1000000000000000000000", 1, "-100000000000000000000.0" },
    { "-99999999999999999999.99999", 1, RoundingMode::HALF_EVEN, "-1000000000000000000000", 1, "-100000000000000000000.0" },
    { "-99999999999999999999.99999", 2, RoundingMode::UP, "-10000000000000000000000", 2, "-100000000000000000000.00" },
    { "-99999999999999999999.99999", 2, RoundingMode::DOWN, "-9999999999999999999999", 2, "-99999999999999999999.99" },
    { "-99999999999999999999.99999", 2, RoundingMode::CEILING, "-9999999999999999999999", 2, "-99999999999999999999.99" },
    { "-99999999999999999999.99999", 2, RoundingMode::FLOOR, "-10000000000000000000000", 2, "-100000000000000000000.00" },
    { "-99999999999999999999.99999", 2, RoundingMode::HALF_UP, "-10000000000000000000000", 2, "-100000000000000000000.00" },
    { "-99999999999999999999.99999", 2, RoundingMode::HALF_DOWN, "-10000000000000000000000", 2, "-100000000000000000000.00" },
    { "-99999999999999999999.99999", 2, RoundingMode::HALF_EVEN, "-10000000000000000000000", 2, "-100000000000000000000.00" },
    { "0.333333333333", 0, RoundingMode::UP, "1", 0, "1" },
    { "0.333333333333", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "0.333333333333", 0, RoundingMode::CEILING, "1", 0, "1" },
    { "0.333333333333", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "0.333333333333", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "0.333333333333", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "0.333333333333", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "0.333333333333", 1, RoundingMode::UP, "4", 1, "0.4" },
    { "0.333333333333", 1, RoundingMode::DOWN, "3", 1, "0.3" },
    { "0.333333333333", 1, RoundingMode::CEILING, "4", 1, "0.4" },
    { "0.333333333333", 1, RoundingMode::FLOOR, "3", 1, "0.3" },
    { "0.333333333333", 1, RoundingMode::HALF_UP, "3", 1, "0.3" },
    { "0.333333333333", 1, RoundingMode::HALF_DOWN, "3", 1, "0.3" },
    { "0.333333333333", 1, RoundingMode::HALF_EVEN, "3", 1, "0.3" },
    { "0.333333333333", 2, RoundingMode::UP, "34", 2, "0.34" },
    { "0.333333333333", 2, RoundingMode::DOWN, "33", 2, "0.33" },
    { "0.333333333333", 2, RoundingMode::CEILING, "34", 2, "0.34" },
    { "0.333333333333", 2, RoundingMode::FLOOR, "33", 2, "0.33" },
    { "0.333333333333", 2, RoundingMode::HALF_UP, "33", 2, "0.33" },
    { "0.333333333333", 2, RoundingMode::HALF_DOWN, "33", 2, "0.33" },
    { "0.333333333333", 2, RoundingMode::HALF_EVEN, "33", 2, "0.33" },
    { "0.333333333333", 5, RoundingMode::UP, "33334", 5, "0.33334" },
    { "0.333333333333", 5, RoundingMode::DOWN, "33333", 5, "0.33333" },
    { "0.333333333333", 5, RoundingMode::CEILING, "33334", 5, "0.33334" },
    { "0.333333333333", 5, RoundingMode::FLOOR, "33333", 5, "0.33333" },
    { "0.333333333333", 5, RoundingMode::HALF_UP, "33333", 5, "0.33333" },
    { "0.333333333333", 5, RoundingMode::HALF_DOWN, "33333", 5, "0.33333" },
    { "0.333333333333", 5, RoundingMode::HALF_EVEN, "33333", 5, "0.33333" },
    { "0.333333333333", 10, RoundingMode::UP, "3333333334", 10, "0.3333333334" },
    { "0.333333333333", 10, RoundingMode::DOWN, "3333333333", 10, "0.3333333333" },
    { "0.333333333333", 10, RoundingMode::CEILING, "3333333334", 10, "0.3333333334" },
    { "0.333333333333", 10, RoundingMode::FLOOR, "3333333333", 10, "0.3333333333" },
    { "0.333333333333", 10, RoundingMode::HALF_UP, "3333333333", 10, "0.3333333333" },
    { "0.333333333333", 10, RoundingMode::HALF_DOWN, "3333333333", 10, "0.3333333333" },
    { "0.333333333333", 10, RoundingMode::HALF_EVEN, "3333333333", 10, "0.3333333333" },
    { "10.01", 0, RoundingMode::UP, "11", 0, "11" },
    { "10.01", 0, RoundingMode::DOWN, "10", 0, "10" },
    { "10.01", 0, RoundingMode::CEILING, "11", 0, "11" },
    { "10.01", 0, RoundingMode::FLOOR, "10", 0, "10" },
    { "10.01", 0, RoundingMode::HALF_UP, "10", 0, "10" },
    { "10.01", 0, RoundingMode::HALF_DOWN, "10", 0, "10" },
    { "10.01", 0, RoundingMode::HALF_EVEN, "10", 0, "10" },
    { "10.01", 1, RoundingMode::UP, "101", 1, "10.1" },
    { "10.01", 1, RoundingMode::DOWN, "100", 1, "10.0" },
    { "10.01", 1, RoundingMode::CEILING, "101", 1, "10.1" },
    { "10.01", 1, RoundingMode::FLOOR, "100", 1, "10.0" },
    { "10.01", 1, RoundingMode::HALF_UP, "100", 1, "10.0" },
    { "10.01", 1, RoundingMode::HALF_DOWN, "100", 1, "10.0" },
    { "10.01", 1, RoundingMode::HALF_EVEN, "100", 1, "10.0" },
    { "-10.01", 0, RoundingMode::UP, "-11", 0, "-11" },
    { "-10.01", 0, RoundingMode::DOWN, "-10", 0, "-10" },
    { "-10.01", 0, RoundingMode::CEILING, "-10", 0, "-10" },
    { "-10.01", 0, RoundingMode::FLOOR, "-11", 0, "-11" },
    { "-10.01", 0, RoundingMode::HALF_UP, "-10", 0, "-10" },
    { "-10.01", 0, RoundingMode::HALF_DOWN, "-10", 0, "-10" },
    { "-10.01", 0, RoundingMode::HALF_EVEN, "-10", 0, "-10" },
    { "-10.01", 1, RoundingMode::UP, "-101", 1, "-10.1" },
    { "-10.01", 1, RoundingMode::DOWN, "-100", 1, "-10.0" },
    { "-10.01", 1, RoundingMode::CEILING, "-100", 1, "-10.0" },
    { "-10.01", 1, RoundingMode::FLOOR, "-101", 1, "-10.1" },
    { "-10.01", 1, RoundingMode::HALF_UP, "-100", 1, "-10.0" },
    { "-10.01", 1, RoundingMode::HALF_DOWN, "-100", 1, "-10.0" },
    { "-10.01", 1, RoundingMode::HALF_EVEN, "-100", 1, "-10.0" },
    { "1.05", 0, RoundingMode::UP, "2", 0, "2" },
    { "1.05", 0, RoundingMode::DOWN, "1", 0, "1" },
    { "1.05", 0, RoundingMode::CEILING, "2", 0, "2" },
    { "1.05", 0, RoundingMode::FLOOR, "1", 0, "1" },
    { "1.05", 0, RoundingMode::HALF_UP, "1", 0, "1" },
    { "1.05", 0, RoundingMode::HALF_DOWN, "1", 0, "1" },
    { "1.05", 0, RoundingMode::HALF_EVEN, "1", 0, "1" },
    { "1.05", 1, RoundingMode::UP, "11", 1, "1.1" },
    { "1.05", 1, RoundingMode::DOWN, "10", 1, "1.0" },
    { "1.05", 1, RoundingMode::CEILING, "11", 1, "1.1" },
    { "1.05", 1, RoundingMode::FLOOR, "10", 1, "1.0" },
    { "1.05", 1, RoundingMode::HALF_UP, "11", 1, "1.1" },
    { "1.05", 1, RoundingMode::HALF_DOWN, "10", 1, "1.0" },
    { "1.05", 1, RoundingMode::HALF_EVEN, "10", 1, "1.0" },
    { "-1.05", 0, RoundingMode::UP, "-2", 0, "-2" },
    { "-1.05", 0, RoundingMode::DOWN, "-1", 0, "-1" },
    { "-1.05", 0, RoundingMode::CEILING, "-1", 0, "-1" },
    { "-1.05", 0, RoundingMode::FLOOR, "-2", 0, "-2" },
    { "-1.05", 0, RoundingMode::HALF_UP, "-1", 0, "-1" },
    { "-1.05", 0, RoundingMode::HALF_DOWN, "-1", 0, "-1" },
    { "-1.05", 0, RoundingMode::HALF_EVEN, "-1", 0, "-1" },
    { "-1.05", 1, RoundingMode::UP, "-11", 1, "-1.1" },
    { "-1.05", 1, RoundingMode::DOWN, "-10", 1, "-1.0" },
    { "-1.05", 1, RoundingMode::CEILING, "-10", 1, "-1.0" },
    { "-1.05", 1, RoundingMode::FLOOR, "-11", 1, "-1.1" },
    { "-1.05", 1, RoundingMode::HALF_UP, "-11", 1, "-1.1" },
    { "-1.05", 1, RoundingMode::HALF_DOWN, "-10", 1, "-1.0" },
    { "-1.05", 1, RoundingMode::HALF_EVEN, "-10", 1, "-1.0" },
    { "0.000000000000000000001", 0, RoundingMode::UP, "1", 0, "1" },
    { "0.000000000000000000001", 0, RoundingMode::DOWN, "0", 0, "0" },
    { "0.000000000000000000001", 0, RoundingMode::CEILING, "1", 0, "1" },
    { "0.000000000000000000001", 0, RoundingMode::FLOOR, "0", 0, "0" },
    { "0.000000000000000000001", 0, RoundingMode::HALF_UP, "0", 0, "0" },
    { "0.000000000000000000001", 0, RoundingMode::HALF_DOWN, "0", 0, "0" },
    { "0.000000000000000000001", 0, RoundingMode::HALF_EVEN, "0", 0, "0" },
    { "0.000000000000000000001", 1, RoundingMode::UP, "1", 1, "0.1" },
    { "0.000000000000000000001", 1, RoundingMode::DOWN, "0", 1, "0.0" },
    { "0.000000000000000000001", 1, RoundingMode::CEILING, "1", 1, "0.1" },
    { "0.000000000000000000001", 1, RoundingMode::FLOOR, "0", 1, "0.0" },
    { "0.000000000000000000001", 1, RoundingMode::HALF_UP, "0", 1, "0.0" },
    { "0.000000000000000000001", 1, RoundingMode::HALF_DOWN, "0", 1, "0.0" },
    { "0.000000000000000000001", 1, RoundingMode::HALF_EVEN, "0", 1, "0.0" },
    { "0.000000000000000000001", 2, RoundingMode::UP, "1", 2, "0.01" },
    { "0.000000000000000000001", 2, RoundingMode::DOWN, "0", 2, "0.00" },
    { "0.000000000000000000001", 2, RoundingMode::CEILING, "1", 2, "0.01" },
    { "0.000000000000000000001", 2, RoundingMode::FLOOR, "0", 2, "0.00" },
    { "0.000000000000000000001", 2, RoundingMode::HALF_UP, "0", 2, "0.00" },
    { "0.000000000000000000001", 2, RoundingMode::HALF_DOWN, "0", 2, "0.00" },
    { "0.000000000000000000001", 2, RoundingMode::HALF_EVEN, "0", 2, "0.00" },
    { "0.000000000000000000001", 5, RoundingMode::UP, "1", 5, "0.00001" },
    { "0.000000000000000000001", 5, RoundingMode::DOWN, "0", 5, "0.00000" },
    { "0.000000000000000000001", 5, RoundingMode::CEILING, "1", 5, "0.00001" },
    { "0.000000000000000000001", 5, RoundingMode::FLOOR, "0", 5, "0.00000" },
    { "0.000000000000000000001", 5, RoundingMode::HALF_UP, "0", 5, "0.00000" },
    { "0.000000000000000000001", 5, RoundingMode::HALF_DOWN, "0", 5, "0.00000" },
    { "0.000000000000000000001", 5, RoundingMode::HALF_EVEN, "0", 5, "0.00000" },
    { "0.000000000000000000001", 10, RoundingMode::UP, "1", 10, "0.0000000001" },
    { "0.000000000000000000001", 10, RoundingMode::DOWN, "0", 10, "0.0000000000" },
    { "0.000000000000000000001", 10, RoundingMode::CEILING, "1", 10, "0.0000000001" },
    { "0.000000000000000000001", 10, RoundingMode::FLOOR, "0", 10, "0.0000000000" },
    { "0.000000000000000000001", 10, RoundingMode::HALF_UP, "0", 10, "0.0000000000" },
    { "0.000000000000000000001", 10, RoundingMode::HALF_DOWN, "0", 10, "0.0000000000" },
    { "0.000000000000000000001", 10, RoundingMode::HALF_EVEN, "0", 10, "0.0000000000" },
    { "123.456", 0, RoundingMode::UP, "124", 0, "124" },
    { "123.456", 0, RoundingMode::DOWN, "123", 0, "123" },
    { "123.456", 0, RoundingMode::CEILING, "124", 0, "124" },
    { "123.456", 0, RoundingMode::FLOOR, "123", 0, "123" },
    { "123.456", 0, RoundingMode::HALF_UP, "123", 0, "123" },
    { "123.456", 0, RoundingMode::HALF_DOWN, "123", 0, "123" },
    { "123.456", 0, RoundingMode::HALF_EVEN, "123", 0, "123" },
    { "123.456", 1, RoundingMode::UP, "1235", 1, "123.5" },
    { "123.456", 1, RoundingMode::DOWN, "1234", 1, "123.4" },
    { "123.456", 1, RoundingMode::CEILING, "1235", 1, "123.5" },
    { "123.456", 1, RoundingMode::FLOOR, "1234", 1, "123.4" },
    { "123.456", 1, RoundingMode::HALF_UP, "1235", 1, "123.5" },
    { "123.456", 1, RoundingMode::HALF_DOWN, "1235", 1, "123.5" },
    { "123.456", 1, RoundingMode::HALF_EVEN, "1235", 1, "123.5" },
    { "123.456", 2, RoundingMode::UP, "12346", 2, "123.46" },
    { "123.456", 2, RoundingMode::DOWN, "12345", 2, "123.45" },
    { "123.456", 2, RoundingMode::CEILING, "12346", 2, "123.46" },
    { "123.456", 2, RoundingMode::FLOOR, "12345", 2, "123.45" },
    { "123.456", 2, RoundingMode::HALF_UP, "12346", 2, "123.46" },
    { "123.456", 2, RoundingMode::HALF_DOWN, "12346", 2, "123.46" },
    { "123.456", 2, RoundingMode::HALF_EVEN, "12346", 2, "123.46" },
    { "-123.456", 0, RoundingMode::UP, "-124", 0, "-124" },
    { "-123.456", 0, RoundingMode::DOWN, "-123", 0, "-123" },
    { "-123.456", 0, RoundingMode::CEILING, "-123", 0, "-123" },
    { "-123.456", 0, RoundingMode::FLOOR, "-124", 0, "-124" },
    { "-123.456", 0, RoundingMode::HALF_UP, "-123", 0, "-123" },
    { "-123.456", 0, RoundingMode::HALF_DOWN, "-123", 0, "-123" },
    { "-123.456", 0, RoundingMode::HALF_EVEN, "-123", 0, "-123" },
    { "-123.456", 1, RoundingMode::UP, "-1235", 1, "-123.5" },
    { "-123.456", 1, RoundingMode::DOWN, "-1234", 1, "-123.4" },
    { "-123.456", 1, RoundingMode::CEILING, "-1234", 1, "-123.4" },
    { "-123.456", 1, RoundingMode::FLOOR, "-1235", 1, "-123.5" },
    { "-123.456", 1, RoundingMode::HALF_UP, "-1235", 1, "-123.5" },
    { "-123.456", 1, RoundingMode::HALF_DOWN, "-1235", 1, "-123.5" },
    { "-123.456", 1, RoundingMode::HALF_EVEN, "-1235", 1, "-123.5" },
    { "-123.456", 2, RoundingMode::UP, "-12346", 2, "-123.46" },
    { "-123.456", 2, RoundingMode::DOWN, "-12345", 2, "-123.45" },
    { "-123.456", 2, RoundingMode::CEILING, "-12345", 2, "-123.45" },
    { "-123.456", 2, RoundingMode::FLOOR, "-12346", 2, "-123.46" },
    { "-123.456", 2, RoundingMode::HALF_UP, "-12346", 2, "-123.46" },
    { "-123.456", 2, RoundingMode::HALF_DOWN, "-12346", 2, "-123.46" },
    { "-123.456", 2, RoundingMode::HALF_EVEN, "-12346", 2, "-123.46" },
    { "1.000", 0, RoundingMode::UP, "1", 0, "1" },
    { "1.000", 0, RoundingMode::DOWN, "1", 0, "1" },
    { "1.000", 0, RoundingMode::CEILING, "1", 0, "1" },
    { "1.000", 0, RoundingMode::FLOOR, "1", 0, "1" },
    { "1.000", 0, RoundingMode::HALF_UP, "1", 0, "1" },
    { "1.000", 0, RoundingMode::HALF_DOWN, "1", 0, "1" },
    { "1.000", 0, RoundingMode::HALF_EVEN, "1", 0, "1" },
    { "1.000", 1, RoundingMode::UP, "10", 1, "1.0" },
    { "1.000", 1, RoundingMode::DOWN, "10", 1, "1.0" },
    { "1.000", 1, RoundingMode::CEILING, "10", 1, "1.0" },
    { "1.000", 1, RoundingMode::FLOOR, "10", 1, "1.0" },
    { "1.000", 1, RoundingMode::HALF_UP, "10", 1, "1.0" },
    { "1.000", 1, RoundingMode::HALF_DOWN, "10", 1, "1.0" },
    { "1.000", 1, RoundingMode::HALF_EVEN, "10", 1, "1.0" },
    { "1.000", 2, RoundingMode::UP, "100", 2, "1.00" },
    { "1.000", 2, RoundingMode::DOWN, "100", 2, "1.00" },
    { "1.000", 2, RoundingMode::CEILING, "100", 2, "1.00" },
    { "1.000", 2, RoundingMode::FLOOR, "100", 2, "1.00" },
    { "1.000", 2, RoundingMode::HALF_UP, "100", 2, "1.00" },
    { "1.000", 2, RoundingMode::HALF_DOWN, "100", 2, "1.00" },
    { "1.000", 2, RoundingMode::HALF_EVEN, "100", 2, "1.00" },
    { "-1.000", 0, RoundingMode::UP, "-1", 0, "-1" },
    { "-1.000", 0, RoundingMode::DOWN, "-1", 0, "-1" },
    { "-1.000", 0, RoundingMode::CEILING, "-1", 0, "-1" },
    { "-1.000", 0, RoundingMode::FLOOR, "-1", 0, "-1" },
    { "-1.000", 0, RoundingMode::HALF_UP, "-1", 0, "-1" },
    { "-1.000", 0, RoundingMode::HALF_DOWN, "-1", 0, "-1" },
    { "-1.000", 0, RoundingMode::HALF_EVEN, "-1", 0, "-1" },
    { "-1.000", 1, RoundingMode::UP, "-10", 1, "-1.0" },
    { "-1.000", 1, RoundingMode::DOWN, "-10", 1, "-1.0" },
    { "-1.000", 1, RoundingMode::CEILING, "-10", 1, "-1.0" },
    { "-1.000", 1, RoundingMode::FLOOR, "-10", 1, "-1.0" },
    { "-1.000", 1, RoundingMode::HALF_UP, "-10", 1, "-1.0" },
    { "-1.000", 1, RoundingMode::HALF_DOWN, "-10", 1, "-1.0" },
    { "-1.000", 1, RoundingMode::HALF_EVEN, "-10", 1, "-1.0" },
    { "-1.000", 2, RoundingMode::UP, "-100", 2, "-1.00" },
    { "-1.000", 2, RoundingMode::DOWN, "-100", 2, "-1.00" },
    { "-1.000", 2, RoundingMode::CEILING, "-100", 2, "-1.00" },
    { "-1.000", 2, RoundingMode::FLOOR, "-100", 2, "-1.00" },
    { "-1.000", 2, RoundingMode::HALF_UP, "-100", 2, "-1.00" },
    { "-1.000", 2, RoundingMode::HALF_DOWN, "-100", 2, "-1.00" },
    { "-1.000", 2, RoundingMode::HALF_EVEN, "-100", 2, "-1.00" },
};

static const BigDecimalSetScaleCase kSetScalePlainCases[] = {
    { "0", 0, "0", 0, "0" },
    { "0", 1, "0", 1, "0.0" },
    { "0", 2, "0", 2, "0.00" },
    { "0", 5, "0", 5, "0.00000" },
    { "0", 10, "0", 10, "0.0000000000" },
    { "0.00", 2, "0", 2, "0.00" },
    { "0.00", 5, "0", 5, "0.00000" },
    { "0.00", 10, "0", 10, "0.0000000000" },
    { "1", 0, "1", 0, "1" },
    { "1", 1, "10", 1, "1.0" },
    { "1", 2, "100", 2, "1.00" },
    { "1", 5, "100000", 5, "1.00000" },
    { "1", 10, "10000000000", 10, "1.0000000000" },
    { "-1", 0, "-1", 0, "-1" },
    { "-1", 1, "-10", 1, "-1.0" },
    { "-1", 2, "-100", 2, "-1.00" },
    { "-1", 5, "-100000", 5, "-1.00000" },
    { "-1", 10, "-10000000000", 10, "-1.0000000000" },
    { "1.0", 1, "10", 1, "1.0" },
    { "1.0", 2, "100", 2, "1.00" },
    { "1.0", 5, "100000", 5, "1.00000" },
    { "1.0", 10, "10000000000", 10, "1.0000000000" },
    { "-1.00", 2, "-100", 2, "-1.00" },
    { "-1.00", 5, "-100000", 5, "-1.00000" },
    { "-1.00", 10, "-10000000000", 10, "-1.0000000000" },
    { "0.1", 1, "1", 1, "0.1" },
    { "0.1", 2, "10", 2, "0.10" },
    { "0.1", 5, "10000", 5, "0.10000" },
    { "0.1", 10, "1000000000", 10, "0.1000000000" },
    { "-0.1", 1, "-1", 1, "-0.1" },
    { "-0.1", 2, "-10", 2, "-0.10" },
    { "-0.1", 5, "-10000", 5, "-0.10000" },
    { "-0.1", 10, "-1000000000", 10, "-0.1000000000" },
    { "0.5", 1, "5", 1, "0.5" },
    { "0.5", 2, "50", 2, "0.50" },
    { "0.5", 5, "50000", 5, "0.50000" },
    { "0.5", 10, "5000000000", 10, "0.5000000000" },
    { "-0.5", 1, "-5", 1, "-0.5" },
    { "-0.5", 2, "-50", 2, "-0.50" },
    { "-0.5", 5, "-50000", 5, "-0.50000" },
    { "-0.5", 10, "-5000000000", 10, "-0.5000000000" },
    { "1.5", 1, "15", 1, "1.5" },
    { "1.5", 2, "150", 2, "1.50" },
    { "1.5", 5, "150000", 5, "1.50000" },
    { "1.5", 10, "15000000000", 10, "1.5000000000" },
    { "-1.5", 1, "-15", 1, "-1.5" },
    { "-1.5", 2, "-150", 2, "-1.50" },
    { "-1.5", 5, "-150000", 5, "-1.50000" },
    { "-1.5", 10, "-15000000000", 10, "-1.5000000000" },
    { "2.5", 1, "25", 1, "2.5" },
    { "2.5", 2, "250", 2, "2.50" },
    { "2.5", 5, "250000", 5, "2.50000" },
    { "2.5", 10, "25000000000", 10, "2.5000000000" },
    { "-2.5", 1, "-25", 1, "-2.5" },
    { "-2.5", 2, "-250", 2, "-2.50" },
    { "-2.5", 5, "-250000", 5, "-2.50000" },
    { "-2.5", 10, "-25000000000", 10, "-2.5000000000" },
    { "3.14159", 5, "314159", 5, "3.14159" },
    { "3.14159", 10, "31415900000", 10, "3.1415900000" },
    { "-3.14159", 5, "-314159", 5, "-3.14159" },
    { "-3.14159", 10, "-31415900000", 10, "-3.1415900000" },
    { "100", 0, "100", 0, "100" },
    { "100", 1, "1000", 1, "100.0" },
    { "100", 2, "10000", 2, "100.00" },
    { "100", 5, "10000000", 5, "100.00000" },
    { "100", 10, "1000000000000", 10, "100.0000000000" },
    { "100.00", 2, "10000", 2, "100.00" },
    { "100.00", 5, "10000000", 5, "100.00000" },
    { "100.00", 10, "1000000000000", 10, "100.0000000000" },
    { "0.000001", 10, "10000", 10, "0.0000010000" },
    { "-0.000001", 10, "-10000", 10, "-0.0000010000" },
    { "1E+3", 0, "1000", 0, "1000" },
    { "1E+3", 1, "10000", 1, "1000.0" },
    { "1E+3", 2, "100000", 2, "1000.00" },
    { "1E+3", 5, "100000000", 5, "1000.00000" },
    { "1E+3", 10, "10000000000000", 10, "1000.0000000000" },
    { "-1E-5", 5, "-1", 5, "-0.00001" },
    { "-1E-5", 10, "-100000", 10, "-0.0000100000" },
    { "2.675", 5, "267500", 5, "2.67500" },
    { "2.675", 10, "26750000000", 10, "2.6750000000" },
    { "-2.675", 5, "-267500", 5, "-2.67500" },
    { "-2.675", 10, "-26750000000", 10, "-2.6750000000" },
    { "12345678901234567890.12345", 5, "1234567890123456789012345", 5, "12345678901234567890.12345" },
    { "12345678901234567890.12345", 10, "123456789012345678901234500000", 10, "12345678901234567890.1234500000" },
    { "-99999999999999999999.99999", 5, "-9999999999999999999999999", 5, "-99999999999999999999.99999" },
    { "-99999999999999999999.99999", 10, "-999999999999999999999999900000", 10, "-99999999999999999999.9999900000" },
    { "7", 0, "7", 0, "7" },
    { "7", 1, "70", 1, "7.0" },
    { "7", 2, "700", 2, "7.00" },
    { "7", 5, "700000", 5, "7.00000" },
    { "7", 10, "70000000000", 10, "7.0000000000" },
    { "-7", 0, "-7", 0, "-7" },
    { "-7", 1, "-70", 1, "-7.0" },
    { "-7", 2, "-700", 2, "-7.00" },
    { "-7", 5, "-700000", 5, "-7.00000" },
    { "-7", 10, "-70000000000", 10, "-7.0000000000" },
    { "10.01", 2, "1001", 2, "10.01" },
    { "10.01", 5, "1001000", 5, "10.01000" },
    { "10.01", 10, "100100000000", 10, "10.0100000000" },
    { "-10.01", 2, "-1001", 2, "-10.01" },
    { "-10.01", 5, "-1001000", 5, "-10.01000" },
    { "-10.01", 10, "-100100000000", 10, "-10.0100000000" },
    { "1.05", 2, "105", 2, "1.05" },
    { "1.05", 5, "105000", 5, "1.05000" },
    { "1.05", 10, "10500000000", 10, "1.0500000000" },
    { "-1.05", 2, "-105", 2, "-1.05" },
    { "-1.05", 5, "-105000", 5, "-1.05000" },
    { "-1.05", 10, "-10500000000", 10, "-1.0500000000" },
    { "99999999999999999999999999999", 0, "99999999999999999999999999999", 0, "99999999999999999999999999999" },
    { "99999999999999999999999999999", 1, "999999999999999999999999999990", 1, "99999999999999999999999999999.0" },
    { "99999999999999999999999999999", 2, "9999999999999999999999999999900", 2, "99999999999999999999999999999.00" },
    { "99999999999999999999999999999", 5, "9999999999999999999999999999900000", 5, "99999999999999999999999999999.00000" },
    { "99999999999999999999999999999", 10, "999999999999999999999999999990000000000", 10, "99999999999999999999999999999.0000000000" },
    { "123.456", 5, "12345600", 5, "123.45600" },
    { "123.456", 10, "1234560000000", 10, "123.4560000000" },
    { "-123.456", 5, "-12345600", 5, "-123.45600" },
    { "-123.456", 10, "-1234560000000", 10, "-123.4560000000" },
    { "1.000", 5, "100000", 5, "1.00000" },
    { "1.000", 10, "10000000000", 10, "1.0000000000" },
    { "-1.000", 5, "-100000", 5, "-1.00000" },
    { "-1.000", 10, "-10000000000", 10, "-1.0000000000" },
    { "2", 0, "2", 0, "2" },
    { "2", 1, "20", 1, "2.0" },
    { "2", 2, "200", 2, "2.00" },
    { "2", 5, "200000", 5, "2.00000" },
    { "2", 10, "20000000000", 10, "2.0000000000" },
    { "-2", 0, "-2", 0, "-2" },
    { "-2", 1, "-20", 1, "-2.0" },
    { "-2", 2, "-200", 2, "-2.00" },
    { "-2", 5, "-200000", 5, "-2.00000" },
    { "-2", 10, "-20000000000", 10, "-2.0000000000" },
    { "3", 0, "3", 0, "3" },
    { "3", 1, "30", 1, "3.0" },
    { "3", 2, "300", 2, "3.00" },
    { "3", 5, "300000", 5, "3.00000" },
    { "3", 10, "30000000000", 10, "3.0000000000" },
    { "10", 0, "10", 0, "10" },
    { "10", 1, "100", 1, "10.0" },
    { "10", 2, "1000", 2, "10.00" },
    { "10", 5, "1000000", 5, "10.00000" },
    { "10", 10, "100000000000", 10, "10.0000000000" },
};


static const BigDecimalMoveCase kMovePointLeftCases[] = {
    { "0", 0, "0", 0, "0" },
    { "0", 1, "0", 1, "0.0" },
    { "0", 3, "0", 3, "0.000" },
    { "0", 9, "0", 9, "0.000000000" },
    { "0.00", 0, "0", 2, "0.00" },
    { "0.00", 1, "0", 3, "0.000" },
    { "0.00", 3, "0", 5, "0.00000" },
    { "0.00", 9, "0", 11, "0.00000000000" },
    { "1", 0, "1", 0, "1" },
    { "1", 1, "1", 1, "0.1" },
    { "1", 3, "1", 3, "0.001" },
    { "1", 9, "1", 9, "0.000000001" },
    { "-1", 0, "-1", 0, "-1" },
    { "-1", 1, "-1", 1, "-0.1" },
    { "-1", 3, "-1", 3, "-0.001" },
    { "-1", 9, "-1", 9, "-0.000000001" },
    { "1.0", 0, "10", 1, "1.0" },
    { "1.0", 1, "10", 2, "0.10" },
    { "1.0", 3, "10", 4, "0.0010" },
    { "1.0", 9, "10", 10, "0.0000000010" },
    { "-1.00", 0, "-100", 2, "-1.00" },
    { "-1.00", 1, "-100", 3, "-0.100" },
    { "-1.00", 3, "-100", 5, "-0.00100" },
    { "-1.00", 9, "-100", 11, "-0.00000000100" },
    { "0.1", 0, "1", 1, "0.1" },
    { "0.1", 1, "1", 2, "0.01" },
    { "0.1", 3, "1", 4, "0.0001" },
    { "0.1", 9, "1", 10, "0.0000000001" },
    { "-0.1", 0, "-1", 1, "-0.1" },
    { "-0.1", 1, "-1", 2, "-0.01" },
    { "-0.1", 3, "-1", 4, "-0.0001" },
    { "-0.1", 9, "-1", 10, "-0.0000000001" },
    { "0.5", 0, "5", 1, "0.5" },
    { "0.5", 1, "5", 2, "0.05" },
    { "0.5", 3, "5", 4, "0.0005" },
    { "0.5", 9, "5", 10, "0.0000000005" },
    { "-0.5", 0, "-5", 1, "-0.5" },
    { "-0.5", 1, "-5", 2, "-0.05" },
    { "-0.5", 3, "-5", 4, "-0.0005" },
    { "-0.5", 9, "-5", 10, "-0.0000000005" },
    { "1.5", 0, "15", 1, "1.5" },
    { "1.5", 1, "15", 2, "0.15" },
    { "1.5", 3, "15", 4, "0.0015" },
    { "1.5", 9, "15", 10, "0.0000000015" },
    { "-1.5", 0, "-15", 1, "-1.5" },
    { "-1.5", 1, "-15", 2, "-0.15" },
    { "-1.5", 3, "-15", 4, "-0.0015" },
    { "-1.5", 9, "-15", 10, "-0.0000000015" },
    { "2.5", 0, "25", 1, "2.5" },
    { "2.5", 1, "25", 2, "0.25" },
    { "2.5", 3, "25", 4, "0.0025" },
    { "2.5", 9, "25", 10, "0.0000000025" },
    { "-2.5", 0, "-25", 1, "-2.5" },
    { "-2.5", 1, "-25", 2, "-0.25" },
    { "-2.5", 3, "-25", 4, "-0.0025" },
    { "-2.5", 9, "-25", 10, "-0.0000000025" },
    { "3.14159", 0, "314159", 5, "3.14159" },
    { "3.14159", 1, "314159", 6, "0.314159" },
    { "3.14159", 3, "314159", 8, "0.00314159" },
    { "3.14159", 9, "314159", 14, "0.00000000314159" },
    { "-3.14159", 0, "-314159", 5, "-3.14159" },
    { "-3.14159", 1, "-314159", 6, "-0.314159" },
    { "-3.14159", 3, "-314159", 8, "-0.00314159" },
    { "-3.14159", 9, "-314159", 14, "-0.00000000314159" },
    { "100", 0, "100", 0, "100" },
    { "100", 1, "100", 1, "10.0" },
    { "100", 3, "100", 3, "0.100" },
    { "100", 9, "100", 9, "0.000000100" },
    { "100.00", 0, "10000", 2, "100.00" },
    { "100.00", 1, "10000", 3, "10.000" },
    { "100.00", 3, "10000", 5, "0.10000" },
    { "100.00", 9, "10000", 11, "0.00000010000" },
    { "0.000001", 0, "1", 6, "0.000001" },
    { "0.000001", 1, "1", 7, "0.0000001" },
    { "0.000001", 3, "1", 9, "0.000000001" },
    { "0.000001", 9, "1", 15, "0.000000000000001" },
    { "-0.000001", 0, "-1", 6, "-0.000001" },
    { "-0.000001", 1, "-1", 7, "-0.0000001" },
    { "-0.000001", 3, "-1", 9, "-0.000000001" },
    { "-0.000001", 9, "-1", 15, "-0.000000000000001" },
    { "1E+3", 0, "1", -3, "1000" },
    { "1E+3", 1, "100", 0, "100" },
    { "1E+3", 3, "1", 0, "1" },
    { "1E+3", 9, "1", 6, "0.000001" },
    { "-1E-5", 0, "-1", 5, "-0.00001" },
    { "-1E-5", 1, "-1", 6, "-0.000001" },
    { "-1E-5", 3, "-1", 8, "-0.00000001" },
    { "-1E-5", 9, "-1", 14, "-0.00000000000001" },
    { "2.675", 0, "2675", 3, "2.675" },
    { "2.675", 1, "2675", 4, "0.2675" },
    { "2.675", 3, "2675", 6, "0.002675" },
    { "2.675", 9, "2675", 12, "0.000000002675" },
    { "-2.675", 0, "-2675", 3, "-2.675" },
    { "-2.675", 1, "-2675", 4, "-0.2675" },
    { "-2.675", 3, "-2675", 6, "-0.002675" },
    { "-2.675", 9, "-2675", 12, "-0.000000002675" },
    { "12345678901234567890.12345", 0, "1234567890123456789012345", 5, "12345678901234567890.12345" },
    { "12345678901234567890.12345", 1, "1234567890123456789012345", 6, "1234567890123456789.012345" },
    { "12345678901234567890.12345", 3, "1234567890123456789012345", 8, "12345678901234567.89012345" },
    { "12345678901234567890.12345", 9, "1234567890123456789012345", 14, "12345678901.23456789012345" },
    { "-99999999999999999999.99999", 0, "-9999999999999999999999999", 5, "-99999999999999999999.99999" },
    { "-99999999999999999999.99999", 1, "-9999999999999999999999999", 6, "-9999999999999999999.999999" },
    { "-99999999999999999999.99999", 3, "-9999999999999999999999999", 8, "-99999999999999999.99999999" },
    { "-99999999999999999999.99999", 9, "-9999999999999999999999999", 14, "-99999999999.99999999999999" },
    { "7", 0, "7", 0, "7" },
    { "7", 1, "7", 1, "0.7" },
    { "7", 3, "7", 3, "0.007" },
    { "7", 9, "7", 9, "0.000000007" },
    { "-7", 0, "-7", 0, "-7" },
    { "-7", 1, "-7", 1, "-0.7" },
    { "-7", 3, "-7", 3, "-0.007" },
    { "-7", 9, "-7", 9, "-0.000000007" },
    { "0.333333333333", 0, "333333333333", 12, "0.333333333333" },
    { "0.333333333333", 1, "333333333333", 13, "0.0333333333333" },
    { "0.333333333333", 3, "333333333333", 15, "0.000333333333333" },
    { "0.333333333333", 9, "333333333333", 21, "0.000000000333333333333" },
    { "10.01", 0, "1001", 2, "10.01" },
    { "10.01", 1, "1001", 3, "1.001" },
    { "10.01", 3, "1001", 5, "0.01001" },
    { "10.01", 9, "1001", 11, "0.00000001001" },
    { "-10.01", 0, "-1001", 2, "-10.01" },
    { "-10.01", 1, "-1001", 3, "-1.001" },
    { "-10.01", 3, "-1001", 5, "-0.01001" },
    { "-10.01", 9, "-1001", 11, "-0.00000001001" },
    { "1.05", 0, "105", 2, "1.05" },
    { "1.05", 1, "105", 3, "0.105" },
    { "1.05", 3, "105", 5, "0.00105" },
    { "1.05", 9, "105", 11, "0.00000000105" },
    { "-1.05", 0, "-105", 2, "-1.05" },
    { "-1.05", 1, "-105", 3, "-0.105" },
    { "-1.05", 3, "-105", 5, "-0.00105" },
    { "-1.05", 9, "-105", 11, "-0.00000000105" },
    { "99999999999999999999999999999", 0, "99999999999999999999999999999", 0, "99999999999999999999999999999" },
    { "99999999999999999999999999999", 1, "99999999999999999999999999999", 1, "9999999999999999999999999999.9" },
    { "99999999999999999999999999999", 3, "99999999999999999999999999999", 3, "99999999999999999999999999.999" },
    { "99999999999999999999999999999", 9, "99999999999999999999999999999", 9, "99999999999999999999.999999999" },
    { "0.000000000000000000001", 0, "1", 21, "0.000000000000000000001" },
    { "0.000000000000000000001", 1, "1", 22, "0.0000000000000000000001" },
    { "0.000000000000000000001", 3, "1", 24, "0.000000000000000000000001" },
    { "0.000000000000000000001", 9, "1", 30, "0.000000000000000000000000000001" },
    { "123.456", 0, "123456", 3, "123.456" },
    { "123.456", 1, "123456", 4, "12.3456" },
    { "123.456", 3, "123456", 6, "0.123456" },
    { "123.456", 9, "123456", 12, "0.000000123456" },
    { "-123.456", 0, "-123456", 3, "-123.456" },
    { "-123.456", 1, "-123456", 4, "-12.3456" },
    { "-123.456", 3, "-123456", 6, "-0.123456" },
    { "-123.456", 9, "-123456", 12, "-0.000000123456" },
    { "1.000", 0, "1000", 3, "1.000" },
    { "1.000", 1, "1000", 4, "0.1000" },
    { "1.000", 3, "1000", 6, "0.001000" },
    { "1.000", 9, "1000", 12, "0.000000001000" },
    { "-1.000", 0, "-1000", 3, "-1.000" },
    { "-1.000", 1, "-1000", 4, "-0.1000" },
    { "-1.000", 3, "-1000", 6, "-0.001000" },
    { "-1.000", 9, "-1000", 12, "-0.000000001000" },
    { "2", 0, "2", 0, "2" },
    { "2", 1, "2", 1, "0.2" },
    { "2", 3, "2", 3, "0.002" },
    { "2", 9, "2", 9, "0.000000002" },
    { "-2", 0, "-2", 0, "-2" },
    { "-2", 1, "-2", 1, "-0.2" },
    { "-2", 3, "-2", 3, "-0.002" },
    { "-2", 9, "-2", 9, "-0.000000002" },
    { "3", 0, "3", 0, "3" },
    { "3", 1, "3", 1, "0.3" },
    { "3", 3, "3", 3, "0.003" },
    { "3", 9, "3", 9, "0.000000003" },
    { "10", 0, "10", 0, "10" },
    { "10", 1, "10", 1, "1.0" },
    { "10", 3, "10", 3, "0.010" },
    { "10", 9, "10", 9, "0.000000010" },};
static const BigDecimalMoveCase kMovePointRightCases[] = {
    { "0", 0, "0", 0, "0" },
    { "0", 1, "0", 0, "0" },
    { "0", 3, "0", 0, "0" },
    { "0", 9, "0", 0, "0" },
    { "0.00", 0, "0", 2, "0.00" },
    { "0.00", 1, "0", 1, "0.0" },
    { "0.00", 3, "0", 0, "0" },
    { "0.00", 9, "0", 0, "0" },
    { "1", 0, "1", 0, "1" },
    { "1", 1, "10", 0, "10" },
    { "1", 3, "1000", 0, "1000" },
    { "1", 9, "1000000000", 0, "1000000000" },
    { "-1", 0, "-1", 0, "-1" },
    { "-1", 1, "-10", 0, "-10" },
    { "-1", 3, "-1000", 0, "-1000" },
    { "-1", 9, "-1000000000", 0, "-1000000000" },
    { "1.0", 0, "10", 1, "1.0" },
    { "1.0", 1, "10", 0, "10" },
    { "1.0", 3, "1000", 0, "1000" },
    { "1.0", 9, "1000000000", 0, "1000000000" },
    { "-1.00", 0, "-100", 2, "-1.00" },
    { "-1.00", 1, "-100", 1, "-10.0" },
    { "-1.00", 3, "-1000", 0, "-1000" },
    { "-1.00", 9, "-1000000000", 0, "-1000000000" },
    { "0.1", 0, "1", 1, "0.1" },
    { "0.1", 1, "1", 0, "1" },
    { "0.1", 3, "100", 0, "100" },
    { "0.1", 9, "100000000", 0, "100000000" },
    { "-0.1", 0, "-1", 1, "-0.1" },
    { "-0.1", 1, "-1", 0, "-1" },
    { "-0.1", 3, "-100", 0, "-100" },
    { "-0.1", 9, "-100000000", 0, "-100000000" },
    { "0.5", 0, "5", 1, "0.5" },
    { "0.5", 1, "5", 0, "5" },
    { "0.5", 3, "500", 0, "500" },
    { "0.5", 9, "500000000", 0, "500000000" },
    { "-0.5", 0, "-5", 1, "-0.5" },
    { "-0.5", 1, "-5", 0, "-5" },
    { "-0.5", 3, "-500", 0, "-500" },
    { "-0.5", 9, "-500000000", 0, "-500000000" },
    { "1.5", 0, "15", 1, "1.5" },
    { "1.5", 1, "15", 0, "15" },
    { "1.5", 3, "1500", 0, "1500" },
    { "1.5", 9, "1500000000", 0, "1500000000" },
    { "-1.5", 0, "-15", 1, "-1.5" },
    { "-1.5", 1, "-15", 0, "-15" },
    { "-1.5", 3, "-1500", 0, "-1500" },
    { "-1.5", 9, "-1500000000", 0, "-1500000000" },
    { "2.5", 0, "25", 1, "2.5" },
    { "2.5", 1, "25", 0, "25" },
    { "2.5", 3, "2500", 0, "2500" },
    { "2.5", 9, "2500000000", 0, "2500000000" },
    { "-2.5", 0, "-25", 1, "-2.5" },
    { "-2.5", 1, "-25", 0, "-25" },
    { "-2.5", 3, "-2500", 0, "-2500" },
    { "-2.5", 9, "-2500000000", 0, "-2500000000" },
    { "3.14159", 0, "314159", 5, "3.14159" },
    { "3.14159", 1, "314159", 4, "31.4159" },
    { "3.14159", 3, "314159", 2, "3141.59" },
    { "3.14159", 9, "3141590000", 0, "3141590000" },
    { "-3.14159", 0, "-314159", 5, "-3.14159" },
    { "-3.14159", 1, "-314159", 4, "-31.4159" },
    { "-3.14159", 3, "-314159", 2, "-3141.59" },
    { "-3.14159", 9, "-3141590000", 0, "-3141590000" },
    { "100", 0, "100", 0, "100" },
    { "100", 1, "1000", 0, "1000" },
    { "100", 3, "100000", 0, "100000" },
    { "100", 9, "100000000000", 0, "100000000000" },
    { "100.00", 0, "10000", 2, "100.00" },
    { "100.00", 1, "10000", 1, "1000.0" },
    { "100.00", 3, "100000", 0, "100000" },
    { "100.00", 9, "100000000000", 0, "100000000000" },
    { "0.000001", 0, "1", 6, "0.000001" },
    { "0.000001", 1, "1", 5, "0.00001" },
    { "0.000001", 3, "1", 3, "0.001" },
    { "0.000001", 9, "1000", 0, "1000" },
    { "-0.000001", 0, "-1", 6, "-0.000001" },
    { "-0.000001", 1, "-1", 5, "-0.00001" },
    { "-0.000001", 3, "-1", 3, "-0.001" },
    { "-0.000001", 9, "-1000", 0, "-1000" },
    { "1E+3", 0, "1", -3, "1000" },
    { "1E+3", 1, "10000", 0, "10000" },
    { "1E+3", 3, "1000000", 0, "1000000" },
    { "1E+3", 9, "1000000000000", 0, "1000000000000" },
    { "-1E-5", 0, "-1", 5, "-0.00001" },
    { "-1E-5", 1, "-1", 4, "-0.0001" },
    { "-1E-5", 3, "-1", 2, "-0.01" },
    { "-1E-5", 9, "-10000", 0, "-10000" },
    { "2.675", 0, "2675", 3, "2.675" },
    { "2.675", 1, "2675", 2, "26.75" },
    { "2.675", 3, "2675", 0, "2675" },
    { "2.675", 9, "2675000000", 0, "2675000000" },
    { "-2.675", 0, "-2675", 3, "-2.675" },
    { "-2.675", 1, "-2675", 2, "-26.75" },
    { "-2.675", 3, "-2675", 0, "-2675" },
    { "-2.675", 9, "-2675000000", 0, "-2675000000" },
    { "12345678901234567890.12345", 0, "1234567890123456789012345", 5, "12345678901234567890.12345" },
    { "12345678901234567890.12345", 1, "1234567890123456789012345", 4, "123456789012345678901.2345" },
    { "12345678901234567890.12345", 3, "1234567890123456789012345", 2, "12345678901234567890123.45" },
    { "12345678901234567890.12345", 9, "12345678901234567890123450000", 0, "12345678901234567890123450000" },
    { "-99999999999999999999.99999", 0, "-9999999999999999999999999", 5, "-99999999999999999999.99999" },
    { "-99999999999999999999.99999", 1, "-9999999999999999999999999", 4, "-999999999999999999999.9999" },
    { "-99999999999999999999.99999", 3, "-9999999999999999999999999", 2, "-99999999999999999999999.99" },
    { "-99999999999999999999.99999", 9, "-99999999999999999999999990000", 0, "-99999999999999999999999990000" },
    { "7", 0, "7", 0, "7" },
    { "7", 1, "70", 0, "70" },
    { "7", 3, "7000", 0, "7000" },
    { "7", 9, "7000000000", 0, "7000000000" },
    { "-7", 0, "-7", 0, "-7" },
    { "-7", 1, "-70", 0, "-70" },
    { "-7", 3, "-7000", 0, "-7000" },
    { "-7", 9, "-7000000000", 0, "-7000000000" },
    { "0.333333333333", 0, "333333333333", 12, "0.333333333333" },
    { "0.333333333333", 1, "333333333333", 11, "3.33333333333" },
    { "0.333333333333", 3, "333333333333", 9, "333.333333333" },
    { "0.333333333333", 9, "333333333333", 3, "333333333.333" },
    { "10.01", 0, "1001", 2, "10.01" },
    { "10.01", 1, "1001", 1, "100.1" },
    { "10.01", 3, "10010", 0, "10010" },
    { "10.01", 9, "10010000000", 0, "10010000000" },
    { "-10.01", 0, "-1001", 2, "-10.01" },
    { "-10.01", 1, "-1001", 1, "-100.1" },
    { "-10.01", 3, "-10010", 0, "-10010" },
    { "-10.01", 9, "-10010000000", 0, "-10010000000" },
    { "1.05", 0, "105", 2, "1.05" },
    { "1.05", 1, "105", 1, "10.5" },
    { "1.05", 3, "1050", 0, "1050" },
    { "1.05", 9, "1050000000", 0, "1050000000" },
    { "-1.05", 0, "-105", 2, "-1.05" },
    { "-1.05", 1, "-105", 1, "-10.5" },
    { "-1.05", 3, "-1050", 0, "-1050" },
    { "-1.05", 9, "-1050000000", 0, "-1050000000" },
    { "99999999999999999999999999999", 0, "99999999999999999999999999999", 0, "99999999999999999999999999999" },
    { "99999999999999999999999999999", 1, "999999999999999999999999999990", 0, "999999999999999999999999999990" },
    { "99999999999999999999999999999", 3, "99999999999999999999999999999000", 0, "99999999999999999999999999999000" },
    { "99999999999999999999999999999", 9, "99999999999999999999999999999000000000", 0, "99999999999999999999999999999000000000" },
    { "0.000000000000000000001", 0, "1", 21, "0.000000000000000000001" },
    { "0.000000000000000000001", 1, "1", 20, "0.00000000000000000001" },
    { "0.000000000000000000001", 3, "1", 18, "0.000000000000000001" },
    { "0.000000000000000000001", 9, "1", 12, "0.000000000001" },
    { "123.456", 0, "123456", 3, "123.456" },
    { "123.456", 1, "123456", 2, "1234.56" },
    { "123.456", 3, "123456", 0, "123456" },
    { "123.456", 9, "123456000000", 0, "123456000000" },
    { "-123.456", 0, "-123456", 3, "-123.456" },
    { "-123.456", 1, "-123456", 2, "-1234.56" },
    { "-123.456", 3, "-123456", 0, "-123456" },
    { "-123.456", 9, "-123456000000", 0, "-123456000000" },
    { "1.000", 0, "1000", 3, "1.000" },
    { "1.000", 1, "1000", 2, "10.00" },
    { "1.000", 3, "1000", 0, "1000" },
    { "1.000", 9, "1000000000", 0, "1000000000" },
    { "-1.000", 0, "-1000", 3, "-1.000" },
    { "-1.000", 1, "-1000", 2, "-10.00" },
    { "-1.000", 3, "-1000", 0, "-1000" },
    { "-1.000", 9, "-1000000000", 0, "-1000000000" },
    { "2", 0, "2", 0, "2" },
    { "2", 1, "20", 0, "20" },
    { "2", 3, "2000", 0, "2000" },
    { "2", 9, "2000000000", 0, "2000000000" },
    { "-2", 0, "-2", 0, "-2" },
    { "-2", 1, "-20", 0, "-20" },
    { "-2", 3, "-2000", 0, "-2000" },
    { "-2", 9, "-2000000000", 0, "-2000000000" },
    { "3", 0, "3", 0, "3" },
    { "3", 1, "30", 0, "30" },
    { "3", 3, "3000", 0, "3000" },
    { "3", 9, "3000000000", 0, "3000000000" },
    { "10", 0, "10", 0, "10" },
    { "10", 1, "100", 0, "100" },
    { "10", 3, "10000", 0, "10000" },
    { "10", 9, "10000000000", 0, "10000000000" },};
static const BigDecimalMoveCase kScaleByPowerOfTenCases[] = {
    { "0", 0, "0", 0, "0" },
    { "0", 1, "0", -1, "0" },
    { "0", 3, "0", -3, "0" },
    { "0", 9, "0", -9, "0" },
    { "0.00", 0, "0", 2, "0.00" },
    { "0.00", 1, "0", 1, "0.0" },
    { "0.00", 3, "0", -1, "0" },
    { "0.00", 9, "0", -7, "0" },
    { "1", 0, "1", 0, "1" },
    { "1", 1, "1", -1, "10" },
    { "1", 3, "1", -3, "1000" },
    { "1", 9, "1", -9, "1000000000" },
    { "-1", 0, "-1", 0, "-1" },
    { "-1", 1, "-1", -1, "-10" },
    { "-1", 3, "-1", -3, "-1000" },
    { "-1", 9, "-1", -9, "-1000000000" },
    { "1.0", 0, "10", 1, "1.0" },
    { "1.0", 1, "10", 0, "10" },
    { "1.0", 3, "10", -2, "1000" },
    { "1.0", 9, "10", -8, "1000000000" },
    { "-1.00", 0, "-100", 2, "-1.00" },
    { "-1.00", 1, "-100", 1, "-10.0" },
    { "-1.00", 3, "-100", -1, "-1000" },
    { "-1.00", 9, "-100", -7, "-1000000000" },
    { "0.1", 0, "1", 1, "0.1" },
    { "0.1", 1, "1", 0, "1" },
    { "0.1", 3, "1", -2, "100" },
    { "0.1", 9, "1", -8, "100000000" },
    { "-0.1", 0, "-1", 1, "-0.1" },
    { "-0.1", 1, "-1", 0, "-1" },
    { "-0.1", 3, "-1", -2, "-100" },
    { "-0.1", 9, "-1", -8, "-100000000" },
    { "0.5", 0, "5", 1, "0.5" },
    { "0.5", 1, "5", 0, "5" },
    { "0.5", 3, "5", -2, "500" },
    { "0.5", 9, "5", -8, "500000000" },
    { "-0.5", 0, "-5", 1, "-0.5" },
    { "-0.5", 1, "-5", 0, "-5" },
    { "-0.5", 3, "-5", -2, "-500" },
    { "-0.5", 9, "-5", -8, "-500000000" },
    { "1.5", 0, "15", 1, "1.5" },
    { "1.5", 1, "15", 0, "15" },
    { "1.5", 3, "15", -2, "1500" },
    { "1.5", 9, "15", -8, "1500000000" },
    { "-1.5", 0, "-15", 1, "-1.5" },
    { "-1.5", 1, "-15", 0, "-15" },
    { "-1.5", 3, "-15", -2, "-1500" },
    { "-1.5", 9, "-15", -8, "-1500000000" },
    { "2.5", 0, "25", 1, "2.5" },
    { "2.5", 1, "25", 0, "25" },
    { "2.5", 3, "25", -2, "2500" },
    { "2.5", 9, "25", -8, "2500000000" },
    { "-2.5", 0, "-25", 1, "-2.5" },
    { "-2.5", 1, "-25", 0, "-25" },
    { "-2.5", 3, "-25", -2, "-2500" },
    { "-2.5", 9, "-25", -8, "-2500000000" },
    { "3.14159", 0, "314159", 5, "3.14159" },
    { "3.14159", 1, "314159", 4, "31.4159" },
    { "3.14159", 3, "314159", 2, "3141.59" },
    { "3.14159", 9, "314159", -4, "3141590000" },
    { "-3.14159", 0, "-314159", 5, "-3.14159" },
    { "-3.14159", 1, "-314159", 4, "-31.4159" },
    { "-3.14159", 3, "-314159", 2, "-3141.59" },
    { "-3.14159", 9, "-314159", -4, "-3141590000" },
    { "100", 0, "100", 0, "100" },
    { "100", 1, "100", -1, "1000" },
    { "100", 3, "100", -3, "100000" },
    { "100", 9, "100", -9, "100000000000" },
    { "100.00", 0, "10000", 2, "100.00" },
    { "100.00", 1, "10000", 1, "1000.0" },
    { "100.00", 3, "10000", -1, "100000" },
    { "100.00", 9, "10000", -7, "100000000000" },
    { "0.000001", 0, "1", 6, "0.000001" },
    { "0.000001", 1, "1", 5, "0.00001" },
    { "0.000001", 3, "1", 3, "0.001" },
    { "0.000001", 9, "1", -3, "1000" },
    { "-0.000001", 0, "-1", 6, "-0.000001" },
    { "-0.000001", 1, "-1", 5, "-0.00001" },
    { "-0.000001", 3, "-1", 3, "-0.001" },
    { "-0.000001", 9, "-1", -3, "-1000" },
    { "1E+3", 0, "1", -3, "1000" },
    { "1E+3", 1, "1", -4, "10000" },
    { "1E+3", 3, "1", -6, "1000000" },
    { "1E+3", 9, "1", -12, "1000000000000" },
    { "-1E-5", 0, "-1", 5, "-0.00001" },
    { "-1E-5", 1, "-1", 4, "-0.0001" },
    { "-1E-5", 3, "-1", 2, "-0.01" },
    { "-1E-5", 9, "-1", -4, "-10000" },
    { "2.675", 0, "2675", 3, "2.675" },
    { "2.675", 1, "2675", 2, "26.75" },
    { "2.675", 3, "2675", 0, "2675" },
    { "2.675", 9, "2675", -6, "2675000000" },
    { "-2.675", 0, "-2675", 3, "-2.675" },
    { "-2.675", 1, "-2675", 2, "-26.75" },
    { "-2.675", 3, "-2675", 0, "-2675" },
    { "-2.675", 9, "-2675", -6, "-2675000000" },
    { "12345678901234567890.12345", 0, "1234567890123456789012345", 5, "12345678901234567890.12345" },
    { "12345678901234567890.12345", 1, "1234567890123456789012345", 4, "123456789012345678901.2345" },
    { "12345678901234567890.12345", 3, "1234567890123456789012345", 2, "12345678901234567890123.45" },
    { "12345678901234567890.12345", 9, "1234567890123456789012345", -4, "12345678901234567890123450000" },
    { "-99999999999999999999.99999", 0, "-9999999999999999999999999", 5, "-99999999999999999999.99999" },
    { "-99999999999999999999.99999", 1, "-9999999999999999999999999", 4, "-999999999999999999999.9999" },
    { "-99999999999999999999.99999", 3, "-9999999999999999999999999", 2, "-99999999999999999999999.99" },
    { "-99999999999999999999.99999", 9, "-9999999999999999999999999", -4, "-99999999999999999999999990000" },
    { "7", 0, "7", 0, "7" },
    { "7", 1, "7", -1, "70" },
    { "7", 3, "7", -3, "7000" },
    { "7", 9, "7", -9, "7000000000" },
    { "-7", 0, "-7", 0, "-7" },
    { "-7", 1, "-7", -1, "-70" },
    { "-7", 3, "-7", -3, "-7000" },
    { "-7", 9, "-7", -9, "-7000000000" },
    { "0.333333333333", 0, "333333333333", 12, "0.333333333333" },
    { "0.333333333333", 1, "333333333333", 11, "3.33333333333" },
    { "0.333333333333", 3, "333333333333", 9, "333.333333333" },
    { "0.333333333333", 9, "333333333333", 3, "333333333.333" },
    { "10.01", 0, "1001", 2, "10.01" },
    { "10.01", 1, "1001", 1, "100.1" },
    { "10.01", 3, "1001", -1, "10010" },
    { "10.01", 9, "1001", -7, "10010000000" },
    { "-10.01", 0, "-1001", 2, "-10.01" },
    { "-10.01", 1, "-1001", 1, "-100.1" },
    { "-10.01", 3, "-1001", -1, "-10010" },
    { "-10.01", 9, "-1001", -7, "-10010000000" },
    { "1.05", 0, "105", 2, "1.05" },
    { "1.05", 1, "105", 1, "10.5" },
    { "1.05", 3, "105", -1, "1050" },
    { "1.05", 9, "105", -7, "1050000000" },
    { "-1.05", 0, "-105", 2, "-1.05" },
    { "-1.05", 1, "-105", 1, "-10.5" },
    { "-1.05", 3, "-105", -1, "-1050" },
    { "-1.05", 9, "-105", -7, "-1050000000" },
    { "99999999999999999999999999999", 0, "99999999999999999999999999999", 0, "99999999999999999999999999999" },
    { "99999999999999999999999999999", 1, "99999999999999999999999999999", -1, "999999999999999999999999999990" },
    { "99999999999999999999999999999", 3, "99999999999999999999999999999", -3, "99999999999999999999999999999000" },
    { "99999999999999999999999999999", 9, "99999999999999999999999999999", -9, "99999999999999999999999999999000000000" },
    { "0.000000000000000000001", 0, "1", 21, "0.000000000000000000001" },
    { "0.000000000000000000001", 1, "1", 20, "0.00000000000000000001" },
    { "0.000000000000000000001", 3, "1", 18, "0.000000000000000001" },
    { "0.000000000000000000001", 9, "1", 12, "0.000000000001" },
    { "123.456", 0, "123456", 3, "123.456" },
    { "123.456", 1, "123456", 2, "1234.56" },
    { "123.456", 3, "123456", 0, "123456" },
    { "123.456", 9, "123456", -6, "123456000000" },
    { "-123.456", 0, "-123456", 3, "-123.456" },
    { "-123.456", 1, "-123456", 2, "-1234.56" },
    { "-123.456", 3, "-123456", 0, "-123456" },
    { "-123.456", 9, "-123456", -6, "-123456000000" },
    { "1.000", 0, "1000", 3, "1.000" },
    { "1.000", 1, "1000", 2, "10.00" },
    { "1.000", 3, "1000", 0, "1000" },
    { "1.000", 9, "1000", -6, "1000000000" },
    { "-1.000", 0, "-1000", 3, "-1.000" },
    { "-1.000", 1, "-1000", 2, "-10.00" },
    { "-1.000", 3, "-1000", 0, "-1000" },
    { "-1.000", 9, "-1000", -6, "-1000000000" },
    { "2", 0, "2", 0, "2" },
    { "2", 1, "2", -1, "20" },
    { "2", 3, "2", -3, "2000" },
    { "2", 9, "2", -9, "2000000000" },
    { "-2", 0, "-2", 0, "-2" },
    { "-2", 1, "-2", -1, "-20" },
    { "-2", 3, "-2", -3, "-2000" },
    { "-2", 9, "-2", -9, "-2000000000" },
    { "3", 0, "3", 0, "3" },
    { "3", 1, "3", -1, "30" },
    { "3", 3, "3", -3, "3000" },
    { "3", 9, "3", -9, "3000000000" },
    { "10", 0, "10", 0, "10" },
    { "10", 1, "10", -1, "100" },
    { "10", 3, "10", -3, "10000" },
    { "10", 9, "10", -9, "10000000000" },
};


static const BigDecimalUnaryCase kNegateCases[] = {
    { "0", "0", 0, "0" },
    { "0.00", "0", 2, "0.00" },
    { "1", "-1", 0, "-1" },
    { "-1", "1", 0, "1" },
    { "1.0", "-10", 1, "-1.0" },
    { "-1.00", "100", 2, "1.00" },
    { "0.1", "-1", 1, "-0.1" },
    { "-0.1", "1", 1, "0.1" },
    { "0.5", "-5", 1, "-0.5" },
    { "-0.5", "5", 1, "0.5" },
    { "1.5", "-15", 1, "-1.5" },
    { "-1.5", "15", 1, "1.5" },
    { "2.5", "-25", 1, "-2.5" },
    { "-2.5", "25", 1, "2.5" },
    { "3.14159", "-314159", 5, "-3.14159" },
    { "-3.14159", "314159", 5, "3.14159" },
    { "100", "-100", 0, "-100" },
    { "100.00", "-10000", 2, "-100.00" },
    { "0.000001", "-1", 6, "-0.000001" },
    { "-0.000001", "1", 6, "0.000001" },
    { "1E+3", "-1", -3, "-1000" },
    { "-1E-5", "1", 5, "0.00001" },
    { "2.675", "-2675", 3, "-2.675" },
    { "-2.675", "2675", 3, "2.675" },
    { "12345678901234567890.12345", "-1234567890123456789012345", 5, "-12345678901234567890.12345" },
    { "-99999999999999999999.99999", "9999999999999999999999999", 5, "99999999999999999999.99999" },
    { "7", "-7", 0, "-7" },
    { "-7", "7", 0, "7" },
    { "0.333333333333", "-333333333333", 12, "-0.333333333333" },
    { "10.01", "-1001", 2, "-10.01" },
    { "-10.01", "1001", 2, "10.01" },
    { "1.05", "-105", 2, "-1.05" },
    { "-1.05", "105", 2, "1.05" },
    { "99999999999999999999999999999", "-99999999999999999999999999999", 0, "-99999999999999999999999999999" },
    { "0.000000000000000000001", "-1", 21, "-0.000000000000000000001" },
    { "123.456", "-123456", 3, "-123.456" },
    { "-123.456", "123456", 3, "123.456" },
    { "1.000", "-1000", 3, "-1.000" },
    { "-1.000", "1000", 3, "1.000" },
    { "2", "-2", 0, "-2" },
    { "-2", "2", 0, "2" },
    { "3", "-3", 0, "-3" },
    { "10", "-10", 0, "-10" },
};

static const BigDecimalUnaryCase kAbsCases[] = {
    { "0", "0", 0, "0" },
    { "0.00", "0", 2, "0.00" },
    { "1", "1", 0, "1" },
    { "-1", "1", 0, "1" },
    { "1.0", "10", 1, "1.0" },
    { "-1.00", "100", 2, "1.00" },
    { "0.1", "1", 1, "0.1" },
    { "-0.1", "1", 1, "0.1" },
    { "0.5", "5", 1, "0.5" },
    { "-0.5", "5", 1, "0.5" },
    { "1.5", "15", 1, "1.5" },
    { "-1.5", "15", 1, "1.5" },
    { "2.5", "25", 1, "2.5" },
    { "-2.5", "25", 1, "2.5" },
    { "3.14159", "314159", 5, "3.14159" },
    { "-3.14159", "314159", 5, "3.14159" },
    { "100", "100", 0, "100" },
    { "100.00", "10000", 2, "100.00" },
    { "0.000001", "1", 6, "0.000001" },
    { "-0.000001", "1", 6, "0.000001" },
    { "1E+3", "1", -3, "1000" },
    { "-1E-5", "1", 5, "0.00001" },
    { "2.675", "2675", 3, "2.675" },
    { "-2.675", "2675", 3, "2.675" },
    { "12345678901234567890.12345", "1234567890123456789012345", 5, "12345678901234567890.12345" },
    { "-99999999999999999999.99999", "9999999999999999999999999", 5, "99999999999999999999.99999" },
    { "7", "7", 0, "7" },
    { "-7", "7", 0, "7" },
    { "0.333333333333", "333333333333", 12, "0.333333333333" },
    { "10.01", "1001", 2, "10.01" },
    { "-10.01", "1001", 2, "10.01" },
    { "1.05", "105", 2, "1.05" },
    { "-1.05", "105", 2, "1.05" },
    { "99999999999999999999999999999", "99999999999999999999999999999", 0, "99999999999999999999999999999" },
    { "0.000000000000000000001", "1", 21, "0.000000000000000000001" },
    { "123.456", "123456", 3, "123.456" },
    { "-123.456", "123456", 3, "123.456" },
    { "1.000", "1000", 3, "1.000" },
    { "-1.000", "1000", 3, "1.000" },
    { "2", "2", 0, "2" },
    { "-2", "2", 0, "2" },
    { "3", "3", 0, "3" },
    { "10", "10", 0, "10" },
};

static const BigDecimalUnaryCase kStripTrailingZerosCases[] = {
    { "0", "0", 0, "0" },
    { "0.00", "0", 2, "0.00" },
    { "1", "1", 0, "1" },
    { "-1", "-1", 0, "-1" },
    { "1.0", "1", 0, "1" },
    { "-1.00", "-1", 0, "-1" },
    { "0.1", "1", 1, "0.1" },
    { "-0.1", "-1", 1, "-0.1" },
    { "0.5", "5", 1, "0.5" },
    { "-0.5", "-5", 1, "-0.5" },
    { "1.5", "15", 1, "1.5" },
    { "-1.5", "-15", 1, "-1.5" },
    { "2.5", "25", 1, "2.5" },
    { "-2.5", "-25", 1, "-2.5" },
    { "3.14159", "314159", 5, "3.14159" },
    { "-3.14159", "-314159", 5, "-3.14159" },
    { "100", "1", -2, "100" },
    { "100.00", "1", -2, "100" },
    { "0.000001", "1", 6, "0.000001" },
    { "-0.000001", "-1", 6, "-0.000001" },
    { "1E+3", "1", -3, "1000" },
    { "-1E-5", "-1", 5, "-0.00001" },
    { "2.675", "2675", 3, "2.675" },
    { "-2.675", "-2675", 3, "-2.675" },
    { "12345678901234567890.12345", "1234567890123456789012345", 5, "12345678901234567890.12345" },
    { "-99999999999999999999.99999", "-9999999999999999999999999", 5, "-99999999999999999999.99999" },
    { "7", "7", 0, "7" },
    { "-7", "-7", 0, "-7" },
    { "0.333333333333", "333333333333", 12, "0.333333333333" },
    { "10.01", "1001", 2, "10.01" },
    { "-10.01", "-1001", 2, "-10.01" },
    { "1.05", "105", 2, "1.05" },
    { "-1.05", "-105", 2, "-1.05" },
    { "99999999999999999999999999999", "99999999999999999999999999999", 0, "99999999999999999999999999999" },
    { "0.000000000000000000001", "1", 21, "0.000000000000000000001" },
    { "123.456", "123456", 3, "123.456" },
    { "-123.456", "-123456", 3, "-123.456" },
    { "1.000", "1", 0, "1" },
    { "-1.000", "-1", 0, "-1" },
    { "2", "2", 0, "2" },
    { "-2", "-2", 0, "-2" },
    { "3", "3", 0, "3" },
    { "10", "1", -1, "10" },
};

static const BigDecimalPowCase kPowCases[] = {
    { "0", 0, "1", 0, "1" },
    { "0", 1, "0", 0, "0" },
    { "0", 2, "0", 0, "0" },
    { "0", 3, "0", 0, "0" },
    { "0.00", 0, "1", 0, "1" },
    { "0.00", 1, "0", 2, "0.00" },
    { "0.00", 2, "0", 4, "0.0000" },
    { "0.00", 3, "0", 6, "0.000000" },
    { "1", 0, "1", 0, "1" },
    { "1", 1, "1", 0, "1" },
    { "1", 2, "1", 0, "1" },
    { "1", 3, "1", 0, "1" },
    { "-1", 0, "1", 0, "1" },
    { "-1", 1, "-1", 0, "-1" },
    { "-1", 2, "1", 0, "1" },
    { "-1", 3, "-1", 0, "-1" },
    { "1.0", 0, "1", 0, "1" },
    { "1.0", 1, "10", 1, "1.0" },
    { "1.0", 2, "100", 2, "1.00" },
    { "1.0", 3, "1000", 3, "1.000" },
    { "-1.00", 0, "1", 0, "1" },
    { "-1.00", 1, "-100", 2, "-1.00" },
    { "-1.00", 2, "10000", 4, "1.0000" },
    { "-1.00", 3, "-1000000", 6, "-1.000000" },
    { "0.1", 0, "1", 0, "1" },
    { "0.1", 1, "1", 1, "0.1" },
    { "0.1", 2, "1", 2, "0.01" },
    { "0.1", 3, "1", 3, "0.001" },
    { "-0.1", 0, "1", 0, "1" },
    { "-0.1", 1, "-1", 1, "-0.1" },
    { "-0.1", 2, "1", 2, "0.01" },
    { "-0.1", 3, "-1", 3, "-0.001" },
    { "0.5", 0, "1", 0, "1" },
    { "0.5", 1, "5", 1, "0.5" },
    { "0.5", 2, "25", 2, "0.25" },
    { "0.5", 3, "125", 3, "0.125" },
    { "-0.5", 0, "1", 0, "1" },
    { "-0.5", 1, "-5", 1, "-0.5" },
    { "-0.5", 2, "25", 2, "0.25" },
    { "-0.5", 3, "-125", 3, "-0.125" },
    { "1.5", 0, "1", 0, "1" },
    { "1.5", 1, "15", 1, "1.5" },
    { "1.5", 2, "225", 2, "2.25" },
    { "1.5", 3, "3375", 3, "3.375" },
    { "-1.5", 0, "1", 0, "1" },
    { "-1.5", 1, "-15", 1, "-1.5" },
    { "-1.5", 2, "225", 2, "2.25" },
    { "-1.5", 3, "-3375", 3, "-3.375" },
    { "2.5", 0, "1", 0, "1" },
    { "2.5", 1, "25", 1, "2.5" },
    { "2.5", 2, "625", 2, "6.25" },
    { "2.5", 3, "15625", 3, "15.625" },
    { "-2.5", 0, "1", 0, "1" },
    { "-2.5", 1, "-25", 1, "-2.5" },
    { "-2.5", 2, "625", 2, "6.25" },
    { "-2.5", 3, "-15625", 3, "-15.625" },
    { "3.14159", 0, "1", 0, "1" },
    { "3.14159", 1, "314159", 5, "3.14159" },
    { "3.14159", 2, "98695877281", 10, "9.8695877281" },
    { "3.14159", 3, "31006198110721679", 15, "31.006198110721679" },
    { "-3.14159", 0, "1", 0, "1" },
    { "-3.14159", 1, "-314159", 5, "-3.14159" },
    { "-3.14159", 2, "98695877281", 10, "9.8695877281" },
    { "-3.14159", 3, "-31006198110721679", 15, "-31.006198110721679" },
    { "100", 0, "1", 0, "1" },
    { "100", 1, "100", 0, "100" },
    { "100", 2, "10000", 0, "10000" },
    { "100", 3, "1000000", 0, "1000000" },
    { "100.00", 0, "1", 0, "1" },
    { "100.00", 1, "10000", 2, "100.00" },
    { "100.00", 2, "100000000", 4, "10000.0000" },
    { "100.00", 3, "1000000000000", 6, "1000000.000000" },
    { "0.000001", 0, "1", 0, "1" },
    { "0.000001", 1, "1", 6, "0.000001" },
    { "0.000001", 2, "1", 12, "0.000000000001" },
    { "0.000001", 3, "1", 18, "0.000000000000000001" },
    { "-0.000001", 0, "1", 0, "1" },
    { "-0.000001", 1, "-1", 6, "-0.000001" },
    { "-0.000001", 2, "1", 12, "0.000000000001" },
    { "-0.000001", 3, "-1", 18, "-0.000000000000000001" },
};


//=== END GENERATED BIGDECIMAL CASES ===

TEST(BigDecimalTest, AddCaseTest)
{
    CheckBinary("add", kAddCases, BIGDECIMAL_CASE_COUNT(kAddCases),
        [](IBigDecimal* a, IBigDecimal* b, AutoPtr<IBigDecimal>& r) -> ECode {
            return a->Add(b, r);
        });
}

TEST(BigDecimalTest, SubtractCaseTest)
{
    CheckBinary("subtract", kSubtractCases, BIGDECIMAL_CASE_COUNT(kSubtractCases),
        [](IBigDecimal* a, IBigDecimal* b, AutoPtr<IBigDecimal>& r) -> ECode {
            return a->Subtract(b, r);
        });
}

TEST(BigDecimalTest, MultiplyCaseTest)
{
    CheckBinary("multiply", kMultiplyCases, BIGDECIMAL_CASE_COUNT(kMultiplyCases),
        [](IBigDecimal* a, IBigDecimal* b, AutoPtr<IBigDecimal>& r) -> ECode {
            return a->Multiply(b, r);
        });
}

TEST(BigDecimalTest, RemainderCaseTest)
{
    CheckBinary("remainder", kRemainderCases, BIGDECIMAL_CASE_COUNT(kRemainderCases),
        [](IBigDecimal* a, IBigDecimal* b, AutoPtr<IBigDecimal>& r) -> ECode {
            return a->Remainder(b, r);
        });
}

TEST(BigDecimalTest, DivideWithScaleCaseTest)
{
    for (Integer i = 0; i < BIGDECIMAL_CASE_COUNT(kDivideScaleCases); ++i) {
        const BigDecimalScaleCase& c = kDivideScaleCases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> b = MakeBigDecimal(c.b);
        AutoPtr<IBigDecimal> r;
        ECode ec = a->Divide(b, c.scale, c.mode, r);
        EXPECT_EQ(NOERROR, ec) << "divide(" << c.a << ", " << c.b << ", scale "
                               << c.scale << ")";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.expectedScale, c.plain,
                        String::Format("divide(%s, %s, %d)", c.a, c.b, c.scale));
    }
}

TEST(BigDecimalTest, DivideWithRoundingModeCaseTest)
{
    for (Integer i = 0; i < BIGDECIMAL_CASE_COUNT(kDivideModeCases); ++i) {
        const BigDecimalDivideModeCase& c = kDivideModeCases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> b = MakeBigDecimal(c.b);
        AutoPtr<IBigDecimal> r;
        ECode ec = a->Divide(b, c.mode, r);
        EXPECT_EQ(NOERROR, ec) << "divide(" << c.a << ", " << c.b << ", mode)";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.scale, c.plain,
                        String::Format("divide(%s, %s, rounding mode)", c.a, c.b));
    }
}

TEST(BigDecimalTest, DivideWithMathContextCaseTest)
{
    for (Integer i = 0; i < BIGDECIMAL_CASE_COUNT(kDivideContextCases); ++i) {
        const BigDecimalContextCase& c = kDivideContextCases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> b = MakeBigDecimal(c.b);
        AutoPtr<IMathContext> mc = MakeMathContext(c.precision, c.mode);
        AutoPtr<IBigDecimal> r;
        ECode ec = a->Divide(b, mc, r);
        EXPECT_EQ(NOERROR, ec) << "divide(" << c.a << ", " << c.b << ", mc " << c.precision
                               << ")";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.scale, c.plain,
                        String::Format("divide(%s, %s, mc(%d))", c.a, c.b, c.precision));
    }
}

TEST(BigDecimalTest, AddWithMathContextCaseTest)
{
    for (Integer i = 0; i < BIGDECIMAL_CASE_COUNT(kAddContextCases); ++i) {
        const BigDecimalContextCase& c = kAddContextCases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> b = MakeBigDecimal(c.b);
        AutoPtr<IMathContext> mc = MakeMathContext(c.precision, c.mode);
        AutoPtr<IBigDecimal> r;
        ECode ec = a->Add(b, mc, r);
        EXPECT_EQ(NOERROR, ec) << "add(" << c.a << ", " << c.b << ", mc)";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.scale, c.plain,
                        String::Format("add(%s, %s, mc(%d))", c.a, c.b, c.precision));
    }
}

TEST(BigDecimalTest, MultiplyWithMathContextCaseTest)
{
    for (Integer i = 0; i < BIGDECIMAL_CASE_COUNT(kMultiplyContextCases); ++i) {
        const BigDecimalContextCase& c = kMultiplyContextCases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> b = MakeBigDecimal(c.b);
        AutoPtr<IMathContext> mc = MakeMathContext(c.precision, c.mode);
        AutoPtr<IBigDecimal> r;
        ECode ec = a->Multiply(b, mc, r);
        EXPECT_EQ(NOERROR, ec) << "multiply(" << c.a << ", " << c.b << ", mc)";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.scale, c.plain,
                        String::Format("multiply(%s, %s, mc(%d))", c.a, c.b, c.precision));
    }
}

TEST(BigDecimalTest, SetScaleWithRoundingModeCaseTest)
{
    for (Integer i = 0; i < BIGDECIMAL_CASE_COUNT(kSetScaleCases); ++i) {
        const BigDecimalRoundCase& c = kSetScaleCases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> r;
        ECode ec = a->SetScale(c.scale, c.mode, r);
        EXPECT_EQ(NOERROR, ec) << "setScale(" << c.a << ", " << c.scale << ")";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.expectedScale, c.plain,
                        String::Format("setScale(%s, %d, mode)", c.a, c.scale));
    }
}

TEST(BigDecimalTest, SetScaleCaseTest)
{
    for (Integer i = 0; i < BIGDECIMAL_CASE_COUNT(kSetScalePlainCases); ++i) {
        const BigDecimalSetScaleCase& c = kSetScalePlainCases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> r;
        ECode ec = a->SetScale(c.scale, r);
        EXPECT_EQ(NOERROR, ec) << "setScale(" << c.a << ", " << c.scale << ")";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.expectedScale, c.plain,
                        String::Format("setScale(%s, %d)", c.a, c.scale));
    }
}

TEST(BigDecimalTest, MovePointLeftCaseTest)
{
    for (Integer i = 0; i < BIGDECIMAL_CASE_COUNT(kMovePointLeftCases); ++i) {
        const BigDecimalMoveCase& c = kMovePointLeftCases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> r;
        ECode ec = a->MovePointLeft(c.n, r);
        EXPECT_EQ(NOERROR, ec) << "movePointLeft(" << c.a << ", " << c.n << ")";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.scale, c.plain,
                        String::Format("movePointLeft(%s, %d)", c.a, c.n));
    }
}

TEST(BigDecimalTest, MovePointRightCaseTest)
{
    for (Integer i = 0; i < BIGDECIMAL_CASE_COUNT(kMovePointRightCases); ++i) {
        const BigDecimalMoveCase& c = kMovePointRightCases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> r;
        ECode ec = a->MovePointRight(c.n, r);
        EXPECT_EQ(NOERROR, ec) << "movePointRight(" << c.a << ", " << c.n << ")";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.scale, c.plain,
                        String::Format("movePointRight(%s, %d)", c.a, c.n));
    }
}

TEST(BigDecimalTest, ScaleByPowerOfTenCaseTest)
{
    for (Integer i = 0; i < BIGDECIMAL_CASE_COUNT(kScaleByPowerOfTenCases); ++i) {
        const BigDecimalMoveCase& c = kScaleByPowerOfTenCases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> r;
        ECode ec = a->ScaleByPowerOfTen(c.n, r);
        EXPECT_EQ(NOERROR, ec) << "scaleByPowerOfTen(" << c.a << ", " << c.n << ")";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.scale, c.plain,
                        String::Format("scaleByPowerOfTen(%s, %d)", c.a, c.n));
    }
}

TEST(BigDecimalTest, NegateCaseTest)
{
    CheckUnary("negate", kNegateCases, BIGDECIMAL_CASE_COUNT(kNegateCases),
        [](IBigDecimal* a, AutoPtr<IBigDecimal>& r) -> ECode {
            return a->Negate(r);
        });
}

TEST(BigDecimalTest, AbsCaseTest)
{
    CheckUnary("abs", kAbsCases, BIGDECIMAL_CASE_COUNT(kAbsCases),
        [](IBigDecimal* a, AutoPtr<IBigDecimal>& r) -> ECode {
            return a->Abs(r);
        });
}

TEST(BigDecimalTest, StripTrailingZerosCaseTest)
{
    CheckUnary("stripTrailingZeros", kStripTrailingZerosCases,
        BIGDECIMAL_CASE_COUNT(kStripTrailingZerosCases),
        [](IBigDecimal* a, AutoPtr<IBigDecimal>& r) -> ECode {
            return a->StripTrailingZeros(r);
        });
}

TEST(BigDecimalTest, PowCaseTest)
{
    for (Integer i = 0; i < BIGDECIMAL_CASE_COUNT(kPowCases); ++i) {
        const BigDecimalPowCase& c = kPowCases[i];
        AutoPtr<IBigDecimal> a = MakeBigDecimal(c.a);
        AutoPtr<IBigDecimal> r;
        ECode ec = a->Pow(c.n, r);
        EXPECT_EQ(NOERROR, ec) << "pow(" << c.a << ", " << c.n << ")";
        if (FAILED(ec)) continue;
        CheckBigDecimal(r, c.unscaled, c.scale, c.plain,
                        String::Format("pow(%s, %d)", c.a, c.n));
    }
}

TEST(BigDecimalTest, DivideByZeroTest)
{
    AutoPtr<IBigDecimal> a = MakeBigDecimal("1.5");
    AutoPtr<IBigDecimal> zero = MakeBigDecimal("0");
    AutoPtr<IBigDecimal> r;
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, a->Divide(zero, r));
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, a->Divide(zero, 2, RoundingMode::HALF_UP, r));
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, a->Divide(zero, RoundingMode::HALF_UP, r));
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, a->Remainder(zero, r));
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, a->DivideToIntegralValue(zero, r));

    AutoPtr<IMathContext> mc = MakeMathContext(5, RoundingMode::HALF_UP);
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, a->Divide(zero, mc, r));
}

TEST(BigDecimalTest, DivideNonTerminatingWithoutScaleTest)
{
    // One third has no end: without a scale or a rounding mode the answer is
    // refused instead of being invented.
    AutoPtr<IBigDecimal> a = MakeBigDecimal("1");
    AutoPtr<IBigDecimal> b = MakeBigDecimal("3");
    AutoPtr<IBigDecimal> r;
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, a->Divide(b, r));
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, a->Divide(b, RoundingMode::UNNECESSARY, r));
}

TEST(BigDecimalTest, SetScaleUnnecessaryTest)
{
    AutoPtr<IBigDecimal> a = MakeBigDecimal("1.23456");
    AutoPtr<IBigDecimal> r;
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, a->SetScale(2, RoundingMode::UNNECESSARY, r));
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, a->SetScale(2, r));

    AutoPtr<IBigDecimal> exact;
    EXPECT_EQ(NOERROR, a->SetScale(5, RoundingMode::UNNECESSARY, exact));
    String str;
    exact->ToPlainString(str);
    EXPECT_STREQ("1.23456", str.string());
}

TEST(BigDecimalTest, DivideToIntegralValueTest)
{
    // The integral part of the quotient, with the scale the dividend and the
    // divisor ask for.
    AutoPtr<IBigDecimal> a = MakeBigDecimal("10.0");
    AutoPtr<IBigDecimal> b = MakeBigDecimal("2.0");
    AutoPtr<IBigDecimal> r;
    EXPECT_EQ(NOERROR, a->DivideToIntegralValue(b, r));
    String str;
    r->ToPlainString(str);
    EXPECT_STREQ("5", str.string());

    AutoPtr<IBigDecimal> c = MakeBigDecimal("1.00");
    AutoPtr<IBigDecimal> d = MakeBigDecimal("0.1");
    EXPECT_EQ(NOERROR, c->DivideToIntegralValue(d, r));
    r->ToPlainString(str);
    EXPECT_STREQ("10.0", str.string());

    AutoPtr<IBigDecimal> e = MakeBigDecimal("-7.5");
    AutoPtr<IBigDecimal> f = MakeBigDecimal("2");
    // The integral part keeps the scale the dividend and the divisor ask for
    EXPECT_EQ(NOERROR, e->DivideToIntegralValue(f, r));
    r->ToPlainString(str);
    EXPECT_STREQ("-3.0", str.string());
}

TEST(BigDecimalTest, DivideAndRemainderTest)
{
    AutoPtr<IBigDecimal> a = MakeBigDecimal("7.5");
    AutoPtr<IBigDecimal> b = MakeBigDecimal("2.0");
    Array<IBigDecimal*> qr;
    Array<IBigDecimal*>* qrHeld = nullptr;
    ECode ec = a->DivideAndRemainder(b, &qrHeld);
    if (nullptr != qrHeld) { qr = *qrHeld; delete qrHeld; }
    EXPECT_EQ(NOERROR, ec);
    ASSERT_EQ(2, qr.GetLength());
    String quotient, remainder;
    qr[0]->ToPlainString(quotient);
    qr[1]->ToPlainString(remainder);
    EXPECT_STREQ("3", quotient.string());
    EXPECT_STREQ("1.5", remainder.string());
}

TEST(BigDecimalTest, PrecisionAndScaleTest)
{
    struct {
        const char* value;
        Integer precision;
        Integer scale;
        Integer signum;
    } cases[] = {
        { "0", 1, 0, 0 },
        { "0.000", 1, 3, 0 },
        { "0.0001", 1, 4, 1 },
        { "1", 1, 0, 1 },
        { "-1", 1, 0, -1 },
        { "1.00", 3, 2, 1 },
        { "-1.00", 3, 2, -1 },
        { "1E+3", 1, -3, 1 },
        { "-1E-5", 1, 5, -1 },
        { "123.456", 6, 3, 1 },
        { "-0.000001", 1, 6, -1 },
        { "99999999999999999999999999999", 29, 0, 1 },
    };
    for (Integer i = 0; i < (Integer)(sizeof(cases) / sizeof(cases[0])); ++i) {
        AutoPtr<IBigDecimal> bd = MakeBigDecimal(cases[i].value);
        Integer precision = -1, scale = -1, signum = -12345;
        bd->Precision(precision);
        bd->Scale(scale);
        bd->Signum(signum);
        EXPECT_EQ(cases[i].precision, precision) << "precision of " << cases[i].value;
        EXPECT_EQ(cases[i].scale, scale) << "scale of " << cases[i].value;
        EXPECT_EQ(cases[i].signum, signum) << "signum of " << cases[i].value;
    }
}

TEST(BigDecimalTest, CompareToCaseTest)
{
    struct {
        const char* a;
        const char* b;
        Integer expected;
    } cases[] = {
        { "0", "0", 0 },
        { "1", "1.0", 0 },
        { "1.0", "1.00", 0 },
        { "1", "2", -1 },
        { "2", "1", 1 },
        { "-1", "1", -1 },
        { "1", "-1", 1 },
        { "0.1", "0.10", 0 },
        { "1E+3", "1000", 0 },
        { "1E+3", "1000.0", 0 },
        { "-0.000001", "0", -1 },
        { "0", "-0.000001", 1 },
        { "99999999999999999999999999999", "1E+30", -1 },
    };
    for (Integer i = 0; i < (Integer)(sizeof(cases) / sizeof(cases[0])); ++i) {
        AutoPtr<IBigDecimal> a = MakeBigDecimal(cases[i].a);
        AutoPtr<IBigDecimal> b = MakeBigDecimal(cases[i].b);
        Integer cmp = -12345;
        ECode ec = IComparable::Probe(a)->CompareTo(b, cmp);
        EXPECT_EQ(NOERROR, ec);
        EXPECT_EQ(cases[i].expected, cmp) << "compareTo(" << cases[i].a << ", "
                                          << cases[i].b << ")";
    }
}

TEST(BigDecimalTest, MinMaxTest)
{
    AutoPtr<IBigDecimal> a = MakeBigDecimal("2.5");
    AutoPtr<IBigDecimal> b = MakeBigDecimal("2.50");
    AutoPtr<IBigDecimal> r;
    String str;

    EXPECT_EQ(NOERROR, a->Min(b, r));
    r->ToPlainString(str);
    EXPECT_STREQ("2.5", str.string());

    // The two values are equal, and the maximum of two equal values is this
    EXPECT_EQ(NOERROR, a->Max(b, r));
    r->ToPlainString(str);
    EXPECT_STREQ("2.5", str.string());
}

TEST(BigDecimalTest, ToBigIntegerTest)
{
    AutoPtr<IBigDecimal> a = MakeBigDecimal("123.456");
    AutoPtr<IBigInteger> bi;
    EXPECT_EQ(NOERROR, a->ToBigInteger(bi));
    String str = Object::ToString(bi);
    EXPECT_STREQ("123", str.string());

    // Nothing is lost when the value is a whole one.
    AutoPtr<IBigDecimal> b = MakeBigDecimal("1E+3");
    EXPECT_EQ(NOERROR, b->ToBigInteger(bi));
    str = Object::ToString(bi);
    EXPECT_STREQ("1000", str.string());

    // The fractional part is refused when it cannot be dropped.
    AutoPtr<IBigDecimal> c = MakeBigDecimal("1E-3");
    EXPECT_EQ(E_ARITHMETIC_EXCEPTION, c->ToBigIntegerExact(bi));
}

TEST(BigDecimalTest, ToBigIntegerExactTest)
{
    AutoPtr<IBigDecimal> a = MakeBigDecimal("1E+3");
    AutoPtr<IBigInteger> bi;
    EXPECT_EQ(NOERROR, a->ToBigIntegerExact(bi));
    String str = Object::ToString(bi);
    EXPECT_STREQ("1000", str.string());

    AutoPtr<IBigDecimal> b = MakeBigDecimal("-2.00");
    EXPECT_EQ(NOERROR, b->ToBigIntegerExact(bi));
    str = Object::ToString(bi);
    EXPECT_STREQ("-2", str.string());
}


// ---------------------------------------------------------------------------
// What a null argument is answered with.
//
// These are ports of methods that read straight through the argument they are
// given: java/math/BigDecimal.java:837 reads subtrahend.scale, :1283 and :1420
// read mc.getPrecision(), and :1646 does the same in pow. Handed nothing, each
// of them throws NullPointerException there; what happened here was a fall.
// ---------------------------------------------------------------------------

TEST(BigDecimalTest, SubtractHandedNothingToSubtract)
{
    AutoPtr<IBigDecimal> a = MakeBigDecimal("-2.00");
    AutoPtr<IBigDecimal> b = MakeBigDecimal("-1.00");
    ASSERT_TRUE(nullptr != a.Get());
    ASSERT_TRUE(nullptr != b.Get());

    AutoPtr<IBigDecimal> result;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              a->Subtract(nullptr, result));

    AutoPtr<IInterface> mcObj;
    ASSERT_EQ(NOERROR, CMathContext::New(5, como::math::IID_IMathContext,
                                         (IInterface**)&mcObj));
    AutoPtr<IMathContext> mc = IMathContext::Probe(mcObj);
    ASSERT_TRUE(nullptr != mc.Get());

    AutoPtr<IBigDecimal> withMc;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              a->Subtract(nullptr, mc, withMc));

    // Given a subtrahend, both still answer.
    EXPECT_EQ(NOERROR, a->Subtract(b, result));
    EXPECT_EQ(NOERROR, a->Subtract(b, mc, withMc));
}

TEST(BigDecimalTest, HandedNoMathContext)
{
    AutoPtr<IBigDecimal> a = MakeBigDecimal("10.00");
    AutoPtr<IBigDecimal> b = MakeBigDecimal("3.00");
    ASSERT_TRUE(nullptr != a.Get());
    ASSERT_TRUE(nullptr != b.Get());

    AutoPtr<IBigDecimal> quot, integral;
    AutoPtr<IBigDecimal> value;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              a->Divide(b, (IMathContext*)nullptr, quot));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              a->DivideToIntegralValue(b, (IMathContext*)nullptr, integral));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
              a->Pow(2, (IMathContext*)nullptr, value));

    AutoPtr<IInterface> mcObj;
    ASSERT_EQ(NOERROR, CMathContext::New(5, como::math::IID_IMathContext,
                                         (IInterface**)&mcObj));
    AutoPtr<IMathContext> mc = IMathContext::Probe(mcObj);
    ASSERT_TRUE(nullptr != mc.Get());

    EXPECT_EQ(NOERROR, a->Divide(b, mc, quot));
    EXPECT_EQ(NOERROR, a->DivideToIntegralValue(b, mc, integral));
    EXPECT_EQ(NOERROR, a->Pow(2, mc, value));
}


//-------------------------------------------------------------------------
// What java answers to a run of steps over one BigDecimal, every answer being
// the text java writes, the scale, the signum and the unscaled value, joined
// by a '#'.
//-------------------------------------------------------------------------

/** One row of the table below. */
struct WhatJavaAnsweredOfADecimal {
    const char* spec;
    const char* answers;
};

/** The rounding mode a row names. */
static RoundingMode ModeNamed(
    /* [in] */ const String& name)
{
    if (name.Equals("UP")) {
        return RoundingMode::UP;
    }
    if (name.Equals("DOWN")) {
        return RoundingMode::DOWN;
    }
    if (name.Equals("CEILING")) {
        return RoundingMode::CEILING;
    }
    if (name.Equals("FLOOR")) {
        return RoundingMode::FLOOR;
    }
    if (name.Equals("HALF_DOWN")) {
        return RoundingMode::HALF_DOWN;
    }
    if (name.Equals("HALF_EVEN")) {
        return RoundingMode::HALF_EVEN;
    }
    if (name.Equals("UNNECESSARY")) {
        return RoundingMode::UNNECESSARY;
    }
    return RoundingMode::HALF_UP;
}

/** A context of that many digits, which is the one java makes by default. */
static AutoPtr<IMathContext> ContextOf(
    /* [in] */ Integer precision)
{
    AutoPtr<IMathContext> mc;
    CMathContext::New(precision, RoundingMode::HALF_UP, IID_IMathContext,
            (IInterface**)&mc);
    return mc;
}

/** The four things every answer of this table says about a value. */
static String OfADecimal(
    /* [in] */ IBigDecimal* value)
{
    if (nullptr == value) {
        return String("~");
    }

    Integer scale = 0;
    value->Scale(scale);
    Integer signum = 0;
    value->Signum(signum);

    String digits("");
    AutoPtr<IBigInteger> unscaled;
    if (SUCCEEDED(value->UnscaledValue(unscaled)) && (unscaled != nullptr)) {
        unscaled->ToString(10, digits);
    }

    return Object::ToString(value) + String("#") + String::Format("%d", scale) +
           String("#") + String::Format("%d", signum) + String("#") + digits;
}

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal(
    /* [in] */ ECode ec)
{
    if (ec == E_ARITHMETIC_EXCEPTION) {
        return String("!ArithmeticException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    return String::Format("!%d", ec);
}

/** One step, answering the value the run has reached. */
static AutoPtr<IBigDecimal> StepOfADecimal(
    /* [in] */ IBigDecimal* cur,
    /* [in] */ const String& step,
    /* [in, out] */ String& answer)
{
    Integer colon = step.IndexOf(":");
    String op = (colon < 0) ? step : step.Substring(0, colon);
    String rest = (colon < 0) ? String("")
                              : step.Substring(colon + 1, step.GetLength());
    Integer comma = rest.IndexOf(",");
    String first = (comma < 0) ? rest : rest.Substring(0, comma);
    String second = (comma < 0) ? String("")
                                : rest.Substring(comma + 1, rest.GetLength());
    Integer secondComma = second.IndexOf(",");

    AutoPtr<IBigDecimal> made;
    AutoPtr<IBigDecimal> answer0;
    ECode ec = NOERROR;

    if (op.Equals("n")) {
        ec = CBigDecimal::New(first, IID_IBigDecimal, (IInterface**)&made);
        if (FAILED(ec)) {
            answer = NameOfTheRefusal(ec);
            return nullptr;
        }
        answer = OfADecimal(made);
        return made;
    }

    if (nullptr == cur) {
        answer = String("!NullPointerException");
        return nullptr;
    }

    AutoPtr<IBigDecimal> other;
    if (!op.Equals("neg") && !op.Equals("abs") && !op.Equals("strip") &&
        !op.Equals("tointexact") && !op.Equals("tobigint") &&
        !op.Equals("lexact") && !op.Equals("sexact") && !op.Equals("prec") &&
        !op.Equals("ulp") && !op.Equals("signum") && !op.Equals("scale") &&
        !op.Equals("unscaled") && !op.Equals("plain") && !op.Equals("eng") &&
        !op.Equals("set") && !op.Equals("sets") && !op.Equals("setu") &&
        !op.Equals("round") && !op.Equals("mpl") && !op.Equals("mpr") &&
        !op.Equals("sbp") && !op.Equals("pow") && !op.Equals("powmc") &&
        !op.Equals("negmc") && !op.Equals("absmc") && !op.Equals("plusmc")) {
        ec = CBigDecimal::New(first, IID_IBigDecimal, (IInterface**)&other);
        if (FAILED(ec)) {
            answer = NameOfTheRefusal(ec);
            return nullptr;
        }
    }

    if (op.Equals("add")) {
        ec = cur->Add(other, answer0);
    }
    else if (op.Equals("addmc")) {
        ec = cur->Add(other, ContextOf(atoi(second.string())), answer0);
    }
    else if (op.Equals("sub")) {
        ec = cur->Subtract(other, answer0);
    }
    else if (op.Equals("submc")) {
        ec = cur->Subtract(other, ContextOf(atoi(second.string())), answer0);
    }
    else if (op.Equals("mul")) {
        ec = cur->Multiply(other, answer0);
    }
    else if (op.Equals("mulmc")) {
        ec = cur->Multiply(other, ContextOf(atoi(second.string())), answer0);
    }
    else if (op.Equals("div")) {
        ec = cur->Divide(other, answer0);
    }
    else if (op.Equals("divmc")) {
        ec = cur->Divide(other, ContextOf(atoi(second.string())), answer0);
    }
    else if (op.Equals("divr")) {
        ec = cur->Divide(other, ModeNamed(second), answer0);
    }
    else if (op.Equals("divs")) {
        ec = cur->Divide(other, atoi(second.Substring(0, secondComma).string()),
                ModeNamed(second.Substring(secondComma + 1, second.GetLength())),
                answer0);
    }
    else if (op.Equals("divi")) {
        ec = cur->DivideToIntegralValue(other, answer0);
    }
    else if (op.Equals("divimc")) {
        ec = cur->DivideToIntegralValue(other, ContextOf(atoi(second.string())),
                answer0);
    }
    else if (op.Equals("rem")) {
        ec = cur->Remainder(other, answer0);
    }
    else if (op.Equals("divrem")) {
        Array<IBigDecimal*>* held = nullptr;
        ec = cur->DivideAndRemainder(other, &held);
        AutoPtr<IBigDecimal> quotient;
        AutoPtr<IBigDecimal> remainder;
        if (SUCCEEDED(ec) && (held != nullptr)) {
            quotient = (*held)[0];
            remainder = (*held)[1];
            delete held;
        }
        if (FAILED(ec)) {
            answer = NameOfTheRefusal(ec);
            return nullptr;
        }
        answer = OfADecimal(quotient) + String(",") + OfADecimal(remainder);
        return quotient;
    }
    else if (op.Equals("neg")) {
        ec = cur->Negate(answer0);
    }
    else if (op.Equals("negmc")) {
        ec = cur->Negate(ContextOf(atoi(rest.string())), answer0);
    }
    else if (op.Equals("abs")) {
        ec = cur->Abs(answer0);
    }
    else if (op.Equals("absmc")) {
        ec = cur->Abs(ContextOf(atoi(rest.string())), answer0);
    }
    else if (op.Equals("plusmc")) {
        ec = cur->Plus(ContextOf(atoi(rest.string())), answer0);
    }
    else if (op.Equals("pow")) {
        ec = cur->Pow(atoi(rest.string()), answer0);
    }
    else if (op.Equals("powmc")) {
        ec = cur->Pow(atoi(first.string()), ContextOf(atoi(second.string())),
                answer0);
    }
    else if (op.Equals("set")) {
        ec = cur->SetScale(atoi(rest.string()), answer0);
    }
    else if (op.Equals("sets") || op.Equals("round")) {
        ec = cur->SetScale(atoi(first.string()), ModeNamed(second), answer0);
    }
    else if (op.Equals("setu")) {
        ec = cur->SetScale(atoi(rest.string()), RoundingMode::UNNECESSARY, answer0);
    }
    else if (op.Equals("strip")) {
        ec = cur->StripTrailingZeros(answer0);
    }
    else if (op.Equals("mpl")) {
        ec = cur->MovePointLeft(atoi(rest.string()), answer0);
    }
    else if (op.Equals("mpr")) {
        ec = cur->MovePointRight(atoi(rest.string()), answer0);
    }
    else if (op.Equals("sbp")) {
        ec = cur->ScaleByPowerOfTen(atoi(rest.string()), answer0);
    }
    else if (op.Equals("max")) {
        ec = cur->Max(other, answer0);
    }
    else if (op.Equals("min")) {
        ec = cur->Min(other, answer0);
    }
    else if (op.Equals("tointexact")) {
        Integer value = 0;
        ec = cur->IntegerValueExact(value);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", value);
            return cur;
        }
    }
    else if (op.Equals("lexact")) {
        Long value = 0;
        ec = cur->LongValueExact(value);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%lld", value);
            return cur;
        }
    }
    else if (op.Equals("sexact")) {
        Short value = 0;
        ec = cur->ShortValueExact(value);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", (Integer)value);
            return cur;
        }
    }
    else if (op.Equals("tobigint")) {
        AutoPtr<IBigInteger> whole;
        ec = cur->ToBigInteger(whole);
        if (SUCCEEDED(ec)) {
            String digits;
            whole->ToString(10, digits);
            answer = digits;
            return cur;
        }
    }
    else if (op.Equals("cmp")) {
        AutoPtr<IComparable> mine = IComparable::Probe(cur);
        if (mine == nullptr) {
            answer = String("!ClassCastException");
            return cur;
        }
        Integer result = 0;
        ec = mine->CompareTo(other, result);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", result);
            return cur;
        }
    }
    else if (op.Equals("eq")) {
        answer = Object::Equals(cur, other.Get()) ? String("true") : String("false");
        return cur;
    }
    else if (op.Equals("prec")) {
        Integer precision = 0;
        ec = cur->Precision(precision);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", precision);
            return cur;
        }
    }
    else if (op.Equals("signum")) {
        Integer value = 0;
        ec = cur->Signum(value);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", value);
            return cur;
        }
    }
    else if (op.Equals("scale")) {
        Integer value = 0;
        ec = cur->Scale(value);
        if (SUCCEEDED(ec)) {
            answer = String::Format("%d", value);
            return cur;
        }
    }
    else if (op.Equals("unscaled")) {
        AutoPtr<IBigInteger> whole;
        ec = cur->UnscaledValue(whole);
        if (SUCCEEDED(ec)) {
            String digits;
            whole->ToString(10, digits);
            answer = digits;
            return cur;
        }
    }
    else if (op.Equals("plain")) {
        String text;
        ec = cur->ToPlainString(text);
        if (SUCCEEDED(ec)) {
            answer = text;
            return cur;
        }
    }
    else if (op.Equals("eng")) {
        String text;
        ec = cur->ToEngineeringString(text);
        if (SUCCEEDED(ec)) {
            answer = text;
            return cur;
        }
    }
    else if (op.Equals("ulp")) {
        ec = cur->Ulp(answer0);
    }
    else {
        answer = String("!RuntimeException");
        return cur;
    }

    if (FAILED(ec)) {
        answer = NameOfTheRefusal(ec);
        return cur;
    }

    answer = OfADecimal(answer0);
    return answer0;
}

/** One scripted run, the steps being the ones the java probe takes. */
static String AskOfADecimal(
    /* [in] */ const char* row)
{
    String out;
    String all(row);
    AutoPtr<IBigDecimal> cur;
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
        AutoPtr<IBigDecimal> next = StepOfADecimal(cur, step, answer);
        cur = next;

        if (out.GetLength() > 0) {
            out += String("|");
        }
        out += answer;
    }
    return out;
}

static const WhatJavaAnsweredOfADecimal JAVA_ANSWERED_OF_A_DECIMAL[] = {
    { "n:0", "0#0#0#0" },
    { "n:0.00", "0.00#2#0#0" },
    { "n:-0.0", "0.0#1#0#0" },
    { "n:1.5", "1.5#1#1#15" },
    { "n:1.500", "1.500#3#1#1500" },
    { "n:12345", "12345#0#1#12345" },
    { "n:1e10", "1E+10#-10#1#1" },
    { "n:1e-10", "1E-10#10#1#1" },
    { "n:0.00000120", "0.00000120#8#1#120" },
    { "n:1234567.891", "1234567.891#3#1#1234567891" },
    { "n:-12345678901234567890.123", "-12345678901234567890.123#3#-1#-12345678901234567890123" },
    { "n:1E+3;plain", "1E+3#-3#1#1|1000" },
    { "n:1E+3;eng", "1E+3#-3#1#1|1E+3" },
    { "n:0.0000012;plain", "0.0000012#7#1#12|0.0000012" },
    { "n:0.5;add:0.5", "0.5#1#1#5|1.0#1#1#10" },
    { "n:1.5;add:2.25", "1.5#1#1#15|3.75#2#1#375" },
    { "n:1.5;addmc:2.25,2", "1.5#1#1#15|3.8#1#1#38" },
    { "n:1.5;addmc:2.25,3", "1.5#1#1#15|3.75#2#1#375" },
    { "n:1.5;sub:2.25", "1.5#1#1#15|-0.75#2#-1#-75" },
    { "n:1.5;submc:2.25,1", "1.5#1#1#15|-0.8#1#-1#-8" },
    { "n:1.5;mul:2.5", "1.5#1#1#15|3.75#2#1#375" },
    { "n:1.5;mulmc:2.5,1", "1.5#1#1#15|4#0#1#4" },
    { "n:0.00;add:0", "0.00#2#0#0|0.00#2#0#0" },
    { "n:1;div:3", "1#0#1#1|!ArithmeticException" },
    { "n:1;div:4", "1#0#1#1|0.25#2#1#25" },
    { "n:1;divmc:3,5", "1#0#1#1|0.33333#5#1#33333" },
    { "n:1;divr:3,HALF_UP", "1#0#1#1|0#0#0#0" },
    { "n:1;divs:3,2,HALF_UP", "1#0#1#1|0.33#2#1#33" },
    { "n:10;divi:3", "10#0#1#10|3#0#1#3" },
    { "n:10;divimc:3,1", "10#0#1#10|3#0#1#3" },
    { "n:10;rem:3", "10#0#1#10|1#0#1#1" },
    { "n:10;divrem:3", "10#0#1#10|3#0#1#3,1#0#1#1" },
    { "n:-10;divrem:3", "-10#0#-1#-10|-3#0#-1#-3,-1#0#-1#-1" },
    { "n:1.5;neg", "1.5#1#1#15|-1.5#1#-1#-15" },
    { "n:-1.5;abs", "-1.5#1#-1#-15|1.5#1#1#15" },
    { "n:1.5;negmc:1", "1.5#1#1#15|-2#0#-1#-2" },
    { "n:1.5;absmc:1", "1.5#1#1#15|2#0#1#2" },
    { "n:1.5;pow:2", "1.5#1#1#15|2.25#2#1#225" },
    { "n:1.5;powmc:2,1", "1.5#1#1#15|2#0#1#2" },
    { "n:2;pow:-1", "2#0#1#2|!ArithmeticException" },
    { "n:1.2345;set:2", "1.2345#4#1#12345|!ArithmeticException" },
    { "n:1.235;sets:2,HALF_UP", "1.235#3#1#1235|1.24#2#1#124" },
    { "n:1.235;sets:2,HALF_EVEN", "1.235#3#1#1235|1.24#2#1#124" },
    { "n:1.5;setu:2", "1.5#1#1#15|1.50#2#1#150" },
    { "n:1.45;round:1,HALF_UP", "1.45#2#1#145|1.5#1#1#15" },
    { "n:1.500;strip", "1.500#3#1#1500|1.5#1#1#15" },
    { "n:1.05;strip", "1.05#2#1#105|1.05#2#1#105" },
    { "n:1E+3;mpr:0", "1E+3#-3#1#1|1E+3#-3#1#1" },
    { "n:1E+3;mpl:0", "1E+3#-3#1#1|1E+3#-3#1#1" },
    { "n:1E-3;mpr:4", "0.001#3#1#1|10#0#1#10" },
    { "n:1E-3;mpl:-4", "0.001#3#1#1|10#0#1#10" },
    { "n:15E+2;mpr:-1", "1.5E+3#-2#1#15|150#0#1#150" },
    { "n:15E+2;mpl:9", "1.5E+3#-2#1#15|0.0000015#7#1#15" },
    { "n:0E+3;mpr:0", "0E+3#-3#0#0|0E+3#-3#0#0" },
    { "n:0E+3;mpr:2", "0E+3#-3#0#0|0#0#0#0" },
    { "n:1.5;mpl:2", "1.5#1#1#15|0.015#3#1#15" },
    { "n:1.5;mpr:2", "1.5#1#1#15|150#0#1#150" },
    { "n:1.5;sbp:2", "1.5#1#1#15|1.5E+2#-1#1#15" },
    { "n:1.5;sbp:-2", "1.5#1#1#15|0.015#3#1#15" },
    { "n:1.9;tointexact", "1.9#1#1#19|!ArithmeticException" },
    { "n:1.9;tobigint", "1.9#1#1#19|1" },
    { "n:1.5;lexact", "1.5#1#1#15|!ArithmeticException" },
    { "n:1.5;sexact", "1.5#1#1#15|!ArithmeticException" },
    { "n:2;lexact", "2#0#1#2|2" },
    { "n:1.0;cmp:1", "1.0#1#1#10|0" },
    { "n:1.0;eq:1", "1.0#1#1#10|false" },
    { "n:1.0;max:1", "1.0#1#1#10|1.0#1#1#10" },
    { "n:1.0;min:1", "1.0#1#1#10|1.0#1#1#10" },
    { "n:1.50;prec", "1.50#2#1#150|3" },
    { "n:1.5;ulp", "1.5#1#1#15|0.1#1#1#1" },
    { "n:0.00;signum", "0.00#2#0#0|0" },
    { "n:123.45;unscaled", "123.45#2#1#12345|12345" },
    { "n:1E+3;scale", "1E+3#-3#1#1|-3" },
    { "n:2;plusmc:1", "2#0#1#2|2#0#1#2" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_DECIMAL \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_DECIMAL) / \
               sizeof(JAVA_ANSWERED_OF_A_DECIMAL[0])))

TEST(BigDecimalTest, WhatJavaAnswersToEachOfTheseRunsOfSteps)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_DECIMAL;  i++) {
        String got = AskOfADecimal(JAVA_ANSWERED_OF_A_DECIMAL[i].spec);
        EXPECT_STREQ(JAVA_ANSWERED_OF_A_DECIMAL[i].answers, got.string())
                << "the run: " << JAVA_ANSWERED_OF_A_DECIMAL[i].spec;
    }
}

/** What java answers as the count of each of these, scale and all. */
struct BigDecimalHashCase {
    const char* value;
    Integer hash;
};

static const BigDecimalHashCase kJavaAnsweredOfADecimalHash[] = {
    { "0", 0 },
    { "0.00", 2 },
    { "1", 31 },
    { "1.0", 311 },
    { "1.00", 3102 },
    { "-1.0", -309 },
    { "0.000001", 37 },
    { "1E-7", 38 },
    { "2.5", 776 },
    { "100", 3100 },
    { "1000.00", 3100002 },
    { "1E+400", -369 },
    { "-1E-400", 369 },
    { "123456789012345678901234567890", -748148569 },
    { "123456789012345678901234567890.12345", 1497695748 }
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_DECIMAL_HASH \
    ((Integer)(sizeof(kJavaAnsweredOfADecimalHash) / \
               sizeof(kJavaAnsweredOfADecimalHash[0])))

TEST(BigDecimalTest, WhatJavaAnswersAsTheCountOfItself)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_DECIMAL_HASH;  i++) {
        AutoPtr<IBigDecimal> value;
        ECode ec = CBigDecimal::New(String(kJavaAnsweredOfADecimalHash[i].value),
                IID_IBigDecimal, (IInterface**)&value);
        EXPECT_EQ(NOERROR, ec) << "the value: " << kJavaAnsweredOfADecimalHash[i].value;
        if (ec != NOERROR) {
            continue;
        }
        Long hash = -1;
        EXPECT_EQ(NOERROR, IObject::Probe(value.Get())->GetHashCode(hash));
        EXPECT_EQ(kJavaAnsweredOfADecimalHash[i].hash, (Integer)hash)
                << "the value: " << kJavaAnsweredOfADecimalHash[i].value;
    }
    // The count carries the scale: "1" and "1.0" are not equal (java's equals
    // looks at value *and* scale) and they do not count the same; "1.0" made
    // twice is one count.
    AutoPtr<IBigDecimal> plain;
    AutoPtr<IBigDecimal> oneZero;
    AutoPtr<IBigDecimal> oneZeroAgain;
    CBigDecimal::New(String("1"), IID_IBigDecimal, (IInterface**)&plain);
    CBigDecimal::New(String("1.0"), IID_IBigDecimal, (IInterface**)&oneZero);
    CBigDecimal::New(String("1.0"), IID_IBigDecimal, (IInterface**)&oneZeroAgain);
    Long plainHash = 0;
    Long zeroHash = 0;
    Long againHash = 0;
    ASSERT_EQ(NOERROR, IObject::Probe(plain.Get())->GetHashCode(plainHash));
    ASSERT_EQ(NOERROR, IObject::Probe(oneZero.Get())->GetHashCode(zeroHash));
    ASSERT_EQ(NOERROR, IObject::Probe(oneZeroAgain.Get())->GetHashCode(againHash));
    EXPECT_EQ(zeroHash, againHash);
    EXPECT_NE(plainHash, zeroHash);
    Boolean equal = true;
    ASSERT_EQ(NOERROR, IObject::Probe(oneZeroAgain.Get())->Equals(oneZero.Get(), equal));
    EXPECT_TRUE(equal);
    ASSERT_EQ(NOERROR, IObject::Probe(oneZero.Get())->Equals(plain.Get(), equal));
    EXPECT_FALSE(equal);
}


int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

//-------------------------------------------------------------------------
// What java answers of the rounding of a BigDecimal and of its writings.
//
// The rounding is asked twice for every row: once with the mode named, which
// always answers, and once with the mode left out, which answers only when no
// figure has to be dropped. That is where the two ways of asking part company.
//-------------------------------------------------------------------------

/** One way of asking and what java answered. */
struct AnsweredOfARoundingRun {
    const char* kind;
    const char* spec;
    const char* answers;
};

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal116(
    /* [in] */ ECode ec)
{
    if (ec == E_ARITHMETIC_EXCEPTION) {
        return String("!ArithmeticException");
    }
    if (ec == como::core::E_NUMBER_FORMAT_EXCEPTION) {
        return String("!NumberFormatException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** A number made from its text, or null when this side will not make one. */
static AutoPtr<IBigDecimal> MadeOfTheText116(
    /* [in] */ const String& text,
    /* [out] */ ECode& ec)
{
    AutoPtr<IBigDecimal> made;
    ec = CBigDecimal::New(text, IID_IBigDecimal, (IInterface**)&made);
    if (FAILED(ec)) {
        return nullptr;
    }
    return made;
}

/** What a result reads as, with its scale and its precision beside it. */
static String WithScaleAndPrecision116(
    /* [in] */ IBigDecimal* value)
{
    // the printed form is the object's own, the context carries only the
    // reading of it
    AutoPtr<IObject> face = IObject::Probe(value);
    String said;
    if (FAILED(face->ToString(said))) {
        return String("!NoSuchElementException");
    }
    Integer scale = 0;
    Integer precision = 0;
    if (FAILED(value->Scale(scale)) || FAILED(value->Precision(precision))) {
        return said + String("|!NoSuchElementException");
    }
    return said + String::Format("|%d|%d", scale, precision);
}

/** The nine figures of a text as a number. */
static Integer NumberInTheSpec116(
    /* [in] */ const String& text)
{
    return (Integer)strtol(text.string(), nullptr, 10);
}

/** One answer of a run, the text of it being built as we go. */
static void Add116(
    /* [in, out] */ std::vector<String>& answers,
    /* [in] */ Boolean done,
    /* [in] */ ECode ec,
    /* [in] */ const String& said)
{
    answers.push_back(done ? said : NameOfTheRefusal116(ec));
}

/** What java answers of one row. */
static String AskOfARoundingRun116(
    /* [in] */ const char* kind,
    /* [in] */ const String& spec)
{
    std::vector<String> answers;
    ECode ec = NOERROR;

    if (String(kind).Equals("S")) {
        // text|scale|mode: with the mode named, and with it left out
        Integer bar = spec.IndexOf("|");
        Integer second = spec.IndexOf("|", bar + 1);
        String text = spec.Substring(0, bar);
        Integer scale = NumberInTheSpec116(spec.Substring(bar + 1, second));
        Integer mode = NumberInTheSpec116(
                spec.Substring(second + 1, spec.GetLength()));

        AutoPtr<IBigDecimal> made = MadeOfTheText116(text, ec);
        if (made == nullptr) {
            answers.push_back(NameOfTheRefusal116(ec));
            answers.push_back(NameOfTheRefusal116(ec));
            return answers[0] + String("|") + answers[1];
        }

        AutoPtr<IBigDecimal> rounded;
        ec = made->SetScale(scale, (Integer)mode, rounded);
        Add116(answers, SUCCEEDED(ec) && (rounded != nullptr), ec,
                (rounded == nullptr) ? String("") : WithScaleAndPrecision116(rounded.Get()));

        // the second asking reads the number alone: java prints it, and there
        // is no scale and precision beside it to compare
        AutoPtr<IBigDecimal> plain;
        ec = made->SetScale(scale, plain);
        String printed;
        if (SUCCEEDED(ec) && (plain != nullptr)) {
            IObject::Probe(plain.Get())->ToString(printed);
        }
        Add116(answers, SUCCEEDED(ec) && (plain != nullptr), ec, printed);

        return answers[0] + String("|") + answers[1];
    }

    if (String(kind).Equals("D")) {
        Integer bar = spec.IndexOf("|");
        AutoPtr<IBigDecimal> one = MadeOfTheText116(spec.Substring(0, bar), ec);
        AutoPtr<IBigDecimal> other = MadeOfTheText116(
                spec.Substring(bar + 1, spec.GetLength()), ec);
        if ((one == nullptr) || (other == nullptr)) {
            return NameOfTheRefusal116(ec);
        }
        AutoPtr<IBigDecimal> result;
        ec = one->Divide(other, result);
        String printed;
        if (SUCCEEDED(ec) && (result != nullptr)) {
            IObject::Probe(result.Get())->ToString(printed);
        }
        return (SUCCEEDED(ec) && (result != nullptr)) ? printed
                : NameOfTheRefusal116(ec);
    }

    if (String(kind).Equals("E")) {
        Integer bar = spec.IndexOf("|");
        Integer second = spec.IndexOf("|", bar + 1);
        Integer third = spec.IndexOf("|", second + 1);
        AutoPtr<IBigDecimal> one = MadeOfTheText116(spec.Substring(0, bar), ec);
        AutoPtr<IBigDecimal> other = MadeOfTheText116(
                spec.Substring(bar + 1, second), ec);
        Integer scale = NumberInTheSpec116(spec.Substring(second + 1, third));
        Integer mode = NumberInTheSpec116(
                spec.Substring(third + 1, spec.GetLength()));
        if ((one == nullptr) || (other == nullptr)) {
            return NameOfTheRefusal116(ec);
        }
        AutoPtr<IBigDecimal> result;
        ec = one->Divide(other, scale, (Integer)mode, result);
        String printed;
        if (SUCCEEDED(ec) && (result != nullptr)) {
            IObject::Probe(result.Get())->ToString(printed);
        }
        return (SUCCEEDED(ec) && (result != nullptr)) ? printed
                : NameOfTheRefusal116(ec);
    }

    if (String(kind).Equals("W")) {
        AutoPtr<IBigDecimal> made = MadeOfTheText116(spec, ec);
        if (made == nullptr) {
            return NameOfTheRefusal116(ec);
        }
        String plain;
        String engineering;
        String printed;
        ec = made->ToPlainString(plain);
        Add116(answers, SUCCEEDED(ec), ec, plain);
        ec = made->ToEngineeringString(engineering);
        Add116(answers, SUCCEEDED(ec), ec, engineering);
        ec = IObject::Probe(made.Get())->ToString(printed);
        Add116(answers, SUCCEEDED(ec), ec, printed);
        return answers[0] + String("|") + answers[1] + String("|") + answers[2];
    }

    if (String(kind).Equals("M")) {
        Integer bar = spec.IndexOf("|");
        AutoPtr<IBigDecimal> made = MadeOfTheText116(spec.Substring(0, bar), ec);
        Integer n = NumberInTheSpec116(
                spec.Substring(bar + 1, spec.GetLength()));
        if (made == nullptr) {
            return NameOfTheRefusal116(ec);
        }
        AutoPtr<IBigDecimal> left;
        AutoPtr<IBigDecimal> right;
        String leftText;
        String rightText;
        ec = made->MovePointLeft(n, left);
        if (SUCCEEDED(ec) && (left != nullptr)) {
            IObject::Probe(left.Get())->ToString(leftText);
        }
        else {
            leftText = NameOfTheRefusal116(ec);
        }
        ec = made->MovePointRight(n, right);
        if (SUCCEEDED(ec) && (right != nullptr)) {
            IObject::Probe(right.Get())->ToString(rightText);
        }
        else {
            rightText = NameOfTheRefusal116(ec);
        }
        return leftText + String("|") + rightText;
    }

    return String("!RuntimeException");
}

static const AnsweredOfARoundingRun JAVA_ANSWERED_OF_A_ROUNDING_RUN[] = {
    { "S", "1.005|2|4", "1.01|2|3|!ArithmeticException" },
    { "S", "1.005|2|5", "1.00|2|3|!ArithmeticException" },
    { "S", "1.005|2|6", "1.00|2|3|!ArithmeticException" },
    { "S", "-1.005|2|4", "-1.01|2|3|!ArithmeticException" },
    { "S", "-1.005|2|6", "-1.00|2|3|!ArithmeticException" },
    { "S", "2.5|0|4", "3|0|1|!ArithmeticException" },
    { "S", "2.5|0|6", "2|0|1|!ArithmeticException" },
    { "S", "-2.5|0|4", "-3|0|1|!ArithmeticException" },
    { "S", "-2.5|0|3", "-3|0|1|!ArithmeticException" },
    { "S", "2.5|0|0", "3|0|1|!ArithmeticException" },
    { "S", "2.5|0|1", "2|0|1|!ArithmeticException" },
    { "S", "2.5|0|2", "3|0|1|!ArithmeticException" },
    { "S", "2.5|0|7", "!ArithmeticException|!ArithmeticException" },
    { "S", "0.125|2|4", "0.13|2|2|!ArithmeticException" },
    { "S", "0.125|2|5", "0.12|2|2|!ArithmeticException" },
    { "S", "0.125|2|6", "0.12|2|2|!ArithmeticException" },
    { "S", "999.99|0|0", "1000|0|4|!ArithmeticException" },
    { "S", "999.99|0|1", "999|0|3|!ArithmeticException" },
    { "S", "-999.99|0|2", "-999|0|3|!ArithmeticException" },
    { "S", "-999.99|0|3", "-1000|0|4|!ArithmeticException" },
    { "S", "1234.5678|2|6", "1234.57|2|6|!ArithmeticException" },
    { "S", "1234.5678|-2|4", "1.2E+3|-2|2|!ArithmeticException" },
    { "S", "1E+10|2|4", "10000000000.00|2|13|10000000000.00" },
    { "S", "1E-10|2|4", "0.00|2|1|!ArithmeticException" },
    { "S", "0.000|-2|4", "0E+2|-2|1|0E+2" },
    { "S", "-0.000|2|4", "0.00|2|1|0.00" },
    { "S", "1|0|7", "1|0|1|1" },
    { "D", "1|2", "0.5" },
    { "D", "1|3", "!ArithmeticException" },
    { "D", "10|4", "2.5" },
    { "D", "100|8", "12.5" },
    { "D", "2.5|0.5", "5" },
    { "D", "1|0", "!ArithmeticException" },
    { "D", "0|5", "0" },
    { "D", "-1|3", "!ArithmeticException" },
    { "D", "1E+10|3", "!ArithmeticException" },
    { "D", "12345678901234567890|2", "6172839450617283945" },
    { "E", "1|3|5|4", "0.33333" },
    { "E", "1|3|5|5", "0.33333" },
    { "E", "1|3|5|6", "0.33333" },
    { "E", "1|3|5|0", "0.33334" },
    { "E", "1|3|5|1", "0.33333" },
    { "E", "1|3|5|2", "0.33334" },
    { "E", "1|3|5|3", "0.33333" },
    { "E", "1|3|5|7", "!ArithmeticException" },
    { "E", "-1|3|2|4", "-0.33" },
    { "E", "2|3|0|6", "1" },
    { "E", "1|0|5|4", "!ArithmeticException" },
    { "E", "10|4|3|4", "2.500" },
    { "W", "0", "0|0|0" },
    { "W", "0.00", "0.00|0.00|0.00" },
    { "W", "-0.00", "0.00|0.00|0.00" },
    { "W", "1", "1|1|1" },
    { "W", "-1", "-1|-1|-1" },
    { "W", "1.5", "1.5|1.5|1.5" },
    { "W", "1E+10", "10000000000|10E+9|1E+10" },
    { "W", "1E-10", "0.0000000001|100E-12|1E-10" },
    { "W", "1.23E+7", "12300000|12.3E+6|1.23E+7" },
    { "W", "1.23E-7", "0.000000123|123E-9|1.23E-7" },
    { "W", "12345678901234567890", "12345678901234567890|12345678901234567890|12345678901234567890" },
    { "W", "0.000001", "0.000001|0.000001|0.000001" },
    { "W", "1000000", "1000000|1000000|1000000" },
    { "W", "100000000000000000000", "100000000000000000000|100000000000000000000|100000000000000000000" },
    { "W", "1E+100", "10000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000|10E+99|1E+100" },
    { "W", "-1E-100", "-0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001|-100E-102|-1E-100" },
    { "M", "1|3", "0.001|1000" },
    { "M", "1|-3", "1000|0.001" },
    { "M", "123.456|2", "1.23456|12345.6" },
    { "M", "123.456|-2", "12345.6|1.23456" },
    { "M", "0|5", "0.00000|0" },
    { "M", "1E+10|5", "100000|1000000000000000" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_ROUNDING_RUN \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_ROUNDING_RUN) / \
               sizeof(JAVA_ANSWERED_OF_A_ROUNDING_RUN[0])))

TEST(BigDecimalTest, WhatJavaAnswersOfEachRoundingAndOfEachWriting)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_ROUNDING_RUN;  i++) {
        const AnsweredOfARoundingRun& row = JAVA_ANSWERED_OF_A_ROUNDING_RUN[i];
        String got = AskOfARoundingRun116(row.kind, String(row.spec));
        EXPECT_STREQ(row.answers, got.string())
                << "the run: " << row.kind << " " << row.spec;
    }
}


//-------------------------------------------------------------------------
// What java answers of the powers of a BigDecimal, of the five exact
// narrowings, of the whole part and the remainder of a division, of the
// trailing figures taken off, of a move by powers of ten, and of its ulp.
//
// The exact narrowings are the interesting half: each of them answers only
// when the number is a whole number that fits the kind, and refuses the same
// number for one kind while taking it for a wider one.
//-------------------------------------------------------------------------

/** One way of asking and what java answered. */
struct AnsweredOfAPowerRun {
    const char* kind;
    const char* spec;
    const char* answers;
};

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal117(
    /* [in] */ ECode ec)
{
    if (ec == E_ARITHMETIC_EXCEPTION) {
        return String("!ArithmeticException");
    }
    if (ec == como::core::E_NUMBER_FORMAT_EXCEPTION) {
        return String("!NumberFormatException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** A number made from its text. */
static AutoPtr<IBigDecimal> MadeOfTheText117(
    /* [in] */ const String& text,
    /* [out] */ ECode& ec)
{
    AutoPtr<IBigDecimal> made;
    ec = CBigDecimal::New(text, IID_IBigDecimal, (IInterface**)&made);
    if (FAILED(ec)) {
        return nullptr;
    }
    return made;
}

/** The printed form of a number. */
static String Printed117(
    /* [in] */ IBigDecimal* value)
{
    String said;
    IObject::Probe(value)->ToString(said);
    return said;
}

/** The number a text names, after the work the kind asks for. */
static Integer NumberInTheSpec117(
    /* [in] */ const String& text)
{
    return (Integer)strtol(text.string(), nullptr, 10);
}

/** What java answers of one row. */
static String AskOfAPowerRun117(
    /* [in] */ const char* kind,
    /* [in] */ const String& spec)
{
    ECode ec = NOERROR;
    String said;

    if (String(kind).Equals("P")) {
        Integer bar = spec.IndexOf("|");
        AutoPtr<IBigDecimal> made = MadeOfTheText117(spec.Substring(0, bar), ec);
        Integer n = NumberInTheSpec117(
                spec.Substring(bar + 1, spec.GetLength()));
        if (made == nullptr) {
            return NameOfTheRefusal117(ec);
        }
        AutoPtr<IBigDecimal> result;
        ec = made->Pow(n, result);
        return (SUCCEEDED(ec) && (result != nullptr)) ? Printed117(result.Get())
                : NameOfTheRefusal117(ec);
    }

    if (String(kind).Equals("X")) {
        AutoPtr<IBigDecimal> made = MadeOfTheText117(spec, ec);
        if (made == nullptr) {
            return NameOfTheRefusal117(ec);
        }
        std::vector<String> answers;
        Byte small = 0;
        Short shorter = 0;
        Integer narrow = 0;
        Long wide = 0;

        ec = made->ByteValueExact(small);
        answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)small)
                : NameOfTheRefusal117(ec));
        ec = made->ShortValueExact(shorter);
        answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)shorter)
                : NameOfTheRefusal117(ec));
        ec = made->IntegerValueExact(narrow);
        answers.push_back(SUCCEEDED(ec) ? String::Format("%d", narrow)
                : NameOfTheRefusal117(ec));
        ec = made->LongValueExact(wide);
        answers.push_back(SUCCEEDED(ec) ? String::Format("%lld", wide)
                : NameOfTheRefusal117(ec));

        return answers[0] + String("|") + answers[1] + String("|") + answers[2]
                + String("|") + answers[3];
    }

    if (String(kind).Equals("I")) {
        Integer bar = spec.IndexOf("|");
        AutoPtr<IBigDecimal> one = MadeOfTheText117(spec.Substring(0, bar), ec);
        AutoPtr<IBigDecimal> other = MadeOfTheText117(
                spec.Substring(bar + 1, spec.GetLength()), ec);
        if ((one == nullptr) || (other == nullptr)) {
            return NameOfTheRefusal117(ec);
        }
        AutoPtr<IBigDecimal> whole;
        AutoPtr<IBigDecimal> left;
        String wholeText;
        String leftText;
        ec = one->DivideToIntegralValue(other, whole);
        if (SUCCEEDED(ec) && (whole != nullptr)) {
            wholeText = Printed117(whole.Get());
        }
        else {
            wholeText = NameOfTheRefusal117(ec);
        }
        ec = one->Remainder(other, left);
        if (SUCCEEDED(ec) && (left != nullptr)) {
            leftText = Printed117(left.Get());
        }
        else {
            leftText = NameOfTheRefusal117(ec);
        }
        return wholeText + String("|") + leftText;
    }

    if (String(kind).Equals("Z")) {
        AutoPtr<IBigDecimal> made = MadeOfTheText117(spec, ec);
        if (made == nullptr) {
            return NameOfTheRefusal117(ec);
        }
        AutoPtr<IBigDecimal> trimmed;
        ec = made->StripTrailingZeros(trimmed);
        if (FAILED(ec) || (trimmed == nullptr)) {
            return NameOfTheRefusal117(ec);
        }
        Integer scale = 0;
        Integer precision = 0;
        trimmed->Scale(scale);
        trimmed->Precision(precision);
        return Printed117(trimmed.Get()) + String::Format("|%d|%d", scale, precision);
    }

    if (String(kind).Equals("T")) {
        Integer bar = spec.IndexOf("|");
        AutoPtr<IBigDecimal> made = MadeOfTheText117(spec.Substring(0, bar), ec);
        Integer n = NumberInTheSpec117(
                spec.Substring(bar + 1, spec.GetLength()));
        if (made == nullptr) {
            return NameOfTheRefusal117(ec);
        }
        AutoPtr<IBigDecimal> result;
        ec = made->ScaleByPowerOfTen(n, result);
        return (SUCCEEDED(ec) && (result != nullptr)) ? Printed117(result.Get())
                : NameOfTheRefusal117(ec);
    }

    if (String(kind).Equals("U")) {
        AutoPtr<IBigDecimal> made = MadeOfTheText117(spec, ec);
        if (made == nullptr) {
            return NameOfTheRefusal117(ec);
        }
        AutoPtr<IBigDecimal> result;
        ec = made->Ulp(result);
        return (SUCCEEDED(ec) && (result != nullptr)) ? Printed117(result.Get())
                : NameOfTheRefusal117(ec);
    }

    return String("!RuntimeException");
}

static const AnsweredOfAPowerRun JAVA_ANSWERED_OF_A_POWER_RUN[] = {
    { "P", "2|0", "1" },
    { "P", "2|1", "2" },
    { "P", "2|10", "1024" },
    { "P", "-2|3", "-8" },
    { "P", "-2|2", "4" },
    { "P", "0|0", "1" },
    { "P", "0|3", "0" },
    { "P", "0|-1", "!ArithmeticException" },
    { "P", "2|-1", "!ArithmeticException" },
    { "P", "1.5|3", "3.375" },
    { "P", "-1.5|2", "2.25" },
    { "P", "10|5", "100000" },
    { "P", "1|100", "1" },
    { "P", "0.1|2", "0.01" },
    { "X", "0", "0|0|0|0" },
    { "X", "1", "1|1|1|1" },
    { "X", "-1", "-1|-1|-1|-1" },
    { "X", "127", "127|127|127|127" },
    { "X", "128", "!ArithmeticException|128|128|128" },
    { "X", "-128", "-128|-128|-128|-128" },
    { "X", "-129", "!ArithmeticException|-129|-129|-129" },
    { "X", "32767", "!ArithmeticException|32767|32767|32767" },
    { "X", "32768", "!ArithmeticException|!ArithmeticException|32768|32768" },
    { "X", "2147483647", "!ArithmeticException|!ArithmeticException|2147483647|2147483647" },
    { "X", "2147483648", "!ArithmeticException|!ArithmeticException|!ArithmeticException|2147483648" },
    { "X", "9223372036854775807", "!ArithmeticException|!ArithmeticException|!ArithmeticException|9223372036854775807" },
    { "X", "1.0", "1|1|1|1" },
    { "X", "1.5", "!ArithmeticException|!ArithmeticException|!ArithmeticException|!ArithmeticException" },
    { "X", "1E+2", "100|100|100|100" },
    { "X", "0.00", "0|0|0|0" },
    { "I", "7|2", "3|1" },
    { "I", "-7|2", "-3|-1" },
    { "I", "7|-2", "-3|1" },
    { "I", "-7|-2", "3|-1" },
    { "I", "7.5|2", "3.0|1.5" },
    { "I", "1|0.3", "3|0.1" },
    { "I", "100|7", "14|2" },
    { "I", "0|5", "0|0" },
    { "I", "-1|3", "0|-1" },
    { "I", "12345678901234567890|7", "1763668414462081127|1" },
    { "Z", "1.00", "1|0|1" },
    { "Z", "100", "1E+2|-2|1" },
    { "Z", "1E+3", "1E+3|-3|1" },
    { "Z", "0.10", "0.1|1|1" },
    { "Z", "123.4500", "123.45|2|5" },
    { "Z", "1000.000", "1E+3|-3|1" },
    { "T", "1.23|3", "1.23E+3" },
    { "T", "1.23|-3", "0.00123" },
    { "T", "123|2", "1.23E+4" },
    { "T", "0|5", "0E+5" },
    { "T", "1E+5|-2", "1E+3" },
    { "U", "1", "1" },
    { "U", "1.0", "0.1" },
    { "U", "0", "1" },
    { "U", "-1", "1" },
    { "U", "1E+5", "1E+5" },
    { "U", "0.001", "0.001" },
    { "U", "1.00", "0.01" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_POWER_RUN \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_POWER_RUN) / \
               sizeof(JAVA_ANSWERED_OF_A_POWER_RUN[0])))

/**
 * A zero that is trimmed: java answers BigDecimal.ZERO, so "0.000" comes back
 * as "0" with the scale 0 and the precision 1. The source this library is a
 * port of keeps the number exactly as it stands instead, and says why in a
 * comment of its own ("Preserve RI compatibility, so BigDecimal.equals, which
 * checks value and scale, continues to work"). The two rows that would show it
 * are therefore left out of the table above and the choice is kept here; it is
 * written up in the migration document.
 */
TEST(BigDecimalTest, AZeroKeepsWhatItStandsAsWhenTrimmedHere)
{
    AutoPtr<IBigDecimal> zero;
    ASSERT_EQ(NOERROR, CBigDecimal::New(String("0.000"), IID_IBigDecimal,
            (IInterface**)&zero));

    AutoPtr<IBigDecimal> trimmed;
    ASSERT_EQ(NOERROR, zero->StripTrailingZeros(trimmed));
    ASSERT_NE(nullptr, trimmed.Get());

    String said;
    IObject::Probe(trimmed.Get())->ToString(said);
    EXPECT_STREQ("0.000", said.string());

    Integer scale = 0;
    Integer precision = 0;
    trimmed->Scale(scale);
    trimmed->Precision(precision);
    EXPECT_EQ(3, scale);
    EXPECT_EQ(1, precision);
}

TEST(BigDecimalTest, WhatJavaAnswersOfEachPowerAndOfEachExactNarrowing)
{
    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_POWER_RUN;  i++) {
        const AnsweredOfAPowerRun& row = JAVA_ANSWERED_OF_A_POWER_RUN[i];
        String got = AskOfAPowerRun117(row.kind, String(row.spec));
        EXPECT_STREQ(row.answers, got.string())
                << "the run: " << row.kind << " " << row.spec;
    }
}

