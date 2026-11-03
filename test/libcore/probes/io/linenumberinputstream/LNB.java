import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.LineNumberInputStream;
import java.nio.charset.StandardCharsets;

/**
 * What java.io.LineNumberInputStream hands out and counts (B188, see
 * docs/libcore/android_tests_migration.md §6.196): the bytes are translated -
 * a '\r' and a "\r\n" both come out as one '\n' - so the counting and the
 * bytes stand on the same register. One row per line:
 *
 *   R <0x10> <how it is read: s = one byte at a time, r = runs> <0x10> <the text> <0x10> <the bytes, -1 separated> <0x10> <line count at the end>
 *
 * Run it and paste the answers into the rows of
 * test/libcore/como/io/linenumberinputstream/main.cpp.
 */
public class LNB {
    static final char SEP = '\u0010';

    static String one(String text) throws Exception {
        LineNumberInputStream in = new LineNumberInputStream(new ByteArrayInputStream(
                text.getBytes(StandardCharsets.ISO_8859_1)));
        StringBuilder out = new StringBuilder();
        int c;
        while ((c = in.read()) >= 0) {
            if (out.length() > 0) out.append(' ');
            out.append(c);
        }
        out.append(" -1");
        return out + "" + SEP + in.getLineNumber();
    }

    static String run(String text, int cap) throws Exception {
        LineNumberInputStream in = new LineNumberInputStream(new ByteArrayInputStream(
                text.getBytes(StandardCharsets.ISO_8859_1)));
        StringBuilder out = new StringBuilder();
        byte[] room = new byte[cap];
        int n;
        while ((n = in.read(room, 0, cap)) >= 0) {
            for (int i = 0; i < n; i++) {
                if (out.length() > 0) out.append(' ');
                out.append(room[i] & 0xff);
            }
        }
        out.append(" -1");
        return out + "" + SEP + in.getLineNumber();
    }

    static String available(String text, int before) throws Exception {
        LineNumberInputStream in = new LineNumberInputStream(new ByteArrayInputStream(
                text.getBytes(StandardCharsets.ISO_8859_1)));
        for (int i = 0; i < before; i++) in.read();
        return Integer.toString(in.available());
    }

    static void say(String kind, String text, String answer) {
        System.out.println("R" + SEP + kind + SEP + text.replace("\r", "\\r").replace("\n", "\\n")
                + SEP + answer);
    }

    public static void main(String[] args) throws Exception {
        say("s", "a\rb", one("a\rb"));
        say("s", "a\r\nb", one("a\r\nb"));
        say("s", "a\r\rb", one("a\r\rb"));
        say("s", "a\nb", one("a\nb"));
        say("s", "x\r", one("x\r"));
        say("r8", "a\r\nb", run("a\r\nb", 8));
        say("r1", "a\r\nb", run("a\r\nb", 1));
        say("r2", "a\r\nb", run("a\r\nb", 2));
        say("r2", "a\rb", run("a\rb", 2));
        say("r8", "a\r\r", run("a\r\r", 8));
        say("r8", "ab\r", run("ab\r", 8));
        say("a4", "a\r\nb", available("a\r\nb", 0));
        say("a1", "a\r\nb", available("a\r\nb", 1));
    }
}
