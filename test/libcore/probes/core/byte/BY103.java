/** What java answers of a byte, of its box, and of a text read as one. */
public class BY103
{
    static final String SEP = String.valueOf((char) 16);

    /** The values asked about, written as the bits they are made of. */
    static final int[] VALUES = {
        0x00, 0x01, 0xff, 0x02, 0xfe, 0x7f, 0x80, 0x0f, 0x10, 0x55,
        0xaa, 0x0a, 0x64, 0x40, 0x81, 0x11, 0x22, 0x33, 0x44, 0x7e,
        0x70, 0x8f, 0xdd, 0x20,
    };

    /** The texts asked about, with the radix they are read in. */
    static final String[] PARSES = {
        "0|10", "+0|10", "-0|10", "1|10", "-1|10",
        "127|10", "-128|10", "128|10", "-129|10",
        "|10", "+|10", "-|10", " 1|10", "1 |10", "1a|10", "1a|16",
        "ff|16", "-ff|16", "z|36", "10|2", "10|8", "777|8", "7f|16",
        "-80|16", "zz|36", "1|1", "1|0", "1|37",
        "+127|10", "--1|10", "0x10|10", "0x10|16", "255|10",
    };

    public static void main(String[] args)
    {
        for (int bits : VALUES) {
            byte value = (byte) bits;
            say("V", Integer.toHexString(bits & 0xff), answersOf(value));
        }
        for (String spec : PARSES) {
            int bar = spec.indexOf('|');
            String text = spec.substring(0, bar);
            int radix = Integer.parseInt(spec.substring(bar + 1));
            say("P", spec, answersOfParse(text, radix));
        }
    }

    static String[] answersOf(byte value)
    {
        Byte box = Byte.valueOf(value);
        return new String[] {
            Byte.toString(value),
            Long.toString(Byte.toUnsignedInt(value)),
            Long.toString(Byte.toUnsignedLong(value)),
            Integer.toString(Byte.compare(value, (byte) 0)),
            Integer.toString(Byte.hashCode(value)),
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
            plain = Integer.toString(Byte.parseByte(text));
        }
        catch (Throwable t) {
            plain = "!" + t.getClass().getSimpleName();
        }
        String inRadix;
        try {
            inRadix = Integer.toString(Byte.parseByte(text, radix));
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
