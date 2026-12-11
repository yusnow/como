# performance.md — performance: baselines, tools, rules

State: **Current** (the numbers were measured on this machine, x86_64 Ubuntu, the release tree, with logging off. On another machine, use "the same bench, before the change vs after the change". Do not compare absolute values across machines)

---

## 1. Tools

```text
test/bench           the layered measurement tool inside the repository (the registry is in test/CMakeLists.txt;
                     runAllTests.sh does not run it, because the name does not start with test)
                     layers: direct / reflection (a new list every time / reuse the list) / local RPC (a new parcel / reuse the parcel)
                     and a write+read of a parcel for Integer / String / Array<Byte>(0/16/1K/64K/1M)
                     malloc/calloc/realloc/free via RTLD_NEXT cover this process's allocator → the allocation count per call can be measured too
                     switches: BENCH_ITERATIONS / BENCH_THREADS / BENCH_RPC / BENCH_LOG=1
                     the report goes to stderr (stdout is freopen'd to /dev/null, because the runtime's logs go to stdout)

tools/runStressTest.sh + test/stress   stress (usage is in docs/StressTest.md)
```

> perf is unavailable on this machine (`perf_event_paranoid`). A hot spot can only be found by "pulling the component out and timing it on its own".
> The cross-process bench that once lived at `/tmp/ubx/rpcbench.cpp` was a temporary script. **It is not necessarily still there** (if you need one, rewrite one after `test/bench`).

## 2. Baseline (release tree, logging off)

| | Latency | Allocation count |
|---|---|---|
| direct | 11.7 ns | — |
| reflection (a new list every time) | 119.1 ns | 2 |
| reflection (reuse the list) | 26.4 ns | — |
| local RPC (a new parcel) | 389.6 ns | 6 |
| local RPC (reuse the parcel) | 174.3 ns | 2 |

parcel: Integer 110.8 ns (2 allocations), 1 KB 203 ns, 64 KB 3.0 µs, 1 MB 69 µs.
8 threads: reflection reusing the list, 82 ns/call (12.2M ops/s); local RPC 478.7 ns (2.09M ops/s).

**Cross-process** (ZeroMQ over tcp loopback, the same bench):

| Call | Latency |
|---|---|
| TestMethod1 (the smallest scalar) | ≈ 29 µs |
| TestMethod2 (16 parameters) | 32.5 µs |
| TestMethod3 with String 8 B / 1 K / 4 K / 64 K | 31 / 35 / 55 / 522 µs |
| TestMethod6 with Array<Integer>(64) | 35 µs |

For comparison: in-process local RPC is only 310 ns — cross-process is **95 times** more expensive than that.
The 64 K stretch works out to about 260 MB/s, clearly below the bandwidth loopback ought to have. **It has not been chased down yet** (see `known-issues.md`).

**The D-Bus path (a dbus session bus inside the same process, the minimal call)**: throughput with 24 concurrent callers, 37.8k calls/s before the change → 55~57k now.

## 3. Server-side layers (once measured with probes set up; the probes have been removed)

```text
dispatch 9.4 µs + InvokeTask::Run 32.3 µs (of which SendInvokeReply is 19.2 µs)
CStub::Invoke 2.6 µs (unmarshal 1.4 / the real call 0.6 / marshal 0.2)
of the client's 224 µs, dbus send+block takes 205 µs (a single caller)
the dispatch thread (DispatcherPool) and the thread that executes InvokeTask (StubInvokePool) are two pools — a client sending directly does not make the server lock itself.
```

## 4. Logging is real money

```text
The default log level of the shipping configuration is DEBUG. The stub writes one line per call (≈ 900 ns), which takes more than sixty percent of one local RPC.
The improvement: every line Logger writes used to do syscall(SYS_gettid) + two strftime calls + localtime_r
      → the tid is cached with thread_local; the date/time zone is recomputed only when it changes by the second (one copy per thread)
      → local RPC, a new parcel, 956.7 → 687.0 ns; reuse, 699.3 → 442.0 ns (about 265 ns/call)
```

**Rule: before you measure anything, first `Logger::SetLevel(0)`.** Otherwise what comes out of the measurement is the cost of logging.

## 5. Optimizations already done (every one of them has before-and-after numbers)

| Change | Before → after |
|---|---|
| `CArgumentList`'s ParameterInfo is shared read-only (an atomic reference count) + `CreateArgumentList` is lock-free double-checked + the method name is precomputed | reflection GetValue 336→99 ns; CreateArgumentList 322→83 ns |
| two log-string caches on the stub side | local RPC, a new parcel, 1803→1289 ns |
| the log tid/date cache | see §4 |
| a call that declares no timeout no longer goes through the thread pool | 24 callers: the thread-pool version spent 283 µs/488µs waiting for a worker; after direct send + the connection count 10→20, 37.8k → 55~57k calls/s |
| the ZMQ client has one REQ socket per thread | threads 1/4/8/16: 23.3k/16.2k/20.1k/21.9k → 17.3k/67.2k/131.4k/122.8k; p99 from milliseconds → 97/53/160 µs |
| reflection builds a list from a "model pool" rather than everyone sharing one model (+ slots separated by a cache line + thread_local remembers the one borrowed last time) | under 24 threads, building a new list every time, 120 ns → 56-64 ns (15.6~17.9M calls/s) |

## 6. Rules

1. **Do not optimize by feel.** First have a bench that can be repeated. First have the numbers from before the change.
2. **Do not change semantics in order to look faster.** The typical case: `mHotCode` was changed back and forth twice (once it was treated as "the state of one call", once it was made method-level). Every time it moves, its semantics have to be confirmed again — see `design-decisions.md` §15 and `reflection.md` §6.
3. **Do not sacrifice `COM_PUBLIC` / visibility / export for an optimization** — the release tree has `-fvisibility=hidden`. One missing export is a link error.
4. **Do not stare only at small money such as "saving one syscall"**: what is actually worth money is a structural change (one less time spent queueing, one less shared word, one less trip through the metadata), not squeezing every nanosecond out.
5. Concurrency is part of performance: anything that is "several locks / one thing shared by every caller (for example a reference count on one shared word)" bounces back under many threads. The example is the last row of §5.

## 7. Optimizations that were rejected (do not try them again)

| Hypothesis | Conclusion |
|---|---|
| Widening the server's processing-thread count (the worker count of `ThreadPoolZmqActor`) can keep up with the client's parallelism | No: while the client's queueing was unsolved, 1→8 changed nothing; after the client was fixed, keeping it at 1 still gave 4-6 times; raising it to 4 only occupies 3 extra threads plus several sockets, and it also turns soak red (filesBefore 25→27) |
| `HashUUID` uses only the last 8 bytes of a UUID, and hashes all the metadata into one bucket | No: measured across every ID in libcore.so, uuids=527 / distinct HashUUID=316 / distinct low8=316 / map size=316 (of 527 entries only 316 are distinct UUIDs, because the same interface implemented by several coclasses is collected repeatedly) → **zero collisions**, 1 million Gets = 5.3 ns each |
| Judging a change by a crash rate of n/20 | No: see `memory-and-concurrency.md` §8 |
