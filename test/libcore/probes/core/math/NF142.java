// What java answers of a float: the two neighbours of it, and the float next
// to one float in the direction of a double.
//
// Each row is one question. The float is given and answered as the bits it
// stands for, in hexadecimal, because two spellings of one value are the same
// answer while one bit of difference in the last place is not.
//
// The answers are printed as one line per row:
//
//     U <bits> <nextUp bits> <nextDown bits>
//     A <start bits> <direction bits> <answer bits>
//
// Run: javac NF142.java && java NF142

public class NF142 {

    private static int bits(float f) {
        return Float.floatToRawIntBits(f);
    }

    private static String hex(float f) {
        return String.format("%08x", bits(f));
    }

    private static String hex(double d) {
        return String.format("%016x", Double.doubleToRawLongBits(d));
    }

    private static void neighbours(float f) {
        System.out.println("U\t" + hex(f) + "\t" + hex(Math.nextUp(f)) + "\t"
                + hex(Math.nextDown(f)));
    }

    private static void towards(float start, double direction) {
        System.out.println("A\t" + hex(start) + "\t" + hex(direction) + "\t"
                + hex(Math.nextAfter(start, direction)));
    }

    public static void main(String[] args) {
        // The two zeros, the smallest and the largest of each kind, the
        // infinities, a NaN, and a few ordinary numbers.
        float[] values = {
            Float.intBitsToFloat(0x00000000),  // +0.0
            Float.intBitsToFloat(0x80000000),  // -0.0
            Float.intBitsToFloat(0x00000001),  // Float.MIN_VALUE
            Float.intBitsToFloat(0x80000001),  // -Float.MIN_VALUE
            Float.intBitsToFloat(0x007fffff),  // the largest subnormal
            Float.intBitsToFloat(0x00800000),  // Float.MIN_NORMAL
            Float.intBitsToFloat(0x3f800000),  // 1.0
            Float.intBitsToFloat(0xbf800000),  // -1.0
            Float.intBitsToFloat(0x7f7fffff),  // Float.MAX_VALUE
            Float.intBitsToFloat(0xff7fffff),  // -Float.MAX_VALUE
            Float.intBitsToFloat(0x7f800000),  // +infinity
            Float.intBitsToFloat(0xff800000),  // -infinity
            Float.intBitsToFloat(0x7fc00000),  // NaN
            Float.intBitsToFloat(0x40490fdb),  // pi
            Float.intBitsToFloat(0x41200000),  // 10.0
            Float.intBitsToFloat(0x42f6e979),  // 123.456
        };
        for (float f : values) {
            neighbours(f);
        }

        // A float and the double that says which way to go: a direction that
        // is the same number, one just past the neighbour, one far away, the
        // zeros (which compare equal but are told apart by their sign bit),
        // and a direction that is not a number.
        towards(1.0f, 2.0);
        towards(1.0f, 1.0);
        towards(1.0f, 0.0);
        towards(1.0f, -1.0);
        towards(0.0f, -0.0);
        towards(-0.0f, 0.0);
        towards(0.0f, 1e-300);
        towards(0.0f, -1e-300);
        towards(0.0f, 1e300);
        towards(Float.intBitsToFloat(0x7f7fffff), 1e300);
        towards(Float.intBitsToFloat(0xff7fffff), -1e300);
        towards(Float.intBitsToFloat(0x00000001), 0.0);
        towards(1.0f, Double.NaN);
        towards(Float.intBitsToFloat(0x7fc00000), 1.0);
        towards(Float.intBitsToFloat(0x7f800000), 0.0);
        towards(Float.intBitsToFloat(0xff800000), 0.0);
    }
}
