# COMO Libcore 并发正确性报告（第二阶段 · 优先级 5）

State: **Current**（第一批：aubsan 树 6 种子 × 120 s 的并发 soak；未复现 B59）

- 对象：HEAD `64ecbd26` + 本轮修复（工作区，未提交）
- 工具：`comoConcurrentSoak`（`test/libcore/como/util/concurrent/soak`）
- 判据：**`lost from maps`（put 成功却 get 不到）+ sanitizer 报告 + rc**，三者同时为零才算过

---

## 1. 本轮跑法

```bash
source build/envsetup.sh && como_linux_x64_aubsan
cd "$OUT_PATH"
export LD_LIBRARY_PATH="$BIN_PATH:$OUT_PATH:$OUT_PATH/system"
export ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0
for s in 20261099 20261013 20261018 424242 555001 90210; do
    ./test/libcore/como/util/concurrent/soak/comoConcurrentSoak \
        --duration 120s --threads 16 --seed $s
done
```

选择 aubsan 树而不是 release：B59 的崩溃形状是「表被放掉之后还有人读」，只有 ASan 能当场抓住；
release 树只能靠概率崩溃，噪声大。选择 16 线程：宿主机 24 核，16 条线程能把 CHM 的扩容与
CLQ 的回收同时压出来。

## 2. 结果

| 种子 | rc | `lost from maps` | ASan/UBSan 报告 | rounds |
|---|---:|---:|---:|---:|
| 20261099 | 0 | 0 | 0 | 70 |
| 20261013 | 0 | 0 | 0 | 71 |
| 20261018 | 0 | 0 | 0 | — |
| 424242 | 0 | 0 | 0 | — |
| 555001 | 0 | 0 | 0 | — |
| 90210 | 0 | 0 | 0 | — |

每个种子 120 秒、16 线程；日志里每 10 秒一行进度，其中 `queued`/`totals`/`met` 都是几十万次的量级
（例如 20261099 收尾时 `queued 193280 (lost 0)`、`totals 252227 (lost 0)`、`met 137120 (lost 0)`）。

## 2.1 第二批：8 个种子 × 150 秒

同一条命令、同样的树，换 8 个种子、每个 150 秒（`20261099 20261013 20261018 424242
555001 90210 777777 31337`）：

| 结果 | 数 |
|---|---:|
| rc=0 | 8 / 8 |
| `lost from maps` | 0 |
| ASan/UBSan 报告 | 0 |

两批合起来：**14 个种子、约 33 分钟**的并发 soak，一条不报。

## 3. B59 的现状（如实）

B59 是 ConcurrentHashMap 的概率性 UAF（账本在 `docs/ai/known-issues.md`）。本轮：

- **没有复现**：6 个种子 × 120 秒全绿；
- 这与既有的记录一致：它是概率性的、与机器负载强相关；「601 秒零报告」也曾被判定为不可据此宣称修复；
- 因此**状态仍是「未闭环」**，本轮不给「已修」的结论，只把证据窗口从「5 种子 × 300 s（release）
  + 2 种子 × 300 s（aubsan）」扩到「再加 6 种子 × 120 s（aubsan，HEAD + 本轮修复）」。

要把 B59 判死，需要的是：在负载受控的机器上跑 **120 s × 20 个种子**（约 40 分钟）、
统计「零报告」的置信度；或者按 known-issues 里的「账本探针」把多减的那一笔反查出来。

## 4. 覆盖到 / 没覆盖到的

**这套 soak 覆盖**：ConcurrentHashMap 的 put/remove/get/扩容/树化/计数器、ConcurrentLinkedQueue 的
入队出队与回收、队列族的等待/唤醒、原子类的 CAS、锁的获取释放、走法（iterator）在并发下的行为。

**没覆盖**（第二阶段的缺口，按影响排序）：

1. **TSan 数据竞争**：`como.linux.x64.dbg.thread` 树目前只编了 1 个二进制
   （`testConcurrentHashMap`）。它跑起来必须 `setarch x86_64 -R`（否则启动即
   `ThreadSanitizer: unexpected memory mapping`），并且既有的 singleton 竞争是几十条噪声，
   要先有抑制表与「本模块新增竞争」的基线才能当门禁。
2. **调度扰动**：现有并发用例多数是「同时到达」。缺「错峰到达」「随机让出」「优先级反转」这类
   系统性扰动；`bug_hunting/monitor` 的 29 例是唯一在调度层面做过文章的。
3. **死锁**：判据只有「超时跑不完」。没有 wait-for 图或锁序检查。
4. **线程创建/销毁的极端频率**：`test/stress` 有（30 万条/轮量级），但它不进日常套件。

## 5. 建议的下一步

1. 给 TSan 树补编 `util/concurrent` + `rpc` 约 30 个二进制，先跑一次把「新增竞争」计数出来；
2. B59 按 §3 的 20 种子统计窗口做一次；如果仍为零报告，把结论写成「在 N 个种子 × 120 s 的
   aubsan 窗口内不可复现」，而不是「已修」；
3. 给 `SynchronousQueue`/`LinkedTransferQueue`/`Exchanger` 补「错峰到达」用例（这三个类的
   语义就是「谁来接、谁先到」，同时到达测不出来）。
