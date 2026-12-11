# COMO Libcore Fault Injection and Exception-Recovery Report (phase 2 · priority 6)

State: **Current** (first batch: the three kinds write failure, open failure, and fd exhaustion; no defect found, four criteria checked in)

- Subject: HEAD `d4fb020a` plus this round's fixes (working tree, not committed)
- Criterion shape: **"when the environment refuses, the answer must be a refusal, and it must not leave behind an object that looks usable"** —
  a specific error code is not required (the kinds of error code Java uses at this layer differ from this tree). The only requirement is "not success".

---

## 1. Why these three kinds

The value of fault injection depends on "whether anyone walks this path in ordinary use". By that standard, the ones most worth doing first are:

1. **Write failure**: the device answers ENOSPC on every write — covers `FileOutputStream` and
   `BufferedOutputStream` (bytes in the buffer meet the device only at flush);
2. **Open failure**: the path is a directory, the file may not be read, no fd is available — covers `FileInputStream`
   and the `IoBridge`/`Os` underneath it;
3. **Resource exhaustion (fd)**: press `RLIMIT_NOFILE` down to 32, then open 64 files in a row.

Not done: memory-allocation failure (a malloc layer has to be inserted outside `libcore.so`; see §5),
and an RPC peer dying mid-call (needs a dedicated service process; see §5).

## 2. The means used

| Means | How it is built | Why it is stable |
|---|---|---|
| `/dev/full` | A device Linux provides. **Every write answers ENOSPC** | Needs no privilege, cannot corrupt the disk, and the behavior is constant |
| A directory used as a file | `FileInputStream("/tmp")` | `/tmp` certainly exists and is certainly a directory |
| A file that may not be read | `FileInputStream("/etc/shadow")` | Certainly EACCES when not run as root; when run as root the case degrades to "if it can be read, check that it can be read" |
| fd exhaustion | `setrlimit(RLIMIT_NOFILE, 32)` plus 64 opens of `/dev/null` in a row | The limit is restored before the case ends; the loop does not use `ASSERT` (otherwise an early exit would leave the limit for the cases that follow) |

## 3. Results

| Case | Expected | Measured |
|---|---|---|
| `FileOutputStreamTest.AWriteThatTheDeviceRefusesIsNotAnsweredSuccess` | Writing `/dev/full` answers failure | **Passed** (not tested before the change) |
| `BufferedOutputStreamTest.AFlushThatTheDeviceRefusesIsNotAnsweredSuccess` | 4 bytes enter the buffer successfully, and flush answers failure | **Passed** |
| `FileInputStreamTest.APlaceThatIsNotAFileCannotBeRead` | Opening a directory answers failure and does not hand a stream back | **Passed** |
| `FileInputStreamTest.AFileTheProcessMayNotReadCannotBeRead` | No permission to read answers failure and does not hand a stream back | **Passed** |
| `FileInputStreamTest.WithNoDescriptorLeftTheAnswerIsARefusal` | At least one refusal, and a refusal does not hand a stream back | **Passed** (64 opens in a row under a limit of 32 fds) |

**No defect was found.** All five of these paths are correct in the current implementation: a write failure reaches the caller,
flush does too, an open failure does not hand over "a stream with nothing behind it", and fd exhaustion does not hand over a fake stream either.

This itself is a useful conclusion: the refusal paths of the three classes `FileOutputStream`/`BufferedOutputStream`/`FileInputStream`
are clean — and the `io` directory is historically where the most defects were (B280/B282/B283/B289),
so it is worth leaving criteria here.

## 4. One environment fact recorded along the way

A write on `/dev/full` takes 13 ms on `FileOutputStream::Write(Array<Byte>)` and
10 ms on the flush of `BufferedOutputStream` — both are the cost of `IoBridge` taking the error branch after `write(2)` returns ENOSPC,
not a retry. The cases have no timing criterion, so this does not affect stability.

## 5. What was not done (the next batch)

1. **Memory-allocation failure**: `malloc` inside `libcore.so` and `comort.so` is bound to libc,
   and a function of the same name defined in the test binary cannot intercept them (`-Wl,--wrap` affects only the objects linked into that executable).
   Two feasible paths:
   - an `LD_PRELOAD` failer plus a case that "launches a subprocess to run the real entry" (the subprocess fails,
     and the parent judges the return code and the object state);
   - use the `funComoMalloc`/`MemPool` COMO already has (the `COMO_FUNCTION_SAFETY` tree) —
     that memory is taken from a pool, and when the pool cannot provide it the answer is `E_OUT_OF_MEMORY_ERROR`.
     `testFunctionSafetyProgram` already covers it.
2. **An RPC peer dying mid-call**: needs a service process that can be killed. `test/runtime/rpc` already has
   the full set of starting a service, obtaining a service, and calling. What is missing is the step "kill the peer while a call is in progress".
   The criterion should be "an error code + the object can still be reclaimed + the process does not crash".
3. **A full disk**: `/dev/full` already covers "write failure", but "failure halfway through a write" (a partial write succeeds)
   needs a `tmpfs` quota. Not done this round.
4. **Thread-creation failure**: the path where `pthread_create` returns EAGAIN needs the same
   `LD_PRELOAD` means as memory failure.

## 6. Conclusions

- The three kinds of fault injection (write failure, open failure, fd exhaustion) **have no defect**. Five criteria are checked in, covering
  the refusal paths of `FileOutputStream`/`BufferedOutputStream`/`FileInputStream`;
- the two most worth continuing are "allocation failure" and "the RPC peer dies": the former needs an `LD_PRELOAD` layer,
  the latter needs a real service process that can be killed, and both need a subprocess harness built separately.
  They do not fit inside the existing gtest binaries.

## 5. First batch: allocation failure (an `LD_PRELOAD` failer)

### 5.1 The harness

`/home/xilong/hd8t/tmp/failmalloc/fm.c` (30 lines): wrap `malloc`/`calloc`/`realloc`,
return `NULL` on the `FAIL_AT`-th allocation, and pass the rest through. This approach was chosen because it needs no code change, no
recompile, and it does not pick its binary.

### 5.2 Results (6 binaries × 5 failure points)

| Binary | 10 | 50 | 200 | 800 | 3000 |
|---|---|---|---|---|---|
| testStringBuilder | **SIGFPE** | ok | abort | ok | ok |
| testCollections | **SIGFPE** | ok | abort | ok | case failure |
| testRegex | **SIGFPE** | ok | abort | ok | case failure |
| testCharsetCoder | **SIGFPE** | ok | abort | ok | ok |
| testScanner | **SIGFPE** | ok | abort | ok | case failure |

`ok` = all 35/… cases passed (that allocation failure landed somewhere that does not matter); `abort` = `std::bad_alloc` with nobody to catch it;
`case failure` = the assertion is red but the process is alive (this is the **best** kind: the error came out).

### 5.3 Finding one: `std::bad_alloc` aborts directly, and 191 null checks in the tree are dead code

```text
terminate called after throwing an instance of 'std::bad_alloc'
  what():  std::bad_alloc
```

This form is everywhere in the code (`ConcurrentHashMap::PutVal` and others):

```cpp
AutoPtr<Node> newNode = new Node(hash, key, value, nullptr);
if (nullptr == newNode)
    return E_OUT_OF_MEMORY_ERROR;
```

On failure, `new` **throws** rather than returning null, so this `if` never holds and `E_OUT_OF_MEMORY_ERROR`
can never be answered. The process aborts inside `terminate`. A sweep of the whole library (`libcore` + `runtime`) found
**191** such "null check after new" pairs, and `return E_OUT_OF_MEMORY_ERROR`
appears **498 times** in `libcore/src` — they guard a path that cannot be reached.

Each of the three changes has a cost: change the 191 sites to `new (std::nothrow)` (a large surface); `catch (std::bad_alloc&)` at the component boundary
and answer `E_OUT_OF_MEMORY_ERROR` uniformly (one site, but the exception compile options have to be
taken into account); or accept "OOM means abort" and delete these dead checks (admit the semantics). **Not changed this round.**
Recorded, waiting for one direction.

### 5.4 Finding two: a division by zero appears in the class loader under OOM (SIGFPE)

`FAIL_AT=10` (one allocation during static initialization) crashes all 5 binaries at the same place:

```text
Thread 1 received signal SIGFPE, Arithmetic exception
#0 comort.so (+0x...)            <- the division by zero happens inside the runtime
#1 CoAcquireClassFactory()      comort.so
#2 CoCreateObjectInstance()     comort.so
#3 como::core::ThreadGroup::GetSystemThreadGroup()   libcore.so
#4 como::core::ThreadGroup::GetMainThreadGroup()     libcore.so
#5 ... static initialization of libcore.so    call_init -> _dl_init
```

That is, "one allocation failure while the process is coming up → the class loader uses 0 as a divisor → SIGFPE". This stretch is in
`como/runtime` (not libcore), and it appears only under OOM.

The instruction and symbol that were located (the release `comort.so` is stripped, so only the nearest symbol):

```text
=> 0x7ffff7e6e7fa:  div  %rsi          <- the divisor is rsi; SIGFPE fires when it is 0
   0x7ffff7e6e7fd:  mov  0x80(%rbp),%rax
addr2line -> CoSetRuntimeID  (the neighboring symbol, not the exact function name; no line number)
```

`como/runtime`'s own source has no form that "takes a modulus or a divisor of a capacity or a count" (the whole directory was swept),
so this `div` is either in some inline header of the same runtime, or a constant division in the function body after `CoSetRuntimeID`
was optimized into a variable. **Recorded, not fixed.** It cannot be changed until two things are settled:

1. what the class-load table should be when "allocation failed and the table has not been built yet" (an empty table / an early return when the table length is 0 / something else);
2. which function this `div` is actually in — that needs a `comort.so` with debug information (this machine has only a stripped one).

Where it is worse than abort is that **there is not one line of log**: abort at least leaves `terminate called ...`.

### 5.4.1 Fixed (B328): after `HashMap`'s bucket count is set to 0, four lookups all divide by zero

Following this `div` led to the source: the constructor in `como/runtime/util/hashmap.h` sets
`mBucketSize` to 0 when `calloc` of the bucket array fails, while `Get`/`ContainsKey`/`Remove`/`Put` all compute
`hash % mBucketSize` directly. `Put` first tries `Rehash` (there, an allocation failure restores the size, which is correct).
`Get`/`ContainsKey`/`Remove` do not have that step — so "look something up in the table" is a SIGFPE. The actual trigger is
the `mComponents.Get(compId.mUuid)` at the start of `CBootClassLoader::LoadComponent`.

After one "there are no buckets" guard was added at each of the four sites (answering the "not there" they were supposed to answer):

| Command | Before the fix | After the fix |
|---|---|---|
| `FAIL_AT=10` × 5 binaries | All crash with SIGFPE (rc=136) | All pass (35/108/59/51/8 cases), rc=0 |
| `FAIL_AT=200` | abort | abort (the settled semantics, not this item) |

### 5.5 Conclusions

- On the allocation-failure path, a "clean refusal" barely exists: an early failure → SIGFPE, a middle failure → abort,
  a late failure → the case is red;
- to make OOM testable, the direction in §5.3 has to be settled first (nothrow / a catch at the boundary / accept abort);
- the other two faults the next batch should do, **thread-creation failure** (`pthread_create` returns EAGAIN) and
  **an RPC peer dying mid-call** (kill the service while a call is in progress), both use the same "do not change the code" harness.

## 5.6 Direction decided: accept abort, and do not spread `nothrow` (with evidence)

The evidence for each of the three candidates:

| Option | Feasibility | Basis |
|---|---|---|
| `catch (std::bad_alloc)` at the component boundary | **Not feasible** | The project compiles with `-fno-exceptions` (`build/como_linux.cmake:48`), so an exception cannot be caught at all: a `throw` that enters code with no landing pad is `terminate` — which is exactly the measured `terminate called after throwing 'std::bad_alloc'` |
| Change the 191 sites (actually 271 that check for null) to `new (std::nothrow)` | Spreading it everywhere is **harmful** | `libcore`+`runtime` have **1031 `new`s** in total, of which **271 (26%)** are followed by a null check and **760 are not**. Changing only the ones that check for null → inconsistent semantics; changing all of them → 760 sites receive a null pointer, trading "abort immediately (with information)" for "a null-pointer dereference later (with no information)" |
| Accept abort | **Recommended** | Consistent with the semantics of `-fno-exceptions`. `SharedBuffer::Alloc` (`malloc` plus a null check that returns nullptr) and `Array<T>::Alloc` (a null check that returns false) already do the "allocate the size the caller gave" path correctly — the places where `E_OUT_OF_MEMORY_ERROR` is truly reachable are here |
| Replace `operator new` globally so it returns null | Not recommended | The standard requires it to throw on failure. Returning null violates the contract, and like option two it pushes the problem onto the 760 sites that do not check for null |

**Decision** (recorded this time; no code change):

1. **OOM is fatal**, consistent with `-fno-exceptions`: the documentation states "allocation failure → `terminate` → abort".
   Do not read "OOM is recoverable" out of those 271 null checks;
2. **the 271 null checks stay** (harmless, and they are the only thing that would take effect if some site later switches to `nothrow`),
   but no new form "check for null after `new` and return `E_OUT_OF_MEMORY_ERROR`" is added;
3. **Rule**: an allocation whose size comes from the caller must go through the `SharedBuffer`/`malloc` path (a null check returns nullptr).
   That is the only path that promises OOM is recoverable. `new` of the object itself makes no such promise;
4. the only thing that **must be fixed** is a place that, under OOM, gives a worse result than abort: the
   **SIGFPE** in the class loader during static initialization (§5.4). It does not even leave one line of log. That site can be located only on a tree with symbols, and it is queued.

### 5.7 A side effect of this decision (recorded, so it is not reported as a defect later)

- Forms such as `if (nullptr == newNode) return E_OUT_OF_MEMORY_ERROR;` are still scattered through the tree (271 sites).
  They **cannot be reached**, but they **are not defects** — they become live code only after "`new` is changed to nothrow";
- `E_OUT_OF_MEMORY_ERROR` appears 498 times in `libcore/src`. Most of them are driven by
  the failure returns of `Array`/`SharedBuffer` and are **live**. Only the batch that follows `new` is dead.
