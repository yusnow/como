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

#include "como/core/Thread.h"
#include "como.core.CThreadGroup.h"
#include "como.core.IThread.h"
#include "como.core.IThreadGroup.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;

/**
 * A thread that stays alive long enough to be found in its group, and that
 * goes away when the test joins it. What it does is nothing but wait, which
 * is all the group is asked about.
 */
class WaitingThread
    : public Thread
{
public:
    ECode Run() override
    {
        Thread::Sleep(600);
        return NOERROR;
    }
};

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

/**
 * A group is not destroyed while a group below it still has a thread: the
 * refusal of the group below is what the caller is told, the group is left
 * marked destroyed, the group below is left as it was, and the group stays
 * listed in the group it was made in.
 *
 * Java answers IllegalThreadStateException here and leaves exactly that
 * state behind: the parent has already been marked destroyed before the
 * groups below it are asked, so the one that refuses is not reached, and
 * the take-it-out-of-the-parent step after that loop never runs. What this
 * pinned down is that the answer was being dropped: the group answered
 * NOERROR, was taken out of its parent anyway, and the caller had no way
 * of knowing that the group below it and its thread were still there.
 */
TEST(ThreadGroupTest, TestAGroupWhoseChildStillHasAThreadIsNotDestroyed)
{
    AutoPtr<IThreadGroup> parent = NewThreadGroup(String("parent"));
    ASSERT_NE(nullptr, parent.Get());

    AutoPtr<IThreadGroup> group;
    ASSERT_EQ(NOERROR, CThreadGroup::New(parent, String("group"),
            IID_IThreadGroup, (IInterface**)&group));
    ASSERT_NE(nullptr, group.Get());

    AutoPtr<IThreadGroup> child;
    ASSERT_EQ(NOERROR, CThreadGroup::New(group, String("child"),
            IID_IThreadGroup, (IInterface**)&child));
    ASSERT_NE(nullptr, child.Get());

    AutoPtr<WaitingThread> thread = new WaitingThread();
    ASSERT_EQ(NOERROR, thread->Constructor(child, String("waiting"),
            IThread::NORM_PRIORITY, false));
    ASSERT_EQ(NOERROR, thread->Start());

    Integer count = 0;
    ASSERT_EQ(NOERROR, child->ActiveCount(count));
    ASSERT_EQ(1, count);

    EXPECT_EQ(E_ILLEGAL_THREAD_STATE_EXCEPTION, group->Destroy());

    Boolean destroyed = false;
    EXPECT_EQ(NOERROR, group->IsDestroyed(destroyed));
    EXPECT_TRUE(destroyed);

    EXPECT_EQ(NOERROR, child->IsDestroyed(destroyed));
    EXPECT_FALSE(destroyed);

    EXPECT_EQ(NOERROR, child->ActiveCount(count));
    EXPECT_EQ(1, count);

    // The group below is still a group of the one it was made in: what was
    // taken out of the parent is what never happened, so the parent still
    // counts it.
    EXPECT_EQ(NOERROR, parent->ActiveGroupCount(count));
    EXPECT_EQ(1, count);

    /**
     * What asking the parent for its groups answers is nothing, and that is
     * what the Android source says too: the walk hands the count it has to
     * each group below it and takes back what that one answers, and a group
     * that is destroyed answers nothing - so the one group the parent found
     * is counted back to zero by the group that refused to go. The desktop
     * JDK of this machine answers one here instead, so this is a place where
     * the two javas differ; what is followed is the one this library is the
     * counterpart of.
     */
    Array<IThreadGroup*> listed(4);
    Integer listedNumber = -1;
    EXPECT_EQ(NOERROR, parent->Enumerate(listed, listedNumber));
    EXPECT_EQ(0, listedNumber);

    thread->Interrupt();
    thread->Join();
}

/**
 * A group with nothing left in it is destroyed quietly, and it is then no
 * longer a group of the group it was made in.
 */
TEST(ThreadGroupTest, TestAGroupWithNothingLeftIsDestroyedQuietly)
{
    AutoPtr<IThreadGroup> parent = NewThreadGroup(String("parent"));
    ASSERT_NE(nullptr, parent.Get());

    AutoPtr<IThreadGroup> group;
    ASSERT_EQ(NOERROR, CThreadGroup::New(parent, String("group"),
            IID_IThreadGroup, (IInterface**)&group));
    ASSERT_NE(nullptr, group.Get());

    Integer before = 0;
    EXPECT_EQ(NOERROR, parent->ActiveGroupCount(before));
    EXPECT_EQ(1, before);

    EXPECT_EQ(NOERROR, group->Destroy());

    Boolean destroyed = false;
    EXPECT_EQ(NOERROR, group->IsDestroyed(destroyed));
    EXPECT_TRUE(destroyed);

    Integer after = -1;
    EXPECT_EQ(NOERROR, parent->ActiveGroupCount(after));
    EXPECT_EQ(0, after);

    // and asking it to go a second time is refused, as it is in Java
    EXPECT_EQ(E_ILLEGAL_THREAD_STATE_EXCEPTION, group->Destroy());
}

/**
 * The highest priority a group allows is clamped into the range of a
 * thread and lowered to what its parent allows, and a change below is
 * passed down: this is the Android reading of the Java method, which
 * clamps instead of returning as the desktop one does.
 */
TEST(ThreadGroupTest, TestTheHighestPriorityIsClampedAndPassedDown)
{
    AutoPtr<IThreadGroup> group = NewThreadGroup(String("group"));
    ASSERT_NE(nullptr, group.Get());

    AutoPtr<IThreadGroup> child;
    ASSERT_EQ(NOERROR, CThreadGroup::New(group, String("child"),
            IID_IThreadGroup, (IInterface**)&child));
    ASSERT_NE(nullptr, child.Get());

    Integer priority = 0;
    EXPECT_EQ(NOERROR, group->SetMaxPriority(3));
    EXPECT_EQ(NOERROR, group->GetMaxPriority(priority));
    EXPECT_EQ(3, priority);

    // the group below was made before that, and follows the one above it
    EXPECT_EQ(NOERROR, child->GetMaxPriority(priority));
    EXPECT_EQ(3, priority);

    AutoPtr<IThreadGroup> grandchild;
    ASSERT_EQ(NOERROR, CThreadGroup::New(child, String("grandchild"),
            IID_IThreadGroup, (IInterface**)&grandchild));
    EXPECT_EQ(NOERROR, grandchild->GetMaxPriority(priority));
    EXPECT_EQ(3, priority);

    // below the lowest is clamped to it, not ignored, and passed down
    EXPECT_EQ(NOERROR, group->SetMaxPriority(0));
    EXPECT_EQ(NOERROR, group->GetMaxPriority(priority));
    EXPECT_EQ(IThread::MIN_PRIORITY, priority);
    EXPECT_EQ(NOERROR, child->GetMaxPriority(priority));
    EXPECT_EQ(IThread::MIN_PRIORITY, priority);
    EXPECT_EQ(NOERROR, grandchild->GetMaxPriority(priority));
    EXPECT_EQ(IThread::MIN_PRIORITY, priority);

    // a group below is never allowed more than the one above it
    EXPECT_EQ(NOERROR, child->SetMaxPriority(IThread::MAX_PRIORITY));
    EXPECT_EQ(NOERROR, child->GetMaxPriority(priority));
    EXPECT_EQ(IThread::MIN_PRIORITY, priority);
}

/**
 * A group is made in a group, and it is told so: the group it is made in is
 * the one it answers as its parent, the one that is asked whether it may be
 * added, and the one whose daemon flag and highest priority it inherits at
 * that moment.
 */
TEST(ThreadGroupTest, TestWhatAGroupInheritsIsTakenAtBirth)
{
    AutoPtr<IThreadGroup> parent = NewThreadGroup(String("parent"));
    ASSERT_NE(nullptr, parent.Get());

    EXPECT_EQ(NOERROR, parent->SetDaemon(true));
    EXPECT_EQ(NOERROR, parent->SetMaxPriority(4));

    AutoPtr<IThreadGroup> child;
    ASSERT_EQ(NOERROR, CThreadGroup::New(parent, String("child"),
            IID_IThreadGroup, (IInterface**)&child));

    Boolean daemon = false;
    EXPECT_EQ(NOERROR, child->IsDaemon(daemon));
    EXPECT_TRUE(daemon);

    Integer priority = 0;
    EXPECT_EQ(NOERROR, child->GetMaxPriority(priority));
    EXPECT_EQ(4, priority);

    // what the parent becomes afterwards is not what the child is
    EXPECT_EQ(NOERROR, parent->SetDaemon(false));
    EXPECT_EQ(NOERROR, child->IsDaemon(daemon));
    EXPECT_TRUE(daemon);

    // and a group is not made in nothing
    AutoPtr<IThreadGroup> orphan;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CThreadGroup::New((IThreadGroup*)nullptr,
            String("orphan"), IID_IThreadGroup, (IInterface**)&orphan));
}

/**
 * A group is asked for its groups above it, not for its threads: the walk
 * goes up the parents, so a group is a parent of itself, of the groups made
 * in it, and of the groups made in those, and never of the group it was
 * made in.
 */
TEST(ThreadGroupTest, TestWhichGroupsAreAboveWhich)
{
    AutoPtr<IThreadGroup> group = NewThreadGroup(String("group"));
    AutoPtr<IThreadGroup> child;
    CThreadGroup::New(group, String("child"), IID_IThreadGroup, (IInterface**)&child);
    AutoPtr<IThreadGroup> grandchild;
    CThreadGroup::New(child, String("grandchild"), IID_IThreadGroup, (IInterface**)&grandchild);
    ASSERT_NE(nullptr, grandchild.Get());

    Boolean result = false;
    EXPECT_EQ(NOERROR, group->ParentOf(group, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, group->ParentOf(grandchild, result));
    EXPECT_TRUE(result);
    EXPECT_EQ(NOERROR, grandchild->ParentOf(group, result));
    EXPECT_FALSE(result);

    AutoPtr<IThreadGroup> parent;
    EXPECT_EQ(NOERROR, grandchild->GetParent(parent));
    ASSERT_NE(nullptr, parent.Get());
    EXPECT_EQ(child.Get(), parent.Get());

    AutoPtr<IThreadGroup> parentOfChild;
    EXPECT_EQ(NOERROR, child->GetParent(parentOfChild));
    EXPECT_EQ(group.Get(), parentOfChild.Get());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
