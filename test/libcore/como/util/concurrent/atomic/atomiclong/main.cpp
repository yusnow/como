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

#include "como.util.concurrent.atomic.CAtomicLong.h"
#include "como.util.concurrent.atomic.IAtomicLong.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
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
