import java.io.BufferedWriter;
import java.io.StringWriter;

/** What java answers to a run of writes through one BufferedWriter. */
public class BW110
{
    static final String SEP = String.valueOf((char) 16);

    static BufferedWriter cur;
    static StringWriter sink;

    public static void main(String[] args) throws Exception
    {
        // Each row: the room, then the steps.
        String[] ROWS = {
            "8|c:97;n;s:98,99;n;f;n",
            "8|c:97;s:98,99,100;n;nl;n",
            "4|c:97;c:98;c:99;c:100;c:101;n",
            "1|c:97;c:98;c:99;n",
            "8|s:97,98,99,100,101,102,103,104,105;n",
            "4|s:97,98,99,100,101;n",
            "8|w:97,98,99:1:1;n",
            "8|w:97,98,99:0:4;n",
            "8|w:97,98,99:-1:1;n",
            "8|c:97;f;f;n",
            "8|c:97;cl;n",
            "8|c:97;cl;cl",
            "8|c:97;cl;c:98",
            "8|c:97;cl;f",
            "8|c:97;cl;n",
            "8|nl;nl;n",
            "8|s:20013,25991;n",
            "8|a:97;a:98,99;n",
            "8|a:97;n;f",
            "0|c:97;n",
            "8|c:97;s:;n",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = null;
            sink = null;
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
        sink = new StringWriter();
        cur = new BufferedWriter(sink, room);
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

        if (op.equals("c")) {
            cur.write(Integer.parseInt(rest));
            return "-";
        }
        if (op.equals("s")) {
            String text = textOf(rest);
            cur.write(text, 0, text.length());
            return "-";
        }
        if (op.equals("w")) {
            String[] bits = rest.split(":");
            String text = textOf(bits[0]);
            cur.write(text, Integer.parseInt(bits[1]), Integer.parseInt(bits[2]));
            return "-";
        }
        if (op.equals("a")) {
            cur.append(textOf(rest));
            return "-";
        }
        if (op.equals("n")) {
            String sofar = sink.toString();
            StringBuilder sb = new StringBuilder();
            sb.append(sofar.length()).append(':');
            for (int i = 0; i < sofar.length(); i++) {
                sb.append((int) sofar.charAt(i)).append(',');
            }
            return sb.toString();
        }
        if (op.equals("nl")) {
            cur.newLine();
            return "-";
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
