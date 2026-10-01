# memory-and-concurrency.md —— 所有权、线程、锁

State: **Current**。

---

## 1. Runtime 内部用什么同步设施

```text
Runtime（comort.so）内部：原生 pthread（pthread_mutex_t / pthread_cond_t）、Mutex（util/mutex.h）、
                         以及通道相关的固定槽线程池。
应用能用的 Thread / SyncObject / Monitor 语义：在 libcore 里，落在 NativeThread / NativeMonitor 上。
```

两者**不是同一套东西**，别混。`Threading/Monitor` 的实现细节见 `libcore.md`。

### 1.1 三个线程池 / 池（名字很容易混）

| 名字 | 位置 | 谁用 | 备注 |
|---|---|---|---|
| `ThreadPoolChannelInvoke`（TPCI） | `rpc/ThreadPoolChannelInvoke.*` | CProxy：**声明了超时**的调用 | 固定槽位的 vector<AutoPtr<Worker>>；worker 由槽持有引用（曾经由 AddTask 的一个 `delete` 造成还在跑的任务被放掉） |
| `ThreadPoolZmqActor`（TPZA） | `rpc/ZeroMQ/ThreadPoolZmqActor.*` | ZMQ 服务端（每个 worker 一份 REP socket）+ 它的管理者线程 | 静态单例必须是裸指针且永不析构（见 §4） |
| dispatcher / connection 池 | `rpc/dbus/` | DBus 通道 | `ComoConfig::DBUS_CLIENT_CONNECTION_MAX_NUM`（10→20）是并发上限之一 |

```text
Invariant:  凡是 pthread_cond_timedwait 的地方，条件变量的时钟必须与 deadline 的时钟一致。
Violation:  deadline 用 CLOCK_MONOTONIC 算，而 pthread_cond 是 PTHREAD_COND_INITIALIZER（默认 CLOCK_REALTIME）
            → MONOTONIC 的 deadline 在 REALTIME 时钟上永远已经过去 → timedwait 立刻 ETIMEDOUT → 忙转。
             而且即使时钟对了，「超时后回到同一个已过期的 deadline 上继续等」也会把整个「等 5 分钟然后走一遍列表」的循环变成空转。
Fix:        构造 Worker / 池时 pthread_condattr_setclock(&attr, CLOCK_MONOTONIC)（必须在任何 pthread_create 之前）；
            等待循环里 timedwait 返回非 0 时 break 出来真的去走列表。
当前状态:   ThreadPoolZmqActor.cpp / ThreadPoolChannelInvoke.cpp 里都有 setclock（已在树中）。
证据:       10 秒的独立对照：MONOTONIC deadline + 默认 cond = 等 0.000 s；REALTIME deadline + 默认 cond = 等 2.000 s；
            MONOTONIC deadline + 设置了时钟的 cond = 等 2.000 s。
```

## 2. 线程身份：三条不要相信的东西

```text
Bug pattern   用一把不可能失败的理解去判断「这个线程还在不在」
① pthread_self() 会被复用（独立 glibc 实验：300 条线程拿到同一个值）→ `mPthreadSelf != pthread_self()` 拦不住复用栈的残留指针
② 线程号只有 16 位，会被后来者拿到 → 拿着号去查，查出的是别人的线程（可能正是你自己的号）
③ TSD/TLS 在线程退出时会被 glibc 清掉（即使析构函数又写了回去）→ 「TSD 里有上一任的残留」这个猜测不成立

Fix:  「号 + 世代」打包成一个 token：NativeThreadList::mIdGeneration（每号一个计数），
      AllocThreadId 返回「号 | 世代<<16」；NativeThread 记住自己的 mTls32.mThreadToken；
      查 monitor 的主人是否还在时用 FindThreadByToken（号与世代都对才算）。
Test: test/bug_hunting/monitor（一条线程持锁不还就走；随后连起 8 条「占着号不动」的线程，让 2 号被后来的线程拿走）
```

## 3. Monitor 的持有者模型（libcore）

```text
Invariant:  监视器只记「上一个主人写下的一句话」，不记主人本身。
            需要答复「主人还在不在」时，去问 NativeThreadList，绝不为此解引用 owner 指针。
Violation:  NativeMonitor::Lock 的孤儿分支（等待满 kOrphanCheckAfterMs = 3000 ms 才走）读 owner->GetThreadId()；
            Unlock 的 FailedUnlock 诊断读 owner->GetThreadId() + owner->ShortDump()；trace 读 mOwner->GetTid()。
Reason:     线程一死，这些就是 heap-use-after-free —— 主人线程走的时候没有任何人去清理 mOwner。
Fix:        mOwnerToken（写 owner 的同时写下）；OwnedBy(self)（指针与 token 都对才算自己的）；
            FailedUnlock 按 token 在 thread list 里查，查不到就说 "a thread that is gone"。
残留一处:  Install 里 CHECK(... || mOwner->IsSuspended()) 仍会解引用 owner —— 那是 inflate 的契约
            （owner 只能是 self 或已被挂起的活线程），故意未动。
```

## 4. 静态期：初始化顺序与析构顺序

```text
Bug pattern   静态初始化期的动态初始化顺序
Root cause    AutoPtr<TPZA_Executor> TPZA_Executor::sInstance = nullptr; 是动态初始化；
              另一个 TU 的全局对象（Remote 工厂）在 main() 之前就索取实例（那时指针还是 null → 建了池 #1）；
              之后本 TU 的初始化把指针写回 null → 从那时起所有人拿到池 #2，池 #1 成为孤儿
Why missed    症状是「线程还在跑 / CoStopAll 停不干净 / 退出期 UAF」这类看起来毫不相干的现象；
              而且池 #1 与池 #2 共用静态的 pthreadCond / signal_ 与同一个静态 mWorkerList
Fix           裸指针（零初始化、永远不会写到）+ 永不析构；顺便改成 REFCOUNT_ADD/REFCOUNT_RELEASE
同类          要在静态析构期做事，唯一靠谱的位置是「同一 TU 内、声明在被测静态量之后」的守卫对象
              （ThreadPoolZmqActor::sStopTheThreads 就是这么写的）；atexit 处理器在库静态析构之前就跑完了
Test          确定性计数：每个进程里池构造函数的次数（2 → 1）；退出期 /proc/self/task 里还剩的线程数（11 → 9）
```

## 5. `CoStopAll`

`comorpc.cpp` 的 `CoStopAll()` 逐个询问每一个池，不 early return。

```text
History:  曾经先只判 dbus 池并在它为 null 时提前返回 —— 而每个池都是惰性创建的，
          因此在一个只用 ZeroMQ 的进程里（包括所有开过通道的测试二进制）整个 TPZA 池都被跳过了；
          再往下，TPZA / TPCI 两个 StopAll 又没有判空 → 没有 ZMQ 池的进程反而解引用空指针。
Test:     test/bug_hunting/zeromq 的 EveryThreadIsStoppedWhenEverythingIsToldToStop
          （它必须是那个二进制的最后一个用例：CoStopAll() 会把整个进程停下来）
          判据是从 /proc/self/task 数的线程数：修前 11 → 11；修后 11 → 6/7。
```

## 6. 所有权清单（改这些地方之前先看这里）

| 持有者 | 持有 | 释放 |
|---|---|---|
| `AutoPtr<T>` | 一份强引用 | 析构/覆盖时 Release |
| TPCI 的槽（`vector<AutoPtr<Worker>>`） | Worker 的引用（= 所有者） | `CleanTask(pos, task)` 认身份后才清空；`AddTask` 不再 delete 旧任务 |
| ZMQ 的 `mWorkerList` | 每 worker 一份引用（`AddTask` 里 REFCOUNT_ADD） | 到期清理 / CleanTask / CleanWorkerByChannelHandle / PickWorkerByChannelHandle(!isDaemon) 都在持锁下把槽置空 |
| `PickWorkerByChannelHandle(hChannel, true)` | **不给引用**，给裸指针 | 「拿着 worker 超过一次请求的人，必须自己持一份引用」—— 这是一个洞：持有期间管理者可能把该 worker 到期清理掉 |
| parcel 里的 out 对象 | 由 stub 注册到导出表 | 回答写回后交回调用方（CStub 里那段注释专门讲了这个） |

## 7. 长时间运行：怎么验证

```text
1. soak（test/bug_hunting/soak，`--duration 240`）：
   反复 CoCreateObjectInstance + CoGetCoclassMetadata + GetAllInterfaces，看三条曲线：
   failures、/proc/self/task 的线程数、/proc/self/fd 的条目数、RSS。
   本机基线：240 s / 1.1357 亿次 / failures=0 / fds 恒 25 / threads 恒 6 / RSS 从 190 s 起稳定不涨。
2. libcore THREAD 相关的大压力用 test/stress（用法见 docs/StressTest.md）。
3. 退出期还剩什么：见 context.md §5 的几个计数方法 —— 这比「崩溃率」可靠得多。
```

## 8. 判定「改动有没有用」的方法论（踩过太多次）

```text
Rejected:  用崩溃率（n/20）比改动前后。
Reason:    同一份代码在不同时间可以是 3/10、6/10、9/20 —— 机器负载改变一切。
替代:      确定性量：(a) 前面列的那些计数；(b) 打印出来的地址与 Asan 报的故障地址做匹配
           （这样可以分辨两个不同的 teardown UAF，而依赖栈完全做不到）；(c) 专门的、成功率够高的最小复现。
警告:      「0 报告」有可能是「功能已经死了」—— 曾经有一个版本把 Asan 报告降到 0，
           实际是 UBSan 报 member call on null pointer（全局对象在静态初始化前索取实例），套件 177/177 FAILED。
           每次看到变好，先确认那个功能还活着。
```

## 9. 待确认

* 全局的锁顺序有没有成文规定：**待确认**（源码里没找到这类说明）。改涉及多把锁的路径时，自己先把顺序写下来。
* TSan 树里还有几十条既存竞争（`context.md` §3），它们没有清单，**不要默认任何一条是自己的改动带来的**。
