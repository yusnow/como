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
 * What is asked of a list and a set that are walked far more often than they
 * are changed: CCopyOnWriteArrayList and CCopyOnWriteArraySet, the
 * counterparts of java.util.concurrent.CopyOnWriteArrayList and
 * CopyOnWriteArraySet.
 *
 * What is asked here is mostly about the one thing they are made for: that a
 * walk over them is a walk over what they held when the walk was asked for,
 * and is not disturbed by what is put in or taken out while it goes on.
 */
#include <como/core/Runnable.h>
#include <como/core/Thread.h>
#include "como.core.CInteger.h"
#include "como.core.IRunnable.h"
#include "como.core.IInteger.h"
#include "como.util.CArrayList.h"
#include "como.util.ICollection.h"
#include "como.util.IIterator.h"
#include "como.util.IList.h"
#include "como.util.concurrent.CCopyOnWriteArrayList.h"
#include "como.util.concurrent.CCopyOnWriteArraySet.h"
#include "como.util.concurrent.ICopyOnWriteArrayList.h"
#include "como.util.concurrent.ICopyOnWriteArraySet.h"
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>

using namespace como;
using como::core::CInteger;
using como::core::IID_IRunnable;
using como::core::IRunnable;
using como::core::Runnable;
using como::core::IID_IInteger;
using como::core::IID_IThread;
using como::core::IInteger;
using como::core::Thread;
using como::util::CArrayList;
using como::util::ICollection;
using como::util::IIterator;
using como::util::IID_IList;
using como::util::IList;
using como::util::concurrent::CCopyOnWriteArrayList;
using como::util::concurrent::CCopyOnWriteArraySet;
using como::util::concurrent::ICopyOnWriteArrayList;
using como::util::concurrent::ICopyOnWriteArraySet;
using como::util::concurrent::IID_ICopyOnWriteArrayList;
using como::util::concurrent::IID_ICopyOnWriteArraySet;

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

static AutoPtr<IList> NewListOf(
    /* [in] */ Integer from,
    /* [in] */ Integer to)
{
    AutoPtr<IList> list;
    CArrayList::New(IID_IList, (IInterface**)&list);
    for (Integer i = from; i <= to; i++) {
        list->Add(NewNumber(i));
    }
    return list;
}

/**
 * A thing that is counted when it is let go of, which is how this test asks
 * whether what was put in a list is given back: the list holds what is in it,
 * and what it holds is nobody's but its own to give back.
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
 * A thread that puts the same numbers in over and over, so that what is in
 * the list at the end can be told: each number that was put in has to be
 * there, and nothing else.
 */
class Putter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < sTimes; i++) {
            sList->Add(NewNumber(i));
        }
        return NOERROR;
    }

    /**
     * Held, not merely pointed at: this one outlives every test that uses it,
     * and a test that forgets to point it at its own list would otherwise
     * leave a thread adding numbers to a list that has already been let go of.
     */
    static AutoPtr<ICopyOnWriteArrayList> sList;
    static Integer sTimes;
};

AutoPtr<ICopyOnWriteArrayList> Putter::sList;
Integer Putter::sTimes = 0;

COMO_INTERFACE_IMPL_1(Putter, Thread, IThread);

/**
 * A thread that walks the list over and over while others change it: what it
 * sees has to be a whole list, never one that is being changed under it.
 */
class Walker
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        Integer rounds = 0;
        while (rounds < sRounds) {
            AutoPtr<IIterator> it;
            if (FAILED(sList->GetIterator(it)) || nullptr == it) {
                sBroken++;
                return NOERROR;
            }
            Integer seen = 0;
            Boolean has = false;
            while (SUCCEEDED(it->HasNext(has)) && has) {
                AutoPtr<IInterface> thing;
                if (FAILED(it->Next(thing)) || nullptr == thing.Get()) {
                    sBroken++;
                    return NOERROR;
                }
                seen++;
            }
            if (0 == seen && !sEmptyAllowed) {
                sBroken++;
                return NOERROR;
            }
            sWalks++;
            rounds++;
        }
        return NOERROR;
    }

    static AutoPtr<ICopyOnWriteArrayList> sList;
    static Integer sRounds;
    static Boolean sEmptyAllowed;
    static std::atomic<Integer> sWalks;
    static std::atomic<Integer> sBroken;
};

AutoPtr<ICopyOnWriteArrayList> Walker::sList;
Integer Walker::sRounds = 0;
Boolean Walker::sEmptyAllowed = false;
std::atomic<Integer> Walker::sWalks(0);
std::atomic<Integer> Walker::sBroken(0);

COMO_INTERFACE_IMPL_1(Walker, Thread, IThread);

//-------------------------------------------------------------------------

TEST(CopyOnWriteTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<ICopyOnWriteArrayList> list;
    ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
            IID_ICopyOnWriteArrayList, (IInterface**)&list));
    ASSERT_NE(nullptr, list.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, list->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // Or made holding everything in what it was given.
    AutoPtr<ICopyOnWriteArrayList> three;
    ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
            ICollection::Probe(NewListOf(1, 3)),
            IID_ICopyOnWriteArrayList, (IInterface**)&three));
    EXPECT_EQ(NOERROR, three->GetSize(size));
    EXPECT_EQ(3, size);
    AutoPtr<IInterface> at;
    EXPECT_EQ(NOERROR, three->Get(0, at));
    EXPECT_EQ(1, NumberOf(at));

    // Nothing is refused at the making.
    AutoPtr<ICopyOnWriteArrayList> notMade;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            CCopyOnWriteArrayList::New(nullptr,
                    IID_ICopyOnWriteArrayList, (IInterface**)&notMade));
}

TEST(CopyOnWriteTest, WhatGoesInComesOutInThatOrder)
{
    AutoPtr<ICopyOnWriteArrayList> list;
    ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
            IID_ICopyOnWriteArrayList, (IInterface**)&list));

    for (Integer i = 0; i < 5; i++) {
        EXPECT_EQ(NOERROR, list->Add(NewNumber(i)));
    }
    // And one at a place of its own, which moves what was there along.
    EXPECT_EQ(NOERROR, list->Add(0, NewNumber(99)));

    Integer size = 0;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(6, size);

    AutoPtr<IInterface> at;
    EXPECT_EQ(NOERROR, list->Get(0, at));
    EXPECT_EQ(99, NumberOf(at));
    for (Integer i = 1; i < 6; i++) {
        EXPECT_EQ(NOERROR, list->Get(i, at));
        EXPECT_EQ(i - 1, NumberOf(at));
    }

    // A place that is not in the list is refused.
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->Get(6, at));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->Add(7, NewNumber(0)));

    // Making a place hold something answers what was there.
    AutoPtr<IInterface> was;
    EXPECT_EQ(NOERROR, list->Set(0, NewNumber(7), was));
    EXPECT_EQ(99, NumberOf(was));
    EXPECT_EQ(NOERROR, list->Get(0, at));
    EXPECT_EQ(7, NumberOf(at));
}

TEST(CopyOnWriteTest, AThingIsAskedForByItsPlaceAndByWhatItIs)
{
    AutoPtr<ICopyOnWriteArrayList> list;
    ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
            IID_ICopyOnWriteArrayList, (IInterface**)&list));

    AutoPtr<IInterface> one = NewNumber(1);
    EXPECT_EQ(NOERROR, list->Add(one));
    EXPECT_EQ(NOERROR, list->Add(NewNumber(2)));
    EXPECT_EQ(NOERROR, list->Add(one));

    Integer at = -1;
    EXPECT_EQ(NOERROR, list->IndexOf(one, at));
    EXPECT_EQ(0, at);
    EXPECT_EQ(NOERROR, list->LastIndexOf(one, at));
    EXPECT_EQ(2, at);

    Boolean there = false;
    EXPECT_EQ(NOERROR, list->Contains(one, there));
    EXPECT_TRUE(there);
    EXPECT_EQ(NOERROR, list->Contains(NewNumber(9), there));
    EXPECT_FALSE(there);

    // Not in it: -1 is answered, not an error.
    EXPECT_EQ(NOERROR, list->IndexOf(NewNumber(9), at));
    EXPECT_EQ(-1, at);
}

TEST(CopyOnWriteTest, TakingOutAndTakingAway)
{
    AutoPtr<ICopyOnWriteArrayList> list;
    ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
            ICollection::Probe(NewListOf(1, 5)),
            IID_ICopyOnWriteArrayList, (IInterface**)&list));

    Boolean changed = false;
    EXPECT_EQ(NOERROR, list->Remove(NewNumber(3), &changed));
    EXPECT_TRUE(changed);

    Integer size = 0;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(4, size);

    // Not in it: nothing is taken out, and that is not a failure.
    EXPECT_EQ(NOERROR, list->Remove(NewNumber(3), &changed));
    EXPECT_FALSE(changed);
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(4, size);

    AutoPtr<IInterface> was;
    EXPECT_EQ(NOERROR, list->RemoveAt(0, was));
    EXPECT_EQ(1, NumberOf(was));
    EXPECT_EQ(como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION,
            list->RemoveAt(100, was));

    // What is in another collection can be taken out, or all but it.
    EXPECT_EQ(NOERROR, list->RemoveAll(
            ICollection::Probe(NewListOf(4, 5)), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(1, size);

    // Keeping what is in another collection takes away everything else.
    EXPECT_EQ(NOERROR, list->RetainAll(
            ICollection::Probe(NewListOf(2, 3)), &changed));
    EXPECT_FALSE(changed) << "the 2 that was left is one of them";
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(1, size);

    EXPECT_EQ(NOERROR, list->RetainAll(
            ICollection::Probe(NewListOf(7, 8)), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(0, size);

    EXPECT_EQ(NOERROR, list->Clear());
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(0, size);
}

TEST(CopyOnWriteTest, AWalkSeesWhatWasThereWhenItWasAskedFor)
{
    AutoPtr<ICopyOnWriteArrayList> list;
    ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
            ICollection::Probe(NewListOf(1, 3)),
            IID_ICopyOnWriteArrayList, (IInterface**)&list));

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, list->GetIterator(it));
    ASSERT_NE(nullptr, it.Get());

    // Changed after the walk was asked for: the walk does not see it.
    EXPECT_EQ(NOERROR, list->Add(NewNumber(4)));
    EXPECT_EQ(NOERROR, list->Remove(NewNumber(1)));

    Integer seen[8];
    Integer howMany = 0;
    Boolean has = false;
    while (SUCCEEDED(it->HasNext(has)) && has && howMany < 8) {
        AutoPtr<IInterface> thing;
        ASSERT_EQ(NOERROR, it->Next(thing));
        seen[howMany] = NumberOf(thing);
        howMany++;
    }
    ASSERT_EQ(3, howMany);
    EXPECT_EQ(1, seen[0]);
    EXPECT_EQ(2, seen[1]);
    EXPECT_EQ(3, seen[2]);

    // There is nothing more to answer, and that is refused.
    AutoPtr<IInterface> none;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, it->Next(none));

    // What the walk cannot do is change the list: it walks a copy.
    EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, it->Remove());
}

TEST(CopyOnWriteTest, ManyThreadsChangingItAtOnceLoseNothing)
{
    AutoPtr<ICopyOnWriteArrayList> list;
    ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
            IID_ICopyOnWriteArrayList, (IInterface**)&list));

    const Integer THREADS = 8;
    const Integer TIMES = 100;

    Putter::sList = list;
    Putter::sTimes = TIMES;

    AutoPtr<Putter> putters[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        putters[i] = new Putter();
        putters[i]->Constructor();
        ASSERT_EQ(NOERROR, putters[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        putters[i]->Join(30000);
    }

    Integer size = 0;
    EXPECT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(THREADS * TIMES, size);
}

TEST(CopyOnWriteTest, WalkingItWhileOthersChangeItIsNeverDisturbed)
{
    AutoPtr<ICopyOnWriteArrayList> list;
    ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
            IID_ICopyOnWriteArrayList, (IInterface**)&list));
    EXPECT_EQ(NOERROR, list->Add(NewNumber(0)));

    Walker::sList = list;
    Walker::sRounds = 200;
    Walker::sEmptyAllowed = true;
    Walker::sWalks = 0;
    Walker::sBroken = 0;

    /**
     * The putters change this list too: leaving them pointed at the list of
     * the test before is changing one nobody is looking at any more, and that
     * one has been let go of by the time they run.
     */
    Putter::sList = list;
    Putter::sTimes = 200;

    const Integer THREADS = 4;
    AutoPtr<Walker> walkers[THREADS];
    AutoPtr<Putter> putters[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        walkers[i] = new Walker();
        walkers[i]->Constructor();
        walkers[i]->Start();

        putters[i] = new Putter();
        putters[i]->Constructor();
        putters[i]->Start();
    }
    for (Integer i = 0; i < THREADS; i++) {
        walkers[i]->Join(30000);
        putters[i]->Join(30000);
    }

    EXPECT_GT(Walker::sWalks.load(), 0);
    EXPECT_EQ(0, Walker::sBroken.load())
            << "a walk is never asked about a change half made";
}

TEST(CopyOnWriteTest, ASetHoldsEachThingOnce)
{
    AutoPtr<ICopyOnWriteArraySet> set;
    ASSERT_EQ(NOERROR, CCopyOnWriteArraySet::New(
            IID_ICopyOnWriteArraySet, (IInterface**)&set));

    Integer size = -1;
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(0, size);

    Boolean added = false;
    AutoPtr<IInterface> one = NewNumber(1);
    EXPECT_EQ(NOERROR, set->Add(one, &added));
    EXPECT_TRUE(added);

    // In it already: nothing is put in, and that is not a failure.
    EXPECT_EQ(NOERROR, set->Add(one, &added));
    EXPECT_FALSE(added);
    EXPECT_EQ(NOERROR, set->Add(NewNumber(1), &added));
    EXPECT_FALSE(added);

    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(1, size);

    Boolean there = false;
    EXPECT_EQ(NOERROR, set->Contains(one, there));
    EXPECT_TRUE(there);
    EXPECT_EQ(NOERROR, set->Contains(NewNumber(2), there));
    EXPECT_FALSE(there);

    // Everything in another collection that is not in it yet goes in once.
    EXPECT_EQ(NOERROR, set->AddAll(
            ICollection::Probe(NewListOf(1, 4)), &added));
    EXPECT_TRUE(added);
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(4, size);

    EXPECT_EQ(NOERROR, set->ContainsAll(
            ICollection::Probe(NewListOf(1, 4)), there));
    EXPECT_TRUE(there);

    Boolean changed = false;
    EXPECT_EQ(NOERROR, set->RemoveAll(
            ICollection::Probe(NewListOf(1, 2)), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(2, size) << "the 1 and the 2 are gone, the 3 and the 4 are not";

    EXPECT_EQ(NOERROR, set->RetainAll(
            ICollection::Probe(NewListOf(3, 9)), &changed));
    EXPECT_FALSE(changed) << "both of them are among 3 to 9";
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(2, size);

    EXPECT_EQ(NOERROR, set->RetainAll(
            ICollection::Probe(NewListOf(3, 3)), &changed));
    EXPECT_TRUE(changed);
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(1, size);

    AutoPtr<IIterator> it;
    ASSERT_EQ(NOERROR, set->GetIterator(it));
    Boolean has = false;
    Integer howMany = 0;
    while (SUCCEEDED(it->HasNext(has)) && has) {
        AutoPtr<IInterface> thing;
        ASSERT_EQ(NOERROR, it->Next(thing));
        howMany++;
    }
    EXPECT_EQ(1, howMany);

    EXPECT_EQ(NOERROR, set->Clear());
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(0, size);

    // Made holding everything in what it was given, once each.
    AutoPtr<ICopyOnWriteArraySet> made;
    ASSERT_EQ(NOERROR, CCopyOnWriteArraySet::New(
            ICollection::Probe(NewListOf(1, 3)),
            IID_ICopyOnWriteArraySet, (IInterface**)&made));
    EXPECT_EQ(NOERROR, made->GetSize(size));
    EXPECT_EQ(3, size);
}

TEST(CopyOnWriteTest, WhatWasPutInIsLetGoOfWhenTheListItselfIs)
{
    Counted::sGone = 0;
    {
        AutoPtr<ICopyOnWriteArrayList> list;
        ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
                IID_ICopyOnWriteArrayList, (IInterface**)&list));

        const Integer MANY = 100;
        for (Integer i = 0; i < MANY; i++) {
            ASSERT_EQ(NOERROR, list->Add(NewCounted()));
        }
        EXPECT_EQ(0, Counted::sGone.load())
                << "what is still in the list is still held";
    }
    // The list itself is let go of, and with it every hold it was keeping.
    EXPECT_EQ(100, Counted::sGone.load())
            << "a list that is let go of lets go of what was put in it";
}


//--------------------------------------------------------------------------
// What java.util.concurrent.CopyOnWriteArrayList answers to one thread that
// asks everything there is to ask, and the same questions asked of this list.
//
//   n   make one holding nothing    nc:V,V  make one holding those
//   nn  make one holding a collection that is nothing
//
// What goes in is V, a whole number. Nothing at all may go in as well, which is
// what "nothing" stands for in a step: this list holds things that are nothing,
// and two of those are the same as each other.
//
//   a:V Add(V)          ai:I:V Add(I, V)   af:V AddIfAbsent(V)
//   ac:V,V  AddAll(those)      aci:I:V,V  AddAll(I, those)
//   aa:V,V  AddAllAbsent(those)           an/acn/afn ... with nothing at all
//   g:I Get(I)          s:I:V Set(I, V)   r:V Remove(V)     ri:I RemoveAt(I)
//   ra:V,V RemoveAll(those)    rt:V,V RetainAll(those)      cl Clear()
//   c:V Contains(V)     ca:V,V ContainsAll(those)
//   io:V IndexOf(V)     li:V LastIndexOf(V)   sz GetSize()  ie IsEmpty()
//   it  walk over it    ir  walk one step, then take it out by way of the walk
//   ik  ask for a walk and keep it          iw  walk over the one kept
//
// What is answered: the thing that came out is written down; ~ is what "there
// was nothing" looks like; true and false are themselves; - is what a call
// answers that gives nothing back; and !Name is what a refusal is called in
// java.
//--------------------------------------------------------------------------

/** The name java would have called it, so that the two tables read alike. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION) {
        return String("IndexOutOfBoundsException");
    }
    if (ec == E_UNSUPPORTED_OPERATION_EXCEPTION) {
        return String("UnsupportedOperationException");
    }
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("NoSuchElementException");
    }
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("IllegalArgumentException");
    }
    return String::Format("%d", ec);
}

static void AppendWhatCameOfIt(
    /* [in] */ String& out,
    /* [in] */ ECode ec)
{
    if (FAILED(ec)) {
        out += String("!") + NameOfWhatWentWrong(ec);
    }
    else {
        out += String("-");
    }
    out += String(",");
}

static void AppendWhatCameOfIt(
    /* [in] */ String& out,
    /* [in] */ Boolean b)
{
    out += (b ? String("true,") : String("false,"));
}

static void AppendHowMany(
    /* [in] */ String& out,
    /* [in] */ Integer n)
{
    out += String::Format("%d", n) + String(",");
}

/** What came out: the number it carries, or ~ when there was nothing at all. */
static void AppendWhatCameOut(
    /* [in] */ String& out,
    /* [in] */ IInterface* got)
{
    if (nullptr == got) {
        out += String("~,");
    }
    else {
        AppendHowMany(out, NumberOf(got));
    }
}

/** What the numbers of a step say, in the order they are written: V,V,... */
static AutoPtr<IList> NewListHolding(
    /* [in] */ const String& each)
{
    AutoPtr<IList> list;
    CArrayList::New(IID_IList, (IInterface**)&list);
    if (each.GetLength() == 0) {
        return list;
    }
    Integer at = 0;
    while (at <= each.GetLength()) {
        Integer comma = each.IndexOf(",", at);
        if (comma < 0) {
            comma = each.GetLength();
        }
        String one = each.Substring(at, comma);
        at = comma + 1;
        if (one.GetLength() == 0) {
            continue;
        }
        list->Add(NewNumber(atoi(one.string())));
    }
    return list;
}

/** The one number of a step, written after the only colon it has. */
static Integer NumberIn(
    /* [in] */ const String& step)
{
    return atoi(step.Substring(step.IndexOf(":") + 1,
            step.GetLength()).string());
}

/** What a walk over the whole list sees, in the order it is walked. */
static void AppendTheWholeOfIt(
    /* [in] */ String& out,
    /* [in] */ IIterator* walk)
{
    String said;
    Boolean next = false;
    while (SUCCEEDED(walk->HasNext(next)) && next) {
        AutoPtr<IInterface> e;
        if (FAILED(walk->Next(e))) {
            break;
        }
        if (said.GetLength() > 0) {
            said += String(" ");
        }
        said += (nullptr == e.Get()) ? String("~")
                : String::Format("%d", NumberOf(e));
    }
    out += (0 == said.GetLength()) ? String("~,") : said + String(",");
}

/** Asks the list everything the row asks, and answers the way java did. */
static String AskOfACopyOnWriteList(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<ICopyOnWriteArrayList> list;
    AutoPtr<IIterator> kept;

    String all(row);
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

        if (step.Equals("n")) {
            list = nullptr;
            ECode ec = CCopyOnWriteArrayList::New(IID_ICopyOnWriteArrayList,
                    (IInterface**)&list);
            kept = nullptr;
            AppendWhatCameOfIt(out, ec);
            continue;
        }
        else if (step.Equals("nn")) {
            list = nullptr;
            ECode ec = CCopyOnWriteArrayList::New(nullptr,
                    IID_ICopyOnWriteArrayList, (IInterface**)&list);
            kept = nullptr;
            AppendWhatCameOfIt(out, ec);
            continue;
        }
        else if (step.StartsWith("nc:")) {
            AutoPtr<IList> held = NewListHolding(step.Substring(3,
                    step.GetLength()));
            list = nullptr;
            ECode ec = CCopyOnWriteArrayList::New(ICollection::Probe(held.Get()),
                    IID_ICopyOnWriteArrayList, (IInterface**)&list);
            kept = nullptr;
            AppendWhatCameOfIt(out, ec);
            continue;
        }

        if (nullptr == list.Get()) {
            out += String("!NullPointerException,");
            continue;
        }

        if (step.Equals("sz")) {
            Integer size = -1;
            ECode ec = list->GetSize(size);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, size);
            }
        }
        else if (step.Equals("ie")) {
            Boolean empty = false;
            ECode ec = list->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, empty);
            }
        }

        // Putting in
        else if (step.StartsWith("a:")) {
            AppendWhatCameOfIt(out, list->Add(NewNumber(NumberIn(step))));
        }
        else if (step.Equals("an")) {
            AppendWhatCameOfIt(out, list->Add(nullptr));
        }
        else if (step.StartsWith("ai:")) {
            // The step carries the place and then the thing: I:V
            Integer colon = step.IndexOf(":") + 1;
            Integer at = atoi(step.Substring(colon,
                    step.IndexOf(":", colon)).string());
            Integer what = atoi(step.Substring(step.IndexOf(":", colon) + 1,
                    step.GetLength()).string());
            AppendWhatCameOfIt(out, list->Add(at, NewNumber(what)));
        }
        else if (step.StartsWith("af:")) {
            Boolean added = false;
            ECode ec = list->AddIfAbsent(NewNumber(NumberIn(step)), &added);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, added);
            }
        }
        else if (step.Equals("afn")) {
            Boolean added = false;
            ECode ec = list->AddIfAbsent(nullptr, &added);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, added);
            }
        }
        else if (step.StartsWith("ac:")) {
            Boolean changed = false;
            AutoPtr<IList> things = NewListHolding(step.Substring(3,
                    step.GetLength()));
            ECode ec = list->AddAll(ICollection::Probe(things.Get()), &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.Equals("acn")) {
            Boolean changed = false;
            ECode ec = list->AddAll(nullptr, &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.StartsWith("aci:")) {
            // The step carries the place and then the things: I:V,V
            Integer colon = step.IndexOf(":") + 1;
            Integer at = atoi(step.Substring(colon,
                    step.IndexOf(":", colon)).string());
            AutoPtr<IList> things = NewListHolding(step.Substring(
                    step.IndexOf(":", colon) + 1, step.GetLength()));
            Boolean changed = false;
            ECode ec = list->AddAll(at, ICollection::Probe(things.Get()),
                    &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.StartsWith("aa:")) {
            Integer added = -1;
            AutoPtr<IList> things = NewListHolding(step.Substring(3,
                    step.GetLength()));
            ECode ec = list->AddAllAbsent(ICollection::Probe(things.Get()),
                    &added);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, added);
            }
        }
        else if (step.Equals("aan")) {
            Integer added = -1;
            ECode ec = list->AddAllAbsent(nullptr, &added);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, added);
            }
        }

        // Changing what is there
        else if (step.StartsWith("s:")) {
            Integer colon = step.IndexOf(":") + 1;
            Integer at = atoi(step.Substring(colon,
                    step.IndexOf(":", colon)).string());
            Integer what = atoi(step.Substring(step.IndexOf(":", colon) + 1,
                    step.GetLength()).string());
            AutoPtr<IInterface> prev;
            ECode ec = list->Set(at, NewNumber(what), prev);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, prev);
            }
        }

        // Taking out
        else if (step.StartsWith("g:")) {
            AutoPtr<IInterface> got;
            ECode ec = list->Get(NumberIn(step), got);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, got);
            }
        }
        else if (step.StartsWith("ri:")) {
            AutoPtr<IInterface> prev;
            ECode ec = list->RemoveAt(NumberIn(step), prev);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, prev);
            }
        }
        else if (step.StartsWith("r:")) {
            Boolean gone = false;
            ECode ec = list->Remove(NewNumber(NumberIn(step)), &gone);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, gone);
            }
        }
        else if (step.Equals("rn")) {
            Boolean gone = false;
            ECode ec = list->Remove(nullptr, &gone);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, gone);
            }
        }
        else if (step.StartsWith("ra:")) {
            Boolean changed = false;
            AutoPtr<IList> things = NewListHolding(step.Substring(3,
                    step.GetLength()));
            ECode ec = list->RemoveAll(ICollection::Probe(things.Get()),
                    &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.Equals("ran")) {
            Boolean changed = false;
            AppendWhatCameOfIt(out, list->RemoveAll(nullptr, &changed));
        }
        else if (step.StartsWith("rt:")) {
            Boolean changed = false;
            AutoPtr<IList> things = NewListHolding(step.Substring(3,
                    step.GetLength()));
            ECode ec = list->RetainAll(ICollection::Probe(things.Get()),
                    &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.Equals("rtn")) {
            Boolean changed = false;
            AppendWhatCameOfIt(out, list->RetainAll(nullptr, &changed));
        }
        else if (step.Equals("cl")) {
            AppendWhatCameOfIt(out, list->Clear());
        }

        // Asking without changing anything
        else if (step.StartsWith("c:")) {
            Boolean there = false;
            ECode ec = list->Contains(NewNumber(NumberIn(step)), there);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, there);
            }
        }
        else if (step.Equals("cn")) {
            Boolean there = false;
            ECode ec = list->Contains(nullptr, there);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, there);
            }
        }
        else if (step.StartsWith("ca:")) {
            Boolean there = false;
            AutoPtr<IList> things = NewListHolding(step.Substring(3,
                    step.GetLength()));
            ECode ec = list->ContainsAll(ICollection::Probe(things.Get()),
                    there);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, there);
            }
        }
        else if (step.Equals("can")) {
            Boolean there = false;
            AppendWhatCameOfIt(out, list->ContainsAll(nullptr, there));
        }
        else if (step.StartsWith("io:")) {
            Integer at = -1;
            ECode ec = list->IndexOf(NewNumber(NumberIn(step)), at);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, at);
            }
        }
        else if (step.Equals("ion")) {
            Integer at = -1;
            ECode ec = list->IndexOf(nullptr, at);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, at);
            }
        }
        else if (step.StartsWith("li:")) {
            Integer at = -1;
            ECode ec = list->LastIndexOf(NewNumber(NumberIn(step)), at);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, at);
            }
        }
        else if (step.Equals("lin")) {
            Integer at = -1;
            ECode ec = list->LastIndexOf(nullptr, at);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, at);
            }
        }

        // A walk over it, and the walk that was kept
        else if (step.Equals("it")) {
            AutoPtr<IIterator> walk;
            ECode ec = list->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendTheWholeOfIt(out, walk);
            }
        }
        else if (step.Equals("ik")) {
            kept = nullptr;
            ECode ec = list->GetIterator(kept);
            AppendWhatCameOfIt(out, ec);
        }
        else if (step.Equals("iw")) {
            if (nullptr == kept.Get()) {
                out += String("!NullPointerException,");
            }
            else {
                AppendTheWholeOfIt(out, kept);
            }
        }
        else if (step.Equals("ir")) {
            // One step of the walk, then that one is taken out by way of the
            // walk itself - which this list refuses to do, the way java does.
            AutoPtr<IIterator> walk;
            ECode ec = list->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
                continue;
            }
            Boolean next = false;
            ec = walk->HasNext(next);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
                continue;
            }
            if (!next) {
                out += String("~,");
                continue;
            }
            AutoPtr<IInterface> one;
            ec = walk->Next(one);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
                continue;
            }
            // Taking it out is refused, and that is the whole of what the step
            // answers: the thing the walk had handed out is not written down.
            ec = walk->Remove();
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, one);
            }
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnsweredOfACopyOnWriteList
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnsweredOfACopyOnWriteList JAVA_ANSWERED_OF_A_COPY_ON_WRITE_LIST[] = {
    { "n;sz;ie;it", "-,0,true,~," },
    { "nc:1,2,3;sz;ie;it", "-,3,false,1 2 3," },
    { "nc:;sz;ie", "-,0,true," },
    { "nn;sz", "!NullPointerException,!NullPointerException," },
    { "n;g:0;s:0:1;ri:0;ir", "-,!IndexOutOfBoundsException,!IndexOutOfBoundsException,!IndexOutOfBoundsException,~," },
    { "n;c:1;io:1;li:1;r:1;sz", "-,false,-1,-1,false,0," },
    { "n;cn;ion;lin;rn", "-,false,-1,-1,false," },
    { "n;ca:;sz", "-,true,0," },
    { "n;ac:;sz", "-,false,0," },
    { "n;cl;sz;ie", "-,-,0,true," },
    { "n;a:1;sz;it;g:0", "-,-,1,1,1," },
    { "n;a:1;a:2;a:3;it;sz;g:1;g:2", "-,-,-,-,1 2 3,3,2,3," },
    { "n;ai:0:1;sz;it", "-,-,1,1," },
    { "n;a:1;ai:0:2;it", "-,-,-,2 1," },
    { "n;a:1;ai:1:2;it", "-,-,-,1 2," },
    { "n;a:1;ai:2:2;it", "-,-,!IndexOutOfBoundsException,1," },
    { "n;a:1;ai:-1:2;it", "-,-,!IndexOutOfBoundsException,1," },
    { "n;a:1;g:1;g:-1;s:1:9;it;g:1", "-,-,!IndexOutOfBoundsException,!IndexOutOfBoundsException,!IndexOutOfBoundsException,1,!IndexOutOfBoundsException," },
    { "n;a:1;s:0:9;it", "-,-,1,9," },
    { "n;a:1;s:-1:9;it", "-,-,!IndexOutOfBoundsException,1," },
    { "n;a:1;a:2;a:3;ri:1;it;sz", "-,-,-,-,2,1 3,2," },
    { "n;a:1;a:2;ri:0;it", "-,-,-,1,2," },
    { "n;a:1;a:2;ri:-1;it", "-,-,-,!IndexOutOfBoundsException,1 2," },
    { "n;a:1;a:2;ri:2;it", "-,-,-,!IndexOutOfBoundsException,1 2," },
    { "n;a:3;a:1;a:2;c:1;io:1;li:1;sz", "-,-,-,-,true,1,1,3," },
    { "n;a:1;a:1;io:1;li:1;it", "-,-,-,0,1,1 1," },
    { "n;a:1;a:2;c:9;io:9;li:9;sz", "-,-,-,false,-1,-1,2," },
    { "n;a:1;a:2;a:3;r:2;sz;it;r:2;sz", "-,-,-,-,true,2,1 3,false,2," },
    { "n;a:1;a:2;r:9;sz;it", "-,-,-,false,2,1 2," },
    { "n;an;sz;it;cn;ion;lin", "-,-,1,~,true,0,0," },
    { "n;an;a:1;it;cn;ion;rn;sz;it", "-,-,-,~ 1,true,0,true,1,1," },
    { "n;afn;sz;afn;sz;it", "-,true,1,false,1,~," },
    { "n;an;afn;sz;it", "-,-,false,1,~," },
    { "n;a:1;an;a:1;it;io:1;li:1", "-,-,-,-,1 ~ 1,0,2," },
    { "n;af:1;sz;af:1;sz;it", "-,true,1,false,1,1," },
    { "n;a:1;a:2;af:1;sz;af:3;sz;it", "-,-,-,false,2,true,3,1 2 3," },
    { "n;aa:1,2;sz;it", "-,2,2,1 2," },
    { "n;a:1;a:2;aa:2,3;sz;it", "-,-,-,1,3,1 2 3," },
    { "n;a:1;a:2;aa:1,2;sz;it", "-,-,-,0,2,1 2," },
    { "n;a:1;a:2;aa:;sz;it", "-,-,-,0,2,1 2," },
    { "n;a:1;a:2;aa:3,4;sz;it", "-,-,-,2,4,1 2 3 4," },
    { "n;ac:1,2;sz;it", "-,true,2,1 2," },
    { "n;a:1;a:2;ac:3,4;sz;it", "-,-,-,true,4,1 2 3 4," },
    { "n;ac:;sz", "-,false,0," },
    { "n;a:1;aci:0:2,3;it;sz", "-,-,true,2 3 1,3," },
    { "n;a:1;aci:1:2;it", "-,-,true,1 2," },
    { "n;a:1;aci:2:2;it", "-,-,!IndexOutOfBoundsException,1," },
    { "n;a:1;aci:-1:2;it", "-,-,!IndexOutOfBoundsException,1," },
    { "n;aci:0:;sz", "-,false,0," },
    { "n;aci:5:;sz", "-,!IndexOutOfBoundsException,0," },
    { "n;a:1;aci:5:2;it", "-,-,!IndexOutOfBoundsException,1," },
    { "n;a:1;a:2;a:3;ra:2;sz;it", "-,-,-,-,true,2,1 3," },
    { "n;a:1;a:2;a:3;ra:9;sz;it", "-,-,-,-,false,3,1 2 3," },
    { "n;a:1;a:2;ra:;sz;it", "-,-,-,false,2,1 2," },
    { "n;a:1;a:2;a:3;rt:2;sz;it", "-,-,-,-,true,1,2," },
    { "n;a:1;a:2;rt:1,2;sz;it", "-,-,-,false,2,1 2," },
    { "n;a:1;a:2;rt:;sz;it", "-,-,-,true,0,~," },
    { "n;a:1;a:2;ca:1,2;sz", "-,-,-,true,2," },
    { "n;a:1;a:2;ca:1,9;sz", "-,-,-,false,2," },
    { "n;a:1;a:2;ca:;sz", "-,-,-,true,2," },
    { "n;ca:1;sz", "-,false,0," },
    { "n;acn;sz", "-,!NullPointerException,0," },
    { "n;aan;sz", "-,!NullPointerException,0," },
    { "n;ran;sz", "-,!NullPointerException,0," },
    { "n;rtn;sz", "-,!NullPointerException,0," },
    { "n;can;sz", "-,!NullPointerException,0," },
    { "n;a:1;a:2;ik;a:3;cl;iw;it;sz", "-,-,-,-,-,-,1 2,~,0," },
    { "n;a:1;ik;s:0:9;iw;it", "-,-,-,1,1,9," },
    { "n;ik;a:1;a:2;iw;it", "-,-,-,-,~,1 2," },
    { "n;a:1;a:2;ik;ri:0;iw;it;sz", "-,-,-,-,1,1 2,2,1," },
    { "n;ir;sz", "-,~,0," },
    { "n;a:1;ir;sz;it", "-,-,!UnsupportedOperationException,1,1," },
    { "n;a:1;a:2;a:1;a:3;io:1;li:1;it", "-,-,-,-,-,0,2,1 2 1 3," },
    { "n;a:1;a:2;a:1;a:3;r:1;it;sz", "-,-,-,-,-,true,2 1 3,3," },
    { "n;a:1;a:2;a:1;a:3;ra:1;it;sz", "-,-,-,-,-,true,2 3,2," },
    { "n;a:1;a:2;a:1;a:3;rt:1;it;sz", "-,-,-,-,-,true,1 1,2," },
};

/**
 * Every row of the table above, asked of this list in the order java was asked.
 * The table was printed by a java program that put the very same questions to
 * java.util.concurrent.CopyOnWriteArrayList itself, so a row that disagrees is a
 * place where this list and that one part company.
 */
TEST(CopyOnWriteTest, WhatJavaAnswersToEachOfTheseQuestions)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_COPY_ON_WRITE_LIST) /
            sizeof(JAVA_ANSWERED_OF_A_COPY_ON_WRITE_LIST[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfACopyOnWriteList(
                JAVA_ANSWERED_OF_A_COPY_ON_WRITE_LIST[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_COPY_ON_WRITE_LIST[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_COPY_ON_WRITE_LIST[i].steps
                << " got: " << got.string()
                << " wanted: "
                << JAVA_ANSWERED_OF_A_COPY_ON_WRITE_LIST[i].answers;
    }
}


//--------------------------------------------------------------------------
// What java.util.concurrent.CopyOnWriteArraySet answers to one thread that
// asks everything there is to ask, and the same questions asked of this set.
//
//   n   make one holding nothing    nc:V,V  make one holding those
//   nn  make one holding a collection that is nothing
//
// What goes in is V, a whole number. Nothing at all may go in as well, which is
// what "nothing" stands for in a step: this set holds things that are nothing,
// and two of those are the same as each other.
//
//   a:V Add(V)     an  Add(nothing)    ac:V,V AddAll(those)   acn AddAll(null)
//   r:V Remove(V)  rn  Remove(nothing)
//   ra:V,V RemoveAll(those)    rt:V,V RetainAll(those)   cl Clear()
//   c:V Contains(V)     ca:V,V ContainsAll(those)
//   sz GetSize()   ie IsEmpty()
//   it  walk over it    ir  walk one step, then take it out by way of the walk
//   ik  ask for a walk and keep it          iw  walk over the one kept
//
// What is answered: ~ is what "there was nothing" looks like; true and false
// are themselves; - is what a call answers that gives nothing back; and !Name
// is what a refusal is called in java.
//--------------------------------------------------------------------------

/** Asks the set everything the row asks, and answers the way java did. */
static String AskOfACopyOnWriteSet(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<ICopyOnWriteArraySet> set;
    AutoPtr<IIterator> kept;

    String all(row);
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

        if (step.Equals("n")) {
            set = nullptr;
            ECode ec = CCopyOnWriteArraySet::New(IID_ICopyOnWriteArraySet,
                    (IInterface**)&set);
            kept = nullptr;
            AppendWhatCameOfIt(out, ec);
            continue;
        }
        else if (step.Equals("nn")) {
            set = nullptr;
            ECode ec = CCopyOnWriteArraySet::New(nullptr,
                    IID_ICopyOnWriteArraySet, (IInterface**)&set);
            kept = nullptr;
            AppendWhatCameOfIt(out, ec);
            continue;
        }
        else if (step.StartsWith("nc:")) {
            AutoPtr<IList> held = NewListHolding(step.Substring(3,
                    step.GetLength()));
            set = nullptr;
            ECode ec = CCopyOnWriteArraySet::New(ICollection::Probe(held.Get()),
                    IID_ICopyOnWriteArraySet, (IInterface**)&set);
            kept = nullptr;
            AppendWhatCameOfIt(out, ec);
            continue;
        }

        if (nullptr == set.Get()) {
            out += String("!NullPointerException,");
            continue;
        }

        if (step.Equals("sz")) {
            Integer size = -1;
            ECode ec = set->GetSize(size);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendHowMany(out, size);
            }
        }
        else if (step.Equals("ie")) {
            Boolean empty = false;
            ECode ec = set->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, empty);
            }
        }

        // Putting in, and only what is not there yet
        else if (step.StartsWith("a:")) {
            Boolean added = false;
            ECode ec = set->Add(NewNumber(NumberIn(step)), &added);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, added);
            }
        }
        else if (step.Equals("an")) {
            Boolean added = false;
            ECode ec = set->Add(nullptr, &added);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, added);
            }
        }
        else if (step.StartsWith("ac:")) {
            Boolean changed = false;
            AutoPtr<IList> things = NewListHolding(step.Substring(3,
                    step.GetLength()));
            ECode ec = set->AddAll(ICollection::Probe(things.Get()), &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.Equals("acn")) {
            Boolean changed = false;
            AppendWhatCameOfIt(out, set->AddAll(nullptr, &changed));
        }

        // Taking out
        else if (step.StartsWith("r:")) {
            Boolean gone = false;
            ECode ec = set->Remove(NewNumber(NumberIn(step)), &gone);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, gone);
            }
        }
        else if (step.Equals("rn")) {
            Boolean gone = false;
            ECode ec = set->Remove(nullptr, &gone);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, gone);
            }
        }
        else if (step.StartsWith("ra:")) {
            Boolean changed = false;
            AutoPtr<IList> things = NewListHolding(step.Substring(3,
                    step.GetLength()));
            ECode ec = set->RemoveAll(ICollection::Probe(things.Get()),
                    &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.Equals("ran")) {
            Boolean changed = false;
            AppendWhatCameOfIt(out, set->RemoveAll(nullptr, &changed));
        }
        else if (step.StartsWith("rt:")) {
            Boolean changed = false;
            AutoPtr<IList> things = NewListHolding(step.Substring(3,
                    step.GetLength()));
            ECode ec = set->RetainAll(ICollection::Probe(things.Get()),
                    &changed);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, changed);
            }
        }
        else if (step.Equals("rtn")) {
            Boolean changed = false;
            AppendWhatCameOfIt(out, set->RetainAll(nullptr, &changed));
        }
        else if (step.Equals("cl")) {
            AppendWhatCameOfIt(out, set->Clear());
        }

        // Asking without changing anything
        else if (step.StartsWith("c:")) {
            Boolean there = false;
            ECode ec = set->Contains(NewNumber(NumberIn(step)), there);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, there);
            }
        }
        else if (step.Equals("cn")) {
            Boolean there = false;
            ECode ec = set->Contains(nullptr, there);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, there);
            }
        }
        else if (step.StartsWith("ca:")) {
            Boolean there = false;
            AutoPtr<IList> things = NewListHolding(step.Substring(3,
                    step.GetLength()));
            ECode ec = set->ContainsAll(ICollection::Probe(things.Get()),
                    there);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOfIt(out, there);
            }
        }
        else if (step.Equals("can")) {
            Boolean there = false;
            AppendWhatCameOfIt(out, set->ContainsAll(nullptr, there));
        }

        // A walk over it, and the walk that was kept
        else if (step.Equals("it")) {
            AutoPtr<IIterator> walk;
            ECode ec = set->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendTheWholeOfIt(out, walk);
            }
        }
        else if (step.Equals("ik")) {
            kept = nullptr;
            ECode ec = set->GetIterator(kept);
            AppendWhatCameOfIt(out, ec);
        }
        else if (step.Equals("iw")) {
            if (nullptr == kept.Get()) {
                out += String("!NullPointerException,");
            }
            else {
                AppendTheWholeOfIt(out, kept);
            }
        }
        else if (step.Equals("ir")) {
            // One step of the walk, then that one is taken out by way of the
            // walk itself - which this set refuses to do, the way java does.
            AutoPtr<IIterator> walk;
            ECode ec = set->GetIterator(walk);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
                continue;
            }
            Boolean next = false;
            ec = walk->HasNext(next);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
                continue;
            }
            if (!next) {
                out += String("~,");
                continue;
            }
            AutoPtr<IInterface> one;
            ec = walk->Next(one);
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
                continue;
            }
            // Taking it out is refused, and that is the whole of what the step
            // answers: the thing the walk had handed out is not written down.
            ec = walk->Remove();
            if (FAILED(ec)) {
                AppendWhatCameOfIt(out, ec);
            }
            else {
                AppendWhatCameOut(out, one);
            }
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnsweredOfACopyOnWriteSet
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnsweredOfACopyOnWriteSet JAVA_ANSWERED_OF_A_COPY_ON_WRITE_SET[] = {
    { "n;sz;ie;it", "-,0,true,~," },
    { "nc:1,2,3;sz;ie;it", "-,3,false,1 2 3," },
    { "nc:;sz;ie", "-,0,true," },
    { "nn;sz", "!NullPointerException,!NullPointerException," },
    { "n;cl;sz;ie", "-,-,0,true," },
    { "n;c:1;r:1;sz", "-,false,false,0," },
    { "n;cn;rn;sz", "-,false,false,0," },
    { "n;ca:;sz", "-,true,0," },
    { "n;ac:;sz", "-,false,0," },
    { "n;ir;sz", "-,~,0," },
    { "n;a:1;sz;it;c:1", "-,true,1,1,true," },
    { "n;a:1;a:1;sz;it", "-,true,false,1,1," },
    { "n;a:1;a:2;a:1;sz;it", "-,true,true,false,2,1 2," },
    { "n;a:1;a:2;a:3;it;sz", "-,true,true,true,1 2 3,3," },
    { "n;a:2;a:1;it;sz;c:1;c:2;c:9", "-,true,true,2 1,2,true,true,false," },
    { "n;a:1;a:2;r:1;sz;it;r:1;sz", "-,true,true,true,1,2,false,1," },
    { "n;a:1;a:2;r:9;sz;it", "-,true,true,false,2,1 2," },
    { "n;an;sz;it;cn;an;sz", "-,true,1,~,true,false,1," },
    { "n;an;a:1;it;cn;rn;sz;it", "-,true,true,~ 1,true,true,1,1," },
    { "n;a:1;an;a:1;it;sz", "-,true,true,false,1 ~,2," },
    { "n;ac:1,2;sz;it", "-,true,2,1 2," },
    { "n;a:1;a:2;ac:3,4;sz;it", "-,true,true,true,4,1 2 3 4," },
    { "n;a:1;a:2;ac:2,3;sz;it", "-,true,true,true,3,1 2 3," },
    { "n;a:1;a:2;ac:1,2;sz;it", "-,true,true,false,2,1 2," },
    { "n;ac:1,1,2;sz;it", "-,true,2,1 2," },
    { "n;ac:;sz;it", "-,false,0,~," },
    { "n;a:1;a:2;a:3;ra:2;sz;it", "-,true,true,true,true,2,1 3," },
    { "n;a:1;a:2;a:3;ra:9;sz;it", "-,true,true,true,false,3,1 2 3," },
    { "n;a:1;a:2;ra:;sz;it", "-,true,true,false,2,1 2," },
    { "n;a:1;a:2;a:3;rt:2;sz;it", "-,true,true,true,true,1,2," },
    { "n;a:1;a:2;rt:1,2;sz;it", "-,true,true,false,2,1 2," },
    { "n;a:1;a:2;rt:;sz;it", "-,true,true,true,0,~," },
    { "n;a:1;a:2;ca:1,2;sz", "-,true,true,true,2," },
    { "n;a:1;a:2;ca:1,9;sz", "-,true,true,false,2," },
    { "n;a:1;a:2;ca:;sz", "-,true,true,true,2," },
    { "n;ca:1;sz", "-,false,0," },
    { "n;acn;sz", "-,!NullPointerException,0," },
    { "n;ran;sz", "-,!NullPointerException,0," },
    { "n;rtn;sz", "-,!NullPointerException,0," },
    { "n;can;sz", "-,!NullPointerException,0," },
    { "nc:1,1,2;sz;it", "-,2,1 2," },
    { "nc:3,1,2,1;sz;it", "-,3,3 1 2," },
    { "nc:1,2,3;c:1;c:9;sz", "-,true,false,3," },
    { "n;a:1;a:2;ik;a:3;cl;iw;it;sz", "-,true,true,-,true,-,1 2,~,0," },
    { "n;a:1;ik;a:9;iw;it;sz", "-,true,-,true,1,1 9,2," },
    { "n;ik;a:1;a:2;iw;it;sz", "-,-,true,true,~,1 2,2," },
    { "n;a:1;a:2;ik;r:1;iw;it;sz", "-,true,true,-,true,1 2,2,1," },
    { "n;a:1;ir;sz;it", "-,true,!UnsupportedOperationException,1,1," },
    { "n;a:1;a:1;a:1;sz;it;c:1", "-,true,false,false,1,1,true," },
    { "n;a:1;a:2;a:1;ra:1;it;sz", "-,true,true,false,true,2,1," },
    { "n;a:1;a:2;a:1;rt:1;it;sz", "-,true,true,false,true,1,1," },
};

/**
 * Every row of the table above, asked of this set in the order java was asked.
 * The table was printed by a java program that put the very same questions to
 * java.util.concurrent.CopyOnWriteArraySet itself, so a row that disagrees is a
 * place where this set and that one part company.
 */
TEST(CopyOnWriteTest, WhatJavaAnswersToEachOfTheseQuestionsOfASet)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_COPY_ON_WRITE_SET) /
            sizeof(JAVA_ANSWERED_OF_A_COPY_ON_WRITE_SET[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfACopyOnWriteSet(
                JAVA_ANSWERED_OF_A_COPY_ON_WRITE_SET[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_COPY_ON_WRITE_SET[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_COPY_ON_WRITE_SET[i].steps
                << " got: " << got.string()
                << " wanted: "
                << JAVA_ANSWERED_OF_A_COPY_ON_WRITE_SET[i].answers;
    }
}


//--------------------------------------------------------------------------
// What many threads putting the same thing in at once are told. The table above
// asks one thread at a time, and one thread at a time cannot ask this: only the
// first of them can be told it went in, however many of them ask.
//--------------------------------------------------------------------------

/**
 * A thread that puts the same thing in again and again, and counts how often it
 * was told that it went in.
 */
class SetPutter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < sTimes; i++) {
            Boolean added = false;
            sSet->Add(NewNumber(mWhat), &added);
            if (added) {
                sToldItWentIn++;
            }
        }
        return NOERROR;
    }

    /** The number this one puts in: its own, so that two of them cannot be
     * told the same one once they are all going at once. */
    Integer mWhat = 0;

    static AutoPtr<ICopyOnWriteArraySet> sSet;

    static Integer sTimes;

    static std::atomic<Integer> sToldItWentIn;
};

AutoPtr<ICopyOnWriteArraySet> SetPutter::sSet;
Integer SetPutter::sTimes = 0;
std::atomic<Integer> SetPutter::sToldItWentIn(0);

COMO_INTERFACE_IMPL_1(SetPutter, Thread, IThread);

TEST(CopyOnWriteTest, OnlyOneOfManyThreadsPuttingTheSameThingInIsToldItWentIn)
{
    AutoPtr<ICopyOnWriteArraySet> set;
    ASSERT_EQ(NOERROR, CCopyOnWriteArraySet::New(
            IID_ICopyOnWriteArraySet, (IInterface**)&set));

    const Integer THREADS = 8;
    const Integer TIMES = 100;

    // Every one of them asks for the same number.
    SetPutter::sSet = set;
    SetPutter::sTimes = TIMES;
    SetPutter::sToldItWentIn = 0;

    AutoPtr<SetPutter> putters[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        putters[i] = new SetPutter();
        putters[i]->Constructor();
        putters[i]->mWhat = 1;
        ASSERT_EQ(NOERROR, putters[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        putters[i]->Join(30000);
    }

    EXPECT_EQ(1, SetPutter::sToldItWentIn.load())
            << "only the first one of them put something in";

    Integer size = -1;
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(1, size);

    // Each of them asks for a number of its own: nothing of that is lost.
    EXPECT_EQ(NOERROR, set->Clear());
    SetPutter::sToldItWentIn = 0;

    for (Integer i = 0; i < THREADS; i++) {
        putters[i] = new SetPutter();
        putters[i]->Constructor();
        // A number of its own, told to it before it is set going.
        putters[i]->mWhat = 100 + i;
        ASSERT_EQ(NOERROR, putters[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        putters[i]->Join(30000);
    }

    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(THREADS, size) << "each of them put its own number in";
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}


namespace {

/**
 * Asks a list to hold a thing only if it does not already, as many times as it
 * is told to, and counts how often it was told it went in.
 */
class ListAbsentPutter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0;  i < mTimes;  i++) {
            Boolean changed = false;
            if (FAILED(sList->AddIfAbsent(NewNumber(mWhat), &changed))) {
                sRefused++;
                continue;
            }
            if (changed) {
                sToldItWentIn++;
            }
        }
        return NOERROR;
    }

    Integer mWhat = 0;
    Integer mTimes = 0;

    static AutoPtr<ICopyOnWriteArrayList> sList;
    static std::atomic<Integer> sToldItWentIn;
    static std::atomic<Integer> sRefused;
};

COMO_INTERFACE_IMPL_1(ListAbsentPutter, Thread, IThread);

AutoPtr<ICopyOnWriteArrayList> ListAbsentPutter::sList;
std::atomic<Integer> ListAbsentPutter::sToldItWentIn(0);
std::atomic<Integer> ListAbsentPutter::sRefused(0);

} // anonymous namespace

/**
 * addIfAbsent of the list is the whole reason the list exists for callers that
 * use it as a set: of many threads asking that the same thing be held, exactly
 * one is told it went in, and what each of them asks for on its own is kept.
 */
TEST(CopyOnWriteTest, OnlyOneOfManyThreadsAskingForTheSameThingIsToldItWentIn)
{
    AutoPtr<ICopyOnWriteArrayList> list;
    ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
            IID_ICopyOnWriteArrayList, (IInterface**)&list));

    const Integer THREADS = 8;
    const Integer TIMES = 100;
    ListAbsentPutter::sList = list;
    ListAbsentPutter::sToldItWentIn = 0;
    ListAbsentPutter::sRefused = 0;

    AutoPtr<ListAbsentPutter> putters[THREADS];
    for (Integer i = 0;  i < THREADS;  i++) {
        putters[i] = new ListAbsentPutter();
        putters[i]->Constructor();
        putters[i]->mWhat = 1;
        putters[i]->mTimes = TIMES;
    }
    for (Integer i = 0;  i < THREADS;  i++) {
        ASSERT_EQ(NOERROR, putters[i]->Start());
    }
    for (Integer i = 0;  i < THREADS;  i++) {
        putters[i]->Join(30000);
    }

    EXPECT_EQ(0, ListAbsentPutter::sRefused.load());
    EXPECT_EQ(1, ListAbsentPutter::sToldItWentIn.load())
            << "only the first one of them put something in";
    Integer size = -1;
    ASSERT_EQ(NOERROR, list->GetSize(size));
    EXPECT_EQ(1, size);
}

namespace {

/** Puts a batch of the numbers in a list, as a collection to be added. */
AutoPtr<IList> Batch(const std::initializer_list<Integer>& numbers)
{
    AutoPtr<IList> batch;
    CArrayList::New(IID_IList, (IInterface**)&batch);
    for (Integer number : numbers) {
        batch->Add(NewNumber(number));
    }
    return batch;
}

/** What a list holds, as numbers in the order they stand in it. */
std::string NumbersIn(ICopyOnWriteArrayList* list)
{
    Integer size = -1;
    if (FAILED(list->GetSize(size))) {
        return "<none>";
    }
    std::string out;
    for (Integer i = 0;  i < size;  i++) {
        AutoPtr<IInterface> element;
        if (FAILED(list->Get(i, element)) || nullptr == element) {
            out += "?";
            continue;
        }
        Integer value = -1;
        if (FAILED(IInteger::Probe(element)->GetValue(value))) {
            out += "?";
            continue;
        }
        out += std::to_string(value);
    }
    return out;
}

/**
 * Asks a list to hold a whole batch only for what is not there, as often as it
 * is told to, and counts how many of the batch were taken each time.
 */
class BatchPutter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        AutoPtr<IList> batch = Batch({ 1 });
        for (Integer i = 0;  i < mTimes;  i++) {
            Integer added = -1;
            if (FAILED(sList->AddAllAbsent(ICollection::Probe(batch.Get()), &added))) {
                sRefused++;
                continue;
            }
            sAdded += added;
        }
        return NOERROR;
    }

    Integer mTimes = 0;

    static AutoPtr<ICopyOnWriteArrayList> sList;
    static std::atomic<Integer> sAdded;
    static std::atomic<Integer> sRefused;
};

COMO_INTERFACE_IMPL_1(BatchPutter, Thread, IThread);

AutoPtr<ICopyOnWriteArrayList> BatchPutter::sList;
std::atomic<Integer> BatchPutter::sAdded(0);
std::atomic<Integer> BatchPutter::sRefused(0);

} // anonymous namespace

/**
 * addAllAbsent puts in the whole batch or none of it: what is already there is
 * skipped, what is given twice in the batch is put in once, and the answer is
 * how many of the batch went in. java's javadoc: "Appends all of the elements
 * in the specified collection that are not already contained in this list, to
 * the end of this list, in the order that they are returned by the specified
 * collection's iterator."
 */
TEST(CopyOnWriteTest, TheWholeOfABatchIsPutInOnlyForWhatIsNotThere)
{
    AutoPtr<ICopyOnWriteArrayList> list;
    ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
            IID_ICopyOnWriteArrayList, (IInterface**)&list));

    // Nothing of it is there, and one of them is in the batch twice.
    Integer added = -1;
    AutoPtr<IList> first = Batch({ 1, 1, 2 });
    ASSERT_EQ(NOERROR, list->AddAllAbsent(ICollection::Probe(first.Get()), &added));
    EXPECT_EQ(2, added) << "a number given twice went in twice";
    EXPECT_EQ(std::string("12"), NumbersIn(list));

    // Half of them are there.
    AutoPtr<IList> second = Batch({ 2, 3 });
    ASSERT_EQ(NOERROR, list->AddAllAbsent(ICollection::Probe(second.Get()), &added));
    EXPECT_EQ(1, added);
    EXPECT_EQ(std::string("123"), NumbersIn(list));

    // All of them are there, and an empty batch adds nothing.
    AutoPtr<IList> third = Batch({ 1, 3 });
    ASSERT_EQ(NOERROR, list->AddAllAbsent(ICollection::Probe(third.Get()), &added));
    EXPECT_EQ(0, added);
    AutoPtr<IList> empty = Batch({});
    ASSERT_EQ(NOERROR, list->AddAllAbsent(ICollection::Probe(empty.Get()), &added));
    EXPECT_EQ(0, added);
    EXPECT_EQ(std::string("123"), NumbersIn(list));

    // A batch that is not there is refused, and changes nothing.
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION, list->AddAllAbsent(nullptr, &added));
    EXPECT_EQ(std::string("123"), NumbersIn(list));
}

/**
 * Of many threads asking at once that the same batch be held, the batch goes in
 * once: what addAllAbsent promises is that the whole batch is taken or none of
 * it, so the answers of all the callers have to add up to one batch and no
 * more.
 */
TEST(CopyOnWriteTest, OnlyOneOfManyThreadsAskingForTheSameBatchIsToldItWentIn)
{
    AutoPtr<ICopyOnWriteArrayList> list;
    ASSERT_EQ(NOERROR, CCopyOnWriteArrayList::New(
            IID_ICopyOnWriteArrayList, (IInterface**)&list));

    const Integer THREADS = 8;
    const Integer TIMES = 50;
    BatchPutter::sList = list;
    BatchPutter::sAdded = 0;
    BatchPutter::sRefused = 0;

    AutoPtr<BatchPutter> putters[THREADS];
    for (Integer i = 0;  i < THREADS;  i++) {
        putters[i] = new BatchPutter();
        ASSERT_EQ(NOERROR, putters[i]->Constructor());
        putters[i]->mTimes = TIMES;
    }
    for (Integer i = 0;  i < THREADS;  i++) {
        ASSERT_EQ(NOERROR, putters[i]->Start());
    }
    for (Integer i = 0;  i < THREADS;  i++) {
        ASSERT_EQ(NOERROR, putters[i]->Join(60000));
    }

    EXPECT_EQ(0, BatchPutter::sRefused.load());
    EXPECT_EQ(1, BatchPutter::sAdded.load()) << "the batch went in more than once";
    EXPECT_EQ(std::string("1"), NumbersIn(list));

    // And a batch of numbers of its own from each of them is all kept.
    AutoPtr<IList> mixed = Batch({ 1, 7, 8, 9, 10, 11, 12, 13, 14 });
    Integer added = -1;
    ASSERT_EQ(NOERROR, list->AddAllAbsent(ICollection::Probe(mixed.Get()), &added));
    EXPECT_EQ(8, added);
    EXPECT_EQ(std::string("17891011121314"), NumbersIn(list));
}

