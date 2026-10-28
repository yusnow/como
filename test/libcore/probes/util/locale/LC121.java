import java.util.Locale;

/** What java answers of the names and the codes of a handful of locales. */
public class LC121
{
    static final String SEP = String.valueOf((char) 16);

    static final String[] TAGS = {
        "en", "en-US", "en-GB", "fr", "fr-FR", "fr-CA", "de", "de-AT",
        "ja", "ja-JP", "zh", "zh-CN", "zh-TW", "ru", "pt", "pt-BR",
        "es", "it", "ko", "ar", "he", "th", "tr", "pl", "nl",
    };

    public static void main(String[] args)
    {
        for (String tag : TAGS) {
            Locale one = Locale.forLanguageTag(tag);
            say("L", tag, new String[] {
                one.toString(),
                ask(() -> one.getISO3Language()),
                ask(() -> one.getISO3Country()),
                ask(() -> one.getDisplayLanguage(Locale.ENGLISH)),
                ask(() -> one.getDisplayCountry(Locale.ENGLISH)),
                ask(() -> one.getDisplayVariant(Locale.ENGLISH)),
            });
        }

        String[] ODD = {"", "zz", "zz-ZZ", "en-US-POSIX", "x-private", "und"};
        for (String tag : ODD) {
            say("O", tag, oddOf(tag));
        }
    }

    static String[] oddOf(String tag)
    {
        Locale one;
        try {
            one = Locale.forLanguageTag(tag);
        }
        catch (Throwable t) {
            return new String[] {"!" + t.getClass().getSimpleName()};
        }
        return new String[] {
            one.toString(),
            ask(() -> one.getISO3Language()),
            ask(() -> one.getISO3Country()),
            ask(() -> one.getLanguage()),
            ask(() -> one.getCountry()),
        };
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
