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
 * What is asked of a place for one object that more than one thread may
 * change without meeting: CAtomicReference, the counterpart of
 * java.util.concurrent.atomic.AtomicReference.
 *
 * What is asked here is mostly about the two things that can go wrong: a
 * change made when this place does not hold what the caller expects, and an
 * object let go of while this place still holds it or asked of it after it
 * was let go of.
 */
#include <como/core/Runnable.h>
#include <como/core/Thread.h>
#include "como.core.CInteger.h"
#include "como.core.IRunnable.h"
#include "como.core.IInteger.h"
#include "como.util.concurrent.atomic.CAtomicReference.h"
#include "como.util.concurrent.atomic.IAtomicReference.h"
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>

using namespace como;
using como::core::CInteger;
using como::core::IID_IRunnable;
using como::core::IRunnable;
using como::core::Runnable;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::IID_IThread;
using como::core::Thread;
using como::util::concurrent::atomic::CAtomicReference;
using como::util::concurrent::atomic::IAtomicReference;
using como::util::concurrent::atomic::IID_IAtomicReference;

static AutoPtr<IInterface> NewNumber(
    /* [in] */ Integer value)
{
    AutoPtr<IInterface> obj;
    CInteger::New(value, IID_IInteger, (IInterface**)&obj);
    return obj;
}

static Integer NumberOf(
    /* [in] */ IInterface* obj)
{
    AutoPtr<IInteger> number = IInteger::Probe(obj);
    if (nullptr == number) {
        return -1;
    }
    Integer value = 0;
    number->GetValue(value);
    return value;
}

/**
 * A thing that is counted when it is let go of, which is how this test asks
 * whether what a place held is given back: a hold taken and not handed back
 * is a thing that is never let go of at all, however often the place is
 * changed or asked of.
 */
class Counted
    : public Runnable
{
public:
    COMO_INTERFACE_DECL();

    ~Counted()
    {
        sGone++;
    }

    ECode Run() override
    {
        return NOERROR;
    }

    static std::atomic<Integer> sGone;
};

COMO_INTERFACE_IMPL_1(Counted, Runnable, IRunnable);

std::atomic<Integer> Counted::sGone;

static AutoPtr<IInterface> NewCounted()
{
    AutoPtr<Counted> made = new Counted();
    return made->Probe(IID_IInterface);
}

/**
 * A counter that is not atomic itself, changed only through the place being
 * tested: each thread takes what is there, makes the next number, and puts
 * it back, but only when what is there is still what it took - so the count
 * is right only if CompareAndSet really does refuse to change what has been
 * changed in the meantime.
 */
class Counter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < 500; i++) {
            while (true) {
                AutoPtr<IInterface> held;
                sPlace->Get(held);
                Integer next = NumberOf(held) + 1;
                Boolean changed = false;
                AutoPtr<IInterface> made = NewNumber(next);
                sPlace->CompareAndSet(held, made, &changed);
                if (changed) {
                    break;
                }
            }
        }
        return NOERROR;
    }

    static IAtomicReference* sPlace;
};

IAtomicReference* Counter::sPlace = nullptr;

COMO_INTERFACE_IMPL_1(Counter, Thread, IThread);

TEST(AtomicReferenceTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IAtomicReference> place;
    ASSERT_EQ(NOERROR, CAtomicReference::New(
            IID_IAtomicReference, (IInterface**)&place));
    ASSERT_NE(nullptr, place.Get());

    // Made holding nothing.
    AutoPtr<IInterface> held;
    EXPECT_EQ(NOERROR, place->Get(held));
    EXPECT_TRUE(nullptr == held.Get());

    // Or made holding what it was given.
    AutoPtr<IAtomicReference> withOne;
    ASSERT_EQ(NOERROR, CAtomicReference::New(NewNumber(7),
            IID_IAtomicReference, (IInterface**)&withOne));
    AutoPtr<IInterface> seven;
    EXPECT_EQ(NOERROR, withOne->Get(seven));
    EXPECT_EQ(7, NumberOf(seven));
}

TEST(AtomicReferenceTest, WhatIsPutInIsWhatIsAskedOfIt)
{
    AutoPtr<IAtomicReference> place;
    ASSERT_EQ(NOERROR, CAtomicReference::New(
            IID_IAtomicReference, (IInterface**)&place));

    AutoPtr<IInterface> one = NewNumber(1);
    EXPECT_EQ(NOERROR, place->Set(one));

    AutoPtr<IInterface> held;
    EXPECT_EQ(NOERROR, place->Get(held));
    EXPECT_EQ(1, NumberOf(held));

    // What was taken out is still answerable after the place has been made
    // to hold something else: it is held by the caller now, not by the place.
    EXPECT_EQ(NOERROR, place->Set(NewNumber(2)));
    EXPECT_EQ(1, NumberOf(held));

    AutoPtr<IInterface> again;
    EXPECT_EQ(NOERROR, place->Get(again));
    EXPECT_EQ(2, NumberOf(again));

    // Holding nothing again is allowed.
    EXPECT_EQ(NOERROR, place->Set(nullptr));
    AutoPtr<IInterface> nothing;
    EXPECT_EQ(NOERROR, place->Get(nothing));
    EXPECT_TRUE(nullptr == nothing.Get());
}

TEST(AtomicReferenceTest, ChangingItAnswersWhatItHeldBefore)
{
    AutoPtr<IAtomicReference> place;
    ASSERT_EQ(NOERROR, CAtomicReference::New(NewNumber(3),
            IID_IAtomicReference, (IInterface**)&place));

    AutoPtr<IInterface> before;
    EXPECT_EQ(NOERROR, place->GetAndSet(NewNumber(4), before));
    EXPECT_EQ(3, NumberOf(before));

    AutoPtr<IInterface> held;
    EXPECT_EQ(NOERROR, place->Get(held));
    EXPECT_EQ(4, NumberOf(held));
}

TEST(AtomicReferenceTest, ItIsChangedOnlyWhileItHoldsWhatTheCallerExpects)
{
    AutoPtr<IAtomicReference> place;
    ASSERT_EQ(NOERROR, CAtomicReference::New(NewNumber(5),
            IID_IAtomicReference, (IInterface**)&place));

    // Not what it holds: nothing is changed.
    Boolean changed = true;
    AutoPtr<IInterface> wrong = NewNumber(6);
    EXPECT_EQ(NOERROR, place->CompareAndSet(wrong, NewNumber(7), &changed));
    EXPECT_FALSE(changed);

    AutoPtr<IInterface> held;
    EXPECT_EQ(NOERROR, place->Get(held));
    EXPECT_EQ(5, NumberOf(held));

    // What it holds: it is changed, and what was taken out of it is let go
    // of by it and kept for the caller.
    EXPECT_EQ(NOERROR, place->CompareAndSet(held, NewNumber(8), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(5, NumberOf(held));

    AutoPtr<IInterface> after;
    EXPECT_EQ(NOERROR, place->Get(after));
    EXPECT_EQ(8, NumberOf(after));

    // Making it hold nothing is a change like any other.
    EXPECT_EQ(NOERROR, place->CompareAndSet(after, nullptr, &changed));
    EXPECT_TRUE(changed);
    AutoPtr<IInterface> nothing;
    EXPECT_EQ(NOERROR, place->Get(nothing));
    EXPECT_TRUE(nullptr == nothing.Get());

    // The one that may answer "no" although it does hold what was expected
    // changes it or does not, and says which.
    AutoPtr<IInterface> one = NewNumber(1);
    EXPECT_EQ(NOERROR, place->Set(one));
    EXPECT_EQ(NOERROR, place->WeakCompareAndSet(one, NewNumber(2), &changed));
    AutoPtr<IInterface> held2;
    EXPECT_EQ(NOERROR, place->Get(held2));
    EXPECT_TRUE((changed && 2 == NumberOf(held2))
            || (!changed && 1 == NumberOf(held2)));
}

TEST(AtomicReferenceTest, ManyThreadsChangingItAtOnceLoseNothing)
{
    AutoPtr<IAtomicReference> place;
    ASSERT_EQ(NOERROR, CAtomicReference::New(NewNumber(0),
            IID_IAtomicReference, (IInterface**)&place));

    Counter::sPlace = place;

    const Integer THREADS = 8;
    AutoPtr<Counter> counters[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        counters[i] = new Counter();
        counters[i]->Constructor();
        ASSERT_EQ(NOERROR, counters[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        counters[i]->Join(30000);
    }

    AutoPtr<IInterface> held;
    EXPECT_EQ(NOERROR, place->Get(held));
    EXPECT_EQ(THREADS * 500, NumberOf(held))
            << "each thread added one 500 times, and none was lost";
}

TEST(AtomicReferenceTest, WhatIsAskedOfItIsLetGoOfWhenThePlaceIsChanged)
{
    Counted::sGone = 0;
    {
        AutoPtr<IAtomicReference> place;
        AutoPtr<IInterface> first = NewCounted();
        ASSERT_EQ(NOERROR, CAtomicReference::New(first,
                IID_IAtomicReference, (IInterface**)&place));

        // Asked for again and again: every asking takes a hold of its own,
        // and every one of them has to be given back.
        for (Integer i = 0; i < 100; i++) {
            AutoPtr<IInterface> held;
            ASSERT_EQ(NOERROR, place->Get(held));
            EXPECT_TRUE(first.Get() == held.Get());
        }
        first = nullptr;

        // Changed for another: what this place held is nobody's now.
        ASSERT_EQ(NOERROR, place->Set(NewCounted()));
    }
    EXPECT_EQ(2, Counted::sGone.load())
            << "both of the things this place was given were let go of";
}

TEST(AtomicReferenceTest, WhatIsHandedOverByAChangeIsLetGoOfWhenTheCallerIs)
{
    Counted::sGone = 0;
    {
        AutoPtr<IAtomicReference> place;
        AutoPtr<IInterface> first = NewCounted();
        ASSERT_EQ(NOERROR, CAtomicReference::New(first,
                IID_IAtomicReference, (IInterface**)&place));

        AutoPtr<IInterface> got;
        ASSERT_EQ(NOERROR, place->GetAndSet(NewCounted(), got));
        EXPECT_TRUE(first.Get() == got.Get());

        // What was handed over is held by the caller and by nobody else: the
        // place holds the other one, and the caller holds this one.
        first = nullptr;
        got = nullptr;
    }
    EXPECT_EQ(2, Counted::sGone.load())
            << "what a change hands over is let go of when the caller is";
}


//--------------------------------------------------------------------------
// What java.util.concurrent.atomic.AtomicReference answers to all of these, and the
// same questions asked of this one. Nothing here waits for anything, so what
// is answered does not depend on when it is asked.
//
// The first step makes a place for one object:
//
//   n        one holding nothing
//   n:#1     one holding #1
//
// The steps that can be asked of it:
//
//   //   n        one made holding nothing
   //   n:#1     one made holding #1
   //   g        Get()          s:#1     Set(#1)
   //   gas:#1   GetAndSet(#1)
   //   cas:#1=#2    CompareAndSet(#1, #2)
   //   wcas:#1=#2   WeakCompareAndSet(#1, #2)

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
    AutoPtr<IAtomicReference> ref;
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
        String one, two;
        if (step.Equals("n")) {
            AppendNothing(out, CAtomicReference::New(IID_IAtomicReference,
                    (IInterface**)&ref));
        }
        else if (step.StartsWith("n:")) {
            AppendNothing(out, CAtomicReference::New(
                    ThingIn(step.Substring(2, step.GetLength())),
                    IID_IAtomicReference, (IInterface**)&ref));
        }
        else if (step.Equals("g")) {
            if (FAILED(ref->Get(held))) {
                out += String("!Refused,");
            }
            else {
                AppendTheThing(out, held);
            }
        }
        else if (step.StartsWith("s:")) {
            AppendNothing(out, ref->Set(ThingIn(step.Substring(2,
                    step.GetLength()))));
        }
        else if (step.StartsWith("gas:")) {
            ECode ec = ref->GetAndSet(ThingIn(step.Substring(4,
                    step.GetLength())), held);
            if (FAILED(ec)) {
                out += String("!Refused,");
            }
            else {
                AppendTheThing(out, held);
            }
        }
        else if (step.StartsWith("cas:") || step.StartsWith("wcas:")) {
            Integer cut = step.IndexOf(":");
            HalvesOf(step.Substring(cut + 1, step.GetLength()), one, two);
            Boolean done = false;
            ECode ec;
            if (step.StartsWith("cas:")) {
                ec = ref->CompareAndSet(ThingIn(one), ThingIn(two), &done);
            }
            else {
                ec = ref->WeakCompareAndSet(ThingIn(one), ThingIn(two), &done);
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
    { "n;g", "-,~," },
    { "n:#1;g", "-,#1," },
    { "n;g;cas:~=#1;g", "-,~,true,#1," },
    { "n;cas:#1=#2;g", "-,false,~," },
    { "n:#1;cas:~=#2;g", "-,false,#1," },
    { "n:#1;cas:#1=#2;g", "-,true,#2," },
    { "n:#1;wcas:~=#2;g", "-,false,#1," },
    { "n:#1;wcas:#1=#2;g", "-,true,#2," },
    { "n:#1;s:#2;g", "-,-,#2," },
    { "n:#1;s:~;g", "-,-,~," },
    { "n:#1;gas:#2;g", "-,#1,#2," },
    { "n;gas:#1;g", "-,~,#1," },
    { "n:#1;gas:#1;g", "-,#1,#1," },
    { "n:#1;cas:~=#2;g;cas:#2=#3;g", "-,false,#1,false,#1," },
    { "n:#1;g;g", "-,#1,#1," },
    { "n:#1;cas:#1e=#2;g", "-,false,#1," },
    { "n:#1e;cas:#1=#2;g", "-,false,#1e," },
    { "n:#1e;cas:#1e=#2;g", "-,true,#2," },
    { "n:#1e;g", "-,#1e," },
    { "n:#1;wcas:#1e=#2;g", "-,false,#1," },
};

/**
 * Every line of the table above, asked of this one in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.atomic.AtomicReference itself, so a line that
 * disagrees is a place where this one and that one part company.
 */
TEST(AtomicReferenceTest, WhatJavaAnswersToEachOfThese)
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

/*--------------------------------------------------------------------------
 * What java writes of one: String.valueOf(get()), so the object's own text,
 * and "null" for a place holding nothing.
 *------------------------------------------------------------------------*/
TEST(AtomicReferenceTest, WhatJavaWritesOfIt)
{
    AutoPtr<IAtomicReference> empty;
    ASSERT_EQ(NOERROR, CAtomicReference::New(IID_IAtomicReference,
            (IInterface**)&empty));
    AutoPtr<IObject> emptyObject = IObject::Probe(empty.Get());
    ASSERT_TRUE(nullptr != emptyObject.Get());

    String text;
    EXPECT_EQ(NOERROR, emptyObject->ToString(text));
    EXPECT_STREQ("null", text.string());

    AutoPtr<IAtomicReference> place;
    ASSERT_EQ(NOERROR, CAtomicReference::New(NewNumber(42), IID_IAtomicReference,
            (IInterface**)&place));
    AutoPtr<IObject> object = IObject::Probe(place.Get());
    ASSERT_TRUE(nullptr != object.Get());
    text = String("");
    EXPECT_EQ(NOERROR, object->ToString(text));
    EXPECT_STREQ("42", text.string());
}
