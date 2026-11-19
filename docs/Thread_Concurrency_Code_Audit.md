# COMO 线程与并发源码审计报告

State: **Current**

- 对象：HEAD + 本轮修复（工作区，未提交）
- 范围：libcore 的基础线程体系、锁与条件、线程池/Future/执行器、并发容器与原子类
- 结论：确认并修复 3 处缺陷；全量回归 25 二进制 / 465 例零失败

---

## 1. 审计范围与清单

按「源码 ↔ 对应测试」两条腿建立清单，逐类走读。四类对象：

| 类别 | 源码位置（代表） | 对应测试 |
|---|---|---|
| 基础线程体系 | `libcore/src/como/core/Thread.cpp`、`NativeThread.cpp`、`ThreadGroup` | `test/libcore/como/core/thread/client`（`testThreadCli`，22 例） |
| 锁与条件 | `libcore/src/como/util/concurrent/locks/`（`LockSupport`、`ReentrantLock`、`ReentrantReadWriteLock`、`StampedLock`） | `testReentrantLock`、`testReadWriteLock`、`testStampedLock` |
| 线程池 / Future / 执行器 | `libcore/src/como/util/concurrent/`（executor 一族）、`Executors` | `testExecutor` |
| 并发容器与原子类 | `ConcurrentHashMap`、`ConcurrentLinkedQueue`、`PriorityBlockingQueue`、各 `BlockingQueue`、`atomic/*` | `testConcurrentHashMap`、`testPriorityBlockingQueue`、`testArrayBlockingQueue`、`testAtomic*` 等 |

审计落点：线程对象的「建 / 起 / 打断 / 收」四段生命周期、锁与条件变量的等待/唤醒次序、执行器对任务与 Future 的发布/回收、并发容器在「照集合造 / 批量出队 / 走法 remove」这类边界的回答。确认缺陷一律带「改前对照 + 补测试」再落。

## 2. 确认并修复的缺陷

### #1 `Thread::IsInterrupted` / `NativeInterrupt`：把可能为空的 `NativeThread*` 交给锁

- 位置：`libcore/src/como/core/Thread.cpp`（`IsInterrupted` 约 :507，`NativeInterrupt` 约 :1070）
- 形状：两处都先 `NativeThread* self = NativeThread::Current();`，然后**无条件** `NativeMutex::AutoLock lock(self, *Locks::sThreadListLock);`。`NativeThread::Current()` 在调用者不是本运行时的线程（运行时未起、或正在收尾不再收新线程）时返回 **nullptr**。这个 null 一路流进 `AutoLock → ExclusiveLock → IsExclusiveHeld → SafeGetTid`，`SafeGetTid(nullptr)` 退成裸 `GetTid()` —— 锁的持有者/递归账被记到一个「不属于任何受管线程」的身份上，而不是 `self->GetTid()`；`NativeInterrupt` 更把同一个 null 交给 `thread->Interrupt(self) → NotifyLocked(self) → Signal(self)`。整套锁/条件机制的前提是「持锁者是一个带 `NativeThread*` 的受管线程」，这里把那个前提打破了。
- 改法：加 `if (nullptr != self)` 护住拿锁的那条路；非受管线程那条路落回 `mInterruptedPending`（易失的待定标志，读与写都不需要锁）——`IsInterrupted` 读它，`NativeInterrupt` 写它，与 `Interrupted()` 的回答一致。
- 判据：**没有单独用例**。`NativeThread::Current() == nullptr` 只能在「外来线程」或「运行时正在收尾」时出现，测试进程里的调用者都是受管线程，走到的一直是非空那支。既有的 `WhatJavaAnswersForTheseThreadQuestions` 守的是非空那支（NEW 线程被打断后 `IsInterrupted` 答真）。这一处按「输入检查不完整就修」改，文档如实写明没有回归用例。

### #2 `LockSupport::Park`：无时间的 park 根本没在等（自旋）

- 位置：`libcore/src/como/util/concurrent/locks/LockSupport.cpp`（`Park`）；新增 `Thread::ParkWithoutATime()`（`Thread.h` / `Thread.cpp`）
- 形状：`LockSupport::Park` 原来调 `t->ParkFor(0ll)`。带时间的 park 拿到「没有纳秒」时，回答的是「没有可等的、当场回来」；于是**无时间的 park 一步都不等**，一个建立在 park/unpark 之上的算法（`ConcurrentHashMap` 的 `TreeBin` 是一个）就退化成「锁被持有多久就空转多久」的忙循环。
- 改法：给 `Thread` 补一个 `ParkWithoutATime()` —— 走 `mLock` 的**无时间 `Wait()`**（monitor 自己的无时间等待，等别人来唤醒），保留 park 状态机与 permit 记账原样；`LockSupport::Park` 改调它。附带把 `LockSupport.h` 的 `class LockSupport` 补上 `COM_PUBLIC`、并把它登记进头文件部署（`libcore/inc/como/util/CMakeLists.txt`），release 树 hidden 符号下测试才链得到。
- 判据：`testThreadCli` 新增 `AParkWithoutATimeIsWaitedOutUntilSomebodyUnparks` —— 一条线程 park 后 2 秒内没人 unpark 必须仍停着（旧代码的忙循环在这窗口会转几万圈），发 unpark 后才回来。旧实现过不了这一句。

### #14 `PriorityBlockingQueue::DrainTo`：被拒绝的元素丢了

- 位置：`libcore/src/como/util/concurrent/PriorityBlockingQueue.cpp`（`DrainTo` 约 :379）
- 形状：`DrainTo` 先 `take` 出队头、**再**问集合 `c->Add(head)`；集合不接（返回非 NOERROR）时直接 `return ec`，队头已经离开堆、没人把它放回去 —— 队列凭空少一个。java 的 `drainTo` 是「先 `add` 后出队」，集合不接元素就还在队列里。
- 改法：集合不接时把 `head` 放回堆（`mHeap.push_back(head)` + `SiftUp`，与 `LetIn` 同一趟走法；放回失败再 `pop_back` 兜底），然后才交回错误码。注释放开锁调 `c->Add` 是有意为之（「一个队列倒进另一个又倒回来的」场景不能在持锁时问），放回发生在重新持锁之后。
- 判据：`testPriorityBlockingQueue` 新增 `ADrainThatIsRefusedLeavesWhatWasInIt` —— 用一个 `GetIterator` 答 `E_UNSUPPORTED_OPERATION_EXCEPTION` 的拒绝集合去 `DrainTo`，期望 `E_UNSUPPORTED_OPERATION_EXCEPTION` 且 size 仍为 3、之后 `take` 按 1,2,3 出齐。旧实现走到这里 size 只剩 2。

## 3. 补充的测试

| 测试文件 | 新增用例 | 用例数（改后） |
|---|---|---|
| `test/libcore/como/core/thread/client/main.cpp` | `ThreadTest.AParkWithoutATimeIsWaitedOutUntilSomebodyUnparks` | 22 |
| `test/libcore/como/util/concurrent/priorityblockingqueue/main.cpp` | `PriorityBlockingQueueTest.ADrainThatIsRefusedLeavesWhatWasInIt` | 18 |

#1 无单独用例（见 §2#1）；顺手清掉了 `ARemoveAsksEqualsNotTheOrder` 里几行遗留的 `fprintf(stderr, "DEBUG: ...")`。

## 4. 验证

### 4.1 全量回归

```text
Test binaries : 25
  Passed      : 25
  Failed      : 0
  Skipped     : 1
Total cases   : 465 (failed 0)
```

- 目标树：`como_linux_x64`（release）
- 跑法：`./tools/runAllTests.sh -s -o /home/xilong/hd8t/tmp/suite-thread-audit`
- 跳过的那 1 个是 rpc 段（`servicemanager is not built`），与本次改动无关。
- 受影响的 `testThreadCli`（22/22）与 `testPriorityBlockingQueue`（18/18）都在内，零失败。

### 4.2 变异验证（测试有没有牙）

两条新增用例都按「旧实现过不了」写成：把 #2 改回 `ParkFor(0ll)`、把 #14 新增的「放回」那两行（`push_back` + `SiftUp`）摘掉，对应用例即转红（#2 在 2 秒窗口内报「park 没在等」，#14 报「size 只剩 2」）。#1 因无可触发的判据路径（见 §2#1），没有变异点可验，如实留档。

### 4.3 压力与 TSan（如实）

- **压力**：C++ 侧 `test/stress`（`stressTest` 二进制）本轮未构建（`COMO_WITH_STRESS_TEST` 未开），没有对它单独跑；本次以全量回归（含全部并发二进制）为压力门禁。既有的并发 soak（`comoConcurrentSoak`，覆盖 CHM/CLQ 与队列族等待唤醒）与这三处缺陷是不同对象，不拿它给这三处背书。
- **TSan**：本机当前只有 `como.linux.x64.rls` 与 `como.linux.x64.dbg` 两棵树，**没有 tsan 树**（`como.linux.x64.dbg.thread` 未构建），故本轮未对这三处跑 TSan。既有的 TSan 基线见 `docs/Libcore_Concurrency_Test_Report.md` §6/§7（`testPriorityBlockingQueue` 44 条、其余并发容器各一份基线），它覆盖的是容器层的既有记账噪声，不是这三处修复；要补 TSan 门禁得先建 tsan 树，不在本批。

## 5. 未覆盖与限制

1. **#1 无回归用例**：`NativeThread::Current() == nullptr` 的路径在测试进程内不可达（外来线程 / 运行时收尾），改的是「输入检查不完整」，判据真空已披露。
2. **`LockSupport::Park` 只验了「确实在等」**：unpark 后线程回来这一半被 `parked->Join(10000)` 兜住，但「permit 预置（先 unpark 后 park 应直接通过）」等状态机细节由既有用例覆盖，本批没再扩。
3. **`DrainTo` 只验了「放回」**：`SiftUp` 失败再 `pop_back` 的兜底分支没有专门用例（拒绝集合场景走不到堆放回失败那一步）。
4. **TSan / 压力**：见 §4.3，未在本批对这三处做。

## 6. 结论

- 四类对象（线程体系 / 锁与条件 / 执行器 / 并发容器与原子类）已逐类走读并建立清单；
- 确认 3 处缺陷并修复：`Thread::IsInterrupted`/`NativeInterrupt` 的空 self 交给锁（#1）、`LockSupport::Park` 的无时间 park 自旋（#2）、`PriorityBlockingQueue::DrainTo` 被拒元素丢失（#14）；
- 补 2 条用例（#2、#14），#1 如实记为无判据；
- 全量回归 25 二进制 / 465 例零失败；变异验证对两条有判据的修复成立；
- TSan 与独立压力树未建，作为下一批的门禁补项，不做「已验」的宣称。
