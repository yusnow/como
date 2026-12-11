# COMO Libcore Concurrency Correctness Report (phase 2 · priority 5)

State: **Current** (first batch: a concurrent soak of 6 seeds × 120 s on the aubsan tree; B59 was not reproduced)

- Subject: HEAD `d4fb020a` plus this round's fixes (working tree, not committed)
- Tool: `comoConcurrentSoak` (`test/libcore/como/util/concurrent/soak`)
- Criterion: **`lost from maps` (a put succeeds but the get cannot find it) + sanitizer reports + rc**. It passes only when all three are zero

---

## 1. How this round was run

```bash
source build/envsetup.sh && como_linux_x64_aubsan
cd "$OUT_PATH"
export LD_LIBRARY_PATH="$BIN_PATH:$OUT_PATH:$OUT_PATH/system"
export ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0
for s in 20261099 20261013 20261018 424242 555001 90210; do
    ./test/libcore/como/util/concurrent/soak/comoConcurrentSoak \
        --duration 120s --threads 16 --seed $s
done
```

The aubsan tree was chosen over release: the crash shape of B59 is "someone still reads after the table has been released", and only ASan catches it on the spot.
A release tree can only rely on a probabilistic crash, and the noise is large. 16 threads were chosen: the host has 24 cores, and 16 threads can press CHM's resize and
CLQ's reclamation at the same time.

## 2. Results

| Seed | rc | `lost from maps` | ASan/UBSan reports | rounds |
|---|---:|---:|---:|---:|
| 20261099 | 0 | 0 | 0 | 70 |
| 20261013 | 0 | 0 | 0 | 71 |
| 20261018 | 0 | 0 | 0 | — |
| 424242 | 0 | 0 | 0 | — |
| 555001 | 0 | 0 | 0 | — |
| 90210 | 0 | 0 | 0 | — |

Each seed is 120 seconds and 16 threads. The log has one progress line every 10 seconds, and `queued`/`totals`/`met` are all on the order of hundreds of thousands
(for example, at the end of 20261099: `queued 193280 (lost 0)`, `totals 252227 (lost 0)`, `met 137120 (lost 0)`).

## 2.1 Second batch: 8 seeds × 150 seconds

The same command, the same tree, 8 different seeds, 150 seconds each (`20261099 20261013 20261018 424242
555001 90210 777777 31337`):

| Result | Count |
|---|---:|
| rc=0 | 8 / 8 |
| `lost from maps` | 0 |
| ASan/UBSan reports | 0 |

The two batches together: **14 seeds, about 33 minutes** of concurrent soak, and not one report.

## 2.2 Third batch: 20 seeds × 120 seconds (the statistical window for B59)

The same tree, the same command, seeds `1001..1020`:

| Result | Count |
|---|---:|
| rc=0 | 20 / 20 |
| `lost from maps` (rows that are non-zero) | 0 |
| ASan/UBSan reports | 0 |

The three batches together: **34 seeds, about 74 minutes** of concurrent soak (aubsan tree, 16 threads), and not one report.

## 3. The current state of B59 (stated as it is)

B59 is a probabilistic UAF in ConcurrentHashMap (the ledger is in `docs/ai/known-issues.md`). This round:

- **Not reproduced**: 6 seeds × 120 seconds, all green;
- this agrees with the existing record: it is probabilistic and strongly dependent on machine load. "601 seconds with zero reports" has also been judged insufficient to claim a fix;
- therefore **the status is still "not closed"**. This round does not give a "fixed" conclusion. It only extends the evidence window from "5 seeds × 300 s (release)
  + 2 seeds × 300 s (aubsan)" to "plus another 6 seeds × 120 s (aubsan, HEAD plus this round's fixes)".

To declare B59 dead, what is needed is: on a machine with controlled load, run **120 s × 20 seeds** (about 40 minutes)
and compute the confidence of "zero reports"; or, following the "ledger probe" in known-issues, trace the extra decrement back to its source.

## 4. What is covered / what is not

**This soak covers**: put/remove/get/resize/treeification/counters of ConcurrentHashMap, enqueue/dequeue and reclamation of ConcurrentLinkedQueue,
wait/wake of the queue family, CAS of the atomic classes, lock acquire and release, and iterator behavior under concurrency.

**Not covered** (gaps of phase 2, ordered by impact):

1. **TSan data races**: the `como.linux.x64.dbg.thread` tree currently has only 1 binary built
   (`testConcurrentHashMap`). Running it requires `setarch x86_64 -R` (otherwise it dies at startup with
   `ThreadSanitizer: unexpected memory mapping`), and the existing singleton races are dozens of lines of noise.
   It can be a gate only after there is a suppression list and a baseline of "new races in this module".
2. **Scheduling perturbation**: most existing concurrent cases are "arrive at the same time". What is missing is systematic perturbation such as "staggered arrival", "random yield", and "priority inversion".
   The 29 cases of `bug_hunting/monitor` are the only ones that have done work at the scheduling layer.
3. **Deadlock**: the only criterion is "it times out and does not finish". There is no wait-for graph and no lock-order check.
4. **Extreme frequency of thread creation and destruction**: `test/stress` has it (on the order of 300,000 per round), but it is not in the daily suite.


## 6. TSan baseline (first batch, 16 binaries)

The `como_linux_x64_tsan` tree additionally built 16 concurrent tests, each run under `setarch x86_64 -R`
(`TSAN_OPTIONS=halt_on_error=0:log_path=...`). **Every case itself passed**. Exit code 66
only means TSan recorded a race.

| Binary | Race-report count | Cases |
|---|---:|---:|
| testConcurrentHashMap | 892 | 55 |
| testSynchronousQueue | 246 | 17 |
| testConcurrentLinkedQueue | 118 | 37 |
| testLinkedTransferQueue | 91 | 18 |
| testExchanger | 55 | 11 |
| testPriorityBlockingQueue | 44 | 17 |
| testReentrantLock | 27 | 21 |
| testArrayBlockingQueue | 24 | 12 |
| testDelayQueue | 23 | 20 |
| testStampedLock | 22 | 16 |
| testLinkedBlockingDeque | 19 | 16 |
| testPhaser | 18 | 17 |
| testSemaphore | 17 | 18 |
| testCyclicBarrier | 16 | 9 |
| testCountDownLatch | 8 | 11 |
| testConcurrentSkipListMap | **0** | 3 |

**1620** in total (another full run had 1959, a log that counts duplicates).

### 6.1 Where the reports concentrate (aggregated across all 16 binaries)

| Count | Location | Nature |
|---:|---|---|
| 264 | `libcore/src/como/core/NativeThread.cpp:170` | The thread entry reads the thread's own fields |
| 236 | `como/runtime/util/comoref.cpp:920` | `delete mRefs` when the reference count reaches zero |
| 203 | `ConcurrentHashMap.h:60` (the line `Node : SyncObject`) | The base-class state of Node |
| 185 + 88 + 74 | `SyncObject.cpp:30/32/33` | Construction and destruction of the monitor object |
| 97 | `ConcurrentHashMap.cpp:672` | `REFCOUNT_RELEASE` during reclamation |
| 69 / 57 / 41 | `NativeThread.cpp:1276/1253/909` | The thread table and the generation number |
| 46 + 34 | `NativeMutex.cpp:122/119` | Inside the mutex |
| 36 + 18 | `SynchronousQueue.cpp:287/63` | The waiting queue `mWaiting` |

### 6.2 The one site whose shape was seen clearly (the same family as B288)

`testConcurrentHashMap.PutsFromManyThreadsAtOnce` has this pair of accesses:

```text
read: Array<Node*>::operator=  ← ConcurrentHashMap::ReadTheNextTable()   (:1337)
write: Array<Node*>::operator=  ← PutTableIn()                            (:1206)
                                 ↑ ConcurrentHashMap::PutTheNextTableIn (:1346)
                                 ↑ Transfer                             (:2388)
```

`Array` is two legs, `mData + mSize`. `mNextTable` is handed off between the resizing thread and a thread that helps with the resize
by one **ordinary structure assignment**: the reader may get "the old pointer plus the new length" or "the new pointer plus the old length".
This is the same thing as B288 (an Array handle cannot be read and written across threads), except here it is specifically the resize handoff.
**No case can judge this site** (on x86 each leg is 8 bytes, and a structure assignment is mostly two movs),
so it is recorded in the report and is not treated as fixed.

### 6.3 Conclusions, and how to build the gate

- TSan **can be used now**: all 16 binaries run to completion, every case passes, and `testConcurrentSkipListMap` has zero reports,
  which shows there are clean implementations outside the suppression list too;
- but of the 1620 reports, **the great majority are the runtime layer's reference counts, thread table, and monitors** (about 900 in total).
  They are the gap between an existing design (non-atomic fields under the same monitor) and what TSan can see.
  They are not something this round can clear;
- so the gate can only be "**the report count of each binary does not exceed the baseline**", rather than "zero reports".
  The baseline is the table above. The next batch that fixes one site lowers that number by one step.
- Three container-side locations worth looking at first: `CHM.cpp:672` (releasing a reference during reclamation),
  `SynchronousQueue.cpp:63/287` (walking, inserting, and deleting the waiting queue), and the resize handoff of `CHM` (§6.2).


### 6.4 Two container locations were checked: one is TSan's bookkeeping, one is the runtime

**`SynchronousQueue.cpp:61/63` (18 + 36 reports)**: both sides of the report say "holding the same
`mutexes: write M1103`" — the read is `vector::size()` inside `WhoIsWaiting`, and the write is the reallocation caused by
`push_back` inside `Meet`. Reading the code, `WhoIsWaiting` has **only one** call site
(`Meet:105`), immediately after `std::unique_lock<std::mutex> guard(mMutex)`, and `push_back`
is under the same lock. The same shape (one `std::mutex` + one `vector<Waiter*>` +
one `condition_variable`, one thread pushing and one calling size) was compiled alone into a 30-line program and run under TSan,
with **zero reports**. So this site is either TSan's bookkeeping of `std::mutex` inside an object created by
`calloc` plus placement-new, or a finer timing.
**There is no phenomenon that can be judged. It is left unchanged.**

**`ConcurrentHashMap.cpp:672` (97 reports)**: during reclamation, `TakeBack` does
`REFCOUNT_RELEASE` on each expired Node, and the other side is `comoref.cpp:920` doing `delete mRefs` when the strong count reaches zero.
This is the same family as B59 (the window between reclamation and a reader). This round did not judge it a new defect: the report does not show
evidence that "a reader is still using it". It is only that the timing of the count and the delete overlap.

**Conclusion**: neither site is inside the range "reading the code can classify it". Recorded. Judging them needs a deterministic harness for "one thread releases,
and another thread is reading the same Node" (the ledger-probe path of B59).

## 5. Suggested next steps

1. Additionally build about 30 binaries under `util/concurrent` + `rpc` on the TSan tree, and run them once to count the "new races";
2. Do B59 once against the 20-seed statistical window of §3. If it is still zero reports, write the conclusion as "not reproducible inside an aubsan window of N seeds × 120 s",
   rather than "fixed";
3. Add "staggered arrival" cases for `SynchronousQueue`/`LinkedTransferQueue`/`Exchanger` (the semantics of these three classes
   are "who comes to meet, and who arrives first". Simultaneous arrival cannot measure it).

## 7. TSan expanded (second batch, 11 binaries)

The previous batch brought 16 concurrent containers into the tsan tree. This batch adds **classes that are used across threads**: piped streams, file/socket
channels, collections, Scanner, Formatter, StringBuilder, Class.

| Binary | Reports | Note |
|---|---:|---|
| testPiped | 23 | 17 data race + **3 double lock** + **3 lock-order-inversion** |
| testCollections | 2 | 1 double lock (`Timer::Cancel`) + 1 data race |
| testHashMap | **0** | A whole-binary run was killed by the OOM killer (TSan's memory amplification). Changed to **running 24 cases one by one**, all rc=0, 0 reports |
| testFileChannel / testSocketChannel / testScanner / testArrayList / testDataView / testFormatter / testStringBuilder / testClass | **0** | Every case passed |

### 7.1 Breakdown by location (the 23 reports of testPiped)

| Count | Location | Judgment |
|---:|---|---|
| 6 | `NativeThread.cpp:1253` | The runtime thread table (pre-existing) |
| 6 + 2 | `NativeMutex.cpp:122 / :119` | The runtime mutex (pre-existing) |
| 2 + 2 | `PipedInputStream.cpp:150 / :366` | Both are `mWakers.wait_for(held, …)`, **and reading the code they are inside the lock** |
| 1 + 1 | `PipedReader.cpp:154 / :295` | Same as above |
| 2 | `ThreadPoolZmqActor.cpp:798` | The runtime thread pool (pre-existing) |

### 7.2 The only new signal worth following: the double lock of `Timer::Cancel`

`WhatIsNotATaskOrNotADelayIsRefused` of `testCollections` reproduces it when run alone (it is not stack-address reuse across cases):

```text
WARNING: ThreadSanitizer: double lock of a mutex
  #3 std::lock_guard<std::mutex>::lock_guard
  #4 como::util::Timer::Cancel()   Timer.cpp:199
  #5 ... TestBody()
  Mutex M1148 created at:
  #4 como::util::Timer::PutIn()    Timer.cpp:94
  #5 como::util::Timer::Schedule() Timer.cpp:55
```

Reading the code (the `lock_guard` of `PutIn` is scoped, `Cancel` has only one `lock_guard`, and `Run` uses
`unique_lock`) shows no path where the same thread locks twice. A double lock of `std::mutex` deadlocks, yet this case
ran to completion.

**Judgment: TSan's bookkeeping, not a real double lock.** The method was to shrink this case to a 10-line standalone program
(`/home/xilong/hd8t/tmp/timerprobe/`, which only `#include`s two headers and links the tsan-tree component directly)
and bisect down to "**calling `Schedule` once also reports it**":

```cpp
Timer timer;  Task task;
timer.Schedule(&task, 50);      // just this one line
```

And both stacks in the report **are the same site**, `Timer::PutIn` (Timer.cpp:94): one side is the main thread really holding the lock,
and the other side is the **timer thread** woken after `mWaking.notify_one()`, taking `unique_lock` inside `Run()`.
TSan recorded this new thread's lock against the thread that created it (main) — so it looks like a double lock.

**The decisive criterion**: if the main thread still held `mMutex` after `Schedule` returned, the immediately following
`timer.Cancel()` (which locks the same mutex) would necessarily deadlock. Measured, `Cancel` returns normally (variant b).

So this one **is not a defect**. It is a false report of "TSan does not recognize a thread started by `std::thread`" — recorded here,
so a later double lock on the combination `Timer`/`std::thread` does not have to be re-investigated.

### 7.3 Three lock-order-inversions

The same batch also has 3 lock-order inversions (between `mMutex` and the two locks that `mWakers` sits on). The read side and the write side of a piped stream
each hold one lock and then wait for the other. That is exactly the shape of a deadlock. The cases did not deadlock, which means the actual path has not reached that interleaving.
**Recorded**: judging it requires a case that constructs "both sides waiting for each other at the same time" (for example the read side holds the lock and waits for a write, the write side holds the lock and waits for a read, and both sides
wait only 1 second and then retry — the retry design of the current implementation turns a deadlock into slowness, which is also why it has not blown up so far).

### 7.4 How this batch was done (reusable)

```bash
como_linux_x64_tsan && cd $OUT_PATH && make -j20 <targets>
TSAN_OPTIONS=halt_on_error=0:log_path=/tmp/tsan-<name> setarch x86_64 -R ./test/...
```
`setarch -R` is required (otherwise `unexpected memory mapping`).

A binary that is tight on memory (`testHashMap` is killed by the OOM killer even on a 15 GB machine when run whole, rc=137)
has to be run **in batches by case**: first `--gtest_list_tests` to get the names, then each
`--gtest_filter=<Suite>.<Name>` is run once with a separate `log_path`. That is how `testHashMap` was
measured: 24 cases, 24 runs, all rc=0, 0 reports — the original "2 reports" were partial
output from before it was killed, not its ledger.

### 7.5 A false failure found along the way (recorded, so it is not re-investigated later)

While running the full suite, `ASocketThatAskedAndWasNeverAnsweredGivesEverythingBack` of `bug_hunting/zeromq/testBugHuntZeroMQ`
failed once:

```text
open before 30 (eventfd 5), after 35 (eventfd 7)
Expected: (afterEventfds) <= (beforeEventfds + 1), actual: 7 vs 6
eight sockets have been closed and their mailboxes are still here
```

The same binary run alone passed 3/3, and the immediately following second full suite had 0 failures — it is a **false failure**: that case counts
the eventfds in `/proc/self/fd`, while mailbox cleanup after a socket is closed is done by another thread, and at the moment of the count
the cleanup was not finished.

Fixing it means making the criterion wait for a definite point (for example, make "the mailbox is already gone" a queryable state), rather than relying on
"count the fds once". This round only records it and does not change that case — what it guards is "what was closed must be given back". Weakening it
would remove the point.
