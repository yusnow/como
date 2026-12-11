# test/llm_device/agent — how this set of cases is tested

The README one level up, `test/llm_device/README.md`, covers **how to build and how to run** (three targets, the server smoke, the long run over the pipe). This one covers **how it is tested**: who the object under test is, which road is the only one it may be asked from, what each of the 15 cases is asking, where the criteria come from, and what has to be proved before a case is added.

---

## 1. Who is under test, and which road is taken

```
agent/main.cpp      — 15 gtest cases, and an Agent model that "speaks only through the bridge"
agent/mcpbridge.cpp — the layer under test: the bridge that packs COMO reflection into a few pieces of text
agent/newbound.cpp  — the coclasses that can be recognized at compile time, going through their own New (see §6)
agent/mcpserver.cpp — the same bridge, hung on stdin/stdout (it produces mcpDeviceServer, without the test prefix)
```

**The only entrance is those methods of the bridge**: `ListCapabilities`, `InspectCapability`, `InspectType`, `CreateObject`, `ReleaseObject`, `Invoke` (there is also `RuntimeAccount`). What goes in and what comes out are both strings.

This is deliberately bound, and it is the whole of the value of this set of cases:

- In `main.cpp` there is **no** pointer of `IMetaComponent*`, `IMetaCoclass*`, or `IArgumentList*`, and there is no `#include <comoreflection.h>` — what a case can obtain about this device is only the piece of text that `InspectCapability` emits, the same amount an LLM has when it connects to an MCP server;
- The only exception is `newbound.cpp` (the batch of `New` written down at compile time); its reason is in §6;
- So the answer to "can it be used this way" cannot be decided at compile time. It can only come out of a run.

That is: what these four files give is **an answer about availability**, not a unit test. The question it answers is "can a caller who has never known this device get the thing done from what the device says alone".

---

## 2. How to run

```bash
source build/envsetup.sh            # note: it changes the current directory
como_linux_x64                      # the target function must be called once, or OUT_PATH has no value
cd "$OUT_PATH" && make -j16 testLlmDevice mcpDeviceServer
cd "$OUT_PATH/test/llm_device/agent"
export LD_LIBRARY_PATH=$OUT_PATH:$OUT_PATH/system:$BIN_PATH
./testLlmDevice                                  # the whole set, 15 cases
./testLlmDevice --gtest_filter='LlmNewBound.*'   # run only one case
```

Every choice in the whole set of cases that is decided by chance is driven by the same one seed. The seed is printed, and it can be fed back in as it was:

| Environment variable | Default | Effect |
|---|---|---|
| `LLMDEVICE_SEED` | `0x2545F4914F6CDD1D` | The seed of the random walk. When a run goes red, feed it back; do not only describe it |
| `LLMDEVICE_ITERATIONS` | 10000 | The number of operations of `LlmLongRun` / `LlmResources` / `LlmConcurrent` |
| `LLMDEVICE_HAMMER_MS` | 800 | How long `LlmConcurrent` hammers concurrently |
| `LLMDEVICE_REAL_LIMIT` | 40 | How many capabilities `LlmRealComponent` samples from a real component to look at |
| `LLMDEVICE_ONLY` | none | Walk only this one capability in the sample (cut a finding on the screen down to a minimal reproduction) |
| `LLMDEVICE_TRACE` | none | Print every invoke / construct on stderr (see below) |

`LLMDEVICE_TRACE` is the one used most, because it makes a thing such as "it was asked, and the answer is empty" into something that can be seen:

```
$ LLMDEVICE_TRACE=1 ./testLlmDevice --gtest_filter='LlmRealComponent.*'
  construct CBigInteger(#0): 4 params said, 2 given
  construct CBigInteger(#1): 5 params said, 3 given
    answered [{"index":0,"kind":"Integer","value":23,"name":"length"}]
```

**A change must be run once on each of the two trees**: on the `aubsan` tree, asserts are in effect and a sanitizer is carried; the shipping tree is `-DNDEBUG`, and some bad things are not visible there at all. This project has already paid for that more than once (see §4 of the README one level up, and known-issues B4). Switching trees is only changing that one line of the target function:

```bash
source build/envsetup.sh; como_linux_x64_aubsan      # change only this line; the rest is exactly the same
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable COMO_WITH_STRESS_TEST=enable
cd "$OUT_PATH" && make -j16 testLlmDevice mcpDeviceServer
cd "$OUT_PATH/test/llm_device/agent"
ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0 ./testLlmDevice
```

---

## 3. The fifteen cases, and what each one asks

| Case | What it asks | Where the criterion comes from |
|---|---|---|
| `LlmDiscovery` | Can an agent that has never seen this device ask what it can do | That list is the only thing the next step can use: if it is empty, nothing can go any further |
| `LlmSeveralComponents` | Arriving at two components at the same time, does the second take the first away with it | "The runtime holds several at once" is the normal case, not the exception |
| `LlmRealComponent.WhatCanBeDone…` | Switched to a component **nobody wrote for this agent** (here it is `libcore.so`), do those same questions still hold | Sample 40 capabilities, and print the three lines `made` / `through a constructor` / `still nothing`; what really matters is the names listed on the last line |
| `LlmRealComponent.WhatHasToBeGiven…` | Can the ones whose names are not enough (the constructor wants something) be created | The constructor's list and the method's list have **the same shape**, and are read out with the same parse |
| `LlmNewBound` | Do the ones whose names are not enough go through the coclass's own `New` | The difference in `BoundAskNumber()` before and after (see §6 for the detail), and not "whether it crashed" |
| `LlmMetadata` | Is what the device says enough to make one call from it | Walk the methods one by one; whatever is missing is listed on the spot, and is not hidden in the total |
| `LlmInvocation` | Does the device accept a value that was created from the metadata | After the object is created, it must answer its own methods |
| `LlmErrors` | Is a call that was gotten wrong **refused**, or **carried out as asked** | `wrongObeyed` must be 0 — the one line in the whole set of cases that cannot be yielded |
| `LlmRecovery` | After a refusal, look at the metadata once more: can it be got done | Do the same thing twice; the number of times the second pass gets it done must be greater than 0 |
| `LlmTasks` | Can several capabilities be strung into one task (this is what an agent is actually asked to do) | One combined task is finished, and every step along the way is recorded on the tally |
| `LlmLifetime` | Every capability reports `AddRef` / `Release`; what happens if they are asked by following the list | The name is the whole of the information — a machine caller that walks by the list will certainly come to ask `Release` |
| `LlmLongRun` | Ten thousand operations whose order is decided by chance | After the run finishes, what answers is still the same runtime |
| `LlmResources` | What is left after ten thousand times | The thread count / the fd count / RSS (all read from `/proc`), and not only "it did not crash" |
| `LlmConcurrent` | Several agents on the same device | Each one's objects and answers do not cross over, and the resources when it closes are the same as when it started |
| `LlmReport` | What this run found, written in one place | Those summary lines — they are there for a person to read, and they are the lines that can be compared directly when an A/B is done afterwards |

---

## 4. Four rules (read this before adding a case)

**One. Randomness must be reproducible.** The whole walk is driven by one seed. The seed is printed, and it can also be fed back with `LLMDEVICE_SEED`. "It went red now and then" must not turn into a verbal description — rerun it with the same seed first. The reason is that this project has been burned by it before: the crash rate measured from the same code at different times can drift from 3/10 to 9/20, and a number of that kind cannot be used to assign a cause.

**Two. The total is not the criterion. The list is.** Samples that got stuck in the sample walk have their names printed in full (`still nothing: CDirectByteBuffer: ...`). "The success count merely got smaller" cannot be seen inside the total, and it can be seen at a glance in the list.

**Three. A criterion must be something that can be violated.** An assertion has to close in on the bug, and not walk around it:

- A good criterion: `wrongObeyed == 0` (a wrong call must not be carried out as asked), the difference of `BoundAskNumber()` (it really went through `New`), the thread count and the fd count in `/proc` (nothing was really left behind);
- A bad criterion: "it did not crash" — `-DNDEBUG` on the shipping tree swallows asserts, and a memory error does not always become a crash; "that sentence no longer appears in the log" will not do either — as long as that road cannot be entered, the log is clean just the same.

**Four. First tell whose problem it is, and then decide whom to change.** Before changing the bridge, ask this: with a minimal probe that **uses only the reflection API**, does the same thing also happen? That is what was done this round — the minimal reproduction of the `CBigInteger(#2)` crash (`/home/xilong/hd8t/tmp/ctorprobe.cpp`, which does not touch the bridge and uses only the reflection API) dies the same way, so that is a defect of the runtime, and it does not belong to the bridge. The bridge side does only its own half, keeps the evidence, and hands it to the person who should make the change; it neither conceals the defect nor rams into it.

---

## 5. Adding a case: first prove that it can fail before the change

1. Take the change out first, run the new case, and keep the failure (that is evidence, not noise from the process);
2. Put the change on and run to green, **3 times in a row** (quite a few places in this set of cases can be hit only by a random sequence, and one run that did not go red does not mean it is stable);
3. Do both trees once each (`como_linux_x64` and `como_linux_x64_aubsan`);
4. If a number changes, say clearly what changed and why the change can be accepted (the number of objects created, the number of times it was refused, the resource counts).

---

## 6. A particular note on this one place, `newbound.cpp`

The only piece of compile-time knowledge is here. The reason and the criterion, stated once more:

- Every constructor of a coclass has a `New` of the same name, stating exactly what it wants — that is the only place where someone checks it for you;
- The other road (`IMetaConstructor::CreateObject(IArgumentList*, …)`) can be used too, and at this moment most capabilities are still created that way, but the last two slots of the list (the `InterfaceID` and the object that comes out) are filled in by the runtime itself, the difference cannot be seen in the metadata, and this list is not shown to the compiler;
- So **the 23 constructors that can be recognized at compile time go through `New`, and the rest stay as they were**. If `New` refuses, that is a refusal, and it does not turn back to ask the metadata one — that would be asking the same thing twice, and the second time what is asked is again a different thing.

**How to know it really went through `New`**: `BoundAskNumber()` answers "how many times that `New` has been asked so far". The `LlmNewBound` case reads it once before and once after each capability is created, and a difference of 1 is what counts as having gone through it. The numbers now are `capabilities asked 15 / made 15 / through their New 15` (the same on both trees), and `of them through a constructor` in the sample walk is still 19 — identical, word for word, to before this change.

**Adding a row**: add one entry to the table in `newbound.cpp` by "coclass name + parameter shape". The shape has to match what the metadata says first; if it does not match, that means it is another constructor head, and this place does not recognize it.

**Three known leftovers** (all written in §6 of the README one level up, and left for their own rounds): `InspectCapability` has never said which place in line a method or a constructor is; a constructor head whose only parameter is a `String` kills the caller when it goes through `CreateObject` (there is a reproducer that does not depend on the bridge); an object created according to the metadata can itself be bad (`#4` of `CBigInteger` can be created, and then calling its `Xor` dies inside its own `PrepareRepresentation()`).
