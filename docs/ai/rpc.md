# rpc.md — Proxy / Stub / Parcel / channel

State: **Current**.

---

## 1. Three shapes of a call

| Shape | Path | Does it use a parcel | Use |
|---|---|---|---|
| Local direct call | caller → virtual function → implementation | no | an ordinary call inside a process |
| Local RPC | `CoCreateStub(obj, RPCType::Local, stub)` → `stub->Invoke(argParcel, resParcel)` | yes | serialization-boundary tests, and a call that carries a monitor record |
| Cross-process RPC | `CProxy` → channel (DBus / ZeroMQ / Binder) → the server-side catching thread → `CStub` | yes | a real cross-process call |

**The three share the same proxy/stub + parcel**, so when you change the parcel layout or the unmarshal logic, all three shapes have to be considered.

## 2. Packet format (already checked against the current code)

The request (`CProxy::ProxyEntry`):

```text
[Integer RPC_MAGIC_NUMBER][Integer interfaceIndex][Integer methodIndex + 4][Long uuid64][parameters…]
             4               4                       4                        8
   scalars inside a parcel are aligned to 8 → after three Integers the Long starts at offset 16 → with no parameters the call header is 24 bytes
```

The reply packet (the `CStub` side):

```text
[Integer RPC_MAGIC_NUMBER][Long uuid64][return values / out-parameters…]
   when reading the result, SetDataPosition(0) reads the magic, and only SetDataPosition(8 * 2) starts reading the result
   (the unmarshal side itself is SetDataPosition(8 * 3))
```

> **Invariant**
>
> ```text
> Invariant:  The length of the call header is 24 bytes (not 20).
> Violation:  A hand-written parcel writes only a 20-byte header (Integer+Integer+Integer and then a Long immediately).
> Reason:     Scalars are aligned to 8. The 20-byte spelling "looks like it works" only because the server ignored that failed ReadLong.
> ```

> **Invariant**
>
> ```text
> Invariant:  A method index has to be + 4 to reach the metadata (methodIndex + 4).
> Violation:  Asking the metadata directly with the index the caller gave.
> Reason:     The first four entries of every interface's method table are the four methods that belong to IInterface itself.
>             This value is cached in InterfaceProxy::mMethods when the proxy is built — do not ask the metadata again on every call.
> ```

### 2.1 Byte order and alignment (the only convention the three channels share)

`CDBusParcel`, `CZMQParcel`, and the parcel on the binder side share the same layout. `WriteAligned<T>() /
ReadAligned<T>()` and `Write() / WriteInplace()` divide the work as follows:

* **A scalar**: first `ALIGN8` lifts the position to an 8-byte boundary, then `sizeof(T)` bytes are written
  (`CDBusParcel.cpp:1344 / 1366`);
* **A variable-length block** (String, Array, a whole struct): after the write, the position is padded to the tail by `ALIGN4`
  (`len <= ALIGN4(len)` at `CDBusParcel.cpp:1105-1125`, and `padded` at `1163`).

The 24-byte header in section 2 is the direct consequence of these two rules: three Integers occupy 12 bytes, and `WriteAligned<Long>`
will not write until it has lifted the position to 16.

> **Invariant**
>
> ```text
> Invariant:  A multi-byte scalar inside a parcel is in host byte order — a parcel does no conversion at all.
> Violation:  Believing that what lands on the wire is network byte order, or, the other way around, believing that a
>             #pragma pack(1) struct can be memcpy'd straight in as a parameter.
> Reason:     `grep -rn 'ntohl\|htonl\|bswap' como/runtime/rpc/` hits nothing.
>             Same-machine cross-process therefore never goes wrong. There is still no converter between machines of different byte order.
>             This is a pre-existing constraint. See section 10.
> ```

> **Note**
>
> The `Int64` in `como/runtime/util/int64.h` is a `#pragma pack(1)` union. What it describes
> is the byte arrangement **in memory** inside one 8-byte value. It is not the same thing as the alignment rules above: using it
> to work out an offset inside a parcel is wrong (a parcel's `WriteAligned<Long>` lifts to an 8-byte boundary,
> while `Int64` as a struct member is aligned only to 1 byte). How it is used itself is safe. See the comments in that file.

### 2.2 The third parameter of `dbus_message_iter_append_fixed_array` (measured, dbus 1.12.20)

The shape of this one is "it looks like the data should be passed, but what must be passed is the address of the pointer". All 11 call sites in the repository are the latter.
**Do not go and "fix" them into the former** — that dies on the spot.

```text
value == the address of "the pointer that points at the data", not the data itself
what libdbus does to it is *(void **)value
```

Measured (libdbus 1.12.20 on this machine, `DBUS_TYPE_BYTE`, `n_elements = 4`, payload = `"ABCD"`,
probe `/home/xilong/hd8t/tmp/como-probe/append_fixed_array.c`):

| What was passed in | Result |
|---|---|
| `&ptr` (ptr is a pointer variable, pointing at the payload) | ✓ goes on the wire as `41 42 43 44` |
| `ptr` | ✗ SEGV, crashing in `_dbus_string_copy_len` |
| `payload` (the array name; the value = the first address) | ✗ SEGV |
| `&payload` | ✗ SEGV |

So:

* **There is a pointer or handle variable**: pass its **address**. What `HANDLE resData` (`uintptr_t`) obtains through `GetData()`
  is the address of the data. `&resData` is exactly the address of "the eight bytes that hold the address", and libdbus dereferences once and reaches the data.
* **There is an array name**: first `const void *p = arr;`, then pass `&p`. Passing `arr` or `&arr` directly is the same mistake
  (the two have the same numeric value, so the mistake made is the same one).
* **Inside `append_basic` it is the reverse**: `append_basic(&iter, DBUS_TYPE_STRING, &str)` wants the address of the value itself.
  The two APIs sit very close together. In `DbusUtils::SendSignalWithArray` the same `data` variable is used both ways,
  and that is the correct spelling. Do not change one side in order to "unify" them.

Call sites already checked one by one as the correct form: `CDBusChannel.cpp:613 / 782 / 1401 / 1516`,
`monitor/DbusUtils.cpp:209`, `tools/comonitor/main.cpp:774`,
`test/runtime/rpc/clientMonitorDBus/main.cpp:179`,
`servicemanager/{lib,exe}/linux/ServiceManager.cpp`.

> **Invariant**
>
> ```text
> Invariant:  The value of append_fixed_array is passed as the address of "the pointer that points at the data".
> Violation:  Passing the data itself — an array name, or the value of the handle that GetData() handed back.
> Reason:     libdbus reads *(void **)value. Give it the data, and it derefs the first eight bytes of the data,
>             and SEGVs on the spot inside _dbus_string_copy_len (it does not write a wrong value; it blows up directly).
> ```

## 3. The Proxy side

```text
InterfaceProxy::ProxyEntry()
  GET_REG() grabs the caller's parameter registers (at compile time it must be no_sanitize_address / no_sanitize("thread"); see §9)
  → find interface(method) → pack argParcel → choose a path:
      no timeout declared (mTimeout == 0): this thread calls mChannel->Invoke directly, and passes the deadline to the transport with CallTimeout
      a timeout was declared: hand it to a worker of ThreadPoolChannelInvoke (TPCI)
  → the reply packet: resParcel->SetDataPosition(0) reads the magic, SetDataPosition(8*2) reads the result
  → an array parameter is checked for its element type with CheckArrayElementKind(param, array)
```

* The unit of a timeout is **microseconds** (`const Long timeout` in the CDL).
* Direct send versus the thread pool is a **decision made after measurement** (`performance.md`): 24 callers,
  the thread-pool version at 38k calls/s (the worker is the concurrency ceiling; 8 workers make 24 callers queue), and 55k after direct send plus a widened connection count.
  A call that declared a timeout **must** go through a worker: a call that is blocked cannot "be taken back".

## 4. The Stub side

```text
InterfaceStub::Invoke(argParcel, resParcel)
   UnmarshalArguments → every item must be asked for its ECode; on failure, return. Do not "log a line and then call through anyway"
  → call the target method
  → write the return value / out-parameters into resParcel: WriteInteger(RPC_MAGIC_NUMBER) + WriteLong(uuid64) + the values
```

> **Invariant**
>
> ```text
> Invariant:  The ECode of every Read* must be received. Failing to read it out means "this call has no parameters / has no answer".
> Violation:  ReadInteger(magicParcel); (the return value is dropped) + the variable is not initialized → leftover stack contents are used for the comparison,
>             and then printed: what `Bad result packet: Magic Number: 0x...` speaks of may not be a number from the packet at all.
>             Likewise, the stub side once "logged and ignored" every failed read → a request missing parameters was still called, using uninitialized values.
> Fix:        CStub::UnmarshalArguments returns ec when a read fails. The two reply-packet sites in CProxy (including near line 2085)
>             initialize the variable and test the ECode.
> Regression: test/bug_hunting/rpcproto.
> Similar code: any spelling of Read*/Write* that does not ask the return value afterwards — after fixing one site, search the whole tree for the bare calls. Do not change only one place.
> ```

> **Invariant**
>
> ```text
> Invariant:  An answer is the kind of thing that is "written complete in one go". The header (RPC_MAGIC_NUMBER + uuid64) and the Write* of every out-parameter
>             must be asked for their ECode. When a failure is asked, answer this call as a failure, and hand the caller not a single byte.
> Violation:  On a write failure the original code still returned the method's own return value (NOERROR), and handed the caller a packet with only half of it left. The other side
>             reads the result by offset, so the value missing from a short packet is read as the bytes of the value that sits after it.
>             There is a second layer: a parcel's Write treats a failed GrowData (past ComoConfig::MAX_SIZE_Parcel)
>             as "it was not written, but it is not an error" — it returns mError, and at that moment mError is still NOERROR,
>             so even if the caller checks the return value, it is told "it was written". Fixing both layers is what makes it useful.
> Fix:        CStub::MarshalResults records the first failure but finishes the loop (out-parameters still have to be handed back; missing one means missing it for good);
>             when the header write fails it still calls MarshalResults(noParcel) so that the parameters are released, then sets resParcel empty and returns failure;
>             CZMQParcel/CDBusParcel::WriteInplace writes the cause of the failure into mError, and Write's fallback never answers NOERROR.
> Regression: two cases in test/bug_hunting/rpcproto. See testing.md §5.6.
> Similar code: WriteInterface of the three parcels (first write a "is there one" TAG, then write the object itself) and
>               the packet-assembly site in servicemanager are the same pattern, and were fixed together. The binder / android subtree is not built on this machine.
> ```

> **Invariant**
>
> ```text
> Invariant:  After an array is read back, the kind claimed in the bytes must be checked against "the element type the method declared".
> Violation:  Reading by whatever kind the bytes say → the declared byte count is wider than the actual one → an out-of-range read.
> Fix:        CheckArrayElementKind(param, array) (comorpc.h/.cpp). Both CProxy and CStub call it after reading an array back.
>             The GetElementType loop that unwraps a nested array in MarshalUtils must also break on failure or on an empty value.
> ```

> **Invariant**
>
> ```text
> Invariant:  An empty parcel / an empty SetData must also let go of everything it held before.
> Violation:  Array's FreeData returns immediately when size == 0 → the data that was there leaks.
> Fix:        Commit 242bf7e1.
> ```

> **Invariant**
>
> ```text
> Invariant:  The caller must create two parcels: argParcel and resParcel.
> Violation:  resParcel is passed as nullptr.
> Reason:     InterfaceStub::Invoke writes the answer into resParcel and dereferences it (a null pointer SEGVs directly near CStub.cpp).
> ```

## 5. Channels, and who holds them

| Channel | Directory | Who provides the threads |
|---|---|---|
| D-Bus | `rpc/dbus/` (`CDBusChannel`) | the dispatcher pool, TPCI; the connection-count ceiling `ComoConfig::DBUS_CLIENT_CONNECTION_MAX_NUM` (once 10 → 20) |
| ZeroMQ | `rpc/ZeroMQ/` (`CZMQChannel`, `CZMQUtils`, `ThreadPoolZmqActor`) | TPZA: each worker's own REP socket; the client has one REQ socket per thread |
| Binder | `rpc/binder/` | not built in this tree |

**The ZeroMQ client**: `ZMQ_REQ` requires a strict send→recv alternation, so several threads sharing one socket is impossible.
It is now `static thread_local PerThreadRequestSockets`, not an `mSocket` member (when many threads share one channel object, they overwrite each other).
The server's processing-thread count (the worker count of `ThreadPoolZmqActor`) **keeps the default of 1** — changing it gains nothing and turns soak red. See the rejected table in `design-decisions.md`.

## 6. The exported-object registry and the service lifetime

`rpc/registry.*`: `RegisterExportObject` / `UnregisterExportObject` / `UnregisterExportObjectById`,
and one mark for a system service: `MarkExportObjectAsService` / `IsExportObjectService`.

> **Invariant**
>
> ```text
> Invariant:  When a caller lets go of a remote object (Object_Release / ReleasePeer / IProxy::ReleaseStub),
>             what is unregistered is only "the copy it holds itself". If this exported object is a service, the entry must stay.
> Violation:  Both paths UnregisterExportObjectById → a service that AddRemoteService put there is deleted too.
>             Symptom: run an ordinary client once, then run a concurrent client → the latter is entirely red. The name is still in servicemanager,
>             the process is still alive, but the server answers `GetComponentMetadata: Bad eventCode 0x80000007`.
> Reason:     A service is a daemon, and it is shared by many callers. Its life is the registrant's responsibility. It does not belong to any one caller.
>             Who is a service: the only place that can say it accurately is CZMQInterfacePack::SetServerName (that is exactly what AddRemoteService does).
> Regression: ClientZmqConcurrentTest.AServiceIsStillThereAfterACallerHasLetGoOfIt (commit 5563fa60)
> ```

## 7. servicemanager

The server calls `AddRemoteService(host, name, …)`, and the client calls `GetRemoteService(name)`. It is a separate process.
The name table and "the service can still honor a call" are two different things (see the Invariant above).

**A pit of a cross-process bench**: the client must first `ComoConfig::AddZeroMQEndpoint` and register three endpoints
(by default localhost 8085 / Service1 8082 / ServiceManager 8088). Otherwise `GetRemoteService` obtains nothing.

## 8. How to test the RPC layer inside one process (no need to start a second process)

```text
Create an object of any libcore coclass
→ CoCreateStub(object, RPCType::Local, stub)
→ CoCreateParcel(RPCType::Local, parcel)   // two of them: argParcel and resParcel
→ parcel->SetData(bytes, size) (it copies)
→ stub->Invoke(argParcel, resParcel)
```

* When a packet is built by hand, **a 24-byte call header must be written before the parameters** (magic / interfaceIndex / methodIndex+4 / uuid64).
  Otherwise the first parameter fails to read, and it shows up as null.
* To walk the methods that can be tried: `IMetaComponent::GetAllCoclasses` → `IMetaCoclass::GetAllInterfaces` /
  `IMetaInterface::GetMethod`, and use `IMetaParameter::GetIOAttribute()` / `GetTypeKind()` to filter out methods that have an IN parameter.
  A known fact: in libcore, only the first parameter of `SetChoices([in] Array<Double> limits, [in] Array<String> formats)` is an IN array whose elements are wider than 1 byte.
  There is no IN `Array<Long>`. There are many IN `Array<Char>` / `Array<Byte>`.

## 9. Two hard constraints at the compilation level

1. `InterfaceProxy::ProxyEntry()` uses `GET_REG()` to grab the caller's parameter registers,
   so it must be `__attribute__((no_sanitize_address, no_sanitize("thread")))`:
   under TSan, `__tsan_func_entry()` is called before the first statement and rewrites rsi/rdx/rcx/r8/r9 →
   the first RPC call gets `DEADLYSIGNAL` while unpacking the reply packet (both the DBus channel and the ZeroMQ channel).
2. When a runtime `.cpp` is compiled into a test binary, `Mutex` is not `COM_PUBLIC` (the release tree has -fvisibility=hidden) →
   `Mutex::Lock` cannot be linked. Inside that kind of binary you may use only exported things, or plain pthread (TPCI's `sInstanceLock` was changed to `pthread_mutex_t` for exactly this reason).

## 10. Known leftovers (details in `known-issues.md`)

* `CZMQUtils::get_monitor_event` (near CZMQUtils.cpp), when reading the first frame of a zeromq monitor, does not ask `zmq_msg_size`
  and reads 6 bytes with `*(uint16_t*)` / `*(uint32_t*)`.
* The ZMQ exit-time teardown UAF: there is still one class of address that has not been recognized.
* ZeroMQ exit-time noise: a teardown ERROR such as `Context was terminated` is pre-existing.
* A parcel does no byte-order conversion (§2.1): on the wire it is host byte order throughout. Interoperation between machines of different kinds depends on a converter that does not exist yet.
  Two places derived from it: `mac.cpp` overwrites the low 16 bits with `*(Short*)&uuid64` (it holds only on little-endian),
  and the `Int64` in `int64.h` is a `pack(1)` byte view (members named by bit weight are independent of byte order; members named by subscript are not).

## 11. The monitoring switch: a coclass's `monitor` constant (2026-10-05)

```text
coclass CServiceMonitor
{
    const Long monitor = 1;          // this is the one: every call of this coclass has to be recorded
    interface IServiceMonitor;
}
```

> **Invariant**
>
> ```text
> Invariant:  A coclass that says it wants to be watched is watched starting from its **first call**,
>             and not starting from the moment some process happens to send the "start monitoring" command.
> Violation:  After CStub/CProxy::CreateObject reads this constant it only sets mMonitorInvokeMethod = true
>             and stops there. The queues that a record has to be written into are built by StartRuntimeMonitor(). Before they are built,
>             every call is silently dropped because it is "written into something that is not there" — however clearly the coclass says it, it does no good.
>             This is the dividing line between "the constant switch" and "the command switch": a command builds the queues itself. A constant does not.
> Fix:        At the two places that read the constant (CreateObject in CStub.cpp / CProxy.cpp), call
>             RuntimeMonitor::StartMonitorOnce(). It starts only once per process. The queues are shared by the process,
>             so "every object calls it once" does not build them again.
> Regression: test/runtime/rpc/clientMonitorZMQ — send not a single command, call directly, then look at
>             this process's queue and **the server process's** queue (the server-side copy needs a 200 ms cooldown, otherwise
>             what is seen is the moment before it has been written in, and the case is falsely green). The second coclass of the same component does not declare
>             this constant, and those two cases assert "there is not a single record", which is what pins this switch down on its own.
> ```

> **Invariant**
>
> ```text
> Invariant:  When a component is asked for a class factory and it cannot hand one over, it must answer failure. It must not answer NOERROR and then give an empty object.
> Violation:  The generated soGetClassObject() answers NOERROR when this coclass is absent, and the object is empty
>             (at the end of RPCTestUnitPub.cpp: "it got done" and "there is nothing to hand over" are the same answer),
>             and CoAcquireClassFactory immediately does object->AttachMetadata() → SEGV at 0x0.
>             The situation that hits it most often is "the CID being asked is not the one this component computed". See testing.md §5.11.
> Fix:        An empty object answers E_CLASS_NOT_FOUND_EXCEPTION and logs one line (print the coclass's number —
>             "this component does not have it" and "this component cannot be read" are two different things).
> ```

A `.cdl` **does not write** `uuid(...)`. That is left to cdlc, which computes it with `CityHash128` (deterministic; the three generated products agree).
The moment the two sides disagree, it is the crash of the second item above, and the only hint before the crash is that log line.
How to clean the generated products and rebuild is in `testing.md` §5.11.

## 12. Monitoring commands go over D-Bus (`RuntimeMonitorDBusMessageProcessor`, 2026-10-05)

A monitoring command has two paths: the ZeroMQ one (one peer asks by name, `RuntimeMonitorMsgProcessor`) and
this D-Bus one (`DbusUtils::ListenForMsg` receives a signal → `RuntimeMonitorDBusMessageProcessor`).
The two paths ask the same set of commands, and the answers are the same set of answers — how a command's bytes become an answer
exists in only one copy inside `RuntimeMonitor.cpp` (`AnswerRtmCommand`, and both paths call it).

```text
The question (any process can ask; it is not point to point):
    signal  path=/como/monitor/CRuntime  interface=como.monitor.IRuntime
            member=COMO_Monitor_Command
            ay     ← the bytes of one command (an RTM_Command header + optional text)

The answer (the same process answers; whoever asked receives it itself):
    signal  member=COMO_Monitor_Answer
            ay     ← the command's answer; not answering means it did not get done
```

> **Invariant**
>
> ```text
> Invariant:  What is asked and what is answered are **two** signal names.
> Violation:  If they share a name, the answer itself is also a command — the same process hears its own answer and asks once more,
>             and the one who receives them cannot tell which one is the question it sent out. The names are written in DbusUtils as
>             MONITOR_COMMAND_SIGNAL / MONITOR_ANSWER_SIGNAL, and both sides take them from there.
> ```

> **Invariant**
>
> ```text
> Invariant:  A command that did not get done is **not answering**, not answering with an empty one.
> Violation:  The answerer drops the ECode and sends an ay out anyway — the one who asked sees "there is an answer" and treats it as done,
>             while in fact nothing was done. (The same item also governs the default branch of `AnswerRtmCommand`:
>             something such as CMD_Server_Activate_InvokeMethod asks the **channel**, not these queues,
>             and answering "it got done" here is lying.)
> Regression: test/runtime/rpc/clientMonitorDBus temporarily changes the default branch to NOERROR,
>             and that one case goes red immediately.
> ```

Three places that are easy to miss (all of them have actually been missed):

1. **The match rule**: a connection that has no `dbus_bus_add_match` receives nothing, and `ListenForMsg` waits
   quietly until it times out. The rule is added once inside `AddMatchRule()` (the same name is added only once).
2. **Drain**: `dbus_connection_pop_message` must pop until empty, and unref the ones that are not its own —
   leaving them there means one unrelated message dropped for every one that arrives, and the wait ends early at the first unrelated message.
3. **Something that is not a command**: anything shorter than `sizeof(RTM_Command)`, and anything whose parameter is not a byte array (the bus
   has plenty of signals of that kind), is uniformly `E_ILLEGAL_ARGUMENT_EXCEPTION`. Do not read one more byte downward.

> **Invariant**
>
> ```text
> Invariant:  The code covered by `#ifdef COMO_WITH_RPC` inside `RuntimeMonitor.cpp` is actually compiled.
> Violation:  add_definitions(-DCOMO_WITH_RPC) in `como/runtime/CMakeLists.txt` is written
>             **after** add_subdirectory(monitor), and add_definitions() covers only this directory and the directories
>             added after it — the monitor directory receives not a single character of it. So the three places where the monitor writes a record onto the bus,
>             SendSignalWithArray, have never been compiled into comort.so.
> Fix:        Inside monitor/CMakeLists.txt, in the same
>             if branch as its two set(MonitorWithDbus_*) lines, add_definitions(-DCOMO_WITH_RPC).
> Criterion:  nm -D comort.so | grep RuntimeMonitorDBusMessageProcessor produces output;
>             and the CXX_DEFINES in out/target/<tree>/como/runtime/monitor/CMakeFiles/RuntimeMonitor.dir/flags.make
>             must contain -DCOMO_WITH_RPC.
> ```

**The test technique** (`test/runtime/rpc/clientMonitorDBus`; one process plays both sides):

* Receiving and asking must be **two** connections, both using `dbus_bus_get_private()`: `dbus_bus_get()` hands the same connection
  to everyone who asks, and one connection cannot receive a signal it sent itself (the one who asks therefore waits forever for an answer).
* After asking, **retry**: the match rule on the listening side may not have been added yet, and that one send is dropped.
  (Inside `Ask()`, one send waits at most 300 ms, and it retries 40 times.)
* Before asserting "there is no answer", first ask a command that **certainly has an answer** (`CMD_Server_CpuMemoryStatus`) —
  otherwise "nothing came" may only mean nobody is listening.
* No servicemanager is needed, and no peer process is needed: the object is built locally (`CoGetComponentMetadata` +
  `GetCoclass` + `CreateObject`), the command goes over the bus, and the answer goes over the bus too.
* On the aubsan tree, do not assert `totalAllocdSpace > 0`: there `mallinfo2()` is all zeros (the allocator that was asked is not
  the one that is allocating), and the cpu usage of a process that is waiting on the bus is 0 in the first place. Asserting the shape (exactly as many
  bytes as one `RTM_CpuMemoryStatus`) is enough.

## 13. `tools/comonitor`: a tool that keeps reading monitoring data (2026-10-05)

The commands of the two paths are the same set, and the answers are the same set, but **who is being asked** is different. This is the place most easily gotten wrong
when using it:

* `-t zmq` is **point to point**: it takes the service's proxy from servicemanager by the name started with `--service`,
  asks through `IProxy::MonitorRuntime`, and only that one peer answers. What is asked is "the calls this service is serving"
  (`invoke-server` / `dump-server`). servicemanager needs to be running, and the name has to be set up first with
  `AddZeroMQEndpoint` (the tool sets up `localhost` / `Service1` / `ServiceManager` by default,
  and others use `-e <name>=tcp://<host>:<port>`).
* `-t dbus` is a **broadcast**: the command is one `COMO_Monitor_Command` signal. Every COMO process on the bus that is listening
  answers `COMO_Monitor_Answer`, and every answer carries the sender (`from :1.234` in the output). So
  `--serve` (the half that does the answering) plus one asking process is the smallest two-end run against each other — `test/runtime/rpc/
  clientMonitorDBus` plays both sides inside one process, and this tool splits them into two processes.

> **Invariant**
>
> ```text
> Invariant:  `activate` / `deactivate` can be asked only over ZeroMQ. They cannot be asked over the bus.
> Violation:  They ask the **channel** (tell the other side to write down the calls that pass through this channel). They do not ask those queues.
>             `AnswerRtmCommand` answers E_NOT_IMPLEMENTED for them, and this bus half is "if it did not get done, do not
>             answer" (see the Invariant in §12), so asking them over dbus is forever only "nobody answers".
> ```

When the tool reads an answer, two places must follow `#pragma pack(4)`: the `Long` inside `RTM_CpuMemoryStatus` and `RTM_InvokeMethod`
stands on byte 4, so every field is **copied out and then read**. The `coclassID.mCid` of `RTM_InvokeMethod`
is an **offset**, not a pointer. `RuntimeMonitor::DeserializeRtmInvokeMethod` has to turn it back into a pointer first
(the tool copies one first and then hands that copy over; what gets rewritten is its own copy).

`invoke-*` gives only one record at a time, and **once it is read away it is gone** — when the same queue has two readers, each sees only its own
share (so a process such as `testMonitorZMQCli` that "calls and then reads itself" drains the queue first). When the queue is empty,
`dump-*` answers `[]`, and `invoke-*` answers `E_OUT_OF_MEMORY_ERROR` (in the current code, "not a single record was produced"
is said this way). Neither of the two is "nobody answered". The tool prints these three situations as separate, different lines.

See `tools/comonitor/README.md` for the detailed usage.
