/**
 * What is asked of an object held together with a number that says which time
 * of holding it this is: CAtomicStampedReference, the counterpart of
 * java.util.concurrent.atomic.AtomicStampedReference.
 *
 * What is asked here is what it exists for - that a change is made only when
 * both the object and the stamp are still what the caller expected, so that
 * taking an object out and putting the very same object back is told apart
 * from never having touched it - and that the two of them are always
 * answered from the same moment.
 */
#include <como/core/Thread.h>
#include "como.util.concurrent.atomic.CAtomicStampedReference.h"
#include "como.util.concurrent.atomic.IAtomicStampedReference.h"
#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include <comosp.h>
#include <test/gtest.h>

using namespace como;
using como::core::CInteger;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::IID_IThread;
using como::core::Thread;
using como::util::concurrent::atomic::CAtomicStampedReference;
using como::util::concurrent::atomic::IAtomicStampedReference;
using como::util::concurrent::atomic::IID_IAtomicStampedReference;

static AutoPtr<IInterface> NewNumber(
    /* [in] */ Integer value)
{
    AutoPtr<IInterface> box;
    CInteger::New(value, IID_IInteger, (IInterface**)&box);
    return box;
}

static Integer NumberOf(
    /* [in] */ IInterface* box)
{
    AutoPtr<IInteger> number = IInteger::Probe(box);
    if (nullptr == number.Get()) {
        return -1;
    }
    Integer value = -1;
    number->GetValue(value);
    return value;
}

static AutoPtr<IAtomicStampedReference> NewHeld(
    /* [in] */ IInterface* reference,
    /* [in] */ Integer stamp)
{
    AutoPtr<IAtomicStampedReference> held;
    CAtomicStampedReference::New(reference, stamp,
            IID_IAtomicStampedReference, (IInterface**)&held);
    return held;
}

/** What is asked of one the moment it is made. */
TEST(AtomicStampedReferenceTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 7);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, held->GetReference(got));
    EXPECT_TRUE(one.Get() == got.Get());

    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->GetStamp(stamp));
    EXPECT_EQ(7, stamp);
}

/** The object and the stamp are answered from the same moment. */
TEST(AtomicStampedReferenceTest, WhatIsAskedForIsAnsweredFromOneMoment)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> got;
    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_TRUE(one.Get() == got.Get());
    EXPECT_EQ(0, stamp);

    // Changed together: asking the two of them together cannot answer an
    // object from before the change and a stamp from after it.
    EXPECT_EQ(NOERROR, held->Set(NewNumber(2), 5));
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_EQ(2, NumberOf(got));
    EXPECT_EQ(5, stamp);
}

/** A change is made when both are what was expected, and only then. */
TEST(AtomicStampedReferenceTest, WhatIsChangedIsChangedOnlyWhenBothStillAre)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    // The stamp is not what it was, so nothing is changed however well the
    // object matches.
    Boolean did = false;
    EXPECT_EQ(NOERROR, held->CompareAndSet(one, two, 1, 2, &did));
    EXPECT_FALSE(did);

    AutoPtr<IInterface> got;
    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_TRUE(one.Get() == got.Get());
    EXPECT_EQ(0, stamp);

    // The object is not what it was, so nothing is changed however well the
    // stamp matches.
    EXPECT_EQ(NOERROR, held->CompareAndSet(two, two, 0, 2, &did));
    EXPECT_FALSE(did);
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_TRUE(one.Get() == got.Get());
    EXPECT_EQ(0, stamp);

    // Both are, so it is changed.
    EXPECT_EQ(NOERROR, held->CompareAndSet(one, two, 0, 3, &did));
    EXPECT_TRUE(did);
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_TRUE(two.Get() == got.Get());
    EXPECT_EQ(3, stamp) << "the stamp goes with the object, and is whatever "
                           "the caller made it";
}

/** Two boxes holding the same number are two different things here. */
TEST(AtomicStampedReferenceTest, TwoBoxesHoldingTheSameNumberAreTwoThings)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> anotherOne = NewNumber(1);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    // What java compares is the reference, and a box made apart from the one
    // that was put in is not that reference, whatever it holds.
    Boolean did = true;
    EXPECT_EQ(NOERROR, held->CompareAndSet(anotherOne, anotherOne, 0, 1, &did));
    EXPECT_FALSE(did);

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, held->GetReference(got));
    EXPECT_TRUE(one.Get() == got.Get());
}

/** The stamp can be changed on its own, but only while the object is the same. */
TEST(AtomicStampedReferenceTest, TheStampIsChangedWhileTheObjectStays)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    Boolean did = false;
    EXPECT_EQ(NOERROR, held->AttemptStamp(two, 4, &did))
            << "the object is not what it was, so the stamp is not touched";
    EXPECT_FALSE(did);

    EXPECT_EQ(NOERROR, held->AttemptStamp(one, 4, &did));
    EXPECT_TRUE(did);

    AutoPtr<IInterface> got;
    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->Get(got, stamp));
    EXPECT_TRUE(one.Get() == got.Get()) << "the object held is not changed";
    EXPECT_EQ(4, stamp);
}

/** What is changed is answered as what it was, which is java's getAndSet. */
TEST(AtomicStampedReferenceTest, WhatWasHeldIsAnsweredWhenItIsChanged)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> was;
    EXPECT_EQ(NOERROR, held->GetAndSet(two, 9, was));
    EXPECT_TRUE(one.Get() == was.Get());

    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->Get(was, stamp));
    EXPECT_EQ(2, NumberOf(was));
    EXPECT_EQ(9, stamp);
}

/**
 * A thread that changes what is held over and over, each time saying which
 * stamp it expects - so that a change of anybody's is lost only if two of
 * them were answered yes for the same stamp, which is what the stamp is
 * there to stop.
 */
class Changer
    : public Thread
{
public:
    ECode Run() override
    {
        for (Integer i = 0; i < sTimes; i++) {
            AutoPtr<IInterface> mine = NewNumber(sWhich);
            while (true) {
                AutoPtr<IInterface> held;
                Integer stamp = -1;
                sHeld->Get(held, stamp);
                Boolean did = false;
                sHeld->CompareAndSet(held.Get(), mine, stamp, stamp + 1, &did);
                if (did) {
                    sDone++;
                    break;
                }
            }
        }
        return NOERROR;
    }

    static IAtomicStampedReference* sHeld;
    static Integer sTimes;
    static Integer sWhich;
    static std::atomic<Integer> sDone;
};

IAtomicStampedReference* Changer::sHeld = nullptr;
Integer Changer::sTimes = 0;
Integer Changer::sWhich = 0;
std::atomic<Integer> Changer::sDone(0);

/** Many threads changing it at once lose nothing. */
TEST(AtomicStampedReferenceTest, ManyThreadsChangingItAtOnceLoseNothing)
{
    const Integer THREADS = 8;
    const Integer TIMES = 200;

    AutoPtr<IInterface> one = NewNumber(0);
    AutoPtr<IAtomicStampedReference> held = NewHeld(one, 0);
    ASSERT_TRUE(nullptr != held.Get());

    Changer::sHeld = held.Get();
    Changer::sTimes = TIMES;
    Changer::sWhich = 1;
    Changer::sDone = 0;

    std::vector<AutoPtr<Changer>> changers;
    for (Integer i = 0; i < THREADS; i++) {
        AutoPtr<Changer> changer = new Changer();
        changer->Constructor();
        ASSERT_EQ(NOERROR, changer->Start());
        changers.push_back(changer);
    }
    for (AutoPtr<Changer>& changer : changers) {
        ASSERT_EQ(NOERROR, changer->Join(30000));
    }

    EXPECT_EQ(THREADS * TIMES, Changer::sDone.load())
            << "every change that was answered yes was one that was made";

    // The stamp is how many times it was changed, because every change made
    // it one more than the stamp it was given with.
    Integer stamp = -1;
    EXPECT_EQ(NOERROR, held->GetStamp(stamp));
    EXPECT_EQ(THREADS * TIMES, stamp)
            << "the stamp counts the changes, and two threads were never "
               "answered yes for the same one";
}


//--------------------------------------------------------------------------
// What java.util.concurrent.atomic.AtomicStampedReference answers to all of these, and the
// same questions asked of this one. Nothing here waits for anything, so what
// is answered does not depend on when it is asked.
//
// The first step makes an object held with a stamp:
//
//   n        one holding nothing and a stamp of 0
//   n:#1=5   one holding #1 and a stamp of 5
//
// The steps that can be asked of it:
//
//   //   n        one made holding nothing and a stamp of 0
   //   n:#1=5   one made holding #1 and a stamp of 5
   //   gr       GetReference()      gs        GetStamp()
   //   g        Get(...), answered as the thing and then the stamp
   //   s:#2=7   Set(#2, 7)
   //   cas:#1=#2:5=7    CompareAndSet(#1, #2, 5, 7)
   //   wcas:#1=#2:5=7   WeakCompareAndSet(#1, #2, 5, 7)
   //   ats:#1=9         AttemptStamp(#1, 9)

// ~ in an answer is what was answered as nothing; - is what a call answers
// that gives nothing back; #1 #2 #3 for the thing itself; #1e for another one
// that is as much as #1 without being it; a number for a stamp; and
// true/false for the ones that answer whether it was done.
//--------------------------------------------------------------------------

/** What a call that gives nothing back looks like: -, or !Refused. */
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

static void AppendHowMany(
    /* [in] */ String& out,
    /* [in] */ Integer howMany)
{
    out += String::Format("%d", howMany) + String(",");
}

/** The things #1, #2 and #3 stand for, one row of them for every line. */
static AutoPtr<IInterface> sThings[3];

/**
 * One each of them again: as much as #1, #2 and #3, but never the very one -
 * which is what tells "is it the very one" from "is it as much as".
 */
static AutoPtr<IInterface> sTwins[3];

/** What a line is asked of: a thing of its own for every one of them. */
static void MakeTheThings()
{
    for (Integer i = 0; i < 3; i++) {
        sThings[i] = NewNumber(i + 1);
        sTwins[i] = NewNumber(i + 1);
    }
}

/** Whether a name is one of the seconds: #1e is as much as #1, not it. */
static Boolean NameIsATwin(
    /* [in] */ const String& text)
{
    return text.Substring(text.GetLength() - 1,
            text.GetLength()).Equals("e");
}

/** #1, #2 and #3 for the thing it is, #1e for as much as it, ~ for nothing. */
static String WhichThing(
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        return String("~");
    }
    for (Integer i = 0; i < 3; i++) {
        if (sThings[i].Get() == obj) {
            return String("#") + String::Format("%d", i + 1);
        }
        if (sTwins[i].Get() == obj) {
            return String("#") + String::Format("%d", i + 1) + String("e");
        }
    }
    return String("?");
}

/** What a step names as a thing: #1 is the first, ~ is nothing at all. */
static IInterface* ThingIn(
    /* [in] */ const String& text)
{
    if (text.Equals("~")) {
        return nullptr;
    }
    Integer upto = text.GetLength() - (NameIsATwin(text) ? 1 : 0);
    Integer which = atoi(text.Substring(1, upto).string());
    return NameIsATwin(text) ? sTwins[which - 1] : sThings[which - 1];
}

static void AppendTheThing(
    /* [in] */ String& out,
    /* [in] */ IInterface* obj)
{
    out += WhichThing(obj) + String(",");
}

/** The two halves of a step like s:a=b, cut at the = */
static void HalvesOf(
    /* [in] */ const String& text,
    /* [out] */ String& one,
    /* [out] */ String& two)
{
    Integer bar = text.IndexOf("=");
    one = text.Substring(0, bar);
    two = text.Substring(bar + 1, text.GetLength());
}

/** Asks it everything the line asks, and answers the way java did. */
static String AskOfAReference(
    /* [in] */ const char* line)
{
    String out;
    AutoPtr<IAtomicStampedReference> ref;
    MakeTheThings();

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

        AutoPtr<IInterface> held;
        Integer stamp = 0;
        Boolean done = false;
        String one, two;
        if (step.Equals("n")) {
            ref = NewHeld(nullptr, 0);
            out += String("-,");
        }
        else if (step.StartsWith("n:")) {
            HalvesOf(step.Substring(2, step.GetLength()), one, two);
            ref = NewHeld(ThingIn(one), atoi(two.string()));
            out += String("-,");
        }
        else if (step.Equals("gr")) {
            if (FAILED(ref->GetReference(held))) {
                out += String("!Refused,");
            }
            else {
                AppendTheThing(out, held);
            }
        }
        else if (step.Equals("gs")) {
            if (FAILED(ref->GetStamp(stamp))) {
                out += String("!Refused,");
            }
            else {
                AppendHowMany(out, stamp);
            }
        }
        else if (step.Equals("g")) {
            if (FAILED(ref->Get(held, stamp))) {
                out += String("!Refused,");
            }
            else {
                AppendTheThing(out, held);
                AppendHowMany(out, stamp);
            }
        }
        else if (step.StartsWith("s:")) {
            HalvesOf(step.Substring(2, step.GetLength()), one, two);
            AppendNothing(out, ref->Set(ThingIn(one), atoi(two.string())));
        }
        else if (step.StartsWith("ats:")) {
            HalvesOf(step.Substring(4, step.GetLength()), one, two);
            ECode ec = ref->AttemptStamp(ThingIn(one), atoi(two.string()),
                    &done);
            if (FAILED(ec)) {
                out += String("!Refused,");
            }
            else {
                AppendWhether(out, done);
            }
        }
        else if (step.StartsWith("cas:") || step.StartsWith("wcas:")) {
            Integer cut = step.IndexOf(":");
            String tail = step.Substring(cut + 1, step.GetLength());
            Integer bar = tail.IndexOf(":");
            String what, stamps;
            HalvesOf(tail.Substring(0, bar), what, one);
            HalvesOf(tail.Substring(bar + 1, tail.GetLength()), stamps, two);
            ECode ec;
            if (step.StartsWith("cas:")) {
                ec = ref->CompareAndSet(ThingIn(what), ThingIn(one),
                        atoi(stamps.string()), atoi(two.string()), &done);
            }
            else {
                ec = ref->WeakCompareAndSet(ThingIn(what), ThingIn(one),
                        atoi(stamps.string()), atoi(two.string()), &done);
            }
            if (FAILED(ec)) {
                out += String("!Refused,");
            }
            else {
                AppendWhether(out, done);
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

static const WhatJavaAnswered JAVA_ANSWERED_OF_A_REFERENCE[] = {
    { "n;gr;gs", "-,~,0," },
    { "n:#1=5;gr;gs", "-,#1,5," },
    { "n:#1=5;g", "-,#1,5," },
    { "n:#1=5;s:#2=7;gr;gs", "-,-,#2,7," },
    { "n:#1=5;s:~=0;gr;gs", "-,-,~,0," },
    { "n:#1=5;gr;gs", "-,#1,5," },
    { "n:#1=5;cas:~=#2:9=9;gr;gs", "-,false,#1,5," },
    { "n:#1=5;cas:~=#2:5=9;gr;gs", "-,false,#1,5," },
    { "n:#1=5;cas:#1=#2:5=7;gr;gs", "-,true,#2,7," },
    { "n:#1=5;cas:#1=#2:6=7;gr;gs", "-,false,#1,5," },
    { "n:#1=5;wcas:#1=#2:5=7;gr;gs", "-,true,#2,7," },
    { "n:#1=5;ats:#1=9;gr;gs", "-,true,#1,9," },
    { "n:#1=5;ats:#2=9;gr;gs", "-,false,#1,5," },
    { "n:#1=5;ats:~=9;gr;gs", "-,false,#1,5," },
    { "n:~=3;cas:~=#1:3=4;gr;gs", "-,true,#1,4," },
    { "n:~=3;ats:~=9;gr;gs", "-,true,~,9," },
    { "n:#1=5;cas:#1e=#2:5=7;gr;gs", "-,false,#1,5," },
    { "n:#1e=5;cas:#1=#2:5=7;gr;gs", "-,false,#1e,5," },
    { "n:#1=5;ats:#1e=9;gr;gs", "-,false,#1,5," },
};

/**
 * Every line of the table above, asked of this one in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.atomic.AtomicStampedReference itself, so a line that
 * disagrees is a place where this one and that one part company.
 */
TEST(AtomicStampedReferenceTest, WhatJavaAnswersToEachOfThese)
{
    Integer lines = (Integer)(sizeof(JAVA_ANSWERED_OF_A_REFERENCE) /
            sizeof(JAVA_ANSWERED_OF_A_REFERENCE[0]));
    for (Integer i = 0; i < lines; i++) {
        String got = AskOfAReference(JAVA_ANSWERED_OF_A_REFERENCE[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_REFERENCE[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_REFERENCE[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED_OF_A_REFERENCE[i].answers;
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
