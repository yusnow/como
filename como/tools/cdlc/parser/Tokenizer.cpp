//=========================================================================
// Copyright (C) 2018 The C++ Component Model(COMO) Open Source Project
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

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include "parser/Tokenizer.h"
#include "util/StringBuilder.h"

namespace cdlc {

void Tokenizer::SetupKeywords()
{
    mKeywords["Array"] = Token::ARRAY;
    mKeywords["Boolean"] = Token::BOOLEAN;
    mKeywords["Byte"] = Token::BYTE;
    mKeywords["callee"] = Token::CALLEE;
    mKeywords["Char"] = Token::CHAR;
    mKeywords["coclass"] = Token::COCLASS;
    mKeywords["CoclassID"] = Token::COCLASSID;
    mKeywords["ComponentID"] = Token::COMPONENTID;
    mKeywords["const"] = Token::CONST;
    mKeywords["Constructor"] = Token::CONSTRUCTOR;
    mKeywords["delete"] = Token::DELETE;
    mKeywords["description"] = Token::DESCRIPTION;
    mKeywords["Double"] = Token::DOUBLE;
    mKeywords["ECode"] = Token::ECODE;
    mKeywords["enum"] = Token::ENUM;
    mKeywords["false"] = Token::FALSE;
    mKeywords["Float"] = Token::FLOAT;
    mKeywords["HANDLE"] = Token::HANDLE;
    mKeywords["in"] = Token::IN;
    mKeywords["include"] = Token::INCLUDE;
    mKeywords["import"] = Token::IMPORT;
    mKeywords["Integer"] = Token::INTEGER;
    mKeywords["interface"] = Token::INTERFACE;
    mKeywords["InterfaceID"] = Token::INTERFACEID;
    mKeywords["Long"] = Token::LONG;
    mKeywords["module"] = Token::MODULE;
    mKeywords["namespace"] = Token::NAMESPACE;
    mKeywords["nullptr"] = Token::NULLPTR;
    mKeywords["out"] = Token::OUT;
    mKeywords["Short"] = Token::SHORT;
    mKeywords["String"] = Token::STRING;
    mKeywords["Triple"] = Token::TRIPLE;
    mKeywords["true"] = Token::TRUE;
    mKeywords["TypeKind"] = Token::TYPEKIND;
    mKeywords["uri"] = Token::URI;
    mKeywords["uuid"] = Token::UUID;
    mKeywords["version"] = Token::VERSION;
    mKeywords["FuncSafetySetting"] = Token::FUNCTION_SAFETY_SETTING;
}

TokenInfo Tokenizer::PeekToken(
    /* [in] */ Token expectedToken)
{
    if (mPeeked) {
        if (mExpectedToken == expectedToken) {
            return mCurrentTokenInfo;
        }
        mReader->Reset();
    }

    mReader->Mark();
    mPeeked = true;
    mExpectedToken = expectedToken;
    return ReadToken(expectedToken);
}

TokenInfo Tokenizer::GetToken(
    /* [in] */ Token expectedToken)
{
    if (mPeeked) {
        mPeeked = false;
        if (mExpectedToken == expectedToken) {
            return mCurrentTokenInfo;
        }
        mReader->Reset();
    }

    return ReadToken(expectedToken);
}

TokenInfo Tokenizer::ReadToken(
    /* [in] */ Token expectedToken)
{
    while ((! mReader->IsEof()) && IsSpace(mReader->PeekChar())) {
        mReader->GetChar();
    }

    int lineNo = mReader->GetCurrentLineNumber();
    int columnNo = mReader->GetCurrentColumnNumber();

    while (! mReader->IsEof()) {
        lineNo = mReader->GetCurrentLineNumber();
        columnNo = mReader->GetCurrentColumnNumber();
        char c = mReader->GetChar();
        if (c == Token2Char(expectedToken)) {
            TokenInfo tokenInfo(expectedToken,
                                mReader->GetCurrentFilePath(),
                                lineNo, columnNo);
            mCurrentTokenInfo = std::move(tokenInfo);
            return mCurrentTokenInfo;
        }
        else if (IsSpace(c)) {
            continue;
        }
        else if ((c == '_') || IsAlphabet(c)) {
            TokenInfo tokenInfo = ReadIdentifier(c);
            tokenInfo.mTokenFilePath = mReader->GetCurrentFilePath();
            tokenInfo.mTokenLineNo = lineNo;
            tokenInfo.mTokenColumnNo = columnNo;
            mCurrentTokenInfo = std::move(tokenInfo);
            return mCurrentTokenInfo;
        }
        else if (IsDecimalDigital(c)) {
            TokenInfo tokenInfo = ReadNumber(c);
            tokenInfo.mTokenFilePath = mReader->GetCurrentFilePath();
            tokenInfo.mTokenLineNo = lineNo;
            tokenInfo.mTokenColumnNo = columnNo;
            mCurrentTokenInfo = std::move(tokenInfo);
            return mCurrentTokenInfo;
        }
        switch (c) {
            case '<': {
                if (mReader->PeekChar() == '<') {
                    mReader->GetChar();
                    TokenInfo tokenInfo(Token::SHIFT_LEFT,
                                        mReader->GetCurrentFilePath(),
                                        lineNo, columnNo);
                    mCurrentTokenInfo = std::move(tokenInfo);
                    return mCurrentTokenInfo;
                }
                TokenInfo tokenInfo(Token::ANGLE_BRACKETS_OPEN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '>': {
                if (mReader->PeekChar() == '>') {
                    mReader->GetChar();
                    if (mReader->PeekChar() == '>') {
                        mReader->GetChar();
                        TokenInfo tokenInfo(Token::SHIFT_RIGHT_UNSIGNED,
                                            mReader->GetCurrentFilePath(),
                                            lineNo, columnNo);
                        mCurrentTokenInfo = std::move(tokenInfo);
                        return mCurrentTokenInfo;
                    }
                    TokenInfo tokenInfo(Token::SHIFT_RIGHT,
                                        mReader->GetCurrentFilePath(),
                                        lineNo, columnNo);
                    mCurrentTokenInfo = std::move(tokenInfo);
                    return mCurrentTokenInfo;
                }
                TokenInfo tokenInfo(Token::ANGLE_BRACKETS_CLOSE,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '=': {
                TokenInfo tokenInfo(Token::ASSIGNMENT,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '*': {
                TokenInfo tokenInfo(Token::ASTERISK,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '{': {
                TokenInfo tokenInfo(Token::BRACES_OPEN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '}': {
                TokenInfo tokenInfo(Token::BRACES_CLOSE,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '[': {
                TokenInfo tokenInfo(Token::BRACKETS_OPEN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case ']': {
                TokenInfo tokenInfo(Token::BRACKETS_CLOSE,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case ':': {
                TokenInfo tokenInfo(Token::COLON,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case ',': {
                TokenInfo tokenInfo(Token::COMMA,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '/': {
                if (mReader->PeekChar() == '/') {
                    TokenInfo tokenInfo = ReadLineComment(c);
                    tokenInfo.mTokenFilePath = mReader->GetCurrentFilePath();
                    tokenInfo.mTokenLineNo = lineNo;
                    tokenInfo.mTokenColumnNo = columnNo;
                    mCurrentTokenInfo = std::move(tokenInfo);

                    if ((Token::FRAMAC_BLOCK == expectedToken) &&
                                    (tokenInfo.mToken == Token::FRAMAC_BLOCK)) {
                        return mCurrentTokenInfo;
                    }
                    continue;
                }
                else if (mReader->PeekChar() == '*') {
                    TokenInfo tokenInfo = ReadBlockComment(c);
                    tokenInfo.mTokenFilePath = mReader->GetCurrentFilePath();
                    tokenInfo.mTokenLineNo = lineNo;
                    tokenInfo.mTokenColumnNo = columnNo;
                    mCurrentTokenInfo = std::move(tokenInfo);

                    if ((Token::FRAMAC_BLOCK == expectedToken) &&
                                    (tokenInfo.mToken == Token::FRAMAC_BLOCK)) {
                        return mCurrentTokenInfo;
                    }
                    continue;
                }
                TokenInfo tokenInfo(Token::DIVIDE,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '"': {
                TokenInfo tokenInfo = ReadStringLiteral(c);
                tokenInfo.mTokenFilePath = mReader->GetCurrentFilePath();
                tokenInfo.mTokenLineNo = lineNo;
                tokenInfo.mTokenColumnNo = columnNo;
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '-': {
                TokenInfo tokenInfo(Token::MINUS,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '(': {
                TokenInfo tokenInfo(Token::PARENTHESES_OPEN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case ')': {
                TokenInfo tokenInfo(Token::PARENTHESES_CLOSE,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '.': {
                if (IsDecimalDigital(mReader->PeekChar())) {
                    // ".5" is a floating point literal in C++
                    TokenInfo tokenInfo = ReadNumber(c);
                    tokenInfo.mTokenFilePath = mReader->GetCurrentFilePath();
                    tokenInfo.mTokenLineNo = lineNo;
                    tokenInfo.mTokenColumnNo = columnNo;
                    mCurrentTokenInfo = std::move(tokenInfo);
                    return mCurrentTokenInfo;
                }
                TokenInfo tokenInfo(Token::PERIOD,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '\'': {
                TokenInfo tokenInfo = ReadCharacter(c);
                tokenInfo.mTokenFilePath = mReader->GetCurrentFilePath();
                tokenInfo.mTokenLineNo = lineNo;
                tokenInfo.mTokenColumnNo = columnNo;
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case ';': {
                TokenInfo tokenInfo(Token::SEMICOLON,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '&': {
                TokenInfo tokenInfo(Token::AMPERSAND,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '~': {
                TokenInfo tokenInfo(Token::COMPLIMENT,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '^': {
                TokenInfo tokenInfo(Token::EXCLUSIVE_OR,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '|': {
                TokenInfo tokenInfo(Token::INCLUSIVE_OR,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '%': {
                TokenInfo tokenInfo(Token::MODULO,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '!': {
                TokenInfo tokenInfo(Token::NOT,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            case '+': {
                TokenInfo tokenInfo(Token::PLUS,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            default: {
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
        }
    }
    TokenInfo tokenInfo(Token::END_OF_FILE,
                        mReader->GetCurrentFilePath(),
                        lineNo, columnNo);
    mCurrentTokenInfo = std::move(tokenInfo);
    return mCurrentTokenInfo;
}

TokenInfo Tokenizer::ReadUuidNumberToken()
{
    static constexpr int SEGMENT_1 = 0;
    static constexpr int SEGMENT_2 = 1;
    static constexpr int SEGMENT_3 = 2;
    static constexpr int SEGMENT_4 = 3;
    static constexpr int SEGMENT_5 = 4;

    StringBuilder builder;

    while ((! mReader->IsEof()) && IsSpace(mReader->PeekChar())) {
        mReader->GetChar();
    }

    int lineNo = mReader->GetCurrentLineNumber();
    int columnNo = mReader->GetCurrentColumnNumber();

    int state = SEGMENT_1;
    int index = 0;
    while (! mReader->IsEof()) {
        char c = mReader->PeekChar();
        index++;
        if (state == SEGMENT_1) {
            if (c == '-') {
                if (index == 9) {
                    mReader->GetChar();
                    builder.Append(c);
                    state = SEGMENT_2;
                    index = 0;
                    continue;
                }
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            else if (IsHexDigital(c)) {
                if (index <= 8) {
                    mReader->GetChar();
                    builder.Append(c);
                    continue;
                }
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            else {
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
        }
        else if (state == SEGMENT_2) {
            if (c == '-') {
                if (index == 5) {
                    mReader->GetChar();
                    builder.Append(c);
                    state = SEGMENT_3;
                    index = 0;
                    continue;
                }
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            else if (IsHexDigital(c)) {
                if (index <= 4) {
                    mReader->GetChar();
                    builder.Append(c);
                    continue;
                }
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            else {
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
        }
        else if (state == SEGMENT_3) {
            if (c == '-') {
                if (index == 5) {
                    mReader->GetChar();
                    builder.Append(c);
                    state = SEGMENT_4;
                    index = 0;
                    continue;
                }
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            else if (IsHexDigital(c)) {
                if (index <= 4) {
                    mReader->GetChar();
                    builder.Append(c);
                    continue;
                }
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            else {
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
        }
        else if (state == SEGMENT_4) {
            if (c == '-') {
                if (index == 5) {
                    mReader->GetChar();
                    builder.Append(c);
                    state = SEGMENT_5;
                    index = 0;
                    continue;
                }
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            else if (IsHexDigital(c)) {
                if (index <= 4) {
                    mReader->GetChar();
                    builder.Append(c);
                    continue;
                }
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            else {
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
        }
        else if (state == SEGMENT_5) {
            if (IsHexDigital(c)) {
                if (index <= 12) {
                    mReader->GetChar();
                    builder.Append(c);
                    continue;
                }
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
            else {
                if (index >= 13) {
                    TokenInfo tokenInfo(Token::UUID_NUMBER,
                                        mReader->GetCurrentFilePath(),
                                        lineNo, columnNo);
                    tokenInfo.mStringValue = builder.ToString();
                    mCurrentTokenInfo = std::move(tokenInfo);
                    return mCurrentTokenInfo;
                }
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
        }
    }
    TokenInfo tokenInfo(Token::END_OF_FILE,
                        mReader->GetCurrentFilePath(),
                        lineNo, columnNo);
    mCurrentTokenInfo = std::move(tokenInfo);
    return mCurrentTokenInfo;
}

TokenInfo Tokenizer::ReadVersionNumberToken()
{
    static constexpr int SEGMENT_1 = 0;
    static constexpr int SEGMENT_2 = 1;
    static constexpr int SEGMENT_3 = 2;
    static constexpr int SEGMENT_4 = 3;
    static constexpr int SEGMENT_5 = 4;

    StringBuilder builder;

    while ((! mReader->IsEof()) && IsSpace(mReader->PeekChar())) {
        mReader->GetChar();
    }

    int lineNo = mReader->GetCurrentLineNumber();
    int columnNo = mReader->GetCurrentColumnNumber();

    int state = SEGMENT_1;
    while (! mReader->IsEof()) {
        char c = mReader->PeekChar();
        if (state == SEGMENT_1) {
            if (IsDecimalDigital(c)) {
                mReader->GetChar();
                builder.Append(c);
                continue;
            }
            else if (c == '.') {
                mReader->GetChar();
                builder.Append(c);
                state = SEGMENT_2;
                continue;
            }
            else {
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
        }
        else if (state == SEGMENT_2) {
            if (IsDecimalDigital(c)) {
                mReader->GetChar();
                builder.Append(c);
                continue;
            }
            else if (c == '.') {
                mReader->GetChar();
                builder.Append(c);
                state = SEGMENT_3;
                continue;
            }
            else {
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
        }
        else if (state == SEGMENT_3) {
            if (IsDecimalDigital(c)) {
                mReader->GetChar();
                builder.Append(c);
                continue;
            }
            else {
                TokenInfo tokenInfo(Token::VERSION_NUMBER,
                                    mReader->GetCurrentFilePath(),
                                    lineNo, columnNo);
                tokenInfo.mStringValue = builder.ToString();
                mCurrentTokenInfo = std::move(tokenInfo);
                return mCurrentTokenInfo;
            }
        }
    }
    TokenInfo tokenInfo(Token::END_OF_FILE,
                        mReader->GetCurrentFilePath(),
                        lineNo, columnNo);
    mCurrentTokenInfo = std::move(tokenInfo);
    return mCurrentTokenInfo;
}

TokenInfo Tokenizer::ReadIdentifier(
    /* [in] */ char c)
{
    StringBuilder builder;

    builder.Append(c);
    while (! mReader->IsEof()) {
        c = mReader->PeekChar();
        if ((c == '_') || IsAlphabet(c) || IsDecimalDigital(c)) {
            mReader->GetChar();
            builder.Append(c);
            continue;
        }
        else if (c == ':') {
            mReader->GetChar();
            if (mReader->PeekChar() == ':') {
                mReader->GetChar();
                builder.Append("::");
                continue;
            }
            else {
                mReader->UnGetChar();
            }
        }
        break;
    }
    String id = builder.ToString();
    Token token = mKeywords[id];
    if (token == Token::UNKNOWN) {
        TokenInfo tokenInfo(Token::IDENTIFIER,
                            mReader->GetCurrentFilePath());
        tokenInfo.mStringValue = id;
        return tokenInfo;
    }
    TokenInfo tokenInfo(token,
                        mReader->GetCurrentFilePath());
    return tokenInfo;
}

/**
 * Reinterpret the low "bits" bits of "value" as a signed number, the way a two's
 * complement machine does. COMO has no unsigned type, so this is how a
 * hexadecimal, octal or binary literal becomes an Integer or a Long.
 */
static long long int SignExtend(
    /* [in] */ unsigned long long int value,
    /* [in] */ int bits)
{
    unsigned long long int mask = (64 == bits)
            ? 0xFFFFFFFFFFFFFFFFULL
            : ((1ULL << bits) - 1);
    unsigned long long int narrowed = value & mask;
    unsigned long long int signBit = 1ULL << (bits - 1);

    if (narrowed < signBit) {
        return (long long int)narrowed;
    }
    return -(long long int)((~narrowed) & mask) - 1;
}

TokenInfo Tokenizer::ReadNumber(
    /* [in] */ char c)
{
    static constexpr int INTEGER_PART = 0;
    static constexpr int FRACTION_PART = 1;
    static constexpr int EXPONENT_PART = 2;

    StringBuilder text;      // the literal as written, digit separators included
    StringBuilder digits;    // the same literal without the digit separators

    bool isFloatingPoint = ('.' == c);

    /**
     * C++ gives a floating point literal the "double" type unless it carries
     * the "f" suffix, and gives an integral literal the "int" type unless its
     * value does not fit into 32 bits or it carries the "l" suffix.
     */
    int bit = isFloatingPoint ? 64 : 32;
    int radix = 10;
    int state = isFloatingPoint ? FRACTION_PART : INTEGER_PART;
    bool scientificNotation = false;
    bool unsignedSuffix = false;
    bool longDoubleSuffix = false;
    bool has64BitSuffix = false;
    bool hasDigitAfterPrefix = false;
    bool hasExponentSign = false;

    text.Append(c);
    digits.Append(c);

    if (INTEGER_PART == state) {
        if ('0' == c) {
            char next = mReader->PeekChar();
            if (('x' == next) || ('X' == next)) {
                mReader->GetChar();
                text.Append(next);
                digits.Append(next);
                radix = 16;
            }
            else if (('b' == next) || ('B' == next)) {
                mReader->GetChar();
                text.Append(next);
                digits.Append(next);
                radix = 2;
            }
            else if (('.' == next) || ('e' == next) || ('E' == next)) {
                // "0.5" and "0e3" are decimal floating point literals, not octal
                radix = 10;
            }
            else {
                radix = 8;
            }
        }
    }

    // A hexadecimal or a binary literal must have at least one digit
    bool requiresDigitAfterPrefix = (16 == radix) || (2 == radix);

    while (! mReader->IsEof()) {
        char n = mReader->PeekChar();

        // C++14 digit separators: "1'000", "0x1'8p3", "1'000.5", "1e1'0"
        if ('\'' == n) {
            mReader->GetChar();
            char afterSeparator = mReader->PeekChar();
            int separatorRadix = (EXPONENT_PART == state) ? 10 : radix;
            if ((! mReader->IsEof()) &&
                        IsDigitOfRadix(afterSeparator, separatorRadix)) {
                text.Append(n);
                continue;
            }
            mReader->UnGetChar();
            break;
        }

        if (((INTEGER_PART == state) || (FRACTION_PART == state)) &&
                                    IsDigitOfRadix(n, radix)) {
            mReader->GetChar();
            text.Append(n);
            digits.Append(n);
            hasDigitAfterPrefix = true;
            continue;
        }

        if ((INTEGER_PART == state) && ('.' == n) &&
                                    ((10 == radix) || (16 == radix))) {
            mReader->GetChar();
            text.Append(n);
            digits.Append(n);
            state = FRACTION_PART;
            continue;
        }

        if (((INTEGER_PART == state) || (FRACTION_PART == state)) &&
                (((10 == radix) && (('e' == n) || ('E' == n))) ||
                 ((16 == radix) && (('p' == n) || ('P' == n))))) {
            mReader->GetChar();
            text.Append(n);
            digits.Append(n);
            state = EXPONENT_PART;
            scientificNotation = true;
            continue;
        }

        if (EXPONENT_PART == state) {
            if (((('+' == n) || ('-' == n))) && (! hasExponentSign)) {
                mReader->GetChar();
                text.Append(n);
                digits.Append(n);
                hasExponentSign = true;
                continue;
            }
            if (IsDecimalDigital(n)) {
                mReader->GetChar();
                text.Append(n);
                digits.Append(n);
                continue;
            }
        }

        if (INTEGER_PART == state) {
            if (('l' == n) || ('L' == n)) {
                mReader->GetChar();
                text.Append(n);
                has64BitSuffix = true;
                // "ll" / "LL" / "lL" / "Ll"
                if (! mReader->IsEof()) {
                    char second = mReader->PeekChar();
                    if (('l' == second) || ('L' == second)) {
                        mReader->GetChar();
                        text.Append(second);
                    }
                }
                // "1lu" / "1llu"
                if (! mReader->IsEof()) {
                    char third = mReader->PeekChar();
                    if (('u' == third) || ('U' == third)) {
                        mReader->GetChar();
                        text.Append(third);
                        unsignedSuffix = true;
                    }
                }
            }
            else if (('u' == n) || ('U' == n)) {
                mReader->GetChar();
                text.Append(n);
                unsignedSuffix = true;
                // "1ul" / "1ull"
                if (! mReader->IsEof()) {
                    char second = mReader->PeekChar();
                    if (('l' == second) || ('L' == second)) {
                        mReader->GetChar();
                        text.Append(second);
                        has64BitSuffix = true;
                        if (! mReader->IsEof()) {
                            char third = mReader->PeekChar();
                            if (('l' == third) || ('L' == third)) {
                                mReader->GetChar();
                                text.Append(third);
                            }
                        }
                    }
                }
            }
            break;
        }

        if ((FRACTION_PART == state) || (EXPONENT_PART == state)) {
            if (('f' == n) || ('F' == n)) {
                mReader->GetChar();
                text.Append(n);
                bit = 32;
                break;
            }
            if (('l' == n) || ('L' == n)) {
                mReader->GetChar();
                text.Append(n);
                longDoubleSuffix = true;
                break;
            }
            if (('d' == n) || ('D' == n)) {
                // COMO extension: an explicit "double" suffix
                mReader->GetChar();
                text.Append(n);
                bit = 64;
                break;
            }
            break;
        }
    }

    String literal = text.ToString();
    String valueText = digits.ToString();

    if ((INTEGER_PART == state) && (! isFloatingPoint)) {
        bool outOfRange = false;
        bool malformedNumber = requiresDigitAfterPrefix && (! hasDigitAfterPrefix);
        long long int value = 0;

        if (10 == radix) {
            errno = 0;
            value = strtoll(valueText.string(), nullptr, 10);
            outOfRange = (0 != errno);

            if ((0 == errno) &&
                        (has64BitSuffix ||
                         (value > INT32_MAX) || (value < INT32_MIN))) {
                // the value does not fit into an "Integer", or a Long is asked
                bit = 64;
            }
        }
        else {
            /**
             * COMO has no unsigned integral type, so a hexadecimal, octal or
             * binary literal is read as the bit pattern of the narrowest signed
             * type that can hold it: 0xffffffff is the Integer -1,
             * 0xfffffffffffffff0 the Long -16 and 0x8000000000000000 the most
             * negative Long. Only a value wider than 64 bits can not be
             * expressed.
             */
            const char* textToParse = valueText.string();
            if (2 == radix) {
                // strtoull() does not know the "0b" prefix, only "0x"
                textToParse += 2;
            }
            errno = 0;
            unsigned long long int unsignedValue =
                            strtoull(textToParse, nullptr, radix);
            if (0 != errno) {
                outOfRange = true;
            }
            else {
                bit = ((unsignedValue > 0xFFFFFFFFULL) || has64BitSuffix)
                        ? 64 : 32;
                value = SignExtend(unsignedValue, bit);
            }
        }

        TokenInfo tokenInfo(Token::NUMBER_INTEGRAL,
                            mReader->GetCurrentFilePath());
        tokenInfo.mStringValue = literal;
        tokenInfo.mIntegralValue = value;
        tokenInfo.mBit = bit;
        tokenInfo.mRadix = radix;
        tokenInfo.mUnsignedSuffix = unsignedSuffix;
        tokenInfo.mOutOfRange = outOfRange;
        tokenInfo.mMalformedNumber = malformedNumber;
        return tokenInfo;
    }
    else {
        TokenInfo tokenInfo(Token::NUMBER_FLOATINGPOINT,
                            mReader->GetCurrentFilePath());
        tokenInfo.mStringValue = literal;
        // A floating point literal must land in mFloatingPointValue; writing it
        // into mIntegralValue instead left every Double/Float constant (and any
        // expression built from them, such as `1.0 / 0.0`) evaluating to zero.
        tokenInfo.mFloatingPointValue = strtod(valueText.string(), nullptr);
        tokenInfo.mScientificNotation = scientificNotation;
        tokenInfo.mLongDoubleSuffix = longDoubleSuffix;
        tokenInfo.mMalformedNumber = requiresDigitAfterPrefix &&
                                                  (! hasDigitAfterPrefix);
        return tokenInfo;
    }
}

/**
 * Append a code point to a builder as UTF-8 bytes, so that "\u4e2d" ends up in
 * the string as the very same bytes the source text encoded char does.
 */
static void AppendCodePoint(
    /* [in] */ StringBuilder& builder,
    /* [in] */ int codePoint)
{
    if (codePoint < 0x80) {
        builder.Append((char)codePoint);
    }
    else if (codePoint < 0x800) {
        builder.Append((char)(0xc0 | (codePoint >> 6)));
        builder.Append((char)(0x80 | (codePoint & 0x3f)));
    }
    else if (codePoint < 0x10000) {
        builder.Append((char)(0xe0 | (codePoint >> 12)));
        builder.Append((char)(0x80 | ((codePoint >> 6) & 0x3f)));
        builder.Append((char)(0x80 | (codePoint & 0x3f)));
    }
    else {
        builder.Append((char)(0xf0 | (codePoint >> 18)));
        builder.Append((char)(0x80 | ((codePoint >> 12) & 0x3f)));
        builder.Append((char)(0x80 | ((codePoint >> 6) & 0x3f)));
        builder.Append((char)(0x80 | (codePoint & 0x3f)));
    }
}

TokenInfo Tokenizer::ReadCharacter(
    /* [in] */ char c)
{
    c = mReader->GetChar();

    if ('\'' == c) {
        TokenInfo tokenInfo(Token::CHARACTER,
                            mReader->GetCurrentFilePath());
        tokenInfo.mCharValue = 0;
        tokenInfo.mStringValue = "";
        return tokenInfo;
    }

    int value;
    if ('\\' == c) {
        value = ReadEscapeSequence();
        if (value < 0) {
            TokenInfo tokenInfo(Token::UNKNOWN,
                                mReader->GetCurrentFilePath());
            return tokenInfo;
        }
    }
    else {
        value = (unsigned char)c;
    }

    if (mReader->PeekChar() != '\'') {
        TokenInfo tokenInfo(Token::UNKNOWN,
                            mReader->GetCurrentFilePath());
        return tokenInfo;
    }

    mReader->GetChar();
    TokenInfo tokenInfo(Token::CHARACTER,
                        mReader->GetCurrentFilePath());
    tokenInfo.mCharValue = value;
    tokenInfo.mStringValue = ((32 <= value) && (value <= 126))
            ? String::Format("%c", (char)value)
            : String::Format("0x%x", value);
    return tokenInfo;
}

TokenInfo Tokenizer::ReadStringLiteral(
    /* [in] */ char c)
{
    StringBuilder builder;

    while (! mReader->IsEof()) {
        c = mReader->GetChar();
        if ('\\' == c) {
            int value = ReadEscapeSequence();
            if (value < 0) {
                TokenInfo tokenInfo(Token::UNKNOWN,
                                    mReader->GetCurrentFilePath());
                return tokenInfo;
            }
            AppendCodePoint(builder, value);
        }
        else if (c != '"') {
            builder.Append(c);
        }
        else {
            TokenInfo tokenInfo(Token::STRING_LITERAL,
                                mReader->GetCurrentFilePath());
            tokenInfo.mStringValue = builder.ToString();
            return tokenInfo;
        }
    }
    TokenInfo tokenInfo(Token::END_OF_FILE,
                        mReader->GetCurrentFilePath());
    return tokenInfo;
}

int Tokenizer::ReadEscapeSequence()
{
    if (mReader->IsEof()) {
        return -1;
    }

    char c = mReader->GetChar();
    switch (c) {
        case '\'': return '\'';
        case '"':  return '"';
        case '?':  return '?';
        case '\\': return '\\';
        case 'a':  return '\a';
        case 'b':  return '\b';
        case 'f':  return '\f';
        case 'n':  return '\n';
        case 'r':  return '\r';
        case 't':  return '\t';
        case 'v':  return '\v';
        case 'x': {
            int value = 0;
            int count = 0;
            while ((! mReader->IsEof()) && IsHexDigital(mReader->PeekChar()) &&
                                                            (count < 8)) {
                value = value * 16 + HexDigitalValue(mReader->GetChar());
                count++;
            }
            return (count > 0) ? value : -1;
        }
        case 'u':
            return ReadUnicodeEscapeSequence(4);
        case 'U':
            return ReadUnicodeEscapeSequence(8);
        default:
            return -1;
    }
}

int Tokenizer::ReadUnicodeEscapeSequence(
    /* [in] */ int digitCount)
{
    int value = 0;
    for (int i = 0;  i < digitCount;  i++) {
        if (mReader->IsEof() || (! IsHexDigital(mReader->PeekChar()))) {
            return -1;
        }
        value = value * 16 + HexDigitalValue(mReader->GetChar());
    }
    return value;
}

TokenInfo Tokenizer::ReadLineComment(
    /* [in] */ char c)
{
    StringBuilder builder;

    bool bFramaC = false;

    // skip "//"
    c = mReader->GetChar();

    if (! mReader->IsEof()) {
        c = mReader->GetChar();
        if ('@' != c) {
            builder.Append(c);
        }
        else {
            bFramaC = true;
        }
    }

    while (! mReader->IsEof()) {
        c = mReader->GetChar();
        if ('\n' == c) {
            break;
        }
        builder.Append(c);
    }

    if (bFramaC) {
        TokenInfo tokenInfo(Token::FRAMAC_BLOCK,
                            mReader->GetCurrentFilePath());
        tokenInfo.mStringValue = builder.ToString();
        return tokenInfo;
    }

    TokenInfo tokenInfo(Token::COMMENT_LINE,
                        mReader->GetCurrentFilePath());
    tokenInfo.mStringValue = builder.ToString();
    return tokenInfo;
}

TokenInfo Tokenizer::ReadBlockComment(
    /* [in] */ char c)
{
    StringBuilder builder;
    bool bFramaC = false;

    // skip "/*"
    c = mReader->GetChar();

    if (! mReader->IsEof()) {
        c = mReader->GetChar();
        if ('@' != c) {
            builder.Append(c);
        }
        else {
            bFramaC = true;
        }
    }

    while (! mReader->IsEof()) {
        c = mReader->GetChar();
        if ((c == '\\') && (! mReader->IsEof())) {
            builder.Append(c);
            c = mReader->GetChar();
            builder.Append(c);
            continue;
        }

        if ((c == '*') && (mReader->PeekChar() == '/')) {
            mReader->GetChar();
            // builder.Append("*/");
            break;
        }
        builder.Append(c);
    }

    if (bFramaC) {
        TokenInfo tokenInfo(Token::FRAMAC_BLOCK,
                            mReader->GetCurrentFilePath());
        tokenInfo.mStringValue = builder.ToString();
        return tokenInfo;
    }

    TokenInfo tokenInfo(Token::COMMENT_BLOCK,
                        mReader->GetCurrentFilePath());
    tokenInfo.mStringValue = builder.ToString();
    return tokenInfo;
}

void Tokenizer::SkipCurrentLine()
{
    while (! mReader->IsEof()) {
        if (mReader->GetChar() == '\n') {
            return;
        }
    }
}

} // namespace cdlc
