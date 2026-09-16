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

#include "como.core.CInteger.h"
#include "como.core.CThreadLocal.h"
#include "como.core.IInteger.h"
#include "como.core.IThreadLocal.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>

using namespace como;
using namespace como::core;

static AutoPtr<IThreadLocal> NewThreadLocal()
{
    AutoPtr<IThreadLocal> local;
    ECode ec = CThreadLocal::New(IID_IThreadLocal, (IInterface**)&local);
    EXPECT_EQ(NOERROR, ec);
    return local;
}

static AutoPtr<IInteger> NewInteger(
    /* [in] */ Integer value)
{
    AutoPtr<IInteger> integer;
    ECode ec = CInteger::New(value, IID_IInteger, (IInterface**)&integer);
    EXPECT_EQ(NOERROR, ec);
    return integer;
}

/**
 * CThreadLocal is created through the factory the code generator emits
 * for the coclass, and it starts out with no value.
 */
TEST(ThreadLocalTest, TestIsRegisteredAsThreadLocal)
{
    AutoPtr<IThreadLocal> local = NewThreadLocal();
    ASSERT_NE(nullptr, local.Get());

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, local->Get(value));
    EXPECT_EQ(nullptr, value.Get());
}

/**
 * What a thread puts in its slot comes back out of it, and it is the
 * very same object: the slot holds a reference, not a copy.
 */
TEST(ThreadLocalTest, TestSetAndGet)
{
    AutoPtr<IThreadLocal> local = NewThreadLocal();
    ASSERT_NE(nullptr, local.Get());

    AutoPtr<IInteger> one = NewInteger(1);
    ASSERT_NE(nullptr, one.Get());

    EXPECT_EQ(NOERROR, local->Set(one));

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, local->Get(value));
    EXPECT_EQ(one.Get(), value.Get());

    AutoPtr<IInteger> number = IInteger::Probe(value);
    ASSERT_NE(nullptr, number.Get());
    Integer n = 0;
    EXPECT_EQ(NOERROR, number->GetValue(n));
    EXPECT_EQ(1, n);

    // a new value takes the place of the old one
    AutoPtr<IInteger> two = NewInteger(2);
    ASSERT_NE(nullptr, two.Get());
    EXPECT_EQ(NOERROR, local->Set(two));

    AutoPtr<IInterface> replaced;
    EXPECT_EQ(NOERROR, local->Get(replaced));
    EXPECT_EQ(two.Get(), replaced.Get());
    EXPECT_NE(one.Get(), replaced.Get());
}

/**
 * A removed slot is a slot with no value, and it stays usable.
 */
TEST(ThreadLocalTest, TestRemove)
{
    AutoPtr<IThreadLocal> local = NewThreadLocal();
    ASSERT_NE(nullptr, local.Get());

    AutoPtr<IInteger> one = NewInteger(1);
    ASSERT_NE(nullptr, one.Get());
    EXPECT_EQ(NOERROR, local->Set(one));

    EXPECT_EQ(NOERROR, local->Remove());

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, local->Get(value));
    EXPECT_EQ(nullptr, value.Get());

    // removing an empty slot is not an error
    EXPECT_EQ(NOERROR, local->Remove());

    AutoPtr<IInteger> two = NewInteger(2);
    ASSERT_NE(nullptr, two.Get());
    EXPECT_EQ(NOERROR, local->Set(two));

    AutoPtr<IInterface> again;
    EXPECT_EQ(NOERROR, local->Get(again));
    EXPECT_EQ(two.Get(), again.Get());
}

/**
 * Two thread locals are two slots: what goes into one does not come
 * out of the other.
 */
TEST(ThreadLocalTest, TestTwoThreadLocals)
{
    AutoPtr<IThreadLocal> first = NewThreadLocal();
    AutoPtr<IThreadLocal> second = NewThreadLocal();
    ASSERT_NE(nullptr, first.Get());
    ASSERT_NE(nullptr, second.Get());

    AutoPtr<IInteger> one = NewInteger(1);
    ASSERT_NE(nullptr, one.Get());
    EXPECT_EQ(NOERROR, first->Set(one));

    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, second->Get(value));
    EXPECT_EQ(nullptr, value.Get());
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(ThreadLocalTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CThreadLocal, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CThreadLocal", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    IInterface* object = nullptr;
    EXPECT_EQ(NOERROR, metaCoclass->CreateObject(IID_IThreadLocal, &object));
    ASSERT_NE(nullptr, object);
    EXPECT_NE(nullptr, IThreadLocal::Probe(object));
    object->Release();
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
