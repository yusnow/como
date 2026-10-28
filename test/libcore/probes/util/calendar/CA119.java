import java.util.Calendar;
import java.util.GregorianCalendar;
import java.util.TimeZone;

/** What java answers of the least and greatest a field may be, and of the weeks. */
public class CA119
{
    static final String SEP = String.valueOf((char) 16);

    public static void main(String[] args)
    {
        // one|<millis>|<field>   the six questions of a field at a moment
        String[] ONES = {
            "0|1", "0|2", "0|5", "0|7", "0|6", "0|3", "0|11", "0|13", "0|14",
            "0|0", "0|15", "0|9", "0|16", "0|17", "0|4",
            "951782400000|2", "951782400000|5",
            "983750400000|2", "983750400000|5",
            "946684800000|3", "946684800000|6",
            "4102444800000|1",
        };

        // weeks|<millis>|<firstDay>|<minimalDays>|<field>
        String[] WEEKS = {
            "946684800000|1|1|3", "946684800000|1|7|3", "946684800000|2|1|3",
            "946684800000|2|7|3", "946684800000|1|4|3",
            "915148800000|1|1|3", "915148800000|1|7|3",
        };

        for (String one : ONES) {
            String[] bits = one.split("\\|", -1);
            Calendar cal = calendar(Long.parseLong(bits[0]));
            int field = Integer.parseInt(bits[1]);
            say("M", one, new String[] {
                askInt(cal, () -> cal.getMinimum(field)),
                askInt(cal, () -> cal.getMaximum(field)),
                askInt(cal, () -> cal.getGreatestMinimum(field)),
                askInt(cal, () -> cal.getLeastMaximum(field)),
                askInt(cal, () -> cal.getActualMaximum(field)),
                askInt(cal, () -> cal.getActualMinimum(field)),
            });
        }
        for (String one : WEEKS) {
            String[] bits = one.split("\\|", -1);
            Calendar cal = calendar(Long.parseLong(bits[0]));
            cal.setFirstDayOfWeek(Integer.parseInt(bits[1]));
            cal.setMinimalDaysInFirstWeek(Integer.parseInt(bits[2]));
            say("W", one, new String[] {
                askInt(cal, () -> cal.get(Calendar.WEEK_OF_YEAR)),
                askInt(cal, () -> cal.getActualMaximum(Calendar.WEEK_OF_YEAR)),
                askInt(cal, () -> cal.getFirstDayOfWeek()),
                askInt(cal, () -> cal.getMinimalDaysInFirstWeek()),
                askInt(cal, () -> cal.getWeekYear()),
            });
        }
    }

    static Calendar calendar(long millis)
    {
        GregorianCalendar cal = new GregorianCalendar(TimeZone.getTimeZone("GMT"));
        cal.setTimeInMillis(millis);
        return cal;
    }

    interface OneAnswer {
        int answer();
    }

    static String askInt(Calendar cal, OneAnswer what)
    {
        try {
            return Integer.toString(what.answer());
        }
        catch (Throwable t) {
            return "!" + t.getClass().getSimpleName();
        }
    }

    static void say(String kind, String spec, String[] answers)
    {
        StringBuilder out = new StringBuilder();
        for (String one : answers) {
            if (out.length() > 0) {
                out.append(SEP);
            }
            out.append(one);
        }
        System.out.println(kind + SEP + spec + SEP + out);
    }
}
