# design-decisions.md — why it is this way

This document writes only the "**why**", because that is the hardest thing to recover from the source. Every item carries a status mark.
Rejected approaches matter just as much: they are pits that get stepped into again.

---

## Contents

| # | Decision | Status |
|---|---|---|
| 1 | CDL + code generation | Current |
| 2 | An ID is derived from a name | Current |
| 3 | Two reference counts (RefBase / LightRefBase) | Current |
| 4 | Basic types use builtin typedefs | Current |
| 5 | ID equality looks only at the UUID | Current (there is a risk) |
| 6 | Arrays / dynamic values use Triple + SharedBuffer | Current |
| 7 | Char uses UTF-32 | Current |
| 8 | ECode bit layout | Current |
| 9 | Metadata travels with the .so, and is built lazily | Current |
| 10 | Lazy construction uses an atomic flag | Current |
| 11 | A thread number gets reused → a token (number + generation) | Current |
| 12 | ZMQ: one REQ socket per thread | Current |
| 13 | A singleton is a raw pointer, and is never destroyed | Current |
| 14 | Logging: a thread_local cache of the tid and the date string | Current |
| 15 | `mHotCode` is method-level heat | Current |
| 16 | The shipping configuration defaults the log level to DEBUG | Current (the cost is known) |
| 17 | A service is not unregistered by ReleaseStub | Current |
| 18 | A 24-byte call header, `methodIndex + 4` | Current |
| — | Approaches that were tried and rejected (the list) | see the table at the end |

---

## 1. CDL + code generation　`Current`

**The problem**: C++ has no reflection and no uniform ABI or signature bytes. Hand-writing a boundary template that "can be called directly on the spot, and can also be called by FFI/ArkTS/RPC" cannot be written, and cannot be written correctly, once the scale grows.

**The approach**: the contract is written in `.cdl` (an interface description in a Java-like shape). `cdlc` generates the interface abstract classes, the coclass's `CreateObject`, the metadata bytes that `Component` needs, and `_comointfs.h`.

**Why it is not handwritten**: a comment in the CDL states the goal — the same capability must be able to "pass through C++, FFI, ArkTS, and RPC" in the same shape. Handwriting cannot guarantee that the four consumers see the same signature.

**The cost**: changing the generation logic requires rebuilding the host `cdlc` and rebuilding every tree (`context.md` §4). cdlc's `add_custom_command` is missing `DEPENDS`, so changing a `.cdl` often does not regenerate the metadata.

## 2. An ID is derived from a name　`Current`

`ComponentIDfromName` / `CoclassIDfromName` / `InterfaceIDfromName` compute a UUID from "module name / namespace::name" (internally CityHash128).

**Why**: across processes and across languages, the same interface must be named consistently. Hand-making a UUID for every interface cannot be maintained, and a name already has to be unique.
**The cost**: a UUID is a structure made of `int/short/char`. Its alignment is 4, not 8 and not 16.

> **The typical bug this produces**: `HashUUID` once wrote `*(Long*)&key.mData4`, and `comoobj.cpp` wrote `*(uint128*)&cid.mUuid.mData1` in four places — legal only when it happened to be aligned. They are now uniformly `memcpy` (`comouuid.cpp`, `comoobj.cpp`).
> **Rule**: do not type-pun a UUID or cast through its address. Use `memcpy`.

## 3. Two reference counts　`Current`

* `RefBase`: an implementation with weak references (similar to Android `RefBase`). It has `AttemptIncStrong` / `OnFirstRef` / `OnLastStrongRef`, and it supports `OBJECT_LIFETIME_WEAK`. `Object` uses it.
* `LightRefBase`: only one `std::atomic<Integer> mCount`. It is cheap, and it is the choice of the great majority of coclasses.

**Why both are kept**: the few objects at the Runtime/platform layer need the semantics "it can be weakly referenced, and it is finalized only at the last moment" (`OnLastStrongRef` / `OBJECT_LIFETIME_WEAK`). An ordinary coclass does not. The indirection in the middle is pure overhead.
**Origin**: RefBase was ported from Android (the header contains an AOSP copyright block: Copyright 2016 The Android Open Source Project). It is not an invention of this project.
**The cost**: the `id` in `AddRef(HANDLE id)` is a mark for debugging and tracing (`DEBUG_REFS`). It is not an owner identity. Do not expect it to take part in the semantics.

## 4. Basic types use builtin typedefs　`Current`

`comotypes.h` states explicitly why it does not write `typedef int32_t Integer;`:

> "Defining it that way directly makes the signature fail to match functions that use the standard C/C++ type definitions."

So the family of aliases is `typedef int Integer; typedef int ECode; typedef bool Boolean; typedef uintptr_t HANDLE; typedef char32_t Char;`

**Cost / constraint**: `Boolean` is `bool`, not `uint8_t` — treating it as 1 byte when writing JSON/parcel/printf shifts the layout.
Do not use `intN_t` to "correct" these aliases. The signatures will split.

## 5. ID equality looks only at the UUID　`Current` (there is a risk)

```cpp
inline bool operator==(const CoclassID& a, const CoclassID& b) {
    return !memcmp(&a.mUuid, &b.mUuid, sizeof(UUID));   // mCid does not take part
}
```

Both `CoclassID` and `InterfaceID` contain `const ComponentID* mCid`, but `operator==` compares only the UUID.

**Why (conjecture)**: this is what makes an ID comparable across processes and across component loads: the same UUID in another process necessarily has a different `mCid` pointer. *Status: conjecture — the source does not state a reason.*
**The risk**: the same UUID belonging to two different components is judged equal. **This has not been encountered yet**, but before you change ID semantics, first confirm whether this still holds.

## 6. Arrays / dynamic values use Triple + SharedBuffer　`Current`

`Triple { void* mData; Long mSize; TypeKind mType; }` carries every dynamically typed value (a parameter of a reflective call, an element of a container).
The array body is a `SharedBuffer` (`comoshbuf.h`): the `mData` of `Array<T>` points at the data area of the `SharedBuffer`, and the reference count is shared.

**Why each value is not `new`'d on its own**: the same array has to be passed among a proxy, a stub, and several containers without a deep copy. `Triple`'s `AllocData` / `FreeData` and `Array`'s destructor (`DeleteTriple`) all go through this shared path.

**Invariant**

```text
Invariant:  Triple::mSize is the "element count", not the byte count. The byte count = mSize * sizeof(element type).
            The element type follows triple.mType (the kind the array itself states), not the kind declared by the method.
Violation:  TripleHexDump once walked mSize times using the elemSize declared by the method: a declaration wider than the actual value → reads past the buffer into someone else's bytes (ASan heap-buffer-overflow);
            a declaration narrower than the actual value → shows only the first 1/8 (Long) / 1/4 (Integer); and the switch branches on elemSize,
            TypeKindSizeOf(Float/Double) returns 4/8 (positive) → case -4/-8 is never reachable → a floating-point array is printed as hexadecimal.
Reason:     When the two disagree (a dynamically typed parameter, a .cdl declaration that does not match what actually arrived), the declaration cannot be trusted. Bytes must be computed from the actual kind.
Fix:        unit = TypeKindSizeOf(triple.mType); bytes = mSize * unit; format by kind.
Regression: test/bug_hunting/monitor (4 cases).
```

**A related trap**: an empty array must also give up everything it previously held — `FreeData` must still release the old buffer when size==0 (commit `242bf7e1`).

## 7. Char uses UTF-32　`Current`

`typedef char32_t Char`. **Why**: random access is O(1) and surrogate-pair handling is not required. COMO's string model is built on that premise: one element is one complete character unit, and random access does not need to decode.
**The cost**: when the outside is UTF-8/16, a conversion is required (`ucase*.h`, `comostring.cpp`). Storage costs 4 times as much. Do not assume the two are isomorphic on an I/O boundary.

## 8. ECode bit layout　`Current`

```text
bit31 severity bit (0 success / 1 failure) │ bit30 COMO/custom │ 27..16 Facility │ 15..8 Namespace │ 7..0 Code
NOERROR = 0; SUCCEEDED(E) = !(E & 0x80000000)
```

**Why**: every error goes through a return value. Exceptions are not used. The bit layout lets "which subsystem / namespace" be read out of one int.
Library authors use `MAKE_LIBC_ECODE_ERRNO(ns)` to pack errno in directly.
**Constraint**: `FAILED(ec)` must be checked explicitly. See `coding-rules.md`, "Do not throw away someone else's answer".

## 9. Metadata travels with the .so, and is built lazily　`Current`

The metadata cdlc generates is **bytes** (a serialized form), compiled into the component's `.so`. The runtime deserializes them (`MetadataSerializer`),
but the sub-structures Coclass/Method/Parameter are **built only when they are used**.

**Why**: if a `.so` contains hundreds of coclasses and thousands of methods, instantiating all of them at load time costs too much. Most processes never use more than a few in their whole life.
**The cost / the whole class of bugs this produces**: the concurrency correctness of lazy construction. See the next item — it is a pattern this repository has stepped on repeatedly.

## 10. Lazy construction must use a separate atomic flag　`Current`

The correct pattern (`CMetaMethod::BuildAllParameters`; `CMetaInterface` / `CMetaCoclass` are the same):

```cpp
if (! mParametersBuilt.load(std::memory_order_acquire)) {   // fast path: one relaxed read
    lock();
    if (! mParametersBuilt.load(std::memory_order_relaxed)) {
        …fill slot by slot…
        mParametersBuilt.store(true, std::memory_order_release);   // written only after the last slot is filled!
    }
    unlock();
}
```

**Why the more natural spelling is not used**: the earlier pattern used "is slot 0 filled?" as the flag, and the first check was outside the lock.
Slot 0 is filled **first**: the builder has just written slot 0, slots 1..N-1 are still empty, and another thread skips the lock and uses the half-built list.

```text
Bug pattern   invalid double-checked locking
Root cause    treating "the first element of the container is non-null" as "the container is already built"
Why missed    most of the time it cannot be measured: a single thread, and many threads arriving together, are both green; only "staggered arrival" walks someone into that window
Fix           a std::atomic<bool> flag + acquire/relaxed/release; the release store is written only after the last slot is filled (commit 8374f4b6)
Regression    ReflectConcurrent.ParametersAskedForTheFirstTimeByManyThreadsAtOnce in test/bug_hunting/reflect
Similar code  CMetaConstructor::BuildAllParameters, CMetaEnumeration::BuildAllEnumerators (the same pattern, fixed together)
```

**The other half of the constraint**: `CMetaMethod::BuildAllParameters` must also test `nullptr != mMetadata`.
The four methods of `como::IInterface` (`AddRef/Release/Probe/GetInterfaceID`) are built by hand in `CMetaComponent::BuildIInterface()`.
They have no metadata, but the slots are already filled. Judging only the flag makes them dereference null metadata (the same reason as the `if (nullptr != mMetadata)` inside `CMetaInterface::BuildAllMethods`).

## 11. A thread number gets reused → a token (number + generation)　`Current`

A thread number is only 16 bits and is recycled for reuse. Once the thread that holds a monitor leaves, the next batch of threads may receive the same number.

**The approach**: `NativeThreadList` keeps one generation number per number. `AllocThreadId` returns a token of "number | generation<<16".
`NativeThread` remembers its own `mTls32.mThreadToken`. `NativeMonitor` writes it down only at the moment it writes the owner (`mOwnerToken`).
After that, nobody (including the holder's destruction path) may dereference the owner pointer for this purpose.

**Why writing it the other way goes wrong**: see the Bug pattern below.

```text
Bug pattern   the owner of the monitor is already dead, and the code still goes and asks it something (use-after-free)
Root cause    NativeMonitor::mOwner is a raw pointer, and nobody clears it when the thread dies. The orphan branch (taken after waiting a full 3 s)
              and the FailedUnlock diagnostics read owner->GetThreadId() / owner->ShortDump()
Why missed    it appears only under "long-running high concurrency + threads starting and dying in large numbers + a waiter that really lasts past 3 s";
              and it is easy to misdiagnose: most people first suspect leftover TLS/TSD. Three generations of probes in this project proved that path is clean
Fix           (a) stop asking the owner (ff84befb); (b) judge "is it still there" by token (number+generation), not by number (6c7e9689)
Regression    AMonitorLeftBehindByAThreadThatIsGone… / …WhoseNumberHasBeenGivenAway… in test/bug_hunting/monitor
Unconfirmed   docs/issues/libcore-native-thread-uaf.md records a different guess (TLS left behind in sPthreadKeySelf).
              That document's status still says "not fixed". How that guess relates to the reproduction path already established above is in known-issues.md — Needs confirmation
```

## 12. ZMQ: one REQ socket per thread　`Current`

* **The old implementation** (already retired): the first line of `CZMQChannel::Invoke` was `ZmqTransactionLock transaction(mServerName.string())`, covering the whole round trip of pack + send + wait for the answer + unpack with an endpoint-level lock.
* **Why that was wrong**: the limit is not "the second call has to wait". It is "two calls cannot share one socket" — REQ requires a strict send→recv alternation. N REQ sockets, each connected to the same peer, each maintaining its own round trip, is entirely fine.
* **Now**: `static thread_local PerThreadRequestSockets` (`CZMQChannel.cpp`). A connection cannot be left behind when the thread leaves. On a send failure or a missing answer, discard it and build it again (a REQ in a half-packet state answers only EFSM from then on).
* **Hard constraint**: **do not write an `mSocket` member** — when many threads share one channel object, they overwrite each other.
* **Evidence** (release tree, cross-process ZeroMQ, the minimal call TestMethod1): throughput at 1/4/8/16 threads, before the change 23.3k / 16.2k / 20.1k / 21.9k per second (adding threads never raised it; p99 went all the way to 3.3 ms); after the change 17.3k / 67.2k / 131.4k / 122.8k, and p99 dropped to 97 / 53 / 160 µs. A single thread is basically unchanged. Multiple threads are 4-6 times.

## 13. A singleton is a raw pointer, and is never destroyed　`Current`

```text
Once rejected: AutoPtr<TPZA_Executor> TPZA_Executor::sInstance = nullptr;   ← the Deprecated spelling
Symptom: a global object in another TU (the Remote factory) asks for the instance before main() → the pool is built once;
         then this TU's dynamic initialization writes the pointer back to null → from then on everyone gets a second pool; the first one becomes an orphan
         (its handler threads and its manager thread are still running, and CoStopAll can never stop it)
Now: TPZA_Executor* sInstance (a zero-initialized raw pointer) + never destroyed (static destruction can no longer see it)
```

**What comes with it**: work that must be done during "static destruction" has only one reliable place, the destructor of a guard object **in the same TU, declared after the static under test**
(`ThreadPoolZmqActor::sStopTheThreads`). An `atexit` handler finishes before the library's static destructors. Putting it there does nothing.

## 14. Logging: a thread_local cache of the tid and the date string　`Current`

Every line of log used to do `syscall(SYS_gettid)` + two `strftime` calls + `localtime_r`. After the change: the tid uses `thread_local`,
and the date/time zone is recomputed when it changes by the second (`comolog.cpp`).

**Why the change is worth it**: the shipping configuration defaults to DEBUG, and the stub writes one line per call. That one line once took more than sixty percent of one local RPC.
See `performance.md`.

## 15. `mHotCode` is method-level heat　`Current`

`CMetaMethod::mHotCode` (currently an ordinary `Integer`; see the difference note below) means **this method** has been called through completely once. The write site is `CStub.cpp` (it writes 1 after a call succeeds). The read site is this call's argument list (`CStub.cpp:85` inherits it onto the list).
What it skips is three checks (index out of range, `TypeKind`, `IOAttribute`). The answer of all three comes from the method's own metadata, and has nothing to do with this particular request.

> **A mistake that was once made (Rejected)**: changing it to "written on this request's argument list, and discarded after use", and deleting the field — which means every later caller asks from scratch forever. It was withdrawn (`815eccf1`).
> **The boundary**: the heat is inherited by the list that the stub fills itself. The list that `CreateArgumentList` hands to an ordinary caller still asks from zero. The case `ReflectHot.WhatACallOverRPCLeavesBehindForTheNextCaller` guards exactly this point.
>
> **Difference (Status: Needs confirmation)**: the historical conclusion says "it has been changed to `std::atomic<Integer>`" (commit `8e10d400`, with a TSan before/after comparison),
> but `8e10d400` was rolled back as-is by `e1fbc0a9` 11 minutes later (the rollback states no reason). **The current code is an ordinary `Integer`.**
> So the formal data race "several threads write the same int at the same time" still exists. See `reflection.md` §6.

## 16. The shipping configuration defaults the log level to DEBUG　`Current` (the cost is known)

The default level is DEBUG, and the stub writes one line per call. **When you measure, first `Logger::SetLevel(0)`, then look at the structural cost. Otherwise what you measure is the cost of logging.**
(An earlier optimization brought the cost of that one line down from 265 ns per call. With logging left on, the real structural cost can never be measured.)

## 17. A service is not unregistered by ReleaseStub　`Current`

When a client lets go of a remote object, it goes through `Object_Release` / `ReleasePeer` (`IProxy::ReleaseStub`).
Both paths used to call `UnregisterExportObjectById`, which also deleted a service that `AddRemoteService` had put there.

**The symptom**: "run an ordinary client once, then run a concurrent client" and the latter is entirely red — the name is still in servicemanager, the service process is still alive,
but the server answers `GetComponentMetadata: Bad eventCode 0x80000007`.

**Why a service must stay**: a service is an exported object **shared by many callers**. One caller letting go of it does not mean nobody else is still using it.
Its lifetime belongs to the one who registered it (`AddRemoteService`). It does not belong to any caller.

**How you know which one is a service**: the only place that can say it accurately is `CZMQInterfacePack::SetServerName` (that is exactly what `AddRemoteService` does).
The registry marks it from that: `MarkExportObjectAsService` / `IsExportObjectService` (the set for RPCType::Remote).
A service is a daemon, and it is no longer picked as a worker under the non-daemon rules. (Commit `5563fa60`)

## 18. The 24-byte call header and `methodIndex + 4`　`Current`

The request-packet layout (`CProxy::ProxyEntry`):

```text
[Integer RPC_MAGIC_NUMBER][Integer interfaceIndex][Integer methodIndex + 4][Long uuid64][…parameters]
       scalars are aligned to 8 inside a parcel → after three Integers the Long starts at 16 → with no parameters the call header is 24 bytes
```

The reply packet: `[Integer magic][Long uuid64][…return values]`. The stub side does `SetDataPosition(8*2)`. The unmarshal side goes through `8*3`.

* **Where `+4` comes from**: the first four entries of every interface's method table are the four that belong to `IInterface` itself (`AddRef/Release/Probe/GetInterfaceID`).
  The index a caller receives is counted from the first one after those, so reaching into the metadata requires +4.
* **And this value is cached in `InterfaceProxy::mMethods` when the proxy is built**: asking the metadata on every call is two virtual calls plus one "is the list built" plus two reference-count writes.
* **A 20-byte call header once looked like it "worked"**, only because the server ignored that failed `ReadLong` at the time — this kind of illusion that "written this way it still passes" is a pit this repository steps into repeatedly.

---

## rejected.md — approaches that were tried and rejected by evidence

| Approach | Conclusion | Why it was rejected |
|---|---|---|
| `CPCI`'s `RunnableKeepAlive` (the runnable itself RAII-holds the value) | Rejected | The UAF on the probe disappeared, but the suite turned red: the release happens at the end of `Run()`, and after that the thread pool's `Worker::~Worker` → `AutoPtr<Runnable>` → `LightRefBase::Release` writes into memory that has already been freed. **The reference belongs to the pool (the Worker). It does not belong to the runnable itself.** |
| Changing a static container into "a reference / union that is never destroyed" to fix the ZMQ teardown UAF | Rejected (ineffective for this case) | The report rate stayed at 4/10. And that early "0 reports" version was in fact **already functionally dead** (UBSan: member call on null pointer; a global object asked for the instance before static initialization). The suite was 177/177 FAILED. **"0 reports" can mean "the thing no longer works". You must first confirm that the function is still alive.** |
| Collecting the ZMQ pool's threads inside atexit | Rejected | The place is wrong: library static destruction happens after atexit. The right place is a guard object declared later in the same TU. |
| Widening the server's processing-thread count to follow the client's parallelism (`ThreadPoolZmqActor_MAX_THREAD_NUM`) | Rejected | While the client was still queueing, the server going from 1 to 8 changed throughput not at all. After the client was fixed, keeping the server at 1 still gave 4-6 times. Raising it to 4 costs 3 extra threads plus several sockets per process and gains nothing, and it immediately turns soak red (filesBefore 25→27). The default stays 1. |
| Believing that `HashUUID` using only the last 8 bytes of a UUID hashes metadata into one bucket | Rejected | Measured, every ID in libcore.so: uuids=527, distinct HashUUID=316, distinct low8=316, map size=316 → of 527 entries only 316 are distinct UUIDs (the same interface implemented by several coclasses is collected repeatedly), **zero collisions**; 1 million Gets = 5.3 ns each. It is not a bottleneck. Leave it alone. |
| Measuring the effect of a change by a crash rate (n/20) | Rejected (at the method level) | The same code at different times can be 3/10, 6/10, 9/20. **Do not compare crash rates across time.** Use a deterministic count instead (the thread count in `/proc/self/task`, the entry count in `/proc/self/fd`, a comparison of fault addresses). |
| Following a teardown crash with gdb | Rejected | gdb itself disturbs the timing. Four attempts never reproduced it. And an Asan report at exit time is always only three lines, header+ERROR+READ (`symbolize=0`, `halt_on_error=0`, and `sleep_before_dying` all do nothing. Do not try them again). |
| Locating a teardown UAF by reading the Asan stack | partly ineffective | The stack is often unavailable. The effective substitute is matching **the fault address** against addresses the code prints (`&mWorkerList[i]`, `&worker->lastAccessTime`, and the like). |
