# test/llm_device/agent —— 这套用例是怎么测的

上一层 `test/llm_device/README.md` 讲的是**怎么编、怎么跑**（三个目标、server 冒烟、管道长跑）。
这一份讲的是**怎么测**：被测的对象是谁、只能从哪条路过问它、15 个用例各自在问什么、
判据从哪儿来、加一例之前要先证明什么。

---

## 1. 被测的是谁，走哪条路

```
agent/main.cpp      —— 15 个 gtest 用例，以及一个「只用桥说话」的 Agent 模型
agent/mcpbridge.cpp —— 被测的那一层：把 COMO 反射包成几段文本的桥
agent/newbound.cpp  —— 编译时认得出的那批 coclass，走它们自己的 New（见 §6）
agent/mcpserver.cpp —— 同一个桥，挂在 stdin/stdout 上（产出 mcpDeviceServer，不带 test 前缀）
```

**唯一入口是桥那几个方法**：`ListCapabilities`、`InspectCapability`、`InspectType`、
`CreateObject`、`ReleaseObject`、`Invoke`（另有 `RuntimeAccount`）。进出都是字符串。

这一点是被刻意绑住的，也是这套用例的全部价值所在：

- `main.cpp` 里**没有** `IMetaComponent*`、`IMetaCoclass*`、`IArgumentList*` 任何一个指针，
  也没有 `#include <comoreflection.h>` —— 用例能拿到的关于这台设备的东西，
  只有 `InspectCapability` 吐出来的那一段文本，和一个 LLM 接到 MCP server 时一样多；
- 唯一的例外是 `newbound.cpp`（编译期写死的那批 `New`），它的理由见 §6；
- 所以「能不能这样用」的答案，不能在编译期决定，只能跑出来。

也就是说：这四个文件给的是**可用性的答案**，不是单元测试。它回答的问题是
「一个从不认识这台设备的调用者，能不能仅凭设备说的话把事情做成」。

---

## 2. 跑法

```bash
source build/envsetup.sh            # 注意：它会改当前目录
como_linux_x64                      # 必须调一次目标函数，OUT_PATH 才有值
cd "$OUT_PATH" && make -j16 testLlmDevice mcpDeviceServer
cd "$OUT_PATH/test/llm_device/agent"
export LD_LIBRARY_PATH=$OUT_PATH:$OUT_PATH/system:$BIN_PATH
./testLlmDevice                                  # 全套 15 例
./testLlmDevice --gtest_filter='LlmNewBound.*'   # 只跑一例
```

整套用例里每一个由机会决定的选择，都由同一颗种子驱动；种子会打印出来，也可以原样喂回去：

| 环境变量 | 默认 | 作用 |
|---|---|---|
| `LLMDEVICE_SEED` | `0x2545F4914F6CDD1D` | 随机走动的那颗种子。跑红了就把它喂回来，别只描述它 |
| `LLMDEVICE_ITERATIONS` | 10000 | `LlmLongRun` / `LlmResources` / `LlmConcurrent` 的操作数 |
| `LLMDEVICE_HAMMER_MS` | 800 | `LlmConcurrent` 并发锤多久 |
| `LLMDEVICE_REAL_LIMIT` | 40 | `LlmRealComponent` 从真实组件里抽多少个 capability 看 |
| `LLMDEVICE_ONLY` | 无 | 只走抽样里这一个 capability（把屏幕上的发现切成最小复现） |
| `LLMDEVICE_TRACE` | 无 | 把每次 invoke / construct 打在 stderr（见下） |

`LLMDEVICE_TRACE` 是最常用的一条，因为它把「问了，可答案是空的」这类事变成看得见的：

```
$ LLMDEVICE_TRACE=1 ./testLlmDevice --gtest_filter='LlmRealComponent.*'
  construct CBigInteger(#0): 4 params said, 2 given
  construct CBigInteger(#1): 5 params said, 3 given
    answered [{"index":0,"kind":"Integer","value":23,"name":"length"}]
```

**改动必须在两棵树都跑一遍**：`aubsan` 树 assert 生效并带 sanitizer；出货树是 `-DNDEBUG`，
有些坏东西在那里根本看不见。本工程已经为此付过不止一次代价（见上一层 README §4
与 known-issues B4）。切树只是改目标函数那一行：

```bash
source build/envsetup.sh; como_linux_x64_aubsan      # 只换这行，其余完全一样
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable COMO_WITH_STRESS_TEST=enable
cd "$OUT_PATH" && make -j16 testLlmDevice mcpDeviceServer
cd "$OUT_PATH/test/llm_device/agent"
ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0 ./testLlmDevice
```

---

## 3. 十五个用例，各自在问什么

| 用例 | 问的是什么 | 判据从哪来 |
|---|---|---|
| `LlmDiscovery` | 从没见过这台设备的 agent，能不能问出它能干什么 | 那份清单是下一步唯一能用的东西：它是空的就什么都走不下去 |
| `LlmSeveralComponents` | 同时到两个组件上，第二个会不会把第一个带走 | 「运行时装着好几个」是常态，不是例外 |
| `LlmRealComponent.WhatCanBeDone…` | 换成**没人替这个 agent 写过的**组件（这里是 `libcore.so`），同样那些问题还成不成立 | 抽样 40 个 capability，打印 `made` / `through a constructor` / `still nothing` 三行；真正要紧的是最后一行列出的那些名字 |
| `LlmRealComponent.WhatHasToBeGiven…` | 名字不够的那些（构造函数要东西的）能不能造出来 | 构造函数的清单与方法的清单**同一形状**，用同一份解析读出来 |
| `LlmNewBound` | 名字不够的那些，是不是走了 coclass 自己的 `New` | `BoundAskNumber()` 前后的差（详见 §6），而不是「有没有崩」 |
| `LlmMetadata` | 设备说的话够不够据以做一次调用 | 逐个方法走一遍，缺什么当场列出来，不藏在总数里 |
| `LlmInvocation` | 照元数据造出来的值，设备接不接 | 对象造出来之后，必须应答它自己的方法 |
| `LlmErrors` | 搞错的调用是**被拒**还是**被照做** | `wrongObeyed` 必须为 0 —— 整套用例里最不能让步的一条 |
| `LlmRecovery` | 被拒之后再看一次元数据，能不能做成 | 同一件事做两遍，第二遍做成的次数必须大于 0 |
| `LlmTasks` | 几个 capability 能不能串成一个任务（这才是一个 agent 真被问的事） | 一次组合任务做完，途中每一步都记在 tally 上 |
| `LlmLifetime` | 每个 capability 都会报 `AddRef` / `Release`，照着名单去问会怎么样 | 名字就是全部信息 —— 一个按名单走的机器调用者一定会问到 `Release` |
| `LlmLongRun` | 一万个顺序由机会决定的操作 | 跑完之后反应的还是同一个运行时 |
| `LlmResources` | 一万次之后剩下了什么 | 线程数 / fd 数 / RSS（都由 `/proc` 读来），不只是「没崩」 |
| `LlmConcurrent` | 同一个设备上的好几个 agent | 各自的对象与回答互不串台，收摊时的资源与开手时同 |
| `LlmReport` | 这一趟跑下来发现了什么，写在一处 | 汇总那几行 —— 给人看的，也是回头做 A/B 时可以直接比的那几行 |

---

## 4. 四条规定（加一例之前先读这个）

**一、随机必须可复现。** 走动全由一颗种子驱动，种子打印出来，也能用 `LLMDEVICE_SEED` 喂回去。
「偶发红了」不要变成口头描述 —— 先用同一颗种子重跑。理由是本工程吃过亏：
同一份代码在不同时间测出来的崩溃率会从 3/10 漂到 9/20，那种数字不能用来归因。

**二、总数不是判据，名单才是。** 抽样走动里被卡住的样本，名字全部打印
（`still nothing: CDirectByteBuffer: ...`）。「成功数只是变少了」这件事藏在总数里看不见，
在名单里一眼就看得见。

**三、判据必须是能被违反的东西。** 断言要逼近 bug，不要绕着它走：

- 好的判据：`wrongObeyed == 0`（错调用不许被照做）、`BoundAskNumber()` 的差（真的走了 `New`）、
  `/proc` 里的线程数与 fd 数（真的没留下东西）；
- 坏的判据：「没崩」—— 出货树 `-DNDEBUG` 会把 assert 吃掉，内存错误也不总变成崩溃；
  「日志里不再出现那句话」也不行 —— 只要那条路进不去，日志同样是干净的。

**四、先分清是谁的问题，再决定改谁。** 改桥之前先问：拿一个**只用反射 API** 的最小探针，
同样的事是不是也发生？本轮就是这么做的 —— `CBigInteger(#2)` 崩溃的最小复现
（`/home/xilong/hd8t/tmp/ctorprobe.cpp`，不碰桥，只用反射 API）照样死，所以那是运行时的缺陷，
不属于桥。桥这一侧只做它自己那一半，把证据留下来交给该改的人；
既不掩饰，也不硬撞。

---

## 5. 加一例：先证明它能在改动之前失败

1. 先把改动拔掉，跑新用例，把失败存下来（那是证据，不是过程噪音）；
2. 装上改动跑到绿，**连跑 3 次**（这套用例里靠随机序列才能撞到的地方不少，
   单次没红不代表它稳）；
3. 两棵树都来一遍（`como_linux_x64` 与 `como_linux_x64_aubsan`）；
4. 数字有变化要说清变的是什么、为什么可以接受（造出来的对象数、被拒的次数、资源数）。

---

## 6. `newbound.cpp` 这一处的特别说明

唯一一处编译期的知识在这里，理由与判据重复一遍：

- coclass 的每个构造函数都有一个同名 `New`，写着它究竟要什么 —— 那是唯一有人替你核对的地方；
- 另一条路（`IMetaConstructor::CreateObject(IArgumentList*, …)`）也能用，此刻多数 capability
  仍是这么造出来的，但清单最后两格（`InterfaceID` 与出来的对象）是运行时自己填的、
  在元数据里看不出区别，而且这份清单不给编译器看；
- 所以**编译时认得出的那 23 个构造函数走 `New`，其余照旧**。`New` 拒了就是拒了，
  不再回头问元数据那位 —— 那是同一件事问两遍，第二遍问的还是另一个东西。

**怎么知道真的走了 `New`**：`BoundAskNumber()` 回答「那个 `New` 至今被问过多少次」。
`LlmNewBound` 用例在每个 capability 造出来前后各读一次，差为 1 才算走了它。
现在的数是 `capabilities asked 15 / made 15 / through their New 15`（两棵树相同），
而抽样走动里的 `of them through a constructor` 仍是 19 —— 与这处改动之前逐字相同。

**扩一行**：在 `newbound.cpp` 的表里按「coclass 名 + 形参形状」加一条；形状要先与元数据说的
对得上，对不上说明它是另一个构造头，这里不认。

**已知遗留三条**（都写在上一层 README §6，留给各自那一轮）：
`InspectCapability` 从没说过方法或构造函数「排第几」；
形参只有一个 `String` 的构造头经 `CreateObject` 会杀死调用者（有独立于桥的复现器）；
照元数据造出来的对象本身可以是坏的（`CBigInteger` 的 `#4` 造得出来，随后调它的 `Xor`
死在自己的 `PrepareRepresentation()` 里）。
