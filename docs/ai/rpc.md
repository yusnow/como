# rpc.md —— Proxy / Stub / Parcel / 通道

State: **Current**。

---

## 1. 三种调用形态

| 形态 | 路径 | 用了 parcel 吗 | 用途 |
|---|---|---|---|
| 本地直调 | 调用方 → 虚函数 → 实现 | 否 | 进程内的常规调用 |
| Local RPC | `CoCreateStub(obj, RPCType::Local, stub)` → `stub->Invoke(argParcel, resParcel)` | 是 | 序列化边界测试、带 monitor 记录的调用 |
| 跨进程 RPC | `CProxy` → 通道（DBus / ZeroMQ / Binder）→ 服务端捕捉线程 → `CStub` | 是 | 真正的跨进程 |

**三者共享同一套 proxy/stub + parcel**，所以改 parcel 布局或 unmarshal 逻辑时，三种形态都要考虑。

## 2. 包格式（已与当前代码核对）

请求（`CProxy::ProxyEntry`）：

```text
[Integer RPC_MAGIC_NUMBER][Integer interfaceIndex][Integer methodIndex + 4][Long uuid64][参数…]
             4               4                       4                        8
   parcel 里标量按 8 对齐 → 三个 Integer 之后 Long 从偏移 16 开始 → 没有参数时调用头是 24 字节
```

回包（`CStub` 侧）：

```text
[Integer RPC_MAGIC_NUMBER][Long uuid64][返回值/出参…]
   读取结果时 SetDataPosition(0) 读 magic，然后 SetDataPosition(8 * 2) 才开始读结果
   （unmarshal 那边自己是 SetDataPosition(8 * 3)）
```

> **Invariant**
>
> ```text
> Invariant:  调用头的长度是 24 字节（不是 20）。
> Violation:  手写 parcel 只写 20 字节头（Integer+Integer+Integer 然后立刻 Long）。
> Reason:     标量 8 对齐；20 字节的写法「看起来能用」只是因为服务端把那次失败的 ReadLong 忽略掉了。
> ```

> **Invariant**
>
> ```text
> Invariant:  方法索引到元数据里要 + 4（methodIndex + 4）。
> Violation:  用调用方给的 index 直接问元数据。
> Reason:     每个接口的方法表前四个是 IInterface 自己那四个方法。
>             这个值在代理建成时就缓存在 InterfaceProxy::mMethods —— 不要在每次调用时重问元数据。
> ```

### 2.1 字节序与对齐（三条通道共用的唯一约定）

`CDBusParcel`、`CZMQParcel`、binder 侧的 parcel 共用同一套布局，`WriteAligned<T>() /
ReadAligned<T>()` 与 `Write() / WriteInplace()` 分工如下：

* **标量**：先用 `ALIGN8` 把位置抬到 8 字节边界，再落 `sizeof(T)` 个字节
  （`CDBusParcel.cpp:1344 / 1366`）；
* **变长块**（String、Array、整块结构体）：写入后把位置按 `ALIGN4` 补尾
  （`CDBusParcel.cpp:1105-1125` 的 `len <= ALIGN4(len)`、`1163` 的 `padded`）。

第 2 节那个 24 字节头就是这两条的直接后果：三个 Integer 占 12 字节，`WriteAligned<Long>`
把位置抬到 16 才肯写。

> **Invariant**
>
> ```text
> Invariant:  parcel 里的多字节标量是本机字节序 —— parcel 不做任何转换。
> Violation:  以为落线的是网络字节序，或者反过来以为可以直接 memcpy 一个
>             #pragma pack(1) 的结构体当参数。
> Reason:     `grep -rn 'ntohl\|htonl\|bswap' como/runtime/rpc/` 一条都命中不了。
>             同机跨进程因此从来不出事；不同字节序的机器之间至今没有转换器，
>             这是既存约束，见第 10 节。
> ```

> **注意**
>
> `como/runtime/util/int64.h` 的 `Int64` 是 `#pragma pack(1)` 的 union，它说的
> 是**内存里**一个 8 字节值内部的字节排布，跟上面的对齐规则不是一回事：拿它
> 去推算 parcel 里的偏移是错的（parcel 的 `WriteAligned<Long>` 会抬到 8 字节边界，
> 而 `Int64` 作为结构体成员只按 1 字节对齐）。它自身怎么用是安全的，见那个文件里的注释。

### 2.2 `dbus_message_iter_append_fixed_array` 的第三个参数（实测，dbus 1.12.20）

这条的形状是「看着该传数据，其实要传指针的地址」。全仓 11 处调用点都是后者，
**不要去把它们"修"成前者**——那样会死在现场。

```text
value == 「指向数据的那个指针」的地址，不是数据本身
libdbus 对它做的是 *(void **)value
```

实测（本机 libdbus 1.12.20，`DBUS_TYPE_BYTE`，`n_elements = 4`，payload = `"ABCD"`，
探针 `/home/xilong/hd8t/tmp/como-probe/append_fixed_array.c`）：

| 传进去的 | 结果 |
|---|---|
| `&ptr`（ptr 是指针变量，指向 payload） | ✓ 上线 `41 42 43 44` |
| `ptr` | ✗ SEGV，崩在 `_dbus_string_copy_len` |
| `payload`（数组名，值＝首址） | ✗ SEGV |
| `&payload` | ✗ SEGV |

于是：

* **有指针/句柄变量**：传它的**地址**。`HANDLE resData`（`uintptr_t`）经 `GetData()`
  拿到的是数据地址，`&resData` 正好是「装着地址的八字节」的地址，libdbus 解一次就到数据。
* **有数组名**：先 `const void *p = arr;`，再传 `&p`。直接传 `arr` 或 `&arr` 一样错
  （两者数值相同，所以犯的是同一种错）。
* **`append_basic` 里是反的**：`append_basic(&iter, DBUS_TYPE_STRING, &str)` 要的就是值本身的地址。
  两个 API 挨得很近，`DbusUtils::SendSignalWithArray` 里同一个 `data` 变量两种用法并存，
  那是正确写法，别为了"统一"改掉一边。

已逐个核对为正确形式的调用点：`CDBusChannel.cpp:613 / 782 / 1401 / 1516`、
`monitor/DbusUtils.cpp:209`、`tools/comonitor/main.cpp:774`、
`test/runtime/rpc/clientMonitorDBus/main.cpp:179`、
`servicemanager/{lib,exe}/linux/ServiceManager.cpp`。

> **Invariant**
>
> ```text
> Invariant:  append_fixed_array 的 value 传「指向数据的指针」的地址。
> Violation:  传数据本身 —— 数组名，或 GetData() 给回来的句柄的值。
> Reason:     libdbus 读 *(void **)value；给它数据，它就 deref 数据的头八个字节，
>             当场 SEGV 在 _dbus_string_copy_len 里（不是写出错的值，是直接炸）。
> ```

## 3. Proxy 侧

```text
InterfaceProxy::ProxyEntry()
  GET_REG() 抓调用方的参数寄存器（compile 时必须 no_sanitize_address / no_sanitize("thread")，见 §9）
  → 找到 interface(method) → 打包 argParcel → 选路径：
      未声明超时（mTimeout == 0）：本线程直接 mChannel->Invoke，并用 CallTimeout 把截止期传给传输层
      声明了超时：交给 ThreadPoolChannelInvoke（TPCI）的一个 worker
  → 回包：resParcel->SetDataPosition(0) 读 magic，SetDataPosition(8*2) 读结果
  → 数组类参数用 CheckArrayElementKind(param, array) 核对元素类型
```

* 超时的单位是**微秒**（CDL 里 `const Long timeout`）。
* 直发 vs 线程池是**量化后的决策**（`performance.md`）：24 个调用者，
  线程池版 38k calls/s（worker 是并发上限，8 个 worker 让 24 个调用者排队），直发+连接数放宽后 55k。
  声明了超时的调用**必须**走 worker：正在被阻塞的调用不可能「被收回」。

## 4. Stub 侧

```text
InterfaceStub::Invoke(argParcel, resParcel)
   UnmarshalArguments → 每一项都要问 ECode；失败就返回，不要「记一条日志然后照常调用」
  → 调用目标方法
  → 把返回值/出参写进 resParcel：WriteInteger(RPC_MAGIC_NUMBER) + WriteLong(uuid64) + 值
```

> **Invariant**
>
> ```text
> Invariant:  每一个 Read* 的 ECode 都要接住；读不出来就是「这次调用没有参数/没有回答」。
> Violation:  ReadInteger(magicParcel); （丢弃返回值）+ 变量不初始化 → 拿栈上的残留去比对，
>             还把它打出来：`Bad result packet: Magic Number: 0x...` 说的可能根本不是包里的数。
>             同理 stub 侧曾经「log 并且忽略」每次失败的读 → 缺参的请求照样被调，用的是未初始化的值。
> Fix:        CStub::UnmarshalArguments 读失败就 return ec；CProxy 回包那两处（含 2085 行附近）
>             变量初始化 + 判 ECode。
> Regression: test/bug_hunting/rpcproto。
> Similar code: 任何 Read*/Write* 后面没问返回值的写法 —— 修完一处就全树搜裸调用，别只改一个地方。
> ```

> **Invariant**
>
> ```text
> Invariant:  答案是「一次写完整」的一类东西。头（RPC_MAGIC_NUMBER + uuid64）与每个出参的 Write*
>             都要被问 ECode；问到失败就把这次调用答成失败，并且一个字节都不交给调用方。
> Violation:  写失败时原代码照样返回方法自己的返回值（NOERROR），把只剩半截的包交给调用方：而对端
>             是按偏移读结果的，短包里缺的那个值会被读成排在它后面的那个值的字节。
>             还有第二层：parcel 的 Write 把 GrowData 失败（超过 ComoConfig::MAX_SIZE_Parcel）
>             当成「没写进去、但没错」 —— 它返回 mError，而那一刻 mError 还是 NOERROR，
>             于是 caller 就算查了返回值，也会被告知「写成了」。两层都修了才有用。
> Fix:        CStub::MarshalResults 记下第一个失败但把循环走完（出参还要交还，漏一个就是漏一辈子）；
>             头写失败时仍调 MarshalResults(noParcel) 好让参数被释放，再把 resParcel 置空返回失败；
>             CZMQParcel/CDBusParcel::WriteInplace 把失败原因写进 mError，Write 兜底绝不答 NOERROR。
> Regression: test/bug_hunting/rpcproto 两个用例，见 testing.md §5.6。
> Similar code: 三个 parcel 的 WriteInterface（先写一个「有没有」的 TAG 再写对象自己）与
>               servicemanager 的拼包处同一模式，已一并修；binder / android 子树本机不编。
> ```

> **Invariant**
>
> ```text
> Invariant:  读回一个数组之后，必须按「方法声明的元素类型」核对字节里声称的 kind。
> Violation:  字节里说是什么 kind 就按什么 kind 读 → 声明的字节数比实际宽 → 越界读。
> Fix:        CheckArrayElementKind(param, array)（comorpc.h/.cpp），CProxy 与 CStub 读回数组后都调用；
>             MarshalUtils 里解嵌套数组的 GetElementType 循环也要在失败/空值时 break。
> ```

> **Invariant**
>
> ```text
> Invariant:  空的 parcel / 空的 SetData 也要放过它先前持有的一切。
> Violation:  Array 的 FreeData 在 size == 0 时直接返回 → 原来那块数据泄漏。
> Fix:        提交 ba9a7e8c。
> ```

> **Invariant**
>
> ```text
> Invariant:  调用方必须创建两份 parcel：argParcel 和 resParcel。
> Violation:  resParcel 传 nullptr。
> Reason:     InterfaceStub::Invoke 往 resParcel 里写回答并解引用它（空指针在 CStub.cpp 附近直接 SEGV）。
> ```

## 5. 通道与并把

| 通道 | 目录 | 线程由谁提供 |
|---|---|---|
| D-Bus | `rpc/dbus/`（`CDBusChannel`） | dispatcher 池、TPCI；连接数上限 `ComoConfig::DBUS_CLIENT_CONNECTION_MAX_NUM`（曾 10 → 20） |
| ZeroMQ | `rpc/ZeroMQ/`（`CZMQChannel`、`CZMQUtils`、`ThreadPoolZmqActor`） | TPZA：每 worker 自己的 REP socket；客户端每线程一只 REQ socket |
| Binder | `rpc/binder/` | 本树不构建 |

**ZeroMQ 客户端**：`ZMQ_REQ` 要求严格 send→recv 交替，所以多个线程共用一只 socket 是不可能的；
现在是 `static thread_local PerThreadRequestSockets`，不是 `mSocket` 成员（多线程共用一个 channel 对象时会互相覆盖）。
服务端的处理线程数（`ThreadPoolZmqActor` 的 worker 数）**保持默认值 1**——改了没有收益且会让 soak 变红，见 `design-decisions.md` 的 rejected 表。

## 6. 导出对象注册表与服务生命周期

`rpc/registry.*`：`RegisterExportObject` / `UnregisterExportObject` / `UnregisterExportObjectById`，
以及对系统服务的一个标记：`MarkExportObjectAsService` / `IsExportObjectService`。

> **Invariant**
>
> ```text
> Invariant:  一个调用方放开远端对象（Object_Release / ReleasePeer / IProxy::ReleaseStub）时，
>             注销的只是「它自己手上那一份」；如果这个导出对象是服务，条目必须留下。
> Violation:  两条路径都 UnregisterExportObjectById → 连 AddRemoteService 放上去的服务也删。
>             症状：先跑一遍普通客户端、再跑并发客户端 → 后者全红；名字还在 servicemanager 里、
>             进程还活着，但服务端答 `GetComponentMetadata: Bad eventCode 0x80000007`。
> Reason:     服务是daemon、是多个调用方共用的；它的生命由注册者负责，不属于任何一个调用方。
>             谁是服务，唯一说得准的地方是 CZMQInterfacePack::SetServerName（AddRemoteService 正是这么做的）。
> Regression: ClientZmqConcurrentTest.AServiceIsStillThereAfterACallerHasLetGoOfIt（提交 37e577a5）
> ```

## 7. servicemanager

服务端 `AddRemoteService(host, name, …)`，客户端 `GetRemoteService(name)`。它是独立进程，
名字表与「服务还能兑现调用」是两件事（见上面那条 Invariant）。

**跨进程 bench 的坑**：客户端必须先 `ComoConfig::AddZeroMQEndpoint` 注册三个端点
（默认 localhost 8085 / Service1 8082 / ServiceManager 8088），否则 `GetRemoteService` 拿不到东西。

## 8. 进程内测试 RPC 层的办法（无需起第二个进程）

```text
创建任一 libcore coclass 的对象
→ CoCreateStub(object, RPCType::Local, stub)
→ CoCreateParcel(RPCType::Local, parcel)   // 两份：argParcel 与 resParcel
→ parcel->SetData(bytes, size)（会拷贝）
→ stub->Invoke(argParcel, resParcel)
```

* 手工构造包时**必须在参数之前写 24 字节调用头**（magic / interfaceIndex / methodIndex+4 / uuid64），
  否则第一个参数读失败、显示成 null。
* 想遍历可以尝试的方法：`IMetaComponent::GetAllCoclasses` → `IMetaCoclass::GetAllInterfaces` /
  `IMetaInterface::GetMethod`，用 `IMetaParameter::GetIOAttribute()` / `GetTypeKind()` 筛出有 IN 参数的方法。
  已知的事実：libcore 里只有 `SetChoices([in] Array<Double> limits, [in] Array<String> formats)` 的首参是 IN 且元素宽于 1 字节的数组；
  没有任何 IN `Array<Long>`；IN `Array<Char>` / `Array<Byte>` 很多。

## 9. 两条编译层面的硬约束

1. `InterfaceProxy::ProxyEntry()` 用 `GET_REG()` 抓调用方的参数寄存器，
   因此必须 `__attribute__((no_sanitize_address, no_sanitize("thread")))`：
   TSan 下的 `__tsan_func_entry()` 在第一个语句之前被调用并重写 rsi/rdx/rcx/r8/r9 →
   第一次 RPC 调用在解回答包时 `DEADLYSIGNAL`（DBus 与 ZeroMQ 两个通道都是）。
2. 把运行时 `.cpp` 编进测试二进制时，`Mutex` 不是 `COM_PUBLIC`（release 树 -fvisibility=hidden）→
   链接不到 `Mutex::Lock`。这类二进制里只能用导出的东西或纯 pthread（TPCI 的 `sInstanceLock` 就是这么改成 `pthread_mutex_t` 的）。

## 10. 已知遗留（详见 `known-issues.md`）

* `CZMQUtils::get_monitor_event`（CZMQUtils.cpp 附近）读 zeromq monitor 首帧时不问 `zmq_msg_size`
  就 `*(uint16_t*)` / `*(uint32_t*)` 读 6 个字节。
* ZMQ 退出期 teardown UAF：还有一类地址没认出来。
* ZeroMQ 退出现 noise：`Context was terminated` 这类 teardown ERROR 是既存的。
* parcel 不做字节序转换（§2.1）：线上一律本机字节序，异种机器互通要靠尚未存在的转换器。
  由它派生的两处：`mac.cpp` 用 `*(Short*)&uuid64` 覆写低 16 位（只在小端成立），
  `int64.h` 的 `Int64` 是 `pack(1)` 的字节视图（按位权命名的成员字节序无关，按下标命名的不是）。

## 11. 监视开关：coclass 的 `monitor` 常量（2026-10-05）

```text
coclass CServiceMonitor
{
    const Long monitor = 1;          // 就是这个：这个 coclass 的每一次调用都要被记下来
    interface IServiceMonitor;
}
```

> **Invariant**
>
> ```text
> Invariant:  一个 coclass 说自己要被看着，就是从它的**第一次调用**开始被看着，
>             而不是从某个进程碰巧发了「开始监视」这条命令开始。
> Violation:  CStub/CProxy::CreateObject 读到这个常量后只置了 mMonitorInvokeMethod = true
>             就完事；可记录要写进去的那几条队列是 StartRuntimeMonitor() 建的，没建之前
>             每一次调用都被「写进没有的东西里」而静默丢掉 —— coclass 说得再明白也没用。
>             这就是「常量开关」和「命令开关」的分界：命令会自己把队列建好，常量不会。
> Fix:        在读到常量的那两处（CStub.cpp / CProxy.cpp 的 CreateObject）调
>             RuntimeMonitor::StartMonitorOnce()；它每个进程只起一次，队列是进程共享的，
>             所以「每个对象调一次」不会重复建。
> Regression: test/runtime/rpc/clientMonitorZMQ —— 一条命令都不发，直接调用，然后查
>             本进程的队列与**服务端进程的**队列（服务端那一份要留 200 ms 冷静期，否则
>             看到的是还没写进去的那一刻，用例假绿）。同一个构件的第二个 coclass 不声明
>             这个常量，那两例断言「一条记录都没有」，这样才算把这个开关单独钉住。
> ```

> **Invariant**
>
> ```text
> Invariant:  问一个构件要类厂，它交不出来的时候，要答失败，不能答 NOERROR 再给一个空对象。
> Violation:  生成的 soGetClassObject() 在没有这个 coclass 时答 NOERROR 且对象为空
>             （RPCTestUnitPub.cpp 末尾：「办成了」和「没什么可交」是同一个回答），
>             CoAcquireClassFactory 紧接着 object->AttachMetadata() → SEGV at 0x0。
>             最常撞上它的情况是「问的那个 CID 不是这个构件算出来的那个」，见 testing.md §5.11。
> Fix:        空对象就答 E_CLASS_NOT_FOUND_EXCEPTION 并记一行日志（把 coclass 的号打出来 ——
>             「这个构件没有它」和「这个构件读不出来」是两回事）。
> ```

`.cdl` 里**不写** `uuid(...)`，交给 cdlc 用 `CityHash128` 算（确定性，三处生成物一致）。
一旦两侧不一致就是上面第二条那个崩，而崩之前唯一的提示是那条日志。
清生成物与重编的做法见 `testing.md` §5.11。

## 12. 监视命令走 D-Bus（`RuntimeMonitorDBusMessageProcessor`，2026-10-05）

监视命令有两条路：ZeroMQ 那条（一个 peer 点名问过来，`RuntimeMonitorMsgProcessor`）和
D-Bus 这条（`DbusUtils::ListenForMsg` 收到信号 → `RuntimeMonitorDBusMessageProcessor`）。
两条路问的是同一套命令，回答也是同一套回答 —— 命令的字节怎么变成回答在
`RuntimeMonitor.cpp` 里只有一份（`AnswerRtmCommand`，两条路都调它）。

```text
问（任何进程都能问，不是点对点）：
    signal  path=/como/monitor/CRuntime  interface=como.monitor.IRuntime
            member=COMO_Monitor_Command
            ay     ← 一条命令的字节（RTM_Command 头 + 可选文本）

答（同一个进程回答，谁问谁自己收）：
    signal  member=COMO_Monitor_Answer
            ay     ← 命令的回答；不回答就是没办成
```

> **Invariant**
>
> ```text
> Invariant:  问的和答的是**两个**信号名。
> Violation:  同名的话，回答自己也是一条命令 —— 同一个进程听到自己的回答又去问一遍，
>             并且收下的人分不清哪条是自己问出去的。名字写在 DbusUtils 的
>             MONITOR_COMMAND_SIGNAL / MONITOR_ANSWER_SIGNAL 里，两边都取它。
> ```

> **Invariant**
>
> ```text
> Invariant:  一条命令没办成就是**不回答**，不是回答一个空的。
> Violation:  回答者把 ECode 丢掉、照样发一个 ay 出去 —— 问的人看到「有回答」就当办成了，
>             而实际上什么都没做。（同一条也管 `AnswerRtmCommand` 的 default 分支：
>             CMD_Server_Activate_InvokeMethod 这类是问**通道**的，不是问这几条队列的，
>             在这里答「办成了」就是在撒谎。）
> Regression: test/runtime/rpc/clientMonitorDBus 把 default 分支临时改成 NOERROR，
>             那一例立刻红。
> ```

三处容易漏的地方（都是真的漏过）：

1. **match rule**：一条连接没有 `dbus_bus_add_match` 就什么都收不到，`ListenForMsg` 会
   安静地等到超时。规则在 `AddMatchRule()` 里加一次（同一个名字只加一次）。
2. **drain**：`dbus_connection_pop_message` 必须弹到空为止并把不是自己的那些 unref 掉 ——
   留在那里就是每来一条无关消息丢一条，而且等待会在第一条无关消息处提前结束。
3. **不是命令的东西**：短于 `sizeof(RTM_Command)` 的、以及参数不是字节数组的（总线上
   这种信号有的是）一律 `E_ILLEGAL_ARGUMENT_EXCEPTION`，不往下读一个字节。

> **Invariant**
>
> ```text
> Invariant:  `RuntimeMonitor.cpp` 里 `#ifdef COMO_WITH_RPC` 罩住的代码是真的被编译的。
> Violation:  `como/runtime/CMakeLists.txt` 的 add_definitions(-DCOMO_WITH_RPC) 写在
>             add_subdirectory(monitor) **之后**，而 add_definitions() 只管本目录和它之后
>             加进来的目录 —— monitor 目录一个字都没拿到。于是监视器往总线上写记录的那三处
>             SendSignalWithArray 从来没被编进过 comort.so。
> Fix:        在 monitor/CMakeLists.txt 里、和它那两行 set(MonitorWithDbus_*) 同一个
>             if 分支里 add_definitions(-DCOMO_WITH_RPC)。
> 判据:       nm -D comort.so | grep RuntimeMonitorDBusMessageProcessor 有输出；
>             以及 out/target/<树>/como/runtime/monitor/CMakeFiles/RuntimeMonitor.dir/flags.make
>             的 CXX_DEFINES 里要有 -DCOMO_WITH_RPC。
> ```

**测试技法**（`test/runtime/rpc/clientMonitorDBus`，一个进程把两边都演了）：

* 收和问必须是**两条**连接，都用 `dbus_bus_get_private()`：`dbus_bus_get()` 把同一条连接
  交给所有问的人，而一条连接收不到自己发出去的信号（问的人因此永远等不到回答）。
* 问出去之后要**重试**：监听那一侧的 match rule 可能还没加上，那一发就是丢的。
  （`Ask()` 里发一次最多等 300 ms，重试 40 次。）
* 断言「没有回答」之前，先问一个**肯定有回答**的命令（`CMD_Server_CpuMemoryStatus`）——
  否则「什么都没来」可能只是没人听。
* 不需要 servicemanager、不需要 peer 进程：对象在本地造（`CoGetComponentMetadata` +
  `GetCoclass` + `CreateObject`），命令走总线，回答也走总线。
* aubsan 树下别断言 `totalAllocdSpace > 0`：那里 `mallinfo2()` 全是 0（问到的分配器不是
  那个在分配的），而一个在等总线的进程 cpu 占用率本来就是 0。断言形状（正好一个
  `RTM_CpuMemoryStatus` 那么多字节）就够了。
## 13. `tools/comonitor`：一直读监视数据的工具（2026-10-05）

两条路的命令是同一套，回答也是同一套，但**被问的是谁**不一样，这是用它时最容易弄错的
地方：

* `-t zmq` 是**点对点**：按 `--service` 起的那个名字去 servicemanager 拿服务的 proxy，
  通过 `IProxy::MonitorRuntime` 问，只有那一个 peer 回答。问的是"这个服务在服务的调用"
  （`invoke-server` / `dump-server`）。需要 servicemanager 在跑，名字要先用
  `AddZeroMQEndpoint` 起好（工具默认起 `localhost` / `Service1` / `ServiceManager` 三个，
  另外的用 `-e <name>=tcp://<host>:<port>`）。
* `-t dbus` 是**广播**：命令是一条 `COMO_Monitor_Command` 信号，总线上每个在听的 COMO
  进程都回答 `COMO_Monitor_Answer`，每条回答带发送者（输出里的 `from :1.234`）。所以
  `--serve`（做回答那一半）加上一个问的进程就是最小的两端对跑 —— `test/runtime/rpc/
  clientMonitorDBus` 是把两边演在一个进程里，这个工具是把它们拆成两个进程。

> **Invariant**
>
> ```text
> Invariant:  `activate` / `deactivate` 只能走 ZeroMQ 问，不能走总线问。
> Violation:  它们是问**通道**的（让对端把经过这条通道的调用写下来），不是问那几条队列的；
>             `AnswerRtmCommand` 对它们答 E_NOT_IMPLEMENTED，而总线这一半是"没办成就不
>             回答"（见 §12 的 Invariant），所以走 dbus 问它们永远只是"没人回答"。
> ```

工具读回答时两处必须照 `#pragma pack(4)` 来：`RTM_CpuMemoryStatus` 与 `RTM_InvokeMethod`
里的 `Long` 站在第 4 字节上，所以每个字段都是**拷出来再读**；`RTM_InvokeMethod` 的
`coclassID.mCid` 是**偏移**不是指针，要先 `RuntimeMonitor::DeserializeRtmInvokeMethod`
换回指针（工具先拷一份再交给它，翻的是自己那份拷贝）。

`invoke-*` 一次只给一条记录，而**读走就没了** —— 同一个队列有两个读者时，各自只看到自己
那份（所以 `testMonitorZMQCli` 那样"自己调完自己读"的进程会先把队列抽干）。队列空的时候
`dump-*` 答 `[]`，`invoke-*` 答 `E_OUT_OF_MEMORY_ERROR`（现在代码里"一条记录都没做出来"
就是这个说法），两样都不是"没人回答"，工具会把这三种情形分开打成不同的行。

详细用法见 `tools/comonitor/README.md`。
