# COMO Libcore Reflection-Driven Test Prototype (phase 2 · priority 10)

State: **Current** (first prototype: 208 coclasses × 292 interfaces, all passed; one metadata observation)

- Subject: HEAD `d4fb020a` plus this round's fixes (working tree, not committed)
- Code: `test/bug_hunting/reflectdriven` (`testReflectDriven`). **Not one line of the Runtime is changed**
- Criterion: ask only "what the constructed object still owes", not the arguments of a specific method

---

## 1. Why start from the "object" rather than from the "method"

The task imagined "enumerate methods from the metadata → build boundary inputs by parameter type → call → check".
The first version takes another route. The reason is that this project already has something cheaper and more reliable:
the five questions on `IObject` (the hash is stable, it equals itself, it does not equal null, it can say what it is,
and it says that what it serves is the interface that was asked). These five questions hold for **every** coclass, without knowing any
method's arguments, and they are exactly what handwritten tests miss most often — nobody writes a
"is the hash the same twice" case for `CFieldPosition`.

So the first prototype is: **walk every coclass and every interface in the component, construct the object from the metadata itself, and ask these five questions.**

## 2. How the walk goes

```text
CoGetCoclassMetadata(CID_CInteger)            → IMetaCoclass
IMetaCoclass::GetComponent                    → IMetaComponent
IMetaComponent::GetAllCoclasses               → 208 of them
  for each coclass:
      GetName / GetInterfaceNumber / GetAllInterfaces
      for each interface:
          IMetaInterface::GetInterfaceID        → iid
          IMetaCoclass::CreateObject(iid)       → object
          the five questions (see below)
```

`CreateObject` holds only for a coclass that can be constructed with no arguments; a constructor that needs arguments is refused (**240 refusals**,
all counted and none recorded as failures — this version asks about the shape of the object, not how it was constructed).

## 3. The five questions

| Question | Why it is worth asking |
|---|---|
| `IObject::Probe(object)` is non-null | Every object should have an object face; without one, any reflection call cannot proceed |
| `GetInterfaceID(object, id)` equals the iid that was asked | "It says that what it serves is the interface that was asked" is the other half of `Probe` |
| `GetHashCode` is equal on two calls | An unstable hash loses the object inside a HashSet/HashMap |
| `Equals(self)` is true, and `Equals(nullptr)` is false with NOERROR | Reflexivity, and "null is not anything". The `nullptr` line has crashed before |
| `ToString` answers NOERROR | The most common diagnostic entry. An empty implementation answers NOERROR and writes nothing (this tree has already swept 85 empty function bodies) |

## 4. Results

```text
ReflectionDriven: 208 coclasses, 292 interfaces walked, 292 objects made,
                  240 refusals, 0 without an object face
[  PASSED  ] 2 tests.
```

- **292 objects, all five questions passed**: the implementation at this layer is complete. There is no "some coclass has an unstable hash"
  or "some object does not admit what it is";
- all 240 refusals come from "the constructor needs arguments", and have nothing to do with the object face;
- 0 objects lack an object face — that is, the registration at the `COMO_INTERFACE_IMPL_*` layer is complete
  (this was the shape of B113).

### 4.1 One metadata observation (not a defect; recorded)

`IClassLoader` in this component's metadata **has a name and no id** (`GetInterfaceID` answers an all-zero
UUID). The reason is that it is an interface declared by another component; this component only references it. `IID_IClassLoader`
itself is usable. Only the path "ask the id through the metadata" cannot obtain it.

The prototype counts it and prints it, and does not treat it as a failure: this is the class "an imported interface has no id in the metadata".
The count is small (1), and it does not affect Probe or calls.

## 4.2 The first item of the second version: after a call, does the object still owe those five questions (done)

`test/bug_hunting/libcoreargs` was already the path "build arguments from the metadata and call inside a subprocess"
(the two real defects this round, B315/B316, were handed over by it). Its original criterion was only "did the subprocess die,
did it hang". Now, after every call, three more questions are asked inside the same subprocess:

- it still has an object face (`IObject::Probe` is non-null);
- `GetHashCode` answers the same thing twice (the call scrambled the hash);
- it still equals itself.

If any of the three fails, the subprocess exits with a distinct code (10/11/12), and the parent writes the reason into a FAULT line:

```text
FAULT <coclass> <interface>::<method> argument <p> (<kind>) given <value>: <reason>
```

Measured: **every candidate call of 1917 methods** (each parameter is given one set of boundary values) finished with 0 FAULT lines —
that is, "a call breaks the object without crashing" does not occur across the whole component (at least while this set of criteria is watching).
A bounded run of 250 calls on the aubsan tree also produced 0 reports.

**The criterion itself was also checked**: the check was temporarily changed to "fail unconditionally", and the same batch of calls immediately printed FAULT lines
(`the object's hash changed while it was asked`), which shows the path is connected and is not an empty run.

The half that was not done (stated as it is): **the reference-count ledger**. Whether the `AddRef` count changes across a call cannot be treated as a
defect — a legal path can remember the object (`SetObjectObserver`, a cache, a registry). Judging it requires
prior knowledge of "whether this method retains the object". Left until an `IWeakReference` harness exists.

## 5. What the second version should do (ordered by payoff)

1. **Calls with arguments**: for each `[in]` parameter, build boundary values by type (integers 0/±1/MIN/MAX, the empty string,
   an empty array, a null interface pointer). Call only methods that **do not change global state** (exclude setters of `System`/`Locale`
   and the static setDefault family). The criterion is "the return code is an ECode, the object can still be asked,
   and the reference count returns to its original value". `test/bug_hunting/libcoreargs` already has half of this path (it uses
   random arguments and walks the metadata). The second version should reuse it rather than rewrite it.
2. **Ask the five questions once before the call and once after**: today the five questions are asked only once, after construction. The second version asks them again
   after every call, which catches the class "the call broke the object" (there is history: Reverse in B253 wrote garbage,
   and after Clear in B257 it could still answer).
3. **The reference-count ledger**: use `IWeakReference` (`IObject::SetObjectObserver`) to judge "the object really died after Release",
   and make a "missed Release" observable (today the only evidence is indirect, from ASan).

## 6. Conclusions

- This metadata is sufficient to support automated tests: 208 coclasses and 292 interfaces were all walked out,
  and not one name was written by hand;
- but **what "one walk" can ask is only the object face**. Asking about behavior still needs the layer "where do the arguments come from",
  and the project already has half of that layer (`libcoreargs`). The second version should connect to it, rather than start another suite;
- this round found no defect, but it turned "the object face is consistent across the whole component" into a criterion that can regress.
