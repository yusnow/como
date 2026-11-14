import java.util.Calendar;
import java.util.GregorianCalendar;
import java.util.TimeZone;

/**
 * What a Gregorian calendar in Greenwich answers at the edge of a long.
 *
 * The moments a calendar can be asked about reach past the point where
 * `days * 86400000` runs out of a long (106751991167 whole days fit, the next
 * one does not), and java's long arithmetic wraps there rather than refusing.
 * Each line below is one moment: the moment itself, the moment asked back, and
 * the eight fields a calendar answers of it.
 *
 * The C++ side of the test holds the same rows
 * (test/libcore/como/util/gregoriancalendar, WhatTheCalendarAnswersAtTheEdgeOfALong)
 * and compares them.
 */
public class EdgeOfALong
{
    public static void main(String[] args)
    {
        long[] moments = {
            Long.MAX_VALUE,
            Long.MIN_VALUE,
            0L,
            1L,
            -1L,
            106751991167L * 86400000L,      // the last whole day that fits
            106751991168L * 86400000L,      // the first one that does not
            -106751991167L * 86400000L,
            9223372036854775000L,
            -9223372036854775000L
        };

        int[] fields = {
            Calendar.ERA, Calendar.YEAR, Calendar.MONTH,
            Calendar.DAY_OF_MONTH, Calendar.HOUR_OF_DAY,
            Calendar.MINUTE, Calendar.SECOND, Calendar.MILLISECOND
        };

        for (long moment : moments) {
            GregorianCalendar calendar = new GregorianCalendar(TimeZone.getTimeZone("GMT"));
            calendar.setTimeInMillis(moment);
            StringBuilder line = new StringBuilder();
            line.append(moment).append(" | ").append(calendar.getTimeInMillis());
            for (int field : fields) {
                line.append(" | ").append(calendar.get(field));
            }
            System.out.println(line);
        }
    }
}
