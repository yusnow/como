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
#include "como.core.IMember.h"
#include "como.core.IModifier.h"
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


/**
 * What every constant of every interface says about itself: a constant of a CDL
 * interface is public, static and final, it is no synthetic one, it has a type
 * and a value, and the two agree on what it is.
 */
TEST(FieldTest, TestWhatEveryConstantOfTheComponentSaysAboutItself)
{
    AutoPtr<IMetaComponent> component;
    ASSERT_EQ(NOERROR, CoGetComponentMetadataWithPath(
            String("libcore.so"), nullptr, component));
    ASSERT_TRUE(component != nullptr);

    Integer interfaceNumber = 0;
    ASSERT_EQ(NOERROR, component->GetInterfaceNumber(interfaceNumber));
    ASSERT_GT(interfaceNumber, 0);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    ASSERT_EQ(NOERROR, component->GetAllInterfaces(interfaces));

    Integer asked = 0;

    for (Integer i = 0; i < interfaceNumber; i++) {
        if (interfaces[i] == nullptr) {
            continue;
        }

        AutoPtr<IClass> klass;
        if (FAILED(CClass::New(interfaces[i], IID_IClass, (IInterface**)&klass)) ||
                klass == nullptr) {
            continue;
        }

        Array<IField*>* held = nullptr;
        if (FAILED(klass->GetFields(&held))) {
            continue;
        }
        Array<IField*> fields;
        if (held != nullptr) {
            fields = *held;
            delete held;
        }

        for (Integer j = 0; j < fields.GetLength(); j++) {
            AutoPtr<IMember> member = IMember::Probe(fields[j]);
            ASSERT_TRUE(member != nullptr) << "a field is a member";

            String name;
            ASSERT_EQ(NOERROR, member->GetName(name));
            EXPECT_FALSE(name.IsEmpty());

            Integer modifiers = 0;
            EXPECT_EQ(NOERROR, member->GetModifiers(modifiers));
            EXPECT_EQ(IModifier::PUBLIC | IModifier::STATIC | IModifier::FINAL, modifiers)
                    << name.string() << " is a constant of an interface";

            Boolean flag = true;
            EXPECT_EQ(NOERROR, member->IsSynthetic(flag));
            EXPECT_FALSE(flag) << name.string() << " is no synthetic one";

            AutoPtr<IClass> type;
            EXPECT_EQ(NOERROR, fields[j]->GetType(type));
            EXPECT_TRUE(type != nullptr) << name.string() << " has a type";

            AutoPtr<IMetaValue> value;
            EXPECT_EQ(NOERROR, fields[j]->GetValue(value));
            EXPECT_TRUE(value != nullptr) << name.string() << " has a value";

            AutoPtr<IClass> declaring;
            EXPECT_EQ(NOERROR, member->GetDeclaringClass(declaring));
            EXPECT_TRUE(declaring != nullptr);

            AutoPtr<IMetaConstant> metaConstant;
            EXPECT_EQ(NOERROR, fields[j]->GetMetadata(metaConstant));
            ASSERT_TRUE(metaConstant != nullptr);
            String sameName;
            EXPECT_EQ(NOERROR, metaConstant->GetName(sameName));
            EXPECT_TRUE(sameName.Equals(name));

            asked++;
        }
    }

    EXPECT_GT(asked, 100) << "the constants of the component are asked one by one";
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
