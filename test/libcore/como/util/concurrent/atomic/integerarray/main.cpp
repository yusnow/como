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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
