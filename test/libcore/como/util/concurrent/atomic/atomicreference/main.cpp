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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
