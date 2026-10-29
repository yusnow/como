import java.nio.charset.StandardCharsets;

/**
 * java's String.hashCode and String.compareTo, which are both about the UTF-16
 * code units of a text rather than about its bytes.
 *
 *     H <hex of the text> <hashCode>
 *     C <hex of one text> <hex of another> <compareTo>
 *
 * A text outside the basic plane is two code units in java and one code point
 * here, which is why the supplementary characters are among the rows: they are
 * the ones a hash taken over bytes or over code points cannot match.
 */
public class HC146 {

    private static String hex(String s) {
        StringBuilder out = new StringBuilder();
        for (byte b : s.getBytes(StandardCharsets.UTF_8)) {
            out.append(String.format("%02x", b & 0xff));
        }
        return out.toString();
    }

    public static void main(String[] args) {
        String[] texts = {
            "", "a", "abc", "ABC", "abcabc", " a b ", "Hello World",
            "\u4e2d\u6587", "a\u4e2db", "\ud83d\ude00", "a\ud83d\ude00b",
            "\u65e5", "zz", "abcab", "\u00df", "\u0130"
        };

        for (String t : texts) {
            System.out.println("H\t" + hex(t) + "\t" + t.hashCode());
        }
        for (String a : texts) {
            for (String b : texts) {
                System.out.println("C\t" + hex(a) + "\t" + hex(b) + "\t"
                        + a.compareTo(b));
            }
        }
    }
}
