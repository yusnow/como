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

#include "como/util/Scanner.h"
#include "como/core/StringUtils.h"
#include <cstdlib>
#include <cstring>
#include <string>

using como::Char;

using como::core::E_NUMBER_FORMAT_EXCEPTION;
using como::core::StringUtils;
using como::util::E_NO_SUCH_ELEMENT_EXCEPTION;

namespace como {
namespace util {

namespace {

/** Appends one character to the text being built, in the encoding this tree
 * writes its texts in (UTF-8). */
void AppendOne(
    /* [in, out] */ std::string& out,
    /* [in] */ Char c)
{
    unsigned one = (unsigned)(int)c;
    if (one < 0x80) {
        out += (char)one;
    }
    else if (one < 0x800) {
        out += (char)(0xC0 | (one >> 6));
        out += (char)(0x80 | (one & 0x3F));
    }
    else if (one < 0x10000) {
        out += (char)(0xE0 | (one >> 12));
        out += (char)(0x80 | ((one >> 6) & 0x3F));
        out += (char)(0x80 | (one & 0x3F));
    }
    else {
        out += (char)(0xF0 | (one >> 18));
        out += (char)(0x80 | ((one >> 12) & 0x3F));
        out += (char)(0x80 | ((one >> 6) & 0x3F));
        out += (char)(0x80 | (one & 0x3F));
    }
}

}  // namespace


/** Whether the character is one a hexadecimal number is written with. */
Boolean IsAHexDigit258(
    /* [in] */ char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

/**
 * Whether java's Scanner would take the token as a number with a point in it.
 *
 * What is asked is the shape of the token and not whether it can be read at
 * all, because java gates nextDouble with a pattern of its own and the two do
 * not agree: a token with a d or an f on the end is a number to
 * Double.parseDouble and not to java's Scanner (1d is refused there), and a
 * hexadecimal one is a number to it only when it carries a point and a binary
 * exponent - 0x1.0p3 is taken, 0x1p3 and 0x10 are not.
 */
Boolean IsANumberToken258(
    /* [in] */ const String& token)
{
    const char* text = token.string();
    if (nullptr == text) {
        return false;
    }
    Integer at = 0;
    if (text[at] == '+' || text[at] == '-') {
        at++;
    }
    if (strcmp(text + at, "NaN") == 0 || strcmp(text + at, "Infinity") == 0) {
        return true;
    }
    if (text[at] == '0' && (text[at + 1] == 'x' || text[at + 1] == 'X')) {
        Integer i = at + 2;
        Integer digits = 0;
        Boolean dot = false;
        while (IsAHexDigit258(text[i])) {
            i++;
            digits++;
        }
        if (text[i] == '.') {
            dot = true;
            i++;
            while (IsAHexDigit258(text[i])) {
                i++;
                digits++;
            }
        }
        if (!dot || (digits == 0)) {
            return false;
        }
        if (text[i] != 'p' && text[i] != 'P') {
            return false;
        }
        i++;
        if (text[i] == '+' || text[i] == '-') {
            i++;
        }
        Integer exponent = 0;
        while (text[i] >= '0' && text[i] <= '9') {
            i++;
            exponent++;
        }
        return (text[i] == '\0') && (exponent > 0);
    }
    Integer i = at;
    Integer digits = 0;
    while (text[i] >= '0' && text[i] <= '9') {
        i++;
        digits++;
    }
    if (text[i] == '.') {
        i++;
        while (text[i] >= '0' && text[i] <= '9') {
            i++;
            digits++;
        }
    }
    if (digits == 0) {
        return false;
    }
    if (text[i] == 'e' || text[i] == 'E') {
        i++;
        if (text[i] == '+' || text[i] == '-') {
            i++;
        }
        Integer exponent = 0;
        while (text[i] >= '0' && text[i] <= '9') {
            i++;
            exponent++;
        }
        if (exponent == 0) {
            return false;
        }
    }
    return text[i] == '\0';
}

Scanner::Scanner(
    /* [in] */ IReader* source)
    : mSource(source)
{}

Boolean Scanner::IsSpace(
    /* [in] */ Integer c)
{
    // What java calls whitespace when no delimiter of its own is given.
    return c == U' ' || c == U'\t' || c == U'\n' || c == U'\r'
            || c == U'\f' || c == 0x0B;
}

Integer Scanner::Peek()
{
    if (mClosed) {
        return -1;
    }
    if (mHeld == -2) {
        Integer c = -1;
        if (mSource != nullptr) {
            if (FAILED(mSource->Read(c))) {
                c = -1;
            }
        }
        mHeld = (c < 0) ? -1 : c;
        if (mHeld < 0) {
            mAtEnd = true;
        }
    }
    return mHeld;
}

Integer Scanner::Take()
{
    Integer c = Peek();
    mHeld = -2;
    return c;
}

void Scanner::SkipSpace()
{
    while (Peek() >= 0 && IsSpace(Peek())) {
        Take();
    }
}

void Scanner::HoldToken()
{
    if (mHasPending) {
        return;
    }
    SkipSpace();
    if (Peek() < 0) {
        mPending = String("");
        mHasPending = false;
        return;
    }
    std::string built;
    while (Peek() >= 0 && !IsSpace(Peek())) {
        AppendOne(built, (Char)Take());
    }
    mPending = String(built.c_str());
    mHasPending = true;
}

Boolean Scanner::HasNext()
{
    HoldToken();
    return mHasPending;
}

ECode Scanner::Next(
    /* [out] */ String& token)
{
    // A scanner that has been closed answers IllegalStateException for
    // every question about what stands ahead (java's ensureOpen, B256).
    if (mClosed) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    token = String("");
    HoldToken();
    if (!mHasPending) {
        // Nothing stands ahead, which is what java answers NoSuchElement.
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    token = mPending;
    mPending = String("");
    mHasPending = false;
    return NOERROR;
}

ECode Scanner::NextLine(
    /* [out] */ String& line)
{
    // A scanner that has been closed answers IllegalStateException for
    // every question about what stands ahead (java's ensureOpen, B256).
    if (mClosed) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    line = String("");
    // What was read ahead belongs to the line being read: a token held back
    // stands before whatever is left of the line.
    std::string built;
    // Whether any of the line was there at all. A line that is empty is still
    // a line - a line ending with nothing in front of it is one - but an input
    // that has run out has no line left in it, and asking for one is java's
    // NoSuchElementException rather than an empty answer (B271).
    Boolean something = false;
    if (mHasPending) {
        // What was held back is the beginning of this line.
        String held = mPending;
        std::string fromHeld = held.string();
        built += fromHeld;
        something = true;
        mPending = String("");
        mHasPending = false;
    }
    while (Peek() >= 0 && Peek() != U'\n') {
        Integer one = Take();
        if (one == U'\r') {
            // A line ending written the other way is not part of the line.
            if (Peek() == U'\n') {
                Take();
            }
            line = String(built.c_str());
            return NOERROR;
        }
        something = true;
        AppendOne(built, (Char)one);
    }
    if (Peek() == U'\n') {
        // A line ending ends the line even when nothing stood in front of it:
        // that is an empty line, and it is an answer.
        Take();
        line = String(built.c_str());
        return NOERROR;
    }
    if (!something) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    line = String(built.c_str());
    return NOERROR;
}

Boolean Scanner::HasNextInt()
{
    HoldToken();
    if (!mHasPending) {
        return false;
    }
    Integer value = 0;
    return SUCCEEDED(StringUtils::ParseInteger(mPending, value));
}

ECode Scanner::NextInt(
    /* [out] */ Integer& value)
{
    // A scanner that has been closed answers IllegalStateException for
    // every question about what stands ahead (java's ensureOpen, B256).
    if (mClosed) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    value = 0;
    HoldToken();
    if (!mHasPending) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    String token = mPending;
    ECode ec = StringUtils::ParseInteger(token, value);
    if (FAILED(ec)) {
        // What is not the number it was asked for is not taken: the token
        // stands where it was, the way java leaves a mismatched token.
        return E_NUMBER_FORMAT_EXCEPTION;
    }
    mPending = String("");
    mHasPending = false;
    return NOERROR;
}

Boolean Scanner::HasNextLong()
{
    HoldToken();
    if (!mHasPending) {
        return false;
    }
    Long value = 0;
    return SUCCEEDED(StringUtils::ParseLong(mPending, value));
}

ECode Scanner::NextLong(
    /* [out] */ Long& value)
{
    // A scanner that has been closed answers IllegalStateException for
    // every question about what stands ahead (java's ensureOpen, B256).
    if (mClosed) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    value = 0;
    HoldToken();
    if (!mHasPending) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    ECode ec = StringUtils::ParseLong(mPending, value);
    if (FAILED(ec)) {
        return E_NUMBER_FORMAT_EXCEPTION;
    }
    mPending = String("");
    mHasPending = false;
    return NOERROR;
}

Boolean Scanner::HasNextDouble()
{
    HoldToken();
    if (!mHasPending) {
        return false;
    }
    if (!IsANumberToken258(mPending)) {
        // What java's pattern would not take is not a number ahead of it,
        // whatever Double.parseDouble would make of it.
        return false;
    }
    Double value = 0;
    return SUCCEEDED(StringUtils::ParseDouble(mPending, value));
}

ECode Scanner::NextDouble(
    /* [out] */ Double& value)
{
    // A scanner that has been closed answers IllegalStateException for
    // every question about what stands ahead (java's ensureOpen, B256).
    if (mClosed) {
        return como::core::E_ILLEGAL_STATE_EXCEPTION;
    }
    value = 0;
    HoldToken();
    if (!mHasPending) {
        return E_NO_SUCH_ELEMENT_EXCEPTION;
    }
    if (!IsANumberToken258(mPending)) {
        return E_NUMBER_FORMAT_EXCEPTION;
    }
    ECode ec = StringUtils::ParseDouble(mPending, value);
    if (FAILED(ec)) {
        return E_NUMBER_FORMAT_EXCEPTION;
    }
    mPending = String("");
    mHasPending = false;
    return NOERROR;
}

void Scanner::Close()
{
    if (mClosed) {
        return;
    }
    mClosed = true;
    if (mSource != nullptr) {
        mSource->Close();
    }
}

Boolean Scanner::IsClosed() const
{
    return mClosed;
}

}  // namespace util
}  // namespace como
