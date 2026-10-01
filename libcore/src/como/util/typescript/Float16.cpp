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

#include "como/util/typescript/Float16.h"

#include <string.h>

namespace como {
namespace util {
namespace typescript {

/**
 * The parts a binary16 is made of, and where they stand in the sixteen bits:
 * a sign, five bits of exponent biased by 15, and ten bits of significand.
 */
static const Integer kFloat16ExponentBits = 5;
static const Integer kFloat16SignificandBits = 10;
static const Integer kFloat16ExponentBias = 15;
static const Integer kFloat16ExponentMax = 0x1F;

/** The parts a binary32 is made of, in the same words. */
static const Integer kFloat32ExponentBias = 127;
static const Integer kFloat32ExponentMax = 0xFF;

/**
 * How wide a binary32 significand is, with the bit that is there without
 * being written: twenty-four bits, of which twenty-three are kept.
 */
static const Integer kFloat32SignificandBits = 23;

Short Float16::FromFloat(
    /* [in] */ Float value)
{
    Integer bits;
    ::memcpy(&bits, &value, sizeof(bits));

    const Integer sign = (bits >> 31) & 0x1;
    const Integer exponent = (bits >> kFloat32SignificandBits) & kFloat32ExponentMax;
    const Integer fraction = bits & 0x7FFFFF;

    /**
     * An infinity or a NaN is answered as it is: the exponent of one is the
     * largest exponent a binary16 has, and the payload is moved into the
     * shorter field. A NaN whose payload is too small to survive being
     * shortened - one whose first thirteen bits are zeros - is given a
     * payload that makes it a NaN still, because a number that was not a
     * number does not become an infinity by being made smaller.
     */
    if (kFloat32ExponentMax == exponent) {
        Short payload = (Short)(fraction >> 13);
        if ((0 != fraction) && (0 == payload)) {
            payload = 0x200;
        }
        return (Short)((sign << 15) | (kFloat16ExponentMax << kFloat16SignificandBits)
                                    | payload);
    }

    /**
     * The exponent this number has as a binary16, which is the exponent it
     * has as a binary32 with the difference of the two biases taken off: a
     * number may ask for an exponent a binary16 has no room for, either
     * because it is very large or because it is very small, and both are
     * answered further down.
     */
    Integer exponent16 = exponent - kFloat32ExponentBias + kFloat16ExponentBias;

    /**
     * How far the significand has to be shifted to be ten bits: thirteen
     * places for a number that is a normal binary16, and one more for every
     * step of exponent it is below the smallest of them, which is what makes
     * a subnormal.
     */
    Integer shift;
    if (0 < exponent16) {
        shift = 13;
    }
    else {
        shift = 14 - exponent16;
    }

    /**
     * A number so small that not even the smallest binary16 is nearer to it
     * than zero is answered as the zero of that sign: twenty-five places
     * would shift the whole significand away, and what is left of it is less
     * than half of the least bit there is to round to.
     */
    if (24 < shift) {
        return (Short)(sign << 15);
    }

    /**
     * The significand with the bit that is not written put back, and the ten
     * bits of it that are kept - rounded to the nearest, and to the even one
     * when the number is exactly between two of them.
     */
    const Integer significand = (1 << kFloat32SignificandBits) | fraction;
    Integer mantissa = significand >> shift;
    const Integer rest = significand & ((1 << shift) - 1);
    const Integer half = 1 << (shift - 1);
    if ((rest > half) || ((rest == half) && (0 != (mantissa & 0x1)))) {
        mantissa++;
        if (0x800 == mantissa) {
            /**
             * The significand of a normal number ran over: what it ran into
             * is the next exponent up, with the smallest significand of one.
             */
            mantissa = 0x400;
            exponent16++;
        }
        else if ((0 >= exponent16) && (0x400 == mantissa)) {
            /**
             * A subnormal that rounded up into the smallest normal: the
             * exponent that was not written becomes the smallest one that
             * is.
             */
            exponent16 = 1;
        }
    }

    /**
     * A number that ran past the largest binary16 - the largest finite one is
     * 65504, and half way from it to the next number a binary16 has is 65520
     * - is the infinity of that sign.
     */
    if (kFloat16ExponentMax <= exponent16) {
        return (Short)((sign << 15) | (kFloat16ExponentMax << kFloat16SignificandBits));
    }

    if (0 < exponent16) {
        return (Short)((sign << 15) | (exponent16 << kFloat16SignificandBits)
                                    | (mantissa - 0x400));
    }

    /** A subnormal, or the zero of that sign. */
    return (Short)((sign << 15) | mantissa);
}

Float Float16::ToFloat(
    /* [in] */ Short bits)
{
    /**
     * What is asked about is the sixteen bits, and a Short is signed: the
     * pattern is widened without a sign to fill it out with.
     */
    const Integer pattern = (Integer)bits & 0xFFFF;
    const Integer sign = (pattern >> 15) & 0x1;
    const Integer exponent = (pattern >> kFloat16SignificandBits)
                                                        & kFloat16ExponentMax;
    const Integer fraction = pattern & 0x3FF;

    Integer bits32;

    if (kFloat16ExponentMax == exponent) {
        /**
         * An infinity or a NaN: the exponent of a binary32 that says the same,
         * and the payload written into the wider field. An infinity has no
         * payload, and a NaN without one would not be a NaN at all.
         */
        bits32 = (sign << 31) | (kFloat32ExponentMax << kFloat32SignificandBits)
                              | (fraction << 13);
        if (0 == fraction) {
            bits32 = (sign << 31) | (kFloat32ExponentMax << kFloat32SignificandBits);
        }
    }
    else if (0 == exponent) {
        if (0 == fraction) {
            /** The zero of that sign, which is a number of its own. */
            bits32 = sign << 31;
        }
        else {
            /**
             * A subnormal: the number it is is fraction * 2^-24, and every
             * one of those is a number a binary32 can hold, so what is found
             * is the exponent a binary32 writes for it - which is a matter of
             * moving the significand up until it has something in front of
             * the point, and counting how far it had to go.
             */
            Integer significand = fraction;
            Integer moved = 0;
            while (0x400 > significand) {
                significand = significand << 1;
                moved++;
            }
            const Integer exponent32 = 113 - moved;
            bits32 = (sign << 31) | (exponent32 << kFloat32SignificandBits)
                                  | ((significand - 0x400) << 13);
        }
    }
    else {
        /**
         * A normal number: the exponent is written with the bias of a
         * binary32, and the significand is moved into the wider field. Every
         * binary16 is a binary32 can hold, so nothing is lost here.
         */
        const Integer exponent32 = exponent - kFloat16ExponentBias
                                            + kFloat32ExponentBias;
        bits32 = (sign << 31) | (exponent32 << kFloat32SignificandBits)
                              | (fraction << 13);
    }

    Float value;
    ::memcpy(&value, &bits32, sizeof(value));
    return value;
}

} // namespace typescript
} // namespace util
} // namespace como
