# runtime.md —— Runtime（`comort.so`）内部约定

State: **Current**。描述的是当前代码（`como/runtime/`），其中若干不变量是踩过坑之后才成立的。

---

## 1. Runtime 是什么、不是什么

```text
是：对象模型 + 组件加载 + 元数据/反射 + proxy/stub/parcel/通道 + 日志/容器/内存池等基础设施
不是：Thread / Monitor 同步原语的实现者（在 libcore）
不是：垃圾回收器（没有 GC，引用计数就是全部）
不用：libcore 的任何东西（依赖方向严格向下）
```

Runtime 自己的线程一律原生 pthread。没有自己的定时器/ipc/event loop——要的东西都由通道（dbus/zmq）提供。

## 2. 使用者看到的 API 面

`comoapi.h` 就是这张清单：

```text
comodef.h     基本宏（COM_PUBLIC、COMO_INTERFACE_DECL、INTERFACE_ID …）
comotypes.h   Byte/Short/Integer/Long/…、UUID、CoclassID/InterfaceID/ComponentID、IInterface、Triple
comointfs.h   → 它只是 #include "_comointfs.h"（后者由 cdlc 生成）
comoobjapi.h  CoCreateObjectInstance / CoGetClassInstance / CoGetComponentMetadata…（见 §3）
comoreflapi.h IMeta* / IArgumentList 系列
comorpc.h     COMO_WITH_RPC 时才进来：CoCreateStub / CoCreateParcel / RPCType …
```

**Invariant**

```text
Invariant:  使用者实际 include 的头文件来自 bin/target/<配置>/inc（含 cdlc 生成的 _comointfs.h），
            而不是源码树里某个具体的 inc 目录。
Violation:  在源码树里找 IID_IXxx 或 _comointfs.h —— 找不到（它不是源码）。
Reason:     接口清单本身是 CDL 生成的产物。
```

## 3. 组件加载

```text
CoGetComponentMetadataWithPath("libcore.so") / CoGetClassInstance(cid, iid)
  → CBootClassLoader::LoadComponent：只在 LIB_PATH 给的路径里找
  → dlopen → 组件自注册 → MetadataSerializer 把字节变成 Component
  → IClassObject::CreateObject(iid, &obj)
```

**Invariant**

```text
Invariant:  组件的搜索路径只来自环境变量 LIB_PATH；没有它就是 getcwd()。
Violation:  没 source build/envsetup.sh 直接跑任何测试。
Reason:     见 context.md §2：症状是 Cannot find "libcore.so" component，
            接着第一条 como 线程在 Thread::Init → parent->GetThreadGroup SEGV（GetCurrentThread 拿到空 peer）。
```

**注意「同一进程里两份 libcore」**：测试加载的常常是 `bin/target/<配置>` 下的 libcore.so，
而非 hidden 的树里符号会被归并 → `SyncObject` 双重析构之类的退出期 Asan 报告（既存噪声，see testing.md）。

## 4. `type/` —— 值体系

| 类 | 要点 |
|---|---|
| `String` | UTF-32 内部表示（`Char = char32_t`），UTF-8/16 在边界转换；没有 `String(Integer, Char)` 这种构造函数（写了会静默匹配到别的重载并得到空串——曾经因此 debug 半小时） |
| `Array<T>` | `SharedBuffer` 引用计数共享；可以装任意类型，但见下面那条 Traits 约束 |
| `Triple` | `void* mData; Long mSize; TypeKind mType;`——`mSize` 是元素数（design-decisions §6 的 Invariant） |
| `UUID` | 对齐只有 4。**禁止** `*(Long*)&uuid.mData4` / `*(uint128*)&uuid.mData1` 这类取地址强转 |

> **HashMap 的两个隐蔽约束（血泪）**
> * `hashmap.h` 必须在 `comosp.h` / `comoobj.h` **之后** include，否则 `comoarray.h` 报一长串 `Long does not name a type`。
> * `HashMap<K,V>` 的 `V` 不能是「基本类型的指针」：`TypeTraits<T*>::BareType = T`，于是 `HAS_ADDREF_AND_RELEASE<int>` 会实例化 `struct Derived : int` → 编译失败。用接口指针（`IMetaComponent*` 之类）。

## 5. `util/` —— 基础设施

| 文件 | 用途 | 备注 |
|---|---|---|
| `comolog.*` | 日志 | 每线程缓存 tid / 日期串；`Logger::D/E/V/W/Log`。量性能前记得 `Logger::SetLevel(0)` |
| `MemPool.*` | 小块内存池 | `TryToUseMemPool{DONT,MUST,TRY_TO}_USE_MEM_POOL` |
| `hashmap.h` `hashmapCache.h` | 哈希容器 | 见上面的约束 |
| `comolock.*` `mutex.*` | Mutex / 条件 | Runtime 内部用这些；**跨到测试二进制里时要注意**：`Mutex` 不是 `COM_PUBLIC`，release 树下把运行时 `.cpp` 编进测试会链接不到 |
| `ThreadStack.*` | 记录栈端 | 供 GC-less 环境下的栈扫描 |
| `VerifiedU64Pointer.*` | 给指针打包校验 | `gUnfixedMemError` / `gFixedMemError` 计数 |
| `CCheckpoint.*` | 检查点集合 | `COM_PUBLIC` 的 coclass 面 |
| `DebugUtils.*` | `/proc` 读取、调用栈 | 解析需与 `CpuCoreUtils` 同一套纪律（见 §6） |

## 6. `monitor/` —— 不是同步原语，是调试服务

```text
RuntimeMonitor    经 D-Bus 对外提供运行时观测：谁调了什么（唤醒/返回）、线程/CPU/内存抽样
MarshalUtils      把 parcel 里的参数/返回值格式化成人能读的东西（十六进制/数字）
CircleBuffer      环形缓冲：单个方法调用记录满了先 DiscardedRead 再写
CpuCoreUtils      读 /proc/<pid>/status 与 /proc/stat 取内存与 CPU
DbusUtils         D-Bus 侧的辅助
```

> 名字/宪法混淆点：「monitor」在 COMO 里是**两个东西**——这里的服务，和 libcore 里作为同步原语的 `NativeMonitor`。

### 6.1 CircleBuffer 的不变量

```text
Invariant:  「读位置 == 写位置」同时表示「什么都没有」与「没有空位了」，唯一能分清的是 m_bEmpty。
Violation:  DiscardedRead 不判 m_bEmpty、一律按「满了」处理：空缓冲上 DiscardedRead(1) 答 1、
            把读位置挪到写位置之后；此后 GetLength() 按 nBufSize - R + W 报 2 —— 那 2 字节是
            new T[size] 拿到的、从没写过的堆内存，随后被 Read() 当内容交出去。
Fix:        空则答 0；放弃之后不再是满的（同时清 m_bFull，因为 GetLength 先问它）；
            公开方法要加锁（Write 是在持锁的情况下调它的 → 锁必须可重入）。
Invariant:  (1) 一次 Write 能写多少由「还剩几个位置」决定，不由「容量的一半」决定；
                写不下的整段保留它的末尾 —— 最新的那一段正是要趁早留下来的那一段。
            (2) 让出位置只让出「不够的那几个」，而且 DiscardedRead 答 0（里面没有可以让的）
                不等于失败。
            (3) 四个状态（两个位置 + 空/满）的每一次读都取同一把锁。
Violation:  (1) count ≥ 容量/2 一律拒写：32 KB 的日志缓冲里一条超过 16 KB 的行是整条丢掉的
                —— 连它还是空的时候也一样 —— 而 Write 答 0，像 caller 什么都没要。把这条
                限制去掉之后藏在它后面的东西才出来：那几个分支在「写到接近整块」时几何是错的
                （容量 3 写 2 就与对照队列不一致了）。
            (2) DiscardedRead(count) 的 0 答案被当成「让不出来」→ 需要占整块地方的写全被拒。
            (3) Clear/GetReadPos/GetWritePos/isFull/isEmpty 裸读（见 known-issues B4）。
Fix:        (1)(2) Write 改成两趟 memcpy 落进去（最多绕一次），让位改为「只让不够的那几个」，
                超过整块的写保留最新的 m_nBufSize 个；写满整块时落成 m_bFull（GetLength 先问它）。
            (3) 五个查询都取 Mutex::AutoLock（那把锁本来就是可重入的）。
Regression: test/runtime/util/testCircleBuffer（对照模型 × 10 种容量 × 三千步随机 + 最小复现
            + 4 写 1 读并发 + MoreThanHalfOfTheRoomCanBeAskedForWhenTheRoomIsThere）
遗留:       （无）
```

### 6.2 读 `/proc` 的纪律

```text
Invariant:  /proc/<pid>/status 里的字段必须「按名字找」，绝不能按行号；
            读出来的个数要问（返回值的第二个 & 后面的个数），打开的 FILE* 每条路径都要 fclose。
            同样：/proc/<pid>/stat 的**第 2 个字段是进程名，写在括号里**，并且名字内部可以含空格
            甚至含 `)` —— 必须「跳过到最后一个 `)`」再按字段数，绝不许按空格计数。
Violation:  GetProcMem / GetProcVirtualmem 按行号取（VMRSS_LINE 17 / VMSIZE_LINE 13）。
            本机第 13 行是 NStgid、第 17 行是 Kthread → 虚拟内存把「线程组 id」当 kB 报、
            驻留永远答 0（编号取到的是一个 0）。monitor 的内存状态命令就是这么答的。
            get_items 按空格数到「第 14 个字段」(= utime)：名字里每多一个空格，取到的字段就早一个；
            名字含 7 个空格时，utime/stime/cutime/cstime 的位置上站的是 tty_nr/tpgid/flags/minflt。
同类:       sscanf 的返回值被丢 + 结构不初始化；早退路径不 fclose（FD 泄漏）；%s 无宽度；
            sprintf 用 %d 打 unsigned；两个 unsigned 相减可能下溢（后一次读数比前一次小时
            差值是接近 2^64 的数）。已一并修（15664b03）
Fix:        get_items 改成数「几个字段」：用 strrchr 找到最后一个 `)`（名字自己也可以含 `)`，
            而它后面的字段全是数字），从那之后的下一个空格起逐字段前进，越界仍答 nullptr。
Regression: test/runtime/util/testCpuCoreUtils（与 /proc/self/status 自身对照、不存在的进程、
            200 遍后 /proc/self/fd 条目数不变、
            fork 一个 prctl 起「含 7 个空格」名字的子进程，烧够 tick 后睡下，再让本测试用例自己
            按正确的解析读一遍它的 stat 行对照）
Measured:   同一个子进程（自己那行说 980 ms）：改前答 41943950 ms（读到的是进程自己的 flags），
            改后答 980 ms（差 ≤ 一个 tick）
```

## 7. `rpc/`、`reflection/`、`metadata/`

分别见 `rpc.md` 与 `reflection.md`。这里只记一条跨module 的事实：

**Invariant**

```text
Invariant:  反射层的 CMetaMethod / CMetaInterface / CMetaCoclass 可能会被另一线程「根本没触发过构建」的方式使用，
            也会在构建进行到一半时被读。所有公开访问(list[0]非空 之类)都不能作为「已就绪」的依据。
Violation:  CProxy 一边调 GetOutArgumentsNumber（触发构建）一边直接读 cMethod->mParameters[i]，
            param->GetType(type) 解引用空指针 → 跨进程并发客户端偶发 SEGV（参数 ≥2 的方法才会撞到）。
Reason:     见 design-decisions §10。
```

**Invariant（ZeroMQ 线程池的 worker）**

```text
Invariant:  「列表持一份引用」不等于「谁在用谁持一份引用」。`ThreadPoolZmqActor::mWorkerList` 那份随时会给掉
            （管理线程过期、`AddTask` 占槽、`CleanTask` 清空），所以从列表里挑出 worker 的那一侧必须拿到自己的引用。
Violation:  PickWorkerByChannelHandle(hChannel, true) 只交裸指针、不加引用，threadHandleMessage 在锁外用它 →
            正在答的那个请求底下 worker 被 delete（B6）。
Measured:   守护用例 ZeroMQOwnership.WhoeverIsAnsweringHoldsTheWorkerAndNotTheListAlone（test/bug_hunting/zeromq）：
            挑完必须「列表那份 + 1」，CleanTask 之后必须是 1 且仍能读；换回旧契约立刻失败。
```

## 8. 改 Runtime 时的硬约束

1. **不引入新的日志/内存分配/锁到热路径**，先在 `test/bench` 量一下（performance.md）。
2. **不要把「仪式」加到每一次调用上**（每次调用都去查元数据就是典型例子：缓存在 proxy 建成时，不要在热路径重复问）。
3. release 树 `-fvisibility=hidden`：新加的跨库类或函数要 `COM_PUBLIC`。
4. Runtime **不能** `#include` libcore 的东西，也不能假设自己会先于某个组件的静态初始化器跑到（design-decisions §13）。
5. 新加的静态量如果是容器且会在静态析构期被别的线程看到 —— 先问「能不能别析构」（同 §13）。
6. 对「自然现代写法」保持适度怀疑：这套代码有大量 ART 血统与 C 风格的资源管理，改动要贴着现有形状走，不要重塑。
7. **退出期（静态守卫里）不要碰 `thread_local` 容器**，也不要碰属于别人线程的 socket：前者已经开始了自己的析构，后者正在被用 —— 两件都不打听不出错的样子，代价是整段测试「用例全过却被判 FAILED」（known-issues B28 第 3、4 条有读数）。要清理由线程自己在它离开前做；共享的东西则由那个唯一晚于一切的守卫（同 TU 声明顺序）来收。
8. **任何会等的动作都要有上界**：socket linger、`zmq_ctx_term`、等待别的线程 —— 拿不到答案时，退回到「没问过」的代价，永远好过把进程留在退出这一步（B28 第 1 条）。
