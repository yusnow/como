# testing.md — the test system and the quality requirements

State: **Current**.

---

## 1. The test tree

```text
test/libcore/       behavior tests of the libcore API (organized by package: como/core/byte, como/core/float …)
test/runtime/       behavior tests of the Runtime: array / string / reflection / rpc / util / mutex …
test/bug_hunting/   guard cases built for "a concrete bug that has been fixed": monitor / reflect / rpcproto / parcel / uuid /
                    collections / concurrency / core / lifecycle / load / metadata / nio / parse /
                    soak / zeromq / invokepool …
test/stress/        a large-stress driver (usage is in docs/StressTest.md)
test/bench/         performance measurement (the suite does not run it: the name does not start with test)
test/compiler*      tests related to the CDL compiler
```

**How to run them**: `context.md` §2.

## 2. How to register a new gtest binary

Add one group in the existing shape of `test/runtime/util/CMakeLists.txt`:

```cmake
set(SOURCES15
    testCpuCoreUtils.cpp
)

add_executable(testCpuCoreUtils
    ${SOURCES15})

target_link_libraries(testCpuCoreUtils comort.so ${GTEST_LIBS})
target_include_directories(testCpuCoreUtils
    PRIVATE ${PROJECT_DIR}/como/runtime/monitor)     # when a Runtime-internal header is needed
add_dependencies(testCpuCoreUtils comort gtest gtest_main)

COPY(testCpuCoreUtils ${UTIL_OBJ_DIR}/testCpuCoreUtils ${BIN_DIR})
```

Something such as `test/test/CMakeLists.txt` `add_subdirectory`s it in. `runAllTests.sh` scans under `${OUT_PATH}/test` by `-name 'test*'`.

## 3. The case-naming convention

Recent accumulation has formed a **convention worth continuing**: a case name is one complete English statement, saying clearly "under what condition, what should happen":

```text
WhateverIsWrittenComesBackInThatOrder                        what was written comes back as it was
NothingInItIsNothingToGiveUp                                 when there is nothing, there is nothing that can be given up
WhatManyThreadsWriteComesOutInTheOrderEachOfThemWroteIt      what many threads each wrote comes out, each in the order it wrote it
AMonitorLeftBehindByAThreadThatIsGoneIsGivenToTheNextCaller   a monitor left behind by a thread that has died is given to the next waiter
AServiceIsStillThereAfterACallerHasLetGoOfIt                  after one caller has let go of the service, the service is still there
```

What is better about this than `testWrite` / `testRead`: when it fails, reading the `[  FAILED  ]` line is enough to know which semantic contract was broken. Write a new case this way.

## 4. The quality requirement: what a bug's guard case must cover

Do not cover only the happy path. Walk this table at least once:

| Category | The concrete practice in this project |
|---|---|
| Boundary | an empty buffer / an empty array / an empty parcel / capacity 0, 1, 2, 3 |
| Error path | a file that cannot be opened, a pid that does not exist, a parcel whose read fails, a method that returns failure |
| Concurrency | many threads arrive at the same time; **and staggered arrival** (see §5.3) |
| Random combination | a differential reference model × several capacities × several thousand random steps; the seed is printed, and an environment variable is supported for reproduction |
| RPC | a hand-written packet fed to `stub->Invoke` (`rpc.md` §8); cross-process means starting servicemanager + service + client |
| A long run | `test/bug_hunting/soak` (configured with `--duration`) and `test/stress` |
| Resource leak | compare, before and after, the entry count of `/proc/self/fd` and the thread count of `/proc/self/task` |
| Stress | run N times in a row with many seeds; do not treat one pass as enough |

**Do not change the meaning of a test in order to make it pass** (this is the one most easily violated):
when some case has a false red, the right approach is first to confirm "is this red because the thing that was fixed got broken";
only after proving "this assertion itself cannot be judged with certainty" is the criterion changed, and the criterion must be changed so that it is more precise, not looser.

## 5. Techniques that work (this project has already used them, and they can be copied)

### 5.1 A differential reference model (far more reliable than asserting a concrete number)

Find a reference implementation simple enough that it cannot be wrong. Both run the same string of random actions, and every step compares **what was answered** and **the concrete contents**:

```text
CircleBuffer ↔ a "byte queue" model (the same capacity, the same "if it does not fit, drop the oldest" policy)
  · capacities 3/4/5/8/9/16/17/64/201/1000 × three thousand random steps each of Write/Read/DiscardedRead/Clear
  · the seed is printed, and it can be given from outside (CIRCLEBUFFER_SEED) — the person who sees a failure can reproduce the same pass immediately
```

A concurrent case must pick **one invariant that cannot be violated once the lock is held** as the criterion. Do not use a crash rate as the criterion:
the one `CircleBuffer` takes is "the number of bytes that come out is never more than the number of bytes that went in" (one byte that goes in comes out at most once;
giving way and clearing can only make it smaller, and they do not put a byte back) — this one cannot break while the lock is held.
**The boundary (measured)**: this guard holds only on a tree where `assert` is in effect. The release tree is `-DNDEBUG`,
`assert` is compiled out, and after the locks at these few places are removed the same case runs on the release tree and **passes 10/10** —
it cannot see this one. The evidence that can be reported was measured on the `como_linux_x64_aubsan` (dbg.address-undefined) tree:
before the change **8/10 abort** (`Assertion 'm_bFull' failed`), after the change 0/10 (about 37 million bytes in and
19 million out per round). After writing a concurrent case, verify what it can catch on the tree where assert is in effect.
"How long to hammer" is given from outside (`CIRCLEBUFFER_HAMMER_MS`, default 1200 ms): whether it is hit is decided only by time,
and the time one pass takes with a sanitizer is an entirely different matter.

The other way around, **not every added lock can pick out such an invariant**: when a lock is added to `isFull()` / `isEmpty()`, no criterion can be found
of the form "it necessarily holds with the lock, and necessarily does not hold without the lock" (both being true at the same moment is the only shape, and a bare read without the lock may not actually read a half),
and then one has to be honest — the case is only responsible for putting these two queries into the concurrent patrol as well (so that if they are changed in the future they still run under the same lock and are not missed),
the real basis is written in the class comment (every read of the four pieces of state takes the same lock), and a fake criterion that can pass must not be manufactured to fill in as evidence.

### 5.2 Compare against "the answer the system itself knows"

```text
GetProcMem / GetProcVirtualmem of CpuCoreUtils:
  the test process itself reads the number after VmRSS: / VmSize: in /proc/self/status, and compares it with the function's answer
  (memory changes between the two reads → half a body-width / 1 MB of jitter is allowed), and it asserts "virtual ≥ resident".
  This one caught the bug of "taking a field by line number": resident answers 0, and virtual answers a thread-group id.

GetProcCpuOccupy (utime..cstime of /proc/<pid>/stat):
  a process whose name contains spaces does not exist in this environment → **make one yourself**: after fork, the child does only
  prctl(PR_SET_NAME, "a b c d e f g h") (15 bytes, containing 7 spaces), busy-spins for one second to accumulate ticks,
  then nanosleeps and sleeps forever (the reading is frozen from then on, and two reads will not differ); the parent waits 2 seconds,
  and the test case itself reads its stat line once by the correct parse (skip to the last ')') and compares, allowing a difference of one tick.
  What can be called inside the child is very limited: do not touch gtest/streams/the heap. The parent collects it with an RAII reaper (kill + waitpid),
  otherwise an ASSERT failure's return leaves it in /proc.
  Evidence from before the change: the child's own line says 980 ms, and the function answers 41943950 ms (what was read is the process's flags).
```

### 5.3 Concurrency: staggered arrival, and do not use a crash as the criterion

```text
· 8 threads arrive together → they all see it unbuilt → they all go and queue → they never hit that window (the illusion of 12/12 all green)
  ⇒ thread t busy-waits another t*600 ns after it is released
· The criterion is written as "record how many times each method was rejected, and after the run ask once more on a single thread":
  only "rejected under concurrency, yet the single thread can answer" counts
  (libcore has 24 methods that cannot build a list in the first place; asserting failed==0 is a false red 100% of the time)
```

### 5.4 /proc is a free, ready-made instrument

```text
A crash rate is unreliable. A count is reliable:
  ls /proc/self/task | wc -l        whether the threads are still there
  ls /proc/self/fd   | wc -l        an FD leak
  /proc/<pid>/task/<tid>/stat       CPU per thread (the before/after difference of utime+stime)
Turn both "before the change / after the change" into these numbers, and only then draw a conclusion.
```

### 5.5 How something at exit time gets tested

```text
· Do the counting inside a guard object that is destroyed after the static (atexit will not do; it finishes before the library's static destructors)
· #explicit test registers with its own exit handler — it must be registered early enough
· Do not count on Asan to print a complete stack: a report at exit time is always only three lines
  (symbolize=0 / halt_on_error=0 / fast_unwind=1 / sleep_before_dying have all been tried. They do nothing. Do not try them again)
```

### 5.6 How to make one "write into a parcel" fail deterministically (2026-10-01)

```text
A parcel carries a small buffer of its own (MAX_BUFFER_SIZE=128). Only when a write does not fit does it ask "should it grow":
  ContinueWrite() takes desired and compares it with ComoConfig::MAX_SIZE_Parcel (default 4 MB). Past that, it refuses.
So manufacturing a deterministic write failure needs no IO and no mock:
  · Never allow growth for the whole pass: RAII sets ComoConfig::MAX_SIZE_Parcel to 0 (it is a global setting, and it must be restored in balance)
    → any Write* that crosses the built-in buffer fails; the header fits and an out-parameter does not, which hits the two paths separately, exactly.
  · Not even the header fits: then push SetDataPosition(ComoConfig::MAX_SIZE_Parcel) to the end
    (this value must be read out before setting 0, otherwise it is pushed to 0)
    → the first WriteInteger must grow, and so it fails.
The RAII class on the test side is called WithoutRoomToGrow (test/bug_hunting/rpcproto/main.cpp).

Two pits that have been stepped in (both turn the case into testing something else):
  · SetData of the request bytes into the parcel is itself one Write — the request packet must be built before "the remainder is taken away",
    otherwise what is obtained is not rc=0x80000002 but a stretch of failure that has nothing to do with it.
  · The thing used as the object is itself stateful: each token of a StringTokenizer is given out only once.
    "First call it once while there is room, as a comparison, then call it once when there is no room" must be changed to two objects of the same kind,
    otherwise the second ask gets NoSuchElement (0x80010900) rather than "the write did not hold".

Cases: RPCProto.AnAnswerThatHasNoRoomForItsBeginningIsNotHandedOver
       RPCProto.AnAnswerThatHasNoRoomForItsResultIsNotHandedOverEither
Before the change: ec=0x0 (NOERROR) and resParcel is non-empty — a half answer is still handed to the caller;
after the change: the failure is propagated and what the caller receives is an empty parcel (not a single byte is sent).
```

### 5.7 Make "the length an object reports of itself" disagree with "the contents it really has" (2026-10-02)

```text
A batch of bugs grows on the same shape: the code first obtains "how many there are", then walks out to find the nth, and never asks
"did the walk fail to find it". To press this class out stably, a way is needed to make these two numbers disagree, rather than bumping into it with a random value.

A text class in libcore gives a ready-made key: SetLength(n) lifts the length to n, and the extra is filled with NUL;
and NUL is exactly the stopping condition of every walk. So mCount says 10, and the bytes contain only 3 characters —
"looking for a position that does not exist" becomes something that happens deterministically, not a probability event.

  StringBuilder sb("abc"); sb.SetLength(10);
  sb.Delete(0, 5) / sb.Substring(1, 5)   →  the walk stops at the 4th

The criterion has to look at three things. Do not look only at whether it crashes:
  · Delete, before the fix, was ASAN negative-size-param (a length computed from two uninitialized pointers)
  · Substring, before the fix, was only "answered NOERROR and handed over text that does not exist" (the assertion FAILED).
    Its strlen going out of range happens only when the buffer happens to contain no NUL — it crashed once in a random stress run
  · Insert(Array<Char>, offset, len) is another independent cause (totalByteSize = should have been +=).
    It has to be hit with a character of "three bytes per character". A one-byte character makes the buffer just big enough, and falsely green

Cases: ReflectStressFault.{APlaceThatIsNotInTheTextIsAnsweredAndNotWalkedInto,
       WhatIsTakenOutOfATextThatIsNotAllThereIsAnswered, CharactersPutInAreAllGivenRoom}
```

### 5.8 After the generator is changed, how to make the whole tree actually replace the generated products (2026-10-03)

```text
cdlc's add_custom_command has no DEPENDS on the .cdl: change the generator, and nothing is regenerated.
And the generated products have a whole copy in each "directory that needs metadata" (libcore/src, system/entrypoint, each
test/<dir>, samples/...), 450~600 files per copy, about 60 thousand across the whole tree.
Deleting only a few "trigger files" buys a mixed tree of "some directories new, some directories old" — it compiles
(the call sites in the old directories are still the old spelling and the old signature), but what is tested is not the same thing: in front of the same libcore.so,
half the callers go in by the new signature and the other half go in by the old signature. That is exactly how call sites were missed in measurement
(ToArray(&objArray) in test/support, Arrays::CopyOf(..., &out) in collections).

The reliable method (do not save steps): delete the generated products of the whole tree and start again
  find out/target/<tree> -type f \( -name "_*.h" -o -name "_*.cpp" -o -name "como.*.h" \
       -o -name "como.*.cpp" -o -name "MetadataWrapper.cpp" -o -name "libcore.cpp" \) \
       -not -path "*/CMakeFiles/*" -delete
  cd $OUT_PATH && cmake . && make -j16 -k      # the first pass necessarily has errors. That is normal
  make -j16 -k                                 # the second pass

Why the first pass necessarily has errors: a mode-client directory is generated with -metadata-so bin/target/<config>/<Xxx>.so,
and that .so is installed only by the same pass of make — generation runs before compilation, so compilation starts
before the header has been generated: fatal error: como.demo.CFoo.h: No such file or directory. The second pass is fine
(if it really is not, run cdlc once by hand following the command in build.make).

The criterion does not look at "whether it compiled". It looks at whether the timestamps of the generated products are the same batch:
  find out/target/<tree>/libcore/src -maxdepth 1 -type f -printf "%TY-%Tm-%Td_%TH\n" \
       | sort | uniq -c | sort -rn
```
### 5.9 Make a service process "exit from main": 30 lines of LD_PRELOAD (2026-10-03)

A problem at exit time is the hardest to manufacture, because **the service process is stuck inside `CzmqProxy`, and there is nothing that can signal it**: giving it SIGTERM kills it directly,
and it does not go through static destruction (that is, it does not look at `__cxa_finalize`); and the service processes in the suite are all killed by `pkill`, so this class of bug
has never been tested.

Do not change that binary, and do not write a new test binary — `LD_PRELOAD` a small library that starts a thread inside a constructor, polls a flag file,
and `exit(0)`s when it sees it (`exit()` runs atexit and `_dl_fini`, while the runtime's manager / handler threads
are still alive, which is exactly the shape of the crash site; `_exit()` will not do):

```c
static void* WaitForTheFlagAndThenLeave(void*) {
    while (0 != access("/tmp/stop_now", F_OK)) usleep(20 * 1000);
    exit(0);
}
__attribute__((constructor)) static void Install(void) {
    pthread_t t; pthread_create(&t, NULL, WaitForTheFlagAndThenLeave, NULL); pthread_detach(t);
}
```

    gcc -shared -fPIC -o /tmp/stopper.so /tmp/stopper.c -lpthread
    LD_PRELOAD="$(gcc -print-file-name=libasan.so):/tmp/stopper.so" <service> &   # libasan has to come first
    <the client calls in a loop> ; touch /tmp/stop_now

The script (a two-process site, 10~20 rounds): `/home/xilong/hd8t/tmp/como-probe/teardown_probe.sh` (temporary files all go in
`/home/xilong/hd8t/tmp`. Do not put them in `/tmp`). The criterion is **the service process's own exit code and the number of
Asan reports in its output**, not a crash rate. Two pits: (1) the client loop never entered even once because the stop-flag file was written in front of the loop
(`until [ -f flag ]` is what is right) — first confirm that the server log contains `Invoke Me`, otherwise what is measured is an empty site;
(2) the service process must use the `servicemanager` of the same tree, and it is another process. After `libservicemanager.so` is changed, it has to be restarted.

The value of this probe is "what is still running at exit is the runtime itself": the one in `test/bug_hunting/zmqpool` has been proved to measure
its own feeder thread (after the feeder is stopped at exit, 0/12). What was measured with this one is B21 (10/10 certain, not a rate).

**From the evening of 2026-10-03 it is also the ruler for B5**: under HEAD, 30 rounds × 2 clients can produce 1 SEGV inside `__cxa_finalize`
(the shape agrees character for character; see known-issues B5) — this one could previously be hit only by luck. Three rules when using it to compare two versions:
(1) at least 30 rounds on each side. It comes out only 1~3 times. 10 rounds explain nothing;
(2) record the criterion by **type** (this SEGV / `attempting double-free` / "the service process does not exit" HANG / SIGABRT).
   Do not record only "how many times it crashed" — this round is how "one extra kind of SIGABRT from `elog_deinit()`" was seen, and it was seen by type;
(3) first confirm that it is not sensitive to "waiting a little longer inside the destructor": the comparison of the old code plus a dry wait of 20 ms inside `~Logger()` is 0/30,
   so when 5/30 was seen later, that change carries information. It is not "it waited a little longer".

### 5.10 Who is still running when which library is torn down: instrument `__cxa_finalize` (2026-10-03)

The probe in §5.9 answers "does it crash" (a rate). What exit time really has to ask is **one definite sentence**:
"at the moment `comort.so` has been torn down, how many threads are still running, and which static of this library is each of them waiting on".
Do not change the binary, and do not use gdb (the moment gdb attaches, the timing changes). `LD_PRELOAD` an instrumentation library is enough — it intercepts three symbols:

- **`__cxa_finalize(d)`**: `_dl_fini` calls it library by library (**C++ static destruction is run right here**, not
  on the atexit pass — this point was confirmed directly by the comparison below). The stub counts the threads once **before** calling the real one, and counts them once more **after**:
  the threads that disappear only "after" are the ones that "were still running inside this library when this library was torn down".
- **`pthread_create`**: every thread that comes out is `pthread_setname_np`'d to `cxw_N`.
  `dladdr(fn)` **cannot give a name** here — the runtime's thread entry is static inside a file, and it is not in the dynamic symbol table.
  The `fn` of all six threads is even the same address. So the only option is to number them and write the entry address into the log, and use `addr2line` afterwards.
- **`exit()`**: while there, record once the whole picture at the moment "exit has just been called".

Besides its name, each thread also reads `/proc/self/task/<tid>/syscall` (**which system call it is currently stuck in, and what the arguments are**):
`202 0x...46ec` is `futex`, `7` is `poll`, `232` is `epoll_wait`, `0` is `read`.
Then **turn this futex address into a symbol** — this step is what really recognizes who the thread is:

```bash
# the stub keeps /proc/self/maps when exit() runs; the rw segment of comort.so is
#   751edc56f000-751edca72000 rw-p 0096e000  .../comort.so
#   751edca72000-751edca82000 rw-p 00000000   (the anonymous segment right after it, the tail of .bss, still belongs to this library)
python3 -c "print(hex(0x751edca746ec - 0x751edbc00000))"     # → 0xe746ec
nm -nC .../comort.so | awk '... 0xe74c00 <= v <= 0xe75600'   # → it lands on ThreadPoolZmqActor::pthreadCond
```

Three pits: (1) the fd in `/proc/<tid>/syscall` is **a hexadecimal string** (`0x10`). It must be `strtoul(..,16)`
and then joined onto `/proc/self/fd/<n>`, otherwise `readlink` fails forever; (2) the thread that counts the threads **is itself in the table**
(it is stuck reading that syscall file). Do not treat it as a runtime thread; (3) the log is `O_APPEND`. `rm` it before each round starts.

**What was measured (all of it is definite, not a rate)**, the service process `testRPCZmqSrv` plus a client that keeps hitting it:

| Moment | Still running |
|---|---|
| `exit()` has just been called | main (poll), `cxw_1` (futex = `ThreadPoolZmqActor::pthreadCond`, that is the manager), `cxw_2` (poll, a 5 s timeout, that is handleMessage), `cxw_3` (futex = elog's `output_notice`), libzmq's Reaper/IO, two of them |
| **before** `comort.so` is destroyed | the same as above |
| **after** `comort.so` is destroyed | `cxw_1`/`cxw_2` are gone (joined by the `sStopTheThreads` guard) — this confirms "C++ static destruction really does run inside `__cxa_finalize`"; **`cxw_3` is still there**, and the futex it waits on is exactly `comort.so`'s own `output_notice` (→ B22) |

Another guess was ruled out while there: instrumenting `__cxa_atexit` to catch something such as "a thread is still registering a destructor while the library is already being torn down"
(`__cxa_finalize` walks that linked list on one side, and someone adds to it on the other side, which is exactly the shape of "the linked list is trampled → a dirty pointer"),
3 rounds × 0 times. **Not catching it does not mean it is not there**, but do not assert it again on the strength of 3 rounds.

The measuring tool (source + the already-built .so + a single-round script + a statistics script) is in **`/home/xilong/hd8t/tmp/como-probe/`**
(`cxawatch.c` / `cxawatch.so` / `cxawatch_run.sh` / `check_after.sh`; the `stopper.so` used to stop is there too).
Temporary files all go in `/home/xilong/hd8t/tmp`. Do not put them in `/tmp`.

### 5.11 After a `.cdl` is changed, how to make the generated products actually get replaced (2026-10-05)

§5.8 is about "the **generator** was changed". This one is "the **.cdl** was changed". The pit is different, and it is quieter.

```text
Each of three places has a copy of the generated products, but only the component's place depends on the .cdl:
  component/  -mode-component  DEPENDS on the .cdl            → changing the .cdl regenerates
  service/    -mode-service    -metadata-so <that .so>        → does not depend on the .cdl
  client/     -mode-client     -metadata-so <that .so>        → does not depend on the .cdl
```

So the step "change the .cdl and rebuild only the component" **fails silently**: the two copies of generated products for the service and the client are still the old ones, and the
CID written into them is still the old one. The symptom is not a compile error. It is a null pointer at runtime — the client asks with the old CID, and the component's
`soGetClassObject()` cannot hand over a class factory (`NOERROR` + an empty object). `CoAcquireClassFactory` then
does `object->AttachMetadata()` → SEGV at 0x0.

At the same time, **do not handwrite `uuid(...)` inside a `.cdl`** — the handwritten value and the one cdlc computes itself are not the same number.
Each side believing one of them is the crash above. If cdlc does not write it, it computes it on the spot with `CityHash128(the name)`, and that is deterministic
(`uri(...)` must be kept. The component's .so name comes from it).

The reliable method: after changing the .cdl, delete the generated products at **all** three places and rebuild (both trees have to be deleted)

```text
for T in como.linux.x64.rls como.linux.x64.dbg.address-undefined; do
  for d in componentMonitorZMQ serviceMonitorZMQ clientMonitorZMQ; do
    D=out/target/$T/test/runtime/rpc/$d
    rm -f $D/RPCTestUnitMonitor.{h,cpp} $D/_como_test_rpc_*.{h,cpp} \
          $D/RPCTestUnitMonitorPub.cpp $D/MetadataWrapper.cpp $D/_cdlc_generated_all.{h,cpp}
  done
  rm -f bin/target/$T/RPCTestUnitMonitor.so
done
```

The criterion: the `COCLASS_ID` inside the generated products at the three places is character-for-character the same (grep inside each directory's `RPCTestUnitMonitor.h` /
`_como_test_rpc_*.h`). It is not "it compiled".


### 5.12 Do not use `std::vector<bool>` inside a concurrent case to record "who managed it" (2026-10-08)

```text
`std::vector<bool>` is a bit-packed specialization: it stores the value in the **bits** of a word, so N threads writing N
different subscripts are writing **the same byte** — what was written first is covered when what was written later writes the whole byte back.

The symptom is extremely misleading: the assertion reports "agent 0 did not reach the device", which looks like the runtime under test failing occasionally
under concurrency. In fact it arrived every time. The way to locate it is to put one point on each of the suspected steps — in this case
points were put on the three steps of Arrive (and strings was used to confirm that those points really were compiled into the binary). Across 10
failures **not one of them fired**, so "it did not arrive" is not that it did not arrive. It is that the fact "it arrived" was lost in the write.

The change: std::vector<char> (each element has a byte of its own, and a write is a whole write),
or std::vector<std::atomic<bool>>. The criterion: before the change, 3 failures in 10; after the change, 0 failures in 10.

The other vector<int> in the same run are all unaffected — different subscripts are different addresses, and they do not cover each other. This
is exactly why it is hard to find: inside the same case, only the "did it arrive" path is losing data.
```

### 5.13 Make an allocation fail: LD_PRELOAD a malloc that refuses (2026-10-08)

```text
The Runtime has a whole class of errors that exist only when "memory was asked for and not obtained", and that never happens in ordinary running, so
no existing test can reach them. Make malloc say "there is none" on demand, and that class of error becomes something that can be asked:

    gcc -shared -fPIC -o mallocfail.so mallocfail.c -ldl
    LD_PRELOAD=./mallocfail.so MALLOCFAIL_SIZE=1 MALLOCFAIL_EVERY=1000 ./testBugHuntParcel

Switches: MALLOCFAIL_SIZE (refuse only those >= that size), MALLOCFAIL_EVERY (refuse once every N times),
MALLOCFAIL_AFTER (let the first N through, so the program can set the environment up first), MALLOCFAIL_LOG.
The criterion is not "did it crash". It is "when it answers success, did it really hand the thing over" — a function that answers
NOERROR and gives nothing is harder to find than a crash.

Three pits (all of them have been stepped in):
1. Inside LD_PRELOAD, libasan has to be placed **after**. If it is written "$(gcc -print-file-name=libasan.so):mallocfail.so",
   malloc is resolved to the libasan copy first, and the hook is never called at all (the appearance is 0 refusals, and the cases
   are all green for no reason — a false green).
2. Making **every** allocation fail kills the process in someone else's hands first: libzmq throws bad_alloc when it gets NULL
   (socket_base.cpp FATAL ERROR: OUT OF MEMORY), and the line under test is never reached. The injection has to be **sparse**
   (something like EVERY=1000), so that a failure lands only occasionally inside the loop under test.
3. On a tree with ASan, ASan itself also depends on malloc, and refusing everything makes it die first. An injection experiment of the criterion kind is
   more trouble-free when run on the release tree.
```

### 5.14 Two "false green" pits of a mutation script itself (2026-10-23)

```text
1. subprocess.run(cmd, shell=True) uses /bin/sh, and this machine is dash: there is no source inside it,
   so `source build/envsetup.sh && ...` exits 127 on the spot, and the test never ran — five groups of mutations
   consistently report "RED 127", which looks like all of them were caught, while in fact not a single line was executed. Always add
   executable="/bin/bash". The criterion: the RED column must print the concrete FAILED case name.

2. When a mutation script pipes `make libcore | grep ...` this way, make's exit code is not the pipe's exit code.
   If this group broke the code (the compile failed), the script still cp's the previous .so and goes to run the test, so
   the "green" is the old library's green. **A compile failure must be reported on the spot and this group skipped**, rather than drawing a conclusion from the old library.
   The lesson of this round: one group of mutations failed to compile → the report said GREEN; afterwards "run the baseline after restoring" showed 43 passed +
   1 failed, and only then was it found that the last rebuild had not really succeeded either (what was taken was the previous group's .so).

3. The mutation construction itself must also be able to compile: replacing the start of one loop with another loop, and leaving the later `left--`,
   is an "undeclared identifier". Change the whole block. Do not change only the first line.

4. "Assert first, release later" inside a case turns a mutation into "runs forever" rather than "red": a case that occupies
   the pool's only thread with a HeldBody, if it ASSERTs a failure and returns early before `LetGo()`, the pool's destructor waits forever
   for that thread (`~ThreadPoolExecutor` waits for mThreadCount to reach zero, and an interrupt cannot wake the HeldBody on the cv),
   the process never exits, and the script only sees 124. **Release first, collect the pool, and then assert** (this round
   `WhatAHandlerThatRunsItHereIsHanded` was changed exactly this way).
```

### 5.15 **Adding one method** to a public interface moves the position of every method after it (2026-10-24)

```text
A fiercer kind than "the generated products are not refreshed after the .cdl is changed": an interface's method table is **slots in declaration order**.
Inserting an `IsTerminating` between `IsTerminated` and `AwaitTermination` moves the slot of every method after it
(including `AwaitTermination`, `Submit`……) back by one. Any test binary compiled with an **old** generated header
that calls `AwaitTermination` lands on the neighboring slot — **there is not a single hint at compile time**, and at runtime
it uses another function's parameters as its own.

The symptom (measured this round): `comoConcurrentSoak` crashes in
`ThreadPoolExecutor::AwaitTermination(long long, ITimeUnit*, bool*)`. The disassembly is
`call *0x30(%rax)` with `rax=0` — that is, calling a virtual function on an empty object. In the registers, `rdi` is **a stack address**
(the `AutoPtr<ITimeUnit>` variable itself), which means the function that was landed on treated "the `ITimeUnit*` parameter" as
something else. **It crashes just the same with the test source of HEAD** (what crashes is a layout mismatch between the .so and the old header, not the test's new code).
This point most easily leads a person to "did I just break it".

The criterion and the method:
1. After changing any public .cdl, **in every test directory that uses that interface**, move `libcore.cpp` and
   `_cdlc_generated_all.{h,cpp}` aside and then make (`mv` can be used; `rm` waits for approval). Finding the directories:
   something like `grep -rl "IExecutorService\|IThreadPoolExecutor" --include=*.cpp test/`.
2. The criterion is not "it compiled". It is that the generated header of that directory contains the new method, and that the test runs.
3. **`comoConcurrentSoak` is not inside `runAllTests.sh`** (the suite finds binaries by `-name 'test*'`),
   so when it is broken the whole suite still reports green — if the thread pool was touched, run it once by hand:
   `./comoConcurrentSoak --duration 120 --threads 8 --seed <n>`, and look at `bodies not run 0`.
```

### 5.16 Verify concurrency with the TSan tree (2026-10-24)

```text
Building the tree (three targets are enough. Do not make the whole tree):
  source build/envsetup.sh
  export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
  como_linux_x64_tsan          # OUT=out/target/como.linux.x64.dbg.thread
  cd $OUT_PATH && cmake .
  make -j16 libcore && make -j16 comort && make -j16 testExecutor

Running (ASLR must be off, otherwise TSan says "unexpected memory mapping" at the start):
  export LD_LIBRARY_PATH="$BIN_PATH:$OUT_PATH:$OUT_PATH/system"
  setarch x86_64 -R env TSAN_OPTIONS=\
    "halt_on_error=0:detect_deadlocks=0:exitcode=0:log_path=<an empty directory>/r" \
    ./testExecutor --gtest_output=xml:<somewhere>.xml

Both of these were stepped on in measurement:

1. **detect_deadlocks=0 is required.** This library gives **each object** a mutex of its own. TSan's deadlock detector has only
   64 positions (`sanitizer_deadlock_detector.h:67`). At the 65th lock it
   `FATAL: ThreadSanitizer CHECK failed ... (0x40, 0x40)` and then `internal__exit` — **the process
   is quietly gone, and gtest has not a single summary line**, which looks like "some case killed the process". Measured: without this parameter,
   `testExecutor` dies at case 33 (`ManyThreadsHammeringOnePoolAtOnce`); with it, 51/51.

2. **Read the result from `--gtest_output=xml:`.** TSan's finish goes through `internal__exit`, which bypasses stdio's flush,
   so the tail of stdout (`[  PASSED  ] N tests`) may be dropped as a whole stretch. The XML is written before `RUN_ALL_TESTS` returns,
   and it is reliable: `<testsuites tests="51" failures="0" ...>`.

How to read a report: `grep '^SUMMARY' r.* | sort | uniq -c` to see "which function the race happens in",
then look at the `#0` frame of each block — **only when neither of the two lands in the class under test does this class count as clean** (a frame of some class appearing in the stack
only means it called someone else).

**The ledger of 2026-10-24 (`testExecutor`, 51 cases finished, 0 cases failed)**: **not a single** summary or
`#0` frame in the report lands in `libcore/src/como/util/concurrent/ThreadPoolExecutor.cpp` — the thread pool's own members
(including the newly added handover slots `mHandover` / `mIdleCount`, both hung on `mMutex`) are clean. What came out is all
**pre-existing, at the runtime level**:

| Summary | Count | Where |
|---|---:|---|
| double lock of a mutex | 1963 | the runtime's monitor (one reentrant mutex per object; taking the lock again is a normal design as far as it is concerned) |
| data race in `operator delete(void*)` | 23 | `tsan_new_delete.cpp:126` (a free collides with a read) |
| `RefBase::operator delete` / `~RefBase` | 18 / 13 | `comoref.cpp:1288` / `:920` |
| data race on vptr (ctor/dtor vs virtual call) | 18 | `core::Thread::~Thread()` (the test's own Thread object) |
| ~~`mWorkerList.size()`~~ | ~~2~~ | **fixed 2026-10-24** (`reserve` was moved to before the threads are built; see B100); 0 after the change |
| ~~`signal_` / `ZMQ_RCV_TIMEOUT`~~ | ~~2~~ | **fixed 2026-10-24** (changed to atomics; see B99); these two no longer appear after the change |
| `NativeThread::Destroy` / `ShortDump` / `EndThreadBirth` / `NativeMutex::ExclusiveLock` | 1 each | thread bookkeeping and the mutex wrapper |
| `elog_port_output_lock` | 1 | EasyLogger |

These are the next batch of leads (especially those three in `comoref.cpp` and the vptr family of `Thread::~Thread`).

**The family of "one report produces many entries" has to be checked sideways to see whether it belongs only to this class**: the vptr race of `~Thread` reports
19~22 entries in the executor suite, which looks like a thread-pool problem. Switching to the pure-thread `testThreadCli` (which does not touch the thread pool) reports 10 as well, with the same shape,
so the conclusion is changed to "the runtime's family of thread teardown and reference counting, unrelated to the thread pool". **The method: run the same TSan configuration on a minimal, unrelated
binary.** That is much faster than guessing by reading the code.

**Turn TSan into a gate (2026-10-24, `tools/tsan.supp`)**: too many reports is the same as no report. There is now one
usable criterion: suppress the families that are "known and already explained", and **a newly appearing race must make the gate fail**.

```text
setarch x86_64 -R env TSAN_OPTIONS=\
  "suppressions=tools/tsan.supp:halt_on_error=0:detect_deadlocks=0:report_mutex_bugs=0:\
   exitcode=66:log_path=<an empty directory>/r" ./<binary>
The criterion is rc (0 clean / 66 there is a report) plus the SUMMARY inside the report file, not stdout.
```

All three parameters are required. All of them were stepped on:

1. **`detect_deadlocks=0`** — this library has one mutex per object. TSan's deadlock detector has only 64 positions.
   The 65th lock does `CHECK failed` and `internal__exit` (the stretch at the start of §5.16).
2. **`report_mutex_bugs=0`** — a monitor is, in the first place, "the same pthread mutex taken once more by the same thread",
   and every reentry is reported as `double lock of a mutex` (1900 entries in one round). **A suppression file cannot hold this class down**:
   the stack in the report is `__gthread_mutex_lock` (inlined into the test binary), and there is no library function name to match.
3. `suppressions=tools/tsan.supp` — the remaining runtime families (reference-count teardown, `SharedBuffer`,
   native-thread bookkeeping, EasyLogger's lock) are written into the file one by one, with a reason. **Every entry writes why, and when the reason expires
   it should be taken out.**

**The gate really does trip a person (a sentinel check)**: temporarily adding a non-atomic global
counter increment inside `ThreadPoolExecutor::Work()` (two worker threads race for it), the gate immediately returns rc=66, and the SUMMARY points exactly at
`ThreadPoolExecutor.cpp:1280 in ThreadPoolExecutor::Work`. After it is removed, rc=0. **The suppression did not swallow a real problem
along with the rest.** That point is the dividing line of whether this setup can be used.

The current state: `testExecutor` 51/51, `testThreadCli` 11/11, `testArrayBlockingQueue` 11/11,
and `testConcurrentLinkedQueue` 36/36 are all **rc=0, zero reports**. `testConcurrentHashMap` (47 cases) and
`testLinkedTransferQueue` (14 cases) **have not been flattened yet**. The ConcurrentHashMap route added a sequence number for publishing the table on 2026-10-24,
and the family of table-copy reports (`comoarray.h:322-324`, `:854`) disappeared with it. What remains is the seqlock's own reads and writes
(`Transfer` / `AddCount` / `TabAt`, 1-2 entries each) — a handwritten seqlock cannot be modeled by TSan. That is expected.
**Do not suppress by names such as `atomic_base` / `Transfer`.** That would suppress a real problem along with it.

**Which binaries the gate has swept (the complete ledger of 2026-10-24: all 34 gtest targets were swept)**:
clean (rc=0, zero reports): **25** — `testExecutor`, `testThreadCli`, `testArrayBlockingQueue`,
`testConcurrentLinkedQueue`, `testConcurrentLinkedDeque`, `testBlockingQueue`,
`testSemaphore`, `testPhaser`, `testCountDownLatch`, `testSkipList`, `testCopyOnWrite`,
`testTimeUnit`, `testThreadLocalRandom`, `testConcurrentHashMap` (closed on 2026-10-24: the table / nextTable /
cells / bucket slots / `mSizeCtl` / `mBaseCount` / `mCellsBusy` / `mTransferIndex` / a cell's `mValue`
were all unified into atomic access), and all 11 of the atomic package (`testAtomicBoolean`, `testAtomicInteger`,
`testAtomicIntegerArray`, `testAtomicLong`, `testAtomicLongArray`, `testAtomicMarkableReference`,
`testAtomicReference`, `testAtomicReferenceArray`, `testAtomicStampedReference`, `testLongAdder`,
`testDoubleAdder`).

The ones that still have reports are **10**: `testLinkedTransferQueue`, `testSynchronousQueue`,
`testPriorityBlockingQueue`, `testDelayQueue`, `testLinkedBlockingDeque`, `testCyclicBarrier`,
`testExchanger`, `testStampedLock`, `testReentrantLock`, `testReadWriteLock` — the reports of this later batch
**have only one family**: `RefBase::IncStrong`
(or that increment of `atomic fetch_add`) colliding with "someone else's `AutoPtr::operator=` / an `std::vector` copy",
which is **an `AutoPtr` being handed from one thread to another thread, while the other side is copying it at the same time**. The few places already checked
(`push_back` of `PriorityBlockingQueue::PutIn`, `mBrought` of `SynchronousQueue::Meet`) are all inside
their own mutex, so this family looks more like "the read and write of the reference count have no order in TSan's eyes" (the same origin as the vptr family),
but **it has not been characterized entry by entry the way the vptr family was**. These 10 were **all run** with ASan+UBSan (synchronousqueue 13, priorityblockingqueue 14,
exchanger 10, reentrantlock 18, cyclicbarrier 9, delayqueue 17, linkedblockingdeque 16,
stampedlock 16, readwritelock 14, linkedtransferqueue 14 cases): all passed, and memory errors were **0** —
the same conclusion as the vptr family: TSan cannot see the order of the reference count. **Do not suppress this class yet**: the names that can match (`AutoPtr::operator=`,
`vector::_M_realloc_insert`) are everywhere, and suppressing them would suppress a real problem along with them.

(The few whose names do not match the directory, do not treat them as "there is no binary" again: the skip list is in `skiplist/` and is called `testSkipList`,
the copy-on-write one is in `copyonwrite/` and is called `testCopyOnWrite`, and the one for `CLinkedBlockingQueue` is in `blockingqueue/`
and is called `testBlockingQueue`. Looking them up by directory name before this was a wasted round.)

**soak has to pass the gate too (the first time, 2026-10-24)**: `comoConcurrentSoak` is not inside `runAllTests.sh`, and it had never
been run under TSan. The first run (120 seconds, 8 threads, seed 20261024) caught the family of `BlockingQueue::TakeOut`
(see known-issues B108): `empty()`/`pop_front()` of `mElements` colliding with a `push_back` that holds the lock.
The counters are all 0 (`nothing was lost`) — **clean counters are not the same as there being no concurrency problem**. Structurally bad memory does not necessarily lose data on the spot.
The recipe is the same as the gate, except the binary is changed to `comoConcurrentSoak --duration 120 --threads 8 --seed <n>`.

**"A stable reproduction" is worth far more than "guessing by reading the code" (the lesson of B101)**: that lost key used to be "seen once, and never reproduced again".
Guessing from the TSan stack said it was table publication. After a sequence number was added it was **still red 9/20**, and the hypothesis was falsified on the spot. Thickening the same case to
100 rounds made the baseline 13/20 red, so every one-line change could have its effect measured immediately — after the real cause was filled in (`Transfer` locked the bucket head and
did not confirm this bucket again) it was **green 50/50**. **The method**: first use a shape that is "random but repeatable" to push the failure rate to
around 50%, and only then start changing. After the change, the failure rate of the same shape must be measured, rather than running it only once. The first sweep of the gate paid
its cost back: on ConcurrentHashMap it once caught "a key that had been put could not be taken" (the same `GetSize` was still 1000; the shape is one put
covering another), and it pointed the suspicion precisely at the pair `PutTableIn` / `ReadTheTable`. At the same time one race **of the test
itself** was fixed: `WakupTestThread::mDone` is an ordinary `Boolean`, written by the thread and read by the test body (TSan reports it directly,
and failing to read it means it hangs). It was changed to `std::atomic<Boolean>`. EasyLogger's `elog_output_lock` was suppressed
**only in order to get the gate built first**. **It has not been characterized yet.** It is a lead for a separate later round.

**How to do the ASan cross-check (the vptr family was characterized exactly this way)**:

```text
Build the tree: source build/envsetup.sh; export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
      como_linux_x64_aubsan; cd $OUT_PATH; cmake .
      make -j16 libcore && make -j16 comort && make -j16 <that binary>
Run:  ASAN_OPTIONS="detect_leaks=0:halt_on_error=0:detect_odr_violation=0:log_path=<an empty directory>/r" \
      UBSAN_OPTIONS="print_stacktrace=1" ./<that binary>

detect_odr_violation=0 is required: the same generated libcore.cpp is compiled both into the component and into every test directory.
ASan reports hundreds of CID_* / soMetadataHandle as odr-violations, and drowns the real report.
The criterion looks at `grep -c 'use-after-free\|heap-buffer-overflow\|SEGV' r.*`, not at the exit code.
```
Measured: `testThreadCli` 11/11, `testExecutor` 51/51, and both sides have **not a single memory error** ⇒ the way that TSan family
reports the vptr of `~Thread` is "it cannot see the edge of the release fence of `DecStrong` and the acquire fence on the zero side",
not a free that happened too early.

**A known occasional one (recorded 2026-10-24)**: `ASocketThatAskedAndWasNeverAnsweredGivesEverythingBack` in `test/bug_hunting/zeromq`
(`main.cpp:486`) is occasionally red:
`afterEventfds <= beforeEventfds + 1`, measured 7 vs 6 — what it counts is **the eventfds of the whole process**, while several groups of the runtime's
threads are opening and closing sockets themselves, so this is not "this socket leaked". It is "someone else was also moving while it was counted".
A rerun on its own is always green. About one in ten when the whole suite is run in a row. **If it is to be fixed, change it to "count only this socket's own"** (or, on the same
thread, wait until the runtime has gone quiet first). Until then, do not treat it as a real regression.

**Do not treat `Thread::Sleep` as synchronization (stepped on once more on 2026-10-24)**: asserting "it really waited a while, and was then
interrupted" — Sleep 250 ms first, then Interrupt — is green on an idle machine, and red when the whole suite runs (the machine is busier): the interrupted
thread has not yet entered its own call, the interrupt lands at the door, and `waited` is 0. **To judge "it waited" there has to be a handshake** (whether anyone is waiting in the queue,
a count, a future). Without a handshake, do not assert "how long it waited". Assert only "it ended within something that is not outrageous, and
it left nothing behind".

**Before writing a soak assertion, first measure java's semantics** (stepped on this round): `Future.cancel(false)` answers **true** for a body that **is running**
(measured on OpenJDK 17: `isCancelled`/`isDone` are both true, the body still runs to completion, and `get()` throws
`CancellationException`). So "cancel answering yes means it will not run" is wrong, and the assertion
`ran <= handed in - those whose cancel answered yes`
goes red occasionally on a slow machine (ASan). It was changed to "it cannot run twice" (`ran <= handed in`). COMO's
`FutureTask::Cancel` agrees with java. **It is not an implementation problem.**

**When adding a field to soak's counting structure, do not forget to write it into the constructor's initializer list**: the counters of `WhatWasFound` are
`std::atomic<Long>`, and the default constructor does not initialize them. Two newly added fields were forgotten, and what was printed was
`threads left 128028969936064` — it was nearly treated as "threads remain after it was told to stop".

**One lesson that has been stepped on (B99)**: changing a static to `std::atomic` does **not necessarily** make the report disappear — if its initialization
is still **dynamic initialization** (`std::atomic<int> X(something that is not constexpr)`), TSan immediately switches to another one:
"Atomic read ... Previous write of size 4 ... `std::atomic<int>::atomic(int)`", which is **this
initialization itself being that unsynchronized write**. Either constant-initialize it (`X(0)`) and set it back from somewhere else, or make it `constexpr`.
```

### 5.17 "Position is identity": when something is taken out of a list and given to someone else, the number has to be given along with it (2026-10-26)

A coclass's "ways of making it" are **all named `constructor`** in the metadata. What separates them from each other is only
**the position where it stands in the list** — what the runtime's `IMetaConstructor::CreateObject` receives is that number. So
whenever a list of this kind (constructors, overloads, methods of the same name) is retold to someone else (an MCP bridge, a script, another process), **the name and
the signature are not enough. The position must be said together with them**.

Leaving it out does not report an error. It only **silently turns every one of them into the first**: the bridge in `test/llm_device/agent` originally reported only
the name/signature/out-parameter count. The number parsed on the agent side was uniformly 0, so "ask for the 2nd constructor" actually asked for the 1st
(of 515 constructors only the first can be asked for), and the object that was made could still answer. **The other 15 cases were all green.**
The criterion has to be written as a dedicated one: the number each constructor reports of itself must equal its subscript in the list, and then a non-first one is really asked once.

The same shape has one more discipline: **"wrong" can be counted only as the kind the metadata can say accurately.** When judging whether a random call is
"done on purpose while knowing it", an enumeration value not in the set, nothing behind a name, and giving one parameter too few can all be counted accurately. **A number out of range cannot**
— the metadata only says it is a number. The bound is known only to the device itself (101 crosses the volume upper bound of 100, yet it is inside the brightness upper bound of 255).
Counting a guessed wrong into "a wrong call was carried out" measures one's own guessing method, not the device's behavior.

## 6. Rules for a probe (instrument)

```text
Invariant:  A binary that will be Reported cannot be registered into the suite — runAllTests.sh treats "there is an Asan report" as FAILED.
Rule:       A probe that reports Asan with about a 30% probability must stay unregistered (try the state of test/bug_hunting/{dbusconn,zmqpool,stubleak}:
            the source is in the tree, and there is deliberately no add_subdirectory).
Rule:       When a probe compiles a Runtime .cpp into itself, that source must be given -fvisibility=hidden on its own:
            on a tree without hidden, the executable's copy of the static enters the dynamic symbol table and the dynamic linker also gives it to the library
            → the same static is registered for destruction twice → an exit-time SEGV (commit b10509e1, the cov tree 5/5 → 0/5).
Rule:       This kind of binary may use only exported things, or plain pthread (Mutex is not COM_PUBLIC, and the release tree cannot link it).
```

## 7. The false-red / false-green list (rule these out before suspecting yourself)

| What is seen | Suspect this first |
|---|---|
| The case total drops, and some binaries are `(0 cases)` | ZMQ's DEBUG log was inserted into gtest's summary line (`context.md` §6) |
| libcore TIMEOUT(900 s) | load / someone started a servicemanager by hand and it is taking the CPU; confirm with a hand run first (often 0.04 s) |
| A hand-run ZMQ/dbus client is entirely red | the server was not started (only the suite's rpc section starts it); or a stale process holds the port |
| An exit-time Asan report, but the cases are all green | more than two causes: a double destruction caused by two copies of libcore.so loaded in the process (bin/target and out/target); a feeder thread still running at teardown |
| Two placement-new UUIDs are placed in the same buffer, and the hashes do not match | the second memcpy overwrote the first one's bytes (the test's own bug, not a product bug) |
| `String` is empty | there is no constructor `String(Integer, Char)`. The spelling silently matches another overload |

## 8. What every Bug commit should carry

```text
1. The concrete output of "what it looked like before the change" (the error line, the Asan report, the wrong number). Do not say only "it fails"
2. A minimal reproduction that walks into the error branch (preferably one that does not depend on a random seed)
3. The output of the same reproduction after the fix
4. At least one case that enters the permanent regression suite
5. The same pattern has been searched across the whole tree (`ai-engineering-rules.md`)
```
