# 缺陷清单及修复记录（本审计系列）

每行的完整根因/对照/判据见 `docs/ai/known-issues.md` 对应行。回归基线：
release 全套 248 二进制 / 247 passed / 0 failed / 8 skipped / 4028 例零失败（未纳入 RPC 的 5 例，见 07 第 4 条）。

| 缺陷 | 位置 | 一句话 | 等级 | 状态 |
|---|---|---|---|---|
| B241 | cdlc CodeGenerator | deleted 构造器的类对象答成功却不造物 | 中 | 已修（生成器源头） |
| B242 | ArrayList::AddAll ×2、Vector(Collection) | ToArray 回答被丢：拒答集合→空向量答成功 | 中 | 已修 |
| B243 | AbstractList::IndexOf/LastIndexOf | 丢回答 + LastIndexOf 从头走（窗口恒 -1） | 中 | 已修 |
| B244 | AbstractMap::Equals、Hashtable::Equals | 参数 map 的 GetSize/Get/ContainsKey 回答被丢 | 中 | 已修 |
| B245 | ConcurrentHashMap::Equals | 同族：m->Get/GetEntrySet 回答被丢 | 中 | 已修 |
| B246 | CString::ValueOf(Object) | 吞对象 ToString 拒答 | 低 | 已修 |
| B247 | FieldPosition::Equals/ToString | 吞 attribute 拒答（MatchesField 无通道不改） | 低 | 已修 |
| B248 | Formatter::PrintString | %s 吞参数 ToString 拒答（%b 查后不改） | 中 | 已修 |
| B251 | AbstractStringBuilder ×4 | 垃圾长度把 builder 内容写坏 | 中 | 已修 |
| B252 | Matcher::ReplaceAll/ReplaceFirst | null 替换被当空串、匹配被删 | 中 | 已修 |
| B253 | Collections::Reverse | 走查拒答后 Set(垃圾) 写坏表 | 低 | 已修 |
| B254 | Collections::ReplaceAll/StandsAt | 元素级相等吞拒答 | 低 | 已修 |
| B255 | Matcher::Start/End(group)、Reset(null) | 组号越界读 + 异常族错 | 中 | 已修 |
| B249 | TreeNode/TreeBin::TieBreakOrder | 与 java 定序语义分歧 | — | 判不修（定案） |
| B240 | CMetaMethod::Invoke 静态方法 | 崩溃不可复现、降级为模型差异 | — | 判不修（复核） |

| B260 | `TimeUnit.cpp` 的 `Sleep` | 毫秒以下余数经饱和转换算出垃圾（Thread::Sleep 答 IAE 或静默多睡） | 低 | 已修（java excessNanos 逐单位） |
| B261 | `CPropertyPermission.h` 构造丢参 + `Permissions`/`PermissionCollection`/`BasicPermission::Implies` 占位实现 | security 的 Permission 族：构造无名、implies 恒 true、IsReadOnly 恒 true、不存储 | 中 | 已修（四层全修 + testPermissions 新目录 + 11 行 JDK 差分表） |
| B262 | `SequenceInputStream.cpp` 的 `Read`×2、`Available`、`Close`、`OnToTheNext` | 接起来的流：读完第二个不关它（句柄泄漏）、关闭后 read/available 答 IOE 而 java 答 -1/0、组成流答空程时不跳到下一个；两处 Close 回答被丢 | 中 | 已修（三处对齐 + testSequenceInputStream 5→8 例；改前 4 红） |
| B263 | `BigInteger.cpp` / `BigDecimal.cpp` 的 `GetHashCode` | 两个哈希都不是 java 的那个数：BigInteger 乘数 33 且低 limb 先折（java 31、高 limb 先折）；BigDecimal 用 Harmony 的 33/17 | 低 | 已修（对齐 31 公式 + 两处判据共 32 行真值；改前两条各红） |
| B264 | `BigInteger.cpp` 的 `IsProbablePrime` | 负数问错对象：java 问绝对值（-97 答 true），本库所有负数一律 false | 低-中 | 已修（先 Abs 再问；22 值 × 4 档 certainty 判据；改前 −2/−97 六行红） |
| B265 | `como/core/Math.h` 的 `Math::Round(Double)` | 加半个再取整：0.49999999999999994 加 0.5 舍成 1.0，答 1（java 移位实现答 0） | 低 | 已修（照 java 的位移算法；testMath 24→29；改前该行红） |
| B266 | `como/core/Math.h` 的 `ToRadians`/`ToDegrees` | 用 StrictMath 的「除再乘」写法，Math 是「乘比率」：600 个答案里 132 个差 1 ulp | 低 | 已修（先算比率再乘；testMath 29→30；改前 7 行红） |
| B267 | `Scanner.cpp` 的 `HasNextDouble`/`NextDouble` | 少了 java 的形状闸门：`1d`、`0x1p3` 该拒却收下 | 低-中 | 已修（加形状闸门，不动 ParseDouble；testScanner 5→6；改前 2 行红） |
| B268 | `StringToReal::ParseName` 的 `IFloat::NaN` | 从文本得到的 NaN 位是 0xfff8…（`0.0f/0.0f` 的产物），java 是 0x7ff8… | 低 | 已修（改用 `IntegerBitsToFloat(0x7fc00000)`；testScanner 的 NaN 行收紧成比位） |
| B277 | `core/NativeRuntime` 的 `StartThreadBirth`/`EndThreadBirth` | `mThreadsBeingBorn` 无锁自增/自减（TSan 首条报告）；加锁方案会让运行时启动即死 | 中 | 已修（改 `std::atomic<size_t>`；TSan 复跑该报告消失；CHM 51/51） |
| B276 | `util/concurrent/ConcurrentHashMap.cpp` 的 `CasTabAt`/`SetTabAt`，同族 `ConcurrentLinkedQueue.cpp` 的 `CasItem`/`CasNext`/`CasTail`/`CasHead` | 节点被放进槽之后才加引用：槽一指向它，别的线程就能把它换走、交给 limbo 并回收，最后那句 `REFCOUNT_ADD` 落在已经归零的对象上（`IncStrong() called on ... after last strong ref`，栈 `CasTabAt` ← `PutVal`） | **高** | 已修（先加引用再 CAS，失败还回去；改前 8 副本×60 轮 2/8、3/8 崩，改后 8 副本×150 轮零崩；新用例改前 8/8 非绿、改后全绿；CLQ 同族按同一道理改，**无判据**，改前也绿） |
| B287 | `util/concurrent/ConcurrentHashMap.cpp` 的 `Transfer`（桶重读检查） | 拿锁后重读发现桶头已换，写 `advance = true` 让外层 `--i` 把**还没搬**的桶跨过去了：提交时旧表仍留着它，随旧表一起释放，整个桶的键值对消失（探针 `B287LEFTOVER bins=1`，GetSize 里数节点 `nodes=21 count=22`） | **高** | 已修（`continue;`，i 不动、下一轮重读该桶；改前 4 副本×60 轮 12~18 轮失败，改后 0 轮；新用例 53→54 例） |
| B288 | `como/runtime/type/comoarray.h`（Array 句柄，契约缺口） | 一个 Array 句柄被两线程同时读写（一边换、一边拷）时，读者会拿到「甲的指针 + 乙的长度」，或在旧缓冲放掉之后才取引用 —— 实测 `malloc(): unaligned tcache chunk detected`（release 树，5 线程，不到一秒） | **中**（不是某类的 bug，是契约缺口；CHM 用 mTableSeq 就地绕开） | **记档，未改实现**：契约写进 `comoarray.h` 类注释；用例 `DISABLED_WhatIsReadWhileItIsGivenAnotherIsWhole` 留作记录 |
| B289 | `libcore/src/libcore/io/Memory.cpp` 的 Peek*Array（swap=false） | 把任意地址当 `const T*` 逐元素读（Array::Copy），而 ByteBuffer 的 index 不要求对齐 —— UBSan 报 `reference binding to misaligned address ... requires 8 byte alignment`（double/long/int/short 四组） | **中**（x86 不炸，严格对齐目标会炸；今天没有公开入口） | 已修（新增 TakeFromAnAddress<T> 按字节 memcpy，6 处；判据：新目录 test/bug_hunting/memory 6 例，改前 UBSan 4 组、改后 0 组） |
| B286 | `util/Collections.cpp::CreateSetFromMap` | 不空映射被收下当集合底子（java 抛 IllegalArgumentException）：已有键成了拿不出来的成员 | 中 | 已修（问 IsEmpty 后拒绝、答 null）；testCollections 105→107；改前该行红 |
| B285 | `util/regex/Pattern`（ICU 引擎） | 对零宽断言加量词的模式（`^*?a3b`）让 `find()` 永不返回；java 155µs 给答案；**未修**（改模式等于偏离 java） | 中 | 记档；testBugHuntParse 的正则巡查跳过这一族（否则套件被挂住） |
| B284 | `runtime/metadata/MetadataSerializer` | 元数据里数组的元素类型绕回自己 → 不终止递归 → 栈溢出 SEGV（只查了号在范围内，没查链会不会成环） | **高** | 已修（加 TypeChainEnds，与 BaseInterfaceChainEnds 同形）；新用例改前 SEGV、改后 1/1；900 个模糊种子全过 |
| B283 | `io/` 的 20 个 .cpp（56 个缓冲区 Get/Put） | B282 的同族：`Get(nullArray)` / `Put(nullArray)` 答 NOERROR 且一个元素不动（java 答 NPE） | 中 | 已修（56 处，位置在 CheckBounds 之前）；testNullArray 3→4，改前 8 条断言全红、改后 4/4 |
| B282 | `io/` 的 29 个 .cpp（39 个读写入口） | 「没有数组」被当成「空数组」：`Read(nullArray, 0, 0, n)` / `Write(nullArray, 0, 0)` 答 NOERROR 0（java 答 NPE） | 中 | 已修（39 处按 java 的位置拒绝：先 EnsureOpen 再问长度）；新建 testNullArray 3 例，改前 20 条断言全红、改后 3/3 |
| B280 | `io/ch/Channels.cpp`（两个桥接流）、`io/ch/CSocketChannel.cpp`（scatter/gather）×2 | 窗口判据 `offset + length > arr.GetLength()` 会溢出 → 越界窗口被接受（答 NOERROR、静默丢字节、按荒唐长度分配）；null 数组被当成空数组接受 | 中 | 已修（改按剩余量判 + null 数组答 NPE；`testChannels` 4→5、`testSocketChannel` 补 6 条、`testPiped` 16/16；改前 12 条断言红） |
| B279 | `util/concurrent/ConcurrentHashMap.cpp` 的 `Replace(key,old,new,[out] Boolean* result)` | cdl 里 `result` 可省（`= nullptr`），实现却无条件 `*result = …` → 三参调用必段错误 | **高** | 已修（加空判；`testConcurrentHashMap` 51→52；改前 exit=139 无汇总行）。**扩散搜索**：34 个可选出参在全树只有这一处没问空 |
| B278 | `inc/como/util/concurrent/ConcurrentHashMap.h`（**构建**） | 供 `std::mutex mCellsLock` 却没 `#include <mutex>`：凡先包含此头的 TU 编不过（`DateFormatSymbols.cpp` 实测），干净检出整树停在 libcore | **高** | 已修（加 include；全树 0 error；扫全库确认无第二处） |
| B275 | `net/CInetAddress.cpp` 的 `GetHashCode` | 十六字节地址只留最后一组四字节：java 是四组累加（`1:0:0:0:2:…:4:0:0:0` → 167772160，本库 67108864） | 低-中 | 已修（照 java 的移位累加；testInetAddress 9→10；改前两条 IPv6 行红） |
| B274 | `text/DecimalFormat.cpp::Parse` + ICU `NativeDecimalFormat::Parse` | 四处与 java 不同：`1,2,3` 该读成 123 却拒、空串该 err 0 却 -1、`-` 该 err 0 却 1、`1e3` 该读到 1 却读成 1000 | 中 | **部分已修**（空串的 err 已按 java 设成 index；`①③④` 是 ICU 底座差异，记档未修；testDecimalFormat 16→19） |
| B273 | `text/NumberFormat.cpp` 的 `Format(Object,…)` | 非整数的数字被静默写成空（`Double`/`Float`/`BigDecimal` 直接 NOERROR 不写）；非数字也不拒绝 | 中 | 已修（`INumber` 取 double 走 `Format(Double,…)`，否则 IAE；testMessageFormat 35→36；改前 4 行 choice 红） |
| B272 | `text/ChoiceFormat.cpp` 的 `ApplyPattern` | 限额不是数字时答 `IllegalArgumentException`，java 抛 `NumberFormatException`（两种拒绝被混成一种） | 低 | 已修（改判 `E_NUMBER_FORMAT_EXCEPTION`；testChoiceFormat 19→20；改前 3 个用例红） |
| B271 | `Scanner.cpp` 的 `NextLine` | 输入读尽时答「空行 + 成功」，java 抛 `NoSuchElementException`（空行 ≠ 没有行） | 低-中 | 已修（加 `something` 标记；testScanner 6→7；改前该用例红，连带改正 testCollections 里写错的期望） |
| B269 | 测试桩 `Taker` + `TakeOut` 的出参约定 | 三个线程共用同一个 `AutoPtr&` 出参，`TakeOut` 又在拿锁前清空它 → 并发 Release 打穿引用计数（崩溃/堆腐坏） | **高** | 已修（测试侧改用局部句柄 + 互斥写回；改前 4/4 副本段错误，改后 400 轮零崩溃） |
| B270 | `external/libcrc` 的 CMakeLists | 两张 CRC 查找表是生成物且无生成规则：干净检出编不过，整棵树停在 libcrc | 中 | 已修（加生成器与自定义目标；删表重建验证通过，CRC 数值与上游一致）。**补记（同日）**：生成器是**构建期宿主工具**，最初跟着库一起继承了 `-fsanitize=…`，于是 `como_linux_x64_tsan` 下它启动即 `FATAL: ThreadSanitizer: unexpected memory mapping`，把 asan/tsan 这类构建全堵住——已给它加 `-fno-sanitize=all`（编译与链接都加），tsan 构建恢复 |

判不修/模型限制记档：Objects/MatchesField/BinarySearch0/GetHashCode(Object[]) 的
无通道一族；Timer 的任务异常语义；Pattern::Split 的良性丢回答；ThreadPoolExecutor
内部自持队列的 ToArray 丢回答（无 ECode 通道）。
