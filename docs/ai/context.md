# context.md — all of the machine context an AI needs to start on COMO

Something read and not verified is a guess. Every command in this document has been verified on this machine (Linux x86_64 / an Ubuntu family).

---

## 1. Build targets and configurations

Each `como_*` function in `build/envsetup.sh` is a target. **They change the current working directory**, so the order must be:

```sh
cd /home/xilong/como/como
source build/envsetup.sh
como_linux_x64              # or one of the ones below; this exports OUT_PATH / LIB_PATH / ...
echo "$OUT_PATH"            # out/target/...
```

| Target function | VERSION | Tree directory | Notes |
|---|---|---|---|
| `como_linux_x64` | **rls** (the default!) | `out/target/como.linux.x64.rls` | Shipping form: O2 + `-fvisibility=hidden` |
| `como_linux_x64_asan` | dbg | `…x64.dbg.address` | ASan |
| `como_linux_x64_aubsan` | dbg | `…x64.dbg.address-undefined` | ASan+UBSan, **the daily default** |
| `como_linux_x64_tsan` | dbg | `…x64.dbg.thread` | TSan. It runs only under `setarch x86_64 -R` |
| `como_linux_x64_cov` | dbg | `…x64.dbg.cov` | Coverage |
| `como_linux_x64_aubsan_fs` | dbg | `…x64.dbg.address-undefined.fs` | `COMO_FUNCTION_SAFETY` is on |
| `comotools` | host | `$HOST_OUT_PATH` | Builds cdlc itself |

> **The default target is release**: building without calling any `como_*()` produces a `VERSION=rls` tree.
> And that tree has `-fvisibility=hidden`. Any class used across libraries must be `class COM_PUBLIC X`.

### The standard build

```sh
source build/envsetup.sh
como_linux_x64_aubsan                       # settle the tree first
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable    # ZeroMQ source; do not leave it out
export COMO_WITH_STRESS_TEST=enable             # stress / soak
cd "$OUT_PATH"
cmake .                                     # the first time, use the full command with -DCMAKE_TOOLCHAIN_FILE; an incremental cmake . is enough
make -j16 -k
```

**`RPC_OVER_ZeroMQ_SUPPORT_Enable` is read by `$ENV{}` at configure time. It is not stored in the cache.**
On a tree that was configured without it, `make` drops the ZeroMQ source out of the build, `comort.so` loses `CZMQUtils::CzmqProxy`,
and the symptom is that `servicemanager` fails to start with `undefined symbol: zmq_getsockopt`, and the whole rpc section goes red.
The fix: `export` it, then run `cmake .` again, then `make` (**you must re-run cmake. make alone is not enough**).

## 2. Running tests

```sh
# Full regression (run it from the repository root; the script has relative paths)
./tools/runAllTests.sh -t como_linux_x64_aubsan -s -o /tmp/regr$$
```

* `-t` **defaults to `como_linux_x64` (release)**. Only a different tree name scans a different tree.
* `-s` = skip the build (run only), `-f <grep>` = run only a matching section (`-f "rpc|monitor"` is very useful), `-x <grep>` = exclude, `-R` = without the rpc section, `-T` is the timeout (default 900 s).
* The rpc section starts servicemanager → service → client **by itself**. So a **hand-run** ZMQ/dbus client going entirely red is normal (there is no server). Do not treat that as a regression.

### Running one binary by hand

```sh
source build/envsetup.sh; como_linux_x64_aubsan; cd "$OUT_PATH"
export LD_LIBRARY_PATH="$PWD:$PWD/system:$PWD/como/runtime"
export ASAN_OPTIONS=detect_odr_violation=0:detect_leaks=0
./test/runtime/util/testCircleBuffer
./test/bug_hunting/soak/testBugHuntSoak --duration 240     # some tests read argv
```

* `source envsetup.sh` is not optional: it exports `LIB_PATH=$BIN_PATH`.
  Without it, `CBootClassLoader::InitComponentPath` falls back to `getcwd()`, and every case then says
  `Cannot find "libcore.so" component`. The first como thread SEGVs in
  `Thread::Init → parent->GetThreadGroup`. **It looks very much like you broke it yourself. It has nothing to do with the change.**
* A test that needs servicemanager: `setsid nohup ./servicemanager/exe/linux/servicemanager &` (it must carry the `ASAN_OPTIONS` above, or it dies of an odr-violation).
  Kill it before you run the suite: a servicemanager the script does not control steals load, makes that batch of slow libcore tests TIMEOUT, and leaks CPU (one once ate 7 hours of CPU).
* **A stale process holds the port**: a `testRPCZmqSrvSpeed` / `testRPCSrv` left behind by a hand measurement fails the whole rpc section,
  and the error disguises itself as "service resolution failed, `ASSERT_EQ(NOERROR, ec)`". `pkill -f` once before you run the suite.

## 3. The TSan tree

A TSan binary will not start under ASLR (`FATAL: ThreadSanitizer: unexpected memory mapping`):

```sh
setarch x86_64 -R ./tools/runAllTests.sh -t como_linux_x64_tsan -s -o /tmp/tsan$$
```

The script exports `TSAN_OPTIONS=halt_on_error=0:log_path=/tmp/como_tsan`: **a case that is entirely green is still recorded as `[FAILED]` (rc=66)**.
Look at the "N passed / M failed" line. Do not look at the PASS/FAIL verdict. Race reports are in `/tmp/como_tsan.<pid>`. There are dozens of pre-existing races in there.

## 4. A cdlc change

If you change `como/tools/cdlc/codegen/CodeGenerator.cpp`, you must rebuild the host compiler. Otherwise the generated code does not change:

```sh
source build/envsetup.sh; comotools; cd "$HOST_OUT_PATH" && make -j16 cdlc
cp "$HOST_OUT_PATH"/.../cdlc tools/x64/cdlc    # overwrite the prebuilt product
touch test/.../*.cdl */*.cdl; cd "$OUT_PATH" && cmake . && make -j16 -k
```

`cmake` expands `$ENV{CDLC}` at configure time. Also, cdlc's `add_custom_command` is missing `DEPENDS` in most places,
so changing a `.cdl` often does not regenerate the metadata (one site has been fixed; the others are probably the same) — when a test cannot show the change, suspect this first.

Everywhere the metadata has an "index" (`MetaCoclass::mInterfaceIndexes`, `MetaNamespace::mInterfaceIndexes`,
`MetaInterface::mNestedInterfaceIndexes`) it was written by `Module::IndexOf`, which answers **-1** for "not in this module" —
not 0, and not "absent". Always take an interface through `CodeGenerator::Emitter::InterfaceAt()` / `ClassObjectInterfaceOf()`.
Do not write `mInterfaces[...]` yourself (known-issues B20: cdlc crashed because of this).

## 5. Ways to observe (used more often than gdb)

| What you want to ask | How |
|---|---|
| How many threads the process still has | `ls /proc/self/task \| wc -l` (better than counting log lines: that log line is often outside the loop) |
| Whether FDs leaked | `ls /proc/self/fd \| wc -l`, compared before and after |
| CPU per thread | the before/after difference of utime+stime in `/proc/<pid>/task/<tid>/stat` |
| This process's memory | `VmRSS:` / `VmSize:` in `/proc/self/status` (**find them by name**, not by line number: on this machine lines 13/17 are `NStgid`/`Kthread`. The old memory-statistics bug came from exactly that) |
| What is still running at exit time | count the numbers above in a place that runs only after statics are destroyed: the destructor of a guard object placed in the same TU, declared after the static under test (an `atexit` handler will not do; it finishes before the library's static destructors) |

**Before you measure anything, confirm that the process under test actually built that thing**: `servicemanager` never builds a ZMQ pool, so measuring "whether pool threads spin while idle" on it is bound to read 0. To measure that, use `testRPCSrv` (and it must be started from COMO_ROOT, or you get `Cannot find RPCTestUnit.so`).

## 6. Common failures → the real cause

| Symptom | The real cause |
|---|---|
| `Cannot find "libcore.so" component` / a thread SEGVs in `Thread::Init` | `source envsetup.sh` was not run → there is no `LIB_PATH` |
| `undefined symbol: zmq_getsockopt` / `<srv> did not come up` | the ZMQ switch was not exported when cmake ran |
| A hand-run ZMQ client produces a pile of `ASSERT_EQ(NOERROR, ec)` | servicemanager or the service is not up, or an old process holds the port |
| A batch of libcore tests fail (other than `Cannot find "libcore.so"`) | pre-existing on the release tree: suspected ICU data problem. The test loads the libcore.so under `bin/target` |
| Some libcore test TIMEOUT(900 s) | load. A hand run is often 0.04 s. First check whether a leftover servicemanager is still there |
| Exit-time `Context was terminated` teardown ERROR | pre-existing ZMQ exit-time noise |
| The suite reports `(0 cases)`, and the total case count suddenly drops | see the next item |

### The case total is falsified by ZMQ's DEBUG log

On a tree where ZMQ is enabled, a runtime worker thread writes DEBUG logs to stdout, and they get inserted into gtest's summary line
(`[==========] D/[S ... CzmqRecvMsg timed out`). The script's regular expression cannot match `[  PASSED  ] N tests`.
When you compare case totals across rounds, first confirm that the two trees have the same ZMQ configuration. The three numbers `binaries / passed / failed` are unaffected.

## 7. What counts as "the regression passed"

The recent baseline on this machine (aubsan tree, ZMQ on): **177 binaries / 174 passed / 0 failed / 2 skipped**.
TIMEOUT and the occasional libcore failure must be compared with the baseline character by character. Do not see red and assume you broke it.
The release tree has its own list of pre-existing failures (`known-issues.md`). The standard there is also "the set of failures is the same before and after the change".
