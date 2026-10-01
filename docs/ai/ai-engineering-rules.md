# ai-engineering-rules.md —— 任何 AI 修改 COMO 必须遵守的工作方式

这份文件是给 AI 的。如果你在读这一份，请先确认你已经读过 `README.md` 与 `context.md`。

---

## 0. 开工前

```text
读 docs/ai/README.md → 读 context.md（怎么构建、怎么跑测试、环境陷阱）
        → 读本次改动涉及的专题（runtime / reflection / rpc / object-model / libcore / …）
        → 再读源码 → 才开始动手
```

**不要用「看类名猜他是干什么的」代替读代码。** 这个仓库里同名不同义的东西不少
（`monitor` 有两个、`ThreadPool` 有好几个、`AutoPtr` 的行为不是每种都一样的默认值）。

---

## 1. Runtime 是核心，Libcore 建立在 Runtime 之上

```text
依赖关系（不可反）：  应用 / libcore ──> comort.so ──> pthread / libzmq / dbus
```

* 不许在 Runtime 里 `#include` libcore 的任何东西，也不许让 Runtime 依赖某个组件的初始化副作用。
* 给应用用的 API（Thread / SyncObject / 容器 / 标准库形状）属于 libcore 或更高层，
  不属于 Runtime 的职责 —— 想加东西先问一层：它是不是其实应该是 libcore 的一个 coclass？
* Runtime 内部的同步设施一律原生（pthread / `Mutex`），不用 libcore 的 Thread/Monitor。

## 2. 修改之前先理解已有机制

动手前至少答得出来：

```text
① 这份数据在谁的仓库里？（引用 / 容器 / 静态量 / 槽）
② 它会同时被几个线程看到？每一个 accesser 是怎么知道「它还在」的？
③ 出错的路径是谁负责传播？（返回值？日志？都不管？）
④ 这个功能的边界在哪里？（是否跨进程？是否会被 FFI/ArkTS 消费？RPC 到这里會不會过包？）
⑤ 已经存在几种同类机制？（全树搜；例如 N 个池、N 个 static singleton）
```

答不出来就先读 `design-decisions.md` 与相关专题的 Invariant 小节。

## 3. 不轻易引入新机制，优先复用

| 想做的事 | 先看这里有没有 |
|---|---|
| 并行 / 异步 | 现有池：TPCI（有超时的调用）、TPZA（ZMQ 服务端）、dispatcher 池（DBus） |
| 缓存 / 惰性构建 | `CMeta*` 的 atomic 标志模式（`reflection.md` §2） |
| 引用计数容器 | `AutoPtr` / `SharedBuffer` / `SharedParameterInfos` |
| 「这一年以来 tooling 记下来的一份」 | `ThreadStack`、`CCheckpoint`、`DebugUtils`、`CpuCoreUtils` |
| 池化对象 | `ArgumentListModelPool`（`reflection.md` §3） |

**反例（已经做过并被否掉的）**：为了治一个 UAF 引入新的 RAII（`RunnableKeepAlive`）—— 它治的是
「引用不属于 runnable」这个真问题的表象，套件因此变红。

## 4. 发现 Bug 之后必须走完五步

```text
Bug → 最小复现 → 定位根因 → 修复 → 回归测试
```

每一步的硬性要求：

* **最小复现**：一个（最好不依赖随机种子的）脚本/用例，**改之前**先跑出失败输出，把它贴进提交说明。
  「我改之前它是失败的」没有输出就不算。
* **定位根因**：要说得出机制层面的为什么 —— 「槽 0 是最先填的那个，所以别的线程会把它当成整张列表已建好」
  这种才算；「也许是竞争」不算。根因不明就先加探针把它挖出来，不要猜着改。
* **修复**：改根因，不是改症状。不要让错误处理路径自己去解引用一个可能为 null 的东西。
* **回归测试**：必须进永久回归套件（登记方式见 `testing.md` §2），例外要在提交说明里写清原因。
* **还有一步**：下一节。

## 5. 发现一个 Bug，全树搜同类

```text
示例（都是真实发生过的）：
· 发现 Read* 的返回值没接 → 全树搜 `->Read`、`->Write` 裸调用；-kind 分布 CProxy / CStub / CDBusChannel / CBinderChannel
· 发现 `sscanf` 的返回值被丢 + 结构没初始化 → 同一个文件里所有读 `/proc` 的路径都过一遍
· 发现某个 `BuildAll*` 的「列表已建好」标志不可靠 → 每一个同形状的 `BuildAll*` 都看一下
· 发现静态单例被初始化覆盖 → 全树搜 static AutoPtr 单例
· 发现 monitor 的 owner 被解引用 → trace 路径 / FailedUnlock 诊断 / GetOwnerThreadId 一起改
```

搜完之后，**改动一次提交**（「一处修复 + 它的同类」在同一个提交里），并在提交说明里列出「同类还有哪些、
哪些改了、哪些没改以及为什么」。

## 6. 测试不许只走正常路径

每个 bug 的守护用例至少对着这张表过一遍（`testing.md` §4 有每一类的具体做法）：

```text
边界 / 异常路径 / 并发 / 随机组合 / RPC / 长时间运行 / 资源泄漏 / 压力
```

有用的习惯：差分对照模型、**不依赖种子的最小复现**、错峰并发、`/proc/self/{fd,task}` 计数、
soak（长时间运行）、`test/stress`。

## 7. 不为了通过测试而改变测试的语义

```text
看到红 → 先判断「是不是我把什么改坏了」→ 是：改代码
        → 不是：先证明「这条断言本身不能被确定地判」
              → 只有这种时候才改判据，而且判据要改得更准，不是更松
反例：
  「并发时有 24 次被拒」不是「把断言改成 failed<=24」的理由 ——
  正确做法是「跑完之后单线程再问一次，只有『并发被拒、单线程答得上』的才算」。
```

**不许**：把.assertTrue 改成注释、把循环次数改小到不再失败、给 flaky 的用例加 Sleep 而不是修 race、
给会报 Asan 的探针登记进套件（它会被算 FAILED）。

## 8. 优先白盒分析

先读代码定位，再写测试去确认 hypothesis —— 反过来（先随机抡测试、靠崩溃定位）在这个仓库里效率很低：
exit-time Asan 的报告永远只有三行，`perf` 不可用，gdb 会打乱时序。
真正有效的是「打印出地址与计数」这种白盒观测，加上对着源码推演。

## 9. 提交前自检清单

```text
□ 每一个返回值都接住了（`ECode` / `sscanf` / `fclose` / `Read*` / `Write*` / `pthread_*`）
□ 局部变量给了初值
□ 早退路径上的资源都还了（FILE*、锁、引用）
□ 没有对 UUID/结构做类型双关读取（用 memcpy）
□ 「个数」与「字节」分清（Triple::mSize 是元素数）
□ 没有新加全局锁 / 池 / 静态单例；新加的静态量考虑了初始化顺序与析构顺序
□ 惰性初始化用了 atomic 标志且在最后一步之后 release 写
□ 新加的跨库符号写了 COM_PUBLIC
□ 热路径没有加日志 / 额外的元数据查询 / 额外的分配
□ 新测试登记进 CMakeLists，跑过一遍，并且会 fail 在没有修复的代码上
□ 全树搜过同模式（§5）
□ 套件：至少在 aubsan 树跑一遍（177 二进制 / 174 passed / 0 failed / 2 skipped 是基线）
```

## 10. 性能优化必须有依据

```text
① 先有一支能重复的 bench（test/bench，见 performance.md §1）
② 先量「改之前」的数字
③ 量之前先 Logger::SetLevel(0) —— 否则量到的是日志的成本
④ 不许为了更快改语义（`mHotCode` 在这上面被来回改错过两次 —— `design-decisions.md` §15）
⑤ 不许为了更快砍掉正确性检查（改之前先分清：被跳过的那些检查的答案到底依不依赖于这一次调用）
⑥ 不许为了更快牺牲可见性 / 导出性
```

## 11. 改完之后

```text
· 提交粒度：一个「修复」一个提交（同类一起改的算一个），测试单独一个提交也可以，但不要混不相关的东西
· 提交说明用中文，写清：改之前是什么样（贴输出）/ 证据 / 修了什么 / 加的用例怎么守它
· 如果这次踩到了新的坑、否掉了一个方案、或是发现本文里有错 —— 顺手更新 docs/ai/ 里的对应文件。
  本文的价值在于它一直是对的；错了却不更新，它就比没有更糟。
· 更新之后请重新做一遍「新人自检」（`README.md` §8）：只读 `docs/ai/` 的人能不能理解这件事。
```
