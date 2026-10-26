# reflection.md —— 元数据与反射

State: **Current**（含一处「历史理解 vs 当前代码」的差异，见 §6，Status: Needs confirmation）

---

## 1. 对象与入口

```text
Component（cdlc 生成的字节，随 .so 走）
   └─ CMetaComponent      IMetaComponent：按名字/索引拿 Coclass、Interface、Enumeration、Constant
        ├─ CMetaCoclass   IMetaCoclass： coclass 实现了哪些 interface、怎么 CreateObject
        │    └─ CMetaConstructor / CMetaConstant
        ├─ CMetaInterface IMetaInterface：这个接口有哪些 Method、Constant
        │    └─ CMetaMethod     方法签名 → CreateArgumentList、GetParameterNumber…
        │         └─ CMetaParameter（含 IOAttribute / TypeKind / TypeModification）
        │              └─ CMetaType / CMetaValue
        └─ CMetaEnumeration / CMetaEnumerator
```

公共入口：`comoobjapi.h` 的 `CoGetComponentMetadataWithPath` / `CoGetCoclassMetadata` …，
以及 `comoreflapi.h` 的 `IMeta*` 系列。实现在 `como/runtime/reflection/`（`CMeta*.cpp`，`reflection.cpp`）。

**索引语义**（这一段决定了你怎么给代理/桩排序）：

```text
Invariant:  所有的方法/参数都靠「索引」指认；interface 的方法是它在 IMetaInterface::GetMethod() 里的次序，
            coclass 的接口是它在 IMetaCoclass::GetAllInterfaces() 里的次序。
Violation:  用名字做运行时匹配。
Reason:     跨进程调用的包里带的是 interfaceIndex / methodIndex（整数），
            「Interface indexes are the order of GetAllInterfaces() and method indexes the order of GetMethod()」。
```

```text
Invariant:  每个接口的方法表前四个是 IInterface 自己那四个（AddRef/Release/Probe/GetInterfaceID），
            调用方拿到的 index 从它们之后算起 → 到元数据里要 + 4（methodIndex + 4）。
Violation:  直接拿调用方的 index 去问元数据（差了四个，调到别人身上去）。
Reason:     代码里的注释原话：“four methods every interface starts with come before the ones of the interface itself”。
详见 design-decisions §18。
```

## 2. 惰性构建：唯一正确的模式

```cpp
// CMetaMethod::BuildAllParameters（CMetaConstructor / CMetaEnumeration 同）
if (! mParametersBuilt.load(std::memory_order_acquire)) {
    Mutex::AutoLock lock(mParametersLock);
    if (! mParametersBuilt.load(std::memory_order_relaxed)) {
        for (…最后一个槽…) { … }
        // 最后一个槽填完才写！
        mParametersBuilt.store(true, std::memory_order_release);
    }
}
```

> **Invariant**
>
> ```text
> Invariant:  「列表已建好」必须是一个独立的标志位，它与列表内容本身是两个东西。
> Violation:  用「第 0 个槽是否非空」当标志（早先的模式），且第一个检查在锁之外。
> Reason:     槽 0 是最先被填的那个：别的线程在它之后 Lock 之前，可能进入该处看到槽 0 已有值 →
>             跳过加锁，拿着还空着一半的 mParameters 去用 → CProxy 里 param->GetType() 解引用空指针 → SEGV。
> ```

还差一半：`BuildAllParameters` 必须另外判 `nullptr != mMetadata`。

```text
Invariant:  como::IInterface 的四个方法是 CMetaComponent::BuildIInterface() 手工造的：mMetadata 为空、槽位已填好。
Violation:  只判 mParametersBuilt 就去读 mMetadata->mParameterNumber。
Reason:     与 CMetaInterface::BuildAllMethods 里那个 if (nullptr != mMetadata) 是同一个道理。
```

**触发构建的方法 vs 不触发的**（写测试时常用）：

* 触发：`GetOutArgumentsNumber` / `CreateArgumentList`
* 不触发：`GetParameterNumber`
* 真正去读槽位：`CreateArgumentList`

## 3. `CArgumentList` —— 参数清单

一份清单就是一次调用的入参/出参容器（`IArgumentList`）。要点：

* `ParameterInfo` 数组是**只读共享**的（`SharedParameterInfos`，`std::atomic` 引用计数）：方法元数据不变，不需要每次调用拷一份。
* 造清单有两处优化：**模型池**（`ArgumentListModelPool`，提交 `2cf5c84a`）+ 热路径免锁 double-checked（`mArgListMemoryPublished`）。
  模型的历史演变值得记住：

```text
Deprecated:  CMetaMethod / CMetaConstructor 各留一份清单当模型，所有调用者共用。
             约定「没人往模型上写」，但没写在任何地方；而且每次调用都要在这一份上做一加一减
             → 24 个调用者同时来时那个引用计数就是它们互相等的东西。
Current:     取出—归还的模型池；借出期间没有别人会拿到同一份，所以「它可以被写」不再要小心。
             取不到就自己造一个（池最后长到「曾经同时来过多少调用者」那么大就不再长）。
             上次借的那份记在线程自己那里（连同是向谁借的一起记，因为一个池可能先走）。
             槽之间隔开一条缓存行。
```

* 24 线程下「每次新造清单」的成本：120 ns → 56-64 ns（15.6~17.9M calls/s）。

## 4. `IOAttribute` / `TypeKind` 的取值（写用例时要用）

```cpp
enum class IOAttribute { UNKNOWN = 0, IN = 1, OUT = 2, IN_OUT = 3, OUT_CALLEE = 4 };
```

**Invariant**

```text
Invariant:   OUT / OUT_CALLEE 的参数的地址是「被调用方自己的地方」，值写在回答包里交回来。
Violation:   把 OUT 当成调用方填写的输入。
Reason:      Proxy 侧在读回结果时按这个属性决定要不要回填。
```

**写用例时会撞上的几件事实**（都是量出来的，不是从签名读出来的）

```text
1. [out, callee] 与 [out] 是同一个方向，只是内存不由调用者管、而由被调用者管：清单的
   Set*OutputArgumentOf 与 Assign*OutputArgumentOf 现在对它一视同仁（Array 与标量都一样，
   34 处检查合到 ArgumentComesOut 一处）。区别在「谁最后拿着那块内存」——stub 只取一个地址
   宽的槽、清零、把**槽的地址**交给被调方（UnmarshalArguments：GetOutParamBuffer(iOutParam++)
   之后写进去），被调方 `*x = new Array<T>(...)` 把地址写进槽里；写回答包时写的是槽里的那个
   地址、不是值，且什么都不放（CStub.cpp MarshalResults）；CProxy.cpp 读回时把地址写进调用者
   给的那个「指针的指针」。所以 [out, callee] 的参数比 [out] 多一级指针：CDL 里写 `Array<T>*`，
   生成出来是 `Array<T>**`（cdlc EmitType 对 OUT|CALLEE 多 append 一个 `*`）。libcore 里 107
   处这样的声明、216 处实现签名**已经**跟着改完（被调方 `*x = new Array<T>(...)`，调用方
   `if (nullptr != xHeld) { x = *xHeld; delete xHeld; }`）。**两半必须一起落地**：只改运行时、
   生成码还是一颗星时，被调方会把整个 Array 写进 8 字节的槽（实测 Asan heap-buffer-overflow，
   见 B18）。两颗星之后的两处坑：拷贝/释放不能写在 `return` 之后（走不到，那块内存没人接管）；
   取元素要 `(**x)[i]` —— `(*x)[i]` 里的 `*x` 是 `Array<T>*`，下标是对整个数组对象赋值。
   写进槽里用的是新增的 `CArgumentList::SetOutputArgumentAddress`（不按 kind 校验），不是那
   17 个 `SetOutputArgumentOf*`：出参的槽不管什么 kind 都是一个地址宽（InitParameterInfo 给
   出参一律 8 字节、8 对齐），放进去的又永远是地址而不是那个 kind 的值，所以 kind 在这里没有
   话说 —— 反过来用那 17 个会答 `E_TYPE_MISMATCH_EXCEPTION`（给 Array 用 SetOutputArgumentOf
   Integer 就是这样），而 Triple 干脆一个 setter 都没有（接口里 17 个 kind，没有 Triple）。
   因此 [out, callee] 对 kind 一概不拒：Triple、HANDLE 与其余一样合法（[out] / [in, out] 仍按
   kind 走，因为那里写/读的是值本身）。
2. CDL 里写成 [out] T* 的参数（「交进去让被调方写」）记成 OUT，于是交的是调用方变量的地址；
   而它的 C++ 就是那个指针本身 —— 够不着，见 known-issues.md B13。
3. IMetaConstructor::GetParameterNumber 把「回答用的 interface」和「放回答的地方」也数进去了：
   签名只有一个 Array<Char> 的构造函数，它答 3（末尾两个恒为 InterfaceID 与 Interface）。
4. 不是 COMO 起的线程没有 NativeThread，碰上监视器就是空指针（known-issues.md B14）。
5. 出参的「地址」不被校验（B15，已修）：17 个 SetOutputArgumentOf* 只问下标/kind/方向，
   不问 addr 是不是 0。出参的地址就是被调方写答案的地方，交 0 等于让它往没有的地方写。
   写用例时想造「方法写了不该写的地方」，这是最短的一条路。
6. IInterface 的四个方法是 CMetaComponent::BuildIInterface() 手工造的、mMetadata 为 null：
   凡是「建参数时从元数据里数出来」的东西（出参个数 mHasOutArguments 就是）对它们都不成立
   ——已修了 GetInterfaceID 那一处（B16），其余同类写用例时别假设它们与元数据一致。
7. libcore 的文本类（AbstractStringBuilder）「自述的长度」与「字节里真有的字符」可以不一致：
   SetLength(n) 补的是 NUL，NUL 又是走查的终止条件。凡是按 mCount 走查的方法（Delete /
   Substring / Replace / Insert …）都要问一句「走查找没找到它要找的那个位置」（B17，已修）。
8. 构造器与方法的区别只在名字那一栏：一个 coclass 的每一个构造器都叫 constructor，把它们
   彼此分开的只有**签名**（`IMetaConstructor::GetSignature`，形如 `()E`、`(T)E`、`(I)E`，
   不含第 3 条那两个恒有的参数）。所以 IClass 上有两问：按参数类型问的
   `GetConstructor(Array<IClass*>)` 与按签名问的 `GetConstructor(String signature)`；后者是
   问得出，也读得回来：`IMethod::GetSignature` 与 `IConstructor::GetSignature` 各自问自己那份
   元数据，所以「读出来的签名」拿去问「按签名的那一问」必然回到同一个方法/构造器。
   唯一不依赖「把参数类型解析成类对象」的那一问，跨构件类型的参数也能问得到。
   而**不声明构造函数的 coclass 有缺省的无参数构造**（仓库里 21 个，如 CSystem/CMath/
   CCharacter）：它唯一的一张脸就是类对象自己的 CreateObject，报出来是 1 个构造器、
   签名 `()E`、`IsDefault` 为真 —— B128 之前这里把 AttachMetadata/GetMetadata/CreateObject
   三个都报成构造器。
```

相关检查：`CheckArrayElementKind`（comorpc.h/.cpp，见 `rpc.md`）。

## 5. 怎样在进程里对反射做混淆/边界测试（可复用套路）

```text
1. CoGetComponentMetadataWithPath("libcore.so") 拿到 IMetaComponent
2. GetAllCoclasses → GetAllMethods → 只收「参数数 ≥ 2」的方法
   （只有一个参数的方法没有「第二个空槽」可撞，压不到 §2 那个 bug）
3. 撞刁钻的时机（这里是真正能把它打出来的地方）：
   · 错峰到达：第 t 条线程在栅栏放行后再忙等 t*600 ns。8 条线程同时到会全部看到标志未建→全部排队→永远撞不到那个窗口
   · 判据不要看崩溃：记下「这个方法在这一趟被拒了几次」，跑完单线程再问一次，
     「并发被拒、单线程却答得上」的才算（libcore 里有 24 个方法本来就无法建清单，断言 failed==0 会 100% 假红）
```

出处：`test/bug_hunting/reflect` 的 `ReflectConcurrent.ParametersAskedForTheFirstTimeByManyThreadsAtOnce`。

## 6. 文档 / 历史理解 vs 当前代码

### `CMetaMethod::mHotCode`：被回滚了一次，原因不明

```text
Documentation / historical understanding:
    2026-09-27 的结论是「mHotCode 已改成 std::atomic<Integer>，relaxed 读写」，
    依据是提交 fa957f92（ThreadSanitizer 前后对照：少了 CStub.cpp 那条 data race）。

Current implementation:
    como/runtime/reflection/CMetaMethod.h:123 → `Integer mHotCode;`（普通 int）。
    写点没变：CStub.cpp:1054 在一次调用成功之后写 1；CStub.cpp:85 把方法的值继承给本次的清单。

Difference:
    提交 fa957f92 改成 std::atomic<Integer> 之后 11 分钟，被 32f65ec0 原样 revert，
    回滚提交没有写任何理由；之后只有 2cf5c84a（模型池）碰过附近的代码。
    因此「几条线程同时写同一个 Integer」在形式上的数据竞争仍然存在于当前代码。

Status:
    Needs confirmation —— 不知道这次回滚是因为编译/ABI/他处冲突，还是只是临时撤回。
    若要再动它，先按 fa957f92 的方法复现一次 TSan 对照，并确认它没有破环别的东西。
```

**语义（与原子与否无关，必须守住）**：

```text
Invariant:  热度属于「方法」，不属于某一次调用、某一份清单。
            它跳过的是三项检查（index 越界 / TypeKind / IOAttribute），三者的答案都只来自方法自己的元数据。
Violation:  把它写在本次请求的清单上、用完即弃（曾经这么改过，已撤回：804d6e56）。
Reason:     那等于让之后每一个调用方永远从头问起。
边界:       热度由 stub 自己填的那份清单继承（CStub.cpp:85）；CreateArgumentList 交给普通调用方的清单仍从 0 开始问。
守护用例:   test/bug_hunting/reflect 的 ReflectHot.WhatACallOverRPCLeavesBehindForTheNextCaller
```

## 7. 相关提交索引

| 提交 | 内容 |
|---|---|
| `da83fd5e` `5256cf78` | 惰性构建的双重检查 / 无元数据的方法不再解引用空指针 |
| `fb9d0756` | 建清单失败时把成员交回去，不去 delete 它们 |
| `63559a3d` `42394c9f` | 元数据里「第几个」这类的数字，先问它指的是不是真有的那个 |
| `2cf5c84a` | 模型池（见 §3） |
| `fa957f92` → `32f65ec0` | 热标记原子化 → 回滚（见 §6） |
