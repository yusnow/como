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
`como/runtime`（不是 libcore），且只在 OOM 下出现；`CoAcquireClassFactory` 本身没有除法，
除零在它内联进去的 `LoadComponent` 里（大概率是哈希表 `% 桶数`，桶数因分配失败为 0）。
**记档不修**：要修先要把「类加载表在分配失败时的空表」定义清楚。

### 5.5 结论

- 分配失败这条路上，「干净的拒答」几乎不存在：早失败 → SIGFPE，中失败 → abort，
  晚失败 → 用例红；
- 想让 OOM 可测，先得把 §5.3 的方向定下来（nothrow / 边界 catch / 接受 abort）；
- 下一批要做的另外两条故障：**线程创建失败**（`pthread_create` 返回 EAGAIN）与
  **RPC 对端中途死亡**（调用进行中 kill 服务），都用同一套「不改代码」的装置。
