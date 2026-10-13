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
#include "como.util.concurrent.atomic.CAtomicInteger.h"
#include "como.util.concurrent.atomic.IAtomicInteger.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::IObject;
using como::core::INumber;
using como::core::IInteger;
using como::core::Thread;
using como::util::concurrent::atomic::CAtomicInteger;
using como::util::concurrent::atomic::IAtomicInteger;
using como::util::concurrent::atomic::IID_IAtomicInteger;

TEST(AtomicIntegerTest, AtomicIntegerGetTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(46, IID_IAtomicInteger, (IInterface**)&atomic);
    Integer v;
    atomic->Get(v);
    EXPECT_EQ(46, v);
}

TEST(AtomicIntegerTest, AtomicIntegerSetTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(9, IID_IAtomicInteger, (IInterface**)&atomic);
    Integer v;
    atomic->Get(v);
    EXPECT_EQ(9, v);
    atomic->Set(46);
    atomic->Get(v);
    EXPECT_EQ(46, v);
}

TEST(AtomicIntegerTest, AtomicIntegerCompareAndSetTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(9, IID_IAtomicInteger, (IInterface**)&atomic);
    Integer v;
    atomic->Get(v);
    EXPECT_EQ(9, v);
    Boolean succeeded;
    atomic->CompareAndSet(9, 46, &succeeded);
    atomic->Get(v);
    EXPECT_EQ(46, v);
}

TEST(AtomicIntegerTest, AtomicIntegerConstructWithoutInitialValueTest)
{
    AutoPtr<IAtomicInteger> atomic;
    ECode ec = CAtomicInteger::New(IID_IAtomicInteger, (IInterface**)&atomic);
    EXPECT_EQ(NOERROR, ec);
    Integer v;
    atomic->Get(v);
    EXPECT_EQ(0, v);
}

TEST(AtomicIntegerTest, AtomicIntegerLzaySetTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(IID_IAtomicInteger, (IInterface**)&atomic);
    ECode ec = atomic->LzaySet(46);
    EXPECT_EQ(NOERROR, ec);
    Integer v;
    atomic->Get(v);
    EXPECT_EQ(46, v);
}

TEST(AtomicIntegerTest, AtomicIntegerGetAndSetTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(46, IID_IAtomicInteger, (IInterface**)&atomic);
    Integer prev;
    atomic->GetAndSet(9, prev);
    EXPECT_EQ(46, prev);
    Integer v;
    atomic->Get(v);
    EXPECT_EQ(9, v);
}

TEST(AtomicIntegerTest, AtomicIntegerCompareAndSetMismatchTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(46, IID_IAtomicInteger, (IInterface**)&atomic);
    Boolean succeeded = true;
    atomic->CompareAndSet(9, 100, &succeeded);
    EXPECT_FALSE(succeeded);
    Integer v;
    atomic->Get(v);
    EXPECT_EQ(46, v);

    // A null out parameter must be accepted
    EXPECT_EQ(NOERROR, atomic->CompareAndSet(46, 9));
    atomic->Get(v);
    EXPECT_EQ(9, v);
}

TEST(AtomicIntegerTest, AtomicIntegerWeakCompareAndSetTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(46, IID_IAtomicInteger, (IInterface**)&atomic);
    Boolean succeeded = false;
    atomic->WeakCompareAndSet(46, 9, &succeeded);
    EXPECT_TRUE(succeeded);
    Integer v;
    atomic->Get(v);
    EXPECT_EQ(9, v);

    succeeded = true;
    atomic->WeakCompareAndSet(46, 100, &succeeded);
    EXPECT_FALSE(succeeded);
    atomic->Get(v);
    EXPECT_EQ(9, v);
}

TEST(AtomicIntegerTest, AtomicIntegerIncrementAndGetTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(46, IID_IAtomicInteger, (IInterface**)&atomic);
    Integer v;
    atomic->IncrementAndGet(v);
    EXPECT_EQ(47, v);
    atomic->Get(v);
    EXPECT_EQ(47, v);
}

TEST(AtomicIntegerTest, AtomicIntegerDecrementAndGetTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(46, IID_IAtomicInteger, (IInterface**)&atomic);
    Integer v;
    atomic->DecrementAndGet(v);
    EXPECT_EQ(45, v);
    atomic->Get(v);
    EXPECT_EQ(45, v);
}

TEST(AtomicIntegerTest, AtomicIntegerGetAndIncrementTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(46, IID_IAtomicInteger, (IInterface**)&atomic);
    Integer prev;
    atomic->GetAndIncrement(prev);
    EXPECT_EQ(46, prev);
    Integer v;
    atomic->Get(v);
    EXPECT_EQ(47, v);
}

TEST(AtomicIntegerTest, AtomicIntegerGetAndDecrementTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(46, IID_IAtomicInteger, (IInterface**)&atomic);
    Integer prev;
    atomic->GetAndDecrement(prev);
    EXPECT_EQ(46, prev);
    Integer v;
    atomic->Get(v);
    EXPECT_EQ(45, v);
}

TEST(AtomicIntegerTest, AtomicIntegerAddAndGetTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(46, IID_IAtomicInteger, (IInterface**)&atomic);
    Integer v;
    atomic->AddAndGet(10, v);
    EXPECT_EQ(56, v);
    atomic->AddAndGet(-6, v);
    EXPECT_EQ(50, v);
    atomic->Get(v);
    EXPECT_EQ(50, v);
}

TEST(AtomicIntegerTest, AtomicIntegerGetAndAddTest)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(46, IID_IAtomicInteger, (IInterface**)&atomic);
    Integer prev;
    atomic->GetAndAdd(10, prev);
    EXPECT_EQ(46, prev);
    Integer v;
    atomic->Get(v);
    EXPECT_EQ(56, v);

    atomic->GetAndAdd(-6, prev);
    EXPECT_EQ(56, prev);
    atomic->Get(v);
    EXPECT_EQ(50, v);
}

int main(int argc, char **argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}//--------------------------------------------------------------------------
// Carried over from jsr166-tests:
//
//   /home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166/
//       AtomicIntegerTest.java
//
// testConstructor, testConstructor2, testCompareAndSetInMultipleThreads,
// testToString, testIntValue, testLongValue, testFloatValue,
// testDoubleValue. jsr166's VALUES is
// { Integer.MIN_VALUE, -1, 0, 1, 42, Integer.MAX_VALUE } and is kept here.
// Every expectation was read off a JDK on this machine.
//
// testSerialization is not carried over: there is no serialization here.
//--------------------------------------------------------------------------

static const Integer VALUES[] = {
    IInteger::MIN_VALUE, -1, 0, 1, 42, IInteger::MAX_VALUE,
};

static const Integer VALUES_NUMBER = sizeof(VALUES) / sizeof(VALUES[0]);

static AutoPtr<IAtomicInteger> NewAtomicInteger(
    /* [in] */ Integer initialValue)
{
    AutoPtr<IAtomicInteger> atomic;
    CAtomicInteger::New(initialValue, IID_IAtomicInteger, (IInterface**)&atomic);
    return atomic;
}

/** A count is made with the value it is given, and with nothing at all. */
TEST(AtomicIntegerTest, WhatACountIsMadeWith)
{
    AutoPtr<IAtomicInteger> atomic = NewAtomicInteger(1);
    Integer v;
    EXPECT_EQ(NOERROR, atomic->Get(v));
    EXPECT_EQ(1, v);

    AutoPtr<IAtomicInteger> plain;
    EXPECT_EQ(NOERROR, CAtomicInteger::New(IID_IAtomicInteger,
            (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());
    EXPECT_EQ(NOERROR, plain->Get(v));
    EXPECT_EQ(0, v);
}

/**
 * What one thread makes of the count is what another waiting for that value
 * sees, and lets that other one in (testCompareAndSetInMultipleThreads).
 */
TEST(AtomicIntegerTest, WhatOneThreadMakesOfItLetsAnotherIn)
{
    class _Thread
        : public Thread
    {
    public:
        _Thread(
            /* [in] */ IAtomicInteger* atomic)
            : mAtomic(atomic)
        {}

        ECode Run() override
        {
            Boolean done = false;
            while (!done) {
                mAtomic->CompareAndSet(2, 3, &done);
                Thread::Yield();
            }
            return NOERROR;
        }

    private:
        IAtomicInteger* mAtomic;
    };

    AutoPtr<IAtomicInteger> atomic = NewAtomicInteger(1);

    AutoPtr<_Thread> worker = new _Thread(atomic);
    worker->Constructor();
    ASSERT_EQ(NOERROR, worker->Start());

    Boolean done = false;
    EXPECT_EQ(NOERROR, atomic->CompareAndSet(1, 2, &done));
    EXPECT_TRUE(done);

    EXPECT_EQ(NOERROR, worker->Join(10000));

    Integer v;
    EXPECT_EQ(NOERROR, atomic->Get(v));
    EXPECT_EQ(3, v);
}

/** What is said of a count is the number itself (testToString). */
TEST(AtomicIntegerTest, WhatIsSaidOfACount)
{
    AutoPtr<IAtomicInteger> atomic = NewAtomicInteger(0);
    AutoPtr<IObject> said = IObject::Probe(atomic);
    ASSERT_NE(nullptr, said.Get());

    String desc;
    EXPECT_EQ(NOERROR, said->ToString(desc));
    EXPECT_STREQ("0", desc.string());

    for (Integer i = 0; i < VALUES_NUMBER; i++) {
        EXPECT_EQ(NOERROR, atomic->Set(VALUES[i]));
        EXPECT_EQ(NOERROR, said->ToString(desc));
        EXPECT_STREQ(String::Format("%d", VALUES[i]).string(), desc.string());
    }
}

/** What a count says it is, as each of the numbers (testIntValue and others). */
TEST(AtomicIntegerTest, WhatACountSaysItIs)
{
    AutoPtr<IAtomicInteger> atomic = NewAtomicInteger(0);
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

    for (Integer i = 0; i < VALUES_NUMBER; i++) {
        EXPECT_EQ(NOERROR, atomic->Set(VALUES[i]));
        EXPECT_EQ(NOERROR, number->IntegerValue(iv));
        EXPECT_EQ(NOERROR, number->LongValue(lv));
        EXPECT_EQ(NOERROR, number->FloatValue(fv));
        EXPECT_EQ(NOERROR, number->DoubleValue(dv));
        EXPECT_EQ(VALUES[i], iv);
        EXPECT_EQ((Long)VALUES[i], lv);
        EXPECT_FLOAT_EQ((Float)VALUES[i], fv);
        EXPECT_DOUBLE_EQ((Double)VALUES[i], dv);
    }
}

/**
 * Adding and taking away run off either end the way a Java int does: the
 * count wraps round rather than being refused or changed into something the
 * type cannot hold.
 */
TEST(AtomicIntegerTest, WhatACountDoesAtEitherEnd)
{
    AutoPtr<IAtomicInteger> atomic = NewAtomicInteger(IInteger::MAX_VALUE);
    Integer v;
    EXPECT_EQ(NOERROR, atomic->IncrementAndGet(v));
    EXPECT_EQ(IInteger::MIN_VALUE, v);

    EXPECT_EQ(NOERROR, atomic->DecrementAndGet(v));
    EXPECT_EQ(IInteger::MAX_VALUE, v);

    EXPECT_EQ(NOERROR, atomic->AddAndGet(2, v));
    EXPECT_EQ(IInteger::MIN_VALUE + 1, v);

    Integer prev;
    EXPECT_EQ(NOERROR, atomic->GetAndAdd(-2, prev));
    EXPECT_EQ(IInteger::MIN_VALUE + 1, prev);
    EXPECT_EQ(NOERROR, atomic->Get(v));
    // One less than the smallest number a Java int holds is the largest one.
    EXPECT_EQ(IInteger::MAX_VALUE, v);
}
