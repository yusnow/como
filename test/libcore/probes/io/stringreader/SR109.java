import java.io.StringReader;

/** What java answers to a run of asks over one StringReader. */
public class SR109
{
    static final String SEP = String.valueOf((char) 16);

    static StringReader cur;

    public static void main(String[] args) throws Exception
    {
        // Each row: the numbers of the characters in it, then the steps.
        String[] ROWS = {
            "97,98,99,100|r;r;r;r;r",
            "97,98,99,100|rb:2;rb:2;rb:2",
            "97,98,99,100|rb:3;rb:3",
            "97,98,99,100|sk:2;r;sk:5;r",
            "97,98,99,100|sk:0;sk:-1;r",
            "97,98,99,100|sk:9;r",
            "97,98,99,100|mk:0;r;r;rs;r",
            "97,98,99,100|rs;r",
            "97,98,99,100|r;rs;r",
            "97,98,99,100|r;r;mk:1;r;r;rs;r;r",
            "97,98,99,100|rd;r;rd;c;rd",
            "97,98,99,100|c;r",
            "97,98,99,100|c;c;rs",
            "97,98,99,100|c;sk:1",
            "|r;rb:2;rd;sk:1",
            "97|r;r;rb:2",
            "20013,25991,23383|r;r;rb:2",
            "97,98,99,100|rb:0;rb:3;rb:3",
            "97,98,99,100|mk:9;r;r;r;r;r;rs",
            "97,98,99,100|rb:4;rb:1;r",
            "97,98,99,100|mk:-1;r",
            "97,98,99,100|mk:2;c;mk:1;rs",
            "97,98,99,100|r;c;sk:1;av",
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
        String text;
        if (body.isEmpty()) {
            text = "";
        }
        else {
            StringBuilder sb = new StringBuilder();
            for (String one : body.split(",")) {
                sb.append((char) Integer.parseInt(one));
            }
            text = sb.toString();
        }
        cur = new StringReader(text);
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
            char[] buf = new char[Integer.parseInt(rest)];
            int count = cur.read(buf);
            StringBuilder sb = new StringBuilder();
            sb.append(count).append(':');
            for (int i = 0; i < Math.max(count, 0); i++) {
                sb.append((int) buf[i]).append(',');
            }
            return sb.toString();
        }
        if (op.equals("sk")) {
            return Long.toString(cur.skip(Long.parseLong(rest)));
        }
        if (op.equals("rd")) {
            return cur.ready() ? "1" : "0";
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
}
