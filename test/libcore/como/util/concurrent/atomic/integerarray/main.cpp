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
 * What is asked of a row of counts that several threads may change at once:
 * CAtomicIntegerArray, the counterpart of
 * java.util.concurrent.atomic.AtomicIntegerArray.
 *
 * How many places it has is named at the making of it and never changes; what
 * is asked of a place that is not in it is refused; and every call that changes
 * a place changes it without another thread being able to see it half done,
 * which is what the row is for.
 *
 * What java says about the numbers was read off a JDK on this machine first,
 * as it was for the rest of this package.
 */
#include "como.util.concurrent.atomic.CAtomicIntegerArray.h"
#include "como.util.concurrent.atomic.IAtomicIntegerArray.h"

#include <como/core/Thread.h>
#include <comosp.h>
#include <test/gtest.h>

#include <vector>

using namespace como;
using como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION;
using como::core::E_NEGATIVE_ARRAY_SIZE_EXCEPTION;
using como::core::Thread;
using como::util::concurrent::atomic::CAtomicIntegerArray;
using como::util::concurrent::atomic::IAtomicIntegerArray;
using como::util::concurrent::atomic::IID_IAtomicIntegerArray;

static AutoPtr<IAtomicIntegerArray> NewRow(
    /* [in] */ Integer length)
{
    AutoPtr<IAtomicIntegerArray> row;
    CAtomicIntegerArray::New(length, IID_IAtomicIntegerArray,
            (IInterface**)&row);
    return row;
}

//-------------------------------------------------------------------------

/**
 * What is asked of one the moment it is made: it has as many places as it was
 * made with, every one of them at nothing, and its length is the one thing it
 * answers about itself. A length of nothing is a row with no places in it at
 * all, and a length less than nothing is refused, the way java raises
 * NegativeArraySizeException.
 */
TEST(AtomicIntegerArrayTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IAtomicIntegerArray> row = NewRow(3);
    ASSERT_TRUE(nullptr != row.Get());

    Integer length = -1;
    EXPECT_EQ(NOERROR, row->GetLength(length));
    EXPECT_EQ(3, length);

    Integer value = -1;
    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, row->Get(i, value));
        EXPECT_EQ(0, value);
    }

    // A row of no places answers nothing to every place, and is still a row.
    AutoPtr<IAtomicIntegerArray> none = NewRow(0);
    ASSERT_TRUE(nullptr != none.Get());
    EXPECT_EQ(NOERROR, none->GetLength(length));
    EXPECT_EQ(0, length);
    EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, none->Get(0, value));

    // A length less than nothing is refused.
    AutoPtr<IAtomicIntegerArray> refused = NewRow(-1);
    EXPECT_EQ(E_NEGATIVE_ARRAY_SIZE_EXCEPTION, CAtomicIntegerArray::New(-1,
            IID_IAtomicIntegerArray, (IInterface**)&refused));
    EXPECT_TRUE(nullptr == refused.Get());
}

/**
 * What is asked of a place that is not in the row is refused, the way java
 * raises IndexOutOfBoundsException: one place too far, and one before the
 * first, both by every call there is.
 */
TEST(AtomicIntegerArrayTest, WhatIsAskedOfAPlaceThatIsNotInTheRowIsRefused)
{
    AutoPtr<IAtomicIntegerArray> row = NewRow(2);
    ASSERT_TRUE(nullptr != row.Get());

    const Integer ASKED[] = { -1, 2 };
    for (Integer a = 0; a < 2; a++) {
        Integer i = ASKED[a];

        Integer value = -1;
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, row->Get(i, value));
        EXPECT_EQ(-1, value) << "nothing was written into it";
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, row->Set(i, 1));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, row->GetAndSet(i, 1, value));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                row->GetAndIncrement(i, value));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                row->GetAndDecrement(i, value));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, row->GetAndAdd(i, 1, value));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                row->IncrementAndGet(i, value));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                row->DecrementAndGet(i, value));
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION, row->AddAndGet(i, 1, value));

        Boolean succeeded = true;
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                row->CompareAndSet(i, 0, 1, &succeeded));
        EXPECT_FALSE(succeeded);
        EXPECT_EQ(E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
                row->WeakCompareAndSet(i, 0, 1, &succeeded));
        EXPECT_FALSE(succeeded);

        // Nothing that was refused changed what is in it.
        Integer still = -1;
        EXPECT_EQ(NOERROR, row->Get(0, still));
        EXPECT_EQ(0, still);
        EXPECT_EQ(NOERROR, row->Get(1, still));
        EXPECT_EQ(0, still);
    }
}

/**
 * What is put in a place is what comes out of that place and of no other: the
 * places are their own.
 */
TEST(AtomicIntegerArrayTest, WhatIsPutInAPlaceIsWhatComesOutOfIt)
{
    AutoPtr<IAtomicIntegerArray> row = NewRow(3);
    ASSERT_TRUE(nullptr != row.Get());

    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, row->Set(i, (i + 1) * 10));
    }

    Integer value = -1;
    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, row->Get(i, value));
        EXPECT_EQ((i + 1) * 10, value);
    }

    // Setting one place leaves the others where they were.
    EXPECT_EQ(NOERROR, row->Set(1, 999));
    EXPECT_EQ(NOERROR, row->Get(0, value));
    EXPECT_EQ(10, value);
    EXPECT_EQ(NOERROR, row->Get(2, value));
    EXPECT_EQ(30, value);
}

/**
 * What the calls that add answer: those that answer and then add hand back what
 * was there before, and those that add and answer hand back what is there
 * afterwards. That and nothing else is what tells them apart.
 */
TEST(AtomicIntegerArrayTest, WhatTheCallsThatAddAnswer)
{
    AutoPtr<IAtomicIntegerArray> row = NewRow(2);
    ASSERT_TRUE(nullptr != row.Get());

    Integer value = -1;
    EXPECT_EQ(NOERROR, row->GetAndAdd(0, 5, value));
    EXPECT_EQ(0, value) << "what was there before";
    EXPECT_EQ(NOERROR, row->Get(0, value));
    EXPECT_EQ(5, value);

    EXPECT_EQ(NOERROR, row->AddAndGet(0, 5, value));
    EXPECT_EQ(10, value) << "what is there afterwards";

    EXPECT_EQ(NOERROR, row->GetAndIncrement(0, value));
    EXPECT_EQ(10, value);
    EXPECT_EQ(NOERROR, row->Get(0, value));
    EXPECT_EQ(11, value);

    EXPECT_EQ(NOERROR, row->IncrementAndGet(0, value));
    EXPECT_EQ(12, value);

    EXPECT_EQ(NOERROR, row->GetAndDecrement(0, value));
    EXPECT_EQ(12, value);
    EXPECT_EQ(NOERROR, row->DecrementAndGet(0, value));
    EXPECT_EQ(10, value);

    // And one that makes it be a number hands back what was there before.
    EXPECT_EQ(NOERROR, row->GetAndSet(0, 77, value));
    EXPECT_EQ(10, value);
    EXPECT_EQ(NOERROR, row->Get(0, value));
    EXPECT_EQ(77, value);
}

/**
 * CompareAndSet makes the place be the new number only when it is what it was
 * expected to be at that moment, and says whether it did.
 */
TEST(AtomicIntegerArrayTest, CompareAndSetOnlyWhenItIsWhatItIsExpectedToBe)
{
    AutoPtr<IAtomicIntegerArray> row = NewRow(1);
    ASSERT_TRUE(nullptr != row.Get());

    EXPECT_EQ(NOERROR, row->Set(0, 5));

    Boolean succeeded = false;
    EXPECT_EQ(NOERROR, row->CompareAndSet(0, 5, 6, &succeeded));
    EXPECT_TRUE(succeeded);
    Integer value = -1;
    EXPECT_EQ(NOERROR, row->Get(0, value));
    EXPECT_EQ(6, value);

    succeeded = true;
    EXPECT_EQ(NOERROR, row->CompareAndSet(0, 5, 7, &succeeded));
    EXPECT_FALSE(succeeded);
    EXPECT_EQ(NOERROR, row->Get(0, value));
    EXPECT_EQ(6, value) << "nothing was made to be 7";

    // WeakCompareAndSet answers the same question.
    succeeded = false;
    EXPECT_EQ(NOERROR, row->WeakCompareAndSet(0, 6, 8, &succeeded));
    EXPECT_TRUE(succeeded);
    EXPECT_EQ(NOERROR, row->Get(0, value));
    EXPECT_EQ(8, value);

    // Not being told whether it did is allowed: nothing is written through
    // what was not given.
    EXPECT_EQ(NOERROR, row->CompareAndSet(0, 8, 9));
    EXPECT_EQ(NOERROR, row->Get(0, value));
    EXPECT_EQ(9, value);
}

/**
 * One made from a row of numbers holds what that row held, and holds a copy of
 * it: what happens to the row it was made from afterwards is nothing to it.
 */
TEST(AtomicIntegerArrayTest, OneMadeFromARowOfNumbers)
{
    Array<Integer> values;
    values.Alloc(3);
    ASSERT_TRUE(3 == values.GetLength());
    for (Integer i = 0; i < 3; i++) {
        values.Set(i, (i + 1) * 3);
    }

    AutoPtr<IAtomicIntegerArray> row;
    CAtomicIntegerArray::New(values, IID_IAtomicIntegerArray,
            (IInterface**)&row);
    ASSERT_TRUE(nullptr != row.Get());

    Integer length = -1;
    EXPECT_EQ(NOERROR, row->GetLength(length));
    EXPECT_EQ(3, length);

    Integer value = -1;
    for (Integer i = 0; i < 3; i++) {
        EXPECT_EQ(NOERROR, row->Get(i, value));
        EXPECT_EQ((i + 1) * 3, value);
    }

    // What it was made from is its own: changing it changes nothing here.
    values.Set(0, 1000);
    EXPECT_EQ(NOERROR, row->Get(0, value));
    EXPECT_EQ(3, value);
}

/**
 * Several threads adding to the same place at once lose no count: a place is
 * changed by one call that cannot be broken in the middle, which is the whole
 * of what the row is for. Reading, adding and writing back instead would lose
 * counts here and is what this case is watching for.
 */
TEST(AtomicIntegerArrayTest, SeveralThreadsAtOnceLoseNoCount)
{
    const Integer THREADS = 8;
    const Integer TIMES = 5000;
    const Integer PLACES = 4;

    AutoPtr<IAtomicIntegerArray> row = NewRow(PLACES);
    ASSERT_TRUE(nullptr != row.Get());

    class Adder
        : public Thread
    {
    public:
        Adder(
            /* [in] */ IAtomicIntegerArray* row,
            /* [in] */ Integer places,
            /* [in] */ Integer times)
            : mRow(row)
            , mPlaces(places)
            , mTimes(times)
        {}

        ECode Run() override
        {
            for (Integer t = 0; t < mTimes; t++) {
                for (Integer p = 0; p < mPlaces; p++) {
                    Integer value;
                    ECode ec = mRow->AddAndGet(p, 1, value);
                    if (NOERROR != ec) {
                        return ec;
                    }
                }
            }
            return NOERROR;
        }

    private:
        IAtomicIntegerArray* mRow;
        Integer mPlaces;
        Integer mTimes;
    };

    std::vector<AutoPtr<Thread>> threads;
    for (Integer t = 0; t < THREADS; t++) {
        AutoPtr<Adder> adder = new Adder(row, PLACES, TIMES);
        adder->Constructor();
        threads.push_back((Thread*)adder.Get());
        ASSERT_EQ(NOERROR, adder->Start());
    }
    for (AutoPtr<Thread>& one : threads) {
        ASSERT_EQ(NOERROR, one->Join(60000));
    }

    for (Integer p = 0; p < PLACES; p++) {
        Integer value = -1;
        EXPECT_EQ(NOERROR, row->Get(p, value));
        EXPECT_EQ(THREADS * TIMES, value) << "place " << p;
    }
}


//--------------------------------------------------------------------------
// What java.util.concurrent.atomic.AtomicIntegerArray answers to all of these, and the
// same questions asked of this one. Nothing here waits for anything, so what
// is answered does not depend on when it is asked.
//
// The first step makes the row:
//
//   n:K     a row of K places, every one of them holding nothing
//   r:a,b,c one made out of that row of numbers
//
// The steps that can be asked of it:
//
//   ln      GetLength()        g:i        Get(i)
//   s:i=v   Set(i, v)          gas:i=v    GetAndSet(i, v)
//   cas:i=e=v    CompareAndSet(i, expected, update)
//   wcas:i=e=v   WeakCompareAndSet(i, expected, update)
////   gai:i   GetAndIncrement(i)       gad:i   GetAndDecrement(i)
//   iag:i   IncrementAndGet(i)       dag:i   DecrementAndGet(i)
//   gaa:i=d GetAndAdd(i, d)          aag:i=d AddAndGet(i, d)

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

/** MAX, MIN and the two next to them, otherwise the number itself. */
static Integer NumberIn(
    /* [in] */ const String& text)
{
    if (text.Equals("MAX")) {
        return (Integer)2147483647;
    }
    if (text.Equals("MIN")) {
        return (Integer)(-2147483647 - 1);
    }
    if (text.Equals("MAX-1")) {
        return (Integer)2147483647 - 1;
    }
    if (text.Equals("MIN+1")) {
        return (Integer)(-2147483647 - 1) + 1;
    }
    return (Integer)strtoll(text.string(), nullptr, 10);
}

static void AppendNumber(
    /* [in] */ String& out,
    /* [in] */ Integer number)
{
    out += String::Format("%d", number) + String(",");
}

/** What a row of numbers is made from: r:a,b,c, and r: is a row of none. */
static Array<Integer> RowIn(
    /* [in] */ const String& text)
{
    Array<Integer> from;
    from.Alloc(HowManyPlaces(text));
    Integer at = 0;
    Integer start = 0;
    while (at < from.GetLength()) {
        Integer comma = text.IndexOf(",", start);
        if (comma < 0) {
            comma = text.GetLength();
        }
        from.Set(at, NumberIn(text.Substring(start, comma)));
        at++;
        start = comma + 1;
    }
    return from;
}

/** Asks the row everything the line asks, and answers the way java did. */
static String AskOfARow(
    /* [in] */ const char* line)
{
    String out;
    AutoPtr<IAtomicIntegerArray> row;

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
            AutoPtr<IAtomicIntegerArray> made;
            ECode ec = CAtomicIntegerArray::New(PlaceIn(step.Substring(2,
                    step.GetLength())), IID_IAtomicIntegerArray, (IInterface**)&made);
            AppendNothing(out, ec);
            if (SUCCEEDED(ec)) {
                row = made;
            }
            continue;
        }
        if (step.StartsWith("r:")) {
            Array<Integer> values = RowIn(step.Substring(2, step.GetLength()));
            AutoPtr<IAtomicIntegerArray> made;
            ECode ec = CAtomicIntegerArray::New(values, IID_IAtomicIntegerArray, (IInterface**)&made);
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
        Integer value = 0;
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
            ec = row->GetAndSet(PlaceIn(place), NumberIn(other), value);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendNumber(out, value);
            }
        }
        else if (step.StartsWith("gaa:")) {
            Split(step, 4, place, other);
            ec = row->GetAndAdd(PlaceIn(place), NumberIn(other), value);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendNumber(out, value);
            }
        }
        else if (step.StartsWith("aag:")) {
            Split(step, 4, place, other);
            ec = row->AddAndGet(PlaceIn(place), NumberIn(other), value);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendNumber(out, value);
            }
        }
        else if (step.StartsWith("cas:") || step.StartsWith("wcas:")) {
            Integer cut = step.IndexOf(":");
            String tail = step.Substring(cut + 1, step.GetLength());
            Integer first = tail.IndexOf("=");
            Integer second = tail.IndexOf("=", first + 1);
            Integer expect = NumberIn(tail.Substring(first + 1, second));
            Integer update = NumberIn(tail.Substring(second + 1,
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
        else if (step.StartsWith("gai:") || step.StartsWith("gad:")
                || step.StartsWith("iag:") || step.StartsWith("dag:")) {
            Integer at = PlaceIn(step.Substring(4, step.GetLength()));
            if (step.StartsWith("gai:")) {
                ec = row->GetAndIncrement(at, value);
            }
            else if (step.StartsWith("gad:")) {
                ec = row->GetAndDecrement(at, value);
            }
            else if (step.StartsWith("iag:")) {
                ec = row->IncrementAndGet(at, value);
            }
            else {
                ec = row->DecrementAndGet(at, value);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendNumber(out, value);
            }
        }
        else if (step.StartsWith("g:")) {
            ec = row->Get(PlaceIn(step.Substring(2, step.GetLength())), value);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendNumber(out, value);
            }
        }
        else if (step.StartsWith("s:")) {
            Split(step, 2, place, other);
            AppendNothing(out, row->Set(PlaceIn(place), NumberIn(other)));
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
    { "n:3", "-," },
    { "n:3;ln;g:0;g:1;g:2", "-,3,0,0,0," },
    { "n:1;ln;g:0", "-,1,0," },
    { "n:0;ln;g:0;s:0=1;gas:0=1;cas:0=0=1;gai:0;aag:0=1", "-,0,!IndexOutOfBoundsException,!IndexOutOfBoundsException,!IndexOutOfBoundsException,!IndexOutOfBoundsException,!IndexOutOfBoundsException,!IndexOutOfBoundsException," },
    { "n:-1", "!NegativeArraySizeException," },
    { "n:2;s:0=11;s:1=22;g:-1;g:2;g:3", "-,-,-,!IndexOutOfBoundsException,!IndexOutOfBoundsException,!IndexOutOfBoundsException," },
    { "n:2;s:0=11;s:1=22;s:-1=99;g:1", "-,-,-,!IndexOutOfBoundsException,22," },
    { "n:2;s:0=11;s:1=22;gas:2=99;g:1", "-,-,-,!IndexOutOfBoundsException,22," },
    { "n:2;s:0=11;s:1=22;cas:2=22=99;g:1", "-,-,-,!IndexOutOfBoundsException,22," },
    { "n:2;s:0=11;s:1=22;gai:2;g:1", "-,-,-,!IndexOutOfBoundsException,22," },
    { "n:2;s:0=11;s:1=22;aag:-1=1;g:1", "-,-,-,!IndexOutOfBoundsException,22," },
    { "n:2;s:0=7;g:0;g:1", "-,-,7,0," },
    { "n:2;s:1=-7;g:1;g:0", "-,-,-7,0," },
    { "n:2;s:0=7;s:0=8;g:0", "-,-,-,8," },
    { "n:2;gas:0=7;g:0;gas:0=8;g:0", "-,0,7,7,8," },
    { "n:2;s:0=MAX;g:0;s:0=MIN;g:0", "-,-,2147483647,-,-2147483648," },
    { "n:2;gai:0;g:0;gai:0;g:0", "-,0,1,1,2," },
    { "n:2;iag:0;g:0;iag:0;g:0", "-,1,1,2,2," },
    { "n:2;gad:0;g:0;gad:0;g:0", "-,0,-1,-1,-2," },
    { "n:2;dag:0;g:0;dag:0;g:0", "-,-1,-1,-2,-2," },
    { "n:2;gaa:0=5;g:0;gaa:0=-5;g:0", "-,0,5,5,0," },
    { "n:2;aag:0=5;g:0;aag:0=-5;g:0", "-,5,5,0,0," },
    { "n:2;gaa:0=0;g:0;aag:0=0;g:0", "-,0,0,0,0," },
    { "n:1;s:0=MAX;gai:0;g:0", "-,-,2147483647,-2147483648," },
    { "n:1;s:0=MAX;iag:0;g:0", "-,-,-2147483648,-2147483648," },
    { "n:1;s:0=MIN;gad:0;g:0", "-,-,-2147483648,2147483647," },
    { "n:1;s:0=MIN;dag:0;g:0", "-,-,2147483647,2147483647," },
    { "n:1;s:0=MAX;gaa:0=1;g:0", "-,-,2147483647,-2147483648," },
    { "n:1;s:0=MAX;aag:0=1;g:0", "-,-,-2147483648,-2147483648," },
    { "n:1;s:0=MIN;gaa:0=-1;g:0", "-,-,-2147483648,2147483647," },
    { "n:1;s:0=MIN;aag:0=-1;g:0", "-,-,2147483647,2147483647," },
    { "n:1;s:0=MAX;gaa:0=MIN;g:0", "-,-,2147483647,-1," },
    { "n:1;s:0=MAX-1;aag:0=1;g:0", "-,-,2147483647,2147483647," },
    { "n:1;s:0=MIN+1;dag:0;g:0", "-,-,-2147483648,-2147483648," },
    { "n:2;s:0=7;cas:0=7=8;g:0", "-,-,true,8," },
    { "n:2;s:0=7;cas:0=8=9;g:0", "-,-,false,7," },
    { "n:2;s:0=7;cas:0=7=7;g:0", "-,-,true,7," },
    { "n:2;cas:0=0=5;g:0", "-,true,5," },
    { "n:2;cas:0=5=6;g:0", "-,false,0," },
    { "n:2;s:0=7;wcas:0=7=8;g:0", "-,-,true,8," },
    { "n:2;s:0=7;wcas:0=8=9;g:0", "-,-,false,7," },
    { "n:1;s:0=MAX;cas:0=MAX=MIN;g:0", "-,-,true,-2147483648," },
    { "r:1,2,3;ln;g:0;g:1;g:2", "-,3,1,2,3," },
    { "r:;ln;g:0", "-,0,!IndexOutOfBoundsException," },
    { "r:7;ln;g:0;s:0=8;g:0", "-,1,7,-,8," },
    { "r:1,2,3;s:1=9;g:1;gai:2;g:2", "-,-,9,3,4," },
};

/**
 * Every line of the table above, asked of this row in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.atomic.AtomicIntegerArray itself, so a line that
 * disagrees is a place where this row and that one part company.
 */
TEST(AtomicIntegerArrayTest, WhatJavaAnswersToEachOfThese)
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
 * What java writes of it.
 *
 * java's AtomicIntegerArray overrides toString with Arrays.toString, so what
 * comes out is "[1, 2, 3]" and "[]" for a row with no places in it - not the
 * object's own address, which is what came out before.
 *------------------------------------------------------------------------*/
TEST(AtomicIntegerArrayTest, WhatJavaWritesOfIt)
{
    AutoPtr<IAtomicIntegerArray> none = NewRow(0);
    ASSERT_TRUE(nullptr != none.Get());
    AutoPtr<IObject> noneObject = IObject::Probe(none.Get());
    ASSERT_TRUE(nullptr != noneObject.Get());
    String text;
    EXPECT_EQ(NOERROR, noneObject->ToString(text));
    EXPECT_STREQ("[]", text.string());

    AutoPtr<IAtomicIntegerArray> row = NewRow(3);
    ASSERT_TRUE(nullptr != row.Get());
    Integer values[] = { 1, 2, 3 };
    for (Integer i = 0;  i < 3;  i++) {
        EXPECT_EQ(NOERROR, row->Set(i, values[i]));
    }
    AutoPtr<IObject> object = IObject::Probe(row.Get());
    ASSERT_TRUE(nullptr != object.Get());
    text = String("");
    EXPECT_EQ(NOERROR, object->ToString(text));
    EXPECT_STREQ("[1, 2, 3]", text.string());

    /* The ends of the type are written out in full, signs and all. */
    EXPECT_EQ(NOERROR, row->Set(0, 0));
    EXPECT_EQ(NOERROR, row->Set(1, -1));
    EXPECT_EQ(NOERROR, row->Set(2, (Integer)0x80000000));
    text = String("");
    EXPECT_EQ(NOERROR, object->ToString(text));
    EXPECT_STREQ("[0, -1, -2147483648]", text.string());
}
