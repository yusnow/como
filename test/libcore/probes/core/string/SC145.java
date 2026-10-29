import java.nio.charset.StandardCharsets;

/**
 * The code points whose upper or lower case is not the one the simple mapping
 * gives - the SpecialCasing entries of the Unicode data.
 *
 * java's String.toUpperCase is not Character.toUpperCase applied char by char:
 * a handful of code points answer more than one char ("\u00df" answers "SS"),
 * and one of them answers differently depending on the word it stands in (the
 * Greek capital sigma is a final form at the end of a word).
 *
 * Every code point is asked, and a row is printed only where String's answer
 * differs from the simple mapping:
 *
 *     <code point> <hex of java's uppercase> <hex of java's lowercase>
 *
 * Both answers are printed as they are, the simple mapping included.
 */
public class SC145 {

    private static String hex(String s) {
        StringBuilder out = new StringBuilder();
        for (byte b : s.getBytes(StandardCharsets.UTF_8)) {
            out.append(String.format("%02x", b & 0xff));
        }
        return out.toString();
    }

    private static String one(int cp) {
        return new String(Character.toChars(cp));
    }

    public static void main(String[] args) {
        for (int cp = 0; cp <= 0x10FFFF; cp++) {
            if ((cp >= 0xD800) && (cp <= 0xDFFF)) {
                continue;
            }
            String s = one(cp);

            String upper = s.toUpperCase();
            String simpleUpper = one(Character.toUpperCase(cp));
            String lower = s.toLowerCase();
            String simpleLower = one(Character.toLowerCase(cp));

            boolean upperDiffers = !upper.equals(simpleUpper);
            boolean lowerDiffers = !lower.equals(simpleLower);
            if (!upperDiffers && !lowerDiffers) {
                continue;
            }
            /*
             * Both answers are printed whole, not only the side that differs:
             * the other side is the simple mapping, and the test asks for it
             * too, so that a table row is one answer and not half of one.
             */
            System.out.println(cp + "\t" + hex(upper) + "\t" + hex(lower));
        }
    }
}
