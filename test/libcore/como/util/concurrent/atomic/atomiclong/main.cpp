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
#include <cstdlib>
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

static const struct {
    const char* spec;
    const char* ask;
    const char* answer;
} AL64_ROWS[] = {
    { "new", "get", "0" },
    { "new", "do:set:9", "done" },
    { "new", "do:set:-1", "done" },
    { "new", "do:set:9223372036854775807", "done" },
    { "new", "do:set:-9223372036854775808", "done" },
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
    { "new", "do:gaa:9223372036854775807", "0" },
    { "new", "do:aag:9", "9" },
    { "new", "do:aag:-9", "-9" },
    { "new", "do:aag:9223372036854775807", "9223372036854775807" },
    { "new", "do:aag:-9223372036854775808", "-9223372036854775808" },
    { "new:0", "get", "0" },
    { "new:0", "do:set:9", "done" },
    { "new:0", "do:set:-1", "done" },
    { "new:0", "do:set:9223372036854775807", "done" },
    { "new:0", "do:set:-9223372036854775808", "done" },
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
    { "new:0", "do:gaa:9223372036854775807", "0" },
    { "new:0", "do:aag:9", "9" },
    { "new:0", "do:aag:-9", "-9" },
    { "new:0", "do:aag:9223372036854775807", "9223372036854775807" },
    { "new:0", "do:aag:-9223372036854775808", "-9223372036854775808" },
    { "new:1", "get", "1" },
    { "new:1", "do:set:9", "done" },
    { "new:1", "do:set:-1", "done" },
    { "new:1", "do:set:9223372036854775807", "done" },
    { "new:1", "do:set:-9223372036854775808", "done" },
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
    { "new:1", "do:gaa:9223372036854775807", "1" },
    { "new:1", "do:aag:9", "10" },
    { "new:1", "do:aag:-9", "-8" },
    { "new:1", "do:aag:9223372036854775807", "-9223372036854775808" },
    { "new:1", "do:aag:-9223372036854775808", "-9223372036854775807" },
    { "new:-1", "get", "-1" },
    { "new:-1", "do:set:9", "done" },
    { "new:-1", "do:set:-1", "done" },
    { "new:-1", "do:set:9223372036854775807", "done" },
    { "new:-1", "do:set:-9223372036854775808", "done" },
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
    { "new:-1", "do:gaa:9223372036854775807", "-1" },
    { "new:-1", "do:aag:9", "8" },
    { "new:-1", "do:aag:-9", "-10" },
    { "new:-1", "do:aag:9223372036854775807", "9223372036854775806" },
    { "new:-1", "do:aag:-9223372036854775808", "9223372036854775807" },
    { "new:9", "get", "9" },
    { "new:9", "do:set:9", "done" },
    { "new:9", "do:set:-1", "done" },
    { "new:9", "do:set:9223372036854775807", "done" },
    { "new:9", "do:set:-9223372036854775808", "done" },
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
    { "new:9", "do:gaa:9223372036854775807", "9" },
    { "new:9", "do:aag:9", "18" },
    { "new:9", "do:aag:-9", "0" },
    { "new:9", "do:aag:9223372036854775807", "-9223372036854775800" },
    { "new:9", "do:aag:-9223372036854775808", "-9223372036854775799" },
    { "new:100", "get", "100" },
    { "new:100", "do:set:9", "done" },
    { "new:100", "do:set:-1", "done" },
    { "new:100", "do:set:9223372036854775807", "done" },
    { "new:100", "do:set:-9223372036854775808", "done" },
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
    { "new:100", "do:gaa:9223372036854775807", "100" },
    { "new:100", "do:aag:9", "109" },
    { "new:100", "do:aag:-9", "91" },
    { "new:100", "do:aag:9223372036854775807", "-9223372036854775709" },
    { "new:100", "do:aag:-9223372036854775808", "-9223372036854775708" },
    { "new:9223372036854775807", "get", "9223372036854775807" },
    { "new:9223372036854775807", "do:set:9", "done" },
    { "new:9223372036854775807", "do:set:-1", "done" },
    { "new:9223372036854775807", "do:set:9223372036854775807", "done" },
    { "new:9223372036854775807", "do:set:-9223372036854775808", "done" },
    { "new:9223372036854775807", "do:lz:9", "done" },
    { "new:9223372036854775807", "do:gas:9", "9223372036854775807" },
    { "new:9223372036854775807", "do:cas:5,9", "false" },
    { "new:9223372036854775807", "do:cas:6,9", "false" },
    { "new:9223372036854775807", "do:cas:0,1", "false" },
    { "new:9223372036854775807", "do:wcas:5,9", "false" },
    { "new:9223372036854775807", "do:wcas:6,9", "false" },
    { "new:9223372036854775807", "do:gai", "9223372036854775807" },
    { "new:9223372036854775807", "do:ig", "-9223372036854775808" },
    { "new:9223372036854775807", "do:gad", "9223372036854775807" },
    { "new:9223372036854775807", "do:dg", "9223372036854775806" },
    { "new:9223372036854775807", "do:gaa:9", "9223372036854775807" },
    { "new:9223372036854775807", "do:gaa:-9", "9223372036854775807" },
    { "new:9223372036854775807", "do:gaa:9223372036854775807", "9223372036854775807" },
    { "new:9223372036854775807", "do:aag:9", "-9223372036854775800" },
    { "new:9223372036854775807", "do:aag:-9", "9223372036854775798" },
    { "new:9223372036854775807", "do:aag:9223372036854775807", "-2" },
    { "new:9223372036854775807", "do:aag:-9223372036854775808", "-1" },
    { "new:-9223372036854775808", "get", "-9223372036854775808" },
    { "new:-9223372036854775808", "do:set:9", "done" },
    { "new:-9223372036854775808", "do:set:-1", "done" },
    { "new:-9223372036854775808", "do:set:9223372036854775807", "done" },
    { "new:-9223372036854775808", "do:set:-9223372036854775808", "done" },
    { "new:-9223372036854775808", "do:lz:9", "done" },
    { "new:-9223372036854775808", "do:gas:9", "-9223372036854775808" },
    { "new:-9223372036854775808", "do:cas:5,9", "false" },
    { "new:-9223372036854775808", "do:cas:6,9", "false" },
    { "new:-9223372036854775808", "do:cas:0,1", "false" },
    { "new:-9223372036854775808", "do:wcas:5,9", "false" },
    { "new:-9223372036854775808", "do:wcas:6,9", "false" },
    { "new:-9223372036854775808", "do:gai", "-9223372036854775808" },
    { "new:-9223372036854775808", "do:ig", "-9223372036854775807" },
    { "new:-9223372036854775808", "do:gad", "-9223372036854775808" },
    { "new:-9223372036854775808", "do:dg", "9223372036854775807" },
    { "new:-9223372036854775808", "do:gaa:9", "-9223372036854775808" },
    { "new:-9223372036854775808", "do:gaa:-9", "-9223372036854775808" },
    { "new:-9223372036854775808", "do:gaa:9223372036854775807", "-9223372036854775808" },
    { "new:-9223372036854775808", "do:aag:9", "-9223372036854775799" },
    { "new:-9223372036854775808", "do:aag:-9", "9223372036854775799" },
    { "new:-9223372036854775808", "do:aag:9223372036854775807", "-1" },
    { "new:-9223372036854775808", "do:aag:-9223372036854775808", "0" },
    { "new:9223372036854775806", "get", "9223372036854775806" },
    { "new:9223372036854775806", "do:set:9", "done" },
    { "new:9223372036854775806", "do:set:-1", "done" },
    { "new:9223372036854775806", "do:set:9223372036854775807", "done" },
    { "new:9223372036854775806", "do:set:-9223372036854775808", "done" },
    { "new:9223372036854775806", "do:lz:9", "done" },
    { "new:9223372036854775806", "do:gas:9", "9223372036854775806" },
    { "new:9223372036854775806", "do:cas:5,9", "false" },
    { "new:9223372036854775806", "do:cas:6,9", "false" },
    { "new:9223372036854775806", "do:cas:0,1", "false" },
    { "new:9223372036854775806", "do:wcas:5,9", "false" },
    { "new:9223372036854775806", "do:wcas:6,9", "false" },
    { "new:9223372036854775806", "do:gai", "9223372036854775806" },
    { "new:9223372036854775806", "do:ig", "9223372036854775807" },
    { "new:9223372036854775806", "do:gad", "9223372036854775806" },
    { "new:9223372036854775806", "do:dg", "9223372036854775805" },
    { "new:9223372036854775806", "do:gaa:9", "9223372036854775806" },
    { "new:9223372036854775806", "do:gaa:-9", "9223372036854775806" },
    { "new:9223372036854775806", "do:gaa:9223372036854775807", "9223372036854775806" },
    { "new:9223372036854775806", "do:aag:9", "-9223372036854775801" },
    { "new:9223372036854775806", "do:aag:-9", "9223372036854775797" },
    { "new:9223372036854775806", "do:aag:9223372036854775807", "-3" },
    { "new:9223372036854775806", "do:aag:-9223372036854775808", "-2" },
    { "new:-9223372036854775807", "get", "-9223372036854775807" },
    { "new:-9223372036854775807", "do:set:9", "done" },
    { "new:-9223372036854775807", "do:set:-1", "done" },
    { "new:-9223372036854775807", "do:set:9223372036854775807", "done" },
    { "new:-9223372036854775807", "do:set:-9223372036854775808", "done" },
    { "new:-9223372036854775807", "do:lz:9", "done" },
    { "new:-9223372036854775807", "do:gas:9", "-9223372036854775807" },
    { "new:-9223372036854775807", "do:cas:5,9", "false" },
    { "new:-9223372036854775807", "do:cas:6,9", "false" },
    { "new:-9223372036854775807", "do:cas:0,1", "false" },
    { "new:-9223372036854775807", "do:wcas:5,9", "false" },
    { "new:-9223372036854775807", "do:wcas:6,9", "false" },
    { "new:-9223372036854775807", "do:gai", "-9223372036854775807" },
    { "new:-9223372036854775807", "do:ig", "-9223372036854775806" },
    { "new:-9223372036854775807", "do:gad", "-9223372036854775807" },
    { "new:-9223372036854775807", "do:dg", "-9223372036854775808" },
    { "new:-9223372036854775807", "do:gaa:9", "-9223372036854775807" },
    { "new:-9223372036854775807", "do:gaa:-9", "-9223372036854775807" },
    { "new:-9223372036854775807", "do:gaa:9223372036854775807", "-9223372036854775807" },
    { "new:-9223372036854775807", "do:aag:9", "-9223372036854775798" },
    { "new:-9223372036854775807", "do:aag:-9", "9223372036854775800" },
    { "new:-9223372036854775807", "do:aag:9223372036854775807", "0" },
    { "new:-9223372036854775807", "do:aag:-9223372036854775808", "1" },
    { "new:5;set:9", "get", "9" },
    { "new:5;set:9", "do:set:9", "done" },
    { "new:5;set:9", "do:set:-1", "done" },
    { "new:5;set:9", "do:set:9223372036854775807", "done" },
    { "new:5;set:9", "do:set:-9223372036854775808", "done" },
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
    { "new:5;set:9", "do:gaa:9223372036854775807", "9" },
    { "new:5;set:9", "do:aag:9", "18" },
    { "new:5;set:9", "do:aag:-9", "0" },
    { "new:5;set:9", "do:aag:9223372036854775807", "-9223372036854775800" },
    { "new:5;set:9", "do:aag:-9223372036854775808", "-9223372036854775799" },
    { "new:5;set:0", "get", "0" },
    { "new:5;set:0", "do:set:9", "done" },
    { "new:5;set:0", "do:set:-1", "done" },
    { "new:5;set:0", "do:set:9223372036854775807", "done" },
    { "new:5;set:0", "do:set:-9223372036854775808", "done" },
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
    { "new:5;set:0", "do:gaa:9223372036854775807", "0" },
    { "new:5;set:0", "do:aag:9", "9" },
    { "new:5;set:0", "do:aag:-9", "-9" },
    { "new:5;set:0", "do:aag:9223372036854775807", "9223372036854775807" },
    { "new:5;set:0", "do:aag:-9223372036854775808", "-9223372036854775808" },
    { "new:5;set:-1", "get", "-1" },
    { "new:5;set:-1", "do:set:9", "done" },
    { "new:5;set:-1", "do:set:-1", "done" },
    { "new:5;set:-1", "do:set:9223372036854775807", "done" },
    { "new:5;set:-1", "do:set:-9223372036854775808", "done" },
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
    { "new:5;set:-1", "do:gaa:9223372036854775807", "-1" },
    { "new:5;set:-1", "do:aag:9", "8" },
    { "new:5;set:-1", "do:aag:-9", "-10" },
    { "new:5;set:-1", "do:aag:9223372036854775807", "9223372036854775806" },
    { "new:5;set:-1", "do:aag:-9223372036854775808", "9223372036854775807" },
    { "new:5;set:9223372036854775807", "get", "9223372036854775807" },
    { "new:5;set:9223372036854775807", "do:set:9", "done" },
    { "new:5;set:9223372036854775807", "do:set:-1", "done" },
    { "new:5;set:9223372036854775807", "do:set:9223372036854775807", "done" },
    { "new:5;set:9223372036854775807", "do:set:-9223372036854775808", "done" },
    { "new:5;set:9223372036854775807", "do:lz:9", "done" },
    { "new:5;set:9223372036854775807", "do:gas:9", "9223372036854775807" },
    { "new:5;set:9223372036854775807", "do:cas:5,9", "false" },
    { "new:5;set:9223372036854775807", "do:cas:6,9", "false" },
    { "new:5;set:9223372036854775807", "do:cas:0,1", "false" },
    { "new:5;set:9223372036854775807", "do:wcas:5,9", "false" },
    { "new:5;set:9223372036854775807", "do:wcas:6,9", "false" },
    { "new:5;set:9223372036854775807", "do:gai", "9223372036854775807" },
    { "new:5;set:9223372036854775807", "do:ig", "-9223372036854775808" },
    { "new:5;set:9223372036854775807", "do:gad", "9223372036854775807" },
    { "new:5;set:9223372036854775807", "do:dg", "9223372036854775806" },
    { "new:5;set:9223372036854775807", "do:gaa:9", "9223372036854775807" },
    { "new:5;set:9223372036854775807", "do:gaa:-9", "9223372036854775807" },
    { "new:5;set:9223372036854775807", "do:gaa:9223372036854775807", "9223372036854775807" },
    { "new:5;set:9223372036854775807", "do:aag:9", "-9223372036854775800" },
    { "new:5;set:9223372036854775807", "do:aag:-9", "9223372036854775798" },
    { "new:5;set:9223372036854775807", "do:aag:9223372036854775807", "-2" },
    { "new:5;set:9223372036854775807", "do:aag:-9223372036854775808", "-1" },
    { "new:5;set:-9223372036854775808", "get", "-9223372036854775808" },
    { "new:5;set:-9223372036854775808", "do:set:9", "done" },
    { "new:5;set:-9223372036854775808", "do:set:-1", "done" },
    { "new:5;set:-9223372036854775808", "do:set:9223372036854775807", "done" },
    { "new:5;set:-9223372036854775808", "do:set:-9223372036854775808", "done" },
    { "new:5;set:-9223372036854775808", "do:lz:9", "done" },
    { "new:5;set:-9223372036854775808", "do:gas:9", "-9223372036854775808" },
    { "new:5;set:-9223372036854775808", "do:cas:5,9", "false" },
    { "new:5;set:-9223372036854775808", "do:cas:6,9", "false" },
    { "new:5;set:-9223372036854775808", "do:cas:0,1", "false" },
    { "new:5;set:-9223372036854775808", "do:wcas:5,9", "false" },
    { "new:5;set:-9223372036854775808", "do:wcas:6,9", "false" },
    { "new:5;set:-9223372036854775808", "do:gai", "-9223372036854775808" },
    { "new:5;set:-9223372036854775808", "do:ig", "-9223372036854775807" },
    { "new:5;set:-9223372036854775808", "do:gad", "-9223372036854775808" },
    { "new:5;set:-9223372036854775808", "do:dg", "9223372036854775807" },
    { "new:5;set:-9223372036854775808", "do:gaa:9", "-9223372036854775808" },
    { "new:5;set:-9223372036854775808", "do:gaa:-9", "-9223372036854775808" },
    { "new:5;set:-9223372036854775808", "do:gaa:9223372036854775807", "-9223372036854775808" },
    { "new:5;set:-9223372036854775808", "do:aag:9", "-9223372036854775799" },
    { "new:5;set:-9223372036854775808", "do:aag:-9", "9223372036854775799" },
    { "new:5;set:-9223372036854775808", "do:aag:9223372036854775807", "-1" },
    { "new:5;set:-9223372036854775808", "do:aag:-9223372036854775808", "0" },
    { "new:5;lz:9", "get", "9" },
    { "new:5;lz:9", "do:set:9", "done" },
    { "new:5;lz:9", "do:set:-1", "done" },
    { "new:5;lz:9", "do:set:9223372036854775807", "done" },
    { "new:5;lz:9", "do:set:-9223372036854775808", "done" },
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
    { "new:5;lz:9", "do:gaa:9223372036854775807", "9" },
    { "new:5;lz:9", "do:aag:9", "18" },
    { "new:5;lz:9", "do:aag:-9", "0" },
    { "new:5;lz:9", "do:aag:9223372036854775807", "-9223372036854775800" },
    { "new:5;lz:9", "do:aag:-9223372036854775808", "-9223372036854775799" },
    { "new:5;lz:-9223372036854775808", "get", "-9223372036854775808" },
    { "new:5;lz:-9223372036854775808", "do:set:9", "done" },
    { "new:5;lz:-9223372036854775808", "do:set:-1", "done" },
    { "new:5;lz:-9223372036854775808", "do:set:9223372036854775807", "done" },
    { "new:5;lz:-9223372036854775808", "do:set:-9223372036854775808", "done" },
    { "new:5;lz:-9223372036854775808", "do:lz:9", "done" },
    { "new:5;lz:-9223372036854775808", "do:gas:9", "-9223372036854775808" },
    { "new:5;lz:-9223372036854775808", "do:cas:5,9", "false" },
    { "new:5;lz:-9223372036854775808", "do:cas:6,9", "false" },
    { "new:5;lz:-9223372036854775808", "do:cas:0,1", "false" },
    { "new:5;lz:-9223372036854775808", "do:wcas:5,9", "false" },
    { "new:5;lz:-9223372036854775808", "do:wcas:6,9", "false" },
    { "new:5;lz:-9223372036854775808", "do:gai", "-9223372036854775808" },
    { "new:5;lz:-9223372036854775808", "do:ig", "-9223372036854775807" },
    { "new:5;lz:-9223372036854775808", "do:gad", "-9223372036854775808" },
    { "new:5;lz:-9223372036854775808", "do:dg", "9223372036854775807" },
    { "new:5;lz:-9223372036854775808", "do:gaa:9", "-9223372036854775808" },
    { "new:5;lz:-9223372036854775808", "do:gaa:-9", "-9223372036854775808" },
    { "new:5;lz:-9223372036854775808", "do:gaa:9223372036854775807", "-9223372036854775808" },
    { "new:5;lz:-9223372036854775808", "do:aag:9", "-9223372036854775799" },
    { "new:5;lz:-9223372036854775808", "do:aag:-9", "9223372036854775799" },
    { "new:5;lz:-9223372036854775808", "do:aag:9223372036854775807", "-1" },
    { "new:5;lz:-9223372036854775808", "do:aag:-9223372036854775808", "0" },
    { "new:5;gas:9", "get", "9" },
    { "new:5;gas:9", "do:set:9", "done" },
    { "new:5;gas:9", "do:set:-1", "done" },
    { "new:5;gas:9", "do:set:9223372036854775807", "done" },
    { "new:5;gas:9", "do:set:-9223372036854775808", "done" },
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
    { "new:5;gas:9", "do:gaa:9223372036854775807", "9" },
    { "new:5;gas:9", "do:aag:9", "18" },
    { "new:5;gas:9", "do:aag:-9", "0" },
    { "new:5;gas:9", "do:aag:9223372036854775807", "-9223372036854775800" },
    { "new:5;gas:9", "do:aag:-9223372036854775808", "-9223372036854775799" },
    { "new:5;gas:-1", "get", "-1" },
    { "new:5;gas:-1", "do:set:9", "done" },
    { "new:5;gas:-1", "do:set:-1", "done" },
    { "new:5;gas:-1", "do:set:9223372036854775807", "done" },
    { "new:5;gas:-1", "do:set:-9223372036854775808", "done" },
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
    { "new:5;gas:-1", "do:gaa:9223372036854775807", "-1" },
    { "new:5;gas:-1", "do:aag:9", "8" },
    { "new:5;gas:-1", "do:aag:-9", "-10" },
    { "new:5;gas:-1", "do:aag:9223372036854775807", "9223372036854775806" },
    { "new:5;gas:-1", "do:aag:-9223372036854775808", "9223372036854775807" },
    { "new:5;gai", "get", "6" },
    { "new:5;gai", "do:set:9", "done" },
    { "new:5;gai", "do:set:-1", "done" },
    { "new:5;gai", "do:set:9223372036854775807", "done" },
    { "new:5;gai", "do:set:-9223372036854775808", "done" },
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
    { "new:5;gai", "do:gaa:9223372036854775807", "6" },
    { "new:5;gai", "do:aag:9", "15" },
    { "new:5;gai", "do:aag:-9", "-3" },
    { "new:5;gai", "do:aag:9223372036854775807", "-9223372036854775803" },
    { "new:5;gai", "do:aag:-9223372036854775808", "-9223372036854775802" },
    { "new:5;ig", "get", "6" },
    { "new:5;ig", "do:set:9", "done" },
    { "new:5;ig", "do:set:-1", "done" },
    { "new:5;ig", "do:set:9223372036854775807", "done" },
    { "new:5;ig", "do:set:-9223372036854775808", "done" },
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
    { "new:5;ig", "do:gaa:9223372036854775807", "6" },
    { "new:5;ig", "do:aag:9", "15" },
    { "new:5;ig", "do:aag:-9", "-3" },
    { "new:5;ig", "do:aag:9223372036854775807", "-9223372036854775803" },
    { "new:5;ig", "do:aag:-9223372036854775808", "-9223372036854775802" },
    { "new:5;gad", "get", "4" },
    { "new:5;gad", "do:set:9", "done" },
    { "new:5;gad", "do:set:-1", "done" },
    { "new:5;gad", "do:set:9223372036854775807", "done" },
    { "new:5;gad", "do:set:-9223372036854775808", "done" },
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
    { "new:5;gad", "do:gaa:9223372036854775807", "4" },
    { "new:5;gad", "do:aag:9", "13" },
    { "new:5;gad", "do:aag:-9", "-5" },
    { "new:5;gad", "do:aag:9223372036854775807", "-9223372036854775805" },
    { "new:5;gad", "do:aag:-9223372036854775808", "-9223372036854775804" },
    { "new:5;dg", "get", "4" },
    { "new:5;dg", "do:set:9", "done" },
    { "new:5;dg", "do:set:-1", "done" },
    { "new:5;dg", "do:set:9223372036854775807", "done" },
    { "new:5;dg", "do:set:-9223372036854775808", "done" },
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
    { "new:5;dg", "do:gaa:9223372036854775807", "4" },
    { "new:5;dg", "do:aag:9", "13" },
    { "new:5;dg", "do:aag:-9", "-5" },
    { "new:5;dg", "do:aag:9223372036854775807", "-9223372036854775805" },
    { "new:5;dg", "do:aag:-9223372036854775808", "-9223372036854775804" },
    { "new:9223372036854775807;gai", "get", "-9223372036854775808" },
    { "new:9223372036854775807;gai", "do:set:9", "done" },
    { "new:9223372036854775807;gai", "do:set:-1", "done" },
    { "new:9223372036854775807;gai", "do:set:9223372036854775807", "done" },
    { "new:9223372036854775807;gai", "do:set:-9223372036854775808", "done" },
    { "new:9223372036854775807;gai", "do:lz:9", "done" },
    { "new:9223372036854775807;gai", "do:gas:9", "-9223372036854775808" },
    { "new:9223372036854775807;gai", "do:cas:5,9", "false" },
    { "new:9223372036854775807;gai", "do:cas:6,9", "false" },
    { "new:9223372036854775807;gai", "do:cas:0,1", "false" },
    { "new:9223372036854775807;gai", "do:wcas:5,9", "false" },
    { "new:9223372036854775807;gai", "do:wcas:6,9", "false" },
    { "new:9223372036854775807;gai", "do:gai", "-9223372036854775808" },
    { "new:9223372036854775807;gai", "do:ig", "-9223372036854775807" },
    { "new:9223372036854775807;gai", "do:gad", "-9223372036854775808" },
    { "new:9223372036854775807;gai", "do:dg", "9223372036854775807" },
    { "new:9223372036854775807;gai", "do:gaa:9", "-9223372036854775808" },
    { "new:9223372036854775807;gai", "do:gaa:-9", "-9223372036854775808" },
    { "new:9223372036854775807;gai", "do:gaa:9223372036854775807", "-9223372036854775808" },
    { "new:9223372036854775807;gai", "do:aag:9", "-9223372036854775799" },
    { "new:9223372036854775807;gai", "do:aag:-9", "9223372036854775799" },
    { "new:9223372036854775807;gai", "do:aag:9223372036854775807", "-1" },
    { "new:9223372036854775807;gai", "do:aag:-9223372036854775808", "0" },
    { "new:9223372036854775807;ig", "get", "-9223372036854775808" },
    { "new:9223372036854775807;ig", "do:set:9", "done" },
    { "new:9223372036854775807;ig", "do:set:-1", "done" },
    { "new:9223372036854775807;ig", "do:set:9223372036854775807", "done" },
    { "new:9223372036854775807;ig", "do:set:-9223372036854775808", "done" },
    { "new:9223372036854775807;ig", "do:lz:9", "done" },
    { "new:9223372036854775807;ig", "do:gas:9", "-9223372036854775808" },
    { "new:9223372036854775807;ig", "do:cas:5,9", "false" },
    { "new:9223372036854775807;ig", "do:cas:6,9", "false" },
    { "new:9223372036854775807;ig", "do:cas:0,1", "false" },
    { "new:9223372036854775807;ig", "do:wcas:5,9", "false" },
    { "new:9223372036854775807;ig", "do:wcas:6,9", "false" },
    { "new:9223372036854775807;ig", "do:gai", "-9223372036854775808" },
    { "new:9223372036854775807;ig", "do:ig", "-9223372036854775807" },
    { "new:9223372036854775807;ig", "do:gad", "-9223372036854775808" },
    { "new:9223372036854775807;ig", "do:dg", "9223372036854775807" },
    { "new:9223372036854775807;ig", "do:gaa:9", "-9223372036854775808" },
    { "new:9223372036854775807;ig", "do:gaa:-9", "-9223372036854775808" },
    { "new:9223372036854775807;ig", "do:gaa:9223372036854775807", "-9223372036854775808" },
    { "new:9223372036854775807;ig", "do:aag:9", "-9223372036854775799" },
    { "new:9223372036854775807;ig", "do:aag:-9", "9223372036854775799" },
    { "new:9223372036854775807;ig", "do:aag:9223372036854775807", "-1" },
    { "new:9223372036854775807;ig", "do:aag:-9223372036854775808", "0" },
    { "new:-9223372036854775808;gad", "get", "9223372036854775807" },
    { "new:-9223372036854775808;gad", "do:set:9", "done" },
    { "new:-9223372036854775808;gad", "do:set:-1", "done" },
    { "new:-9223372036854775808;gad", "do:set:9223372036854775807", "done" },
    { "new:-9223372036854775808;gad", "do:set:-9223372036854775808", "done" },
    { "new:-9223372036854775808;gad", "do:lz:9", "done" },
    { "new:-9223372036854775808;gad", "do:gas:9", "9223372036854775807" },
    { "new:-9223372036854775808;gad", "do:cas:5,9", "false" },
    { "new:-9223372036854775808;gad", "do:cas:6,9", "false" },
    { "new:-9223372036854775808;gad", "do:cas:0,1", "false" },
    { "new:-9223372036854775808;gad", "do:wcas:5,9", "false" },
    { "new:-9223372036854775808;gad", "do:wcas:6,9", "false" },
    { "new:-9223372036854775808;gad", "do:gai", "9223372036854775807" },
    { "new:-9223372036854775808;gad", "do:ig", "-9223372036854775808" },
    { "new:-9223372036854775808;gad", "do:gad", "9223372036854775807" },
    { "new:-9223372036854775808;gad", "do:dg", "9223372036854775806" },
    { "new:-9223372036854775808;gad", "do:gaa:9", "9223372036854775807" },
    { "new:-9223372036854775808;gad", "do:gaa:-9", "9223372036854775807" },
    { "new:-9223372036854775808;gad", "do:gaa:9223372036854775807", "9223372036854775807" },
    { "new:-9223372036854775808;gad", "do:aag:9", "-9223372036854775800" },
    { "new:-9223372036854775808;gad", "do:aag:-9", "9223372036854775798" },
    { "new:-9223372036854775808;gad", "do:aag:9223372036854775807", "-2" },
    { "new:-9223372036854775808;gad", "do:aag:-9223372036854775808", "-1" },
    { "new:-9223372036854775808;dg", "get", "9223372036854775807" },
    { "new:-9223372036854775808;dg", "do:set:9", "done" },
    { "new:-9223372036854775808;dg", "do:set:-1", "done" },
    { "new:-9223372036854775808;dg", "do:set:9223372036854775807", "done" },
    { "new:-9223372036854775808;dg", "do:set:-9223372036854775808", "done" },
    { "new:-9223372036854775808;dg", "do:lz:9", "done" },
    { "new:-9223372036854775808;dg", "do:gas:9", "9223372036854775807" },
    { "new:-9223372036854775808;dg", "do:cas:5,9", "false" },
    { "new:-9223372036854775808;dg", "do:cas:6,9", "false" },
    { "new:-9223372036854775808;dg", "do:cas:0,1", "false" },
    { "new:-9223372036854775808;dg", "do:wcas:5,9", "false" },
    { "new:-9223372036854775808;dg", "do:wcas:6,9", "false" },
    { "new:-9223372036854775808;dg", "do:gai", "9223372036854775807" },
    { "new:-9223372036854775808;dg", "do:ig", "-9223372036854775808" },
    { "new:-9223372036854775808;dg", "do:gad", "9223372036854775807" },
    { "new:-9223372036854775808;dg", "do:dg", "9223372036854775806" },
    { "new:-9223372036854775808;dg", "do:gaa:9", "9223372036854775807" },
    { "new:-9223372036854775808;dg", "do:gaa:-9", "9223372036854775807" },
    { "new:-9223372036854775808;dg", "do:gaa:9223372036854775807", "9223372036854775807" },
    { "new:-9223372036854775808;dg", "do:aag:9", "-9223372036854775800" },
    { "new:-9223372036854775808;dg", "do:aag:-9", "9223372036854775798" },
    { "new:-9223372036854775808;dg", "do:aag:9223372036854775807", "-2" },
    { "new:-9223372036854775808;dg", "do:aag:-9223372036854775808", "-1" },
    { "new:0;gad", "get", "-1" },
    { "new:0;gad", "do:set:9", "done" },
    { "new:0;gad", "do:set:-1", "done" },
    { "new:0;gad", "do:set:9223372036854775807", "done" },
    { "new:0;gad", "do:set:-9223372036854775808", "done" },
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
    { "new:0;gad", "do:gaa:9223372036854775807", "-1" },
    { "new:0;gad", "do:aag:9", "8" },
    { "new:0;gad", "do:aag:-9", "-10" },
    { "new:0;gad", "do:aag:9223372036854775807", "9223372036854775806" },
    { "new:0;gad", "do:aag:-9223372036854775808", "9223372036854775807" },
    { "new:0;ig", "get", "1" },
    { "new:0;ig", "do:set:9", "done" },
    { "new:0;ig", "do:set:-1", "done" },
    { "new:0;ig", "do:set:9223372036854775807", "done" },
    { "new:0;ig", "do:set:-9223372036854775808", "done" },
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
    { "new:0;ig", "do:gaa:9223372036854775807", "1" },
    { "new:0;ig", "do:aag:9", "10" },
    { "new:0;ig", "do:aag:-9", "-8" },
    { "new:0;ig", "do:aag:9223372036854775807", "-9223372036854775808" },
    { "new:0;ig", "do:aag:-9223372036854775808", "-9223372036854775807" },
    { "new:5;gaa:9", "get", "14" },
    { "new:5;gaa:9", "do:set:9", "done" },
    { "new:5;gaa:9", "do:set:-1", "done" },
    { "new:5;gaa:9", "do:set:9223372036854775807", "done" },
    { "new:5;gaa:9", "do:set:-9223372036854775808", "done" },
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
    { "new:5;gaa:9", "do:gaa:9223372036854775807", "14" },
    { "new:5;gaa:9", "do:aag:9", "23" },
    { "new:5;gaa:9", "do:aag:-9", "5" },
    { "new:5;gaa:9", "do:aag:9223372036854775807", "-9223372036854775795" },
    { "new:5;gaa:9", "do:aag:-9223372036854775808", "-9223372036854775794" },
    { "new:5;aag:9", "get", "14" },
    { "new:5;aag:9", "do:set:9", "done" },
    { "new:5;aag:9", "do:set:-1", "done" },
    { "new:5;aag:9", "do:set:9223372036854775807", "done" },
    { "new:5;aag:9", "do:set:-9223372036854775808", "done" },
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
    { "new:5;aag:9", "do:gaa:9223372036854775807", "14" },
    { "new:5;aag:9", "do:aag:9", "23" },
    { "new:5;aag:9", "do:aag:-9", "5" },
    { "new:5;aag:9", "do:aag:9223372036854775807", "-9223372036854775795" },
    { "new:5;aag:9", "do:aag:-9223372036854775808", "-9223372036854775794" },
    { "new:5;gaa:-9", "get", "-4" },
    { "new:5;gaa:-9", "do:set:9", "done" },
    { "new:5;gaa:-9", "do:set:-1", "done" },
    { "new:5;gaa:-9", "do:set:9223372036854775807", "done" },
    { "new:5;gaa:-9", "do:set:-9223372036854775808", "done" },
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
    { "new:5;gaa:-9", "do:gaa:9223372036854775807", "-4" },
    { "new:5;gaa:-9", "do:aag:9", "5" },
    { "new:5;gaa:-9", "do:aag:-9", "-13" },
    { "new:5;gaa:-9", "do:aag:9223372036854775807", "9223372036854775803" },
    { "new:5;gaa:-9", "do:aag:-9223372036854775808", "9223372036854775804" },
    { "new:5;aag:-9", "get", "-4" },
    { "new:5;aag:-9", "do:set:9", "done" },
    { "new:5;aag:-9", "do:set:-1", "done" },
    { "new:5;aag:-9", "do:set:9223372036854775807", "done" },
    { "new:5;aag:-9", "do:set:-9223372036854775808", "done" },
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
    { "new:5;aag:-9", "do:gaa:9223372036854775807", "-4" },
    { "new:5;aag:-9", "do:aag:9", "5" },
    { "new:5;aag:-9", "do:aag:-9", "-13" },
    { "new:5;aag:-9", "do:aag:9223372036854775807", "9223372036854775803" },
    { "new:5;aag:-9", "do:aag:-9223372036854775808", "9223372036854775804" },
    { "new:5;gaa:0", "get", "5" },
    { "new:5;gaa:0", "do:set:9", "done" },
    { "new:5;gaa:0", "do:set:-1", "done" },
    { "new:5;gaa:0", "do:set:9223372036854775807", "done" },
    { "new:5;gaa:0", "do:set:-9223372036854775808", "done" },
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
    { "new:5;gaa:0", "do:gaa:9223372036854775807", "5" },
    { "new:5;gaa:0", "do:aag:9", "14" },
    { "new:5;gaa:0", "do:aag:-9", "-4" },
    { "new:5;gaa:0", "do:aag:9223372036854775807", "-9223372036854775804" },
    { "new:5;gaa:0", "do:aag:-9223372036854775808", "-9223372036854775803" },
    { "new:5;aag:0", "get", "5" },
    { "new:5;aag:0", "do:set:9", "done" },
    { "new:5;aag:0", "do:set:-1", "done" },
    { "new:5;aag:0", "do:set:9223372036854775807", "done" },
    { "new:5;aag:0", "do:set:-9223372036854775808", "done" },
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
    { "new:5;aag:0", "do:gaa:9223372036854775807", "5" },
    { "new:5;aag:0", "do:aag:9", "14" },
    { "new:5;aag:0", "do:aag:-9", "-4" },
    { "new:5;aag:0", "do:aag:9223372036854775807", "-9223372036854775804" },
    { "new:5;aag:0", "do:aag:-9223372036854775808", "-9223372036854775803" },
    { "new:9223372036854775807;gaa:1", "get", "-9223372036854775808" },
    { "new:9223372036854775807;gaa:1", "do:set:9", "done" },
    { "new:9223372036854775807;gaa:1", "do:set:-1", "done" },
    { "new:9223372036854775807;gaa:1", "do:set:9223372036854775807", "done" },
    { "new:9223372036854775807;gaa:1", "do:set:-9223372036854775808", "done" },
    { "new:9223372036854775807;gaa:1", "do:lz:9", "done" },
    { "new:9223372036854775807;gaa:1", "do:gas:9", "-9223372036854775808" },
    { "new:9223372036854775807;gaa:1", "do:cas:5,9", "false" },
    { "new:9223372036854775807;gaa:1", "do:cas:6,9", "false" },
    { "new:9223372036854775807;gaa:1", "do:cas:0,1", "false" },
    { "new:9223372036854775807;gaa:1", "do:wcas:5,9", "false" },
    { "new:9223372036854775807;gaa:1", "do:wcas:6,9", "false" },
    { "new:9223372036854775807;gaa:1", "do:gai", "-9223372036854775808" },
    { "new:9223372036854775807;gaa:1", "do:ig", "-9223372036854775807" },
    { "new:9223372036854775807;gaa:1", "do:gad", "-9223372036854775808" },
    { "new:9223372036854775807;gaa:1", "do:dg", "9223372036854775807" },
    { "new:9223372036854775807;gaa:1", "do:gaa:9", "-9223372036854775808" },
    { "new:9223372036854775807;gaa:1", "do:gaa:-9", "-9223372036854775808" },
    { "new:9223372036854775807;gaa:1", "do:gaa:9223372036854775807", "-9223372036854775808" },
    { "new:9223372036854775807;gaa:1", "do:aag:9", "-9223372036854775799" },
    { "new:9223372036854775807;gaa:1", "do:aag:-9", "9223372036854775799" },
    { "new:9223372036854775807;gaa:1", "do:aag:9223372036854775807", "-1" },
    { "new:9223372036854775807;gaa:1", "do:aag:-9223372036854775808", "0" },
    { "new:9223372036854775807;aag:1", "get", "-9223372036854775808" },
    { "new:9223372036854775807;aag:1", "do:set:9", "done" },
    { "new:9223372036854775807;aag:1", "do:set:-1", "done" },
    { "new:9223372036854775807;aag:1", "do:set:9223372036854775807", "done" },
    { "new:9223372036854775807;aag:1", "do:set:-9223372036854775808", "done" },
    { "new:9223372036854775807;aag:1", "do:lz:9", "done" },
    { "new:9223372036854775807;aag:1", "do:gas:9", "-9223372036854775808" },
    { "new:9223372036854775807;aag:1", "do:cas:5,9", "false" },
    { "new:9223372036854775807;aag:1", "do:cas:6,9", "false" },
    { "new:9223372036854775807;aag:1", "do:cas:0,1", "false" },
    { "new:9223372036854775807;aag:1", "do:wcas:5,9", "false" },
    { "new:9223372036854775807;aag:1", "do:wcas:6,9", "false" },
    { "new:9223372036854775807;aag:1", "do:gai", "-9223372036854775808" },
    { "new:9223372036854775807;aag:1", "do:ig", "-9223372036854775807" },
    { "new:9223372036854775807;aag:1", "do:gad", "-9223372036854775808" },
    { "new:9223372036854775807;aag:1", "do:dg", "9223372036854775807" },
    { "new:9223372036854775807;aag:1", "do:gaa:9", "-9223372036854775808" },
    { "new:9223372036854775807;aag:1", "do:gaa:-9", "-9223372036854775808" },
    { "new:9223372036854775807;aag:1", "do:gaa:9223372036854775807", "-9223372036854775808" },
    { "new:9223372036854775807;aag:1", "do:aag:9", "-9223372036854775799" },
    { "new:9223372036854775807;aag:1", "do:aag:-9", "9223372036854775799" },
    { "new:9223372036854775807;aag:1", "do:aag:9223372036854775807", "-1" },
    { "new:9223372036854775807;aag:1", "do:aag:-9223372036854775808", "0" },
    { "new:9223372036854775807;aag:2", "get", "-9223372036854775807" },
    { "new:9223372036854775807;aag:2", "do:set:9", "done" },
    { "new:9223372036854775807;aag:2", "do:set:-1", "done" },
    { "new:9223372036854775807;aag:2", "do:set:9223372036854775807", "done" },
    { "new:9223372036854775807;aag:2", "do:set:-9223372036854775808", "done" },
    { "new:9223372036854775807;aag:2", "do:lz:9", "done" },
    { "new:9223372036854775807;aag:2", "do:gas:9", "-9223372036854775807" },
    { "new:9223372036854775807;aag:2", "do:cas:5,9", "false" },
    { "new:9223372036854775807;aag:2", "do:cas:6,9", "false" },
    { "new:9223372036854775807;aag:2", "do:cas:0,1", "false" },
    { "new:9223372036854775807;aag:2", "do:wcas:5,9", "false" },
    { "new:9223372036854775807;aag:2", "do:wcas:6,9", "false" },
    { "new:9223372036854775807;aag:2", "do:gai", "-9223372036854775807" },
    { "new:9223372036854775807;aag:2", "do:ig", "-9223372036854775806" },
    { "new:9223372036854775807;aag:2", "do:gad", "-9223372036854775807" },
    { "new:9223372036854775807;aag:2", "do:dg", "-9223372036854775808" },
    { "new:9223372036854775807;aag:2", "do:gaa:9", "-9223372036854775807" },
    { "new:9223372036854775807;aag:2", "do:gaa:-9", "-9223372036854775807" },
    { "new:9223372036854775807;aag:2", "do:gaa:9223372036854775807", "-9223372036854775807" },
    { "new:9223372036854775807;aag:2", "do:aag:9", "-9223372036854775798" },
    { "new:9223372036854775807;aag:2", "do:aag:-9", "9223372036854775800" },
    { "new:9223372036854775807;aag:2", "do:aag:9223372036854775807", "0" },
    { "new:9223372036854775807;aag:2", "do:aag:-9223372036854775808", "1" },
    { "new:-9223372036854775808;gaa:-1", "get", "9223372036854775807" },
    { "new:-9223372036854775808;gaa:-1", "do:set:9", "done" },
    { "new:-9223372036854775808;gaa:-1", "do:set:-1", "done" },
    { "new:-9223372036854775808;gaa:-1", "do:set:9223372036854775807", "done" },
    { "new:-9223372036854775808;gaa:-1", "do:set:-9223372036854775808", "done" },
    { "new:-9223372036854775808;gaa:-1", "do:lz:9", "done" },
    { "new:-9223372036854775808;gaa:-1", "do:gas:9", "9223372036854775807" },
    { "new:-9223372036854775808;gaa:-1", "do:cas:5,9", "false" },
    { "new:-9223372036854775808;gaa:-1", "do:cas:6,9", "false" },
    { "new:-9223372036854775808;gaa:-1", "do:cas:0,1", "false" },
    { "new:-9223372036854775808;gaa:-1", "do:wcas:5,9", "false" },
    { "new:-9223372036854775808;gaa:-1", "do:wcas:6,9", "false" },
    { "new:-9223372036854775808;gaa:-1", "do:gai", "9223372036854775807" },
    { "new:-9223372036854775808;gaa:-1", "do:ig", "-9223372036854775808" },
    { "new:-9223372036854775808;gaa:-1", "do:gad", "9223372036854775807" },
    { "new:-9223372036854775808;gaa:-1", "do:dg", "9223372036854775806" },
    { "new:-9223372036854775808;gaa:-1", "do:gaa:9", "9223372036854775807" },
    { "new:-9223372036854775808;gaa:-1", "do:gaa:-9", "9223372036854775807" },
    { "new:-9223372036854775808;gaa:-1", "do:gaa:9223372036854775807", "9223372036854775807" },
    { "new:-9223372036854775808;gaa:-1", "do:aag:9", "-9223372036854775800" },
    { "new:-9223372036854775808;gaa:-1", "do:aag:-9", "9223372036854775798" },
    { "new:-9223372036854775808;gaa:-1", "do:aag:9223372036854775807", "-2" },
    { "new:-9223372036854775808;gaa:-1", "do:aag:-9223372036854775808", "-1" },
    { "new:-9223372036854775808;aag:-1", "get", "9223372036854775807" },
    { "new:-9223372036854775808;aag:-1", "do:set:9", "done" },
    { "new:-9223372036854775808;aag:-1", "do:set:-1", "done" },
    { "new:-9223372036854775808;aag:-1", "do:set:9223372036854775807", "done" },
    { "new:-9223372036854775808;aag:-1", "do:set:-9223372036854775808", "done" },
    { "new:-9223372036854775808;aag:-1", "do:lz:9", "done" },
    { "new:-9223372036854775808;aag:-1", "do:gas:9", "9223372036854775807" },
    { "new:-9223372036854775808;aag:-1", "do:cas:5,9", "false" },
    { "new:-9223372036854775808;aag:-1", "do:cas:6,9", "false" },
    { "new:-9223372036854775808;aag:-1", "do:cas:0,1", "false" },
    { "new:-9223372036854775808;aag:-1", "do:wcas:5,9", "false" },
    { "new:-9223372036854775808;aag:-1", "do:wcas:6,9", "false" },
    { "new:-9223372036854775808;aag:-1", "do:gai", "9223372036854775807" },
    { "new:-9223372036854775808;aag:-1", "do:ig", "-9223372036854775808" },
    { "new:-9223372036854775808;aag:-1", "do:gad", "9223372036854775807" },
    { "new:-9223372036854775808;aag:-1", "do:dg", "9223372036854775806" },
    { "new:-9223372036854775808;aag:-1", "do:gaa:9", "9223372036854775807" },
    { "new:-9223372036854775808;aag:-1", "do:gaa:-9", "9223372036854775807" },
    { "new:-9223372036854775808;aag:-1", "do:gaa:9223372036854775807", "9223372036854775807" },
    { "new:-9223372036854775808;aag:-1", "do:aag:9", "-9223372036854775800" },
    { "new:-9223372036854775808;aag:-1", "do:aag:-9", "9223372036854775798" },
    { "new:-9223372036854775808;aag:-1", "do:aag:9223372036854775807", "-2" },
    { "new:-9223372036854775808;aag:-1", "do:aag:-9223372036854775808", "-1" },
    { "new:5;aag:9223372036854775807", "get", "-9223372036854775804" },
    { "new:5;aag:9223372036854775807", "do:set:9", "done" },
    { "new:5;aag:9223372036854775807", "do:set:-1", "done" },
    { "new:5;aag:9223372036854775807", "do:set:9223372036854775807", "done" },
    { "new:5;aag:9223372036854775807", "do:set:-9223372036854775808", "done" },
    { "new:5;aag:9223372036854775807", "do:lz:9", "done" },
    { "new:5;aag:9223372036854775807", "do:gas:9", "-9223372036854775804" },
    { "new:5;aag:9223372036854775807", "do:cas:5,9", "false" },
    { "new:5;aag:9223372036854775807", "do:cas:6,9", "false" },
    { "new:5;aag:9223372036854775807", "do:cas:0,1", "false" },
    { "new:5;aag:9223372036854775807", "do:wcas:5,9", "false" },
    { "new:5;aag:9223372036854775807", "do:wcas:6,9", "false" },
    { "new:5;aag:9223372036854775807", "do:gai", "-9223372036854775804" },
    { "new:5;aag:9223372036854775807", "do:ig", "-9223372036854775803" },
    { "new:5;aag:9223372036854775807", "do:gad", "-9223372036854775804" },
    { "new:5;aag:9223372036854775807", "do:dg", "-9223372036854775805" },
    { "new:5;aag:9223372036854775807", "do:gaa:9", "-9223372036854775804" },
    { "new:5;aag:9223372036854775807", "do:gaa:-9", "-9223372036854775804" },
    { "new:5;aag:9223372036854775807", "do:gaa:9223372036854775807", "-9223372036854775804" },
    { "new:5;aag:9223372036854775807", "do:aag:9", "-9223372036854775795" },
    { "new:5;aag:9223372036854775807", "do:aag:-9", "9223372036854775803" },
    { "new:5;aag:9223372036854775807", "do:aag:9223372036854775807", "3" },
    { "new:5;aag:9223372036854775807", "do:aag:-9223372036854775808", "4" },
    { "new:5;aag:-9223372036854775808", "get", "-9223372036854775803" },
    { "new:5;aag:-9223372036854775808", "do:set:9", "done" },
    { "new:5;aag:-9223372036854775808", "do:set:-1", "done" },
    { "new:5;aag:-9223372036854775808", "do:set:9223372036854775807", "done" },
    { "new:5;aag:-9223372036854775808", "do:set:-9223372036854775808", "done" },
    { "new:5;aag:-9223372036854775808", "do:lz:9", "done" },
    { "new:5;aag:-9223372036854775808", "do:gas:9", "-9223372036854775803" },
    { "new:5;aag:-9223372036854775808", "do:cas:5,9", "false" },
    { "new:5;aag:-9223372036854775808", "do:cas:6,9", "false" },
    { "new:5;aag:-9223372036854775808", "do:cas:0,1", "false" },
    { "new:5;aag:-9223372036854775808", "do:wcas:5,9", "false" },
    { "new:5;aag:-9223372036854775808", "do:wcas:6,9", "false" },
    { "new:5;aag:-9223372036854775808", "do:gai", "-9223372036854775803" },
    { "new:5;aag:-9223372036854775808", "do:ig", "-9223372036854775802" },
    { "new:5;aag:-9223372036854775808", "do:gad", "-9223372036854775803" },
    { "new:5;aag:-9223372036854775808", "do:dg", "-9223372036854775804" },
    { "new:5;aag:-9223372036854775808", "do:gaa:9", "-9223372036854775803" },
    { "new:5;aag:-9223372036854775808", "do:gaa:-9", "-9223372036854775803" },
    { "new:5;aag:-9223372036854775808", "do:gaa:9223372036854775807", "-9223372036854775803" },
    { "new:5;aag:-9223372036854775808", "do:aag:9", "-9223372036854775794" },
    { "new:5;aag:-9223372036854775808", "do:aag:-9", "9223372036854775804" },
    { "new:5;aag:-9223372036854775808", "do:aag:9223372036854775807", "4" },
    { "new:5;aag:-9223372036854775808", "do:aag:-9223372036854775808", "5" },
    { "new:5;gaa:9223372036854775807", "get", "-9223372036854775804" },
    { "new:5;gaa:9223372036854775807", "do:set:9", "done" },
    { "new:5;gaa:9223372036854775807", "do:set:-1", "done" },
    { "new:5;gaa:9223372036854775807", "do:set:9223372036854775807", "done" },
    { "new:5;gaa:9223372036854775807", "do:set:-9223372036854775808", "done" },
    { "new:5;gaa:9223372036854775807", "do:lz:9", "done" },
    { "new:5;gaa:9223372036854775807", "do:gas:9", "-9223372036854775804" },
    { "new:5;gaa:9223372036854775807", "do:cas:5,9", "false" },
    { "new:5;gaa:9223372036854775807", "do:cas:6,9", "false" },
    { "new:5;gaa:9223372036854775807", "do:cas:0,1", "false" },
    { "new:5;gaa:9223372036854775807", "do:wcas:5,9", "false" },
    { "new:5;gaa:9223372036854775807", "do:wcas:6,9", "false" },
    { "new:5;gaa:9223372036854775807", "do:gai", "-9223372036854775804" },
    { "new:5;gaa:9223372036854775807", "do:ig", "-9223372036854775803" },
    { "new:5;gaa:9223372036854775807", "do:gad", "-9223372036854775804" },
    { "new:5;gaa:9223372036854775807", "do:dg", "-9223372036854775805" },
    { "new:5;gaa:9223372036854775807", "do:gaa:9", "-9223372036854775804" },
    { "new:5;gaa:9223372036854775807", "do:gaa:-9", "-9223372036854775804" },
    { "new:5;gaa:9223372036854775807", "do:gaa:9223372036854775807", "-9223372036854775804" },
    { "new:5;gaa:9223372036854775807", "do:aag:9", "-9223372036854775795" },
    { "new:5;gaa:9223372036854775807", "do:aag:-9", "9223372036854775803" },
    { "new:5;gaa:9223372036854775807", "do:aag:9223372036854775807", "3" },
    { "new:5;gaa:9223372036854775807", "do:aag:-9223372036854775808", "4" },
    { "new:5;gaa:-9223372036854775808", "get", "-9223372036854775803" },
    { "new:5;gaa:-9223372036854775808", "do:set:9", "done" },
    { "new:5;gaa:-9223372036854775808", "do:set:-1", "done" },
    { "new:5;gaa:-9223372036854775808", "do:set:9223372036854775807", "done" },
    { "new:5;gaa:-9223372036854775808", "do:set:-9223372036854775808", "done" },
    { "new:5;gaa:-9223372036854775808", "do:lz:9", "done" },
    { "new:5;gaa:-9223372036854775808", "do:gas:9", "-9223372036854775803" },
    { "new:5;gaa:-9223372036854775808", "do:cas:5,9", "false" },
    { "new:5;gaa:-9223372036854775808", "do:cas:6,9", "false" },
    { "new:5;gaa:-9223372036854775808", "do:cas:0,1", "false" },
    { "new:5;gaa:-9223372036854775808", "do:wcas:5,9", "false" },
    { "new:5;gaa:-9223372036854775808", "do:wcas:6,9", "false" },
    { "new:5;gaa:-9223372036854775808", "do:gai", "-9223372036854775803" },
    { "new:5;gaa:-9223372036854775808", "do:ig", "-9223372036854775802" },
    { "new:5;gaa:-9223372036854775808", "do:gad", "-9223372036854775803" },
    { "new:5;gaa:-9223372036854775808", "do:dg", "-9223372036854775804" },
    { "new:5;gaa:-9223372036854775808", "do:gaa:9", "-9223372036854775803" },
    { "new:5;gaa:-9223372036854775808", "do:gaa:-9", "-9223372036854775803" },
    { "new:5;gaa:-9223372036854775808", "do:gaa:9223372036854775807", "-9223372036854775803" },
    { "new:5;gaa:-9223372036854775808", "do:aag:9", "-9223372036854775794" },
    { "new:5;gaa:-9223372036854775808", "do:aag:-9", "9223372036854775804" },
    { "new:5;gaa:-9223372036854775808", "do:aag:9223372036854775807", "4" },
    { "new:5;gaa:-9223372036854775808", "do:aag:-9223372036854775808", "5" },
    { "new:5;cas:5,9", "get", "9" },
    { "new:5;cas:5,9", "do:set:9", "done" },
    { "new:5;cas:5,9", "do:set:-1", "done" },
    { "new:5;cas:5,9", "do:set:9223372036854775807", "done" },
    { "new:5;cas:5,9", "do:set:-9223372036854775808", "done" },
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
    { "new:5;cas:5,9", "do:gaa:9223372036854775807", "9" },
    { "new:5;cas:5,9", "do:aag:9", "18" },
    { "new:5;cas:5,9", "do:aag:-9", "0" },
    { "new:5;cas:5,9", "do:aag:9223372036854775807", "-9223372036854775800" },
    { "new:5;cas:5,9", "do:aag:-9223372036854775808", "-9223372036854775799" },
    { "new:5;cas:6,9", "get", "5" },
    { "new:5;cas:6,9", "do:set:9", "done" },
    { "new:5;cas:6,9", "do:set:-1", "done" },
    { "new:5;cas:6,9", "do:set:9223372036854775807", "done" },
    { "new:5;cas:6,9", "do:set:-9223372036854775808", "done" },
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
    { "new:5;cas:6,9", "do:gaa:9223372036854775807", "5" },
    { "new:5;cas:6,9", "do:aag:9", "14" },
    { "new:5;cas:6,9", "do:aag:-9", "-4" },
    { "new:5;cas:6,9", "do:aag:9223372036854775807", "-9223372036854775804" },
    { "new:5;cas:6,9", "do:aag:-9223372036854775808", "-9223372036854775803" },
    { "new:5;cas:5,-1", "get", "-1" },
    { "new:5;cas:5,-1", "do:set:9", "done" },
    { "new:5;cas:5,-1", "do:set:-1", "done" },
    { "new:5;cas:5,-1", "do:set:9223372036854775807", "done" },
    { "new:5;cas:5,-1", "do:set:-9223372036854775808", "done" },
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
    { "new:5;cas:5,-1", "do:gaa:9223372036854775807", "-1" },
    { "new:5;cas:5,-1", "do:aag:9", "8" },
    { "new:5;cas:5,-1", "do:aag:-9", "-10" },
    { "new:5;cas:5,-1", "do:aag:9223372036854775807", "9223372036854775806" },
    { "new:5;cas:5,-1", "do:aag:-9223372036854775808", "9223372036854775807" },
    { "new:5;cas:5,9223372036854775807", "get", "9223372036854775807" },
    { "new:5;cas:5,9223372036854775807", "do:set:9", "done" },
    { "new:5;cas:5,9223372036854775807", "do:set:-1", "done" },
    { "new:5;cas:5,9223372036854775807", "do:set:9223372036854775807", "done" },
    { "new:5;cas:5,9223372036854775807", "do:set:-9223372036854775808", "done" },
    { "new:5;cas:5,9223372036854775807", "do:lz:9", "done" },
    { "new:5;cas:5,9223372036854775807", "do:gas:9", "9223372036854775807" },
    { "new:5;cas:5,9223372036854775807", "do:cas:5,9", "false" },
    { "new:5;cas:5,9223372036854775807", "do:cas:6,9", "false" },
    { "new:5;cas:5,9223372036854775807", "do:cas:0,1", "false" },
    { "new:5;cas:5,9223372036854775807", "do:wcas:5,9", "false" },
    { "new:5;cas:5,9223372036854775807", "do:wcas:6,9", "false" },
    { "new:5;cas:5,9223372036854775807", "do:gai", "9223372036854775807" },
    { "new:5;cas:5,9223372036854775807", "do:ig", "-9223372036854775808" },
    { "new:5;cas:5,9223372036854775807", "do:gad", "9223372036854775807" },
    { "new:5;cas:5,9223372036854775807", "do:dg", "9223372036854775806" },
    { "new:5;cas:5,9223372036854775807", "do:gaa:9", "9223372036854775807" },
    { "new:5;cas:5,9223372036854775807", "do:gaa:-9", "9223372036854775807" },
    { "new:5;cas:5,9223372036854775807", "do:gaa:9223372036854775807", "9223372036854775807" },
    { "new:5;cas:5,9223372036854775807", "do:aag:9", "-9223372036854775800" },
    { "new:5;cas:5,9223372036854775807", "do:aag:-9", "9223372036854775798" },
    { "new:5;cas:5,9223372036854775807", "do:aag:9223372036854775807", "-2" },
    { "new:5;cas:5,9223372036854775807", "do:aag:-9223372036854775808", "-1" },
    { "new:5;wcas:5,9", "get", "9" },
    { "new:5;wcas:5,9", "do:set:9", "done" },
    { "new:5;wcas:5,9", "do:set:-1", "done" },
    { "new:5;wcas:5,9", "do:set:9223372036854775807", "done" },
    { "new:5;wcas:5,9", "do:set:-9223372036854775808", "done" },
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
    { "new:5;wcas:5,9", "do:gaa:9223372036854775807", "9" },
    { "new:5;wcas:5,9", "do:aag:9", "18" },
    { "new:5;wcas:5,9", "do:aag:-9", "0" },
    { "new:5;wcas:5,9", "do:aag:9223372036854775807", "-9223372036854775800" },
    { "new:5;wcas:5,9", "do:aag:-9223372036854775808", "-9223372036854775799" },
    { "new:5;wcas:6,9", "get", "5" },
    { "new:5;wcas:6,9", "do:set:9", "done" },
    { "new:5;wcas:6,9", "do:set:-1", "done" },
    { "new:5;wcas:6,9", "do:set:9223372036854775807", "done" },
    { "new:5;wcas:6,9", "do:set:-9223372036854775808", "done" },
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
    { "new:5;wcas:6,9", "do:gaa:9223372036854775807", "5" },
    { "new:5;wcas:6,9", "do:aag:9", "14" },
    { "new:5;wcas:6,9", "do:aag:-9", "-4" },
    { "new:5;wcas:6,9", "do:aag:9223372036854775807", "-9223372036854775804" },
    { "new:5;wcas:6,9", "do:aag:-9223372036854775808", "-9223372036854775803" },
    { "new:0;cas:0,1", "get", "1" },
    { "new:0;cas:0,1", "do:set:9", "done" },
    { "new:0;cas:0,1", "do:set:-1", "done" },
    { "new:0;cas:0,1", "do:set:9223372036854775807", "done" },
    { "new:0;cas:0,1", "do:set:-9223372036854775808", "done" },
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
    { "new:0;cas:0,1", "do:gaa:9223372036854775807", "1" },
    { "new:0;cas:0,1", "do:aag:9", "10" },
    { "new:0;cas:0,1", "do:aag:-9", "-8" },
    { "new:0;cas:0,1", "do:aag:9223372036854775807", "-9223372036854775808" },
    { "new:0;cas:0,1", "do:aag:-9223372036854775808", "-9223372036854775807" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "get", "9223372036854775807" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:set:9", "done" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:set:-1", "done" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:set:9223372036854775807", "done" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:set:-9223372036854775808", "done" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:lz:9", "done" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:gas:9", "9223372036854775807" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:cas:5,9", "false" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:cas:6,9", "false" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:cas:0,1", "false" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:wcas:5,9", "false" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:wcas:6,9", "false" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:gai", "9223372036854775807" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:ig", "-9223372036854775808" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:gad", "9223372036854775807" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:dg", "9223372036854775806" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:gaa:9", "9223372036854775807" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:gaa:-9", "9223372036854775807" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:gaa:9223372036854775807", "9223372036854775807" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:aag:9", "-9223372036854775800" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:aag:-9", "9223372036854775798" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:aag:9223372036854775807", "-2" },
    { "new:-9223372036854775808;cas:-9223372036854775808,9223372036854775807", "do:aag:-9223372036854775808", "-1" },
    { "new;set:1;ig;ig;gad", "get", "2" },
    { "new;set:1;ig;ig;gad", "do:set:9", "done" },
    { "new;set:1;ig;ig;gad", "do:set:-1", "done" },
    { "new;set:1;ig;ig;gad", "do:set:9223372036854775807", "done" },
    { "new;set:1;ig;ig;gad", "do:set:-9223372036854775808", "done" },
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
    { "new;set:1;ig;ig;gad", "do:gaa:9223372036854775807", "2" },
    { "new;set:1;ig;ig;gad", "do:aag:9", "11" },
    { "new;set:1;ig;ig;gad", "do:aag:-9", "-7" },
    { "new;set:1;ig;ig;gad", "do:aag:9223372036854775807", "-9223372036854775807" },
    { "new;set:1;ig;ig;gad", "do:aag:-9223372036854775808", "-9223372036854775806" },
    { "new;gas:3;aag:4;ig", "get", "8" },
    { "new;gas:3;aag:4;ig", "do:set:9", "done" },
    { "new;gas:3;aag:4;ig", "do:set:-1", "done" },
    { "new;gas:3;aag:4;ig", "do:set:9223372036854775807", "done" },
    { "new;gas:3;aag:4;ig", "do:set:-9223372036854775808", "done" },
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
    { "new;gas:3;aag:4;ig", "do:gaa:9223372036854775807", "8" },
    { "new;gas:3;aag:4;ig", "do:aag:9", "17" },
    { "new;gas:3;aag:4;ig", "do:aag:-9", "-1" },
    { "new;gas:3;aag:4;ig", "do:aag:9223372036854775807", "-9223372036854775801" },
    { "new;gas:3;aag:4;ig", "do:aag:-9223372036854775808", "-9223372036854775800" },
    { "new:2147483646;ig;ig", "get", "2147483648" },
    { "new:2147483646;ig;ig", "do:set:9", "done" },
    { "new:2147483646;ig;ig", "do:set:-1", "done" },
    { "new:2147483646;ig;ig", "do:set:9223372036854775807", "done" },
    { "new:2147483646;ig;ig", "do:set:-9223372036854775808", "done" },
    { "new:2147483646;ig;ig", "do:lz:9", "done" },
    { "new:2147483646;ig;ig", "do:gas:9", "2147483648" },
    { "new:2147483646;ig;ig", "do:cas:5,9", "false" },
    { "new:2147483646;ig;ig", "do:cas:6,9", "false" },
    { "new:2147483646;ig;ig", "do:cas:0,1", "false" },
    { "new:2147483646;ig;ig", "do:wcas:5,9", "false" },
    { "new:2147483646;ig;ig", "do:wcas:6,9", "false" },
    { "new:2147483646;ig;ig", "do:gai", "2147483648" },
    { "new:2147483646;ig;ig", "do:ig", "2147483649" },
    { "new:2147483646;ig;ig", "do:gad", "2147483648" },
    { "new:2147483646;ig;ig", "do:dg", "2147483647" },
    { "new:2147483646;ig;ig", "do:gaa:9", "2147483648" },
    { "new:2147483646;ig;ig", "do:gaa:-9", "2147483648" },
    { "new:2147483646;ig;ig", "do:gaa:9223372036854775807", "2147483648" },
    { "new:2147483646;ig;ig", "do:aag:9", "2147483657" },
    { "new:2147483646;ig;ig", "do:aag:-9", "2147483639" },
    { "new:2147483646;ig;ig", "do:aag:9223372036854775807", "-9223372034707292161" },
    { "new:2147483646;ig;ig", "do:aag:-9223372036854775808", "-9223372034707292160" },
    { "new:-9223372036854775807;dg;dg", "get", "9223372036854775807" },
    { "new:-9223372036854775807;dg;dg", "do:set:9", "done" },
    { "new:-9223372036854775807;dg;dg", "do:set:-1", "done" },
    { "new:-9223372036854775807;dg;dg", "do:set:9223372036854775807", "done" },
    { "new:-9223372036854775807;dg;dg", "do:set:-9223372036854775808", "done" },
    { "new:-9223372036854775807;dg;dg", "do:lz:9", "done" },
    { "new:-9223372036854775807;dg;dg", "do:gas:9", "9223372036854775807" },
    { "new:-9223372036854775807;dg;dg", "do:cas:5,9", "false" },
    { "new:-9223372036854775807;dg;dg", "do:cas:6,9", "false" },
    { "new:-9223372036854775807;dg;dg", "do:cas:0,1", "false" },
    { "new:-9223372036854775807;dg;dg", "do:wcas:5,9", "false" },
    { "new:-9223372036854775807;dg;dg", "do:wcas:6,9", "false" },
    { "new:-9223372036854775807;dg;dg", "do:gai", "9223372036854775807" },
    { "new:-9223372036854775807;dg;dg", "do:ig", "-9223372036854775808" },
    { "new:-9223372036854775807;dg;dg", "do:gad", "9223372036854775807" },
    { "new:-9223372036854775807;dg;dg", "do:dg", "9223372036854775806" },
    { "new:-9223372036854775807;dg;dg", "do:gaa:9", "9223372036854775807" },
    { "new:-9223372036854775807;dg;dg", "do:gaa:-9", "9223372036854775807" },
    { "new:-9223372036854775807;dg;dg", "do:gaa:9223372036854775807", "9223372036854775807" },
    { "new:-9223372036854775807;dg;dg", "do:aag:9", "-9223372036854775800" },
    { "new:-9223372036854775807;dg;dg", "do:aag:-9", "9223372036854775798" },
    { "new:-9223372036854775807;dg;dg", "do:aag:9223372036854775807", "-2" },
    { "new:-9223372036854775807;dg;dg", "do:aag:-9223372036854775808", "-1" },
    { "new:5;set:9;ig", "get", "10" },
    { "new:5;set:9;ig", "do:set:9", "done" },
    { "new:5;set:9;ig", "do:set:-1", "done" },
    { "new:5;set:9;ig", "do:set:9223372036854775807", "done" },
    { "new:5;set:9;ig", "do:set:-9223372036854775808", "done" },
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
    { "new:5;set:9;ig", "do:gaa:9223372036854775807", "10" },
    { "new:5;set:9;ig", "do:aag:9", "19" },
    { "new:5;set:9;ig", "do:aag:-9", "1" },
    { "new:5;set:9;ig", "do:aag:9223372036854775807", "-9223372036854775799" },
    { "new:5;set:9;ig", "do:aag:-9223372036854775808", "-9223372036854775798" },
};


//---- What java answered, asked of this one ------------------------------

static const Integer AL64_ROWS_LEN = sizeof(AL64_ROWS)/sizeof(AL64_ROWS[0]);

static String AlSayNumber(
    /* [in] */ Long v)
{
    return String::Format("%lld", v);
}

/** One op applied to a. "" went through, "!Xxx" was refused, otherwise what it
    handed back. */
static String AlDoThis(
    /* [in] */ IAtomicLong* a,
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
        ECode ec = a->Set((Long) strtoll(tail.string(), nullptr, 10));
        if (FAILED(ec)) {
            return String("!SetRefused");
        }
        return String("");
    }
    // lazySet is what java calls it; the interface spells it the way it is
    // spelled, which is not the way it is said.
    if (tag.Equals(String("lz"))) {
        ECode ec = a->LzaySet((Long) strtoll(tail.string(), nullptr, 10));
        if (FAILED(ec)) {
            return String("!LazySetRefused");
        }
        return String("");
    }
    if (tag.Equals(String("gas"))) {
        Long prev = 0;
        ECode ec = a->GetAndSet((Long) strtoll(tail.string(), nullptr, 10), prev);
        if (FAILED(ec)) {
            return String("!GetAndSetRefused");
        }
        return AlSayNumber(prev);
    }
    if (tag.Equals(String("gaa"))) {
        Long prev = 0;
        ECode ec = a->GetAndAdd((Long) strtoll(tail.string(), nullptr, 10), prev);
        if (FAILED(ec)) {
            return String("!GetAndAddRefused");
        }
        return AlSayNumber(prev);
    }
    if (tag.Equals(String("aag"))) {
        Long now = 0;
        ECode ec = a->AddAndGet((Long) strtoll(tail.string(), nullptr, 10), now);
        if (FAILED(ec)) {
            return String("!AddAndGetRefused");
        }
        return AlSayNumber(now);
    }
    if (tag.Equals(String("cas")) || tag.Equals(String("wcas"))) {
        Integer comma = tail.IndexOf(',');
        Boolean went = false;
        ECode ec = tag.Equals(String("cas"))
                ? a->CompareAndSet(
                        (Long) strtoll(tail.Substring(0, comma).string(), nullptr, 10),
                        (Long) strtoll(tail.Substring(comma + 1).string(), nullptr, 10),
                        &went)
                : a->WeakCompareAndSet(
                        (Long) strtoll(tail.Substring(0, comma).string(), nullptr, 10),
                        (Long) strtoll(tail.Substring(comma + 1).string(), nullptr, 10),
                        &went);
        if (FAILED(ec)) {
            return String("!CompareAndSetRefused");
        }
        return String(went ? "true" : "false");
    }
    Long got = 0;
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
    return AlSayNumber(got);
}

/** Builds an AtomicLong from a spec. "" all the way; "!Xxx" means some op
    was refused on the way. */
static String AlBuildThis(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<IAtomicLong>& out)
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
                ECode ec = CAtomicLong::New(
                        IID_IAtomicLong, (IInterface**)&out);
                if (FAILED(ec)) {
                    return String("!NewRefused");
                }
            } else if (one.StartsWith(String("new:"))) {
                ECode ec = CAtomicLong::New(
                        (Long) strtoll(one.Substring(4).string(), nullptr, 10),
                        IID_IAtomicLong, (IInterface**)&out);
                if (FAILED(ec)) {
                    return String("!NewRefused");
                }
            } else {
                String r = AlDoThis(out, one.string());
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
 * at once, /home/xilong/hd8t/tmp/jprobe/al64.txt, asked of this one. What it
 * holds is all one can ask of it, and every one of those numbers is fixed:
 * adding and taking away run off either end the way a Java int does.
 */
TEST(AtomicLongTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes)
{
    for (Integer i = 0;  i < AL64_ROWS_LEN;  i++) {
        AutoPtr<IAtomicLong> atomic;
        String trouble = AlBuildThis(AL64_ROWS[i].spec, atomic);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        }
        else if (strncmp(AL64_ROWS[i].ask, "do:", 3) == 0) {
            got = AlDoThis(atomic, AL64_ROWS[i].ask + 3);
            if (got.GetLength() == 0) {
                got = String("done");
            }
        }
        else {
            Long value = 0;
            ECode ec = atomic->Get(value);
            got = FAILED(ec) ? String("!GetRefused") : AlSayNumber(value);
        }
        String expected(AL64_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected))
                << "spec=" << AL64_ROWS[i].spec
                << " ask=" << AL64_ROWS[i].ask
                << " expected=" << AL64_ROWS[i].answer
                << " got=" << got.string();
    }
}

