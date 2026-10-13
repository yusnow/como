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
#include "como.util.concurrent.atomic.CAtomicBoolean.h"
#include "como.util.concurrent.atomic.IAtomicBoolean.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
using como::IObject;
using como::core::Thread;
using como::util::concurrent::atomic::CAtomicBoolean;
using como::util::concurrent::atomic::IAtomicBoolean;
using como::util::concurrent::atomic::IID_IAtomicBoolean;

TEST(AtomicBooleanTest, ConstructWithInitialValueTest)
{
    AutoPtr<IAtomicBoolean> atomic;
    ECode ec = CAtomicBoolean::New(true, IID_IAtomicBoolean, (IInterface**)&atomic);
    EXPECT_EQ(NOERROR, ec);
    Boolean v;
    atomic->Get(v);
    EXPECT_TRUE(v);
}

TEST(AtomicBooleanTest, ConstructWithoutInitialValueTest)
{
    AutoPtr<IAtomicBoolean> atomic;
    ECode ec = CAtomicBoolean::New(IID_IAtomicBoolean, (IInterface**)&atomic);
    EXPECT_EQ(NOERROR, ec);
    Boolean v;
    atomic->Get(v);
    EXPECT_FALSE(v);
}

TEST(AtomicBooleanTest, SetGetTest)
{
    AutoPtr<IAtomicBoolean> atomic;
    CAtomicBoolean::New(false, IID_IAtomicBoolean, (IInterface**)&atomic);
    Boolean v;
    atomic->Get(v);
    EXPECT_FALSE(v);

    atomic->Set(true);
    atomic->Get(v);
    EXPECT_TRUE(v);

    atomic->Set(false);
    atomic->Get(v);
    EXPECT_FALSE(v);
}

TEST(AtomicBooleanTest, LzaySetTest)
{
    AutoPtr<IAtomicBoolean> atomic;
    CAtomicBoolean::New(IID_IAtomicBoolean, (IInterface**)&atomic);
    ECode ec = atomic->LzaySet(true);
    EXPECT_EQ(NOERROR, ec);
    Boolean v;
    atomic->Get(v);
    EXPECT_TRUE(v);

    atomic->LzaySet(false);
    atomic->Get(v);
    EXPECT_FALSE(v);
}

TEST(AtomicBooleanTest, GetAndSetTest)
{
    AutoPtr<IAtomicBoolean> atomic;
    CAtomicBoolean::New(true, IID_IAtomicBoolean, (IInterface**)&atomic);
    Boolean prev;
    atomic->GetAndSet(false, prev);
    EXPECT_TRUE(prev);
    Boolean v;
    atomic->Get(v);
    EXPECT_FALSE(v);

    atomic->GetAndSet(true, prev);
    EXPECT_FALSE(prev);
    atomic->Get(v);
    EXPECT_TRUE(v);
}

TEST(AtomicBooleanTest, CompareAndSetTest)
{
    AutoPtr<IAtomicBoolean> atomic;
    CAtomicBoolean::New(false, IID_IAtomicBoolean, (IInterface**)&atomic);

    Boolean succeeded = false;
    atomic->CompareAndSet(false, true, &succeeded);
    EXPECT_TRUE(succeeded);
    Boolean v;
    atomic->Get(v);
    EXPECT_TRUE(v);

    succeeded = true;
    atomic->CompareAndSet(false, false, &succeeded);
    EXPECT_FALSE(succeeded);
    atomic->Get(v);
    EXPECT_TRUE(v);

    // A null out parameter must be accepted
    EXPECT_EQ(NOERROR, atomic->CompareAndSet(true, false));
    atomic->Get(v);
    EXPECT_FALSE(v);
}

TEST(AtomicBooleanTest, WeakCompareAndSetTest)
{
    AutoPtr<IAtomicBoolean> atomic;
    CAtomicBoolean::New(false, IID_IAtomicBoolean, (IInterface**)&atomic);

    Boolean succeeded = false;
    atomic->WeakCompareAndSet(false, true, &succeeded);
    EXPECT_TRUE(succeeded);
    Boolean v;
    atomic->Get(v);
    EXPECT_TRUE(v);

    succeeded = true;
    atomic->WeakCompareAndSet(false, true, &succeeded);
    EXPECT_FALSE(succeeded);
    atomic->Get(v);
    EXPECT_TRUE(v);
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
//       AtomicBooleanTest.java
//
// testConstructor, testConstructor2, testCompareAndSetInMultipleThreads,
// testToString. Every expectation was read off a JDK on this machine.
//
// testSerialization is not carried over: there is no serialization here.
//--------------------------------------------------------------------------

static AutoPtr<IAtomicBoolean> NewAtomicBoolean(
    /* [in] */ Boolean initialValue)
{
    AutoPtr<IAtomicBoolean> atomic;
    CAtomicBoolean::New(initialValue, IID_IAtomicBoolean, (IInterface**)&atomic);
    return atomic;
}

/** A flag is made with the answer it is given, and with nothing at all. */
TEST(AtomicBooleanTest, WhatAFlagIsMadeWith)
{
    AutoPtr<IAtomicBoolean> atomic = NewAtomicBoolean(true);
    Boolean v;
    EXPECT_EQ(NOERROR, atomic->Get(v));
    EXPECT_TRUE(v);

    AutoPtr<IAtomicBoolean> plain;
    EXPECT_EQ(NOERROR, CAtomicBoolean::New(IID_IAtomicBoolean,
            (IInterface**)&plain));
    ASSERT_NE(nullptr, plain.Get());
    EXPECT_EQ(NOERROR, plain->Get(v));
    EXPECT_FALSE(v);
}

/**
 * What one thread makes of the flag is what another waiting for that answer
 * sees, and lets that other one in (testCompareAndSetInMultipleThreads).
 */
TEST(AtomicBooleanTest, WhatOneThreadMakesOfItLetsAnotherIn)
{
    class _Thread
        : public Thread
    {
    public:
        _Thread(
            /* [in] */ IAtomicBoolean* atomic)
            : mAtomic(atomic)
        {}

        ECode Run() override
        {
            Boolean done = false;
            while (!done) {
                mAtomic->CompareAndSet(true, false, &done);
                Thread::Yield();
            }
            return NOERROR;
        }

    private:
        IAtomicBoolean* mAtomic;
    };

    AutoPtr<IAtomicBoolean> atomic = NewAtomicBoolean(false);

    AutoPtr<_Thread> worker = new _Thread(atomic);
    worker->Constructor();
    ASSERT_EQ(NOERROR, worker->Start());

    Boolean done = false;
    EXPECT_EQ(NOERROR, atomic->CompareAndSet(false, true, &done));
    EXPECT_TRUE(done);

    EXPECT_EQ(NOERROR, worker->Join(10000));

    Boolean v;
    EXPECT_EQ(NOERROR, atomic->Get(v));
    EXPECT_FALSE(v);
}

/** What is said of a flag is 'true' or 'false' (testToString). */
TEST(AtomicBooleanTest, WhatIsSaidOfAFlag)
{
    AutoPtr<IAtomicBoolean> atomic = NewAtomicBoolean(false);
    AutoPtr<IObject> said = IObject::Probe(atomic);
    ASSERT_NE(nullptr, said.Get());

    String desc;
    EXPECT_EQ(NOERROR, said->ToString(desc));
    EXPECT_STREQ("false", desc.string());

    EXPECT_EQ(NOERROR, atomic->Set(true));
    EXPECT_EQ(NOERROR, said->ToString(desc));
    EXPECT_STREQ("true", desc.string());

    // Letting it go and taking it back both change what is said of it.
    Boolean prev;
    EXPECT_EQ(NOERROR, atomic->GetAndSet(false, prev));
    EXPECT_TRUE(prev);
    EXPECT_EQ(NOERROR, said->ToString(desc));
    EXPECT_STREQ("false", desc.string());
}
