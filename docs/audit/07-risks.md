# Remaining Risks and Follow-up Recommendations

## Remaining risks

1. **Semantic divergence of static utilities with no channel** (model limitation, recorded): Objects::Equals/GetHashCode/
   ToString, Arrays::BinarySearch0(Object[]) (answers SEGV rather than NPE for a null element),
   FieldPosition::MatchesField, Arrays::GetHashCode(Object[]), TimerTask::Run.
   Risk: a caller that depends on Java semantics (exception propagation) silently receives a "negative/garbage" answer.
   Recommendation: if a CDL-level redesign is done later, add ECode+out signatures for these static surfaces, or open a provokes design discussion.
2. **Timer has no failure channel**: a task "failure" continues silently. Recommendation: state this in the documentation; or add an overridable
   OnFailure hook on TimerTask (do not change the Run signature).
3. **Modules not differentially tested**: Scanner, the deep parts of NativeDecimalFormat/ICU, BigInteger/BigDecimal
   (native), and extreme shapes of the NIO Buffer family. Risk: unknown; continue with the three main lines of this audit.
4. **B59 UAF (historical leftover)**: the probabilistic crash is not closed. It does not intersect the modules of this audit and remains in known-issues.
5. **Timer coverage has just started**: 9 cases pin the contract; timing precision, multi-task contention, and the Cancel-versus-running race can go deeper.

6. **B287 (fixed, 2026-11-12)**: after concurrent Put+Remove, ConcurrentHashMap
   `GetSize()` is 1–3 larger than what can actually be asked for. The cause is that `Transfer`, when the bucket head re-read after taking the lock fails,
   wrote `advance = true`, and the outer `--i` skipped a bucket that **had not been moved**. At publication the old table still held it,
   and it was released with the old table, so the whole bucket's key-value pairs disappeared. Changed to `continue;` (i does not move; the next round re-reads).
   Criterion: before the change, 4 replicas × 60 rounds failed on 12–18 rounds; after the change, 0 rounds.
   Lesson: for a concurrent container, the "advance" flag and "this unit is finished" are two different facts. Do not express both with one variable.

## Recommendations (engineering)

1. **Baseline (final state on 2026-11-10)**: release full suite 248 binaries / 247 passed /
   0 failed / 8 skipped / 4022 cases with zero failures (the audit series added +43 criteria in total:
   3948→3988; three new directories testTimer/testScanner/testPermissions,
   testSequenceInputStream 5→8, the two hash suites 69→70 and 52→53, primality 70→71, Math 24→29, 29→30, scaling 30→31, Scanner 5→6).
   The leftover list is fully closed (ASan evidence for B59, the five injection paths cleared to zero). The only open items
   are two CDL design-level extensions (IsStatic of B240, and the hostname constructor variant of InetSocketAddress).
1. **Criterion discipline is written down**: criteria first, a before-fix control that is measured red, mutation/differential proof of detection power,
   and "inconsistency within our own code" and "branch-threshold reachability" computed before writing. Recommended as the standard flow for reviewing a new module
   (the template is the per-batch chronicle in docs/libcore/jsr166_tests_migration.md).
2. **Suite environment**: the shell that starts the suite must not carry leftover env from another tree (LD_PRELOAD/ASAN_OPTIONS/
   LIB_PATH/LD_LIBRARY_PATH). The `Build dir` line in the log header is the first criterion; a disappearing dbus unique name is an
   environmental failure. Clear the leftover and re-run that case alone to confirm.
3. **Generator**: the A/B method for cdlc changes (generate once with the old binary and once with the new, normalize embedded paths, then diff file by file)
   has been shown to narrow the blast radius to a single file. Keep it as the standard control for cdlc batches.
4. **Regression baseline**: currently 248/247/0/8 skipped/3991 (measured after B267). **Environment difference**: if `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable` is not set at configure time, or `external/libzmq` is not built, the 5 cases of `testMonitorDBusCli` are not included, and the measured total is **4000** (246 passed / 0 failed). **B276**: `testConcurrentHashMap` crashes intermittently (4/8 under parallel repeat). A crashed round under-counts by 51 cases (3949 has been observed), so read `Failed` before the total — both numbers are correct. Look at that line before comparing against the baseline. Each later batch's +N should map, line by line, to a new criterion.
