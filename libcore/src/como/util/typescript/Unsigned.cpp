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

#include "como/util/typescript/Unsigned.h"

#include <string.h>

namespace como {
namespace util {
namespace typescript {

Integer ToUnsignedInteger(
    /* [in] */ Byte value)
{
    /**
     * A Byte is signed, so what is asked of the eight bits is the wider of
     * the two readings of them: the eight bits are kept, and the twenty-four
     * that a signed Byte would fill them out with are not.
     */
    return (Integer)value & 0xFF;
}

Integer ToUnsignedInteger(
    /* [in] */ Short value)
{
    return (Integer)value & 0xFFFF;
}

Long ToUnsignedLong(
    /* [in] */ Integer value)
{
    return (Long)value & 0xFFFFFFFFLL;
}

String ToUnsignedDecimal(
    /* [in] */ Long value)
{
    /**
     * The digits are made out of the pattern itself. These sixty-four bits
     * are the only ones COMO has no wider type for, so what stands between
     * the pattern and its digits is the pattern read as unsigned - which is
     * what copying the bytes into an unsigned place gives - and never a
     * floating point number, which would lose the last of the twenty digits.
     */
    unsigned long long bits;
    ::memcpy(&bits, &value, sizeof(bits));

    /**
     * Twenty digits is the most a sixty-four bit pattern can want, and one
     * more byte than that is what makes room for the byte that ends the text:
     * the digits are written backwards into the end of the buffer, so what
     * comes out is text + pos.
     */
    char text[22];
    Integer pos = 21;
    do {
        text[--pos] = (char)('0' + (Integer)(bits % 10));
        bits = bits / 10;
    } while (0 != bits);

    text[21] = '\0';
    return String(text + pos);
}

Boolean ParseUnsignedDecimal(
    /* [in] */ const String& text,
    /* [out] */ Long& value)
{
    const Integer length = text.GetLength();
    if (0 == length) {
        return false;
    }

    unsigned long long bits = 0;
    for (Integer i = 0;  i < length;  i++) {
        const Char c = text.GetChar(i);
        if ((c < U'0') || (c > U'9')) {
            return false;
        }

        const unsigned long long digit = (unsigned long long)(c - U'0');
        /**
         * Where the next digit would go is asked before it goes there: a
         * number that sixty-four bits do not hold is not a number this can
         * answer with, and a number that has been cut short to fit is worse
         * than no answer at all.
         */
        if (bits > (18446744073709551615ULL - digit) / 10ULL) {
            return false;
        }
        bits = bits * 10ULL + digit;
    }

    ::memcpy(&value, &bits, sizeof(value));
    return true;
}

} // namespace typescript
} // namespace util
} // namespace como
