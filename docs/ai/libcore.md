# libcore.md — the libcore component: place, structure, invariants

State: **Current**.

---

## 1. Where it sits

```text
libcore is not part of the Runtime. It is "the first component built on the Runtime, and also the largest one".
        libcore.so ──depends on──> comort.so        (a reverse dependency does not exist)
```

It is made of CDL contracts (`libcore/cdl/…/*.cdl`, 277 of them) plus C++ implementations (`libcore/src/como/**`, about 380 .cpp files),
and `CBootClassLoader` loads it the way it loads any ordinary component.

**The objects it is shaped after**: `java.lang` / `java.util` / `java.io` / `java.net` / `java.text` / `java.security` (Android libcore / luni).
A CDL comment says it outright: "…the counterpart of java.lang.Math (see libcore/luni java/lang/Math.java)".

```text
Invariant:  A "static member" of a Java class is declared in COMO as an ordinary method — and it is declared
            on the Class interface under that coclass's own namespace (como::core::MathStatic
            ::Class, CharacterStatic::Class, ByteStatic::Class …). The same
            coclass serves them together. They are not put on the instance interface.
Violation:  Making them C++ static member functions, or adding them to the instance interface.
Reason:     CDL has no static members, and a capability has to be able to "pass through C++, FFI, ArkTS, and RPC" —
            a static member is not an object member that can be called. Only an interface method has an object identity
            that a Proxy/Stub can carry across a boundary. The Class interface is the place left for exactly this: a
            namespace can have only one, so each coclass opens its own, and the interface holds only the static methods
            of that one class of its own. Constants stay on the instance interface (E / PI are on IMath, MIN_RADIX
            and the rest are on ICharacter), consistent with the existing practice of Byte and those six classes.
            Already migrated this way: Boolean / Byte / Short / Integer / Long / Float /
            Double / Character / Math. Three that are still the old spelling (declared on the instance interface):
            ISystem, IModifier, IClass.
```

> **The FFI / ArkTS boundary: Unconfirmed.** This tree contains no FFI/JNI/ArkTS binding code. `cdl` and `docs/libcore/libcore_gap.md`
> mention these consumers only in comments. What can be settled is that "the public contract is designed in a shape they can consume".

## 2. Two layers

```text
① The layer that faces applications (coclass / interface)
   Thread / ThreadGroup / ThreadLocal / SyncObject / Runtime / System / Math / Class /
   Constructor / Field / Method / Member / ClassLoader / StringFactory /
   CBoolean CByte CChar CCharacter CShort CInteger CLong CFloat CDouble /
   StringBuilder / StringBuffer / io / util / net / text / security …
        │  a set of free functions in nativeapi.h: CreateNativeObject / NativeObjectLock /
        │  MonitorEnter / … friend class NativeThread in Thread.h
        ▼
② The Native* layer (a family of internal mechanisms from Android ART, rewritten)
   NativeThread / NativeThreadList / NativeMonitor / NativeMonitorPool / NativeLockWord /
   NativeObject / NativeRuntime / NativeRuntimeCallbacks / NativeMapData /
   NativeScopedThreadStateChange / NativeTimeUtils / NativeBacktrace / NativeFaultHandler
```

**The division of labor between these two layers must be kept clear**: ① is the API surface for the application layer, and ② is the real implementation of mechanisms such as threads and locks. The doors between them are very few, and they are all concentrated in `nativeapi.h`.

## 3. Key invariants

```text
Invariant:  A set of Monitor semantics (wait/notify/reentrancy/recursion) lands entirely on NativeMonitor + NativeThread.
            Thread / SyncObject on the application side only forward the call (COMO_INTERFACE_IMPL_1(SyncObject, Object, ISynchronize)
            — every method in there is only one layer of forwarding, such as CreateNativeObject / NativeObjectLock).
Violation:  Rewriting a set of lock state in the upper layer of libcore, or storing holder information somewhere other than NativeMonitor.
Reason:     If the two sides' state falls out of sync, the path Thread::Init → ThreadGroup::AddUnstarted → NativeMonitor::Lock
            is the first to go wrong (the historical UAF happened right here).
```

```text
Invariant:  The identity of a monitor's holder is not a pointer. It is a token of "number + generation".
Violation:  Any dereference such as owner->GetThreadId() / owner->ShortDump() (including a diagnostic path that exists only to print a log).
Reason:     The holder thread may already be dead, and the object already freed. A thread number is also reused by a later thread → another thread can impersonate the owner.
Fix:        NativeMonitor::mOwnerToken + NativeThreadList::mIdGeneration + NativeThread::GetThreadToken()
            (commits ff84befb, 6c7e9689). See design-decisions §11.
```

```text
Invariant:  Each thread's NativeThread is registered by NativeThreadList. The current thread obtains the one that belongs to it through TLS.
Violation:  Maintaining a pthread key yourself, or expecting pthread_self() to be unique.
Reason:     pthread_self() is reused over and over (an independent experiment: 300 threads received the same value),
            so a test such as `mPthreadSelf != pthread_self()` cannot stop "the leftover pointer of the previous thread being picked up by the next thread".
```

## 4. How this relates to the existing project documents

| Document | Contents | How to use it |
|---|---|---|
| `docs/libcore/libcore_inventory.md` / `.json` | The public-contract inventory: 265 interfaces / 138 coclasses / 3160 members | regenerate with `python3 tools/libcore_inventory.py` |
| `docs/libcore/libcore_gap.md` | The gaps relative to java.lang, the priority order, and recorded deviations (for example, a transcendental function's ULP does not match OpenJDK) | read it before you add or change a libcore public contract |
| `docs/issues/libcore-native-thread-uaf.md` | A UAF recorded on 2026-09-23 | **out of date**. See `known-issues.md` |

## 5. What to watch when you change libcore

1. **A header change must be deployed**: `comort` uses the headers deployed under `bin/target/inc`. Changing a header without rebuilding `comort` makes the ABI disagree.
2. **Changing a `.cpp` and then only `make comort` does not refresh libcore**: you must `make build_libcore` (if needed, touch `libcore/src/MetadataWrapper.cpp` to force it) + `make comort` + `make install`
   (`install` reports `Error 1` at the end because `ReferenceTypeTest.so` is missing. That is harmless).
3. **Beyond a public-contract change, the inventory must be regenerated** (`tools/libcore_inventory.py`). Otherwise `docs/libcore/*` disagrees with reality.
4. **The release tree has `-fvisibility=hidden`**: every class in libcore that an external test uses must be `class COM_PUBLIC X`,
   or it cannot be linked (this one has been stepped on many times, in memory).
5. Instrumentation: the Coclasses that libcore ships in bulk (`CInteger` and the rest) are themselves the most comfortable test objects —
   a large number of cases in `test/bug_hunting/*` use `CID_CCharacter` directly for creation / metadata / CDL boundary experiments.

## 6. A quick lookup for "the boundary between Libcore and the Runtime"

| Question | Answer |
|---|---|
| Want to offer an application a lock? | Use libcore's `SyncObject` / `Thread`. Inside the Runtime, use pthread directly, or `Mutex` / `pthread_mutex_t` |
| Can the Runtime use a libcore class? | No |
| Where is `Thread` implemented? | `libcore/src/como/core/Thread.cpp` + `NativeThread*` |
| Where is `monitor` (the monitoring service)? | `como/runtime/monitor/` (unrelated to `NativeMonitor`) |
| A new data structure that must be exposed? | First look at libcore's `docs/libcore/libcore_gap.md`. The APIs that should be filled in are already listed there |
