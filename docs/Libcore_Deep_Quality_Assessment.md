# COMO Libcore 第二阶段深度质量验证 —— 第一阶段现状调查与质量基线

State: **Current**（第一阶段完成；第二至第四阶段按 §8 的计划逐项推进）

- 调查对象：`/home/xilong/como/como`，HEAD = `64ecbd26`（2026-11-14 15:14，"运行时与工具：/proc 的千字节数读进 int …（B312）"）
- 调查方式：只读源码与文档 + 一次完整回归（构建 + 运行），不修改任何实现与测试
- 本文只回答「现在有什么、缺什么、先做哪一件」；专项结论在各自报告里（见 §0.2）

---

## 0. 本文件的位置

### 0.1 阶段划分

| 阶段 | 内容 | 状态 |
|---|---|---|
| 第一阶段 | 现状调查、能力清点、缺口量化、风险排序、第二阶段计划 | **完成（本文）** |
| 第二阶段 | 十项专项验证（差分 / 内存 / 契约 / Fuzz / 并发 / 故障注入 / 变异 / 编译器 / 缺陷模式 / 反射驱动原型） | 未开始 |
| 第三阶段 | 确定性缺陷的最小复现、根因、修复、回归 | 未开始 |
| 第四阶段 | 汇总为总体评估与改进计划 | 未开始 |

### 0.2 交付物与本文的对应

任务要求的九份文档，第一阶段只写第 1 份；其余在第二阶段各专项结束后落地，本文 §8 给出每份的产出方式与前置条件。

| 交付物 | 状态 | 说明 |
|---|---|---|
| `Libcore_Deep_Quality_Assessment.md` | **本文（基线版，§13 持续更新）** | 第二至四阶段完成后更新为终版 |
| `Libcore_Memory_Safety_Report.md` | **已落地（一轮闭环）** | 六条缺陷 B313–B318，见 §13.1 |
| `Libcore_Fuzz_Test_Report.md` | **已落地（第一批）** | 3400 次既有种子 + 两个新入口，见 §13.2 |
| `Libcore_API_Contract_Audit.md` | **已落地（静态面）** | 三项扫描零缺陷 + 契约块覆盖，见 §13.5 |
| `Libcore_Concurrency_Test_Report.md` | **已落地（第一批）** | aubsan 6 种子 × 120 s，见 §13.6 |
| `Libcore_Differential_Test_Report.md` | **已落地（第一批）** | Charset 逐步解码 196 行真值，见 §13.10 |
| `Libcore_Mutation_Test_Report.md` | **已落地（第一批）** | 驱动入库 + 12 组，Score 9/12 → 11/12，见 §13.7 |
| `Libcore_Compiler_Matrix_Report.md` | **已落地（第一批）** | gcc -O2 / gcc -O3 / clang 各一套，见 §13.8 |
| `Libcore_Fault_Injection_Report.md` | **已落地（第一批）** | 写失败 / 打开失败 / fd 耗尽，见 §13.9 |
| `Libcore_Bug_Knowledge_Base.md` | **已落地（第一批）** | 六族 + 可执行检索，见 §13.11 |
| `Libcore_Reflection_Driven_Prototype.md` | **已落地（第一版原型）** | 208 coclass × 292 接口，见 §13.12 |
| `Libcore_Quality_Improvement_Plan.md` | 待第四阶段 | 与本文 §8 的计划首尾相接 |

### 0.3 与既有 `docs/audit/` 系列的关系

`docs/audit/01..07`（2026-11 的全面质量审计）已经覆盖了「代码走查 / Android 语义一致性 / 白盒判据 /
内存生命周期 / 并发 / 缺陷清单 / 风险」。本阶段不重做那七份的结论，而是把它们当成**输入与基线**，
把「还缺哪种验证能力」单独列出来。读本文时若想看某条缺陷的完整根因，按 §6 的索引去 `docs/audit/06`
与 `docs/ai/known-issues.md`。

---

## 1. 调查方法与可复现证据

本文每个数字都能用下面几条命令重算（在同一台机器、同一份 HEAD 上）：

```bash
# 全量回归（含构建；本次 7 分 51 秒）
cd /home/xilong/como/como
./tools/runAllTests.sh -t como_linux_x64 -o /home/xilong/hd8t/tmp/suite-p1

# 契约清单（343 接口 / 208 coclass / 3366 方法 / 773 anomalies）
python3 tools/libcore_inventory.py --root . --src libcore --out /tmp/inv --name libcore --quiet

# 用例规模
grep -rhoE '^TEST(_F)?\(' test --include=*.cpp | wc -l

# 真值表（差分）目录数
grep -rln "WhatJavaAnswers\|WhatEveryLine" test/libcore --include=*.cpp | wc -l

# 被跳过的用例
grep -rn "GTEST_SKIP\|DISABLED_" test --include=*.cpp
```

本次实测的回归结果（`/home/xilong/hd8t/tmp/suite-p1/summary.txt`）：

```text
 Test binaries : 263
   Passed      : 261
   Failed      : 0
   Skipped     : 2        (entrypoint/testEntryPoint、runtime/rpc/testZMQ：无 gtest 输出)
 Total cases   : 4151 (failed 0)
 Start 15:22:41 / End 15:30:32
```

构建产物与 HEAD 一致（`bin/target` 与 `out/target` 的 `libcore.so` / `comort.so` md5 相同，且 mtime 晚于
B312 的源码改动），所以这一份基线可以当第二阶段的对照基准。

> 注意：`docs/libcore/migration_status.md` 与 `docs/audit/*` 里写的基线（248 二进制 / 4022 例）**已落后**。
> 从那之后新增了目录（`testTimer`、`testScanner`、`testPermissions`、`testJapaneseImperialCalendar`、
> `testThreadLocal`、`testAttributedString`、`testFormatter` 等）与 RPC 阶段的例数。以本文的 263 / 4151 为准，
> 并要求后续每批的 +N 能逐条对应到新增判据。

---

## 2. 代码与构件规模

| 项 | 数 | 来源 |
|---|---:|---|
| `libcore/src`（C++ 实现） | 173,328 行 | `find libcore/src -name '*.cpp' \| xargs wc -l` |
| `libcore/inc`（公共头） | 73,024 行 | 同上（`*.h`） |
| `libcore/cdl`（契约） | 58,265 行 / 353 文件 | `find libcore/cdl -name '*.cdl'` |
| `como/runtime`（运行时） | 62,555 行 | `find como/runtime` |
| `test`（不含 Java 探针） | 332,472 行 | `find test` |
| 接口 / coclass / 枚举 | 343 / 208 / 6 | inventory |
| 接口方法 / 构造器 | 3366 / 114+ | inventory |
| 命名空间 | 46 | inventory |
| 参与编译的实现类（`implementation`） | 400 | inventory |

按命名空间看方法数（决定「哪一块值得投入」的第一层依据）：

```text
como::util                703     como::io                  444
como::core                420     como::util::concurrent    255
como::text                187     libcore::io               166
como::io::channels         94     como::util::concurrent::atomic 93
como::math                 86     como::util::calendar       83
jing::system               79     como::core::MathStatic     64
como::io::charset          55     como::util::concurrent::locks 53
como::util::typescript     50     como::net                  48
como::util::regex          45     libcore::util              39
libcore::icu               36     （其余为各 *Static::Class 与少量命名空间）
```

---

## 3. 测试体系现状

### 3.1 三层测试树

| 树 | 目录 | `TEST` 用例 | 用途 |
|---|---:|---:|---|
| `test/libcore` | 197 | 3295 | libcore 公开 API 的行为测试（按包组织） |
| `test/runtime` | 62 | 382 | Runtime 自身：array/string/reflection/rpc/util/mutex… |
| `test/bug_hunting` | 26 | 488 | 为已修缺陷建的守护用例 + 专项探针（memory/lifecycle/parse/nio/soak/…） |
| `test/compiler*` | 3 | — | CDL 编译器与生成器 |

编译出的测试二进制 268 个（`runAllTests.sh` 收集 263 个；差额是 RPC 阶段的 service 端与几个无 gtest 输出的）。

### 3.2 构建树（现状）

| 树 | 配置 | 体积 | 可用性（本次核对） |
|---|---|---|---|
| `como.linux.x64.rls` | `-Os`、`-fvisibility=hidden`、出货配置 | 1.3 G | **完整可用**（263 二进制，本次基线跑的这棵） |
| `como.linux.x64.dbg` | `-O0 -g` | 2.5 G | 存在，未核对完整度 |
| `como.linux.x64.dbg.address-undefined` | ASan + UBSan | 1.4 G | **只有 11 个测试二进制**，需补齐才能做内存专项 |
| `como.linux.x64.dbg.thread` | TSan | 530 M | **只有 1 个测试二进制**，需补齐才能做数据竞争专项 |

`como_linux_x64_cov`（`--coverage -O0`）目标存在，但没有对应的 `out` 树，也没有任何已归档的覆盖率数据
（§5.4 把它列为缺口）。

### 3.3 驱动器与工具

| 资产 | 位置 | 现状 |
|---|---|---|
| 回归驱动 | `tools/runAllTests.sh` | 构建 + 单跑 + RPC 阶段（起 servicemanager/service）+ 汇总；`-t/-f/-x/-s/-o/-T/-R` 齐备 |
| 压测驱动 | `tools/runStressTest.sh` | `--duration/--threads/--seed/--target` 等；30 分钟长跑有基线（`docs/StressTest.md`） |
| 契约清单 | `tools/libcore_inventory.py` | 解析 CCDL，输出 JSON/MD，含 `anomalies` 与 `--comments` 覆盖度 |
| 迁移盘点 | `tools/libcore_migration_status.py` | 按全套日志生成 `migration_status.md`（数出来的） |
| 静态扫描 | `test/libcore/probes/python/{scan_nullparam,misra_scan,fix_comod_all}.py` | 「接口指针不判空」「一行一条语句」「逗号 walk」三类模式扫描 |
| 变异脚本 | `test/libcore/probes/python/mut189,190,192,193,194.py` | 五个一次性批次，写死路径，模式正确（备份→变异→重编→跑→恢复） |
| Java 真值探针 | `test/libcore/probes/**/*.java` | 48 个程序，README 有 47 行的「探针 → 测试目录 → 行数」索引 |
| 并发 soak | `test/libcore/como/util/concurrent/soak`（`comoConcurrentSoak`） | 语义判据 `lost from maps` + ASan 报告，多种子 |
| 反射压力 | `test/bug_hunting/{reflect,reflectstress,metadata}` | 元数据字节随机、并发首次构建、参数类型可达性 |

---

## 4. 十项专项能力矩阵

判定口径：**已有**＝有可复用的实现与判据；**部分**＝有骨架但覆盖面或可复跑性不足；**缺失**＝仓库内没有。

### 4.1 Android 差分测试　`部分（偏强）`

已有：

- 95 个测试目录持有**整表式** Java 真值（关键字 `WhatJavaAnswers` / `WhatEveryLine`），集中在
  `util`（53）、`io`（16）、`core`（13）、`text`（3）、`math`（3）；
- 另有 35 个目录以「逐条断言旁注 java 答案」的方式对照（如 `io/charset/coder`、`io/file`、`security/cca`）；
- 48 个 Java 探针程序入库，README 说明「表可重新推导」；
- 并发类走的是另一条路：由 jsr166 测试改写而来（`jsr166_tests_migration.md` 有 13 批编年）。

缺口：

- **50 个测试目录完全没有 java 对照**（`util/dataview` 49 例、`libcore/io` 61 例、`core/class` 45 例、
  `io/charset/coder` 46 例、`io/socketchannel` 42 例、`util/stdvector` 42 例、`util/stdstring` 33 例 …）；
- **只有 38 个测试目录的探针在仓库里**，其余 57 张表无法从仓库重新推导（探针留在了会话目录）；
- `java.util.concurrent` 的 15 个类**没有 Java 真值表**，只有 jsr166 的语义判据；
- ICU 底座（`Locale`、`DecimalFormat`、`SimpleDateFormat`、`TimeZoneNames`）无法直接差分，
  已有结论多为「与桌面 JDK 不同的既有偏离」（`docs/libcore/libcore_gap.md` §10.4）。

### 4.2 Fuzz Testing　`部分（弱）`

已有：

- 手写随机行驱动：`test/bug_hunting/parse`（数字/正则/日期格式/小数格式，固定种子，可 `*_SEED` 覆盖，
  曾扫 3000 种子 ≈ 900 万条模式）、`bug_hunting/core` 的 `StringFuzz`、`bug_hunting/metadata` 的
  `MetaFromBytes`（固定种子改元数据字节）、`test/llm_device`（随机抽 coclass 调方法）；
- 并发随机压力：`test/stress`（26 个随机 Op）。

缺口：

- **没有覆盖率引导的 fuzz**（仓库内 `LLVMFuzzerTestOneInput` 只在 `external/libzmq`，libcore 一个都没有）；
- 失败时**不自动保存输入、不自动最小化**：种子只是打印出来，靠人复现；
- 随机面覆盖的模块少：String/集合/IO/NIO/正则之外，`Formatter`、`Scanner`、`Properties`、
  `Charset` 编解码、`Parcel` 序列化都没有随机入口；
- 没有「同一输入在 ASan 树下再跑一次」的自动串联。

### 4.3 内存安全与资源生命周期　`部分（强在判据，弱在常备工具链）`

已有：

- `test/bug_hunting/memory`（未对齐地址读写 6 例）、`lifecycle`（引用计数 10 例，含并发 AddRef/Release）、
  `invokepool`（线程池槽位所有权）、`stateful`（有状态模型的重复故事）、`soak`；
- 历史判据里大量「UAF / double free / 越界」修复（B276、B279、B283、B287、B289、B310 等），每条都有改前对照；
- 泄漏判据：加载/卸载前后对象计数、`/proc/self/fd` 与 `/proc/self/task` 计数（`bug_hunting/load`、`soak`）。

缺口：

- **aubsan 树只编了 11 个二进制**，做一次全量内存专项需要先补构建（成本见 §5.4）；
- LSan 只以 `detect_leaks=0` 的方式使用（元数据常驻泄漏被当成既存），**没有「新增泄漏」的判据**；
- 没有 `MSan`（未初始化读）与 `-fsanitize=leak` 的独立配置；
- 没有 `Clang Static Analyzer` 的报告（仓库内的静态手段是自写扫描器，§3.3）。

### 4.4 并发正确性　`部分（soak 强，调度扰动弱）`

已有：

- `comoConcurrentSoak`（release 5 种子 × 300 s、aubsan 互补跑）判据是 `lost from maps` + ASan；
- `test/stress`（8 线程、RPC + 反射 + 并发混合，30 分钟基线）；
- jsr166 迁移过来的并发判据（`concurrent` 目录 15 个类，含 StampedLock/ReentrantReadWriteLock/Exchanger）；
- 线程调度相关的专项目：`bug_hunting/monitor`（29 例，含孤儿监视器）、`bug_hunting/concurrency`（元数据并发首次构建）。

缺口：

- **TSan 树只有 1 个二进制**；既有的 TSan 结论是「数十条 singleton 竞争既存」，但没有分模块的白名单与门槛；
- 没有死锁检测器（只靠超时判「跑不完」）；
- 没有「随机调度扰动」的通用装置（如错峰/随机让出/优先级反转注入）；
- 公平性、饥饿、丢失唤醒只能靠个别用例（`OneOfManyThreads…` 之类），没有系统性矩阵。

### 4.5 Mutation Testing　`部分（历史量大，不可复跑）`

已有：

- 编年文档里累计记录的变异组约 **832 组**（`grep "变异 [0-9]* 组" docs/...`），绝大多数「全红」；
- 仓库内 5 个脚本（`mut189/190/192/193/194.py`）示范了正确模式：备份 → 摘守卫 → 重编 →
  跑判据 → 恢复 → 基线核对；
- 已经沉淀出「等价变异」的判据（下面 §6.3 的三种成因）。

缺口：

- 没有统一的变异驱动（选点、批量、超时、结果汇总），没有**可复跑的变异分数**；
- 没有按模块统计的分数，也没有「新增判据是否提高分数」的回归口径；
- 变异脚本写死绝对路径与固定 `TEST` 路径，换模块要重写。

### 4.6 API 契约与异常语义审计　`部分（底座好，覆盖低）`

已有：

- `tools/libcore_inventory.py` 能枚举 343 接口 / 3366 方法 / 参数方向 / 契约块编号，并报 `anomalies`；
- `test/libcore/como/core/class`（45 例）是全构件级的一致性扫描（每个方法按名字+签名可找回、
  每个构造器可按签名找回、名字三处一致、assignable 单向），`test/runtime/reflection`（23 例）覆盖元数据面；
- 错误码传播的判据已成体系（B222、B251、B253 等「拒答必须传播且一字不写」）。

缺口：

- **契约块（`//@IX_N#`）只覆盖 218/3366 个方法**；751 处重载声明里 214 处有块，**537 处重载没有块**
  （inventory 的 773 条 anomalies 几乎全是这一条约定噪声）；
- **50 个接口从未被任何测试引用**（`IBaseCalendar`、`IObjectInput(ObjectInputStream)`、`ISocket`、
  `IStreamDecoder/Encoder`、`IStruct*` 一族、`IICU`、`ILocaleData`、`ITimeZoneNames`、`IReporter` …）；
- **28 个 coclass 从未被任何测试引用**（`CICU`、`CLocaleData`、`COs`、`CStruct*`、`CSocketOptions`、
  `CBlockGuard`/`CCloseGuard`、`CPathClassLoader`、`CFDBigInteger` …）；
- 没有「CDL 声明 ↔ C++ 实现签名」的自动比对（现在是靠编译期 + 人工看）；B13 的
  `[out] T*` 语义偏差就是靠人发现的，至今未修（4 个 `Format` 方法反射够不着）。

### 4.7 故障注入与异常恢复　`部分（只有装载与元数据两条路）`

已有：

- `bug_hunting/load`：7 例——路径不是构件、文件不是构件、名字不存在、卸载后重新装、装载/卸载不残留、
  属性与元数据一致、同一构件两次是同一份；
- `bug_hunting/metadata`：损坏/随机化元数据字节的拒绝与服务不崩；
- `bug_hunting/rpcproto`：手工构造畸形请求包喂 `stub->Invoke`（缺参、错类型、半截包）。

缺口：

- **没有分配失败注入**（无 `LD_PRELOAD` 的 malloc 失败器，也没有「取不到内存就拒绝」的路径判据）；
- 没有线程创建失败、fd 耗尽、磁盘写失败（`ENOSPC`）、文件只读等注入；
- 没有 RPC 对端异常退出的自动化（`clientZMQObjectLeak` 只测对象回收）；
- 没有「部分成功、后续失败」的组合注入（例如写一半后失败，对象状态必须可辨）。

### 4.8 编译器与工具链交叉验证　`缺失（只有一棵 gcc）`

现状：

- 唯一编译器是 gcc 11.4；Clang 14 已安装但 x64 目标**没有 clang 工具链文件**
  （`toolchain/clang` 只被 `como_android_aarch64.cmake` / `como_openEuler_riscv64.cmake` 引用）；
- 优化级只有 `-Os`（rls）与 `-O0 -g`（dbg），**没有 `-O2` / `-O3` / ThinLTO**；
- 架构目标有 aarch64 / riscv64 / x32 / aarch32，但本次未验证其构建状态；
- sanitizer：ASan+UBSan（aubsan）、TSan（thread）两个目标存在；无 MSan。

因此「未定义行为 / 优化敏感 / 平台差异」这一类缺陷目前只能靠 `-O0` 与 `-Os` 两种编译形态发现，
`-O2` 下的别名/生命周期假设类缺陷会是盲区（而 `-Os` 与 `-O0` 恰恰最容易掩盖它们）。

### 4.9 历史 Bug 模式分析　`已有（文献量大）`

- 缺陷编号已到 **B312**；`docs/audit/06-defect-list.md` 逐条登记 B240–B289（44 行）；
  `docs/ai/known-issues.md` 保留 B13/B14/B276/B287/B288/B289/B312 与 A1–A3 的完整条目；
- 两份编年（`android_tests_migration.md` 10,481 行 276 节、`jsr166_tests_migration.md` 5,668 行 13 批）
  记录了每批的「判据 / 改前对照 / 变异 / 回归数字」；
- 模式已成型（§6.2 归纳为六族）。

缺口：模式是**叙述型**的，没有机器可检索的标签（没有「症状 → 代码形态 → 检索命令」的索引），
所以「新模块有没有同类写法」目前靠人回忆。

### 4.10 测试体系完整性审计　`部分`

已有：

- `tools/libcore_migration_status.py` 把 Android 侧 7331 + 3408 个方法声明与 COMO 侧 2739 个 `TEST` 对上号
  （136 个测试类对得上），并逐条解释「为什么这一类没有本地判据」；
- `docs/libcore/libcore_gap.md` 的 G 表（P0/P1/P2）登记实现缺口与已闭环项。

缺口（本次实测）：

| 现象 | 数量 | 位置 |
|---|---:|---|
| 完全没有任何 gtest 断言的测试文件 | 3 | `test/runtime/IP_Utils/main.cpp`、`test/runtime/util/testStrToX_Hashmap.cpp`、`test/runtime/util/testMac.cpp` |
| 存在只 printf 不判定的用例 | 6 个文件（其中 3 个整文件零断言） | `test/runtime/util/{testMutex,testTimespecUtils,testDebugUtils,testStrToX_Hashmap,testMac}.cpp`、`test/runtime/IP_Utils/main.cpp`（冒烟型） |
| `DISABLED_` 用例 | 2 | `RuntimeArrayAtOnce.DISABLED_WhatIsReadWhileItIsGivenAnotherIsWhole`（B288 的记录）、`DataViewPerformance.DISABLED_WhatAPrimitiveReadAndWriteCosts`（性能） |
| `GTEST_SKIP` | 21 | 15 个「没有 rpcservice 在跑」、5 个「时区库不在」、1 个「地址空间 < 4 TiB」 |
| 行覆盖率数据 | 0 | `como_linux_x64_cov` 目标存在，从未归档过报告 |

另外两处「体系性」风险（不是用例本身的问题）：

1. **套件例数会被日志污染**：运行时工作线程往 stdout 写 DEBUG 日志会插断 gtest 汇总行，导致某个二进制
   被解析成 `(0 cases)`、总数虚低。本次 263 个二进制全部解析出例数（`grep -c "(0 cases)"` = 0），
   说明当前配置干净；但这仍是「看总数先看 Failed」这条纪律的由来。
2. **测试环境强耦合**：`-s` 跑全套会拿着旧二进制；改了公共 `.cdl` 之后测试目录的生成物（`libcore.cpp`、
   `_cdlc_generated_all.*`）不会自动刷新；`LD_PRELOAD`/`LIB_PATH` 残留会伪装成回归。这些都写进了
   `docs/ai/testing.md`，但**没有一条自动检查**。

---

## 5. 量化缺口（本次实测）

### 5.1 差分（§4.1 的展开）

| 分档 | 目录数 | 用例数 |
|---|---:|---:|
| 整表式 Java 真值 | 95 | 2139 |
| 逐条旁注 java 答案 | 35 | 599 |
| 完全没有 java 对照 | 50 | 557 |

按模块看「整表式」的密度：

```text
util            55/88 个目录有表        core           14/33
io              16/39                  text            3/12
math             3/3                   net             2/3
misc             2/2                   security        0/4
```

### 5.2 契约（§4.6 的展开）

| 项 | 数 |
|---|---:|
| 接口方法总数 | 3366 |
| 带契约块的方法 | 218（6.5%） |
| 重载声明数 | 751 |
| 其中带契约块 | 214 |
| inventory anomalies | 773（其中 745 条是「重载缺契约块」的约定噪声） |
| 从未被测试引用的接口 | 50 / 323 |
| 从未被测试引用的 coclass | 28 / 208 |

### 5.3 弱断言与跳过（§4.10 的展开）

见 §4.10 表格。要点：**零断言的文件只有 3 个，且都在 `test/runtime` 的老代码里**；
libcore 侧没有「只跑不断言」的用例（判据都落在 `EXPECT/ASSERT` 或断言助手里）。

### 5.4 sanitizer 树（成本，决定第二阶段能做多大）

| 树 | 已编二进制 | 补齐全量的大致成本 |
|---|---:|---|
| aubsan | 11 / 268 | 整树重编估计 25–40 分钟（`-O0` + 双 sanitizer，本机 24 核；未实测），之后每次改实现增量 1–2 分钟 |
| tsan | 1 / 268 | 同上；跑测试必须 `setarch x86_64 -R`（否则启动即 `unexpected memory mapping`） |

结论：内存与并发专项**不能一次铺满全树**，应先按模块（`util/concurrent`、`io`、`core/string*`）分片。

### 5.5 变异（§4.5 的展开）

- 历史约 832 组、几乎全红，但**分散在数百次会话里**，脚本多数未入库；
- 入库 5 个脚本，模式正确但不能批量；没有「一次跑完 20 组并自动汇总」的驱动；
- 没有变异分数的历史曲线，只有「本批 13 组全红」这样的句子。

### 5.6 故障注入（§4.7 的展开）

已覆盖：构件装载失败、元数据损坏、RPC 畸形包。
未覆盖：分配失败、线程创建失败、fd 耗尽、磁盘满、对端进程死亡、锁等待超时。

---

## 6. 缺陷历史画像

### 6.1 分布（以 `docs/audit/06` 的 44 条 B240–B289 为样本，加上 known-issues 的 7 条）

| 模块 | 条数 | 典型 |
|---|---:|---|
| `util`（集合 / 正则 / Formatter / Scanner） | 13 | B242 AddAll 丢答、B249 树化 tie-break、B285 正则引擎 |
| `util/concurrent`（CHM/TimeUnit 等） | 5 | B276 槽位先写后加引用、B287 扩容跨桶、B279 可选出参段错误 |
| `io`（流 / 通道 / NIO / Memory） | 5 | B280 窗口溢出、B282/B283 null 数组当空数组、B289 未对齐批量读 |
| `text`（格式 / 日期 / 数字解析） | 5 | B272 拒绝种类混同、B273 非整数被写成空、B274 解析四处与 ICU 不同 |
| `core`（String/Math/线程） | 5 | B246 `ValueOf(Object)`、B251 AbstractStringBuilder 写坏、B265 Round |
| 运行时（反射 / 元数据 / 类型） | 3 | B240 静态方法反射调用、B284 类型链成环、B288 `Array` 句柄契约缺口 |
| `math`（BigInteger/BigDecimal） | 2 | B263 哈希、B264 素性 |
| 构建/生成器（CMake / cdlc） | 3 | B241 deleted 构造器、B270 缺生成规则、B278 头文件缺 include |
| `security` / `net` / 测试桩 | 3 | B261 Permission 族、B275 InetAddress 哈希、B269 出参共用 |

### 6.2 六族根因（可检索）

1. **回答被丢弃**：`FAIL_RETURN` 缺失 / 逗号表达式 / `if (X(...), y)`（B194、B222、B242、B251、B253）。
2. **该拒绝的没拒绝**：null、负长度、越界窗口、非法枚举（B280、B282、B283、B279 的姊妹形态）。
3. **窗口/边界算错**：`offset + length` 溢出、`<=` 与 `<`、终点含不含（B280、B300）。
4. **并发下的「两步读」**：指针与长度分两次读、引用计数与槽位不同步（B276、B287、B59、B288）。
5. **Java 语义没搬全**：异常类型、`null` 的规矩逐条不同、哈希算法、`trim` 的字符集合（§6.3）。
6. **生成物/构建面**：cdlc 生成物与 `.cdl` 不同步、公共头未 COPY、生成规则缺失（B241、B270、B278）。

### 6.3 等价变异的三条成因（历史结论，直接决定变异专项怎么读结果）

- 这一处**没有可观察差别**（两处同样的话守着同一件事，只改一处被另一处补上）；
- **这一族问到了没有**（真值表里没有造出那个形状，改一处仍绿）；
- **换个形状问同一件事**才看得出（无符号加法 vs 有符号加法生成同一条指令）。

这三条已经导致至少五个批次「误判为用例写不够」，第二阶段必须先把它们写成判定流程。

---

## 7. 风险排序

排序依据：缺陷历史密度 × 现有判据强度 × 缺陷可观察性（越难观察越危险）。

| 等级 | 模块 | 依据 |
|---|---|---|
| **高** | `util/concurrent`（CHM/CLQ/BlockingQueue 族） | B59 UAF 尾巴未闭环；并发缺陷概率性、单跑不显；判据靠 soak 与多线程用例，覆盖面靠人设计 |
| **高** | `io`（流 / 通道 / NIO Buffer） | 本样本 5 条且都是「一处修完、同族的其它类漏掉」（B280→B282→B283）；`io/socketchannel` 42 例没有 java 对照 |
| **高** | 运行时对象生命周期（AddRef/Release/Probe、RPC 对象、跨构件） | B288 契约缺口（Array 句柄不可跨线程读写）已记档未修；`test/bug_hunting/lifecycle` 只有 10 例 |
| **中高** | `text`（Formatter/DecimalFormat/SimpleDateFormat/Scanner） | ICU 底座导致无法差分；历史缺陷多但判据已较密 |
| **中** | `libcore/icu`、`libcore/io`（OS 结构体一族） | 36 + 166 个方法，测试引用度低；`CStruct*`/`CICU` 等 28 个 coclass 无测试引用 |
| **中** | 反射与元数据 | 判据强（reflect/reflectstress/class），但 `IMetaType` 跨构件参数的路径仍有盲点 |
| **低** | 包装类与 `Math` | 差分最密（整表 + 位级真值），近期只查出零散偏离 |
| **低** | 集合（非并发） | 整表差分 + 状态模型故事（stateful）+ 45 例契约扫描 |

---

## 8. 第二阶段执行计划

原则：**每项专项独立记录、独立判据、独立回退**；一次只推进一项，做完一项再开下一项（避免
「一次生成大量测试却没有真发现」）。每项都先给「能用什么现成资产」，再给「第一批动作」。

### 8.1 优先级 1：差分测试补齐（产出 `Libcore_Differential_Test_Report.md`）

- 复用：95 张表的生成模式 + 48 个探针 + `probes/README.md` 的索引约定。
- 第一批目标（按「方法多、判据少、历史缺陷多」挑）：
  1. `util/dataview`（49 例，无表，B 系列曾出过 Resize 与块搬移问题）；
  2. `io/socketchannel` 与 `io/channels`（42 + 5 例，窗口族高发区，用 `Pipe`/本地 socket 可单机差分）；
  3. `libcore/io`（61 例，`Memory`/`Os`/`IoBridge`，可直接对 `/proc`、`brk`/`mmap` 行为做对照）；
  4. `util/stdvector` / `util/stdstring`（75 例，ArkTS 类型面，无 java 对应时改用「性质判据」）。
- 判据要求：改前必须实测红（回退实现重编），改后绿；表必须能被仓库内的探针重新推导。

### 8.2 优先级 2：内存安全专项（产出 `Libcore_Memory_Safety_Report.md`）

- 复用：`bug_hunting/{memory,lifecycle,invokepool,soak}` 的判据形态；aubsan 树。
- 第一批动作：
  1. 在 aubsan 树按模块补编（先 `util/concurrent` + `io` + `core/string*`，约 60 个二进制）；
  2. 单跑这批二进制，记录 ASan/UBSan 报告条数（本次基线只有 release 的 0 失败，**不是** sanitizer 证据；
     aubsan 全量尚未跑过，见 §5.4）；
  3. 针对 B288（Array 句柄跨线程）设计与实现无关的检测方式（现有 DISABLED_ 用例会弄坏堆，
     需要改成「分离进程 + 检测 aborted」的形态才能进套件）；
  4. 对 `AddRef/Release/Probe` 做一次「账目平衡」的系统性判据（已有生命周期用例只有 10 例）。
- 判据要求：报告条数为 0 才算过；任何新增报告先复现、再定性（是测试自己的探针还是实现）。

### 8.3 优先级 3：API 契约审计（产出 `Libcore_API_Contract_Audit.md`）

- 复用：`tools/libcore_inventory.py`（含 anomalies），`test/libcore/como/core/class` 的扫描式判据。
- 第一批动作：
  1. 把 50 个「无测试引用」的接口与 28 个「无测试引用」的 coclass 逐个定性：是「模型不需要」
     （如 `IStruct*`）、「只能内部用」（如 `IICU`）还是「该有测试但没有」；
  2. 对「该有测试」的那一批建最小契约用例（输入约束 + 错误码 + 失败后状态），不求多；
  3. 把 B13（`[out] T*` 记成 OUT）这类「声明与实现语义不一致」做成可检索清单（4 个 `Format` 方法起）。
- 判据要求：每条契约至少一条「拒绝路径」断言；不允许只测正常路径。

### 8.4 优先级 4：Fuzz 专项（产出 `Libcore_Fuzz_Test_Report.md`）

- 复用：`bug_hunting/parse` 的「固定种子 + 可覆盖 + 每步记账」模式。
- 第一批动作（不引入 libFuzzer，先把「可复现」做扎实）：
  1. 给现有四个随机入口加「失败即落盘」：输入、种子、调用序列、返回码，写到 `$OUT/…/fuzzfail/`；
  2. 新增三个入口：`Charset` 编解码（非法字节序列 / 代理对截断）、`Parcel` 反序列化（长度字段撒谎）、
     `Formatter` 格式串小语言（已有正则/日期/小数三条同类经验）；
  3. 最小化：对失败输入做「删除一行/截断一半」的贪心缩减，保留仍触发失败的样例；
  4. 每个新入口先在 release 跑 3000 种子，再在 aubsan 树跑失败的种子。

### 8.5 优先级 5：并发正确性专项（产出 `Libcore_Concurrency_Test_Report.md`）

- 复用：`comoConcurrentSoak`、jsr166 判据、`bug_hunting/monitor`、stress。
- 第一批动作：
  1. 在 TSan 树补编 `util/concurrent` 与 `rpc`（约 30 个二进制），把既存 singleton 竞争与
     「本模块新增竞争」分开（用 `tools/tsan.supp` + 二进制级结果表）；
  2. 给三个「会等的」类（SynchronousQueue/LinkedTransferQueue/Exchanger）补「错峰到达」的
     调度扰动用例（现有用例多是同时到达）；
  3. B59 的账本探针已在树里（ASan-only），跑 120 s × 6 轮的统计窗口，给「是否闭环」一个结论；
  4. 死锁判据：对 `LinkedBlockingDeque`/`BlockingQueue` 族做「两个方向同时拿锁」的矩阵。

### 8.6 优先级 6：故障注入（并入内存/契约报告，或独立小节）

- 第一批动作：
  1. 写一个 `LD_PRELOAD` 的 malloc 失败器（按调用序号失败），对 10 个「会分配」的公开入口
     验「返回 OOM 且对象状态不变、不泄漏」；
  2. fd 耗尽：用 `ulimit -n` 压到很小，跑 `File*Stream`/`Socket` 的打开路径；
  3. RPC 对端死亡：客户端调用中 kill service，判「错误码 + 对象可回收 + 不崩」；
  4. 磁盘满：用 `tmpfs` 限制容量，测 `FileOutputStream`/`RandomAccessFile` 的写失败路径。

### 8.7 优先级 7：变异测试（产出 `Libcore_Mutation_Test_Report.md`）

- 第一批动作：
  1. 写一个通用驱动（选点表 = `(名字, 文件, old, new, 目标二进制, filter)`，批量跑、超时、汇总分数），
     把 `mut189..194` 的五个脚本作为回归样例；
  2. 对三个高风险模块各做 20 组（`util/concurrent`、`io`、`util/集合`），只统计「非绿」比例；
  3. 每组结果必须落「等价 / 转红 / 段错误 / 超时」四类之一，并按 §6.3 的三条成因归因；
  4. 产出「未被检出」的清单，作为下一轮判据的输入（而不是直接改实现）。

### 8.8 优先级 8：编译器交叉验证

- 第一批动作：
  1. 新增 `-O2` 与 `-O3` 的 x64 配置（只改 `build/como_linux.cmake` 的 flags 分支，不动源码），
     跑全套或至少 `util` + `io` + `concurrent` 三段；
  2. 新增 clang 的 x64 工具链文件（Clang 14 已就位），先只编 libcore（不跑测试）看告警与
     与 gcc 的行为差异；
  3. ThinLTO 只在 `-O2` 配置上试一次，重点看 `AutoPtr`/`Array` 这类生命周期敏感代码。
- 判据：同一批用例在两种编译器 / 两种优化级下都必须 0 失败；任何差异先定性为 UB 还是实现假设。

### 8.9 优先级 9：缺陷模式知识库（产出 `Libcore_Bug_Knowledge_Base.md`）

- 第一批动作：把 §6.2 的六族变成「症状 → 代码形态 → grep 命令 → 已有判据」四列检索表，
  并为每族挂上 2–3 个历史 B 号；再用它扫一遍 50 个无测试引用的接口所在实现。

### 8.10 优先级 10：反射驱动的自动化原型（可行性 + 原型，不改 Runtime）

- 复用：`IMetaComponent`/`IMetaCoclass`/`IMetaMethod`/`IClass` 的现有面（`testClass` 45 例已证明可达）；
  `test/llm_device` 已有「随机抽 coclass 调方法」的原型。
- 第一版原型（只做三件事，不追求全覆盖）：
  1. 从元数据枚举「公开方法 + 参数类型 + 方向」，按类型生成边界输入（整数 0/±1/MIN/MAX、空串、
     空数组、null 接口指针）；
  2. 调用后检查三件不变量：返回码与对象状态一致（失败不改变可见状态）、对象仍可被问（未崩）、
     引用计数回到原值；
  3. 把失败写成一行的复现脚本（coclass + 方法 + 参数），供人工转成 gtest。
- 明确不做：自动生成断言、自动改 Runtime、自动修改实现。

---

## 9. 质量指标基线（只填实测值）

| 指标 | 当前实测 | 目标（第二阶段末） |
|---|---|---|
| 差分测试一致率 | 无法给单一比例：95 个整表目录全绿，35 个旁注目录全绿，50 个目录无对照 | 无对照目录降到 30 以内，且新增的每个表都有仓库内探针 |
| Fuzz 缺陷发现数 | 0（本阶段未跑 fuzz） | 建立 3 个新入口，给出「有效输入数 / 崩溃数 / 挂起数」 |
| 内存安全问题 | release 全套 0 失败（不是 sanitizer 证据）；aubsan 树只覆盖 11 个二进制，未跑出结论 | aubsan 覆盖 ≥ 80 个二进制，ASan/UBSan 报告 0 |
| 并发缺陷数量 | soak 5 种子 × 300 s 全绿（历史基线）；B59 未闭环 | B59 给出结论（闭环或明确「无法复现的条件」） |
| Mutation Score | 不可计算（历史 832 组分散、无驱动） | 三个模块各 20 组，给出「非绿比例」与未检出清单 |
| API 契约覆盖率 | 方法 218/3366（6.5%）；接口被测试引用 273/323 | 无测试引用的接口定性 100%，该有测试的补齐 |
| 缺陷修复回归率 | 审计系列 44 条全部有判据（`docs/audit/06` 逐行可查） | 保持 100% |
| 测试映射完整率 | Android 7331 + jsr166 3408 个方法 vs COMO 实测 3295 个 `TEST`（`migration_status.md` 记的 2739 已落后）；136 个测试类对上号 | 对「无对应实现」与「有实现无判据」两类分别出清单 |
| 弱断言 | 3 个零断言文件、2 个 DISABLED、21 个 SKIP | 零断言文件清零或写明「冒烟」；每个 SKIP 有原因标签 |
| 构建矩阵 | gcc × {-Os, -O0} × {rls, dbg, aubsan, tsan} | 增加 {-O2, -O3} 与 clang x64 各一轮 |

---

## 10. 待确认事项（第二阶段开始时先解决）

| 编号 | 事项 | 现状 | 下一步 |
|---|---|---|---|
| A1 | monitor UAF 的第二种假设（本线程自己的 NativeThread 被释放） | 未证明也未排除 | 若再遇同栈，用「世代号 + 本线程登记表」探针区分 |
| A2 | `CMetaMethod::mHotCode` 原子化被回滚，理由不明 | 当前是普通 `Integer`（形式上数据竞争） | 先复现一次 TSan 对照，再决定是否重做 |
| A3 | CFSO 过期机制「零件在、没人调用」 | `SetExpires`/`SetLastModifiedInfo` 无调用点 | 按设计问题处理，不单独改函数 |
| B13 | `[out] T*` 被记成 OUT，4 个 `Format` 方法反射够不着 | 已钉住未修 | 与契约审计一起做（§8.3） |
| B14 | 非 COMO 线程调用上监视器对象会 SEGV | 契约层面拒绝，未改实现 | 只在文档与判据里保持，不动实现 |
| B59 | CHM 概率性 UAF | 账本探针在树里（ASan-only），短窗口 5 轮全绿 | §8.5 第 3 条：120 s × 6 轮统计 |
| B288 | `Array` 句柄不可跨线程读写 | 记档为契约缺口，DISABLED 用例会弄坏堆 | 做「分离进程」形态的检测，不改 `Array` |

---

## 11. 本阶段能回答的七个问题（其余留到第二阶段）

1. **目前还存在哪些真实缺陷？** 已登记未闭环的确定缺陷 6 条（B13、B14、B288、B59，加 A1/A2 两个
   待确认假设）；本次基线回归 0 失败，说明「现有判据能看见的缺陷」已经清空。
2. **哪些模块风险最高？** `util/concurrent`、`io`（流/通道/NIO）、运行时对象生命周期（§7）。
3. **测试体系盲区在哪？** 差分：50 个目录无 java 对照且 57 张表无法重新推导；契约：50 个接口 / 28 个
   coclass 从未被测试引用、契约块 6.5%；工具：无覆盖率数据、无覆盖率引导 fuzz、无 clang/-O2 矩阵、
   aubsan/tsan 树未常备；故障注入只有装载与元数据两条路。
4. **哪些问题来自 Java→C++ 移植？** 六族里的「Java 语义没搬全」（异常类型、null 规矩、哈希、
   字符集合）与「String/Char 的 32 位/UTF-8 差异」；这类只能靠差分表逐条钉。
5. **哪些来自 COMO Runtime 与构件模型？** `[out] T*` 的元数据语义（B13）、外来线程不能进监视器（B14）、
   `Array` 句柄的两条腿（B288）、cdlc 生成物与 `.cdl` 不同步（B241/B270）。这些是模型层，
   不能靠「照 java 改」解决，要按契约层设计。
6. **现有测试体系能否发现典型错误？** 对「回答被丢弃」「该拒绝没拒绝」「边界算错」三族：能，
   且历史上多次证明（改前必红）。对「并发下的两步读」「优化敏感 UB」「分配失败路径」：**不能**，
   这是第二阶段的重点。
7. **下一步最值得投入的质量改进？** 按 §8 的顺序：先补齐差分（成本最低、产出最确定），
   同时把 aubsan 树补到能覆盖 80 个二进制（内存是最高风险且工具就绪），然后才是 fuzz/变异/编译器矩阵。

---

## 12. 第一阶段结论

- 现有体系**远比「有测试」这一层强**：判据纪律（改前必红、变异验证、等价变异归因）、
  真值表、契约扫描、soak、压测都已成体系，且有一份可复现的全套基线（263 / 4151 / 0 failed）。
- 真正的缺口不在「用例数量」，而在**四类验证能力**：不可差分模块的替代判据、内存/并发的常备工具链、
  可复跑的变异与 fuzz、以及编译器/优化级矩阵。
- 因此第二阶段按 §8 的十项推进，每项先做「第一批动作」并单独记录，不铺开、不重写实现。

---

## 13. 第二阶段进展（边做边记）

本节记录第一阶段之后实际做了什么、得到什么，专项细节在各自的报告里。

### 13.1 内存安全专项（优先级 2）—— 已完成一轮闭环

产物：`docs/Libcore_Memory_Safety_Report.md`。

- aubsan 树补齐到 **268 / 268** 个二进制；整套（排除两个 ASan 下超时的探针）跑完
  **261 二进制 / 259 passed / 0 failed / 4155 例**，改前共 **57 条 sanitizer 报告**；
- 六条缺陷全部有改前可复现、改后有判据：B313（FDBigInteger 左移）、B314（日历乘法）、
  **B315（直连缓冲答成功却没内存，高）**、B316（`replace(null)` 删掉区间）、
  **B317（元数据未对齐读，40 条）**、B318（七处回绕算术 + fdlibm + 两处测试）；
- release 全套重跑：**263 二进制 / 261 passed / 0 failed / 2 skipped / 4157 例**
  （比基线 +6：三条内存判据、两条 charset 判据、一条变异测试补出来的判据）；
- aubsan 全套（排除两个 ASan 下超时的探针）：**261 二进制 / 259 passed / 0 failed /
  2 skipped / 4159 例 / sanitizer 报告 0 条**。

### 13.2 Fuzz 放大（优先级 4 的第一批）—— 已做，未发现缺陷

用仓库里现成的固定种子入口做种子扫描（`/home/xilong/hd8t/tmp/seedsweep.sh`）：

| 入口 | 种子数 | 结果 |
|---|---:|---|
| `DATAVIEW_SEED`（testDataView） | 3000 | 0 失败 |
| `REGEX_SEED`（testBugHuntParse） | 500 | 0 失败 |
| `DATE_PATTERN_SEED` | 500 | 0 失败 |
| `DECIMAL_PATTERN_SEED` | 500 | 0 失败 |
| `CHOICE_PATTERN_SEED` | 500 | 0 失败 |
| `URI_SEED` | 500 | 0 失败 |
| `METAFUZZ_SEED`（testBugHuntReflect） | 200 | 0 失败 |

合计约 **3400 次种子运行、0 次崩溃/挂起/断言失败**。这说明这几个入口当前的输入空间
已经被扫得比较干净；下一批要换「新的入口」而不是继续加种子（§8.4 的三条）。

### 13.3 顺带确认的（不是缺陷，记档免得重做）

- 55 组「可选出参被无条件写入」全库扫描：**0 处**（B279 之后这一族是干净的）；
- 85 处空函数体/只答 NOERROR：全部良性（构造器、Close/Flush no-op、BlockGuard 放行、
  CheckAccess、TraceInstructions、PushbackInputStream::Mark、Member::SetAccessible）；
- `Memory::Poke*Array` 无窗口校验，但调用者全部先 `CheckBounds`，且它不是 COMO 接口；
- 「逗号取答」残留 12 处，每处追过失败路径都不可达（记档，不制造无判据改动）。

### 13.4 下一步

按 §8 的顺序继续：API 契约审计（优先级 3）→ 差分补齐（优先级 1，挑 50 个无对照目录里
方法多、用例少的）→ 并发专项（优先级 5，TSan 树补编 + B59 长窗口）→ 变异与编译器矩阵。

### 13.5 API 契约审计（优先级 3，第一批）—— 已完成静态面

产物：`docs/Libcore_API_Contract_Audit.md`。三项扫描的结论都是**零缺陷**：

| 扫描 | 规模 | 结论 |
|---|---|---|
| 可选出参（CDL `= nullptr`）被无条件写入 | 55 组 (方法,参数) × 全库实现 | 0 处（B279 之后这一族是干净的） |
| 有 `return NOERROR` 出口却从不写出参 | 全库方法 | 0 处（30 个候选逐个看过，都是失败路径） |
| 空函数体 / 只答 NOERROR | 85 处 | 全部良性（六类，见内存报告 §4） |

同时给出可测的覆盖下限：接口被测试引用 273/323（85%）、coclass 180/208（87%）；
从未被引用的 50 个接口分三类（OS 结构体 16、ICU/native 内部 9、放行草稿 8），
**没有「应该是用户面却完全没测」的接口**。契约块覆盖 218/3366（6.5%）是文档债。

### 13.6 并发专项（优先级 5，第一批）—— 已跑

产物：`docs/Libcore_Concurrency_Test_Report.md`。

aubsan 树、16 线程、**6 个种子 × 120 秒**：全部 rc=0、`lost from maps` 0、sanitizer 报告 0。
B59（CHM 概率性 UAF）**没有复现**，状态仍是未闭环 —— 报告里写明了「要判死需要 20 种子 × 120 s
的统计窗口」，不把这一轮当修复证据。

### 13.7 变异测试（优先级 7，第一批）—— 驱动入库，抓到两个判据缺口

产物：`docs/Libcore_Mutation_Test_Report.md`、`test/libcore/probes/python/mutate.py`、
`test/libcore/probes/python/mut60_collections.py`。

`Collections.cpp` 上 12 组变异，第一次 **9/12**；三组绿里两组是**判据缺口**：
`Fill(nullptr, …)` 从没被问过、`Fill` 不把列表自己的拒答交出来也没被问过 ——
补一条用例（`testCollections` 107 → 108）后两组转红，**11/12**，剩下的
`binary-search-midpoint-up` 是等价变异（上下取整都收敛到同一下标）。

### 13.8 编译器与优化级矩阵（优先级 8，第一批）—— 抓到一条真 UB

产物：`docs/Libcore_Compiler_Matrix_Report.md`，新增三个构建目标
`como_linux_x64_o2` / `como_linux_x64_o3` / `como_linux_x64_clang`。

先修正了一处配置缺陷 **B319**：发布构建的 `flags.make` 原来是 `-Os -O3 -DNDEBUG`，
gcc 取最后一个，所以「-Os 的发布构建」一直是 -O3（最小例子证明 `-Os -O3` 与 `-O3`
汇编逐字节相同）。改成优化级只写一处，rls 默认 -O3（即原来事实上的级别），
`CMAKE_*_FLAGS_RELEASE` 只留 -DNDEBUG；改后全套结果与改前逐字相同。

矩阵（每套都跑完整套）：

| 构建 | 结果 |
|---|---|
| gcc -O3（rls，修正后） | 263 / 261 passed / 0 failed / 2 skipped / 4157 例 |
| gcc -O2（新） | 263 / 261 / 0 / 2 / 4157 |
| clang 14 -O3（新） | 263 / 261 / 0 / 2 / 4157 |
| gcc -O0 + ASan/UBSan | 261 / 259 / 0 / 2 / 4159，报告 0 条 |

三套的行为完全一致，但 clang 在编译期抓出 **B320**：六处
`Logger::E(tag, "... %s", someString)` 把 `como::String` 交给了可变参数 ——
这在 C++ 里是未定义行为（clang 直接拒绝并会插运行时 abort），而 gcc 只是警告、
运行时把那个地址上的字节当字符串读，**打出来是乱码**：所以这六条错误日志一直是坏的。
改成 `.string()` 后两棵树全套逐字相同。

试过给 Logger 加 `__attribute__((format))`：一次报出 904 条 `-Wformat`（多数是
`%d` 对 `TypeKind`、`%ld` 对 `Long`），量太大，记成下一批的入口，本轮没留下。

### 13.9 故障注入（优先级 6，第一批）—— 三类故障，没有缺陷

产物：`docs/Libcore_Fault_Injection_Report.md`。

用 `/dev/full`（每次写都 ENOSPC）、目录/无权读的文件、`RLIMIT_NOFILE=32` 三种手段，
问五件事：写到会拒绝的设备的答复、缓冲流 flush 的答复、打开目录的答复、打开无权读的
文件、fd 耗尽时打开的答复。**五条全部正确**（都答失败、都不交回「背后没有东西的流」），
五条判据入库（`testFileInputStream` 12→15、`testFileOutputStream` 15→16、
`testBufferedOutputStream` 16→17）。

没做的：分配失败（要 `LD_PRELOAD` 的失败器或子进程装置）、RPC 对端半途死亡、
部分写（tmpfs 限额）、线程创建失败。

### 13.10 差分补齐（优先级 1 的第一批）—— 196 行真值，一行未差

产物：`docs/Libcore_Differential_Test_Report.md`、探针 `probes/io/coder/CoderDiff.java`。

七个字符集 × 28 个刁钻字节序列（过长编码、截断序列、代理半区、BOM、GB18030 四字节…），
问逐步解码的结果种类与写出的字符，共 196 行：**两列都与桌面 JDK 逐行相同，没有缺陷**。

一处「看起来是缺陷、其实不是」：position 有 113 行不同（桌面 JDK 停在坏序列起点，
COMO/Android 停在末尾）。我按桌面 JDK 改过一次，随即被既有的
`AMalformedByteIsBehindThePositionThatIsAnswered`（B292）挡住；去
`Android80/libcore/luni/.../CharsetDecoderICU.java` 核对，Android 确实也停在末尾
（`setPosition(in)` 在 finally 里）。**已回退，并把这条纪律写进报告**：
Android 换过实现的类，真值必须取 Android 源码。

### 13.11 缺陷模式知识库（优先级 9，第一批）—— 按它扫出一族 42 处

产物：`docs/Libcore_Bug_Knowledge_Base.md` —— 把 B1–B322 归纳成六族，每族给
「症状 → 代码形态 → 检索命令 → 判据形态 → 已知例子」。

第一次按它跑：

| 族 | 检索结果 |
|---|---|
| 1 回答被丢弃 | 45 处候选，其中 **42 处局部变量未初始化**（B322），全部初始化 |
| 3 窗口与边界 | `offset + length > ...` 这种会溢出的写法 **0 处**（B280 之后已清干净） |
| 6 生成物与构建 | `flags.make` 里两个 `-O` 并存（B319） |

B322 的性质与 B317 一样：能证明「这条路上被调方确实不写出参」，修掉的是读未初始化的 UB，
但**没有可观察的行为判据**（全套 4163 例与改前逐字相同），如实记在条目里。

### 13.12 反射驱动原型（优先级 10，第一版）

产物：`docs/Libcore_Reflection_Driven_Prototype.md`、`test/bug_hunting/reflectdriven`。

不写任何类名、不写任何参数：从元数据出发遍历 **208 个 coclass、292 个接口**，
用 `IMetaCoclass::CreateObject` 造出 292 个对象，问每个对象都欠的五问
（有对象面、承认被问的 iid、hash 稳定、自己等于自己、ToString 答得出来）。

结果：**五问全过**；240 次拒绝都是「构造器要参数」；0 个对象没有对象面。
一条元数据观察记档：`IClassLoader` 在本组件元数据里只有名字没有 id
（另一个构件声明的接口，IID 本身可用）。

第二版要接的不是「另起一套」，而是 `test/bug_hunting/libcoreargs` 已有的
「按元数据造参数」那一半：调用前后各问一次五问，就能抓「调用把对象弄坏了」。

### 13.13 后续三批（P0 与 P2）

- **P0 第一件**：`libcoreargs` 每次随机调用之后，在同一个子进程里再问三问
  （对象面 / 哈希稳定 / 等于自己），**1917 个方法的全部候选调用 0 条 FAULT**；
  判据本身用「改成无条件失败」验过（立刻刷出 FAULT）；
- **P2 第二批**：ConcurrentHashMap 11 组，8 红 3 等价；
- **P2 第三批**：CharsetDecoder 8 组，5 红 → 补七行「空输入 / 截断序列」真值后 6 红；
- 三批变异合计 31 组：红 25、等价 5、剩 1 个已定位缺口。

### 13.14 故障注入（优先级 6，第一批）—— 分配失败

产物：`docs/Libcore_Fault_Injection_Report.md` §5。`LD_PRELOAD` 的失败器在第 N 次分配返回
NULL，6 个二进制 × 5 个失败点：早失败 → **SIGFPE**（类加载器把 0 当除数，栈在 `comort.so`
的 `LoadComponent` → `CoAcquireClassFactory`），中失败 → **abort**（`std::bad_alloc` 没人接），
晚失败 → 用例红。

两个可量化的结论：

- 树里 **191 处**「`new` 之后判空返回 `E_OUT_OF_MEMORY_ERROR`」是**死代码**（`new` 抛出而不
  返回空），`libcore/src` 里 `E_OUT_OF_MEMORY_ERROR` 出现 **498 次**；
- OOM 下没有任何一条路能干净地答一个错误码 —— 要让 OOM 可测，先定方向
  （`new (std::nothrow)` / 边界 `catch (bad_alloc)` / 接受 abort 并删掉死判）。

### 13.15 差分与故障注入继续（B326–B328）

| 编号 | 一句话 | 判据 | 状态 |
|---|---|---|---|
| **B328** | 运行时 `HashMap` 构造时桶数组分配失败把 `mBucketSize` 置 0，`Get/ContainsKey/Remove/Put` 四处仍算 `hash % mBucketSize` → **除零（SIGFPE）**；实际触发点是 `CBootClassLoader::LoadComponent` 开头那句 `mComponents.Get` | 注入对照：改前 `FAIL_AT=10` 五个二进制全 SIGFPE；改后全过（35/108/59/51/8 例） | 已修 |
| **B327** | `Thread::Start` 把 `NativeCreate` 的答案丢掉，线程创建失败仍答 NOERROR，随后用到它的地方**段错误** | `testThreadCli` 新例：把 `RLIMIT_NPROC` 压到当前线程数，断言答 `E_OUT_OF_MEMORY_ERROR`；改前 SIGSEGV | 已修 |
| **B326** | `IStdString` 的 `substring` 钳位/交换、`replaceAll('')` 逐字插入、`padStart/padEnd('')` 原样返回三处与 CDL 声明的 JS 语义不符 | 29 问与 node 相同（已入用例）；三处不符未写进用例 | **待确认** |

同一批另有两项取证：`IStdString` 与 node 的 29 问全同；OOM 方向定为「接受 abort」
（`-fno-exceptions` 下 `catch` 不可行、1031 个 `new` 只有 271 个判空、`SharedBuffer`/`Array`
已把可恢复的那条路做对），见故障注入报告 §5.6。

### 13.16 数字汇总（截至 B328）

| 项 | 值 |
|---|---|
| release 全套 | 264 二进制 / 262 passed / 0 failed / 2 skipped / **4175 例** |
| aubsan 全套（B327/B328 之后重跑） | 262 二进制 / 260 passed / 0 failed / 2 skipped / **4178 例 / sanitizer 报告 0 条** |
| 第二阶段新发现缺陷 | B313–B328 共 14 条（其中 B326 待确认、B321 试过并回退） |
| 差分批次 | 5 批（Charset 196 行、FileChannel 15 问、Scanner 23 问、SocketChannel 20 问、IStdString 29 问） |
| 变异批次 | 4 批 40 组（红 33、等价 7） |
| LSan 清扫 | 20 个二进制，唯一真泄漏 B323 |
| 故障注入 | 分配失败 6 个二进制 × 5 点；两条系统结论 + B328 |

### 13.17 还没做的（按 §8 的顺序）

差分补齐（优先级 1 的剩余部分：50 个没有 Java 对照的目录）、故障注入（优先级 6：分配失败、
fd 耗尽、磁盘满、RPC 对端死亡）、缺陷模式知识库（优先级 9）、反射驱动原型（优先级 10）。

已做但还可以再往下的：变异测试（现在只有 Collections 12 组，下一批是并发容器与 io 各 20 组）、
编译器矩阵（`-O2/-O3/clang` 已各跑一套，还可以加 `-Os`、ThinLTO、以及 clang 的
`-Wnon-pod-varargs` 之外的 UB 检查）。

---

## 14. 第二阶段缺陷总账（B313–B322）

| 编号 | 模块 | 一句话 | 判据（改前会不会红） | 等级 |
|---|---|---|---|---|
| **B315** | `io/DirectByteBuffer` | `AllocateDirect(INT_MAX)` 答 NOERROR 却交回容量 2 GiB、背后没有内存的缓冲 | testDirectByteBuffer 新例：改前 `NOERROR` + 非空，改后 `E_OUT_OF_MEMORY_ERROR` | **高** |
| B316 | `core/AbstractStringBuilder` | `replace(1,3,null)` 答 NOERROR、把 nullptr 交给 memcpy，并把 `"abcdef"` 变成 `"adef"` | testStringBuilder 新例：改前 `"adef"`，改后 NPE 且文本不动 | 中 |
| B313 | `misc/FDBigInteger` | `pow5 << 23` 有符号左移溢出 | UBSan 报告（改前有、改后无） | 中 |
| B314 | `util/calendar/AbstractCalendar` | `days * 86400000` 在 Long 上溢出（含 `Long.MAX` 的日历） | testGregorianCalendar 新例 + UBSan | 中 |
| B317 | `runtime/metadata` | 被改过的元数据指向未对齐处，按结构体读是 UB | testBugHuntMetaData 40 条报告 → 0 | 中 |
| B318 | 七处回绕算术 + fdlibm + 两处测试 | java 的回绕写成 C++ 有符号运算 | 12 条 UBSan → 0；值级由既有真值表守 | 中 |
| B319 | 构建 | `-Os` 与 `-O3` 同时给，gcc 取后者，声明 `-Os` 的构建一直是 `-O3` | 最小例：两种写法的汇编逐字节相同；改后 flags 只剩一个 `-O` | 中 |
| B320 | 六处日志 | `String` 交给可变参数：gcc 下乱码、clang 下编不过 | clang 全量 6 error → 0；最小复现乱码 | 中 |
| B321 | （未采纳） | 想把「截断输入」的类别改成 unmappable，实测与 java 不同 | 196 行真值：改后 5 行不同 → 已回退 | — |
| **B322** | 27 个文件、42 处 | 局部变量未初始化 + 逗号取回答，被调方拒答时读未初始化内存 | 无行为判据（如实）；有代码级证据（`CreateFileExclusively0` 在写 `*succeeded` 前 return） | 中 |

另有四条**观察**（不是缺陷，已记档）：

| 观察 | 事实 |
|---|---|
| `Char` 的宽度 | COMO 的 `Char` 是 32 位码点：代理对在一位缓冲里就装得下，java 要两位。写代理对用例不能用 java 的 `CharBuffer` 容量当口径 |
| `IClassLoader` 的元数据 | 本组件元数据里只有名字没有 id（另一构件声明的接口），`IID` 本身可用 |
| SDK 编码器的终止语义 | SDK 截断的输入答 `Malformed`、Android 答「到这儿算结束」；本库照 Android，差分表按 Android 生成 |
| TSan 的报告 | 16 个二进制 1620 条，绝大多数是运行时引用计数/线程表/监视器；SQ 那一处的两侧都在同一把锁里，最小复现是零报告 |

**没有修的六个历史条目**仍是 B13、B14、B288、B59、A1、A2（各自原因见 `known-issues`）。
