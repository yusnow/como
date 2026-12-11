# COMO Thread and Concurrency Source Audit Report

State: **Current**

- Subject: HEAD plus this round's fixes (working tree, not committed)
- Scope: libcore's basic thread system, locks and conditions, thread pools/Future/executors, concurrent containers and atomic classes
- Conclusion: 3 defects confirmed and fixed; full regression 25 binaries / 465 cases with zero failures

---

## 1. Audit scope and inventory

The inventory is built on two legs, "source ↔ the corresponding test", and each class is read through. Four kinds of object:

| Kind | Source location (representative) | Corresponding tests |
|---|---|---|
| Basic thread system | `libcore/src/como/core/Thread.cpp`, `NativeThread.cpp`, `ThreadGroup` | `test/libcore/como/core/thread/client` (`testThreadCli`, 22 cases) |
| Locks and conditions | `libcore/src/como/util/concurrent/locks/` (`LockSupport`, `ReentrantLock`, `ReentrantReadWriteLock`, `StampedLock`) | `testReentrantLock`, `testReadWriteLock`, `testStampedLock` |
| Thread pool / Future / executor | `libcore/src/como/util/concurrent/` (the executor family), `Executors` | `testExecutor` |
| Concurrent containers and atomic classes | `ConcurrentHashMap`, `ConcurrentLinkedQueue`, `PriorityBlockingQueue`, each `BlockingQueue`, `atomic/*` | `testConcurrentHashMap`, `testPriorityBlockingQueue`, `testArrayBlockingQueue`, `testAtomic*`, and others |

Audit landing points: the four-stage lifetime of a thread object ("construct / start / interrupt / join"), the wait/wake order of locks and condition variables, the executor's publication and reclamation of tasks and Futures, and the answers concurrent containers give at boundaries such as "construct from a collection / drain in bulk / iterator remove". A confirmed defect is landed only with "a before-fix control + an added test".

## 2. Defects confirmed and fixed

### #1 `Thread::IsInterrupted` / `NativeInterrupt`: a `NativeThread*` that may be null is handed to the lock

- Location: `libcore/src/como/core/Thread.cpp` (`IsInterrupted` around :507, `NativeInterrupt` around :1070)
- Shape: both sites first do `NativeThread* self = NativeThread::Current();`, then **unconditionally** `NativeMutex::AutoLock lock(self, *Locks::sThreadListLock);`. `NativeThread::Current()` returns **nullptr** when the caller is not a thread of this runtime (the runtime has not started, or it is shutting down and no longer accepts new threads). That null flows all the way into `AutoLock → ExclusiveLock → IsExclusiveHeld → SafeGetTid`. `SafeGetTid(nullptr)` falls back to a bare `GetTid()` — the lock's owner/recursion ledger is recorded against an identity that "belongs to no managed thread", rather than `self->GetTid()`. `NativeInterrupt` further hands the same null to `thread->Interrupt(self) → NotifyLocked(self) → Signal(self)`. The premise of the whole lock/condition mechanism is "the lock holder is a managed thread that carries a `NativeThread*`". This site breaks that premise.
- Change: an `if (nullptr != self)` guards the path that takes the lock. The unmanaged-thread path falls back to `mInterruptedPending` (a volatile pending flag; neither the read nor the write needs the lock) — `IsInterrupted` reads it, `NativeInterrupt` writes it, consistent with the answer of `Interrupted()`.
- Criterion: **there is no separate case**. `NativeThread::Current() == nullptr` can occur only for "a foreign thread" or "the runtime is shutting down". Callers inside the test process are all managed threads, so the path that is reached is always the non-null arm. The existing `WhatJavaAnswersForTheseThreadQuestions` guards that non-null arm (`IsInterrupted` answers true after a NEW thread is interrupted). This site was changed under "an incomplete input check gets fixed", and the document states plainly that there is no regression case.

### #2 `LockSupport::Park`: a park with no time is not waiting at all (it spins)

- Location: `libcore/src/como/util/concurrent/locks/LockSupport.cpp` (`Park`); new `Thread::ParkWithoutATime()` (`Thread.h` / `Thread.cpp`)
- Shape: `LockSupport::Park` used to call `t->ParkFor(0ll)`. When a timed park is given "no nanoseconds", the answer is "there is nothing to wait for; return immediately". So **a park with no time waits not one step**, and an algorithm built on park/unpark (`TreeBin` of `ConcurrentHashMap` is one) degenerates into a busy loop that "spins for as long as the lock is held".
- Change: `Thread` gains a `ParkWithoutATime()` — it takes the **untimed `Wait()`** of `mLock` (the monitor's own untimed wait, waiting for someone else to wake it), and the park state machine and the permit ledger stay as they were. `LockSupport::Park` now calls it. Along the way, `class LockSupport` in `LockSupport.h` was given `COM_PUBLIC`, and it was registered in the header deployment (`libcore/inc/como/util/CMakeLists.txt`), so tests can link it under the hidden symbols of a release tree.
- Criterion: `testThreadCli` adds `AParkWithoutATimeIsWaitedOutUntilSomebodyUnparks` — a thread that parks and is not unparked within 2 seconds must still be stopped (the old code's busy loop turns tens of thousands of times inside this window), and it returns only after an unpark is sent. The old implementation cannot pass this sentence.

### #14 `PriorityBlockingQueue::DrainTo`: a refused element is lost

- Location: `libcore/src/como/util/concurrent/PriorityBlockingQueue.cpp` (`DrainTo` around :379)
- Shape: `DrainTo` first `take`s the head, and **then** asks the collection `c->Add(head)`. When the collection does not accept it (a non-NOERROR return), it `return ec` directly. The head has already left the heap, and nobody puts it back — the queue is short one element out of nowhere. Java's `drainTo` is "add first, then dequeue": if the collection does not accept the element, it is still in the queue.
- Change: when the collection does not accept it, `head` is put back on the heap (`mHeap.push_back(head)` + `SiftUp`, the same walk as `LetIn`; if the put-back fails, `pop_back` is the fallback), and only then is the error code handed back. Releasing the lock to call `c->Add` is intentional ("a queue drained into another and drained back" must not be asked while the lock is held). The put-back happens after the lock is held again.
- Criterion: `testPriorityBlockingQueue` adds `ADrainThatIsRefusedLeavesWhatWasInIt` — `DrainTo` into a refusing collection whose `GetIterator` answers `E_UNSUPPORTED_OPERATION_EXCEPTION`. Expect `E_UNSUPPORTED_OPERATION_EXCEPTION`, size still 3, and a later `take` yields 1, 2, 3 in order. The old implementation reaches this point with size 2.

## 3. Tests that were added

| Test file | New case | Case count (after the change) |
|---|---|---|
| `test/libcore/como/core/thread/client/main.cpp` | `ThreadTest.AParkWithoutATimeIsWaitedOutUntilSomebodyUnparks` | 22 |
| `test/libcore/como/util/concurrent/priorityblockingqueue/main.cpp` | `PriorityBlockingQueueTest.ADrainThatIsRefusedLeavesWhatWasInIt` | 18 |

#1 has no separate case (see §2 #1). A few leftover `fprintf(stderr, "DEBUG: ...")` lines in `ARemoveAsksEqualsNotTheOrder` were cleared along the way.

## 4. Verification

### 4.1 Full regression

```text
Test binaries : 25
  Passed      : 25
  Failed      : 0
  Skipped     : 1
Total cases   : 465 (failed 0)
```

- Target tree: `como_linux_x64` (release)
- How it was run: `./tools/runAllTests.sh -s -o /home/xilong/hd8t/tmp/suite-thread-audit`
- The 1 skip is the rpc stage (`servicemanager is not built`), unrelated to this change.
- The affected `testThreadCli` (22/22) and `testPriorityBlockingQueue` (18/18) are both included, with zero failures.

### 4.2 Mutation check (whether the tests have teeth)

Both new cases are written so that "the old implementation cannot pass": changing #2 back to `ParkFor(0ll)`, and removing the two "put it back" lines added for #14 (`push_back` + `SiftUp`), turns the corresponding case red (#2 reports "park is not waiting" inside the 2-second window; #14 reports "size is only 2"). #1 has no criterion path that can be triggered (see §2 #1), so there is no mutation point to check. Recorded as it is.

### 4.3 Stress and TSan (stated as it is)

- **Stress**: the C++ side `test/stress` (the `stressTest` binary) was not built this round (`COMO_WITH_STRESS_TEST` was not enabled), so it was not run on its own. This round uses the full regression (including every concurrent binary) as the stress gate. The existing concurrent soak (`comoConcurrentSoak`, covering CHM/CLQ and the wait/wake of the queue family) is a different subject from these three defects. It is not used to vouch for these three.
- **TSan**: this machine currently has only the two trees `como.linux.x64.rls` and `como.linux.x64.dbg`. **There is no tsan tree** (`como.linux.x64.dbg.thread` was not built), so these three sites were not run under TSan this round. The existing TSan baseline is in `docs/Libcore_Concurrency_Test_Report.md` §6/§7 (`testPriorityBlockingQueue` has 44 reports, and each of the other concurrent containers has one baseline). What it covers is the pre-existing bookkeeping noise at the container layer, not these three fixes. Adding a TSan gate requires building a tsan tree first, which is outside this batch.

## 5. What is not covered, and the limits

1. **#1 has no regression case**: the `NativeThread::Current() == nullptr` path is unreachable inside the test process (a foreign thread / runtime shutdown). What changed is "an incomplete input check", and the empty criterion is disclosed.
2. **`LockSupport::Park` was checked only for "it really is waiting"**: the half where the thread returns after unpark is covered by `parked->Join(10000)`, but state-machine details such as "a permit set in advance (unpark first, then park, should pass straight through)" are covered by existing cases. This batch did not extend them.
3. **`DrainTo` was checked only for "put it back"**: the fallback branch where `SiftUp` fails and then `pop_back` has no dedicated case (the refusing-collection scenario never reaches the step where putting it back on the heap fails).
4. **TSan / stress**: see §4.3. Not done for these three sites in this batch.

## 6. Conclusions

- The four kinds of object (thread system / locks and conditions / executors / concurrent containers and atomic classes) were each read through, and an inventory was built;
- 3 defects were confirmed and fixed: a null self handed to the lock by `Thread::IsInterrupted`/`NativeInterrupt` (#1), the untimed park of `LockSupport::Park` spinning (#2), and a refused element lost by `PriorityBlockingQueue::DrainTo` (#14);
- 2 cases were added (#2, #14). #1 is recorded as having no criterion;
- full regression: 25 binaries / 465 cases with zero failures. The mutation check holds for the two fixes that have criteria;
- the TSan tree and a separate stress tree were not built. They are a gate item for the next batch, and this report does not claim they were "already verified".
