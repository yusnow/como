# COMO Libcore Defect-Pattern Knowledge Base (phase 2 · priority 9)

State: **Current** (first batch: six families plus executable searches for three of them; this round swept one family with it and fixed 42 sites)

- Purpose: turn the summary of B1–B322 and `docs/audit/06` into something **searchable** —
  symptom → code shape → search command → criterion → known examples
- Discipline: a pattern is used only to **find candidates**. Every candidate is still judged by "first ask whether this site has an observable difference".
  Historically at least five batches treated an equivalent mutant as "not enough cases were written"

---

## Family 1: the answer is dropped (nobody looks at the ECode)

**Symptom**: the operation fails and the object does not change, but the caller receives success; or an uninitialized value is read.

**Code shape**

```cpp
// The comma takes the answer (the most common form): whether the call can fail is ignored
if (Buffer::GetPosition(pos), pos > 0) { ... }
Boolean hasNext;
if (GetNext(hasNext), !hasNext) { ... }     // when GetNext refuses, hasNext is uninitialized

// The return value is dropped outright
list->Set(i, obj, nullptr);
Object::ToString(peer);                     // a static helper carries no ECode
```

**Search** (both scripts used this round have been run; the scripts are in `/home/xilong/hd8t/tmp` and in this repository's probes)

```bash
# Find a comma-taken answer inside if/while, and exclude pure queries that cannot fail in the first place
python3 - <<'PY'   # see this round's record: 45 candidates, 42 uninitialized locals
PY
```

**Criterion shape**: make the callee refuse (a stub object / a stub list), and assert that the caller hands back the same refusal and that the object state is unchanged.

**Known examples**: B194 (HashMap::Put drops Add's answer), B198, B222 (Object::ToString swallows a refusal),
B242 (ArrayList::AddAll), B251, B253 (Collections::Reverse), B254, **B322 (this round: 42 sites)**.

**This round's result**: a sweep for "a comma inside if/while plus an uninitialized local" found 42 sites. All of them were initialized to a safe value
(`false` / `0`). 1 more site of the same family, written as an expression, was found in
`return (IsSet(ERA, set), set) ? ... : ...` of `JapaneseImperialCalendar::InternalGetEra`.
**Behavior changes only when the callee refuses** (what used to be read was an uninitialized value). The full-suite regression has 0 failures.

## Family 2: what should be refused is not refused

**Symptom**: null, a negative length, an out-of-range window, or an illegal enumeration is treated as normal input and answers success.

**Code shape**: the entry has no check for `nullptr == x` / `len < 0` / `off > total`;
or the check exists but the order is wrong (null is checked first, then the range — Java does the reverse).

**Search**: comparing sideways across "a family of methods with the same name" is the fastest — among a dozen implementations of the same interface,
one or two always omit a line (B280→B282→B283 were strung together this way).

**Criterion shape**: at least one "refusal path" assertion per entry, and the assertion says "nothing was written".

**Known examples**: B280, B282, B283, B289, B316, B311 (`ExecutorService` null).

## Family 3: the window and the bounds are computed wrong

**Symptom**: off by one, overflow, or the inclusive/exclusive end is reversed.

**Code shape**

```cpp
if (offset + length > size)            // the sum can overflow; write length > size - offset
for (Integer i = 0; i <= size; i++)    // one step too many
if ((i >= start) && (i <= end))        // whether the end is inclusive is the opposite of Java
```

**Search**: `grep -rn "offset + .* >\|length + .* >\|<= size;" libcore/src`

**Criterion shape**: a boundary table (0 / 1 / size-1 / size / size+1), written in both directions.

**Known examples**: B280, B300 (`index + 1` of FieldPosition), B315 (`capacity + 7` wraps on int).

## Family 4: a "two-step read" under concurrency

**Symptom**: a probabilistic UAF / a lost update / a half-updated state is read.

**Code shape**

```cpp
// The pointer and the length are read in two steps
Array<Node*> tab = mTable;       // someone replaces the table afterwards
Integer n = tab.length;          // what is read is the length of another table

// Read the raw pointer first, then AddRef
Node* p = mHead;
p->AddRef();                     // p may already have been released in between
```

**Search**: `grep -rn "VOLATILE_GET\|mTable\b" libcore/src/como/util/concurrent/`

**Criterion shape**: only soak (`comoConcurrentSoak`, criterion `lost from maps`) and ASan;
a single-threaded case cannot see it.

**Known examples**: B276 (a CHM slot is written before the reference is added), B287 (resize skips a bucket), B59 (not closed), B288 (the Array handle).

## Family 5: Java semantics were not carried over in full

**Symptom**: the answer looks right, but the type, the character set, the hash, or the exception kind differs from Java.

**Code shape**

```cpp
String::ValueOf((Char)someInteger)   // a code point is used as a number
snprintf("%f", d)                    // Java's Double.toString is not printf
hash = hash * 31 + c                 // 64-bit does not wrap; Java wraps at 32 bits
```

**Search**: `grep -rn "String::ValueOf((Char)\|%f\"" libcore/src`

**Criterion shape**: a ground-truth table (generated under `probes/`). **Note**: for a class whose implementation Android replaced
(the `java.nio.charset` family, the ICU backend of `DecimalFormat`), the Android source must be the reference —
this round nearly changed "consistent with Android" into "consistent with the desktop JDK" (see differential report §5).

**Known examples**: B246, B263, B273, B300, B318, B320.

## Family 5.1: the API surface says it exists, and the implementation's whole body only answers "not supported"

**Symptom**: the caller uses a method as the documentation says, and receives `E_UNSUPPORTED_OPERATION_EXCEPTION`.

**Code shape**

```cpp
ECode Xxx::Something(...)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;   // the whole body is this one line
}
```

**Search** (used this round): sweep every method in `libcore/src` whose "function body is only this one return"
(82 sites), then ask of each "what does Java answer here".

**Criterion shape**: write one ground-truth case from Java's answer. For the ones where Java also answers not supported, list them in one table. Do not
add a case for each.

**Known examples**: `LinkedBlockingDeque::Itr::Remove` (B325; Java really does remove it),
`File::ToURI`/`ToURL`, `XMLUtils::Save`/`Load` (two earlier batches).

**Discipline**: of the 82 sites, only 1 is a real defect, 4 are real gaps, and the other 77 also answer not supported in Java —
**do not change them on the instinct "if it exists, fill it in"**. Ask Java first.

## Family 5.2: allocation failure (OOM) is fatal on this tree

**Symptom**: after an injected allocation failure the process aborts (`terminate called after throwing 'std::bad_alloc'`)
or worse (SIGFPE), instead of answering `E_OUT_OF_MEMORY_ERROR`.

**Code shape** (**not a defect; it is the settled semantics**)

```cpp
AutoPtr<Node> n = new Node(...);
if (nullptr == n)              // unreachable: new throws on failure, and the tree is compiled with -fno-exceptions
    return E_OUT_OF_MEMORY_ERROR;
```

**Search**: `grep -rn "return E_OUT_OF_MEMORY_ERROR" libcore/src` (498 sites). Of those, the 271 that follow `new` are
dead. The failure returns of `Array`/`SharedBuffer` are live.

**Criterion shape**: inject an allocation failure (an `LD_PRELOAD` failer) and see whether it aborts or refuses cleanly.
**Discipline**: do not treat "a null check after `new`" as a defect that needs filling in — of 1031 `new`s in the whole tree only 271 check for null.
Spreading `nothrow` everywhere would turn the 760 unchecked sites into null-pointer dereferences, which is worse than abort (see fault-injection report §5.6).

## Family 6: generated artifacts and the build surface

**Symptom**: a `.cdl` was changed but the test is still using an old generated artifact; a public header was not COPY'd; the stated optimization level does not count.

**Code shape**: `GENERATED_SOURCES` in `CMakeLists` lists only `libcore.cpp`;
`COPY(...)` omits one header; a toolchain file and `CMAKE_*_FLAGS_<CONFIG>` write the same option twice.

**Search**: `grep -rn "CMAKE_CXX_FLAGS" build/*.cmake`, and compare `flags.make` with source timestamps.

**Criterion shape**: after changing a `.cdl`, delete the generated artifacts and rebuild. The `COCLASS_ID` in the product is identical.

**Known examples**: B241, B270, B278, **B319 (this round: -Os is overridden by -O3)**.

---

## The three things done from the knowledge base this round

1. **A full sweep of family 1**: 42 sites of "uninitialized local + comma-taken answer", all initialized (B322);
   one more expression form (`return (IsSet(...), set) ? ...`) of the same family was fixed.
2. **A spot check of family 3**: the overflowing form `offset + length > ...` has
   **0 sites** in `libcore/src` (the search command is under family 3) — after B280 this family is already clean, including
   the `StreamEncoder`/`StringReader`/`BufferedReader`/`OutputStream` batch.
3. **Family 6, measured**: two `-O` flags coexist in `flags.make` (B319). Changed to one place.

## How to use this knowledge base

- For each new module, run the search of each of the six families once (ten minutes). Filter the candidates by "is there an observable difference";
- when fixing one site, **look sideways at the same family** (the other implementations of the same interface, the other entries of the same family) — historically,
  repeated defects were almost all missed this way;
- file a newly found defect under these six families. What does not fit is the start of a seventh family.
