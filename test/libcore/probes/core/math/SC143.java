/*
 * Copyright (C) 2026 The C++ Component Model(COMO) Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/**
 * The two whole-number scalings of java.lang.Math: scalb(double, int) and
 * scalb(float, int).
 *
 * Both are written out in java rather than handed to the platform, which is
 * what makes them interesting: the scale factor is clamped before it is used
 * (2099 for the double one, 278 for the float one), the clamping happens in
 * two stages so that a scaling down rounds at most once, and the float one is
 * worked out in a double and narrowed at the end. A platform ldexp answers
 * some of these differently - ldexp(1.0, INT_MIN) is 0 as well, but
 * ldexp(1.0f, 279) is not 2^127 by definition, and ldexp takes the exponent
 * as an int with no clamp of its own.
 *
 * Two things are read per row: the bits of the answer, so that a zero keeps
 * its sign and a NaN its payload, and the same for the argument, so a row
 * says what it asked about.
 *
 * Printed as T<tab>kind<tab>argument<tab>scale<tab>answer, kind D or F.
 */
public class SC143 {

    static String bitsOf(double d) {
        long b = Double.doubleToRawLongBits(d);
        return String.format("%016x", b);
    }

    static String bitsOf(float f) {
        int b = Float.floatToRawIntBits(f);
        return String.format("%08x", b);
    }

    /* The doubles asked about: the specials, the edges and three ordinary ones. */
    static final long[] DOUBLES = {
        0x7ff8000000000000L,   // NaN
        0x7ff0000000000000L,   // +inf
        0xfff0000000000000L,   // -inf
        0x0000000000000000L,   // +0.0
        0x8000000000000000L,   // -0.0
        0x0000000000000001L,   // MIN_VALUE
        0x000fffffffffffffL,   // largest subnormal
        0x0010000000000000L,   // MIN_NORMAL
        0x3ff0000000000000L,   // 1.0
        0xbff0000000000000L,   // -1.0
        0x3ff0000000000002L,   // 1.0 + 2 ulp, so that a rounding shows
        0x7fefffffffffffffL,   // MAX_VALUE
        0xffefffffffffffffL,   // -MAX_VALUE
        0x0000000000000002L,   // 2 * MIN_VALUE
    };

    static final int[] DOUBLE_SCALES = {
        0, 1, -1, 2, -2, 54, -54, 512, -512, 513, -513,
        1022, -1022, 1023, -1023, 1024, -1024, 2099, -2099, 2100, -2100,
        Integer.MAX_VALUE, Integer.MIN_VALUE,
    };

    /* The floats asked about. */
    static final int[] FLOATS = {
        0x7fc00000,   // NaN
        0x7f800000,   // +inf
        0xff800000,   // -inf
        0x00000000,   // +0.0f
        0x80000000,   // -0.0f
        0x00000001,   // MIN_VALUE
        0x007fffff,   // largest subnormal
        0x00800000,   // MIN_NORMAL
        0x3f800000,   // 1.0f
        0xbf800000,   // -1.0f
        0x3f800001,   // 1.0f + 1 ulp
        0x7f7fffff,   // MAX_VALUE
        0xff7fffff,   // -MAX_VALUE
        0x00000003,   // 3 * MIN_VALUE, so that a rounding shows
    };

    static final int[] FLOAT_SCALES = {
        0, 1, -1, 2, -2, 24, -24, 127, -127, 128, -128,
        149, -149, 150, -150, 277, -277, 278, -278, 279, -279,
        Integer.MAX_VALUE, Integer.MIN_VALUE,
    };

    public static void main(String[] args) {
        for (long b : DOUBLES) {
            double d = Double.longBitsToDouble(b);
            for (int scale : DOUBLE_SCALES) {
                double answer = Math.scalb(d, scale);
                System.out.println("T\tD\t" + bitsOf(d) + "\t" + scale + "\t" +
                        bitsOf(answer));
            }
        }
        for (int b : FLOATS) {
            float f = Float.intBitsToFloat(b);
            for (int scale : FLOAT_SCALES) {
                float answer = Math.scalb(f, scale);
                System.out.println("T\tF\t" + bitsOf(f) + "\t" + scale + "\t" +
                        bitsOf(answer));
            }
        }
    }
}
