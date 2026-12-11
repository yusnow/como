# ai-engineering-rules.md — how any AI must work when changing COMO

This file is for an AI. If you are reading this one, first confirm that you have already read `README.md` and `context.md`.

---

## 0. Before you start

```text
Read docs/ai/README.md → read context.md (how to build, how to run tests, environment traps)
        → read the topic this change touches (runtime / reflection / rpc / object-model / libcore / …)
        → then read the source → only then start changing code
```

**Do not replace reading the code with "guess what it does from the class name."** This repository has quite a few things that share a name and do not share a meaning
(`monitor` has two, `ThreadPool` has several, and `AutoPtr`'s behavior is not the same default in every case).

---

## 1. The Runtime is the core. Libcore is built on top of the Runtime

```text
Dependency direction (must not be reversed):  application / libcore ──> comort.so ──> pthread / libzmq / dbus
```

* Do not `#include` anything from libcore inside the Runtime, and do not let the Runtime depend on a component's initialization side effects.
* APIs meant for applications (Thread / SyncObject / containers / standard-library shape) belong to libcore or a higher layer.
  They are not the Runtime's job — before adding something, ask this first: is it actually a coclass that belongs in libcore?
* Synchronization inside the Runtime is always native (pthread / `Mutex`). Do not use libcore's Thread/Monitor.

## 2. Understand the existing mechanism before you change it

Before you start, you must at least be able to answer:

```text
① Whose store does this data live in? (a reference / a container / a static / a slot)
② How many threads can see it at the same time? How does each accesser know that "it is still there"?
③ Who is responsible for propagating the error path? (a return value? a log? nobody?)
④ Where is the boundary of this feature? (does it cross processes? will FFI/ArkTS consume it? when RPC reaches here, does it go through a parcel?)
⑤ How many mechanisms of the same kind already exist? (search the whole tree; for example N pools, N static singletons)
```

If you cannot answer, first read `design-decisions.md` and the Invariant sections of the related topic.

## 3. Do not introduce a new mechanism lightly. Reuse first

| What you want to do | Look here first |
|---|---|
| Parallel / async | Existing pools: TPCI (calls that declare a timeout), TPZA (ZMQ server), dispatcher pool (DBus) |
| Cache / lazy construction | The atomic-flag pattern of `CMeta*` (`reflection.md` §2) |
| Reference-counted container | `AutoPtr` / `SharedBuffer` / `SharedParameterInfos` |
| "A record that tooling has kept over the past year" | `ThreadStack`, `CCheckpoint`, `DebugUtils`, `CpuCoreUtils` |
| Pooled object | `ArgumentListModelPool` (`reflection.md` §3) |

**Counterexample (already tried and rejected)**: introducing a new RAII (`RunnableKeepAlive`) in order to fix one UAF — what it treated was the surface of the real problem "the reference does not belong to the runnable", and the suite turned red because of it.

## 4. After you find a bug, you must finish all five steps

```text
Bug → minimal reproduction → locate the root cause → fix → regression test
```

Hard requirements for each step:

* **Minimal reproduction**: a script or case (preferably one that does not depend on a random seed). **Before** the change, run it and get a failing output, and paste that output into the commit message.
  "It was failing before I changed it" does not count without the output.
* **Locate the root cause**: you must be able to say why, at the mechanism level — "slot 0 is the one filled first, so another thread treats it as the whole list already built"
  counts; "maybe it is a race" does not. If the root cause is unclear, add a probe and dig it out first. Do not change code by guessing.
* **Fix**: change the root cause, not the symptom. Do not let an error-handling path dereference something that may be null.
* **Regression test**: it must enter the permanent regression suite (how to register it is in `testing.md` §2). An exception must state the reason clearly in the commit message.
* **One more step**: the next section.

## 5. Find one bug, then search the whole tree for the same kind

```text
Examples (all of these actually happened):
· A Read* return value was not received → search the whole tree for bare `->Read` and `->Write` calls; the -kind spread is CProxy / CStub / CDBusChannel / CBinderChannel
· An `sscanf` return value was dropped and a struct was not initialized → walk every path in the same file that reads `/proc`
· Some `BuildAll*`'s "the list is already built" flag is unreliable → look at every `BuildAll*` of the same shape
· A static singleton was overwritten during initialization → search the whole tree for static AutoPtr singletons
· A monitor's owner was dereferenced → change the trace path, the FailedUnlock diagnostics, and GetOwnerThreadId together
```

After the search, **commit the change once** ("one fix plus its siblings" go in the same commit), and list in the commit message "which siblings exist,
which were changed, which were not, and why".

## 6. A test must not walk only the happy path

The guard case for each bug must be checked against this list at least once (`testing.md` §4 has the concrete method for each kind):

```text
boundary / error path / concurrency / random combination / RPC / long run / resource leak / stress
```

Useful habits: a differential reference model, **a minimal reproduction that does not depend on a seed**, staggered concurrency, `/proc/self/{fd,task}` counts,
soak (a long run), `test/stress`.

## 7. Do not change the meaning of a test in order to make it pass

```text
See red → first decide "did I break something" → yes: change the code
        → no: first prove "this assertion itself cannot be judged with certainty"
              → only then change the criterion, and change it so that it is more precise, not looser
Counterexample:
  "Rejected 24 times under concurrency" is not a reason to "change the assertion to failed<=24" —
  the right approach is "after the run finishes, ask once more on a single thread; only 'rejected under concurrency, and the single thread can answer' counts".
```

**Do not**: turn `.assertTrue` into a comment, shrink a loop count until it no longer fails, add a Sleep to a flaky case instead of fixing the race,
or register a probe that reports Asan into the suite (it will be counted as FAILED).

## 8. Prefer white-box analysis

Read the code and locate the problem first, then write a test to confirm the hypothesis. The reverse (swing tests at random first, and locate by crashes) is very inefficient in this repository:
an exit-time Asan report is always only three lines, `perf` is unavailable, and gdb disturbs timing.
What actually works is white-box observation such as "print the address and the count", plus reasoning against the source.

## 9. Checklist before you commit

```text
□ Every return value is received (`ECode` / `sscanf` / `fclose` / `Read*` / `Write*` / `pthread_*`)
□ Local variables were given initial values
□ Resources on early-return paths were given back (FILE*, locks, references)
□ No type-punning read of a UUID or a struct (use memcpy)
□ "Count" and "bytes" are kept apart (Triple::mSize is the element count)
□ No new global lock / pool / static singleton was added; a newly added static considers initialization order and destruction order
□ Lazy initialization uses an atomic flag, and the release store is written after the last step
□ A newly added cross-library symbol is marked COM_PUBLIC
□ The hot path has no added log / extra metadata query / extra allocation
□ The new test is registered in CMakeLists, has been run once, and fails on the code without the fix
□ The same pattern has been searched across the whole tree (§5)
□ Suite: run at least once on the aubsan tree (177 binaries / 174 passed / 0 failed / 2 skipped is the baseline)
```

## 10. A performance change must have evidence

```text
① First have a bench that can be repeated (test/bench; see performance.md §1)
② First measure the "before the change" numbers
③ Before measuring, Logger::SetLevel(0) — otherwise what you measure is the cost of logging
④ Do not change semantics in order to go faster (`mHotCode` was changed back and forth wrongly twice on this point — `design-decisions.md` §15)
⑤ Do not drop a correctness check in order to go faster (before the change, first settle this: does the answer of those skipped checks depend on this particular call, or not)
⑥ Do not give up visibility / export in order to go faster
```

## 11. After the change

```text
· Commit granularity: one "fix" is one commit (siblings changed together count as one). A test may be its own commit, but do not mix unrelated things
· Write the commit message in Chinese. State clearly: what it looked like before the change (paste the output) / the evidence / what was fixed / how the added case guards it
· If this time you stepped into a new pit, rejected an approach, or found that this document is wrong — update the corresponding file under docs/ai/ while you are here.
  The value of this document is that it stays correct. If it is wrong and is not updated, it is worse than not having it.
· After the update, do the "newcomer self-check" once more (`README.md` §8): can a person who reads only `docs/ai/` understand this.
```
