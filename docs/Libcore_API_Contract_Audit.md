# COMO Libcore API Contract and Exception-Semantics Audit (phase 2 · priority 3)

State: **Current** (the first static audit is done; dynamic contract cases are the plan in §6)

- Subject: HEAD `d4fb020a` plus this round's fixes (working tree, not committed)
- Tools: `tools/libcore_inventory.py` (CDL → JSON), three handwritten scanners (see §2), `test/libcore/como/core/class` (45 cases, a scan of every component)
- Relation to `docs/audit/02-android-consistency.md`: that round did "compare with Android semantics line by line";
  this round does "whether the contract declaration itself is implemented, and whether it has been verified"

---

## 1. Contract scale (measured)

| Item | Count | Source |
|---|---:|---|
| CDL files | 353 | `find libcore/cdl -name '*.cdl'` |
| Interfaces | 343 | inventory |
| Coclasses | 208 | inventory |
| Enumerations | 6 | inventory |
| Interface methods | 3366 | inventory |
| Namespaces | 46 | inventory |

## 2. The four things done this round

### 2.1 Optional out-parameters (CDL `= nullptr`) written unconditionally — **0 sites**

Every `[out] X* name = nullptr` in the CDL was extracted into (method, parameter) pairs (**55 groups**),
then matched across the whole library's implementations by "method name + parameter name", looking for implementations that "write `*name` but have no
null check anywhere in the function body".

Result: **0 sites**. After B279 (`ConcurrentHashMap::Replace(k,old,new)`, the three-argument form) was fixed,
this family is clean. A `grep` re-check also finds that method's null check (`nullptr != result`).

> This scan is worth keeping: it is the only systematic entry for "the implementation writes through null when the caller does not ask for the answer".
> It has produced one segmentation fault in the past (B279).

### 2.2 A `return NOERROR` exit that never writes the out-parameter — **0 sites**

For each `[out] T& name` of each method, if the function body contains `return NOERROR` and
`name` never appears, that is "answers success, but what the caller reads is garbage".

Result: **0 sites**. The 30 candidates that came out of the first run were each looked at. All of them are "failure paths" —
`GetCurrency`/`GetRoundingMode`/`GetWeekYear`/`IsCharsetDetected`/a pile of
`UNSUPPORTED` and `NO_SUCH_ELEMENT`. They return only an error code and correctly do not write the parameter.

### 2.3 Empty function bodies / only `return NOERROR` — 85 sites, all benign

Each one was looked at and grouped into six classes (details in `docs/Libcore_Memory_Safety_Report.md` §4):
constructors, the no-op of `Close`/`Flush`, the pass-through of `BlockGuard`/`CloseGuard`,
`CheckAccess` (no security manager), `TraceInstructions` (deprecated in Java),
`PushbackInputStream::Mark` (Java does not support mark either), `Member::SetAccessible`
(CDL has no access restriction; `IsAccessible` is always true, and the comment says so).

### 2.4 Interfaces declared in CDL that no implementation serves

After aligning the inventory's interfaces with the coclass `involves`, **only one interface is
never mentioned in `libcore/inc` or `libcore/src`**: `como::security::cca::IInstanceFactory`
(`IObjectInput`/`IFormattable` are only `Probe`d inside dead branches).

How to handle them: this kind of "paper contract" is either given an implementation, or the CDL comment states "reserved". Not touched this round.

## 3. Coverage of contract blocks (this is documentation debt, not a defect)

| Item | Count |
|---|---:|
| Interface methods | 3366 |
| Methods with a `//@IX_N#` contract block | **218 (6.5%)** |
| Overload declarations | 751 |
| Of those, with a contract block | 214 (**537 overloads have no block**) |
| inventory `anomalies` | 773 (745 of them are the conventional noise of "an overload is missing a block") |

Contract blocks are the anchors `tools/libcore_inventory.py` uses to align "declaration ↔ implementation ↔ test".
A missing block does not affect execution. It affects only auditability. The next step should fill **the interfaces that tests cite the most**
(`ICollection`/`IList`/`IMap`/`IReader`/`IWriter`), rather than spreading the work evenly.

## 4. How tests cite them (a lower bound on testable coverage)

| Item | Cited by a test | Total | Ratio |
|---|---:|---:|---:|
| Interfaces | 273 | 323 (20 duplicate `*Static::Class` names removed) | 85% |
| Coclasses | 180 | 208 | 87% |

The 50 interfaces never cited by any test fall into three classes:

1. **The OS-struct family (16)**: `IStructStat`/`IStructStatVfs`/`IStructUtsname`/
   `IStructPasswd`/`IStructFlock`/`IStructPollfd`/`IStructLinger`/`IStructTimeval`/
   `IStructUcred`/`IStructCapUserHeader`/`IStructCapUserData`/`IStructAddrinfo`/
   `IStructGroupReq`/`IStructGroupSourceReq`/`IStructIfaddrs` — filled by `Linux.cpp`.
   A test has to build a real socket/fd to cover them, and the payoff is low;
2. **ICU / native internals (9)**: `IICU`, `ILocaleData`, `ITimeZoneNames`, `IZoneInfoDB`,
   `IZoneInfoWallTime`, `ITimeZoneGetter`, `IStreamDecoder/Encoder`, `IReadable`;
3. **Pass-through drafts (8)**: `IBlockGuard`/`IBlockGuardPolicy`/`ICloseGuard`/`ICloseGuardReporter`/
   `ICloseGuardTracker`/`ISocketTagger`/`IObjectInput`/`IFormattable`.

Conclusion: **there is no interface that "should be a user-facing surface and is completely untested"**. Everything uncovered belongs to the three classes above.
This judgment is written here so that a later "this interface has no test" investigation is not repeated.

## 5. Recorded contract gaps (not fixed, or they have to change together with the design)

| ID | Fact | Why it is not changed |
|---|---|---|
| B13 | `[out] T*` in CDL (not `T&`) is recorded as `OUT`, and reflection treats it as "the address of the caller's pointer". All 4 `Format` parameters in the library are of this class, and reflection cannot reach them | The `OUT` semantics of the metadata have to change, or those 4 signatures have to change. That involves the generator and every caller |
| B288 | The `Array<T>` handle is two legs, `mData + mSize`. One handle cannot be read and written by two threads at the same time | The handle would have to become an atomic type, touching hundreds of sites across the tree. CHM already works around it in place |
| — | `HasNext()` on `IScanner`/`IIterator` answers Boolean and has no ECode channel, so `IllegalStateException` after close cannot be expressed | Model limitation (already recorded as B256) |
| — | Static helpers such as `Object::ToString(IInterface*)` return String and carry no ECode, so a callee's refusal is dropped | The same family was already changed, site by site, to `IObject::Probe + FAIL_RETURN` in B222/B251. The remaining call sites are in the B222 entry |

## 6. Next step (dynamic contract cases)

The static side has reached "there is no gap that can be decided mechanically". Next is **refusal-path cases built per interface**:

1. Pick the five most-used interfaces, `ICollection`/`IList`/`IMap`/`IReader`/`IWriter`,
   and for each method ask at least once "what is answered when an argument is illegal, and is the object state unchanged";
2. Use the existing whole-component scan in `test/libcore/como/core/class` as a supplement for "every method can be called through reflection"
   (that case already covers more than 1000 methods);
3. Compare the answers of the "refusal paths" with Java's exception types, line by line (that part belongs to the differential report).

## 7. Conclusions

- The **implementation completeness** of the contract is good: the three scans of optional out-parameters, success-path out-parameters, and empty function bodies found no new defect;
- the **auditability** of the contract is weak: contract blocks cover only 6.5% of methods, and 537 overloads have no block;
- what actually needs to change is four items at the **model layer** (B13, B288, `HasNext` with no channel, static helpers dropping ECode).
  They cannot be solved by "changing it to match Java".

## 5.1 The 82 sites whose whole body only answers "not supported" (classified one class at a time)

Every method whose "function body is only the one statement `return E_UNSUPPORTED_OPERATION_EXCEPTION;`" was swept
(82 sites) and split into four classes by Java's answer:

An exact count by class name is **81 sites** (after the B325 fix):

| Class | Sites | Example | Versus Java |
|---|---:|---|---|
| Immutable / read-only views | 29 | `Set*`/`Add*` of `ImmutableGregorianDate` (the read-only projection of a calendar) | Java likewise answers `UnsupportedOperationException` |
| Read-only collection views | 21 | `Collections::UnmodifiableCollection/List/Map/SortedMap/SortedSet/EntrySet/EntryIterator`, `EmptyListIterator::Add`, `EmptyMap::PutIfAbsent` | Same |
| Abstract base classes | 6 | `AbstractList::Set/Add/Remove`, `AbstractMap::Put`, `AbstractCollection::Add`, `SimpleImmutableEntry::SetValue` | Same |
| Java also answers not supported | 11 | `Thread::Stop/Suspend/Resume/Destroy`, `CopyOnWriteArrayList::Itr::Remove`, `ConcurrentHashMap::ValuesView::Add`, `IdentityHashMap::AnEntrySet::Add`, `NewCondition` of the two `StampedLock` views, `CharsetDecoder::IsCharsetDetected` (an encoder that does not auto-detect), `AttributeEntry::SetValue`, the iterators of `Arrays` | Same |
| Base-class placeholders, implemented by a subclass | 7 | `Calendar::GetWeekYear/GetWeeksInWeekYear/SetWeekDate` (`GregorianCalendar` has the implementation), `NumberFormat::GetCurrency/SetCurrency/GetRoundingMode/SetRoundingMode` (`DecimalFormat` has the implementation) | The base answers UOE; the subclass follows Java |
| In-tree implementation details | 2 | `ByteBuffer::SetAccessible`, `ConcurrentHashMap::Node::SetValue` (the public one is `MapEntry::SetValue`, which is implemented and has a criterion) | Not public |
| **Real defect** | **1** | `LinkedBlockingDeque::Itr::Remove` (B325, fixed) | Java really does remove it |

The four `NumberFormat` methods that I originally recorded as "real gaps" turned out, on checking, to be **base-class placeholders**: `GetInstance` returns
`CDecimalFormat`, and `GetCurrency/SetCurrency/GetRoundingMode/SetRoundingMode` all have implementations at
`DecimalFormat.cpp:820/826/845/852`. A call through `INumberFormat` dispatches there.
The three `Calendar` methods are the same (`GregorianCalendar::GetWeekYear` is at `:1431`).

`ByteBuffer::SetAccessible` and `ConcurrentHashMap::Node::SetValue` are in-tree implementation details
(the latter is not public: the public one is `MapEntry::SetValue`, which is implemented and has a criterion).

**This class of scan is worth keeping**: it is the only systematic entry for "the API surface says it exists, and the implementation does not do it" —
B325, and the earlier `File::ToURI` and `XMLUtils::Save/Load`, were all found this way.
