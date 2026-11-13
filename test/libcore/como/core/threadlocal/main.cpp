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
#include <como/core/Thread.h>
#include <comosp.h>
#include <atomic>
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

/**
 * A thread that puts a number of its own into a shared slot, says it is in,
 * waits until every thread has said so, and then reads the slot back.
 *
 * The waiting is what makes the question sharp: with one slot for the whole
 * process, every thread would read whichever number was written last; with a
 * slot for each thread, every thread reads its own no matter how the writes
 * are ordered.
 */
class SlotThread
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        AutoPtr<IInteger> number;
        if (FAILED(CInteger::New(mValue, IID_IInteger, (IInterface**)&number))) {
            return NOERROR;
        }
        mLocal->Set(number.Get());

        mReady->fetch_add(1);
        // Bounded: a thread that never gets its turn must not leave the rest
        // spinning for good.
        for (Integer spin = 0;  spin < 4000000 && mReady->load() < mThreads;  spin++) {
        }

        AutoPtr<IInterface> value;
        mLocal->Get(value);
        AutoPtr<IInteger> got = IInteger::Probe(value);
        Integer seen = -1;
        if (nullptr != got) {
            got->GetValue(seen);
        }
        mSeen = seen;
        return NOERROR;
    }

    AutoPtr<IThreadLocal> mLocal;
    Integer mValue = 0;
    Integer mSeen = -1;
    std::atomic<Integer>* mReady = nullptr;
    Integer mThreads = 0;
};

COMO_INTERFACE_IMPL_1(SlotThread, Thread, IThread);

/**
 * What one thread puts into a slot is its own: four threads put four numbers
 * in, and each reads back the one it put in.
 */
TEST(ThreadLocalTest, WhatEachThreadPutsInIsItsOwn)
{
    const Integer HOW_MANY = 4;
    AutoPtr<IThreadLocal> local = NewThreadLocal();
    ASSERT_NE(nullptr, local.Get());

    std::atomic<Integer> ready(0);
    AutoPtr<SlotThread> threads[HOW_MANY];
    for (Integer i = 0;  i < HOW_MANY;  i++) {
        threads[i] = new SlotThread();
        ASSERT_EQ(NOERROR, threads[i]->Constructor());
        threads[i]->mLocal = local;
        threads[i]->mValue = 100 + i;
        threads[i]->mReady = &ready;
        threads[i]->mThreads = HOW_MANY;
        ASSERT_EQ(NOERROR, threads[i]->Start());
    }
    for (Integer i = 0;  i < HOW_MANY;  i++) {
        ASSERT_EQ(NOERROR, threads[i]->Join());
    }
    for (Integer i = 0;  i < HOW_MANY;  i++) {
        EXPECT_EQ(100 + i, threads[i]->mSeen);
    }

    // The thread that asks after them all has put nothing in, so its slot is
    // still the empty one it started with.
    AutoPtr<IInterface> value;
    EXPECT_EQ(NOERROR, local->Get(value));
    EXPECT_EQ(nullptr, value.Get());
}

/**
 * A slot with a starting value makes one for each thread that asks for it,
 * once: the second ask of a thread is the value it was given the first time.
 */
class CountingLocal
    : public ThreadLocal
{
public:
    COMO_INTERFACE_DECL();

    AutoPtr<IInterface> InitialValue() override
    {
        sCalls.fetch_add(1);
        AutoPtr<IInteger> number;
        if (FAILED(CInteger::New(7, IID_IInteger, (IInterface**)&number))) {
            return nullptr;
        }
        return number;
    }

    static std::atomic<Integer> sCalls;
};

std::atomic<Integer> CountingLocal::sCalls(0);
COMO_INTERFACE_IMPL_1(CountingLocal, ThreadLocal, IThreadLocal);

class InitialThread
    : public Thread
{
public:
    COMO_INTERFACE_DECL();

    ECode Run() override
    {
        AutoPtr<IInterface> first, second;
        mLocal->Get(first);
        mLocal->Get(second);
        AutoPtr<IInteger> one = IInteger::Probe(first);
        AutoPtr<IInteger> two = IInteger::Probe(second);
        if (nullptr != one) {
            one->GetValue(mFirst);
        }
        if (nullptr != two) {
            two->GetValue(mSecond);
        }
        mSame = (first.Get() == second.Get());
        return NOERROR;
    }

    AutoPtr<IThreadLocal> mLocal;
    Integer mFirst = -1;
    Integer mSecond = -1;
    Boolean mSame = false;
};

COMO_INTERFACE_IMPL_1(InitialThread, Thread, IThread);

TEST(ThreadLocalTest, TheStartingValueIsMadeOnceForEachThread)
{
    AutoPtr<CountingLocal> local = new CountingLocal();
    ASSERT_EQ(NOERROR, local->Constructor());
    ASSERT_NE(nullptr, local.Get());
    CountingLocal::sCalls.store(0);

    AutoPtr<InitialThread> first = new InitialThread();
    ASSERT_EQ(NOERROR, first->Constructor());
    first->mLocal = local;
    AutoPtr<InitialThread> second = new InitialThread();
    ASSERT_EQ(NOERROR, second->Constructor());
    second->mLocal = local;

    ASSERT_EQ(NOERROR, first->Start());
    ASSERT_EQ(NOERROR, second->Start());
    ASSERT_EQ(NOERROR, first->Join());
    ASSERT_EQ(NOERROR, second->Join());

    EXPECT_EQ(7, first->mFirst);
    EXPECT_EQ(7, first->mSecond);
    EXPECT_EQ(7, second->mFirst);
    EXPECT_EQ(7, second->mSecond);
    EXPECT_TRUE(first->mSame);
    EXPECT_TRUE(second->mSame);
    // One call for each thread, not one for each ask.
    EXPECT_EQ(2, CountingLocal::sCalls.load());
}
