# test/llm_device —— 一个从来没见过这个设备的 agent

这套测试不是为了测 LLM，也不是为了测 MCP。它借 LLM/MCP 这套壳做的事只有一件：
把 COMO 的运行时放到一个**对它一无所知的调用方**面前，看它的东西能不能被问出来、
被调用、被调用很久。

整套代码里没有一个字写着某个 capability 叫什么、某个方法要什么参数。一切都从运行时的
元数据里问出来。所以元数据任何一处说谎、反射层任何一处接不住自己的承诺，都会在这个
agent 手上当场现形 —— 这就是它存在的理由。

三块：

```
component/   设备：一个普通组件（CDL + C++ 实现），内容是虚构消费电子设备的十个能力
agent/       桥：mcpbridge 把反射 API 翻成 JSON；其上两个东西
                 testLlmDevice   进程内的 gtest 用例（11 组）
                 mcpDeviceServer 同一套动作，走 stdio 管道
arkts/       管道另一头的调用方（目前是 Node 孪生版 deviceAgent.js）
```

MCP 在这里就占这么点位置：一条 stdio 管道、一行一个 JSON-RPC。**任何能起子进程的东西
都能接上来**；也正因为如此，"COMO 到底能被外面的人做成什么"这个问题才不必被写死在
测试进程里。

---

## 1. 怎么编

`test/llm_device` 已登记在 `test/CMakeLists.txt`（第 30 行）。三个目标：

```bash
source build/envsetup.sh          # 注意：它会改当前目录
como_linux_x64                    # 必须调一次目标函数，OUT_PATH 才有值
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable     # 只在需要重新 cmake 时要

cd "$OUT_PATH" && make -j16 DeviceCapability testLlmDevice mcpDeviceServer
```

cmake 的 `COPY` 会把 `DeviceCapability.so`、`testLlmDevice`、`mcpDeviceServer` 放进
`bin/target/como.linux.x64.rls/`（即 `BIN_PATH`）。运行时要用到：两个可执行文件通过
`LIB_PATH` 找组件 `.so`，通过 `LD_LIBRARY_PATH` 找 `comort.so`。

## 2. 三种跑法

### 2.1 进程内那一套（gtest）

```bash
source build/envsetup.sh; como_linux_x64
export LD_LIBRARY_PATH=$OUT_PATH:$OUT_PATH/system
cd /home/xilong/como/como                 # 回到源码根
./bin/target/como.linux.x64.rls/testLlmDevice
```

11 组、11 例：`LlmDiscovery`（能不能发现）、`LlmMetadata`（元数据说得清不清楚）、
`LlmInvocation`（能不能调）、`LlmErrors`（拒绝了有没有说为什么）、`LlmRecovery`、
`LlmTasks`、`LlmLifetime`（引用计数）、`LlmLongRun`、`LlmResources`（线程/fd/内存）、
`LlmConcurrent`、`LlmReport`（一次跑完后的汇总报告）。

跑完末尾那两行 `CzmqRecvMsg error, Context was terminated` 是 ZeroMQ 退出期的既存噪声，
与本目录无关。

**为什么 server 不带 test 前缀**：`runAllTests.sh` 用 `-name 'test*'` 在
`${OUT_PATH}/test/${TEST_NAME}` 下找二进制；而它是一条被别人驱动的 server，自己没有可断言
的东西，不该进套件。

### 2.2 server 冒烟

```bash
source build/envsetup.sh; como_linux_x64
cd /home/xilong/como/como
printf '%s\n' \
 '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{}}' \
 '{"jsonrpc":"2.0","id":2,"method":"tools/list"}' \
 '{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"device_create_object","arguments":{"capability":"CDeviceInfo"}}}' \
 '{"jsonrpc":"2.0","id":4,"method":"tools/call","params":{"name":"device_invoke","arguments":{"object":0,"method":"GetModel","arguments":[{}]}}}' \
 '{"jsonrpc":"2.0","id":5,"method":"tools/call","params":{"name":"device_runtime_account","arguments":{}}}' \
 | LD_LIBRARY_PATH=$OUT_PATH:$OUT_PATH/system LIB_PATH=$BIN_PATH \
   ./bin/target/como.linux.x64.rls/mcpDeviceServer
```

七个 tools：`device_list_capabilities`、`device_inspect_capability`、`device_inspect_type`、
`device_create_object`、`device_release_object`、`device_invoke`、`device_runtime_account`
（`tools/list` 里每条自带的 description 就是完整说明）。另有 12 个 resource：
`device://capabilities`、`device://runtime`、`device://capability/<名字>`。

调用的形状：方法有几个参数，`arguments` 就有几个条目，顺序照 `device_inspect_capability`
给的来；**只出来的参数给 `{}`**（它那个位置就是答案要放的地方），进去的参数给
`{"kind": ..., "value": ...}`；`Array` 另带 `elementKind` 与 `items`；`Interface` 给一个
已经建好的对象编号或 `null`。

stdout 是纯粹的协议信道，运行时的日志走 stderr。**启动时有几行日志写在 `main()` 之前**
（全局对象构造），进程内的重定向够不着 —— 所以客户端必须能跳过不像 JSON 的行，
孪生版就是这么做的。

### 2.3 管道另一头的长跑（可用性）

```bash
source build/envsetup.sh; como_linux_x64
cd /home/xilong/como/como
export LLMDEVICE_SERVER=$BIN_PATH/mcpDeviceServer
node test/llm_device/arkts/deviceAgent.js --iterations 500000 --seed 0x2545f491
```

缺省 2000 轮。种子固定，所以跑坏了的那一轮可以原样再来一次，而不是只在报告里被描述一遍。
server 由 `deviceAgent.js` 自己起（子进程），全程三个往返：_make / invoke / release。

## 3. 它回答什么

报告两半，对应两个能从事情外面回答的问题 —— **问了多少**与**剩下什么**：

```
---- what this run asked of the device ----
capabilities discovered   10
capabilities inspected    10
objects made / let go     500000 / 506590
calls                     500000
  answered                361236
  refused                 138764
objects answered with     6590
refusals with no reason   0
why the refusals were made
  89983  the method itself answered no: E_ILLEGAL_ARGUMENT_EXCEPTION (0x80000002)
  42009  the method itself answered no: E_NOT_FOUND_EXCEPTION (0x80000007)
  6772   the method itself answered no: E_UNSUPPORTED_OPERATION_EXCEPTION (0x80000006)

---- what the answering left behind ----
threads   6 -> 6
files     24 -> 24
memory    6272 -> 6340 kB
objects   0 made -> 506590 made, 0 still held
  ok   every round was answered by a device that was there
  ok   threads did not pile up (0 more)
  ok   open files did not pile up (0 more)
  ok   memory did not grow away (68 kB more)
  ok   objects it answered with were let go of (0 still held)
  ok   no call was refused without saying why

available
```

剩下什么那三条之一就是长跑的理由：**同样是 50 万轮、同一台机器、同一粒种子，修之前的数字
是 `memory 6272 -> 32420 kB`（+26 MB）** —— 桥里记着每个建过的对象的那张表只会长大：
释放对象只是把一格标成"不活了"，那一格本身永远留着，50 万个空槽约 28 MB，与观测相合。
现在 `ReleaseObject` 把槽擦掉，号码仍旧不复用（对一个废号不作答不会损害谁，而把老号码
发给新对象会答给错对象）。这类东西只有"一直跑、一直被调用"才长得出来，跑一百次短测试
也看不见。

其余拒绝全是设备自己的语义：`AddToPlaylist` 被给了一串随机曲名、`Cancel`/`ReadSensor`
被给了一个不存在的编号。它们被逐条列出来（`which calls were refused`），是为了让"某一处
总是被拒"这件事没法藏在总数里。

## 4. 已经在这里量到并修过的

| 症 | 根 | 现在的样子 |
|---|---|---|
| 反复调用，常驻内存单调增长 | 对象表的槽释放后不回收 | `std::map` + `ReleaseObject` 擦掉槽，号码不复用 |
| 每个对象都有的 `Probe` / `GetInterfaceID` 走不通 | 桥的 `SetInput`/`SetOutput` 缺 `CoclassID`/`ComponentID`/`InterfaceID` 三支（运行时本身两种都有） | 三种补齐，出参以 UUID 文本回答 |
| 设备拒绝时什么都不说，只有一个 ecode | 调用真的发生了但方法返回失败时，桥不写 `why` | 一律给 `why`，并用 `ComoerrorHelper::GetEcErrorInfo` 把数字换成名字 |
| 几十个有名字、有方法的 capability 一个也造不出来（`E_UNSUPPORTED_OPERATION_EXCEPTION`） | 它们只有带参数的构造函数；`IMetaCoclass::CreateObject` 走的是 class factory 那个不带参数的重载（它答不支持），带参数的入口是 `IMetaCoclass::GetAllConstructors` → `IMetaConstructor::CreateObject(IArgumentList*, AutoPtr<IInterface>&)` | 桥先看构造函数再照元数据造对象；抽样 40 个真实 capability，由 17 个能造变成 **35 个能造**（其中 19 个走构造函数） |
| 照构造函数造 `CBigInteger` 时 SEGV | `CBigInteger::Constructor(Integer numBits, IRandom* random)`（以及 `bitLength, certainty, random` 那一个）不查 `random`，而调用方按元数据给的可以是"没有对象"（nullptr），进去就 `random->NextInteger(r)` | 两处按 libcore 自己的写法加上 `nullptr == random → E_NULL_POINTER_EXCEPTION`（`libcore/src/como/math/BigInteger.cpp`），`testBigInteger` 47 例、`testMath` 12 例照旧 |
| 交给调用的数组实参让堆自己跟自己不一致（`free(): invalid pointer`） | 数组的 getter/setter 记的是调用方那个 `Triple` 的**地址**，而别人把它并入自己时会 `SharedBuffer::GetBufferFromData(mData)->AddRef()`，也就是在 `mData` **前面**那颗 SharedBuffer 头上加计数 —— 那块内存必须是 COMO 自己分配的才有这个头（原来用的是 `calloc` 与 `new String[n]`） | 改成由 `Triple::AllocData` 出地方（与 `Array<T>` 同一处），并在 `HeldText` 里给 Triple 和三种 id 安一个活得够久的家 |

有一处契约值得知道，因为它只能从元数据里看出来：`GetInterfaceID` 的元数据是
`[in] IInterface* object, [out] InterfaceID& iid` —— 调用方要**把对象自己**当参数交进去
（给 `null` 就是 `E_ILLEGAL_ARGUMENT_EXCEPTION`），而与此同时 `InvokeImpl` 已经自动把对象
放在参数缓冲的第 0 号槽。

还有一处，是"仅凭描述能不能用"这件事上一次真正的碰撞：一个构造函数被说成有 N 个参数，
而最后两个 —— 进去的 `InterfaceID` 与出来的对象 —— 是**运行时自己填的**（`CMetaConstructor::
CreateObject` 在为你要对象时写 `GetLength()-2` 与 `GetLength()-1` 两格），但它们和真正要
传给构造函数的那些参数并排站在元数据里，一模一样，没有任何一处说明。照元数据诚实地把
它们填上就会被拒（你得猜出十六字节别人还没告诉你的东西），所以这里是按形状认出来放过去。
**元数据说它有 N 个参数，**一个人真正不得不给的**是 N-2 个** —— 这句话在本工程里不成立，
只能靠读 `CMetaConstructor::CreateObject` 才知道，而这正是"LLM 只有 Reflection 描述"时
要付的代价，值得留在文档里而不是留在代码里。

## 5. 还没有的

- **`DeviceAgent.ets` 尚未落盘。** 这一轮的 `arkts/deviceAgent.js` 是 Node 孪生版：它里头的
  `DeviceAgent`、`ValueFor`、`ArgsFor` 是照着将来要交付的 ArkTS 源码的同一副形状写的，
  本机先由它把端到端跑通。搬到 HarmonyOS 上只需把最上面那个 `StdioTransport` 换成宿主
  环境给的管道（NAPI 一侧），其余不动。
- 现在只有一个调用者、一条管道。多条 agent 同时打同一个 server 的并发可用性还没量。
