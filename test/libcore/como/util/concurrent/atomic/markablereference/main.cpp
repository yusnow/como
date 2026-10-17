/**
 * What is asked of an object held together with a mark that is either on it
 * or not: CAtomicMarkableReference, the counterpart of
 * java.util.concurrent.atomic.AtomicMarkableReference.
 *
 * It is the same thing as a reference with a stamp for a caller that has two
 * times of holding to tell apart rather than a great many, so what is asked
 * of it is what is asked of that one, told with a mark.
 */
#include <como/core/Thread.h>
#include "como.util.concurrent.atomic.CAtomicMarkableReference.h"
#include "como.util.concurrent.atomic.IAtomicMarkableReference.h"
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
using como::util::concurrent::atomic::CAtomicMarkableReference;
using como::util::concurrent::atomic::IAtomicMarkableReference;
using como::util::concurrent::atomic::IID_IAtomicMarkableReference;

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

static AutoPtr<IAtomicMarkableReference> NewHeld(
    /* [in] */ IInterface* reference,
    /* [in] */ Boolean marked)
{
    AutoPtr<IAtomicMarkableReference> held;
    CAtomicMarkableReference::New(reference, marked,
            IID_IAtomicMarkableReference, (IInterface**)&held);
    return held;
}

/** What is asked of one the moment it is made. */
TEST(AtomicMarkableReferenceTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, true);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, held->GetReference(got));
    EXPECT_TRUE(one.Get() == got.Get());

    Boolean marked = false;
    EXPECT_EQ(NOERROR, held->IsMarked(marked));
    EXPECT_TRUE(marked);
}

/** The object and the mark are answered from the same moment. */
TEST(AtomicMarkableReferenceTest, WhatIsAskedForIsAnsweredFromOneMoment)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, false);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> got;
    Boolean marked = true;
    EXPECT_EQ(NOERROR, held->Get(got, marked));
    EXPECT_TRUE(one.Get() == got.Get());
    EXPECT_FALSE(marked);

    EXPECT_EQ(NOERROR, held->Set(NewNumber(2), true));
    EXPECT_EQ(NOERROR, held->Get(got, marked));
    EXPECT_EQ(2, NumberOf(got));
    EXPECT_TRUE(marked);
}

/** A change is made when both are what was expected, and only then. */
TEST(AtomicMarkableReferenceTest, WhatIsChangedIsChangedOnlyWhenBothStillAre)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, false);
    ASSERT_TRUE(nullptr != held.Get());

    Boolean did = false;
    EXPECT_EQ(NOERROR, held->CompareAndSet(one, two, true, true, &did))
            << "the mark is not as it was said to be, so nothing is changed";
    EXPECT_FALSE(did);

    EXPECT_EQ(NOERROR, held->CompareAndSet(two, two, false, true, &did))
            << "the object is not what it was, so nothing is changed";
    EXPECT_FALSE(did);

    AutoPtr<IInterface> got;
    Boolean marked = true;
    EXPECT_EQ(NOERROR, held->Get(got, marked));
    EXPECT_TRUE(one.Get() == got.Get());
    EXPECT_FALSE(marked);

    EXPECT_EQ(NOERROR, held->CompareAndSet(one, two, false, true, &did));
    EXPECT_TRUE(did);
    EXPECT_EQ(NOERROR, held->Get(got, marked));
    EXPECT_EQ(2, NumberOf(got));
    EXPECT_TRUE(marked);
}

/** The mark can be set on its own, but only while the object is the same. */
TEST(AtomicMarkableReferenceTest, TheMarkIsSetWhileTheObjectStays)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, false);
    ASSERT_TRUE(nullptr != held.Get());

    Boolean did = false;
    EXPECT_EQ(NOERROR, held->AttemptMark(two, true, &did));
    EXPECT_FALSE(did);

    EXPECT_EQ(NOERROR, held->AttemptMark(one, true, &did));
    EXPECT_TRUE(did);

    AutoPtr<IInterface> got;
    Boolean marked = false;
    EXPECT_EQ(NOERROR, held->Get(got, marked));
    EXPECT_TRUE(one.Get() == got.Get()) << "the object held is not changed";
    EXPECT_TRUE(marked);
}

/** What is changed is answered as what it was, which is java's getAndSet. */
TEST(AtomicMarkableReferenceTest, WhatWasHeldIsAnsweredWhenItIsChanged)
{
    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IInterface> two = NewNumber(2);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, false);
    ASSERT_TRUE(nullptr != held.Get());

    AutoPtr<IInterface> was;
    EXPECT_EQ(NOERROR, held->GetAndSet(two, true, was));
    EXPECT_TRUE(one.Get() == was.Get());

    Boolean marked = false;
    EXPECT_EQ(NOERROR, held->Get(was, marked));
    EXPECT_EQ(2, NumberOf(was));
    EXPECT_TRUE(marked);
}

/**
 * A thread that marks what is held and takes the mark off again, over and
 * over, each time saying how it expects to find it.
 */
class Marker
    : public Thread
{
public:
    ECode Run() override
    {
        for (Integer i = 0; i < sTimes; i++) {
            while (true) {
                AutoPtr<IInterface> held;
                Boolean marked = false;
                sHeld->Get(held, marked);
                Boolean did = false;
                sHeld->CompareAndSet(held.Get(), held.Get(), marked, ! marked,
                        &did);
                if (did) {
                    sDone++;
                    break;
                }
            }
        }
        return NOERROR;
    }

    static IAtomicMarkableReference* sHeld;
    static Integer sTimes;
    static std::atomic<Integer> sDone;
};

IAtomicMarkableReference* Marker::sHeld = nullptr;
Integer Marker::sTimes = 0;
std::atomic<Integer> Marker::sDone(0);

/** Many threads turning the mark over at once lose nothing. */
TEST(AtomicMarkableReferenceTest, ManyThreadsTurningTheMarkLoseNothing)
{
    const Integer THREADS = 8;
    const Integer TIMES = 200;

    AutoPtr<IInterface> one = NewNumber(1);
    AutoPtr<IAtomicMarkableReference> held = NewHeld(one, false);
    ASSERT_TRUE(nullptr != held.Get());

    Marker::sHeld = held.Get();
    Marker::sTimes = TIMES;
    Marker::sDone = 0;

    std::vector<AutoPtr<Marker>> markers;
    for (Integer i = 0; i < THREADS; i++) {
        AutoPtr<Marker> marker = new Marker();
        marker->Constructor();
        ASSERT_EQ(NOERROR, marker->Start());
        markers.push_back(marker);
    }
    for (AutoPtr<Marker>& marker : markers) {
        ASSERT_EQ(NOERROR, marker->Join(30000));
    }

    EXPECT_EQ(THREADS * TIMES, Marker::sDone.load())
            << "every turn of the mark that was answered yes was one that "
               "was made";

    // An even number of turns leaves the mark as it was; nobody was answered
    // yes twice for the same way of finding it, or the count would not be
    // this.
    Boolean marked = true;
    EXPECT_EQ(NOERROR, held->IsMarked(marked));
    EXPECT_FALSE(marked) << "an even number of turns leaves it as it was";

    AutoPtr<IInterface> got;
    EXPECT_EQ(NOERROR, held->GetReference(got));
    EXPECT_TRUE(one.Get() == got.Get()) << "and the object held never moved";
}


//--------------------------------------------------------------------------
// What java.util.concurrent.atomic.AtomicMarkableReference answers to all of these, and the
// same questions asked of this one. Nothing here waits for anything, so what
// is answered does not depend on when it is asked.
//
// The first step makes an object held with a mark:
//
//   n        one holding nothing and no mark on it
//   n:#1=T   one holding #1 with the mark on (F is off)
//
// The steps that can be asked of it:
//
//   //   n        one made holding nothing and no mark on it
   //   n:#1=T   one made holding #1 with the mark on (F is off)
   //   gr       GetReference()      im        IsMarked()
   //   g        Get(...), answered as the thing and then the mark
   //   s:#2=F   Set(#2, off)
   //   cas:#1=#2:T=F    CompareAndSet(#1, #2, on, off)
   //   wcas:#1=#2:T=F   WeakCompareAndSet(#1, #2, on, off)
   //   atm:#1=F         AttemptMark(#1, off)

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
    AutoPtr<IAtomicMarkableReference> ref;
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
        Boolean marked = false;
        Boolean done = false;
        String one, two;
        if (step.Equals("n")) {
            ref = NewHeld(nullptr, false);
            out += String("-,");
        }
        else if (step.StartsWith("n:")) {
            HalvesOf(step.Substring(2, step.GetLength()), one, two);
            ref = NewHeld(ThingIn(one), two.Equals("T"));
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
        else if (step.Equals("im")) {
            if (FAILED(ref->IsMarked(marked))) {
                out += String("!Refused,");
            }
            else {
                AppendWhether(out, marked);
            }
        }
        else if (step.Equals("g")) {
            if (FAILED(ref->Get(held, marked))) {
                out += String("!Refused,");
            }
            else {
                AppendTheThing(out, held);
                AppendWhether(out, marked);
            }
        }
        else if (step.StartsWith("s:")) {
            HalvesOf(step.Substring(2, step.GetLength()), one, two);
            AppendNothing(out, ref->Set(ThingIn(one), two.Equals("T")));
        }
        else if (step.StartsWith("atm:")) {
            HalvesOf(step.Substring(4, step.GetLength()), one, two);
            ECode ec = ref->AttemptMark(ThingIn(one), two.Equals("T"), &done);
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
            String what, marks;
            HalvesOf(tail.Substring(0, bar), what, one);
            HalvesOf(tail.Substring(bar + 1, tail.GetLength()), marks, two);
            ECode ec;
            if (step.StartsWith("cas:")) {
                ec = ref->CompareAndSet(ThingIn(what), ThingIn(one),
                        marks.Equals("T"), two.Equals("T"), &done);
            }
            else {
                ec = ref->WeakCompareAndSet(ThingIn(what), ThingIn(one),
                        marks.Equals("T"), two.Equals("T"), &done);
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
    { "n;gr;im", "-,~,false," },
    { "n:#1=T;gr;im", "-,#1,true," },
    { "n:#1=F;gr;im", "-,#1,false," },
    { "n:#1=T;g", "-,#1,true," },
    { "n:#1=T;s:#2=F;gr;im", "-,-,#2,false," },
    { "n:#1=T;s:~=F;gr;im", "-,-,~,false," },
    { "n:#1=T;cas:#1=#2:T=F;gr;im", "-,true,#2,false," },
    { "n:#1=T;cas:#1=#2:T=T;gr;im", "-,true,#2,true," },
    { "n:#1=T;cas:#1=#2:F=F;gr;im", "-,false,#1,true," },
    { "n:#1=T;wcas:#1=#2:T=F;gr;im", "-,true,#2,false," },
    { "n:#1=T;atm:#1=F;gr;im", "-,true,#1,false," },
    { "n:#1=T;atm:#2=F;gr;im", "-,false,#1,true," },
    { "n:~=F;cas:~=#1:F=T;gr;im", "-,true,#1,true," },
    { "n:~=F;atm:~=T;gr;im", "-,true,~,true," },
    { "n:#1=T;cas:#1e=#2:T=F;gr;im", "-,false,#1,true," },
    { "n:#1e=T;cas:#1=#2:T=F;gr;im", "-,false,#1e,true," },
    { "n:#1=T;atm:#1e=F;gr;im", "-,false,#1,true," },
};

/**
 * Every line of the table above, asked of this one in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.atomic.AtomicMarkableReference itself, so a line that
 * disagrees is a place where this one and that one part company.
 */
TEST(AtomicMarkableReferenceTest, WhatJavaAnswersToEachOfThese)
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
