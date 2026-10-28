import java.util.Calendar;
import java.util.GregorianCalendar;
import java.util.TimeZone;

/** What java answers to a run of settings and questions on one Gregorian calendar. */
public class GC118
{
    static final String SEP = String.valueOf((char) 16);

    static GregorianCalendar cur;

    public static void main(String[] args)
    {
        // Each row: the steps. The calendar is always the same one, in Greenwich.
        String[] ROWS = {
            "c;s:1:2000;s:2:0;s:5:1;f;m",
            "t:0;f;m",
            "t:1000000000000;f;m",
            "t:-1;f",
            "t:0;s:1:2000;s:2:1;s:5:29;m;f",
            "t:0;s:1:2000;s:2:1;s:5:30;m;f",
            "l:0;s:2:13;m",
            "l:0;s:1:2000;s:2:13;s:5:1;m",
            "t:0;a:1:1;a:2:1;f",
            "t:0;a:5:31;f",
            "t:0;a:5:-1;f",
            "t:0;r:2:13;f",
            "t:0;r:5:31;f",
            "t:0;c;s:1:1999;f;m",
            "t:0;c;m",
            "t:946684800000;s:11:0;s:12:0;s:13:0;f;m",
            "t:0;a:6:365;f;m",
            "t:0;r:3:5;f",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = new GregorianCalendar(TimeZone.getTimeZone("GMT"));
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

    static String doStep(String step)
    {
        int colon = step.indexOf(':');
        String op = (colon < 0) ? step : step.substring(0, colon);
        String rest = (colon < 0) ? "" : step.substring(colon + 1);

        if (op.equals("t")) {
            cur.setTimeInMillis(Long.parseLong(rest));
            return "-";
        }
        if (op.equals("l")) {
            cur.setLenient(rest.equals("1"));
            return "-";
        }
        if (op.equals("c")) {
            cur.clear();
            return "-";
        }
        if (op.equals("s")) {
            String[] bits = rest.split(":", -1);
            cur.set(Integer.parseInt(bits[0]), Integer.parseInt(bits[1]));
            return "-";
        }
        if (op.equals("a")) {
            String[] bits = rest.split(":", -1);
            cur.add(Integer.parseInt(bits[0]), Integer.parseInt(bits[1]));
            return "-";
        }
        if (op.equals("r")) {
            String[] bits = rest.split(":", -1);
            cur.roll(Integer.parseInt(bits[0]), Integer.parseInt(bits[1]));
            return "-";
        }
        if (op.equals("m")) {
            return Long.toString(cur.getTimeInMillis());
        }
        if (op.equals("f")) {
            return snapshot();
        }

        throw new RuntimeException("unknown step " + step);
    }

    static String snapshot()
    {
        int[] fields = {Calendar.YEAR, Calendar.MONTH, Calendar.DATE,
                Calendar.HOUR_OF_DAY, Calendar.MINUTE, Calendar.SECOND,
                Calendar.MILLISECOND, Calendar.DAY_OF_WEEK, Calendar.DAY_OF_YEAR,
                Calendar.WEEK_OF_YEAR};
        StringBuilder sb = new StringBuilder();
        for (int field : fields) {
            if (sb.length() > 0) {
                sb.append(",");
            }
            sb.append(cur.get(field));
        }
        return sb.toString();
    }
}
