# COMO Libcore Quality Improvement Plan (end of phase 2 → phases 3 and 4)

State: **Draft** (first version after one batch of each of the ten phase-2 work items; updated as phase-3 results come in)

- Basis: `docs/Libcore_Deep_Quality_Assessment.md` (current state and gaps), and the six special reports
- Principle: do only what "can be verified with the means we already have"; every item states its criterion and its cost

---

## 1. Already stable (no further investment needed)

| Item | Evidence |
|---|---|
| Full-suite regression | release 264 binaries / 262 passed / 0 failed / 2 skipped / 4165 cases; aubsan 261 / 259 / 0, 0 reports |
| Optimization level and compiler | gcc -O2 / gcc -O3 / clang -O3 are identical item by item (4157 cases); the dead `-Os` flag is fixed (B319) |
| Object-face consistency | 208 coclasses × 292 interfaces all passed (reflection-driven prototype) |
| Mechanical side of the contract | 0 optional out-parameters written unconditionally, 0 success paths that do not write the out-parameter, all 85 empty function bodies benign |
| io refusal paths | all five criteria for write failure / open failure / fd exhaustion passed |
| Semantic side of concurrency | aubsan 6 seeds × 120 s + 8 seeds × 150 s, `lost from maps` 0, reports 0 |

## 2. What to do next (ordered by the probability of finding a real defect)

### P0: Make "random calls from the metadata" a regular weapon

**Why**: both real defects this round (B315 direct buffer, B316 `replace(null)`) were
handed over by the random-call path `test/bug_hunting/libcoreargs`, and among the six special reports it is the least conspicuous.
It can already "build arguments from the metadata and call". Three things are missing:

1. **Ask the five object-face questions once before the call and once after** (today they are asked only once, after the object is constructed) —
   this catches "the call broke the object";
2. **Reference-count balance**: use `IObject::SetObjectObserver` to judge "the object really died after Release",
   and make a missed Release observable;
3. **A louder seed**: today a fixed seed runs once and a failure only prints. The failing triple
   (coclass + method + arguments) should be written to disk, with support for "run only this one".

**Cost**: one to two days. **Criterion**: the same code must produce the same conclusion before and after the change.

### P1: Fill in differential coverage for the remaining 50 directories

**Why**: the historical defects in `io` and `util` are all "one site fixed, the rest of the family missed". Only a ground-truth table can pin a whole family.
**Which ones first** (by risk):

1. `io/socketchannel` + `io/channels` (47 cases, no control; a high-incidence area for windows and bounds);
2. `libcore/io` (61 cases, `Memory`/`Os`/`IoBridge`, comparable against `/proc` and errno);
3. `util/dataview` (49 cases, ECMAScript semantics; against Java's `ByteBuffer`, compare only numeric conversion).

**Discipline** (this round's lesson): for a class whose implementation Android replaced (`java.nio.charset`, the
ICU backend of `DecimalFormat`), **the Android source must be the ground truth**. Do not take the desktop JDK.

### P2: Spread mutation testing to three high-risk modules

Today there are only the 12 groups of `Collections.cpp` (the driver is in the repository). Next batch:

- `util/concurrent/ConcurrentHashMap.cpp`, 20 groups (criteria: `testConcurrentHashMap` + soak);
- `io/BlockingQueue.cpp`, 20 groups (criteria: `testArrayBlockingQueue` + `testLinkedBlockingQueue`);
- `io/charset/CharsetDecoderICU.cpp`, 20 groups (criterion: the 196 lines of ground truth in `testCharsetCoder`).

**Criterion**: each group's result falls into one of "turned red / segmentation fault / timeout / equivalent", and an equivalent mutant must say why.
**Cost**: about 20 seconds per group, about 25 minutes for 60 groups (including rebuilds).

### P3: Two hard paths of fault injection

1. **Allocation failure**: an `LD_PRELOAD` failer plus a subprocess harness, checking ten public entries that "do allocate"
   for "returns OOM, object state unchanged, no leak";
2. **RPC peer dies mid-call**: kill the service while a call is in progress, and judge "error code + object reclaimable + no crash".

Both need a "launch a subprocess" harness. They do not fit inside the existing gtest binaries.

### P4: The deep end of the concurrency work

- **TSan gate**: rebuild about 30 binaries under `util/concurrent` + `rpc`, first turn the existing races into a suppression list,
  then require "0 new races";
- **Scheduling perturbation**: add "staggered arrival" cases for `SynchronousQueue`/`LinkedTransferQueue`/`Exchanger`
  (the semantics of these three classes are "who comes to meet"; simultaneous arrival cannot measure it);
- **B59**: draw a conclusion from a statistical window of 20 seeds × 120 s. If it is still zero reports, write "not reproducible inside that window",
  not "fixed".

### P5: Four contract gaps at the model layer (they have to change together with the design; not scheduled for this phase)

| ID | Gap | What has to move |
|---|---|---|
| B13 | `[out] T*` in CDL is recorded as OUT, and 4 `Format` methods are unreachable by reflection | the OUT semantics of the metadata, or those 4 signatures |
| B288 | The `Array<T>` handle is two legs and cannot be read and written across threads | the representation of the handle |
| — | `HasNext()` and the like answer Boolean and have no ECode channel | the interface surface |
| — | Static helpers such as `Object::ToString(IInterface*)` carry no ECode | call sites across the tree |

## 3. When quality is "enough"

Not "the tests are all green", but these four holding at the same time:

1. Every batch of changes can answer "would it have been red before the change" (all 6 defects this round have a before-fix control);
2. The random entries (`libcoreargs`, fuzz seeds, soak) report nothing across a long window;
3. Mutation score of the three high-risk modules is ≥ 90%, and every undetected item can be explained as equivalent;
4. Any one "fix" can point at **which other places in the same family** were not changed.

## 4. What this plan does not do

- Do not add cases that "only run and do not assert" in order to raise a coverage number;
- Do not treat an equivalent mutant as "not enough cases were written";
- Do not claim a defect is fixed without a before-fix control;
- Do not change the Runtime architecture (the reflection-driven prototype only reads metadata).
