/** What java answers of texts whose figures are not the ascii ones. */
public class IN129
{
    static final String SEP = String.valueOf((char) 16);

    /** Each row: the characters of the text, as their figures, split by commas. */
    static final String[] TEXTS = {
        "ff11,ff12,ff13",   // fullwidth 1 2 3
        "0661,0662,0663",   // arabic-indic 1 2 3
        "0967,0968,0969",   // devanagari 1 2 3
        "06f1,06f2,06f3",   // extended arabic-indic 1 2 3
        "ff11",             // fullwidth 1 alone
        "00b2",             // superscript two: a figure, but not a digit
        "ff0b,ff11",        // fullwidth plus, fullwidth 1
        "ff11,20,ff12",     // fullwidth 1, a space, fullwidth 2
        "ff11,ff12",        // two digits, for the radix sixteen reading
        "0031,0662",        // ascii 1 then arabic-indic 2
    };

    public static void main(String[] args)
    {
        int[] radixes = {10, 16, 36};
        for (String spec : TEXTS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            String text = textOf(spec);
            for (int i = 0; i < radixes.length; i++) {
                String answer;
                try {
                    answer = Integer.toString(Integer.parseInt(text, radixes[i]));
                }
                catch (Throwable t) {
                    answer = "!" + t.getClass().getSimpleName();
                }
                if (i > 0) {
                    out.append(SEP);
                }
                out.append(answer);
            }
            System.out.println(out.toString());
        }
    }

    static String textOf(String spec)
    {
        StringBuilder sb = new StringBuilder();
        for (String one : spec.split(",")) {
            sb.append((char) Integer.parseInt(one, 16));
        }
        return sb.toString();
    }
}
