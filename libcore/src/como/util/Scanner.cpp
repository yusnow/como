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
    if (mHasPending) {
        // What was held back is the beginning of this line.
        String held = mPending;
        std::string fromHeld = held.string();
        built += fromHeld;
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
        AppendOne(built, (Char)one);
    }
    line = String(built.c_str());
    if (Peek() == U'\n') {
        Take();
    }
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
