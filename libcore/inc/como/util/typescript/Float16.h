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

#ifndef COMO_UTIL_FLOAT16_H_
#define COMO_UTIL_FLOAT16_H_

#include <comotypes.h>

namespace como {
namespace util {
namespace typescript {

/**
 * The sixteen bits of an IEEE 754 binary16 number, and the number they are.
 *
 * A binary16 is a number of its own kind and not a Float that has lost half
 * of its bits: it holds one sign bit, five exponent bits and ten bits of
 * significand, so what it can hold is smaller than what a binary32 can, and
 * the numbers at its edges - 65504, 6.10e-5, 5.96e-8 - are not the edges of a
 * binary32. It is a binary16 that DataView writes when it is asked for a
 * Float16, and two bytes is all it is ever given in memory.
 *
 * The API value of one is a Float, because that is the nearest COMO type to
 * it: FromFloat answers the sixteen bits of the nearest binary16 to a Float,
 * and ToFloat answers the Float that sixteen bits are. Every number a
 * binary16 can hold is a number a Float can hold, so ToFloat loses nothing,
 * and what FromFloat may lose - a Float too large for a binary16 becoming the
 * infinity of that sign, a Float too small becoming zero - is said below.
 *
 * Both of them work on the bits and never on a floating point operation that
 * could raise a trap or depend on the rounding mode of the machine: the
 * rounding they do is the rounding to nearest, ties to even, that IEEE 754
 * asks for.
 */
class COM_PUBLIC Float16
{
public:
    /**
     * Answers with the sixteen bits of the nearest binary16 to value.
     *
     * A value too large for a binary16 - one of 65520 or more, which is half
     * way from the largest finite one to the next number a binary16 has -
     * becomes the infinity of that sign, and a value too small - one nearer
     * to zero than half of the smallest binary16 there is - becomes the zero
     * of that sign. An infinity stays an infinity and a NaN stays a NaN.
     */
    static Short FromFloat(
        /* [in] */ Float value);

    /**
     * Answers with the number the sixteen bits of bits are: the same number
     * for every one of them, an infinity for the infinity of either sign, a
     * NaN for a NaN, a zero of that sign for a zero, and the number itself -
     * a subnormal one included - for the rest.
     */
    static Float ToFloat(
        /* [in] */ Short bits);
};

} // namespace typescript
} // namespace util
} // namespace como

#endif // COMO_UTIL_FLOAT16_H_
