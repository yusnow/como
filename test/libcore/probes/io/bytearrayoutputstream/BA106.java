import java.io.ByteArrayOutputStream;

/** What java answers to a run of writes into one ByteArrayOutputStream. */
public class BA106
{
    static final String SEP = String.valueOf((char) 16);

    static ByteArrayOutputStream cur;
    static byte[] taken;
    static ByteArrayOutputStream other;

    public static void main(String[] args) throws Exception
    {
        // Each row: the room it starts with, then the steps.
        String[] ROWS = {
            "32|n;t;b:61;n;t",
            "32|b:61;b:62;b:63;n;t",
            "32|w:61,62,63;n;t",
            "32|w:61,62,63,64:1:2;n;t",
            "32|w:61,62,63:-1:1;n",
            "32|w:61,62,63:0:4;n",
            "1|b:61;b:62;b:63;b:64;n;t",
            "0|b:61;n;t",
            "32|b:61;b:62;r;n;t",
            "32|b:61;r;b:62;n;t",
            "32|b:61;s;b:62;p;n",
            "32|w:61,62,63;s;r;p;n",
            "32|b:61;s;b:62;s;p",
            "32|w:68,65,6c,6c,6f;t",
            "32|w:68,65,6c,6c,6f;d:utf-8",
            "32|w:e4,b8,ad;t",
            "32|w:e4,b8,ad;d:utf-8",
            "32|w:e4,b8,ad;d:ascii",
            "32|b:61;o;n",
            "32|b:61;b:62;o;n",
            "32|w:61,62,63;o;o;n",
            "32|b:61;c;n;c;f;b:62;n",
            "32|b:61;f;n",
            "32|w:ff,80,00;n",
            "32|w:00;n;t",
            "-1|b:61",
            "32|r;n;t",
            "32|w:61,62;w:63,64;n;t",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = null;
            taken = null;
            other = null;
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

    static String make(int room) throws Exception
    {
        cur = new ByteArrayOutputStream(room);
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

        if (op.equals("b")) {
            cur.write(Integer.parseInt(rest, 16));
            return "-";
        }
        if (op.equals("w")) {
            String[] bits = rest.split(":");
            byte[] all = bytesOf(bits[0]);
            if (bits.length == 1) {
                cur.write(all, 0, all.length);
            }
            else {
                cur.write(all, Integer.parseInt(bits[1]), Integer.parseInt(bits[2]));
            }
            return "-";
        }
        if (op.equals("n")) {
            return cur.size() + ":" + hexOf(cur.toByteArray());
        }
        if (op.equals("t")) {
            return cur.toString();
        }
        if (op.equals("d")) {
            return cur.toString(rest);
        }
        if (op.equals("r")) {
            cur.reset();
            return "-";
        }
        if (op.equals("s")) {
            taken = cur.toByteArray();
            return "-";
        }
        if (op.equals("p")) {
            return hexOf(taken);
        }
        if (op.equals("o")) {
            if (other == null) {
                other = new ByteArrayOutputStream();
            }
            cur.writeTo(other);
            return other.size() + ":" + hexOf(other.toByteArray());
        }
        if (op.equals("c")) {
            cur.close();
            return "-";
        }
        if (op.equals("f")) {
            cur.flush();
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

    static String hexOf(byte[] buf)
    {
        StringBuilder sb = new StringBuilder();
        for (byte b : buf) {
            sb.append(String.format("%02x", b & 0xff));
        }
        return sb.toString();
    }
}
