# COMO Libcore 缺陷模式知识库（第二阶段 · 优先级 9）

State: **Current**（第一批：六族 + 三族的可执行检索；本轮按它扫出一族并修掉 42 处）

- 用途：把 B1–B322 与 `docs/audit/06` 的归纳变成**可检索的**东西 ——
  症状 → 代码形态 → 检索命令 → 判据 → 已知例子
- 纪律：模式只用来**找候选**，每一处候选仍要按「先想这一处有没有可观察差别」判断；
  历史上至少五个批次把等价变异当成「用例没写够」

---

## 族 1：回答被丢弃（ECode 没人看）

**症状**：操作失败、对象没变，但调用方拿到成功；或者读到未初始化的值。

**代码形态**

```cpp
// 逗号取回答（最常见）：调用能不能失败都不管
if (Buffer::GetPosition(pos), pos > 0) { ... }
Boolean hasNext;
if (GetNext(hasNext), !hasNext) { ... }     // GetNext 拒答时 hasNext 是未初始化的

// 直接丢返回值
list->Set(i, obj, nullptr);
Object::ToString(peer);                     // 静态 helper 不带 ECode
```

**检索**（本轮用的两个脚本都做过，脚本在 `/home/xilong/hd8t/tmp` 与本仓库 probes 里）

```bash
# 找 if/while 里的逗号取回答，并排除「本来就不会失败」的纯查询
python3 - <<'PY'   # 见本轮记录：45 处候选，42 处局部变量未初始化
PY
```

**判据形态**：让被调方拒答（桩对象 / 桩列表），断言调用方交回同一个拒答，且对象状态不变。

**已知例子**：B194（HashMap::Put 丢 Add 的回答）、B198、B222（Object::ToString 吞拒答）、
B242（ArrayList::AddAll）、B251、B253（Collections::Reverse）、B254、**B322（本轮：42 处）**。

**本轮的结果**：按「if/while 里逗号 + 局部变量未初始化」扫出 42 处，全部初始化成安全值
（`false` / `0`）；另外在 `JapaneseImperialCalendar::InternalGetEra` 的
`return (IsSet(ERA, set), set) ? ... : ...` 里找到同族的表达式写法一处。
**行为只在被调方拒答时改变**（原来读的是未初始化的值），全套回归 0 失败。

## 族 2：该拒绝的没拒绝

**症状**：null、负长度、越界窗口、非法枚举被当作正常输入，答成功。

**代码形态**：入口没有 `nullptr == x` / `len < 0` / `off > total` 的判断；
或者有判断但顺序错了（先看空，后看越界 —— 而 java 是反过来）。

**检索**：按「同名方法族」横向比对最快 —— 同一个接口的十来个实现里，
总有一两处少写一句（B280→B282→B283 就是这么串出来的）。

**判据形态**：每个入口至少一条「拒绝路径」断言，且断言「什么都没写」。

**已知例子**：B280、B282、B283、B289、B316、B311（`ExecutorService` 的 null）。

## 族 3：窗口与边界算错

**症状**：差一位、溢出、终点含不含弄反。

**代码形态**

```cpp
if (offset + length > size)            // 和会溢出，应写 length > size - offset
for (Integer i = 0; i <= size; i++)    // 多走一步
if ((i >= start) && (i <= end))        // 终点含不含与 java 相反
```

**检索**：`grep -rn "offset + .* >\|length + .* >\|<= size;" libcore/src`

**判据形态**：边界表（0 / 1 / size-1 / size / size+1），两个方向都写。

**已知例子**：B280、B300（FieldPosition 的 `index + 1`）、B315（`capacity + 7` 在 int 上回绕）。

## 族 4：并发下的「两步读」

**症状**：概率性 UAF / 丢失更新 / 读到半截状态。

**代码形态**

```cpp
// 指针与长度分两次读
Array<Node*> tab = mTable;       // 之后有人换了表
Integer n = tab.length;          // 读的是另一张表的长度

// 先读裸指针再 AddRef
Node* p = mHead;
p->AddRef();                     // 这中间 p 可能已经被放掉
```

**检索**：`grep -rn "VOLATILE_GET\|mTable\b" libcore/src/como/util/concurrent/`

**判据形态**：只靠 soak（`comoConcurrentSoak`，判据 `lost from maps`）与 ASan；
单线程用例看不见。

**已知例子**：B276（CHM 槽位先写后加引用）、B287（扩容跨桶）、B59（未闭环）、B288（Array 句柄）。

## 族 5：Java 语义没搬全

**症状**：答案看起来对，但类型、字符集合、哈希、异常种类与 java 不同。

**代码形态**

```cpp
String::ValueOf((Char)someInteger)   // 把码点当数字用
snprintf("%f", d)                    // java 的 Double.toString 不是 printf
hash = hash * 31 + c                 // 64 位不回绕，java 是 32 位回绕
```

**检索**：`grep -rn "String::ValueOf((Char)\|%f\"" libcore/src`

**判据形态**：真值表（`probes/` 里生成）。**注意**：Android 换过实现的类
（`java.nio.charset` 一族、`DecimalFormat` 的 ICU 后端）必须取 Android 源码当参考 ——
本轮就差点把「与 Android 一致」改成「与桌面 JDK 一致」（见差分报告 §5）。

**已知例子**：B246、B263、B273、B300、B318、B320。

## 族 5.1：API 面写着有，实现整段只答「不支持」

**症状**：调用方按文档用某个方法，拿到 `E_UNSUPPORTED_OPERATION_EXCEPTION`。

**代码形态**

```cpp
ECode Xxx::Something(...)
{
    return E_UNSUPPORTED_OPERATION_EXCEPTION;   // 整段就这一句
}
```

**检索**（本轮用的）：把 `libcore/src` 里「函数体只有这一句 return」的方法全扫出来
（82 处），再逐个问「java 这里答什么」。

**判据形态**：按 java 的答案写一条真值用例；java 也答不支持的那些用一个表列着，不要
逐个补用例。

**已知例子**：`LinkedBlockingDeque::Itr::Remove`（B325，java 真拿出来）、
`File::ToURI`/`ToURL`、`XMLUtils::Save`/`Load`（更早两批）。

**纪律**：82 处里只有 1 处是真缺陷、4 处是真缺口、其余 77 处 java 也答不支持 ——
**不要按「有就补」的直觉改**，先问 java。

## 族 5.2：分配失败（OOM）在这棵树里是致命的

**症状**：注入分配失败后进程 abort（`terminate called after throwing 'std::bad_alloc'`）
或更糟（SIGFPE），而不是答回 `E_OUT_OF_MEMORY_ERROR`。

**代码形态**（**不是缺陷，是既定语义**）

```cpp
AutoPtr<Node> n = new Node(...);
if (nullptr == n)              // 走不到：new 失败时抛出，而树用 -fno-exceptions 编译
    return E_OUT_OF_MEMORY_ERROR;
```

**检索**：`grep -rn "return E_OUT_OF_MEMORY_ERROR" libcore/src`（498 处），其中 `new` 后面的
那 271 处是死的；`Array`/`SharedBuffer` 的失败返回是活的。

**判据形态**：注入分配失败（`LD_PRELOAD` 失败器）看是 abort 还是干净拒答。
**纪律**：不要把「`new` 后判空」当成需要补的缺陷 —— 全树 1031 个 `new` 只有 271 个判空，
全铺 `nothrow` 会让 760 个未判空的点变成空指针解引用，比 abort 更糟（见故障注入报告 §5.6）。

## 族 6：生成物与构建面

**症状**：改了 `.cdl` 但测试拿的是旧生成物；公共头没 COPY；优化级说了不算。

**代码形态**：`CMakeLists` 里 `GENERATED_SOURCES` 只列 `libcore.cpp`；
`COPY(...)` 漏一个头；工具链文件与 `CMAKE_*_FLAGS_<CONFIG>` 重复写同一个选项。

**检索**：`grep -rn "CMAKE_CXX_FLAGS" build/*.cmake`、比对 `flags.make` 与源码时间戳。

**判据形态**：改完 `.cdl` 后把生成物删掉重编，产物里的 `COCLASS_ID` 逐字相同。

**已知例子**：B241、B270、B278、**B319（本轮：-Os 被 -O3 覆盖）**。

---

## 本轮按知识库做的三件事

1. **族 1 全扫**：42 处「局部变量未初始化 + 逗号取回答」，全部初始化（B322）；
   另有 1 处表达式写法（`return (IsSet(...), set) ? ...`）同族修掉。
2. **族 3 抽查**：`offset + length > ...` 这种会溢出的写法，在 `libcore/src` 里
   **0 处**（检索命令见族 3）—— B280 之后这一族已经清干净了，包括
   `StreamEncoder`/`StringReader`/`BufferedReader`/`OutputStream` 那一批。
3. **族 6 实测**：`flags.make` 里两个 `-O` 并存（B319），改成一处。

## 怎么用这份知识库

- 每接一个新模块，先按六族各跑一遍检索（十分钟），候选按「有没有可观察差别」筛；
- 修一处时**横向看同族**（同一个接口的其它实现、同一族的其它入口）—— 历史上的
  重复缺陷几乎都是这么漏的；
- 新发现的缺陷按这六族归档，族里放不下就是第七族的开始。
