# performance.md —— 性能：基线、工具、规则

State: **Current**（数字是本机 x86_64 Ubuntu、release 树、日志关时的实测；换机器请以「同支 bench 的改前 vs 改后」为准，不要跨机器比绝对值）

---

## 1. 工具

```text
test/bench           仓库内的分层测量工具（registry 在 test/CMakeLists.txt；
                     它不会被 runAllTests.sh 跑到，因为名字不以 test 开头）
                     分层：direct / reflection（每次新清单 / 复用清单）/ local RPC（新 parcel / 复用 parcel）
                     以及 parcel 对 Integer / String / Array<Byte>(0/16/1K/64K/1M) 的写+读
                     用 RTLD_NEXT 的 malloc/calloc/realloc/free 盖住本进程的分配器 → 每调用的分配次数也能量出来
                     开关：BENCH_ITERATIONS / BENCH_THREADS / BENCH_RPC / BENCH_LOG=1
                     报告走 stderr（stdout 被 freopen 到 /dev/null，因为运行时的日志走 stdout）

tools/runStressTest.sh + test/stress   压力（用法见 docs/StressTest.md）
```

> perf 在这台机器上不可用（`perf_event_paranoid`），热点只能靠「把构件拆出来单独计时」。
> 曾经放在 `/tmp/ubx/rpcbench.cpp` 的那支跨进程 bench 是临时脚本，**不一定还在**（如需请照 `test/bench` 重写一支）。

## 2. 基线（release 树，日志关）

| | 延迟 | 分配次数 |
|---|---|---|
| direct | 11.7 ns | — |
| reflection（每次新清单） | 119.1 ns | 2 |
| reflection（复用清单） | 26.4 ns | — |
| local RPC（新 parcel） | 389.6 ns | 6 |
| local RPC（复用 parcel） | 174.3 ns | 2 |

parcel：Integer 110.8 ns（2 次分配）、1 KB 203 ns、64 KB 3.0 µs、1 MB 69 µs。
8 线程：reflection 复用清单 82 ns/call（12.2M ops/s）；local RPC 478.7 ns（2.09M ops/s）。

**跨进程**（ZeroMQ over tcp loopback，同一支 bench）：

| 调用 | 延迟 |
|---|---|
| TestMethod1（最小标量） | ≈ 29 µs |
| TestMethod2（16 参） | 32.5 µs |
| TestMethod3 带 String 8 B / 1 K / 4 K / 64 K | 31 / 35 / 55 / 522 µs |
| TestMethod6 带 Array<Integer>(64) | 35 µs |

对比：进程内 local RPC 只有 310 ns —— 跨进程比它贵 **95 倍**。
64 K 那一段折算约 260 MB/s，明显低于 loopback 应有的带宽，**尚未追查**（见 `known-issues.md`）。

**D-Bus 路径（同一进程内的 dbus 会话总线，最小调用）**：24 调用者并发吞吐，改前 37.8k calls/s → 现在 55~57k。

## 3. 服务端分层（曾经架探针量过，探针已摘）

```text
dispatch 9.4 µs + InvokeTask::Run 32.3 µs（其中 SendInvokeReply 19.2 µs）
CStub::Invoke 2.6 µs（unmarshal 1.4 / 真调用 0.6 / marshal 0.2）
客户端 224 µs 里 dbus send+block 占 205 µs（单调用者）
派发线程（DispatcherPool）与执行 InvokeTask 的线程（StubInvokePool）是两个池 —— 客户端直发不会让服务端自锁。
```

## 4. 日志是真金白银

```text
出货配置的默认日志级别是 DEBUG，stub 每次调用写一行（≈ 900 ns），占一次 local RPC 的六成以上。
改善：Logger 每写一行都要 syscall(SYS_gettid) + 两次 strftime + localtime_r
      → tid 用 thread_local 缓存；日期/时区按秒变化才重算（每线程一份）
      → local RPC 新 parcel 956.7 → 687.0 ns；复用 699.3 → 442.0 ns（约 265 ns/调用）
```

**规则：量任何东西之前先 `Logger::SetLevel(0)`**，否则量出来的是日志的成本。

## 5. 已做的优化（每一项都带前后数据）

| 改动 | 前 → 后 |
|---|---|
| `CArgumentList` 的 ParameterInfo 只读共享（atomic 引用计数）+ `CreateArgumentList` 免锁 double-checked + 方法名预计算 | reflection GetValue 336→99 ns；CreateArgumentList 322→83 ns |
| stub 侧两块日志字符串缓存 | local RPC 新 parcel 1803→1289 ns |
| 日志 tid/日期缓存 | 见 §4 |
| 无声明超时的调用不再过线程池 | 24 调用者：线程池版 283 µs/488µs 花在等 worker；直发 + 连接数 10→20 之后 37.8k → 55~57k calls/s |
| ZMQ 客户端每线程一只 REQ socket | 线程 1/4/8/16：23.3k/16.2k/20.1k/21.9k → 17.3k/67.2k/131.4k/122.8k；p99 毫秒级 → 97/53/160 µs |
| 反射造清单用「模型池」而不是大家共用一份模型（+ 槽间隔缓存行 + thread_local 记上次借的那份） | 24 线程下每次新造清单 120 ns → 56-64 ns（15.6~17.9M calls/s） |

## 6. 规则

1. **不许凭感觉优化。** 先有一支能重复的 bench，先有改前的数字。
2. **不许为了看起来更快而改语义**。典型案例：`mHotCode` 来回改过两次（一次把它当成「一次调用的状态」，一次把它做成方法级的了），每动一次都要重新确认它的语义 —— 详见 `design-decisions.md` §15 与 `reflection.md` §6。
3. **不许为了优化牺牲 `COM_PUBLIC` / 可见性 / 导出性** —— release 树 `-fvisibility=hidden`，少了一个导出就是链接错。
4. **别只盯着「省一次 syscall」这种小钱**：真正值钱的是结构调整（少排一次队、少共享一个字、少走一趟元数据），不是把每一纳秒抠出来。
5. 并发是性能的一部分：任何「多把锁 / 一个所有调用者共用的东西（比如一个共用字上的引用计数）」都会在多线程下反弹，例子见 §5 最后一行。

## 7. 被否掉的优化（别再试）

| 假设 | 结论 |
|---|---|
| 放宽服务端处理线程数（`ThreadPoolZmqActor` worker 数）能跟上客户端并行度 | 否：客户端排队没解决时 1→8 毫无变化；修好客户端后保持 1 也照样 4-6 倍；调到 4 只是多占 3 线程+若干 socket，还会让 soak 变红（filesBefore 25→27） |
| `HashUUID` 只用 UUID 后 8 字节，会把元数据全哈希到一个桶 | 否：libcore.so 全部 ID 实测 uuids=527 / distinct HashUUID=316 / distinct low8=316 / map size=316（527 项里只有 316 个不同 UUID，因为同一个 interface 被多个 coclass 实现会重复收集）→ **零碰撞**，100 万次 Get = 5.3 ns/次 |
| 用 n/20 的崩溃率评价改动 | 否：见 `memory-and-concurrency.md` §8 |
