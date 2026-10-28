import java.math.BigDecimal;

/** What java answers of the powers, the exact narrowings and the remainders. */
public class BD117
{
    static final String SEP = String.valueOf((char) 16);

    public static void main(String[] args)
    {
        // pow|<text>|<n>
        String[] POWERS = {
            "2|0", "2|1", "2|10", "-2|3", "-2|2", "0|0", "0|3", "0|-1",
            "2|-1", "1.5|3", "-1.5|2", "10|5", "1|100", "0.1|2",
        };

        // exact|<text>   byte, short, int, long
        String[] EXACTS = {
            "0", "1", "-1", "127", "128", "-128", "-129", "32767", "32768",
            "2147483647", "2147483648", "9223372036854775807", "1.0", "1.5",
            "1E+2", "0.00",
        };

        // divide/remainder|<a>|<b>
        String[] PARTS = {
            "7|2", "-7|2", "7|-2", "-7|-2", "7.5|2", "1|0.3", "100|7",
            "0|5", "-1|3", "12345678901234567890|7",
        };

        // trim|<text>   stripTrailingZeros, then scale and precision
        String[] TRIMS = {
            "1.00", "100", "0.000", "1E+3", "0.10", "123.4500", "-0.00",
            "1000.000",
        };

        // powerOfTen|<text>|<n>
        String[] TENS = {
            "1.23|3", "1.23|-3", "123|2", "0|5", "1E+5|-2",
        };

        // ulp|<text>
        String[] ULPS = {
            "1", "1.0", "0", "-1", "1E+5", "0.001", "1.00",
        };

        for (String one : POWERS) {
            String[] bits = one.split("\\|", -1);
            say("P", one, new String[] {
                ask(() -> new BigDecimal(bits[0])
                        .pow(Integer.parseInt(bits[1])).toString()),
            });
        }
        for (String one : EXACTS) {
            say("X", one, new String[] {
                ask(() -> Integer.toString(new BigDecimal(one).byteValueExact())),
                ask(() -> Integer.toString(new BigDecimal(one).shortValueExact())),
                ask(() -> Integer.toString(new BigDecimal(one).intValueExact())),
                ask(() -> Long.toString(new BigDecimal(one).longValueExact())),
            });
        }
        for (String one : PARTS) {
            String[] bits = one.split("\\|", -1);
            say("I", one, new String[] {
                ask(() -> new BigDecimal(bits[0])
                        .divideToIntegralValue(new BigDecimal(bits[1])).toString()),
                ask(() -> new BigDecimal(bits[0])
                        .remainder(new BigDecimal(bits[1])).toString()),
            });
        }
        for (String one : TRIMS) {
            say("Z", one, new String[] {
                ask(() -> {
                    BigDecimal one1 = new BigDecimal(one).stripTrailingZeros();
                    return one1.toString() + "|" + one1.scale()
                            + "|" + one1.precision();
                }),
            });
        }
        for (String one : TENS) {
            String[] bits = one.split("\\|", -1);
            say("T", one, new String[] {
                ask(() -> new BigDecimal(bits[0])
                        .scaleByPowerOfTen(Integer.parseInt(bits[1])).toString()),
            });
        }
        for (String one : ULPS) {
            say("U", one, new String[] {
                ask(() -> new BigDecimal(one).ulp().toString()),
            });
        }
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
