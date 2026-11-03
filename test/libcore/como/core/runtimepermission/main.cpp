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

#include "como.core.CRuntimePermission.h"
#include "como.security.IPermission.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;
using namespace como::security;

/**
 * CRuntimePermission is created through the factory the code generator
 * emits for the coclass: a permission is a name, and a client can ask
 * for one with and without the actions it allows.
 */
TEST(RuntimePermissionTest, TestIsRegisteredAsRuntimePermission)
{
    AutoPtr<IInterface> permission;
    EXPECT_EQ(NOERROR, CRuntimePermission::New(String("accessClassInPackage.como.core"),
            IID_IInterface, (IInterface**)&permission));
    ASSERT_NE(nullptr, permission.Get());

    AutoPtr<IInterface> withActions;
    EXPECT_EQ(NOERROR, CRuntimePermission::New(String("createClassLoader"),
            String("read,write"), IID_IInterface, (IInterface**)&withActions));
    ASSERT_NE(nullptr, withActions.Get());
}

/**
 * Every name and every set of actions a client can ask for is a
 * permission of its own, the empty ones included.
 */
TEST(RuntimePermissionTest, TestEveryName)
{
    static const char* NAMES[] = {
        "accessClassInPackage.como.core", "createClassLoader", "getClassLoader",
        "setSecurityManager", "a", ""
    };
    static const Integer NAME_NUMBER =
            sizeof(NAMES) / sizeof(NAMES[0]);

    for (Integer i = 0; i < NAME_NUMBER; i++) {
        AutoPtr<IInterface> permission;
        EXPECT_EQ(NOERROR, CRuntimePermission::New(String(NAMES[i]),
                IID_IInterface, (IInterface**)&permission))
                << "name: " << NAMES[i];
        ASSERT_NE(nullptr, permission.Get()) << "name: " << NAMES[i];
    }

    for (Integer i = 0; i < NAME_NUMBER; i++) {
        AutoPtr<IInterface> permission;
        EXPECT_EQ(NOERROR, CRuntimePermission::New(String(NAMES[i]),
                String("read"), IID_IInterface, (IInterface**)&permission))
                << "name: " << NAMES[i];
        ASSERT_NE(nullptr, permission.Get()) << "name: " << NAMES[i];
    }
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(RuntimePermissionTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CRuntimePermission, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CRuntimePermission", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    EXPECT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        EXPECT_TRUE(interfaceName.GetLength() > 0);
    }
}

/**
 * A permission is its name: the one asked for at the construction is the
 * one answered by GetName(), the empty name included - java's Permission
 * refuses only a name that is not there at all.
 */
TEST(RuntimePermissionTest, TestTheNameAskedForIsTheNameAnswered)
{
    static const char* NAMES[] = {
        "accessClassInPackage.como.core", "createClassLoader", "a", ""
    };
    static const Integer NAME_NUMBER =
            sizeof(NAMES) / sizeof(NAMES[0]);

    for (Integer i = 0; i < NAME_NUMBER; i++) {
        AutoPtr<IInterface> permission;
        EXPECT_EQ(NOERROR, CRuntimePermission::New(String(NAMES[i]),
                IID_IInterface, (IInterface**)&permission))
                << "name: " << NAMES[i];
        ASSERT_NE(nullptr, permission.Get()) << "name: " << NAMES[i];

        String name;
        EXPECT_EQ(NOERROR, IPermission::Probe(permission)->GetName(name))
                << "name: " << NAMES[i];
        EXPECT_FALSE(name.IsNull()) << "name: " << NAMES[i];
        EXPECT_STREQ(NAMES[i], name.string()) << "name: " << NAMES[i];

        AutoPtr<IInterface> withActions;
        EXPECT_EQ(NOERROR, CRuntimePermission::New(String(NAMES[i]),
                String("read"), IID_IInterface, (IInterface**)&withActions))
                << "name: " << NAMES[i];
        ASSERT_NE(nullptr, withActions.Get()) << "name: " << NAMES[i];

        EXPECT_EQ(NOERROR, IPermission::Probe(withActions)->GetName(name))
                << "name: " << NAMES[i];
        EXPECT_STREQ(NAMES[i], name.string()) << "name: " << NAMES[i];
    }
}

/**
 * No name at all is not a name: java's Permission and BasicPermission
 * answer a NullPointerException for it, at the construction.
 */
TEST(RuntimePermissionTest, TestNoNameIsRefused)
{
    AutoPtr<IInterface> permission;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CRuntimePermission::New(String(),
            IID_IInterface, (IInterface**)&permission));
    EXPECT_EQ(nullptr, permission.Get());

    AutoPtr<IInterface> withActions;
    EXPECT_EQ(E_NULL_POINTER_EXCEPTION, CRuntimePermission::New(String(),
            String("read"), IID_IInterface, (IInterface**)&withActions));
    EXPECT_EQ(nullptr, withActions.Get());
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
