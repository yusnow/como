# design-decisions.md —— 为什么是这样

本文只写「**为什么**」，因为这是最难从源码恢复的东西。每条都带状态标记；
被否掉的方案（Rejected）同样重要：它们是会重蹈的坑。

---

## 目录

| # | 决策 | 状态 |
|---|---|---|
| 1 | CDL + 代码生成 | Current |
| 2 | ID 由名字派生 | Current |
| 3 | 两套引用计数（RefBase / LightRefBase） | Current |
| 4 | 基础类型用 builtin typedef | Current |
| 5 | ID 相等只看 UUID | Current（有风险） |
| 6 | 数组 / 动态值用 Triple + SharedBuffer | Current |
| 7 | Char 用 UTF-32 | Current |
| 8 | ECode 位布局 | Current |
| 9 | 元数据随 .so 走、惰性构建 | Current |
| 10 | 惰性构建用 atomic 标志 | Current |
| 11 | 线程号会复用 → token（号 + 世代） | Current |
| 12 | ZMQ 每线程一只 REQ socket | Current |
| 13 | 单例用裸指针、永不析构 | Current |
| 14 | 日志：thread_local 缓存 tid 与日期串 | Current |
| 15 | `mHotCode` 是方法级热度 | Current |
| 16 | 出货配置默认日志级别 DEBUG | Current（代价已知） |
| 17 | 服务不被 ReleaseStub 注销 | Current |
| 18 | 24 字节调用头、`methodIndex + 4` | Current |
| — | 曾经试过并被否掉的方案（清单） | 见文末表格 |

---

## 1. CDL + 代码生成　`Current`

**要解决**：C++ 没有反射、没有统一的 ABI/签名字节；手写一套「既能在本地直接调、又能被 FFI/ArkTS/RPC 调用」的边界样板，规模一上来就写不动也写不对。

**方案**：契约写在 `.cdl`（类 Java 形状的接口描述），`cdlc` 生成：接口抽象类、`coclass` 的 `CreateObject`、`Component` 所需元数据字节、以及 `_comointfs.h`。

**为什么不手写**：CDL 注释里写明了目标——同一份能力要能「穿过 C++、FFI、ArkTS 和 RPC」同一形状。手写不可能保证四种消费者看到同一份签名。

**代价**：改生成逻辑必须重建宿主 `cdlc` 并重编所有树（`context.md` §4）；`cdlc` 的 `add_custom_command` 缺 `DEPENDS`，改了 `.cdl` 常常不重新生成元数据。

## 2. ID 由名字派生　`Current`

`ComponentIDfromName` / `CoclassIDfromName` / `InterfaceIDfromName` 从「模块名 / namespace::name」算出 UUID（内部用 CityHash128）。

**为什么**：跨进程、跨语言都要一致地指认同一个接口；给每个接口手搓 UUID 不可维护，而名字本来就必须唯一。
**代价**：UUID 是由 `int/short/char` 组成的结构，对齐是 4，不是 8 也不是 16。

> **由此产生的典型 bug**：`HashUUID` 曾写 `*(Long*)&key.mData4`，`comoobj.cpp` 四处写 `*(uint128*)&cid.mUuid.mData1`——只有自己恰好对齐时才合法。现一律 `memcpy`（`comouuid.cpp`、`comoobj.cpp`）。
> **规则**：不要对 UUID 做任何类型双关/取地址强转，用 `memcpy`。

## 3. 两套引用计数　`Current`

* `RefBase`：带 weak 引用实现（类似 Android `RefBase`），有 `AttemptIncStrong` / `OnFirstRef` / `OnLastStrongRef`，支持 `OBJECT_LIFETIME_WEAK`。`Object` 拿它。
* `LightRefBase`：只有一个 `std::atomic<Integer> mCount`，便宜，也是绝大多数 coclass 的选择。

**为什么留两套**：Runtime/平台层那少数对象需要「能被弱引用、并且最后一刻才终结」的语义（`OnLastStrongRef` / `OBJECT_LIFETIME_WEAK`）；普通 coclass 不需要，中间那层 indirection 就是纯开销。
**来源**：RefBase 是从 Android 移植来的（头文件里有 AOSP 版权块：Copyright 2016 The Android Open Source Project），不是本项目的发明。
**代价**：`AddRef(HANDLE id)` 里的 `id` 是给调试/追踪用的标记（`DEBUG_REFS`），不是 owner 标识，别指望它参与语义。

## 4. 基础类型用 builtin typedef　`Current`

`comotypes.h` 明确写了为什么不写 `typedef int32_t Integer;`：

> 「直接这么定义会造成与使用标准 C/C++ 类型定义的函数签名不匹配。」

所以系列别名是 `typedef int Integer; typedef int ECode; typedef bool Boolean; typedef uintptr_t HANDLE; typedef char32_t Char;`

**代价 / 约束**：`Boolean` 是 `bool` 而不是 `uint8_t`——写 JSON/parcel/printf 时按 1 字节处理就会错位；
不要用 `intN_t` 去「修正」这些别名，签名会裂。

## 5. ID 相等只看 UUID　`Current`（有风险）

```cpp
inline bool operator==(const CoclassID& a, const CoclassID& b) {
    return !memcmp(&a.mUuid, &b.mUuid, sizeof(UUID));   // mCid 不参与
}
```

`CoclassID` / `InterfaceID` 里都有 `const ComponentID* mCid`，但 `operator==` 只比 UUID。

**为什么（推测）**：这样跨进程、跨组件加载的 ID 才可比：同一 UUID 在另一进程里 `mCid` 指针必然不同。 *Status: 推测——源码没有写理由。*
**风险**：同一 UUID 分属两个不同组件时会判为相等。**还没有遇到过**，但改 ID 语义前先确认这条是否还成立。

## 6. 数组 / 动态值用 Triple + SharedBuffer　`Current`

`Triple { void* mData; Long mSize; TypeKind mType; }` 承载一切动态类型值（反射调用的参数、容器元素）。
数组本体是 `SharedBuffer`（`comoshbuf.h`）：`Array<T>` 的 `mData` 指向 `SharedBuffer` 的数据区，引用计数共享。

**为什么不每个值各自 `new`**：同一个数组要在 proxy / stub / 多个容器之间传递而不深拷贝；`Triple` 的 `AllocData` / `FreeData` 与 `Array` 的析构（`DeleteTriple`）都走这条共享路径。

**Invariant**

```text
Invariant:  Triple::mSize 是「元素个数」，不是字节数；字节数 = mSize * sizeof(元素类型)。
            元素类型以 triple.mType（数组自己说的 kind）为准，不是以方法声明的 kind 为准。
Violation:  TripleHexDump 曾按方法声明的 elemSize 走 mSize 次：声明比实际宽 → 越过缓冲区读别人的字节（ASan heap-buffer-overflow）；
            声明比实际窄 → 只显示前 1/8（Long）/1/4（Integer）；且 switch 按 elemSize 分支，
            TypeKindSizeOf(Float/Double) 返回 4/8（正数）→ case -4/-8 永不可达 → 浮点数组被当十六进制打印。
Reason:     两者不一致时（动态类型参数、.cdl 声明与实收不符）声明不可信；字节必须按实际 kind 算。
Fix:        unit = TypeKindSizeOf(triple.mType)；bytes = mSize * unit；按 kind 格式化。
Regression: test/bug_hunting/monitor（4 例）。
```

**关联陷阱**：空数组也要让出原先持有的一切——`FreeData` 必须在 size==0 时仍然释放旧缓冲（提交 `ba9a7e8c`）。

## 7. Char 用 UTF-32　`Current`

`typedef char32_t Char`。**为什么**：随机访问 O(1) 且不需要代理对处理；COMO 的字符串模型都以它为前提：一个元素就是一个完整的字符单元，随机访问不需要解码。
**代价**：外部是 UTF-8/16 时要转换（`ucase*.h`、`comostring.cpp`），存储成本 4 倍。别在 I/O 边界上假设两者同构。

## 8. ECode 位布局　`Current`

```text
bit31 严重位(0成功/1失败) │ bit30 COMO/自定义 │ 27..16 Facility │ 15..8 Namespace │ 7..0 Code
NOERROR = 0；SUCCEEDED(E) = !(E & 0x80000000)
```

**为什么**：所有错误都走返回值，不用异常；位布局让「哪个子系统/命名空间」能从一个 int 里读出来，
库 authors 用 `MAKE_LIBC_ECODE_ERRNO(ns)` 直接把 errno 打包进去。
**约束**：`FAILED(ec)` 必须显式检查；见 `coding-rules.md`「不许丢弃别人的回答」。

## 9. 元数据随 .so 走、惰性构建　`Current`

cdlc 生成的元数据是**字节**（序列化形式），编进组件的 `.so`；运行时反序列化（`MetadataSerializer`），
但 Coclass/Method/Parameter 这些子结构是**用到才建**的。

**为什么**：`.so` 里如果有数百个 coclass 与数千个方法，加载时全部实例化代价过高，多数进程一辈子用不到几个。
**代价 / 由此产生的一整类 bug**：惰性构建的并发正确性。见下条——它是本仓库被反复踩到的模式。

## 10. 惰性构建必须用独立的 atomic 标志　`Current`

正确的模式（`CMetaMethod::BuildAllParameters`，`CMetaInterface` / `CMetaCoclass` 同）：

```cpp
if (! mParametersBuilt.load(std::memory_order_acquire)) {   // 快路径：一次 relaxed 读
    lock();
    if (! mParametersBuilt.load(std::memory_order_relaxed)) {
        …逐槽填…
        mParametersBuilt.store(true, std::memory_order_release);   // 最后一个槽填完才写！
    }
    unlock();
}
```

**为什么不采用更自然的写法**：早先的模式是「看第 0 个槽有没有填」当标志，且第一个检查在锁外。
槽 0 是**最先**填的：构建者刚写好槽 0、槽 1..N-1 还是空，别的线程就跳过加锁拿着半截列表去用了。

```text
Bug pattern   无效双重检查加锁（invalid double-checked locking）
Root cause    把「容器第一个元素非空」当作「容器已建好」
Why missed    多数情况下测不出来：单线程、以及多线程同时到达，都是绿的；只有「错峰到达」才会有人撞进那个窗口
Fix           std::atomic<bool> 标志 + acquire/relaxed/release，最后一个槽填完才 release 写（提交 da83fd5e）
Regression    test/bug_hunting/reflect 的 ReflectConcurrent.ParametersAskedForTheFirstTimeByManyThreadsAtOnce
Similar code  CMetaConstructor::BuildAllParameters、CMetaEnumeration::BuildAllEnumerators（同模式，一起修的）
```

**另一半约束**：`CMetaMethod::BuildAllParameters` 还必须判 `nullptr != mMetadata`。
`como::IInterface` 的四个方法（`AddRef/Release/Probe/GetInterfaceID`）是 `CMetaComponent::BuildIInterface()` 手工造的，
没有元数据但槽位已填好；只判标志会让它们去解引用空元数据（与 `CMetaInterface::BuildAllMethods` 里那个 `if (nullptr != mMetadata)` 同理）。

## 11. 线程号会复用 → token（号 + 世代）　`Current`

线程号只有 16 位会被回收再利用；持有监视器的线程一走，下一批线程可能拿到同一个号。

**方案**：`NativeThreadList` 里每个号一个世代号；`AllocThreadId` 返回「号 | 世代<<16」的 token，
`NativeThread` 记住自己的 `mTls32.mThreadToken`，`NativeMonitor` 只在写 owner 的那一刻把它写下（`mOwnerToken`）。
此后任何人（包括持有者的 destruction 路径）都不许为此去解引用 owner 指针。

**为什么不那么写会出事**：见下面的 Bug pattern。

```text
Bug pattern   监视器的主人已经死了，代码还去问它的话（use-after-free）
Root cause    NativeMonitor::mOwner 是裸指针，线程死亡时无人清理；孤儿分支（等待满 3 s 后走）
              与 FailedUnlock 诊断会读 owner->GetThreadId() / owner->ShortDump()
Why missed    只在「长时间高并发 + 线程大量起落 + 等待者真的熬过 3 s」时才出现；
              而且容易误诊：多数人先怀疑 TLS/TSD 残留；本项目三代探针证明那条路是干净的
Fix           (a) 不再问 owner（4b42c82d）；(b) 判「还在不在」按 token（号+世代），不按号（3265cf78）
Regression    test/bug_hunting/monitor 的 AMonitorLeftBehindByAThreadThatIsGone… / …WhoseNumberHasBeenGivenAway…
待确认        docs/issues/libcore-native-thread-uaf.md 记的是另一份猜测（TLS 残留在 sPthreadKeySelf），
              该文状态仍写「未修」；它与上面这条已确定的复现路径各是什么关系，见 known-issues.md —— Needs confirmation
```

## 12. ZMQ 每线程一只 REQ socket　`Current`

* **旧实现**（已废）：`CZMQChannel::Invoke` 第一句 `ZmqTransactionLock transaction(mServerName.string())`，把打包+发送+等回答+解包整个来回罩在 endpoint 级锁里。
* **为什么那是不对的**：限制不是「第二个调用得等着」，而是「两个调用不能共用一只 socket」——REQ 要求严格 send→recv 交替。N 只 REQ 各自连同一 peer，各自维护一来一回，完全没问题。
* **现在**：`static thread_local PerThreadRequestSockets`（`CZMQChannel.cpp`），线程走了不能留连接；发送失败/收不到回答时丢弃重建（半包状态的 REQ 此后只答 EFSM）。
* **硬约束**：**不要写 `mSocket` 成员**——多线程共用一个 channel 对象时会互相覆盖。
* **证据**（release 树，跨进程 ZeroMQ，最小调用 TestMethod1）：线程数 1/4/8/16 的吞吐，改前 23.3k / 16.2k / 20.1k / 21.9k per second（线程加多少都不涨，p99 一路到 3.3 ms）；改后 17.3k / 67.2k / 131.4k / 122.8k，p99 降到 97 / 53 / 160 µs。单线程基本不变，多线程 4-6 倍。

## 13. 单例用裸指针、永不析构　`Current`

```text
曾被否掉：AutoPtr<TPZA_Executor> TPZA_Executor::sInstance = nullptr;   ← Deprecated 写法
症状：另一个 TU 的全局对象（Remote 工厂）在 main() 之前索取实例 → 池被建一次；
      随后本 TU 的动态初始化把指针写回 null → 从那时起所有人拿到第二个池；第一个成为孤儿
      （它的 handler 线程、管理线程都还在跑，而且 CoStopAll 永远停不到它）
现在：TPZA_Executor* sInstance（零初始化的裸指针）+ 从不析构（静态析构期再也看不见它）
```

**连带**：要在「静态析构期」做事，唯一可靠的位置是**同一 TU 内、声明在被测静态量之后**的守卫对象的析构函数
（`ThreadPoolZmqActor::sStopTheThreads`）。`atexit` 处理器在库静态析构之前就跑完了，放那儿没用。

## 14. 日志：thread_local 缓存 tid 与日期串　`Current`

每次写一行日志都要 `syscall(SYS_gettid)` + 两次 `strftime` + `localtime_r`。改后：tid 用 `thread_local`，
日期/时区按秒变化时重算（`comolog.cpp`）。

**为什么值得改动**：出货配置默认 DEBUG，stub 每次调用写一行；这一行一度占一次 local RPC 的六成以上。
见 `performance.md`。

## 15. `mHotCode` 是方法级热度　`Current`

`CMetaMethod::mHotCode`（当前是普通 `Integer`，见下面的差异说明）表示**这个方法**已被完整调过一次。写点是 `CStub.cpp`（一次调用成功之后写 1），读点是本次调用清单（`CStub.cpp:85` 继承给清单）。
它跳过的是三项检查（index 越界、`TypeKind`、`IOAttribute`），三者答案都来自方法自己的元数据，与这一次请求无关。

> **曾经犯过的错（Rejected）**：把它改成「写在本次请求清单上、用完即弃」并删掉这个字段——等于让此后所有调用方永远从头问起。已撤回（`804d6e56`）。
> **边界**：热度由 stub 自己填的那份清单继承；`CreateArgumentList` 交给普通调用方的清单仍从零问起。用例 `ReflectHot.WhatACallOverRPCLeavesBehindForTheNextCaller` 守的就是这一点。
>
> **差异（Status: Needs confirmation）**：历史结论写的是「已改成 `std::atomic<Integer>`」（提交 `fa957f92`，有 TSan 前后对照），
> 但 `fa957f92` 在 11 分钟后被 `32f65ec0` 原样回滚（回滚没写理由），**当前代码是普通 `Integer`**。
> 于是「多条线程同时写同一个 int」这个形式上的数据竞争仍然存在。详见 `reflection.md` §6。

## 16. 出货配置默认日志级别 DEBUG　`Current`（代价已知）

默认级别是 DEBUG，stub 每次调用写一行。**量的时候先 `Logger::SetLevel(0)` 再看结构成本，否则测出的是日志成本。**
（曾经的优化把这一行的成本从每调用 265 ns 压下来；不关日志就永远量不到真正的结构成本。）

## 17. 服务不被 ReleaseStub 注销　`Current`

客户端放开一个远端对象会走 `Object_Release` / `ReleasePeer`（`IProxy::ReleaseStub`），
早先两条路径都会 `UnregisterExportObjectById`，连 `AddRemoteService` 放上去的服务也删。

**症状**：「先跑一遍普通客户端、再跑并发客户端」时后者全红——servicemanager 里名字还在、服务进程还活着，
但服务端答 `GetComponentMetadata: Bad eventCode 0x80000007`。

**为什么服务必须留下**：服务是**多个调用方共用**的导出对象，一个调用方放开它不等于不存在别人还在用；
它的生命周期属于把它注册进来的那个人（`AddRemoteService`），不属于任何调用方。

**怎么知道谁是服务**：唯一说得准的地方是 `CZMQInterfacePack::SetServerName`（`AddRemoteService` 正是这么做的），
注册表据此打标 `MarkExportObjectAsService` / `IsExportObjectService`（RPCType::Remote 的 set）。
服务是 daemon，也不再按非 daemon 规则去挑 worker。（提交 `37e577a5`）

## 18. 24 字节调用头与 `methodIndex + 4`　`Current`

请求包布局（`CProxy::ProxyEntry`）：

```text
[Integer RPC_MAGIC_NUMBER][Integer interfaceIndex][Integer methodIndex + 4][Long uuid64][…参数]
       scalars 在 parcel 里按 8 对齐 → 三个 Integer 之后 Long 从 16 开始 → 无参数时调用头 24 字节
```

回包：`[Integer magic][Long uuid64][…返回值]`，stub 侧 `SetDataPosition(8*2)`，unmarshal 侧走 `8*3`。

* **`+4` 的来源**：每个接口的方法表前四个是 `IInterface` 自己那四个（`AddRef/Release/Probe/GetInterfaceID`），
  调用方拿到的 index 从这之后的第一个算起，所以到元数据里要 +4。
* **而且这个值在代理建成时就缓存在 `InterfaceProxy::mMethods` 里**：每次调用都去问元数据等于两份虚调用 + 一次「列表是否建好」 + 两次引用计数写入。
* **20 字节调用头曾经看起来「能用」**，只是因为服务端当时把那次失败的 `ReadLong` 忽略掉了——这类「这样写也能过」的假象是本 Repository 反复出现的坑。

---

## rejected.md —— 曾经试过、并被证据否掉的方案

| 方案 | 结论 | 否掉的理由 |
|---|---|---|
| `CPCI` 的 `RunnableKeepAlive`（runnable 自己 RAII 持值） | Rejected | 探针上的 UAF 消失了，但套件变红：释放发生在 `Run()` 末尾，之后线程池 `Worker::~Worker` → `AutoPtr<Runnable>` → `LightRefBase::Release` 写进已释放内存。**引用属于池（Worker），不属于 runnable 自己。** |
| 把静态容器改成「永不析构的引用 / union」治 ZMQ teardown UAF | Rejected（对本场景无效） | 报告率维持 4/10；而且早期那个「0 报告」版本其实是**功能已死**（UBSan: member call on null pointer，全局对象在静态初始化前索取实例），套件 177/177 FAILED。**0 报告有可能意味着「东西用不了了」，一定要先确认功能还活着。** |
| atexit 里收 ZMQ 池的线程 | Rejected | 位置不对：库静态析构在 atexit 之后。正确的位置是同 TU 内声明顺序在后的守卫对象。 |
| 跟着客户端并行度放宽服务端处理线程数（`ThreadPoolZmqActor_MAX_THREAD_NUM`） | Rejected | 客户端还在排队时，服务端 1→8 吞吐毫无变化；客户端修好后，服务端保持 1 也照样 4-6 倍；调到 4 每进程多占 3 线程+若干 socket 却无收益，且立刻让 soak 变红（filesBefore 25→27）。默认值保持 1。 |
| 认为 `HashUUID` 只用 UUID 后 8 字节会把元数据哈希到一个桶 | Rejected | 实测 libcore.so 全部 ID：uuids=527、distinct HashUUID=316、distinct low8=316、map size=316 → 527 项里只有 316 个不同 UUID（同一 interface 被多个 coclass 实现会重复收集），**零碰撞**；100 万次 Get = 5.3 ns/次。不是瓶颈，别动。 |
| 用崩溃率（n/20）衡量改动效果 | Rejected（方法层面） | 同一份代码在不同时间可以是 3/10、6/10、9/20。**不要跨时间比崩溃率**；改用确定性计数（`/proc/self/task` 的线程数、`/proc/self/fd` 的条目数、故障地址比对）。 |
| gdb 跟 teardown 崩溃 | Rejected | gdb 自身扰动时序，4 次都没复现；且 Asan 退出期的报告永远只有三行 header+ERROR+READ 行（`symbolize=0`、`halt_on_error=0`、`sleep_before_dying` 都没用，别再试）。 |
| 靠读 Asan 栈定位 teardown 的 UAF | 部分失效 | 栈经常不可用；有效替代是把**故障地址**与代码打印出来的地址做匹配（`&mWorkerList[i]`、`&worker->lastAccessTime` 之类）。 |
