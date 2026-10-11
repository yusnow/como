# libcore.md —— libcore 组件：定位、结构、不变量

State: **Current**。

---

## 1. 定位

```text
libcore 不是 Runtime 的一部分，它是「建在 Runtime 上的第一个、也是最大的一个组件」。
        libcore.so ──依赖──> comort.so        （反向依赖不存在）
```

它由 CDL 契约（`libcore/cdl/…/*.cdl`，277 份）+ C++ 实现（`libcore/src/como/**`，约 380 个 .cpp）组成，
被 `CBootClassLoader` 像任何一个普通组件那样加载。

**仿形对象**：`java.lang` / `java.util` / `java.io` / `java.net` / `java.text` / `java.security`（Android libcore / luni）。
CDL 注释里直说：「…the counterpart of java.lang.Math (see libcore/luni java/lang/Math.java)」。

```text
Invariant:  Java 类里的「静态成员」在 COMO 里声明成普通方法 —— 并且声明在该
            coclass 自己 namespace 下的 Class 接口上（como::core::MathStatic
            ::Class、CharacterStatic::Class、ByteStatic::Class …），由同一个
            coclass 一并服务，不放进实例接口。
Violation:  把它们做成 C++ 的 static 成员函数；或把它们加进实例接口。
Reason:     CDL 没有静态成员，而能力要能「穿过 C++、FFI、ArkTS 和 RPC」——
            静态成员不是一个能被调用的对象成员，只有接口方法才有一个对象身份
            可被 Proxy/Stub 带过边界。Class 接口就是为这件事留出来的位置：一个
            namespace 只能有一份，所以每个 coclass 各开一个，接口里只放它自己
            那一个类的静态方法。常量留在实例接口（E / PI 在 IMath，MIN_RADIX
            等在 ICharacter），与 Byte 那六个类的既有做法一致。
            已按此迁移：Boolean / Byte / Short / Integer / Long / Float /
            Double / Character / Math。仍是老写法（声明在实例接口上）的三处：
            ISystem、IModifier、IClass。
```

> **FFI / ArkTS 边界：待确认。** 本树里没有任何 FFI/JNI/ArkTS 绑定代码，`cdl` 与 `docs/libcore/libcore_gap.md`
> 只在注释里提到这些消费者。能确定的是「公共契约是按可被它们消费的形状设计的」。

## 2. 两层

```text
① 面向应用的一层（coclass / interface）
   Thread / ThreadGroup / ThreadLocal / SyncObject / Runtime / System / Math / Class /
   Constructor / Field / Method / Member / ClassLoader / StringFactory /
   CBoolean CByte CChar CCharacter CShort CInteger CLong CFloat CDouble /
   StringBuilder / StringBuffer / io / util / net / text / security …
        │  nativeapi.h 里的一组自由函数：CreateNativeObject / NativeObjectLock /
        │  MonitorEnter / … Thread.h 里 friend class NativeThread
        ▼
② Native* 一层（源自 Android ART 的一类内部机制，经改写）
   NativeThread / NativeThreadList / NativeMonitor / NativeMonitorPool / NativeLockWord /
   NativeObject / NativeRuntime / NativeRuntimeCallbacks / NativeMapData /
   NativeScopedThreadStateChange / NativeTimeUtils / NativeBacktrace / NativeFaultHandler
```

**这两层的分工务必分清**：① 是给应用层用的 API 面，② 才是线程、锁这些机制的真正实现；两者之间的门寥寥无几，都集中在 `nativeapi.h`。

## 3. 关键不变量

```text
Invariant:  一组 Monitor 语义（wait/notify/重入/递归）完全落在 NativeMonitor + NativeThread 上；
            应用侧的 Thread / SyncObject 只是把调用转过去（COMO_INTERFACE_IMPL_1(SyncObject, Object, ISynchronize)
            里每个方法都只是 CreateNativeObject / NativeObjectLock 之类的一层转发）。
Violation:  在 libcore 上层重写一套锁状态，或在 NativeMonitor 之外另存持有者信息。
Reason:     两边状态若不同步，Thread::Init → ThreadGroup::AddUnstarted → NativeMonitor::Lock 这条路径
            首当其冲出错（历史 UAF 就是发生在这里）。
```

```text
Invariant:  监视器的持有者身份不是一个指针，而是一个「号 + 世代」的 token。
Violation:  任何 owner->GetThreadId() / owner->ShortDump() 这样的解引用（包括只为了打日志的诊断路径）。
Reason:     持有者线程可能已经死了、对象已经释放；线程号又会被后续线程复用 → 另一个线程可以冒充主人。
Fix:        NativeMonitor::mOwnerToken + NativeThreadList::mIdGeneration + NativeThread::GetThreadToken()
            （提交 4b42c82d、3265cf78）。详见 design-decisions §11。
```

```text
Invariant:  每条线程的 NativeThread 由 NativeThreadList 登记；当前线程通过 TLS 拿到属于自己的那一份。
Violation:  自己维护 pthread key，或者期待 pthread_self() 独一无二。
Reason:     pthread_self() 会被反复复用（独立实验：300 条线程拿到同一个值），
            所以 `mPthreadSelf != pthread_self()` 这种判断拦不住「上一任线程的残留指针被下一任线程拿到」这种情况。
```

## 4. 与既有项目文档的关系

| 文档 | 内容 | 用法 |
|---|---|---|
| `docs/libcore/libcore_inventory.md` / `.json` | 公共契约清单：265 interface / 138 coclass / 3160 成员 | `python3 tools/libcore_inventory.py` 重新生成 |
| `docs/libcore/libcore_gap.md` | 相对 java.lang 的缺口、优先顺序、以及被记录的偏差（如超越函数的 ULP 与 OpenJDK 不一致） | 加/改 libcore 公共契约前先读 |
| `docs/issues/libcore-native-thread-uaf.md` | 2026-09-23 记的一条 UAF | **已过期**，见 `known-issues.md` |

## 5. 改 libcore 时要注意

1. **头文件改动要部署**：`comort` 用 `bin/target/inc` 下部署的头文件，头文件改了不重编 `comort` 会 ABI 不一致。
2. **改了 `.cpp` 只 `make comort` 不刷新 libcore**：必须 `make build_libcore`（必要时 touch `libcore/src/MetadataWrapper.cpp` 强制）+ `make comort` + `make install`
   （`install` 末尾会因为缺 `ReferenceTypeTest.so` 报 `Error 1`，是无害的）。
3. **公共契约改动之外还要重新生成 inventory**（`tools/libcore_inventory.py`），否则 `docs/libcore/*` 与现实不一致。
4. **release 树 `-fvisibility=hidden`**：libcore 里被外部测试使用的每一个类都要 `class COM_PUBLIC X`，
   否则链接不到（这一条在 memory 里被踩过多次）。
5. instrumentation：libcore 批发的那些 Coclass（`CInteger` 等）本身就是最舒服的测试对象——
   `test/bug_hunting/*` 里大量用例直接拿 `CID_CCharacter` 做创建/元数据/CDL 边界实验。

## 6. 「Libcore 与 Runtime 的边界」速查

| 问题 | 答案 |
|---|---|
| 想给应用提供一把锁？ | 用 libcore 的 `SyncObject` / `Thread`；Runtime 内部要用就直接用 pthread 或 `Mutex`/`pthread_mutex_t` |
| Runtime 能用 libcore 的类吗？ | 不能 |
| `Thread` 的实现在哪？ | `libcore/src/como/core/Thread.cpp` + `NativeThread*` |
| `monitor`（监视服务）在哪？ | `como/runtime/monitor/`（与 `NativeMonitor` 无关） |
| 有新数据结构要对外? | 先看 libcore 的 `docs/libcore/libcore_gap.md`，那里已经列好了该补哪些 API |
