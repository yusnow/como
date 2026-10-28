import java.math.BigDecimal;
import java.math.RoundingMode;

/** What java answers of the rounding and the writings of a BigDecimal. */
public class BD116
{
    static final String SEP = String.valueOf((char) 16);

    public static void main(String[] args)
    {
        // round|work|<text>|<scale>|<mode>   the scale kept, two ways of asking
        String[] ROUNDS = {
            "1.005|2|4", "1.005|2|5", "1.005|2|6", "-1.005|2|4", "-1.005|2|6",
            "2.5|0|4", "2.5|0|6", "-2.5|0|4", "-2.5|0|3", "2.5|0|0",
            "2.5|0|1", "2.5|0|2", "2.5|0|7", "0.125|2|4", "0.125|2|5",
            "0.125|2|6", "999.99|0|0", "999.99|0|1", "-999.99|0|2",
            "-999.99|0|3", "1234.5678|2|6", "1234.5678|-2|4", "1E+10|2|4",
            "1E-10|2|4", "0.000|-2|4", "-0.000|2|4", "1|0|7",
        };

        // divide|two texts, no scale   and   divideScale|a|b|scale|mode
        String[] EXACT = {
            "1|2", "1|3", "10|4", "100|8", "2.5|0.5", "1|0", "0|5", "-1|3",
            "1E+10|3", "12345678901234567890|2",
        };
        String[] SCALED = {
            "1|3|5|4", "1|3|5|5", "1|3|5|6", "1|3|5|0", "1|3|5|1",
            "1|3|5|2", "1|3|5|3", "1|3|5|7", "-1|3|2|4", "2|3|0|6",
            "1|0|5|4", "10|4|3|4",
        };

        // write|<text>   plain, engineering, plain java
        String[] WRITES = {
            "0", "0.00", "-0.00", "1", "-1", "1.5", "1E+10", "1E-10",
            "1.23E+7", "1.23E-7", "12345678901234567890", "0.000001",
            "1000000", "100000000000000000000", "1E+100", "-1E-100",
        };

        // move|<text>|<n>   left and right
        String[] MOVES = {
            "1|3", "1|-3", "123.456|2", "123.456|-2", "0|5", "1E+10|5",
        };

        for (String one : ROUNDS) {
            String[] bits = one.split("\\|", -1);
            say("S", one, roundOf(bits[0],
                    Integer.parseInt(bits[1]), Integer.parseInt(bits[2])));
        }
        for (String one : EXACT) {
            String[] bits = one.split("\\|", -1);
            say("D", one, new String[] {
                ask(() -> new BigDecimal(bits[0]).divide(new BigDecimal(bits[1])).toString()),
            });
        }
        for (String one : SCALED) {
            String[] bits = one.split("\\|", -1);
            int scale = Integer.parseInt(bits[2]);
            RoundingMode mode = RoundingMode.values()[Integer.parseInt(bits[3])];
            say("E", one, new String[] {
                ask(() -> new BigDecimal(bits[0]).divide(new BigDecimal(bits[1]),
                        scale, mode).toString()),
            });
        }
        for (String one : WRITES) {
            say("W", one, new String[] {
                ask(() -> new BigDecimal(one).toPlainString()),
                ask(() -> new BigDecimal(one).toEngineeringString()),
                ask(() -> new BigDecimal(one).toString()),
            });
        }
        for (String one : MOVES) {
            String[] bits = one.split("\\|", -1);
            int n = Integer.parseInt(bits[1]);
            say("M", one, new String[] {
                ask(() -> new BigDecimal(bits[0]).movePointLeft(n).toString()),
                ask(() -> new BigDecimal(bits[0]).movePointRight(n).toString()),
            });
        }
    }

    static String[] roundOf(String text, int scale, int mode)
    {
        RoundingMode rm = RoundingMode.values()[mode];
        String rounded = ask(() -> {
            BigDecimal one = new BigDecimal(text).setScale(scale, rm);
            String scale2;
            String precision;
            try {
                scale2 = Integer.toString(one.scale());
                precision = Integer.toString(one.precision());
            }
            catch (Throwable t) {
                scale2 = "!" + t.getClass().getSimpleName();
                precision = scale2;
            }
            return one.toString() + "|" + scale2 + "|" + precision;
        });
        String plain = ask(() -> new BigDecimal(text).setScale(scale).toString());
        return new String[] {rounded, plain};
    }

    interface OneAnswer {
        String answer();
    }

    static String ask(OneAnswer what)
    {
        try {
            return what.answer();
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
