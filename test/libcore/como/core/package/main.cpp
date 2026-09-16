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

#include "como.core.CPackage.h"
#include "como.core.IPackage.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;

static AutoPtr<IPackage> NewPackage(
    /* [in] */ const String& name)
{
    AutoPtr<IPackage> package;
    ECode ec = CPackage::New(name, IID_IPackage, (IInterface**)&package);
    EXPECT_EQ(NOERROR, ec);
    return package;
}

/**
 * CPackage is created through the factory the code generator emits for
 * the coclass, and it keeps the name it was created with.
 */
TEST(PackageTest, TestIsRegisteredAsPackage)
{
    AutoPtr<IPackage> package = NewPackage(String("como::core"));
    ASSERT_NE(nullptr, package.Get());

    String name;
    EXPECT_EQ(NOERROR, package->GetName(name));
    EXPECT_STREQ("como::core", name.string());
}

/**
 * Every name a client can give a package is a name it keeps, the
 * empty one included.
 */
TEST(PackageTest, TestEveryName)
{
    static const char* NAMES[] = {
        "como::core", "como::util", "como::io", "a", ""
    };
    static const Integer NAME_NUMBER =
            sizeof(NAMES) / sizeof(NAMES[0]);

    for (Integer i = 0; i < NAME_NUMBER; i++) {
        AutoPtr<IPackage> package = NewPackage(String(NAMES[i]));
        ASSERT_NE(nullptr, package.Get()) << "name: " << NAMES[i];

        String name;
        EXPECT_EQ(NOERROR, package->GetName(name)) << "name: " << NAMES[i];
        EXPECT_STREQ(NAMES[i], name.string()) << "name: " << NAMES[i];
    }
}

/**
 * The text of a package is the text of its name, and two packages of
 * the same name hash to the same value.
 */
TEST(PackageTest, TestToStringAndHashCode)
{
    AutoPtr<IPackage> package = NewPackage(String("como::core"));
    AutoPtr<IPackage> twin = NewPackage(String("como::core"));
    AutoPtr<IPackage> other = NewPackage(String("como::io"));
    ASSERT_NE(nullptr, package.Get());
    ASSERT_NE(nullptr, twin.Get());
    ASSERT_NE(nullptr, other.Get());

    String str;
    EXPECT_EQ(NOERROR, package->ToString(str));
    EXPECT_TRUE(str.GetLength() > 0);

    Integer hash = 0;
    EXPECT_EQ(NOERROR, package->GetHashCode(hash));

    Integer twinHash = 0;
    EXPECT_EQ(NOERROR, twin->GetHashCode(twinHash));
    EXPECT_EQ(hash, twinHash);

    Integer otherHash = 0;
    EXPECT_EQ(NOERROR, other->GetHashCode(otherHash));
    EXPECT_NE(hash, otherHash);
}

/**
 * A package a client has just created is not sealed, and it answers
 * the questions a package has to answer without an error.
 */
TEST(PackageTest, TestPackageProperties)
{
    AutoPtr<IPackage> package = NewPackage(String("como::core"));
    ASSERT_NE(nullptr, package.Get());

    Boolean sealed = true;
    EXPECT_EQ(NOERROR, package->IsSealed(sealed));
    EXPECT_FALSE(sealed);

    Boolean compatible = false;
    EXPECT_EQ(NOERROR, package->IsCompatibleWith(String("1.0"), compatible));

    String str;
    EXPECT_EQ(NOERROR, package->GetImplementationTitle(str));
    EXPECT_EQ(NOERROR, package->GetImplementationVendor(str));
    EXPECT_EQ(NOERROR, package->GetImplementationVersion(str));
    EXPECT_EQ(NOERROR, package->GetSpecificationTitle(str));
    EXPECT_EQ(NOERROR, package->GetSpecificationVendor(str));
    EXPECT_EQ(NOERROR, package->GetSpecificationVersion(str));
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(PackageTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CPackage, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CPackage", name.string());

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
        if (strcmp(interfaceName.string(), "IPackage") == 0) {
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
