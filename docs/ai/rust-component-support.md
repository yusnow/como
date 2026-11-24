# rust-component-support.md —— 让 Rust 成为 COMO 构件实现语言：技术路线与开发规划

State: **Proposed**（本文件是架构研究与规划，不是已实现的代码；凡未验证的结论都标「待验证」）

---

## 0. 结论摘要

先把结论放在最前面，后面每一节都用源码证据把结论坐实。

| # | 问题 | 结论 |
|---|---|---|
| 1 | Rust 是否适合成为 COMO 构件实现语言？ | **适合**。COMO 的组件边界、元数据、RPC 线格式、反射接口已经是语言无关的，Rust 需要补的是「对象/接口」这一层的语言无关调用契约，以及 CDL 到 Rust 的代码生成。 |
| 2 | 是否需要修改 COMO 核心 ABI？ | **需要新增，不需要替换**。现有 C++ vtable ABI 保持原样（完全兼容）；在其上新增一个稳定的、语言无关的 **C ABI 层**作为非 C++ 语言的共同底座。 |
| 3 | 是否需要修改 COMO Runtime？ | **需要，但改动是「加法」**：新增一条「C ABI 对象」的加载/创建/派发路径（或与之等价的适配器），不改对象模型、不引入 GC、不依赖 Rust Runtime。现有 C++ 构件与既有测试零影响。 |
| 4 | 哪些工作放在 CDLC？ | CDL 到 Rust 的代码生成（接口声明、coclass 实现骨架、C ABI vtable、注册与导出代码、类型映射、生命周期管理代码）。C ABI 本身是生成物的一部分，不必手写。 |
| 5 | 哪些工作放在独立的 Rust 适配层？ | `Arc`↔COMO 引用计数的衔接、Rust 类型↔CDL 类型的转换、panic 捕获、`Send`/`Sync` 约束、Rust 侧资源 RAII。这些都是 Rust 专有逻辑，放进生成代码或一个 `comort-rs` crate，不进 Runtime 核心。 |
| 6 | 哪些通过代码生成自动完成？ | 接口 vtable、`Probe`/`GetInterfaceID`、`AddRef`/`Release` 转发、构造器、`so*` 导出符号、元数据字节、C ABI 与 C++ vtable 之间的双向 shim。 |
| 7 | 如何保证现有 C++ 构件完全兼容？ | C ABI 是**加法**；不碰 `IInterface` 的 vtable 布局、不碰 `RefBase`/`LightRefBase`、不碰 parcel 布局与 `methodIndex+4`。C++ 侧对 Rust 对象的调用经由 cdlc 生成的 C++ vtable shim（对调用方透明），Rust 侧对 C++ 对象的调用经由 C ABI 视图。 |
| 8 | 最小可行的 Rust-COMO 体系需要多少工作？ | 见 §12：**P0 约 2~3 人周**（一个现成 CDL 接口、手写 ABI 适配、C++ 创建/调用 Rust 对象、反向一个方向），**P1 约 6~10 人周**（cdlc Rust 后端 + Cargo 集成），**P2 约 12~20 人周**（反射/RPC/多接口/回调/完整测试）。 |

**最关键的架构决策（正面回答用户特别关注的那一点）**：**是。应该把 COMO 的稳定 C ABI 作为所有非 C++ 语言接入的共同底座。** 理由不是「Rust 需要」，而是：COMO 的组件边界（`so*` 符号 + `.metadata` 段）和元数据**本来就已经是语言无关的 C ABI**，缺的只是「接口/对象」这一层的语言无关调用契约；把这一层补成 C ABI，Rust 只是第一个验证对象，ArkTS、其他静态 AOT 语言（以及任何能发 `extern "C"` 的语言）都能复用同一套工具链与适配机制。这比单独做一套 Rust-COMO 桥接方案有长期价值，且完全符合「COMO 定义计算对象语义、语言负责实现」这一原则。

---

## 1. 现有 COMO 架构分析（源码依据）

### 1.1 三层一条工具链

```text
构建期
  .cdl ──(cdlc)──> 生成的 C++ 源码（接口抽象类、coclass 的 CreateObject、static New）
               └──> 元数据字节（编进 MetadataWrapper.cpp，放进 .metadata ELF 段）

运行期
  应用/测试 ── AutoPtr<IInterface>，靠 CID/CoCreateObjectInstance 或反射拿对象
    libcore.so（一个普通组件：Thread/SyncObject + java.lang/java.util 形状）
    comort.so（Runtime：对象模型 │ 组件加载 │ 元数据/反射 │ RPC │ util）
    libzmq / dbus-1 / binder（可选传输）
```

- `cdlc` 位置：`como/tools/cdlc/`（`CodeGenerator.cpp` 是核心，2988 行）。
- Runtime 位置：`como/runtime/`（`component/ metadata/ reflection/ rpc/ monitor/ type/ util/ cdl/`）。
- libcore 位置：`libcore/`，它本身就是一个 COMO 组件（`libcore.so`）。
- **Runtime 不依赖 libcore**（`docs/ai/architecture.md` §1），方向严格向下。

### 1.2 对象模型：`IInterface` 与引用计数

`IInterface` 是唯一的根接口（`como/runtime/comotypes.h:156-193`）：

```cpp
INTERFACE_ID(00000000-0000-0000-0000-000000000001)
interface IInterface
{
    virtual Integer AddRef(HANDLE id = 0) = 0;
    virtual Integer Release(HANDLE id = 0) = 0;
    virtual IInterface* Probe(const InterfaceID& iid) = 0;
    virtual ECode GetInterfaceID(IInterface* object, InterfaceID& iid) = 0;
};
```

要点（都有源码依据）：

- `interface` 是 `#define interface struct`（`comodef.h:31`）——**COMO 接口就是 C++ 抽象类，靠 vtable 派发**。
- 每个 CDL 接口的方法表**前 4 个恒为 `IInterface` 的 4 个方法**（`design-decisions.md` §18、`reflection.md` §1），所以方法索引要 `+4`。
- `Probe` 是唯一的接口转换手段，没有 `dynamic_cast` 的公共用法。
- 引用计数两套（`como/runtime/util/comoref.h/.cpp`、`comoobj.h/.cpp`）：
  - `RefBase`：强 + 弱两个原子计数，`IncStrong/DecStrong`、`OnFirstRef/OnLastStrongRef/OnLastWeakRef/AttemptIncStrong`，支持 `OBJECT_LIFETIME_WEAK`。`Object` 用它。
  - `LightRefBase`：一个 `std::atomic<Integer> mCount`，归零即 `delete this`。绝大多数 coclass、metadata 类用它。
- `AddRef(HANDLE id)` 里的 `id` 是调试/引用追踪标记（`DEBUG_REFS`），不参与语义。

### 1.3 coclass 的实现形态：多继承 + 宏生成的 `Probe`

cdlc 给一个 coclass 生成（`CodeGenerator.cpp`）：

```cpp
// EmitCoclassHeader（205-417）
class _X ...;                         // 基类：ctor/dtor/static New
// EmitCoclassHeader 里的实际继承（DRAFTCODE 分支 235-246）：
class X : public Object
        , public IFoo                  // 每个实现的接口一个基类
        , public IBar
{ ... };

// EmitCoclassCpp（419-535）里生成：
COMO_INTERFACE_IMPL_n(X, Object, IFoo, IBar, ...);   // 宏生成 AddRef/Release/Probe/GetInterfaceID
```

`COMO_INTERFACE_IMPL_n` 宏（`comodef.h:205-712`）生成的是 if/else 链 + C 风格强转：

```cpp
IInterface* X::Probe(const InterfaceID& iid) {
    if (iid == IID_IInterface) return (IInterface*)(IFoo*)this;
    else if (iid == IID_IFoo)  return (IFoo*)this;
    ...
}
```

**这就是 COMO 对象模型最依赖 C++ 的地方**：`(IFoo*)this` 需要 C++ 多继承的 `this` 指针调整。`Object` 是第一个基类（`IInterface` 在偏移 0 处），每个接口是后续基类（各自在非零偏移、各有自己的 vtable 指针）。

### 1.4 组件加载与注册（这部分**已经是 C ABI**）

`.so` 导出 5 个 C 链接符号（`component/comocomp.h:36-48`、生成代码 `EmitComponentCpp`/`EmitMetadataWrapper`，加载在 `reflection/reflection.cpp:77-104`）：

| 符号 | 签名 | 作用 |
|---|---|---|
| `soGetClassObject` | `ECode (const CoclassID&, AutoPtr<IClassObject>&)` | 按 CID 给类工厂 |
| `soGetAllClassObjects` | `ClassObjectGetter* (int* size)` | 一次给全部类工厂（`{CoclassID, GetterPtr}` 数组） |
| `soCanUnload` | `Boolean ()` | 能否卸载（看组件对象强计数） |
| `soGetComoVersion` | `const char* ()` | 版本串 |
| `soMetadataHandle` | `uintptr_t`（指向 `.metadata` 段） | 元数据字节的句柄 |

加载流程（`CBootClassLoader::LoadComponent`，`component/CBootClassLoader.cpp:113-200`）：

```text
dlopen(path) → dlsym(so*) → 从 .metadata 段读字节 → MetadataSerializer::Deserialize
→ new CMetaComponent → 按 CID 找 coclass → IClassObject::CreateObject(iid, &obj)
```

**关键结论**：组件边界（dlopen + dlsym + C 函数 + 元数据字节）**已经是语言无关的**。一个 Rust `.so` 只要导出同样的符号、放一份同样的元数据字节，就能被 `CBootClassLoader` 加载和发现。语言相关的是**符号背后的实现**（生成的 C++ `CreateObject` 返回 vtable 对象）。

### 1.5 元数据：已经是语言无关的字节

`como/runtime/metadata/Component.h` 里是纯 C POD 结构：

```text
MetaComponent / MetaCoclass / MetaInterface / MetaMethod / MetaParameter / MetaType / MetaValue
MetaEnumeration / MetaEnumerator / MetaConstant / MetaNamespace
```

序列化（`MetadataSerializer.cpp`）把所有指针改写成 **base-relative offset**（`SerializeAdjust(addr) = addr - basePtr`），产出一段自包含、位置无关的字节，编进 `.metadata` 段：

```cpp
// EmitMetadataWrapper（CodeGenerator.cpp:2931-2984）
static const __MetadataWrapper__ comMetadata
    __attribute__((used,__section__(".metadata"))) = { <size>, { 0x.., ... } };
COM_PUBLIC extern const uintptr_t soMetadataHandle = ...;
```

**Rust 可以直接解析这份字节**（从 `.metadata` 段或 `IMetaComponent::GetSerializedMetadata`），唯一的 ABI 锚点是 `TypeKind`（`type/comotypekind.h`）与 `UUID`（`type/comouuid.h`）的标量布局。

### 1.6 反射与动态调用

反射接口（`runtime/cdl/reflection.cdl`，实现 `runtime/reflection/CMeta*.cpp`）：

- `IMetaComponent`：按名字/CID 拿 coclass、interface、enumeration、constant。
- `IMetaCoclass`：`CreateObject([in] InterfaceID iid, [out] IInterface** object)`。
- `IMetaMethod`：`Invoke([in] IInterface* thisObject, [in] IArgumentList* argList)`、`CreateArgumentList`、`GetParameterNumber`。
- `IArgumentList`：17 种 kind 各一套 `Get/SetInputArgumentOfX`、`Assign/SetOutputArgumentOfX`。

**但反射的最终派发是 C++ 专有的**：`CMetaMethod::InvokeImpl`（`reflection/CMetaMethod.cpp:289-399`）：

```cpp
VObject* vobj = reinterpret_cast<VObject*>(thisObject->Probe(mOwner->mIid));
HANDLE methodAddr = vobj->mVtab->mMethods[mIndex];   // 直接读 C++ vtable
invoke(methodAddr, params, ...);                     // per-arch 汇编 trampoline
```

即：反射层假设被调对象**有 C++ vtable**。这是 Rust 对象要接进反射时真正要过的那道缝。

### 1.7 RPC 与 parcel

- 三种形态：本地直调（vtable）、Local RPC（parcel、无传输）、跨进程 RPC（parcel + 通道），**共享同一套 proxy/stub + parcel**（`rpc.md` §1）。
- 线格式是语言无关的：标量 ALIGN8、变长块 ALIGN4、24 字节请求头、`methodIndex + 4`、本机字节序（`rpc.md` §2）。
- **关键**：跨进程 RPC 的服务端是 `CStub::Invoke → UnmarshalArguments → 调用目标方法`，而目标方法的调用最终也走反射（`CMetaMethod::Invoke`）。所以「Rust 对象参与 RPC」=「Rust 对象能被反射派发」。

### 1.8 现有 ArkTS / Python 桥接机制

**不存在。** `docs/ai/libcore.md:37-38` 原文：

> "FFI / ArkTS 边界：待确认。本树里没有任何 FFI/JNI/ArkTS 绑定代码……能确定的是「公共契约是按可被它们消费的形状设计的」"

唯一的非 C++ 消费者是 `test/llm_device`（MCP/JSON-RPC-over-stdio 的测试装置 + 一个 Node 孪生 `arkts/deviceAgent.js`，`DeviceAgent.ets` 未落盘），走的是「经反射 + 管道」模式，不是编译期绑定。CDL 注释与 `design-decisions.md:36-40` 只声明了「同一份能力要穿过 C++/FFI/ArkTS/RPC」这一**意图**，没有对应代码。

---

## 2. 现有 C++ 构件 ABI：稳定契约 vs C++ 依赖

这一节回答任务书里「哪些是 COMO 的稳定契约，哪些依赖 C++」。

### 2.1 COMO 的稳定契约（语言无关，Rust 必须遵守）

| 契约 | 定义位置 |
|---|---|
| `IInterface` 4 方法签名与语义（AddRef/Release/Probe/GetInterfaceID） | `comotypes.h:156-193` |
| 方法一律返回 `ECode`、结果/出参走 `[out]` 参数 | 所有 CDL、`reflection.cdl` |
| `Probe` 是唯一接口转换；`Probe(IID_IInterface)` 给出对象身份 | `object-model.md` §1 |
| ID 由名字派生（CityHash128）、相等只比 UUID | `design-decisions.md` §2/§5 |
| 引用计数语义：强/弱计数、`OnLastStrongRef` 终结、弱→强升级 | `comoref.h/.cpp` |
| 元数据字节格式（POD + base-relative offset + TypeKind/UUID 标量） | `metadata/Component.h`、`MetadataSerializer` |
| 组件导出符号（`so*`） | `comocomp.h` |
| parcel 线格式 | `rpc.md` §2 |

### 2.2 依赖 C++ 编译器/ABI 的部分（Rust 不能直接照搬）

| 依赖点 | 具体表现 | 后果 |
|---|---|---|
| vtable 布局 | 接口是 `struct` + `virtual` 方法，纯虚表由编译器布局 | 槽位顺序、RTTI、vptr 偏移都是编译器的 |
| 多继承 `this` 调整 | `(IFoo*)this`、`class X : Object, IFoo, IBar` | 非首基类的接口指针 ≠ 对象指针，靠编译器调整 |
| 反射派发读 vtable | `vobj->mVtab->mMethods[mIndex]` + asm trampoline | 假设对象有 C++ vtable |
| `RefBase`/`LightRefBase` 是 C++ 类 | 强/弱计数、`delete this`、生命周期回调 | Rust 无法直接继承，只能按语义重实现 |
| 构造方式 | `calloc + placement new` | 生成代码里的 `new(addr) X()` |
| C++ 异常/栈展开 | 未用异常（错误走 ECode），但栈展开依赖编译器 | Rust panic 更不能跨 ABI 边界（§5.7） |

**结论**：COMO 的「语义契约」稳定且语言无关；「实现机制」是 C++ 专有。Rust 要做的不是复刻 C++ 机制，而是用一套稳定的 C ABI 承载同一份语义契约。

---

## 3. 总体技术路线与核心架构决策

### 3.1 核心决策：以稳定 C ABI 作为非 C++ 语言的共同底座

**是，采用 C ABI 底座。** 架构如下：

```text
                        ┌──────────────────────────────────────────┐
    C++ 构件            │   C++ vtable ABI（今天的样子，完全不动）     │
   （现有，零改动）       └──────────────────────────────────────────┘
                                     ▲  ▲   cdlc 生成的 C++↔C shim
                                     │  │   （每接口一份，薄转发）
                        ┌──────────────────────────────────────────┐
    ★ 稳定 C ABI 底座    │  ComoInterface{ const Vtbl* } + 函数指针表   │
    （新增，语言无关）      │  slot0-3 = addref/release/probe/get_iid     │
                        │  其后 = 该接口各方法（C 签名：ECode + 指针出参）│
                        └──────────────────────────────────────────┘
                                     │  │   cdlc 生成的 Rust 绑定
                        ┌──────────────────────────────────────────┐
    Rust 构件            │  Rust struct + 生成/手写的 C ABI vtable      │
   （新增）              │  内部用所有权/借用，对外只暴露 C ABI 指针       │
                        └──────────────────────────────────────────┘
```

这一结构的两条腿**都已经存在一半**：

1. 组件边界 + 元数据已经是 C ABI（§1.4、§1.5）。
2. `IInterface` 的 4 个方法在语义上就是 COM 的 `IUnknown`（AddRef/Release/QueryInterface/…），`Probe` 就是 `QueryInterface`。

所以「补一个 C ABI 层」不是凭空发明新模型，而是把 COMO 已经隐含的 COM 式对象模型，显式地用一个语言无关的表表示出来。这正是微软 COM、GObject、CPython C API 用了几十年的成熟形状。

### 3.2 为什么不是「让 Rust 直接生成 C++ 兼容 vtable」（方案 A，被否）

**Rejected**：Rust 生成 `#[repr(C)]` vtable + 多 vtable 指针去复刻 C++ 多继承布局。

否掉的理由（对应任务书「特别注意事项」）：

- 多继承 `this` 调整、vptr 偏移、vtable 槽位顺序是**编译器实现细节**，没有稳定保证；不同 C++ 编译器/版本/平台可能不同。
- `extern "C"` + `#[repr(C)]` 只保证**标量/内存布局**，不保证 vtable 布局、不保证多继承基类偏移、不保证栈展开与异常边界。
- 它把 Rust 死死绑在「C++ ABI」上，违背「不能让 Rust 的对象模型反过来决定 COMO 的对象模型」和「稳定 ABI」两条原则。
- 没有任何一个非 C++ 语言能「复刻 C++ vtable」作为长期方案——ArkTS/Python 都做不到，所以这条路线无法成为共同底座。

### 3.3 方案 B（采用）：C ABI 表 + 双向 shim，不改变现有 C++ 构件

- **C++→Rust（进程内）**：C++ 调用方拿到的 `IFoo*` 是一个 cdlc 生成的 **C++ vtable shim**，每个虚方法转发到 C ABI 函数指针（参数在 C++ 类型与 C ABI 表示之间做一次薄转换）。调用方完全无感。
- **Rust→C++（进程内）**：cdlc 为每个 C++ 接口生成一份 **C ABI vtable**（把 C++ 虚方法包成 C ABI 函数指针），Rust 通过 C ABI 调用 C++ 对象。Rust 侧无感。
- **跨进程**：双方都走 parcel/RPC，本来就语言无关，只是服务端派发要能命中 Rust 对象（§8）。

代价：进程内跨语言调用多一层函数指针间接（可优化，见 §13 风险 R5），换来的是稳定、可复用、不侵入。

### 3.4 C ABI 的形态（设计草图，P0 验证细化）

```c
// 语言无关的接口指针：只有一个指针指向函数表（与单继承 C++ vtable 同形）
typedef struct ComoInterface { const void* vtbl; } ComoInterface;

// IInterface 的 4 个方法：每个接口的 vtable 前 4 个槽恒为这 4 个
typedef struct ComoIInterfaceVtbl {
    int32_t (*addref)(void* self);
    int32_t (*release)(void* self);
    void*   (*probe)(void* self, const InterfaceID* iid);
    int32_t (*get_interface_id)(void* self, void* object, InterfaceID* iid);
} ComoIInterfaceVtbl;

// 示例：IFoo（假设 2 个方法）——前 4 槽 + 自己的方法
typedef struct ComoIFooVtbl {
    ComoIInterfaceVtbl base;           // 前 4 槽
    int32_t (*Method1)(void* self, ...);
    int32_t (*Method2)(void* self, int32_t in, int32_t* out);
} ComoIFooVtbl;
```

要点：

- **前 4 槽与 C++ vtable 同序**（`IInterface` 4 方法 + 接口方法按声明序），所以对**单继承**接口，C ABI vtable 与 C++ vtable 布局天然一致，shim 近乎零成本。
- 出参统一用指针（`[out] T&` → `T*`，`[out] IInterface**` → `void**`，`[out, callee] Array<T>*` → 指针的指针），与 parcel 的出参模型一致（`reflection.md` §4）。
- `probe` 返回 `void*`（指向该接口的 `ComoInterface`），`probe(IID_IInterface)` 必须返回**稳定的身份指针**（与 `object-model.md` §1 的 Invariant 对齐）。

**是否要把 C ABI 写成一个正式规范文档（ABI spec）**：是，P2 交付物之一（§11）。

---

## 4. Rust 对象模型与 COMO 对象模型的映射

### 4.1 Rust struct 实现 coclass：单 struct + 每接口一份 vtable

Rust 没有多继承，采用「单 struct + 接口表」：

```rust
// 生成骨架（示意）
#[repr(C)]
pub struct CMyFoo {
    // 对外：每个实现接口一份 ComoInterface 头（指向各自 vtable）
    i_interface: ComoInterfaceHead,   // probe(IID_IInterface) 的身份锚，偏移 0
    i_ifoo:      ComoInterfaceHead,
    // 对内：引用计数 + 用户状态
    strong: AtomicI32,
    weak:   AtomicI32,
    state:  MyFooState,               // 用户写的字段
}
```

- **对象身份**：`probe(IID_IInterface)` 返回 `&self.i_interface`（偏移 0 的稳定指针），与 `object-model.md` §1 的 Invariant 一致。
- **接口指针**：`probe(IID_IFoo)` 返回 `&self.i_ifoo`。每个 `ComoInterfaceHead` 只存一个 vtable 指针，指向该接口的 C ABI 函数表；函数表里的每个函数第一参数就是「回推对象指针」所需的偏移（或直接把 `self` 指针塞进 `ComoInterfaceHead` 的一个私有字段）。
- **方法派发**：每个接口方法的 C ABI 函数 = `unsafe fn(self: *mut CMyFoo, args...) -> ECode`，内部 `self` 转回 `&CMyFoo` 后调用用户方法。

> 待验证：`probe` 返回「偏移后的接口头」还是「对象指针 + 偏移量编码」，两种都能满足契约，取决于 P0 选的 `probe` 签名。建议 `ComoInterfaceHead { vtbl: *const (), self_ptr: *mut () }`，`probe` 返回 `&head`，方法通过 `head.self_ptr` 回推对象——这样最直白，也避免在 vtable 函数里做减法。

### 4.2 `AddRef/Release`：不能用 `Arc`，用显式原子计数

**这是最容易出错的一条，必须点破**（对应任务书「不能简单地将 Arc 等同于 COMO 的引用计数」）：

| 维度 | COMO 契约 | `Arc<T>` | 结论 |
|---|---|---|---|
| 强/弱计数 | 两套独立计数 | 只有强计数（`Weak` 是另一类型，且升级要 `upgrade()`） | 不匹配 |
| 弱→强升级 | `AttemptIncStrong`（原子、可失败） | `Weak::upgrade`（语义接近，但计数模型不同） | 部分匹配 |
| 生命周期回调 | `OnFirstRef`/`OnLastStrongRef`/`OnLastWeakRef` | 无 | 不匹配 |
| `OBJECT_LIFETIME_WEAK` | 支持（弱引用持有对象体） | 不支持（对象随最后一个 strong 一起丢） | 不匹配 |
| 释放方式 | `delete this` / `funFreeMem` | `Arc::drop` 内部 | 需自定义 |

**结论**：COMO 的引用计数是对象的**生命周期权威**；Rust 的 `Arc` 不能成为第二份权威。生成代码应**显式实现 COMO 的强/弱计数语义**（两个 `AtomicI32`，`release` 归零时执行终结：先跑用户 `drop`、再归还 `Box`/`funFreeMem`）。`Arc` 只允许用于 Rust 对象**内部**共享的子状态，绝不用于对外暴露的 `AddRef/Release`。

> 落地形态（待验证）：P0 可以先只支持 `LightRefBase` 语义（单强计数，`release` 归零即 `drop + free`），`RefBase` 的弱计数与生命周期回调在 P2 再补。绝大多数 coclass 用的是 `LightRefBase`（`object-model.md` §2），先满足这一档就能覆盖大部分真实构件。

### 4.3 Rust 所有权/借用与 COMO 接口引用的协同

- **方法调用期间对象保证存活**：COMO 在调 `IFoo::Method` 时，调用方持有一份强引用，所以被调对象此刻必然存活。生成的方法函数可以在开头 `unsafe { &*self }`，之后用安全 Rust 的借用规则访问状态——**借用检查器管的是「一次方法调用内部」的别名安全，COMO 引用计数管的是「对象活多久」**，两者正交、互不冲突。
- **Rust 持有 COMO 对象**：Rust 代码里拿到的 `IFoo*`（C ABI 指针）用 RAII 包装（`AutoPtr` 的 Rust 版：`Deref`/`Drop`），`Drop` 里调 `release`。与 C++ 的 `AutoPtr<T>`（`como/tools/cdlc/util/AutoPtr.h`，构造 `AddRef`、析构 `Release`）同语义。
- **Rust 对象被 C++/ArkTS/Python 持有**：它们只看到 C ABI 指针，`addref`/`release` 落在 Rust 生成的计数上，与谁持有无关。

### 4.4 多接口、接口查询、接口指针转换

`Probe`/`GetInterfaceID` 由生成代码实现为一个「`InterfaceID → ComoInterfaceHead*`」的查找（等价于 `COMO_INTERFACE_IMPL_n` 宏生成的 if/else 链，只是落在 Rust 侧）。生成器从 coclass 的接口列表（`MetaCoclass::mInterfaceIndexes`）生成这张表。

### 4.5 循环引用与跨语言泄漏

- COMO 没有 GC，循环引用**本来就需要显式打破**（`design-decisions.md` 明确「没有 GC，引用计数就是全部」）。Rust 不引入新问题，但要守住两条：
  - Rust 侧持有 COMO 对象用 `AutoPtr`（RAII），不让裸指针逃逸到 `'static`。
  - 用户态 Rust 代码若用 `Rc`/`Arc` 形成环，与 C++ 里用 `AutoPtr` 成环是同一类错误——生成器/文档要给出「观察者 + `OnLastStrongRef` 打破环」的正路（`object-model.md` §8 的 `IObjectObserver`）。
- `IObjectObserver`（`base.cdl:137-150`）是 COMO 现成的「对象没人用了」回调位点，Rust 生成代码应把它作为打破循环的推荐入口，而不是自己加计数。

---

## 5. Rust 与 COMO ABI 的技术方案（逐项回答任务书第六节）

| # | 问题 | 方案 | 风险/待验证 |
|---|---|---|---|
| 1 | 多接口对象模型 | 单 struct + 每接口一个 `ComoInterfaceHead`（§4.1） | 待验证 `probe` 返回形态 |
| 2 | 引用计数与生命周期 | 显式 `AtomicI32` 强/弱计数，复用 COMO 语义；P0 先 `LightRefBase` 档 | 弱引用 P2 再补 |
| 3 | 所有权/借用与接口引用协同 | 借用管「一次调用内部」，引用计数管「对象寿命」；Rust 侧 `AutoPtr` RAII | 无 |
| 4 | 反射与元数据契约 | 元数据字节语言无关，Rust 直接读 `.metadata` 段；反射**接口**走 C ABI（`IMeta*` 也是接口） | 反射的最终派发要改成语言无关（§8） |
| 5 | 静态方法/创建/调用 | 组件导出 `so*`（§1.4）；`CreateObject` 由 Rust 生成的类工厂实现；静态方法在 CDL 里落在 `XxxStatic::Class` 接口上（见 `libcore.md` 静态方法落法） | 类工厂是 C ABI 化的一部分 |
| 6 | 回调与双向接口 | 回调对象就是另一个 coclass（`ICallback` 在 `base.cdl:156-159` 已定义），双向就是「两个方向各持一个 C ABI 接口指针」 | 无 |
| 7 | RPC 支持 | 服务端 `CStub` 派发到 Rust 对象 = 反射能派发到 Rust 对象（§8 的核心改动） | 见 §8 |
| 8 | 字符串/数组/结构体/接口指针/HANDLE | 见 §5.1 类型映射 | String/Array 是 COMO 值类型，边界要转换 |
| 9 | ECode 与错误传播 | ECode 就是 `int`，C ABI 方法直接返回 `int32_t`；`SUCCEEDED/FAILED` 位判断（`design-decisions.md` §8）在 Rust 侧用 `#[repr(transparent)] struct ECode(i32)` | 无 |
| 10 | panic 不跨 ABI | 见 §5.2 | 每个 `extern "C"` 出口 `catch_unwind` |
| 11 | 线程安全/Send/Sync | 见 §5.3 | 待验证约束的表达方式 |
| 12 | 循环引用/泄漏 | §4.5 | 无 |
| 13 | ABI 兼容 | C ABI 是加法，C++ vtable 不动（§3.3） | 无 |
| 14 | 使用 Libcore | Rust 通过 C ABI 调用 libcore 的 coclass（libcore 的接口也生成 C ABI vtable） | 工作量与 libcore 接口面成正比 |

### 5.1 类型映射（CDL ↔ Rust ↔ C ABI）

CDL 基础类型（`docs/CCDL.md` + `comotypes.h`）：

| CDL | C++ | C ABI | Rust |
|---|---|---|---|
| Byte | `signed char` | `int8_t` | `i8` |
| Short | `short` | `int16_t` | `i16` |
| Integer | `int` | `int32_t` | `i32` |
| Long | `long long` | `int64_t` | `i64` |
| Float/Double | `float`/`double` | `f32`/`f64` | `f32`/`f64` |
| Char | `char32_t` | `uint32_t` | `char`（Rust char 即 Unicode 标量 = u32） |
| Boolean | `bool` | `uint8_t` | `bool`（注意 C++ 是 `bool`，parcel 按 1 字节，`design-decisions.md` §4） |
| ECode | `int` | `int32_t` | `#[repr(transparent)] ECode(i32)` |
| HANDLE | `uintptr_t` | `uintptr_t` | `usize` |
| String | `const String&`/`String` | 见下 | 见下 |
| Array<T> | `const Array<T>&`/`Array<T>` | 见下 | 见下 |
| 接口 | `IXxx*` | `ComoInterface*` | 生成的 Rust 接口句柄 |
| CoclassID/ComponentID/InterfaceID | 值结构 | 值结构（UUID+指针） | `#[repr(C)]` 结构 + `memcpy`（对齐 4，`object-model.md` §5） |
| Enum | C++ enum | `int32_t` | 生成的 Rust enum（`#[repr(i32)]`） |

**两个难点（要 P0 验证）**：

- **String**：COMO `String` 内部 UTF-32、`SharedBuffer` 引用计数共享（`runtime.md` §4）。C ABI 边界不能直接传 `String` 的值布局（它含 C++ 对象语义）。建议 C ABI 用「借用 + 长度」或「所有权移交」两种约定：`[in] String` → `(const uint32_t* data, int32_t len)`（借用，调用期有效）；`[out] String` → 由 COMO 侧 `String` 构造器承接。Rust 侧生成代码在 Rust `String`/`str` 与 COMO `String` 之间转换（UTF-8↔UTF-32）。
- **Array<T>**：同理，`SharedBuffer` 共享。C ABI 用 `(void* data, int64_t count, TypeKind kind)` 或复用 `Triple` 的语义（`Triple { void* mData; Long mSize; TypeKind mType; }`，`design-decisions.md` §6）。`[out, callee] Array<T>*` 的「指针的指针」语义（`reflection.md` §4）要原样保留。

> 待验证：String/Array 的 C ABI 表示是「借用（零拷贝，调用期有效）」还是「移交所有权（跨调用存活）」——这决定 Rust 侧要不要 `Clone`/`into_raw`。建议 P0 先「借用 + 显式生命周期约定」，避免与 `SharedBuffer` 的引用计数纠缠。

### 5.2 panic 边界

每个 `extern "C"` 的 C ABI 函数（`addref/release/probe/方法`）都用 `std::panic::catch_unwind` 包一层，`panic` 转成 `E_OUT_OF_MEMORY_ERROR` 之类的错误码（或专门加一个 `E_RUST_PANIC`），**绝不让 panic 的栈展开穿过 C ABI**。同时给 `.so` 设 `panic = "abort"` 作为兜底（release 构件默认）。这对应任务书第十节的第 10 条。

### 5.3 `Send`/`Sync` 与线程约束

- COMO 对象能否跨线程，由引用计数实现决定：`LightRefBase` 语义上「计数是原子的、对象本体不保证线程安全」，`RefBase`（`Object`）线程安全（`comodef.h:180-204` 注释原文）。
- Rust 侧映射：生成代码对「方法内部访问的状态」默认要求 `&mut self`（单线程）+ 计数用原子；若 CDL 契约声明可并发，用户给状态加 `Mutex`/`RwLock`。**不要**让生成代码自动给所有对象套 `Mutex`——那会改变并发语义、也违背「COMO 保持简单」。
- `Send`/`Sync` 约束「待验证」：是否用 `unsafe impl Send` 标记对象指针类型，取决于 P0 选的对象指针表示。这是纯 Rust 侧设计，不进 Runtime。

---

## 6. Rust 与 C++ 双向互操作设计

### 6.1 场景与实现路径

| 场景 | 路径 |
|---|---|
| C++ 创建并调用 Rust 构件 | `CoCreateObjectInstance(CID_RustFoo, IID_IFoo, ...)` → Rust 组件 `soGetClassObject` → Rust 类工厂 `CreateObject` → 返回 `IFoo*`（C++ vtable shim，转发到 Rust C ABI） |
| Rust 创建并调用 C++ 构件 | Rust 走 C ABI 调 `soGetClassObject`/`CreateObject` → 得到 `ComoIFoo*`（C ABI 视图，转发到 C++ vtable） |
| Rust 持有 C++ 对象 / 反之 | 各自用 `AutoPtr`（RAII + addref/release） |
| 双向回调 | 回调对象 = 另一个 coclass，两个方向各持对方接口指针 |
| Rust 经反射创建/调用 | Rust 调 `IMeta*`（C ABI 视图）→ `IMetaCoclass::CreateObject` → `IMetaMethod::Invoke`（§8 的语言无关派发） |
| Rust 参与跨进程 RPC | 服务端 CStub 反射派发命中 Rust 对象（§8） |

### 6.2 双向 shim 的生成

cdlc 已有完整的接口元数据（方法名、参数、IO 属性、类型），生成两类 shim 是机械的：

- **C++→Rust shim**：对每个被 Rust 实现的接口，生成一个 C++ 类，其虚方法把 C++ 参数转成 C ABI 表示、调 C ABI 函数指针、把 C ABI 出参转回 C++ 引用。C++ 调用方看到的是普通 C++ 虚类。
- **Rust→C++ shim**：对每个 C++ 接口，生成 C ABI vtable，其函数把 C ABI 参数转成 C++ 类型、调 `ifoo->Method(...)`。Rust 侧看到的是 C ABI 函数指针表。

> 待验证：shim 是「静态生成（每个接口一份 .cpp/.rs，编译进构件/一个桥接库）」还是「运行时惰性生成」。建议静态生成——零运行时开销、可静态检查、与现有 `cdlc -gen` 的产物组织方式一致。

---

## 7. CDLC 及工具链改造方案

### 7.1 CDLC 新增 Rust 代码生成后端

cdlc 已有清晰的 emitter 分层（`CodeGenerator.h`：`ComponentModeEmitter`/`ClientModeEmitter`/`RuntimeModeEmitter`，基类 `Emitter` 的 `EmitInterfaceDeclaration`/`EmitInterfaceMethod`/`EmitType`/`EmitParameter`）。新增一个 `RustModeEmitter`（以及 C ABI 的 emitter，若 C ABI 是独立产物）：

| 输入 | 输出 |
|---|---|
| CDL 接口定义 | Rust `trait`/接口声明 + 对应 C ABI vtable 结构 |
| CDL coclass 定义 | Rust struct 骨架 + `Probe`/`GetInterfaceID`/`AddRef`/`Release` 实现 + 构造器 |
| 方法及参数 | 方法 C ABI 函数 + 参数类型映射 + ECode/出参转换 |
| coclass 构造器（`constructor(...)`） | Rust 类工厂 + `soGetClassObject`/`soGetAllClassObjects`/`soCanUnload`/`soGetComoVersion` + 元数据字节 |
| 元数据 | 与 C++ 侧**同一份字节**（`MetadataSerializer` 产出，不是 Rust 单独生成） |

**关键约束**：元数据必须**逐字节与 C++ 侧相同**。正确做法是 Rust 后端**复用** cdlc 的 `MetadataBuilder`/`MetadataSerializer`（它们已经产出语言无关字节），而不是在 Rust 里另写一套元数据生成——否则两侧对不上（这正是 `design-decisions.md` 里「三处生成物 CID 不一致 → 空指针」那一族坑）。

### 7.2 类型映射规则（`EmitType` 的 Rust 对应物）

`EmitType`（`CodeGenerator.cpp:2250`）已有的 kind 分支直接映射到 Rust（§5.1 表），IO 属性（`IN/OUT/IN_OUT/OUT_CALLEE`，`PARAMETER_*` 标志）映射到 Rust 的「值 / `&` / `&mut` / `*mut` / `*mut *mut`」。`OUT_CALLEE` 的「多一级指针」语义（`reflection.md` §4）必须在 Rust 签名里原样体现。

### 7.3 构建工具与 Cargo 集成

| 模块 | 是否新增/修改 | 职责 |
|---|---|---|
| `cdlc` | 修改（新增 Rust emitter） | CDL → Rust 源码 + C ABI + 元数据 |
| Cargo | 新增（一个 `comort-rs` crate + 构件模板） | 编译 Rust 源码成 `cdylib`（`.so`） |
| COMO 构建 | 修改（测试/样例 CMake 集成） | 把 Cargo 产出的 `.so` 放进 `LIB_PATH` 可见处；`Cargo.toml` 里声明依赖 |
| 元数据工具 | 复用（不改） | 元数据由 cdlc 生成 |
| 测试工具 | 新增 | Rust-COMO 互操作测试目标 |

**职责划分原则**：Cargo 只负责「把 Rust 源码编成 `.so`」，COMO 构建只负责「把 `.so` 放到 Runtime 找得到的地方、跑 cdlc 生成 Rust 源码」；两者通过一个生成的 `Cargo.toml` + `build.rs` 衔接。**不要**让 Cargo 去理解 CDL，也不要让 COMO 构建去理解 Rust crate 依赖图。

### 7.4 构件 `.so` 的形态

Rust `cdylib` 导出 `#[no_mangle] extern "C"` 的 `soGetClassObject`/`soGetAllClassObjects`/`soCanUnload`/`soGetComoVersion` + `soMetadataHandle` + 一份 `.metadata` 段（用 `#[link_section = ".metadata"]` 的字节数组，或由构建脚本注入）。加载侧（`CBootClassLoader`）**一行不改**就能 `dlopen` 并发现它。

---

## 8. COMO Runtime 的必要改造（两类工作）

### 8.1 第一类：Runtime 必须新增的通用能力（改动是加法）

| 改动 | 位置 | 说明 | 影响现有 C++？ |
|---|---|---|---|
| 语言无关的派发入口 | `reflection/CMetaMethod.cpp` | `InvokeImpl` 目前直接读 C++ vtable（`vobj->mVtab->mMethods[mIndex]`）。新增一条「对象不是 C++ vtable 时的派发路径」：通过 C ABI 的 `probe` 拿到接口 vtable 后按方法索引取函数指针调用。 | 不改（走 C++ vtable 的老路径保留） |
| C ABI 对象的 `CreateObject` 归一 | `reflection/CMetaCoclass.cpp` / 生成代码 | Rust 类工厂的 `CreateObject` 返回 C ABI 指针；`CMetaCoclass::CreateObject` 目前假设返回 `IInterface**`（C++ vtable）。需要让「类工厂交回来的对象」能被统一持有（可能是 C++ vtable，也可能是 C ABI）。 | 待验证：可能需要在 `IClassObject::CreateObject` 之上加一层语言无关的「对象句柄」 |
| 反射派发支持 C ABI 方法 | `reflection/CMetaMethod.cpp` | 同上，把「读 vtable」抽成「按方法索引取可调用地址」的两个实现分支 | 不改老路径 |
| 稳定 C ABI 规范文档 | `docs/` | 把 C ABI 的 vtable 布局、出参约定、String/Array 表示、panic 边界写成规范 | 无 |

> 待验证（这是 P0 最需要摸清的一点）：反射派发 `InvokeImpl` 到底是「改成一个统一的『按方法索引取地址』抽象」最干净，还是「新增一条 C ABI 分支」最不侵入。这决定了 Runtime 改动的量级（见 §13 R2）。

### 8.2 第二类：放在 Rust 适配层/生成代码里的工作（不进 Runtime）

| 工作 | 位置 |
|---|---|
| Rust 对象 ↔ COMO 接口的适配 | 生成的 Rust 代码 |
| Rust 类型 ↔ CDL 类型转换 | 生成的 Rust 代码 + `comort-rs` |
| Rust 生命周期 ↔ COMO 引用计数衔接 | 生成的 `addref/release` + `AutoPtr` |
| Rust 方法到接口方法的派发表 | 生成的 vtable |
| panic 捕获 | 生成的 `extern "C"` 出口 |
| Rust 侧资源 RAII | `comort-rs` |

**红线**：`comort.so` 不得 `link` Rust 标准库，不得依赖 `rust_eh_personality`、不得引入 `Arc`/`Rc` 的语义。Rust 的所有专有机制都封在 Rust 构件自己的 `.so` 里。

---

## 9. Rust 与 ArkTS / Python 的互操作扩展

本节说明「C ABI 底座」的复用价值。

- **ArkTS**：ArkTS 有 NAPI/FFI 能力，可直接消费 C ABI 函数指针表（比消费 C++ vtable 可行得多）。`test/llm_device/arkts/` 已预留了「经反射 + 管道」的孪生调用方（`deviceAgent.js`），C ABI 底座落地后，ArkTS 可以绕过管道、直接 `napi` 调 C ABI。待 ArkTS 侧工具链确认（HarmonyOS NAPI 的可用性不在本仓库内，标「待确认」）。
- **Python**：`ctypes`/`cffi` 直接消费 C ABI；无需 `pybind11` 式的 C++ 绑定。`test/libcore/probes/python/` 目前只有扫描/变异脚本，没有绑定代码，正好作为 Python 消费方的试验田。
- **任何 AOT/静态语言**（Zig、C、go cgo、Swift C interop）：都发 `extern "C"`，直接吃同一套 C ABI。

**结论**：C ABI 底座把「支持第 N 种语言」的成本从「O(N×M) 套桥接」降到「O(N) 份语言绑定 + O(M) 份接口 vtable（生成）」。这是比 Rust 单点桥接更有长期价值的部分。

---

## 10. 测试体系与验收标准

### 第一阶段：基础构件（对应 P0 验收）

- Rust 实现一个现成 CDL 的 coclass（建议挑 `test/runtime/rpc/component/Service.cdl` 的 `IService` 这类小接口）。
- 验证：`so*` 符号被 `CBootClassLoader` 正确加载、元数据 UUID 一致、`CoCreateObjectInstance` 拿到对象、`Probe(IID_IInterface)` 身份稳定、`AddRef/Release` 计数正确（含归零销毁）、`GetInterfaceID` 正确。
- 判据参考现有 `test/bug_hunting` 的写法（`testing.md`），并在 release 树 `-fvisibility=hidden` 下验证符号导出（`COM_PUBLIC` 的 Rust 对应物是 `#[no_mangle] pub extern "C"`）。

### 第二阶段：双向互操作

- Rust 创建/调用 C++ 对象、C++ 创建/调用 Rust 对象、双向持有、双向回调、多接口 `Probe`、多线程访问、生命周期与循环引用。
- 关键判据：**两个方向上「调用方是否感知到实现语言」为零**——C++ 测试代码与既有 C++ 构件测试写法完全一致。

### 第三阶段：完整能力

- Rust 经反射发现/创建/调用、Rust 参与跨进程 RPC、与 C++ 跨进程互操作、与 ArkTS/Python（至少 Python `ctypes`）互操作。

### 第四阶段：健壮性

- 随机接口查询、随机/边界参数、错误返回、非法接口指针防护（`Probe(nullptr)` 必须答 null，`object-model.md` §1 的 Invariant）、引用计数异常（重复 release、成环）、并发创建/销毁、长跑压力（`soak` 一族）、内存泄漏（ASan/LSan）、ABI 一致性（同接口的 C++ 与 Rust 元数据/方法索引逐字节相同）。

---

## 11. 分阶段开发规划

### P0：技术可行性验证（约 2~3 人周）

- **目标**：用最小代价证明「Rust `.so` 能被现有 Runtime 加载、C++ 能创建并调用 Rust 对象」。
- **具体工作**：
  1. 挑一个现成 CDL 接口（小接口，如 `ICallback` 或 `IService`）。
  2. 手写 Rust coclass：`#[no_mangle] extern "C"` 导出 `so*`、手写 C ABI vtable、手写 `.metadata` 段字节（先从 cdlc 生成好的 C++ 构件里把元数据字节原样拷过来）。
  3. 手写 C++→Rust 的 vtable shim（或先验证「反射派发能否命中 C ABI 对象」）。
  4. 由现有 `CoCreateObjectInstance` 创建，C++ 调用 Rust 方法；反向验证 Rust 创建/调用一个 C++ 对象。
- **是否改 Runtime**：**可能只需要验证性小改**——重点是摸清 §8.1 那条「反射派发能不能不读 C++ vtable」。若 C++→Rust 走「直接 vtable shim」这条不需要改 Runtime 的路（把 Rust 对象包成 C++ vtable），P0 可以做到**零 Runtime 改动**；但「反射/RPC 命中 Rust 对象」需要 §8.1 的改动，P0 至少要把这一点验证清楚。
- **交付物**：一个能跑的最小 demo + 一份「P0 结论」记录（哪些路走通、哪条需要改 Runtime、改动量级）。
- **验收**：C++ 创建/调用 Rust 对象、`Probe`/`AddRef`/`Release` 正确、反向一个方向正确。
- **风险**：R2（反射派发的侵入度）、R4（String/Array 边界）。

### P1：Rust 构件开发工具（约 6~10 人周）

- CDL → Rust 代码生成（`RustModeEmitter`）、C ABI 生成、C++↔C shim 生成。
- Rust 构件工程模板（Cargo）、Cargo 与 COMO 构建集成。
- 自动生成 `so*` 注册与元数据、接口适配、类型映射、错误处理。
- **交付物**：不再手写 ABI 适配；一个 `cdlc -gen -mode-rust` 能产出可编译的 Rust 构件。
- **验收**：P0 的 demo 改成「纯生成」，生成物编译并跑过第一阶段测试。

### P2：完整组件能力（约 12~20 人周）

- 多接口、反射、回调、生命周期完整（含 `RefBase` 弱引用档）、RPC、与 C++/ArkTS/Python 互操作、完整测试体系（§10 全四阶段）。
- 稳定 C ABI 规范文档。
- **验收**：Rust 构件通过 §10 第三、四阶段测试，参与一次跨进程 RPC。

### P3：工程化与长期维护（持续）

- ABI 规范、Rust 版本兼容策略（MSRV）、多平台构建（aarch64/riscv64 已有 toolchain 目录 `tools/aarch64` 等）、文档与模板、CI、性能基准、测试自动化。

---

## 12. 工作量估算

> 均为**估算**，且以「单一名熟悉 COMO + Rust 的工程师」为口径；人周为满负荷口径，不含等审批/环境搭建。

| 阶段 | 工作 | 人周 |
|---|---|---|
| P0 | 手写 demo + 摸清反射派发侵入度 | 2~3 |
| P1 | cdlc Rust 后端 + C ABI/shims + Cargo 集成 + 类型映射 | 6~10 |
| P2 | 反射/RPC/多接口/回调/弱引用 + 测试体系 | 12~20 |
| P3 | ABI 规范/兼容/多平台/CI/文档 | 持续（≥8） |

**最小可行体系**（能证明「Rust 是原生构件语言」、可复用）：**P0 + P1，约 8~13 人周**。

---

## 13. 技术风险与应对

| # | 风险 | 等级 | 应对 |
|---|---|---|---|
| R1 | 有人倾向「Rust 直接生成 C++ vtable」（方案 A） | 高 | 用 §3.2 的论证否掉：多继承/编译器 ABI 无稳定保证，且无法成为多语言底座。 |
| R2 | 反射派发（`CMetaMethod::InvokeImpl` 读 vtable）改造比预期深 | 高 | P0 第一件事就摸清；优先「新增分支」而非「重构统一抽象」，保住 C++ 路径零改动。 |
| R3 | 元数据两侧不一致 | 中 | Rust 后端复用 `MetadataBuilder`/`MetadataSerializer`，不另写元数据生成；判据是「字节逐条相同」。 |
| R4 | String/Array 的 C ABI 表示（借用 vs 所有权、与 `SharedBuffer` 纠缠） | 中 | P0 先「借用 + 显式生命周期」；`[out]`/`[out,callee]` 的指针语义照 parcel 模型。 |
| R5 | 跨语言进程内调用多一层间接、性能下降 | 低 | 单继承接口的 C ABI vtable 与 C++ vtable 同序，shim 可优化到近乎零成本；量过再优化（`performance.md` 的纪律）。 |
| R6 | `Arc` 被误当成引用计数 | 高 | §4.2 已点破；生成代码用显式原子计数，`Arc` 仅限内部子状态。 |
| R7 | panic 跨 ABI 崩溃 | 中 | 每个 `extern "C"` 出口 `catch_unwind` + release 构件 `panic=abort`。 |
| R8 | 弱引用/`OBJECT_LIFETIME_WEAK` 语义复杂 | 中 | P0/P1 先 `LightRefBase` 档，P2 再补；语义照 `comoref.cpp` 逐条对。 |
| R9 | 现有 C++ 构件/测试被改动波及 | 低 | C ABI 是加法，回归以「改前改后失败集合逐字相同」为准（`context.md` §7）。 |
| R10 | 引入 GC / 让 Runtime 依赖 Rust | 高 | §8.2 红线：Rust 专有机制全封在构件 `.so` 里，`comort.so` 不 link Rust。 |

---

## 14. 需要优先验证的关键技术问题（P0 必答）

1. **反射派发能否在不读 C++ vtable 的前提下命中 Rust 对象？** —— 决定 Runtime 改动的量级（§8.1），是「零改动走 shim」还是「必须加一条 C ABI 派发分支」的分水岭。
2. **`probe` 的返回形态**（接口头指针 vs 对象指针+偏移），以及 `probe(IID_IInterface)` 的稳定身份如何落在 Rust 单 struct 上。
3. **String/Array 的 C ABI 表示**：借用（零拷贝）是否够用，`[out, callee]` 的指针语义能否原样平移。
4. **C++↔C shim 是静态生成还是运行时生成**，静态生成的代码量与编译组织。
5. **`AddRef/Release` 显式原子计数**在 Rust 里实现 `LightRefBase` 语义的可行性（含 `delete this` 对应的「`drop` + `Box::from_raw`/`funFreeMem`」）。
6. **元数据字节复用**：Rust 构件直接复用 cdlc 生成的元数据字节，验证「两侧 UUID/方法索引逐字节一致」。
7. **release 树 `-fvisibility=hidden` 下** Rust `cdylib` 的符号可见性如何保证（`#[no_mangle] pub extern "C"` + 链接脚本）。

---

## 附：本报告引用的关键源码位置索引

| 主题 | 位置 |
|---|---|
| `IInterface` 定义 | `como/runtime/comotypes.h:156-193` |
| `interface` = `struct`、`Coclass(X)` 宏 | `como/runtime/comodef.h:31-33` |
| `COMO_INTERFACE_IMPL_n` / `_LIGHT_` | `como/runtime/comodef.h:205-860` |
| 引用计数 | `como/runtime/util/comoref.h/.cpp`、`comoobj.h/.cpp` |
| `Object::Probe`（手写 3 路） | `como/runtime/util/comoobj.cpp:36-49` |
| 组件导出符号 / `ComoComponent` | `como/runtime/component/comocomp.h:36-48` |
| 组件加载 | `como/runtime/component/CBootClassLoader.cpp`、`comoobjapi.cpp` |
| 元数据 POD 结构 | `como/runtime/metadata/Component.h` |
| 元数据序列化（base-relative offset） | `como/runtime/metadata/MetadataSerializer.cpp` |
| 反射接口 | `como/runtime/cdl/reflection.cdl`、`como/runtime/reflection/comoreflapi.h` |
| 反射派发（读 vtable + asm） | `como/runtime/reflection/CMetaMethod.cpp:289-399` |
| CDL 语法 | `docs/CCDL.md` |
| CDLC 代码生成 | `como/tools/cdlc/codegen/CodeGenerator.{h,cpp}` |
| 生成 CreateObject/so* / 元数据段 | `CodeGenerator.cpp` 的 `EmitCoclassObject`(537-762)/`EmitComponentCpp`(831-883)/`EmitSoGetClassObject`(964-989)/`EmitMetadataWrapper`(2931-2985) |
| RPC/parcel 线格式 | `docs/ai/rpc.md`、`como/runtime/rpc/` |
| 现有 ArkTS/Python 结论 | `docs/ai/libcore.md:37-38`、`test/llm_device/` |
