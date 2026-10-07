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
| B1 | `como/runtime/rpc/ZeroMQ/CZMQUtils.cpp`（`get_monitor_event` 第一帧） | 不问 `zmq_msg_size` 就 `*(uint16_t*)(data)` 与 `*(uint32_t*)(data+2)` 读 6 个字节（第二帧其实检查了 size） | 中（对端是本进程 libzmq 的 monitor socket，进程内伪造不出短帧） | **已修（加固）**（2026-10-03）：读之前先问 `zmq_msg_size(&msg) < 6`，短了就记一笔并当作「不是一帧」返回 -1，与第二帧同一个形状。**没有回归用例，也不该有**：对端是进程内 libzmq 写进 monitor socket 的，短帧造不出来；`get_monitor_event` 是文件内 static，唯一调用方是 `CzmqSocketMonitor` 起的那个线程，为测试把它暴露出去不值得 |
| B2 | `CStub.cpp` / `CProxy.cpp` / `CZMQChannel.cpp` / 三个 parcel / `servicemanager` 共 8 个源文件 | 组装答案（与请求）时丢弃 `Write*` 的 `ECode`（best-effort 语义），短包照样发出；**且 parcel 自身会撒谎**：`Write` 返回 `mError`，而 `GrowData` 失败（超过 `ComoConfig::MAX_SIZE_Parcel`）不写 `mError` → 一个字节都没写进去却回答 `NOERROR`，连查了返回值的调用方也被骗 | 中 | **已修**（2026-10-01，守护用例 `RPCProto.AnAnswerThatHasNoRoomForItsBeginningIsNotHandedOver` 与 `…ForItsResultIsNotHandedOverEither`）。注：`como/runtime/rpc/binder/*` 与 `servicemanager/lib/android/*` 两棵子树本机不编译，那里的同模式改动没有经过编译器验证 |
| B3 | `CpuCoreUtils.cpp` 的 static `get_items`（`GetCpuProcOccupy` 用它找 utime）与 `/proc/<pid>/stat` 的 comm 字段 | 按空格计数：进程名含空格（comm 写在括号里，内部可以含空格甚至含 `)`）时字段错位 → CPU 时间取自错误字段（名字含 7 个空格时，utime..cstime 的位置上站的是 tty_nr/tpgid/flags/minflt）。
    超界返回 nullptr 那一部分此前已修，「按空格计数」本身当时没有 | 中 | **已修**（2026-10-01）：改成数「几个字段」——`strrchr` 到最后一个 `)` 之后逐个空格前进。守护用例 `CpuCoreUtils.WhatIsAnsweredOfAProcessWhoseNameHasSpacesInItIsItsOwnTime`（fork 一个名字含 7 个空格的子进程；改前自己那行说 980 ms、函数答 41943950 ms，改后一致） |
| B4 | `CircleBuffer`（`como/runtime/monitor/CircleBuffer.h`） | **(a)** `Clear()` / `GetReadPos()` / `GetWritePos()` 不加锁，而 `Write`/`Read`/`DiscardedRead`/`GetLength` 加锁；**(b)** `Write` 对 `count ≥ 容量/2` 直接拒写 → monitor 的长日志行被静默丢弃 | 中（并发下是 abort，不只是读到旧值） | **(a) 已修**（2026-10-03）：三个方法都取 `Mutex::AutoLock`。那把锁本来就是 `Mutex(true)` 可重入的 —— `Write` 内部递归调 `DiscardedRead`、调 `Write` 自己都在靠它，所以加上既不自锁也不死锁。证据：新用例 `CircleBuffer.WhatIsAskedOfItWhileItIsBeingWrittenIntoAndEmptiedAtOnce`（3 条写 + 1 条读 + 1 条清空 + 1 条查位置，1.2 s；判据是一条**加锁后不可能被违反**的不变量：出来的字节数永不多于进去的字节数）改前 **10/10 abort**：`CircleBuffer.h:268: Assertion 'm_bFull' failed` —— `Clear()` 落在 `Write()` 的两半之间，写位置就落在了一个刚被清空的缓冲的前头，缓冲于是宣称一个由「已经交出去的字节」组成的长度；改后 10/10 通过，整个二进制 10 例全过。**monitor 自己只用加锁的那些**（`RuntimeMonitor.cpp` 的两个日志缓冲走 `Write`/`Read`/`ReadString`/`GetLength`），这一半是给别的调用方与以后修的。**同类的另外两个 `isFull()` / `isEmpty()` 也已加锁**（2026-10-04）：它们目前只有测试在用，所以这次改的是「让它们与其余查询取同一把锁」，而不是再造一条能被打破的数值判据 —— 加锁之后这四个状态是在同一临界区里读的，之前是没有任何 happens-before 的裸读。用例上只多了一条计数：并发观察者同时问 `isEmpty()` 与 `isFull()`，同一时刻两者都为真是「答案取自别人操作的一半」的形状，但**有锁时必然为 0，无锁时未必不为 0**，所以这条只是把这两个查询也放进并发巡查；真正的判据是「四个状态的每一次读都取同一把锁」，已写进类里的注释。**守护的边界（重要）**：release 树是 `-DNDEBUG`，`assert` 被编译掉，把这几处的锁摘掉后同一份用例
在 release 树跑 10/10 **通过** —— 它看不见这一条；要拿证据必须在 assert 生效的树上跑
（dbg.address-undefined 那棵，8/10 abort → 改后 0/10）。
证据：整个二进制 10 例全过（含 1.2 s 的并发锤）。
**(b) 也已修**（2026-10-04）：一次写能写多少由「还剩几个位置」决定，不再由「容量的一半」决定 —— 32 KB 的
日志缓冲里一条超过 16 KB 的行是整条丢掉的（连它还空着的时候也一样），而 `Write` 答 0，像 caller 什么都没
要。拿掉这条限制之后藏在它后面的两处才出来：(i) `DiscardedRead(count)` 的 0 答案被当成「让不出来」，于是
需要占整块地方的写全被拒 —— 改成只让出「不够的那几个」，并且不再因为让出 0 个就走人；
(ii) 那几个分支在「写到接近整块」时几何是错的（容量 3 上写 2 就与对照队列不一致）—— `Write` 换成
两趟 memcpy 落进去（最多绕一次），写满整块时落成 `m_bFull`。对照队列模型（同文件的 `PlainBuffer`）
与它换了同一条规则，随机 3 千步 × 10 种容量全过；`CircleBuffer.MoreThanHalfOfTheRoomCanBeAskedFor-
WhenTheRoomIsThere` 是那条看得见的用例（改前：40 字节写进一个还空着的 64 字节缓冲答 0）。
`testWrite` 里那条写 300 字节的断言也跟着改了 —— 它写下的时候问的就是那个旧答案。
runtime.md §6.1 的「遗留」同步改成已修 |
| B5 | ZeroMQ 退出期 teardown UAF | 除「mWorkerList 缓冲区」那一类（已不再构建/析构 static vector 而消除）之外，**还有一类地址没认出来**：`0x5100000000a8` 与 `0x504000000128`（T10 读），它与任何 Worker 字段地址都对不上。另有一条 **`__cxa_finalize` 内部 SEGV**（脏指针 `0x00002f800012`） | 高（偶发，release 下表现为随机 SEGV） | 未定位，但**现在已经能复现了**（2026-10-03 晚）：双进程探针（testing.md §5.9）每 30 轮 1~3 次，形状**逐字一致** —— `SEGV ... in __cxa_finalize stdlib/cxa_finalize.c:40`，读的地址一律是 `0x0000XX8000YY`（XX 每次变、YY 是个位数），调用者是 `comort.so` 自己的 `__do_global_dtors_aux`（这个库的 DT_FINI；**C++ 静态析构正是在这里跑的**，不是 atexit 那一趟），崩在 `comort.so` 这一趟里。用 §5.10 那台量具看到的现场：崩的当下还有 5 条线程活着（池的 manager、handleMessage、elog 异步线程、libzmq 的 Reaper/IO）；而「拆库期间还有线程在登记析构」（插桩 `__cxa_atexit`）**一次都没抓到** —— 最直观那条「链表被并发加东西」的路**不成立**。同一批里还见过一次 `attempting double-free` 于 `__run_exit_handlers`（1040 字节的 `exit_function_list` 块被放两次），说明坏的是链表结构本身（某个 next 指针）。下一步该查谁写了那块内存：**没被 Asan 插桩的库**（libzmq、libstdc++）写越界不会被当场抓住，是头号嫌疑。同一台机器同一份脚本的**基线**（HEAD，30 轮 × 2 客户端）：1 次这条 SEGV + 1 次 `attempting double-free`（1040 字节的 `exit_function_list` 块）+ 1 次「服务进程不退」（HANG，那一轮客户端一次都没打进来）。改 `elog` 那两版的数据见 B22 —— 20 ms 干等的对照是 0/30，说明**这台探针对「析构里多等一会儿」并不敏感**，率的变化有信息量 |
| B6 | `ThreadPoolZmqActor::PickWorkerByChannelHandle`（原记在 `CleanTask` 名下） | 挑到 worker 之后**调用方手上没有引用**，只有列表那一份 —— 列表随时会给掉（管理线程按 `DBUS_BUS_SESSION_EXPIRES` 过期、`AddTask` 占槽、`CleanTask` 清空），于是「还有人在用它」的时候它就被 delete 了 | 高 | **已修**（2026-10-03）：谁在用谁持一份引用 —— `PickWorkerByChannelHandle` 多一个 `AutoPtr<Worker>&` 出参，`isDaemon` 时在锁内 `REFCOUNT_ADD`（`! isDaemon` 仍不放东西出来，它本来就是把 worker 从列表里摘掉）；`threadHandleMessage` 的 `worker` 改成 `AutoPtr`，每轮开头 `worker = nullptr` 就是还回去。守护用例 `test/bug_hunting/zeromq` 的 `ZeroMQOwnership.WhoeverIsAnsweringHoldsTheWorkerAndNotTheListAlone`：挑完强引用数必须是「列表那份 + 1」，`CleanTask` 之后必须是 1 且还能读（把「交出引用」换回旧契约，用例在 `ASSERT_TRUE(nullptr != answering.Get())` 上失败）。为让测试链得到 `ThreadPoolZmqActor`，给它加了 `COM_PUBLIC`（与 `CZMQUtils` 同理），并在测试的 CMake 里挂了 `como/runtime`、`como/runtime/rpc`、`como/runtime/rpc/ZeroMQ` 三个 include 目录 |
| B7 | `PickWorkerByChannelHandle(hChannel, true)` | 交出裸指针且不给引用；持有时间超过一次请求的调用方有可能被管理者的到期清理把 worker 放掉 | 中 | **已修（2026-10-03，提交 `6388c6ae`）—— 这一条其实是 B6 的另一半，本不该单列**：说的是同一个函数、同一个机制（调用方手上只有 `mWorkerList` 那一份引用），也被同一个提交一起修掉了，只是那条提交信息里只写了 B6，这张表就把它一直挂成「未修」。修法正是它注释里要求的那句「自己持一份引用」：函数不再返回裸指针，改成 `AutoPtr<Worker>&` 出参，`worker = mWorkerList[i]` 赋值即 AddRef（`AutoPtr(T*)` 会加引用，取在锁还握着的时候），调用方（`ThreadPoolZmqActor.cpp:86`）拿的是 `AutoPtr<Worker>` 局部变量，请求走完自己放。文件里剩下的 `Worker*` 只有 `LivingWorker` / `AskedForMoreRecently` 两个只读谓词的参数，不持有所有权 |
| B8 | 跨进程 64 KB String | 折算约 260 MB/s，明显低于 loopback 应有带宽 | 中（性能） | 未追查 |
| B9 | release 树基线 | 一批 libcore 测试失败（疑似 ICU 数据：regex / locale / stringutils / messageformat / numbers / CString / timezone…，测试加载的是 `bin/target` 下的 libcore.so）；一批 ZeroMQ 测试失败（对端没起） | 高（是噪声源，不是回归） | 既有 |
| B10 | ZMQ 树 | 运行时 DEBUG 日志插进 gtest 汇总行 → 部分二进制报 `(0 cases)`、总用例数虚低 | 低（读数时别被误导） | 既有 |
| B11 | 元数据常驻 | Asan 泄漏（某些二进制 13682 B / 189 块级别），套件导出 `detect_leaks=0` 所以不计入 | 低 | 既有 |
| B12 | `libcore/inc/como/core/Math.h` 的 `Math::FloorDiv` / `Math::FloorMod`（Integer 与 Long 各一份，被 `CMath::FloorDiv/FloorMod` 调用） | 只判了「类型装不下的那一次除法」（最小 `Integer` 除 -1），没判除数为 0 → `x / y` 直接 SIGFPE，进程原地停住，不是回答 | 高（反射随机调用必中：一次 `FloorMod(x, 0)` 就把进程带走） | **已修（运行时那一半）**（2026-10-02）：34 处检查合到 `ArgumentComesOut()`；`UnmarshalArguments` 对 `[out, callee]` 什么都不 new（槽是空的），`MarshalResults` 写的是**地址不是值**（槽里那个 HANDLE，用 `WriteLong`），什么都不放；`CProxy` 读回地址写进调用者的「指针的指针」。守护用例 `RPCProto.AnArgumentTheCalleeLooksAfterIsNotMadeByWhoeverAsks`（改前那次调用是成功的 `ec=0x0`——stub 替被调方把地方new好了；改后被调方拿到空槽、自己不做，答失败）。**cdlc 那一半已改并已落地**（2026-10-03）：`EmitType` 对 `OUT|CALLEE` 多 append 一个 `*`（CDL `Array<T>*` → C++ `Array<T>**`）。挡在中间的 host cdlc SIGSEGV 是另一回事：`cdlc/util/String.cpp` 的 `String::Substring` 把长度写成 `len + 1`，而 cdlc 自己的 SharedBuffer 本来就多留一字节给 `'\0'` → 每个子串都多说一个字符 → `Module::FindNamespace("como")` 永远找不到 → 空 Namespace 上 `push_back`；改回 `String str(len)` 之后 host cdlc 对 comort.cdl 的生成物与 prebuilt 逐字相同（只差 `[out, callee]` 这两处）。此后重新生成，libcore 的 107 处声明 / 216 处实现签名与所有调用点跟着改成 `Array<T>**`
| B13 | CDL 里写成 `[out] T*` 的参数（对象是「交进去让被调方写」的，不是「让被调方造一个放回来」） | 元数据记成 `OUT`，而 `OUT` 在清单里的含义是「调用方自己变量的**地址**」——这对 `[out] T&`（C++ 是引用）是对的，对 `[out] T*`（C++ 就是那个指针本身）是错的：被调方收到的是「调用方指针的地址」，当对象来读。四条这样的参数都在某个 `Format` 上，反射没有能用它们的路（输入 setter 以 IOATTRIBUTE_MISMATCH 拒绝，输出 setter 交地址会读坏） | 中（这 4 个方法反射调不了；不是崩溃，是够不着） | 未修 / 已钉住：`ReflectStressFault.AnObjectAParameterRecordsAsOutIsNotReachedByReflection` |
| B14 | 不是 COMO 起的线程（`std::thread`、宿主回调线程）调用任何上监视器的 libcore 对象（`SyncObject` / `CStringBuffer` 等） | `NativeThread::Current()` 答 nullptr，`NativeObjectLock` 原样交给 `MonitorEnter`，后者 `self->GetThreadId()` 读空指针。`NativeThread::Current()` 的注释说这是「被 CHECK 拦下、干净 abort」的设计，但 `CHECK` 在出货配置里是空的（`comodef.h`），所以实际是 SEGV 而不是 abort | 中（契约层面的坑：外来线程不能进来；压测用 `std::thread` 必踩） | 未修 / 契约已写进 `test/bug_hunting/reflectstress`（并发用例的线程只做查询与清单，不做调用，并注明了原因） |
| B15 | `como/runtime/reflection/CArgumentList.cpp` 的 17 个 `SetOutputArgumentOf*` | 出参的**地址**不被校验：只问下标 / kind / 方向，不问 `addr` 是不是 0。出参的地址就是被调方写答案的地方，交 0 等于让它往没有的地方写 | 高 | **已修**：17 处现在都问（`addr == 0` 答 `E_ILLEGAL_ARGUMENT_EXCEPTION`）。守护用例 `ReflectStressFault.AnAddressThatIsNothingIsRefusedAndNotWrittenThrough`（13 种 kind，没有一个空地址被收下） |
| B16 | `CMetaComponent::BuildIInterface()` 手工造的 `IInterface` 四个方法（`mMetadata` 为 null） | 凡是「从元数据里数出来」的东西（出参个数 `mHasOutArguments` 就是）对它们都不成立 —— `GetInterfaceID` 那一处曾照元数据数、要到了没有的地方 | 中 | **已修**（`GetInterfaceID` 那一处）；其余同类写用例时别假设它们与元数据一致 |
| B17 | libcore 的 `AbstractStringBuilder`（`Delete` / `Substring` / `Replace` / `Insert` …） | 「自述的长度」`mCount` 与「字节里真有的字符」可以不一致（`SetLength(n)` 补的是 NUL，而 NUL 又是走查的终止条件）→ 按 `mCount` 走查的方法若不问「走查找没找到它要找的那个位置」就写 | 中 | **已修**：走查要问「找没找到」，插入的字符要一个一个数它们的字节 |
| B18 | `CArgumentList.cpp` 的出参方向检查、`CStub.cpp` / `CProxy.cpp` 的 `[out, callee]`、`cdlc` 的 `EmitType` | 方向被当成了别的东西：`[out, callee]` 与 `[out]` 只差「谁最后拿着那块内存」，清单却对每一个 `Set*OutputArgumentOf` / `Assign*OutputArgumentOf` 答 `IOATTRIBUTE_MISMATCH`（libcore 里 107 处声明、18 个被压测问到的参数）；另一侧又照 `[out]` 的样子替被调方把地方new好、还把被调方的缓冲一起放掉 | 高（一整类方法从来调不动；调得动之后每调用一次都在放不属于自己的内存） | **运行时那一半已改**：34 处检查合到 `ArgumentComesOut()`；`UnmarshalArguments` 对 `[out, callee]` 只取一个地址宽的槽（清零后）并把**槽的地址**交给被调方（用新增的 `CArgumentList::SetOutputArgumentAddress`，不按 kind 挑 setter：出参的槽一律 8 字节、放进去的永远是地址，用那 17 个 `SetOutputArgumentOf*` 给 `Array` 参数会答 `E_TYPE_MISMATCH_EXCEPTION`，而 `Triple` 一个 setter 都没有），因此 `[out, callee]` 对 kind 一概不拒（Triple、HANDLE 都合法），`MarshalResults` 写的是被调方留在槽里的那个地址、什么都不放；`CProxy` 读回地址写进调用者的「指针的指针」。**两半都已落地**（2026-10-03）：host cdlc 修好（见 B12）→ 重新生成 → libcore 的 216 处实现签名与所有调用点改成 `Array<T>**`（被调方自己 `new Array<T>(...)`、调用方 `if (nullptr != xHeld) { x = *xHeld; delete xHeld; }`）。**为什么必须两半一起**：只有运行时改、生成码还是一颗星时，被调方把整个 `Array`（24 字节）写进一个只有 8 字节的槽 —— 实测（aubsan，该用例开着时）`ERROR: AddressSanitizer: heap-buffer-overflow ... WRITE of size 8 ... in como::Array<double>::operator= (comoarray.h:629) ... ChoiceFormat::GetLimits(Array<Double>*)`。该用例因此挂成 `DISABLED_`，现已**打开并通过**（判据：调用成功，且回答里是被调方留下的地址——用例读回它、接手、再放掉）。**改调用点时踩到的两个坑**（同类，全树排查过）：(1) 拷贝/释放被写在 `return` 之后，永远走不到，那块内存既没被接手也没被放掉；(2) `(*complement)[0] = 0` 里的 `(*complement)` 是 `Array<Byte>*`，下标等于**给整个数组对象赋值**，长度当场变 0（`BigInteger::TwosComplement` 的零值分支，症状是 `toByteArray(0)` 答空数组）——两颗星之后凡是要取元素都得 `(**x)[i]`。调用点补齐过两轮：第一批是「重新生成过的那部分目录」报出来的（9 处只问不接 + 1 处下标给整个数组赋值），第二批是整棵树重新生成之后才出来的 —— `test/support` 的 `ToArray(&objArray)`、`test/bug_hunting/collections` 的 `Arrays::CopyOf(..., &out)`（那两个目录的头文件此前还是一颗星，编译得过，测的不是一回事，见 testing.md §5.8）。`CBinderChannel::GetComponentMetadata` 照 lib/linux 那一版改了（binder 本机不编译，没过编译器；同一处它在服务端分支里还有一份，当时漏了 —— 见 B19）。
回归（全量重新生成之后）：release 186 二进制 / 182 passed / 0 failed / 4 skipped / 2166 例；aubsan 184 / 182 / 0 / 2（此前 184 / 181 passed / 1 TIMEOUT） |
| B19 | `como/runtime/rpc/binder/`（`CBinderChannel` / `CBinderParcel` / `CBinderChannelFactory`） | 本机（linux x64）根本不编这三个文件 —— 全树审计「哪些源文件没编出对应的 `.o`」（排除 cdlc，它在 host 侧单独编）之后只剩它们仨，外加 `libcore/src/como/util/Objects.cpp`（没进 CMake，与本轮无关）。**所以任何改签名的事都要单独确认 binder**：[out, callee] 那一轮把 `GetComponentMetadata` 改了，却漏了同一处它在服务端分支里的那份 —— `onTransact` 的 `COMMAND_GET_COMPONENT_METADATA` 还写着 `Array<Byte> metadata;`（一个数组对象），而 `GetSerializedMetadata` 要的是 `Array<Byte>*&`。整树构建与套件都不会说，因为它压根没被编 | 中（编不到 = 改错了没人报） | **那一处已修**（2026-10-03）：改成 `Array<Byte>* metadata = nullptr`、写完 reply 之后 `delete`，与 `ThreadPoolZmqActor` / `CDBusChannel` 同一处同一形状。**怎么验**：`prebuilt/android-80-pixel/sysroot/usr/include` 里有 android 的头 —— 把 `binder` `utils` `cutils` `android-base` `android` `log` 等**子目录逐个 symlink 到一个临时 include 目录下**（只挂子目录：整个 sysroot 用 `-isystem` 挂会让 android 的 `<features.h>` 与本机 glibc 混着用，炸出 295 个错），再 `g++ -fsyntax-only -std=gnu++17 -include memory -include string -include vector -I<临时目录> -I<como/runtime 那几个> -I<bin/target/*/inc>` 就能过到 como 自己的代码。该文件改前 10 个错、改后 9 个。剩下 5 个是 binder 既有的、与本轮无关：`InterfacePack::SetServerObjectId` 的返回类型与 `_comointfs.h` 冲突、`mServerName` 三处（成员变量已改名叫 `serverName`）、`android::sp` 与 `nullptr` 比较 |
| B20 | `cdlc`：`CodeGenerator`（`Emitter`）里凡是用 coclass / namespace 自己列的索引取接口的地方，以及 `main.cpp` 的 `-save-metadata` 那段 | 那些索引是 `Module::IndexOf` 写的，而它对「不是本模块的」答 **-1** （`MetadataBuilder::WriteMetaCoclass` 原样把它写进元数据）。`.cdl` 里写一句没有体的`interface Namespace1::IFoo3;`、再让 coclass 声明 `interface IFoo3;`，coclass 拿到的就是那句声明，而声明不在模块的接口表里 → 索引 -1 → `mComponent->mInterfaces[-1]` 取到数组前面那个人，再读它的 `mName` → `test/compiler/Module.cdl` 在 `-mode-draftcode` 下必崩（`strlen` 收到 0x3）。另外 `main.cpp` 那段循环上界写的是**组件的**接口数，读的却是 coclass 的索引数组，越界读 | 高（cdlc 直接死，且只有 draftcode 那条路走得到） | **已修**（2026-10-03）：`Emitter::InterfaceAt(index)`（越界答 nullptr 并记一笔）与 `ClassObjectInterfaceOf(mk)`（「类对象接口」= 最后一个，一个也没有时答 nullptr），16 处索引改走它们，`nullptr` 一律「不生成这一项」；`MetadataBuilder` 在写入 -1 的当下把 coclass 与接口名报出来；`main.cpp` 改回按 coclass 的接口数循环。守护：`test/compiler/CMakeLists.txt` 的 `cdlcDraftcodeOverAModuleThatNamesAnInterfaceItDoesNotHave`（`ALL` 目标，每次构建都跑一遍那条曾经崩的命令，草稿不参与编译）。同一路径下另有两处同形（已一并加检查）：`mi->mNestedInterfaceIndexes[i]`、`MetadataDumper` |
| B22 | `como/runtime/util/comolog.cpp`：`Logger::~Logger()` 只调了 `elog_stop()` | `elog_init()`（`Logger` 的构造函数）会起一条**异步写日志的线程**（`external/EasyLogger` 的 `elog_async_init()`，等在一个 `sem_t` 上），而能把它收回去的 `elog_async_deinit()` **全树零调用** —— `elog_stop()` 只是关输出，不动那条线程。于是进程离开时它是唯一一条「`comort.so` 已经被拆完了、还在等 `comort.so` 自己的静态量」的线程（确定性量出：等的那把 futex 是 `comort.so` 的 `output_notice`，见 testing.md §5.10）。同类里它最可疑：`__cxa_finalize` 正在走/改那张退登记表时，一条还在本库里跑的线程是有机会把它踩坏的（B5 那条 `__cxa_finalize` SEGV 的候选，但**没被证实**） | 中（确定性成立：3/3 拆完之后仍有一条；是否为 B5 的因未证） | **有意未修**（2026-10-03）：两种改法都做了同机 A/B，**都不是净收益**，所以一行都没留： **`elog_deinit()`（名字最像「对应的那个」的那个）：收线程 + 顺带 `elog_port_deinit()` 销毁每行日志都要过的那把 mutex —— 多出一种死法：`pthread_mutex_lock.c:94: ___pthread_mutex_lock: Assertion 'mutex->__data.__owner == 0' failed`（SIGABRT，rc=134）。原因清楚：这个析构跑的时候运行时的线程还在写日志，有人正卡在那把锁上。 **`elog_async_deinit()`（只把线程收回来，mutex 与 semaphore 留着不动；elog.h 没导出它，要就地 `extern "C"` 声明）：**线程确实没了** —— `comort.so` 拆完之后「等在本库静态量上的线程」改前 3/3 是 1、改后 5/5 是 0，rc=134 也消失了；但探针 30 轮里的 `__cxa_finalize` SEGV 从 1/30 涨到 5/30。 **(3) 判据是**退出期 SEGV 的条数**（不是崩溃率这种会漂的东西），并且「旧代码 + 在 `~Logger()` 里干等 20 ms」的对照是 **0/30** —— 所以不是「在析构里等一下」的问题，是这个 join 与那条 SEGV 有关（不收线程 1/60、收线程 8/60）。换不来改善的退出期改动不留（testing.md §5.9 那条「别信不同时间测的率」；本轮四组是同一天连着跑的）。缺陷与量具都留档，下一轮要动它先重跑那台探针 |
| B21 | `servicemanager/lib/linux/CMakeLists.txt` 与 `servicemanager/exe/linux/CMakeLists.txt`：运行时源码被**编了三份**（`comort.so` 一份、 `libservicemanager.so` 一份、servicemanager 可执行文件一份：`mutex.cpp` / `mistring.cpp` / `MemPool.cpp` / `CZMQParcel.cpp` / `CZMQUtils.cpp`，lib 侧还有 `ThreadPoolZmqActor.cpp`） | 这些文件里的 static 因此在进程里有三个副本。**没有** `-fvisibility=hidden` 的树（dbg / aubsan）里符号会被抢占到 `comort.so` 那一份上，于是同一个对象被构造两次、`__cxa_atexit` 登记两次 → 退出时 `__cxa_finalize` 把同一块内存放两次：`attempting double-free ... std::vector<TPZA_Executor::Worker*>::~vector() ... __cxa_finalize`。**为什么从来没人撞到**：套件里的服务进程都是被 `pkill` 掉的，不走静态析构；只有让服务进程自己从 main 退出才看得见 | 高（服务进程退出必中，10/10） | **已修**（2026-10-03）：两边都只留自己的源（`RpcOverZeroMQ.cpp`），运行时一律从 `comort.so` 来；`ZmqTransactionLock` 加 `COM_PUBLIC`（release 树 hidden，servicemanager 拿不到）。证据：双进程探针 10/10 崩 → 0/10（无负载）与 20/20（带负载），见 testing.md §5.9 |

| B23 | `como/runtime/monitor/RuntimeMonitor.cpp`：`WriteRtmInvokeMethod()` 里"让出最老的一条记录"的两处（client / server 各一处） | 腾地方用的是 `lwrb_advance()`，而它推的是**写**指针（`lwrb_advance` 的语义是"声明有这么多个字节已经写进来了"），不是读指针 —— 队列从此宣称"里面站着"那些从没写进去的字节，读的一方把头 8 个字节当作记录的长度读出来，而那个数是堆上的旧内容（本机一次是 `0x69ba717a6c9d095c`），`Array<Byte>(len)` 照着它分配 → Asan `allocation-size-too-big`（release 里是读越界或一次巨大的 malloc），**进程被 abort**，服务就此没了。**触发条件**：16 KB 的队列被写满（每条记录约 0.2~1 KB，也就是几十条），所以轻量的监视用例从来撞不到 —— 并发客户端 + 一个一直读 `dump-server` 的进程才撞得到 | 高（服务端进程被 abort） | **已修**（2026-10-05）：腾地方改 `lwrb_skip()`（推读指针 = 从读的那一头把整条放弃）；另外读的一方先问一遍长度（`LengthOfTheRecordInFront()`）：短于记录头、或长于队列里站着的一切，就不是一条记录 —— 记一笔、把队列里的都放弃，绝不拿那个数去分配。守护用例 `MonitorQueue.WhatIsLeftInAQueueThatRanOutOfRoomIsWholeRecords`（进程内直接 `WriteRtmInvokeMethod` 写 40 条 ~1 KB 的记录把队列写满，再用 `CMD_Server_InvokeMethod` 一条条读回来；**改前第 13 条起就写不进去了**（`E_OUT_OF_MEMORY_ERROR`），读出来是 `heap-buffer-overflow`（`RuntimeMonitor.cpp:351`），**改后 1/1**） |

| B24 | `como/runtime/rpc/registry.cpp` 的 `ExportRegistryWalker()` / `ImportRegistryWalker()`（导出表与导入表被 `WalkExportObject` / `WalkImportObject` 走一遍写出 JSON —— 监视命令 `ExportObject` / `ImportObject` 走的就是它） | 两个 walker 都是 `obj->GetCoclass(klass); klass->GetName(name); klass->GetNamespace(ns);` —— **不问 `GetCoclass` 有没有交出东西就解引用**。交不出 coclass 的对象（元数据没加载、或者已经在走了）于是让 `klass->GetName()` 变成在空指针上调成员，UBSan 先报 `member call on null pointer of type 'struct IMetaCoclass'`，紧接着 SEGV，**服务进程被打掉**（随机压测里 `svcZmq` 就这么没了：栈是 `ImportRegistryWalker ← GetValues ← WalkImportObject ← handler ← ini_parse_string ← AnswerRtmCommand ← RuntimeMonitorMsgProcessor`）。**为什么平时撞不到**：这两条命令要有人发（套件里只有 `testMonitorZmqCli` 发 `ExportObject`），而且表里得正好站着一个没有 coclass 的对象 | 高（一条"给我看看登记了什么"的命令把服务打死） | **已修**（2026-10-05）：新增 `CoclassNameOf(obj, ns, name)` —— 拿不到就写 `"unknown"`；`intfPack` 也判空。理由写在注释里：这些 walker 只是**把名字写下来给人看**，写出来的东西不承重，所以"没有 coclass"是"名字不知道"，不是"这次走查走到头" |
| B25 | `test/runtime/rpc/clientMonitor/main.cpp` 与 `test/runtime/rpc/clientZMQ/main.cpp` 的若干用例 | **`EXPECT_*` 之后接着解引用被断言的那个东西**：`EXPECT_TRUE(proxy != nullptr)` 后面 `proxy->MonitorRuntime(...)`、`EXPECT_NE(nullptr, rtmCommand)` 后面 `request(rtmCommand->length)`、`printf("%s", response.GetPayload())`（回答为空时 payload 是空指针，交给 `%s` 就是读零地址 —— glibc 会替你打成 `(null)`，那是 glibc 的好意而不是契约）。gtest 一条 `EXPECT` 失败并不结束用例，于是一次没答上来的调用变成 SEGV，**整个二进制连同后面还没跑的用例一起没了**。顺序依赖同形：这些用例靠 `TestGetRPCService` 先跑把 `SERVICE` 留下来，而 `--gtest_shuffle` 之后谁先跑是不一定的 | 中（压测里把两个客户端二进制各打死若干次；不 shuffle、不干扰时看不见） | **已修**（2026-10-05）：断言后要解引用的一律改 `ASSERT_*`；`SERVICE` 改成 `ServiceIsThere()`（谁需要谁去拿，只拿一次，与用例顺序无关）；回答文本走 `TextOfTheAnswer()`（空就是 `(nothing was answered)`） |

| B26 | `libcore/src/como/core/NativeMonitor.cpp` 的 `ThreadStillKnown()`（孤儿检测：等满 3 秒之后问"这把锁的主人还在不在"）与 `test/bug_hunting/monitor` 的 `MonitorOwner` 那两例 | 两件事，一根链条：**(1)** 等待者一旦被告知"主人还在"，就在 250 ms 一片的循环里永远等下去；孤儿接管没发生的那个进程里，一条永久卡在 `Lock()` 上的线程就此留下，**进程要退的时候它还在等**。**(2)** 用例在 30 秒上限到了之后 `ASSERT` 失败并 return，**把这条线程丢下**，而 `gate`（`core::SyncObject`）随用例结束被析构 → `heap-use-after-free`，栈是 `WaitsForAMonitor::Run ← NativeThread::CreateCallback`，freed by `SyncObject::~SyncObject`，allocated in `TestBody()` | 中（只在孤儿接管没发生时出现；一出现就把"用例失败"变成"进程退不出去"） | **(2) 已修（有栈）**：等待者自己持一份 gate 的引用，门活到它走。**(1) 已修（代码论证）**：`ThreadStillKnown()` 在**没有活人登记表可问**时（运行时不在、线程表不在）不再答"还在" —— 那是一个谁也查不去的答案，而正是这个答案让等待者等到进程结束；没有登记表就没有证据表明还有人拿着这把锁，于是交出去。**注意**：线程自己认不出自己（`NativeThread::Current()` 答空，见它自己的注释：TLS 槽可能是上一条线程的遗留）与"主人在不在"**无关**，那条路仍照旧去查表，没有改成接管 |
| B26 附 | 上面那两例的 `rc=124`（套件 900 秒 TIMEOUT） | **本机一次都没复现**，机制未定。试过的：连跑 20 轮完整二进制、aubsan 与 release 的 monitor 段、`taskset -c 5` 绑核 + 5 个忙旋的调度饥饿、12 个 CPU 忙旋、以及真实压测负载（servicemanager + ZMQ 服务 + 三类客户端循环）之下，这两例都是 **3.5 秒通过**（孤儿接管如约在 3 秒后发生）。所以"孤儿接管为什么没发生"的触发条件还没抓到 —— 复现时请记下：跑的命令、是否带 `ASAN_OPTIONS`、当时机器上有没有别的负载 | | 未修（待复现）。怀疑但**未证实**的两条：进程退出期等待者仍在访问 `Locks::sThreadListLock` 这一类的静态对象；以及高 churn 下 `NativeThread::Current()` 答空让那条查询走了别的岔路 |

| B27 | `como/runtime/rpc/ZeroMQ/CZMQUtils.cpp` 的 `CzmqConnectSocket`（每只 socket 在这里被建出来）+ `CZMQChannel.cpp` 的 `PerThreadRequestSockets`（每线程按 endpoint 缓存的 REQ socket） | **“客户端 fd 只增不减”的根因不是缓存表不回收，是 `ZMQ_LINGER`。** libzmq 的 `ZMQ_LINGER` 默认是 **-1：永远等那些没发出去的消息**；而运行时丢掉的 socket 恰恰全都是“请求已发出、回答没回来”的那一只（对端不答、超时、通道被放弃）。关掉这样的 socket **一个描述符都不还**：实测（libzmq 4.3.5，8 只“发了没答”的 REQ 全部 `zmq_close`）eventfd 稳在 11、5 秒不动，而且 `zmq_ctx_term` 就此卡住不返回（探针卡在 term 上，见下）。于是谁每丢一只这样的 socket，谁就把它的描述符留下，丢得勤就一路攒上去。**修法**：`CzmqConnectSocket` 给每只 socket 设 `ZMQ_LINGER = ComoConfig::ZMQ_LINGER_MS`（默认 0：既然是丢掉它，它手里剩下的就没有人要了）。另外把“用完扔掉”改成“退役可复活”：`PerThreadRequestSockets` 让出席位时不 `zmq_close`，放进退役表（上限 `ZMQ_REQUEST_SOCKET_RETIRED_MAX_NUM`，默认 4），下次问同一个 endpoint 直接复活；真正坏掉的 socket 才关掉，并且那个 endpoint 在 `ZMQ_RECONNECT_COOLDOWN_MS`（默认 1000 ms）内不再为新 socket 付钱 —— 对端不在时的那个追问周期（约 80 ms）本来在每周期重建一只 | 高（真实用法：“客户端先后连过许多服务”“服务每次起来换一个端口”；涨到 ulimit -n 就是整个进程再也连不上任何东西） | **已修（2026-10-06）**。同一台机器同一脚本 A/B，唯一变量是 `ZMQ_LINGER_MS`（0 / -1）：服务每 25 秒换端口重启五次，**-1 那组 fd 28→29→31→33→35（eventfd 8→15，每次 +2/+1），0 那组四次全是 28 / eventfd 8 纹丝不动**，收尾 fd 32 → 25。回归用例 `test/bug_hunting/zeromq` `ZeroMQSocket.{ASocketThatAskedAndWasNeverAnsweredGivesEverythingBack, WhatThoseSameSocketsHoldWhenLingerWaitsForEver}`（第二例把 linger 临时设回 -1，断言描述符不回来：证明这条用例看的确实是 linger）。探针与脚本：`/home/xilong/hd8t/tmp/rpcstress/eventfd_probe{,2,3,4}.c`、`fdgrow.sh`（按类数 fd）、`ab_linger.sh`（只切 linger 值的 A/B） |
| B28 | `CZMQUtils::CzmqGetContext()`（每进程一只 context） | **`zmq_ctx_new` 从来没有配对的 `zmq_ctx_term`**：context 是全进程单例，从不被销毁，它名下的队列、IO 线程与所有没发出去的消息要到操作系统回收进程时才算归还。

已修（2026-10-06）：`CZMQUtils::CzmqDestroyContext()`，由 `ThreadPoolZmqActor` 的静态守卫在三条离开的路上调用（从未建过池 / StopAll 已停过 / 正常 join 完）。它先关掉能枚举的 socket，再 `zmq_ctx_shutdown` 让阻塞中的收发以 ETERM 醒来，最后请求 term **并给它上界**。

四处必须这样做的地方，都是量出来的，不是推测：

1. **term 必须有上界** —— 两只 socket 都关时 term **0.3 ms** 回来；留一只没关则 **5 秒不回来**（探针 `eventfd_probe5.c`，那只 socket 也同样设了 linger=0）。`ZMQ_LINGER=0` 管的是「关掉的 socket 何时归还」，管不了「没关的 socket」，所以上界不能省：现在用 condvar 限时 200 ms，超时就 detach，于是失败的代价是**退回到这次改动以前的样子**，而不是把进程吊死在退出这步。
2. **共享 socket 表必须不被拆** —— `zmq_sockets` 原本是 `CZMQUtils.cpp` 里的普通静态 map，它销毁的时机没人选，在本机排在静态守卫**之前**：守卫去 swap 它时它已经空了（实测一笔 `shared sockets closed: 0`），表里那些 socket 一只都没被关过，而且那是一次 UB。改成函数内 `new` 出来、永不析构的 map（`SharedSockets()`）。
3. **退出期不能碰 `thread_local`** —— 每线程 REQ 缓存是 `static thread_local PerThreadRequestSockets`。从静态守卫里关它的代价是 rpc\|monitor 段 **7 个二进制「用例全过却被判 FAILED」、总用例 114 → 73**（进了汇总打印之前进程就没了）。改由**每条线程在自己离开前**清自己的：`threadHandleMessage` 的出口与 `threadManager` 的两个出口各自调用 `CzmqCloseRequestSocketsOfThisThread()` —— 一个线程能看见自己的缓存、看不见别人的，所以这件事只能由它自己、在它还完整的时候做。
4. **monitor 的 PAIR socket 属于 context，不属于线程** —— 每个 endpoint 一条 monitor 线程、共用这一只 socket。改成「先退出的那个线程关掉它」之后，其余线程拿着已关闭的 socket 继续读事件，monitor 的兜底分支于是把那个 endpoint 的 socket 关掉重建，**服务被杀再起来后就不再被回答**（`testBugHuntRPC` 5 例：`RPCSoak.TakenAwayAndBroughtBackFiveTimes`、`RPCTimeout.*`）。它现在由 `CzmqDestroyContext()` 关闭。

观测到的实际结果：有真实远端服务的客户端进程 term **成功**（`destroyed`）；只有 linger=-1 遗留 socket 的进程走超时分支（`left to itself`）—— 那正是上界存在的理由。`eventfd_probe6.c` 否掉了「`ctx_shutdown` 之后 term 回不来」这个猜想（四种组合都是 0.0–0.3 ms） | 中 | **已修（2026-10-06）**。同机 A/B：HEAD 与本次改动跑 `./tools/runAllTests.sh -t como_linux_x64_aubsan -s -f "rpc|monitor"` 均为 16 二进制 / 15 passed / 0 failed / 1 skipped / **114 例**（二分中每一版的读数见本行第 3 条）。`test/bug_hunting/zeromq` 11/11 连跑 5 次 |

| B29 | `libcore/src/como/core/NativeMonitor.cpp` 的 `GetOwnerToken()`（被 `Unlock → FailedUnlock` 调用） | 一把监视器自己的锁**被同一条线程要了两次**：`Unlock` 开头 `NativeMutex::AutoLock lock(self, mMonitorLock)`，发现这把锁不是自己的之后进 `FailedUnlock`，后者在持着 `Locks::sThreadListLock` 的情况下调 `monitor->GetOwnerToken()`，而它第一句又是 `AutoLock(mMonitorLock)` —— `mMonitorLock` 的构造是 `mMonitorLock(String("a monitor lock"), kMonitorLock)`，**不可重入**，于是这条线程等自己。栈上认得出：`ExclusiveLock` 的 `this` 与 monitor 的 `this` 是同一个地址（它是第一个成员），`futex(val=1, timeout=0x0)`。
**比自锁更糟的是它手里还握着 `sThreadListLock`**：所有要走线程表的线程（`InflateThinLocked → SuspendThreadByThreadId`）一起等下去，整个进程停住 | 高（一出现就是整个进程不动） | **已修（2026-10-07）**：新增 `GetOwnerTokenLocked()`（前提是调用者已持 `mMonitorLock`），`GetOwnerToken()` 现在只是「取锁 + 调它」，`FailedUnlock` 改调它。守护用例 `MonitorOwner.AThreadThatUnlocksWhatIsNotItsOwnIsAnsweredAndComesBack`（`test/bug_hunting/monitor`）：一条线程持锁并**把它加满到瘦锁记不住**（计数只有 12 位，连取 5000 次），于是它必然被写成完整的监视器；另一条线程去解它并不拥有的这把锁。改前那条线程永不回来（**10550 ms 判定 FAILED**，且进程仍能正常退出，不会拖住套件），改后 4 ms 答 `E_ILLEGAL_MONITOR_STATE_EXCEPTION`（`0x80010100`）。
**用例为什么必须让监视器是完整的**：`MonitorExit` 的 `kThinLocked` 支传给 `FailedUnlock` 的 `monitor` 是 **nullptr**，那条路根本不问监视器 —— 用「另一条线程来争抢」造 fats 锁的写法实测**改前也 508 ms 通过**（假绿），因为争抢要自旋到 `GetMaxSpinsBeforeThinLockInflation()` 之后才 inflate，用例等不起也不知道等多久 |
| B30 | `libcore/src/como/core/NativeObject.cpp` 的 `PrettyTypeOf()` | `obj->GetCoclass(mc)` 的返回值没问、`mc` 也没判空就 `mc->GetNamespace(ns)`。没有 coclass 的对象（`new core::SyncObject()` 这种直接造出来的 C++ 对象）让 `mc` 是空的，于是**在打这条诊断的当场 SEGV**（`NativeObject.cpp:64`，读零页）。它只被 `FailedUnlock` 的五条日志调用 —— 一条为说明情况而写的日志把进程带走，与 B24 那两个 walker 同一个形状 | 中（只在被要求说出对象类型时） | **已修（2026-10-07）**：拿不到 coclass 就答 `"an object no coclass is known for"`；`mCcmObject` 为空答 `"null"`。判据就是 B29 那条用例 —— 它当初是踩着这个 SEGV 才走到 B29 的（两者都在同一条诊断路径上） |
| B31 | `libcore/src/como/core/NativeThreadList.cpp` 的 `Unregister()` 顺序（`:374` 的 `self->Destroy()` 在 `:393` 的 `mList.remove(self)` **之前**） | 一条正在退出的线程**还留在线程表里**就去抢 ThreadGroup 那把锁（`Destroy → RemoveFromThreadGroup → ThreadGroup::ThreadTerminated` 正是抢它的地方）。抢不到就永远停在 `Destroy`，也就永远到不了 `mList.remove`。而 `NativeMonitor::Lock()` 的自救 —— 等满 `kOrphanCheckAfterMs`=3000 ms 之后问 `ThreadStillKnown()`，后者用 `FindThreadByToken()` 遍历 mList 比对 token（`NativeMonitor.cpp:296-325`）—— 因为那条线程还在表里而**永远答「还在」**，于是从不打印 `left locked ... taking the monitor over`、也从不接管 → 死锁永久化。
现场（压测开局）：4 条线程堵在同一把 ThreadGroup 的监视器（`SyncObject 0x511000000908` → `NativeMonitor obj 0x5020000000d0`），3 条是正在退出的（`ThreadGroup::ThreadTerminated ← RemoveFromThreadGroup ← Destroy ← Unregister`）、1 条是正在建的（`ThreadGroup::AddUnstarted ← Thread::Init`），**十一条线程里没有一条在栈上握着那把锁**；日志 `waited 3000/6000/9000 ms for 0x…d0, held by thread 26` 就是每 3 秒问一次、每次都答「还在」。
旁证（说明机制本身是好的，只对这把锁失效）：同一份日志里另一把 `0x5210000068f0` **成功**被判孤儿并接管（`left locked by thread 20, which is gone: taking the monitor over`）—— 因为它的持有者已经从 mList 摘掉了 | 高（压测开局硬死锁；12 线程随机场景下约 7% 的轮次命中） | **已修（2026-10-07）**：`NativeThread` 新增 `mUnregistering`（`IsUnregistering()` / `SetUnregistering()`），由 `NativeThreadList::Unregister` 在**最开头**置上 —— 在 `self->Destroy()` 之前、也在 `++mUnregisteringCount` 之前 —— 此后 `NativeMonitor::ThreadStillKnown` 查到这样一条线程就答「不在了」。改的是这个判据而不是 `Unregister` 的顺序：把 `mList.remove(self)` 提到 `Destroy()` 之前会让一条还在跑的线程从线程表里消失（`SuspendThreadByThreadId` 会答 null、`WaitForOtherNonDaemonThreadsToExit` 会算错），而这里要说的正是「它还在表里，但它是要走的」。
守护用例 `MonitorOwner.AMonitorLeftByAThreadThatIsLeavingIsGivenToTheNextCaller`（`test/bug_hunting/monitor`）：**握住这个进程的主 ThreadGroup**（`Thread::GetCurrentThread` → `GetThreadGroup` → `SyncObject::From`；`ThreadGroup` 是 `SyncObject`，而每条线程离开时都要把自己从组里摘掉），于是那条线程走完了 `Run`、进了 `Unregister`、卡在 `ThreadGroup::ThreadTerminated` —— 正在离开、仍在线程表里、且握着没还的监视器。判据是另一条线程能否拿到那把锁。改前 **FAILED（16070 ms，等满 15 秒上限）**，且日志**逐字复现压测现场**：`waited 3000 / 6000 / 9000 ms for 0x5020000023f0, held by thread 2`；改后 **OK（3004 ms）**，日志是 `thread 2 is still in the thread list but is leaving` → `taking the monitor over from it`。**那把锁必须是完整的监视器**（递归取 5000 次撑爆瘦锁的 12 位计数）：瘦锁那条路根本不进孤儿检查，只会永远自旋。
（压测里的取证方法仍留着：父 shell 判活 + `exec gdb -p`，脚本 `/home/xilong/hd8t/tmp/como-probe/rollp.sh`；本条现在有确定性用例，不必再靠它） |
| B32 | 被挂起的线程等一个不会再来的恢复（`NativeThreadList::SuspendThreadByThreadId` 与 `NativeThread::TransitionFromSuspendedToRunnable`） | 挂起者先没了（或自己卡在别处），被挂起者就在 `TransitionFromSuspendedToRunnable` 里无限期等下去（`futex(timeout=0x0)`，栈上 `self=0x0`）。`SuspendThreadByThreadId` 那边**有**超时保护（`mThreadSuspendTimeoutNs`，超时会 `ModifySuspendCount(soa.Self(), -1)` 并答 nullptr），所以「永久挂起」意味着挂起者**在走到超时那一步之前就没了**。B29 修好之前正是这样：自锁的那条线程握着 `sThreadListLock`，4 条准备挂起别人的线程连表都进不去，它们要挂的目标就永远醒不过来 | 高 | **已修（2026-10-07，但这一条没有确定性用例，见下）**：`NativeThread` 新增 `mSuspendRequesterToken` —— `ModifySuspendCountInternal` 在每次 delta>0 时写下是谁在要求挂起（suspend count 归零时清掉），「谁」是那个线程的 token 而不是指针，理由与监视器记 `mOwnerToken` 是同一个（见 B26 那条）。`TransitionFromSuspendedToRunnable` 在**进入等待之前**（还没有取 suspend count 锁的时候，因为登记一条线程是先取线程表锁、后取 suspend count 锁，反过来取会有死锁）问一遍：本线程正在离开（B31 那个 `IsUnregistering`）**并且**要求挂起它的那条线程已经不在线程表里了 —— 那就自己把挂起放下（`ModifySuspendCount(-1)` 直到归零），记一笔日志，继续走完离开。
两条边界是刻意的：**要求挂起的人还活着时不自己放下**（它还会回来 `Resume`，替它把挂起摘掉会让它以为这条线程还站着不动 —— `NativeThreadList::Resume` 里 `CHECK(thread->IsSuspended())` 会就此 abort）；**自己挂自己的**（`SuspendAll` 经 `Register` 走的那条路）写下的是自己，当然还在，也不放下。
**为什么没有确定性用例**：挂起只能由运行时自己发起（`InflateThinLocked` 为把瘦锁写成完整监视器而挂起持有者），要造就得让「发起挂起的线程在挂起之后、在 `Resume` 之前消失」，而那条路径上没有一处是测试能插进一把锁的地方。所以这一条只有代码论证 —— 与 B4 的 `isFull`/`isEmpty` 同一条规矩：造不出判据就不编一个假的。它能被观察到的地方是压测（修复前 12 线程随机场景下约 7% 的轮次命中这一类） |
| B33 | `Thread::NativeSetName` 的「挂起 — 改名 — 恢复」不是原子的（`Thread.cpp:643-655`；这是 `SuspendThreadByPeer` 除了 inflate 之外**唯一**的另一个调用点，`Thread::SetName` 是公开 API） | 挂起 A 成功之后、到 `threadList->Resume(thread)` 之前，调用者若永久阻塞（那一步之间有一个 `ScopedObjectAccess soa(self)`，转 Runnable 要取 mutator lock 的 shared，有人握着 exclusive 不放时它就一直等），A 的挂起就再没人解除；若 A 当时正在 unregister（B31 那条路），它就停在 `TransitionFromSuspendedToRunnable` 里等下去 —— **症状与 B32 逐字相同，但挂起者还在线程表里**，所以 B32 那条自愈（只在挂起者不在表里时才动手）治不了它 | 低（要 mutator lock 被永久持有；本机从未观察到，压测抓到的那两次都是「挂起者已经不在」的形状） | **未修，也不打算照 B32 那条的法子修**：(1) 测试造不出判据 —— `SetName` 是一个完整的「挂起+恢复」调用，测试无法在「挂起成功到 Resume」之间插进阻塞，那一步卡不卡取决于 mutator lock，不在测试的掌心里。(2) 放宽 B32 的自愈条件（挂起者还活着也自愈）也不行：`Resume` 里有 `CHECK(thread->IsSuspended())`，替还活着的挂起者把挂起摘掉，它回来 Resume 时就撞在这个 CHECK 上。真要修得改这一段的所有权 —— 给「挂起—操作—恢复」这类序列一个超时，或让 `Resume` 容忍计数已经归零 —— 那是另一件事 |

## C. 不能碰 / 不要随便改的地方

| 位置 | 约束 |
|---|---|
| `interface IInterface` 的四个方法 | 它们的 `CMetaMethod` 是手工造的、没有 metadata；碰 Nothing 会波及 § RPC 的 `methodIndex + 4`（见 `design-decisions.md` §18） |
| `ThreadPoolZmqActor` 的 worker 数（`ThreadPoolZmqActor_MAX_THREAD_NUM`，默认 1） | 放宽没有任何实测收益，且会让 soak 红（`design-decisions.md` rejected 表） |
| `HashUUID`（只用后 8 字节） | 不是瓶颈（零碰撞实测） |
| 静态单例的析构安排 | `ThreadPoolZmqActor::sStopTheThreads` 依赖「同 TU 内声明顺序」；移动它的位置等于移除这个功能 |
| `RefBase` 的 `operator new/delete`（含 placement 版） | 少了哪一个都会让某个 coclass 的分配/释放不配対 |
| `InterfaceProxy::ProxyEntry` | 必须 `no_sanitize_address` / `no_sanitize("thread")`（`rpc.md` §9） |
| `String::String(const char* string, Integer byteSize)` 对 `byteSize < 0` 走 `strlen(string)` | **不要为了某一个调用方改它**（2026-10-02 试过一次、按用户意见撤回：它有别的调用方依赖这个语义；为 `AbstractStringBuilder::Substring` 改它会让别处出错）。负的个数是「调用方自己算错了」——拦它要在调用方（Substring 现在在交出去之前就拒），不在这里 |

## D. 想接着做的 TODO（按价值排序）

1. **摇号验证 B31 / B32，并看看还有没有第三种**（两条都已修：B31 有确定性用例，B32 只有代码论证）。
   **已经摇完，与基线同规模**：48 轮（12 线程随机、duration 10 s 的短轮，父 shell 判活 + `exec gdb -p`），
   **0 次卡住、0 条 monitor 警告**（`waited N ms` / `left locked` 一条都没有）。
   基线是 B29/B30 修好之后摇的那 48 轮 —— **48 轮里出 2 次**，两次都是 B31/B32 的形状、无一是 B29 那一种。
   按 4.2%/轮算，48 轮的期望是 2 次、一次都没出的概率约 13%，所以这是**有分量的正向证据，但仍然不是证明**：
   它说的是"再没见过那种形状"，而证明靠的是 B31 那条确定性用例（改前 FAILED 16070 ms、改后 OK 3004 ms）。
   B32 没有用例，它身上的证据只有这两样：代码论证 + 这 48 轮。
   压测脚本与取证方法见 testing.md，脚本 `/home/xilong/hd8t/tmp/como-probe/rollp.sh`（跑之前要起
   servicemanager 与三个 `--name rpcserviceZMQ1/2/3` 的服务；**跑完记得 pkill**，它们不会自己退）。
2. **B5（ZMQ 退出期 teardown UAF）**：按前一轮设计过的探针做——「起服务 + 让另一个进程在它退出时继续发请求」，
   这样退出期还在跑的才是运行时自己的线程，而不是探针自己的 feeder。（B6 那一半已修，见上表。）
2. **A3**：先想清 CFSO 过期该由谁驱动，再落地。
3. **A1**：如果哪天又见到 `GetThreadId ← NativeMonitor::Lock` 形状的栈，按 A1 里的方法先把两条假设分清楚。
