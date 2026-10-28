import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

/** What java answers to a run of asks over one FileInputStream. */
public class FI112
{
    static final String SEP = String.valueOf((char) 16);

    static FileInputStream cur;

    public static void main(String[] args) throws Exception
    {
        // Each row: the bytes of the file, then the steps.
        String[] ROWS = {
            "61,62,63,64|r;r;r;r;r",
            "61,62,63,64|rb:2;rb:2;rb:2",
            "61,62,63,64|rb:5;rb:5",
            "61,62,63,64|av;r;av;r;av;r;av;r;av",
            "61,62,63,64|sk:2;r;sk:5;r",
            "61,62,63,64|sk:0;sk:-1;r",
            "61,62,63,64|sk:9;av;r",
            "61,62,63,64|c;r",
            "61,62,63,64|c;av",
            "61,62,63,64|c;c;r",
            "61,62,63,64|r;c;r",
            "|r;av;rb:2",
            "61|r;r;rb:2",
            "61,62,63,64|rb:0;rb:3;rb:3",
            "ff,80,00,7f|r;r;r;r",
            "61,62,63,64|rb:4;rb:1;r",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = null;
            int bar = spec.indexOf('|');
            String head;
            try {
                head = make(spec.substring(0, bar));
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

    static String make(String body) throws Exception
    {
        File file = new File("/tmp/como_fis_probe.bin");
        try (FileOutputStream out = new FileOutputStream(file)) {
            out.write(bytesOf(body));
        }
        cur = new FileInputStream(file);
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
            StringBuilder sb = new StringBuilder();
            sb.append(count).append(":");
            for (int i = 0; i < Math.max(count, 0); i++) {
                sb.append(String.format("%02x", buf[i] & 0xff));
            }
            return sb.toString();
        }
        if (op.equals("sk")) {
            return Long.toString(cur.skip(Long.parseLong(rest)));
        }
        if (op.equals("av")) {
            return Integer.toString(cur.available());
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
}
