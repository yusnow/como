import java.io.StringWriter;

/** What java answers to a run of writes and appends into one StringWriter. */
public class SW111
{
    static final String SEP = String.valueOf((char) 16);

    static StringWriter cur;

    public static void main(String[] args) throws Exception
    {
        // Each row: no head to make, so the row starts with the first step.
        String[] ROWS = {
            "c:97;n;c:98;n",
            "s:97,98,99;n",
            "s:97,98,99:1:2;n",
            "s:97,98,99:0:4;n",
            "s:97,98,99:-1:1;n",
            "s:;n",
            "a:97,98;n",
            "a:97,98:0:1;n",
            "a:97,98:1:5;n",
            "ac:90;n;ac:122",
            "an;n",
            "c:97;a:98;ac:99;s:100;n",
            "c:97;f;n",
            "cl;c:97;n",
            "c:97;cl;n",
            "cl;cl;c:97",
            "cl;f;c:97;n",
            "s:20013,25991;n",
            "c:97;n;s:98;n;c:99;n",
            "a:;n",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = new StringWriter();
            boolean first = true;
            for (String step : spec.split(";", -1)) {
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

        if (op.equals("c")) {
            cur.write(Integer.parseInt(rest));
            return "-";
        }
        if (op.equals("s")) {
            String[] bits = rest.split(":", -1);
            String text = textOf(bits[0]);
            if (bits.length == 1) {
                cur.write(text);
            }
            else {
                cur.write(text, Integer.parseInt(bits[1]), Integer.parseInt(bits[2]));
            }
            return "-";
        }
        if (op.equals("a")) {
            String[] bits = rest.split(":", -1);
            String text = textOf(bits[0]);
            if (bits.length == 1) {
                cur.append(text);
            }
            else {
                cur.append(text, Integer.parseInt(bits[1]), Integer.parseInt(bits[2]));
            }
            return "-";
        }
        if (op.equals("ac")) {
            cur.append((char) Integer.parseInt(rest));
            return "-";
        }
        if (op.equals("an")) {
            cur.append(null);
            return "-";
        }
        if (op.equals("n")) {
            String sofar = cur.toString();
            StringBuilder sb = new StringBuilder();
            sb.append(sofar.length()).append(':');
            for (int i = 0; i < sofar.length(); i++) {
                sb.append((int) sofar.charAt(i)).append(',');
            }
            return sb.toString();
        }
        if (op.equals("f")) {
            cur.flush();
            return "-";
        }
        if (op.equals("cl")) {
            cur.close();
            return "-";
        }

        throw new RuntimeException("unknown step " + step);
    }

    static String textOf(String text)
    {
        if (text.isEmpty()) {
            return "";
        }
        StringBuilder sb = new StringBuilder();
        for (String one : text.split(",")) {
            sb.append((char) Integer.parseInt(one));
        }
        return sb.toString();
    }
}
