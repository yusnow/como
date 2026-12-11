# Concurrency Correctness Test Report

## Long-run baseline (current HEAD, 2026-11-08)

- `comoConcurrentSoak` (release tree): 5 seeds (20261099/20261018/424242/555001/90210)
  ×300s — all rc=0, `lost from maps 0`, zero crashes, zero ASan reports.
- The semantic criterion of that soak is `lost from maps` (a successful put that cannot be got is counted), alongside ASan reports.

## Concurrency conclusions of this audit series

- No regression on top of the CHM/CLQ silent-reclamation lineage (559ee1ce, 8488f333, 23d5bae8, b34a8b05, ac8c62da,
  b6fd836c, 436c9f13). This audit round did not touch the locking paths of the concurrent data structures.
- Reference-count concurrency criteria (AutoPtr copy/release crossing, REFCOUNT_ADD/RELEASE crossing) are green on both TSan trees
  (B236 series). **A concurrency criterion must also first ask "does the contract allow this operation"**: the second B236 criterion
  used to Release a reference it did not hold, as a random walk. It counts only after that was corrected.
- Lock-surface review of Observable/Timer: AutoLock covers every state read and write, and notification happens on a snapshot outside the lock,
  matching Java.

## Known concurrency shapes (not reopened in this series)

- The pre-existing singleton race set on the TSan tree (dozens of them; under halt_on_error=0, case counts are read per binary).
- Timed "will wait" methods get picked by a random probe and hang. The probe side already skips them via WaitsForAnotherThread.

## Long-run stress (30 minutes, runStressTest.sh, 2026-11-09)

- Result PASS: RSS of the client/service/servicemanager is flat (34→37MB),
  threads 6→6, fds/sockets return to the original values, zero crashes and zero errors.
- **One hazard in the tooling was fixed along the way**: when the stress script reconfigures cmake it used
  `make help` to find subdirectory targets and back-fill the ZeroMQ switch (it never hits). When the environment does not carry
  the switch, comort's ZMQ is stripped silently and servicemanager cannot answer. The guard now reads
  the ZeroMQ trace in `comort.dir/build.make`. After the fix, a no-switch environment was re-run once
  and passed (tools/runStressTest.sh, chronicle entry of the same day).

## Evidence round update (2026-11-09, batches 16–19)

- **B59 book closed**: aubsan-tree soak, 2 seeds ×300s, all rc=0, zero ASan reports,
  lost from maps 0 (paired with the release 5×300s baseline).
- **B257 fixed**: the "one-sided rendezvous" on the Exchanger deadline branch (the same family,
  SynchronousQueue/LinkedTransferQueue, was already fixed; Exchanger was missed). Criterion:
  before the fix, 1 red in 3 runs; in the fixed state, 5 runs all green.
- **B259 fixed**: the DelayQueue deadline is no longer the last word on queue contents
  (Java's peek→delay→nanos loop order). The PriorityBlockingQueue sibling
  reviewed clean.
- **TSan evidence leg filled in**: with detect_deadlocks=0 the soak ran the full 300s. Logic
  is all zero, zero UAF. The report family is fully classified into three kinds (destruction-time modeling artifact, stack-slot alias plus
  stack coloring, setarch -R interaction disorder — the latter two were settled by a pure-std independent reproduction:
  cvany_repro/exch_repro reproduce the report shape verbatim with zero COMO involvement).
  **Zero true races**.
- **Timeout-branch family check closed**: the "check whether it is already satisfied first" shape covers all five sites in the concurrent classes
  (SynchronousQueue/LinkedTransferQueue/Exchanger/DelayQueue/
  PriorityBlockingQueue — three fixed, two verified clean).

## Observed environment facts (read these first when interpreting a red suite)

- A dbus unique name can be reclaimed by the bus under load (testBugHuntRPC occasionally red on three cases; a single run is all green).
- An LD_PRELOAD=libasan leftover in a reused shell kills the release servicemanager with
  "ASan runtime does not come first", and 5 binaries come out 0/0 with it.
- The suite's default tree for `-t` depends on the launching shell's environment. After operating across trees, always read the `Build dir` line in the log header.
