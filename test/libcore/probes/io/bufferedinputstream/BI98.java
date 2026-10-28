import java.io.BufferedInputStream;
import java.io.ByteArrayInputStream;

/** What java answers to a run of asks over one BufferedInputStream. */
public class BI98
{
    static final String SEP = String.valueOf((char) 16);

    static BufferedInputStream cur;

    public static void main(String[] args) throws Exception
    {
        // Each row: the room the buffer has, the bytes underneath, the steps.
        String[] ROWS = {
            "4|61,62,63,64,65,66|r;r;r;r;r;r;r",
            "2|61,62,63,64|rb:6;rb:6",
            "2|61,62,63,64|rb:3;rb:3;rb:3",
            "2|61,62,63,64|mk:2;r;r;rs;r;r",
            "2|61,62,63,64,65,66|mk:1;r;r;rs",
            "2|61,62,63,64,65,66|mk:9;r;r;r;r;rs;r",
            "8|61,62,63,64|mk:9;r;r;r;r;rs;r",
            "2|61,62,63,64|rs;r",
            "2|61,62,63,64|ms",
            "2|61,62,63,64|sk:1;r;sk:5;r",
            "2|61,62,63,64|sk:0;sk:-1;r",
            "2|61,62,63,64|av;r;av;r;av;r;av;r;av",
            "2|61,62,63,64|cl;r",
            "2|61,62,63,64|cl;cl",
            "0|61,62,63|r;av",
            "1|61,62,63,64,65|r;r;r;r;r;r",
            "3|61,62,63,64,65,66,67|rb:0;rb:4;rb:4",
            "2|61,62,63,64|mk:0;rs;r;rs",
            "4|61,62,63,64,65,66|mk:2;sk:1;rs;r;r;r",
            "2|61,62,63,64|mk:2;cl;rs",
            "3|61,62,63,64,65|mk:2;rb:4;rs",
            "2|61,62,63,64|mk:2;rb:2;rs;rb:2",
            "1|61|r;r;rs",
            "2||r;av;sk:3",
            "2|61,62,63|r;mk:2;r;rs;r;r",
            "4|61,62,63,64,65,66,67,68|sk:3;mk:4;r;rs;r",
            "2|61,62,63,64|av;sk:2;av;sk:2;av",
            "3|61,62,63,64,65,66|r;r;r;mk:3;r;r;r;rs;r",
            "2|61,62,63,64,65,66|mk:1;r;r;r;rs;r",
            "4|61,62,63,64,65,66,67,68,69|rb:2;mk:2;rb:2;rs;rb:4",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = null;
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

    static String doStep(String step) throws Exception
    {
        int bar = step.indexOf('|');
        if (bar > 0) {
            int room = Integer.parseInt(step.substring(0, bar));
            byte[] under = bytesOf(step.substring(bar + 1));
            cur = new BufferedInputStream(new ByteArrayInputStream(under), room);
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
        if (op.equals("sk")) {
            return Long.toString(cur.skip(Long.parseLong(rest)));
        }
        if (op.equals("av")) {
            return Integer.toString(cur.available());
        }
        if (op.equals("ms")) {
            return cur.markSupported() ? "1" : "0";
        }
        if (op.equals("mk")) {
            cur.mark(Integer.parseInt(rest));
            return "-";
        }
        if (op.equals("rs")) {
            cur.reset();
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
