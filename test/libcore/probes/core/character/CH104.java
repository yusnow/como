/** What java answers of a character, of a code point and of a digit in a radix. */
public class CH104
{
    static final String SEP = String.valueOf((char) 16);

    /** The characters asked about, written as their figures. */
    static final int[] CHARS = {
        0x0000, 0x0001, 0x0009, 0x000a, 0x000d, 0x0020, 0x0021, 0x0030,
        0x0039, 0x0041, 0x005a, 0x0061, 0x007a, 0x007f, 0x0080, 0x00a0,
        0x00e9, 0x00ff, 0x0100, 0x0660, 0x200b, 0x3000, 0x4e2d, 0xd800,
        0xff21, 0xff41, 0xfffe, 0xffff,
    };

    /** The digit and the radix asked of forDigit. */
    static final String[] DIGITS = {
        "0|10", "5|10", "9|10", "10|10", "15|16", "16|16", "35|36", "36|36",
        "1|1", "1|37", "-1|10", "0|2",
    };

    public static void main(String[] args)
    {
        for (int bits : CHARS) {
            char value = (char) bits;
            say("C", Integer.toHexString(bits), answersOf(value));
        }
        for (String spec : DIGITS) {
            int bar = spec.indexOf('|');
            int digit = Integer.parseInt(spec.substring(0, bar));
            int radix = Integer.parseInt(spec.substring(bar + 1));
            // forDigit answers \u0000 when the digit or the radix is outside
            // what it takes, so the answer is written as its code point
            char made = Character.forDigit(digit, radix);
            say("F", spec, new String[] {Integer.toString(made)});
        }
    }

    static String[] answersOf(char value)
    {
        return new String[] {
            Integer.toString(value),
            Integer.toString(Character.compare(value, (char) 0)),
            Integer.toString(Character.hashCode(value)),
            Integer.toString(Character.digit(value, 10)),
            Integer.toString(Character.digit(value, 16)),
            Integer.toString(Character.digit(value, 36)),
            Integer.toString(Character.getNumericValue(value)),
            Integer.toString(Character.getType(value)),
            Integer.toString(Character.toLowerCase(value)),
            Integer.toString(Character.toUpperCase(value)),
            Integer.toString(Character.toTitleCase(value)),
            flag(Character.isAlphabetic(value)),
            flag(Character.isDefined(value)),
            flag(Character.isDigit(value)),
            flag(Character.isIdeographic(value)),
            flag(Character.isIdentifierIgnorable(value)),
            flag(Character.isISOControl(value)),
            flag(Character.isLetter(value)),
            flag(Character.isLetterOrDigit(value)),
            flag(Character.isLowerCase(value)),
            flag(Character.isMirrored(value)),
            flag(Character.isSpaceChar(value)),
            flag(Character.isTitleCase(value)),
            flag(Character.isUnicodeIdentifierStart(value)),
            flag(Character.isUnicodeIdentifierPart(value)),
            flag(Character.isUpperCase(value)),
            flag(Character.isWhitespace(value)),
            String.format("%04x", (int) value),
        };
    }

    static String flag(boolean said)
    {
        return said ? "1" : "0";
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
