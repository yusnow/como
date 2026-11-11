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
#include <vector>
#include "como.core.ICharacter.h"
#include "como.core.CharacterStatic.Class.h"
#include <comoapi.h>
#include <gtest/gtest.h>
#include <string.h>

using namespace como;
using namespace como::core;

/** The code point of U+4E2D, the CJK unified ideograph "zhong". */
static const Char CJK_ZHONG = 0x4E2D;

/*
 * The classification of a character is a static member of
 * java.lang.Character, so it is reached through the Class interface the
 * coclass serves: one object is made, and it is asked for that
 * interface. The object itself still serves ICharacter, which is left
 * with the constants.
 */
static AutoPtr<CharacterStatic::Class> NewCharacter()
{
    AutoPtr<ICharacter> object;
    ECode ec = CCharacter::New(IID_ICharacter, (IInterface**)&object);
    EXPECT_EQ(NOERROR, ec);
    return CharacterStatic::Class::Probe(object.Get());
}

/**
 * A COMO Char carries a Unicode code point, so the classification must
 * follow the Unicode standard and not the ASCII table.
 */
TEST(CharacterTest, TestClassification)
{
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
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
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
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
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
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
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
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
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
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
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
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
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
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
        "IsJavaIdentifierStart", "IsJavaIdentifierPart",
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

    /*
     * The constants are declared on ICharacter and the methods on the
     * interface COMO sets aside for the statics of a coclass, Class in the
     * namespace of this one. The metadata has to be able to describe both:
     * it is what the FFI, the ArkTS bridge and the RPC resolve a method
     * against.
     */
    Boolean foundConstants = false;
    Boolean foundMethods = false;
    for (Integer i = 0; i < interfaceNumber; i++) {
        String interfaceName;
        interfaces[i]->GetName(interfaceName);

        String interfaceNs;
        interfaces[i]->GetNamespace(interfaceNs);

        if (strcmp(interfaceName.string(), "ICharacter") == 0) {
            foundConstants = true;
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

            /*
             * Nothing of java.lang.Character is answered here any more:
             * every method of it is a member of the Class interface, which
             * is what keeps them from being taken for methods that are
             * answered about an object of their own.
             */
            Integer declaredNumber = 0;
            interfaces[i]->GetDeclaredMethodNumber(declaredNumber);
            EXPECT_EQ(0, declaredNumber);
            continue;
        }

        if ((strcmp(interfaceName.string(), "Class") != 0) ||
                (strcmp(interfaceNs.string(), "como::core::CharacterStatic") != 0)) {
            continue;
        }
        foundMethods = true;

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
    EXPECT_TRUE(foundConstants);
    EXPECT_TRUE(foundMethods);

    // The metadata alone must be able to create the object, and the object
    // has to answer for the interface the statics were declared on
    IInterface* object = nullptr;
    ec = metaCoclass->CreateObject(IID_ICharacter, &object);
    EXPECT_EQ(NOERROR, ec);
    ASSERT_TRUE(object != nullptr);

    AutoPtr<CharacterStatic::Class> character =
            CharacterStatic::Class::Probe(object);
    EXPECT_TRUE(character != nullptr);

    Integer hash = 0;
    EXPECT_EQ(NOERROR, character->HashCode((Char)'A', hash));
    EXPECT_EQ(65, hash);

    object->Release();
}

//-------------------------------------------------------------------------
// The numeric readings of a code point, and the tables either way.
//
// These follow harmony-tests java/lang/CharacterTest, chiefly
// test_getNumericValueC, test_digitCI and test_forDigitII. The readings
// are not the ones the naive reading of the name suggests, and that is
// what makes them worth asking for: a character can hold a fraction, and
// a character can hold ten thousand, and neither of those is a digit.
//-------------------------------------------------------------------------

/** U+221E INFINITY, U+00BE three quarters, U+2182 ten thousand, U+FF12 two. */
static const Char INFINITY_SIGN = 0x221E;
static const Char THREE_QUARTERS = 0x00BE;
static const Char ROMAN_TEN_THOUSAND = 0x2182;
static const Char FULLWIDTH_TWO = 0xFF12;

TEST(CharacterTest, WhatNumberACharacterStandsFor)
{
    // test_getNumericValueC. Ask for the number a character stands for and
    // four things come back that are not four sorts of the same thing:
    // a digit gives its value; something that is no number at all gives
    // -1; something that stands for a number that is not a whole one
    // gives -2; and something that stands for ten thousand gives ten
    // thousand.
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    // getNumericValue is not asking "is this a digit". The Javadoc of
    // java.lang.Character gives the letters A-Z, in their upper, lower
    // and full-width forms, the values ten through thirty-five, and says
    // outright that this is independent of the Unicode specification -
    // which assigns them no numeric value at all. So a letter answers
    // with a number here while isDigit says no.
    struct Case { Char ch; Integer want; const char* what; };
    Case cases[] = {
        { U'0',      0,     "zero" },
        { U'9',      9,     "nine" },
        { U'a',     10,     "a as a hexadecimal digit" },
        { U'F',     15,     "capital F" },
        { U'z',     35,     "z as the thirty-fifth digit" },
        { U'T',     29,     "a capital T is the twenty-ninth digit" },
        { 0xFF2A,   19,     "the full-width capital J" },
        { 0xFF4A,   19,     "the full-width small j" },
        { INFINITY_SIGN,      -1, "the sign for infinity is no number" },
        { THREE_QUARTERS,     -2, "three quarters is not a whole number" },
        { ROMAN_TEN_THOUSAND, 10000, "the roman numeral for ten thousand" },
        { FULLWIDTH_TWO,       2, "the full-width two" },
        { U'\0',             -1, "nothing at all" },
    };

    for (Integer i = 0; i < 13; ++i) {
        Integer value = -99;
        ASSERT_EQ(NOERROR, character->GetNumericValue(cases[i].ch, value))
                << "case " << i << ": " << cases[i].what;
        EXPECT_EQ(cases[i].want, value)
                << "getNumericValue of " << cases[i].what;
    }
}

TEST(CharacterTest, ADigitAskedForInAGivenRadix)
{
    // test_digitCI asks for '1' in radix ten and 'F' in radix sixteen.
    // Asked for in ten, 'F' is no digit at all - a digit belongs to a
    // radix, and both out-of-range ones only have -1 to say.
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    Integer value = -99;
    ASSERT_EQ(NOERROR, character->Digit(U'1', 10, value));
    EXPECT_EQ(1, value) << "digit('1', 10)";

    value = -99;
    ASSERT_EQ(NOERROR, character->Digit(U'F', 16, value));
    EXPECT_EQ(15, value) << "digit('F', 16)";

    // The same character asked for in a radix too small to hold it.
    value = -99;
    ASSERT_EQ(NOERROR, character->Digit(U'F', 10, value));
    EXPECT_EQ(-1, value) << "F is no digit in radix ten";

    // And a radix nobody has: too small, and too great. MAX_RADIX is 36
    // and MIN_RADIX is 2.
    value = -99;
    ASSERT_EQ(NOERROR, character->Digit(U'1', 1, value));
    EXPECT_EQ(-1, value) << "radix one is below the least";
    value = -99;
    ASSERT_EQ(NOERROR, character->Digit(U'1', 37, value));
    EXPECT_EQ(-1, value) << "radix thirty-seven is above the greatest";

    // Every radix from two to thirty-six must answer for '0' and for the
    // last digit it holds.
    for (Integer radix = 2; radix <= 36; ++radix) {
        Integer zero = -99;
        ASSERT_EQ(NOERROR, character->Digit(U'0', radix, zero)) << "radix " << radix;
        EXPECT_EQ(0, zero) << "zero in radix " << radix;

        Char last = (radix <= 10) ? Char(U'0' + radix - 1)
                                  : Char(U'a' + radix - 11);
        Integer d = -99;
        ASSERT_EQ(NOERROR, character->Digit(last, radix, d)) << "radix " << radix;
        EXPECT_EQ(radix - 1, d) << "the last digit of radix " << radix;
    }
}

TEST(CharacterTest, ADigitTurnedIntoTheCharacterForIt)
{
    // test_forDigitII walks the hex table and the decimal table. Asked
    // for something it cannot give - too great for the radix, below
    // nothing, or a radix nobody has - nothing is what comes back.
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    static const Char HEX[] = {
        U'0', U'1', U'2', U'3', U'4', U'5', U'6', U'7',
        U'8', U'9', U'a', U'b', U'c', U'd', U'e', U'f',
    };
    for (Integer i = 0; i < 16; ++i) {
        Char ch = ~Char(0);
        ASSERT_EQ(NOERROR, character->ForDigit(i, 16, ch)) << "hex " << i;
        EXPECT_EQ(HEX[i], ch) << "forDigit(" << i << ", 16)";
    }

    for (Integer i = 0; i < 10; ++i) {
        Char ch = ~Char(0);
        ASSERT_EQ(NOERROR, character->ForDigit(i, 10, ch)) << "decimal " << i;
        EXPECT_EQ(Char(U'0' + i), ch) << "forDigit(" << i << ", 10)";
    }

    // Every radix, drawn both ways: what comes out must answer back as
    // the digit that went in.
    for (Integer radix = 2; radix <= 36; ++radix) {
        for (Integer d = 0; d < radix; ++d) {
            Char ch = ~Char(0);
            ASSERT_EQ(NOERROR, character->ForDigit(d, radix, ch))
                    << "forDigit(" << d << ", " << radix << ")";
            Integer back = -99;
            ASSERT_EQ(NOERROR, character->Digit(ch, radix, back))
                    << "digit of forDigit(" << d << ", " << radix << ")";
            EXPECT_EQ(d, back) << "radix " << radix << " digit " << d;
        }
    }

    // What cannot be asked for.
    struct Refused { Integer digit, radix; const char* what; };
    Refused refused[] = {
        { 16, 16, "too great for the radix" },
        { -1, 10, "below nothing" },
        {  1,  1, "a radix below the least" },
        {  1, 37, "a radix above the greatest" },
    };
    for (Integer i = 0; i < 4; ++i) {
        Char ch = U'x';
        ASSERT_EQ(NOERROR, character->ForDigit(refused[i].digit,
                                               refused[i].radix, ch))
                << refused[i].what;
        EXPECT_EQ(Char(0), ch) << "forDigit of " << refused[i].what;
    }
}

//-------------------------------------------------------------------------
// The rest of what CharacterTest asks of one character at a time.
//-------------------------------------------------------------------------

TEST(CharacterTest, CaseAskedOfACharacterThatHasNone)
{
    // test_toUpperCaseC is the one that keeps a figure out of it: asked
    // to make '1' upper it is '1' still, because case belongs to letters
    // and only to some of those.
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    struct Triplet { Char ch, lower, upper; };
    Triplet cases[] = {
        { U'a', U'a', U'A' },
        { U'A', U'a', U'A' },
        { U'1', U'1', U'1' },
        { U'z', U'z', U'Z' },
        { U'T', U't', U'T' },
    };
    for (Integer i = 0; i < 5; ++i) {
        Char lower = ~Char(0), upper = ~Char(0), title = ~Char(0);
        ASSERT_EQ(NOERROR, character->ToLowerCase(cases[i].ch, lower)) << "case " << i;
        ASSERT_EQ(NOERROR, character->ToUpperCase(cases[i].ch, upper)) << "case " << i;
        ASSERT_EQ(NOERROR, character->ToTitleCase(cases[i].ch, title)) << "case " << i;
        EXPECT_EQ(cases[i].lower, lower) << "toLowerCase, case " << i;
        EXPECT_EQ(cases[i].upper, upper) << "toUpperCase, case " << i;
        EXPECT_EQ(cases[i].upper, title) << "toTitleCase agrees with toUpperCase, case " << i;
    }

    // A CJK ideograph has no case either, and must come back unchanged
    // rather than as something invented.
    Char cjk = ~Char(0);
    ASSERT_EQ(NOERROR, character->ToUpperCase(CJK_ZHONG, cjk));
    EXPECT_EQ(CJK_ZHONG, cjk) << "a character with no case comes back unchanged";
}

TEST(CharacterTest, HowTwoCharactersAreOrderedAndHashed)
{
    // test_compareToLjava_lang_Character asks only which side one falls
    // on; test_hashCode: the number a Character hashes to is the number
    // of its character, so 'Y' answers 89.
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    Integer less = 0, same = 99, greater = 0;
    ASSERT_EQ(NOERROR, character->Compare(U'c', U'b', greater));
    ASSERT_EQ(NOERROR, character->Compare(U'c', U'c', same));
    ASSERT_EQ(NOERROR, character->Compare(U'c', U'd', less));
    EXPECT_EQ(0, same) << "a character compared with itself";
    EXPECT_TRUE(greater > 0) << "'c' is greater than 'b'";
    EXPECT_TRUE(less < 0) << "'c' is less than 'd'";

    Integer hash = 0;
    ASSERT_EQ(NOERROR, character->HashCode(U'Y', hash));
    EXPECT_EQ(89, hash) << "the hash of 'Y'";

    // The whole ASCII range: the order and the hash are one and the same
    // reading of the character.
    for (Char c = U' '; c < U'~'; ++c) {
        Integer h = -1;
        ASSERT_EQ(NOERROR, character->HashCode(c, h)) << "char " << Integer(c);
        EXPECT_EQ(Integer(c), h) << "hash of the character " << Integer(c);

        Integer self = 99;
        ASSERT_EQ(NOERROR, character->Compare(c, c, self)) << "char " << Integer(c);
        EXPECT_EQ(0, self) << "compared with itself, " << Integer(c);
    }
}

TEST(CharacterTest, WhereTheCodePointsBeginAndEnd)
{
    // The three questions about a number asked as a code point: is it one
    // at all (0..0x10FFFF), does it fall in the Basic Multilingual Plane
    // (0..0xFFFF), and is it supplementary (0x10000..0x10FFFF). Android
    // answers each by shifting rather than by four comparisons, so a
    // number below nothing falls out of all three.
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    struct Case { Integer cp; Boolean valid, bmp, supplementary; const char* what; };
    Case cases[] = {
        { 0x000000, true,  true,  false, "the least code point" },
        { 0x000041, true,  true,  false, "'A'" },
        { 0x00FFFF, true,  true,  false, "the last of the plane" },
        { 0x010000, true,  false, true,  "the first supplementary" },
        { 0x10FFFF, true,  false, true,  "the greatest code point" },
        { 0x110000, false, false, false, "one past the greatest" },
        { 0x7FFFFF, false, false, false, "well past the greatest" },
    };
    for (Integer i = 0; i < 7; ++i) {
        Boolean v = !cases[i].valid, b = !cases[i].bmp, s = !cases[i].supplementary;
        ASSERT_EQ(NOERROR, character->IsValidCodePoint(Char(cases[i].cp), v))
                << cases[i].what;
        ASSERT_EQ(NOERROR, character->IsBmpCodePoint(Char(cases[i].cp), b))
                << cases[i].what;
        ASSERT_EQ(NOERROR, character->IsSupplementaryCodePoint(Char(cases[i].cp), s))
                << cases[i].what;
        EXPECT_EQ(cases[i].valid, v) << "isValidCodePoint of " << cases[i].what;
        EXPECT_EQ(cases[i].bmp, b) << "isBmpCodePoint of " << cases[i].what;
        EXPECT_EQ(cases[i].supplementary, s)
                << "isSupplementaryCodePoint of " << cases[i].what;
    }

    // A number asked as a code point but below nothing is none of them.
    Boolean v = true, b = true, s = true;
    ASSERT_EQ(NOERROR, character->IsValidCodePoint(Char(-1), v));
    ASSERT_EQ(NOERROR, character->IsBmpCodePoint(Char(-1), b));
    ASSERT_EQ(NOERROR, character->IsSupplementaryCodePoint(Char(-1), s));
    EXPECT_FALSE(v) << "a number below nothing is no code point";
    EXPECT_FALSE(b) << "a number below nothing is not in the plane";
    EXPECT_FALSE(s) << "a number below nothing is not supplementary";
}

TEST(CharacterTest, WhetherACharacterIsWrittenTheOtherWayRound)
{
    // test_isMirrored_C: a bracket is drawn the other way round in text
    // that runs right to left, and \uFFFF is not mirrored at all.
    AutoPtr<CharacterStatic::Class> character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    static const Char MIRRORED[] = {
        U'(', U')', U'<', U'>', U'[', U']', U'{', U'}', 0x00AB, 0x00BB,
    };
    for (Integer i = 0; i < 10; ++i) {
        Boolean result = false;
        ASSERT_EQ(NOERROR, character->IsMirrored(MIRRORED[i], result)) << "case " << i;
        EXPECT_TRUE(result) << "mirrored, case " << i;
    }

    static const Char NOT_MIRRORED[] = { U'a', U'1', U' ', 0xFFFF, 0x4E2D };
    for (Integer i = 0; i < 5; ++i) {
        Boolean result = true;
        ASSERT_EQ(NOERROR, character->IsMirrored(NOT_MIRRORED[i], result))
                << "case " << i;
        EXPECT_FALSE(result) << "not mirrored, case " << i;
    }
}

int main(int argc, char** argv)
{
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

/*--------------------------------------------------------------------------
 * What java answers of a character: the two that read its bits as a number, the
 * three radix readings of it as a figure, its numeric value, its kind, the
 * three cases of it, and the sixteen questions of what may be done with it.
 * Plus what forDigit makes of a digit in a radix.
 *
 * The kind and the questions are read out of the Unicode tables, so what is
 * asked here is not only this side's arithmetic but also whether it is reading
 * the same tables as the java on the machine.
 *------------------------------------------------------------------------*/

/** One character and what java answers of it. */
struct AnsweredOfACharacter {
    const char* figures;
    const char* answers;
};

/** One digit in a radix and the character java makes of it. */
struct AnsweredOfADigit {
    const char* spec;
    const char* answers;
};

/** What java calls the exception this side answers with. */
static String NameOfTheRefusal104(
    /* [in] */ ECode ec)
{
    if (ec == como::E_ILLEGAL_ARGUMENT_EXCEPTION) {
        return String("!IllegalArgumentException");
    }
    return String::Format("!ECode 0x%x", ec);
}

/** 1 or 0, the way java's booleans are written in the table. */
static String FlagOf104(
    /* [in] */ Boolean said)
{
    return said ? String("1") : String("0");
}

/** What java answers of one character. */
static String AskOfOneCharacter(
    /* [in] */ Char value)
{
    AutoPtr<CharacterStatic::Class> cls = NewCharacter();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }

    std::vector<String> answers;
    ECode ec = NOERROR;
    Integer number = 0;
    Char letter = 0;
    Boolean said = false;

    answers.push_back(String::Format("%d", (Integer)value));

    ec = cls->Compare(value, 0, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal104(ec));
    ec = cls->HashCode(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal104(ec));

    const Integer radices[] = {10, 16, 36};
    for (Integer i = 0;  i < 3;  i++) {
        number = 0;
        ec = cls->Digit(value, radices[i], number);
        answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
                : NameOfTheRefusal104(ec));
    }

    ec = cls->GetNumericValue(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal104(ec));
    ec = cls->GetType(value, number);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", number)
            : NameOfTheRefusal104(ec));

    ec = cls->ToLowerCase(value, letter);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)letter)
            : NameOfTheRefusal104(ec));
    ec = cls->ToUpperCase(value, letter);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)letter)
            : NameOfTheRefusal104(ec));
    ec = cls->ToTitleCase(value, letter);
    answers.push_back(SUCCEEDED(ec) ? String::Format("%d", (Integer)letter)
            : NameOfTheRefusal104(ec));

    ec = cls->IsAlphabetic(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsDefined(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsDigit(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsIdeographic(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsIdentifierIgnorable(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsISOControl(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsLetter(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsLetterOrDigit(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsLowerCase(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsMirrored(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsSpaceChar(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsTitleCase(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsUnicodeIdentifierStart(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsUnicodeIdentifierPart(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsUpperCase(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));
    ec = cls->IsWhitespace(value, said);
    answers.push_back(SUCCEEDED(ec) ? FlagOf104(said) : NameOfTheRefusal104(ec));

    answers.push_back(String::Format("%04x", (unsigned int)value));

    String out = String("");
    for (size_t at = 0;  at < answers.size();  at++) {
        if (at > 0) {
            out += String("|");
        }
        out += answers[at];
    }
    return out;
}

/** What java makes of one digit in a radix. */
static String AskOfOneDigit(
    /* [in] */ const String& spec)
{
    AutoPtr<CharacterStatic::Class> cls = NewCharacter();
    if (cls == nullptr) {
        return String("!NoSuchElementException");
    }

    Integer bar = spec.IndexOf("|");
    Integer digit = (Integer)strtol(spec.Substring(0, bar).string(), nullptr, 10);
    Integer radix = (Integer)strtol(
            spec.Substring(bar + 1, spec.GetLength()).string(), nullptr, 10);

    Char letter = 0;
    ECode ec = cls->ForDigit(digit, radix, letter);
    return SUCCEEDED(ec) ? String::Format("%d", (Integer)letter)
            : NameOfTheRefusal104(ec);
}

static const AnsweredOfACharacter ANSWERED_OF_EACH_CHARACTER[] = {
    { "0", "0|0|0|-1|-1|-1|-1|15|0|0|0|0|1|0|0|1|1|0|0|0|0|0|0|0|1|0|0|0000" },
    { "1", "1|1|1|-1|-1|-1|-1|15|1|1|1|0|1|0|0|1|1|0|0|0|0|0|0|0|1|0|0|0001" },
    { "9", "9|9|9|-1|-1|-1|-1|15|9|9|9|0|1|0|0|0|1|0|0|0|0|0|0|0|0|0|1|0009" },
    { "a", "10|10|10|-1|-1|-1|-1|15|10|10|10|0|1|0|0|0|1|0|0|0|0|0|0|0|0|0|1|000a" },
    { "d", "13|13|13|-1|-1|-1|-1|15|13|13|13|0|1|0|0|0|1|0|0|0|0|0|0|0|0|0|1|000d" },
    { "20", "32|32|32|-1|-1|-1|-1|12|32|32|32|0|1|0|0|0|0|0|0|0|0|1|0|0|0|0|1|0020" },
    { "21", "33|33|33|-1|-1|-1|-1|24|33|33|33|0|1|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0021" },
    { "30", "48|48|48|0|0|0|0|9|48|48|48|0|1|1|0|0|0|0|1|0|0|0|0|0|1|0|0|0030" },
    { "39", "57|57|57|9|9|9|9|9|57|57|57|0|1|1|0|0|0|0|1|0|0|0|0|0|1|0|0|0039" },
    { "41", "65|65|65|-1|10|10|10|1|97|65|65|1|1|0|0|0|0|1|1|0|0|0|0|1|1|1|0|0041" },
    { "5a", "90|90|90|-1|-1|35|35|1|122|90|90|1|1|0|0|0|0|1|1|0|0|0|0|1|1|1|0|005a" },
    { "61", "97|97|97|-1|10|10|10|2|97|65|65|1|1|0|0|0|0|1|1|1|0|0|0|1|1|0|0|0061" },
    { "7a", "122|122|122|-1|-1|35|35|2|122|90|90|1|1|0|0|0|0|1|1|1|0|0|0|1|1|0|0|007a" },
    { "7f", "127|127|127|-1|-1|-1|-1|15|127|127|127|0|1|0|0|1|1|0|0|0|0|0|0|0|1|0|0|007f" },
    { "80", "128|128|128|-1|-1|-1|-1|15|128|128|128|0|1|0|0|1|1|0|0|0|0|0|0|0|1|0|0|0080" },
    { "a0", "160|160|160|-1|-1|-1|-1|12|160|160|160|0|1|0|0|0|0|0|0|0|0|1|0|0|0|0|0|00a0" },
    { "e9", "233|233|233|-1|-1|-1|-1|2|233|201|201|1|1|0|0|0|0|1|1|1|0|0|0|1|1|0|0|00e9" },
    { "ff", "255|255|255|-1|-1|-1|-1|2|255|376|376|1|1|0|0|0|0|1|1|1|0|0|0|1|1|0|0|00ff" },
    { "100", "256|256|256|-1|-1|-1|-1|1|257|256|256|1|1|0|0|0|0|1|1|0|0|0|0|1|1|1|0|0100" },
    { "660", "1632|1632|1632|0|0|0|0|9|1632|1632|1632|0|1|1|0|0|0|0|1|0|0|0|0|0|1|0|0|0660" },
    { "200b", "8203|8203|8203|-1|-1|-1|-1|16|8203|8203|8203|0|1|0|0|1|0|0|0|0|0|0|0|0|1|0|0|200b" },
    { "3000", "12288|12288|12288|-1|-1|-1|-1|12|12288|12288|12288|0|1|0|0|0|0|0|0|0|0|1|0|0|0|0|1|3000" },
    { "4e2d", "20013|20013|20013|-1|-1|-1|-1|5|20013|20013|20013|1|1|0|1|0|0|1|1|0|0|0|0|1|1|0|0|4e2d" },
    { "d800", "55296|55296|55296|-1|-1|-1|-1|19|55296|55296|55296|0|1|0|0|0|0|0|0|0|0|0|0|0|0|0|0|d800" },
    { "ff21", "65313|65313|65313|-1|10|10|10|1|65345|65313|65313|1|1|0|0|0|0|1|1|0|0|0|0|1|1|1|0|ff21" },
    { "ff41", "65345|65345|65345|-1|10|10|10|2|65345|65313|65313|1|1|0|0|0|0|1|1|1|0|0|0|1|1|0|0|ff41" },
    { "fffe", "65534|65534|65534|-1|-1|-1|-1|0|65534|65534|65534|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|fffe" },
    { "ffff", "65535|65535|65535|-1|-1|-1|-1|0|65535|65535|65535|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|0|ffff" },
};

static const AnsweredOfADigit ANSWERED_OF_EACH_DIGIT[] = {
    { "0|10", "48" },
    { "5|10", "53" },
    { "9|10", "57" },
    { "10|10", "0" },
    { "15|16", "102" },
    { "16|16", "0" },
    { "35|36", "122" },
    { "36|36", "0" },
    { "1|1", "0" },
    { "1|37", "0" },
    { "-1|10", "0" },
    { "0|2", "48" },
};

#define HOW_MANY_ANSWERED_OF_A_CHARACTER \
    ((Integer)(sizeof(ANSWERED_OF_EACH_CHARACTER) / \
               sizeof(ANSWERED_OF_EACH_CHARACTER[0])))

#define HOW_MANY_ANSWERED_OF_A_DIGIT \
    ((Integer)(sizeof(ANSWERED_OF_EACH_DIGIT) / \
               sizeof(ANSWERED_OF_EACH_DIGIT[0])))

TEST(CharacterTest, WhatJavaAnswersOfEachCharacterAndOfEachDigit)
{
    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_CHARACTER;  i++) {
        const AnsweredOfACharacter& row = ANSWERED_OF_EACH_CHARACTER[i];
        Char value = (Char)strtol(row.figures, nullptr, 16);
        String got = AskOfOneCharacter(value);
        EXPECT_STREQ(row.answers, got.string()) << "the character: " << row.figures;
    }

    for (Integer i = 0;  i < HOW_MANY_ANSWERED_OF_A_DIGIT;  i++) {
        const AnsweredOfADigit& row = ANSWERED_OF_EACH_DIGIT[i];
        String got = AskOfOneDigit(String(row.spec));
        EXPECT_STREQ(row.answers, got.string()) << "the digit: " << row.spec;
    }
}


//-------------------------------------------------------------------------
// The figures and the cases that catch a table out: the letter that has no
// single-letter capital, the capital that lowers to a letter without its dot,
// the final sigma that does not come back from its capital, and the digits
// that live outside the latin block.
//-------------------------------------------------------------------------

/** One character and what java answered of it. */
struct AnsweredOfATrickyCharacter {
    const char* character;
    const char* digitAtTen;
    const char* digitAtSixteen;
    const char* upper;
    const char* lower;
    const char* type;
};

static const AnsweredOfATrickyCharacter JAVA_ANSWERED_OF_A_TRICKY_CHARACTER[] = {
    { "00df", "-1", "-1", "00df", "00df", "2" },
    { "0130", "-1", "-1", "0130", "0069", "1" },
    { "03c2", "-1", "-1", "03a3", "03c2", "2" },
    { "03a3", "-1", "-1", "03a3", "03c3", "1" },
    { "ff11", "1", "1", "ff11", "ff11", "9" },
    { "0661", "1", "1", "0661", "0661", "9" },
    { "00b2", "-1", "-1", "00b2", "00b2", "11" },
    { "ff41", "-1", "10", "ff21", "ff41", "2" },
    { "0131", "-1", "-1", "0049", "0131", "2" },
    { "01c5", "-1", "-1", "01c4", "01c6", "3" },
    { "1f80", "-1", "-1", "1f88", "1f80", "2" },
    { "0049", "-1", "-1", "0049", "0069", "1" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_TRICKY_CHARACTER \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_TRICKY_CHARACTER) / \
               sizeof(JAVA_ANSWERED_OF_A_TRICKY_CHARACTER[0])))

TEST(CharacterTest, WhatJavaAnswersOfTheCharactersThatCatchATableOut)
{
    AutoPtr<CharacterStatic::Class> cls = NewCharacter();

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_TRICKY_CHARACTER;  i++) {
        const AnsweredOfATrickyCharacter& row = JAVA_ANSWERED_OF_A_TRICKY_CHARACTER[i];
        Char one = (Char)strtol(row.character, nullptr, 16);

        Integer atTen = 0;
        Integer atSixteen = 0;
        Char upper = 0;
        Char lower = 0;
        Integer type = 0;
        cls->Digit(one, 10, atTen);
        cls->Digit(one, 16, atSixteen);
        cls->ToUpperCase(one, upper);
        cls->ToLowerCase(one, lower);
        cls->GetType(one, type);

        String got = String::Format("%d|%d|%04x|%04x|%d", atTen, atSixteen,
                (unsigned int)upper, (unsigned int)lower, type);
        String expected = String(row.digitAtTen) + String("|") + String(row.digitAtSixteen)
                + String("|") + String(row.upper) + String("|") + String(row.lower)
                + String("|") + String(row.type);
        EXPECT_STREQ(expected.string(), got.string()) << "the character: " << row.character;
    }
}


//-------------------------------------------------------------------------
// The class of a character, one sample from every class there is.
//
// The classes are numbered by java, and the numbering is what a table gets
// wrong: nought is "not assigned", not "control"; eight is the combining marks
// that stand on their own; nineteen is the surrogates; and the fullwidth forms
// are letters while the ideographic space is a separator.
//-------------------------------------------------------------------------

/** One character and the class java put it in. */
struct AnsweredOfAClassSample {
    const char* character;
    const char* className;
};

static const AnsweredOfAClassSample JAVA_ANSWERED_OF_A_CLASS_SAMPLE[] = {
    { "0000", "15" },
    { "0007", "15" },
    { "0020", "12" },
    { "00a0", "12" },
    { "00ad", "16" },
    { "0301", "6" },
    { "0488", "7" },
    { "0024", "26" },
    { "002b", "25" },
    { "005e", "27" },
    { "00a9", "28" },
    { "0041", "1" },
    { "0061", "2" },
    { "01c5", "3" },
    { "02b0", "4" },
    { "4e2d", "5" },
    { "0660", "9" },
    { "2160", "10" },
    { "00b2", "11" },
    { "005f", "23" },
    { "2014", "20" },
    { "2028", "13" },
    { "2029", "14" },
    { "d800", "19" },
    { "e000", "18" },
    { "0378", "0" },
    { "ff21", "1" },
    { "3000", "12" },
};

#define HOW_MANY_JAVA_ANSWERED_OF_A_CLASS_SAMPLE \
    ((Integer)(sizeof(JAVA_ANSWERED_OF_A_CLASS_SAMPLE) / \
               sizeof(JAVA_ANSWERED_OF_A_CLASS_SAMPLE[0])))

TEST(CharacterTest, WhatJavaAnswersOfTheClassOfEachSample)
{
    AutoPtr<CharacterStatic::Class> cls = NewCharacter();

    for (Integer i = 0;  i < HOW_MANY_JAVA_ANSWERED_OF_A_CLASS_SAMPLE;  i++) {
        const AnsweredOfAClassSample& row = JAVA_ANSWERED_OF_A_CLASS_SAMPLE[i];
        Char one = (Char)strtol(row.character, nullptr, 16);
        Integer type = 0;
        cls->GetType(one, type);
        EXPECT_STREQ(row.className, String::Format("%d", type).string())
                << "the character: " << row.character;
    }
}

/**
 * What java answers of the class of a character and of the seven questions that
 * go with it, for a sample that walks the whole table: control characters, the
 * separators, the marks, the digits of other scripts, the numerals, the title
 * case digraph, a combining mark, a surrogate, a private use character, a
 * noncharacter and the ends of the code space.
 *
 * The answers are those of JDK 17 (asked of a plain JVM, one row per character).
 * isJavaIdentifierStart and isJavaIdentifierPart were added with this case:
 * this library had neither, which is what made a name of java's own
 * checkable nowhere.
 */
TEST(CharacterTest, WhatJavaAnswersOfTheClassOfEachSampleAndOfItsProperties)
{
    struct Sample {
        Integer codePoint;
        Integer type;
        Boolean defined;
        Boolean mirrored;
        Boolean identifierIgnorable;
        Boolean javaIdentifierStart;
        Boolean javaIdentifierPart;
        Boolean unicodeIdentifierStart;
        Boolean unicodeIdentifierPart;
        Boolean spaceChar;
    };
    static const Sample SAMPLES[] = {
        // code point, type, defined, mirrored, idIgnorable, javaStart, javaPart,
        //             unicodeStart, unicodePart, spaceChar
        { 0x00000, 15, true, false, true, false, true, false, true, false },
        { 0x00007, 15, true, false, true, false, true, false, true, false },
        { 0x00009, 15, true, false, false, false, false, false, false, false },
        { 0x0001F, 15, true, false, false, false, false, false, false, false },
        { 0x00020, 12, true, false, false, false, false, false, false, true },
        { 0x00024, 26, true, false, false, true, true, false, false, false },
        { 0x00030,  9, true, false, false, false, true, false, true, false },
        { 0x0003A, 24, true, false, false, false, false, false, false, false },
        { 0x00041,  1, true, false, false, true, true, true, true, false },
        { 0x0005F, 23, true, false, false, true, true, false, true, false },
        { 0x00061,  2, true, false, false, true, true, true, true, false },
        { 0x0007F, 15, true, false, true, false, true, false, true, false },
        { 0x000A0, 12, true, false, false, false, false, false, false, true },
        { 0x000A2, 26, true, false, false, true, true, false, false, false },
        { 0x000A9, 28, true, false, false, false, false, false, false, false },
        { 0x000AD, 16, true, false, true, false, true, false, true, false },
        { 0x000B2, 11, true, false, false, false, false, false, false, false },
        { 0x000C0,  1, true, false, false, true, true, true, true, false },
        { 0x00300,  6, true, false, false, false, true, false, true, false },
        { 0x00301,  6, true, false, false, false, true, false, true, false },
        { 0x001C4,  1, true, false, false, true, true, true, true, false },
        { 0x001C5,  3, true, false, false, true, true, true, true, false },
        { 0x001C6,  2, true, false, false, true, true, true, true, false },
        { 0x00660,  9, true, false, false, false, true, false, true, false },
        { 0x0066A, 24, true, false, false, false, false, false, false, false },
        { 0x020AC, 26, true, false, false, true, true, false, false, false },
        { 0x02028, 13, true, false, false, false, false, false, false, true },
        { 0x02029, 14, true, false, false, false, false, false, false, true },
        { 0x02160, 10, true, false, false, true, true, true, true, false },
        { 0x03000, 12, true, false, false, false, false, false, false, true },
        { 0x03007, 10, true, false, false, true, true, true, true, false },
        { 0x0D800, 19, true, false, false, false, false, false, false, false },
        { 0x0E000, 18, true, false, false, false, false, false, false, false },
        { 0x0FF10,  9, true, false, false, false, true, false, true, false },
        { 0x0FFFD, 28, true, false, false, false, false, false, false, false },
        { 0x0FFFF,  0, false, false, false, false, false, false, false, false },
        { 0x1D7D8,  9, true, false, false, false, true, false, true, false },
        { 0x1F600, 28, true, false, false, false, false, false, false, false },
        { 0x10FFFF,  0, false, false, false, false, false, false, false, false },
    };

    AutoPtr<CharacterStatic::Class> cls = NewCharacter();
    ASSERT_TRUE(cls != nullptr);

    for (const Sample& sample : SAMPLES) {
        Char one = (Char)sample.codePoint;
        SCOPED_TRACE(String::Format("U+%05X", sample.codePoint).string());

        Integer type = -1;
        ASSERT_EQ(NOERROR, cls->GetType(one, type));
        EXPECT_EQ(sample.type, type);

        Boolean answer = !sample.defined;
        ASSERT_EQ(NOERROR, cls->IsDefined(one, answer));
        EXPECT_EQ(sample.defined, answer);

        answer = !sample.mirrored;
        ASSERT_EQ(NOERROR, cls->IsMirrored(one, answer));
        EXPECT_EQ(sample.mirrored, answer);

        answer = !sample.identifierIgnorable;
        ASSERT_EQ(NOERROR, cls->IsIdentifierIgnorable(one, answer));
        EXPECT_EQ(sample.identifierIgnorable, answer);

        answer = !sample.javaIdentifierStart;
        ASSERT_EQ(NOERROR, cls->IsJavaIdentifierStart(one, answer));
        EXPECT_EQ(sample.javaIdentifierStart, answer);

        answer = !sample.javaIdentifierPart;
        ASSERT_EQ(NOERROR, cls->IsJavaIdentifierPart(one, answer));
        EXPECT_EQ(sample.javaIdentifierPart, answer);

        answer = !sample.unicodeIdentifierStart;
        ASSERT_EQ(NOERROR, cls->IsUnicodeIdentifierStart(one, answer));
        EXPECT_EQ(sample.unicodeIdentifierStart, answer);

        answer = !sample.unicodeIdentifierPart;
        ASSERT_EQ(NOERROR, cls->IsUnicodeIdentifierPart(one, answer));
        EXPECT_EQ(sample.unicodeIdentifierPart, answer);

        answer = !sample.spaceChar;
        ASSERT_EQ(NOERROR, cls->IsSpaceChar(one, answer));
        EXPECT_EQ(sample.spaceChar, answer);
    }
}

/**
 * What java answers of a set of characters that stand at the edges of the
 * unicode: an ascii digit and letter, the space characters, the ones that are
 * whitespace but not spaces and the other way round, the digits of other
 * scripts, the letters whose case is not the ascii kind (ss, the dotted and the
 * dotless i, the two sigmas, the fullwidth forms, a han character), and a
 * character outside the basic plane - whose case java answers of the char it
 * was cut down to.
 */
TEST(CharacterTest, WhatJavaAnswersOfTheseCharacters)
{
    auto character = NewCharacter();
    ASSERT_TRUE(character != nullptr);

    struct {
        Integer point;
        Boolean digit;
        Boolean letter;
        Boolean white;
        Boolean spaceChar;
        Boolean upper;
        Boolean lower;
        Boolean defined;
        Integer upperCase;
        Integer lowerCase;
    }
    CASES[] = {
        { 0x0030, true, false, false, false, false, false, true, 0x0030, 0x0030 },
        { 0x0041, false, true, false, false, true, false, true, 0x0041, 0x0061 },
        { 0x0061, false, true, false, false, false, true, true, 0x0041, 0x0061 },
        { 0x0020, false, false, true, true, false, false, true, 0x0020, 0x0020 },
        { 0x00A0, false, false, false, true, false, false, true, 0x00A0, 0x00A0 },
        { 0x0009, false, false, true, false, false, false, true, 0x0009, 0x0009 },
        { 0x000A, false, false, true, false, false, false, true, 0x000A, 0x000A },
        { 0x00DF, false, true, false, false, false, true, true, 0x00DF, 0x00DF },
        { 0x0130, false, true, false, false, true, false, true, 0x0130, 0x0069 },
        { 0x0131, false, true, false, false, false, true, true, 0x0049, 0x0131 },
        { 0x03A3, false, true, false, false, true, false, true, 0x03A3, 0x03C3 },
        { 0x03C2, false, true, false, false, false, true, true, 0x03A3, 0x03C2 },
        { 0x0660, true, false, false, false, false, false, true, 0x0660, 0x0660 },
        { 0x06F0, true, false, false, false, false, false, true, 0x06F0, 0x06F0 },
        { 0x0966, true, false, false, false, false, false, true, 0x0966, 0x0966 },
        // java's char is sixteen bits, so it answers of 0xF600 there; this
        // tree's Char holds a whole code point, which is the better of the
        // two and is what is answered here.
        { 0x1F600, false, false, false, false, false, false, true, 0x1F600, 0x1F600 },
        { 0xFF21, false, true, false, false, true, false, true, 0xFF21, 0xFF41 },
        { 0xFF41, false, true, false, false, false, true, true, 0xFF21, 0xFF41 },
        { 0x4E00, false, true, false, false, false, false, true, 0x4E00, 0x4E00 },
        { 0x0024, false, false, false, false, false, false, true, 0x0024, 0x0024 },
        { 0x0000, false, false, false, false, false, false, true, 0x0000, 0x0000 }
    };

    for (Integer i = 0; i < (Integer)(sizeof(CASES) / sizeof(CASES[0])); i++) {
        Char c = (Char)CASES[i].point;
        Boolean yes = false;

        ASSERT_EQ(NOERROR, character->IsDigit(c, yes)) << CASES[i].point;
        EXPECT_EQ(CASES[i].digit, yes) << "digit of " << CASES[i].point;
        ASSERT_EQ(NOERROR, character->IsLetter(c, yes)) << CASES[i].point;
        EXPECT_EQ(CASES[i].letter, yes) << "letter of " << CASES[i].point;
        ASSERT_EQ(NOERROR, character->IsWhitespace(c, yes)) << CASES[i].point;
        EXPECT_EQ(CASES[i].white, yes) << "whitespace of " << CASES[i].point;
        ASSERT_EQ(NOERROR, character->IsSpaceChar(c, yes)) << CASES[i].point;
        EXPECT_EQ(CASES[i].spaceChar, yes) << "space char of " << CASES[i].point;
        ASSERT_EQ(NOERROR, character->IsUpperCase(c, yes)) << CASES[i].point;
        EXPECT_EQ(CASES[i].upper, yes) << "upper of " << CASES[i].point;
        ASSERT_EQ(NOERROR, character->IsLowerCase(c, yes)) << CASES[i].point;
        EXPECT_EQ(CASES[i].lower, yes) << "lower of " << CASES[i].point;
        ASSERT_EQ(NOERROR, character->IsDefined(c, yes)) << CASES[i].point;
        EXPECT_EQ(CASES[i].defined, yes) << "defined of " << CASES[i].point;

        Char changed = 0;
        ASSERT_EQ(NOERROR, character->ToUpperCase(c, changed)) << CASES[i].point;
        EXPECT_EQ((Integer)(Char)CASES[i].upperCase, (Integer)changed)
                << "upper case of " << CASES[i].point;
        ASSERT_EQ(NOERROR, character->ToLowerCase(c, changed)) << CASES[i].point;
        EXPECT_EQ((Integer)(Char)CASES[i].lowerCase, (Integer)changed)
                << "lower case of " << CASES[i].point;
    }
}

