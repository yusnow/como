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

#ifndef COMO_CORE_CCHARACTER_H_
#define COMO_CORE_CCHARACTER_H_

#include "como.core.ICharacter.h"
#include "como.core.CharacterStatic.Class.h"
#include "_como_core_CCharacter.h"
#include <comoobj.h>

namespace como {
namespace core {

/* The static members of java.lang.Character: the coclass serves this Class
 * interface alongside ICharacter, which is left with the constants. */
Coclass(CCharacter), public Object, public ICharacter,
    public CharacterStatic::Class {
public:
    COMO_INTERFACE_DECL();

    COMO_OBJECT_DECL();

    ECode Compare(
        /* [in] */ Char x,
        /* [in] */ Char y,
        /* [out] */ Integer& result) override;

    ECode Digit(
        /* [in] */ Char ch,
        /* [in] */ Integer radix,
        /* [out] */ Integer& value) override;

    ECode ForDigit(
        /* [in] */ Integer digit,
        /* [in] */ Integer radix,
        /* [out] */ Char& ch) override;

    ECode GetDirectionality(
        /* [in] */ Char ch,
        /* [out] */ Byte& directionality) override;

    ECode GetName(
        /* [in] */ Char ch,
        /* [out] */ String& name) override;

    ECode GetNumericValue(
        /* [in] */ Char ch,
        /* [out] */ Integer& value) override;

    ECode GetType(
        /* [in] */ Char ch,
        /* [out] */ Integer& type) override;

    ECode HashCode(
        /* [in] */ Char value,
        /* [out] */ Integer& hash) override;

    ECode IsAlphabetic(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsBmpCodePoint(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsDefined(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsDigit(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsIdeographic(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsIdentifierIgnorable(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsISOControl(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsLetter(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsLetterOrDigit(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsLowerCase(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsMirrored(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsSpaceChar(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsSupplementaryCodePoint(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsTitleCase(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsUnicodeIdentifierStart(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsUnicodeIdentifierPart(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsJavaIdentifierStart(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsJavaIdentifierPart(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsUpperCase(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsValidCodePoint(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode IsWhitespace(
        /* [in] */ Char ch,
        /* [out] */ Boolean& result) override;

    ECode ToLowerCase(
        /* [in] */ Char ch,
        /* [out] */ Char& result) override;

    ECode ToUpperCase(
        /* [in] */ Char ch,
        /* [out] */ Char& result) override;

    ECode ToTitleCase(
        /* [in] */ Char ch,
        /* [out] */ Char& result) override;

    ECode ToString(
        /* [in] */ Char ch,
        /* [out] */ String& str) override;
};

}  // namespace core
}  // namespace como

#endif  // COMO_CORE_CCHARACTER_H_
