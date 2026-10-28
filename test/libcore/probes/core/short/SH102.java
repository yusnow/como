/** What java answers of a short, of its box, and of a text read as one. */
public class SH102
{
    static final String SEP = String.valueOf((char) 16);

    /** The values asked about, written as the bits they are made of. */
    static final int[] VALUES = {
        0x0000, 0x0001, 0xffff, 0x0002, 0xfffe, 0x7fff, 0x8000,
        0x007f, 0x0080, 0x00ff, 0x0100, 0x7f00, 0x00aa, 0x5555,
        0xaaaa, 0x0f0f, 0x1234, 0x000a, 0x0064, 0x4000,
        0x7ffe, 0x8001, 0x00fe, 0x0081,
    };

    /** The texts asked about, with the radix they are read in. */
    static final String[] PARSES = {
        "0|10", "+0|10", "-0|10", "1|10", "-1|10",
        "32767|10", "-32768|10", "32768|10", "-32769|10",
        "|10", "+|10", "-|10", " 1|10", "1 |10", "1a|10", "1a|16",
        "ff|16", "-ff|16", "z|36", "10|2", "10|8", "777|8", "7fff|16",
        "-8000|16", "zzzz|36", "1|1", "1|0", "1|37",
        "+32767|10", "--1|10", "0x10|10", "0x10|16", "65535|10",
    };

    public static void main(String[] args)
    {
        for (int bits : VALUES) {
            short value = (short) bits;
            say("V", Integer.toHexString(bits & 0xffff), answersOf(value));
        }
        for (String spec : PARSES) {
            int bar = spec.indexOf('|');
            String text = spec.substring(0, bar);
            int radix = Integer.parseInt(spec.substring(bar + 1));
            say("P", spec, answersOfParse(text, radix));
        }
    }

    static String[] answersOf(short value)
    {
        Short box = Short.valueOf(value);
        return new String[] {
            Short.toString(value),
            Integer.toHexString(value & 0xffff),
            Long.toString(Short.toUnsignedInt(value)),
            Long.toString(Short.toUnsignedLong(value)),
            Integer.toString(Short.reverseBytes(value)),
            Integer.toString(Short.compare(value, (short) 0)),
            Integer.toString(Short.hashCode(value)),
            Integer.toString(box.byteValue()),
            Integer.toString(box.shortValue()),
            Integer.toString(box.intValue()),
            Long.toString(box.longValue()),
            Integer.toString(box.hashCode()),
            Integer.toHexString(Float.floatToRawIntBits(box.floatValue())),
            Long.toHexString(Double.doubleToRawLongBits(box.doubleValue())),
        };
    }

    static String[] answersOfParse(String text, int radix)
    {
        String plain;
        try {
            plain = Integer.toString(Short.parseShort(text));
        }
        catch (Throwable t) {
            plain = "!" + t.getClass().getSimpleName();
        }
        String inRadix;
        try {
            inRadix = Integer.toString(Short.parseShort(text, radix));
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
}
