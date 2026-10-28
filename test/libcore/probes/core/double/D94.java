/** What java answers of the values a double box or a float box can hold. */
public class D94
{
    static final String SEP = String.valueOf((char) 16);

    static final long[] VALUES = {
        0x0000000000000000L, 0x8000000000000000L, 0x3ff0000000000000L,
        0xbff0000000000000L, 0x3fe0000000000000L, 0x3ff8000000000000L,
        0x7fefffffffffffffL, 0xffefffffffffffffL, 0x0010000000000000L,
        0x000fffffffffffffL, 0x0000000000000001L, 0x8000000000000001L,
        0x7ff0000000000000L, 0xfff0000000000000L, 0x7ff8000000000000L,
        0xfff8000000000000L, 0x7ff0000000000001L, 0x4340000000000000L,
        0x4340000000000001L, 0x3ff199999999999aL, 0x4009000000000000L,
        0x40fe240c9fcb0c02L, 0x4415af1d78b58c40L, 0x416312d000000000L,
        0x3f50624dd2f1a9fcL, 0x7e37e43c8800759cL, 0x54b249ad2594c37dL,
        0x0000000000000002L, 0x3fd5555555555555L, 0xc330000000000000L,
    };

    static final long[] PAIRS = {
        0x3ff0000000000000L, 0x4000000000000000L,
        0x7ff8000000000000L, 0x3ff0000000000000L,
        0x3ff0000000000000L, 0x7ff8000000000000L,
        0x0000000000000000L, 0x8000000000000000L,
        0x8000000000000000L, 0x0000000000000000L,
        0x7ff0000000000000L, 0xfff0000000000000L,
        0x7ff0000000000000L, 0x7ff0000000000000L,
        0x8000000000000000L, 0x3ff0000000000000L,
        0x3ff0000000000000L, 0x3ff0000000000000L,
        0x7fefffffffffffffL, 0x7fefffffffffffffL,
        0x0000000000000001L, 0x0000000000000000L,
    };

    static final int[] FLOATS = {
        0x00000000, 0x80000000, 0x3f800000, 0xbf800000, 0x3f000000, 0x3fc00000,
        0x7f7fffff, 0xff7fffff, 0x00800000, 0x007fffff, 0x00000001, 0x80000001,
        0x7f800000, 0xff800000, 0x7fc00000, 0xffc00000, 0x7f800001, 0x4b000000,
        0x4b000001, 0x3f8ccccd, 0x40400000, 0x4b189680, 0x501502f9, 0x3a83126f,
        0x00000002, 0x3eaaaaab,
    };

    static final int[] FLOAT_PAIRS = {
        0x3f800000, 0x40000000,
        0x7fc00000, 0x3f800000,
        0x00000000, 0x80000000,
        0x7f800000, 0xff800000,
        0x3f800000, 0x3f800000,
        0x7f7fffff, 0x7f7fffff,
        0x80000000, 0x3f800000,
    };

    public static void main(String[] args)
    {
        for (long bits : VALUES) {
            double value = Double.longBitsToDouble(bits);
            Double box = Double.valueOf(value);
            String[] answers = {
                Double.toString(value),
                Double.toHexString(value),
                flag(Double.isNaN(value)),
                flag(Double.isInfinite(value)),
                flag(Double.isFinite(value)),
                hex(Double.doubleToLongBits(value)),
                hex(Double.doubleToRawLongBits(value)),
                Integer.toString(Double.hashCode(value)),
                Integer.toString(box.byteValue()),
                Integer.toString(box.shortValue()),
                Integer.toString(box.intValue()),
                Long.toString(box.longValue()),
                Integer.toString(Float.floatToRawIntBits(box.floatValue())),
                hex(Double.doubleToRawLongBits(box.doubleValue())),
                Integer.toString(box.hashCode()),
            };
            say("V", bits, answers);
        }

        for (int i = 0; i < PAIRS.length; i += 2) {
            double one = Double.longBitsToDouble(PAIRS[i]);
            double other = Double.longBitsToDouble(PAIRS[i + 1]);
            String[] answers = {
                hex(Double.doubleToRawLongBits(Double.max(one, other))),
                hex(Double.doubleToRawLongBits(Double.min(one, other))),
                hex(Double.doubleToRawLongBits(Double.sum(one, other))),
                Integer.toString(Double.compare(one, other)),
            };
            say2("P", PAIRS[i], PAIRS[i + 1], answers);
        }

        for (int bits : FLOATS) {
            float value = Float.intBitsToFloat(bits);
            Float box = Float.valueOf(value);
            String[] answers = {
                Float.toString(value),
                Float.toHexString(value),
                flag(Float.isNaN(value)),
                flag(Float.isInfinite(value)),
                flag(Float.isFinite(value)),
                hex(Float.floatToIntBits(value) & 0xffffffffL),
                hex(Float.floatToRawIntBits(value) & 0xffffffffL),
                Integer.toString(Float.hashCode(value)),
                Integer.toString(box.byteValue()),
                Integer.toString(box.shortValue()),
                Integer.toString(box.intValue()),
                Long.toString(box.longValue()),
                hex(Double.doubleToRawLongBits((double)box.floatValue())),
                hex(Double.doubleToRawLongBits(box.doubleValue())),
                Integer.toString(box.hashCode()),
            };
            say2("S", bits & 0xffffffffL, 0, answers);
        }

        for (int i = 0; i < FLOAT_PAIRS.length; i += 2) {
            float one = Float.intBitsToFloat(FLOAT_PAIRS[i]);
            float other = Float.intBitsToFloat(FLOAT_PAIRS[i + 1]);
            String[] answers = {
                hex(Float.floatToRawIntBits(Float.max(one, other)) & 0xffffffffL),
                hex(Float.floatToRawIntBits(Float.min(one, other)) & 0xffffffffL),
                hex(Float.floatToRawIntBits(Float.sum(one, other)) & 0xffffffffL),
                Integer.toString(Float.compare(one, other)),
            };
            say2("Q", FLOAT_PAIRS[i] & 0xffffffffL,
                 FLOAT_PAIRS[i + 1] & 0xffffffffL, answers);
        }
    }

    static void say(String kind, long bits, String[] answers)
    {
        say2(kind, bits, 0, answers);
    }

    static void say2(String kind, long one, long other, String[] answers)
    {
        StringBuilder out = new StringBuilder();
        for (String each : answers) {
            if (out.length() > 0) {
                out.append(SEP);
            }
            out.append(each);
        }
        System.out.println(kind + SEP + hex(one) + SEP + hex(other) + SEP + out);
    }

    static String flag(boolean said)
    {
        return said ? "1" : "0";
    }

    static String hex(long bits)
    {
        return Long.toHexString(bits);
    }
}
