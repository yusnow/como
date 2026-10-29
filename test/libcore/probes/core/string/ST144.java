import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

/**
 * What java.lang.String answers for the family of searches and changes that
 * COMO's IString is about to grow.
 *
 * The rows are printed one per line, tab separated:
 *
 *     <op> <hex of the text> <hex of the argument> <answer>
 *
 * where an answer is a decimal number for the whole-number questions, 0 or 1
 * for the yes-or-no ones, and the hex of the UTF-8 bytes for the text ones.
 * Hex is used throughout so that a text holding a space, a tab or a NUL is
 * still one field.
 *
 * This is the truth machine for test/libcore/como/core/string: the table in
 * that file is this output, turned into C++ rows by the same script that ran
 * it, so nothing is transcribed by hand.
 */
public class ST144 {

    private static final List<String> rows = new ArrayList<>();

    private static String hex(String s) {
        if (s == null) {
            return "-";
        }
        StringBuilder out = new StringBuilder();
        for (byte b : s.getBytes(StandardCharsets.UTF_8)) {
            out.append(String.format("%02x", b & 0xff));
        }
        return out.length() == 0 ? "" : out.toString();
    }

    private static void row(String op, String text, Object answer) {
        row(op, text, "", "", answer);
    }

    private static void row(String op, String text, String arg, Object answer) {
        row(op, text, arg, "", answer);
    }

    /**
     * Five fields, always: the operation, the text, the two arguments and the
     * answer. An argument that is not used is empty, and an answer that is a
     * text is the hex of its bytes - so that no field can ever hold a tab.
     */
    private static void row(String op, String text, String arg1, String arg2,
                            Object answer) {
        String a;
        if (answer instanceof String) {
            a = ((String) answer).equals("!") ? "!" : "#" + hex((String) answer);
        } else if (answer instanceof Boolean) {
            a = ((Boolean) answer) ? "1" : "0";
        } else {
            a = String.valueOf(answer);
        }
        rows.add(op + "\t" + txt(text) + "\t" + arg1 + "\t" + arg2 + "\t" + a);
    }

    private static String num(int value) {
        return String.valueOf(value);
    }

    /** A field that is a text, marked so that it cannot be read as a number. */
    private static String txt(String value) {
        return "#" + hex(value);
    }

    private static void searches(String text) {
        row("EMPTY", text, text.isEmpty());

        char[] probes = { 'a', 'b', 'z', ' ', 0x4e2d };
        for (char c : probes) {
            int[] froms = { 0, 1, 2, 5, -3, 99 };
            for (int from : froms) {
                // java reads a place before the start as the start
                row("IDXC", text, num(c), num(from), text.indexOf(c, from));
            }
            row("IDXC", text, num(c), "0", text.indexOf(c));
            /*
             * lastIndexOf(c) is not lastIndexOf(c, 0) - the one without a place
             * looks at the whole text - so the place is always given here, and
             * the row for place 0 comes from the loop above.
             */
            row("LIDXC", text, num(c), "-1", text.lastIndexOf(c, -1));
            row("LIDXC", text, num(c), "99", text.lastIndexOf(c, 99));
        }

        String[] needles = { "", "a", "ab", "bc", "abc", "z", "\u4e2d", "\u4e2d\u6587", "c a" };
        for (String n : needles) {
            int[] froms = { 0, 1, 2, -3, 99 };
            for (int from : froms) {
                row("IDXS", text, txt(n), num(from), text.indexOf(n, from));
                row("LIDXS", text, txt(n), num(from), text.lastIndexOf(n, from));
            }
            row("IDXS", text, txt(n), "0", text.indexOf(n));
            /* As above: the place is always given, never the default one. */
            row("STARTS", text, txt(n), "", text.startsWith(n));
            row("ENDS", text, txt(n), "", text.endsWith(n));
            row("CONTAINS", text, txt(n), "", text.contains(n));
            for (int from = -1; from <= text.length() + 1; from++) {
                row("STARTSAT", text, txt(n), num(from), text.startsWith(n, from));
            }
            row("EQIC", text, txt(n), "", text.equalsIgnoreCase(n));
            row("CMPIC", text, txt(n), "", Integer.signum(text.compareToIgnoreCase(n)));
            row("REPSS", text, txt(n), txt("X"), text.replace(n, "X"));
            row("REPSS", text, txt(n), txt(""), text.replace(n, ""));
        }
    }

    private static void changes(String text) {
        row("TRIM", text, text.trim());
        row("LOWER", text, text.toLowerCase());
        row("UPPER", text, text.toUpperCase());
        row("REPCC", text, num('a'), num('Q'), text.replace('a', 'Q'));
        row("REPCC", text, num(' '), num('_'), text.replace(' ', '_'));
        row("REPCC", text, num('z'), num('Q'), text.replace('z', 'Q'));
        for (int b = -1; b <= text.length() + 1; b++) {
            String answer;
            try {
                answer = text.substring(b);
            } catch (StringIndexOutOfBoundsException e) {
                answer = "!";
            }
            row("SUB1", text, String.valueOf(b), "", answer);
            for (int e = -1; e <= text.length() + 1; e++) {
                String a;
                try {
                    a = text.substring(b, e);
                } catch (StringIndexOutOfBoundsException ex) {
                    a = "!";
                }
                row("SUB2", text, String.valueOf(b), String.valueOf(e), a);
            }
        }
    }

    /**
     * java's regionMatches and regionMatches(ignoreCase): whether the chars of
     * this text from a place match the chars of another text from a place, for
     * a count of chars. The places are asked out of range on purpose, and so is
     * a count that is zero and one that is negative.
     */
    private static void regions(String text, String other) {
        int[] toffsets = { -1, 0, 1, 2, 99 };
        int[] ooffsets = { -1, 0, 1, 99 };
        int[] lens = { -1, 0, 1, 2, 3 };
        for (int toffset : toffsets) {
            for (int ooffset : ooffsets) {
                for (int len : lens) {
                    row("REGION", text, txt(other), toffset + "," + ooffset + "," + len,
                        text.regionMatches(toffset, other, ooffset, len));
                    row("REGIONIC", text, txt(other),
                        toffset + "," + ooffset + "," + len,
                        text.regionMatches(true, toffset, other, ooffset, len));
                }
            }
        }
    }

    public static void main(String[] args) {
        String[] texts = {
            "", "a", "ab", "abc", "abcabc", " a b ", "\ta\n", "Hello World",
            "\u4e2d\u6587", "a\u4e2d\u6587b", "  ", "a  b"
        };
        for (String t : texts) {
            searches(t);
            changes(t);
        }
        String[] others = { "", "a", "abc", "bc", "ABC" };
        String[] regionTexts = { "", "a", "abc", "abcabc", "ABCabc", " a b ", "\u4e2d\u6587", "a\u4e2db" };
        for (String t : regionTexts) {
            for (String o : others) {
                regions(t, o);
            }
        }

        for (String line : rows) {
            System.out.println(line);
        }
    }
}
