# COMO Libcore Memory-Safety Report (phase 2 · priority 2)

State: **Current** (the full aubsan run is in progress; the four items settled this round are in §3, and the items §4 did not cover are in §5)

- Subject: `/home/xilong/como/como`, baseline HEAD `d4fb020a` plus this round's fixes (working tree, not committed)
- Tools: ASan + UBSan (`como_linux_x64_aubsan`: `-O0 -g -fsanitize=address,undefined`)
- Relation to `docs/audit/04-memory-lifecycle.md`: that round's full aubsan suite (2026-11-08) was 245 binaries with zero reports.
  This round re-ran B300–B312, which landed after that, together with a larger coverage surface, **and made "UBSan reports are 0" an acceptance condition**

---

## 1. Method

1. On the aubsan tree, first additionally build 16 binaries for "the modules HEAD changed most recently" (`System`/`Permissions`/`text/*`/`Calendar`/
   `Formatter`/`IdentityHashMap`/`JapaneseImperialCalendar`/`Timer`/`Memory`), and run them alone to look at reports;
2. then fill out all 268 targets of the tree, run the whole suite with `runAllTests.sh -t como_linux_x64_aubsan -s`,
   and collect `runtime error` / `AddressSanitizer` lines per binary;
3. take each report back to the source, judge whether it is "an implementation defect", "the test's own probe", or "a contract gap", and then decide whether to fix it;
4. every fix must have: reproducible before the change (the same binary, the same case), 0 reports after the change, and an unchanged release result.

Reproduction command (one case):

```bash
cd /home/xilong/como/como
source build/envsetup.sh && como_linux_x64_aubsan
cd "$OUT_PATH"
export LD_LIBRARY_PATH="$BIN_PATH:$OUT_PATH:$OUT_PATH/system"
export ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0
./test/<dir>/<binary> --gtest_filter='<Suite>.<Case>'
```

> `detect_odr_violation=0` is required: libcore.so and comort.so each have a copy of `soMetadataHandle`.
> Without changing it, every aubsan process aborts at startup (pre-existing, unrelated to this work item).
> `detect_leaks=0`: the leak of resident metadata is a pre-existing item; see §5.

## 2. The 16 binaries run first (recently changed modules)

| Binary | Cases | Reports |
|---|---:|---:|
| testSystem | 8 | 0 |
| testPermissions / testPermission | 4 / 15 | 0 |
| testDateFormatSymbols | 8 | 0 |
| testDecimalFormat | 20 | 0 |
| testDecimalFormatSymbols | 8 | 0 |
| testNumberFormat | 6 | 0 |
| testSimpleDateFormat | 30 | 0 |
| testCalendar | 38 | 0 |
| testGregorianCalendar | 21 | **1 (B314)** |
| testCurrency | 6 | 0 |
| testFormatter | 24 | **1 (B313)** |
| testIdentityHashMap | 6 | 0 |
| testJapaneseImperialCalendar | 8 | 0 |
| testTimer | 14 | 0 |
| testBugHuntMemory | 6 | 0 |

## 3. The four items settled this round

| ID | Location | One line | Severity | Status |
|---|---|---|---|---|
| B313 | `como/misc/FDBigInteger.cpp:213` | Java's 32-bit left-shift wraparound was written as a C++ signed left shift (UBSan reports overflow) | medium | Fixed |
| B314 | `como/util/calendar/AbstractCalendar.cpp:195` | `days * 86400000` overflows on Long (Java wraps / C++ is UB) | medium | Fixed (one site of the same shape was changed with it) |
| B315 | `como/io/DirectByteBuffer.cpp:40` | `capacity + 7` of a direct buffer wraps on int: **it answers success and hands back a 2 GiB buffer with no memory behind it** | **high** | Fixed |
| B316 | `como/core/AbstractStringBuilder.cpp:657` | `replace(start, end, null)` is treated as "replace with empty text": answers NOERROR and deletes the range (Java answers NPE, and the text does not move) | medium | Fixed |
| B317 | `DeserializeAdjust` in `como/runtime/metadata/MetadataSerializer.cpp` | Metadata that has been modified can point at an unaligned place, and reading it as a struct is UB (40 reports) | medium (architecture-dependent) | Fixed (one converging check) |
| B318 | `ZoneInfo`/`Calendar`/`FieldPosition`/`FloatingDecimal`/`FDBigInteger`/`ThreadLocalRandom`/`fdlibm` plus two test sites | Java's wraparound arithmetic is scattered around: 12 signed overflow / left shift reports | medium | Fixed |

### B315 (high, the heaviest this round)

```text
What is seen (visible on release):
    ByteBufferFactory::AllocateDirect(Integer.MAX_VALUE) answers NOERROR and
    hands back a non-null direct buffer of capacity 2 GiB. The same log line says
    "ERROR Array: Invalid array size -2147483642" — INT_MAX + 7 wraps to a negative,
    and the array was not allocated. mBuffer is empty, mAllocatedAddress is 0, and there is not one byte behind the buffer.
Measured before the fix (two assertions of a new testDirectByteBuffer case):
    Expected: E_OUT_OF_MEMORY_ERROR  Actual: 0
    Value of: buffer == nullptr    Actual: false
Fix:
    MemoryRef computes capacity + 7 in 64 bits, and does not allocate past the Integer limit;
    AllocateDirect, on seeing mBuffer.IsNull(), answers E_OUT_OF_MEMORY_ERROR directly.
Criterion:
    testDirectByteBuffer 9 → 10 (ACapacityTooLargeToHoldIsOutOfMemory),
    and the same case has a positive control (AllocateDirect(4) still succeeds, capacity 4).
```

### B316 (medium)

```text
What is seen: sb = "abcdef"; sb->Replace(1, 3, String()) → NOERROR, and the text becomes "adef"
      Java: NPE, and the text is still "abcdef" (measured on the local JDK 17)
      aubsan also reports AbstractStringBuilder.cpp:713: null pointer passed as argument 2
Fix: after the range check, add str.IsNull() → E_NULL_POINTER_EXCEPTION
      (Java also checks the range first and then str.length(); the empty text String("") stays as it was)
Criterion: testStringBuilder 34 → 35 (NothingIsNotATextToReplaceWith); two lines were red before the fix.
```

### B313 / B314 (the UB family)

Details are in B313/B314 of `docs/ai/known-issues.md`. The points:

- both are of the family "Java defines signed arithmetic as wraparound, and C++'s is UB";
- on the release tree (`-Os`) the answer does not change on this machine. **Only aubsan can see it**, so the criterion is
  "the same case's reports go 1 → 0" plus an unchanged value-level ground-truth table;
- B314 adds one more value-level criterion, `WhatTheCalendarAnswersAtTheEdgeOfALong` (10 lines of JDK ground truth,
  including Long.MAX/MIN and the two lines that cross the multiplication boundary). It both pins the wraparound semantics and guards against a later change to saturating arithmetic.

## 4. Swept, and **no** defect found (so a later person does not redo it)

| Sweep | Scale | Conclusion |
|---|---|---|
| "An optional out-parameter (`= nullptr`) is written unconditionally" | 55 CDL groups of (method, parameter) × implementations across the library | **0 sites** (after the B279 fix this family is clean; the null check of `ConcurrentHashMap::Replace(k,old,new)` is on record) |
| "An empty function body / only return NOERROR" | 85 sites | All benign: constructors, the no-op of `Close`/`Flush`, the pass-through of `BlockGuard`/`CloseGuard`, `CheckAccess` (no security manager), `TraceInstructions` (deprecated in Java), `PushbackInputStream::Mark`, `Member::SetAccessible` (CDL has no access restriction to begin with, `IsAccessible` is always true, and the comment says so) |
| Window checks of `Memory::Poke*Array` | 7 entries | **There is no check**, but every caller in the library (each overload of `DirectByteBuffer::Put`) does `CheckBounds` first. `Memory` is not exposed as a COMO interface; it is an internal API. Recorded, not changed (different from the Peek side of B289, which was already aligned; that side has the check of `dst.Copy`) |
| Leftover "comma walk / comma-taken answer" | 402 candidates across the library, looked at one by one | 12 sites are a real "drop the answer and then read that variable" (`Runtime.cpp` ×2, `System.cpp` ×2, `BlockGuardOs.cpp` ×2, `IoUtils.cpp`, `BasicLruCache.cpp`, `TimeZoneDataFiles.cpp`, `ThreadGroup.cpp`, `UnicodeLocaleExtension.cpp` ×2). **Every site's failure path was followed: the call being asked cannot refuse in today's implementation** (`GetSize`/`GetLength`/`IsEmpty`/`IsAlive`/`Contains` all cannot fail), so these are "leftovers of the same family as the B194/B195 batch", with no reachable error. Recorded. No change is made that would have no criterion |

## 5. Not covered this round, left for the next round

1. **LSan / leaks**: the whole suite has always run with `detect_leaks=0`. The leak of resident metadata is a pre-existing item.
   Getting a criterion for "a new leak" needs a baseline suppression list plus a per-binary comparison, and the cost is high.
2. **MSan (uninitialized reads)**: this machine has no MSan tree. UBSan's nonnull reports cover part of the shape "a nullptr is handed out".
3. **Allocation-failure injection**: see `Libcore_Api_Contract_Audit` (the planned fault-injection section).
   B315 happens to show that the path "object state when allocation fails" is worth doing systematically.
4. **`testBugHuntLibcoreArgs` times out after a full 900 s under aubsan** (9 s on release):
   it is the probe that calls the whole library at random through reflection. The sensitivity is high and so is the cost. This round ran it alone (and obtained B315/B316).
   The full regression excludes it first (`-x libcoreargs`).

## 6. Metrics (measured)

| Metric | Value |
|---|---|
| Binaries built on the aubsan tree | 268 / 268 |
| Full aubsan suite before the fix (excluding libcoreargs/soak) | 261 binaries / 259 passed / 0 failed / 2 skipped / 4155 cases; **57 sanitizer reports across 8 binaries** |
| Full aubsan suite after the fix | See §7 (the same command, re-run) |
| UB that was fixed | B313 (3 lines), B314 (2 sites), B317 (1 converging check), B318 (7 implementation files + fdlibm + 2 tests) |
| "Answers success but there is no object" that was fixed | 1 site (B315, high) |
| Semantic divergence that was fixed | 1 site (B316) |
| Release regression | Full suite 263 binaries / 261 passed / 0 failed / 2 skipped / **4157 cases** (+6 new criteria, 3 of them in this work item) |
| Release, run alone | testStringBuilder 35/35, testStringBuffer 16/16, testDirectByteBuffer 18/18, testTypedBuffers 25/25, testCalendar 38/38, testGregorianCalendar 22/22, testFormatter 24/24, testJapaneseImperialCalendar 8/8, testFieldPosition 14/14, testMath 31/31, testTimeUnit 12/12, testExchanger 11/11, testFloatingDecimal 5/5, testThreadLocalRandom 4/4, testClass 45/45, testBugHuntMetaData 10/10 |

## 7. Full aubsan results

(This section is filled back in after the whole suite finishes: binary count / passed / failed / report count and where they belong.)

One full run before the fix (HEAD plus the first four fixes of this round): 261 binaries / 259 passed / 0 failed / 4155 cases.
The report distribution is below (several lines at the same site are counted per binary):

| Binary | Reports | Belongs to |
|---|---:|---|
| testBugHuntMetaData | 40 | B317 (metadata not aligned) |
| testClass | 7 | B318 (ZoneInfo 6 + Calendar 1) |
| testFloatingDecimal | 4 | B318 (FloatingDecimal 3 + FDBigInteger 1) |
| testFieldPosition | 2 | B318 |
| testTimeUnit | 2 | The test's own arithmetic (the test side of B318) |
| testThreadLocalRandom | 1 | B318 |
| testExchanger | 1 | The test's own arithmetic (the test side of B318) |
| testMath | 1 | B318 (`external/fdlibm/s_rint.c`) |

After the fix (every fix of this round installed), the same command re-run:

```text
 Test binaries : 261
   Passed      : 259
   Failed      : 0
   Skipped     : 2
 Total cases   : 4159 (failed 0)
```

**0 sanitizer reports in the 261 logs** (`grep -h "runtime error\|AddressSanitizer" *.log` is empty).
The case count going from 4155 to 4157 is the part of the three new criteria of testStringBuilder/testDirectByteBuffer/testGregorianCalendar
that lands in this group (one more is outside the dataset).

Two items not included in this suite (see §5): `testBugHuntLibcoreArgs` (runs a full 900 s under ASan) and `bug_hunting/soak`
(it brings its own duration). The former was run alone this round, and it is what handed over B315/B316.

## 6. LSan sweep (17 binaries, B323)

The suite has always run with `detect_leaks=0` (the leak of resident metadata is pre-existing), so **nobody had turned LSan on
and counted them one by one**. This round turned it on and ran a batch:

| Binary | Direct leaks | Of which are "new" |
|---|---:|---:|
| testRegex | 65 → 7 | 58 → 0 (B323) |
| testFile | 6 | 0 |
| testCollections / testHashMap / testTreeMap | 6 / 6 / 6 | 0 |
| testStringBuilder | 9 | 0 |
| testArrayList / testLinkedList / testRandomAccessFile / testDataStream / testURI | 7 / 6 / 6 / 6 / 6 | 0 |
| testStreams / testString / testFormatter | 0 | 0 |

### 6.1 The only real leak: B323

`Matcher` has no destructor: the `MatcherState` `new`'d inside `OpenImpl` (ICU's
`RegexMatcher` plus the `UText` used to read it) is deleted by nobody when the matcher is released. `UsePattern` deletes the old one when the pattern is replaced,
so the "replace the pattern" path does not show it. Only the "release the matcher" path leaks.

**The affected surface**: `Pattern::Split` builds a matcher on every call — that is, one `String.split` leaks
one. The fix is to give `Matcher` a destructor (delete `mNative`). The criterion is the counter returning to the baseline
(`Matcher::StatesAlive()`, 200 matchers + 100 Splits, asserted every round). Before-fix control: hollow out the destructor,
and the criterion is red on round 0.

### 6.2 What remains is always those same few (not defects)

| Allocation site | What it is | Why it stays |
|---|---|---|
| The `std::vector` of `TPZA_Executor::Worker` | The worker table of the ZeroMQ thread pool | By design it is not destroyed inside the process (`StopAll` only stops threads) |
| `SharedBuffer::Alloc` (`AllocFromUTF8`) | Names and signatures in the metadata | The metadata is resident. It stays as long as the process lives |
| `como::Array<IMetaConstant>` | The constant table in the metadata | Same as above |

These four are in every binary, at a fixed count, and they do not grow with the number of calls — the difference from B323 is exactly here:
B323 is **one per matcher**, and it grows with calls.


### 6.4 "The test itself did not delete", found by LSan along the way

`WhatEveryPatternIsReadAsAndWrittenBackAs` of `testChoiceFormat` calls, for every line,
`GetLimits(&limits)` / `GetFormats(&texts)` (both are `[out, callee]` in the CDL,
so the caller owns them), and there is no `delete` — each of the 26 lines of the table leaks one array (LSan reports 624 bytes / 26 objects).
This is **a leak of the test itself**, not a defect of libcore. `delete` was added in the same form as the other cases in that file.
After the change, the direct leaks of that binary drop from 9 to 7 (the rest are the four resident ones of §6.2).

Along the way, all 11 sites of "a declared `Array<T>* p` is handed to `&p` and there is no `delete`" were checked:
the other 10 are all **failure paths** (`GetLimits` and the like do not write the out-parameter on a refusal, so the caller never receives anything)
or pointers to an array on the stack. They are not leaks.

### 6.3 One operational pitfall (written down)

After `libcore` source is changed, tests on the aubsan tree find `libcore.so` through `LIB_PATH=$BIN_PATH`,
while `make libcore` updates only `out/target/...`. **The copy under `bin/target/...` has to be `cp`'d by hand.**
The first measurement of B323 this round was still the old library (58 reports), because there was no `cp`, and "fixed" was nearly recorded as not fixed.
Criterion: `md5sum out/.../libcore.so bin/.../libcore.so` must be the same.
