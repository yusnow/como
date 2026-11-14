# COMO Soak Test (`stressTest`)

> **Applies to `test/stress` and `tools/runStressTest.sh`** | Last Updated: 2026-10-04

---

A soak test for COMO: the same set of calls, over and over, for as long as it is
asked to run, watching what the process holds while it does. It is not one of
the functional tests and nothing in `runAllTests.sh` starts it, because it is
meant to run for hours and the regression run is not.

What it looks for is what a short test cannot see: a leak that is small per
call, a channel that slowly loses its state, a worker that stops making
progress, metadata that answers correctly the first time and not the thousandth.

- Program: `test/stress/src`, target `stressTest`
- Driver: `tools/runStressTest.sh`

---

## 1. Quick start

```bash
cd como
./tools/runStressTest.sh --duration 600            # ten minutes
./tools/runStressTest.sh --duration 3600           # an hour
./tools/runStressTest.sh --duration 28800 -j 8     # eight hours
./tools/runStressTest.sh --duration 60 --threads 8 # short, wide
./tools/runStressTest.sh --duration 3600 --local-only
```

The script builds `stressTest` (and the two peers, when the RPC scenarios are
on), brings up `servicemanager` and the RPC service, runs the program for as
long as it is told to, stops all of it afterwards, and prints where the logs
are. Exit status: `0` the run held up, `1` it did not, `2` it could not be run.

Everything it writes — build log, the logs of both peers, the fault log, the
counters — is left under the results directory it prints, by default
`${OUT_PATH}/stress-<timestamp>`.

## 2. Building it

`stressTest` is only in the build when `COMO_WITH_STRESS_TEST=enable` is set
while cmake configures. `runStressTest.sh` does this, and reconfigures when the
current build was configured without it (the cache does not remember what the
environment was). To build it by hand:

```bash
source build/envsetup.sh
como_linux_x64

export COMO_WITH_STRESS_TEST=enable
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable   # unless the build already has it

cmake -DCMAKE_TOOLCHAIN_FILE="$PWD/build/como_linux.cmake" \
      -DCMAKE_BUILD_TYPE=Release "$PWD"
make -j"$(nproc)" stressTest
make -j"$(nproc)" testRPCZmqSrvSpeed servicemanager   # the peers
```

The RPC scenarios need the ZeroMQ transport to be in the build. If it was
switched on before, `runStressTest.sh` switches it on again when it
reconfigures, so that a soak run does not quietly lose the support it needs.

The transport's own library is not built by cmake: `external/libzmq` is built on
its own and `comort.so` links the static library it leaves behind. A checkout
that has never built it has no RPC-over-ZeroMQ targets at all, and
`testRPCZmqSrvSpeed` and `servicemanager` are among them. Build it once:

```bash
cd external/libzmq && mkdir -p build && cd build && cmake .. && make -j"$(nproc)"
```

`runStressTest.sh` says so and stops before it configures anything when
`external/libzmq/build/lib/libzmq.a` is not there, and prints what the peers'
build said when it fails for another reason.

Use `./tools/runStressTest.sh -s ...` to run what is already built and skip the
build step.

## 3. Options of `tools/runStressTest.sh`

| Option | Default | What it does |
| --- | --- | --- |
| `--duration SECONDS` | 600 | how long to run |
| `--iterations N` | 0 | stop after N iterations instead (0: the clock decides) |
| `--warmup SECONDS` | 5 | run this long before the baseline is taken |
| `--report-interval SEC` | 10 | how often the counters are printed |
| `--threads N` | 4 | worker threads |
| `--results-dir DIR` | `${OUT_PATH}/stress-<timestamp>` | where the logs go |
| `--local-only` | | leave out the RPC scenarios |
| `--rpc-only` | | leave out the local component scenarios |
| `--target NAME` | `rls` | which build to soak: the targets of `build/envsetup.sh` (`rls`, `aubsan`, `tsan`, `cov`) |
| `--verbose` | | keep the debug logs of the runtime and of the peers |
| `--extra "ARGS"` | | handed to `stressTest` as it is, for the knobs this script does not name |
| `--services N` | `1` | how many peers to bring up, each its own process, its own ports and a name of its own (`rpcserviceZMQ1`, `rpcserviceZMQ2`, …). Above one, every call is aimed at one of them rather than at always the same one |
| `-j <jobs>` | number of CPUs | parallel build jobs |
| `-s` | | do not build |
| `-h` | | print the usage |

The peers get their own ports, so that a run left going for a day neither
fights with nor rides on the peers of a functional run: the service manager
`127.0.0.1:9088` (and `9081` for its own endpoint), the service `9082` and
`9083`, the client `9085`.

## 4. Options of `stressTest`

`runStressTest.sh` passes most of these; run the program directly only when
bringing the peers up yourself.

| Option | Default | What it does |
| --- | --- | --- |
| `--duration SECONDS` | 600 | how long to run |
| `--iterations N` | 0 | stop after N iterations instead |
| `--warmup SECONDS` | 5 | run this long before the baseline is taken |
| `--report-interval SEC` | 10 | how often the counters are printed |
| `--threads N` | 4 | worker threads (1, or `--no-concurrency`, for none) |
| `--server-pid PID` | 0 | sample this process too, which is how the server side of an RPC run is watched |
| `--connect-timeout SEC` | 30 | how long to wait for the service to appear |
| `--call-timeout SEC` | 30 | no progress from a worker for this long is a possible deadlock |
| `--log PATH` | `como_stress_faults_<pid>.log` | where the faults are written |
| `--localhost ADDR` | `tcp://127.0.0.1:9085` | own ZeroMQ endpoint |
| `--service ADDR` | `tcp://127.0.0.1:9082` | Service1 endpoint |
| `--servicemanager ADDR` | `tcp://127.0.0.1:9088` | ServiceManager endpoint |
| `--service-name NAME` | `rpcserviceZMQ` | name the service is registered under |
| `--service-names A,B,C` | | several peers, each registered under a name of its own, with every call aimed at one of them. Given alone it also says what `--service-name` would, so a run written for one service is answered the same way |
| `--no-local` | | leave out the local component scenarios |
| `--no-rpc` | | leave out the RPC scenarios |
| `--no-reflection` | | leave out the metadata scenarios |
| `--no-corelib` | | leave out the libcore scenarios |
| `--no-concurrency` | | one worker thread |
| `--concurrency LEVEL` | 1 | how much of the run happens from several threads at once: 0 none, 1 what a run has always had, 2 to 4 twice to eight times as much of it |
| `--no-rich-types` | | leave out array, struct and enum arguments |
| `--no-runtime-api` | | leave out the runtime object API scenarios |
| `--verbose` | | keep the debug logs of the runtime |
| `--random` | | drive the run at random instead of walking the rounds of scenarios |
| `--seed N` | drawn and printed | draw everything from this seed |
| `--intensity LEVEL` | `medium` | how hard a randomized run pushes: `low`, `medium`, `high` |
| `--max-objects N` | 24 | how many objects one worker may hold at once in a randomized run |
| `--help` | | print the usage |

Exit status: `0` the run held up, `1` it did not, `2` the arguments are no good,
`3` the service could not be reached. Leaving out every scenario group is an
error.

## 5. What it exercises

Every worker thread holds its own handle on what it calls into, and each
iteration runs one scenario, taken in turn from the groups that are switched on.

**Local component** (`--no-local` leaves it out): creating and destroying a
coclass, probing and calling it, and letting it go — one object per iteration
that has to be gone by the end of it; then many calls through one object, with
the object renewed now and then; then two interfaces on one object, taken and
released in the order an application would, which is where holding a second
interface too long, or releasing one too many, shows up; then the side of an
object that is not one of its own methods — its name, its hash, its crc, whether
it is itself and not another one, and what a weak reference resolves to while
the object is there and after it is gone, along with the metadata lookups that
have to fail (a coclass that is not in the component, a method that is not on
one that is).

**RPC** (`--no-rpc`): the echo methods over the channel — an integer, the
sixteen argument method, an integer with a string — where what comes back has to
be what went in; then the objects that come back over the channel, a proxy to
one the server holds and a parcelable one the client ends up holding, released
the way the runtime asks for (`ReleaseRemoteObject`, `ReleaseImportObject`);
then the proxy itself, dropped and asked for again every time the step comes
round, which walks the service lookup, the proxy creation and the proxy teardown
of the channel over and over.

**Reflection** (`--no-reflection`): the metadata of the component — its
coclasses, the interfaces of one of them, the methods of those and what each
says about itself — walked over and over, because it is built once and read by
every thread at once after that; then calling through the metadata itself, the
way the runtime does when it has nothing else to go on, and comparing with what
the direct call gives.

**libcore** (`--no-corelib`): the collections (a map, a list, a linked list, a
set, a stack, each made, filled, read back and let go of); what several threads
use at once (a concurrent map, a concurrent queue, an atomic integer, an atomic
flag and an atomic count of 64 bits, with the workers of the run as the
contention); numbers (the math component, a seeded random, and the boxing
between a value of the language and an object of the runtime); text, bits,
properties and time (a string builder, the string itself, the synchronized
string buffer, the string tokenizer, a bit set, a property table, and a date and
a calendar that have to agree); and the collections that keep an order of their
own (a tree map and a tree set, filled in reverse and answered from the smallest
on, with the first, the last, the floor and the ceiling of a key, and nothing at
all for a key that is before every key there is; a linked hash map that answers
in the order the entries were put in; the hash table with the calls of the older
form; and the vector with the older calls of a list and the room it grows by).

Every call is checked against what it has to answer: what went in is known, and
what comes back is compared to it. A wrong answer is a fault, and so is an error
code where there should not be one.

**Concurrency** (`--no-concurrency`): several threads doing the same thing to
something they share — one object, one metadata walk, one channel — which is the
part of a run that says whether the runtime keeps them apart. `--concurrency`
raises how much of the run that is, from none of it to most of it.

**Runtime API** (`--no-runtime-api`): how an object is found and made, and what
it answers with when it is asked for something it does not have.

**The randomized driver** (`--random`): instead of walking the rounds in their
order, everything is drawn from a seed — which scenario, on which object, over
which channel, with what arguments, and when any of it is let go of. This is how
the shapes nobody thought to write down get made: an interface released before
the object it belongs to, two workers going for the same one. A failure comes
with the seed and with the operations that led up to it, and giving the seed
back (`--seed`) asks for the same sequence again.

The workers are threads of the runtime and not bare ones, because what they call
into is libcore as well as the components, and libcore asks the thread it is
running on who it is.

The warm up is not counted: it is where the thread pools are built and the
allocator takes the memory it is going to keep anyway, and counting that would
say there is a leak in a run that is clean. The counters are reset after it and
the baseline is taken then.

## 6. Reading a run

While it runs, one line every report interval:

```
[stress] 00:10:00 | iter 1083780 | create 1200 release 1200
         | local 400000 (fail 0) | rpc 300000 (fail 0) | rpcObj 60000/60000
         | svcRecycle 60000 | refl 200000 (fail 0) | core 400000 (fail 0) coreObj 80000/80000
         | thr 12 | fd 40 | sock 9 | rss 51200KB (+512KB) | vm 300000KB | heap 9000KB
         | server: rss 24000KB (+12KB) thr 8 fd 26
```

- `iter` — iterations of all workers together
- `create` / `release` — local components made and let go of; they have to stay level
- `local`, `rpc`, `refl`, `core` — calls of each group, with their failures
- `rpcObj`, `coreObj` — objects made over the channel and in libcore, and how
  many of them came back
- `svcRecycle` — service proxies dropped and looked up again
- `thr`, `fd` — threads and file descriptors of this process
- `sock` — how many of those descriptors are sockets. A channel that is not
  handed back leaves one behind, and nothing else the run counts grows when it
  does, so this is the number that answers for the RPC channel alone
- `rss` is followed by the growth since the first sample, `vm` and `heap` by
  their current size
- `vm` says nothing readable about the run in a sanitized build: what it counts
  there is the shadow address space the sanitizer keeps mapped over most of the
  address range (20 TB here, against a few MB for a process with nothing in
  it), and the number it answers for the two builds cannot be set against each
  other. It is worth keeping only in a `--target rls` run, and even there `rss`
  is the part that answers.
- the `server:` part is only there when `--server-pid` was given

A worker that has not moved for the call timeout is reported as `[STUCK]`, with
how long it has been and where it last was. The counters cannot show it, so it
is watched for separately. The first twenty faults are printed as well; after
that they are counted and written to the log only, so a fault that repeats every
iteration for a day does not scroll the counters away.

At the end, a summary: duration, iterations, the counters of each group, the
objects that were not released, and the memory, threads and descriptors at the
start, the end and the peak — for this process and, when it was asked for, for
the server. Then the trend, with the growth in KB, in percent, and as KB per
hour, and in how many of the sampling windows it grew.

The run is a **FAIL** when there is any fault, any worker that stopped making
progress, a possible leak, or objects created and released that do not match.
Otherwise it is a **PASS**.

"Possible" is the right word: the thresholds are there to catch what is worth
looking at, not to deliver a verdict.

| What | Called a leak when |
| --- | --- |
| memory | RSS grew by more than 2 MB **and** by more than 5%, and grew in at least 70% of the sampling windows |
| threads | more than 4 threads more at the end than at the start, having grown in at least 70% of the windows |
| descriptors | more than 16 descriptors more at the end than at the start, likewise |
| sockets | more than 8 sockets more at the end than at the start, likewise |

A working set is not a leak, and that is what the "grew in most of the windows"
part is for: a service being called by eight threads at once holds the sockets
of the calls in flight and lets go of them afterwards, so its count moves up and
down all through the run. Something that is being held never comes back down.

### 6.1 Resident memory by kind, and mappings

`rss` says how much of the process is in memory and nothing at all about what is
in it, which is the whole of the difference between two things that look alike
from outside: one that grew because the allocator asked the kernel for more
pages, and one that grew because something is being mapped and never let go of.
So the summary also reads the three kinds of mapping out of
`/proc/<pid>/smaps_rollup` and sets them against it:

```
Resident memory by kind (this process):
  Anonymous:        191512 KB (+55404 over the run)
  File-backed:        4688 KB (-1 over the run)
  Shared:                0 KB (+0 over the run)
  Not accounted for:   148 KB of the 196348 KB resident

Mappings:
  Start:            754
  End:              750
  Peak:             962
```

A run whose resident memory grew by 55 MB, of which 55 MB was anonymous, nothing
was file-backed and nothing was shared, is not a run that is leaking mappings:
nothing of it is being mapped and held, and its mapping count did not even end up
higher than it started. What it is, read together with `heap` and `heap free`, is
a heap that asked for pages and has not handed any of them back — which is what
holding scattered free space looks like, and is not what a leak looks like.

`Mappings` is the line to be careful with, because what it counts depends on the
tree. In a sanitized build it climbs steadily with the length of the run — 450
more over 600 s here, 966 more over another 300 s — while the address space
behind it does not move: two snapshots 250 s apart read 20.0 TB and 20.1 TB of
virtual address, over 1047 and then 2013 anonymous rows. Nothing is being mapped
that was not already mapped. The sanitizer sets whole regions aside once (the
multi-terabyte `---p` span starting at `0x00008fff7000` is its shadow gap) and
then cuts pieces off them, so what grows is the number of pieces and not how
much is being held. Given the same question the un-sanitized tree answers 490
rows and then 448 — no trend at all. So this line belongs to a `--target rls`
run; in a sanitized one it is measuring the sanitiser's own fragmentation, which
is why `rss` and these three kinds, and not this count, are what the judgement
is taken from. Taking two snapshots of `/proc/<pid>/maps` a few minutes apart
and counting what appeared between them is how that was established, and it is
worth knowing that the address space, not the row count, is the number that had
the answer in it.

They are proportional shares rather than the whole of each mapping, and that is
what makes them addable: a file mapped three times is reckoned once for all three
together, and memory shared with nobody is its own whole share either way. What
none of them accounts for is not a discrepancy to be explained either — a page
may be resident without ever having been touched — it is the number that says
whether these three can be read together at all. A kernel keeping no rollup
answers zero for all three, and the summary says so plainly rather than printing
three lines of nothing to be read into. This is also why they are worth having
next to `heap`: a build with the sanitizers in it tells the allocator's counts
from nobody at all, and the anonymous total still answers.

## 7. The fault log

One line per fault, in the file given with `--log` (`faults.log` in the results
directory):

```
timestamp | thread | iteration | scenario | channel | component | interface | method | input | expected | actual
```

`channel` says which part of the runtime it came from — `Local`, `Rpc`,
`Reflection` or `Corelib` — so a run can say where it went wrong and not just
that it did. `scenario` names the step (`RpcCalls`, `CorelibCollections`,
`PrepareWorker`, `Watchdog`, ...), and `input`, `expected` and `actual` carry
what was asked for and what came of it.

## 8. The results directory

| File | What is in it |
| --- | --- |
| `stress.log` | everything the program printed: counters, faults, the summary |
| `faults.log` | one line per fault |
| `servicemanager.log` | the service manager, when the RPC scenarios ran |
| `service.log` | the RPC service, and the line where it says it is waiting for calls |
| `build.log`, `build-peers.log`, `cmake.log` | the build, when it built anything |

The script raises the core limit before the run and prints the core pattern, so
that a crash leaves something to look at.

## 9. When it will not run

- **`stressTest` was not built** — the build was configured before
  `COMO_WITH_STRESS_TEST` was set. `runStressTest.sh` reconfigures; building by
  hand, configure again with it exported.
- **the rpc peers are not built** — the RPC scenarios need
  `testRPCZmqSrvSpeed` and `servicemanager`. The script prints the lines of
  `build-peers.log` that failed and, when there is no such target at all, says
  that the build was configured without the ZeroMQ transport. Two causes, both
  named there: `external/libzmq/build/lib/libzmq.a` was never built (§2), or the
  build was configured without `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable` exported.
  Use `--local-only` to run without them.
- **the rpc service did not come up** — see `service.log`. The peers are given
  fixed ports; if a service manager or a service from an earlier run is still
  holding one of them, stop it first.
- **the service could not be reached** (exit 3) — the program waited
  `--connect-timeout` seconds for it. Longer, with `--connect-timeout`, or bring
  the peer up first.
- **the libcore scenarios are all skipped** — `CorelibProbe` makes one object
  before the run and leaves the group out when that fails, so that a run which
  cannot reach libcore says so once. Look for `CorelibProbe` in `faults.log`.
- **a long run under `--target aubsan` stops before its time is up, with
  `result FAIL`, status 1 and no summary at all** — ASan counts every thread a
  process ever creates and never gives the number back; the ceiling is `1 << 22`
  = 4194304. Full intensity makes threads at some three thousand a second, so
  somewhere past the twentieth minute a peer dies with

      ==3433953==AddressSanitizer: Thread limit (4194304 threads) exceeded. Dying.

  `Die()` exits with 1, and that is the status the script sees. It is the
  sanitizer running out of numbers, not the runtime leaking threads: a 25 minute
  run on the release tree reports `Threads made: 3881190` / `Threads joined:
  3881190` — three million threads made and every one of them joined, which is
  also how the ceiling gets reached. Soak for hours on `--target rls` (the
  default); ask aubsan for the short rounds it is for.

For a short run that is only meant to smoke the thing out, `--iterations` is
more useful than `--duration`: a run that stops after N iterations takes as long
as those take.
