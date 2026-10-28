import java.io.ByteArrayInputStream;

/** What java answers to a run of asks over one ByteArrayInputStream. */
public class BAI108
{
    static final String SEP = String.valueOf((char) 16);

    static ByteArrayInputStream cur;

    public static void main(String[] args) throws Exception
    {
        // Each row: the bytes, then the window inside them, then the steps.
        String[] ROWS = {
            "61,62,63,64|0:-1|r;r;r;r;r",
            "61,62,63,64|0:-1|rb:2;rb:2;rb:2",
            "61,62,63,64|1:2|r;r;r;av",
            "61,62,63,64|1:0|r;av",
            "61,62,63,64|4:0|r;av",
            "61,62,63,64|0:-1|av;r;av;r;av",
            "61,62,63,64|0:-1|mk:0;r;r;rs;r",
            "61,62,63,64|0:-1|mk:0;rs;rs;r",
            "61,62,63,64|0:-1|rs;r",
            "61,62,63,64|0:-1|r;rs;r",
            "61,62,63,64|0:-1|sk:2;r;sk:5;r",
            "61,62,63,64|0:-1|sk:0;sk:-1;r",
            "61,62,63,64|0:-1|sk:9;av;r",
            "61,62,63,64|0:-1|c;r;av",
            "61,62,63,64|0:-1|c;c;rs",
            "61,62,63,64|0:-1|mk:2;r;r;r;rs;r;r",
            "61,62,63,64|0:-1|mk:2;rb:3;rs;rb:3",
            "61,62,63,64|0:-1|rb:0;rb:3;rb:3",
            "61,62,63,64|0:-1|r;mk:1;sk:1;rs;r;r",
            "|0:-1|r;av;sk:3",
            "61,62,63,64|-1:2|r",
            "61,62,63,64|0:9|r;av",
            "61,62,63,64|0:-1|av;sk:1;av;sk:3;av",
            "61,62,63,64|2:-1|r;r;r;av",
            "61,62,63,64|0:-1|mk:9;rs;r;r;r;r;r;rs",
            "61,62,63,64|0:-1|rb:4;rb:1;r",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = null;
            int firstBar = spec.indexOf('|');
            int secondBar = spec.indexOf('|', firstBar + 1);
            String head;
            try {
                head = make(spec.substring(0, firstBar),
                        spec.substring(firstBar + 1, secondBar));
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

    static String make(String body, String window) throws Exception
    {
        byte[] all = bytesOf(body);
        String[] bits = window.split(":", -1);
        int offset = Integer.parseInt(bits[0]);
        int length = Integer.parseInt(bits[1]);
        if (length < 0) {
            cur = new ByteArrayInputStream(all, offset, all.length - offset);
        }
        else {
            cur = new ByteArrayInputStream(all, offset, length);
        }
        return "-";
    }

    static String doStep(String step) throws Exception
    {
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
        if (op.equals("mk")) {
            cur.mark(Integer.parseInt(rest));
            return "-";
        }
        if (op.equals("rs")) {
            cur.reset();
            return "-";
        }
        if (op.equals("c")) {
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
