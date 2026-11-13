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
| ReentrantReadWriteLockTest.java | 71 distinct（197 处定义） |
| StampedLockTest.java | 42 | `CStampedLock`（+ 它交出的那一对 `Lock`） | 16（13 → 16） | 40 | 已迁移并通过（2 条不适用，见 §4.19） |
| LinkedBlockingDequeTest.java | 99 | `CLinkedBlockingDeque`（+ 它一并服务的那一族接口） | 16（12 → 16） | 74 | 已迁移并通过（25 条不适用，见 §4.20） |
| DelayQueueTest.java | 45 | `CDelayQueue`（+ 它一并服务的那一族接口） | 17（15 → 17） | 33 | 已迁移并通过（12 条不适用，见 §4.21） |
| PriorityBlockingQueueTest.java | 45 | `CPriorityBlockingQueue`（+ 它一并服务的那一族接口） | 14（12 → 14） | 31 | 已迁移并通过（14 条不适用，见 §4.22） |
| CopyOnWriteArrayListTest.java | 50 | `CCopyOnWriteArrayList` | 12（9 → 12，list 与 set 合在一个二进制里） | 32 | 已迁移并通过（18 条不适用，见 §4.23） |
| CopyOnWriteArraySetTest.java | 23 | `CCopyOnWriteArraySet` | （同一二进制，见上一行） | 17 | 已迁移并通过（6 条不适用，见 §4.24） |
| LinkedBlockingQueueTest.java | 49 | `CLinkedBlockingQueue` | 13（12 → 13） | 36 | 已迁移并通过（13 条不适用，见 §4.27） |
| SynchronousQueueTest.java | 33 distinct（93 处定义） | `CSynchronousQueue` | 16（11 → 16） | 29 条已对位（7 + 20 + 2）、1 条一半适用、3 条不适用（见 §4.26） | 已迁移并通过（19 条不适用，见 §4.26；putter 被打断那一半 2026-10-24 才补上） |
| ArrayBlockingQueueTest.java | 49 | `CArrayBlockingQueue` | 11（9 → 11） | 41 | 已迁移并通过（8 条不适用，见 §4.25） |
| ReentrantLockTest.java | 48 distinct（130 处定义） |
| CompletableFutureTest.java | 106 |
| ThreadPoolExecutorTest.java | 104 |
| LinkedBlockingDequeTest.java | 99 |
| ThreadPoolExecutorSubclassTest.java | 98 |
| SynchronousQueueTest.java | 33 distinct（93 处定义） |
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
atomic 下另有 integerarray、longarray、referencearray 三个，locks 下有 reentrantlock、readwritelock、stampedlock 三个，另有 linkedblockingdeque、phaser 两个）。这一句原先写的是「jsr166 的对应测试一句都还没迁」，现在已经不对：从那以后逐类迁了
`SemaphoreTest` 到 `AtomicMarkableReferenceTest` 那一批（见 §3 表与 §4.14 起的各节）。
**最后一个被漏掉的是 `ThreadPoolExecutorTest`**：它在 §3 里一直被算进「其余：无对应
实现」，与 §2 上面这张表自相矛盾，本轮补上（§4.33）。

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
| ConcurrentLinkedQueueTest.java | 38 | `CConcurrentLinkedQueue` | 36（17 → 36） | 35 | 已迁移并通过（3 例不适用） |
| ConcurrentLinkedDequeTest.java | 62 | `CConcurrentLinkedDeque` | 13（12 → 13） | 57 | 已迁移并通过（5 例不适用） |
| LinkedTransferQueueTest.java | 56 | `CLinkedTransferQueue` | 17（13 → 17） | 50 | 已迁移并通过（6 例不适用；交接者不算等待的消费者、一边放一边倒、取走再放回这 3 条 2026-10-24 补上） |
| DelayQueueTest.java | 45 | `CDelayQueue` | 19（15 → 19） | 42 | 已迁移并通过（3 例不适用；AddAll 的四张脸与一边放一边倒这 4 条 2026-10-24 补上） |
| AbstractQueueTest.java | 12 | `AbstractQueue`（既有的基类，经 `CArrayBlockingQueue` 问） | 8（新增） | 12 | 已迁移并通过 |
| BlockingQueueTest.java | 18 | `CArrayBlockingQueue` / `CLinkedBlockingQueue` | 9（新增） | 18 | 已迁移并通过 |
| TimeUnitTest.java | 17 | `CTimeUnit` | 11（10 → 11） | 16 | 已迁移并通过（`testSerialization` 不适用） |
| EntryTest.java | 8 | `CSimpleEntry` / `CSimpleImmutableEntry` | 1（新增，其余 7 例此前已在这两个目录里） | 8 | 已迁移并通过 |
| CollectionTest.java | 2 | — | 0 | 0 | 不适用：抽象类，被各集合的测试参数化，唯一那条「空的就是空的」每个集合都在问 |
| ConcurrentHashMapTest.java | 54 | `CConcurrentHashMap` | 48（30 → 48） | 49 | 已迁移并通过（5 例不适用；两条 2026-10-24 为「扩容时不许丢」与压力表） |
| AtomicIntegerTest.java | 20 | `CAtomicInteger` | 20（14 → 20） | 19 | 已迁移并通过（1 例不适用） |
| AtomicLongTest.java | 20 | `CAtomicLong` | 19（13 → 19） | 19 | 已迁移并通过（1 例不适用） |
| AtomicBooleanTest.java | 10 | `CAtomicBoolean` | 10（7 → 10） | 9 | 已迁移并通过（1 例不适用） |
| LinkedListTest.java | 46 | `CLinkedList`（+`IDeque`） | 64（27 → 64） | 44 | 已迁移并通过（2 例不适用） |
| ThreadLocalTest.java | 3 | `CThreadLocal` | 5（既有） | 1 | 已迁移并通过（2 例不适用） |
| PhaserTest.java | 38 | `CPhaser` | 17（13 → 17） | 37 | 已迁移并通过（中断前后那 4 条与带时间等待被打断那条 2026-10-24 补上，并抓到一处「时间不是正数时先看时间」的缺陷，见 §6.33；回合数回绕要走上 21 亿轮，不做） |
| SemaphoreTest.java | 40 distinct（88 处定义） | `CSemaphore` | 15（8 → 15） | 40 条全部有归属（23 点名 + 17 变体，变体都由 5 个用例覆盖） | 已迁移（见 §4.14；28 条多线程场景 2026-10-24 按公平/不公平各问一遍，并抓到一处「先问中断」的缺陷，见 §6.32） |
| CyclicBarrierTest.java | 18 | `CCyclicBarrier` | 9（6 → 9） | 15 | 已迁移并通过（3 例不适用，见 §4.15） |
| CountDownLatchTest.java | 9 | `CCountDownLatch` | 11（9 → 11） | 9 | 已迁移并通过 |
| ExchangerTest.java | 6 | `CExchanger` | 10（7 → 10） | 6 | 已迁移并通过（两条中断的此前没有用例，见文末 2026-10-24） |
| ReentrantLockTest.java | 48 distinct（130 处定义） | `CReentrantLock`（+ 它自己造的 `Condition`） | 20（13 → 20） | 41 对位 / 7 不适用（48 条全部有归属） | 已重算（旧记「34 覆盖 + 22 不适用 = 56」比 48 还大，是把定义处数当方法数了；逐条结果见 §4.17） |
| ReentrantReadWriteLockTest.java | 71 distinct（197 处定义） | `CReentrantReadWriteLock`（+ 它那一对 `Lock`，+ 写锁造的 `Condition`） | 19（9 → 19） | 54 对位（37 + 17）/ 17 不适用（71 条全部有归属） | 部分迁移（旧记「47 覆盖 + 19 不适用 = 66」不成立，见 §4.18） |
| ConcurrentHashMap8Test.java | 87 | 无 Java 8 默认方法 | 0 | 0 | 不适用 |
| Atomic8Test.java | 40 | 无 `updateAndGet` 那族 | 0 | 0 | 不适用 |
| ThreadLocalRandomTest.java | 18 | 无 coclass | 0 | 0 | 不适用 |
| ThreadLocalRandom8Test.java | 14 | 无 coclass | 0 | 0 | 不适用 |
| LockSupportTest.java | 48 | 无 `ILockSupport` | 0 | 0 | 不适用 |
| ConcurrentSkipListMapTest.java | 60 | `CConcurrentSkipListMap` | 10（6 → 10） | 16 | 部分迁移（44 条不适用，见 §4.29） |
| ConcurrentSkipListSetTest.java | 41 | `CConcurrentSkipListSet` | 10（6 → 10） | 10 | 部分迁移（31 条不适用，见 §4.29） |
| AtomicIntegerArrayTest.java | 19 | `CAtomicIntegerArray` | 8（7 → 8） | 13 | 部分迁移（6 条不适用，见 §4.30） |
| AtomicLongArrayTest.java | 19 | `CAtomicLongArray` | 8（7 → 8） | 13 | 部分迁移（6 条不适用，见 §4.30） |
| AtomicReferenceArrayTest.java | 13 | `CAtomicReferenceArray` | 7（6 → 7） | 7 | 部分迁移（6 条不适用，见 §4.30） |
| LongAdderTest.java | 13 | `CLongAdder` | 6（5 → 6） | 6 | 部分迁移（7 条不适用，见 §4.31） |
| DoubleAdderTest.java | 11 | `CDoubleAdder` | 5（4 → 5） | 4 | 部分迁移（7 条不适用，见 §4.31） |
| AtomicReferenceTest.java | 10 | `CAtomicReference` | 8（7 → 8） | 6 | 部分迁移（4 条不适用，见 §4.32） |
| AtomicStampedReferenceTest.java | 7 | `CAtomicStampedReference` | 8（7 → 8） | 5 | 部分迁移（2 条不适用，见 §4.32） |
| AtomicMarkableReferenceTest.java | 7 | `CAtomicMarkableReference` | 7（6 → 7） | 5 | 部分迁移（2 条不适用，见 §4.32） |
| ThreadPoolExecutorTest.java | 104 | `CThreadPoolExecutor` / `CExecutors` | 51（28 → 51） | 50 | 部分迁移（54 条不适用，见 §4.33；其中 10 条本轮新迁，40 条由既有用例逐条守住） |
| ExecutorsTest.java | 32 | `CExecutors`（`ExecutorsStatic::Class` 三个工厂） | 32 个里的工厂三条由 executor 目录的既有用例守住 | 4 | 部分迁移（28 条不适用，见 §4.33） |
| 其余 54 个文件 | 1959 | 无对应实现 | 0 | 0 | 不适用 |
| **合计** | **3398** | | **310** | **754** |

（合计这一行按表格逐行重算：1439 个方法分在 39 个有名有姓的文件里，
其余 54 个文件 1959 个方法。已迁移一列此前写的是 983，与逐行相加的 689 对不上；
2026-10-24 又按逐行核了一遍三处账目（并发双端队列 +1、交接队列 +7、延迟队列 +3），
从 743 变成 754，用例从 304 变成 310（其中 4 条是交接/延迟队列的新例子，1 条是信号量的，1 条是相位的），
仍以逐行为准。54 个「其余」文件里有 14 个
自己一条测试方法都没有，是变体子类（`ArrayBlockingQueueFairTest` 一类）与公共基类
`JSR166TestCase`。）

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

### 4.6 `ConcurrentLinkedDequeTest.java`（62 → 迁 57，不适用 5）

不适用：`testToArray_NullArg`、`testToArray1_BadArg`、`testToArray2`（都要
`toArray(T[])`，这个 deque 只按自己造的数组回答，与 `CConcurrentLinkedQueue` 同一个
缺口）、`testSerialization`（COMO 这一族没有序列化）、`testWeaklyConsistentIteration`
（这里走的是「要迭代器那一刻的整份拷贝」，比 java 的弱一致性更强，写不出「走着走着
看见新加的」那一支）。

`testConstructor5`（集合里**掺着**一个空元素）2026-10-24 重核：真值表里
`nc:1,z;sz` 那一行问的正是这件事，答 `!NullPointerException`，与 java 相同 ——
此前把它记成「未覆盖」是账目没对到表上。于是这一类的 62 条到此全部有归属：
**57 迁 + 5 不适用**。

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

**后来补的一张真值表**（`/home/xilong/hd8t/tmp/jprobe/CLD57.java` → `cld57.txt`，**78 行**，
全部走进 `CConcurrentLinkedDequeTest.WhatJavaAnswersOfADequeWithTwoEnds`）：**逐条相同，
没有抓到缺陷**。上面那 12 例是「一个一个问过 JDK」写下的，这一张是把两端、空的时候
该答错还是答空、空句柄、`addAll` 的三种（自己 / 不在那里 / 掺着空的）、`containsAll`
`removeAll` `retainAll`、走法取走与取走两次、反向走法、成批与清空、按集合造（含不在
那里与掺着空的）都摆进一串操作里一次问完。**变异 18 组全部转红**
（`/home/xilong/hd8t/tmp/mut57.py`，支持 `python3 mut57.py <组名子串>`）：放进去的那
一端换一头（16 行红）、`offer` 换一头（6 行）、`push` 换一头、取出与只看不取换一头、
`element` 换成尾、按「等于什么」取走换成取最靠尾的、两个 `removeXxxOccurrence` 各从
另一头走（各 2 行）、反向走法改成顺着走（3 行）、`contains` 对空句柄答真、走法的
`Remove` 被拒（7 行）与允许连取两次、空的时候 `GetFirst` / `Pop` 不再被拒、
`addAll` 不再拒自己（1 行）与不再拒空元素、`removeAll` 空转（2 行）。

**变异里两组先是被真值判成等价、补了行才转红的（可复用的教训）**：`offer` 换那一头
第一批 70 行里**一行都没红** —— 表上只有一行用了 `o:`，而它夹在 `of:` 与 `ol:` 中间，
换一头之后顺序正好没变。补了 8 行（「先按一头放两个、再用 `o:` 放」这一类）才转红。
**凡是「两个叫法其实是同一件事」的地方，表里都要有把它们摆在一起的几行。**

### 4.7 `LinkedTransferQueueTest.java`（56 → 迁 50，不适用 6）

不适用：`testSerialization`（COMO 这一族没有序列化）、`testToArray1_BadArg` 与
`testToArray2`（要 `toArray(T[])`，这个队列只按自己造的数组回答）、
`testOfferInExecutor` 与 `testPollInExecutor`（这棵树没有 Executor）、
`testWeaklyConsistentIteration`（这里走一遍是「要迭代器那一刻的整份拷贝」，比 java
的弱一致性更强，写不出「走着走着看见新加的」那一支）。

2026-10-24 重核账目：此前记的 9 条「未覆盖」里，**构造器五种与迭代器四种其实都由真值表
问到了** —— `n` 与 `nc:` 的五行问构造器（默认 / 有物 / 空 / 不在 / 掺着空），
`n;a:1;a:2;a:3;it;ta` 问走一遍的次序，`ir` 问「把刚交出来的那个取走，剩 2 3」，
`iw` 问「连着取两次答 `!IllegalStateException`」，空表上的 `ir` 答
`!NoSuchElementException`。真正没问到的只剩两条，都补了用例：

| 用例（`testLinkedTransferQueue`） | 覆盖 |
|---|---|
| `WhatIsBeingDrainedWhileAnotherThreadIsStillPuttingIn` | `testDrainToWithActivePut` —— 一边放一边倒：开倒时在队里的三个按原次序出来，倒完之后「剩的 + 倒出的」恰是放进去的总数，一个不丢 |
| `WhatIsTakenOutByWhatItIsEqualToAndPutInAgain` | `testRemoveElementAndAdd` —— 按相等取走一个、再取走另一个（队空），再放进去的仍按次序出来 |

14 例自写（`/home/xilong/hd8t/tmp/jprobe/St5.java`、St6.java、St7.java 上先跑过
JDK）：空的时候各答什么、放进去从不等（无界，一万次照收）、空句柄一律被拒（但
「有没有空句柄」与「把空句柄取走」答 false 不算错 —— java 如此，与
`ConcurrentLinkedDeque` 那边相反）、交给正等着的那条线程（不进队列）、没人等的时
候先排到队尾再等（取走它的那条线程不必是等过的，且按队里的次序取）、没人来的那一
次把东西**取回去**（超时与中断都如此，java 的说明里没写这句）、后来才来的那条线
程把它接走、多少条线程在等着取（含带时间的 Poll，与队里有多少分开数）、带时间的
等与不等、一次倒进另一个集合、以及四条线程同时交 8000 个（一个不丢、一个不重
复）。

### 4.8 `DelayQueueTest.java`（45 → 迁 42，不适用 3）

不适用：`testToArray2`、`testToArray1_BadArg`（都要 `toArray(T[])`，这个队列只按
自己造的数组回答）、`testPollInExecutor`（这棵树没有 Executor）。

2026-10-24 重核账目：此前记的 3 条「未覆盖」里，「构造器那几个组合」其实在
`SomethingThatDoesNotSayWhenItComesDue` 里全都问过了（集合不在 / 掺着空元素 /
掺着不会说到期的），只剩 `testAddAllSelf` 与 `testDrainToWithActivePut` 两条，连同
同一族的两条 `AddAll` 一起补了两个用例：

| 用例（`testDelayQueue`） | 覆盖 |
|---|---|
| `WhatAddingAGatheringOfThemDoes` | `testAddAllSelf`（自己加自己答 `!IllegalArgumentException`，一个不动）、`testAddAll3`（集合里掺着空元素答 `!NullPointerException`，什么都没进去）、`testAddAll5`（空集合答 false；有物的整批进去，按到期先后出来） |
| `WhatIsBeingDrainedWhileAnotherThreadIsStillPuttingIn` | `testDrainToWithActivePut` —— 一边放一边倒：开倒时在队里的三个按原次序出来，倒完之后「剩的 + 倒出的」恰是放进去的总数 |

于是这一类的 45 条到此全部有归属：**42 迁 + 3 不适用**。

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

### 4.13 `PhaserTest.java`（38 → 迁 37，回合数回绕那 1 条不做）

真值机 `/home/xilong/hd8t/tmp/jprobe/Ph38.java` → `ph38.txt`，**196 行** spec
（同一台机器的 JDK；Android 那份 `java/util/concurrent/Phaser.java` 一个
`Android-changed` 标记都没有，所以 JDK 可以当它用）。一行 spec 是「一个接一个
的调用」，每个调用答什么都记下来；`test/libcore/como/util/concurrent/phaser/main.cpp`
的 `PhaserTest.WhatAJDKAnswersToCallAfterCall` 用同一套说法问 COMO 这一边。
覆盖：

- 造好那一刻问什么（`testConstructorDefaultValues` / `testConstructorNegativeParties`
  / `testConstructorNegativeParties2` / `testConstructorPartiesExceedsLimit` /
  `testConstructor3` / `testConstructor5`）：含 `-1`、`65536`（都是
  `IllegalArgumentException`）与 `65535` 这一个能造出来的上界。
- 数进来（`testRegister1`…`testRegister4` / `testRegisterEmptySubPhaser` /
  `testBulkRegister1`…`testBulkRegister6`）：含「空的子相位数一个进来时怎么往
  父亲那里数」（java 是 2：孩子 1、父亲 1）与上界处被拒。
- 来与来了又走（`testArrive1`…`testArrive5` / `testArriveAndDeregister` /
  `testArriveAndDeregister1`…`testArriveAndDeregister6` / `testPhaseIncrement1`）：
  含「没有人在里面」与「都在里面了」这两种被拒（`IllegalStateException`）、
  走掉的最后一个把它结束掉（`getPhase` 从此是负的）、结束之后再来问什么。
- 等一轮（`testAwaitAdvance1` / `testAwaitAdvance2` / `testAwaitAdvance4` /
  `testAwaitAdvance5` / `testAwaitAdvance6`）：问的不是当下这一轮就立刻答，
  问一个负数就把它原样答回来。
- 来了又等（`testArriveAndAwaitAdvance1` / `testArriveAndAwaitAdvance3`）：
  用例 `WhatEachOfThemIsAnsweredWhenTheyComeOneAfterAnother` 按 1/2/3/4 个线程
  各跑一遍 —— **java 答的是开始的那一个回合号，不管是谁把上一轮走完的**
  （javadoc 写的是 "the arrival phase number"，与它做的不是一回事），
  `arrive()` 才答它到的那一轮。这一条是这半个类里最容易被写反的地方。
- 一族（`testAwaitAdvanceTieredPhaser` 的那一族）：父亲/孩子/孙子三层，
  孩子的回合走完只是把父亲欠着的减一，全族一起走才算一轮；走掉最后一个
  会一路减到根；从最底下叫「结束」是全族一起结束。

**2026-10-24 把那 6 条里的 5 条补上了**（`testPhaseIncrement1` 的回绕仍在外面：要真的
走上 21 亿轮，不做）。新用例
`AnInterruptThatIsStandingIsAskedAboutOnlyWhenItWouldHaveWaited` 把三件事一次问完：

| 问的是 | 真值（`/home/xilong/hd8t/tmp/jprobe/Phaser66.java`、`P67.java`、`P67b.java`） |
|---|---|
| 中断已经站着、要等的这一轮正是当下这一轮：两种「可被打断的等」（带时间与不带时间） | 答 `InterruptedException`，标志被这次回答用掉，相位与人数都不动（`testAwaitAdvanceInterruptibly_interruptible` 的「先中断再调用」那一半） |
| 中断已经站着、问的是**不可打断**的等（`awaitAdvance` / `arriveAndAwaitAdvance`） | 照旧等下去，答开始的那一轮，**中断标志仍站着**（`testAwaitAdvanceAfterInterrupt` / `BeforeInterrupt`、`testArriveAndAwaitAdvanceAfterInterrupt` / `BeforeInterrupt`） |
| 问的那一轮已经过去 / 这一族已经结束 | **不问中断**，立刻答当下的相位（结束之后答 `Integer.MIN_VALUE`），标志仍站着 |
| 时间是 0 或负数、且中断已经站着 | 答 `InterruptedException` 而**不是** `TimeoutException` —— 这一格改前是错的，见 §6.33 |

`testAwaitAdvanceInterruptibly_interruptible` 里带时间的那个入口（`awaitAdvanceInterruptibly(phase, time, unit)`）
的「先中断」与「时间不是正数」的先后，就是这一批抓到的那处缺陷。

**没有抓到缺陷**：196 行逐条相同。变异 7 组，全部转红
（`/home/xilong/hd8t/tmp/mut38.py`，每组 `make -j16 libcore` 后单跑这两个用例）：
没有拒绝「没有轮可来」；结束之后答它以前那一轮的号；数进来时不往父亲那里数；
孩子不跟着全族重新来；来了又等答它到的那一轮；「结束」只结束自己不结束全族；
走掉最后一个孩子时不把它从父亲那里走掉。

### 4.14 `SemaphoreTest.java`（88 → 迁 40，不适用 20）

**40 条 distinct 归完（2026-10-24）**：23 条正文点名 + 17 条变体，**17 条变体现在全部有对应用例**：

| 用例（`testSemaphore`） | 覆盖的变体 |
|---|---|
| 既有第 86–88 行 | `testConstructorDefaultsToNonFair` |
| `AnInterruptEndsEveryKindOfWaitThatMayBeEnded`（4 种取法各一条线程） | `testInterruptible_acquire`、`_acquireN`、`_tryAcquireTimed`、`_tryAcquireTimedN` |
| `AnInterruptDoesNotEndTheWaitThatMayNotBeEnded`（2 种） | `testUninterruptible_acquireUninterruptibly`、`_N` |
| `WhatIsTakenIsNotThereForTheNextTaking`（同线程矩阵） | `testReleaseAcquireSameThread_acquireN`、`_acquireUninterruptiblyN`、`_tryAcquire`、`_tryAcquireN`、`_tryAcquireTimed`、`_tryAcquireTimedN` |
| `WhatOneThreadHandsBackIsTakenByEveryKindOfWaiter`（4 种等待者） | `testReleaseAcquireDifferentThreads_acquireN`、`_acquireUninterruptiblyN`、`_tryAcquireTimed`、`_tryAcquireTimedN` |

（`testSerialization` 仍在那 23 条「点名」里，属不适用；真值表只覆盖 `availablePermits` / `isFair` /
`hasQueuedThreads` / `getQueueLength` 四种问法，与上面这些取法无关。）



真值机 `/home/xilong/hd8t/tmp/jprobe/Sem38.java` → `sem38.txt`，**95 行**
（`reducePermits` 在 java 里是 protected，探针按 jsr166 自己的做法造了个子类）：
其中 **89 行**走进表里，5 行是 java 抛 `Error` 的那几行（两头溢出，本库没有
Error 这一类回答，另写一条用例，见 §6.4），1 行是要等的（`acquire` 要的比有的多），
单线程问不出来。
`SemaphoreTest.WhatAJDKAnswersToCallAfterCall` 用同一套说法问 COMO 这一边。
覆盖 `testConstructor*` / `testTryAcquireInSameThread*` /
`testTryAcquireNInSameThread*` / `testTryAcquire_timeout*` /
`testTryAcquireN_timeout*` / `testReleaseAcquireSameThread*` /
`testDrainPermits*` / `testReleaseIAE*` / `testReducePermitsIAE*` /
`testReducePermits*`：多少许可在手、拿与还、不问就走（含给 0 毫秒与给负数）、
一次倒空、两头各被拒、公平的那一个在这些事上有什么两样（单线程下与不公平的
答得一样，因为没人排在前面）。

不适用 20 条：

- `testUninterruptible*` 5 条、`testReleaseAcquireSameThread_acquireUninterruptibly*`
  与 `testReleaseAcquireDifferentThreads_acquireUninterruptibly*` 8 条 ——
  `ISemaphore` 上没有 `AcquireUninterruptibly`（java 有）。本库 `Acquire` 本身就是
  不被中断打断的那个。
- `testGetQueuedThreads*` 2 条 —— java 的 `getQueuedThreads` 是 protected（jsr166
  靠子类问），这里 `ISemaphore` 没有这个方法。
- `testSerialization*` 2 条 —— 无序列化。
- `testToString*` 2 条 —— `ISemaphore` 没有 `ToString`。
- `testFairLocksFifo` 1 条 —— 既有用例 `LetInInTheOrderTheyAskedFor` 守着
  「按先来后到放进来」，与 jsr166 这条问的是同一件事。

**2026-10-24 补上那 28 条多线程场景**：这 28 条是

- `testInterruptible_*` 的 5 个问法 × 公平/不公平（10）；
- `testReleaseAcquireDifferentThreads_*` 的 7 个问法 × 公平/不公平（14）；
- `testHasQueuedThreads` 与 `testGetQueueLength` × 公平/不公平（4）。

做法不是加用例，而是把三个既有用例各扩成**公平的那一个也问一遍**，并把它们的形状补全：

| 用例 | 现在问到的 |
|---|---|
| `AnInterruptEndsEveryKindOfWaitThatMayBeEnded` | 四种可打断的取法 × 公平/不公平，打断发生在**等的时候**：答 IE、什么都没拿走、许可数不动 |
| `AnInterruptThatIsStandingEndsItBeforeItBegins`（新） | 同样五种取法（含 `tryAcquire(0 ms)`）× 公平/不公平，打断**已经站着**：答 IE、什么都没拿走；不可打断的那一个照旧拿走一个。这一条抓到一处缺陷，见 §6.32 |
| `WhatOneThreadHandsBackIsTakenByEveryKindOfWaiter` | 四种等待者同时被唤醒 × 公平/不公平，五个许可恰好被拿完 |
| `AThreadThatWaitsForAPermitIsCounted` | 公平/不公平各一遍，而且**两个等待者**：没人等时 0、来一个 1、来两个 2；打断带走一个 → 1（`HasQueuedThreads` 仍答真）；还回一个 → 0 |

`testGetQueuedThreads*` 仍是 2 条不适用（`ISemaphore` 上没有这个方法）。

变异 5 组，**4 红 1 等价**：摘掉新加的下界检查 → 红；摘掉 `Release` 那一头的
上界检查 → 红；`CanTake` 的 `mPermits < permits` 改成 `<=` → 红（要 0 个的那几行
原本答得成）；`DrainPermits` 不清零 → 红。等价的那一组是把公平的
`mServing == ticket` 改成一律答真：在票号这个做法下，「排在前面」只发生在
没有许可可拿的时候，许可一还回来排在最前的就拿走了，所以没有一个稳当的状态是
「有许可在走、同时还有人排在前面等着」—— 单线程问不出来，要写就得写一个靠时序
的用例，那不如不写。

### 4.15 `CyclicBarrierTest.java`（18 → 迁 15，不适用 3）

真值机 `/home/xilong/hd8t/tmp/jprobe/CB39.java` → `cb39.txt`，**36 行**；
`CyclicBarrierTest.WhatAJDKAnswersToCallAfterCall` 用同一套说法问 COMO 这一边，
**35 行**走进表里，另有 1 行单写（见下面那条差别）。**一个线程问完一行里的全部
事情**，所以没有一行在等别人 —— 两方（三方）的栅栏永远不会被等到，每一行都答得
出来。覆盖 `testConstructor1`、`testGetParties`、`testSingleParty`、
`testTwoParties`、`testAwait3_TimeoutException`、
`testAwait4_Timeout_BrokenBarrier`、`testAwait5_Timeout_BrokenBarrier`、
`testReset_BrokenBarrier`、`testReset_NoBrokenBarrier`、`testReset_Leakage`、
`testResetWithoutBreakage`、`testResetAfterInterrupt`、
`testResetAfterTimeout`，以及 `testAwait1_Interrupted_BrokenBarrier` 与
`testAwait2_Interrupted_BrokenBarrier` 那两条（中断那两条是经 `AwaitInterruptibly`
问的，理由见本节末）。

不适用 3 条：`testConstructor2`、`testBarrierAction`、
`testResetAfterCommandException` —— 都要 java 那个「交进去、每轮跑一次」的东西，
`ICyclicBarrier` 问不了（CDL 里写明为什么没有它）。

**修掉三处缺陷**（§6.5）。变异 **10 组全部转红**
（`/home/xilong/hd8t/tmp/mut39.py`，每组 `make -j16 libcore` 后跑这个二进制；
其中一组的症状是「跑不完」，因为它造的正是那个没有尽头的等待）：比没有还少的
时间被等了下去、断掉一轮没把计数送回开头、先答中断再答断没断、问「几个在等」
答成「几个还没来」、没人要来也能造出来、来的次序多给一个、下一轮不从开头数、
「修好如初」不另起一轮、问断没断一律答没断、最后到的那个不通知任何人。

**一处不是缺陷、记为差别的**：`ICyclicBarrier::Await` 照 CDL 写的那样「等的
时候不让别的事把它带走 —— 中断记住、继续等」，而 java 的 `await` 是会抛
InterruptedException 的（真值 `n:1;i;a;ic` → `-,-,!InterruptedException,false`）。
java 那个 `await` 在这里的对应物是 `AwaitInterruptibly`，CDL 上明写着。所以那一行
不进表，单写成一例 `WhatAnInterruptIsAskedOfAWaitThatCannotBeEnded`：另一条线程
在两方的栅栏上等着，打断它 —— 它不回来、栅栏也没断、中断还在它身上；然后这一边
自己去到栅栏，两个才一起走。

### 4.16 `CountDownLatchTest.java` 与 `ExchangerTest.java`（9 → 9，6 → 6）

真值机 `/home/xilong/hd8t/tmp/jprobe/CD40.java` → `cd40.txt`，**33 行**；
`CountDownLatchTest.WhatAJDKAnswersToCallAfterCall` 用同一套说法问这一边，**31 行**
走进表里（2 行单写：java 的 `await` 是会被中断打断的，这里的对应物是
`AwaitInterruptibly`，CDL 上明写 —— 与 §4.15 末那条差别是同一条）。一个线程问完
一行里的全部事情，所以还握着东西的门闩只会被「带着时间」地问。覆盖
`testConstructor`、`testCountDown`、`testAwait`、`testAwait_Timeout`、
`testAwait_Interrupt`。`CExchanger` 只有 6 条 jsr166 方法，既有 7 例里**原本漏了两条中断的**
（`testExchange_InterruptedException` / `testTimedExchange_InterruptedException`，
2026-10-24 补上，见文末），其余
本轮只补了负时间那一问。

**这两处与 `CCyclicBarrier` 是同一族缺陷**（§6.5 / §6.6）：它们的 CDL 都写着
「不是正数的时间不是错也不等：当场问一次」，实现却只有 `0 == nanos` 才当「问一次」，
于是**比没有还少的时间落进「一直等」那一支**。三个类一起改，改法一样 —— 把
「给了时间」与「等多久」分成两个参数。

### 4.17 `ReentrantLockTest.java`（130 → 迁 34，不适用 22）

**48 条 distinct 重算完（2026-10-24；旧记「34 覆盖 + 22 不适用 = 56」不成立）**：

- **正文点名讨论过 35 条**；
- **不适用 7 条**：`testGetWaitingThreads` 与其 `IAE` / `IMSE` / `NPE` 三个异常变体（这一边的
  `ILock` 上没有 `GetWaitingThreads`，只有 `GetWaitQueueLength`），以及 `testAwaitUntil_Timeout`、
  `testInterruptible_awaitUntil`、`testSignalAll_awaitUntil`（`ICondition` 上没有 `AwaitUntil`）；
- **2026-10-24 补上的 3 条**（`HandingBackWakesEveryKindOfWaiterOnThatCondition` 一个用例）：
  `testSignalAll_await`、`testSignalAll_awaitNanos`、`testSignalAll_awaitTimed` —— 三种等待者
  （无时限 / `AwaitNanos` / 带时限 `Await`）各一条线程，`SignalAll` 之后全部返回、带时限那条
  `signalled` 为 true、`GetWaitQueueLength` 在锁内问得 0；
- **2026-10-24 补上的 3 条**（`TheLengthOfAWaitQueueIsRefusedTheWayJavaRefusesIt`）：
  `testGetWaitQueueLengthNPE`（传 null → NPE）、`...IAE`（拿别人锁的 Condition → IAE）、
  `...IMSE`（自己锁的 Condition 但没持锁 → IMSE）—— 三种拒绝的顺序与 java 一致
  （NPE 先于 IAE，IAE 先于 IMSE），持锁时答 0。


真值机 `/home/xilong/hd8t/tmp/jprobe/RL41.java` → `rl41.txt`，**67 行**；
`ReentrantLockTest.WhatJavaAnswersToEachOfTheseQuestions` 用同一套说法问这一边，
**61 行**走进表里。丢掉的 6 行：2 行是 `awaitUninterruptibly` 那种「一直等到有人来
叫它」的问法（一个线程问不下去，改成下面那条多线程用例去问），4 行是
`awaitNanos` 交回「还剩多少纳秒」的那些（一个数两次跑不一样，没法写进表；既有
用例 `WaitingForAStretchOfTimeRunsOut` 问的是同一件事的另一面 —— 时间到了就是个
不大于零的数）。

一个线程问完一行里的全部事情，所以**凡是要等别的线程的都没有进表**，另写三例：

- `WhetherAThreadIsWaitingIsAnsweredOfThatThread` —— `hasQueuedThread`（java 有而
  这一边本来没有，本轮补进 `ILock`，见 §6.7）：一条线程正等着拿锁，问它答真、问
  握着锁的自己答假、问「什么都没有」答 `NullPointerException`；
- `AnInterruptWakesTheThreadThatWaits` —— 等着的那条被中断，`await` 答
  `InterruptedException`，**锁按等之前握着的次数拿回来**（握了两次，醒了还是两次）；
- `AWaitThatMayNotBeInterruptedGoesOnUntilItIsSignalled` —— `awaitUninterruptibly`
  不理中断，只有 `signal` 叫得醒它。

补了一例 `WhatIsAskedAboutAConditionOfAnotherLockIsRefused`，守住 `hasWaiters`
与 `getWaitQueueLength` 的三族拒答：`NullPointerException`（什么都没有）、
`IllegalArgumentException`（另一把锁的条件）、`IllegalMonitorStateException`
（自己没握着这把锁）—— 顺序照 java：先看条件，再看谁握着锁。

「已迁移方法」这 34 条是这么数的：按去重后的方法名族（`testLock` 与
`testLock_fair` 算一条），覆盖 `testConstructor`、`testLock`、`testGetHoldCount`、
`testTryLock`、`testTryLockWhenLocked`、`testTryLock_Timeout`、
`testTryLock_Interruptible`、`testLockInterruptibly`、`testUnlock_IMSE`、
`testIsLocked`、`testHasQueuedThreads`、`testHasQueuedThread`、
`testHasQueuedThreadNPE`、`testGetQueueLength`、`testHasWaiters`、
`testHasWaitersNPE`、`testHasWaitersIAE`、`testHasWaitersIMSE`、
`testGetWaitQueueLength` 与它的 `NPE`/`IAE`/`IMSE` 三族、`testAwait`、
`testAwait_IMSE`、`testAwaitLockCount`、`testAwait_Timeout`、
`testAwaitNanos_Timeout`、`testAwaitUninterruptibly`、`testSignalAll`、
`testSignal_IMSE`、`testInterruptible_await`、`testInterruptible_awaitNanos`、
`testInterruptible_awaitTimed`、`testNewCondition`、`testGetQueuedThreads`、
`testSignalWakesFifo`（后两条只有既有用例守着一部分）。

**不迁的 22 条**（都在 §4.17 这一段的末尾记下原因，不是缺陷）：
`getWaitingThreads` 及它的 `IAE`/`IMSE`/`NPE` 三族（java 把等着的人交回一个
`Collection`，`ILock` 上没有这个问法）、`testSerialization`（没有序列化）、
`testToString`（java 的 `toString` 里写着 `[Unlocked]`，这一边的 `Object::ToString`
是另一回事）、以及三条 `awaitUntil` 相关（`ICondition` 上没有按 `Date` 等到某一刻
的那一个）。

### 4.18 `ReentrantReadWriteLockTest.java`（197 → 迁 47，不适用 19）

**71 条 distinct 归类（2026-10-24；旧记「47 覆盖 + 19 不适用 = 66」两个数都不对）**：
正文点名讨论过 **37 条**，其余 **34 条**按名字能分成八组，都没写用例：

| 组 | 条数 | 组里有什么 | 判 |
|---|---:|---|---|
| 写锁 Condition 的等待 | 9 | `testAwaitLockCount`、`testAwait_Timeout`、`testAwait_IMSE`、`testAwaitUntil_Timeout`、`testInterruptible_awaitNanos`/`_awaitTimed`/`_awaitUntil`、`testSignalAll_awaitTimed`/`_awaitUntil` | **可对位**（这一边有写锁造的 Condition） |
| `GetWaitingThreads` 一族 | 4 | `testGetWaitingThreads` 与其 `IAE`/`IMSE`/`NPE` | **不适用**（`ILock` 上没有 `GetWaitingThreads`，只有 `GetWaitQueueLength`） |
| `GetWaitQueueLength` 的三种拒绝 | 3 | `...IAE`/`IMSE`/`NPE` | **可对位**（读读锁那边已有同形成例） |
| `HasWaiters` 的三种拒绝 | 3 | `...IAE`/`IMSE`/`NPE` | **可对位** |
| 读锁在写锁之下 | 7 | `testReadAfterWriteLock`、`testReadHoldingWriteLock2`/`3`、`testReadLockInterruptibly_Interruptible`、`testReadTryLockWhenLocked`、`testReadTryLock_Interruptible`、`testReadLockToString` | **可对位**（最后一条要 `ToString`，见下一行） |
| `TryLock` 的写侧 | 5 | `testWriteTryLockWhenLocked`、`...WhenReadLocked`、`..._Interruptible`、`..._Timeout`、`testWriteLockInterruptibly_Interruptible` | **可对位** |
| `ToString` | 2 | `testToString`、`testWriteLockToString` | **不适用**（这一边的锁没有把对象变成字符串的方法） |
| 空指针 | 1 | `testHasQueuedThreadNPE` | **可对位** |

也就是：37 点名 + **6 条不适用**（`GetWaitingThreads` 四条 + `ToString` 两条）+ **28 条可对位**。

**2026-10-24 从这 28 条里补上的 9 条**（两个用例）：

| 用例（`testReadWriteLock`） | 覆盖 |
|---|---|
| `AThreadHoldingTheWriteLockMayAlsoTakeItForReading` | `testReadAfterWriteLock`、`testReadHoldingWriteLock2`、`testReadHoldingWriteLock3`（持写时取读：读计数 +1、本线程读持有 +1、放掉写后仍持读） |
| `WhatCannotBeTakenWhileSomebodyElseHoldsItForWriting` | `testWriteTryLockWhenLocked`、`testWriteTryLock_Timeout`、`testWriteLockInterruptibly_Interruptible`、`testReadTryLockWhenLocked`、`testReadTryLock_Interruptible`、`testReadLockInterruptibly_Interruptible`（别人写着时：一次问答 false、带时限等满后答 false、可中断的等被打断答 IE 且什么都没拿走） |

**再核一遍接口，又有 8 条落到「不适用」**：`IReadWriteLock` 上**没有** `GetWaitingThreads`、
`HasWaiters`、`GetWaitQueueLength`、`HasQueuedThread` 这些（java 的 `ReentrantReadWriteLock` 有，
这一边的接口没有），所以 `GetWaitQueueLength` 三种拒绝、`HasWaiters` 三种拒绝、`HasQueuedThreadNPE`
共 **7 条**不适用；再加上 `testReadLockToString`（`ToString` 那条已归不适用，它同理）。

**再补一个用例（写锁的 Condition）**：`TheWriteLockRefusesToWaitAndHandsBackProperly` —— 不持写锁时 `Await()` 答 IMSE；持锁时带时限的 `Await` 等满后答「没被 signal」；`SignalAll` 能唤醒带时限的等待者并让它答「被 signal」。覆盖 `testAwait_IMSE`、`testAwait_Timeout`、`testSignalAll_awaitTimed` **3 条**；`AwaitUntil` 的那 3 条（`testAwaitUntil_Timeout`、`testInterruptible_awaitUntil`、`testSignalAll_awaitUntil`）因 `ICondition` 上没有 `AwaitUntil` 而改判**不适用**。
**再补一个用例（写侧的拒绝与中断）**：`WhatTheWriteSideRefusesAndWhatAnInterruptEnds` —— 持读锁时 `TryLock(write)` 答 false；等写锁的 `TryLock(5s)` 被打断答 IE 且什么都没拿走；`AwaitNanos(5s)` 与 `Await(5s)` 的等待者被打断也答 IE（条件是**它们自己先取锁**再等，否则答 IMSE —— 第一版就是漏了这一步，两个 kind 拿到 IMSE 而不是 IE）。覆盖 `testWriteTryLockWhenReadLocked`、`testWriteTryLock_Interruptible`、`testInterruptible_awaitNanos`、`testInterruptible_awaitTimed` **4 条**。

**最后一条（`testAwaitLockCount`）也补了**：`WhatIsHeldIsLetGoOfWhollyWhileWaitingAndComesBackAsItWas` —— 一条线程把写锁拿两次（持有数 1、2），`Await()` 期间**别人看这把锁是「没被写着」**，醒来后持有数仍是 2，两次 `Unlock` 之后归 0。

于是 71 条的最终归属：**54 对位 + 17 不适用**，每条都有出处。


真值机 `/home/xilong/hd8t/tmp/jprobe/RR42.java` → `rr42.txt`，**75 行**，
`ReentrantReadWriteLockTest.WhatJavaAnswersToEachOfTheseQuestions` 用同一套说法问这一边，
**75 行**全部走进表里 —— 一行都没丢：凡是要等别的线程的都没有写进探针（`r:l;w:l` 那种
「拿着读锁去拿写锁」会等到永远，java 也一样），「多少人在等」这一问因此只在别的线程来等它
时才有意义，另写用例去问。

三个视角，与 java 那里的三个东西一一对应：`p:` 问那一对本身、`r:` 问拿来读的那把、
`w:` 问拿来写的那把；`x:` 另造一对，用来问「另一对的条件」该答什么。

**java 那边把四问放在一对上而不放在两把锁上**：`ReentrantReadWriteLock.ReadLock` 没有
`isLocked` / `getHoldCount` / `hasWaiters` / `getWaitQueueLength` / `hasQueuedThread`，
`WriteLock` 也没有后面三问 —— 它们是 `ReentrantReadWriteLock` 自己的方法。所以表里的
`w:il` / `w:hw` / `w:wq` / `w:hqt` 在 java 那一侧是由**一对**回答的（同一件事被问，不是
另一件事）。读锁那把连这些都没有，不进表，改由下面那条多线程用例对着一对来问。

一个线程问不完的，另写三例：

- `WhetherAThreadIsWaitingIsAnsweredOfThatThread` —— 一条线程等着拿写锁，问它答真、
  问握着锁的自己答假、问「什么都没有」答 `NullPointerException`；
- `AFairOneIsHandedOverInTheOrderItWasAskedFor` —— 公平那一对按先来后到把写锁交出去
  （这正是它为什么要「公平」）；
- `WhatTheLockThatIsReadWithSaysOfItself` —— 读锁那把说的关于自己的话（`IsLocked`、
  `GetHoldCount`、两问一律 `IllegalArgumentException` 因为它造不出条件）对着一对说的
  同一件事来问：**这一条没有 java 真值可参照**（java 的 `ReadLock` 根本没这几个问法），
  它守的是「两把锁与一对说的必须是同一件事」。

「已迁移方法」这 47 条是这么数的：按去重后的方法名族（`testLock` 与 `testLock_fair`
算一条），覆盖 `testConstructor`、`testLock`、`testTryLockWhenReadLocked`、
`testWriteTryLock` 与它的 `_Timeout` / `_Interruptible`、`testReadTryLock_Timeout` /
`_Interruptible` / `WhenLocked`、`testWriteLockInterruptibly` 与它的 `_Interruptible`、
`testReadLockInterruptibly` 与它的 `_Interruptible`、`testWriteUnlock_IMSE`、
`testReadUnlock_IMSE`、`testGetHoldCount`、`testGetReadHoldCount`、
`testGetWriteHoldCount`、`testGetQueueLength`、`testHasQueuedThreads`、
`testHasQueuedThread` 与它的 `NPE`、`testHasWaiters` 与它的 `NPE`/`IAE`/`IMSE` 三族、
`testGetWaitQueueLength` 与它的 `NPE`/`IAE`/`IMSE` 三族、`testAwait` 与它的 `_IMSE` /
`LockCount` / `_Timeout`、`testAwaitNanos_Timeout`、`testInterruptible_await` /
`_awaitNanos` / `_awaitTimed`、`testSignalAll`、`testSignal_IMSE`、
`testSignalAll_IMSE`、`testReadHoldingWriteLock`（可以往下走）、
`testWriteAfterReadLock` 与 `testWriteAfterMultipleReadLocks`（不可以往上走）、
`testMultipleReadLocks`、`testReaderWriterReaderFairFifo`。

**不迁的 19 条**（不是缺陷）：`getWaitingThreads` 及它的 `IAE`/`IMSE`/`NPE` 三族（java
把等着的人交回一个 `Collection`，`ILock` 上没有这个问法）、`testSerialization`、
三个 `toString`（java 的 `toString` 里写着读锁与写锁各被拿了多少次，这一边的
`Object::ToString` 是另一回事）、三条 `awaitUntil`（`ICondition` 上没有按 `Date` 等到
某一刻的那一个）、`testGetQueuedThreads`（同样是 `Collection`）、
`testSignalAll_awaitNanos`、`testSignalWakesFifo`、`testReadTryLockBarging`、
`testWriteHoldingWriteLock4`、`testAwaitUninterruptibly`。

### 4.19 `StampedLockTest.java`（42 → 迁 40，不适用 2）

真值机 `/home/xilong/hd8t/tmp/jprobe/SL43.java` → `sl43.txt`，**81 行**，
`StampedLockTest.WhatJavaAnswersToEachOfTheseQuestions` 用同一套说法问这一边，
**81 行**全部走进表里 —— 一行都没丢：凡是要等别的线程的都没有写进探针（拿着它再去拿它会
等到永远，java 也一样，这一类只有两个办法：带时间地问，或者先中断自己再去问）。

**一个 stamp 是一个两次跑不一样的数字，所以表里一个也不写**：写成 `0`（什么都没拿到，
失败就是这么长的）或 `-`（拿到了什么）。「到底是哪一种」由接着问的那几句说（拿到之后
`iw` 该答真），不靠 stamp 自己。它存在三个位置里，按编号接着问：`wl:1` 存到 1 号位，
`uw:1` 拿 1 号位那个去放开，`cw:1` 拿 1 号位那个去换一种拿法并把换来的放回 1 号位。

三个视角：`n` 造一把；不带前缀的问这把锁自己；`rlv:` / `wrv:` 问它交出的那一对
（`rw` 之后才有的那两把）。

**两条 java 的事实值得单独记**（它们与 §4.18 那一对锁正好相反，写这类测试别想当然）：
**StampedLock 允许往上走** —— 拿着读锁去 `tryConvertToWriteLock`，只要这会儿只有它一个
读者，就换成写锁（`n;rl:1;cw:1;iw` → `-,-,-,true`）；而 `ReentrantReadWriteLock` 一律不
许。**乐观读只关心写锁位** —— 拿到乐观 stamp 之后别人拿**读**锁，它照样算数
（`n;to:1;rl:2;v:1` → 真）；别人拿**写**锁（哪怕已经放开），它就不算数了
（`n;to:1;wl:2;v:1;uw:2;v:1` → 假、假）。

**两把视图上的 `IsLocked` 在 java 那边没有对应问法**（`StampedLock` 的视图上根本没有
`isLocked`），表里拿锁自己的 `IsReadLocked` / `IsWriteLocked` 当同一个问题的回答。

一个线程问不完的，另写两例：

- `WhetherAThreadIsWaitingIsAskedOfTheTwoLocksItHandsOut` —— 一条线程等着拿那一对里写
  的那把，问它答真（**两把都答真，它们是同一把锁的那一对**）、问握着的自己答假、
  问「什么都没有」答 `NullPointerException`；
- `WhatTheTwoLocksItHandsOutSayOfWaitingAndOfHowMuchIsHeld` —— 我拿两次、别的一条线程
  也拿着时，「本线程拿着几回」仍是 2 而「一共几回」是 3；两把视图一律答
  `IllegalArgumentException`（这把锁一个条件也造不出，所以**任何**条件都不是它的）。
  这两问与 `IsHeldByCurrentThread` 在 java 的 `StampedLock` 上**一个对应物都没有**，它们
  守的是「两把视图与这把锁自己说的必须是同一件事」。

**不迁的 2 条**：`testSerialization`、`testToString`（java 的 `toString` 里写着锁此刻的
状态文字，这一边的 `Object::ToString` 是另一回事）。

### 4.20 `LinkedBlockingDequeTest.java`（99 → 迁 74，不适用 25）

真值机 `/home/xilong/hd8t/tmp/jprobe/LBD44.java` → `lbd44.txt`，**81 行**，
`LinkedBlockingDequeTest.WhatJavaAnswersToEachOfTheseQuestions` 用同一套说法问这一边，
**81 行**全部走进表里 —— 一行都没丢。凡是要等的都没有写进探针：等着腾出地方的问法只在
**有地方**的时候问、带时间地问、或者先中断自己再去问；等着有东西的问法也一样。

**两处探针自己写错、一眼像实现错的地方**（都白跑一轮）：`n;t;tf;tl` 里空 deque 去 `take`
等到永远（改成先放两个进去再问）；`n;i;tf;ic;tl;ic` 里 **`InterruptedException` 会把中断
标志清掉**，所以同一条 spec 里第二个 `take` 又会等到永远（每条 spec 只问一次）。

**元素写成数字，`z` 是「什么都没有」** —— 这个 deque 一个 null 也不收，值得给它一个字母。
出来的东西：数字是它，`~` 是「没有」，`-` 是「问了、什么也不答」，`!名字` 是被拒。

**三条 java 的事实值得单独记**（都不是想当然能写对的）：(1) **`remove(null)` 答 false 而
不是 NPE**，只有往里放的那些才拒 null（`contains(null)` 也答 false）；(2) **`add` 是加在
尾上**（`Queue.add` 的规矩），满的时候答 `IllegalStateException`，而 `offer` 答 false；
(3) **无界的那个 `remainingCapacity` 答 2147483647**，不是「容量减去装着的」。

两个线程才问得出的，另写两例（java 那两条的期望值不是能打进表里的东西，守的是契约）：

- `AWalkOverItWhileOthersPutInAndTakeOutIsNotBroken` —— 两条线程从两头边放边取，主线程
  反复走一遍：走从不失败（java 明说它的迭代器是 **weakly consistent**，从不因为别人改动
  而答 `ConcurrentModificationException`），走到的每一个都是放进去的那些；
- `WhatIsAskedOfOneWhileAThreadWaitsForRoom` —— 一条线程等着腾出地方时，问个数、问还剩
  多少地方、问在不在、问头尾、问整条、带时间去放，**没有一个被它挡住**，且带时间那个答
  false（不抢在等得更久的那条前面）；腾出地方之后等的那条立刻拿到。

**不迁的 25 条**：四个 `addAll*`（`ICollection::AddAll` 这一边没有对应物）、`clear`、
`containsAll`/`removeAll`/`retainAll`（同上）、两个迭代器的 `remove`（这一边的走法是
「当时那一眼」的快照，从它身上取东西没有意思）、`drainToWithActivePut`、`emptyFull`、
两个 `*InExecutor`（要 `Executor`）、`putFirstNull`/`putLastNull`、`serialization`、
两个 `toArray(T[])`（`ICollection` 上没有「往我给你的这支数组里填」）、`toString`、
`timedOfferFirst`/`timedOfferLast`、两个「带时间的 poll 与另一头的 offer 对上」、
`blockingPutFirst`。

### 4.21 `DelayQueueTest.java`（45 → 迁 33，不适用 12）

真值机 `/home/xilong/hd8t/tmp/jprobe/DQ45.java` → `dq45.txt`，**62 行**，
`CDelayQueueTest.WhatJavaAnswersToEachOfTheseQuestions` 用同一套说法问这一边，
**62 行**全部走进表里 —— 一行都没丢。凡是要等的都没有写进探针：等着东西到期的问法只在
**已经到期**的时候问、带时间地问、或者先中断自己再去问。

**这张表自己的一处难处**：放进去的东西要由队列反过来问它「什么时候到期」与「和另一个是不是
同一个」，所以两边各写了一个小类，**按它带的那个数字判等、只按到期时刻排序**。也因此表里有
一条规矩：**两个东西绝不在同一个时刻到期** —— 那种次序谁也说不准。

**「放进去」的操作编码带两个数字**（`o:3:50` = 数字 3、50 毫秒后到期），所以取参数不能一律
按「最后一个冒号之后」取，也不能写死标签的长度（`o:` 两个字母、`pu:` 三个）—— **本批第一条
假故障就是这么来的：整张表里放进去的东西全成了数字 0**。

**三条 java 的事实值得单独记**（都不是想当然能写对的）：(1) **`peek()` 答的是「下一个要到期的」
那一个，不管它到没到期** —— `poll()` 才只答已经到期的；(2) **`size()`、`toArray()`、`iterator()`
都把还没到期的算在内，而 `drainTo` 只抽已经到期的**；(3) **`poll()` 完全不管中断**，而 `take()`
与 `poll(时间)` 是「进门先问中断」—— 队列里明明有已经到期的东西也照样答
`InterruptedException`（java 那两处是 `lock.lockInterruptibly()`，`poll()` 是 `lock.lock()`）。

**真值侧用 `isInterrupted()`（不把中断标志清掉），这一边就得用 `IThread::IsInterrupted()`** ——
`Thread::Interrupted()` 是**清标志**的那一问，表里 `ic` 问两次时第二次会答假，一眼像实现错了
（第四十一批那张表里 `ic` 都排在最后，所以当时看不出来）。

两个线程才问得出的另写一例（`EachOfSeveralThreadsWaitingIsGivenOneOfItsOwn`）：四条线程等在
一个空队列上，放进四个已经到期的东西，**每条各拿到一个** —— 唤醒丢了一条就有人永远等下去。

**不迁的 12 条**：三个 `addAll*`（`ICollection::AddAll` 这一边没有对应物）、`containsAll`、
`removeAll`、`retainAll`（同上）、`iteratorRemove`（这一边的走法是「当时那一眼」的快照）、
`drainToWithActivePut`、`pollInExecutor`（要 `Executor`）、两个 `toArray(T[])`（`ICollection`
上没有「往我给你的这支数组里填」）、`toString`。

### 4.22 `PriorityBlockingQueueTest.java`（45 → 迁 31，不适用 14）

真值机 `/home/xilong/hd8t/tmp/jprobe/PBQ46.java` → `pbq46.txt`，**67 行**，
`PriorityBlockingQueueTest.WhatJavaAnswersToEachOfTheseQuestions` 用同一套说法问这一边，
**67 行**全部走进表里 —— 一行都没丢。凡是要等的都没有写进探针：它装多少都不必等地方，而等着
东西进来的问法只在**已经有东西**的时候问、带时间地问、或者先中断自己再去问。

**本批抓到的缺陷（一处，改前 67 行里 3 行红，改后 67/67）**：**「照一个集合造出来的那个」不是
「逐个放进去」造出来的那个**。java 的 `PriorityBlockingQueue(Collection)` 是把整个集合**原样
摆进数组**、再 `heapify()`（从 `n/2 - 1` 往下逐个下滤）；这一边的 `Constructor(ICollection*)`
是**逐个 `LetIn`**（逐个上滤）。两者堆顶一样，但**数组里摆的次序不一样** —— 真值里
`nc:5,4,3,2,1` 的 `toArray()` 是 `1 2 3 5 4`，这一边改前答 `1 2 4 5 3`；九个元素那一行差别
更大（`1 2 3 6 5 4 7 8 9` 对 `1 2 4 3 7 8 5 9 6`）。改法就是照 java 走：整批摆进去，再从中间
往下 `SiftDown`。**只有 `toArray()` / `iterator()` 才看得出这个差别** —— 逐个取出来的次序两
边一直是对的，所以既有 12 例一次都没红。

**一条被真值否掉的猜想（值得记，我预判错了）**：我以为 java 往**空**队列放一个「说不出自己在
哪儿」的东西会收下（它的 `siftUpComparable` 在下标 0 时循环一步不走），实际它**照样答
`ClassCastException`** —— 因为 `siftUpComparable` 的头一句就是 `(Comparable<? super T>) x`
那个强转，跟下标没关系。这一边放进去之前先比一次，答的也是 `ClassCastException`，**两边一致**，
不是缺陷。

**三条 java 的事实**：`remainingCapacity()` 恒 2147483647；**`poll()` 完全不管中断**，而
`take()` 与 `poll(时间)` 是「进门先问中断」（队列里明明有东西也照样答 `InterruptedException`）；
**构造器带集合**时集合本身是 null 答 `NullPointerException`。另外 **`new PriorityBlockingQueue(0)`
java 答 `IllegalArgumentException`** —— 这一边没有「带着初始容量造」的构造器，那三行没有对应物，
没有进表。

**两个测试自己的坑**：(1) 探针里 `n;on:sz` 少写一个分号，整步成了 `on:sz`（不是 `on` 加 `sz`），
症状是那三行答 `!UnknownStep`；**真值侧用 `isInterrupted()`（不清标志），这一边就得用
`IThread::IsInterrupted()`** —— `Thread::Interrupted()` 是**清标志**的那一问。(2) **改完实现只
`make libcore` 不够，测试二进制要重编**（我拿旧二进制跑了一轮，看见的还是旧表里那三行）。

两个线程才问得出的另写一例（`EachOfSeveralThreadsWaitingIsGivenOneOfItsOwn`）：四条线程等在
一个空队列上，放进四个东西，**每条各拿到一个** —— 唤醒丢了一条就有人永远等下去。

**不迁的 14 条**：三个 `addAll*`、`containsAll`、`removeAll`、`retainAll`（`ICollection`
这一边没有对应物）、`constructor2`/`constructor7`（要「带着初始容量造」与比较器，同上）、
`drainToWithActivePut`、`pollInExecutor`（要 `Executor`）、`serialization`（`ISerializable`
未接）、两个 `toArray(T[])`（`ICollection` 上没有「往我给你的这支数组里填」）、`toString`。

### 4.23 `CopyOnWriteArrayListTest.java`（50 → 迁 32，不适用 18）

真值机 `/home/xilong/hd8t/tmp/jprobe/COWAL47.java` → `cowal47.txt`，**76 行**，
`CopyOnWriteTest.WhatJavaAnswersToEachOfTheseQuestions` 用同一套说法问这一边，**76 行**全部走进
表里 —— 一行都没丢。这个类**从不等**，所以表里什么都敢问；它还有一处别处没有的语义：**走一遍
是照「问走法的那一刻」的一份拷贝走的**，这一边的实现正是 `GetIterator` 时拷一份，逐条对上。

**本批抓到的缺陷（一处，改前 76 行里 1 行红，改后 76/76）**：**「往一个说到头之外的地方放一整
批东西」先答的是「这批是空的」，而不是「那个地方说到头之外」**。`AddAll(index, c, changed)` 先判
`things.empty()` 后查 `index` 越界；java 的 `addAll(int, Collection)` 在 `synchronized` 块里**先
`if (index > len || index < 0) throw`**，然后才 `if (cs.length == 0) return false`。所以
`addAll(5, 空集合)` java 答 `IndexOutOfBoundsException`，这一边改前答 `false`。改法就是把越界那一
句挪到「空则答 false」**之前**（一处）。**只有「下标越界 + 集合为空」这一个组合才看得出来** ——
既有 9 例一次都没红。

**一处记下来不算缺陷的名字差别**：java 说**两种**「说到头之外」的名字 —— `get` / `set` /
`remove(int)` 答 `ArrayIndexOutOfBoundsException`，`add(int, e)` / `addAll(int, c)` 答
`IndexOutOfBoundsException`；而这一边一律答 `IndexOutOfBoundsException`。**前者是后者的子类**，
拒的是同一件事，所以生成器把期望里那两种名字并成一种再比（不是把实现改成说两种）。

**几条 java 的事实（写同类测试会再用）**：**`addIfAbsent` / `addAllAbsent` 里「没有」也算一个
东西** —— 放过一个 `null` 之后再放就答 false，两个「没有」彼此相同；**`addAll` 对空集合答 false
且一个不动**，`addAllAbsent` 答的是**放进去的个数**（不是对错）；**`removeAll` 与 `retainAll`
对空集合**分别是「一个不动」与「全部拿走」；**往里放的那些不拒 `null`，但集合参数是 `null` 一律
`NullPointerException`**（`addAll` / `addAllAbsent` / `removeAll` / `retainAll` / `containsAll`
五个，加上构造器）；**走法上的 `remove()` 答 `UnsupportedOperationException`**（空列表上这一边与
java 都还没走到那一问，答的是「没有下一个」）。

**两个测试自己的坑**：(1) **`ir` 这一问被拒时不能先把它交出来的那个写下来** —— java 那边一步之内
`next()` 拿到东西再 `remove()` 抛出来，整步只答 `!UnsupportedOperationException`；我第一版先把东
西写上去再写异常，多出一列。(2) **`new CopyOnWriteArrayList(null)` 在 java 里是歧义的**（两个构造
器都收 null），真值机里要写成 `(Collection<Object>) null`。

**没有补多线程用例（如实）**：既有的 `ManyThreadsChangingItAtOnceLoseNothing` 与
`WalkingItWhileOthersChangeItIsNeverDisturbed` 两条已经把「多线程改不丢东西」与「改着的时候走一
遍从不出错」这两件事钉住了，本批没有重复。

**不迁的 18 条**：`clone`（`ICloneable` 未接）、`constructor3`（照一支数组造，这一边没有）、
`equals`（接口上没有）、`indexOf2` / `lastIndexOf2`（要 `indexOf(o, from)` 那种带起点的，这一边的
`IndexOf` / `LastIndexOf` 没有起点参数）、四个 `listIterator*`（没有这个走法）、`serialization`
（`ISerializable` 未接）、四个 `subList*`（没有 `SubList`）、三个 `toArray*`（`ICopyOnWriteArrayList`
上没有）、`toString`。

### 4.24 `CopyOnWriteArraySetTest.java`（23 → 迁 17，不适用 6）

真值机 `/home/xilong/hd8t/tmp/jprobe/COWAS48.java` → `cowas48.txt`，**51 行**，
`CopyOnWriteTest.WhatJavaAnswersToEachOfTheseQuestionsOfASet` 用同一套说法问这一边，**51 行**全部
走进表里 —— 一行都没丢，**逐条相同，没抓到缺陷**。这个 set 从不等，所以表里什么都敢问。

**它是「一张单子」上的那一层**：`Add` 就是底下那个 list 的 `AddIfAbsent`，`AddAll` 就是
`AddAllAbsent` 且答的是「有没有真的放进去」（不是放进去几个），其余九个方法一律转过去。java 的
`CopyOnWriteArraySet` 正是这么写的，所以两边逐条对上。**一处写法不同而无差别**：java 的
`CopyOnWriteArraySet(Collection)` 对「拿来的是不是又一个 CopyOnWriteArraySet」另走一支（直接把它
那张单子拿来），这一边一律 `AddAll`；两者留下的东西一样（都是去重保序），真值上看不出分别。

**几条 java 的事实（写同类测试会再用）**：**「没有」在 set 里也算一个东西** —— `add(null)` 答
true，再 `add(null)` 答 false，`contains(null)` 答 true，`remove(null)` 答 true；**`addAll` 对空
集合答 false 且一个不动**；**`retainAll` 对空集合是「全部拿走」**（答 true、size 归 0），而
`removeAll` 对空集合是「一个不动」（答 false）；**集合参数是 `null` 一律
`NullPointerException`**（`addAll` / `removeAll` / `retainAll` / `containsAll` 四个，加上构造器 ——
java 那一边是 `c.getClass()` 抛的，这一边是明写的一句，回答一样）；**走法上的 `remove()` 答
`UnsupportedOperationException`**（空 set 上两边都还没走到那一问，答的是「没有下一个」）；**走法
照拷贝走**（问走法的那一刻之后再改，走法看不见）。

**一处记下来**：真值里 `nn`（拿一个「不是东西」的集合去造）连着两列都是 `!NullPointerException`
—— 第一列是造不出来，第二列是「没有 set 可问」；这一边的解释器照这个写（没有 set 时答 NPE），否则
是空指针解引用而不是断言红。

**补了一条多线程用例（自写，不是从 jsr166 搬的）**：`OnlyOneOfManyThreadsPuttingTheSameThingInIsToldItWentIn`
—— 8 条线程各把**同一个数**放进去 100 次，**「被告知放进去了」的次数必须恰为 1**、最终 size 恰为 1；
然后每条各自放**自己的**数（各 100 次），size 必须是 8（一个都不丢）。**这是这个 set 存在的全部理
由，而单线程的表一行也问不到它**。

**不迁的 6 条**：`equals`（接口上没有，默认是指针相等）、`serialization`（`ISerializable` 未接）、
三个 `toArray*`（`ICopyOnWriteArraySet` 上没有）、`toString`。

### 4.25 `ArrayBlockingQueueTest.java`（49 → 迁 41，不适用 8）

真值机 `/home/xilong/hd8t/tmp/jprobe/ABQ49.java` → `abq49.txt`，**75 行**里 **71 行**走进
`ArrayBlockingQueueTest.WhatJavaAnswersToEachOfTheseQuestions`（58 行里 4 行不进，见下）。**改前 71 行里
11 行红，既有 9 例一条都没红；改后 71/71。**

**一处真缺陷：走法上的「把它拿出来」被拒**（`BlockingQueue::Itr::Remove()` 答
`UnsupportedOperationException`）。java 的 `ArrayBlockingQueue.Itr.remove()` 是**真的把那个东西从队
列里拿掉**：真值 `n:3;a:1;a:2;ir;sz;it;rc` 是 `1,1,2,2`（交出 1、拿掉 1、还剩一个 2），`ir;ir` 连着拿
两个。改法：走法记住「刚交出去的那个在哪儿」，`Remove()` 把它从队列本身拿掉（并因此让出地方），
拿过了再拿答 `IllegalStateException`（java 一样）。

**同一处毛病的另一半：`RemoveAll` 与 `RetainAll` 答了真却一个不动**。`AbstractCollection` 那两个是
「走一遍 + 用走法拿掉」，走法一被拒，它们就只答得对「有没有该拿的」而拿不掉任何东西：真值
`n:3;a:1;a:2;ra:1;sz;it` 是 `true,1,2`（答真、拿掉了、剩一个），改前答 `true,2,1 2`。**修走法那一
处，这两族一起对上**，不必另改。

**一处差别记下来、本批没改**：**java 的走法是照队列本身走的，这一边是照「问走法那一刻的拷贝」走
的**。真值里 `ik`（存下走法）之后改队列再 `iw`：`ro:2;iw` java 答 `1 3`（照现在的队列走）、这一边
答 `1 2 3`；`a:3;iw` java 答 `1 2 3`、这一边答 `1 2`；`cl;iw` java 答 `1`（它在造走法那一刻就把第
一个取到手上了）、这一边答 `1 2`；只有 `ro:1;iw` 两边同形（都是 `1`）。**这 4 行没有进表。**
不改的理由：java 的 `Itr` 拿的是**环形数组的下标**（`takeIndex/putIndex` 稳定），这一边的队列是
`std::deque`，`pop_front` 之后下标就漂了，照搬只会对上这 4 行里的 2 行反而更不一致；而「走法是
weakly consistent（从不被拒）」这条契约这一边是满足的。**这是差别不是缺陷，谁以后要改就照上面那
4 行的真值改，别只改一半。**

**几条 java 事实（写同类测试会再用）**：**「满了」有两种说法** —— `add` 答
`IllegalStateException`（`AbstractQueue.add` 站在 `offer` 上）而 `offer` 答 false；**「空的」也是两
种** —— `poll()`/`peek()` 答「没有」而 `element()`/`remove()` 答 `NoSuchElementException`；
**`contains(null)` 与 `remove(null)` 答 false 而不是 NPE**（只有往里放的那几个才拒 null）；
**`remainingCapacity` 是真在算**（容量减装着几个，不是 `Integer.MAX_VALUE`）；**`addAll(自己)` 与
`drainTo(自己)` 答 IllegalArgumentException**、`drainTo(null)` 与 `addAll(null)` 答 NPE；
**`drainTo(c, 0)` 与负数都答 0 且一个不动**；**带时间的 offer/poll 进门先问中断**（队列里明明有东
西、明明有地方也照样答 InterruptedException），而不带时间的 `offer`/`poll` 完全不管中断；**容量为
0 或负数时造不出来**（`IllegalArgumentException`）。

**补了一条多线程用例（自写，不是从 jsr166 搬的）**：
`WhatTakingOutByWayOfTheWalkDoesToAThreadThatWaitsForRoom` —— 容量为 2 的队列装满，一条线程等着放
第三个，主线程用**走法**拿掉一个，等的那条必须被叫醒把东西放进去（改前两条断言都红，且要等到
5 秒的 Join 才回）。**表里一行也问不到「等地方的那条有没有被叫醒」。**

**不迁的 8 条**：`toArray` / `toArray1_BadArg` / `toArray2`（`ICollection` 上有不带数组的那一问，没
有「往我给你的这支数组里填」）、`toString`、`serialization`、两个 `*InExecutor`（要 Executor）、
`drainToWithActivePut`（多线程，另写成上面那条）。

**数法（2026-10-24 定）**：一个 `XTest.java` 的方法数按 **distinct 方法名** 算，去掉 `_fair`
变体与同一方法的多处定义。`SynchronousQueueTest.java` 就是被这个坑住的：`public void test` 出现
**93 次**，distinct 只有 **33** 个（每个方法有一份 `_fair` 版本，文件里还重复定义了一轮），
所以早年按 63 记、按 44/19 分账都不成立 —— 那条账已按 33 重算（29 对位 + 1 半 + 3 不适用）。**同样被坑的还有三处**（2026-10-24 全量核过 51 行才发现）：`ReentrantReadWriteLockTest` 197 处 / **71 distinct**、`ReentrantLockTest` 130 处 / **48 distinct**、`SemaphoreTest` 88 处 / **40 distinct**（它已按 40 重算完：23 点名 + 17 变体，全有出处）。**规矩**：表里第一列一律写 distinct，括号里注明「多少处定义」。

### 4.26 `SynchronousQueueTest.java`（33 个 distinct 方法；**早先记的「63 → 迁 44，不适用 19」不成立**）

**这 33 条已逐条归类完（2026-10-24）**：7 + 20 + 3 + 2 + 1 = 33，一分不多一分不少。

1. **正文点名讨论过的 7 条**（有对应的用例或真值行）：`testBlockingPut`、`testDrainTo`、
   `testDrainToWithActivePut`、`testPutWithTake`、`testTimedPoll`、`testTimedPollWithOffer`、
   `testToArray`。
2. **真值表里已有问法、可直接对位的 20 条**（问法名见括号）：
   `testAdd`（`a:1`）、`testAddAll_ISE`（`ac:1`、`ac:1,2`）、`testAddAll_self`（`acs`）、
   `testClear`（`cl`）、`testContains`（`c:1`、`cn`）、`testContainsAll`（`ca:`、`ca:1`）、
   `testDrainToN`（`dt`、`dt:0`）、`testElement`（`e`）、`testEmptyFull`（`sz`、`ie`、`rc`）、
   `testIterator`（`it`）、`testIteratorRemove`（`ir`）、`testNeverContainsNull`（`cn`、`an`、`on`）、
   `testOffer`（`o:1`、`on`）、`testPeek`（`pp`）、`testPoll`（`p`）、`testRemove`（`rm`）、
   `testRemoveAll`（`rt:`、`rt:1`）、`testRetainAll`（`ra:`、`ra:1`）、
   `testTimedOffer`（`ot:1:50`、`ot:1:0`、`ot:1:-5`）、`testTimedPoll0`（`pt:0`）。
3. **问法还没有的 3 条 —— java 的答案已量好**（`jprobe/SQ91.java`，OpenJDK 17）：
   - `testToArray2`：`q.toArray(new String[0])` 与 `q.toArray(new String[5])` 都**返回同一个数组**
     （`r == a` 为 true），长度分别是 0 与 5、首元素 null。**这一条只有一半适用**：COMO 的
     `ToArray` 交回的是新的 `Array<IInterface>`，没有「同一个数组」这件事可断言，只能断言长度与内容。
   - `testToArray_null`：`q.toArray((Object[]) null)` 答 **NPE**（`toArray(null)` 在 java 里编译
     期就有歧义、写不出来，jsr166 的用例也是显式转型的）。**试过加问法，结论是这一条不适用**：
     这一边的 `ToArray(Array<IInterface*>** objs)` 走 `VALIDATE_NOT_NULL(objs)`，答的是
     **`E_REFUSED`** —— 那是「C++ 调用方把 out-参数传成空」的约定（全树一致），不等于 java
     那个「用户传了个 null 数组」的 NPE。两种语言的调用约定不同，不是语义差异。
   - `testToString`：答 **`[]`**。**这一条不适用**：这一边的队列（`BlockingQueue` 一族）在接口
     上根本没有把对象变成字符串的方法（`ICollection` / `IQueue` 里都没有 `ToString`），
     不存在「答什么」的问题。
4. **用线程对位的 2 条（2026-10-24 已写）**：`testOfferInExecutor` →
   `AnOfferThatComesToAThreadTakingIsAnsweredAtOnce`、`testPollInExecutor` →
   `APollThatComesToAThreadHandingOverIsAnsweredAtOnce`（java 用单线程 pool 当「另一个线程」，
   这一边用 `Thread`；带 2 秒的时限，所以**不需要握手** —— 对方没来就等，来了就当场答）。
5. **不适用 1 条**：`testSerialization`（这一边没有序列化）。



真值机 `/home/xilong/hd8t/tmp/jprobe/SQ50.java` → `sq50.txt`，**48 行**里 **47 行**走进
`SynchronousQueueTest.WhatJavaAnswersToEachOfTheseQuestions`。**改前 47 行里 3 行红 +
既有 11 例里 1 例红 + 自写的 1 例红；改后 13/13。**

**三处真缺陷，都是「该这么答的没这么答」**：

1. **走法上的「把它拿出来」答的是 `UnsupportedOperationException`，java 答
   `IllegalStateException`**。这一类队列的走法永远没有下一个（`hasNext` 恒假），所以「拿
   出来」只有一个意思 —— 「你还没走到呢」。java 的空走法正是这个回答（`n;ir;sz` 真值
   `!IllegalStateException`，连着问两次也一样）。改一处：`EmptyItr::Remove()`。
2. **倒进自己不拒**。java 的 `drainTo` 一进门就 `if (c == this) throw new
   IllegalArgumentException`（两个重载都一样），这一边只查了「倒进去的是不是没有」。
   真值 `n;dts;sz` 是 `!IllegalArgumentException`。**顺带看出来：同一件事在
   `BlockingQueue.cpp`（`CArrayBlockingQueue` / `CLinkedBlockingQueue` 那一族）里是查了的 ——
   「自己人不一致」照例是最快的线索。**
3. **「倒出来而没问倒出几个」被当成拒绝**。`drainTo` 交回多少个在 java 里是**调用的答案**，
   在这一边是 `[out] Integer*` 且 cdl 写了默认值（可以不管），而实现却把「没问」当
   `NullPointerException`。**这一行（`dtx`）没有进表**（形状不同：java 用返回值，这里用出
   参，「不问就拿不到数」本来就不是同一个问题），改为自写一例
   `DrainingOutWithoutAskingHowManyWentIsNotRefused` 守着 —— 它同时守住了两处 drain。

**改了一条既有断言（披露）**：`WhatIsAskedOfOneTheMomentItIsMade` 最后一句锁的正是「走法
上的 remove 答 UOE」（`EXPECT_EQ(E_UNSUPPORTED_OPERATION_EXCEPTION, it->Remove())`），照的
是这一边当时的行为而不是 java 的；改成 `como::core::E_ILLEGAL_STATE_EXCEPTION`。

**几条 java 事实（写同类测试会再用）**：**它从不持有任何一个东西，所以一半的问题由这一点
答出** —— `size()` 恒 0、`isEmpty()` 恒真、`remainingCapacity()` 恒 0、`peek()` 恒「没有」、
`contains(o)` 与 `remove(o)` 恒假、**`containsAll(空集合)` 恒真**而 `removeAll`/`retainAll` 恒
假、`clear()` 与 `toArray()` 是空操作、走法永远没有下一个。**「没有」不能往里放**（`add(null)`/
`offer(null)` 答 `NullPointerException`）。**没人来接的时候** `add` 答
`IllegalStateException` 而 `offer` 答 false（`addAll` 同理：空集合答 false、非空答 ISE、
`addAll(自己)` 答 `IllegalArgumentException`）；**带了时间的 offer/poll 进门先问中断**（队列
明明什么也没有也照样答 `InterruptedException`），不带时间的 `offer`/`poll` 完全不管中断，
`add` 也不管。**负的时间当场答**（`offer(e, -5, ms)` 答 false、`poll(-5, ms)` 答「没有」），
不带时间的那些从来不等。

**不迁的 19 条**：`testBlockingPut` / `testPutWithTake` / `testTimedPollWithOffer` /
`testDrainToWithActivePut`（都要另一条线程，既有的 `AFairOneMeetsTheThreadThatWaitedLongest`
与 `WhatIsHandedOverIsHandedOverOnce` 两例已覆盖交接）、四个 `*InExecutor`（要 Executor）、
`serialization`、两个 `toString`、以及 `toArray2` / `toArray_null`（`ICollection` 上没有「往
我给你的这支数组里填」—— 只有不带参数的那一问，所以 `testToArray` 迁了、`toArray2` 与
`toArray_null` 没有）。

### 4.27 `LinkedBlockingQueueTest.java`（49 → 迁 36，不适用 13）

真值机 `/home/xilong/hd8t/tmp/jprobe/LBQ51.java` → `lbq51.txt`，**85 行**里 **83 行**走进
`BlockingQueueTest.WhatJavaAnswersAboutALinkedOne`。**逐条相同，没抓到缺陷**（既有 12 例也不
红 —— 第四十九批修好的 `BlockingQueue::Itr::Remove()` 在这一个上同族，表里 `irx` 那 7 行守着
它，改回拒答立刻红）。

**这个类与 `CArrayBlockingQueue` 是同一份实现**（`CLinkedBlockingQueue.h` 全文只有
`Coclass(CLinkedBlockingQueue), public BlockingQueue {}`，零覆盖），所以第四十九批那一处改动
在两个类上一起生效，本批等于把它的判据补到了这一边。

**一条与 `LinkedBlockingDeque` 相反的 java 事实（写同类测试会再用）**：**`LinkedBlockingQueue`
的 `remainingCapacity()` 是 `capacity - count`**，所以「装得下多少都行的那一个」装了 2 个之后答
**2147483645** 而不是 2147483647；而 `LinkedBlockingDeque` 那一个是 `capacity == MAX_VALUE ?
MAX_VALUE : capacity - count`，恒答 2147483647（第四十四批记的那条是 deque 的）。**java 这两个
类在这一点上本就不同，而这一边也正好各对各**（deque 是自己的实现，这一个走 `BlockingQueue`，
是 `mCapacity - size`）—— 不要照着 deque 那条把这一个也改成恒 MAX_VALUE。

其余与第四十九批那一族一致：**满了两种说法**（`add` 答 `IllegalStateException`、`offer` 答
false，`addAll` 装不下时也是 ISE 且前面那几个留下）；**空了也是两种**（`poll`/`peek` 答「没有」
而 `element`/`remove()` 答 `NoSuchElementException`）；**「没有」不能往里放**而
**`contains(null)`/`remove(null)` 答 false**；**`addAll(自己)` 与 `drainTo(自己)` → IAE**、
`drainTo(null)`/`addAll(null)` → NPE；**带时间的 offer/poll/take 进门先问中断**（队列里明明有
东西、明明有地方也照样 `InterruptedException`），不带时间的不管，`add` 也不管；**负的时间当场
答**；**容量不是正数造不出来**。

**不迁的 13 条**：`testConstructor5` / `testConstructor6`（java 的
`LinkedBlockingQueue(Collection)` —— **这一边只有无参与带容量两个构造器，没有照集合造的那
一个**）、`testBlockingPut` / `testBlockingTake` / `testPutWithTake` /
`testDrainToWithActivePut`（都要另一条线程，既有的
`PuttingInWaitsForRoomAndTakingOutWaitsForSomething` 与
`EverythingThatGoesInComesOutExactlyOnce` 两例已覆盖）、两个 `*InExecutor`（要 Executor）、
`serialization`、`toString`、`toArray1_BadArg` 与 `toArray2`（`ICollection` 上没有「往我给你的
这支数组里填」，只有不带参数的那一问）、`testWeaklyConsistentIteration`（多线程）。

### 4.28 `TimeUnitTest.java`（17 → 迁 16，不适用 1）

真值机 `/home/xilong/hd8t/tmp/jprobe/TU52.java` → `tu52.txt`，**242 行**里 **239 行**走进
`TimeUnitTest.WhatJavaAnswersToEachOfTheseCounts`（丢掉的 3 行是拿分钟、小时、天当单位去
睡一觉 —— 那是等着，不是一个答案）。**改前 239 行里 28 行红，改后 239/239。**

**抓到的一处缺陷，是「先问哪一件事」这一族的第五处**（第四十一批 `CReentrantLock` 两处、
第四十二批 `CReentrantReadWriteLock` 两处、第四十三批 `CStampedLock` 一处、第四十五批
`CDelayQueue` 一处之后）：java 的 `timedWait` / `timedJoin` 一进门是 `if (timeout > 0)`，
**先看时间，再看要等的那个对象或那条线程在不在** —— 时间不是正数时 `obj` 与 `thread` 根本
没有被碰过。这一边反了过来，于是 `TimedWait(nullptr, 0)` 与 `TimedJoin(nullptr, -1)` 答
`NullPointerException`，而 java 答「什么都没发生」。`ITimeUnit.cdl` 上这两段契约注释写的
正是旧次序（`Returns E_NULL_POINTER_EXCEPTION when obj is null`），改法是把 `timeout <= 0`
那一句挪到空检查之前（`TimeUnit.cpp` 两处），注释一并改成「时间是先看的，为空只在时间为正
时才被拒」。既有的两例（`TimedWait(nullptr, 1)`、`TimedJoin(没有的线程, 1)`）问的都是时间
为正的那一种，所以一次都没红。

**一条被探针否掉的猜想（记下来，别再猜）**：我原先按枚举的写法以为 java 的 `toString()` 是
小写，实测**七个都是大写**（`NANOSECONDS` … `DAYS`），与 `name()` 逐字相同；这一边本来就对，
一行没改。

**几条 java 事实（写同类测试会再用）**：计数饱和是**两头都夹住**
（`count > MAX_VALUE / 乘数 → MAX_VALUE`、`count < -它 → MIN_VALUE`，不是溢出后回绕）；
换算时「凑不出整数个」是**朝零**舍（`count / (toNanos / fromNanos)`，负数也一样，不是向负
无穷）；`Convert(count, source)` 是**把 source 那种计数换成自己这种**，方向不能反；
**时间不是正数的三个入口（`sleep` / `timedWait` / `timedJoin`）一律当场答、既不睡也不拒**；
`timedWait` 的次序是 时间 → 对象在不在 → 握没握着它的锁（`IllegalMonitorStateException`）→
中断，所以 `n:3;i;tw:1` 答 IMSE 而不是 IE；`timedJoin` 没有第二条，只有「线程在不在」。

**不适用的一条**：`testSerialization`（没有序列化）。

### 4.29 `ConcurrentSkipListMapTest.java`（60 → 迁 16）与 `ConcurrentSkipListSetTest.java`（41 → 迁 10）

真值机 `/home/xilong/hd8t/tmp/jprobe/SL53.java` → `sl53.txt`，**58 行**（map 35、set 23）
全部走进 `SkipListTest.WhatJavaAnswersOfAMap` 与 `SkipListTest.WhatJavaAnswersOfASet`。
**改前 58 行里 13 行红，改后 58/58。**

**两处缺陷**：

1. **空表没有最小也没有最大，java 答 `NoSuchElementException`，这一边答「没有」并
   NOERROR**。`FirstKey` / `LastKey` 在表空时交回空指针（set 的 `First` / `Last` 转调它们，
   同一个地方）。改成答 `como::util::E_NO_SUCH_ELEMENT_EXCEPTION`；两个 cdl 上「Always
   answers NOERROR」那四段契约注释一并改掉。
2. **一个说不出自己在哪儿的键，在什么时刻被拒**：java 的 `put` 一进门就要这个键能排序
   （**空表也照样拒**），而 `get` / `containsKey` / `remove` 只在**走的时候真碰上一个键要
   跟它比**才拒 —— 空表一步都不走，于是答的是「没有这个键」而不是 ClassCastException。
   这一边两处都不对：`Get` 在门口就问（空表也拒），`ContainsKey` / `Remove` 根本没问
   （表里有东西也不拒）。

   根因是**比的方向反了**：`WalkTo` 走的是 `WhichComesFirst(持有的键, 问的那个键)`，问的是
   **持有的那个**能不能排序 —— 它当然能，于是拿一个说不出自己在哪儿的键进来，真正比的是
   `Integer::CompareTo(那个东西)`，而包装类的 `CompareTo` 对另一种对象不拒绝、只答出一个
   比较结果（§8.1 那条老契约），所以永远不红。java 比的是**问的那个**对持有的那个。改成
   `WhichComesFirst(问的那个, 持有的那个)`（往哪边走的判据同时从 `order < 0` 改成
   `order > 0`），再把 `Get` 门口那一句摘掉 —— 三处（空表问 `get`、表里有东西时问
   `containsKey` 与 `remove`）一次都对上。

3. **`containsValue` 问的是「是不是同一个东西」，java 问的是「答不答相等」**。键才要能
   排序，值不必；java 的 `containsValue` 是逐个 `value.equals(持有的值)`，所以一个自己
   有 equals 的值，另一个与它答相等的值能把它找出来 —— 哪怕它说不出自己在哪儿。这一边
   原来分两支（能排序的按 `compareTo == 0` 比、不能排序的按是不是同一个对象比），两支
   都不问 equals。改成照 `HashMap` 那一处的写法：`IInterface::Equals` 管「同一个」，
   `Object::Equals` 管 equals，并把「持有的是空」那一行跳过去（java 的表里不会有空的
   值）。新用例 `WhatContainsValueAsksOfAValueThatCannotBeOrdered`：改前 false、改后 true。

**几条 java 事实（写同类测试会再用）**：`put` 交回这个键**原来**装的那个（没有则「没有」），
`remove` 也是；**同一个值装在几个键下，`containsValue` 都答真**；`containsValue` 认的是
这个值的 equals 而不是「是不是同一个东西」，而且**值不必能排序**（一个说不出自己在
哪儿的值照问不误；它有 equals 的话，另一个与它答相等的值就能把它找出来，见 §6.23，
只有 `Object` 那份 equals 的值才答 false）
**`containsKey(null)` 与 `containsValue(null)` 都是 NPE**；set 的 `add` 对「已经在里头」答
false 且一个不动。

**不迁的 75 条**：map 44、set 31 —— 窗口视图（`subMap`/`headMap`/`tailMap`、`subSet` 那一族）、
`entrySet` / `keySet` / `values` 与它们的走法、`ceiling` / `floor` / `higher` / `lower` 那一族、
`pollFirstEntry` / `pollLastEntry`、`putIfAbsent` / `replace` / `remove(k,v)` 那族 Java 8 默认
方法、`descendingMap`、`equals` / `toString` / 序列化，以及带集合的那几个构造器。
`ConcurrentSkipListSubMapTest.java`（92）整份不适用 —— 这一边没有窗口视图。

### 4.30 三份原子数组：`AtomicIntegerArrayTest.java`（19 → 迁 13）、
`AtomicLongArrayTest.java`（19 → 迁 13）与 `AtomicReferenceArrayTest.java`（13 → 迁 7）

真值机 `/home/xilong/hd8t/tmp/jprobe/AI54.java` → `ai54.txt`，**83 行**（integer 46、
long 19、reference 18）走进三个 `WhatJavaAnswersToEachOfThese`。**逐条相同，没有抓到答错
的。** 有一处改了，但真值看不见它，见下。

**一处「答对了，但得出这个答案的那一步不成立」**：`AddAndGet` 是先取走原先那个、再
`原先 + delta`。java 是在「这种数」里加，越过边上就绕回来（`MAX` 加一 → `MIN`）；C++ 里在
有符号数上这么加是不定义的。出货树上绕回来的结果碰巧一样 —— **实测：把改动摘掉，83 行与
三个二进制照旧全绿，所以这不是真值看得见的差别，不要说成抓到一个缺陷**。UBSan 才说得
出来（五句一行的对照程序：`INT_MAX + 1` 报 `signed integer overflow`，按 unsigned 加同
样的一句不报，两个答案相同）。改法是按同宽的无符号加、再转回来
（`AtomicIntegerArray.cpp` 与 `AtomicLongArray.cpp` 各一处）。

**几条 java 事实（写同类测试会再用）**：`getAndAdd` / `getAndSet` 交回**原先**那个，而
`addAndGet` / `incrementAndGet` 交回**新的**那个；`getAndIncrement` 与 `getAndDecrement`
交回原先的、`incrementAndGet` 与 `decrementAndGet` 交回新的；**数值那两份 `compareAndSet`
比的是值，东西那一份比的是「是不是同一个」**（java 的 `AtomicReferenceArray` 按引用比）；
`compareAndSet` 新旧相等也照样算做成；**下标不在行里一律 `ArrayIndexOutOfBoundsException`**
（负数与越界一样），而这一边答 `IndexOutOfBoundsException` —— 前者是后者的子类，按 §4 那
条老规矩当一个看；**长度小于零造不出来**（`NegativeArraySizeException`）；**空数组造得出
来**（长度 0，一个位置也问不了）；照一个数组造出来的那份是**抄**一份，不是接着用原来那个。

**一处记下来没问到的**：东西那一份的「按同一个」与「按值相等」在这张表上分不出来 —— 表里
三个东西的值各不相同。想问这件事得留一行「两个值相同而不是同一个的东西」，本批没留。

**不迁的**（每份 6 条）：`testGetLazySet`（这一边没有 LazySet）、`testConstructor2NPE`
（数组是引用，交不进去一个不在那里的数组）、`testSerialization`、`testToString`、东西那份
的 `testConstructorSubClassArray`，以及两份 `*InMultipleThreads`（真值机问不出多线程的确定
答案，既有的并发用例另有覆盖）。

### 4.31 两个累加器：`LongAdderTest.java`（13 → 迁 6）与 `DoubleAdderTest.java`（11 → 迁 4）

真值机 `/home/xilong/hd8t/tmp/jprobe/AD55.java` → `ad55.txt`，**39 行**（long 22、
double 17）走进两份 `WhatJavaAnswersToEachOfThese`。**逐条相同，没有抓到答错的。**

步骤：`ad:v` 加、`inc` 加一、`dec` 减一、`sm` 问总数、`rs` 归零、`str` 问完就归零、
`iz` 问是不是零。没有一件事要等另一条线程，所以一个线程问得出全部答案。

**double 一律按机器里那样写**：十六位十六进制的 `Math::DoubleToLongBits`，问出来的
总数也照这个写 —— 比的是位，不是打印出来的样子（否则「打印成什么样」会把两边本来
相同的数说成不同）。

**一条要写清楚的约定**：平台里的 `LongAdder` / `DoubleAdder` **没有 isZero**
（jsr166 那一份有，就是 `sum() == 0`），所以表里 `iz` 那一问的真值是按 
`sum() == 0` / `sum() == 0.0` 记的 —— 照 jsr166 那个方法的写法问的，不是平台类自己
答的。

**几条 java 事实**：刚造出来的总数是 0 且 IsZero 为真；加了多少再减回去又真；
**long 越过边上绕回来**（`MAX` 加一 → `MIN`，`MIN` 减一 → `MAX`）；**double 里 -0.0
加进去总数是 0.0、IsZero 为真**；**NaN 加进去总数是 `7ff8000000000000` 且 IsZero 为
假**，此后再加什么还是 NaN；**正无穷与负无穷相加是 NaN**，两个足够大的数相加是正
无穷；`Reset` 之后归 0；`SumThenReset` 交回总数并当场归零，再问是 0。

**不迁的（两份各 7 条）**：`testDoubleValue` / `testFloatValue` / `testIntValue` /
`testLongValue` / `testToString`（这一边的接口上没有这几个转换与文本）、
`testSerialization`，以及 `testAddAndSumMT`（问的是多线程，真值表问不出确定的答案；
既有的 `ManyThreadsAddingAtOnceLoseNothing` 另有覆盖）。

### 4.32 三个原子引用：`AtomicReferenceTest.java`（10 → 迁 6）、
`AtomicStampedReferenceTest.java`（7 → 迁 5）与
`AtomicMarkableReferenceTest.java`（7 → 迁 5）

真值机 `/home/xilong/hd8t/tmp/jprobe/AR56.java` → `ar56.txt`，**56 行**
（reference 20、stamped 19、markable 17）走进三份
`WhatJavaAnswersToEachOfThese`。**逐条相同，没有抓到答错的。**

步骤：`n` / `n:#1` / `n:#1=5` / `n:#1=T` 造、`g` 问、`s:#1=5` 放、`gas:#1` 换了旧的
再答旧的、`cas:#1=#2:5=7` 与 `wcas:…`、`gr` 只问东西、`gs` 只问戳、`im` 只问记号、
`ats:#1=9` 与 `atm:#1=T` 试着只改戳或记号。~ 是「没有」，#1 #2 #3 是那几个东西，
数字是戳，true/false 是「做到了没有」。

**这一批专门把「是不是同一个」问到了**：第五十四批那张表留了个口子 —— 三个东西
的值各不相同，于是「按同一个」与「按值相等」分不出来。这里给每个东西再造一个
「跟它一样多但不是它」的（`#1e`），`n:#1;cas:#1e=#2` 答 **false** 这一行就把 java
的「按引用比」（`==`，不是 `equals`）钉住了；这一边同样是比指针（`WhichOne` 只是
取它那一面，不是按值）。三份的 `cas` / `wcas` / `ats` / `atm` 四处都问到了。

**一条要写清楚的**：java 那两个带着戳或记号的**没有 `getAndSet`**，这一边的接口上
有，所以 `gas` 那一步只进了 `AtomicReference` 那一份的表；另外两份没有真值可对照，
**不宣称覆盖**。

**几条 java 事实**：`compareAndSet` 比的是**是不是同一个东西**，不是是不是一样多；
带着戳或记号的那两个要**东西与戳（或记号）都对上**才改 —— 戳不对时东西对也不改
（`cas:#1=#2:6=7` → false），而且**先问东西再问戳**；`attemptStamp` /
`attemptMark` 只问东西对不对，**对上了就把戳或记号改成给定的那个，不管它原来是多
少**（`ats:#1=9` 从 5 改成 9，答真）；`weakCompareAndSet` 在这些问法上与
`compareAndSet` 答的一样。

**不迁的**：`testGetLazySet`（这一边没有 LazySet）、`testSerialization`、
`testToString`（接口上没有），以及三个 `*InMultipleThreads`（问的是多线程，真值表
问不出确定的答案，既有的并发用例另有覆盖）。

### 4.33 `ThreadPoolExecutorTest.java`（104 → 迁 50，不适用 54）与 `ExecutorsTest.java`（32 → 迁 4）

**先说要紧的一句：这一类此前被记成「不适用」，是错的。** §2 的对照表里早就写着
`CThreadPoolExecutor` / `CExecutors` 有 coclass，而 §3 的「其余 49 个文件：无对应
实现」把它们的测试一起算了进去。本轮把它们挪出来，逐方法对了一遍。

**本轮的起点是先核实、再动手**：工作区上一轮改过 `libcore/src/como/util/Formatter.cpp`
与 `test/libcore/como/util/formatter/main.cpp`（19:45），而 `testFormatter` 与
`libcore.so` 还是 19:41 / 19:27 编出来的 —— 用 `-s` 跑套件量到的是**旧二进制**，
`testFormatter.ProbeOtherConversions` 因此红着（gtest 报的行号 1167 落在数组写入那一句，
而 `EXPECT_EQ(0, bad)` 实际在 1202 行，这个错位本身就是线索）。整树 `make -j16 -k`
之后该二进制 18/18，全套 **223 二进制 / 221 passed / 0 failed / 2 skipped / 3156 例**（加上本轮这一批之后是 **3161 例**，`testExecutor` 28 → 33）。
**结论：那一处不是缺陷，是没重编。**

**新迁的 10 条**（5 个用例，`test/libcore/como/util/concurrent/executor/main.cpp`
28 → 33）：

| 原方法 | COMO 用例 | 断言的是什么 |
|---|---|---|
| `testExecuteNull` | `ExecuteNothingIsRefused` | `Execute(null)` 答 `E_NULL_POINTER_EXCEPTION`，之后照常收活 |
| `testSaturatedExecute`、`testSaturatedSubmitRunnable` | `AQueueWithNoRoomLeftRefusesWhatIsHandedIn` | 队列只有一格、线程只有一条时的第三个东西：`Execute` 与 `Submit` 都答 `E_ILLEGAL_STATE_EXCEPTION`，`Submit` 不交 future，`GetTaskCount` 不超过 2（被拒的不算收下） |
| `testConstructor1`、`testConstructor2`、`testConstructorNullPointerException1` | `WhatIsRefusedWhenItIsMadeByHand` | 手工造池：`max < 0` 与 `core < 0` 是 IAE、保留时间为负是 IAE、没有时间单位是 NPE；给对了参数就造得出来，`GetCorePoolSize` / `GetMaximumPoolSize` 交回给它的数 |
| `testInterruptedSubmit` | `AnInterruptEndsTheWaitForABody` | 一条线程正卡在 `IFuture::Get` 上时被打断：答 `E_INTERRUPTED_EXCEPTION`，**被打断的是等待不是那个 body** —— 之后 body 照常被跑，再问一次答 NOERROR |
| `testCallerRunsOnShutdown`、`testDiscardOnShutdown`、`testDiscardOldestOnShutdown` | `WhatTheOtherHandlersDoOnceItHasBeenToldToStop` | 三个不拒绝的处理器在**已停**的池上：`Submit` 都答 NOERROR（被处理器收下，不是拒绝），而**一个都不跑** —— `CallerRunsPolicy` 在 java 里也是先看 `isShutdown()`，已停就不在调用方线程上跑 |

**既有 28 个用例已经逐条守住的 40 条**（不改用例，只做对照）：`testExecute`、
`testSubmitRunnable`、`testSubmitRunnable2`、`testGet_cancelled`、
`testGetCorePoolSize`、`testGetMaximumPoolSize`、`testGetKeepAliveTime`、
`testGetPoolSize`、`testGetActiveCount`、`testGetLargestPoolSize`、`testGetTaskCount`、
`testGetCompletedTaskCount`、`testGetQueue`、`testGetRejectedExecutionHandler`、
`testSetRejectedExecutionHandler`、`testSetRejectedExecutionHandlerNull`、
`testIsShutdown`、`testIsTerminated`、`testShutdownNow`（队列那一半）、
`testAwaitTermination_timesOut`、`testPurge`、`testRemove`、`testPrestartCoreThread`、
`testPrestartAllCoreThreads`、`testAllowsCoreThreadTimeOut`、
`testAllowCoreThreadTimeOut_true`、`testAllowCoreThreadTimeOut_false`、
`testCorePoolSizeIllegalArgumentException`、`testMaximumPoolSizeIllegalArgumentException`、
`testMaximumPoolSizeIllegalArgumentException2`、`testKeepAliveTimeIllegalArgumentException`、
`testRejectedExecutionExceptionOnShutdown`、
`testSaturatedExecute2`（CallerRuns）、`testSaturatedExecute3`（Discard）、
`testSaturatedExecute4`（DiscardOldest）、`testPoolSizeInvariants`（部分：`largest` 不超过
`max`、`poolSize` 不超过 `max`）、以及 `testConstructor3` 起的若干组合
（`max < core`、队列为 null 等）。

**不迁的 54 条，按原因分组**（不是静默跳过）：

- **这一边没有对应 API**：`testInvokeAll1..5`、`testTimedInvokeAll1..6`、
  `testTimedInvokeAllNullTimeUnit`、`testInvokeAny1..5`、`testTimedInvokeAny1..5`、
  `testTimedInvokeAnyNullTimeUnit`（`IExecutorService` 上没有 `invokeAll` / `invokeAny`）、
  `testSubmitCallable`、`testSaturatedSubmitCallable`（没有 `Callable`，交进去的是
  `IInterface` 包着的 body）、`testGetThreadFactory`、`testSetThreadFactory`、
  `testSetThreadFactoryNull`、`testFailingThreadFactory`、
  `testConstructorNullPointerException3` / `8`（造池不收线程工厂；这一边要换工厂得另有入口）、
  `testConstructorNullPointerException5` / `7`（不收拒绝处理器，默认是 Abort）、
  ~~`testIsTerminating`~~（**2026-10-23 已补 `IExecutorService::IsTerminating`，见文末**）、
  `testBeforeAfter` / `testTerminated`
  （`beforeExecute` / `afterExecute` / `terminated` 是给子类留的钩子，这一边没有子类化）、
  以及 `testConstructor11` 起的几条收线程工厂或处理器的构造器组合。
- **契约不同**（记下来，不改）：`testCastNewSingleThreadExecutor` 在 java 里
  `newSingleThreadExecutor` 交回的是包了一层的 `DelegatedExecutorService`，转不成
  `ThreadPoolExecutor`，而这一边交回的就是 `CThreadPoolExecutor`，能探到
  `IThreadPoolExecutor` 并改尺寸 —— 也就是「只有一个线程」在 java 那边是包装的承诺，
  在这一边只是造池时给的数。这一条不宜为了对齐而改实现（改法是造一层包装类），
  如实记在这里。

  （原文这里还写着「`testShutdownNow` 里 java 会打断正在跑的 body，这一边只把队列里剩下的
  取走」—— 那句**已经过时**：`d6207312` 把工作线程换成运行时的 `Thread` 之后，
  `ShutdownNow()` 逐个 `Interrupt()`，正在跑且看标志的 body 会被结束。）

**`ExecutorsTest.java`（32）**：三个工厂（`newFixedThreadPool` /
`newSingleThreadExecutor` / `newCachedThreadPool`）在 executor 目录的既有用例里都被用过，
其中 4 条原方法由它们守住：`testNewFixedThreadPool1`（造出来连交三件都跑）、
`testNewFixedThreadPool4`（`0` 答 IAE，用例里还有 `-1`）、
`testNewSingleThreadExecutor1`（一个线程、按交的次序跑）、
`testNewCachedThreadPool1`（不保留线程的池，三件一起跑）。其余 28 条是 `Callable`、
线程工厂、特权块、定时池与 `unconfigurable*`，这一边都没有对应物。

**这一轮没有抓到缺陷**：5 个新用例改前改后都绿（它们钉的是既有实现本来就对的
边界），`testInterruptEndsTheWait` 那一处连「打断的是等待不是 body」都对得上。

### 4.34 42 个从未按名字登记的文件：逐一给出去向（2026-11-01）

§3 的表与 §5 的「其余」加起来账是对的，但有 42 个文件**从头到尾没被点名**（表里
零行）。这一节把它们逐一登记，按三组给去向；此后 93 个文件每一个都有名字可查。

**A. 无对应实现，不迁（22 个文件、823 个方法）**：

| 文件 | 方法 | 没有的东西 |
|---|---|---|
| `ForkJoinPoolTest` / `ForkJoinPool8Test` | 47 / 68 | ForkJoin 框架 |
| `ForkJoinTaskTest` | 73 | 同上 |
| `RecursiveActionTest` / `RecursiveTaskTest` | 50 / 44 | 同上 |
| `CountedCompleterTest` | 85 | 同上 |
| `AbstractQueuedSynchronizerTest` / `AbstractQueuedLongSynchronizerTest` | 64 / 64 | AQS |
| `AtomicIntegerFieldUpdaterTest` / `AtomicLongFieldUpdaterTest` / `AtomicReferenceFieldUpdaterTest` | 19 / 19 / 12 | 反射式字段更新器 |
| `LongAccumulatorTest` / `DoubleAccumulatorTest` | 10 / 10 | 带函数的 Accumulator（只有 Adder，`atomic/longadder`、`atomic/doubleadder` 已盖） |
| `ScheduledExecutorTest` / `ScheduledExecutorSubclassTest` | 59 / 58 | 调度执行器（`IDelayed` 有地基、无调度线程） |
| `ExecutorCompletionServiceTest` | 10 | 无 coclass |
| `FutureTaskTest` | 26 | 无 `CFutureTask` coclass；Future 的面（Submit / Get 带不带时间 / 中断 / isDone / 取消）由 executor 目录守住（§4.33） |
| `AbstractExecutorServiceTest` | 34 | 抽象类无对应物，接口面由 `CThreadPoolExecutor` 的用例盖 |
| `ConcurrentSkipListSubSetTest` | 64 | 跳表接口没有 HeadMap / TailMap / SubMap 窗口（cdl 只有 FirstKey / LastKey），主类 60 行真值表已问完 |
| `Collection8Test` | 3 | `removeIf` / 流方法，树里没有 Stream |
| `SystemTest` / `ThreadTest` | 2 / 2 | 问 nanoTime 单调性与线程 id 唯一性，非对应类的事 |

**B. 已由别的路线盖住（6 个文件、307 个方法）**：这些类 COMO 有实现，用例走的是
harmony / 真值表路线，不在 jsr166 这份账里重复迁：

| 文件 | 方法 | 盖住它的地方 |
|---|---|---|
| `ArrayDequeTest` | 60 | `util/arraydeque`（16 例 + 真值表） |
| `PriorityQueueTest` | 35 | `util/priorityqueue`（17 例，PQ65 真值机） |
| `TreeMapTest` / `TreeSetTest` | 44 / 41 | `util/treemap`（43 例）/ `util/treeset`（20 例），and15 真值机 |
| `TreeSubMapTest` / `TreeSubSetTest` | 63 / 64 | TreeMap 的窗口视图：`TreeMapExtendTest` 一族（主清单 §6.107）与 treeset 窗口用例 |

**C. 零方法变体（12 个文件）**：自己没有 `public void test` 方法，构造器里换个参数复用
主测试类：

- `ArrayBlockingQueueFairTest` / `ArrayBlockingQueueNonFairTest` —— ABQ 没有 fair 旗标
  （构造器只有容量），两个变体都不迁；主文件 ABQ49 已盖。
- `LinkedBlockingDequeBoundedTest` / `LinkedBlockingDequeUnboundedTest` —— LBD44 已按
  有界 / 无界各问。
- `LinkedBlockingQueueBoundedTest` / `LinkedBlockingQueueUnboundedTest` —— 与 ABQ 同一
  实现，`blockingqueue` 目录已盖。
- `LinkedTransferQueueBlockingQueueTest` / `LinkedTransferQueueCollectionTest` ——
  LTQ57/58 已盖（两张表本来就按 BlockingQueue 面与 Collection 面分开问）。
- `PriorityBlockingQueueGenericTest`（自造 Comparator 造堆）/
  `PriorityBlockingQueueInitialCapacityTest`（带容量造）—— 第六十四批记过：构造器只有
  `()` 与 `(ICollection*)`，都不迁。
- `SynchronousQueueFairTest` / `SynchronousQueueNotFairTest` —— SQ50 的表本来就把
  fair 与不 fair 各问一遍。

另有两个不是测试：`JSR166TestCase`（基类）与 `CollectionImplementation`（接口）。

**账目核对**：93 个文件 = §3 表里已登记的 51 + 本节 42。本节没有新增用例，也没有从
「其余 54 个文件」里挪走任何一个 —— B 组那 6 个在 jsr166 这份账里本来就没被点名，
它们的用例在 harmony 那份账里（`android_tests_migration.md`）。


## 5. 待处理目录

按「还能做」排序：

**jsr166 里不依赖新设施的部分已经做完了。** 只剩一条不适用：

1. **`Collection8Test.java`（2）**：`removeIf` 与 `parallelStream` 都不适用（这
   棵树没有 Stream）。

其余 54 个文件（1959 个方法）：COMO 没有对应实现，记不适用。里面有几块是**先要
补设施**才谈得上迁的，成本与前面几批不是一个量级，单列在这里：`ScheduledExecutorService`
（现在有了 `IDelayed`，延迟任务队列那一半的地基齐了）、`ForkJoinPool`、`CompletableFuture`。

（逐轮把能对的类从中挪出去之后，「其余」这一行按表里逐行重算：1439 + 1959 = 3398。
此前写的 74 个文件 / 2782 个方法与 §3 表里的 49 / 1639 说的是同一件事却对不上 ——
本轮以逐行为准，并把 `ThreadPoolExecutorTest.java`（104，迁 49）与
`ExecutorsTest.java`（32，迁 4）从「其余」挪进了表里。）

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

### 6.4 又一轮：`CSemaphore` 从一个欠着的信号量里往外拿

| # | 位置 | 毛病 | 改前 | 改后 |
|---|---|---|---|---|
| 1 | `Semaphore::ReducePermits`（`Semaphore.cpp`） | 只查了「拿走的不是负数」，没查下界 —— `mPermits -= reduction` 会越过 `Integer` 的下界，绕到正数那一头去 | `NewSemaphore(-2)->ReducePermits(MAX_VALUE)` 答 `NOERROR`（0x0），`AvailablePermits` 从此是 **2147483647**：一个欠着 2 个的，变成了持有 21 亿个 | 答 `E_ILLEGAL_ARGUMENT_EXCEPTION`，许可数不变（还是 -2） |

JDK 的真值（`sem38.txt`）：`n:-2;rd:2147483647;av` → `-,-,!Error,-2,` —— java 在这里
抛 `Error("Permit count underflow")`，一个数都不动。本库没有 Error 这一类回答，所以
答的是它对任何不肯收的数答的同一个拒绝（`E_ILLEGAL_ARGUMENT_EXCEPTION`），要紧的是
**一个数都不动**。`Release` 那一头的上界本来就有检查（java 也是抛 Error），本轮把它
一起纳入同一条用例，两头各守一遍。

改前对照（`git checkout -- Semaphore.cpp` 重编 `libcore` 后单跑
`SemaphoreTest.WhatIsRefusedWhenTheCountWouldNotFitEitherWay`）：两处红 ——
一处是该拒绝的没拒绝（`NOERROR` 而不是 `E_ILLEGAL_ARGUMENT_EXCEPTION`），
一处是 `AvailablePermits` 答 `2147483647` 而应为 `-2`；改后 2/2。
用例还守住「欠一个的时候拿走最多能拿的那个仍然答得成」（`-1` → `MIN_VALUE`），
那是下界检查不能写宽了的那一侧。

### 6.5 又一轮：`CCyclicBarrier` 的三处

| # | 位置 | 毛病 | 改前 | 改后 |
|---|---|---|---|---|
| 1 | `CyclicBarrier::WaitFor`（`CyclicBarrier.cpp`） | 「给了多少时间」与「等多久」是同一个数在说话，`0 == nanos` 才算「问一次」，于是**比没有还少的时间（负数）落进「一直等」那一支** —— 而 `ICyclicBarrier` 自己写着「不是正数的时间不是错也不等：当场问一次」 | `Await(-5, 毫秒)` 在两方的栅栏上**永远等下去**（进程被 150 s 的 timeout 杀掉，rc=124） | 答 `E_TIMEOUT_EXCEPTION` 并把这一轮断掉，与 java 一致（`n:2;w:-5;b;c` → `-,!TimeoutException,true,0,`） |
| 2 | `CyclicBarrier::BreakThisRound` | 断掉一轮时没有把「还有几个要来」送回开头；java 的 `breakBarrier` 是 `count = parties` | 一轮没被等出来之后 `GetNumberWaiting` 答 **1**（`n:2;w:0;c` → `-,!TimeoutException,1,`） | 答 **0**，与 java 相同 |
| 3 | `CyclicBarrier::WaitFor` | 先问中断、再问这一轮断没断；java 的 `dowait` 先问断没断（`if (g.broken) throw BrokenBarrierException`）再看中断 | 带着中断去问一个已经断掉的轮 → 答 `E_INTERRUPTED_EXCEPTION` 并把中断吃掉（`n:2;w:0;i;ai;ic` → 应为 `-,!TimeoutException,-,!BrokenBarrierException,true,`） | 答 `E_BROKEN_BARRIER_EXCEPTION`，**中断留在那儿**（java 也留着：`ic` 答 `true`） |
| 4 | `CyclicBarrier::WaitFor` | 中断到来时**没有把这一轮断掉** —— java 的 `dowait` 是 `breakBarrier(); throw new InterruptedException()`，所以它断的是整一轮，等在它上面的线程都被告知「这轮没成」 | `n:2;i;ai;c;b` 答 `-,!InterruptedException,0,false,`（java 是 `…,true,`）—— 被打断的那条走了，别人还蒙在鼓里等下去 | 中断到来即 `BreakThisRound()`；把这一句摘掉是变异第 11 组，3 行转红 |

改前对照（`git checkout -- CyclicBarrier.cpp CyclicBarrier.h` 重编 `libcore`）：
表里 2 处红（「几个在等」1 应为 0），负时间那一例进程停在等待里出不来；改后 9/9。
第 1 条改的时候**自己踩了一次**：「不是正数」写成 `nanos <= 0` 会把「根本没给时间」
（常规 `Await` 传 -1 表示一直等）也当成「问一次」，四个既有用例当场红 —— 已把
「给了时间」与「等多久」分成两个参数（`WaitFor(interruptible, timed, nanos, index)`）。

### 6.6 又一轮：同一族缺陷的另外两处（`CCountDownLatch` 与 `CExchanger`）

修完 `CCyclicBarrier` 那一处（§6.5 第 1 条）之后，把并发这一包里所有「给时间」
的方法都看了一遍：**`BlockingQueue.cpp`（两处）、`DelayQueue.cpp`、`LinkedBlockingDeque.cpp`
（四处）都是 `nanos > 0 ? nanos : 0` 先把不是正数的时间夹成 0，所以它们本来就是
「当场问一次」，没有这个毛病**；没夹的只有三个：

| # | 位置 | 改前 | 改后 |
|---|---|---|---|
| 1 | `CountDownLatch::WaitFor`（`CountDownLatch.cpp`） | `Await(-5, 毫秒, opened)` **永远等下去**（进程被 120 s 的 timeout 杀掉，rc=124）；接口自己写着「不是正数的时间不是错也不等」 | 答 `NOERROR` 且 `opened` 为 false，与 java 一致（`n:1;w:-5` → `-,false`） |
| 2 | `Exchanger::Meet`（`Exchanger.cpp`） | `Exchange(x, -5, 毫秒, other)` **永远等下去**（同一形态，rc=124）；CDL 同样写着「当场问一次」 | 答 `E_TIMEOUT_EXCEPTION`，与 java 一致（`X40.java`：`w:-5` → `!TimeoutException`） |
| 3 | `CyclicBarrier::WaitFor`（`CyclicBarrier.cpp`） | 同 §6.5 第 1 条 | 答 `E_TIMEOUT_EXCEPTION` 并把这一轮断掉 |

改前对照（`git checkout --` 那两个/三个文件重编 `libcore`）：两个二进制各自停在
等待里出不来（rc=124）；改后 `testCountDownLatch` 11/11、`testExchanger` 7/7。
变异 6 组全部转红（`/home/xilong/hd8t/tmp/mut40.py`）：比没有还少的时间被等了下去、
数下去没把它数近、已经开了还继续数、握着比没有还少的也能造出来、开了不通知等着
的人、问开没开一律答开了。

### 6.7 又一轮：`CReentrantLock` 的中断与四个诊断问法

真值表一落地就红了两处，都是**「先问哪一件事」**这一种：

| # | 位置 | 毛病 | 改前 | 改后 |
|---|---|---|---|---|
| 1 | `ReentrantLock::Take`（`ReentrantLock.cpp`，`LockInterruptibly` 与带时间的 `TryLock` 都走它） | **先问锁、后问中断**：`n;i;li` 拿到锁（java 答 `!InterruptedException`，锁根本不拿）；`n;l;i;w:50` 同样拿到（重入那一条路也在内） | 把 `if (interruptible && Thread::Interrupted())` 挪到「握着的人可以再拿一次」那一条之前，java 也是这个次序：先问中断，再问能不能拿，锁空着、别人握着、自己握着三种情形一律先答中断 | `n;i;li` → `!InterruptedException` 且 `IsLocked` 为假；`n;l;i;w:50` → 同，握着的次数照旧 |
| 2 | `Condition::Await` / `AwaitNanos` / `Await(time)` | **先问「你握着这把锁吗」，后问中断**：`n;c;i;a` 答 `IllegalMonitorStateException`（java 答 `!InterruptedException`）；连「时间不是正数」也排在中断之后（`n;c;i;at:50` 同理） | 三处入口各加一句：先问中断，再问锁，最后才答「比没有还少的时间不等」 | `n;c;i;a`、`n;c;i;at:50`、`n;c;i;an:0` 三条都答 `!InterruptedException`，与真值逐字相同 |

改前对照（`git checkout --` 那一个文件重编 `libcore`）：真值表 61 行里 6 行红，
正是上面那六行；改后 61/61。

**顺手补齐的四个问法**（java 有、`ILock` 上本来没有，本轮写进
`libcore/cdl/como/util/concurrent/locks/ILock.cdl`）：`IsLocked`、`HasWaiters`、
`GetWaitQueueLength`、`HasQueuedThread`。加了接口就得把另外四个 `ILock` 的实现者
一起补上 —— `ReentrantReadWriteLock` 的读锁/写锁视图与 `StampedLock` 的两个视图：

- 读锁视图：`IsLocked` 答「有人握着读锁」；它造不出条件（`NewCondition` 本来就
  拒绝），所以**任何**条件都不是它的，`HasWaiters`/`GetWaitQueueLength` 一律答
  `IllegalArgumentException`。
- 写锁视图：`HasWaiters`/`GetWaitQueueLength` 认自己造的条件，别的锁的答
  `IllegalArgumentException`，没握着锁答 `IllegalMonitorStateException`。
- `StampedLock` 的两个视图：它同样造不出条件，两问一律 `IllegalArgumentException`；
  `IsLocked` 分别答 `IsReadLocked` / `IsWriteLocked`。
- `HasQueuedThread` 要认得「哪条线程在等」，所以三处等待队列都开始记线程号
  （`ReentrantLock` 的 `mQueuedIds`、`ReentrantReadWriteLock` 的 `ReadWriteWaiter`
  添了 `mThreadId`、`StampedLock` 添了 `mWaitingIds`）；取线程号这件事放在
  `Helpers::IdOfTheThreadThatAsks`，问一次就记住，三个锁共用。

**变异 11 组，10 组转红**（`/home/xilong/hd8t/tmp/mut41.py` 与 `mut41b.py`）：
三个入口的中断检查各摘一处、拿锁前那一处、等待中被中断那一处、`IsLocked` 一律答
没锁、`HasWaiters` 不看条件在不在、`HasWaiters` 不看谁握着锁、`HasQueuedThread`
一律答没人等、`awaitUninterruptibly` 改成会被中断打断、等待队列不再记线程号。

**一组不转红，是等价变异不是用例没写够**：`Condition::WaitFor` 开头那句
「中断先于等待」摘掉之后，17 例全绿 —— 因为三个入口（`Await` / `AwaitNanos` /
`Await(time)`）在调它之前已经问过一次中断了，那一句只挡得住「进入等待的那一刻
正好有人中断」而入口已经挡在前面；等待途中来的中断由 `WaitFor` 循环里那一句管。
留着它不算错，但它没有可观察的差别，不宣称有用例守着它。

### 6.8 又一轮：`CReentrantReadWriteLock` 的三处，两处与 ReentrantLock 同族

真值表一落地红了两处，加上改掉的一条既有断言，都是**「先问哪一件事」**这一种：

| # | 位置 | 毛病 | 改前 | 改后 |
|---|---|---|---|---|
| 1 | `LockForWriting::NewCondition`（`ReentrantReadWriteLock.cpp`） | **造条件要先握着写锁**：`p:n;w:c;w:hc` 答 `!IllegalMonitorStateException` | java 的 `WriteLock.newCondition` 什么都不问 —— 条件是**为**这把锁造的，不是从它那里取出来的；真问谁握着锁的是等与唤醒 | `p:n;w:c;w:hc` → `-,-,0`，与真值逐字相同 |
| 2 | `WriteCondition::Await` / `Await(time)` | **先问「你握着写锁吗」，后问中断**：`p:n;i;w:c;w:a`、`p:n;i;w:c;w:at:50`、`p:n;i;w:l;w:c;w:at:0` 三条答 `IllegalMonitorStateException`（java 答 `!InterruptedException`） | 两处入口各加一句：先问中断，再问锁，最后才答「比没有还多的时间才等」（与 §6.7 那两处 ReentrantLock 上的同一个次序） | 三条都答 `!InterruptedException`，与真值逐字相同 |

**改了一条既有断言（已披露）**：既有用例
`WhatIsWaitedForOnAConditionOfTheWriteLock` 里写着「没有握着写锁的线程造不出条件」，
锁的正是 `E_ILLEGAL_MONITOR_STATE_EXCEPTION`，那句话照的是这一边当时的行为，不是 java
的。改成断言「条件在不握着锁的时候也造得出来（java 也是这样）」。

**第四十一批给 `ILock` 加的四个问法在这一对上拿到了真值**（`IsLocked` / `HasWaiters` /
`GetWaitQueueLength` / `HasQueuedThread`）：写锁那把的四个答案逐行与真值相同；读锁那把
的四个由 `WhatTheLockThatIsReadWithSaysOfItself` 对着一对守着 —— 它造不出条件，所以
**任何**条件（连同一对的写锁造的那个也算）都不是它的，两问一律
`IllegalArgumentException`。

**变异 13 组全部转红**（`/home/xilong/hd8t/tmp/mut42.py`）：写锁造条件重新问谁握着锁、
两处入口的中断检查各摘一处、读锁 `IsLocked` 一律答没锁、读锁 `HasWaiters` 不看条件在
不在、读锁 `HasWaiters` 改成答没人等、`ConditionOfThisPair` 不看条件在不在、`HasWaiters`
不看谁握着锁、写锁 `IsLocked` 一律答锁着、`HasQueuedThread` 一律答没人等、等待队列不再
记线程号、拿锁前那一处中断检查移到拿票之后、公平那一对不再管谁等得最久。

**一组要先给用例打底**：第一组（写锁造条件重新要求握锁）改下去之后，表驱动用例里
「造条件被拒、接着去等它」那一行拿到的是空指针 —— 进程段错误而不是断言红。已给解释器
加一句：条件不在那里时等它就是 `NullPointerException`（java 那边 `null.await()` 也是
这个回答），于是这一组也老老实实转红。

### 6.9 又一轮：`CStampedLock` 的一处，前三批同一族的第三处

真值表一落地红了 9 行，全是**同一件事**：

| # | 位置 | 毛病 | 改前 | 改后 |
|---|---|---|---|---|
| 1 | `StampedLock::WaitUntilItMayBeTaken`（`StampedLock.cpp`） | **先试着拿，拿不到才问中断**：`n;i;wli:1`、`n;i;rli:1`、`n;i;twt:1:0`、`n;i;trt:1:0`、以及两个视图上的 `li` 与带时间的 `t` 共 9 行答「办成了」（java 答 `!InterruptedException`） | java 是在**拿之前**先问中断：连「只看一眼」（时间为 0）也先问，连已经拿着读锁再去问写锁也先问；`WriteLock` / `ReadLock` 这两个不声明可以中断的则一概不理 | 9 行全部与真值逐字相同 |

改法与 §6.7、§6.8 那三处是同一句：把
`if (interruptible && Thread::Interrupted())` 从**循环里**挪到**循环之前**—— 这一次它
一挪就同时管住了五个入口（`WriteLockInterruptibly` / `ReadLockInterruptibly` /
带时间的两个 `Try*` / 两个视图上的 `LockInterruptibly` 与带时间的 `TryLock`），因为它们
都从这一处进。**只声明 `interruptible` 的那几个入口问，不声明的（两个 `Lock`、两个不带
时间的 `TryLock`）一概不问**，这与 java 一模一样。

没抓到别的：81 行里剩下 72 行逐条相同，含上面那两条反直觉的事实（允许往上走、乐观读
只看写锁位）。**视图上的四个新问法（`IsLocked` / `HasWaiters` /
`GetWaitQueueLength` / `HasQueuedThread`）在这一批拿到了用例**，前两个由真值表守、
后两个由上面那两条多线程用例守（java 没有对应问法，守的是一致性）。

**变异 13 组全部转红**（`/home/xilong/hd8t/tmp/mut43.py`）：循环前那句中断检查摘掉、
把它挪回循环里、两把视图的 `HasWaiters` 不看条件在不在、两把视图的 `HasWaiters` 改成答
没人等、`GetWaitQueueLength` 不看条件在不在、读视图 `IsLocked` 答成「有没有人在写」、
`GetHoldCount` 答成「一共几回」而不是「本线程几回」、`IsHeldByCurrentThread` 一律答真、
`HasQueuedThread` 一律答没人等、等待队列不再记线程号、两把视图开始造条件、写锁拿着时
也答得出乐观读、`Validate` 一律答算数。

**一组要先给用例补一句**：`IsHeldByCurrentThread` 一律答真那组第一次是全绿的 —— 用例里
只断言了「拿着的时候答真」，没有一句断言「没拿的时候答假」。补上之后转红。

### 6.10 这一轮：`CLinkedBlockingDeque`，**没有抓到缺陷**

真值表一落地 81 行里红了 3 行，两条是**生成器自己的错**，一条是真的：

| # | 位置 | 毛病 | 改后 |
|---|---|---|---|
| 1 | 生成器（不是实现） | `ThingIn` 取「最后一个冒号之后」，于是 `ot:1:0` 拿到的元素是时间那个 0 | 带两个数字的那一步单独解析（元素是第一个、时间是最后一个） |
| 2 | 生成器（不是实现） | `n:K` 丢掉 `New` 的回答：容量不是正数时 `CLinkedBlockingDeque::New` 是拒绝的，而我只看见「交回来的指针是空的」，一律答 NPE | 造的那一步照实答 `New` 的 ECode，java 答 `!IllegalArgumentException` |
| 3 | 同上 | 造不出来之后再去问它，这一边是空指针、java 是 NPE —— 要的是同一个回答，不是崩 | 解释器补一句「没有 deque 可问时答 NPE」 |

改完 **81/81 逐条相同，一个缺陷也没有**：满时答 `IllegalStateException`、空时答
`NoSuchElementException`、null 一律拒、容量不是正数拒、`drainTo` 至多 0 个就一个也不动、
带时间的问法先问中断、两头各自是自己的一头 —— 全对。

**变异 13 组，10 转红（其中 2 组是「跑到永远」：把放进/取出的中断检查摘掉之后空的
`take`、满的 `put` 就再也没有人来叫醒）、3 组等价**（`/home/xilong/hd8t/tmp/mut44.py`）：

- `OfferFirst` 不看 null —— **等价**，它底下 `PutInAt` 一进门就看过一次；
- 取出之后不唤醒等着腾地方的那条 —— **等价**，等的人每片醒来一次自己会再看一眼，唤醒
  只是让它早一点知道；
- `drainTo` 至多 0 个改成照旧抽 —— **等价**，循环条件 `drained < maxElements` 本身就把
  它挡住了。

转红的 10 组：满时 `Add` 不再答 ISE、空时 `Element` 不再答 NSEE、容量不是正数也照造、
放进/取出不再问中断（各一组）、`RemoveFirstOccurrence` 改成从后往前、剩下的地方不再数
装着几个、`Contains` 改成比指针、`Pop` 改成从尾取、走一遍改成从尾走到头。

### 6.11 这一轮：`CDelayQueue`，修掉一处「谁先被问」

真值表一落地 62 行里红了 3 行，全是**同一件事**（改后 62/62）：

| # | 位置 | 毛病 | 改后 |
|---|---|---|---|
| 1 | `DelayQueue::TakeOut` | 中断检查在循环里，于是 `take()` 在**队列里已经有到期的东西**时先把它取走、根本不问中断；java 是「进门先问」（它的 `take()` 与 `poll(timeout)` 走 `lock.lockInterruptibly()`） | 检查挪到循环之前，一处管住 `take()` 与 `poll(时间)` 两个入口 |
| 2 | 同上 | `poll(0)` 同样先取走 → 答 1 而不是 `!InterruptedException` | 同上 |
| 3 | `DelayQueue::Poll()`（无参） | 它传给 `TakeOut` 的 `interruptible` 是 **true**，而 java 的 `poll()` 走 `lock.lock()`，**根本不问中断** | 改成 false |

改法只动两处：`TakeOut` 循环之前加一次「进门先问中断」，以及 `Poll()` 那一处参数。**循环里那次
检查要留着**（等待途中来的中断由它管）。`Remove()`（无参）走的是 `Poll()`，所以顺带也与 java
一致了（空队列答 `NoSuchElementException`，不理中断）。

**一条不是缺陷的「测试自己的错」**（白跑一轮，值得记）：真值侧用 `isInterrupted()` **不清标志**，
这一边的解释器用 `Thread::Interrupted()` **会清标志**，于是同一条 spec 里第二个 `ic` 答假。

**变异 13 组，12 非绿（其中 2 组是「跑不完」：`DelayOf` 一律答已到期、以及负的时间不夹成 0）、
1 组等价**（`/home/xilong/hd8t/tmp/mut45.py`）。等价那组是「到期判据 `delay <= 0` 改成
`delay < 0`」—— **纳秒级精度下没有能稳定造出来的「恰好这一瞬到期」**，两边答得一模一样，是
真等价，不是用例没写够。

转红的 11 组：进门不问中断、`poll()` 改成管中断、`peek()` 一律答没有、`drainTo` 抽没到期的、
剩下的地方答 0、`contains` 与 `remove` 改成比指针、堆的上滤与下滤各反一次方向、null 不再被拒。

### 6.12 这一轮：`CPriorityBlockingQueue`，修掉一处「摆进去的次序」

真值表一落地 67 行里红了 3 行，全是**同一件事**（改后 67/67）：**照一个集合造出来的队列，
里头摆的次序不对**。java 是整批摆进数组再 `heapify()`（从 `n/2 - 1` 往下下滤），这一边是
逐个 `LetIn`（逐个上滤）。**堆顶一直是对的，所以既有 12 例一次都没红** —— 只有 `toArray()`
与 `iterator()` 才看得见。改法：整批摆进去，再从中间往下 `SiftDown`（一处，只在构造器里）。

**变异 14 组，13 非绿 1 等价**（`/home/xilong/hd8t/tmp/mut46.py`，支持 `python3 mut46.py
<组名子串>` 只跑一组）。**等价那组是「heapify 从最后一个往上建而不是从中间往下」** —— 底下那
一半本来就是叶子、下沉一步不动，结果数组逐字相同，是真等价不是用例没写够。非绿的 13 组里
有两组是**段错误**（「能不能比」那一问被摘掉后拿空指针当 `IComparable` 用），其余转红的是：
构造器改回逐个放、堆的上滤与下滤各反一次方向、null 不再被拒、`peek()` 一律答没有、剩下的地方
答 0、`contains` 与 `remove` 改成比指针、`drainTo` 抽堆尾、进门不问中断、`poll()` 改成管中断。

### 6.13 这一轮：`CCopyOnWriteArrayList`，修掉一处「先答空、还是先答说到头之外」

真值表一落地 76 行里红了 1 行（改后 76/76）：**往一个说到头之外的地方放一整批东西，这一边先答
「这批是空的」**。java 的 `addAll(int, Collection)` 是**先查下标**、然后才判空；这一边的
`AddAll(index, c, changed)` 把两句写反了。只有「下标越界 + 集合为空」这一个组合看得出来，既有 9 例
一次都没红。改法就是把越界那一句挪到「空则答 false」之前（一处）。

**变异 13 组全部非绿，没有等价变异**（`/home/xilong/hd8t/tmp/mut47.py`，支持
`python3 mut47.py <组名子串>` 只跑一组）。**其中五组是段错误**：`Add(int,e)` / `Get` / `Set` /
`RemoveAt` 不查下标（越过 vector 末尾）、`Walk` 不查集合是不是 null、以及**走法照列表本身走而不是
照拷贝走**（那份拷贝随后被走法自己 `delete` 掉，列表头上就是别人已放掉的那块）。转红的八组是：
本批改的那处改回去、`addIfAbsent` 与 `addAllAbsent` 不再问「在不在」、`SameThing` 改成只比指针、
走法的 `remove()` 不再被拒、`removeAll` 的判据反过来、`clear()` 空转。

### 6.14 这一轮：`CCopyOnWriteArraySet`，51 行逐条相同

**没有抓到缺陷**。这个 set 是「一张单子」上的那一层：`Add` 走 `AddIfAbsent`、`AddAll` 走
`AddAllAbsent` 且答「有没有真的放进去」，其余九个方法直接转过去 —— java 的 `CopyOnWriteArraySet`
正是这么写的，所以 51 行一行不差。

**变异 13 组全部非绿、没有等价变异**（`/home/xilong/hd8t/tmp/mut48.py`，支持
`python3 mut48.py <组名子串>` 只跑一组）：`Add` 不问在不在、`AddAll` 不问在不在、「有没有放进去」
一律答真、构造器改成照原样抄进来而不去重、`remove` 不真删、`removeAll` 与 `retainAll` 互换
（两组）、`clear` 空转、`contains` 一律答不在、`containsAll` 一律答在、`GetSize` 一律答 0、
`IsEmpty` 一律答空 —— 12 组转红，**1 组段错误**（`GetIterator` 不向底下那个 list 要走法，交回的
是没有的走法，用例一走它就解引用空指针）。

**一处本来会是等价变异、因此换掉了的**：把 `Constructor(ICollection*)` 里那句明写的空检查摘掉并
不是等价的错判 —— 底下 `AddAll(nullptr)` → `AddAllAbsent` → `Walk` 还会再答一次 NPE，两边回答一
样（防御性检查，底下还有一层）。所以那一组改成「构造器照原样抄进来而不去重」，`nc:1,1,2` 立刻从
size 2 变 3（转红）。

### 6.15 这一轮：`CArrayBlockingQueue`，走法上的「把它拿出来」

**抓到一处真缺陷**：`BlockingQueue::Itr::Remove()` 答 `UnsupportedOperationException`，而 java 的
`ArrayBlockingQueue.Itr.remove()` **真的把那个东西从队列里拿掉**。改前 71 行里 11 行红、既有 9 例
一条都没红，改后 71/71。**同一处毛病的另一半是 `RemoveAll`/`RetainAll` 答真却一个不动**（它们就是
「走一遍 + 用走法拿掉」），修一处两族一起对上。

**变异 13 组，11 非绿 2 等价**（`/home/xilong/hd8t/tmp/mut49.py`，支持
`python3 mut49.py <组名子串>` 只跑一组）：9 组转红、**2 组段错误**（走法不记「刚交出去的那个」就拿
它 → 越界；`drainTo` 不查集合是 null → 空指针）。**两组等价都查清了是「本来就没有可观察的差别」，
不是用例没写够**：(1) `Remove(obj)` 里那句 `mNotFull.notify_all()` 摘掉 —— 这个队列的等待是
**`WaitASlice`：一次只等 1 毫秒**（为了中断叫得醒）就回到循环再看一眼，所以不通知只是晚一毫秒被
发现；(2) `Offer` 里那句「拒 null」摘掉 —— 底下 `PutIn` 一进门还有一层（防御性检查，底下还有一层，
与第四十八批 COWAS 那一处同族）。

**一处差别记下来没改**：java 的走法照队列本身走，这一边照拷贝走（`ik;iw` 那 4 行不同，写在
§4.25）。java 的 `Itr` 拿的是环形数组的下标，这一边是 `std::deque`，下标会漂，照搬只会对上一半。

### 6.16 这一轮：`CSynchronousQueue`，一个从不持有东西的队列

**抓到三处真缺陷**（改前 45 行里 3 行红 + 既有 11 例里 1 例红 + 自写 1 例红，改后 13/13）：
走法上的「把它拿出来」答 UOE 而 java 答 ISE；倒进自己不拒（java 答 IAE，**同一件事
`BlockingQueue` 那一族里是查了的** —— 自己人不一致照例是最快的线索）；「倒出来而没问倒出
几个」被当成 NPE（java 用返回值，这里用出参，这一行没进表，另写自写一例守住两处 drain）。

**改了一条既有断言**（披露）：`WhatIsAskedOfOneTheMomentItIsMade` 锁的正是「走法 remove 答
UOE」。

**变异 13 组，12 非绿 1 等价**（`/home/xilong/hd8t/tmp/mut50.py`，支持
`python3 mut50.py <组名子串>`）：8 组转红、**4 组是「跑到永远」**（走法谎称还有下一个、
往里放「没有」不再被拒、以及 offer/poll 的负时间不再夹成 0 —— 后两组正是第三十八至四十批
在另外三个类上修过的同一族毛病，这一边本来就是对的）。**等价那组是摘掉 `Meet` 进门的中断
检查：等待途中循环里那句照样问得到，与第四十一批 `Condition::WaitFor` 那一处同族**（两处
同样的话守着同一件事，只摘一处会被另一处补上）。

**一个流程教训（本轮踩到，第二次）**：变异脚本的基线必须自己先 `make libcore` 再跑 —— 我
恢复源码（`.after`）之后没有重编，第一遍 13 组里有 12 组跑的是**旧的那份 .so**，基线本身就
是 10/13，整轮作废。**「恢复源码」之后一定跟着「重编 + 跑一遍基线」。**

### 6.17 这一轮：`CLinkedBlockingQueue`，与 ABQ 同一份实现的那一个

**没抓到缺陷**：85 行真值里 83 行进表，逐条相同。它是第四十九批改过的 `BlockingQueue` 的另一
个 coclass（`CLinkedBlockingQueue.h` 全文只有一行 `Coclass(...), public BlockingQueue {}`），
那一处「走法上的把它拿出来」在两个类上一起生效，本批把判据补到了这一边（表里 `irx` 那 7 行：
走一步再拿掉，java 答走到的那一个且队列少一个）。

**变异 13 组全部非绿、没有等价变异**（`/home/xilong/hd8t/tmp/mut51.py`，支持
`python3 mut51.py <组名子串>`）：9 组转红、**1 组段错误**（drainTo 不查「倒进去的是不是没有」
→ 空指针）、**3 组「跑到永远」**（offer/poll 的负时间不再夹成 0 —— 正是第三十八至四十批在
另外三个类上修过的同一族毛病，这一边本来就是 `nanos > 0 ? nanos : 0`；以及 **drainTo 不再拒
「倒进自己」→ 它在自己持着锁的时候去叫 take，于是自锁** —— 那一行本来是它的保护）。

**两条脚本坑（本轮都踩到）**：(1) 同一句 `if (interruptible && Thread::Interrupted())` 在这个
文件里有四处，其中两处缩进是 8 个空格（在等待的循环里），按 4 空格写锚点只能匹配到进门那两
处 —— 序号要按匹配到的算；(2) **改完锚点之后，下一次补丁的 old 文本要按改过的样子写**（我
第二版补丁静默没匹配，于是那一组一直是 NOT APPLIED）。

**下一轮候选**：`CThreadPoolExecutor`(9/104)、`CConcurrentSkipListMap/Set`（skiplist 目录已有
测试）、`CLinkedBlockingDeque` 的有界/无界两份（`LinkedBlockingDequeBoundedTest` /
`LinkedBlockingDequeUnboundedTest`，与 §4.27 那条 `remainingCapacity` 的差别同族）。

### 6.18 这一轮：`CTimeUnit`，七种数时间的方式

**抓到一处缺陷**：`TimedWait` 与 `TimedJoin` 先问「等谁」、后问「等多久」，而 java 先问时间
—— 见 §4.28。真值 242 行里 239 行进表，改前 28 行红（`tjn:0` / `tjn:-1` / `twn:0` /
`twn:-1` 各七行：java 答「什么都没发生」，这一边答 NPE），改后 239/239，既有 10 例也一次没红。

**变异 14 组，13 非绿 1 等价**（`/home/xilong/hd8t/tmp/mut52.py`，支持
`python3 mut52.py <组名子串>`）：11 组转红（两头不夹 → 8/11 与 6/11、舍入朝负无穷 → 6/11、
睡/等的非正数不再当场答 → 各 9/11、等的东西不在不再被拒 → 9/11、`GetName` 串一位 → 9/11、
`ToString` 改小写 → 9/11、`GetUnit` 答下一个 → 7/11、`Convert` 反过来 → 8/11、一秒改小一千
倍 → 6/11）、**1 组段错误**（`TimedJoin` 不再拒没有的线程 → 空指针）、**1 组跑到永远**
（「等的时间不是正数仍然去等」→ `tjc` 那 14 行 join 正问着的这条线程，等到永远）。

**两条变异上的教训（本轮都踩到）**：

1. **变异全绿未必是用例没写够，也可能是表里没有那种组合**。「等的时间不是正数仍然去等」
   那一组一开始 11/11，原因是 190 行的表里从来没有「一条真的线程 + 不是正数的时间」这种
   组合 —— `tjn` 只问过 `1`（线程不在，还没轮到问时间就被拒了）。补上 `tjc`（join 正问着
   的这一条线程，传 0 与 -1）之后它立刻变成「跑到永远」。**给「不是正数就不等」这类分支补
   判据时，要想清楚另一半参数是不是被前面那一层拒绝挡住了。**
2. **「在不能等的东西上等不再被拒」那一组是真的等价变异，不是覆盖缺口**：表里那个「没人握
   着它的锁」的对象本身就是一个 `TimeUnit`，它继承 `SyncObject`、**本身就是 `ISynchronize`**，
   摘掉那句检查之后底下的 `SyncObject::Wait` 照样答 `IllegalMonitorStateException` —— 底下
   还有一层（「防御性检查，底下还有一层」第四次遇到）。真值表问不到「根本不是 `ISynchronize`
   的对象」，因为 **java 里任何对象都能被 wait**，没有这种东西可问。

**下一轮候选**：`CThreadPoolExecutor`(9/104)、`CConcurrentSkipListMap` /
`CConcurrentSkipListSet`（skiplist 目录已有测试；jsr166 的 Map 60 / Set 41 / SubMap 92）、
`CLinkedBlockingDeque` 的有界与无界两份（`LinkedBlockingDequeBoundedTest` /
`LinkedBlockingDequeUnboundedTest`，与 §4.27 那条 `remainingCapacity` 的差别同族）。

### 6.19 这一轮：`CConcurrentSkipListMap` 与 `CConcurrentSkipListSet`

**抓到两处缺陷**（见 §4.29）：空表的最小与最大该被拒而不是答「没有」；以及「键说不出自己在
哪儿」在什么时刻被拒 —— 根因是**比的方向反了**。真值 58 行，改前 13 行红（map 7：空表
`fk` / `lk` 四行、空表 `gx` 一行、表里有东西时 `ckx` / `rmx` 两行；set 6：空表 `sf` / `sl`
四行、表里有东西时 `cox` / `rox` 两行），改后 58/58。`testSkipList` 8/8（6 → 8）。

**改了既有的两处断言（披露）**：`WhatIsAskedOfOneTheMomentItIsMade` 与
`TakingOutAndTakingAway` 里那两句「空表的 `FirstKey` 答 NOERROR 且交回空指针」，锁的正是被
改掉的那种回答，已改成 `como::util::E_NO_SUCH_ELEMENT_EXCEPTION`（java 实测：空表问
`firstKey()` 抛 `NoSuchElementException`）。

**变异 14 组全部非绿、没有等价变异**（`/home/xilong/hd8t/tmp/mut53.py`，支持
`python3 mut53.py <组名子串>`）：10 组转红、**4 组段错误**（不再拒说不出自己在哪儿的键 → 走
法拿到空指针；空表的 `FirstKey` 不再拒 → `mHead->mForward[0]` 是空还要取它的 `mKey`；
`Remove` 不断链；`Clear` 不清）。

**一个探针自己的坑（本轮踩到）**：`rm:` 是三个字符而 `g:` 是两个，取参数时写 `substring(2)`
会把冒号也取进去，`Integer.valueOf(":1")` 抛 `NumberFormatException` —— 症状是「整张表里
凡是要拿掉一个键的行全答 !NumberFormatException」，一眼像实现在拒。

**下一轮候选**：`CThreadPoolExecutor`(9/104)、`CLinkedBlockingDeque` 的有界与无界两份
（`LinkedBlockingDequeBoundedTest` / `LinkedBlockingDequeUnboundedTest`）。

### 6.20 这一轮：三份原子数组

**逐条相同、没有抓到答错的**：83 行真值（integer 46、long 19、reference 18）。
`testAtomicIntegerArray` 8/8（7 → 8）、`testAtomicLongArray` 8/8（7 → 8）、
`testAtomicReferenceArray` 7/7（6 → 7）。

**一处改了但真值看不见的（披露）**：`AddAndGet` 的加法改成按同宽的无符号算 —— 见 §4.30。
把改动摘掉三个二进制照旧全绿，所以**不要当成抓到一个缺陷**：改的是得出答案的那一步，不是
答案本身。

**变异 16 组全部非绿**（`/home/xilong/hd8t/tmp/mut54.py`，支持
`python3 mut54.py <组名子串>`，一次跑三个二进制、按 整数/长整数/东西 三段报）：13 组转红、
**3 组崩溃**（不再拒不在行里的那个位置 → 越界取 `mValues[i]`）。另外两组是把本轮的改动摘
掉，两组都全绿 —— 就是这个差别本身在出货树上没有可观察的后果。

**一个脚本坑（本轮踩到，代价很大）**：变异脚本的「还原」第一版按文本读进来、按文本写回，
结果 `AtomicIntegerArray.cpp` 与 `AtomicLongArray.cpp` 被写成了 `AtomicReferenceArray.cpp`
的内容，最后一次 `make libcore` 因此编不过、`.so` 停在最后一组变异上，收尾那句 sanity 报的
是假故障。**还原一律按字节**：`open(...,'rb')` 读进来、按字节写回、写完再读一遍跟原字节比；
锚点里的换行按该文件自己的 `\r\n` / `\n` 换。

**下一轮候选**：`CLongAdder` / `CDoubleAdder`（有实现，既有 6 例与 5 例，jsr166 13 / 11）、
`CAtomicReference`（10）、`CAtomicStampedReference`（7）/ `CAtomicMarkableReference`（7）、
`CExecutors`（jsr166 `ExecutorsTest` 32）。

### 6.21 这一轮：两个累加器

**逐条相同、没有抓到答错的**：39 行真值（long 22、double 17）。`testLongAdder` 6/6
（5 → 6）、`testDoubleAdder` 5/5（4 → 5）。

**变异 14 组，13 组转红、1 组等价**（`/home/xilong/hd8t/tmp/mut55.py`，一次跑两个
二进制按两段报）。等价那组是「总数不把 base 算进去」—— 这一边的 `mBase` 除了
`SumThenReset` 的 `exchange(0)` 之外从来没人写，恒为 0（java 在没人抢的时候加在 base
上，这一边一律加进槽里），所以摘掉它没有可观察的差别，**不是用例没写够**。

**一个脚本自己的坑（本轮踩到，会报假故障）**：变异脚本按 `[  PASSED  ] N tests.` 数
通过了几例，而**只剩一例时 gtest 写的是 `1 test.`（单数）**，匹配不上就被当成「崩了」
报 `CRASH rc=1`（rc=1 只是有用例红）。改成正则 `tests?\.`。**凡是报 `CRASH rc=1` 的
都是这个假报警**；`rc=-6` / `rc=-11` 是负数（真信号），不受影响。

**下一轮候选**：`CAtomicReference`(10)、`CAtomicStampedReference`(7) /
`CAtomicMarkableReference`(7)、`CExecutors`（jsr166 `ExecutorsTest` 32）、
`CThreadPoolExecutor`(9/104)。

### 6.22 这一轮：三个原子引用

**逐条相同、没有抓到答错的**：56 行真值（reference 20、stamped 19、markable 17）。
`testAtomicReference` 8/8（7 → 8）、`testAtomicStampedReference` 8/8（7 → 8）、
`testAtomicMarkableReference` 7/7（6 → 7）。

**变异 15 组全部非绿**（`/home/xilong/hd8t/tmp/mut56.py`，一次跑三个二进制按三段
报）：14 组转红 + **1 组段错误**（`Get` 一律交回「没有」→ 既有用例拿它去取值，空
指针）。没有等价变异。

**补上了第五十四批留下的那个口子**：那一批 `AtomicReferenceArray` 的表里三个东西
的值各不相同，于是「按同一个」与「按值相等」分不出来。这一批给每个东西都再造一个
「跟它一样多但不是它」的，`n:#1;cas:#1e=#2` → false 这一行把 java 的「按引用比」
钉住 —— **凡是按引用比的地方，都要留这样一行**。

**下一轮候选**：`CExecutors`（jsr166 `ExecutorsTest` 32）、
`CThreadPoolExecutor`(9/104)、`CLinkedBlockingDeque` 的有界变体。

### 6.23 这一轮：`containsValue` 认的是 equals，`CConcurrentSkipListSet` 的去重由多线程来问

**一处缺陷**（真值 `/home/xilong/hd8t/tmp/jprobe/SL51.java`，本机 OpenJDK）：见 §4.29 第 3
条。`testSkipList` 10/10（8 → 10）。

**为什么真值表问不到它**：表里的每一行都是一条线程走完的一串操作，而「两个不是同一个东西
的值彼此答相等」这件事要一个**自己有 equals 又不能排序**的值才问得出 —— 表里那种「说不出
自己在哪儿」的值（`NewThingThatCannotBeOrdered`，一个 list）只有 `Object` 那份 equals，
java 照 `Object.equals` 答 false，正好和这一边比「是不是同一个」的答案一样。所以这一条不
在表里，单写成一例，值是一个实现 `IRunnable` 与 `Equals`、不实现 `IComparable` 的
`EqualByNumber`；另用两个 `Integer`（10 与 11）做对照 —— 那两个能排序，改前改后都答对。

**两个编译上的坑（写同类用例会再用）**：`Runnable` 同时站在 `SyncObject` 与 `IRunnable`
上，于是它站 `IInterface` 站了**两次** —— 一个 `EqualByNumber*` 交不成 `IInterface*`
（「ambiguous base」），要交 `IRunnable*`（`AutoPtr<IRunnable>` 持有）；另外
`IID_IRunnable` 在 `como::core` 里，测试文件要 `using como::core::IID_IRunnable;`。

**另一条用例（自写，非 jsr166 搬来）**：`OnlyOneOfManyThreadsAddingTheSameThingIsToldItWentIn`
—— set 的「去重」在单线程真值表里一行也问不到（表里的每个 spec 都是一条线程走完，`add`
对「已经在里头」答 false 那一行需要一个已经装着东西的表，看不出两条线程同时放会怎样）。
8 条线程各把同一个数放 100 次：被告知放进去了的次数恰为 1、size 恰为 1；再各放自己的数，
size 必须是 9。变异（把 `Add` 里 `*added = SUCCEEDED(ec) && (nullptr == held)` 改成
`*added = SUCCEEDED(ec)`）后该例红：800 对 1、800 对 8。**凡是有「去重」语义的并发容器都
该问这一句。**

**回归**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3128** 例（上一轮 3127，
正好 +1）。

**下一轮候选**：`CExecutors`（jsr166 `ExecutorsTest` 32）、`CThreadPoolExecutor`（jsr166
`ThreadPoolExecutorTest` 104，这一边接口面较窄）、`CLinkedBlockingDeque` 的有界变体。

### 6.24 这一轮：`CConcurrentLinkedDeque`，78 行真值逐条相同

**没有抓到缺陷**。`testConcurrentLinkedDeque` 13/13（12 → 13），新加的那一例是
`WhatJavaAnswersOfADequeWithTwoEnds`（真值 `/home/xilong/hd8t/tmp/jprobe/cld57.txt`，
78 行，一排一行，§4.6 有这一张表覆盖了什么）。

**为什么值得重做一遍**：第十五批那 12 例是「一条一条问过 JDK」写下的，问的是单个
方法；这一张问的是**一串操作之后**的样子（放三个、取两个、再按「等于什么」取走、
再看两头、再走一遍），两端与「该答错还是该答空」这几族在串起来之后才容易露出方向
上的错 —— 变异里转红最多的一组（16 行）正是「放进去的那一端换一头」。

**写这张表的两个坑**：(1) 元素一律用文本，`z` 是「不在那里」的记号，所以**表里不能
有叫 z 的元素**（第一批真值里 `a:x;a:y;a:x;a:z` 那几行的 `z` 被当成空句柄，整行答
`!NullPointerException`）。(2) `nc:` / `ad:` 这类「给一个集合」的步骤，空串是要一个
**空集合**而不是「没有集合」，「没有集合」另写 `adz` / `nc:z`。

**一条 java 事实（与既有那 12 例写的一致，但值得再记一次）**：这个 deque 的
`remove(null)`、`removeFirstOccurrence(null)`、`removeLastOccurrence(null)` 一律答
`NullPointerException`，而 `contains(null)` 答 false 且不拒 —— 放进来的那些一律拒空，
问在不在的一律不拒。

**回归**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3129** 例（上一轮 3128，
正好 +1）。

**下一轮候选**：`CLinkedTransferQueue`（§4.7，56 → 迁 42，13 例；`transfer` 要等一条
线程来接，真值面比这一个窄）、`CExecutors`（jsr166 `ExecutorsTest` 32，这一边只有三个
静态方法）、`CConcurrentHashMap` 的 Java 8 那一半。

### 6.25 这一轮：`CLinkedTransferQueue`，83 行真值逐条相同

**没有抓到缺陷**。`testLinkedTransferQueue` 14/14（13 → 14），新加的那一例是
`WhatJavaAnswersOfAQueueThatHandsOneOver`（真值 `/home/xilong/hd8t/tmp/jprobe/ltq57.txt`，
83 行，一行一串操作，§4.7 有这一张表覆盖了什么）。

**这一张表补上了 §4.7 里「未覆盖」的一条**：`testAddAllSelf`（把队列自己加进自己）——
表里 `n;a:1;ads;ta;sz` 那一行就是它，`AbstractQueue::AddAll` 本来就有那句拒自己的检查。

**真值面比 `ConcurrentLinkedDeque` 那一张还宽一点**：这个队列放进去一律不等（无界），
所以 `put` / `add` / `offer` 单线程全能问；要等的是 `transfer` 与 `take`，表里一步也
没问它们（那几个由既有的 `HandingOneOver...` 与 `AHandOver...` 那四例守着）。
**「没人来接」的那一族是这张表的重点**：`ttt:1:10`（没人来，等满时间）之后队列里一个
也不留 —— 东西被**取回去**了，java 的说明里没写这一句，是第十六批在 JDK 上量出来的。

**变异 22 组，18 组转红 + 3 组跑到永远 + 2 组等价**（`/home/xilong/hd8t/tmp/mut58.py`，
其中一组改在 `AbstractQueue.cpp`）。跑到永远的三组：`dts`（倒进自己）不再被拒，以及
`TryTransfer` 与 `Poll` 里那句 `nanos > 0 ? nanos : 0` 不再把不是正数的时间夹成 0 ——
负时间于是落进「一直等」，正是第三十八至四十批在另外三个类上修过的同一族毛病，这一边
本来就是对的。**等价的两组**：(1) `HasWaitingConsumer` 一律答没人等 —— 这张表每条都是
一条线程走完，从来没有人等过，`hw` / `wc` 两列恒为 false / 0（这两问由既有的
`HowManyThreadsAreWaitingForOne` 那条多线程用例守着）；(2) 构造器不查集合是空 —— 底下
`AbstractQueue::AddAll` 还有一层（「防御性检查，底下还有一层」第四次遇到）。

**两个写这张表的坑**：(1) `dtm:N` 这类带参数的步骤要用 `StartsWith("dtm:")` 而不是
`Equals("dtm")` —— 第一版写错，`dtm` 那 4 行整族答 `!UnknownStep`。(2) `rm`（把队头
取出来）在 `IQueue` 上是 `[out] IInterface**`，它交的是**它自己的那一份引用**
（`x.MoveTo(head)`），接住之后要把那一份还回去。

**一条 java 事实**：`poll()`（不带时间）完全不管中断，而 `poll(时间)` 与
`tryTransfer(时间)` 都是进门先问中断 —— 与第四十五批 DelayQueue 那一族同形；
`tryTransfer`（不带时间）也不管中断，它压根不等。

**回归**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3130** 例（上一轮 3129，
正好 +1）。

**下一轮候选**：`CExecutors`（jsr166 `ExecutorsTest` 32）、`CConcurrentHashMap` 的
Java 8 那一半、`CLinkedBlockingQueue` 的有界变体。

### 6.26 这一轮：`CLinkedHashMap`，3718 行 java 真值逐条相同

**没有抓到缺陷**。`testLinkedHashMap` 22 → 23 例，新加的那一例是
`WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes`（真值
`/home/xilong/hd8t/tmp/jprobe/lhm59.txt`，3718 行）。

**第五十九台真值机用的是第十四台那一份底座（`and15`），一个字都不用改** —— 第三十六批
为 `CHashSet` 拷进去的九个 java.util 类里就有 `LinkedHashMap.java`（`HashMap` 的树化
节点长在 `LinkedHashMap` 的条目上，所以它本来就在）。探针 `LHM59.java` 把 `HashMap`
换成 `LinkedHashMap`，只多两样东西：**「最老的那一对」这一问**（java 那边是走一遍的
第一项，这一边是 `ILinkedHashMap::GetEldest`）与 **`get` 这一步操作**（在「按问到的
次序」排的那一种表上，读一次就是访问一次，会把那一对挪到末尾）。

**真值表里 `LinkedHashMap` 与 `HashMap` 不一样的地方只有两处**（其余问答逐字一样）：
走一遍的次序，以及最老的那一对是谁。**所以「哈希不折高半」这一组在 `HashMap` 那台转红、
在这一台是等价变异** —— 折高半只改桶位，而这张表问的每一样（走一遍、三个视图、
`toString`、`hashCode`）都按链表走或按对求和，与桶位无关。（真等价，不是用例没写够。）

**变异 12 组，9 转红 + 2 段错误 + 1 等价**（`/home/xilong/hd8t/tmp/mut59.py`，其中两组
改在 `HashMap.cpp`）。段错误的两组是「删掉一对之后不断链」与「清表只清哈希表不清链表」
—— 链表上留下已被放掉的条目，走一遍就解引用它。转得最多的是「最老的那一对答成最后
放进去的那一对」（492 行）。

**两条 java 事实（写同类测试会再用）**：(1) **「问一个键在不在」不是一次访问**
（`containsKey` 不挪动那一对），而 `get` 是；(2) **放进一个已经在那里的键也算一次
访问**（java 的 `putVal` 在 `e != null` 那一支也调 `afterNodeAccess`）—— 这一边由
`HashMap::PutVal` 里那句虚函数回调管着，几个入口都从那一处进，改一处就够。

**一个探针自己的坑（第三十七批那条又遇到一次）**：spec 里写的是「操作」，`has:`
（问一个键在不在）本来只是「问」，写进 `newa:16,0.75;a:1=10,2=20,3=30;has:2` 之后 java
侧抛 `RuntimeException`，整条 spec 的一百来行全是 `!RuntimeException` —— 一眼像实现
错了。修法是让 `has:` 在探针里也能当操作（它本来就该能：问在不在不改动任何东西）。

**回归**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3131** 例（上一轮 3130，
正好 +1）。

**下一轮候选**：`CLinkedHashSet`（`and15` 底座现成，与 `LinkedHashMap` 同一台，既有
测试目录 `test/libcore/como/util/linkedhashset`）、`CHashtable`、`CTreeMap`/`CHashMap`
里真值表还没问到的那一族（`Replace` / `GetOrDefault` 在 `IMap` 上没有，所以 `HashMap`
那台当初整族没进表）。

### 6.27 这一轮：`CLinkedHashSet`，3170 行 java 真值逐条相同

**没有抓到缺陷**。`testLinkedHashSet` 15 → 16 例，新加的那一例是
`WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes`（真值
`/home/xilong/hd8t/tmp/jprobe/lhs60.txt`，**3170** 行）。

**第六十台真值机是第十六台（HashSet 那台）的探针换一个类名的结果，一个字都没改** ——
`and15` 底座里 `LinkedHashSet.java` 本来就在（`HashSet` 的 readObject 提到它、
`HashMap` 的树化节点长在 `LinkedHashMap` 的条目上）。探针 `LHS60.java` 是
`HS36.java` 把 `HashSet` 换成 `LinkedHashSet`，**问法一个字都没动**：`IHashSet`
与 java 的 `Set` 在这一点上完全对口。与 HashSet 那张表的差别只在 `it`（走一遍）
与 `ta`（交出数组）两列答的次序 —— 其余问答逐字相同。

**一处差点漏掉的（值得记）：有一组「等价变异」其实是真值里没问到那一族。**
第一版表里 `newc:`（带着 room 造的）那族全是不带操作的空集、或者只放小整数，
而**小整数的哈希序恰好就是放进的次序**（桶号是 `值 & (表长-1)`），于是「把底下
保序的那张表换成不保序的那张」那一组变异**是绿的**。补了三条跨过表长的 spec
（`"newc:16,0.75;a:5,3,1,9,17"` 之类）之后它转成 9 行红。**变异不转红时，除了想
「这一处有没有可观察的差别」，也要想「这一族问到了没有」。**

**变异 13 组，12 转红 + 1 段错误，没有等价变异**（`/home/xilong/hd8t/tmp/mut60.py`：
三组在 `LinkedHashSet.cpp`、八组在 `HashSet.cpp`、两组在 `HashMap.cpp`）。段错误
那组是「照一个不在那里的集合造，却不先看一眼」—— 底下 `HashSet::Constructor(c)`
那一条路根本不走（`LinkedHashSet` 只借它的容量那一支），所以摘掉这一句就是
空指针。**HashSet 那八组里转得最多的是「在里的说成不在」（292 行）与「照集合
放进去的一个也没放」（286 行）。**

**两条 java 事实（写同类测试会再用）**：这个 set 底下是一张 `LinkedHashMap`，
**元素放在键上、值恒是同一个 PRESENT**，所以 `Add` 交回的「放进去了没有」是
「原来那个位置上有没有东西」而不是「现在有没有」；**走一遍的次序与交出数组的
次序是同一个次序**（`AbstractSet::ToArray` 走的就是那一个走法），表里 `it` 与
`ta` 两列恒等。

**回归**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3132** 例（上一轮
3131，正好 +1）。

**下一轮候选**：`CHashtable`（既有测试目录 `test/libcore/como/util/hashtable`，
jsr166 没有它、harmony 有 `HashtableTest`）、`CTreeMap`/`CHashMap` 里真值表还没
问到的那一族（`Replace` / `GetOrDefault` 在 `IMap` 上没有，所以当初整族没进表）。
`and15` 底座现在还剩 `AbstractMap`/`AbstractSet`/`AbstractCollection` 三个没被
单独问过。

### 6.28 这一轮：`CHashtable`，2880 行 java 真值逐条相同

**没有抓到缺陷**。`testHashtable` 21 → 22 例，新加的那一例是
`WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes`（真值
`/home/xilong/hd8t/tmp/jprobe/ht61.txt`，**2880** 行）。

**第十七台真值机（`and16`，一台独立的底座）**：`java/util/Hashtable.java` 只 import
了 `java.io.*` 与 `java.util.function.*`，换 package 名 + 补 `import java.util.*`
就编过 —— 只动了三处 `Collections.synchronizedXxx(集合, this)` 的两参形式（那个形式
不对包外，换一参的，与第四台 Vector 那一处同一个坑）。**它不依赖 HashMap /
AbstractMap 那一套**，所以没并进 `and15`，另起 `/home/xilong/hd8t/tmp/jprobe/and16/`。

**这张表问的与 HashMap 那台（第十五台）的分别（写同类测试会再用）**：
- **链上后放的在先**（`AddEntry` 把新对插在链头），HashMap 是后放的在后；
- **`Enumerator`（`keys()` / `elements()` / 三个视图的走法）从表的末尾往前走**
  （`mTable[--i]`），所以 `{1=10, …, 8=80}` 走出来是 `8=80, 7=70, …, 1=10`；
- **键与值都不许「没有」** —— `put` / `get` / `remove` / `contains` / `containsKey` /
  `containsValue` 对 null 一律 NPE（HashMap 那张正相反，`null` 是一个正常的键）；
- 桶号是 `(hash & 0x7FFFFFFF) % 表长`，与 HashMap 的 `h ^ (h >>> 16)` 拆高半不同。

**一处差点漏掉的（值得记）：又有一组「变异不转红」是真值里没造出那个形状。**
「Rehash 搬桶时从前往后」那组第一次是绿的 —— 本表 rehash 那一次（表长 11 → 23）
**没有任何两个旧桶落到同一个新桶**，遍历方向于是没有可观察的差别。补了一条 spec
（前 11 个放 1..10 与 24、第 12 个触发挪窝，于是 1 与 24 在旧桶 1 与 2 而新桶都是 1）
之后它转成 12 行红。**这是第六十批那条（「变异不转红先想这一族问到了没有」）的第二次
印证 —— 一条 spec 就能把一组变异从绿变红，比加一百行断言有用。**

**变异 15 组全部非绿、没有等价变异**（`/home/xilong/hd8t/tmp/mut61.py`）：10 转红 +
4 段错误 + 1 算错。**段错误的四组**：放进去了却不记个数、新对不插在链头（旧链丢了，
走一遍解引用它）、照一张不在那里的表造（`t->GetSize` 是空指针）、「放进的什么都没放」。
**算错那组是 SIGFPE（rc=-8）**:「构造器不查容量是负数」—— `Array<HashtableEntry*>(-1)`
之后 `% mTable.GetLength()` 成了除以零。**转得最多的两组是「负载因子不是正数也不拒」
（162 行）与「不为 null 的键不再被拒」（134 行）。**

**一个解释器自己的坑（白跑一轮）**：`p:~=10` 这一步要把 `=` 处截断再取键，我第一版
忘了 `*eq = 0`，于是 `atoi("~=10")` 得 0、「不在那里」的键变成一个 0 被放了进去 ——
**症状是 null 那一族 134 行全答 `~` 而不是 `!NullPointerException`，一眼像实现不拒
null**，而 `Hashtable::Put` 明明有那句检查、既有用例 `TestNothingIsAKeyNorAValue`
也正守着它。**凡是 `k=v` 这种一步带两段的编码，切开之后两段都要单独取**（第三十五批
「`String(op, colon - op)` 取的是冒号之前」是同一族）。

**回归**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3133** 例（上一轮
3132，正好 +1）。

**下一轮候选**：`CTreeMap` / `CHashMap` 里真值表还没问到的那一族（`Replace` /
`GetOrDefault` 在 `IMap` 上没有，所以当初整族没进表）；`CLinkedBlockingQueue`（与
`CArrayBlockingQueue` 同一份 `BlockingQueue.cpp`，既有 blockingqueue 目录已有一批）。
`and16` 这台底座还能带 `java.util.Vector`（第四台 `and4` 已有）与 `java.util.Stack`。

### 6.29 这一轮：`CConcurrentHashMap`，4268 行 java 真值，抓到一处缺陷

**缺陷（一处，改前 55 行红、改后 4268/4268）**：带负载因子造表时，**负载因子不是个
数（NaN）不拒**。java 判的是「不比零大」（`!(loadFactor > 0.0f)`），这一边判的是「不
比零小」（`loadFactor <= 0.0f`）—— 而**一个不是数的东西既不比零大也不比零小**，于是
`new ConcurrentHashMap(16, Float.NaN)` java 答 `IllegalArgumentException`，这一边收下
并造出一张空表。改法：加 `Math::IsNaN(loadFactor)`，**一处**（三参构造器；两参那一支
转调它）。**同一句检查在 `Hashtable` 与 `HashMap` 的构造器里本来就有** —— 「自己人不
一致」照例是最快的线索（第六十一批 `Hashtable` 那台就问过这一族）。

**第六十二台真值机**：`java.util.concurrent.ConcurrentHashMap` 本机 JDK 直接当真值
（java.util.concurrent 那批都没有 Android-changed，照第四十一批以来的老规矩）。探针
`/home/xilong/hd8t/tmp/jprobe/ConcurrentHashMap62.java` → `chm62.txt`（**4268** 行，全部进表）。生成
器 `/home/xilong/hd8t/tmp/append_chm62.py`，变异 `/home/xilong/hd8t/tmp/mut62.py`
（17 组，支持子串），文档 `/home/xilong/hd8t/tmp/doc62.py`。

**为什么挑它**：`IConcurrentHashMap` 有 22 个方法，含 **`PutIfAbsent` /
`Remove(key, value)` / `Replace` 两式** —— 正是当初 `HashMap` / `TreeMap` 那两台整族
没问到的那一族（`IMap` 上没有）。既有 45 例是照 jsr166 迁的，没有 java 真值表。

**一条被真值否掉的猜想（别再猜，记下来）**：我以为 java 的 `remove(key, null)` 会答
`NullPointerException`（它的 `remove(Object, Object)` 明写着两个都不许是 null）——
**实际答 false、一个不动**。这一边正是这个语义（注释里写着它专门修过「调用方不问答案
时就落到 `ReplaceNode` 无条件删」），两边逐条相同。**反过来 `remove(null, v)` 是 NPE、
`replace(k, null, n)` 与 `replace(k, o, null)` 都是 NPE** —— null 的规矩是逐条不同的，
不要按一条推其余。

**几条 java 事实（写同类测试会再用）**：**键与值都不许「没有」**（`put` / `putIfAbsent`
/ `replace` / `remove(k)` / `containsKey` / `containsValue` / `contains` / `get` /
`putAll(null)` 一律 NPE），与 `HashMap` 那张相反；**`mappingCount()` 是 Long 而 `size()`
是 Integer**；**`keys()` / `elements()` 两个枚举与三个视图的走法次序相同**（桶号是
`(键 ^ 键>>>16) & (表长-1)`，与 `HashMap` 那一台同一个算法）；**带负载因子的构造器拒的
不是「不比零小」而是「不比零大」**（本批的缺陷）。

**变异 17 组全部转红、没有等价变异**（`/home/xilong/hd8t/tmp/mut62.py`）。转得最多的是
「放进的什么都没放」（929 行）与「不为 null 的值不再被拒」（241 行）。**两组第一版
NOT APPLIED**：锚点取自 `Replace` 而实际要改的是 `PutVal`（同一句
`if (nullptr == key || nullptr == value)` 在文件里有两个）—— **变异脚本必须报 NOT
APPLIED 而不是静默跳过**（第二十六批那条）。

**一个探针自己的坑（白跑一轮）**：`p:1=10,2=20` 这种一步放多对的编码，第一版只按一对
解析 → `Integer.valueOf("10,2=20")` 抛 `NumberFormatException`，**715 行整族染红**
（第六十一批 `p:` 那个坑的同族：凡是 `k=v` 这种带两段的编码，切开之后两段都要单独取，
并且要支持逗号分隔的多对）。

**回归**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3134** 例（上一轮 3133，
+1）。**套件报的是 3109** —— `testBugHuntCollections` 那 25 例的 gtest 汇总行被运行时
DEBUG 日志插断没被解析到（单跑 25/25，第二十五批那条同族噪声），不是回归。
`testConcurrentHashMap` 45 → 46 例。

**下一轮候选**：`CThreadPoolExecutor`（executor 目录 26 例，构造参数的拒绝与 Future 的
回答形状可问，但要避开时间相关的）、`CConcurrentLinkedQueue`（34 例是 jsr166 迁的、
没有 java 真值表）、`CExecutors`。**面窄、不值得再扩的**：`skiplist`（`IConcurrentSkipListMap`
只有 10 个方法，既有两张表共 60 行已经问完）、`concurrenthashmap`（本批已问）。

### 6.30 这一轮：`CAtomicInteger`，1311 行 java 真值逐条相同

**没有抓到缺陷**。`testAtomicInteger` 19 → 20 例，新加的那一例是
`WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes`（真值
`/home/xilong/hd8t/tmp/jprobe/ai63.txt`，**1311** 行全部进表）。

**第六十三台真值机**：本机 JDK 的 `java.util.concurrent.atomic.AtomicInteger`
（java.util.concurrent 那批都没有 Android-changed，照第四十一批以来的老规矩可以直接当
真值）。探针 `/home/xilong/hd8t/tmp/jprobe/AI63.java`，生成器
`/home/xilong/hd8t/tmp/append_ai63.py`，变异 `/home/xilong/hd8t/tmp/mut63.py`
（15 组，支持子串），文档 `/home/xilong/hd8t/tmp/doc63.py`。

**这一张表比前面几张都窄**：一个装着一个数的盒子，可观察的只有「现在装的是几」与每一
个操作交回的那一个数（12 个方法；`ToString` 不在接口上、`hashCode` 两边都不按值重写，
所以两样都没问）。**面窄但每一个数都是定死的** —— 加到头与减到头都照 Java 的 int
回绕（`IncrementAndGet` 从 MAX_VALUE 走到 MIN_VALUE、`AddAndGet(2147483647)` 从 5 走到
-2147483644），不是被拒，也不是换成一个装不下的类型。

**变异 15 组，14 转红、1 等价**。**等价那组记下来（不是用例没写够）**：把 `WrapAdd` 的
`(unsigned int)value + (unsigned int)delta` 改成有符号的 `value + delta` —— **在这台
机器这个编译器上生成的是同一条加法指令，两次跑出来逐字相同**。**同一件事换个形状问才
看得出**：「到头了就夹住而不许回绕」那组立刻转红 228 行。**变异不转红时，除了想「这一
处有没有可观察的差别」（第五十九批那条）与「这一族问到了没有」（第六十批那条），还要
想「换个形状问同一件事」。**

**一条接口上的怪处（记下来，别去改 cdl）**：`IAtomicInteger.cdl` 里惰性写那一个办法拼
成了 **`LzaySet`**（lazy 的前两个字母换了位置），C++ 侧的方法名就是这个拼写；真值表
里那一步的编码照 java 叫 `lz:`，COMО 侧调的是 `LzaySet`。

**顺手确认的一点**：`WeakCompareAndSet` 与 `CompareAndSet` 在这张表上**逐行答同一个答案**
（单线程下没有可观察的差别）。两条都问进表，是为了将来谁改其中一个时另一个还在。

**回归**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3135** 例（上一轮 3134，
+1）。

**下一轮候选**：`CAtomicLong`（同目录 18 例，`IAtomicLong` 的方法面与 `IAtomicInteger`
**逐字相同**，把 `AI63.java` 换一个类型即可，边界换成 64 位的那两个数）、
`CAtomicBoolean`（10 例，面最小：只有 6 个方法）、`CConcurrentLinkedQueue`（34 例是
jsr166 迁的、没有 java 真值表）。

### 6.31 这一轮：`CAtomicLong`，1311 行 java 真值逐条相同

**没有抓到缺陷**。`testAtomicLong` 18 → 19 例，新加的那一例是
`WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes`（真值
`/home/xilong/hd8t/tmp/jprobe/al64.txt`，**1311** 行全部进表）。

**第六十四台真值机是第六十三台那一份换一个类型**：`IAtomicLong.cdl` 的方法面与
`IAtomicInteger.cdl` **逐字相同**（12 个方法，含同一个 `LzaySet` 拼写），所以探针
`AL64.java` 是 `AI63.java` 把 `AtomicInteger` 换成 `AtomicLong`、把两端的数换成 64 位
的那两个（`9223372036854775807` 与 `-9223372036854775808`）—— 一个字的结构都没改。
生成器 `/home/xilong/hd8t/tmp/append_al64.py`（由 `append_ai63.py` 同样换出来），
变异 `/home/xilong/hd8t/tmp/mut64.py`（15 组），文档 `/home/xilong/hd8t/tmp/doc64.py`。
**凡是与另一个类「方法面逐字相同」的类，照一台已经搭好的探针换个类型就能再来一台，
十几分钟的事。**

**一个实现上的差别（不改，记下来）**：`AtomicInteger.cpp` 有一份 `WrapAdd` 做回绕，
`AtomicLong.cpp` **没有** —— 它在每一处就地写
`(Long)((unsigned long long)v + (unsigned long long)delta)`。两处的语义一致（真值表逐
条相同），只是写法不同。**写变异锚点时不要照另一个文件猜** —— 本批 15 组里 9 组第一次
是 NOT APPLIED，全是照 `AtomicInteger` 那份抄的锚点（`WrapAdd(v, 1)`、`Integer` 参数
声明）。

**变异 15 组，14 转红、1 等价**，与 `AtomicInteger` 那台**同形**：等价的又是「把无符号
相加改成有符号相加」（同一条加法指令），而**「到头了就夹住而不许回绕」那组转红 80 行**。
**这是第六十三批那条（「换个形状问同一件事」）的第二次印证。**

**回归**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3136** 例（上一轮 3135，
+1）。

**下一轮候选**：`CAtomicBoolean`（同目录 10 例，面最小：只有 6 个方法 ——
`CompareAndSet` / `Get` / `GetAndSet` / `LzaySet` / `Set` / `WeakCompareAndSet`，
一张表约 200 行）、`CConcurrentLinkedQueue`（34 例是 jsr166 迁的、没有 java 真值表）、
`CThreadPoolExecutor`（executor 目录 26 例）。**换类型就能再来一族的做法还能用在**：
`CAtomicLongArray` / `CAtomicReferenceArray`（与 `CAtomicIntegerArray` 同族，后者已有
真值表）。

### 6.32 这一轮：`CSemaphore` 先问中断，抓到一处缺陷

`Semaphore::Take` 原来只在**等的时候**才问中断（循环里那句
`if (interruptible && Thread::Interrupted())`），于是「中断已经站着、而许可正好有的」
那一次调用会**把许可拿走并答 NOERROR**。java 是先问中断再问有没有许可：
`AQS.acquireSharedInterruptibly` 与 `tryAcquireSharedNanos` 的第一句都是
`if (Thread.interrupted()) throw new InterruptedException();`，所以答
`InterruptedException`、一个许可都不动、中断标志被这次回答用掉。

改法是在 `Take` 进门、**查完「要的个数不是负数」之后**加一句：

```cpp
if (interruptible && Thread::Interrupted()) {
    remaining = 0;
    return como::core::E_INTERRUPTED_EXCEPTION;
}
```

位置有两处讲究：**在「不等的问法」之前**（`TryAcquire(0, unit)` 也要 IE，java 一样），
**在负数检查之后**（java 先答 `IllegalArgumentException`）。

真值（`/home/xilong/hd8t/tmp/jprobe/Sem66.java`，JDK 17）：公平与不公平各五种问法
（`acquire` / `acquire(2)` / `tryAcquire(5000 ms)` / `tryAcquire(2, 5000 ms)` /
`tryAcquire(0 ms)`）**十条全部**答 `InterruptedException`、许可仍是 3；而
`acquireUninterruptibly` 拿走一个（剩 2）且中断标志仍站着。

改前：新用例 `AnInterruptThatIsStandingEndsItBeforeItBegins` 的**十条全红**（26 处失败：
回答、taken、许可数各一处上下）。改后 `testSemaphore` 15/15。变异 2 组全红
（`/home/xilong/hd8t/tmp/mut66.py`）：摘掉进门那一句；以及「被中断带走的人不从排队数里
减掉」—— 后者由 `AThreadThatWaitsForAPermitIsCounted` 抓（那条也扩成公平/不公平各一遍、
两个等待者 2 → 1 → 0）。

### 6.33 这一轮：`CPhaser` 的带时间等待把「时间不是正数」问在了中断之前

`Phaser::WaitForTheNextRound` 的循环里先看 `once`（时间为 0）再问中断，而负数时间被
调用处夹成 0（`nanos > 0 ? nanos : 0`），于是 `AwaitAdvanceInterruptibly(phase, 0 或负数, unit)`
在**中断已经站着**时答的是 `TimeoutException`。java 先问中断：
`awaitAdvanceInterruptibly` 的两个入口都是先进 `doWaitAdvance` 再判时间，所以答
`InterruptedException`、标志被这次回答用掉。

改法：把循环里那句 `if (interruptible && Thread::Interrupted())` 挪到 `once` 之前。

真值（JDK 17，`/home/xilong/hd8t/tmp/jprobe/P67.java` 与 `P67b.java`）：中断站着时，
0 / -5 / 1 毫秒三种都给 `InterruptedException` 且标志被清掉；**没有中断时** 0 与负数
都立刻答 `TimeoutException`（0 ms 那次实测 18 ms 回来）。

改前改后：新用例 `AnInterruptThatIsStandingIsAskedAboutOnlyWhenItWouldHaveWaited` 的
第 6、7 两格改前红（答 Timeout，标志没被清），改后 `testPhaser` 17/17。

变异 3 组（`/home/xilong/hd8t/tmp/mut67.py`）：把中断挪回时间之后 → 红；把
`interruptible &&` 摘掉（不可打断的等也被打断）→ 红；在循环**之前**加一次中断检查 →
**绿**，后一组是等价变异：调用方在进 `WaitForTheNextRound` 之前已经用
`if (now != phase)` 把「那一轮已经过去 / 这一族已经结束」的调用答掉了，所以循环之前
那一次检查走不到。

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

**2026-10-16（这一轮：`CPhaser` 与 `CSemaphore`）**：223 二进制 / 221 passed /
0 failed / 2 skipped / **3066** 例（这一轮之前 223 / 221 / 0 / 2 / **3061**，正好
+3 +2）。本轮涉及的分项目标：`testPhaser` 16/16（13 → 16）、
`testSemaphore` 10/10（8 → 10）。

**2026-10-16（这一轮：`CCyclicBarrier`）**：223 二进制 / 221 passed /
0 failed / 2 skipped / **3069** 例（上一轮 3066，正好 +3）。本轮涉及的分项目标：
`testCyclicBarrier` 9/9（6 → 9）。

**2026-10-16（同一轮的后半：`CCountDownLatch` 与 `CExchanger`）**：223 二进制 /
221 passed / 0 failed / 2 skipped / **3071** 例（前半 3069，正好 +2）。本轮涉及的
分项目标：`testCountDownLatch` 11/11（9 → 11）、`testExchanger` 7/7。

**2026-10-16（这一轮：`CReentrantLock` 与 `ILock` 的四个新问法）**：223 二进制 /
221 passed / 0 failed / 2 skipped / **3076** 例（上一轮 223 / 221 / 0 / 2 /
**3071**，正好 +5）。本轮涉及的分项目标：`testReentrantLock` 18/18（13 → 18）。
改了 `ILock`（多了四个方法），所以 `testReadWriteLock` 9/9 与 `testStampedLock`
13/13 一并跑过 —— **那两个视图类上这四个新方法本批只有实现，没有专门的用例**，
等它们各自那一批的真值表。

**2026-10-16（这一轮：`CReentrantReadWriteLock`）**：223 二进制 / 221 passed / 0 failed /
2 skipped / **3080** 例（上一轮 3076，正好 +4）。本轮涉及的分项目标：
`testReadWriteLock` 13/13（9 → 13）；改的是同一族锁，所以 `testReentrantLock` 18/18
与 `testStampedLock` 13/13 一并跑过。

**2026-10-16（这一轮：`CStampedLock`）**：223 二进制 / 221 passed / 0 failed /
2 skipped / **3083** 例（上一轮 3080，正好 +3）。本轮涉及的分项目标：
`testStampedLock` 16/16（13 → 16）；改的是同一族锁，所以 `testReentrantLock` 18/18
与 `testReadWriteLock` 13/13 一并跑过。

**2026-10-16（这一轮：`CLinkedBlockingDeque`）**：223 二进制 / 221 passed / 0 failed /
2 skipped / **3086** 例（上一轮 3083，正好 +3）。本轮涉及的分项目标：
`testLinkedBlockingDeque` 15/15（12 → 15）；本批没有改实现。

**2026-10-16（这一轮：`CDelayQueue`）**：223 二进制 / 221 passed / 0 failed /
2 skipped / **3088** 例（上一轮 3086，正好 +2）。本轮涉及的分项目标：
`testDelayQueue` 17/17（15 → 17）。

**2026-10-17（这一轮：`CPriorityBlockingQueue`）**：223 二进制 / 221 passed / 0 failed /
2 skipped / **3090** 例（上一轮 3088，正好 +2）。本轮涉及的分项目标：
`testPriorityBlockingQueue` 14/14（12 → 14）。

**2026-10-17（这一轮：`CCopyOnWriteArrayList`）**：223 二进制 / 221 passed / 0 failed /
2 skipped / **3091** 例（上一轮 3090，正好 +1）。本轮涉及的分项目标：
`testCopyOnWrite` 10/10（9 → 10）。

**2026-10-17（这一轮：`CCopyOnWriteArraySet`）**：223 二进制 / 221 passed / 0 failed /
2 skipped / **3093** 例（上一轮 3091，正好 +2）。本轮涉及的分项目标：
`testCopyOnWrite` 12/12（10 → 12）。

**2026-10-17（这一轮：`CArrayBlockingQueue`）**：223 二进制 / 221 passed / 0 failed /
2 skipped / **3095** 例（上一轮 3093，正好 +2）。本轮涉及的分项目标：
`testArrayBlockingQueue` 11/11（9 → 11）。

**2026-10-17（这一轮：`CSynchronousQueue`）**：223 二进制 / 221 passed / 0 failed /
2 skipped / **3097** 例（上一轮 3095，正好 +2）。本轮涉及的分项目标：
`testSynchronousQueue` 13/13（11 → 13）。

**2026-10-17（这一轮：`CTimeUnit`）**：223 二进制 / 221 passed / 0 failed / 2 skipped /
**3099** 例（上一轮 3098，正好 +1）。本轮涉及的分项目标：
`testTimeUnit` 11/11（10 → 11）。

**2026-10-17（这一轮：`CConcurrentSkipListMap` 与 `CConcurrentSkipListSet`）**：223 二进制 /
221 passed / 0 failed / 2 skipped / **3101** 例（上一轮 3099，正好 +2）。本轮涉及的分项目标：
`testSkipList` 8/8（6 → 8）。

**2026-10-17（这一轮：三份原子数组）**：223 二进制 / 221 passed / 0 failed / 2 skipped /
**3104** 例（上一轮 3101，正好 +3）。本轮涉及的分项目标：`testAtomicIntegerArray` 8/8
（7 → 8）、`testAtomicLongArray` 8/8（7 → 8）、`testAtomicReferenceArray` 7/7（6 → 7）。
**2026-10-17（这一轮：两个累加器）**：223 二进制 / 221 passed / 0 failed / 2 skipped /
**3106** 例（上一轮 3104，正好 +2）。本轮涉及的分项目标：`testLongAdder` 6/6
（5 → 6）、`testDoubleAdder` 5/5（4 → 5）。
**2026-10-17（这一轮：三个原子引用）**：223 二进制 / 221 passed / 0 failed /
2 skipped / **3109** 例（上一轮 3106，正好 +3）。本轮涉及的分项目标：
`testAtomicReference` 8/8（7 → 8）、`testAtomicStampedReference` 8/8（7 → 8）、
`testAtomicMarkableReference` 7/7（6 → 7）。

**2026-10-17（这几轮：`CThreadPoolExecutor` 与 `CExecutors`）**：223 二进制 /
221 passed / 0 failed / 2 skipped / **3127** 例（这几轮 3109 → 3127，+18）。本轮涉及的
分项目标：`testExecutor` 26/26（9 → 26）。

**2026-10-17（这一轮：`containsValue` 与 set 的去重）**：223 二进制 / 221 passed /
0 failed / 2 skipped / **3128** 例（上一轮 3127，正好 +1）。本轮涉及的分项目标：
`testSkipList` 10/10（8 → 10）。

**2026-10-17（这一轮：`CConcurrentLinkedDeque` 的 78 行真值）**：223 二进制 /
221 passed / 0 failed / 2 skipped / **3129** 例（上一轮 3128，正好 +1）。本轮涉及的
分项目标：`testConcurrentLinkedDeque` 13/13（12 → 13）。

**2026-10-23（这一轮：`CThreadPoolExecutor` 的工作线程与保留数，4 处偏离 Android/Java）**：
228 二进制 / 226 passed / 0 failed / 2 skipped / **3254** 例。本轮涉及的分项目标：
`testExecutor` 44/44（40 → 44）。**这一轮的判据都来自「读 Android 源码 + 在本机 JDK
上量真值」，而不是照 jsr166 的方法清单补用例** —— jsr166 的 `ThreadPoolExecutorTest`
里根本没有 `setCorePoolSize` 的用例，也没有「保留时间为 0」的用例，所以 §4.33 那张
「不适用」的表不受影响，新加的 4 例不对应任何原方法。

真值机：`/home/xilong/hd8t/tmp/jprobe/TPE70.java`（保留时间为 0、`remove`、
被停掉的 body 算不算跑过、shutdown 之后什么形状）与 `TPE70b.java`（保留数改小时
「当场走」还是「等保留时间用完」）。**Android 与桌面 JDK 在这一类上不是一回事**，
所以两者都读了：`libcore/ojluni/.../ThreadPoolExecutor.java` 的源码与
`jsr166-tests` 里 `ThreadPoolExecutorTest.testPoolSizeInvariants` 的
`Android-changed` 注记。

**四处偏离（都在 `libcore/src/como/util/concurrent/ThreadPoolExecutor.cpp`，详见
`docs/ai/known-issues.md` B91–B94）**：

| # | 症状 | 真值 | 判据用例 |
|---|---|---|---|
| B91 | 保留时间为 0 时，多出来的工作线程**空转**（两条等待都不走），池子永不回到保留数 | 池子回到 1（OpenJDK 17） | `AThreadKeptForNoTimeAtAllIsLetGoAsSoonAsItHasNothingToDo`（改前 `poolSize=3`、20.5 s 里 user 24.6 s / sys 26.5 s；改后 `poolSize=1`、user 0.00 s） |
| B92 | 保留数改小时，多出来的线程**当场走** | 保留 60 s 的四个线程改小到 2：**1.3 s 后仍是 4**；保留 100 ms 的同一场景 300 ms 内变 2 | `ANumberKeptThatIsMadeSmallerLetsGoOfWhatItNoLongerKeeps`（改成「200 ms 时仍是 4，随后变 2」） |
| B93 | `setCorePoolSize` 拒绝「比最大数还大」的数，`Prestart*` 也拿最大数当上界 | **Android 收下**（`Android-changed`：上游 JDK 的 IAE 被回退，理由是常见第三方库先设保留数再设最大数）；`addWorker(null, true)` 只与保留数比 | `WhatIsRefusedWhenItsSizeIsChanged`（改成 Android 的契约）+ 新增 `AKeptNumberAboveTheMostStillMakesItsThreads` |
| B94 | 在队列里被停掉的 body 被取走之后不算进 `GetCompletedTaskCount` | java 算（`runWorker` 的 `finally` 对每个取出的 body 都加一） | `ABodyStoppedWhileItWaitedIsCountedWhenAThreadTakesIt` |

**改法都照 java 的形状**：`Work()` 里把「时间到了」做成跨轮的 `timedOut`（每轮重新
算「我是不是超出保留数」才决定走不走，这样不会被同一批被叫醒的线程一起走光、把池子
清到 0）；`setCorePoolSize` 的预启动改成 `min(delta, 队列里等着的个数)`，并且每造一个
就看一眼队列是否已经空了。

**说明一处旧注记不成立（已连同用例改正）**：`ANumberKeptThatIsMadeSmaller…` 原本的
注释写「四改二，java 当场剩两个」，还标着 (measured)。在本机 OpenJDK 17 上按同样
配置量出来的却是「一秒后仍是 4」—— java 的 `interruptIdleWorkers()` 只是把空闲线程
叫醒，它们回到 `getTask()` 里按新的保留数重新 `poll(keepAliveTime)`，时间到了才走。
用例现在同时钉住两半（不早于、也不晚于保留时间）。

**记下来、但不改的两处差别（实现差异，不是语义差异的唯一选择）**：①
`remove(body)` 对 `submit()` 交进去的 body，java 答 `false`（队列里放的是
`FutureTask`，不是那个 Runnable），这一边一律答 `true` —— 这一边的 `Execute` 也把
body 包成 `FutureTask`，要一致就得让队列直接持有裸 body，是把 `Execute`/`Work` 的
形状换掉，不是一处判断的事；② 因此 `getQueue()` 里装的东西也不同（java：`execute`
交进去的是裸 Runnable，`submit` 交进去的是 FutureTask；这一边一律是 FutureTask）。

**顺带更正 §4.33 的一句旧记录**：那里写着「`testShutdownNow` 里 java 会打断正在跑的
body，这一边只把队列里剩下的取走」—— 这已经不对了：`d6207312` 把工作线程换成运行时
的 `Thread` 之后，`ShutdownNow()` 逐个 `Interrupt()`，正在跑的 body 只要看标志（或
阻塞在队列/锁/未来上）就会被结束。

**变异 7 组全部转红，没有等价变异**（`/home/xilong/hd8t/tmp/mut70.py`）：
「保留时间为 0 时两条等待都不走」（回到空转）、「把 `>` 写成 `>=`」（池子被清到 0）、
「预启动照保留数造满而不是照等着的 body 数」、「重新拒绝超过最大数的保留数」、
「`PrestartAllCoreThreads` 拿最大数当上界」、「被停掉的 body 不计入完成数」、
「时间到了也不放线程走」。脚本自身踩到的两个坑（`shell=True` 走的是 dash、`make`
的失败被管道吞掉）写进 `docs/ai/testing.md` §5.14。

**2026-10-23（接着上一轮：把「知道但没改」的两处差别也改掉）**：228 二进制 / 226 passed /
0 failed / 2 skipped / **3256** 例（上一轮 3254，正好 +2）。本轮涉及的分项目标：
`testExecutor` 46/46（44 → 46）。

上一轮记下的两处「实现差异」经查都是可以改的语义差异，真值同样是
`/home/xilong/hd8t/tmp/jprobe/TPE70c.java`（OpenJDK 17）：

| # | 原来 | java | 改法 |
|---|---|---|---|
| B95 | `Execute()` 转调 `Submit()`，于是**每个 body 都被包成 FutureTask 入队**：`Remove(body)` 对 submit 的 body 答 true、`GetQueue()` 里永远是 future | `execute()` 把调用者给的 Runnable **原样**入队，只有 `submit()` 包成 FutureTask；因此 `remove(submitted body)` = **false**、`remove(executed body)` = **true**、`remove(队列里那个 future)` = **true**、`remove(null)` = **false** | `Execute()` 自己入队（新私有 `HandIn(entry, body, made, future)` 是两个入口唯一的去处）；`Remove()` 改成队列自己的 `Remove`（`Object::Equals`，与 java 的 `workQueue.remove(task)` 同一套），`FutureTask::IsFor()` 随之删掉 |
| B96 | 拒绝处理器永远只拿到光 body，且被处理器收下的 submit 不交回 future | 处理器拿到的是 `submit()` 包出来的那个 FutureTask（`reject(command)`），跑它就让 future 有答案；`submit()` 是 `execute(ftask); return ftask;`，只要没抛就交回 future | 给 `FutureTask` 补上 `IRunnable` 这一面（java 的 `RunnableFuture` 本来两者都是），`Reject()` 有 future 时交 future；`HandIn()` 在处理器答成功（在这里跑 / 丢掉）时把 future 交回 |

**B96 的两个现象值得记住**：① `CallerRunsPolicy` + `submit()` 在改前**让调用方的 future
永远不答**（`IsDone` 永远假、`Get()` 永远不返回）—— 这是「读源码才知道」的那一类，
单看 body 有没有跑是看不出来的（body 确实跑了一次）；② 只修 ① 不修 ② 的话，调用方拿到的
是 `nullptr`，而 java 那边拿到的是那个（已经答好的）future。

**新加的两例**：`WhatTheQueueHoldsIsWhatWasHandedIn`（`execute` 之后队列里那一个元素就是
body 本身；`submit` 之后是 future，而且正是交回给调用方的那个）与
`WhatAHandlerThatRunsItHereIsHanded`（`CallerRunsPolicy` + `submit`：body 在调用方的线程上
跑了一次、future 有答案且 `Get()` 答 NOERROR，并且交回的不是 `nullptr`）。`TakingABodyOutBeforeItIsRun`
按真值改写（submit 的 body 找不到、future 找得到、`Remove(null)` 答 false）。

**变异 5 组全部转红**（`/home/xilong/hd8t/tmp/mut71.py`）：Execute 又包一层、`Remove(null)`
又答 NPE、处理器又只拿 body、被收下时不交回 future、工作线程不认裸 body。**第 4 组第一版
是「跑到永远」而不是红**：用例里 ASSERT 失败提前 return 时没有先把 HeldBody 放行，池子的
析构就永远等那条线程 —— 改成「先放行、把池子收掉，再断言」，写进
`docs/ai/testing.md` §5.14 第 4 条。加上上一轮的 7 组（`mut70.py`）共 12 组，复跑全红。

**2026-10-23（这一轮：`CConcurrentLinkedQueue` 的 45 行真值表，与一处契约写错）**：
228 二进制 / 226 passed / 0 failed / 2 skipped / **3258** 例（上一轮 3256，正好 +2）。
本轮涉及的分项目标：`testConcurrentLinkedQueue` 36/36（34 → 36）。

**真值机**：`/home/xilong/hd8t/tmp/jprobe/CLQ73.java` → `clq73.txt`（**45** 行），
生成器 `/home/xilong/hd8t/tmp/append_clq73.py`，变异 `/home/xilong/hd8t/tmp/mut72.py`。
架子的形状与前几批一样：一行是一串步骤（`;` 分隔），一步一件事，答案用 `|` 连起来；
`~` 是「没有」，`!Name` 是被拒。步骤集：`n` / `n:a,b,c` / `a:x` / `o:x` / `p` / `pk` /
`e` / `rm` / `ro:x` / `c:x` / `ca:` / `ra:` / `ta:` / `aa:`（三种特殊参数 `~`、`self`、空）/
`cl` / `sz` / `em` / `it` / `ir` / `toa` / `str`。

**没有抓到行为上的缺陷**：45 行逐条相同，包括专门挑出来问的那几族 ——
①「取走中间的元素之后还剩什么」（`ro:` 之后 `toa`/`it`/`str`/`sz`，以及 `pk`/`p` 跟着看
头是不是已经跳过墓碑）；②「poll 留下的墓碑」（`p;p;toa;it;str;sz;pk`）；③「清空之后再放
进去」（`cl;a:6;it;sz;str;toa`，新的结点要接在清空后的头上）；④「走法拿走一个之后再取中
间」；⑤ 三种「把自己交进去」（`ca:self` 真、`ra:self` 清空并答真、`ta:self` 假且不动、
`aa:self` IAE）。这几处正是链表队列移植最容易错的地方，而这一边都照 java 答。

**一处契约写错（B97，是文档缺陷不是行为缺陷）**：`IConcurrentLinkedQueue.cdl` 的 `Equals`
写着「持有相同元素的队列相等……而不是句柄的同一性」，`GetHashCode` 写着「由元素的哈希算出」
—— 实现与 java 都答**同一性**（`AbstractCollection` 没有内容相等的 `equals`，只有
`ConcurrentLinkedQueue` 自己的 `toString`）。同一个库里的 `IConcurrentLinkedDeque.cdl`
早就写对了，只有队列这一份漏了。已按实际改写，并新增
`TwoQueuesHoldingTheSameAreNotTheSameQueue` 钉住（同内容不相等、与自己相等、两个空队列
也不相等）。

**变异 8 组全部非绿**：`poll` 答没有、`contains` 只比指针、`remove(obj)` 不清元素、
`size` 把取走的也算上、走法的 `remove` 空转、`toString` 每个多一个空格、空集合的
`addAll` 答真、`Equals` 一律答真（最后这一组跑的是**整个二进制**而不是真值表，
所以第一次报「GREEN」其实是过滤器没跑到它 —— 手工确认它会让新用例红，别被这一条骗了）。
**真值表本身也被这 7 组证明不是空转**：每一组都报出了具体的 spec 行。

**2026-10-23（这一轮：`newCachedThreadPool` 没把 body 交给空闲的那条线程）**：
228 二进制 / 226 passed / 0 failed / 2 skipped / **3259** 例（上一轮 3258，正好 +1）。
本轮涉及的分项目标：`testExecutor` 47/47（46 → 47）。

**偏离（B98）**：`Executors.newCachedThreadPool()` 是 core 0 + `SynchronousQueue` + 60 秒保留
时间的池，用它的全部意思就是「有线程闲着就交给它，没有才造一条」。java 的工作线程阻塞在
`workQueue.take()` **里面**，生产者的 `offer` 于是直接交到它手上；这一边的空闲线程是在池
自己的条件变量上等（`Work()` 里 `mWork.wait`），`SynchronousQueue::Offer` 找不到正在等的
人，答 false，于是走「再造一条线程」那一支 —— **隔一会儿来一个的 body 会各造一条线程**，
每条都要等满 60 秒才走。

**真值（`/home/xilong/hd8t/tmp/jprobe/TPE70d.java`，OpenJDK 17）**：
一个 10 ms 的 body，100 ms 后再来一个 → `poolSize` **1**、`largestPoolSize` **1**；
一次交三个 → **3**；shutdown 之后 0。

**改法**：池里加「交割位」`mHandover`（一个 body）与「正在等的线程数」`mIdleCount`，
两者都在 `mMutex` 下记。`HandIn()` 在「队列不收 + 有线程在等 + 交割位空」时把 body 放进
交割位（不算进队列）；空闲线程在取队列之前先取交割位，**取的同时**把 `mBusyCount` 抬起来
—— 这一句是关键：否则第二条 body 会排到同一条线程后面，而 java 那边是造新线程（一次交三个
那一族就是靠它答 3 的）。退出条件、`AllOver()`、`GetTaskCount()`、`ShutdownNow()` 都把
交割位算进去，所以不会有 body 卡在那里没人取、也不会有一条线程在交割位非空时走掉。

**判据**：`APoolThatKeepsNoThreadHandsToTheOneThatIsWaiting`（两步：先一个、等 100 ms、
再一个 → 1/1；再一次三个 → 3；五个 body 都跑过；shutdown 之后收干净）。**改前**这个用例
答 poolSize 2 / largest 2。

**变异 3 组全部非绿**（`/home/xilong/hd8t/tmp/mut73.py`）：不交割（答 2）、没有线程在等也
交割（body 卡在交割位没人取 → 跑到永远）、取了交割位却不清（同一条 body 跑两次 → 答 4）。

**2026-10-23（这一轮：给交割位补两例，一例并发、一例停止时）**：228 二进制 / 226 passed /
0 failed / 2 skipped / **3261** 例（上一轮 3259，正好 +2）。本轮涉及的分项目标：
`testExecutor` 49/49（47 → 49）。

上一轮的「交割位」（B98）此前只有一条单线程用例，这一轮补两例：

1. `ACachedPoolLosesNothingWhenManyThreadsHandThingsIn` —— 八个线程各交 50 个 body 进一个
   不保留线程的池（改前的用例都是单线程交、或者交进固定大小的池），400 个必须**每个都跑
   一次**（`sRuns`、`GetCompletedTaskCount` 两条都查）。赌的是「一个 body 只有两条去处：交给
   正在等的线程，或者为它造一条线程」，而「交给谁」那一步正是可能丢 body 的地方。
2. `ABodyHandedToAWaitingThreadIsRunEvenIfThePoolStopsAtOnce` —— 先一个 body 让池子有一条
   闲着的线程，第二个 body 交进去（落在交割位）之后**立刻** `Shutdown()`：它必须照样跑，
   这是 java 对待「已经收下的活」的规矩。等待用的是**带时限的 `Get`**（5 秒），所以万一
   body 被丢掉，这一例是「答 E_TIMEOUT_EXCEPTION」而不是把进程挂住。

**变异 4 组：2 红、1 跑到永远、2 绿（都记下来）**（`/home/xilong/hd8t/tmp/mut74.py`）：
① 去掉「交割位一次只放一个」→ 两条 body 挤进同一个位置，后一条把前一条盖掉 →
**跑到永远**（某个 `Get` 等不到）；② 停止时把交割位清掉 → **红**（`sRuns` 答 1，body 丢了），
这一组正是②那个用例的判据；③④ 把两处「交割位非空时不许走」的守卫分别摘掉 → **绿**。
后两组是**防御性守卫，没有确定性的判据**：用例里 body 几乎总是在 `Shutdown()` 之前就被
那条线程取走了，窗口只有几微秒，测不出来。按本项目的规矩如实写明「不宣称有判据」，不要
把它们当成「用例没写够」。

**2026-10-23（这一轮：补上 `IExecutorService::IsTerminating`）**：228 二进制 / 226 passed /
0 failed / 2 skipped / **3262** 例（上一轮 3261，正好 +1）。本轮涉及的分项目标：
`testExecutor` 50/50（49 → 50）。

java 的 `ThreadPoolExecutor.isTerminating()`（`runStateAtLeast(SHUTDOWN) &&
runStateLessThan(TERMINATED)`）在这边一直没有对应物，jsr166 的 `testIsTerminating` 因此
被记在「不迁」里。这一轮补上：`IExecutorService::IsTerminating([out] Boolean&)`，实现是
`mShutdown && !AllOver()`（与 `IsTerminated` 同一把锁、同一个判据），CDL 的契约里带上真值。

**真值（`/home/xilong/hd8t/tmp/jprobe/TPE70e.java`，OpenJDK 17）**：造出来 false；
在跑东西但没叫停 false；**叫停而 body 还在跑 true（此时 isTerminated 仍 false）**；全都结束
false（isTerminated true）；`shutdownNow` 且本来没人跑 —— **false**（当场就 over）。

**判据**：`WhatItAnswersAboutBeingOnItsWayOut`（五个时刻逐个问，含最后那个「立刻结束的
就不算在收尾」）。**变异 2 组全红**（`/home/xilong/hd8t/tmp/mut75.py`）：写成只看
`mShutdown`（结束之后仍答 true）、写成只看 `!AllOver()`（没叫停也答 true）。

**构建时踩到的坑（第三次了）**：改了 `IExecutorService.cdl` 之后，`test/libcore/.../executor`
目录下自己那份生成物（`libcore.cpp` / `_cdlc_generated_all.{h,cpp}` / 逐个接口的 `.h`）不会
刷新，编译报 `IExecutorService has no member named IsTerminating`。把该目录的 `libcore.cpp`
与 `_cdlc_generated_all.*` 挪走再 `make` 即可（`mv` 可用，`rm` 会等审批）。**只改这一个
目录就够**：其余测试目录虽然也拿着旧头，但它们不调这个方法；跑全套确认没有接口布局/元数据
的错配。

**2026-10-24（这一轮：并发 soak 加一轮「不保留线程的池 + 边交边改保留数」）**：
没有改动 libcore；`comoConcurrentSoak` 新增 `RoundOverAPoolThatKeepsNoThread`。

**为什么加**：上一轮的交割位（B98）此前只在用例里单线程、少量 body 地验过。这一轮加的一轮
是：`newCachedThreadPool` + `threads` 条线程各交若干 body（各自等自己的 future，带 20 秒时限，
所以丢了是计数而不是挂住），同时主线程在交的过程中反复
`SetCorePoolSize(0..3)` 与 `AllowCoreThreadTimeOut(on/off)`，最后 `SetCorePoolSize(0)`、
`Shutdown()`、`AwaitTermination(30 s)`，并要求池子收干净（`GetPoolSize` 归 0）。判据是
`bodies not run` 必须是 0（futures 答了几次与 body 自己数了几次都算，任何一边漏一个都算丢）。

**跑出来的数**：`--duration 30 --threads 8 --seed 20261024` 与 `--duration 120 --threads 8
--seed 424242` 两轮都 **0 丢**（120 秒那轮 98 个 round、queued 72664 全中、totals 116584 全中、
exchanged 91424 全中、refused 0、rss 18.4 → 20.2 MB、threads 6 → 6）。

**这一轮最大的收获其实是一个构建坑**：加这一轮之后，`comoConcurrentSoak` 一开跑就 SIGSEGV 在
`ThreadPoolExecutor::AwaitTermination` 里（`call *0x30(%rax)`，`rax=0`；`rdi` 是**栈地址**，
也就是那个 `AutoPtr<ITimeUnit>` 变量本身）。根因是上一轮给 `IExecutorService` 插了
`IsTerminating` 在 `IsTerminated` 与 `AwaitTermination` 之间 —— 接口方法表按声明顺序排槽，
后面的方法（含 `AwaitTermination`、`Submit`）全部后移一格，而 soak 目录还拿着**旧的**生成头。
**用 HEAD 的测试源码也照样崩**，所以最容易误判成「刚改的实现坏了」。做法：把该目录的
`libcore.cpp` 与 `_cdlc_generated_all.{h,cpp}` 挪走再 make，崩立刻消失。写进
`docs/ai/testing.md` §5.15。

**另一个事实**：`comoConcurrentSoak` **不在 `runAllTests.sh` 里**（套件按 `-name 'test*'` 找
二进制），所以它坏了全套照样报绿 —— 动过线程池就手跑一遍。

**2026-10-24（这一轮：池子对自己的描述在跑动中不许自相矛盾）**：没有改动 libcore；
`testExecutor` 50 → **51**。全套 228 二进制 / 226 passed / 0 failed / 2 skipped / **3263** 例。

**加的是什么**：`WhatItSaysAboutItselfNeverContradictsItself` —— 三个线程不停地交 body
（每个 1 ms、各自等自己的 future），主线程在 ~300 ms 里问 300 次那七个数，逐条查不变量。
对应 jsr166 的 `ThreadPoolExecutorTest.testPoolSizeInvariants`，但它那边是**池子静止时**问的，
这一边是**跑动中**问的。

**只查「无论怎么排序都成立」的那几条**（这是这一轮最要紧的一条方法论）：七个数是七次分别
加锁问出来的，中间池子在动，所以
- 查：`size <= largest`、`busy <= largest`、`largest <= most`、`core <= most`、
  `done <= tasks`（java 的 taskCount = 跑过的 + 在跑的 + 等着的，所以不会低于「跑过的」）；
- **不查**：`busy <= size` —— 两次问之间可能有一条空闲线程正好被放掉，于是「忙碌 2、线程 1」
  是一对诚实的数，断言 `busy <= size` 会假红。快照不是原子的，就别断言需要快照才成立的
  关系（这句话该写进任何并发不变量用例）。

**变异 2 组全红**（`/home/xilong/hd8t/tmp/mut77.py`）：`GetLargestPoolSize` 一律答 0 →
报「no more threads than it ever had」；`GetCorePoolSize` 答 `mMaximumPoolSize + 1` →
报「no more kept than it may make」。两次都靠 `EXPECT_LE` 的说明文字认出来的，所以说明文字
要写清是哪一条不变量，别只写「assert failed」。

**2026-10-24（这一轮：`CExchanger` 补上两条中断的用例，并改掉一句过了头的说法）**：
没有改动 libcore；`testExchanger` 7 → **10**。全套 228 二进制 / 226 passed / 0 failed /
2 skipped / **3266** 例。

**为什么**：`ExchangerTest.java` 有 `testExchange_InterruptedException` 与
`testTimedExchange_InterruptedException`，而 §4.16 里写着「既有 7 例都已盖住」—— 实际上一例
中断都没有。这一轮补三例：

1. `AnInterruptThatCameBeforeTheWaitEndsItBeforeItBegins` —— 进门就带着中断：等的是**没有人
   在等**的场（不该等，立刻答 IE、不花时间、中断被这次回答用掉），以及**已经有人在等**的场
   （**不许把人家摆出来的东西拿走**，答 IE；那个人仍然在等，由下一个线程来接）。
2. `AnInterruptWhileWaitingEndsTheWaitAndLeavesThePlaceFree` —— 带时间的等被打断：答 IE、
   什么都没换出去，而且**退出时要把自己那个「会面」撤走**，否则下两个线程会拿到一个已经不在
   的栈上对象。
3. `AnInterruptWhileWaitingInTheOneWithNoTimeEndsItToo` —— 不带时间的那个，对应物是
   `ExchangeInterruptibly`（这一边的 `Exchange` 不带时间时按 CDL 是**不可打断**的，与
   `ICyclicBarrier::Await` / `AwaitInterruptibly` 同一套约定）。

**实现没有偏离**：三例都直接通过。**变异 2 组**（`/home/xilong/hd8t/tmp/mut78.py`）：
① 摘掉「进门先问中断」那句 → **红**（第 1 例，101 ms 就报出来）；② 被打断时不撤走自己的
「会面」→ **段错误**（rc=-11，下一个线程拿到栈上已失效的对象）—— 这一条正是第 2 例在守的。

**一个方法论上的收获（值得记）**：第 1 例最初只问「没人在等时带着中断来」，**摘掉进门那句
变异是绿的** —— 因为循环里还有一句同样的检查兜着。要让进门那句成为判据，必须造出
「已经有人在等」的场：那时进门不查就会把对方的东西拿走并答 NOERROR。**「同一句话在两处
守着同一件事」时，只有能让两处行为分开的场景才配叫判据。**

**2026-10-24（TSan 验线程池与新的交割位）**：没有改动 libcore；`testExecutor` **51/51**
在 TSan 树里跑完、0 失败（`--gtest_output=xml:` 报 `tests="51" failures="0"`）。

**结论**：报告里**没有一条**的摘要或 `#0` 帧落在
`libcore/src/como/util/concurrent/ThreadPoolExecutor.cpp` —— 线程池自己的每一个成员都挂在
`mMutex` 上（交割位 `mHandover`、在等的线程数 `mIdleCount`、`mBusyCount`、`mThreadCount`、
`mCompletedTasks`），TSan 没有看见任何看不见的写。参与本次运行的新用例：
`AThreadKeptForNoTimeAtAllIsLetGoAsSoonAsItHasNothingToDo`、
`APoolThatKeepsNoThreadHandsToTheOneThatIsWaiting`、
`ACachedPoolLosesNothingWhenManyThreadsHandThingsIn`（八线程各五十个）、
`ABodyHandedToAWaitingThreadIsRunEvenIfThePoolStopsAtOnce`、
`WhatItSaysAboutItselfNeverContradictsItself`，以及既有的
`ManyThreadsHammeringOnePoolAtOnce` 与 `ThreadsThatComeAndGoLeaveNothingBehind`。

**踩到的两个坑（都写进 `docs/ai/testing.md` §5.16）**：
① TSan 的死锁检测器只有 64 个位置，而本库给每个对象一把 mutex —— 不开
`detect_deadlocks=0` 的话跑到第 65 把锁就 `FATAL: ThreadSanitizer CHECK failed
(sanitizer_deadlock_detector.h:67, 0x40/0x40)` 然后静悄悄退出（gtest 汇总一行都没有，
看着像「某个用例把进程搞死了」；实测死在 33/51 那一例）。
② TSan 收尾走 `internal__exit`，绕过 stdio flush，`[  PASSED  ] N tests` 会丢；结果读
`--gtest_output=xml:`。

**跑出来的既存问题（不是这一轮引入，留给下一批）**：`comoref.cpp:920` 的 `~RefBase` 与
`:1288` 的 `operator delete`（13 + 18 条）、`operator delete` 自己（23 条）、
`core::Thread::~Thread()` 的 vptr 竞态（18 条）、`ThreadPoolZmqActor::mWorkerList` 与两个
静态量（4 条）、`NativeThread::Destroy` / `ShortDump` / `NativeRuntime::EndThreadBirth` /
`NativeMutex::ExclusiveLock`（各 1 条）、EasyLogger 的 `elog_port_output_lock`（1 条），
以及 1963 条「double lock」（运行时监视器本来就是可重入的，属于它自己的设计）。

**2026-10-24（同一批：`CDelayQueue` 与 `CStampedLock` 的「契约另一半」核对，未发现缺口）**：
没有改动 libcore；`testDelayQueue` 17、`testStampedLock` 16、`testLinkedTransferQueue` 15
（本轮 +1）、`testSynchronousQueue` 14（上一轮 +1）。全套 3269 例。

**这一批的做法**：不看「有多少用例」，只看**每一条契约有没有问它的另一半**。这套办法在两处
找到过缺口（同步队列的 putter 被打断后不留东西、交接队列的「交接者不算等待的消费者」），
在这一批没有找到：

| 类 | 已问到的另一半 | 结论 |
|---|---|---|
| `CDelayQueue` | 中断结束等待之后**元素仍在队列里**（`size` 不回退）、`same`（未到期）时 `Poll` 答空、`Peek` 取出最早到期的那个（不等到期）、到期后才出队、`GetDelay` 每次重问 | 已足（真值表 60 余行，含 `offer` 带时间、`drainTo`、迭代器、移除、到期顺序） |
| `CStampedLock` | 非自己持有的戳 `Unlock*` 答 false、乐观读在别人写之后 `Validate` 答 false、`TryConvertTo*` 的成功/失败两面、可打断与不可打断的两类等待、同一线程重复拿要重复放 | 已足 |

**顺带更正一处**：此前记着「`CConcurrentSkipListMap` 没有独立测试二进制，只能经 ConcurrentHashMap/soak 问」
——不对，它在 `test/libcore/como/util/concurrent/skiplist/` 里，二进制叫 `testSkipList`（10 例，
含 Map 与 Set 两张真值表、多线程 put 不丢、多线程 add 同一个只有一条被告诉进去了、null 键/值
一律 NPE）。这一轮把它、`testCopyOnWrite`（12 例）、`testBlockingQueue`（13 例）一起过了 TSan
门禁：**三个都是 rc=0、零报告**。

**留下的是方法，不是用例**：以后每加一个类，先问「这条契约的反面有没有用例」——
**中断之后东西还在不在**、**说不算的东西会不会被算进去**、**该答 false 的时候会不会答 true**、
**到期/边界那一侧**。这三轮的三次收获都出自这四个问法。


**2026-10-24（这一轮：把三处「未覆盖」的账目核到表上，并补上真正没问到的四条）**：
没有改动 libcore；`testLinkedTransferQueue` 15 → **17**、`testDelayQueue` 17 → **19**。

**怎么核的**：不看「用例有多少」，逐个 jsr166 方法名去问「这一边有没有一处问它」。
三处账目（并发双端队列 3、交接队列 9、延迟队列 3）里，**大部分是记错了**：

- 并发双端队列的 `testConstructor5`（集合里掺着一个空元素）由真值表的 `nc:1,z;sz`
  一行问着；`testToArray2` 与 `testWeaklyConsistentIteration` 是结构上做不到
  （要 `toArray(T[])`；这里的走法是整份拷贝，比弱一致性更强）。62 条于是
  **57 迁 + 5 不适用**。
- 交接队列那 9 条里，构造器五种与迭代器四种都由真值表问着（`n` / `nc:` 五行、
  `it` / `ir` / `iw` 三行）。只剩 `testDrainToWithActivePut` 与
  `testRemoveElementAndAdd`，补了两个用例。56 条 **50 迁 + 6 不适用**。
- 延迟队列那 3 条里，「构造器那几个组合」在 `SomethingThatDoesNotSayWhenItComesDue`
  里已经问过（集合不在 / 掺着空元素 / 掺着不会说到期的）。补的两个用例覆盖
  `testAddAllSelf` / `testAddAll3` / `testAddAll5` 与 `testDrainToWithActivePut`。
  45 条 **42 迁 + 3 不适用**。

**新用例问的是什么**：

- `WhatIsBeingDrainedWhileAnotherThreadIsStillPuttingIn`（两个类各一条）：一边放一边倒。
  判据是两条 —— 开倒时在队里的三个按原次序出来（倒的是队头），倒完之后
  「剩的 + 倒出的」恰是放进去的总数（一个不丢）。单线程表问不到这一半，因为
  `drainTo` 只对「这一刻有什么」说话。
- `WhatAddingAGatheringOfThemDoes`（延迟队列）：`addAll` 的四张脸 —— 自己加自己
  答 `!IllegalArgumentException` 且一个不动、空集合答 false、掺着空元素答
  `!NullPointerException` 且什么都没进去、有物的整批进去并按到期先后出来。
- `WhatIsTakenOutByWhatItIsEqualToAndPutInAgain`（交接队列）：按相等取走一个、
  再取走另一个（队空），再放进去的仍按次序出来。

**真值先在 JDK 上取**（`/home/xilong/hd8t/tmp/jprobe/LTQ66.java`、`DQ66.java`）：
`DelayQueue.addAll(self)` 答 `IllegalArgumentException` 且 size 不动（原来那两条还在）；
`LinkedTransferQueue(Collection)` 保持集合的次序、`toString` 是 `[v0, v1, ...]`、
`remainingCapacity` 恒 2147483647；`drainTo(list)` 至少把开倒时的那几个倒出来。

**变异 3 组全红**（`/home/xilong/hd8t/tmp/mut79.py`）：`AbstractQueue::AddAll` 不再拒自己
（红在 `!IllegalArgumentException` 上）、`DelayQueue::DrainTo` 一个不倒、
`LinkedTransferQueue::DrainTo` 一个不倒（后两组红在「倒出的个数」与「倒出的次序」上）。
**脚本自己踩的坑**：判红不能只看 `[  PASSED  ]` 在不在 —— 一条都没过时 gtest 打的是
`[  PASSED  ] 0 tests.`，第一版因此把两组「全红」读成 GREEN；要取
`[  PASSED  ] N` 里的 N，并同时断言没有 `[  FAILED  ]`。


**2026-10-24（这一轮：信号量把 28 条多线程场景按公平/不公平各问一遍，抓到一处「先问中断」）**：
改了 `libcore/src/como/util/concurrent/Semaphore.cpp` 一处；`testSemaphore` 14 → **15**。

**缺陷**：`Take` 只在等的时候才问中断，于是「中断已经站着、许可正好有」的那次调用把许可
拿走并答 NOERROR。java 是先问中断（`AQS.acquireSharedInterruptibly` /
`tryAcquireSharedNanos` 的第一句），答 IE、一个许可都不动。改法是在查完负数之后、任何
等待或不等待的分支之前加一句 `if (interruptible && Thread::Interrupted())`。这条与
第四十一至四十五批那几处（ReentrantLock / ReentrantReadWriteLock / StampedLock /
DelayQueue）是同一族：**先问哪一件事**。

**怎么发现**：这一轮不是在扩表面，而是把 jsr166 那 28 条多线程场景按 `_fair` 与不带的
两半逐一对照 —— `testInterruptible_*` 的 5 个问法 × 2、`testReleaseAcquireDifferentThreads_*`
的 7 个问法 × 2、`testHasQueuedThreads` / `testGetQueueLength` × 2。对照到
「中断已经站着」这一半时，发现它问的是**有许可可拿**的情形（jsr166 的
`testInterruptible` 用 `new Semaphore(0)`，只问「没许可时被打断」），于是另写了
`AnInterruptThatIsStandingEndsItBeforeItBegins`，一问就红（十条全红、26 处失败）。

**真值**（`/home/xilong/hd8t/tmp/jprobe/Sem66.java`）：公平与不公平各五种问法十条全部
`InterruptedException` 且许可不动；`acquireUninterruptibly` 拿走一个、中断标志仍站着。

**变异 2 组全红**（`/home/xilong/hd8t/tmp/mut66.py`）：摘掉进门那一句；被中断带走的
人不从排队数里减掉（后者由扩成「两个等待者 2 → 1 → 0」的 `AThreadThatWaitsForAPermitIsCounted` 抓）。

**三个既有用例改成公平/不公平各问一遍**（不加例子数，只加覆盖面）：
`AnInterruptEndsEveryKindOfWaitThatMayBeEnded`（等的时候被打断，四种取法 × 2）、
`WhatOneThreadHandsBackIsTakenByEveryKindOfWaiter`（四种等待者同时被唤醒 × 2）、
`AThreadThatWaitsForAPermitIsCounted`（排队数 0 → 1 → 2 → 1 → 0 × 2，其中「1」是打断
带走一个之后的数）。`testGetQueuedThreads*` 仍是 2 条不适用。


**2026-10-24（这一轮：相位的那 6 条补齐 5 条，抓到一处「时间不是正数时先看时间」）**：
改了 `libcore/src/como/util/concurrent/Phaser.cpp` 一处；`testPhaser` 16 → **17**。

**缺陷**：带时间的那个入口把负数夹成 0（`nanos > 0 ? nanos : 0`），而
`WaitForTheNextRound` 的循环里先看 `once`（时间为 0）再看中断 —— 于是「时间不是正数
+ 中断已经站着」那一次答的是 `TimeoutException`。java 先问中断：两个
`awaitAdvanceInterruptibly` 入口都是先进 `doWaitAdvance` 再判时间，答
`InterruptedException`，标志被这次回答用掉。改法是把循环里那句中断检查挪到 `once`
之前。这条与信号量那处（§6.32）是同一族的第三次：**先问哪一件事**。

**怎么发现**：这一轮是把 §4.13 里「只有既有用例守着一部分」的 6 条逐条对着 jsr166
的问法核一遍。其中 `testAwaitAdvanceInterruptibly_interruptible` 是**两条线程一起问**：
一条不带时间、一条带 `2*LONG_DELAY_MS`，而且每条都先「进门就带着中断」再「等的时候被
打断」。对照到「进门就带着中断」那一半时，我把时间这一格也问了一遍（0 与 -5 毫秒），
一问就红。

**真值**（`/home/xilong/hd8t/tmp/jprobe/Phaser66.java`、`P67.java`、`P67b.java`）：
- 中断站着、要等的那一轮正是当下这一轮 → 两种可打断的等（带时间/不带时间）都 IE、
  标志清掉、相位与人数不动；
- 中断站着、不可打断的等（`awaitAdvance` / `arriveAndAwaitAdvance`）→ 照旧等，
  答开始的那一轮，标志仍站着；
- 那一轮已经过去 / 这一族已经结束 → **不问中断**，立刻答当下相位（结束答
  `Integer.MIN_VALUE`），标志仍站着；
- 时间为 0 或负数：**没有中断**时答 `TimeoutException`（0 ms 实测 18 ms 回来），
  **有中断**时答 `InterruptedException`。

**改前改后**：新用例 `AnInterruptThatIsStandingIsAskedAboutOnlyWhenItWouldHaveWaited`
的第 6、7 两格改前红（答 Timeout、标志没被清），改后 17/17（三连）。

**变异 3 组，2 红 1 等价**（`/home/xilong/hd8t/tmp/mut67.py`）：把中断挪回时间之后 →
红；摘掉 `interruptible &&`（不可打断的等也被打断）→ 红；**在循环之前加一次中断检查
→ 绿，是等价变异** —— 调用方在进 `WaitForTheNextRound` 之前已经用 `if (now != phase)`
把「那一轮已经过去 / 这一族已经结束」的调用答掉了，循环之前那一次检查走不到。
「变异不转红先想有没有可观察的差别」这条老规矩，这一格是新的例子。

**账目**：§4.13 的 6 条里补上 5 条（中断前后 4 条 + 带时间等待被打断），只剩
`testPhaseIncrement1` 的回绕不做（要走上 21 亿轮）；38 条于是 **37 迁 + 1 不做**。

**2026-11-04（soak 扩到此前零覆盖的并发类，第一跑就抓到 LinkedTransferQueue 丢东西；B190，
见 known-issues）**：`comoConcurrentSoak` 原有 11 类轮次，其中 12 个并发类从未进过长跑：
SynchronousQueue、LinkedTransferQueue、ArrayBlockingQueue、LinkedBlockingDeque、
CopyOnWriteArraySet、DelayQueue、DoubleAdder、AtomicLongArray、AtomicReferenceArray、
StampedReference、MarkableReference、ThreadLocalRandom。这一批补上三类轮次：
`RoundOverTheHandoffs`（SynchronousQueue 公平/不公平各半，put 与带时间 offer 混合；
LinkedTransferQueue 的 `Transfer` 阻塞交与 `TryTransfer(50ms)` 超时后 `Offer` 兜底混合，
6+6 线程对账）、`RoundOverTheBoundedDeques`（ArrayBlockingQueue(8) 的 put/poll 挤兑 +
LinkedBlockingDeque 两端各半，结束要求空）、`RoundOverTheSetsAndTheCounters`
（CopyOnWriteArraySet 并发增删对账、AtomicLongArray 各 cell 总和、DoubleAdder 总和）。
**第一跑（4 分钟、seed 111）就现形**：`transfers lost 210`——API 调用零失败、队列留空、
每轮稳定丢 8–18 个，独立复现程序（30/60 轮）逐步定界到 `TakeOut` 的两半（B190，修复见
known-issues）。修复后 aubsan soak 5 种子 × 10 分钟。**三条测试侧教训记档**：
(1) soak 里等东西的线程一律**带时间地问**（无界的 `Take` 在对账已齐后仍有一个停在里面，
轮次结束销毁队列就是 UAF——ASan 当场抓到过一次）；taker 的放弃用**墙钟截止**（15 s），
要短于轮次收线程的 `Join(20s)`；
(2) CopyOnWriteArraySet 的接口不站在 ICollection 上（没有那个面），大小只能问它自己；
(3) 判丢的期望值要按「每线程带来的不同东西数」算：`j/2` 在奇数个里是 `(number+1)/2` 个
不同值，第一版按 `number/2` 算、34 次假红。

**2026-11-04（soak 第二跑又抓到一个：SynchronousQueue 的截止与握手同刻；B191，见 known-issues）**：
B190 修复后重跑，`transfers lost` 归零，但 `handoffs lost` 在 seed 111/424242 各现 1 与 3
（~34000 次交付）。`sq_repro.cpp`（6+6 线程、40 小轮对账）复现出同样的形状：offer 重试预算
耗尽为 0、队列不可能存东西、生产者全部答成功而消费者少拿一个——握手本身丢失。定位到
`SynchronousQueue::Meet` 的 deadline 分支：taker 的 `wait_until` 到期与重新拿锁的空当里
giver 完成握手（`Transfer` 已答成功），taker 拿回锁后**不查 `mine.mMet`** 按没人来返回。
同族检查 LTQ 的 `TakeOut` 超时分支有、SQ 没有。修复：deadline 与中断分支先查 `mMet`
（matched 优先，java 同）。修复后 `sq_repro` 210 轮 0 丢。**如实记档**：丢失窗口
~0.02%/交付，套件用例（40 小轮）与 150 轮变异在统计上抓不住单次——判据是长跑对账
（soak 改前 2/4 种子丢 1–3、修复后 5 种子全 0），套件里的用例守结构与常规路径。

**2026-11-04（soak 第三批扩展：带戳/带标记的盒子与按期到点的队列；未抓到缺陷，判据经变异
验证有效）**：`comoConcurrentSoak` 再补两类轮次，覆盖此前零长跑的最后一批并发类：
`RoundOverTheStampedBoxes`（AtomicReferenceArray 的 CAS 循环加计数、各 cell 总和 == 各线程
成功次数之和且 `GetLength` 守约；AtomicStampedReference 的 stamp 就是成功移动的次数、终值
对账；AtomicMarkableReference 并发 CAS 后盒中必有物）与 `RoundOverTheDelays`（DelayQueue：
IDelayed 元素带 1–41 ms 的到期时间，多生产者投、多消费者按 2 ms 轮询收，判据三笔——全部
元素恰好交付一次、队列终时空、**没有一件在到期前被交出**）。**5 种子 × 10 分钟全绿、零
ASan 报告**。判据有效性由变异验证：把 `SoakDelay::GetDelay` 改成恒答 0（元素即到即放行），
3 分钟内 `handed before they were due 7620`、rc=1 —— 转红后恢复基线绿。**测试侧记档**：
DelayQueue 的元素类是 `SyncObject + IDelayed` 双面，往 `IInterface` 的转换必须**显式指明
哪一面**（`static_cast<IDelayed*>`，照 delayqueue 用例的写法），否则 `IInterface` 是歧义基；
soak 此前没有 `NowNanos`，这一批补了。至此 `java.util.concurrent` 的实现类除
ThreadLocalRandom（静态类用法，已有 4 例专项）外全部进过长跑。

**2026-11-04（String 的字符集 fallback 与解码器容量估算；B192，见 known-issues）**：审计
「错误码被丢弃 + 对可能不在的结果取长」这一族时扫到 `NewStringFromBytes` 的非内联路径：
`cs->Decode(bb, cb)` 的 ECode 被丢、紧接着 `ICharSequence::Probe(cb)->GetLength` ——
调用方自带的 `ICharset`（答成功不写 cb）或 `ThreadLocalCoders::DecoderFor` 失败
（`Charset::Decode` 答 NPE）都能走到，改前两例 rc=139。同函数族里两参
`CharsetDecoder::Decode` 的容量估算 `Integer n = remaining * averageCharsPerByte`
是 float 乘后转 Integer——java 按 JLS 饱和、C++ 是 UB——改走 Double 并按 JLS 饱和，
增长式同规则，`Flush` 的回答补上。判据：`testCharsetCoder` 41 → 43 例（测试自带
`StubCharset` 桩：`Charset` 基类有意把 Contains/NewDecoder/NewEncoder 留给子类、桩必须
补齐；该目录生成头陈旧，删 `libcore.cpp` 与 `_cdlc_generated_all.*` 重编才对上——
这条已写进 testing.md 的坑单，本批又一次踩实）。**StringFactory.h 此前不部署到
inc，补了一行 COPY**（测试要用 StringFactory 的静态入口）。变异两组红；
release 全套 243 二进制 / 242 passed / 0 failed / 8 skipped / 3865 例零失败；
aubsan testCharsetCoder 43/43 零报告。饱和守卫无直接判据（需 GB 级输入），如实记档。
**部署核对（本批后续）**：`libcore/inc` 下 556 个头与 `bin/target/<配置>/inc` 逐一比对，
未部署的非协作类头 275 个里被测试实际引用的有 21 个（RealToString/System/ByteOrder/
各 Buffer/BigInteger/FDBigInteger/DateFormat 族等）——它们编译得过，是因为 260 个测试
目标里有 **36 个**的 `include_directories` 带着源码 `-I libcore/inc`，其余 224 个只看
部署目录：**部署目录才是对外契约**，36 个是够得着内部头的例外。所以 `StringFactory.h`
补部署是对的修法（与 StringUtils.h/Math.h/CoreUtils.h 同列），其余缺失头里该补的只有
`Factory/Utils` 一族里真正对外的（核对后均已部署或属内部有意不部署：Native*、C* 协作类
走 cdlc 生成路径、cca 的 InstanceFactory 与 IoUtils/MathUtils/LocaleUtils/MemUtils
属内部）。**测试侧记档**：往测试里 include 一个源码头之前，先查它部署了没有——
目标没有 `-I libcore/inc` 时编译错误是「No such file」，根因在部署清单不在 include。

**2026-11-04（嵌套集合的文本：内层的拒答要传出来；B193，见 known-issues）**：顺着 B33 的
形状往渲染链上查——`AbstractCollection::ToString` 的元素经 runtime 的 `Object::ToString`
helper（吞码）、`CStringBuilder::Append(IInterface*)` 同样、`Append(ICharSequence*)` 裸调
`seq->ToString`、`AbstractMap::ToString` 的 `Next`/`GetKey`/`GetValue` 全裸——内层集合的
拒答（被改到背后的窗口，B33 武装的形状）被吞成空文本 + NOERROR。修四层（Append 两式改走
元素自己的虚 ToString 并传播；Collection/Map 的 walk 补回答与守卫），同族把 B33 留档点名
的 `AbstractSequentialList::GetIterator` 与 `HashSet::GetIterator` 两处裸调一并修掉
（`Collections.cpp:709` 核对已修）。判据：testVector 27 → 28 例（武装窗口作元素、外层
文本、StringBuilder 三处同一答），变异两层各自转红；Append(ICharSequence*) 与 Map walk
的守卫在该用例调度下不可达，如实记档。**测试侧记档**：`ToString` 在 `IObject` 面不在
ICollection/IList 上；`IStringBuilder` 在 `como::core`（不是 como::util）；测试里造
CStringBuilder 需全限定。release 全套 243 二进制 / 242 passed / 0 failed / 8 skipped /
3866 例零失败。
**勘误（同日，B192 的桩）**：`StubCharset` 的 `NewDecoder`/`NewEncoder` 原答
`E_UNSUPPORTED_OPERATION_EXCEPTION`——**违反 `ICharset.cdl` 的契约
「Always answers NOERROR」**，测试桩自己成了坏样本。改为委托真 UTF-8
（`CharsetFactory::ForName("UTF-8")` 的解码/编码器，答 NOERROR 且给出真物）。
顺带把「有意留给子类」核对到源：Android 的 `java.nio.charset.Charset` 里
`contains`/`newDecoder`/`newEncoder` 三个 abstract（790–807 行）、
`canEncode()` 基类有体（822 行）、`name()`/`aliases()` 是 final——COMO 的
`Charset` 基类镜像一致（`CanEncode` 默认 `true`），实现者只有 CharsetICU。

**2026-11-04（walk 的拒答在 AbstractCollection 的八个循环里被吞；B194，见 known-issues）**：
白盒扫出 `AbstractCollection.cpp` 里 8 处 `while (it->HasNext(hasNext), hasNext)` 逗号写法与
多处裸 `it->Next(e)`——B33 只修了 ToString 的一处，Contains/Remove/ContainsAll/AddAll/
RemoveAll/RetainAll/FinishToArray×2 全裸。吞掉的是「walk 建立后集合被改」的 CME：改前
实证一条**死循环**（`HasNext` 拒答不写 `hasNext` → 残值 true → Contains 无限循环，
rc=124）与「短数组/不在 + NOERROR」的形状。修复：8 处循环全部改为**进循环前与每圈底部
`FAIL_RETURN(it->HasNext(hasNext))`、`while (hasNext)`**，循环内裸 Next 补 FAIL_RETURN。
判据（collections 目录 +3 例）：自造 `StubCollection194 : AbstractCollection` +
`RefusingIterator194`（前两步真、之后答 CME 的 walk）——**确定性地**把拒答喂进生产循环，
ToArray/Contains/RemoveAll 三问各答 CME。**变异如实记档**：摘掉 Contains 的守卫后判据
反而全绿（原因待查——变异后的行为与死循环推理不符，留作下一批的题目）；改前对照里
Contains 的 rc=124 死循环是实锤。**测试侧记档**：`AbstractCollection` 子类的测试桩要
`COMO_INTERFACE_IMPL_2(Stub, como::util::AbstractCollection, ICollection, IIterable)`
（基类是双面），`IID_IIterable` 在 `como::core`；`IIterator.cdl` 的 `HasNext` 注释写着
「Always answers NOERROR」与 java 语义（comod 时 hasNext 抛）冲突，契约注释已改。

**2026-11-04（B194 的同族清尾：全库 57 处逗号 walk；B195，见 known-issues）**：B194 只修了
AbstractCollection 一个文件，全库 grep（宽形态 `HasNext(\w+), ?!?\w+`）还有 **57 处**分布
16 个文件（AbstractMap 13、Collections 7、AbstractList 5、AttributedString 5、Charset 5、
LanguageTag 4、IdentityHashMap 3、AbstractSet 3 等）。统一改法升级为**「体首重问」**：
`while (true) { FAIL_RETURN(X->HasNext(hasNext)); if (!hasNext) break; <原体> }`——对循环
体内含 `continue` 的也语义正确（原逗号每圈都问，拒答吞成残值；新式每圈重问且拒答传播）。
57 处里 51 处 while 自动改、4 处 if 形态（`HasNext(...), !hasNext`）手工改、2 处在
**UnicodeLocaleExtension 的构造器**里无法传播（构造器无返回值，FAIL_RETURN 的 return
非法）——**如实恢复原样记档**。另有 5 处不在 void 也非普通返回的上下文逐个按语义处理：
void 函数（ExpiringCache::Cleanup、DeleteOnExitHook::RunHooks、Charset::Put）改为
**拒答即终止循环**（`if (FAILED(...)) break;`，无法传播但消除死循环与继续驱动已拒 walk）；
`LanguageTag::ParseLocale`（返回 AutoPtr<ILanguageTag>）拒答即 **return nullptr**（tag
未建成，调用方按没有 tag 读）。判据：testHashMap 63 → **64 例**
（`MapHashCodeIsTheSumOfTheEntryHashes`：Map.hashCode = Σ(entry.hashCode) =
Σ(key^value)，锁住 AbstractMap::GetHashCode 的正常路径语义——它的拒答传播与 Equals
同构，无法用真类注入 walk，判据记档为「正常路径锁定」）。修复过程自纠：第一版头行
保留了原逗号条件（只插了体首重问、条件还在）——恢复 16 文件重跑；构造器/void/非整型
返回三类上下文是这批的边界，逐个按语义处理。**测试侧记档**：testHashMap 里造整数
用 `CoreUtils::Box`（CInteger 在 core2.cdl 的独立命名空间，别写 como::core::CInteger）。

**2026-11-04（drainTo 的自倾倒检查漏了一个队列；B196，见 known-issues）**：白盒核对
`DrainTo` 家族的自倾倒防护——java 的 `BlockingQueue.drainTo` 规定 `c == this` 抛
`IllegalArgumentException`（出队即入队、倾倒永不结束）。全库逐个对：`BlockingQueue`
共享基类、`LinkedBlockingDeque`、`DelayQueue`、`SynchronousQueue` 都有
`c == (ICollection*)this → IAE`，**唯独 `PriorityBlockingQueue` 缺**——改前
`queue.DrainTo(queue)` 以 MAX_VALUE 为上限跑 poll+add 循环（判据用例改前 rc=124：
30 秒跑不完）。修复补上同式检查；判据 +2（自倾倒拒绝、`maxElements=0` 拿 0 件且
队列原样）。**核对方法记档**：这类「防护一致性」的检查要点名比较所有实现——共享
基类有防护不代表每个覆盖它的子类都继承了正确的入口（PBQ 自己实现了 DrainTo 而
非走基类）。回归：release 全套 243 二进制 / 242 passed / 0 failed / 8 skipped /
3872 例零失败。

**2026-11-04（List 契约的算术与双 walk；B197，见 known-issues）**：白盒核对
`AbstractList::Equals/GetHashCode`——java 的 List 契约：两表同序同元素即相等（跨实现）、
哈希是 31 规约（从 1 起、31*hash+元素）。`Equals` 里抓到 **B195 的漏网形态**：**双 walk
逗号链**（`e1->HasNext(hasNext1), e2->HasNext(hasNext2), hasNext1 && hasNext2`——B195 的
单 walk 正则抓不到）与裸 `Next`；`GetHashCode` 的 31 规约正确但裸 `Next` 吞码（e 空 →
hash += 0 且 NOERROR）。修法同族：进前/每圈底/收尾各 `FAIL_RETURN` 两问，收尾按 java
的 `!(e1.hasNext() || e2.hasNext())` 保留。同族顺带修 `AbstractSet::Equals` 的
`c->GetSize(...), GetSize(...)`（回答被丢、`othSize` 未初始化即比）与 `GetHashCode`
的裸 `Next`。判据：testCollections 78 → **79 例**
（`ListsOfDifferentMakesAgreeOnEqualsAndHash`：ArrayList 与 Vector 跨实现互等、哈希
同值、算术 29824 锁死 31 规约、长度不同即不等）。**变异**：把 31 改 37 判据红（公式
锁定力证实）；Equals 吞码的变异与 B194 同形（单线程不触发、stub 判据已证修法语义）。
**自纠记档**：变异后用 `git checkout -- <文件>` 恢复，把未提交的 B197 修复一并回退
——重新应用；**变异验证的恢复必须用 cp 备份，不能用 git checkout**（会连带回退未
提交的修复）。回归：release 全套 243 二进制 / 242 passed / 0 failed / 8 skipped /
3873 例零失败（+1 即本批判据）。

**勘误与补全（同日，B197）**：上一条说「真类无法注入拒答 walk」——**论断错了**：
`AbstractList::Equals` 的 `obj` 侧是接口参数，`GetListIterator` 是虚调用，**拒答 walk
可以注入**（`StubList197 : AbstractList` 覆盖 `GetListIterator`/`GetIterator`），而且
用的是 B194 留下的精化形态——**HasNext 拒而 Next 永有货**（`RefusingListIterator197`），
使拒答只能从 HasNext 的守卫走。判据 +2（`WhatTheComparedWalkRefusesComesOutOfEquals`：
真 ArrayList 比对拒答桩，改前 rc=1 答非 CME、改后 CME；`WhatItsOwnWalkRefusesComesOutOfItsHash`：
GetHashCode 的拒答传播——该循环 B194 已修、改前即绿，判据价值为正常路径锁定）。
testCollections 78 → 80 例。**对照方法记档**：改前对照要点名修复前的提交
（`git show <修复前提交>^:<path>`），`git show HEAD:` 在提交之后取到的是修复版自身，
比了等于没比。

**2026-11-04（同步包装的委托链也走静态 helper；B198，见 known-issues）**：核对
Collections 包装族的相等语义——`SynchronizedMap` 虚委托（带 self 短路与锁）✓、
`SynchronizedSet` 指针语义与 java 一致（`SynchronizedCollection` 不继承
`AbstractCollection`，Object.equals 指针语义）✓、`Checked*` 虚委托 ✓——
**唯独 `SynchronizedList::Equals/GetHashCode` 走 runtime 静态
`Object::Equals(mList, obj)`/`Object::GetHashCode(mList)`**：java 的
SynchronizedList 覆盖了这两者并委托内层的**虚** equals/hashCode（内层拒绝即
向外抛），静态 helper 取值不传播——内层拒答被吞成「不等/hash 未说」。修为
`IObject::Probe(mList)` 虚调用 + FAIL_RETURN。判据 +1
（`WhatTheWrappedListRefusesComesThroughTheWrapper`：恒拒的内层包进
`CreateSynchronizedList`，改前 rc=1 两处 0 对 CME、改后穿透）。
**测试侧记档**：`CreateSynchronizedList(list, mutex)` 的 mutex 传 nullptr 时
包装用自己当锁（构造器注释即契约）；恒拒的桩直接覆盖 Equals/GetHashCode
最省（不必造拒答 walk）。回归：release 全套 243 二进制 / 242 passed /
0 failed / 8 skipped / 3876 例零失败（+1 即本批判据；上批的 obj 侧注入两
判据本次首次计入套件）。

**2026-11-04（元素自己的 equals/hash 的拒答穿透集合的问话；B199，见 known-issues）**：
B198 的委托链清完后，剩最大的一面：**元素比较**。runtime 的静态
`Object::Equals(x, y)`/`Object::GetHashCode(x)` 取值不传播——java 里
`o.equals(other)` 拒即向外抛，集合的 contains/remove/hash 全线被吞成
「不是它 / 算了 0」。新建 `libcore/inc/como/util/ElementEquals.h`
（`ElementEquals`/`ElementHashCode`，inline）：保留静态 helper 的全部语义
（同身即同、非 runtime 对象退回地址、null 配 null），只把「虚调用被拒」
改为传播。应用到 Abstract 四兄弟：`AbstractCollection::Contains/Remove`、
`AbstractList::Equals`（元素比对）/`GetHashCode`、`AbstractSet::GetHashCode`、
`AbstractMap::ContainsValue/ContainsKey/Remove/Get`（四处**双吞**：entry 的
GetValue/GetKey 回答与元素比较一起丢，顺手补上）、`AbstractMap::Equals`、
`SimpleEntry::Equals`、两处 `Map.hashCode` 的 entry 哈希。判据 +2
（`WhatAnElementRefusesComesOutOfContains/ItsHash`：**同底双武装窗口**作真元素
——B33 形状的真类注入，改前 rc=1 两处答案非 CME、改后穿透）。
**范围如实记档**：PriorityQueue::WhereIs、HashMap/TreeMap 内部的 key 比较
仍是静态吞码，留下一批。**测试侧记档**：判据的 holder 要用**没有 Contains
覆盖的类**（窗口/Sublist 走 AbstractCollection），CArrayList/LinkedList 都
有自己的静态吞码实现；恢复文件时的 cp 一律用绝对路径（相对路径随 cwd 漂）。

**2026-11-04（B199 收尾第一批：TreeMap 的两处裸 CompareTo；B200，见 known-issues）**：
B199 点名的残留逐个对表：`PriorityBlockingQueue::WhereIs` 核对为**无吞码**（回答已检查）
——但它用 comparator 序判等与 java 的 `PBQ.remove`（equals 语义）有差异，**记档不修、
留真值探针批**；`TreeMap` 的 `Find`/`putIfAbsent` 两处 `Integer cmp; k->CompareTo(..., cmp);`
裸调——拒答时 `cmp` 未初始化、树导航按栈上垃圾走分支——而同文件的 `compare` helper
早已是「拒答即 0」的刻意取舍（自己人不一致再立功），两处统一改走 helper。
**判据如实记档为无**：改前是未初始化读的 UB，无稳定可断言的改前形状。
`HashMap/Hashtable/ConcurrentHashMap` 的 38 处内联 key 比较（逐处拆 if 嵌套）留下批。
**文档侧记档**：known-issues 的 B199 行尾曾混入字面 `\n`（heredoc 笔误），本轮一并修复。

**2026-11-04（WhereIs 的语义与传播两案齐修；B201，见 known-issues）**：B200 批遗留闭环。
①`PriorityQueue::WhereIs` 的 B200 批中间版把 `FAIL_RETURN` 写进了返回 `size_t` 的函数
（拒答时 ECode 被当索引、Contains 答「在」）——改 ECode 版（`WhereIs(obj, at)`，调用点
同步）；②`PriorityBlockingQueue::WhereIs` 用 comparator 序判等——JVM 探针证实 java 的
`PBQ.remove/contains` 是 **equals 语义**（comparator 认为 "ab"/"cd" 同序时
`remove("cd")` 答 false 且 "ab" 保留）——改 equals 语义（ElementEquals 传播式）。
判据 +2（pq 的拒答 key：`RefusingKey201`——**AbstractList 子类**、Equals 恒拒、
CompareTo 稳定；pbq 的 `ARemoveAsksEqualsNotTheOrder`：comparator 同序而 equals 不同的
元素 remove 不删）。**修复过程自纠记档**：中间版曾提交（`49ba9110`）且 ECode 版 cpp
未保存，导致恢复时出现「头是 ECode 版、cpp 是中间版」的不匹配——**改签名类修复必须
头/实现/调用点一次成套提交**。**测试侧记档**：`AbstractList` 子类桩可行而
`SyncObject+IComparable` 双面桩在该 TU 编不过（原因未深究）；错误码符号不齐时 gcc 的
报错定位会失真到 base-list（`libcore.h` 带着常量与前置声明，include 链不齐要警惕）。
回归：release 全套 243 二进制 / 242 passed / 0 failed / 8 skipped / 3880 例零失败
（实测，+2 即 pq/pbq 两条判据）。pbq 判据的桩换了两版：`SyncObject+
IComparable` 双面桩两次编不过（原因未深究，见 known-issues B201），换
`AbstractList` 子类桩成功——与 pq 的 `RefusingKey201` 同款。

**2026-11-05（HashMap 家族的 key/value 比较清尾——ECode 层先行；B202，见 known-issues）**：
B199 遗留的 HashMap/Hashtable/ConcurrentHashMap 内联比较开工。**范围核实的意外**：HashMap 的比较藏在
**两条返回 `AutoPtr<Node>` 的内层 helper**（getNode/putVal/removeNode）里——`FAIL_RETURN`
落在它们身上是「ECode 当 AutoPtr 返回」的编译错——**传播需要先改 helper 签名**（ECode
出参），涉及 Get/ContainsKey/Remove 等全部调用点，**留下一批成套做**。本轮先收 **ECode 层
可达的** `ContainsValue`（公开入口，直接可比对）：静态双快捷换 `ElementEquals(value, v)`
传播。判据 +1（`WhatTheNamedValueRefusesComesOutOfContainsValue`：恒拒 value 桩包进
map，containsValue 应 CME——改前 rc=1 答 NOERROR）。**测试侧记档**：恒拒桩两次踩
`IInterface` 歧义（`COMO_INTERFACE_IMPL` 的接口参数不能是 IInterface 根、static_cast
要经 `como::util::IList` 面单跳）；**桩类继承 `AbstractList` 是这三批反复验证的最稳
形态**。回归：release 全套 243 二进制 / 242 passed / 0 failed / 8 skipped /
3881 例零失败（实测，+1 即本批判据）。

**2026-11-05（NativeThread::GetThreadName 的 memcpy 改 strncpy——gcc 误报的正当处置）**：
编译告警 `-Wstringop-overread`（「reading 64 bytes from a region of size 0」）落在
`GetThreadName` 的 `memcpy(snapshot, mNameText, sizeof(mNameText))`——白盒核对为
**gcc 11 的误报**：`mNameText` 是 `char[64]` 定长成员数组（NativeThread.h:450），写侧
先 memset 全量再按长度截断拷入（保证 \0 结尾）、读侧 memcpy 取数组全量——界内无误。
误报来自 gcc 11 的 `__builtin_object_size` 对「成员数组 + 多层内联（Attach 的 lambda）
+ lambda 捕获」的对象大小分析失效（最小探针证实：单基 IComparable 过、SyncObject+
IComparable 双基挂、与成员数组同链）。处置：memcpy 改 **strncpy**（mNameText 保证
\0 收尾，语义等价；snapshot[64] 兜底），避开误报路径。testThreadGroup 10/10、
testThreadCli 20/20 绿（无行为变化）。**记档**：对 gcc 11 的对象大小分析误报，
改写读取方式优于 pragma 压制；同族告警的核对顺序——先证成员是定长数组、再证写侧
界内、再证读侧全量，三者齐备才可断言误报。

**2026-11-05（HashMap 的内层 helper 签名改造；B203，见 known-issues）**：B202 的遗留
成套闭环——GetNode/PutVal 改 ECode 出参版（GetNode(hash, key, node)、PutVal(...,
oldValue)），比较换 ElementEquals 传播，11 个调用点（Get/ContainsKey/Put/
PutIfAbsent/Remove/CloneImpl/KeySet/EntrySet/两迭代器/LinkedHashMap 六处）全部
FAIL_RETURN——拒答从桶比较一路传播到公开入口。判据 +2：拒答 key 的 Get 应 CME
（真改前 rc=1）、同桶链删尾的行为锁定（a/b 存活）。**如实记档两笔**：①改写 PutVal
时 if/else-if 链丢了 PutTreeVal 分支（treeified 桶会静默不 put）——当场补回、
testHashMap 真值表锁定；②曾推断 RemoveNode 的链表走查缺前驱推进——看走眼
（do-while 里有 p = e;），判据改前绿是正确结果。**传染记档**：改签名会传染
LinkedHashMap（六处调用点）与两个集合视图/迭代器——**备份必须一次覆盖全部受改
文件**（本轮 HashMap pair 先恢复时 LHM.cpp 没配套，编不过又重做一轮）。遗留：
TreeNode 的树化桶比较、Hashtable/ConcurrentHashMap 同模式。回归：release 全套 243 二进制 /
242 passed / 0 failed / 8 skipped / 3883 例零失败（实测，+2 即两条判据）。

**2026-11-05（Hashtable 的十处比较清尾——形态红利；B204，见 known-issues）**：B199 家族
清尾第二批。Hashtable 的十处元素/entry 比较**全在 ECode 函数里**（无 HashMap 的
AutoPtr 内层 helper 拦路）——ElementEquals + FAIL_RETURN 直上：五处 key 比较（保持
java Hashtable 的 `e.key.equals(key)` 方向）、Contains 的 value、Equals 的 value 委托、
putIfAbsent 的 key、EntrySet 的两处 **entry 对象比较**（比较的是 entry 本身，非 key）、
Entry::Equals 的 key/value 双比较。判据 +1（`WhatTheKeysOwnEqualsRefusesComesOutOf
ContainsKey`：恒拒 key 桩——真改前 rc=1）。**记档**：java Hashtable 与 HashMap 的
比较方向不同（前者 `e.key.equals(key)`、后者 `key.equals(k)`）——历史遗留，COMO 两边
都保持各自方向。遗留：ConcurrentHashMap 20 处（含独立 TreeNode）、HashMap 的 TreeNode::Find 链。
回归：release 全套 243 二进制 / 242 passed / 0 failed / 8 skipped /
3884 例零失败（实测，+1 即本批判据）。

**2026-11-05（树化桶的三函数签名改造；B205，见 known-issues）**：B203 的遗留闭环——
TreeNode 的 Find/PutTreeVal/GetTreeNode 改 ECode 出参版，比较换 ElementEquals，递归与
HashMap 三调用点（GetNode/PutVal/RemoveNode 的树化分支）全部 FAIL_RETURN（AutoPtr
类型差用局部转换：GetNode 的出参是 Node、树查找给的是 TreeNode）。判据 +1
（`WhatTheKeysOwnEqualsRefusesComesOutOfATreeifiedBucket`：64 个 filler 撑表过
MIN_TREEIFY_CAPACITY + 9 个同 hash key（第 9 个触发树化）后 Get 拒答 key——改后 CME、
Find 打印确证树化路径被走）。**对照如实记档**：树化路径的真改前对照未转红（改前
Get(refusing) 也答 NOERROR，吞点不在 Find 比较本身或链路有未理解的传播）——判据保留
为修复后行为锁定；三步核实的教训（定长数组/写侧界内/读侧全量）在此不适用，待深究。
**判据构造记档**：树化要两个条件同时满足——表 ≥ MIN_TREEIFY_CAPACITY(64)（64 个
filler 撑表）+ 同 hash 链长到 TREEIFY_THRESHOLD(8)（第 9 个同 hash key 触发）——只放
8 个同 hash key 不会树化。回归：release 全套 243 二进制 / 242 passed / 0 failed /
8 skipped / 3885 例零失败（实测，+1 即本批判据）。

**2026-11-05（ConcurrentHashMap 清尾与一个高危死循环；B206，见 known-issues）**：B199 家族清尾第三批。
①**TreeBin::Find 的 READER 分支缺 break**——CAS 加读锁、FindTreeNode 找完不 break 不推进
e，循环回顶 e 仍是桶首 → 再加读锁 → **树化后任何 get 永久挂死**。java 的 TreeBin.find
同位置有 break。此前从未触发是因为**真值表的 key 全不同 hash、没有桶真正树化**——
**真值表对树化路径零覆盖**的教训（判据要主动制造结构形状，不能只依赖既有键分布）。
判据（64 filler + 9 个同 hash key 树化）真改前 rc=124 挂死、改后答 NOERROR——判据
如实改锁「问得出答案」，FindTreeNode 的比较传播（判据升 CME 预期）留下批。②ConcurrentHashMap 的
十处 ECode 直达比较（Get/ContainsValue/PutVal/ReplaceNode/Equals/Node::Equals/
MapEntry::Equals/ValuesView::Remove/EntrySetView::Contains）换 ElementEquals 传播。
Find/TreeBin/FindTreeNode 链保持静态吞（签名改造传染同 HashMap 模式）留下批。
**对照方法记档**：真改前对照要「源码回退 + 测试重编」配套——本轮 stash 恢复后测试
二进制未重编、过滤器匹配 0 用例假绿一次。回归：release 全套 243 二进制 / 242 passed
/ 0 failed / 8 skipped / 3886 例零失败（实测）。

**B206 补（同日）**：改写 ReplaceNode 的链表走查时曾丢 `oldVal = ev;`——结构删除正确
（size 缩减）但旧值交付缺失（prev 全空），测试即红（ManyKeysPutInAndHalfOfThemDropped
等 20 例），打印实证（keySame=1 而交付缺失）后补回。**教训**：改写带返回值的复杂块
时，**返回值/出参的交付是结构的一部分**——先盘点出参清单再动手。判据补
`RemovingManyKeepsHandingBackTheOldValues`（单线程 512 元素批量 remove 的旧值交付，
testConcurrentHashMap 49 → 50 例）。

**2026-11-05（ConcurrentHashMap 树化链全签名改造；B207，见 known-issues）**：B206 的遗留闭环——
ConcurrentHashMap 的 FindTreeNode/TreeNode::Find/TreeBin::Find/TreeBin::PutTreeVal/GetTreeNode 全链
ECode 出参化（基类虚 `Node::Find(h, k, node)` + ForwardingNode/ReservationNode 两个
override 同步，递归传播），Get/PutVal/ReplaceNode 的调用点全部 FAIL_RETURN。判据升级：
TreeifiedBin 的预期从 NOERROR **升 CME**（B206 批「如实改锁 NOERROR」的升级闭环，
testConcurrentHashMap 50/50 绿）。**记档**：PutTreeVal 的 compare 块改写丢一个闭合
`}`（编译器定位后补回）——make -j16 的错误输出乱序曾误导定位，**单文件编译的
第一条错误**才是准星。至此 ConcurrentHashMap 家族全部闭环。回归：release 全套 243 二进制 /
242 passed / 0 failed / 8 skipped / 3887 例零失败（实测）。

**2026-11-05（UnmodifiableCollection 的 equals/hashCode 与 java 方向相反；B208，见 known-issues）**：
B198 批查 Synchronized 系时的同族遗漏——java 的包装类语义**分层**：`UnmodifiableCollection`
不覆盖 equals/hashCode（**包装自身身份**即答案，JVM 探针：包装对身后的同一个 list 答
false）；而它的三个继承者 **UnmodifiableSet/List/Map 都覆盖并委托**（Set 探针：true、
hashCode=97 即身后集合的）。COMO 的 UnmodifiableCollection 却委托 mC——方向反了。
修：Equals 改身份语义、GetHashCode 改 SyncObject::GetHashCode（identity）。判据 +1
（`TheCollectionWrapperAnswersWithItsOwnIdentity`：list 包装委托 true、hash 32=31*1+1
（B197 算术同款）、collection 包装身份 false——真改前 rc=1）。**对照方法记档**：stash
对照会把判据一起收走（过滤器 0 用例假绿），**只回退生产文件、判据留工作区**。
**记档**：CreateUnmodifiableMap 未实现（代码注释自认，调用方拿到普通 map）——未实现
API。回归：release 全套 243 二进制 / 242 passed / 0 failed / 8 skipped /
3888 例零失败（实测，+1 即本批判据）。

**2026-11-05（CreateUnmodifiableMap 落地；B209，见 known-issues）**：B208 批记档的未实现
API 落地——`UnmodifiableMap`（查询/相等三件套委托、修改全拒绝）+ `UnmodifiableEntrySet`
（迭代器交出包装 entry：`SetValue` 拒绝；set 的增删拒绝）+ `UnmodifiableEntry` +
`UnmodifiableEntryIterator` + `CreateUnmodifiableMap` 工厂；`CreateSingletonMap` 改走
工厂（java 的 singletonMap 本就不可变；两处调用方核实全只读）。判据 +2（查询委托/修改
拒绝/entry 包装/迭代器 Remove）。**记档**：包装类的出参形式要照接口生成头写
（`AutoPtr<IInterface>&`，不是 `IInterface**`）——两次编译错都是写错形式；嵌套类的
访问段（public:）要显式，Collections 类中段的 private 段会吞掉后面声明的类。
回归：release 全套 243 二进制 / 242 passed / 0 failed / 8 skipped /
3890 例零失败（实测，+2 即本批两判据）。

**2026-11-05（ConcurrentSkipListMap 的首个测试工程；B210，见 known-issues）**：B199 家族
清尾第四批 + 新测试工程落地——`ConcurrentSkipListMap` 此前**零测试**，新工程
`test/libcore/como/util/concurrent/skiplistmap/`（三例：value 拒答穿透 ×2、次序与值）。
走查记录：CSLM 实现质量良好（跳表走查/比较方向的 java 语义对齐清晰）；ContainsValue 的
静态双比较换 ElementEquals 传播。**测试工程记档**：测试 main.cpp 的入口是
`ECode Main(Array<String>&)` + `#include <test/gtest.h>`（COMO 包装版，带
`InitGoogleTest(Array<String>&)`）；**dbg/aubsan 树与 rls 树的 libcore.so 严禁混拷**
（dbg 版拷进 rls 的 bin 曾致全套 244 个测试大面积失败）。回归：release 全套 244 二
进制 / 243 passed / 0 failed / 8 skipped / 3893 例零失败（实测，+3 即新工程三判据）。

**2026-11-06（全面审计批次一：Buffer 状态机 / Wrap 边界的 Java 差分；B211，见 known-issues）**：
按「按模块逐步执行」先走查 ConcurrentSkipListSet（107 行薄包装、逐方法委托 CSLM，
`Add`/`Remove` 判定与 java 的 putIfAbsent/remove 等价；`skiplist` 工程已有 23 条 Java
差分序列覆盖空集合 NoSuchElementException、null 的 NPE、不可比较的 CCE）——**未发现
需修缺陷，风险排除**，不硬造 Bug。转向 java.nio.Buffer 状态机，逐方法对照 JDK：
SetPosition/SetLimit 的截断与清 mark、Reset 的 InvalidMarkException、CheckBounds 的
Long 防溢出均一致；`mMark = -1` 有初值，未初始化风险排除。**发现并修复 B211（高）**：
ByteBuffer::Wrap 的非法窗口被静默接受——Buffer::Constructor 丢弃 SetLimit/
SetPosition 的 ECode、HeapByteBuffer 的 off+len 是 Integer 溢出 UB、Wrap 缺 java 的
IAE→IOOBE 映射。JVM 探针（WrapProbe.java）取 6 问真值，判据含合法边界 wrap(4B,4,0)
与 4 组非法窗口（含 MAX+1 溢出）；改前 rc=1（NOERROR 静默）、改后绿，typedbuffers
24/24 绿，aubsan 树无 runtime error。**记档**：公共基类修复惠及 6 种 typed buffer；
其上批「异常类型仍为 IAE」的遗留判断已由 B212 的 Java 差分判据证伪并更正（6 种本就有 CheckBounds）；**B59 soak 长跑**（账本探针
已就绪）本轮因长等待中断未取得有效结果，不冒充「无失衡」。回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3894 例零失败（实测，+1 即 B211 判据）。

**2026-11-06（B212：Java 差分证伪上批遗留判断，风险排除批）**：上批 B211 曾记
「另 6 种 typed buffer 的 Wrap 非法窗口返回 IAE、与 java 的 IOOBE 有差异」。
本批以 JVM 探针 `TypedWrapProbe.java` 取 6 种 × 5 问真值（合法 wrap(4,0) 得
pos=4 lim=4 cap=4；(5,3)/(-1,2)/(0,5)/(MAX,1) 全部 IndexOutOfBoundsException），
并在 typedbuffers 追加模板判据 `WhatJavaAnswersOfABadWrapWindowInEveryKind`
（`RUN_EACH_KIND` 派发 6 种、共 30 个差分断言）。**改前即绿**：逐文件走查证实 6 个
`Heap*Buffer::Constructor` 都先 `FAIL_RETURN(CheckBounds(off, len, size))`——
该守卫用 Long 求和防溢出并返回 IOOBE，故后面的 `off + len` 在守卫通过后不可能
溢出（off+len <= size <= INT_MAX）。**结论：6 种本来就与 java 一致，无需修复**；
缺该守卫的从来只有 HeapByteBuffer，正是 B211 补上的。**上批遗留判断有误，已同步
更正 known-issues 的 B211 行**。aubsan 树判据 rc=0、无 runtime error/ASan 报告。
`testTypedBuffers` 24 → **25 例全绿**。回归：release 全套 244 二进制 /
243 passed / 0 failed / 8 skipped / 3895 例零失败（实测，+1 即 B212 判据）。

**2026-11-06（B59 账本探针的首次有效实测；并行线，非修复）**：aubsan 树
`dbg.address-undefined` 的 16 线程 `comoConcurrentSoak`，30s 窗口、seed
20261099 三轮 + 20261013 一轮 + 20261018 一轮，五轮全部 rc=0、
`LEDGER-IMBALANCE` 0 条、无 ASan 报告、量具答 nothing was lost。**量具三坑已查清**：
make 目标是 `comoConcurrentSoak`；aubsan 树路径是 `como.linux.x64.dbg.address-undefined`；
`--duration` 的 `m` 后缀不被识别（`1m` 被当 1 小时，须写 `30s`/`60s`），
且长窗口后台跑多次被长等待中断，改为短轮次前台跑才拿到有效结果。
**结论边界**：短窗口五轮不能宣称 B59 已修——该 UAF 是概率性的、与负载强相关，
原条目的「单种子 601 秒零报告」已被 seed 20261099 的崩溃证伪；风险等级仍为高，
UAF 尾巴未闭环。下一步需无长等待干扰的 120s×6 轮统计或账本反查多减点。

**2026-11-06（B213：java.lang.Math 的 FloorDiv/FloorMod/Round 差分走查，风险排除批）**：
按任务书专项一选 java.lang 数值边界。逐方法对照 JDK：`Math.h` 的 inline
FloorDiv/FloorMod 对 `MIN/-1` 提前特判（避免 C++ 有符号除零/溢出 UB）、用 `x % y`
代替 `r*y` 避免乘积溢出；Max/Min 的 NaN 传播与 -0.0 特判、Signum 的无符号防溢出、
Round 的 NaN/无穷/half 语义均与 java 一致。`CMath` 的四个 ECode 方法都已对
`y==0` 返回 `E_ARITHMETIC_EXCEPTION`（java 的 ArithmeticException），且
`Math::FloorDiv/Mod` 无其它直接调用方（直接 C++ 调用需调用方保证 y 非零，属
错误码体系的有意设计差异，非迁移错误）。JVM 探针 `FloorProbe.java` 取真值：
`(1,0)`→ArithmeticException、`(MIN,-1)`→div=MIN mod=0、`(-1,2)`→(-1,1)、
`(1,-2)`→(-1,-1)。既有 `TestFloorDivisionAndRemainder` 与 `TestRounding` 已覆盖
5 组差分、MIN/-1、Long 边界、NaN 与无穷，**唯一缺口是除零错误路径无判据**。
本批追加 `WhatJavaAnswersOfAFloorDivisionByNothing`（四个 ECode 方法各一问），
改后即绿、`testCMath` 10 -> **11 例全绿**。**结论：Math 模块未发现需修缺陷，
风险排除**，不硬造 Bug。回归：release 全套 244 二进制 / 243 passed / 0 failed /
8 skipped / 3896 例零失败（实测，+1 即 B213 判据）。

**2026-11-06（B214：全库裸调用扫描发现的 B194 家族漏网吞码，真缺陷批）**：
连续多模块（ConcurrentSkipListSet、Math、ThreadPoolExecutor、CountDownLatch、
Collections 工具方法、6 种 typed buffer）走查均为「风险排除」后，改做按缺陷史的
系统性扫描：全库 ECode 方法名 1982 个、裸调用语句 3229 处（399 个方法名），
收窄到最危险的 `HasNext`/`Next` 裸调用 66 处，发现 **AbstractMap.cpp 与
HashMap.cpp 是 B194/B195 的漏网**：AbstractMap 的 ContainsValue/ContainsKey/
PutAll/ToString 里 `it->Next(e);` 仍是裸语句（10 处），`IMapEntry::Probe(e)->
GetValue(v)`/`GetKey(k)` 在逗号表达式或裸语句里被丢弃（4 处、无 Probe 空检查）；
HashMap::CloneImpl 连 `it->HasNext(hasNext);` 也裸调用（拒答时残值可致死循环）。
修：全部改 FAIL_RETURN，Probe 结果先做空检查。**判据**：复用 B194 的 stub 模式，
`RefusingIterator214`（Next 恒拒答 CME）+ `StubSet214`（AbstractSet 子类，需补
ISet::Contains 纯虚）+ `StubMap214`（AbstractMap 子类，只需覆盖 GetEntrySet），
注入 ContainsValue/ContainsKey 两例；改前 rc=1（答另一错误码而非 CME）、改后绿，
testCollections 84 -> **86 例全绿**，aubsan rc=0 无内存报告。**记档**：B212/B213
为风险排除批、不占 B 表缺陷行；全库其余 56 处 `HasNext`/`Next` 裸调用待逐批审；
HashMap::CloneImpl 无注入判据（entrySet 为内部类）。回归：release 全套 244 二进制 /
243 passed / 0 failed / 8 skipped / 3898 例零失败（实测，+2 即 B214 两判据）。

**2026-11-06（B215：B214 遗留的下一文件 Hashtable，真缺陷批）**：沿全库裸调用
扫描结果审 Hashtable.cpp，发现与 B214 完全同形的 5 个块：PutAll 的
`m->GetEntrySet(entries)`/`entries->GetIterator(it)`/`it->Next(obj)` 与
`IMapEntry::Probe(obj)->GetKey/GetValue` 全为裸语句；ToString 与 Equals 的
循环同样吞 Next 与 entry 的 key/value，且无 Probe 空检查。修：5 个块全部
FAIL_RETURN + Probe 空检查。**判据设计记档**：`RefusingIterator215` 的 `HasNext`
只答一次 true、`Next` 填入合法的 `AbstractMap::SimpleEntry` 但返回 CME——
故意让改前「既不崩于空 entry、也不死循环」，而是稳定答 NOERROR（把拒答的
entry 放进表里），比崩溃更清楚地暴露吞码；改前 rc=1（`Which is: 0`）、改后绿，
testCollections 86 -> **87 例全绿**，aubsan rc=0。**本批未改（如实）**：ToString
的 `sb->Append` 裸调用、静态 `IInterface::Equals`/`Object::Equals`、Equals 里
逗号表达式的 `t->Get`/`t->ContainsKey` 吞码，以及其余 13 个文件的裸调用
（含 InternalLocaleBuilder/LanguageTag 的无参 Next 需先辨明是否为 IIterator）。
回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3899 例零失败（实测，+1 即 B215 判据）。

**2026-11-06（B216：集合基类的 6 处裸 Next，B214 家族第三批）**：沿全库裸调用
扫描审 AbstractSet::RemoveAll（两处）、AbstractList::AddAll(index,c)、
AbstractSequentialList 的 Set/Remove/AddAll（三处），共 6 处 `it->Next(...)`
仍是裸语句（HasNext 早已 FAIL_RETURN）。全部改 FAIL_RETURN。**判据路径记档**：
先用 `ICollection::AddAll`（实际走 B194 已修的 AbstractCollection::AddAll）与
`CLinkedList::AddAll(index,c)`（被 AbstractSequentialList::AddAll 覆盖）两次注入，
改前都绿；**没有降低预期或改判据期望**，而是换成 `StubList216`（AbstractList 的
直接子类）确定命中 `AbstractList::AddAll(index,c)`，第三次才拿到改前 rc=1
（NOERROR 静默接受）。stub 复用 B215 的 `RefusingIterator215`（HasNext 一次 true、
Next 填合法对象但返回 CME，避免改前崩溃或死循环）。改后绿，testCollections
87 -> **88 例全绿**，aubsan rc=0。**本批未改（如实）**：这些函数里
`Remove(obj,&changed)`/`it->Set(obj)`/`Add(index++,e)`/`c->Contains(obj,...)`/
`it->Remove()` 的裸调用，以及其余 10 余个文件的裸调用需逐批审。
回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3900 例零失败（实测，+1 即 B216 判据）。

**2026-11-06（B217：TreeMap/TreeSet 的裸调用，家族第四批；无独立判据如实记档）**：
沿全库裸调用扫描审 TreeMap.cpp（BuildFromSorted 递归抽取块 5 处、
NavigableSubMap::EntrySetView::GetSize 2 处）与 TreeSet.cpp（AddAll 快速路径
调用 AddAllForTreeSet 1 处，第三层吞码）。共 7 处改 FAIL_RETURN，entry 与
stream 的 Probe 结果先做空检查。**判据如实**：TreeMap 的迭代器来自内部实现
或私有构造路径，注入需实现 ISortedSet 的 8 个纯虚且快速路径还要求 Comparator
匹配，成本高且脆弱；按 B215 的 CloneImpl 先例，本批不做独立注入判据、
不虚构覆盖，由同族 B214/B215/B216 的 stub 判据与 release 全套回归覆盖。
**设计差异确认**：Collections::Reverse 本身是 void（java 的 reverse 也 void），
在 ECode 体系下无法传播迭代器/Set 的拒答，属 B195 已识别的 void 上下文
有意差异，不改公开契约，只记档。回归：release 全套 244 二进制 /
243 passed / 0 failed / 8 skipped / 3900 例零失败
（实测，本批无新增判据、总数不变）。**盘点更正**：InternalLocaleBuilder/
LanguageTag 的 25 处无参 `itr->Next()` 是 `StringTokenIterator::Next()`
（返回 String、非 ECode），属扫描误报，不是吞码，从遗留清单排除。

**2026-11-06（B218：全库裸调用扫描的误报排查与遗留面收敛，无代码改动）**：
继 B214-B217 后，对剩余两类形态做精确复核：
- **FAIL_RETURN 续行误报**：初版正则把 6 个 `ByteBufferAsXxxBuffer::AsReadOnlyBuffer`
  里跨行 `FAIL_RETURN(bb->Constructor(...))` 的参数行当成裸调用；按「未闭合的
  FAIL_RETURN( 层」重扫后，真裸 `Constructor` 调用为 36 处（原 47）。
- **非 ECode 的 Next 误报**：`InternalLocaleBuilder`/`LanguageTag` 的 25 处无参
  `itr->Next()` 是 `StringTokenIterator::Next()`（返回 `String`、非 ECode），
  与 IIterator 的吞码无关，从遗留清单排除。
- **抽查 36 处的关键调用点**：`ArrayList::SubList` 与 `Sublist::SubList` 在构造前
  已有 `FAIL_RETURN(SubListRangeCheck(...))`，且 `Sublist::Constructor` 恒返回
  NOERROR；`Condition::Constructor`、`LockForReading::Constructor`、
  `ReadLockView::Constructor`、`WriteLockView::Constructor` 均只赋值、恒 NOERROR。
  这些裸调用不吞任何可达错误，属代码风格差异；按「不做无关重构」不改，
  也不硬造 Bug。

**剩余待审（如实）**：`CharsetDecoderICU`/`CharsetEncoderICU` 的 NewInstance、
`CoderResult`、`CodingErrorAction`、`FormattedFloatingDecimal`、`Currency`、
`ServiceLoader`、`TreeMap:920`、`ICU`/`TimeZoneNames`/`ZoneInfoDB` 的缓存构造、
`MessageFormat`/`NumberFormat` 的字段构造、`BlockGuard` 的 ThreadLocal 构造，
以及已修函数里 `Remove/Set/Add/Contains` 的逗号/裸调用、ToString 的
`sb->Append` 与静态 Equals。这些需逐个确认「ECode 函数内 + 被调方法有非
NOERROR 分支 + 可注入判据」后再动。本批无测试数量变化、无生产代码改动。

**2026-11-06（B219 续盘点：Currency/ServiceLoader 一类构造链，风险排除）**：
按 B218 剩余清单抽查 `Currency::GetInstance(String)`：`IsCurrencyCode` 在构造前
已拦截非法代码（返回 null），`Currency::Constructor(currencyCode)` 只赋值、恒
返回 NOERROR，故 114 行的裸调用不吞任何可达错误；java 的
`Currency.getInstance("INVALID")` 抛 IllegalArgumentException 由前置校验对应。
**结论：剩余 36 处裸 Constructor 调用中，已抽查的 12 处（6 个视图、
ArrayList 两处 SubList、四个锁的 Condition/视图构造、Currency）全部为
「前置校验已有」或「被调方法恒 NOERROR」，未发现可达缺陷、未做无关重构。**
下一批应转向任务书专项二（对象生命周期与并发交叉）与专项三（反射元数据、
ABI、RPC 一致性），或继续核对其余未抽查的构造链（CharsetDecoderICU/
CharsetEncoderICU 的 NewInstance、CoderResult、FormattedFloatingDecimal、
ServiceLoader、TreeMap:920、ICU/TimeZoneNames/ZoneInfoDB 缓存、
MessageFormat/NumberFormat 字段、BlockGuard ThreadLocal）。本批无代码、无
测试数量变化。

**2026-11-06（B220：ToString 的 (this Map) 身份判定，Java 差分；真缺陷批）**：
以 JVM 探针 `ToStringProbe.java`/`SelfMapProbe.java` 取真值：equals 恒 true 的
key/value 在 Hashtable/HashMap/TreeMap 的 toString 里都得 `{KEY=V}`/`{K=KEY}`
（java 用 `==`），而 key=self/value=self 得 `{(this Map)=V}`/`{K=(this Map)}`。
全库扫到 4 处 `Equals(..., this)` 判 `(this Map)`：AbstractMap 的 key/value、
Hashtable 的 key/value，其中 3 处用 `IInterface::Equals`、1 处（Hashtable 的
value）用 `Object::Equals`。**自我更正**：key 侧判据改前即绿，证明
`IInterface::Equals` 实为身份语义、那 3 处与 java 一致；按证据把缺陷收缩到
`Object::Equals` 一处，不硬造 Bug。该处调 value 自己的 equals，把「对谁都答
equal」的 value 误写成 `(this Map)`，并吞掉 equals 的拒答。**修**：换成
`IInterface::Equals(value, (IHashtable*)this)`。**判据**：`AlwaysEqualKey220`
（AbstractList 子类、Equals 恒 true、ToString 答 KEY）+ 三例（key 侧排除、
value 侧改前 rc=1 实测 `Hashtable: {7=(this Map)}`、自引用行为锁），改后全绿，
testCollections 88 -> **91 例全绿**，aubsan rc=0 无内存报告。**排除**：
`DateFormat.cpp:301` 的 `Object::Equals(thisTz, otherTz)` 是两字段 equals 比较，
非身份判定，java 语义正确。**遗留**：`Hashtable::ToString` 的
`Object::ToString(value)` 静态 helper 与 `sb->Append` 裸调用（B215 已记档）。
回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3903 例零失败（实测，+3 即 B220 三判据）。

**2026-11-06（B221：专项三首批深度元数据判据，风险排除批）**：任务书专项三
此前只有 `TestMetadataDescribesTheCoclass` 查 Name/Namespace。本批盘点
`como/runtime/reflection/` 的元数据面（`CMetaCoclass::GetInterfaceNumber/
GetAllInterfaces`、`CMetaInterface::GetMethodNumber/GetAllMethods`、
`CMetaMethod::GetParameterNumber/GetAllParameters/GetOutArgumentsNumber`、
`CMetaParameter::GetIndex/GetIOAttribute/GetType`），先怀疑「Get*Number 未先
BuildAll* 会返回 0」——**经源码核查排除**：`CMetaCoclass` 构造时
`mInterfaces(mk->mInterfaceNumber - 1)` 已定长、`CMetaInterface` 构造时
`mMethods(CalculateMethodNumber())` 已定长，懒构建只填元素不改长度；
`GetOutArgumentsNumber` 返回 `mHasOutArguments`（CreateArgumentList 的
分配计数），不是 out 参数个数，不可拿它做数量断言。**判据**：
`test/libcore/como/core/cmath/main.cpp` 新增
`MetadataKeepsTheNumberOfMethodsAndTheOrderOfParameters`，遍历 `CID_CMath`
的每个接口、每个方法、每个参数，断言接口/方法/参数数量与数组一致、
参数 `GetIndex` 等于下标、方法签名非空。改前即绿、`testCMath` 11 ->
**12 例全绿**、aubsan rc=0。**覆盖边界（如实）**：仅覆盖 CMath 一个
coclass；签名内容、参数类型与 IOAttribute 方向、ABI 布局、跨编译配置
差异、反射 Invoke 与直接调用的一致性仍未逐项比对，留后续批次。
回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3904 例零失败（实测，+1 即 B221 判据）。

**2026-11-06（B222：CStringBuffer::Append(IInterface*) 的拒答吞码，B193 漏网）**：
java 的 StringBuilder.append(Object) 走 String.valueOf(obj) 到 obj.toString()，
拒答即向外抛；COMO 的 CStringBuffer 用静态 helper Object::ToString(obj)（返回
String、无法携带 ECode），拒答被吞成普通文本。**关键对照**：姊妹类
CStringBuilder::Append(IInterface*) 早在 B193 已改成 IObject::Probe(obj)->ToString
加 FAIL_RETURN（注释在案），CStringBuffer 没跟上，两个 builder 行为分叉。
修：改成与 CStringBuilder 同形（null 答 "null"、非运行时对象保留旧路径、
其余 Probe 加 FAIL_RETURN 虚 ToString）。**判据**：
`RefusingToString222`（AbstractList 子类、ToString 恒拒答 CME）+ 两例
（改前 rc=1 实测 NOERROR 吞码、普通文本行为锁），改后全绿、
testStringBuffer **16/16 绿**、aubsan rc=0。**遗留（如实）**：全库还有 8 处
Object::ToString 调用点需逐个判据（AbstractStringBuilder::Insert、
CString.cpp:490、StringUtils.cpp:773/786、Hashtable::ToString 两处、
Thread/FieldPosition 的日志），Hashtable::ToString 整块的 sb->Append 裸调用
亦未修（B215 记档）。回归：release 全套 244 二进制 / 243 passed / 0 failed /
8 skipped / 3906 例零失败（实测，+2 即 B222 两判据）。

**2026-11-06（B223：Hashtable::ToString 整块吞码收口）**：把 B215（循环内
Next/GetKey/GetValue）、B220（value 侧身份判定）、B222（CStringBuffer 的
append(Object)）三批分别记档的遗留一次收口。该函数的 `GetSize`、
`GetEntrySet`、`entries->GetIterator` 与 6 处 `sb->Append(...)` 全是裸语句，
key/value 的文本又走静态 `Object::ToString`，java 的 `toString()` 拒答被
两层吞掉。**修**：整块改全链 `FAIL_RETURN`，key/value 改走
`sb->Append(IInterface*)`——`sb` 是 `CStringBuilder`，其 `Append(IInterface*)`
在 B193 已用 `IObject::Probe` 加 `FAIL_RETURN` 虚 ToString，拒答自然传播；
`this Map` 身份判定与 B220 修复保留。**判据**：`RefusingToString223`
（AbstractList 子类、ToString 恒拒答 CME）+ key/value 两例，改前 rc=1 双红
（NOERROR），改后绿；**行为锁**：B220 三例仍 3/3 绿（equals 恒 true 的
key/value 不写 `(this Map)`、key/value=self 仍写），testCollections
91 -> **93 例全绿**，aubsan 五例 rc=0。**排除**：`AbstractMap::ToString`
在 B214 已用 `FAIL_RETURN(sb->Append(key))`，同一传播路径，无需再改。
**遗留**：其余 8 处 `Object::ToString` 调用点（AbstractStringBuilder::Insert、
CString.cpp:490、StringUtils.cpp:773/786、Thread/FieldPosition 日志）待逐批审。
回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3908 例零失败（实测，+2 即 B223 两判据）。

**2026-11-06（B224：AbstractStringBuilder::Insert(Object) 的拒答吞码）**：
沿 B222/B223 的 `Object::ToString` 遗留面查到基类 `AbstractStringBuilder::
Insert(offset, IInterface*)`：`return Insert(offset, Object::ToString(obj))`，
与 java 的 `insert(int, Object)`（走 String.valueOf 到 obj.toString()）不符，
拒答被静态 helper 吞掉。**修**：改成与 B193 的 CStringBuilder::Append、
B222 的 CStringBuffer::Append 同形（null 答 "null"、非运行时对象保留旧路径、
其余 IObject::Probe 加 FAIL_RETURN 虚 ToString）；因实现在基类，
CStringBuilder 与 CStringBuffer 两个 builder 同时受益。**判据**：
`RefusingToString224`（AbstractList 子类、ToString 恒拒答 CME）+ 两例
（改前 rc=1 实测 NOERROR、null 行为锁得 `abnullcd`），改后全绿，
testStringBuilder 31 -> **33 例全绿**，aubsan rc=0。
**本批未修（如实）**：`CString::ValueOf(IInterface*, String&)` 是同形 ECode
函数，但公开入口在静态类接口上、判据未建立，按「不修没有判据的代码」
留后续批先查清入口；`StringUtils::Format` 返回 String（非 ECode）属 B195
已识别的设计限制；`Thread.cpp`/`FieldPosition.cpp` 的 Object::ToString
仅用于日志文本，低风险。回归：release 全套 244 二进制 / 243 passed /
0 failed / 8 skipped / 3910 例零失败（实测，+2 即 B224 两判据）。

**2026-11-06（B225：Object::ToString 遗留面的可达性盘点，无代码改动）**：
承接 B222/B223/B224 的静态 helper 吞码族，逐个判定剩余调用点：
- `CString::ValueOf(IInterface*, String&)` 是同形 ECode 函数，但
  `StringClass.cdl` 的 6 个 ValueOf 重载（Boolean/Char/Array<Char>/
  Double/Float/Integer）里**没有 IInterface* 版本**，全库也无内部调用者，
  属 CDL 未暴露的不可达实现方法。**按「不修没有判据的代码」不改，
  风险排除**（B224 记档的待办至此结案）。
- **新发现两处此前漏扫的调用点**：`AttributedString.cpp:142` 的
  `AttributeEntry::ToString`（ECode）用 `Object::ToString(mKey) + "=" +
  Object::ToString(mValue)`；同文件 `AttributeEntry::GetHashCode`（ECode）
  用 `Object::GetHashCode(mKey) ^ Object::GetHashCode(mValue)`，两处都吞
  key/value 的拒答（B199 家族）。`AttributeEntry` 是文件内类，但经
  `AttributedString::GetIterator` 交出的 `IMapEntry` **可达**，下一批应
  以拒答 ToString/GetHashCode 的 key 桩建判据后再修。
- `DecimalFormat.cpp:329` 的 `Object::ToString(n)` 在数值格式化路径
  （n 为 Number），需单独判据；`CStringBuilder.cpp:81` 是 B193 保留的
  「非运行时对象」兜底路径；`StringUtils::Format` 返回 String（非 ECode）
  属 B195 已识别的设计限制；`Thread.cpp`/`FieldPosition.cpp` 仅日志文本。
本批无生产代码、无测试数量变化。

**2026-11-06（B226：AttributeEntry 的 ToString/GetHashCode 吞拒答）**：
承接 B225 盘点定位的可达缺陷。`AttributedString.cpp` 的文件内类
`AttributeEntry`（IMapEntry）用静态 `Object::GetHashCode(mKey/mValue)` 与
`Object::ToString(mKey/mValue)`，把 key/value 的拒答吞成普通 hash/文本；
java 的 `Map.Entry` 会向外抛。**判据路径**（6 步公开链路）：
`CAttributedString::New(text)` → `AttributedCharacterIteratorAttributeFactory::
GetLANGUAGE` 取 IAttribute → `AddAttribute(attr, 拒答 value 桩)` →
`GetIterator` → `ICharacterIterator::First` 推进到有效 run →
`GetAttributes` → `GetEntrySet` → entry 的 `ToString`/`GetHashCode`。
`RefusingValue226`（AbstractList 子类、ToString/GetHashCode 恒拒答 CME）
置于 value 侧，因为 key 必须是 IAttribute 不便注入。改前 rc=1 双断言红
（NOERROR），改后绿，testAttributedString 15 -> **16 例全绿**，aubsan rc=0。
**修**：`GetHashCode` 改 `FAIL_RETURN(como::util::ElementHashCode(...))`
两项后异或；`ToString` 改 `IObject::Probe` 加 FAIL_RETURN 虚 ToString
（null 字段写 "null"）。**本批未修（如实）**：`AttributeEntry::Equals`
仍用静态 `Object::Equals` 双比较，需两个 entry 的比较判据，按「不修没有
判据的代码」留后续；`DecimalFormat.cpp:329` 的 `Object::ToString(n)` 亦待判据。
回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3911 例零失败（实测，+1 即 B226 判据）。

**2026-11-06（B227：AttributeEntry::Equals 的传播与方向双修）**：
B226 记档的同类第三处。`AttributeEntry::Equals` 用静态
`Object::Equals(other->mKey, mKey) && Object::Equals(other->mValue, mValue)`，
两层问题：静态 helper 无法携带 ECode（拒答被吞成普通布尔），且比较方向
与 java 相反——`Map.Entry.equals`（AbstractMap.SimpleEntry 与 Android
同款）问 `key.equals(e.getKey())`（this 在前），COMO 把 other 放在了前面。
**修**：`ElementEquals(mKey, other->mKey)` 后按 java 短路，再
`ElementEquals(mValue, other->mValue)`，传播与方向同时对齐。**判据**：
`RefusingEquals227`（Equals 恒拒答 CME）+ 双桩（两个不同实例——同一实例
会被静态 helper 的指针相等短路，equals 根本不被问）+ 两次 GetAttributes
取两个 entry，改前 rc=1（NOERROR 吞码）、改后绿；**行为锁**：B226 判据
仍绿，testAttributedString 16 -> **17 例全绿**，aubsan rc=0。
**遗留**：`DecimalFormat.cpp:329` 的 Object::ToString(n) 待判据；
`StringUtils::Format` 返回 String（非 ECode）设计限制；
`Thread.cpp`/`FieldPosition.cpp` 日志文本低风险。
回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3912 例零失败（实测，+1 即 B227 判据）。

**2026-11-07（B228：Object::ToString 吞码族的遗留收口，无代码改动）**：
对 B224/B225 记档的最后两项做可达性终判：
- `DecimalFormat::Parse`（ECode）里的 `Object::ToString(n)`：`n` 由内部解析
  产生（CLong/CDouble/CBigInteger），不是用户注入的对象，拒答桩无法注入，
  按「不修没有判据的代码」不改（该处属防御性可留），结案。
- `CString::ValueOf(IInterface*, String&)`：`StringClass.cdl` 的 6 个
  ValueOf 重载无 IInterface* 版本，全库亦无调用点，属 CDL 未暴露的不可达
  死方法，风险排除（B224 记档的待办至此结案）。
**Object::ToString 静态 helper 吞码族至此全部收口**：可达缺陷四处已闭环
（B222 CStringBuffer::Append、B223 Hashtable::ToString 整块、
B224 AbstractStringBuilder::Insert、B226 AttributeEntry::ToString）；
不可达项（CString::ValueOf、DecimalFormat 解析路径、Thread/FieldPosition
日志文本）与设计限制（StringUtils::Format 返回 String）已全部判定并记档。
同族的 GetHashCode/Equals 面：B226 修了 AttributeEntry::GetHashCode，
B227 修了 AttributeEntry::Equals；其余 ElementEquals/ElementHashCode 的
全库覆盖已由 B199-B207 各批完成。本批无生产代码、无测试数量变化。

**2026-11-07（B229：SimpleEntry/SimpleImmutableEntry 的 6 处吞码与方向）**：
全库静态 helper 扫描（Object::GetHashCode 42 处、Object::Equals 77 处）落到
AbstractMap 的两个 entry 类：SimpleEntry 与 SimpleImmutableEntry 各自的
GetHashCode/ToString 用静态 helper 吞 key/value 拒答；SimpleImmutableEntry::
Equals 除静态双比较外方向也与 java 相反（other 在前），且 e->GetKey/
GetValue 是裸调用；SimpleEntry::Equals 虽在 B199 已用 ElementEquals，
其 e->GetKey/GetValue 两处裸调用漏网。**修**（6 处）：GetHashCode 改
ElementHashCode（null 计 0）、ToString 改虚传播（null 写 "null"）、
两个 Equals 改 ElementEquals 加 java 短路、四处 GetKey/GetValue 改
FAIL_RETURN。**判据**：`RefusingHashText229`（三方法恒拒答）+ 两例
（SimpleEntry 的 hash/text；SimpleImmutableEntry 的 hash/text/Equals，
拒答来自 this 自己的 key，即 java 先问的那个），改前 rc=1 多断言红
（NOERROR）、改后绿，testCollections 93 -> **95 例全绿**，aubsan rc=0。
**设计限制（如实）**：Objects::GetHashCode/Equals 返回 Integer/Boolean
（java 对齐签名），ECode 体系下无法传播，不改契约；其余约 30 处
Object::GetHashCode 调用点按「ECode 函数内」逐批筛。
回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3914 例零失败（实测，+2 即 B229 两判据）。

**2026-11-07（B230：HashMap::Node 的三处吞码与裸调用）**：
沿 B229 的静态 helper 扫描落到 HashMap::Node：ToString/GetHashCode 用静态
Object::ToString/Object::GetHashCode（java：key + "=" + value、
key.hashCode() ^ value.hashCode()），key/value 的拒答全被吞；Node::Equals
的 e->GetKey/e->GetValue 是裸调用（ElementEquals 已在 B199 传播，B229 的
SimpleEntry 同款漏网）。**修**（3 处）：ToString 改虚传播（null 写 "null"）、
GetHashCode 改 ElementHashCode（null 计 0）、Equals 的 GetKey/GetValue 改
FAIL_RETURN。**判据**：`RefusingHashText230`（GetHashCode/ToString 恒拒答
CME）置于 **value 侧**，经 CHashMap::Put → GetEntrySet → entry 直接问，
改前 rc=1 双断言红（NOERROR）、改后绿，testCollections 95 -> **96 例全绿**，
aubsan rc=0。**遗留（如实）**：HashMap::Hash(key) 是 static Integer
（HashMap/CHM 全部 hash 计算的入口，9 处调用），key 的 GetHashCode 拒答
在此被吞，改 ECode 需动 9 个调用点，另批做（判据同本批：拒答 hashCode 的
key 经 Put 注入）；LinkedHashMap.cpp:239/446 的 Object::Equals 同族待判据。
回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3915 例零失败（实测，+1 即 B230 判据）。

**2026-11-07（B231：HashMap::Hash 改 ECode，put/get/remove/containsKey 传播 key 的 hashCode 拒答）**：
`HashMap::Hash(key)` 是 static Integer，经静态 Object::GetHashCode（调虚
GetHashCode(Long&) 并丢弃 ECode）算 hash，java 的 hash(Object key) 拒答即
从 put/get/remove/containsKey 向外抛。**修**：Hash 改
`static ECode Hash(IInterface* key, Integer& hash)`（null 计 0 保留，其余
ElementHashCode 传播后做 h ^ (h >>> 16)）；14 处调用点（HashMap 9 +
LinkedHashMap 5）改三行式。**判据**：RefusingHashCode231（仅 GetHashCode
恒拒答）经 CHashMap::Put 注入。**改前证据**（cp 备份 + git checkout 恢复法，
不用 stash）：rc=1 且 size=1——拒答 key 被静默存入表。**连带修复**：AttributeMap::GetEntrySet 的set->Add(entry) 改 FAIL_RETURN（B226 让 AttributeEntry::GetHashCode 传播、本批让 Hash 传播后，复制 entry 的 Add 会收到拒答，java 的 HashSet.add 同样向外抛），B226 判据随之适配（拒答在 GetEntrySet 处透出）。**自纠（重要教训）**：
14 处调用点用两轮 python 批量替换完成，第二轮的 replace(old, "", 1) 把
第一轮未覆盖的 HashIterator::Remove 、LinkedHashIterator::Remove、EntrySet::Remove、LinkedKeySet::Remove、LinkedEntrySet::Remove 五处的
RemoveNode(Hash(key), ...) 整行删掉，既有判据 WhatIsInTheMapIsInTheSet
等三个抓住（it->Remove() 后 size 仍为 2 等），五处全部恢复。**教训：多点机械替换的
每一轮之后，必须 grep 验证目标调用点的总数不减**；本轮靠既有判据兜底，
若无判据此误删将静默通过。改后 testCollections 96 -> **97 例全绿**、testHashMap 68/68、testLinkedHashMap 26/26、
testAttributedString 17/17，aubsan rc=0。**遗留（如实）**：Objects::GetHashCode/Equals 返回 Integer/
Boolean（java 对齐签名）设计限制；LinkedHashMap.cpp:239/446 的
Object::Equals 同族待判据；约 30 处 Object::GetHashCode 非 ECode 上下文
待筛。回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3916 例零失败（第一轮 3906 例 20 失败、五处恢复后重跑达成；+1 即本批判据）。

**2026-11-07（B232：LinkedHashMap 的两处吞码，该族最后一个集合类）**：
`LinkedHashMap::ContainsValue` 用 `IInterface::Equals(v, value) ||
Object::Equals(v, value)` 双比较（身份短路之外走静态 helper 吞拒答，方向
也与 android 的 value.equals(v) 相反）；`LinkedEntrySet::Contains` 用
`Object::Equals((IMapEntry*)candiate, e)` 把 B230 已能传播的 Node::Equals
拒答吞掉。**修**：两处改 `FAIL_RETURN(como::util::ElementEquals(...))`，
ContainsValue 改 android 方向（ElementEquals 的指针短路使同对象身份判定
等价，无需保留 IInterface::Equals 短路），LinkedEntrySet::Contains 保
java 方向并加 null 判。**判据记档（B227 双桩教训的再现与推广）**：
ElementEquals 对同一指针短路，拒答桩必须以另一个实例参与比较才触发——
ContainsValue 用第二个桩作询问值，EntrySet::Contains 用第二个桩作 pair
的 key。`RefusingEquals232`（Equals 恒拒答、GetHashCode/ToString 正常）
+ 两例，改前 rc=1 双红（NOERROR 吞码）、改后绿，testCollections 97 ->
**99 例全绿**，aubsan rc=0。**遗留（如实）**：不对称 equals 的方向实证
（需双类桩）本批未做；Objects::GetHashCode/Equals 返回 Integer/Boolean
的设计限制；约 30 处 Object::GetHashCode 非 ECode 上下文待筛。
回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3918 例零失败（实测，+2 即 B232 两判据）。

**2026-11-07（B233：Hashtable 的 9 处 hash 吞码，全库静态 helper 扫描收尾）**：
全库 `Object::GetHashCode` 的 36 处调用点里，Hashtable 占 9 处且全部在 ECode
函数内：ContainsKey/Get/AddEntry 内 Rehash 重算/Put/Remove/PutIfAbsent/
EntrySet::Contains/EntrySet::Remove 用 `Integer hash = Object::GetHashCode(key)`
（java 的 Hashtable.hash(key) 拒答即向外抛），HashtableEntry::GetHashCode 用
`Object::GetHashCode(mValue)`（B226/B230 同形）。**修**：新增文件级
`static ECode HashtableHash(key, hash)`（ElementHashCode 传播），8 处改
两行式（AddEntry 内 Rehash 重算同款），HashtableEntry::GetHashCode 改
ElementHashCode 传播。**判据**：复用 B231 的 RefusingHashCode231，
`WhatAKeyRefusesToBeHashedComesOutOfHashtablePut` 改前 rc=1（NOERROR 且
size=1，拒答 key 被静默存入表）、改后绿；testCollections 99 -> **100 例
全绿**、testHashtable 38/38。**遗留（如实）**：CHM 的 9 处同族（Get/
PutVal/ReplaceNode/GetHashCode/Node/MapEntry/KeySetView/EntrySetView +
TreeBin::TieBreakOrder 的 static Integer）是最大面，另批做；
DateFormat/DecimalFormatSymbols/Calendar/CalendarDate/
AttributedCharacterIteratorAttribute/Formatter 的各自 GetHashCode 待判据；
Objects 与 Arrays::GetHashCode/TreeBin::TieBreakOrder 返回 Integer 非 ECode
属设计限制。回归：release 全套 244 二进制 / 243 passed / 0 failed /
8 skipped / 3919 例零失败（实测，+1 即 B233 判据）。

**2026-11-07（B234：CHM 的 8 处 hash 吞码，B233 记档的最大面）**：
全库静态 helper 扫描的最大面：ConcurrentHashMap 的 Get/PutVal/ReplaceNode
三处定位（Spread(Object::GetHashCode(key))）、CHM::GetHashCode（遍历）、
Node::GetHashCode、MapEntry::GetHashCode、KeySetView::GetHashCode、
EntrySetView::GetHashCode 全走静态 Object::GetHashCode 吞 key/value 的
hashCode 拒答；java 的 hash(Object key) 与 Map.Entry.hashCode() 拒答即向
外抛。**修**：三处定位改三行式（ElementHashCode(key, rawHash) 后
Spread(static_cast<Integer>(rawHash))），entry 五处改 ElementHashCode 传播
（EntrySetView 处按原代码转 (IObject*)p，Node 多继承的 IInterface 歧义）。
**TreeBin::TieBreakOrder 记语义差异**：java 用 System.identityHashCode
（非用户 hashCode），COMO 用虚 hashCode，另批处理。**判据**：复用
RefusingHashCode231/RefusingHashText230 与两例（Put 与 entry 的
GetHashCode），改前 rc=1 双红（Put 吞码且 size 非 0，拒答 key 被静默
存入；entry 的 GetHashCode 吞成 NOERROR）、改后绿；testCollections 100 ->
**102 例全绿**、testConcurrentHashMap **50/50**，aubsan rc=0。
**判据工程记档**：CHM 的 coclass 工厂头是
como.util.concurrent.CConcurrentHashMap.h（concurrent 子目录），
CConcurrentHashMap 在 como::util::concurrent 命名空间。
**遗留（如实）**：TreeBin::TieBreakOrder 的 identityHashCode 语义差异；
Objects/Arrays::GetHashCode 返回 Integer 非 ECode 的设计限制；text/
calendar 六类的各自 GetHashCode 待判据。回归：release 全套 244 二进制 /
243 passed / 0 failed / 8 skipped / 3921 例零失败（实测，+2 即 B234 两判据）。

**2026-11-07（B235：Formatter 的 %h 吞拒答，text 类唯一可注入判据项）**：
B234 记档的 text 类里，`Formatter::FormatSpecifier::PrintHashCode`（java 的
`%h`）是唯一判据可达的：arg 是 format 参数（用户对象，拒答桩直接注入），
经 `CFormatter::New` + `IFormatter::Format("%h", args)` 直调（ECode）。
改前 rc=1（`Which is: 0`，静态 Object::GetHashCode 吞码），改后绿，
testFormatter 19 -> **20 例全绿**，aubsan rc=0。修：ElementHashCode 传播
后 ToString(static_cast<Integer>(raw), 16)（java 32 位 hex 口径）。
**设计限制（如实）**：StringUtils::Format 返回 String 非 ECode，内部
formatter->Format 的拒答被吞——java 的 String.format 同签名但抛异常，
ECode 体系下无法从 String 返回传播，判据因此改走 IFormatter 直调。
**其余五类（DateFormat/DecimalFormatSymbols/Calendar/CalendarDate/
AttributedCharacterIteratorAttribute）**：各自 GetHashCode 均为 ECode 函数、
模式同 B226/B230/B233，但成员是私有接口对象、公开链路不可注入判据，按
「不修没有判据的代码」暂不修，待找到注入路径后逐类做。
回归：release 全套 244 二进制 / 243 passed / 0 failed / 8 skipped /
3922 例零失败（实测，+1 即 B235 判据）。

**2026-11-07（B236：专项二首批判据，引用计数与并发交叉）**：任务书专项二的
地基走查与首批判据。静态走查 `como/tools/cdlc/util/LightRefBase.h`：
`std::atomic<int>` 的 `fetch_add/fetch_sub(relaxed)` 加删除前的
`atomic_thread_fence(acquire)`，标准 aiken 模式，实现正确（曾怀疑 relaxed
缺 release 语义，fence 在案排除）。**判据**：`test/libcore/como/core/
constructor/main.cpp` 新增两例并发判据（8 线程 AutoPtr 拷贝/释放各 2 万次
+ 只读 GetSize；4+4 线程 REFCOUNT_ADD/RELEASE 各 2 万次），release 与
tsan 双树绿，TSan rc=0、0 处 ThreadSanitizer 警告，testConstructor 6 ->
**8 例全绿**。**量具记档**：TSAN 树是 como.linux.x64.dbg.thread
（como_linux_x64_tsan）；本机内核 ASLR 与 TSan 不兼容（FATAL: unexpected
memory mapping），须 setarch $(uname -m) -R 关地址随机化运行。
**遗留（如实）**：TreeBin::TieBreakOrder 的 identityHashCode 语义差异；
五类私有成员 GetHashCode 待注入路径；RPC/反射与对象生命周期的交叉
（CProxy/CStub 的 AddRef）未覆盖；B59 UAF 未闭环。回归：release 全套
244 二进制 / 243 passed / 0 failed / 8 skipped / 3924 例零失败（实测，+2 即 B236 两判据）。

**2026-11-07（B237：专项二第二批，CProxy/CStub 引用计数走查，无代码改动）**：
任务书专项二/三点名的 RPC 交叉。静态走查 como/runtime/rpc 的引用计数链：
`InterfaceProxy::AddRef/Release(id)` 与 `InterfaceStub::AddRef/Release(id)`
恒返回 1，与其源码注释「An InterfaceStub is not reference counted ... so
delete is what gives it back」一致（拥有者 CStub::~CStub 对 mInterfaces
数组逐个 delete，数组起始清零故 CreateObject 失败安全）——有意设计；
真正的远端引用计数走虚表 `sProxyVtable[0]/[1]` 的
`S_AddRef/S_Release -> mOwner->AddRef/Release(id)`（Object 体系）正确。
**既有量具在案**：test/runtime/rpc 的 clientZMQObjectLeak（target
testRPCZmqCliObjectLeak/testRPCZmqSrv，ZMQ 本地会话），覆盖对象泄漏；
但其构建链独立于 libcore 的 make（testRPCZmq 二进制不在 libcore 树产物
中），量具运行的构建入口待查，本批未跑。无生产代码、无测试数量变化。

**2026-11-07（B238：RPC 泄漏量具的构建与运行尝试，构建入口已解决、运行留待）**：
B237 记档的量具运行：`test/runtime` 的构建入口已解决，rpc 目录的 ZMQ 子目录
挂在 `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable` 环境开关下，带开关 cmake 后
`make rpc` 产出 testRPCZmqSrv 与 testRPCZmqCliObjectLeak（test/runtime/rpc/
{serviceZMQ,clientZMQObjectLeak}/）。**运行未成（如实）**：service 活着但
消息线程持续 recv 超时，client 的 ServiceManager 请求报 REQ 状态机错
（Operation cannot be accomplished in current state）后超时，无运行文档/
脚本（目录无 README），会话调试（端口 8082/8085/8088 的时序与首用例）
待 README 或先例，本批未跑、不虚构结果。无生产代码、无测试数量变化。

**2026-11-07（B238 运行闭环：量具 5/5 全绿，服务端堆零增长；REQ 错的根因是残留进程）**：
按套件 rpc 段的同一会话形状手工复刻（runAllTests.sh 的 RPC_PAIRS：servicemanager
等 8088 就绪 → testRPCZmqSrv 等 "waiting" → 跑客户端）。**先清掉一个残留的
testRPCZmqSrv（占着 8083/8082 一带的端点）之后，B238 的 REQ 状态机错不再
出现**——上一轮「service 活着但 recv 超时」最可能就是残留服务进程占着端点
（与记忆里「跑前先 pkill 残留 testRPCZmqSrv，端口被占会让 rpc 段全红并伪装
成服务解析失败」同一条环境事实）。实测两轮：普通调用/parcelable/远端对象/
服务代理各 2 万次（代理 2 千），服务端 mallinfo 增长**全为 0 字节**，5/5
PASSED、rc=0；第二轮流具首轮多出的 416 字节是末个未放远的对象，第二轮归零。
量具按基线流程用完即删（ZMQ 二进制不留在 245 基线树里，要跑时带开关
`make rpc` 重建），`-s` 套件复核 245 二进制 / 244 passed / 0 failed /
8 skipped / 3932 例零失败。B238 关闭。

**2026-11-07（B239：反射创建一致性判据绿；B240 新发现，Invoke 的静态方法缺陷未修）**：
任务书专项三「通过反射创建对象与直接创建对象的行为是否一致」。**判据**：
cmath 工程 `WhatNewInstanceBuildsAgreesWithTheDirectCreation`，经
CoGetCoclassMetadata + CClass::New(metaCoclass, IID_IClass) + GetConstructors +
IConstructor::NewInstance 反射创建 CMath，Probe(IID_IMath) 非空、对象存活、
静态方法直调同商。**判据工程记档**：CClass::New 第一参是 IMetaCoclass*；
静态方法在 MathStatic::Class（como::core::MathStatic::IID_Class），实例接口
IMath 无 FloorDiv；AutoPtr<IMath> = IMath::Probe(...) 的拷贝构造要求不存在
的 IMath::Probe(IMath*)，类型断言改 object->Probe(IID_IMath)；NewInstance
出参是 AutoPtr<IInterface>&。**B240 新发现（未修）**：Invoke 判据（FloorDiv
经 CreateArgumentList + Invoke）段错误——InvokeImpl 无条件把 thisObject 塞
进参数槽首位，静态方法被按成员方法约定调用、参数错位；且 Invoke 拒绝
thisObject=nullptr（java 反射对静态方法传 null 合法）；根因是元数据缺
IsStatic 标记。判据随之移除并转 known-issues B240 记档，修复另批（CDL/
元数据扩展 + InvokeImpl 的 static 分流）。回归：release 全套 245 二进制 /
244 passed / 0 failed / 8 skipped / 3930 例零失败（实测；+1 即本批判据，
245 含 make rpc 产出的 localObject 等新通过测试，套件曾因 11 个 ZMQ 残留
二进制短暂 75 例失败，删净后恢复）。

**2026-11-07（B240 复核：崩溃不可复现、降级为模型差异判不修；B236 第二例判据更正）**：

- **B240 复核（重要更正）**：重写静态方法 Invoke 判据并实测——`MathStatic::Class`
  上的 FloorDiv 在 C++ 侧是 `override` 虚函数（有 this、在 vtable 里），
  `InvokeImpl` 的 `params[0] = vobjHandle` 正是成员调用约定，**原记档的
  「参数整体错位 → 段错误」机制不成立**。两道门全绿：`IMetaInterface::
  GetMethod("FloorDiv","(III&)E")` 元数据门与 `IClass::GetMethod` →
  `IMethod::Invoke` 类门，商 -3 经 `SetOutputArgumentOfInteger(2,&result)`
  绑定的出参正确带回；`Invoke(nullptr)` 答 `E_ILLEGAL_ARGUMENT_EXCEPTION`
  并写入一个字节不动。判据落 permanent：testCMath 13 → **15** 例
  （`WhatInvokeAnswersIsWhatTheDirectCallAnswers` 含 null 拒收检查、
  `WhatInvokeThroughTheClassDoorAnswers` 类门同答）。真实剩余一处与 java
  的分歧（静态方法可传 null）在 CDL 模型下是模型差异不是缺陷——静态成员
  就是 coclass 所服务 Class 接口的实例方法，接收者是分发必经之路；
  `IsStatic` 元数据扩展（CDL + cdlc + 元数据格式 + 无 this 的 invoke 汇编
  约定）成本远大于收益，**判不修**，known-issues B240 已按证据更正。
- **B236 第二例判据更正（本轮意外收获）**：全套回归中 `testConstructor`
  以 0 例失败（崩溃）出现，单跑复现 **5/10 崩**（Aborted/SIGSEGV）——
  `ConcurrentHoldersOnTheSameObjectAgree` 初版让 4 条线程各 Release 2 万次
  **从未持有**的引用、与 4 条加引用线程并发，计数是起点为 1 的随机游走、
  以高概率瞬时踩到 0，对象按契约被正确删除、后续操作成 UAF；套件负载下
  时序不同而侥幸绿（aubsan 12/12 绿，release 单跑 5/10 崩）。注释里
  「owner 持着所以不可能提前死」的推理不成立。改为两段式（先并发加满
  join、再并发放光），每次 Release 都是本线程先前 Add 的那份，同字并发
  RMW 仍在；改后 release **20/20**、aubsan **8/8** 全绿。教训：**并发判据
  也要先过一遍「这操作契约上允许吗」——释放别人的引用不是量具，是把
  正确的实现拽进未定义行为**。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3932 例零失败**（实测；+2 即 B240 复核的两例判据；testConstructor 的
  8 例重新计入）。

**2026-11-07（B241：cdlc 对 `Constructor() = delete` 生成的类对象 CreateObject 答成功却不造物，已修）**：

- **判据先行且当场抓到**：专项三把 B239 的「反射创建与直接创建一致」铺到
  全构件（testClass 新增 `TestEveryCoclassIsBuiltByItsReflectedDefaultConstructor`：
  逐 coclass 经 `CClass::New` + `NewInstance` 造，建成的必须存活且
  `IObject::GetCoclass` 自报名号一致；构造器全带参的答 UOE 且不交物）。
  首跑即红：`CAttributedCharacterIteratorAttribute` 答 NOERROR、对象为
  null——「答成功即有物」的契约被生成代码打破。
- **根因**：CDL `Constructor() = delete;`（libcore 全仓两处，text.cdl 的
  CAttributedCharacterIteratorAttribute 与 CDateFormatField，都是有意不许
  外部构造的标记类）经 cdlc 生成的类对象 `CreateObject` 只写
  `*object = nullptr;` 就掉进公共尾部 `return NOERROR;`。元数据本身已记录
  `COCLASS_CONSTRUCTOR_DELETED`，错只在发射分支；且不止反射门——任何
  `CoCreateInstance` 直呼同样拿到 NOERROR + null。
- **修法**：deleted 分支改答 `E_UNSUPPORTED_OPERATION_EXCEPTION`（与同族
  两个既有先例同码：「没声明构造器」的生成默认体、「全是带参构造器」的
  `Class::NewInstance` 循环穷尽）；`return NOERROR` 挪进 else 分支，生成物
  不再带不可达的第二个 return。host cdlc 重建后覆盖 prebuilt
  （tools/x64/cdlc，入库）。
- **A/B 干净**：新旧 host cdlc 各生成一份、逐文件 diff，归一化嵌入路径后
  `_cdlc_generated_all.{h,cpp}` 逐字相同——**元数据字节未动**（固定种子
  元数据模糊测试判据不受扰），实质差异恰为两个 coclass 文件的
  `return NOERROR → return E_UOE` 各一处。三棵树（rls/aubsan/tsan）
  touch text.cdl 重生成重编。
- **第二个判据**：`TestTheMarkCoclassesThatRefuseToBeBuilt` 把两个标记类
  逐个钉死（UOE + 不交物；java 对应物是 `Class.newInstance` 的
  `InstantiationException`，归「不支持此构造」一族同码）。
- 工程记档：cdlc 的 `-gen` 要从组件 src 目录用绝对 `-i/-c` 跑（相对路径
  报 "Load metadata from comort failed"）；test 目录的聚合生成文件只嵌
  头与元数据、不含类对象实现，本次生成物波及面仅 libcore/src 的两个
  `_como_*.cpp`，test 目录无需重生成。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3934 例零失败**（实测；+2 即本批 testClass 的两例判据）；aubsan
  testClass 45/45 零报告（ASAN_OPTIONS 带 detect_leaks=0，元数据常驻
  泄漏既存）。

**2026-11-07（B242：「照集合拷贝」的 ToArray 回答被丢，三处已修）**：

- **「自己人不一致」的线索**：`LinkedList::AddAll` 是
  `FAIL_RETURN(c->ToArray(&aHeld))`，`ArrayList::AddAll` 两处与
  `Vector::Constructor(ICollection*)` 却把回答丢在地上。全库扫同形状
  共 4 处，第 4 处（`ThreadPoolExecutor::TakeOutWhatWasStopped`）查后
  不改：内部自持队列不可能拒答、私有函数没有 ECode 通道，如实记档。
- **偏离**：一个 `ToArray` 恒拒 CME 的集合（`RefusingCopy242` 桩）
  落进来，java 的 `addAll`/`Vector(Collection)` 把拒答向外抛；这边
  `ArrayList::AddAll` 答成功什么都不加、`Vector(Collection)` 造出空
  向量答成功。修法三处 `FAIL_RETURN`，构造器失败由生成的 `New` 包装
  传播（`made` 为空）。
- **判据**：testArrayList 34→36（两例 AddAll：ECode=CME 且表原样）、
  testVector 28→29（构造判据：ec=CME 且 `made` 为空）。**改前对照**：
  三处 `FAIL_RETURN` 撤掉重编——arraylist 两例红、vector 一例红且
  临时打印钉死 `ec=0x0`（吞码）+ 交出向量；恢复后全绿。aubsan
  两二进制全绿零报告。
- **工程记档（两条都要紧）**：(1) vector 测试文件 LF 为主夹游离 CRLF，
  追加必须按字节进行，整篇重写会全删全加；(2) **testVector 编不过时
  make 的错误被 tail 吞掉、陈旧二进制让我误判「绿」过一轮**——判据
  用的 filter 必须能匹配到新用例名才说明新桩真的编进去了；`SyncObject`
  在 `como::core`（要 using + include）、`IID_ICollection` 在宏里是
  不带限定展开（文件里得有 `using como::util::IID_ICollection;`）。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3937 例零失败**（实测；+3 即本批三例判据）；aubsan 两二进制全绿
  零报告。

**2026-11-07（B243：AbstractList 的窗口 lookup 丢回答 + LastIndexOf 方向错，已修）**：

- **判据先行，先抓到的是方向错**：给 testArrayList 加健康窗口的
  IndexOf/LastIndexOf 判据（含 null 元素各位置），当场红——
  `subList(0,3).lastIndexOf(3)` 答 **-1** 应答 2。根因：
  `AbstractList::LastIndexOf` 用**从头开始**的 listIterator 向后走
  （`HasPrevious` 立刻假），java 是 `listIterator(size())` 从尾走；
  ArrayList 自身有直接走数组的覆盖所以既有测试从没红过，受害者是
  `ArrayList::Sublist` 这类继承者。
- **同函数的两处丢回答一并修**：`HasPrevious`/`Previous`/`Next` 全是
  逗号写法丢回答（`hasPrev` 未初始化直接进循环条件）；`GetSize` 的
  回答也丢——失效窗口的 CME 被吞成垃圾 size，`GetListIterator(size)`
  随之答 **IOOBE(0x80010105) 而不是 CME(0x80010901)**，实证链在改前
  对照里钉死。修法：全部走查调用 `FAIL_RETURN`，walk 改
  `GetListIterator(size, it)` 从尾走。
- **判据**：testArrayList 36→39（健康表三处位置 + 失效窗口的两个
  lookup 必须答 CME + 不交位置）。改前对照：方向错当场红（-1 vs 2），
  IOOBE 链当场红（码不符）；修后全绿。aubsan testArrayList 39/39
  零报告。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3940 例零失败**（实测；+3 即本批三例判据）。

**2026-11-08（B244：map 相等性把参数 map 的回答丢在地上，六处已修）**：

- **全库逗号写法扫描**（`if (x->Foo(y), ...)` 家族）：libcore 剩余十余处，
  只有 `AbstractMap::Equals` 与 `Hashtable::Equals` 的六处落在**调用方
  传入的 map** 上——`GetSize` 的 `othSize` 是没人写过的栈值，拒答 map
  落进来 equals 答「不同」而不是 CME；`Hashtable::Equals` 非空分支的
  `t->Get(key, v1);` 也丢（同函数的另一分支早已 `FAIL_RETURN`，B229
  收口时漏了它——「自己人只有一处没跟上」）。其余逗号点都在内部自持
  结构上、无公开注入路径，查后不改，如实记档。
- **判据**（`RefusingMap244` 桩，SyncObject+IMap）：testCollections
  102→103（`GetSize` 恒拒 CME；改前 ec=0 实测红）、testHashtable
  38→39（`GetSize` 答 1/NOERROR、`Get` 拒 CME，走非空分支钉死 619
  行；改前 ec=0 实测红）。修后全绿，aubsan 两二进制零报告。
- **工程记档**：collections 测试文件里已有多个同形 `size = 1;` 桩块，
  python 整块替换撞 6 处——按行号改；AbstractMap.cpp 是 CRLF 混 LF，
  整文件 replace_in_file 全删全加、要按字节改。判据桩的两难：同一份
  桩既要钉 GetSize 又要钉 Get——两个文件各放一份、各按自己要走的
  分支设计，collections 侧第一版桩 GetSize 答 1 让修复后合法地答了
  「不同」、判据白红一轮，改成拒答才转绿。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3942 例零失败**（实测；+2 即本批两例判据）。

**2026-11-08（B245：CHM 的 equals 也丢参数 map 的回答，两处已修）**：

- B244 的同族第三处：`ConcurrentHashMap::Equals` 的
  `m->Get(p->mKey, v);` 与 `m->GetEntrySet(entrySet);` 都不接回答。
  参数 map 的 `Get` 恒拒 CME 落进来，`v` 是没人写过的值、比较后答
  「不同」+NOERROR；java 的 `m.get(key)` 抛则抛。修法两行
  `FAIL_RETURN`。
- **判据**：testConcurrentHashMap 50→51（`RefusingGetMap245` 桩：
  `GetSize` 答 1/NOERROR、`Get` 恒拒 CME；改前 ec=0 实测红、修后绿）。
  `GetEntrySet` 那处无独立判据（改前行为落在 FOR_EACH(null) 上、形状
  不可控，如实记档）。aubsan testConcurrentHashMap 51/51 零报告。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3943 例零失败**（实测；+1 即本批判据）。

**2026-11-08（B246：String.valueOf(Object) 吞对象 ToString 的拒答，已修）**：

- 吞码族静态 helper 剩余调用点逐一归类后的最后两处之一（另一处
  `CStringBuilder::Append(IInterface*)` 查后确认 B193 已修——「自己人
  已修、这处没跟上」不是缺陷）。`CString::ValueOf(IInterface*, String&)`
  是 `StringStatic::Class::ValueOf(Object)` 的实现，`str =
  Object::ToString(obj); return NOERROR;`——拒答对象落进来交出垃圾文本
  答成功；java 的 `String.valueOf(obj)` 是 `obj.toString()` 抛则抛。
  修法照 B193 形状：null 答 "null"、非运行时对象走旧路、
  `IObject::Probe` 后 `FAIL_RETURN`。
- **判据**：testCString 21→22（`RefusingText246` 桩：SyncObject 直接
  覆盖 ToString——SyncObject 本身就是 IObject，桩再列 IObject 撞
  「歧义基类」；桩指针经 `(IInterface*)(IObject*)` 双段转换）。改前
  对照：回退重编 ec=0 实测红；修后全绿，aubsan testCString 22/22
  零报告。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3944 例零失败**（实测；+1 即本批判据）。

**2026-11-08（B247：FieldPosition 把 attribute 的拒答吞了，已修）**：

- 静态 helper 剩余调用点归类的最后一处公开注入点：`FieldPosition::Equals`
  的 `Object::Equals(mAttribute, ...)` 与 `ToString` 的
  `Object::ToString(mAttribute)`——attribute 是公开构造参数，拒答
  attribute 落进来 equals 答「不同」+NOERROR、toString 交垃圾文本答
  成功；java 的 `attribute.equals/toString` 抛则抛。同文件 `MatchesField`
  两处查后不改（Boolean 返回、内部 helper 无 ECode 通道，记档）。
- 修法：`Equals` 改 `FAIL_RETURN(como::util::ElementEquals(...))`
  （同指针短路语义与 java 一致）；`ToString` 照 B193/B246 形状。
- **判据**：testFieldPosition 12→13（`RefusingAttribute247` 桩：
  SyncObject+空标记接口 IFormatField，**双实例**过 B227 短路；改前
  两处 ec=0 实测红、toString 交 `mAttribute=(null)` 垃圾文本）。修后
  全绿，aubsan testFieldPosition 13/13 零报告。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3945 例零失败**（实测；+1 即本批判据）。

**2026-11-08（B248：Formatter 的 %s 吞参数 ToString 的拒答，已修）**：

- B235 的 `%h` 同族：`PrintString` 的 `Print(Object::ToString(arg))`
  把拒答吞成垃圾文本继续打——java 的 `%s` 是 `String.valueOf(arg)`，
  `arg.toString()` 抛则从 `format` 向外抛。修法照 B193/B246 形状。
- 同函数 `PrintBoolean` 查后不改：java 的 `%b` 根本不调
  `arg.toString()`（只取真值），不存在要传播的拒答；`Print(String)`
  的组装按字节走、NUL 安全（B83 之后）。
- **判据**：testFormatter 20→22（`RefusingText248` 桩——`%s` 传播 CME，
  改前 ec=0 实测红；`%b` 钉「不问文本」契约：同一拒答参数答 "true"）。
  修后全绿，aubsan testFormatter 22/22 零报告。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3947 例零失败**（实测；+2 即本批两例判据）。

**2026-11-08（B241 后续：重建 cdlc 的全仓崩溃扫描，零崩溃）**：用 B241
重建的 cdlc（含 deleted 分支与 return 挪位的改动）重跑 38777791 那年的
崩溃扫描——397 个 .cdl × component 模式（走 B241 改的 EmitCoclassCpp
路径）+ libcore/Module 两个主构件 × service/client/draftcode 三模式，
共 403 次调用，**零信号崩溃**（255 是解析失败的正常返回，按 38777791
的过滤法 `rc>128 && rc!=255` 计）。

**2026-11-08（全面质量审计：并发 soak 基线 + Observable/Timer/生成器走查记档）**：

- **并发 soak 基线（审计第六/七节证据）**：当前 HEAD 的
  comoConcurrentSoak 在 release 树跑 5 种子（20261099/20261018/424242/
  555001/90210）×300s——**全部 rc=0、`lost from maps 0`**、零崩溃。
- **Observable**：与 java 逐条对上（逆序通知、快照、clearChanged 时点、
  Update 异常传播、AddObserver(null) NPE），未改。
- **Timer**：整体无测试目录（覆盖缺口记档）；与 java 的一处语义分歧
  判不修——`TimerTask::Run()` 是 void，java 的「任务异常杀死
  TimerThread、后续 schedule 抛 ISE」在 C++ 模型里无通道可表达；
  其余（delay/period 边界、fixed-rate 与 fixed-delay 的下次时刻、
  Cancel 后不跑、Purge）与 java 对齐。
- **Arrays::GetHashCode(Object[])** 的 `Object::GetHashCode` 吞码——
  Integer 返回无通道，归并进 B234 已记的模型限制清单。

**2026-11-09（B256：已关闭的 Scanner 不拒——五问补 ISE，HasNext 族无通道记档）**：

- Scanner（285 行、无任何测试）走查：java 的 `ensureOpen()` 对每一问
  在关闭后抛 IllegalStateException；COMO 的 Next 族五问照常走读、答
  NoSuchElement/静默。修法：五问（有 ECode 通道）补
  `mClosed → como::core::E_ILLEGAL_STATE_EXCEPTION`；`HasNext*` 族答
  Boolean 无通道、java 的 ISE 无法表达——偏离如实记档（HasNext 答
  false），不藏。
- **testScanner（新目录，5 例全绿）**：token 往返、数字问取数字留错
  牌、nextLine 含走法挽留的 token 与前导空格（**JDK 探针 nextLine=
  [ bb]**——著名坑，第一版期望 "bb" 是期望错非实现错）、\r\n 行尾、
  closed 五问 ISE + HasNext false。测试源用本地 IReader 桩（纯 ASCII
  逐字节），避开 client 模式的 cdlc 生成物依赖。
- 回归：release 全套 **247 二进制 / 246 passed / 0 failed / 8 skipped /
  3970 例零失败**（实测；+5 即 testScanner）；aubsan testScanner 5/5
  零报告。

**2026-11-09（环境记档：压测脚本的重配置会把 ZeroMQ 从 comort 剥掉——既有坑的压测路径变体）**：

- `runStressTest.sh` 的构建步骤以 `COMO_WITH_STRESS_TEST=enable` 重配置
  cmake 但**不带** `RPC_OVER_ZeroMQ_SUPPORT_Enable`——comort.so 丢全部
  Czmq 符号（nm 实测 0 个）、servicemanager 只走 dbus 派发、9088 无应
  答，压测报 "[ERROR] servicemanager is not answering"。这是
  38169969 那条坑（裸 cmake 剥 ZeroMQ）经压测脚本路径的又一次命中。
- **恢复与验证**：带两开关重配置重编 comort（Czmq 符号回到 20 个），
  套件 `-f rpc` 段 6 二进制 48 例零失败——ZMQ 面恢复。
- **根治**：脚本守卫原先靠 `make help` 找子目录目标（实测 grep=0、
  永不命中）——改读 `comort.dir/build.make` 里的 ZeroMQ 痕迹；修复后
  在**无开关环境**下重跑 30 分钟压测一次通过：Result PASS、客户端/
  service/servicemanager 的 RSS 平坦（34→37MB）、threads 6→6、
  fds/sockets 回到原值、零崩溃零错误。压测路径的 ZMQ 保持自此闭合。
- **纪律固化**：任何会触发 cmake 重配置的操作（压测脚本、手工 cmake .）
  之前，先确认两个开关都在环境里；事后用
  `nm -D comort.so | grep -c Czmq` 核验。

**2026-11-08（testTimer：Timer 的首个测试目录，9 例全绿）**：

- Timer 此前整体无测试。新建 test/libcore/como/util/timer（纯 C++
  测试，无 cdlc 生成物；SyncObject 的生成头经
  ${CMAKE_BINARY_DIR}/system/entrypoint 解决）——9 例：one-shot 跑一次
  不再跑、repeating 两次以上、提前 Cancel 不跑且第二次 Cancel 答
  false、Cancel 后 schedule 答 ISE、一任务不入两 Timer、delay/period
  边界（负 delay/零 period/负 period/空任务四处 IAE+NPE）、Purge 取走
  已取消的且第二次为 0、ScheduledExecutionTime 约等于 now+delay、跑完
  后 Cancel 与再入新任务。
- **差分教训**：第一版断言「跑完后 cancel() 答 true」——java 文档明写
  one-shot 已运行后 cancel() 答 **false**（"scheduled for one-time
  execution and has not yet run" 不再成立），是期望错不是实现错。
- 回归：release 全套 **246 二进制 / 245 passed / 0 failed / 8 skipped /
  3965 例零失败**（实测；+9 即 testTimer）；aubsan testTimer 9/9 零
  报告。

**2026-11-08（审计走查：ByteBufferAs*Buffer 的缩放与 COMO Char 宽度一致，虚惊确认）**：

- 走查 ByteBufferAsCharBuffer 的 Slice：`(pos << 2)` 疑似 4 字节缩放错——
  核实 COMO 的 Char 是 char32_t（comotypes.h:46，4 字节），缩放正确；
  java 的 `(position() << 1)` 对应其 2 字节 char，属平台已知宽度差异，
  非缺陷。该族（Char/Short/Int/Float/Long/Double 六视图）沿用 Android
  直译，测面由 probes/io/directbytebuffer 覆盖。

**2026-11-08（审计走查：ThreadPoolExecutor 的 HandIn/SetCorePoolSize/SetMaximumPoolSize，一处防御性修正）**：

- Execute/HandIn 的入队次序、SetCorePoolSize 的 Android-changed 语义
  （不拒超过 max、预启动 min(delta, waiting) 且按 core 计数、缩核打断
  闲置）与 SetMaximumPoolSize——逐一与 OpenJDK 17 实测注记对上（实现
  内已带实测注记），无需改。
- 一处防御性修正：SetCorePoolSize 的
  `ICollection::Probe(mWorkQueue)->GetSize(waiting);` 不查 Probe 空且
  丢回答（内部自持队列当前不可拒，无判据、披露记档；B242 的
  TakeOutWhatWasStopped 同形状，但此处有 ECode 通道）。
- 回归：testExecutor 51/51（rls/aubsan）；release 全套 246/245/0/
  3965 零失败。

**2026-11-08（B255：Matcher 的组号越界无守卫 + Reset(null) 答错异常族，已修）**：

- regex 模块第二轮走查：同文件的 `Group(group)` 早已带组号守卫
  （java IOOBE），`Start(group)/End(group)` 却直接读
  `mMatchOffsets[group*2]`——越界组号读越界内存、把垃圾偏移当组位置
  交出去（release 下无 CHECK）。「自己人同一文件里已修、这两处没跟上」。
  `Reset(null)` 答 IAE 且打调用方错误的日志；java 答 NPE。
- 修法：`Start/End` 补与 `Group` 相同的守卫；两处 `Reset` 的 null 改
  NPE、撤日志；`GetLength` 回答接上。
- **判据**：testRegex 56→58（组号三处 IOOBE 且不交位置、组 0 照常、
  负数同拒；Reset(null) 答 NPE）。改前对照：Start/End 四问 ec=0 实测
  红。既有 `ResetRejectsANullInput` 的断言由 IAE 改 NPE（**改既有断言
  披露**：锁的是偏离 java 的旧行为）。修后 58/58 全绿，aubsan 零报告。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3956 例零失败**（实测；+2 即本批两例判据）。

**2026-11-08（B254：replaceAll/indexOfSubList 的元素级相等吞拒答，两处已修）**：

- Collections 剩余 utility 走查：Fill/Copy/Rotate/Shuffle/Frequency/
  Disjoint/AddAll/Sort 族已全部 FAIL_RETURN、干净；`ReplaceAll` 的
  `Object::Equals(oldValue, ...)` 与 `StandsAt`（indexOfSubList/
  lastIndexOfSubList 共用）两处把元素拒答吞成「没替换」/「不在」——
  java 的 `oldVal.equals(element)`/`AbstractList.equals` 抛则向外抛。
  两处改 `ElementEquals`（null 语义/同指短路/传播一致）。
- **判据**：testCollections 104→105（`RefusingEqualsElement254` 元素
  桩，双实例过 B227——replaceAll 断言 CME 且 changed=false、
  indexOfSubList 断言 CME 且不交位置；改前两处 ec=0 实测红）。修后
  全绿，aubsan 105/105 零报告。
- **环境记档**：本轮全套中 testBugHuntRPC 三例红（dbus 独有名
  "was not provided by any .service files"），清残留单跑 11/11 全绿
  ——负载下 dbus 连接被总线回收的环境性失败，与本批改动无涉（改动
  为纯文本工具、不碰 RPC），与既有基线的环境性形状一致。
- 回归：release 全套见下（实测回填）。

**2026-11-08（B253：Collections::Reverse 走查分支的拒答被吞后写垃圾，已修）**：

- 审计第三模块（Collections.cpp 4425 行全库最大）的丢回答扫描：
  `Reverse` 迭代分支的 `rev->Previous/fwd->Next/fwd->Set/rev->Set` 全不
  接回答——size≥REVERSE_THRESHOLD(18) 且非 IRandomAccess 的表走迭代
  分支，拒答走法落进来 `Set(垃圾)` 把表真实写坏（改前对照 walksets=18
  实测红）；java 是 previous()/next() 抛则向外抛、任何 set 不发生。
  `GetSize` 的丢回答一并修。
- **审计过程教训（假阳性一轮）**：第一版判据用 3 元素表——
  `REVERSE_THRESHOLD=18` 以下 java/COMO 都走 Swap 分支（java 的
  `list instanceof RandomAccess` 短路同样不看迭代器），行为一致、假
  红；诊断打印逐步钉到「走 Swap 而非迭代分支」，判据改成 19 元素才
  真正踩进迭代分支。
- **判据**：testCollections 103→104（全委托桩 + 只计数不拒的走法，
  断言 19 元素表 Reverse 后内容原样且 walksets==0）。修后全绿，
  aubsan 104/104 零报告。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3953 例零失败**（实测；+1 即本批判据）。

**2026-11-08（B252：replaceAll/replaceFirst 不拒 null 替换文本，已修）**：

- regex 模块走查（Pattern 474 行全读、Matcher 的
  appendReplacement/appendTail 白盒走查）：`ReplaceAll/ReplaceFirst` 的
  `replacement.IsNull()` 无检查——null 被当空文本、答成功且**把匹配从
  结果里删掉**（改前对照 `replaced` 实测变 `""`）；java 答 NPE。
- `AppendEvaluated` 的替换形状与 JDK 17 探针逐一对上：`$x` 非数字、
  `$` 结尾、`\\` 结尾、`${x` 未闭合四处 IAE；`\\q` 转义、`$12` 组-数字
  边界（组不够时取第一组余下留作文本）、`${name}` 命名组、`$0`——
  无需改。`Pattern::Split` 的 `Find/Start/End` 丢回答查为良性
  （Find 恒 NOERROR；Start/End 走 EnsureMatch 且 Find 已真）。
- **判据**：testRegex 54→56（null 拒收 + 八行替换形状 JDK 差分）。
  改前对照实测红（ec=0 且结果被写空）。aubsan testRegex 56/56 零报告。
- 回归：release 全套见下（实测回填）。

**2026-11-08（B251：AbstractStringBuilder 的序列拒答被丢，且当场抓到数据损坏，四处已修）**：

- 新任务（全面质量审计）第一批：Objects 模块 251 行实现仅 2 例测试，
  与 JDK 17 差分后**语义全部对齐、未发现缺陷**（补 int 边界差分行
  checkFromIndexSize(0,MAX,MAX) 通过 / (MAX,1,MAX) 拒绝，testObjects
  2→3）；转 StringBuilder 模块即抓到真缺陷：`Append(ICharSequence*)`
  的 `s->GetLength(len);` 不接回答，垃圾长度走进 `Append(s, 0, len)`
  **把 builder 内容真实写坏**（改前对照实测 `"kept"` 变 `"nnullkept"`）；
  同函数族 `Append(IStringBuffer*)` 的 `ToString`、`Insert` 两处同病，
  而同文件带范围的 Append 早已 `FAIL_RETURN`——「自己人同一文件里已
  修、这几处没跟上」。java 的 `sb.append(cs)` 是 `cs.length()` 抛则
  向外抛。
- 修法：四处 `FAIL_RETURN`。
- **判据**：testStringBuilder 33→34（`RefusingSequence251` 桩：
  SyncObject+ICharSequence，断言三处传播 CME 且 builder 内容原样）。
  改前三处红且内容损坏实测。StringJoiner 走查与 java 逐条对上（null
  元素经 AppendNull 答 "null" 一致），未改。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3950 例零失败**（实测；+2 即 B251 判据与 objects 边界例）。

（B252 一批：**245 / 244 / 0 / 8 skipped / 3952 例零失败**，实测；+2 即
  B252 两例判据。B253 一批 3953（+1）；B254 一批 3954（+1），均为实测——
  B254 那轮套件另有 testBugHuntRPC 三例 dbus 环境性红、清残留单跑
  11/11 全绿。）

**2026-11-09（B257：Exchanger 的 deadline 分支不查已被会面，已修；TSan soak 首跑的定性记档）**：

- **B257（真缺陷，自己人不一致第三处）**：`Exchanger::Meet` 的 deadline
  分支在 `wait_until` 返回超时、拿回锁后**不查 `mine.taken`** 直接答
  超时——若对方恰在等锁间隙完成了会面（写 `taken`/`leftForThem`、
  清 `mWaiting`、答成功），就出现「半场会面」：giver 拿着 taker 的
  东西答成功、taker 却答超时把对方丢下。同族的
  `SynchronousQueue::Meet`（B191）与 `LinkedTransferQueue::TakeOut`
  早已在超时分支先查 `mine.mMet`——Exchanger 漏了。修法：deadline
  分支先查 `mine.taken`，已被会面则 break 去答值（与 B191 同一写法）。
  中断分支经循环条件先行复查 taken，无需改。
- **判据**：testExchanger 10→11（`ADeadlineThatLostTheRaceWithAMeeting`
  WasStillAMeeting`：100 轮对账，taker 满额超时、giver 在 deadline
  附近到来——**双向线性化合同**：giver 答成功 ⇒ taker 答值且对得上
  号；taker 答超时 ⇒ giver 也答超时）。**改前对照有效**：回退重编
  3 跑 1 红（B191 的判据当时抓不住、这个能），修复态 5 跑全绿。
- **判据自身的 B258 教训再现**：Taker 桩存裸 `ITimeUnit*`，主线程的
  临时 AutoPtr 已释放——**aubsan 当场 heap-use-after-free**（Taker
  线程读已析构对象）；判据线程所持引用必须自己保活（AutoPtr 成员），
  修后 aubsan 11/11 零报告。
- **TSan soak 首跑（rc=66，如实记档不下结论）**：300s 一轮的逻辑
  判据全零（met 5808 lost 0、queued/totals lost 0），但 TSan 报告
  1581 条 data race——主体是既有族：BlockingQueue 的
  `timed_mutex`+`condition_variable_any` 的 double-lock（libstdc++
  cv_any 互作，随后的 deque 竞争疑为其连锁）、RefBase 析构期
  dtor/delete/vptr 族、thread-birth singleton 族；**另有 Exchanger
  出现 108 次（`brought` 的 AutoPtr 读写对）未定性**——Exchanger 用
  的是 plain mutex + condition_variable，理论上 mutex 弧应成立，待
  下一批专项定性（真竞争还是 TSan 纪元破坏的连锁）。
- 回归：release 全套 **247 二进制 / 246 passed / 0 failed / 8 skipped /
  3971 例零失败**（实测；+1 即本批判据）。

**2026-11-10（五类私有成员 GetHashCode 的「待注入路径」闭账：被哈希的类型不可拒，查后不改）**：

- B234/B247 收口时挂起的「五类私有成员 GetHashCode 缺注入路径」逐一定性：
  (1) AttributedCharacterIteratorAttribute 哈希的是 **String 盒**
  （CString::GetHashCode 纯内容哈希、不可拒）；(2) DateFormat 哈希
  NumberFormat（其 GetHashCode 是纯算术）；(3) Calendar 哈希 mZone
  （TimeZone 无覆盖 → 基类身份哈希，`Object::GetHashCode` 恒
  NOERROR）；(4) CalendarDate 用 `(IsNormalized(norm), norm)` 逗号
  写法——但 `IsNormalized` 只回成员、恒 NOERROR，垃圾不可达；
  (5) DecimalFormatSymbols 纯 Char 算术、无调用。
- **结论：被哈希的类型全部不可拒，吞码在每一处都不可达——查后不改，
  五项全部闭账。** 「待注入路径」清单自此清零。

**2026-11-09（走查记档：net 与 security 包侦察收官）**：

- **security 包**：Permission 族已修（B261）；`AccessController::
  DoPrivileged` 是直跑 action——java 的特权标记服务于访问检查栈回
  溯，COMO 无访问检查机件，直跑即忠实模型行为（记档）；SecureRandom
  有 12 例既有测试（native 加密后端）。
- **net 包**：CURI 21 例已含多组 JDK 差分（forms/normalize/resolve/
  relativize/compareTo/hash）；`InetSocketAddress` 走查净（Equals 的
  null 双地址处理仔细）；**模型缺口记档**：java 的
  `InetSocketAddress(String hostname, port)` 与 unresolved 变体在
  COMO 的 CDL 面上不存在（只有 InetAddress+port 一种构造）——若需要
  hostname 直构与「未解析」语义，是 CDL 层的接口扩展而非迁移缺陷。
- InetAddress（9 例）涉 DNS 解析，差分依赖环境，未做。

**2026-11-09（B261：security 的 Permission 族是占位实现全家，四层已修）**：

- security 包侦察：Permission 族（217 行）无任何测试目录，走查即命中
  任务书 2.10 的正中形状——(1) coclass 构造器**显式丢参**（
  `BasicPermission::Constructor(String(""), String(""))`），每个
  property permission 无名；(2) `Implies` 恒 true；(3) `IsReadOnly`
  恒 true、`SetReadOnly` 不置位；(4) `Permissions` 不存东西。族内
  无运行时调用方（潜伏占位），但全是公开 API。
- **四层全修**：coclass 构造透传、真只读标志（默认 false）、真存储
  +OR implies+快照枚举（只读拒 Add 答 UOE——java SecurityException
  族的同族码）、`BasicPermission::Implies` 通配。
- **判据**：testPermissions（新目录，client 模式生成——与 cca/
  properties 同一安排；4 例）：只读默认值与置位、集合存储/OR/
  枚举、只读拒 Add、**11 行通配差分表**（JDK 探针逐行，含跨类
  kindcheck 与 `*` 盖无点名字）。改前对照：全红，构造丢参与恒 true
  的实证链由 DIAG 逐层钉死（CreateObject 入参完好 → coclass 构造
  丢参）。
- **JDK 探针纠正一处分支序**：`*` implies 无点名字（"anything"/"."）
  = true——`*` 分支必在 lastIndexOf 之前；第一版按错序写、探针纠正。
- 回归：release 全套 **248 二进制 / 247 passed / 0 failed / 8 skipped /
  3977 例零失败**（实测；+4 即 testPermissions 的四例）。

**2026-11-09（B260：TimeUnit::Sleep 的毫秒以下余数经饱和转换算出垃圾，已修）**：

- 用户点名走查的 TimeUnit 深测项：`Sleep` 的
  `nanos = Scale(timeout, unit, NANOS) − Scale(millis, MILLIS, NANOS)`
  对 ≥ MILLISECONDS 的单位在大值下饱和成 MAX_LONG——减出的「余数」
  截 Integer 交给 `Thread::Sleep`，越界答 IAE、界内静默多睡；java 的
  `excessNanos` 对 ≥ MILLISECONDS **恒为 0**（Android8 源码逐行引用），
  MICROSECONDS 是普通回绕算术，NANOSECONDS 是精确余数。修法照 java
  逐单位：≥ms 恒 0、NANO 精确、MICRO 无符号回绕照抄。
- **判据**：testTimeUnit 11→12（毫秒边界两侧的余数机制锁，NANO/
  MICRO 两单位实测睡眠时长落窗 + ≥ms 单位零余数）。**端到端不可测
  的如实记档**：饱和带的 millis 是十万年级天数，测试必挂；修复的
  证明是 Android8 源码引用。
- **附带发现（既有用例卫生）**：`AnInterruptEndsSleepingAndJoining
  AndWaiting` 打断主线程后不清标志——其后首个主线程睡眠者吃到 IE；
  新判据开头 `Thread::Interrupted()` 清掉（java jsr166 惯例），既有
  用例的卫生问题记档不改（它自己路径内是自洽的）。
- 回归：release 全套 **247 二进制 / 246 passed / 0 failed / 8 skipped /
  3973 例零失败**（实测；+1 即本批判据）。

**2026-11-09（走查记档：ArrayBlockingQueue 的 RemainingCapacity/Offer(timed) 与 TimeUnit::Convert 溢出，全净）**：

- **ArrayBlockingQueue**（共享 BlockingQueue 基实现）：
  `RemainingCapacity` 是锁内的 `mCapacity - size`（java 的
  `capacity - count` ✓）；timed `Offer` 的 null 双查、`ToNanos`、
  非正时间「问一次不等待」✓——与 java 逐条一致，未改。
- **TimeUnit::Convert/Scale**：溢出**饱和**（MAX_LONG/MIN_LONG 截断）
  ——与 Android8 的 TimeUnit.java 逐行同构（源码 195–203 行的
  `if (d > +over) return Long.MAX_VALUE` 同法，桌面 JDK17 同语义）；
  既有表驱动测试已盖到边界（`ACountThatWouldNotFitStopsAtTheEndsOf
  ALong` + 1578–1598 行的 MAX/MIN 行，含 MIN 饱和的不对称行），未改。
- 至此本批三项候选（用户点名）全部核净。

**2026-11-09（走查记档：SynchronousQueue 剩余面与 LinkedTransferQueue 全净）**：

- SynchronousQueue 剩余方法面（DrainTo×2/Peek/GetSize/
  RemainingCapacity/GetIterator/Remove/Offer/Poll untimed）：java 的
  「永不持有」语义逐条一致（DrainTo 的 null→NPE、自倒→IAE、数恒 0），
  未改。
- LinkedTransferQueue 全方法面走查：`HandOver` 对 null e 统一拒
  NPE——untimed `TryTransfer` 缺 null 查为良性自不一致（行为无差，
  记档不改）；timed `Offer` 对 null unit 答 NPE 是「本库
  IBlockingQueue 契约」的有意差异（实现内注释在案，java 不理会）；
  `TakeOut` 超时分支的 `mine.mMet` 检查即 B191 修复本身 ✓。
- 审计报告 05（并发）更新第十六～十九批的证据轮次（B59 闭合、
  B257/B259、TSan 三腿与伪影三分类）。

**2026-11-09（B259：DelayQueue 的 deadline 不是队列内容的最后裁决，已修）**：

- B191/B257 的同族第三处：`DelayQueue::TakeOut` 在 `WaitASlice` 返回
  true（deadline 到）后直接答「没取到」，不回环复查堆顶。java 的
  `poll(timeout)` 循环序是 `peek → getDelay → nanos`——**可用性先于
  deadline 终答**：恰在 deadline 同刻到期的项，java 交出、COMO 留在
  队里。修法：改 `continue`——循环顶复查堆（到期即取）、559 行的
  deadline 检查兜底，终止性保住。
- **判据**：testDelayQueue 19→20（60 轮对账的不变式锁：taker 满额
  超时 ⇒ 队列不留已到期项）。**改前对照如实记档：60 轮未命中窗口**
  ——碰撞在 μs 级（Put 与 Start 的先后把 dueAt 推到一侧恒定），判据
  为不变式锁；修复的证明是**循环序与 java（ojluni 的 peek→delay→
  nanos）对齐**。
- 同批顺走查 `PriorityBlockingQueue::TakeOut`：超时路径安全——loop
  条件 `mHeap.empty()` 即「重查」，取到的门在 deadline 终答之前，
  与 java 一致，无需改。
- 回归：release 全套 **247 二进制 / 246 passed / 0 failed / 8 skipped /
  3972 例零失败**（实测；+1 即本批判据）。

**2026-11-09（TSan 伪影的根因闭环：setarch -R 的必要性与代价，实验定案）**：

- **因果链完整**：(1) 本内核上 TSan 不开
  `setarch $(uname -m) -R` 就无法启动
  （`FATAL: unexpected memory mapping`——cvany_repro/exch_repro 与
  COMO 树同病）；(2) 开了 -R（关 ASLR）后 TSan 能跑，但**纯 std
  最小复现**（COMO 零涉入）即出现 double lock 与同锁 race：
  `cvany_repro`（timed_mutex + cv_any）与 `exch_repro`（plain mutex +
  plain cv、镜像 Exchanger::Meet 的栈 Meeting 形状 + B257 修复版超时
  分支）都复现——**报告形状与 COMO soak 的逐字同形**。
- **定案升级**：Exchanger 的 433 处与 BlockingQueue 的 696 条
  double-lock 从「高概率伪影」升级为**实验定案的伪影**——同形状在
  纯 std 代码上零 COMO 涉入重现；COMO TSan 树的全部 mutex-arc 类
  报告都带着 `setarch -R` 引发的互作紊乱底噪。
- **判读纪律固化**：COMO TSan 树的红报告先过三道伪影筛（析构期
  家族 / 栈槽别名+栈着色 / setarch 互作紊乱），过筛后的真竞争才进
  known-issues；本轮三分类过筛后**真竞争零条**。

**2026-11-09（BlockingQueue 的 double-lock 定案：纯 libstdc++ 最小复现，工具伪影归档）**：

- TSan soak 报告族里 696 条 double lock 全部落在
  `BlockingQueue::WaitASlice → condition_variable_any::wait_until`
  的**内部 _M_mutex**（`timed_mutex` + `cv_any` 组合）。判定实验：
  **纯 libstdc++ 最小复现**（`cvany_repro.cpp`：一个 timed_mutex + 一个
  cv_any + 两线程 timed wait/notify，COMO 零涉入）在 TSan 下复现
  **同形报告**——`notify_all()` 内部锁 `_M_mutex` 被记 double lock、
  Location 同为 cv_any 内部 56B `_Sp_counted_ptr_inplace<mutex>` 块
  （/home/xilong/hd8t/tmp/cvany_repro.cpp）。
- 结论：**libstdc++ 的 condition_variable_any 与 TSan 拦截器的已知
  互作伪影**（GCC 已知问题家族），非 COMO 的递归锁。BlockingQueue
  的 double-lock 归档；随之连锁的 deque 竞争报告（同一把锁的纪元
  被污染后全线误报）同批归档。
- 至此 TSan soak 报告族的三大类全部定性：析构期建模伪影（RefBase
  relaxed 原子 + delete）、栈槽别名伪影（Exchanger 433 处）、
  cv_any 库互作伪影（BlockingQueue 696 条）——**真竞争零条**。

**2026-11-09（TSan soak 定性：死锁检测器锁栈溢出致 24s 早死，关后跑满 300s 逻辑全零）**：

- 首跑 24 秒即死：`FATAL: ThreadSanitizer CHECK failed
  sanitizer_deadlock_detector.h:67 "n_all_locks_ < 64"`——**TSan 死锁
  检测器的锁栈容量（64 层）被组件创建路径的锁深打满**，工具自身限制
  把进程带死，非被测代码死锁。`TSAN_OPTIONS=detect_deadlocks=0`（保留
  data race 检测）后跑满 300s：rounds 110、queued/totals/met 全
  lost 0、**`lost from maps 0`、零 heap-use-after-free/double-free/
  FATAL**。
- 8589 条 warning 的分类（sed 归类）：564 条 vptr ctor/dtor 竞争 +
  comoref.cpp:1288/920/586（RefBase 析构族）+ tsan_new_delete——
  **析构期家族**：对象最后一个引用释放引发的 delete 与其它线程的
  relaxed 原子读（fetch_sub 非零即不触碰对象）在 TSan 模型下无
  happens-before 弧、被记为竞争——TSan-vs-RefBase 的已知建模伪影
  形状（B 在 fetch_sub 返回非零后不再触碰对象，实际安全）。
- **Exchanger 的 433 处（brought 读写对）定性为高概率伪影**：报告的
  "Location is stack of thread T25"——soak 的 meetings 段单实例
  exchanger 供 pairs 线程反复交换，同一线程的连续迭代把 `Meeting`
  落在同一栈槽、chrono 局部与 AutoPtr 栈别名让 TSan 把上一迭代的写
  记成前序访问；轮内全部访问受同一 mutex 保护、未发现真竞争路径。**进一步的证据**：
  报告里「前序写」的属性行是 chrono::duration 构造——GCC 的栈着色让
  `brought`（73 行）与 `deadline`（92 行）在同一帧里共享栈槽，TSan 的
  影子单元被更晚的 chrono 写覆盖后属性行错位；且两侧同处一锁
  （读侧标注 mutexes: write M3822）而写侧未标注，是影子纪元与锁弧
  错配的形状，不是两个未保护访问的形状。如需最终闭环：给 soak 的
  meetings 段做逐迭代 join 的对照实验。
- **纪律记档**：TSan 树跑长压须带 `detect_deadlocks=0`；TSan 报告的
  「析构期家族」与「栈槽别名」两类伪影在判读时先于真竞争考虑。

**2026-11-09（B59 账面遗留闭合：aubsan 树的 soak 长跑零报告）**：

- B59 的晚更正里挂着「aubsan soak 长跑无有效结果」的账面遗留；本轮
  补上：aubsan 树重编 comoConcurrentSoak 后跑 2 种子（20261018/555001）
  ×300s——**全部 rc=0、零 AddressSanitizer 报告、`lost from maps 0`**。
  修复前同一工具在 aubsan 下约十分钟（35 秒最短）即现
  heap-use-after-free；现 600 秒双种子零报告，ASan 证据与 release 树
  的 5×300s 基线（本系列审计记档）互补成对。
- 同批顺带走查 CopyOnWriteArrayList：迭代器快照语义与 java 一致
  （COW 迭代器永不 CME、Remove 答 UOE；ListIterator 的 set/add 是
  COMO IIterator 接口面的模型缺口，非缺陷记档）。

**2026-11-08（B249：TreeBin::TieBreakOrder 与 java 的语义分歧定案，判不修）**：

- B234 收口时的遗留项闭账。java 在类名相同时用
  `System.identityHashCode` 定序，COMO 用 `Object::GetHashCode`（用户
  哈希）。三点定案：(1) 自洽性保住——同一对键的用户哈希是稳定值，
  `Find` 走同一 TieBreakOrder，查得到建过的节点；值相等键退化左链是
  形状怪癖不是正确性缺陷；(2) 运行时没有身份哈希原语，补它要动对象
  头；(3) 拒答不可达——`GetHashCode` 恒拒的键在 `Put` 就被拒（B234），
  进不了树，TieBreakOrder 里的吞码对一致拒答键不可达。
- 结论：不改。若将来运行时引入身份哈希原语，此处与 `Find` 一起换。

**2026-11-08（B250：print(Object)/println(Object) 吞参数 ToString 的拒答，四处已修）**：

- 吞码族最后一处公开注入点：`PrintWriter::Print/Println(IInterface*)` 与
  `PrintStream` 同形两处——`Write(Object::ToString(obj))`。java 的
  `print(Object)` 是 `String.valueOf(obj)`，**java 只把 write 的
  IOException 吃进 trouble，`obj.toString()` 抛的 RuntimeException 会
  穿出 print**——COMO 把它吞成垃圾文本。同库
  `CStringBuilder::Append`（B193）与 `CString::ValueOf`（B246）已修，
  「自己人已修、这处没跟上」。
- 修法：四处照 B193/B246 形状；顺带补上 PrintWriter 的 null → "null"
  （java 有）；`Println` 的取文本挪到锁外（java 在进入 print 的同步前
  取文本）；`Print`/`Println` 的写入回答仍按 java 语义落 trouble。
- **判据**：testPrintWriter 20→21（`RefusingText250` 桩：Print/Println
  断言 CME 且**一个字都没写出去**、null 答 "null"；改前两处实测红）。
  PrintStream 同修同形状、共用判据逻辑未单写（全套覆盖其 22 例）。
  修后全绿，aubsan 两二进制零报告。
- 回归：release 全套 **245 二进制 / 244 passed / 0 failed / 8 skipped /
  3948 例零失败**（实测；+1 即本批判据）。

**2026-11-07（RPC 对象生命周期首次在 ASan 下量过：零报告）**：B238 量具
此前只在 release 树量过 mallinfo 增长；本轮把同一会话（servicemanager →
testRPCZmqSrv → testRPCZmqCliObjectLeak）在 aubsan 树带
`LD_PRELOAD=libasan.so` 跑了一遍——普通调用/parcelable/远端对象/服务
代理各 2 万次（代理 2 千），**客户端与服务端日志均零 AddressSanitizer
报告**、四类对象堆增长全 0 字节、5/5 PASSED。即 RPC 对象交接的
AddRef/Release 配平在 ASan 观察下也干净，补上了「只有堆增长、没有
UAF 观察」这一半。跑完按基线流程清理（aubsan 树去开关重配 + 重编
comort + 删 ZMQ 二进制）。

**2026-11-10（B262：SequenceInputStream 的「读完第二个不关」「关闭后应答 -1/0」「空程不跳下一个」三处已修）**：

- 走查对象：`libcore/src/como/io/SequenceInputStream.cpp`（180 行，库内无使用者，纯公开 API 面；
  既有 `testSequenceInputStream` 5 例）。**真值 = 桌面 JDK17 的 `java.io.SequenceInputStream`**，
  探针 `/home/xilong/hd8t/tmp/jprobe/SIS1.java` 用三个自写流：记关闭的 `Traced`（包一层
  `ByteArrayInputStream` 并覆写 `close()`）、`read(byte[],off,len)` 恒答 0 的 `ZeroStream`、
  以及只观测「谁被关了、什么时候被关」的组合。逐条实测：`close()` 之后 `read()=-1`、
  `read(buf,0,2)=-1`、`available()=0`；`close()` 把**两个流都关**（不管读到哪儿）；
  第一个流跑尽时被关、第二个**在读到 -1 的那一刻**被关；组成流答空程时 java 跳到下一个流
  （`n=0` → `nextStream()` → 第二个流的 `hi` 交出来，且第一个已被关闭）。
- 三处偏离（改前 8 例里 4 红）：(1) 第二个流跑尽后**永不关闭**（只有显式 `Close()` 才关）——
  读到结尾不 close 的调用方把第二个流（可能是文件）一直开着，是句柄泄漏；(2) 类自带 `mClosed`，
  关闭后 `Read`/`Available` 答 `E_IO_EXCEPTION`，java 答 -1/0；(3) `Read(byte[],off,len)` 拿到
  组成流的 0 就原样交回，java 是 `do { n = in.read(...); if (n > 0) return n; nextStream(); }
  while (in != null)`。另有一处同族的「丢回答」：`Close()` 与流转场时的 `in->Close()` 回答全被丢。
- 修法：`OnToTheNext()` 改成「先关当前这个、再挪到下一个（第二个跑完就挪到空）」并把关闭的回答
  `FAIL_RETURN` 交回；`Read` 两个入口在「跑尽」与「答空程」两处都走它；`Close()` 照 java 的
  `do { nextStream(); } while (in != null)` 重写（一个关不掉就停在那里、把它交出去，后面的不碰）；
  **删掉 `mClosed`**——关掉后两个流都空，read/available 自然答 -1/0。
- 一处记档：这与 `IInputStream.cdl` 里「关闭后再读答 E_IO_EXCEPTION」的一般说法不同，
  这一处按 java 对齐（B262 行已写明）。既有断言 `WhatIsClosedIsClosedWhole` 原本锁的是
  `E_IO_EXCEPTION`，**已改写并披露**。
- 判据：`testSequenceInputStream` **5 → 8 例**（`TheSecondIsClosedWhenWhatItHoldsHasBeenRead`、
  `WhatIsClosedIsClosedWhole`（改写）、`AStreamThatAnswersAnEmptyRunIsMovedOnFrom`、
  `AStreamThatWillNotCloseStopsTheClosingAndIsStillRead`；三个自写流桩 `TracedStream`/
  `EmptyRunStream`/`RefusingCloseStream`）。**改前对照**：实现换回 HEAD 重编，8 例里 4 红、
  另 4 例（既有面）仍绿。
- 回归：release 全套 **248 二进制 / 247 passed / 0 failed / 8 skipped / 3980 例零失败**
  （实测；上一轮 3977，+3 即本批的 5→8）。


**2026-11-10（B263：BigInteger / BigDecimal 的 GetHashCode 都不是 java 的那个数，已修）**：

- 走查对象：`libcore/src/como/math/BigInteger.cpp` 的 `GetHashCode`、`BigDecimal.cpp` 的同名方法。
  这两处**从来没有判据**（`testBigInteger` 里那个叫 `HashCodeTest` 的用例一个哈希也没问过，
  它比的是两数相加之后的相等），也没有记档。
- 差分（真值 = 桌面 JDK17）：`/home/xilong/hd8t/tmp/jprobe/hashes.java` ↔ `/home/xilong/hd8t/tmp/hashes.cpp`，
  17 个整数 + 15 个小数。改前 32 行里 28 行不同：`4294967296` java 31 / 本库 1、
  `9223372036854775807` 2147483616 / 2147483614、`1.0` 311 / 5611、`1.00` 3102 / 56102、
  `-1.0` -309 / -5626、`0.000001` 37 / 567、`2.5` 776 / 14026。**单 limb 的整数恰好相同**
  （乘数从 0 起算，33 与 31 都乘不到），所以这个洞只在 ≥ 2^32 与小数上露出来。
- 根因：BigInteger 是 Harmony 的写法——乘数 **33**、且从**低 limb** 往高 limb 折；java 是乘数 **31**、
  从**高 limb**（`mag[0]`）往下。BigDecimal 是 Harmony 的 `33*unscaled + scale` 再 `17*… + scale`；
  java 是 `31 * unscaledValue().hashCode() + scale`。**契约两边都成立**（`equals ⇒ 同哈希`），
  差别只在那个数本身；但第二十二（CURI）、第二十三（CMessageFormat）两批已按 java 的值修过同类，
  这两处一直没人问。
- 修法：BigInteger 改成高 limb 先、乘数 31（算术走 `UInteger`，回绕是定义的）；BigDecimal 统一走
  `GetUnscaledValue()` 再 `31*inner + scale`，两条存储路径一视同仁，顺带消掉原来 `33 * mHashCode`
  那两处**有符号溢出（UB）**。
- 判据：`testBigInteger` **69 → 70**（`WhatJavaAnswersAsTheCountOfItself`，17 行真值，含 0/±1/2^31-1/
  2^31/2^32-1/**±2^32**/2^63-1/2^63/-2^63/18 位/30 位 ±）、`testBigDecimal` **52 → 53**（同一条用例 15 行真值，
  含 `1`/`1.0`/`1.00`、`1E+400`、30 位整数与 35 位小数）+ 反向对照（同值同哈希、`1` 与 `1.0` 不同哈希且
  `Equals` 答假）。**改前对照**：实现换回 HEAD 重编，两条用例各自 FAILED（BigInteger 6 行、BigDecimal 13 行）。
- 顺带（不修，记档）：`stripTrailingZeros` 对零保留标度是**已定案的有意偏离**（既有用例在案）；
  大数算术本身另有 6800 行差分（`BG1.java` ↔ `bg1.cpp`，200 组随机大数、25 个操作）**逐字相同**，无缺陷。
- 回归：release 全套 **248 二进制 / 247 passed / 0 failed / 8 skipped / 3982 例零失败**
  （上一轮 3980，+2 即本批两条用例）。


**2026-11-10（B264：BigInteger::IsProbablePrime 对负数一律答 false，已修）**：

- 接着 B263 往下问素性那一族（同一台 JDK 探针：`/home/xilong/hd8t/tmp/jprobe/PR1.java` ↔
  `/home/xilong/hd8t/tmp/pr1.cpp`，22 个值 × {certainty 0/1/10/100, nextProbablePrime,
  modInverse(7), max/min(0), intValueExact}）。改前 217 行里 20 行不同，其中 **16 行是同一个病灶**：
  `-2`、`-97` 这类**负数的绝对值是素数**的数，java 答 true（它的 `isProbablePrime` 先取 `abs()`），
  本库答 false——它把带符号的数直接交给 `BigInt::IsPrime`。
- 同一族的口径不一致也在这一处露出来：`NextProbablePrime` 是**明写**拒绝负数的（返 E_ARITHMETIC_EXCEPTION），
  而 `IsProbablePrime` 是「静默答 false」。
- 修法：`IsProbablePrime` 先 `Abs` 再问（一处）。
- **保留的一处差异**：`341`（11×31，基 2 的强伪素数）在 `certainty = 1` 时 **java 答 true**（它只做一轮
  Miller-Rabin），本库答 false。更严格，保留不改，写进用例注释与 B264 行。
- 判据：`testBigInteger` **70 → 71**（`WhatJavaAnswersAsThePrimeTest`：22 个值 × 四档 certainty 的
  java 真值，含 ±2、±97、341/561、2^31 与 2^63 附近的素数、2^127 附近的素数；外加 `-97` 与 `-99`
  的正反对照）。**改前对照**：把那一处换回 `GetBigInt()->IsPrime(certainty)` 重编，用例 FAILED，
  红的正是 `-2` 与 `-97` 的三行。
- 回归：release 全套 **248 二进制 / 247 passed / 0 failed / 8 skipped / 3983 例零失败**
  （上一轮 3982，+1 即本批用例）。


**2026-11-10（B265：Math::Round(Double) 把「半的前一个数」加成了整，已修）**：

- 走查对象：`libcore/inc/como/core/Math.h` 的 `Math::Round(Double)`（`CMath::Round` 只是转调它）。
  真值 = 桌面 JDK17：`/home/xilong/hd8t/tmp/jprobe/M1.java`（97 行，round 双/单精度、
  floorDiv/floorMod 整数与长整数、abs/max/min/copySign/nextAfter/nextUp/nextDown/ulp/
  IEEEremainder/ceil/floor/rint/signum/getExponent 的位级对照）。
- 缺陷：`(Long)floor(a + 0.5)`。`0.49999999999999994` 是比 0.5 小的最大 double，它加 0.5 在 double 里
  被舍入成 **1.0**，于是答 1；java 的实现在 JDK7 之后是**移位**（取指数、尾数右移、`(r+1)>>1`），
  专门避开这次舍入，答 **0** —— 它的 javadoc 说的「最接近的 long」也正是 0。
- 修法：照 java 的位移算法重写；NaN 与 ±2^63 的饱和仍由原来的守卫管（C++ 里把超范围的 double 转
  `Long` 是 UB，不能裸走 `(Long)a`）。`Round(Float)` 未动——十二条 float 真值本来就全对。
- 判据：`testMath` **24 → 29**（round 双 18 行 / 单 12 行；floorDiv 与 floorMod 整数、长整数各 8 对，
  含 `INT_MIN / -1` 与 `LONG_MIN / -1` 的回绕、0 余数；位级一族三十余条，含 ±0.0 与 NaN 的符号位、
  `ulp` 的 0/NaN/∞、`IEEEremainder` 的除零、`ceil/floor/rint` 的 -0.0 与半偶、`getExponent` 的 0/NaN/∞、
  `abs(INT_MIN)`/`abs(LONG_MIN)` 的回绕）。**改前对照**：未修时 `WhatJavaAnswersAsTheRoundOfADouble`
  FAILED，红的正是 `0x3fdfffffffffffff` 那一行（期望 0、实得 1）。
- **探针自己的坑**：真值里 NaN 的位要用 `doubleToRawLongBits`；`doubleToLongBits` 会把 NaN 规范化成
  0x7ff8…，而 `copySign(NaN,-1.0)` 与 `IEEEremainder(5.0,0.0)` 的原始位是 0xfff8…（我第一版这两行写错，
  看起来像实现错）。
- 回归：release 全套（带构建，因为改的是公共头）**248 二进制 / 247 passed / 0 failed / 8 skipped /
  3988 例零失败**（上一轮 3983，+5 即本批五条用例）。


**2026-11-10（B266：ToRadians / ToDegrees 按 StrictMath 的写法，末位与 Math 不同，已修）**：

- 走查对象：`libcore/inc/como/core/Math.h` 的两个内联换算。java 的 `Math.toRadians` 是
  `angdeg * (PI / 180.0)`、`Math.toDegrees` 是 `angrad * (180.0 / PI)`——**先把比率算出来再乘**；
  `StrictMath` 才是 `angdeg / 180.0 * PI`。本库没有 StrictMath，写的是 StrictMath 那一种。
- 差分：`/home/xilong/hd8t/tmp/jprobe/Rad.java` ↔ `/home/xilong/hd8t/tmp/rad.cpp`（同一 LCG 的 300 个
  随机 double，各问弧度与角度，按位比）。改前 **600 个答案里 132 个差 1 ulp**（例：`toDegrees(1.0)`
  java `0x404ca5dc1a63c1f8`、本库 `…f7`）。另核实：`Math` 的两种写法各跑一遍，**「乘比率」600/600 相同、
  「除再乘」132/600 不同**，所以差的是这一处。
- 修法：两处都改成「先算比率再乘」。
- 判据：`testMath` **29 → 30**（`WhatJavaAnswersAsTheAngleOfTheseDegrees`：24 行位级真值，含 ±0.0、
  ±1、45/90/180/360/-180、3、0.1、1e300、1e-300、**两个次正规数**、NaN、±∞）。表是从 java 输出
  **程序化生成**的——手抄的两行（次正规那两行）第一版抄错了一个十六进制位，白红一次。
  **改前对照**：换回「除再乘」重编，该用例 24 行里 **7 行红**。
- 回归：release 全套（带构建）**248 二进制 / 247 passed / 0 failed / 8 skipped / 3989 例零失败**
  （上一轮 3988，+1 即本批）。


**2026-11-10（Scalb 一族差分：全净，只加判据）**：

- `libcore/src/como/core/Math.cpp` 的两个 `Scalb` 读码核过与 OpenJDK 同构（MAX_SCALE 的式子、
  ±512 两段步进、Hacker's Delight 取模、float 版在 double 里算完再收窄一次），再用真值确认。
- 差分：`/home/xilong/hd8t/tmp/jprobe/Sc1.java` —— double 12 个值 × 11 个 scaleFactor（0/±1/±512/
  ±2099/1074/-1075/Integer.MIN/MAX）= 132 行，float 9 个值 × 11 档 = 99 行，全部按位比：
  **231 行与 JDK17 逐字相同**（含 NaN、±0、±∞、MAX/MIN_VALUE、次正规、越界的 scaleFactor）。
- 判据：`testMath` **30 → 31**（表由 java 输出程序化生成）。没有缺陷，所以没有实现改动。
- 回归：release 全套 **248 二进制 / 247 passed / 0 failed / 8 skipped / 3990 例零失败**。


**2026-11-10（B267：Scanner 少了 java 的形状闸门，已修；B268：字符串来的 NaN 符号位，记档未修）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Sc2.java`，14 个 token 各问 `hasNextDouble/nextDouble` 与
  `hasNextInt/nextInt`。java 的 `Scanner.nextDouble` 不是直接 `Double.parseDouble`——它先用自己的模式
  圈 token：`1d`（带 d 后缀）**拒**、`0x1p3` **拒**、`0x1.0p3` **收**（8.0）、`0x10` 拒、`1_000` 拒、
  `.5`/`5.`/`+7`/`2147483648`/`12.0` 收、`±NaN`/`±Infinity` 收。
- 本库（改前）直接把 token 交给 `StringUtils::ParseDouble`，于是 `1d`、`0x1p3` 被收下（`hasNextDouble`
  答 true、`nextDouble` 答数），其余 10 行本来就一致。
- 修法：`Scanner.cpp` 新增 `IsANumberToken258` 形状闸门（十进制 `[+-]?digits[.digits][e±digits]`；
  十六进制**必须带点与 p 指数**；`±NaN`/`±Infinity`；**不收 f/F/d/D 后缀**），`HasNextDouble` 与
  `NextDouble` 都先过它。**只动 Scanner 这一层**——`StringUtils::ParseDouble` 对应的是
  `Double.parseDouble`，改它会波及 `Double.valueOf` 一族。
- 判据：`testScanner` **5 → 6**（13 行真值 + 一行只断言「是 NaN」）。**改前对照**：同一张表在未修时
  `0x1p3` 与 `1d` 两行红（`HasNextDouble` 期望 false 实得 true；`NextDouble` 期望拒、实得 0）。
- **B268（同轮收口）**：`NextDouble("NaN")` 交回的位是 `0xfff8000000000000`，java 是
  `0x7ff8000000000000`。定位到 `StringToReal::ParseName` 的 `value = IFloat::NaN`——`IFloat::NaN`
  就是 `0.0f / 0.0f`，机器给的是**负** NaN；改成 `Math::IntegerBitsToFloat(0x7fc00000)`（java 的规范位），
  判据从「只要是 NaN」收紧成「位等于 `0x7ff8000000000000`」，`testScanner` 6/6。
- 回归：release 全套 **248 二进制 / 247 passed / 0 failed / 8 skipped / 3991 例零失败**（上一轮 3990，+1）。


**2026-11-11（B270：干净检出编不过——libcrc 的两张生成表没有生成规则，已修；B269 记档）**：

- 现象：`make libcore` 停在 `external/libcrc`
  （`fatal error: ../tab/gentab32.inc: No such file or directory` → `libcore/src/CMakeFiles/libcore.dir/rule] Error 2`），
  用户侧看到的是「what the rest of the tree is built against could not be built」。
- 定案：`src/crc32.c`、`src/crc64.c` 各自 include `../tab/gentab{32,64}.inc`；这两张表由 `precalc/` 的 `prc` 程序生成，
  `tab/*.inc` 在 `external/libcrc/.gitignore` 里（不是仓库内容）。上游靠自带 Makefile 手工生成
  （`make bin/prc` 再 `prc --crc32/--crc64`），而 COMO 的 CMake 链上**没有任何一步生成它们**——所以只要 `tab/` 或 `out/` 被清掉一次，整棵树就再也编不过。
- 修法：`external/libcrc/export_como/CMakeLists.txt` 加 `LibCRCGenTables` 可执行目标（`precalc/precalc.c` +
  `precalc/crc32_table.c` + `precalc/crc64_table.c`，照上游加 `-funsigned-char`）、`add_custom_command` 生成两张表、
  `add_custom_target(LibCRC_Tables)` 并把 `LibCRC` 依赖到它上面；生成时把 `WORKING_DIRECTORY` 设在 `tab/`、
  命令只给文件名，免得把本机绝对路径写进生成文件的注释（否则同样的表在不同机器上内容不同、还会引起无谓重编）。
- 验证：删掉两张 `.inc` → `make -j16 libcore` 自动重新生成并 `exit=0`；与上游 `make bin/prc` 生成的版本逐字比对，
  **除注释里的文件名一行外，CRC 数值完全一致**。
- 附带发现（环境，不是缺陷）：`testMonitorDBusCli`（5 例）只在配置期 `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable` 时才纳入，
  且需要 `external/libzmq` 先产出 `build/lib/libzmq.a`。本机子模块已签出到 `v4.3.4-160-gef4e7206` 但未构建，
  所以本轮回归 3986 例 = 3991 − 5，缺的正是这 5 例，与代码无关（默认配置下 246 二进制全绿、0 failed）。
- 同时把 **B269** 正式记档（`LinkedTransferQueue` 的 `HandToAWaiter`/`mWaiters` 竞态：连跑
  `HowManyThreadsAreWaitingForOne` + `WaitingWithATime` 必崩，8 副本并行 `--gtest_repeat=50` 可稳定复现；
  现场有 `DecStrong() called … too many times`、`GetWaitingConsumerCount` 多 1/多 2、`mWaiters.front()` SEGV 与 tcache 腐坏）。风险等级记为**高**，尚未修复。


**2026-11-11（B269 定案：不是队列的并发逻辑，而是「几个取数线程共用一个出参句柄」）**：

- 定案前的对照实验（都在 `--gtest_filter=… --gtest_repeat=25~50` 下，每档 3~8 个副本并行）：
  `WaitingWithATime` 单跑不崩、`B→A` 顺序不崩、`A` 自己重复也不崩，**只有 `A→B`（`HowManyThreadsAreWaitingForOne`
  在前）崩**。A 的特征是**三个 `Taker` 线程**，B 的特征是它把全局 `sGot` 填成非空——两条合起来才是触发条件。
- 根因：`Taker::Run` 写的是 `sOutcome = sWaiting->Take(sGot)`，三个线程把**同一个** `AutoPtr<IInterface>&`
  交给队列；而 `LinkedTransferQueue::TakeOut` 的第一行 `head = nullptr;` 在 `guard.lock()` **之前**，
  于是几个线程同时 `Release()` 同一个对象，引用计数被多放：`DecStrong() called … too many times`
  → 对象提前销毁 → 堆被写坏 → `GetWaitingConsumerCount` 读到多出来的等待者（0 读成 1、1 读成 2）
  → 最后在 `HandOver → HandToAWaiter` 的 `mWaiters.front()` 上 SIGSEGV，并伴生
  `tcache_thread_shutdown(): unaligned tcache chunk detected`。
  之前把它当成 `mWaiters` 的残留问题，是**被崩溃堆栈带偏了**：`mWaiters` 只是被踩坏的内存的受害者。
- 修法（改的是测试，不是库）：`Taker` 用局部 `AutoPtr` 接货，再用 `std::mutex sWritten` 互斥写回
  `sGot`/`sOutcome`/`sBack`。
- 对照：改前 **4 副本 / 4 段错误**；改后 **8 副本 × 50 次 = 400 轮零崩溃、零 `Which is` 失败**；
  `testLinkedTransferQueue` 18/18。
- 库侧注记（未改）：`AutoPtr&` 出参不是线程安全的，`TakeOut` 在临界区外清空它；挪到锁内会改变
  `Poll(timeout)` 在 `try_lock_until` 失败那条路上的可观察行为，所以只记档。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3986 例**（`testMonitorDBusCli` 的 5 例因
  `RPC_OVER_ZeroMQ_SUPPORT_Enable` 未开、`external/libzmq` 未构建而未纳入，见 B270 条目）。


**2026-11-11（B271：`Scanner::NextLine` 把「没有行」答成「空行」，已修）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Sc3.java` 六组输入（空、`"x"`、`"a b"`、`"a b\n"`、`"a\r\nb"`、`"a\rb"`），
  每组各问 `hasNext/next`、`nextLine`（连问）、`close` 两次、关闭后的 `hasNext/nextLine`。java 的答案：
  **空输入 → `nextLine()` 抛 `NoSuchElementException`**；`"x"` → 先 `"x"` 再抛；`"\n"` → 一次空行再抛；
  `\r\n`、`\r`、`\n` 都是行尾且不在行内留下 `\r`；`close()` 两次无妨；关闭后 `hasNext`/`nextLine` 抛 `IllegalStateException`。
- 缺陷：本库 `NextLine` 读到底时 `line = ""` 并 `return NOERROR`——**空行与没有行混为一谈**。
  对「读到空串就收手」的循环来说，这会在 EOF 上永不停下。
- 修法：加 `something` 标记（被扣住的 token、循环里取到的字符都置位）；循环结束后只有**遇到行尾**才返回空行，
  否则 `something` 为假即返回 `E_NO_SUCH_ELEMENT_EXCEPTION`。`\r` / `\r\n` 的处理不动。
- 判据：`testScanner` **6 → 7**（`WhatTheEndOfTheInputAnswersToALine`，六组输入；三种行尾各跑一行再读尽）。
  **改前对照**：未修时该用例 FAILED（期望 `E_NO_SUCH_ELEMENT_EXCEPTION`、实得 `0`）。
- 连带改正：`testCollections` 的 `WhatIsAtTheEndIsAnsweredAsSuch` 原来把旧行为写成了契约
  （注释「A line that stands there (an empty one) is still a line」），已按 java 改成期望 `E_NO_SUCH_ELEMENT_EXCEPTION`。
  这是**判据写错**，不是实现对的证据——改判据而不是迁就实现。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3987 例**。


**2026-11-11（UBSan 清账：LTQ 用例里对未检查的 ArrayList 解引用）**：

- 早先在 address-undefined 构建下跑 `testLinkedTransferQueue`，每个副本都刷同一句：
  `main.cpp:…: runtime error: member call on null pointer of type 'struct IArrayList'`——
  `CArrayList::New` 的结果没检查就 `list->Add(...)`，创建失败时就是空指针解引用。
- 修法（只动测试）：加 `AList()` 助手，建不出列表就用 `EXPECT` 让用例失败，10 处调用点统一改成
  `AutoPtr<IArrayList> x = AList();`。任务书第九节「不使用未经检查的指针」管的是整个树，测试代码也在内。
- 验证：address-undefined 构建下 `testLinkedTransferQueue` **18/18**、UBSan **0 条 runtime error**、`rc=0`
  （改前同一构建每次都报那条 null pointer）。


**2026-11-11（B272：`ChoiceFormat` 把「限额不是数字」答成了 `IllegalArgumentException`，已修）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Ch1.java`（整条链：limits/formats/toPattern、20 个 double 的
  `format`、8 个 long 的 `format`、8 个文本的 `parse` 与 index/errorIndex、7 个 double 的
  `nextDouble`/`previousDouble`、6 个坏模式、`SetChoices` 的两处拒绝、`toPattern` 往返的 equals/hashCode）
  与 `Ch2.java`（专门问「坏 limit 抛哪一类」）。java 的分工：**限额不是数字 → `NumberFormatException`**；
  **限额不递增、限额缺失 → `IllegalArgumentException`**；`1#a|2#b|c` 不报错（丢掉无 `#` 的段）；
  `1` 与 `""` 读成零个选择；`1e999`/`±Infinity`/`NaN` 都是合法限额。
- 缺陷：本库把「限额不是数字」也答成 `E_ILLEGAL_ARGUMENT_EXCEPTION`，与真正的形状错混在一起。
- 修法：`Double.parseDouble` 那一步失败改返回 `como::core::E_NUMBER_FORMAT_EXCEPTION`。
- 判据：`testChoiceFormat` **19 → 20**（`WhatIsRefusedAsWhat`：5 个 NFE + 3 个 IAE + 7 个「不是拒绝」），
  表里两行旧期望改到 NFE，`NameOf` 补上 NFE 的映射。
  **改前对照**：换回旧种类重编，新用例 5 处断言红、连同两条旧用例共三个用例 FAILED。
- 顺带核对（**查净，无缺陷**）：`format(double)` 的 NaN 落第一个区间、`format(long)` 转 double 再问、
  `parse` 的「最长匹配优先」与 errorIndex、`nextDouble/previousDouble` 的 ±0.0 与次正规，
  与 JDK17 逐字相同。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3988 例**。


**2026-11-11（B273：`NumberFormat` 把不是整数的数字静默写成空，已修）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Mf1.java` 与 `Mf2.java`（MessageFormat 的边角：引号 `'{0}'`/`''`/`a''b`/
  孤引号、越界号 `{9}`、缺参、`{}`/`{0`/`{0,foo}`/`{-1}` 四种坏模式、`toPattern` 的回写、choice 的 0/1/2/NaN、
  嵌套 choice、`{0,number,#.##}` 给字符串）。
- 缺陷：`NumberFormat::Format(IInterface*, …)` 只认整数族，**其余直接 `NULL` 返回 NOERROR、不写任何东西**。
  于是 `{0,choice,0#none|1#one|1<many}` 给 **Double** 参数时输出空串——错是静默的，既不报错也没有字。
  给 `Integer` 才正常，所以这条一直藏在既有用例后面。
- 修法：整数那一支之后，是 `INumber` 就取 `DoubleValue` 走 `Format(Double, …)`（java 的做法），
  不是数字则返回 `E_ILLEGAL_ARGUMENT_EXCEPTION`。
- 判据：`testMessageFormat` **35 → 36**（`WhatJavaAnswersOfTheCornersOfThePattern`：7 个引号/越界/缺参写法、
  4 行 choice、嵌套 choice、4 种坏模式、4 条 `toPattern`）。**改前对照**：未修时那 4 行 choice 全红。
- 顺带查净（与 JDK17 一致）：`''` → `'`、孤引号 → 空、`a''b` → `a'b`、`a'{0}b'c` → `a{0}bc`、`{9}` 超参 → 字面 `{9}`、
  `{}`/`{0`/`{0,foo}`/`{-1}` → IllegalArgumentException、`toPattern` 的 `'{'0}` 与 choice 的 `0.0#…1.0<…` 回写。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3989 例**。


**2026-11-11（SimpleDateFormat 的宽松解析：查净，只加判据）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Sdf1.java`（20 个「时间 × 宽松/严格」的 `idx`/`err`、
  `toPattern` 四个模式的回写、五个坏模式的拒绝、`isLenient` 的默认值）与 `Sdf2.java`
  （同一批的**往返串**——把解析结果再用同一个格式写回去，这样比较不受时区影响）。
- 写入的 20 行：`2024-13-01` 宽松 → **2025-01-01**、`2024-02-30` 宽松 → **2024-03-01**、
  `24:00:00` → **次日 00:00**、`00:60:00` → **01:00**；前导空格仍读、尾随垃圾只读到第 19 位；
  严格时上述四行都是 `idx 0 / err 19`；`2024-01-01`（缺时刻）两种模式都 `idx 0 / err 10`；
  `x` 两种模式都 `idx 0 / err 0`。
- 结论：**20 行与 JDK17 逐字相同**，没有缺陷——`SimpleDateFormat` 的 `lenient` 与 `ParsePosition`
  推进规则是对的。顺手核对的 `toPattern`（`yyyy-MM-dd`、`yy-M-d`、`yyyy-MM-dd'T'HH:mm:ss.SSSZ`、`yyyy DDD`
  原样回写）与坏模式（孤引号 → `IllegalArgumentException`，`y`/`y-y`/`""`/`yyyy-MM-dd HH` 都合法）也一致。
- 判据：`testSimpleDateFormat` **29 → 30**。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3990 例**。


**2026-11-11（B274：`DecimalFormat.parse` 的四处与 java 不同，记档未修）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Df1.java`——26 个「模式 × 文本」的 `parse`（值、种类、idx、err）、
  11 个 double 的 `format`、`getMaximumFractionDigits`/`getMaximumIntegerDigits`。
- **22 行一致**（`1.25`、`1.2x`→1.2、`x1.2` 拒、`1,234.5`、`50%`→50、`-1.25`、`(1.25)` 拒、`1.25E3`→1250、
  `NaN`→NaN、`5.`→long 5、`-0`→-0.0、`00.5`→0.5、`0%` 的 `50%`→0.5 与 `0.5%`→0.005、`0.00;(0.00)` 只认括号那一路…）。
- **4 行不同**（写进 `WhatIsReadDifferentlyFromJavaForNow`，逐条注明 java 的答案）：
  | 文本 | java | 本树 |
  |---|---|---|
  | `1,2,3` | `L123` idx 5 | 拒绝（idx 0 / err 0） |
  | `""` | `~` idx 0 / **err 0** | `~` idx 0 / err **-1** |
  | `-` | `~` idx 0 / **err 0** | `~` idx 0 / err **1** |
  | `1e3` | `L1` idx **1** | `L1000` idx **3** |
- 成因：`②` 在 `DecimalFormat::Parse` 自己的提前返回里（`index >= length` 时没设错误位）；`①③④` 是 ICU
  `DecimalFormat` 与 `java.text.DecimalFormat` 的底座差异。修 `①③④` 要在 ICU 之上补后处理，且要一起考虑
  `parseBigDecimal`、`parseIntegerOnly`、`0%` 这些分支，本轮只钉判据。
- 判据：`testDecimalFormat` **16 → 19**。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3993 例**。


**2026-11-11（B274 的一半当场修掉：`parse` 在「没有可读的了」时不再把错误位留空）**：

- 先取真值（`/home/xilong/hd8t/tmp/jprobe/Df2.java`）：起点在文本末尾、之后、之前各问一遍——
  `("" ,0)` → `err 0`、`("ab",2)` → `err 2`、`("ab",5)` → `err 5`、`("1.5",3)` → `err 3`，
  而 `("ab",-1)` → **`err -1`**（起点在文本之前不设错误位）。
- 改法：`DecimalFormat::Parse` 原来把 `index < 0 || index >= length` 合成一个提前返回，两者都不设错误位；
  现在拆开——`index < 0` 照旧什么都不说（与 java 一致），`index >= length` 则 `SetErrorIndex(index)`。
- 判据：`""` 那一行从「已知偏离」表搬回照 java 断言的表（`~` idx 0 err 0）；偏离表剩三行
  （`1,2,3`、`-`、`1e3`），仍然是逐条写明 java 答案。`testDecimalFormat` 19 例全绿。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3993 例**（例数不变，改的是同一条用例里的一行断言）。


**2026-11-11（CharArrayReader 的边界：查净，只加判据）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Car1.java`——`read()`、`ready()`、`skip(-5)`、`skip(100)`、EOF 处的
  `ready`/`skip`、`markSupported`、`Reset` 后读、`read(char[0],0,0)` 在 EOF、`read(char[5],0,5)` 在 EOF、
  越界两端口、关闭后读、`close` 两次。
- 写进判据的 11 组：**长度 0 的 span 在 EOF 仍答 0**（不是 -1）、非 0 长度在 EOF 答 -1、
  `off+len` 超长 / `off<0` / `off>len` 三种都 → `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`、`skip(-5)`→0、
  `skip(100)`→剩余 2、EOF 处 `ready` 为 false、`markSupported` 为 true、`Reset` 回到开头还能读到 `a`、
  关闭后 `read` → `E_IO_EXCEPTION`、`close` 两次无妨。
- 结论：**与 JDK17 逐字相同**，`CharArrayReader` 的参数校验与返回值都对——这一类「少一句校验」的
  移植病在这一处没有。
- 判据：`testReader` **14 → 15**（顺带把该文件里一处被误改的 `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`
  限制符还原）。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3994 例**。


**2026-11-11（readLine 的行尾与 StringReader 的 ready：查净，只加判据）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Br1.java`——15 种文本的 `readLine` 全序列（把 null 记成 N）、
  `StringReader.ready()` 在开头与末尾、`skip(-3)`、`skip(100)`。
- `readLine` 的 15 行全部与 java 相同：`"\r"` 单独结尾也算一行（`[a]N`）、`\r\n` 算**一个**结尾、
  空行是行（`"\n"`→`[]N`、`"\r\r"`→`[][]N`、`"a\n\nb"`→`[a][][b]N`、`"a\r\n\r\nb"`→`[a][][b]N`）、
  末尾的结尾不多出一行（`"a\n"`→`[a]N`）、空文本一个行都没有（`N`）。
- `StringReader`：`ready` 在开头与**末尾**都答 true（java 的 `StringReader.ready()` 就是恒真，
  与 `CharArrayReader` 的「末尾 false」不同，这一点容易照抄错）；`skip(-3)`→0、读尽后 `skip(100)`→0。
- 结论：两处实现（`BufferedReader::ReadLine` 与 `StringReader::IsReady`）与 OpenJDK 同构，**无缺陷**。
- 判据：`testReader` **15 → 17**。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3996 例**。


**2026-11-11（URI 的分量：查净，只加判据）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Uri1.java`——23 个写法各问 `isAbsolute`/`getScheme`/`getAuthority`/
  `getHost`/`getPort`/`getPath`/`getQuery`/`getFragment`/`normalize()`（取解码后的那一套，与本库 `IURI` 的方法面一致）。
- 写进判据的 20 行全部与 java 相同：`http://example.com/a/./b/../c` 的 `normalize` → `http://example.com/a/c`、
  `HTTP://Example.COM/A` 的大小写**原样保留**、`mailto:a@b.c` 与 `a:b` 的 path 是 null（opaque）、
  `file:/a/b` 与 `file:///a/b` 的 toString 差别只在 authority 有没有写、`?q`/`#f`/`\"\"` 的 path 是**空串**（不是 null）、
  `//example.com/a` 有 authority 没有 scheme 因而 `isAbsolute` 为 false、`%41`→`A` 而 `a%2fb`→`a/b`（解码后）、
  `[::1]:8080` 的 host 是 `[::1]`、port 8080。
- 非法的四个（`http://example.com/a b`、`http:`、`http://`、`http://exa mple.com/`）都与 java 一样被拒。
- 结论：`CURI` 的解析与 normalize **无缺陷**。
- 判据：`testURI` **21 → 22**。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3997 例**。


**2026-11-11（B275：`InetAddress` 的十六字节哈希只留了最后一组，已修）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Ia1.java`——六个地址问 `hashCode()`：三个四字节、`::1`、两组十六字节。
- 缺陷：本库按字节顺序折 `value = (value << 8) | byte`，十六字节时等价于**只保留最后一组四字节**；
  java 是「每字节左移 `8 × 后面的字节数` 再累加」，移位在 32 位上回绕，于是等于**四组相加**。
  `::1` 两边都是 1（所以一直没露），但 `1:0:0:0:2:0:0:0:3:0:0:0:4:0:0:0` java **167772160**、本库 67108864；
  `0102:0304:…:0f10` java **471868456**、本库 219025168。
- 修法：照 java 的式子改。
- **踩过的坑**：第一版把字节当**有符号**（java 的 `byte` 是负的、`-1 << 24` 是 `0xFF000000`），
  结果 `255.255.255.255` 答 **-16843009**；而 java 答 **-1** —— 说明它的移位是**无符号**的。改回 `& 0xff` 后六行全绿。
  这条值得记：靠「java 的 byte 是有符号的」推理会推错，真值比推理可靠。
- 判据：`testInetAddress` **9 → 10**。**改前对照**：两条十六字节行红。
- 附带记档（接口完整性）：`IInetAddress` 只有 `GetAddress`/`GetFamily`/`GetHostName`（+`Equals`/`GetHashCode`），
  `IInetSocketAddress` 只有 `Get/SetAddress`、`Get/SetPort`、`GetHostName`——`net` 是**有意的子集**（数据载体，不做名字解析）。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3998 例**。


**2026-11-11（Character 的 unicode 判定：查净，只加判据）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Ch2j.java`——21 个码点各问 `isDigit`/`isLetter`/`isAlphabetic`/
  `isWhitespace`/`isSpaceChar`/`isUpperCase`/`isLowerCase`/`isDefined` 与 `toUpperCase`/`toLowerCase`。
- 写进判据的 20 行全部与 java 相同，其中几处最容易走样：`\u00A0` **是 SpaceChar 但不是 Whitespace**、
  `\t`/`\n` **是 Whitespace 但不是 SpaceChar**、`ß` 的 `toUpperCase(char)` 仍是 `ß`（char 版不能展成 `SS`）、
  `İ`(0x130) 的 `toLowerCase` 是 `i`(0x69)、`ı`(0x131) 的 `toUpperCase` 是 `I`、`ς`(0x3C2) 的 `toUpperCase` 是 `Σ`、
  阿拉伯/波斯/天城文数字都是 digit、全角 `Ａ`/`ａ` 的映射、汉字不是 upper 也不是 lower、`$` 不是 letter。
- **一行有意差异（已注明）**：`😀`(0x1F600) 在 java 的 16 位 `char` 里被截成 `0xF600`（于是 `toUpperCase` 答 `0xF600`），
  本库的 `Char` 是 32 位、保持整码点，答 `0x1F600`。这是**比 java 更好**的形状，不是缺陷——我第一版按 java 的截断值
  断言，白红了一次。
- 结论：`Character` 的谓词与映射（ICU `u_isdigit`/`u_toupper` 一族）**无缺陷**。
- 判据：`testCharacter` **19 → 20**。
- 回归：release 全套 **246 passed / 0 failed / 8 skipped / 3999 例**。


**2026-11-11（Integer 的基数转换与解析：查净；同时钉住一条新的高危：CHM 扩容崩溃）**：

- 真值：`/home/xilong/hd8t/tmp/jprobe/Int1.java`——`toString(x, radix)`、`toHexString/Octal/Binary`、
  `parseInt`（含 `0x` 前缀、radix 1、空串、null）、`Character.forDigit`/`digit`。
- 写进判据：8 行 `toString`（`MIN_VALUE` 在 radix 16 是 `-80000000`、**radix 1 与 37 都退化成十进制**）、
  三个具名基数、11 行 `parseInt`。**全部与 java 相同**，包括容易记错的两条：
  `parseInt("0x10", 16)` **抛 NFE**（`0x` 前缀只有 `decode` 认），`parseInt("", 10)` 与 `parseInt(null)` 都是 NFE。
- 判据：`testInteger` **31 → 32**。
- **同轮发现（B276，高危，未修）**：套件里 `testConcurrentHashMap` 偶发 core dump（那一轮总例数少算 51）。
  并行压测可稳定复现：8 副本 × `--gtest_repeat=40`，2 个崩在第 23/32 轮，**崩点都是
  `PutsThatKeepItGrowingLoseNothing`**（扩容路径）；且崩前日志满是 `DEBUG: putval walk hash=… ehash=… keySame=…`
  —— **putVal 里留着调试打印**。单跑 51 例全过，所以这是竞态。已记档，下一轮按 B269 的教训先排除测试侧全局状态。
- 回归：本轮套件实测 **245 passed / 1 崩 / 3949 例**（缺的 51 例即 CHM 那一轮）；无失败用例。


**2026-11-11（B276 的排查与一半修复：删掉 putVal 里的调试打印；崩溃仍未修）**：

- 先确认不是测试侧：`PutsThatKeepItGrowingLoseNothing` 每轮新建 map、线程只持局部 `AutoPtr`、都 `Join`，
  **没有跨 repeat 的共享状态**——B269 那种「几个线程共用一个出参」的成因可以排除。
- 把复现收窄到单用例：`--gtest_filter='*PutsThatKeepItGrowingLoseNothing*' --gtest_repeat=60`，
  8 副本并行 **4/8 崩**（第 15 / 14 / 34 / 54 轮）。崩点固定在并发 `Put` 触发的扩容路径上。
- **已修的一半**：`ConcurrentHashMap.cpp:1631` 的 `fprintf(stderr, "DEBUG: putval walk hash=%d …")`
  删掉——它每次插入都刷 stderr，既污染输出又拖慢竞争窗口。删后单跑 51 例全过；**崩溃仍以同样的比例复现**
  （2/8），说明它只是噪音、不是成因。
- **没抓到的**：gdb 八副本 repeat 60 一次没崩（调试器把时序拖慢就复现不了）；ASan 构建（关掉 ODR 检查）
  20 轮 × 4 副本也没崩。下一步只能在代码里加计数器/在册探针，不走调试器。
- 回归：删打印这一改动不影响判据数（3999 + 本轮的 Integer 判据 = 4000）。


**2026-11-11（B277：线程出生计数无锁——TSan 实锤；按 ART 加锁让启动即死，已回退）**：

- 手段打通：TSan 需要关 ASLR（`setarch $(uname -m) -R`）才能在容器里跑；一跑就给出 **537 条** data race。
- **第一条报告**（也是最有价值的一条）：`NativeRuntime::StartThreadBirth`（main 写）与
  `NativeRuntime::EndThreadBirth`（新线程 T2 读）对同一个 `size_t mThreadsBeingBorn` 无同步——
  `StartThreadBirth()` 与 `EndThreadBirth()` 都是裸 `++`/`--`，ART 里这一对是持 `runtime_shutdown_lock_` 的。
- 试着照 ART 加 `NativeMutex::AutoLock(…, *Locks::sRuntimeShutdownLock)`：**整个运行时启动即死**——
  二进制只打出 `new CBootClassLoader` 一行就退出（rc=0、无 gtest 输出）。原因是这对函数在锁建立之前就被调用，
  此刻 `sRuntimeShutdownLock` 还是空的。**已全部回退**（`git checkout` 两个文件），重编后 `testConcurrentHashMap` 51/51 恢复。
- 结论：缺陷是真的（TSan 有栈），但修法要么理清「锁可用 vs 首次出生登记」的次序，要么改 `std::atomic<size_t>`
  绕开锁次序。记档 B277，下轮做。


**2026-11-11（B277 修好；B276 的根因被 TSan 指出来）**：

- `B277` 走 atomic：`mThreadsBeingBorn` 改成 `std::atomic<size_t>`，两个函数体不动（加锁那条路会启动即死，已记档）。
  验证：`testConcurrentHashMap` 51/51；TSan 复跑同一用例，报告里**再没有** `StartThreadBirth`/`EndThreadBirth`（改前是第一条）。
- 修完 B277 后 TSan 的**第一条报告换成了 CHM 内部**：
  `PutTheCellsIn`（`ConcurrentHashMap.cpp:2491`，`Array<CounterCell*>::operator=`）写、
  `ReadTheCells`（`:2475`）读，同一地址无同步。`como::Array` 是带引用计数的句柄，
  并发整体替换必然撕引用计数——这正是 `B276` 崩溃与早先 `DecStrong() called … too many times` 的形状。
  java 的 `counterCells` 是 `volatile CounterCell[]`，读一次字段即可；本库做成了可赋值的 `Array`，读变成了「拷句柄 + 加引用」。
- 复压：修完 B277 后 `PutsThatKeepItGrowingLoseNothing` 的 8 副本 × 60 次仍 **3/8 崩**，说明 `counterCells`
  那条才是主因，下一步照「读路径只取一次指针、写路径原子换句柄」改。
- 回归：release 全待在下一轮一并跑（本轮改动只在 `NativeRuntime.h` 一处类型）。


**2026-11-12（输入参数合法性与边界专项：窗口溢出、可选出参写穿、头文件缺 include）**：

- 这一轮的目标是「所有对外函数的入参检查」，做法是先做四个可复用的启发式扫描，再逐个定位：
  ① `[in] T* p` 在函数体里被 `p->`／`*p` 解引用而全函数没有任何空判（1056 个候选，人工筛掉
  「java 允许传 null」的那些）；② `(Array<T>& arr, Integer offset, Integer count)` 这类窗口参数
  在函数里索引却没有 `GetLength`／越界判据（30 个候选）；③ `.cdl` 里 `[out] … * name = nullptr`
  的可选出参，实现在写 `*name` 前不问空（34 个方法名 → 全树 **1 处**真命中）；④ 同名方法之间
  「有的查、有的不查」（2875 条，主要用来找**同族漏改**）。这一轮的三处缺陷分别来自 ④、③、②。
- **B278（构建）**：`ConcurrentHashMap.h` 有 `std::mutex mCellsLock` 却没有 `#include <mutex>`
  （上一次提交只重编了 libcore 的 `.cpp`，而那个 TU 恰好间接带进了 `<mutex>`）。干净检出整树停在
  `DateFormatSymbols.cpp: ‘mutex’ in namespace ‘std’ does not name a type`。加 include 后全树 0 error。
- **B279（崩溃）**：`ConcurrentHashMap::Replace(key, oldValue, newValue)`（三参、不问答案）**必段错误**：
  cdl 里 `[out] Boolean* result = nullptr`，实现却无条件 `*result = …`；同一个文件里紧挨着的另一支
  先问 `nullptr != result`。改前该用例 `exit=139`、无汇总行；改后 `testConcurrentHashMap` **51 → 52**。
- **B280（越界窗口）**：`Channels` 的两个桥接流与 `CSocketChannel` 的 scatter/gather 都写
  `offset + length > arr.GetLength()`，两个各在 Integer 范围内的数相加会溢出成负数，于是**越界窗口
  被当成在数组里**：读回来越界的字节写进 `Array::operator[]` 的替身（静默丢弃）并答 NOERROR；
  `Read(got, 1, 0x7FFFFFFF, n)` 实测先做了一次 **2437 ms 的 2 GB 分配**；scatter/gather 的循环上界
  也是同一个和，于是答 NOERROR 0。同一处还把 null 数组当成空数组（`GetLength()` 对 null 答 0）。
  四处都改成「先问 `IsNull`、再按剩余量判窗口」；`Piped*` 三个入口本来用 `(off+len) < 0` 挡住，
  功能对但依赖有符号回绕（UB），一并收成同一个写法。
  **判据**：`testChannels` **4 → 5**（`AWindowThatIsNotOverTheArrayIsRefused`，四个入口 + null 数组 +
  「一个字节都没写进调用方数组」）；`testSocketChannel` 的 `WhatCannotBeScatteredOrGatheredIsRefused`
  补 6 条。**改前对照**：`testChannels` 六条断言全红、`got[1]` 真的被写进了 `'d'`；`testSocketChannel`
  六条全红（全答 0）；改后 5/5、全过、`testPiped` 16/16。
- **走查净（未改代码）**：`Buffer::CheckBounds`（用 Long 求和，正、反例都对）、`FileChannel` 的
  `Read/Write/Map/Truncate/Lock`（负数一律 IAE，`Map` 还挡了 `position+size` 溢出与超 `Integer`）、
  `Selector`（`Register` 的 ops 掩码、`Select` 的负数=一直等是 cdl 明写的契约）、`DatagramChannel`
  的 `Send/Receive`、`CharsetDecoder/Encoder` 的 null 与只读判、`ArrayBuffer::EnsureByteLength`
  （用差不用和）、`Array` 的 `Get/Set`（越界答 `E_ILLEGAL_ARGUMENT_EXCEPTION` 且不写）。
  另记两条**不算缺陷**的：`Formatter::Width/Precision` 里的 `CHECK(SUCCEEDED(ec))` 在出货配置下是
  空宏（`_DEBUG` 从不定义），失败时 `mWidth/mPrecision` 保持 -1，随后照契约答
  `E_ILLEGAL_FORMAT_WIDTH/PRECISION_EXCEPTION`，与 java 一致；`StringReader` 的 `Substring` 夹住越界
  是既有语义（`known-issues` C 段写明了不许为某个调用方改）。
- **回归**：release 全套 **247 二进制 / 246 passed / 0 failed / 8 skipped / 4002 例**（基线 4000，
  +2 即 `testChannels` 与 `testConcurrentHashMap` 各 +1；ZMQ 那 7 个二进制本机未配置，与基线同）。


**2026-11-12（第二轮：流把「没有数组」当成「空数组」，B282）**：

- 这一轮从「同一件事在各实现里写法不同」出发：`Array::GetLength()` 对不在那里的数组
  也答 0，于是窗口判据 `size > buffer.GetLength() - offset` 对 `null` 与 `Array(0)` 一视同仁。
  `Read(nullArray, 0, 0, n)` / `Write(nullArray, 0, 0)` 因此答 `NOERROR` 并给 0 —— 静默的
  空操作，调用方会以为「流到头了」。java 是 `read(cbuf, 0, cbuf.length)`，先问长度、
  不在就 NPE。用「哪些 Read/Write 收到 Array 而体内没有 `x.IsNull()`」扫出 62 处，
  其中 39 处是流这一层的对外入口（其余是 Os 层与 StringBuilder，见下）。
- 改法：39 处都在**java 会问的那个位置**加 `IsNull()` → `E_NULL_POINTER_EXCEPTION`——
  先问门口的状态（`EnsureOpen`），再问数组的长度，最后才轮到窗口。于是三件事各归各位：
  关着的流 + 空数组仍是 `E_IO_EXCEPTION`、开着 + 空数组是 NPE、空数组 + 越界窗口仍是
  `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`。
- **判据**：新建 `testNullArray`（3 例）。覆盖 InputStream/Reader/OutputStream/Writer
  四个基类的两个重载，以及 Buffered/ByteArray/CharArray/Sequence/Print/Pushback/
  LineNumber 等具体类；每个入口问一次 null 数组，并**断言被拒之后原来的四个字节/字符
  还在**（拒绝不是「读空了」）。**改前对照：20 条断言全红，全答 NOERROR 0**；改后 3/3。
- **故意没动**：① `AbstractStringBuilder::Append(Array<Char>)` 对 null 写 "null" 是 java
  的行为（`append(char[])` 走 `appendNull`），不是缺陷；② `libcore/io` 的 Os 层
  （Linux/BlockGuardOs/ForwardingOs/IoBridge）与 `StringBuilder::Insert` 不在这一轮——
  前者不对调用方直接可见，后者要逐个对照 java 的 StringIndexOutOfBounds 语义。
- **扫法的可复用处**：「同名方法有的查、有的不查」这次给的是 62 处的候选集，
  而判断「该不该查」用的是 java 的 Java 侧源码（`Reader.read(char[])` 的实现只有一行）。
  只看 COMO 的实现会得出「null 与空数组一样」这个自洽但它们不一致的结论。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4006** 例
  （上一轮 4003，+3）。


**2026-11-12（第三轮：缓冲区的同族扩散，B283）**：

- B282 的同族往 NIO 铺开：`ByteBuffer.get(byte[] dst)` 在 java 里就是
  `get(dst, 0, dst.length)`，而这一边每一处都是
  `CheckBounds(offset, length, dst.GetLength())` —— 不在那里的数组拿到长度 0，
  offset=0/length=0 于是通过，`Get(nullArray)` / `Put(nullArray)` 答 NOERROR、
  一个元素都不动。扫出 56 处（七个抽象类 × Get/Put 两式 + Heap*Buffer 七个 +
  DirectByteBuffer + ByteBufferAs*Buffer 七个）。
- 改法与位置与 B282 一字不差：`IsNull()` → `E_NULL_POINTER_EXCEPTION`，摆在
  `CheckBounds` 之前。于是「空数组 + 越界窗口」仍是 IOOBE、「开着 + 空数组」是 NPE。
- **判据**：`testNullArray` 3 → 4 例（IByteBuffer 与 ICharBuffer 各问 get/put 的
  整段与窗口，共 8 条；再加正面对照「被拒之后八个字节仍能整段写入并按顺序读回」）。
  **改前对照：8 条断言全红，全答 NOERROR 0**；改后 4/4。
- **没一并改**：`Wrap(Array, …)` 本来就问（`ByteBuffer::Wrap` 有 IsNull 判据），
  而且「空数组包成一个空缓冲区」是 java 的行为，不是缺陷；
  `libcore/io` 的 Os 层（`Linux::Read/Write` 等）仍然把 null 当空——那一层的
  `bytes.GetLength()` 调用者是 IoBridge/BlockGuardOs，没有外部入口，留下一轮。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4007** 例
  （上一轮 4006，+1）。


**2026-11-12（第四轮：元数据类型链的环，B284）**：

- 这一轮换了手法：把 `test/bug_hunting/reflect` 的元数据模糊测试（固定种子，套件要
  可重复）加一个可选覆盖 `METAFUZZ_SEED`，然后**扫种子**（一次约 1 秒）。seed 1..420
  里 **seed 255 崩**（rc=139）；gdb 的栈是同一个返回地址连续几十层——不是脏指针，
  是一次**不终止的递归**。崩前最后一行日志是
  「CMetaType: The type (18) is not supported in BuildName.」
- 根因：元数据里 Array 的 `mIndex` 是「元素类型是哪一个」，反序列化只查了它在
  0..mTypeNumber-1 之内，**没查这条链会不会绕回自己**。两处都会无限层：
  `CMetaType` 构造函数按元素类型再造一个自己、`BuildName` 的 Array 分支递归求名字。
- 改法照 B20/B58 的老地方与老形状：`MetadataSerializer::TypeChainEnds()` 与
  `BaseInterfaceChainEnds()` 并排（只有 Array 移动这一步；`mIndex<=0` 为终点；
  比 types 还多一步仍未结束即为环），在类型数组全部反序列化之后调用。
- **判据**：新用例 `MetaFromBytes.AnArrayTypeWhoseElementTypeIsItself`——把 libcore
  真元数据里每个 Array 的 mIndex 改成就地自指（号仍在范围内，所以那条检查放行）。
  **改前 Segmentation fault（栈溢出、无汇总行），改后 1/1**；整个二进制 43/43；
  900 个种子全过。
- **可复用的两条**：① 「号在不在范围里」与「链会不会绕回自己」是两件事，前者查了
  不等于后者查了——接口的基链已经这么修过两次，类型这条是第三次；
  ② 固定种子的模糊测试加一个 env 覆盖就能扫种子，比改测试再回来快得多。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4008** 例
  （上一轮 4007，+1）。


**2026-11-12（第五轮：日期格式模式的巡查，没有找到缺陷）**：

- 这一轮把「扫种子」的做法搬到另一个自己读自己产物的地方：`SimpleDateFormat::ApplyPattern`
  把模式编成 `mCompiledPattern` 再照着走，而一段字母的「个数」存在一个字节里
  （255 是边界，更长的段另有一种存法）——编译与行走最容易对不上的地方。
- 新用例 `DateFormatPatternFuzz.EveryPatternIsEitherRefusedOrPrinted`：边界表 40 个
  模式（1/2/254/255/256/257/300/1000 个 y，各配未闭合引号与后缀）+ 固定种子随机
  3000 个模式（`DATE_PATTERN_SEED` 可覆盖）。要求既不崩也不挂；被拒是正常答案。
- **没找到缺陷**：本机扫 **2000 个种子 × 3000 个模式 = 600 万个模式**，零崩溃零挂起。
  老实记下来，别把它当判据。
- **一个测试自己的坑（第一版假绿）**：`String pattern;` 从「没有文本」开始，
  第一次 `pattern = pattern + c` 把字面量 `"(null)"` 写进了模式，于是 3000 个模式
  全被拒、`accepted == 0` 而用例照样绿。加了 `accepted > 0` 与 `refused > 0` 两条
  断言才把它自己抓住。**凡是「随机生成字符串」的用例，都要断言生成出来的东西真的
  是那一边的**。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4009** 例（+1）。


**2026-11-12（第六轮：正则的巡查，找到一条上游的死循环，B285）**：

- 手法同上轮：随机模式 + 固定种子（`REGEX_SEED` 可覆盖）+ 扫种子。3000 个种子里
  **42 个不回来**（rc=124）。最小的一条是 `^*?a3b`——对零宽断言 `^` 加量词。
  gdb 的栈在 `icu_70::RegexMatcher::MatchChunkAt`，即卡在 ICU 的正则引擎里。
- **三条旁证说明不在本树**：① 直接用 ICU 写 20 行程序（完全不经过 comort/libcore）
  跑同一模式同一文本，同样不回来；② 同一模式对 `"ab"` 立刻返回、对 `"abc"` 挂住
  ——是长度相关的死循环；③ java 的 `Pattern` 对 `^*?a3b`/`^*a3b`/`^+a`/`$*a`/`\b*a`
  全部 155µs 内给答案。
- **没有修**：要绕开就得在交给引擎之前改写模式（例如把 `^*` 当 `^`），那会偏离 java
  的语义；记进 known-issues B285（「不受信任的模式能把进程挂住」值得写下来）。
- **用例侧必须处置**：巡查跳过这一族（`QuantifiesAnAssertion`），否则套件自己会被
  挂住——这一条本身就是「用例不能把已知的死循环当成跑一遍的东西」。
- 过滤之后扫 **1500 个种子 × 3000 个模式 ≈ 450 万个模式**，零崩溃零挂起。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4010** 例（+1）。


**2026-11-12（第七轮：小数格式模式的巡查，没有找到缺陷）**：

- 上一轮在 ICU 的正则引擎上找到一条死循环（B285），这一轮查它的邻居：
  `DecimalFormat` 的模式也交给同一个引擎。随机模式（`0#.,;E%‰-+'` 与数字）+
  每 100 轮一个 250..310 的长段（引擎里数字个数的计数存在一个字节里）。
- **没找到缺陷**：2000 个种子 × 3000 个模式 ≈ **600 万个模式**，零崩溃零挂起；
  接受的一律 `ToPattern + Format(1234.5)` 都答得出。
- 结论记档，别把「同一个引擎」当成「同一个毛病」——正则那条是零宽断言加量词，
  小数这条没有对应物。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4011** 例（+1）。


**2026-11-12（第八轮：URI 与选择格式的巡查，都没有找到缺陷）**：

- 这一轮换了两个「读别人写的文本」的地方：
  ① `CURI`（RFC 3986 的手写移植）：3000 条规格里三成是随机垃圾、七成由「模棱两可的
     scheme × 带不带方括号的 authority × 带不带转义/空格的 path × query/fragment」
     拼出来（否则随机串几乎全被拒，接受的那一半覆盖不到）。接受就 ToString + 六个
     Get + 用 ToString 的结果重新造一次、要求逐字相同。**扫 3000 个种子 ≈ 900 万条**，
     接受 1321 / 拒绝 1679，零崩溃、零往返不符。
  ② `CChoiceFormat::ApplyPattern`：3000 个随机模式 + 每 100 轮一个 250..310 长段，
     **2000 个种子 ≈ 600 万个模式**，零崩溃。
- 顺手把「整数型入参」的静态扫描收紧了一版（要求参数出现在比较里、或被交给名字里带
  Check/Ensure/Bounds/Index 的函数、或被 `FAIL_RETURN` 守着），491 个候选降到 339，
  逐个看的结论都不算缺陷：`DataView` 的 `ReadChar(index)` 一族交给 `GetIndex()`、
  `TimeUnit::ToXxx(count)` 是乘法换算、`Matcher::Region(start,end)` 交给 `Reset`
  的范围检查。**这一类扫描到这里已经榨干了**，再往里收只会剩噪声。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4013** 例（+2）。


**2026-11-12（第九轮：两类「看着像错、其实对」的核对，没有缺陷）**：

- **`Memory::PeekCharArray` 的 swap 分支用 `SwapIntegers`（4 字节）**：第一眼是
  「Char 是 2 字节，按 4 字节换 → 写了双倍、堆溢出」，`DirectByteBuffer::GetUnchecked`
  正是把 `!mNativeByteOrder` 直接传下去。**核过之后不是缺陷**：本树的 `Char` 是
  `char32_t`（`como/runtime/comotypes.h:46`），4 字节——`SwapIntegers` 与
  `dst.Copy((Char*)address, count)` 的步长都对得上；`GetChar(index)` 用
  `PeekInteger`（4 字节）也是同一个道理。**这是本树与 java 的一处有意不同（Char 是
  UTF-32），不是尺寸搞错**。以后再看这类「字节数与元素类型对不上」的地方，先问一句
  `sizeof(Char)`。
- **`Memory::PeekByteArray` 等 `[out] Array<T>&` 的 native 帮手没有判窗口**：它们
  唯一的调用方 `DirectByteBuffer::Get(...)`/`GetUnchecked(...)` 与
  `NioBufferIterator::ReadByteArray` 都在调用前问过空、`CheckBounds(offset, length,
  dst.GetLength())` 与 `length <= remaining`，而 `Memory` 本身**没有 CDL 接口**
  （不是公共 API），所以那里不加检查；`Arrays::CheckOffsetAndCount` 也已核对
  （`(offset | count) < 0` 与 `arrayLength - offset < count` 都没有溢出）。
- **回归**：这一轮的两条 fuzz（URI 900 万条、选择格式 600 万个模式）见上一节；
  本节的核对**没有改动代码**。


**2026-11-12（第十轮：Collections 的 java 逐条对照，B286）**：

- 换回「真值表」那条线。这一轮的对象是 `como/util/Collections`（45 个静态方法、此前
  **没有 java 真值表**）。期望值全部取自本机 java 17 的两个探针（`C1.java`/`C2.java`）。
- **找到一处（B286）**：`CreateSetFromMap(不空的映射)` 被照单收下，而 java 的
  `SetFromMap` 构造函数第一句就是 `if (!map.isEmpty()) throw new IllegalArgumentException`
  ——这个集合「算不算成员」就是「键在不在映射里」，已有的每一对都会变成一个集合自己
  没放进去、也拿不出来的成员，`size()` 从一开始就不为零。改法：问 `IsEmpty`，不空就
  交回 null（这个 API 的拒绝就是空指针），头文件写明。
- **其余逐条相同**（40 余条断言，都进了用例守着）：rotate 九个距离（含 INT_MIN/INT_MAX
  与「绕过去」的落点）、binarySearch 六个插入点、两个 subList 查找（**空目标答 0 与
  size**、目标更长答 -1）、frequency(什么都没有)、disjoint(空)、addAll(空数组)、
  min(空)、nCopies(0/-1)、copy(目的地装不下)、swap(同址/越界)、reverse(空)、fill、
  asLifoQueue 五步（**最先放进去的最后才出来**）、unmodifiableList 的 equals 与
  iterate-remove、singletonMap/emptyMap/emptyList 的拒绝，以及 **shuffle 与 java
  同一个种子逐位相同**（seed 42 → 2 1 5 6 4 3）——这一条把两边的 Random 与洗牌算法
  一起钉住了。
- **两处是我自己的期望写错**：① LIFO 那一段忘了「最早放进去的还躺在底下」，把该答 1
  的 `Poll` 当成了该答空；② 忘了 `createSingletonList`/`createSetFromMap` 是「交回
  空指针表示拒绝」的签名。改对之后 107/107。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4015** 例（+2）。


**2026-11-12（第十一轮：Arrays 的 java 逐条对照，没有找到缺陷）**：

- 沿真值表那条线，这一轮换到 `como/util/Arrays`（run、复制、哈希、文本、排序）。
  70 余条断言，期望值全部取自本机 java 17 的 `A1.java`。
- **没有找到缺陷**，包括两处最容易写混的地方：① run 反向答 IllegalArgumentException、
  越过数组答 ArrayIndexOutOfBoundsException（`RangeCheck` 本来就分开）；②
  `copyOfRange` 的**末尾允许越过数组**（补 0）而**起点不允许**（`ACopiedRange` 对得上）。
  八种 `GetHashCode` 的定值也逐条相同（boolean 的 1231/1237、long 的高位折叠、
  空数组答 1）。
- 记一处**与 java 有意不同**：`GetHashCode(没有的数组)` 在本树答 0，而 java 答
  NullPointerException —— 这个函数返回 Integer、没有地方报错，所以只能选一个数；
  用例里把它写下来，改动就会被看见。
- **一个测试自己的坑（踩了一次）**：`Array<IInterface*> a(3); a[0] = CoreUtils::Box(1);`
  —— `operator[]` 交回 `IInterface*&` 不加引用，而临时 `AutoPtr` 在语句结束时把那个
  放掉，数组里留下没人持有的指针，`Object::ToString(list)` 当场 SIGSEGV。**往
  `Array<带引用计数的类型>` 里放东西一律走 `Set`。**
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4016** 例（+1）。

## 2026-11-12：并发容器的「发布顺序」（B276 已修、B287 记档）

- **主线**：C++ 手工引用计数与 Java 的 GC 之间的语义差。槽位里放的是裸指针，
  「把对象放进槽」与「给对象加一份引用」这两步的先后决定了别的线程会不会读到
  一份没人拥有的内存。
- **B276（已修）**：`ConcurrentHashMap::CasTabAt`/`SetTabAt` 原来先 CAS 后
  `REFCOUNT_ADD`。槽一指向它，别的线程就能把它换走、交给 limbo 回收，最后那句
  AddRef 落在已归零的对象上（`IncStrong() called on ... after last strong ref`）。
  在 `RefBase::IncStrong` 的报错分支临时加 `backtrace` 抓到 `CasTabAt <- PutVal`。
  改法：先加引用再 CAS，失败还回去；成功才 `HandOverToTheLimbo`。
  改前 8 副本×60 轮 2/8、3/8 崩；改后 8 副本×150 轮（1200 轮）零崩。
- **同族**：`ConcurrentLinkedQueue` 的 `CasItem`/`CasNext`/`CasTail`/`CasHead`
  同一形状，一并改。**没有判据** —— 新加的并发用例在改前代码上 8 副本×60 轮
  8/8 全绿，如实记录。
- **判据**：`testConcurrentHashMap` 52 → 53 例
  （`PairsPutInAndTakenOutAtOnceFromTheSameBuckets`：8 线程、每线程 4 个自己的键、
  边放边取、40 轮）。改前 8 副本×40 轮 8/8 非绿（7 段错误 + 1 断言），改后全绿。
- **B287（未修，新发现）**：同一形态追问「所有线程停下之后 GetSize 是否等于
  还能问到的个数」，答否：多 1~3；`Clear()` 之后仍残留，说明有节点插入后不可达。
  JDK 同形 400 轮 0 次。计数与操作自洽（inserted - removed == size），所以不是
  计数多算。复现要 4 副本并行，用例以 `DISABLED_` 开头，套件不跑。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4018** 例（+2）。

## 2026-11-12（续）：B287 —— 扩容时被跨过去的桶

- **现象**：并发放取之后 `GetSize()` 比实际能问到的多 1~3，`Clear()` 之后仍残留。
  最初以为是计数多算；在 `GetSize()` 里顺手数了一遍表里的节点（nodes=21, count=22）
  才定性为「表里真的少了节点」。
- **根因**：`Transfer` 处理一个桶时先读 f、再加锁，拿锁后要重读一次；重读发现
  桶头已换时写了 `advance = true; continue;` —— 外层 `while (advance)` 于是
  再执行一次 `--i`，把**还没搬**的那个桶跨过去了。提交时旧表还留着它，
  随旧表释放，整个桶消失。java 的 `transfer()` 在同一处只是 `if (tabAt(tab,i)==f)`，
  失败时什么都不做（i 不动，下轮重读）。
- **证据**：提交前扫旧表数「非空且非 fwd」的桶 → `B287LEFTOVER bins=1`，
  与 nodes/count 的差额一一对应。
- **修法**：一处 —— `advance = true;` 去掉，保留 `continue;`。
- **排除过的**：counter cells（改成只用 baseCount 仍复现）、`lastRun` 尾段共享
  （去掉仍复现）、Put 链尾追加挂错（链长恒 +1）、Transfer 覆盖新表已有槽
  （槽恒为空）、引用计数提前归零（ASan 零报告）。只在扩容发生时才复现
  （先把表撑到 2048 再 Clear，同一形态不再出现）。
- **判据**：`testConcurrentHashMap` 53 → 54 例
  （`WhatItCountsIsWhatItCanStillBeAskedFor`）。改前 4 副本×60 轮 15/18/12/15 轮失败，
  改后 4 副本×60 轮 0 轮；ASan 树 54/54、该用例 2 副本×20 轮零失败零报告。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4019** 例（+1）。

## 2026-11-12（续）：CThreadPoolExecutor —— 65 条问答逐条对上

- **真值机**：把 Android 80 ojluni 的 `java.util.concurrent.ThreadPoolExecutor.java`
  换包名（`and17.java.util.concurrent`）并补 `import java.util.concurrent.*`；
  唯一必须一起拷过来的是 `RejectedExecutionHandler`（它的方法签名里写着
  `java.util.concurrent.ThreadPoolExecutor`，不换包就编不过）。两个文件一次 javac 过。
- **只问单线程问得住的那一半**：构造参数拒绝、刚造出来的自述、三个 setter 的
  拒绝与接受、allowCoreThreadTimeOut 与 keepAlive 的互锁、execute/submit 的空任务、
  shutdown 之后的拒绝、prestart 的返回值、SynchronousQueue 上的第二次 execute。
  **不问** poolSize / activeCount / largestPoolSize / taskCount 在跑过任务之后的值
  ——那些随调度走，java 自己也只是说「可以看看，别拿它做决定」。
- **结果：65 条逐条相同，没抓到缺陷。** 这个类在 2026-10-23 那一轮（见本文件前面那条记录）已经对照出并修掉 4 处偏离，本轮是把「单线程可问得住」的那一面补成一张完整的表，再确认一遍。 值得记的两条问出来的事实：
  `setCorePoolSize(9)` 在 `maximumPoolSize=4` 的池上**答 9**（Android 的
  Android-changed：允许多于上限），`prestartCoreThread()` 在 core=0 的池上答 false。
- **一处名字差别（不是行为）**：java 抛 `RejectedExecutionException`，本树答
  `E_ILLEGAL_STATE_EXCEPTION`；用例里把两种名字算成同一种并写明。
- **变异 9 组**：8 组转红（构造的三个检查各一组、SetCorePoolSize 负数、
  SetMaximumPoolSize 两个条件、SetKeepAliveTime 负数、AllowCoreThreadTimeOut 与
  keepAlive 的互锁）。第 9 组（`Executors::NewFixedThreadPool` 的 nThreads<=0）
  **不属于用例的面**，不适用。补上「开着 allowCoreThreadTimeOut 时把时间设成 0」
  这一条之后，`SetKeepAliveTime` 那组从绿转红。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4020** 例（+1）。

## 2026-11-13：CExecutors —— 工厂造出来的池与手造的池对齐

- **真值机**：同一台 and17（Android 80 的 `Executors.java` 换包名 + 补
  `import java.util.concurrent.*`，再删掉一行只在注释里用到的
  `sun.security.util.SecurityConstants`）。
- **问到的三支**：`newFixedThreadPool`（0/-1/-5 被拒；1/2/7 造出来的 core/max/
  ka(ms)/ka(sec)/队列余量/acto/poolSize/taskCount）、`newCachedThreadPool`
  （core=0、max=2147483647、ka=60 秒、**队列余量 0**（SynchronousQueue））、
  `newSingleThreadExecutor`；外加一个手造的 `(2,2,0,LinkedBlockingQueue)` 作为
  「工厂 vs 手造」的对照。共 53 条。
- **结果：53 条逐条相同，没抓到缺陷。** 三支工厂的四个数与手造那支逐项一致 ——
  这就是「两边边界对齐」被钉住的那一处。
- **一处结构差别（不是行为）**：java 的 `newSingleThreadExecutor` 返回的是包装器
  `DelegatedExecutorService`，**根本问不到** core/max（强转还会 ClassCastException）；
  本树交回的就是池本身。所以这一支在表里只问 ExecutorService 那一面，另写一例
  `TheSingleThreadPoolSaysWhatItIsMadeOf` 记下本树多给的这一面（1/1/0/无界）。
- **变异 7 组，6 组转红**：fixed 的 max 多一、single 用 (2,2)、cached 的 core 改 2、
  cached 的时间改 30、cached 的队列换成 LinkedBlockingQueue、NewPool 用毫秒而不是秒。
  剩下那一组（去掉 `NewFixedThreadPool` 的 `nThreads <= 0`）是**等价变异**：
  底下 `CThreadPoolExecutor` 的构造器还查一次（`maximumPoolSize <= 0` / `corePoolSize < 0`），
  `NewFixedThreadPool(0)` 走到那里照样被拒 —— 「底下还有一层」这一类，
  与第四十八、四十九批那两处同族。
- **回归**：release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / **4022** 例（+2）。


**2026-11-13（B290：`IdentityHashMap` 的 null 键把「空位」当成「找到了」，已修）**：

- 走查对象：`libcore/src/como/util/IdentityHashMap.cpp`（709 行，`COM_PUBLIC`，
  此前**没有任何测试目录**）。
- 缺陷：`PlaceOf` 用 `mTable[at] == key` 判命中，而空位就是 `nullptr`，于是
  `PlaceOf(nullptr)` 在 0 号位为空时立刻答「找到」：`Put(nullptr, v)` 把值写进
  1 号位、键不写、`mCount` 不加。`size()` 答 0、`get(null)` 答得出 v、
  `entrySet` 里一对也没有；0 号位已被别人占住时又答「没有」。
- 真值：java 的 `IdentityHashMap` 允许 null 键（`NULL_KEY` 哨兵 +
  `maskNull`/`unmaskNull`），`put(null,v)` 是一对、`size()` 是 1。
- 改法：照 `HashSet::GetPRESENT` 的写法加进程级哨兵（真 `Object`，因为
  `Array<IInterface*>::Set` 会对元素加引用），`KeyAsStored`/`KeyAsAnswered`
  负责进出；`PlaceOf`/`Put`/`Remove` 用存下的键，`KeyAt` 回答时还原成 null，
  走法与 `GetHashCode`/`Equals` 改问原始槽位；`AnEntryIterator::Remove`
  原先「键为 null 就当槽位空了」一并改掉。
- 判据：新建 `test/libcore/como/util/identityhashmap`，6 例。**改前**：null 键
  那一例 5 处失败（size 0、pair 取不到、remove 后 containsKey 仍真）；其余 5 例
  改前改后都绿，它们守的是既有语义、不是这条缺陷的判据。**改后** 6/6。
- 两个自己踩过的坑：① identity 表必须用**同一个对象**去查，第一版用新装箱的
  整数查全答「没有」；② 键的生命周期要活到查询结束，不能 `key = nullptr` 之后
  再用新对象查。
- 回归：release 全套 251 二进制 / 250 passed / 0 failed / 8 skipped / **4049** 例
  （+6，也就是新增的那一个二进制）。

**2026-11-13（B292：CharsetEncoder/CharsetDecoder 状态机的 Java 差分，查净、只加判据）**：

- 方式：Java 探针 `/home/xilong/hd8t/tmp/jprobe/ChsTable.java`（36 行表）对
  `UTF-8`/`US-ASCII`/`UTF-16LE`/`UTF-16` 逐个问「一步 encode/decode 的结果种类、
  `length`、两侧位置、产出」，再按同一张表在 C++ 侧打印（临时探针，跑完即删）逐行对照。
- **三类差异，逐条查了 Android 源码，没有一条是迁移错误**：
  1. `averageBytesPerChar`：UTF-8 本树 2.0、桌面 JDK 1.1。Android 的
     `NativeConverter_getAveBytesPerChar` 就是 `(maxCharSize + minCharSize) / 2`
     （`libcore/luni/src/main/native/libcore_icu_NativeConverter.cpp`），本树与
     Android 相同。US-ASCII 1.0、UTF-16LE 2.0 两边一致。
  2. 出错/欠尾时的输入位置：本树把已经读过的坏字节也算进去（`ff` 答 inPos 1、
     `e4b8` 欠尾答 2），桌面 JDK 停在第一个坏字节之前（答 0）。Android 的
     `NativeConverter_decode` 用同一个增量回写（`*sourceOffset = mySource -
     uSource - *sourceOffset`），本树与 Android 相同。
  3. 一步解码「读得比交付得多」：本树给 ICU 的暂存区是 `2 * room` 个 UTF-16
     单元，而 `Char` 是**码点**（一个星平面字符 = 两个单元、一个 Char），于是
     小输出缓冲下会先把整段输入读完、把余下的字符留到下一步交付。桌面 JDK 的
     char 是 UTF-16 单元，位置停在它没转化的那个字节。
- **试过一处改动并回退（过程证据）**：把暂存区从 `2 * room` 改成 `room`（照
  Android 的房间数），三种位置读数立刻与桌面 JDK 一致；但既有用例
  `ACodePointAboveThePlaneComesOutWholeThroughSmallBuffers` 立刻红
  （`1d11e1d11e1d11e` 变空串）——一个 1 个 Char 的缓冲放不下两个 UTF-16 单元，
  星平面字符会永远 OVERFLOW。**`2 * room` 是「Char 是码点」这一设计的必然结果，
  不是它能被「对齐 JDK」改掉的地方**，已完整回退，重跑 43/43 全绿。
- 判据：`testCharsetCoder` 43 → **46 例**，三条各钉住一处刻意差异（Android 的
  average、先读后交的位置语义、坏字节之后的位置），注释里逐条写明 Android 源码
  出处与桌面 JDK 的答案。
- 回归：release 全套 251 二进制 / 250 passed / 0 failed / 8 skipped / **4052** 例。

**2026-11-13（B294：弱引用生命周期的契约与并发，查净、只加判据）**：

- 为什么挑它：`IWeakReference` 是 COMO 特有的对象生命周期机制（java 由 GC 保证），
  此前 `test/bug_hunting/util` 的 38 例里一条都不涉及；`Object::GetWeakReference`
  与 `IWeakReference::Resolve` 是全树共用的一条路，出问题就是 UAF。
- 先读实现：`AttemptIncStrong` 用 CAS 提升强引用，`curCount <= 0` 的分支不会让
  已经归零的对象复活（`INITIAL_STRONG_VALUE` 单独一支），`DecWeak` 在
  `OBJECT_LIFETIME_WEAK` 下于最后一个弱引用时销毁对象——与 Android libutils 同形。
- 判据 5 条（`testBugHuntUtil` 38 → **43** 例）：
  1. 解析出来的引用本身就是一份强引用：放开原来那一份之后对象仍可调用；
     放开解析引用之后 `Resolve` 恒为 null（连问两次）。
  2. 对象已经消失时连问 100 次全是 null。
  3. 50 轮 × 4 线程：反复 `Resolve` 期间主线程放掉最后一个强引用；解析到的对象
     必须可调用，结束时 `Resolve` 必为 null——这一条是 UAF 猎手。
  4. `OBJECT_LIFETIME_WEAK`：最后一个强引用之后仍可从弱引用复活；放掉最后一个
     弱引用才销毁。
  5. 问一个对象没有的接口：提升出来的那份引用原数还给对象（既不留住也不带走），
     之后问它有的接口仍然解析得到；`Resolve` 里那条 `Release()` 就是这处。
- 结果：release 5/5、aubsan 树 5/5 且零报告；**没有找到缺陷**。
- 回归：release 全套 251 二进制 / 250 passed / 0 failed / 8 skipped / **4057** 例。

**2026-11-13（B296：空 locale 让 `NumberFormatFactory` 段错误，已修；同族 8 处失败码一并接住）**：

- 怎么找到的：给 libcore 补了一次 `-Wunused-but-set-variable` 全扫（405 个 .cpp，42 条告警），
  其中一类是「ECode 收进变量却没人读」。逐个看过之后，`NumberFormat::GetInstance` 是能崩的那一处。
- 缺陷：`LocaleData::Get` 对空 locale 答 `E_NULL_POINTER_EXCEPTION` 且不写 `data`，那一行
  `ECode ecLD = LocaleData::Get(...)` 的答案被丢掉，下一句 `data->GetNumberPattern(...)` 解引用空指针。
  公开工厂 `NumberFormatFactory::GetNumberInstance(nullptr, fmt)` 一句即 rc=139（日志只有
  `LocaleData: locale == null`）；java 答 NullPointerException。
- 改前对照：临时用例只调这一句，**rc=139**；改后答 `E_NULL_POINTER_EXCEPTION`。
- 同族巡查：全树 8 处 `LocaleData::Get`，失败码全部被丢；其中 `DecimalFormatSymbols` /
  `DateFormatSymbols` / `Calendar` 的 void 初始化路径遇错还会读空数据。8 处一起改：ECode 路径
  `FAIL_RETURN`，void 路径遇错保持默认并返回。
- 判据：`testNumberFormat` 5 → 6 例（数值/百分比/货币三个工厂各问一次空 locale）；
  受影响的 9 个二进制（DecimalFormat/SimpleDateFormat/Calendar/Currency/Formatter/MessageFormat 等）
  全部保持原例数通过。
- 两个否掉的猜想（都查了 Android 源码，不是缺陷）：`GregorianCalendar` 的 `cutoverGap` 与
  `BaseCalendar` 的 `d4` 都是「赋了不用」——Android 的 `GregorianCalendar.java` 里 `cutoverGap`
  同样只赋值两次、从不读；`LocaleObjectCache::Get` 里被丢掉的 `normalizedKey` 也被两处补偿
  （`BaseLocale` 构造器自己归一化，`Key::Equals` 不分大小写），公开面无可观察差异。
- 回归：release 全套 251 二进制 / 250 passed / 0 failed / 8 skipped / **4058** 例。

**2026-11-13（B297：Currency 与 Locale 缓存的两处查净，只加判据）**：

- Currency：Java 真值 `/home/xilong/hd8t/tmp/jprobe/Cur1.java`（9 个代码、7 个 locale 的分数位与符号）。
  结构语义逐条相同：非法代码（`usd`/`US`/`USDD`/空串）答「没有」，`XXX` 的分数位是 -1，
  同代码两次拿到同一个对象，只有国家决定货币（语言/变体不影响），无国家或有国家无货币的
  locale 答「没有」，`en_US`/`de_DE`/`ja_JP` 的 `USD` 符号都是 `$`。
  **唯一差异是 `CLF`**（智利 Unidad de Fomento，java 17 答 4 位）：本树的 ICU 60 数据表里没有
  这个币种——是**数据版本**差异，不是语义差异，不修。判据：`testCurrency` 5 → **6 例**
  （KWD/BHD 3 位、EUR 2 位，此前只问过 USD/JPY/XXX）。
- Locale 缓存：`LocaleObjectCache::Get` 把 `NormalizeKey` 的结果算出来又丢掉，创建与缓存都用原键
  ——与 Android 的 `key = normalizeKey(key)` 逐行不同，但**没有可观察差异**，因为
  `BaseLocale` 构造器自己做了小写/标题/大写归一化，`Key::Equals` 又不分大小写（哈希也按小写算）。
  记档不改：若将来有人把 `Key::Equals` 改成区分大小写（像 JDK 那样），这一处就会变成缺陷。
- **对 B294 记录的更正**：`test/bug_hunting/lifecycle` 里原本已有 10 例（走 `RefBase::CreateWeak` /
  `AttemptIncStrong` 的内部面），B294 那 5 条走的是 `IWeakReference` 的**公共面**，并补了
  `OBJECT_LIFETIME_WEAK` 的复活与「问不存在的接口时引用原数归还」两条，属增量而非首覆盖。
- 回归：release 全套 251 二进制 / 250 passed / 0 failed / 8 skipped / **4059** 例。

**2026-11-13（B298：RandomAccessFile 的十四组边界差分，查净、补一条判据）**：

- 真值 `/home/xilong/hd8t/tmp/jprobe/Raf1.java`：越过末尾写（空洞补零）、越界读、`setLength`
  截断/扩长/负数、`skipBytes(-1)`/超长、`readFully` 短尾与到末尾、`write(int)`、只读模式写、
  打开目录、`seek(-1)`、关闭后再读。**十四条与 java 逐条相同**，其中两条容易漏：
  `setLength` 截断时**指针被夹到新长度**（java 的 `RandomAccessFile.setLength` 会 seek 回去），
  以及 `readFully` 读不满时**已经读到的那部分留在缓冲里、指针停在新末尾**。
- 四处**契约化差异**（`IRandomAccessFile.cdl` 明写，不是缺陷）：`skipBytes(-1)` 答
  `E_ILLEGAL_ARGUMENT_EXCEPTION` 而 java 答 0；只读写答 `E_ILLEGAL_STATE_EXCEPTION` 而 java 答
  IOException；`Seek(-1)`/`SetLength(-1)` 答 `E_ILLEGAL_ARGUMENT_EXCEPTION` 而 java 答 IOException；
  打开目录答 `E_IO_EXCEPTION` 而 java 答 FileNotFoundException（cdl 只承诺「打不开就是 IO」）。
- 判据：`testRandomAccessFile` 13 → **14 例**（越界写补零此前没有：空文件 seek(4) 写一个字节，
  长度 5、前四字节是 0；以及从 1 号位写三个字节，长度 4、0 号位是 0）。
- 回归：release 全套 251 二进制 / 250 passed / 0 failed / 8 skipped / **4060** 例。

**2026-11-13（B299：并发 soak 长跑，三个种子 × 4 分钟）**：

- 工具：`test/libcore/como/util/concurrent/soak` 的 `comoConcurrentSoak`（树里已有，不新建）。
  三个种子 `20261099` / `424242` / `555001`，各 `--duration 240s`；其中第一个跑满并留下完整汇总。
- 读数（seed 20261099，240 s）：208 轮、207732 次入队（lost 0）、203001 次累加（lost 0）、
  102720 次交接（lost 0）、`lost from maps` 0、`calls refused` 0、`walks disturbed` 0、
  `threads left running` 0，结束语 `nothing was lost`；RSS 17.6 → 20.2 MB 后持平，
  heap 的 alloc/free 同步增长，线程数 2 → 2。另两个种子跑到 73 s 时的进度读数同形（各项 lost 0，
  RSS 19.5 MB 级稳定）。
- **没做的**：`stressTest` 这棵树里没有构建（需要 `COMO_WITH_STRESS_TEST=enable` 重新 cmake）。
  重新配置会牵动 ZeroMQ 开关，风险大于本轮收益，留到专门的长跑批次（配 `runStressTest.sh`）。
  这不算长跑覆盖的替代品：soak 只压并发容器，压测还压 RPC/反射/组件创建。
- 回归：无代码改动（本批只跑与记档）。

**2026-11-13（B300：FieldPosition 的哈希与相等，查净、补一组绝对值判据）**：

- 真值 `/home/xilong/hd8t/tmp/jprobe/Fp1.java`：默认、小下标、**大下标**、负下标四组哈希，
  相等与不等，以及「按属性构造的 FieldPosition」的 `getField()` 与哈希。
- 逐条相同：`hash = field << 24 | begin << 16 | end` 且**按 32 位回绕**（field 0 / begin
  100000 / end 5 答 -2036334587，本树与 java 一字不差）；负下标答 -2；按属性构造答
  `getField() == -1`、哈希 -16777216；`equals` 按 field+begin+end 比较（属性是同一个对象时
  相等、两个不同对象时不等——本树也是按身份比属性，与 java 同）。
- **一处文字格式差异（记录，不改）**：`toString` 本树写
  `CFieldPosition[mField=0,mAttribute=null,mBeginIndex=0,mEndIndex=0]`，java 写
  `java.text.FieldPosition[field=0,attribute=null,beginIndex=0,endIndex=0]`——类名与成员名
  都不同，与 Calendar/StackTraceElement 的 `toString` 同族，属刻意保留的本地格式。
- 判据：`testFieldPosition` 13 → **14 例**（原先只比「同值同哈希、异值异哈希」，现在把四个
  绝对值写死，尤其是大下标那一组——C++ 里 `begin << 16` 越过 int 顶部是未定义行为，这一条
  正好把它钉住）。
- 回归：release 全套 251 二进制 / 250 passed / 0 failed / 8 skipped / **4061** 例。

**2026-11-13（B301：Formatter 的四十二组转换与拒绝，查净、补一张绝对值表）**：

- 真值 `/home/xilong/hd8t/tmp/jprobe/Fmt1.java`（`String.format(Locale.US, …)`）：39 组转换
  （宽度、精度、`-`/`0`/`+`/空格/`(`/`,`/`#` 六个旗标，`d x X o e E f g a s S b c % n`，
  参数下标 `%2$s %1$s`，`null` 的 `%s`/`%b`，int 两端）加三种拒绝。
- **42 条逐字相同**（含最容易偏的几条：`%a` 的 `0x1.8p0`、`%.3g` 的 `1.23e+03`、
  `%08.3f` 的 `-003.142`、`%(d` 的 `(42)`、`%g` 的 `1.00000e-05`）。
- 三种拒绝的名字一一对应：本树的 `E_ILLEGAL_FORMAT_CONVERSION_EXCEPTION`、
  `E_MISSING_FORMAT_ARGUMENT_EXCEPTION`、`E_UNKNOWN_FORMAT_CONVERSION_EXCEPTION` 就是 java 的
  `IllegalFormatConversionException` / `MissingFormatArgumentException` /
  `UnknownFormatConversionException`。
- 判据：`testFormatter` 22 → **24 例**（一张 39 行的绝对值表 + 三个拒绝的码）。数据相关的部分
  （本地化数字、月名）仍由上面既有的用例守，本表只用 `Locale.US` 问形状。
- 回归：release 全套 251 二进制 / 250 passed / 0 failed / 8 skipped / **4063** 例。

**2026-11-13（B302：ThreadLocal 的每线程隔离与初始值，补两条判据 + 变异验证）**：

- 发现的口子：`test/libcore/como/core/threadlocal` 的 5 例全是单线程（set/get/remove/两个
  local/metadata），而「每个线程一份」正是这个类的全部意义——用一个全局槽也能把 5 例做得全绿。
- 判据 5 → **7 例**：
  1. 四个线程各放一个数、栅栏放行后各自读回，必须是自己放的那个；主线程（没放过）读到的仍是空。
  2. 带 `InitialValue` 的槽：两个线程各问两次，每个线程两次拿到同一个对象、值都是 7，
     **`InitialValue` 一共只被调两次**（不是四次）。
- 变异验证（判据真的抓得住）：把 `Get`/`Set` 临时改成进程级单槽（`static AutoPtr<IInterface>`），
  两条判据立刻红（线程分别读到 101/101/101，而它们各自放的是 100/101/102/103）；
  还原后 7/7。
- **一条会踩的写法（记下来）**：`Thread` 的子类必须在 `Start()` 之前**显式调
  `Constructor()`**（`Thread()` 子类默认构造不会走 coclass 的 `Constructor`，`mGroup` 是空的，
  `Start()` 里的 `mGroup->Add(this)` 会拿空指针——表现是挂住或段错误，看起来像 ThreadLocal
  的问题）。既有 `core/threadgroup` 测试就是 `new WaitingThread()` 之后先
  `thread->Constructor(child, name, ...)` 再 `Start()`。`ThreadLocal` 的子类同样要显式
  `Constructor()`（它负责 `mThreadLocalHashCode`）。
- 回归：release 全套 251 二进制 / 250 passed / 0 failed / 8 skipped / **4065** 例。

**2026-11-13（B303~B307：日本帝国历整体走查——这个类在此之前一次也构造不出来）**：

- 起点：`CJapaneseImperialCalendar` 有 2395 行实现、有 `IJapaneseImperialCalendar.cdl`，却**没有测试目录**，
  而 `test/libcore/como/util/calendar` 里唯一提到它的一例是「造不出来也算过」（`if (SUCCEEDED(ec)) ... else EXPECT_EQ(nullptr, ...)`）。
  按「先问一句它到底能不能造出来」动手，一路撞出五处，前四处是**串在一条链上的**：
  资源读不到 → 年号解析不了 → 静态初始化崩 → 这个类永远是死的。
- **B303（`libcore/src/como/core/ClassLoader.cpp`）**：`GetSystemResourceAsStream` 是 `return nullptr;` 的桩，
  而它是全树通往 `calendars.properties` 的**唯一**入口（`CalendarSystem::GetCalendarProperties` → `LocalGregorianCalendar`
  → `CalendarSystem::ForName("japanese")`）。后果：`GetJapaneseImperialInstance` 永远答 `0x80000008`，
  那 2395 行**一行都没执行过**。修法：照 `TimeZoneDataFiles` 的既有约定在三个地方找 ——
  `$COMO_ROOT/libcore/resources/`、`$DATA_PATH/`、以及进程当前目录，找到就用 `CFileInputStream` 交回。
  改前对照：`ForName(japanese)` 答 NOERROR 且 system 为空、`GetJapaneseImperialInstance` 答 `0x80000008`；
  改后 system 与 calendar 都拿得到。
- **B304（`libcore/src/como/util/calendar/LocalGregorianCalendar.cpp:64`）**：`items.Trim();` ——
  `String::Trim()` **返回新串**，不是就地改，这一句等于什么都没做。资源里每个年号之间是 `;  \`（分号后两个空格再接续行
  反斜杠），Java 用 `nextToken().trim()` 把续行带来的空白去掉，这一边没去，于是切出来的键是 `"  name"`，
  打到 `Unknown key word:   name`、整个年号表解析失败。改法：`items = items.Trim();`。
  全树只有这一处丢弃 `Trim()` 的返回值（其余 `x = x.Trim()` 都是对的）。
- **B305（`libcore/inc/como/util/JapaneseImperialCalendar.h` + `.cpp`）**：三张表写成
  `static constexpr Integer MIN_VALUES[] = Ellipsis`，而 `StaticInitialize` 用
  `*const_cast<Integer*>(&LEAST_MAX_VALUES[ERA]) = ...` 往里写 —— 常量落在 `.rodata`，**一写就 SIGSEGV**
  （`StaticInitialize ← Constructor ← GetJapaneseImperialInstance`，`gdb` 栈就三行）。
  照 Java（`static int[]` + 静态初始化块）改成 `static Integer X[];` 并在 `.cpp` 里给初值，`const_cast` 一并去掉。
- **B306（同文件 `StaticInitialize`）**：算「最小的最大年」那段里，循环内又写了一次 `Integer year;`，
  **遮住了外面那个 `year = Integer.MAX_VALUE`**，最后 `LEAST_MAX_VALUES[YEAR] = year` 写的是外面的 MAX_VALUE；
  同一个循环还从 `i = 0` 起（Java 从 `i = 1` 起，跳过「明治以前」这个格里没有年份的条目）。
  症状是 `getMaximum(YEAR)` 与 `getLeastMaximum(YEAR)` 都答 **2147483647**（Java 答 292276976 与 14）。
  改法：内层改名 `transitionYear`、循环从 1 起。
- **B307（同文件 `GetActualMaximum` 的 `WEEK_OF_MONTH` 一支）**：条件写反了 ——
  Java 是 `if (!(date.getEra() == jd.getEra() && date.getYear() == jd.getYear()))` 才算「3/4/5 那一式」，
  这一边写成了 `if (same)`，于是**普通日期走 `getWeekNumber`、最后一年的日期反而走那一式**。
  症状：1970-01-01 的 `getActualMaximum(WEEK_OF_MONTH)` 答 4（Java 答 5）。
- 判据：新建 `test/libcore/como/util/japanesecalendar`（8 例）：能否造出来、1970-01-01 的全字段、
  四个年号交界日的前后一毫秒、年的上下界（14 / 约 2.92 亿）、一个月的周数（含交界月）、跨年号加一年与加一个月、
  严格模式对越界字段的拒绝、`clear` 之后字段回到「从时刻算」。
- **改前对照**：把 B306/B307 两处逻辑回退重编，恰好 `TheBoundsOfTheYearAreWorkedOutOfTheEras` 与
  `TheWeeksOfAMonthAreCountedAsAndroidCountsThem` 两例变红，其余照旧绿；恢复后 8/8。
  B303~B305 是「造不出来」级别，回退后第一例就红（或直接段错误）。
- **真值来源（可复用的捷径）**：本机 JDK 17 的 `Locale.forLanguageTag("ja-JP-u-ca-japanese")` 可以直接当真值机
  —— 只要日期在 **2019-05-01 之前**，它与 Android 8 的年号表逐值相同（Android 8 没有令和）。
  差分覆盖 15 个时刻 × （17 个字段 + 6 种上下界）+ 4 个起点 × 17 字段 × 6 个增量的加/滚 + 6 个取值的设置，
  共 3423 行；修完只余「因为 COMO 没有令和」的数据差别（ERA 上界 4 vs 5、`max(YEAR)` 差 30 年、
  Heisei 的 `amax(YEAR)`、以及 2019 这个 JDK 侧的交界年）。第二轮 217 行（非宽松校验、`getWeekYear`、
  `clear`/`isSet`）**逐条相同**。
- **一处记下来的版本差别（不是缺陷）**：`getActualMaximum(WEEK_OF_MONTH)` 在年号交界那几天，JDK 17 答 4、
  Android 8 的式子答 5 —— JDK 9 之后重写了这一支。COMO 与 Android 8 的式子逐字相同，所以判据按 5 写，
  并在用例注释里写明出处。
- 回归：release 全套 252 二进制 / 251 passed / 0 failed / 8 skipped / **4073** 例。

**2026-11-13（B308：Timer / TimerTask 的四态状态机与一次悬挂指针，补五条判据）**：

- 起点：`test/libcore/como/util/timer` 9 例全绿，但没有一条 Java 真值表；而 `TimerTask` 的三个布尔
  （`mCancelled` / `mDone` / `mOwner`）把 java 的四个状态（VIRGIN / SCHEDULED / EXECUTED / CANCELLED）
  压成了一个近似，`Timer::Cancel()` 还直接伸手改任务的状态。
- 真值机：`java.util.Timer` 本机 JDK 17 可直接当真值（探查脚本 `/home/xilong/hd8t/tmp/jic/Tm.java`、
  `Tm2.java`），拿到 19 条答案。**四处偏差**：
  1. **定时器取消之后，任务自己还能被取消**：java 答 `true`（任务的状态仍是 SCHEDULED，`Timer.cancel()`
     只清队列、不碰任务），这一边答 `false`（`Timer::Cancel` 先把每个任务的 `mCancelled` 置上了）。
  2. **定时器取消之后 `purge()` 答 0**：java 的队列已被清空；这一边任务还留在 `mTasks` 里且标着取消，
     答 1。同一条规矩的第三面：**一次性任务跑过之后 `purge()` 也答 0**（java 在跑之前就把它移出队列），
     这一边答 1。
  3. **`scheduledExecutionTime()` 对重复任务答的是「上一次跑的那个时刻」**，不是「下一次」：
     java 的式子是 `nextExecutionTime - period`（固定速率存负数周期，等价于减绝对周期）。
     实测 `period=400` 的任务跑过一次之后，java 答的是那次跑的时刻，这一边答的是下一次（整整差一个周期）；
     连「一次都没跑之前」那个怪答案（`首次时刻 - 周期`，落在过去）也一并对上。
  4. **生命周期**：`TimerTask::Cancel()` 去锁 `owner->mMutex`，而 `Timer` 析构之后这个指针没人清 ——
     `delete timer; task.Cancel();` 在 release 树上**直接挂死**（`rc=124`：锁一块已经释放的 mutex），
     在带 ASan 的树上就是 heap-use-after-free。
- 改法：把状态搬回 `TimerTask`（自己一把 `std::mutex` + `Integer mState` + 有符号周期 + `mRunning`），
  `Timer` 只管队列与唤醒；`Cancel()` 只清队列、`purge()` 只数队列里还标着取消的；一次性任务跑完即出队；
  运行中的任务**留在队列里并标 `mRunning`**（这样调用方在它跑的时候不会被骗着去释放它），
  `purge()` 跳过运行中的；跑完之后不再回插任何东西 —— 悬挂指针的根就没有了。
- 判据 9 → **14 例**：`ACancelledTimerLeavesWhatItsTasksHoldAlone`、`WhatRanOnceIsOutOfTheTimerAlready`、
  `TheTimeOfARepeatingTaskIsTheOneItRanLast`、`ATaskIsNotPutInAgainOnceItWasCancelledOrRan`、
  `ATaskOutlivesTheTimerItStoodIn`。
- **改前对照**（把三个文件换回 HEAD 重编）：前三条用例红（purge 答 1 而非 0、cancel 答 false 而非 true、
  重复任务的时刻差一个周期），`ATaskOutlivesTheTimerItStoodIn` **挂死（rc=124）**；
  `ATaskIsNotPutInAgainOnceItWasCancelledOrRan` 改前改后都绿（它守的是既有语义，不是这四条之一的判据）。
- **改了既有的一条断言（披露）**：`test/libcore/como/util/collections/main.cpp` 里 harmony 迁来的
  `WhatIsCancelledBeforeItRunsNeverRuns` 末尾写着「What a cancelled timer was holding is cancelled with it」，
  断言的正是第 1、2 条偏差，已按 java 改成「定时器不取消它的任务 / 取消之后没有东西可给 purge 取」。
- **并发再压一次**（`/home/xilong/hd8t/tmp/jic/tmconc2.cpp`，4 线程 × 50 任务 × 60 轮，调度/取消/purge 交叉）：
  三次各 90 秒上限都跑完、退出码 0，没有挂住也没有崩溃。**第一版的重写在这里翻过车**：运行时把任务从
  队列里摘掉、跑完再放回，给「cancel 之后立刻释放」留了一个回插悬垂指针的窗口；改成「运行中留队列 +
  `mRunning`」之后消失。
- **一个必须写下来的契约（代码里也写了）**：java 靠 GC 保活任务，这里靠调用方。所以「任务还在定时器里、
  或者正被它跑」时不能释放；`Purge()` 跳过运行中的任务，因此那一次可能答 0，必要时再问一次；
  最省心的办法是先 `Cancel()` 定时器（或让它析构，析构会 cancel 并 join），此后就没有东西在跑了。
- 回归：release 全套 252 二进制 / 251 passed / 0 failed / 8 skipped / **4078** 例。

**2026-11-13（B309：系统属性表的两处空壳，Clone 与 ToString）**：

- `libcore/src/como/core/System.cpp` 里 `PropertiesWithNonOverrideableDefaults::Clone` 与
  `::ToString` 原来是只有一句 `return NOERROR;` 的函数体 —— 答「办成了」而**一个字节都不写**，
  调用方拿到的是没被赋过值的 `*obj` / `str`（B124 记过这两处，当时没改是因为「ToString 要先有一种渲染」）。
- 现在这两个前提都有了：`Properties::CloneImpl(IProperties*)` 早就在（拷对子与默认值链），
  `Hashtable::ToString` 也早就在（java 那种 `{name=value, name=value}`，空表答 `{}`）——
  缺的只是把两个 override 接上去。本轮接上：
  - `Clone`：造一个同类对象、以同一条默认值链构造、`CloneImpl` 拷对子，最后按惯例
    `*obj = copy->Probe(iid)`（表有多个面、指针不同；直接转 `IInterface*` 会报 ambiguous base）；
  - `ToString`：转调 `Hashtable::ToString`。
- Java 真值（`/home/xilong/hd8t/tmp/jic/Props.java`）：`System.getProperties().clone()` 交出的是
  另一个对象、映射相同、从默认值链上取得到、**在副本上写入不影响原表**；`toString()` 是
  两花括号包起来的 `name=value` 列表，空表答 `{}`。这四条正是上面两条实现要满足的。
- **如实说明：这一处没有判据。** `ISystem` 上只有 `GetCurrentTimeMillis` 与 `GetNanoTime`，
  **没有 `getProperties()`**（java 有），`sProps` 也不从任何接口交出去 —— 也就是说这两个 override
  今天根本不可达，只能靠代码正确性保证。要给它判据，前提是先补上 `ISystem::GetProperties`
  （那是加 CDL 方法、要重生成元数据并全树重编的事，留待与「API 完整性」那一批一起做）。
- 回归：release 全套 252 二进制 / 251 passed / 0 failed / 8 skipped / 4078 例（本处改动不可达，
  数字不变；testSystem 7/7）。

**2026-11-13（B309 补记：这两处空壳现在有判据了——顺手补了一个可达入口）**：

- 上一段写着「没有判据，因为 `ISystem` 上没有 `getProperties()`」。本轮把入口补上：
  `System::GetProperties()`（C++ 静态函数，`class COM_PUBLIC System` 上，不动 CDL、不动元数据）
  交出 `sProps` 本身 —— 和 java 的 `System.getProperties()` 一样是**活的表**，不是副本。
  顺带用一句 `if (nullptr == sProps) StaticInitialize();` 兜住「宿主没跑运行时初始化」的情形，
  与既有两个 `GetProperty` 的写法一致。
- 判据（`test/libcore/como/core/system`，7 → **8 例**）`TheSettingsOfTheSystemAreHandedOutAsATableOneCanCopy`：
  1. 表交得出来，且 `como.io.tmpdir` 拿得到值；
  2. `CoreUtils::Clone(表, IID_IProperties)` 交出**另一个**对象；
  3. 副本里有同样的对子，而且**默认值链跟着来了**（`line.separator` 从链上取到）；
  4. 往副本里写不影响原表；
  5. `Object::ToString(表)` 是 java 那种两花括号包起来的 `name=value` 列表，且含 `como.io.tmpdir=/tmp`。
- **两次单独的改前对照**（都在同一棵树上重编 libcore）：
  - 只把 `Clone` 换回空壳 → 第 272 行 `ASSERT_NE(nullptr, cloned.Get())` 红；
  - 只把 `ToString` 换回空壳 → 第 294 行 `ASSERT_FALSE(text.IsNull())` 红。
- 一处**写错过的期望**（记下来）：我按 java 的习惯拿 `os.name` 当真值，而这一边的系统属性表里
  **没有** `os.name`（实际只有 `{user.home=, como.io.tmpdir=/tmp}`，其余靠不可覆盖的默认值链），
  第一条断言当场红。判据改成问表里真有的那一个。这也说明「java 有 xxx 属性」不等于「这一边也有」。
- 构建上的一处：`como/core/System.h` 不部署到 `bin/target/<配置>/inc`，测试要用它得在自己的
  `CMakeLists.txt` 里加 `${LIBCORE_DIR}/inc`（照新增的 japanesecalendar 目录的写法）。
- 回归：release 全套 252 二进制 / 251 passed / 0 failed / 8 skipped / **4079** 例（+1）。

**2026-11-13（B310：AttributedString 的差分测试撞出一处 use-after-free —— 已定位，未修）**：

- 做法：照前面几批的差分套路，给 `CAttributedString` 建真值机（`/home/xilong/hd8t/tmp/jic/AS.java`
  → `as.txt`，68 行：五个规格 × {run 结构、每个下标的属性与 run 边界、单属性视图}）。
  s0~s3 **逐行相同**，第 4 个规格（同一个 attribute 用两次：`A=x` 落在 [0,2) 与 [2,5)）时进程中止。
- 现场（release 树）：先一句 `IncStrong() called on 0x... after last strong ref`，随后
  `malloc(): unaligned tcache chunk detected`，rc=134。用带 ASan 的那棵树（`bin/target/<aubsan>/libcore.so`
  + `LD_PRELOAD=libasan`）跑同一个探针，拿到确定性的栈：
  - **use**：`AttributedString::AddAttributeRunData`（`AttributedString.cpp:700`，`mRunAttributes[i]->AddElement(attribute)`）
    → `Vector::AddElement`（`Vector.cpp:506`）→ `Array<IInterface*>::Set` → `AssignImpl<IInterface*, true>`
    对**已经释放**的 attribute 做 AddRef；
  - **free**：上一次 `~AttributedString` → `Array<IVector*>::~Array` → `CVector::~CVector` →
    `Vector::~Vector` → `Array<IInterface*>::~Array` → `DeleteImpl` → `AttributedCharacterIteratorAttribute::Release`。
  也就是说：**某个 AttributedString 析构时，把 attribute 多 Release 了一次**（计数降到 0），
  下一个 AttributedString 再 AddRef 它就是 UAF。`GetLANGUAGE()` 自己是对的（`REFCOUNT_ADD` 过）。
- 复现（都不需要测试工程）：
  `/home/xilong/hd8t/tmp/jic/asprobe.cpp`（差分探针，rls 与 ASan 都跑过）、`asone.cpp`（单规格）。
  关键点：**同一个 attribute 被 AddAttribute 两次**、且**多个 AttributedString 先后构造与析构**。
- **没有修的原因（如实）**：根因只在「谁多 Release 了一次」这一层被钉住，还没定位到具体那一行
  （候选是 `EnsureRunBreak` 里那段「复制旧 run 的向量 + 位移 + Set」与 `Vector::AddElement` 增长路径的
  组合）。改这一类引用计数必须先能逐处数清楚，靠猜改会引入更难查的问题，所以本轮只留证据、不动实现。
  下一步：在 `AddAttributeRunData` / `EnsureRunBreak` 上按「每次 AddRef/Release 各打一行」量一遍，
  或者把 attribute 换成自己 new 的一个（不共享静态单例）做对照，二分是「共享单例的计数」还是「向量复制的计数」。
- 顺带记下的另一处（接口面）：`IAttributedCharacterIterator` 在 CDL 里**没有声明**
  `: ICharacterIterator`，而 Java 的 `AttributedCharacterIterator` 是继承 `CharacterIterator` 的；
  实现类（`AttributedStringIterator`）明明 `COMO_INTERFACE_IMPL_3` 同时实现了两者，拿着
  `IAttributedCharacterIterator` 却走不了文本（`First`/`Next`/`SetIndex`/`GetBeginIndex` 都不在它上面），
  只能 `ICharacterIterator::Probe` 绕过去。改这一处要动 CDL 的继承、重生成元数据并全树重编，
  与本轮那两处「接口完整性」的活一起排。
- 回归：release 全套 252 二进制 / 251 passed / 0 failed / 8 skipped / 4079 例（本轮未改实现）。

**2026-11-13（补记：三批改动在 aubsan 树上复核，并给日本历的用例加了一道环境守卫）**：

- 到目前这一阶段改的三处（B303~B307 日本历、B308 Timer、B309 系统属性表）此前只在 release 树上验过。
  本轮把它们放到带 ASan+UBSan 的那棵树（`como.linux.x64.dbg.address-undefined`）重编并跑：
  `testTimer` 14/14、`testSystem` 8/8、`testJapaneseImperialCalendar` 8/8，**零 sanitizer 报告**。
- 期间撞到一处**我自己调用方式的问题**，值得记下来：第一次跑日本历那 8 例时有三例红
  （`HOUR_OF_DAY` 答 0、`ZONE_OFFSET` 答 0、年号交界日整体差九小时），看着像「两棵树行为不同」。
  真相是**没设 `DATA_PATH`** —— 时区库在 `data/misc/zoneinfo/current/tzdata`，没有它
  `TimeZone::GetTimeZone("Asia/Tokyo")` 退回 GMT，于是所有以东京本地时间写下的期望都差 9 小时。
  带上 `DATA_PATH` 之后 8/8。**判据本身写的是绝对时刻，所以它对这个环境很敏感。**
- 因此给日本历那 5 条依赖时区的用例加了一句守卫：先问 `Asia/Tokyo` 的 raw offset 是不是 32400000，
  不是就 `GTEST_SKIP` 并写明「the database of zones is not there (DATA_PATH)」。
  验证：带 `DATA_PATH` 8 passed；`env -u DATA_PATH` 时 3 passed / **5 skipped**（不再伪装成 3 条红）。
- 回归：release 全套见本段末尾（套件自己会设 `DATA_PATH`，所以仍是 8 例全跑）。
