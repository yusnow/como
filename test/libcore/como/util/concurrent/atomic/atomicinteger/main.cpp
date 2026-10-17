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
#include <cstdlib>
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

static const struct {
    const char* spec;
    const char* ask;
    const char* answer;
} AI63_ROWS[] = {
    { "new", "get", "0" },
    { "new", "do:set:9", "done" },
    { "new", "do:set:-1", "done" },
    { "new", "do:set:2147483647", "done" },
    { "new", "do:set:-2147483648", "done" },
    { "new", "do:lz:9", "done" },
    { "new", "do:gas:9", "0" },
    { "new", "do:cas:5,9", "false" },
    { "new", "do:cas:6,9", "false" },
    { "new", "do:cas:0,1", "true" },
    { "new", "do:wcas:5,9", "false" },
    { "new", "do:wcas:6,9", "false" },
    { "new", "do:gai", "0" },
    { "new", "do:ig", "1" },
    { "new", "do:gad", "0" },
    { "new", "do:dg", "-1" },
    { "new", "do:gaa:9", "0" },
    { "new", "do:gaa:-9", "0" },
    { "new", "do:gaa:2147483647", "0" },
    { "new", "do:aag:9", "9" },
    { "new", "do:aag:-9", "-9" },
    { "new", "do:aag:2147483647", "2147483647" },
    { "new", "do:aag:-2147483648", "-2147483648" },
    { "new:0", "get", "0" },
    { "new:0", "do:set:9", "done" },
    { "new:0", "do:set:-1", "done" },
    { "new:0", "do:set:2147483647", "done" },
    { "new:0", "do:set:-2147483648", "done" },
    { "new:0", "do:lz:9", "done" },
    { "new:0", "do:gas:9", "0" },
    { "new:0", "do:cas:5,9", "false" },
    { "new:0", "do:cas:6,9", "false" },
    { "new:0", "do:cas:0,1", "true" },
    { "new:0", "do:wcas:5,9", "false" },
    { "new:0", "do:wcas:6,9", "false" },
    { "new:0", "do:gai", "0" },
    { "new:0", "do:ig", "1" },
    { "new:0", "do:gad", "0" },
    { "new:0", "do:dg", "-1" },
    { "new:0", "do:gaa:9", "0" },
    { "new:0", "do:gaa:-9", "0" },
    { "new:0", "do:gaa:2147483647", "0" },
    { "new:0", "do:aag:9", "9" },
    { "new:0", "do:aag:-9", "-9" },
    { "new:0", "do:aag:2147483647", "2147483647" },
    { "new:0", "do:aag:-2147483648", "-2147483648" },
    { "new:1", "get", "1" },
    { "new:1", "do:set:9", "done" },
    { "new:1", "do:set:-1", "done" },
    { "new:1", "do:set:2147483647", "done" },
    { "new:1", "do:set:-2147483648", "done" },
    { "new:1", "do:lz:9", "done" },
    { "new:1", "do:gas:9", "1" },
    { "new:1", "do:cas:5,9", "false" },
    { "new:1", "do:cas:6,9", "false" },
    { "new:1", "do:cas:0,1", "false" },
    { "new:1", "do:wcas:5,9", "false" },
    { "new:1", "do:wcas:6,9", "false" },
    { "new:1", "do:gai", "1" },
    { "new:1", "do:ig", "2" },
    { "new:1", "do:gad", "1" },
    { "new:1", "do:dg", "0" },
    { "new:1", "do:gaa:9", "1" },
    { "new:1", "do:gaa:-9", "1" },
    { "new:1", "do:gaa:2147483647", "1" },
    { "new:1", "do:aag:9", "10" },
    { "new:1", "do:aag:-9", "-8" },
    { "new:1", "do:aag:2147483647", "-2147483648" },
    { "new:1", "do:aag:-2147483648", "-2147483647" },
    { "new:-1", "get", "-1" },
    { "new:-1", "do:set:9", "done" },
    { "new:-1", "do:set:-1", "done" },
    { "new:-1", "do:set:2147483647", "done" },
    { "new:-1", "do:set:-2147483648", "done" },
    { "new:-1", "do:lz:9", "done" },
    { "new:-1", "do:gas:9", "-1" },
    { "new:-1", "do:cas:5,9", "false" },
    { "new:-1", "do:cas:6,9", "false" },
    { "new:-1", "do:cas:0,1", "false" },
    { "new:-1", "do:wcas:5,9", "false" },
    { "new:-1", "do:wcas:6,9", "false" },
    { "new:-1", "do:gai", "-1" },
    { "new:-1", "do:ig", "0" },
    { "new:-1", "do:gad", "-1" },
    { "new:-1", "do:dg", "-2" },
    { "new:-1", "do:gaa:9", "-1" },
    { "new:-1", "do:gaa:-9", "-1" },
    { "new:-1", "do:gaa:2147483647", "-1" },
    { "new:-1", "do:aag:9", "8" },
    { "new:-1", "do:aag:-9", "-10" },
    { "new:-1", "do:aag:2147483647", "2147483646" },
    { "new:-1", "do:aag:-2147483648", "2147483647" },
    { "new:9", "get", "9" },
    { "new:9", "do:set:9", "done" },
    { "new:9", "do:set:-1", "done" },
    { "new:9", "do:set:2147483647", "done" },
    { "new:9", "do:set:-2147483648", "done" },
    { "new:9", "do:lz:9", "done" },
    { "new:9", "do:gas:9", "9" },
    { "new:9", "do:cas:5,9", "false" },
    { "new:9", "do:cas:6,9", "false" },
    { "new:9", "do:cas:0,1", "false" },
    { "new:9", "do:wcas:5,9", "false" },
    { "new:9", "do:wcas:6,9", "false" },
    { "new:9", "do:gai", "9" },
    { "new:9", "do:ig", "10" },
    { "new:9", "do:gad", "9" },
    { "new:9", "do:dg", "8" },
    { "new:9", "do:gaa:9", "9" },
    { "new:9", "do:gaa:-9", "9" },
    { "new:9", "do:gaa:2147483647", "9" },
    { "new:9", "do:aag:9", "18" },
    { "new:9", "do:aag:-9", "0" },
    { "new:9", "do:aag:2147483647", "-2147483640" },
    { "new:9", "do:aag:-2147483648", "-2147483639" },
    { "new:100", "get", "100" },
    { "new:100", "do:set:9", "done" },
    { "new:100", "do:set:-1", "done" },
    { "new:100", "do:set:2147483647", "done" },
    { "new:100", "do:set:-2147483648", "done" },
    { "new:100", "do:lz:9", "done" },
    { "new:100", "do:gas:9", "100" },
    { "new:100", "do:cas:5,9", "false" },
    { "new:100", "do:cas:6,9", "false" },
    { "new:100", "do:cas:0,1", "false" },
    { "new:100", "do:wcas:5,9", "false" },
    { "new:100", "do:wcas:6,9", "false" },
    { "new:100", "do:gai", "100" },
    { "new:100", "do:ig", "101" },
    { "new:100", "do:gad", "100" },
    { "new:100", "do:dg", "99" },
    { "new:100", "do:gaa:9", "100" },
    { "new:100", "do:gaa:-9", "100" },
    { "new:100", "do:gaa:2147483647", "100" },
    { "new:100", "do:aag:9", "109" },
    { "new:100", "do:aag:-9", "91" },
    { "new:100", "do:aag:2147483647", "-2147483549" },
    { "new:100", "do:aag:-2147483648", "-2147483548" },
    { "new:2147483647", "get", "2147483647" },
    { "new:2147483647", "do:set:9", "done" },
    { "new:2147483647", "do:set:-1", "done" },
    { "new:2147483647", "do:set:2147483647", "done" },
    { "new:2147483647", "do:set:-2147483648", "done" },
    { "new:2147483647", "do:lz:9", "done" },
    { "new:2147483647", "do:gas:9", "2147483647" },
    { "new:2147483647", "do:cas:5,9", "false" },
    { "new:2147483647", "do:cas:6,9", "false" },
    { "new:2147483647", "do:cas:0,1", "false" },
    { "new:2147483647", "do:wcas:5,9", "false" },
    { "new:2147483647", "do:wcas:6,9", "false" },
    { "new:2147483647", "do:gai", "2147483647" },
    { "new:2147483647", "do:ig", "-2147483648" },
    { "new:2147483647", "do:gad", "2147483647" },
    { "new:2147483647", "do:dg", "2147483646" },
    { "new:2147483647", "do:gaa:9", "2147483647" },
    { "new:2147483647", "do:gaa:-9", "2147483647" },
    { "new:2147483647", "do:gaa:2147483647", "2147483647" },
    { "new:2147483647", "do:aag:9", "-2147483640" },
    { "new:2147483647", "do:aag:-9", "2147483638" },
    { "new:2147483647", "do:aag:2147483647", "-2" },
    { "new:2147483647", "do:aag:-2147483648", "-1" },
    { "new:-2147483648", "get", "-2147483648" },
    { "new:-2147483648", "do:set:9", "done" },
    { "new:-2147483648", "do:set:-1", "done" },
    { "new:-2147483648", "do:set:2147483647", "done" },
    { "new:-2147483648", "do:set:-2147483648", "done" },
    { "new:-2147483648", "do:lz:9", "done" },
    { "new:-2147483648", "do:gas:9", "-2147483648" },
    { "new:-2147483648", "do:cas:5,9", "false" },
    { "new:-2147483648", "do:cas:6,9", "false" },
    { "new:-2147483648", "do:cas:0,1", "false" },
    { "new:-2147483648", "do:wcas:5,9", "false" },
    { "new:-2147483648", "do:wcas:6,9", "false" },
    { "new:-2147483648", "do:gai", "-2147483648" },
    { "new:-2147483648", "do:ig", "-2147483647" },
    { "new:-2147483648", "do:gad", "-2147483648" },
    { "new:-2147483648", "do:dg", "2147483647" },
    { "new:-2147483648", "do:gaa:9", "-2147483648" },
    { "new:-2147483648", "do:gaa:-9", "-2147483648" },
    { "new:-2147483648", "do:gaa:2147483647", "-2147483648" },
    { "new:-2147483648", "do:aag:9", "-2147483639" },
    { "new:-2147483648", "do:aag:-9", "2147483639" },
    { "new:-2147483648", "do:aag:2147483647", "-1" },
    { "new:-2147483648", "do:aag:-2147483648", "0" },
    { "new:2147483646", "get", "2147483646" },
    { "new:2147483646", "do:set:9", "done" },
    { "new:2147483646", "do:set:-1", "done" },
    { "new:2147483646", "do:set:2147483647", "done" },
    { "new:2147483646", "do:set:-2147483648", "done" },
    { "new:2147483646", "do:lz:9", "done" },
    { "new:2147483646", "do:gas:9", "2147483646" },
    { "new:2147483646", "do:cas:5,9", "false" },
    { "new:2147483646", "do:cas:6,9", "false" },
    { "new:2147483646", "do:cas:0,1", "false" },
    { "new:2147483646", "do:wcas:5,9", "false" },
    { "new:2147483646", "do:wcas:6,9", "false" },
    { "new:2147483646", "do:gai", "2147483646" },
    { "new:2147483646", "do:ig", "2147483647" },
    { "new:2147483646", "do:gad", "2147483646" },
    { "new:2147483646", "do:dg", "2147483645" },
    { "new:2147483646", "do:gaa:9", "2147483646" },
    { "new:2147483646", "do:gaa:-9", "2147483646" },
    { "new:2147483646", "do:gaa:2147483647", "2147483646" },
    { "new:2147483646", "do:aag:9", "-2147483641" },
    { "new:2147483646", "do:aag:-9", "2147483637" },
    { "new:2147483646", "do:aag:2147483647", "-3" },
    { "new:2147483646", "do:aag:-2147483648", "-2" },
    { "new:-2147483647", "get", "-2147483647" },
    { "new:-2147483647", "do:set:9", "done" },
    { "new:-2147483647", "do:set:-1", "done" },
    { "new:-2147483647", "do:set:2147483647", "done" },
    { "new:-2147483647", "do:set:-2147483648", "done" },
    { "new:-2147483647", "do:lz:9", "done" },
    { "new:-2147483647", "do:gas:9", "-2147483647" },
    { "new:-2147483647", "do:cas:5,9", "false" },
    { "new:-2147483647", "do:cas:6,9", "false" },
    { "new:-2147483647", "do:cas:0,1", "false" },
    { "new:-2147483647", "do:wcas:5,9", "false" },
    { "new:-2147483647", "do:wcas:6,9", "false" },
    { "new:-2147483647", "do:gai", "-2147483647" },
    { "new:-2147483647", "do:ig", "-2147483646" },
    { "new:-2147483647", "do:gad", "-2147483647" },
    { "new:-2147483647", "do:dg", "-2147483648" },
    { "new:-2147483647", "do:gaa:9", "-2147483647" },
    { "new:-2147483647", "do:gaa:-9", "-2147483647" },
    { "new:-2147483647", "do:gaa:2147483647", "-2147483647" },
    { "new:-2147483647", "do:aag:9", "-2147483638" },
    { "new:-2147483647", "do:aag:-9", "2147483640" },
    { "new:-2147483647", "do:aag:2147483647", "0" },
    { "new:-2147483647", "do:aag:-2147483648", "1" },
    { "new:5;set:9", "get", "9" },
    { "new:5;set:9", "do:set:9", "done" },
    { "new:5;set:9", "do:set:-1", "done" },
    { "new:5;set:9", "do:set:2147483647", "done" },
    { "new:5;set:9", "do:set:-2147483648", "done" },
    { "new:5;set:9", "do:lz:9", "done" },
    { "new:5;set:9", "do:gas:9", "9" },
    { "new:5;set:9", "do:cas:5,9", "false" },
    { "new:5;set:9", "do:cas:6,9", "false" },
    { "new:5;set:9", "do:cas:0,1", "false" },
    { "new:5;set:9", "do:wcas:5,9", "false" },
    { "new:5;set:9", "do:wcas:6,9", "false" },
    { "new:5;set:9", "do:gai", "9" },
    { "new:5;set:9", "do:ig", "10" },
    { "new:5;set:9", "do:gad", "9" },
    { "new:5;set:9", "do:dg", "8" },
    { "new:5;set:9", "do:gaa:9", "9" },
    { "new:5;set:9", "do:gaa:-9", "9" },
    { "new:5;set:9", "do:gaa:2147483647", "9" },
    { "new:5;set:9", "do:aag:9", "18" },
    { "new:5;set:9", "do:aag:-9", "0" },
    { "new:5;set:9", "do:aag:2147483647", "-2147483640" },
    { "new:5;set:9", "do:aag:-2147483648", "-2147483639" },
    { "new:5;set:0", "get", "0" },
    { "new:5;set:0", "do:set:9", "done" },
    { "new:5;set:0", "do:set:-1", "done" },
    { "new:5;set:0", "do:set:2147483647", "done" },
    { "new:5;set:0", "do:set:-2147483648", "done" },
    { "new:5;set:0", "do:lz:9", "done" },
    { "new:5;set:0", "do:gas:9", "0" },
    { "new:5;set:0", "do:cas:5,9", "false" },
    { "new:5;set:0", "do:cas:6,9", "false" },
    { "new:5;set:0", "do:cas:0,1", "true" },
    { "new:5;set:0", "do:wcas:5,9", "false" },
    { "new:5;set:0", "do:wcas:6,9", "false" },
    { "new:5;set:0", "do:gai", "0" },
    { "new:5;set:0", "do:ig", "1" },
    { "new:5;set:0", "do:gad", "0" },
    { "new:5;set:0", "do:dg", "-1" },
    { "new:5;set:0", "do:gaa:9", "0" },
    { "new:5;set:0", "do:gaa:-9", "0" },
    { "new:5;set:0", "do:gaa:2147483647", "0" },
    { "new:5;set:0", "do:aag:9", "9" },
    { "new:5;set:0", "do:aag:-9", "-9" },
    { "new:5;set:0", "do:aag:2147483647", "2147483647" },
    { "new:5;set:0", "do:aag:-2147483648", "-2147483648" },
    { "new:5;set:-1", "get", "-1" },
    { "new:5;set:-1", "do:set:9", "done" },
    { "new:5;set:-1", "do:set:-1", "done" },
    { "new:5;set:-1", "do:set:2147483647", "done" },
    { "new:5;set:-1", "do:set:-2147483648", "done" },
    { "new:5;set:-1", "do:lz:9", "done" },
    { "new:5;set:-1", "do:gas:9", "-1" },
    { "new:5;set:-1", "do:cas:5,9", "false" },
    { "new:5;set:-1", "do:cas:6,9", "false" },
    { "new:5;set:-1", "do:cas:0,1", "false" },
    { "new:5;set:-1", "do:wcas:5,9", "false" },
    { "new:5;set:-1", "do:wcas:6,9", "false" },
    { "new:5;set:-1", "do:gai", "-1" },
    { "new:5;set:-1", "do:ig", "0" },
    { "new:5;set:-1", "do:gad", "-1" },
    { "new:5;set:-1", "do:dg", "-2" },
    { "new:5;set:-1", "do:gaa:9", "-1" },
    { "new:5;set:-1", "do:gaa:-9", "-1" },
    { "new:5;set:-1", "do:gaa:2147483647", "-1" },
    { "new:5;set:-1", "do:aag:9", "8" },
    { "new:5;set:-1", "do:aag:-9", "-10" },
    { "new:5;set:-1", "do:aag:2147483647", "2147483646" },
    { "new:5;set:-1", "do:aag:-2147483648", "2147483647" },
    { "new:5;set:2147483647", "get", "2147483647" },
    { "new:5;set:2147483647", "do:set:9", "done" },
    { "new:5;set:2147483647", "do:set:-1", "done" },
    { "new:5;set:2147483647", "do:set:2147483647", "done" },
    { "new:5;set:2147483647", "do:set:-2147483648", "done" },
    { "new:5;set:2147483647", "do:lz:9", "done" },
    { "new:5;set:2147483647", "do:gas:9", "2147483647" },
    { "new:5;set:2147483647", "do:cas:5,9", "false" },
    { "new:5;set:2147483647", "do:cas:6,9", "false" },
    { "new:5;set:2147483647", "do:cas:0,1", "false" },
    { "new:5;set:2147483647", "do:wcas:5,9", "false" },
    { "new:5;set:2147483647", "do:wcas:6,9", "false" },
    { "new:5;set:2147483647", "do:gai", "2147483647" },
    { "new:5;set:2147483647", "do:ig", "-2147483648" },
    { "new:5;set:2147483647", "do:gad", "2147483647" },
    { "new:5;set:2147483647", "do:dg", "2147483646" },
    { "new:5;set:2147483647", "do:gaa:9", "2147483647" },
    { "new:5;set:2147483647", "do:gaa:-9", "2147483647" },
    { "new:5;set:2147483647", "do:gaa:2147483647", "2147483647" },
    { "new:5;set:2147483647", "do:aag:9", "-2147483640" },
    { "new:5;set:2147483647", "do:aag:-9", "2147483638" },
    { "new:5;set:2147483647", "do:aag:2147483647", "-2" },
    { "new:5;set:2147483647", "do:aag:-2147483648", "-1" },
    { "new:5;set:-2147483648", "get", "-2147483648" },
    { "new:5;set:-2147483648", "do:set:9", "done" },
    { "new:5;set:-2147483648", "do:set:-1", "done" },
    { "new:5;set:-2147483648", "do:set:2147483647", "done" },
    { "new:5;set:-2147483648", "do:set:-2147483648", "done" },
    { "new:5;set:-2147483648", "do:lz:9", "done" },
    { "new:5;set:-2147483648", "do:gas:9", "-2147483648" },
    { "new:5;set:-2147483648", "do:cas:5,9", "false" },
    { "new:5;set:-2147483648", "do:cas:6,9", "false" },
    { "new:5;set:-2147483648", "do:cas:0,1", "false" },
    { "new:5;set:-2147483648", "do:wcas:5,9", "false" },
    { "new:5;set:-2147483648", "do:wcas:6,9", "false" },
    { "new:5;set:-2147483648", "do:gai", "-2147483648" },
    { "new:5;set:-2147483648", "do:ig", "-2147483647" },
    { "new:5;set:-2147483648", "do:gad", "-2147483648" },
    { "new:5;set:-2147483648", "do:dg", "2147483647" },
    { "new:5;set:-2147483648", "do:gaa:9", "-2147483648" },
    { "new:5;set:-2147483648", "do:gaa:-9", "-2147483648" },
    { "new:5;set:-2147483648", "do:gaa:2147483647", "-2147483648" },
    { "new:5;set:-2147483648", "do:aag:9", "-2147483639" },
    { "new:5;set:-2147483648", "do:aag:-9", "2147483639" },
    { "new:5;set:-2147483648", "do:aag:2147483647", "-1" },
    { "new:5;set:-2147483648", "do:aag:-2147483648", "0" },
    { "new:5;lz:9", "get", "9" },
    { "new:5;lz:9", "do:set:9", "done" },
    { "new:5;lz:9", "do:set:-1", "done" },
    { "new:5;lz:9", "do:set:2147483647", "done" },
    { "new:5;lz:9", "do:set:-2147483648", "done" },
    { "new:5;lz:9", "do:lz:9", "done" },
    { "new:5;lz:9", "do:gas:9", "9" },
    { "new:5;lz:9", "do:cas:5,9", "false" },
    { "new:5;lz:9", "do:cas:6,9", "false" },
    { "new:5;lz:9", "do:cas:0,1", "false" },
    { "new:5;lz:9", "do:wcas:5,9", "false" },
    { "new:5;lz:9", "do:wcas:6,9", "false" },
    { "new:5;lz:9", "do:gai", "9" },
    { "new:5;lz:9", "do:ig", "10" },
    { "new:5;lz:9", "do:gad", "9" },
    { "new:5;lz:9", "do:dg", "8" },
    { "new:5;lz:9", "do:gaa:9", "9" },
    { "new:5;lz:9", "do:gaa:-9", "9" },
    { "new:5;lz:9", "do:gaa:2147483647", "9" },
    { "new:5;lz:9", "do:aag:9", "18" },
    { "new:5;lz:9", "do:aag:-9", "0" },
    { "new:5;lz:9", "do:aag:2147483647", "-2147483640" },
    { "new:5;lz:9", "do:aag:-2147483648", "-2147483639" },
    { "new:5;lz:-2147483648", "get", "-2147483648" },
    { "new:5;lz:-2147483648", "do:set:9", "done" },
    { "new:5;lz:-2147483648", "do:set:-1", "done" },
    { "new:5;lz:-2147483648", "do:set:2147483647", "done" },
    { "new:5;lz:-2147483648", "do:set:-2147483648", "done" },
    { "new:5;lz:-2147483648", "do:lz:9", "done" },
    { "new:5;lz:-2147483648", "do:gas:9", "-2147483648" },
    { "new:5;lz:-2147483648", "do:cas:5,9", "false" },
    { "new:5;lz:-2147483648", "do:cas:6,9", "false" },
    { "new:5;lz:-2147483648", "do:cas:0,1", "false" },
    { "new:5;lz:-2147483648", "do:wcas:5,9", "false" },
    { "new:5;lz:-2147483648", "do:wcas:6,9", "false" },
    { "new:5;lz:-2147483648", "do:gai", "-2147483648" },
    { "new:5;lz:-2147483648", "do:ig", "-2147483647" },
    { "new:5;lz:-2147483648", "do:gad", "-2147483648" },
    { "new:5;lz:-2147483648", "do:dg", "2147483647" },
    { "new:5;lz:-2147483648", "do:gaa:9", "-2147483648" },
    { "new:5;lz:-2147483648", "do:gaa:-9", "-2147483648" },
    { "new:5;lz:-2147483648", "do:gaa:2147483647", "-2147483648" },
    { "new:5;lz:-2147483648", "do:aag:9", "-2147483639" },
    { "new:5;lz:-2147483648", "do:aag:-9", "2147483639" },
    { "new:5;lz:-2147483648", "do:aag:2147483647", "-1" },
    { "new:5;lz:-2147483648", "do:aag:-2147483648", "0" },
    { "new:5;gas:9", "get", "9" },
    { "new:5;gas:9", "do:set:9", "done" },
    { "new:5;gas:9", "do:set:-1", "done" },
    { "new:5;gas:9", "do:set:2147483647", "done" },
    { "new:5;gas:9", "do:set:-2147483648", "done" },
    { "new:5;gas:9", "do:lz:9", "done" },
    { "new:5;gas:9", "do:gas:9", "9" },
    { "new:5;gas:9", "do:cas:5,9", "false" },
    { "new:5;gas:9", "do:cas:6,9", "false" },
    { "new:5;gas:9", "do:cas:0,1", "false" },
    { "new:5;gas:9", "do:wcas:5,9", "false" },
    { "new:5;gas:9", "do:wcas:6,9", "false" },
    { "new:5;gas:9", "do:gai", "9" },
    { "new:5;gas:9", "do:ig", "10" },
    { "new:5;gas:9", "do:gad", "9" },
    { "new:5;gas:9", "do:dg", "8" },
    { "new:5;gas:9", "do:gaa:9", "9" },
    { "new:5;gas:9", "do:gaa:-9", "9" },
    { "new:5;gas:9", "do:gaa:2147483647", "9" },
    { "new:5;gas:9", "do:aag:9", "18" },
    { "new:5;gas:9", "do:aag:-9", "0" },
    { "new:5;gas:9", "do:aag:2147483647", "-2147483640" },
    { "new:5;gas:9", "do:aag:-2147483648", "-2147483639" },
    { "new:5;gas:-1", "get", "-1" },
    { "new:5;gas:-1", "do:set:9", "done" },
    { "new:5;gas:-1", "do:set:-1", "done" },
    { "new:5;gas:-1", "do:set:2147483647", "done" },
    { "new:5;gas:-1", "do:set:-2147483648", "done" },
    { "new:5;gas:-1", "do:lz:9", "done" },
    { "new:5;gas:-1", "do:gas:9", "-1" },
    { "new:5;gas:-1", "do:cas:5,9", "false" },
    { "new:5;gas:-1", "do:cas:6,9", "false" },
    { "new:5;gas:-1", "do:cas:0,1", "false" },
    { "new:5;gas:-1", "do:wcas:5,9", "false" },
    { "new:5;gas:-1", "do:wcas:6,9", "false" },
    { "new:5;gas:-1", "do:gai", "-1" },
    { "new:5;gas:-1", "do:ig", "0" },
    { "new:5;gas:-1", "do:gad", "-1" },
    { "new:5;gas:-1", "do:dg", "-2" },
    { "new:5;gas:-1", "do:gaa:9", "-1" },
    { "new:5;gas:-1", "do:gaa:-9", "-1" },
    { "new:5;gas:-1", "do:gaa:2147483647", "-1" },
    { "new:5;gas:-1", "do:aag:9", "8" },
    { "new:5;gas:-1", "do:aag:-9", "-10" },
    { "new:5;gas:-1", "do:aag:2147483647", "2147483646" },
    { "new:5;gas:-1", "do:aag:-2147483648", "2147483647" },
    { "new:5;gai", "get", "6" },
    { "new:5;gai", "do:set:9", "done" },
    { "new:5;gai", "do:set:-1", "done" },
    { "new:5;gai", "do:set:2147483647", "done" },
    { "new:5;gai", "do:set:-2147483648", "done" },
    { "new:5;gai", "do:lz:9", "done" },
    { "new:5;gai", "do:gas:9", "6" },
    { "new:5;gai", "do:cas:5,9", "false" },
    { "new:5;gai", "do:cas:6,9", "true" },
    { "new:5;gai", "do:cas:0,1", "false" },
    { "new:5;gai", "do:wcas:5,9", "false" },
    { "new:5;gai", "do:wcas:6,9", "true" },
    { "new:5;gai", "do:gai", "6" },
    { "new:5;gai", "do:ig", "7" },
    { "new:5;gai", "do:gad", "6" },
    { "new:5;gai", "do:dg", "5" },
    { "new:5;gai", "do:gaa:9", "6" },
    { "new:5;gai", "do:gaa:-9", "6" },
    { "new:5;gai", "do:gaa:2147483647", "6" },
    { "new:5;gai", "do:aag:9", "15" },
    { "new:5;gai", "do:aag:-9", "-3" },
    { "new:5;gai", "do:aag:2147483647", "-2147483643" },
    { "new:5;gai", "do:aag:-2147483648", "-2147483642" },
    { "new:5;ig", "get", "6" },
    { "new:5;ig", "do:set:9", "done" },
    { "new:5;ig", "do:set:-1", "done" },
    { "new:5;ig", "do:set:2147483647", "done" },
    { "new:5;ig", "do:set:-2147483648", "done" },
    { "new:5;ig", "do:lz:9", "done" },
    { "new:5;ig", "do:gas:9", "6" },
    { "new:5;ig", "do:cas:5,9", "false" },
    { "new:5;ig", "do:cas:6,9", "true" },
    { "new:5;ig", "do:cas:0,1", "false" },
    { "new:5;ig", "do:wcas:5,9", "false" },
    { "new:5;ig", "do:wcas:6,9", "true" },
    { "new:5;ig", "do:gai", "6" },
    { "new:5;ig", "do:ig", "7" },
    { "new:5;ig", "do:gad", "6" },
    { "new:5;ig", "do:dg", "5" },
    { "new:5;ig", "do:gaa:9", "6" },
    { "new:5;ig", "do:gaa:-9", "6" },
    { "new:5;ig", "do:gaa:2147483647", "6" },
    { "new:5;ig", "do:aag:9", "15" },
    { "new:5;ig", "do:aag:-9", "-3" },
    { "new:5;ig", "do:aag:2147483647", "-2147483643" },
    { "new:5;ig", "do:aag:-2147483648", "-2147483642" },
    { "new:5;gad", "get", "4" },
    { "new:5;gad", "do:set:9", "done" },
    { "new:5;gad", "do:set:-1", "done" },
    { "new:5;gad", "do:set:2147483647", "done" },
    { "new:5;gad", "do:set:-2147483648", "done" },
    { "new:5;gad", "do:lz:9", "done" },
    { "new:5;gad", "do:gas:9", "4" },
    { "new:5;gad", "do:cas:5,9", "false" },
    { "new:5;gad", "do:cas:6,9", "false" },
    { "new:5;gad", "do:cas:0,1", "false" },
    { "new:5;gad", "do:wcas:5,9", "false" },
    { "new:5;gad", "do:wcas:6,9", "false" },
    { "new:5;gad", "do:gai", "4" },
    { "new:5;gad", "do:ig", "5" },
    { "new:5;gad", "do:gad", "4" },
    { "new:5;gad", "do:dg", "3" },
    { "new:5;gad", "do:gaa:9", "4" },
    { "new:5;gad", "do:gaa:-9", "4" },
    { "new:5;gad", "do:gaa:2147483647", "4" },
    { "new:5;gad", "do:aag:9", "13" },
    { "new:5;gad", "do:aag:-9", "-5" },
    { "new:5;gad", "do:aag:2147483647", "-2147483645" },
    { "new:5;gad", "do:aag:-2147483648", "-2147483644" },
    { "new:5;dg", "get", "4" },
    { "new:5;dg", "do:set:9", "done" },
    { "new:5;dg", "do:set:-1", "done" },
    { "new:5;dg", "do:set:2147483647", "done" },
    { "new:5;dg", "do:set:-2147483648", "done" },
    { "new:5;dg", "do:lz:9", "done" },
    { "new:5;dg", "do:gas:9", "4" },
    { "new:5;dg", "do:cas:5,9", "false" },
    { "new:5;dg", "do:cas:6,9", "false" },
    { "new:5;dg", "do:cas:0,1", "false" },
    { "new:5;dg", "do:wcas:5,9", "false" },
    { "new:5;dg", "do:wcas:6,9", "false" },
    { "new:5;dg", "do:gai", "4" },
    { "new:5;dg", "do:ig", "5" },
    { "new:5;dg", "do:gad", "4" },
    { "new:5;dg", "do:dg", "3" },
    { "new:5;dg", "do:gaa:9", "4" },
    { "new:5;dg", "do:gaa:-9", "4" },
    { "new:5;dg", "do:gaa:2147483647", "4" },
    { "new:5;dg", "do:aag:9", "13" },
    { "new:5;dg", "do:aag:-9", "-5" },
    { "new:5;dg", "do:aag:2147483647", "-2147483645" },
    { "new:5;dg", "do:aag:-2147483648", "-2147483644" },
    { "new:2147483647;gai", "get", "-2147483648" },
    { "new:2147483647;gai", "do:set:9", "done" },
    { "new:2147483647;gai", "do:set:-1", "done" },
    { "new:2147483647;gai", "do:set:2147483647", "done" },
    { "new:2147483647;gai", "do:set:-2147483648", "done" },
    { "new:2147483647;gai", "do:lz:9", "done" },
    { "new:2147483647;gai", "do:gas:9", "-2147483648" },
    { "new:2147483647;gai", "do:cas:5,9", "false" },
    { "new:2147483647;gai", "do:cas:6,9", "false" },
    { "new:2147483647;gai", "do:cas:0,1", "false" },
    { "new:2147483647;gai", "do:wcas:5,9", "false" },
    { "new:2147483647;gai", "do:wcas:6,9", "false" },
    { "new:2147483647;gai", "do:gai", "-2147483648" },
    { "new:2147483647;gai", "do:ig", "-2147483647" },
    { "new:2147483647;gai", "do:gad", "-2147483648" },
    { "new:2147483647;gai", "do:dg", "2147483647" },
    { "new:2147483647;gai", "do:gaa:9", "-2147483648" },
    { "new:2147483647;gai", "do:gaa:-9", "-2147483648" },
    { "new:2147483647;gai", "do:gaa:2147483647", "-2147483648" },
    { "new:2147483647;gai", "do:aag:9", "-2147483639" },
    { "new:2147483647;gai", "do:aag:-9", "2147483639" },
    { "new:2147483647;gai", "do:aag:2147483647", "-1" },
    { "new:2147483647;gai", "do:aag:-2147483648", "0" },
    { "new:2147483647;ig", "get", "-2147483648" },
    { "new:2147483647;ig", "do:set:9", "done" },
    { "new:2147483647;ig", "do:set:-1", "done" },
    { "new:2147483647;ig", "do:set:2147483647", "done" },
    { "new:2147483647;ig", "do:set:-2147483648", "done" },
    { "new:2147483647;ig", "do:lz:9", "done" },
    { "new:2147483647;ig", "do:gas:9", "-2147483648" },
    { "new:2147483647;ig", "do:cas:5,9", "false" },
    { "new:2147483647;ig", "do:cas:6,9", "false" },
    { "new:2147483647;ig", "do:cas:0,1", "false" },
    { "new:2147483647;ig", "do:wcas:5,9", "false" },
    { "new:2147483647;ig", "do:wcas:6,9", "false" },
    { "new:2147483647;ig", "do:gai", "-2147483648" },
    { "new:2147483647;ig", "do:ig", "-2147483647" },
    { "new:2147483647;ig", "do:gad", "-2147483648" },
    { "new:2147483647;ig", "do:dg", "2147483647" },
    { "new:2147483647;ig", "do:gaa:9", "-2147483648" },
    { "new:2147483647;ig", "do:gaa:-9", "-2147483648" },
    { "new:2147483647;ig", "do:gaa:2147483647", "-2147483648" },
    { "new:2147483647;ig", "do:aag:9", "-2147483639" },
    { "new:2147483647;ig", "do:aag:-9", "2147483639" },
    { "new:2147483647;ig", "do:aag:2147483647", "-1" },
    { "new:2147483647;ig", "do:aag:-2147483648", "0" },
    { "new:-2147483648;gad", "get", "2147483647" },
    { "new:-2147483648;gad", "do:set:9", "done" },
    { "new:-2147483648;gad", "do:set:-1", "done" },
    { "new:-2147483648;gad", "do:set:2147483647", "done" },
    { "new:-2147483648;gad", "do:set:-2147483648", "done" },
    { "new:-2147483648;gad", "do:lz:9", "done" },
    { "new:-2147483648;gad", "do:gas:9", "2147483647" },
    { "new:-2147483648;gad", "do:cas:5,9", "false" },
    { "new:-2147483648;gad", "do:cas:6,9", "false" },
    { "new:-2147483648;gad", "do:cas:0,1", "false" },
    { "new:-2147483648;gad", "do:wcas:5,9", "false" },
    { "new:-2147483648;gad", "do:wcas:6,9", "false" },
    { "new:-2147483648;gad", "do:gai", "2147483647" },
    { "new:-2147483648;gad", "do:ig", "-2147483648" },
    { "new:-2147483648;gad", "do:gad", "2147483647" },
    { "new:-2147483648;gad", "do:dg", "2147483646" },
    { "new:-2147483648;gad", "do:gaa:9", "2147483647" },
    { "new:-2147483648;gad", "do:gaa:-9", "2147483647" },
    { "new:-2147483648;gad", "do:gaa:2147483647", "2147483647" },
    { "new:-2147483648;gad", "do:aag:9", "-2147483640" },
    { "new:-2147483648;gad", "do:aag:-9", "2147483638" },
    { "new:-2147483648;gad", "do:aag:2147483647", "-2" },
    { "new:-2147483648;gad", "do:aag:-2147483648", "-1" },
    { "new:-2147483648;dg", "get", "2147483647" },
    { "new:-2147483648;dg", "do:set:9", "done" },
    { "new:-2147483648;dg", "do:set:-1", "done" },
    { "new:-2147483648;dg", "do:set:2147483647", "done" },
    { "new:-2147483648;dg", "do:set:-2147483648", "done" },
    { "new:-2147483648;dg", "do:lz:9", "done" },
    { "new:-2147483648;dg", "do:gas:9", "2147483647" },
    { "new:-2147483648;dg", "do:cas:5,9", "false" },
    { "new:-2147483648;dg", "do:cas:6,9", "false" },
    { "new:-2147483648;dg", "do:cas:0,1", "false" },
    { "new:-2147483648;dg", "do:wcas:5,9", "false" },
    { "new:-2147483648;dg", "do:wcas:6,9", "false" },
    { "new:-2147483648;dg", "do:gai", "2147483647" },
    { "new:-2147483648;dg", "do:ig", "-2147483648" },
    { "new:-2147483648;dg", "do:gad", "2147483647" },
    { "new:-2147483648;dg", "do:dg", "2147483646" },
    { "new:-2147483648;dg", "do:gaa:9", "2147483647" },
    { "new:-2147483648;dg", "do:gaa:-9", "2147483647" },
    { "new:-2147483648;dg", "do:gaa:2147483647", "2147483647" },
    { "new:-2147483648;dg", "do:aag:9", "-2147483640" },
    { "new:-2147483648;dg", "do:aag:-9", "2147483638" },
    { "new:-2147483648;dg", "do:aag:2147483647", "-2" },
    { "new:-2147483648;dg", "do:aag:-2147483648", "-1" },
    { "new:0;gad", "get", "-1" },
    { "new:0;gad", "do:set:9", "done" },
    { "new:0;gad", "do:set:-1", "done" },
    { "new:0;gad", "do:set:2147483647", "done" },
    { "new:0;gad", "do:set:-2147483648", "done" },
    { "new:0;gad", "do:lz:9", "done" },
    { "new:0;gad", "do:gas:9", "-1" },
    { "new:0;gad", "do:cas:5,9", "false" },
    { "new:0;gad", "do:cas:6,9", "false" },
    { "new:0;gad", "do:cas:0,1", "false" },
    { "new:0;gad", "do:wcas:5,9", "false" },
    { "new:0;gad", "do:wcas:6,9", "false" },
    { "new:0;gad", "do:gai", "-1" },
    { "new:0;gad", "do:ig", "0" },
    { "new:0;gad", "do:gad", "-1" },
    { "new:0;gad", "do:dg", "-2" },
    { "new:0;gad", "do:gaa:9", "-1" },
    { "new:0;gad", "do:gaa:-9", "-1" },
    { "new:0;gad", "do:gaa:2147483647", "-1" },
    { "new:0;gad", "do:aag:9", "8" },
    { "new:0;gad", "do:aag:-9", "-10" },
    { "new:0;gad", "do:aag:2147483647", "2147483646" },
    { "new:0;gad", "do:aag:-2147483648", "2147483647" },
    { "new:0;ig", "get", "1" },
    { "new:0;ig", "do:set:9", "done" },
    { "new:0;ig", "do:set:-1", "done" },
    { "new:0;ig", "do:set:2147483647", "done" },
    { "new:0;ig", "do:set:-2147483648", "done" },
    { "new:0;ig", "do:lz:9", "done" },
    { "new:0;ig", "do:gas:9", "1" },
    { "new:0;ig", "do:cas:5,9", "false" },
    { "new:0;ig", "do:cas:6,9", "false" },
    { "new:0;ig", "do:cas:0,1", "false" },
    { "new:0;ig", "do:wcas:5,9", "false" },
    { "new:0;ig", "do:wcas:6,9", "false" },
    { "new:0;ig", "do:gai", "1" },
    { "new:0;ig", "do:ig", "2" },
    { "new:0;ig", "do:gad", "1" },
    { "new:0;ig", "do:dg", "0" },
    { "new:0;ig", "do:gaa:9", "1" },
    { "new:0;ig", "do:gaa:-9", "1" },
    { "new:0;ig", "do:gaa:2147483647", "1" },
    { "new:0;ig", "do:aag:9", "10" },
    { "new:0;ig", "do:aag:-9", "-8" },
    { "new:0;ig", "do:aag:2147483647", "-2147483648" },
    { "new:0;ig", "do:aag:-2147483648", "-2147483647" },
    { "new:5;gaa:9", "get", "14" },
    { "new:5;gaa:9", "do:set:9", "done" },
    { "new:5;gaa:9", "do:set:-1", "done" },
    { "new:5;gaa:9", "do:set:2147483647", "done" },
    { "new:5;gaa:9", "do:set:-2147483648", "done" },
    { "new:5;gaa:9", "do:lz:9", "done" },
    { "new:5;gaa:9", "do:gas:9", "14" },
    { "new:5;gaa:9", "do:cas:5,9", "false" },
    { "new:5;gaa:9", "do:cas:6,9", "false" },
    { "new:5;gaa:9", "do:cas:0,1", "false" },
    { "new:5;gaa:9", "do:wcas:5,9", "false" },
    { "new:5;gaa:9", "do:wcas:6,9", "false" },
    { "new:5;gaa:9", "do:gai", "14" },
    { "new:5;gaa:9", "do:ig", "15" },
    { "new:5;gaa:9", "do:gad", "14" },
    { "new:5;gaa:9", "do:dg", "13" },
    { "new:5;gaa:9", "do:gaa:9", "14" },
    { "new:5;gaa:9", "do:gaa:-9", "14" },
    { "new:5;gaa:9", "do:gaa:2147483647", "14" },
    { "new:5;gaa:9", "do:aag:9", "23" },
    { "new:5;gaa:9", "do:aag:-9", "5" },
    { "new:5;gaa:9", "do:aag:2147483647", "-2147483635" },
    { "new:5;gaa:9", "do:aag:-2147483648", "-2147483634" },
    { "new:5;aag:9", "get", "14" },
    { "new:5;aag:9", "do:set:9", "done" },
    { "new:5;aag:9", "do:set:-1", "done" },
    { "new:5;aag:9", "do:set:2147483647", "done" },
    { "new:5;aag:9", "do:set:-2147483648", "done" },
    { "new:5;aag:9", "do:lz:9", "done" },
    { "new:5;aag:9", "do:gas:9", "14" },
    { "new:5;aag:9", "do:cas:5,9", "false" },
    { "new:5;aag:9", "do:cas:6,9", "false" },
    { "new:5;aag:9", "do:cas:0,1", "false" },
    { "new:5;aag:9", "do:wcas:5,9", "false" },
    { "new:5;aag:9", "do:wcas:6,9", "false" },
    { "new:5;aag:9", "do:gai", "14" },
    { "new:5;aag:9", "do:ig", "15" },
    { "new:5;aag:9", "do:gad", "14" },
    { "new:5;aag:9", "do:dg", "13" },
    { "new:5;aag:9", "do:gaa:9", "14" },
    { "new:5;aag:9", "do:gaa:-9", "14" },
    { "new:5;aag:9", "do:gaa:2147483647", "14" },
    { "new:5;aag:9", "do:aag:9", "23" },
    { "new:5;aag:9", "do:aag:-9", "5" },
    { "new:5;aag:9", "do:aag:2147483647", "-2147483635" },
    { "new:5;aag:9", "do:aag:-2147483648", "-2147483634" },
    { "new:5;gaa:-9", "get", "-4" },
    { "new:5;gaa:-9", "do:set:9", "done" },
    { "new:5;gaa:-9", "do:set:-1", "done" },
    { "new:5;gaa:-9", "do:set:2147483647", "done" },
    { "new:5;gaa:-9", "do:set:-2147483648", "done" },
    { "new:5;gaa:-9", "do:lz:9", "done" },
    { "new:5;gaa:-9", "do:gas:9", "-4" },
    { "new:5;gaa:-9", "do:cas:5,9", "false" },
    { "new:5;gaa:-9", "do:cas:6,9", "false" },
    { "new:5;gaa:-9", "do:cas:0,1", "false" },
    { "new:5;gaa:-9", "do:wcas:5,9", "false" },
    { "new:5;gaa:-9", "do:wcas:6,9", "false" },
    { "new:5;gaa:-9", "do:gai", "-4" },
    { "new:5;gaa:-9", "do:ig", "-3" },
    { "new:5;gaa:-9", "do:gad", "-4" },
    { "new:5;gaa:-9", "do:dg", "-5" },
    { "new:5;gaa:-9", "do:gaa:9", "-4" },
    { "new:5;gaa:-9", "do:gaa:-9", "-4" },
    { "new:5;gaa:-9", "do:gaa:2147483647", "-4" },
    { "new:5;gaa:-9", "do:aag:9", "5" },
    { "new:5;gaa:-9", "do:aag:-9", "-13" },
    { "new:5;gaa:-9", "do:aag:2147483647", "2147483643" },
    { "new:5;gaa:-9", "do:aag:-2147483648", "2147483644" },
    { "new:5;aag:-9", "get", "-4" },
    { "new:5;aag:-9", "do:set:9", "done" },
    { "new:5;aag:-9", "do:set:-1", "done" },
    { "new:5;aag:-9", "do:set:2147483647", "done" },
    { "new:5;aag:-9", "do:set:-2147483648", "done" },
    { "new:5;aag:-9", "do:lz:9", "done" },
    { "new:5;aag:-9", "do:gas:9", "-4" },
    { "new:5;aag:-9", "do:cas:5,9", "false" },
    { "new:5;aag:-9", "do:cas:6,9", "false" },
    { "new:5;aag:-9", "do:cas:0,1", "false" },
    { "new:5;aag:-9", "do:wcas:5,9", "false" },
    { "new:5;aag:-9", "do:wcas:6,9", "false" },
    { "new:5;aag:-9", "do:gai", "-4" },
    { "new:5;aag:-9", "do:ig", "-3" },
    { "new:5;aag:-9", "do:gad", "-4" },
    { "new:5;aag:-9", "do:dg", "-5" },
    { "new:5;aag:-9", "do:gaa:9", "-4" },
    { "new:5;aag:-9", "do:gaa:-9", "-4" },
    { "new:5;aag:-9", "do:gaa:2147483647", "-4" },
    { "new:5;aag:-9", "do:aag:9", "5" },
    { "new:5;aag:-9", "do:aag:-9", "-13" },
    { "new:5;aag:-9", "do:aag:2147483647", "2147483643" },
    { "new:5;aag:-9", "do:aag:-2147483648", "2147483644" },
    { "new:5;gaa:0", "get", "5" },
    { "new:5;gaa:0", "do:set:9", "done" },
    { "new:5;gaa:0", "do:set:-1", "done" },
    { "new:5;gaa:0", "do:set:2147483647", "done" },
    { "new:5;gaa:0", "do:set:-2147483648", "done" },
    { "new:5;gaa:0", "do:lz:9", "done" },
    { "new:5;gaa:0", "do:gas:9", "5" },
    { "new:5;gaa:0", "do:cas:5,9", "true" },
    { "new:5;gaa:0", "do:cas:6,9", "false" },
    { "new:5;gaa:0", "do:cas:0,1", "false" },
    { "new:5;gaa:0", "do:wcas:5,9", "true" },
    { "new:5;gaa:0", "do:wcas:6,9", "false" },
    { "new:5;gaa:0", "do:gai", "5" },
    { "new:5;gaa:0", "do:ig", "6" },
    { "new:5;gaa:0", "do:gad", "5" },
    { "new:5;gaa:0", "do:dg", "4" },
    { "new:5;gaa:0", "do:gaa:9", "5" },
    { "new:5;gaa:0", "do:gaa:-9", "5" },
    { "new:5;gaa:0", "do:gaa:2147483647", "5" },
    { "new:5;gaa:0", "do:aag:9", "14" },
    { "new:5;gaa:0", "do:aag:-9", "-4" },
    { "new:5;gaa:0", "do:aag:2147483647", "-2147483644" },
    { "new:5;gaa:0", "do:aag:-2147483648", "-2147483643" },
    { "new:5;aag:0", "get", "5" },
    { "new:5;aag:0", "do:set:9", "done" },
    { "new:5;aag:0", "do:set:-1", "done" },
    { "new:5;aag:0", "do:set:2147483647", "done" },
    { "new:5;aag:0", "do:set:-2147483648", "done" },
    { "new:5;aag:0", "do:lz:9", "done" },
    { "new:5;aag:0", "do:gas:9", "5" },
    { "new:5;aag:0", "do:cas:5,9", "true" },
    { "new:5;aag:0", "do:cas:6,9", "false" },
    { "new:5;aag:0", "do:cas:0,1", "false" },
    { "new:5;aag:0", "do:wcas:5,9", "true" },
    { "new:5;aag:0", "do:wcas:6,9", "false" },
    { "new:5;aag:0", "do:gai", "5" },
    { "new:5;aag:0", "do:ig", "6" },
    { "new:5;aag:0", "do:gad", "5" },
    { "new:5;aag:0", "do:dg", "4" },
    { "new:5;aag:0", "do:gaa:9", "5" },
    { "new:5;aag:0", "do:gaa:-9", "5" },
    { "new:5;aag:0", "do:gaa:2147483647", "5" },
    { "new:5;aag:0", "do:aag:9", "14" },
    { "new:5;aag:0", "do:aag:-9", "-4" },
    { "new:5;aag:0", "do:aag:2147483647", "-2147483644" },
    { "new:5;aag:0", "do:aag:-2147483648", "-2147483643" },
    { "new:2147483647;gaa:1", "get", "-2147483648" },
    { "new:2147483647;gaa:1", "do:set:9", "done" },
    { "new:2147483647;gaa:1", "do:set:-1", "done" },
    { "new:2147483647;gaa:1", "do:set:2147483647", "done" },
    { "new:2147483647;gaa:1", "do:set:-2147483648", "done" },
    { "new:2147483647;gaa:1", "do:lz:9", "done" },
    { "new:2147483647;gaa:1", "do:gas:9", "-2147483648" },
    { "new:2147483647;gaa:1", "do:cas:5,9", "false" },
    { "new:2147483647;gaa:1", "do:cas:6,9", "false" },
    { "new:2147483647;gaa:1", "do:cas:0,1", "false" },
    { "new:2147483647;gaa:1", "do:wcas:5,9", "false" },
    { "new:2147483647;gaa:1", "do:wcas:6,9", "false" },
    { "new:2147483647;gaa:1", "do:gai", "-2147483648" },
    { "new:2147483647;gaa:1", "do:ig", "-2147483647" },
    { "new:2147483647;gaa:1", "do:gad", "-2147483648" },
    { "new:2147483647;gaa:1", "do:dg", "2147483647" },
    { "new:2147483647;gaa:1", "do:gaa:9", "-2147483648" },
    { "new:2147483647;gaa:1", "do:gaa:-9", "-2147483648" },
    { "new:2147483647;gaa:1", "do:gaa:2147483647", "-2147483648" },
    { "new:2147483647;gaa:1", "do:aag:9", "-2147483639" },
    { "new:2147483647;gaa:1", "do:aag:-9", "2147483639" },
    { "new:2147483647;gaa:1", "do:aag:2147483647", "-1" },
    { "new:2147483647;gaa:1", "do:aag:-2147483648", "0" },
    { "new:2147483647;aag:1", "get", "-2147483648" },
    { "new:2147483647;aag:1", "do:set:9", "done" },
    { "new:2147483647;aag:1", "do:set:-1", "done" },
    { "new:2147483647;aag:1", "do:set:2147483647", "done" },
    { "new:2147483647;aag:1", "do:set:-2147483648", "done" },
    { "new:2147483647;aag:1", "do:lz:9", "done" },
    { "new:2147483647;aag:1", "do:gas:9", "-2147483648" },
    { "new:2147483647;aag:1", "do:cas:5,9", "false" },
    { "new:2147483647;aag:1", "do:cas:6,9", "false" },
    { "new:2147483647;aag:1", "do:cas:0,1", "false" },
    { "new:2147483647;aag:1", "do:wcas:5,9", "false" },
    { "new:2147483647;aag:1", "do:wcas:6,9", "false" },
    { "new:2147483647;aag:1", "do:gai", "-2147483648" },
    { "new:2147483647;aag:1", "do:ig", "-2147483647" },
    { "new:2147483647;aag:1", "do:gad", "-2147483648" },
    { "new:2147483647;aag:1", "do:dg", "2147483647" },
    { "new:2147483647;aag:1", "do:gaa:9", "-2147483648" },
    { "new:2147483647;aag:1", "do:gaa:-9", "-2147483648" },
    { "new:2147483647;aag:1", "do:gaa:2147483647", "-2147483648" },
    { "new:2147483647;aag:1", "do:aag:9", "-2147483639" },
    { "new:2147483647;aag:1", "do:aag:-9", "2147483639" },
    { "new:2147483647;aag:1", "do:aag:2147483647", "-1" },
    { "new:2147483647;aag:1", "do:aag:-2147483648", "0" },
    { "new:2147483647;aag:2", "get", "-2147483647" },
    { "new:2147483647;aag:2", "do:set:9", "done" },
    { "new:2147483647;aag:2", "do:set:-1", "done" },
    { "new:2147483647;aag:2", "do:set:2147483647", "done" },
    { "new:2147483647;aag:2", "do:set:-2147483648", "done" },
    { "new:2147483647;aag:2", "do:lz:9", "done" },
    { "new:2147483647;aag:2", "do:gas:9", "-2147483647" },
    { "new:2147483647;aag:2", "do:cas:5,9", "false" },
    { "new:2147483647;aag:2", "do:cas:6,9", "false" },
    { "new:2147483647;aag:2", "do:cas:0,1", "false" },
    { "new:2147483647;aag:2", "do:wcas:5,9", "false" },
    { "new:2147483647;aag:2", "do:wcas:6,9", "false" },
    { "new:2147483647;aag:2", "do:gai", "-2147483647" },
    { "new:2147483647;aag:2", "do:ig", "-2147483646" },
    { "new:2147483647;aag:2", "do:gad", "-2147483647" },
    { "new:2147483647;aag:2", "do:dg", "-2147483648" },
    { "new:2147483647;aag:2", "do:gaa:9", "-2147483647" },
    { "new:2147483647;aag:2", "do:gaa:-9", "-2147483647" },
    { "new:2147483647;aag:2", "do:gaa:2147483647", "-2147483647" },
    { "new:2147483647;aag:2", "do:aag:9", "-2147483638" },
    { "new:2147483647;aag:2", "do:aag:-9", "2147483640" },
    { "new:2147483647;aag:2", "do:aag:2147483647", "0" },
    { "new:2147483647;aag:2", "do:aag:-2147483648", "1" },
    { "new:-2147483648;gaa:-1", "get", "2147483647" },
    { "new:-2147483648;gaa:-1", "do:set:9", "done" },
    { "new:-2147483648;gaa:-1", "do:set:-1", "done" },
    { "new:-2147483648;gaa:-1", "do:set:2147483647", "done" },
    { "new:-2147483648;gaa:-1", "do:set:-2147483648", "done" },
    { "new:-2147483648;gaa:-1", "do:lz:9", "done" },
    { "new:-2147483648;gaa:-1", "do:gas:9", "2147483647" },
    { "new:-2147483648;gaa:-1", "do:cas:5,9", "false" },
    { "new:-2147483648;gaa:-1", "do:cas:6,9", "false" },
    { "new:-2147483648;gaa:-1", "do:cas:0,1", "false" },
    { "new:-2147483648;gaa:-1", "do:wcas:5,9", "false" },
    { "new:-2147483648;gaa:-1", "do:wcas:6,9", "false" },
    { "new:-2147483648;gaa:-1", "do:gai", "2147483647" },
    { "new:-2147483648;gaa:-1", "do:ig", "-2147483648" },
    { "new:-2147483648;gaa:-1", "do:gad", "2147483647" },
    { "new:-2147483648;gaa:-1", "do:dg", "2147483646" },
    { "new:-2147483648;gaa:-1", "do:gaa:9", "2147483647" },
    { "new:-2147483648;gaa:-1", "do:gaa:-9", "2147483647" },
    { "new:-2147483648;gaa:-1", "do:gaa:2147483647", "2147483647" },
    { "new:-2147483648;gaa:-1", "do:aag:9", "-2147483640" },
    { "new:-2147483648;gaa:-1", "do:aag:-9", "2147483638" },
    { "new:-2147483648;gaa:-1", "do:aag:2147483647", "-2" },
    { "new:-2147483648;gaa:-1", "do:aag:-2147483648", "-1" },
    { "new:-2147483648;aag:-1", "get", "2147483647" },
    { "new:-2147483648;aag:-1", "do:set:9", "done" },
    { "new:-2147483648;aag:-1", "do:set:-1", "done" },
    { "new:-2147483648;aag:-1", "do:set:2147483647", "done" },
    { "new:-2147483648;aag:-1", "do:set:-2147483648", "done" },
    { "new:-2147483648;aag:-1", "do:lz:9", "done" },
    { "new:-2147483648;aag:-1", "do:gas:9", "2147483647" },
    { "new:-2147483648;aag:-1", "do:cas:5,9", "false" },
    { "new:-2147483648;aag:-1", "do:cas:6,9", "false" },
    { "new:-2147483648;aag:-1", "do:cas:0,1", "false" },
    { "new:-2147483648;aag:-1", "do:wcas:5,9", "false" },
    { "new:-2147483648;aag:-1", "do:wcas:6,9", "false" },
    { "new:-2147483648;aag:-1", "do:gai", "2147483647" },
    { "new:-2147483648;aag:-1", "do:ig", "-2147483648" },
    { "new:-2147483648;aag:-1", "do:gad", "2147483647" },
    { "new:-2147483648;aag:-1", "do:dg", "2147483646" },
    { "new:-2147483648;aag:-1", "do:gaa:9", "2147483647" },
    { "new:-2147483648;aag:-1", "do:gaa:-9", "2147483647" },
    { "new:-2147483648;aag:-1", "do:gaa:2147483647", "2147483647" },
    { "new:-2147483648;aag:-1", "do:aag:9", "-2147483640" },
    { "new:-2147483648;aag:-1", "do:aag:-9", "2147483638" },
    { "new:-2147483648;aag:-1", "do:aag:2147483647", "-2" },
    { "new:-2147483648;aag:-1", "do:aag:-2147483648", "-1" },
    { "new:5;aag:2147483647", "get", "-2147483644" },
    { "new:5;aag:2147483647", "do:set:9", "done" },
    { "new:5;aag:2147483647", "do:set:-1", "done" },
    { "new:5;aag:2147483647", "do:set:2147483647", "done" },
    { "new:5;aag:2147483647", "do:set:-2147483648", "done" },
    { "new:5;aag:2147483647", "do:lz:9", "done" },
    { "new:5;aag:2147483647", "do:gas:9", "-2147483644" },
    { "new:5;aag:2147483647", "do:cas:5,9", "false" },
    { "new:5;aag:2147483647", "do:cas:6,9", "false" },
    { "new:5;aag:2147483647", "do:cas:0,1", "false" },
    { "new:5;aag:2147483647", "do:wcas:5,9", "false" },
    { "new:5;aag:2147483647", "do:wcas:6,9", "false" },
    { "new:5;aag:2147483647", "do:gai", "-2147483644" },
    { "new:5;aag:2147483647", "do:ig", "-2147483643" },
    { "new:5;aag:2147483647", "do:gad", "-2147483644" },
    { "new:5;aag:2147483647", "do:dg", "-2147483645" },
    { "new:5;aag:2147483647", "do:gaa:9", "-2147483644" },
    { "new:5;aag:2147483647", "do:gaa:-9", "-2147483644" },
    { "new:5;aag:2147483647", "do:gaa:2147483647", "-2147483644" },
    { "new:5;aag:2147483647", "do:aag:9", "-2147483635" },
    { "new:5;aag:2147483647", "do:aag:-9", "2147483643" },
    { "new:5;aag:2147483647", "do:aag:2147483647", "3" },
    { "new:5;aag:2147483647", "do:aag:-2147483648", "4" },
    { "new:5;aag:-2147483648", "get", "-2147483643" },
    { "new:5;aag:-2147483648", "do:set:9", "done" },
    { "new:5;aag:-2147483648", "do:set:-1", "done" },
    { "new:5;aag:-2147483648", "do:set:2147483647", "done" },
    { "new:5;aag:-2147483648", "do:set:-2147483648", "done" },
    { "new:5;aag:-2147483648", "do:lz:9", "done" },
    { "new:5;aag:-2147483648", "do:gas:9", "-2147483643" },
    { "new:5;aag:-2147483648", "do:cas:5,9", "false" },
    { "new:5;aag:-2147483648", "do:cas:6,9", "false" },
    { "new:5;aag:-2147483648", "do:cas:0,1", "false" },
    { "new:5;aag:-2147483648", "do:wcas:5,9", "false" },
    { "new:5;aag:-2147483648", "do:wcas:6,9", "false" },
    { "new:5;aag:-2147483648", "do:gai", "-2147483643" },
    { "new:5;aag:-2147483648", "do:ig", "-2147483642" },
    { "new:5;aag:-2147483648", "do:gad", "-2147483643" },
    { "new:5;aag:-2147483648", "do:dg", "-2147483644" },
    { "new:5;aag:-2147483648", "do:gaa:9", "-2147483643" },
    { "new:5;aag:-2147483648", "do:gaa:-9", "-2147483643" },
    { "new:5;aag:-2147483648", "do:gaa:2147483647", "-2147483643" },
    { "new:5;aag:-2147483648", "do:aag:9", "-2147483634" },
    { "new:5;aag:-2147483648", "do:aag:-9", "2147483644" },
    { "new:5;aag:-2147483648", "do:aag:2147483647", "4" },
    { "new:5;aag:-2147483648", "do:aag:-2147483648", "5" },
    { "new:5;gaa:2147483647", "get", "-2147483644" },
    { "new:5;gaa:2147483647", "do:set:9", "done" },
    { "new:5;gaa:2147483647", "do:set:-1", "done" },
    { "new:5;gaa:2147483647", "do:set:2147483647", "done" },
    { "new:5;gaa:2147483647", "do:set:-2147483648", "done" },
    { "new:5;gaa:2147483647", "do:lz:9", "done" },
    { "new:5;gaa:2147483647", "do:gas:9", "-2147483644" },
    { "new:5;gaa:2147483647", "do:cas:5,9", "false" },
    { "new:5;gaa:2147483647", "do:cas:6,9", "false" },
    { "new:5;gaa:2147483647", "do:cas:0,1", "false" },
    { "new:5;gaa:2147483647", "do:wcas:5,9", "false" },
    { "new:5;gaa:2147483647", "do:wcas:6,9", "false" },
    { "new:5;gaa:2147483647", "do:gai", "-2147483644" },
    { "new:5;gaa:2147483647", "do:ig", "-2147483643" },
    { "new:5;gaa:2147483647", "do:gad", "-2147483644" },
    { "new:5;gaa:2147483647", "do:dg", "-2147483645" },
    { "new:5;gaa:2147483647", "do:gaa:9", "-2147483644" },
    { "new:5;gaa:2147483647", "do:gaa:-9", "-2147483644" },
    { "new:5;gaa:2147483647", "do:gaa:2147483647", "-2147483644" },
    { "new:5;gaa:2147483647", "do:aag:9", "-2147483635" },
    { "new:5;gaa:2147483647", "do:aag:-9", "2147483643" },
    { "new:5;gaa:2147483647", "do:aag:2147483647", "3" },
    { "new:5;gaa:2147483647", "do:aag:-2147483648", "4" },
    { "new:5;gaa:-2147483648", "get", "-2147483643" },
    { "new:5;gaa:-2147483648", "do:set:9", "done" },
    { "new:5;gaa:-2147483648", "do:set:-1", "done" },
    { "new:5;gaa:-2147483648", "do:set:2147483647", "done" },
    { "new:5;gaa:-2147483648", "do:set:-2147483648", "done" },
    { "new:5;gaa:-2147483648", "do:lz:9", "done" },
    { "new:5;gaa:-2147483648", "do:gas:9", "-2147483643" },
    { "new:5;gaa:-2147483648", "do:cas:5,9", "false" },
    { "new:5;gaa:-2147483648", "do:cas:6,9", "false" },
    { "new:5;gaa:-2147483648", "do:cas:0,1", "false" },
    { "new:5;gaa:-2147483648", "do:wcas:5,9", "false" },
    { "new:5;gaa:-2147483648", "do:wcas:6,9", "false" },
    { "new:5;gaa:-2147483648", "do:gai", "-2147483643" },
    { "new:5;gaa:-2147483648", "do:ig", "-2147483642" },
    { "new:5;gaa:-2147483648", "do:gad", "-2147483643" },
    { "new:5;gaa:-2147483648", "do:dg", "-2147483644" },
    { "new:5;gaa:-2147483648", "do:gaa:9", "-2147483643" },
    { "new:5;gaa:-2147483648", "do:gaa:-9", "-2147483643" },
    { "new:5;gaa:-2147483648", "do:gaa:2147483647", "-2147483643" },
    { "new:5;gaa:-2147483648", "do:aag:9", "-2147483634" },
    { "new:5;gaa:-2147483648", "do:aag:-9", "2147483644" },
    { "new:5;gaa:-2147483648", "do:aag:2147483647", "4" },
    { "new:5;gaa:-2147483648", "do:aag:-2147483648", "5" },
    { "new:5;cas:5,9", "get", "9" },
    { "new:5;cas:5,9", "do:set:9", "done" },
    { "new:5;cas:5,9", "do:set:-1", "done" },
    { "new:5;cas:5,9", "do:set:2147483647", "done" },
    { "new:5;cas:5,9", "do:set:-2147483648", "done" },
    { "new:5;cas:5,9", "do:lz:9", "done" },
    { "new:5;cas:5,9", "do:gas:9", "9" },
    { "new:5;cas:5,9", "do:cas:5,9", "false" },
    { "new:5;cas:5,9", "do:cas:6,9", "false" },
    { "new:5;cas:5,9", "do:cas:0,1", "false" },
    { "new:5;cas:5,9", "do:wcas:5,9", "false" },
    { "new:5;cas:5,9", "do:wcas:6,9", "false" },
    { "new:5;cas:5,9", "do:gai", "9" },
    { "new:5;cas:5,9", "do:ig", "10" },
    { "new:5;cas:5,9", "do:gad", "9" },
    { "new:5;cas:5,9", "do:dg", "8" },
    { "new:5;cas:5,9", "do:gaa:9", "9" },
    { "new:5;cas:5,9", "do:gaa:-9", "9" },
    { "new:5;cas:5,9", "do:gaa:2147483647", "9" },
    { "new:5;cas:5,9", "do:aag:9", "18" },
    { "new:5;cas:5,9", "do:aag:-9", "0" },
    { "new:5;cas:5,9", "do:aag:2147483647", "-2147483640" },
    { "new:5;cas:5,9", "do:aag:-2147483648", "-2147483639" },
    { "new:5;cas:6,9", "get", "5" },
    { "new:5;cas:6,9", "do:set:9", "done" },
    { "new:5;cas:6,9", "do:set:-1", "done" },
    { "new:5;cas:6,9", "do:set:2147483647", "done" },
    { "new:5;cas:6,9", "do:set:-2147483648", "done" },
    { "new:5;cas:6,9", "do:lz:9", "done" },
    { "new:5;cas:6,9", "do:gas:9", "5" },
    { "new:5;cas:6,9", "do:cas:5,9", "true" },
    { "new:5;cas:6,9", "do:cas:6,9", "false" },
    { "new:5;cas:6,9", "do:cas:0,1", "false" },
    { "new:5;cas:6,9", "do:wcas:5,9", "true" },
    { "new:5;cas:6,9", "do:wcas:6,9", "false" },
    { "new:5;cas:6,9", "do:gai", "5" },
    { "new:5;cas:6,9", "do:ig", "6" },
    { "new:5;cas:6,9", "do:gad", "5" },
    { "new:5;cas:6,9", "do:dg", "4" },
    { "new:5;cas:6,9", "do:gaa:9", "5" },
    { "new:5;cas:6,9", "do:gaa:-9", "5" },
    { "new:5;cas:6,9", "do:gaa:2147483647", "5" },
    { "new:5;cas:6,9", "do:aag:9", "14" },
    { "new:5;cas:6,9", "do:aag:-9", "-4" },
    { "new:5;cas:6,9", "do:aag:2147483647", "-2147483644" },
    { "new:5;cas:6,9", "do:aag:-2147483648", "-2147483643" },
    { "new:5;cas:5,-1", "get", "-1" },
    { "new:5;cas:5,-1", "do:set:9", "done" },
    { "new:5;cas:5,-1", "do:set:-1", "done" },
    { "new:5;cas:5,-1", "do:set:2147483647", "done" },
    { "new:5;cas:5,-1", "do:set:-2147483648", "done" },
    { "new:5;cas:5,-1", "do:lz:9", "done" },
    { "new:5;cas:5,-1", "do:gas:9", "-1" },
    { "new:5;cas:5,-1", "do:cas:5,9", "false" },
    { "new:5;cas:5,-1", "do:cas:6,9", "false" },
    { "new:5;cas:5,-1", "do:cas:0,1", "false" },
    { "new:5;cas:5,-1", "do:wcas:5,9", "false" },
    { "new:5;cas:5,-1", "do:wcas:6,9", "false" },
    { "new:5;cas:5,-1", "do:gai", "-1" },
    { "new:5;cas:5,-1", "do:ig", "0" },
    { "new:5;cas:5,-1", "do:gad", "-1" },
    { "new:5;cas:5,-1", "do:dg", "-2" },
    { "new:5;cas:5,-1", "do:gaa:9", "-1" },
    { "new:5;cas:5,-1", "do:gaa:-9", "-1" },
    { "new:5;cas:5,-1", "do:gaa:2147483647", "-1" },
    { "new:5;cas:5,-1", "do:aag:9", "8" },
    { "new:5;cas:5,-1", "do:aag:-9", "-10" },
    { "new:5;cas:5,-1", "do:aag:2147483647", "2147483646" },
    { "new:5;cas:5,-1", "do:aag:-2147483648", "2147483647" },
    { "new:5;cas:5,2147483647", "get", "2147483647" },
    { "new:5;cas:5,2147483647", "do:set:9", "done" },
    { "new:5;cas:5,2147483647", "do:set:-1", "done" },
    { "new:5;cas:5,2147483647", "do:set:2147483647", "done" },
    { "new:5;cas:5,2147483647", "do:set:-2147483648", "done" },
    { "new:5;cas:5,2147483647", "do:lz:9", "done" },
    { "new:5;cas:5,2147483647", "do:gas:9", "2147483647" },
    { "new:5;cas:5,2147483647", "do:cas:5,9", "false" },
    { "new:5;cas:5,2147483647", "do:cas:6,9", "false" },
    { "new:5;cas:5,2147483647", "do:cas:0,1", "false" },
    { "new:5;cas:5,2147483647", "do:wcas:5,9", "false" },
    { "new:5;cas:5,2147483647", "do:wcas:6,9", "false" },
    { "new:5;cas:5,2147483647", "do:gai", "2147483647" },
    { "new:5;cas:5,2147483647", "do:ig", "-2147483648" },
    { "new:5;cas:5,2147483647", "do:gad", "2147483647" },
    { "new:5;cas:5,2147483647", "do:dg", "2147483646" },
    { "new:5;cas:5,2147483647", "do:gaa:9", "2147483647" },
    { "new:5;cas:5,2147483647", "do:gaa:-9", "2147483647" },
    { "new:5;cas:5,2147483647", "do:gaa:2147483647", "2147483647" },
    { "new:5;cas:5,2147483647", "do:aag:9", "-2147483640" },
    { "new:5;cas:5,2147483647", "do:aag:-9", "2147483638" },
    { "new:5;cas:5,2147483647", "do:aag:2147483647", "-2" },
    { "new:5;cas:5,2147483647", "do:aag:-2147483648", "-1" },
    { "new:5;wcas:5,9", "get", "9" },
    { "new:5;wcas:5,9", "do:set:9", "done" },
    { "new:5;wcas:5,9", "do:set:-1", "done" },
    { "new:5;wcas:5,9", "do:set:2147483647", "done" },
    { "new:5;wcas:5,9", "do:set:-2147483648", "done" },
    { "new:5;wcas:5,9", "do:lz:9", "done" },
    { "new:5;wcas:5,9", "do:gas:9", "9" },
    { "new:5;wcas:5,9", "do:cas:5,9", "false" },
    { "new:5;wcas:5,9", "do:cas:6,9", "false" },
    { "new:5;wcas:5,9", "do:cas:0,1", "false" },
    { "new:5;wcas:5,9", "do:wcas:5,9", "false" },
    { "new:5;wcas:5,9", "do:wcas:6,9", "false" },
    { "new:5;wcas:5,9", "do:gai", "9" },
    { "new:5;wcas:5,9", "do:ig", "10" },
    { "new:5;wcas:5,9", "do:gad", "9" },
    { "new:5;wcas:5,9", "do:dg", "8" },
    { "new:5;wcas:5,9", "do:gaa:9", "9" },
    { "new:5;wcas:5,9", "do:gaa:-9", "9" },
    { "new:5;wcas:5,9", "do:gaa:2147483647", "9" },
    { "new:5;wcas:5,9", "do:aag:9", "18" },
    { "new:5;wcas:5,9", "do:aag:-9", "0" },
    { "new:5;wcas:5,9", "do:aag:2147483647", "-2147483640" },
    { "new:5;wcas:5,9", "do:aag:-2147483648", "-2147483639" },
    { "new:5;wcas:6,9", "get", "5" },
    { "new:5;wcas:6,9", "do:set:9", "done" },
    { "new:5;wcas:6,9", "do:set:-1", "done" },
    { "new:5;wcas:6,9", "do:set:2147483647", "done" },
    { "new:5;wcas:6,9", "do:set:-2147483648", "done" },
    { "new:5;wcas:6,9", "do:lz:9", "done" },
    { "new:5;wcas:6,9", "do:gas:9", "5" },
    { "new:5;wcas:6,9", "do:cas:5,9", "true" },
    { "new:5;wcas:6,9", "do:cas:6,9", "false" },
    { "new:5;wcas:6,9", "do:cas:0,1", "false" },
    { "new:5;wcas:6,9", "do:wcas:5,9", "true" },
    { "new:5;wcas:6,9", "do:wcas:6,9", "false" },
    { "new:5;wcas:6,9", "do:gai", "5" },
    { "new:5;wcas:6,9", "do:ig", "6" },
    { "new:5;wcas:6,9", "do:gad", "5" },
    { "new:5;wcas:6,9", "do:dg", "4" },
    { "new:5;wcas:6,9", "do:gaa:9", "5" },
    { "new:5;wcas:6,9", "do:gaa:-9", "5" },
    { "new:5;wcas:6,9", "do:gaa:2147483647", "5" },
    { "new:5;wcas:6,9", "do:aag:9", "14" },
    { "new:5;wcas:6,9", "do:aag:-9", "-4" },
    { "new:5;wcas:6,9", "do:aag:2147483647", "-2147483644" },
    { "new:5;wcas:6,9", "do:aag:-2147483648", "-2147483643" },
    { "new:0;cas:0,1", "get", "1" },
    { "new:0;cas:0,1", "do:set:9", "done" },
    { "new:0;cas:0,1", "do:set:-1", "done" },
    { "new:0;cas:0,1", "do:set:2147483647", "done" },
    { "new:0;cas:0,1", "do:set:-2147483648", "done" },
    { "new:0;cas:0,1", "do:lz:9", "done" },
    { "new:0;cas:0,1", "do:gas:9", "1" },
    { "new:0;cas:0,1", "do:cas:5,9", "false" },
    { "new:0;cas:0,1", "do:cas:6,9", "false" },
    { "new:0;cas:0,1", "do:cas:0,1", "false" },
    { "new:0;cas:0,1", "do:wcas:5,9", "false" },
    { "new:0;cas:0,1", "do:wcas:6,9", "false" },
    { "new:0;cas:0,1", "do:gai", "1" },
    { "new:0;cas:0,1", "do:ig", "2" },
    { "new:0;cas:0,1", "do:gad", "1" },
    { "new:0;cas:0,1", "do:dg", "0" },
    { "new:0;cas:0,1", "do:gaa:9", "1" },
    { "new:0;cas:0,1", "do:gaa:-9", "1" },
    { "new:0;cas:0,1", "do:gaa:2147483647", "1" },
    { "new:0;cas:0,1", "do:aag:9", "10" },
    { "new:0;cas:0,1", "do:aag:-9", "-8" },
    { "new:0;cas:0,1", "do:aag:2147483647", "-2147483648" },
    { "new:0;cas:0,1", "do:aag:-2147483648", "-2147483647" },
    { "new:-2147483648;cas:-2147483648,2147483647", "get", "2147483647" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:set:9", "done" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:set:-1", "done" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:set:2147483647", "done" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:set:-2147483648", "done" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:lz:9", "done" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:gas:9", "2147483647" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:cas:5,9", "false" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:cas:6,9", "false" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:cas:0,1", "false" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:wcas:5,9", "false" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:wcas:6,9", "false" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:gai", "2147483647" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:ig", "-2147483648" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:gad", "2147483647" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:dg", "2147483646" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:gaa:9", "2147483647" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:gaa:-9", "2147483647" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:gaa:2147483647", "2147483647" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:aag:9", "-2147483640" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:aag:-9", "2147483638" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:aag:2147483647", "-2" },
    { "new:-2147483648;cas:-2147483648,2147483647", "do:aag:-2147483648", "-1" },
    { "new;set:1;ig;ig;gad", "get", "2" },
    { "new;set:1;ig;ig;gad", "do:set:9", "done" },
    { "new;set:1;ig;ig;gad", "do:set:-1", "done" },
    { "new;set:1;ig;ig;gad", "do:set:2147483647", "done" },
    { "new;set:1;ig;ig;gad", "do:set:-2147483648", "done" },
    { "new;set:1;ig;ig;gad", "do:lz:9", "done" },
    { "new;set:1;ig;ig;gad", "do:gas:9", "2" },
    { "new;set:1;ig;ig;gad", "do:cas:5,9", "false" },
    { "new;set:1;ig;ig;gad", "do:cas:6,9", "false" },
    { "new;set:1;ig;ig;gad", "do:cas:0,1", "false" },
    { "new;set:1;ig;ig;gad", "do:wcas:5,9", "false" },
    { "new;set:1;ig;ig;gad", "do:wcas:6,9", "false" },
    { "new;set:1;ig;ig;gad", "do:gai", "2" },
    { "new;set:1;ig;ig;gad", "do:ig", "3" },
    { "new;set:1;ig;ig;gad", "do:gad", "2" },
    { "new;set:1;ig;ig;gad", "do:dg", "1" },
    { "new;set:1;ig;ig;gad", "do:gaa:9", "2" },
    { "new;set:1;ig;ig;gad", "do:gaa:-9", "2" },
    { "new;set:1;ig;ig;gad", "do:gaa:2147483647", "2" },
    { "new;set:1;ig;ig;gad", "do:aag:9", "11" },
    { "new;set:1;ig;ig;gad", "do:aag:-9", "-7" },
    { "new;set:1;ig;ig;gad", "do:aag:2147483647", "-2147483647" },
    { "new;set:1;ig;ig;gad", "do:aag:-2147483648", "-2147483646" },
    { "new;gas:3;aag:4;ig", "get", "8" },
    { "new;gas:3;aag:4;ig", "do:set:9", "done" },
    { "new;gas:3;aag:4;ig", "do:set:-1", "done" },
    { "new;gas:3;aag:4;ig", "do:set:2147483647", "done" },
    { "new;gas:3;aag:4;ig", "do:set:-2147483648", "done" },
    { "new;gas:3;aag:4;ig", "do:lz:9", "done" },
    { "new;gas:3;aag:4;ig", "do:gas:9", "8" },
    { "new;gas:3;aag:4;ig", "do:cas:5,9", "false" },
    { "new;gas:3;aag:4;ig", "do:cas:6,9", "false" },
    { "new;gas:3;aag:4;ig", "do:cas:0,1", "false" },
    { "new;gas:3;aag:4;ig", "do:wcas:5,9", "false" },
    { "new;gas:3;aag:4;ig", "do:wcas:6,9", "false" },
    { "new;gas:3;aag:4;ig", "do:gai", "8" },
    { "new;gas:3;aag:4;ig", "do:ig", "9" },
    { "new;gas:3;aag:4;ig", "do:gad", "8" },
    { "new;gas:3;aag:4;ig", "do:dg", "7" },
    { "new;gas:3;aag:4;ig", "do:gaa:9", "8" },
    { "new;gas:3;aag:4;ig", "do:gaa:-9", "8" },
    { "new;gas:3;aag:4;ig", "do:gaa:2147483647", "8" },
    { "new;gas:3;aag:4;ig", "do:aag:9", "17" },
    { "new;gas:3;aag:4;ig", "do:aag:-9", "-1" },
    { "new;gas:3;aag:4;ig", "do:aag:2147483647", "-2147483641" },
    { "new;gas:3;aag:4;ig", "do:aag:-2147483648", "-2147483640" },
    { "new:2147483646;ig;ig", "get", "-2147483648" },
    { "new:2147483646;ig;ig", "do:set:9", "done" },
    { "new:2147483646;ig;ig", "do:set:-1", "done" },
    { "new:2147483646;ig;ig", "do:set:2147483647", "done" },
    { "new:2147483646;ig;ig", "do:set:-2147483648", "done" },
    { "new:2147483646;ig;ig", "do:lz:9", "done" },
    { "new:2147483646;ig;ig", "do:gas:9", "-2147483648" },
    { "new:2147483646;ig;ig", "do:cas:5,9", "false" },
    { "new:2147483646;ig;ig", "do:cas:6,9", "false" },
    { "new:2147483646;ig;ig", "do:cas:0,1", "false" },
    { "new:2147483646;ig;ig", "do:wcas:5,9", "false" },
    { "new:2147483646;ig;ig", "do:wcas:6,9", "false" },
    { "new:2147483646;ig;ig", "do:gai", "-2147483648" },
    { "new:2147483646;ig;ig", "do:ig", "-2147483647" },
    { "new:2147483646;ig;ig", "do:gad", "-2147483648" },
    { "new:2147483646;ig;ig", "do:dg", "2147483647" },
    { "new:2147483646;ig;ig", "do:gaa:9", "-2147483648" },
    { "new:2147483646;ig;ig", "do:gaa:-9", "-2147483648" },
    { "new:2147483646;ig;ig", "do:gaa:2147483647", "-2147483648" },
    { "new:2147483646;ig;ig", "do:aag:9", "-2147483639" },
    { "new:2147483646;ig;ig", "do:aag:-9", "2147483639" },
    { "new:2147483646;ig;ig", "do:aag:2147483647", "-1" },
    { "new:2147483646;ig;ig", "do:aag:-2147483648", "0" },
    { "new:-2147483647;dg;dg", "get", "2147483647" },
    { "new:-2147483647;dg;dg", "do:set:9", "done" },
    { "new:-2147483647;dg;dg", "do:set:-1", "done" },
    { "new:-2147483647;dg;dg", "do:set:2147483647", "done" },
    { "new:-2147483647;dg;dg", "do:set:-2147483648", "done" },
    { "new:-2147483647;dg;dg", "do:lz:9", "done" },
    { "new:-2147483647;dg;dg", "do:gas:9", "2147483647" },
    { "new:-2147483647;dg;dg", "do:cas:5,9", "false" },
    { "new:-2147483647;dg;dg", "do:cas:6,9", "false" },
    { "new:-2147483647;dg;dg", "do:cas:0,1", "false" },
    { "new:-2147483647;dg;dg", "do:wcas:5,9", "false" },
    { "new:-2147483647;dg;dg", "do:wcas:6,9", "false" },
    { "new:-2147483647;dg;dg", "do:gai", "2147483647" },
    { "new:-2147483647;dg;dg", "do:ig", "-2147483648" },
    { "new:-2147483647;dg;dg", "do:gad", "2147483647" },
    { "new:-2147483647;dg;dg", "do:dg", "2147483646" },
    { "new:-2147483647;dg;dg", "do:gaa:9", "2147483647" },
    { "new:-2147483647;dg;dg", "do:gaa:-9", "2147483647" },
    { "new:-2147483647;dg;dg", "do:gaa:2147483647", "2147483647" },
    { "new:-2147483647;dg;dg", "do:aag:9", "-2147483640" },
    { "new:-2147483647;dg;dg", "do:aag:-9", "2147483638" },
    { "new:-2147483647;dg;dg", "do:aag:2147483647", "-2" },
    { "new:-2147483647;dg;dg", "do:aag:-2147483648", "-1" },
    { "new:5;set:9;ig", "get", "10" },
    { "new:5;set:9;ig", "do:set:9", "done" },
    { "new:5;set:9;ig", "do:set:-1", "done" },
    { "new:5;set:9;ig", "do:set:2147483647", "done" },
    { "new:5;set:9;ig", "do:set:-2147483648", "done" },
    { "new:5;set:9;ig", "do:lz:9", "done" },
    { "new:5;set:9;ig", "do:gas:9", "10" },
    { "new:5;set:9;ig", "do:cas:5,9", "false" },
    { "new:5;set:9;ig", "do:cas:6,9", "false" },
    { "new:5;set:9;ig", "do:cas:0,1", "false" },
    { "new:5;set:9;ig", "do:wcas:5,9", "false" },
    { "new:5;set:9;ig", "do:wcas:6,9", "false" },
    { "new:5;set:9;ig", "do:gai", "10" },
    { "new:5;set:9;ig", "do:ig", "11" },
    { "new:5;set:9;ig", "do:gad", "10" },
    { "new:5;set:9;ig", "do:dg", "9" },
    { "new:5;set:9;ig", "do:gaa:9", "10" },
    { "new:5;set:9;ig", "do:gaa:-9", "10" },
    { "new:5;set:9;ig", "do:gaa:2147483647", "10" },
    { "new:5;set:9;ig", "do:aag:9", "19" },
    { "new:5;set:9;ig", "do:aag:-9", "1" },
    { "new:5;set:9;ig", "do:aag:2147483647", "-2147483639" },
    { "new:5;set:9;ig", "do:aag:-2147483648", "-2147483638" },
};


//---- What java answered, asked of this one ------------------------------

static const Integer AI63_ROWS_LEN = sizeof(AI63_ROWS)/sizeof(AI63_ROWS[0]);

static String AiSayNumber(
    /* [in] */ Integer v)
{
    return String::Format("%d", v);
}

/** One op applied to a. "" went through, "!Xxx" was refused, otherwise what it
    handed back. */
static String AiDoThis(
    /* [in] */ IAtomicInteger* a,
    /* [in] */ const char* op)
{
    if (a == nullptr) {
        return String("");
    }
    String s = String(op);
    Integer colon = s.IndexOf(':');
    String tag = colon < 0 ? s : s.Substring(0, colon);
    String tail = colon < 0 ? String("") : s.Substring(colon + 1);
    if (tag.Equals(String("set"))) {
        ECode ec = a->Set((Integer) strtol(tail.string(), nullptr, 10));
        if (FAILED(ec)) {
            return String("!SetRefused");
        }
        return String("");
    }
    // lazySet is what java calls it; the interface spells it the way it is
    // spelled, which is not the way it is said.
    if (tag.Equals(String("lz"))) {
        ECode ec = a->LzaySet((Integer) strtol(tail.string(), nullptr, 10));
        if (FAILED(ec)) {
            return String("!LazySetRefused");
        }
        return String("");
    }
    if (tag.Equals(String("gas"))) {
        Integer prev = 0;
        ECode ec = a->GetAndSet((Integer) strtol(tail.string(), nullptr, 10), prev);
        if (FAILED(ec)) {
            return String("!GetAndSetRefused");
        }
        return AiSayNumber(prev);
    }
    if (tag.Equals(String("gaa"))) {
        Integer prev = 0;
        ECode ec = a->GetAndAdd((Integer) strtol(tail.string(), nullptr, 10), prev);
        if (FAILED(ec)) {
            return String("!GetAndAddRefused");
        }
        return AiSayNumber(prev);
    }
    if (tag.Equals(String("aag"))) {
        Integer now = 0;
        ECode ec = a->AddAndGet((Integer) strtol(tail.string(), nullptr, 10), now);
        if (FAILED(ec)) {
            return String("!AddAndGetRefused");
        }
        return AiSayNumber(now);
    }
    if (tag.Equals(String("cas")) || tag.Equals(String("wcas"))) {
        Integer comma = tail.IndexOf(',');
        Boolean went = false;
        ECode ec = tag.Equals(String("cas"))
                ? a->CompareAndSet(
                        (Integer) strtol(tail.Substring(0, comma).string(), nullptr, 10),
                        (Integer) strtol(tail.Substring(comma + 1).string(), nullptr, 10),
                        &went)
                : a->WeakCompareAndSet(
                        (Integer) strtol(tail.Substring(0, comma).string(), nullptr, 10),
                        (Integer) strtol(tail.Substring(comma + 1).string(), nullptr, 10),
                        &went);
        if (FAILED(ec)) {
            return String("!CompareAndSetRefused");
        }
        return String(went ? "true" : "false");
    }
    Integer got = 0;
    ECode ec = NOERROR;
    if (tag.Equals(String("gai"))) {
        ec = a->GetAndIncrement(got);
    } else if (tag.Equals(String("ig"))) {
        ec = a->IncrementAndGet(got);
    } else if (tag.Equals(String("gad"))) {
        ec = a->GetAndDecrement(got);
    } else if (tag.Equals(String("dg"))) {
        ec = a->DecrementAndGet(got);
    } else {
        return String("!UnknownOp");
    }
    if (FAILED(ec)) {
        return String("!CountRefused");
    }
    return AiSayNumber(got);
}

/** Builds an AtomicInteger from a spec. "" all the way; "!Xxx" means some op
    was refused on the way. */
static String AiBuildThis(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<IAtomicInteger>& out)
{
    out = nullptr;
    String s = String(spec);
    Integer len = s.GetLength();
    Integer i = 0;
    while (i < len) {
        Integer end = i;
        while (end < len && s.GetChar(end) != ';') end++;
        String one = s.Substring(i, end);
        if (one.GetLength() > 0) {
            if (one.Equals(String("new"))) {
                ECode ec = CAtomicInteger::New(
                        IID_IAtomicInteger, (IInterface**)&out);
                if (FAILED(ec)) {
                    return String("!NewRefused");
                }
            } else if (one.StartsWith(String("new:"))) {
                ECode ec = CAtomicInteger::New(
                        (Integer) strtol(one.Substring(4).string(), nullptr, 10),
                        IID_IAtomicInteger, (IInterface**)&out);
                if (FAILED(ec)) {
                    return String("!NewRefused");
                }
            } else {
                String r = AiDoThis(out, one.string());
                if (r.StartsWith(String("!"))) {
                    return r;
                }
            }
        }
        i = end < len ? end + 1 : len;
    }
    return String("");
}

/**
 * Every row of what java answered for a count that several threads may change
 * at once, /home/xilong/hd8t/tmp/jprobe/ai63.txt, asked of this one. What it
 * holds is all one can ask of it, and every one of those numbers is fixed:
 * adding and taking away run off either end the way a Java int does.
 */
TEST(AtomicIntegerTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes)
{
    for (Integer i = 0;  i < AI63_ROWS_LEN;  i++) {
        AutoPtr<IAtomicInteger> atomic;
        String trouble = AiBuildThis(AI63_ROWS[i].spec, atomic);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        }
        else if (strncmp(AI63_ROWS[i].ask, "do:", 3) == 0) {
            got = AiDoThis(atomic, AI63_ROWS[i].ask + 3);
            if (got.GetLength() == 0) {
                got = String("done");
            }
        }
        else {
            Integer value = 0;
            ECode ec = atomic->Get(value);
            got = FAILED(ec) ? String("!GetRefused") : AiSayNumber(value);
        }
        String expected(AI63_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected))
                << "spec=" << AI63_ROWS[i].spec
                << " ask=" << AI63_ROWS[i].ask
                << " expected=" << AI63_ROWS[i].answer
                << " got=" << got.string();
    }
}

