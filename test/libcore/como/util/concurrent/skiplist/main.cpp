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
 * What is asked of a map and a set that keep what they hold in the order of
 * their keys and that more than one thread may change at once:
 * CConcurrentSkipListMap and CConcurrentSkipListSet, the counterparts of
 * java.util.concurrent.ConcurrentSkipListMap and ConcurrentSkipListSet.
 *
 * What is asked here is mostly about the two things they are made for: that
 * what they hold is kept in order, so the smallest and the largest can be
 * asked for, and that nothing is lost when several threads change them at
 * the same time.
 */
#include <como/core/Runnable.h>
#include <como/core/Thread.h>
#include "como.core.CInteger.h"
#include "como.core.IInteger.h"
#include "como.util.CArrayList.h"
#include "como.util.IList.h"
#include "como.util.concurrent.CConcurrentSkipListMap.h"
#include "como.util.concurrent.CConcurrentSkipListSet.h"
#include "como.util.concurrent.IConcurrentSkipListMap.h"
#include "como.util.concurrent.IConcurrentSkipListSet.h"
#include <comosp.h>
#include <test/gtest.h>

#include <atomic>

using namespace como;
using como::core::CInteger;
using como::core::IID_IInteger;
using como::core::IID_IRunnable;
using como::core::IID_IThread;
using como::core::IInteger;
using como::core::IRunnable;
using como::core::Runnable;
using como::core::Thread;
using como::util::CArrayList;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;
using como::util::IID_IList;
using como::util::IList;
using como::util::concurrent::CConcurrentSkipListMap;
using como::util::concurrent::CConcurrentSkipListSet;
using como::util::concurrent::IConcurrentSkipListMap;
using como::util::concurrent::IConcurrentSkipListSet;
using como::util::concurrent::IID_IConcurrentSkipListMap;
using como::util::concurrent::IID_IConcurrentSkipListSet;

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
 * A thing that cannot be ordered against another one, which the map has to
 * refuse: a list is not comparable, and a key has to be.
 */
static AutoPtr<IInterface> NewThingThatCannotBeOrdered()
{
    AutoPtr<IList> list;
    CArrayList::New(IID_IList, (IInterface**)&list);
    return list;
}

/**
 * A thing that answers equal to another one of its own number, and that cannot
 * be ordered against anything: what java's containsValue looks for in a value
 * is whether it answers equal to the one being looked for, not whether it can
 * be ordered against it.
 */
class EqualByNumber
    : public Runnable
{
public:
    COMO_INTERFACE_DECL();

    EqualByNumber(
        /* [in] */ Integer number)
        : mNumber(number)
    {}

    ECode Run() override
    {
        return NOERROR;
    }

    ECode Equals(
        /* [in] */ IInterface* other,
        /* [out] */ Boolean& result) override
    {
        EqualByNumber* that = (EqualByNumber*)IRunnable::Probe(other);
        result = (nullptr != that) && (that->mNumber == mNumber);
        return NOERROR;
    }

    Integer mNumber = 0;
};

COMO_INTERFACE_IMPL_1(EqualByNumber, Runnable, IRunnable);

/**
 * What containsValue asks of a value that cannot be ordered: whether it
 * answers equal to the one being looked for, which is what
 * java.util.concurrent.ConcurrentSkipListMap.containsValue asks - a value that
 * has an equals of its own is found by another one that answers equal to it,
 * though neither of them can be ordered against anything (measured on this
 * machine, OpenJDK: true for another one of the same number, false for one of
 * another number).
 */
TEST(SkipListTest, WhatContainsValueAsksOfAValueThatCannotBeOrdered)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&map));

    AutoPtr<IInterface> prev;
    // Held as what it is: a Runnable stands on IInterface by two ways at
    // once (Runnable is a SyncObject and an IRunnable), so a Runnable cannot
    // be handed over as an IInterface, but it can as an IRunnable.
    AutoPtr<IRunnable> five = new EqualByNumber(5);
    EXPECT_EQ(NOERROR, map->Put(NewNumber(1), five, prev));

    Boolean there = false;
    AutoPtr<IRunnable> anotherFive = new EqualByNumber(5);
    EXPECT_EQ(NOERROR, map->ContainsValue(anotherFive, there));
    EXPECT_TRUE(there) << "another one that answers equal to it";

    AutoPtr<IRunnable> six = new EqualByNumber(6);
    EXPECT_EQ(NOERROR, map->ContainsValue(six, there));
    EXPECT_FALSE(there) << "one that answers equal to nothing in there";

    // Numbers answer equal by what they hold too, and they can be ordered:
    // asking for another one of the same number is answered the same way.
    AutoPtr<IConcurrentSkipListMap> numbered;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&numbered));
    EXPECT_EQ(NOERROR, numbered->Put(NewNumber(1), NewNumber(10), prev));
    AutoPtr<IInterface> anotherTen = NewNumber(10);
    EXPECT_EQ(NOERROR, numbered->ContainsValue(anotherTen, there));
    EXPECT_TRUE(there);
    AutoPtr<IInterface> eleven = NewNumber(11);
    EXPECT_EQ(NOERROR, numbered->ContainsValue(eleven, there));
    EXPECT_FALSE(there);
}

/**
 * A thread that puts in keys of its own, none of them the same as another
 * thread's, so that what is in the map at the end can be told exactly.
 */
class Putter
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < sTimes; i++) {
            AutoPtr<IInterface> prev;
            ECode ec = sMap->Put(NewNumber(i * sThreads + mWhich),
                    NewNumber(mWhich), prev);
            if (FAILED(ec)) {
                sFailed++;
            }
        }
        return NOERROR;
    }

    /**
     * Which thread this one is, which is what makes its keys different from
     * everybody else's. It is this thread's own, not something all of them
     * share.
     */
    Integer mWhich = 0;

    static IConcurrentSkipListMap* sMap;
    static Integer sTimes;
    static Integer sThreads;
    static std::atomic<Integer> sFailed;
};

IConcurrentSkipListMap* Putter::sMap = nullptr;
Integer Putter::sTimes = 0;
Integer Putter::sThreads = 1;
std::atomic<Integer> Putter::sFailed(0);

COMO_INTERFACE_IMPL_1(Putter, Thread, IThread);

//-------------------------------------------------------------------------

TEST(SkipListTest, WhatIsAskedOfOneTheMomentItIsMade)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&map));
    ASSERT_NE(nullptr, map.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, map->IsEmpty(empty));
    EXPECT_TRUE(empty);

    // Nothing at all has no smallest and no largest, which is what java
    // raises as NoSuchElementException.
    AutoPtr<IInterface> key;
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, map->FirstKey(key));
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, map->LastKey(key));

    // Nothing is put in without a key, and nothing without a value.
    AutoPtr<IInterface> prev;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Put(nullptr, NewNumber(1), prev));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Put(NewNumber(1), nullptr, prev));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Get(nullptr, prev));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->Remove(nullptr, prev));
    Boolean there = true;
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->ContainsKey(nullptr, there));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            map->ContainsValue(nullptr, there));

    // A key that cannot be ordered against another one is refused.
    EXPECT_EQ(como::core::E_CLASS_CAST_EXCEPTION,
            map->Put(NewThingThatCannotBeOrdered(), NewNumber(1), prev));
}

TEST(SkipListTest, WhatIsPutInIsAskedOfItAndIsKeptInOrder)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&map));

    const Integer KEYS[5] = { 5, 1, 9, 3, 7 };
    for (Integer i = 0; i < 5; i++) {
        AutoPtr<IInterface> prev;
        EXPECT_EQ(NOERROR, map->Put(NewNumber(KEYS[i]),
                NewNumber(KEYS[i] * 10), prev));
        EXPECT_TRUE(nullptr == prev.Get());
    }

    Integer size = 0;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(5, size);

    for (Integer i = 0; i < 5; i++) {
        AutoPtr<IInterface> value;
        EXPECT_EQ(NOERROR, map->Get(NewNumber(KEYS[i]), value));
        EXPECT_EQ(KEYS[i] * 10, NumberOf(value));
    }

    // It is kept in the order of its keys, so the ends can be asked for.
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, map->FirstKey(key));
    EXPECT_EQ(1, NumberOf(key));
    EXPECT_EQ(NOERROR, map->LastKey(key));
    EXPECT_EQ(9, NumberOf(key));

    // Not in it: nothing is answered, and that is not a failure.
    AutoPtr<IInterface> none;
    EXPECT_EQ(NOERROR, map->Get(NewNumber(100), none));
    EXPECT_TRUE(nullptr == none.Get());

    Boolean there = false;
    EXPECT_EQ(NOERROR, map->ContainsKey(NewNumber(3), there));
    EXPECT_TRUE(there);
    EXPECT_EQ(NOERROR, map->ContainsKey(NewNumber(4), there));
    EXPECT_FALSE(there);
    EXPECT_EQ(NOERROR, map->ContainsValue(NewNumber(30), there));
    EXPECT_TRUE(there);
    EXPECT_EQ(NOERROR, map->ContainsValue(NewNumber(31), there));
    EXPECT_FALSE(there);
}

TEST(SkipListTest, PuttingInWhatIsHeldAlreadyTakesItsPlace)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&map));

    AutoPtr<IInterface> prev;
    EXPECT_EQ(NOERROR, map->Put(NewNumber(1), NewNumber(10), prev));
    EXPECT_TRUE(nullptr == prev.Get());

    EXPECT_EQ(NOERROR, map->Put(NewNumber(1), NewNumber(11), prev));
    EXPECT_EQ(10, NumberOf(prev));

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, map->Get(NewNumber(1), value));
    EXPECT_EQ(11, NumberOf(value));

    Integer size = 0;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(1, size);
}

TEST(SkipListTest, TakingOutAndTakingAway)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&map));

    for (Integer i = 0; i < 4; i++) {
        AutoPtr<IInterface> prev;
        EXPECT_EQ(NOERROR, map->Put(NewNumber(i), NewNumber(i * 10), prev));
    }

    AutoPtr<IInterface> was;
    EXPECT_EQ(NOERROR, map->Remove(NewNumber(2), was));
    EXPECT_EQ(20, NumberOf(was));

    Integer size = 0;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(3, size);

    // Not in it: nothing was taken out, and that is not a failure.
    EXPECT_EQ(NOERROR, map->Remove(NewNumber(2), was));
    EXPECT_TRUE(nullptr == was.Get());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(3, size);

    // The ends follow what is left.
    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, map->FirstKey(key));
    EXPECT_EQ(0, NumberOf(key));
    EXPECT_EQ(NOERROR, map->LastKey(key));
    EXPECT_EQ(3, NumberOf(key));

    EXPECT_EQ(NOERROR, map->Clear());
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, map->IsEmpty(empty));
    EXPECT_TRUE(empty);
    // Emptied, it has no smallest either.
    EXPECT_EQ(como::util::E_NO_SUCH_ELEMENT_EXCEPTION, map->FirstKey(key));
}

TEST(SkipListTest, ManyThreadsPuttingInAtOnceLoseNothing)
{
    AutoPtr<IConcurrentSkipListMap> map;
    ASSERT_EQ(NOERROR, CConcurrentSkipListMap::New(
            IID_IConcurrentSkipListMap, (IInterface**)&map));

    const Integer THREADS = 8;
    const Integer TIMES = 200;

    Putter::sMap = map;
    Putter::sTimes = TIMES;
    Putter::sThreads = THREADS;
    Putter::sFailed = 0;

    AutoPtr<Putter> putters[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        putters[i] = new Putter();
        putters[i]->Constructor();
        putters[i]->mWhich = i;
        ASSERT_EQ(NOERROR, putters[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        putters[i]->Join(30000);
    }

    EXPECT_EQ(0, Putter::sFailed.load());

    Integer size = 0;
    EXPECT_EQ(NOERROR, map->GetSize(size));
    EXPECT_EQ(THREADS * TIMES, size);

    AutoPtr<IInterface> key;
    EXPECT_EQ(NOERROR, map->FirstKey(key));
    EXPECT_EQ(0, NumberOf(key));
    EXPECT_EQ(NOERROR, map->LastKey(key));
    EXPECT_EQ(THREADS * TIMES - 1, NumberOf(key));
}

TEST(SkipListTest, ASetKeepsWhatItHoldsInOrderAndHoldsEachOnce)
{
    AutoPtr<IConcurrentSkipListSet> set;
    ASSERT_EQ(NOERROR, CConcurrentSkipListSet::New(
            IID_IConcurrentSkipListSet, (IInterface**)&set));
    ASSERT_NE(nullptr, set.Get());

    Integer size = -1;
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(0, size);
    Boolean empty = false;
    EXPECT_EQ(NOERROR, set->IsEmpty(empty));
    EXPECT_TRUE(empty);

    Boolean added = false;
    EXPECT_EQ(NOERROR, set->Add(NewNumber(5), &added));
    EXPECT_TRUE(added);
    EXPECT_EQ(NOERROR, set->Add(NewNumber(1), &added));
    EXPECT_TRUE(added);
    // In it already: nothing is put in, and that is not a failure.
    EXPECT_EQ(NOERROR, set->Add(NewNumber(5), &added));
    EXPECT_FALSE(added);

    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(2, size);

    Boolean there = false;
    EXPECT_EQ(NOERROR, set->Contains(NewNumber(5), there));
    EXPECT_TRUE(there);
    EXPECT_EQ(NOERROR, set->Contains(NewNumber(6), there));
    EXPECT_FALSE(there);

    AutoPtr<IInterface> at;
    EXPECT_EQ(NOERROR, set->First(at));
    EXPECT_EQ(1, NumberOf(at));
    EXPECT_EQ(NOERROR, set->Last(at));
    EXPECT_EQ(5, NumberOf(at));

    Boolean removed = false;
    EXPECT_EQ(NOERROR, set->Remove(NewNumber(5), &removed));
    EXPECT_TRUE(removed);
    EXPECT_EQ(NOERROR, set->Remove(NewNumber(5), &removed));
    EXPECT_FALSE(removed);
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(1, size);

    EXPECT_EQ(NOERROR, set->Clear());
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(0, size);

    // A thing that cannot be ordered against another one is refused.
    EXPECT_EQ(como::core::E_CLASS_CAST_EXCEPTION,
            set->Add(NewThingThatCannotBeOrdered(), &added));
    EXPECT_EQ(como::core::E_NULL_POINTER_EXCEPTION,
            set->Add(nullptr, &added));
}

/**
 * A thread that adds to a set, either the one thing everybody adds or one of
 * its own.
 */
class Adder
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        for (Integer i = 0; i < sTimes; i++) {
            Boolean added = false;
            ECode ec = sSet->Add(NewNumber(sTheSame ? sWhat : mWhich), &added);
            if (FAILED(ec)) {
                sFailed++;
            }
            else if (added) {
                sToldItWentIn++;
            }
        }
        return NOERROR;
    }

    /**
     * Which thread this one is, which is what makes the thing it adds its own:
     * a thread's own number, not something all of them share.
     */
    Integer mWhich = 0;

    static IConcurrentSkipListSet* sSet;
    static Integer sTimes;
    static Boolean sTheSame;
    static Integer sWhat;
    static std::atomic<Integer> sFailed;
    static std::atomic<Integer> sToldItWentIn;
};

IConcurrentSkipListSet* Adder::sSet = nullptr;
Integer Adder::sTimes = 0;
Boolean Adder::sTheSame = false;
Integer Adder::sWhat = 0;
std::atomic<Integer> Adder::sFailed(0);
std::atomic<Integer> Adder::sToldItWentIn(0);

COMO_INTERFACE_IMPL_1(Adder, Thread, IThread);

/**
 * Many threads adding at once: this set is for holding each thing once, and
 * that is the whole of what it is for - a row of a table asked by one thread
 * cannot ask it. Eight threads each add the very same number a hundred times,
 * and exactly one of them is told it went in; then each adds a number of its
 * own, and none of those is lost.
 */
TEST(SkipListTest, OnlyOneOfManyThreadsAddingTheSameThingIsToldItWentIn)
{
    AutoPtr<IConcurrentSkipListSet> set;
    ASSERT_EQ(NOERROR, CConcurrentSkipListSet::New(
            IID_IConcurrentSkipListSet, (IInterface**)&set));

    const Integer THREADS = 8;
    const Integer TIMES = 100;

    Adder::sSet = set;
    Adder::sTimes = TIMES;
    Adder::sFailed = 0;
    Adder::sToldItWentIn = 0;

    AutoPtr<Adder> adders[THREADS];
    for (Integer i = 0; i < THREADS; i++) {
        adders[i] = new Adder();
        adders[i]->Constructor();
        // Each one's own number before it is started: what is shared has to be
        // standing before anybody runs.
        adders[i]->mWhich = i + 1;
    }

    Adder::sTheSame = true;
    Adder::sWhat = 7;
    for (Integer i = 0; i < THREADS; i++) {
        ASSERT_EQ(NOERROR, adders[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        adders[i]->Join(30000);
    }

    EXPECT_EQ(0, Adder::sFailed.load());
    EXPECT_EQ(1, Adder::sToldItWentIn.load())
            << "one of them put it in, and only one was told so";
    Integer size = -1;
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(1, size);

    // Then a number of its own each, and not one of them is lost.
    AutoPtr<Adder> more[THREADS];
    Adder::sTheSame = false;
    Adder::sToldItWentIn = 0;
    for (Integer i = 0; i < THREADS; i++) {
        more[i] = new Adder();
        more[i]->Constructor();
        more[i]->mWhich = 100 + i;
        ASSERT_EQ(NOERROR, more[i]->Start());
    }
    for (Integer i = 0; i < THREADS; i++) {
        more[i]->Join(30000);
    }

    EXPECT_EQ(0, Adder::sFailed.load());
    EXPECT_EQ(THREADS, Adder::sToldItWentIn.load());
    EXPECT_EQ(NOERROR, set->GetSize(size));
    EXPECT_EQ(THREADS + 1, size);
}


//--------------------------------------------------------------------------
// What java.util.concurrent.ConcurrentSkipListMap and ConcurrentSkipListSet
// answer to all of these, and the same questions asked of these two. Both
// keep what they hold in the order of the keys, so what is answered here
// does not depend on when it is asked.
//
// The steps of the map (every row starts with a fresh one):
//
//   p:k=v   Put(k, v)          g:k     Get(k)         rm:k  Remove(k)
//   ck:k    ContainsKey(k)     cv:v    ContainsValue(v)
//   sz      GetSize()          em      IsEmpty()      cl    Clear()
//   fk      FirstKey()         lk      LastKey()
//   px/gx/ckx/rmx/cvx  the same, asked of a thing that cannot be ordered
//
// The steps of the set (every row starts with a fresh one):
//
//   a:e  Add(e)   co:e  Contains(e)   ro:e  Remove(e)
//   sz   GetSize()   em  IsEmpty()    cl    Clear()
//   sf   First()     sl  Last()
//   ax/cox/rox    the same, asked of a thing that cannot be ordered
//
// ~ in a step is nothing at all (null), and ~ in an answer is what was
// answered as nothing; - is what a call answers that gives nothing back; and
// !Name is what a refusal is called in java.
//--------------------------------------------------------------------------

/** The name java gives to what this library answers when it refuses. */
static String NameOfWhatWentWrong(
    /* [in] */ ECode ec)
{
    if (ec == como::core::E_NULL_POINTER_EXCEPTION) {
        return String("NullPointerException");
    }
    if (ec == como::core::E_CLASS_CAST_EXCEPTION) {
        return String("ClassCastException");
    }
    if (ec == como::util::E_NO_SUCH_ELEMENT_EXCEPTION) {
        return String("NoSuchElementException");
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

static void AppendHowMany(
    /* [in] */ String& out,
    /* [in] */ Integer howMany)
{
    out += String::Format("%d", howMany) + String(",");
}

static void AppendWhether(
    /* [in] */ String& out,
    /* [in] */ Boolean itIs)
{
    out += (itIs ? String("true,") : String("false,"));
}

/** ~ when it is nothing at all, otherwise the number it holds. */
static void AppendWhatItIs(
    /* [in] */ String& out,
    /* [in] */ IInterface* obj)
{
    if (nullptr == obj) {
        out += String("~,");
    }
    else {
        AppendHowMany(out, NumberOf(obj));
    }
}

/** What a step names as a key or a value: ~ is nothing at all. */
static AutoPtr<IInterface> ThingIn(
    /* [in] */ const String& text)
{
    if (text.Equals("~")) {
        return nullptr;
    }
    return NewNumber(atoi(text.string()));
}

/** The same, but a thing that cannot be ordered against another one. */
static AutoPtr<IInterface> ThingThatCannotBeOrderedIn(
    /* [in] */ const String& text)
{
    if (text.Equals("~")) {
        return nullptr;
    }
    return NewThingThatCannotBeOrdered();
}

/** Asks the map everything the row asks, and answers the way java did. */
static String AskOfAMap(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<IConcurrentSkipListMap> map;
    CConcurrentSkipListMap::New(IID_IConcurrentSkipListMap,
            (IInterface**)&map);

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

        ECode ec = NOERROR;
        if (step.StartsWith("p:")) {
            String tail = step.Substring(2, step.GetLength());
            Integer bar = tail.IndexOf("=");
            AutoPtr<IInterface> key = ThingIn(tail.Substring(0, bar));
            AutoPtr<IInterface> value = ThingIn(
                    tail.Substring(bar + 1, tail.GetLength()));
            AutoPtr<IInterface> prev;
            ec = map->Put(key, value, prev);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatItIs(out, prev);
            }
        }
        else if (step.StartsWith("g:") || step.StartsWith("rm:")) {
            String tail = step.Substring(step.IndexOf(":") + 1,
                    step.GetLength());
            AutoPtr<IInterface> key = ThingIn(tail);
            AutoPtr<IInterface> got;
            if (step.StartsWith("g:")) {
                ec = map->Get(key, got);
            }
            else {
                ec = map->Remove(key, got);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatItIs(out, got);
            }
        }
        else if (step.StartsWith("ck:") || step.StartsWith("cv:")) {
            String tail = step.Substring(3, step.GetLength());
            AutoPtr<IInterface> what = ThingIn(tail);
            Boolean there = false;
            if (step.StartsWith("ck:")) {
                ec = map->ContainsKey(what, there);
            }
            else {
                ec = map->ContainsValue(what, there);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhether(out, there);
            }
        }
        else if (step.Equals("sz")) {
            Integer size = -1;
            ec = map->GetSize(size);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendHowMany(out, size);
            }
        }
        else if (step.Equals("em")) {
            Boolean empty = false;
            ec = map->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhether(out, empty);
            }
        }
        else if (step.Equals("cl")) {
            AppendNothing(out, map->Clear());
        }
        else if (step.Equals("fk") || step.Equals("lk")) {
            AutoPtr<IInterface> key;
            if (step.Equals("fk")) {
                ec = map->FirstKey(key);
            }
            else {
                ec = map->LastKey(key);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatItIs(out, key);
            }
        }
        else if (step.Equals("px")) {
            AutoPtr<IInterface> prev;
            ec = map->Put(ThingThatCannotBeOrderedIn("x"), NewNumber(1), prev);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatItIs(out, prev);
            }
        }
        else if (step.Equals("gx") || step.Equals("rmx")) {
            AutoPtr<IInterface> got;
            AutoPtr<IInterface> what = NewThingThatCannotBeOrdered();
            if (step.Equals("gx")) {
                ec = map->Get(what, got);
            }
            else {
                ec = map->Remove(what, got);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatItIs(out, got);
            }
        }
        else if (step.Equals("ckx") || step.Equals("cvx")) {
            Boolean there = false;
            AutoPtr<IInterface> what = NewThingThatCannotBeOrdered();
            if (step.Equals("ckx")) {
                ec = map->ContainsKey(what, there);
            }
            else {
                ec = map->ContainsValue(what, there);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhether(out, there);
            }
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** Asks the set everything the row asks, and answers the way java did. */
static String AskOfASet(
    /* [in] */ const char* row)
{
    String out;
    AutoPtr<IConcurrentSkipListSet> set;
    CConcurrentSkipListSet::New(IID_IConcurrentSkipListSet,
            (IInterface**)&set);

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

        ECode ec = NOERROR;
        if (step.StartsWith("a:")) {
            String tail = step.Substring(2, step.GetLength());
            Boolean added = false;
            ec = set->Add(ThingIn(tail), &added);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhether(out, added);
            }
        }
        else if (step.StartsWith("co:") || step.StartsWith("ro:")) {
            String tail = step.Substring(3, step.GetLength());
            AutoPtr<IInterface> e = ThingIn(tail);
            Boolean there = false;
            if (step.StartsWith("co:")) {
                ec = set->Contains(e, there);
            }
            else {
                ec = set->Remove(e, &there);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhether(out, there);
            }
        }
        else if (step.Equals("sz")) {
            Integer size = -1;
            ec = set->GetSize(size);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendHowMany(out, size);
            }
        }
        else if (step.Equals("em")) {
            Boolean empty = false;
            ec = set->IsEmpty(empty);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhether(out, empty);
            }
        }
        else if (step.Equals("cl")) {
            AppendNothing(out, set->Clear());
        }
        else if (step.Equals("sf") || step.Equals("sl")) {
            AutoPtr<IInterface> at;
            if (step.Equals("sf")) {
                ec = set->First(at);
            }
            else {
                ec = set->Last(at);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhatItIs(out, at);
            }
        }
        else if (step.Equals("ax")) {
            Boolean added = false;
            ec = set->Add(NewThingThatCannotBeOrdered(), &added);
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhether(out, added);
            }
        }
        else if (step.Equals("cox") || step.Equals("rox")) {
            Boolean there = false;
            AutoPtr<IInterface> e = NewThingThatCannotBeOrdered();
            if (step.Equals("cox")) {
                ec = set->Contains(e, there);
            }
            else {
                ec = set->Remove(e, &there);
            }
            if (FAILED(ec)) {
                AppendWhatWentWrong(out, ec);
            }
            else {
                AppendWhether(out, there);
            }
        }
        else {
            out += String("!UnknownStep,");
        }
    }
    return out;
}

/** One row: the steps that are asked, and what java answered to them. */
struct WhatJavaAnswered
{
    const char* steps;

    const char* answers;
};

static const WhatJavaAnswered JAVA_ANSWERED_OF_A_MAP[] = {
    { "sz;em;fk;lk;ck:1;cv:1;g:1;rm:1", "0,true,!NoSuchElementException,!NoSuchElementException,false,false,~,~," },
    { "cl;sz;em", "-,0,true," },
    { "p:1=10", "~," },
    { "p:1=10;sz;em;fk;lk;g:1;ck:1;cv:10;cv:11;cv:1", "~,1,false,1,1,10,true,true,false,false," },
    { "p:1=10;p:1=20;g:1;sz;fk;lk", "~,10,20,1,1,1," },
    { "p:1=10;p:1=~;g:1;sz", "~,!NullPointerException,10,1," },
    { "p:2=20;p:1=10;p:3=30;fk;lk;sz;ck:2;ck:4", "~,~,~,1,3,3,true,false," },
    { "p:5=50;p:4=40;p:3=30;p:2=20;p:1=10;fk;lk;sz", "~,~,~,~,~,1,5,5," },
    { "p:1=10;p:2=20;p:3=30;p:4=40;p:5=50;fk;lk;sz", "~,~,~,~,~,1,5,5," },
    { "p:1=7;p:2=7;cv:7;cv:8;sz", "~,~,true,false,2," },
    { "p:1=10;rm:1;sz;em;g:1;ck:1;cv:10;fk", "~,10,0,true,~,false,false,!NoSuchElementException," },
    { "p:1=10;p:2=20;rm:1;fk;lk;sz;g:2", "~,~,10,2,2,1,20," },
    { "p:1=10;rm:2;sz;g:1", "~,~,1,10," },
    { "p:1=10;p:2=20;rm:2;rm:1;sz;em;fk", "~,~,20,10,0,true,!NoSuchElementException," },
    { "p:1=10;p:2=20;cl;sz;em;fk;lk;g:1;cv:10", "~,~,-,0,true,!NoSuchElementException,!NoSuchElementException,~,false," },
    { "p:~=10", "!NullPointerException," },
    { "p:1=~", "!NullPointerException," },
    { "p:1=10;p:~=20;sz", "~,!NullPointerException,1," },
    { "p:1=10;p:1=~;sz;g:1", "~,!NullPointerException,1,10," },
    { "g:~", "!NullPointerException," },
    { "rm:~", "!NullPointerException," },
    { "ck:~", "!NullPointerException," },
    { "cv:~", "!NullPointerException," },
    { "p:1=10;g:~;sz", "~,!NullPointerException,1," },
    { "p:1=10;cv:~;sz", "~,!NullPointerException,1," },
    { "px", "!ClassCastException," },
    { "p:1=10;px;sz;fk", "~,!ClassCastException,1,1," },
    { "gx", "~," },
    { "p:1=10;gx;sz", "~,!ClassCastException,1," },
    { "ckx", "false," },
    { "p:1=10;ckx;sz", "~,!ClassCastException,1," },
    { "rmx", "~," },
    { "p:1=10;rmx;sz", "~,!ClassCastException,1," },
    { "cvx", "false," },
    { "p:1=10;cvx;sz", "~,false,1," },
};

/**
 * Every row of the table above, asked of this map in the order java was
 * asked. The table was printed by a java program that put the very same
 * questions to java.util.concurrent.ConcurrentSkipListMap itself, so a row
 * that disagrees is a place where this map and that one part company.
 */
TEST(SkipListTest, WhatJavaAnswersOfAMap)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_MAP) /
            sizeof(JAVA_ANSWERED_OF_A_MAP[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfAMap(JAVA_ANSWERED_OF_A_MAP[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_MAP[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_MAP[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED_OF_A_MAP[i].answers;
    }
}

static const WhatJavaAnswered JAVA_ANSWERED_OF_A_SET[] = {
    { "sz;em;sf;sl;co:1;ro:1", "0,true,!NoSuchElementException,!NoSuchElementException,false,false," },
    { "cl;sz;em", "-,0,true," },
    { "a:1", "true," },
    { "a:1;sz;em;sf;sl;co:1;co:2", "true,1,false,1,1,true,false," },
    { "a:1;a:1;sz;sf;sl", "true,false,1,1,1," },
    { "a:2;a:1;a:3;sf;sl;sz;co:1;co:2;co:3;co:4", "true,true,true,1,3,3,true,true,true,false," },
    { "a:5;a:4;a:3;a:2;a:1;sf;sl;sz", "true,true,true,true,true,1,5,5," },
    { "a:1;ro:1;sz;em;sf;co:1", "true,true,0,true,!NoSuchElementException,false," },
    { "a:1;a:2;ro:1;sf;sl;sz", "true,true,true,2,2,1," },
    { "a:1;ro:2;sz;co:1", "true,false,1,true," },
    { "a:1;a:2;ro:2;ro:1;sz;em;sf", "true,true,true,true,0,true,!NoSuchElementException," },
    { "a:1;a:2;cl;sz;em;sf;sl", "true,true,-,0,true,!NoSuchElementException,!NoSuchElementException," },
    { "a:~", "!NullPointerException," },
    { "a:1;a:~;sz", "true,!NullPointerException,1," },
    { "co:~", "!NullPointerException," },
    { "ro:~", "!NullPointerException," },
    { "a:1;co:~;sz", "true,!NullPointerException,1," },
    { "ax", "!ClassCastException," },
    { "a:1;ax;sz;sf", "true,!ClassCastException,1,1," },
    { "cox", "false," },
    { "a:1;cox;sz", "true,!ClassCastException,1," },
    { "rox", "false," },
    { "a:1;rox;sz", "true,!ClassCastException,1," },
};

/**
 * The same, for the set.
 */
TEST(SkipListTest, WhatJavaAnswersOfASet)
{
    Integer rows = (Integer)(sizeof(JAVA_ANSWERED_OF_A_SET) /
            sizeof(JAVA_ANSWERED_OF_A_SET[0]));
    for (Integer i = 0; i < rows; i++) {
        String got = AskOfASet(JAVA_ANSWERED_OF_A_SET[i].steps);
        EXPECT_TRUE(got.Equals(JAVA_ANSWERED_OF_A_SET[i].answers))
                << "asked: " << JAVA_ANSWERED_OF_A_SET[i].steps
                << " got: " << got.string()
                << " wanted: " << JAVA_ANSWERED_OF_A_SET[i].answers;
    }
}

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
