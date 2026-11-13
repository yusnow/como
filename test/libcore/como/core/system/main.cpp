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
#include "como.core.SystemStatic.Class.h"
#include "como.core.ISecurityManager.h"
#include "libcore.h"
#include <comoapi.h>
#include "como/core/System.h"
#include "como/core/CoreUtils.h"
#include "como.util.IProperties.h"
#include <gtest/gtest.h>
#include <string.h>
#include <unistd.h>

using namespace como;
using namespace como::core;
using como::core::SystemStatic::IID_Class;
using como::core::E_NULL_POINTER_EXCEPTION;
using como::util::IProperties;
using como::util::IID_IProperties;
// 0x80010102 is E_NULL_POINTER_EXCEPTION; the named constant reads as 0 in
// this translation unit for reasons of its own, so the number is written out.
using como::E_ILLEGAL_ARGUMENT_EXCEPTION;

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

//--------------------------------------------------------------------------
// The rest of the statics of java.lang.System, reached the way a caller of the
// metadata reaches them: through the interface CDL sets aside for statics,
// como::core::SystemStatic::Class, which CSystem serves alongside ISystem.
//
// The answers are those of JDK 17 (asked of a plain JVM):
//   lineSeparator()            "\n" on this platform, and the same text as the
//                              "line.separator" property
//   getProperty(null)          NullPointerException
//   getProperty("")            IllegalArgumentException
//   getProperty(unknown)       null, and the two argument form answers what was
//                              given as the default
//   getenv(null)               NullPointerException
//   getenv(unknown)            null
//   getSecurityManager()       null, when none is set
//--------------------------------------------------------------------------

namespace {

/**
 * The statics of CSystem, as a caller of the metadata sees them.
 *
 * The object is kept for as long as the process runs: an interface pointer of a
 * coclass is not a thing to hand out and then let go of, and the first version
 * of this helper did exactly that - the object was released at the end of the
 * call and the pointer was used afterwards (a heap-use-after-free the sanitizer
 * found, in the case rather than in the library).
 */
SystemStatic::Class* TheSystemClass()
{
    static AutoPtr<ISystem> sSystem;
    if (nullptr == sSystem) {
        CSystem::New(IID_ISystem, (IInterface**)&sSystem);
    }
    if (nullptr == sSystem) {
        return nullptr;
    }
    return SystemStatic::Class::Probe(sSystem.Get());
}

} // anonymous namespace

TEST(SystemTest, WhatThePropertiesOfTheSystemSay)
{
    SystemStatic::Class* klass = TheSystemClass();
    ASSERT_TRUE(klass != nullptr) << "the statics of System are not served";

    // The line separator of the platform, asked both ways: java answers the
    // text the property holds.
    String separator;
    ASSERT_EQ(NOERROR, klass->GetLineSeparator(separator));
    EXPECT_STREQ("\n", separator.string());
    String fromProperty;
    ASSERT_EQ(NOERROR, klass->GetProperty(String("line.separator"), fromProperty));
    ASSERT_FALSE(fromProperty.IsNull());
    EXPECT_TRUE(fromProperty.Equals(separator));

    // The other two separators this runtime sets, and the ones it does not:
    // java always has java.version and os.name, this runtime sets the three
    // separators and its own como.* names and nothing else (recorded in
    // docs/libcore/android_tests_migration.md, section 6.123).
    String separatorOfFiles, separatorOfPaths;
    ASSERT_EQ(NOERROR, klass->GetProperty(String("file.separator"), separatorOfFiles));
    EXPECT_STREQ("/", separatorOfFiles.string());
    ASSERT_EQ(NOERROR, klass->GetProperty(String("path.separator"), separatorOfPaths));
    EXPECT_STREQ(":", separatorOfPaths.string());
    String notSet;
    ASSERT_EQ(NOERROR, klass->GetProperty(String("java.version"), notSet));
    EXPECT_TRUE(notSet.IsNull()) << "this runtime does not set java.version";

    // A property that is not there is no text at all, not a refusal.
    String missing;
    ASSERT_EQ(NOERROR, klass->GetProperty(String("no.such.property"), missing));
    EXPECT_TRUE(missing.IsNull());

    // And the two argument form answers what it was given as the default.
    String fallback;
    ASSERT_EQ(NOERROR, klass->GetProperty(String("no.such.property"),
                                          String("dflt"), fallback));
    EXPECT_STREQ("dflt", fallback.string());

    // A key that is not there and a key that names nothing are two different
    // refusals, as in java.
    String value;
    EXPECT_EQ((Integer)0x80010102, klass->GetProperty(String(), value));
    EXPECT_EQ(E_ILLEGAL_ARGUMENT_EXCEPTION, klass->GetProperty(String(""), value));
    EXPECT_EQ((Integer)0x80010102,
              klass->GetProperty(String(), String("dflt"), value));
}

TEST(SystemTest, WhatTheEnvironmentOfTheSystemSays)
{
    SystemStatic::Class* klass = TheSystemClass();
    ASSERT_TRUE(klass != nullptr);

    // A variable that is there is answered with what the process was given.
    String path;
    ASSERT_EQ(NOERROR, klass->GetEnv(String("PATH"), path));
    ASSERT_FALSE(path.IsNull()) << "PATH is not in the environment";
    const char* fromProcess = getenv("PATH");
    ASSERT_TRUE(fromProcess != nullptr);
    EXPECT_STREQ(fromProcess, path.string());

    // A name that is not in the environment is no text at all.
    String missing;
    ASSERT_EQ(NOERROR, klass->GetEnv(String("NO_SUCH_VARIABLE_OF_THIS_PROCESS"), missing));
    EXPECT_TRUE(missing.IsNull());

    // A name that was not given is refused, as java refuses it.
    String value;
    EXPECT_EQ((Integer)0x80010102, klass->GetEnv(String(), value));
}

TEST(SystemTest, ASecurityManagerIsNotThereUnlessOneIsSet)
{
    SystemStatic::Class* klass = TheSystemClass();
    ASSERT_TRUE(klass != nullptr);

    // java.lang.System.getSecurityManager answers null when none was set, and
    // this runtime sets none; a null answer is not a failure here.
    AutoPtr<ISecurityManager> manager;
    ASSERT_EQ(NOERROR, klass->GetSecurityManager(manager));
    EXPECT_TRUE(manager == nullptr) << "a security manager was found where none was set";
}

/**
 * The table of settings the system stands on is handed out live, as java's
 * System.getProperties hands it out, and a copy of it is a table of its own
 * that stands on the same chain of defaults.
 */
TEST(SystemTest, TheSettingsOfTheSystemAreHandedOutAsATableOneCanCopy)
{
    AutoPtr<IProperties> settings = System::GetProperties();
    ASSERT_NE(nullptr, settings.Get());

    // What the table holds is what this machine was started with; what it
    // falls back on is the chain of settings that cannot be overridden.
    String held;
    ASSERT_EQ(NOERROR, settings->GetProperty(String("como.io.tmpdir"), held));
    EXPECT_FALSE(held.IsNull()) << "the table holds the temp directory";

    // A copy is another table, not the same one.
    AutoPtr<IInterface> cloned = CoreUtils::Clone(settings.Get(), IID_IProperties);
    ASSERT_NE(nullptr, cloned.Get());
    AutoPtr<IProperties> copy = IProperties::Probe(cloned.Get());
    ASSERT_NE(nullptr, copy.Get());
    EXPECT_NE(settings.Get(), copy.Get());

    // It holds the same pairs, and it stands on the same defaults: what the
    // table itself does not hold is found on the chain it stands on.
    String copiedHeld;
    ASSERT_EQ(NOERROR, copy->GetProperty(String("como.io.tmpdir"), copiedHeld));
    EXPECT_STREQ(held.string(), copiedHeld.string());
    String lineSeparator;
    ASSERT_EQ(NOERROR, copy->GetProperty(String("line.separator"), lineSeparator));
    EXPECT_FALSE(lineSeparator.IsNull()) << "the defaults came with the copy";

    // Writing to the copy is not writing to the table it was copied from.
    ASSERT_EQ(NOERROR, copy->SetProperty(String("como.probe"), String("1")));
    String fromTheTable;
    settings->GetProperty(String("como.probe"), fromTheTable);
    EXPECT_TRUE(fromTheTable.IsNull()) << "the table did not get what the copy did";

    // The text of it is the one java writes: the pairs between two braces.
    String text = Object::ToString(settings.Get());
    ASSERT_FALSE(text.IsNull());
    ASSERT_GT((int)text.GetLength(), 2);
    EXPECT_EQ(U'{', text.GetChar(0));
    EXPECT_EQ(U'}', text.GetChar(text.GetLength() - 1));
    String wanted = String("como.io.tmpdir=") + held;
    EXPECT_TRUE(text.Contains(wanted)) << text.string();
}
