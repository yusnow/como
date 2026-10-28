import java.io.ByteArrayInputStream;
import java.io.IOException;
import java.io.PushbackInputStream;

/** What java answers to a run of asks over one PushbackInputStream. */
public class PB96
{
    static final String SEP = String.valueOf((char) 16);

    static PushbackInputStream cur;

    public static void main(String[] args) throws Exception
    {
        // Each row: the room the pushback buffer has, then the bytes of the
        // stream underneath, then the steps.
        String[] ROWS = {
            "1|61,62,63|r;r;r;r;av;ms",
            "1|61,62,63|r;u:7a;r;r;r",
            "2|61,62,63|u:31;u:32;r;r;r;r",
            "1|61,62,63|u:31;u:32",
            "3|61,62,63|uv:31,32,33;r;r;r;r",
            "2|61,62,63|uv:31,32,33",
            "4|61,62,63|uo:31,32,33:1:1;r;r",
            "4|61,62,63|uo:31,32,33:0:4",
            "4|61,62,63|uo:31,32,33:2:1;r;r",
            "4|61,62,63|uo:31,32,33:-1:1",
            "4|61,62,63|uo:31,32,33:0:-1",
            "2|61,62,63|rb:5;rb:5;rb:5",
            "2|61,62,63|rb:1;u:7a;rb:5",
            "2|61,62,63|r;rb:4;r",
            "2|61,62,63|sk:2;r;sk:5;r",
            "2|61,62,63|u:7a;sk:3;r",
            "2|61,62,63|sk:0;av;sk:-1",
            "2|61,62,63|av;r;av;u:31;av",
            "2|61,62,63|ms;rs;r;mk:0;cl;r",
            "2||r;av",
            "0|61,62,63|r;u:31",
            "2|61,62,63|cl;r",
            "2|61,62,63|cl;cl",
            "2|61,62,63|rb:0;rb:2;rb:2",
            "3|61,62,63,64|u:41;u:42;u:43;rb:6;rb:6",
            "1|61,62,63|r;u:31;u:32;r;r",
            "2|61,62,63|u:31;rb:3;r;r",
            "4|61,62,63,64|uo:31,32,33,34:1:2;rb:4",
            "2|61,62,63|sk:1;u:7a;sk:1;av;r",
            "2|61,62,63|r;r;r;av;r;av",
            "8|61,62,63,64,65|uv:41,42,43,44,45;r;r;r;r;r;r",
            "6|61,62,63|uo:31,32,33,34,35:2:2;uo:31,32,33,34:0:3;r;r;r;r;r",
            "4|61,62,63|uo:31,32,33,34:1:3;uo:35,36:0:2;rb:6",
            "8|61,62,63,64,65,66,67,68|uv:41,42,43,44,45,46,47,48;rb:10;av",
            "2|61,62,63|cl;av;r",
            "3|61,62,63|u:31;uv:32,33;r;r;r",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = null;
            // the head of the row makes the stream, the steps follow it
            int firstBar = spec.indexOf('|');
            int secondBar = spec.indexOf('|', firstBar + 1);
            String head;
            try {
                head = doStep(spec.substring(0, secondBar));
            }
            catch (Throwable t) {
                head = "!" + t.getClass().getSimpleName();
            }
            out.append(head);
            // the head is already an answer, so the first step needs a separator
            boolean first = false;
            String steps = spec.substring(secondBar + 1);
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

    static String doStep(String step) throws IOException
    {
        int bar = step.indexOf('|');
        if (bar > 0) {
            // the making of it: room, then the bytes underneath
            int room = Integer.parseInt(step.substring(0, bar));
            String rest = step.substring(bar + 1);
            byte[] under = bytesOf(rest);
            cur = new PushbackInputStream(new ByteArrayInputStream(under), room);
            return "-";
        }

        int colon = step.indexOf(':');
        String op = (colon < 0) ? step : step.substring(0, colon);
        String rest = (colon < 0) ? "" : step.substring(colon + 1);

        if (cur == null) {
            throw new NullPointerException();
        }

        if (op.equals("r")) {
            return Integer.toString(cur.read());
        }
        if (op.equals("rb")) {
            byte[] buf = new byte[Integer.parseInt(rest)];
            int count = cur.read(buf);
            return count + ":" + hexOf(buf, Math.max(count, 0));
        }
        if (op.equals("u")) {
            cur.unread(Integer.parseInt(rest, 16));
            return "-";
        }
        if (op.equals("uv")) {
            cur.unread(bytesOf(rest));
            return "-";
        }
        if (op.equals("uo")) {
            String[] bits = rest.split(":");
            byte[] all = bytesOf(bits[0]);
            cur.unread(all, Integer.parseInt(bits[1]), Integer.parseInt(bits[2]));
            return "-";
        }
        if (op.equals("sk")) {
            return Long.toString(cur.skip(Long.parseLong(rest)));
        }
        if (op.equals("av")) {
            return Integer.toString(cur.available());
        }
        if (op.equals("ms")) {
            return cur.markSupported() ? "1" : "0";
        }
        if (op.equals("rs")) {
            cur.reset();
            return "-";
        }
        if (op.equals("mk")) {
            cur.mark(Integer.parseInt(rest));
            return "-";
        }
        if (op.equals("cl")) {
            cur.close();
            return "-";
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

    static String hexOf(byte[] buf, int count)
    {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < count; i++) {
            sb.append(String.format("%02x", buf[i] & 0xff));
        }
        return sb.toString();
    }
}
