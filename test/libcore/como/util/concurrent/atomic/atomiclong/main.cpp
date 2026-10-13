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

#include <como/core/Thread.h>
#include "como.core.INumber.h"
#include "como.core.IInteger.h"
#include "como.core.ILong.h"
#include "como.util.concurrent.atomic.CAtomicLong.h"
#include "como.util.concurrent.atomic.IAtomicLong.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::IObject;
using como::core::INumber;
using como::core::IInteger;
using como::core::ILong;
using como::core::Thread;
using como::util::concurrent::atomic::CAtomicLong;
using como::util::concurrent::atomic::IAtomicLong;
using como::util::concurrent::atomic::IID_IAtomicLong;

TEST(AtomicLongTest, ConstructWithInitialValueTest)
{
    AutoPtr<IAtomicLong> atomic;
    ECode ec = CAtomicLong::New(46LL, IID_IAtomicLong, (IInterface**)&atomic);
    EXPECT_EQ(NOERROR, ec);
    Long v;
    atomic->Get(v);
    EXPECT_EQ(46LL, v);
}

TEST(AtomicLongTest, ConstructWithoutInitialValueTest)
{
    AutoPtr<IAtomicLong> atomic;
    ECode ec = CAtomicLong::New(IID_IAtomicLong, (IInterface**)&atomic);
    EXPECT_EQ(NOERROR, ec);
    Long v;
    atomic->Get(v);
    EXPECT_EQ(0LL, v);
}

TEST(AtomicLongTest, SetGetTest)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(IID_IAtomicLong, (IInterface**)&atomic);
    Long v;
    atomic->Set(-9223372036854775807LL);
    atomic->Get(v);
    EXPECT_EQ(-9223372036854775807LL, v);

    atomic->Set(0LL);
    atomic->Get(v);
    EXPECT_EQ(0LL, v);
}

TEST(AtomicLongTest, LzaySetTest)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(IID_IAtomicLong, (IInterface**)&atomic);
    ECode ec = atomic->LzaySet(46LL);
    EXPECT_EQ(NOERROR, ec);
    Long v;
    atomic->Get(v);
    EXPECT_EQ(46LL, v);
}

TEST(AtomicLongTest, GetAndSetTest)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(46LL, IID_IAtomicLong, (IInterface**)&atomic);
    Long prev;
    atomic->GetAndSet(9LL, prev);
    EXPECT_EQ(46LL, prev);
    Long v;
    atomic->Get(v);
    EXPECT_EQ(9LL, v);
}

TEST(AtomicLongTest, CompareAndSetTest)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(46LL, IID_IAtomicLong, (IInterface**)&atomic);

    Boolean succeeded = false;
    atomic->CompareAndSet(46LL, 9LL, &succeeded);
    EXPECT_TRUE(succeeded);
    Long v;
    atomic->Get(v);
    EXPECT_EQ(9LL, v);

    succeeded = true;
    atomic->CompareAndSet(46LL, 9LL, &succeeded);
    EXPECT_FALSE(succeeded);
    atomic->Get(v);
    EXPECT_EQ(9LL, v);

    // A null out parameter must be accepted
    EXPECT_EQ(NOERROR, atomic->CompareAndSet(9LL, 46LL));
    atomic->Get(v);
    EXPECT_EQ(46LL, v);
}

TEST(AtomicLongTest, WeakCompareAndSetTest)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(46LL, IID_IAtomicLong, (IInterface**)&atomic);

    Boolean succeeded = false;
    atomic->WeakCompareAndSet(46LL, 9LL, &succeeded);
    EXPECT_TRUE(succeeded);
    Long v;
    atomic->Get(v);
    EXPECT_EQ(9LL, v);

    succeeded = true;
    atomic->WeakCompareAndSet(46LL, 9LL, &succeeded);
    EXPECT_FALSE(succeeded);
    atomic->Get(v);
    EXPECT_EQ(9LL, v);
}

TEST(AtomicLongTest, IncrementAndGetTest)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(46LL, IID_IAtomicLong, (IInterface**)&atomic);
    Long v;
    atomic->IncrementAndGet(v);
    EXPECT_EQ(47LL, v);
    atomic->Get(v);
    EXPECT_EQ(47LL, v);
}

TEST(AtomicLongTest, DecrementAndGetTest)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(46LL, IID_IAtomicLong, (IInterface**)&atomic);
    Long v;
    atomic->DecrementAndGet(v);
    EXPECT_EQ(45LL, v);
    atomic->Get(v);
    EXPECT_EQ(45LL, v);
}

TEST(AtomicLongTest, GetAndIncrementTest)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(46LL, IID_IAtomicLong, (IInterface**)&atomic);
    Long prev;
    atomic->GetAndIncrement(prev);
    EXPECT_EQ(46LL, prev);
    Long v;
    atomic->Get(v);
    EXPECT_EQ(47LL, v);
}

TEST(AtomicLongTest, GetAndDecrementTest)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(46LL, IID_IAtomicLong, (IInterface**)&atomic);
    Long prev;
    atomic->GetAndDecrement(prev);
    EXPECT_EQ(46LL, prev);
    Long v;
    atomic->Get(v);
    EXPECT_EQ(45LL, v);
}

TEST(AtomicLongTest, AddAndGetTest)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(46LL, IID_IAtomicLong, (IInterface**)&atomic);
    Long v;
    atomic->AddAndGet(10LL, v);
    EXPECT_EQ(56LL, v);
    atomic->AddAndGet(-6LL, v);
    EXPECT_EQ(50LL, v);
    atomic->Get(v);
    EXPECT_EQ(50LL, v);
}

TEST(AtomicLongTest, GetAndAddTest)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(46LL, IID_IAtomicLong, (IInterface**)&atomic);
    Long prev;
    atomic->GetAndAdd(10LL, prev);
    EXPECT_EQ(46LL, prev);
    Long v;
    atomic->Get(v);
    EXPECT_EQ(56LL, v);

    atomic->GetAndAdd(-6LL, prev);
    EXPECT_EQ(56LL, prev);
    atomic->Get(v);
    EXPECT_EQ(50LL, v);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       AtomicLongTest.java
//
// testConstructor, testConstructor2, testCompareAndSetInMultipleThreads,
// testToString, testIntValue, testLongValue, testFloatValue,
// testDoubleValue. jsr166's VALUES is
// { Long.MIN_VALUE, Integer.MIN_VALUE, -1, 0, 1, 42, Integer.MAX_VALUE,
//   Long.MAX_VALUE } and is kept here. Every expectation was read off a JDK
// on this machine.
//
// testSerialization is not carried over: there is no serialization here.
//--------------------------------------------------------------------------

static const Long LONG_VALUES[] = {
    ILong::MIN_VALUE, (Long)IInteger::MIN_VALUE, -1LL, 0LL, 1LL, 42LL,
    (Long)IInteger::MAX_VALUE, ILong::MAX_VALUE,
};

static const Integer LONG_VALUES_NUMBER =
        sizeof(LONG_VALUES) / sizeof(LONG_VALUES[0]);

static AutoPtr<IAtomicLong> NewAtomicLong(
    /* [in] */ Long initialValue)
{
    AutoPtr<IAtomicLong> atomic;
    CAtomicLong::New(initialValue, IID_IAtomicLong, (IInterface**)&atomic);
    return atomic;
}

/** A count is made with the value it is given, and with nothing at all. */
TEST(AtomicLongTest, WhatACountIsMadeWith)
{
    AutoPtr<IAtomicLong> atomic = NewAtomicLong(1LL);
    Long v;
    EXPECT_EQ(NOERROR, atomic->Get(v));
    EXPECT_EQ(1LL, v);

    AutoPtr<IAtomicLong> plain;
    EXPECT_EQ(NOERROR, CAtomicLong::New(IID_IAtomicLong, (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());
    EXPECT_EQ(NOERROR, plain->Get(v));
    EXPECT_EQ(0LL, v);
}

/**
 * What one thread makes of the count is what another waiting for that value
 * sees, and lets that other one in (testCompareAndSetInMultipleThreads).
 */
TEST(AtomicLongTest, WhatOneThreadMakesOfItLetsAnotherIn)
{
    class _Thread
        : public Thread
    {
    public:
        _Thread(
            /* [in] */ IAtomicLong* atomic)
            : mAtomic(atomic)
        {}

        ECode Run() override
        {
            Boolean done = false;
            while (!done) {
                mAtomic->CompareAndSet(2LL, 3LL, &done);
                Thread::Yield();
            }
            return NOERROR;
        }

    private:
        IAtomicLong* mAtomic;
    };

    AutoPtr<IAtomicLong> atomic = NewAtomicLong(1LL);

    AutoPtr<_Thread> worker = new _Thread(atomic);
    worker->Constructor();
    ASSERT_EQ(NOERROR, worker->Start());

    Boolean done = false;
    EXPECT_EQ(NOERROR, atomic->CompareAndSet(1LL, 2LL, &done));
    EXPECT_TRUE(done);

    EXPECT_EQ(NOERROR, worker->Join(10000));

    Long v;
    EXPECT_EQ(NOERROR, atomic->Get(v));
    EXPECT_EQ(3LL, v);
}

/** What is said of a count is the number itself (testToString). */
TEST(AtomicLongTest, WhatIsSaidOfACount)
{
    AutoPtr<IAtomicLong> atomic = NewAtomicLong(0LL);
    AutoPtr<IObject> said = IObject::Probe(atomic);
    ASSERT_NE(nullptr, said.Get());

    String desc;
    EXPECT_EQ(NOERROR, said->ToString(desc));
    EXPECT_STREQ("0", desc.string());

    for (Integer i = 0; i < LONG_VALUES_NUMBER; i++) {
        EXPECT_EQ(NOERROR, atomic->Set(LONG_VALUES[i]));
        EXPECT_EQ(NOERROR, said->ToString(desc));
        EXPECT_STREQ(String::Format("%lld", LONG_VALUES[i]).string(),
                desc.string());
    }
}

/** What a count says it is, as each of the numbers. */
TEST(AtomicLongTest, WhatACountSaysItIs)
{
    AutoPtr<IAtomicLong> atomic = NewAtomicLong(0LL);
    AutoPtr<INumber> number = INumber::Probe(atomic);
    ASSERT_NE(nullptr, number.Get());

    Integer iv;
    Long lv;
    Float fv;
    Double dv;
    EXPECT_EQ(NOERROR, number->IntegerValue(iv));
    EXPECT_EQ(NOERROR, number->LongValue(lv));
    EXPECT_EQ(NOERROR, number->FloatValue(fv));
    EXPECT_EQ(NOERROR, number->DoubleValue(dv));
    EXPECT_EQ(0, iv);
    EXPECT_EQ(0LL, lv);
    EXPECT_FLOAT_EQ(0.0f, fv);
    EXPECT_DOUBLE_EQ(0.0, dv);

    for (Integer i = 0; i < LONG_VALUES_NUMBER; i++) {
        EXPECT_EQ(NOERROR, atomic->Set(LONG_VALUES[i]));
        EXPECT_EQ(NOERROR, number->IntegerValue(iv));
        EXPECT_EQ(NOERROR, number->LongValue(lv));
        EXPECT_EQ(NOERROR, number->FloatValue(fv));
        EXPECT_EQ(NOERROR, number->DoubleValue(dv));
        EXPECT_EQ((Integer)LONG_VALUES[i], iv);
        EXPECT_EQ(LONG_VALUES[i], lv);
        EXPECT_FLOAT_EQ((Float)LONG_VALUES[i], fv);
        EXPECT_DOUBLE_EQ((Double)LONG_VALUES[i], dv);
    }
}

/**
 * Adding and taking away run off either end the way a Java long does: the
 * count wraps round rather than being refused or changed into something the
 * type cannot hold.
 */
TEST(AtomicLongTest, WhatACountDoesAtEitherEnd)
{
    AutoPtr<IAtomicLong> atomic = NewAtomicLong(ILong::MAX_VALUE);
    Long v;
    EXPECT_EQ(NOERROR, atomic->IncrementAndGet(v));
    EXPECT_EQ(ILong::MIN_VALUE, v);

    EXPECT_EQ(NOERROR, atomic->DecrementAndGet(v));
    EXPECT_EQ(ILong::MAX_VALUE, v);

    Long prev;
    EXPECT_EQ(NOERROR, atomic->GetAndAdd(2LL, prev));
    EXPECT_EQ(ILong::MAX_VALUE, prev);
    EXPECT_EQ(NOERROR, atomic->Get(v));
    EXPECT_EQ(ILong::MIN_VALUE + 1LL, v);
}
