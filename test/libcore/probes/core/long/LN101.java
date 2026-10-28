/** What java answers of a long, of its box, of a pair and of a text. */
public class LN101
{
    static final String SEP = String.valueOf((char) 16);

    /** The values asked about, written as the bits they are made of. */
    static final long[] VALUES = {
        0x0000000000000000L, 0x0000000000000001L, 0xffffffffffffffffL,
        0x0000000000000002L, 0xfffffffffffffffeL, 0x7fffffffffffffffL,
        0x8000000000000000L, 0x000000000000007fL, 0x0000000000000080L,
        0x00000000000000ffL, 0x000000000000ffffL, 0x0000000000010000L,
        0x5555555555555555L, 0xaaaaaaaaaaaaaaaaL, 0x0f0f0f0f0f0f0f0fL,
        0x00ff00ff00ff00ffL, 0x0123456789abcdefL, 0x000000000000000aL,
        0x0000000000000064L, 0x4000000000000000L, 0x7ffffffffffffff0L,
        0xffffffffffffff80L, 0x8000000000000001L, 0x7ffffffffffffffeL,
    };

    /** The pairs asked about, as the bits of the two values. */
    static final long[] PAIRS = {
        0x0000000000000001L, 0x0000000000000002L,
        0xffffffffffffffffL, 0x0000000000000002L,
        0xffffffffffffffffL, 0xfffffffffffffffeL,
        0x8000000000000000L, 0x7fffffffffffffffL,
        0x8000000000000000L, 0xffffffffffffffffL,
        0x0000000000000000L, 0x0000000000000000L,
        0x0000000000000064L, 0x000000000000000aL,
        0x0000000000000064L, 0x0000000000000000L,
        0x7fffffffffffffffL, 0xffffffffffffffffL,
        0xfffffffeL, 0xffffffffL,
    };

    /** The texts asked about, with the radix they are read in. */
    static final String[] PARSES = {
        "0|10", "+0|10", "-0|10", "1|10", "-1|10",
        "9223372036854775807|10", "-9223372036854775808|10",
        "9223372036854775808|10", "-9223372036854775809|10",
        "18446744073709551615|10", "|10", "+|10", "-|10", " 1|10", "1 |10",
        "1a|10", "1a|16", "ff|16", "-ff|16", "z|36",
        "10|2", "10|8", "777|8", "7fffffffffffffff|16",
        "-8000000000000000|16", "zzzzzz|36", "1|1", "1|0", "1|37",
        "+9223372036854775807|10", "--1|10", "0x10|10", "0x10|16",
    };

    public static void main(String[] args)
    {
        for (long bits : VALUES) {
            say("V", hex(bits), answersOf(bits));
        }
        for (int i = 0; i < PAIRS.length; i += 2) {
            say("W", hex(PAIRS[i]) + "," + hex(PAIRS[i + 1]),
                    answersOfPair(PAIRS[i], PAIRS[i + 1]));
        }
        for (String spec : PARSES) {
            int bar = spec.indexOf('|');
            String text = spec.substring(0, bar);
            int radix = Integer.parseInt(spec.substring(bar + 1));
            say("P", spec, answersOfParse(text, radix));
        }
    }

    static String[] answersOf(long value)
    {
        Long box = Long.valueOf(value);
        return new String[] {
            Long.toString(value),
            Long.toBinaryString(value),
            Long.toOctalString(value),
            Long.toHexString(value),
            Long.toUnsignedString(value),
            Long.toUnsignedString(value, 16),
            Integer.toString(Long.bitCount(value)),
            Long.toString(Long.highestOneBit(value)),
            Long.toString(Long.lowestOneBit(value)),
            Integer.toString(Long.numberOfLeadingZeros(value)),
            Integer.toString(Long.numberOfTrailingZeros(value)),
            Integer.toString(Long.signum(value)),
            Long.toString(Long.reverse(value)),
            Long.toString(Long.reverseBytes(value)),
            Long.toString(Long.rotateLeft(value, 4)),
            Long.toString(Long.rotateRight(value, 4)),
            Integer.toString(Long.compare(value, 0)),
            Integer.toString(Long.hashCode(value)),
            Integer.toString(box.byteValue()),
            Integer.toString(box.shortValue()),
            Integer.toString(box.intValue()),
            Long.toString(box.longValue()),
            Integer.toString(box.hashCode()),
            Integer.toHexString(Float.floatToRawIntBits(box.floatValue())),
            Long.toHexString(Double.doubleToRawLongBits(box.doubleValue())),
        };
    }

    static String[] answersOfPair(long one, long other)
    {
        String cmp = Integer.toString(Long.compareUnsigned(one, other));
        String div;
        try {
            div = Long.toUnsignedString(Long.divideUnsigned(one, other));
        }
        catch (Throwable t) {
            div = "!" + t.getClass().getSimpleName();
        }
        String rem;
        try {
            rem = Long.toUnsignedString(Long.remainderUnsigned(one, other));
        }
        catch (Throwable t) {
            rem = "!" + t.getClass().getSimpleName();
        }
        return new String[] {cmp, div, rem};
    }

    static String[] answersOfParse(String text, int radix)
    {
        return new String[] {
            tryIt(() -> Long.toString(Long.parseLong(text)), "!NumberFormatException"),
            tryIt(() -> Long.toString(Long.parseLong(text, radix)), "!NumberFormatException"),
            tryIt(() -> Long.toString(Long.parseUnsignedLong(text)), "!NumberFormatException"),
            tryIt(() -> Long.toString(Long.parseUnsignedLong(text, radix)), "!NumberFormatException"),
        };
    }

    interface OneAnswer {
        String answer();
    }

    static String tryIt(OneAnswer what, String onFailure)
    {
        try {
            return what.answer();
        }
        catch (Throwable t) {
            return onFailure;
        }
    }

    static void say(String kind, String spec, String[] answers)
    {
        StringBuilder out = new StringBuilder();
        for (String one : answers) {
            if (out.length() > 0) {
                out.append(SEP);
            }
            out.append(one);
        }
        System.out.println(kind + SEP + spec + SEP + out);
    }

    static String hex(long bits)
    {
        return Long.toHexString(bits);
    }
}
