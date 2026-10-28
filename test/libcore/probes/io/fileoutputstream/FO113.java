import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;

/** What java answers to a run of writes through one FileOutputStream. */
public class FO113
{
    static final String SEP = String.valueOf((char) 16);

    static final String PATH = "/tmp/como_fos_probe.bin";

    static FileOutputStream cur;

    public static void main(String[] args) throws Exception
    {
        // Each row: whether it appends, the bytes already in the file, then the steps.
        String[] ROWS = {
            "0||w:61,62,63;n",
            "0|61,62,63|w:64;n",
            "1|61,62,63|w:64;n",
            "1||w:61;n",
            "0||b:61;b:62;n",
            "0|61,62,63|b:64;n",
            "1|61,62,63|b:64;n",
            "0||w:61,62;f;n;w:63;n",
            "0||w:61,62;c;n",
            "0||w:61,62;c;c;n",
            "0||n;n",
            "1||w:ff,80,00;n",
            "0||w:;n",
            "0||w:61,62,63;c;w:64",
        };

        for (String spec : ROWS) {
            StringBuilder out = new StringBuilder();
            out.append("Q").append(SEP).append(spec).append(SEP);
            cur = null;
            String[] bits = spec.split("\\|", -1);
            String head;
            try {
                head = make(bits[0].equals("1"), bytesOf(bits[1]));
            }
            catch (Throwable t) {
                head = "!" + t.getClass().getSimpleName();
            }
            out.append(head);
            boolean first = false;
            String steps = bits[2];
            for (String step : steps.split(";", -1)) {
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

    static String make(boolean append, byte[] before) throws Exception
    {
        File file = new File(PATH);
        file.delete();
        if (before.length > 0) {
            try (FileOutputStream out = new FileOutputStream(file)) {
                out.write(before);
            }
        }
        cur = new FileOutputStream(file, append);
        return "-";
    }

    static String doStep(String step) throws Exception
    {
        int colon = step.indexOf(':');
        String op = (colon < 0) ? step : step.substring(0, colon);
        String rest = (colon < 0) ? "" : step.substring(colon + 1);

        if (op.equals("n")) {
            byte[] all = new byte[(int) new File(PATH).length()];
            try (FileInputStream in = new FileInputStream(PATH)) {
                int read = 0;
                while (read < all.length) {
                    int got = in.read(all, read, all.length - read);
                    if (got < 0) {
                        break;
                    }
                    read += got;
                }
            }
            StringBuilder sb = new StringBuilder();
            sb.append(all.length).append(":");
            for (byte b : all) {
                sb.append(String.format("%02x", b & 0xff));
            }
            return sb.toString();
        }

        if (cur == null) {
            throw new NullPointerException();
        }

        if (op.equals("w")) {
            byte[] all = bytesOf(rest);
            cur.write(all);
            return "-";
        }
        if (op.equals("b")) {
            cur.write(Integer.parseInt(rest, 16));
            return "-";
        }
        if (op.equals("f")) {
            cur.flush();
            return "-";
        }
        if (op.equals("c")) {
            cur.close();
            return "-";
        }

        throw new RuntimeException("unknown step " + step);
    }

    static byte[] bytesOf(String text)
    {
        if (text.isEmpty()) {
            return new byte[0];
        }
        String[] parts = text.split(",");
        byte[] all = new byte[parts.length];
        for (int i = 0; i < parts.length; i++) {
            all[i] = (byte) Integer.parseInt(parts[i], 16);
        }
        return all;
    }
}
