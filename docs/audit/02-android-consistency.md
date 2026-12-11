# Android Libcore Semantic-Consistency Report

Method: for each candidate divergence, first confirm the Java behavior in the Android source (/media/.../Android8_0/libcore/ojluni).
A desktop JDK 17 probe takes the numeric ground truth (javac/java at /home/xilong/hd8t/tmp/jprobe). The COMO side differentials with a criterion of the same shape.
The existing conclusion "COMO agrees with Android and differs from the desktop JDK" (the URI batch and others) remains in force.

## Verified consistent (a sample list)

- The whole method surface of Objects (boundaries and numeric values of hash/equality/checks), StringJoiner (null elements, Merge strips the prefix,
  ToString is idempotent), Observable (reverse-order notification / snapshot / the moment of clearChanged), and the boundaries and cadence of Timer
  (fixed-rate counts from the previous start, fixed-delay counts from the end, nothing runs after Cancel, Purge).
- Eight lines of regex replacement shapes ($x / $ at the end / \ at the end / ${x are four IAEs; the group-versus-digit boundary of \q and $12, ${name}, and the $0 text).
- The propagation semantics of Formatter %h (B235) and %s (B248); %b does not call toString (left unchanged after the ground truth was confirmed).
- Collections utilities: the REVERSE_THRESHOLD branch of Reverse, the cyclic walk of Rotate, Copy refuses a short source,
  Disjoint prefers the small table, Shuffle is Fisher–Yates.

## Known and accepted semantic divergences (recorded, not defects)

| Item | Java | COMO | Record |
|---|---|---|---|
| TieBreakOrder ordering | System.identityHashCode | The user's hash (self-consistent; the runtime has no identity-hash primitive) | B249, decision: do not fix |
| A task exception kills the Timer | A RuntimeException kills TimerThread | TimerTask::Run is void and has no channel | Recorded in this series |
| Exception propagation of static utilities | If equals/hashCode/toString throw, the exception propagates | A Boolean/String return has no ECode channel (Objects/MatchesField/BinarySearch0(Object), and others) | The B234 list + B247/B252 |
| The name of an array-bounds exception | ArrayIndexOutOfBoundsException is a subclass of IndexOutOfBoundsException | Always the IndexOutOfBoundsException family | Existing record since B33 |

## Round update (2026-11-09, batches 16–23)

- **Newly consistent surfaces**: the nine questions of the Timer contract, the replacement/group-index/closed semantics of Scanner,
  the rendezvous timing of Exchanger (after the B257 fix, aligned with Java's "the first to finish decides the outcome"),
  the "availability before deadline" loop order of DelayQueue (after the B259 fix, aligned with ojluni's
  peek→delay→nanos), the overflow saturation of TimeUnit (line-by-line the same shape as Android 8
  TimeUnit.java lines 195–203), the "never holds / snapshot / absence is a refusal" semantics of the SynchronousQueue/LTQ/COW family,
  and the Android-changed behavior of ThreadPoolExecutor (setCorePoolSize does not refuse a value above max).
- **Newly accepted divergences**: Timer's task-exception semantics (TimerTask::Run is void),
  set/add of ListIterator (missing from the COMO IIterator interface surface), a null unit of a timed Offer
  (this library's IBlockingQueue contract; Java ignores it), TieBreakOrder
  (B249, settled).

## Migration errors that were corrected (see the defect list)

Each row of B241–B255 and the earlier B226–B240. Among them, the ones that are "the opposite of Java semantics / a missing check":
B242 (a toArray refusal should propagate), B243 (lastIndexOf should walk from the tail), B244/B245 (element-level equality should propagate),
B246/B248/B250 (a toString refusal should pass through), B251 (a garbage length should not be written), B252 (a null replacement should be NPE),
B255 (a group index out of range should be IOOBE, and reset(null) should be NPE).

B262 (`java.io.SequenceInputStream`, three sites plus one swallowed answer): Java's `nextStream()` `close()`s a stream every time one finishes
(the second included). `close()` sets `in` to null, so afterwards `read()` answers **-1** and `available()` answers **0**,
and when `read(byte[],off,len)` receives a zero-length read (0) from a constituent stream it **skips to the next stream**. The answer of `close()`, and of `in.close()`
at a stream transition, is thrown out and stops on that stream. COMO originally "never closes the second, answers IOE after close, hands a zero-length read back as it is, and drops every Close answer".
B266 (`java.lang.Math.toRadians/toDegrees`): Java's `Math` is `angdeg * (PI/180)` / `angrad * (180/PI)`,
while `StrictMath` is `angdeg / 180.0 * PI`. This library has no StrictMath and implemented the StrictMath form, so
132 of 300 random doubles (600 answers counting radians and degrees together) differ by 1 ulp. After the change to "compute the ratio first, then multiply", they are identical.

B265 (`java.lang.Math.round(double)`): Java is not "add a half and then round". It takes the exponent, shifts the significand right, and then
`(r+1)>>1` — because `0.49999999999999994 + 0.5` is rounded to 1.0 in double. The add-a-half implementation answers 1, and Java answers 0
(the "nearest long" its javadoc describes is exactly 0). **A pitfall in the probe itself**: the bits of NaN in the ground truth must use
`doubleToRawLongBits`. `doubleToLongBits` canonicalizes NaN to 0x7ff8…, while the raw bits of `copySign(NaN,-1.0)` and
`IEEEremainder(5.0,0.0)` are 0xfff8….

B264 (`java.math.BigInteger.isProbablePrime`): Java takes the absolute value first and then asks (`if (certainty <= 0) return true;
BigInteger w = this.abs(); ...`), so `-97` answers true. This library hands the signed number straight to the primality test, and every negative answers false.
On this side of the family, `NextProbablePrime` explicitly refuses a negative, so the two wordings were already inconsistent. **One difference that is kept**: `341`
(11×31) at certainty = 1 answers true in Java (only one Miller-Rabin round) and false in this library — stricter, and kept.

B263 (`hashCode` of `java.math.BigInteger` / `java.math.BigDecimal`): Java's
BigInteger is `h = 31*h + mag[i]` and **`mag[0]` is the highest limb**. This library originally used multiplier 33 and folded from the low limb.
Java's BigDecimal is `31 * unscaledValue().hashCode() + scale`. This library originally used Harmony's
two folds, `33/17`. The contract `equals ⇒ the same hash` holds on both sides. **The difference is only in the number itself** (`1.0`: 311 versus 5611;
`4294967296`: 31 versus 1). Probe `/home/xilong/hd8t/tmp/jprobe/hashes.java` ↔
`/home/xilong/hd8t/tmp/hashes.cpp` (17 integers + 15 decimals; 28 of the 32 lines differed before the fix, and they are identical after).
Big-number arithmetic has another 6800-line differential (`BG1.java` ↔ `bg1.cpp`, 200 groups of random big numbers, 25 operations) that is **entirely clean**.
The arithmetic surface of decimals also has a **1427-line** differential (`BD1.java` ↔ `bd1.cpp`, 36 literals ×
toString/plainString/engineeringString/scale/precision/unscaled/hash/negate/abs/plus/
stripTrailingZeros/movePoint±2/the four forms of setScale/divide to six places/ulp/toBigInteger, plus, for a second operand,
add/subtract/multiply/remainder/divideToIntegralValue, scaleByPowerOfTen, and the success or failure of setScale without rounding),
plus **the MathContext family** (`round` at three settings, precision 3/HALF_EVEN, 1/HALF_UP, and 5/DOWN,
`add(mc)`/`multiply(mc)`/`divide(mc)`/`pow(2,mc)`, and ArithmeticException on a non-terminating division).
**Identical except for the three zero lines of stripTrailingZeros above** — on the rounding side (half-even, half-up, down, precision truncation)
no defect was found. The 217-line primality family is in B264.
BigDecimal's `stripTrailingZeros` keeping the scale of zero is a **settled intentional divergence** (the existing case
`AZeroKeepsWhatItStandsAsWhenTrimmedHere` and the chronicle are on record). This round does not touch it.

**Probe**: `/home/xilong/hd8t/tmp/jprobe/SIS1.java` (three handwritten streams: Traced, which records close; ZeroStream, which answers only a zero-length read;
observing separately "close all the way", "skip a zero-length read", and "close first, then read"). The consequence of aligning this site with Java is that it **differs from the general statement in `IInputStream.cdl`
that "a read after close answers E_IO_EXCEPTION"**. That is recorded on the B262 row.
