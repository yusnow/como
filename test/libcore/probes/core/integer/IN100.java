/** What java answers of an int, of its box, and of a text read as one. */
public class IN100
{
    static final String SEP = String.valueOf((char) 16);

    /** The values asked about, written as the bits they are made of. */
    static final int[] VALUES = {
        0x00000000, 0x00000001, 0xffffffff, 0x00000002, 0xfffffffe,
        0x7fffffff, 0x80000000, 0x0000007f, 0x00000080, 0x000000ff,
        0x0000ffff, 0x00010000, 0x55555555, 0xaaaaaaaa, 0x0f0f0f0f,
        0x00ff00ff, 0x12345678, 0x0000000a, 0x00000064, 0x40000000,
        0x0000fffe, 0x7ffffff0, 0xffffff80, 0x80000001,
    };

    /** The texts asked about, with the radix they are read in. */
    static final String[] PARSES = {
        "0|10", "+0|10", "-0|10", "1|10", "-1|10",
        "2147483647|10", "-2147483648|10", "2147483648|10", "-2147483649|10",
        "|10", "+|10", "-|10", " 1|10", "1 |10", "1a|10", "1a|16",
        "ff|16", "-ff|16", "z|36", "10|2", "10|8", "777|8", "7fffffff|16",
        "-80000000|16", "zzzzzz|36", "1|1", "1|0", "1|37", "1|36",
        "+2147483647|10", "--1|10", "0x10|10", "0x10|16",
    };

    public static void main(String[] args)
    {
        for (int bits : VALUES) {
            say("V", hex(bits), answersOf(bits));
        }
        for (String spec : PARSES) {
            int bar = spec.indexOf('|');
            String text = spec.substring(0, bar);
            int radix = Integer.parseInt(spec.substring(bar + 1));
            say("P", spec, answersOfParse(text, radix));
        }
    }

    static String[] answersOf(int value)
    {
        Integer box = Integer.valueOf(value);
        return new String[] {
            Integer.toString(value),
            Integer.toBinaryString(value),
            Integer.toOctalString(value),
            Integer.toHexString(value),
            Integer.toUnsignedString(value),
            Integer.toUnsignedString(value, 16),
            Long.toString(Integer.toUnsignedLong(value)),
            Integer.toString(Integer.bitCount(value)),
            Integer.toString(Integer.highestOneBit(value)),
            Integer.toString(Integer.lowestOneBit(value)),
            Integer.toString(Integer.numberOfLeadingZeros(value)),
            Integer.toString(Integer.numberOfTrailingZeros(value)),
            Integer.toString(Integer.signum(value)),
            Integer.toString(Integer.reverse(value)),
            Integer.toString(Integer.reverseBytes(value)),
            Integer.toString(Integer.rotateLeft(value, 4)),
            Integer.toString(Integer.rotateRight(value, 4)),
            Integer.toString(Integer.compare(value, 0)),
            Integer.toString(Integer.hashCode(value)),
            Integer.toString(box.byteValue()),
            Integer.toString(box.shortValue()),
            Integer.toString(box.intValue()),
            Long.toString(box.longValue()),
            Integer.toString(box.hashCode()),
            hex(Float.floatToRawIntBits(box.floatValue())),
            Long.toHexString(Double.doubleToRawLongBits(box.doubleValue())),
        };
    }

    static String[] answersOfParse(String text, int radix)
    {
        String plain;
        try {
            plain = Integer.toString(Integer.parseInt(text));
        }
        catch (Throwable t) {
            plain = "!" + t.getClass().getSimpleName();
        }
        String inRadix;
        try {
            inRadix = Integer.toString(Integer.parseInt(text, radix));
        }
        catch (Throwable t) {
            inRadix = "!" + t.getClass().getSimpleName();
        }
        return new String[] {plain, inRadix};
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

    static String hex(int bits)
    {
        return Integer.toHexString(bits);
    }
}
