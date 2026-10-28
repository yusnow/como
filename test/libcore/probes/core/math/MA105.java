/** What java answers of a number, of a pair, and of the whole-number divisions. */
public class MA105
{
    static final String SEP = String.valueOf((char) 16);

    /** The doubles asked about, as the bits they are made of. */
    static final long[] DOUBLES = {
        0x0000000000000000L, 0x8000000000000000L, 0x3ff0000000000000L,
        0xbff0000000000000L, 0x3fe0000000000000L, 0x4004000000000000L,
        0xc00c000000000000L, 0x7fefffffffffffffL, 0xffefffffffffffffL,
        0x0010000000000000L, 0x0000000000000001L, 0x7ff0000000000000L,
        0xfff0000000000000L, 0x7ff8000000000000L, 0x400921fb54442d18L,
        0xc00921fb54442d18L, 0x7e37e43c8800759cL, 0x54b249ad2594c37dL,
        0x4008000000000000L, 0xc008000000000000L, 0x4330000000000000L,
        0x3ff8000000000000L,
    };

    /** The whole numbers asked about. */
    static final int[] INTS = {
        0, 1, -1, 7, -7, 6, -6, Integer.MAX_VALUE, Integer.MIN_VALUE, 100, -100,
    };

    /** The pairs asked about, as the bits of the two values. */
    static final long[] PAIRS = {
        0x4008000000000000L, 0x4000000000000000L,
        0xc008000000000000L, 0x4000000000000000L,
        0x400921fb54442d18L, 0x4000000000000000L,
        0x3ff0000000000000L, 0xbff0000000000000L,
        0x7ff8000000000000L, 0x3ff0000000000000L,
    };

    public static void main(String[] args)
    {
        for (long bits : DOUBLES) {
            say("D", Long.toHexString(bits), answersOfDouble(Double.longBitsToDouble(bits)));
        }
        for (int value : INTS) {
            say("I", Integer.toHexString(value), answersOfInt(value));
        }
        for (long bits : PAIRS) {
            double one = Double.longBitsToDouble(bits);
            say("R", Long.toHexString(bits), new String[] {
                bitsOf(Math.IEEEremainder(one, 3.0)),
                bitsOf(Math.copySign(one, -1.0)),
            });
        }
    }

    static String[] answersOfDouble(double value)
    {
        return new String[] {
            bitsOf(Math.abs(value)),
            Integer.toHexString(Float.floatToRawIntBits((float) value)),
            bitsOf(Math.ceil(value)),
            bitsOf(Math.floor(value)),
            bitsOf(Math.rint(value)),
            Long.toString(Math.round(value)),
            bitsOf(Math.signum(value)),
            bitsOf(Math.ulp(value)),
            bitsOf(Math.nextUp(value)),
            bitsOf(Math.nextDown(value)),
            Integer.toString(Math.getExponent(value)),
            // both angle conversions are left out: the Android source this
            // library ports divides by PI, while the JDK on this machine
            // multiplies by a precomputed constant, so the two differ by one
            // ulp on some angles and the JDK cannot be the truth here
            bitsOf(Math.sqrt(value)),
        };
    }

    static String[] answersOfInt(int value)
    {
        String div4;
        String mod4;
        String divMinus4;
        String modMinus4;
        String divZero;
        String modZero;
        try {
            div4 = Integer.toString(Math.floorDiv(value, 4));
        }
        catch (Throwable t) {
            div4 = "!" + t.getClass().getSimpleName();
        }
        try {
            mod4 = Integer.toString(Math.floorMod(value, 4));
        }
        catch (Throwable t) {
            mod4 = "!" + t.getClass().getSimpleName();
        }
        try {
            divMinus4 = Integer.toString(Math.floorDiv(value, -4));
        }
        catch (Throwable t) {
            divMinus4 = "!" + t.getClass().getSimpleName();
        }
        try {
            modMinus4 = Integer.toString(Math.floorMod(value, -4));
        }
        catch (Throwable t) {
            modMinus4 = "!" + t.getClass().getSimpleName();
        }
        try {
            divZero = Integer.toString(Math.floorDiv(value, 0));
        }
        catch (Throwable t) {
            divZero = "!" + t.getClass().getSimpleName();
        }
        try {
            modZero = Integer.toString(Math.floorMod(value, 0));
        }
        catch (Throwable t) {
            modZero = "!" + t.getClass().getSimpleName();
        }
        long wide = value;
        return new String[] {
            Integer.toString(Math.abs(value)),
            Integer.toString(Math.max(value, 0)),
            Integer.toString(Math.min(value, 0)),
            div4, mod4, divMinus4, modMinus4, divZero, modZero,
            Long.toString(Math.abs(wide)),
            Long.toString(Math.floorDiv(wide, 4L)),
            Long.toString(Math.floorMod(wide, 4L)),
        };
    }

    static String bitsOf(double value)
    {
        return Long.toHexString(Double.doubleToRawLongBits(value));
    }

    static String flag(boolean said)
    {
        return said ? "1" : "0";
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
