# COMO Libcore Fuzz Test Report (phase 2 · priority 4)

State: **Current** (first batch: seed amplification of five existing random entries plus two new entries; 0 new defects found)

- Subject: HEAD `d4fb020a` plus this round's fixes (working tree, not committed)
- Method: **libFuzzer is not introduced**. First amplify seeds through the random entries the repository already has ("fixed seed + print the seed + reproduce from an environment variable"), then add entries for modules that have none (the criterion is an **invariant**, not a concrete answer)
- Reproduction: every entry accepts a seed from an environment variable, and the seed is printed at run time

---

## 1. Existing random entries (amplification results)

| Entry | Environment variable | Coverage | Seed count | Result |
|---|---|---|---:|---|
| `testDataView` | `DATAVIEW_SEED` | 16/32/64-bit reads and writes, both byte orders, Float16, unaligned offsets, Resize | 3000 | 0 failures |
| `testBugHuntParse` | `REGEX_SEED` | Regex compile → match → replace → split | 500 | 0 failures |
| same | `DATE_PATTERN_SEED` | The small language of date-format patterns | 500 | 0 failures |
| same | `DECIMAL_PATTERN_SEED` | The small language of decimal-format patterns | 500 | 0 failures |
| same | `CHOICE_PATTERN_SEED` | ChoiceFormat patterns | 500 | 0 failures |
| same | `URI_SEED` | URI parse and rewrite | 500 | 0 failures |
| `testBugHuntReflect` | `METAFUZZ_SEED` | Random edits of metadata bytes (type / base interface / coclass interface / method) | 200 | 0 failures |

About **3400 runs in total, 0 crashes / hangs / assertion failures**.

> These 3400 runs are not "run once": each run contains hundreds to thousands of rounds internally (for example dataview does about 20,000
> reads and writes per run, and metafuzz asks about 2.9 million "questions" per run). So the table above says that **the input space of these entries has already been swept fairly clean**, and adding more seeds has diminishing returns — the next batch should add new entries.

## 2. New entries: Charset encode and decode (added this round)

`test/libcore/como/io/charset/coder` previously had 46 cases and **no random entry**. This round adds two:

### 2.1 Random bytes → decoder (`CharsetCoderFuzz.RandomBytesGivenToADecoderAreEitherReadOrRefused`)

- Seven charsets: UTF-8, UTF-16, UTF-16LE, UTF-16BE, GB18030, ISO-8859-1, US-ASCII;
- Each time, 0–64 random bytes are given to `ICharsetDecoder::Decode(ByteBuffer, out)`;
- Criterion (invariant): **either text is produced, or the call refuses; if a refusal also hands text back, that text must still obey the next rule**;
  the number of characters in the text must not exceed what the bytes can carry (`chars * bytesPerChar <= length + bytesPerChar`) —
  the decoder does not invent characters out of nothing, and a replacement character must occupy at least one of the bytes it replaces.

### 2.2 Random text → encoder (`CharsetCoderFuzz.RandomTextGivenToAnEncoderIsEitherWrittenOrRefused`)

- The same set of charsets; 0–32 random code points (the surrogate range is skipped, so they are legal characters);
- Goes through `ICharsetEncoder::Encode(CharBuffer, out)`, then the bytes it wrote are read back with a decoder of the same charset;
- Criterion: **either bytes are written, or the call refuses; the number of bytes written does not exceed `6 * character count + 8`**;
  the read-back must not crash.

### 2.3 Sweep results

| Seed range | Result | Time |
|---|---|---|
| 1–300 | 0 failures | 14 s |
| 301–3000 | 0 failures | 119 s |

3000 seeds × 7 charsets per seed × (200 decodes + 200 encodes) ≈ **8.4 million encode/decode operations**, zero crashes,
zero hangs, zero invariant violations.

### 2.4 One criterion that was relaxed (recorded as it is)

The first version of the criterion said "a refusal must not hand text back". Measured, **it went red immediately**: `Decode(bb, out)` first builds the output buffer from
`averageCharsPerByte`, then decodes step by step. On a bad byte it leaves the text "read up to there" in the
out-parameter and reports the refusal with an ECode. Java's `decode(ByteBuffer)` throws, and the caller cannot obtain a partial result.
The two shapes differ, but **the C++ side does not drop information** (the caller still looks only at the ECode). So the criterion was changed to
"if a refusal has text, the text still obeys the upper bound", and the difference is written here rather than treated as a defect.

## 3. What was not done (and why)

1. **Coverage-guided fuzz (libFuzzer/AFL)**: this machine has no build rule that compiles libcore into a libFuzzer target,
   and almost every libcore entry requires the precondition "the component is loaded and the object is constructed". Putting libFuzzer on it directly needs a
   harness. This round first obtained the same thing with "hand-written invariants + seed amplification", at much lower cost.
   If it is done, the first step is to write an `LLVMFuzzerTestOneInput` each for `CharsetDecoder`/`Parcel`/`Formatter`,
   and build a separate binary behind a `COMO_WITH_FUZZ` switch.
2. **Automatic failure minimization**: a failure now prints the seed, and a person can reproduce it, but there is no reducer that "automatically deletes half the input".
   The next batch adds this on `seedsweep.sh`: on failure, greedily truncate the byte array until the shortest input that still fails.
3. **Running failing seeds on the aubsan tree**: this round had no failing seeds, so this step never triggered.

## 4. Conclusions

- The five existing entries are stable under 3400 seed-amplification runs: the "random input" side of these modules has no new defect for now;
- The new Charset entries ran 8.4 million encode/decode operations and **found no defect**, but the invariant "a decoder must not invent characters"
  is now pinned in the suite (a later decoder change will be caught by it);
- The two defects actually found this round (B315 direct buffer, B316 `replace(null)`) came from
  `testBugHuntLibcoreArgs` (reflection-driven random calls across the library), not from these entries —
  which shows that **"calling methods at random from the metadata" is more effective than "hand-written random input per module"**,
  consistent with the prototype direction in phase 2 §8.10.
