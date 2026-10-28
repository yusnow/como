import java.io.BufferedOutputStream;
import java.io.ByteArrayOutputStream;

/** What java answers to a run of writes through one BufferedOutputStream. */
public class BO99
{
    static final String SEP = String.valueOf((char) 16);

    static BufferedOutputStream cur;
    static ByteArrayOutputStream sink;

    public static void main(String[] args) throws Exception
    {
        // Each row: the room the buffer has, then the writes in order.
        String[] ROWS = {
            "4|b:61;n;b:62;n;f;n",
            "4|b:61;b:62;b:63;b:64;n;b:65;n",
            "4|w:61,62;n;w:63,64;n;w:65,66;n",
            "2|w:61,62,63;n",
            "2|w:61;n;w:62;n;w:63;n",
            "8|w:61,62,63,64,65,66,67,68;n;w:69;n",
            "4|w:;n;w:61;n",
            "4|b:61;f;f;n",
            "4|b:61;c;n",
            "4|b:61;c;c",
            "4|b:61;c;b:62",
            "1|b:61;b:62;b:63;n",
            "1|w:61,62;n",
            "8|w:61,62,63;n;f;w:64,65,66,67,68,69,70,71,72;n",
            "4|b:61;b:62;b:63;b:64;b:65;b:66;b:67;b:68;b:69;n",
            "3|w:61,62,63,64;n;w:65;n",
            "3|w:61,62;w:63,64;n;f;n",
            "16|w:61,62,63,64,65,66,67,68,69,6a,6b,6c,6d,6e,6f,70;n;w:71;n;f;n",
            "2|w:61,62,63,64,65,66;n;n",
            "4|b:ff;n;b:80;n;f;n",
            "0|b:61;n",
            "2|w:61;c;b:62;f",
            "4|b:61;b:62;c;n",
            "2|b:61;w:62,63,64;n",
            "4|w:61,62,63;n;f;n;c;n",
            "8|b:61;c;b:62",
            "2|b:61;b:62;b:63;f;n;b:64;n",
            "4|w:61,62,63,64,65;n;f;n",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = null;
            sink = null;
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

    static String make(String room) throws Exception
    {
        sink = new ByteArrayOutputStream();
        cur = new BufferedOutputStream(sink, Integer.parseInt(room));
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

        if (op.equals("w")) {
            byte[] all = bytesOf(rest);
            cur.write(all, 0, all.length);
            return "-";
        }
        if (op.equals("b")) {
            cur.write(Integer.parseInt(rest, 16));
            return "-";
        }
        if (op.equals("f")) {
            cur.flush();
            return "-";
        }
        if (op.equals("c")) {
            cur.close();
            return "-";
        }
        if (op.equals("n")) {
            byte[] sofar = sink.toByteArray();
            StringBuilder sb = new StringBuilder();
            for (byte b : sofar) {
                sb.append(String.format("%02x", b & 0xff));
            }
            return sofar.length + ":" + sb;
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
