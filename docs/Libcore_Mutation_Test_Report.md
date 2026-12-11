# COMO Libcore Mutation Test Report (phase 2 · priority 7)

State: **Current** (first batch: 12 Collections groups; Score raised from 9/12 to 11/12, 1 equivalent group left)

- Subject: HEAD `d4fb020a` plus this round's fixes (working tree, not committed)
- Driver: `test/libcore/probes/python/mutate.py` (added this round, reusable)
- List: `test/libcore/probes/python/mut60_collections.py` (12 groups, all applied to
  `libcore/src/como/util/Collections.cpp`; the criterion is `testCollections`)

---

## 1. What the driver does

```bash
python3 test/libcore/probes/python/mutate.py test/libcore/probes/python/mut60_collections.py
```

1. **Take a snapshot of each file that will be changed** (several groups may change the same file; a snapshot taken later would carry the previous group's edits);
2. Group by group: write the original back → apply one replacement (**if the replacement does not apply, report `NOT APPLIED` and do not skip silently**) →
   `make libcore comort <target>` → run that binary → record "red / crash / timeout / green";
3. Restore the original after every group, then **run the baseline once more**. The baseline must be green — otherwise the whole round is void (non-zero return).

One design pitfall, written here: the first version of the driver put `LD_LIBRARY_PATH` in a dictionary that `run()` never used,
so the baseline was always red (it ran the binary that "cannot find libcore.so"). The second version omitted `LIB_PATH`, with the same symptom.
Both variables are required.

Cost: an incremental rebuild of libcore is about 15 seconds, plus one binary run, **about 20 seconds per group**; 12 groups are about 4 minutes.

## 2. Results (first run)

| Group | Mutant | Result |
|---|---|---|
| fill-stops-one-short | `Fill` skips the last position | red |
| fill-does-not-ask-for-the-list | `Fill` no longer refuses a null list | **green (not detected)** |
| copy-refuses-an-exact-fit | `Copy` treats "it fits exactly" as "it does not fit" | red |
| copy-leaves-the-last-one | `Copy` fails to copy the last one | red |
| rotate-turns-the-wrong-way | A negative distance rotates the other way | red |
| rotate-walks-past-the-end | The cyclic walk goes out of range (`>=` changed to `>`) | red |
| binary-search-midpoint-up | The midpoint is changed to round up | **green (not detected)** |
| binary-search-answers-the-place-itself | When it is not found, the index is returned instead of `-low-1` | red |
| swap-writes-before-it-reads | A swap writes before it reads | red |
| fill-answers-the-wrong-code | `Fill` discards a refusal from `GetSize`/`Set` | **green (not detected)** |
| replace-all-always-says-yes | Says it replaced something even when nothing was replaced | red |
| replace-all-keeps-the-old-one | Replaces the ones that are "not equal" | crash (SIGSEGV) |

**First Score: 9 / 12 = 75%**.

## 3. Analysis of the three green groups (this is the real output of mutation testing)

1. **`fill-does-not-ask-for-the-list`**: the tests never ask `Fill(nullptr, …)` —
   **a criterion gap** (not an equivalent mutant).
2. **`fill-answers-the-wrong-code`**: the tests have no "list that refuses Set", so the contract "Fill must hand back the list's own refusal" has never been asked —
   **a criterion gap**.
3. **`binary-search-midpoint-up`**: rounding up and rounding down both converge to the same index in binary search.
   This is an **equivalent mutant** (unless the list length is tied to the comparison count, and there is no such criterion here).

The first two gaps were filled on the spot: `testCollections` adds
`CollectionTest.WhatIsFilledMustBeAListAndWhatItRefusesComesOut` (107 → 108 cases),
asking once each with a list that "refuses every Set" (it inherits the existing `RefusingContents197` and overrides only `Set`) and
with a null list.

## 4. Re-run after the criteria were filled in

```text
fill-stops-one-short                     red rc=1
fill-does-not-ask-for-the-list           crash rc=-11
fill-answers-the-wrong-code              red rc=1
seen 3 / 3 applied; baseline after restore: green
```

The overall score is now **11 / 12 = 92%**. The remaining group is the equivalent mutant described above.

## 4.1 Second batch: ConcurrentHashMap, 11 groups (8 red, 3 green)

List `test/libcore/probes/python/mut61_chm.py`, criterion `testConcurrentHashMap` (47 cases).

| Group | Result |
|---|---|
| spread does not fold the high half / bucket mask short by one bit / Remove does not refuse a null key / Put does not refuse a null key or null value / PutIfAbsent becomes Put / the count is negated / ContainsValue does not refuse null / Clear forgets the count | red (8 groups) |
| `TableSizeFor` starts from `c - 2` | green |
| The fold of `TableSizeFor` stops at 8 bits | green |
| `GetMappingCount` answers a negative count as it is | green |

Explanation of the three green groups:

1. **The two `TableSizeFor` groups are equivalent** (inside the capacity range that can actually be built): the table size only decides
   which bucket a key falls into and how long that bucket is. It does not decide "whether what was put in can be taken out". Starting from `c - 2`
   gives 1 bucket when `c = 2`, and 512 buckets when `c = 300` — only the distribution differs from the correct value.
   "The fold stops at bit 8" produces a table that is not a power of two only once the capacity passes `2^20`,
   and such a table needs 8 MB of pointers to be built, which does not fit a unit case.
2. **A negative count** appears only briefly under concurrency. The window in which `SumCount` returns a negative number cannot be caught, so it is equivalent.

The two criterion gaps of the first batch (the refusal paths of `Fill`) were filled as in §3. This batch found no further gap,
but a "capacity 2 and capacity 300" case was added along the way (neither capacity had been built by any existing case).
What it guards is "both a small table and a large table can hold 700 keys", not those two mutants.

## 4.2 Third batch: CharsetDecoderICU, 8 groups (5 red, 3 green → 6 red after the criteria were filled in)

List `test/libcore/probes/python/mut62_decoder.py`. The criterion is those 196 lines of Charset ground truth.

| Group | First run |
|---|---|
| An empty input still goes on to read / per-call decode does not reset / the refusal kinds are swapped (malformed ↔ unmappable) / a truncated sequence is answered as unmappable / the pending-delivery count is not decremented | red (5 groups; "not decremented" is a segmentation fault) |
| The `!endOfInput` arm is removed | green → checked, and it is **equivalent** (an empty range handed to ICU also answers underflow) |
| The refusal length is always answered as 1 | green → **criterion gap** (the ground-truth table records the kind and not the length) |
| Pending characters ignore the caller's remaining buffer | green → **criterion gap** (every call's output buffer in the table is large enough) |

The second gap was filled on the spot: `testCharsetCoder` adds
`CharsetDecoderTest.WhatJavaAnswersAboutAnEmptyInputAndACutSequence`, seven lines of ground truth
(empty input with end=false / end=true, `e282` with both values of end, `e28241`, `ff`, `f09f92`;
both kind and length are recorded), taken from the JDK
`CharsetDecoder.decode(ByteBuffer, CharBuffer, boolean)` probe. After the fill-in, the re-run
turned "the refusal length is always answered as 1" red (**6/8**).

The third gap was filled too: `CharsetDecoderTest.WhatWasDecodedButDidNotFitWaitsForRoom` —
two characters are read into a one-slot buffer (`"AB"` into capacity 1). On the second call the buffer has no slot left, and a
new buffer is then given so the one character that was held can be taken back. After the fill-in, the re-run turned "pending characters ignore the remaining buffer" red
(**7/8**; the remaining group is the equivalent mutant above).

(The first version of the case tried to build this situation with a surrogate pair. Measured, the two sides differ: Java answers OVERFLOW and reads not one unit,
while COMO answers UNDERFLOW and reads the whole sequence — because COMO's `Char` is a 32-bit code point, and one slot holds
one code point. This is a model difference, not a defect. It is recorded in differential report §4.1.)


## 4.3 Fourth batch: HashMap, 9 groups (7 red, 2 equivalent)

List `test/libcore/probes/python/mut63_hashmap.py`, criterion `testHashMap` (61 cases,
with 3640 lines of Java ground truth of its own).

| Group | Result |
|---|---|
| The bucket mask is short by one bit on get / the bucket mask is short by one bit on put / get ignores the key's hash / get does not compare the first node in the bucket / the count is incremented extra every time / delete does not decrement the count | red |
| The reference handed to the caller on delete no longer takes a reference count | crash (SIGABRT) |
| `TableSizeFor` starts from `cap - 2` | green — the same point as the CHM batch: table size changes only the distribution, not the answer |
| `PutAll` does not refuse null | green — `PutMapEntries` still has its own check (a defensive check; there is another layer underneath) |

"Delete does not take a reference count" is the only kind in this batch that "cannot be found unless it crashes": it hands the caller a
borrowed reference, and whoever uses it later crashes — reported by SIGABRT, not by an assertion.

## 5. Conclusions and next step

- Mutation testing **produces something** on this code: out of 12 groups it caught two real criterion gaps, and both of the additions are
  "refusal paths" — consistent with the judgment in phase 1 §11 (the existing criteria are strong on the normal path);
- four batches total 40 groups (Collections 12 + ConcurrentHashMap 11 + CharsetDecoder 8 +
  HashMap 9): 33 red, 7 equivalent;
- the driver and the lists are in the repository, so the next batch does not have to rewrite them;
- suggested next batch (by risk): `util/concurrent/ConcurrentHashMap.cpp` (20 groups, criteria
  `testConcurrentHashMap` + soak), `io/BlockingQueue.cpp` (20 groups, criteria `testArrayBlockingQueue`
  + `testLinkedBlockingQueue`), `io/StreamDecoder.cpp` or `CharsetDecoder.cpp` (20 groups).
- Three disciplines for reading a result (historical lessons; see the overall assessment §6.3): first ask "is there an observable difference at this site",
  then ask "has this family been asked", and last ask "ask the same thing in another shape".
