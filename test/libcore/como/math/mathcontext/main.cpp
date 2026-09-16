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

// The standard contexts of the MathContext class (GetDECIMAL32() and friends)
// are not reachable from a client: nothing in the tree calls them and the
// class is not exported from libcore.so, so the settings they stand for are
// built here through the coclass instead.
#include "como.io.ISerializable.h"
#include "como.math.CBigDecimal.h"
#include "como.math.CMathContext.h"
#include "como.math.IBigDecimal.h"
#include "como.math.IMathContext.h"
#include <comoobj.h>
#include <comosp.h>
#include <gtest/gtest.h>

using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::IInterface;
using como::Object;
using como::io::IID_ISerializable;
using como::io::ISerializable;
using como::math::CBigDecimal;
using como::math::CMathContext;
using como::math::IBigDecimal;
using como::math::IID_IBigDecimal;
using como::math::IID_IMathContext;
using como::math::IMathContext;
using como::math::RoundingMode;

static const RoundingMode ALL_ROUNDING_MODES[] = {
    RoundingMode::UP,
    RoundingMode::DOWN,
    RoundingMode::CEILING,
    RoundingMode::FLOOR,
    RoundingMode::HALF_UP,
    RoundingMode::HALF_DOWN,
    RoundingMode::HALF_EVEN,
    RoundingMode::UNNECESSARY,
};

static void AssertContext(
    /* [in] */ IMathContext* mc,
    /* [in] */ Integer precision,
    /* [in] */ RoundingMode roundingMode)
{
    ASSERT_TRUE(mc != nullptr);

    Integer actualPrecision = -1;
    ASSERT_EQ(NOERROR, mc->GetPrecision(actualPrecision));
    EXPECT_EQ(precision, actualPrecision);

    RoundingMode actualRoundingMode = static_cast<RoundingMode>(-1);
    ASSERT_EQ(NOERROR, mc->GetRoundingMode(actualRoundingMode));
    EXPECT_EQ(roundingMode, actualRoundingMode);
}

static AutoPtr<IMathContext> NewContext(
    /* [in] */ Integer precision,
    /* [in] */ RoundingMode roundingMode)
{
    AutoPtr<IMathContext> mc;
    EXPECT_EQ(NOERROR, CMathContext::New(
            precision, roundingMode, IID_IMathContext, (IInterface**)&mc));
    return mc;
}

static AutoPtr<IBigDecimal> NewBigDecimal(
    /* [in] */ const String& value)
{
    AutoPtr<IBigDecimal> bd;
    EXPECT_EQ(NOERROR, CBigDecimal::New(
            value, IID_IBigDecimal, (IInterface**)&bd));
    return bd;
}

// The settings of java.math.MathContext.DECIMAL32 / DECIMAL64 / DECIMAL128 /
// UNLIMITED, which the coclass can be asked for.
static AutoPtr<IMathContext> DECIMAL32()
{
    return NewContext(7, RoundingMode::HALF_EVEN);
}

static AutoPtr<IMathContext> DECIMAL64()
{
    return NewContext(16, RoundingMode::HALF_EVEN);
}

static AutoPtr<IMathContext> DECIMAL128()
{
    return NewContext(34, RoundingMode::HALF_EVEN);
}

static AutoPtr<IMathContext> UNLIMITED()
{
    return NewContext(0, RoundingMode::HALF_UP);
}

TEST(MathContextTest, ConstructorWithPrecisionOnlyKeepsHalfUp)
{
    AutoPtr<IMathContext> mc;
    ASSERT_EQ(NOERROR, CMathContext::New(
            9, IID_IMathContext, (IInterface**)&mc));
    AssertContext(mc, 9, RoundingMode::HALF_UP);
}

TEST(MathContextTest, ConstructorWithPrecisionAndRoundingMode)
{
    for (RoundingMode mode : ALL_ROUNDING_MODES) {
        AssertContext(NewContext(17, mode), 17, mode);
    }
}

TEST(MathContextTest, PrecisionZeroIsAllowed)
{
    AssertContext(NewContext(0, RoundingMode::HALF_UP), 0, RoundingMode::HALF_UP);
    AssertContext(NewContext(0, RoundingMode::UNNECESSARY), 0, RoundingMode::UNNECESSARY);
}

TEST(MathContextTest, ConstructorRejectsNegativePrecision)
{
    AutoPtr<IMathContext> mc;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CMathContext::New(
            -1, IID_IMathContext, (IInterface**)&mc));
    EXPECT_TRUE(mc == nullptr);

    mc = nullptr;
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CMathContext::New(
            -1, RoundingMode::HALF_UP, IID_IMathContext, (IInterface**)&mc));
    EXPECT_TRUE(mc == nullptr);
}

TEST(MathContextTest, ConstructorFromText)
{
    AutoPtr<IMathContext> mc;
    ASSERT_EQ(NOERROR, CMathContext::New(
            String("precision=34 roundingMode=HALF_EVEN"),
            IID_IMathContext, (IInterface**)&mc));
    AssertContext(mc, 34, RoundingMode::HALF_EVEN);

    mc = nullptr;
    ASSERT_EQ(NOERROR, CMathContext::New(
            String("precision=0 roundingMode=UNNECESSARY"),
            IID_IMathContext, (IInterface**)&mc));
    AssertContext(mc, 0, RoundingMode::UNNECESSARY);

    struct {
        const char* name;
        RoundingMode mode;
    } modes[] = {
        { "UP", RoundingMode::UP },
        { "DOWN", RoundingMode::DOWN },
        { "CEILING", RoundingMode::CEILING },
        { "FLOOR", RoundingMode::FLOOR },
        { "HALF_UP", RoundingMode::HALF_UP },
        { "HALF_DOWN", RoundingMode::HALF_DOWN },
        { "HALF_EVEN", RoundingMode::HALF_EVEN },
        { "UNNECESSARY", RoundingMode::UNNECESSARY },
    };

    for (auto& m : modes) {
        mc = nullptr;
        String text = String("precision=12 roundingMode=") + m.name;
        ASSERT_EQ(NOERROR, CMathContext::New(
                text, IID_IMathContext, (IInterface**)&mc)) << text.string();
        AssertContext(mc, 12, m.mode);
    }
}

TEST(MathContextTest, ConstructorFromTextRejectsMalformedText)
{
    const char* badTexts[] = {
        "",
        "precision=7",
        "7",
        "34HALF_UP",
        "roundingMode=HALF_UP",
        "precision=7 roundingMode=",
        "precision= roundingMode=HALF_UP",
        "precision=x roundingMode=HALF_UP",
        "precision=7x roundingMode=HALF_UP",
        "precision=7 roundingMode=NO_SUCH_MODE",
        "precision=-1 roundingMode=HALF_UP",
        "precision=7 roundingMode=HALF_UP trailing",
    };

    for (const char* text : badTexts) {
        AutoPtr<IMathContext> mc;
        EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, CMathContext::New(
                String(text), IID_IMathContext, (IInterface**)&mc))
                << "text: " << text;
        EXPECT_TRUE(mc == nullptr) << "text: " << text;
    }
}

TEST(MathContextTest, TextContextEqualsBuiltContext)
{
    AutoPtr<IMathContext> fromText;
    ASSERT_EQ(NOERROR, CMathContext::New(
            String("precision=7 roundingMode=HALF_EVEN"),
            IID_IMathContext, (IInterface**)&fromText));

    Boolean same;
    ASSERT_EQ(NOERROR, IObject::Probe(fromText)->Equals(
            DECIMAL32(), same));
    EXPECT_TRUE(same);
}

TEST(MathContextTest, InterfacesAreProbeable)
{
    AutoPtr<IMathContext> mc = NewContext(5, RoundingMode::CEILING);
    ASSERT_TRUE(mc != nullptr);

    EXPECT_TRUE(IMathContext::Probe(mc) != nullptr);
    EXPECT_TRUE(ISerializable::Probe(mc) != nullptr);
    EXPECT_TRUE(mc->Probe(IID_ISerializable) != nullptr);
    EXPECT_TRUE(mc->Probe(IID_IMathContext) != nullptr);
}

TEST(MathContextTest, Equals)
{
    AutoPtr<IMathContext> a = NewContext(7, RoundingMode::HALF_EVEN);
    AutoPtr<IMathContext> sameAsA = NewContext(7, RoundingMode::HALF_EVEN);
    AutoPtr<IMathContext> otherPrecision = NewContext(8, RoundingMode::HALF_EVEN);
    AutoPtr<IMathContext> otherRounding = NewContext(7, RoundingMode::HALF_UP);
    AutoPtr<IBigDecimal> notAContext = NewBigDecimal(String("7"));

    Boolean same;
    EXPECT_TRUE(Object::Equals(a, sameAsA));
    EXPECT_FALSE(Object::Equals(a, otherPrecision));
    EXPECT_FALSE(Object::Equals(a, otherRounding));
    EXPECT_FALSE(Object::Equals(a, notAContext));

    ASSERT_EQ(NOERROR, IObject::Probe(a)->Equals(nullptr, same));
    EXPECT_FALSE(same);

    // Equality is reflexive and does not depend on the object identity.
    ASSERT_EQ(NOERROR, IObject::Probe(a)->Equals(a, same));
    EXPECT_TRUE(same);
}

TEST(MathContextTest, GetHashCode)
{
    AutoPtr<IMathContext> a = NewContext(7, RoundingMode::HALF_EVEN);
    AutoPtr<IMathContext> sameAsA = NewContext(7, RoundingMode::HALF_EVEN);
    AutoPtr<IMathContext> other = NewContext(7, RoundingMode::HALF_UP);

    Long hashA, hashSameAsA, hashOther, hashAgain;
    ASSERT_EQ(NOERROR, IObject::Probe(a)->GetHashCode(hashA));
    ASSERT_EQ(NOERROR, IObject::Probe(sameAsA)->GetHashCode(hashSameAsA));
    ASSERT_EQ(NOERROR, IObject::Probe(other)->GetHashCode(hashOther));

    EXPECT_EQ(hashA, hashSameAsA);
    EXPECT_NE(hashA, hashOther);

    ASSERT_EQ(NOERROR, IObject::Probe(a)->GetHashCode(hashAgain));
    EXPECT_EQ(hashA, hashAgain);
}

TEST(MathContextTest, ToString)
{
    EXPECT_STREQ("precision=7 roundingMode=6",
            Object::ToString(DECIMAL32()).string());
    EXPECT_STREQ("precision=16 roundingMode=6",
            Object::ToString(DECIMAL64()).string());
    EXPECT_STREQ("precision=34 roundingMode=6",
            Object::ToString(DECIMAL128()).string());
    EXPECT_STREQ("precision=0 roundingMode=4",
            Object::ToString(UNLIMITED()).string());
    EXPECT_STREQ("precision=3 roundingMode=0",
            Object::ToString(NewContext(3, RoundingMode::UP)).string());
}

TEST(MathContextTest, StandardContexts)
{
    AssertContext(DECIMAL32(), 7, RoundingMode::HALF_EVEN);
    AssertContext(DECIMAL64(), 16, RoundingMode::HALF_EVEN);
    AssertContext(DECIMAL128(), 34, RoundingMode::HALF_EVEN);
    AssertContext(UNLIMITED(), 0, RoundingMode::HALF_UP);

    // Two contexts of the same settings are equal however they were built.
    Boolean same;
    ASSERT_EQ(NOERROR, IObject::Probe(DECIMAL64())->Equals(DECIMAL64(), same));
    EXPECT_TRUE(same);
    ASSERT_EQ(NOERROR, IObject::Probe(DECIMAL32())->Equals(DECIMAL128(), same));
    EXPECT_FALSE(same);
}

TEST(MathContextTest, BigDecimalRoundUsesTheContext)
{
    AutoPtr<IBigDecimal> twoAndAHalf = NewBigDecimal(String("2.5"));
    AutoPtr<IBigDecimal> minusTwoAndAHalf = NewBigDecimal(String("-2.5"));
    AutoPtr<IBigDecimal> nines = NewBigDecimal(String("0.999999999999999"));

    AutoPtr<IBigDecimal> rounded;
    ASSERT_EQ(NOERROR, twoAndAHalf->Round(
            NewContext(1, RoundingMode::HALF_EVEN), rounded));
    EXPECT_STREQ("2", Object::ToString(rounded).string());

    rounded = nullptr;
    ASSERT_EQ(NOERROR, twoAndAHalf->Round(
            NewContext(1, RoundingMode::HALF_UP), rounded));
    EXPECT_STREQ("3", Object::ToString(rounded).string());

    rounded = nullptr;
    ASSERT_EQ(NOERROR, minusTwoAndAHalf->Round(
            NewContext(1, RoundingMode::HALF_UP), rounded));
    EXPECT_STREQ("-3", Object::ToString(rounded).string());

    rounded = nullptr;
    ASSERT_EQ(NOERROR, minusTwoAndAHalf->Round(
            NewContext(1, RoundingMode::HALF_EVEN), rounded));
    EXPECT_STREQ("-2", Object::ToString(rounded).string());

    rounded = nullptr;
    ASSERT_EQ(NOERROR, nines->Round(DECIMAL32(), rounded));
    // Seven digits are kept, the one kept last being moved up to 1.
    EXPECT_STREQ("1.000000", Object::ToString(rounded).string());

    // More digits than the number has leave the value as it is.
    rounded = nullptr;
    ASSERT_EQ(NOERROR, nines->Round(DECIMAL128(), rounded));
    EXPECT_STREQ("0.999999999999999", Object::ToString(rounded).string());
}

TEST(MathContextTest, BigDecimalDivideUsesTheContext)
{
    AutoPtr<IBigDecimal> one = NewBigDecimal(String("1"));
    AutoPtr<IBigDecimal> three = NewBigDecimal(String("3"));

    AutoPtr<IBigDecimal> quotient;
    ASSERT_EQ(NOERROR, one->Divide(three, DECIMAL32(), quotient));
    EXPECT_STREQ("0.3333333", Object::ToString(quotient).string());
}

TEST(MathContextTest, BigDecimalDivideKeepsMoreDigits)
{
    AutoPtr<IBigDecimal> one = NewBigDecimal(String("1"));
    AutoPtr<IBigDecimal> three = NewBigDecimal(String("3"));

    // A result of more than 64 bits goes through the rounding path that keeps
    // the integer part and the discarded fraction apart.
    AutoPtr<IBigDecimal> quotient;
    ASSERT_EQ(NOERROR, one->Divide(three, DECIMAL64(), quotient));
    EXPECT_STREQ("0.3333333333333333", Object::ToString(quotient).string());

    quotient = nullptr;
    ASSERT_EQ(NOERROR, one->Divide(three, DECIMAL128(), quotient));
    EXPECT_STREQ("0.3333333333333333333333333333333333",
            Object::ToString(quotient).string());
}

TEST(MathContextTest, BigDecimalDivideThatComesToAnEndIsNotCutShort)
{
    AutoPtr<IBigDecimal> ten = NewBigDecimal(String("10"));
    AutoPtr<IBigDecimal> two = NewBigDecimal(String("2"));

    // The context keeps no fixed number of digits, so nothing is settled away.
    AutoPtr<IBigDecimal> quotient;
    ASSERT_EQ(NOERROR, ten->Divide(two, UNLIMITED(), quotient));
    EXPECT_STREQ("5", Object::ToString(quotient).string());
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
