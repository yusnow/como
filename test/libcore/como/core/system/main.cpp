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

#include "como.core.CSystem.h"
#include "como.core.ISystem.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>
#include <unistd.h>

using namespace como;
using namespace como::core;

static AutoPtr<ISystem> NewSystem()
{
    AutoPtr<ISystem> system;
    ECode ec = CSystem::New(IID_ISystem, (IInterface**)&system);
    EXPECT_EQ(NOERROR, ec);
    return system;
}

/**
 * CSystem is created through the factory the code generator emits for
 * the coclass.
 */
TEST(SystemTest, TestIsRegisteredAsSystem)
{
    AutoPtr<ISystem> system = NewSystem();
    ASSERT_NE(nullptr, system.Get());
}

/**
 * The clock of the system is the time a client measures against: it
 * is the time since the epoch, it never goes backwards, and it moves
 * with the clock of the machine it runs on.
 */
TEST(SystemTest, TestCurrentTimeMillis)
{
    AutoPtr<ISystem> system = NewSystem();
    ASSERT_NE(nullptr, system.Get());

    Long millis = 0;
    EXPECT_EQ(NOERROR, system->GetCurrentTimeMillis(millis));
    EXPECT_GT(millis, 0LL);

    // a time measured after another one is never before it
    sleep(1);
    Long later = 0;
    EXPECT_EQ(NOERROR, system->GetCurrentTimeMillis(later));
    EXPECT_GE(later, millis);
    EXPECT_GE(later - millis, 1000LL);
}

/**
 * The nanosecond clock is a clock of the same kind: it is monotonic,
 * and it is what a client measures a short span of time with.
 */
TEST(SystemTest, TestNanoTime)
{
    AutoPtr<ISystem> system = NewSystem();
    ASSERT_NE(nullptr, system.Get());

    Long first = 0;
    EXPECT_EQ(NOERROR, system->GetNanoTime(first));

    Long second = 0;
    EXPECT_EQ(NOERROR, system->GetNanoTime(second));
    EXPECT_GE(second, first);
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(SystemTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CSystem, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CSystem", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    IInterface* object = nullptr;
    EXPECT_EQ(NOERROR, metaCoclass->CreateObject(IID_ISystem, &object));
    ASSERT_NE(nullptr, object);
    EXPECT_NE(nullptr, ISystem::Probe(object));
    object->Release();
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
