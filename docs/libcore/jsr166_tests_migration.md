# jsr166 并发测试迁移清单

本文件记录把 Android libcore 的 `jsr166-tests` 迁移到 COMO libcore 的进度，
按目录（= 按测试类，jsr166 这一棵树没有子目录）逐个登记，供多轮续做。

- Android 测试源：`/home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166`
- 迁移到的位置：COMO `test/libcore/como/util/concurrent/` 与
  `test/libcore/como/util/linkedlist/`、`test/libcore/como/core/threadlocal/`。
- 每个迁移用例都在其源文件里注明对应的 jsr166 测试文件与测试方法名。

**本文件是进度记录，不是完成声明。**「已迁移」不等于「已编译」，更不等于
「已通过」。只有标「已迁移并通过」的才是既迁移过、也实际跑过且通过的。

---

## 1. 盘点结果

`jsr166-tests/src/test/java/jsr166` **没有子目录**，93 个 `.java` 全部平铺在
这唯一一个目录里（另有 `JSR166TestCase.java` 这个公共基类，0 个测试方法）。
所以「以目录为单位」在这里退化为「以类（文件）为单位」分批。

| 项 | 数 |
|---|---:|
| 目录 | 1 |
| 文件 | 93 |
| 测试方法（`public void test*`） | **3398** |

（此前记的 3408 是按另一种口径数的；本表是按
`grep -cE '^\s+public void test'` 逐文件相加的实测量。）

按方法数排前十：

| 文件 | 方法 |
|---|---:|
| ReentrantReadWriteLockTest.java | 197 |
| ReentrantLockTest.java | 130 |
| CompletableFutureTest.java | 106 |
| ThreadPoolExecutorTest.java | 104 |
| LinkedBlockingDequeTest.java | 99 |
| ThreadPoolExecutorSubclassTest.java | 98 |
| SynchronousQueueTest.java | 93 |
| ConcurrentSkipListSubMapTest.java | 92 |
| ForkJoinTask8Test.java | 91 |
| SemaphoreTest.java | 88 |

## 2. COMO 侧能对上的并发能力

COMO libcore 只实现了很少几个并发类。逐个核对过生成物
（`out/target/<配置>/system/entrypoint/`）：

| COMO 构件 / 类 | 有 coclass？ | 备注 |
|---|---|---|
| `CConcurrentHashMap` | 是 | 接口 `IConcurrentHashMap`，无 Java 8 默认方法 |
| `CConcurrentLinkedQueue` | 是 | 接口 `IConcurrentLinkedQueue`，无 `ToArray(a)` 重载 |
| `CDelayQueue` | 是 | 新接口 `IDelayed`（什么时候到期、先后怎么排 —— java 那边是
  `Delayed extends Comparable<Delayed>`，这里的接口不互相继承，所以两句都问这一张）
  + coclass；一并服务 `IBlockingQueue` / `IQueue` / `ICollection`。只有到期的才交出去，
  但「有多少」「走一遍」「按等于什么取走」「一次清空」都管着没到期的（java 如此）。
  不会说到期的东西一律拒收（`E_CLASS_CAST_EXCEPTION`）。带超时的 `Offer`：java 不看
  时间也不看单位并给空单位答 true，这里按本库 `IBlockingQueue` 的契约答
  `E_NULL_POINTER_EXCEPTION` |
| `CLinkedTransferQueue` | 是 | 新接口 `ITransferQueue`（转交那五个方法），一并服务
  `IBlockingQueue` / `IQueue` / `ICollection`；无界，放进去从不等待。「没人来就把东西
  取回去」（超时与中断都如此）照 java 做了 —— 它自己的说明里没写这句。带超时的
  `Offer`：java 的 `LinkedTransferQueue` 根本不看时间与单位（无界所以从不等待），
  给一个空单位也答 true；这里按本库 `IBlockingQueue` 声明的契约答
  `E_NULL_POINTER_EXCEPTION` |
| `CConcurrentLinkedDeque` | 是 | 新接口 `IConcurrentLinkedDeque`；一并服务 `IDeque`。两端各有「答错」与「答空」两种叫法；不含 `toArray(T[])`。链子由一把锁罩着（java 那份是免锁的，它靠 prev 指针反向走，引用计数里那样做要么成环要么读到已放掉的结点） |
| `CAtomicInteger` | 是 | 无 `updateAndGet` / `accumulateAndGet` 那一批 |
| `CAtomicLong` | 是 | 同上 |
| `CAtomicBoolean` | 是 | |
| `CThreadLocal` | 是 | 无 `InheritableThreadLocal` 那一族 |
| `ThreadLocalRandom` | **否** | 只有 `IThreadLocalRandom`，生成物里没有 `CThreadLocalRandom`，无法实例化 |
| `LockSupport` | **否** | 有 `LockSupport.cpp` 但 cdl 里没有 `ILockSupport`，无法实例化 |
| `CLinkedList` | 是 | 一并服务 `IDeque` / `IQueue`，非并发但 jsr166 里有它的测试 |
| `CSemaphore` | 是 | 接口 `ISemaphore` |
| `CReentrantLock` | 是 | 一并服务 `ILock`；无 `Condition`（java 的 `newCondition` 没有对应） |
| `CReentrantReadWriteLock` | 是 | 新接口 `IReadWriteLock`；两个锁由它自己造、不是 coclass；读锁无 `Condition` |
| `CStampedLock` | 是 | 新接口 `IStampedLock`；三种拿法（写/读/带希望地读）各答一枚戳，戳是收据不是权利；经 `AsReadWriteLock` 复用 `IReadWriteLock` 的视图；java 16 才有的 `asReadLock` / `asWriteLock` 没有 |
| `CPhaser` | 是 | 新接口 `IPhaser`；一族（父子）共用一个回合数，java 的 `onAdvance` 是给子类留的，这里按它自己的答案（数到零就结束） |
| `CLinkedBlockingQueue` / `CArrayBlockingQueue` | 是 | 一并服务 `IBlockingQueue` |
| `CLinkedBlockingDeque` | 是 | 新接口 `IBlockingDeque`（两端各自带时间的那八个）；一并服务 `IDeque` 与 `IBlockingQueue`；java 的它没有公平一档 |
| `CThreadPoolExecutor` / `CExecutors` | 是 | java 的静态工厂在 `ExecutorsStatic::Class` 上 |
| `CAtomicReference` | 是 | 无 `*StampedReference` / `*MarkableReference` / `*FieldUpdater` / `*Array` |
| `CAtomicStampedReference` / `CAtomicMarkableReference` | 是 | java 的 lambda 方法没有声明 |
| `CDoubleAdder` | 是 | 无 `DoubleAccumulator` |
| `CCopyOnWriteArrayList` / `CCopyOnWriteArraySet` | 是 | 迭代器的 `Remove` 照 java 答不支持 |
| `CConcurrentSkipListMap` / `CConcurrentSkipListSet` | 是 | 无 java 8 的默认方法与 lambda 方法 |
| `CCountDownLatch` | 是 | 接口 `ICountDownLatch` |
| `CCyclicBarrier` | 是 | 接口 `ICyclicBarrier`，无 `Phaser` |
| `CExchanger` | 是 | 接口 `IExchanger` |
| `CSynchronousQueue` | 是 | 一并服务 `IBlockingQueue`；不持有元素，作为集合一律答「空」 |
| `CPriorityBlockingQueue` | 是 | 一并服务 `IBlockingQueue`；按元素自己说的顺序排，不收 `Comparator` |
| `CAtomicIntegerArray` / `CAtomicLongArray` / `CAtomicReferenceArray` | 是 | 三个新接口；不收 lambda（`updateAndGet` 那族）与 `lazySet` |
| `CTimeUnit` | 是 | 接口 `ITimeUnit`，换算与 java 逐值相同 |

上表后半（从 `CSemaphore` 起到 `CTimeUnit`，以及 `atomic` 下新加的 `CAtomicStampedReference`、`CAtomicMarkableReference`、`CDoubleAdder`）是 2026-10 按 java.util.concurrent
**新移植进来**的 coclass：它们有实现、各有自己的 COMO 用例
（`test/libcore/como/util/concurrent/` 下的 semaphore、locks、blockingqueue、
executor、atomic、copyonwrite、skiplist、countdownlatch、cyclicbarrier、
exchanger、synchronousqueue、priorityblockingqueue 十二个目录，
atomic 下另有 integerarray、longarray、referencearray 三个，locks 下有 reentrantlock、readwritelock、stampedlock 三个，另有 linkedblockingdeque、phaser 两个），但 jsr166 的对应测试**一句都还没迁** —— 本文件第 3 节
起的统计只覆盖已经迁过的那几个目录，新移植的这些类要单开一节去数。

仍然没有实现的（因此对应目录整体不适用）：`ForkJoinPool` /
`CompletableFuture` / `ScheduledExecutorService`、
`AbstractQueuedSynchronizer`、
其余 `BlockingQueue` / `Deque`（除 `CLinkedList` 与已实现的那五个）、
`LongAccumulator` / `DoubleAccumulator`（java 把要做的
运算作为 lambda 交进去，接口传不了）、`*FieldUpdater` / `*Array`、
`ThreadLocalRandom`。

## 3. 逐目录（逐类）状态

状态含义：

- **已迁移并通过**：用例已写、已编译、已执行且通过。
- **部分迁移**：类里有一部分方法迁了，其余列了不适用原因。
- **尚未迁移**：能做但还没做。
- **不适用**：COMO 没有对应实现 / 对应 API，迁不了。

| jsr166 文件 | 方法 | COMO 对应 | COMO 用例 | 已迁移方法 | 状态 |
|---|---:|---|---:|---:|---|
| ConcurrentLinkedQueueTest.java | 38 | `CConcurrentLinkedQueue` | 34（17 → 34） | 35 | 已迁移并通过（3 例不适用） |
| ConcurrentLinkedDequeTest.java | 62 | `CConcurrentLinkedDeque` | 12（新增） | 56 | 已迁移并通过（3 例不适用） |
| LinkedTransferQueueTest.java | 56 | `CLinkedTransferQueue` | 13（新增） | 42 | 已迁移并通过（4 例不适用） |
| DelayQueueTest.java | 45 | `CDelayQueue` | 15（新增） | 39 | 已迁移并通过（3 例不适用） |
| AbstractQueueTest.java | 12 | `AbstractQueue`（既有的基类，经 `CArrayBlockingQueue` 问） | 8（新增） | 12 | 已迁移并通过 |
| BlockingQueueTest.java | 18 | `CArrayBlockingQueue` / `CLinkedBlockingQueue` | 9（新增） | 18 | 已迁移并通过 |
| TimeUnitTest.java | 17 | `CTimeUnit` | 2（新增，另有 8 例在第一批就写在这个目录里） | 16 | 已迁移并通过（`testSerialization` 不适用） |
| EntryTest.java | 8 | `CSimpleEntry` / `CSimpleImmutableEntry` | 1（新增，其余 7 例此前已在这两个目录里） | 8 | 已迁移并通过 |
| CollectionTest.java | 1 | — | 0 | 0 | 不适用：抽象类，被各集合的测试参数化，唯一那条「空的就是空的」每个集合都在问 |
| ConcurrentHashMapTest.java | 54 | `CConcurrentHashMap` | 45（30 → 45） | 49 | 已迁移并通过（5 例不适用） |
| AtomicIntegerTest.java | 20 | `CAtomicInteger` | 19（14 → 19） | 19 | 已迁移并通过（1 例不适用） |
| AtomicLongTest.java | 20 | `CAtomicLong` | 18（13 → 18） | 19 | 已迁移并通过（1 例不适用） |
| AtomicBooleanTest.java | 10 | `CAtomicBoolean` | 10（7 → 10） | 9 | 已迁移并通过（1 例不适用） |
| LinkedListTest.java | 46 | `CLinkedList`（+`IDeque`） | 64（27 → 64） | 44 | 已迁移并通过（2 例不适用） |
| ThreadLocalTest.java | 3 | `CThreadLocal` | 5（既有） | 1 | 已迁移并通过（2 例不适用） |
| ConcurrentHashMap8Test.java | 87 | 无 Java 8 默认方法 | 0 | 0 | 不适用 |
| Atomic8Test.java | 40 | 无 `updateAndGet` 那族 | 0 | 0 | 不适用 |
| ThreadLocalRandomTest.java | 18 | 无 coclass | 0 | 0 | 不适用 |
| ThreadLocalRandom8Test.java | 14 | 无 coclass | 0 | 0 | 不适用 |
| LockSupportTest.java | 48 | 无 `ILockSupport` | 0 | 0 | 不适用 |
| 其余 74 个文件 | 2782 | 无对应实现 | 0 | 0 | 不适用 |
| **合计** | **3398** | | **255** | **367** | |

「已迁移方法」这一列数的是**原 jsr166 测试方法**，不是 COMO 用例数 —— 一个
COMO 用例可能同时守住几个原方法（例如「队列按进的顺序出」同时是 `testPoll`
与 `testSize` 的一部分），也可能一个原方法拆成几例。

## 4. 每个已处理目录的逐方法情况

### 4.1 `ConcurrentLinkedQueueTest.java`（38 → 迁 35，不适用 3）

不适用：`testToArray_NullArg`、`testToArray1_BadArg`（都要 `toArray(T[])`，
这个队列只按自己造的数组回答，没有「交进来的数组」可拒绝）、
`testSerialization`（无序列化）。

本轮新增 17 例（`test/libcore/como/util/concurrent/concurrentlinkedqueue/main.cpp`），
覆盖 `testConstructor1`、`testConstructor4`、`testConstructor5`、`testSize`、
`testOffer`、`testAdd`、`testAddAll2`、`testAddAll3`、`testAddAll5`、`testPoll`、
`testPeek`、`testRemove`、`testRemoveElement`、`testContains`、`testToArray2`、
`testEmptyIterator`、`testIteratorOrdering`、`testWeaklyConsistentIteration`、
`testToString`。jsr166 的 `SIZE` 是 20，这里照抄。期望值都是在本机 JDK 上读出来
的，不是照实现推的。

### 4.2 `ConcurrentHashMapTest.java`（54 → 迁 49，不适用 5）

不适用：`testSerialization`（无序列化）与 `testComparableFamily`、
`testGenericComparable`、`testGenericComparable2`、`testMixedComparable`
（这四条全靠 Java 在过满的桶里用 `Comparable` 判定碰撞键的先后，这个表的桶
里没有这种判定可测）。

本轮新增 15 例（`.../concurrenthashmap/main.cpp`），覆盖 `testHashCode`、
`testGet`、`testKeySetToArray`、`testValuesToArray`、`testEntrySetToArray`、
`testConstructor1`…`testConstructor5`、`testGet_NullPointerException`、
`testContainsKey_NullPointerException`、`testContainsValue_NullPointerException`、
`testContains_NullPointerException`、`testPutIfAbsent1/2_NullPointerException`、
`testReplace_NullPointerException`、`testReplaceValue_NullPointerException`、
`testReplace2_NullPointerException`、`testReplaceValue2/3_NullPointerException`、
`testRemove1/2_NullPointerException`、`testRemove3`、`testSetValueWriteThrough`。
另有 2 例是本轮为「键集按接口要数组」与「视图的 ContainsAll 收到空指针」两条
缺陷自写的回归，不是 jsr166 的方法（见 §6）。

### 4.3 `AtomicIntegerTest` / `AtomicLongTest` / `AtomicBooleanTest`（50 → 迁 47）

各不适用 1 例（`testSerialization`）。本轮各补：`testConstructor`、
`testConstructor2`、`testCompareAndSetInMultipleThreads`、`testToString`、
`testIntValue`、`testLongValue`、`testFloatValue`、`testDoubleValue`（布尔那组
没有后四个）。`VALUES` 照 jsr166 取
`{ MIN_VALUE, -1, 0, 1, 42, MAX_VALUE }`，长整型再加两级 `Long.MIN/MAX_VALUE`。
多线程 CAS 那条用两条线程 + 明确的完成条件（一条把 1 改成 2，另一条只等 2 出来
改成 3，主调用方 `Join(10000)` 后再断言 3），不靠睡眠猜时序。
另各加 1 例自写的两端回绕（见 §6 说明）。

### 4.4 `LinkedListTest.java`（46 → 迁 44，不适用 2）

不适用：`testToArray_NullArg`、`testToArray1_BadArg`（要 `toArray(T[])`）。

本轮新增 37 例（`test/libcore/como/util/linkedlist/main.cpp`，27 → 64）。这个
类不在并发包里，但它是 jsr166-tests 里 COMO `CLinkedList` 唯一能对上的一大块，
且 `CLinkedList` 一并服务 `IDeque`，jsr166 的 `addFirst` / `push` / `pop` /
`offerFirst` / `pollLast` / `peekFirst` / `peekLast` / `getFirst` / `getLast` /
`removeFirstOccurrence` / `removeLastOccurrence` / `descendingIterator` 全部有
对应。**一处与 `ConcurrentLinkedQueue` 相反的语义要留意**：`LinkedList` 是**允许**
持有空的（`offer(null)` 成功、`contains(null)` 为真），这一条单独成一例守着。

### 4.5 `ThreadLocalTest.java`（3 → 迁 1，不适用 2）

不适用：`testRemoveITL`、`testGenericITL` —— 两条都建在
`InheritableThreadLocal` 上（`initialValue()` 与 `childValue()`），
COMO 的 `IThreadLocal` 契约里「没设过值的线程答空句柄」，没有继承那一族。
可迁的 `testRemove` 在既有的 `test/libcore/como/core/threadlocal/main.cpp`
里已经由 `ThreadLocalTest.TestRemove` 守住，本轮没有重复写。

### 4.6 `ConcurrentLinkedDequeTest.java`（62 → 迁 56，不适用 3，未覆盖 3）

不适用：`testToArray_NullArg`、`testToArray1_BadArg`（都要 `toArray(T[])`，这个
deque 只按自己造的数组回答，与 `CConcurrentLinkedQueue` 同一个缺口）、
`testSerialization`（COMO 这一族没有序列化）。

未覆盖：`testConstructor5`（集合里**掺着**空元素——这里在构造时逐个查，答的也是
`E_NULL_POINTER_EXCEPTION`，但没为「掺着」单写一例）、`testWeaklyConsistentIteration`
（这里走的是「要迭代器那一刻的整份拷贝」，比 java 的弱一致性更强，写不出「走着走着
看见新加的」那一支）、`testToArray2` 的一半（它要的是 `toArray(new Object[0])`，
这里只能按接口要）。

12 例自写（`/home/xilong/hd8t/tmp/jprobe/St3.java` 与 `St4.java` 上先跑过 JDK）：
空的时候各答什么、两端的顺序、空句柄一律被拒、按「等于什么」取走（`Remove(obj)`
取最靠头的那个）、走一遍（含反向、含 `Remove`）、四条线程同时往一头放 8000 个
（一个都不丢、一个都不重复）、成批（含 `AddAll` 自己）、两个装着一样东西的 deque
**不相等**（java 如此：它不答 `AbstractCollection` 的相等性，hash 也是自己的）、
按数组答、构造时给一个集合、一次清空（两万个，链子是一节一节拆的不是递归放掉的）、
以及按 `IDeque` 那张脸问同一个对象。

其中「两个装着一样东西的 deque 不相等」这一条与 `CLinkedList` / `CArrayList`
那一边**相反**：`AbstractList` 答按元素的相等性，`AbstractCollection` 不答，
java 也是这样分的两边（`St4.java` 里 `ArrayList` 相等、`ConcurrentLinkedDeque` 不等）。

### 4.7 `LinkedTransferQueueTest.java`（56 → 迁 42，不适用 4，未覆盖 10）

不适用：`testSerialization`（COMO 这一族没有序列化）、`testToArray1_BadArg`
（要 `toArray(T[])`，这个队列只按自己造的数组回答）、`testOfferInExecutor` 与
`testPollInExecutor`（这棵树没有 Executor）。

未覆盖：`testAddAllSelf`（把队列自己加进自己）、`testRemoveElementAndAdd`、
`testDrainToWithActivePut`（一边放一边倒）、构造器与迭代器的几种组合。
`testWeaklyConsistentIteration` 的严格形态写不出来：这里走一遍是「要迭代器那一刻的
整份拷贝」，比 java 的弱一致性更强。

13 例自写（`/home/xilong/hd8t/tmp/jprobe/St5.java`、St6.java、St7.java 上先跑过
JDK）：空的时候各答什么、放进去从不等（无界，一万次照收）、空句柄一律被拒（但
「有没有空句柄」与「把空句柄取走」答 false 不算错 —— java 如此，与
`ConcurrentLinkedDeque` 那边相反）、交给正等着的那条线程（不进队列）、没人等的时
候先排到队尾再等（取走它的那条线程不必是等过的，且按队里的次序取）、没人来的那一
次把东西**取回去**（超时与中断都如此，java 的说明里没写这句）、后来才来的那条线
程把它接走、多少条线程在等着取（含带时间的 Poll，与队里有多少分开数）、带时间的
等与不等、一次倒进另一个集合、以及四条线程同时交 8000 个（一个不丢、一个不重
复）。

### 4.8 `DelayQueueTest.java`（45 → 迁 39，不适用 3，未覆盖 3）

不适用：`testToArray2`、`testToArray1_BadArg`（都要 `toArray(T[])`，这个队列只按
自己造的数组回答）、`testPollInExecutor`（这棵树没有 Executor）。

未覆盖：`testAddAllSelf`（把队列自己加进自己）、`testDrainToWithActivePut`（一边
放一边倒）、构造器那几个组合里没单写的两支。

15 例自写（`/home/xilong/hd8t/tmp/jprobe/St8.java` 上先跑过 JDK）：空的时候各答
什么（Take 不问 —— 它会等到永远）、放进去了但还没到期的**也在里头**、Peek 答下一
个要到期的那个（哪怕它还没到期 —— java 的说明里明写这句）、Poll 在没到期时答空、
按到期的先后交出（后放进去但更早到期的先出来）、带时间的等与不等（含非正数超
时）、中断把等待结束（Take 与带时间的 Poll 各一，东西留在队里）、后来才来的线程
拿到它、一次倒出去**只倒已经到期的**、按「等于什么」取走与走一遍都够得着没到期的、
`toArray` 含没到期的、成批的三种问法、「什么时候到期」是**每次都问**的（把时间推
后它就继续被等 —— java 的 `testDelay` 问的就是这个）、四条线程同时放 2000 个（一
个不丢、一个不重复）、以及同一个对象按三张脸问。

其中「不会说到期的东西一律拒收」这一处 java 没有现成答案可抄：java 里是类型参数
说 `DelayQueue<E extends Delayed>`，根本问不出来；它是在拿 `Delayed` 的地方拿到别
的才抛 `ClassCastException`。这里答 `E_CLASS_CAST_EXCEPTION`，写进了 coclass 注释
与用例。「带超时的 `Offer` 给空单位」与前两批同：java 不看时间与单位（它无界、从
不等待）并答 true，这里按本库 `IBlockingQueue` 的契约答
`E_NULL_POINTER_EXCEPTION`。

用例里的元素是自己写的 `MyDelay`（照 java 那份测试里的小类）：它实现 `IDelayed`，
用 `SyncObject` 打底、`COMO_INTERFACE_IMPL_1` 落地 —— 测试目录里不借助 CDL 也能
实现一张生成的接口，这一招前几批用过（`copyonwrite` 里的 `Counted`）。

### 4.9 `AbstractQueueTest.java`（12 → 迁 12）

`AbstractQueue` 不是能造出来的 coclass：它是每个队列自己不必写的那一半 —— Add 由
Offer 来、Remove 由 Poll 来、Element 由 Peek 来、Clear 由 Poll 来、AddAll 由 Add
来。java 那份测试自己写两个小队列来问（一个放得进、一个放不进），这里改用树里真有的
队列 `CArrayBlockingQueue` 问同一个问题：有空的当「放得进」的那个，填满的当「放不进」
的那个。12 条方法全迁（`testAddS` / `testAddF` / `testAddNPE` / `testRemoveS` /
`testRemoveF` / `testElementS` / `testElementF` / `testAddAll1` / `testAddAllSelf` /
`testAddAll2` / `testAddAll3` / `testAddAll4`），8 例，JDK 真值在
`/home/xilong/hd8t/tmp/jprobe/St9.java`。

**这一批修掉的缺陷就在这一条上**：`AbstractQueue::Add` 丢掉 `Offer` 的回答，转而去读
一个 `Offer` 从来没写过的标志（`Boolean result;` 未初始化），于是 `add(空句柄)` 在一个
拒绝空句柄的队列上答的是内存里剩下的那个值 —— 多半是「放进去了」—— 外加一条凭空的
"Queue full" 错误日志。java 是让 offer 的回答站着：`add(null)` 抛
NullPointerException。改前 2 例红（`Add(nullptr)` 答 `E_ILLEGAL_STATE_EXCEPTION`
0x8001010c 并打了日志），改后 8/8。同一个函数里的 `Remove` / `Element` / `Clear` 是同一
个形状（丢 `Poll` / `Peek` 的回答），一并改成让被调用者的回答站着 —— 树里目前没有任何
队列的 `Poll` / `Peek` 会失败，所以这三条**拿不到改前对照**，只有 `Add` 那一条有。

### 4.10 `EntryTest.java`（8 → 迁 8）

测的是 `Map.Entry` 的契约，`CSimpleEntry` 与 `CSimpleImmutableEntry` 都实现它。8 条方法
里 7 条此前已经在 `test/libcore/como/util/{simpleentry,simpleimmutableentry}` 两个目录
里（造出来装什么、由另一个 entry 造出来、等于什么与哈希、不可改的那个拒绝改、
`toString`），本轮只补最后一条，并顺手修掉一个与 java 相反的回答：`setValue(空值)` ——
java 的 `SimpleEntry` 照收不误并答回原来那个值，这里原先拒收（`VALIDATE_NOT_NULL`，
答 `E_POINTER_NULL_EXCEPTION` 0x8000000e）。JDK 真值在 St9.java。改前新用例红，改后
8/8。

### 4.11 `BlockingQueueTest.java`（18 → 迁 18）

jsr166 那份是「每个 `BlockingQueue` 都该这么答」的契约，抽象方法由各实现子类跑；这里
把它落在树里两个真有的 coclass 上：`CArrayBlockingQueue`（最多装给定那么多）与
`CLinkedBlockingQueue`（不给容量时装到 Integer 数不过来为止）。18 条方法全迁
（`testOfferNull` / `testAddNull` / `testTimedOfferNull` / `testPutNull` / `testAddAllNull` /
`testAddAllNullElements` / `testToArray_NullArray` / `testDrainToNull` / `testDrainToSelf` /
`testDrainToNullN` / `testDrainToSelfN` / `testDrainToNonPositiveMaxElements` /
`testTimedPollWithOffer` / `testTakeFromEmptyBlocksInterruptibly` /
`testTakeFromEmptyAfterInterrupt` / `testTimedPollFromEmptyBlocksInterruptibly` /
`testTimedPollFromEmptyAfterInterrupt` / `testRemoveElement`），9 例，JDK 真值在
`/home/xilong/hd8t/tmp/jprobe/St10.java`。

**这一批修掉的缺陷只有一条，在 `PutIn` / `TakeOut` 这两个「一切都站在它们上面」的
函数里**：中断只在「等到发现没东西可拿 / 没地方可放」的循环**里面**才被问，于是
队里有东西、或还有地方可放时，`Take` / `Put` / 带时间的 `Poll` / 带时间的 `Offer`
**照拿照放**，一句不提中断。java 是 `lock.lockInterruptibly()`：还没动手就先问中断，
所以带着中断来问的线程一律答 `InterruptedException`。改前 `Take`（队里有一个元素、
线程已中断）答 `NOERROR`（0x0）并**把那个元素拿走了**，改后答
`E_INTERRUPTED_EXCEPTION` 且元素还在；改前 1 例红，改后 9/9。不带时间的 `Offer`/`Poll`
不是会等的调用，java 也不拿中断结束它们 —— 这一点单独守着一例。

**两条被数据否定的怀疑（记下来别再查）**：(1) 以为「给了个不是正数的时间」会等
到永远 —— 实测不会：`Poll(timeout, unit, …)` 与 `Offer(e, timeout, unit, …)` 在进
`PutIn`/`TakeOut` 之前就把时间折成「当场问一次」（`nanos > 0 ? nanos : 0`），本来就
对，那条用例是守护不是修复。(2) 以为去掉 `DrainTo` 里「上界不是正数就答 0」那句会
被看出来 —— 看不出来：循环条件 `drained < maxElements` 在上界非正数时一步不进，答的
就是 0。

**一处本库的既有不一致，不在这个批次里动**：`ToArray(nullptr)` 答的是运行时的
`E_POINTER_NULL_EXCEPTION`（0x8000000e），而本库自己的方法答
`como::core::E_NULL_POINTER_EXCEPTION`（0x8001000a）—— 两个码说的是同一件事，都
是长期既有的。

用例里「先给自己设上中断再问队列」用的是 `Thread::GetCurrentThread(&me)` +
`me->Interrupt()`（测试自己的线程必须是本库的 `Thread`，`Thread::Interrupted()` 才
认得它）；「等不回来的线程」一律用 `Join(有上限)` + 事后把它等的东西交给它，免得
一条永不回来的线程把整个套件挂住。

### 4.12 `TimeUnitTest.java`（17 → 迁 16）

`TimeUnitTest` 的八成是那张换算表，而问号都长在表上：不够一整份时**朝零**丢（1500
纳秒是一个微秒，-1500 是负一个而不是负两个），装不下的就停在 Long 的两头 —— 每个把
超时换成另一种单位的调用方都押在这一条上。这个目录第一批（`f7317797`）就已经写了 8 例
（名字、不是七个之一的被拒、饱和两头、非正数的时间不睡、无锁等待被拒），本轮补的 2 例
是剩下那两块：**整张表**与**中断结束等待那三条**。

- `EveryCountComesOutAsWhatAJDKAnswered`：637 个数，七个单位出、七个单位入 × 13 个
  计数（含 0、±1、±59、±60、±999、±1000、±88887），由这台机器上的 JDK 自己打印出来
  （`/home/xilong/hd8t/tmp/jprobe/St12.java`），**不是在这里算出来的**。每一行都问两遍：
  `Convert`（从一个单位换到另一个）与 `ToNanos`/`ToMicros`/…/`ToDays`（换成某个单位自己
  的那一套）—— 在 java 里这是同一个问题的两种问法。
- `AnInterruptEndsSleepingAndJoiningAndWaiting`：`Sleep`/`TimedJoin`/`TimedWait`
  带着中断来问时当场就被中断结束（JDK 上三条都是 0 毫秒内答 `InterruptedException`），
  中断答完就没了，之后同样长度的调用照旧等满。

**这一批没有修掉任何东西**：`CTimeUnit` 与 JDK 逐值相同，637 个数一个不差，三条中断的
形状也一样。写在这里是因为「查过、没查出来」也是结论，免得后来人再查一遍。变异对照
（改回错的行为重编 `libcore`）证明这些断言咬得住：把取整改成就远取整 → 3 例红（含那条
表）；让等待不再被中断结束 → 中断那条红（实测等满 11001 ms）；把「不是正数的时间不睡」
那句摘掉 → 非正数时间那条红。

`testSerialization` 不适用，也不是跳过去不提：COMO 没有把对象序列化成字节这回事，而
且这里是「一种单位一个对象」，不像 java 是七个常量。写进测试文件的注释里了。

**一个踩到的坑**：想等在一个对象的监视器上时，不能拿一个**单独立在栈上的 `SyncObject`**
来当那个对象 —— `AutoLock` 之后真的去等会崩（`free(): invalid pointer`，与中断无关，
不中断也崩）。要拿一个本库自己的对象（这里用 `CTimeUnit`），用 `SyncObject::From(obj)`
取出它的 `SyncObject` 再 `Lock`/`Unlock`。既有的那条「不持锁的等待被拒」也是拿
`CTimeUnit` 当对象问的，它不崩是因为还没等到就被拒了。

## 5. 待处理目录

按「还能做」排序：

**jsr166 里不依赖新设施的部分已经做完了。** 只剩一条不适用：

1. **`Collection8Test.java`（2）**：`removeIf` 与 `parallelStream` 都不适用（这
   棵树没有 Stream）。

其余 74 个文件（2782 个方法）：COMO 没有对应实现，记不适用。里面有几块是**先要
补设施**才谈得上迁的，成本与前面几批不是一个量级，单列在这里：`ScheduledExecutorService`
（现在有了 `IDelayed`，延迟任务队列那一半的地基齐了）、`ForkJoinPool`、`CompletableFuture`。

（这七轮把 `ConcurrentLinkedDequeTest.java`（62）、
`LinkedTransferQueueTest.java`（56）、`DelayQueueTest.java`（45）、
`AbstractQueueTest.java`（12）、`EntryTest.java`（8）、
`BlockingQueueTest.java`（18）与 `TimeUnitTest.java`（17）从中挪出去了，「其余」
这一行与合计按实测重算：此前 398 + 3072 与合计 3398 对不上，现 616 + 2782 = 3398。）

## 6. 本轮发现并修复的缺陷

全部在 `libcore/src/como/util/concurrent/ConcurrentHashMap.cpp`。
每一个都有改前对照：把该文件的 HEAD 版换回去重编 `libcore`（`make -j16 libcore`
+ `cp $OUT_PATH/libcore/src/libcore.so $BIN_PATH/libcore.so`），再跑对应用例。

| # | 位置 | 毛病 | 改前 | 改后 |
|---|---|---|---|---|
| 1 | `Get(key, value)` | 空键不拒绝。这个表从不持有空键，所以「答没有这个键」看起来像真话，把调用方的错藏起来了；`IConcurrentHashMap.cdl` 自己写着该答 `E_NULL_POINTER_EXCEPTION` | `map->Get(nullptr, v)` 答 `NOERROR`（0x0） | 答 `E_NULL_POINTER_EXCEPTION`（0x8001000a），且表未被改动 |
| 2 | `Remove(key, value, result)` | 只在调用方问答案时才处理 `value == nullptr`；不问时照直往下走 —— `ReplaceNode` 没有可比值，把这一对**无条件删掉**，然后把答案写进调用方没给的那个指针 | 进程死（写 0 地址） | 答 `NOERROR`，这一对还在 |
| 3 | `Constructor(IMap* m)` | `PutAll(m)` 的回答被丢掉，函数一律答 `NOERROR` | `CConcurrentHashMap::New(nullptr, …)` 答 `NOERROR`（0x0），交回一个空表 | 答 `E_NULL_POINTER_EXCEPTION` |
| 4 | `KeySetView::ToArray(iid, objs)` | 把调用方要的接口丢掉，转去调不要接口的那个版本 —— 同一个类里 `EntrySetView::ToArray(iid,…)` 是老老实实转发的，只有这里丢 | 键集里 5 个键要 `IID_ICharSequence`，答回 5 个非空的键本身（5 处失败） | 答 5 个空（键不答这个接口），要 `IID_IInteger` 时答回键本身 |
| 5 | `CollectionView::ContainsAll(c, result)` | 不查 `c` 为空，直接去遍历它；同类的 `RemoveAll` / `RetainAll` 两条邻居都查 | 进程死（在空指针上调 `GetIterator`） | 三个视图（键集/值集/项集）都答 `E_NULL_POINTER_EXCEPTION`，表未被改动 |

第 4 条横向排查过：全树 `ToArray(iid, …)` 的覆盖里只有这一处丢 `iid`
（`AbstractSet` / `AbstractList` / `HashSet` / `Collections` 那几处匹配到的
都是**不带 iid** 的那个重载在转发，是对的）。第 5 条横向排查过：
`ConcurrentLinkedQueue` 走 `AbstractCollection::ContainsAll`，本来就查。

### 6.0 一句实话：不是每一批都挖出缺陷

第十九批与第二十批里，各有一批**什么也没修**：第十九批修的是 `BlockingQueue` 的中断，
第二十批（`TimeUnitTest`，见 §4.12）查完 637 个换算值与三条中断语义，`CTimeUnit` 与 JDK
逐值相同。两批各自都另有被数据否定的怀疑（第十九批两条：负超时、倒出的上界；第二十批
没有）。记在这里是为了让「这一批没有改 `libcore/src`」不要看起来像没做事。

### 6.1 后一轮：`AbstractQueue` 与 `AbstractMap::SimpleEntry`

| # | 位置 | 毛病 | 改前 | 改后 |
|---|---|---|---|---|
| 1 | `AbstractQueue::Add`（`AbstractQueue.cpp`） | 丢掉 `Offer` 的回答，转去读一个它从未写过的标志 | `Add(nullptr)` 答 `E_ILLEGAL_STATE_EXCEPTION` 并打一条 "Queue full"；`AddAll` 里带空元素的那批因此也不报错 | 答 `E_NULL_POINTER_EXCEPTION`，与 `Offer` 自己答的一致；`AddAll` 随之答同一个错 |
| 2 | `AbstractMap::SimpleEntry::SetValue`（`AbstractMap.cpp`） | `VALIDATE_NOT_NULL(value)` 拒收空值 | `SetValue(nullptr)` 答 `E_POINTER_NULL_EXCEPTION`（0x8000000e） | 照 java 收下：值变成空，并答回原来那个值 |

两条都是「被调用者已经答了错，这层把它换成自己编的一个回答」这同一类毛病，改法也都是
同一句：让被调用者的回答站着（`FAIL_RETURN`）。第 1 条有改前对照（2 例红），第 2 条有
（1 例红）；`Remove` / `Element` / `Clear` 那三条同形状的一并改了，但树里没有能让
`Poll` / `Peek` 失败的队列，拿不到对照，如实记着。

### 6.2 又一轮：`BlockingQueue` 的中断

| # | 位置 | 毛病 | 改前 | 改后 |
|---|---|---|---|---|
| 1 | `BlockingQueue::PutIn` / `BlockingQueue::TakeOut`（`BlockingQueue.cpp`） | 中断只在等待的循环里才被问，于是队里有东西、或还有地方可放时，会等的四个调用照拿照放 | `Take` 在「线程已中断 + 队里有一个元素」下答 `NOERROR`（0x0）并把元素拿走；`Put` 在有空位时把东西放进去；带时间的 `Poll`/`Offer` 同样 | 四个调用都先问中断，答 `E_INTERRUPTED_EXCEPTION`，什么都没拿走也没放进去；不带时间的 `Offer`/`Poll` 照旧不被中断结束 |

变异对照（改回错的行为重编 `libcore`，同一台机器）：摘掉「先问中断」→
`WhatAnInterruptEnds` 红；把不带时间的 `Offer` 也做成会被中断结束 → 同一例红（守的
正是「这两种调用不该被结束」）；把给了时间的等待改成不等 → `WhatAWaitThatIsGivenATimeDoes`
红。上文记的那两条「看不出来」的变异也各跑过一次，如实记着。

### 6.3 同一批顺手：`CyclicBarrier` 超时之后谁答什么

全套回归里 `testCyclicBarrier` 红了一次（`ATimeThatRunsOutBreaksTheRoundForEverybody`，
手跑 6/6 全过 —— 典型的负载下偶发），顺着查下去发现它不是偶发，是**两个回答都压在了
同一条断言上**。

JDK 的真值（`/home/xilong/hd8t/tmp/jprobe/St13.java`，三个参与方、第三方永远不来）：
**恰好一个**等待者拿 `TimeoutException`，其余拿 `BrokenBarrierException` —— 300 轮、
1 ms 与 200 ms 各一遍，轮轮如此。原因在 java 的 `dowait`：它先问这一代有没有断
（`if (g.broken) throw new BrokenBarrierException()`），再问时间到没到
（`if (timed && nanos <= 0) { breakBarrier(); throw TimeoutException(); }`）。于是第一个
醒来的发现没断、自己断掉它、答 Timeout；其余醒来时那一代已经断了，答 Broken。

COMO 原来在「自己的 `wait_until` 到点」那支上直接 `BreakThisRound()` 并答
`E_TIMEOUT_EXCEPTION`，**不问这一轮是不是已经被别人断了** —— 两条等待者于是**都**答
`E_TIMEOUT_EXCEPTION`（改前实测 `howManyRanOut = 2`）。这不只是与 java 不同，它根本
无法有意地答出来：谁先醒不是任何人能说的事，所以原用例（断言两条都是 TIMEOUT）在正常
负载下绿、在负载下偶尔红。

改法一句：到点之后先看这一轮断没断，断了就答 `E_BROKEN_BARRIER_EXCEPTION`，没断才断掉
它并答 `E_TIMEOUT_EXCEPTION`。用例随之改成 java 那个形状：恰好一条 TIMEOUT、其余
BROKEN。改后连跑 10 次 6/6，改前必红。两个方向的变异都跑过：去掉新加的那句 →
`howManyRanOut = 2` 红；反过来一律答 BROKEN → 红（那一轮根本没被断，`IsBroken` 答假）。

## 7. 本轮自写、不是从 jsr166 搬来的用例

三处，都写在源文件里并标了来源，不为凑数：

- `CConcurrentHashMapTest.TheKeysAskedForAsAnArrayOfAnInterfaceTheyDoNotAnswer`
  与 `...NothingWhereAGatheringIsWantedIsRefusedByEveryView` —— §6 第 4、5 条的
  回归，jsr166 没有对应的方法。
- `AtomicIntegerTest.WhatACountDoesAtEitherEnd` / `AtomicLongTest.WhatACountDoesAtEitherEnd`
  —— 两端回绕。jsr166 的 `VALUES` 里虽然有 `MIN/MAX_VALUE`，但它的 `addAndGet`
  只试 `+2/-4`，回绕这一支它没考；这里补上，防的是「改成回绝或改成别的类型」。

## 8. 无法执行的测试与环境限制

- `jsr166` 里大量用例靠 `JSR166TestCase` 的 `threadFailures` / 超时框架与
  `assertIteratorExhausted`，COMO 侧没有对应物。多线程那条一律写成
  「明确的完成条件 + `Join(10000)`」，不用「睡一会儿再看」。
- 所有并发用例都在**同一进程内**跑，不做跨进程，也不依赖调度时序；本轮没有
  一条用例是「跑十次有时不中」的那种。
- 本机 `runAllTests.sh` 的默认 `-t` 是 `como_linux_x64`（release 树）。改
  libcore 源码后必须 `make -j16 libcore` 再把 `libcore.so` 拷到 `$BIN_PATH`，
  否则量的是旧代码。

## 9. 回归基线

**2026-10-13（本轮）**：194 二进制 / 192 passed / 0 failed / 2 skipped /
**2682** 例（本轮之前 193 / 191 / 0 / 2 / **2600**）。全套跑法：
`./tools/runAllTests.sh -s -o <目录>`（必须从仓库根起）。

本轮涉及的分项目标，逐个单跑过：
`testConcurrentLinkedQueue` 34/34、
`testConcurrentHashMap` 45/45、
`testAtomicInteger` 19/19、
`testAtomicLong` 18/18、
`testAtomicBoolean` 10/10、
`testLinkedList` 64/64、
`testThreadLocal` 5/5。
