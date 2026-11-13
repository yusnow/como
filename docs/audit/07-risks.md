# 尚存风险及后续改进建议

## 尚存风险

1. **无通道静态工具的语义分歧**（模型限制，已记档）：Objects::Equals/GetHashCode/
   ToString、Arrays::BinarySearch0(Object[])（对 null 元素答 SEGV 而非 NPE）、
   FieldPosition::MatchesField、Arrays::GetHashCode(Object[])、TimerTask::Run。
   风险：调用方依赖 java 语义（异常传播）时不可见地得到「否定/垃圾」答案。
   建议：若将来做 CDL 层面重构，为这些静态面补 ECode+out 签名或 provokes 设计讨论。
2. **Timer 无失败通道**：任务「失败」静默继续。建议：文档写明；或给 TimerTask 增加可覆盖的
   OnFailure 钩子（不改 Run 签名）。
3. **未差分的模块**：Scanner、NativeDecimalFormat/ICU 深处、BigInteger/BigDecimal
   （native）、NIO Buffer 家族的极限形状。风险：未知；建议按本审计的三主线方法继续。
4. **B59 UAF（历史遗留）**：概率性崩溃未闭环，与本审计模块无交集，仍在 known-issues。
5. **Timer 覆盖刚起步**：9 例钉合同；节奏精度、多任务竞争、Cancel 与运行竞态可再深化。

6. **B287（已修，2026-11-12）**：ConcurrentHashMap 在并发 Put+Remove 之后
   `GetSize()` 比实际能问到的多 1~3 —— 根因是 `Transfer` 里拿锁后重读桶头失败时
   写了 `advance = true`，外层 `--i` 把**还没搬**的桶跨过去，提交时旧表仍留着它、
   随旧表释放，整个桶的键值对消失。已改成 `continue;`（i 不动、下一轮重读）。
   判据：改前 4 副本×60 轮 12~18 轮失败，改后 0 轮。
   教训：并发容器的「推进」标志与「这个单元做完了没有」是两件事，别用一个变量表达。

## 改进建议（工程级）

1. **基线（2026-11-10 终态）**：release 全套 248 二进制 / 247 passed /
   0 failed / 8 skipped / 4022 例零失败（审计系列累计 +43 判据：
   3948→3988；testTimer/testScanner/testPermissions 三个新目录、
   testSequenceInputStream 的 5→8、两处哈希的 69→70 与 52→53、素性的 70→71、Math 的 24→29、29→30、缩放 30→31、Scanner 5→6）。
   遗留清单全部闭账（B59 的 ASan 证据、五类注入路径清零），开放项
   仅剩两处 CDL 设计级扩展（B240 的 IsStatic、InetSocketAddress 的
   hostname 构造变体）。
1. **判据纪律已成文**：判据先行、改前对照实测红、变异/差分证明检出能力、
   「自己人不一致」与「分支阈值可达性」先算后写——建议作为新模块走查的标准流程
   （模板见 docs/libcore/jsr166_tests_migration.md 编年各批）。
2. **套件环境**：启动套件的 shell 不得携带其它树的 env 残留（LD_PRELOAD/ASAN_OPTIONS/
   LIB_PATH/LD_LIBRARY_PATH），日志头 `Build dir` 行是第一判据；dbus 独有名消失属
   环境性失败，清残留单跑复核。
3. **生成器**：cdlc 改动的 A/B 方法（新旧二进制各生成一份、嵌入路径归一化后逐文件
   diff）已验证可将波及面证明收窄到单文件级，建议保留为 cdlc 批次的标准对照。
4. **回归基线**：当前 248/247/0/8 skipped/3991（B267 后实测）；**注意环境差异**：配置期未设 `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable`、或 `external/libzmq` 未构建时，`testMonitorDBusCli` 的 5 例不纳入，实测为 **4000**（246 passed / 0 failed）；**注意 B276**：`testConcurrentHashMap` 偶发崩溃（并行 repeat 下 4/8），崩的那一轮会少算 51 例（实测出现过 3949），所以例数先看 `Failed` 再看总数——两个数都是对的，比基线前先看这一行；此后每批的 +N 应可逐条对应到新增判据。
