import java.io.ByteArrayInputStream;
import java.io.DataInputStream;

/** What java answers to a run of reads over one DataInputStream. */
public class DS97
{
    static final String SEP = String.valueOf((char) 16);

    static DataInputStream cur;

    public static void main(String[] args)
    {
        // Each row: the bytes of the stream, then the reads in order.
        String[] ROWS = {
            "00,01,7f,80,ff|b;b;ub;ub;ub;ub;ub",
            "00,00|b;b;b",
            "01,02,03,04|bb;bb;ub;ub",
            "7f,00,80,00,ff,ff|sh;sh;us;us;us;us",
            "00,41|ch;ch",
            "00,00,00,2a,ff,ff,ff,d6|i;i",
            "00,00,00,00,00,00,00,2a|ll;l",
            "3f,80,00,00|f;d",
            "7f,c0,00,00|f;d",
            "7f,80,00,00|f;d",
            "ff,80,00,00|f;d",
            "7f,f0,00,00,00,00,00,00|d;f",
            "7f,f8,00,00,00,00,00,00|d;f",
            "00,03,61,62,63,00,02,61,64,00,00|utf;utf;utf",
            "00,02,c2,a9,c2,a9,c2,a9|utf;utf",
            "00,03,e4,b8,ad|utf",
            "00,01,ff|utf",
            "00,01,c2|utf",
            "00,02,c2,41|utf",
            "00,03,e4,b8|utf",
            "00,02,ed,a0,80|utf",
            "00,00,ff|utf;ub",
            "01,02,03,04,05,06|fl:3;fl:3;fl:1",
            "01,02,03|fl:4",
            "01,02,03|sk:2;ub;sk:5;ub;av",
            "01,02,03,04|sk:0;sk:-1;ub",
            "01,02,03,04|av;ub;av;ub;av;ub;av;ub;av",
            "00,00,00,01|i;i",
            "80,00,00,00|i;f",
            "00,05,61,00,00|utf;b;b",
            "01,02,03,04,05|fl:5;av;fl:1",
            "00,03,61,62,63,00,03,61,62,63|utf;utf;av",
            "7f,ff,ff,ff|f;f;av",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            int bar = spec.indexOf('|');
            cur = new DataInputStream(new ByteArrayInputStream(bytesOf(spec.substring(0, bar))));
            String steps = spec.substring(bar + 1);
            // every step is an answer, so the first one has no separator
            boolean first = true;
            for (String step : steps.split(";", -1)) {
                if (step.length() == 0) {
                    continue;
                }
                String answer;
                try {
                    answer = doStep(step);
                }
                catch (Throwable t) {
                    answer = "!" + t.getClass().getSimpleName();
                }
                if (!first) {
                    out.append(SEP);
                }
                out.append(answer);
                first = false;
            }
            System.out.println(out.toString());
        }
    }

    static String doStep(String step) throws Exception
    {
        int colon = step.indexOf(':');
        String op = (colon < 0) ? step : step.substring(0, colon);
        String rest = (colon < 0) ? "" : step.substring(colon + 1);

        if (op.equals("b")) {
            return cur.readBoolean() ? "1" : "0";
        }
        if (op.equals("bb")) {
            return Integer.toString(cur.readByte());
        }
        if (op.equals("ub")) {
            return Integer.toString(cur.readUnsignedByte());
        }
        if (op.equals("sh")) {
            return Integer.toString(cur.readShort());
        }
        if (op.equals("us")) {
            return Integer.toString(cur.readUnsignedShort());
        }
        if (op.equals("ch")) {
            return Integer.toString(cur.readChar());
        }
        if (op.equals("i")) {
            return Integer.toString(cur.readInt());
        }
        if (op.equals("ll")) {
            return Long.toString(cur.readLong());
        }
        if (op.equals("f")) {
            return Integer.toString(Float.floatToRawIntBits(cur.readFloat()));
        }
        if (op.equals("d")) {
            return Long.toHexString(Double.doubleToRawLongBits(cur.readDouble()));
        }
        if (op.equals("utf")) {
            return cur.readUTF();
        }
        if (op.equals("sk")) {
            return Integer.toString(cur.skipBytes(Integer.parseInt(rest)));
        }
        if (op.equals("fl")) {
            byte[] buf = new byte[Integer.parseInt(rest)];
            cur.readFully(buf);
            StringBuilder sb = new StringBuilder();
            for (byte b : buf) {
                sb.append(String.format("%02x", b & 0xff));
            }
            return sb.toString();
        }
        if (op.equals("av")) {
            return Integer.toString(cur.available());
        }

        throw new RuntimeException("unknown step " + step);
    }

    static byte[] bytesOf(String text)
    {
        if (text.isEmpty()) {
            return new byte[0];
        }
        String[] parts = text.split(",");
        byte[] all = new byte[parts.length];
        for (int i = 0; i < parts.length; i++) {
            all[i] = (byte) Integer.parseInt(parts[i], 16);
        }
        return all;
    }
}
