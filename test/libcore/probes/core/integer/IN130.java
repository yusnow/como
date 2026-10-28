/**
 * What java answers of a text read by decode, which reads the prefixes that
 * parseInt does not: 0x and # for hexadecimal, a leading nought for octal.
 */
public class IN130
{
    static final String SEP = String.valueOf((char) 16);

    static final String[] TEXTS = {
        "0", "1", "-1", "+1", "10", "010", "0x10", "0X10", "#10", "-0x10",
        "+0x10", "0x", "0b10", "-010", "+010", "0x1f", "#1F", "00", "0x0",
        " 0x10", "0x10 ", "0xg", "-", "+", "",
        "0x7fffffff", "0x80000000", "077777777777", "0xffffffff",
        "0x7fff", "0x8000", "0177777", "0x7f", "0x80", "0377",
    };

    public static void main(String[] args)
    {
        for (String text : TEXTS) {
            say(text, new String[] {
                ask(() -> Integer.toString(Integer.decode(text))),
                ask(() -> Long.toString(Long.decode(text))),
                ask(() -> Short.toString(Short.decode(text))),
                ask(() -> Byte.toString(Byte.decode(text))),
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

    static void say(String spec, String[] answers)
    {
        StringBuilder out = new StringBuilder();
        for (String one : answers) {
            if (out.length() > 0) {
                out.append(SEP);
            }
            out.append(one);
        }
        System.out.println("Q" + SEP + spec + SEP + out);
    }
}
