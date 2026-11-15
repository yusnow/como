# COMO Libcore 并发正确性报告（第二阶段 · 优先级 5）

State: **Current**（第一批：aubsan 树 6 种子 × 120 s 的并发 soak；未复现 B59）

- 对象：HEAD `64ecbd26` + 本轮修复（工作区，未提交）
- 工具：`comoConcurrentSoak`（`test/libcore/como/util/concurrent/soak`）
- 判据：**`lost from maps`（put 成功却 get 不到）+ sanitizer 报告 + rc**，三者同时为零才算过

---

## 1. 本轮跑法

```bash
source build/envsetup.sh && como_linux_x64_aubsan
cd "$OUT_PATH"
export LD_LIBRARY_PATH="$BIN_PATH:$OUT_PATH:$OUT_PATH/system"
export ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0
for s in 20261099 20261013 20261018 424242 555001 90210; do
    ./test/libcore/como/util/concurrent/soak/comoConcurrentSoak \
        --duration 120s --threads 16 --seed $s
done
```

选择 aubsan 树而不是 release：B59 的崩溃形状是「表被放掉之后还有人读」，只有 ASan 能当场抓住；
release 树只能靠概率崩溃，噪声大。选择 16 线程：宿主机 24 核，16 条线程能把 CHM 的扩容与
CLQ 的回收同时压出来。

## 2. 结果

| 种子 | rc | `lost from maps` | ASan/UBSan 报告 | rounds |
|---|---:|---:|---:|---:|
| 20261099 | 0 | 0 | 0 | 70 |
| 20261013 | 0 | 0 | 0 | 71 |
| 20261018 | 0 | 0 | 0 | — |
| 424242 | 0 | 0 | 0 | — |
| 555001 | 0 | 0 | 0 | — |
| 90210 | 0 | 0 | 0 | — |

每个种子 120 秒、16 线程；日志里每 10 秒一行进度，其中 `queued`/`totals`/`met` 都是几十万次的量级
（例如 20261099 收尾时 `queued 193280 (lost 0)`、`totals 252227 (lost 0)`、`met 137120 (lost 0)`）。

## 2.1 第二批：8 个种子 × 150 秒

同一条命令、同样的树，换 8 个种子、每个 150 秒（`20261099 20261013 20261018 424242
555001 90210 777777 31337`）：

| 结果 | 数 |
|---|---:|
| rc=0 | 8 / 8 |
| `lost from maps` | 0 |
| ASan/UBSan 报告 | 0 |

两批合起来：**14 个种子、约 33 分钟**的并发 soak，一条不报。

## 2.2 第三批：20 个种子 × 120 秒（B59 的统计窗口）

同一棵树、同一条命令，种子 `1001..1020`：

| 结果 | 数 |
|---|---:|
| rc=0 | 20 / 20 |
| `lost from maps`（非零的行） | 0 |
| ASan/UBSan 报告 | 0 |

三批合起来：**34 个种子、约 74 分钟**的并发 soak（aubsan 树、16 线程），一条不报。

## 3. B59 的现状（如实）

B59 是 ConcurrentHashMap 的概率性 UAF（账本在 `docs/ai/known-issues.md`）。本轮：

- **没有复现**：6 个种子 × 120 秒全绿；
- 这与既有的记录一致：它是概率性的、与机器负载强相关；「601 秒零报告」也曾被判定为不可据此宣称修复；
- 因此**状态仍是「未闭环」**，本轮不给「已修」的结论，只把证据窗口从「5 种子 × 300 s（release）
  + 2 种子 × 300 s（aubsan）」扩到「再加 6 种子 × 120 s（aubsan，HEAD + 本轮修复）」。

要把 B59 判死，需要的是：在负载受控的机器上跑 **120 s × 20 个种子**（约 40 分钟）、
统计「零报告」的置信度；或者按 known-issues 里的「账本探针」把多减的那一笔反查出来。

## 4. 覆盖到 / 没覆盖到的

**这套 soak 覆盖**：ConcurrentHashMap 的 put/remove/get/扩容/树化/计数器、ConcurrentLinkedQueue 的
入队出队与回收、队列族的等待/唤醒、原子类的 CAS、锁的获取释放、走法（iterator）在并发下的行为。

**没覆盖**（第二阶段的缺口，按影响排序）：

1. **TSan 数据竞争**：`como.linux.x64.dbg.thread` 树目前只编了 1 个二进制
   （`testConcurrentHashMap`）。它跑起来必须 `setarch x86_64 -R`（否则启动即
   `ThreadSanitizer: unexpected memory mapping`），并且既有的 singleton 竞争是几十条噪声，
   要先有抑制表与「本模块新增竞争」的基线才能当门禁。
2. **调度扰动**：现有并发用例多数是「同时到达」。缺「错峰到达」「随机让出」「优先级反转」这类
   系统性扰动；`bug_hunting/monitor` 的 29 例是唯一在调度层面做过文章的。
3. **死锁**：判据只有「超时跑不完」。没有 wait-for 图或锁序检查。
4. **线程创建/销毁的极端频率**：`test/stress` 有（30 万条/轮量级），但它不进日常套件。


## 6. TSan 基线（第一批，16 个二进制）

`como_linux_x64_tsan` 树补编了 16 个并发测试，逐个在 `setarch x86_64 -R` 下跑
（`TSAN_OPTIONS=halt_on_error=0:log_path=...`）。**所有用例本身都通过**，退出码 66
只表示 TSan 记了竞争。

| 二进制 | 竞争报告数 | 用例 |
|---|---:|---:|
| testConcurrentHashMap | 892 | 55 |
| testSynchronousQueue | 246 | 17 |
| testConcurrentLinkedQueue | 118 | 37 |
| testLinkedTransferQueue | 91 | 18 |
| testExchanger | 55 | 11 |
| testPriorityBlockingQueue | 44 | 17 |
| testReentrantLock | 27 | 21 |
| testArrayBlockingQueue | 24 | 12 |
| testDelayQueue | 23 | 20 |
| testStampedLock | 22 | 16 |
| testLinkedBlockingDeque | 19 | 16 |
| testPhaser | 18 | 17 |
| testSemaphore | 17 | 18 |
| testCyclicBarrier | 16 | 9 |
| testCountDownLatch | 8 | 11 |
| testConcurrentSkipListMap | **0** | 3 |

合计 **1620 条**（另有一次全量的 1959 条，含重复计数的日志）。

### 6.1 报告压在哪些位置（全部 16 个二进制聚合）

| 次数 | 位置 | 性质 |
|---:|---|---|
| 264 | `libcore/src/como/core/NativeThread.cpp:170` | 线程入口读线程自己的字段 |
| 236 | `como/runtime/util/comoref.cpp:920` | 引用计数归零时 `delete mRefs` |
| 203 | `ConcurrentHashMap.h:60`（`Node : SyncObject` 那一行） | Node 的基类状态 |
| 185 + 88 + 74 | `SyncObject.cpp:30/32/33` | 监视器对象的构造/析构 |
| 97 | `ConcurrentHashMap.cpp:672` | 回收时 `REFCOUNT_RELEASE` |
| 69 / 57 / 41 | `NativeThread.cpp:1276/1253/909` | 线程表与世代号 |
| 46 + 34 | `NativeMutex.cpp:122/119` | 互斥量内部 |
| 36 + 18 | `SynchronousQueue.cpp:287/63` | 等待队列 `mWaiting` |

### 6.2 唯一看清了形状的一处（与 B288 同族）

`testConcurrentHashMap.PutsFromManyThreadsAtOnce` 里有这样一对访问：

```text
读：Array<Node*>::operator=  ← ConcurrentHashMap::ReadTheNextTable()   (:1337)
写：Array<Node*>::operator=  ← PutTableIn()                            (:1206)
                                 ↑ ConcurrentHashMap::PutTheNextTableIn (:1346)
                                 ↑ Transfer                             (:2388)
```

`Array` 是 `mData + mSize` 两条腿，`mNextTable` 在扩容线程与帮忙扩容的线程之间
用一次**普通结构赋值**交接：读者可能拿到「旧指针 + 新长度」或「新指针 + 旧长度」。
这与 B288（Array 句柄不可跨线程读写）是同一件事，只是这里具体到扩容交接。
**这一处没有任何用例能判**（x86 上两条腿各 8 字节、结构赋值多是两次 mov），
所以记在报告里，不当作已修。

### 6.3 结论与门禁怎么建

- TSan 现在**能用**：16 个二进制都能跑完、用例全过，`testConcurrentSkipListMap` 零报告
  说明抑制表之外也有干净的实现；
- 但 1620 条报告里**绝大多数是运行时层的引用计数、线程表与监视器**（合计约 900 条），
  它们是既有设计（同一把监视器下的非原子字段）与 TSan 的可见性之间的差，
  不是这一轮能清的；
- 因此门禁只能是「**每个二进制的报告数不超过基线**」，而不是「零报告」。
  基线就是上面那张表；下一批修掉一处就把那个数调低一格。
- 值得优先看的三个容器侧位置：`CHM.cpp:672`（回收时释放引用）、
  `SynchronousQueue.cpp:63/287`（等待队列的遍历与增删）、`CHM` 的扩容交接（§6.2）。


### 6.4 两处容器位置查过了：一处是 TSan 的账，一处是运行时

**`SynchronousQueue.cpp:61/63`（18 + 36 条）**：报告的两侧都写着「持有同一把
`mutexes: write M1103`」——读是 `WhoIsWaiting` 里的 `vector::size()`，写是
`Meet` 里的 `push_back` 引起的重新分配；读代码，`WhoIsWaiting` 只有**一个**调用点
（`Meet:105`），就在 `std::unique_lock<std::mutex> guard(mMutex)` 之后，`push_back`
也在同一把锁里。把同样的形状（一把 `std::mutex` + 一个 `vector<Waiter*>` +
一个 `condition_variable`，一条线程 push 一条 size）单独编成 30 行程序跑 TSan，
**零报告**。所以这一处要么是 TSan 在
`calloc` + placement-new 出来的对象里跟踪 `std::mutex` 的账，要么是更细的时序；
**没有可判的现象，不动它**。

**`ConcurrentHashMap.cpp:672`（97 条）**：`TakeBack` 里回收时对每个到期的 Node 做
`REFCOUNT_RELEASE`，另一侧是 `comoref.cpp:920` 在强计数归零时 `delete mRefs`。
这与 B59（回收与读者的窗口）同一族，本轮没有把它判成新缺陷：报告里看不到
「读者还在用」的证据，只是计数与删除的时序重叠。

**结论**：这两处都不在「读代码能定性」的范围内，记档；要判需要「一条线程释放、
另一条线程正在读同一 Node」的确定性装置（B59 的账本探针那条路）。

## 5. 建议的下一步

1. 给 TSan 树补编 `util/concurrent` + `rpc` 约 30 个二进制，先跑一次把「新增竞争」计数出来；
2. B59 按 §3 的 20 种子统计窗口做一次；如果仍为零报告，把结论写成「在 N 个种子 × 120 s 的
   aubsan 窗口内不可复现」，而不是「已修」；
3. 给 `SynchronousQueue`/`LinkedTransferQueue`/`Exchanger` 补「错峰到达」用例（这三个类的
   语义就是「谁来接、谁先到」，同时到达测不出来）。

## 7. TSan 扩面（第二批，11 个二进制）

上一批把 16 个并发容器补进了 tsan 树；这一批补的是**跨线程用的类**：管道流、文件/套接字
通道、集合、Scanner、Formatter、StringBuilder、Class。

| 二进制 | 报告 | 备注 |
|---|---:|---|
| testPiped | 23 | 17 data race + **3 double lock** + **3 lock-order-inversion** |
| testCollections | 2 | 1 double lock（`Timer::Cancel`）+ 1 data race |
| testHashMap | **0** | 整二进制跑被 OOM killer 杀掉（TSan 内存放大），改为**24 个用例逐个跑**，全部 rc=0、0 报告 |
| testFileChannel / testSocketChannel / testScanner / testArrayList / testDataView / testFormatter / testStringBuilder / testClass | **0** | 用例全过 |

### 7.1 位置分解（testPiped 的 23 条）

| 次数 | 位置 | 判断 |
|---:|---|---|
| 6 | `NativeThread.cpp:1253` | 运行时线程表（既有） |
| 6 + 2 | `NativeMutex.cpp:122 / :119` | 运行时互斥量（既有） |
| 2 + 2 | `PipedInputStream.cpp:150 / :366` | 两处都是 `mWakers.wait_for(held, …)`，**读代码在锁内** |
| 1 + 1 | `PipedReader.cpp:154 / :295` | 同上 |
| 2 | `ThreadPoolZmqActor.cpp:798` | 运行时线程池（既有） |

### 7.2 唯一值得跟的新信号：`Timer::Cancel` 的双锁

`testCollections` 的 `WhatIsNotATaskOrNotADelayIsRefused` 单独跑也能复现（不是跨用例的
栈地址复用）：

```text
WARNING: ThreadSanitizer: double lock of a mutex
  #3 std::lock_guard<std::mutex>::lock_guard
  #4 como::util::Timer::Cancel()   Timer.cpp:199
  #5 ... TestBody()
  Mutex M1148 created at:
  #4 como::util::Timer::PutIn()    Timer.cpp:94
  #5 como::util::Timer::Schedule() Timer.cpp:55
```

读代码（`PutIn` 的 `lock_guard` 是作用域内的、`Cancel` 只有一个 `lock_guard`、`Run` 用
`unique_lock`）看不出同一线程两次加锁的路径；而 `std::mutex` 双锁会死锁，这条用例却
跑完了。

**判定：TSan 的记账，不是真双锁。** 做法是把这条用例缩成 10 行独立程序
（`/home/xilong/hd8t/tmp/timerprobe/`，只 `#include` 两个头、直接链 tsan 树的构件），
二分到「**只调一次 `Schedule` 也会报**」：

```cpp
Timer timer;  Task task;
timer.Schedule(&task, 50);      // 就这一句
```

而报告里两侧的栈**都是同一处** `Timer::PutIn` (Timer.cpp:94)：一侧是主线程真的在锁，
另一侧是 `mWaking.notify_one()` 之后被唤醒的**定时器线程**在 `Run()` 里 `unique_lock`。
TSan 把这个新线程的加锁记在了创建它的线程（main）头上 —— 于是看起来像双锁。

**决定性判据**：如果主线程在 `Schedule` 返回后仍持有 `mMutex`，紧接着的
`timer.Cancel()`（它要锁同一把）必然死锁；实测 `Cancel` 正常返回（变体 b）。

所以这一条**不是缺陷**，是一条「TSan 不认 `std::thread` 起的线程」的假报告 —— 记在这里，
以后再看到 `Timer`/`std::thread` 组合的 double lock 不必重查。

### 7.3 三条 lock-order-inversion

同一批里还有 3 条锁序倒置（`mMutex` 与 `mWakers` 所在的两把锁之间）。管道流的读侧与写侧
本来就各持一把锁再等对方，这正是死锁的形状；用例没死锁说明实际路径还没走到那个交错。
**记档**：要判得构造「两侧同时等对方」的用例（比如读侧持锁等写、写侧持锁等读，且两侧
都只等 1 秒就重试 —— 现有实现的重试设计把死锁变成了慢，这也是它至今没炸的原因）。

### 7.4 这一批的做法（可复用）

```bash
como_linux_x64_tsan && cd $OUT_PATH && make -j20 <targets>
TSAN_OPTIONS=halt_on_error=0:log_path=/tmp/tsan-<name> setarch x86_64 -R ./test/...
```
`setarch -R` 必须有（否则 `unexpected memory mapping`）。

内存吃紧的二进制（`testHashMap` 整跑在 15 GB 机器上也会被 OOM killer 杀掉，rc=137）
要**按用例分批**跑：先 `--gtest_list_tests` 取名字，再逐个
`--gtest_filter=<Suite>.<Name>` 跑一遍并把每个 `log_path` 分开。`testHashMap` 就是这样
测完的：24 个用例、24 次运行、全部 rc=0、0 条报告 —— 它原来那「2 条」是被杀之前的部分
输出，不是它的账。

### 7.5 顺带发现的假失败（记档，免得以后重查）

跑全套时 `bug_hunting/zeromq/testBugHuntZeroMQ` 的
`ASocketThatAskedAndWasNeverAnsweredGivesEverythingBack` 失败过一次：

```text
open before 30 (eventfd 5), after 35 (eventfd 7)
Expected: (afterEventfds) <= (beforeEventfds + 1), actual: 7 vs 6
eight sockets have been closed and their mailboxes are still here
```

同一二进制单独跑 3/3 通过，紧接的第二遍全套 0 失败 —— 是**假失败**：那条用例数
`/proc/self/fd` 里的 eventfd，而关闭 socket 后的邮箱清理是另一条线程在做，数的时候
还没收干净。

要修得让判据等一个确定的点（例如把「邮箱已经没了」做成可查询的状态），而不是靠
「数一遍 fd」；本轮只记档，不改那条用例 —— 它守的是「关掉的东西要还回来」，改弱了
就失去意义。
