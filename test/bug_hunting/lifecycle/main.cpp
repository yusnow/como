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

#include <comoobj.h>
#include <comoref.h>

#include <gtest/gtest.h>

#include <atomic>
#include <string.h>
#include <thread>
#include <vector>

using namespace como;

/**
 * Bug hunting, the lifetime pass.
 *
 * What is looked for here is what a reference count is supposed to keep
 * true: an object is there while someone holds it, gone when nobody does,
 * and every way of holding it or letting go of it - from one thread or from
 * several at once, through a weak reference or through a probe - agrees
 * about when that is.
 */

static std::atomic<Integer>  MADE(0);
static std::atomic<Integer>  GONE(0);

class Counted
    : public Object
{
public:
    Counted()
    {
        MADE.fetch_add(1);
    }

    ~Counted() override
    {
        GONE.fetch_add(1);
    }
};

//=========================================================================
// Reference counting: what the count has to say
//=========================================================================

TEST(RefCountProperty, AddRefAndReleaseComeBackToWhereTheyStarted)
{
    AutoPtr<Counted> obj = new Counted();
    ASSERT_TRUE(nullptr != obj);

    EXPECT_EQ(1, obj->GetStrongCount());

    for (Integer i = 0;  i < 100;  i++) {
        obj->AddRef();
    }
    EXPECT_EQ(101, obj->GetStrongCount());

    for (Integer i = 0;  i < 100;  i++) {
        obj->Release();
    }
    EXPECT_EQ(1, obj->GetStrongCount());
}

TEST(RefCountProperty, AutoPtrCopiesCountThemselves)
{
    AutoPtr<Counted> one = new Counted();
    EXPECT_EQ(1, one->GetStrongCount());

    {
        AutoPtr<Counted> two = one;
        EXPECT_EQ(2, one->GetStrongCount());
        EXPECT_EQ(2, two->GetStrongCount());

        AutoPtr<Counted> three;
        three = two;
        EXPECT_EQ(3, two->GetStrongCount());
    }

    EXPECT_EQ(1, one->GetStrongCount());
}

TEST(RefCountProperty, MovingDoesNotAddAReference)
{
    AutoPtr<Counted> one = new Counted();
    AutoPtr<Counted> two = std::move(one);

    EXPECT_TRUE(nullptr == one);
    EXPECT_EQ(1, two->GetStrongCount());
}

TEST(RefCountProperty, WeakReferenceDoesNotKeepTheObject)
{
    AutoPtr<Counted> obj = new Counted();
    RefBase::WeakRef* weak = obj->CreateWeak(nullptr);
    ASSERT_TRUE(nullptr != weak);

    EXPECT_TRUE(weak->AttemptIncStrong(nullptr));
    EXPECT_EQ(2, obj->GetStrongCount());
    obj->Release();
    EXPECT_EQ(1, obj->GetStrongCount());

    obj = nullptr;

    // Nothing holds it now, and what is left is a weak reference: asking it
    // for the object has to say there is none, and not hand back memory
    // that has been let go of.
    EXPECT_FALSE(weak->AttemptIncStrong(nullptr));
}

TEST(RefCountProperty, MadeAndGoneStayLevel)
{
    MADE.store(0);
    GONE.store(0);

    for (Integer i = 0;  i < 10000;  i++) {
        AutoPtr<Counted> obj = new Counted();
        obj->AddRef();
        obj->Release();
    }

    EXPECT_EQ(MADE.load(), GONE.load());
    EXPECT_EQ(10000, GONE.load());
}

//=========================================================================
// Several threads at once
//=========================================================================

TEST(RefCountConcurrent, AddRefAndReleaseFromManyThreads)
{
    AutoPtr<Counted> obj = new Counted();
    ASSERT_TRUE(nullptr != obj);

    const Integer threads = 8;
    const Integer rounds = 2000;

    std::vector<std::thread> workers;
    for (Integer t = 0;  t < threads;  t++) {
        workers.push_back(std::thread([&obj, rounds]() {
            for (Integer i = 0;  i < rounds;  i++) {
                obj->AddRef();
                obj->Release();
            }
        }));
    }
    for (size_t i = 0;  i < workers.size();  i++) {
        workers[i].join();
    }

    // Everyone took one and gave one back, so what is left is the one this
    // held to begin with - and not a count that lost an increment.
    EXPECT_EQ(1, obj->GetStrongCount());
}

TEST(RefCountConcurrent, ProbeWhileAnotherThreadLetsGo)
{
    MADE.store(0);
    GONE.store(0);

    AutoPtr<Counted> obj = new Counted();

    std::atomic<Boolean> stop(false);
    std::atomic<Integer> probes(0);

    std::thread prober([&obj, &stop, &probes]() {
        while (!stop.load()) {
            IObject* probed = IObject::Probe(static_cast<IObject*>(&(*obj)));
            if (nullptr != probed) {
                probes.fetch_add(1);
            }
        }
    });

    std::thread holder([&obj]() {
        for (Integer i = 0;  i < 50000;  i++) {
            AutoPtr<Counted> copy = obj;
        }
    });

    holder.join();
    stop.store(true);
    prober.join();

    EXPECT_EQ(1, obj->GetStrongCount());
    EXPECT_GT(probes.load(), 0);
}

TEST(RefCountConcurrent, ManyObjectsMadeAndDroppedAtOnce)
{
    MADE.store(0);
    GONE.store(0);

    const Integer threads = 4;
    std::vector<std::thread> workers;
    for (Integer t = 0;  t < threads;  t++) {
        workers.push_back(std::thread([]() {
            for (Integer i = 0;  i < 5000;  i++) {
                AutoPtr<Counted> obj = new Counted();
                AutoPtr<Counted> copy = obj;
                EXPECT_EQ(2, copy->GetStrongCount());
            }
        }));
    }
    for (size_t i = 0;  i < workers.size();  i++) {
        workers[i].join();
    }

    EXPECT_EQ(20000, MADE.load());
    EXPECT_EQ(MADE.load(), GONE.load());
}

//=========================================================================
// Probe: what it answers when you ask for the wrong thing
//=========================================================================

TEST(ProbeBoundary, AskingForAnInterfaceItDoesNotHave)
{
    AutoPtr<Counted> obj = new Counted();

    IObject* asObject = IObject::Probe(static_cast<IObject*>(&(*obj)));
    ASSERT_TRUE(nullptr != asObject);

    // An interface this object does not implement: the answer is nothing,
    // and not something that only looks like it.
    InterfaceID nonsense;
    memset(&nonsense, 0xAB, sizeof(InterfaceID));
    EXPECT_TRUE(nullptr == asObject->Probe(nonsense));

    // And the one it does have it still has.
    EXPECT_TRUE(nullptr != IObject::Probe(asObject));
}

TEST(ProbeBoundary, ProbeOfNothingIsNothing)
{
    IObject* obj = nullptr;

    EXPECT_TRUE(nullptr == IObject::Probe(obj));
    EXPECT_TRUE(nullptr == IInterface::Probe(nullptr));
}

int main(
    int argc,
    char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
