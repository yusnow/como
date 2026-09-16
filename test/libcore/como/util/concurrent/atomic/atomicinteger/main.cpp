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

#include "como.util.concurrent.atomic.CAtomicInteger.h"
#include "como.util.concurrent.atomic.IAtomicInteger.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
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
}