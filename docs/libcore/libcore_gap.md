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

### P1

| ID | 缺口 | 证据 | 影响 | 状态 |
| --- | --- | --- | --- | --- |
| G-10 | 缺少 `java.util.Objects` / `Optional` / `Collections` / `Arrays` | `libcore/cdl/como/util/` 中有集合类，无 `IObjects` / `IOptional` / `ICollections` / `IArrays` | 集合工具能力与空值语义缺失 | OPEN |
| G-11 | 缺少 `java.util.stream` / `Collectors` / `Spliterator` | `libcore/cdl/como/util/` 中无 stream 相关契约 | 声明式集合处理不可用 | OPEN |
| G-12 | 缺少 `java.nio.file`（`Path` / `Files` / `PathMatcher` 等） | `libcore/cdl/como/io/` 下只有 `IFile` / `IFileInputStream` / `channels` 等 | 现代文件 API 缺失 | OPEN |
| G-13 | `java.util.Timer` / `TimerTask`、`Scanner` 未见契约 | `libcore/cdl/como/util/` 中无对应文件 | 定时与文本扫描能力缺失 | OPEN |
| G-16 | `java.lang.StrictMath` 未契约化 | `libcore/inc/como/core/StrictMath.h` 只接出 `Log` / `Sqrt` 两个入口；`IMath` 已闭环，但“严格可重现”的 fdlibm 语义没有独立契约 | 依赖严格浮点结果的调用方无契约可用 | OPEN |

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
```
