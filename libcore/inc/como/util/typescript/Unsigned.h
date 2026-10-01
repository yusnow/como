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

#ifndef COMO_UTIL_UNSIGNED_H_
#define COMO_UTIL_UNSIGNED_H_

#include <comosp.h>

namespace como {
namespace util {
namespace typescript {

/**
 * The mathematical value of a bit pattern, read as unsigned.
 *
 * COMO has no unsigned primitive types and gets none for this: a Byte, a
 * Short, an Integer and a Long are each of them a pattern of a fixed width,
 * and whether a pattern is read signed or unsigned is a question asked of it
 * rather than a second type it is kept in - which is how java.lang.Byte,
 * java.lang.Short and java.lang.Integer answer it as well.
 *
 * So the pattern 0xFF is a Byte, and that Byte is -1; ToUnsignedInteger is
 * what answers 255 for it. Four bytes of 0xFF are an Integer, and that
 * Integer is -1; ToUnsignedLong is what answers 4294967295 for it. Asking
 * for a wider type is what makes room for the answer: eight bits are held in
 * a Byte and read in an Integer, sixteen in a Short and read in an Integer,
 * thirty-two in an Integer and read in a Long.
 *
 * Sixty-four bits have no wider COMO type to be read in, so what is asked for
 * there is the decimal text of the number: ToUnsignedDecimal writes it and
 * ParseUnsignedDecimal reads it back, and neither of them goes anywhere near
 * a Double, so no digit of 18446744073709551615 is lost on the way.
 */

/**
 * Answers with the value of the eight bits of value read as unsigned: 0 to
 * 255, and 255 for the Byte -1.
 */
COM_PUBLIC Integer ToUnsignedInteger(
    /* [in] */ Byte value);

/**
 * Answers with the value of the sixteen bits of value read as unsigned: 0 to
 * 65535, and 65535 for the Short -1.
 */
COM_PUBLIC Integer ToUnsignedInteger(
    /* [in] */ Short value);

/**
 * Answers with the value of the thirty-two bits of value read as unsigned: 0
 * to 4294967295, and 4294967295 for the Integer -1.
 */
COM_PUBLIC Long ToUnsignedLong(
    /* [in] */ Integer value);

/**
 * Answers with the decimal text of the sixty-four bits of value read as
 * unsigned: "0" to "18446744073709551615", and the last of those for the Long
 * -1. The digits are made out of the bits themselves, without a Double
 * standing between them and the answer.
 */
COM_PUBLIC String ToUnsignedDecimal(
    /* [in] */ Long value);

/**
 * Reads the decimal text of a number from 0 to 18446744073709551615 and
 * answers with the sixty-four bits of it: the Long that ToUnsignedDecimal
 * writes the same text for.
 *
 * Answers false - and writes nothing - for text that is empty, or has a char
 * in it that is not a digit, or stands for a number that sixty-four bits do
 * not hold. Leading zeros are read as the number they stand for.
 */
COM_PUBLIC Boolean ParseUnsignedDecimal(
    /* [in] */ const String& text,
    /* [out] */ Long& value);

} // namespace typescript
} // namespace util
} // namespace como

#endif // COMO_UTIL_UNSIGNED_H_
