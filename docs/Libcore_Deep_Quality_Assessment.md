# COMO Libcore Phase-2 Deep Quality Verification — Phase-1 Survey of the Current State and the Quality Baseline

State: **Current** (phase 1 is complete; phases 2 through 4 proceed item by item according to the plan in §8)

- Subject of the survey: `/home/xilong/como/como`, HEAD = `d4fb020a` (2026-11-14 15:14, "runtime and tools: fix the address-space wrap from reading a /proc kilobyte count into an int (B312), and fill in failure-path diagnostics for the stress test")
- Method of the survey: read-only source and documents, plus one full regression (build + run). No implementation and no test is modified
- This document answers only "what exists now, what is missing, and which one thing to do first". The conclusions of each work item are in their own reports (see §0.2)

---

## 0. Where this file sits

### 0.1 Phase breakdown

| Phase | Content | Status |
|---|---|---|
| Phase 1 | Survey of the current state, inventory of capabilities, quantification of gaps, risk ranking, the phase-2 plan | **Complete (this document)** |
| Phase 2 | Ten special verifications (differential / memory / contract / fuzz / concurrency / fault injection / mutation / compiler / defect patterns / reflection-driven prototype) | Not started |
| Phase 3 | Minimal reproduction, root cause, fix, and regression of deterministic defects | Not started |
| Phase 4 | Roll up into an overall assessment and an improvement plan | Not started |

### 0.2 Deliverables and how they correspond to this document

Of the nine documents the task requires, phase 1 writes only the first. The rest land at the end of each phase-2 work item. §8 of this document gives the way each one is produced and its preconditions.

| Deliverable | Status | Note |
|---|---|---|
| `Libcore_Deep_Quality_Assessment.md` | **This document (baseline edition; §13 is updated continuously)** | Updated to the final edition after phases 2 through 4 are complete |
| `Libcore_Memory_Safety_Report.md` | **Landed (one closed loop)** | Six defects, B313–B318; see §13.1 |
| `Libcore_Fuzz_Test_Report.md` | **Landed (first batch)** | 3400 existing seeds plus two new entries; see §13.2 |
| `Libcore_API_Contract_Audit.md` | **Landed (the static side)** | Three scans with zero defects, plus contract-block coverage; see §13.5 |
| `Libcore_Concurrency_Test_Report.md` | **Landed (first batch)** | aubsan, 6 seeds × 120 s; see §13.6 |
| `Libcore_Differential_Test_Report.md` | **Landed (first batch)** | 196 lines of ground truth for Charset step-by-step decode; see §13.10 |
| `Libcore_Mutation_Test_Report.md` | **Landed (first batch)** | Driver checked in plus 12 groups; Score 9/12 → 11/12; see §13.7 |
| `Libcore_Compiler_Matrix_Report.md` | **Landed (first batch)** | One each of gcc -O2 / gcc -O3 / clang; see §13.8 |
| `Libcore_Fault_Injection_Report.md` | **Landed (first batch)** | Write failure / open failure / fd exhaustion; see §13.9 |
| `Libcore_Bug_Knowledge_Base.md` | **Landed (first batch)** | Six families plus executable searches; see §13.11 |
| `Libcore_Reflection_Driven_Prototype.md` | **Landed (first prototype)** | 208 coclasses × 292 interfaces; see §13.12 |
| `Libcore_Quality_Improvement_Plan.md` | Waiting for phase 4 | Joins end to end with the plan in §8 of this document |

### 0.3 Relation to the existing `docs/audit/` series

`docs/audit/01..07` (the full quality audit of 2026-11) already covers "code review / Android semantic consistency / white-box criteria /
memory lifetime / concurrency / the defect list / risks". This phase does not redo the conclusions of those seven documents. It takes them as **input and the baseline**,
and lists separately "which verification capability is still missing". When reading this document, if you want the full root cause of a defect, follow the index in §6 to `docs/audit/06`
and `docs/ai/known-issues.md`.

---

## 1. Survey method and reproducible evidence

Every number in this document can be recomputed with the commands below (on the same machine, on the same HEAD):

```bash
# Full regression (including the build; 7 minutes 51 seconds this time)
cd /home/xilong/como/como
./tools/runAllTests.sh -t como_linux_x64 -o /home/xilong/hd8t/tmp/suite-p1

# Contract inventory (343 interfaces / 208 coclasses / 3366 methods / 773 anomalies)
python3 tools/libcore_inventory.py --root . --src libcore --out /tmp/inv --name libcore --quiet

# Case scale
grep -rhoE '^TEST(_F)?\(' test --include=*.cpp | wc -l

# Ground-truth-table (differential) directory count
grep -rln "WhatJavaAnswers\|WhatEveryLine" test/libcore --include=*.cpp | wc -l

# Cases that are skipped
grep -rn "GTEST_SKIP\|DISABLED_" test --include=*.cpp
```

The regression result measured this time (`/home/xilong/hd8t/tmp/suite-p1/summary.txt`):

```text
 Test binaries : 263
   Passed      : 261
   Failed      : 0
   Skipped     : 2        (entrypoint/testEntryPoint, runtime/rpc/testZMQ: no gtest output)
 Total cases   : 4151 (failed 0)
 Start 15:22:41 / End 15:30:32
```

The build products agree with HEAD (the md5 of `libcore.so` / `comort.so` is the same under `bin/target` and `out/target`, and the mtime is later than
the B312 source change), so this baseline can serve as the control reference for phase 2.

> Note: the baselines written in `docs/libcore/migration_status.md` and `docs/audit/*` (248 binaries / 4022 cases) **are already behind**.
> Directories were added after that (`testTimer`, `testScanner`, `testPermissions`, `testJapaneseImperialCalendar`,
> `testThreadLocal`, `testAttributedString`, `testFormatter`, and others), as were the case counts of the RPC stage. Take this document's 263 / 4151 as the reference,
> and require that each later batch's +N maps, line by line, to a new criterion.

---

## 2. Scale of the code and the components

| Item | Count | Source |
|---|---:|---|
| `libcore/src` (C++ implementation) | 173,328 lines | `find libcore/src -name '*.cpp' \| xargs wc -l` |
| `libcore/inc` (public headers) | 73,024 lines | Same as above (`*.h`) |
| `libcore/cdl` (contracts) | 58,265 lines / 353 files | `find libcore/cdl -name '*.cdl'` |
| `como/runtime` (the runtime) | 62,555 lines | `find como/runtime` |
| `test` (excluding Java probes) | 332,472 lines | `find test` |
| Interfaces / coclasses / enumerations | 343 / 208 / 6 | inventory |
| Interface methods / constructors | 3366 / 114+ | inventory |
| Namespaces | 46 | inventory |
| Implementation classes that participate in the build (`implementation`) | 400 | inventory |

Method counts by namespace (the first-layer basis for deciding "which piece is worth the investment"):

```text
como::util                703     como::io                  444
como::core                420     como::util::concurrent    255
como::text                187     libcore::io               166
como::io::channels         94     como::util::concurrent::atomic 93
como::math                 86     como::util::calendar       83
jing::system               79     como::core::MathStatic     64
como::io::charset          55     como::util::concurrent::locks 53
como::util::typescript     50     como::net                  48
como::util::regex          45     libcore::util              39
libcore::icu               36     (the rest are the various *Static::Class and a few namespaces)
```

---

## 3. The current state of the test system

### 3.1 Three layers of the test tree

| Tree | Directories | `TEST` cases | Purpose |
|---|---:|---:|---|
| `test/libcore` | 197 | 3295 | Behavioral tests of the libcore public API (organized by package) |
| `test/runtime` | 62 | 382 | The Runtime itself: array/string/reflection/rpc/util/mutex… |
| `test/bug_hunting` | 26 | 488 | Guard cases built for defects already fixed, plus special probes (memory/lifecycle/parse/nio/soak/…) |
| `test/compiler*` | 3 | — | The CDL compiler and the generator |

268 test binaries are compiled (`runAllTests.sh` collects 263; the difference is the service side of the RPC stage and a few with no gtest output).

### 3.2 Build trees (current state)

| Tree | Configuration | Size | Availability (checked this time) |
|---|---|---|---|
| `como.linux.x64.rls` | `-Os`, `-fvisibility=hidden`, shipping configuration | 1.3 G | **Fully usable** (263 binaries; this is the tree this baseline ran) |
| `como.linux.x64.dbg` | `-O0 -g` | 2.5 G | Present; completeness was not checked |
| `como.linux.x64.dbg.address-undefined` | ASan + UBSan | 1.4 G | **Only 11 test binaries**. It has to be filled out before a memory work item can be done |
| `como.linux.x64.dbg.thread` | TSan | 530 M | **Only 1 test binary**. It has to be filled out before a data-race work item can be done |

The `como_linux_x64_cov` target (`--coverage -O0`) exists, but there is no corresponding `out` tree, and no archived coverage data
(§5.4 lists this as a gap).

### 3.3 Drivers and tools

| Asset | Location | Current state |
|---|---|---|
| Regression driver | `tools/runAllTests.sh` | Build + run alone + the RPC stage (start servicemanager/service) + summary; `-t/-f/-x/-s/-o/-T/-R` are all present |
| Stress driver | `tools/runStressTest.sh` | `--duration/--threads/--seed/--target` and others; the 30-minute long run has a baseline (`docs/StressTest.md`) |
| Contract inventory | `tools/libcore_inventory.py` | Parses CCDL, writes JSON/MD, including `anomalies` and `--comments` coverage |
| Migration inventory | `tools/libcore_migration_status.py` | Generates `migration_status.md` from the full-suite log (what was counted) |
| Static scans | `test/libcore/probes/python/{scan_nullparam,misra_scan,fix_comod_all}.py` | Three pattern scans: "an interface pointer is not checked for null", "one statement per line", "comma walk" |
| Mutation scripts | `test/libcore/probes/python/mut189,190,192,193,194.py` | Five one-shot batches, paths hard-coded, and the pattern is correct (backup → mutate → rebuild → run → restore) |
| Java ground-truth probes | `test/libcore/probes/**/*.java` | 48 programs. The README has a 47-line index of "probe → test directory → line count" |
| Concurrent soak | `test/libcore/como/util/concurrent/soak` (`comoConcurrentSoak`) | Semantic criterion `lost from maps` plus ASan reports, multiple seeds |
| Reflection stress | `test/bug_hunting/{reflect,reflectstress,metadata}` | Random metadata bytes, a concurrent first build, reachability of parameter types |

---

## 4. Capability matrix of the ten work items

How a cell is judged: **Already present** = there is a reusable implementation and a criterion; **Partial** = there is a skeleton, but the coverage or the ability to re-run it is not enough; **Missing** = not in the repository.

### 4.1 Android differential testing — `Partial (on the strong side)`

Already present:

- 95 test directories hold **whole-table** Java ground truth (the keywords `WhatJavaAnswers` / `WhatEveryLine`), concentrated in
  `util` (53), `io` (16), `core` (13), `text` (3), `math` (3);
- another 35 directories compare by "a Java answer noted beside each assertion" (for example `io/charset/coder`, `io/file`, `security/cca`);
- 48 Java probe programs are checked in, and the README states "the table can be re-derived";
- the concurrent classes take another path: rewritten from the jsr166 tests (`jsr166_tests_migration.md` has a chronicle of 13 batches).

Gaps:

- **50 test directories have no Java control at all** (`util/dataview` 49 cases, `libcore/io` 61 cases, `core/class` 45 cases,
  `io/charset/coder` 46 cases, `io/socketchannel` 42 cases, `util/stdvector` 42 cases, `util/stdstring` 33 cases, …);
- **only 38 test directories have their probe in the repository**. The other 57 tables cannot be re-derived from the repository (the probes were left in session directories);
- the 15 classes of `java.util.concurrent` **have no Java ground-truth table**, only the semantic criteria of jsr166;
- the ICU base (`Locale`, `DecimalFormat`, `SimpleDateFormat`, `TimeZoneNames`) cannot be differenced directly.
  The existing conclusions are mostly "a pre-existing divergence from the desktop JDK" (`docs/libcore/libcore_gap.md` §10.4).

### 4.2 Fuzz Testing — `Partial (weak)`

Already present:

- Handwritten random-line drivers: `test/bug_hunting/parse` (numbers / regex / date format / decimal format, a fixed seed, overridable with `*_SEED`,
  once swept 3000 seeds ≈ 9 million patterns), `StringFuzz` of `bug_hunting/core`, `MetaFromBytes` of `bug_hunting/metadata`
  (a fixed seed edits metadata bytes), `test/llm_device` (picks a coclass at random and calls a method);
- concurrent random stress: `test/stress` (26 random Ops).

Gaps:

- **There is no coverage-guided fuzz** (inside the repository, `LLVMFuzzerTestOneInput` exists only in `external/libzmq`; libcore has none);
- on failure, **the input is not saved automatically and not minimized automatically**: the seed is only printed, and a person reproduces it;
- few modules are on the random surface: outside String/collections/IO/NIO/regex, `Formatter`, `Scanner`, `Properties`,
  `Charset` encode and decode, and `Parcel` serialization have no random entry;
- there is no automatic chain that "runs the same input once more on the ASan tree".

### 4.3 Memory safety and resource lifetime — `Partial (strong in criteria, weak in a standing toolchain)`

Already present:

- `test/bug_hunting/memory` (6 cases of unaligned address reads and writes), `lifecycle` (10 reference-count cases, including concurrent AddRef/Release),
  `invokepool` (ownership of thread-pool slots), `stateful` (repeated stories of a stateful model), `soak`;
- a large number of "UAF / double free / out of bounds" fixes in the historical criteria (B276, B279, B283, B287, B289, B310, and others), each with a before-fix control;
- leak criteria: object counts before and after load/unload, and the counts of `/proc/self/fd` and `/proc/self/task` (`bug_hunting/load`, `soak`).

Gaps:

- **the aubsan tree has only 11 binaries built**. One full memory work item has to fill the build first (the cost is in §5.4);
- LSan is used only in the `detect_leaks=0` form (the resident metadata leak is treated as pre-existing). **There is no criterion for "a new leak"**;
- there is no `MSan` (uninitialized reads) and no separate `-fsanitize=leak` configuration;
- there is no `Clang Static Analyzer` report (the static means inside the repository are the handwritten scanners, §3.3).

### 4.4 Concurrency correctness — `Partial (soak is strong, scheduling perturbation is weak)`

Already present:

- `comoConcurrentSoak` (release, 5 seeds × 300 s, with a complementary aubsan run). The criteria are `lost from maps` plus ASan;
- `test/stress` (8 threads, RPC + reflection + a concurrency mix, a 30-minute baseline);
- concurrent criteria migrated from jsr166 (15 classes in the `concurrent` directory, including StampedLock/ReentrantReadWriteLock/Exchanger);
- work items related to thread scheduling: `bug_hunting/monitor` (29 cases, including orphan monitors), `bug_hunting/concurrency` (a concurrent first build of metadata).

Gaps:

- **the TSan tree has only 1 binary**. The existing TSan conclusion is "dozens of singleton races are pre-existing", but there is no per-module allowlist and no threshold;
- there is no deadlock detector (a timeout is the only way to judge "it does not finish");
- there is no general harness for "random scheduling perturbation" (such as staggered arrival / random yield / priority-inversion injection);
- fairness, starvation, and lost wakeups can only be covered by individual cases (of the `OneOfManyThreads…` kind). There is no systematic matrix.

### 4.5 Mutation Testing — `Partial (a large historical volume, not re-runnable)`

Already present:

- the chronicle documents record about **832 mutation groups** in total (search those documents for `mutation groups`), the great majority "all red";
- 5 scripts inside the repository (`mut189/190/192/193/194.py`) demonstrate the correct pattern: backup → remove the guard → rebuild →
  run the criterion → restore → check the baseline;
- a criterion for "equivalent mutants" has already settled out (the three causes in §6.3 below).

Gaps:

- there is no unified mutation driver (pick a site, batch, timeout, summarize results), and no **re-runnable mutation score**;
- there is no score counted per module, and no regression measure of "whether a new criterion raises the score";
- the mutation scripts hard-code absolute paths and a fixed `TEST` path. Changing modules means rewriting them.

### 4.6 API contract and exception-semantics audit — `Partial (the base is good, the coverage is low)`

Already present:

- `tools/libcore_inventory.py` can enumerate 343 interfaces / 3366 methods / parameter directions / contract-block numbers, and it reports `anomalies`;
- `test/libcore/como/core/class` (45 cases) is a consistency scan at the whole-component level (every method can be found again by name plus signature,
  every constructor can be found again by signature, the name agrees in three places, assignable is one-way). `test/runtime/reflection` (23 cases) covers the metadata surface;
- the criteria for error-code propagation are already a system (B222, B251, B253, and others: "a refusal must propagate and not one character is written").

Gaps:

- **contract blocks (`//@IX_N#`) cover only 218/3366 methods**. Of 751 overload declarations, 214 have a block, and **537 overloads have no block**
  (almost all of the inventory's 773 anomalies are the conventional noise of this one rule);
- **50 interfaces have never been cited by any test** (`IBaseCalendar`, `IObjectInput(ObjectInputStream)`, `ISocket`,
  the `IStreamDecoder/Encoder` pair, the `IStruct*` family, `IICU`, `ILocaleData`, `ITimeZoneNames`, `IReporter`, …);
- **28 coclasses have never been cited by any test** (`CICU`, `CLocaleData`, `COs`, `CStruct*`, `CSocketOptions`,
  `CBlockGuard`/`CCloseGuard`, `CPathClassLoader`, `CFDBigInteger`, …);
- there is no automatic comparison of "CDL declaration ↔ C++ implementation signature" (today it relies on compile time plus a person looking). The semantic deviation of B13,
  `[out] T*` recorded as OUT, was found by a person, and it is still not fixed (4 `Format` methods are unreachable by reflection).

### 4.7 Fault injection and exception recovery — `Partial (only the two paths of loading and metadata)`

Already present:

- `bug_hunting/load`: 7 cases — the path is not a component, the file is not a component, the name does not exist, reload after unload, load/unload leaves nothing behind,
  attributes agree with the metadata, and loading the same component twice is the same copy;
- `bug_hunting/metadata`: refusal of damaged or randomized metadata bytes, and the service does not crash;
- `bug_hunting/rpcproto`: a hand-built malformed request packet is fed to `stub->Invoke` (a missing argument, a wrong type, a packet cut in half).

Gaps:

- **there is no allocation-failure injection** (no `LD_PRELOAD` malloc failer, and no path criterion for "if memory cannot be obtained, refuse");
- there is no injection of thread-creation failure, fd exhaustion, a disk write failure (`ENOSPC`), or a read-only file;
- there is no automation of an RPC peer exiting abnormally (`clientZMQObjectLeak` tests only object reclamation);
- there is no combined injection of "partial success, then a later failure" (for example a failure after half a write, and the object state must be distinguishable).

### 4.8 Compiler and toolchain cross-check — `Missing (only one gcc)`

Current state:

- the only compiler is gcc 11.4. Clang 14 is installed, but the x64 target **has no clang toolchain file**
  (`toolchain/clang` is referenced only by `como_android_aarch64.cmake` / `como_openEuler_riscv64.cmake`);
- the optimization levels are only `-Os` (rls) and `-O0 -g` (dbg). **There is no `-O2` / `-O3` / ThinLTO**;
- the architecture targets include aarch64 / riscv64 / x32 / aarch32, but their build state was not verified this time;
- sanitizers: the two targets ASan+UBSan (aubsan) and TSan (thread) exist. There is no MSan.

So defects of the class "undefined behavior / sensitive to optimization / a platform difference" can currently be found only in the two compilation forms `-O0` and `-Os`.
Defects of the aliasing/lifetime-assumption class under `-O2` are a blind spot (and `-Os` and `-O0` are exactly the ones most likely to hide them).

### 4.9 Historical bug-pattern analysis — `Already present (a large body of writing)`

- Defect numbers have reached **B312**. `docs/audit/06-defect-list.md` registers B240–B289 line by line (44 rows).
  `docs/ai/known-issues.md` keeps the full entries of B13/B14/B276/B287/B288/B289/B312 and A1–A3;
- two chronicles (`android_tests_migration.md`, 10,481 lines and 276 sections; `jsr166_tests_migration.md`, 5,668 lines and 13 batches)
  record, for each batch, "the criterion / the before-fix control / the mutant / the regression numbers";
- the patterns have taken shape (summarized as six families in §6.2).

Gap: the patterns are **narrative**. There is no machine-searchable label (no index of "symptom → code shape → search command"),
so "does a new module have a form of the same kind" currently depends on a person remembering.

### 4.10 Audit of test-system completeness — `Partial`

Already present:

- `tools/libcore_migration_status.py` matches 7331 + 3408 method declarations on the Android side against 2739 `TEST`s on the COMO side
  (136 test classes match), and explains line by line "why this class has no local criterion";
- the G table of `docs/libcore/libcore_gap.md` (P0/P1/P2) registers implementation gaps and items already closed.

Gaps (measured this time):

| Phenomenon | Count | Location |
|---|---:|---|
| Test files with no gtest assertion at all | 3 | `test/runtime/IP_Utils/main.cpp`, `test/runtime/util/testStrToX_Hashmap.cpp`, `test/runtime/util/testMac.cpp` |
| Cases that only printf and do not judge | 6 files (3 of them are whole files with zero assertions) | `test/runtime/util/{testMutex,testTimespecUtils,testDebugUtils,testStrToX_Hashmap,testMac}.cpp`, `test/runtime/IP_Utils/main.cpp` (smoke-test style) |
| `DISABLED_` cases | 2 | `RuntimeArrayAtOnce.DISABLED_WhatIsReadWhileItIsGivenAnotherIsWhole` (the record of B288), `DataViewPerformance.DISABLED_WhatAPrimitiveReadAndWriteCosts` (performance) |
| `GTEST_SKIP` | 21 | 15 "no rpcservice is running", 5 "the time-zone library is absent", 1 "the address space is < 4 TiB" |
| Line-coverage data | 0 | The `como_linux_x64_cov` target exists, and a report has never been archived |

Two further "systemic" risks (not a problem of the cases themselves):

1. **The suite's case count can be polluted by the log**: a runtime worker thread writing DEBUG logs to stdout breaks up a gtest summary line, so some binary
   is parsed as `(0 cases)` and the total is falsely low. This time all 263 binaries parsed a case count (`grep -c "(0 cases)"` = 0),
   which shows the current configuration is clean. This is still the origin of the discipline "look at Failed before looking at the total".
2. **The test environment is tightly coupled**: running the full suite with `-s` picks up old binaries. After a public `.cdl` is changed, the generated artifacts of the test directory (`libcore.cpp`,
   `_cdlc_generated_all.*`) are not refreshed automatically. A leftover `LD_PRELOAD`/`LIB_PATH` disguises itself as a regression. All of this is written in
   `docs/ai/testing.md`, but **there is no automatic check**.

---

## 5. Quantified gaps (measured this time)

### 5.1 Differential (the expansion of §4.1)

| Band | Directories | Cases |
|---|---:|---:|
| Whole-table Java ground truth | 95 | 2139 |
| A Java answer noted beside each assertion | 35 | 599 |
| No Java control at all | 50 | 557 |

The density of "whole-table" by module:

```text
util            55/88 directories have a table        core           14/33
io              16/39                  text            3/12
math             3/3                   net             2/3
misc             2/2                   security        0/4
```

### 5.2 Contract (the expansion of §4.6)

| Item | Count |
|---|---:|
| Total interface methods | 3366 |
| Methods with a contract block | 218 (6.5%) |
| Overload declarations | 751 |
| Of those, with a contract block | 214 |
| inventory anomalies | 773 (745 of them are the conventional noise of "an overload is missing a contract block") |
| Interfaces never cited by a test | 50 / 323 |
| Coclasses never cited by a test | 28 / 208 |

### 5.3 Weak assertions and skips (the expansion of §4.10)

See the table in §4.10. The point: **there are only 3 files with zero assertions, and all of them are old code under `test/runtime`**.
On the libcore side there is no case that "only runs and does not assert" (criteria all land in `EXPECT/ASSERT` or in an assertion helper).

### 5.4 Sanitizer trees (the cost, which decides how large phase 2 can be)

| Tree | Binaries already built | Rough cost of filling out the full set |
|---|---:|---|
| aubsan | 11 / 268 | A whole-tree rebuild is estimated at 25–40 minutes (`-O0` plus two sanitizers, 24 cores on this machine; not measured). After that, each implementation change is an incremental 1–2 minutes |
| tsan | 1 / 268 | Same as above. Running the tests requires `setarch x86_64 -R` (otherwise startup is `unexpected memory mapping`) |

Conclusion: the memory and concurrency work items **cannot be spread across the whole tree at once**. They should be sliced by module first (`util/concurrent`, `io`, `core/string*`).

### 5.5 Mutation (the expansion of §4.5)

- About 832 historical groups, almost all red, but **scattered across hundreds of sessions**, and most of the scripts were not checked in;
- 5 scripts are checked in. The pattern is correct, but they cannot be batched. There is no driver that "runs 20 groups at once and summarizes automatically";
- there is no historical curve of the mutation score, only sentences such as "this batch's 13 groups are all red".

### 5.6 Fault injection (the expansion of §4.7)

Covered: component-load failure, damaged metadata, a malformed RPC packet.
Not covered: allocation failure, thread-creation failure, fd exhaustion, a full disk, the peer process dying, a lock-wait timeout.

---

## 6. A portrait of the defect history

### 6.1 Distribution (the sample is the 44 entries B240–B289 of `docs/audit/06`, plus the 7 entries of known-issues)

| Module | Count | Typical |
|---|---:|---|
| `util` (collections / regex / Formatter / Scanner) | 13 | B242 AddAll drops the answer, B249 treeification tie-break, B285 the regex engine |
| `util/concurrent` (CHM/TimeUnit and others) | 5 | B276 a slot is written before the reference is added, B287 resize skips a bucket, B279 an optional out-parameter segmentation-faults |
| `io` (streams / channels / NIO / Memory) | 5 | B280 window overflow, B282/B283 a null array treated as an empty array, B289 an unaligned bulk read |
| `text` (format / date / numeric parsing) | 5 | B272 refusal kinds collapsed, B273 a non-integer is written as empty, B274 four parse sites differ from ICU |
| `core` (String/Math/threads) | 5 | B246 `ValueOf(Object)`, B251 AbstractStringBuilder writes garbage, B265 Round |
| The runtime (reflection / metadata / types) | 3 | B240 a reflection call of a static method, B284 a type chain forms a cycle, B288 the `Array` handle contract gap |
| `math` (BigInteger/BigDecimal) | 2 | B263 hashes, B264 primality |
| Build/generator (CMake / cdlc) | 3 | B241 a deleted constructor, B270 a missing generation rule, B278 a header missing an include |
| `security` / `net` / test stubs | 3 | B261 the Permission family, B275 the InetAddress hash, B269 a shared out-parameter |

### 6.2 Six families of root cause (searchable)

1. **The answer is dropped**: a missing `FAIL_RETURN` / a comma expression / `if (X(...), y)` (B194, B222, B242, B251, B253).
2. **What should be refused is not refused**: null, a negative length, an out-of-range window, an illegal enumeration (B280, B282, B283, and the sibling shape of B279).
3. **The window or the bounds are computed wrong**: `offset + length` overflows, `<=` versus `<`, whether the end is inclusive (B280, B300).
4. **A "two-step read" under concurrency**: the pointer and the length are read in two steps, and the reference count is out of step with the slot (B276, B287, B59, B288).
5. **Java semantics were not carried over in full**: the exception type, the rules for `null` differ line by line, the hash algorithm, the character set of `trim` (§6.3).
6. **Generated artifacts and the build surface**: cdlc's generated artifacts are out of step with `.cdl`, a public header was not COPY'd, a generation rule is missing (B241, B270, B278).

### 6.3 Three causes of an equivalent mutant (a historical conclusion, and it directly decides how the mutation work item reads a result)

- this site **has no observable difference** (two places say the same thing and guard the same fact; changing only one is made up by the other);
- **has this family been asked** (the ground-truth table never built that shape, so changing one site stays green);
- **asking the same thing in another shape** is what makes it visible (unsigned addition versus signed addition generates the same instruction).

These three have already caused at least five batches to "misjudge it as not enough cases having been written". Phase 2 must write them down as a decision procedure first.

---

## 7. Risk ranking

The ranking basis: historical defect density × the strength of the existing criteria × how observable the defect is (the harder it is to observe, the more dangerous).

| Level | Module | Basis |
|---|---|---|
| **High** | `util/concurrent` (the CHM/CLQ/BlockingQueue family) | The tail of the B59 UAF is not closed. Concurrent defects are probabilistic and do not show up in a single run. The criteria rely on soak and multi-threaded cases, and the coverage depends on a person designing it |
| **High** | `io` (streams / channels / NIO Buffer) | This sample has 5, and every one is "one site fixed, the other classes of the same family missed" (B280→B282→B283). The 42 cases of `io/socketchannel` have no Java control |
| **High** | Runtime object lifetime (AddRef/Release/Probe, RPC objects, across components) | The B288 contract gap (an Array handle cannot be read and written across threads) is recorded and not fixed. `test/bug_hunting/lifecycle` has only 10 cases |
| **Medium-high** | `text` (Formatter/DecimalFormat/SimpleDateFormat/Scanner) | The ICU base makes a differential impossible. There are many historical defects, but the criteria are already fairly dense |
| **Medium** | `libcore/icu`, `libcore/io` (the OS-struct family) | 36 + 166 methods, and the degree to which tests cite them is low. 28 coclasses such as `CStruct*`/`CICU` have no test citation |
| **Medium** | Reflection and metadata | The criteria are strong (reflect/reflectstress/class), but the path of an `IMetaType` argument across components still has a blind spot |
| **Low** | Wrappers and `Math` | The differential is the densest (whole tables plus bit-level ground truth). What has been found recently is only scattered divergence |
| **Low** | Collections (non-concurrent) | A whole-table differential plus stateful-model stories (stateful) plus a 45-case contract scan |

---

## 8. The phase-2 execution plan

Principle: **each work item is recorded on its own, has its own criterion, and can be rolled back on its own**. Advance only one at a time, and open the next only after one is done (avoid
"generating a large number of tests at once and finding nothing real"). Each item first states "which existing asset can be used", then states "the first-batch actions".

### 8.1 Priority 1: fill in the differential tests (produces `Libcore_Differential_Test_Report.md`)

- Reuse: the generation pattern of the 95 tables, plus the 48 probes, plus the index convention of `probes/README.md`.
- First-batch targets (picked by "many methods, few criteria, many historical defects"):
  1. `util/dataview` (49 cases, no table; the B series has produced Resize and block-move problems);
  2. `io/socketchannel` and `io/channels` (42 + 5 cases, a high-incidence area of the window family; a single machine can differential them with `Pipe` / a local socket);
  3. `libcore/io` (61 cases, `Memory`/`Os`/`IoBridge`; `/proc` and the behavior of `brk`/`mmap` can be compared directly);
  4. `util/stdvector` / `util/stdstring` (75 cases, the ArkTS type surface; when there is no Java counterpart, switch to "property criteria").
- Criterion requirement: before the fix it must be measured red (revert the implementation and rebuild), and green after. The table must be re-derivable by a probe inside the repository.

### 8.2 Priority 2: the memory-safety work item (produces `Libcore_Memory_Safety_Report.md`)

- Reuse: the criterion shapes of `bug_hunting/{memory,lifecycle,invokepool,soak}`, and the aubsan tree.
- First-batch actions:
  1. Additionally build by module on the aubsan tree (first `util/concurrent` + `io` + `core/string*`, about 60 binaries);
  2. run this batch of binaries alone, and record the count of ASan/UBSan reports (this baseline has only the release 0 failures, which is **not** sanitizer evidence;
     a full aubsan run has not been done yet; see §5.4);
  3. for B288 (an Array handle across threads), design a detection method that does not depend on the implementation (the existing DISABLED_ case corrupts the heap,
     and it can enter the suite only after it is changed to the form "a separate process plus detecting aborted");
  4. do one systematic "ledger balance" criterion for `AddRef/Release/Probe` (the existing lifetime cases are only 10).
- Criterion requirement: it passes only when the report count is 0. Any new report is reproduced first, then classified (the test's own probe, or the implementation).

### 8.3 Priority 3: the API contract audit (produces `Libcore_API_Contract_Audit.md`)

- Reuse: `tools/libcore_inventory.py` (including anomalies), and the scan-style criteria of `test/libcore/como/core/class`.
- First-batch actions:
  1. Classify, one by one, the 50 interfaces "with no test citation" and the 28 coclasses "with no test citation": "the model does not need it"
     (such as `IStruct*`), "it can only be used internally" (such as `IICU`), or "it should have a test and does not";
  2. for the batch that "should have a test", build a minimal contract case (input constraints + the error code + the state after failure). Do not chase a count;
  3. turn a "declaration and implementation semantics disagree", such as B13 (`[out] T*` recorded as OUT), into a searchable list (starting from the 4 `Format` methods).
- Criterion requirement: every contract has at least one "refusal path" assertion. Testing only the normal path is not allowed.

### 8.4 Priority 4: the fuzz work item (produces `Libcore_Fuzz_Test_Report.md`)

- Reuse: the "fixed seed + overridable + a ledger at every step" pattern of `bug_hunting/parse`.
- First-batch actions (libFuzzer is not introduced; first make "reproducible" solid):
  1. add "write it to disk on failure" to the four existing random entries: the input, the seed, the call sequence, and the return code, written to `$OUT/…/fuzzfail/`;
  2. add three entries: `Charset` encode and decode (an illegal byte sequence / a surrogate pair cut short), `Parcel` deserialization (the length field lies),
     the small language of `Formatter` format strings (there is already experience of the same kind for regex / date / decimal);
  3. minimization: a greedy reduction of a failing input by "delete one line / cut it in half", keeping the sample that still triggers the failure;
  4. each new entry first runs 3000 seeds on release, then runs the failing seeds on the aubsan tree.

### 8.5 Priority 5: the concurrency-correctness work item (produces `Libcore_Concurrency_Test_Report.md`)

- Reuse: `comoConcurrentSoak`, the jsr166 criteria, `bug_hunting/monitor`, stress.
- First-batch actions:
  1. Additionally build `util/concurrent` and `rpc` on the TSan tree (about 30 binaries), and separate the pre-existing singleton races from
     "new races in this module" (using `tools/tsan.supp` plus a result table at binary granularity);
  2. add "staggered arrival" scheduling-perturbation cases for the three classes that "will wait" (SynchronousQueue/LinkedTransferQueue/Exchanger)
     (most existing cases arrive at the same time);
  3. the ledger probe of B59 is already in the tree (ASan-only). Run a statistical window of 120 s × 6 rounds, and give a conclusion on "whether it is closed";
  4. a deadlock criterion: a matrix of "taking the lock from both directions at once" for the `LinkedBlockingDeque`/`BlockingQueue` family.

### 8.6 Priority 6: fault injection (folded into the memory/contract report, or a section of its own)

- First-batch actions:
  1. write an `LD_PRELOAD` malloc failer (fail by call sequence number), and for 10 public entries that "do allocate"
     check "returns OOM, the object state is unchanged, and nothing leaks";
  2. fd exhaustion: press `ulimit -n` down to a very small value, and run the open paths of `File*Stream`/`Socket`;
  3. the RPC peer dies: kill the service during a client call, and judge "an error code + the object is reclaimable + no crash";
  4. a full disk: limit the capacity with `tmpfs`, and test the write-failure paths of `FileOutputStream`/`RandomAccessFile`.

### 8.7 Priority 7: mutation testing (produces `Libcore_Mutation_Test_Report.md`)

- First-batch actions:
  1. write a general driver (the site table is `(name, file, old, new, target binary, filter)`), run in batch, with a timeout and a summarized score,
     and use the five scripts `mut189..194` as regression samples;
  2. do 20 groups each on three high-risk modules (`util/concurrent`, `io`, `util` collections), and count only the proportion that is "not green";
  3. every group's result must fall into one of the four classes "equivalent / turned red / segmentation fault / timeout", and be attributed by the three causes of §6.3;
  4. produce the list of "not detected", as the input of the next round of criteria (rather than changing the implementation directly).

### 8.8 Priority 8: compiler cross-check

- First-batch actions:
  1. add x64 configurations for `-O2` and `-O3` (change only the flags branch of `build/como_linux.cmake`; do not touch the source),
     and run the full suite or at least the three stages `util` + `io` + `concurrent`;
  2. add a clang x64 toolchain file (Clang 14 is already in place). First compile only libcore (do not run the tests) and look at the warnings and
     the behavioral difference from gcc;
  3. try ThinLTO once, only on the `-O2` configuration, with the focus on lifetime-sensitive code such as `AutoPtr`/`Array`.
- Criterion: the same batch of cases must have 0 failures under both compilers and both optimization levels. Any difference is classified first as UB or as an implementation assumption.

### 8.9 Priority 9: the defect-pattern knowledge base (produces `Libcore_Bug_Knowledge_Base.md`)

- First-batch action: turn the six families of §6.2 into a four-column search table, "symptom → code shape → grep command → existing criterion",
  and hang 2–3 historical B numbers on each family. Then use it to sweep the implementations of the 50 interfaces that have no test citation.

### 8.10 Priority 10: a reflection-driven automation prototype (feasibility plus a prototype; the Runtime is not changed)

- Reuse: the existing surface of `IMetaComponent`/`IMetaCoclass`/`IMetaMethod`/`IClass` (`testClass`'s 45 cases have already shown it is reachable);
  `test/llm_device` already has a prototype that "picks a coclass at random and calls a method".
- The first prototype (only three things, and full coverage is not the goal):
  1. enumerate "public methods + parameter types + directions" from the metadata, and generate boundary inputs by type (integers 0/±1/MIN/MAX, the empty string,
     an empty array, a null interface pointer);
  2. after the call, check three invariants: the return code agrees with the object state (a failure does not change visible state), the object can still be asked (it did not crash),
     and the reference count returns to its original value;
  3. write a failure as a one-line reproduction script (coclass + method + arguments), for a person to turn into a gtest.
- Explicitly not done: generating assertions automatically, changing the Runtime automatically, modifying the implementation automatically.

---

## 9. Quality-metric baseline (only measured values are filled in)

| Metric | Measured now | Target (end of phase 2) |
|---|---|---|
| Differential-test agreement rate | A single ratio cannot be given: the 95 whole-table directories are all green, the 35 annotated directories are all green, and 50 directories have no control | Bring the directories with no control down to within 30, and every new table has a probe inside the repository |
| Fuzz defects found | 0 (fuzz was not run in this phase) | Establish 3 new entries, and give "effective input count / crash count / hang count" |
| Memory-safety problems | The release full suite has 0 failures (this is not sanitizer evidence). The aubsan tree covers only 11 binaries, and no conclusion was run out of it | aubsan covers ≥ 80 binaries, and ASan/UBSan reports are 0 |
| Concurrent-defect count | soak, 5 seeds × 300 s, all green (the historical baseline). B59 is not closed | B59 is given a conclusion (closed, or the conditions under which it cannot be reproduced are stated) |
| Mutation Score | Cannot be computed (832 historical groups are scattered, and there is no driver) | 20 groups each on three modules, and give "the proportion that is not green" plus the undetected list |
| API contract coverage | Methods 218/3366 (6.5%). Interfaces cited by a test: 273/323 | 100% of the interfaces with no test citation are classified, and the ones that should have a test are filled in |
| Defect-fix regression rate | All 44 entries of the audit series have a criterion (each row of `docs/audit/06` can be looked up) | Keep it at 100% |
| Test-mapping completeness | 7331 Android methods plus 3408 jsr166 methods versus 3295 measured COMO `TEST`s (the 2739 recorded in `migration_status.md` is already behind). 136 test classes match | Produce a separate list for "no corresponding implementation" and for "there is an implementation and no criterion" |
| Weak assertions | 3 files with zero assertions, 2 DISABLED, 21 SKIP | Files with zero assertions are cleared, or labeled "smoke". Every SKIP has a reason tag |
| Build matrix | gcc × {-Os, -O0} × {rls, dbg, aubsan, tsan} | Add one round each of {-O2, -O3} and clang x64 |

---

## 10. Items awaiting confirmation (settle these first when phase 2 starts)

| ID | Item | Current state | Next step |
|---|---|---|---|
| A1 | The second hypothesis of the monitor UAF (this thread's own NativeThread is released) | Neither proved nor ruled out | If the same stack is met again, distinguish it with a "generation number + this thread's registration table" probe |
| A2 | Making `CMetaMethod::mHotCode` atomic was rolled back, for a reason that is not clear | It is currently an ordinary `Integer` (a data race in form) | First reproduce one TSan control, then decide whether to redo it |
| A3 | The CFSO expiry mechanism: "the parts are there, and nobody calls them" | `SetExpires`/`SetLastModifiedInfo` have no call site | Treat it as a design question. Do not change the functions on their own |
| B13 | `[out] T*` is recorded as OUT, and 4 `Format` methods are unreachable by reflection | Pinned, and not fixed | Do it together with the contract audit (§8.3) |
| B14 | A non-COMO thread calling onto a monitor object SEGVs | Refused at the contract layer. The implementation was not changed | Keep it only in the documents and the criteria. Do not touch the implementation |
| B59 | A probabilistic UAF in CHM | The ledger probe is in the tree (ASan-only). A short window of 5 rounds is all green | Item 3 of §8.5: a statistic of 120 s × 6 rounds |
| B288 | An `Array` handle cannot be read and written across threads | Recorded as a contract gap. The DISABLED case corrupts the heap | Do the detection in the "separate process" form. Do not change `Array` |

---

## 11. The seven questions this phase can answer (the rest are left to phase 2)

1. **Which real defects still exist?** 6 definite defects are registered and not closed (B13, B14, B288, B59, plus A1/A2, two Unconfirmed hypotheses). This baseline regression has 0 failures, which says the defects "the existing criteria can see" have been cleared.
2. **Which modules have the highest risk?** `util/concurrent`, `io` (streams/channels/NIO), and runtime object lifetime (§7).
3. **Where are the blind spots of the test system?** Differential: 50 directories have no Java control, and 57 tables cannot be re-derived. Contract: 50 interfaces / 28
   coclasses have never been cited by a test, and contract blocks are at 6.5%. Tools: no coverage data, no coverage-guided fuzz, no clang/-O2 matrix,
   and the aubsan/tsan trees are not standing. Fault injection has only the two paths of loading and metadata.
4. **Which problems come from the Java→C++ port?** "Java semantics were not carried over in full" among the six families (exception types, the rules for null, hashes,
   character sets) and "the 32-bit/UTF-8 difference of String/Char". This class can be pinned only line by line, with a differential table.
5. **Which come from the COMO Runtime and the component model?** The metadata semantics of `[out] T*` (B13), a foreign thread cannot enter a monitor (B14),
   the two legs of an `Array` handle (B288), and cdlc's generated artifacts being out of step with `.cdl` (B241/B270). These are the model layer.
   They cannot be solved by "changing it to match Java". They have to be designed at the contract layer.
6. **Can the existing test system find a typical error?** For the three families "the answer is dropped", "what should be refused is not refused", and "the bounds are computed wrong": yes,
   and history has shown it more than once (necessarily red before the fix). For "a two-step read under concurrency", "optimization-sensitive UB", and "the allocation-failure path": **no**.
   That is the focus of phase 2.
7. **Which quality improvement is most worth the investment next?** In the order of §8: fill in the differential first (the lowest cost, the most certain output),
   and at the same time bring the aubsan tree up to covering 80 binaries (memory is the highest risk, and the tool is ready), and only then fuzz / mutation / the compiler matrix.

---

## 12. Phase-1 conclusions

- The existing system **is far stronger than the layer "there are tests"**: the criterion discipline (necessarily red before the fix, mutation verification, attribution of equivalent mutants),
  the ground-truth tables, the contract scan, soak, and stress are all already a system, and there is a reproducible full-suite baseline (263 / 4151 / 0 failed).
- The real gap is not "the number of cases". It is **four kinds of verification capability**: a substitute criterion for modules that cannot be differenced, a standing toolchain for memory and concurrency,
  mutation and fuzz that can be re-run, and a compiler/optimization-level matrix.
- So phase 2 proceeds through the ten items of §8. Each item first does its "first-batch actions" and is recorded on its own. It is not spread out, and the implementation is not rewritten.

---

## 13. Phase-2 progress (written down as the work is done)

This section records what was actually done after phase 1, and what came of it. The details of each work item are in its own report.

### 13.1 The memory-safety work item (priority 2) — one closed loop is done

Product: `docs/Libcore_Memory_Safety_Report.md`.

- The aubsan tree was filled out to **268 / 268** binaries. The whole suite (excluding two probes that time out under ASan) finished at
  **261 binaries / 259 passed / 0 failed / 4155 cases**, with **57 sanitizer reports** in total before the fix;
- all six defects are reproducible before the change and have a criterion after: B313 (the FDBigInteger left shift), B314 (calendar multiplication),
  **B315 (a direct buffer answers success but has no memory, high)**, B316 (`replace(null)` deletes the range),
  **B317 (an unaligned read of metadata, 40 reports)**, B318 (wraparound arithmetic at seven sites plus fdlibm plus two test sites);
- the release full suite re-run: **263 binaries / 261 passed / 0 failed / 2 skipped / 4157 cases**
  ( +6 over the baseline: three memory criteria, two charset criteria, and one criterion that mutation testing produced);
- the full aubsan suite (excluding two probes that time out under ASan): **261 binaries / 259 passed / 0 failed /
  2 skipped / 4159 cases / 0 sanitizer reports**.

### 13.2 Fuzz amplification (the first batch of priority 4) — done, and no defect was found

A seed sweep through the fixed-seed entries the repository already has (`/home/xilong/hd8t/tmp/seedsweep.sh`):

| Entry | Seed count | Result |
|---|---:|---|
| `DATAVIEW_SEED` (testDataView) | 3000 | 0 failures |
| `REGEX_SEED` (testBugHuntParse) | 500 | 0 failures |
| `DATE_PATTERN_SEED` | 500 | 0 failures |
| `DECIMAL_PATTERN_SEED` | 500 | 0 failures |
| `CHOICE_PATTERN_SEED` | 500 | 0 failures |
| `URI_SEED` | 500 | 0 failures |
| `METAFUZZ_SEED` (testBugHuntReflect) | 200 | 0 failures |

About **3400 seed runs in total, 0 crashes / hangs / assertion failures**. This says the input space of these entries
has already been swept fairly clean. The next batch should switch to "a new entry" rather than keep adding seeds (the three items of §8.4).

### 13.3 Confirmed along the way (not defects; recorded so the work is not redone)

- A whole-library scan of 55 groups of "an optional out-parameter is written unconditionally": **0 sites** (after B279 this family is clean);
- 85 empty function bodies / answering only NOERROR: all benign (constructors, the Close/Flush no-op, the BlockGuard pass-through,
  CheckAccess, TraceInstructions, PushbackInputStream::Mark, Member::SetAccessible);
- `Memory::Poke*Array` has no window check, but every caller does `CheckBounds` first, and it is not a COMO interface;
- 12 leftovers of "a comma-taken answer". Each failure path was followed and is unreachable (recorded; no change is made that would have no criterion).

### 13.4 Next step

Continue in the order of §8: the API contract audit (priority 3) → filling in the differential (priority 1, picking, among the 50 directories with no control,
the ones with many methods and few cases) → the concurrency work item (priority 5, additionally building the TSan tree plus a long window for B59) → mutation and the compiler matrix.

### 13.5 The API contract audit (priority 3, first batch) — the static side is done

Product: `docs/Libcore_API_Contract_Audit.md`. The conclusion of all three scans is **zero defects**:

| Scan | Scale | Conclusion |
|---|---|---|
| An optional out-parameter (CDL `= nullptr`) is written unconditionally | 55 groups of (method, parameter) × implementations across the library | 0 sites (after B279 this family is clean) |
| A `return NOERROR` exit that never writes the out-parameter | Methods across the library | 0 sites (30 candidates were looked at one by one; all are failure paths) |
| An empty function body / answering only NOERROR | 85 sites | All benign (six classes; see §4 of the memory report) |

It also gives a lower bound on testable coverage: interfaces cited by a test, 273/323 (85%); coclasses, 180/208 (87%).
The 50 interfaces never cited fall into three classes (16 OS structs, 9 ICU/native internals, 8 pass-through drafts).
**There is no interface that "should be a user-facing surface and is completely untested".** Contract-block coverage of 218/3366 (6.5%) is documentation debt.

### 13.6 The concurrency work item (priority 5, first batch) — it has been run

Product: `docs/Libcore_Concurrency_Test_Report.md`.

The aubsan tree, 16 threads, **6 seeds × 120 seconds**: all rc=0, `lost from maps` 0, sanitizer reports 0.
B59 (the probabilistic UAF of CHM) **was not reproduced**, and the status is still not closed — the report states that "declaring it dead needs a statistical window of 20 seeds × 120 s",
and this round is not taken as evidence of a fix.

### 13.7 Mutation testing (priority 7, first batch) — the driver is checked in, and two criterion gaps were caught

Product: `docs/Libcore_Mutation_Test_Report.md`, `test/libcore/probes/python/mutate.py`,
`test/libcore/probes/python/mut60_collections.py`.

12 mutants on `Collections.cpp`. The first time, **9/12**. Of the three green groups, two are **criterion gaps**:
`Fill(nullptr, …)` has never been asked, and "Fill does not hand back the list's own refusal" has never been asked either —
after one case was added (`testCollections` 107 → 108) the two groups turned red, **11/12**. The remaining
`binary-search-midpoint-up` is an equivalent mutant (rounding up and rounding down both converge to the same index).

### 13.8 The compiler and optimization-level matrix (priority 8, first batch) — one real UB was caught

Product: `docs/Libcore_Compiler_Matrix_Report.md`, and three new build targets
`como_linux_x64_o2` / `como_linux_x64_o3` / `como_linux_x64_clang`.

One configuration defect was fixed first, **B319**: the shipping build's `flags.make` used to be `-Os -O3 -DNDEBUG`.
gcc takes the last one, so "the -Os shipping build" has always been -O3 (a minimal example proves that the assembly of `-Os -O3` and of `-O3`
is identical byte by byte). Changed so the optimization level is written in only one place. rls defaults to -O3 (that is, the level it effectively had),
and `CMAKE_*_FLAGS_RELEASE` keeps only -DNDEBUG. After the change, the full-suite result is identical to before the change.

The matrix (each one ran the full suite):

| Build | Result |
|---|---|
| gcc -O3 (rls, after the correction) | 263 / 261 passed / 0 failed / 2 skipped / 4157 cases |
| gcc -O2 (new) | 263 / 261 / 0 / 2 / 4157 |
| clang 14 -O3 (new) | 263 / 261 / 0 / 2 / 4157 |
| gcc -O0 + ASan/UBSan | 261 / 259 / 0 / 2 / 4159, 0 reports |

The behavior of the three is completely consistent, but clang caught **B320** at compile time: six sites of
`Logger::E(tag, "... %s", someString)` hand a `como::String` to a variadic function —
this is undefined behavior in C++ (clang refuses it outright and inserts a runtime abort), while gcc only warns,
and at run time reads the bytes at that address as a string, **and what it prints is garbage**. So these six error logs have always been broken.
After the change to `.string()`, the full suites of the two trees are identical.

Adding `__attribute__((format))` to Logger was tried: it reported 904 `-Wformat` diagnostics at once (most are
`%d` against `TypeKind` and `%ld` against `Long`). The volume is too large. It is recorded as the entry point of the next batch, and this round did not keep it.

### 13.9 Fault injection (priority 6, first batch) — three kinds of fault, and no defect

Product: `docs/Libcore_Fault_Injection_Report.md`.

Using three means, `/dev/full` (every write is ENOSPC), a directory or a file that may not be read, and `RLIMIT_NOFILE=32`,
five things were asked: the answer of a write to a device that will refuse, the answer of a buffered-stream flush, the answer of opening a directory, the answer of opening a file that may not be read,
and the answer of an open when fds are exhausted. **All five are correct** (all answer failure, and none hands back "a stream with nothing behind it").
Five criteria are checked in (`testFileInputStream` 12→15, `testFileOutputStream` 15→16,
`testBufferedOutputStream` 16→17).

Not done: allocation failure (needs an `LD_PRELOAD` failer or a subprocess harness), an RPC peer dying halfway, 
a partial write (a tmpfs quota), and thread-creation failure.

### 13.10 Filling in the differential (the first batch of priority 1) — 196 lines of ground truth, and not one line differed

Product: `docs/Libcore_Differential_Test_Report.md`, and the probe `probes/io/coder/CoderDiff.java`.

Seven charsets × 28 awkward byte sequences (overlong encodings, truncated sequences, surrogate halves, a BOM, four-byte GB18030, …).
The result kind of a step-by-step decode and the characters written were asked, 196 lines in total: **both columns are identical to the desktop JDK, line by line, and there is no defect**.

One place that "looks like a defect and is not": position differs on 113 lines (the desktop JDK stops at the start of the bad sequence,
and COMO/Android stops at the end). I changed it once to match the desktop JDK, and it was immediately stopped by the existing
`AMalformedByteIsBehindThePositionThatIsAnswered` (B292). Checked against
`Android80/libcore/luni/.../CharsetDecoderICU.java`, and Android does stop at the end
(`setPosition(in)` is inside finally). **Reverted, and this discipline is written into the report**:
for a class whose implementation Android replaced, the ground truth must be taken from the Android source.

### 13.11 The defect-pattern knowledge base (priority 9, first batch) — sweeping with it found a family of 42 sites

Product: `docs/Libcore_Bug_Knowledge_Base.md` — B1–B322 are summarized into six families, and each family is given
"symptom → code shape → search command → criterion shape → known examples".

The first time it was run:

| Family | Search result |
|---|---|
| 1, the answer is dropped | 45 candidates, of which **42 are uninitialized locals** (B322), all initialized |
| 3, windows and bounds | the overflowing form `offset + length > ...` has **0 sites** (already clean after B280) |
| 6, generated artifacts and the build | two `-O` flags coexist in `flags.make` (B319) |

The nature of B322 is the same as B317: it can be shown that "on this path the callee really does not write the out-parameter". What was fixed is the UB of reading something uninitialized,
but **there is no observable behavioral criterion** (the full suite of 4163 cases is identical to before the change). Recorded as it is, in the entry.

### 13.12 The reflection-driven prototype (priority 10, first version)

Product: `docs/Libcore_Reflection_Driven_Prototype.md`, and `test/bug_hunting/reflectdriven`.

No class name is written, and no argument is written: starting from the metadata, it walks **208 coclasses and 292 interfaces**,
uses `IMetaCoclass::CreateObject` to construct 292 objects, and asks the five questions every object owes
(it has an object face, it admits the iid that was asked, the hash is stable, it equals itself, and ToString can be answered).

Result: **all five questions passed**. All 240 refusals are "the constructor needs arguments". 0 objects lack an object face.
One metadata observation is recorded: `IClassLoader` has a name and no id in this component's metadata
(an interface declared by another component; the IID itself is usable).

What the second version should connect to is not "starting another suite". It is the half that `test/bug_hunting/libcoreargs` already has,
"build arguments from the metadata": asking the five questions once before the call and once after catches "the call broke the object".

### 13.13 Three later batches (P0 and P2)

- **The first item of P0**: after every random call, `libcoreargs` asks three more questions inside the same subprocess
  (the object face / a stable hash / equals itself). **0 FAULT lines across every candidate call of 1917 methods**.
  The criterion itself was checked by "changing it to fail unconditionally" (FAULT lines printed immediately);
- **the second batch of P2**: ConcurrentHashMap, 11 groups, 8 red and 3 equivalent;
- **the third batch of P2**: CharsetDecoder, 8 groups, 5 red → 6 red after seven lines of "empty input / truncated sequence" ground truth were added;
- the three mutation batches total 31 groups: 25 red, 5 equivalent, and 1 remaining gap that has been located.

### 13.14 Fault injection (priority 6, first batch) — allocation failure

Product: `docs/Libcore_Fault_Injection_Report.md` §5. An `LD_PRELOAD` failer returns
NULL on the Nth allocation. 6 binaries × 5 failure points: an early failure → **SIGFPE** (the class loader uses 0 as a divisor; the stack is in `comort.so`,
`LoadComponent` → `CoAcquireClassFactory`), a middle failure → **abort** (`std::bad_alloc` with nobody to catch it),
a late failure → the case is red.

Two conclusions that can be quantified:

- **191 sites** in the tree of "check for null after `new` and return `E_OUT_OF_MEMORY_ERROR`" are **dead code** (`new` throws and does not
  return null). `E_OUT_OF_MEMORY_ERROR` appears **498 times** in `libcore/src`;
- under OOM, no path can cleanly answer an error code — to make OOM testable, the direction has to be settled first
  (`new (std::nothrow)` / a `catch (bad_alloc)` at the boundary / accept abort and delete the dead checks).

### 13.15 The differential and fault injection continue (B326–B328)

| ID | One line | Criterion | Status |
|---|---|---|---|
| **B328** | When the runtime `HashMap` is constructed, a failed allocation of the bucket array sets `mBucketSize` to 0, and `Get/ContainsKey/Remove/Put` still compute `hash % mBucketSize` at four sites → **division by zero (SIGFPE)**. The actual trigger is the `mComponents.Get` at the start of `CBootClassLoader::LoadComponent` | Injection control: before the fix, `FAIL_AT=10` is SIGFPE on all five binaries; after the fix, all pass (35/108/59/51/8 cases) | Fixed |
| **B327** | `Thread::Start` drops the answer of `NativeCreate`. Thread creation fails and it still answers NOERROR, and the place that then uses it **segmentation-faults** | A new `testThreadCli` case: press `RLIMIT_NPROC` down to the current thread count, and assert the answer is `E_OUT_OF_MEMORY_ERROR`. SIGSEGV before the fix | Fixed |
| **B326** | Three places where `IStdString`'s `substring` clamp/swap, `replaceAll('')` inserting character by character, and `padStart/padEnd('')` returning unchanged disagree with the JS semantics the CDL declares | 29 questions agree with node (already in cases). The three mismatches were not written into cases | **Unconfirmed** |

The same batch has two further pieces of evidence: all 29 questions of `IStdString` against node agree; the OOM direction is settled as "accept abort"
(under `-fno-exceptions`, `catch` is not feasible; of 1031 `new`s only 271 check for null; `SharedBuffer`/`Array`
already do the recoverable path correctly). See §5.6 of the fault-injection report.

### 13.16 The numbers, summed up (as of B328)

| Item | Value |
|---|---|
| Release full suite | 264 binaries / 262 passed / 0 failed / 2 skipped / **4175 cases** |
| Full aubsan suite (re-run after B327/B328) | 262 binaries / 260 passed / 0 failed / 2 skipped / **4178 cases / 0 sanitizer reports** |
| Defects newly found in phase 2 | 14 entries, B313–B328 (of which B326 is Unconfirmed, and B321 was tried and reverted) |
| Differential batches | 5 batches (Charset 196 lines, FileChannel 15 questions, Scanner 23 questions, SocketChannel 20 questions, IStdString 29 questions) |
| Mutation batches | 4 batches, 40 groups (33 red, 7 equivalent) |
| LSan sweep | 20 binaries, and the only real leak is B323 |
| Fault injection | Allocation failure, 6 binaries × 5 points; two system conclusions plus B328 |

### 13.17 What has not been done yet (in the order of §8)

Filling in the differential (the remainder of priority 1: the 50 directories with no Java control), fault injection (priority 6: allocation failure,
fd exhaustion, a full disk, the RPC peer dying), the defect-pattern knowledge base (priority 9), and the reflection-driven prototype (priority 10).

Done, and able to go further: mutation testing (today there are only the 12 groups of Collections; the next batch is 20 groups each of concurrent containers and of io),
and the compiler matrix (`-O2/-O3/clang` have each been run once, and `-Os`, ThinLTO, and UB checks of clang beyond
`-Wnon-pod-varargs` can still be added).

---

## 14. The phase-2 defect ledger (B313–B322)

| ID | Module | One line | Criterion (would it have been red before the change) | Severity |
|---|---|---|---|---|
| **B315** | `io/DirectByteBuffer` | `AllocateDirect(INT_MAX)` answers NOERROR and hands back a buffer of capacity 2 GiB with no memory behind it | A new testDirectByteBuffer case: `NOERROR` plus non-null before the change, `E_OUT_OF_MEMORY_ERROR` after | **high** |
| B316 | `core/AbstractStringBuilder` | `replace(1,3,null)` answers NOERROR, hands nullptr to memcpy, and turns `"abcdef"` into `"adef"` | A new testStringBuilder case: `"adef"` before the change; NPE after, and the text does not move | medium |
| B313 | `misc/FDBigInteger` | `pow5 << 23` overflows a signed left shift | A UBSan report (present before the change, absent after) | medium |
| B314 | `util/calendar/AbstractCalendar` | `days * 86400000` overflows on Long (including a calendar at `Long.MAX`) | A new testGregorianCalendar case plus UBSan | medium |
| B317 | `runtime/metadata` | Modified metadata points at an unaligned place, and reading it as a struct is UB | testBugHuntMetaData, 40 reports → 0 | medium |
| B318 | Wraparound arithmetic at seven sites plus fdlibm plus two test sites | Java's wraparound was written as C++ signed arithmetic | 12 UBSan reports → 0; the value level is guarded by the existing ground-truth tables | medium |
| B319 | The build | `-Os` and `-O3` are both given, gcc takes the latter, and a build that claims `-Os` has always been `-O3` | A minimal example: the assembly of the two spellings is identical byte by byte; after the change, flags have only one `-O` | medium |
| B320 | Six log sites | A `String` is handed to a variadic function: garbage under gcc, and it does not compile under clang | A full clang build, 6 errors → 0; a minimal reproduction of the garbage | medium |
| B321 | (not adopted) | The intent was to change the category of "a truncated input" to unmappable. Measured, it differs from Java | 196 lines of ground truth: 5 lines differed after the change → reverted | — |
| **B322** | 27 files, 42 sites | An uninitialized local plus a comma-taken answer. When the callee refuses, uninitialized memory is read | No behavioral criterion (stated as it is). There is code-level evidence (`CreateFileExclusively0` returns before writing `*succeeded`) | medium |

Four further **observations** (not defects; already recorded):

| Observation | Fact |
|---|---|
| The width of `Char` | COMO's `Char` is a 32-bit code point: a surrogate pair fits in a one-slot buffer, and Java needs two. A surrogate-pair case cannot use the capacity of Java's `CharBuffer` as the measure |
| The metadata of `IClassLoader` | This component's metadata has a name and no id (an interface declared by another component). The `IID` itself is usable |
| The termination semantics of the SDK encoder | A truncated input answers `Malformed` on the SDK, and Android answers "it counts as finished here". This library follows Android, and the differential table is generated from Android |
| TSan's reports | 1620 reports across 16 binaries. The great majority are runtime reference counts / the thread table / monitors. Both sides of the SQ site are under the same lock, and the minimal reproduction has zero reports |

**The six historical entries that were not fixed** are still B13, B14, B288, B59, A1, and A2 (the reason for each is in `known-issues`).
