# COMO Libcore Full Code Audit Report

Period: 2026-11 (this audit series). Detailed defect records are in `docs/ai/known-issues.md` (B241–B255 and the earlier B226–B240).
Per-batch facts are in the chronicle `docs/libcore/jsr166_tests_migration.md`.

## Review scope and method

- Along three main lines — "a dropped answer / a comma expression swallows an ECode", "a missing argument check", and "a semantic divergence from the Android Java implementation" —
  the following modules were reviewed file by file, plus a differential:
  - The collection family: ArrayList, Vector, AbstractList/AbstractCollection/AbstractMap, HashMap/LinkedHashMap/
    Hashtable/ConcurrentHashMap, TreeMap/TreeSet, PriorityQueue, Collections (including every utility and wrapper),
    Objects, Arrays, StringJoiner, Observable, Timer.
  - The text family: AbstractStringBuilder/StringBuilder, String, Formatter, FieldPosition.
  - regex: Pattern (read in full), Matcher (appendReplacement/appendTail/replaceAll/replaceFirst/Reset/Region/the group-index family).
  - io: PrintWriter/PrintStream (the print(Object) family), the FileInputStream/FileOutputStream constructors,
    RandomAccessFile (entirely clean), ServerSocketChannel::Accept (entirely clean), SequenceInputStream (B262).
- Each candidate defect first takes the Android/desktop JDK ground truth (a javac/java probe), then is located, then fixed.

## Result summary

- Fixes landed: B241 (the cdlc generator), B242–B244 (the swallowed-code family), B245 (CHM equals), B246 (valueOf),
  B247 (FieldPosition), B248 (%s), B251 (a garbage length in StringBuilder corrupts the contents), B252 (replaceAll null),
  B253 (Reverse writes garbage), B254 (element-level equality in replaceAll/indexOfSubList), B255 (Matcher group index out of range + Reset(null)),
  B256 (the Next family of a closed Scanner answers ISE), B257 (Exchanger "one-sided rendezvous"), B259 (the deadline decision order of DelayQueue);
  B262 (three sites in SequenceInputStream: "after the second stream is read it is not closed", "after close the answer should be -1/0", "a zero-length read skips to the next", plus two Close sites that swallow the answer);
  B263 (neither GetHashCode of BigInteger / BigDecimal is Java's number: the multiplier and the limb order, and 31*unscaled+scale);
  B264 (BigInteger::IsProbablePrime answers false for every negative; Java asks the absolute value);
  B265 (Math::Round(Double) uses "add a half and then round"; 0.49999999999999994 is rounded to 1, and Java's shift implementation answers 0);
  two defensive sites (ThreadPoolExecutor::SetCorePoolSize, and a probe that is null and drops the answer).
- Argument-check work item (2026-11-12): B278 (a public header is missing `#include <mutex>`, and a clean checkout does not build), B279 (the three-argument
  `Replace` of CHM writes through an optional out-parameter → a guaranteed segmentation fault), B280 (the two bridge streams of `Channels` and the
  scatter/gather of `CSocketChannel` judge the window with `offset + length`, and after overflow accept an out-of-range window; the same site treats a null array as an empty array).
  Four reusable scanners were added to the method (null check, window criterion, optional out-parameter, inconsistency within a class). Of those, the "optional out-parameter" one
  has only one real hit in the whole tree.
- Reviewed clean (unchanged): Objects (aligned with a full JDK differential), StringJoiner, Observable, RandomAccessFile,
  the io open paths, every utility and wrapper of Collections, the Sort/AsList/CopyOf family of Arrays,
  String, ConcurrentSkipListMap/Set, CopyOnWriteArrayList/Set, SynchronousQueue in full,
  LinkedTransferQueue in full, DrainTo of LinkedBlockingDeque, the ThreadPoolExecutor state machine,
  NIO view scaling (the platform difference that COMO's Char is char32_t).
- Decision: do not fix / model limitation (all recorded): B240 (static Invoke; the do-not-fix decision stands after re-check), B249 (the TieBreakOrder semantic divergence),
  and the family "the return value has no ECode channel", including Objects/FieldPosition::MatchesField/Arrays::BinarySearch0
  (the model-limitation list already recorded as B234, plus the B247/B252 records).
- Confirmed clean after review, and left unchanged: StringJoiner, Observable, RandomAccessFile, the io open paths,
  every utility and wrapper of Collections (35 UOE sites systematically in place), the Sort/AsList/CopyOf family of Arrays,
  Timer (aligned with Java except for one model limitation).

## Quality baseline

- Release full suite: 248 binaries / 246 passed / 0 failed / 8 skipped / **4000 cases** with zero failures (this machine did not enable `RPC_OVER_ZeroMQ_SUPPORT_Enable`, `external/libzmq` was not built, and the 5 cases of `testMonitorDBusCli` are not included; see item 4 of 07).
- aubsan spot checks (the binaries newly touched by each batch): zero reports.
- Generator: the rebuilt cdlc, 397 .cdl files × component + the main component × three modes, 403 invocations in total, zero crashes.

## Added this round: the "publication order" of the JSR166 concurrent containers (2026-11-12)

- The main line switched to a new class of problem brought by C++ managing memory by hand: **the order of the two steps
  "publish an object into a shared location" and "add a reference to it"**. What a Java slot holds is a reference, and the GC counts it from the moment it is stored. A slot in this library is
  a raw pointer plus a hand-maintained reference count. If the order is reversed, "the slot still points at it, and the object has already been released".
- `ConcurrentHashMap::CasTabAt`/`SetTabAt` both used to CAS first and `REFCOUNT_ADD` afterwards.
  That is the real root cause of B276 (the early record thought an `Array` handle was being torn; that half is a different problem and
  was fixed separately). A `backtrace` at `IncStrong` caught the stack `CasTabAt ← PutVal`.
- The four sites of the same family in `ConcurrentLinkedQueue` (`CasItem`/`CasNext`/`CasTail`/`CasHead`)
  were changed together. **There is no criterion** (the newly added concurrent case is 8/8 green on the pre-change code). Recorded as it is.
- New case `PairsPutInAndTakenOutAtOnceFromTheSameBuckets`: before the fix, 8 replicas × 40 rounds
  were non-green 8/8 (7 segmentation faults + 1 assertion); after the fix, 8 replicas × 100 rounds are all green.
- Following the same shape turned up another new problem, B287 (after concurrent put and take, the count disagrees with what is actually there, and a node is unreachable).
  Recorded, not fixed. The reproduction case starts with `DISABLED_`.

## Added this round: B287 — a judgment that was right, but did not go back to where it was

The "re-read the bucket head after taking the lock" in `Transfer` is right (Java does the same). What is wrong is what happens after the failure:
it writes `advance = true`, and the meaning of `advance` in the outer layer is "move to the next bucket".
So "this bucket has not been moved" is read as "this bucket has already been moved". One `--i`, and this bucket is skipped forever.
At publication the old table still holds it, and it is released together with the old table.

The shape of this class of error is worth recording: **one variable expresses both "advance to the next" and "this unit is complete"**.
The path that found it was not reading the code. It was putting "the number of nodes in the table" next to "the count"
(`nodes=21 count=22`), and then asking all the way down from "how many buckets are left when the old table is published".

## Added this round: the single-threaded askable surface of CThreadPoolExecutor

The Android 80 `ThreadPoolExecutor` was turned into a ground-truth machine by changing the package name, and two kinds of thing were asked:
"what shape it is not allowed to be constructed in" (six construction conditions), and "what it says when it is changed into a given shape"
(the refusals and acceptances of three setters, and the interlock of allowCoreThreadTimeOut and keepAlive),
plus "whether it still accepts work after it is told to stop" (execute after shutdown, and the return value of prestart).
65 lines in total, identical line by line, no defect.

Two forks between Android and the desktop JDK that came out of the questions are worth recording: `setCorePoolSize` is allowed to be set larger than
`maximumPoolSize` (Android deliberately reverted this refusal), and `prestartCoreThread` answers false on a pool with core=0
(because "there is no thread to prestart", rather than "it was refused").

**What was not asked** is the values that follow the scheduler (poolSize/activeCount/taskCount after tasks have run).
They can be asked. The answers have no ground truth — Java's own comments say those numbers
are only there for a person to look at.

## Added this round: CExecutors and "factory versus hand-built"

For the pools built by the three factories, the four key numbers (core / max / keepAlive / remaining queue capacity) match the corresponding hand-built
parameters item by item. 53 questions and answers agree with Java. No defect.

One structural difference is worth keeping on the ledger: what Java's `newSingleThreadExecutor` hands back is a wrapper,
and the pool parameters cannot be asked. This tree hands back the pool itself. This is a difference in "what is handed back".
So it does not enter the ground-truth table. A separate case records this extra surface that this tree provides.

One group in the mutants is an **equivalent mutant** (removing the factory's own `n<=0` check still does not go red), because the constructor
checks once more. The shape "there is another layer underneath" has now appeared for the third time (the COWAS constructor, Offer of BlockingQueue,
and this site). Look at that before judging "there are not enough cases".
