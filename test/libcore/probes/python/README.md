# Probe Python tools (retained from Bug Hunting sessions)

These are the scan, mutation, and fix scripts used across the bug-mining batches B188–B202. They were checked in together with the probe directory, for reproduction and for review. The scripts were written at the time of the sessions; the absolute paths in them (the repository root, the output tree, the backup directory) have to be adjusted for this machine. Each script's purpose, the corresponding bug number, and the criterion are in the B table of `docs/ai/known-issues.md` and in the chronicle of `docs/libcore/jsr166_tests_migration.md`.

## Scanners

| Script | Purpose | Corresponds to |
|---|---|---|
| `scan_nullparam.py` | Scan for "an interface-pointer parameter is not checked for null, and a getter's return value is used as an object" — output a candidate list (310 entries; fixing 13 places is B189) | B189 |
| `misra_scan.py` | A MISRA scan for "one statement per line" (strings and comments blanked out, parenthesis depth, each line judged on its own) | the formatting batch |
| `fix_comod_all.py` | A whole-library scan for the `while (X->HasNext(v), v)` comma walk (a locator for the B194/B195 family) | B194/B195 |

## Mutation scripts (checking that a criterion is valid)

The pattern of each script: back up the source file → strip the guard (or reintroduce the defect) → rebuild → run the criterion → restore → check against the baseline. **Restoration is always a cp of the backup (git checkout cannot be used; it would also roll back fixes that have not been committed)**; the build must go through `source build/envsetup.sh` (cdlc needs it).

| Script | Guard that is stripped | Criterion |
|---|---|---|
| `mut189.py` | the three forms of the null check (Add/ContainsValue/ChoiceFormat) | nullprobe, 8 cases |
| `mut190.py` | both halves of the LTQ fix | the family's tail-clearing cases |
| `mut192.py` | StringFactory's Decode answer, and the empty-buffer guard | testCharsetCoder |
| `mut193.py` | the propagation chain of Append/ToString | testVector |
| `mut194.py` | AbstractCollection's walk guard | testCollections |

## Fixers (applied mechanically, in bulk)

| Script | Purpose |
|---|---|
| `misra_fix.py` | Split "more than one statement on one line" according to the scan list (183 places; back up first, and put the semicolons back) |
| `fix_comod.py` | Rewrite the comma walk of a single file (the pattern of asking again at the start of the body) |
| `fix_comod_all.py` | Rewrite 57 comma walks across the whole library (B195; the header line must be a real replacement. The first version of the B195 batch only inserted a re-ask at the start of the body, and the condition was still there — a second grep scan caught it) |

## soak build helpers

| Script | Purpose |
|---|---|
| `add_rounds.py` | An injection script that inserts three kinds of rounds into `comoConcurrentSoak` (an archive of how the B201 batch was built) |
| `move_rounds.py` | A scope fix that moves the round functions from inside a function body up to the top level (the same batch) |

## Where they point

The scripts refer, by default, to:
- the repository root: `/home/xilong/como/como`
- the build output: `out/target/como.linux.x64.rls` (or `.dbg.address-undefined`)
- backups and lists: `/home/xilong/hd8t/tmp/nullcheck/` (a temporary directory from the session; what was archived into the repository along with it is only the script bodies in this directory)

The minimal reproduction programs on the C++ side (`ltq_repro.cpp`, `sq_repro.cpp`, and so on) are C++ sources, and they stay in the session directory; the essentials of how they are put together are already written into the chronicle entries.
