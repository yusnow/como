# test/bug_hunting/libcoreargs — every argument the metadata allows, tried once

In one sentence: **for every input parameter of every public method in libcore, hand it once the worst value the metadata allows, and see whether the callee looked at it before using it.**

What is asked here is not "can it be reached through reflection" (that is the business of `test/bug_hunting/reflect`). It is "what the metadata did not stop, did the implementation stop": an object parameter can be "no object at all", an index can be negative or larger than anything, an enumeration can be a number nobody ever named, an array can claim to hold far more elements than it really has room for, and a string can be the empty string, a `String` that was never assigned a value, or 720000 characters.

---

## 1. What is under test, and which question is asked

```
every coclass of libcore.so → every interface → every method → every parameter that "goes in"
                                                → every candidate value → one call
```

The walk uses only metadata (`CoGetComponentMetadataWithPath` + `IMetaCoclass::CreateObject(iid)`). This test does not include a single libcore header, and it does not hard-code a single method name — so when a new method is added to a coclass, this place follows it without a line being changed.

**A failure here does not count as a defect**: the great majority of these calls ought to fail in the first place (the object was created and nobody gave it any state, and the arguments are absurd), so the ECode from `Invoke` is never looked at, from start to finish. The only thing that is looked at is: **did the caller come out alive**.

---

## 2. Why every call runs in a child process of its own

`InChildOfItsOwn()`: `fork()` → the child `alarm(2)` → assemble the argument list → `Invoke` → `_exit(0)`. Three facts follow from that:

| Fact | Why it matters |
|---|---|
| A method that kills its caller does not take the rest of the walk with it | That is only a dead child process; the parent recognizes it with `WIFSIGNALED` and goes on |
| "Never answers" and "answers badly" can be told apart | The former is `SIGALRM` after the 2 seconds arrive; the latter is `SIGSEGV` / `SIGABRT` — two defects, recorded under separate names |
| Everything the callee does to this process is done to a copy | Corrupted memory, opened fds, and changed globals all disappear with the child |

The parent looks only at `Outcome`: `Answered` (it came back, whatever the ECode is), `Died` (it died on a signal, recorded with `strsignal()`), `GaveUp` (no reply in 2 seconds), `Left` (a nonzero exit). The last three all count as a fault, and **each one is printed to stderr on the spot, naming who it was**:

```
FAULT CThread IThread::ParkFor argument 0 (Long) given 0: did not answer at all
FAULT CStringWriter IWriter::Append argument 1 (Integer) given 0: Segmentation fault
```

The format is `coclass interface::method parameter index (kind) what was given: result` — one line is something that can be taken straight off to build a minimal reproduction.

---

## 3. What was given

One candidate table per kind (`Candidates()`). What is picked are the values that "the metadata allows, and the implementation mostly did not expect":

- Numbers: `0`, `-1`, `INT_MIN` / `INT_MAX` (`Long` uses `LLONG_*`, `Short` uses `SHRT_*`);
- Floating point: `0`, `-1`, `NAN`, `INFINITY`, `FLT_MAX` / `DBL_MAX`;
- `String`: the empty string, a `String` that was never assigned (not even the empty string), 720000 characters;
- `Enum`: `0`, `-1`, `INT_MIN`, `INT_MAX` (names nobody gave them in the metadata);
- `HANDLE`: `0`, `(HANDLE)-1`; `ECode`: `0`, `-1`;
- `Interface`: `nullptr` (no object is given);
- The three ids (`CoclassID` / `ComponentID` / `InterfaceID`): all zeros;
- `Array`: one element, **one empty array**, and the kind that "has no bytes and yet says it has 4096" (`Triple{mData = nullptr, mSize = 4096}` — the metadata allows it, and the implementation mostly takes it at its word).

**Only one parameter is examined at a time**: the rest are given their ordinary values (`DefaultOf()`: one object, the empty string, an array of one element). That way one failure can be charged to the slot that received the absurd value, rather than "one of eleven, and nobody knows which".

**Out-parameters are given a place first**: the three outgoing directions (`OUT` / `IN_OUT` / `OUT_CALLEE`, the same as `CArgumentList::ArgumentComesOut`) are each given a place before the call (`LayOut()`, one slot per kind). The reason is written on the comment of `OutSlot`: if nothing is given, the answer has nowhere to be written, and the callee can neither refuse it nor report an error, and can only bring the process down on the spot — that is a fault of this test itself, and cannot be charged to the code under test.

**Two kinds that are deliberately not asked** (`kLeftAlone`):

1. Those that would change this machine: `Delete` / `Remove` / `Write` / `Copy` / `Kill` / `Execute` / `Reboot` / `Shutdown` … — whether they ought to check what they received is worth asking; actually running a random argument list is not required.
2. `AddRef` / `Release` — the cases of one coclass share one object, and whoever lets go makes the remaining cases ask questions of an object that no longer exists.

A parameter that only goes out and does not come in is not a target for replacement either: only those for which `TakeInPart()` is true are replaced with a candidate value.

---

## 4. How to run

```bash
source build/envsetup.sh            # note: it changes the current directory
como_linux_x64                      # the target function must be called once, or OUT_PATH has no value
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
cd "$OUT_PATH" && make -j16 testBugHuntLibcoreArgs

cd "$OUT_PATH/test/bug_hunting/libcoreargs"
export LD_LIBRARY_PATH=$OUT_PATH:$OUT_PATH/system:$BIN_PATH
./testBugHuntLibcoreArgs
```

It is already registered in `test/bug_hunting/CMakeLists.txt` (line 60, `add_subdirectory(libcoreargs)`), so `runAllTests.sh` runs it as an ordinary test binary — and precisely because it has findings (§6), **it goes red**. How that is handled is written in §6.

Three environment variables:

| Environment variable | Default | Effect |
|---|---|---|
| `LIBCOREARGS_LIMIT` | 0 (run to the end) | Stop after this many calls in total. One fork per call, about 10 ms; use this to cut one survey into any size |
| `LIBCOREARGS_ONLY` | none | A substring match on the coclass name — cut one finding on the screen down to a minimal reproduction |
| `LIBCOREARGS_KINDS` | none (ask all) | `Integer,String` asks only these kinds; `all` asks all of them. Some kinds (especially `Interface`) are dealt with by the runtime before they reach the callee; filter them out, and the others can be seen clearly |

stdout has only two lines of progress (`asking 1297 methods …` and `N calls made, M of them …`). **Every FAULT is on stderr**, in the form `FAULT <coclass> <interface>::<method> …`. stderr also carries the runtime's logs (those lines from the ZMQ shutdown, such as `Context was terminated`), and counting the entries has to be done by the prefix:

```bash
LIBCOREARGS_ONLY=CStringWriter ./testBugHuntLibcoreArgs 2>&1 >/dev/null | grep '^FAULT'
```

---

## 5. Two things to have straight before adding a kind or a value

**One. This tool's `faults` at present is not 0. It is the count of "what has already been found".** So it cannot be used as the suite's pass/fail signal (§6), but it is very well suited as an A/B ruler — **what is compared is the list and the count under the same `LIBCOREARGS_ONLY` and the same `LIBCOREARGS_KINDS`**:

```bash
LIBCOREARGS_LIMIT=1500 ./testBugHuntLibcoreArgs 2>&1 >/dev/null \
    | grep -c '^FAULT'                                                     # before the change
# change one line of libcore
cd "$OUT_PATH" && make -j16 libcore \
  && cp "$OUT_PATH/libcore/src/libcore.so" "$BIN_PATH/libcore.so"
LIBCOREARGS_LIMIT=1500 ./testBugHuntLibcoreArgs 2>&1 >/dev/null \
    | grep -c '^FAULT'                                                     # after the change
```

(The runtime's logs are mixed into stderr as well, so count by `^FAULT`, and do not count the total number of lines.)

After the libcore source has been changed, `make libcore` is required and the `.so` has to be copied to `BIN_PATH` — `make comort` alone leaves you running a whole A/B against the old `.so` (`make build_libcore` does not relink it either).

**Two. The criterion can only be something nobody is guaranteeing for you, such as "the caller is alive".** Do not add, in passing, "the answer must equal some value" or "the ECode must be NOERROR" — the great majority of these calls ought to fail, and counting them as failures only spoils this list into noise.

Also: before starting on a fix, use `LIBCOREARGS_ONLY` to pull that one line out and run it alone, and confirm that its reproduction does not depend on the load. This procedure is the general one in `docs/ai/testing.md`; the only difference here is that "every call is in a child process of its own" — samples do not contaminate one another, and one `FAULT` is one `FAULT`, and does not get chained into something else.

---

## 6. After one full walk: 170 → 60 → 0

The first full walk was 170 entries. Of those, **110 were faults of this tool itself**: the interface parameter that was not under examination used to be given an object this test had picked up casually, so every method that took an interface parameter died on that parameter, no matter which other slot was being asked. Handing a pointer of a different interface to the parameter is the caller itself performing a pointer conversion of another type — no callee can stop that, and it does not show whether the callee looked at what it received. After it was changed to hand over "no object at all" (`LIBCOREARGS_FILLER` can bring that object back), the same tree had 60 left, and those 60 are the ones where someone is actually waiting for what was given.

The first few of those 60, and what they look like:

| Finding | Fix |
|---|---|
| `BitSet::And/Or/Xor/AndNot/Intersects`, given an empty set, reads into it | Answer `E_NULL_POINTER_EXCEPTION`, and do not move a single byte that was already inside |
| `Properties::Store` (both overloads), given a destination that is not there, starts writing; `Save` also drops Store's answer and still answers NOERROR | The first is the same as above; the second is changed so that Store's answer is handed to the caller as it is |
| `AbstractCalendar::GetCalendarDate` — every method around it asked about `nullptr`, and only this one did not | Add the same question |
| `DecimalFormat::Parse` / `SetCurrency`, `ZoneInfo::WallTime::Mktime`, the seven NIO `Put(IBuffer*)` (and the Heap layer of those) | Same as the first kind |
| `Vector::EnsureCapacity/SetSize`, `ArrayList::EnsureCapacity`, `Resize/Reserve` of `CStdVector*`, and `CStdVectorInterface::Resize`, given a capacity near the top of Integer: they really go and ask for sixteen thousand million bytes, then touch them page by page, do not come back for minutes, and send no word | Count the bytes first; if that is over the limit, answer `E_OUT_OF_MEMORY_ERROR`, and touch nothing |
| `Thread::ParkFor(0)` — the timed wait underneath is the monitor's own, and 0 is universally taken to mean "wait until someone wakes me"; for a caller who asked how many nanoseconds to park, stopping before the implementation is complete is wrong (the same figure's `ParkUntil` (a time that has already arrived) also takes this path) | `nanos <= 0` returns NOERROR on the spot |

Three cases that remain are already written in `kLeftAlone`, and each has a reason: `Exit` / `Halt` exist in order to end the process; `Park` / `ParkFor` / `ParkUntil` exist in order to wait until someone comes, and given a far-off time they are still waiting after two seconds, which is not an error; `SetStdVector` takes a handle — whether that number was ever issued cannot be known from the number itself, only the GetStdVector that issued it knows, and this place cannot ask that.

**What this version finishes as is** `3319 calls made, 0 of them answered by dying or never answering`, so it is already a fit regression gate, and the line `add_subdirectory(libcoreargs)` in `test/bug_hunting/CMakeLists.txt` can stay: whoever touches libcore's input checks, it points them out.

## 7. Places it does not cover (people who use it need to know)

It can ask only "those coclasses for which the metadata can create an object". `CZoneInfoWallTime`, and those NIO buffers (the ones that can write `Put`), cannot be created with `CreateObject`, so it cannot find their problems — the two places `Put(nullptr)` and `Mktime(nullptr)` were **found by searching the code for the same pattern**, and were not reported by it. That is: this tool is for answering "has everything that already came in been tried". Do not use it to answer "has everything been tried".
