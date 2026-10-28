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
 * What is asked of a row of places that hold objects and that several threads
 * may change at once: CAtomicReferenceArray, the counterpart of
 * java.util.concurrent.atomic.AtomicReferenceArray.
 *
 * How many places it has is named at the making of it and never changes; what is
 * asked of a place that is not in it is refused; every place may hold nothing;
 * and whether two objects are the same, which is what CompareAndSet asks, is
 * whether they are the very same object.
 *
 * What java says about the numbers was read off a JDK on this machine first,
 * as it was for the rest of this package.
 */
#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include "como.util.concurrent.atomic.CAtomicReferenceArray.h"
#include "como.util.concurrent.atomic.IAtomicReferenceArray.h"

#include <como/core/Thread.h>
#include <comosp.h>
#include <test/gtest.h>

#include <vector>

using namespace como;
using como::core::CInteger;
using como::core::E_ILLEGAL_STATE_EXCEPTION;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
using como::core::IID_IInteger;
using como::core::IInteger;
using como::core::Thread;
using como::util::concurrent::atomic::CAtomicReferenceArray;
using como::util::concurrent::atomic::IAtomicReferenceArray;
using como::util::concurrent::atomic::IID_IAtomicReferenceArray;

static AutoPtr<IAtomicReferenceArray> NewRow(
    /* [in] */ Integer length)
{
    AutoPtr<IAtomicReferenceArray> row;
    CAtomicReferenceArray::New(length, IID_IAtomicReferenceArray,
            (IInterface**)&row);
    return row;
}

/** A thing to put in a place: an Integer in a wrapper class. */
static AutoPtr<IInterface> NewIntegerObject(
    /* [in] */ Integer value)
{
    AutoPtr<IInterface> obj;
    CInteger::New(value, IID_IInteger, (IInterface**)&obj);
    return obj;
}

static Integer ValueOf(
    /* [in] */ IInterface* obj)
{
    Integer value = -1;
    if (nullptr != obj) {
        IInteger::Probe(obj)->GetValue(value);
    }
    return value;
}

//-------------------------------------------------------------------------

/**
 * What is asked of one the moment it is made: it has as many places as it was
 * made with and every one of them holds nothing. A row of no places answers
 * nothing to every place, and a length less than nothing is refused.
 */
TEST(AtomicReferenceArrayTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IAtomicReferenceArray> row = NewRow(3);
    ASSERT_TRUE(nullptr != row.Get());

    Integer length = -1;
    EXPECT_EQ(NOERROR, row->GetLength(length));
    EXPECT_EQ(3, length);

    AutoPtr<IInterface> held = NewIntegerObject(1);
    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, row->Get(i, held));
        EXPECT_TRUE(nullptr == held.Get());
    }

    AutoPtr<IAtomicReferenceArray> none = NewRow(0);
    ASSERT_TRUE(nullptr != none.Get());
    EXPECT_EQ(NOERROR, none->GetLength(length));
    EXPECT_EQ(0, length);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, none->Get(0, held));

    AutoPtr<IAtomicReferenceArray> refused;
    EXPECT_EQ(E_NEGATIVE_ARRAY_SIZE_EXCEPTION, CAtomicReferenceArray::New(-1,
            IID_IAtomicReferenceArray, (IInterface**)&refused));
    EXPECT_TRUE(nullptr == refused.Get());
}

/**
 * What is asked of a place that is not in the row is refused, by every call
 * there is, and nothing that was refused changed what is in it.
 */
TEST(AtomicReferenceArrayTest, WhatIsAskedOfAPlaceThatIsNotInTheRowIsRefused)
{
    AutoPtr<IAtomicReferenceArray> row = NewRow(2);
    ASSERT_TRUE(nullptr != row.Get());
    ASSERT_EQ(NOERROR, row->Set(0, NewIntegerObject(11)));
    ASSERT_EQ(NOERROR, row->Set(1, NewIntegerObject(22)));

    const Integer ASKED[] = { -1, 2 };
    for (Integer a = 0; a < 2; a++) {
        Integer i = ASKED[a];

        // Nothing is handed over by a call that is refused: what the caller
        // had is left as it was.
        AutoPtr<IInterface> held = NewIntegerObject(0);
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, row->Get(i, held));
        EXPECT_EQ(0, ValueOf(held));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                row->Set(i, NewIntegerObject(99)));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                row->GetAndSet(i, NewIntegerObject(99), held));
        EXPECT_EQ(0, ValueOf(held));

        Boolean succeeded = true;
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, row->CompareAndSet(i,
                NewIntegerObject(0), NewIntegerObject(1), &succeeded));
        EXPECT_FALSE(succeeded);
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, row->WeakCompareAndSet(i,
                NewIntegerObject(0), NewIntegerObject(1), &succeeded));
        EXPECT_FALSE(succeeded);

        AutoPtr<IInterface> still;
        EXPECT_EQ(NOERROR, row->Get(0, still));
        EXPECT_EQ(11, ValueOf(still));
        EXPECT_EQ(NOERROR, row->Get(1, still));
        EXPECT_EQ(22, ValueOf(still));
    }
}

/**
 * What is put in a place is what comes out of it, holding nothing is something
 * a place may be made to hold again, and what is handed over when a place is
 * made to hold something else is what it held before.
 */
TEST(AtomicReferenceArrayTest, WhatIsPutInAPlaceIsWhatComesOutOfIt)
{
    AutoPtr<IAtomicReferenceArray> row = NewRow(2);
    ASSERT_TRUE(nullptr != row.Get());

    AutoPtr<IInterface> first = NewIntegerObject(5);
    EXPECT_EQ(NOERROR, row->Set(0, first));

    AutoPtr<IInterface> held;
    EXPECT_EQ(NOERROR, row->Get(0, held));
    EXPECT_TRUE(first.Get() == held.Get()) << "the very same object";
    EXPECT_EQ(5, ValueOf(held));

    // The other place is its own, and is still holding nothing.
    EXPECT_EQ(NOERROR, row->Get(1, held));
    EXPECT_TRUE(nullptr == held.Get());

    // Making a place hold something else hands back what it held before.
    AutoPtr<IInterface> second = NewIntegerObject(6);
    EXPECT_EQ(NOERROR, row->GetAndSet(0, second, held));
    EXPECT_TRUE(first.Get() == held.Get());
    EXPECT_EQ(NOERROR, row->Get(0, held));
    EXPECT_TRUE(second.Get() == held.Get());
    EXPECT_EQ(6, ValueOf(held));

    // Holding nothing again is something a place may be made to hold.
    EXPECT_EQ(NOERROR, row->Set(0, nullptr));
    EXPECT_EQ(NOERROR, row->Get(0, held));
    EXPECT_TRUE(nullptr == held.Get());
}

/**
 * CompareAndSet asks whether the place holds the very same object and not
 * whether what it holds is equal to it: two wrappers holding the same number
 * are two things, which is what java's AtomicReferenceArray does with ==.
 */
TEST(AtomicReferenceArrayTest, WhatCountAsTheSameObject)
{
    AutoPtr<IAtomicReferenceArray> row = NewRow(1);
    ASSERT_TRUE(nullptr != row.Get());

    AutoPtr<IInterface> held = NewIntegerObject(7);
    ASSERT_EQ(NOERROR, row->Set(0, held));

    // Another wrapper holding the same number is not the same object.
    Boolean succeeded = true;
    EXPECT_EQ(NOERROR, row->CompareAndSet(0, NewIntegerObject(7),
            NewIntegerObject(8), &succeeded));
    EXPECT_FALSE(succeeded);

    AutoPtr<IInterface> still;
    EXPECT_EQ(NOERROR, row->Get(0, still));
    EXPECT_TRUE(held.Get() == still.Get());
    EXPECT_EQ(7, ValueOf(still));

    // The very same object is, and the place is made to hold the new one.
    AutoPtr<IInterface> update = NewIntegerObject(9);
    succeeded = false;
    EXPECT_EQ(NOERROR, row->CompareAndSet(0, held, update, &succeeded));
    EXPECT_TRUE(succeeded);
    EXPECT_EQ(NOERROR, row->Get(0, still));
    EXPECT_TRUE(update.Get() == still.Get());
    EXPECT_EQ(9, ValueOf(still));

    // And holding nothing is something a place can be expected to hold.
    succeeded = false;
    EXPECT_EQ(NOERROR, row->CompareAndSet(0, update, nullptr, &succeeded));
    EXPECT_TRUE(succeeded);
    EXPECT_EQ(NOERROR, row->Get(0, still));
    EXPECT_TRUE(nullptr == still.Get());

    // WeakCompareAndSet answers the same question.
    succeeded = false;
    EXPECT_EQ(NOERROR, row->WeakCompareAndSet(0, nullptr, update, &succeeded));
    EXPECT_TRUE(succeeded);
    EXPECT_EQ(NOERROR, row->Get(0, still));
    EXPECT_TRUE(update.Get() == still.Get());
}

/**
 * One made from a row of objects holds what that row held, and holds on to them:
 * what happens to the row it was made from afterwards is nothing to it.
 */
TEST(AtomicReferenceArrayTest, OneMadeFromARowOfObjects)
{
    AutoPtr<IInterface> one = NewIntegerObject(1);
    AutoPtr<IInterface> two = NewIntegerObject(2);

    Array<IInterface*> values;
    values.Alloc(2);
    ASSERT_TRUE(2 == values.GetLength());
    values.Set(0, one);
    values.Set(1, two);

    AutoPtr<IAtomicReferenceArray> row;
    ASSERT_EQ(NOERROR, CAtomicReferenceArray::New(values,
            IID_IAtomicReferenceArray, (IInterface**)&row));
    ASSERT_TRUE(nullptr != row.Get());

    Integer length = -1;
    EXPECT_EQ(NOERROR, row->GetLength(length));
    EXPECT_EQ(2, length);

    AutoPtr<IInterface> held;
    EXPECT_EQ(NOERROR, row->Get(0, held));
    EXPECT_TRUE(one.Get() == held.Get());
    EXPECT_EQ(NOERROR, row->Get(1, held));
    EXPECT_TRUE(two.Get() == held.Get());

    // What it was made from is its own.
    values.Set(0, nullptr);
    EXPECT_EQ(NOERROR, row->Get(0, held));
    EXPECT_TRUE(one.Get() == held.Get());
    EXPECT_EQ(1, ValueOf(held));
}

/**
 * Several threads making places hold things at once lose nothing that was put
 * in, and nothing is let go of under a caller: what a place holds is held on to
 * for as long as the place holds it, which is why this row is guarded by a lock
 * rather than by one instruction.
 */
TEST(AtomicReferenceArrayTest, SeveralThreadsAtOnceLoseNothingThatWasPutIn)
{
    const Integer THREADS = 8;
    const Integer TIMES = 2000;

    AutoPtr<IAtomicReferenceArray> row = NewRow(THREADS);
    ASSERT_TRUE(nullptr != row.Get());

    class Putter
        : public Thread
    {
    public:
        Putter(
            /* [in] */ IAtomicReferenceArray* row,
            /* [in] */ Integer place,
            /* [in] */ Integer times)
            : mRow(row)
            , mPlace(place)
            , mTimes(times)
        {}

        ECode Run() override
        {
            for (Integer t = 0; t < mTimes; t++) {
                AutoPtr<IInterface> made;
                CInteger::New(t, IID_IInteger, (IInterface**)&made);
                ECode ec = mRow->Set(mPlace, made);
                if (NOERROR != ec) {
                    return ec;
                }
                AutoPtr<IInterface> held;
                ec = mRow->Get(mPlace, held);
                if (NOERROR != ec) {
                    return ec;
                }
                Integer value = -1;
                if (nullptr == held.Get()) {
                    return E_ILLEGAL_STATE_EXCEPTION;
                }
                IInteger::Probe(held)->GetValue(value);
                if (value < 0) {
                    return E_ILLEGAL_STATE_EXCEPTION;
                }
            }
            return NOERROR;
        }

    private:
        IAtomicReferenceArray* mRow;
        Integer mPlace;
        Integer mTimes;
    };

    std::vector<AutoPtr<Thread>> threads;
    for (Integer t = 0; t < THREADS; t++) {
        AutoPtr<Putter> putter = new Putter(row, t, TIMES);
        putter->Constructor();
        threads.push_back((Thread*)putter.Get());
        ASSERT_EQ(NOERROR, putter->Start());
    }
    for (AutoPtr<Thread>& one : threads) {
        ASSERT_EQ(NOERROR, one->Join(60000));
    }

    // Every place still holds something, and it is a whole thing.
    for (Integer p = 0; p < THREADS; p++) {
        AutoPtr<IInterface> held;
        EXPECT_EQ(NOERROR, row->Get(p, held));
        EXPECT_TRUE(nullptr != held.Get()) << "place " << p;
        EXPECT_LE(0, ValueOf(held)) << "place " << p;
    }
}


//--------------------------------------------------------------------------
// What java.util.concurrent.atomic.AtomicReferenceArray answers to all of these, and the
// same questions asked of this one. Nothing here waits for anything, so what
// is answered does not depend on when it is asked.
//
// The first step makes the row:
//
//   n:K     a row of K places, every one of them holding nothing
//   r:a,b,c one made out of that row
//
// The steps that can be asked of it:
//
//   ln      GetLength()        g:i        Get(i)
//   s:i=v   Set(i, v)          gas:i=v    GetAndSet(i, v)
//   cas:i=e=v    CompareAndSet(i, expected, update)
//   wcas:i=e=v   WeakCompareAndSet(i, expected, update)
//
// ~ in an answer is what was answered as nothing; - is what a call answers
// that gives nothing back; true/false; and !Name is what a refusal is called
// in java.
//
// java raises ArrayIndexOutOfBoundsException where this library raises
// IndexOutOfBoundsException, and the one is a kind of the other, so the table
// asks for the shorter name and both answers count as the same.
//--------------------------------------------------------------------------

/** The name java gives to what this library answers when it refuses. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("IndexOutOfBoundsException");
    }
    if (ec == como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION) {
        return String("NegativeArraySizeException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    return String("Refused");
}

/** What a refusal looks like in the table: !Name, */
static void AppendWhatWentWrong(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    out += String("!") + NameOfWhatWentWrong(ec) + String(",");
}

/** What a call that gives nothing back looks like: -, or !Name when refused. */
static void AppendNothing(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    if (FAILED(ec)) {
        AppendWhatWentWrong(out, ec);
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

/** The place a step names. */
static Integer PlaceIn(
    /* [in] */ const String& text)
{
    return atoi(text.string());
}

/** The two halves of a step like s:i=v, cut at the = */
static void Split(
    /* [in] */ const String& step,
    /* [in] */ Integer from,
    /* [out] */ String& one,
    /* [out] */ String& two)
{
    Integer bar = step.IndexOf("=", from);
    one = step.Substring(from, bar);
    two = step.Substring(bar + 1, step.GetLength());
}

/** How many places a row of things is made from: r:a,b,c, and r: is none. */
static Integer HowManyPlaces(
    /* [in] */ const String& text)
{
    if (text.GetLength() == 0) {
        return 0;
    }
    Integer places = 1;
    for (Integer i = 0; i < text.GetLength(); i++) {
        if (text.Substring(i, i + 1).Equals(",")) {
            places++;
        }
    }
    return places;
}

/** The things #1, #2 and #3 stand for, one row of them for every line. */
static AutoPtr<IInterface> sThings[3];

/** What a line is asked of: a thing of its own for every one of them. */
static void MakeTheThings()
{
    for (Integer i = 0; i < 3; i++) {
        sThings[i] = NewIntegerObject(i + 1);
    }
}

/** #1, #2 and #3 for the thing it is, ~ for nothing at all. */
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
    Integer which = atoi(text.Substring(1, text.GetLength()).string());
    return sThings[which - 1];
}

/** What a row of things is made from: r:#1,#2, and r: is a row of none. */
static Array<IInterface*> RowIn(
    /* [in] */ const String& text)
{
    Array<IInterface*> from;
    from.Alloc(HowManyPlaces(text));
    Integer at = 0;
    Integer start = 0;
    while (at < from.GetLength()) {
        Integer comma = text.IndexOf(",", start);
        if (comma < 0) {
            comma = text.GetLength();
        }
        from.Set(at, ThingIn(text.Substring(start, comma)));
        at++;
        start = comma + 1;
    }
    return from;
}

static void AppendTheThing(
    /* [in] */ String& out,
    /* [in] */ IInterface* obj)
{
    out += WhichThing(obj) + String(",");
}

/** Asks the row everything the line asks, and answers the way java did. */
static String AskOfARow(
    /* [in] */ const char* line)
{
    String out;
    AutoPtr<IAtomicReferenceArray> row;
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

        if (step.StartsWith("n:")) {
            AutoPtr<IAtomicReferenceArray> made;
            ECode ec = CAtomicReferenceArray::New(PlaceIn(step.Substring(2,
                    step.GetLength())), IID_IAtomicReferenceArray,
                    (IInterface**)&made);
            AppendNothing(out, ec);
            if (SUCCEEDED(ec)) {
                row = made;
            }
            continue;
        }
        if (step.StartsWith("r:")) {
            Array<IInterface*> values = RowIn(step.Substring(2,
                    step.GetLength()));
            AutoPtr<IAtomicReferenceArray> made;
            ECode ec = CAtomicReferenceArray::New(values,
                    IID_IAtomicReferenceArray, (IInterface**)&made);
            AppendNothing(out, ec);
            if (SUCCEEDED(ec)) {
                row = made;
            }
            continue;
        }

        // Nothing can be asked of a row that was never made.
        if (nullptr == row.Get()) {
            AppendWhatWentWrong(out, como::core::E_NULL_POINTER_EXCEPTION);
            continue;
        }

        ECode ec = NOERROR;
        AutoPtr<IInterface> held;
        String place, other;
        if (step.Equals("ln")) {
            Integer length = -1;
            ec = row->GetLength(length);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendHowMany(out, length);
            }
        }
        else if (step.StartsWith("gas:")) {
            Split(step, 4, place, other);
            ec = row->GetAndSet(PlaceIn(place), ThingIn(other), held);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendTheThing(out, held);
            }
        }
        else if (step.StartsWith("cas:") || step.StartsWith("wcas:")) {
            Integer cut = step.IndexOf(":");
            String tail = step.Substring(cut + 1, step.GetLength());
            Integer first = tail.IndexOf("=");
            Integer second = tail.IndexOf("=", first + 1);
            IInterface* expect = ThingIn(tail.Substring(first + 1, second));
            IInterface* update = ThingIn(tail.Substring(second + 1,
                    tail.GetLength()));
            Boolean succeeded = false;
            if (step.StartsWith("cas:")) {
                ec = row->CompareAndSet(PlaceIn(tail.Substring(0, first)),
                        expect, update, &succeeded);
            }
            else {
                ec = row->WeakCompareAndSet(PlaceIn(tail.Substring(0, first)),
                        expect, update, &succeeded);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhether(out, succeeded);
            }
        }
        else if (step.StartsWith("g:")) {
            ec = row->Get(PlaceIn(step.Substring(2, step.GetLength())), held);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendTheThing(out, held);
            }
        }
        else if (step.StartsWith("s:")) {
            Split(step, 2, place, other);
            AppendNothing(out, row->Set(PlaceIn(place), ThingIn(other)));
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

static const WhatJavaAnswered JAVA_ANSWERED_OF_A_ROW[] = {
    { "n:3;ln;g:0;g:1;g:2", "-,3,~,~,~," },
    { "n:0;ln;g:0;s:0=#1;gas:0=#1;cas:0=#1=#2", "-,0,!IndexOutOfBoundsException,!IndexOutOfBoundsException,!IndexOutOfBoundsException,!IndexOutOfBoundsException," },
    { "n:-1", "!NegativeArraySizeException," },
    { "n:2;s:0=#1;s:1=#2;g:-1;g:2;gas:2=#1;cas:2=#2=#3;g:1", "-,-,-,!IndexOutOfBoundsException,!IndexOutOfBoundsException,!IndexOutOfBoundsException,!IndexOutOfBoundsException,#2," },
    { "r:#1,#2;ln;g:0;g:1", "-,2,#1,#2," },
    { "r:#1,#2,#3;ln;g:0;g:1;g:2", "-,3,#1,#2,#3," },
    { "r:;ln;g:0", "-,0,!IndexOutOfBoundsException," },
    { "r:~,#2;ln;g:0;g:1", "-,2,~,#2," },
    { "r:#1;ln;g:0;s:0=#2;g:0", "-,1,#1,-,#2," },
    { "n:2;s:0=#1;cas:0=#1=#2;g:0", "-,-,true,#2," },
    { "n:2;s:0=#1;cas:0=#2=#3;g:0", "-,-,false,#1," },
    { "n:2;s:0=#1;wcas:0=#1=#2;g:0", "-,-,true,#2," },
    { "n:2;s:0=#1;wcas:0=#2=#3;g:0", "-,-,false,#1," },
    { "n:2;cas:0=~=#1;g:0", "-,true,#1," },
    { "n:2;s:0=#1;cas:0=~=#2;g:0", "-,-,false,#1," },
    { "n:2;s:0=#1;gas:0=~;g:0", "-,-,#1,~," },
    { "n:2;s:0=~;s:0=#1;g:0", "-,-,-,#1," },
    { "n:2;s:0=#1;gas:0=#2;g:0;s:0=~;g:0", "-,-,#1,#2,-,~," },
};

/**
 * Every line of the table above, asked of this row in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.atomic.AtomicReferenceArray itself, so a line that
 * disagrees is a place where this row and that one part company.
 */
TEST(AtomicReferenceArrayTest, WhatJavaAnswersToEachOfThese)
{
    Integer lines = (Integer)(sizeof(JAVA_ANSWERED_OF_A_ROW) /
            sizeof(JAVA_ANSWERED_OF_A_ROW[0]));
    for (Integer i = 0; i < lines; i++) {
        String got = AskOfARow(JAVA_ANSWERED_OF_A_ROW[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_ROW[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_ROW[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED_OF_A_ROW[i].answers;
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}

/*--------------------------------------------------------------------------
 * What java writes of it: Arrays.toString of String.valueOf of each place, so
 * "[a, b]", "[null, x]" and "[]" for none.
 *------------------------------------------------------------------------*/
TEST(AtomicReferenceArrayTest, WhatJavaWritesOfIt)
{
    AutoPtr<IAtomicReferenceArray> none = NewRow(0);
    ASSERT_TRUE(nullptr != none.Get());
    AutoPtr<IObject> noneObject = IObject::Probe(none.Get());
    ASSERT_TRUE(nullptr != noneObject.Get());
    String text;
    EXPECT_EQ(NOERROR, noneObject->ToString(text));
    EXPECT_STREQ("[]", text.string());

    AutoPtr<IAtomicReferenceArray> row = NewRow(2);
    ASSERT_TRUE(nullptr != row.Get());
    EXPECT_EQ(NOERROR, row->Set(0, NewIntegerObject(6)));
    EXPECT_EQ(NOERROR, row->Set(1, NewIntegerObject(7)));
    AutoPtr<IObject> object = IObject::Probe(row.Get());
    ASSERT_TRUE(nullptr != object.Get());
    text = String("");
    EXPECT_EQ(NOERROR, object->ToString(text));
    EXPECT_STREQ("[6, 7]", text.string());

    /* A place holding nothing reads as "null", as String.valueOf writes it. */
    EXPECT_EQ(NOERROR, row->Set(0, nullptr));
    text = String("");
    EXPECT_EQ(NOERROR, object->ToString(text));
    EXPECT_STREQ("[null, 7]", text.string());
}
