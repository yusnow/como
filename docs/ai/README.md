# docs/ai —— COMO 的 AI 工程知识入口

> 这是给**没有历史上下文的 AI**看的第一个文件。
> 读完它，你应该知道 COMO 是什么、由哪几层组成、改动前必须读哪些专题、改代码必须遵守什么。

---

## 1. COMO 是什么

COMO = **C++ Component Model**：一套让 C++ 具备「面向接口编程 + 运行时反射 + 跨进程调用」能力的组件运行时。

它由三件事组成（`README.md` 里的原话就是这三件）：

| 名称 | 位置 | 作用 |
|---|---|---|
| `cdlc` | `como/tools/cdlc` | `.cdl`（Component Description Language）编译器：把接口契约编成 C++ 代码 + 元数据字节 |
| `comort` | `como/runtime` | 组件运行时（`comort.so`）：对象模型、元数据/反射、RPC、parcel、工具设施 |
| `libcore` | `libcore/` | 核心库，**本身就是一个 COMO 组件**（`libcore.so`），仿 `java.lang` / `java.util` / `java.io` 形状提供 Coclass |

一句话关系：**Runtime 是地基；libcore 是建在地基上的第一个、也是最大的一个组件；cdlc 是把契约变成两者都能读的东西的工具。**
组件之间、进程之间的调用全部走同一套 proxy/stub + parcel 机制。

## 2. 代码地图

```text
como/runtime/                 Runtime（comort.so）
├── component/                CBootClassLoader：按名字加载 .so 组件
├── metadata/                 Component：cdlc 生成的元数据字节 → 内存结构
├── reflection/               CMeta*：IMeta* 的实现，惰性构建
├── rpc/                      CProxy / CStub / 通道（dbus、ZeroMQ、binder）/ 导出对象注册表 / 线程池
├── monitor/                  RuntimeMonitor：**调试用**的运行时监视服务（! 与 libcore 的 Monitor 同步原语无关）
├── type/                     String / Array / Triple / UUID / TypeKind / SharedBuffer
├── util/                     日志、MemPool、hashmap、锁、ThreadStack、CCheckpoint …
├── cdl/                      Runtime 自己的 .cdl（base / comort / reflection / rpc）
└── CMakeLists.txt

como/tools/cdlc/              代码生成器（宿主构建：source envsetup.sh; comotools）
libcore/                       组件：cdl/ inc/ src/（como/core io util math net security text）
servicemanager/               服务注册/发现守护进程（跨进程 RPC 的前提）
system/entrypoint/            进程入口
test/                         libcore/ runtime/ bug_hunting/ stress/ bench/ …
docs/                         既有项目文档（见 §7）
```

## 3. 分层

```text
      ┌──────────────────── 应用 / 测试 ────────────────────┐
      │  libcore.so（Thread / SyncObject / CString / io / util …）│   ← 是一个组件
      ├──────────────────────────────────────────────────────┤
      │  comort.so：对象模型 │ 反射/元数据 │ RPC │ parcel │ util │   ← Runtime
      │  ↑ 组件加载 CBootClassLoader 把 .so 变成 Component              │
      ├──────────────────────────────────────────────────────┤
      │  libzmq / dbus / binder（可选，按构建开关纳入）        │
      └──────────────────────────────────────────────────────┘
  构建期：cdlc 读 .cdl → 生成 C++（含 `_comointfs.h` 与元数据字节）→ 链进 comort / libcore
```

Runtime **不**依赖 libcore：libs 的方向是 libcore → comort。反向依赖（Runtime 里用 libcore 的类）是不存在的，别指望它。

## 4. 最重要的架构原则

1. **接口是唯一的契约边界。** 对象只通过 `IInterface*` + `Probe(iid)` 被认识；没有 `dynamic_cast` 的公共用法，没有暴露具体类型的大小/布局。
2. **一切跨边界的东西都要能序列化。** 方法参数、返回值、`Triple`（动态类型值容器）都是照这个前提设计的；CDL 里的注释直说了：能力要能「穿过 C++、FFI、ArkTS 和 RPC」。
3. **同一个调用路径既走本地也走跨进程。** 差别只在通道：Local（同进程 parcel）/ DBus / ZeroMQ / Binder。所以改 parcel 或 proxy/stub 等于同时改了两种语义。
4. **Runtime 内部的并发设施用原生 pthread；`Thread` / `SyncObject` / `Monitor` 这些可以给应用用的是 coclass，住在 libcore 里。**（最容易搞错的一条，见 `runtime.md`）
5. **错误码不是异常。** `ECode` 是 int，必须显式检查与传播（见 `coding-rules.md`）。
6. **出货配置符号默认隐藏。** release 树 `-fvisibility=hidden`，跨库可见的东西要写 `COM_PUBLIC`。看不到符号比想象中更容易发生。

## 5. 七条最不能踩的历史结论（详见 `design-decisions.md`）

| # | 结论 | 反例（已经做过、不要再做） |
|---|---|---|
| 1 | 反射列表的「是否建好」必须用独立的 `std::atomic<bool>` 标志，最后一个槽填完才 release 写 | 用「第 0 个槽有没有填」当标志 → 并发下拿到半截列表 → SEGV（`da83fd5e`） |
| 2 | 判断「monitor 的主人还在不在」必须问**号 + 世代**，不许解引用 owner 指针 | 主人线程一死，读它的 `GetThreadId()` 就是 UAF（`4b42c82d` / `3265cf78`） |
| 3 | ZMQ 调用方每线程一只 REQ socket | 用 endpoint 级事务锁把整个来回罩住 → 多线程吞吐不涨（原来的 `CZMQChannel::Invoke`） |
| 4 | 单例（线程池这类）用裸指针 + 永不析构 | `AutoPtr` 静态成员：另一个 TU 的全局对象会在本 TU 初始化之前索取实例，随后本 TU 的初始化把指针写回 null → 池被建两次、第一个变孤儿（`ThreadPoolZmqActor`） |
| 5 | 静态析构期做事要靠**同一 TU 内声明顺序**的守卫对象 | `atexit` 处理器在库静态析构之前跑完；放错位置什么也拦不住 |
| 6 | 探针把运行时 `.cpp` 编进自己的二进制时，那份源要单独 `-fvisibility=hidden` | 无 hidden 的树里，可执行文件那份静态量进了动态符号表、被动态链接器也给库 → 同一对象销毁两次 → 退出 SEGV（`a2e38b7b`） |
| 7 | 性能优化前先量：出货默认 DEBUG，stub 每次调用写一行日志，占一次 local RPC 的六成以上 | 为了「看起来更快」砍必需语义；或像一度那样，把方法级热度标记当成单次调用状态（已撤回 `804d6e56`） |

（第 7 条详见 `performance.md`，第 6 条详见 `testing.md`）

## 6. AI 改代码前

```text
读（读熟这一层） → 最小复现 → 定位根因 → 修 → 回归测试 → 全树搜同类模式
```

* 修改前：先读 `ai-engineering-rules.md`（工作流）和 `coding-rules.md`（代码层面的硬规则），再读专题文档。
* 动刀前先看一眼 `known-issues.md`：手上这个问题可能已经有结论（包括「已经试过并被否掉」的）。

## 7. 阅读顺序

```text
README.md（本文件）
   ↓
context.md          ← 怎么构建、怎么跑测试、环境陷阱
   ↓
architecture.md     ← 分层与模块职责
design-decisions.md ← 「为什么」都在这里
   ↓
按任务选读：runtime.md / reflection.md / rpc.md / object-model.md /
           memory-and-concurrency.md / libcore.md
   ↓
coding-rules.md + testing.md + performance.md
   ↓
known-issues.md     ← 还没解决的事
   ↓
读源码
```

## 8. 本目录之外的既有项目文档（不要重建这些文档，去读它们）

| 文件 | 内容 |
|---|---|
| `docs/CCDL.md` | CDL 语法与 cdlc 用法（改 `.cdl` 前必读） |
| `docs/COMORuntimeAPI.md` | Runtime 公共 API 参考 |
| `docs/metadata_dump.md` | 元数据结构与 dump 方法 |
| `docs/StressTest.md` | `stressTest`（test/stress）的用法与读日志方法 |
| `docs/libcore/libcore_inventory.md` / `.json` | libcore 公共契约清单（工具生成：`python3 tools/libcore_inventory.py`） |
| `docs/libcore/libcore_gap.md` | libcore 相对 java.lang 的缺口与偏差（含 ULP 偏差记录） |
| `docs/issues/libcore-native-thread-uaf.md` | **已过期**：文中记的那条 UAF，现在另有结论，见 `known-issues.md` |

## 9. 文档状态约定

本文每个地方的知识点标注：

```text
Current       已在代码中实现并被测试守住的事实
Proposed      建议但还没实现
Experimental  实现了但没被证据确认
Deprecated    还在代码里、但不再推荐使用
Rejected      讨论过并被数据或证据否掉的方案（记录以免重蹈）
TODO          已知该做但还没做
待确认        源码与史料都不足以给出结论
```

写作者对每一行负责：**不确定的东西宁可标「待确认」，不要写成事实。**
