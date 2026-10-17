/**
 * What is asked of a running total of doubles that many threads may add to at
 * once: CDoubleAdder, the counterpart of
 * java.util.concurrent.atomic.DoubleAdder.
 *
 * What is asked here is what it was made for - that nothing added by anybody
 * is lost when many threads add at once - and what it is not made for - a
 * total that is right at every single moment.
 */
#include <como/core/Thread.h>
#include "como.util.concurrent.CCyclicBarrier.h"
#include "como.util.concurrent.ICyclicBarrier.h"
#include "como.util.concurrent.atomic.CDoubleAdder.h"
#include "como.util.concurrent.atomic.IDoubleAdder.h"
#include <como/core/Math.h>
#include <comosp.h>
#include <test/gtest.h>

using namespace como;
using como::core::IID_IThread;
using como::core::Thread;
using como::util::concurrent::CCyclicBarrier;
using como::util::concurrent::ICyclicBarrier;
using como::util::concurrent::IID_ICyclicBarrier;
using como::util::concurrent::atomic::CDoubleAdder;
using como::util::concurrent::atomic::IDoubleAdder;
using como::util::concurrent::atomic::IID_IDoubleAdder;

static AutoPtr<IDoubleAdder> NewAdder()
{
    AutoPtr<IDoubleAdder> adder;
    CDoubleAdder::New(IID_IDoubleAdder, (IInterface**)&adder);
    return adder;
}

/** What is asked of one the moment it is made. */
TEST(DoubleAdderTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IDoubleAdder> adder = NewAdder();
    ASSERT_TRUE(nullptr != adder.Get());

    Double sum = -1.0;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(0.0, sum);

    Boolean zero = false;
    EXPECT_EQ(NOERROR, adder->IsZero(zero));
    EXPECT_TRUE(zero);
}

/** What is added is what it comes to. */
TEST(DoubleAdderTest, WhatIsAddedIsWhatItComesTo)
{
    AutoPtr<IDoubleAdder> adder = NewAdder();
    ASSERT_TRUE(nullptr != adder.Get());

    EXPECT_EQ(NOERROR, adder->Add(1.5));
    EXPECT_EQ(NOERROR, adder->Add(2.25));

    Double sum = 0.0;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(3.75, sum);

    // Taking away is adding a number that is less than nothing.
    EXPECT_EQ(NOERROR, adder->Add(-0.75));
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(3.0, sum);
}

/** What is asked for and taken away at once is what java's sumThenReset is. */
TEST(DoubleAdderTest, WhatIsAskedForAndTakenAwayAtOnce)
{
    AutoPtr<IDoubleAdder> adder = NewAdder();
    ASSERT_TRUE(nullptr != adder.Get());

    EXPECT_EQ(NOERROR, adder->Add(2.5));

    Double sum = 0.0;
    EXPECT_EQ(NOERROR, adder->SumThenReset(sum));
    EXPECT_EQ(2.5, sum);

    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(0.0, sum) << "the total is nothing afterwards";

    Boolean zero = false;
    EXPECT_EQ(NOERROR, adder->IsZero(zero));
    EXPECT_TRUE(zero);

    // Taking it away without being told what it was is the same thing.
    EXPECT_EQ(NOERROR, adder->Add(1.25));
    EXPECT_EQ(NOERROR, adder->Reset());
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ(0.0, sum);
}

/** A thread that adds to the same total as everybody else, over and over. */
class Adder
    : public Thread
{
public:
    ECode Run() override
    {
        // Everybody starts at the same moment, and not as they happen to be
        // made: a thread that was made and ran out before the next one was
        // made never meets it, and what is being asked about here is threads
        // that are adding at one and the same time.
        Integer index = -1;
        sGate->Await(index);
        for (Integer i = 0; i < sTimes; i++) {
            sAdder->Add(sEach);
        }
        return NOERROR;
    }

    static IDoubleAdder* sAdder;
    static ICyclicBarrier* sGate;
    static Integer sTimes;
    static Double sEach;
};

IDoubleAdder* Adder::sAdder = nullptr;
ICyclicBarrier* Adder::sGate = nullptr;
Integer Adder::sTimes = 0;
Double Adder::sEach = 0.0;

/** Many threads adding at once lose nothing. */
TEST(DoubleAdderTest, ManyThreadsAddingAtOnceLoseNothing)
{
    // More threads than there are slots to give them: a thread is given a
    // slot of its own, and only when there are more threads than slots do two
    // of them add to the same one - which is the case in which adding has to
    // be done in one step, and the one this asks about.
    const Integer THREADS = 48;
    const Integer TIMES = 5000;
    const Double EACH = 0.5;

    AutoPtr<IDoubleAdder> adder = NewAdder();
    ASSERT_TRUE(nullptr != adder.Get());

    AutoPtr<ICyclicBarrier> gate;
    ASSERT_EQ(NOERROR, CCyclicBarrier::New(THREADS, IID_ICyclicBarrier,
            (IInterface**)&gate));

    Adder::sAdder = adder.Get();
    Adder::sGate = gate.Get();
    Adder::sTimes = TIMES;
    Adder::sEach = EACH;

    std::vector<AutoPtr<Adder>> adders;
    for (Integer i = 0; i < THREADS; i++) {
        AutoPtr<Adder> one = new Adder();
        one->Constructor();
        ASSERT_EQ(NOERROR, one->Start());
        adders.push_back(one);
    }
    for (AutoPtr<Adder>& one : adders) {
        ASSERT_EQ(NOERROR, one->Join(60000));
    }

    Double sum = 0.0;
    EXPECT_EQ(NOERROR, adder->Sum(sum));
    EXPECT_EQ((Double)THREADS * TIMES * EACH, sum)
            << "nothing anybody added was lost";

    // And it is not the total of one single moment while others are adding:
    // what is asked here is only that it is whole when they have stopped.
    Boolean zero = false;
    EXPECT_EQ(NOERROR, adder->IsZero(zero));
    EXPECT_FALSE(zero);
}


//--------------------------------------------------------------------------
// What java.util.concurrent.atomic.DoubleAdder answers to all of these, and the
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
// The number of the double one is written the way the machine holds it,
// sixteen hexadecimal digits of Math::DoubleToLongBits.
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
    /* [in] */ Double howMuch)
{
    out += String::Format("%016llx", (unsigned long long)core::Math::DoubleToLongBits(howMuch)) + String(",");
}

/** The double those sixteen hexadecimal digits stand for. */
static Double NumberIn(
    /* [in] */ const String& text)
{
    unsigned long long bits = strtoull(text.string(), nullptr, 16);
    return core::Math::LongBitsToDouble((Long)bits);
}

/** Asks the adder everything the line asks, and answers the way java did. */
static String AskOfAnAdder(
    /* [in] */ const char* line)
{
    String out;
    AutoPtr<IDoubleAdder> adder;
    CDoubleAdder::New(IID_IDoubleAdder, (IInterface**)&adder);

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

        Double howMuch = 0.0;
        Boolean zero = false;
        ECode ec = NOERROR;
        if (step.StartsWith("ad:")) {
            AppendNothing(out, adder->Add(NumberIn(step.Substring(3,
                    step.GetLength()))));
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
    { "sm;iz", "0000000000000000,true," },
    { "rs;sm;iz", "-,0000000000000000,true," },
    { "str;sm;iz", "0000000000000000,0000000000000000,true," },
    { "ad:3ff0000000000000;sm;iz", "-,3ff0000000000000,false," },
    { "ad:3ff0000000000000;ad:bff0000000000000;sm;iz", "-,-,0000000000000000,true," },
    { "ad:0000000000000000;sm;iz", "-,0000000000000000,true," },
    { "ad:8000000000000000;sm;iz", "-,0000000000000000,true," },
    { "ad:3fe0000000000000;ad:3fe0000000000000;sm;iz", "-,-,3ff0000000000000,false," },
    { "ad:7ff8000000000000;sm;iz", "-,7ff8000000000000,false," },
    { "ad:7ff0000000000000;sm;iz", "-,7ff0000000000000,false," },
    { "ad:fff0000000000000;ad:7ff0000000000000;sm;iz", "-,-,7ff8000000000000,false," },
    { "ad:7fe0000000000000;ad:7fe0000000000000;sm;iz", "-,-,7ff0000000000000,false," },
    { "ad:3ff0000000000000;ad:7ff8000000000000;sm;iz", "-,-,7ff8000000000000,false," },
    { "ad:3ff0000000000000;rs;sm;iz", "-,-,0000000000000000,true," },
    { "ad:3ff0000000000000;str;sm;iz", "-,3ff0000000000000,0000000000000000,true," },
    { "ad:7ff8000000000000;rs;sm;iz", "-,-,0000000000000000,true," },
    { "ad:3fe0000000000000;ad:3fe0000000000000;ad:bff0000000000000;sm;iz", "-,-,-,0000000000000000,true," },
};

/**
 * Every line of the table above, asked of this adder in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.atomic.DoubleAdder itself, so a line that
 * disagrees is a place where this adder and that one part company.
 */
TEST(DoubleAdderTest, WhatJavaAnswersToEachOfThese)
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
