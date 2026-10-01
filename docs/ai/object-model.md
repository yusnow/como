# object-model.md —— 对象模型：身份、引用、分配

State: **Current**。

---

## 1. `IInterface` 的四个成员

```cpp
interface IInterface {
    virtual Integer AddRef(HANDLE id = 0) = 0;
    virtual Integer Release(HANDLE id = 0) = 0;
    virtual IInterface* Probe(const InterfaceID& iid) = 0;
    virtual ECode GetInterfaceID(IInterface* object, InterfaceID& iid) = 0;
};
```

* **`id` 不是 owner 身份**，它是给调试/引用追踪用的标记（`DEBUG_REFS`），运行时语义不依赖它。
* **`Probe` 是唯一的「转成别的接口」的手段**，没有 `dynamic_cast` 的公共用法。

> **Invariant**
>
> ```text
> Invariant:  每个接口的静态 Probe 在 nullptr 上返回 nullptr（生成代码里每个都写了这个判空）。
> Violation:  自己写一个不判空的 Probe helper。
> Reason:     这是全树一致的行为，很多调用点依赖它。
> ```

> **Invariant**
>
> ```text
> Invariant:  同一个对象上的 Probe(IID_IInterface) 必须拿到同一个指针 —— 对象身份就是靠它比的
>             （IInterface::Equals 的实现就是 IInterface::Probe(a) == IInterface::Probe(b)）。
> Violation:  Probe(IID_IInterface) 每次返回不同地址 / 返回 this（未经调整）。
> Reason:     否则同一个对象的两个不同接口指针会被判成两个不同对象。
> ```

**Object → RefBase 的换算**（孵化器这类东西要看这一条）：

```cpp
void* Object::IntfToRefBasePtr(IInterface* intf) {
    RefBase* refBase = (RefBase*)(Object*)(IObject::Probe(intf));   // 不是简单的指针平移
    return (void*)refBase;
}
```

## 2. 两套引用计数

| | `RefBase` | `LightRefBase` |
|---|---|---|
| 实现 | 内部 `WeakRefImpl`，强+弱两个计数 | 一个 `std::atomic<Integer> mCount` |
| weak | 支持（`CreateWeak` / `AttemptIncStrong`） | 不支持 |
| 生命周期回调 | `OnFirstRef` / `OnLastStrongRef` / `OnLastWeakRef` | 无 |
| 典型使用者 | `Object` | 绝大多数 coclass、metadata 类 |

> **Invariant**
>
> ```text
> Invariant:  一个对象的「怎么来、怎么走」是固定的一对：既然 CDLC 生成的 CreateObject 用 calloc 拿到对象体、
>             RefBase / LightRefBase 就必须提供成对的 operator new / operator delete 与之匹配，
>             并且 placement new / placement delete 那一对也必须在（否则无法在别人的缓冲区里构造）。
> Violation:  只定义他俩的其中一对 / 忘记 placement 版。
> Reason:     comoref.h 里的注释写得很白：别处的 `delete this` 会把块交给 C++ 分配器，
>             而那个块从来不是 C++ 分配器给出的 —— 两边必须对得上。
> ```

另一处类似的做法：`SetFunFreeMem(func, short)` 把「释放函数指针 + 一个 short」打包进单个 `HANDLE`：

```cpp
funFreeMem = (static_cast<HANDLE>(shortPara) << 48) | (reinterpret_cast<HANDLE>(func) & 0xFFFFFFFFFFFF);
```

**约束**：函数指针必须落在低 48 位之内（x86-64 用户态地址满足），改这里之前先确认目标平台。

## 3. `AutoPtr` 的行为

`como/tools/cdlc/util/AutoPtr.h`：

* **`AutoPtr(T*)` 会 `AddRef`** —— 这是最容易搞错的一条：把一个裸指针交给 `AutoPtr` 等于接下一份引用，
  于是它在析构/赋值时会替你 Release。
* 由此存在一种典型的错法：**在 runnable 自己身上 RAII 持自己的引用**（见 `design-decisions.md` 的 rejected 表：`RunnableKeepAlive`）。
  真正的释放顺序是：`Run()` 返回之后由池（`Worker::mTask`）释放 —— 引用属于池，不属于 runnable。

> **Invariant**
>
> ```text
> Invariant:  谁把引用放进容器 / 池 / Worker 的槽，谁负责把它取出来（ctor AddRef ⇒ 一方有剩余）。
> Violation:  在两个地方都 AddRef 却在三处 Release（或者相反）。
> Reason:     这类错在这里通常表现为：SEGV 的栈是 ~AutoPtr → LightRefBase::Release → fetch_sub 写进已释放内存。
> ```

## 4. 数组与 String 的身份

* `Array<T>` 底层是 `SharedBuffer`（引用计数）。拷贝一个 `Array` 共享同一份数据。
* `Triple`（`void* mData; Long mSize; TypeKind mType;`）是动态类型值的容器，`mSize` 是**元素个数**。

> **Invariant**
>
> ```text
> Invariant:  Array<T>::operator[] 越界时返回 Nowhere<T>()（每线程一份的 static thread_local 槽），而不是让进程崩在该发生的地方。
> Violation:  早年返回 array[0]，而空数组（Array(0) / Null()）的 mData 是 nullptr
>             → 错误处理路径自己解引用空指针 → SEGV 在最不该死的地方。
> Fix:        返回 como::Nowhere<T>()（模板函数里的 static thread_local T，去掉 static 以保证跨 TU 是同一份）。
>             （一个非 inline 的 static 会让每个 TU 各自有一份。）
> Regression: AnElementAskedOfAnArrayThatHoldsNothing（test/bug_hunting/util）
> 写测试的注意：越界写会留在那个 thread_local 里、被后面的越界读看到 —— 所以断言的是
>             「返回的引用地址 == &Nowhere<T>() 且 != some.begin()」，不是断言它等于 T()。
> ```

## 5. ID 与名字

```text
ComponentID { UUID mUuid; const char* mUri; }
CoclassID / InterfaceID { UUID mUuid; const ComponentID* mCid; }
```

* 三个都由名字派生：`ComponentIDfromName` / `CoclassIDfromName` / `InterfaceIDfromName`（内部 CityHash128）。
* **相等语义**：`operator==` 只比 UUID，**不看 `mCid`**（见 `design-decisions.md` §5 的风险）。
* UUID 对齐只有 4：

> **Invariant**
>
> ```text
> Invariant:  对 UUID / CoclassID / InterfaceID / Triple 做任何整体读取都要 memcpy，不能类型双关。
> Violation:  *(Long*)&uuid.mData4、*(uint128*)&cid.mUuid.mData1。
> Reason:     UUID 由 int/short/char 组成 → 对齐 4；按 8/16 读是 UB（UBSan: load of misaligned address）。
>             Fix:        统一用 memcpy（comouuid.cpp 的 HashUUID、comoobj.cpp 四处 ComponentID/CoclassID/InterfaceID 的赋值）。
> Regression: test/bug_hunting/uuid、test/bug_hunting/util
> ```

## 6. `TypeTraits` / `HAS_ADDREF_AND_RELEASE` 的坑

宏用 `struct Derived : T` 兜住成员检测，因此 **`T` 必须是能当基类的类型**：

```text
Invariant:  HashMap<K,V> 的 V 不能是「基本类型的指针」（TypeTraits<T*>::BareType = T）
Violation:  HashMap<String, Integer*>
Reason:     HAS_ADDREF_AND_RELEASE<int> 会实例化 `struct Derived : int` → 编译失败。用接口指针。
另外:       hashmap.h 必须在 comosp.h / comoobj.h 之后 include（否则 comoarray.h 报 Long does not name a type）
```

## 7. 弱引用

`WeakReferenceImpl : LightRefBase, IWeakReference`，内部持有 `IObject*` + `RefBase::WeakRef*`；
`Object::GetWeakReference` 给出一份。只有基于 `RefBase` 的对象（即 `Object`）才有弱引用。

## 8. 终结 / 观察者

`IObjectObserver` 与 `Object::mObserver`：`SetObjectObserver` 之后对象的生命周期事件会通知观察者
（`Object::OnLastStrongRef` 等回调位点）。这是 COMO 里做「对象已经没人用了」这一类事情的正路，
不要自己在 coclass 里加计数。
