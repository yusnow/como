/**
 * What java answers for bytes that are not text, charset by charset.
 *
 * Every line is: charset TAB bytes(hex) TAB kind TAB consumed TAB chars(hex of
 * code points), where kind is what the decoder reports for the one step it is
 * given (REPORT for both malformed input and unmappable characters), consumed
 * is how many bytes that step took, and chars is what it wrote, as code points
 * in hex, comma separated.
 *
 * The step is java's CharsetDecoder.decode(ByteBuffer, CharBuffer, true): one
 * call, then flush, and the whole answer written out. COMO has the same call on
 * ICharsetDecoder, so the two can be compared row by row.
 */
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.Charset;
import java.nio.charset.CharsetDecoder;
import java.nio.charset.CoderResult;
import java.nio.charset.CodingErrorAction;

public final class CoderDiff {

    private static final String[] CHARSETS = {
        "UTF-8", "UTF-16", "UTF-16LE", "UTF-16BE", "GB18030", "ISO-8859-1", "US-ASCII"
    };

    private static final String[] BYTES = {
        "",
        "41",
        "e4b8ad",
        "80",
        "c0",
        "c0af",
        "e080af",
        "f08080af",
        "c2",
        "e282",
        "f09f92",
        "eda080",
        "edbfbf",
        "f4908080",
        "ff",
        "feff",
        "efbbbf",
        "fffe",
        "00",
        "d83d",
        "8140",
        "81308130",
        "8130813",
        "813081ff",
        "a1a1",
        "f8",
        "e4b8ad41",
        "41ff42"
    };

    private static byte[] hex(String text) {
        int length = text.length() / 2;
        byte[] bytes = new byte[length];
        for (int i = 0; i < length; i++) {
            bytes[i] = (byte) Integer.parseInt(text.substring(i * 2, i * 2 + 2), 16);
        }
        return bytes;
    }

    private static String kindOf(CoderResult result) {
        if (result.isMalformed()) {
            return "malformed";
        }
        if (result.isUnmappable()) {
            return "unmappable";
        }
        if (result.isUnderflow()) {
            return "underflow";
        }
        if (result.isOverflow()) {
            return "overflow";
        }
        return "ok";
    }

    private static String charsOf(CharBuffer out) {
        out.flip();
        StringBuilder text = new StringBuilder();
        while (out.hasRemaining()) {
            if (text.length() > 0) {
                text.append(',');
            }
            text.append(Integer.toHexString(out.get() & 0xFFFF));
        }
        return text.toString();
    }

    public static void main(String[] args) throws Exception {
        for (String name : CHARSETS) {
            Charset charset = Charset.forName(name);
            for (String hex : BYTES) {
                byte[] bytes = hex(hex);
                CharsetDecoder decoder = charset.newDecoder()
                        .onMalformedInput(CodingErrorAction.REPORT)
                        .onUnmappableCharacter(CodingErrorAction.REPORT);
                ByteBuffer in = ByteBuffer.wrap(bytes);
                CharBuffer out = CharBuffer.allocate(64);

                CoderResult result;
                try {
                    result = decoder.decode(in, out, true);
                } catch (Throwable thrown) {
                    System.out.println(name + "\t" + hex + "\t!threw\t0\t");
                    continue;
                }
                String kind = kindOf(result);
                int consumed = in.position();

                // After a refusal the decoder is left in a state that has to be
                // reset before the flush; java does the same, so the flush is
                // asked for only when the step came back clean.
                String flushed = "";
                if (result.isUnderflow()) {
                    CoderResult end = decoder.flush(out);
                    if (!end.isUnderflow()) {
                        flushed = "flush-" + kindOf(end);
                    }
                }
                System.out.println(name + "\t" + hex + "\t" + kind + "\t" + consumed
                        + "\t" + charsOf(out) + (flushed.isEmpty() ? "" : "\t" + flushed));
            }
        }
    }
}
