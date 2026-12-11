# COMO Libcore Full Quality Audit (2026-11)

Task: code review, semantic-consistency checks, white-box tests, memory safety, concurrency and random tests, long-run stress.

- 01 Code audit report
- 02 Android semantic-consistency report
- 03 White-box test coverage
- 04 Memory safety and lifetime
- 05 Concurrency correctness
- 06 Defect list and fix record
- 07 Remaining risks and follow-up recommendations

Record: `docs/ai/known-issues.md` (B241–B255 and earlier),
`docs/libcore/jsr166_tests_migration.md` chronicle (per-batch facts and criteria).
Baseline: release full suite 248 binaries / 246 passed / 0 failed / 8 skipped / 4000 cases with zero failures (the 5 RPC cases are not included; see item 4 of 07);
soak 5 seeds ×300s, all rc=0, lost from maps 0.
