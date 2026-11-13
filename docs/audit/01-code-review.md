# COMO Libcore 全量代码审计报告

期间：2026-11（本审计系列）。详细缺陷记录见 `docs/ai/known-issues.md`（B241–B255 及此前 B226–B240），
逐批事实见 `docs/libcore/jsr166_tests_migration.md` 编年。

## 走查范围与方法

- 以「丢回答/逗号写法吞 ECode」「参数检查缺失」「与 Android java 实现的语义分歧」三条主线，
  对以下模块做了逐文件走查 + 差分：
  - 集合族：ArrayList、Vector、AbstractList/AbstractCollection/AbstractMap、HashMap/LinkedHashMap/
    Hashtable/ConcurrentHashMap、TreeMap/TreeSet、PriorityQueue、Collections（含全部 utility 与包装类）、
    Objects、Arrays、StringJoiner、Observable、Timer。
  - 文本族：AbstractStringBuilder/StringBuilder、String、Formatter、FieldPosition。
  - regex：Pattern（全读）、Matcher（appendReplacement/appendTail/replaceAll/replaceFirst/Reset/Region/组号族）。
  - io：PrintWriter/PrintStream（print(Object) 族）、FileInputStream/FileOutputStream 构造器、
    RandomAccessFile（全净）、ServerSocketChannel::Accept（全净）、SequenceInputStream（B262）。
- 每个候选缺陷先取 Android/桌面 JDK 真值（javac/java 探针），再定位、再修。

## 结果汇总

- 修复合入：B241（cdlc 生成器）、B242–B244（吞码族）、B245（CHM equals）、B246（valueOf）、
  B247（FieldPosition）、B248（%s）、B251（StringBuilder 垃圾长度写坏内容）、B252（replaceAll null）、
  B253（Reverse 写垃圾）、B254（replaceAll/indexOfSubList 元素级相等）、  B255（Matcher 组号越界 + Reset(null)）、
  B256（已关闭 Scanner 的 Next 族 ISE）、B257（Exchanger「半场会面」）、B259（DelayQueue 的 deadline 裁决序）；
  B262（SequenceInputStream 的「读完第二个不关它」「关闭后应答 -1/0」「空程跳到下一个」三处 + 两处 Close 吞回答）；
  B263（BigInteger / BigDecimal 的 GetHashCode 都不是 java 的那个数：乘数与 limb 次序、31*unscaled+scale）；
  B264（BigInteger::IsProbablePrime 对负数一律答 false，java 问的是绝对值）；
  B265（Math::Round(Double) 用「加半个再取整」，0.49999999999999994 被舍成 1，java 的位移实现答 0）；
  防御性两处（ThreadPoolExecutor::SetCorePoolSize、probe 空与丢回答）。
- 入参专项（2026-11-12）：B278（公共头缺 `#include <mutex>`，干净检出编不过）、B279（CHM 三参
  `Replace` 写穿可选出参 → 必段错误）、B280（`Channels` 两个桥接流与 `CSocketChannel` 的
  scatter/gather 用 `offset + length` 判窗口，溢出后接受越界窗口；同处把 null 数组当空数组）。
  方法上补了四个可复用扫描器（空判、窗口判据、可选出参、同类不一致），其中「可选出参」那一条
  全树只有一处真命中。
- 走查净（未改）：Objects（JDK 全量差分对齐）、StringJoiner、Observable、RandomAccessFile、
  io 打开路径、Collections 全部 utility 与包装类、Arrays 的 Sort/AsList/CopyOf 族、
  String、ConcurrentSkipListMap/Set、CopyOnWriteArrayList/Set、SynchronousQueue 全面、
  LinkedTransferQueue 全面、LinkedBlockingDeque 的 DrainTo、ThreadPoolExecutor 状态机、
  NIO 视图缩放（COMO Char 为 char32_t 的平台差异）。
- 判不修/模型限制（均记档）：B240（静态 Invoke，复核后维持不修）、B249（TieBreakOrder 语义分歧）、
  Objects/FieldPosition::MatchesField/Arrays::BinarySearch0 等「返回值无 ECode 通道」一族
  （B234 已记的模型限制清单 + B247/B252 记档）。
- 走查后确认干净、未改动的：StringJoiner、Observable、RandomAccessFile、io 打开路径、
  Collections 全部 utility 与包装类（35 处 UOE 系统性到位）、Arrays 的 Sort/AsList/CopyOf 家族、
  Timer（除一处模型限制外与 java 对齐）。

## 质量基线

- release 全套：248 二进制 / 246 passed / 0 failed / 8 skipped / **4000 例**零失败（本机未开 `RPC_OVER_ZeroMQ_SUPPORT_Enable`、`external/libzmq` 未构建，`testMonitorDBusCli` 的 5 例未纳入，见 07 第 4 条）。
- aubsan 抽查（各批新触及的二进制）：零报告。
- 生成器：重建后的 cdlc 对 397 个 .cdl × component + 主构件 × 三模式共 403 次调用零崩溃。

## 本轮追加：JSR166 并发容器的「发布顺序」（2026-11-12）

- 主线换成 C++ 手工管理内存带来的一类新问题：**把对象发布到共享位置与给它加引用
  这两步的先后**。java 的槽位里放的是引用，GC 从存进去那一刻就在数；本库的槽位是
  裸指针加手工引用计数，顺序反了就会「槽还指着、对象已被放掉」。
- `ConcurrentHashMap::CasTabAt`/`SetTabAt` 原来都是先 CAS、后 `REFCOUNT_ADD`，
  这就是 B276 的真根因（早期记档以为是 `Array` 句柄被撕，那一半是另一个问题、
  已单独修过）。`IncStrong` 处加 `backtrace` 抓到 `CasTabAt ← PutVal` 的栈。
- 同族的 `ConcurrentLinkedQueue` 四处（`CasItem`/`CasNext`/`CasTail`/`CasHead`）
  一并改；**没有判据**（新加的并发用例在改前代码上 8/8 全绿），如实记录。
- 新用例 `PairsPutInAndTakenOutAtOnceFromTheSameBuckets`：改前 8 副本×40 轮
  8/8 非绿（7 段错误 + 1 断言），改后 8 副本×100 轮全绿。
- 同一形态的追问又撞出一个新问题 B287（并发放取之后计数与实际不一致、节点不可达），
  已记档、未修，复现用例以 `DISABLED_` 开头。

## 本轮追加：B287 —— 一个判断对了、但没有回到原地

`Transfer` 的「拿锁后重读桶头」是对的（java 也这么做），错的是失败之后：
它写 `advance = true`，而 `advance` 在外层的含义是「换下一个桶」。
于是「这个桶还没搬」被读成了「这个桶已经搬完」，`--i` 一减，这个桶永久跳过；
提交时旧表仍留着它，随旧表一起释放。

这一类错误的形状值得记：**一个变量同时表达「推进到下一个」与「这一单元已完成」**。
发现它的路径也不是读代码，而是把「表里的节点数」与「计数」摆在一起看
（`nodes=21 count=22`），再从「旧表提交时还剩几个桶」一路问下去。

## 本轮追加：CThreadPoolExecutor 的单线程可问面

把 Android 80 的 `ThreadPoolExecutor` 换包名搭成真值机，问了两类东西：
「它不许被造成什么样」（六个构造条件）、「它被改成什么样就说什么」
（三个 setter 的拒绝与接受、allowCoreThreadTimeOut 与 keepAlive 的互锁）、
以及「被叫停之后还收不收」（shutdown 之后 execute、prestart 的返回值）。
共 65 条，逐条相同，没有缺陷。

问出来的两条 android 与桌面 jdk 的分岔值得记：`setCorePoolSize` 允许设成大于
`maximumPoolSize`（Android 特意回退了这个拒绝），`prestartCoreThread` 在 core=0
的池上答 false（因为「没有线程可预启动」而不是「被拒绝」）。

**没问的**是那些随调度走的值（poolSize/activeCount/taskCount 在跑过任务之后）。
它们不是不能问，而是问出来的答案没有真值可言——java 的注释里自己就说那几个数
只是给人看的。

## 本轮追加：CExecutors 与「工厂 vs 手造」

三个工厂造出来的池，四个关键数（core / max / keepAlive / 队列余量）与手造的
对应参数逐项相同，53 条问答与 java 一致，没有缺陷。

一条结构差别值得留在台账里：java 的 `newSingleThreadExecutor` 交回的是包装器，
问不到池参数；本树交回池本身。这不是谁对谁错，是「交回什么」不同 ——
所以它不进真值表，另写一例记下本树多给的这一面。

变异里有一组是**等价变异**（拿掉工厂自己那层 `n<=0` 检查仍不红），因为构造器
还查一次。「底下还有一层」这个形状已经第三次出现（COWAS 的构造器、BlockingQueue
的 Offer、这一处），判断「用例不够」之前先看它。
