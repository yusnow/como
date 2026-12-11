# jsr166 concurrency-test migration list

This file records the progress of migrating Android libcore's `jsr166-tests` onto COMO libcore,
registered directory by directory (= test class by test class; this jsr166 tree has no subdirectories), so later rounds can continue.

- Android test source: `/home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166`
- Where they migrate to: COMO `test/libcore/como/util/concurrent/` and
  `test/libcore/como/util/linkedlist/`, `test/libcore/como/core/threadlocal/`.
- Every migrated case notes, in its source file, the jsr166 test file and test method it corresponds to.

**This file is a progress record, not a completion claim.** "Migrated" does not mean "compiled", and it does not mean
"passed". Only a row marked "migrated and passed" has been migrated, actually run, and passed.

---

## 1. Inventory

`jsr166-tests/src/test/java/jsr166` **has no subdirectories**. All 93 `.java` files lie flat in
this one directory (plus `JSR166TestCase.java`, the shared base class, with 0 test methods).
So "by directory" here reduces to batching "by class (file)".

| Item | Count |
|---|---:|
| Directories | 1 |
| Files | 93 |
| Test methods (`public void test*`) | **3398** |

(The 3408 recorded earlier was counted by another rule; this table is the measured sum of
`grep -cE '^\s+public void test'` file by file.)

Top ten by method count:

| File | Methods |
|---|---:|
| ReentrantReadWriteLockTest.java | 71 distinct (197 definitions) |
| StampedLockTest.java | 42 | `CStampedLock` (+ the pair of `Lock`s it hands out) | 16 (13 → 16) | 40 | migrated and passed (2 not applicable, see §4.19) |
| LinkedBlockingDequeTest.java | 99 | `CLinkedBlockingDeque` (+ the family of interfaces it also serves) | 16 (12 → 16) | 74 | migrated and passed (25 not applicable, see §4.20) |
| DelayQueueTest.java | 45 | `CDelayQueue` (+ the family of interfaces it also serves) | 17 (15 → 17) | 33 | migrated and passed (12 not applicable, see §4.21) |
| PriorityBlockingQueueTest.java | 45 | `CPriorityBlockingQueue` (+ the family of interfaces it also serves) | 14 (12 → 14) | 31 | migrated and passed (14 not applicable, see §4.22) |
| CopyOnWriteArrayListTest.java | 50 | `CCopyOnWriteArrayList` | 12 (9 → 12, list and set share one binary) | 32 | migrated and passed (18 not applicable, see §4.23) |
| CopyOnWriteArraySetTest.java | 23 | `CCopyOnWriteArraySet` | (the same binary, see the row above) | 17 | migrated and passed (6 not applicable, see §4.24) |
| LinkedBlockingQueueTest.java | 49 | `CLinkedBlockingQueue` | 13 (12 → 13) | 36 | migrated and passed (13 not applicable, see §4.27) |
| SynchronousQueueTest.java | 33 distinct (93 definitions) | `CSynchronousQueue` | 16 (11 → 16) | 29 aligned (7 + 20 + 2), 1 half-applicable, 3 not applicable (see §4.26) | migrated and passed (19 not applicable, see §4.26; the half where the putter is interrupted was filled in only on 2026-10-24) |
| ArrayBlockingQueueTest.java | 49 | `CArrayBlockingQueue` | 11 (9 → 11) | 41 | migrated and passed (8 not applicable, see §4.25) |
| ReentrantLockTest.java | 48 distinct (130 definitions) |
| CompletableFutureTest.java | 106 |
| ThreadPoolExecutorTest.java | 104 |
| LinkedBlockingDequeTest.java | 99 |
| ThreadPoolExecutorSubclassTest.java | 98 |
| SynchronousQueueTest.java | 33 distinct (93 definitions) |
| ConcurrentSkipListSubMapTest.java | 92 |
| ForkJoinTask8Test.java | 91 |
| SemaphoreTest.java | 88 |

## 2. Concurrency on the COMO side that has a counterpart

COMO libcore implements only a few concurrency classes. Each was checked against the generated
artifacts (`out/target/<config>/system/entrypoint/`):

| COMO component / class | Has a coclass? | Note |
|---|---|---|
| `CConcurrentHashMap` | yes | interface `IConcurrentHashMap`, no Java 8 default methods |
| `CConcurrentLinkedQueue` | yes | interface `IConcurrentLinkedQueue`, no `ToArray(a)` overload |
| `CDelayQueue` | yes | new interface `IDelayed` (when it comes due, and how the order is ranked — on the Java side
  `Delayed extends Comparable<Delayed>`; interfaces here do not inherit from each other, so both sentences are asked of this one)
  + coclass; it also serves `IBlockingQueue` / `IQueue` / `ICollection`. Only what has come due is handed out,
  but "how many", "walk once", "take out by what it equals", and "clear in one go" all cover what has not come due (Java is the same).
  A thing that cannot say when it comes due is refused in every case (`E_CLASS_CAST_EXCEPTION`). Timed `Offer`: Java looks at
  neither the time nor the unit, and answers true for a null unit; here, by this library's `IBlockingQueue` contract, the answer is
  `E_NULL_POINTER_EXCEPTION` |
| `CLinkedTransferQueue` | yes | new interface `ITransferQueue` (the five transfer methods); also serves
  `IBlockingQueue` / `IQueue` / `ICollection`; unbounded, putting in never waits. "If nobody comes, take the thing
  back" (both timeout and interrupt) is done the way Java does it — its own comment does not say this sentence. Timed
  `Offer`: Java's `LinkedTransferQueue` does not look at the time or the unit at all (unbounded, so it never waits),
  and answers true even for a null unit; here, by the contract this library's `IBlockingQueue` declares, the answer is
  `E_NULL_POINTER_EXCEPTION` |
| `CConcurrentLinkedDeque` | yes | new interface `IConcurrentLinkedDeque`; also serves `IDeque`. Each end has two names, "answer an error" and "answer empty"; no `toArray(T[])`. The chain is covered by one lock (the Java one is lock-free; it walks backward by the prev pointer, and doing that under reference counting either makes a cycle or reads a node that has already been released) |
| `CAtomicInteger` | yes | no `updateAndGet` / `accumulateAndGet` family |
| `CAtomicLong` | yes | same as above |
| `CAtomicBoolean` | yes | |
| `CThreadLocal` | yes | no `InheritableThreadLocal` family |
| `ThreadLocalRandom` | **no** | only `IThreadLocalRandom`; the generated artifacts have no `CThreadLocalRandom`, so it cannot be instantiated |
| `LockSupport` | **no** | there is `LockSupport.cpp` but the cdl has no `ILockSupport`, so it cannot be instantiated |
| `CLinkedList` | yes | also serves `IDeque` / `IQueue`; not concurrent, but jsr166 has tests for it |
| `CSemaphore` | yes | interface `ISemaphore` |
| `CReentrantLock` | yes | also serves `ILock`; no `Condition` (Java's `newCondition` has no counterpart) |
| `CReentrantReadWriteLock` | yes | new interface `IReadWriteLock`; the two locks are made by it itself, not coclasses; the read lock has no `Condition` |
| `CStampedLock` | yes | new interface `IStampedLock`; three ways of taking it (write / read / optimistic read) each answer one stamp; a stamp is a receipt, not a right; `AsReadWriteLock` reuses the `IReadWriteLock` view; Java 16's `asReadLock` / `asWriteLock` are absent |
| `CPhaser` | yes | new interface `IPhaser`; a family (parent and child) shares one phase number; Java's `onAdvance` is left for subclasses, and here it uses its own answer (counting down to zero ends it) |
| `CLinkedBlockingQueue` / `CArrayBlockingQueue` | yes | also serve `IBlockingQueue` |
| `CLinkedBlockingDeque` | yes | new interface `IBlockingDeque` (the eight timed methods, one set at each end); also serves `IDeque` and `IBlockingQueue`; Java's has no fairness tier |
| `CThreadPoolExecutor` / `CExecutors` | yes | Java's static factories are on `ExecutorsStatic::Class` |
| `CAtomicReference` | yes | no `*StampedReference` / `*MarkableReference` / `*FieldUpdater` / `*Array` |
| `CAtomicStampedReference` / `CAtomicMarkableReference` | yes | Java's lambda methods are not declared |
| `CDoubleAdder` | yes | no `DoubleAccumulator` |
| `CCopyOnWriteArrayList` / `CCopyOnWriteArraySet` | yes | the iterator's `Remove` answers unsupported, as Java does |
| `CConcurrentSkipListMap` / `CConcurrentSkipListSet` | yes | no Java 8 default methods or lambda methods |
| `CCountDownLatch` | yes | interface `ICountDownLatch` |
| `CCyclicBarrier` | yes | interface `ICyclicBarrier`, no `Phaser` |
| `CExchanger` | yes | interface `IExchanger` |
| `CSynchronousQueue` | yes | also serves `IBlockingQueue`; holds no elements; as a collection it always answers "empty" |
| `CPriorityBlockingQueue` | yes | also serves `IBlockingQueue`; ordered by the order the elements themselves state; does not take a `Comparator` |
| `CAtomicIntegerArray` / `CAtomicLongArray` / `CAtomicReferenceArray` | yes | three new interfaces; does not take lambdas (the `updateAndGet` family) or `lazySet` |
| `CTimeUnit` | yes | interface `ITimeUnit`; conversions match Java value by value |

The second half of the table above (from `CSemaphore` through `CTimeUnit`, and the newly added `CAtomicStampedReference`,
`CAtomicMarkableReference`, and `CDoubleAdder` under `atomic`) are coclasses **newly ported in** in 2026-10 from java.util.concurrent:
they have implementations, and each has its own COMO cases
(under `test/libcore/como/util/concurrent/`, the twelve directories semaphore, locks, blockingqueue,
executor, atomic, copyonwrite, skiplist, countdownlatch, cyclicbarrier,
exchanger, synchronousqueue, and priorityblockingqueue;
under atomic there are also integerarray, longarray, and referencearray, under locks there are reentrantlock, readwritelock, and stampedlock, and there are also linkedblockingdeque and phaser). The sentence originally written here was "not one of the corresponding jsr166 tests has been migrated yet", and that is no longer true: since then, class by class, the batch from
`SemaphoreTest` through `AtomicMarkableReferenceTest` has been migrated (see the table in §3 and the sections from §4.14 on).
**The last one that had been left out is `ThreadPoolExecutorTest`**: in §3 it had been counted among "the rest: no corresponding
implementation", which contradicts the table above in §2. This round fills it in (§4.33).

Still not implemented (so the corresponding directories do not apply as a whole): `ForkJoinPool` /
`CompletableFuture` / `ScheduledExecutorService`,
`AbstractQueuedSynchronizer`,
the remaining `BlockingQueue` / `Deque` (other than `CLinkedList` and the five already implemented),
`LongAccumulator` / `DoubleAccumulator` (Java hands the operation in as a
lambda, and an interface cannot pass that), `*FieldUpdater` / `*Array`,
`ThreadLocalRandom`.

## 3. Status, directory by directory (class by class)

What the statuses mean:

- **migrated and passed**: the case is written, compiled, executed, and passed.
- **partially migrated**: some methods of the class are migrated; the rest are listed with a reason they do not apply.
- **not yet migrated**: it can be done, and it has not been done.
- **not applicable**: COMO has no corresponding implementation / corresponding API, so it cannot be migrated.

| jsr166 file | Methods | COMO counterpart | COMO cases | Methods migrated | Status |
|---|---:|---|---:|---:|---|
| ConcurrentLinkedQueueTest.java | 38 | `CConcurrentLinkedQueue` | 36 (17 → 36) | 35 | migrated and passed (3 cases not applicable) |
| ConcurrentLinkedDequeTest.java | 62 | `CConcurrentLinkedDeque` | 13 (12 → 13) | 57 | migrated and passed (5 cases not applicable) |
| LinkedTransferQueueTest.java | 56 | `CLinkedTransferQueue` | 17 (13 → 17) | 50 | migrated and passed (6 cases not applicable; the 3 about "a transferer does not count as a waiting consumer", "draining while another thread is still putting in", and "take out and put back in" were filled in on 2026-10-24) |
| DelayQueueTest.java | 45 | `CDelayQueue` | 19 (15 → 19) | 42 | migrated and passed (3 cases not applicable; the 4 about the four faces of AddAll and draining while another thread is still putting in were filled in on 2026-10-24) |
| AbstractQueueTest.java | 12 | `AbstractQueue` (the existing base class, asked through `CArrayBlockingQueue`) | 8 (added) | 12 | migrated and passed |
| BlockingQueueTest.java | 18 | `CArrayBlockingQueue` / `CLinkedBlockingQueue` | 9 (added) | 18 | migrated and passed |
| TimeUnitTest.java | 17 | `CTimeUnit` | 11 (10 → 11) | 16 | migrated and passed (`testSerialization` not applicable) |
| EntryTest.java | 8 | `CSimpleEntry` / `CSimpleImmutableEntry` | 1 (added; the other 7 cases were already in these two directories) | 8 | migrated and passed |
| CollectionTest.java | 2 | — | 0 | 0 | not applicable: an abstract class, parameterized by each collection's tests; the only one, "empty is empty", is asked by every collection |
| ConcurrentHashMapTest.java | 54 | `CConcurrentHashMap` | 48 (30 → 48) | 49 | migrated and passed (5 cases not applicable; two on 2026-10-24 are for "must not drop during resize" and the stress table) |
| AtomicIntegerTest.java | 20 | `CAtomicInteger` | 20 (14 → 20) | 19 | migrated and passed (1 case not applicable) |
| AtomicLongTest.java | 20 | `CAtomicLong` | 19 (13 → 19) | 19 | migrated and passed (1 case not applicable) |
| AtomicBooleanTest.java | 10 | `CAtomicBoolean` | 10 (7 → 10) | 9 | migrated and passed (1 case not applicable) |
| LinkedListTest.java | 46 | `CLinkedList` (+`IDeque`) | 64 (27 → 64) | 44 | migrated and passed (2 cases not applicable) |
| ThreadLocalTest.java | 3 | `CThreadLocal` | 5 (already there) | 1 | migrated and passed (2 cases not applicable) |
| PhaserTest.java | 38 | `CPhaser` | 17 (13 → 17) | 37 | migrated and passed (the 4 about before and after an interrupt, and the one about a timed wait being interrupted, were filled in on 2026-10-24, and one defect was caught, "when the time is not positive, look at the time first", see §6.33; phase-number wraparound would take 2.1 billion rounds, and is not done) |
| SemaphoreTest.java | 40 distinct (88 definitions) | `CSemaphore` | 15 (8 → 15) | all 40 are accounted for (23 named + 17 variants; the variants are covered by 5 cases) | migrated (see §4.14; on 2026-10-24 the 28 multithreaded scenarios were asked once fair and once non-fair, and one defect, "ask about the interrupt first", was caught, see §6.32) |
| CyclicBarrierTest.java | 18 | `CCyclicBarrier` | 9 (6 → 9) | 15 | migrated and passed (3 cases not applicable, see §4.15) |
| CountDownLatchTest.java | 9 | `CCountDownLatch` | 11 (9 → 11) | 9 | migrated and passed |
| ExchangerTest.java | 6 | `CExchanger` | 10 (7 → 10) | 6 | migrated and passed (the two about interrupts had no case before; see the note at the end dated 2026-10-24) |
| ReentrantLockTest.java | 48 distinct (130 definitions) | `CReentrantLock` (+ the `Condition` it makes itself) | 20 (13 → 20) | 41 aligned / 7 not applicable (all 48 are accounted for) | recomputed (the old note "34 covered + 22 not applicable = 56" is larger than 48, because definition sites were counted as methods; the result method by method is in §4.17) |
| ReentrantReadWriteLockTest.java | 71 distinct (197 definitions) | `CReentrantReadWriteLock` (+ that pair of `Lock`s, + the `Condition` the write lock makes) | 19 (9 → 19) | 54 aligned (37 + 17) / 17 not applicable (all 71 are accounted for) | partially migrated (the old note "47 covered + 19 not applicable = 66" does not hold, see §4.18) |
| ConcurrentHashMap8Test.java | 87 | no Java 8 default methods | 0 | 0 | not applicable |
| Atomic8Test.java | 40 | no `updateAndGet` family | 0 | 0 | not applicable |
| ThreadLocalRandomTest.java | 18 | no coclass | 0 | 0 | not applicable |
| ThreadLocalRandom8Test.java | 14 | no coclass | 0 | 0 | not applicable |
| LockSupportTest.java | 48 | no `ILockSupport` | 0 | 0 | not applicable |
| ConcurrentSkipListMapTest.java | 60 | `CConcurrentSkipListMap` | 10 (6 → 10) | 16 | partially migrated (44 not applicable, see §4.29) |
| ConcurrentSkipListSetTest.java | 41 | `CConcurrentSkipListSet` | 10 (6 → 10) | 10 | partially migrated (31 not applicable, see §4.29) |
| AtomicIntegerArrayTest.java | 19 | `CAtomicIntegerArray` | 8 (7 → 8) | 13 | partially migrated (6 not applicable, see §4.30) |
| AtomicLongArrayTest.java | 19 | `CAtomicLongArray` | 8 (7 → 8) | 13 | partially migrated (6 not applicable, see §4.30) |
| AtomicReferenceArrayTest.java | 13 | `CAtomicReferenceArray` | 7 (6 → 7) | 7 | partially migrated (6 not applicable, see §4.30) |
| LongAdderTest.java | 13 | `CLongAdder` | 6 (5 → 6) | 6 | partially migrated (7 not applicable, see §4.31) |
| DoubleAdderTest.java | 11 | `CDoubleAdder` | 5 (4 → 5) | 4 | partially migrated (7 not applicable, see §4.31) |
| AtomicReferenceTest.java | 10 | `CAtomicReference` | 8 (7 → 8) | 6 | partially migrated (4 not applicable, see §4.32) |
| AtomicStampedReferenceTest.java | 7 | `CAtomicStampedReference` | 8 (7 → 8) | 5 | partially migrated (2 not applicable, see §4.32) |
| AtomicMarkableReferenceTest.java | 7 | `CAtomicMarkableReference` | 7 (6 → 7) | 5 | partially migrated (2 not applicable, see §4.32) |
| ThreadPoolExecutorTest.java | 104 | `CThreadPoolExecutor` / `CExecutors` | 51 (28 → 51) | 50 | partially migrated (54 not applicable, see §4.33; 10 of them were newly migrated this round, and 40 are held, method by method, by existing cases) |
| ExecutorsTest.java | 32 | `CExecutors` (three factories on `ExecutorsStatic::Class`) | the three factory ones among the 32 are held by existing cases in the executor directory | 4 | partially migrated (28 not applicable, see §4.33) |
| the other 54 files | 1959 | no corresponding implementation | 0 | 0 | not applicable |
| **Total** | **3398** | | **310** | **754** |

(The total row was recomputed from the table, row by row: 1439 methods are split across 39 named files,
and the other 54 files have 1959 methods. The migrated column was previously written as 983, which did not add up to the row-by-row 689;
on 2026-10-24 the three accounts were checked again row by row (concurrent deque +1, transfer queue +7, delay queue +3),
going from 743 to 754, and cases from 304 to 310 (4 of them are new examples of the transfer/delay queues, 1 is the semaphore's, 1 is the phaser's),
and the row-by-row figures still stand. Of the 54 "other" files, 14
have no test method of their own; they are variant subclasses (the `ArrayBlockingQueueFairTest` kind) and the shared base class
`JSR166TestCase`.)

The "methods migrated" column counts **original jsr166 test methods**, not COMO cases — one
COMO case may hold several original methods at once (for example "the queue comes out in the order it went in" is both part of `testPoll`
and part of `testSize`), and one original method may be split into several cases.

## 4. Method-by-method status of each directory already handled

### 4.1 `ConcurrentLinkedQueueTest.java` (38 → migrated 35, not applicable 3)

Not applicable: `testToArray_NullArg`, `testToArray1_BadArg` (both need `toArray(T[])`;
this queue answers only with an array it makes itself, and there is no "array handed in" it can refuse),
`testSerialization` (no serialization).

17 cases added this round (`test/libcore/como/util/concurrent/concurrentlinkedqueue/main.cpp`),
covering `testConstructor1`, `testConstructor4`, `testConstructor5`, `testSize`,
`testOffer`, `testAdd`, `testAddAll2`, `testAddAll3`, `testAddAll5`, `testPoll`,
`testPeek`, `testRemove`, `testRemoveElement`, `testContains`, `testToArray2`,
`testEmptyIterator`, `testIteratorOrdering`, `testWeaklyConsistentIteration`,
`testToString`. jsr166's `SIZE` is 20, copied here. Every expected value was read on the local JDK,
not deduced from the implementation.

### 4.2 `ConcurrentHashMapTest.java` (54 → migrated 49, not applicable 5)

Not applicable: `testSerialization` (no serialization) and `testComparableFamily`,
`testGenericComparable`, `testGenericComparable2`, `testMixedComparable`
(all four depend on Java using `Comparable`, inside an overfull bucket, to rank colliding keys; this table's buckets
have no such ranking that can be tested).

15 cases added this round (`.../concurrenthashmap/main.cpp`), covering `testHashCode`,
`testGet`, `testKeySetToArray`, `testValuesToArray`, `testEntrySetToArray`,
`testConstructor1`…`testConstructor5`, `testGet_NullPointerException`,
`testContainsKey_NullPointerException`, `testContainsValue_NullPointerException`,
`testContains_NullPointerException`, `testPutIfAbsent1/2_NullPointerException`,
`testReplace_NullPointerException`, `testReplaceValue_NullPointerException`,
`testReplace2_NullPointerException`, `testReplaceValue2/3_NullPointerException`,
`testRemove1/2_NullPointerException`, `testRemove3`, `testSetValueWriteThrough`.
Another 2 cases were written this round as regressions for the two defects "the key set asks for an array by interface" and "a view's ContainsAll is given a null pointer",
and they are not jsr166 methods (see §6).

### 4.3 `AtomicIntegerTest` / `AtomicLongTest` / `AtomicBooleanTest` (50 → migrated 47)

1 case each is not applicable (`testSerialization`). Filled in this round, each: `testConstructor`,
`testConstructor2`, `testCompareAndSetInMultipleThreads`, `testToString`,
`testIntValue`, `testLongValue`, `testFloatValue`, `testDoubleValue` (the boolean group
does not have the last four). `VALUES` is taken from jsr166 as
`{ MIN_VALUE, -1, 0, 1, 42, MAX_VALUE }`, and the long integer adds the two further levels `Long.MIN/MAX_VALUE`.
The multithreaded CAS one uses two threads plus an explicit completion condition (one changes 1 into 2, the other only waits until 2 appears and
changes it into 3, and the main caller asserts 3 after `Join(10000)`), and does not guess the timing by sleeping.
Each also adds 1 self-written case of wraparound at both ends (see the note in §6).

### 4.4 `LinkedListTest.java` (46 → migrated 44, not applicable 2)

Not applicable: `testToArray_NullArg`, `testToArray1_BadArg` (they need `toArray(T[])`).

37 cases added this round (`test/libcore/como/util/linkedlist/main.cpp`, 27 → 64). This
class is not in the concurrency package, but it is the one large block in jsr166-tests that COMO's `CLinkedList` can line up with,
and `CLinkedList` also serves `IDeque`. jsr166's `addFirst` / `push` / `pop` /
`offerFirst` / `pollLast` / `peekFirst` / `peekLast` / `getFirst` / `getLast` /
`removeFirstOccurrence` / `removeLastOccurrence` / `descendingIterator` all have
counterparts. **One semantic point, the opposite of `ConcurrentLinkedQueue`, has to be kept in mind**: `LinkedList` **is allowed**
to hold null (`offer(null)` succeeds, `contains(null)` is true), and that one is held by a case of its own.

### 4.5 `ThreadLocalTest.java` (3 → migrated 1, not applicable 2)

Not applicable: `testRemoveITL`, `testGenericITL` — both are built on
`InheritableThreadLocal` (`initialValue()` and `childValue()`).
In COMO's `IThreadLocal` contract, "a thread that has never had a value set answers a null handle"; there is no inheriting family.
The migratable `testRemove` is already held by `ThreadLocalTest.TestRemove` in the existing `test/libcore/como/core/threadlocal/main.cpp`,
and this round did not write it again.

### 4.6 `ConcurrentLinkedDequeTest.java` (62 → migrated 57, not applicable 5)

Not applicable: `testToArray_NullArg`, `testToArray1_BadArg`, `testToArray2` (all need
`toArray(T[])`; this deque answers only with an array it makes itself, the same
gap as `CConcurrentLinkedQueue`), `testSerialization` (this COMO family has no serialization), `testWeaklyConsistentIteration`
(what is walked here is "a whole copy at the moment the iterator is asked for", stronger than Java's weak consistency, so the branch "while walking,
see one that was just added" cannot be written).

`testConstructor5` (the collection **has a null element mixed in**) was rechecked on 2026-10-24: the row
`nc:1,z;sz` in the reference table asks exactly this, and answers `!NullPointerException`, the same as Java —
recording it earlier as "not covered" was the account not lining up with the table. So all 62 of this class are now accounted for:
**57 migrated + 5 not applicable**.

12 self-written cases (run on the JDK first, on `/home/xilong/hd8t/tmp/jprobe/St3.java` and `St4.java`):
what each answers when empty, the order at the two ends, a null handle is refused in every case, take out by "what it equals" (`Remove(obj)`
takes the one nearest the head), walk once (including backward, including `Remove`), four threads put 8000 into one end at once
(not one lost, not one repeated), in batches (including `AddAll` of itself), two deques holding the same things
**are not equal** (Java is like that: it does not answer `AbstractCollection` equality, and the hash is its own too),
answer as an array, construct from a collection, clear in one go (twenty thousand; the chain is taken apart node by node, not released by recursion),
and ask the same object through the `IDeque` face.

The one "two deques holding the same things are not equal" is the **opposite** of the `CLinkedList` / `CArrayList`
side: `AbstractList` answers equality by element, `AbstractCollection` does not,
and Java splits the two sides the same way (`ArrayList` equal, `ConcurrentLinkedDeque` not equal, in `St4.java`).

**A reference table added later** (`/home/xilong/hd8t/tmp/jprobe/CLD57.java` → `cld57.txt`, **78 lines**,
all of them go into `CConcurrentLinkedDequeTest.WhatJavaAnswersOfADequeWithTwoEnds`): **the same, line by line,
no defect caught**. The 12 cases above were written by "asking the JDK one by one"; this table puts both ends, whether when empty
it should answer an error or answer empty, the null handle, the three kinds of `addAll` (itself / not there / with a null mixed in), `containsAll`
`removeAll` `retainAll`, taking out by the walk and taking out twice, the backward walk, batches and clear, constructing from a collection (including not
there and with a null mixed in) into one string of operations and asks them all at once. **All 18 mutation groups turned red**
(`/home/xilong/hd8t/tmp/mut57.py`, supports `python3 mut57.py <substring of the group name>`): the end something is put into
is swapped for the other end (16 lines red), `offer` swapped to the other end (6 lines), `push` swapped to the other end, take-out and look-without-taking swapped to the other end,
`element` changed to the tail, take-out by "what it equals" changed to take the one nearest the tail, the two `removeXxxOccurrence` each walk from
the other end (2 lines each), the backward walk changed to walk forward (3 lines), `contains` answers true for a null handle, the walk's
`Remove` is refused (7 lines) and taking twice in a row is allowed, when empty `GetFirst` / `Pop` are no longer refused,
`addAll` no longer refuses itself (1 line) and no longer refuses a null element, `removeAll` is a no-op (2 lines).

**Two groups in the mutations were first judged equivalent by the reference values, and turned red only after rows were added (a lesson that can be reused)**: swapping `offer` to the other end
turned **not one line red** in the first batch of 70 lines — the table had only one line that used `o:`, and it sat between `of:` and `ol:`,
so after the swap the order happened not to change. It turned red only after 8 lines were added (the kind "put two at one end first, then put with `o:`").
**Wherever two names are really the same thing, the table has to have a few lines that place them side by side.**

### 4.7 `LinkedTransferQueueTest.java` (56 → migrated 50, not applicable 6)

Not applicable: `testSerialization` (this COMO family has no serialization), `testToArray1_BadArg` and
`testToArray2` (they need `toArray(T[])`; this queue answers only with an array it makes itself),
`testOfferInExecutor` and `testPollInExecutor` (this tree has no Executor),
`testWeaklyConsistentIteration` (walking once here is "a whole copy at the moment the iterator is asked for", stronger than Java's
weak consistency, so the branch "while walking, see one that was just added" cannot be written).

Account rechecked on 2026-10-24: of the 9 previously recorded as "not covered", **the five constructors and the four iterators were in fact all asked by the reference table**
— the five lines of `n` and `nc:` ask the constructors (default / with things / empty / not there / with a null mixed in),
`n;a:1;a:2;a:3;it;ta` asks the order of one walk, `ir` asks "take out the one just handed over, leaving 2 3",
`iw` asks "taking twice in a row answers `!IllegalStateException`", and `ir` on an empty table answers
`!NoSuchElementException`. Only two were really not asked, and both got cases:

| Case (`testLinkedTransferQueue`) | Covers |
|---|---|
| `WhatIsBeingDrainedWhileAnotherThreadIsStillPuttingIn` | `testDrainToWithActivePut` — draining while another thread is still putting in: the three that were in the queue when draining started come out in the original order, and after draining "what remains + what was drained" is exactly the total that was put in, not one lost |
| `WhatIsTakenOutByWhatItIsEqualToAndPutInAgain` | `testRemoveElementAndAdd` — take one out by equality, then take another out (the queue is empty), and what is put in again still comes out in order |

14 self-written cases (run on the JDK first, on `/home/xilong/hd8t/tmp/jprobe/St5.java`, St6.java, and St7.java):
what each answers when empty, putting in never waits (unbounded, ten thousand are all accepted), a null handle is refused in every case (but
"is there a null handle" and "take the null handle out" answering false is not an error — Java is like that, the opposite of
the `ConcurrentLinkedDeque` side), hand it to the thread that is already waiting (it does not enter the queue), when nobody is waiting
it is queued at the tail first and then waited on (the thread that takes it out need not be one that waited, and it is taken in the queue's order), the time nobody comes
**takes the thing back** (both timeout and interrupt; Java's comment does not say this sentence), a thread that comes later
takes it over, how many threads are waiting to take (including timed Poll, counted separately from how many are in the queue), timed
waiting and not waiting, drain into another collection in one go, and four threads hand over 8000 at once (not one lost, not one
repeated).

### 4.8 `DelayQueueTest.java` (45 → migrated 42, not applicable 3)

Not applicable: `testToArray2`, `testToArray1_BadArg` (both need `toArray(T[])`; this queue answers only with
an array it makes itself), `testPollInExecutor` (this tree has no Executor).

Account rechecked on 2026-10-24: of the 3 previously recorded as "not covered", "those combinations of the constructor" had in fact all been asked in
`SomethingThatDoesNotSayWhenItComesDue` (collection not there / with a null element mixed in /
with one mixed in that cannot say when it comes due). Only `testAddAllSelf` and `testDrainToWithActivePut` remained, and together with
two of the same `AddAll` family they were filled in as two cases:

| Case (`testDelayQueue`) | Covers |
|---|---|
| `WhatAddingAGatheringOfThemDoes` | `testAddAllSelf` (adding itself answers `!IllegalArgumentException`, not one moves), `testAddAll3` (a collection with a null element mixed in answers `!NullPointerException`, nothing went in), `testAddAll5` (an empty collection answers false; a collection with things goes in as a whole batch, and they come out in the order they come due) |
| `WhatIsBeingDrainedWhileAnotherThreadIsStillPuttingIn` | `testDrainToWithActivePut` — draining while another thread is still putting in: the three that were in the queue when draining started come out in the original order, and after draining "what remains + what was drained" is exactly the total that was put in |

So all 45 of this class are now accounted for: **42 migrated + 3 not applicable**.

15 self-written cases (run on the JDK first, on `/home/xilong/hd8t/tmp/jprobe/St8.java`): what each answers when
empty (Take is not asked — it would wait forever), what was put in but has not come due **is also in there**, Peek answers the next
one that is to come due (even if it has not come due yet — Java's comment states this sentence), Poll answers empty when nothing has come due,
handing out in the order they come due (one put in later but coming due sooner comes out first), timed waiting and not waiting (including a non-positive
timeout), an interrupt ends the wait (one each for Take and timed Poll; the thing stays in the queue), a thread that comes later
gets it, one drain **drains only what has already come due**, take-out by "what it equals" and one walk both reach what has not come due,
`toArray` includes what has not come due, the three ways of asking a batch, "when it comes due" is **asked every time** (push the time
back and it keeps being waited on — this is what Java's `testDelay` asks), four threads put 2000 in at once (not
one lost, not one repeated), and the same object asked through three faces.

For "a thing that cannot say when it comes due is refused in every case", Java has no ready answer to copy: in Java the type parameter
says `DelayQueue<E extends Delayed>`, so the question cannot even be asked; it throws `ClassCastException` only when something else is received where a `Delayed` was expected.
Here the answer is `E_CLASS_CAST_EXCEPTION`, written into the coclass comment
and the case. "Timed `Offer` given a null unit" is the same as the previous two batches: Java does not look at the time or the unit (it is unbounded and
never waits) and answers true; here, by this library's `IBlockingQueue` contract, the answer is
`E_NULL_POINTER_EXCEPTION`.

The elements in the cases are a self-written `MyDelay` (following the small class in that Java test): it implements `IDelayed`,
built on `SyncObject` and landed with `COMO_INTERFACE_IMPL_1` — a generated interface can be implemented in a test directory without CDL,
and this move was used in earlier batches (`Counted` in `copyonwrite`).

### 4.9 `AbstractQueueTest.java` (12 → migrated 12)

`AbstractQueue` is not a coclass that can be constructed: it is the half that each queue does not have to write itself — Add comes from
Offer, Remove from Poll, Element from Peek, Clear from Poll, AddAll from Add.
That Java test writes two small queues of its own to ask (one that can take a put, one that cannot); here the same question is asked of a queue that really exists in the tree,
`CArrayBlockingQueue`: one with room stands for "can take a put", a full one stands for "cannot take a put".
All 12 methods are migrated (`testAddS` / `testAddF` / `testAddNPE` / `testRemoveS` /
`testRemoveF` / `testElementS` / `testElementF` / `testAddAll1` / `testAddAllSelf` /
`testAddAll2` / `testAddAll3` / `testAddAll4`), 8 cases, JDK reference values in
`/home/xilong/hd8t/tmp/jprobe/St9.java`.

**The defect fixed in this batch is on this one**: `AbstractQueue::Add` throws away `Offer`'s answer and goes off to read
a flag `Offer` never wrote (`Boolean result;` uninitialized), so `add(null handle)` on a queue that
refuses a null handle answers whatever value was left in memory — most often "it went in" — plus a
"Queue full" error log out of nowhere. Java lets offer's answer stand: `add(null)` throws
NullPointerException. Before the change, 2 cases were red (`Add(nullptr)` answered `E_ILLEGAL_STATE_EXCEPTION`
0x8001010c and logged), and after the change 8/8. `Remove` / `Element` / `Clear` in the same function are the same
shape (throwing away the answer of `Poll` / `Peek`), and they were changed together so that the callee's answer stands — no queue in the tree today has a
`Poll` / `Peek` that fails, so these three **have no before-the-change comparison**, and only the `Add` one does.

### 4.10 `EntryTest.java` (8 → migrated 8)

What is tested is the `Map.Entry` contract, and both `CSimpleEntry` and `CSimpleImmutableEntry` implement it. Of the 8 methods,
7 were already in the two directories `test/libcore/como/util/{simpleentry,simpleimmutableentry}`
(what it is constructed holding, constructed from another entry, what it equals and the hash, the unmodifiable one refuses a change,
`toString`). This round only fills in the last one, and along the way fixes an answer that was the opposite of Java: `setValue(null value)` —
Java's `SimpleEntry` accepts it without complaint and answers back the original value; here it used to refuse (`VALIDATE_NOT_NULL`,
answering `E_POINTER_NULL_EXCEPTION` 0x8000000e). JDK reference values are in St9.java. The new case was red before the change, and after the change
8/8.

### 4.11 `BlockingQueueTest.java` (18 → migrated 18)

The jsr166 one is the contract "every `BlockingQueue` should answer this way"; the abstract methods are run by each implementing subclass. Here
it is landed on two coclasses that really exist in the tree: `CArrayBlockingQueue` (holds at most the given number) and
`CLinkedBlockingQueue` (when no capacity is given, holds until an Integer cannot count it). All 18 methods are migrated
(`testOfferNull` / `testAddNull` / `testTimedOfferNull` / `testPutNull` / `testAddAllNull` /
`testAddAllNullElements` / `testToArray_NullArray` / `testDrainToNull` / `testDrainToSelf` /
`testDrainToNullN` / `testDrainToSelfN` / `testDrainToNonPositiveMaxElements` /
`testTimedPollWithOffer` / `testTakeFromEmptyBlocksInterruptibly` /
`testTakeFromEmptyAfterInterrupt` / `testTimedPollFromEmptyBlocksInterruptibly` /
`testTimedPollFromEmptyAfterInterrupt` / `testRemoveElement`), 9 cases, JDK reference values in
`/home/xilong/hd8t/tmp/jprobe/St10.java`.

**The only defect fixed in this batch is in `PutIn` / `TakeOut`, the two functions "everything stands on"**:
the interrupt is asked only **inside** the loop that "waits until it finds there is nothing to take / nowhere to put", so
when the queue has something, or still has room to put, `Take` / `Put` / timed `Poll` / timed `Offer`
**take and put as usual**, and do not mention the interrupt at all. Java is `lock.lockInterruptibly()`: it asks about the interrupt before it has even started,
so a thread that arrives already interrupted always answers `InterruptedException`. Before the change, `Take` (one element in the queue,
thread already interrupted) answered `NOERROR` (0x0) and **took that element away**; after the change it answers
`E_INTERRUPTED_EXCEPTION` and the element is still there. Before the change 1 case was red, and after the change 9/9. Untimed `Offer`/`Poll`
are calls that do not wait, and Java does not end them by interrupt either — that point is held by a case of its own.

**Two suspicions the data rejected (written down so they are not looked up again)**: (1) the thought that "a time that is not positive" would wait
forever — measured, it does not: `Poll(timeout, unit, …)` and `Offer(e, timeout, unit, …)` fold the time into "ask once on the spot" before entering
`PutIn`/`TakeOut` (`nanos > 0 ? nanos : 0`), which was already
right, so that case is a guard, not a fix. (2) the thought that removing the sentence "if the upper bound is not positive, answer 0" in `DrainTo` would
be visible — it is not visible: the loop condition `drained < maxElements` does not enter a single step when the upper bound is not positive, and the answer
is 0.

**One existing inconsistency of this library, not touched in this batch**: `ToArray(nullptr)` answers the runtime's
`E_POINTER_NULL_EXCEPTION` (0x8000000e), while this library's own methods answer
`como::core::E_NULL_POINTER_EXCEPTION` (0x8001000a) — the two codes say the same thing, and both
have been there a long time.

"Set the interrupt on itself first, then ask the queue" in the cases uses `Thread::GetCurrentThread(&me)` +
`me->Interrupt()` (the test's own thread has to be this library's `Thread`, or `Thread::Interrupted()` will not
recognize it). "A thread that will not come back" always uses `Join(with an upper bound)` + afterwards handing it the thing it is waiting on, so that
one thread that never comes back does not hang the whole suite.

### 4.12 `TimeUnitTest.java` (17 → migrated 16)

Eight tenths of `TimeUnitTest` is that conversion table, and the questions all live on the table: when there is not a whole unit, the remainder is dropped **toward zero** (1500
nanoseconds is one microsecond, and -1500 is minus one, not minus two), and what will not fit stops at the two ends of Long — every caller that
converts a timeout into another unit is betting on this one. The first batch in this directory (`78e52216`) had already written 8 cases
(the name, one that is not one of the seven is refused, saturation at both ends, a non-positive time does not sleep, a wait without the lock is refused). The 2 cases this round fills in
are the two blocks that remained: **the whole table** and **the three in which an interrupt ends the wait**.

- `EveryCountComesOutAsWhatAJDKAnswered`: 637 numbers, seven units out, seven units in × 13
  counts (including 0, ±1, ±59, ±60, ±999, ±1000, ±88887), printed by the JDK on this machine itself
  (`/home/xilong/hd8t/tmp/jprobe/St12.java`), **not computed here**. Every line is asked twice:
  `Convert` (from one unit to another) and `ToNanos`/`ToMicros`/…/`ToDays` (into the set that belongs to some one unit)
  — in Java these are two ways of asking the same question.
- `AnInterruptEndsSleepingAndJoiningAndWaiting`: `Sleep`/`TimedJoin`/`TimedWait`
  arriving already interrupted are ended by the interrupt on the spot (on the JDK all three answer `InterruptedException` within 0 milliseconds),
  the interrupt is gone once it has been answered, and a later call of the same length still waits the full time.

**This batch fixed nothing**: `CTimeUnit` matches the JDK value by value, not one of the 637 numbers off, and the shape of the three interrupts
is the same too. It is written here because "looked, and nothing was found" is also a conclusion, so a later person does not look it up again. The mutation comparison
(the wrong behavior put back and `libcore` rebuilt) shows these assertions bite: changing truncation toward zero into rounding away from zero → 3 cases red (including that
table); making a wait no longer ended by an interrupt → the interrupt case red (measured, it waited the full 11001 ms); removing the sentence "a time that is not positive does not sleep"
→ the non-positive-time case red.

`testSerialization` is not applicable, and it is not skipped in silence: COMO has no such thing as serializing an object into bytes, and
here it is "one object per unit", unlike Java's seven constants. It is written into a comment in the test file.

**One pitfall that was stepped on**: to wait on an object's monitor, a **`SyncObject` standing alone on the stack** cannot be used
as that object — really going to wait after `AutoLock` crashes (`free(): invalid pointer`, unrelated to the interrupt;
it crashes without an interrupt too). A object of this library itself has to be used (here `CTimeUnit`), `SyncObject::From(obj)`
takes out its `SyncObject`, and then `Lock`/`Unlock`. The existing "a wait that does not hold the lock is refused" also asks
`CTimeUnit` as the object; it does not crash because it is refused before it has waited.

### 4.13 `PhaserTest.java` (38 → migrated 37, the 1 about phase-number wraparound is not done)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/Ph38.java` → `ph38.txt`, **196 lines** of spec
(the JDK on the same machine; that Android `java/util/concurrent/Phaser.java` has not a single
`Android-changed` mark, so the JDK can stand in for it). One line of spec is "calls one after
another", and what each call answers is recorded; `test/libcore/como/util/concurrent/phaser/main.cpp`'s
`PhaserTest.WhatAJDKAnswersToCallAfterCall` asks this COMO side with the same wording.
Covered:

- What is asked at the moment it is made (`testConstructorDefaultValues` / `testConstructorNegativeParties`
  / `testConstructorNegativeParties2` / `testConstructorPartiesExceedsLimit` /
  `testConstructor3` / `testConstructor5`): including `-1`, `65536` (both
  `IllegalArgumentException`) and `65535`, the one upper bound that can be constructed.
- Counting in (`testRegister1`…`testRegister4` / `testRegisterEmptySubPhaser` /
  `testBulkRegister1`…`testBulkRegister6`): including "how a count of one is counted toward
  the parent when an empty child phaser counts one in" (Java is 2: child 1, parent 1) and refusal at the upper bound.
- Arriving, and arriving and then leaving (`testArrive1`…`testArrive5` / `testArriveAndDeregister` /
  `testArriveAndDeregister1`…`testArriveAndDeregister6` / `testPhaseIncrement1`):
  including the two refusals "nobody is in it" and "everyone is already in it" (`IllegalStateException`),
  the last one to leave ends it (`getPhase` is negative from then on), and what is asked after it has ended.
- Waiting one round (`testAwaitAdvance1` / `testAwaitAdvance2` / `testAwaitAdvance4` /
  `testAwaitAdvance5` / `testAwaitAdvance6`): asking the current round answers at once,
  and asking a negative number answers that number back as it is.
- Arriving and then waiting (`testArriveAndAwaitAdvance1` / `testArriveAndAwaitAdvance3`):
  the case `WhatEachOfThemIsAnsweredWhenTheyComeOneAfterAnother` runs once each for 1/2/3/4 threads
  — **what Java answers is the phase number of the round that was starting, no matter who finished the previous round**
  (the javadoc says "the arrival phase number", which is not the same thing as what it does),
  and only `arrive()` answers the round it arrived in. This is the place in this half of the class that is easiest to write backwards.
- A family (the family of `testAwaitAdvanceTieredPhaser`): parent / child / grandchild, three levels;
  a child finishing its round only subtracts one from what the parent is owed, and a round counts only when the whole family moves together; leaving the last one
  subtracts all the way to the root; calling "end" from the bottom ends the whole family together.

**On 2026-10-24, 5 of those 6 were filled in** (the wraparound of `testPhaseIncrement1` is still outside: it would really have to
run 2.1 billion rounds, and that is not done). The new case
`AnInterruptThatIsStandingIsAskedAboutOnlyWhenItWouldHaveWaited` asks three things at once:

| What is asked | Reference values (`/home/xilong/hd8t/tmp/jprobe/Phaser66.java`, `P67.java`, `P67b.java`) |
|---|---|
| The interrupt is already standing, and the round to wait for is exactly the current round: both kinds of "wait that can be interrupted" (timed and untimed) | answers `InterruptedException`, the flag is used up by this answer, and neither the phase nor the count moves (the "interrupt first, then call" half of `testAwaitAdvanceInterruptibly_interruptible`) |
| The interrupt is already standing, and what is asked is a wait that **cannot be interrupted** (`awaitAdvance` / `arriveAndAwaitAdvance`) | it waits on as usual, answers the round that was starting, and **the interrupt flag is still standing** (`testAwaitAdvanceAfterInterrupt` / `BeforeInterrupt`, `testArriveAndAwaitAdvanceAfterInterrupt` / `BeforeInterrupt`) |
| The round that was asked has already passed / this family has already ended | **the interrupt is not asked**, the current phase is answered at once (after it has ended, the answer is `Integer.MIN_VALUE`), and the flag is still standing |
| The time is 0 or negative, and the interrupt is already standing | answers `InterruptedException` and **not** `TimeoutException` — this cell was wrong before the change, see §6.33 |

The order of "interrupt first" and "the time is not positive" at the timed entry (`awaitAdvanceInterruptibly(phase, time, unit)`)
inside `testAwaitAdvanceInterruptibly_interruptible` is the defect this batch caught.

**No defect caught**: 196 lines the same, line by line. 7 mutation groups, all turned red
(`/home/xilong/hd8t/tmp/mut38.py`; each group runs `make -j16 libcore` and then runs these two cases alone):
not refusing "there is no round that can be arrived at"; after it has ended, answering the number of the round it used to be in; not counting toward the parent when counting in;
the child not coming again with the whole family; arriving and then waiting answering the round it arrived in; "end" ending only itself and not the whole family;
not taking the last child away from the parent when that child leaves.

### 4.14 `SemaphoreTest.java` (88 → migrated 40, not applicable 20)

**All 40 distinct are accounted for (2026-10-24)**: 23 named in the body + 17 variants, and **all 17 variants now have a corresponding case**:

| Case (`testSemaphore`) | Variants covered |
|---|---|
| the existing lines 86–88 | `testConstructorDefaultsToNonFair` |
| `AnInterruptEndsEveryKindOfWaitThatMayBeEnded` (one thread for each of 4 ways of taking) | `testInterruptible_acquire`, `_acquireN`, `_tryAcquireTimed`, `_tryAcquireTimedN` |
| `AnInterruptDoesNotEndTheWaitThatMayNotBeEnded` (2 kinds) | `testUninterruptible_acquireUninterruptibly`, `_N` |
| `WhatIsTakenIsNotThereForTheNextTaking` (same-thread matrix) | `testReleaseAcquireSameThread_acquireN`, `_acquireUninterruptiblyN`, `_tryAcquire`, `_tryAcquireN`, `_tryAcquireTimed`, `_tryAcquireTimedN` |
| `WhatOneThreadHandsBackIsTakenByEveryKindOfWaiter` (4 kinds of waiter) | `testReleaseAcquireDifferentThreads_acquireN`, `_acquireUninterruptiblyN`, `_tryAcquireTimed`, `_tryAcquireTimedN` |

(`testSerialization` is still among those 23 "named" ones, and is not applicable; the reference table covers only the four questions `availablePermits` / `isFair` /
`hasQueuedThreads` / `getQueueLength`, and has nothing to do with the ways of taking above.)



Reference oracle `/home/xilong/hd8t/tmp/jprobe/Sem38.java` → `sem38.txt`, **95 lines**
(`reducePermits` is protected in Java, and the probe made a subclass the way jsr166 itself does):
of them, **89 lines** go into the table, 5 lines are the lines where Java throws `Error` (overflow at both ends; this library has no
Error kind of answer, so a separate case was written, see §6.4), and 1 line is one that has to wait (`acquire` asks for more than there are),
which a single thread cannot ask.
`SemaphoreTest.WhatAJDKAnswersToCallAfterCall` asks this COMO side with the same wording.
Covered: `testConstructor*` / `testTryAcquireInSameThread*` /
`testTryAcquireNInSameThread*` / `testTryAcquire_timeout*` /
`testTryAcquireN_timeout*` / `testReleaseAcquireSameThread*` /
`testDrainPermits*` / `testReleaseIAE*` / `testReducePermitsIAE*` /
`testReducePermits*`: how many permits are in hand, taking and handing back, leaving without asking (including giving 0 milliseconds and giving a negative),
draining empty in one go, refusal at each of the two ends, and what is different about the fair one on these matters (under a single thread it answers the same as the non-fair one,
because nobody is queued ahead).

20 not applicable:

- 5 `testUninterruptible*`, and 8 `testReleaseAcquireSameThread_acquireUninterruptibly*`
  and `testReleaseAcquireDifferentThreads_acquireUninterruptibly*` —
  `ISemaphore` has no `AcquireUninterruptibly` (Java does). This library's `Acquire` itself is
  the one that is not broken by an interrupt.
- 2 `testGetQueuedThreads*` — Java's `getQueuedThreads` is protected (jsr166
  asks it through a subclass), and `ISemaphore` here has no such method.
- 2 `testSerialization*` — no serialization.
- 2 `testToString*` — `ISemaphore` has no `ToString`.
- 1 `testFairLocksFifo` — the existing case `LetInInTheOrderTheyAskedFor` holds
  "let in in the order they asked", which is the same thing this jsr166 one asks.

**On 2026-10-24 the 28 multithreaded scenarios were filled in.** Those 28 are

- 5 questions of `testInterruptible_*` × fair/non-fair (10);
- 7 questions of `testReleaseAcquireDifferentThreads_*` × fair/non-fair (14);
- `testHasQueuedThreads` and `testGetQueueLength` × fair/non-fair (4).

The way it was done was not to add cases, but to widen each of three existing cases so that **the fair one is also asked**, and to fill out their shape:

| Case | What it asks now |
|---|---|
| `AnInterruptEndsEveryKindOfWaitThatMayBeEnded` | four interruptible ways of taking × fair/non-fair, the interrupt happening **while waiting**: answers IE, nothing was taken, the permit count does not move |
| `AnInterruptThatIsStandingEndsItBeforeItBegins` (new) | the same five ways of taking (including `tryAcquire(0 ms)`) × fair/non-fair, the interrupt **already standing**: answers IE, nothing was taken; the uninterruptible one still takes one as usual. This one caught a defect, see §6.32 |
| `WhatOneThreadHandsBackIsTakenByEveryKindOfWaiter` | four kinds of waiter woken at once × fair/non-fair, five permits taken exactly to empty |
| `AThreadThatWaitsForAPermitIsCounted` | once fair and once non-fair, and **two waiters**: 0 when nobody is waiting, 1 when one comes, 2 when two come; an interrupt takes one away → 1 (`HasQueuedThreads` still answers true); handing one back → 0 |

`testGetQueuedThreads*` is still 2 not applicable (`ISemaphore` has no such method).

5 mutation groups, **4 red, 1 equivalent**: removing the newly added lower-bound check → red; removing the
upper-bound check at the `Release` end → red; changing `CanTake`'s `mPermits < permits` to `<=` → red (the lines that ask for 0
used to be able to answer); `DrainPermits` not clearing to zero → red. The equivalent group is changing the fair
`mServing == ticket` to always answer true: under this ticket scheme, "queued ahead" happens only
when there is no permit to take, and the moment a permit is handed back the one at the front takes it, so there is no stable state that is
"a permit is in motion, and at the same time someone is still queued ahead waiting" — a single thread cannot ask it, and writing it would mean writing a case that depends on timing,
which is better not written.

### 4.15 `CyclicBarrierTest.java` (18 → migrated 15, not applicable 3)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/CB39.java` → `cb39.txt`, **36 lines**;
`CyclicBarrierTest.WhatAJDKAnswersToCallAfterCall` asks this COMO side with the same wording,
**35 lines** go into the table, and 1 line is written separately (see the difference below). **One thread asks everything
in a line**, so no line is waiting for anyone else — a barrier of two parties (three parties) is never waited through, and every line can be
answered. Covered: `testConstructor1`, `testGetParties`, `testSingleParty`,
`testTwoParties`, `testAwait3_TimeoutException`,
`testAwait4_Timeout_BrokenBarrier`, `testAwait5_Timeout_BrokenBarrier`,
`testReset_BrokenBarrier`, `testReset_NoBrokenBarrier`, `testReset_Leakage`,
`testResetWithoutBreakage`, `testResetAfterInterrupt`,
`testResetAfterTimeout`, and the two `testAwait1_Interrupted_BrokenBarrier` and
`testAwait2_Interrupted_BrokenBarrier` (those two about interrupts are asked through `AwaitInterruptibly`,
the reason is at the end of this section).

3 not applicable: `testConstructor2`, `testBarrierAction`,
`testResetAfterCommandException` — all need that Java thing "handed in, run once per round",
which `ICyclicBarrier` cannot ask (the CDL states why it is not there).

**Three defects fixed** (§6.5). **All 10 mutation groups turned red**
(`/home/xilong/hd8t/tmp/mut39.py`; each group runs `make -j16 libcore` and then runs this binary;
the symptom of one group is "does not finish", because what it constructs is exactly that wait with no end): a time that is less than none
was waited on, breaking a round did not send the count back to the start, answering the interrupt before answering whether it is broken, asking "how many are waiting"
answered as "how many have not come", it can be constructed even when nobody is to come, the order of arrival gives one extra, the next round does not count from the start,
"repaired as good as new" does not start another round, asking whether it is broken always answers not broken, the last to arrive notifies nobody.

**One that is not a defect, recorded as a difference**: `ICyclicBarrier::Await`, as the CDL writes it, "while waiting,
does not let anything else take it away — the interrupt is remembered, and it keeps waiting", whereas Java's `await` throws
InterruptedException (reference value `n:1;i;a;ic` → `-,-,!InterruptedException,false`).
The counterpart of that Java `await` here is `AwaitInterruptibly`, stated on the CDL. So that line
does not go into the table, and is written alone as the case `WhatAnInterruptIsAskedOfAWaitThatCannotBeEnded`: another thread
is waiting on a two-party barrier, and it is interrupted — it does not come back, the barrier is not broken, and the interrupt is still on it; then this side
goes to the barrier itself, and only then do the two leave together.

### 4.16 `CountDownLatchTest.java` and `ExchangerTest.java` (9 → 9, 6 → 6)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/CD40.java` → `cd40.txt`, **33 lines**;
`CountDownLatchTest.WhatAJDKAnswersToCallAfterCall` asks this side with the same wording, **31 lines**
go into the table (2 lines written separately: Java's `await` can be broken by an interrupt, and the counterpart here is
`AwaitInterruptibly`, stated on the CDL — the same difference as the one at the end of §4.15). One thread asks
everything in a line, so a latch that is still holding something is asked only "with a time". Covered:
`testConstructor`, `testCountDown`, `testAwait`, `testAwait_Timeout`,
`testAwait_Interrupt`. `CExchanger` has only 6 jsr166 methods, and of the existing 7 cases **two about interrupts had been missed**
(`testExchange_InterruptedException` / `testTimedExchange_InterruptedException`,
filled in on 2026-10-24, see the note at the end); the rest
this round only filled in the question about a negative time.

**These two are the same family of defect as `CCyclicBarrier`** (§6.5 / §6.6): their CDL all write
"a time that is not positive is not an error and does not wait: ask once on the spot", but the implementation treats "ask once" only when `0 == nanos`,
so **a time that is less than none falls into the "wait forever" branch**. The three classes were changed together, and the fix is the same — split
"a time was given" and "how long to wait" into two parameters.

### 4.17 `ReentrantLockTest.java` (130 → migrated 34, not applicable 22)

**48 distinct recomputed (2026-10-24; the old note "34 covered + 22 not applicable = 56" does not hold)**:

- **35 named and discussed in the body**;
- **7 not applicable**: `testGetWaitingThreads` and its three exception variants `IAE` / `IMSE` / `NPE` (`ILock`
  on this side has no `GetWaitingThreads`, only `GetWaitQueueLength`), and `testAwaitUntil_Timeout`,
  `testInterruptible_awaitUntil`, `testSignalAll_awaitUntil` (`ICondition` has no `AwaitUntil`);
- **3 filled in on 2026-10-24** (one case, `HandingBackWakesEveryKindOfWaiterOnThatCondition`):
  `testSignalAll_await`, `testSignalAll_awaitNanos`, `testSignalAll_awaitTimed` — one thread for each of the three kinds of waiter
  (no time limit / `AwaitNanos` / timed `Await`); after `SignalAll` all of them return, the timed one's
  `signalled` is true, and `GetWaitQueueLength` asked inside the lock gets 0;
- **3 filled in on 2026-10-24** (`TheLengthOfAWaitQueueIsRefusedTheWayJavaRefusesIt`):
  `testGetWaitQueueLengthNPE` (passing null → NPE), `...IAE` (a Condition of someone else's lock → IAE),
  `...IMSE` (a Condition of one's own lock, but the lock is not held → IMSE) — the order of the three refusals matches Java
  (NPE before IAE, IAE before IMSE), and while the lock is held the answer is 0.


Reference oracle `/home/xilong/hd8t/tmp/jprobe/RL41.java` → `rl41.txt`, **67 lines**;
`ReentrantLockTest.WhatJavaAnswersToEachOfTheseQuestions` asks this side with the same wording,
**61 lines** go into the table. The 6 lines dropped: 2 are the `awaitUninterruptibly` kind of question, "wait until someone
calls it" (one thread cannot ask it through, so it is asked by the multithreaded case below), and 4 are
those where `awaitNanos` hands back "how many nanoseconds remain" (a number that differs from run to run, so it cannot be written into the table; the existing
case `WaitingForAStretchOfTimeRunsOut` asks the other side of the same thing — when the time is up it is a
number not greater than zero).

One thread asks everything in a line, so **anything that has to wait for another thread did not go into the table**, and three cases were written separately:

- `WhetherAThreadIsWaitingIsAnsweredOfThatThread` — `hasQueuedThread` (Java has it and
  this side did not; this round it was added to `ILock`, see §6.7): one thread is waiting to take the lock, asking it answers true, asking
  oneself who holds the lock answers false, and asking "nothing at all" answers `NullPointerException`;
- `AnInterruptWakesTheThreadThatWaits` — the one that is waiting is interrupted, `await` answers
  `InterruptedException`, and **the lock is taken back the number of times it was held before the wait** (held twice, still twice on waking);
- `AWaitThatMayNotBeInterruptedGoesOnUntilItIsSignalled` — `awaitUninterruptibly`
  ignores the interrupt, and only `signal` can wake it.

One case was added, `WhatIsAskedAboutAConditionOfAnotherLockIsRefused`, holding the three families of refusal of `hasWaiters`
and `getWaitQueueLength`: `NullPointerException` (nothing at all),
`IllegalArgumentException` (a condition of another lock), `IllegalMonitorStateException`
(this lock is not held) — the order follows Java: look at the condition first, then at who holds the lock.

The 34 "methods migrated" are counted like this: by method-name family after deduplication (`testLock` and
`testLock_fair` count as one), covering `testConstructor`, `testLock`, `testGetHoldCount`,
`testTryLock`, `testTryLockWhenLocked`, `testTryLock_Timeout`,
`testTryLock_Interruptible`, `testLockInterruptibly`, `testUnlock_IMSE`,
`testIsLocked`, `testHasQueuedThreads`, `testHasQueuedThread`,
`testHasQueuedThreadNPE`, `testGetQueueLength`, `testHasWaiters`,
`testHasWaitersNPE`, `testHasWaitersIAE`, `testHasWaitersIMSE`,
`testGetWaitQueueLength` and its three families `NPE`/`IAE`/`IMSE`, `testAwait`,
`testAwait_IMSE`, `testAwaitLockCount`, `testAwait_Timeout`,
`testAwaitNanos_Timeout`, `testAwaitUninterruptibly`, `testSignalAll`,
`testSignal_IMSE`, `testInterruptible_await`, `testInterruptible_awaitNanos`,
`testInterruptible_awaitTimed`, `testNewCondition`, `testGetQueuedThreads`,
`testSignalWakesFifo` (the last two are only partly held by existing cases).

**22 not migrated** (the reason is recorded at the end of this §4.17, and they are not defects):
`getWaitingThreads` and its three families `IAE`/`IMSE`/`NPE` (Java hands the people waiting back as a
`Collection`, and `ILock` has no such question), `testSerialization` (no serialization),
`testToString` (Java's `toString` writes `[Unlocked]`, and this side's `Object::ToString`
is a different thing), and the three related to `awaitUntil` (`ICondition` has no one that waits until a moment
by `Date`).

### 4.18 `ReentrantReadWriteLockTest.java` (197 → migrated 47, not applicable 19)

**71 distinct classified (2026-10-24; the old note "47 covered + 19 not applicable = 66" has both numbers wrong)**:
**37 named and discussed in the body**, and the other **34** can be split into eight groups by name, none of which had a case written:

| Group | Count | What is in the group | Verdict |
|---|---:|---|---|
| Waiting on the write lock's Condition | 9 | `testAwaitLockCount`, `testAwait_Timeout`, `testAwait_IMSE`, `testAwaitUntil_Timeout`, `testInterruptible_awaitNanos`/`_awaitTimed`/`_awaitUntil`, `testSignalAll_awaitTimed`/`_awaitUntil` | **can be aligned** (this side has the Condition the write lock makes) |
| the `GetWaitingThreads` family | 4 | `testGetWaitingThreads` and its `IAE`/`IMSE`/`NPE` | **not applicable** (`ILock` has no `GetWaitingThreads`, only `GetWaitQueueLength`) |
| the three refusals of `GetWaitQueueLength` | 3 | `...IAE`/`IMSE`/`NPE` | **can be aligned** (the read-read lock side already has a case of the same shape) |
| the three refusals of `HasWaiters` | 3 | `...IAE`/`IMSE`/`NPE` | **can be aligned** |
| the read lock under the write lock | 7 | `testReadAfterWriteLock`, `testReadHoldingWriteLock2`/`3`, `testReadLockInterruptibly_Interruptible`, `testReadTryLockWhenLocked`, `testReadTryLock_Interruptible`, `testReadLockToString` | **can be aligned** (the last one needs `ToString`, see the next row) |
| the write side of `TryLock` | 5 | `testWriteTryLockWhenLocked`, `...WhenReadLocked`, `..._Interruptible`, `..._Timeout`, `testWriteLockInterruptibly_Interruptible` | **can be aligned** |
| `ToString` | 2 | `testToString`, `testWriteLockToString` | **not applicable** (the lock on this side has no method that turns the object into a string) |
| null pointer | 1 | `testHasQueuedThreadNPE` | **can be aligned** |

That is: 37 named + **6 not applicable** (four `GetWaitingThreads` + two `ToString`) + **28 that can be aligned**.

**9 of these 28 filled in on 2026-10-24** (two cases):

| Case (`testReadWriteLock`) | Covers |
|---|---|
| `AThreadHoldingTheWriteLockMayAlsoTakeItForReading` | `testReadAfterWriteLock`, `testReadHoldingWriteLock2`, `testReadHoldingWriteLock3` (taking the read while holding the write: read count +1, this thread's read hold +1, still holding the read after letting the write go) |
| `WhatCannotBeTakenWhileSomebodyElseHoldsItForWriting` | `testWriteTryLockWhenLocked`, `testWriteTryLock_Timeout`, `testWriteLockInterruptibly_Interruptible`, `testReadTryLockWhenLocked`, `testReadTryLock_Interruptible`, `testReadLockInterruptibly_Interruptible` (while someone else is writing: a one-shot question answers false, a timed wait answers false after waiting the full time, an interruptible wait that is interrupted answers IE and nothing was taken) |

**Checking the interface again, another 8 fall under "not applicable"**: `IReadWriteLock` **does not have** `GetWaitingThreads`,
`HasWaiters`, `GetWaitQueueLength`, or `HasQueuedThread` (Java's `ReentrantReadWriteLock` does,
and the interface on this side does not), so the three refusals of `GetWaitQueueLength`, the three refusals of `HasWaiters`, and `HasQueuedThreadNPE`,
**7** in all, are not applicable; plus `testReadLockToString` (the `ToString` one is already not applicable, and this one is the same).

**One more case filled in (the write lock's Condition)**: `TheWriteLockRefusesToWaitAndHandsBackProperly` — `Await()` answers IMSE when the write lock is not held; a timed `Await` while the lock is held answers "not signalled" after waiting the full time; `SignalAll` can wake a timed waiter and have it answer "signalled". Covers `testAwait_IMSE`, `testAwait_Timeout`, `testSignalAll_awaitTimed`, **3**; the 3 of `AwaitUntil` (`testAwaitUntil_Timeout`, `testInterruptible_awaitUntil`, `testSignalAll_awaitUntil`) are reclassified **not applicable** because `ICondition` has no `AwaitUntil`.
**One more case filled in (refusal and interrupt on the write side)**: `WhatTheWriteSideRefusesAndWhatAnInterruptEnds` — `TryLock(write)` answers false while the read lock is held; a `TryLock(5s)` waiting for the write lock that is interrupted answers IE and nothing was taken; waiters of `AwaitNanos(5s)` and `Await(5s)` that are interrupted also answer IE (the condition is that **they take the lock themselves first** and then wait, otherwise the answer is IMSE — the first version missed this step, and both kinds got IMSE rather than IE). Covers `testWriteTryLockWhenReadLocked`, `testWriteTryLock_Interruptible`, `testInterruptible_awaitNanos`, `testInterruptible_awaitTimed`, **4**.

**The last one (`testAwaitLockCount`) was filled in too**: `WhatIsHeldIsLetGoOfWhollyWhileWaitingAndComesBackAsItWas` — one thread takes the write lock twice (hold count 1, then 2), and during `Await()` **someone else sees this lock as "not being written"**, the hold count is still 2 after waking, and it goes back to 0 after two `Unlock`s.

So the final accounting of the 71 is: **54 aligned + 17 not applicable**, and every one has a source.


Reference oracle `/home/xilong/hd8t/tmp/jprobe/RR42.java` → `rr42.txt`, **75 lines**,
`ReentrantReadWriteLockTest.WhatJavaAnswersToEachOfTheseQuestions` asks this side with the same wording,
and **all 75 lines** go into the table — not one line dropped: anything that has to wait for another thread was not written into the probe (the kind `r:l;w:l`,
"holding the read lock and going for the write lock", waits forever, and Java is the same), so the question "how many people are waiting" means something only when another thread comes to wait for it,
and a separate case asks it.

Three viewpoints, one for one with the three things on the Java side: `p:` asks the pair itself, `r:` asks the one taken for reading,
`w:` asks the one taken for writing; `x:` makes another pair, used to ask what "a condition of another pair" should answer.

**On the Java side the four questions are placed on the pair, not on the two locks**: `ReentrantReadWriteLock.ReadLock` has no
`isLocked` / `getHoldCount` / `hasWaiters` / `getWaitQueueLength` / `hasQueuedThread`,
and `WriteLock` does not have the last three either — they are methods of `ReentrantReadWriteLock` itself. So in the table
`w:il` / `w:hw` / `w:wq` / `w:hqt` are answered, on the Java side, by **the pair** (the same thing being asked, not
another thing). The read lock does not even have these, so it does not go into the table, and the multithreaded case below asks them of the pair instead.

What one thread cannot finish asking is written as three cases:

- `WhetherAThreadIsWaitingIsAnsweredOfThatThread` — one thread is waiting to take the write lock, asking it answers true,
  asking oneself who holds the lock answers false, and asking "nothing at all" answers `NullPointerException`;
- `AFairOneIsHandedOverInTheOrderItWasAskedFor` — the fair pair hands the write lock over in the order it was asked for
  (this is exactly why it is "fair");
- `WhatTheLockThatIsReadWithSaysOfItself` — what the read lock says about itself (`IsLocked`,
  `GetHoldCount`, and both questions always `IllegalArgumentException` because it cannot make a condition) asked against the same thing the pair says:
  **this one has no Java reference values to follow** (Java's `ReadLock` simply does not have these questions),
  and what it holds is "the two locks and the pair must say the same thing".

The 47 "methods migrated" are counted like this: by method-name family after deduplication (`testLock` and `testLock_fair`
count as one), covering `testConstructor`, `testLock`, `testTryLockWhenReadLocked`,
`testWriteTryLock` and its `_Timeout` / `_Interruptible`, `testReadTryLock_Timeout` /
`_Interruptible` / `WhenLocked`, `testWriteLockInterruptibly` and its `_Interruptible`,
`testReadLockInterruptibly` and its `_Interruptible`, `testWriteUnlock_IMSE`,
`testReadUnlock_IMSE`, `testGetHoldCount`, `testGetReadHoldCount`,
`testGetWriteHoldCount`, `testGetQueueLength`, `testHasQueuedThreads`,
`testHasQueuedThread` and its `NPE`, `testHasWaiters` and its three families `NPE`/`IAE`/`IMSE`,
`testGetWaitQueueLength` and its three families `NPE`/`IAE`/`IMSE`, `testAwait` and its `_IMSE` /
`LockCount` / `_Timeout`, `testAwaitNanos_Timeout`, `testInterruptible_await` /
`_awaitNanos` / `_awaitTimed`, `testSignalAll`, `testSignal_IMSE`,
`testSignalAll_IMSE`, `testReadHoldingWriteLock` (allowed to move up),
`testWriteAfterReadLock` and `testWriteAfterMultipleReadLocks` (not allowed to move up),
`testMultipleReadLocks`, `testReaderWriterReaderFairFifo`.

**19 not migrated** (not defects): `getWaitingThreads` and its three families `IAE`/`IMSE`/`NPE` (Java
hands the people waiting back as a `Collection`, and `ILock` has no such question), `testSerialization`,
three `toString` (Java's `toString` writes how many times the read lock and the write lock have each been taken, and this side's
`Object::ToString` is a different thing), three `awaitUntil` (`ICondition` has no one that waits until a moment
by `Date`), `testGetQueuedThreads` (a `Collection` again),
`testSignalAll_awaitNanos`, `testSignalWakesFifo`, `testReadTryLockBarging`,
`testWriteHoldingWriteLock4`, `testAwaitUninterruptibly`.

### 4.19 `StampedLockTest.java` (42 → migrated 40, not applicable 2)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/SL43.java` → `sl43.txt`, **81 lines**,
`StampedLockTest.WhatJavaAnswersToEachOfTheseQuestions` asks this side with the same wording,
and **all 81 lines** go into the table — not one line dropped: anything that has to wait for another thread was not written into the probe (taking it and then going for it again
waits forever, and Java is the same; this kind has only two ways: ask with a time, or interrupt oneself first and then ask).

**A stamp is a number that differs from run to run, so the table writes none of them**: written as `0` (nothing was taken,
failure is that long) or `-` (something was taken). "Which kind it actually is" is said by the sentences asked next (`iw` should answer true after it was taken),
and not by the stamp itself. It lives in three positions, and the next question uses it by number: `wl:1` stores it in slot 1,
`uw:1` takes the one in slot 1 and lets it go, `cw:1` takes the one in slot 1, changes the way it is held, and puts what comes back into slot 1.

Three viewpoints: `n` makes one; a question with no prefix asks the lock itself; `rlv:` / `wrv:` ask the pair it hands out
(the two that exist only after `rw`).

**Two facts about Java are worth recording on their own** (they are the opposite of that pair of locks in §4.18, so do not take this kind of test for granted):
**StampedLock allows moving up** — holding the read lock and calling `tryConvertToWriteLock`, as long as it is the only
reader at that moment, changes it into the write lock (`n;rl:1;cw:1;iw` → `-,-,-,true`); `ReentrantReadWriteLock` never
allows it. **An optimistic read cares only about the write-lock bit** — after an optimistic stamp is taken, someone else taking the **read** lock still leaves it valid
(`n;to:1;rl:2;v:1` → true); someone else taking the **write** lock (even if it has already been let go) makes it no longer valid
(`n;to:1;wl:2;v:1;uw:2;v:1` → false, false).

**`IsLocked` on the two views has no corresponding question on the Java side** (`StampedLock`'s views simply have no
`isLocked`); the table takes the lock's own `IsReadLocked` / `IsWriteLocked` as the answer to the same question.

What one thread cannot finish asking is written as two cases:

- `WhetherAThreadIsWaitingIsAskedOfTheTwoLocksItHandsOut` — one thread is waiting to take the one for writing in that pair,
  asking it answers true (**both answer true; they are the pair of the same lock**), asking oneself who holds it answers false,
  and asking "nothing at all" answers `NullPointerException`;
- `WhatTheTwoLocksItHandsOutSayOfWaitingAndOfHowMuchIsHeld` — when I take it twice and another thread
  is also holding it, "how many times this thread holds it" is still 2 and "how many times in all" is 3; both views always answer
  `IllegalArgumentException` (this lock cannot make even one condition, so **any** condition is not its).
  These two questions, and `IsHeldByCurrentThread`, have **not one counterpart** on Java's `StampedLock`; what they
  hold is "the two views and the lock itself must say the same thing".

**2 not migrated**: `testSerialization`, `testToString` (Java's `toString` writes the text of the lock's state at that moment,
and this side's `Object::ToString` is a different thing).

### 4.20 `LinkedBlockingDequeTest.java` (99 → migrated 74, not applicable 25)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/LBD44.java` → `lbd44.txt`, **81 lines**,
`LinkedBlockingDequeTest.WhatJavaAnswersToEachOfTheseQuestions` asks this side with the same wording,
and **all 81 lines** go into the table — not one line dropped. Anything that has to wait was not written into the probe: a question that waits for room is asked only when
**there is room**, asked with a time, or asked after interrupting oneself first; a question that waits for something is the same.

**Two places the probe itself wrote wrong, which at a glance look like the implementation being wrong** (both wasted a round): in `n;t;tf;tl` an empty deque going to `take`
waits forever (changed to put two in first and then ask); in `n;i;tf;ic;tl;ic` **`InterruptedException` clears the interrupt
flag**, so the second `take` in the same spec waits forever again (each spec asks only once).

**Elements are written as numbers, and `z` is "nothing at all"** — this deque accepts not one null, so it deserves a letter.
What comes out: a number is the thing, `~` is "none", `-` is "asked, and nothing is answered", `!name` is refused.

**Three facts about Java are worth recording on their own** (none of them can be written correctly by taking them for granted): (1) **`remove(null)` answers false and
not NPE**, and only the ones that put inward refuse null (`contains(null)` also answers false); (2) **`add` adds at
the tail** (the rule of `Queue.add`), answers `IllegalStateException` when full, while `offer` answers false;
(3) **the unbounded one's `remainingCapacity` answers 2147483647**, not "capacity minus what is held".

What only two threads can ask is written as two cases (the expected values of those two Java ones are not something that can be typed into the table; what is held is the contract):

- `AWalkOverItWhileOthersPutInAndTakeOutIsNotBroken` — two threads put and take at the two ends, and the main thread
  walks once over and over: the walk never fails (Java states that its iterator is **weakly consistent**, and never answers `ConcurrentModificationException`
  because someone else changed it), and every one the walk reaches is one of those that were put in;
- `WhatIsAskedOfOneWhileAThreadWaitsForRoom` — while one thread is waiting for room, asking the count, asking how much room
  is left, asking whether something is in it, asking the head and the tail, asking the whole chain, and putting with a time, **not one of them is blocked by it**, and the timed one answers
  false (it does not cut in front of the one that has waited longer); once room is made, the one that was waiting gets it at once.

**25 not migrated**: four `addAll*` (this side has no counterpart of `ICollection::AddAll`), `clear`,
`containsAll`/`removeAll`/`retainAll` (same), the two iterators' `remove` (the walk on this side is
a snapshot of "that glance at the time", and taking something off it has no point), `drainToWithActivePut`, `emptyFull`,
two `*InExecutor` (they need an `Executor`), `putFirstNull`/`putLastNull`, `serialization`,
two `toArray(T[])` (`ICollection` has no "fill into this array I give you"), `toString`,
`timedOfferFirst`/`timedOfferLast`, two "a timed poll meeting an offer at the other end",
`blockingPutFirst`.

### 4.21 `DelayQueueTest.java` (45 → migrated 33, not applicable 12)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/DQ45.java` → `dq45.txt`, **62 lines**,
`CDelayQueueTest.WhatJavaAnswersToEachOfTheseQuestions` asks this side with the same wording,
and **all 62 lines** go into the table — not one line dropped. Anything that has to wait was not written into the probe: a question that waits for something to come due is asked only when
**it has already come due**, asked with a time, or asked after interrupting oneself first.

**One difficulty of this table itself**: what is put in has to be asked back by the queue, "when does it come due" and "is it the same as another",
so each side wrote a small class, **judging equality by the number it carries, and ordering only by the moment it comes due**. Because of that the table has
one rule: **two things never come due at the same moment** — nobody can say that order.

**The operation code for "put in" carries two numbers** (`o:3:50` = the number 3, coming due in 50 milliseconds), so taking the argument cannot always
take "after the last colon", and the length of the tag cannot be written fixed (`o:` is two letters, `pu:` is three) — **the first
false failure of this batch came from exactly this: everything put in, across the whole table, became the number 0**.

**Three facts about Java are worth recording on their own** (none of them can be written correctly by taking them for granted): (1) **what `peek()` answers is "the next one to come due",
whether or not it has come due** — only `poll()` answers what has already come due; (2) **`size()`, `toArray()`, and `iterator()`
all count what has not come due, while `drainTo` draws only what has already come due**; (3) **`poll()` pays no attention to the interrupt at all**, while `take()`
and `poll(time)` are "ask about the interrupt on the way in" — even when the queue clearly has something that has already come due, they still answer
`InterruptedException` (those two places in Java are `lock.lockInterruptibly()`, and `poll()` is `lock.lock()`).

**The reference side uses `isInterrupted()` (which does not clear the interrupt flag), so this side has to use `IThread::IsInterrupted()`** —
`Thread::Interrupted()` is the question that **clears the flag**, and when `ic` is asked twice in the table the second time answers false, which at a glance looks like the implementation being wrong
(in the table of batch forty-one, `ic` was always placed last, so it could not be seen then).

What only two threads can ask is written as one case (`EachOfSeveralThreadsWaitingIsGivenOneOfItsOwn`): four threads wait on
an empty queue, four things that have already come due are put in, and **each gets one** — drop one of the wake-ups and someone waits forever.

**12 not migrated**: three `addAll*` (this side has no counterpart of `ICollection::AddAll`), `containsAll`,
`removeAll`, `retainAll` (same), `iteratorRemove` (the walk on this side is a snapshot of "that glance at the time"),
`drainToWithActivePut`, `pollInExecutor` (needs an `Executor`), two `toArray(T[])` (`ICollection`
has no "fill into this array I give you"), `toString`.

### 4.22 `PriorityBlockingQueueTest.java` (45 → migrated 31, not applicable 14)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/PBQ46.java` → `pbq46.txt`, **67 lines**,
`PriorityBlockingQueueTest.WhatJavaAnswersToEachOfTheseQuestions` asks this side with the same wording,
and **all 67 lines** go into the table — not one line dropped. Anything that has to wait was not written into the probe: it never has to wait for room no matter how much it holds, and a question that waits for
something to come in is asked only when **something is already there**, asked with a time, or asked after interrupting oneself first.

**The defect this batch caught (one place; 3 lines red among the 67 before the change, 67/67 after)**: **"the one constructed from a collection" is not
the one constructed by "putting in one by one"**. Java's `PriorityBlockingQueue(Collection)` puts the whole collection **as it is
into the array**, then `heapify()` (sift down one by one from `n/2 - 1` downward); this side's `Constructor(ICollection*)`
is **`LetIn` one by one** (sift up one by one). The two have the same heap top, but **the order laid out in the array is not the same** — in the reference values
`toArray()` of `nc:5,4,3,2,1` is `1 2 3 5 4`, and this side before the change answered `1 2 4 5 3`; the nine-element line differs
more (`1 2 3 6 5 4 7 8 9` against `1 2 4 3 7 8 5 9 6`). The fix is to follow Java: lay the whole batch in, then `SiftDown` from the middle
downward. **Only `toArray()` / `iterator()` can see this difference** — the order of taking them out one by one
has been right on both sides all along, so the existing 12 cases were never red even once.

**One conjecture the reference values rejected (worth recording; I predicted it wrong)**: I thought Java, putting into an **empty** queue a thing that "cannot say where it
stands", would accept it (its `siftUpComparable` does not take a single step of the loop when the index is 0). In fact it **still answers
`ClassCastException`** — because the first sentence of `siftUpComparable` is the cast `(Comparable<? super T>) x`,
which has nothing to do with the index. This side compares once before putting in, and the answer is also `ClassCastException`, **the two sides agree**,
and it is not a defect.

**Three facts about Java**: `remainingCapacity()` is constantly 2147483647; **`poll()` pays no attention to the interrupt at all**, while
`take()` and `poll(time)` are "ask about the interrupt on the way in" (even when the queue clearly has something, they still answer `InterruptedException`);
**when the constructor takes a collection**, the collection itself being null answers `NullPointerException`. Also **`new PriorityBlockingQueue(0)`
Java answers `IllegalArgumentException`** — this side has no constructor "made with an initial capacity", those three lines have no counterpart,
and they did not go into the table.

**Two pitfalls of the test itself**: (1) the probe's `n;on:sz` is missing a semicolon, so the whole step became `on:sz` (not `on` plus `sz`),
and the symptom is those three lines answering `!UnknownStep`; **the reference side uses `isInterrupted()` (which does not clear the flag), so this side has to use
`IThread::IsInterrupted()`** — `Thread::Interrupted()` is the question that **clears the flag**. (2) **After changing the implementation, `make libcore` alone
is not enough; the test binary has to be rebuilt** (I ran a round with the old binary, and what I saw was still those three lines of the old table).

What only two threads can ask is written as one case (`EachOfSeveralThreadsWaitingIsGivenOneOfItsOwn`): four threads wait on
an empty queue, four things are put in, and **each gets one** — drop one of the wake-ups and someone waits forever.

**14 not migrated**: three `addAll*`, `containsAll`, `removeAll`, `retainAll` (this side's `ICollection`
has no counterpart), `constructor2`/`constructor7` (they need "made with an initial capacity" and a comparator, same as above),
`drainToWithActivePut`, `pollInExecutor` (needs an `Executor`), `serialization` (`ISerializable`
not connected), two `toArray(T[])` (`ICollection` has no "fill into this array I give you"), `toString`.

### 4.23 `CopyOnWriteArrayListTest.java` (50 → migrated 32, not applicable 18)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/COWAL47.java` → `cowal47.txt`, **76 lines**,
`CopyOnWriteTest.WhatJavaAnswersToEachOfTheseQuestions` asks this side with the same wording, and **all 76 lines** go into
the table — not one line dropped. This class **never waits**, so the table dares to ask anything; it also has a semantic point nowhere else has: **one walk
walks a copy of "the moment the walk was asked for"**, and the implementation on this side is exactly a copy at `GetIterator`, lining up line by line.

**The defect this batch caught (one place; 1 line red among the 76 before the change, 76/76 after)**: **"putting a whole
batch into a place that speaks past the end" answers "this batch is empty" first, rather than "that place speaks past the end"**. `AddAll(index, c, changed)` judges
`things.empty()` first and checks whether `index` is out of range afterwards; Java's `addAll(int, Collection)`, inside the `synchronized` block, **first
does `if (index > len || index < 0) throw`**, and only then `if (cs.length == 0) return false`. So
`addAll(5, empty collection)` Java answers `IndexOutOfBoundsException`, and this side before the change answered `false`. The fix is to move the out-of-range
sentence to **before** "if empty, answer false" (one place). **Only the one combination "index out of range + collection empty" can see it** —
the existing 9 cases were never red even once.

**One difference of names, recorded and not counted as a defect**: Java says **two** names for "speaks past the end" — `get` / `set` /
`remove(int)` answer `ArrayIndexOutOfBoundsException`, and `add(int, e)` / `addAll(int, c)` answer
`IndexOutOfBoundsException`; this side always answers `IndexOutOfBoundsException`. **The former is a subclass of the latter**,
and what is refused is the same thing, so the generator merges those two names in the expected value into one before comparing (it does not change the implementation to say two names).

**A few facts about Java (they will be used again when writing tests of the same kind)**: **in `addIfAbsent` / `addAllAbsent`, "none" also counts as one
thing** — after one `null` has been put, putting again answers false, and two "nones" are the same as each other; **`addAll` of an empty collection answers false
and not one moves**, and what `addAllAbsent` answers is **how many were put in** (not true or false); **`removeAll` and `retainAll`
of an empty collection** are, respectively, "not one moves" and "take all of them away"; **the ones that put inward do not refuse `null`, but a collection argument that is `null` is always
`NullPointerException`** (five: `addAll` / `addAllAbsent` / `removeAll` / `retainAll` / `containsAll`,
plus the constructor); **`remove()` on the walk answers `UnsupportedOperationException`** (on an empty list, this side and
Java have not reached that question yet, and the answer is "there is no next").

**Two pitfalls of the test itself**: (1) **when the question `ir` is refused, the one it handed over cannot be written down first** — on the Java side, within one step
`next()` gets the thing and then `remove()` throws, and the whole step answers only `!UnsupportedOperationException`; my first version wrote the thing
down first and then wrote the exception, which added a column. (2) **`new CopyOnWriteArrayList(null)` is ambiguous in Java** (two constructors
both accept null), and in the reference oracle it has to be written `(Collection<Object>) null`.

**No multithreaded case was added (stated as it is)**: the existing two, `ManyThreadsChangingItAtOnceLoseNothing` and
`WalkingItWhileOthersChangeItIsNeverDisturbed`, already pin down the two things "changing from many threads loses nothing" and "walking once while it is being changed
never goes wrong", and this batch did not repeat them.

**18 not migrated**: `clone` (`ICloneable` not connected), `constructor3` (constructed from an array, which this side does not have),
`equals` (not on the interface), `indexOf2` / `lastIndexOf2` (they need the kind with a start, `indexOf(o, from)`; this side's
`IndexOf` / `LastIndexOf` have no start parameter), four `listIterator*` (no such walk), `serialization`
(`ISerializable` not connected), four `subList*` (no `SubList`), three `toArray*` (not on `ICopyOnWriteArrayList`),
`toString`.

### 4.24 `CopyOnWriteArraySetTest.java` (23 → migrated 17, not applicable 6)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/COWAS48.java` → `cowas48.txt`, **51 lines**,
`CopyOnWriteTest.WhatJavaAnswersToEachOfTheseQuestionsOfASet` asks this side with the same wording, and **all 51 lines**
go into the table — not one line dropped, **the same, line by line, no defect caught**. This set never waits, so the table dares to ask anything.

**It is the layer on top of "one list"**: `Add` is the list underneath's `AddIfAbsent`, `AddAll` is
`AddAllAbsent` and what it answers is "whether anything was really put in" (not how many were put in), and the other nine methods are all forwarded. Java's
`CopyOnWriteArraySet` is written exactly this way, so the two sides line up line by line. **One place the writing differs and the result does not**: Java's
`CopyOnWriteArraySet(Collection)` takes another branch when "what was brought is another CopyOnWriteArraySet" (it takes
that list directly), and this side always does `AddAll`; what the two leave behind is the same (both deduplicate and keep order), and the reference values cannot tell them apart.

**A few facts about Java (they will be used again when writing tests of the same kind)**: **"none" counts as one thing in a set too** — `add(null)` answers
true, `add(null)` again answers false, `contains(null)` answers true, `remove(null)` answers true; **`addAll` of an empty
collection answers false and not one moves**; **`retainAll` of an empty collection is "take all of them away"** (answers true, size goes back to 0), while
`removeAll` of an empty collection is "not one moves" (answers false); **a collection argument that is `null` is always
`NullPointerException`** (four: `addAll` / `removeAll` / `retainAll` / `containsAll`, plus the constructor —
on the Java side it is thrown by `c.getClass()`, and on this side it is a sentence written out, and the answer is the same); **`remove()` on the walk answers
`UnsupportedOperationException`** (on an empty set, neither side has reached that question yet, and the answer is "there is no next"); **the walk
walks the copy** (a change after the moment the walk was asked for is invisible to the walk).

**One place recorded**: in the reference values, `nn` (constructing from a collection that "is not a thing") has both columns in a row as `!NullPointerException`
— the first column is that it cannot be constructed, and the second is "there is no set to ask"; the interpreter on this side is written to match (it answers NPE when there is no set), otherwise
it is a null-pointer dereference rather than a red assertion.

**One multithreaded case was added (self-written, not carried over from jsr166)**: `OnlyOneOfManyThreadsPuttingTheSameThingInIsToldItWentIn`
— 8 threads each put **the same number** in 100 times, **the number of times "told that it went in" must be exactly 1**, and the final size exactly 1;
then each puts **its own** number (100 times each), and the size must be 8 (not one lost). **This is the entire reason this set exists,
and not one line of the single-threaded table can ask it**.

**6 not migrated**: `equals` (not on the interface; the default is pointer equality), `serialization` (`ISerializable` not connected),
three `toArray*` (not on `ICopyOnWriteArraySet`), `toString`.

### 4.25 `ArrayBlockingQueueTest.java` (49 → migrated 41, not applicable 8)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/ABQ49.java` → `abq49.txt`; of **75 lines**, **71 lines** go into
`ArrayBlockingQueueTest.WhatJavaAnswersToEachOfTheseQuestions` (4 of 58 lines do not go in, see below). **11 lines red among the 71 before the change,
and not one of the existing 9 cases was red; after the change, 71/71.**

**One real defect: "take it out" on the walk is refused** (`BlockingQueue::Itr::Remove()` answers
`UnsupportedOperationException`). Java's `ArrayBlockingQueue.Itr.remove()` **really takes that thing out of the
queue**: the reference value `n:3;a:1;a:2;ir;sz;it;rc` is `1,1,2,2` (hand over 1, take 1 away, one 2 left), and `ir;ir` takes
two in a row. The fix: the walk remembers "where the one just handed out is", `Remove()` takes it out of the queue itself (and so gives up the room),
and taking again after it has been taken answers `IllegalStateException` (Java is the same).

**The other half of the same fault: `RemoveAll` and `RetainAll` answer true and yet not one moves**. Those two of `AbstractCollection` are
"walk once + take away by the walk"; once the walk is refused, they can only answer correctly "whether there is something that should be taken" and cannot take anything away: the reference value
`n:3;a:1;a:2;ra:1;sz;it` is `true,1,2` (answers true, it was taken away, one left), and before the change the answer was `true,2,1 2`. **Fixing that one place
on the walk lines both families up together**, and nothing else has to be changed.

**One difference recorded, and not changed in this batch**: **Java's walk walks the queue itself, and this side walks "a copy of the moment the walk was asked for"**.
In the reference values, after `ik` (the walk stored) the queue is changed and then `iw`: `ro:2;iw` Java answers `1 3` (walking the queue as it is now), and this side
answers `1 2 3`; `a:3;iw` Java answers `1 2 3`, and this side answers `1 2`; `cl;iw` Java answers `1` (at the moment it made the walk it had already taken the first
one into its hand), and this side answers `1 2`; only `ro:1;iw` has the same shape on both sides (both are `1`). **These 4 lines did not go into the table.**
The reason it is not changed: Java's `Itr` holds **indexes into the ring array** (`takeIndex/putIndex` are stable), and the queue on this side is
`std::deque`, so after `pop_front` the indexes drift; copying it over would line up only 2 of these 4 lines and be even less consistent; and the contract "the walk is
weakly consistent (never refused)" is satisfied on this side. **This is a difference, not a defect; whoever changes it later should change it against the reference values of those
4 lines above, and not change only half.**

**A few facts about Java (they will be used again when writing tests of the same kind)**: **"full" has two ways of saying it** — `add` answers
`IllegalStateException` (`AbstractQueue.add` stands on `offer`) while `offer` answers false; **"empty" is also two
ways** — `poll()`/`peek()` answer "none" while `element()`/`remove()` answer `NoSuchElementException`;
**`contains(null)` and `remove(null)` answer false rather than NPE** (only the few that put inward refuse null);
**`remainingCapacity` is really computed** (capacity minus how many are held, not `Integer.MAX_VALUE`); **`addAll(itself)` and
`drainTo(itself)` answer IllegalArgumentException**, and `drainTo(null)` and `addAll(null)` answer NPE;
**`drainTo(c, 0)` and a negative both answer 0 and not one moves**; **timed offer/poll ask about the interrupt on the way in** (even when the queue clearly has something,
and clearly has room, they still answer InterruptedException), while untimed `offer`/`poll` pay no attention to the interrupt at all; **a capacity of
0 or negative cannot be constructed** (`IllegalArgumentException`).

**One multithreaded case was added (self-written, not carried over from jsr166)**:
`WhatTakingOutByWayOfTheWalkDoesToAThreadThatWaitsForRoom` — a queue of capacity 2 is filled, one thread is waiting to put
the third, the main thread takes one away **by the walk**, and the one that is waiting must be woken and put the thing in (before the change both assertions were red, and it came back only after waiting out
the 5-second Join). **Not one line of the table can ask "whether the one waiting for room was woken".**

**8 not migrated**: `toArray` / `toArray1_BadArg` / `toArray2` (`ICollection` has the question without an array, and does
not have "fill into this array I give you"), `toString`, `serialization`, two `*InExecutor` (they need an Executor),
`drainToWithActivePut` (multithreaded, written separately as the case above).

**How it is counted (settled on 2026-10-24)**: the method count of one `XTest.java` is counted by **distinct method name**, dropping the `_fair`
variants and the multiple definitions of the same method. `SynchronousQueueTest.java` is the one this pitfall caught: `public void test` appears
**93 times**, and there are only **33** distinct (each method has one `_fair` version, and the file also defines the round a second time),
so the early record of 63, and the split of 44/19, both do not hold — that account has been recomputed on 33 (29 aligned + 1 half + 3 not applicable). **Three other places were caught by the same pitfall** (found only after checking all 51 lines on 2026-10-24): `ReentrantReadWriteLockTest` 197 sites / **71 distinct**, `ReentrantLockTest` 130 sites / **48 distinct**, `SemaphoreTest` 88 sites / **40 distinct** (it has already been recomputed on 40: 23 named + 17 variants, all with a source). **The rule**: the first column of the table always writes distinct, and the parentheses note "how many definitions".

### 4.26 `SynchronousQueueTest.java` (33 distinct methods; **the earlier note "63 → migrated 44, not applicable 19" does not hold**)

**These 33 have been classified one by one (2026-10-24)**: 7 + 20 + 3 + 2 + 1 = 33, not one more and not one less.

1. **7 named and discussed in the body** (with a corresponding case or reference line): `testBlockingPut`, `testDrainTo`,
   `testDrainToWithActivePut`, `testPutWithTake`, `testTimedPoll`, `testTimedPollWithOffer`,
   `testToArray`.
2. **20 that already have a question in the reference table, and can be aligned directly** (the question name is in parentheses):
   `testAdd` (`a:1`), `testAddAll_ISE` (`ac:1`, `ac:1,2`), `testAddAll_self` (`acs`),
   `testClear` (`cl`), `testContains` (`c:1`, `cn`), `testContainsAll` (`ca:`, `ca:1`),
   `testDrainToN` (`dt`, `dt:0`), `testElement` (`e`), `testEmptyFull` (`sz`, `ie`, `rc`),
   `testIterator` (`it`), `testIteratorRemove` (`ir`), `testNeverContainsNull` (`cn`, `an`, `on`),
   `testOffer` (`o:1`, `on`), `testPeek` (`pp`), `testPoll` (`p`), `testRemove` (`rm`),
   `testRemoveAll` (`rt:`, `rt:1`), `testRetainAll` (`ra:`, `ra:1`),
   `testTimedOffer` (`ot:1:50`, `ot:1:0`, `ot:1:-5`), `testTimedPoll0` (`pt:0`).
3. **3 whose question is not there yet — Java's answer has been measured** (`jprobe/SQ91.java`, OpenJDK 17):
   - `testToArray2`: `q.toArray(new String[0])` and `q.toArray(new String[5])` both **return the same array**
     (`r == a` is true), the lengths are 0 and 5, and the first element is null. **Only half of this one applies**: COMO's
     `ToArray` hands back a new `Array<IInterface>`, and there is no "the same array" that can be asserted, so only the length and the contents can be asserted.
   - `testToArray_null`: `q.toArray((Object[]) null)` answers **NPE** (`toArray(null)` is ambiguous at compile
     time in Java and cannot be written, and jsr166's case casts explicitly too). **A question was tried, and the conclusion is that this one is not applicable**:
     this side's `ToArray(Array<IInterface*>** objs)` goes through `VALIDATE_NOT_NULL(objs)`, and the answer is
     **`E_REFUSED`** — that is the convention for "the C++ caller passed the out-parameter as null" (the same across the whole tree), and it is not the same as Java's
     NPE for "the user passed a null array". The calling conventions of the two languages differ, and it is not a semantic difference.
   - `testToString`: the answer is **`[]`**. **This one is not applicable**: the queue on this side (the `BlockingQueue` family) has, on the interface,
     no method at all that turns the object into a string (neither `ICollection` nor `IQueue` has `ToString`),
     so there is no question of "what it answers".
4. **2 aligned with threads (written on 2026-10-24)**: `testOfferInExecutor` →
   `AnOfferThatComesToAThreadTakingIsAnsweredAtOnce`, `testPollInExecutor` →
   `APollThatComesToAThreadHandingOverIsAnsweredAtOnce` (Java uses a single-thread pool as "the other thread",
   and this side uses `Thread`; with a 2-second limit, so **no handshake is needed** — if the other side has not come, it waits, and if it has come, it answers on the spot).
5. **1 not applicable**: `testSerialization` (this side has no serialization).



Reference oracle `/home/xilong/hd8t/tmp/jprobe/SQ50.java` → `sq50.txt`; of **48 lines**, **47 lines** go into
`SynchronousQueueTest.WhatJavaAnswersToEachOfTheseQuestions`. **3 lines red among the 47 before the change +
1 case red among the existing 11 + 1 self-written case red; after the change, 13/13.**

**Three real defects, all "what should answer this way did not answer this way"**:

1. **"Take it out" on the walk answers `UnsupportedOperationException`, and Java answers
   `IllegalStateException`**. The walk of this kind of queue never has a next (`hasNext` is constantly false), so "take
   it out" has only one meaning — "you have not walked there yet". An empty walk in Java answers exactly this (`n;ir;sz` reference value
   `!IllegalStateException`, and asking twice in a row is the same). One place changed: `EmptyItr::Remove()`.
2. **Draining into itself is not refused**. Java's `drainTo`, on the way in, does `if (c == this) throw new
   IllegalArgumentException` (both overloads the same), and this side only checked "whether what is drained into is not there".
   The reference value `n;dts;sz` is `!IllegalArgumentException`. **Seen along the way: the same thing is
   checked in `BlockingQueue.cpp` (the `CArrayBlockingQueue` / `CLinkedBlockingQueue` family) —
   "its own people disagree" is, as usual, the fastest clue.**
3. **"Drained out without asking how many were drained" is treated as a refusal**. How many `drainTo` hands back is, in Java, **the answer of the call**,
   and on this side it is `[out] Integer*` and the cdl wrote a default (it may be ignored), but the implementation treats "not asked" as
   `NullPointerException`. **This line (`dtx`) did not go into the table** (the shape differs: Java uses a return value, here an out-
   parameter, and "if you do not ask you do not get the number" is not the same question to begin with), and it was changed to a self-written case
   `DrainingOutWithoutAskingHowManyWentIsNotRefused` that holds it — it holds both drains at once.

**One existing assertion was changed (disclosed)**: the last sentence of `WhatIsAskedOfOneTheMomentItIsMade` locks exactly "remove on the walk
answers UOE" (`EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, it->Remove())`), following
this side's behavior at the time and not Java's; it was changed to `como::core::E_ILLEGAL_STATE_EXCEPTION`.

**A few facts about Java (they will be used again when writing tests of the same kind)**: **it never holds any one thing, so half the questions are answered by that one point**
— `size()` is constantly 0, `isEmpty()` constantly true, `remainingCapacity()` constantly 0, `peek()` constantly "none",
`contains(o)` and `remove(o)` constantly false, **`containsAll(empty collection)` constantly true** while `removeAll`/`retainAll` are constantly
false, `clear()` and `toArray()` are empty operations, and the walk never has a next. **"None" cannot be put in** (`add(null)`/
`offer(null)` answer `NullPointerException`). **When nobody comes to take it over**, `add` answers
`IllegalStateException` while `offer` answers false (`addAll` is the same: an empty collection answers false, a non-empty one answers ISE,
`addAll(itself)` answers `IllegalArgumentException`); **timed offer/poll ask about the interrupt on the way in** (even when the queue
clearly has nothing, they still answer `InterruptedException`), untimed `offer`/`poll` pay no attention to the interrupt at all,
and `add` does not either. **A negative time is answered on the spot** (`offer(e, -5, ms)` answers false, `poll(-5, ms)` answers "none"),
and the untimed ones never wait.

**19 not migrated**: `testBlockingPut` / `testPutWithTake` / `testTimedPollWithOffer` /
`testDrainToWithActivePut` (all need another thread; the existing two cases `AFairOneMeetsTheThreadThatWaitedLongest`
and `WhatIsHandedOverIsHandedOverOnce` already cover the hand-off), four `*InExecutor` (they need an Executor),
`serialization`, two `toString`, and `toArray2` / `toArray_null` (`ICollection` has no "fill
into this array I give you" — only the question with no parameter, so `testToArray` was migrated, and `toArray2` and
`toArray_null` were not).

### 4.27 `LinkedBlockingQueueTest.java` (49 → migrated 36, not applicable 13)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/LBQ51.java` → `lbq51.txt`; of **85 lines**, **83 lines** go into
`BlockingQueueTest.WhatJavaAnswersAboutALinkedOne`. **The same, line by line, no defect caught** (the existing 12 cases are not
red either — the `BlockingQueue::Itr::Remove()` fixed in batch forty-nine is the same family on this one, and the 7 `irx` lines in the table hold
it; putting the refusal back turns red at once).

**This class and `CArrayBlockingQueue` are the same implementation** (the whole of `CLinkedBlockingQueue.h` is only
`Coclass(CLinkedBlockingQueue), public BlockingQueue {}`, zero overrides), so the change of batch forty-nine
takes effect on both classes together, and this batch amounts to extending its criterion to this side.

**One fact about Java, the opposite of `LinkedBlockingDeque` (it will be used again when writing tests of the same kind)**: **`remainingCapacity()` of `LinkedBlockingQueue`
is `capacity - count`**, so "the one that can hold however many" answers
**2147483645** after holding 2, not 2147483647; and the `LinkedBlockingDeque` one is `capacity == MAX_VALUE ?
MAX_VALUE : capacity - count`, constantly answering 2147483647 (the one recorded in batch forty-four is the deque's). **These two Java
classes already differ on this point, and this side happens to match each to its own** (the deque is its own implementation, and this one goes through `BlockingQueue`,
which is `mCapacity - size`) — do not, following the deque's line, change this one to a constant MAX_VALUE too.

The rest agrees with the family of batch forty-nine: **two ways of saying full** (`add` answers `IllegalStateException`, `offer` answers
false, and `addAll` when it will not fit is also ISE and the ones in front stay); **empty is also two ways** (`poll`/`peek` answer "none"
while `element`/`remove()` answer `NoSuchElementException`); **"none" cannot be put in**, while
**`contains(null)`/`remove(null)` answer false**; **`addAll(itself)` and `drainTo(itself)` → IAE**,
`drainTo(null)`/`addAll(null)` → NPE; **timed offer/poll/take ask about the interrupt on the way in** (even when the queue clearly has
something, and clearly has room, still `InterruptedException`), the untimed ones do not, and `add` does not either; **a negative time is answered on the
spot**; **a capacity that is not positive cannot be constructed**.

**13 not migrated**: `testConstructor5` / `testConstructor6` (Java's
`LinkedBlockingQueue(Collection)` — **this side has only the no-argument constructor and the one with a capacity, and not the one constructed from a collection**),
`testBlockingPut` / `testBlockingTake` / `testPutWithTake` /
`testDrainToWithActivePut` (all need another thread; the existing
`PuttingInWaitsForRoomAndTakingOutWaitsForSomething` and
`EverythingThatGoesInComesOutExactlyOnce` already cover them), two `*InExecutor` (they need an Executor),
`serialization`, `toString`, `toArray1_BadArg` and `toArray2` (`ICollection` has no "fill into this
array I give you", only the question with no parameter), `testWeaklyConsistentIteration` (multithreaded).

### 4.28 `TimeUnitTest.java` (17 → migrated 16, not applicable 1)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/TU52.java` → `tu52.txt`; of **242 lines**, **239 lines** go into
`TimeUnitTest.WhatJavaAnswersToEachOfTheseCounts` (the 3 lines dropped take minutes, hours, and days as the unit and
go to sleep — that is waiting, not an answer). **28 lines red among the 239 before the change, 239/239 after.**

**The one defect caught is the fifth of the family "which thing is asked first"** (after two in batch forty-one `CReentrantLock`,
two in batch forty-two `CReentrantReadWriteLock`, one in batch forty-three `CStampedLock`, and one in batch forty-five
`CDelayQueue`): Java's `timedWait` / `timedJoin`, on the way in, are `if (timeout > 0)`,
**looking at the time first, and then at whether the object or the thread to wait on is there** — when the time is not positive, `obj` and `thread` are
not touched at all. This side had it the other way around, so `TimedWait(nullptr, 0)` and `TimedJoin(nullptr, -1)` answer
`NullPointerException`, while Java answers "nothing happened". The contract comments of these two stretches on `ITimeUnit.cdl` write
exactly the old order (`Returns E_NULL_POINTER_EXCEPTION when obj is null`). The fix is to move the sentence `timeout <= 0`
to before the null check (two places in `TimeUnit.cpp`), and the comments were changed along with it to "the time is looked at first, and being null is refused only when the time is
positive". The existing two cases (`TimedWait(nullptr, 1)`, `TimedJoin(a thread that is not there, 1)`) both ask the kind where the time
is positive, so neither was ever red.

**One conjecture the probe rejected (written down, so it is not guessed again)**: I used to think, from the way the enumeration is written, that Java's `toString()` is
lowercase; measured, **all seven are uppercase** (`NANOSECONDS` … `DAYS`), the same character by character as `name()`; this side was already right,
and not one line was changed.

**A few facts about Java (they will be used again when writing tests of the same kind)**: saturation of a count **clamps both ends**
(`count > MAX_VALUE / multiplier → MAX_VALUE`, `count < -that → MIN_VALUE`, not wrapping after overflow);
when converting, "not making up a whole number of them" is truncated **toward zero** (`count / (toNanos / fromNanos)`, negatives the same, not toward negative
infinity); `Convert(count, source)` is **changing a count of the source kind into one of one's own kind**, and the direction must not be reversed;
**the three entries whose time is not positive (`sleep` / `timedWait` / `timedJoin`) all answer on the spot, neither sleeping nor refusing**;
the order of `timedWait` is time → whether the object is there → whether its lock is held (`IllegalMonitorStateException`) →
interrupt, so `n:3;i;tw:1` answers IMSE and not IE; `timedJoin` has no second one, only "whether the thread is there".

**The one not applicable**: `testSerialization` (no serialization).

### 4.29 `ConcurrentSkipListMapTest.java` (60 → migrated 16) and `ConcurrentSkipListSetTest.java` (41 → migrated 10)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/SL53.java` → `sl53.txt`, **58 lines** (map 35, set 23),
all of them go into `SkipListTest.WhatJavaAnswersOfAMap` and `SkipListTest.WhatJavaAnswersOfASet`.
**13 lines red among the 58 before the change, 58/58 after.**

**Two defects**:

1. **An empty table has no minimum and no maximum; Java answers `NoSuchElementException`, and this side answers "none" and
   NOERROR**. `FirstKey` / `LastKey` hand back a null pointer when the table is empty (the set's `First` / `Last` forward to them,
   the same place). Changed to answer `como::util::E_NO_SUCH_ELEMENT_EXCEPTION`; the four stretches of contract comment "Always
   answers NOERROR" on the two cdl files were changed along with it.
2. **At what moment a key that cannot say where it stands is refused**: Java's `put`, on the way in, requires that this key can be ordered
   (**an empty table refuses it just the same**), while `get` / `containsKey` / `remove` refuse only when **the walk really meets a key it has to
   compare with** — an empty table does not walk a single step, so the answer is "this key is not there" rather than ClassCastException.
   This side was wrong in both places: `Get` asks at the door (an empty table refuses too), and `ContainsKey` / `Remove` do not ask at all
   (they do not refuse even when the table has something).

   The root cause is **the direction of the comparison was reversed**: `WalkTo` walks `WhichComesFirst(the key held, the key asked)`, asking whether
   **the one held** can be ordered — of course it can, so bringing in a key that cannot say where it stands really compares
   `Integer::CompareTo(that thing)`, and a boxed class's `CompareTo` does not refuse another kind of object, and only answers a
   comparison result (the old contract of §8.1), so it is never red. Java compares **the one asked** against the one held. Changed to
   `WhichComesFirst(the one asked, the one held)` (the criterion of which way to walk was changed at the same time from `order < 0` to
   `order > 0`), and the sentence at the door of `Get` was removed — the three places (asking `get` of an empty table, and asking
   `containsKey` and `remove` when the table has something) all lined up at once.

3. **What `containsValue` asks is "is it the same thing", and what Java asks is "does it answer equal"**. Only a key has to be able to be
   ordered, a value does not; Java's `containsValue` is `value.equals(the value held)` one by one, so a value that has an equals of its own
   can be found by another value that answers equal to it — even if it cannot say where it stands. This side
   used to split into two branches (one that can be ordered compared by `compareTo == 0`, one that cannot compared by whether it is the same object), and neither branch
   asks equals. Changed to follow the writing of that place in `HashMap`: `IInterface::Equals` handles "the same one",
   `Object::Equals` handles equals, and the line "what is held is empty" is skipped (Java's table will not have an empty
   value). New case `WhatContainsValueAsksOfAValueThatCannotBeOrdered`: false before the change, true after.

**A few facts about Java (they will be used again when writing tests of the same kind)**: `put` hands back what this key **originally** held (or "none" if it did not),
and so does `remove`; **the same value held under several keys, `containsValue` answers true for all of them**; what `containsValue` recognizes is
this value's equals and not "whether it is the same thing", and **a value does not have to be orderable** (a value that cannot say where it
stands is asked anyway; if it has equals, another value that answers equal to it can find it, see §6.23,
and only a value with `Object`'s equals answers false)
**`containsKey(null)` and `containsValue(null)` are both NPE**; the set's `add` of "already in it" answers
false and not one moves.

**75 not migrated**: map 44, set 31 — window views (the `subMap`/`headMap`/`tailMap` and `subSet` family),
`entrySet` / `keySet` / `values` and their walks, the `ceiling` / `floor` / `higher` / `lower` family,
`pollFirstEntry` / `pollLastEntry`, the Java 8 default-method family `putIfAbsent` / `replace` / `remove(k,v)`,
`descendingMap`, `equals` / `toString` / serialization, and the constructors that take a collection.
The whole of `ConcurrentSkipListSubMapTest.java` (92) is not applicable — this side has no window view.

### 4.30 Three atomic arrays: `AtomicIntegerArrayTest.java` (19 → migrated 13),
`AtomicLongArrayTest.java` (19 → migrated 13), and `AtomicReferenceArrayTest.java` (13 → migrated 7)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/AI54.java` → `ai54.txt`, **83 lines** (integer 46,
long 19, reference 18) go into the three `WhatJavaAnswersToEachOfThese`. **The same, line by line, and nothing that answers wrong was
caught.** One place was changed, but the reference values cannot see it, see below.

**One place "the answer is right, but the step that produced this answer does not hold"**: `AddAndGet` takes the original one away first, then
`original + delta`. Java adds inside "this kind of number", and going past the edge wraps around (`MAX` plus one → `MIN`); doing this addition on a
signed number in C++ is undefined. On the shipping tree the wrapped result happens to be the same — **measured: taking the change out, the 83 lines and
the three binaries are still all green, so this is not a difference the reference values can see, and it must not be called a defect that was caught**. Only UBSan can say
it (a five-sentence, one-line comparison program: `INT_MAX + 1` reports `signed integer overflow`, the same sentence added as unsigned does
not report, and the two answers are the same). The fix is to add as an unsigned of the same width, then convert back
(one place each in `AtomicIntegerArray.cpp` and `AtomicLongArray.cpp`).

**A few facts about Java (they will be used again when writing tests of the same kind)**: `getAndAdd` / `getAndSet` hand back **the original** one, while
`addAndGet` / `incrementAndGet` hand back **the new** one; `getAndIncrement` and `getAndDecrement`
hand back the original, and `incrementAndGet` and `decrementAndGet` hand back the new; **the two numeric `compareAndSet`
compare values, and the one of things compares "whether it is the same one"** (Java's `AtomicReferenceArray` compares by reference);
`compareAndSet` still counts as done when the old and the new are equal; **an index that is not in the row is always `ArrayIndexOutOfBoundsException`**
(a negative is the same as out of range), while this side answers `IndexOutOfBoundsException` — the former is a subclass of the latter, and by the old rule of §4
they are treated as one; **a length less than zero cannot be constructed** (`NegativeArraySizeException`); **an empty array can be
constructed** (length 0, and not one position can be asked); the one constructed from an array is **a copy**, not a continued use of the original one.

**One place recorded and not asked**: "by the same one" and "equal by value" of the one of things cannot be told apart on this table — the three things in the table
each have a different value. Asking this would take a line left for "two things with the same value that are not the same one", and this batch did not leave one.

**Not migrated** (6 each): `testGetLazySet` (this side has no LazySet), `testConstructor2NPE`
(an array is a reference, and an array that is not there cannot be handed in), `testSerialization`, `testToString`, the thing-one's
`testConstructorSubClassArray`, and the two `*InMultipleThreads` (the reference oracle cannot ask a determinate
answer of multiple threads, and the existing concurrent cases cover it separately).

### 4.31 Two adders: `LongAdderTest.java` (13 → migrated 6) and `DoubleAdderTest.java` (11 → migrated 4)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/AD55.java` → `ad55.txt`, **39 lines** (long 22,
double 17) go into the two `WhatJavaAnswersToEachOfThese`. **The same, line by line, and nothing that answers wrong was caught.**

Steps: `ad:v` adds, `inc` adds one, `dec` subtracts one, `sm` asks the total, `rs` goes back to zero, `str` asks and then goes back to zero,
`iz` asks whether it is zero. Nothing has to wait for another thread, so one thread can ask every answer.

**doubles are always written the way they are in the machine**: sixteen hexadecimal digits of `Math::DoubleToLongBits`, and the total that is asked
is written the same way — what is compared is the bits, not the way it prints (otherwise "what it prints as" would call two numbers that are
the same on both sides different).

**One convention that has to be written clearly**: `LongAdder` / `DoubleAdder` in the platform **have no isZero**
(the jsr166 one does, and it is `sum() == 0`), so the reference value of the `iz` question in the table is recorded as
`sum() == 0` / `sum() == 0.0` — asked the way that jsr166 method is written, not answered by the platform class itself.

**A few facts about Java**: a freshly made total is 0 and IsZero is true; adding some and subtracting it back is true again;
**a long going past the edge wraps around** (`MAX` plus one → `MIN`, `MIN` minus one → `MAX`); **putting -0.0 into a double
makes the total 0.0, and IsZero true**; **putting NaN in makes the total `7ff8000000000000` and IsZero
false**, and adding anything after that is still NaN; **positive infinity plus negative infinity is NaN**, and two numbers large enough added together are positive
infinity; after `Reset` it goes back to 0; `SumThenReset` hands back the total and goes back to zero on the spot, and asking again is 0.

**Not migrated (7 each)**: `testDoubleValue` / `testFloatValue` / `testIntValue` /
`testLongValue` / `testToString` (the interface on this side does not have these conversions and this text),
`testSerialization`, and `testAddAndSumMT` (what is asked is multiple threads, and the reference table cannot ask a determinate answer;
the existing `ManyThreadsAddingAtOnceLoseNothing` covers it separately).

### 4.32 Three atomic references: `AtomicReferenceTest.java` (10 → migrated 6),
`AtomicStampedReferenceTest.java` (7 → migrated 5), and
`AtomicMarkableReferenceTest.java` (7 → migrated 5)

Reference oracle `/home/xilong/hd8t/tmp/jprobe/AR56.java` → `ar56.txt`, **56 lines**
(reference 20, stamped 19, markable 17) go into the three
`WhatJavaAnswersToEachOfThese`. **The same, line by line, and nothing that answers wrong was caught.**

Steps: `n` / `n:#1` / `n:#1=5` / `n:#1=T` construct, `g` asks, `s:#1=5` puts, `gas:#1` exchanges the old one
and then answers the old one, `cas:#1=#2:5=7` and `wcas:…`, `gr` asks only the thing, `gs` asks only the stamp, `im` asks only the mark,
`ats:#1=9` and `atm:#1=T` try to change only the stamp or the mark. `~` is "none", #1 #2 #3 are those things,
a number is a stamp, and true/false is "whether it was done".

**This batch deliberately asked "whether it is the same one"**: the table of batch fifty-four left a gap — the three things
each have a different value, so "by the same one" and "equal by value" cannot be told apart. Here each thing is given another one
"as much as it, but not it" (`#1e`), and the line `n:#1;cas:#1e=#2` answering **false** pins down Java's
"compare by reference" (`==`, not `equals`); this side likewise compares pointers (`WhichOne` only
takes that side of it, and not by value). All four of `cas` / `wcas` / `ats` / `atm` of the three were asked.

**One that has to be written clearly**: the two Java ones that carry a stamp or a mark **have no `getAndSet`**, and the interface on this side
does, so the `gas` step went only into the `AtomicReference` table; the other two have no reference values to compare against,
and **coverage is not claimed**.

**A few facts about Java**: `compareAndSet` compares **whether it is the same thing**, not whether it is as much;
the two that carry a stamp or a mark change only when **both the thing and the stamp (or the mark) line up** — when the stamp is wrong, a right thing is not changed either
(`cas:#1=#2:6=7` → false), and **the thing is asked before the stamp**; `attemptStamp` /
`attemptMark` ask only whether the thing is right, and **when it lines up they change the stamp or the mark to the given one, whatever it used to be**
(`ats:#1=9` changes 5 into 9, and answers true); `weakCompareAndSet`, on these questions, answers the same as
`compareAndSet`.

**Not migrated**: `testGetLazySet` (this side has no LazySet), `testSerialization`,
`testToString` (not on the interface), and the three `*InMultipleThreads` (what is asked is multiple threads, and the reference table
cannot ask a determinate answer; the existing concurrent cases cover it separately).

### 4.33 `ThreadPoolExecutorTest.java` (104 → migrated 50, not applicable 54) and `ExecutorsTest.java` (32 → migrated 4)

**The important sentence first: this class having been recorded earlier as "not applicable" was wrong.** The comparison table in §2 had long said
`CThreadPoolExecutor` / `CExecutors` have coclasses, and §3's "the other 49 files: no corresponding
implementation" had counted their tests in with them. This round moves them out, and lines them up method by method.

**The starting point of this round was to verify first, and then to start**: the previous round in the workspace had changed `libcore/src/como/util/Formatter.cpp`
and `test/libcore/como/util/formatter/main.cpp` (19:45), while `testFormatter` and
`libcore.so` were still built at 19:41 / 19:27 — what a suite run with `-s` measured was **the old binary**,
so `testFormatter.ProbeOtherConversions` was red (the line number 1167 that gtest reported falls on the array-write sentence,
while `EXPECT_EQ(0, bad)` is actually at line 1202, and this misalignment itself is a clue). After `make -j16 -k` of the whole tree,
that binary is 18/18, and the full suite is **223 binaries / 221 passed / 0 failed / 2 skipped / 3156 cases** (after adding this round's batch it is **3161 cases**, `testExecutor` 28 → 33).
**Conclusion: that place is not a defect; it had not been rebuilt.**

**10 newly migrated** (5 cases, `test/libcore/como/util/concurrent/executor/main.cpp`
28 → 33):

| Original method | COMO case | What is asserted |
|---|---|---|
| `testExecuteNull` | `ExecuteNothingIsRefused` | `Execute(null)` answers `E_NULL_POINTER_EXCEPTION`, and afterwards work is accepted as usual |
| `testSaturatedExecute`, `testSaturatedSubmitRunnable` | `AQueueWithNoRoomLeftRefusesWhatIsHandedIn` | the third thing when the queue has only one slot and there is only one thread: both `Execute` and `Submit` answer `E_ILLEGAL_STATE_EXCEPTION`, `Submit` does not hand over a future, and `GetTaskCount` does not exceed 2 (what was refused does not count as accepted) |
| `testConstructor1`, `testConstructor2`, `testConstructorNullPointerException1` | `WhatIsRefusedWhenItIsMadeByHand` | making a pool by hand: `max < 0` and `core < 0` are IAE, a negative keep-alive time is IAE, no time unit is NPE; given the right parameters it can be made, and `GetCorePoolSize` / `GetMaximumPoolSize` hand back the numbers given to it |
| `testInterruptedSubmit` | `AnInterruptEndsTheWaitForABody` | one thread stuck on `IFuture::Get` is interrupted: it answers `E_INTERRUPTED_EXCEPTION`, **what is interrupted is the wait, not that body** — afterwards the body is run as usual, and asking once more answers NOERROR |
| `testCallerRunsOnShutdown`, `testDiscardOnShutdown`, `testDiscardOldestOnShutdown` | `WhatTheOtherHandlersDoOnceItHasBeenToldToStop` | the three handlers that do not refuse, on a pool that **has already stopped**: `Submit` all answer NOERROR (accepted by the handler, not refused), and **not one of them runs** — `CallerRunsPolicy` in Java also looks at `isShutdown()` first, and once stopped it does not run on the caller's thread |

**40 already held, method by method, by the existing 28 cases** (the cases are not changed, only compared): `testExecute`,
`testSubmitRunnable`, `testSubmitRunnable2`, `testGet_cancelled`,
`testGetCorePoolSize`, `testGetMaximumPoolSize`, `testGetKeepAliveTime`,
`testGetPoolSize`, `testGetActiveCount`, `testGetLargestPoolSize`, `testGetTaskCount`,
`testGetCompletedTaskCount`, `testGetQueue`, `testGetRejectedExecutionHandler`,
`testSetRejectedExecutionHandler`, `testSetRejectedExecutionHandlerNull`,
`testIsShutdown`, `testIsTerminated`, `testShutdownNow` (the queue half),
`testAwaitTermination_timesOut`, `testPurge`, `testRemove`, `testPrestartCoreThread`,
`testPrestartAllCoreThreads`, `testAllowsCoreThreadTimeOut`,
`testAllowCoreThreadTimeOut_true`, `testAllowCoreThreadTimeOut_false`,
`testCorePoolSizeIllegalArgumentException`, `testMaximumPoolSizeIllegalArgumentException`,
`testMaximumPoolSizeIllegalArgumentException2`, `testKeepAliveTimeIllegalArgumentException`,
`testRejectedExecutionExceptionOnShutdown`,
`testSaturatedExecute2` (CallerRuns), `testSaturatedExecute3` (Discard),
`testSaturatedExecute4` (DiscardOldest), `testPoolSizeInvariants` (in part: `largest` does not exceed
`max`, `poolSize` does not exceed `max`), and several combinations starting at `testConstructor3`
(`max < core`, the queue being null, and so on).

**54 not migrated, grouped by reason** (not skipped in silence):

- **This side has no corresponding API**: `testInvokeAll1..5`, `testTimedInvokeAll1..6`,
  `testTimedInvokeAllNullTimeUnit`, `testInvokeAny1..5`, `testTimedInvokeAny1..5`,
  `testTimedInvokeAnyNullTimeUnit` (`IExecutorService` has no `invokeAll` / `invokeAny`),
  `testSubmitCallable`, `testSaturatedSubmitCallable` (no `Callable`; what is handed in is
  a body wrapped in `IInterface`), `testGetThreadFactory`, `testSetThreadFactory`,
  `testSetThreadFactoryNull`, `testFailingThreadFactory`,
  `testConstructorNullPointerException3` / `8` (making a pool does not take a thread factory; changing the factory on this side needs another entry),
  `testConstructorNullPointerException5` / `7` (it does not take a rejection handler; the default is Abort),
  ~~`testIsTerminating`~~ (**`IExecutorService::IsTerminating` was added on 2026-10-23, see the note at the end**),
  `testBeforeAfter` / `testTerminated`
  (`beforeExecute` / `afterExecute` / `terminated` are hooks left for subclasses, and this side has no subclassing),
  and a few constructor combinations starting at `testConstructor11` that take a thread factory or a handler.
- **The contract differs** (recorded, not changed): in `testCastNewSingleThreadExecutor`, in Java
  what `newSingleThreadExecutor` hands back is a `DelegatedExecutorService` wrapped in a layer, which cannot be cast to
  `ThreadPoolExecutor`, while what this side hands back is `CThreadPoolExecutor` itself, which can Probe to
  `IThreadPoolExecutor` and change the size — that is, "only one thread" is a promise of the wrapper on the Java side,
  and on this side it is only the number given when the pool is made. This one should not have its implementation changed in order to line up (the change would be to make a wrapper class),
  and it is recorded here as it is.

  (The original text here also wrote "`testShutdownNow`: in Java it interrupts the body that is running, and this side only takes away what is left in the queue"
  — that sentence **is already out of date**: after `6ae065e7` replaced the worker threads with the runtime's `Thread`,
  `ShutdownNow()` does `Interrupt()` one by one, and a body that is running and looks at the flag is ended.)

**`ExecutorsTest.java` (32)**: the three factories (`newFixedThreadPool` /
`newSingleThreadExecutor` / `newCachedThreadPool`) have all been used in the existing cases of the executor directory,
and 4 original methods are held by them: `testNewFixedThreadPool1` (three pieces handed over in a row all run),
`testNewFixedThreadPool4` (`0` answers IAE, and the case also has `-1`),
`testNewSingleThreadExecutor1` (one thread, running in the order they were handed over),
`testNewCachedThreadPool1` (a pool that keeps no threads, three pieces running together). The other 28 are `Callable`,
a thread factory, a privileged block, a scheduled pool, and `unconfigurable*`, none of which has a counterpart on this side.

**This round caught no defect**: the 5 new cases are green both before and after the change (what they pin down are boundaries the existing implementation was already right about),
and the place `testInterruptEndsTheWait` even lines up on "what is interrupted is the wait, not the body".

### 4.34 42 files that had never been registered by name: each given a destination (2026-11-01)

The table in §3 and the "rest" in §5 add up, but 42 files **were never named from start to finish** (zero
rows in the table). This section registers them one by one, and gives a destination in three groups; after this, every one of the 93 files has a name that can be looked up.

**A. No corresponding implementation, not migrated (22 files, 823 methods)**:

| File | Methods | What is missing |
|---|---|---|
| `ForkJoinPoolTest` / `ForkJoinPool8Test` | 47 / 68 | the ForkJoin framework |
| `ForkJoinTaskTest` | 73 | same as above |
| `RecursiveActionTest` / `RecursiveTaskTest` | 50 / 44 | same as above |
| `CountedCompleterTest` | 85 | same as above |
| `AbstractQueuedSynchronizerTest` / `AbstractQueuedLongSynchronizerTest` | 64 / 64 | AQS |
| `AtomicIntegerFieldUpdaterTest` / `AtomicLongFieldUpdaterTest` / `AtomicReferenceFieldUpdaterTest` | 19 / 19 / 12 | reflective field updaters |
| `LongAccumulatorTest` / `DoubleAccumulatorTest` | 10 / 10 | an Accumulator with a function (only Adder; `atomic/longadder` and `atomic/doubleadder` already cover it) |
| `ScheduledExecutorTest` / `ScheduledExecutorSubclassTest` | 59 / 58 | a scheduled executor (`IDelayed` has the foundation, and there is no scheduler thread) |
| `ExecutorCompletionServiceTest` | 10 | no coclass |
| `FutureTaskTest` | 26 | no `CFutureTask` coclass; the Future face (Submit / Get with and without a time / interrupt / isDone / cancel) is held by the executor directory (§4.33) |
| `AbstractExecutorServiceTest` | 34 | an abstract class with no counterpart; the interface face is covered by the cases of `CThreadPoolExecutor` |
| `ConcurrentSkipListSubSetTest` | 64 | the skip-list interface has no HeadMap / TailMap / SubMap window (the cdl has only FirstKey / LastKey); the main class's 60-line reference table has already been asked through |
| `Collection8Test` | 3 | `removeIf` / stream methods; the tree has no Stream |
| `SystemTest` / `ThreadTest` | 2 / 2 | asks nanoTime monotonicity and uniqueness of thread ids, which is not the business of a corresponding class |

**B. Already covered by another route (6 files, 307 methods)**: COMO has implementations of these classes, and the cases go by the
harmony / reference-table route, and are not migrated again in this jsr166 account:

| File | Methods | Where it is covered |
|---|---|---|
| `ArrayDequeTest` | 60 | `util/arraydeque` (16 cases + a reference table) |
| `PriorityQueueTest` | 35 | `util/priorityqueue` (17 cases, the PQ65 reference oracle) |
| `TreeMapTest` / `TreeSetTest` | 44 / 41 | `util/treemap` (43 cases) / `util/treeset` (20 cases), the and15 reference oracle |
| `TreeSubMapTest` / `TreeSubSetTest` | 63 / 64 | TreeMap's window views: the `TreeMapExtendTest` family (main list §6.107) and the treeset window cases |

**C. Zero-method variants (12 files)**: they have no `public void test` method of their own, and reuse
the main test class with a parameter changed in the constructor:

- `ArrayBlockingQueueFairTest` / `ArrayBlockingQueueNonFairTest` — ABQ has no fair flag
  (the constructor has only the capacity), and neither variant is migrated; the main file ABQ49 already covers it.
- `LinkedBlockingDequeBoundedTest` / `LinkedBlockingDequeUnboundedTest` — LBD44 already asks
  bounded / unbounded each.
- `LinkedBlockingQueueBoundedTest` / `LinkedBlockingQueueUnboundedTest` — the same
  implementation as ABQ, and the `blockingqueue` directory already covers it.
- `LinkedTransferQueueBlockingQueueTest` / `LinkedTransferQueueCollectionTest` —
  LTQ57/58 already cover it (the two tables already ask the BlockingQueue face and the Collection face separately).
- `PriorityBlockingQueueGenericTest` (makes a heap with a self-made Comparator) /
  `PriorityBlockingQueueInitialCapacityTest` (made with a capacity) — recorded in batch sixty-four: the constructors are only
  `()` and `(ICollection*)`, and neither is migrated.
- `SynchronousQueueFairTest` / `SynchronousQueueNotFairTest` — SQ50's table already asks
  fair and not fair once each.

Two more that are not tests: `JSR166TestCase` (the base class) and `CollectionImplementation` (an interface).

**Account check**: 93 files = 51 already registered in the §3 table + 42 in this section. This section adds no cases, and does not move any one
out of "the other 54 files" — the 6 of group B were never named in this jsr166 account to begin with,
and their cases are in the harmony account (`android_tests_migration.md`).


## 5. Directories still to be handled

Ordered by "what can still be done":

**The part of jsr166 that does not depend on new facilities is already done.** Only one not applicable remains:

1. **`Collection8Test.java` (2)**: neither `removeIf` nor `parallelStream` applies (this
   tree has no Stream).

The other 54 files (1959 methods): COMO has no corresponding implementation, recorded as not applicable. A few blocks inside are ones that **need
facilities filled in first** before migration can even be talked about, and the cost is not on the same scale as the earlier batches, so they are listed here on their own: `ScheduledExecutorService`
(now that there is `IDelayed`, the foundation of the delayed-task-queue half is in place), `ForkJoinPool`, `CompletableFuture`.

(After moving, round by round, the classes that can be lined up out of it, the "rest" row was recomputed from the table row by row: 1439 + 1959 = 3398.
The previously written 74 files / 2782 methods and the 49 / 1639 in the §3 table say the same thing and yet do not add up —
this round takes the row-by-row figures, and moved `ThreadPoolExecutorTest.java` (104, migrated 49) and
`ExecutorsTest.java` (32, migrated 4) out of "the rest" and into the table.)

## 6. Defects found and fixed this round

All of them are in `libcore/src/como/util/concurrent/ConcurrentHashMap.cpp`.
Every one has a before-the-change comparison: the HEAD version of that file was swapped back and `libcore` rebuilt (`make -j16 libcore`
+ `cp $OUT_PATH/libcore/src/libcore.so $BIN_PATH/libcore.so`), and then the corresponding case was run.

| # | Where | The fault | Before | After |
|---|---|---|---|---|
| 1 | `Get(key, value)` | A null key is not refused. This table never holds a null key, so "answers that this key is not there" looks like the truth, and hides the caller's mistake; `IConcurrentHashMap.cdl` itself writes that the answer should be `E_NULL_POINTER_EXCEPTION` | `map->Get(nullptr, v)` answers `NOERROR` (0x0) | answers `E_NULL_POINTER_EXCEPTION` (0x8001000a), and the table was not changed |
| 2 | `Remove(key, value, result)` | `value == nullptr` is handled only when the caller asks for the answer; when it does not ask, it goes straight on — `ReplaceNode` has no value to compare, **deletes this pair unconditionally**, and then writes the answer into the pointer the caller did not give | the process dies (write to address 0) | answers `NOERROR`, and the pair is still there |
| 3 | `Constructor(IMap* m)` | the answer of `PutAll(m)` is thrown away, and the function always answers `NOERROR` | `CConcurrentHashMap::New(nullptr, …)` answers `NOERROR` (0x0), and hands back an empty table | answers `E_NULL_POINTER_EXCEPTION` |
| 4 | `KeySetView::ToArray(iid, objs)` | throws away the interface the caller asked for, and turns to call the version that does not take an interface — in the same class `EntrySetView::ToArray(iid,…)` forwards honestly, and only here is it dropped | 5 keys in the key set asked for `IID_ICharSequence`, and what came back was 5 non-empty keys themselves (5 failures) | answers 5 empties (the keys do not answer this interface), and when `IID_IInteger` is asked it answers the keys themselves |
| 5 | `CollectionView::ContainsAll(c, result)` | does not check that `c` is null, and goes straight to walking it; the two neighbors of the same kind, `RemoveAll` / `RetainAll`, both check | the process dies (calling `GetIterator` on a null pointer) | all three views (key set / value set / entry set) answer `E_NULL_POINTER_EXCEPTION`, and the table was not changed |

Item 4 was checked sideways: among the overrides of `ToArray(iid, …)` in the whole tree, only this one place drops `iid`
(the matches in `AbstractSet` / `AbstractList` / `HashSet` / `Collections`
are all the overload **without iid** forwarding, which is right). Item 5 was checked sideways:
`ConcurrentLinkedQueue` goes through `AbstractCollection::ContainsAll`, which already checks.

### 6.0 One honest sentence: not every batch digs out a defect

In batch nineteen and batch twenty, each has a batch that **fixed nothing**: batch nineteen fixed the interrupt of `BlockingQueue`,
and batch twenty (`TimeUnitTest`, see §4.12), after checking 637 conversion values and three interrupt semantics, has `CTimeUnit` the same as the JDK
value by value. Each of the two batches also has suspicions the data rejected (batch nineteen, two: a negative timeout, the upper bound of a drain; batch twenty
has none). It is recorded here so that "this batch did not change `libcore/src`" does not look like nothing was done.

### 6.1 A later round: `AbstractQueue` and `AbstractMap::SimpleEntry`

| # | Where | The fault | Before | After |
|---|---|---|---|---|
| 1 | `AbstractQueue::Add` (`AbstractQueue.cpp`) | throws away `Offer`'s answer, and goes off to read a flag it never wrote | `Add(nullptr)` answers `E_ILLEGAL_STATE_EXCEPTION` and logs one "Queue full"; the batch with a null element inside `AddAll` therefore does not report an error either | answers `E_NULL_POINTER_EXCEPTION`, the same as what `Offer` itself answers; `AddAll` then answers the same error |
| 2 | `AbstractMap::SimpleEntry::SetValue` (`AbstractMap.cpp`) | `VALIDATE_NOT_NULL(value)` refuses a null value | `SetValue(nullptr)` answers `E_POINTER_NULL_EXCEPTION` (0x8000000e) | accepted the way Java does: the value becomes null, and the original value is answered back |

Both are the same kind of fault, "the callee has already answered an error, and this layer replaces it with an answer it made up", and the fix is also
the same sentence: let the callee's answer stand (`FAIL_RETURN`). Item 1 has a before-the-change comparison (2 cases red), and item 2 has one
(1 case red); the three of the same shape, `Remove` / `Element` / `Clear`, were changed along with them, but the tree has no queue that can make
`Poll` / `Peek` fail, so there is no comparison, and it is recorded as it is.

### 6.2 Another round: the interrupt of `BlockingQueue`

| # | Where | The fault | Before | After |
|---|---|---|---|---|
| 1 | `BlockingQueue::PutIn` / `BlockingQueue::TakeOut` (`BlockingQueue.cpp`) | the interrupt is asked only inside the waiting loop, so when the queue has something, or still has room to put, the four calls that can wait take and put as usual | `Take`, under "thread already interrupted + one element in the queue", answers `NOERROR` (0x0) and takes the element away; `Put`, when there is an empty slot, puts the thing in; timed `Poll`/`Offer` do the same | all four calls ask about the interrupt first, answer `E_INTERRUPTED_EXCEPTION`, and nothing was taken away and nothing was put in; untimed `Offer`/`Poll` are still not ended by an interrupt |

Mutation comparison (the wrong behavior put back and `libcore` rebuilt, the same machine): removing "ask about the interrupt first" →
`WhatAnInterruptEnds` red; making untimed `Offer` also able to be ended by an interrupt → the same case red (what it holds
is exactly "these two calls should not be ended"); changing a wait that was given a time into not waiting → `WhatAWaitThatIsGivenATimeDoes`
red. The two mutations recorded above as "cannot be seen" were each run once too, and recorded as they are.

### 6.3 Along with the same batch: who answers what after a `CyclicBarrier` timeout

In the full-suite regression `testCyclicBarrier` went red once (`ATimeThatRunsOutBreaksTheRoundForEverybody`,
and a hand run was 6/6 all passing — the typical occasional one under load). Following it down, it turned out not to be occasional: **both answers were pressed onto
the same assertion**.

The JDK reference values (`/home/xilong/hd8t/tmp/jprobe/St13.java`, three parties, and the third never comes):
**exactly one** waiter gets `TimeoutException`, and the rest get `BrokenBarrierException` — 300 rounds,
once each at 1 ms and 200 ms, and every round is like that. The reason is in Java's `dowait`: it first asks whether this generation is broken
(`if (g.broken) throw new BrokenBarrierException()`), and then asks whether the time is up
(`if (timed && nanos <= 0) { breakBarrier(); throw TimeoutException(); }`). So the first one
to wake finds it is not broken, breaks it itself, and answers Timeout; the rest, when they wake, find that generation already broken, and answer Broken.

COMO used to, on the branch "its own `wait_until` reached the time", directly `BreakThisRound()` and answer
`E_TIMEOUT_EXCEPTION`, **without asking whether this round had already been broken by someone else** — so the two waiters **both** answered
`E_TIMEOUT_EXCEPTION` (measured before the change, `howManyRanOut = 2`). This is not only different from Java; it cannot
be answered on purpose at all: who wakes first is not something anyone can say, so the original case (asserting that both are TIMEOUT) is green under a normal
load and occasionally red under load.

The fix is one sentence: after the time is up, first look at whether this round is broken, and if it is broken answer `E_BROKEN_BARRIER_EXCEPTION`, and only if it is not broken break
it and answer `E_TIMEOUT_EXCEPTION`. The case was changed along with it to that Java shape: exactly one TIMEOUT, and the rest
BROKEN. After the change, 10 runs in a row were 6/6, and before the change it is necessarily red. Mutations in both directions were run: removing the newly added sentence →
`howManyRanOut = 2` red; the other way, always answering BROKEN → red (that round was never broken, and `IsBroken` answers false).

### 6.4 Another round: `CSemaphore` taking out of a semaphore that is in debt

| # | Where | The fault | Before | After |
|---|---|---|---|---|
| 1 | `Semaphore::ReducePermits` (`Semaphore.cpp`) | it only checked "what is taken away is not negative", and did not check the lower bound — `mPermits -= reduction` goes past the lower bound of `Integer` and wraps around to the positive end | `NewSemaphore(-2)->ReducePermits(MAX_VALUE)` answers `NOERROR` (0x0), and `AvailablePermits` is **2147483647** from then on: one that owed 2 became one holding 2.1 billion | answers `E_ILLEGAL_ARGUMENT_EXCEPTION`, and the permit count does not change (still -2) |

The JDK reference value (`sem38.txt`): `n:-2;rd:2147483647;av` → `-,-,!Error,-2,` — Java here
throws `Error("Permit count underflow")`, and not one number moves. This library has no Error kind of answer, so
what it answers is the same refusal it answers for any number it will not accept (`E_ILLEGAL_ARGUMENT_EXCEPTION`), and what matters is
**not one number moves**. The upper bound at the `Release` end already had a check (Java throws Error there too), and this round took it
into the same case, holding each of the two ends once.

Before-the-change comparison (after `git checkout -- Semaphore.cpp` and rebuilding `libcore`, running alone
`SemaphoreTest.WhatIsRefusedWhenTheCountWouldNotFitEitherWay`): two places red —
one is that what should be refused was not refused (`NOERROR` rather than `E_ILLEGAL_ARGUMENT_EXCEPTION`),
and one is that `AvailablePermits` answers `2147483647` when it should be `-2`; after the change, 2/2.
The case also holds "when it owes one, taking away the most that can be taken still answers successfully" (`-1` → `MIN_VALUE`),
which is the side on which the lower-bound check must not be written too wide.

### 6.5 Another round: three places in `CCyclicBarrier`

| # | Where | The fault | Before | After |
|---|---|---|---|---|
| 1 | `CyclicBarrier::WaitFor` (`CyclicBarrier.cpp`) | "how much time was given" and "how long to wait" are the same number speaking, and only `0 == nanos` counts as "ask once", so **a time that is less than none (a negative) falls into the "wait forever" branch** — while `ICyclicBarrier` itself writes "a time that is not positive is not an error and does not wait: ask once on the spot" | `Await(-5, milliseconds)` on a two-party barrier **waits forever** (the process is killed by the 150 s timeout, rc=124) | answers `E_TIMEOUT_EXCEPTION` and breaks this round, the same as Java (`n:2;w:-5;b;c` → `-,!TimeoutException,true,0,`) |
| 2 | `CyclicBarrier::BreakThisRound` | when a round is broken, "how many are still to come" is not sent back to the start; Java's `breakBarrier` is `count = parties` | after a round was not waited out, `GetNumberWaiting` answers **1** (`n:2;w:0;c` → `-,!TimeoutException,1,`) | answers **0**, the same as Java |
| 3 | `CyclicBarrier::WaitFor` | asks about the interrupt first, and then whether this round is broken; Java's `dowait` asks whether it is broken first (`if (g.broken) throw BrokenBarrierException`) and then looks at the interrupt | asking an already broken round while carrying an interrupt → answers `E_INTERRUPTED_EXCEPTION` and eats the interrupt (`n:2;w:0;i;ai;ic` → should be `-,!TimeoutException,-,!BrokenBarrierException,true,`) | answers `E_BROKEN_BARRIER_EXCEPTION`, and **the interrupt stays there** (Java leaves it too: `ic` answers `true`) |
| 4 | `CyclicBarrier::WaitFor` | when an interrupt arrives, **this round is not broken** — Java's `dowait` is `breakBarrier(); throw new InterruptedException()`, so what it breaks is the whole round, and every thread waiting on it is told "this round did not come off" | `n:2;i;ai;c;b` answers `-,!InterruptedException,0,false,` (Java is `…,true,`) — the one that was interrupted left, and the others are still kept in the dark and wait on | an interrupt arriving is `BreakThisRound()` at once; taking this sentence out is mutation group 11, and 3 lines turned red |

Before-the-change comparison (`git checkout -- CyclicBarrier.cpp CyclicBarrier.h` and rebuilding `libcore`):
2 places red in the table ("how many are waiting", 1 should be 0), and the negative-time case stays in the wait and cannot come out; after the change, 9/9.
While changing item 1, **it was stepped on once**: writing "not positive" as `nanos <= 0` also treats "no time was given at all"
(an ordinary `Await` passes -1 to mean wait forever) as "ask once", and four existing cases went red on the spot — "a time was given"
and "how long to wait" have been split into two parameters (`WaitFor(interruptible, timed, nanos, index)`).

### 6.6 Another round: two more places of the same family of defect (`CCountDownLatch` and `CExchanger`)

After fixing that place in `CCyclicBarrier` (§6.5 item 1), every method in this concurrency package that "gives a time"
was looked at: **`BlockingQueue.cpp` (two places), `DelayQueue.cpp`, and `LinkedBlockingDeque.cpp`
(four places) are all `nanos > 0 ? nanos : 0`, clamping a time that is not positive to 0 first, so they were already
"ask once on the spot", and do not have this fault**; only three were not clamped:

| # | Where | Before | After |
|---|---|---|---|
| 1 | `CountDownLatch::WaitFor` (`CountDownLatch.cpp`) | `Await(-5, milliseconds, opened)` **waits forever** (the process is killed by the 120 s timeout, rc=124); the interface itself writes "a time that is not positive is not an error and does not wait" | answers `NOERROR` and `opened` is false, the same as Java (`n:1;w:-5` → `-,false`) |
| 2 | `Exchanger::Meet` (`Exchanger.cpp`) | `Exchange(x, -5, milliseconds, other)` **waits forever** (the same shape, rc=124); the CDL likewise writes "ask once on the spot" | answers `E_TIMEOUT_EXCEPTION`, the same as Java (`X40.java`: `w:-5` → `!TimeoutException`) |
| 3 | `CyclicBarrier::WaitFor` (`CyclicBarrier.cpp`) | same as §6.5 item 1 | answers `E_TIMEOUT_EXCEPTION` and breaks this round |

Before-the-change comparison (`git checkout --` those two/three files and rebuilding `libcore`): each of the two binaries stays in
the wait and cannot come out (rc=124); after the change, `testCountDownLatch` 11/11, `testExchanger` 7/7.
All 6 mutation groups turned red (`/home/xilong/hd8t/tmp/mut40.py`): a time that is less than none was waited on,
counting down did not count it closer, it keeps counting after it has already opened, it can be constructed even while holding less than none, opening does not notify the people
waiting, and asking whether it is open always answers that it is open.

### 6.7 Another round: the interrupt of `CReentrantLock`, and four diagnostic questions

The moment the reference table landed, two places were red, both of the kind **"which thing is asked first"**:

| # | Where | The fault | Before | After |
|---|---|---|---|---|
| 1 | `ReentrantLock::Take` (`ReentrantLock.cpp`; both `LockInterruptibly` and timed `TryLock` go through it) | **asks about the lock first, and the interrupt afterwards**: `n;i;li` gets the lock (Java answers `!InterruptedException`, and the lock is not taken at all); `n;l;i;w:50` gets it the same way (the reentrant path included) | move `if (interruptible && Thread::Interrupted())` to before the path "the one holding it may take it once more"; Java is this order too: ask about the interrupt first, then whether it can be taken, and the three situations — the lock empty, someone else holding it, oneself holding it — all answer the interrupt first | `n;i;li` → `!InterruptedException` and `IsLocked` is false; `n;l;i;w:50` → the same, and the hold count is as it was |
| 2 | `Condition::Await` / `AwaitNanos` / `Await(time)` | **asks "are you holding this lock" first, and the interrupt afterwards**: `n;c;i;a` answers `IllegalMonitorStateException` (Java answers `!InterruptedException`); even "the time is not positive" is placed after the interrupt (`n;c;i;at:50` the same) | one sentence added at each of the three entries: ask about the interrupt first, then the lock, and only then answer "a time that is less than none does not wait" | `n;c;i;a`, `n;c;i;at:50`, and `n;c;i;an:0` all three answer `!InterruptedException`, the same character by character as the reference values |

Before-the-change comparison (`git checkout --` that one file and rebuilding `libcore`): 6 lines red among the 61 lines of the reference table,
exactly the six lines above; after the change, 61/61.

**Four questions filled in along the way** (Java has them, and `ILock` did not; this round they were written into
`libcore/cdl/como/util/concurrent/locks/ILock.cdl`): `IsLocked`, `HasWaiters`,
`GetWaitQueueLength`, `HasQueuedThread`. Adding an interface means the other four implementers of `ILock`
have to be filled in together — the read-lock/write-lock views of `ReentrantReadWriteLock` and the two views of `StampedLock`:

- The read-lock view: `IsLocked` answers "someone is holding the read lock"; it cannot make a condition (`NewCondition` already
  refuses), so **any** condition is not its, and `HasWaiters`/`GetWaitQueueLength` always answer
  `IllegalArgumentException`.
- The write-lock view: `HasWaiters`/`GetWaitQueueLength` recognize the condition it made itself, a condition of another lock answers
  `IllegalArgumentException`, and not holding the lock answers `IllegalMonitorStateException`.
- The two views of `StampedLock`: it likewise cannot make a condition, and both questions are always `IllegalArgumentException`;
  `IsLocked` answers `IsReadLocked` / `IsWriteLocked` respectively.
- `HasQueuedThread` has to recognize "which thread is waiting", so all three wait queues started recording thread ids
  (`ReentrantLock`'s `mQueuedIds`, `ReentrantReadWriteLock`'s `ReadWriteWaiter`
  gained `mThreadId`, and `StampedLock` gained `mWaitingIds`); taking the thread id is placed in
  `Helpers::IdOfTheThreadThatAsks`, remembered on one ask, and shared by the three locks.

**11 mutation groups, 10 groups turned red** (`/home/xilong/hd8t/tmp/mut41.py` and `mut41b.py`):
the interrupt check of each of the three entries removed at one place, the one before taking the lock, the one interrupted while waiting, `IsLocked` always answering
no lock, `HasWaiters` not looking at whether the condition is there, `HasWaiters` not looking at who holds the lock, `HasQueuedThread`
always answering nobody waiting, `awaitUninterruptibly` changed so that it can be broken by an interrupt, the wait queue no longer recording the thread id.

**One group does not turn red, and it is an equivalent mutation, not a case that was not written far enough**: after removing the sentence at the start of `Condition::WaitFor`,
"the interrupt comes before the wait", all 17 cases are green — because the three entries (`Await` / `AwaitNanos` /
`Await(time)`) have already asked about the interrupt once before calling it, and that sentence can only block "at the moment of entering the wait
someone interrupts" while the entry is already blocking in front; an interrupt that comes during the wait is handled by the sentence in the `WaitFor` loop.
Leaving it is not wrong, but it has no observable difference, and it is not claimed that a case holds it.

### 6.8 Another round: three places in `CReentrantReadWriteLock`, two of the same family as ReentrantLock

The moment the reference table landed, two places were red, plus one existing assertion that was changed, all of the kind **"which thing is asked first"**:

| # | Where | The fault | Before | After |
|---|---|---|---|---|
| 1 | `LockForWriting::NewCondition` (`ReentrantReadWriteLock.cpp`) | **making a condition requires the write lock to be held first**: `p:n;w:c;w:hc` answers `!IllegalMonitorStateException` | Java's `WriteLock.newCondition` asks nothing — a condition is made **for** this lock, not taken out of it; what really asks who holds the lock is waiting and waking | `p:n;w:c;w:hc` → `-,-,0`, the same character by character as the reference values |
| 2 | `WriteCondition::Await` / `Await(time)` | **asks "are you holding the write lock" first, and the interrupt afterwards**: `p:n;i;w:c;w:a`, `p:n;i;w:c;w:at:50`, and `p:n;i;w:l;w:c;w:at:0` all three answer `IllegalMonitorStateException` (Java answers `!InterruptedException`) | one sentence added at each of the two entries: ask about the interrupt first, then the lock, and only then answer "only a time that is more than none waits" (the same order as those two places on ReentrantLock in §6.7) | all three answer `!InterruptedException`, the same character by character as the reference values |

**One existing assertion was changed (already disclosed)**: the existing case
`WhatIsWaitedForOnAConditionOfTheWriteLock` writes "a thread that is not holding the write lock cannot make a condition",
locking exactly `E_ILLEGAL_MONITOR_STATE_EXCEPTION`, and that sentence follows this side's behavior at the time, not Java's.
It was changed to assert "a condition can be made even when the lock is not held (Java is the same)".

**The four questions batch forty-one added to `ILock` got reference values on this pair** (`IsLocked` / `HasWaiters` /
`GetWaitQueueLength` / `HasQueuedThread`): the four answers of the write lock are the same as the reference values line by line; the four of the read lock
are held by `WhatTheLockThatIsReadWithSaysOfItself` against the pair — it cannot make a condition, so
**any** condition (even the one the write lock of the same pair made) is not its, and both questions are always
`IllegalArgumentException`.

**All 13 mutation groups turned red** (`/home/xilong/hd8t/tmp/mut42.py`): the write lock making a condition asks again who holds the lock,
the interrupt check of each of the two entries removed at one place, the read lock's `IsLocked` always answering no lock, the read lock's `HasWaiters` not looking at whether the condition is
there, the read lock's `HasWaiters` changed to answer nobody waiting, `ConditionOfThisPair` not looking at whether the condition is there, `HasWaiters`
not looking at who holds the lock, the write lock's `IsLocked` always answering locked, `HasQueuedThread` always answering nobody waiting, the wait queue no longer
recording the thread id, the interrupt check before taking the lock moved to after taking a ticket, the fair pair no longer caring who has waited the longest.

**One group needs the case laid down first**: after the first group (the write lock making a condition requiring the lock to be held again) was changed in, the line in the table-driven case
"making the condition is refused, and then going on to wait for it" got a null pointer — a process segmentation fault rather than a red assertion. The interpreter was given
one sentence: waiting for a condition when it is not there is `NullPointerException` (`null.await()` on the Java side is also
this answer), and then this group turned red honestly too.

### 6.9 Another round: one place in `CStampedLock`, the third of the same family as the previous three batches

The moment the reference table landed, 9 lines were red, all **the same thing**:

| # | Where | The fault | Before | After |
|---|---|---|---|---|
| 1 | `StampedLock::WaitUntilItMayBeTaken` (`StampedLock.cpp`) | **tries to take it first, and asks about the interrupt only when it cannot**: `n;i;wli:1`, `n;i;rli:1`, `n;i;twt:1:0`, `n;i;trt:1:0`, and `li` and timed `t` on the two views, 9 lines in all, answer "it was done" (Java answers `!InterruptedException`) | Java asks about the interrupt **before taking**: even "only a glance" (time 0) asks first, and even already holding the read lock and then asking for the write lock asks first; `WriteLock` / `ReadLock`, the two that do not declare they can be interrupted, ignore it altogether | all 9 lines the same character by character as the reference values |

The fix is the same sentence as the three places in §6.7 and §6.8: move
`if (interruptible && Thread::Interrupted())` from **inside the loop** to **before the loop** — this time, moving it
covers five entries at once (`WriteLockInterruptibly` / `ReadLockInterruptibly` /
the two timed `Try*` / `LockInterruptibly` and timed `TryLock` on the two views), because they
all enter from this one place. **Only the entries that declare `interruptible` ask, and the ones that do not declare it (the two `Lock`s, and the two
untimed `TryLock`s) do not ask at all**, which is exactly the same as Java.

Nothing else was caught: the remaining 72 of the 81 lines are the same, line by line, including the two counter-intuitive facts above (moving up is allowed, and an optimistic read
looks only at the write-lock bit). **The four new questions on the views (`IsLocked` / `HasWaiters` /
`GetWaitQueueLength` / `HasQueuedThread`) got cases in this batch**: the first two are held by the reference table, and
the last two are held by the two multithreaded cases above (Java has no corresponding question, and what is held is consistency).

**All 13 mutation groups turned red** (`/home/xilong/hd8t/tmp/mut43.py`): the interrupt check before the loop removed,
moved back into the loop, the two views' `HasWaiters` not looking at whether the condition is there, the two views' `HasWaiters` changed to answer
nobody waiting, `GetWaitQueueLength` not looking at whether the condition is there, the read view's `IsLocked` answered as "whether anyone is writing",
`GetHoldCount` answered as "how many times in all" rather than "how many times this thread", `IsHeldByCurrentThread` always answering true,
`HasQueuedThread` always answering nobody waiting, the wait queue no longer recording the thread id, the two views starting to make conditions, an optimistic read still
answerable while the write lock is held, `Validate` always answering that it counts.

**One group needs one sentence added to the case first**: the group "`IsHeldByCurrentThread` always answers true" was all green the first time — the case
only asserted "it answers true while held", and had no sentence asserting "it answers false while not held". After that was added, it turned red.

### 6.10 This round: `CLinkedBlockingDeque`, **no defect caught**

The moment the reference table landed, 3 of the 81 lines were red; two are **the generator's own mistakes**, and one is real:

| # | Where | The fault | After |
|---|---|---|---|
| 1 | the generator (not the implementation) | `ThingIn` takes "after the last colon", so `ot:1:0` got the element as the time, that 0 | the step that carries two numbers is parsed on its own (the element is the first, the time is the last) |
| 2 | the generator (not the implementation) | `n:K` throws away `New`'s answer: when the capacity is not positive, `CLinkedBlockingDeque::New` refuses, and I only saw "the pointer handed back is empty", and always answered NPE | the constructing step answers `New`'s ECode as it is, and Java answers `!IllegalArgumentException` |
| 3 | same as above | asking it again after it cannot be constructed: this side is a null pointer, Java is NPE — what is wanted is the same answer, not a crash | the interpreter adds one sentence, "answer NPE when there is no deque to ask" |

After the change, **81/81 the same, line by line, and not one defect**: answering `IllegalStateException` when full, `NoSuchElementException` when empty, null refused in every case, a capacity that is not positive refused, `drainTo` of at most 0 moving not one, a timed question asking about the interrupt first, and each of the two ends being its own end — all right.

**13 mutation groups, 10 turned red (2 of them are "runs forever": after removing the interrupt check of put-in/take-out, an empty
`take` and a full `put` never have anyone come to wake them), 3 groups equivalent** (`/home/xilong/hd8t/tmp/mut44.py`):

- `OfferFirst` not looking at null — **equivalent**, because `PutInAt` underneath has already looked once on the way in;
- not waking the one waiting for room after taking out — **equivalent**, because the one waiting wakes once per slice and looks again itself, and waking
  only lets it know sooner;
- `drainTo` of at most 0 changed to draw as usual — **equivalent**, because the loop condition `drained < maxElements` itself
  blocks it.

The 10 groups that turned red: `Add` when full no longer answers ISE, `Element` when empty no longer answers NSEE, a capacity that is not positive is constructed anyway,
put-in/take-out no longer ask about the interrupt (one group each), `RemoveFirstOccurrence` changed to go from back to front, the room left no longer counts
how many are held, `Contains` changed to compare pointers, `Pop` changed to take from the tail, one walk changed to walk from the tail to the head.

### 6.11 This round: `CDelayQueue`, one "who is asked first" fixed

The moment the reference table landed, 3 of the 62 lines were red, all **the same thing** (62/62 after the change):

| # | Where | The fault | After |
|---|---|---|---|
| 1 | `DelayQueue::TakeOut` | the interrupt check is inside the loop, so `take()`, when **the queue already has something that has come due**, takes it away first and does not ask about the interrupt at all; Java is "ask on the way in" (its `take()` and `poll(timeout)` go through `lock.lockInterruptibly()`) | the check was moved to before the loop, and one place covers both entries, `take()` and `poll(time)` |
| 2 | same as above | `poll(0)` likewise takes it away first → answers 1 rather than `!InterruptedException` | same as above |
| 3 | `DelayQueue::Poll()` (no argument) | the `interruptible` it passes to `TakeOut` is **true**, while Java's `poll()` goes through `lock.lock()` and **does not ask about the interrupt at all** | changed to false |

The fix touches only two places: one "ask about the interrupt on the way in" added before the `TakeOut` loop, and that parameter of `Poll()`. **The check inside the loop
has to stay** (an interrupt that comes during the wait is handled by it). `Remove()` (no argument) goes through `Poll()`, so along the way it also agrees with Java
(an empty queue answers `NoSuchElementException`, and the interrupt is ignored).

**One "mistake of the test itself" that is not a defect** (a round wasted, worth recording): the reference side uses `isInterrupted()`, which **does not clear the flag**,
and the interpreter on this side uses `Thread::Interrupted()`, which **does clear the flag**, so the second `ic` in the same spec answers false.

**13 mutation groups, 12 not green (2 of them are "does not finish": `DelayOf` always answers already come due, and a negative time is not clamped to 0),
1 group equivalent** (`/home/xilong/hd8t/tmp/mut45.py`). The equivalent group is "the come-due criterion `delay <= 0` changed to
`delay < 0`" — **at nanosecond precision there is no "comes due at exactly this instant" that can be constructed stably**, the two sides answer exactly the same, and it is
truly equivalent, not a case that was not written far enough.

The 11 groups that turned red: not asking about the interrupt on the way in, `poll()` changed to mind the interrupt, `peek()` always answering none, `drainTo` drawing what has not come due,
the room left answering 0, `contains` and `remove` changed to compare pointers, the heap's sift-up and sift-down each reversing direction once, null no longer refused.

### 6.12 This round: `CPriorityBlockingQueue`, one "the order it was laid in" fixed

The moment the reference table landed, 3 of the 67 lines were red, all **the same thing** (67/67 after the change): **a queue constructed from a collection
has the wrong order laid out inside**. Java lays the whole batch into the array and then `heapify()` (sift down from `n/2 - 1` downward), and this side is
`LetIn` one by one (sift up one by one). **The heap top has been right all along, so the existing 12 cases were never red even once** — only `toArray()`
and `iterator()` can see it. The fix: lay the whole batch in, then `SiftDown` from the middle downward (one place, only in the constructor).

**14 mutation groups, 13 not green, 1 equivalent** (`/home/xilong/hd8t/tmp/mut46.py`, supports `python3 mut46.py
<substring of the group name>` to run only one group). **The equivalent group is "heapify built from the last one upward rather than from the middle downward"** — the bottom
half are leaves to begin with, and one step of sinking does not move them, so the array is the same character by character; it is truly equivalent, not a case that was not written far enough. Of the 13 not green,
two groups are **segmentation faults** (after the question "can it be compared" is removed, a null pointer is used as `IComparable`), and the rest that turned red are:
the constructor changed back to putting in one by one, the heap's sift-up and sift-down each reversing direction once, null no longer refused, `peek()` always answering none, the room left
answering 0, `contains` and `remove` changed to compare pointers, `drainTo` drawing the heap tail, not asking about the interrupt on the way in, `poll()` changed to mind the interrupt.

### 6.13 This round: `CCopyOnWriteArrayList`, one "answer empty first, or answer speaks-past-the-end first" fixed

The moment the reference table landed, 1 of the 76 lines was red (76/76 after the change): **putting a whole batch into a place that speaks past the end, this side answers
"this batch is empty" first**. Java's `addAll(int, Collection)` **checks the index first**, and only then judges empty; this side's
`AddAll(index, c, changed)` wrote the two sentences backwards. Only the one combination "index out of range + collection empty" can see it, and the existing 9 cases
were never red even once. The fix is to move the out-of-range sentence to before "if empty, answer false" (one place).

**All 13 mutation groups not green, and no equivalent mutation** (`/home/xilong/hd8t/tmp/mut47.py`, supports
`python3 mut47.py <substring of the group name>` to run only one group). **Five of them are segmentation faults**: `Add(int,e)` / `Get` / `Set` /
`RemoveAt` not checking the index (past the end of the vector), `Walk` not checking whether the collection is null, and **the walk walking the list itself rather than
the copy** (that copy is then `delete`d by the walk itself, and what is at the head of the list is a block someone else has already released). The eight groups that turned red are:
the place this batch changed, changed back; `addIfAbsent` and `addAllAbsent` no longer asking "is it in"; `SameThing` changed to compare only pointers;
the walk's `remove()` no longer refused; the criterion of `removeAll` reversed; `clear()` a no-op.

### 6.14 This round: `CCopyOnWriteArraySet`, 51 lines the same, line by line

**No defect caught**. This set is the layer on top of "one list": `Add` goes through `AddIfAbsent`, `AddAll` goes through
`AddAllAbsent` and answers "whether anything was really put in", and the other nine methods are forwarded directly — Java's `CopyOnWriteArraySet`
is written exactly this way, so the 51 lines do not differ by one line.

**All 13 mutation groups not green, and no equivalent mutation** (`/home/xilong/hd8t/tmp/mut48.py`, supports
`python3 mut48.py <substring of the group name>` to run only one group): `Add` not asking whether it is in, `AddAll` not asking whether it is in, "whether it was put in"
always answering true, the constructor changed to copy in as it is and not deduplicate, `remove` not really deleting, `removeAll` and `retainAll` swapped
(two groups), `clear` a no-op, `contains` always answering not in, `containsAll` always answering in, `GetSize` always answering 0,
`IsEmpty` always answering empty — 12 groups turned red, **1 group a segmentation fault** (`GetIterator` does not ask the list underneath for a walk, and what is handed back
is a walk that is not there, and the moment the case walks it, it dereferences a null pointer).

**One that would have been an equivalent mutation, and was therefore replaced**: taking out the explicitly written null check in `Constructor(ICollection*)`
is not an equivalent misjudgment — underneath, `AddAll(nullptr)` → `AddAllAbsent` → `Walk` answers NPE once more, and the two sides' answers are the
same (a defensive check, with another layer underneath). So that group was changed to "the constructor copies in as it is and does not deduplicate", and `nc:1,1,2` goes at once from
size 2 to 3 (turned red).

### 6.15 This round: `CArrayBlockingQueue`, "take it out" on the walk

**One real defect caught**: `BlockingQueue::Itr::Remove()` answers `UnsupportedOperationException`, while Java's
`ArrayBlockingQueue.Itr.remove()` **really takes that thing out of the queue**. 11 lines red among the 71 before the change, and not one of the existing 9 cases
was red; after the change, 71/71. **The other half of the same fault is `RemoveAll`/`RetainAll` answering true and yet not one moving** (they are exactly
"walk once + take away by the walk"), and fixing one place lines both families up together.

**13 mutation groups, 11 not green, 2 equivalent** (`/home/xilong/hd8t/tmp/mut49.py`, supports
`python3 mut49.py <substring of the group name>` to run only one group): 9 groups turned red, **2 groups segmentation faults** (the walk taking
it without remembering "the one just handed out" → out of range; `drainTo` not checking that the collection is null → null pointer). **Both equivalent groups were checked out as "there was no observable difference to begin with",
not a case that was not written far enough**: (1) removing the sentence `mNotFull.notify_all()` in `Remove(obj)` — the wait of this queue is
**`WaitASlice`: it waits only 1 millisecond at a time** (so that an interrupt can wake it) and then goes back to the loop and looks again, so not notifying is only discovered one millisecond
later; (2) removing the sentence "refuse null" in `Offer` — `PutIn` underneath has another layer on the way in (a defensive check, with another layer underneath,
the same family as that place in COWAS of batch forty-eight).

**One difference recorded and not changed**: Java's walk walks the queue itself, and this side walks the copy (those 4 `ik;iw` lines differ, written in
§4.25). Java's `Itr` holds indexes into the ring array, and this side is `std::deque`, whose indexes drift, so copying it over would line up only half.

### 6.16 This round: `CSynchronousQueue`, a queue that never holds a thing

**Three real defects caught** (3 lines red among the 45 before the change + 1 case red among the existing 11 + 1 self-written case red, 13/13 after the change):
"take it out" on the walk answers UOE while Java answers ISE; draining into itself is not refused (Java answers IAE, and **the same thing
is checked in the `BlockingQueue` family** — its own people disagreeing is, as usual, the fastest clue); "drained out without asking how many were
drained" is treated as NPE (Java uses a return value, here an out-parameter, this line did not go into the table, and a self-written case was written separately to hold both drains).

**One existing assertion was changed** (disclosed): `WhatIsAskedOfOneTheMomentItIsMade` locks exactly "remove on the walk answers
UOE".

**13 mutation groups, 12 not green, 1 equivalent** (`/home/xilong/hd8t/tmp/mut50.py`, supports
`python3 mut50.py <substring of the group name>`): 8 groups turned red, **4 groups are "runs forever"** (the walk lying that there is still a next,
putting "none" in no longer refused, and the negative time of offer/poll no longer clamped to 0 — the last two groups are exactly the same family of fault that batches thirty-eight through forty
fixed on three other classes, and this side was already right). **The equivalent group is removing the interrupt
check on the way into `Meet`: the sentence in the loop during the wait can still ask it, the same family as that place in `Condition::WaitFor` of batch forty-one** (the two places
hold the same thing with the same words, and taking out only one is made up by the other).

**One process lesson (stepped on this round, the second time)**: the baseline of a mutation script has to `make libcore` itself before running — after I
restored the source (`.after`) I did not rebuild, and in the first pass 12 of the 13 groups ran **the old .so**, the baseline itself
was 10/13, and the whole round was void. **After "restore the source" there must follow "rebuild + run the baseline once".**

### 6.17 This round: `CLinkedBlockingQueue`, the one that is the same implementation as ABQ

**No defect caught**: of 85 lines of reference values, 83 lines go into the table, the same, line by line. It is the other
coclass of the `BlockingQueue` that batch forty-nine changed (the whole of `CLinkedBlockingQueue.h` is one line, `Coclass(...), public BlockingQueue {}`),
and that place "take it out on the walk" takes effect on both classes together. This batch extended the criterion to this side (the 7 `irx` lines in the table:
walk one step and then take it away; Java answers the one that was walked to, and the queue has one fewer).

**All 13 mutation groups not green, and no equivalent mutation** (`/home/xilong/hd8t/tmp/mut51.py`, supports
`python3 mut51.py <substring of the group name>`): 9 groups turned red, **1 group a segmentation fault** (drainTo not checking "whether what is drained into is not there"
→ null pointer), **3 groups "runs forever"** (the negative time of offer/poll no longer clamped to 0 — exactly the same family of fault that batches thirty-eight through forty fixed on
three other classes, and this side was already `nanos > 0 ? nanos : 0`; and **drainTo no longer refusing
"drain into itself" → it calls take while holding its own lock, and so deadlocks itself** — that line was its protection to begin with).

**Two script pitfalls (both stepped on this round)**: (1) the same sentence `if (interruptible && Thread::Interrupted())` occurs four times in this
file, two of them indented by 8 spaces (inside the waiting loop), and an anchor written at 4 spaces can match only the two on the way in
— the index has to be counted by what was matched; (2) **after an anchor is changed, the old text of the next patch has to be written as the changed form** (my
second version of the patch matched nothing, silently, so that group stayed NOT APPLIED).

**Candidates for the next round**: `CThreadPoolExecutor` (9/104), `CConcurrentSkipListMap/Set` (the skiplist directory already has
tests), the bounded/unbounded two of `CLinkedBlockingDeque` (`LinkedBlockingDequeBoundedTest` /
`LinkedBlockingDequeUnboundedTest`, the same family as that `remainingCapacity` difference in §4.27).

### 6.18 This round: `CTimeUnit`, seven ways of counting time

**One defect caught**: `TimedWait` and `TimedJoin` ask "whom to wait on" first and "how long to wait" afterwards, while Java asks the time first
— see §4.28. Of 242 lines of reference values, 239 lines go into the table; 28 lines red before the change (`tjn:0` / `tjn:-1` / `twn:0` /
`twn:-1`, seven lines each: Java answers "nothing happened", and this side answers NPE), 239/239 after the change, and the existing 10 cases were never red even once.

**14 mutation groups, 13 not green, 1 equivalent** (`/home/xilong/hd8t/tmp/mut52.py`, supports
`python3 mut52.py <substring of the group name>`): 11 groups turned red (not clamping both ends → 8/11 and 6/11, rounding toward negative infinity → 6/11,
a non-positive of sleep/wait no longer answered on the spot → 9/11 each, what is waited on not being there no longer refused → 9/11, `GetName` off by one character → 9/11,
`ToString` changed to lowercase → 9/11, `GetUnit` answering the next one → 7/11, `Convert` reversed → 8/11, one second made a thousand
times smaller → 6/11), **1 group a segmentation fault** (`TimedJoin` no longer refusing a thread that is not there → null pointer), **1 group runs forever**
("a time to wait that is not positive still goes and waits" → those 14 `tjc` lines join the thread that is asking right now, and wait forever).

**Two lessons about mutations (both stepped on this round)**:

1. **A mutation that is all green is not necessarily a case that was not written far enough; it may also be that the table does not have that combination**. The group "a time to wait that is not positive still goes and waits"
   was 11/11 at first, because the 190-line table never had the combination "a real thread + a time that is not positive"
   — `tjn` had only asked `1` (the thread is not there, and it is refused before the time is asked). After adding `tjc` (join the thread that is asking
   right now, passing 0 and -1) it immediately became "runs forever". **When filling in a criterion for a branch of the kind "if it is not positive, do not wait", think through whether the other half of the parameters is blocked by a refusal of the layer in front.**
2. **The group "waiting on something that cannot be waited on is no longer refused" is a truly equivalent mutation, not a coverage gap**: the object in the table "nobody is holding
   its lock" is itself a `TimeUnit`, it inherits `SyncObject`, and **it itself is `ISynchronize`**,
   and after that check is removed, `SyncObject::Wait` underneath still answers `IllegalMonitorStateException` — there is another layer underneath ("a defensive check, with another layer underneath", met for the fourth time). The reference table cannot ask "an object that is not `ISynchronize`
   at all", because **in Java any object can be waited on**, and there is no such thing to ask.

**Candidates for the next round**: `CThreadPoolExecutor` (9/104), `CConcurrentSkipListMap` /
`CConcurrentSkipListSet` (the skiplist directory already has tests; jsr166's Map 60 / Set 41 / SubMap 92),
the bounded and unbounded two of `CLinkedBlockingDeque` (`LinkedBlockingDequeBoundedTest` /
`LinkedBlockingDequeUnboundedTest`, the same family as that `remainingCapacity` difference in §4.27).

### 6.19 This round: `CConcurrentSkipListMap` and `CConcurrentSkipListSet`

**Two defects caught** (see §4.29): the minimum and the maximum of an empty table should be refused rather than answering "none"; and at what moment "a key cannot say where it
stands" is refused — the root cause is **the direction of the comparison was reversed**. 58 lines of reference values, 13 lines red before the change (map 7: four lines of empty-table
`fk` / `lk`, one line of empty-table `gx`, two lines of `ckx` / `rmx` when the table has something; set 6: four lines of empty-table `sf` / `sl`,
two lines of `cox` / `rox` when the table has something), 58/58 after the change. `testSkipList` 8/8 (6 → 8).

**Two existing assertions were changed (disclosed)**: the two sentences in `WhatIsAskedOfOneTheMomentItIsMade` and
`TakingOutAndTakingAway`, "an empty table's `FirstKey` answers NOERROR and hands back a null pointer", lock exactly the answer that was
changed away, and they have been changed to `como::util::E_NO_SUCH_ELEMENT_EXCEPTION` (measured on Java: asking
`firstKey()` of an empty table throws `NoSuchElementException`).

**All 14 mutation groups not green, and no equivalent mutation** (`/home/xilong/hd8t/tmp/mut53.py`, supports
`python3 mut53.py <substring of the group name>`): 10 groups turned red, **4 groups segmentation faults** (no longer refusing a key that cannot say where it stands → the walk
gets a null pointer; an empty table's `FirstKey` no longer refusing → `mHead->mForward[0]` is empty and its `mKey` is still taken;
`Remove` not unlinking; `Clear` not clearing).

**One pitfall of the probe itself (stepped on this round)**: `rm:` is three characters and `g:` is two, and writing `substring(2)` when taking the argument
takes the colon in too, and `Integer.valueOf(":1")` throws `NumberFormatException` — the symptom is "every line in the whole table that
has to take a key away answers !NumberFormatException", which at a glance looks like the implementation refusing.

**Candidates for the next round**: `CThreadPoolExecutor` (9/104), the bounded and unbounded two of `CLinkedBlockingDeque`
(`LinkedBlockingDequeBoundedTest` / `LinkedBlockingDequeUnboundedTest`).

### 6.20 This round: three atomic arrays

**The same, line by line, and nothing that answers wrong was caught**: 83 lines of reference values (integer 46, long 19, reference 18).
`testAtomicIntegerArray` 8/8 (7 → 8), `testAtomicLongArray` 8/8 (7 → 8),
`testAtomicReferenceArray` 7/7 (6 → 7).

**One place changed that the reference values cannot see (disclosed)**: the addition of `AddAndGet` was changed to compute as an unsigned of the same width — see §4.30.
Taking the change out, the three binaries are still all green, so **do not treat it as a defect that was caught**: what was changed is the step that produces the answer, not
the answer itself.

**All 16 mutation groups not green** (`/home/xilong/hd8t/tmp/mut54.py`, supports
`python3 mut54.py <substring of the group name>`, running three binaries at once and reporting in three sections, integer / long integer / thing): 13 groups turned red,
**3 groups crashed** (no longer refusing the position that is not in the row → an out-of-range read of `mValues[i]`). Another two groups take out the change of this round,
and both groups are all green — this difference itself has no observable consequence on the shipping tree.

**One script pitfall (stepped on this round, and the cost was large)**: the first version of the mutation script's "restore" read in as text and wrote back as text,
and the result was that `AtomicIntegerArray.cpp` and `AtomicLongArray.cpp` were written as the contents of `AtomicReferenceArray.cpp`,
so the last `make libcore` would not build, the `.so` stayed on the last mutation group, and the sanity sentence at the close reported
a false failure. **Restore always by bytes**: read with `open(...,'rb')`, write back by bytes, and after writing read it once more and compare with the original bytes;
newlines in an anchor are swapped for that file's own `\r\n` / `\n`.

**Candidates for the next round**: `CLongAdder` / `CDoubleAdder` (there are implementations, existing 6 cases and 5 cases, jsr166 13 / 11),
`CAtomicReference` (10), `CAtomicStampedReference` (7) / `CAtomicMarkableReference` (7),
`CExecutors` (jsr166 `ExecutorsTest` 32).

### 6.21 This round: two adders

**The same, line by line, and nothing that answers wrong was caught**: 39 lines of reference values (long 22, double 17). `testLongAdder` 6/6
(5 → 6), `testDoubleAdder` 5/5 (4 → 5).

**14 mutation groups, 13 groups turned red, 1 group equivalent** (`/home/xilong/hd8t/tmp/mut55.py`, running two
binaries at once and reporting in two sections). The equivalent group is "the total does not count base in" — `mBase` on this side, other than
the `exchange(0)` of `SumThenReset`, is never written by anyone, and is constantly 0 (Java adds on base when nobody is contending,
and this side always adds into a slot), so taking it out has no observable difference, and **it is not a case that was not written far enough**.

**One pitfall of the script itself (stepped on this round, and it reports a false failure)**: the mutation script counts how many cases
passed by `[  PASSED  ] N tests.`, and **when only one case is left gtest writes `1 test.` (singular)**, which does not match and is treated as "crashed"
and reported as `CRASH rc=1` (rc=1 is only that a case is red). Changed to the regular expression `tests?\.`. **Anything reported as `CRASH rc=1`
is this false alarm**; `rc=-6` / `rc=-11` are negative (real signals), and are not affected.

**Candidates for the next round**: `CAtomicReference` (10), `CAtomicStampedReference` (7) /
`CAtomicMarkableReference` (7), `CExecutors` (jsr166 `ExecutorsTest` 32),
`CThreadPoolExecutor` (9/104).

### 6.22 This round: three atomic references

**The same, line by line, and nothing that answers wrong was caught**: 56 lines of reference values (reference 20, stamped 19, markable 17).
`testAtomicReference` 8/8 (7 → 8), `testAtomicStampedReference` 8/8 (7 → 8),
`testAtomicMarkableReference` 7/7 (6 → 7).

**All 15 mutation groups not green** (`/home/xilong/hd8t/tmp/mut56.py`, running three binaries at once and reporting in three sections):
14 groups turned red + **1 group a segmentation fault** (`Get` always handing back "none" → an existing case takes it and reads the value, a null
pointer). No equivalent mutation.

**The gap left by batch fifty-four was filled in**: in that batch's `AtomicReferenceArray` table the three things
each have a different value, so "by the same one" and "equal by value" cannot be told apart. This batch makes, for each thing, another one
"as much as it, but not it", and the line `n:#1;cas:#1e=#2` → false pins down Java's "compare by reference"
— **wherever the comparison is by reference, a line like this has to be left**.

**Candidates for the next round**: `CExecutors` (jsr166 `ExecutorsTest` 32),
`CThreadPoolExecutor` (9/104), the bounded variant of `CLinkedBlockingDeque`.

### 6.23 This round: what `containsValue` recognizes is equals, and the deduplication of `CConcurrentSkipListSet` is asked by multiple threads

**One defect** (reference values `/home/xilong/hd8t/tmp/jprobe/SL51.java`, the local OpenJDK): see §4.29 item
3. `testSkipList` 10/10 (8 → 10).

**Why the reference table cannot ask it**: every line of the table is a string of operations one thread walks to the end, and "two values that are not the same thing
answer equal to each other" can be asked only with a value that **has an equals of its own and cannot be ordered** — the kind of value in the table that "cannot say
where it stands" (`NewThingThatCannotBeOrdered`, a list) has only `Object`'s equals,
Java answers false by `Object.equals`, which happens to be the same answer as this side comparing "whether it is the same one". So this one is not
in the table, and is written alone as a case, the value being an `EqualByNumber` that implements `IRunnable` and `Equals` and does not implement `IComparable`;
two `Integer`s (10 and 11) are used as a comparison — those two can be ordered, and they answer correctly both before and after the change.

**Two pitfalls of compiling (they will be used again when writing cases of the same kind)**: `Runnable` stands on both `SyncObject` and `IRunnable`,
so it stands on `IInterface` **twice** — an `EqualByNumber*` cannot be handed over as `IInterface*`
("ambiguous base"), and it has to be handed over as `IRunnable*` (held by `AutoPtr<IRunnable>`); also
`IID_IRunnable` is in `como::core`, and the test file needs `using como::core::IID_IRunnable;`.

**Another case (self-written, not carried over from jsr166)**: `OnlyOneOfManyThreadsAddingTheSameThingIsToldItWentIn`
— the "deduplication" of a set cannot be asked by even one line of the single-threaded reference table (every spec in the table is one thread walking to the end, and the line where `add`
answers false for "already in it" needs a table that is already holding something, and cannot see what happens when two threads put at the same time).
8 threads each put the same number 100 times: the number of times told that it went in is exactly 1, and the size is exactly 1; then each puts its own number, and the
size must be 9. After the mutation (changing `*added = SUCCEEDED(ec) && (nullptr == held)` in `Add` to
`*added = SUCCEEDED(ec)`), that case is red: 800 against 1, 800 against 8. **Every concurrent container that has "deduplication" semantics
should ask this sentence.**

**Regression**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3128** cases (the previous round 3127,
exactly +1).

**Candidates for the next round**: `CExecutors` (jsr166 `ExecutorsTest` 32), `CThreadPoolExecutor` (jsr166
`ThreadPoolExecutorTest` 104, and the interface face on this side is narrower), the bounded variant of `CLinkedBlockingDeque`.

### 6.24 This round: `CConcurrentLinkedDeque`, 78 lines of reference values the same, line by line

**No defect caught**. `testConcurrentLinkedDeque` 13/13 (12 → 13), and the case added is
`WhatJavaAnswersOfADequeWithTwoEnds` (reference values `/home/xilong/hd8t/tmp/jprobe/cld57.txt`,
78 lines, one row per line; §4.6 has what this table covers).

**Why it is worth doing over**: the 12 cases of batch fifteen were written by "asking the JDK one by one", and what they ask is a single
method; this table asks what it looks like **after a string of operations** (put three, take two, then take out by "what it equals",
then look at both ends, then walk once), and the families of the two ends and "should it answer an error or should it answer empty" show a mistake of direction
easily only after they are strung together — the group that turned red the most in the mutations (16 lines) is exactly "the end something is put into is swapped for the other end".

**Two pitfalls of writing this table**: (1) elements are all text, and `z` is the mark for "not there", so **the table cannot
have an element named z** (in the first batch of reference values, the `z` of those lines `a:x;a:y;a:x;a:z` was taken as a null handle, and the whole line answered
`!NullPointerException`). (2) For a step of the kind `nc:` / `ad:` that "gives a collection", an empty string wants an
**empty collection** and not "no collection", and "no collection" is written separately as `adz` / `nc:z`.

**One fact about Java (consistent with what those existing 12 cases wrote, but worth recording again)**: this deque's
`remove(null)`, `removeFirstOccurrence(null)`, and `removeLastOccurrence(null)` always answer
`NullPointerException`, while `contains(null)` answers false and does not refuse — the ones that are put in always refuse null,
and the ones that ask whether it is in never refuse.

**Regression**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3129** cases (the previous round 3128,
exactly +1).

**Candidates for the next round**: `CLinkedTransferQueue` (§4.7, 56 → migrated 42, 13 cases; `transfer` has to wait for a
thread to come and take it over, and the reference-value face is narrower than this one), `CExecutors` (jsr166 `ExecutorsTest` 32, and this side has only three
static methods), the Java 8 half of `CConcurrentHashMap`.

### 6.25 This round: `CLinkedTransferQueue`, 83 lines of reference values the same, line by line

**No defect caught**. `testLinkedTransferQueue` 14/14 (13 → 14), and the case added is
`WhatJavaAnswersOfAQueueThatHandsOneOver` (reference values `/home/xilong/hd8t/tmp/jprobe/ltq57.txt`,
83 lines, one string of operations per line; §4.7 has what this table covers).

**This table fills in one that §4.7 had as "not covered"**: `testAddAllSelf` (adding the queue itself into itself) —
the line `n;a:1;ads;ta;sz` in the table is it, and `AbstractQueue::AddAll` already had that check that refuses itself.

**The reference-value face is a bit wider than the `ConcurrentLinkedDeque` one**: this queue never waits when something is put in (unbounded),
so `put` / `add` / `offer` can all be asked by a single thread; what has to wait is `transfer` and `take`, and the table does not ask
them even one step (those are held by the existing four cases `HandingOneOver...` and `AHandOver...`).
**The family "nobody comes to take it over" is the point of this table**: after `ttt:1:10` (nobody comes, the time is waited out) not one is left in the queue
— the thing was **taken back**, and Java's comment does not say this sentence; it was measured on the JDK in batch sixteen.

**22 mutation groups, 18 groups turned red + 3 groups run forever + 2 groups equivalent** (`/home/xilong/hd8t/tmp/mut58.py`,
one of the groups changed in `AbstractQueue.cpp`). The three that run forever: `dts` (drain into itself) no longer refused, and
the sentence `nanos > 0 ? nanos : 0` in `TryTransfer` and `Poll` no longer clamping a time that is not positive to 0 —
a negative time then falls into "wait forever", exactly the same family of fault that batches thirty-eight through forty fixed on three other classes, and this side
was already right. **The two equivalent ones**: (1) `HasWaitingConsumer` always answering nobody waiting — every line of this table is
one thread walking to the end, and nobody has ever waited, so the two columns `hw` / `wc` are constantly false / 0 (these two questions are held by the existing multithreaded case
`HowManyThreadsAreWaitingForOne`); (2) the constructor not checking that the collection is null — `AbstractQueue::AddAll` underneath
has another layer ("a defensive check, with another layer underneath", met for the fourth time).

**Two pitfalls of writing this table**: (1) a step with an argument, of the kind `dtm:N`, has to use `StartsWith("dtm:")` and not
`Equals("dtm")` — the first version wrote it wrong, and the whole family of those 4 `dtm` lines answered `!UnknownStep`. (2) `rm` (taking the head of the queue
out) is `[out] IInterface**` on `IQueue`, and what it hands over is **its own reference**
(`x.MoveTo(head)`), and after catching it that reference has to be given back.

**One fact about Java**: `poll()` (untimed) pays no attention to the interrupt at all, while `poll(time)` and
`tryTransfer(time)` both ask about the interrupt on the way in — the same shape as the DelayQueue family of batch forty-five;
`tryTransfer` (untimed) does not mind the interrupt either, because it does not wait at all.

**Regression**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3130** cases (the previous round 3129,
exactly +1).

**Candidates for the next round**: `CExecutors` (jsr166 `ExecutorsTest` 32), the Java 8 half of `CConcurrentHashMap`,
the bounded variant of `CLinkedBlockingQueue`.

### 6.26 This round: `CLinkedHashMap`, 3718 lines of Java reference values the same, line by line

**No defect caught**. `testLinkedHashMap` 22 → 23 cases, and the case added is
`WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes` (reference values
`/home/xilong/hd8t/tmp/jprobe/lhm59.txt`, 3718 lines).

**The reference oracle of machine fifty-nine uses the base of machine fourteen (`and15`), and not one character has to be changed** — among the nine java.util classes that batch thirty-six
copied in for `CHashSet`, there is `LinkedHashMap.java` (the treeified
node of `HashMap` grows on an entry of `LinkedHashMap`, so it was already there). The probe `LHM59.java` replaces `HashMap`
with `LinkedHashMap`, and adds only two things: **the question "the oldest pair"** (on the Java side it is the
first item of one walk, and on this side it is `ILinkedHashMap::GetEldest`) and **the operation of the `get` step** (on the kind of table ordered "by the order they were asked",
one read is one access, and it moves that pair to the end).

**Only two places in the reference table where `LinkedHashMap` differs from `HashMap`** (the rest of the questions and answers are the same character by character):
the order of one walk, and who the oldest pair is. **So the group "the hash does not fold the high half" turns red on the `HashMap` machine, and
on this machine is an equivalent mutation** — folding the high half only changes the bucket, and everything this table asks (one walk, the three views,
`toString`, `hashCode`) walks by the linked list or sums by pairs, and has nothing to do with the bucket. (Truly equivalent, not a case that was not written far enough.)

**12 mutation groups, 9 turned red + 2 segmentation faults + 1 equivalent** (`/home/xilong/hd8t/tmp/mut59.py`, two of the groups
changed in `HashMap.cpp`). The two segmentation-fault groups are "not unlinking after deleting a pair" and "clearing the table clears only the hash table and not the linked list"
— an entry that has already been released is left on the linked list, and one walk dereferences it. The one that turned the most is "the oldest pair answered as the pair
put in last" (492 lines).

**Two facts about Java (they will be used again when writing tests of the same kind)**: (1) **"asking whether a key is in" is not an access**
(`containsKey` does not move that pair), while `get` is; (2) **putting in a key that is already there also counts as one
access** (Java's `putVal`, on the branch `e != null`, also calls `afterNodeAccess`) — on this side it is handled by
the virtual-function callback sentence in `HashMap::PutVal`, several entries all enter from that one place, and changing one place is enough.

**One pitfall of the probe itself (the one of batch thirty-seven met again)**: what is written in a spec is "an operation", and `has:`
(asking whether a key is in) was only "a question" to begin with; after writing it into `newa:16,0.75;a:1=10,2=20,3=30;has:2`, the Java
side throws `RuntimeException`, and the hundred-odd lines of the whole spec are all `!RuntimeException` — at a glance it looks like the implementation
is wrong. The fix is to let `has:` also be able to be an operation in the probe (it should have been able to: asking whether it is in does not change anything).

**Regression**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3131** cases (the previous round 3130,
exactly +1).

**Candidates for the next round**: `CLinkedHashSet` (the `and15` base is ready-made, the same machine as `LinkedHashMap`, and there is an existing
test directory `test/libcore/como/util/linkedhashset`), `CHashtable`, the family in `CTreeMap`/`CHashMap`
that the reference table has not asked yet (`Replace` / `GetOrDefault` are not on `IMap`, so that whole family did not go into the table on the `HashMap`
machine at the time).

### 6.27 This round: `CLinkedHashSet`, 3170 lines of Java reference values the same, line by line

**No defect caught**. `testLinkedHashSet` 15 → 16 cases, and the case added is
`WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes` (reference values
`/home/xilong/hd8t/tmp/jprobe/lhs60.txt`, **3170** lines).

**The reference oracle of machine sixty is the probe of machine sixteen (the HashSet machine) with one class name changed, and not one character was changed** —
`LinkedHashSet.java` was already in the `and15` base (`HashSet`'s readObject mentions it, and
the treeified node of `HashMap` grows on an entry of `LinkedHashMap`). The probe `LHS60.java` is
`HS36.java` with `HashSet` replaced by `LinkedHashSet`, and **not one character of the questions was moved**: `IHashSet`
and Java's `Set` match exactly on this point. The difference from the HashSet table is only the order answered by the two columns `it` (one walk)
and `ta` (the array handed out) — the rest of the questions and answers are the same character by character.

**One that was nearly missed (worth recording): one group of "equivalent mutation" was really a family the reference values had not asked.**
In the first version of the table, the `newc:` family (constructed with room) was all empty sets with no operation, or only small integers put in,
and **the hash order of small integers happens to be the order they were put in** (the bucket number is `value & (table length - 1)`), so the mutation group "replace the order-preserving
table underneath with the one that does not preserve order" **was green**. After adding three specs that cross the table length
(the kind `"newc:16,0.75;a:5,3,1,9,17"`) it turned into 9 lines red. **When a mutation does not turn red, besides thinking
"does this place have an observable difference", also think "has this family been asked".**

**13 mutation groups, 12 turned red + 1 segmentation fault, and no equivalent mutation** (`/home/xilong/hd8t/tmp/mut60.py`:
three groups in `LinkedHashSet.cpp`, eight groups in `HashSet.cpp`, two groups in `HashMap.cpp`). The segmentation-fault
group is "constructed from a collection that is not there, without looking first" — the path `HashSet::Constructor(c)` underneath
is not walked at all (`LinkedHashSet` only borrows its capacity branch), so taking this sentence out is
a null pointer. **Of those eight HashSet groups, the ones that turned the most are "what is in said to be not in" (292 lines) and "not one of those put in from a collection
was put in" (286 lines).**

**Two facts about Java (they will be used again when writing tests of the same kind)**: underneath this set is a `LinkedHashMap`,
**the element is placed on the key, and the value is constantly the same PRESENT**, so the "whether it was put in" that `Add` hands back is
"whether there was something at that position originally" and not "whether there is something now"; **the order of one walk and the order of the array handed out
are the same order** (`AbstractSet::ToArray` walks that one walk), and the two columns `it` and
`ta` in the table are constantly equal.

**Regression**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3132** cases (the previous round
3131, exactly +1).

**Candidates for the next round**: `CHashtable` (existing test directory `test/libcore/como/util/hashtable`;
jsr166 does not have it, and harmony has `HashtableTest`), the family in `CTreeMap`/`CHashMap` that the reference table has not
asked yet (`Replace` / `GetOrDefault` are not on `IMap`, so that whole family did not go into the table at the time).
The `and15` base still has three left that have not been asked on their own: `AbstractMap`/`AbstractSet`/`AbstractCollection`.

### 6.28 This round: `CHashtable`, 2880 lines of Java reference values the same, line by line

**No defect caught**. `testHashtable` 21 → 22 cases, and the case added is
`WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes` (reference values
`/home/xilong/hd8t/tmp/jprobe/ht61.txt`, **2880** lines).

**The reference oracle of machine seventeen (`and16`, a base of its own)**: `java/util/Hashtable.java` imports only
`java.io.*` and `java.util.function.*`, and changing the package name + adding `import java.util.*`
makes it compile — only three places of the two-argument form `Collections.synchronizedXxx(collection, this)` were touched (that form
is not visible outside the package, so it was changed to the one-argument form, the same pitfall as that place in Vector of machine four). **It does not depend on the HashMap /
AbstractMap set**, so it was not merged into `and15`, and `/home/xilong/hd8t/tmp/jprobe/and16/` was started separately.

**How what this table asks differs from the HashMap machine (machine fifteen) (it will be used again when writing tests of the same kind)**:
- **what was put later on a chain is first** (`AddEntry` inserts the new pair at the head of the chain), and HashMap has what was put later last;
- **`Enumerator` (`keys()` / `elements()` / the walks of the three views) walks from the end of the table forward**
  (`mTable[--i]`), so `{1=10, …, 8=80}` walks out as `8=80, 7=70, …, 1=10`;
- **neither a key nor a value is allowed to be "none"** — `put` / `get` / `remove` / `contains` / `containsKey` /
  `containsValue` are always NPE for null (the HashMap table is the opposite, and `null` is a normal key);
- the bucket number is `(hash & 0x7FFFFFFF) % table length`, different from HashMap's `h ^ (h >>> 16)` splitting the high half.

**One that was nearly missed (worth recording): another group of "the mutation does not turn red" is that the reference values did not construct that shape.**
The group "when Rehash moves buckets, from front to back" was green the first time — the one rehash of this table (table length 11 → 23)
**does not have any two old buckets falling into the same new bucket**, so the direction of the walk has no observable difference. After adding one spec
(the first 11 put 1..10 and 24, and the 12th triggers the move, so 1 and 24 are in old buckets 1 and 2 while both new buckets are 1)
it turned into 12 lines red. **This is the second confirmation of the line of batch sixty ("when a mutation does not turn red, first think whether this family has been asked")
— one spec can turn a mutation group from green to red, which is more useful than adding a hundred lines of assertions.**

**All 15 mutation groups not green, and no equivalent mutation** (`/home/xilong/hd8t/tmp/mut61.py`): 10 turned red +
4 segmentation faults + 1 arithmetic error. **The four segmentation-fault groups**: put in but the count not recorded, the new pair not inserted at the head of the chain (the old chain is lost,
and one walk dereferences it), constructed from a table that is not there (`t->GetSize` is a null pointer), "nothing that was put in was put in".
**The arithmetic-error group is SIGFPE (rc=-8)**: "the constructor does not check that the capacity is negative" — after `Array<HashtableEntry*>(-1)`,
`% mTable.GetLength()` became division by zero. **The two groups that turned the most are "a load factor that is not positive is not refused either"
(162 lines) and "a key that is not null is no longer refused" (134 lines).**

**One pitfall of the interpreter itself (a round wasted)**: the step `p:~=10` has to cut at `=` and then take the key, and my first version
forgot `*eq = 0`, so `atoi("~=10")` got 0, and the key "not there" became a 0 that was put in —
**the symptom is that the whole family of 134 null lines answers `~` rather than `!NullPointerException`, which at a glance looks like the implementation not refusing
null**, while `Hashtable::Put` clearly has that check, and the existing case `TestNothingIsAKeyNorAValue`
holds it too. **Wherever an encoding of one step carries two segments, of the kind `k=v`, both segments have to be taken separately after the cut** (batch thirty-five's
"`String(op, colon - op)` takes what is before the colon" is the same family).

**Regression**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3133** cases (the previous round
3132, exactly +1).

**Candidates for the next round**: the family in `CTreeMap` / `CHashMap` that the reference table has not asked yet (`Replace` /
`GetOrDefault` are not on `IMap`, so that whole family did not go into the table at the time); `CLinkedBlockingQueue` (the same
`BlockingQueue.cpp` as `CArrayBlockingQueue`, and the existing blockingqueue directory already has a batch).
This `and16` base can also carry `java.util.Vector` (machine four, `and4`, already has it) and `java.util.Stack`.

### 6.29 This round: `CConcurrentHashMap`, 4268 lines of Java reference values, one defect caught

**The defect (one place; 55 lines red before the change, 4268/4268 after)**: when constructing a table with a load factor, **a load factor that is not a
number (NaN) is not refused**. What Java judges is "not greater than zero" (`!(loadFactor > 0.0f)`), and what this side judges is "not
less than zero" (`loadFactor <= 0.0f`) — and **a thing that is not a number is neither greater than zero nor less than zero**, so
`new ConcurrentHashMap(16, Float.NaN)` Java answers `IllegalArgumentException`, and this side accepts it
and constructs an empty table. The fix: add `Math::IsNaN(loadFactor)`, **one place** (the three-argument constructor; the two-argument branch
forwards to it). **The same check was already in the constructors of `Hashtable` and `HashMap`** — "its own people
disagree" is, as usual, the fastest clue (the `Hashtable` machine of batch sixty-one had already asked this family).

**The reference oracle of machine sixty-two**: the local JDK's `java.util.concurrent.ConcurrentHashMap` is used directly as the reference values
(that java.util.concurrent batch has no Android-changed, following the old rule since batch forty-one). The probe
`/home/xilong/hd8t/tmp/jprobe/ConcurrentHashMap62.java` → `chm62.txt` (**4268** lines, all of them go into the table). The generator
is `/home/xilong/hd8t/tmp/append_chm62.py`, the mutations `/home/xilong/hd8t/tmp/mut62.py`
(17 groups, supports a substring), and the document `/home/xilong/hd8t/tmp/doc62.py`.

**Why it was picked**: `IConcurrentHashMap` has 22 methods, including **`PutIfAbsent` /
`Remove(key, value)` / the two forms of `Replace`** — exactly the family that the `HashMap` / `TreeMap` machines
did not ask at the time (`IMap` does not have them). The existing 45 cases were migrated from jsr166, and there was no Java reference table.

**One conjecture the reference values rejected (do not guess it again; it is written down)**: I thought Java's `remove(key, null)` would answer
`NullPointerException` (its `remove(Object, Object)` states that neither is allowed to be null) —
**in fact it answers false, and not one moves**. This side is exactly this semantic (the comment writes that it was specially fixed so that "when the caller does not ask for the answer
it falls into `ReplaceNode` and deletes unconditionally"), and the two sides are the same, line by line. **The other way around, `remove(null, v)` is NPE, and
both `replace(k, null, n)` and `replace(k, o, null)` are NPE** — the rules for null differ line by line,
so do not infer the rest from one line.

**A few facts about Java (they will be used again when writing tests of the same kind)**: **neither a key nor a value is allowed to be "none"** (`put` / `putIfAbsent`
/ `replace` / `remove(k)` / `containsKey` / `containsValue` / `contains` / `get` /
`putAll(null)` are always NPE), the opposite of the `HashMap` table; **`mappingCount()` is Long and `size()`
is Integer**; **the two enumerations `keys()` / `elements()` have the same walk order as the three views** (the bucket number is
`(key ^ key>>>16) & (table length - 1)`, the same algorithm as the `HashMap` machine); **what the constructor with a load factor refuses
is not "not less than zero" but "not greater than zero"** (the defect of this batch).

**All 17 mutation groups turned red, and no equivalent mutation** (`/home/xilong/hd8t/tmp/mut62.py`). The ones that turned the most are
"nothing that was put in was put in" (929 lines) and "a value that is not null is no longer refused" (241 lines). **Two groups were NOT APPLIED in the first version**:
the anchor was taken from `Replace` while what actually had to be changed was `PutVal` (the same sentence
`if (nullptr == key || nullptr == value)` occurs twice in the file) — **a mutation script must report NOT
APPLIED and not skip silently** (the line of batch twenty-six).

**One pitfall of the probe itself (a round wasted)**: the encoding that puts several pairs in one step, of the kind `p:1=10,2=20`, was parsed as only one pair in the first version
→ `Integer.valueOf("10,2=20")` throws `NumberFormatException`, and **the whole family of 715 lines was dyed red**
(the same family as the `p:` pitfall of batch sixty-one: wherever an encoding carries two segments, of the kind `k=v`, both segments have to be taken separately after the cut,
and several pairs separated by commas have to be supported).

**Regression**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3134** cases (the previous round 3133,
+1). **What the suite reported was 3109** — the gtest summary line of those 25 cases of `testBugHuntCollections` was broken up by a runtime
DEBUG log and was not parsed (a run alone is 25/25, the same family of noise as the line of batch twenty-five), and it is not a regression.
`testConcurrentHashMap` 45 → 46 cases.

**Candidates for the next round**: `CThreadPoolExecutor` (26 cases in the executor directory; the refusal of constructor parameters and the shape of a Future's
answer can be asked, but what depends on time has to be avoided), `CConcurrentLinkedQueue` (34 cases were migrated from jsr166, and
there is no Java reference table), `CExecutors`. **Faces too narrow to be worth widening again**: `skiplist` (`IConcurrentSkipListMap`
has only 10 methods, and the existing two tables, 60 lines together, have already been asked through), `concurrenthashmap` (asked in this batch).

### 6.30 This round: `CAtomicInteger`, 1311 lines of Java reference values the same, line by line

**No defect caught**. `testAtomicInteger` 19 → 20 cases, and the case added is
`WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes` (reference values
`/home/xilong/hd8t/tmp/jprobe/ai63.txt`, **1311** lines, all of them go into the table).

**The reference oracle of machine sixty-three**: the local JDK's `java.util.concurrent.atomic.AtomicInteger`
(that java.util.concurrent batch has no Android-changed, and by the old rule since batch forty-one it can be used directly as
reference values). The probe is `/home/xilong/hd8t/tmp/jprobe/AI63.java`, the generator
`/home/xilong/hd8t/tmp/append_ai63.py`, the mutations `/home/xilong/hd8t/tmp/mut63.py`
(15 groups, supports a substring), and the document `/home/xilong/hd8t/tmp/doc63.py`.

**This table is narrower than the ones before it**: a box holding one number, and what is observable is only "what number it holds now" and the one number
each operation hands back (12 methods; `ToString` is not on the interface, and `hashCode` is not rewritten by value on either side,
so neither was asked). **The face is narrow, but every number is fixed** — adding to the end and subtracting to the end both wrap the way Java's int
does (`IncrementAndGet` goes from MAX_VALUE to MIN_VALUE, `AddAndGet(2147483647)` goes from 5 to
-2147483644), and it is not refused, and it is not changed into a type that cannot hold it.

**15 mutation groups, 14 turned red, 1 equivalent**. **The equivalent group is written down (not a case that was not written far enough)**: changing `WrapAdd`'s
`(unsigned int)value + (unsigned int)delta` into the signed `value + delta` — **on this
machine, with this compiler, what is generated is the same addition instruction, and the two runs come out the same character by character**. **The same thing, asked in another shape, is what
can be seen**: the group "once it has reached the end, clamp it and do not allow wraparound" turned red at once, 228 lines. **When a mutation does not turn red, besides thinking "does this
place have an observable difference" (the line of batch fifty-nine) and "has this family been asked" (the line of batch sixty), also
think "ask the same thing in another shape".**

**One oddity on the interface (written down, and the cdl is not to be changed)**: the lazy-write method in `IAtomicInteger.cdl` was spelled
**`LzaySet`** (the first two letters of lazy swapped), and the method name on the C++ side is this spelling; the encoding of that step in the reference table
is called `lz:` after Java, and what the COMO side calls is `LzaySet`.

**One point confirmed along the way**: `WeakCompareAndSet` and `CompareAndSet` **answer the same answer line by line** on this table
(under a single thread there is no observable difference). Both were asked into the table, so that if someone later changes one of them the other is still there.

**Regression**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3135** cases (the previous round 3134,
+1).

**Candidates for the next round**: `CAtomicLong` (18 cases in the same directory; the method face of `IAtomicLong` and `IAtomicInteger` is
**the same character by character**, and it only takes changing `AI63.java` to another type, with the boundaries changed to those two 64-bit numbers),
`CAtomicBoolean` (10 cases, the smallest face: only 6 methods), `CConcurrentLinkedQueue` (34 cases were
migrated from jsr166, and there is no Java reference table).

### 6.31 This round: `CAtomicLong`, 1311 lines of Java reference values the same, line by line

**No defect caught**. `testAtomicLong` 18 → 19 cases, and the case added is
`WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes` (reference values
`/home/xilong/hd8t/tmp/jprobe/al64.txt`, **1311** lines, all of them go into the table).

**The reference oracle of machine sixty-four is the one of machine sixty-three with one type changed**: the method face of `IAtomicLong.cdl` and
`IAtomicInteger.cdl` is **the same character by character** (12 methods, including the same `LzaySet` spelling), so the probe
`AL64.java` is `AI63.java` with `AtomicInteger` replaced by `AtomicLong` and the numbers at the two ends replaced by the two 64-bit
ones (`9223372036854775807` and `-9223372036854775808`) — not one character of the structure was changed.
The generator is `/home/xilong/hd8t/tmp/append_al64.py` (swapped out of `append_ai63.py` the same way),
the mutations `/home/xilong/hd8t/tmp/mut64.py` (15 groups), and the document `/home/xilong/hd8t/tmp/doc64.py`.
**For any class whose "method face is the same character by character" as another class, changing the type of a probe that has already been stood up brings another machine,
and it is a matter of a dozen minutes.**

**One difference of implementation (not changed, written down)**: `AtomicInteger.cpp` has a `WrapAdd` that does the wraparound,
and `AtomicLong.cpp` **does not** — at each place it writes in place
`(Long)((unsigned long long)v + (unsigned long long)delta)`. The semantics of the two places agree (the reference table is the same,
line by line), and only the writing differs. **When writing a mutation anchor, do not guess from another file** — 9 of the 15 groups of this batch were
NOT APPLIED the first time, all of them anchors copied from the `AtomicInteger` one (`WrapAdd(v, 1)`, an `Integer` parameter
declaration).

**15 mutation groups, 14 turned red, 1 equivalent**, **the same shape** as the `AtomicInteger` machine: the equivalent one is again "changing the unsigned
addition into a signed addition" (the same addition instruction), while **the group "once it has reached the end, clamp it and do not allow wraparound" turned red, 80 lines**.
**This is the second confirmation of the line of batch sixty-three ("ask the same thing in another shape").**

**Regression**: 223 binaries / 221 passed / 0 failed / 2 skipped / **3136** cases (the previous round 3135,
+1).

**Candidates for the next round**: `CAtomicBoolean` (10 cases in the same directory, the smallest face: only 6 methods —
`CompareAndSet` / `Get` / `GetAndSet` / `LzaySet` / `Set` / `WeakCompareAndSet`,
a table of about 200 lines), `CConcurrentLinkedQueue` (34 cases were migrated from jsr166, and there is no Java reference table),
`CThreadPoolExecutor` (26 cases in the executor directory). **The way of changing the type and bringing another family can also be used on**:
`CAtomicLongArray` / `CAtomicReferenceArray` (the same family as `CAtomicIntegerArray`, and the latter already has
a reference table).

### 6.32 This round: `CSemaphore` asks about the interrupt first, and one defect was caught

`Semaphore::Take` used to ask about the interrupt only **while waiting** (the sentence in the loop
`if (interruptible && Thread::Interrupted())`), so the call "the interrupt is already standing, and there happens to be a permit"
**takes the permit away and answers NOERROR**. Java asks about the interrupt before asking whether there is a permit:
the first sentence of both `AQS.acquireSharedInterruptibly` and `tryAcquireSharedNanos` is
`if (Thread.interrupted()) throw new InterruptedException();`, so the answer is
`InterruptedException`, not one permit moves, and the interrupt flag is used up by this answer.

The fix is to add one sentence in `Take`, on the way in, **after checking "the number asked for is not negative"**:

```cpp
if (interruptible && Thread::Interrupted()) {
    remaining = 0;
    return como::core::E_INTERRUPTED_EXCEPTION;
}
```

The position has two points of care: **before "the question that does not wait"** (`TryAcquire(0, unit)` also has to be IE, and Java is the same),
**after the negative check** (Java answers `IllegalArgumentException` first).

Reference values (`/home/xilong/hd8t/tmp/jprobe/Sem66.java`, JDK 17): five questions each, fair and non-fair
(`acquire` / `acquire(2)` / `tryAcquire(5000 ms)` / `tryAcquire(2, 5000 ms)` /
`tryAcquire(0 ms)`), **all ten** answer `InterruptedException`, and the permits are still 3; while
`acquireUninterruptibly` takes one away (2 left) and the interrupt flag is still standing.

Before the change: **all ten** of the new case `AnInterruptThatIsStandingEndsItBeforeItBegins` were red (26 failures:
the answer, taken, and the permit count, one place each, above and below). After the change, `testSemaphore` 15/15. Both of the 2 mutation groups were red
(`/home/xilong/hd8t/tmp/mut66.py`): removing the sentence on the way in; and "a person taken away by an interrupt is not subtracted from the queue count"
— the latter is caught by `AThreadThatWaitsForAPermitIsCounted` (that one was also widened to once fair and once non-fair,
two waiters 2 → 1 → 0).

### 6.33 This round: the timed wait of `CPhaser` asks "the time is not positive" before the interrupt

In the loop of `Phaser::WaitForTheNextRound`, `once` (the time is 0) is looked at before the interrupt is asked, and a negative time is
clamped to 0 at the call site (`nanos > 0 ? nanos : 0`), so `AwaitAdvanceInterruptibly(phase, 0 or a negative, unit)`,
when **the interrupt is already standing**, answers `TimeoutException`. Java asks about the interrupt first:
both entries of `awaitAdvanceInterruptibly` enter `doWaitAdvance` first and then judge the time, so the answer is
`InterruptedException`, and the flag is used up by this answer.

The fix: move the sentence `if (interruptible && Thread::Interrupted())` in the loop to before `once`.

Reference values (JDK 17, `/home/xilong/hd8t/tmp/jprobe/P67.java` and `P67b.java`): when the interrupt is standing,
all three of 0 / -5 / 1 milliseconds give `InterruptedException` and the flag is cleared; **when there is no interrupt**, 0 and a negative
both answer `TimeoutException` at once (the 0 ms one came back in a measured 18 ms).

Before and after the change: cells 6 and 7 of the new case `AnInterruptThatIsStandingIsAskedAboutOnlyWhenItWouldHaveWaited` were red before the change (answering Timeout, the flag not cleared), and after the change `testPhaser` 17/17.

3 mutation groups (`/home/xilong/hd8t/tmp/mut67.py`): moving the interrupt back to after the time → red; removing
`interruptible &&` (a wait that cannot be interrupted is interrupted too) → red; adding one interrupt check **before** the loop →
**green**, and the last group is an equivalent mutation: the caller, before entering `WaitForTheNextRound`, has already used
`if (now != phase)` to answer away the calls "that round has already passed / this family has already ended", so the check before the loop
cannot be reached.

## 7. Cases written this round, not carried over from jsr166

Three places, all written in the source file and marked with where they came from, and not to pad the count:

- `CConcurrentHashMapTest.TheKeysAskedForAsAnArrayOfAnInterfaceTheyDoNotAnswer`
  and `...NothingWhereAGatheringIsWantedIsRefusedByEveryView` — the regressions of §6 items 4 and 5,
  and jsr166 has no corresponding method.
- `AtomicIntegerTest.WhatACountDoesAtEitherEnd` / `AtomicLongTest.WhatACountDoesAtEitherEnd`
  — wraparound at both ends. Although jsr166's `VALUES` has `MIN/MAX_VALUE`, its `addAndGet`
  only tries `+2/-4`, and it did not test the wraparound branch; it is filled in here, guarding against "changed into a refusal, or changed into another type".

## 8. Tests that cannot be run, and limits of the environment

- A large number of cases in `jsr166` rely on `JSR166TestCase`'s `threadFailures` / timeout framework and
  `assertIteratorExhausted`, and the COMO side has no counterpart. The multithreaded one is always written as
  "an explicit completion condition + `Join(10000)`", and not "sleep a while and then look".
- All concurrent cases run **inside the same process**, with no cross-process, and they do not depend on scheduling timing; this round has
  not one case of the kind "run it ten times and sometimes it misses".
- The default `-t` of `runAllTests.sh` on this machine is `como_linux_x64` (the release tree). After changing
  libcore source, `make -j16 libcore` must be done and then `libcore.so` copied to `$BIN_PATH`,
  or what is measured is the old code.

## 9. Regression baseline

**2026-10-13 (this round)**: 194 binaries / 192 passed / 0 failed / 2 skipped /
**2682** cases (before this round 193 / 191 / 0 / 2 / **2600**). How the full suite is run:
`./tools/runAllTests.sh -s -o <directory>` (it has to be started from the repository root).

The per-item targets this round touches were each run alone:
`testConcurrentLinkedQueue` 34/34,
`testConcurrentHashMap` 45/45,
`testAtomicInteger` 19/19,
`testAtomicLong` 18/18,
`testAtomicBoolean` 10/10,
`testLinkedList` 64/64,
`testThreadLocal` 5/5.

**2026-10-16 (this round: `CPhaser` and `CSemaphore`)**: 223 binaries / 221 passed /
0 failed / 2 skipped / **3066** cases (before this round 223 / 221 / 0 / 2 / **3061**, exactly
+3 +2). The per-item targets this round touches: `testPhaser` 16/16 (13 → 16),
`testSemaphore` 10/10 (8 → 10).

**2026-10-16 (this round: `CCyclicBarrier`)**: 223 binaries / 221 passed /
0 failed / 2 skipped / **3069** cases (the previous round 3066, exactly +3). The per-item target this round touches:
`testCyclicBarrier` 9/9 (6 → 9).

**2026-10-16 (the second half of the same round: `CCountDownLatch` and `CExchanger`)**: 223 binaries /
221 passed / 0 failed / 2 skipped / **3071** cases (the first half 3069, exactly +2). The per-item targets this round touches:
`testCountDownLatch` 11/11 (9 → 11), `testExchanger` 7/7.

**2026-10-16 (this round: `CReentrantLock` and four new questions of `ILock`)**: 223 binaries /
221 passed / 0 failed / 2 skipped / **3076** cases (the previous round 223 / 221 / 0 / 2 /
**3071**, exactly +5). The per-item target this round touches: `testReentrantLock` 18/18 (13 → 18).
`ILock` was changed (four methods added), so `testReadWriteLock` 9/9 and `testStampedLock`
13/13 were run along with it — **on those two view classes these four new methods have only an implementation in this batch, and no case of their own**,
waiting for the reference table of each of their own batches.

**2026-10-16 (this round: `CReentrantReadWriteLock`)**: 223 binaries / 221 passed / 0 failed /
2 skipped / **3080** cases (the previous round 3076, exactly +4). The per-item target this round touches:
`testReadWriteLock` 13/13 (9 → 13); what was changed is the same family of locks, so `testReentrantLock` 18/18
and `testStampedLock` 13/13 were run along with it.

**2026-10-16 (this round: `CStampedLock`)**: 223 binaries / 221 passed / 0 failed /
2 skipped / **3083** cases (the previous round 3080, exactly +3). The per-item target this round touches:
`testStampedLock` 16/16 (13 → 16); what was changed is the same family of locks, so `testReentrantLock` 18/18
and `testReadWriteLock` 13/13 were run along with it.

**2026-10-16 (this round: `CLinkedBlockingDeque`)**: 223 binaries / 221 passed / 0 failed /
2 skipped / **3086** cases (the previous round 3083, exactly +3). The per-item target this round touches:
`testLinkedBlockingDeque` 15/15 (12 → 15); this batch did not change the implementation.

**2026-10-16 (this round: `CDelayQueue`)**: 223 binaries / 221 passed / 0 failed /
2 skipped / **3088** cases (the previous round 3086, exactly +2). The per-item target this round touches:
`testDelayQueue` 17/17 (15 → 17).

**2026-10-17 (this round: `CPriorityBlockingQueue`)**: 223 binaries / 221 passed / 0 failed /
2 skipped / **3090** cases (the previous round 3088, exactly +2). The per-item target this round touches:
`testPriorityBlockingQueue` 14/14 (12 → 14).

**2026-10-17 (this round: `CCopyOnWriteArrayList`)**: 223 binaries / 221 passed / 0 failed /
2 skipped / **3091** cases (the previous round 3090, exactly +1). The per-item target this round touches:
`testCopyOnWrite` 10/10 (9 → 10).

**2026-10-17 (this round: `CCopyOnWriteArraySet`)**: 223 binaries / 221 passed / 0 failed /
2 skipped / **3093** cases (the previous round 3091, exactly +2). The per-item target this round touches:
`testCopyOnWrite` 12/12 (10 → 12).

**2026-10-17 (this round: `CArrayBlockingQueue`)**: 223 binaries / 221 passed / 0 failed /
2 skipped / **3095** cases (the previous round 3093, exactly +2). The per-item target this round touches:
`testArrayBlockingQueue` 11/11 (9 → 11).

**2026-10-17 (this round: `CSynchronousQueue`)**: 223 binaries / 221 passed / 0 failed /
2 skipped / **3097** cases (the previous round 3095, exactly +2). The per-item target this round touches:
`testSynchronousQueue` 13/13 (11 → 13).

**2026-10-17 (this round: `CTimeUnit`)**: 223 binaries / 221 passed / 0 failed / 2 skipped /
**3099** cases (the previous round 3098, exactly +1). The per-item target this round touches:
`testTimeUnit` 11/11 (10 → 11).

**2026-10-17 (this round: `CConcurrentSkipListMap` and `CConcurrentSkipListSet`)**: 223 binaries /
221 passed / 0 failed / 2 skipped / **3101** cases (the previous round 3099, exactly +2). The per-item target this round touches:
`testSkipList` 8/8 (6 → 8).

**2026-10-17 (this round: three atomic arrays)**: 223 binaries / 221 passed / 0 failed / 2 skipped /
**3104** cases (the previous round 3101, exactly +3). The per-item targets this round touches: `testAtomicIntegerArray` 8/8
(7 → 8), `testAtomicLongArray` 8/8 (7 → 8), `testAtomicReferenceArray` 7/7 (6 → 7).
**2026-10-17 (this round: two adders)**: 223 binaries / 221 passed / 0 failed / 2 skipped /
**3106** cases (the previous round 3104, exactly +2). The per-item targets this round touches: `testLongAdder` 6/6
(5 → 6), `testDoubleAdder` 5/5 (4 → 5).
**2026-10-17 (this round: three atomic references)**: 223 binaries / 221 passed / 0 failed /
2 skipped / **3109** cases (the previous round 3106, exactly +3). The per-item targets this round touches:
`testAtomicReference` 8/8 (7 → 8), `testAtomicStampedReference` 8/8 (7 → 8),
`testAtomicMarkableReference` 7/7 (6 → 7).

**2026-10-17 (these rounds: `CThreadPoolExecutor` and `CExecutors`)**: 223 binaries /
221 passed / 0 failed / 2 skipped / **3127** cases (these rounds 3109 → 3127, +18). The per-item target this round touches:
`testExecutor` 26/26 (9 → 26).

**2026-10-17 (this round: `containsValue` and the deduplication of a set)**: 223 binaries / 221 passed /
0 failed / 2 skipped / **3128** cases (the previous round 3127, exactly +1). The per-item target this round touches:
`testSkipList` 10/10 (8 → 10).

**2026-10-17 (this round: the 78 lines of reference values of `CConcurrentLinkedDeque`)**: 223 binaries /
221 passed / 0 failed / 2 skipped / **3129** cases (the previous round 3128, exactly +1). The per-item target this round touches:
`testConcurrentLinkedDeque` 13/13 (12 → 13).

**2026-10-23 (this round: the worker threads and the kept count of `CThreadPoolExecutor`, 4 places that depart from Android/Java)**:
228 binaries / 226 passed / 0 failed / 2 skipped / **3254** cases. The per-item target this round touches:
`testExecutor` 44/44 (40 → 44). **The criteria of this round all come from "reading the Android source + measuring reference values on the local JDK",
and not from filling in cases against the jsr166 method list** — jsr166's `ThreadPoolExecutorTest`
has no case of `setCorePoolSize` at all, and no case of "a keep-alive time of 0", so the
"not applicable" table of §4.33 is not affected, and the 4 cases added do not correspond to any original method.

Reference oracles: `/home/xilong/hd8t/tmp/jprobe/TPE70.java` (a keep-alive time of 0, `remove`,
whether a body that was stopped counts as having run, what shape it has after shutdown) and `TPE70b.java` (when the kept count is made smaller,
"leave on the spot" or "wait until the keep-alive time is used up"). **Android and the desktop JDK are not the same thing on this class**,
so both were read: the source of `libcore/ojluni/.../ThreadPoolExecutor.java` and
the `Android-changed` note of `ThreadPoolExecutorTest.testPoolSizeInvariants` in
`jsr166-tests`.

**Four departures (all in `libcore/src/como/util/concurrent/ThreadPoolExecutor.cpp`; the detail is in
`docs/ai/known-issues.md` B91–B94)**:

| # | Symptom | Reference values | Criterion case |
|---|---|---|---|
| B91 | when the keep-alive time is 0, the extra worker threads **spin** (neither of the two waits is taken), and the pool never goes back to the kept count | the pool goes back to 1 (OpenJDK 17) | `AThreadKeptForNoTimeAtAllIsLetGoAsSoonAsItHasNothingToDo` (before the change `poolSize=3`, user 24.6 s / sys 26.5 s within 20.5 s; after the change `poolSize=1`, user 0.00 s) |
| B92 | when the kept count is made smaller, the extra threads **leave on the spot** | four threads kept for 60 s, made smaller to 2: **still 4 after 1.3 s**; the same scene kept for 100 ms becomes 2 within 300 ms | `ANumberKeptThatIsMadeSmallerLetsGoOfWhatItNoLongerKeeps` (changed to "still 4 at 200 ms, and then becomes 2") |
| B93 | `setCorePoolSize` refuses a number "larger than the maximum", and `Prestart*` also takes the maximum as the upper bound | **Android accepts it** (`Android-changed`: the upstream JDK's IAE was rolled back, the reason being that common third-party libraries set the kept count first and then the maximum); `addWorker(null, true)` compares only with the kept count | `WhatIsRefusedWhenItsSizeIsChanged` (changed to Android's contract) + the added `AKeptNumberAboveTheMostStillMakesItsThreads` |
| B94 | a body that was stopped while it was in the queue, after it is taken away, is not counted into `GetCompletedTaskCount` | Java counts it (the `finally` of `runWorker` adds one for every body that was taken out) | `ABodyStoppedWhileItWaitedIsCountedWhenAThreadTakesIt` |

**The fixes all follow Java's shape**: in `Work()`, "the time is up" is made into a `timedOut` that crosses rounds (each round recomputes
"am I past the kept count" before deciding whether to leave, so it is not walked empty together by the same batch of threads that were woken, clearing the pool
to 0); the prestart of `setCorePoolSize` was changed to `min(delta, how many are waiting in the queue)`, and every time one is made
it looks once at whether the queue is already empty.

**One old note stated as not holding (corrected together with the case)**: the original
comment of `ANumberKeptThatIsMadeSmaller…` wrote "four changed to two, and Java has two left on the spot", and it was marked (measured). Measured on the local OpenJDK 17 with the same
configuration, what comes out is "still 4 after one second" — Java's `interruptIdleWorkers()` only wakes the idle threads,
they go back into `getTask()` and `poll(keepAliveTime)` again by the new kept count, and they leave only when the time is up.
The case now pins both halves at once (not earlier than the keep-alive time, and not later than it either).

**Two differences written down, but not changed (a difference of implementation, not the only choice of a semantic difference)**: ①
`remove(body)`, for a body handed in by `submit()`, Java answers `false` (what is placed in the queue is a
`FutureTask`, not that Runnable), and this side always answers `true` — this side's `Execute` also wraps
the body into a `FutureTask`, and to be consistent the queue would have to hold the bare body directly, which is changing the shape of `Execute`/`Work`,
not a matter of one judgment; ② therefore what is held in `getQueue()` also differs (Java: what `execute`
hands in is a bare Runnable, and what `submit` hands in is a FutureTask; this side is always a FutureTask).

**Correcting one old record of §4.33 along the way**: it writes there that "in `testShutdownNow`, Java interrupts the body that is running,
and this side only takes away what is left in the queue" — this is already not right: after `6ae065e7` replaced the worker threads with the runtime's
`Thread`, `ShutdownNow()` does `Interrupt()` one by one, and a body that is running is ended as long as it looks at the flag (or
blocks on a queue / a lock / a future).

**All 7 mutation groups turned red, and no equivalent mutation** (`/home/xilong/hd8t/tmp/mut70.py`):
"when the keep-alive time is 0, neither of the two waits is taken" (back to spinning), "writing `>` as `>=`" (the pool is cleared to 0),
"prestart fills up by the kept count rather than by the number of bodies waiting", "refusing again a kept count past the maximum",
"`PrestartAllCoreThreads` taking the maximum as the upper bound", "a body that was stopped not counted into the completed count",
"not letting a thread go even when the time is up". Two pitfalls the script itself stepped on (`shell=True` goes through dash, and a failure of `make`
is swallowed by the pipe) are written into `docs/ai/testing.md` §5.14.

**2026-10-23 (continuing the previous round: the two differences that were "known but not changed" were changed too)**: 228 binaries / 226 passed /
0 failed / 2 skipped / **3256** cases (the previous round 3254, exactly +2). The per-item target this round touches:
`testExecutor` 46/46 (44 → 46).

The two "differences of implementation" recorded in the previous round, once looked up, are both semantic differences that can be changed, and the reference values are likewise
`/home/xilong/hd8t/tmp/jprobe/TPE70c.java` (OpenJDK 17):

| # | Originally | Java | The fix |
|---|---|---|---|
| B95 | `Execute()` forwards to `Submit()`, so **every body is wrapped into a FutureTask and queued**: `Remove(body)` answers true for a submitted body, and what is in `GetQueue()` is always a future | `execute()` queues the Runnable the caller gave **as it is**, and only `submit()` wraps it into a FutureTask; therefore `remove(submitted body)` = **false**, `remove(executed body)` = **true**, `remove(that future in the queue)` = **true**, `remove(null)` = **false** | `Execute()` queues on its own (the new private `HandIn(entry, body, made, future)` is the only place the two entries go); `Remove()` was changed to the queue's own `Remove` (`Object::Equals`, the same set as Java's `workQueue.remove(task)`), and `FutureTask::IsFor()` was deleted along with it |
| B96 | the rejection handler always gets only the bare body, and a submit accepted by the handler does not hand a future back | what the handler gets is the FutureTask that `submit()` wrapped (`reject(command)`), and running it gives the future an answer; `submit()` is `execute(ftask); return ftask;`, and as long as it did not throw it hands the future back | `FutureTask` was given the `IRunnable` face (Java's `RunnableFuture` is both to begin with), and `Reject()` hands the future over when there is a future; `HandIn()` hands the future back when the handler answers success (run here / discarded) |

**Two phenomena of B96 are worth remembering**: ① `CallerRunsPolicy` + `submit()`, before the change, **makes the caller's future
never answer** (`IsDone` is forever false, and `Get()` never returns) — this is the kind that "only reading the source tells you",
and looking only at whether the body ran cannot see it (the body did run once); ② if only ① is fixed and not ②, what the caller gets
is `nullptr`, while what the Java side gets is that future (already answered).

**The two cases added**: `WhatTheQueueHoldsIsWhatWasHandedIn` (after `execute`, the one element in the queue is
the body itself; after `submit` it is the future, and it is exactly the one handed back to the caller) and
`WhatAHandlerThatRunsItHereIsHanded` (`CallerRunsPolicy` + `submit`: the body ran once on the caller's thread,
the future has an answer and `Get()` answers NOERROR, and what is handed back is not `nullptr`). `TakingABodyOutBeforeItIsRun`
was rewritten against the reference values (a submitted body cannot be found, the future can be found, and `Remove(null)` answers false).

**All 5 mutation groups turned red** (`/home/xilong/hd8t/tmp/mut71.py`): Execute wraps another layer, `Remove(null)`
answers NPE again, the handler again gets only the body, not handing the future back when it is accepted, the worker thread not recognizing a bare body. **Group 4 in the first version
was "runs forever" rather than red**: when an ASSERT failure in the case returns early, it did not let the HeldBody go first, and the pool's
destructor waits for that thread forever — changed to "let it go first, take the pool down, and then assert", written into
`docs/ai/testing.md` §5.14 item 4. Together with the 7 groups of the previous round (`mut70.py`), 12 groups, and a rerun was all red.

**2026-10-23 (this round: the 45-line reference table of `CConcurrentLinkedQueue`, and one contract written wrong)**:
228 binaries / 226 passed / 0 failed / 2 skipped / **3258** cases (the previous round 3256, exactly +2).
The per-item target this round touches: `testConcurrentLinkedQueue` 36/36 (34 → 36).

**Reference oracle**: `/home/xilong/hd8t/tmp/jprobe/CLQ73.java` → `clq73.txt` (**45** lines),
generator `/home/xilong/hd8t/tmp/append_clq73.py`, mutations `/home/xilong/hd8t/tmp/mut72.py`.
The shape of the frame is the same as the previous batches: one line is a string of steps (separated by `;`), one step is one thing, and the answers are joined by `|`;
`~` is "none", and `!Name` is refused. The step set: `n` / `n:a,b,c` / `a:x` / `o:x` / `p` / `pk` /
`e` / `rm` / `ro:x` / `c:x` / `ca:` / `ra:` / `ta:` / `aa:` (three special arguments `~`, `self`, and empty) /
`cl` / `sz` / `em` / `it` / `ir` / `toa` / `str`.

**No defect of behavior was caught**: 45 lines the same, line by line, including the families specially picked out to ask —
① "what is left after the element in the middle is taken away" (`toa`/`it`/`str`/`sz` after `ro:`, and `pk`/`p` looking next at
whether the head has already skipped the tombstone); ② "the tombstone `poll` leaves" (`p;p;toa;it;str;sz;pk`); ③ "put in again after clearing"
(`cl;a:6;it;sz;str;toa`, the new node has to be attached to the head after the clear); ④ "take the middle
again after the walk takes one away"; ⑤ the three kinds of "handing itself in" (`ca:self` true, `ra:self` clears and answers true, `ta:self` false and does not move,
`aa:self` IAE). These places are exactly where a linked-list queue port goes wrong most easily, and this side answers them all the way Java does.

**One contract written wrong (B97, a documentation defect, not a behavior defect)**: `Equals` of `IConcurrentLinkedQueue.cdl`
writes "queues holding the same elements are equal…… and not identity of handles", and `GetHashCode` writes "computed from the hash of the elements"
— both the implementation and Java answer **identity** (`AbstractCollection` has no content-equality `equals`, only
`ConcurrentLinkedQueue`'s own `toString`). `IConcurrentLinkedDeque.cdl` in the same library
had long been written correctly, and only this queue's copy was missed. It has been rewritten to match what it actually does, and
`TwoQueuesHoldingTheSameAreNotTheSameQueue` was added to pin it (the same contents are not equal, equal to itself, and two empty queues
are not equal either).

**All 8 mutation groups not green**: `poll` answering none, `contains` comparing only pointers, `remove(obj)` not clearing the element,
`size` counting what was taken away too, the walk's `remove` a no-op, `toString` one extra space each, `addAll` of an empty collection
answering true, `Equals` always answering true (this last group runs **the whole binary** and not the reference table,
so the first report of "GREEN" was really the filter not reaching it — confirmed by hand that it makes the new case red, so do not be fooled by this one).
**The reference table itself was also proved, by these 7 groups, not to be a no-op**: every group reported a concrete spec line.

**2026-10-23 (this round: `newCachedThreadPool` did not hand the body to the thread that is idle)**:
228 binaries / 226 passed / 0 failed / 2 skipped / **3259** cases (the previous round 3258, exactly +1).
The per-item target this round touches: `testExecutor` 47/47 (46 → 47).

**The departure (B98)**: `Executors.newCachedThreadPool()` is a pool of core 0 + `SynchronousQueue` + a 60-second keep-alive
time, and the whole point of using it is "if a thread is idle, hand it to that thread, and make one only if there is none". Java's worker thread blocks
**inside** `workQueue.take()`, so the producer's `offer` is handed to it directly; the idle thread on this side waits on the pool's
own condition variable (`mWork.wait` in `Work()`), `SynchronousQueue::Offer` cannot find anyone who is waiting,
answers false, and so takes the branch "make another thread" — **bodies that come one after a while each make a thread**,
and each has to wait out 60 seconds before it leaves.

**Reference values (`/home/xilong/hd8t/tmp/jprobe/TPE70d.java`, OpenJDK 17)**:
one 10 ms body, and another one 100 ms later → `poolSize` **1**, `largestPoolSize` **1**;
handing three over at once → **3**; 0 after shutdown.

**The fix**: the pool gained a "handover slot" `mHandover` (one body) and "how many threads are waiting" `mIdleCount`,
both recorded under `mMutex`. `HandIn()`, when "the queue will not take it + a thread is waiting + the handover slot is empty", puts the body into
the handover slot (it does not count into the queue); an idle thread takes the handover slot before taking from the queue, and **at the same time as taking** raises `mBusyCount`
— this sentence is the key: otherwise the second body would queue behind the same thread, while the Java side makes a new thread (the family of handing three over at once
answers 3 by relying on it). The exit condition, `AllOver()`, `GetTaskCount()`, and `ShutdownNow()` all count
the handover slot in, so there is no body stuck there with nobody to take it, and no thread leaving while the handover slot is not empty.

**The criterion**: `APoolThatKeepsNoThreadHandsToTheOneThatIsWaiting` (two steps: one first, wait 100 ms,
then another → 1/1; then three at once → 3; all five bodies ran; taken down cleanly after shutdown). **Before the change** this case
answers poolSize 2 / largest 2.

**All 3 mutation groups not green** (`/home/xilong/hd8t/tmp/mut73.py`): not handing over (answers 2), handing over even when no thread is waiting
(the body is stuck in the handover slot with nobody to take it → runs forever), taking the handover slot but not clearing it (the same body runs twice → answers 4).

**2026-10-23 (this round: two cases added for the handover slot, one concurrent, one at stop)**: 228 binaries / 226 passed /
0 failed / 2 skipped / **3261** cases (the previous round 3259, exactly +2). The per-item target this round touches:
`testExecutor` 49/49 (47 → 49).

The "handover slot" of the previous round (B98) had only one single-thread case before this, and this round adds two cases:

1. `ACachedPoolLosesNothingWhenManyThreadsHandThingsIn` — eight threads each hand 50 bodies into a
   pool that keeps no threads (the cases before the change were all a single thread handing, or handing into a fixed-size pool), and the 400 must **each run
   once** (both `sRuns` and `GetCompletedTaskCount` are checked). What is bet on is "a body has only two places to go: handed to
   the thread that is waiting, or a thread made for it", and the step "handed to whom" is exactly the place a body can be lost.
2. `ABodyHandedToAWaitingThreadIsRunEvenIfThePoolStopsAtOnce` — one body first so the pool has one
   idle thread, and after the second body is handed in (it lands in the handover slot) `Shutdown()` **at once**: it must run anyway,
   which is Java's rule for "work that has already been accepted". What is used to wait is a **timed `Get`** (5 seconds), so if the
   body is lost, this case is "answers E_TIMEOUT_EXCEPTION" and not hanging the process.

**4 mutation groups: 2 red, 1 runs forever, 2 green (all written down)** (`/home/xilong/hd8t/tmp/mut74.py`):
① removing "the handover slot holds only one at a time" → two bodies crowd into the same position, and the later one covers the earlier one →
**runs forever** (some `Get` never arrives); ② clearing the handover slot at stop → **red** (`sRuns` answers 1, the body was lost),
and this group is exactly the criterion of that case ②; ③④ removing, separately, the two guards "must not leave while the handover slot is not empty" → **green**.
The last two groups are **defensive guards, with no determinate criterion**: in the case the body is almost always taken away by
that thread before `Shutdown()`, the window is only a few microseconds, and it cannot be measured. By this project's rule it is written plainly as "no criterion is claimed", and they are not
treated as "the case was not written far enough".

**2026-10-23 (this round: `IExecutorService::IsTerminating` filled in)**: 228 binaries / 226 passed /
0 failed / 2 skipped / **3262** cases (the previous round 3261, exactly +1). The per-item target this round touches:
`testExecutor` 50/50 (49 → 50).

Java's `ThreadPoolExecutor.isTerminating()` (`runStateAtLeast(SHUTDOWN) &&
runStateLessThan(TERMINATED)`) had no counterpart on this side all along, so jsr166's `testIsTerminating` was
recorded under "not migrated". This round fills it in: `IExecutorService::IsTerminating([out] Boolean&)`, implemented as
`mShutdown && !AllOver()` (the same lock as `IsTerminated`, the same criterion), and the CDL contract carries the reference values.

**Reference values (`/home/xilong/hd8t/tmp/jprobe/TPE70e.java`, OpenJDK 17)**: false when just made;
false while something is running but stop has not been called; **true when stop has been called and the body is still running (isTerminated is still false at that moment)**; false when everything has ended
(isTerminated true); `shutdownNow` and nobody was running to begin with — **false** (over on the spot).

**The criterion**: `WhatItAnswersAboutBeingOnItsWayOut` (asked one moment at a time, at five moments, including the last one, "one that ends at once
does not count as being on its way out"). **Both of the 2 mutation groups were red** (`/home/xilong/hd8t/tmp/mut75.py`): written to look only at
`mShutdown` (still answers true after it has ended), written to look only at `!AllOver()` (answers true even when stop has not been called).

**A pitfall stepped on at build time (the third time)**: after changing `IExecutorService.cdl`, the generated artifacts of its own under the directory `test/libcore/.../executor`
(`libcore.cpp` / `_cdlc_generated_all.{h,cpp}` / the `.h` of each interface) are not
refreshed, and the compile reports `IExecutorService has no member named IsTerminating`. Move that directory's `libcore.cpp`
and `_cdlc_generated_all.*` aside and `make` again (`mv` can be used, and `rm` waits for approval). **Changing this one
directory is enough**: the other test directories are also holding the old headers, but they do not call this method; running the full suite confirmed there is no mismatch of interface layout / metadata.

**2026-10-24 (this round: the concurrent soak adds a round of "a pool that keeps no threads + handing over while changing the kept count")**:
libcore was not changed; `comoConcurrentSoak` added `RoundOverAPoolThatKeepsNoThread`.

**Why it was added**: the handover slot of the previous round (B98) had been checked before this only in cases, single-threaded, with a small number of bodies. The round added this round
is: `newCachedThreadPool` + `threads` threads each handing several bodies (each waiting for its own future, with a 20-second limit,
so a loss is a count and not a hang), while the main thread, during the handing, repeatedly
`SetCorePoolSize(0..3)` and `AllowCoreThreadTimeOut(on/off)`, and at the end `SetCorePoolSize(0)`,
`Shutdown()`, `AwaitTermination(30 s)`, and the pool is required to be taken down cleanly (`GetPoolSize` goes back to 0). The criterion is
that `bodies not run` must be 0 (both how many times the futures answered and how many times the body counted itself are counted, and either side missing one counts as a loss).

**The numbers that came out**: `--duration 30 --threads 8 --seed 20261024` and `--duration 120 --threads 8
--seed 424242`, both rounds **0 lost** (the 120-second round: 98 rounds, queued 72664 all hit, totals 116584 all hit,
exchanged 91424 all hit, refused 0, rss 18.4 → 20.2 MB, threads 6 → 6).

**The biggest gain of this round is really a build pitfall**: after adding this round, `comoConcurrentSoak` SIGSEGV'd the moment it started, in
`ThreadPoolExecutor::AwaitTermination` (`call *0x30(%rax)`, `rax=0`; `rdi` is **a stack address**,
that is, that `AutoPtr<ITimeUnit>` variable itself). The root cause is that the previous round inserted `IsTerminating` into `IExecutorService`
between `IsTerminated` and `AwaitTermination` — the interface method table slots methods in declaration order,
and the methods after it (including `AwaitTermination` and `Submit`) all move back one slot, while the soak directory is still holding **the old** generated header.
**It crashes just the same with the test source of HEAD**, so it is easiest to misjudge as "the implementation just changed is broken". What to do: move that directory's
`libcore.cpp` and `_cdlc_generated_all.{h,cpp}` aside and make again, and the crash disappears at once. Written into
`docs/ai/testing.md` §5.15.

**Another fact**: `comoConcurrentSoak` **is not in `runAllTests.sh`** (the suite finds
binaries by `-name 'test*'`), so if it is broken the full suite still reports green — after touching the thread pool, run it by hand once.

**2026-10-24 (this round: what a pool says about itself must not contradict itself while it is running)**: libcore was not changed;
`testExecutor` 50 → **51**. The full suite is 228 binaries / 226 passed / 0 failed / 2 skipped / **3263** cases.

**What was added**: `WhatItSaysAboutItselfNeverContradictsItself` — three threads keep handing bodies over
(each 1 ms, each waiting for its own future), and the main thread asks those seven numbers 300 times within ~300 ms, checking the invariants one by one.
It corresponds to jsr166's `ThreadPoolExecutorTest.testPoolSizeInvariants`, but that side asks it **while the pool is still**,
and this side asks it **while it is running**.

**Only the ones that "hold no matter how they are ordered" are checked** (this is the most important piece of method of this round): the seven numbers are asked
under the lock separately, seven times, and the pool is moving in between, so
- checked: `size <= largest`, `busy <= largest`, `largest <= most`, `core <= most`,
  `done <= tasks` (Java's taskCount = what has run + what is running + what is waiting, so it will not be lower than "what has run");
- **not checked**: `busy <= size` — between two asks an idle thread may just have been let go, so "busy 2, threads 1"
  is an honest pair of numbers, and asserting `busy <= size` would be a false red. A snapshot is not atomic, so do not assert a
  relation that needs a snapshot to hold (this sentence should be written into any concurrent-invariant case).

**Both of the 2 mutation groups were red** (`/home/xilong/hd8t/tmp/mut77.py`): `GetLargestPoolSize` always answering 0 →
reports "no more threads than it ever had"; `GetCorePoolSize` answering `mMaximumPoolSize + 1` →
reports "no more kept than it may make". Both times it was recognized by the explanation text of `EXPECT_LE`, so the explanation text
has to write clearly which invariant it is, and not only "assert failed".

**2026-10-24 (this round: `CExchanger` filled in two cases about interrupts, and one sentence that went too far was changed)**:
libcore was not changed; `testExchanger` 7 → **10**. The full suite is 228 binaries / 226 passed / 0 failed /
2 skipped / **3266** cases.

**Why**: `ExchangerTest.java` has `testExchange_InterruptedException` and
`testTimedExchange_InterruptedException`, and §4.16 writes "the existing 7 cases already cover them" — in fact there is not one
interrupt case. This round adds three cases:

1. `AnInterruptThatCameBeforeTheWaitEndsItBeforeItBegins` — arriving already carrying an interrupt: the scene waited on is one where **nobody
   is waiting** (it should not wait, answers IE at once, spends no time, and the interrupt is used up by this answer), and the scene where **someone is already waiting**
   (**it must not take away the thing the other one laid out**, and answers IE; that person is still waiting, and the next thread comes to take it over).
2. `AnInterruptWhileWaitingEndsTheWaitAndLeavesThePlaceFree` — a timed wait is interrupted: answers IE,
   nothing was exchanged out, and **on the way out it has to withdraw that "meeting" of its own**, or the next two threads will get an object that is no longer
   on the stack.
3. `AnInterruptWhileWaitingInTheOneWithNoTimeEndsItToo` — the untimed one, and the counterpart is
   `ExchangeInterruptibly` (this side's `Exchange`, when untimed, is **not interruptible** by the CDL, the same convention as
   `ICyclicBarrier::Await` / `AwaitInterruptibly`).

**The implementation did not depart**: all three cases passed directly. **2 mutation groups** (`/home/xilong/hd8t/tmp/mut78.py`):
① removing the sentence "ask about the interrupt first on the way in" → **red** (case 1, reported within 101 ms); ② not withdrawing one's own
"meeting" when interrupted → **segmentation fault** (rc=-11, the next thread gets an object on the stack that is already invalid) — this one is exactly what case 2 holds.

**One gain of method (worth recording)**: case 1 at first asked only "arriving with an interrupt when nobody is waiting", and **removing the sentence on the way in
left the mutation green** — because there is another sentence of the same check covering it in the loop. To make the sentence on the way in into a criterion, the scene
"someone is already waiting" has to be constructed: then, if the way in does not check, it takes the other side's thing away and answers NOERROR. **When "the same sentence in two places
holds the same thing", only a scene that can separate the behavior of the two places deserves to be called a criterion.**

**2026-10-24 (TSan checking the thread pool and the new handover slot)**: libcore was not changed; `testExecutor` **51/51**
finished in the TSan tree, 0 failures (`--gtest_output=xml:` reports `tests="51" failures="0"`).

**Conclusion**: **not one** summary or `#0` frame in the report falls in
`libcore/src/como/util/concurrent/ThreadPoolExecutor.cpp` — every member of the thread pool itself hangs on
`mMutex` (the handover slot `mHandover`, the number of threads waiting `mIdleCount`, `mBusyCount`, `mThreadCount`,
`mCompletedTasks`), and TSan did not see any write it could not see. The new cases that took part in this run:
`AThreadKeptForNoTimeAtAllIsLetGoAsSoonAsItHasNothingToDo`,
`APoolThatKeepsNoThreadHandsToTheOneThatIsWaiting`,
`ACachedPoolLosesNothingWhenManyThreadsHandThingsIn` (eight threads, fifty each),
`ABodyHandedToAWaitingThreadIsRunEvenIfThePoolStopsAtOnce`,
`WhatItSaysAboutItselfNeverContradictsItself`, and the existing
`ManyThreadsHammeringOnePoolAtOnce` and `ThreadsThatComeAndGoLeaveNothingBehind`.

**Two pitfalls stepped on (both written into `docs/ai/testing.md` §5.16)**:
① TSan's deadlock detector has only 64 positions, and this library gives every object a mutex — without
`detect_deadlocks=0`, at the 65th lock it does `FATAL: ThreadSanitizer CHECK failed
(sanitizer_deadlock_detector.h:67, 0x40/0x40)` and then exits quietly (not one line of a gtest summary,
looking like "some case killed the process"; measured, it died on the case at 33/51).
② TSan's close goes through `internal__exit`, bypassing the stdio flush, and `[  PASSED  ] N tests` is lost; the result is read from
`--gtest_output=xml:`.

**Existing problems that came out of the run (not introduced this round, left for the next batch)**: `~RefBase` at `comoref.cpp:920` and
`operator delete` at `:1288` (13 + 18), `operator delete` itself (23),
the vptr race of `core::Thread::~Thread()` (18), `ThreadPoolZmqActor::mWorkerList` and two
statics (4), `NativeThread::Destroy` / `ShortDump` / `NativeRuntime::EndThreadBirth` /
`NativeMutex::ExclusiveLock` (1 each), EasyLogger's `elog_port_output_lock` (1),
and 1963 "double lock" (the runtime monitor is reentrant to begin with, which is its own design).

**2026-10-24 (the same batch: the "other half of the contract" of `CDelayQueue` and `CStampedLock` checked, and no gap found)**:
libcore was not changed; `testDelayQueue` 17, `testStampedLock` 16, `testLinkedTransferQueue` 15
(this round +1), `testSynchronousQueue` 14 (the previous round +1). The full suite is 3269 cases.

**How this batch was done**: not looking at "how many cases there are", only at **whether every contract has had its other half asked**. This method has found
a gap in two places (the synchronous queue not leaving a thing after the putter is interrupted, and the transfer queue's "a transferer does not count as a waiting consumer"),
and this batch found none:

| Class | The other half already asked | Conclusion |
|---|---|---|
| `CDelayQueue` | after an interrupt ends the wait, **the element is still in the queue** (`size` does not go back), when `same` (not yet come due) `Poll` answers empty, `Peek` takes out the one that comes due earliest (without waiting for it to come due), it leaves the queue only after it comes due, `GetDelay` is asked again every time | enough (60-odd lines of the reference table, including timed `offer`, `drainTo`, the iterator, removal, and the order of coming due) |
| `CStampedLock` | `Unlock*` of a stamp not held by oneself answers false, an optimistic read's `Validate` answers false after someone else writes, both sides of success/failure of `TryConvertTo*`, the two kinds of wait that can be interrupted and that cannot, taking it again on the same thread has to let it go again | enough |

**One correction along the way**: it was recorded earlier that "`CConcurrentSkipListMap` has no test binary of its own, and can be asked only through ConcurrentHashMap/soak"
— that is not right; it is in `test/libcore/como/util/concurrent/skiplist/`, and the binary is called `testSkipList` (10 cases,
including the two reference tables of Map and Set, a multithreaded put that loses nothing, a multithreaded add of the same one with only one told that it went in, and a null key/value
always NPE). This round it, `testCopyOnWrite` (12 cases), and `testBlockingQueue` (13 cases) went through the TSan
gate together: **all three are rc=0, zero reports**.

**What is left is the method, not the cases**: from now on, every time a class is added, first ask "does the other side of this contract have a case" —
**whether the thing is still there after an interrupt**, **whether a thing that is said not to count gets counted in**, **whether it answers true when it should answer false**,
**the side of coming due / the boundary**. All three gains of these three rounds came out of these four questions.


**2026-10-24 (this round: three "not covered" accounts checked against the table, and the four that were really not asked filled in)**:
libcore was not changed; `testLinkedTransferQueue` 15 → **17**, `testDelayQueue` 17 → **19**.

**How it was checked**: not looking at "how many cases there are", and asking, jsr166 method name by method name, "does this side have a place that asks it".
Of the three accounts (concurrent deque 3, transfer queue 9, delay queue 3), **most of it was recorded wrong**:

- the concurrent deque's `testConstructor5` (a collection with a null element mixed in) is asked by the reference table's line `nc:1,z;sz`;
  `testToArray2` and `testWeaklyConsistentIteration` cannot be done structurally
  (they need `toArray(T[])`; the walk here is a whole copy, stronger than weak consistency). The 62 are then
  **57 migrated + 5 not applicable**.
- of those 9 of the transfer queue, the five constructors and the four iterators are all asked by the reference table (five lines of `n` / `nc:`,
  three lines of `it` / `ir` / `iw`). Only `testDrainToWithActivePut` and
  `testRemoveElementAndAdd` remain, and two cases were added. The 56 are **50 migrated + 6 not applicable**.
- of those 3 of the delay queue, "those combinations of the constructor" had already been asked in `SomethingThatDoesNotSayWhenItComesDue`
  (collection not there / with a null element mixed in / with one mixed in that cannot say when it comes due). The two cases added cover
  `testAddAllSelf` / `testAddAll3` / `testAddAll5` and `testDrainToWithActivePut`.
  The 45 are **42 migrated + 3 not applicable**.

**What the new cases ask**:

- `WhatIsBeingDrainedWhileAnotherThreadIsStillPuttingIn` (one each for two classes): draining while another thread is still putting in.
  The criteria are two — the three that were in the queue when draining started come out in the original order (what is drained is the head of the queue), and after draining
  "what remains + what was drained" is exactly the total that was put in (not one lost). The single-thread table cannot ask this half, because
  `drainTo` speaks only of "what there is at this moment".
- `WhatAddingAGatheringOfThemDoes` (the delay queue): the four faces of `addAll` — adding itself
  answers `!IllegalArgumentException` and not one moves, an empty collection answers false, one with a null element mixed in answers
  `!NullPointerException` and nothing went in, and one with things goes in as a whole batch and comes out in the order they come due.
- `WhatIsTakenOutByWhatItIsEqualToAndPutInAgain` (the transfer queue): take one out by equality,
  then take another out (the queue is empty), and what is put in again still comes out in order.

**The reference values were taken on the JDK first** (`/home/xilong/hd8t/tmp/jprobe/LTQ66.java`, `DQ66.java`):
`DelayQueue.addAll(self)` answers `IllegalArgumentException` and the size does not move (those original two are still there);
`LinkedTransferQueue(Collection)` keeps the collection's order, `toString` is `[v0, v1, ...]`,
`remainingCapacity` is constantly 2147483647; `drainTo(list)` drains at least the ones that were there when draining started.

**All 3 mutation groups were red** (`/home/xilong/hd8t/tmp/mut79.py`): `AbstractQueue::AddAll` no longer refusing itself
(red on `!IllegalArgumentException`), `DelayQueue::DrainTo` draining not one,
`LinkedTransferQueue::DrainTo` draining not one (the last two groups red on "how many were drained" and "the order they were drained in").
**A pitfall the script itself stepped on**: judging red cannot look only at whether `[  PASSED  ]` is there — when not one passed, what gtest prints is
`[  PASSED  ] 0 tests.`, and the first version therefore read two groups that were "all red" as GREEN; take the N in
`[  PASSED  ] N`, and at the same time assert that there is no `[  FAILED  ]`.

**2026-10-24 (this round: the semaphore asks each of the 28 multithreaded scenarios once fair and once non-fair, and one "ask about the interrupt first" was caught)**:
one place in `libcore/src/como/util/concurrent/Semaphore.cpp` was changed; `testSemaphore` 14 → **15**.

**The defect**: `Take` asks about the interrupt only while waiting, so the call "the interrupt is already standing, and there happens to be a permit"
takes the permit away and answers NOERROR. Java asks about the interrupt first (the first sentence of `AQS.acquireSharedInterruptibly` /
`tryAcquireSharedNanos`), answers IE, and not one permit moves. The fix is to add one sentence `if (interruptible && Thread::Interrupted())` after the negative check and before any
waiting or not-waiting branch. This one is the same family as those places in batches forty-one through forty-five (ReentrantLock / ReentrantReadWriteLock / StampedLock /
DelayQueue): **which thing is asked first**.

**How it was found**: this round was not widening the surface, but lining up the two halves of those 28 jsr166 multithreaded scenarios, the `_fair` one and the one without it,
one by one — 5 questions of `testInterruptible_*` × 2, 7 questions of `testReleaseAcquireDifferentThreads_*`
× 2, `testHasQueuedThreads` / `testGetQueueLength` × 2. When the comparison reached
the "the interrupt is already standing" half, it was found that what it asks is the situation **where there is a permit to take** (jsr166's
`testInterruptible` uses `new Semaphore(0)`, and asks only "interrupted when there is no permit"), so
`AnInterruptThatIsStandingEndsItBeforeItBegins` was written separately, and it was red the moment it was asked (all ten red, 26 failures).

**Reference values** (`/home/xilong/hd8t/tmp/jprobe/Sem66.java`): five questions each, fair and non-fair, all ten
`InterruptedException` and the permits do not move; `acquireUninterruptibly` takes one away, and the interrupt flag is still standing.

**Both of the 2 mutation groups were red** (`/home/xilong/hd8t/tmp/mut66.py`): removing the sentence on the way in; a person taken away by an interrupt
is not subtracted from the queue count (the latter is caught by `AThreadThatWaitsForAPermitIsCounted`, widened to "two waiters 2 → 1 → 0").

**Three existing cases were changed to ask once fair and once non-fair** (the number of cases is not increased, only the coverage):
`AnInterruptEndsEveryKindOfWaitThatMayBeEnded` (interrupted while waiting, four ways of taking × 2),
`WhatOneThreadHandsBackIsTakenByEveryKindOfWaiter` (four kinds of waiter woken at once × 2),
`AThreadThatWaitsForAPermitIsCounted` (queue count 0 → 1 → 2 → 1 → 0 × 2, of which the "1" is the number after an interrupt
takes one away). `testGetQueuedThreads*` is still 2 not applicable.


**2026-10-24 (this round: 5 of those 6 of the phaser were filled in, and one "when the time is not positive, look at the time first" was caught)**:
one place in `libcore/src/como/util/concurrent/Phaser.cpp` was changed; `testPhaser` 16 → **17**.

**The defect**: the timed entry clamps a negative to 0 (`nanos > 0 ? nanos : 0`), and
the loop of `WaitForTheNextRound` looks at `once` (the time is 0) before looking at the interrupt — so the one time "the time is not positive
+ the interrupt is already standing" answers `TimeoutException`. Java asks about the interrupt first: both
`awaitAdvanceInterruptibly` entries enter `doWaitAdvance` first and then judge the time, answer
`InterruptedException`, and the flag is used up by this answer. The fix is to move the interrupt-check sentence in the loop to before `once`.
This one is the third of the same family as that place in the semaphore (§6.32): **which thing is asked first**.

**How it was found**: this round checked, one by one, the 6 in §4.13 that "only an existing case holds part of", against jsr166's
questions. Of them, `testAwaitAdvanceInterruptibly_interruptible` is **two threads asking together**:
one untimed, one with `2*LONG_DELAY_MS`, and each first "arrives already carrying an interrupt" and then "is
interrupted while waiting". When the comparison reached the "arrives already carrying an interrupt" half, I asked the time cell once too (0 and -5 milliseconds),
and it was red the moment it was asked.

**Reference values** (`/home/xilong/hd8t/tmp/jprobe/Phaser66.java`, `P67.java`, `P67b.java`):
- the interrupt standing, and the round to wait for is exactly the current round → both kinds of interruptible wait (timed / untimed) are IE,
  the flag is cleared, and neither the phase nor the count moves;
- the interrupt standing, and a wait that cannot be interrupted (`awaitAdvance` / `arriveAndAwaitAdvance`) → it waits as usual,
  answers the round that was starting, and the flag is still standing;
- that round has already passed / this family has already ended → **the interrupt is not asked**, the current phase is answered at once (when it has ended, the answer is
  `Integer.MIN_VALUE`), and the flag is still standing;
- the time is 0 or negative: when **there is no interrupt** the answer is `TimeoutException` (the 0 ms one came back in a measured 18 ms), and
  when **there is an interrupt** the answer is `InterruptedException`.

**Before and after the change**: cells 6 and 7 of the new case `AnInterruptThatIsStandingIsAskedAboutOnlyWhenItWouldHaveWaited`
were red before the change (answering Timeout, the flag not cleared), and after the change 17/17 (three in a row).

**3 mutation groups, 2 red, 1 equivalent** (`/home/xilong/hd8t/tmp/mut67.py`): moving the interrupt back to after the time →
red; removing `interruptible &&` (a wait that cannot be interrupted is interrupted too) → red; **adding one interrupt check before the loop
→ green, and it is an equivalent mutation** — the caller, before entering `WaitForTheNextRound`, has already used `if (now != phase)`
to answer away the calls "that round has already passed / this family has already ended", and the check before the loop cannot be reached.
The old rule "when a mutation does not turn red, first think whether there is an observable difference" has a new example in this cell.

**The account**: 5 of the 6 in §4.13 were filled in (4 about before and after an interrupt + a timed wait being interrupted), and only
the wraparound of `testPhaseIncrement1` is not done (it would take 2.1 billion rounds); the 38 are then **37 migrated + 1 not done**.

**2026-11-04 (the soak widened to concurrency classes that had had zero coverage before, and the first run caught LinkedTransferQueue losing things; B190,
see known-issues)**: `comoConcurrentSoak` originally had rounds of 11 classes, of which 12 concurrency classes had never entered a long run:
SynchronousQueue, LinkedTransferQueue, ArrayBlockingQueue, LinkedBlockingDeque,
CopyOnWriteArraySet, DelayQueue, DoubleAdder, AtomicLongArray, AtomicReferenceArray,
StampedReference, MarkableReference, ThreadLocalRandom. This batch added three kinds of rounds:
`RoundOverTheHandoffs` (SynchronousQueue, half fair and half non-fair, put mixed with timed offer;
LinkedTransferQueue's `Transfer` blocking hand-over mixed with `TryTransfer(50ms)` falling back to `Offer` after a timeout,
6+6 threads reconciling), `RoundOverTheBoundedDeques` (put/poll contention of ArrayBlockingQueue(8) +
LinkedBlockingDeque half at each end, and empty is required at the end), `RoundOverTheSetsAndTheCounters`
(CopyOnWriteArraySet concurrent add/delete reconciled, the sum of each cell of AtomicLongArray, the sum of DoubleAdder).
**The first run (4 minutes, seed 111) showed it**: `transfers lost 210` — zero API-call failures, the queue left empty,
and a stable 8–18 lost each round. An independent reproduction program (30/60 rounds) bounded it step by step to the two halves of `TakeOut` (B190; the fix is in
known-issues). After the fix, an aubsan soak of 5 seeds × 10 minutes. **Three lessons on the test side recorded**:
(1) a thread in the soak that is waiting for something always **asks with a time** (an unbounded `Take`, after the reconciliation is already complete, still has one stopped inside,
and destroying the queue at the end of the round is a UAF — ASan caught it once on the spot); a taker's giving up uses a **wall-clock deadline** (15 s),
and it has to be shorter than the round's `Join(20s)` that gathers the threads;
(2) the interface of CopyOnWriteArraySet does not stand on ICollection (it does not have that face), and the size can be asked only of itself;
(3) the expected value for judging a loss has to be computed as "how many different things each thread brought": `j/2` among an odd number is `(number+1)/2`
different values, and the first version computed it as `number/2`, 34 false reds.

**2026-11-04 (the second soak run caught another one: the deadline of SynchronousQueue at the same instant as the handshake; B191, see known-issues)**:
rerun after the B190 fix, `transfers lost` went back to zero, but `handoffs lost` showed 1 and 3 on seeds 111/424242
(~34000 handovers). `sq_repro.cpp` (6+6 threads, 40 small rounds reconciling) reproduced the same shape: the offer retry budget
is used up to 0, the queue cannot store a thing, every producer answers success and the consumers are short one — the handshake itself is lost. Located at
the deadline branch of `SynchronousQueue::Meet`: in the gap between the taker's `wait_until` expiring and taking the lock again,
the giver finishes the handshake (`Transfer` has already answered success), and the taker, after taking the lock back, **does not check `mine.mMet`** and returns as if nobody came.
The same-family check: the timeout branch of LTQ's `TakeOut` has it, and SQ does not. The fix: the deadline branch and the interrupt branch check `mMet` first
(matched takes priority, and Java is the same). After the fix, `sq_repro` 210 rounds, 0 lost. **Recorded as it is**: the loss window is
~0.02%/handover, and the suite cases (40 small rounds) and 150 rounds of mutation cannot catch a single occurrence statistically — the criterion is the long-run reconciliation
(before the change the soak lost 1–3 on 2/4 seeds, and after the fix all 5 seeds are 0), and the cases in the suite hold the structure and the ordinary path.

**2026-11-04 (the third batch of soak widening: boxes with a stamp / a mark, and a queue that arrives on schedule; no defect caught, and the criterion was verified effective by mutation)**:
`comoConcurrentSoak` added two more kinds of rounds, covering the last batch of concurrency classes that had had zero long runs before:
`RoundOverTheStampedBoxes` (the CAS loop of AtomicReferenceArray adds a count, the sum of each cell == the sum of each thread's
success counts, and `GetLength` keeps the contract; the stamp of AtomicStampedReference is the number of successful moves, and the final value
is reconciled; after a concurrent CAS of AtomicMarkableReference the box must have a thing) and `RoundOverTheDelays` (DelayQueue:
an IDelayed element carries a come-due time of 1–41 ms, many producers put, many consumers receive by polling at 2 ms, and the criteria are three — every
element is handed over exactly once, the queue is empty at the end, and **not one thing was handed over before it came due**). **5 seeds × 10 minutes all green, zero
ASan reports**. The effectiveness of the criterion was verified by mutation: changing `SoakDelay::GetDelay` to always answer 0 (an element is let through the moment it arrives),
within 3 minutes `handed before they were due 7620`, rc=1 — after it turned red, the baseline was restored green. **Recorded on the test side**:
the element class of DelayQueue is the two faces `SyncObject + IDelayed`, and the conversion to `IInterface` must **name explicitly
which face** (`static_cast<IDelayed*>`, following the writing of the delayqueue case), or `IInterface` is an ambiguous base;
the soak did not have `NowNanos` before, and this batch added it. With this, every implemented class of `java.util.concurrent`, other than
ThreadLocalRandom (used as a static class, and there are already 4 special cases), has been through a long run.

**2026-11-04 (the charset fallback of String, and the decoder's capacity estimate; B192, see known-issues)**: while auditing
the family "an error code is thrown away + the length is taken of a result that may not be there", the non-inlined path of `NewStringFromBytes` was swept up:
the ECode of `cs->Decode(bb, cb)` is dropped, and immediately `ICharSequence::Probe(cb)->GetLength` — both
an `ICharset` the caller brought itself (answers success and does not write cb) and a failure of `ThreadLocalCoders::DecoderFor`
(`Charset::Decode` answers NPE) can reach it, and before the change both cases were rc=139. In the same family of functions, the capacity estimate of the two-argument
`CharsetDecoder::Decode`, `Integer n = remaining * averageCharsPerByte`,
is a float multiplied and then converted to Integer — Java saturates by the JLS, and C++ is UB — changed to go through Double and saturate by the JLS,
the growing form by the same rule, and the answer of `Flush` filled in. The criterion: `testCharsetCoder` 41 → 43 cases (the test brings its own
`StubCharset` stub: the `Charset` base class deliberately leaves Contains/NewDecoder/NewEncoder to subclasses, and the stub must
fill them in; the generated header of that directory was stale, and it lined up only after deleting `libcore.cpp` and `_cdlc_generated_all.*` and rebuilding —
this line is already written into the pitfall list of testing.md, and this batch stepped on it solidly again). **StringFactory.h was not deployed to
inc before, and one COPY line was added** (the test needs the static entry of StringFactory). Both mutation groups were red;
the release full suite is 243 binaries / 242 passed / 0 failed / 8 skipped / 3865 cases, zero failures;
aubsan testCharsetCoder 43/43, zero reports. The saturation guard has no direct criterion (it needs GB-scale input), recorded as it is.
**Deployment check (a follow-up of this batch)**: the 556 headers under `libcore/inc` were compared one by one with `bin/target/<config>/inc`,
and of the 275 undeployed non-collaborator-class headers, 21 are actually referenced by tests (RealToString/System/ByteOrder/
the Buffers/BigInteger/FDBigInteger/the DateFormat family, and so on) — they compile, because of the 260 test
targets, **36** have `include_directories` carrying the source `-I libcore/inc`, and the other 224 look only at
the deployed directory: **the deployed directory is the outward contract**, and the 36 are the exceptions that can reach an internal header. So adding the deployment of `StringFactory.h`
is the right fix (in the same column as StringUtils.h/Math.h/CoreUtils.h), and of the other missing headers the only ones that should be added are
the ones in the `Factory/Utils` family that are really outward (after checking, all of them are already deployed, or are internal and deliberately not deployed: Native*, the C* collaborator classes
go by the cdlc generation path, and cca's InstanceFactory and IoUtils/MathUtils/LocaleUtils/MemUtils
are internal). **Recorded on the test side**: before including a source header in a test, first check whether it is deployed —
when the target has no `-I libcore/inc`, the compile error is "No such file", and the root cause is the deployment list, not the include.

**2026-11-04 (the text of a nested collection: a rejection of the inner layer has to be passed out; B193, see known-issues)**: following the shape of B33
up the rendering chain — the element of `AbstractCollection::ToString` goes through the runtime's `Object::ToString`
helper (which swallows the code), `CStringBuilder::Append(IInterface*)` the same, `Append(ICharSequence*)` calls
`seq->ToString` bare, and `Next`/`GetKey`/`GetValue` of `AbstractMap::ToString` are all bare — a rejection of the inner collection
(a window changed behind its back, the shape B33 armed) is swallowed into empty text + NOERROR. Four layers were fixed (both forms of Append go through
the element's own virtual ToString and propagate; the walks of Collection/Map fill in the answer and the guard), and along with the same family the two bare calls that B33's record named,
`AbstractSequentialList::GetIterator` and `HashSet::GetIterator`, were fixed together
(`Collections.cpp:709` checked, already fixed). The criterion: testVector 27 → 28 cases (an armed window as an element, the outer
text, and StringBuilder, the same answer in three places), and each of the two mutation layers turned red; the guards of Append(ICharSequence*) and the Map walk
are unreachable under that case's schedule, recorded as it is. **Recorded on the test side**: `ToString` is on the `IObject` face and not on
ICollection/IList; `IStringBuilder` is in `como::core` (not como::util); constructing
CStringBuilder in a test needs the full qualification. The release full suite is 243 binaries / 242 passed / 0 failed / 8 skipped /
3866 cases, zero failures.
**A correction (the same day, the stub of B192)**: `NewDecoder`/`NewEncoder` of `StubCharset` originally answered
`E_UNSUPPORTED_OPERATION_EXCEPTION` — **violating the contract of `ICharset.cdl`,
"Always answers NOERROR"**, and the test stub itself became a bad sample. Changed to delegate to a real UTF-8
(the decoder/encoder of `CharsetFactory::ForName("UTF-8")`, answering NOERROR and giving a real thing).
Along the way, "deliberately left to subclasses" was checked to the source: in Android's `java.nio.charset.Charset`,
`contains`/`newDecoder`/`newEncoder` are three abstracts (lines 790–807),
`canEncode()` has a body in the base class (line 822), and `name()`/`aliases()` are final — COMO's
`Charset` base class mirrors them (the default of `CanEncode` is `true`), and the only implementer is CharsetICU.

**2026-11-04 (a rejection of a walk is swallowed in the eight loops of AbstractCollection; B194, see known-issues)**:
a white-box sweep found 8 places in `AbstractCollection.cpp` of the comma writing `while (it->HasNext(hasNext), hasNext)` and
several bare `it->Next(e)` — B33 fixed only the one place in ToString, and Contains/Remove/ContainsAll/AddAll/
RemoveAll/RetainAll/FinishToArray×2 are all bare. What is swallowed is the CME of "the collection was changed after the walk was set up": before the change,
one measured **dead loop** (`HasNext` refuses and does not write `hasNext` → the leftover value is true → Contains loops without end,
rc=124) and the shape "a short array / not in + NOERROR". The fix: all 8 loops were changed to **before entering the loop and at the bottom of every turn
`FAIL_RETURN(it->HasNext(hasNext))`, `while (hasNext)`**, and the bare Next inside the loop was given FAIL_RETURN.
The criterion (the collections directory +3 cases): a self-made `StubCollection194 : AbstractCollection` +
`RefusingIterator194` (the first two steps real, and afterwards a walk that answers CME) — **determinately** feeds the rejection into the production loop,
and the three questions ToArray/Contains/RemoveAll each answer CME. **The mutation recorded as it is**: after removing the guard of Contains, the criterion
is all green instead (the reason is still to be looked up — the behavior after the mutation does not match the dead-loop reasoning, left as a subject for the next batch); in the before-the-change comparison,
the rc=124 dead loop of Contains is solid evidence. **Recorded on the test side**: a test stub of a subclass of `AbstractCollection` needs
`COMO_INTERFACE_IMPL_2(Stub, como::util::AbstractCollection, ICollection, IIterable)`
(the base class is two faces), and `IID_IIterable` is in `como::core`; the `HasNext` comment of `IIterator.cdl` writes
"Always answers NOERROR", which conflicts with the Java semantic (hasNext throws when comod), and the contract comment has been changed.

**2026-11-04 (the same-family cleanup of B194: 57 comma walks in the whole library; B195, see known-issues)**: B194 fixed only
one file, AbstractCollection, and a whole-library grep (the wide form `HasNext(\w+), ?!?\w+`) still had **57 places** spread over
16 files (AbstractMap 13, Collections 7, AbstractList 5, AttributedString 5, Charset 5,
LanguageTag 4, IdentityHashMap 3, AbstractSet 3, and so on). The uniform fix was upgraded to **"ask again at the head of the body"**:
`while (true) { FAIL_RETURN(X->HasNext(hasNext)); if (!hasNext) break; <the original body> }` — also semantically correct for a loop
whose body contains `continue` (the original comma asks every turn, and a rejection is swallowed into a leftover value; the new form asks again every turn and propagates the rejection).
Of the 57 places, 51 while forms were changed automatically, 4 if forms (`HasNext(...), !hasNext`) were changed by hand, and 2 places in
**the constructor of UnicodeLocaleExtension** cannot propagate (a constructor has no return value, and the return of FAIL_RETURN
is illegal) — **restored to the original and recorded as it is**. Another 5 places, in a context that is not void and not an ordinary return, were handled one by one by semantics:
void functions (ExpiringCache::Cleanup, DeleteOnExitHook::RunHooks, Charset::Put) were changed to
**end the loop the moment there is a rejection** (`if (FAILED(...)) break;`, which cannot propagate but removes the dead loop and the continued driving of a walk that has already refused);
`LanguageTag::ParseLocale` (returning AutoPtr<ILanguageTag>) **returns nullptr** the moment there is a rejection (the tag
was not built, and the caller reads it as there being no tag). The criterion: testHashMap 63 → **64 cases**
(`MapHashCodeIsTheSumOfTheEntryHashes`: Map.hashCode = Σ(entry.hashCode) =
Σ(key^value), locking the normal-path semantic of AbstractMap::GetHashCode — its rejection propagation is isomorphic to Equals,
and a walk cannot be injected with a real class, so the criterion is recorded as "the normal path locked"). A self-correction during the fix: the first version's header line
kept the original comma condition (only the ask-again at the head of the body was inserted, and the condition was still there) — the 16 files were restored and rerun; the three contexts of constructor / void / non-integer
return are the boundary of this batch, handled one by one by semantics. **Recorded on the test side**: constructing an integer in testHashMap
uses `CoreUtils::Box` (CInteger is in an independent namespace of core2.cdl; do not write como::core::CInteger).

**2026-11-04 (the self-drain check of drainTo missed one queue; B196, see known-issues)**: a white-box check of
the self-drain protection of the `DrainTo` family — Java's `BlockingQueue.drainTo` specifies that `c == this` throws
`IllegalArgumentException` (dequeuing is enqueuing, and a drain never ends). Compared one by one across the whole library: the `BlockingQueue`
shared base class, `LinkedBlockingDeque`, `DelayQueue`, and `SynchronousQueue` all have
`c == (ICollection*)this → IAE`, and **only `PriorityBlockingQueue` lacks it** — before the change,
`queue.DrainTo(queue)` runs the poll+add loop with MAX_VALUE as the upper bound (the criterion case before the change, rc=124:
30 seconds and it does not finish). The fix added the same check; the criteria +2 (self-drain refused, and `maxElements=0` takes 0 items and
the queue is as it was). **The checking method recorded**: this kind of "protection consistency" check has to name and compare every implementation — a shared
base class having the protection does not mean every subclass that overrides it inherited the correct entry (PBQ implements DrainTo itself and
does not go through the base class). Regression: the release full suite is 243 binaries / 242 passed / 0 failed / 8 skipped /
3872 cases, zero failures.

**2026-11-04 (the arithmetic and the two walks of the List contract; B197, see known-issues)**: a white-box check of
`AbstractList::Equals/GetHashCode` — Java's List contract: two lists with the same order and the same elements are equal (across implementations),
and the hash is a 31 reduction (starting from 1, 31*hash+element). Inside `Equals` a **form that B195 missed** was caught: a **two-walk
comma chain** (`e1->HasNext(hasNext1), e2->HasNext(hasNext2), hasNext1 && hasNext2` — B195's
single-walk regex cannot catch it) and a bare `Next`; the 31 reduction of `GetHashCode` is correct, but a bare `Next` swallows the code (e empty →
hash += 0 and NOERROR). The fix is the same family: before entering, at the bottom of every turn, and at the close, two questions each of `FAIL_RETURN`, and the close keeps Java's
`!(e1.hasNext() || e2.hasNext())`. Along with the same family, `c->GetSize(...), GetSize(...)` of `AbstractSet::Equals` (the answer is dropped, and `othSize`
is compared uninitialized) and the bare `Next` of `GetHashCode` were fixed. The criterion: testCollections 78 → **79 cases**
(`ListsOfDifferentMakesAgreeOnEqualsAndHash`: ArrayList and Vector equal each other across implementations, the hashes
are the same value, the arithmetic 29824 locks the 31 reduction, and different lengths are not equal). **Mutation**: changing 31 to 37, the criterion is red (the locking power of the formula
is confirmed); the mutation of Equals swallowing the code is the same shape as B194 (a single thread does not trigger it, and the stub criterion has already proved the semantic of the fix).
**A self-correction recorded**: after the mutation, restoring with `git checkout -- <file>` rolled the uncommitted B197 fix back together with it
— reapplied; **restoring a mutation check must use a cp backup, and cannot use git checkout** (it rolls uncommitted
fixes back along with it). Regression: the release full suite is 243 binaries / 242 passed / 0 failed / 8 skipped /
3873 cases, zero failures (+1 is this batch's criterion).

**A correction and a completion (the same day, B197)**: the previous entry said "a real class cannot inject a refusing walk" — **the claim was wrong**:
the `obj` side of `AbstractList::Equals` is an interface parameter, `GetListIterator` is a virtual call, and **a refusing walk
can be injected** (`StubList197 : AbstractList` overrides `GetListIterator`/`GetIterator`), and
what is used is the refined form B194 left — **HasNext refuses and Next always has goods** (`RefusingListIterator197`),
so a rejection can leave only through the guard of HasNext. The criteria +2 (`WhatTheComparedWalkRefusesComesOutOfEquals`:
a real ArrayList compared with a refusing stub, before the change rc=1 answering something other than CME, and after the change CME; `WhatItsOwnWalkRefusesComesOutOfItsHash`:
the rejection propagation of GetHashCode — that loop was already fixed by B194, green before the change, and the value of the criterion is locking the normal path).
testCollections 78 → 80 cases. **The comparison method recorded**: a before-the-change comparison has to name the commit before the fix
(`git show <the commit before the fix>^:<path>`), and `git show HEAD:` after the commit gets the fixed version itself,
so comparing is the same as not comparing.

**2026-11-04 (the delegation chain of a synchronized wrapper also goes through the static helper; B198, see known-issues)**: a check of
the equality semantic of the Collections wrapper family — `SynchronizedMap` virtual delegation (with a self short-circuit and a lock) ✓,
the pointer semantic of `SynchronizedSet` agrees with Java (`SynchronizedCollection` does not inherit
`AbstractCollection`, and Object.equals is the pointer semantic) ✓, `Checked*` virtual delegation ✓ —
**only `SynchronizedList::Equals/GetHashCode` go through the runtime static
`Object::Equals(mList, obj)`/`Object::GetHashCode(mList)`**: Java's
SynchronizedList overrides both of these and delegates to the inner layer's **virtual** equals/hashCode (when the inner layer refuses, it
throws outward), and the static helper takes the value and does not propagate — a rejection of the inner layer is swallowed into "not equal / the hash was not said". Changed to
`IObject::Probe(mList)` virtual call + FAIL_RETURN. The criterion +1
(`WhatTheWrappedListRefusesComesThroughTheWrapper`: an always-refusing inner layer wrapped into
`CreateSynchronizedList`, before the change rc=1 with two places 0 against CME, and after the change it passes through).
**Recorded on the test side**: when the mutex of `CreateSynchronizedList(list, mutex)` is passed nullptr,
the wrapper uses itself as the lock (the constructor comment is the contract); an always-refusing stub overriding Equals/GetHashCode directly
is the cheapest (no need to build a refusing walk). Regression: the release full suite is 243 binaries / 242 passed /
0 failed / 8 skipped / 3876 cases, zero failures (+1 is this batch's criterion; the two criteria of the previous batch that inject on the obj side
are counted into the suite for the first time this time).

**2026-11-04 (a rejection of an element's own equals/hash passes through a collection's question; B199, see known-issues)**:
after the delegation chain of B198 was cleared, the largest face is left: **element comparison**. The runtime's static
`Object::Equals(x, y)`/`Object::GetHashCode(x)` take the value and do not propagate — in Java
`o.equals(other)` refusing throws outward, and a collection's contains/remove/hash are swallowed all the way into
"it is not that / counted as 0". A new `libcore/inc/como/util/ElementEquals.h`
(`ElementEquals`/`ElementHashCode`, inline): it keeps every semantic of the static helper
(the same body is the same, a non-runtime object falls back to the address, null matched with null), and only changes "the virtual call was refused"
to propagate. Applied to the four Abstract brothers: `AbstractCollection::Contains/Remove`,
`AbstractList::Equals` (element comparison) / `GetHashCode`, `AbstractSet::GetHashCode`,
`AbstractMap::ContainsValue/ContainsKey/Remove/Get` (four places of **double swallowing**: the answer of the entry's
GetValue/GetKey is dropped together with the element comparison, filled in along the way), `AbstractMap::Equals`,
`SimpleEntry::Equals`, and the entry hash of two places of `Map.hashCode`. The criteria +2
(`WhatAnElementRefusesComesOutOfContains/ItsHash`: **two armed windows on the same bottom** as real elements
— the real-class injection of the B33 shape, before the change rc=1 with the two answers not CME, and after the change they pass through).
**The scope recorded as it is**: WhereIs of PriorityQueue, and the key comparison inside HashMap/TreeMap,
are still static swallowing, a batch left. **Recorded on the test side**: the holder of the criterion has to use a **class that does not override Contains**
(the window / Sublist go through AbstractCollection), and CArrayList/LinkedList both
have their own static-swallowing implementations; the cp when restoring a file always uses an absolute path (a relative path drifts with cwd).

**2026-11-04 (the first batch of closing B199: two bare CompareTo of TreeMap; B200, see known-issues)**:
the leftovers B199 named, checked against the table one by one: `PriorityBlockingQueue::WhereIs` was checked as **not swallowing the code** (the answer is already checked)
— but it judges equality by comparator order, which differs from Java's `PBQ.remove` (the equals semantic), **recorded and not fixed,
left for the reference-value probe batch**; two places in `TreeMap`, `Find`/`putIfAbsent`, of a bare `Integer cmp; k->CompareTo(..., cmp);`
— when it refuses, `cmp` is uninitialized, and the tree navigation takes a branch by garbage on the stack — while the `compare` helper in the same file
is already the deliberate choice "a rejection is 0" (its own people are inconsistent and then it earns credit), and the two places were uniformly changed to go through the helper.
**The criterion is recorded as it is as none**: before the change it is a UB of an uninitialized read, and there is no stable before-the-change shape that can be asserted.
The 38 inlined key comparisons of `HashMap/Hashtable/ConcurrentHashMap` (splitting the if nesting place by place) are left for a batch.
**Recorded on the document side**: the end of the B199 line in known-issues had a literal `\n` mixed in (a heredoc slip), and this round fixed it along the way.

**2026-11-04 (the semantic of WhereIs and the propagation, both cases fixed together; B201, see known-issues)**: the leftover of the B200 batch closed.
①The middle version of the B200 batch of `PriorityQueue::WhereIs` wrote `FAIL_RETURN` into a function that returns `size_t`
(when it refuses, the ECode is taken as an index, and Contains answers "it is in") — changed to the ECode version (`WhereIs(obj, at)`, and the call sites
in step); ②`PriorityBlockingQueue::WhereIs` judges equality by comparator order — a JVM probe confirmed that Java's
`PBQ.remove/contains` are the **equals semantic** (when the comparator considers "ab"/"cd" the same order,
`remove("cd")` answers false and "ab" is kept) — changed to the equals semantic (the ElementEquals propagation form).
The criteria +2 (pq's refusing key: `RefusingKey201` — **a subclass of AbstractList**, Equals always refuses,
CompareTo is stable; pbq's `ARemoveAsksEqualsNotTheOrder`: elements the comparator puts in the same order but equals does not
are not deleted by remove). **A self-correction during the fix recorded**: the middle version had been committed (`38ffb010`) and the ECode-version cpp
was not saved, so on restore there was a mismatch "the header is the ECode version, the cpp is the middle version" — **a fix that changes a signature must
commit the header / the implementation / the call sites as one set**. **Recorded on the test side**: a stub that is a subclass of `AbstractList` works, while
a two-face stub of `SyncObject+IComparable` does not compile in that TU (the reason was not gone into); when the error-code symbols are not complete, gcc's
error location goes off to the base-list (`libcore.h` carries the constants and the forward declarations, and an incomplete include chain has to be watched).
Regression: the release full suite is 243 binaries / 242 passed / 0 failed / 8 skipped / 3880 cases, zero failures
(measured, +2 is the two criteria of pq/pbq). The stub of the pbq criterion was changed through two versions: the two-face stub `SyncObject+
IComparable` failed to compile twice (the reason was not gone into, see known-issues B201), and switching to
an `AbstractList` subclass stub succeeded — the same kind as pq's `RefusingKey201`.

**2026-11-05 (the cleanup of the key/value comparison of the HashMap family — the ECode layer first; B202, see known-issues)**:
the inlined comparison of HashMap/Hashtable/ConcurrentHashMap left by B199 was started. **A surprise of verifying the scope**: the comparison of HashMap is hidden in
**two inner helpers that return `AutoPtr<Node>`** (getNode/putVal/removeNode) — `FAIL_RETURN`
landing on them is the compile error "an ECode returned as an AutoPtr" — **propagation needs the helper signatures changed first** (an ECode
out-parameter), involving every call site of Get/ContainsKey/Remove and so on, **left for a batch to do as a set**. This round first took **what the ECode layer
can reach**, `ContainsValue` (a public entry, directly comparable): the static double shortcut was replaced with `ElementEquals(value, v)`
propagation. The criterion +1 (`WhatTheNamedValueRefusesComesOutOfContainsValue`: an always-refusing value stub wrapped into a
map, and containsValue should be CME — before the change rc=1 answering NOERROR). **Recorded on the test side**: the always-refusing stub stepped twice on
an `IInterface` ambiguity (the interface parameter of `COMO_INTERFACE_IMPL` cannot be the IInterface root, and static_cast
has to go through the `como::util::IList` face in one hop); **a stub class inheriting `AbstractList` is the steadiest form, verified again and again across these three batches**.
Regression: the release full suite is 243 binaries / 242 passed / 0 failed / 8 skipped /
3881 cases, zero failures (measured, +1 is this batch's criterion).

**2026-11-05 (the memcpy of NativeThread::GetThreadName changed to strncpy — the proper handling of a gcc false positive)**:
the compile warning `-Wstringop-overread` ("reading 64 bytes from a region of size 0") lands on
`memcpy(snapshot, mNameText, sizeof(mNameText))` of `GetThreadName` — a white-box check found it to be
**a false positive of gcc 11**: `mNameText` is a fixed-length member array `char[64]` (NativeThread.h:450), the write side
first memsets the whole and then copies in truncated by length (guaranteeing a \0 ending), and the read side's memcpy takes the whole array — no error inside the bounds.
The false positive comes from gcc 11's `__builtin_object_size` failing the object-size analysis of "a member array + several layers of inlining (the lambda of Attach)
+ a lambda capture" (a minimal probe confirmed: a single base IComparable passes, SyncObject+
IComparable with two bases hangs, on the same chain as the member array). The handling: memcpy changed to **strncpy** (mNameText is guaranteed
to end with \0, semantically equivalent; snapshot[64] is the fallback), avoiding the false-positive path. testThreadGroup 10/10,
testThreadCli 20/20 green (no behavior change). **Recorded**: for a false positive of gcc 11's object-size analysis,
rewriting the way of reading is better than suppressing it with a pragma; the checking order for a warning of the same family — first prove the member is a fixed-length array, then prove the write side
is inside the bounds, then prove the read side is the whole, and only when all three are in place may a false positive be asserted.

**2026-11-05 (the signature change of HashMap's inner helpers; B203, see known-issues)**: the leftover of B202
closed as a set — GetNode/PutVal changed to the ECode out-parameter version (GetNode(hash, key, node), PutVal(...,
oldValue)), the comparison replaced with ElementEquals propagation, and all 11 call sites (Get/ContainsKey/Put/
PutIfAbsent/Remove/CloneImpl/KeySet/EntrySet/the two iterators/six places of LinkedHashMap)
FAIL_RETURN — a rejection propagates all the way from the bucket comparison to the public entry. The criteria +2: the Get of a refusing key should be CME
(really rc=1 before the change), and the behavior of deleting the tail of the same bucket chain is locked (a/b survive). **Two items recorded as they are**: ①while rewriting PutVal
the if/else-if chain lost the PutTreeVal branch (a treeified bucket would silently not put) — put back on the spot,
and the reference table of testHashMap locks it; ②it was once inferred that the linked-list walk of RemoveNode lacked advancing the predecessor — a misreading
(there is p = e; inside the do-while), and the criterion being green before the change is the correct result. **Contagion recorded**: changing a signature infects
LinkedHashMap (six call sites) and two collection views / iterators — **a backup must cover every file being changed, in one go**
(this round, when the HashMap pair was restored first, LHM.cpp was not matched, it would not compile, and a round was redone). Leftover:
the treeified-bucket comparison of TreeNode, and the same pattern of Hashtable/ConcurrentHashMap. Regression: the release full suite is 243 binaries /
242 passed / 0 failed / 8 skipped / 3883 cases, zero failures (measured, +2 is the two criteria).

**2026-11-05 (the cleanup of ten comparisons of Hashtable — a dividend of the form; B204, see known-issues)**: the second cleanup batch of the B199 family.
The ten element/entry comparisons of Hashtable **are all in ECode functions** (no AutoPtr inner helper of HashMap blocking the way)
— ElementEquals + FAIL_RETURN go straight on: five key comparisons (keeping
the `e.key.equals(key)` direction of Java Hashtable), the value of Contains, the value delegation of Equals,
the key of putIfAbsent, and two places of **entry-object comparison** of EntrySet (what is compared is the entry itself, not the key),
and the key/value double comparison of Entry::Equals. The criterion +1 (`WhatTheKeysOwnEqualsRefusesComesOutOf
ContainsKey`: an always-refusing key stub — really rc=1 before the change). **Recorded**: the comparison direction of Java Hashtable and HashMap
is different (the former `e.key.equals(key)`, the latter `key.equals(k)`) — a historical leftover, and COMO keeps
each side's own direction. Leftover: 20 places of ConcurrentHashMap (including an independent TreeNode), and the TreeNode::Find chain of HashMap.
Regression: the release full suite is 243 binaries / 242 passed / 0 failed / 8 skipped /
3884 cases, zero failures (measured, +1 is this batch's criterion).

**2026-11-05 (the signature change of the three functions of a treeified bucket; B205, see known-issues)**: the leftover of B203 closed —
Find/PutTreeVal/GetTreeNode of TreeNode changed to the ECode out-parameter version, the comparison replaced with ElementEquals, and the recursion and
the three call sites of HashMap (the treeified branches of GetNode/PutVal/RemoveNode) are all FAIL_RETURN (the AutoPtr
type difference uses a local conversion: the out-parameter of GetNode is Node, and what the tree lookup gives is TreeNode). The criterion +1
(`WhatTheKeysOwnEqualsRefusesComesOutOfATreeifiedBucket`: 64 fillers hold the table past
MIN_TREEIFY_CAPACITY + 9 same-hash keys (the 9th triggers treeification), and then Get of a refusing key — after the change CME,
and a Find print confirms the treeified path was walked). **The comparison recorded as it is**: the real before-the-change comparison of the treeified path did not turn red (before the change
Get(refusing) also answers NOERROR, and the swallowing point is not in the Find comparison itself, or the chain has a propagation that was not understood) — the criterion is kept
as locking the behavior after the fix; the lesson of the three-step verification (a fixed-length array / the write side inside the bounds / the read side the whole) does not apply here, still to be gone into.
**The construction of the criterion recorded**: treeification needs two conditions met at the same time — the table ≥ MIN_TREEIFY_CAPACITY(64) (64
fillers hold the table) + a same-hash chain reaching TREEIFY_THRESHOLD(8) (the 9th same-hash key triggers it) — putting only
8 same-hash keys does not treeify. Regression: the release full suite is 243 binaries / 242 passed / 0 failed /
8 skipped / 3885 cases, zero failures (measured, +1 is this batch's criterion).

**2026-11-05 (the cleanup of ConcurrentHashMap, and one high-risk dead loop; B206, see known-issues)**: the third cleanup batch of the B199 family.
①**The READER branch of TreeBin::Find lacks a break** — CAS adds a read lock, FindTreeNode finishes looking and does not break and does not advance
e, the loop returns to the top and e is still the head of the bucket → another read lock is added → **after treeification any get hangs forever**. Java's TreeBin.find
has a break at the same position. It had never been triggered before because **the keys of the reference table all have different hashes, and no bucket was really treeified** —
the lesson that **the reference table has zero coverage of the treeified path** (a criterion has to manufacture the structural shape on purpose, and cannot rely only on the existing key distribution).
The criterion (64 fillers + 9 same-hash keys treeifying) really hangs before the change with rc=124, and after the change answers NOERROR — the criterion
was honestly changed to lock "an answer can be got", and the comparison propagation of FindTreeNode (the criterion raised to a CME expectation) is left for a batch. ②The
ten ECode-direct comparisons of ConcurrentHashMap (Get/ContainsValue/PutVal/ReplaceNode/Equals/Node::Equals/
MapEntry::Equals/ValuesView::Remove/EntrySetView::Contains) were replaced with ElementEquals propagation.
The Find/TreeBin/FindTreeNode chain keeps the static swallowing (a signature change infects in the same pattern as HashMap) and is left for a batch.
**The comparison method recorded**: a real before-the-change comparison needs "rolling the source back + rebuilding the test" as a pair — this round, after a stash restore, the test
binary was not rebuilt, the filter matched 0 cases, and it was falsely green once. Regression: the release full suite is 243 binaries / 242 passed
/ 0 failed / 8 skipped / 3886 cases, zero failures (measured).

**A supplement to B206 (the same day)**: while rewriting the linked-list walk of ReplaceNode, `oldVal = ev;` was once lost — the structural deletion is correct
(the size shrinks) but the delivery of the old value is missing (prev is all empty), and the test was red at once (ManyKeysPutInAndHalfOfThemDropped
and 20 other cases), and after a print confirmed it (keySame=1 and the delivery missing) it was put back. **The lesson**: when rewriting a complex block that has a return value,
**the delivery of the return value / the out-parameter is part of the structure** — inventory the out-parameter list first and then start. The criterion added
`RemovingManyKeepsHandingBackTheOldValues` (the old-value delivery of a single-threaded bulk remove of 512 elements,
testConcurrentHashMap 49 → 50 cases).

**2026-11-05 (the whole signature change of the ConcurrentHashMap treeification chain; B207, see known-issues)**: the leftover of B206 closed —
the whole chain of ConcurrentHashMap's FindTreeNode/TreeNode::Find/TreeBin::Find/TreeBin::PutTreeVal/GetTreeNode
was made ECode out-parameters (the base-class virtual `Node::Find(h, k, node)` + the two overrides ForwardingNode/ReservationNode
in step, recursion propagating), and the call sites of Get/PutVal/ReplaceNode are all FAIL_RETURN. The criterion was upgraded:
the expectation of TreeifiedBin was **raised from NOERROR to CME** (the upgrade that closes the B206 batch's "honestly changed to lock NOERROR",
testConcurrentHashMap 50/50 green). **Recorded**: rewriting the compare block of PutTreeVal lost one closing
`}` (put back after the compiler located it) — the error output of make -j16 is out of order and once misled the location, and **the first error of a single-file compile**
is the true sight. With this the ConcurrentHashMap family is all closed. Regression: the release full suite is 243 binaries /
242 passed / 0 failed / 8 skipped / 3887 cases, zero failures (measured).

**2026-11-05 (the equals/hashCode of UnmodifiableCollection is the opposite direction from Java; B208, see known-issues)**:
a same-family miss while the B198 batch was checking the Synchronized family — the wrapper-class semantic of Java is **layered**: `UnmodifiableCollection`
does not override equals/hashCode (**the wrapper's own identity** is the answer; a JVM probe: the wrapper answers
false against the same list behind it); while its three inheritors **UnmodifiableSet/List/Map all override and delegate** (a Set probe: true,
hashCode=97, that is, the collection behind it). COMO's UnmodifiableCollection delegates to mC instead — the direction is reversed.
The fix: Equals changed to the identity semantic, GetHashCode changed to SyncObject::GetHashCode (identity). The criterion +1
(`TheCollectionWrapperAnswersWithItsOwnIdentity`: a list wrapper delegates true, hash 32=31*1+1
(the same arithmetic as B197), and a collection wrapper's identity is false — really rc=1 before the change). **The comparison method recorded**: a stash
comparison takes the criterion away with it (the filter matches 0 cases and is falsely green), **roll back only the production file, and leave the criterion in the work area**.
**Recorded**: CreateUnmodifiableMap is not implemented (the code comment admits it, and the caller gets an ordinary map) — an unimplemented
API. Regression: the release full suite is 243 binaries / 242 passed / 0 failed / 8 skipped /
3888 cases, zero failures (measured, +1 is this batch's criterion).

**2026-11-05 (CreateUnmodifiableMap landed; B209, see known-issues)**: the unimplemented
API recorded by the B208 batch landed — `UnmodifiableMap` (the three-piece query/equality set delegates, and every modification refuses) + `UnmodifiableEntrySet`
(the iterator hands out a wrapped entry: `SetValue` refuses; the set's add and delete refuse) + `UnmodifiableEntry` +
`UnmodifiableEntryIterator` + the `CreateUnmodifiableMap` factory; `CreateSingletonMap` was changed to go through
the factory (Java's singletonMap is immutable to begin with; the two callers were verified to be read-only). The criteria +2 (query delegation / modification
refusal / entry wrapping / the iterator's Remove). **Recorded**: the out-parameter form of a wrapper class has to be written as the interface's generated header writes it
(`AutoPtr<IInterface>&`, not `IInterface**`) — both compile errors were writing the form wrong; the access section of a nested class
(public:) has to be explicit, and the private section in the middle of the Collections class swallows a class declared later.
Regression: the release full suite is 243 binaries / 242 passed / 0 failed / 8 skipped /
3890 cases, zero failures (measured, +2 is the two criteria of this batch).

**2026-11-05 (the first test project of ConcurrentSkipListMap; B210, see known-issues)**: the fourth cleanup batch of the B199 family
+ a new test project landed — `ConcurrentSkipListMap` had **zero tests** before, and the new project
`test/libcore/como/util/concurrent/skiplistmap/` (three cases: a value's rejection passing through ×2, order and value).
The walk-through record: the CSLM implementation is of good quality (the skip-list walk-through / the Java semantic of the comparison direction is aligned clearly); the static double comparison of ContainsValue
was replaced with ElementEquals propagation. **The test project recorded**: the entry of a test main.cpp is
`ECode Main(Array<String>&)` + `#include <test/gtest.h>` (the COMO wrapped version, with
`InitGoogleTest(Array<String>&)`); **the libcore.so of the dbg/aubsan tree and the rls tree must not be copied across**
(a dbg version copied into the rls bin once caused the whole suite of 244 tests to fail over a wide area). Regression: the release full suite is 244
binaries / 243 passed / 0 failed / 8 skipped / 3893 cases, zero failures (measured, +3 is the three criteria of the new project).

**2026-11-06 (full-audit batch one: the Buffer state machine / the Java difference of the Wrap boundary; B211, see known-issues)**:
following "execute module by module", ConcurrentSkipListSet was walked through first (a 107-line thin wrapper, delegating to CSLM method by method,
the `Add`/`Remove` judgments equivalent to Java's putIfAbsent/remove; the `skiplist` project already has 23 Java
difference sequences covering an empty collection's NoSuchElementException, the NPE of null, and the CCE of something incomparable) — **no defect
that needs fixing was found, the risk is ruled out**, and a bug was not forced. Turned to the java.nio.Buffer state machine, compared method by method against the JDK:
the truncation and the clearing of mark of SetPosition/SetLimit, the InvalidMarkException of Reset, and the Long overflow prevention of CheckBounds
all agree; `mMark = -1` has an initial value, and the uninitialized risk is ruled out. **B211 was found and fixed (high)**:
an illegal window of ByteBuffer::Wrap is silently accepted — Buffer::Constructor drops the ECode of SetLimit/
SetPosition, the off+len of HeapByteBuffer is Integer overflow UB, and Wrap lacks Java's
IAE→IOOBE mapping. A JVM probe (WrapProbe.java) took the reference values of 6 questions, and the criterion includes the legal-boundary wrap(4B,4,0)
and 4 groups of illegal windows (including the MAX+1 overflow); before the change rc=1 (NOERROR silently), after the change green, typedbuffers
24/24 green, and the aubsan tree has no runtime error. **Recorded**: the public-base-class fix benefits 6 kinds of typed buffer;
the leftover judgment of the previous batch, "the exception type is still IAE", has been falsified and corrected by the Java-difference criterion of B212 (the 6 kinds already had CheckBounds); **the B59 soak long run** (the ledger probe
is already ready) did not get a valid result this round because a long wait was interrupted, and "no imbalance" is not claimed. Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3894 cases, zero failures (measured, +1 is the B211 criterion).

**2026-11-06 (B212: a Java difference falsifies the leftover judgment of the previous batch, a risk-ruled-out batch)**: the previous batch, B211, recorded
"the illegal window of Wrap of the other 6 kinds of typed buffer returns IAE, which differs from Java's IOOBE".
This batch took the reference values of 6 kinds × 5 questions with the JVM probe `TypedWrapProbe.java` (a legal wrap(4,0) gets
pos=4 lim=4 cap=4; (5,3)/(-1,2)/(0,5)/(MAX,1) are all IndexOutOfBoundsException),
and appended the template criterion `WhatJavaAnswersOfABadWrapWindowInEveryKind` to typedbuffers
(`RUN_EACH_KIND` dispatches 6 kinds, 30 difference assertions in all). **Green before the change**: a file-by-file walk-through confirmed that all 6
`Heap*Buffer::Constructor` first `FAIL_RETURN(CheckBounds(off, len, size))` —
that guard sums with Long to prevent overflow and returns IOOBE, so the later `off + len`, after the guard passes, cannot
overflow (off+len <= size <= INT_MAX). **Conclusion: the 6 kinds already agreed with Java, and no fix is needed**;
the only one that ever lacked that guard is HeapByteBuffer, which is exactly what B211 filled in. **The leftover judgment of the previous batch was wrong, and
the B211 line of known-issues has been corrected in step**. The aubsan-tree criterion is rc=0, with no runtime error / ASan report.
`testTypedBuffers` 24 → **25 cases, all green**. Regression: the release full suite is 244 binaries /
243 passed / 0 failed / 8 skipped / 3895 cases, zero failures (measured, +1 is the B212 criterion).

**2026-11-06 (the first valid measurement of the B59 ledger probe; a parallel line, not a fix)**: the aubsan tree
`dbg.address-undefined`, a 16-thread `comoConcurrentSoak`, a 30s window, seed
20261099 for three rounds + 20261013 for one round + 20261018 for one round, all five rounds rc=0,
0 `LEDGER-IMBALANCE` lines, no ASan report, and the gauge answers nothing was lost. **The three pitfalls of the gauge have been cleared up**:
the make target is `comoConcurrentSoak`; the aubsan tree path is `como.linux.x64.dbg.address-undefined`;
the `m` suffix of `--duration` is not recognized (`1m` is taken as 1 hour, and it must be written `30s`/`60s`),
and a long window run in the background was interrupted by a long wait several times, and a valid result was got only after changing to a short round run in the foreground.
**The boundary of the conclusion**: five short-window rounds cannot claim that B59 is fixed — that UAF is probabilistic and strongly related to the load,
and the original entry's "a single seed, 601 seconds, zero reports" has been falsified by the crash of seed 20261099; the risk level is still high,
and the UAF tail is not closed. The next step needs a 120s×6-round statistic without long-wait interference, or the ledger looking up the extra-decrement points.

**2026-11-06 (B213: a difference walk-through of FloorDiv/FloorMod/Round of java.lang.Math, a risk-ruled-out batch)**:
following task item one, the numeric boundary of java.lang was chosen. Compared method by method against the JDK: the inline
FloorDiv/FloorMod of `Math.h` special-cases `MIN/-1` in advance (avoiding the signed divide-by-zero / overflow UB of C++), and uses `x % y`
instead of `r*y` to avoid a product overflow; the NaN propagation and the -0.0 special case of Max/Min, the unsigned overflow prevention of Signum,
and the NaN/infinity/half semantic of Round all agree with Java. All four ECode methods of `CMath` already return
`E_ARITHMETIC_EXCEPTION` for `y==0` (Java's ArithmeticException), and
`Math::FloorDiv/Mod` have no other direct callers (a direct C++ call needs the caller to guarantee that y is not zero, which is
a deliberate design difference of the error-code system, not a migration error). The JVM probe `FloorProbe.java` took the reference values:
`(1,0)`→ArithmeticException, `(MIN,-1)`→div=MIN mod=0, `(-1,2)`→(-1,1),
`(1,-2)`→(-1,-1). The existing `TestFloorDivisionAndRemainder` and `TestRounding` already cover
5 groups of differences, MIN/-1, the Long boundary, NaN and infinity, and **the only gap is that the divide-by-zero error path has no criterion**.
This batch appended `WhatJavaAnswersOfAFloorDivisionByNothing` (one question each of the four ECode methods),
green right after the change, and `testCMath` 10 -> **11 cases, all green**. **Conclusion: the Math module has no defect that needs fixing,
the risk is ruled out**, and a bug was not forced. Regression: the release full suite is 244 binaries / 243 passed / 0 failed /
8 skipped / 3896 cases, zero failures (measured, +1 is the B213 criterion).

**2026-11-06 (B214: a swallowed code of the B194 family that the whole-library bare-call scan found, a real-defect batch)**:
after several modules in a row (ConcurrentSkipListSet, Math, ThreadPoolExecutor, CountDownLatch,
the Collections utility methods, 6 kinds of typed buffer) were all "risk ruled out" on the walk-through, it was changed to a systematic scan by the defect history:
1982 ECode method names in the whole library, 3229 bare-call statements (399 method names),
narrowed to the most dangerous 66 bare calls of `HasNext`/`Next`, and it was found that **AbstractMap.cpp and
HashMap.cpp are what B194/B195 missed**: `it->Next(e);` in ContainsValue/ContainsKey/
PutAll/ToString of AbstractMap is still a bare statement (10 places), and `IMapEntry::Probe(e)->
GetValue(v)`/`GetKey(k)` are dropped in a comma expression or a bare statement (4 places, with no Probe null check);
HashMap::CloneImpl even calls `it->HasNext(hasNext);` bare (a leftover value when it refuses can cause a dead loop).
The fix: all changed to FAIL_RETURN, and the Probe result is null-checked first. **The criterion**: reusing the stub pattern of B194,
`RefusingIterator214` (Next always answers CME) + `StubSet214` (a subclass of AbstractSet, which needs to fill in
the pure virtual ISet::Contains) + `StubMap214` (a subclass of AbstractMap, which only needs to override GetEntrySet),
injected into the two cases ContainsValue/ContainsKey; before the change rc=1 (answering another error code rather than CME), after the change green,
testCollections 84 -> **86 cases, all green**, aubsan rc=0 with no memory report. **Recorded**: B212/B213
are risk-ruled-out batches and do not occupy a defect row of the B table; the other 56 bare calls of `HasNext`/`Next` in the whole library are still to be reviewed batch by batch;
HashMap::CloneImpl has no injection criterion (entrySet is an inner class). Regression: the release full suite is 244 binaries /
243 passed / 0 failed / 8 skipped / 3898 cases, zero failures (measured, +2 is the two criteria of B214).

**2026-11-06 (B215: the next file left by B214, Hashtable, a real-defect batch)**: following the whole-library bare-call
scan, Hashtable.cpp was reviewed, and 5 blocks of exactly the same shape as B214 were found: PutAll's
`m->GetEntrySet(entries)`/`entries->GetIterator(it)`/`it->Next(obj)` and
`IMapEntry::Probe(obj)->GetKey/GetValue` are all bare statements; the loops of ToString and Equals
likewise swallow Next and the key/value of the entry, and have no Probe null check. The fix: all 5 blocks
FAIL_RETURN + a Probe null check. **The criterion design recorded**: `HasNext` of `RefusingIterator215`
answers true only once, and `Next` fills in a legal `AbstractMap::SimpleEntry` but returns CME —
deliberately making the before-the-change "neither crash on an empty entry nor dead-loop", but stably answer NOERROR (putting the refused
entry into the table), which exposes the swallowed code more clearly than a crash; before the change rc=1 (`Which is: 0`), after the change green,
testCollections 86 -> **87 cases, all green**, aubsan rc=0. **Not changed this batch (as it is)**: the bare call of `sb->Append` of ToString,
the static `IInterface::Equals`/`Object::Equals`, the swallowed code of `t->Get`/`t->ContainsKey` in the comma expression of Equals, and the bare calls of the other 13 files
(including the no-argument Next of InternalLocaleBuilder/LanguageTag, which first needs it made clear whether it is IIterator).
Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3899 cases, zero failures (measured, +1 is the B215 criterion).

**2026-11-06 (B216: 6 bare Next of the collection base classes, the third batch of the B214 family)**: following the whole-library bare-call
scan, AbstractSet::RemoveAll (two places), AbstractList::AddAll(index,c),
and Set/Remove/AddAll of AbstractSequentialList (three places) were reviewed, 6 places of `it->Next(...)` in all
still bare statements (HasNext has long been FAIL_RETURN). All changed to FAIL_RETURN. **The criterion path recorded**:
first two injections, `ICollection::AddAll` (which actually goes through AbstractCollection::AddAll, already fixed by B194) and
`CLinkedList::AddAll(index,c)` (overridden by AbstractSequentialList::AddAll),
were both green before the change; **the expectation was not lowered and the criterion's expectation was not changed**, and it was switched to `StubList216` (a direct subclass of AbstractList)
to hit `AbstractList::AddAll(index,c)` for certain, and only the third time got rc=1 before the change
(NOERROR silently accepted). The stub reuses B215's `RefusingIterator215` (HasNext true once,
Next fills a legal object but returns CME, avoiding a crash or a dead loop before the change). After the change green, testCollections
87 -> **88 cases, all green**, aubsan rc=0. **Not changed this batch (as it is)**: the bare calls in these functions of
`Remove(obj,&changed)`/`it->Set(obj)`/`Add(index++,e)`/`c->Contains(obj,...)`/
`it->Remove()`, and the bare calls of the other 10-plus files, still need to be reviewed batch by batch.
Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3900 cases, zero failures (measured, +1 is the B216 criterion).

**2026-11-06 (B217: the bare calls of TreeMap/TreeSet, the fourth batch of the family; no independent criterion, recorded as it is)**:
following the whole-library bare-call scan, TreeMap.cpp (5 places of the recursive extraction block of BuildFromSorted,
2 places of NavigableSubMap::EntrySetView::GetSize) and TreeSet.cpp (1 place of the fast path of AddAll
calling AddAllForTreeSet, a third layer of swallowed code) were reviewed. 7 places in all changed to FAIL_RETURN, and the Probe results of the entry and
the stream are null-checked first. **The criterion as it is**: the iterator of TreeMap comes from the internal implementation
or a private construction path, and injection needs implementing the 8 pure virtuals of ISortedSet, and the fast path also requires the Comparator
to match, which is costly and fragile; following the CloneImpl precedent of B215, this batch does not make an independent injection criterion,
does not invent coverage, and is covered by the stub criteria of the same family B214/B215/B216 and the release full-suite regression.
**A design difference confirmed**: Collections::Reverse itself is void (Java's reverse is void too),
and under the ECode system a rejection of the iterator/Set cannot be propagated, which is the deliberate difference of a void context already identified by B195,
the public contract is not changed, and it is only recorded. Regression: the release full suite is 244 binaries /
243 passed / 0 failed / 8 skipped / 3900 cases, zero failures
(measured, this batch has no new criterion, and the total is unchanged). **An inventory correction**: the 25 no-argument `itr->Next()` of InternalLocaleBuilder/
LanguageTag are `StringTokenIterator::Next()`
(returning String, not ECode), a false positive of the scan, not swallowed code, and they are excluded from the leftover list.

**2026-11-06 (B218: checking the false positives of the whole-library bare-call scan and converging the leftover surface, no code change)**:
after B214–B217, the remaining two forms were rechecked precisely:
- **A false positive of a FAIL_RETURN continuation line**: the first version of the regex took the parameter line of a cross-line `FAIL_RETURN(bb->Constructor(...))` in 6
  `ByteBufferAsXxxBuffer::AsReadOnlyBuffer` as a bare call; after rescanning by "an unclosed
  FAIL_RETURN( layer", the real bare `Constructor` calls are 36 places (originally 47).
- **A false positive of a non-ECode Next**: the 25 no-argument
  `itr->Next()` of `InternalLocaleBuilder`/`LanguageTag` are `StringTokenIterator::Next()` (returning `String`, not ECode),
  unrelated to the swallowed code of IIterator, and they are excluded from the leftover list.
- **Spot-checking the key call sites of the 36 places**: `ArrayList::SubList` and `Sublist::SubList` already have
  `FAIL_RETURN(SubListRangeCheck(...))` before construction, and `Sublist::Constructor` always returns
  NOERROR; `Condition::Constructor`, `LockForReading::Constructor`,
  `ReadLockView::Constructor`, and `WriteLockView::Constructor` only assign, and always NOERROR.
  These bare calls swallow no reachable error, and are a difference of code style; following "no unrelated refactoring" they are not changed,
  and a bug is not forced.

**Still to be reviewed (as it is)**: NewInstance of `CharsetDecoderICU`/`CharsetEncoderICU`,
`CoderResult`, `CodingErrorAction`, `FormattedFloatingDecimal`, `Currency`,
`ServiceLoader`, `TreeMap:920`, the cache construction of `ICU`/`TimeZoneNames`/`ZoneInfoDB`,
the field construction of `MessageFormat`/`NumberFormat`, the ThreadLocal construction of `BlockGuard`,
and the comma/bare calls of `Remove/Set/Add/Contains` in functions already fixed, `sb->Append` of ToString, and the static Equals. These need it confirmed one by one that "it is inside an ECode function + the called method has a non-
NOERROR branch + a criterion can be injected" before they are touched. This batch has no change in the test count and no production-code change.

**2026-11-06 (B219, continuing the inventory: the construction chain of the Currency/ServiceLoader kind, risk ruled out)**:
following the leftover list of B218, `Currency::GetInstance(String)` was spot-checked: `IsCurrencyCode` already intercepts an illegal code before construction
(returning null), and `Currency::Constructor(currencyCode)` only assigns and always
returns NOERROR, so the bare call at line 114 swallows no reachable error; Java's
`Currency.getInstance("INVALID")` throwing IllegalArgumentException is matched by the check in front.
**Conclusion: of the remaining 36 bare Constructor calls, the 12 places spot-checked (6 views,
two SubList of ArrayList, the Condition/view construction of four locks, Currency) are all
"the check in front already exists" or "the called method is always NOERROR", no reachable defect was found, and no unrelated refactoring was done.**
The next batch should turn to task item two (the crossing of object lifetime and concurrency) and task item three (reflection metadata,
ABI, RPC consistency), or continue checking the other construction chains not yet spot-checked (NewInstance of CharsetDecoderICU/
CharsetEncoderICU, CoderResult, FormattedFloatingDecimal,
ServiceLoader, TreeMap:920, the ICU/TimeZoneNames/ZoneInfoDB caches,
the MessageFormat/NumberFormat fields, BlockGuard ThreadLocal). This batch has no code and no
change in the test count.

**2026-11-06 (B220: the (this Map) identity judgment of ToString, a Java difference; a real-defect batch)**:
the reference values were taken with the JVM probes `ToStringProbe.java`/`SelfMapProbe.java`: a key/value whose equals is always true
gets `{KEY=V}`/`{K=KEY}` in the toString of Hashtable/HashMap/TreeMap
(Java uses `==`), while key=self/value=self gets `{(this Map)=V}`/`{K=(this Map)}`.
A whole-library scan found 4 places of `Equals(..., this)` judging `(this Map)`: the key/value of AbstractMap,
the key/value of Hashtable, of which 3 places use `IInterface::Equals` and 1 place (the
value of Hashtable) uses `Object::Equals`. **A self-correction**: the key-side criterion was green before the change, which proves
`IInterface::Equals` is in fact the identity semantic, and those 3 places agree with Java; by the evidence the defect was shrunk to
the one place of `Object::Equals`, and a bug was not forced. That place calls the value's own equals, miswrites a value that "answers
equal to anyone" as `(this Map)`, and swallows a rejection of equals. **The fix**: replaced with
`IInterface::Equals(value, (IHashtable*)this)`. **The criterion**: `AlwaysEqualKey220`
(a subclass of AbstractList, Equals always true, ToString answers KEY) + three cases (the key side ruled out,
the value side before the change rc=1 measured `Hashtable: {7=(this Map)}`, and the self-reference behavior locked), all green after the change,
testCollections 88 -> **91 cases, all green**, aubsan rc=0 with no memory report. **Ruled out**:
`Object::Equals(thisTz, otherTz)` of `DateFormat.cpp:301` is an equals comparison of two fields,
not an identity judgment, and the Java semantic is correct. **Leftover**: the static helper `Object::ToString(value)` of `Hashtable::ToString`
and the bare call of `sb->Append` (already recorded by B215).
Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3903 cases, zero failures (measured, +3 is the three criteria of B220).

**2026-11-06 (B221: the first batch of deep metadata criteria of task item three, a risk-ruled-out batch)**: task item three
previously had only `TestMetadataDescribesTheCoclass` checking Name/Namespace. This batch inventoried
the metadata face of `como/runtime/reflection/` (`CMetaCoclass::GetInterfaceNumber/
GetAllInterfaces`, `CMetaInterface::GetMethodNumber/GetAllMethods`,
`CMetaMethod::GetParameterNumber/GetAllParameters/GetOutArgumentsNumber`,
`CMetaParameter::GetIndex/GetIOAttribute/GetType`), and first suspected that "Get*Number, without first
BuildAll*, would return 0" — **ruled out by a source check**: when `CMetaCoclass` is constructed,
`mInterfaces(mk->mInterfaceNumber - 1)` is already fixed-length, and when `CMetaInterface` is constructed
`mMethods(CalculateMethodNumber())` is already fixed-length, and the lazy build only fills elements and does not change the length;
`GetOutArgumentsNumber` returns `mHasOutArguments` (the allocation count of CreateArgumentList),
not the number of out parameters, and it cannot be used for a count assertion. **The criterion**:
`test/libcore/como/core/cmath/main.cpp` added
`MetadataKeepsTheNumberOfMethodsAndTheOrderOfParameters`, walking every interface, every method, and every parameter of `CID_CMath`,
asserting that the interface/method/parameter counts agree with the arrays,
that a parameter's `GetIndex` equals the subscript, and that the method signature is not empty. Green before the change, `testCMath` 11 ->
**12 cases, all green**, aubsan rc=0. **The coverage boundary (as it is)**: it covers only the one
coclass CMath; the signature content, the parameter type and the IOAttribute direction, the ABI layout, the difference across compile configurations,
and the consistency of a reflection Invoke with a direct call are still not compared item by item, left for later batches.
Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3904 cases, zero failures (measured, +1 is the B221 criterion).

**2026-11-06 (B222: the swallowed rejection of CStringBuffer::Append(IInterface*), missed by B193)**:
Java's StringBuilder.append(Object) goes through String.valueOf(obj) to obj.toString(),
and a rejection throws outward; COMO's CStringBuffer uses the static helper Object::ToString(obj) (returning
String, which cannot carry an ECode), and a rejection is swallowed into ordinary text. **The key comparison**: the sister class
CStringBuilder::Append(IInterface*) was already changed, back in B193, to IObject::Probe(obj)->ToString
plus FAIL_RETURN (the comment is on record), and CStringBuffer did not follow, so the two builders' behavior forks.
The fix: changed to the same shape as CStringBuilder (null answers "null", a non-runtime object keeps the old path,
and the rest Probe plus FAIL_RETURN virtual ToString). **The criterion**:
`RefusingToString222` (a subclass of AbstractList, ToString always answers CME) + two cases
(before the change rc=1 measured NOERROR swallowing the code, and the ordinary-text behavior locked), all green after the change,
testStringBuffer **16/16 green**, aubsan rc=0. **Leftover (as it is)**: there are still 8 places in the whole library
of Object::ToString call sites that need a criterion one by one (AbstractStringBuilder::Insert,
CString.cpp:490, StringUtils.cpp:773/786, two places of Hashtable::ToString,
the logs of Thread/FieldPosition), and the bare calls of sb->Append of the whole block of Hashtable::ToString
are also not fixed (recorded by B215). Regression: the release full suite is 244 binaries / 243 passed / 0 failed /
8 skipped / 3906 cases, zero failures (measured, +2 is the two criteria of B222).

**2026-11-06 (B223: the whole block of swallowed code of Hashtable::ToString closed)**: the leftovers recorded separately by the three batches B215 (Next/GetKey/GetValue inside the loop),
B220 (the identity judgment on the value side), and B222 (append(Object) of CStringBuffer) were closed in one go. That function's `GetSize`,
`GetEntrySet`, `entries->GetIterator`, and 6 places of `sb->Append(...)` are all bare statements,
and the text of key/value again goes through the static `Object::ToString`, so a rejection of Java's `toString()` is
swallowed by two layers. **The fix**: the whole block changed to a full chain of `FAIL_RETURN`, and key/value changed to go through
`sb->Append(IInterface*)` — `sb` is `CStringBuilder`, and its `Append(IInterface*)`
already uses `IObject::Probe` plus `FAIL_RETURN` virtual ToString in B193, so a rejection propagates naturally;
the `this Map` identity judgment and the B220 fix are kept. **The criterion**: `RefusingToString223`
(a subclass of AbstractList, ToString always answers CME) + two cases of key/value, before the change rc=1 both red
(NOERROR), after the change green; **the behavior lock**: the three cases of B220 are still 3/3 green (a key/value whose equals is always true
is not written `(this Map)`, and key/value=self is still written), testCollections
91 -> **93 cases, all green**, aubsan five cases rc=0. **Ruled out**: `AbstractMap::ToString`
already uses `FAIL_RETURN(sb->Append(key))` in B214, the same propagation path, and does not need to be changed again.
**Leftover**: the other 8 call sites of `Object::ToString` (AbstractStringBuilder::Insert,
CString.cpp:490, StringUtils.cpp:773/786, the logs of Thread/FieldPosition) are still to be reviewed batch by batch.
Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3908 cases, zero failures (measured, +2 is the two criteria of B223).

**2026-11-06 (B224: the swallowed rejection of AbstractStringBuilder::Insert(Object))**:
following the leftover surface of `Object::ToString` of B222/B223, the base class `AbstractStringBuilder::
Insert(offset, IInterface*)` was reached: `return Insert(offset, Object::ToString(obj))`,
which does not match Java's `insert(int, Object)` (going through String.valueOf to obj.toString()),
and a rejection is swallowed by the static helper. **The fix**: changed to the same shape as B193's CStringBuilder::Append and
B222's CStringBuffer::Append (null answers "null", a non-runtime object keeps the old path,
and the rest IObject::Probe plus FAIL_RETURN virtual ToString); because the implementation is in the base class,
both builders, CStringBuilder and CStringBuffer, benefit at the same time. **The criterion**:
`RefusingToString224` (a subclass of AbstractList, ToString always answers CME) + two cases
(before the change rc=1 measured NOERROR, and the null behavior locks `abnullcd`), all green after the change,
testStringBuilder 31 -> **33 cases, all green**, aubsan rc=0.
**Not fixed this batch (as it is)**: `CString::ValueOf(IInterface*, String&)` is an ECode function of the same shape,
but the public entry is on a static-class interface and the criterion was not established, and following "do not fix code that has no criterion"
it is left for a later batch to clear up the entry first; `StringUtils::Format` returns String (not ECode), which is a design limit
already identified by B195; the Object::ToString of `Thread.cpp`/`FieldPosition.cpp`
is used only for log text, low risk. Regression: the release full suite is 244 binaries / 243 passed /
0 failed / 8 skipped / 3910 cases, zero failures (measured, +2 is the two criteria of B224).

**2026-11-06 (B225: an inventory of the reachability of the leftover surface of Object::ToString, no code change)**:
carrying on the static-helper swallowed-code family of B222/B223/B224, the remaining call sites were judged one by one:
- `CString::ValueOf(IInterface*, String&)` is an ECode function of the same shape, but
  of the 6 ValueOf overloads of `StringClass.cdl` (Boolean/Char/Array<Char>/
  Double/Float/Integer) **there is no IInterface* version**, and there is no internal caller in the whole library either,
  an unreachable implementation method that CDL does not expose. **Following "do not fix code that has no criterion" it is not changed,
  and the risk is ruled out** (the to-do recorded by B224 is closed with this).
- **Two call sites that the earlier scan missed were newly found**: `AttributeEntry::ToString` of `AttributedString.cpp:142`
  (ECode) uses `Object::ToString(mKey) + "=" +
  Object::ToString(mValue)`; `AttributeEntry::GetHashCode` of the same file (ECode)
  uses `Object::GetHashCode(mKey) ^ Object::GetHashCode(mValue)`, and both places swallow
  a rejection of the key/value (the B199 family). `AttributeEntry` is a class inside the file, but the `IMapEntry` handed out through
  `AttributedString::GetIterator` **is reachable**, and the next batch should
  build a criterion with a key stub that refuses ToString/GetHashCode and then fix it.
- `Object::ToString(n)` of `DecimalFormat.cpp:329` is on the numeric-formatting path
  (n is a Number), and needs its own criterion; `CStringBuilder.cpp:81` is the fallback path B193 kept for
  "a non-runtime object"; `StringUtils::Format` returns String (not ECode),
  a design limit already identified by B195; `Thread.cpp`/`FieldPosition.cpp` are only log text.
This batch has no production code and no change in the test count.

**2026-11-06 (B226: ToString/GetHashCode of AttributeEntry swallow a rejection)**:
carrying on the reachable defect located by the B225 inventory. The in-file class
`AttributeEntry` (IMapEntry) of `AttributedString.cpp` uses the static `Object::GetHashCode(mKey/mValue)` and
`Object::ToString(mKey/mValue)`, swallowing a rejection of the key/value into an ordinary hash/text;
Java's `Map.Entry` throws outward. **The criterion path** (a 6-step public chain):
`CAttributedString::New(text)` → `AttributedCharacterIteratorAttributeFactory::
GetLANGUAGE` takes an IAttribute → `AddAttribute(attr, a refusing value stub)` →
`GetIterator` → `ICharacterIterator::First` advances to a valid run →
`GetAttributes` → `GetEntrySet` → the entry's `ToString`/`GetHashCode`.
`RefusingValue226` (a subclass of AbstractList, ToString/GetHashCode always answer CME)
is placed on the value side, because the key must be an IAttribute and is inconvenient to inject. Before the change rc=1, both assertions red
(NOERROR), after the change green, testAttributedString 15 -> **16 cases, all green**, aubsan rc=0.
**The fix**: `GetHashCode` changed to `FAIL_RETURN(como::util::ElementHashCode(...))`
and the two items are then xored; `ToString` changed to `IObject::Probe` plus FAIL_RETURN virtual ToString
(a null field writes "null"). **Not fixed this batch (as it is)**: `AttributeEntry::Equals`
still uses the static `Object::Equals` double comparison, which needs a comparison criterion of two entries, and following "do not fix code that has no
criterion" it is left for later; `Object::ToString(n)` of `DecimalFormat.cpp:329` also waits for a criterion.
Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3911 cases, zero failures (measured, +1 is the B226 criterion).

**2026-11-06 (B227: the propagation and the direction of AttributeEntry::Equals, both fixed)**:
the third place of the same kind recorded by B226. `AttributeEntry::Equals` uses the static
`Object::Equals(other->mKey, mKey) && Object::Equals(other->mValue, mValue)`,
two layers of problem: the static helper cannot carry an ECode (a rejection is swallowed into an ordinary boolean), and the comparison direction
is the opposite of Java — `Map.Entry.equals` (AbstractMap.SimpleEntry, the same kind as Android)
asks `key.equals(e.getKey())` (this in front), and COMO put other in front.
**The fix**: `ElementEquals(mKey, other->mKey)` and then short-circuit by Java, then
`ElementEquals(mValue, other->mValue)`, aligning propagation and direction at the same time. **The criterion**:
`RefusingEquals227` (Equals always answers CME) + two stubs (two different instances — the same instance
is short-circuited by the pointer equality of the static helper, and equals is not asked at all) + two GetAttributes
taking two entries, before the change rc=1 (NOERROR swallowing the code), after the change green; **the behavior lock**: the B226 criterion
is still green, testAttributedString 16 -> **17 cases, all green**, aubsan rc=0.
**Leftover**: Object::ToString(n) of `DecimalFormat.cpp:329` waits for a criterion;
`StringUtils::Format` returning String (not ECode) is a design limit;
the log text of `Thread.cpp`/`FieldPosition.cpp` is low risk.
Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3912 cases, zero failures (measured, +1 is the B227 criterion).

**2026-11-07 (B228: the leftover of the Object::ToString swallowed-code family closed, no code change)**:
a final judgment of the reachability of the last two items recorded by B224/B225:
- `Object::ToString(n)` inside `DecimalFormat::Parse` (ECode): `n` is produced by the internal parse
  (CLong/CDouble/CBigInteger), not an object the user injected, and a refusing stub cannot be injected,
  so following "do not fix code that has no criterion" it is not changed (that place may be kept defensively), closed.
- `CString::ValueOf(IInterface*, String&)`: the 6
  ValueOf overloads of `StringClass.cdl` have no IInterface* version, and there is no call site in the whole library either, an unreachable
  dead method that CDL does not expose, the risk ruled out (the to-do recorded by B224 is closed with this).
**The Object::ToString static-helper swallowed-code family is all closed with this**: the four reachable defects are already closed
(B222 CStringBuffer::Append, B223 the whole block of Hashtable::ToString,
B224 AbstractStringBuilder::Insert, B226 AttributeEntry::ToString);
the unreachable items (CString::ValueOf, the DecimalFormat parse path, the log text of Thread/FieldPosition)
and the design limit (StringUtils::Format returning String) have all been judged and recorded.
The GetHashCode/Equals face of the same family: B226 fixed AttributeEntry::GetHashCode,
B227 fixed AttributeEntry::Equals; the rest of the whole-library coverage of ElementEquals/ElementHashCode
was already completed by the batches B199–B207. This batch has no production code and no change in the test count.

**2026-11-07 (B229: 6 places of swallowed code and direction of SimpleEntry/SimpleImmutableEntry)**:
a whole-library static-helper scan (42 places of Object::GetHashCode, 77 places of Object::Equals) landed on
the two entry classes of AbstractMap: GetHashCode/ToString of SimpleEntry and of SimpleImmutableEntry
use the static helper to swallow a key/value rejection; SimpleImmutableEntry::
Equals, besides the static double comparison, also has a direction opposite to Java (other in front), and e->GetKey/
GetValue are bare calls; although SimpleEntry::Equals already uses ElementEquals in B199,
its two bare calls of e->GetKey/GetValue were missed. **The fix** (6 places): GetHashCode changed to
ElementHashCode (null counts as 0), ToString changed to virtual propagation (null writes "null"),
both Equals changed to ElementEquals plus the Java short-circuit, and the four GetKey/GetValue changed to
FAIL_RETURN. **The criterion**: `RefusingHashText229` (the three methods always refuse) + two cases
(the hash/text of SimpleEntry; the hash/text/Equals of SimpleImmutableEntry,
the rejection coming from this's own key, that is, the one Java asks first), before the change rc=1 with several assertions red
(NOERROR), after the change green, testCollections 93 -> **95 cases, all green**, aubsan rc=0.
**A design limit (as it is)**: Objects::GetHashCode/Equals return Integer/Boolean
(a Java-aligned signature), and under the ECode system they cannot propagate, and the contract is not changed; the other about 30
Object::GetHashCode call sites are screened batch by batch by "inside an ECode function".
Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3914 cases, zero failures (measured, +2 is the two criteria of B229).

**2026-11-07 (B230: three places of swallowed code and bare calls of HashMap::Node)**:
following the static-helper scan of B229, it landed on HashMap::Node: ToString/GetHashCode use the static
Object::ToString/Object::GetHashCode (Java: key + "=" + value,
key.hashCode() ^ value.hashCode()), and a rejection of the key/value is all swallowed; e->GetKey/e->GetValue of Node::Equals
are bare calls (ElementEquals already propagates in B199, the same miss as B229's
SimpleEntry). **The fix** (3 places): ToString changed to virtual propagation (null writes "null"),
GetHashCode changed to ElementHashCode (null counts as 0), and GetKey/GetValue of Equals changed to
FAIL_RETURN. **The criterion**: `RefusingHashText230` (GetHashCode/ToString always answer
CME) placed on **the value side**, asked of the entry directly through CHashMap::Put → GetEntrySet,
before the change rc=1 with both assertions red (NOERROR), after the change green, testCollections 95 -> **96 cases, all green**,
aubsan rc=0. **Leftover (as it is)**: HashMap::Hash(key) is static Integer
(the entry of every hash computation of HashMap/CHM, 9 call sites), and a rejection of the key's GetHashCode
is swallowed here, and changing it to ECode needs touching 9 call sites, done in another batch (the criterion is the same as this batch: a key that refuses hashCode
injected through Put); the Object::Equals of LinkedHashMap.cpp:239/446 of the same family waits for a criterion.
Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3915 cases, zero failures (measured, +1 is the B230 criterion).

**2026-11-07 (B231: HashMap::Hash changed to ECode, and put/get/remove/containsKey propagate a rejection of the key's hashCode)**:
`HashMap::Hash(key)` is static Integer, computing the hash through the static Object::GetHashCode (calling the virtual
GetHashCode(Long&) and dropping the ECode), and Java's hash(Object key) refusing throws
outward from put/get/remove/containsKey. **The fix**: Hash changed to
`static ECode Hash(IInterface* key, Integer& hash)` (null counts as 0, kept, and the rest
ElementHashCode propagates and then does h ^ (h >>> 16)); 14 call sites (HashMap 9 +
LinkedHashMap 5) changed to the three-line form. **The criterion**: RefusingHashCode231 (only GetHashCode
always refuses) injected through CHashMap::Put. **The evidence before the change** (the cp-backup + git checkout restore method,
not stash): rc=1 and size=1 — the refusing key was silently stored in the table. **A fix that came along**: set->Add(entry) of AttributeMap::GetEntrySet changed to FAIL_RETURN (after B226 makes AttributeEntry::GetHashCode propagate, and this batch makes Hash propagate, the Add that copies the entry receives the rejection, and Java's HashSet.add likewise throws outward), and the B226 criterion was adapted along with it (the rejection comes out at GetEntrySet). **A self-correction (an important lesson)**:
the 14 call sites were done with two rounds of python bulk replacement, and the second round's replace(old, "", 1) deleted the whole line of
RemoveNode(Hash(key), ...) at the five places the first round did not cover — HashIterator::Remove, LinkedHashIterator::Remove, EntrySet::Remove, LinkedKeySet::Remove, LinkedEntrySet::Remove — and the existing criteria WhatIsInTheMapIsInTheSet
and two others caught it (after it->Remove() the size is still 2, and so on), and all five places were restored. **The lesson: after every round of a multi-point mechanical replacement,
grep must verify that the total number of the target call sites does not decrease**; this round was caught by the existing criteria,
and without a criterion this mistaken deletion would have passed silently. After the change, testCollections 96 -> **97 cases, all green**, testHashMap 68/68, testLinkedHashMap 26/26,
testAttributedString 17/17, aubsan rc=0. **Leftover (as it is)**: Objects::GetHashCode/Equals returning Integer/
Boolean (a Java-aligned signature) is a design limit; the Object::Equals of LinkedHashMap.cpp:239/446 of the
same family waits for a criterion; about 30 places of Object::GetHashCode in a non-ECode context
are still to be screened. Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3916 cases, zero failures (the first round was 3906 cases with 20 failures, and after the five places were restored the rerun reached it; +1 is this batch's criterion).

**2026-11-07 (B232: two places of swallowed code of LinkedHashMap, the last collection class of this family)**:
`LinkedHashMap::ContainsValue` uses the double comparison `IInterface::Equals(v, value) ||
Object::Equals(v, value)` (outside the identity short-circuit it goes through the static helper and swallows a rejection, and the direction
is also the opposite of Android's value.equals(v)); `LinkedEntrySet::Contains` uses
`Object::Equals((IMapEntry*)candiate, e)` and swallows the rejection of Node::Equals, which B230 can already propagate.
**The fix**: both places changed to `FAIL_RETURN(como::util::ElementEquals(...))`,
ContainsValue changed to the Android direction (the pointer short-circuit of ElementEquals makes the same-object identity judgment
equivalent, and there is no need to keep the IInterface::Equals short-circuit), and LinkedEntrySet::Contains keeps
the Java direction and adds a null judgment. **The criterion recorded (the two-stub lesson of B227 recurring and generalized)**:
ElementEquals short-circuits the same pointer, and a refusing stub has to take part in the comparison as another instance before it triggers —
ContainsValue uses a second stub as the value being asked, and EntrySet::Contains uses a second stub as the key of the pair.
`RefusingEquals232` (Equals always refuses, GetHashCode/ToString are normal)
+ two cases, before the change rc=1 both red (NOERROR swallowing the code), after the change green, testCollections 97 ->
**99 cases, all green**, aubsan rc=0. **Leftover (as it is)**: the directional evidence of an asymmetric equals
(which needs a two-class stub) was not done this batch; the design limit of Objects::GetHashCode/Equals returning Integer/Boolean;
about 30 places of Object::GetHashCode in a non-ECode context are still to be screened.
Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3918 cases, zero failures (measured, +2 is the two criteria of B232).

**2026-11-07 (B233: 9 places of hash swallowing of Hashtable, the close of the whole-library static-helper scan)**:
of the 36 call sites of `Object::GetHashCode` in the whole library, Hashtable takes 9 and all of them are inside ECode
functions: ContainsKey/Get/the recompute of Rehash inside AddEntry/Put/Remove/PutIfAbsent/
EntrySet::Contains/EntrySet::Remove use `Integer hash = Object::GetHashCode(key)`
(Java's Hashtable.hash(key) refusing throws outward), and HashtableEntry::GetHashCode uses
`Object::GetHashCode(mValue)` (the same shape as B226/B230). **The fix**: a new file-level
`static ECode HashtableHash(key, hash)` (ElementHashCode propagating), 8 places changed to
the two-line form (the recompute of Rehash inside AddEntry the same), and HashtableEntry::GetHashCode changed to
ElementHashCode propagation. **The criterion**: reusing B231's RefusingHashCode231,
`WhatAKeyRefusesToBeHashedComesOutOfHashtablePut` before the change rc=1 (NOERROR and
size=1, the refusing key silently stored in the table), after the change green; testCollections 99 -> **100 cases,
all green**, testHashtable 38/38. **Leftover (as it is)**: the 9 places of the same family of CHM (Get/
PutVal/ReplaceNode/GetHashCode/Node/MapEntry/KeySetView/EntrySetView +
the static Integer of TreeBin::TieBreakOrder) are the largest face, done in another batch;
the GetHashCode of each of DateFormat/DecimalFormatSymbols/Calendar/CalendarDate/
AttributedCharacterIteratorAttribute/Formatter waits for a criterion;
Objects and Arrays::GetHashCode/TreeBin::TieBreakOrder returning Integer and not ECode
is a design limit. Regression: the release full suite is 244 binaries / 243 passed / 0 failed /
8 skipped / 3919 cases, zero failures (measured, +1 is the B233 criterion).

**2026-11-07 (B234: 8 places of hash swallowing of CHM, the largest face recorded by B233)**:
the largest face of the whole-library static-helper scan: the three lookups of ConcurrentHashMap's Get/PutVal/ReplaceNode
(Spread(Object::GetHashCode(key))), CHM::GetHashCode (the walk),
Node::GetHashCode, MapEntry::GetHashCode, KeySetView::GetHashCode,
and EntrySetView::GetHashCode all go through the static Object::GetHashCode and swallow a hashCode rejection of the key/value;
Java's hash(Object key) and Map.Entry.hashCode() refusing throw
outward. **The fix**: the three lookups changed to the three-line form (ElementHashCode(key, rawHash) and then
Spread(static_cast<Integer>(rawHash))), and the five entry places changed to ElementHashCode propagation
(EntrySetView casts to (IObject*)p as the original code does, the IInterface ambiguity of Node's multiple inheritance).
**TreeBin::TieBreakOrder recorded as a semantic difference**: Java uses System.identityHashCode
(not the user's hashCode), and COMO uses the virtual hashCode, handled in another batch. **The criterion**: reusing
RefusingHashCode231/RefusingHashText230 and two cases (Put and the entry's
GetHashCode), before the change rc=1 both red (Put swallows the code and the size is not 0, the refusing key silently
stored; the entry's GetHashCode is swallowed into NOERROR), after the change green; testCollections 100 ->
**102 cases, all green**, testConcurrentHashMap **50/50**, aubsan rc=0.
**The criterion project recorded**: the coclass factory header of CHM is
como.util.concurrent.CConcurrentHashMap.h (the concurrent subdirectory),
and CConcurrentHashMap is in the como::util::concurrent namespace.
**Leftover (as it is)**: the identityHashCode semantic difference of TreeBin::TieBreakOrder;
the design limit of Objects/Arrays::GetHashCode returning Integer and not ECode; the GetHashCode of each of the six text/
calendar classes waits for a criterion. Regression: the release full suite is 244 binaries /
243 passed / 0 failed / 8 skipped / 3921 cases, zero failures (measured, +2 is the two criteria of B234).

**2026-11-07 (B235: %h of Formatter swallows a rejection, the only injectable criterion item of the text classes)**:
of the text classes recorded by B234, `Formatter::FormatSpecifier::PrintHashCode` (Java's
`%h`) is the only one a criterion can reach: arg is a format parameter (a user object, and a refusing stub is injected directly),
called straight through `CFormatter::New` + `IFormatter::Format("%h", args)` (ECode).
Before the change rc=1 (`Which is: 0`, the static Object::GetHashCode swallowing the code), after the change green,
testFormatter 19 -> **20 cases, all green**, aubsan rc=0. The fix: ElementHashCode propagates
and then ToString(static_cast<Integer>(raw), 16) (Java's 32-bit hex caliber).
**A design limit (as it is)**: StringUtils::Format returns String and not ECode, and a rejection of the internal
formatter->Format is swallowed — Java's String.format has the same signature but throws,
and under the ECode system it cannot be propagated from a String return, so the criterion was changed to call IFormatter directly.
**The other five classes (DateFormat/DecimalFormatSymbols/Calendar/CalendarDate/
AttributedCharacterIteratorAttribute)**: each GetHashCode is an ECode function,
the pattern the same as B226/B230/B233, but the members are private interface objects, and a criterion cannot be injected on the public chain, so following
"do not fix code that has no criterion" they are not fixed for now, and they will be done class by class after an injection path is found.
Regression: the release full suite is 244 binaries / 243 passed / 0 failed / 8 skipped /
3922 cases, zero failures (measured, +1 is the B235 criterion).

**2026-11-07 (B236: the first batch of criteria of task item two, the crossing of reference counting and concurrency)**: the foundation walk-through and the first batch of criteria of task item two. A static walk-through of `como/tools/cdlc/util/LightRefBase.h`:
`fetch_add/fetch_sub(relaxed)` of `std::atomic<int>` plus, before the deletion,
`atomic_thread_fence(acquire)`, the standard Aiken pattern, and the implementation is correct (it was once suspected that relaxed
lacks the release semantic, and the fence on record rules that out). **The criterion**: `test/libcore/como/core/
constructor/main.cpp` added two concurrency criteria (8 threads copying/releasing an AutoPtr 20,000 times each
+ a read-only GetSize; 4+4 threads of REFCOUNT_ADD/RELEASE 20,000 times each), green on both the release and
the tsan trees, TSan rc=0, 0 ThreadSanitizer warnings, testConstructor 6 ->
**8 cases, all green**. **The gauge recorded**: the TSAN tree is como.linux.x64.dbg.thread
(como_linux_x64_tsan); this machine's kernel ASLR is incompatible with TSan (FATAL: unexpected
memory mapping), and it must be run with setarch $(uname -m) -R to turn off address randomization.
**Leftover (as it is)**: the identityHashCode semantic difference of TreeBin::TieBreakOrder;
the GetHashCode of the five classes' private members waits for an injection path; the crossing of RPC/reflection and object lifetime
(AddRef of CProxy/CStub) is not covered; the B59 UAF is not closed. Regression: the release full suite is
244 binaries / 243 passed / 0 failed / 8 skipped / 3924 cases, zero failures (measured, +2 is the two criteria of B236).

**2026-11-07 (B237: the second batch of task item two, a walk-through of the reference counting of CProxy/CStub, no code change)**:
the RPC crossing named by task items two/three. A static walk-through of the reference-counting chain of como/runtime/rpc:
`InterfaceProxy::AddRef/Release(id)` and `InterfaceStub::AddRef/Release(id)`
always return 1, agreeing with their source comment "An InterfaceStub is not reference counted ... so
delete is what gives it back" (the owner CStub::~CStub deletes the mInterfaces
array one by one, and the start of the array is cleared, so a failed CreateObject is safe) — a deliberate design;
the real remote reference counting goes through `S_AddRef/S_Release -> mOwner->AddRef/Release(id)` of the vtable
`sProxyVtable[0]/[1]` (the Object system) and is correct.
**An existing gauge is on record**: clientZMQObjectLeak of test/runtime/rpc (targets
testRPCZmqCliObjectLeak/testRPCZmqSrv, a ZMQ local session), covering object leaks;
but its build chain is independent of libcore's make (the testRPCZmq binary is not in the libcore tree's products),
and the build entry for running the gauge is still to be looked up, and this batch did not run it. No production code, and no change in the test count.

**2026-11-07 (B238: an attempt to build and run the RPC leak gauge; the build entry is solved, and the run is left for later)**:
running the gauge recorded by B237: the build entry of `test/runtime` is solved, and the ZMQ subdirectory of the rpc directory
hangs under the environment switch `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable`, and after cmake with the switch
`make rpc` produces testRPCZmqSrv and testRPCZmqCliObjectLeak (test/runtime/rpc/
{serviceZMQ,clientZMQObjectLeak}/). **The run did not succeed (as it is)**: the service is alive but
the message thread keeps timing out on recv, and the client's ServiceManager request reports a REQ state-machine error
(Operation cannot be accomplished in current state) and then times out, with no running document/
script (the directory has no README), and the session debugging (the timing of ports 8082/8085/8088 and the first case)
waits for a README or a precedent, this batch did not run it, and a result is not invented. No production code, and no change in the test count.

**2026-11-07 (B238 run closed: the gauge is 5/5 all green, and the server heap grows by zero; the root cause of the REQ error is a leftover process)**:
reproduced by hand in the same session shape as the rpc section of the suite (the RPC_PAIRS of runAllTests.sh: servicemanager
waits until 8088 is ready → testRPCZmqSrv waits for "waiting" → the client is run). **After first clearing one leftover
testRPCZmqSrv (occupying the endpoints around 8083/8082), the REQ state-machine error of B238 no longer
appears** — the previous round's "the service is alive but recv times out" was most likely a leftover service process occupying the endpoint
(the same environmental fact as the memory "pkill the leftover testRPCZmqSrv before running, and an occupied port makes the whole rpc section red and disguises
itself as a service-resolution failure"). Two rounds measured: ordinary calls / parcelable / remote objects /
service proxies 20,000 times each (proxies 2,000), the server mallinfo growth **all 0 bytes**, 5/5
PASSED, rc=0; the 416 bytes the first round of the second-round flow had extra are the last object that was not put far away, and the second round goes back to zero.
The gauge is deleted as soon as it is used up, by the baseline process (the ZMQ binary is not left in the 245 baseline tree, and when it is to be run it is rebuilt with the switch
`make rpc`), and the `-s` suite recheck is 245 binaries / 244 passed / 0 failed /
8 skipped / 3932 cases, zero failures. B238 is closed.

**2026-11-07 (B239: the reflection-creation consistency criterion is green; B240 newly found, the static-method defect of Invoke not fixed)**:
task item three, "whether an object created through reflection behaves the same as an object created directly". **The criterion**:
the cmath project's `WhatNewInstanceBuildsAgreesWithTheDirectCreation`, creating CMath by reflection through
CoGetCoclassMetadata + CClass::New(metaCoclass, IID_IClass) + GetConstructors +
IConstructor::NewInstance, Probe(IID_IMath) not empty, the object alive,
and a static method called directly giving the same quotient. **The criterion project recorded**: the first parameter of CClass::New is IMetaCoclass*;
the static method is on MathStatic::Class (como::core::MathStatic::IID_Class), and the instance interface
IMath has no FloorDiv; the copy construction of AutoPtr<IMath> = IMath::Probe(...) requires an
IMath::Probe(IMath*) that does not exist, and the type assertion was changed to object->Probe(IID_IMath); the NewInstance
out-parameter is AutoPtr<IInterface>&. **B240 newly found (not fixed)**: the Invoke criterion (FloorDiv
through CreateArgumentList + Invoke) segmentation-faults — InvokeImpl unconditionally stuffs thisObject
into the first parameter slot, a static method is called by the member-method convention, and the parameters are misaligned; and Invoke refuses
thisObject=nullptr (Java reflection passing null for a static method is legal); the root cause is that the metadata lacks
an IsStatic mark. The criterion was removed along with it and turned over to known-issues B240 to record, and the fix is another batch (a CDL/
metadata extension + the static split of InvokeImpl). Regression: the release full suite is 245 binaries /
244 passed / 0 failed / 8 skipped / 3930 cases, zero failures (measured; +1 is this batch's criterion,
and 245 includes the newly passed tests such as localObject produced by make rpc; the suite once had 75 cases fail briefly because of 11 leftover ZMQ
binaries, and recovered after they were deleted clean).

**2026-11-07 (B240 rechecked: the crash cannot be reproduced, downgraded to a model difference and judged not to fix; the second criterion of B236 corrected)**:

- **The B240 recheck (an important correction)**: the static-method Invoke criterion was rewritten and measured — FloorDiv on `MathStatic::Class`
  is an `override` virtual function on the C++ side (it has this, and it is in the vtable),
  and `params[0] = vobjHandle` of `InvokeImpl` is exactly the member-call convention, so **the mechanism originally recorded,
  "the parameters are misaligned as a whole → a segmentation fault", does not hold**. Both doors are green: the metadata door `IMetaInterface::
  GetMethod("FloorDiv","(III&)E")` and the class door `IClass::GetMethod` →
  `IMethod::Invoke`, the quotient -3 brought back correctly through the out-parameter bound by `SetOutputArgumentOfInteger(2,&result)`;
  `Invoke(nullptr)` answers `E_ILLEGAL_ARGUMENT_EXCEPTION`
  and writes not one byte. The criterion lands permanently: testCMath 13 → **15** cases
  (`WhatInvokeAnswersIsWhatTheDirectCallAnswers`, including the null-refusal check,
  and `WhatInvokeThroughTheClassDoorAnswers`, the class door answering the same). The one real remaining disagreement with Java
  (a static method may be passed null) is a model difference under the CDL model, not a defect — a static member
  is an instance method of the Class interface the coclass serves, and the receiver is a path the dispatch must go through;
  the cost of an `IsStatic` metadata extension (CDL + cdlc + the metadata format + an invoke assembly
  convention with no this) is far greater than the benefit, **judged not to fix**, and known-issues B240 has been corrected by the evidence.
- **The second criterion of B236 corrected (an unexpected harvest of this round)**: in the full-suite regression `testConstructor`
  appeared as 0 cases failing (a crash), and a single run reproduced **5/10 crashing** (Aborted/SIGSEGV) —
  the first version of `ConcurrentHoldersOnTheSameObjectAgree` lets 4 threads each Release 20,000 times
  a reference **never held**, concurrently with 4 threads that add references, and the count is a random walk starting at 1,
  stepping on 0 instantaneously with a high probability, the object is correctly deleted by the contract, and the later operations become a UAF; under the suite load
  the timing is different and it was luckily green (aubsan 12/12 green, a release single run 5/10 crashing). The reasoning in the comment,
  "the owner is holding it so it cannot die early", does not hold. Changed to two stages (first add them all concurrently and
  join, then release them all concurrently), and every Release is the share that thread added earlier, and the same-word concurrent
  RMW is still there; after the change, release **20/20** and aubsan **8/8** all green. The lesson: **a concurrency criterion
  also has to be walked through once for "does the contract allow this operation" — releasing someone else's reference is not a gauge, it is dragging
  a correct implementation into undefined behavior**.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3932 cases, zero failures** (measured; +2 is the two criteria of the B240 recheck; the 8 cases of testConstructor
  are counted again).

**2026-11-07 (B241: the CreateObject that cdlc generates for `Constructor() = delete` answers success but builds nothing, fixed)**:

- **The criterion went first and caught it on the spot**: task item three spread B239's "creation by reflection agrees with creation directly"
  to the whole component (testClass added `TestEveryCoclassIsBuiltByItsReflectedDefaultConstructor`:
  built coclass by coclass through `CClass::New` + `NewInstance`, and what is built must be alive and
  `IObject::GetCoclass` must name itself consistently; one whose constructors all take parameters answers UOE and hands nothing over).
  The first run was red at once: `CAttributedCharacterIteratorAttribute` answers NOERROR, and the object is
  null — the contract "answering success means there is a thing" is broken by the generated code.
- **The root cause**: CDL `Constructor() = delete;` (two places in the whole libcore repository, CAttributedCharacterIteratorAttribute
  and CDateFormatField of text.cdl, both marker classes deliberately not allowed to be
  constructed from outside) generates, through cdlc, a class object's `CreateObject` that only writes
  `*object = nullptr;` and then falls into the common tail `return NOERROR;`. The metadata itself already records
  `COCLASS_CONSTRUCTOR_DELETED`, and the error is only in the emission branch; and it is not only the reflection door — any
  direct `CoCreateInstance` likewise gets NOERROR + null.
- **The fix**: the deleted branch was changed to answer `E_UNSUPPORTED_OPERATION_EXCEPTION` (the same code as the two existing precedents of the same family:
  the generated default body of "no constructor declared", and the
  `Class::NewInstance` loop of "all constructors take parameters" running out); `return NOERROR` was moved into the else branch, and the generated thing
  no longer carries an unreachable second return. The host cdlc was rebuilt and then overwrote the prebuilt
  (tools/x64/cdlc, checked in).
- **A/B clean**: the old and the new host cdlc each generated one copy, diffed file by file, and after the embedded paths were normalized
  `_cdlc_generated_all.{h,cpp}` are the same character by character — **not one metadata byte moved** (the fixed-seed
  metadata fuzz criterion is not disturbed), and the substantial difference is exactly one place each, in the two coclass files, of
  `return NOERROR → return E_UOE`. The three trees (rls/aubsan/tsan)
  touched text.cdl, regenerated, and rebuilt.
- **The second criterion**: `TestTheMarkCoclassesThatRefuseToBeBuilt` pins the two marker classes
  one by one (UOE + nothing handed over; the Java counterpart is the `InstantiationException` of `Class.newInstance`,
  filed under the same code of the family "this construction is not supported").
- The project recorded: cdlc's `-gen` has to be run from the component src directory with absolute `-i/-c` (a relative path
  reports "Load metadata from comort failed"); the aggregated generated file of the test directory embeds only
  the header and the metadata, and does not contain the class-object implementation, and the generated things this time affect only the two
  `_como_*.cpp` of libcore/src, and the test directory does not need to be regenerated.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3934 cases, zero failures** (measured; +2 is the two criteria of testClass of this batch); aubsan
  testClass 45/45, zero reports (ASAN_OPTIONS carries detect_leaks=0, and the metadata staying resident
  and leaking already exists).

**2026-11-07 (B242: the answer of ToArray of "copy according to the collection" is dropped, three places fixed)**:

- **The clue of "its own people are inconsistent"**: `LinkedList::AddAll` is
  `FAIL_RETURN(c->ToArray(&aHeld))`, while two places of `ArrayList::AddAll` and
  `Vector::Constructor(ICollection*)` drop the answer on the ground. A whole-library scan of the same shape
  found 4 places in all, and the 4th (`ThreadPoolExecutor::TakeOutWhatWasStopped`) was checked and
  not changed: an internally self-held queue cannot refuse, and a private function has no ECode channel, recorded as it is.
- **The deviation**: a collection whose `ToArray` always refuses CME (the `RefusingCopy242` stub)
  lands in, and Java's `addAll`/`Vector(Collection)` throw the rejection outward; this side's
  `ArrayList::AddAll` answers success and adds nothing, and `Vector(Collection)` builds an empty
  vector and answers success. The fix is `FAIL_RETURN` at the three places, and a constructor failure is propagated by the generated `New` wrapper
  (`made` is empty).
- **The criterion**: testArrayList 34→36 (two AddAll cases: ECode=CME and the list as it was),
  testVector 28→29 (the construction criterion: ec=CME and `made` empty). **The before-the-change comparison**:
  the three `FAIL_RETURN` were taken off and rebuilt — the two arraylist cases red, the one vector case red, and
  a temporary print pinned `ec=0x0` (the code swallowed) + a vector handed over; after the restore, all green. aubsan
  both binaries all green, zero reports.
- **The project recorded (both lines matter)**: (1) the vector test file is LF with stray CRLF mixed in,
  and an append must be done by bytes, or rewriting the whole piece deletes everything and adds everything; (2) **when testVector does not compile,
  make's error is swallowed by tail, and a stale binary made me misjudge "green" for one round** — the filter the criterion
  uses must be able to match the new case name before it shows that the new stub was really compiled in; `SyncObject`
  is in `como::core` (it needs using + include), and `IID_ICollection` inside the macro is
  expanded without qualification (the file has to have `using como::util::IID_ICollection;`).
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3937 cases, zero failures** (measured; +3 is the three criteria of this batch); aubsan both binaries all green,
  zero reports.

**2026-11-07 (B243: the window lookup of AbstractList drops the answer + the direction of LastIndexOf is wrong, fixed)**:

- **The criterion went first, and what was caught first is the wrong direction**: a criterion of IndexOf/LastIndexOf of a healthy window was added to testArrayList
  (including a null element at each position), and it was red on the spot —
  `subList(0,3).lastIndexOf(3)` answers **-1** and should answer 2. The root cause:
  `AbstractList::LastIndexOf` walks backward with a listIterator **starting from the head**
  (`HasPrevious` is immediately false), and Java is `listIterator(size())` walking from the tail;
  ArrayList itself has an override that walks the array directly, so the existing tests never went red, and the victim is
  an inheritor of the kind `ArrayList::Sublist`.
- **Two places in the same function that drop the answer were fixed together**: `HasPrevious`/`Previous`/`Next` are all
  the comma writing that drops the answer (`hasPrev` enters the loop condition uninitialized); the answer of `GetSize`
  is also dropped — the CME of a window that has gone invalid is swallowed into a garbage size, and `GetListIterator(size)`
  then answers **IOOBE(0x80010105) rather than CME(0x80010901)**, and the evidence chain was pinned in the before-the-change
  comparison. The fix: every walk-through call is `FAIL_RETURN`, and the walk was changed to
  `GetListIterator(size, it)`, walking from the tail.
- **The criterion**: testArrayList 36→39 (three positions of a healthy list + the two
  lookups of an invalid window must answer CME + no position handed over). The before-the-change comparison: the wrong direction red on the spot (-1 vs 2),
  and the IOOBE chain red on the spot (the code does not match); after the fix, all green. aubsan testArrayList 39/39,
  zero reports.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3940 cases, zero failures** (measured; +3 is the three criteria of this batch).

**2026-11-08 (B244: map equality drops the answer of the parameter map on the ground, six places fixed)**:

- **A whole-library scan of the comma writing** (the `if (x->Foo(y), ...)` family): of the ten-plus places left in libcore,
  only the six places of `AbstractMap::Equals` and `Hashtable::Equals` land on **the map the caller
  passed in** — the `othSize` of `GetSize` is a stack value nobody ever wrote, and a refusing map
  landing in has equals answer "different" rather than CME; `t->Get(key, v1);` of the non-empty branch of `Hashtable::Equals`
  is also dropped (the other branch of the same function has long been `FAIL_RETURN`, and when B229
  closed it this one was missed — "only one place of its own people did not follow"). The other comma points are all on internally self-held
  structures, with no public injection path, checked and not changed, recorded as it is.
- **The criterion** (the `RefusingMap244` stub, SyncObject+IMap): testCollections
  102→103 (`GetSize` always refuses CME; before the change ec=0 measured red), testHashtable
  38→39 (`GetSize` answers 1/NOERROR, `Get` refuses CME, walking the non-empty branch and pinning
  line 619; before the change ec=0 measured red). After the fix all green, aubsan both binaries zero reports.
- **The project recorded**: the collections test file already has several stub blocks of the same shape `size = 1;`,
  and a python whole-block replacement hit 6 places — changed by line number; AbstractMap.cpp is CRLF mixed with LF,
  and a whole-file replace_in_file deletes everything and adds everything, and it has to be changed by bytes. The dilemma of the criterion stub: the same
  stub has to pin both GetSize and Get — one copy is put in each of the two files, each designed for the branch it has to walk,
  and the first version of the stub on the collections side had GetSize answer 1, so after the fix it legally answered
  "different", and the criterion was red for nothing for one round, and it turned green only after it was changed to refuse.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3942 cases, zero failures** (measured; +2 is the two criteria of this batch).

**2026-11-08 (B245: equals of CHM also drops the answer of the parameter map, two places fixed)**:

- The third place of the same family as B244: `m->Get(p->mKey, v);` and `m->GetEntrySet(entrySet);` of `ConcurrentHashMap::Equals` both do not take the answer.
  A parameter map whose `Get` always refuses CME lands in, `v` is a value nobody wrote, and after the comparison it answers
  "different" + NOERROR; if Java's `m.get(key)` throws, it throws. The fix is two lines of
  `FAIL_RETURN`.
- **The criterion**: testConcurrentHashMap 50→51 (the `RefusingGetMap245` stub:
  `GetSize` answers 1/NOERROR, `Get` always refuses CME; before the change ec=0 measured red, after the fix green).
  That place of `GetEntrySet` has no independent criterion (the before-the-change behavior lands on FOR_EACH(null), and the shape
  cannot be controlled, recorded as it is). aubsan testConcurrentHashMap 51/51, zero reports.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3943 cases, zero failures** (measured; +1 is this batch's criterion).

**2026-11-08 (B246: String.valueOf(Object) swallows a rejection of the object's ToString, fixed)**:

- one of the last two places after the remaining call sites of the static helper of the swallowed-code family were classified one by one (the other,
  `CStringBuilder::Append(IInterface*)`, was checked and confirmed already fixed by B193 — "its own people
  already fixed, and this place did not follow" is not a defect). `CString::ValueOf(IInterface*, String&)`
  is the implementation of `StringStatic::Class::ValueOf(Object)`, `str =
  Object::ToString(obj); return NOERROR;` — a refusing object landing in hands over garbage text
  and answers success; Java's `String.valueOf(obj)` is `obj.toString()`, and if it throws, it throws.
  The fix follows the B193 shape: null answers "null", a non-runtime object takes the old path,
  and after `IObject::Probe` it is `FAIL_RETURN`.
- **The criterion**: testCString 21→22 (the `RefusingText246` stub: SyncObject directly
  overrides ToString — SyncObject itself is already IObject, and the stub listing IObject again hits
  "an ambiguous base class"; the stub pointer is converted in two segments through `(IInterface*)(IObject*)`). The before-the-change
  comparison: rolled back and rebuilt, ec=0 measured red; after the fix all green, aubsan testCString 22/22,
  zero reports.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3944 cases, zero failures** (measured; +1 is this batch's criterion).

**2026-11-08 (B247: FieldPosition swallowed a rejection of the attribute, fixed)**:

- the last public injection point of the classification of the remaining call sites of the static helper: `Object::Equals(mAttribute, ...)` of `FieldPosition::Equals`
  and `Object::ToString(mAttribute)` of `ToString` — the attribute is a public construction parameter, and a refusing
  attribute landing in has equals answer "different" + NOERROR, and toString hands over garbage text and answers
  success; if Java's `attribute.equals/toString` throws, it throws. Two places of `MatchesField` in the same file were checked and not changed (a Boolean return, and an internal helper has no ECode channel, recorded).
- The fix: `Equals` changed to `FAIL_RETURN(como::util::ElementEquals(...))`
  (the same-pointer short-circuit semantic agrees with Java); `ToString` follows the B193/B246 shape.
- **The criterion**: testFieldPosition 12→13 (the `RefusingAttribute247` stub:
  SyncObject + the empty marker interface IFormatField, **two instances** to get past the B227 short-circuit; before the change
  both places ec=0 measured red, and toString hands over the garbage text `mAttribute=(null)`). After the fix
  all green, aubsan testFieldPosition 13/13, zero reports.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3945 cases, zero failures** (measured; +1 is this batch's criterion).

**2026-11-08 (B248: %s of Formatter swallows a rejection of the parameter's ToString, fixed)**:

- the same family as B235's `%h`: `Print(Object::ToString(arg))` of `PrintString`
  swallows a rejection into garbage text and keeps printing — Java's `%s` is `String.valueOf(arg)`,
  and if `arg.toString()` throws, it throws outward from `format`. The fix follows the B193/B246 shape.
- `PrintBoolean` of the same function was checked and not changed: Java's `%b` does not call
  `arg.toString()` at all (it only takes the truth value), and there is no rejection to propagate; the assembly of `Print(String)`
  goes by bytes and is NUL-safe (after B83).
- **The criterion**: testFormatter 20→22 (the `RefusingText248` stub — `%s` propagates CME,
  before the change ec=0 measured red; `%b` pins the contract "the text is not asked": the same refusing parameter answers "true").
  After the fix all green, aubsan testFormatter 22/22, zero reports.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3947 cases, zero failures** (measured; +2 is the two criteria of this batch).

**2026-11-08 (a follow-up of B241: a whole-repository crash scan of the rebuilt cdlc, zero crashes)**: the crash scan of the year 38777791 was rerun with the cdlc rebuilt by B241
(including the change of the deleted branch and of moving the return) —
397 .cdl × the component mode (walking the EmitCoclassCpp path that B241 changed) + the two main components libcore/Module × the three modes service/client/draftcode,
403 calls in all, **zero signal crashes** (255 is the normal return of a parse failure, counted by the filter method of 38777791,
`rc>128 && rc!=255`).

**2026-11-08 (a full quality audit: the concurrency soak baseline + the walk-through of Observable/Timer/the generator recorded)**:

- **The concurrency soak baseline (evidence of sections six/seven of the audit)**: comoConcurrentSoak of the current HEAD
  was run on the release tree for 5 seeds (20261099/20261018/424242/
  555001/90210) ×300s — **all rc=0, `lost from maps 0`**, zero crashes.
- **Observable**: lined up with Java one by one (notification in reverse order, the snapshot, the moment of clearChanged,
  the propagation of an Update exception, the NPE of AddObserver(null)), not changed.
- **Timer**: as a whole it has no test directory (the coverage gap recorded); one semantic disagreement with Java
  was judged not to fix — `TimerTask::Run()` is void, and Java's "a task exception kills
  TimerThread, and a later schedule throws ISE" has no channel that can express it in the C++ model;
  the rest (the delay/period boundary, the next moment of fixed-rate and of fixed-delay,
  not running after Cancel, Purge) is aligned with Java.
- The swallowed code of `Object::GetHashCode` of `Arrays::GetHashCode(Object[])` —
  an Integer return has no channel, and it is merged into the model-limit list already recorded by B234.

**2026-11-09 (B256: a Scanner that has been closed does not refuse — the five questions were given ISE, and the HasNext family having no channel is recorded)**:

- a walk-through of Scanner (285 lines, with no test at all): Java's `ensureOpen()` throws IllegalStateException for every question
  after it is closed; the five questions of COMO's Next family read as usual and answer
  NoSuchElement / silently. The fix: the five questions (which have an ECode channel) were given
  `mClosed → como::core::E_ILLEGAL_STATE_EXCEPTION`; the `HasNext*` family answers
  Boolean and has no channel, and Java's ISE cannot be expressed — the deviation is recorded as it is (HasNext answers
  false), and it is not hidden.
- **testScanner (a new directory, 5 cases all green)**: a token round trip, a number question taking the number and leaving the wrong
  card, nextLine including a token the walk held back and the leading spaces (**the JDK probe nextLine=
  [ bb]** — a famous pitfall, and the first version expecting "bb" is a wrong expectation, not a wrong implementation), the \r\n line ending,
  and the five closed questions ISE + HasNext false. The test source uses a local IReader stub (pure ASCII
  byte by byte), avoiding the dependency on the cdlc generated things of client mode.
- Regression: the release full suite is **247 binaries / 246 passed / 0 failed / 8 skipped /
  3970 cases, zero failures** (measured; +5 is testScanner); aubsan testScanner 5/5,
  zero reports.

**2026-11-09 (the environment recorded: reconfiguring the stress script strips ZeroMQ out of comort — a stress-path variant of an existing pitfall)**:

- the build step of `runStressTest.sh` reconfigures
  cmake with `COMO_WITH_STRESS_TEST=enable` but **does not carry** `RPC_OVER_ZeroMQ_SUPPORT_Enable` — comort.so loses every
  Czmq symbol (nm measured 0), servicemanager dispatches only by dbus, 9088 does not
  answer, and the stress test reports "[ERROR] servicemanager is not answering". This is
  that pitfall of 38169969 (a bare cmake strips ZeroMQ) hit once more through the stress-script path.
- **The recovery and the verification**: comort was reconfigured and rebuilt with both switches (the Czmq symbols came back to 20),
  and the `-f rpc` section of the suite is 6 binaries, 48 cases, zero failures — the ZMQ face recovered.
- **The root cure**: the script guard originally looked for a subdirectory target by `make help` (measured grep=0,
  and it never hits) — changed to read the ZeroMQ trace in `comort.dir/build.make`; after the fix,
  a 30-minute stress test rerun **in an environment with no switch** passed once: Result PASS, the RSS of the client /
  service / servicemanager flat (34→37MB), threads 6→6,
  fds/sockets back to the original values, zero crashes and zero errors. Keeping ZMQ on the stress path is closed from here.
- **The discipline made solid**: before any operation that triggers a cmake reconfiguration (the stress script, a manual cmake .),
  first confirm that both switches are in the environment; afterwards verify with
  `nm -D comort.so | grep -c Czmq`.

**2026-11-08 (testTimer: the first test directory of Timer, 9 cases all green)**:

- Timer as a whole had no test before. A new test/libcore/como/util/timer was built (a pure C++
  test, with no cdlc generated thing; the generated header of SyncObject is resolved through
  ${CMAKE_BINARY_DIR}/system/entrypoint) — 9 cases: a one-shot runs once
  and does not run again, a repeating runs twice or more, a Cancel ahead of time does not run and a second Cancel answers
  false, a schedule after Cancel answers ISE, one task does not enter two Timers, the delay/period
  boundary (a negative delay / a zero period / a negative period / an empty task, four places of IAE+NPE), Purge takes away
  what was cancelled and the second time is 0, ScheduledExecutionTime is about equal to now+delay, and after it has run
  Cancel and entering a new task again.
- **A difference lesson**: the first version asserts "after it has run, cancel() answers true" — the Java document writes plainly that
  after a one-shot has run, cancel() answers **false** ("scheduled for one-time
  execution and has not yet run" no longer holds), and it is a wrong expectation, not a wrong implementation.
- Regression: the release full suite is **246 binaries / 245 passed / 0 failed / 8 skipped /
  3965 cases, zero failures** (measured; +9 is testTimer); aubsan testTimer 9/9, zero
  reports.

**2026-11-08 (an audit walk-through: the scaling of ByteBufferAs*Buffer agrees with the COMO Char width, a false alarm confirmed)**:

- a walk-through of Slice of ByteBufferAsCharBuffer: `(pos << 2)` was suspected to be a 4-byte scaling error —
  it was verified that COMO's Char is char32_t (comotypes.h:46, 4 bytes), and the scaling is correct;
  Java's `(position() << 1)` corresponds to its 2-byte char, a known width difference of the platform,
  not a defect. This family (the six views Char/Short/Int/Float/Long/Double) follows the Android
  direct translation, and the test face is covered by probes/io/directbytebuffer.

**2026-11-08 (an audit walk-through: HandIn/SetCorePoolSize/SetMaximumPoolSize of ThreadPoolExecutor, one defensive correction)**:

- the enqueue order of Execute/HandIn, the Android-changed semantic of SetCorePoolSize
  (it does not refuse exceeding max, it pre-starts min(delta, waiting) and counts by core, and shrinking the core interrupts
  the idle) and SetMaximumPoolSize — lined up one by one with the measured notes of OpenJDK 17 (the implementation
  already carries the measured notes inside), and no change is needed.
- One defensive correction: `ICollection::Probe(mWorkQueue)->GetSize(waiting);` of SetCorePoolSize does not check that Probe is empty and
  drops the answer (an internally self-held queue currently cannot refuse, there is no criterion, and the disclosure is recorded; TakeOutWhatWasStopped of B242 is the same shape, but this place has an ECode channel).
- Regression: testExecutor 51/51 (rls/aubsan); the release full suite is 246/245/0/
  3965, zero failures.

**2026-11-08 (B255: a group number of Matcher out of bounds has no guard + Reset(null) answers the wrong exception family, fixed)**:

- the second round of the walk-through of the regex module: `Group(group)` of the same file has long carried a group-number guard
  (Java IOOBE), while `Start(group)/End(group)` read
  `mMatchOffsets[group*2]` directly — an out-of-bounds group number reads out-of-bounds memory, and a garbage offset is handed out as the group position
  (under release there is no CHECK). "Its own people in the same file already fixed, and these two places did not follow".
  `Reset(null)` answers IAE and logs an error of the caller; Java answers NPE.
- The fix: `Start/End` were given the same guard as `Group`; the null of the two `Reset` was changed to
  NPE, and the log was withdrawn; the answer of `GetLength` was connected.
- **The criterion**: testRegex 56→58 (three places of a group number IOOBE and no position handed over, group 0 as usual,
  and a negative likewise refused; Reset(null) answers NPE). The before-the-change comparison: the four questions of Start/End, ec=0 measured
  red. The assertion of the existing `ResetRejectsANullInput` was changed from IAE to NPE (**changing an existing assertion
  disclosed**: what it locks is the old behavior that deviates from Java). After the fix 58/58 all green, aubsan zero reports.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3956 cases, zero failures** (measured; +2 is the two criteria of this batch).

**2026-11-08 (B254: the element-level equality of replaceAll/indexOfSubList swallows a rejection, two places fixed)**:

- a walk-through of the remaining utilities of Collections: the Fill/Copy/Rotate/Shuffle/Frequency/
  Disjoint/AddAll/Sort family is already all FAIL_RETURN, clean; `Object::Equals(oldValue, ...)` of `ReplaceAll`
  and the two places of `StandsAt` (shared by indexOfSubList/
  lastIndexOfSubList) swallow an element's rejection into "not replaced" / "not in" —
  if Java's `oldVal.equals(element)`/`AbstractList.equals` throws, it throws outward.
  Both places were changed to `ElementEquals` (the null semantic / the same-pointer short-circuit / the propagation agree).
- **The criterion**: testCollections 104→105 (the `RefusingEqualsElement254` element
  stub, two instances to get past B227 — replaceAll asserts CME and changed=false,
  and indexOfSubList asserts CME and no position handed over; before the change both places ec=0 measured red). After the fix
  all green, aubsan 105/105, zero reports.
- **The environment recorded**: in this round's full suite, three cases of testBugHuntRPC were red (a name unique to dbus,
  "was not provided by any .service files"), and after the leftovers were cleared a single run was 11/11 all green
  — an environmental failure of a dbus connection being reclaimed by the bus under load, with nothing to do with this batch's change (the change
  is a pure text tool, and it does not touch RPC), agreeing with the environmental shape of the existing baseline.
- Regression: the release full suite is below (filled back from the measurement).

**2026-11-08 (B253: a rejection of the walk-through branch of Collections::Reverse is swallowed and then garbage is written, fixed)**:

- the dropped-answer scan of the third module of the audit (Collections.cpp, 4425 lines, the largest in the whole library):
  `rev->Previous/fwd->Next/fwd->Set/rev->Set` of the iteration branch of `Reverse` all do not
  take the answer — a list with size≥REVERSE_THRESHOLD(18) and not IRandomAccess walks the iteration
  branch, and a refusing walk landing in has `Set(garbage)` really write the list bad (the before-the-change comparison, walksets=18,
  measured red); in Java, if previous()/next() throws, it throws outward, and no set happens.
  The dropped answer of `GetSize` was fixed together.
- **A lesson of the audit process (one round of false positive)**: the first version of the criterion used a 3-element list —
  below `REVERSE_THRESHOLD=18` both Java and COMO walk the Swap branch (Java's
  `list instanceof RandomAccess` short-circuit likewise does not look at the iterator), the behavior agrees, and it was falsely
  red; the diagnostic print pinned step by step "it walks Swap rather than the iteration branch", and the criterion was changed to 19 elements before it
  really stepped into the iteration branch.
- **The criterion**: testCollections 103→104 (a fully delegating stub + a walk that only counts and does not refuse,
  asserting that after Reverse of a 19-element list the content is as it was and walksets==0). After the fix all green,
  aubsan 104/104, zero reports.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3953 cases, zero failures** (measured; +1 is this batch's criterion).

**2026-11-08 (B252: replaceAll/replaceFirst do not refuse a null replacement text, fixed)**:

- a walk-through of the regex module (Pattern read in full, 474 lines, and a white-box walk-through of Matcher's
  appendReplacement/appendTail): `replacement.IsNull()` of `ReplaceAll/ReplaceFirst` has
  no check — null is taken as empty text, it answers success, and **the match is deleted from
  the result** (the before-the-change comparison measured `replaced` becoming `""`); Java answers NPE.
- The replacement shape of `AppendEvaluated` was lined up one by one with the JDK 17 probe: `$x` not a digit,
  `$` at the end, `\\` at the end, and `${x` unclosed, four places of IAE; `\\q` escaped, the group-digit
  boundary of `$12` (when there are not enough groups, the first group is taken and the rest is left as text), the named group `${name}`, `$0` —
  no change needed. The dropped answers of `Find/Start/End` of `Pattern::Split` were checked as benign
  (Find is always NOERROR; Start/End go through EnsureMatch, and Find is already real).
- **The criterion**: testRegex 54→56 (null refused + an eight-line replacement-shape JDK difference).
  The before-the-change comparison measured red (ec=0 and the result written empty). aubsan testRegex 56/56, zero reports.
- Regression: the release full suite is below (filled back from the measurement).

**2026-11-08 (B251: a rejection of a sequence of AbstractStringBuilder is dropped, and data corruption was caught on the spot, four places fixed)**:

- the first batch of the new task (a full quality audit): the Objects module, 251 lines of implementation and only 2 cases of tests,
  and after the difference against JDK 17 **the semantic is entirely aligned, and no defect was found** (an int-boundary difference line was added,
  checkFromIndexSize(0,MAX,MAX) passes / (MAX,1,MAX) refuses, testObjects
  2→3); turning to the StringBuilder module caught a real defect at once: `s->GetLength(len);` of `Append(ICharSequence*)`
  does not take the answer, a garbage length walks into `Append(s, 0, len)`, and
  **the builder's content is really written bad** (the before-the-change comparison measured `"kept"` becoming `"nnullkept"`);
  `ToString` of `Append(IStringBuffer*)` of the same family of functions, and two places of `Insert`, have the same illness,
  while the ranged Append in the same file has long been `FAIL_RETURN` — "its own people in the same file already
  fixed, and these places did not follow". If Java's `sb.append(cs)` has `cs.length()` throw, it
  throws outward.
- The fix: `FAIL_RETURN` at the four places.
- **The criterion**: testStringBuilder 33→34 (the `RefusingSequence251` stub:
  SyncObject+ICharSequence, asserting that the three places propagate CME and the builder's content is as it was).
  Before the change the three places were red and the content corruption was measured. The StringJoiner walk-through lined up with Java one by one (a null
  element answers "null" through AppendNull, agreeing), not changed.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3950 cases, zero failures** (measured; +2 is the B251 criterion and the objects boundary case).

(One batch of B252: **245 / 244 / 0 / 8 skipped / 3952 cases, zero failures**, measured; +2 is
the two criteria of B252. One batch of B253 is 3953 (+1); one batch of B254 is 3954 (+1), all measured —
that round of the suite of B254 also had three environmental reds of dbus of testBugHuntRPC, and after the leftovers were cleared a single run
was 11/11 all green.)

**2026-11-09 (B257: the deadline branch of Exchanger does not check that a meeting has already happened, fixed; the first TSan soak run characterized and recorded)**:

- **B257 (a real defect, the third place where its own people are inconsistent)**: the deadline
  branch of `Exchanger::Meet`, after `wait_until` returns a timeout and the lock is taken back, **does not check `mine.taken`** and answers
  a timeout directly — if the other side happens to finish the meeting in the gap of waiting for the lock (writing `taken`/`leftForThem`,
  clearing `mWaiting`, and answering success), a "half meeting" appears: the giver holds the taker's
  thing and answers success, while the taker answers a timeout and leaves the other side behind. The same family,
  `SynchronousQueue::Meet` (B191) and `LinkedTransferQueue::TakeOut`,
  already check `mine.mMet` first on the timeout branch — Exchanger missed it. The fix: the deadline
  branch checks `mine.taken` first, and if a meeting has already happened it breaks to answer the value (the same writing as B191).
  The interrupt branch rechecks taken first through the loop condition, and does not need to be changed.
- **The criterion**: testExchanger 10→11 (`ADeadlineThatLostTheRaceWithAMeetingWasStillAMeeting`: 100 rounds of reconciliation, the taker times out at full amount, and the giver arrives near the deadline
  — **a two-way linearization contract**: the giver answering success ⇒ the taker answers the value and the numbers
  match; the taker answering a timeout ⇒ the giver also answers a timeout). **The before-the-change comparison is valid**: rolled back and rebuilt,
  1 red in 3 runs (the criterion of B191 could not catch it then, and this one can), and the fixed state is all green in 5 runs.
- **The B258 lesson of the criterion itself recurring**: the Taker stub stores a bare `ITimeUnit*`, and the main thread's
  temporary AutoPtr has already been released — **aubsan caught a heap-use-after-free on the spot** (the Taker
  thread reads an object already destroyed); a reference a criterion thread holds must be kept alive by itself (an AutoPtr member),
  and after the fix aubsan is 11/11, zero reports.
- **The first TSan soak run (rc=66, recorded as it is, with no conclusion drawn)**: the logic
  criteria of one 300s round are all zero (met 5808 lost 0, queued/totals lost 0), but TSan reports
  1581 data races — the body is an existing family: the double-lock of BlockingQueue's
  `timed_mutex`+`condition_variable_any` (the libstdc++
  cv_any interaction, and the later deque races are suspected to be its chain), the RefBase destruction-period
  dtor/delete/vptr family, and the thread-birth singleton family; **Exchanger also
  appears 108 times (the AutoPtr read/write pair of `brought`) and is not yet characterized** — what Exchanger uses
  is a plain mutex + condition_variable, and in theory the mutex arc should hold, waiting for
  the next batch to characterize it specially (a real race, or a chain of TSan epoch damage).
- Regression: the release full suite is **247 binaries / 246 passed / 0 failed / 8 skipped /
  3971 cases, zero failures** (measured; +1 is this batch's criterion).

**2026-11-10 (the "waiting for an injection path" of the GetHashCode of five classes' private members closed: the type being hashed cannot refuse, checked and not changed)**:

- the "five classes' private-member GetHashCode lacks an injection path" left hanging when B234/B247 closed, characterized one by one:
  (1) what AttributedCharacterIteratorAttribute hashes is **a String box**
  (CString::GetHashCode is a pure content hash, and cannot refuse); (2) DateFormat hashes
  NumberFormat (its GetHashCode is pure arithmetic); (3) Calendar hashes mZone
  (TimeZone has no override → the base-class identity hash, and `Object::GetHashCode` is always
  NOERROR); (4) CalendarDate uses the comma writing `(IsNormalized(norm), norm)`
  — but `IsNormalized` only returns a member, always NOERROR, and garbage is unreachable;
  (5) DecimalFormatSymbols is pure Char arithmetic, with no call.
- **Conclusion: every type being hashed cannot refuse, and the swallowed code is unreachable at every place — checked and not changed,
  and all five items are closed.** The "waiting for an injection path" list is cleared to zero from here.

**2026-11-09 (a walk-through recorded: the reconnaissance of the net and security packages closed)**:

- **The security package**: the Permission family is already fixed (B261); `AccessController::
  DoPrivileged` runs the action straight — Java's privilege mark serves the access-check stack
  walk-back, and COMO has no access-check mechanism, so running straight is the faithful model behavior (recorded); SecureRandom
  has 12 existing test cases (a native crypto backend).
- **The net package**: the 21 cases of CURI already include several groups of JDK differences (forms/normalize/resolve/
  relativize/compareTo/hash); the `InetSocketAddress` walk-through is clean (the null
  two-address handling of Equals is careful); **a model gap recorded**: Java's
  `InetSocketAddress(String hostname, port)` and the unresolved variant
  do not exist on COMO's CDL face (there is only the one construction of InetAddress+port) — if
  a direct construction from a hostname and the "unresolved" semantic are needed, that is an interface extension at the CDL layer, not a migration defect.
- InetAddress (9 cases) involves DNS resolution, the difference depends on the environment, and it was not done.

**2026-11-09 (B261: the Permission family of security is a placeholder implementation for the whole family, four layers fixed)**:

- reconnaissance of the security package: the Permission family (217 lines) has no test directory at all, and the walk-through hit
  the exact center of the shape of task item 2.10 — (1) the coclass constructor **explicitly drops the parameters** (
  `BasicPermission::Constructor(String(""), String(""))`), and every
  property permission has no name; (2) `Implies` is always true; (3) `IsReadOnly`
  is always true, and `SetReadOnly` does not set the bit; (4) `Permissions` stores nothing. Inside the family
  there is no runtime caller (a latent placeholder), but all of them are public APIs.
- **All four layers fixed**: the coclass construction passes the parameters through, a real read-only flag (the default is false), real storage
  + OR implies + snapshot enumeration (a read-only one refuses Add and answers UOE — the same-family code of the Java SecurityException
  family), and the wildcard of `BasicPermission::Implies`.
- **The criterion**: testPermissions (a new directory, generated in client mode — the same arrangement as cca/
  properties; 4 cases): the read-only default and the setting of the bit, the collection's storage/OR/
  enumeration, a read-only one refusing Add, and **an 11-line wildcard difference table** (the JDK probe line by line, including the cross-class
  kindcheck and `*` covering a name with no dot). The before-the-change comparison: all red, and the evidence chain of the construction dropping the parameters and of always true
  was pinned layer by layer by DIAG (the CreateObject arguments are intact → the coclass construction
  drops the parameters).
- **The JDK probe corrected one branch order**: `*` implies a name with no dot ("anything"/".")
  = true — the `*` branch must come before lastIndexOf; the first version was written in the wrong order, and the probe corrected it.
- Regression: the release full suite is **248 binaries / 247 passed / 0 failed / 8 skipped /
  3977 cases, zero failures** (measured; +4 is the four cases of testPermissions).

**2026-11-09 (B260: the sub-millisecond remainder of TimeUnit::Sleep is computed into garbage through a saturating conversion, fixed)**:

- a deep-test item of TimeUnit that the user named for a walk-through: `Sleep`'s
  `nanos = Scale(timeout, unit, NANOS) − Scale(millis, MILLIS, NANOS)`,
  for a unit ≥ MILLISECONDS, saturates to MAX_LONG at a large value — the "remainder" of the subtraction
  is truncated to Integer and handed to `Thread::Sleep`, answering IAE out of bounds and silently sleeping extra inside the bounds; Java's
  `excessNanos` is **always 0** for ≥ MILLISECONDS (cited line by line from the Android8 source),
  MICROSECONDS is ordinary wraparound arithmetic, and NANOSECONDS is an exact remainder. The fix follows Java
  unit by unit: ≥ms is always 0, NANO is exact, and MICRO's unsigned wraparound is copied as it is.
- **The criterion**: testTimeUnit 11→12 (the remainder mechanism locked on both sides of the millisecond boundary, the measured sleep duration of the two units NANO/
  MICRO falls in the window + a zero remainder for a unit ≥ms). **Recorded as it is, that the end to end cannot be tested**:
  the millis of the saturation band is a hundred-thousand-year number of days, and the test would hang; the proof of the fix is
  the Android8 source citation.
- **Found along the way (the hygiene of an existing case)**: `AnInterruptEndsSleepingAndJoiningAndWaiting` does not clear the flag after interrupting the main thread — the first sleeper of the main thread after it eats an IE;
  the new criterion clears it with `Thread::Interrupted()` at the start (the Java jsr166 custom), and the hygiene problem of the existing
  case is recorded and not changed (it is self-consistent inside its own path).
- Regression: the release full suite is **247 binaries / 246 passed / 0 failed / 8 skipped /
  3973 cases, zero failures** (measured; +1 is this batch's criterion).

**2026-11-09 (a walk-through recorded: RemainingCapacity/Offer(timed) of ArrayBlockingQueue and the overflow of TimeUnit::Convert, all clean)**:

- **ArrayBlockingQueue** (the shared BlockingQueue base implementation):
  `RemainingCapacity` is `mCapacity - size` inside the lock (Java's
  `capacity - count` ✓); the double null check of a timed `Offer`, `ToNanos`,
  and "ask once and do not wait" for a non-positive time ✓ — agreeing with Java one by one, not changed.
- **TimeUnit::Convert/Scale**: overflow **saturates** (truncated to MAX_LONG/MIN_LONG)
  — isomorphic line by line with Android8's TimeUnit.java (the same method as lines 195–203 of the source,
  `if (d > +over) return Long.MAX_VALUE`, and desktop JDK17 has the same semantic);
  the existing table-driven test already covers the boundary (`ACountThatWouldNotFitStopsAtTheEndsOfALong` + the MAX/MIN lines of lines 1578–1598, including the asymmetric line of MIN saturation), not changed.
- With this, all three candidates of this batch (named by the user) have been checked clean.

**2026-11-09 (a walk-through recorded: the remaining face of SynchronousQueue and LinkedTransferQueue, all clean)**:

- the remaining method face of SynchronousQueue (DrainTo×2/Peek/GetSize/
  RemainingCapacity/GetIterator/Remove/Offer/Poll untimed): Java's
  "never holds" semantic agrees one by one (null of DrainTo → NPE, self-drain → IAE, and the count is always 0),
  not changed.
- a walk-through of the whole method face of LinkedTransferQueue: `HandOver` uniformly refuses
  NPE for a null e — the untimed `TryTransfer` lacking a null check is a benign self-inconsistency (no difference in behavior,
  recorded and not changed); a timed `Offer` answering NPE for a null unit is a deliberate difference of "this library's
  IBlockingQueue contract" (the comment inside the implementation is on record, and Java does not mind);
  the `mine.mMet` check of the timeout branch of `TakeOut` is the B191 fix itself ✓.
- Audit report 05 (concurrency) updated the evidence rounds of batches sixteen through nineteen (B59 closed,
  B257/B259, the three legs of TSan and the three classes of artifacts).

**2026-11-09 (B259: the deadline of DelayQueue is not the last word on the queue's content, fixed)**:

- the third place of the same family as B191/B257: after `WaitASlice` of `DelayQueue::TakeOut` returns
  true (the deadline has arrived), it answers "nothing was taken" directly, and does not loop back to recheck the top of the heap. The loop order of Java's
  `poll(timeout)` is `peek → getDelay → nanos` — **availability comes before
  the deadline's final answer**: an item that comes due at the same instant as the deadline, Java hands over, and COMO leaves in
  the queue. The fix: changed to `continue` — the top of the loop rechecks the heap (taken the moment it comes due), and the
  deadline check at line 559 is the fallback, and termination is kept.
- **The criterion**: testDelayQueue 19→20 (the invariant lock of 60 rounds of reconciliation: the taker timing out at full amount
  ⇒ the queue does not keep an item that has already come due). **The before-the-change comparison recorded as it is: 60 rounds did not hit the window**
  — the collision is at the μs level (the order of Put and Start pushes dueAt to one side constantly), and the criterion
  is an invariant lock; the proof of the fix is **the loop order aligned with Java (ojluni's peek→delay→
  nanos)**.
- The same batch walked through `PriorityBlockingQueue::TakeOut` along the way: the timeout path is safe — the loop
  condition `mHeap.empty()` is "check again", and the door of taking something is before the deadline's final answer,
  agreeing with Java, and no change is needed.
- Regression: the release full suite is **247 binaries / 246 passed / 0 failed / 8 skipped /
  3972 cases, zero failures** (measured; +1 is this batch's criterion).

**2026-11-09 (the root cause of the TSan artifact closed: the necessity and the cost of setarch -R, settled by experiment)**:

- **The causal chain is complete**: (1) on this kernel TSan cannot start without
  `setarch $(uname -m) -R`
  (`FATAL: unexpected memory mapping` — cvany_repro/exch_repro and
  the COMO tree have the same illness); (2) after -R is turned on (ASLR turned off) TSan can run, but **a pure std
  minimal reproduction** (zero involvement of COMO) already shows a double lock and a same-lock race:
  `cvany_repro` (timed_mutex + cv_any) and `exch_repro` (a plain mutex +
  a plain cv, mirroring the stack Meeting shape of Exchanger::Meet + the timeout
  branch of the B257 fixed version) both reproduce — **the shape of the report is the same, character by character, as the COMO soak**.
- **The settlement upgraded**: the 433 places of Exchanger and the 696 double-lock lines of BlockingQueue
  were upgraded from "a high-probability artifact" to **an artifact settled by experiment** — the same shape
  recurs on pure std code with zero involvement of COMO; every mutex-arc class of report of the COMO TSan tree
  carries the interaction-disorder floor noise caused by `setarch -R`.
- **The reading discipline made solid**: a red report of the COMO TSan tree first passes three artifact screens (the destruction-period
  family / stack-slot aliasing + stack coloring / the setarch interaction disorder), and only a real race that passes the screens enters
  known-issues; after this round's three-class screening, **zero real races**.

**2026-11-09 (the double-lock of BlockingQueue settled: a pure libstdc++ minimal reproduction, a tool artifact archived)**:

- all 696 double-lock lines of the TSan soak report family land on
  the **internal _M_mutex** of `BlockingQueue::WaitASlice → condition_variable_any::wait_until`
  (the `timed_mutex` + `cv_any` combination). The judging experiment:
  **a pure libstdc++ minimal reproduction** (`cvany_repro.cpp`: one timed_mutex + one
  cv_any + two threads of timed wait/notify, zero involvement of COMO) reproduces under TSan
  **a report of the same shape** — the internal lock `_M_mutex` of `notify_all()` is recorded as a double lock,
  and the Location is likewise the 56B `_Sp_counted_ptr_inplace<mutex>` block inside cv_any
  (/home/xilong/hd8t/tmp/cvany_repro.cpp).
- Conclusion: **a known interaction artifact of libstdc++'s condition_variable_any and the TSan interceptor**
  (a known-problem family of GCC), not a recursive lock of COMO. The double-lock of BlockingQueue
  is archived; the deque race reports chained along with it (the epoch of the same lock
  is polluted and then the whole line is a false positive) are archived in the same batch.
- With this, all three big classes of the TSan soak report family are characterized: a destruction-period modeling artifact (RefBase
  relaxed atomics + delete), a stack-slot aliasing artifact (433 places of Exchanger),
  and a cv_any library-interaction artifact (696 lines of BlockingQueue) — **zero real races**.

**2026-11-09 (the TSan soak characterized: the deadlock detector's lock stack overflowing causes a 24s early death, and after it is turned off a full 300s runs with the logic all zero)**:

- the first run died at 24 seconds: `FATAL: ThreadSanitizer CHECK failed
  sanitizer_deadlock_detector.h:67 "n_all_locks_ < 64"` — **the lock-stack capacity of the TSan deadlock
  detector (64 layers) is filled up by the lock depth of the component-creation path**, a limit of the tool itself
  killing the process, not a deadlock of the code under test. After `TSAN_OPTIONS=detect_deadlocks=0` (keeping
  the data-race detection) it ran a full 300s: rounds 110, queued/totals/met all
  lost 0, **`lost from maps 0`**, zero heap-use-after-free/double-free/
  FATAL.
- The classification of the 8589 warnings (classified by sed): 564 vptr ctor/dtor races +
  comoref.cpp:1288/920/586 (the RefBase destruction family) + tsan_new_delete —
  **the destruction-period family**: the delete caused by releasing the last reference of an object, and another thread's
  relaxed atomic read (a fetch_sub that is not zero does not touch the object), have no
  happens-before arc under the TSan model, and are recorded as a race — the known modeling-artifact
  shape of TSan-vs-RefBase (after fetch_sub returns non-zero, B no longer touches the object, and it is actually safe).
- **The 433 places of Exchanger (the read/write pair of brought) characterized as a high-probability artifact**: the report's
  "Location is stack of thread T25" — the meetings section of the soak has a single-instance
  exchanger for the pairs threads to exchange repeatedly, and consecutive iterations of the same thread put `Meeting`
  in the same stack slot, and the chrono local and the AutoPtr stack alias make TSan record the write of the previous iteration
  as a preceding access; every access inside a round is protected by the same mutex, and no real race path was found. **Further evidence**:
  the attribute line of the "preceding write" in the report is a chrono::duration construction — GCC's stack coloring makes
  `brought` (line 73) and `deadline` (line 92) share a stack slot in the same frame, and after TSan's
  shadow cell is overwritten by the later chrono write the attribute line is misaligned; and both sides are in the same lock
  (the read side is annotated mutexes: write M3822) while the write side is not annotated, which is the shape of a shadow epoch and a lock arc
  mismatched, not the shape of two unprotected accesses. If a final close is needed: do a comparison experiment of a join per iteration
  on the meetings section of the soak.
- **The discipline recorded**: a long pressure run of the TSan tree must carry `detect_deadlocks=0`; the two kinds of artifacts of a TSan report,
  "the destruction-period family" and "stack-slot aliasing", are considered before a real race when reading.

**2026-11-09 (the leftover on the books of B59 closed: a long soak run of the aubsan tree, zero reports)**:

- the later correction of B59 had hanging on the books "the aubsan soak long run has no valid result"; this round
  filled it in: after comoConcurrentSoak was rebuilt on the aubsan tree, 2 seeds were run (20261018/555001)
  ×300s — **all rc=0, zero AddressSanitizer reports, `lost from maps 0`**.
  Before the fix, the same tool under aubsan showed
  a heap-use-after-free in about ten minutes (35 seconds the shortest); now 600 seconds of two seeds, zero reports, and the ASan evidence and the release tree's
  5×300s baseline (recorded by this series of audits) complement each other as a pair.
- The same batch walked through CopyOnWriteArrayList along the way: the iterator snapshot semantic agrees with Java
  (a COW iterator never CME, and Remove answers UOE; the set/add of ListIterator is
  a model gap of the COMO IIterator interface face, recorded as not a defect).

**2026-11-08 (B249: the semantic disagreement of TreeBin::TieBreakOrder with Java settled, judged not to fix)**:

- the leftover item when B234 closed, closed. When the class names are the same, Java uses
  `System.identityHashCode` to order, and COMO uses `Object::GetHashCode` (the user's
  hash). Settled at three points: (1) self-consistency is kept — the user hash of the same pair of keys is a stable value,
  `Find` walks the same TieBreakOrder, and a node that was built can be found; keys of equal value degenerating to a left chain is
  a shape quirk, not a correctness defect; (2) the runtime has no identity-hash primitive, and adding it would have to touch the object
  header; (3) a rejection is unreachable — a key whose `GetHashCode` always refuses is already refused at `Put` (B234),
  and cannot enter the tree, so the swallowed code inside TieBreakOrder is unreachable for a consistently refusing key.
- Conclusion: not changed. If the runtime introduces an identity-hash primitive in the future, this place is changed together with `Find`.

**2026-11-08 (B250: print(Object)/println(Object) swallow a rejection of the parameter's ToString, four places fixed)**:

- the last public injection point of the swallowed-code family: `PrintWriter::Print/Println(IInterface*)` and
  two places of the same shape of `PrintStream` — `Write(Object::ToString(obj))`. Java's
  `print(Object)` is `String.valueOf(obj)`, and **Java only eats the IOException of write
  into trouble, while a RuntimeException thrown by `obj.toString()`
  comes out through print** — COMO swallows it into garbage text. The same library's
  `CStringBuilder::Append` (B193) and `CString::ValueOf` (B246) are already fixed,
  and "its own people are already fixed, and this place did not follow".
- The fix: the four places follow the B193/B246 shape; along the way, the null → "null" of PrintWriter was filled in
  (Java has it); the taking of the text of `Println` was moved outside the lock (Java takes the text before entering the synchronization of print);
  the write answer of `Print`/`Println` still lands on trouble by the Java semantic.
- **The criterion**: testPrintWriter 20→21 (the `RefusingText250` stub: Print/Println
  assert CME and **not one character was written out**, and null answers "null"; before the change both places measured red).
  PrintStream was fixed the same way and has the same shape, and the shared criterion logic was not written separately (the full suite covers its 22 cases).
  After the fix all green, aubsan both binaries zero reports.
- Regression: the release full suite is **245 binaries / 244 passed / 0 failed / 8 skipped /
  3948 cases, zero failures** (measured; +1 is this batch's criterion).

**2026-11-07 (the RPC object lifetime measured under ASan for the first time: zero reports)**: the B238 gauge
had previously measured the mallinfo growth only on the release tree; this round ran the same session (servicemanager →
testRPCZmqSrv → testRPCZmqCliObjectLeak) once on the aubsan tree with
`LD_PRELOAD=libasan.so` — ordinary calls / parcelable / remote objects / service
proxies 20,000 times each (proxies 2,000), **zero AddressSanitizer
reports in both the client and the server logs**, the heap growth of all four kinds of objects 0 bytes, 5/5 PASSED. That is, the
AddRef/Release balance of an RPC object hand-over is also clean under ASan observation, filling in the half of "only heap growth, and no
UAF observation". After the run it was cleaned up by the baseline process (the aubsan tree reconfigured with the switch off + comort rebuilt
+ the ZMQ binaries deleted).

**2026-11-10 (B262: three places of SequenceInputStream, "the second one is not closed when it has been read", "after closing it answers -1/0", and "an empty run does not move on to the next", fixed)**:

- The object of the walk-through: `libcore/src/como/io/SequenceInputStream.cpp` (180 lines, no user inside the library, a pure public API face;
  the existing `testSequenceInputStream` has 5 cases). **The reference value = `java.io.SequenceInputStream` of desktop JDK17**,
  and the probe `/home/xilong/hd8t/tmp/jprobe/SIS1.java` uses three self-written streams: a `Traced` that records closing (wrapping a
  `ByteArrayInputStream` and overriding `close()`), a `ZeroStream` whose `read(byte[],off,len)` always answers 0,
  and a combination that only observes "who was closed, and when it was closed". Measured one by one: after `close()`, `read()=-1`,
  `read(buf,0,2)=-1`, `available()=0`; `close()` **closes both streams** (no matter where the reading has got to);
  the first stream is closed when it runs out, and the second **is closed at the moment -1 is read**; when a constituent stream answers an empty run, Java moves on to the next stream
  (`n=0` → `nextStream()` → the `hi` of the second stream is handed over, and the first has already been closed).
- Three deviations (4 red among 8 cases before the change): (1) after the second stream runs out it is **never closed** (only an explicit `Close()` closes it) —
  a caller that does not close when it reads to the end keeps the second stream (which may be a file) open the whole time, which is a handle leak; (2) the class brings its own `mClosed`,
  and after closing, `Read`/`Available` answer `E_IO_EXCEPTION`, while Java answers -1/0; (3) `Read(byte[],off,len)`, on getting
  a 0 from a constituent stream, hands it back as it is, while Java is `do { n = in.read(...); if (n > 0) return n; nextStream(); }
  while (in != null)`. There is also one place of the same family of "dropping the answer": the answer of `in->Close()` of `Close()` and of a stream changeover is all dropped.
- The fix: `OnToTheNext()` was changed to "first close the current one, then move on to the next (when the second has run out, move on to empty)" and the answer of the closing
  is handed back by `FAIL_RETURN`; both entries of `Read` walk it at both places, "run out" and "answer an empty run"; `Close()` was rewritten following Java's
  `do { nextStream(); } while (in != null)` (if one cannot be closed, it stops there, hands it out, and does not touch what is behind);
  **`mClosed` was deleted** — after closing, both streams are empty, and read/available naturally answer -1/0.
- One place recorded: this differs from the general statement in `IInputStream.cdl` that "reading again after closing answers E_IO_EXCEPTION",
  and this one place is aligned with Java (the B262 line already says so). The existing assertion `WhatIsClosedIsClosedWhole` originally locked
  `E_IO_EXCEPTION`, and **it has been rewritten and disclosed**.
- The criterion: `testSequenceInputStream` **5 → 8 cases** (`TheSecondIsClosedWhenWhatItHoldsHasBeenRead`,
  `WhatIsClosedIsClosedWhole` (rewritten), `AStreamThatAnswersAnEmptyRunIsMovedOnFrom`,
  `AStreamThatWillNotCloseStopsTheClosingAndIsStillRead`; the three self-written stream stubs `TracedStream`/
  `EmptyRunStream`/`RefusingCloseStream`). **The before-the-change comparison**: the implementation was swapped back to HEAD and rebuilt, 4 red among 8 cases,
  and the other 4 cases (the existing face) still green.
- Regression: the release full suite is **248 binaries / 247 passed / 0 failed / 8 skipped / 3980 cases, zero failures**
  (measured; the previous round 3977, +3 is this batch's 5→8).

**2026-11-10 (B263: the GetHashCode of both BigInteger and BigDecimal is not Java's number, fixed)**:

- The object of the walk-through: `GetHashCode` of `libcore/src/como/math/BigInteger.cpp`, and the method of the same name of `BigDecimal.cpp`.
  These two places **never had a criterion** (the case in `testBigInteger` called `HashCodeTest` never asked a hash at all,
  and what it compares is the equality after two numbers are added), and there is no record either.
- The difference (the reference value = desktop JDK17): `/home/xilong/hd8t/tmp/jprobe/hashes.java` ↔ `/home/xilong/hd8t/tmp/hashes.cpp`,
  17 integers + 15 decimals. Before the change, 28 of 32 lines differ: `4294967296` Java 31 / this library 1,
  `9223372036854775807` 2147483616 / 2147483614, `1.0` 311 / 5611, `1.00` 3102 / 56102,
  `-1.0` -309 / -5626, `0.000001` 37 / 567, `2.5` 776 / 14026. **An integer of a single limb happens to be the same**
  (the multiplier is counted from 0, and neither 33 nor 31 gets to multiply), so this hole shows only on ≥ 2^32 and on decimals.
- The root cause: BigInteger is the Harmony writing — the multiplier is **33**, and it folds from the **low limb** toward the high limb; Java's multiplier is **31**,
  from the **high limb** (`mag[0]`) downward. BigDecimal is Harmony's `33*unscaled + scale` and then `17*… + scale`;
  Java is `31 * unscaledValue().hashCode() + scale`. **The contract holds on both sides** (`equals ⇒ the same hash`),
  and the difference is only in the number itself; but batches twenty-two (CURI) and twenty-three (CMessageFormat) have already fixed the same kind by Java's value,
  and nobody ever asked these two places.
- The fix: BigInteger was changed to the high limb first, multiplier 31 (the arithmetic goes through `UInteger`, and the wraparound is defined); BigDecimal uniformly goes through
  `GetUnscaledValue()` and then `31*inner + scale`, and the two storage paths are treated the same, which along the way removes the **signed overflow (UB)** of the original two places of `33 * mHashCode`.
- The criterion: `testBigInteger` **69 → 70** (`WhatJavaAnswersAsTheCountOfItself`, 17 lines of reference values, including 0/±1/2^31-1/
  2^31/2^32-1/**±2^32**/2^63-1/2^63/-2^63/18 digits/30 digits ±), `testBigDecimal` **52 → 53** (the same case, 15 lines of reference values,
  including `1`/`1.0`/`1.00`, `1E+400`, a 30-digit integer and a 35-digit decimal) + a reverse comparison (the same value the same hash, and `1` and `1.0` a different hash and
  `Equals` answers false). **The before-the-change comparison**: the implementation was swapped back to HEAD and rebuilt, and each of the two cases FAILED (BigInteger 6 lines, BigDecimal 13 lines).
- Along the way (not fixed, recorded): `stripTrailingZeros` keeping the scale for zero is **a deliberate deviation already settled** (an existing case is on record);
  the big-number arithmetic itself has another 6800 lines of difference (`BG1.java` ↔ `bg1.cpp`, 200 groups of random big numbers, 25 operations) **the same character by character**, no defect.
- Regression: the release full suite is **248 binaries / 247 passed / 0 failed / 8 skipped / 3982 cases, zero failures**
  (the previous round 3980, +2 is the two cases of this batch).


**2026-11-10 (B264: BigInteger::IsProbablePrime answers false for every negative, fixed)**:

- continuing down from B263 to ask the primality family (the same JDK probe: `/home/xilong/hd8t/tmp/jprobe/PR1.java` ↔
  `/home/xilong/hd8t/tmp/pr1.cpp`, 22 values × {certainty 0/1/10/100, nextProbablePrime,
  modInverse(7), max/min(0), intValueExact}). Before the change, 20 of 217 lines differ, of which **16 lines are the same lesion**:
  a number such as `-2` or `-97` **whose absolute value is prime**, Java answers true (its `isProbablePrime` takes `abs()` first),
  and this library answers false — it hands the signed number straight to `BigInt::IsPrime`.
- The inconsistency of the caliber of the same family also shows at this one place: `NextProbablePrime` **writes plainly** that it refuses a negative (returning E_ARITHMETIC_EXCEPTION),
  while `IsProbablePrime` "silently answers false".
- The fix: `IsProbablePrime` takes `Abs` first and then asks (one place).
- **One difference kept**: `341` (11×31, a strong pseudoprime to base 2), at `certainty = 1`, **Java answers true** (it does only one round of
  Miller-Rabin), and this library answers false. Stricter, kept and not changed, written into the case comment and the B264 line.
- The criterion: `testBigInteger` **70 → 71** (`WhatJavaAnswersAsThePrimeTest`: the Java reference values of 22 values × four grades of certainty,
  including ±2, ±97, 341/561, primes near 2^31 and 2^63, and a prime near 2^127; plus the positive and negative comparison of `-97` and `-99`).
  **The before-the-change comparison**: that one place was swapped back to `GetBigInt()->IsPrime(certainty)` and rebuilt, the case FAILED,
  and what is red is exactly the three lines of `-2` and `-97`.
- Regression: the release full suite is **248 binaries / 247 passed / 0 failed / 8 skipped / 3983 cases, zero failures**
  (the previous round 3982, +1 is this batch's case).


**2026-11-10 (B265: Math::Round(Double) rounded "the number just before a half" up to a whole, fixed)**:

- The object of the walk-through: `Math::Round(Double)` of `libcore/inc/como/core/Math.h` (`CMath::Round` only forwards to it).
  The reference value = desktop JDK17: `/home/xilong/hd8t/tmp/jprobe/M1.java` (97 lines, round of double/single precision,
  floorDiv/floorMod of integer and of long, and the bit-level comparison of abs/max/min/copySign/nextAfter/nextUp/nextDown/ulp/
  IEEEremainder/ceil/floor/rint/signum/getExponent).
- The defect: `(Long)floor(a + 0.5)`. `0.49999999999999994` is the largest double smaller than 0.5, and adding 0.5 to it, inside double,
  is rounded to **1.0**, so the answer is 1; Java's implementation after JDK7 is **a shift** (take the exponent, shift the mantissa right, `(r+1)>>1`),
  deliberately avoiding this rounding, and the answer is **0** — "the nearest long" that its javadoc speaks of is exactly 0.
- The fix: rewritten following Java's shift algorithm; the saturation of NaN and of ±2^63 is still managed by the original guard (converting an out-of-range double to
  `Long` in C++ is UB, and it cannot walk `(Long)a` bare). `Round(Float)` was not touched — the twelve float reference values were already all correct.
- The criterion: `testMath` **24 → 29** (round double 18 lines / single 12 lines; floorDiv and floorMod, integer and long, 8 pairs each,
  including the wraparound of `INT_MIN / -1` and of `LONG_MIN / -1`, and a 0 remainder; a bit-level family of thirty-plus lines, including the sign bit of ±0.0 and of NaN,
  the 0/NaN/∞ of `ulp`, the divide-by-zero of `IEEEremainder`, the -0.0 and the half-even of `ceil/floor/rint`, the 0/NaN/∞ of `getExponent`,
  and the wraparound of `abs(INT_MIN)`/`abs(LONG_MIN)`). **The before-the-change comparison**: before the fix, `WhatJavaAnswersAsTheRoundOfADouble`
  FAILED, and what is red is exactly the line of `0x3fdfffffffffffff` (expected 0, actually got 1).
- **A pitfall of the probe itself**: the bits of NaN in the reference values have to use `doubleToRawLongBits`; `doubleToLongBits` canonicalizes NaN to
  0x7ff8…, while the raw bits of `copySign(NaN,-1.0)` and of `IEEEremainder(5.0,0.0)` are 0xfff8… (the first version of these two lines was written wrong,
  and it looked like an implementation error).
- Regression: the release full suite (with a build, because what was changed is a public header) is **248 binaries / 247 passed / 0 failed / 8 skipped /
  3988 cases, zero failures** (the previous round 3983, +5 is the five cases of this batch).


**2026-11-10 (B266: ToRadians / ToDegrees were written the StrictMath way, and the last bit differs from Math, fixed)**:

- The object of the walk-through: the two inline conversions of `libcore/inc/como/core/Math.h`. Java's `Math.toRadians` is
  `angdeg * (PI / 180.0)`, and `Math.toDegrees` is `angrad * (180.0 / PI)` — **the ratio is computed first and then multiplied**;
  `StrictMath` is the one that is `angdeg / 180.0 * PI`. This library has no StrictMath, and what was written is the StrictMath kind.
- The difference: `/home/xilong/hd8t/tmp/jprobe/Rad.java` ↔ `/home/xilong/hd8t/tmp/rad.cpp` (300 random doubles of the same LCG,
  each asked for radians and for degrees, compared by bits). Before the change, **132 of 600 answers differ by 1 ulp** (for example, `toDegrees(1.0)`
  Java `0x404ca5dc1a63c1f8`, this library `…f7`). Also verified: each of the two writings of `Math` was run once, **"multiply the ratio" is the same 600/600,
  and "divide and then multiply" differs 132/600**, so what differs is this one place.
- The fix: both places were changed to "compute the ratio first and then multiply".
- The criterion: `testMath` **29 → 30** (`WhatJavaAnswersAsTheAngleOfTheseDegrees`: 24 lines of bit-level reference values, including ±0.0,
  ±1, 45/90/180/360/-180, 3, 0.1, 1e300, 1e-300, **two subnormal numbers**, NaN, ±∞). The table was
  **generated programmatically** from the Java output — two lines copied by hand (the two subnormal lines) had one hexadecimal digit copied wrong in the first version, red for nothing once.
  **The before-the-change comparison**: swapped back to "divide and then multiply" and rebuilt, **7 of the 24 lines of that case red**.
- Regression: the release full suite (with a build) is **248 binaries / 247 passed / 0 failed / 8 skipped / 3989 cases, zero failures**
  (the previous round 3988, +1 is this batch).


**2026-11-10 (the Scalb family difference: all clean, only a criterion added)**:

- the two `Scalb` of `libcore/src/como/core/Math.cpp` were read and checked to be isomorphic with OpenJDK (the formula of MAX_SCALE,
  the two-segment stepping of ±512, the Hacker's Delight modulo, and the float version computed in double and then narrowed once), and then confirmed with reference values.
- The difference: `/home/xilong/hd8t/tmp/jprobe/Sc1.java` — 12 double values × 11 scaleFactors (0/±1/±512/
  ±2099/1074/-1075/Integer.MIN/MAX) = 132 lines, 9 float values × 11 grades = 99 lines, all compared by bits:
  **231 lines the same, character by character, as JDK17** (including NaN, ±0, ±∞, MAX/MIN_VALUE, subnormals, and an out-of-bounds scaleFactor).
- The criterion: `testMath` **30 → 31** (the table generated programmatically from the Java output). There is no defect, so there is no implementation change.
- Regression: the release full suite is **248 binaries / 247 passed / 0 failed / 8 skipped / 3990 cases, zero failures**.


**2026-11-10 (B267: Scanner lacked Java's shape gate, fixed; B268: the sign bit of a NaN that comes from a string, recorded and not fixed)**:

- The reference values: `/home/xilong/hd8t/tmp/jprobe/Sc2.java`, 14 tokens each asked `hasNextDouble/nextDouble` and
  `hasNextInt/nextInt`. Java's `Scanner.nextDouble` is not `Double.parseDouble` directly — it first uses its own pattern
  to circle the token: `1d` (with a d suffix) is **refused**, `0x1p3` is **refused**, `0x1.0p3` is **accepted** (8.0), `0x10` is refused, `1_000` is refused,
  `.5`/`5.`/`+7`/`2147483648`/`12.0` are accepted, and `±NaN`/`±Infinity` are accepted.
- This library (before the change) hands the token straight to `StringUtils::ParseDouble`, so `1d` and `0x1p3` are accepted (`hasNextDouble`
  answers true, and `nextDouble` answers a number), and the other 10 lines already agreed.
- The fix: `Scanner.cpp` added the shape gate `IsANumberToken258` (decimal `[+-]?digits[.digits][e±digits]`;
  hexadecimal **must carry a dot and a p exponent**; `±NaN`/`±Infinity`; **an f/F/d/D suffix is not accepted**), and both `HasNextDouble` and
  `NextDouble` pass it first. **Only this layer of Scanner was touched** — what `StringUtils::ParseDouble` corresponds to is
  `Double.parseDouble`, and changing it would spread to the `Double.valueOf` family.
- The criterion: `testScanner` **5 → 6** (13 lines of reference values + one line that only asserts "it is NaN"). **The before-the-change comparison**: the same table, before the fix,
  has the two lines `0x1p3` and `1d` red (`HasNextDouble` expected false and actually got true; `NextDouble` expected a refusal and actually got 0).
- **B268 (closed in the same round)**: the bits that `NextDouble("NaN")` hands back are `0xfff8000000000000`, and Java's are
  `0x7ff8000000000000`. Located at `value = IFloat::NaN` of `StringToReal::ParseName` — `IFloat::NaN`
  is `0.0f / 0.0f`, and what the machine gives is a **negative** NaN; changed to `Math::IntegerBitsToFloat(0x7fc00000)` (Java's canonical bits),
  the criterion was tightened from "as long as it is NaN" to "the bits equal `0x7ff8000000000000`", and `testScanner` is 6/6.
- Regression: the release full suite is **248 binaries / 247 passed / 0 failed / 8 skipped / 3991 cases, zero failures** (the previous round 3990, +1).


**2026-11-11 (B270: a clean checkout does not compile — the two generated tables of libcrc have no generation rule, fixed; B269 recorded)**:

- The phenomenon: `make libcore` stops at `external/libcrc`
  (`fatal error: ../tab/gentab32.inc: No such file or directory` → `libcore/src/CMakeFiles/libcore.dir/rule] Error 2`),
  and what the user side sees is "what the rest of the tree is built against could not be built".
- Settled: `src/crc32.c` and `src/crc64.c` each include `../tab/gentab{32,64}.inc`; these two tables are generated by the `prc` program of `precalc/`,
  and `tab/*.inc` is in `external/libcrc/.gitignore` (not repository content). Upstream generates them by hand with its own Makefile
  (`make bin/prc` and then `prc --crc32/--crc64`), while **not one step of COMO's CMake chain generates them** — so as soon as `tab/` or `out/` is cleared once, the whole tree can never be compiled again.
- The fix: `external/libcrc/export_como/CMakeLists.txt` added the `LibCRCGenTables` executable target (`precalc/precalc.c` +
  `precalc/crc32_table.c` + `precalc/crc64_table.c`, with `-funsigned-char` added following upstream), `add_custom_command` generates the two tables,
  `add_custom_target(LibCRC_Tables)` and `LibCRC` depends on it; when generating, `WORKING_DIRECTORY` is set at `tab/`,
  and the command is given only the file name, so that this machine's absolute path is not written into the comment of the generated file (otherwise the same table has different content on different machines, and it also causes a needless rebuild).
- The verification: the two `.inc` were deleted → `make -j16 libcore` regenerates them automatically and `exit=0`; compared character by character with the version generated by upstream's `make bin/prc`,
  **apart from the one file-name line in the comment, the CRC numbers are entirely the same**.
- Found along the way (the environment, not a defect): `testMonitorDBusCli` (5 cases) is included only when `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable` at configure time,
  and it needs `external/libzmq` to produce `build/lib/libzmq.a` first. This machine's submodule is already checked out at `v4.3.4-160-gef4e7206` but not built,
  so this round's regression of 3986 cases = 3991 − 5, and what is missing is exactly these 5 cases, with nothing to do with the code (under the default configuration, 246 binaries are all green, 0 failed).
- At the same time **B269** was formally recorded (the race of `HandToAWaiter`/`mWaiters` of `LinkedTransferQueue`: running
  `HowManyThreadsAreWaitingForOne` + `WaitingWithATime` in a row is bound to crash, and 8 copies in parallel with `--gtest_repeat=50` can reproduce it stably;
  on the spot there are `DecStrong() called … too many times`, `GetWaitingConsumerCount` one extra / two extra, a SEGV of `mWaiters.front()`, and tcache corruption). The risk level is recorded as **high**, and it is not yet fixed.


**2026-11-11 (B269 settled: it is not the concurrency logic of the queue, but "several threads that take a number share one out-parameter handle")**:

- the comparison experiments before it was settled (all under `--gtest_filter=… --gtest_repeat=25~50`, 3~8 copies in parallel at each grade):
  `WaitingWithATime` alone does not crash, the order `B→A` does not crash, and `A` repeating itself does not crash either, and **only `A→B` (`HowManyThreadsAreWaitingForOne`
  in front) crashes**. The feature of A is **three `Taker` threads**, and the feature of B is that it fills the global `sGot` to non-empty — only the two put together are the triggering condition.
- The root cause: what `Taker::Run` writes is `sOutcome = sWaiting->Take(sGot)`, and the three threads hand **the same** `AutoPtr<IInterface>&`
  to the queue; while the first line of `LinkedTransferQueue::TakeOut`, `head = nullptr;`, is **before** `guard.lock()`,
  so several threads `Release()` the same object at the same time, and the reference count is released too many times: `DecStrong() called … too many times`
  → the object is destroyed early → the heap is written bad → `GetWaitingConsumerCount` reads extra waiters (0 read as 1, 1 read as 2)
  → and finally a SIGSEGV on `mWaiters.front()` of `HandOver → HandToAWaiter`, accompanied by
  `tcache_thread_shutdown(): unaligned tcache chunk detected`.
  Taking it earlier as a leftover problem of `mWaiters` was **being led astray by the crash stack**: `mWaiters` is only the victim of the memory that was stepped on.
- The fix (what was changed is the test, not the library): `Taker` receives the goods with a local `AutoPtr`, and then writes back
  `sGot`/`sOutcome`/`sBack` under the mutual exclusion of `std::mutex sWritten`.
- The comparison: before the change, **4 copies / 4 segmentation faults**; after the change, **8 copies × 50 times = 400 rounds, zero crashes, zero `Which is` failures**;
  `testLinkedTransferQueue` 18/18.
- A note on the library side (not changed): an `AutoPtr&` out-parameter is not thread-safe, and `TakeOut` clears it outside the critical section; moving it inside the lock would change
  the observable behavior of `Poll(timeout)` on the path where `try_lock_until` fails, so it is only recorded.
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3986 cases** (the 5 cases of `testMonitorDBusCli` were not included because
  `RPC_OVER_ZeroMQ_SUPPORT_Enable` was not on and `external/libzmq` was not built, see the B270 entry).


**2026-11-11 (B271: `Scanner::NextLine` answers "there is no line" as "an empty line", fixed)**:

- The reference values: six groups of input of `/home/xilong/hd8t/tmp/jprobe/Sc3.java` (empty, `"x"`, `"a b"`, `"a b\n"`, `"a\r\nb"`, `"a\rb"`),
  and each group is asked `hasNext/next`, `nextLine` (asked in a row), `close` twice, and `hasNext/nextLine` after closing. Java's answers:
  **empty input → `nextLine()` throws `NoSuchElementException`**; `"x"` → first `"x"` and then it throws; `"\n"` → one empty line and then it throws;
  `\r\n`, `\r`, and `\n` are all line endings and do not leave a `\r` inside the line; `close()` twice does no harm; after closing, `hasNext`/`nextLine` throw `IllegalStateException`.
- The defect: when this library's `NextLine` reads to the bottom, `line = ""` and `return NOERROR` — **an empty line and there being no line are mixed up**.
  For a loop that "stops when it reads an empty string", this never stops at EOF.
- The fix: a `something` mark was added (a token that was held back, and a character taken inside the loop, both set the bit); after the loop ends, an empty line is returned only when **a line ending was met**,
  and otherwise, if `something` is false, `E_NO_SUCH_ELEMENT_EXCEPTION` is returned. The handling of `\r` / `\r\n` is not touched.
- The criterion: `testScanner` **6 → 7** (`WhatTheEndOfTheInputAnswersToALine`, six groups of input; each of the three line endings runs one line and then reads to the end).
  **The before-the-change comparison**: before the fix, that case FAILED (expected `E_NO_SUCH_ELEMENT_EXCEPTION`, actually got `0`).
- Corrected along with it: `WhatIsAtTheEndIsAnsweredAsSuch` of `testCollections` originally wrote the old behavior as the contract
  (the comment "A line that stands there (an empty one) is still a line"), and it has been changed by Java to expect `E_NO_SUCH_ELEMENT_EXCEPTION`.
  This is **the criterion written wrong**, not evidence that the implementation is right — the criterion is changed, and the implementation is not accommodated.
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3987 cases**.


**2026-11-11 (a UBSan settling of accounts: an unchecked ArrayList dereferenced in the LTQ cases)**:

- earlier, running `testLinkedTransferQueue` under the address-undefined build, every copy printed the same sentence:
  `main.cpp:…: runtime error: member call on null pointer of type 'struct IArrayList'` —
  the result of `CArrayList::New` was not checked before `list->Add(...)`, and when the creation fails it is a null-pointer dereference.
- The fix (only the test was touched): an `AList()` helper was added, and if a list cannot be built the case is failed with `EXPECT`, and the 10 call sites were uniformly changed to
  `AutoPtr<IArrayList> x = AList();`. Section nine of the task book, "do not use an unchecked pointer", governs the whole tree, and the test code is inside it too.
- The verification: under the address-undefined build, `testLinkedTransferQueue` is **18/18**, UBSan has **0 runtime errors**, and `rc=0`
  (before the change, the same build reported that null pointer every time).


**2026-11-11 (B272: `ChoiceFormat` answered "the limit is not a number" as `IllegalArgumentException`, fixed)**:

- The reference values: `/home/xilong/hd8t/tmp/jprobe/Ch1.java` (the whole chain: limits/formats/toPattern, the `format` of 20 doubles,
  the `format` of 8 longs, the `parse` of 8 texts and the index/errorIndex, the
  `nextDouble`/`previousDouble` of 7 doubles, 6 bad patterns, the two refusals of `SetChoices`, and the equals/hashCode of a `toPattern` round trip)
  and `Ch2.java` (asking specially "which class a bad limit throws"). Java's division of labor: **a limit that is not a number → `NumberFormatException`**;
  **a limit that does not increase, and a limit that is missing → `IllegalArgumentException`**; `1#a|2#b|c` does not report an error (the segment with no `#` is thrown away);
  `1` and `""` are read as zero choices; `1e999`/`±Infinity`/`NaN` are all legal limits.
- The defect: this library also answers "the limit is not a number" as `E_ILLEGAL_ARGUMENT_EXCEPTION`, mixed together with a real shape error.
- The fix: the step of `Double.parseDouble` failing was changed to return `como::core::E_NUMBER_FORMAT_EXCEPTION`.
- The criterion: `testChoiceFormat` **19 → 20** (`WhatIsRefusedAsWhat`: 5 NFE + 3 IAE + 7 "not a refusal"),
  two lines of old expectations in the table were changed to NFE, and `NameOf` filled in the mapping of NFE.
  **The before-the-change comparison**: swapped back to the old kind and rebuilt, 5 assertions of the new case red, and together with the two old cases, three cases FAILED.
- Checked along the way (**checked clean, no defect**): the NaN of `format(double)` lands in the first interval, `format(long)` is converted to double and then asked,
  the "longest match first" and the errorIndex of `parse`, and the ±0.0 and the subnormals of `nextDouble/previousDouble`,
  the same, character by character, as JDK17.
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3988 cases**.


**2026-11-11 (B273: `NumberFormat` silently writes a number that is not an integer as empty, fixed)**:

- The reference values: `/home/xilong/hd8t/tmp/jprobe/Mf1.java` and `Mf2.java` (the corners of MessageFormat: the quotes `'{0}'`/`''`/`a''b`/
  a lone quote, an out-of-bounds number `{9}`, a missing argument, the four bad patterns `{}`/`{0`/`{0,foo}`/`{-1}`, the write-back of `toPattern`, the 0/1/2/NaN of choice,
  a nested choice, and `{0,number,#.##}` given a string).
- The defect: `NumberFormat::Format(IInterface*, …)` recognizes only the integer family, and **the rest return NOERROR with `NULL` directly, writing nothing**.
  So `{0,choice,0#none|1#one|1<many}` given a **Double** argument outputs an empty string — the error is silent, neither reporting an error nor having a character.
  Given an `Integer` it is normal, so this line was hidden behind the existing cases the whole time.
- The fix: after the integer branch, if it is an `INumber`, `DoubleValue` is taken and it walks `Format(Double, …)` (Java's way),
  and if it is not a number, `E_ILLEGAL_ARGUMENT_EXCEPTION` is returned.
- The criterion: `testMessageFormat` **35 → 36** (`WhatJavaAnswersOfTheCornersOfThePattern`: 7 writings of quotes/out of bounds/a missing argument,
  4 lines of choice, a nested choice, 4 kinds of bad patterns, and 4 lines of `toPattern`). **The before-the-change comparison**: before the fix, those 4 lines of choice were all red.
- Checked clean along the way (agreeing with JDK17): `''` → `'`, a lone quote → empty, `a''b` → `a'b`, `a'{0}b'c` → `a{0}bc`, `{9}` beyond the arguments → the literal `{9}`,
  `{}`/`{0`/`{0,foo}`/`{-1}` → IllegalArgumentException, and the write-back of `'{'0}` of `toPattern` and of `0.0#…1.0<…` of choice.
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3989 cases**.


**2026-11-11 (the lenient parsing of SimpleDateFormat: checked clean, only a criterion added)**:

- The reference values: `/home/xilong/hd8t/tmp/jprobe/Sdf1.java` (the `idx`/`err` of 20 "time × lenient/strict",
  the write-back of four patterns of `toPattern`, the refusal of five bad patterns, and the default of `isLenient`) and `Sdf2.java`
  (the **round-trip string** of the same batch — the parse result is written back with the same format, so the comparison is not affected by the time zone).
- The 20 lines written in: `2024-13-01` lenient → **2025-01-01**, `2024-02-30` lenient → **2024-03-01**,
  `24:00:00` → **00:00 of the next day**, `00:60:00` → **01:00**; a leading space is still read, and trailing garbage is read only up to the 19th place;
  under strict, the four lines above are all `idx 0 / err 19`; `2024-01-01` (the moment missing) is `idx 0 / err 10` in both modes;
  `x` is `idx 0 / err 0` in both modes.
- Conclusion: **20 lines the same, character by character, as JDK17**, and there is no defect — the `lenient` of `SimpleDateFormat` and the advancing rule of `ParsePosition`
  are right. `toPattern` checked along the way (`yyyy-MM-dd`, `yy-M-d`, `yyyy-MM-dd'T'HH:mm:ss.SSSZ`, `yyyy DDD`
  written back as they are) and the bad patterns (a lone quote → `IllegalArgumentException`, and `y`/`y-y`/`""`/`yyyy-MM-dd HH` are all legal) also agree.
- The criterion: `testSimpleDateFormat` **29 → 30**.
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3990 cases**.


**2026-11-11 (B274: four places of `DecimalFormat.parse` differ from Java, recorded and not fixed)**:

- The reference values: `/home/xilong/hd8t/tmp/jprobe/Df1.java` — the `parse` of 26 "pattern × text" (the value, the kind, idx, err),
  the `format` of 11 doubles, and `getMaximumFractionDigits`/`getMaximumIntegerDigits`.
- **22 lines agree** (`1.25`, `1.2x`→1.2, `x1.2` refused, `1,234.5`, `50%`→50, `-1.25`, `(1.25)` refused, `1.25E3`→1250,
  `NaN`→NaN, `5.`→long 5, `-0`→-0.0, `00.5`→0.5, `50%` of `0%`→0.5 and `0.5%`→0.005, `0.00;(0.00)` recognizes only the parenthesis way…).
- **4 lines differ** (written into `WhatIsReadDifferentlyFromJavaForNow`, noting Java's answer one by one):

  | text | java | this tree |
  |---|---|---|
  | `1,2,3` | `L123` idx 5 | refused (idx 0 / err 0) |
  | `""` | `~` idx 0 / **err 0** | `~` idx 0 / err **-1** |
  | `-` | `~` idx 0 / **err 0** | `~` idx 0 / err **1** |
  | `1e3` | `L1` idx **1** | `L1000` idx **3** |

- The cause: `②` is in the early return of `DecimalFormat::Parse` itself (the error bit is not set when `index >= length`); `①③④` are the base difference between ICU's
  `DecimalFormat` and `java.text.DecimalFormat`. Fixing `①③④` would need post-processing added on top of ICU, and the branches
  `parseBigDecimal`, `parseIntegerOnly`, and `0%` would have to be considered together, so this round only pins the criterion.
- The criterion: `testDecimalFormat` **16 → 19**.
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3993 cases**.


**2026-11-11 (half of B274 fixed on the spot: `parse`, when "there is nothing left that can be read", no longer leaves the error bit empty)**:

- the reference values were taken first (`/home/xilong/hd8t/tmp/jprobe/Df2.java`): the start asked once at the end of the text, after it, and before it —
  `("" ,0)` → `err 0`, `("ab",2)` → `err 2`, `("ab",5)` → `err 5`, `("1.5",3)` → `err 3`,
  while `("ab",-1)` → **`err -1`** (a start before the text does not set the error bit).
- The change: `DecimalFormat::Parse` originally combined `index < 0 || index >= length` into one early return, and neither sets the error bit;
  now they are split — `index < 0` still says nothing (agreeing with Java), and `index >= length` does `SetErrorIndex(index)`.
- The criterion: the `""` line was moved from the "known deviation" table back to the table that asserts by Java (`~` idx 0 err 0); the deviation table has three lines left
  (`1,2,3`, `-`, `1e3`), still writing Java's answer one by one. `testDecimalFormat` is 19 cases, all green.
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3993 cases** (the case count is unchanged, and what was changed is one assertion line inside the same case).


**2026-11-11 (the boundary of CharArrayReader: checked clean, only a criterion added)**:

- The reference values: `/home/xilong/hd8t/tmp/jprobe/Car1.java` — `read()`, `ready()`, `skip(-5)`, `skip(100)`, `ready`/`skip` at EOF,
  `markSupported`, reading after `Reset`, `read(char[0],0,0)` at EOF, `read(char[5],0,5)` at EOF,
  the two out-of-bounds ports, reading after closing, and `close` twice.
- The 11 groups written into the criterion: **a span of length 0 at EOF still answers 0** (not -1), a non-0 length at EOF answers -1,
  `off+len` too long / `off<0` / `off>len`, all three → `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`, `skip(-5)`→0,
  `skip(100)`→2 remaining, `ready` at EOF is false, `markSupported` is true, after `Reset` it is back at the start and `a` can still be read,
  after closing `read` → `E_IO_EXCEPTION`, and `close` twice does no harm.
- Conclusion: **the same, character by character, as JDK17**, and both the parameter check and the return value of `CharArrayReader` are right — this kind of porting illness of "one check short"
  is not at this place.
- The criterion: `testReader` **14 → 15** (along the way, one `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`
  qualifier in that file that had been changed by mistake was restored).
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3994 cases**.

**2026-11-11 (the line ending of readLine and the ready of StringReader: checked clean, only a criterion added)**:

- The reference values: `/home/xilong/hd8t/tmp/jprobe/Br1.java` — the full `readLine` sequence of 15 kinds of text (null recorded as N),
  `StringReader.ready()` at the start and at the end, `skip(-3)`, `skip(100)`.
- All 15 lines of `readLine` are the same as Java: `"\r"` ending alone also counts as a line (`[a]N`), `\r\n` counts as **one** ending,
  an empty line is a line (`"\n"`→`[]N`, `"\r\r"`→`[][]N`, `"a\n\nb"`→`[a][][b]N`, `"a\r\n\r\nb"`→`[a][][b]N`),
  an ending at the end does not add an extra line (`"a\n"`→`[a]N`), and empty text has not one line (`N`).
- `StringReader`: `ready` answers true both at the start and **at the end** (Java's `StringReader.ready()` is always true,
  different from the "false at the end" of `CharArrayReader`, and this point is easy to copy wrong); `skip(-3)`→0, and after reading to the end `skip(100)`→0.
- Conclusion: the two implementations (`BufferedReader::ReadLine` and `StringReader::IsReady`) are isomorphic with OpenJDK, **no defect**.
- The criterion: `testReader` **15 → 17**.
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3996 cases**.


**2026-11-11 (the components of URI: checked clean, only a criterion added)**:

- The reference values: `/home/xilong/hd8t/tmp/jprobe/Uri1.java` — 23 writings each asked `isAbsolute`/`getScheme`/`getAuthority`/
  `getHost`/`getPort`/`getPath`/`getQuery`/`getFragment`/`normalize()` (taking the decoded set, agreeing with the method face of this library's `IURI`).
- All 20 lines written into the criterion are the same as Java: `normalize` of `http://example.com/a/./b/../c` → `http://example.com/a/c`,
  the case of `HTTP://Example.COM/A` **kept as it is**, the path of `mailto:a@b.c` and of `a:b` is null (opaque),
  the toString difference of `file:/a/b` and of `file:///a/b` is only whether the authority was written, the path of `?q`/`#f`/`\"\"` is **an empty string** (not null),
  `//example.com/a` has an authority and no scheme, so `isAbsolute` is false, `%41`→`A` while `a%2fb`→`a/b` (after decoding),
  the host of `[::1]:8080` is `[::1]`, and the port is 8080.
- The four illegal ones (`http://example.com/a b`, `http:`, `http://`, `http://exa mple.com/`) are all refused, the same as Java.
- Conclusion: the parsing and the normalize of `CURI` have **no defect**.
- The criterion: `testURI` **21 → 22**.
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3997 cases**.


**2026-11-11 (B275: the sixteen-byte hash of `InetAddress` kept only the last group, fixed)**:

- The reference values: `/home/xilong/hd8t/tmp/jprobe/Ia1.java` — six addresses asked `hashCode()`: three of four bytes, `::1`, and two groups of sixteen bytes.
- The defect: this library folds `value = (value << 8) | byte` in byte order, which for sixteen bytes is equivalent to **keeping only the last group of four bytes**;
  Java is "each byte shifted left by `8 × the number of bytes behind it` and then accumulated", and the shift wraps around on 32 bits, so it equals **the four groups added**.
  `::1` is 1 on both sides (so it never showed), but `1:0:0:0:2:0:0:0:3:0:0:0:4:0:0:0` is Java **167772160**, this library 67108864;
  `0102:0304:…:0f10` is Java **471868456**, this library 219025168.
- The fix: changed following Java's formula.
- **A pitfall that was stepped on**: the first version took the byte as **signed** (Java's `byte` is negative, and `-1 << 24` is `0xFF000000`),
  and the result was `255.255.255.255` answering **-16843009**; while Java answers **-1** — which says its shift is **unsigned**. After changing back to `& 0xff`, all six lines are green.
  This line is worth recording: reasoning from "Java's byte is signed" reasons wrong, and the reference value is more reliable than the reasoning.
- The criterion: `testInetAddress` **9 → 10**. **The before-the-change comparison**: the two sixteen-byte lines red.
- Recorded along the way (the completeness of the interface): `IInetAddress` has only `GetAddress`/`GetFamily`/`GetHostName` (+`Equals`/`GetHashCode`),
  and `IInetSocketAddress` has only `Get/SetAddress`, `Get/SetPort`, `GetHostName` — `net` is **a deliberate subset** (a data carrier, and it does not do name resolution).
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3998 cases**.


**2026-11-11 (the unicode judgments of Character: checked clean, only a criterion added)**:

- The reference values: `/home/xilong/hd8t/tmp/jprobe/Ch2j.java` — 21 code points each asked `isDigit`/`isLetter`/`isAlphabetic`/
  `isWhitespace`/`isSpaceChar`/`isUpperCase`/`isLowerCase`/`isDefined` and `toUpperCase`/`toLowerCase`.
- All 20 lines written into the criterion are the same as Java, of which a few places go off shape most easily: `\u00A0` **is a SpaceChar but not Whitespace**,
  `\t`/`\n` **are Whitespace but not SpaceChar**, `toUpperCase(char)` of `ß` is still `ß` (the char version cannot expand into `SS`),
  `toLowerCase` of `İ`(0x130) is `i`(0x69), `toUpperCase` of `ı`(0x131) is `I`, `toUpperCase` of `ς`(0x3C2) is `Σ`,
  Arabic/Persian/Devanagari digits are all digits, the mapping of the fullwidth `Ａ`/`ａ`, a Chinese character is neither upper nor lower, and `$` is not a letter.
- **One deliberate difference (already noted)**: `😀`(0x1F600) is truncated to `0xF600` inside Java's 16-bit `char` (so `toUpperCase` answers `0xF600`),
  and this library's `Char` is 32 bits and keeps the whole code point, answering `0x1F600`. This is a shape **better than Java**, not a defect — the first version asserted by Java's truncated value,
  and it was red for nothing once.
- Conclusion: the predicates and the mappings of `Character` (the ICU `u_isdigit`/`u_toupper` family) have **no defect**.
- The criterion: `testCharacter` **19 → 20**.
- Regression: the release full suite is **246 passed / 0 failed / 8 skipped / 3999 cases**.


**2026-11-11 (the radix conversion and the parsing of Integer: checked clean; and at the same time one new high-risk item was pinned: CHM crashes on growing)**:

- The reference values: `/home/xilong/hd8t/tmp/jprobe/Int1.java` — `toString(x, radix)`, `toHexString/Octal/Binary`,
  `parseInt` (including the `0x` prefix, radix 1, an empty string, null), `Character.forDigit`/`digit`.
- Written into the criterion: 8 lines of `toString` (`MIN_VALUE` at radix 16 is `-80000000`, and **both radix 1 and 37 degenerate to decimal**),
  three named radices, and 11 lines of `parseInt`. **All the same as Java**, including the two lines that are easy to remember wrong:
  `parseInt("0x10", 16)` **throws NFE** (the `0x` prefix is recognized only by `decode`), and both `parseInt("", 10)` and `parseInt(null)` are NFE.
- The criterion: `testInteger` **31 → 32**.
- **Found in the same round (B276, high risk, not fixed)**: `testConcurrentHashMap` in the suite occasionally core-dumps (that round's total case count was short by 51).
  A parallel pressure test can reproduce it stably: 8 copies × `--gtest_repeat=40`, 2 crash at rounds 23/32, and **the crash point is always
  `PutsThatKeepItGrowingLoseNothing`** (the growing path); and the log before the crash is full of `DEBUG: putval walk hash=… ehash=… keySame=…`
  — **a debug print was left inside putVal**. A single run of the 51 cases all passes, so this is a race. Recorded, and the next round, following the lesson of B269, first rules out global state on the test side.
- Regression: this round's suite measured **245 passed / 1 crash / 3949 cases** (the 51 cases missing are that round of CHM); no failing case.


**2026-11-11 (the investigation of B276 and half a fix: the debug print inside putVal was deleted; the crash is still not fixed)**:

- first it was confirmed that it is not the test side: `PutsThatKeepItGrowingLoseNothing` builds a new map every round, the threads hold only a local `AutoPtr`, and all of them `Join`,
  and **there is no shared state across a repeat** — the cause of the B269 kind, "several threads share one out-parameter", can be ruled out.
- The reproduction was narrowed to a single case: `--gtest_filter='*PutsThatKeepItGrowingLoseNothing*' --gtest_repeat=60`,
  8 copies in parallel **4/8 crash** (rounds 15 / 14 / 34 / 54). The crash point is fixed on the growing path triggered by a concurrent `Put`.
- **The half that was fixed**: `fprintf(stderr, "DEBUG: putval walk hash=%d …")` of `ConcurrentHashMap.cpp:1631`
  was deleted — it flushes stderr on every insertion, both polluting the output and dragging the race window slower. After the deletion, a single run of the 51 cases all passes; **the crash is still reproduced at the same rate**
  (2/8), which says it is only noise, not the cause.
- **What was not caught**: a gdb eight-copy repeat of 60 did not crash once (the debugger drags the timing slower and it cannot be reproduced); the ASan build (with the ODR check turned off)
  also did not crash for 20 rounds × 4 copies. The next step can only add a counter / an on-the-books probe in the code, and not go through the debugger.
- Regression: this change of deleting the print does not affect the criterion count (3999 + this round's Integer criterion = 4000).


**2026-11-11 (B277: the thread-birth count has no lock — nailed by TSan; adding a lock following ART makes the startup die at once, rolled back)**:

- the means got through: TSan needs ASLR turned off (`setarch $(uname -m) -R`) before it can run in the container; as soon as it ran it gave **537** data races.
- **The first report** (and also the most valuable one): `NativeRuntime::StartThreadBirth` (main writes) and
  `NativeRuntime::EndThreadBirth` (the new thread T2 reads) have no synchronization on the same `size_t mThreadsBeingBorn` —
  both `StartThreadBirth()` and `EndThreadBirth()` are a bare `++`/`--`, and in ART this pair holds `runtime_shutdown_lock_`.
- Trying to add `NativeMutex::AutoLock(…, *Locks::sRuntimeShutdownLock)` following ART: **the whole runtime dies at startup** —
  the binary prints only the one line `new CBootClassLoader` and then exits (rc=0, no gtest output). The reason is that this pair of functions is called before the lock is established,
  and at that moment `sRuntimeShutdownLock` is still empty. **All of it was rolled back** (`git checkout` of the two files), and after rebuilding, `testConcurrentHashMap` 51/51 recovered.
- Conclusion: the defect is real (TSan has a stack), but the fix is either to sort out the order of "the lock is usable vs the first birth registration", or to change to `std::atomic<size_t>`
  and go around the lock order. Recorded as B277, done next round.


**2026-11-11 (B277 fixed; the root cause of B276 was pointed out by TSan)**:

- `B277` goes atomic: `mThreadsBeingBorn` was changed to `std::atomic<size_t>`, and the two function bodies were not touched (the path of adding a lock dies at startup, already recorded).
  The verification: `testConcurrentHashMap` 51/51; TSan reran the same case, and the report **no longer has** `StartThreadBirth`/`EndThreadBirth` (before the change it was the first one).
- After B277 was fixed, the **first report of TSan changed to inside CHM**:
  `PutTheCellsIn` (`ConcurrentHashMap.cpp:2491`, `Array<CounterCell*>::operator=`) writes,
  `ReadTheCells` (`:2475`) reads, and the same address has no synchronization. `como::Array` is a handle with a reference count,
  and a concurrent whole replacement is bound to tear the reference count — this is exactly the shape of the `B276` crash and of the earlier `DecStrong() called … too many times`.
  Java's `counterCells` is `volatile CounterCell[]`, and reading the field once is enough; this library made it an assignable `Array`, and a read became "copy the handle + add a reference".
- Re-pressured: after B277 was fixed, 8 copies × 60 times of `PutsThatKeepItGrowingLoseNothing` still **3/8 crash**, which says the `counterCells`
  line is the main cause, and the next step is changed following "the read path takes the pointer only once, and the write path swaps the handle atomically".
- Regression: the release full suite is left to be run together next round (this round's change is only one type in `NativeRuntime.h`).


**2026-11-12 (a special item on the legality and the boundary of input parameters: a window overflow, an optional out-parameter written through, and a header missing an include)**:

- the goal of this round is "the argument check of every outward function", and the method is to do four reusable heuristic scans first, and then locate one by one:
  ① `[in] T* p` is dereferenced by `p->` / `*p` in the function body while the whole function has no null judgment (1056 candidates, and those
  "Java allows null to be passed" were screened out by hand); ② a window parameter of the kind `(Array<T>& arr, Integer offset, Integer count)`
  is indexed in the function but has no `GetLength` / out-of-bounds criterion (30 candidates); ③ an optional out-parameter of `[out] … * name = nullptr` in `.cdl`,
  whose implementation does not ask whether it is empty before writing `*name` (34 method names → **1 place** in the whole tree that really hits); ④ between methods of the same name,
  "some check and some do not" (2875 lines, used mainly to find **a same-family miss**). The three defects of this round come from ④, ③, and ② respectively.
- **B278 (the build)**: `ConcurrentHashMap.h` has `std::mutex mCellsLock` but no `#include <mutex>`
  (the previous commit rebuilt only the `.cpp` of libcore, and that TU happened to bring `<mutex>` in indirectly). A clean checkout of the whole tree stops at
  `DateFormatSymbols.cpp: ‘mutex’ in namespace ‘std’ does not name a type`. After the include was added, the whole tree has 0 errors.
- **B279 (a crash)**: `ConcurrentHashMap::Replace(key, oldValue, newValue)` (three parameters, not asking the answer) **is bound to segmentation-fault**:
  the cdl has `[out] Boolean* result = nullptr`, but the implementation unconditionally does `*result = …`; the other branch right next to it in the same file
  asks `nullptr != result` first. Before the change that case is `exit=139`, with no summary line; after the change `testConcurrentHashMap` **51 → 52**.
- **B280 (an out-of-bounds window)**: both bridging streams of `Channels` and the scatter/gather of `CSocketChannel` all write
  `offset + length > arr.GetLength()`, and adding two numbers that are each inside the Integer range overflows into a negative, so **an out-of-bounds window
  is taken as being inside the array**: the bytes read back out of bounds are written into the stand-in of `Array::operator[]` (silently discarded) and NOERROR is answered;
  `Read(got, 1, 0x7FFFFFFF, n)` was measured to first do **a 2437 ms allocation of 2 GB**; the loop upper bound of scatter/gather
  is the same sum, so it answers NOERROR 0. The same place also takes a null array as an empty array (`GetLength()` answers 0 for null).
  All four places were changed to "ask `IsNull` first, and then judge the window by the amount remaining"; the three entries of `Piped*` originally blocked with `(off+len) < 0`,
  functionally right but depending on a signed wraparound (UB), and they were gathered into the same writing.
  **The criterion**: `testChannels` **4 → 5** (`AWindowThatIsNotOverTheArrayIsRefused`, the four entries + a null array +
  "not one byte was written into the caller's array"); `WhatCannotBeScatteredOrGatheredIsRefused` of `testSocketChannel`
  added 6 lines. **The before-the-change comparison**: all six assertions of `testChannels` red, and `got[1]` was really written with `'d'`; all six of `testSocketChannel`
  red (all answering 0); after the change 5/5, all passing, and `testPiped` 16/16.
- **Walked through clean (no code changed)**: `Buffer::CheckBounds` (summing with Long, and both the positive and the negative examples are right), `Read/Write/Map/Truncate/Lock` of `FileChannel`
  (a negative is IAE in every case, and `Map` also blocks the overflow of `position+size` and exceeding `Integer`),
  `Selector` (the ops mask of `Register`, and a negative of `Select` = waiting forever, is a contract the cdl writes plainly), `Send/Receive` of `DatagramChannel`,
  the null and the read-only judgment of `CharsetDecoder/Encoder`, `ArrayBuffer::EnsureByteLength`
  (using the difference and not the sum), and `Get/Set` of `Array` (out of bounds answers `E_ILLEGAL_ARGUMENT_EXCEPTION` and does not write).
  Two more lines recorded that **do not count as defects**: `CHECK(SUCCEEDED(ec))` inside `Formatter::Width/Precision` is
  an empty macro under the shipping configuration (`_DEBUG` is never defined), and on failure `mWidth/mPrecision` stays -1, and afterwards it answers
  `E_ILLEGAL_FORMAT_WIDTH/PRECISION_EXCEPTION` by the contract, agreeing with Java; `Substring` of `StringReader` clamping out of bounds
  is an existing semantic (section C of `known-issues` writes plainly that it must not be changed for some caller).
- **Regression**: the release full suite is **247 binaries / 246 passed / 0 failed / 8 skipped / 4002 cases** (the baseline 4000,
  +2 is `testChannels` and `testConcurrentHashMap` each +1; the 7 ZMQ binaries are not configured on this machine, the same as the baseline).


**2026-11-12 (the second round: a stream takes "there is no array" as "an empty array", B282)**:

- this round started from "the same thing is written differently in each implementation": `Array::GetLength()` answers 0 for an array that is not there
  too, so the window criterion `size > buffer.GetLength() - offset` treats `null` and `Array(0)` the same.
  `Read(nullArray, 0, 0, n)` / `Write(nullArray, 0, 0)` therefore answer `NOERROR` and give 0 — a silent
  empty operation, and the caller thinks "the stream has come to the end". Java is `read(cbuf, 0, cbuf.length)`, asking the length first,
  and if it is not there, NPE. Scanning with "which Read/Write receive an Array and have no `x.IsNull()` in the body" found 62 places,
  of which 39 are the outward entries of this layer of streams (the rest are the Os layer and StringBuilder, see below).
- The change: all 39 places add `IsNull()` → `E_NULL_POINTER_EXCEPTION` **at the position Java would ask** —
  first ask the state at the door (`EnsureOpen`), then ask the length of the array, and only then does it come to the window. So the three things each go to their own place:
  a closed stream + an empty array is still `E_IO_EXCEPTION`, an open one + an empty array is NPE, and an empty array + an out-of-bounds window is still
  `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`.
- **The criterion**: a new `testNullArray` (3 cases). It covers the two overloads of the four base classes InputStream/Reader/OutputStream/Writer,
  and the concrete classes Buffered/ByteArray/CharArray/Sequence/Print/Pushback/
  LineNumber and so on; each entry is asked a null array once, and **it is asserted that after the refusal the original four bytes/characters
  are still there** (a refusal is not "read empty"). **The before-the-change comparison: all 20 assertions red, all answering NOERROR 0**; after the change 3/3.
- **Deliberately not touched**: ① `AbstractStringBuilder::Append(Array<Char>)` writing "null" for null is Java's
  behavior (`append(char[])` walks `appendNull`), not a defect; ② the Os layer of `libcore/io`
  (Linux/BlockGuardOs/ForwardingOs/IoBridge) and `StringBuilder::Insert` are not in this round —
  the former is not directly visible to the caller, and the latter has to be compared one by one against Java's StringIndexOutOfBounds semantic.
- **The reusable part of the scan**: "methods of the same name, some check and some do not" this time gave a candidate set of 62 places,
  while judging "whether it should be checked" used the Java-side source of Java (the implementation of `Reader.read(char[])` is only one line).
  Looking only at the COMO implementation would reach the conclusion "null is the same as an empty array", which is self-consistent but they are inconsistent.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4006** cases
  (the previous round 4003, +3).


**2026-11-12 (the third round: the same-family spread of the buffer, B283)**:

- the same family as B282 spread to NIO: `ByteBuffer.get(byte[] dst)` in Java is exactly
  `get(dst, 0, dst.length)`, while this side, at every place, is
  `CheckBounds(offset, length, dst.GetLength())` — an array that is not there gets a length of 0,
  offset=0/length=0 therefore passes, and `Get(nullArray)` / `Put(nullArray)` answer NOERROR,
  and not one element moves. 56 places were scanned out (seven abstract classes × the two forms Get/Put + seven Heap*Buffer +
  DirectByteBuffer + seven ByteBufferAs*Buffer).
- The change and the position are not one character different from B282: `IsNull()` → `E_NULL_POINTER_EXCEPTION`, placed
  before `CheckBounds`. So "an empty array + an out-of-bounds window" is still IOOBE, and "an open one + an empty array" is NPE.
- **The criterion**: `testNullArray` 3 → 4 cases (IByteBuffer and ICharBuffer each ask the
  whole span and the window of get/put, 8 lines in all; plus a positive comparison, "after the refusal the eight bytes can still be written as a whole span and read back in order").
  **The before-the-change comparison: all 8 assertions red, all answering NOERROR 0**; after the change 4/4.
- **Not changed together**: `Wrap(Array, …)` already asks ( `ByteBuffer::Wrap` has an IsNull criterion),
  and "an empty array wrapped into an empty buffer" is Java's behavior, not a defect;
  the Os layer of `libcore/io` (`Linux::Read/Write` and so on) still takes null as empty — the caller of
  `bytes.GetLength()` of that layer is IoBridge/BlockGuardOs, there is no external entry, and it is left for a round.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4007** cases
  (the previous round 4006, +1).


**2026-11-12 (the fourth round: a cycle in the metadata type chain, B284)**:

- this round changed the method: the metadata fuzz test of `test/bug_hunting/reflect` (a fixed seed, which the suite needs
  to be repeatable) was given an optional override `METAFUZZ_SEED`, and then **the seeds were scanned** (about 1 second each). Of seeds 1..420,
  **seed 255 crashes** (rc=139); the gdb stack is the same return address for dozens of layers in a row — not a dirty pointer,
  but **a recursion that does not terminate**. The last log line before the crash is
  "CMetaType: The type (18) is not supported in BuildName."
- The root cause: the `mIndex` of an Array in the metadata is "which one the element type is", and deserialization only checked that it is
  inside 0..mTypeNumber-1, and **did not check whether this chain loops back to itself**. Both places go on for infinite layers:
  the `CMetaType` constructor builds another itself by the element type, and the Array branch of `BuildName` recurses to ask the name.
- The change follows the old place and the old shape of B20/B58: `MetadataSerializer::TypeChainEnds()` is placed side by side with
  `BaseInterfaceChainEnds()` (only an Array moves this step; `mIndex<=0` is the end;
  still not ended after one step more than the types, and it is a cycle), called after the type array has all been deserialized.
- **The criterion**: the new case `MetaFromBytes.AnArrayTypeWhoseElementTypeIsItself` — the mIndex of every Array in the real metadata of libcore
  was changed to point at itself in place (the number is still inside the range, so that check lets it through).
  **Before the change, a segmentation fault (a stack overflow, with no summary line), and after the change 1/1**; the whole binary is 43/43;
  all 900 seeds pass.
- **Two reusable lines**: ① "whether the number is inside the range" and "whether the chain loops back to itself" are two things, and the former having been checked
  is not the same as the latter having been checked — the base chain of an interface has already been fixed this way twice, and this type line is the third time;
  ② a fixed-seed fuzz test plus an env override can scan the seeds, which is much faster than changing the test and coming back.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4008** cases
  (the previous round 4007, +1).


**2026-11-12 (the fifth round: a patrol of the date-format pattern, and no defect was found)**:

- this round moved the method of "scanning the seeds" to another place that reads its own product: `SimpleDateFormat::ApplyPattern`
  compiles the pattern into `mCompiledPattern` and then walks it, while the "count" of a run of letters is stored in one byte
  (255 is the boundary, and a longer run has another way of storing) — the place where compiling and walking most easily fail to match.
- The new case `DateFormatPatternFuzz.EveryPatternIsEitherRefusedOrPrinted`: a boundary table of 40
  patterns (1/2/254/255/256/257/300/1000 y, each paired with an unclosed quote and a suffix) + a fixed seed of random
  3000 patterns (`DATE_PATTERN_SEED` can override). It is required neither to crash nor to hang; being refused is a normal answer.
- **No defect was found**: this machine scanned **2000 seeds × 3000 patterns = 6 million patterns**, zero crashes and zero hangs.
  Recorded honestly, and it is not taken as a criterion.
- **A pitfall of the test itself (the first version falsely green)**: `String pattern;` starts from "there is no text",
  and the first `pattern = pattern + c` wrote the literal `"(null)"` into the pattern, so all 3000 patterns
  were refused, `accepted == 0`, and the case was green anyway. Only after the two assertions `accepted > 0` and `refused > 0` were added
  did it catch itself. **Every case that "generates a string at random" has to assert that what was generated really
  is that side's**.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4009** cases (+1).


**2026-11-12 (the sixth round: a patrol of the regex, and one upstream dead loop was found, B285)**:

- the method is the same as the previous round: a random pattern + a fixed seed (`REGEX_SEED` can override) + scanning the seeds. Of 3000 seeds,
  **42 do not come back** (rc=124). The smallest one is `^*?a3b` — a quantifier added to the zero-width assertion `^`.
  The gdb stack is in `icu_70::RegexMatcher::MatchChunkAt`, that is, stuck inside ICU's regex engine.
- **Three pieces of side evidence say it is not in this tree**: ① a 20-line program written directly with ICU (not going through comort/libcore at all)
  running the same pattern and the same text likewise does not come back; ② the same pattern returns at once for `"ab"` and hangs for `"abc"`
  — it is a dead loop related to the length; ③ Java's `Pattern`, for `^*?a3b`/`^*a3b`/`^+a`/`$*a`/`\b*a`,
  all gives an answer within 155µs.
- **Not fixed**: to go around it the pattern would have to be rewritten before it is handed to the engine (for example taking `^*` as `^`), which would deviate from Java's
  semantic; recorded into known-issues B285 ("a pattern that is not trusted can hang the process" is worth writing down).
- **The case side must dispose of it**: the patrol skips this family (`QuantifiesAnAssertion`), or the suite itself would be
  hung — this line itself is "a case cannot take a known dead loop as something to run through once".
- After the filtering, **1500 seeds × 3000 patterns ≈ 4.5 million patterns** were scanned, zero crashes and zero hangs.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4010** cases (+1).


**2026-11-12 (the seventh round: a patrol of the decimal-format pattern, and no defect was found)**:

- the previous round found one dead loop on ICU's regex engine (B285), and this round checks its neighbor:
  the pattern of `DecimalFormat` is also handed to the same engine. A random pattern (`0#.,;E%‰-+'` and digits) +
  one long run of 250..310 every 100 rounds (the count of the number of digits in the engine is stored in one byte).
- **No defect was found**: 2000 seeds × 3000 patterns ≈ **6 million patterns**, zero crashes and zero hangs;
  what was accepted all answered `ToPattern + Format(1234.5)`.
- The conclusion is recorded, and "the same engine" is not taken as "the same illness" — that regex one is a zero-width assertion plus a quantifier,
  and this decimal one has no counterpart.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4011** cases (+1).


**2026-11-12 (the eighth round: a patrol of URI and of the choice format, and neither found a defect)**:

- this round changed to two places that "read text someone else wrote":
  ① `CURI` (a handwritten port of RFC 3986): of 3000 specifications, three tenths are random garbage, and seven tenths are pieced together from "an ambiguous
     scheme × an authority with or without brackets × a path with or without an escape/a space × query/fragment"
     (otherwise a random string is almost all refused, and the half that is accepted is not covered). Once accepted, ToString + the six
     Get + building it again with the result of ToString, requiring them to be the same character by character. **3000 seeds scanned ≈ 9 million lines**,
     1321 accepted / 1679 refused, zero crashes, and zero round trips that do not match.
  ② `CChoiceFormat::ApplyPattern`: 3000 random patterns + one long run of 250..310 every 100 rounds,
     **2000 seeds ≈ 6 million patterns**, zero crashes.
- Along the way, the static scan of "an integer-type argument" was tightened by one version (requiring the parameter to appear in a comparison, or to be handed to a function whose name carries
  Check/Ensure/Bounds/Index, or to be guarded by `FAIL_RETURN`), and 491 candidates dropped to 339,
  and the conclusion of looking at them one by one is that none counts as a defect: the `ReadChar(index)` family of `DataView` is handed to `GetIndex()`,
  `TimeUnit::ToXxx(count)` is a multiplication conversion, and `Matcher::Region(start,end)` is handed to the range check of `Reset`.
  **This kind of scan has been squeezed dry here**, and tightening it further would leave only noise.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4013** cases (+2).


**2026-11-12 (the ninth round: a check of two kinds of "it looks wrong, but it is actually right", and there is no defect)**:

- **the swap branch of `Memory::PeekCharArray` uses `SwapIntegers` (4 bytes)**: the first glance is
  "Char is 2 bytes, and swapping by 4 bytes → twice as much was written, a heap overflow", and `DirectByteBuffer::GetUnchecked`
  is exactly passing `!mNativeByteOrder` straight down. **After it was checked, it is not a defect**: `Char` of this tree is
  `char32_t` (`como/runtime/comotypes.h:46`), 4 bytes — the stride of `SwapIntegers` and of
  `dst.Copy((Char*)address, count)` both match; `GetChar(index)` using
  `PeekInteger` (4 bytes) is the same reason. **This is one deliberate difference of this tree from Java (Char is
  UTF-32), not the size got wrong**. The next time a place of this kind, "the number of bytes does not match the element type", is looked at, first ask
  `sizeof(Char)`.
- **the native helpers of `[out] Array<T>&` such as `Memory::PeekByteArray` do not judge the window**: their
  only callers, `DirectByteBuffer::Get(...)`/`GetUnchecked(...)` and
  `NioBufferIterator::ReadByteArray`, have all asked about emptiness, `CheckBounds(offset, length,
  dst.GetLength())`, and `length <= remaining` before the call, while `Memory` itself **has no CDL interface**
  (it is not a public API), so no check is added there; `Arrays::CheckOffsetAndCount` has also been checked
  (neither `(offset | count) < 0` nor `arrayLength - offset < count` overflows).
- **Regression**: the two fuzzes of this round (URI, 9 million lines, and the choice format, 6 million patterns) are in the previous section;
  the check of this section **changed no code**.


**2026-11-12 (the tenth round: a line-by-line comparison of Collections against Java, B286)**:

- back to the "reference table" line. The object of this round is `como/util/Collections` (45 static methods, which previously
  **had no Java reference table**). The expected values were all taken from the two probes of Java 17 on this machine (`C1.java`/`C2.java`).
- **One place was found (B286)**: `CreateSetFromMap(a map that is not empty)` is accepted as written, while the first sentence of the constructor of Java's
  `SetFromMap` is `if (!map.isEmpty()) throw new IllegalArgumentException`
  — whether this collection "counts as a member" is "whether the key is in the map", and every pair that already exists becomes a member the collection itself
  did not put in and cannot take out, and `size()` is not zero from the start. The change: ask `IsEmpty`, and if it is not empty
  hand back null (the refusal of this API is a null pointer), and the header says so.
- **The rest are the same, line by line** (40-plus assertions, all entered into the case and held): nine distances of rotate (including INT_MIN/INT_MAX
  and the landing point of "going around"), six insertion points of binarySearch, two subList lookups (**an empty target answers 0 and
  size**, and a longer target answers -1), frequency(there is nothing), disjoint(empty), addAll(an empty array),
  min(empty), nCopies(0/-1), copy(the destination cannot hold it), swap(the same address / out of bounds), reverse(empty), fill,
  five steps of asLifoQueue (**what was put in first comes out last**), the equals of unmodifiableList and
  iterate-remove, the refusals of singletonMap/emptyMap/emptyList, and **shuffle the same, bit by bit, as Java
  with the same seed** (seed 42 → 2 1 5 6 4 3) — this line pins the Random and the shuffle algorithm of both sides
  together.
- **Two places are my own expectation written wrong**: ① that section of LIFO forgot "what was put in earliest is still lying at the bottom", and took the `Poll` that should answer 1
  as one that should answer empty; ② it was forgotten that `createSingletonList`/`createSetFromMap` are signatures of "handing back
  a null pointer means a refusal". After they were corrected, 107/107.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4015** cases (+2).


**2026-11-12 (the eleventh round: a line-by-line comparison of Arrays against Java, and no defect was found)**:

- along the reference-table line, this round changed to `como/util/Arrays` (run, copy, hash, text, sort).
  70-plus assertions, and the expected values were all taken from `A1.java` of Java 17 on this machine.
- **No defect was found**, including the two places that are easiest to write mixed up: ① a run in reverse answers IllegalArgumentException,
  and going past the array answers ArrayIndexOutOfBoundsException (`RangeCheck` is already separated); ②
  the **end of `copyOfRange` is allowed to go past the array** (padded with 0) while **the start is not allowed** (`ACopiedRange` matches).
  The fixed values of the eight kinds of `GetHashCode` are also the same, line by line (1231/1237 of boolean, the high-bit folding of long,
  and an empty array answers 1).
- One place recorded that **differs from Java deliberately**: `GetHashCode(an array that is not there)` answers 0 in this tree, while Java answers
  NullPointerException — this function returns Integer, and there is no place to report an error, so a number has to be chosen;
  it is written down in the case, and a change will be seen.
- **A pitfall of the test itself (stepped on once)**: `Array<IInterface*> a(3); a[0] = CoreUtils::Box(1);`
  — `operator[]` hands back `IInterface*&` and does not add a reference, while the temporary `AutoPtr` puts that one
  away when the statement ends, and the array is left with a pointer nobody holds, and `Object::ToString(list)` SIGSEGVs on the spot. **Putting something into
  an `Array<of a type with a reference count>` always goes through `Set`.**
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4016** cases (+1).

## 2026-11-12: the "publish order" of a concurrent container (B276 fixed, B287 recorded)

- **The main line**: the semantic difference between C++ reference counting by hand and Java's GC. What is put in a slot is a bare pointer,
  and the order of the two steps "putting the object into the slot" and "adding one reference to the object" decides whether another thread reads
  a piece of memory nobody owns.
- **B276 (fixed)**: `CasTabAt`/`SetTabAt` of `ConcurrentHashMap` originally CAS first and then
  `REFCOUNT_ADD`. The moment the slot points at it, another thread can swap it away and hand it to limbo to be reclaimed, and that last
  AddRef lands on an object that has already gone to zero (`IncStrong() called on ... after last strong ref`).
  A `backtrace` temporarily added on the error-report branch of `RefBase::IncStrong` caught `CasTabAt <- PutVal`.
  The change: add the reference first and then CAS, and if it fails give it back; only on success `HandOverToTheLimbo`.
  Before the change, 8 copies × 60 rounds, 2/8 and 3/8 crash; after the change, 8 copies × 150 rounds (1200 rounds), zero crashes.
- **The same family**: `CasItem`/`CasNext`/`CasTail`/`CasHead` of `ConcurrentLinkedQueue`
  are the same shape, and were changed together. **There is no criterion** — the newly added concurrency case, on the code before the change, 8 copies × 60 rounds,
  is 8/8 all green, recorded as it is.
- **The criterion**: `testConcurrentHashMap` 52 → 53 cases
  (`PairsPutInAndTakenOutAtOnceFromTheSameBuckets`: 8 threads, 4 keys of its own per thread,
  putting and taking at the same time, 40 rounds). Before the change, 8 copies × 40 rounds, 8/8 not green (7 segmentation faults + 1 assertion), and after the change all green.
- **B287 (not fixed, newly found)**: the same shape was pressed with "after every thread has stopped, is GetSize equal to
  the number that can still be asked", and the answer is no: 1~3 extra; after `Clear()` it still remains, which says a node, after being inserted, is unreachable.
  The same shape on the JDK, 400 rounds, 0 times. The count and the operations are self-consistent (inserted - removed == size), so it is not
  the count counted extra. Reproduction needs 4 copies in parallel, the case begins with `DISABLED_`, and the suite does not run it.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4018** cases (+2).

## 2026-11-12 (continued): B287 — a bucket that was stepped over while growing

- **The phenomenon**: after concurrent putting and taking, `GetSize()` is 1~3 more than what can actually be asked, and after `Clear()` it still remains.
  At first it was thought the count was counted extra; counting the nodes in the table once along the way inside `GetSize()` (nodes=21, count=22)
  characterized it as "the table really has fewer nodes".
- **The root cause**: when `Transfer` handles a bucket it reads f first and then takes the lock, and after taking the lock it has to read once more; when the reread finds
  the head of the bucket has already changed, it wrote `advance = true; continue;` — the outer `while (advance)` then
  executes `--i` once more, and steps over **the bucket that has not been moved yet**. At the commit the old table still keeps it,
  it is released with the old table, and the whole bucket disappears. Java's `transfer()` at the same place is only `if (tabAt(tab,i)==f)`,
  and on failure it does nothing (i does not move, and the next round rereads).
- **The evidence**: scanning the old table before the commit and counting the buckets that are "not empty and not fwd" → `B287LEFTOVER bins=1`,
  corresponding one to one with the difference of nodes/count.
- **The fix**: one place — `advance = true;` was removed, and `continue;` was kept.
- **What was ruled out**: the counter cells (changed to use only baseCount and it still reproduces), the `lastRun` tail shared
  (removed and it still reproduces), the Put chain-tail append hung wrong (the chain length is always +1), Transfer overwriting a slot the new table already has
  (the slot is always empty), and the reference count going to zero early (ASan zero reports). It reproduces only when a growth happens
  (first holding the table up to 2048 and then Clear, and the same shape no longer appears).
- **The criterion**: `testConcurrentHashMap` 53 → 54 cases
  (`WhatItCountsIsWhatItCanStillBeAskedFor`). Before the change, 4 copies × 60 rounds, 15/18/12/15 rounds fail,
  and after the change, 4 copies × 60 rounds, 0 rounds; the ASan tree is 54/54, and that case, 2 copies × 20 rounds, zero failures and zero reports.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4019** cases (+1).

## 2026-11-12 (continued): CThreadPoolExecutor — 65 questions and answers lined up, one by one

- **The reference oracle**: the `java.util.concurrent.ThreadPoolExecutor.java` of Android 80 ojluni
  had its package name changed (`and17.java.util.concurrent`) and `import java.util.concurrent.*` added;
  the only one that had to be copied over together is `RejectedExecutionHandler` (its method signature writes
  `java.util.concurrent.ThreadPoolExecutor`, and without changing the package it does not compile). The two files passed javac in one go.
- **Only the half that a single thread can pin down was asked**: the construction parameters refused, the self-description of one just built, the
  refusal and the acceptance of the three setters, the interlock of allowCoreThreadTimeOut and keepAlive, an empty task of execute/submit,
  the refusal after shutdown, the return value of prestart, and the second execute on a SynchronousQueue.
  **Not asked** are the values of poolSize / activeCount / largestPoolSize / taskCount after a task has been run
  — those go with the scheduling, and Java itself only says "you may look, and do not take it as a decision".
- **The result: 65 lines the same, one by one, and no defect was caught.** This class, in that round of 2026-10-23 (see that record earlier in this file), had already been compared and had 4 deviations fixed, and this round filled the face of "what a single thread can pin down" into a complete table, and confirmed it once more. Two facts that came out of the questions and are worth recording:
  `setCorePoolSize(9)` on a pool with `maximumPoolSize=4` **answers 9** (Android's
  Android-changed: more than the upper bound is allowed), and `prestartCoreThread()` on a pool with core=0 answers false.
- **One difference of name (not of behavior)**: Java throws `RejectedExecutionException`, and this tree answers
  `E_ILLEGAL_STATE_EXCEPTION`; the case counts the two names as one kind and says so.
- **9 mutation groups**: 8 groups turned red (one group each of the three checks of the construction, a negative of SetCorePoolSize,
  the two conditions of SetMaximumPoolSize, a negative of SetKeepAliveTime, and the interlock of AllowCoreThreadTimeOut and
  keepAlive). The 9th group (`nThreads<=0` of `Executors::NewFixedThreadPool`)
  **does not belong to the face of the case**, and is not applicable. After the line "when allowCoreThreadTimeOut is on, set the time to 0" was added,
  that group of `SetKeepAliveTime` turned from green to red.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4020** cases (+1).

## 2026-11-13: CExecutors — a pool the factory builds lined up with a pool built by hand

- **The reference oracle**: the same and17 (the `Executors.java` of Android 80 with the package name changed +
  `import java.util.concurrent.*` added, and then one line deleted that is used only in a comment,
  `sun.security.util.SecurityConstants`).
- **The three branches asked**: `newFixedThreadPool` (0/-1/-5 refused; the core/max/
  ka(ms)/ka(sec)/queue remainder/acto/poolSize/taskCount of what 1/2/7 build), `newCachedThreadPool`
  (core=0, max=2147483647, ka=60 seconds, **queue remainder 0** (SynchronousQueue)),
  `newSingleThreadExecutor`; plus a hand-built `(2,2,0,LinkedBlockingQueue)` as
  the comparison of "factory vs built by hand". 53 lines in all.
- **The result: 53 lines the same, one by one, and no defect was caught.** The four numbers of the three factory branches agree item by item with the hand-built branch —
  this is the one place where "the boundaries of the two sides lined up" was pinned.
- **One structural difference (not of behavior)**: what Java's `newSingleThreadExecutor` returns is the wrapper
  `DelegatedExecutorService`, and core/max **cannot be asked at all** (a forced cast also ClassCastException);
  what this tree hands back is the pool itself. So this branch asks only the ExecutorService face in the table, and another case
  `TheSingleThreadPoolSaysWhatItIsMadeOf` records this face that this tree gives extra (1/1/0/unbounded).
- **7 mutation groups, 6 turned red**: the max of fixed one more, single using (2,2), the core of cached changed to 2,
  the time of cached changed to 30, the queue of cached replaced with LinkedBlockingQueue, and NewPool using milliseconds rather than seconds.
  The remaining group (removing `nThreads <= 0` of `NewFixedThreadPool`) is **an equivalent mutation**:
  the constructor of `CThreadPoolExecutor` underneath still checks once (`maximumPoolSize <= 0` / `corePoolSize < 0`),
  and `NewFixedThreadPool(0)` walking there is refused just the same — this kind of "there is still one layer underneath",
  the same family as those two places of batches forty-eight and forty-nine.
- **Regression**: the release full suite is 248 binaries / 247 passed / 0 failed / 8 skipped / **4022** cases (+2).

**2026-11-13 (B290: a null key of `IdentityHashMap` takes "an empty slot" as "found", fixed)**:

- The object of the walk-through: `libcore/src/como/util/IdentityHashMap.cpp` (709 lines, `COM_PUBLIC`,
  and previously **there was no test directory at all**).
- The defect: `PlaceOf` judges a hit with `mTable[at] == key`, and an empty slot is `nullptr`, so
  `PlaceOf(nullptr)`, when slot 0 is empty, answers "found" at once: `Put(nullptr, v)` writes the value into
  slot 1, does not write the key, and does not add `mCount`. `size()` answers 0, `get(null)` can answer v,
  and there is not one pair in `entrySet`; when slot 0 is already occupied by someone else, it answers "none" again.
- The reference value: Java's `IdentityHashMap` allows a null key (the `NULL_KEY` sentinel +
  `maskNull`/`unmaskNull`), and `put(null,v)` is one pair, and `size()` is 1.
- The change: following the writing of `HashSet::GetPRESENT`, a process-level sentinel was added (a real `Object`, because
  `Array<IInterface*>::Set` adds a reference to the element), and `KeyAsStored`/`KeyAsAnswered`
  are in charge of going in and coming out; `PlaceOf`/`Put`/`Remove` use the key that was stored, `KeyAt` restores it to null when answering,
  and the walk and `GetHashCode`/`Equals` were changed to ask the original slot; `AnEntryIterator::Remove`,
  which originally "takes a null key as the slot being empty", was changed together.
- The criterion: a new `test/libcore/como/util/identityhashmap`, 6 cases. **Before the change**: that one case of a null key
  fails at 5 places (size 0, the pair cannot be got, and after remove containsKey is still true); the other 5 cases
  are green both before and after the change, and what they hold is the existing semantic, not the criterion of this defect. **After the change** 6/6.
- Two pitfalls I stepped on myself: ① an identity table must be looked up with **the same object**, and the first version looked up with a newly boxed
  integer and all answered "none"; ② the lifetime of the key has to live until the query ends, and it cannot be looked up with a new object after `key = nullptr`.
- Regression: the release full suite is 251 binaries / 250 passed / 0 failed / 8 skipped / **4049** cases
  (+6, which is that one newly added binary).

**2026-11-13 (B292: the Java difference of the CharsetEncoder/CharsetDecoder state machine, checked clean, only a criterion added)**:

- The method: the Java probe `/home/xilong/hd8t/tmp/jprobe/ChsTable.java` (a 36-line table) asks
  `UTF-8`/`US-ASCII`/`UTF-16LE`/`UTF-16` one by one "the result kind of one step of encode/decode,
  `length`, the position on both sides, and the output", and then prints on the C++ side by the same table (a temporary probe, deleted as soon as it has run) and compares line by line.
- **Three kinds of difference, and the Android source was checked one by one, and not one of them is a migration error**:
  1. `averageBytesPerChar`: UTF-8 is 2.0 in this tree, and 1.1 on the desktop JDK. Android's
     `NativeConverter_getAveBytesPerChar` is exactly `(maxCharSize + minCharSize) / 2`
     (`libcore/luni/src/main/native/libcore_icu_NativeConverter.cpp`), and this tree is the
     same as Android. US-ASCII 1.0 and UTF-16LE 2.0 agree on both sides.
  2. The input position on an error / a short tail: this tree also counts the bad bytes that have already been read (`ff` answers inPos 1,
     and `e4b8` short of a tail answers 2), and the desktop JDK stops before the first bad byte (answering 0). Android's
     `NativeConverter_decode` uses the same incremental write-back (`*sourceOffset = mySource -
     uSource - *sourceOffset`), and this tree is the same as Android.
  3. One step of decoding "reads more than it delivers": the scratch area this tree gives ICU is `2 * room` UTF-16
     units, while `Char` is a **code point** (one supplementary-plane character = two units, and one Char), so
     under a small output buffer the whole input is read first, and the remaining characters are left to be delivered at the next step. The
     char of the desktop JDK is a UTF-16 unit, and the position stops at the byte it did not convert.
- **One change was tried and rolled back (evidence of the process)**: the scratch area was changed from `2 * room` to `room` (following
  Android's number of rooms), and the three position readings agreed with the desktop JDK at once; but the existing case
  `ACodePointAboveThePlaneComesOutWholeThroughSmallBuffers` went red at once
  (`1d11e1d11e1d11e` became an empty string) — a buffer of 1 Char cannot hold two UTF-16 units,
  and a supplementary-plane character would OVERFLOW forever. **`2 * room` is the necessary result of the design "Char is a code point",
  and it is not a place that can be changed away by "aligning with the JDK"**, it was rolled back in full, and the rerun is 43/43 all green.
- The criterion: `testCharsetCoder` 43 → **46 cases**, and the three lines each pin one deliberate difference (Android's
  average, the position semantic of reading first and delivering later, and the position after a bad byte), and the comment writes, one by one, the Android source
  location and the answer of the desktop JDK.
- Regression: the release full suite is 251 binaries / 250 passed / 0 failed / 8 skipped / **4052** cases.

**2026-11-13 (B294: the contract and the concurrency of the weak-reference lifetime, checked clean, only a criterion added)**:

- Why it was picked: `IWeakReference` is an object-lifetime mechanism particular to COMO (Java is guaranteed by the GC),
  and previously not one of the 38 cases of `test/bug_hunting/util` involved it; `Object::GetWeakReference`
  and `IWeakReference::Resolve` are one path shared by the whole tree, and if it goes wrong it is a UAF.
- The implementation was read first: `AttemptIncStrong` promotes the strong reference with CAS, and the branch `curCount <= 0` does not let
  an object that has already gone to zero come back to life (`INITIAL_STRONG_VALUE` is a branch of its own), and `DecWeak`, under
  `OBJECT_LIFETIME_WEAK`, destroys the object at the last weak reference — the same shape as Android libutils.
- 5 criteria (`testBugHuntUtil` 38 → **43** cases):
  1. the reference that was resolved is itself one strong reference: after the original one is let go, the object can still be called;
     after the resolved reference is let go, `Resolve` is always null (asked twice in a row).
  2. when the object has already disappeared, asking 100 times in a row is all null.
  3. 50 rounds × 4 threads: while `Resolve` is repeated, the main thread lets go of the last strong reference; the object that was resolved
     must be callable, and at the end `Resolve` must be null — this one is a UAF hunter.
  4. `OBJECT_LIFETIME_WEAK`: after the last strong reference it can still be brought back to life from the weak reference; it is destroyed only when the last
     weak reference is let go.
  5. asking an interface an object does not have: the reference that was promoted is given back to the object in the original number (neither kept nor taken away),
     and afterwards asking an interface it does have can still be resolved; that `Release()` inside `Resolve` is this place.
- The result: release 5/5, and the aubsan tree 5/5 with zero reports; **no defect was found**.
- Regression: the release full suite is 251 binaries / 250 passed / 0 failed / 8 skipped / **4057** cases.

**2026-11-13 (B296: an empty locale makes `NumberFormatFactory` segmentation-fault, fixed; the failure codes of 8 places of the same family were caught together)**:

- How it was found: libcore was given one full scan of `-Wunused-but-set-variable` (405 .cpp, 42 warnings),
  of which one kind is "an ECode is received into a variable and nobody reads it". After looking at them one by one, `NumberFormat::GetInstance` is the one that can crash.
- The defect: `LocaleData::Get` answers `E_NULL_POINTER_EXCEPTION` for an empty locale and does not write `data`, and the answer of that line
  `ECode ecLD = LocaleData::Get(...)` is dropped, and the next sentence `data->GetNumberPattern(...)` dereferences a null pointer.
  The public factory `NumberFormatFactory::GetNumberInstance(nullptr, fmt)`, one sentence, is rc=139 (the log has only
  `LocaleData: locale == null`); Java answers NullPointerException.
- The before-the-change comparison: a temporary case calls only this one sentence, **rc=139**; after the change it answers `E_NULL_POINTER_EXCEPTION`.
- The same-family patrol: 8 places of `LocaleData::Get` in the whole tree, and the failure code is dropped at all of them; of them, the void initialization path of `DecimalFormatSymbols` /
  `DateFormatSymbols` / `Calendar`, on meeting an error, also reads empty data. The 8 places were changed together: the ECode path
  is `FAIL_RETURN`, and the void path, on meeting an error, keeps the default and returns.
- The criterion: `testNumberFormat` 5 → 6 cases (the three factories of number/percent/currency each asked an empty locale once);
  the 9 binaries affected (DecimalFormat/SimpleDateFormat/Calendar/Currency/Formatter/MessageFormat and so on)
  all keep the original case count and pass.
- Two conjectures that were voted down (both checked against the Android source, and they are not defects): `cutoverGap` of `GregorianCalendar` and
  `d4` of `BaseCalendar` are both "assigned and not used" — in Android's `GregorianCalendar.java`, `cutoverGap`
  is likewise assigned only twice and never read; the `normalizedKey` that was dropped inside `LocaleObjectCache::Get` is also compensated at two places
  (the `BaseLocale` constructor normalizes by itself, and `Key::Equals` is case-insensitive), and the public face has no observable difference.
- Regression: the release full suite is 251 binaries / 250 passed / 0 failed / 8 skipped / **4058** cases.

**2026-11-13 (B297: two places of the Currency and the Locale cache checked clean, only a criterion added)**:

- Currency: the Java reference values `/home/xilong/hd8t/tmp/jprobe/Cur1.java` (the fraction digits and the symbol of 9 codes and 7 locales).
  The structural semantic is the same, line by line: an illegal code (`usd`/`US`/`USDD`/an empty string) answers "none", the fraction digits of `XXX` are -1,
  the same code got twice gets the same object, only the country decides the currency (the language/variant does not affect it), and a
  locale with no country, or with a country and no currency, answers "none", and the `USD` symbol of `en_US`/`de_DE`/`ja_JP` is all `$`.
  **The only difference is `CLF`** (the Chilean Unidad de Fomento, and Java 17 answers 4 digits): the ICU 60 data table of this tree does not have
  this currency — it is a **data-version** difference, not a semantic difference, and it is not fixed. The criterion: `testCurrency` 5 → **6 cases**
  (KWD/BHD 3 digits, EUR 2 digits, and previously only USD/JPY/XXX had been asked).
- The Locale cache: `LocaleObjectCache::Get` computes the result of `NormalizeKey` and then drops it, and both the creation and the cache use the original key
  — different line by line from Android's `key = normalizeKey(key)`, but **there is no observable difference**, because
  the `BaseLocale` constructor does the lower/title/upper normalization itself, and `Key::Equals` is again case-insensitive (the hash is also computed in lower case).
  Recorded and not changed: if someone in the future changes `Key::Equals` to be case-sensitive (the way the JDK is), this place would become a defect.
- **A correction of the B294 record**: `test/bug_hunting/lifecycle` already had 10 cases originally (walking the internal face of `RefBase::CreateWeak` /
  `AttemptIncStrong`), and those 5 of B294 walk the **public face** of `IWeakReference`, and they added
  the coming-back-to-life of `OBJECT_LIFETIME_WEAK` and "when an interface that does not exist is asked, the reference is given back in the original number", which is an increment and not the first coverage.
- Regression: the release full suite is 251 binaries / 250 passed / 0 failed / 8 skipped / **4059** cases.

**2026-11-13 (B298: fourteen groups of boundary differences of RandomAccessFile, checked clean, and one criterion added)**:

- The reference values `/home/xilong/hd8t/tmp/jprobe/Raf1.java`: writing past the end (a hole padded with zero), reading out of bounds, `setLength`
  truncating/lengthening/negative, `skipBytes(-1)`/too long, `readFully` a short tail and reaching the end, `write(int)`, writing in read-only mode,
  opening a directory, `seek(-1)`, and reading after closing. **Fourteen lines the same as Java, one by one**, of which two are easy to miss:
  when `setLength` truncates, **the pointer is clamped to the new length** (Java's `RandomAccessFile.setLength` seeks back),
  and when `readFully` cannot read enough, **the part already read stays in the buffer, and the pointer stops at the new end**.
- Four places of **a contractual difference** (`IRandomAccessFile.cdl` writes it plainly, and it is not a defect): `skipBytes(-1)` answers
  `E_ILLEGAL_ARGUMENT_EXCEPTION` while Java answers 0; a read-only write answers `E_ILLEGAL_STATE_EXCEPTION` while Java answers
  IOException; `Seek(-1)`/`SetLength(-1)` answer `E_ILLEGAL_ARGUMENT_EXCEPTION` while Java answers IOException;
  opening a directory answers `E_IO_EXCEPTION` while Java answers FileNotFoundException (the cdl only promises "what cannot be opened is IO").
- The criterion: `testRandomAccessFile` 13 → **14 cases** (writing out of bounds padded with zero was not there before: an empty file seeks to 4 and writes one byte,
  the length is 5, and the first four bytes are 0; and writing three bytes from position 1, the length is 4, and position 0 is 0).
- Regression: the release full suite is 251 binaries / 250 passed / 0 failed / 8 skipped / **4060** cases.

**2026-11-13 (B299: a long concurrency soak run, three seeds × 4 minutes)**:

- The tool: `comoConcurrentSoak` of `test/libcore/como/util/concurrent/soak` (already in the tree, and not newly built).
  Three seeds `20261099` / `424242` / `555001`, each `--duration 240s`; of them the first ran full and left a complete summary.
- The reading (seed 20261099, 240 s): 208 rounds, 207732 enqueues (lost 0), 203001 additions (lost 0),
  102720 hand-overs (lost 0), `lost from maps` 0, `calls refused` 0, `walks disturbed` 0,
  `threads left running` 0, and the closing words `nothing was lost`; RSS 17.6 → 20.2 MB and then it holds flat,
  the alloc/free of the heap grow in step, and the thread count is 2 → 2. The progress readings of the other two seeds at 73 s are the same shape (every lost is 0,
  and the RSS is stable at the 19.5 MB level).
- **What was not done**: `stressTest` is not built in this tree (it needs `COMO_WITH_STRESS_TEST=enable` and cmake again).
  Reconfiguring would pull the ZeroMQ switch along with it, and the risk is greater than the gain of this round, so it is left for a special long-run batch (paired with `runStressTest.sh`).
  This does not count as a substitute for long-run coverage: the soak presses only the concurrent containers, and the stress test also presses RPC/reflection/component creation.
- Regression: no code change (this batch only ran and recorded).

**2026-11-13 (B300: the hash and the equality of FieldPosition, checked clean, and a group of absolute-value criteria added)**:

- The reference values `/home/xilong/hd8t/tmp/jprobe/Fp1.java`: four groups of hashes, the default, a small subscript, **a large subscript**, and a negative subscript,
  equal and not equal, and the `getField()` and the hash of "a FieldPosition constructed by an attribute".
- The same, line by line: `hash = field << 24 | begin << 16 | end` and **wrapping around by 32 bits** (field 0 / begin
  100000 / end 5 answers -2036334587, and this tree and Java do not differ by one character); a negative subscript answers -2; constructed by an attribute it answers
  `getField() == -1`, and the hash is -16777216; `equals` compares by field+begin+end (when the attribute is the same object they are
  equal, and when they are two different objects they are not equal — this tree also compares the attribute by identity, the same as Java).
- **One difference of text format (recorded, not changed)**: `toString` of this tree writes
  `CFieldPosition[mField=0,mAttribute=null,mBeginIndex=0,mEndIndex=0]`, and Java writes
  `java.text.FieldPosition[field=0,attribute=null,beginIndex=0,endIndex=0]` — both the class name and the member names
  are different, the same family as the `toString` of Calendar/StackTraceElement, a local format deliberately kept.
- The criterion: `testFieldPosition` 13 → **14 cases** (previously it only compared "the same value the same hash, a different value a different hash", and now the four
  absolute values are written dead, especially that group of the large subscript — `begin << 16` going past the top of int in C++ is undefined behavior, and this line
  pins it exactly).
- Regression: the release full suite is 251 binaries / 250 passed / 0 failed / 8 skipped / **4061** cases.

**2026-11-13 (B301: forty-two groups of conversions and refusals of Formatter, checked clean, and one absolute-value table added)**:

- The reference values `/home/xilong/hd8t/tmp/jprobe/Fmt1.java` (`String.format(Locale.US, …)`): 39 groups of conversions
  (width, precision, the six flags `-`/`0`/`+`/space/`(`/`,`/`#`, `d x X o e E f g a s S b c % n`,
  the parameter subscripts `%2$s %1$s`, `%s`/`%b` of `null`, and the two ends of int) plus three kinds of refusal.
- **42 lines the same, character by character** (including the few lines that go off most easily: `0x1.8p0` of `%a`, `1.23e+03` of `%.3g`,
  `-003.142` of `%08.3f`, `(42)` of `%(d`, and `1.00000e-05` of `%g`).
- The names of the three kinds of refusal correspond one to one: this tree's `E_ILLEGAL_FORMAT_CONVERSION_EXCEPTION`,
  `E_MISSING_FORMAT_ARGUMENT_EXCEPTION`, and `E_UNKNOWN_FORMAT_CONVERSION_EXCEPTION` are Java's
  `IllegalFormatConversionException` / `MissingFormatArgumentException` /
  `UnknownFormatConversionException`.
- The criterion: `testFormatter` 22 → **24 cases** (one 39-line absolute-value table + the codes of the three refusals). The data-related part
  (localized digits, month names) is still held by the existing cases above, and this table asks the shape only with `Locale.US`.
- Regression: the release full suite is 251 binaries / 250 passed / 0 failed / 8 skipped / **4063** cases.

**2026-11-13 (B302: the per-thread isolation and the initial value of ThreadLocal, two criteria added + a mutation check)**:

- The opening that was found: the 5 cases of `test/libcore/como/core/threadlocal` are all single-threaded (set/get/remove/two
  locals/metadata), while "one copy per thread" is the whole meaning of this class — a global slot could also make the 5 cases all green.
- The criteria 5 → **7 cases**:
  1. four threads each put a number, and after the barrier lets them through each reads it back, and it must be the one it put itself; what the main thread (which put nothing) reads is still empty.
  2. a slot with `InitialValue`: two threads each ask twice, each thread gets the same object both times, the value is 7 both times,
     and **`InitialValue` is called only twice in all** (not four times).
- The mutation check (the criterion really can catch it): `Get`/`Set` were temporarily changed to a process-level single slot (`static AutoPtr<IInterface>`),
  and the two criteria went red at once (the threads read 101/101/101 respectively, while what they each put is 100/101/102/103);
  after restoring, 7/7.
- **One writing that will be stepped on (written down)**: a subclass of `Thread` must, before `Start()`, **explicitly call
  `Constructor()`** (the default construction of a `Thread()` subclass does not walk the coclass's `Constructor`, `mGroup` is empty,
  and `mGroup->Add(this)` inside `Start()` takes a null pointer — what shows is a hang or a segmentation fault, which looks like a problem of ThreadLocal).
  The existing `core/threadgroup` test is, after `new WaitingThread()`, first
  `thread->Constructor(child, name, ...)` and then `Start()`. A subclass of `ThreadLocal` likewise has to call
  `Constructor()` explicitly (it is in charge of `mThreadLocalHashCode`).
- Regression: the release full suite is 251 binaries / 250 passed / 0 failed / 8 skipped / **4065** cases.

**2026-11-13 (B303–B307: a walk-through of the Japanese imperial calendar as a whole — this class could not be constructed even once before this)**:

- The starting point: `CJapaneseImperialCalendar` has 2395 lines of implementation and has `IJapaneseImperialCalendar.cdl`, but **has no test directory**,
  and the only case in `test/libcore/como/util/calendar` that mentions it is "not being able to build it also counts as passing" (`if (SUCCEEDED(ec)) ... else EXPECT_EQ(nullptr, ...)`).
  Starting from "first ask whether it can be built at all", five places were hit along the way, and the first four are **strung on one chain**:
  the resource cannot be read → the era name cannot be parsed → the static initialization crashes → this class is dead forever.
- **B303 (`libcore/src/como/core/ClassLoader.cpp`)**: `GetSystemResourceAsStream` is a stub of `return nullptr;`,
  and it is the **only** entry of the whole tree to `calendars.properties` (`CalendarSystem::GetCalendarProperties` → `LocalGregorianCalendar`
  → `CalendarSystem::ForName("japanese")`). The consequence: `GetJapaneseImperialInstance` always answers `0x80000008`,
  and of those 2395 lines **not one line has ever been executed**. The fix: following the existing convention of `TimeZoneDataFiles`, look in three places —
  `$COMO_ROOT/libcore/resources/`, `$DATA_PATH/`, and the process's current directory, and once found, hand it back with `CFileInputStream`.
  The before-the-change comparison: `ForName(japanese)` answers NOERROR and system is empty, and `GetJapaneseImperialInstance` answers `0x80000008`;
  after the change, both system and calendar can be got.
- **B304 (`libcore/src/como/util/calendar/LocalGregorianCalendar.cpp:64`)**: `items.Trim();` —
  `String::Trim()` **returns a new string**, and it is not changed in place, so this sentence equals doing nothing. Between each era name in the resource is `;  \` (two spaces after the semicolon and then a continuation-line
  backslash), and Java uses `nextToken().trim()` to take away the whitespace the continuation line brought, and this side did not take it away, so the key that was cut out is `"  name"`,
  hitting `Unknown key word:   name`, and the parsing of the whole era-name table fails. The change: `items = items.Trim();`.
  This is the only place in the whole tree that discards the return value of `Trim()` (the rest, `x = x.Trim()`, are all right).
- **B305 (`libcore/inc/como/util/JapaneseImperialCalendar.h` + `.cpp`)**: the three tables were written as
  `static constexpr Integer MIN_VALUES[] = Ellipsis`, while `StaticInitialize` writes into them with
  `*const_cast<Integer*>(&LEAST_MAX_VALUES[ERA]) = ...` — a constant lands in `.rodata`, and **writing it is a SIGSEGV**
  (`StaticInitialize ← Constructor ← GetJapaneseImperialInstance`, and the `gdb` stack is just three lines).
  Following Java (`static int[]` + a static initialization block) it was changed to `static Integer X[];` and given an initial value in `.cpp`, and `const_cast` was removed together.
- **B306 (`StaticInitialize` of the same file)**: in the section that computes "the smallest maximum year", `Integer year;` was written once more inside the loop,
  **hiding that `year = Integer.MAX_VALUE` outside**, and at the end `LEAST_MAX_VALUES[YEAR] = year` writes the MAX_VALUE outside;
  the same loop also starts from `i = 0` (Java starts from `i = 1`, skipping the entry in the "before Meiji" cell that has no year).
  The symptom is that both `getMaximum(YEAR)` and `getLeastMaximum(YEAR)` answer **2147483647** (Java answers 292276976 and 14).
  The change: the inner one was renamed `transitionYear`, and the loop starts from 1.
- **B307 (the `WEEK_OF_MONTH` branch of `GetActualMaximum` of the same file)**: the condition was written backwards —
  Java is `if (!(date.getEra() == jd.getEra() && date.getYear() == jd.getYear()))` before it computes "that formula of 3/4/5",
  and this side was written as `if (same)`, so **an ordinary date walks `getWeekNumber`, and a date of the last year walks that formula instead**.
  The symptom: `getActualMaximum(WEEK_OF_MONTH)` of 1970-01-01 answers 4 (Java answers 5).
- The criterion: a new `test/libcore/como/util/japanesecalendar` (8 cases): whether it can be built, every field of 1970-01-01,
  one millisecond before and after the boundary day of the four era names, the upper and lower bounds of the year (14 / about 292 million), the weeks of a month (including a boundary month), adding one year and adding one month across an era name,
  the refusal of an out-of-bounds field in strict mode, and a field going back to "computed from the moment" after `clear`.
- **The before-the-change comparison**: the two pieces of logic of B306/B307 were rolled back and rebuilt, and exactly the two cases `TheBoundsOfTheYearAreWorkedOutOfTheEras` and
  `TheWeeksOfAMonthAreCountedAsAndroidCountsThem` went red, and the rest stayed green; after the restore, 8/8.
  B303–B305 are at the level of "it cannot be built", and after the rollback the first case is red (or a segmentation fault directly).
- **The source of the reference values (a reusable shortcut)**: `Locale.forLanguageTag("ja-JP-u-ca-japanese")` of JDK 17 on this machine can be taken directly as the reference oracle
  — as long as the date is **before 2019-05-01**, it is the same, value by value, as the era-name table of Android 8 (Android 8 has no Reiwa).
  The difference covers 15 moments × (17 fields + 6 kinds of upper and lower bounds) + 4 starting points × 17 fields × the add/roll of 6 increments,
  3423 lines in all; after the fix, only the data difference "because COMO has no Reiwa" remains (the ERA upper bound 4 vs 5, `max(YEAR)` differing by 30 years,
  the `amax(YEAR)` of Heisei, and the year 2019, which is a boundary year on the JDK side). The second round of 217 lines (the non-lenient check, `getWeekYear`,
  `clear`/`isSet`) is **the same, line by line**.
- **One version difference written down (not a defect)**: `getActualMaximum(WEEK_OF_MONTH)`, on the days of an era-name boundary, JDK 17 answers 4,
  and the formula of Android 8 answers 5 — this branch was rewritten after JDK 9. COMO is the same, character by character, as the formula of Android 8, so the criterion is written as 5,
  and the source is written in the case comment.
- Regression: the release full suite is 252 binaries / 251 passed / 0 failed / 8 skipped / **4073** cases.

**2026-11-13 (B308: the four-state state machine of Timer / TimerTask and one dangling pointer, five criteria added)**:

- The starting point: the 9 cases of `test/libcore/como/util/timer` are all green, but not one of them is a Java reference table; while the three booleans of `TimerTask`
  (`mCancelled` / `mDone` / `mOwner`) pressed Java's four states (VIRGIN / SCHEDULED / EXECUTED / CANCELLED)
  into an approximation, and `Timer::Cancel()` also reaches out and changes the state of a task directly.
- The reference oracle: `java.util.Timer` of JDK 17 on this machine can be taken directly as the reference value (the probe scripts `/home/xilong/hd8t/tmp/jic/Tm.java`,
  `Tm2.java`), and 19 answers were got. **Four deviations**:
  1. **After the timer is cancelled, the task itself can still be cancelled**: Java answers `true` (the state of the task is still SCHEDULED, and `Timer.cancel()`
     only clears the queue and does not touch the task), and this side answers `false` (`Timer::Cancel` first sets `mCancelled` of every task).
  2. **After the timer is cancelled, `purge()` answers 0**: Java's queue has already been emptied; this side's tasks are still left in `mTasks` and marked cancelled,
     answering 1. The third face of the same rule: **after a one-shot task has run, `purge()` also answers 0** (Java moves it out of the queue before it runs),
     and this side answers 1.
  3. **What `scheduledExecutionTime()` answers for a repeating task is "the moment it ran last time"**, not "the next time":
     Java's formula is `nextExecutionTime - period` (fixed-rate stores a negative period, equivalent to subtracting the absolute period).
     Measured, after a task of `period=400` has run once, what Java answers is the moment of that run, and what this side answers is the next time (a whole period apart);
     even that odd answer of "before it has run even once" (`the first moment - the period`, landing in the past) was lined up together.
  4. **The lifetime**: `TimerTask::Cancel()` goes to lock `owner->mMutex`, and after `Timer` is destroyed nobody clears this pointer —
     `delete timer; task.Cancel();` on the release tree **hangs dead directly** (`rc=124`: locking a mutex that has already been released),
     and on a tree with ASan it is a heap-use-after-free.
- The change: the state was moved back to `TimerTask` (a `std::mutex` of its own + `Integer mState` + a signed period + `mRunning`),
  and `Timer` manages only the queue and the waking; `Cancel()` only clears the queue, and `purge()` only counts those in the queue that are still marked cancelled; a one-shot task leaves the queue as soon as it has run;
  a task that is running **stays in the queue and is marked `mRunning`** (so the caller is not tricked into releasing it while it is running),
  and `purge()` skips one that is running; after it has run, nothing is put back — the root of the dangling pointer is gone.
- The criteria 9 → **14 cases**: `ACancelledTimerLeavesWhatItsTasksHoldAlone`, `WhatRanOnceIsOutOfTheTimerAlready`,
  `TheTimeOfARepeatingTaskIsTheOneItRanLast`, `ATaskIsNotPutInAgainOnceItWasCancelledOrRan`,
  `ATaskOutlivesTheTimerItStoodIn`.
- **The before-the-change comparison** (the three files swapped back to HEAD and rebuilt): the first three cases red (purge answers 1 rather than 0, cancel answers false rather than true,
  and the moment of a repeating task differs by one period), and `ATaskOutlivesTheTimerItStoodIn` **hangs dead (rc=124)**;
  `ATaskIsNotPutInAgainOnceItWasCancelledOrRan` is green both before and after the change (what it holds is the existing semantic, not the criterion of one of these four).
- **One existing assertion was changed (disclosed)**: the end of `WhatIsCancelledBeforeItRunsNeverRuns`, migrated from harmony, in `test/libcore/como/util/collections/main.cpp`
  writes "What a cancelled timer was holding is cancelled with it",
  and what it asserts is exactly deviations 1 and 2, and it has been changed by Java to "the timer does not cancel its tasks / after cancelling there is nothing for purge to take".
- **Pressed concurrently once more** (`/home/xilong/hd8t/tmp/jic/tmconc2.cpp`, 4 threads × 50 tasks × 60 rounds, scheduling/cancelling/purge crossing):
  all three times ran to the end within the 90-second upper bound, exit code 0, with no hang and no crash. **The first version of the rewrite overturned here**: at runtime the task was taken
  out of the queue and put back after it had run, leaving a window of putting a dangling pointer back for "release immediately after cancel"; after it was changed to "stay in the queue while running +
  `mRunning`", it disappeared.
- **One contract that must be written down (and it is written in the code too)**: Java keeps a task alive by the GC, and here it depends on the caller. So when "the task is still in the timer,
  or is being run by it" it cannot be released; `Purge()` skips a task that is running, so that one time it may answer 0, and if needed it is asked once more;
  the most trouble-free way is to `Cancel()` the timer first (or let it be destroyed, and the destructor cancels and joins), and after that nothing is running.
- Regression: the release full suite is 252 binaries / 251 passed / 0 failed / 8 skipped / **4078** cases.

**2026-11-13 (B309: two empty shells of the system-properties table, Clone and ToString)**:

- `Clone` and `::ToString` of `PropertiesWithNonOverrideableDefaults` in `libcore/src/como/core/System.cpp`
  were originally function bodies with only one sentence `return NOERROR;` — answering "it was done" while **not one byte is written**,
  and what the caller gets is an `*obj` / `str` that was never assigned a value (B124 recorded these two places, and it was not changed then because "ToString has to have a rendering first").
- Now both of these premises exist: `Properties::CloneImpl(IProperties*)` has long been there (copying the pairs and the defaults chain),
  and `Hashtable::ToString` has long been there too (Java's kind of `{name=value, name=value}`, and an empty table answers `{}`) —
  what was missing was only connecting the two overrides. This round connected them:
  - `Clone`: build an object of the same kind, construct it with the same defaults chain, `CloneImpl` copies the pairs, and at the end, by custom,
    `*obj = copy->Probe(iid)` (the table has several faces, and the pointers differ; converting directly to `IInterface*` reports an ambiguous base);
  - `ToString`: forwarded to `Hashtable::ToString`.
- The Java reference values (`/home/xilong/hd8t/tmp/jic/Props.java`): what `System.getProperties().clone()` hands over is
  another object, the mapping is the same, it can be got from the defaults chain, and **writing on the copy does not affect the original table**; `toString()` is
  a `name=value` list wrapped in two braces, and an empty table answers `{}`. These four lines are exactly what the two implementations above have to satisfy.
- **Stated as it is: this place has no criterion.** On `ISystem` there are only `GetCurrentTimeMillis` and `GetNanoTime`,
  and **there is no `getProperties()`** (Java has it), and `sProps` is not handed out from any interface either — that is to say, these two overrides
  are not reachable at all today, and they can be guaranteed only by the correctness of the code. To give it a criterion, the premise is to add `ISystem::GetProperties` first
  (that is adding a CDL method, which needs the metadata regenerated and the whole tree rebuilt, left to be done together with that batch of "API completeness").
- Regression: the release full suite is 252 binaries / 251 passed / 0 failed / 8 skipped / 4078 cases (the change at this place is unreachable,
  and the number is unchanged; testSystem 7/7).

**2026-11-13 (a supplement to B309: these two empty shells now have a criterion — a reachable entry was added along the way)**:

- the previous paragraph wrote "there is no criterion, because `ISystem` has no `getProperties()`". This round added the entry:
  `System::GetProperties()` (a C++ static function, on `class COM_PUBLIC System`, not touching CDL and not touching the metadata)
  hands out `sProps` itself — the same as Java's `System.getProperties()`, it is **a live table**, not a copy.
  Along the way, one sentence `if (nullptr == sProps) StaticInitialize();` covers the situation "the host did not run the runtime initialization",
  agreeing with the writing of the two existing `GetProperty`.
- The criterion (`test/libcore/como/core/system`, 7 → **8 cases**) `TheSettingsOfTheSystemAreHandedOutAsATableOneCanCopy`:
  1. the table can be handed out, and `como.io.tmpdir` can get a value;
  2. `CoreUtils::Clone(the table, IID_IProperties)` hands out **another** object;
  3. the copy has the same pairs, and **the defaults chain came along** (`line.separator` is got from the chain);
  4. writing into the copy does not affect the original table;
  5. `Object::ToString(the table)` is Java's kind of `name=value` list wrapped in two braces, and it contains `como.io.tmpdir=/tmp`.
- **Two separate before-the-change comparisons** (both rebuilt libcore on the same tree):
  - swapping only `Clone` back to the empty shell → line 272 `ASSERT_NE(nullptr, cloned.Get())` is red;
  - swapping only `ToString` back to the empty shell → line 294 `ASSERT_FALSE(text.IsNull())` is red.
- One **expectation that was written wrong** (written down): I took `os.name` as the reference value by Java's custom, while the system-properties table of this side
  **does not have** `os.name` (in fact there is only `{user.home=, como.io.tmpdir=/tmp}`, and the rest rely on the defaults chain that cannot be overridden),
  and the first assertion was red on the spot. The criterion was changed to ask the one that is really in the table. This also says "Java has the xxx property" is not the same as "this side has it too".
- One place of the build: `como/core/System.h` is not deployed to `bin/target/<config>/inc`, and a test that wants to use it has to add `${LIBCORE_DIR}/inc` in its own
  `CMakeLists.txt` (following the writing of the newly added japanesecalendar directory).
- Regression: the release full suite is 252 binaries / 251 passed / 0 failed / 8 skipped / **4079** cases (+1).

**2026-11-13 (B310 retracted: that use-after-free was a reference-counting error of my own probe; 68 lines of AttributedString are the same, line by line)**:

- "releasing the attribute one extra time when `AttributedString` is destroyed", recorded in the previous paragraph, **does not hold**, and it is retracted.
  The truth: the probe wrote `Array<IAttribute*> onlyA(1); onlyA[0] = A.Get();` —
  **`Array<T>::operator[]` does not AddRef, and only `Set` AddRefs**, while the array, when it is destroyed, Releases every element.
  So every specification that is run releases the attribute one extra time out of nothing, the count reaches 0 sooner or later, and the next specification AddRefing again is a UAF.
  This is the same pitfall as "that line `return ICollection::Probe(list);` inside `CollectionOf()`" recorded in the list long ago.
- How it was pinned (a reusable method): `AddRef`/`Release` of `AttributedCharacterIteratorAttribute`
  were **temporarily replaced with an implementation that prints** (those two lines are originally generated by the `COMO_INTERFACE_REFCOUNT` macro, and replacing them with a handwritten version in the .cpp is enough,
  touching only one file, and an incremental rebuild is one minute), run once, and the income and the outgo accumulated by pointer — the log directly gives
  the position of `ATTR - 0x...608 -> 0`, which is much faster than reading the code. **The closing must swap the file back and rebuild** (this round it was swapped back,
  and `git status` is clean).
- After the probe was changed to `onlyA.Set(0, A.Get())`: the 68-line difference is **the same as Java, line by line** (six shapes: empty text,
  half the text, one inside and one outside, two kinds of mark overlapping, the same mark added twice, and the same mark overwritten),
  it no longer crashes, and there is no longer a sanitizer report.
- The criterion: `test/libcore/como/text/attributedstring` 17 → **18 cases**, newly added
  `WhatJavaAnswersForTheseRunsOfMarks` — those 68 lines of Java were made into a table as they are, compared line by line.
  The 17 cases of this class before were all "asking while pointing", and not one of them compared the run structure as a whole against Java.
- The one line that still holds (recorded separately as **B311**, the interface face): `IAttributedCharacterIterator` in the CDL
  **does not declare** `: ICharacterIterator` (Java's `AttributedCharacterIterator` inherits `CharacterIterator`),
  and the implementation class `COMO_INTERFACE_IMPL_3` plainly implements both at the same time, but holding an `IAttributedCharacterIterator` cannot walk the text
  (`First`/`Next`/`SetIndex`/`GetBeginIndex` are all not on it), and it can only go around by `Probe`. Changing it would have to touch the CDL inheritance,
  regenerate the metadata, and rebuild the whole tree, left for that batch of "interface completeness".
- Regression: the release full suite is 252 binaries / 251 passed / 0 failed / 8 skipped / **4080** cases (+1).

**2026-11-13 (a supplement: the changes of three batches rechecked on the aubsan tree, and one environment guard added to the cases of the Japanese calendar)**:

- the three places changed at this stage so far (B303–B307 the Japanese calendar, B308 Timer, B309 the system-properties table) had previously been verified only on the release tree.
  This round put them on the tree with ASan+UBSan (`como.linux.x64.dbg.address-undefined`), rebuilt, and ran:
  `testTimer` 14/14, `testSystem` 8/8, `testJapaneseImperialCalendar` 8/8, **zero sanitizer reports**.
- During it, one **problem of my own way of calling** was hit, and it is worth writing down: the first time those 8 cases of the Japanese calendar were run, three cases were red
  (`HOUR_OF_DAY` answers 0, `ZONE_OFFSET` answers 0, and the era-name boundary day differs by nine hours as a whole), which looked like "the two trees behave differently".
  The truth is that **`DATA_PATH` was not set** — the zone library is at `data/misc/zoneinfo/current/tzdata`, and without it
  `TimeZone::GetTimeZone("Asia/Tokyo")` falls back to GMT, so every expectation written in Tokyo local time differs by 9 hours.
  After `DATA_PATH` was carried, 8/8. **What the criterion itself writes is an absolute moment, so it is sensitive to this environment.**
- So one guard sentence was added to those 5 cases of the Japanese calendar that depend on the time zone: first ask whether the raw offset of `Asia/Tokyo` is 32400000,
  and if it is not, `GTEST_SKIP` and write "the database of zones is not there (DATA_PATH)".
  The verification: with `DATA_PATH`, 8 passed; with `env -u DATA_PATH`, 3 passed / **5 skipped** (no longer disguised as 3 reds).
- Regression: the release full suite is at the end of this paragraph (the suite sets `DATA_PATH` itself, so it is still 8 cases all run).
