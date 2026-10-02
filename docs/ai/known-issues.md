# known-issues.md —— 还没解决的事、以及和历史理解不一致的地方

每条都标了状态。**状态为 Needs confirmation 的，动手之前先自己去源码里确认一遍**——
本文可能已经过时，源码不会。

---

## A. 源码事实 vs 史料不符 / 存疑（先读这里）

### A1. `docs/issues/libcore-native-thread-uaf.md` 的结论已经不是最新的　`Needs confirmation`

```text
Documentation / historical understanding:
    该文（2026-09-23）认为 monitor UAF 的根因是「TLS sPthreadKeySelf 仍指向已被释放的 NativeThread」，
    状态写「未修」。

Current implementation:
    NativeMonitor 已经不再解引用 owner；判定「持有者还在不在」走 NativeThreadList::FindThreadByToken
    （号 + 世代）。而另一条假设的刻意复现（一条线程持锁不还就走、另一条早就在等、熬过 3 秒孤儿分支）
    现在是绿的了（test/bug_hunting/monitor 两例）。

Difference:
    两条假设都可能解释同一形状的栈（GetThreadId ← NativeMonitor::Lock ← MonitorEnter）：
    一条是「被读的是别人（已死的主人）」，一条是「被读的是自己（自己的 NativeThread 已被释放）」。
    最近那一轮用三代探针（活对象登记表 + thread_local 对照 + 世代号）都没有找到「TSD 拿到已释放对象」的证据，
    而且独立 glibc 实验表明 TSD 在线程退出时会被清空（即使析构函数又把值写回去）——「残留」这条路不成立。

Status:
    Needs confirmation —— 「自己那份 NativeThread 被释放」这个假设**没有被排除**，只是没有被证明。
    若再次遇到这条栈上的 UAF，先把两者区分开：让探针在 Current() 里检查「拿到的对象是不是本线程登记的、
    世代号是不是还在」，看有没有告警。
```

### A2. `CMetaMethod::mHotCode` 的原子化被回滚了，理由不明　`Needs confirmation`

见 `reflection.md` §6。要点：
`fa957f92`（有 TSan 前后对照）改成 `std::atomic<Integer>` → 11 分钟后被 `32f65ec0` 原样回滚，回滚没写理由 →
当前代码是普通 `Integer`，多条线程同时写它（写的都是值 1）在形式上是数据竞争。
**不要再盲目重做一次**：先复现一次 TSan 对照，并确认回滚的真实原因。

### A3. CFSO 的过期机制：零件在，没人用它　`Current`

```text
事实（2026-10 核对源码）：
    ComoFunctionSafetyObject 构造时会从 coclass 的 FuncSafetySetting 里 ini 解析出 mExpires
    （不再是「永远 0」）。IsValid 把「上次修改到现在过了多少纳秒」与 mExpires 比。
但是：
    SetExpires(...) 与 SetLastModifiedInfo() 全树没有任何调用点（只在 .h/.cpp 里存在）。
    → mLastModifiedTime 只有构造时被写过一次 → IsValid 实际上答的是「从对象被造出来到现在过了多久」，
      而不是「从最后一次修改到现在」。InvalidObject() 也没有被 Productidor 调用。
Expected symptom:
    test/runtime/FunctionSafetyProgram 里 testExpires1 / testExpires2 的 isvalid 断言不可期待通过；
    并且这类服务端的 wait_time 单位混乱（纳米 vs 毫秒）也在历史记录里提过。
Status:
    Current —— 零件齐全，缺的是「谁调用它们」这块设计。要修请连设计一起想，不要只抿这两个函数。
```

## B. 尚未修的实现问题

| # | 位置 | 问题 | 严重性 | 状态 |
|---|---|---|---|---|
| B1 | `como/runtime/rpc/ZeroMQ/CZMQUtils.cpp:881-882`（`get_monitor_event` 第一帧） | 不问 `zmq_msg_size` 就 `*(uint16_t*)(data)` 与 `*(uint32_t*)(data+2)` 读 6 个字节（第二帧其实检查了 size） | 中（对端是本进程 libzmq 的 monitor socket，进程内伪造不出短帧） | 未修 / 无回归测试可行 |
| B2 | `CStub.cpp` / `CProxy.cpp` / `CZMQChannel.cpp` / 三个 parcel / `servicemanager` 共 8 个源文件 | 组装答案（与请求）时丢弃 `Write*` 的 `ECode`（best-effort 语义），短包照样发出；**且 parcel 自身会撒谎**：`Write` 返回 `mError`，而 `GrowData` 失败（超过 `ComoConfig::MAX_SIZE_Parcel`）不写 `mError` → 一个字节都没写进去却回答 `NOERROR`，连查了返回值的调用方也被骗 | 中 | **已修**（2026-10-01，守护用例 `RPCProto.AnAnswerThatHasNoRoomForItsBeginningIsNotHandedOver` 与 `…ForItsResultIsNotHandedOverEither`）。注：`como/runtime/rpc/binder/*` 与 `servicemanager/lib/android/*` 两棵子树本机不编译，那里的同模式改动没有经过编译器验证 |
| B3 | `CpuCoreUtils.cpp` 的 static `get_items`（`GetCpuProcOccupy` 用它找 utime）与 `/proc/<pid>/stat` 的 comm 字段 | 按空格计数：进程名含空格（comm 写在括号里，内部可以含空格甚至含 `)`）时字段错位 → CPU 时间取自错误字段（名字含 7 个空格时，utime..cstime 的位置上站的是 tty_nr/tpgid/flags/minflt）。
    超界返回 nullptr 那一部分此前已修，「按空格计数」本身当时没有 | 中 | **已修**（2026-10-01）：改成数「几个字段」——`strrchr` 到最后一个 `)` 之后逐个空格前进。守护用例 `CpuCoreUtils.WhatIsAnsweredOfAProcessWhoseNameHasSpacesInItIsItsOwnTime`（fork 一个名字含 7 个空格的子进程；改前自己那行说 980 ms、函数答 41943950 ms，改后一致） |
| B4 | `CircleBuffer` | `Clear()` / `GetReadPos()` / `GetWritePos()` 不加锁（`Write`/`Read` 加锁）；`Write` 对 `count ≥ 容量/2` 直接拒写 → monitor 的长日志行被静默丢弃 | 低 | 已记录，未修 |
| B5 | ZeroMQ 退出期 teardown UAF | 除「mWorkerList 缓冲区」那一类（已不再构建/析构 static vector 而消除）之外，**还有一类地址没认出来**：`0x5100000000a8` 与 `0x504000000128`（T10 读），它与任何 Worker 字段地址都对不上 | 高（偶发，release 下表现为随机 SEGV） | 未定位 |
| B6 | `ThreadPoolZmqActor::CleanTask(pos)` | 可能 delete 一个仍在 RUNNING 的 Worker（`AddTask` 重用槽时也会 delete）；需要的是所有权改造而不是加一个判（clock 修好之后超时罕见，命中率低了但问题还在） | 高 | 未修 |
| B7 | `PickWorkerByChannelHandle(hChannel, true)` | 交出裸指针且不给引用；持有时间超过一次请求的调用方有可能被管理者的到期清理把 worker 放掉 | 中 | 未修（注释里写了「自己持一份引用」） |
| B8 | 跨进程 64 KB String | 折算约 260 MB/s，明显低于 loopback 应有带宽 | 中（性能） | 未追查 |
| B9 | release 树基线 | 一批 libcore 测试失败（疑似 ICU 数据：regex / locale / stringutils / messageformat / numbers / CString / timezone…，测试加载的是 `bin/target` 下的 libcore.so）；一批 ZeroMQ 测试失败（对端没起） | 高（是噪声源，不是回归） | 既有 |
| B10 | ZMQ 树 | 运行时 DEBUG 日志插进 gtest 汇总行 → 部分二进制报 `(0 cases)`、总用例数虚低 | 低（读数时别被误导） | 既有 |
| B11 | 元数据常驻 | Asan 泄漏（某些二进制 13682 B / 189 块级别），套件导出 `detect_leaks=0` 所以不计入 | 低 | 既有 |
| B12 | `libcore/inc/como/core/Math.h` 的 `Math::FloorDiv` / `Math::FloorMod`（Integer 与 Long 各一份，被 `CMath::FloorDiv/FloorMod` 调用） | 只判了「类型装不下的那一次除法」（最小 `Integer` 除 -1），没判除数为 0 → `x / y` 直接 SIGFPE，进程原地停住，不是回答 | 高（反射随机调用必中：一次 `FloorMod(x, 0)` 就把进程带走） | **已修**（2026-10-02）：在四个 `CMath::Floor*` 入口判 `0 == y` 并答 `E_ARITHMETIC_EXCEPTION`（与 `BigDecimal::Divide` 除零同一个码，也是 Java 抛 `ArithmeticException` 的地方）。守护用例 `ReflectStressFault.ADivisorOfNothingIsAnsweredAndNotObeyed`（直接调用 + 经反射调用各一遍；改前 ASAN `FPE ... in como::core::Math::FloorDiv`） |
| B13 | CDL 里写成 `[out] T*` 的参数（对象是「交进去让被调方写」的，不是「让被调方造一个放回来」） | 元数据记成 `OUT`，而 `OUT` 在清单里的含义是「调用方自己变量的**地址**」——这对 `[out] T&`（C++ 是引用）是对的，对 `[out] T*`（C++ 就是那个指针本身）是错的：被调方收到的是「调用方指针的地址」，当对象来读。四条这样的参数都在某个 `Format` 上，反射没有能用它们的路（输入 setter 以 IOATTRIBUTE_MISMATCH 拒绝，输出 setter 交地址会读坏） | 中（这 4 个方法反射调不了；不是崩溃，是够不着） | 未修 / 已钉住：`ReflectStressFault.AnObjectAParameterRecordsAsOutIsNotReachedByReflection` |
| B14 | 不是 COMO 起的线程（`std::thread`、宿主回调线程）调用任何上监视器的 libcore 对象（`SyncObject` / `CStringBuffer` 等） | `NativeThread::Current()` 答 nullptr，`NativeObjectLock` 原样交给 `MonitorEnter`，后者 `self->GetThreadId()` 读空指针。`NativeThread::Current()` 的注释说这是「被 CHECK 拦下、干净 abort」的设计，但 `CHECK` 在出货配置里是空的（`comodef.h`），所以实际是 SEGV 而不是 abort | 中（契约层面的坑：外来线程不能进来；压测用 `std::thread` 必踩） | 未修 / 契约已写进 `test/bug_hunting/reflectstress`（并发用例的线程只做查询与清单，不做调用，并注明了原因） |

## C. 不能碰 / 不要随便改的地方

| 位置 | 约束 |
|---|---|
| `interface IInterface` 的四个方法 | 它们的 `CMetaMethod` 是手工造的、没有 metadata；碰 Nothing 会波及 § RPC 的 `methodIndex + 4`（见 `design-decisions.md` §18） |
| `ThreadPoolZmqActor` 的 worker 数（`ThreadPoolZmqActor_MAX_THREAD_NUM`，默认 1） | 放宽没有任何实测收益，且会让 soak 红（`design-decisions.md` rejected 表） |
| `HashUUID`（只用后 8 字节） | 不是瓶颈（零碰撞实测） |
| 静态单例的析构安排 | `ThreadPoolZmqActor::sStopTheThreads` 依赖「同 TU 内声明顺序」；移动它的位置等于移除这个功能 |
| `RefBase` 的 `operator new/delete`（含 placement 版） | 少了哪一个都会让某个 coclass 的分配/释放不配対 |
| `InterfaceProxy::ProxyEntry` | 必须 `no_sanitize_address` / `no_sanitize("thread")`（`rpc.md` §9） |

## D. 想接着做的 TODO（按价值排序）

1. **B5/B6（ZMQ 退出期的所有权）**：按前一轮设计过的探针做——「起服务 + 让另一个进程在它退出时继续发请求」，
   这样退出期还在跑的才是运行时自己的线程，而不是探针自己的 feeder。
2. **B1**：`get_monitor_event` 第一帧不问 `zmq_msg_size`。够不着的原因是那个 socket 的另一端是本进程
   libzmq 的 monitor socket；要想有回归用例，得自己建一对 PAIR socket、手写一帧短于 6 字节的上来。
3. **A3**：先想清 CFSO 过期该由谁驱动，再落地。
4. **A1**：如果哪天又见到 `GetThreadId ← NativeMonitor::Lock` 形状的栈，按 A1 里的方法先把两条假设分清楚。
