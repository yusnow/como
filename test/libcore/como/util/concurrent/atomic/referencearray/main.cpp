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

ECode Main(Array<String>& args)
{
    testing::InitGoogleTest(args);
    ECode ec = RUN_ALL_TESTS() == 0 ? NOERROR : E_FAILED_EXCEPTION;
    return ec;
}
