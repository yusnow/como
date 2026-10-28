/**
 * What java answers of the three ways in: valueOf reads a decimal text and
 * throws, getInteger reads a system property by decode's rules and answers
 * null instead of throwing.
 */
public class IN133
{
    static final String SEP = String.valueOf((char) 16);

    static final String[] TEXTS = {
        "10", "-10", "0x10", "010", " 10", "10 ", "", "abc", "+10", "2147483648",
    };

    static final String[] PROPERTIES = {
        "10", "0x10", "#10", "010", " 10 ", "abc", "", "-0x10", "0x80000000",
        "2147483648",
    };

    public static void main(String[] args)
    {
        for (String text : TEXTS) {
            say("V", text, new String[] {
                ask(() -> Integer.toString(Integer.valueOf(text))),
            });
        }

        for (int i = 0; i < PROPERTIES.length; i++) {
            String name = "como.probe." + i;
            System.setProperty(name, PROPERTIES[i]);
            final int index = i;
            say("G", PROPERTIES[i], new String[] {
                ask(() -> {
                    Integer value = Integer.getInteger("como.probe." + index);
                    return (value == null) ? "null" : value.toString();
                }),
                ask(() -> Integer.toString(Integer.getInteger("como.probe." + index, 7))),
            });
        }

        say("N", "(absent)", new String[] {
            ask(() -> {
                Integer value = Integer.getInteger("como.probe.not.there");
                return (value == null) ? "null" : value.toString();
            }),
            ask(() -> Integer.toString(Integer.getInteger("como.probe.not.there", 7))),
        });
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
        System.out.println("Q" + SEP + kind + SEP + spec + SEP + out);
    }
}
