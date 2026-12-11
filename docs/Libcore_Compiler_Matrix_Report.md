# COMO Libcore Compiler and Optimization-Level Cross-Check Report (phase 2 · priority 8)

State: **Current** (first batch: one full-suite run each on three new builds, gcc -O2 / gcc -O3 / clang; caught 1 UB and 1 configuration defect)

- Subject: HEAD `d4fb020a` plus this round's fixes (working tree, not committed)
- New build targets: `como_linux_x64_o2`, `como_linux_x64_o3`, `como_linux_x64_clang`
- Criterion: the same cases must have 0 failures on every tree; any difference is classified first as "UB" or "an implementation assumption"

---

## 1. One thing fixed first: the shipping build claims -Os and is actually -O3 (B319)

Before the fix, `out/target/como.linux.x64.rls/libcore/src/CMakeFiles/libcore.dir/flags.make`:

```text
CXX_FLAGS = ... -fvisibility=hidden -Os -O3 -DNDEBUG
```

The toolchain file writes the optimization level into `CMAKE_CXX_FLAGS`, and `CMAKE_BUILD_TYPE=Release` then appends
`CMAKE_CXX_FLAGS_RELEASE` (`-O3 -DNDEBUG`) after it. gcc takes the last one, so `-Os` is a dead flag.

Minimal reproduction (the same piece of code):

```text
$ g++ -O3 -DNDEBUG -S d.cpp -o b.s
$ g++ -Os -O3 -DNDEBUG -S d.cpp -o a.s
$ cmp a.s b.s   ->  identical (-Os has no effect)
$ g++ -Os -DNDEBUG -S d.cpp -o c.s
$ cmp c.s b.s   ->  different (-Os used alone does have an effect)
```

Fix: the optimization level is written in only one place (`COMO_OPT_FLAG`; rls defaults to `-O3`, the same level it effectively had),
and `CMAKE_*_FLAGS_RELEASE` keeps only `-DNDEBUG`. After the change, `flags.make` is
`... -fvisibility=hidden -O3 -DNDEBUG`, **with only one -O**.

Criterion: a full-suite re-run of rls is identical to before the change (263 binaries / 261 passed / 0 failed / 2 skipped / 4157 cases),
which shows this change does not alter the generated code.

## 2. Matrix and results

| Build | Compiler | Optimization level | Directory | Full-suite result |
|---|---|---|---|---|
| `como_linux_x64` | gcc 11.4 | -O3 (after the correction) | `out/target/como.linux.x64.rls` | **263 / 261 passed / 0 failed / 2 skipped / 4157 cases** |
| `como_linux_x64_o2` | gcc 11.4 | -O2 | `...rls.o2` | **263 / 261 / 0 / 2 / 4157** |
| `como_linux_x64_clang` | clang 14 | -O3 | `...rls.clang` | **263 / 261 / 0 / 2 / 4157** |
| `como_linux_x64_aubsan` | gcc 11.4 | -O0 + ASan/UBSan | `...dbg.address-undefined` | 261 / 259 / 0 / 2 / 4159 (excluding two probes that time out under ASan), 0 reports |

Conclusion: **three optimization levels / two compilers answer identically across the whole suite** (case count, pass count, and failure count match item by item).
This says the existing cases do not hit behavior that is "sensitive to the optimization level" or "different across compilers", and that this code is
currently stable on both dimensions. Whether any UB remains is a separate question (see below).

## 3. A real problem caught on the compiler dimension (B320)

The first full clang 14 build reported 6 sites in `como/runtime/rpc/ZeroMQ/CZMQChannel.cpp` and
`servicemanager/exe/linux/RpcOverZeroMQ.cpp`:

```text
error: cannot pass object of non-trivial type 'como::String' through variadic
function; call will abort at runtime [-Wnon-pod-varargs]
```

All six are of the form `Logger::E(tag, "... endpoint: %s", mServerName)`.

**Under gcc this is not "fine"; it has "always printed the wrong thing"**: a minimal reproduction with a non-trivial type of the same shape
gets only a `-Wformat` warning from gcc. At run time it reads, as a string, the address that was passed as an invisible reference,
and what it prints is garbage:

```text
$ g++ -O2 vp.cpp && ./vpg | cat -v
[^DM-0e^]M-sd]
```

That is, these six error logs have always been broken (they are reached only when a ZMQ socket fails or a bad service name is received,
so they are not visible in normal operation). The fix is to change the argument to `.string()`, at all six sites.

Criterion: the full clang build had 6 errors before the fix and 0 after; the full-suite results of the clang tree and the gcc tree are identical.

### 3.1 Tried and not kept: a format attribute on Logger

After adding
`__attribute__((format(printf, 2, 3)))` / `(printf, 3, 4)` to `Logger::D/E/V/W` and `Log(level, tag, format, ...)`, gcc reported **904**
`-Wformat` diagnostics at once. Most are `%d` against `como::TypeKind` and `%ld` against `como::Long` (`long long`).
They are real variadic type mismatches, but the volume is too large and belongs to another batch: either change them one by one to `%lld` /
an explicit cast, or unify them behind a macro first. This round kept only the six `String` fixes. The attribute is recorded in
the B320 entry of known-issues as the entry point of the next batch.

## 4. Environment facts (they will be met again)

1. **The first `make` on a cold tree fails on `test/bench/libcore.cpp` (Error 255)**: the interface code cdlc generates for
   bench has to read `$BIN_PATH/libcore.so`, and a cold tree has not produced it yet. Running `make` once more succeeds.
2. **A fresh `cmake .` must carry `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable`**, otherwise the ZeroMQ sources are
   dropped from the build, `comort.so` falls from 1.7 MB to 644 KB, the service does not come up, and the whole RPC stage reports
   "did not come up" (I hit this once this round; it recovered after reconfigure and rebuild). How to tell:
   `nm -D comort.so | grep -ci zmq` (a healthy build is four digits).
3. clang 14 treats `-Wnon-pod-varargs` as an **error**, so it is the fastest way to find this family of defects;
   on the gcc side the only way to see it is `-Wformat` plus `__attribute__((format))`.
4. The `-O2` and `-O3` trees have exactly the same case count (4157), so "the case counts differ" cannot be used as a criterion of an optimization-level difference.
   Look at the specific failing items.

## 5. What was not done

| Item | Reason |
|---|---|
| `-Os` build | The target is ready (`COMO_OPT=-Os`); this round did not run it. The difference between `-Os` and `-O3` is mainly size |
| aarch64 / riscv64 / x32 / aarch32 | Needs a cross toolchain and real hardware or an emulator. This round did only the host x64 |
| ThinLTO | Needs a change to the link (`-flto`). This round finished the "compiler × optimization level" layer first |
| MSan (uninitialized reads) | Every dependency (including libstdc++) has to be built with MSan. This machine does not have that |
| Trimming clang's `-Weverything` | Take only `-Wnon-pod-varargs` for now (it is UB). Do not bring in a large set of style warnings |

## 6. Conclusions

- The optimization-level and compiler dimensions **show no behavioral difference** (three full-suite results are identical);
- the compiler cross-check still caught one real UB (B320, six sites), and it also exposed the consequence that "under gcc the logs have always printed the wrong thing",
  which nobody had seen;
- the shipping build's optimization-level claim was corrected along the way (B319). "What level this tree is" can now be answered directly from the flags.
