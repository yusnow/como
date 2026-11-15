# COMO Libcore 内存安全专项报告（第二阶段 · 优先级 2）

State: **Current**（aubsan 全量在跑；本轮已定的四条见 §3，§4 未覆盖项见 §5）

- 对象：`/home/xilong/como/como`，基线 HEAD `64ecbd26` + 本轮修复（工作区，未提交）
- 工具：ASan + UBSan（`como_linux_x64_aubsan`：`-O0 -g -fsanitize=address,undefined`）
- 与 `docs/audit/04-memory-lifecycle.md` 的关系：那一轮（2026-11-08）的 aubsan 全套是 245 二进制零报告；
  本轮从那之后落地的 B300–B312 与更大覆盖面重新跑了一遍，**并且把「UBSan 报告为 0」写成了验收条件**

---

## 1. 方法

1. 在 aubsan 树按「HEAD 最近改动的模块」先补编 16 个二进制（`System`/`Permissions`/`text/*`/`Calendar`/
   `Formatter`/`IdentityHashMap`/`JapaneseImperialCalendar`/`Timer`/`Memory`），单跑看报告；
2. 再补齐全树 268 个目标，用 `runAllTests.sh -t como_linux_x64_aubsan -s` 整套跑，
   逐二进制收集 `runtime error` / `AddressSanitizer` 行；
3. 每条报告回到源码，判断是「实现缺陷」「测试自己的探针」还是「契约缺口」，再决定修不修；
4. 修的每条都要有：改前可复现（同一二进制、同一用例）、改后 0 条、release 结果不变。

复现命令（单条）：

```bash
cd /home/xilong/como/como
source build/envsetup.sh && como_linux_x64_aubsan
cd "$OUT_PATH"
export LD_LIBRARY_PATH="$BIN_PATH:$OUT_PATH:$OUT_PATH/system"
export ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0
./test/<dir>/<binary> --gtest_filter='<Suite>.<Case>'
```

> `detect_odr_violation=0` 是必需的：libcore.so 与 comort.so 各有一份 `soMetadataHandle`，
> 不改它的话每个 aubsan 进程一启动就 abort（既存，与本专项无关）。
> `detect_leaks=0`：元数据常驻的泄漏是既存项，见 §5。

## 2. 先跑的 16 个二进制（最近改动模块）

| 二进制 | 用例 | 报告 |
|---|---:|---:|
| testSystem | 8 | 0 |
| testPermissions / testPermission | 4 / 15 | 0 |
| testDateFormatSymbols | 8 | 0 |
| testDecimalFormat | 20 | 0 |
| testDecimalFormatSymbols | 8 | 0 |
| testNumberFormat | 6 | 0 |
| testSimpleDateFormat | 30 | 0 |
| testCalendar | 38 | 0 |
| testGregorianCalendar | 21 | **1（B314）** |
| testCurrency | 6 | 0 |
| testFormatter | 24 | **1（B313）** |
| testIdentityHashMap | 6 | 0 |
| testJapaneseImperialCalendar | 8 | 0 |
| testTimer | 14 | 0 |
| testBugHuntMemory | 6 | 0 |

## 3. 本轮定的四条

| 编号 | 位置 | 一句话 | 等级 | 状态 |
|---|---|---|---|---|
| B313 | `como/misc/FDBigInteger.cpp:213` | java 的 32 位左移回绕被写成 C++ 有符号左移（UBSan 报 overflow） | 中 | 已修 |
| B314 | `como/util/calendar/AbstractCalendar.cpp:195` | `days * 86400000` 在 Long 上溢出（Java 回绕 / C++ UB） | 中 | 已修（同形一处一并改） |
| B315 | `como/io/DirectByteBuffer.cpp:40` | 直连缓冲的 `capacity + 7` 在 int 上回绕：**答成功却交回一个背后没有内存的 2 GiB 缓冲** | **高** | 已修 |
| B316 | `como/core/AbstractStringBuilder.cpp:657` | `replace(start, end, null)` 被当成「换成空文本」：答 NOERROR 且删掉区间（java 答 NPE、文本不动） | 中 | 已修 |
| B317 | `como/runtime/metadata/MetadataSerializer.cpp` `DeserializeAdjust` | 被改过的元数据可以指向不对齐的地方，按结构体读就是 UB（40 条报告） | 中（架构相关） | 已修（一处收敛校验） |
| B318 | `ZoneInfo`/`Calendar`/`FieldPosition`/`FloatingDecimal`/`FDBigInteger`/`ThreadLocalRandom`/`fdlibm` + 两处测试 | java 的回绕算术散落各处：12 条 signed overflow / left shift 报告 | 中 | 已修 |

### B315（高，本轮最重）

```text
现象（release 可见）：
    ByteBufferFactory::AllocateDirect(Integer.MAX_VALUE) 答 NOERROR、
    交回非空、容量 2 GiB 的直连缓冲；同一条日志里写着
    "ERROR Array: Invalid array size -2147483642" —— INT_MAX + 7 回绕成负数，
    数组没分配。mBuffer 空、mAllocatedAddress 是 0，缓冲背后一个字节也没有。
改前实测（testDirectByteBuffer 新用例两条断言）：
    Expected: E_OUT_OF_MEMORY_ERROR  Actual: 0
    Value of: buffer == nullptr    Actual: false
修法：
    MemoryRef 用 64 位算 capacity + 7，超出 Integer 上限就不分配；
    AllocateDirect 见 mBuffer.IsNull() 直接答 E_OUT_OF_MEMORY_ERROR。
判据：
    testDirectByteBuffer 9 → 10（ACapacityTooLargeToHoldIsOutOfMemory），
    同一条用例里有正面对照（AllocateDirect(4) 仍成功、容量 4）。
```

### B316（中）

```text
现象：sb = "abcdef"; sb->Replace(1, 3, String()) → NOERROR，文本变 "adef"
      java：NPE，文本仍是 "abcdef"（本机 JDK 17 实测）
      aubsan 同时报 AbstractStringBuilder.cpp:713: null pointer passed as argument 2
修法：区间检查之后加 str.IsNull() → E_NULL_POINTER_EXCEPTION
      （java 也是先查区间再 str.length()；空文本 String("") 仍然照旧）
判据：testStringBuilder 34 → 35（NothingIsNotATextToReplaceWith），改前两条红。
```

### B313 / B314（UB 一族）

细节见 `docs/ai/known-issues.md` 的 B313/B314。要点：

- 两条都是「java 的有符号运算定义为回绕、C++ 的是 UB」这一族；
- release 树（`-Os`）本机上答案不变，**只有 aubsan 能看见**，所以判据是
  「同一用例报告 1 → 0」+ 值级真值表不变；
- B314 另加了一条值级判据 `WhatTheCalendarAnswersAtTheEdgeOfALong`（10 行 JDK 真值，
  含 Long.MAX/MIN 与跨过乘法边界的两行），既钉住回绕语义，也守住以后别改成饱和运算。

## 4. 扫描过、**没有**发现缺陷的（免得后来人重做）

| 扫描 | 规模 | 结论 |
|---|---|---|
| 「可选出参（`= nullptr`）被无条件写入」 | CDL 55 组 (方法, 参数) × 全库实现 | **0 处**（B279 修完这一族是干净的；`ConcurrentHashMap::Replace(k,old,new)` 的空判在案） |
| 「空函数体 / 只有 return NOERROR」 | 85 处 | 全部良性：构造器、`Close`/`Flush` 的 no-op、`BlockGuard`/`CloseGuard` 的放行、`CheckAccess`（无安全管理器）、`TraceInstructions`（java 已废弃）、`PushbackInputStream::Mark`、`Member::SetAccessible`（CDL 本就无访问限制，且 `IsAccessible` 恒真、注释写明） |
| `Memory::Poke*Array` 的窗口校验 | 7 个入口 | **没有校验**，但全库调用者（`DirectByteBuffer::Put` 各重载）都先 `CheckBounds`；`Memory` 不暴露为 COMO 接口，属内部 API。记档不改（与 B289 的 Peek 一侧已做对齐不同，那边有 `dst.Copy` 的检查） |
| 「逗号 walk / 逗号取答」残留 | 全库 402 处候选，逐条看 | 12 处是真正的「丢掉回答再读那个变量」（`Runtime.cpp` ×2、`System.cpp` ×2、`BlockGuardOs.cpp` ×2、`IoUtils.cpp`、`BasicLruCache.cpp`、`TimeZoneDataFiles.cpp`、`ThreadGroup.cpp`、`UnicodeLocaleExtension.cpp` ×2）。**每处都追过失败路径：被问的那个调用在今天的实现里都不会拒绝**（`GetSize`/`GetLength`/`IsEmpty`/`IsAlive`/`Contains` 都不会失败），所以是「B194/B195 那批的同族残留」，没有可达的错误；记档，不制造无判据的改动 |

## 5. 本轮没覆盖、留给下一轮的

1. **LSan / 泄漏**：整套一直以 `detect_leaks=0` 跑，元数据常驻的泄漏是既存项；
   要拿到「新增泄漏」的判据，需要一份基线抑制表 + 每二进制对比，成本较高。
2. **MSan（未初始化读）**：本机没有 MSan 树；UBSan 的 nonnull 报告覆盖了一部分「把 nullptr 交出去」的形状。
3. **分配失败注入**：见 `Libcore_Api_Contract_Audit`（计划中的故障注入一节），
   B315 恰好说明「分配失败时对象状态」这条路值得系统化。
4. **`testBugHuntLibcoreArgs` 在 aubsan 下跑满 900 s 超时**（release 9 s）：
   它是全库反射随机调用的探针，灵敏度高但成本也高，本轮用它单独跑（并拿到 B315/B316），
   全量回归里先排除（`-x libcoreargs`）。

## 6. 指标（实测）

| 指标 | 值 |
|---|---|
| aubsan 树编出的二进制 | 268 / 268 |
| 改前 aubsan 全套（排除 libcoreargs/soak） | 261 二进制 / 259 passed / 0 failed / 2 skipped / 4155 例；**8 个二进制共 57 条 sanitizer 报告** |
| 改后 aubsan 全套 | 见 §7（同一条命令复跑） |
| 修掉的 UB | B313（3 行）、B314（2 处）、B317（1 处收敛校验）、B318（7 个实现文件 + fdlibm + 2 个测试） |
| 修掉的「答成功却没有物」 | 1 处（B315，高） |
| 修掉的语义偏离 | 1 处（B316） |
| release 回归 | 全套 263 二进制 / 261 passed / 0 failed / 2 skipped / **4157 例**（+6 条新判据，其中 3 条在本专项） |
| release 单跑 | testStringBuilder 35/35、testStringBuffer 16/16、testDirectByteBuffer 18/18、testTypedBuffers 25/25、testCalendar 38/38、testGregorianCalendar 22/22、testFormatter 24/24、testJapaneseImperialCalendar 8/8、testFieldPosition 14/14、testMath 31/31、testTimeUnit 12/12、testExchanger 11/11、testFloatingDecimal 5/5、testThreadLocalRandom 4/4、testClass 45/45、testBugHuntMetaData 10/10 |

## 7. aubsan 全量结果

（本节由整套跑完后回填：二进制数 / passed / failed / 报告条数与归属。）

改前（HEAD + 本轮前四个修复）一次全量：261 二进制 / 259 passed / 0 failed / 4155 例，
报告分布如下（同一处多行的按二进制计）：

| 二进制 | 报告 | 归属 |
|---|---:|---|
| testBugHuntMetaData | 40 | B317（元数据未对齐） |
| testClass | 7 | B318（ZoneInfo 6 + Calendar 1） |
| testFloatingDecimal | 4 | B318（FloatingDecimal 3 + FDBigInteger 1） |
| testFieldPosition | 2 | B318 |
| testTimeUnit | 2 | 测试自己的算术（B318 的测试侧） |
| testThreadLocalRandom | 1 | B318 |
| testExchanger | 1 | 测试自己的算术（B318 的测试侧） |
| testMath | 1 | B318（`external/fdlibm/s_rint.c`） |

改后（本轮全部修复装上）同一条命令复跑：

```text
 Test binaries : 261
   Passed      : 259
   Failed      : 0
   Skipped     : 2
 Total cases   : 4159 (failed 0)
```

**261 个日志里 sanitizer 报告 0 条**（`grep -h "runtime error\|AddressSanitizer" *.log` 空）。
例数从 4155 到 4157 是 testStringBuilder/testDirectByteBuffer/testGregorianCalendar 三条新判据
里落在这一组的那部分（另有一条在 dataset 之外）。

未纳入这套的两项（见 §5）：`testBugHuntLibcoreArgs`（ASan 下跑满 900 s）与 `bug_hunting/soak`
（自带时长）。前者本轮单独跑过，正是它把 B315/B316 交出来的。

## 6. LSan 清扫（17 个二进制，B323）

套件一直用 `detect_leaks=0` 跑（元数据常驻的泄漏是既有的），所以**从没有人把 LSan 打开
逐个数过**。本轮打开跑了一批：

| 二进制 | 直接泄漏 | 其中「新」的 |
|---|---:|---:|
| testRegex | 65 → 7 | 58 → 0（B323） |
| testFile | 6 | 0 |
| testCollections / testHashMap / testTreeMap | 6 / 6 / 6 | 0 |
| testStringBuilder | 9 | 0 |
| testArrayList / testLinkedList / testRandomAccessFile / testDataStream / testURI | 7 / 6 / 6 / 6 / 6 | 0 |
| testStreams / testString / testFormatter | 0 | 0 |

### 6.1 唯一的真泄漏：B323

`Matcher` 没有析构：`OpenImpl` 里 `new` 出来的 `MatcherState`（ICU 的
`RegexMatcher` + 读它用的 `UText`）在 matcher 被放掉时没有人删。`UsePattern` 换模式时
会删旧的，所以「换模式」这条路看不出来，只有「放掉 matcher」这条路漏。

**影响面**：`Pattern::Split` 每次调用都建一个 matcher —— 也就是 `String.split` 一次漏
一份。修法是给 `Matcher` 加析构（删 `mNative`），判据是计数器回到基线
（`Matcher::StatesAlive()`，200 个 matcher + 100 次 Split，每轮断言）。改前对照：把析构
掏空，判据第 0 轮就红。

### 6.2 剩下的一直是那几份（不是缺陷）

| 分配点 | 是什么 | 为什么留着 |
|---|---|---|
| `TPZA_Executor::Worker` 的 `std::vector` | ZeroMQ 线程池的 worker 表 | 设计上进程内不销毁（`StopAll` 只停线程） |
| `SharedBuffer::Alloc`（`AllocFromUTF8`） | 元数据里的名字与签名 | 元数据常驻，进程活多久它在多久 |
| `como::Array<IMetaConstant>` | 元数据里的常量表 | 同上 |

这四份在每个二进制里都有，数量固定、不随调用次数增长 —— 与 B323 的区别正在这里：
B323 是**一个 matcher 一条**，随调用增长。


### 6.4 LSan 顺带查出的「测试自己没删」

`testChoiceFormat` 的 `WhatEveryPatternIsReadAsAndWrittenBackAs` 对每个行都调用
`GetLimits(&limits)` / `GetFormats(&texts)`（两者在 CDL 里都是 `[out, callee]`，
调用方拥有），却没有 `delete` —— 26 行的表各漏一个数组（LSan 报 624 字节 / 26 个对象）。
这是**测试自己的泄漏**，不是 libcore 的缺陷；已按同一文件里其它用例的写法补上
`delete`，改后该二进制的直接泄漏从 9 条降到 7 条（剩下都是 §6.2 那四份常驻的）。

顺带把「声明了 `Array<T>* p` 交给 `&p` 却没有 `delete`」的 11 处全查了一遍：
其余 10 处都是**失败路径**（`GetLimits` 之类在拒答时不写出参，调用方本来就拿不到东西）
或指向栈上数组的指针，不是泄漏。

### 6.3 一个操作上的坑（记下来）

改完 `libcore` 的源码后，aubsan 树里的测试是通过 `LIB_PATH=$BIN_PATH` 找 `libcore.so` 的，
而 `make libcore` 只更新 `out/target/...`，**`bin/target/...` 那份要手工 `cp`**。
本轮第一次量 B323 时就是因为没 `cp`，量到的还是旧库（58 条），差点把「已修」当成没修。
判据：`md5sum out/.../libcore.so bin/.../libcore.so` 必须相同。
