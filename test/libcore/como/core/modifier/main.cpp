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

#include "como.core.CModifier.h"
#include "como.core.IModifier.h"
#include "libcore.h"
#include <comoapi.h>
#include <gtest/gtest.h>

using namespace como;
using namespace como::core;

typedef ECode (IModifier::*Predicate)(Integer, Boolean&);

struct ModifierCase {
    const char* mName;
    Predicate mPredicate;
    Integer mFlag;
};

static const ModifierCase CASES[] = {
    { "PUBLIC", &IModifier::IsPublic, IModifier::PUBLIC },
    { "PRIVATE", &IModifier::IsPrivate, IModifier::PRIVATE },
    { "PROTECTED", &IModifier::IsProtected, IModifier::PROTECTED },
    { "STATIC", &IModifier::IsStatic, IModifier::STATIC },
    { "FINAL", &IModifier::IsFinal, IModifier::FINAL },
    { "SYNCHRONIZED", &IModifier::IsSynchronized, IModifier::SYNCHRONIZED },
    { "VOLATILE", &IModifier::IsVolatile, IModifier::VOLATILE },
    { "TRANSIENT", &IModifier::IsTransient, IModifier::TRANSIENT },
    { "NATIVE", &IModifier::IsNative, IModifier::NATIVE },
    { "INTERFACE", &IModifier::IsInterface, IModifier::INTERFACE },
    { "ABSTRACT", &IModifier::IsAbstract, IModifier::ABSTRACT },
    { "STRICT", &IModifier::IsStrict, IModifier::STRICT },
    { "SYNTHETIC", &IModifier::IsSynthetic, IModifier::SYNTHETIC },
    { "ANNOTATION", &IModifier::IsAnnotation, IModifier::ANNOTATION },
    { "ENUM", &IModifier::IsEnum, IModifier::ENUM },
};

static const Integer CASE_NUMBER =
        sizeof(CASES) / sizeof(CASES[0]);

/**
 * CModifier is created through the factory the code generator emits
 * for the coclass.
 */
TEST(ModifierTest, TestIsRegisteredAsModifier)
{
    AutoPtr<IModifier> modifier;
    EXPECT_EQ(NOERROR, CModifier::New(IID_IModifier,
            (IInterface**)&modifier));
    ASSERT_NE(nullptr, modifier.Get());
}

/**
 * Every modifier has a predicate of its own: it answers with true for
 * the flag it is the predicate of, and with false for every other one.
 */
TEST(ModifierTest, TestEveryPredicate)
{
    AutoPtr<IModifier> modifier;
    ASSERT_EQ(NOERROR, CModifier::New(IID_IModifier,
            (IInterface**)&modifier));
    ASSERT_NE(nullptr, modifier.Get());

    for (Integer i = 0; i < CASE_NUMBER; i++) {
        Boolean result = false;
        EXPECT_EQ(NOERROR, (modifier.Get()->*CASES[i].mPredicate)(
                CASES[i].mFlag, result)) << "modifier: " << CASES[i].mName;
        EXPECT_TRUE(result) << "modifier: " << CASES[i].mName;

        // the flag of one modifier is not the flag of another
        for (Integer j = 0; j < CASE_NUMBER; j++) {
            if (j == i) {
                continue;
            }
            Boolean other = true;
            EXPECT_EQ(NOERROR, (modifier.Get()->*CASES[j].mPredicate)(
                    CASES[i].mFlag, other)) << "modifier: " << CASES[i].mName
                    << ", asked: " << CASES[j].mName;
            EXPECT_FALSE(other) << "modifier: " << CASES[i].mName
                    << ", asked: " << CASES[j].mName;
        }
    }
}

/**
 * A set of modifiers is the sum of its flags: every predicate answers
 * with true for the flags that are in it.
 */
TEST(ModifierTest, TestASetOfModifiers)
{
    AutoPtr<IModifier> modifier;
    ASSERT_EQ(NOERROR, CModifier::New(IID_IModifier,
            (IInterface**)&modifier));
    ASSERT_NE(nullptr, modifier.Get());

    Integer modifiers = IModifier::PUBLIC | IModifier::STATIC |
            IModifier::FINAL;

    Boolean result = false;
    EXPECT_EQ(NOERROR, modifier->IsPublic(modifiers, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, modifier->IsStatic(modifiers, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, modifier->IsFinal(modifiers, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, modifier->IsPrivate(modifiers, result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, modifier->IsAbstract(modifiers, result));
    EXPECT_FALSE(result);

    // no modifier at all is not any of them
    EXPECT_EQ(NOERROR, modifier->IsPublic(0, result));
    EXPECT_FALSE(result);
}

/**
 * The text of a set of modifiers is the text of the flags that are in
 * it.
 */
TEST(ModifierTest, TestToString)
{
    AutoPtr<IModifier> modifier;
    ASSERT_EQ(NOERROR, CModifier::New(IID_IModifier,
            (IInterface**)&modifier));
    ASSERT_NE(nullptr, modifier.Get());

    String str;
    EXPECT_EQ(NOERROR, modifier->ToString(IModifier::PUBLIC, str));
    EXPECT_TRUE(str.GetLength() > 0);

    String combined;
    EXPECT_EQ(NOERROR, modifier->ToString(
            IModifier::PUBLIC | IModifier::STATIC, combined));
    EXPECT_TRUE(combined.GetLength() > 0);
    EXPECT_NE(str, combined);
}

/**
 * The metadata of the component must be able to describe the coclass:
 * it is what the FFI, the ArkTS bridge and the RPC resolve a method
 * against.
 */
TEST(ModifierTest, TestMetadataDescribesTheCoclass)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    EXPECT_EQ(NOERROR, CoGetCoclassMetadata(CID_CModifier, nullptr,
            metaCoclass));
    ASSERT_NE(nullptr, metaCoclass.Get());

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CModifier", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    IInterface* object = nullptr;
    EXPECT_EQ(NOERROR, metaCoclass->CreateObject(IID_IModifier, &object));
    ASSERT_NE(nullptr, object);
    EXPECT_NE(nullptr, IModifier::Probe(object));
    object->Release();
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
