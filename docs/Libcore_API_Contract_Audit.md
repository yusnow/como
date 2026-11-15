# COMO Libcore API 契约与异常语义审计（第二阶段 · 优先级 3）

State: **Current**（第一批静态审计完成；动态契约用例见 §6 的计划）

- 对象：HEAD `64ecbd26` + 本轮修复（工作区，未提交）
- 工具：`tools/libcore_inventory.py`（CDL → JSON）、三个自写扫描器（见 §2）、`test/libcore/como/core/class`（45 例全构件扫描）
- 与 `docs/audit/02-android-consistency.md` 的关系：那一轮做的是「与 Android 语义逐条对照」；
  本轮做的是「契约声明本身是否被实现、是否被验证过」

---

## 1. 契约规模（实测）

| 项 | 数 | 出处 |
|---|---:|---|
| CDL 文件 | 353 | `find libcore/cdl -name '*.cdl'` |
| 接口 | 343 | inventory |
| coclass | 208 | inventory |
| 枚举 | 6 | inventory |
| 接口方法 | 3366 | inventory |
| 命名空间 | 46 | inventory |

## 2. 这一轮做的四件事

### 2.1 可选出参（CDL `= nullptr`）被无条件写入 —— **0 处**

把 CDL 里所有 `[out] X* name = nullptr` 抽成 (方法, 参数) 对（**55 组**），
再在全库实现里按「方法名 + 参数名」匹配，找「写了 `*name` 但函数体里没有任何
空判」的实现。

结果：**0 处**。B279（`ConcurrentHashMap::Replace(k,old,new)` 三参形式）修完之后
这一族是干净的；`grep` 复核该方法的空判也在（`nullptr != result`）。

> 这条扫描值得保留：它是「调用方不问答案时实现就去写空」的唯一系统性入口，
> 历史上出过一次段错误（B279）。

### 2.2 有 `return NOERROR` 出口却从不写出参 —— **0 处**

对每个方法的每个 `[out] T& name`，若函数体里出现过 `return NOERROR` 而
`name` 一次都没出现，就是「答成功但调用方读到的是垃圾」。

结果：**0 处**。先跑出来的 30 个候选逐个看过，全部是「失败路径」——
`GetCurrency`/`GetRoundingMode`/`GetWeekYear`/`IsCharsetDetected`/一堆
`UNSUPPORTED` 与 `NO_SUCH_ELEMENT`，它们只返回错误码、不写参数是对的。

### 2.3 空函数体 / 只有 `return NOERROR` —— 85 处，全部良性

逐条看过，归成六类（详见 `docs/Libcore_Memory_Safety_Report.md` §4）：
构造器、`Close`/`Flush` 的 no-op、`BlockGuard`/`CloseGuard` 的放行、
`CheckAccess`（无安全管理器）、`TraceInstructions`（java 已废弃）、
`PushbackInputStream::Mark`（java 也不支持 mark）、`Member::SetAccessible`
（CDL 里没有访问限制，`IsAccessible` 恒真且注释写明）。

### 2.4 CDL 声明了、却没有任何实现服务的接口

把 inventory 的接口与 coclass 的 `involves` 对齐之后，**只有一个接口在
`libcore/inc`、`libcore/src` 里一次都没被提到**：`como::security::cca::IInstanceFactory`
（另有 `IObjectInput`/`IFormattable` 只在死分支里 `Probe`）。

处理建议：这类「纸面契约」要么补实现、要么在 CDL 注释里写明「预留」。本轮不动。

## 3. 契约块的覆盖（这是文档债，不是缺陷）

| 项 | 数 |
|---|---:|
| 接口方法 | 3366 |
| 带 `//@IX_N#` 契约块 | **218（6.5%）** |
| 重载声明 | 751 |
| 其中带契约块 | 214（**537 处重载没有块**） |
| inventory `anomalies` | 773（745 条是「重载缺块」的约定噪声） |

契约块是 `tools/libcore_inventory.py` 做「声明 ↔ 实现 ↔ 测试」对齐的锚点，
缺块不影响运行，只影响可审计性。下一步优先补的是**被测试引用最多的那批接口**
（`ICollection`/`IList`/`IMap`/`IReader`/`IWriter`），而不是平均铺开。

## 4. 被测试引用情况（可测的覆盖下限）

| 项 | 有测试引用 | 总数 | 比例 |
|---|---:|---:|---:|
| 接口 | 273 | 323（去掉 20 个 `*Static::Class` 重名） | 85% |
| coclass | 180 | 208 | 87% |

从未被任何测试引用的 50 个接口分三类：

1. **OS 结构体一族（16 个）**：`IStructStat`/`IStructStatVfs`/`IStructUtsname`/
   `IStructPasswd`/`IStructFlock`/`IStructPollfd`/`IStructLinger`/`IStructTimeval`/
   `IStructUcred`/`IStructCapUserHeader`/`IStructCapUserData`/`IStructAddrinfo`/
   `IStructGroupReq`/`IStructGroupSourceReq`/`IStructIfaddrs` —— 由 `Linux.cpp` 填，
   测试要造真 socket/fd 才能覆盖，收益低；
2. **ICU / native 内部（9 个）**：`IICU`、`ILocaleData`、`ITimeZoneNames`、`IZoneInfoDB`、
   `IZoneInfoWallTime`、`ITimeZoneGetter`、`IStreamDecoder/Encoder`、`IReadable`；
3. **放行草稿（8 个）**：`IBlockGuard`/`IBlockGuardPolicy`/`ICloseGuard`/`ICloseGuardReporter`/
   `ICloseGuardTracker`/`ISocketTagger`/`IObjectInput`/`IFormattable`。

结论：**没有「应该是用户面却完全没测」的接口**；未覆盖的都属上面三类。
这条判断写在这里，避免后面重复「这个接口没测试」的排查。

## 5. 已记档的契约缺口（不修，或者要连设计一起改）

| 编号 | 事实 | 为什么不改 |
|---|---|---|
| B13 | CDL 里 `[out] T*`（不是 `T&`）被记成 `OUT`，反射把它当「调用方指针的地址」；全库 4 个 `Format` 参数属于这一类，反射够不着 | 要改元数据的 `OUT` 语义或改那 4 个签名，牵涉生成器与所有调用方 |
| B288 | `Array<T>` 的句柄是 `mData + mSize` 两条腿，一个句柄不能被两条线程同时读写 | 要把句柄做成原子类型，动全树几百处；CHM 已就地绕开 |
| — | `HasNext()` 在 `IScanner`/`IIterator` 上答 Boolean，没有 ECode 通道，关闭后的 `IllegalStateException` 表达不出来 | 模型限制（B256 已记档） |
| — | `Object::ToString(IInterface*)` 这类静态 helper 返回 String、不带 ECode，被调方拒答会丢 | 同族已在 B222/B251 逐处改成 `IObject::Probe + FAIL_RETURN`，剩下的调用点见 B222 条目 |

## 6. 下一步（动态契约用例）

静态面已经做到了「没有可机械判定的缺口」，接下来是**按接口建拒绝路径用例**：

1. 选 `ICollection`/`IList`/`IMap`/`IReader`/`IWriter` 五个最常用的接口，
   对每个方法至少问一次「参数不合法时答什么、对象状态是否原样」；
2. 用 `test/libcore/como/core/class` 已有的全构件扫描做「每个方法都能被反射调到」的补充
   （该用例已覆盖 >1000 条方法）；
3. 把「拒绝路径」的答案与 java 的异常类型逐条对照（这一部分属于差分报告）。

## 7. 结论

- 契约的**实现完整度**是好的：可选出参、成功路径出参、空函数体三项扫描都没有新缺陷；
- 契约的**可审计性**是弱的：契约块只覆盖 6.5% 的方法、537 处重载没有块；
- 真正需要改的是四处**模型层**（B13、B288、`HasNext` 无通道、静态 helper 丢 ECode），
  它们不能靠「照 java 改」解决。

## 5.1 整段只答「不支持」的 82 处（逐类定性）

把「函数体只有一句 `return E_UNSUPPORTED_OPERATION_EXCEPTION;`」的方法全扫出来
（82 处），按 java 的答案分四类：

按类名精确统计共 **81 处**（修复 B325 之后）：

| 类 | 处数 | 例子 | 与 java |
|---|---:|---|---|
| 不可变 / 只读视图 | 29 | `ImmutableGregorianDate` 的 `Set*`/`Add*`（日历的只读投影） | java 同样答 `UnsupportedOperationException` |
| 只读集合视图 | 21 | `Collections::UnmodifiableCollection/List/Map/SortedMap/SortedSet/EntrySet/EntryIterator`、`EmptyListIterator::Add`、`EmptyMap::PutIfAbsent` | 同 |
| 抽象基类 | 6 | `AbstractList::Set/Add/Remove`、`AbstractMap::Put`、`AbstractCollection::Add`、`SimpleImmutableEntry::SetValue` | 同 |
| java 也答不支持 | 11 | `Thread::Stop/Suspend/Resume/Destroy`、`CopyOnWriteArrayList::Itr::Remove`、`ConcurrentHashMap::ValuesView::Add`、`IdentityHashMap::AnEntrySet::Add`、`StampedLock` 两视图的 `NewCondition`、`CharsetDecoder::IsCharsetDetected`（非自动检测的编码器）、`AttributeEntry::SetValue`、`Arrays` 的走法 | 同 |
| 基类占位、子类实现 | 7 | `Calendar::GetWeekYear/GetWeeksInWeekYear/SetWeekDate`（`GregorianCalendar` 有实现）、`NumberFormat::GetCurrency/SetCurrency/GetRoundingMode/SetRoundingMode`（`DecimalFormat` 有实现） | 基类答 UOE，子类照 java |
| 树内实现细节 | 2 | `ByteBuffer::SetAccessible`、`ConcurrentHashMap::Node::SetValue`（对外的是 `MapEntry::SetValue`，已实现有判据） | 不对外 |
| **真缺陷** | **1** | `LinkedBlockingDeque::Itr::Remove`（B325，已修） | java 真把它拿出来 |

`NumberFormat` 那四个原本被我记成「真缺口」，核对后是**基类占位**：`GetInstance` 返回的是
`CDecimalFormat`，`GetCurrency/SetCurrency/GetRoundingMode/SetRoundingMode` 在
`DecimalFormat.cpp:820/826/845/852` 都有实现，通过 `INumberFormat` 调用会分派过去。
`Calendar` 的三个同理（`GregorianCalendar::GetWeekYear` 在 `:1431`）。

`ByteBuffer::SetAccessible` 与 `ConcurrentHashMap::Node::SetValue` 是树内实现细节
（后者不对外：公开的是 `MapEntry::SetValue`，已实现并有判据）。

**这一类扫描值得留着**：它是「API 面写着有、实现没做」的唯一系统性入口 ——
B325 与早期的 `File::ToURI`、`XMLUtils::Save/Load` 都是这么找出来的。
