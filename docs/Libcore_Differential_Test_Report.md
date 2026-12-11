# COMO Libcore Differential Test Report (phase 2 · priority 1)

State: **Current** (first batch: 196 lines of ground truth for Charset step-by-step decode; not one line differed)

- Subject: HEAD `d4fb020a` plus this round's fixes (working tree, not committed)
- Method: write a Java probe inside the repository (`test/libcore/probes/`) → run it to produce ground truth → turn that into a table-driven C++ case →
  compare "the result + the characters produced" line by line
- Criterion: first run the pre-change implementation once (it has to be able to go red, or the table is not real), then fix. What cannot be fixed is written as "a recorded divergence"

---

## 1. Why start from Charset

In the phase-1 inventory, `io` is the directory where defects concentrate (5 historical ones, and every one is "one site fixed, the other classes of the same family missed"),
and of the 46 cases in `io/charset/coder` **not one line is Java ground truth**. They all rely on expectations written by hand.
Charset decoding is also exactly where "a port that follows Java" most easily drifts: the length of a bad byte sequence, surrogate pairs,
and whether a truncated sequence should answer underflow or malformed. Each of those can be off by one.

## 2. The probe and the ground truth

`test/libcore/probes/io/coder/CoderDiff.java`: seven charsets (UTF-8 / UTF-16 / UTF-16LE /
UTF-16BE / GB18030 / ISO-8859-1 / US-ASCII) × 28 byte sequences (empty, a single continuation byte,
overlong encodings of 2/3/4 bytes, three truncated sequences, two surrogate halves, past U+10FFFF, illegal bytes 0xFF/0xF8,
two BOMs, NUL, GB18030's two-byte and four-byte legal/truncated/illegal tails, and "a good byte sandwiching a bad byte").

Each combination asks Java's `CharsetDecoder.decode(bb, cb, true)` once, and writes down:

- the result kind of this step (underflow / malformed / unmappable / overflow);
- the characters written (code points in hexadecimal, comma-separated).

**196 lines** in total.

## 3. The case

`test/libcore/como/io/charset/coder/main.cpp` adds
`CharsetCoderDiff.WhatJavaAnswersForBytesThatAreNotText`. It is table-driven, and each line asks two things:
the result kind and the characters written. The table is the probe's output, pasted into the case line by line.

## 4. Results

| Column | Lines among the 196 that differ |
|---|---:|
| Result kind (malformed / unmappable / underflow) | **0** |
| Characters written | **0** |
| Input position (not compared; see §5) | 113 |

That is: on 28 awkward inputs, the seven charsets have **"what is answered" and "what is written" identical to Java, line by line**.
This batch **found no defect**.

## 4.1 One **model difference** (not a defect): when one code point needs two units

The first version of `CharsetDecoderTest.WhatWasDecodedButDidNotFitWaitsForRoom` tried to use "one surrogate pair
placed into a one-slot output buffer" to build the situation "decoded, but it does not fit". The result differs from Java:

| | Java (`Char` is a 16-bit code unit) | COMO (`Char` is a 32-bit code point) |
|---|---|---|
| `f09f9880` decoded into a 1-slot buffer | `OVERFLOW`, and not one input byte is read | `UNDERFLOW`, the whole sequence is read, and 1 character is written |

Neither side drops a character: Java requires the caller to provide more room, and one slot of COMO can hold the whole code point. The difference comes from
the width of `Char` (this is COMO's model), not from an implementation defect. **When writing this kind of case, Java's
`CharBuffer` capacity cannot be used as the measure** — one slot on this tree equals two units of Java, and every "surrogate pair" case has to
be counted in code points. This also explains why the capacity of `mPending` in the decoder is computed as "one slot = at most two code units".


## 6. Second batch: fifteen questions about FileChannel (all the same)

`test/libcore/como/io/filechannel` has 23 cases and **not one sentence of Java control**, and what it guards is exactly
the historical high-incidence area of windows and end-of-file. A group of fifteen questions was added. The ground truth is taken from a Java probe
(`/home/xilong/hd8t/tmp/jprobe/fc/F.java`, JDK 17), compared one question per line:

| # | Question | Java's answer | COMO |
|---|---|---|---|
| 1-2 | size / position of a new channel | `11` / `0` | Same |
| 3-4 | Read 8 bytes, and the position after the read | `8:hello wo` / `8` | Same |
| 5 | Read at end of file | `-1` | Same |
| 6 | Read when the buffer has no remaining | `0` | Same |
| 7 | Read 5 bytes at position 6 | `5:world`, and the position is still `1` | Same |
| 8 | Write 3 bytes from 0 | `3`, size `11`, position `3` | Same |
| 9 | Write one byte at position 5 | size `6`, bytes `61620000005a` (zeros filled in the middle) | Same |
| 10 | `truncate(5)` | size `5`, bytes `68656c6c6f` | Same |
| 11 | `truncate(10)` (larger than the file) | size `3` (unchanged) | Same |
| 12 | Write one byte at position 0 (a positioned write) | position still `2`, bytes `51626364` | Same |
| 13 | `transferTo(0, 5)` | Hands over `5`, position unchanged, the peer's size is `5` | Same |
| 14 | `position(-1)` | `IllegalArgumentException` | Same (`E_ILLEGAL_ARGUMENT_EXCEPTION`) |
| 15 | Read after close | `ClosedChannelException` | `E_ILLEGAL_STATE_EXCEPTION` |

The fifteen questions are **identical character by character** (the difference on question 15 is only the name of the error code: this tree has no code for "the channel is closed",
and `E_ILLEGAL_STATE_EXCEPTION` is the only thing it can say. Same class as "the difference between `ArrayIndexOutOfBounds` and
`IndexOutOfBounds`". Recorded, and not counted as a defect).

**One problem of the tests themselves was fixed along the way**: the `filechannel` and `mappedbytebuffer` cases hard-coded the temporary
file name as `/home/xilong/hd8t/tmp/gb140/...`, so they cannot run on another machine. Changed to look up
`TMPDIR`, and to use the current directory when it is absent (the suite runs inside `OUT_PATH`). Each of the two binaries was re-run
and passed (24 / 3 cases).
## 5. A difference that "looks like a defect and is not" (important)

`consumed` (how many bytes this step walked) differs on 113 lines: on a refusal, the desktop JDK stops position at
**the first byte of the bad sequence**, while COMO stops at **the end of the bad sequence**.

At first I treated it as a defect (changing the COMO implementation to "do not consume it"). After the change, **the existing
`CharsetDecoderTest.AMalformedByteIsBehindThePositionThatIsAnswered` went red immediately** —
the comment on that case (B292) is clear: this family of decoders is backed by ICU,
**Android's `CharsetDecoderICU.decodeLoop` writes position back from ICU's consumed amount inside `finally`**,
so Android also stops at the end. Checked against `/home/xilong/Android80/libcore/luni/src/main/java/java/nio/charset/CharsetDecoderICU.java`,
and it is so (`setPosition(in)` is inside finally, and `data[INPUT_OFFSET]` is the number of bytes ICU walked).

Conclusion: **the desktop JDK cannot be the reference here**. So:

- that "fix" was reverted;
- the case does not compare position, and the comment states the basis of each of the two behaviors;
- Android's behavior for position is still guarded by the existing case.

This experience is worth keeping: the `java.nio.charset` family **had its implementation replaced** on Android
(`CharsetDecoderICU`). A differential must use the Android source as the reference. Otherwise a place that is "consistent with Android"
gets changed into "consistent with the desktop JDK", which is a regression.

## 6. What this batch left behind

1. **196 lines of ground truth** entered the suite: any later change to a decoder (especially an error branch) will be caught by them;
2. a **reusable differential flow**: the Java probe is in the repository (`probes/`), and anyone can re-run the ground truth;
3. one **discipline about the reference implementation**: for a class whose implementation Android replaced, the ground truth must be taken from the Android source (see §5).

## 7. Targets for the next batch (ordered by risk)

| Target | Reason |
|---|---|
| `io/socketchannel` + `io/channels` (42 + 5 cases, no Java control) | The historical high-incidence area of the window/bounds family; `Pipe`/`ServerSocketChannel` can be tested on one machine |
| `util/dataview` (49 cases, no control) | ECMAScript semantics. The Java side has to use `ByteBuffer`, and only the numeric conversion is compared |
| `libcore/io` (61 cases, no control) | `Memory`/`Os`/`IoBridge`, comparable against `/proc` and errno |
| `util/stdvector` / `util/stdstring` (75 cases) | There is no Java counterpart. Only "property criteria" are possible (length, bounds, iterator invalidation) |

Each batch is produced the same way as this one: write the probe first, then generate the table, first verify that the pre-change code can go red (if it is expected to),
and finally paste the ground truth into the case.

## 7. Third batch: twenty-three questions about Scanner (all the same)

`util/scanner` has only 7 cases, and `Scanner` is three things at once: lexing, numeric parsing, and line semantics.
Historically it produced B267 and B271. A group of twenty-three questions was added. The ground truth is taken from Java probes
(`/home/xilong/hd8t/tmp/jprobe/sc/S.java` and `S2.java`, JDK 17).

One continuous series of questions and answers (input `"1 22 foo 3.5\nbar 0x10"`):

| # | Question | Java and COMO |
|---|---|---|
| 1-4 | hasNext / next / nextInt / hasNextInt | `true` / `[1]` / `22` / `false` |
| 5-7 | next / nextDouble / nextLine | `[foo]` / `3.5` / `[]` (an empty line) |
| 8-11 | next / next / hasNext / next | `[bar]` / `[0x10]` / `false` / refusal |
| 12 | Ask again after close | refusal |

Seven questions, each on its own scanner:

| Question | Java and COMO |
|---|---|
| nextInt of `"+5"` | `5` |
| next of `"a\tb"` | `[a]` (a tab is a delimiter) |
| nextLine after one token has been taken (`"x 1 2\n3"`) | `[ 1 2]` |
| hasNext of an input that is only whitespace and newlines | `false` |
| nextInt of `" 5 "` | `5` |
| nextInt of `"99999999999"` | refusal (beyond Integer) |
| nextDouble of `"1.5f"` | refusal (a suffix is not accepted) |

**The twenty-three questions are identical character by character.** The names of the three refusals differ from Java, and are recorded as this tree's codes:

| Java | This tree |
|---|---|
| `NoSuchElementException` | `E_NO_SUCH_ELEMENT_EXCEPTION` |
| `IllegalStateException` | `E_ILLEGAL_STATE_EXCEPTION` |
| `InputMismatchException` | `E_NUMBER_FORMAT_EXCEPTION` |

The last one is a **model gap**: this tree has no error code for "the input does not match", so `nextInt` on a token that is not a number
can only answer "the number format is wrong". In Java these are different classes (`InputMismatchException` and
`NumberFormatException`), and callers catch them separately. A ported caller that catches as Java does will miss. 
The implementation is left unchanged (changing it would require adding an error code first). Recorded.

**One question that cannot be asked**: the no-break space (U+00A0, which Java does not treat as a delimiter) — this test's reader
hands bytes to the scanner as characters (the file itself says "these texts are all ASCII"), so a two-byte character becomes
two characters and cannot be asked. Asking it requires first switching the reader to the kind that decodes UTF-8.

## 8. Fourth batch: twenty questions about SocketChannel (19 the same, 1 real divergence)

The 42 cases of `io/socketchannel` are written to Java's semantics, but there is not one sentence of "Java answers like this" as a control.
Twenty questions were added, picking only the two areas that drift most easily: **the default values of socket options** and **the state the channel claims**. The ground truth is taken from
a JDK 17 probe (`/home/xilong/hd8t/tmp/jprobe/sc2/K.java`, loopback plus Java's own
`ServerSocketChannel`).

| # | Question | Java and COMO |
|---|---|---|
| 1-2 | isOpen / isConnected just after open | `true` / `false` |
| 3 | The local address before bind | Java `null`; **COMO gave an address (B324, fixed)** |
| 4-5 | TCP_NODELAY default / after it is set | `false` / `true` |
| 6-7 | SO_KEEPALIVE default / after it is set | `false` / `true` |
| 8-10 | Receive-buffer default, after setting 8192, after setting the send buffer to 8192 | Each is at least the number that was requested |
| 11-13 | After connect, isConnected / isConnectionPending / local port > 0 | `true` / `false` / `true` |
| 14-16 | Write 5 bytes / what the peer reads / a non-blocking read of empty | `5` / `5:hello` / `0` |
| 17 | The peer's read after the local shutdownOutput | Java's channel answers `-1`; here POSIX `read` is used, and it answers `0` (two conventions for the same fact) |
| 18-19 | isOpen after close / read after close | `false` / refusal (`E_ILLEGAL_STATE_EXCEPTION`; Java is `ClosedChannelException`) |
| 20 | Connect to a port nobody is listening on | refusal (`E_CONNECT_EXCEPTION`; Java is `ConnectException`) |

**The only real divergence is question 3 (B324)**: `SocketChannel.open().getLocalAddress()` answers null in Java
(and in Android's implementation). This tree answers `0.0.0.0:0` — because the implementation hands back
the answer of `getsockname` directly, without first asking "has it been bound". The fix is one line: if `!mConnected && !mPending`,
leave the out-parameter empty. The criterion is this twenty-question case (remove the guard, and question 3 goes red immediately).

**One question that cannot be asked**: Java's `getRemoteAddress()`. This tree's `ISocketChannel` has only
`GetLocalSocketAddress`, so the question "the peer port is the one that was connected" has no counterpart (recorded).

**Two name differences** (not defects, the same class as the earlier "subclass versus superclass"): `ClosedChannelException` →
`E_ILLEGAL_STATE_EXCEPTION`, `ConnectException` → `E_CONNECT_EXCEPTION`.

## 9. Fifth batch: twenty-nine questions about IStdString (the same as node); three mismatches recorded

The 33 cases of `util/stdstring` have not one sentence of "what the script side answers". Its CDL writes, method by method,
"Corresponds to JavaScript's String.prototype.x", so the control is not Java. It is **node**.

The twenty-nine questions (`len`, `indexOf`/`lastIndexOf` including not found, three in-bounds windows of `substring`,
`repeat` of 0 and of 3, two questions of `replace`, three questions of `padStart` and `padEnd`, four questions of `trim`,
case, two questions of `contains`, three questions of `startsWith` and `endsWith`, `charAt`/`charCodeAt`)
are **all the same**, and have been written as `testStdString`'s
`WhatTheScriptLanguageAnswersForTheSameCalls` (34 cases, all passed).

Three **mismatches** were not written into cases. They are recorded in B326 of `known-issues`, waiting for one confirmation:

| Call | node 18 | This tree |
|---|---|---|
| `substring(-2, 3)` / `(3, 1)` / `(2, 99)` | Clamp and swap (`abc` / `bc` / `cdef`) | `E_STRING_INDEX_OUT_OF_BOUNDS` |
| `replaceAll('', '-')` | `-a-b-c-` | `E_ILLEGAL_ARGUMENT` |
| `padStart(5, '')` / `padEnd(5, '')` | Returned unchanged | `E_ILLEGAL_ARGUMENT` |

Two disciplines show up here: **ask first who the control is** (this family is script semantics, not Java),
and **when the contract and the implementation fight, take evidence first and do not change either side on your own** (the previous round's B321 rushed to "change it to match Java",
and after the change it conflicted with the ground-truth table and was reverted).
