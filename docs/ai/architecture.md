# architecture.md —— 分层与模块职责

State: **Current**（与当前源码一致；如果哪天改了请顺手更新这里）

---

## 1. 三层与一条工具链

```text
构建期
  .cdl ──(cdlc)──> 生成的 C++ 源码（含接口类、coclass 的 CreateObject、表达能力的 static New）
               └──> 元数据字节（编进 MetadataWrapper.cpp，随 .so 一起走）

运行期
  ┌─────────────────────────────────────────────────────────────────────┐
  │ 应用 / 测试代码                                                      │
  │    使用 AutoPtr<IInterface>，靠 CID/CID+CoCreate 或 CoGetClass 获得对象 │
  ├─────────────────────────────────────────────────────────────────────┤
  │ libcore.so（一个普通的组件）                                          │
  │    Thread / SyncObject / Monitor 语义（源自 ART 的 Native* 系列）      │
  │    java.lang/java.util/java.io 形状的 Coclass 与 Interface            │
  ├─────────────────────────────────────────────────────────────────────┤
  │ comort.so（Runtime）                                                 │
  │    对象模型 │ 组件加载 │ 元数据/反射 │ RPC(proxy/stub+parcel+通道) │ util │
  ├─────────────────────────────────────────────────────────────────────┤
  │ libzmq / dbus-1 / binder（可选，按构建开关纳入一个或几个）              │
  └─────────────────────────────────────────────────────────────────────┘
```

**Runtime 不知道 libcore 的存在。** 反向依赖不存在。运行时自己的线程一律用原生 pthread。`Thread`、`SyncObject`、`Monitor` 这些能给应用用的是 coclass，住在 libcore 里。

## 2. Runtime 模块职责（`como/runtime/`）

| 目录 | 职责 | 入口文件 |
|---|---|---|
| `component/` | 按 URI 找到并 dlopen `.so`、读出元数据、变成 `Component` | `CBootClassLoader.cpp/h`、`comocomp.h`、`comoobjapi.h` |
| `metadata/` | cdlc 生成的字节 → 内存中的 component 描述 | `Component.h`、`MetadataSerializer.cpp` |
| `reflection/` | `IMeta*` 的实现（`CMetaComponent` … `CMetaValue`）；惰性构建 | `CMeta*.cpp`、`reflection.cpp`、`comoreflapi.h` |
| `rpc/` | 代理/桩、parcel、通道抽象、导出对象注册表、线程池 | `CProxy`、`CStub`、`comorpc`、`registry`、`dbus/`、`ZeroMQ/`、`binder/` |
| `monitor/` | **调试用的运行时监视服务**（经 D-Bus 暴露方法调用记录、CPU/内存抽样等） | `RuntimeMonitor.cpp`、`MarshalUtils.cpp`、`CircleBuffer.h`、`CpuCoreUtils.cpp` |
| `type/` | 值類型：`String`、`Array<T>` / `Triple`、`SharedBuffer`、`UUID`、`TypeKind` | `comoarray.h`、`comostring.h`、`comoshbuf.h`、`comotypekind.h` |
| `util/` | 日志、MemPool、hashmap、Mutex/条件、ThreadStack、CCheckpoint、Addr/U64 校验 | `comolog.*`、`MemPool.*`、`hashmap.h`、`comolock.*` |
| `cdl/` | Runtime 自己的契约（`base`、`comort`、`reflection`、`rpc`、`ComoFunctionSafetyObject`） | `*.cdl` |

## 3. 三条主要路径

### 3.1 组件加载

```text
CoGetComponentMetadataWithPath / CoGetClassInstance("libcore.so", ...)
  → CBootClassLoader::LoadComponent          # 搜索路径只看 LIB_PATH 环境变量
      → dlopen
      → 组件 dllmain 注册 Component（里面带着 cdlc 编出来的元数据字节）
      → MetadataSerializer 反序列化为 Component/Coclass/Interface/Method/Parameter
  → CMetaComponent / CMetaCoclass 供后续惰性使用
```

**Invariant**

```text
Invariant: 组件的搜索路径只来自环境变量 LIB_PATH。
Violation: 在没有 source build/envsetup.sh 的环境里跑任何测试 → 找不到 libcore.so 组件。
Reason:    CBootClassLoader::InitComponentPath 无 LIB_PATH 时退回 getcwd()，而 COMO_ROOT 下没有这些 .so。
```

### 3.2 对象创建

```text
CoclassID (+ ComponentID) → 匹配注册的 Component → IClassObject::CreateObject(iid, &obj)
  → cdlc 生成的 CreateObject：calloc(sizeof(Coclass)) + placement new + AttachMetadata
  → 返回该 coclass 实现的某个接口的指针
```

注意**分配方式**：对象体由 CDLC 生成的 `CreateObject` 用 `calloc` 拿到，最后由 `delete this` 交回，
因此 `RefBase` / `LightRefBase` **必须**提供成对的 `operator new` / `operator delete`（含 placement 版本），
少了 placement new 就无法在某个缓冲区里构造对象。这与平常的 C++ 习惯不同，见 `object-model.md`。

### 3.3 一次调用

```text
同进程（local invocation）
  调用方 → IInterface* 上的虚函数 → 实现                            # 没有 parcel，没有代理

同进程 RPC（RPCType::Local）
  调用方 → CProxy → parcel 打包 →（无传输）→ CStub → 目标方法         # 走 parcel，不走网络

跨进程 RPC
  调用方 → CProxy → parcel 打包 → 通道（DBus / ZeroMQ / Binder）
                              → 服务端起始线程 → CStub → 目标方法 → 回包
```

差别只在「通道」那一段。**改 parcel 布局或 proxy/stub 就等于同时改了同进程 RPC 与跨进程 RPC**，只考虑其中一种是不够的。

## 4. 可选传输与其所有者

| 传输 | 目录 | 构建开关 | 谁启动传输线程 |
|---|---|---|---|
| D-Bus | `rpc/dbus/` | 默认纳入 | `ThreadPoolChannelInvoke` 相关的线程池、dispatcher 池 |
| ZeroMQ | `rpc/ZeroMQ/` | `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable` | `ThreadPoolZmqActor`（TPZA_Executor）；每 worker 自己的 REP socket |
| Binder | `rpc/binder/` | 本树不构建 | — |

三个传输在时间上互不知，但都依赖 `registry.cpp` 的导出对象表与 servicemanager 的名字服务。

## 5. servicemanager

独立进程，服务于名字：服务端 `AddRemoteService(host, name, ...)`，客户端 `GetRemoteService(name)` 拿到 stub。
它有**自己一份**运行时的拷贝状态，所以在跨进程测试里「服务还在 servicemanager 的名字表里」与「服务还能兑现调用」是两件事
（曾经修过一个 bug：客户端 ReleaseStub 把服务从服务端的导出表里删了，名字还在、进程还活着，但调用开始失败）。

## 6. Monitor：两个含义，不要混

```text
como/runtime/monitor/     → RuntimeMonitor：**调试/监视服务**，经 D-Bus 提供「誰調了什麼、CPU/內存抽样」的接口
libcore … Monitor 语义     → NativeMonitor：锁/等待/通知的原语（object-model/memory-and-concurrency 讨论的就是它）
```

同名不同物：讨论「monitor」时先分清是哪一个。

## 7. 头文件如何到达使用者

核心头文件（`comotypes.h`、`comoref.h`、`comoobj.h`、`comointfs.h`…）在实际使用中来自
`bin/target/<配置>/inc/`，其中 `_comointfs.h` 是 **cdlc 生成**的（源码树里没有）。
所以：

* 源码树里找不到某个 `IID_IXxx` 或 `_comointfs.h` 是正常的；看生成目录。
* 改了 `libcore` 的头文件，要把它们部署到 `bin/target/inc` 并重编 `comort`，否则 ABI 不一致。

## 8. 构建期决定的几件事

| 开关 | 影响 |
|---|---|
| `VERSION=rls` | `-fvisibility=hidden`，跨库可见者必须 `COM_PUBLIC` |
| `RPC_OVER_ZeroMQ_SUPPORT_Enable` | 是否把 ZeroMQ 源码纳入构建（configure 时读环境变量） |
| `COMO_WITH_STRESS_TEST` | 是否构建压力测试目标 |
| `COMO_FUNCTION_SAFETY` | 函数调用安全（超时）路径；出货树没有，`aubsan_fs` 树才有 |
