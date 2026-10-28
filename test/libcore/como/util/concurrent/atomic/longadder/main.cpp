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
 * What is asked of a running total that many threads may add to at once:
 * CLongAdder, the counterpart of java.util.concurrent.atomic.LongAdder.
 *
 * What is asked here is what it was made for - that nothing added by anybody
 * is lost when many threads add at once - and what it is not made for - a
 * total that is right at every single moment.
 */
#include <como/core/Thread.h>
#include "como.util.concurrent.atomic.CLongAdder.h"
#include "como.util.concurrent.atomic.ILongAdder.h"
#include "como.core.INumber.h"
#include <como/core/Math.h>
#include <comosp.h>
#include <test/gtest.h>

using namespace como;
using como::core::INumber;
using como::core::Math;
using como::IObject;
#include <cstdlib>
using como::core::IID_IThread;
using como::core::Thread;
using como::util::concurrent::atomic::CLongAdder;
using como::util::concurrent::atomic::ILongAdder;
using como::util::concurrent::atomic::IID_ILongAdder;

static AutoPtr<ILongAdder> NewAdder()
{
    AutoPtr<ILongAdder> adder;
    CLongAdder::New(IID_ILongAdder, (IInterface**)&adder);
    return adder;
}

/**
 * A thread that adds one to the same total as everybody else, over and over.
 */
class Adder
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < sTimes; i++) {
            sAdder->Increment();
        }
        return NOERROR;
    }

    static ILongAdder* sAdder;
    static Integer sTimes;
};

ILongAdder* Adder::sAdder = nullptr;
Integer Adder::sTimes = 0;

COMO_INTERFACE_IMPL_1(Adder, Thread, IThread);

TEST(LongAdderTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<ILongAdder> adder = NewAdder();
    ASSERT_NE(nullptr, adder.Get());

    Long sum = -1;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(0, sum);

    Boolean zero = false;
    EXPECT_EQ(NOERROR, adder->IsZero(zero));
    EXPECT_TRUE(zero);
}

TEST(LongAdderTest, WhatIsAddedIsWhatItComesTo)
{
    AutoPtr<ILongAdder> adder = NewAdder();
    ASSERT_NE(nullptr, adder.Get());

    EXPECT_EQ(NOERROR, adder->Add(5));
    EXPECT_EQ(NOERROR, adder->Add(-3));
    EXPECT_EQ(NOERROR, adder->Increment());
    EXPECT_EQ(NOERROR, adder->Increment());
    EXPECT_EQ(NOERROR, adder->Decrement());

    // Five, less three, and one more for each of the two increments and one
    // less for the decrement: three.
    Long sum = 0;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(3, sum);

    Boolean zero = false;
    EXPECT_EQ(NOERROR, adder->IsZero(zero));
    EXPECT_FALSE(zero);

    // Asking it does not take anything away.
    Long again = 0;
    EXPECT_EQ(NOERROR, adder->Sum(again));
    EXPECT_EQ(3, again);
}

TEST(LongAdderTest, MakingItNothingAgainTakesWhatWasAddedAway)
{
    AutoPtr<ILongAdder> adder = NewAdder();
    ASSERT_NE(nullptr, adder.Get());

    EXPECT_EQ(NOERROR, adder->Add(7));
    EXPECT_EQ(NOERROR, adder->Reset());

    Long sum = -1;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(0, sum);

    // What it came to is answered, and it is nothing afterwards.
    EXPECT_EQ(NOERROR, adder->Add(9));
    Long was = 0;
    EXPECT_EQ(NOERROR, adder->SumThenReset(was));
    EXPECT_EQ(9, was);

    Long after = -1;
    EXPECT_EQ(NOERROR, adder->Sum(after));
    EXPECT_EQ(0, after);
}

TEST(LongAdderTest, ManyThreadsAddingAtOnceLoseNothing)
{
    AutoPtr<ILongAdder> adder = NewAdder();
    ASSERT_NE(nullptr, adder.Get());

    const Integer THREADS = 8;
    const Integer TIMES = 20000;

    Adder::sAdder = adder;
    Adder::sTimes = TIMES;

    AutoPtr<Adder> adders[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        adders[i] = new Adder();
        adders[i]->Constructor();
        ASSERT_EQ(NOERROR, adders[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        adders[i]->Join(30000);
    }

    Long sum = 0;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ((Long)THREADS * TIMES, sum)
            << "nothing any thread added was lost";
}

/**
 * What asking it more than once costs nothing: a total that is brought
 * together is not changed by being asked, so it can be asked again and
 * again, which is what a caller watching a total does.
 */
TEST(LongAdderTest, AskingItAgainAndAgainAnswersTheSameWhileNothingIsAdded)
{
    AutoPtr<ILongAdder> adder = NewAdder();
    ASSERT_NE(nullptr, adder.Get());

    EXPECT_EQ(NOERROR, adder->Add(1234567));

    for (Integer i = 0; i < 1000; i++) {
        Long sum = 0;
        EXPECT_EQ(NOERROR, adder->Sum(sum));
        EXPECT_EQ(1234567, sum);
    }
}


//--------------------------------------------------------------------------
// What java.util.concurrent.atomic.LongAdder answers to all of these, and the
// same questions asked of this one. Nothing here waits for anything and one
// thread asks everything, so what is answered does not depend on when it is
// asked.
//
// The steps:
//
//   ad:v   Add(v)      inc  Increment()    dec  Decrement()
//   sm     Sum()       rs   Reset()        str  SumThenReset()
//   iz     IsZero()
//
// - is what a call answers that gives nothing back, true/false is what
// IsZero answers, and a number is what Sum and SumThenReset answer.
// The number of the long one is MAX, MIN or a plain number.
//--------------------------------------------------------------------------

/** What a call that gives nothing back looks like: -, or !Name when refused. */
static void AppendNothing(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    if (FAILED(ec)) {
        out += String("!Refused,");
    }
    else {
        out += String("-,");
    }
}

static void AppendWhether(
    /* [in] */ String& out,
    /* [in] */ Boolean itIs)
{
    out += (itIs ? String("true,") : String("false,"));
}

static void AppendHowMuch(
    /* [in] */ String& out,
    /* [in] */ Long howMuch)
{
    out += String::Format("%lld", howMuch) + String(",");
}

/** MAX and MIN, otherwise the number itself. */
static Long NumberIn(
    /* [in] */ const String& text)
{
    if (text.Equals("MAX")) {
        return 9223372036854775807LL;
    }
    if (text.Equals("MIN")) {
        return -9223372036854775807LL - 1;
    }
    return (Long)strtoll(text.string(), nullptr, 10);
}

/** Asks the adder everything the line asks, and answers the way java did. */
static String AskOfAnAdder(
    /* [in] */ const char* line)
{
    String out;
    AutoPtr<ILongAdder> adder;
    CLongAdder::New(IID_ILongAdder, (IInterface**)&adder);

    String all(line);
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

        Long howMuch = 0;
        Boolean zero = false;
        ECode ec = NOERROR;
        if (step.StartsWith("ad:")) {
            AppendNothing(out, adder->Add(NumberIn(step.Substring(3,
                    step.GetLength()))));
        }
        else if (step.Equals("inc")) {
            AppendNothing(out, adder->Increment());
        }
        else if (step.Equals("dec")) {
            AppendNothing(out, adder->Decrement());
        }
        else if (step.Equals("sm") || step.Equals("str")) {
            if (step.Equals("sm")) {
                ec = adder->Sum(howMuch);
            }
            else {
                ec = adder->SumThenReset(howMuch);
            }
            if (FAILED(ec)) {
                out += String("!Refused,");
            }
            else {
                AppendHowMuch(out, howMuch);
            }
        }
        else if (step.Equals("rs")) {
            AppendNothing(out, adder->Reset());
        }
        else if (step.Equals("iz")) {
            ec = adder->IsZero(zero);
            if (FAILED(ec)) {
                out += String("!Refused,");
            }
            else {
                AppendWhether(out, zero);
            }
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One line: the steps that are asked, and what java answered to them. */
struct WhatJavaAnswered
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnswered JAVA_ANSWERED_OF_AN_ADDER[] = {
    { "sm;iz", "0,true," },
    { "rs;sm;iz", "-,0,true," },
    { "str;sm;iz", "0,0,true," },
    { "ad:5;sm;iz", "-,5,false," },
    { "ad:5;ad:-5;sm;iz", "-,-,0,true," },
    { "ad:0;sm;iz", "-,0,true," },
    { "inc;sm;iz", "-,1,false," },
    { "dec;sm;iz", "-,-1,false," },
    { "inc;dec;sm;iz", "-,-,0,true," },
    { "ad:1;ad:2;ad:3;sm;iz", "-,-,-,6,false," },
    { "ad:-1;sm;iz;ad:1;sm;iz", "-,-1,false,-,0,true," },
    { "ad:MAX;sm;iz", "-,9223372036854775807,false," },
    { "ad:MAX;ad:1;sm;iz", "-,-,-9223372036854775808,false," },
    { "ad:MIN;sm;iz", "-,-9223372036854775808,false," },
    { "ad:MIN;ad:-1;sm;iz", "-,-,9223372036854775807,false," },
    { "ad:MAX;ad:MAX;sm", "-,-,-2," },
    { "inc;ad:MAX;sm", "-,-,-9223372036854775808," },
    { "ad:5;rs;sm;iz", "-,-,0,true," },
    { "ad:5;str;sm;iz", "-,5,0,true," },
    { "ad:5;rs;ad:7;sm;iz", "-,-,-,7,false," },
    { "ad:5;str;ad:7;sm;iz", "-,5,-,7,false," },
    { "ad:5;str;str;sm;iz", "-,5,0,0,true," },
};

/**
 * Every line of the table above, asked of this adder in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.atomic.LongAdder itself, so a line that
 * disagrees is a place where this adder and that one part company.
 */
TEST(LongAdderTest, WhatJavaAnswersToEachOfThese)
{
    Integer lines = (Integer)(sizeof(JAVA_ANSWERED_OF_AN_ADDER) /
            sizeof(JAVA_ANSWERED_OF_AN_ADDER[0]));
    for (Integer i = 0; i < lines; i++) {
        String got = AskOfAnAdder(JAVA_ANSWERED_OF_AN_ADDER[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_AN_ADDER[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_AN_ADDER[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED_OF_AN_ADDER[i].answers;
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

/*--------------------------------------------------------------------------
 * The face java's LongAdder has besides the total: it is a Number.
 *
 * java's LongAdder extends Number, so the six conversions and toString are
 * part of what it promises, and none of them was here. What a C cast would
 * answer is not what java answers in one place: a long too wide for an
 * Integer narrows the way java's narrowing does - 2^32 reads as 0, and the
 * largest long as -1 - which is the low 32 bits and not a saturation.
 *
 * The rows are java's own answers (a probe over the JDK, LV144), with the two
 * floating ones compared as bits so that a -0.0 or a NaN payload would show.
 *------------------------------------------------------------------------*/

struct ATotalAsANumber {
    Long mTotal;
    Integer mAsInteger;
    Long mAsLong;
    const char* mAsFloat;
    const char* mAsDouble;
    Integer mAsByte;
    Integer mAsShort;
    const char* mAsText;
};

static const ATotalAsANumber A_TOTAL_AS_A_NUMBER[] = {
    { 0, 0, 0, "00000000", "0000000000000000", 0, 0, "0" },
    { 2147483647, 2147483647, 2147483647, "4f000000", "41dfffffffc00000", -1, -1, "2147483647" },
    { -1, -1, -1, "bf800000", "bff0000000000000", -1, -1, "-1" },
    { (Long)4294967296ll, 0, (Long)4294967296ll, "4f800000", "41f0000000000000", 0, 0, "4294967296" },
    { (Long)0x7fffffffffffffffll, -1, (Long)0x7fffffffffffffffll, "5f000000", "43e0000000000000", -1, -1, "9223372036854775807" },
};

#define HOW_MANY_A_TOTAL_AS_A_NUMBER \
    ((Integer)(sizeof(A_TOTAL_AS_A_NUMBER) / sizeof(A_TOTAL_AS_A_NUMBER[0])))

TEST(LongAdderTest, WhatJavaAnswersOfTheTotalAsANumber)
{
    for (Integer i = 0;  i < HOW_MANY_A_TOTAL_AS_A_NUMBER;  i++) {
        const ATotalAsANumber& row = A_TOTAL_AS_A_NUMBER[i];
        AutoPtr<ILongAdder> adder = NewAdder();
        ASSERT_TRUE(nullptr != adder.Get());
        EXPECT_EQ(NOERROR, adder->Add(row.mTotal));

        AutoPtr<INumber> number = INumber::Probe(adder.Get());
        ASSERT_TRUE(nullptr != number.Get())
                << "a LongAdder is a Number in java, and was not one here";

        Integer asInteger = 0;
        EXPECT_EQ(NOERROR, number->IntegerValue(asInteger)) << row.mTotal;
        EXPECT_EQ(row.mAsInteger, asInteger) << row.mTotal;

        Long asLong = 0;
        EXPECT_EQ(NOERROR, number->LongValue(asLong)) << row.mTotal;
        EXPECT_EQ(row.mAsLong, asLong) << row.mTotal;

        Float asFloat = 0.0f;
        EXPECT_EQ(NOERROR, number->FloatValue(asFloat)) << row.mTotal;
        EXPECT_EQ((Integer)strtoul(row.mAsFloat, nullptr, 16),
                Math::FloatToRawIntegerBits(asFloat)) << row.mTotal;

        Double asDouble = 0.0;
        EXPECT_EQ(NOERROR, number->DoubleValue(asDouble)) << row.mTotal;
        EXPECT_EQ((Long)strtoull(row.mAsDouble, nullptr, 16),
                Math::DoubleToRawLongBits(asDouble)) << row.mTotal;

        Byte asByte = 0;
        EXPECT_EQ(NOERROR, number->ByteValue(asByte)) << row.mTotal;
        EXPECT_EQ((Byte)row.mAsByte, asByte) << row.mTotal;

        Short asShort = 0;
        EXPECT_EQ(NOERROR, number->ShortValue(asShort)) << row.mTotal;
        EXPECT_EQ((Short)row.mAsShort, asShort) << row.mTotal;

        AutoPtr<IObject> object = IObject::Probe(adder.Get());
        ASSERT_TRUE(nullptr != object.Get());
        String text;
        EXPECT_EQ(NOERROR, object->ToString(text)) << row.mTotal;
        EXPECT_STREQ(row.mAsText, text.string()) << row.mTotal;
    }
}
