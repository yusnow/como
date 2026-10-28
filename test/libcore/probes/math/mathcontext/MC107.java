import java.math.MathContext;
import java.math.RoundingMode;

/**
 * What java answers of a MathContext made three ways, and of a text read as one.
 * The hash of one is left out: java's MathContext.hashCode() is built on the
 * identity hash of a rounding mode constant, which is not a thing that can be
 * written into a table.
 */
public class MC107
{
    static final String SEP = String.valueOf((char) 16);

    /** Ways of making one: "p:<precision>", "q:<precision>:<mode>", "t:<text>". */
    static final String[] SPECS = {
        "p:0", "p:1", "p:9", "p:34", "p:100", "p:-1", "p:-100",
        "q:9:0", "q:9:1", "q:9:4", "q:9:6", "q:9:7", "q:0:0", "q:5:3",
        "t:precision=9 roundingMode=HALF_UP",
        "t:precision=9 roundingMode=UNNECESSARY",
        "t:precision=34 roundingMode=HALF_EVEN",
        "t:precision=0 roundingMode=HALF_UP",
        "t:precision=-1 roundingMode=HALF_UP",
        "t:9", "t:+9", "t: 9 ", "t:9 HALF_UP", "t:",
        "t:precision=9", "t:precision=9 roundingMode=FOO",
        "t:precision=9 roundingMode=half_up", "t:9HALF_UP",
    };

    public static void main(String[] args)
    {
        for (String spec : SPECS) {
            say("Q", spec, answersOf(spec));
        }
    }

    static String[] answersOf(String spec)
    {
        MathContext made;
        try {
            made = make(spec);
        }
        catch (Throwable t) {
            return new String[] {"!" + t.getClass().getSimpleName()};
        }
        return new String[] {
            Integer.toString(made.getPrecision()),
            Integer.toString(made.getRoundingMode().ordinal()),
            made.toString(),
            made.equals(make(spec)) ? "1" : "0",
        };
    }

    static MathContext make(String spec)
    {
        String[] bits = spec.split(":", -1);
        if (bits[0].equals("p")) {
            return new MathContext(Integer.parseInt(bits[1]));
        }
        if (bits[0].equals("q")) {
            return new MathContext(Integer.parseInt(bits[1]),
                    RoundingMode.values()[Integer.parseInt(bits[2])]);
        }
        return new MathContext(bits[1]);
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
