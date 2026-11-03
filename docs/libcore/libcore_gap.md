# COMO Libcore 缺口分析（Gap Analysis）

本文件是 [`libcore_inventory.md`](libcore_inventory.md) 的配套文档：

```text
docs/libcore/libcore_inventory.json   机器可读的契约清单（tools/libcore_inventory.py 生成）
docs/libcore/libcore_inventory.md     同一份数据的人工阅读视图
docs/libcore/libcore_gap.md           本文件：清单 → 缺口 → 优先级 → 状态
```

清单以**当前仓库实际代码**为准，每次改动公共契约后重新生成：

```sh
python3 tools/libcore_inventory.py            # 重新生成 inventory
python3 tools/libcore_inventory.py --quiet    # 只写文件
```

## 1. 当前规模（本轮重新生成）

| 项目 | 数量 |
| --- | --- |
| Interface | 265 |
| Coclass | 138 |
| Enumeration | 6 |
| 成员（方法 + 常量） | 3160 |
| 解析异常（anomalies） | 0 |

（相较上一版：接口 +9、coclass +3——`IClass` 工作单元 +12 / +6，本轮删除异常层次
`IThrowable` / `IException` / `IError` 与 `CThrowable` / `CException` / `CError`
又 -3 / -3；anomalies 1304 → 0，见第 8.2 节。）

参考系：`/home/xilong/Android80/libcore`（Android ojluni，即 `java.*` 的标准实现）。
命名映射按现有工程约定：`java.lang → como::core`、`java.io / java.nio → como::io`、
`java.util → como::util`、`java.math → como::math`、`java.net → como::net`、
`java.text → como::text`、`java.security → como::security`。

## 2. 构建与测试（当前有效方式）

```sh
cd /home/xilong/Android80/como
source build/envsetup.sh
como_linux_x64                      # 该函数会 cd 到 out/target/como.linux.x64.rls 并导出构建变量

make <target> -j4                   # libcore / como_core / testXXX ...

# 新增 CMakeLists.txt 或新增 add_subdirectory 后，目标名尚不存在，
# 必须先强制重新配置，否则 make 会直接报 “No rule to make target”：
make cmake_check_build_system && make <newTarget> -j4

# 运行测试（要在 source envsetup.sh 之后的同一个 shell 里）
cd /home/xilong/Android80/como/bin/target/como.linux.x64.rls
LD_LIBRARY_PATH=. ./testXXX
```

测试以 **client 模式**通过 `-metadata-so libcore.so` 生成客户端元数据，
因此“测试能通过”本身已经证明了接口 IID / 方法表在组件元数据中可被正确解析。

改动 `.cdl` 后的两个坑（都不是 CDL 语法问题，本轮都踩到）：

```text
1) 没有 source build/envsetup.sh 就 make：
   cdlc 靠 COMORT_PATH / LIB_PATH 加载运行时元数据，缺了会报
     [ERROR] MetadataUtils : The file path is null or empty.
     [ERROR] ComoRTMetadataLoader : Load metadata from comort failed.
     [ERROR] cdlc : Parsing failed, source file: .../libcore.cdl
   同理，测试进程要在导出过 COMORT_PATH / CLASS_PATH 的 shell 里跑，
   否则组件查找失败：`Cannot find "libcore.so" component.`。

2) 客户端生成物（testXXX 目录下的 como.*.h / libcore.cpp）的生成规则
   不依赖 libcore.so：接口方法表变了以后 make 不会重跑 cdlc，
   客户端头文件还是旧方法表，运行期按旧序号调用新 .so 直接段错误。改接口后：
   rm -f out/target/como.linux.x64.rls/test/libcore/como/core/<unit>/libcore.cpp
   make <testTarget> -j4
   排查顺序：先看 `Cannot find libcore.so component.`，
   再比生成头文件的方法数 `grep -c virtual .../como.core.IFoo.h`（客户端 vs 组件侧）。
```

## 3. 缺口清单

状态：`OPEN` 未处理 / `DOING` 处理中 / `DONE` 已闭环。

### P0

| ID | 缺口 | 证据 | 影响 | 状态 |
| --- | --- | --- | --- | --- |
| G-01 | 接口常量在客户端**无法按引用使用**。cdlc 为接口常量生成 `static constexpr T X = v;`（`como/tools/cdlc/codegen/CodeGenerator.cpp:2143`），本工程未使用 C++17（`-std=c++14`），`static constexpr` 成员被 ODR-use（例如 `EXPECT_EQ(IConst, v)` 绑定 const 引用）时缺少类外定义，客户端**链接失败** | 新增 `ICharacter` 时 `testCharacter` 链接报 `undefined reference to como::core::ICharacter::UPPERCASE_LETTER` 等 7 处 | FFI / ArkTS / RPC 客户端不能直接把接口常量当左值使用；元数据里有的常量在 C++ 侧不可用 | **DONE（本轮）**：`CodeGenerator::EmitInterfaceConstantsInCpp()` 为常量补类外定义，重新生成后 `libcorePub.cpp` 新增 225 处 `constexpr T IFoo::X;`（覆盖 21 个接口），测试 `testRuntime.TestInterfaceConstantsAreReferencable` 以 const 引用绑定 `Integer` / `Char` / `Byte` / `Short` / `Double` 常量，改动前该用例无法链接 |
| G-02 | `java.lang.Character` 的实现存在但**没有契约**：`libcore/src/como/core/Character.cpp`、`libcore/inc/como/core/Character.h` 只被内部（String/Formatter 等）使用，CDL 中无 `ICharacter` / `CCharacter` | 改动前 `libcore/cdl/como/` 下无 `ICharacter.cdl`，无 `coclass CCharacter` | 该能力无法经 COMO Interface 提供给 ArkTS / FFI / RPC，元数据无法表达 | **DONE**（见第 4 节） |
| G-03 | `java.lang.Math` / `java.lang.StrictMath` 实现存在但无契约 | `libcore/inc/como/core/Math.h`、`StrictMath.h` 及对应 `.cpp` 存在；`libcore/cdl/como/core*.cdl` 中无 `coclass CMath` / `IMath` | 数值计算能力无法通过 COMO Interface 暴露 | **DONE（`Math` 部分）**：`IMath.cdl` + `coclass CMath` 已闭环（见第 5 节）；`StrictMath` 转入 G-16 |
| G-04 | `java.lang.ClassLoader` 实现存在但无契约 | `libcore/inc/como/core/ClassLoader.h` + `src/como/core/ClassLoader.cpp` 存在，无 CDL。**重新核对**：`ClassLoader` 已实现运行时的 `IClassLoader`（`LoadCoclass` / `LoadInterface` / `LoadComponent` / `LoadMetadata`），缺的是 `java.lang.ClassLoader` 的语义面（`loadClass` / `findClass` / `getParent` 的 Java 语义、`getResource*` / `getSystemResource*`），而非接口基座 | 类加载能力不可跨边界以 `ClassLoader` 语义使用 | OPEN（范围修正为“语义补齐”，不再是“无契约”） |
| G-05 | `java.lang.Runtime` 有接口**无 coclass** | `libcore/cdl/como/core/IRuntime.cdl` 原只有 3 个方法；`core*.cdl` 中无 `coclass CRuntime`；`libcore/inc/como/core/Runtime.h` 存在 | 接口无法实例化，`Runtime.getRuntime()` 语义缺失 | **DONE（本轮）**：`IRuntime` 补齐到 7 个方法（新增 `Halt` / `RemoveShutdownHook` / `TraceInstructions` / `TraceMethodCalls`），新增 `coclass CRuntime` + `libcore/inc/como/core/CRuntime.h` / `src/como/core/CRuntime.cpp`（句柄转发到 `Runtime::GetRuntime()` 的单例）。**未纳入**：`Gc` / `RunFinalization` / `freeMemory` / `totalMemory` / `maxMemory` / `load` / `loadLibrary` / `exec` / `getLocalizedInputStream` / `getLocalizedOutputStream`（运行时尚无对应能力）、`SecurityManager::CheckExit`（`ISecurityManager` 无此方法）。另记：`Runtime.h` 不是部署的公共头，客户端只能经 `CRuntime` 使用 |
| G-06 | 缺少类型对象 / 反射面：无 `java.lang.Class` 对应契约，`java.lang.Object` 的契约语义未显式化 | `libcore/cdl/como/core/` 下无 `IClass`、无 `IObject`（仅 `IInterface` 隐式基接口） | `Object/Type` 是 P0；缺它则 `getClass()`、类型身份、反射构造不可达 | **DONE（契约与实现已落地；本轮修好其构建接线与编译，见第 8.3 节）**：`IClass.cdl` 等 12 个接口 + `core6.cdl` 的 `CClass` / `CMethod` / `CField` / `CConstructor` / `CModifier` / `CPackage` + `Class.cpp` / `Method.cpp` / `Field.cpp` / `Constructor.cpp` / `Member.cpp` / `Package.cpp` / `Modifier.cpp`。**仍缺**：该单元没有任何测试（`test/libcore/` 下无对应目录，全工程无引用 `IClass` / `CClass` 的测试）；`IObject` 的契约语义（`equals` / `toString` / 对象身份）仍未显式化 |
| G-07 | 缺少 `java.lang.Throwable` / `Exception` / `Error` 层次契约 | 改动前 `libcore/cdl/como/core/` 仅有 `Errors.cdl`（错误码常量）与 `Exceptions.cdl`，无 `IThrowable` / `IException` / `IError` | `Error / Result` 是 P0；失败对象无法作为一等公民跨边界传递 | **已回退（本轮）**：COMO 构件级没有异常机制——错误只经返回值 `ECode` 传递，跨边界不传异常对象，所以这一层的契约与实现全部删除（见第 7 节）。`Errors.cdl` / `Exceptions.cdl` 的错误码常量保留：它们是返回值的取值域；`IStackTrace` / `CStackTrace` / `IStackTraceElement` 也保留：描述的是栈信息，与异常机制无关。跨边界表达失败的方式是“返回码 + 需要时的上下文对象”，不是抛出对象 |
| G-08 | `Character.UnicodeBlock` / `Character.Subset` 未契约化 | 本轮 `ICharacter` 只覆盖字符分类与转换；嵌套类型（`UnicodeBlock`）未纳入 | `UnicodeBlock.of()`、块枚举能力缺失 | OPEN |
| G-09 | `ICharacter` 只按**码点**建模，UTF-16 代理对相关 API（`charCount`、`toChars`、`codePointAt`）未纳入 | `libcore/cdl/como/core/ICharacter.cdl` 保留代理常量但无相关方法 | 单/多码点转换需在 `String` 层补齐 | OPEN |
| G-92 | 逐成员核对实现时发现的**越界 / 未初始化 / 空指针**缺陷（写用户注释的副产品，只记录未改） | 4 处，见第 10.4 节 A 组：`CArray::Get` / `Set` 的边界判定写成 `>`（应为 `>=`），`index == length` 能读写数组末尾之外一格；`AbstractStringBuilder::IndexOf` / `LastIndexOf` 在空序列或 `fromIndex` 越界时**不给 `idx` 出参赋值**；`IReadable::Read` 不校验 `target`；`CThread` / `CThreadGroup` / `CStringBuffer(ICharSequence*)` 的构造函数不校验 null 入参 | 用户按契约使用即可越界访问、读到未初始化的出参或段错误，且这些都不经 `ECode` 表达 | **DONE（2026-11-03 逐处核实）**：4 处全部已在后续批次修掉——`CArray::Get` / `Set` 现为 `index >= mLength` 拒绝；`IndexOf` / `LastIndexOf` 先给 `idx` 赋 -1 再走查；`CharBuffer::Read` 有 `target` 空检查；`CThread` / `CThreadGroup` / `CStringBuffer(ICharSequence*)` / `CStringBuilder(ICharSequence*)` 构造器均拒绝 null |

### P1

| ID | 缺口 | 证据 | 影响 | 状态 |
| --- | --- | --- | --- | --- |
| G-10 | 缺少 `java.util.Objects` / `Optional` / `Collections` / `Arrays` | `libcore/cdl/como/util/` 中有集合类，无 `IObjects` / `IOptional` / `ICollections` / `IArrays` | 集合工具能力与空值语义缺失 | OPEN |
| G-11 | 缺少 `java.util.stream` / `Collectors` / `Spliterator` | `libcore/cdl/como/util/` 中无 stream 相关契约 | 声明式集合处理不可用 | OPEN |
| G-12 | 缺少 `java.nio.file`（`Path` / `Files` / `PathMatcher` 等） | `libcore/cdl/como/io/` 下只有 `IFile` / `IFileInputStream` / `channels` 等 | 现代文件 API 缺失 | OPEN |
| G-13 | `java.util.Timer` / `TimerTask`、`Scanner` 未见契约 | `libcore/cdl/como/util/` 中无对应文件 | 定时与文本扫描能力缺失 | OPEN |
| G-16 | `java.lang.StrictMath` 未契约化 | `libcore/inc/como/core/StrictMath.h` 只接出 `Log` / `Sqrt` 两个入口；`IMath` 已闭环，但“严格可重现”的 fdlibm 语义没有独立契约 | 依赖严格浮点结果的调用方无契约可用 | OPEN |
| G-93 | 契约与实现的**语义偏差** 16 处（同一批核对发现；实现按 C++ 语义走，与 Java 文档不符） | 清单见第 10.4 节 B 组：浮点包装的 `CompareTo` / `Equals` / `GetHashCode` / `ToString` / 收窄转换、`Thread.setName("")`、`ThreadGroup.Stop/Suspend/Resume` 吞掉成员拒绝、`ParkFor` 是实例成员、`IThreadLocal` 静默丢值、`SubSequence` 拒绝 `start == end`、`DeleteCharAt(index == length)`、`IndexOf` 按字节匹配、`PrintStackTrace()` 空实现、`CStringBuilder(capacity)` 忽略入参、`CArray` 负数长度与元素类型错误的错误码、`CStackTrace(message)` 的消息取不回来 | 照 Java 文档理解契约会得到不同结果；注释已按**实现的实际行为**写明，并在类型块点出差异 | **大半已修（2026-11-03 逐处核实）**：浮点包装五项（`NarrowToInteger94` 收窄、按位哈希、`StringUtils::ToString`）、`SetName("")`、`SubSequence(start == end)`、`DeleteCharAt(index == length)`、`Append` 越界窗口、`StringBuilder(capacity)`、`PrintStackTrace()`（B124）均已在后续批次对齐 java。**本轮修掉**：`Permission` / `BasicPermission` 构造器把名字换成空串（`GetName` 恒答 null）——现存储构造时的名字、拒绝 null，判据在 `testRuntimePermission`；`CStackTrace(message)` 的消息取不回来——`IStackTrace` 新增 `GetMessage`（对应 java 的 `Throwable.getMessage`），答构造时给的那一个、没给则答空 String（java 答 null），判据在 `testStackTrace`。**仍以偏差保留**：`ThreadGroup.Stop/Suspend/Resume` 吞成员拒绝（该方法一族 java 已废弃、转发尽力而为）；`ParkFor` 是实例成员（cdl 已注明设计差异）；`CArray` 两处错误码名字与 java 不同（本库无 `ArrayStoreException` / `NegativeArraySizeException`，模型差异） |
| G-94 | 契约缺少**给使用者的注释**：`libcore/cdl` 3160 个成员里只有 908 个有注释，409 个类型里 213 个有 | `python3 tools/libcore_inventory.py --comments`：本轮前 555/3160（17.6%）、167/409（40.8%）；本轮后 908/3160（28.7%）、213/409（52.1%） | `.cdl` 是使用者读契约的唯一入口（注释不进代码生成），缺注释就只能去读实现 | **DONE（本轮：`como::core` 命名空间 100%，39 个文件 / 353 个成员块 / 46 个类型块）**；其余命名空间清单见第 10.3 节 |

### P2

| ID | 缺口 | 证据 | 影响 | 状态 |
| --- | --- | --- | --- | --- |
| G-14 | `java.net` 缺 `URLConnection` / `HttpURLConnection` / `ServerSocket` 等 | `libcore/cdl/como/net/` 现有 8 个接口 | 应用层网络能力不完整 | OPEN |
| G-15 | `java.text` 缺 `Collator` / `BreakIterator` / `Normalizer` 等 | `libcore/cdl/como/text/` 现有接口 | 本地化文本处理不完整 | OPEN |

### 非 libcore 范围（仅记录，不阻塞）

| ID | 现象 | 说明 |
| --- | --- | --- |
| G-90 | 完整 `make` 时 `samples/democomponent/component` 的 `FooBarDemo.cdl` 生成失败：`MetadataUtils : The file path is null or empty.`（cdlc 返回 255） | 样例组件加载 `comort` 元数据的环境/顺序问题，与 libcore 契约改动无关 |
| G-91 | `tools/libcore_inventory.py` 报告 `anomalies`（旧口径 1304 条，全部是同一句 `has no //@NAME_N# contract block`） | **DONE（本轮）**：归成“约定噪声 + 44 处真实缺口”，缺口已补齐；工具 `take_marker()` 由“向上继承最近标记”改为“只看紧邻上一行”，异常改为“重载成员缺块 / 块挂了别的类型 / 类型重复声明”三类，markdown 用 `-` 与 `MISSING` 区分。见第 8.2 节 |

## 4. 本轮已闭环（工作单元：java.lang.Character 契约化）

```text
CDL      libcore/cdl/como/core/ICharacter.cdl     新增 31 方法 + 61 常量
         libcore/cdl/como/core4.cdl               新增 coclass CCharacter
         libcore/cdl/como/core.cdl                登记 ICharacter
         libcore/src/libcore.cdl                  登记 core4.cdl
实现      libcore/inc/como/core/CCharacter.h      新增
         libcore/src/como/core/CCharacter.cpp     新增（委托 Character::）
         libcore/src/como/core/CMakeLists.txt     编入 CCharacter.cpp
         libcore/src/CMakeLists.txt              GENERATED_SOURCES 加入
                                                 _como_core_CCharacter.cpp
测试      test/libcore/como/core/character/        新增 8 个用例
         test/libcore/como/core/CMakeLists.txt     注册子目录
```

测试覆盖（语义优先）：

| 用例 | 覆盖的不变量 |
| --- | --- |
| `TestClassification` | Unicode 分类（含 CJK/未分配码点），而非 ASCII 表 |
| `TestCaseConversion` | `toUpperCase(toLowerCase(c)) == c` |
| `TestRadixConversion` | `digit` / `forDigit` 互逆，进制越界与数字越界的负向用例 |
| `TestIdentity` | `hash(c) == c`、`toString`、`getName`（非法码点无名字） |
| `TestCodePointRanges` | BMP / 补充平面 / 合法码点边界 |
| `TestUnicodeProperties` | general category、bidirectional type |
| `TestWhitespaceAndControl` | whitespace / space char / ISO control / ignorable |
| `TestMetadata` | 元数据完整性：`ICharacter` 的**声明方法集合**与 CDL 完全一致（31）、常量可按名取值并等于声明值、`CreateObject` 可仅凭元数据实例化 |

结果：

```text
testCharacter                8 tests  PASSED
testChar                     4 tests  PASSED   （回归）
testURI                     13 tests  PASSED   （回归）
testBoxedDataTypeUtils      11 tests  PASSED   （回归）
testArray                   14 tests  PASSED   （回归）
```

过程中确认的实现事实（测试期望据此修正，而不是改实现）：

* `Character::ForDigit` 返回**小写**字母（`'a' - 10 + digit`），与 Android ojluni
  `Character.forDigit` 一致；`forDigit(10, 10)` 因 `digit >= radix` 返回 `'\0'`。
* `ICharacter` 元数据中 `GetDeclaredMethodNumber() == 31`，
  而 `GetMethodNumber() == 35`——多出的 4 个来自隐式基接口 `IInterface`。

## 5. 已闭环（工作单元：IMath / CMath 契约化）

```text
CDL      libcore/cdl/como/core/IMath.cdl          新增 42 方法 + 2 常量（E、PI）
         libcore/cdl/como/core4.cdl              新增 coclass CMath
         libcore/src/libcore.cdl                 登记 core4.cdl
实现      libcore/inc/como/core/CMath.h/.cpp      新增（委托 Math::）
         libcore/inc/como/core/Math.h            去除对内部头 como/misc/FloatConsts.h 的依赖
         libcore/src/como/core/Math.cpp          Min/Max 的 NaN 语义、CopySign(Double) 掩码
工具链    como/tools/cdlc/codegen/CodeGenerator.cpp     浮点常量按最短往返文本输出
         como/tools/cdlc/metadata/MetadataDumper.cpp    常量值按 %.17g / %.9g 导出
测试      test/libcore/como/core/math/             新增 12 个用例
```

测试覆盖：常量精度（直接读取与元数据两条路径）、42 个方法共 59 个重载、特殊值边界
（NaN、±0.0、次正规数、极值）、`FloorDiv` / `FloorMod` 恒等式、随机数取值区间。

过程中确认的实现事实：

* `IMath` 元数据 `GetDeclaredMethodNumber() == 42`、`GetMethodNumber() == 59`。
* 修复前 `Math::Min/Max` 在 `b` 为 NaN 时返回 `a`，与 Java 的传播规则不符；
  `CopySign(3.0, 2.5)` 因误用 `SIGNIF_BIT_MASK` 得到 `3.5`。

## 6. 已闭环（工作单元：cdlc 接口常量修复 + IRuntime / CRuntime）

```text
工具链    como/tools/cdlc/codegen/CodeGenerator.cpp     EmitInterfaceConstantsInCpp()
                                                        为非 String/Float/Double 的接口常量
                                                        补 `constexpr T IFoo::X;` 类外定义
         tools/x64/cdlc                                 重新构建（生成侧与工程使用侧一致）
CDL      libcore/cdl/como/core/IRuntime.cdl             3 → 7 个方法
         libcore/cdl/como/core4.cdl                     新增 coclass CRuntime
实现      libcore/inc/como/core/CRuntime.h              新增（无 Constructor，句柄）
         libcore/src/como/core/CRuntime.cpp             新增（转发到 Runtime::GetRuntime()）
         libcore/inc/como/core/Runtime.h                补齐 Halt / RemoveShutdownHook / Trace*
         libcore/src/como/core/Runtime.cpp              Halt → _exit()；RemoveShutdownHook 校验与出参
         libcore/src/como/core/CMakeLists.txt           编入 CRuntime.cpp
         libcore/src/CMakeLists.txt                     GENERATED_SOURCES 加入
                                                        _como_core_CRuntime.cpp
测试      test/libcore/como/core/runtime/               新增 6 个用例
         test/libcore/como/core/CMakeLists.txt          注册子目录
```

测试覆盖（语义优先）：

| 用例 | 覆盖的不变量 |
| --- | --- |
| `TestInterfaceConstantsAreReferencable` | G-01 回归：常量可绑定 const 引用（`Integer` / `Char` / `Byte` / `Short` / `Double`），且地址在程序内唯一 |
| `TestRuntimeStateIsShared` | `Runtime` 的单例语义：两个句柄是不同对象，但共享同一份 shutdown hook 状态 |
| `TestAvailableProcessors` | 处理器数 ≥ 1，且不因句柄不同而变 |
| `TestShutdownHooks` | 空 hook 被拒（`E_NULL_POINTER_EXCEPTION`）、未注册的移除不算错误、重复注册报 `E_ILLEGAL_ARGUMENT_EXCEPTION` |
| `TestTraceSwitches` | `traceInstructions` / `traceMethodCalls` 接受请求（Java 允许 VM 忽略） |
| `TestMetadata` | 元数据声明方法集合与 CDL 完全一致（含不可调用的 `Exit` / `Halt`）、签名非空、`CreateObject` 可仅凭元数据实例化 |

`Exit()` / `Halt()` 会终止进程，测试只校验它们的元数据描述，不调用。

结果：

```text
testRuntime                  6 tests  PASSED   （新增）
testCharacter                8 tests  PASSED   （回归）
testMath                    12 tests  PASSED   （回归）
testChar / testURI / testBoxedDataTypeUtils / testArray / testStringUtils /
testString / testUtil / testLocale / testRandom / testStringWriter /
testThreadCli                            PASSED   （回归）
make -j4                                全量构建通过
```

过程中确认的实现事实：

* 类外定义只补 `Integer` / `Byte` / `Short` / `Char` / `Long` / `Boolean` 等常量，
  `String` / `Float` / `Double` 常量原本就有 `const T IFoo::X = v;` 定义，行为不变。
* 客户端（`-mode-client -split`）与组件侧（`libcorePub.cpp`）都会生成这批定义，
  两侧各自编译，互不冲突；“客户端链接失败”的根因是客户端侧那份缺失。
* `testRuntime` 用 `${OBJ}/libcore.h`（客户端生成的命名空间常量头）取
  `E_NULL_POINTER_EXCEPTION`；`libcore/inc/como/core/Runtime.h` 未部署，测试不引用它。

## 7. 已回退（工作单元：java.lang.Throwable / Exception / Error 契约化）

> **已回退（本轮）**：COMO 构件级没有异常机制，错误只经返回值（`ECode`）传递，
> 跨边界不传异常对象，所以这一节新增的东西全部删除：
>
> * 契约：`IThrowable.cdl` / `IException.cdl` / `IError.cdl`、`core5.cdl`
>   （`CThrowable` / `CException` / `CError`）、`core.cdl` 的 3 行 include、
>   `libcore.cdl` 的 `core5.cdl` include。
> * 实现：`Throwable.h/.cpp`、`Exception.h/.cpp`、`Error.h/.cpp`、
>   `CThrowable.h`、`CException.h`、`CError.h`。
> * 测试：`test/libcore/como/core/throwable/`（7 个用例）。
> * 构建清单：`libcore/src/CMakeLists.txt` 3 行、
>   `libcore/src/como/core/CMakeLists.txt` 3 行、
>   `test/libcore/como/core/CMakeLists.txt` 1 行。
> * 顺带回退：`StackTrace.h` 只为 `Throwable` 打开的 `protected`、
>   `StackTrace.cpp` 里提到 `java.lang.Throwable` 的注释；`GetOurStackTrace`
>   与 `PrintStackTrace` 的两处修正保留（是不依赖异常层次的缺陷修正）。
>
> 保留 `IStackTrace` / `CStackTrace` / `IStackTraceElement`（栈信息）与
> `Errors.cdl` / `Exceptions.cdl`（错误码常量）。`IClass.cdl` / `IType.cdl` /
> `IPackage.cdl` 里拿 `CThrowable` 当例子的注释改成 `CString`。
> 下面保留原始设计记录，供日后核对。

先把设计前提定死，再看实现——这层最容易做错的是**范围**：

```text
COMO 用返回值管理错误：方法返回 ECode，失败与否由返回值回答；
COMO 不允许 C++ 异常：build/como_linux.cmake:39 起带 -fno-exceptions -fno-rtti；
所以“异常层次”对 COMO 的意义只有一条——失败对象的**数据载荷**跨边界传递。
它不构成机制：移植的代码里没有 throw / try / catch，失败一律 return E_XXX。
```

```text
CDL      libcore/cdl/como/core/IThrowable.cdl     新增（7 方法，全是数据）
         libcore/cdl/como/core/IException.cdl     新增（空契约，身份 = 可恢复）
         libcore/cdl/como/core/IError.cdl         新增（空契约，身份 = 致命）
         libcore/cdl/como/core5.cdl               新增 coclass CThrowable /
                                                  CException / CError（各 4 构造函数）
         libcore/cdl/como/core.cdl                登记 3 个接口
         libcore/src/libcore.cdl                  登记 core5.cdl
实现      libcore/inc/como/core/Throwable.h/.cpp  新增（派生自既有 StackTrace）
         libcore/inc/como/core/Exception.h/.cpp   新增
         libcore/inc/como/core/Error.h/.cpp       新增
         libcore/inc/como/core/CThrowable.h       新增
         libcore/inc/como/core/CException.h       新增
         libcore/inc/como/core/CError.h           新增
         libcore/src/como/core/CMakeLists.txt     编入 3 个 .cpp
         libcore/src/CMakeLists.txt               GENERATED_SOURCES 加入
                                                  _como_core_CThrowable.cpp 等 3 个
测试      test/libcore/como/core/throwable/        新增 7 个用例
         test/libcore/como/core/CMakeLists.txt     注册子目录
```

契约的分配（本轮定型）：

| 能力 | 归属 | 理由 |
| --- | --- | --- |
| `GetMessage` / `GetLocalizedMessage` / `GetCause` / `InitCause` / `GetSuppressed` / `AddSuppressed` / `ToString` | `IThrowable`（7 方法） | 失败对象的数据，跟着对象跨边界走 |
| 失败种类：可恢复 / 致命 | `IException` / `IError` 的**接口身份**（空契约，`Probe` 区分） | java 用类型区分，COMO 用接口身份区分 |
| `FillInStackTrace` / `GetStackTrace` / `PrintStackTrace`×3 | 既有 `IStackTrace`，**不在 `IThrowable` 上** | 栈是独立能力；`CThrowable` / `CException` / `CError` 的 coclass 早已登记该接口，`Probe` 一下就能拿到 |
| `SetStackTrace` | 不纳入契约 | 上游 `IStackTrace` 本就没有它；本层对象的 trace 由构造时采集 |

测试覆盖（语义优先，无任何 throw/catch 语义）：

| 用例 | 覆盖的不变量 |
| --- | --- |
| `TestConstructorsAndText` | java 的 4 个构造函数；`toString` 的 `"名字: 消息"` 形态；只给 cause 时消息取 cause 的 `toString` |
| `TestKindOfFailureIsItsInterface` | `IException` / `IError` 互斥，二者都是 `IThrowable`；每个对象同时是 `IStackTrace` / `ISerializable` |
| `TestCause` | `initCause` 只能一次（`E_ILLEGAL_STATE_EXCEPTION`）、不能是自己（`E_ILLEGAL_ARGUMENT_EXCEPTION`）、显式传 null 也算已初始化、允许成因环 |
| `TestSuppressed` | 顺序保持、允许重复、返回的是副本、null 与自身被拒 |
| `TestTraceIsServedByIStackTrace` | 栈从 `IStackTrace` 取；构造即采栈且帧非空；读两次是同一批帧；重采得到新帧 |
| `TestPrintStackTrace` | 空流被拒（`E_ILLEGAL_ARGUMENT_EXCEPTION`），正常打印不报错 |
| `TestMetadata` | `IThrowable` **声明方法集合恰为 7 个数据方法、不含任何栈方法**；这 5 个栈方法都在 `IStackTrace` 的声明集合里；`CreateObject` 可仅凭元数据实例化三种对象 |

结果：

```text
testThrowable                7 tests  PASSED   （新增）
testStackTraceElement        3 tests  PASSED   （回归）
testCharacter                8 tests  PASSED   （回归）
testMath                    12 tests  PASSED   （回归）
testRuntime                  6 tests  PASSED   （回归）
testURI                     13 tests  PASSED   （回归）
testBoxedDataTypeUtils      11 tests  PASSED   （回归）
testArray                   14 tests  PASSED   （回归）
testStringUtils / testString / testUtil / testLocale / testRandom /
testStringWriter                         PASSED   （回归）
make -j8                                全量构建通过
```

过程中确认的实现事实：

* 栈是**构造时**采集的：`Throwable::Constructor` 与 `StackTrace::Constructor` 都调
  `FillInStackTrace()`，与 `java.lang.Throwable` 构造函数调 `fillInStackTrace` 一致。
  因此把栈方法从 `IThrowable` 上拿掉，对象仍然带着自己的 trace。
* `StackTrace::GetOurStackTrace()` 把原始帧转成元素后必须把 `mFrameCount` 归零，
  并且转换结果要写回 `mStackTrace`——否则第二次读到的是一批 null 帧。
* `Throwable` 同时派生 `StackTrace` 与 `IThrowable`，两类接口的最终覆盖由这一个类提供；
  `Exception` / `Error` 只换 `mClassName` 并做 `Constructors` 转发。
* `toString` 需要类名，当时 COMO 还没有 `IClass`，所以类名由 `mClassName` 给出、
  派生类各自赋值。（这条待清理项随本节一起作废：`Throwable` 已删除。）
* 重新生成清单（`python3 tools/libcore_inventory.py`）：256 interfaces / 135 coclasses /
  3027 members / 1304 anomalies。比上一轮多的 7 条全部落在 `IThrowable` 的 7 个
  **无重载**方法上，文本是 `has no //@NAME_N# contract block`，与既有的
  `IStackTrace::FillInStackTrace` 同类——“无重载的方法不写 `//@N#` 标记”的约定噪声
  （G-91 的一类），不是契约缺陷。

## 8. 本轮已闭环（工作单元：契约块补齐 + inventory 判定修正 + IClass 单元接线）

### 8.1 契约块补齐（44 处）

规则按数据定：**同名重载的每一条声明都必须带自己的 `//@<TypeName>_<n>#`**；
名字在本类型内唯一的方法可带可不带（两种历史写法并存——`IDataInput` 逐条都写，
`IArrayList` 只写重载的那几条），所以“唯一名没有块”不算缺陷。

| CDL | 处数 | 说明 |
| --- | --- | --- |
| `libcore/cdl/como/core/IMath.cdl` | 28 | `Abs` / `Max` / `Min` / `Signum` / `FloorDiv` / `FloorMod` 等 14 组重载，第二条声明此前无块 |
| `libcore/cdl/como/security/cca/IInstanceFactory.cdl` | 3 | 同上 |
| `libcore/cdl/jing/icu/text/ITimeZoneNames.cdl` | 2 | 同上 |
| `libcore/cdl/como/core/core6.cdl`（`coclass CClass`） | 8 | 8 个构造此前全部无块 |
| `libcore/cdl/jing/icu/text/IICU.cdl` | 3 | 与 `IDataInput` 同类的顺序编号（`_1.._n`），补的是缺的那几条 |

### 8.2 inventory 判定修正（G-91 闭环）

`tools/libcore_inventory.py` 的 `take_marker()` 原来取“该行之上最近的标记”，
于是**成员会继承上文的标记**：类型级的 `//@CThreadGroup_3#` 落到了类型声明之后的
第一个成员上（`CThreadLocal` 因此被记成 `CThreadGroup_3#`），真实缺口反而被掩盖。
现在只看**紧邻上一行**，异常判成三类：重载成员缺块、块挂了别的类型、同一类型重复声明；
markdown 的 `id` 列用 `-`（唯一名，按约定无块）与 `MISSING`（重载成员漏块，应为 0）区分。

复核结果：真实缺口 **44 处**（即 8.1 的表，本轮补齐），此后 anomalies **0**。
旧口径 1304 条对应的现象都是“没有块”，但其中绝大多数是约定噪声——当前
2601 个方法/构造里有 1987 个不带标记（76%），本就是本工程的常规写法。

### 8.3 IClass 单元（G-06 的随行者）：接进构建并修到可编译

该单元的契约与实现（`IClass` 等 12 个接口 + `core6.cdl` 的 6 个 coclass +
`Class.cpp` / `Method.cpp` / `Field.cpp` / `Constructor.cpp` / `Member.cpp` /
`Package.cpp` / `Modifier.cpp`）在本轮之前已落地，但**从未接进构建、也从未编译过**：
`make libcore` 先报 `undefined reference to GetCXxxClassObject` / `vtable for CClass`，
补进源清单后又暴出 45 个编译错误。本轮修的都是“接线 + 命名 + 完整类型”：

* `libcore/src/CMakeLists.txt` 的 `GENERATED_SOURCES` 补 6 个 `_como_core_C*.cpp`
  （CClass / CConstructor / CField / CMethod / CModifier / CPackage）；
  `libcore/src/como/core/CMakeLists.txt` 的 `SOURCES` 补 7 个手写源
  （Class / Constructor / Field / Member / Method / Modifier / Package）。
* `Constructor` 类不能声明与类同名的 `Constructor(...)`，而 cdlc 生成的分发名固定是
  `Constructor`、不能改，于是由垫片 `CConstructor` 声明该名并转发，基类方法改名
  `Init`（与 `Thread` / `DecimalFormat` 的 `Init` 惯例一致）。
* 缺完整类型：`Member.h` / `Class.h` 与 6 个实现 `.cpp` 补
  `como.core.IClass.h` / `IAnnotation.h` / `ITypeVariable.h`——`AutoPtr<T>` / `Array<T*>`
  的隐式析构在**类定义处**就要实例化，只有前置声明不够。
* 深继承链被复制：`IAccessibleObject -> IMember -> IGenericDeclaration ->
  IAnnotatedElement -> IType` 会分别经 `Member` 和经
  `IMethod` / `IField` / `IConstructor` 到达，派生类必须按 `BufferedReader`
  （`Reader` + `IBufferedReader`）的既有权法把整条链再声明一次——三个类各补
  15 个转发（指向 `Member` 的实现）。
* `Class.cpp` 补 `COMO_OBJECT_IMPL(CClass)`（其余 5 个 coclass 都有；缺它
  `CClass` 的 vtable 无定义），另修 `CreateObject(arguments, object)` 的
  `AutoPtr<IInterface>&` 传参，以及 `?:` 两侧 `const char*` / `String` 不一致。

验证：`make libcore` 通过（`libcore.so` 链接成功）；`test/libcore` 全部测试目标构建通过；
抽样运行 12 个测试共 85 个用例全部 PASSED（zoneinfo 21、bigdecimal 17、math 12、
character 8、stringutils 10、runtime 6、stack 4、stacktraceelement 3、
date / calendar / arraylist / hashmap 各 1）。删掉异常层次后按同一批重跑，结果一致
（少掉的正是 `testThrowable` 那 7 个用例）。

教训（新工作单元落地时的检查表）：

1. 新增 `coclass` 要同时改两个清单：组件侧 `GENERATED_SOURCES`（`_como_*.cpp`）
   与实现侧 `SOURCES`（手写 `.cpp`）。只加 CDL 不改清单，报出来的是
   `undefined reference to GetCXxxClassObject` / `vtable for CXxx`，很像框架问题。
2. 生成物 `_como_core_CXxx.cpp` 不会自动进构建；拿
   `ls out/target/*/libcore/src/_como_*.cpp` 与 CMakeLists 求差集，一分钟能定位。
3. 类名与方法名撞车（`Constructor`）只能由 coclass 垫片承载同名分发方法。
4. “基类已实现整条接口链 + 派生类再挂一个派生接口”会复制接口，
   派生类必须重声明整条链（`BufferedReader` 是既有先例）。
5. 新单元没有测试时，“能编译”不等于“能跑”：IClass 单元目前 0 测试。

## 9. 下一步优先级

```text
G-06  为 IClass 单元补测试（契约与实现已落地，0 测试）      ← 下一个工作单元
G-04  ClassLoader 语义补齐（loadClass / findClass / getResource）
G-16  StrictMath 契约化
G-10  IObjects / IOptional / ICollections / IArrays
G-08 / G-09  Character 嵌套类型与代理对 API
G-94  其余命名空间的用户注释（como/io、como/util、como/text ...，见第 10.3 节缺口表）
```

## 10. 本轮已闭环（工作单元：CDL 用户接口注释）

目标：按 `/home/xilong/Android80/libcore` 的 Java（ojluni / luni）与 native 实现，为 `libcore/cdl` 的契约补“给使用者看的注释”。**只改 `.cdl`**，实现、头文件、生成物一律不动。

### 10.1 注释口径（后续工作单元沿用）

- 类型（interface / coclass / enum）的注释块放在属性块 `[ version(...) ]` **之上**；声明前若已有旧式 `/* @Involve ... */` 注释，块放在它之上，不重排旧注释。
- 成员注释块紧贴声明；声明前有 `//@IType_N#` / `// @hide` 行注释时，块放在这些行**之上**，绝不插在标记与声明之间。
- 类型块：先写 Java 对应物与源码路径（`ojluni java/lang/StringBuilder.java`），再写使用者必须知道的 COMO 差异（`ECode` 代替异常、出参代替返回值、无静态成员、无继承、无同步、`Char` 是码点……）；差异必须是核对过实现的事实。
- 成员块：先写这个调用对使用者意味着什么；再另起一段写错误码 `Returns E_XXX_EXCEPTION when ...`；不会失败的成员以 `Always answers NOERROR.` 收尾（与 `IString.cdl` 既有写法一致）。
- 英文、约 70 列、不用 `@param` / `@return` / HTML；不臆测、不写 TODO；实现与 Java 不符时**按实现的实际行为写**，并在类型块点出差异。
- 注释不可能影响行为：`cdlc` 只产出方法表，不搬运注释（`strings libcore.so | grep "Always answers NOERROR"` 为 0），所以“注释块”与“代码”可以在同一提交里分开审。

### 10.2 覆盖度与度量

本轮给 `tools/libcore_inventory.py` 加了 `--comments`（只统计，不写 inventory），`tools/cdl_comment_check.py`（校验“只改了注释”）：

```sh
python3 tools/libcore_inventory.py --comments            # 全组件注释覆盖 + 每个文件的缺口
python3 tools/cdl_comment_check.py <改动的 .cdl> ...     # 剥离注释后与 HEAD 的代码逐行比对
```

```text
                        成员（已注释 / 总数）      类型（已注释 / 总数）
本轮开始（HEAD 610b242c）     555 / 3160 (17.6%)        167 / 409 (40.8%)
本轮结束                     908 / 3160 (28.7%)        213 / 409 (52.1%)
```

本轮范围：`como::core` 命名空间（`libcore/cdl/como/core/*.cdl` 全部 + `core.cdl` / `core2.cdl` / `core3.cdl` / `core4.cdl` / `core6.cdl`），39 个文件、353 个成员块、46 个类型块，该单元**已无缺口**。

### 10.3 剩余缺口（下一个工作单元）

```text
cdl 子目录                       未注释成员 / 成员     未注释类型 / 类型
como/util                              600 / 639            15 / 46
como/io                                385 / 385             8 / 41
como（聚合文件 util.cdl/io.cdl/...）    245 / 245            90 / 90
como/text                              186 / 210             4 / 20
libcore/io                             166 / 166             4 / 6
como/util/calendar                     104 / 104             2 / 7
como/math                               93 / 93              3 / 4
libcore/icu                             69 / 69              1 / 2
como/io/charset                         55 / 55              3 / 7
como/util/regex                         53 / 53              3 / 3
como/util/concurrent                    52 / 52              0 / 4
libcore/util                            40 / 40              3 / 5
como/net                                39 / 48              5 / 7
como/util/concurrent/atomic             30 / 30              0 / 3
comort/system                           27 / 27              6 / 6
como/misc                               26 / 26              5 / 5
como/security                           22 / 22              3 / 8
jing + jing/system + jing/icu/text      35 / 102            31 / 32
其余（util/locale 11、security/cca 6、io/channels 3、io/charset/spi 2、libcore 2、comort 1）  25 / 25  8 / 8
```

建议按命名空间切工作单元，顺序 `como/io` → `como/util` → `como/util/calendar` → `como/text` → `como/math` → ……；`como` 根目录下的 `util.cdl` / `io.cdl` / `text.cdl` / `math.cdl` 是 coclass 聚合文件，写类型块时对照 `libcore/src/como/<ns>/*.cpp` 与 `libcore/inc/como/<ns>/*.h`。

### 10.4 核对实现时发现的契约/实现不一致（2026-11-03 逐处核实：A 组全部已修；B 组大半已修，残余见各条）

**A 组：越界 / 未初始化 / 空指针（G-92，P0）——已全部修复**

1. `CArray::Get` / `CArray::Set`（`libcore/src/como/core/CArray.cpp:49`、`:61`）：边界判定写成 `index < 0 || index > mElements.GetLength()`，应为 `>=`。`index == length` 通过校验后读写底层数组末尾之外一格。【已修：现为 `>=` 判定】
2. `AbstractStringBuilder::IndexOf` / `LastIndexOf`（`libcore/src/como/core/AbstractStringBuilder.cpp:772-830`）：空序列或 `fromIndex > length` 时循环一次都不执行，`idx` 出参从不赋值，调用方读到未初始化的值（Java 返回 -1）；另有 `strstr` 按字节匹配，首次字节命中若落在多字节字符中间，会漏掉后面本应对齐的命中。【已修：`idx` 先赋 -1，匹配不再走 `strstr`】
3. `IReadable::Read`（`libcore/src/como/core/CharBuffer.cpp:110-139`）：不校验 `target`，null 的 `ICharBuffer` 直接解引用（Java 抛 NullPointerException）。【已修：有 `target` 空检查】
4. 构造函数不校验 null 入参：`CThread::Constructor(group, ...)`（`Thread.cpp:185-208`）、`CThreadGroup::Constructor(parent, ...)`（`ThreadGroup.cpp`）、`CStringBuffer` / `CStringBuilder` 的 `Constructor(ICharSequence*)`（`CStringBuffer.cpp:47-53`）直接解引用 `group` / `parent` / `seq`。【已修：三个构造器均拒绝 null】

1. `CArray::Get` / `CArray::Set`（`libcore/src/como/core/CArray.cpp:49`、`:61`）：边界判定写成 `index < 0 || index > mElements.GetLength()`，应为 `>=`。`index == length` 通过校验后读写底层数组末尾之外一格。
2. `AbstractStringBuilder::IndexOf` / `LastIndexOf`（`libcore/src/como/core/AbstractStringBuilder.cpp:772-830`）：空序列或 `fromIndex > length` 时循环一次都不执行，`idx` 出参从不赋值，调用方读到未初始化的值（Java 返回 -1）；另有 `strstr` 按字节匹配，首次字节命中若落在多字节字符中间，会漏掉后面本应对齐的命中。
3. `IReadable::Read`（`libcore/src/como/core/CharBuffer.cpp:110-139`）：不校验 `target`，null 的 `ICharBuffer` 直接解引用（Java 抛 NullPointerException）。
4. 构造函数不校验 null 入参：`CThread::Constructor(group, ...)`（`Thread.cpp:185-208`）、`CThreadGroup::Constructor(parent, ...)`（`ThreadGroup.cpp`）、`CStringBuffer` / `CStringBuilder` 的 `Constructor(ICharSequence*)`（`CStringBuffer.cpp:47-53`）直接解引用 `group` / `parent` / `seq`。

**B 组：与 Java 语义不符（G-93，P1）**

5. 浮点包装的 `CompareTo` 用 `==` / `>` / `<`，不是 `Double.compare` / `Float.compare`（`CDouble.cpp:110`、`CFloat.cpp:110`）：NaN 与 NaN 比得 -1（Java 0）、NaN 比任何值得 -1（Java 排最后）、`+0.0` 与 `-0.0` 得 0（Java 1）。【已修：现按 `Math::Compare` 位序】
6. 六个包装类的 `CompareTo` 对 null / 异类参数返回 -1 且 `NOERROR`（`CDouble.cpp:102-106` 等），Java 抛 NullPointerException / ClassCastException。【保留：包装类跨类比较的合同已按 COMO 项目层面约定（见 android_tests_migration.md §8.1 七个包装类共同契约差异），java 抛出而这里以 CCE/NPE 以外的合同回答属既定记录，不单独改】
7. 浮点包装的 `Equals` 用 `==`（`CDouble.cpp:126`、`CFloat.cpp:126`）：Java 比位模式（NaN 等于 NaN、`+0.0` 不等于 `-0.0`），这里恰好相反。【已修：按位比较】
8. 浮点包装 `GetHashCode` 是 `static_cast<Integer>(mValue)`（`CDouble.cpp:133`、`CFloat.cpp:133`），Java 是位模式 XOR；`CLong::GetHashCode` 取低 32 位（`CLong.cpp:119`），Java 是 `(int)(value ^ (value >>> 32))`。【已修：按位哈希】
9. 浮点包装 `ToString` 用 `String::Format("%f")`（`CDouble.cpp:140`、`CFloat.cpp:140`），不是 `Double.toString` / `Float.toString`：位数、指数形式、`NaN` / `Infinity` 的拼写都不同。`IStringBuilder` / `IStringBuffer` 追加浮点同理。【已修：走 `StringUtils::ToString`】
10. `double` / `float` → 整数的收窄用 C++ `static_cast`（`CDouble.cpp:38/45/52/59`、`CFloat.cpp:38/45/52/59`）：Java 由 JLS 5.1.3 明确规定（NaN → 0、越界取类型边界），C++ 里 NaN / 越界的转换是未定义行为。【已修：`NarrowToInteger94` 按 JLS】
11. `IThread::SetName`（`Thread.cpp`）：空串也返回 `E_NULL_POINTER_EXCEPTION`，Java 只拒绝 null。【已修：空串接受】
12. `IThreadGroup::Stop` / `Suspend` / `Resume`（`ThreadGroup.cpp`）：忽略成员线程的返回值，`Resume` 永远 `NOERROR`；Java 只要有一个成员线程就会让整组抛出 UnsupportedOperationException。【保留：`stop` / `suspend` / `resume` 在 java 里已废弃，这一边保留尽力转发；自己人不一致的形状已写进注释】
13. `IThread::ParkFor` / `ParkUntil` 是实例成员（Java 的 `park` / `parkNanos` / `parkUntil` 是静态、作用于当前线程）。【保留：设计差异，cdl 注释已写明】
14. `IStackTrace::PrintStackTrace()` 是空实现（`StackTrace.cpp:44-47`），Java 写到 `System.err`。【已修（B124）】
15. `SubSequence`（`CString.cpp:58`）拒绝 `start == end`，且吞掉内层 `Substring` 的错误码（`AbstractStringBuilder.cpp:719`）：越界区间得到空串且 `NOERROR`；Java 允许空子序列、越界抛异常。【已修】
16. `DeleteCharAt` 接受 `index == length` 且什么都不做（`AbstractStringBuilder.cpp:455-470`），Java 抛 StringIndexOutOfBoundsException。【已修】
17. `Append(Array<Char>, offset, len)` 拒绝 `offset == length && len == 0`（`AbstractStringBuilder.cpp`），Java 接受。【已修】
18. `GetChars` 把字符写进调用方给的数组、不校验长度，而 CDL 把它声明为 `[out] Array<Char>&`（`AbstractStringBuilder.cpp`）。【已修复窗口校验（含目标数组长度）；cdl 声明形状保持既有合同。另：两处契约内拒绝不再写 `Logger::E`（2026-11-03，契约拒绝不进错误日志的既定规矩）】
19. `CStringBuilder(Integer)` / `CStringBuffer(Integer)` 忽略容量入参、固定按 16 申请（`CStringBuffer.cpp:34-38`）；Java 采纳容量并对负数抛 IllegalArgumentException。【已修：采纳容量】
20. `CArray`：负数长度返回 `E_ILLEGAL_ARGUMENT_EXCEPTION`（Java 是 NegativeArraySizeException），`Set` 的元素类型不符返回 `E_ILLEGAL_ARGUMENT_EXCEPTION`（Java 是 ArrayStoreException）——【保留：本库错误码域无这两个名字，模型差异】；`CStackTrace::Constructor(String)` 存入的消息没有任何成员能取回（Java 有 `getMessage`）——【已修（2026-11-03）：`IStackTrace` 新增 `GetMessage([out] String&)`，`StackTrace` 答构造时存下的那一个；没给消息的答空 String（java 答 null），判据在 `testStackTrace`。加接口方法要清掉全树的生成物（`libcore/src` 与每个测试目录的 `libcore.cpp` / `_cdlc_generated_all.*`、`system/entrypoint/libcore.cpp`）再重编】；`CRuntimePermission` 既不保留名字也不保留 actions（`BasicPermission::Constructor` 把 `""` 转给 `Permission` 并丢弃 actions）——【已修（2026-11-03）：`Permission` 存储构造时的名字、拒绝 null，`BasicPermission` 原样转交；actions 不保存与 java 的 `getActions()` 恒答空串一致，判据在 `testRuntimePermission`】。

**已确认属于设计差异、已写进注释（不算缺陷）**：包装类没有静态成员、也没有 `valueOf` 缓存；`IModifier` 暴露了 Java 未公开的 `SYNTHETIC` / `ANNOTATION` / `ENUM`；`IArrayHolder::TYPE_INTERFACE_ARRAY` 是 COMO 内部类型编码；`IAutoCloseable` 与 `io::ICloseable` 因 CDL 无接口继承而并存；`ICloneable` 声明了拷贝操作（Java 里只是标记接口）；`CStackTraceElement` 装的是 native 帧信息（index / pc / soname / symbol / 偏移 / this 指针），与 `java.lang.StackTraceElement` 同名不同内容。

### 10.5 验证方式与结果

```sh
python3 tools/cdl_comment_check.py <39 个改动文件>    # files with code changes: 0
python3 tools/libcore_inventory.py --out /tmp/inv      # 265 interfaces / 138 coclasses / 6 enums / 3160 members, anomalies 0
source build/envsetup.sh && como_linux_x64 && make libcore -j4
make testRuntime testStack testArray testMath testCharacter testString -j4
cd bin/target/como.linux.x64.rls && LD_LIBRARY_PATH=. ./testRuntime   # 6+4+14+12+8+4 = 48 个用例全过
```

- 39 个文件全部 `OK`，`files with code changes: 0`；成员总数仍是 3160、`anomalies: 0`。
- `make libcore` 通过。注意：本轮期间 `out/` 与 `bin/target/` 的产物被外部清理过一次（08:33 前后），重建时 `comort_system.a` 曾因并行竞态报一次错，重跑即通过。
- 全量 68 个 `test*` 中有 6 个失败：`testComoContext` / `testHashmapCache` / `testMempool1` / `testRPCCli` / `testRPCCli2` / `testRPCSrv`，与本轮无关（注释不进产物已由 `strings` 证实；RPC 三个用例依赖本地 `jing.servicemanager` 服务）。
- 唯一一行非注释改动：`IThread.cdl` 原先缺文件末尾换行，本轮补齐。
