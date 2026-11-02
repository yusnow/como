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

#ifndef COMO_UTIL_SCANNER_H_
#define COMO_UTIL_SCANNER_H_

#include "como.io.IReader.h"

namespace como {
namespace util {

using como::io::IReader;

/**
 * What reads tokens, numbers and lines out of a reader, the counterpart of
 * java's Scanner: what stands between two runs of whitespace is a token, and
 * what a token holds may be asked for as a number.
 *
 * What is not done here, told straight: java's Scanner is driven by regular
 * expressions (the delimiter and every hasNext/next that takes a pattern), and
 * this one splits on whitespace alone. What is answered of a token that is not
 * a number is E_NUMBER_FORMAT_EXCEPTION - java answers InputMismatchException
 * there, and a mismatch is a token that is not the number it was asked for.
 */
class COM_PUBLIC Scanner
{
public:
    explicit Scanner(
        /* [in] */ IReader* source);

    ~Scanner() = default;

    /**
     * Answers whether another token stands ahead, which is asked without
     * taking it.
     */
    Boolean HasNext();

    /**
     * Answers the token ahead and takes it, or E_NO_SUCH_ELEMENT_EXCEPTION
     * when nothing stands ahead.
     */
    ECode Next(
        /* [out] */ String& token);

    /**
     * Answers what stands from where the reading is to the end of the line,
     * the line ending not included; what is taken when the reading already
     * stands at a line end is the empty line.
     */
    ECode NextLine(
        /* [out] */ String& line);

    /** Answers whether the token ahead is a whole number. */
    Boolean HasNextInt();

    /**
     * Answers the whole number the token ahead holds and takes it.
     *
     * Returns E_NO_SUCH_ELEMENT_EXCEPTION when nothing stands ahead, and
     * E_NUMBER_FORMAT_EXCEPTION when what stands is not a whole number.
     */
    ECode NextInt(
        /* [out] */ Integer& value);

    /** Answers whether the token ahead is a whole number of the wider kind. */
    Boolean HasNextLong();

    /** Answers the wider whole number the token ahead holds and takes it. */
    ECode NextLong(
        /* [out] */ Long& value);

    /** Answers whether the token ahead is a number with a point in it. */
    Boolean HasNextDouble();

    /** Answers the number with a point that the token ahead holds and takes
     * it. */
    ECode NextDouble(
        /* [out] */ Double& value);

    /** Lets go of the reader this scanner reads from. */
    void Close();

    /** Answers whether this scanner was closed. */
    Boolean IsClosed() const;

private:
    /** The character ahead, without taking it; -1 at the end. */
    Integer Peek();

    /** Takes the character ahead. */
    Integer Take();

    /** Skips the whitespace that stands before the next token. */
    void SkipSpace();

    /** Whether the character given stands between tokens, which is what java
     * answers for whitespace with no pattern of its own. */
    static Boolean IsSpace(
        /* [in] */ Integer c);

    /** Reads the token ahead into the place held for it, if it is not there
     * yet. */
    void HoldToken();

    AutoPtr<IReader> mSource;

    /** The character read ahead of its use, or -2 when none is. */
    Integer mHeld = -2;

    /** The token read ahead, when there is one. */
    String mPending;

    /** Whether a token stands in mPending. */
    Boolean mHasPending = false;

    /** Whether the end of what is read was reached. */
    Boolean mAtEnd = false;

    Boolean mClosed = false;
};

}  // namespace util
}  // namespace como

#endif  // COMO_UTIL_SCANNER_H_
