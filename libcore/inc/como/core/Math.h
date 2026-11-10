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

#ifndef COMO_CORE_MATH_H_
#define COMO_CORE_MATH_H_

#include <comotypes.h>
#include <math.h>
#include <string.h>

namespace como {
namespace core {

class COM_PUBLIC Math {
public:
    static Double Log(
        /* [in] */ Double a);

    static Double Log10(
        /* [in] */ Double a);

    static Double Sqrt(
        /* [in] */ Double a);

    static Double IEEEremainder(
        /* [in] */ Double f1,
        /* [in] */ Double f2);

    static Double Ceil(
        /* [in] */ Double a);

    static Double Pow(
        /* [in] */ Double a,
        /* [in] */ Double b);

    static Double Random();

    static void SetRandomSeedInternal(
        /* [in] */ Long seed);

    static Integer RandomIntInternal();

    static Long RandomLongInternal();

    static Integer Abs(
        /* [in] */ Integer a);

    static Long Abs(
        /* [in] */ Long a);

    static Double Abs(
        /* [in] */ Double a);

    static Integer Max(
        /* [in] */ Integer a,
        /* [in] */ Integer b);

    static Long Max(
        /* [in] */ Long a,
        /* [in] */ Long b);

    static Float Max(
        /* [in] */ Float a,
        /* [in] */ Float b);

    static Double Max(
        /* [in] */ Double a,
        /* [in] */ Double b);

    static Integer Min(
        /* [in] */ Integer a,
        /* [in] */ Integer b);

    static Long Min(
        /* [in] */ Long a,
        /* [in] */ Long b);

    static Float Min(
        /* [in] */ Float a,
        /* [in] */ Float b);

    static Double Min(
        /* [in] */ Double a,
        /* [in] */ Double b);

    static Integer Signum(
        /* [in] */ Integer i);

    static Integer Signum(
        /* [in] */ Long l);

    static Short ReverseBytes(
        /* [in] */ Short s);

    static Integer ReverseBytes(
        /* [in] */ Integer i);

    static Long ReverseBytes(
        /* [in] */ Long l);

    static Double CopySign(
        /* [in] */ Double magnitude,
        /* [in] */ Double sign);

    static Integer GetExponent(
        /* [in] */ Double d);

    static Double Scalb(
        /* [in] */ Double d,
        /* [in] */ Integer scaleFactor);

    static Float Scalb(
        /* [in] */ Float f,
        /* [in] */ Integer scaleFactor);

    static Boolean IsNaN(
        /* [in] */ Float f);

    static Boolean IsNaN(
        /* [in] */ Double v);

    static Boolean IsInfinite(
        /* [in] */ Double v);

    static Boolean IsFinite(
        /* [in] */ Double d);

    static Integer FloatToIntegerBits(
        /* [in] */ Float value);

    static Integer FloatToRawIntegerBits(
        /* [in] */ Float value);

    static Float IntegerBitsToFloat(
        /* [in] */ Integer value);

    static Long DoubleToLongBits(
        /* [in] */ Double value);

    static Long DoubleToRawLongBits(
        /* [in] */ Double value);

    static Double LongBitsToDouble(
        /* [in] */ Long value);

    static Integer HighestOneBit(
        /* [in] */ Integer i);

    static Integer NumberOfLeadingZeros(
        /* [in] */ Integer value);

    static Integer NumberOfTrailingZeros(
        /* [in] */ Integer value);

    static Integer BitCount(
        /* [in] */ Integer i);

    static Integer NumberOfLeadingZeros(
        /* [in] */ Long value);

    static Integer NumberOfTrailingZeros(
        /* [in] */ Long value);

    static Integer Compare(
        /* [in] */ Double d1,
        /* [in] */ Double d2);

    /*
     * The rest of the members of java.lang.Math. The elementary functions
     * are computed by the platform library of the C++ runtime, so the last
     * ULP of a transcendental function is not guaranteed to match the
     * fdlibm of OpenJDK, see docs/libcore/libcore_gap.md.
     */

    static Float Abs(
        /* [in] */ Float a);

    static Float Signum(
        /* [in] */ Float a);

    static Double Signum(
        /* [in] */ Double d);

    static Double Sin(
        /* [in] */ Double a);

    static Double Cos(
        /* [in] */ Double a);

    static Double Tan(
        /* [in] */ Double a);

    static Double Asin(
        /* [in] */ Double a);

    static Double Acos(
        /* [in] */ Double a);

    static Double Atan(
        /* [in] */ Double a);

    static Double Atan2(
        /* [in] */ Double y,
        /* [in] */ Double x);

    static Double Sinh(
        /* [in] */ Double a);

    static Double Cosh(
        /* [in] */ Double a);

    static Double Tanh(
        /* [in] */ Double a);

    static Double Exp(
        /* [in] */ Double a);

    static Double Expm1(
        /* [in] */ Double a);

    static Double Log1p(
        /* [in] */ Double a);

    static Double Cbrt(
        /* [in] */ Double a);

    static Double Hypot(
        /* [in] */ Double a,
        /* [in] */ Double b);

    static Double Floor(
        /* [in] */ Double a);

    static Double Rint(
        /* [in] */ Double a);

    static Long Round(
        /* [in] */ Double a);

    static Integer Round(
        /* [in] */ Float a);

    static Double ToRadians(
        /* [in] */ Double angdeg);

    static Double ToDegrees(
        /* [in] */ Double angrad);

    static Float CopySign(
        /* [in] */ Float magnitude,
        /* [in] */ Float sign);

    static Integer GetExponent(
        /* [in] */ Float f);

    static Double NextAfter(
        /* [in] */ Double start,
        /* [in] */ Double direction);

    static Double NextUp(
        /* [in] */ Double d);

    static Double NextDown(
        /* [in] */ Double d);

    static Double Ulp(
        /* [in] */ Double d);

    static Float Ulp(
        /* [in] */ Float f);

    static Float NextUp(
        /* [in] */ Float f);

    static Float NextDown(
        /* [in] */ Float f);

    static Float NextAfter(
        /* [in] */ Float start,
        /* [in] */ Double direction);

    static Integer FloorDiv(
        /* [in] */ Integer x,
        /* [in] */ Integer y);

    static Long FloorDiv(
        /* [in] */ Long x,
        /* [in] */ Long y);

    static Integer FloorMod(
        /* [in] */ Integer x,
        /* [in] */ Integer y);

    static Long FloorMod(
        /* [in] */ Long x,
        /* [in] */ Long y);

private:
    static Double PowerOfTwoD(
        /* [in] */ Integer n);

    static Double GetsTwoToTheDoubleScaleUp();

    static Double GetsTwoToTheDoubleScaleDown();

public:
    static const Long LONG_POWERS_OF_TEN[];

private:
    static Long sNegativeZeroFloatBits;
    static Long sNegativeZeroDoubleBits;
};

inline Double Math::Log(
    /* [in] */ Double a) {
    return log(a);
}

inline Double Math::Log10(
    /* [in] */ Double a) {
    return log10(a);
}

inline Double Math::Sqrt(
    /* [in] */ Double a) {
    return sqrt(a);
}

inline Double Math::IEEEremainder(
    /* [in] */ Double f1,
    /* [in] */ Double f2) {
    return remainder(f1, f2);
}

inline Double Math::Ceil(
    /* [in] */ Double a) {
    return ceil(a);
}

inline Double Math::Pow(
    /* [in] */ Double a,
    /* [in] */ Double b) {
    return pow(a, b);
}

inline Integer Math::Abs(
    /* [in] */ Integer a) {
    /**
     * The smallest Integer has no positive counterpart: as in Java, its
     * absolute value stays negative. Negating it is only a value the type can
     * hold as an unsigned one, where the wraparound is defined.
     */
    return (a < 0) ? static_cast<Integer>(-(unsigned int)a) : a;
}

inline Long Math::Abs(
    /* [in] */ Long a) {
    return (a < 0) ? static_cast<Long>(-(unsigned long long)a) : a;
}

inline Double Math::Abs(
    /* [in] */ Double a) {
    return LongBitsToDouble(0x7fffffffffffffffll & DoubleToRawLongBits(a));
                            // 7 6 5 4 3 2 1 0
}

inline Integer Math::Max(
    /* [in] */ Integer a,
    /* [in] */ Integer b) {
    return (a >= b) ? a : b;
}

inline Long Math::Max(
    /* [in] */ Long a,
    /* [in] */ Long b) {
    return (a >= b) ? a : b;
}

inline Integer Math::Min(
    /* [in] */ Integer a,
    /* [in] */ Integer b) {
    return (a <= b) ? a : b;
}

inline Long Math::Min(
    /* [in] */ Long a,
    /* [in] */ Long b) {
    return (a <= b) ? a : b;
}

inline Boolean Math::IsNaN(
    /* [in] */ Float f) {
    return isnan(f);
}

inline Boolean Math::IsNaN(
    /* [in] */ Double v) {
    return isnan(v);
}

inline Float Math::Abs(
    /* [in] */ Float a) {
    return (a <= 0.0f) ? 0.0f - a : a;
}

inline Float Math::Signum(
    /* [in] */ Float a) {
    return (a == 0.0f || isnan(a)) ? a : copysignf(1.0f, a);
}

inline Double Math::Signum(
    /* [in] */ Double d) {
    return (d == 0.0 || isnan(d)) ? d : copysign(1.0, d);
}

inline Double Math::Sin(
    /* [in] */ Double a) {
    return sin(a);
}

inline Double Math::Cos(
    /* [in] */ Double a) {
    return cos(a);
}

inline Double Math::Tan(
    /* [in] */ Double a) {
    return tan(a);
}

inline Double Math::Asin(
    /* [in] */ Double a) {
    return asin(a);
}

inline Double Math::Acos(
    /* [in] */ Double a) {
    return acos(a);
}

inline Double Math::Atan(
    /* [in] */ Double a) {
    return atan(a);
}

inline Double Math::Atan2(
    /* [in] */ Double y,
    /* [in] */ Double x) {
    return atan2(y, x);
}

inline Double Math::Sinh(
    /* [in] */ Double a) {
    return sinh(a);
}

inline Double Math::Cosh(
    /* [in] */ Double a) {
    return cosh(a);
}

inline Double Math::Tanh(
    /* [in] */ Double a) {
    return tanh(a);
}

inline Double Math::Exp(
    /* [in] */ Double a) {
    return exp(a);
}

inline Double Math::Expm1(
    /* [in] */ Double a) {
    return expm1(a);
}

inline Double Math::Log1p(
    /* [in] */ Double a) {
    return log1p(a);
}

inline Double Math::Cbrt(
    /* [in] */ Double a) {
    return cbrt(a);
}

inline Double Math::Hypot(
    /* [in] */ Double a,
    /* [in] */ Double b) {
    return hypot(a, b);
}

inline Double Math::Floor(
    /* [in] */ Double a) {
    return floor(a);
}

inline Double Math::Rint(
    /* [in] */ Double a) {
    return rint(a);
}

inline Long Math::Round(
    /* [in] */ Double a) {
    if (isnan(a)) {
        return 0;
    }
    // 2^63, the smallest Double that is out of the range of a Long
    if (a >= 9223372036854775808.0) {
        return 0x7fffffffffffffffll;
               // 7 6 5 4 3 2 1 0
    }
    if (a <= -9223372036854775808.0) {
        return 0x8000000000000000ll;
               // 7 6 5 4 3 2 1 0
    }
    /**
     * What java does, which is not to add a half to the number and take the
     * floor of it: adding the half rounds a number that stands just under it
     * up to the whole one - 0.49999999999999994 + 0.5 is 1.0 as a double - and
     * what java answers for that number is 0, which is the whole number
     * nearest to it. The bits are shifted instead, so that nothing is rounded
     * before the answer is taken.
     */
    unsigned long long bits = 0;
    memcpy(&bits, &a, sizeof(bits));
    Long biasedExponent = (Long)((bits & 0x7ff0000000000000ULL) >> 52);
    Long shift = (53 - 2 + 1023) - biasedExponent;
    if ((shift & -64) == 0) {
        // 0 <= shift < 64: the whole part is inside the significand.
        Long significand = (Long)((bits & 0x000fffffffffffffULL) | 0x0010000000000000ULL);
        if ((bits >> 63) != 0) {
            significand = -significand;
        }
        return ((significand >> shift) + 1) >> 1;
    }
    return (Long)a;
}

inline Integer Math::Round(
    /* [in] */ Float a) {
    if (isnan(a)) {
        return 0;
    }
    // 2^31, the smallest Float that is out of the range of an Integer
    if (a >= 2147483648.0f) {
        return 0x7fffffff;
               // 3 2 1 0
    }
    if (a <= -2147483648.0f) {
        return (Integer)0x80000000;
                        // 3 2 1 0
    }
    return (Integer)floor(a + 0.5);
}

inline Double Math::ToRadians(
    /* [in] */ Double angdeg) {
    // What java does: the ratio of the two is made once and the number is
    // multiplied by it, which is not the same last digit as dividing by 180
    // and multiplying by PI in turn - the two differ in about one value of
    // five. (StrictMath is the one that divides first; there is no
    // StrictMath here, and what is being followed is Math.)
    return angdeg * (3.141592653589793 / 180.0);
}

inline Double Math::ToDegrees(
    /* [in] */ Double angrad) {
    return angrad * (180.0 / 3.141592653589793);
}

inline Float Math::CopySign(
    /* [in] */ Float magnitude,
    /* [in] */ Float sign) {
    return copysignf(magnitude, sign);
}

inline Integer Math::GetExponent(
    /* [in] */ Float f) {
    /*
     * Bitwise convert f to int, mask out exponent bits, shift to the
     * right and then subtract out float's bias adjust to get the true
     * exponent value.
     *
     * IEEE-754 single precision is 1 sign bit, 8 exponent bits and 23
     * fraction bits, and the bias is 127. The raw exponent field gives
     * the right answer for the special cases as well: a NaN or an
     * infinity holds 0xFF (255 - 127 = 128), while a zero or a
     * subnormal holds 0 (0 - 127 = -127).
     */
    return ((FloatToRawIntegerBits(f) & 0x7F800000) >> 23) - 127;
                                        // 3 2 1 0
}

inline Double Math::NextAfter(
    /* [in] */ Double start,
    /* [in] */ Double direction) {
    if (isnan(start) || isnan(direction)) {
        return start + direction;
    }
    if (start == direction) {
        return direction;
    }
    if (start == 0.0) {
        return (direction < 0.0) ? -4.9e-324 : 4.9e-324;
    }
    return (start < direction) ? nextafter(start, 1.0 / 0.0) : nextafter(start, -1.0 / 0.0);
}

inline Double Math::NextUp(
    /* [in] */ Double d) {
    if (isnan(d) || d == 1.0 / 0.0) {
        return d;
    }
    if (d == 0.0) {
        return 4.9e-324;  // Double.MIN_VALUE
    }
    return (d > 0.0) ? nextafter(d, 1.0 / 0.0) : nextafter(d, 0.0);
}

inline Double Math::NextDown(
    /* [in] */ Double d) {
    if (isnan(d) || d == -1.0 / 0.0) {
        return d;
    }
    if (d == 0.0) {
        return -4.9e-324;  // -Double.MIN_VALUE
    }
    return (d > 0.0) ? nextafter(d, 0.0) : nextafter(d, -1.0 / 0.0);
}

inline Double Math::Ulp(
    /* [in] */ Double d) {
    if (isnan(d) || isinf(d)) {
        return fabs(d);
    }
    d = fabs(d);
    if (d == 0.0) {
        return 4.9e-324;  // Double.MIN_VALUE
    }
    if (d == 1.7976931348623157e+308) {  // Double.MAX_VALUE
        return 1.9958403095347198e+292;  // 2^971
    }
    return nextafter(d, 1.0 / 0.0) - d;
}

inline Float Math::Ulp(
    /* [in] */ Float f) {
    if (isnan(f) || isinf(f)) {
        return fabsf(f);
    }
    f = fabsf(f);
    if (f == 0.0f) {
        return 1.4e-45f;  // Float.MIN_VALUE
    }
    if (f == 3.4028235e+38f) {  // Float.MAX_VALUE
        return 2.0282409e+31f;  // 2^104
    }
    return nextafterf(f, 1.0f / 0.0f) - f;
}

/**
 * The float next to the argument towards the greater numbers, which is not
 * nextUp(double) narrowed: the neighbour of 1.0f is 1.0000001f, a difference
 * no double narrowed to a float can hold.
 */
inline Float Math::NextUp(
    /* [in] */ Float f) {
    if (isnan(f) || f == 1.0f / 0.0f) {
        return f;
    }
    if (f == 0.0f) {
        return 1.4e-45f;  // Float.MIN_VALUE
    }
    return (f > 0.0f) ? nextafterf(f, 1.0f / 0.0f) : nextafterf(f, 0.0f);
}

inline Float Math::NextDown(
    /* [in] */ Float f) {
    if (isnan(f) || f == -1.0f / 0.0f) {
        return f;
    }
    if (f == 0.0f) {
        return -1.4e-45f;  // -Float.MIN_VALUE
    }
    return (f > 0.0f) ? nextafterf(f, 0.0f) : nextafterf(f, -1.0f / 0.0f);
}

/**
 * The float next to the argument in the direction given by a double, which may
 * stand between two floats: 1.0f towards 1.0 is 1.0f itself, because that is
 * what the second argument is, narrowed. A zero keeps the sign of the number
 * it was told to go towards, and a NaN on either side answers NaN.
 */
inline Float Math::NextAfter(
    /* [in] */ Float start,
    /* [in] */ Double direction) {
    if (isnan(start) || isnan(direction)) {
        return start + (Float)direction;
    }
    if ((Double)start == direction) {
        return (Float)direction;
    }
    return nextafterf(start, ((Double)start < direction) ?
            1.0f / 0.0f : -1.0f / 0.0f);
}

inline Integer Math::FloorDiv(
    /* [in] */ Integer x,
    /* [in] */ Integer y)
{
    /**
     * The smallest value over -1 is the one division that is not a value
     * the type can hold: as in Java, it answers the smallest value again,
     * and it is answered before the division, which would not be a thing
     * the machine answers for at all.
     */
    if (x == (Integer)0x80000000 && y == -1) {
                      // 3 2 1 0
        return x;
    }
    Integer r = x / y;
    /**
     * The product r * y is asked about through the remainder instead: the
     * two are the same question (r * y is x exactly when nothing is left
     * over), and a product of two Integers as wide as these is not a value
     * the type can hold - 2147483647 / -2, taken the other way, overflows.
     */
    if (((x ^ y) < 0) && ((x % y) != 0)) {
        r--;
    }
    return r;
}

inline Long Math::FloorDiv(
    /* [in] */ Long x,
    /* [in] */ Long y)
{
    if (x == (Long)0x8000000000000000ll && y == -1) {
                   // 7 6 5 4 3 2 1 0
        return x;
    }
    Long r = x / y;
    /* The same question as r * y != x, asked without the product. */
    if (((x ^ y) < 0) && ((x % y) != 0)) {
        r--;
    }
    return r;
}

inline Integer Math::FloorMod(
    /* [in] */ Integer x,
    /* [in] */ Integer y)
{
    /**
     * The one division above is the one remainder that is not a value the
     * type can hold either: the smallest value over -1 divides evenly, and
     * nothing of it is left over.
     */
    if (x == (Integer)0x80000000 && y == -1) {
                      // 3 2 1 0
        return 0;
    }
    /**
     * java works it out as x - floorDiv(x, y) * y, and that product is not a
     * value the type can hold on the way (2147483647 with a divisor of -2
     * asks for 2147483648): the remainder of the division, moved by one
     * divisor when the two signs differ, is the same answer and stays inside
     * the type.
     */
    Integer r = x % y;
    if ((r != 0) && ((r ^ y) < 0)) {
        r += y;
    }
    return r;
}

inline Long Math::FloorMod(
    /* [in] */ Long x,
    /* [in] */ Long y)
{
    if ((x == (Long)0x8000000000000000ll) && (y == -1)) {
                    // 7 6 5 4 3 2 1 0
        return 0;
    }
    Long r = x % y;
    if ((r != 0) && ((r ^ y) < 0)) {
        r += y;
    }
    return r;
}

}  // namespace core
}  // namespace como

#endif  //COMO_CORE_MATH_H_
