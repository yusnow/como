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
#include <vector>
#include <gtest/gtest.h>

using como::E_ILLEGAL_ARGUMENT_EXCEPTION;
using como::IObject;
using como::math::CMathContext;
using como::math::IMathContext;
using como::math::IID_IMathContext;
using como::math::RoundingMode;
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
    EXPECT_STREQ("precision=7 roundingMode=HALF_EVEN",
            Object::ToString(DECIMAL32()).string());
    EXPECT_STREQ("precision=16 roundingMode=HALF_EVEN",
            Object::ToString(DECIMAL64()).string());
    EXPECT_STREQ("precision=34 roundingMode=HALF_EVEN",
            Object::ToString(DECIMAL128()).string());
    EXPECT_STREQ("precision=0 roundingMode=HALF_UP",
            Object::ToString(UNLIMITED()).string());
    EXPECT_STREQ("precision=3 roundingMode=UP",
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

/*--------------------------------------------------------------------------
 * What java answers of a MathContext, made three ways: from a precision alone,
 * from a precision and a rounding mode, and from a text.
 *
 * The text form is the narrow one: java only takes what its own toString hands
 * back, "precision=N roundingMode=X", and refuses everything else -- a bare
 * number, a lower case mode, a missing half. Those refusals are asked here as
 * much as the answers are.
 *------------------------------------------------------------------------*/

/** One way of making a context and what java answers. */
struct AnsweredOfAContext {
    const char* spec;
    const char* answers;
};

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal107(
    /* [in] */ ECode ec)
{
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    if (ec == como::core::E_NUMBER_FORMAT_EXCEPTION) {
        return String("!NumberFormatException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("!NullPointerException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** The context a spec names, or null when this side refuses to make one. */
static AutoPtr<IMathContext> MakeOfTheSpec(
    /* [in] */ const String& spec,
    /* [out] */ ECode& ec)
{
    Integer first = spec.IndexOf(":");
    String kind = spec.Substring(0, first);
    String rest = spec.Substring(first + 1, spec.GetLength());

    AutoPtr<IInterface> made;
    if (kind.Equals("p")) {
        ec = CMathContext::New((Integer)strtol(rest.string(), nullptr, 10),
                IID_IMathContext, (IInterface**)&made);
    }
    else if (kind.Equals("q")) {
        Integer second = rest.IndexOf(":");
        Integer precision = (Integer)strtol(
                rest.Substring(0, second).string(), nullptr, 10);
        Integer mode = (Integer)strtol(
                rest.Substring(second + 1, rest.GetLength()).string(), nullptr, 10);
        ec = CMathContext::New(precision, (RoundingMode)mode,
                IID_IMathContext, (IInterface**)&made);
    }
    else {
        ec = CMathContext::New(rest, IID_IMathContext, (IInterface**)&made);
    }

    if (FAILED(ec)) {
        return nullptr;
    }
    return (IMathContext*)made.Get();
}

/** What java answers of one way of making a context. */
static String AskOfOneContext(
    /* [in] */ const String& spec)
{
    ECode ec = NOERROR;
    AutoPtr<IMathContext> made = MakeOfTheSpec(spec, ec);
    if (made == nullptr) {
        return NameOfTheRefusal107(ec);
    }

    std::vector<String> answers;
    Integer number = 0;
    Long wide = 0;
    String said;
    RoundingMode mode = RoundingMode::HALF_UP;
    Boolean same = false;

    ec = made->GetPrecision(number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal107(ec));
    ec = made->GetRoundingMode(mode);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)mode)
            : NameOfTheRefusal107(ec));
    // the text, the hash and the sameness are the object's own, not the
    // context's: the interface carries only the two readings
    AutoPtr<IObject> face = IObject::Probe(made.Get());
    ec = face->ToString(said);
    answers.push_back(SUCCEEDED(ec) ? said : NameOfTheRefusal107(ec));

    ECode other = NOERROR;
    AutoPtr<IMathContext> again = MakeOfTheSpec(spec, other);
    if (again == nullptr) {
        answers.push_back(String("!NoSuchElementException"));
    }
    else {
        ec = face->Equals(again.Get(), same);
        answers.push_back(SUCCEEDED(ec) ? (same ? String("1") : String("0"))
                : NameOfTheRefusal107(ec));
    }

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

static const AnsweredOfAContext ANSWERED_OF_EACH_CONTEXT[] = {
    { "p:0", "0|4|precision=0 roundingMode=HALF_UP|1" },
    { "p:1", "1|4|precision=1 roundingMode=HALF_UP|1" },
    { "p:9", "9|4|precision=9 roundingMode=HALF_UP|1" },
    { "p:34", "34|4|precision=34 roundingMode=HALF_UP|1" },
    { "p:100", "100|4|precision=100 roundingMode=HALF_UP|1" },
    { "p:-1", "!IllegalArgumentException" },
    { "p:-100", "!IllegalArgumentException" },
    { "q:9:0", "9|0|precision=9 roundingMode=UP|1" },
    { "q:9:1", "9|1|precision=9 roundingMode=DOWN|1" },
    { "q:9:4", "9|4|precision=9 roundingMode=HALF_UP|1" },
    { "q:9:6", "9|6|precision=9 roundingMode=HALF_EVEN|1" },
    { "q:9:7", "9|7|precision=9 roundingMode=UNNECESSARY|1" },
    { "q:0:0", "0|0|precision=0 roundingMode=UP|1" },
    { "q:5:3", "5|3|precision=5 roundingMode=FLOOR|1" },
    { "t:precision=9 roundingMode=HALF_UP", "9|4|precision=9 roundingMode=HALF_UP|1" },
    { "t:precision=9 roundingMode=UNNECESSARY", "9|7|precision=9 roundingMode=UNNECESSARY|1" },
    { "t:precision=34 roundingMode=HALF_EVEN", "34|6|precision=34 roundingMode=HALF_EVEN|1" },
    { "t:precision=0 roundingMode=HALF_UP", "0|4|precision=0 roundingMode=HALF_UP|1" },
    { "t:precision=-1 roundingMode=HALF_UP", "!IllegalArgumentException" },
    { "t:9", "!IllegalArgumentException" },
    { "t:+9", "!IllegalArgumentException" },
    { "t: 9 ", "!IllegalArgumentException" },
    { "t:9 HALF_UP", "!IllegalArgumentException" },
    { "t:", "!IllegalArgumentException" },
    { "t:precision=9", "!IllegalArgumentException" },
    { "t:precision=9 roundingMode=FOO", "!IllegalArgumentException" },
    { "t:precision=9 roundingMode=half_up", "!IllegalArgumentException" },
    { "t:9HALF_UP", "!IllegalArgumentException" },
};

#define HOW_MANY_ANSWERED_OF_A_CONTEXT \
    ((Integer)(sizeof(ANSWERED_OF_EACH_CONTEXT) / \
               sizeof(ANSWERED_OF_EACH_CONTEXT[0])))

TEST(MathContextTest, WhatJavaAnswersOfEachContext)
{
    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_CONTEXT;  i++) {
        const AnsweredOfAContext& row = ANSWERED_OF_EACH_CONTEXT[i];
        String got = AskOfOneContext(String(row.spec));
        EXPECT_STREQ(row.answers, got.string()) << "the spec: " << row.spec;
    }
}

