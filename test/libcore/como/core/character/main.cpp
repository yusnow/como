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
#include "como.core.ICharacter.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;

/** The code point of U+4E2D, the CJK unified ideograph "zhong". */
static const Char CJK_ZHONG = 0x4E2D;

static AutoPtr<ICharacter> NewCharacter()
{
    AutoPtr<ICharacter> character;
    ECode ec = CCharacter::New(IID_ICharacter, (IInterface**)&character);
    EXPECT_EQ(NOERROR, ec);
    return character;
}

/**
 * A COMO Char carries a Unicode code point, so the classification must
 * follow the Unicode standard and not the ASCII table.
 */
TEST(CharacterTest, TestClassification)
{
    AutoPtr<ICharacter> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    Boolean result = true;

    EXPECT_EQ(NOERROR, character->IsDigit((Char)'7', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsDigit((Char)'A', result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsLetter((Char)'A', result));
    EXPECT_TRUE(result);

    // U+4E2D is an "Lo" (other letter)
    EXPECT_EQ(NOERROR, character->IsLetter(CJK_ZHONG, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsLetter((Char)'7', result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsLetterOrDigit((Char)'7', result));
    EXPECT_TRUE(result);

    // U+20AC is the euro sign, a currency symbol
    EXPECT_EQ(NOERROR, character->IsLetterOrDigit((Char)0x20AC, result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsAlphabetic(CJK_ZHONG, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsIdeographic(CJK_ZHONG, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsIdeographic((Char)'A', result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsLowerCase((Char)'a', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsLowerCase((Char)'A', result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsUpperCase((Char)'A', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsUpperCase((Char)'a', result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsTitleCase((Char)'a', result));
    EXPECT_FALSE(result);

    // U+0378 is a code point that is not assigned
    EXPECT_EQ(NOERROR, character->IsDefined((Char)0x0378, result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsDefined((Char)'A', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsUnicodeIdentifierStart((Char)'A', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsUnicodeIdentifierStart((Char)'0', result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsUnicodeIdentifierPart((Char)'0', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsMirrored((Char)'(', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsMirrored((Char)'A', result));
    EXPECT_FALSE(result);
}

/**
 * The conversion between the cases must be the inverse of each other for
 * the characters that only have two cases.
 */
TEST(CharacterTest, TestCaseConversion)
{
    AutoPtr<ICharacter> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    Char ch = 0;

    EXPECT_EQ(NOERROR, character->ToUpperCase((Char)'a', ch));
    EXPECT_EQ((Char)'A', ch);

    EXPECT_EQ(NOERROR, character->ToLowerCase((Char)'A', ch));
    EXPECT_EQ((Char)'a', ch);

    EXPECT_EQ(NOERROR, character->ToTitleCase((Char)'a', ch));
    EXPECT_EQ((Char)'A', ch);

    // U+00E4 is the latin small letter a with diaeresis
    EXPECT_EQ(NOERROR, character->ToUpperCase((Char)0x00E4, ch));
    EXPECT_EQ((Char)0x00C4, ch);

    EXPECT_EQ(NOERROR, character->ToLowerCase((Char)0x00C4, ch));
    EXPECT_EQ((Char)0x00E4, ch);

    // The digits have no case, the value must be left untouched
    EXPECT_EQ(NOERROR, character->ToUpperCase((Char)'7', ch));
    EXPECT_EQ((Char)'7', ch);
}

/**
 * The radix conversion is the base of every number parser.
 */
TEST(CharacterTest, TestRadixConversion)
{
    AutoPtr<ICharacter> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    Integer value = 0;

    EXPECT_EQ(NOERROR, character->Digit((Char)'7', 10, value));
    EXPECT_EQ(7, value);

    EXPECT_EQ(NOERROR, character->Digit((Char)'7', 8, value));
    EXPECT_EQ(7, value);

    EXPECT_EQ(NOERROR, character->Digit((Char)'a', 16, value));
    EXPECT_EQ(10, value);

    EXPECT_EQ(NOERROR, character->Digit((Char)'A', 16, value));
    EXPECT_EQ(10, value);

    EXPECT_EQ(NOERROR, character->Digit((Char)'f', 16, value));
    EXPECT_EQ(15, value);

    // A digit that is out of the radix has no value
    EXPECT_EQ(NOERROR, character->Digit((Char)'8', 8, value));
    EXPECT_EQ(-1, value);

    EXPECT_EQ(NOERROR, character->Digit((Char)'g', 16, value));
    EXPECT_EQ(-1, value);

    // Negative test: the radix itself has to be in [2, 36]
    EXPECT_EQ(NOERROR, character->Digit((Char)'7', 1, value));
    EXPECT_EQ(-1, value);

    EXPECT_EQ(NOERROR, character->Digit((Char)'7', 37, value));
    EXPECT_EQ(-1, value);

    Char ch = 0;

    // java.lang.Character.forDigit builds the digits above 9 with the
    // lowercase letters, see Character.forDigit of the ojluni source
    EXPECT_EQ(NOERROR, character->ForDigit(0, 10, ch));
    EXPECT_EQ((Char)'0', ch);

    EXPECT_EQ(NOERROR, character->ForDigit(9, 10, ch));
    EXPECT_EQ((Char)'9', ch);

    EXPECT_EQ(NOERROR, character->ForDigit(10, 16, ch));
    EXPECT_EQ((Char)'a', ch);

    EXPECT_EQ(NOERROR, character->ForDigit(11, 16, ch));
    EXPECT_EQ((Char)'b', ch);

    EXPECT_EQ(NOERROR, character->ForDigit(35, 36, ch));
    EXPECT_EQ((Char)'z', ch);

    // Negative test: a digit that does not fit the radix, and a radix
    // that is out of [MIN_RADIX, MAX_RADIX], both yield the NUL character
    EXPECT_EQ(NOERROR, character->ForDigit(10, 10, ch));
    EXPECT_EQ((Char)0, ch);

    EXPECT_EQ(NOERROR, character->ForDigit(36, 36, ch));
    EXPECT_EQ((Char)0, ch);

    EXPECT_EQ(NOERROR, character->ForDigit(-1, 10, ch));
    EXPECT_EQ((Char)0, ch);

    EXPECT_EQ(NOERROR, character->ForDigit(1, 1, ch));
    EXPECT_EQ((Char)0, ch);

    EXPECT_EQ(NOERROR, character->ForDigit(1, 37, ch));
    EXPECT_EQ((Char)0, ch);
}

/**
 * The identity and the textual representation of a Char.
 */
TEST(CharacterTest, TestIdentity)
{
    AutoPtr<ICharacter> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    Integer hash = 0;

    // hash(a) == hash(b) whenever a == b, and the hash of a Char is
    // the value itself
    EXPECT_EQ(NOERROR, character->HashCode((Char)'A', hash));
    EXPECT_EQ(65, hash);

    EXPECT_EQ(NOERROR, character->HashCode(CJK_ZHONG, hash));
    EXPECT_EQ((Integer)CJK_ZHONG, hash);

    Integer result = 0;

    EXPECT_EQ(NOERROR, character->Compare((Char)'a', (Char)'b', result));
    EXPECT_EQ(-1, result);

    EXPECT_EQ(NOERROR, character->Compare((Char)'b', (Char)'a', result));
    EXPECT_EQ(1, result);

    EXPECT_EQ(NOERROR, character->Compare((Char)'a', (Char)'a', result));
    EXPECT_EQ(0, result);

    String str;
    EXPECT_EQ(NOERROR, character->ToString((Char)'A', str));
    EXPECT_STREQ("A", str.string());

    String cjk;
    EXPECT_EQ(NOERROR, character->ToString(CJK_ZHONG, cjk));
    EXPECT_STREQ("\xE4\xB8\xAD", cjk.string());

    String name;
    EXPECT_EQ(NOERROR, character->GetName((Char)'A', name));
    EXPECT_STREQ("LATIN CAPITAL LETTER A", name.string());

    // Negative test: an invalid code point has no name
    String unnamed;
    EXPECT_EQ(NOERROR, character->GetName((Char)0x110000, unnamed));
    EXPECT_TRUE(unnamed.string() == nullptr);
}

/**
 * The boundaries of the code point ranges.
 */
TEST(CharacterTest, TestCodePointRanges)
{
    AutoPtr<ICharacter> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    Boolean result = false;

    EXPECT_EQ(NOERROR, character->IsValidCodePoint((Char)0x0000, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsValidCodePoint((Char)0x10FFFF, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsValidCodePoint((Char)0x110000, result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsBmpCodePoint((Char)0xFFFF, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsBmpCodePoint((Char)0x10000, result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsSupplementaryCodePoint((Char)0xFFFF, result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsSupplementaryCodePoint((Char)0x10000, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsSupplementaryCodePoint((Char)0x10FFFF, result));
    EXPECT_TRUE(result);
}

/**
 * The Unicode general category and the bidirectional type.
 */
TEST(CharacterTest, TestUnicodeProperties)
{
    AutoPtr<ICharacter> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    Integer type = 0;

    EXPECT_EQ(NOERROR, character->GetType((Char)'A', type));
    EXPECT_TRUE(type == ICharacter::UPPERCASE_LETTER) << "type: " << type;

    EXPECT_EQ(NOERROR, character->GetType((Char)'a', type));
    EXPECT_TRUE(type == ICharacter::LOWERCASE_LETTER) << "type: " << type;

    EXPECT_EQ(NOERROR, character->GetType((Char)'0', type));
    EXPECT_TRUE(type == ICharacter::DECIMAL_DIGIT_NUMBER) << "type: " << type;

    EXPECT_EQ(NOERROR, character->GetType((Char)' ', type));
    EXPECT_TRUE(type == ICharacter::SPACE_SEPARATOR) << "type: " << type;

    EXPECT_EQ(NOERROR, character->GetType((Char)'\n', type));
    EXPECT_TRUE(type == ICharacter::CONTROL) << "type: " << type;

    Byte directionality = ICharacter::DIRECTIONALITY_UNDEFINED;

    EXPECT_EQ(NOERROR, character->GetDirectionality((Char)'A', directionality));
    EXPECT_TRUE(directionality == ICharacter::DIRECTIONALITY_LEFT_TO_RIGHT)
            << "directionality: " << static_cast<Integer>(directionality);

    // U+05D0 is the hebrew letter alef
    EXPECT_EQ(NOERROR, character->GetDirectionality((Char)0x05D0, directionality));
    EXPECT_TRUE(directionality == ICharacter::DIRECTIONALITY_RIGHT_TO_LEFT)
            << "directionality: " << static_cast<Integer>(directionality);
}

/**
 * The whitespace and the ISO control classification.
 */
TEST(CharacterTest, TestWhitespaceAndControl)
{
    AutoPtr<ICharacter> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    Boolean result = false;

    EXPECT_EQ(NOERROR, character->IsWhitespace((Char)' ', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsWhitespace((Char)'\n', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsWhitespace((Char)'\t', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsWhitespace((Char)'A', result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsSpaceChar((Char)' ', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsSpaceChar((Char)'\n', result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsISOControl((Char)0x1F, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsISOControl((Char)'\n', result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsISOControl((Char)' ', result));
    EXPECT_FALSE(result);

    EXPECT_EQ(NOERROR, character->IsIdentifierIgnorable((Char)0x0000, result));
    EXPECT_TRUE(result);

    EXPECT_EQ(NOERROR, character->IsIdentifierIgnorable((Char)'A', result));
    EXPECT_FALSE(result);
}

/**
 * The capability of the coclass has to be reachable through its
 * metadata, without any knowledge of the C++ class that implements it.
 */
TEST(CharacterTest, TestMetadata)
{
    AutoPtr<IMetaCoclass> metaCoclass;
    ECode ec = CoGetCoclassMetadata(CID_CCharacter, nullptr, metaCoclass);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(metaCoclass != nullptr);

    String name;
    metaCoclass->GetName(name);
    EXPECT_STREQ("CCharacter", name.string());

    String ns;
    metaCoclass->GetNamespace(ns);
    EXPECT_STREQ("como::core", ns.string());

    Integer interfaceNumber = 0;
    metaCoclass->GetInterfaceNumber(interfaceNumber);
    ASSERT_GE(interfaceNumber, 1);

    Array<IMetaInterface*> interfaces(interfaceNumber);
    metaCoclass->GetAllInterfaces(interfaces);

    /*
     * Every method of the CDL contract. A metadata able to describe
     * them is what makes the method resolution of the FFI, of the ArkTS
     * bridge and of the RPC possible.
     */
    static const char* DECLARED_METHODS[] = {
        "Compare", "Digit", "ForDigit", "GetDirectionality", "GetName",
        "GetNumericValue", "GetType", "HashCode", "IsAlphabetic",
        "IsBmpCodePoint", "IsDefined", "IsDigit", "IsIdeographic",
        "IsIdentifierIgnorable", "IsISOControl", "IsLetter",
        "IsLetterOrDigit", "IsLowerCase", "IsMirrored", "IsSpaceChar",
        "IsSupplementaryCodePoint", "IsTitleCase",
        "IsUnicodeIdentifierStart", "IsUnicodeIdentifierPart",
        "IsUpperCase", "IsValidCodePoint", "IsWhitespace", "ToLowerCase",
        "ToUpperCase", "ToTitleCase", "ToString",
    };
    static const Integer DECLARED_METHOD_NUMBER =
            sizeof(DECLARED_METHODS) / sizeof(DECLARED_METHODS[0]);

    /** A subset of the constants of the contract, with their value. */
    struct ConstantCase {
        const char* mName;
        Integer mValue;
    };
    static const ConstantCase CONSTANTS[] = {
        { "MIN_RADIX", 2 },
        { "MAX_RADIX", 36 },
        { "MAX_CODE_POINT", 0x10FFFF },
        { "MIN_SUPPLEMENTARY_CODE_POINT", 0x010000 },
    };
    static const Integer CONSTANT_NUMBER =
            sizeof(CONSTANTS) / sizeof(CONSTANTS[0]);

    Boolean found = false;
    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);
        if (strcmp(interfaceName.string(), "ICharacter") != 0) {
            continue;
        }
        found = true;

        String interfaceNs;
        interfaces[i]->GetNamespace(interfaceNs);
        EXPECT_STREQ("como::core", interfaceNs.string());

        // the constants of the contract belong to the metadata, they
        // have to be readable with the value they were declared with
        Integer constantNumber = 0;
        interfaces[i]->GetConstantNumber(constantNumber);
        EXPECT_GE(constantNumber, CONSTANT_NUMBER);

        for (Integer k = 0; k < CONSTANT_NUMBER; k++) {
            AutoPtr<IMetaConstant> constant;
            EXPECT_EQ(NOERROR, interfaces[i]->GetConstant(
                    String(CONSTANTS[k].mName), constant))
                    << "constant: " << CONSTANTS[k].mName;
            ASSERT_TRUE(constant != nullptr) << "constant: " << CONSTANTS[k].mName;

            AutoPtr<IMetaValue> metaValue;
            EXPECT_EQ(NOERROR, constant->GetValue(metaValue));
            ASSERT_TRUE(metaValue != nullptr) << "constant: " << CONSTANTS[k].mName;

            Integer value = 0;
            EXPECT_EQ(NOERROR, metaValue->GetIntegerValue(value))
                    << "constant: " << CONSTANTS[k].mName;
            EXPECT_EQ(CONSTANTS[k].mValue, value)
                    << "constant: " << CONSTANTS[k].mName;
        }

        // The declared methods are the ones of the contract, the whole
        // method number also counts the methods of IInterface
        Integer declaredNumber = 0;
        interfaces[i]->GetDeclaredMethodNumber(declaredNumber);
        EXPECT_EQ(DECLARED_METHOD_NUMBER, declaredNumber);

        Integer methodNumber = 0;
        interfaces[i]->GetMethodNumber(methodNumber);
        EXPECT_GE(methodNumber, DECLARED_METHOD_NUMBER);

        Array<IMetaMethod*> methods(declaredNumber);
        interfaces[i]->GetDeclaredMethods(methods);
        ASSERT_EQ(declaredNumber, methods.GetLength());

        for (Integer m = 0; m < methods.GetLength(); m++) {
            String methodName;
            methods[m]->GetName(methodName);
            Boolean declared = false;
            for (Integer d = 0; d < DECLARED_METHOD_NUMBER; d++) {
                if (strcmp(methodName.string(), DECLARED_METHODS[d]) == 0) {
                    declared = true;
                    break;
                }
            }
            EXPECT_TRUE(declared) << "unexpected method: " << methodName.string();

            String signature;
            methods[m]->GetSignature(signature);
            EXPECT_TRUE(signature.string() != nullptr && signature.GetLength() > 0)
                    << "method without signature: " << methodName.string();
        }
    }
    EXPECT_TRUE(found);

    // The metadata alone must be able to create the object
    IInterface* object = nullptr;
    ec = metaCoclass->CreateObject(IID_ICharacter, &object);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(object != nullptr);

    AutoPtr<ICharacter> character = ICharacter::Probe(object);
    EXPECT_TRUE(character != nullptr);

    Integer hash = 0;
    EXPECT_EQ(NOERROR, character->HashCode((Char)'A', hash));
    EXPECT_EQ(65, hash);

    object->Release();
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
