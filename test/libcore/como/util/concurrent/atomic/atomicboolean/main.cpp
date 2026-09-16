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

#include "como.util.concurrent.atomic.CAtomicBoolean.h"
#include "como.util.concurrent.atomic.IAtomicBoolean.h"
#include <comosp.h>
#include <gtest/gtest.h>

using namespace como;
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
