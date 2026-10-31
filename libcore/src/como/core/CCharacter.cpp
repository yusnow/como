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

#include "como/core/CCharacter.h"
#include "como/core/Character.h"

namespace como {
namespace core {

/* The macro takes an interface by plain name, so bring the two it needs
 * -- the interface and its InterfaceID -- into scope unqualified. */
using como::core::CharacterStatic::Class;
using como::core::CharacterStatic::IID_Class;

COMO_INTERFACE_IMPL_2(CCharacter, Object, ICharacter, Class);

COMO_OBJECT_IMPL(CCharacter);

ECode CCharacter::Compare(
    /* [in] */ Char x,
    /* [in] */ Char y,
    /* [out] */ Integer& result)
{
    result = Character::Compare(x, y);
    return NOERROR;
}

ECode CCharacter::Digit(
    /* [in] */ Char ch,
    /* [in] */ Integer radix,
    /* [out] */ Integer& value)
{
    value = Character::Digit(ch, radix);
    return NOERROR;
}

ECode CCharacter::ForDigit(
    /* [in] */ Integer digit,
    /* [in] */ Integer radix,
    /* [out] */ Char& ch)
{
    ch = Character::ForDigit(digit, radix);
    return NOERROR;
}

ECode CCharacter::GetDirectionality(
    /* [in] */ Char ch,
    /* [out] */ Byte& directionality)
{
    directionality = Character::GetDirectionality(ch);
    return NOERROR;
}

ECode CCharacter::GetName(
    /* [in] */ Char ch,
    /* [out] */ String& name)
{
    name = Character::GetName(ch);
    return NOERROR;
}

ECode CCharacter::GetNumericValue(
    /* [in] */ Char ch,
    /* [out] */ Integer& value)
{
    value = Character::GetNumericValue(ch);
    return NOERROR;
}

ECode CCharacter::GetType(
    /* [in] */ Char ch,
    /* [out] */ Integer& type)
{
    type = Character::GetType(ch);
    return NOERROR;
}

ECode CCharacter::HashCode(
    /* [in] */ Char value,
    /* [out] */ Integer& hash)
{
    hash = Character::HashCode(value);
    return NOERROR;
}

ECode CCharacter::IsAlphabetic(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsAlphabetic(ch);
    return NOERROR;
}

ECode CCharacter::IsBmpCodePoint(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsBmpCodePoint(ch);
    return NOERROR;
}

ECode CCharacter::IsDefined(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsDefined(ch);
    return NOERROR;
}

ECode CCharacter::IsDigit(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsDigit(ch);
    return NOERROR;
}

ECode CCharacter::IsIdeographic(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsIdeographic(ch);
    return NOERROR;
}

ECode CCharacter::IsIdentifierIgnorable(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsIdentifierIgnorable(ch);
    return NOERROR;
}

ECode CCharacter::IsISOControl(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsISOControl(ch);
    return NOERROR;
}

ECode CCharacter::IsLetter(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsLetter(ch);
    return NOERROR;
}

ECode CCharacter::IsLetterOrDigit(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsLetterOrDigit(ch);
    return NOERROR;
}

ECode CCharacter::IsLowerCase(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsLowerCase(ch);
    return NOERROR;
}

ECode CCharacter::IsMirrored(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsMirrored(ch);
    return NOERROR;
}

ECode CCharacter::IsSpaceChar(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsSpaceChar(ch);
    return NOERROR;
}

ECode CCharacter::IsSupplementaryCodePoint(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsSupplementaryCodePoint(ch);
    return NOERROR;
}

ECode CCharacter::IsTitleCase(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsTitleCase(ch);
    return NOERROR;
}

ECode CCharacter::IsUnicodeIdentifierStart(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsUnicodeIdentifierStart(ch);
    return NOERROR;
}

ECode CCharacter::IsUnicodeIdentifierPart(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsUnicodeIdentifierPart(ch);
    return NOERROR;
}

ECode CCharacter::IsJavaIdentifierStart(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsJavaIdentifierStart(ch);
    return NOERROR;
}

ECode CCharacter::IsJavaIdentifierPart(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsJavaIdentifierPart(ch);
    return NOERROR;
}

ECode CCharacter::IsUpperCase(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsUpperCase(ch);
    return NOERROR;
}

ECode CCharacter::IsValidCodePoint(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsValidCodePoint(ch);
    return NOERROR;
}

ECode CCharacter::IsWhitespace(
    /* [in] */ Char ch,
    /* [out] */ Boolean& result)
{
    result = Character::IsWhitespace(ch);
    return NOERROR;
}

ECode CCharacter::ToLowerCase(
    /* [in] */ Char ch,
    /* [out] */ Char& result)
{
    result = Character::ToLowerCase(ch);
    return NOERROR;
}

ECode CCharacter::ToUpperCase(
    /* [in] */ Char ch,
    /* [out] */ Char& result)
{
    result = Character::ToUpperCase(ch);
    return NOERROR;
}

ECode CCharacter::ToTitleCase(
    /* [in] */ Char ch,
    /* [out] */ Char& result)
{
    result = Character::ToTitleCase(ch);
    return NOERROR;
}

ECode CCharacter::ToString(
    /* [in] */ Char ch,
    /* [out] */ String& str)
{
    str = Character::ToString(ch);
    return NOERROR;
}

}  // namespace core
}  // namespace como
