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

    static ICopyOnWriteArrayList* sList;
    static Integer sTimes;
};

ICopyOnWriteArrayList* Putter::sList = nullptr;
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

    static ICopyOnWriteArrayList* sList;
    static Integer sRounds;
    static Boolean sEmptyAllowed;
    static std::atomic<Integer> sWalks;
    static std::atomic<Integer> sBroken;
};

ICopyOnWriteArrayList* Walker::sList = nullptr;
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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
