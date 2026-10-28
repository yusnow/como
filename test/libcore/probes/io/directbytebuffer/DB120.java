import java.nio.ByteBuffer;
import java.nio.ByteOrder;

/** What java answers to a run of asks over one direct byte buffer. */
public class DB120
{
    static final String SEP = String.valueOf((char) 16);

    static ByteBuffer cur;

    public static void main(String[] args)
    {
        // Each row: the room, then the steps.
        String[] ROWS = {
            "8|s;g",
            "8|p:61;p:62;s;g;g;g",
            "8|p:61;p:62;f;s;g;g",
            "8|p:61;p:62;rw;s;g",
            "8|p:61;p:62;cl;s",
            "8|p:61;p:62;p:63;f;g;cm;s",
            "8|p:61;p:62;P:1;s",
            "8|P:4;s;L:2;s",
            "8|L:0;p:61",
            "8|P:9",
            "8|L:9",
            "8|P:-1",
            "8|m;p:61;p:62;r;s;g",
            "8|p:61;f;r",
            "16|I:16909060;s;f;i",
            "16|o;I:16909060;s;f;i",
            "16|I:16909060;f;i;i",
            "16|p:61;p:62;p:63;p:64;f;i",
            "16|p:61;p:62;f;d;s",
            "16|p:61;p:62;f;sl;s",
            "8|p:61;p:62;p:63;p:64;p:65;p:66;p:67;p:68;p:69",
            "8|s;h;s;f;h",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = null;
            int bar = spec.indexOf('|');
            String head;
            try {
                head = make(Integer.parseInt(spec.substring(0, bar)));
            }
            catch (Throwable t) {
                head = "!" + t.getClass().getSimpleName();
            }
            out.append(head);
            boolean first = false;
            String steps = spec.substring(bar + 1);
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

    static String make(int room)
    {
        cur = ByteBuffer.allocateDirect(room);
        return "-";
    }

    static String doStep(String step)
    {
        int colon = step.indexOf(':');
        String op = (colon < 0) ? step : step.substring(0, colon);
        String rest = (colon < 0) ? "" : step.substring(colon + 1);

        if (cur == null) {
            throw new NullPointerException();
        }

        if (op.equals("p")) {
            cur.put((byte) Integer.parseInt(rest, 16));
            return "-";
        }
        if (op.equals("g")) {
            return Integer.toString(cur.get() & 0xff);
        }
        if (op.equals("P")) {
            cur.position(Integer.parseInt(rest));
            return "-";
        }
        if (op.equals("L")) {
            cur.limit(Integer.parseInt(rest));
            return "-";
        }
        if (op.equals("f")) {
            cur.flip();
            return "-";
        }
        if (op.equals("rw")) {
            cur.rewind();
            return "-";
        }
        if (op.equals("cl")) {
            cur.clear();
            return "-";
        }
        if (op.equals("cm")) {
            cur.compact();
            return "-";
        }
        if (op.equals("m")) {
            cur.mark();
            return "-";
        }
        if (op.equals("r")) {
            cur.reset();
            return "-";
        }
        if (op.equals("o")) {
            cur.order(ByteOrder.LITTLE_ENDIAN);
            return "-";
        }
        if (op.equals("I")) {
            cur.putInt(Integer.parseInt(rest));
            return "-";
        }
        if (op.equals("i")) {
            return Integer.toString(cur.getInt());
        }
        if (op.equals("d")) {
            cur = cur.duplicate();
            return "-";
        }
        if (op.equals("sl")) {
            cur = cur.slice();
            return "-";
        }
        if (op.equals("h")) {
            StringBuilder sb = new StringBuilder();
            for (int i = 0; i < cur.capacity(); i++) {
                sb.append(String.format("%02x", cur.get(i) & 0xff));
            }
            return sb.toString();
        }
        if (op.equals("s")) {
            return cur.position() + "/" + cur.limit() + "/" + cur.capacity()
                    + "/" + cur.remaining();
        }

        throw new RuntimeException("unknown step " + step);
    }
}
