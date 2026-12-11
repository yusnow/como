# test/llm_device — an agent that has never seen this device

This set of tests is not there to test an LLM, and it is not there to test MCP. Using the LLM/MCP shell, the only thing it does is one thing: put the COMO runtime in front of **a caller who knows nothing about it**, and see whether its things can be asked out, called, and called for a long time.

Not one word in the whole body of code writes what some capability is called, or what parameters some method wants. Everything is asked out of the runtime's metadata. So any place the metadata lies, and any place the reflection layer cannot keep a promise of its own, shows itself on the spot in this agent's hands — that is the reason it exists.

Three pieces:

```
component/   the device: an ordinary component (CDL + a C++ implementation), whose contents are ten capabilities of a fictional consumer-electronics device
agent/       the bridge: mcpbridge turns the reflection API into JSON; two things sit on top of it
                 testLlmDevice   in-process gtest cases (11 groups)
                 mcpDeviceServer the same set of actions, over a stdio pipe
arkts/       the caller at the other end of the pipe (currently the Node twin, deviceAgent.js)
```

MCP takes up only this much room here: one stdio pipe, one JSON-RPC object per line. **Anything that can start a child process can connect**; and because of that, the question "what can people outside actually make of COMO" does not have to be hard-coded inside the test process.

---

## 1. How to build

`test/llm_device` is already registered in `test/CMakeLists.txt` (line 30). Three targets:

```bash
source build/envsetup.sh          # note: it changes the current directory
como_linux_x64                    # the target function must be called once, or OUT_PATH has no value
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable     # needed only when cmake has to be run again

cd "$OUT_PATH" && make -j16 DeviceCapability testLlmDevice mcpDeviceServer
```

cmake's `COPY` puts `DeviceCapability.so`, `testLlmDevice`, and `mcpDeviceServer` into `bin/target/como.linux.x64.rls/` (that is, `BIN_PATH`). What is needed at run time: the two executables find the component `.so` through `LIB_PATH`, and find `comort.so` through `LD_LIBRARY_PATH`.

## 2. Three ways to run

### 2.1 The in-process set (gtest)

```bash
source build/envsetup.sh; como_linux_x64
export LD_LIBRARY_PATH=$OUT_PATH:$OUT_PATH/system
cd /home/xilong/como/como                 # back to the source root
./bin/target/como.linux.x64.rls/testLlmDevice
```

11 groups, 11 cases: `LlmDiscovery` (can it be discovered), `LlmMetadata` (does the metadata say it clearly), `LlmInvocation` (can it be called), `LlmErrors` (when it refuses, does it say why), `LlmRecovery`, `LlmTasks`, `LlmLifetime` (reference counts), `LlmLongRun`, `LlmResources` (threads/fds/memory), `LlmConcurrent`, `LlmReport` (the summary report after one run finishes).

The two lines at the end of a run, `CzmqRecvMsg error, Context was terminated`, are existing noise from the ZeroMQ shutdown, and have nothing to do with this directory.

**Why the server does not carry the test prefix**: `runAllTests.sh` looks for binaries with `-name 'test*'` under `${OUT_PATH}/test/${TEST_NAME}`; and this one is a server driven by someone else, has nothing of its own that can be asserted, and should not enter the suite.

### 2.2 Server smoke

```bash
source build/envsetup.sh; como_linux_x64
cd /home/xilong/como/como
printf '%s\n' \
 '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{}}' \
 '{"jsonrpc":"2.0","id":2,"method":"tools/list"}' \
 '{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"device_create_object","arguments":{"capability":"CDeviceInfo"}}}' \
 '{"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"device_invoke","arguments":{"object":0,"method":"GetModel","arguments":[{}]}}}' \
 '{"jsonrpc":"2.0","id":5,"method":"tools/call","params":{"name":"device_runtime_account","arguments":{}}}' \
 | LD_LIBRARY_PATH=$OUT_PATH:$OUT_PATH/system LIB_PATH=$BIN_PATH \
   ./bin/target/como.linux.x64.rls/mcpDeviceServer
```

Seven tools: `device_list_capabilities`, `device_inspect_capability`, `device_inspect_type`, `device_create_object`, `device_release_object`, `device_invoke`, `device_runtime_account` (the description each entry carries in `tools/list` is the complete account). There are also 12 resources: `device://capabilities`, `device://runtime`, `device://capability/<name>`.

The shape of a call: however many parameters a method has, `arguments` has that many entries, in the order `device_inspect_capability` gives; **a parameter that only comes out is given `{}`** (that position is where the answer is to be placed), and a parameter that goes in is given `{"kind": ..., "value": ...}`; `Array` also carries `elementKind` and `items`; `Interface` is given the number of an object that has already been created, or `null`.

stdout is a pure protocol channel, and the runtime's logs go to stderr. **A few log lines at startup are written before `main()`** (construction of global objects), and redirection inside the process cannot reach them — so the client must be able to skip lines that do not look like JSON, and the twin does exactly that.

### 2.3 A long run at the other end of the pipe (availability)

```bash
source build/envsetup.sh; como_linux_x64
cd /home/xilong/como/como
export LLMDEVICE_SERVER=$BIN_PATH/mcpDeviceServer
node test/llm_device/arkts/deviceAgent.js --iterations 500000 --seed 0x2545f491
```

The default is 2000 rounds. The seed is fixed, so the round that went bad can be run again as it was, instead of only being described once in the report. The server is started by `deviceAgent.js` itself (a child process), and the whole way is three round trips: _make / invoke / release.

## 3. What it answers

The report has two halves, corresponding to two questions that can be answered from outside the matter — **how much was asked** and **what is left**:

```
---- what this run asked of the device ----
capabilities discovered   10
capabilities inspected    10
objects made / let go     500000 / 506590
calls                     500000
  answered                361236
  refused                 138764
objects answered with     6590
refusals with no reason   0
why the refusals were made
  89983  the method itself answered no: E_ILLEGAL_ARGUMENT_EXCEPTION (0x80000002)
  42009  the method itself answered no: E_NOT_FOUND_EXCEPTION (0x80000007)
  6772   the method itself answered no: E_UNSUPPORTED_OPERATION_EXCEPTION (0x80000006)

---- what the answering left behind ----
threads   6 -> 6
files     24 -> 24
memory    6272 -> 6340 kB
objects   0 made -> 506590 made, 0 still held
  ok   every round was answered by a device that was there
  ok   threads did not pile up (0 more)
  ok   open files did not pile up (0 more)
  ok   memory did not grow away (68 kB more)
  ok   objects it answered with were let go of (0 still held)
  ok   no call was refused without saying why

available
```

One of the three lines about what is left is the reason for the long run: **the same 500000 rounds, the same machine, the same seed, and the number before the fix was `memory 6272 -> 32420 kB` (+26 MB)** — the table in the bridge that records every object that was ever created only ever grows: releasing an object only marks a slot "no longer alive", and the slot itself stays forever. 500000 empty slots are about 28 MB, which agrees with what was observed. Now `ReleaseObject` erases the slot, and numbers are still not reused (refusing to answer a dead number harms nobody, while handing an old number to a new object would answer the wrong object). This kind of thing grows out only of "keep running, and keep being called"; a hundred short tests do not show it.

The rest of the refusals are all the device's own semantics: `AddToPlaylist` was given a string of random song titles, and `Cancel`/`ReadSensor` were given a number that does not exist. They are listed one by one (`which calls were refused`), so that "some one place is always refused" cannot hide inside the total.

## 4. Already measured here, and fixed

| Symptom | Root | What it looks like now |
|---|---|---|
| Repeated calls, and the resident memory grows monotonically | A slot in the object table is not reclaimed after it is released | `std::map` + `ReleaseObject` erases the slot, and numbers are not reused |
| `Probe` / `GetInterfaceID`, which every object has, cannot be walked | The bridge's `SetInput`/`SetOutput` lack the three arms `CoclassID`/`ComponentID`/`InterfaceID` (the runtime itself has both kinds) | The three are filled in, and an out-parameter is answered as UUID text |
| When the device refuses it says nothing, only an ecode | The call really did happen, but when the method returns failure the bridge does not write `why` | Always give `why`, and use `ComoerrorHelper::GetEcErrorInfo` to turn the number into a name |
| Dozens of capabilities that have names and have methods, and not one of them can be created (`E_UNSUPPORTED_OPERATION_EXCEPTION`) | They have only constructors that take parameters; `IMetaCoclass::CreateObject` takes the class-factory overload that takes no parameters (it answers that it is not supported). The entrance that takes parameters is `IMetaCoclass::GetAllConstructors` → `IMetaConstructor::CreateObject(IArgumentList*, AutoPtr<IInterface>&)` | The bridge looks at the constructors first, then creates the object according to the metadata; a sample of 40 real capabilities went from 17 that could be created to **35 that could be created** (19 of them go through a constructor) |
| SEGV when `CBigInteger` is created according to the constructor | `CBigInteger::Constructor(Integer numBits, IRandom* random)` (and the one with `bitLength, certainty, random`) does not check `random`, and what the caller gives according to the metadata can be "no object" (nullptr), so on the way in it is `random->NextInteger(r)` | Both places, following libcore's own way of writing it, add `nullptr == random → E_NULL_POINTER_EXCEPTION` (`libcore/src/como/math/BigInteger.cpp`). `testBigInteger`'s 47 cases and `testMath`'s 12 cases stay as they were |
| An array argument handed to the call makes the heap inconsistent with itself (`free(): invalid pointer`) | The array's getter/setter records the **address** of the caller's `Triple`, and when someone else merges it into their own they do `SharedBuffer::GetBufferFromData(mData)->AddRef()`, that is, they add a count on the SharedBuffer header **in front of** `mData` — that block of memory has this header only if COMO itself allocated it (what was used before was `calloc` and `new String[n]`) | Changed so that `Triple::AllocData` provides the place (the same place as `Array<T>`), and in `HeldText` the Triple and the three kinds of id are given a home that lives long enough |

There is one contract worth knowing, because it can be seen only from the metadata: the metadata of `GetInterfaceID` is `[in] IInterface* object, [out] InterfaceID& iid` — the caller has to **hand the object itself in as a parameter** (giving `null` is `E_ILLEGAL_ARGUMENT_EXCEPTION`), and at the same time `InvokeImpl` has already automatically placed the object in slot 0 of the parameter buffer.

There is another place, a real collision on the question of "can it be used from the description alone": a constructor is said to have N parameters, and the last two — the `InterfaceID` that goes in, and the object that comes out — are **filled in by the runtime itself** (`CMetaConstructor::CreateObject`, when it asks for an object for you, writes the two slots `GetLength()-2` and `GetLength()-1`), but they stand in a row in the metadata beside the parameters that really have to be passed to the constructor, looking the same, and nowhere is this stated. Filling them in honestly according to the metadata gets a refusal (you would have to guess a sixteen-byte thing that nobody has told you yet), so here they are recognized by shape and let through. **The metadata says it has N parameters,** and what a person actually has to give **is N-2** — that sentence does not hold in this project, and it can be known only by reading `CMetaConstructor::CreateObject`. That is exactly the price paid when "an LLM has only the Reflection description", and it is worth keeping in the document rather than in the code.

## 5. What is not here yet

- **`DeviceAgent.ets` has not been written to disk yet.** This round's `arkts/deviceAgent.js` is the Node twin: the `DeviceAgent`, `ValueFor`, and `ArgsFor` inside it are written to the same shape as the ArkTS source that is to be delivered later, and this machine uses it first to get the end-to-end path running. Moving it onto HarmonyOS requires only replacing the `StdioTransport` at the very top with the pipe the host environment provides (the NAPI side); the rest stays as it is.
- There is only one caller and one pipe now. The concurrent availability of several agents hitting the same server at once has not been measured.

## 6. Constructing a coclass object has to go through its own New

Every constructor of a coclass has, in C++, a `New` of the same name: `cdlc` writes one prototype for each coclass (`como.core.CInteger.h`, `como.math.CBigInteger.h` …), and inside it one `New` per constructor, stating exactly what it wants. That is how a person outside creates it — and it is the only place where someone checks it for you: the types are written in the names, and the compiler checks them one by one against the constructor declaration.

Row 4 of §4 above takes another road: `IMetaConstructor::CreateObject(IArgumentList*, …)` builds a list from the metadata and hands it to the class object. It can be used too, and a large number of capabilities are created just this way — but it is the second choice, for two reasons, both of them in its own code:

- The last two slots on the list (the `InterfaceID` and the object that comes out) are filled in by the runtime itself. The metadata lays them side by side with the real parameters, and the difference cannot be seen (the point at the end of §4);
- The list **is not shown to the compiler**: for each value handed to it, there is nowhere that checks for you whether it is the same kind of thing the constructor actually declares; and the entrance of `New` has already been checked at compile time.

So from this round on: the batch of coclasses **the bridge faces at compile time all go through their own `New`** (23 constructors in `test/llm_device/agent/newbound.cpp`), and the rest are still created from the metadata, with not one dropped. The way they are recognized is name plus shape: whatever the metadata says this constructor wants, first see whether there is a `New` that wants exactly those things, and if there is, ask it — if `New` refuses, that is a refusal, and it does not turn back to ask the metadata one (that would be asking the same thing twice, and the second time what is asked is a different thing).

One more thing is required for this: that batch of `New` is not exported from `libcore.so` in the shipping tree (`-fvisibility=hidden`), so the bridge compiles into itself the `libcore.cpp` that `cdlc -gen -mode-client` generates — the same thing `test/libcore/como/core/stringbuffer` does (`agent/CMakeLists.txt`).

How to know it really went through `New` (not by whether there was a crash, and not by someone else's retelling; only by the count the bridge itself reports):

| | release | aubsan |
|---|---|---|
| The whole set (in-process) | 15 passed / 0 failed, run 3 times in a row | 15 passed / 0 failed |
| `of them through a constructor` in the sample walk | 19 (identical to HEAD, word for word) | 19 |
| The 15 capabilities whose "name is not enough", which the new case `LlmNewBound` asks | **All 15 created by their own New** | the same |

The new case `LlmNewBound.WhatNobodyCanMakeOutOfANameIsMadeThroughTheCoclasssOwnNew` judges two things: each one was really created (`objects made` 15/15), and each one is recorded on `BoundAskNumber()` (15/15), which means it really did go through `New`, and did not take another walk through the metadata.

### Three things measured along the way, and left in the document

1. **`InspectCapability` has never said "which number".** The text it gives for methods and constructors has no index written down on the spot (`Say()` records `index` only for parameters), so a person who works from that text can only ever ask for the 0th — experimental evidence: under `LLMDEVICE_TRACE=1`, what five attempts printed was all `construct CBigInteger(#0)`. Adding the index is a good step (and it was written out), but sending that step out would put a large batch of constructor heads that have never walked this road onto the two bad roads in items 2 and 3 below, all at once, so this step **was withdrawn together with its fix**, and left for a round of its own.

2. **A constructor head whose only incoming parameter is a String kills the caller when it goes through `IMetaConstructor::CreateObject`.** It has nothing to do with the bridge: a standalone program that uses only the reflection API (`SetInputArgumentOfString` and then `IMetaConstructor::CreateObject`) dies the same way — `CString`, `CStdString`, `CURI`, `CPackage`, `CStringBuffer(#2)`, `CBigInteger(#2)`, and `CBigDecimal(#4)` all crash, while `CBigInteger(#3)`, which carries a second parameter (String + Integer), and `CPropertyPermission(String, String)` are fine. The stack: `invoke` → `BigInteger::Constructor(const String&)` → `como::SharedBuffer::AddRef()`, that is, the `String` it received is not a `String`. The reproducer: `/home/xilong/hd8t/tmp/ctorprobe.cpp` (one file that does not use the bridge, and uses only the reflection API), `g++ -std=c++14 -I $BIN_PATH/inc ctorprobe.cpp $OUT_PATH/como/runtime/comort.so $OUT_PATH/libcore/src/libcore.so -o ctorprobe`, then `./ctorprobe CString 0`.

3. **An object created according to the metadata may itself be bad.** `#4` of `CBigInteger`, that is `(Integer signum, Array<Byte> magnitude)`, can be created (the ECode is 0, and the object is in hand), but calling its `Xor` afterwards dies in `BigInteger::PrepareRepresentation()` — the same kind as row 5 of §4: nobody checks on the way in. This is also exactly why the bridge no longer pads an empty `Triple` for "an array whose element width nobody knows" (for some of the arrays it knows about, the metadata does not state the element kind, so they cannot be filled, and it now honestly answers `E_ILLEGAL_ARGUMENT_EXCEPTION`).
