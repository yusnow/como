# COMO Libcore 反射驱动测试原型（第二阶段 · 优先级 10）

State: **Current**（第一版原型：208 个 coclass × 292 个接口，全部通过；一条元数据观察）

- 对象：HEAD `64ecbd26` + 本轮修复（工作区，未提交）
- 代码：`test/bug_hunting/reflectdriven`（`testReflectDriven`），**不改 Runtime 一行**
- 判据：只问「造出来的对象欠什么」，不问具体方法的参数

---

## 1. 为什么从「对象」开始，而不是从「方法」开始

任务里设想的是「从元数据枚举方法 → 按参数类型造边界输入 → 调用 → 检查」。
第一版**没有**这么做，理由是这个项目里已经有一个更便宜、更靠得住的东西：
`IObject` 上的五问（hash 稳定、自己等于自己、不等于空、能说出自己是什么、
说自己服务的是被问的那个接口）。这五问对**每一个** coclass 都成立，不需要知道任何
方法的参数，而且手写测试里最常漏的正是它们 —— 没有人会给 `CFieldPosition` 写一个
「hash 两次是否一样」的用例。

所以第一版原型是：**走遍组件里的每一个 coclass、每一个接口，用元数据自己造对象，问这五问。**

## 2. 怎么走

```text
CoGetCoclassMetadata(CID_CInteger)            → IMetaCoclass
IMetaCoclass::GetComponent                    → IMetaComponent
IMetaComponent::GetAllCoclasses               → 208 个
  for each coclass:
      GetName / GetInterfaceNumber / GetAllInterfaces
      for each interface:
          IMetaInterface::GetInterfaceID        → iid
          IMetaCoclass::CreateObject(iid)       → object
          五问（见下）
```

`CreateObject` 只对能无参构造的 coclass 成立；构造器要参数的会被拒（**240 次拒绝**，
全部记数不记失败 —— 这一版问的是对象的形状，不是它怎么被造出来）。

## 3. 五问

| 问题 | 为什么值得问 |
|---|---|
| `IObject::Probe(object)` 非空 | 每个对象都该有对象面；没有的话任何反射调用都会走不通 |
| `GetInterfaceID(object, id)` 等于被问的 iid | 「说自己服务的是被问的那个接口」是 `Probe` 的另一半 |
| `GetHashCode` 两次相等 | 哈希不稳定会让对象在 HashSet/HashMap 里丢失 |
| `Equals(self)` 真、`Equals(nullptr)` 假且 NOERROR | 自反性与「空不是任何东西」，`nullptr` 那条曾经崩过 |
| `ToString` 答 NOERROR | 最常用的诊断入口；空实现会答 NOERROR 却不写（本树已扫过 85 处空函数体） |

## 4. 结果

```text
ReflectionDriven: 208 coclasses, 292 interfaces walked, 292 objects made,
                  240 refusals, 0 without an object face
[  PASSED  ] 2 tests.
```

- **292 个对象、五问全过**：这一层的实现是齐的，没有「某个 coclass 的 hash 不稳定」
  或者「某个对象不承认自己」这类事；
- 240 次拒绝全部来自「构造器要参数」，与对象面无关；
- 0 个对象没有对象面 —— 也就是说 `COMO_INTERFACE_IMPL_*` 那一层的登记是完整的
  （这一条曾是 B113 的形状）。

### 4.1 一条元数据观察（不是缺陷，记档）

`IClassLoader` 在本组件的元数据里**只有名字没有 id**（`GetInterfaceID` 答一个全零的
UUID）。原因是它是另一个构件声明的接口，本组件只是引用了它；`IID_IClassLoader`
本身是可用的，只有「通过元数据问 id」这一条路拿不到。

原型里把它记数并打印，不当失败：这是「导入的接口在元数据里没有 id」这一类，
数量小（1 个），而且不影响 Probe/调用。

## 4.2 第二版的第一件：调用之后，对象还欠那五问吗（已完成）

`test/bug_hunting/libcoreargs` 本来就是「按元数据造参数、在子进程里调用」的路线
（本轮两条真缺陷 B315/B316 就是它交出来的）。它原来的判据只有「子进程有没有死、
有没有挂」；现在每次调用之后，在同一个子进程里再问三问：

- 它还有对象面（`IObject::Probe` 非空）；
- `GetHashCode` 两次答得一样（调用把哈希弄乱了）；
- 它仍然等于自己。

三问任一不成立，子进程以不同的退出码结束（10/11/12），父进程把原因写进 FAULT 行：

```text
FAULT <coclass> <interface>::<method> argument <p> (<kind>) given <value>: <原因>
```

实测：**1917 个方法的全部候选调用**（每个参数各给一组边界值）跑完，0 条 FAULT ——
也就是说「调用把对象弄坏但不崩」这件事，在整组件上不存在（至少有这一组判据守着）。
aubsan 树上有界跑 250 次调用也是 0 条报告。

**判据本身也验过**：临时把检查改成「无条件失败」，同一批调用立刻刷出 FAULT 行
（`the object's hash changed while it was asked`），说明这条通路是接上的，不是空跑。

没有做的那一半（如实）：**引用计数账**。`AddRef` 的数目在调用前后变不变，不能当成
缺陷 —— 有合法路径会把对象记住（`SetObjectObserver`、缓存、注册表），要判它得先有
「这个方法会不会留住对象」的知识。留到有了 `IWeakReference` 装置之后再做。

## 5. 第二版要做什么（按收益排序）

1. **带参数的调用**：给每个 `[in]` 参数按类型造边界值（整数 0/±1/MIN/MAX、空串、
   空数组、null 接口指针），只调**不改变全局状态**的方法（排除 `System`/`Locale`
   的 setter 与静态 setDefault 一类），判据是「返回码是一个 ECode、对象仍可问、
   引用计数回到原值」。`test/bug_hunting/libcoreargs` 已经有这条路的一半（它是
   随机参数、按元数据遍历），第二版应当复用它而不是重写。
2. **调用前后问一次五问**：现在五问只在造出来之后问一次；第二版在每次调用之后
   再问一次，能抓「调用把对象弄坏了」这一类（历史上有：B253 的 Reverse 写坏、
   B257 的 Clear 之后仍能答）。
3. **引用计数的账**：用 `IWeakReference`（`IObject::SetObjectObserver`）判「Release
   之后对象真的死了」，把「漏放」变成可观察的（现在只能靠 ASan 的间接证据）。

## 6. 结论

- 这份元数据足够支撑自动化测试：208 个 coclass、292 个接口都是走出来的，
  没有一个名字是手写的；
- 但**「走一遍」能问的只有对象面**；要问行为仍然需要「参数从哪来」这一层，
  而这一层项目里已经有一半（`libcoreargs`），第二版应当接上它，而不是另起一套；
- 本轮没有找到缺陷，但把「全组件对象面一致」这件事变成了可回归的判据。
