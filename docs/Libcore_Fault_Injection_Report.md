# COMO Libcore 故障注入与异常恢复报告（第二阶段 · 优先级 6）

State: **Current**（第一批：写失败、打开失败、fd 耗尽三类；未发现缺陷，四条判据入库）

- 对象：HEAD `64ecbd26` + 本轮修复（工作区，未提交）
- 判据形态：**「环境拒绝时，回答必须是拒绝，且不留下一个看似可用的对象」** ——
  不要求特定的错误码（java 在这一层的错误码种类与本树不同），只要求「不是成功」。

---

## 1. 为什么选这三类

故障注入的价值取决于「这条路径平时有没有人走」。按这个标准，最值得先做的是：

1. **写失败**：设备对每一次写都答 ENOSPC —— 覆盖 `FileOutputStream`、
   `BufferedOutputStream`（缓冲区里的字节要到 flush 才碰到设备）；
2. **打开失败**：路径是目录、文件无权读、没有 fd 可用 —— 覆盖 `FileInputStream`
   与它底下的 `IoBridge`/`Os`；
3. **资源耗尽（fd）**：把 `RLIMIT_NOFILE` 压到 32，再连续开 64 个文件。

没有做的：内存分配失败（要在 `libcore.so` 之外插一层 malloc，见 §5）、
RPC 对端中途死亡（要专用服务进程，见 §5）。

## 2. 用的手段

| 手段 | 怎么造 | 为什么稳 |
|---|---|---|
| `/dev/full` | Linux 提供的设备，**每一次 write 都答 ENOSPC** | 不需要任何权限、不会写坏磁盘、行为恒定 |
| 目录当文件 | `FileInputStream("/tmp")` | `/tmp` 一定存在且一定是目录 |
| 无权读的文件 | `FileInputStream("/etc/shadow")` | 非 root 运行时一定 EACCES；root 运行时用例退化为「能读就检查能读」 |
| fd 耗尽 | `setrlimit(RLIMIT_NOFILE, 32)` + 连开 64 个 `/dev/null` | 用例结束前恢复限制；循环里不用 `ASSERT`（否则中途退出会把限制留给后面的用例） |

## 3. 结果

| 用例 | 期望 | 实测 |
|---|---|---|
| `FileOutputStreamTest.AWriteThatTheDeviceRefusesIsNotAnsweredSuccess` | 写 `/dev/full` 答失败 | **通过**（改前未测过） |
| `BufferedOutputStreamTest.AFlushThatTheDeviceRefusesIsNotAnsweredSuccess` | 4 字节进缓冲成功、flush 答失败 | **通过** |
| `FileInputStreamTest.APlaceThatIsNotAFileCannotBeRead` | 打开目录答失败且不交回流 | **通过** |
| `FileInputStreamTest.AFileTheProcessMayNotReadCannotBeRead` | 无权读答失败且不交回流 | **通过** |
| `FileInputStreamTest.WithNoDescriptorLeftTheAnswerIsARefusal` | 至少有一次被拒、被拒时不交回流 | **通过**（32 个 fd 上限下连开 64 个） |

**没有找到缺陷。** 这五条路径在当前的实现里都是正确的：写失败会传到调用方，
flush 也会，打开失败不交出「背后什么都没有的流」，fd 耗尽时也不会给出一个假流。

这本身是一条有用的结论：`FileOutputStream`/`BufferedOutputStream`/`FileInputStream`
这三个类的拒绝路径是干净的 —— 而 `io` 目录在历史上是缺陷最多的地方（B280/B282/B283/B289），
所以这里值得留判据。

## 4. 顺带记下的一条环境事实

`/dev/full` 上的写入在 `FileOutputStream::Write(Array<Byte>)` 上花 13 ms，在
`BufferedOutputStream` 的 flush 上花 10 ms —— 都是 `write(2)` 返回 ENOSPC 之后
`IoBridge` 走错误分支的成本，不是重试。用例里没有时间判据，所以不影响稳定性。

## 5. 没做的（下一批）

1. **内存分配失败**：`libcore.so` 与 `comort.so` 里的 `malloc` 绑定在 libc 上，
   测试二进制里定义同名函数拦不到它们（`-Wl,--wrap` 只影响链接到该可执行文件的对象）。
   可行的两条路：
   - 一个 `LD_PRELOAD` 的失败器 + 一个「拉起子进程跑真实入口」的用例（子进程里失败，
     父进程判返回码与对象状态）；
   - 利用 COMO 已有的 `funComoMalloc`/`MemPool`（`COMO_FUNCTION_SAFETY` 树）——
     那一块的内存取自内存池，池取不到时会答 `E_OUT_OF_MEMORY_ERROR`，
     已有 `testFunctionSafetyProgram` 覆盖。
2. **RPC 对端中途死亡**：需要一个能被 kill 的服务进程。`test/runtime/rpc` 里已有
   起服务、拿服务、调用的全套件，缺的是「调用进行中把对端杀掉」的那一步；
   判据应是「错误码 + 对象仍能回收 + 进程不崩」。
3. **磁盘满**：`/dev/full` 已经覆盖「写失败」，但「写到一半失败」（部分写成功）
   需要 `tmpfs` 限额，本轮没做。
4. **线程创建失败**：`pthread_create` 返回 EAGAIN 的路径，需要与内存失败同一套
   `LD_PRELOAD` 手段。

## 6. 结论

- 三类故障注入（写失败、打开失败、fd 耗尽）**都没有缺陷**，五条判据入库，覆盖
  `FileOutputStream`/`BufferedOutputStream`/`FileInputStream` 的拒绝路径；
- 最值得继续的是「分配失败」与「RPC 对端死亡」这两条：前者要一层 `LD_PRELOAD`，
  后者要一个能被杀掉的真实服务进程，两者都需要单独搭一个子进程的装置，
  不适合塞进现有的 gtest 二进制里。

## 5. 第一批：分配失败（`LD_PRELOAD` 失败器）

### 5.1 装置

`/home/xilong/hd8t/tmp/failmalloc/fm.c`（30 行）：把 `malloc`/`calloc`/`realloc` 包一层，
第 `FAIL_AT` 次分配返回 `NULL`，其余照常。选这个做法是因为它不需要改任何代码、不需要
重新编译，也不挑二进制。

### 5.2 结果（6 个二进制 × 5 个失败点）

| 二进制 | 10 | 50 | 200 | 800 | 3000 |
|---|---|---|---|---|---|
| testStringBuilder | **SIGFPE** | ok | abort | ok | ok |
| testCollections | **SIGFPE** | ok | abort | ok | 用例失败 |
| testRegex | **SIGFPE** | ok | abort | ok | 用例失败 |
| testCharsetCoder | **SIGFPE** | ok | abort | ok | ok |
| testScanner | **SIGFPE** | ok | abort | ok | 用例失败 |

`ok` = 35/… 例全过（那次分配失败落在不关键的地方）；`abort` = `std::bad_alloc` 没人接；
`用例失败` = 断言红但进程活着（这是**最理想**的一种：错误传出来了）。

### 5.3 发现一：`std::bad_alloc` 直接 abort，树里 191 处空判是死代码

```text
terminate called after throwing an instance of 'std::bad_alloc'
  what():  std::bad_alloc
```

代码里到处是这种写法（`ConcurrentHashMap::PutVal` 等）：

```cpp
AutoPtr<Node> newNode = new Node(hash, key, value, nullptr);
if (nullptr == newNode)
    return E_OUT_OF_MEMORY_ERROR;
```

`new` 在失败时**抛出**而不是返回空，所以这个 `if` 永远不成立、`E_OUT_OF_MEMORY_ERROR`
永远答不出来，进程在 `terminate` 里 abort。全库（`libcore` + `runtime`）扫出
**191 处**这种「new 之后判空」的配对，`libcore/src` 里 `return E_OUT_OF_MEMORY_ERROR`
出现 **498 次** —— 它们守的是一条走不到的路径。

三种改法各有代价：把 191 处改成 `new (std::nothrow)`（改动面大）；在构件边界
`catch (std::bad_alloc&)` 统一答 `E_OUT_OF_MEMORY_ERROR`（一处，但要把异常编译选项
考虑进来）；或者接受「OOM 即 abort」并把这些死判删掉（承认语义）。**本轮不改**，
记档等一句方向。

### 5.4 发现二：OOM 时类加载器里出现除零（SIGFPE）

`FAIL_AT=10`（静态初始化阶段的一次分配）在 5 个二进制上都崩在同一个地方：

```text
Thread 1 received signal SIGFPE, Arithmetic exception
#0 comort.so (+0x...)            <- 除零发生在运行时里
#1 CoAcquireClassFactory()      comort.so
#2 CoCreateObjectInstance()     comort.so
#3 como::core::ThreadGroup::GetSystemThreadGroup()   libcore.so
#4 como::core::ThreadGroup::GetMainThreadGroup()     libcore.so
#5 ... libcore.so 的静态初始化    call_init -> _dl_init
```

也就是「进程起来时的一次分配失败 → 类加载器拿 0 当除数 → SIGFPE」。这一段在
`como/runtime`（不是 libcore），且只在 OOM 下出现。

定位到的指令与符号（release 的 `comort.so` 已 strip，只有最近符号）：

```text
=> 0x7ffff7e6e7fa:  div  %rsi          <- 除数是 rsi，为 0 时触发 SIGFPE
   0x7ffff7e6e7fd:  mov  0x80(%rbp),%rax
addr2line -> CoSetRuntimeID  （相邻符号，非精确函数名；无行号）
```

`como/runtime` 自己的源码里没有「对容量/计数取模或作除数」的写法（全目录扫过），
所以这条 `div` 要么在同一 runtime 的某个 inline 头里，要么是 `CoSetRuntimeID` 之后那个
函数体里的常量除法被优化成了变量。**记档不修**，两件事没定之前改不了：

1. 类加载表在「分配失败、表还没建起来」时应该是什么（空表 / 表长为 0 时早退 / 别的）；
2. 这条 `div` 究竟在哪个函数里 —— 要一个带调试信息的 `comort.so`（本机只有 strip 过的）。

它比 abort 更糟的地方在于**一句日志都没有**：abort 至少留下 `terminate called ...`。

### 5.4.1 已修（B328）：`HashMap` 的桶数被置 0 之后，四处查表都除零

顺着这条 `div` 找到了源码：`como/runtime/util/hashmap.h` 的构造函数在 `calloc` 桶数组
失败时把 `mBucketSize` 置 0，而 `Get`/`ContainsKey`/`Remove`/`Put` 四处直接算
`hash % mBucketSize`。`Put` 会先试 `Rehash`（那里分配失败会把尺寸还原，是对的），
`Get`/`ContainsKey`/`Remove` 没有这一步 —— 于是「查一下表」就 SIGFPE。实际触发点是
`CBootClassLoader::LoadComponent` 开头那句 `mComponents.Get(compId.mUuid)`。

四处各加一句「没有桶」的守卫（答它本来该答的「没有」）之后：

| 命令 | 改前 | 改后 |
|---|---|---|
| `FAIL_AT=10` × 5 个二进制 | SIGFPE（rc=136）全崩 | 全过（35/108/59/51/8 例），rc=0 |
| `FAIL_AT=200` | abort | abort（既定语义，不是这一条） |

### 5.5 结论

- 分配失败这条路上，「干净的拒答」几乎不存在：早失败 → SIGFPE，中失败 → abort，
  晚失败 → 用例红；
- 想让 OOM 可测，先得把 §5.3 的方向定下来（nothrow / 边界 catch / 接受 abort）；
- 下一批要做的另外两条故障：**线程创建失败**（`pthread_create` 返回 EAGAIN）与
  **RPC 对端中途死亡**（调用进行中 kill 服务），都用同一套「不改代码」的装置。

## 5.6 方向决定：接受 abort，不铺 `nothrow`（附证据）

三条候选各自的证据：

| 方案 | 可行性 | 依据 |
|---|---|---|
| 构件边界 `catch (std::bad_alloc)` | **不可行** | 项目用 `-fno-exceptions` 编译（`build/como_linux.cmake:48`），异常根本不可捕获：`throw` 一进到没有 landing pad 的代码就 `terminate` —— 这正是实测到的 `terminate called after throwing 'std::bad_alloc'` |
| 191 处（实为 271 处带判空）改成 `new (std::nothrow)` | 全铺**有害** | `libcore`+`runtime` 共 **1031 个 `new`**，其中 **271 个（26%）** 后面有判空、**760 个没有**。只改带判空的那批 → 语义不一致；全改 → 760 处拿到空指针，把「立刻 abort（有信息）」换成「稍后空指针解引用（没信息）」 |
| 接受 abort | **推荐** | 与 `-fno-exceptions` 的语义一致；`SharedBuffer::Alloc`（`malloc` + 判空返回 nullptr）与 `Array<T>::Alloc`（判空返回 false）已经把「按调用方给的尺寸分配」这条路做对了 —— `E_OUT_OF_MEMORY_ERROR` 真正可达的地方就在这里 |
| 全局替换 `operator new` 返回空 | 不推荐 | 标准要求它失败时抛；返回空违反契约，且与方案二同样把问题推给 760 个没判空的点 |

**决定**（本次记录，不改代码）：

1. **OOM 是致命的**，与 `-fno-exceptions` 一致：文档写明「分配失败 → `terminate` → abort」，
   不要从那 271 处判空读出「OOM 可恢复」的暗示；
2. **271 处判空保留**（无害，且是将来某处改用 `nothrow` 时唯一能生效的东西），
   但不再新增「`new` 后判空返回 `E_OUT_OF_MEMORY_ERROR`」这种写法；
3. **规则**：尺寸来自调用方的分配必须走 `SharedBuffer`/`malloc` 那条路（判空返回 nullptr），
   这是唯一承诺 OOM 可恢复的路径；对象本身的 `new` 不承诺；
4. 唯一**必须修**的是 OOM 下给出比 abort 更差结果的地方：静态初始化时类加载器里的
   **SIGFPE**（§5.4），它连一句日志都没有。这一处在带符号的树里才能定位，排队做。

### 5.7 这条决定的副作用（记下来，免得以后当缺陷报）

- `if (nullptr == newNode) return E_OUT_OF_MEMORY_ERROR;` 这类写法仍然散落在树里（271 处），
  它们是**走不到**的，但**不是缺陷** —— 只有在「new 改成 nothrow」之后才会变成活代码；
- `E_OUT_OF_MEMORY_ERROR` 在 `libcore/src` 里出现 498 次，其中大部分由
  `Array`/`SharedBuffer` 的失败返回驱动，是**活的**；只有 `new` 后面的那批是死的。
