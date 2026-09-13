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
| Interface | 252 |
| Coclass | 130 |
| Enumeration | 5 |
| 成员（方法 + 常量） | 2943 |
| 解析异常（anomalies，待逐条归类） | 1234 |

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

# 运行测试
cd /home/xilong/Android80/como/bin/target/como.linux.x64.rls
LD_LIBRARY_PATH=. ./testXXX
```

测试以 **client 模式**通过 `-metadata-so libcore.so` 生成客户端元数据，
因此“测试能通过”本身已经证明了接口 IID / 方法表在组件元数据中可被正确解析。

## 3. 缺口清单

状态：`OPEN` 未处理 / `DOING` 处理中 / `DONE` 已闭环。

### P0

| ID | 缺口 | 证据 | 影响 | 状态 |
| --- | --- | --- | --- | --- |
| G-01 | 接口常量在客户端**无法按引用使用**。cdlc 为接口常量生成 `static constexpr T X = v;`（`como/tools/cdlc/codegen/CodeGenerator.cpp:2143`），本工程未使用 C++17，`static constexpr` 成员被 ODR-use（例如 `EXPECT_EQ(IConst, v)` 绑定 const 引用）时缺少类外定义，客户端**链接失败** | 新增 `ICharacter` 时 `testCharacter` 链接报 `undefined reference to como::core::ICharacter::UPPERCASE_LETTER` 等 7 处 | FFI / ArkTS / RPC 客户端不能直接把接口常量当左值使用；元数据里有的常量在 C++ 侧不可用 | OPEN（测试已用 `EXPECT_TRUE(x == C)` 规避） |
| G-02 | `java.lang.Character` 的实现存在但**没有契约**：`libcore/src/como/core/Character.cpp`、`libcore/inc/como/core/Character.h` 只被内部（String/Formatter 等）使用，CDL 中无 `ICharacter` / `CCharacter` | 改动前 `libcore/cdl/como/` 下无 `ICharacter.cdl`，无 `coclass CCharacter` | 该能力无法经 COMO Interface 提供给 ArkTS / FFI / RPC，元数据无法表达 | **DONE（本轮）** |
| G-03 | `java.lang.Math` / `java.lang.StrictMath` 实现存在但无契约 | `libcore/inc/como/core/Math.h`、`StrictMath.h` 及对应 `.cpp` 存在；`libcore/cdl/como/core*.cdl` 中无 `coclass CMath` / `IMath` | 数值计算能力无法通过 COMO Interface 暴露 | OPEN |
| G-04 | `java.lang.ClassLoader` 实现存在但无契约 | `libcore/inc/como/core/ClassLoader.h` + `src/como/core/ClassLoader.cpp` 存在，无 CDL | 类加载能力不可跨边界使用 | OPEN |
| G-05 | `java.lang.Runtime` 有接口**无 coclass** | `libcore/cdl/como/core/IRuntime.cdl` 存在（3 个方法）；`core.cdl` / `core2.cdl` / `core3.cdl` / `core4.cdl` 中无 `coclass CRuntime`；`libcore/inc/como/core/Runtime.h` 存在 | 接口无法实例化，`Runtime.getRuntime()` 语义缺失 | OPEN |
| G-06 | 缺少类型对象 / 反射面：无 `java.lang.Class` 对应契约，`java.lang.Object` 的契约语义未显式化 | `libcore/cdl/como/core/` 下无 `IClass`、无 `IObject`（仅 `IInterface` 隐式基接口） | `Object/Type` 是 P0；缺它则 `getClass()`、类型身份、反射构造不可达 | OPEN |
| G-07 | 缺少 `java.lang.Throwable` / `Exception` / `Error` 层次契约 | `libcore/cdl/como/core/` 仅有 `Errors.cdl`（错误码常量）与 `Exceptions.cdl`，无 `IThrowable` / `IException` / `IError` | `Error / Result` 是 P0；异常对象无法作为一等公民跨边界传递 | OPEN |
| G-08 | `Character.UnicodeBlock` / `Character.Subset` 未契约化 | 本轮 `ICharacter` 只覆盖字符分类与转换；嵌套类型（`UnicodeBlock`）未纳入 | `UnicodeBlock.of()`、块枚举能力缺失 | OPEN |
| G-09 | `ICharacter` 只按**码点**建模，UTF-16 代理对相关 API（`charCount`、`toChars`、`codePointAt`）未纳入 | `libcore/cdl/como/core/ICharacter.cdl` 保留代理常量但无相关方法 | 单/多码点转换需在 `String` 层补齐 | OPEN |

### P1

| ID | 缺口 | 证据 | 影响 | 状态 |
| --- | --- | --- | --- | --- |
| G-10 | 缺少 `java.util.Objects` / `Optional` / `Collections` / `Arrays` | `libcore/cdl/como/util/` 中有集合类，无 `IObjects` / `IOptional` / `ICollections` / `IArrays` | 集合工具能力与空值语义缺失 | OPEN |
| G-11 | 缺少 `java.util.stream` / `Collectors` / `Spliterator` | `libcore/cdl/como/util/` 中无 stream 相关契约 | 声明式集合处理不可用 | OPEN |
| G-12 | 缺少 `java.nio.file`（`Path` / `Files` / `PathMatcher` 等） | `libcore/cdl/como/io/` 下只有 `IFile` / `IFileInputStream` / `channels` 等 | 现代文件 API 缺失 | OPEN |
| G-13 | `java.util.Timer` / `TimerTask`、`Scanner` 未见契约 | `libcore/cdl/como/util/` 中无对应文件 | 定时与文本扫描能力缺失 | OPEN |

### P2

| ID | 缺口 | 证据 | 影响 | 状态 |
| --- | --- | --- | --- | --- |
| G-14 | `java.net` 缺 `URLConnection` / `HttpURLConnection` / `ServerSocket` 等 | `libcore/cdl/como/net/` 现有 8 个接口 | 应用层网络能力不完整 | OPEN |
| G-15 | `java.text` 缺 `Collator` / `BreakIterator` / `Normalizer` 等 | `libcore/cdl/como/text/` 现有接口 | 本地化文本处理不完整 | OPEN |

### 非 libcore 范围（仅记录，不阻塞）

| ID | 现象 | 说明 |
| --- | --- | --- |
| G-90 | 完整 `make` 时 `samples/democomponent/component` 的 `FooBarDemo.cdl` 生成失败：`MetadataUtils : The file path is null or empty.`（cdlc 返回 255） | 样例组件加载 `comort` 元数据的环境/顺序问题，与 libcore 契约改动无关 |
| G-91 | `tools/libcore_inventory.py` 报告 1234 条 `anomalies` | 需要逐条归类：是解析器局限，还是 CDL 中确有无法归属的声明 |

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

## 5. 下一步优先级

```text
G-03  IMath / CStrictMath（java.lang.Math、java.lang.StrictMath 契约化）   ← 下一个工作单元
G-05  CRuntime（给已有的 IRuntime 补 coclass）
G-01  cdlc 常量定义修复（静态 constexpr → 提供类外定义，使常量可被引用）
G-07  IThrowable / IException / IError 层次
G-06  IClass（类型对象 / 反射）
G-04  IClassLoader 契约化
G-10  IObjects / IOptional / ICollections / IArrays
```
