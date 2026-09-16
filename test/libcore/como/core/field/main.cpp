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

#include "como.core.CCharacter.h"
#include "como.core.CClass.h"
#include "como.core.CField.h"
#include "como.core.CInteger.h"
#include "como.core.IClass.h"
#include "como.core.IInteger.h"
#include "como.core.IField.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;

/**
 * The class of a coclass and the constants of the interface it
 * exposes, which a test can ask the metadata of the component for.
 */
struct Constants {
    AutoPtr<IMetaCoclass> mMetaCoclass;
    AutoPtr<IClass> mClass;
    Array<IMetaConstant*> mConstants;
};

/**
 * A constant is declared by an interface, not by the coclass that
 * implements it: the test takes the constants of IInteger, which is
 * the interface CInteger exposes.
 */
static Constants ConstantsOfIInteger()
{
    Constants constants;

    AutoPtr<IMetaCoclass> metaCoclass;
    if (FAILED(CoGetCoclassMetadata(CID_CInteger, nullptr, metaCoclass)) ||
            nullptr == metaCoclass.Get()) {
        ADD_FAILURE() << "the metadata of CInteger is not available";
        return constants;
    }

    AutoPtr<IMetaInterface> metaInterface;
    if (FAILED(metaCoclass->GetInterface(IID_IInteger, metaInterface)) ||
            nullptr == metaInterface.Get()) {
        ADD_FAILURE() << "the metadata of IInteger is not available";
        return constants;
    }

    Integer number = 0;
    if (FAILED(metaInterface->GetConstantNumber(number)) || 0 >= number) {
        ADD_FAILURE() << "IInteger has no constant in it";
        return constants;
    }

    AutoPtr<IClass> klass;
    if (FAILED(CClass::New(metaCoclass, IID_IClass, (IInterface**)&klass)) ||
            nullptr == klass.Get()) {
        ADD_FAILURE() << "the class of CInteger could not be built";
        return constants;
    }

    Array<IMetaConstant*> consts(number);
    if (FAILED(metaInterface->GetAllConstants(consts)) ||
            nullptr == consts[0]) {
        ADD_FAILURE() << "the constants of IInteger are not available";
        return constants;
    }

    constants.mMetaCoclass = metaCoclass;
    constants.mClass = klass;
    constants.mConstants = consts;
    return constants;
}

/**
 * CField is created through the factory the code generator emits for
 * the coclass: it is the reflection of a constant of a coclass, and it
 * answers for the class that declares it.
 */
TEST(FieldTest, TestIsRegisteredAsField)
{
    Constants constants = ConstantsOfIInteger();
    ASSERT_NE(nullptr, constants.mMetaCoclass.Get());
    ASSERT_NE(nullptr, constants.mClass.Get());
    ASSERT_GT(constants.mConstants.GetLength(), 0);

    AutoPtr<IField> field;
    EXPECT_EQ(NOERROR, CField::New(constants.mConstants[0], constants.mClass,
            IID_IField, (IInterface**)&field));
    ASSERT_NE(nullptr, field.Get());

    // the metadata it was built out of is the metadata it answers for
    AutoPtr<IMetaConstant> metadata;
    EXPECT_EQ(NOERROR, field->GetMetadata(metadata));
    EXPECT_EQ(constants.mConstants[0], metadata.Get());
}

/**
 * Every constant of a coclass can be reflected: what the metadata
 * answers for is what the field answers for.
 */
TEST(FieldTest, TestEveryConstantOfACoclass)
{
    Constants constants = ConstantsOfIInteger();
    ASSERT_NE(nullptr, constants.mMetaCoclass.Get());
    ASSERT_NE(nullptr, constants.mClass.Get());

    Integer number = constants.mConstants.GetLength();
    ASSERT_GT(number, 0);

    for (Integer i = 0; i < number; i++) {
        AutoPtr<IField> field;
        ASSERT_EQ(NOERROR, CField::New(constants.mConstants[i],
                constants.mClass, IID_IField, (IInterface**)&field))
                << "constant: " << i;
        ASSERT_NE(nullptr, field.Get()) << "constant: " << i;

        AutoPtr<IMetaConstant> metadata;
        EXPECT_EQ(NOERROR, field->GetMetadata(metadata)) << "constant: " << i;
        EXPECT_EQ(constants.mConstants[i], metadata.Get())
                << "constant: " << i;

        String name;
        EXPECT_EQ(NOERROR, metadata->GetName(name)) << "constant: " << i;
        EXPECT_TRUE(name.GetLength() > 0) << "constant: " << i;
    }
}

/**
 * A constant is a value, and the field answers for both the value and
 * the type of it.
 */
TEST(FieldTest, TestValueOfAConstant)
{
    Constants constants = ConstantsOfIInteger();
    ASSERT_NE(nullptr, constants.mMetaCoclass.Get());
    ASSERT_NE(nullptr, constants.mClass.Get());
    ASSERT_GT(constants.mConstants.GetLength(), 0);

    AutoPtr<IField> field;
    ASSERT_EQ(NOERROR, CField::New(constants.mConstants[0], constants.mClass,
            IID_IField, (IInterface**)&field));
    ASSERT_NE(nullptr, field.Get());

    AutoPtr<IMetaValue> value;
    EXPECT_EQ(NOERROR, field->GetValue(value));
    EXPECT_NE(nullptr, value.Get());

    AutoPtr<IClass> type;
    EXPECT_EQ(NOERROR, field->GetType(type));
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(FieldTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CField, nullptr, metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CField", name.string());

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
        if (strcmp(interfaceName.string(), "IField") == 0) {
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
