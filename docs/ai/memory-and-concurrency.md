# memory-and-concurrency.md — ownership, threads, locks

State: **Current**.

---

## 1. What synchronization facilities the Runtime uses internally

```text
Inside the Runtime (comort.so): native pthread (pthread_mutex_t / pthread_cond_t), Mutex (util/mutex.h),
                         and the fixed-slot thread pools related to channels.
The Thread / SyncObject / Monitor semantics an application can use: they are in libcore, and they land on NativeThread / NativeMonitor.
```

The two **are not the same set of things**. Do not mix them. The implementation details of `Threading/Monitor` are in `libcore.md`.

### 1.1 Three thread pools / pools (the names are easy to mix up)

| Name | Where | Who uses it | Notes |
|---|---|---|---|
| `ThreadPoolChannelInvoke` (TPCI) | `rpc/ThreadPoolChannelInvoke.*` | CProxy: calls that **declare a timeout** | a fixed-slot vector<AutoPtr<Worker>>; a worker is held by a slot (a `delete` inside AddTask once released a task that was still running) |
| `ThreadPoolZmqActor` (TPZA) | `rpc/ZeroMQ/ThreadPoolZmqActor.*` | the ZMQ server (one REP socket per worker) plus its manager thread | the static singleton must be a raw pointer and must never be destroyed (see §4) |
| dispatcher / connection pool | `rpc/dbus/` | the DBus channel | `ComoConfig::DBUS_CLIENT_CONNECTION_MAX_NUM` (10→20) is one of the concurrency ceilings |

```text
Invariant:  Wherever pthread_cond_timedwait is used, the condition variable's clock must match the deadline's clock.
Violation:  the deadline is computed with CLOCK_MONOTONIC, while pthread_cond is PTHREAD_COND_INITIALIZER (CLOCK_REALTIME by default)
            → a MONOTONIC deadline has always already passed on the REALTIME clock → timedwait returns ETIMEDOUT immediately → a busy spin.
             And even when the clocks match, "after a timeout, go back and keep waiting on the same deadline that has already expired" turns the whole "wait 5 minutes and then walk the list" loop into a spin.
Fix:        When constructing a Worker / the pool, pthread_condattr_setclock(&attr, CLOCK_MONOTONIC) (it must happen before any pthread_create);
            inside the wait loop, when timedwait returns non-zero, break out and actually walk the list.
Current state: setclock is present in both ThreadPoolZmqActor.cpp and ThreadPoolChannelInvoke.cpp (already in the tree).
Evidence:   an independent 10-second comparison: a MONOTONIC deadline + the default cond = waited 0.000 s; a REALTIME deadline + the default cond = waited 2.000 s;
            a MONOTONIC deadline + a cond whose clock was set = waited 2.000 s.
```

## 2. Thread identity: three things not to believe

```text
Bug pattern   judging "is this thread still there" with an understanding that cannot fail
① pthread_self() gets reused (an independent glibc experiment: 300 threads received the same value) → `mPthreadSelf != pthread_self()` cannot stop a leftover pointer on a reused stack
② a thread number is only 16 bits, and a latercomer can receive it → looking it up by number finds someone else's thread (it may be your own number)
③ glibc clears TSD/TLS when a thread exits (even if the destructor writes it back) → the guess "TSD still holds the previous holder's leftover" does not hold

Fix:  pack "number + generation" into one token: NativeThreadList::mIdGeneration (one counter per number),
      AllocThreadId returns "number | generation<<16"; NativeThread remembers its own mTls32.mThreadToken;
      when asking whether a monitor's owner is still there, use FindThreadByToken (it counts only when both the number and the generation match).
Test: test/bug_hunting/monitor (one thread takes a lock and leaves without returning it; then 8 threads are started in a row that "hold the number and do not move", so that number 2 is taken by a later thread)
```

## 3. The holder model of a Monitor (libcore)

```text
Invariant:  A monitor records only "one sentence the previous owner wrote down". It does not record the owner itself.
            When an answer is needed to "is the owner still there", ask NativeThreadList. Never dereference the owner pointer for this.
Violation:  the orphan branch of NativeMonitor::Lock (taken only after waiting a full kOrphanCheckAfterMs = 3000 ms) reads owner->GetThreadId();
            the FailedUnlock diagnostics of Unlock read owner->GetThreadId() + owner->ShortDump(); trace reads mOwner->GetTid().
Reason:     Once the thread is dead, these are a heap-use-after-free — when the owner thread leaves, nobody clears mOwner.
Fix:        mOwnerToken (written at the same time as the owner); OwnedBy(self) (it counts as one's own only when both the pointer and the token match);
            FailedUnlock looks the token up in the thread list, and when it cannot find it, it says "a thread that is gone".
One site left: the CHECK(... || mOwner->IsSuspended()) inside Install still dereferences owner — that is the contract of inflate
            (the owner can only be self, or a live thread that has already been suspended). It was left untouched on purpose.
```

## 4. The static period: initialization order and destruction order

```text
Bug pattern   the dynamic-initialization order during static initialization
Root cause    AutoPtr<TPZA_Executor> TPZA_Executor::sInstance = nullptr; is dynamic initialization;
              a global object in another TU (the Remote factory) asks for the instance before main() (the pointer is still null then → pool #1 is built);
              afterwards this TU's initialization writes the pointer back to null → from then on everyone gets pool #2, and pool #1 becomes an orphan
Why missed    the symptoms are things that look unrelated, such as "threads are still running / CoStopAll cannot stop them cleanly / an exit-time UAF";
              and pool #1 and pool #2 share the static pthreadCond / signal_ and the same static mWorkerList
Fix           a raw pointer (zero-initialized, and it will never be written to) + never destroyed; and, while there, change it to REFCOUNT_ADD/REFCOUNT_RELEASE
Siblings      work that must be done during static destruction has only one reliable place: a guard object "in the same TU, declared after the static under test"
              (ThreadPoolZmqActor::sStopTheThreads is written exactly this way); an atexit handler finishes before the library's static destructors
Test          a deterministic count: how many times the pool constructor runs in each process (2 → 1); how many threads remain in /proc/self/task at exit time (11 → 9)
```

## 5. `CoStopAll`

`CoStopAll()` in `comorpc.cpp` asks every pool, one by one. It does not return early.

```text
History:  it once checked only the dbus pool and returned early when that pool was null — and every pool is created lazily,
          so in a process that uses only ZeroMQ (including every test binary that has ever opened a channel) the whole TPZA pool was skipped;
          further down, the two StopAll calls of TPZA / TPCI did not test for null → a process with no ZMQ pool instead dereferenced a null pointer.
Test:     EveryThreadIsStoppedWhenEverythingIsToldToStop in test/bug_hunting/zeromq
          (it must be the last case of that binary: CoStopAll() stops the whole process)
          the criterion is the thread count taken from /proc/self/task: before the fix 11 → 11; after the fix 11 → 6/7.
```

## 6. An ownership list (look here before you change these places)

| Holder | What it holds | Release |
|---|---|---|
| `AutoPtr<T>` | one strong reference | Release on destruction / overwrite |
| a TPCI slot (`vector<AutoPtr<Worker>>`) | the Worker's reference (= the owner) | `CleanTask(pos, task)` clears it only after it recognizes the identity; `AddTask` no longer deletes the old task |
| ZMQ's `mWorkerList` | one reference per worker (`REFCOUNT_ADD` inside `AddTask`) | expiry cleanup / CleanTask / CleanWorkerByChannelHandle / PickWorkerByChannelHandle(!isDaemon) all set the slot to null while holding the lock |
| `PickWorkerByChannelHandle(hChannel, true)` | **does not give a reference**. It gives a raw pointer | "Whoever holds a worker past one request must hold a reference of their own" — this is a hole: while it is held, the manager may expire-clean that worker |
| an out-object inside a parcel | registered into the export table by the stub | handed back to the caller after the answer is written back (the comment in that stretch of CStub is specifically about this) |

## 7. A long run: how to verify it

```text
1. soak (test/bug_hunting/soak, `--duration 240`):
   repeat CoCreateObjectInstance + CoGetCoclassMetadata + GetAllInterfaces, and watch three curves:
   failures, the thread count in /proc/self/task, the entry count in /proc/self/fd, and RSS.
   The baseline on this machine: 240 s / 1.1357×10^8 times / failures=0 / fds steady at 25 / threads steady at 6 / RSS stable and not rising from 190 s on.
2. The large stress related to libcore THREAD uses test/stress (usage is in docs/StressTest.md).
3. What remains at exit time: see the counting methods in context.md §5 — they are far more reliable than "a crash rate".
```

## 8. The method for judging "did the change help" (stepped on too many times)

```text
Rejected:  comparing before and after a change by a crash rate (n/20).
Reason:    the same code at different times can be 3/10, 6/10, 9/20 — machine load changes everything.
Substitute: deterministic quantities: (a) the counts listed above; (b) matching a printed address against the fault address Asan reports
           (this can tell two different teardown UAFs apart, which relying on the stack cannot do at all); (c) a dedicated minimal reproduction whose success rate is high enough.
Warning:   "0 reports" can be "the function is already dead" — one version once brought the Asan reports down to 0,
           and what it actually was is UBSan reporting a member call on a null pointer (a global object asked for the instance before static initialization). The suite was 177/177 FAILED.
           Every time you see an improvement, first confirm that the function is still alive.
```

## 9. Unconfirmed

* Whether there is a written rule for the global lock order: **Unconfirmed** (no such statement was found in the source). When you change a path that involves several locks, write the order down yourself first.
* The TSan tree still has dozens of pre-existing races (`context.md` §3). They have no inventory. **Do not assume any one of them was brought in by your own change.**
