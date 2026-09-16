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

#include "como.core.CThreadGroup.h"
#include "como.core.IThread.h"
#include "como.core.IThreadGroup.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;

static AutoPtr<IThreadGroup> NewThreadGroup(
    /* [in] */ const String& name)
{
    AutoPtr<IThreadGroup> group;
    ECode ec = CThreadGroup::New(name, IID_IThreadGroup, (IInterface**)&group);
    EXPECT_EQ(NOERROR, ec);
    return group;
}

/**
 * CThreadGroup is created through the factory the code generator emits
 * for the coclass, and it keeps the name it was created with.
 */
TEST(ThreadGroupTest, TestIsRegisteredAsThreadGroup)
{
    AutoPtr<IThreadGroup> group = NewThreadGroup(String("como-group"));
    ASSERT_NE(nullptr, group.Get());

    String name;
    EXPECT_EQ(NOERROR, group->GetName(name));
    EXPECT_STREQ("como-group", name.string());
}

/**
 * A group nobody has put a thread in is empty, and it is not a daemon
 * and not destroyed.
 */
TEST(ThreadGroupTest, TestAnEmptyGroup)
{
    AutoPtr<IThreadGroup> group = NewThreadGroup(String("como-group"));
    ASSERT_NE(nullptr, group.Get());

    Integer count = -1;
    EXPECT_EQ(NOERROR, group->ActiveCount(count));
    EXPECT_EQ(0, count);

    EXPECT_EQ(NOERROR, group->ActiveGroupCount(count));
    EXPECT_EQ(0, count);

    Boolean flag = true;
    EXPECT_EQ(NOERROR, group->IsDaemon(flag));
    EXPECT_FALSE(flag);

    EXPECT_EQ(NOERROR, group->IsDestroyed(flag));
    EXPECT_FALSE(flag);
}

/**
 * The daemon flag and the maximum priority are properties of the
 * group: what a client sets it can read back, and the priority is
 * never above the one of the parent.
 */
TEST(ThreadGroupTest, TestDaemonAndMaxPriority)
{
    AutoPtr<IThreadGroup> group = NewThreadGroup(String("como-group"));
    ASSERT_NE(nullptr, group.Get());

    EXPECT_EQ(NOERROR, group->SetDaemon(true));
    Boolean daemon = false;
    EXPECT_EQ(NOERROR, group->IsDaemon(daemon));
    EXPECT_TRUE(daemon);

    EXPECT_EQ(NOERROR, group->SetDaemon(false));
    EXPECT_EQ(NOERROR, group->IsDaemon(daemon));
    EXPECT_FALSE(daemon);

    Integer priority = 0;
    EXPECT_EQ(NOERROR, group->GetMaxPriority(priority));
    EXPECT_GE(priority, IThread::MIN_PRIORITY);
    EXPECT_LE(priority, IThread::MAX_PRIORITY);

    EXPECT_EQ(NOERROR, group->SetMaxPriority(IThread::MIN_PRIORITY));
    EXPECT_EQ(NOERROR, group->GetMaxPriority(priority));
    EXPECT_EQ(IThread::MIN_PRIORITY, priority);
}

/**
 * A group inside of another one is a child of it: it is the parent
 * that answers for it.
 */
TEST(ThreadGroupTest, TestParentOfAChildGroup)
{
    AutoPtr<IThreadGroup> parent = NewThreadGroup(String("parent"));
    ASSERT_NE(nullptr, parent.Get());

    AutoPtr<IThreadGroup> child;
    EXPECT_EQ(NOERROR, CThreadGroup::New(parent, String("child"),
            IID_IThreadGroup, (IInterface**)&child));
    ASSERT_NE(nullptr, child.Get());

    String name;
    EXPECT_EQ(NOERROR, child->GetName(name));
    EXPECT_STREQ("child", name.string());

    AutoPtr<IThreadGroup> parentOfChild;
    EXPECT_EQ(NOERROR, child->GetParent(parentOfChild));
    ASSERT_NE(nullptr, parentOfChild.Get());
    EXPECT_EQ(parent.Get(), parentOfChild.Get());

    Boolean result = false;
    EXPECT_EQ(NOERROR, parent->ParentOf(child, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, child->ParentOf(parent, result));
    EXPECT_FALSE(result);

    // the child is a group of its parent, the parent is not a group of
    // its own
    Integer count = -1;
    EXPECT_EQ(NOERROR, parent->ActiveGroupCount(count));
    EXPECT_GE(count, 1);

    EXPECT_EQ(NOERROR, child->ActiveGroupCount(count));
    EXPECT_EQ(0, count);
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(ThreadGroupTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CThreadGroup, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CThreadGroup", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    EXPECT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    Boolean found = false;
    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        if (strcmp(interfaceName.string(), "IThreadGroup") == 0) {
            found = true;
        }
    }
    EXPECT_TRUE(found);
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
