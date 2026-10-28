import java.util.BitSet;

/** What java answers to a run of asks over one BitSet. */
public class BS95
{
    static final String SEP = String.valueOf((char) 16);

    static BitSet cur;

    public static void main(String[] args)
    {
        String[] ROWS = {
            "n;size;len;card;empty;ts;tb;tl;h",
            "n:64;size;len;card;empty;ts;tb;tl;h",
            "n;g:0;g:63;g:64;nsb:0;ncb:0;psb:0;pcb:0",
            "n;s:0;len;size;card;nsb:0;ncb:0;ts",
            "n;s:63;len;size;card;tb;tl;nsb:63;ncb:63",
            "n;s:64;len;size;card;tb;tl;nsb:64",
            "n;s:0-3;len;card;ts;tb",
            "n;s:0-64;len;card;ts;tb;tl",
            "n;s:0-127;len;card;size;tl;tlw:1;tlw:2",
            "n;s;len;card;empty;ts",
            "n;s:0,2,4,6;s;len;card;ts",
            "n;s:0,2,4,6;c;len;card;ts;size",
            "n;s:0,2,4,6;c:2;len;card;ts",
            "n;s:0,2,4,6;c:0-3;len;card;ts",
            "n;s:0,2,4,6;f;len;card;ts",
            "n;s:0,2,4,6;f:1;len;card;ts",
            "n;s:0,2,4,6;f:0-3;len;card;ts",
            "n;s:0,2,4,6;f:0-100;len;card;size",
            "n;s:1,3,5;nsb:0;nsb:1;nsb:2;ncb:0;ncb:1;ncb:5",
            "n;s:1,3,5;psb:6;psb:5;psb:4;psb:1;psb:0;pcb:5;pcb:4;pcb:0",
            "n;s:0-70;psb:1000;ncb:1000;psb:64;ncb:64",
            "n;s:1,3;or:2,3,4;len;card;ts",
            "n;s:1,3;and:3,4;len;card;ts",
            "n;s:1,3;xor:3,4;len;card;ts",
            "n;s:1,3;andnot:3,4;len;card;ts",
            "n;s:1,3;inter:3,4;inter:5;inter:1,3",
            "n;s:1,3;eq:1,3;eq:3,1;eq:1;eq:",
            "n;s:0-3;h;n;s:0-3;h;n;s;h",
            "n;s:0,1,2,63,64,130;tb;tl;h;ts",
            "n;s:0-7;tb;n;s:0-8;tb;n;s:0-9;tb",
            "n;s:0,64;tb;tl;h",
            "n:1;s:64;size;card;len;ts",
            "n;s:1000;size;len;card;nsb:0;tl",
            "n;s:0-3;g:3;c:3;g:3;len;card",
            "n:128;s:0-127;size;len;card;tl;tlw:1",
            "n;s:0-64;tl;tlw:1;tb",
            "n;s:1000;s:999;size;len;card;nsb:990",
            "n;s:0-200;c:100-150;len;card;nsb:99;ncb:99",
            "n;s:0-63;f:0-63;len;size;card;ts",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = null;
            boolean first = true;
            for (String step : spec.split(";", -1)) {
                if (step.length() == 0) {
                    continue;
                }
                String answer;
                try {
                    answer = doStep(step);
                }
                catch (Throwable t) {
                    answer = "!" + t.getClass().getSimpleName();
                }
                if (!first) {
                    out.append(SEP);
                }
                out.append(answer);
                first = false;
            }
            System.out.println(out.toString());
        }
    }

    static String doStep(String step)
    {
        int colon = step.indexOf(':');
        String op = (colon < 0) ? step : step.substring(0, colon);
        String rest = (colon < 0) ? "" : step.substring(colon + 1);

        if (op.equals("n")) {
            cur = rest.isEmpty() ? new BitSet() : new BitSet(Integer.parseInt(rest));
            return "-";
        }

        if (cur == null) {
            throw new NullPointerException();
        }

        if (op.equals("s")) {
            if (rest.isEmpty()) {
                cur.set(0, cur.size());
            }
            else if (rest.indexOf('=') > 0) {
                int at = rest.indexOf('=');
                cur.set(Integer.parseInt(rest.substring(0, at)),
                        "1".equals(rest.substring(at + 1)));
            }
            else if (rest.indexOf('-') > 0) {
                int at = rest.indexOf('-');
                cur.set(Integer.parseInt(rest.substring(0, at)),
                        Integer.parseInt(rest.substring(at + 1)));
            }
            else if (rest.indexOf(',') > 0) {
                for (String one : rest.split(",")) {
                    cur.set(Integer.parseInt(one));
                }
            }
            else {
                cur.set(Integer.parseInt(rest));
            }
            return "-";
        }
        if (op.equals("c")) {
            if (rest.isEmpty()) {
                cur.clear();
            }
            else if (rest.indexOf('-') > 0) {
                int at = rest.indexOf('-');
                cur.clear(Integer.parseInt(rest.substring(0, at)),
                        Integer.parseInt(rest.substring(at + 1)));
            }
            else {
                cur.clear(Integer.parseInt(rest));
            }
            return "-";
        }
        if (op.equals("f")) {
            if (rest.isEmpty()) {
                cur.flip(0, cur.size());
            }
            else if (rest.indexOf('-') > 0) {
                int at = rest.indexOf('-');
                cur.flip(Integer.parseInt(rest.substring(0, at)),
                        Integer.parseInt(rest.substring(at + 1)));
            }
            else {
                cur.flip(Integer.parseInt(rest));
            }
            return "-";
        }
        if (op.equals("g")) {
            return cur.get(Integer.parseInt(rest)) ? "1" : "0";
        }
        if (op.equals("nsb")) {
            return Integer.toString(cur.nextSetBit(Integer.parseInt(rest)));
        }
        if (op.equals("ncb")) {
            return Integer.toString(cur.nextClearBit(Integer.parseInt(rest)));
        }
        if (op.equals("psb")) {
            return Integer.toString(cur.previousSetBit(Integer.parseInt(rest)));
        }
        if (op.equals("pcb")) {
            return Integer.toString(cur.previousClearBit(Integer.parseInt(rest)));
        }
        if (op.equals("len")) {
            return Integer.toString(cur.length());
        }
        if (op.equals("card")) {
            return Integer.toString(cur.cardinality());
        }
        if (op.equals("size")) {
            return Integer.toString(cur.size());
        }
        if (op.equals("empty")) {
            return cur.isEmpty() ? "1" : "0";
        }
        if (op.equals("ts")) {
            return cur.toString();
        }
        if (op.equals("h")) {
            return Integer.toString(cur.hashCode());
        }
        if (op.equals("tb")) {
            byte[] bytes = cur.toByteArray();
            StringBuilder sb = new StringBuilder();
            for (byte b : bytes) {
                sb.append(String.format("%02x", b & 0xff));
            }
            return sb.toString();
        }
        if (op.equals("tl")) {
            long[] words = cur.toLongArray();
            StringBuilder sb = new StringBuilder();
            for (long w : words) {
                if (sb.length() > 0) {
                    sb.append(",");
                }
                sb.append(Long.toHexString(w));
            }
            return sb.toString();
        }
        if (op.equals("tlw")) {
            long[] words = cur.toLongArray();
            return Long.toHexString(words[Integer.parseInt(rest)]);
        }
        if (op.equals("and") || op.equals("or") || op.equals("xor")
                || op.equals("andnot")) {
            BitSet other = made(rest);
            if (op.equals("and")) {
                cur.and(other);
            }
            else if (op.equals("or")) {
                cur.or(other);
            }
            else if (op.equals("xor")) {
                cur.xor(other);
            }
            else {
                cur.andNot(other);
            }
            return "-";
        }
        if (op.equals("inter")) {
            return cur.intersects(made(rest)) ? "1" : "0";
        }
        if (op.equals("eq")) {
            return cur.equals(made(rest)) ? "1" : "0";
        }

        throw new RuntimeException("unknown step " + step);
    }

    static BitSet made(String text)
    {
        BitSet set = new BitSet();
        if (text.isEmpty()) {
            return set;
        }
        for (String one : text.split(",")) {
            set.set(Integer.parseInt(one));
        }
        return set;
    }
}
