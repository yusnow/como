# The java programs the truth tables were read from

Every table in `test/libcore/como/**` that says what java answers was taken from a small
java program kept here. The programs are not part of any build: each one is a plain
`main` that walks a list of rows, asks java about each row, and prints one line per row.
The C++ side of the test holds the same rows and the answers, and compares them.

Keeping them here is what makes a table re-derivable: change a row in the java program,
run it, and the new answers can be pasted into the table.

## How a probe speaks

Each row is a small script in a language of its own, described in the comment at the top
of the probe. The probe prints

```
Q <0x10> <the row> <0x10> <answer> <0x10> <answer> ...
```

where `<0x10>` is U+0010, a character no answer ever holds. A step that java refuses is
written as `!` and the simple name of the exception, for instance `!IOException`. Numbers
of the language that have a bit pattern are written as the bits, in hexadecimal, because
two spellings of one value are the same answer while one bit of difference in the last
place is not.

## The probes

| probe | what it asks | test it feeds | rows | written up in |
|---|---|---|---|---|
| `core/double/D94.java` | a double box: the text, the bits, the four narrowings, and pairs of values taken together | `test/libcore/como/core/double` | 74 (41 for double, 33 for float) | `docs/libcore/android_tests_migration.md` §6.52 |
| (same `D94.java`) | the same for a float box, printed as `S` rows | `test/libcore/como/core/float` | 32 | §6.52 |
| `util/locale/LC121.java` | the codes and the English names of a few locales, and what an unknown tag answers | (none: see §6.78) | 31 | §6.78 |
| `util/calendar/CA119.java` | the least and the greatest of each calendar field, and the weeks of a year, pinned to Greenwich | `test/libcore/como/util/calendar` | 29 | §6.76 |
| `util/gregoriancalendar/GC118.java` | a run of settings and questions on one Gregorian calendar, pinned to Greenwich | `test/libcore/como/util/gregoriancalendar` | 18 | §6.75 |
| `util/gregoriancalendar/EdgeOfALong.java` | the moments at the edge of a long, where java's calendar arithmetic wraps | `test/libcore/como/util/gregoriancalendar` | 10 | B314 |
| `util/bitset/BS95.java` | a run of asks over one `BitSet` | `test/libcore/como/util/bitset` | 39 | §6.53 |
| `util/treemap/TN147.java` | a window of a window of a `java.util.TreeMap` (`subMap`/`headMap`/`tailMap`/`descendingMap` of a window), and the key set, values and entry set of a window read as collections | `test/libcore/como/util/treemap` | 1583 | §6.107 |
| `io/pushbackinputstream/PB96.java` | a run over one `PushbackInputStream`: the room, the bytes underneath, then reads and pushes back | `test/libcore/como/io/pushbackinputstream` | 36 | §6.54 |
| `io/directbytebuffer/DB120.java` | a run of asks over one `java.nio.ByteBuffer` allocated direct | `test/libcore/como/io/directbytebuffer` | 22 (19 in the table; see §6.77) | §6.77 |
| `io/datastream/DS97.java` | a run of reads over one `DataInputStream` | `test/libcore/como/io/datastream` | 33 | §6.55 |
| `io/bufferedinputstream/BI98.java` | a run over one `BufferedInputStream`, mostly about when a mark stops being usable | `test/libcore/como/io/bufferedinputstream` | 30 | §6.56 |
| `math/mathcontext/MC107.java` | a `MathContext` made three ways, and the text form it takes back | `test/libcore/como/math/mathcontext` | 28 | §6.65 |
| `math/bigdecimal/BD117.java` | the powers, the four exact narrowings, the remainders and the ulps of a `java.math.BigDecimal` | `test/libcore/como/math/bigdecimal` | 60 (58 in the table; see §8) | §6.74 |
| `math/bigdecimal/BD116.java` | the rounding and the writings of a `java.math.BigDecimal` | `test/libcore/como/math/bigdecimal` | 71 | §6.73 |
| `core/math/MA105.java` | the part of `java.lang.Math` the language pins down exactly, and the whole-number divisions | `test/libcore/como/core/math` | 43 | §6.63 |
| `core/math/NF142.java` | the two floats next to a float, and the float next to one in the direction of a double (`nextUp(float)`, `nextDown(float)`, `nextAfter(float, double)`) | `test/libcore/como/core/math` | 32 | §6.97 |
| `core/math/SC143.java` | the two whole-number scalings of `java.lang.Math` (`scalb(double, int)` and `scalb(float, int)`), both arguments and answers as bits | `test/libcore/como/core/math` | 644 | §6.98 |
| `core/string/ST144.java` | the searching and changing family of `java.lang.String` that `IString` grew: indexOf, lastIndexOf, startsWith, endsWith, contains, isEmpty, trim, toLowerCase, toUpperCase, replace (both forms), substring (both forms), equalsIgnoreCase, compareToIgnoreCase | `test/libcore/como/core/string` | 11969 | §6.102 |
| `core/string/SC145.java` | every code point whose upper or lower case is not the simple mapping (the SpecialCasing entries), asked of both directions | `test/libcore/como/core/string` | 103 | §6.103 |
| `core/string/HC146.java` | java's String.hashCode (16 texts) and String.compareTo (the 256 orders of them), the texts outside the basic plane among them | `test/libcore/como/core/string` | 272 | §6.104 |
| `util/concurrent/atomic/atomicboolean/AB143.java` | what `AtomicBoolean` answers to runs of get / getAndSet / set / lazySet / the two compare-and-sets | `test/libcore/como/util/concurrent/atomic/atomicboolean` | 22 | §6.99 |
| `core/character/CH104.java` | a character over the whole static face of `java.lang.Character`, and digits made in a radix | `test/libcore/como/core/character` | 40 | §6.62 |
| `core/byte/BY103.java` | a byte over the whole static face of `java.lang.Byte`, and texts read as bytes | `test/libcore/como/core/byte` | 57 | §6.61 |
| `core/short/SH102.java` | a short over the whole static face of `java.lang.Short`, and texts read as shorts | `test/libcore/como/core/short` | 57 | §6.60 |
| `core/long/LN101.java` | a long over the whole static face of `java.lang.Long`, pairs read as unsigned, and texts read as longs | `test/libcore/como/core/long` | 67 | §6.59 |
| `core/integer/IN130.java` | texts read by `Integer.decode`, which reads the prefixes `parseInt` refuses | `test/libcore/como/core/integer` | 35 (34 in the table; see §6.84) | §6.84 |
| `core/integer/IN129.java` | texts whose figures are not the ascii ones, read at three radixes | `test/libcore/como/core/integer` | 10 | §6.83 |
| `core/integer/IN100.java` | an int over the whole static face of `java.lang.Integer`, and texts read as ints | `test/libcore/como/core/integer` | 57 | §6.58 |
| `io/fileoutputstream/FO113.java` | a run of writes through one `java.io.FileOutputStream`, read back from outside the stream | `test/libcore/como/io/fileoutputstream` | 14 | §6.71 |
| `io/fileinputstream/FI112.java` | a run of reads over one `java.io.FileInputStream`, the bytes being written into a file first | `test/libcore/como/io/fileinputstream` | 16 (15 in the table; see §8) | §6.70 |
| `io/stringwriter/SW111.java` | a run of writes and appends into one `java.io.StringWriter` | `test/libcore/como/io/stringwriter` | 20 | §6.69 |
| `io/bufferedwriter/BW110.java` | a run of writes through one `java.io.BufferedWriter`, and what has reached the writer underneath | `test/libcore/como/io/bufferedwriter` | 21 (17 in the table; see §6.68) | §6.68 |
| `io/stringreader/SR109.java` | a run of reads over one `java.io.StringReader` | `test/libcore/como/io/reader` | 23 | §6.67 |
| `io/bytearrayinputstream/BAI108.java` | a run of reads over one `ByteArrayInputStream`, and the window it is made on | `test/libcore/como/io/bytearrayinputstream` | 26 (25 in the table; see §8) | §6.66 |
| `io/bytearrayoutputstream/BA106.java` | a run of writes into one `ByteArrayOutputStream`, and what is handed out of it when | `test/libcore/como/io/bytearrayoutputstream` | 28 (24 in the table; see §6.64) | §6.64 |
| `io/bufferedoutputstream/BO99.java` | a run of writes through one `BufferedOutputStream`, and what has reached the stream underneath after each | `test/libcore/como/io/bufferedoutputstream` | 28 (25 in the table; see §8) | §6.57 |

## Running one

```
cd test/libcore/probes/util/bitset
javac -d . BS95.java
java -cp . BS95 > bs95.txt
```

Nothing else is needed: these classes are `java.util` / `java.io`, taken from the JDK on
the machine, and the tables were read off a JDK 17.

## The two probes that are missing

Two probes were lost when the scratch disk they lived on was unmounted, and are **not**
here:

- the one for `FDBigInteger` (58 rows, §6.50): it asked `mk` / `vp` / `vm` to make a value,
  then `dec`, `hx`, `tb`, `nb`, `cmp`, `cmpv`, `cp52`, `aac`, `sl`, `mi`, `md`, `mp`,
  `lis`, `ris`, `qri` in the order a row gives;
- the one for the figures `FloatingDecimal` writes (483 rows, §6.51): eight answers per
  double — the text, the decimal exponent, the digits and how many, and the four flags.

Both needed the Android sources of `sun.misc` repackaged into another package; see below.
The answers themselves are preserved in the two test files, so nothing is lost except the
convenience of re-deriving them; rebuilding either probe means writing back the row list
from the table it feeds.

| `core/double/DEC.java` | twenty nasty decimal literals, answered as raw bits (subnormal boundaries, overflow, a huge mantissa, negative zero) | `test/libcore/como/core/double (differential rows)` | 20 | `docs/libcore/android_tests_migration.md` §6.205 |
| `core/double/HEX.java` | hexadecimal literals whose exponent stands at the ends: underflow to zero, overflow to infinity, the smallest subnormal | `test/libcore/como/core/double (AHexadecimalLiteralWithAnExponentAtTheEnds)` | 10 | `docs/libcore/android_tests_migration.md` §6.204 |
| `core/double/ZERO.java` | a significand of nothing with an exponent that is not: 0e1025, 0e2147483647, -0e999999 and friends | `test/libcore/como/core/double (AZeroSignificandIsZeroWhateverTheExponentSays)` | 9 | `docs/libcore/android_tests_migration.md` §6.205 |
| `io/linenumberinputstream/LNB.java` | what a `LineNumberInputStream` hands out and counts: a '\r' and a "\r\n" come out as one '\n', one byte at a time and in runs, and what it says it holds | `test/libcore/como/io/linenumberinputstream` | 13 | `docs/libcore/android_tests_migration.md` §6.195 |
| `io/piped/PP.java` | the piped stream pairs unconnected, of a bad size, already joined, or closed out of order | `test/libcore/como/io/piped` | 79 | `docs/libcore/android_tests_migration.md` §(none yet) |
| `io/randomaccessfile/RAF.java` | one scripted run over a RandomAccessFile: place, length, every primitive read back, skip, readFully, a second close | `test/libcore/como/io/randomaccessfile (WhatJavaAnswersOfARunOverAFileAtAPlace)` | 31 | `docs/libcore/android_tests_migration.md` §6.203 |
| `io/randomaccessfile/RAF2.java` | the edges of a RandomAccessFile: windows that are not inside the array, a boolean from a byte of 2, writing past the end, a text too long for writeUTF | `test/libcore/como/io/randomaccessfile (WhatJavaAnswersOfTheEdgesOfAFileAtAPlace)` | 14 | `docs/libcore/android_tests_migration.md` §6.203 |
| `util/arrays/RA.java` | removeAll, retainAll and remove on the fixed size list that Arrays.asList gives | `test/libcore/como/util/arrays` | 4 | `docs/libcore/android_tests_migration.md` §6.200 |
| `util/arrays/RA2.java` | the same question over more shapes of list and collection | `test/libcore/como/util/arrays` | 10 | `docs/libcore/android_tests_migration.md` §6.200 |
| `util/collections/EM.java` | what Collections.emptyMap() answers of remove, clear and put | `test/libcore/como/util/collections (TestRemovingFromTheEmptyMapIsAnswered)` | 5 | `docs/libcore/android_tests_migration.md` §6.201 |
| `util/concurrent/CLQ66.java` | a ConcurrentLinkedQueue walked one single-threaded specification at a time | `(none yet)` | 52 | (none yet) |
| `util/hashtable/HT.java` | removing through a Hashtable key and entry set: the flag that is not asked for, a key that is not there at all, a thing that is not a pair | `test/libcore/como/util/hashtable (WhatTakingAPairOutThroughAViewIsAnswered)` | 6 | `docs/libcore/android_tests_migration.md` §6.201 |

The probes of the later batches mostly print one `tag|answer` line to a row instead of
the `Q` rows described above; the comment at the top of each one says which shape it
prints and which table holds its answers.

## Asking android's own code instead of the JDK

Two of the classes under test are ports of `libcore/ojluni` sources rather than of the
JDK's, and for those the truth has to come from the Android source, not from the JDK on
the machine: the JDK's `FloatingDecimal` and `FDBigInteger` are a later rewrite and answer
some texts differently.

`android/repack.sh` copies the four files out of an Android tree and rewrites their
package so that they can live beside a probe:

```
./android/repack.sh ~/Android80/libcore/ojluni/src/main/java/sun/misc ./work
javac -d ./work ./work/sun/misc/*.java
```

The probes that used them are not here (see above), but the recipe is, because it is the
part that is easy to get wrong: `sun.misc` is a package the JDK already owns, so it cannot
be compiled as it stands — the package line has to be rewritten first, and every file that
mentions a sibling class has to be compiled together.
