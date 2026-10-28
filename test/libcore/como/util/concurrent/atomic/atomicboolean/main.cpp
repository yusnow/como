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
#include <cstring>
#include <string>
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

static const struct {
    const char* spec;
    const char* ask;
    const char* answer;
} AB65_ROWS[] = {
    { "new", "get", "false" },
    { "new", "do:set:t", "done" },
    { "new", "do:set:f", "done" },
    { "new", "do:lz:t", "done" },
    { "new", "do:lz:f", "done" },
    { "new", "do:gas:t", "false" },
    { "new", "do:gas:f", "false" },
    { "new", "do:cas:f,t", "true" },
    { "new", "do:cas:t,f", "false" },
    { "new", "do:cas:f,f", "true" },
    { "new", "do:cas:t,t", "false" },
    { "new", "do:wcas:f,t", "true" },
    { "new", "do:wcas:t,f", "false" },
    { "new", "do:wcas:f,f", "true" },
    { "new", "do:wcas:t,t", "false" },
    { "new:f", "get", "false" },
    { "new:f", "do:set:t", "done" },
    { "new:f", "do:set:f", "done" },
    { "new:f", "do:lz:t", "done" },
    { "new:f", "do:lz:f", "done" },
    { "new:f", "do:gas:t", "false" },
    { "new:f", "do:gas:f", "false" },
    { "new:f", "do:cas:f,t", "true" },
    { "new:f", "do:cas:t,f", "false" },
    { "new:f", "do:cas:f,f", "true" },
    { "new:f", "do:cas:t,t", "false" },
    { "new:f", "do:wcas:f,t", "true" },
    { "new:f", "do:wcas:t,f", "false" },
    { "new:f", "do:wcas:f,f", "true" },
    { "new:f", "do:wcas:t,t", "false" },
    { "new:t", "get", "true" },
    { "new:t", "do:set:t", "done" },
    { "new:t", "do:set:f", "done" },
    { "new:t", "do:lz:t", "done" },
    { "new:t", "do:lz:f", "done" },
    { "new:t", "do:gas:t", "true" },
    { "new:t", "do:gas:f", "true" },
    { "new:t", "do:cas:f,t", "false" },
    { "new:t", "do:cas:t,f", "true" },
    { "new:t", "do:cas:f,f", "false" },
    { "new:t", "do:cas:t,t", "true" },
    { "new:t", "do:wcas:f,t", "false" },
    { "new:t", "do:wcas:t,f", "true" },
    { "new:t", "do:wcas:f,f", "false" },
    { "new:t", "do:wcas:t,t", "true" },
    { "new:f;set:t", "get", "true" },
    { "new:f;set:t", "do:set:t", "done" },
    { "new:f;set:t", "do:set:f", "done" },
    { "new:f;set:t", "do:lz:t", "done" },
    { "new:f;set:t", "do:lz:f", "done" },
    { "new:f;set:t", "do:gas:t", "true" },
    { "new:f;set:t", "do:gas:f", "true" },
    { "new:f;set:t", "do:cas:f,t", "false" },
    { "new:f;set:t", "do:cas:t,f", "true" },
    { "new:f;set:t", "do:cas:f,f", "false" },
    { "new:f;set:t", "do:cas:t,t", "true" },
    { "new:f;set:t", "do:wcas:f,t", "false" },
    { "new:f;set:t", "do:wcas:t,f", "true" },
    { "new:f;set:t", "do:wcas:f,f", "false" },
    { "new:f;set:t", "do:wcas:t,t", "true" },
    { "new:t;set:f", "get", "false" },
    { "new:t;set:f", "do:set:t", "done" },
    { "new:t;set:f", "do:set:f", "done" },
    { "new:t;set:f", "do:lz:t", "done" },
    { "new:t;set:f", "do:lz:f", "done" },
    { "new:t;set:f", "do:gas:t", "false" },
    { "new:t;set:f", "do:gas:f", "false" },
    { "new:t;set:f", "do:cas:f,t", "true" },
    { "new:t;set:f", "do:cas:t,f", "false" },
    { "new:t;set:f", "do:cas:f,f", "true" },
    { "new:t;set:f", "do:cas:t,t", "false" },
    { "new:t;set:f", "do:wcas:f,t", "true" },
    { "new:t;set:f", "do:wcas:t,f", "false" },
    { "new:t;set:f", "do:wcas:f,f", "true" },
    { "new:t;set:f", "do:wcas:t,t", "false" },
    { "new:f;set:f", "get", "false" },
    { "new:f;set:f", "do:set:t", "done" },
    { "new:f;set:f", "do:set:f", "done" },
    { "new:f;set:f", "do:lz:t", "done" },
    { "new:f;set:f", "do:lz:f", "done" },
    { "new:f;set:f", "do:gas:t", "false" },
    { "new:f;set:f", "do:gas:f", "false" },
    { "new:f;set:f", "do:cas:f,t", "true" },
    { "new:f;set:f", "do:cas:t,f", "false" },
    { "new:f;set:f", "do:cas:f,f", "true" },
    { "new:f;set:f", "do:cas:t,t", "false" },
    { "new:f;set:f", "do:wcas:f,t", "true" },
    { "new:f;set:f", "do:wcas:t,f", "false" },
    { "new:f;set:f", "do:wcas:f,f", "true" },
    { "new:f;set:f", "do:wcas:t,t", "false" },
    { "new:t;set:t", "get", "true" },
    { "new:t;set:t", "do:set:t", "done" },
    { "new:t;set:t", "do:set:f", "done" },
    { "new:t;set:t", "do:lz:t", "done" },
    { "new:t;set:t", "do:lz:f", "done" },
    { "new:t;set:t", "do:gas:t", "true" },
    { "new:t;set:t", "do:gas:f", "true" },
    { "new:t;set:t", "do:cas:f,t", "false" },
    { "new:t;set:t", "do:cas:t,f", "true" },
    { "new:t;set:t", "do:cas:f,f", "false" },
    { "new:t;set:t", "do:cas:t,t", "true" },
    { "new:t;set:t", "do:wcas:f,t", "false" },
    { "new:t;set:t", "do:wcas:t,f", "true" },
    { "new:t;set:t", "do:wcas:f,f", "false" },
    { "new:t;set:t", "do:wcas:t,t", "true" },
    { "new:f;lz:t", "get", "true" },
    { "new:f;lz:t", "do:set:t", "done" },
    { "new:f;lz:t", "do:set:f", "done" },
    { "new:f;lz:t", "do:lz:t", "done" },
    { "new:f;lz:t", "do:lz:f", "done" },
    { "new:f;lz:t", "do:gas:t", "true" },
    { "new:f;lz:t", "do:gas:f", "true" },
    { "new:f;lz:t", "do:cas:f,t", "false" },
    { "new:f;lz:t", "do:cas:t,f", "true" },
    { "new:f;lz:t", "do:cas:f,f", "false" },
    { "new:f;lz:t", "do:cas:t,t", "true" },
    { "new:f;lz:t", "do:wcas:f,t", "false" },
    { "new:f;lz:t", "do:wcas:t,f", "true" },
    { "new:f;lz:t", "do:wcas:f,f", "false" },
    { "new:f;lz:t", "do:wcas:t,t", "true" },
    { "new:t;lz:f", "get", "false" },
    { "new:t;lz:f", "do:set:t", "done" },
    { "new:t;lz:f", "do:set:f", "done" },
    { "new:t;lz:f", "do:lz:t", "done" },
    { "new:t;lz:f", "do:lz:f", "done" },
    { "new:t;lz:f", "do:gas:t", "false" },
    { "new:t;lz:f", "do:gas:f", "false" },
    { "new:t;lz:f", "do:cas:f,t", "true" },
    { "new:t;lz:f", "do:cas:t,f", "false" },
    { "new:t;lz:f", "do:cas:f,f", "true" },
    { "new:t;lz:f", "do:cas:t,t", "false" },
    { "new:t;lz:f", "do:wcas:f,t", "true" },
    { "new:t;lz:f", "do:wcas:t,f", "false" },
    { "new:t;lz:f", "do:wcas:f,f", "true" },
    { "new:t;lz:f", "do:wcas:t,t", "false" },
    { "new:f;gas:t", "get", "true" },
    { "new:f;gas:t", "do:set:t", "done" },
    { "new:f;gas:t", "do:set:f", "done" },
    { "new:f;gas:t", "do:lz:t", "done" },
    { "new:f;gas:t", "do:lz:f", "done" },
    { "new:f;gas:t", "do:gas:t", "true" },
    { "new:f;gas:t", "do:gas:f", "true" },
    { "new:f;gas:t", "do:cas:f,t", "false" },
    { "new:f;gas:t", "do:cas:t,f", "true" },
    { "new:f;gas:t", "do:cas:f,f", "false" },
    { "new:f;gas:t", "do:cas:t,t", "true" },
    { "new:f;gas:t", "do:wcas:f,t", "false" },
    { "new:f;gas:t", "do:wcas:t,f", "true" },
    { "new:f;gas:t", "do:wcas:f,f", "false" },
    { "new:f;gas:t", "do:wcas:t,t", "true" },
    { "new:t;gas:f", "get", "false" },
    { "new:t;gas:f", "do:set:t", "done" },
    { "new:t;gas:f", "do:set:f", "done" },
    { "new:t;gas:f", "do:lz:t", "done" },
    { "new:t;gas:f", "do:lz:f", "done" },
    { "new:t;gas:f", "do:gas:t", "false" },
    { "new:t;gas:f", "do:gas:f", "false" },
    { "new:t;gas:f", "do:cas:f,t", "true" },
    { "new:t;gas:f", "do:cas:t,f", "false" },
    { "new:t;gas:f", "do:cas:f,f", "true" },
    { "new:t;gas:f", "do:cas:t,t", "false" },
    { "new:t;gas:f", "do:wcas:f,t", "true" },
    { "new:t;gas:f", "do:wcas:t,f", "false" },
    { "new:t;gas:f", "do:wcas:f,f", "true" },
    { "new:t;gas:f", "do:wcas:t,t", "false" },
    { "new:t;gas:t", "get", "true" },
    { "new:t;gas:t", "do:set:t", "done" },
    { "new:t;gas:t", "do:set:f", "done" },
    { "new:t;gas:t", "do:lz:t", "done" },
    { "new:t;gas:t", "do:lz:f", "done" },
    { "new:t;gas:t", "do:gas:t", "true" },
    { "new:t;gas:t", "do:gas:f", "true" },
    { "new:t;gas:t", "do:cas:f,t", "false" },
    { "new:t;gas:t", "do:cas:t,f", "true" },
    { "new:t;gas:t", "do:cas:f,f", "false" },
    { "new:t;gas:t", "do:cas:t,t", "true" },
    { "new:t;gas:t", "do:wcas:f,t", "false" },
    { "new:t;gas:t", "do:wcas:t,f", "true" },
    { "new:t;gas:t", "do:wcas:f,f", "false" },
    { "new:t;gas:t", "do:wcas:t,t", "true" },
    { "new:f;cas:f,t", "get", "true" },
    { "new:f;cas:f,t", "do:set:t", "done" },
    { "new:f;cas:f,t", "do:set:f", "done" },
    { "new:f;cas:f,t", "do:lz:t", "done" },
    { "new:f;cas:f,t", "do:lz:f", "done" },
    { "new:f;cas:f,t", "do:gas:t", "true" },
    { "new:f;cas:f,t", "do:gas:f", "true" },
    { "new:f;cas:f,t", "do:cas:f,t", "false" },
    { "new:f;cas:f,t", "do:cas:t,f", "true" },
    { "new:f;cas:f,t", "do:cas:f,f", "false" },
    { "new:f;cas:f,t", "do:cas:t,t", "true" },
    { "new:f;cas:f,t", "do:wcas:f,t", "false" },
    { "new:f;cas:f,t", "do:wcas:t,f", "true" },
    { "new:f;cas:f,t", "do:wcas:f,f", "false" },
    { "new:f;cas:f,t", "do:wcas:t,t", "true" },
    { "new:f;cas:t,f", "get", "false" },
    { "new:f;cas:t,f", "do:set:t", "done" },
    { "new:f;cas:t,f", "do:set:f", "done" },
    { "new:f;cas:t,f", "do:lz:t", "done" },
    { "new:f;cas:t,f", "do:lz:f", "done" },
    { "new:f;cas:t,f", "do:gas:t", "false" },
    { "new:f;cas:t,f", "do:gas:f", "false" },
    { "new:f;cas:t,f", "do:cas:f,t", "true" },
    { "new:f;cas:t,f", "do:cas:t,f", "false" },
    { "new:f;cas:t,f", "do:cas:f,f", "true" },
    { "new:f;cas:t,f", "do:cas:t,t", "false" },
    { "new:f;cas:t,f", "do:wcas:f,t", "true" },
    { "new:f;cas:t,f", "do:wcas:t,f", "false" },
    { "new:f;cas:t,f", "do:wcas:f,f", "true" },
    { "new:f;cas:t,f", "do:wcas:t,t", "false" },
    { "new:t;cas:t,f", "get", "false" },
    { "new:t;cas:t,f", "do:set:t", "done" },
    { "new:t;cas:t,f", "do:set:f", "done" },
    { "new:t;cas:t,f", "do:lz:t", "done" },
    { "new:t;cas:t,f", "do:lz:f", "done" },
    { "new:t;cas:t,f", "do:gas:t", "false" },
    { "new:t;cas:t,f", "do:gas:f", "false" },
    { "new:t;cas:t,f", "do:cas:f,t", "true" },
    { "new:t;cas:t,f", "do:cas:t,f", "false" },
    { "new:t;cas:t,f", "do:cas:f,f", "true" },
    { "new:t;cas:t,f", "do:cas:t,t", "false" },
    { "new:t;cas:t,f", "do:wcas:f,t", "true" },
    { "new:t;cas:t,f", "do:wcas:t,f", "false" },
    { "new:t;cas:t,f", "do:wcas:f,f", "true" },
    { "new:t;cas:t,f", "do:wcas:t,t", "false" },
    { "new:t;cas:f,t", "get", "true" },
    { "new:t;cas:f,t", "do:set:t", "done" },
    { "new:t;cas:f,t", "do:set:f", "done" },
    { "new:t;cas:f,t", "do:lz:t", "done" },
    { "new:t;cas:f,t", "do:lz:f", "done" },
    { "new:t;cas:f,t", "do:gas:t", "true" },
    { "new:t;cas:f,t", "do:gas:f", "true" },
    { "new:t;cas:f,t", "do:cas:f,t", "false" },
    { "new:t;cas:f,t", "do:cas:t,f", "true" },
    { "new:t;cas:f,t", "do:cas:f,f", "false" },
    { "new:t;cas:f,t", "do:cas:t,t", "true" },
    { "new:t;cas:f,t", "do:wcas:f,t", "false" },
    { "new:t;cas:f,t", "do:wcas:t,f", "true" },
    { "new:t;cas:f,t", "do:wcas:f,f", "false" },
    { "new:t;cas:f,t", "do:wcas:t,t", "true" },
    { "new:f;cas:f,f", "get", "false" },
    { "new:f;cas:f,f", "do:set:t", "done" },
    { "new:f;cas:f,f", "do:set:f", "done" },
    { "new:f;cas:f,f", "do:lz:t", "done" },
    { "new:f;cas:f,f", "do:lz:f", "done" },
    { "new:f;cas:f,f", "do:gas:t", "false" },
    { "new:f;cas:f,f", "do:gas:f", "false" },
    { "new:f;cas:f,f", "do:cas:f,t", "true" },
    { "new:f;cas:f,f", "do:cas:t,f", "false" },
    { "new:f;cas:f,f", "do:cas:f,f", "true" },
    { "new:f;cas:f,f", "do:cas:t,t", "false" },
    { "new:f;cas:f,f", "do:wcas:f,t", "true" },
    { "new:f;cas:f,f", "do:wcas:t,f", "false" },
    { "new:f;cas:f,f", "do:wcas:f,f", "true" },
    { "new:f;cas:f,f", "do:wcas:t,t", "false" },
    { "new:t;cas:t,t", "get", "true" },
    { "new:t;cas:t,t", "do:set:t", "done" },
    { "new:t;cas:t,t", "do:set:f", "done" },
    { "new:t;cas:t,t", "do:lz:t", "done" },
    { "new:t;cas:t,t", "do:lz:f", "done" },
    { "new:t;cas:t,t", "do:gas:t", "true" },
    { "new:t;cas:t,t", "do:gas:f", "true" },
    { "new:t;cas:t,t", "do:cas:f,t", "false" },
    { "new:t;cas:t,t", "do:cas:t,f", "true" },
    { "new:t;cas:t,t", "do:cas:f,f", "false" },
    { "new:t;cas:t,t", "do:cas:t,t", "true" },
    { "new:t;cas:t,t", "do:wcas:f,t", "false" },
    { "new:t;cas:t,t", "do:wcas:t,f", "true" },
    { "new:t;cas:t,t", "do:wcas:f,f", "false" },
    { "new:t;cas:t,t", "do:wcas:t,t", "true" },
    { "new:f;wcas:f,t", "get", "true" },
    { "new:f;wcas:f,t", "do:set:t", "done" },
    { "new:f;wcas:f,t", "do:set:f", "done" },
    { "new:f;wcas:f,t", "do:lz:t", "done" },
    { "new:f;wcas:f,t", "do:lz:f", "done" },
    { "new:f;wcas:f,t", "do:gas:t", "true" },
    { "new:f;wcas:f,t", "do:gas:f", "true" },
    { "new:f;wcas:f,t", "do:cas:f,t", "false" },
    { "new:f;wcas:f,t", "do:cas:t,f", "true" },
    { "new:f;wcas:f,t", "do:cas:f,f", "false" },
    { "new:f;wcas:f,t", "do:cas:t,t", "true" },
    { "new:f;wcas:f,t", "do:wcas:f,t", "false" },
    { "new:f;wcas:f,t", "do:wcas:t,f", "true" },
    { "new:f;wcas:f,t", "do:wcas:f,f", "false" },
    { "new:f;wcas:f,t", "do:wcas:t,t", "true" },
    { "new:f;wcas:t,f", "get", "false" },
    { "new:f;wcas:t,f", "do:set:t", "done" },
    { "new:f;wcas:t,f", "do:set:f", "done" },
    { "new:f;wcas:t,f", "do:lz:t", "done" },
    { "new:f;wcas:t,f", "do:lz:f", "done" },
    { "new:f;wcas:t,f", "do:gas:t", "false" },
    { "new:f;wcas:t,f", "do:gas:f", "false" },
    { "new:f;wcas:t,f", "do:cas:f,t", "true" },
    { "new:f;wcas:t,f", "do:cas:t,f", "false" },
    { "new:f;wcas:t,f", "do:cas:f,f", "true" },
    { "new:f;wcas:t,f", "do:cas:t,t", "false" },
    { "new:f;wcas:t,f", "do:wcas:f,t", "true" },
    { "new:f;wcas:t,f", "do:wcas:t,f", "false" },
    { "new:f;wcas:t,f", "do:wcas:f,f", "true" },
    { "new:f;wcas:t,f", "do:wcas:t,t", "false" },
    { "new:t;wcas:t,f", "get", "false" },
    { "new:t;wcas:t,f", "do:set:t", "done" },
    { "new:t;wcas:t,f", "do:set:f", "done" },
    { "new:t;wcas:t,f", "do:lz:t", "done" },
    { "new:t;wcas:t,f", "do:lz:f", "done" },
    { "new:t;wcas:t,f", "do:gas:t", "false" },
    { "new:t;wcas:t,f", "do:gas:f", "false" },
    { "new:t;wcas:t,f", "do:cas:f,t", "true" },
    { "new:t;wcas:t,f", "do:cas:t,f", "false" },
    { "new:t;wcas:t,f", "do:cas:f,f", "true" },
    { "new:t;wcas:t,f", "do:cas:t,t", "false" },
    { "new:t;wcas:t,f", "do:wcas:f,t", "true" },
    { "new:t;wcas:t,f", "do:wcas:t,f", "false" },
    { "new:t;wcas:t,f", "do:wcas:f,f", "true" },
    { "new:t;wcas:t,f", "do:wcas:t,t", "false" },
    { "new:t;wcas:f,t", "get", "true" },
    { "new:t;wcas:f,t", "do:set:t", "done" },
    { "new:t;wcas:f,t", "do:set:f", "done" },
    { "new:t;wcas:f,t", "do:lz:t", "done" },
    { "new:t;wcas:f,t", "do:lz:f", "done" },
    { "new:t;wcas:f,t", "do:gas:t", "true" },
    { "new:t;wcas:f,t", "do:gas:f", "true" },
    { "new:t;wcas:f,t", "do:cas:f,t", "false" },
    { "new:t;wcas:f,t", "do:cas:t,f", "true" },
    { "new:t;wcas:f,t", "do:cas:f,f", "false" },
    { "new:t;wcas:f,t", "do:cas:t,t", "true" },
    { "new:t;wcas:f,t", "do:wcas:f,t", "false" },
    { "new:t;wcas:f,t", "do:wcas:t,f", "true" },
    { "new:t;wcas:f,t", "do:wcas:f,f", "false" },
    { "new:t;wcas:f,t", "do:wcas:t,t", "true" },
    { "new;set:t;set:f", "get", "false" },
    { "new;set:t;set:f", "do:set:t", "done" },
    { "new;set:t;set:f", "do:set:f", "done" },
    { "new;set:t;set:f", "do:lz:t", "done" },
    { "new;set:t;set:f", "do:lz:f", "done" },
    { "new;set:t;set:f", "do:gas:t", "false" },
    { "new;set:t;set:f", "do:gas:f", "false" },
    { "new;set:t;set:f", "do:cas:f,t", "true" },
    { "new;set:t;set:f", "do:cas:t,f", "false" },
    { "new;set:t;set:f", "do:cas:f,f", "true" },
    { "new;set:t;set:f", "do:cas:t,t", "false" },
    { "new;set:t;set:f", "do:wcas:f,t", "true" },
    { "new;set:t;set:f", "do:wcas:t,f", "false" },
    { "new;set:t;set:f", "do:wcas:f,f", "true" },
    { "new;set:t;set:f", "do:wcas:t,t", "false" },
    { "new;gas:t;gas:f", "get", "false" },
    { "new;gas:t;gas:f", "do:set:t", "done" },
    { "new;gas:t;gas:f", "do:set:f", "done" },
    { "new;gas:t;gas:f", "do:lz:t", "done" },
    { "new;gas:t;gas:f", "do:lz:f", "done" },
    { "new;gas:t;gas:f", "do:gas:t", "false" },
    { "new;gas:t;gas:f", "do:gas:f", "false" },
    { "new;gas:t;gas:f", "do:cas:f,t", "true" },
    { "new;gas:t;gas:f", "do:cas:t,f", "false" },
    { "new;gas:t;gas:f", "do:cas:f,f", "true" },
    { "new;gas:t;gas:f", "do:cas:t,t", "false" },
    { "new;gas:t;gas:f", "do:wcas:f,t", "true" },
    { "new;gas:t;gas:f", "do:wcas:t,f", "false" },
    { "new;gas:t;gas:f", "do:wcas:f,f", "true" },
    { "new;gas:t;gas:f", "do:wcas:t,t", "false" },
    { "new;cas:f,t;cas:t,f", "get", "false" },
    { "new;cas:f,t;cas:t,f", "do:set:t", "done" },
    { "new;cas:f,t;cas:t,f", "do:set:f", "done" },
    { "new;cas:f,t;cas:t,f", "do:lz:t", "done" },
    { "new;cas:f,t;cas:t,f", "do:lz:f", "done" },
    { "new;cas:f,t;cas:t,f", "do:gas:t", "false" },
    { "new;cas:f,t;cas:t,f", "do:gas:f", "false" },
    { "new;cas:f,t;cas:t,f", "do:cas:f,t", "true" },
    { "new;cas:f,t;cas:t,f", "do:cas:t,f", "false" },
    { "new;cas:f,t;cas:t,f", "do:cas:f,f", "true" },
    { "new;cas:f,t;cas:t,f", "do:cas:t,t", "false" },
    { "new;cas:f,t;cas:t,f", "do:wcas:f,t", "true" },
    { "new;cas:f,t;cas:t,f", "do:wcas:t,f", "false" },
    { "new;cas:f,t;cas:t,f", "do:wcas:f,f", "true" },
    { "new;cas:f,t;cas:t,f", "do:wcas:t,t", "false" },
    { "new;set:t;wcas:t,f;gas:f", "get", "false" },
    { "new;set:t;wcas:t,f;gas:f", "do:set:t", "done" },
    { "new;set:t;wcas:t,f;gas:f", "do:set:f", "done" },
    { "new;set:t;wcas:t,f;gas:f", "do:lz:t", "done" },
    { "new;set:t;wcas:t,f;gas:f", "do:lz:f", "done" },
    { "new;set:t;wcas:t,f;gas:f", "do:gas:t", "false" },
    { "new;set:t;wcas:t,f;gas:f", "do:gas:f", "false" },
    { "new;set:t;wcas:t,f;gas:f", "do:cas:f,t", "true" },
    { "new;set:t;wcas:t,f;gas:f", "do:cas:t,f", "false" },
    { "new;set:t;wcas:t,f;gas:f", "do:cas:f,f", "true" },
    { "new;set:t;wcas:t,f;gas:f", "do:cas:t,t", "false" },
    { "new;set:t;wcas:t,f;gas:f", "do:wcas:f,t", "true" },
    { "new;set:t;wcas:t,f;gas:f", "do:wcas:t,f", "false" },
    { "new;set:t;wcas:t,f;gas:f", "do:wcas:f,f", "true" },
    { "new;set:t;wcas:t,f;gas:f", "do:wcas:t,t", "false" },
};


//---- What java answered, asked of this one ------------------------------

static const Integer AB65_ROWS_LEN = sizeof(AB65_ROWS)/sizeof(AB65_ROWS[0]);

static String AbSayFlag(
    /* [in] */ Boolean b)
{
    return String(b ? "true" : "false");
}

static Boolean AbFlagOf(
    /* [in] */ const char* t)
{
    return strcmp(t, "t") == 0;
}

/** One op applied to a. "" went through, "!Xxx" was refused, otherwise what it
    handed back. */
static String AbDoThis(
    /* [in] */ IAtomicBoolean* a,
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
        ECode ec = a->Set(AbFlagOf(tail.string()));
        if (FAILED(ec)) {
            return String("!SetRefused");
        }
        return String("");
    }
    // lazySet is what java calls it; the interface spells it the way it is
    // spelled, which is not the way it is said.
    if (tag.Equals(String("lz"))) {
        ECode ec = a->LzaySet(AbFlagOf(tail.string()));
        if (FAILED(ec)) {
            return String("!LazySetRefused");
        }
        return String("");
    }
    if (tag.Equals(String("gas"))) {
        Boolean prev = false;
        ECode ec = a->GetAndSet(AbFlagOf(tail.string()), prev);
        if (FAILED(ec)) {
            return String("!GetAndSetRefused");
        }
        return AbSayFlag(prev);
    }
    if (tag.Equals(String("cas")) || tag.Equals(String("wcas"))) {
        Integer comma = tail.IndexOf(',');
        Boolean went = false;
        ECode ec = tag.Equals(String("cas"))
                ? a->CompareAndSet(AbFlagOf(tail.Substring(0, comma).string()),
                        AbFlagOf(tail.Substring(comma + 1).string()), &went)
                : a->WeakCompareAndSet(AbFlagOf(tail.Substring(0, comma).string()),
                        AbFlagOf(tail.Substring(comma + 1).string()), &went);
        if (FAILED(ec)) {
            return String("!CompareAndSetRefused");
        }
        return AbSayFlag(went);
    }
    return String("!UnknownOp");
}

/** Builds an AtomicBoolean from a spec. "" all the way; "!Xxx" means some op
    was refused on the way. */
static String AbBuildThis(
    /* [in] */ const char* spec,
    /* [out] */ AutoPtr<IAtomicBoolean>& out)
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
                ECode ec = CAtomicBoolean::New(
                        IID_IAtomicBoolean, (IInterface**)&out);
                if (FAILED(ec)) {
                    return String("!NewRefused");
                }
            } else if (one.StartsWith(String("new:"))) {
                ECode ec = CAtomicBoolean::New(AbFlagOf(one.Substring(4).string()),
                        IID_IAtomicBoolean, (IInterface**)&out);
                if (FAILED(ec)) {
                    return String("!NewRefused");
                }
            } else {
                String r = AbDoThis(out, one.string());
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
 * Every row of what java answered for a flag that several threads may change at
 * once, /home/xilong/hd8t/tmp/jprobe/ab65.txt, asked of this one. It is the
 * smallest of these tables: a box holding one of two answers, asked six ways.
 */
TEST(AtomicBooleanTest, WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes)
{
    for (Integer i = 0;  i < AB65_ROWS_LEN;  i++) {
        AutoPtr<IAtomicBoolean> atomic;
        String trouble = AbBuildThis(AB65_ROWS[i].spec, atomic);
        String got;
        if (trouble.GetLength() > 0) {
            got = trouble;
        }
        else if (strncmp(AB65_ROWS[i].ask, "do:", 3) == 0) {
            got = AbDoThis(atomic, AB65_ROWS[i].ask + 3);
            if (got.GetLength() == 0) {
                got = String("done");
            }
        }
        else {
            Boolean value = false;
            ECode ec = atomic->Get(value);
            got = FAILED(ec) ? String("!GetRefused") : AbSayFlag(value);
        }
        String expected(AB65_ROWS[i].answer);
        EXPECT_TRUE(got.Equals(expected))
                << "spec=" << AB65_ROWS[i].spec
                << " ask=" << AB65_ROWS[i].ask
                << " expected=" << AB65_ROWS[i].answer
                << " got=" << got.string();
    }
}


/*--------------------------------------------------------------------------
 * What java answers to the same run of operations.
 *
 * The class has six answers and they are all plain: get, getAndSet, set,
 * lazySet and the two compare-and-sets. What is worth pinning is what they do
 * to the flag that is left behind - a compare-and-set whose expectation is not
 * there must change nothing, a set always changes it, and the value a
 * getAndSet answers is the one from before it - so each row is a run of steps
 * and the answers of all of them, read off
 * test/libcore/probes/util/concurrent/atomic/atomicboolean/AB143.java.
 *
 * The weak form is asked too: java documents that it may answer false and
 * change nothing even when the flag is the expected one, and these rows record
 * that on this machine it does not - if a machine ever says otherwise, that
 * row is the contract and not this one.
 *
 * A run is written "start;step;step", a step being g, q:V, s:V, l:V, c:A,B or
 * w:A,B; the answers are tab separated, "-" for the two that answer nothing.
 *------------------------------------------------------------------------*/

struct ARunOfOneBox {
    const char* mSpec;
    const char* mAnswers;
};

static const ARunOfOneBox RUNS_OF_ONE_BOX[] = {
    { "0;g;q:1;g", "0\t0\t0\t1\t1" },
    { "1;g;q:0;g", "1\t1\t1\t0\t0" },
    { "0;c:0,1;g", "0\t1\t1\t1" },
    { "0;c:1,0;g", "0\t0\t0\t0" },
    { "1;c:1,0;g", "1\t1\t0\t0" },
    { "1;c:0,1;g", "1\t0\t1\t1" },
    { "0;w:0,1;g", "0\t1\t1\t1" },
    { "0;w:1,0;g", "0\t0\t0\t0" },
    { "1;w:1,0;g", "1\t1\t0\t0" },
    { "1;w:0,1;g", "1\t0\t1\t1" },
    { "0;s:1;g;s:0;g", "0\t-\t1\t-\t0\t0" },
    { "0;l:1;g;l:0;g", "0\t-\t1\t-\t0\t0" },
    { "0;c:0,1;c:1,0;c:0,1;g", "0\t1\t1\t1\t1\t1" },
    { "1;q:0;q:1;q:0;g", "1\t1\t0\t1\t0\t0" },
    { "0;q:1;c:1,0;c:0,1;g", "0\t0\t1\t1\t1\t1" },
    { "0;s:1;w:1,0;g", "0\t-\t1\t0\t0" },
    { "0;s:1;c:0,0;g", "0\t-\t0\t1\t1" },
    { "1;l:0;c:0,1;g", "1\t-\t1\t1\t1" },
    { "0;g;g;g;g", "0\t0\t0\t0\t0\t0" },
    { "1;q:1;q:1;q:1;g", "1\t1\t1\t1\t1\t1" },
    { "0;s:1;c:1,0;s:0;c:0,0;g", "0\t-\t1\t-\t1\t0\t0" },
    { "1;w:1,0;w:0,1;w:0,1;g", "1\t1\t1\t0\t1\t1" },
};

#define HOW_MANY_RUNS_OF_ONE_BOX \
    ((Integer)(sizeof(RUNS_OF_ONE_BOX) / sizeof(RUNS_OF_ONE_BOX[0])))

/** The flag a ":1" or a ":0" stands for. */
static Boolean TheValueIn(
    /* [in] */ const std::string& text)
{
    return !text.empty() && (text[text.size() - 1] == '1');
}

/** Runs one spec and answers what the box said, tab separated as the probe does. */
static std::string ARunOfTheBox(
    /* [in] */ IAtomicBoolean* box,
    /* [in] */ const std::string& spec)
{
    std::string out;
    size_t at = spec.find(';');
    out += spec.substr(0, at);

    while (at != std::string::npos) {
        size_t next = spec.find(';', at + 1);
        std::string step = spec.substr(at + 1,
                (next == std::string::npos) ? std::string::npos : (next - at - 1));
        std::string rest = step.substr(1);
        Boolean answer = false;
        Boolean answersAValue = true;

        switch (step[0]) {
            case 'g':
                box->Get(answer);
                break;
            case 'q':
                box->GetAndSet(TheValueIn(rest), answer);
                break;
            case 's':
                box->Set(TheValueIn(rest));
                answersAValue = false;
                break;
            case 'l':
                box->LzaySet(TheValueIn(rest));
                answersAValue = false;
                break;
            case 'c': {
                size_t comma = rest.find(',');
                box->CompareAndSet(TheValueIn(rest.substr(0, comma)),
                        TheValueIn(rest.substr(comma + 1)), &answer);
                break;
            }
            case 'w': {
                size_t comma = rest.find(',');
                box->WeakCompareAndSet(TheValueIn(rest.substr(0, comma)),
                        TheValueIn(rest.substr(comma + 1)), &answer);
                break;
            }
        }

        out += '\t';
        out += answersAValue ? (answer ? '1' : '0') : '-';
        at = next;
    }

    Boolean last = false;
    box->Get(last);
    out += '\t';
    out += last ? '1' : '0';

    return out;
}

TEST(AtomicBooleanTest, WhatJavaAnswersToTheSameRun)
{
    for (Integer i = 0;  i < HOW_MANY_RUNS_OF_ONE_BOX;  i++) {
        AutoPtr<IAtomicBoolean> box;
        ECode ec = CAtomicBoolean::New(RUNS_OF_ONE_BOX[i].mSpec[0] == '1',
                IID_IAtomicBoolean, (IInterface**)&box);
        ASSERT_EQ(NOERROR, ec) << RUNS_OF_ONE_BOX[i].mSpec;
        ASSERT_TRUE(box != nullptr) << RUNS_OF_ONE_BOX[i].mSpec;

        EXPECT_STREQ(RUNS_OF_ONE_BOX[i].mAnswers,
                ARunOfTheBox(box, RUNS_OF_ONE_BOX[i].mSpec).c_str())
                << RUNS_OF_ONE_BOX[i].mSpec;
    }
}
