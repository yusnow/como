# testing.md —— 测试体系与质量要求

State: **Current**。

---

## 1. 测试树

```text
test/libcore/       libcore API 的行为测试（按包组织：como/core/byte、como/core/float …）
test/runtime/       Runtime 的行为测试：array / string / reflection / rpc / util / mutex …
test/bug_hunting/   为「已修的具体 bug」建的守护用例：monitor / reflect / rpcproto / parcel / uuid /
                    collections / concurrency / core / lifecycle / load / metadata / nio / parse /
                    soak / zeromq / invokepool …
test/stress/        大压力驱动器（用法见 docs/StressTest.md）
test/bench/         性能测量（不会被套件跑：名字不以 test 开头）
test/compiler*      CDL 编译器相关的测试
```

**跑它们**：`context.md` §2。

## 2. 怎么登记一个新的 gtest 二进制

按 `test/runtime/util/CMakeLists.txt` 的现有形状新增一组：

```cmake
set(SOURCES15
    testCpuCoreUtils.cpp
)

add_executable(testCpuCoreUtils
    ${SOURCES15})

target_link_libraries(testCpuCoreUtils comort.so ${GTEST_LIBS})
target_include_directories(testCpuCoreUtils
    PRIVATE ${PROJECT_DIR}/como/runtime/monitor)     # 需要 Runtime 内部头文件时
add_dependencies(testCpuCoreUtils comort gtest gtest_main)

COPY(testCpuCoreUtils ${UTIL_OBJ_DIR}/testCpuCoreUtils ${BIN_DIR})
```

`test/test/CMakeLists.txt` 之类会 `add_subdirectory` 进来；`runAllTests.sh` 按 `-name 'test*'` 在 `${OUT_PATH}/test` 下扫。

## 3. 用例命名约定

近期的积累形成了一个**值得继续的约定**：用例名是一句完整的英文陈述，说清「什么条件、应该发生什么」：

```text
WhateverIsWrittenComesBackInThatOrder                        写进去的东西按原样回来
NothingInItIsNothingToGiveUp                                 什么都没有就没有东西可放弃
WhatManyThreadsWriteComesOutInTheOrderEachOfThemWroteIt      多线程各自写的，各自都按顺序出来
AMonitorLeftBehindByAThreadThatIsGoneIsGivenToTheNextCaller   被死了的线程留下的监视器交给下一个等待者
AServiceIsStillThereAfterACallerHasLetGoOfIt                  一个调用方放开服务之后，服务还在
```

比 `testWrite` / `testRead` 好在哪：失败的时候读 `[  FAILED  ]` 那一行就能知道被破坏的是哪一条语义契约。写新用例请照这个来。

## 4. 质量要求：一个 bug 的守护用例要覆盖什么

不要只覆盖正常路径。至少过一遍这张表：

| 类别 | 本项目里的具体做法 |
|---|---|
| 边界 | 空缓冲 / 空数组 / 空 parcel / 容量 0、1、2、3 |
| 异常路径 | 打不开的文件、不存在的 pid、读失败的 parcel、返回失败的方法 |
| 并发 | 多条线程同时到；**以及错峰到达**（见 §5.3） |
| 随机组合 | 差分对照模型 × 多种容量 × 几千步随机；种子打印出来并支持环境变量复现 |
| RPC | 手写包喂给 `stub->Invoke`（`rpc.md` §8）；跨进程则起 servicemanager + service + client |
| 长时间运行 | `test/bug_hunting/soak`（配置 `--duration`）与 `test/stress` |
| 资源泄漏 | 前后对比 `/proc/self/fd` 条目数、`/proc/self/task` 线程数 |
| 压力 | 多种子连跑 N 遍；不要只看一次通过就算 |

**不为了通过测试而改变测试的语义**（这条最容易被违反）：
某个用例有假红时，正确做法是先确认「这份红是不是因为修好的东西被破坏了」；
只有在证明「这条断言本身不能被确定地判」之后，才改判据，并且要把判据改得更准而不是更松。

## 5. 有效技法（本项目已经用过、可以照搬）

### 5.1 差分对照模型（比断言具体数值可靠得多）

找一个简单到不可能错的参照实现，两者跑同一串随机动作，每一步比对**答了什么**与**具体内容**：

```text
CircleBuffer ↔ 「字节队列」模型（同容量、同「放不下就丢最旧的」策略）
  · 容量 3/4/5/8/9/16/17/64/201/1000 × 各三千步随机 Write/Read/DiscardedRead/Clear
  · 种子打印出来，并支持从外部给（CIRCLEBUFFER_SEED）——失败的人可以立刻复现同一趟
```

并发用例要挑**一条加锁后不可能被违反的不变量**当判据，不要拿崩溃率当判据：
`CircleBuffer` 那条取的是「出来的字节数永不多于进去的字节数」（一个字节进去最多出来一次；
让位、清空只会让它变少，不会把字节放回去）—— 加锁时这条不可能破。
**边界（量过的）**：这条守护只在 `assert` 生效的树上成立。release 树是 `-DNDEBUG`，
`assert` 编译掉了，把这几处的锁摘掉之后同一份用例在 release 树跑 **10/10 通过** ——
它看不见这一条；能报告的证据是在 `como_linux_x64_aubsan`（dbg.address-undefined）那棵树上
量的：改前 **8/10 abort**（`Assertion 'm_bFull' failed`），改后 0/10（每轮约 3700 万字节进、
1900 万出）。写完一条并发用例要在 assert 生效的那棵树上去验它能抓住的东西。
「锤多久」要从外部给（`CIRCLEBUFFER_HAMMER_MS`，默认 1200 ms）：撞不撞得上只由时间决定，
而带 sanitizer 的跑一趟的耗时完全是另一回事。

反过来，**不是每一次加锁都能挑出这样一条不变量**：给 `isFull()` / `isEmpty()` 加锁时找不到
「有锁必然成立、无锁必然不成立」的判据（同一时刻两者都为真是唯一的形状，而无锁的裸读未必真能读到一半），
那时要诚实——用例只负责把这两个查询也放进并发巡查（让它们将来若被改动也跑在同一把锁下并不会漏掉），
真正的依据写在类注释里（四个状态的每一次读都取同一把锁），不要造一个能过的假判据来充证据。

### 5.2 与「系统自己知道的答案」对照

```text
CpuCoreUtils 的 GetProcMem / GetProcVirtualmem：
  测试进程自己读 /proc/self/status 里 VmRSS: / VmSize: 后面的数，与函数的回答对照
  （两次读之间内存会变 → 允许半个身位/1 MB 的抖动），并断言「虚拟 ≥ 驻留」。
  这一条抓住了「按行号取字段」那个 bug：驻留答 0、虚拟答的是一个线程组 id。

GetProcCpuOccupy（/proc/<pid>/stat 的 utime..cstime）：
  名字里带空格的进程在这个环境里不存在 → **自己造一个**：fork 之后子进程只做
  prctl(PR_SET_NAME, "a b c d e f g h")（15 字节，含 7 个空格）、忙旋一秒攒 tick、
  然后 nanosleep 永久睡下（读数就此冻结，两次读不会不同）；父进程等 2 秒后，
  测试用例自己按正确解析（跳过到最后一个 ')'）读一遍它的 stat 行做对照，允许差一个 tick。
  子进程里能调的东西很有限：不碰 gtest/流/堆，父进程用 RAII 的 reaper 收（kill + waitpid），
  否则 ASSERT 失败 return 会把它留在 /proc 里。
  改前证据：子进程自己那行说 980 ms，函数答 41943950 ms（读到的是进程的 flags）。
```

### 5.3 并发：错峰到达 + 判据不要用崩溃

```text
· 8 条线程同时到 → 全部看到未构建 → 全部去排队 → 永远撞不到那个窗口（12/12 全绿的假象）
  ⇒ 第 t 条线程放行后再忙等 t*600 ns
· 判据写成「记下每个方法被拒的次数，跑完之后单线程再问一次」：
  「并发时被拒、单线程却答得上」的才算数
  （libcore 里有 24 个方法本来就无法建清单，断言 failed==0 会 100% 假红）
```

### 5.4 /proc 是免费现成的 instrument

```text
崩溃率不可靠，计数可靠：
  ls /proc/self/task | wc -l        线程还在不在
  ls /proc/self/fd   | wc -l        FD 泄漏
  /proc/<pid>/task/<tid>/stat       每线程 CPU（utime+stime 前后差）
把「改前 / 改后」都量化成这些数，再下结论。
```

### 5.5 退出期的东西怎么被测

```text
· 在静态量之后析构的守卫对象里做计数（atexit 不行，它在库静态析构之前就跑完）
· #explicit test 用自己的 exit handler 注册 —— 必须注册在足够早的位置
· 不要指望 Asan 打印完整的栈：退出期的报告永远只有三行
  （symbolize=0 / halt_on_error=0 / fast_unwind=1 / sleep_before_dying 都试过，无效。别再试）
```

### 5.6 怎么让一次「写进 parcel」确定地失败（2026-10-01）

```text
parcel 自己带着一小段缓冲（MAX_BUFFER_SIZE=128），写不下时才问「要不要长大」：
  ContinueWrite() 会拿 desired 去比 ComoConfig::MAX_SIZE_Parcel（默认 4 MB），超了就拒绝。
所以造出确定的写失败不需要任何 IO 或 mock：
  · 全程都不许长大：RAII 把 ComoConfig::MAX_SIZE_Parcel 设成 0（它是全局设置，必须配平还原）
    → 任何越过自带缓冲的 Write* 都失败；头写得下、出参写不下，正好分别命中两条路径。
  · 连头都写不下：再把 SetDataPosition(ComoConfig::MAX_SIZE_Parcel) 推到最后
    （这个值要在设 0 之前读出来，否则推到 0）
    → 第一个 WriteInteger 就必须长大，于是失败。
测试一侧的 RAII 类叫 WithoutRoomToGrow（test/bug_hunting/rpcproto/main.cpp）。

踩过的两个坑（都会把用例变成在测别的东西）：
  · 把请求字节 SetData 进 parcel 本身也是一次 Write —— 请求包必须在「拿走余量」之前建好，
    否则拿不到 rc=0x80000002 而是一段毫不相关的失败。
  · 拿来做对象的东西本身是有状态的：StringTokenizer 的每个 token 只给出去一次，
    「先在有余量时调一次做对照、再在没余量时调一次」必须换成两个同类对象，
    否则第二次问到的是 NoSuchElement（0x80010900）而不是「写不成立」。

用例：RPCProto.AnAnswerThatHasNoRoomForItsBeginningIsNotHandedOver
      RPCProto.AnAnswerThatHasNoRoomForItsResultIsNotHandedOverEither
改前：ec=0x0（NOERROR）且 resParcel 非空 —— 半截的答案照样被交给调用方；
改后：失败被传递且调用方拿到的是空 parcel（一份 bytes 都不发）。
```

### 5.7 让「对象自述的长度」与「它真有的内容」不一致（2026-10-02）

```text
一批 bug 长在同一个形状上：代码先拿到「有多少个」，再走出去找第 n 个，却从不问
「走查找没找到」。要稳定地压出这一类，需要一种办法让这两个数不一致，而不是靠随机值碰。

libcore 的文本类给了现成的一把钥匙：SetLength(n) 把长度抬到 n，多出来的填 NUL；
而 NUL 正是所有走查的终止条件。于是 mCount 说 10、字节里只有 3 个字符 ——
「找一个不存在的位置」就成了确定发生的事，而不是概率事件。

  StringBuilder sb("abc"); sb.SetLength(10);
  sb.Delete(0, 5) / sb.Substring(1, 5)   →  走查走到第 4 个就停了

判据要看三样，不要只看崩不崩：
  · Delete 的修复前是 ASAN negative-size-param（两个未初始化的指针算出的长度）
  · Substring 的修复前只是「答了 NOERROR、交出不存在的文本」（断言 FAILED），
    它的 strlen 越界要等缓冲区里恰好没有 NUL 才发生 —— 随机压测里崩过一次
  · Insert(Array<Char>, offset, len) 是另一条独立的原因（totalByteSize = 应为 +=），
    要用「每个字符三字节」的字符去打，一字节的字符会让缓冲区恰好够大而假绿

用例：ReflectStressFault.{APlaceThatIsNotInTheTextIsAnsweredAndNotWalkedInto,
      WhatIsTakenOutOfATextThatIsNotAllThereIsAnswered, CharactersPutInAreAllGivenRoom}
```

### 5.8 改了生成器之后，怎么让整棵树真的换掉生成物（2026-10-03）

```text
cdlc 的 add_custom_command 没有 DEPENDS 到 .cdl：改了生成器，什么都不重新生成。
而生成物在每个「要元数据的目录」里各有一整份（libcore/src、system/entrypoint、每个
test/<dir>、samples/...），一份 450~600 个文件，全树约 6 万个。
只删少数几个「触发文件」换来的就是「有的目录新、有的目录旧」的混合树 —— 编译得过
（旧目录里的调用点还是老写法、老签名），但测的不是一回事：同一份 libcore.so 面前，
一半调用方按新签名进去、另一半按老签名进去。实测就是这样漏掉过调用点
（test/support 的 ToArray(&objArray)、collections 的 Arrays::CopyOf(..., &out)）。

可靠做法（别省）：删掉整棵树的生成物再重来
  find out/target/<tree> -type f \( -name "_*.h" -o -name "_*.cpp" -o -name "como.*.h" \
       -o -name "como.*.cpp" -o -name "MetadataWrapper.cpp" -o -name "libcore.cpp" \) \
       -not -path "*/CMakeFiles/*" -delete
  cd $OUT_PATH && cmake . && make -j16 -k      # 第一遍必有错，正常
  make -j16 -k                                 # 第二遍

为什么第一遍必有错：mode-client 的目录是拿 -metadata-so bin/target/<config>/<Xxx>.so
生成的，而那个 .so 是同一遍 make 才装过去的 —— 生成跑在编译之前，于是头文件还没生成
就开始编：fatal error: como.demo.CFoo.h: No such file or directory。第二遍就好
（实在不行照 build.make 里那条命令手工跑一次 cdlc）。

判据不看「编译过没过」，看生成物的时间戳是不是同一批：
  find out/target/<tree>/libcore/src -maxdepth 1 -type f -printf "%TY-%Tm-%Td_%TH\n" \
       | sort | uniq -c | sort -rn
```
### 5.9 让一个服务进程「从 main 退出」：30 行 LD_PRELOAD（2026-10-03）

退出期的问题最难造，因为**服务进程卡在 `CzmqProxy` 里，没有东西可以 signal**：给它 SIGTERM 就直接死，
不走静态析构（也就是不看 `__cxa_finalize`）；而套件里的服务进程都是被 `pkill` 掉的，所以这一类 bug
从来没被测到过。

不用改那个二进制，也不用写新的测试二进制 —— `LD_PRELOAD` 一个构造函数里起线程轮询标志文件、
见到就 `exit(0)` 的小库即可（`exit()` 会跑 atexit 与 `_dl_fini`，而运行时的 manager / handler 线程
还活着，正是崩溃现场的形状；`_exit()` 不行）：

```c
static void* WaitForTheFlagAndThenLeave(void*) {
    while (0 != access("/tmp/stop_now", F_OK)) usleep(20 * 1000);
    exit(0);
}
__attribute__((constructor)) static void Install(void) {
    pthread_t t; pthread_create(&t, NULL, WaitForTheFlagAndThenLeave, NULL); pthread_detach(t);
}
```

    gcc -shared -fPIC -o /tmp/stopper.so /tmp/stopper.c -lpthread
    LD_PRELOAD="$(gcc -print-file-name=libasan.so):/tmp/stopper.so" <service> &   # libasan 要在前
    <客户端循环调> ; touch /tmp/stop_now

脚本（双进程现场，10~20 轮）：`/home/xilong/hd8t/tmp/como-probe/teardown_probe.sh`（临时文件一律放
`/home/xilong/hd8t/tmp`，不要放 `/tmp`）。判据是**服务进程自己的退出码与它输出里的
Asan 报告条数**，不是崩溃率。两个坑：(1) 客户端循环一次都没进是因为停止标志文件写在循环前面了
（`until [ -f flag ]` 才对）——先确认服务端日志里有 `Invoke Me`，否则量的是空现场；
(2) 服务进程要用同一棵树的 `servicemanager`，且它是另一个进程，改完 `libservicemanager.so` 之后要重起。

这台探针的价值在于「退出时还在跑的是运行时自己」：`test/bug_hunting/zmqpool` 那台已被证明量的是
它自己的 feeder 线程（feeder 在退出时停掉后 0/12）。用它量出来的是 B21（10/10 确定，不是率）。

**2026-10-03 晚起它也是 B5 那台尺子**：HEAD 下 30 轮 × 2 客户端能出 1 次 `__cxa_finalize` 内部
SEGV（形状逐字一致，见 known-issues B5）—— 这条以前只能靠运气撞。拿它比较两个版本时的三条规矩：
(1) 每边至少 30 轮，一次只出 1~3 次，10 轮什么都说明不了；
(2) 判据分**类型**记（这条 SEGV / `attempting double-free` / 「服务进程不退」HANG / SIGABRT），
   不要只记「崩了几次」—— 本轮就是靠类型才把「`elog_deinit()` 多出一种 SIGABRT」看出来的；
(3) 先确认它对「析构里多等一会儿」不敏感：旧代码 + `~Logger()` 里干等 20 ms 的对照是 0/30，
   所以后来看到 5/30 时，那个变化是有信息量的，不是「多等了一下」。

### 5.10 拆到哪一个库时还有谁在跑：插桩 `__cxa_finalize`（2026-10-03）

§5.9 那台探针回答的是「崩不崩」（一个率），而退出期真正要问的是**确定的一句话**：
「`comort.so` 被拆完的当下，还有几条线程在跑，它们各自等在本库的哪个静态量上」。
不用改二进制、不用 gdb（gdb 一挂时序就变了），`LD_PRELOAD` 一个插桩库即可 —— 它拦三个符号：

- **`__cxa_finalize(d)`**：`_dl_fini` 是逐个库调它的（**C++ 静态析构就是在这里被跑的**，不是
  atexit 那一趟 —— 这一点被下面的对照直接证实了）。桩在调真身**之前**数一遍线程、**之后**再数一遍：
  只在「之后」才消失的那些线程，就是「本库被拆的时候还在本库里跑」的那些。
- **`pthread_create`**：出来的线程一律 `pthread_setname_np` 成 `cxw_N`。
  `dladdr(fn)` 在这里**给不出名字** —— 运行时的线程入口是文件内 static，不在动态符号表里，
  六条线程的 `fn` 还全是同一个地址。所以只能编号 + 把入口地址写进日志，事后用 `addr2line`。
- **`exit()`**：顺手记一次「exit 刚被调用」那一刻的全貌。

每条线程除了名字，还读 `/proc/self/task/<tid>/syscall`（**当前正卡在哪个系统调用上、参数是什么**）：
`202 0x...46ec` 是 `futex`、`7` 是 `poll`、`232` 是 `epoll_wait`、`0` 是 `read`。
然后**把这个 futex 地址换成符号** —— 这一步才真正认出线程是谁：

```bash
# 桩在 exit() 时把 /proc/self/maps 留下来；comort.so 的 rw 段是
#   751edc56f000-751edca72000 rw-p 0096e000  .../comort.so
#   751edca72000-751edca82000 rw-p 00000000   （紧随其后的匿名段，.bss 的尾巴，仍属于这个库）
python3 -c "print(hex(0x751edca746ec - 0x751edbc00000))"     # → 0xe746ec
nm -nC .../comort.so | awk '... 0xe74c00 <= v <= 0xe75600'   # → 落在 ThreadPoolZmqActor::pthreadCond
```

三个坑：(1) `/proc/<tid>/syscall` 里 fd 是**十六进制字符串**（`0x10`），要 `strtoul(..,16)`
再拼 `/proc/self/fd/<n>`，否则 `readlink` 永远失败；(2) 数线程的那条线程**自己也在表里**
（它正卡在读那个 syscall 文件上），别把它当成运行时的线程；(3) 日志是 `O_APPEND`，每轮开跑前要 `rm`。

**量出来的东西（全部是确定的，不是率）**，服务进程 `testRPCZmqSrv` + 客户端一直在打：

| 时刻 | 还在跑的 |
|---|---|
| `exit()` 刚被调用 | main（poll）、`cxw_1`（futex = `ThreadPoolZmqActor::pthreadCond`，即 manager）、`cxw_2`（poll，5 s 超时，即 handleMessage）、`cxw_3`（futex = elog 的 `output_notice`）、libzmq 的 Reaper/IO 两条 |
| `comort.so` 析构**之前** | 同上 |
| `comort.so` 析构**之后** | `cxw_1`/`cxw_2` 没了（被 `sStopTheThreads` 那个守卫 join 掉） —— 证实了「C++ 静态析构确实是在 `__cxa_finalize` 里跑的」；**`cxw_3` 还在**，它等的那把 futex 正是 `comort.so` 自己的 `output_notice`（→ B22） |

另外顺手排掉一个猜想：插桩 `__cxa_atexit` 抓「已经在拆库了还有线程在登记析构」这样的事
（`__cxa_finalize` 一边走那张链表、另一边有人往里加，正是「链表被踩坏 → 脏指针」的形状），
3 轮 × 0 次。**没有抓到不代表没有**，但不要再靠 3 轮去断言它。

量具（源码 + 已编好的 .so + 单轮脚本 + 统计脚本）在 **`/home/xilong/hd8t/tmp/como-probe/`**
（`cxawatch.c` / `cxawatch.so` / `cxawatch_run.sh` / `check_after.sh`，停止用的 `stopper.so` 也在那里）。
临时文件一律放 `/home/xilong/hd8t/tmp`，不要放 `/tmp`。

### 5.11 改了 `.cdl` 之后，怎么让生成物真的换掉（2026-10-05）

§5.8 说的是「改了**生成器**」；这一条是「改了 **.cdl**」，坑不一样，而且更安静。

```text
三处各有一份生成物，但只有构件的那一处依赖 .cdl：
  component/  -mode-component  DEPENDS 到 .cdl            → 改 .cdl 会重生成
  service/    -mode-service    -metadata-so <那个 .so>      → 不依赖 .cdl
  client/     -mode-client     -metadata-so <那个 .so>      → 不依赖 .cdl
```

于是「改了 .cdl 只重编构件」这一步是**静默失效**的：服务和客户端那两份生成物还是旧的，里面
写死的 CID 还是旧的。症状不是编译错误，是运行时的空指针 —— 客户端拿旧 CID 去问，构件的
`soGetClassObject()` 交不出类厂（`NOERROR` + 空对象），`CoAcquireClassFactory` 接着
`object->AttachMetadata()` → SEGV at 0x0。

同时 **`.cdl` 里不要手写 `uuid(...)`** —— 手写的值与 cdlc 自己算的那一份不是同一个数，
两侧各信一个就是上面那个崩。cdlc 不写就用 `CityHash128(名字)` 现算，是确定性的
（`uri(...)` 要留，构件的 .so 名字从它来）。

可靠做法：改完 .cdl，把这三处的生成物**都**删掉再重编（两棵树都要删）

```text
for T in como.linux.x64.rls como.linux.x64.dbg.address-undefined; do
  for d in componentMonitorZMQ serviceMonitorZMQ clientMonitorZMQ; do
    D=out/target/$T/test/runtime/rpc/$d
    rm -f $D/RPCTestUnitMonitor.{h,cpp} $D/_como_test_rpc_*.{h,cpp} \
          $D/RPCTestUnitMonitorPub.cpp $D/MetadataWrapper.cpp $D/_cdlc_generated_all.{h,cpp}
  done
  rm -f bin/target/$T/RPCTestUnitMonitor.so
done
```

判据：三处生成物里的 `COCLASS_ID` 逐字相同（各目录的 `RPCTestUnitMonitor.h` /
`_como_test_rpc_*.h` 里 grep），不是「编译过了」。


### 5.12 并发用例里不要用 `std::vector<bool>` 记「谁做到了」（2026-10-08）

```text
`std::vector<bool>` 是位压缩的特化：它把值存在字的**位**里，于是 N 条线程写 N 个
不同的下标，写的是**同一个字节** —— 先写的会被后写的整字节写回盖掉。

症状极具误导性：断言报的是「agent 0 没有到达设备」，看上去是被测的运行时在并发
下偶发失败；实际上每次都到了。定位的办法是在被怀疑的那几步上各打一个点 —— 本例
在 Arrive 的三步上打了点（并且用 strings 确认那几个点确实编进了二进制），10 次
失败里**一次都没触发**，于是「没到」不是没到，是「到了」这个事实被写丢了。

改法：std::vector<char>（每个元素自己一个字节，写就是整个写），
或 std::vector<std::atomic<bool>>。判据：改前 10 次里 3 次失败，改后 10 次 0 失败。

同一次里其余的 vector<int> 都不受影响 —— 不同下标是不同的地址，不会互相盖。这
正是它难查的地方：同一个用例里只有「是否到达」这一路在丢。
```

### 5.13 让分配失败：LD_PRELOAD 一个会拒绝的 malloc（2026-10-08）

```text
Runtime 里有一整类错只在「要内存没要到」的时候才存在，而它平时从不发生，所以
没有任何现有测试走得到。让 malloc 按需说「没有」，那类错就变成可问的：

    gcc -shared -fPIC -o mallocfail.so mallocfail.c -ldl
    LD_PRELOAD=./mallocfail.so MALLOCFAIL_SIZE=1 MALLOCFAIL_EVERY=1000 ./testBugHuntParcel

开关：MALLOCFAIL_SIZE（只拒绝 >= 该大小的）、MALLOCFAIL_EVERY（每 N 次拒绝一次）、
MALLOCFAIL_AFTER（头 N 次放过，让程序先把环境搭起来）、MALLOCFAIL_LOG。
判据不是「有没有崩」，而是「答成功的时候是不是真的把东西交出来了」—— 一个答
NOERROR 却什么都没给的函数比崩更难查。

三个坑（都踩过）：
1. LD_PRELOAD 里 libasan 要放在**后面**。写 "$(gcc -print-file-name=libasan.so):mallocfail.so"
   的话，malloc 先解析到 libasan 那份，钩子根本不会被调到（表现是 0 次拒绝、用例
   莫名全绿 —— 假绿）。
2. 让**所有**分配失败，进程会先死在别人手里：libzmq 拿到 NULL 就抛 bad_alloc
   （socket_base.cpp FATAL ERROR: OUT OF MEMORY），被测的那行根本没走到。要**稀疏**
   注入（EVERY=1000 这种），让失败只在被测的循环里偶尔落一次。
3. 带 ASan 的树里，ASan 自己也靠 malloc，全拒会让它自己先死。判据类的注入实验放在
   release 树跑更省心。
```

### 5.14 变异脚本自身的两个「假绿」坑（2026-10-23）

```text
1. subprocess.run(cmd, shell=True) 用的是 /bin/sh，而本机是 dash：里面没有 source，
   于是 `source build/envsetup.sh && ...` 当场 127 退出，测试根本没跑 —— 五组变异
   一致报「RED 127」，看起来像全都抓到了，其实一行都没执行。一律加
   executable="/bin/bash"。判据：RED 那一列要打印出具体的 FAILED 用例名。

2. 变异脚本里 `make libcore | grep ...` 这样接管道时，make 的退出码不是管道的退出码；
   如果这一组把代码改坏了（编译失败），脚本照样 cp 上一份 .so 去跑测试，于是
   「绿」是旧库的绿。**编译失败必须当场报出来并跳过这一组**，而不是拿旧库下结论。
   本轮的教训：一组变异编译失败 → 报告 GREEN；随后「恢复后跑基线」显示 43 passed +
   1 failed，才发现最后那次 rebuild 也没真的成功（拿的是上一组的 .so）。

3. 变异构造本身也要能编译：把一段循环的开头换成另一个循环、留下后面的 `left--`，
   就是「undeclared identifier」。改整块，不要只改第一行。

4. 用例里「先断言、后放行」会让变异变成「跑到永远」而不是「红」：一个用 HeldBody 占住
   池子唯一线程的用例，若在 `LetGo()` 之前 ASSERT 失败而提前 return，池子的析构会一直
   等那条线程（`~ThreadPoolExecutor` 要等 mThreadCount 归零，而中断唤不醒 cv 上的
   HeldBody），进程永远不退，脚本只看到 124。**先放行、把池子收掉，再断言**（本轮
   `WhatAHandlerThatRunsItHereIsHanded` 就是这么改的）。
```

### 5.15 给公开接口**加一个方法**会移动后面每一个方法的位置（2026-10-24）

```text
比「改了 .cdl 之后生成物不刷新」更凶的一种：接口的方法表是**按声明顺序排的槽位**，
在 `IsTerminated` 与 `AwaitTermination` 之间插一个 `IsTerminating`，后面每一个方法
（含 `AwaitTermination`、`Submit`……）的槽位都往后挪一格。凡是拿**旧的**生成头编出来的
测试二进制，调 `AwaitTermination` 就落到隔壁的槽上 —— **编译期一点提示都没有**，运行时
把别的函数的参数当自己的用。

症状（本轮实测）：`comoConcurrentSoak` 崩在
`ThreadPoolExecutor::AwaitTermination(long long, ITimeUnit*, bool*)`，反汇编是
`call *0x30(%rax)` 而 `rax=0` —— 也就是对着一个空的对象调虚函数；寄存器里 `rdi` 是**栈地址**
（那个 `AutoPtr<ITimeUnit>` 变量本身），也就是说落到的那个函数把「`ITimeUnit*` 参数」当成了
别的东西。**用 HEAD 的测试源码也照样崩**（崩的是 .so 与旧头之间的布局错配，不是测试的新代码），
这一点最容易把人引到「是不是我刚改坏了」上去。

判据与做法：
1. 改完任何公共 .cdl，**把每个用到那个接口的测试目录**里的 `libcore.cpp` 与
   `_cdlc_generated_all.{h,cpp}` 挪走再 make（`mv` 可用，`rm` 会等审批）。找目录：
   `grep -rl "IExecutorService\|IThreadPoolExecutor" --include=*.cpp test/` 之类。
2. 判据不是「编译过了」，而是那个目录的生成头里有新方法、且测试跑得过。
3. **`comoConcurrentSoak` 不在 `runAllTests.sh` 里**（套件按 `-name 'test*'` 找二进制），
   所以它坏了全套也报绿 —— 动过线程池就手跑一遍：
   `./comoConcurrentSoak --duration 120 --threads 8 --seed <n>`，看 `bodies not run 0`。
```

### 5.16 用 TSan 树验并发（2026-10-24）

```text
建树（只要三个目标就够，别整树 make）：
  source build/envsetup.sh
  export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
  como_linux_x64_tsan          # OUT=out/target/como.linux.x64.dbg.thread
  cd $OUT_PATH && cmake .
  make -j16 libcore && make -j16 comort && make -j16 testExecutor

跑（ASLR 必须关，否则 TSan 开局就 "unexpected memory mapping"）：
  export LD_LIBRARY_PATH="$BIN_PATH:$OUT_PATH:$OUT_PATH/system"
  setarch x86_64 -R env TSAN_OPTIONS=\
    "halt_on_error=0:detect_deadlocks=0:exitcode=0:log_path=<空目录>/r" \
    ./testExecutor --gtest_output=xml:<某处>.xml

两条都是实测踩出来的：

1. **必须 detect_deadlocks=0**。本库给**每个对象**一份自己的 mutex，TSan 的死锁检测器只有
   64 个位置（`sanitizer_deadlock_detector.h:67`），跑到第 65 把锁就
   `FATAL: ThreadSanitizer CHECK failed ... (0x40, 0x40)` 然后 `internal__exit` —— **进程
   静悄悄没了，gtest 汇总一行都没有**，看起来像「某个用例把进程搞死了」。实测：不带这个参数，
   `testExecutor` 跑到第 33 例（`ManyThreadsHammeringOnePoolAtOnce`）就死；带上之后 51/51。

2. **结果读 `--gtest_output=xml:`**。TSan 收尾走的是 `internal__exit`，绕过 stdio 的 flush，
   所以 stdout 尾巴（`[  PASSED  ] N tests`）可能整段丢掉。XML 是在 `RUN_ALL_TESTS` 返回前
   写的，可靠：`<testsuites tests="51" failures="0" ...>`。

看报告的分辨力：`grep '^SUMMARY' r.* | sort | uniq -c` 看「竞态发生在哪个函数」，
再看每条块的 `#0` 帧 —— **两者都不落在被验的类里，才算这一类干净**（栈里出现某个类的帧，
只是说明它调了别人）。

**2026-10-24 的底账（`testExecutor` 51 例跑完，0 例失败）**：报告里**没有一条**的摘要或
`#0` 帧落在 `libcore/src/como/util/concurrent/ThreadPoolExecutor.cpp` —— 线程池自己的成员
（含新加的交割位 `mHandover` / `mIdleCount`，都挂在 `mMutex` 上）是干净的。跑出来的都是
**既存的运行时级**：

| 摘要 | 条数 | 位置 |
|---|---:|---|
| double lock of a mutex | 1963 | 运行时的监视器（每个对象一把可重入 mutex，重复加锁在它自己看来是正常设计） |
| data race in `operator delete(void*)` | 23 | `tsan_new_delete.cpp:126`（释放与读撞） |
| `RefBase::operator delete` / `~RefBase` | 18 / 13 | `comoref.cpp:1288` / `:920` |
| data race on vptr (ctor/dtor vs virtual call) | 18 | `core::Thread::~Thread()`（测试自己的 Thread 对象） |
| ~~`mWorkerList.size()`~~ | ~~2~~ | **2026-10-24 已修**（`reserve` 挪到建线程之前，见 B100）；改后 0 条 |
| ~~`signal_` / `ZMQ_RCV_TIMEOUT`~~ | ~~2~~ | **2026-10-24 已修**（换成原子，见 B99）；改后这两条不再出现 |
| `NativeThread::Destroy` / `ShortDump` / `EndThreadBirth` / `NativeMutex::ExclusiveLock` | 各 1 | 线程簿记与 mutex 包装 |
| `elog_port_output_lock` | 1 | EasyLogger |

这些是下一批线索（尤其 `comoref.cpp` 那三条与 `Thread::~Thread` 的 vptr 族）。

**「一次报很多条」的那一族要横向验一下是不是本类独有**：`~Thread` 的 vptr 竞态在 executor 套件里报
19~22 条，看着像线程池的问题；换成纯线程的 `testThreadCli`（不碰线程池）同样报 10 条、形状一致，
于是结论改成「运行时的线程收尾与引用计数那一族，与线程池无关」。**做法：换一个最小、不相关的
二进制跑同一个 TSan 配置**，比读代码猜快得多。

**把 TSan 变成门禁（2026-10-24，`tools/tsan.supp`）**：报告太多就等于没有报告。现在有一条
可用的判据：抑制掉「已知且已解释」的那几族，**新出现的竞态必须让门禁失败**。

```text
setarch x86_64 -R env TSAN_OPTIONS=\
  "suppressions=tools/tsan.supp:halt_on_error=0:detect_deadlocks=0:report_mutex_bugs=0:\
   exitcode=66:log_path=<空目录>/r" ./<二进制>
判据是 rc（0 干净 / 66 有报告）+ 报告文件里的 SUMMARY，不是 stdout。
```

三条参数缺一不可，都是踩出来的：

1. **`detect_deadlocks=0`** —— 本库每个对象一把 mutex，TSan 的死锁检测器只有 64 个位置，
   第 65 把锁就 `CHECK failed` 并 `internal__exit`（§5.16 开头那段）。
2. **`report_mutex_bugs=0`** —— 监视器本来就是「同一把 pthread mutex 被同一线程再拿一次」，
   每条重入都被报成 `double lock of a mutex`（一轮 1900 条）。**抑制文件压不住这一类**：
   报告里的栈是 `__gthread_mutex_lock`（内联在测试二进制里），没有库函数名可匹配。
3. `suppressions=tools/tsan.supp` —— 剩下的运行时族（引用计数收尾、`SharedBuffer`、
   原生线程簿记、EasyLogger 的锁）逐条带理由写在文件里；**每一条都写了为什么，等理由过期
   就该把它拿掉**。

**门禁真的会绊人（哨兵验证）**：在 `ThreadPoolExecutor::Work()` 里临时加一个非原子的全局
计数器自增（两个工作线程抢它），门禁立刻 rc=66，SUMMARY 精确指向
`ThreadPoolExecutor.cpp:1280 in ThreadPoolExecutor::Work`；撤掉后 rc=0。**抑制没有把真问题
一起吞掉**，这一点是这套东西能不能用的分界。

现状：`testExecutor` 51/51、`testThreadCli` 11/11、`testArrayBlockingQueue` 11/11、
`testConcurrentLinkedQueue` 36/36 都 **rc=0、零报告**；`testConcurrentHashMap`（47 例）与
`testLinkedTransferQueue`（14 例）**还没有压平**。ConcurrentHashMap 那条路 2026-10-24 加了表发布的序号，
表拷贝那一族报告（`comoarray.h:322-324`、`:854`）随之消失，剩下的是 seqlock 自身的读写
（`Transfer` / `AddCount` / `TabAt` 各 1-2 条）—— 手写 seqlock 无法被 TSan 建模，属预期，
**不要用 `atomic_base` / `Transfer` 这类名字去压**，那会把真问题一起压掉。

**门禁扫过哪些二进制（2026-10-24 的完整底账：34 个 gtest 目标全扫过）**：
干净（rc=0、零报告）**25 个** —— `testExecutor`、`testThreadCli`、`testArrayBlockingQueue`、
`testConcurrentLinkedQueue`、`testConcurrentLinkedDeque`、`testBlockingQueue`、
`testSemaphore`、`testPhaser`、`testCountDownLatch`、`testSkipList`、`testCopyOnWrite`、
`testTimeUnit`、`testThreadLocalRandom`、`testConcurrentHashMap`（2026-10-24 收口：表 / nextTable /
cells / 桶槽 / `mSizeCtl` / `mBaseCount` / `mCellsBusy` / `mTransferIndex` / 格子的 `mValue`
全部统一成原子访问），以及 atomic 一包的全部 11 个（`testAtomicBoolean`、`testAtomicInteger`、
`testAtomicIntegerArray`、`testAtomicLong`、`testAtomicLongArray`、`testAtomicMarkableReference`、
`testAtomicReference`、`testAtomicReferenceArray`、`testAtomicStampedReference`、`testLongAdder`、
`testDoubleAdder`）。

还有报告的是 **10 个**：`testLinkedTransferQueue`、`testSynchronousQueue`、
`testPriorityBlockingQueue`、`testDelayQueue`、`testLinkedBlockingDeque`、`testCyclicBarrier`、
`testExchanger`、`testStampedLock`、`testReentrantLock`、`testReadWriteLock` —— 后面这一批的
报告**只有一族**：`RefBase::IncStrong`
（或 `atomic fetch_add` 的那次自增）与「别人的 `AutoPtr::operator=` / `std::vector` 拷贝」相撞，
也就是**一个 `AutoPtr` 从一条线程交到另一条线程手上、另一边同时在拷贝它**。已核对的几处
（`PriorityBlockingQueue::PutIn` 的 `push_back`、`SynchronousQueue::Meet` 的 `mBrought`）都在
自己的 mutex 里，所以这一族更像「引用计数的读写在 TSan 眼里没有顺序」（与 vptr 那一族同源），
但**还没像 vptr 那样逐条定性**。用 ASan+UBSan 把这 10 个**全部跑过**（synchronousqueue 13、priorityblockingqueue 14、
exchanger 10、reentrantlock 18、cyclicbarrier 9、delayqueue 17、linkedblockingdeque 16、
stampedlock 16、readwritelock 14、linkedtransferqueue 14 例）：全部通过、内存错误 **0** 条 ——
与 vptr 那一族同结论：TSan 看不见引用计数的顺序。**这一类先不要抑制剂**：能匹配的名字（`AutoPtr::operator=`、
`vector::_M_realloc_insert`）到处都是，压下去会把真问题一起压掉。

（名字对不上目录的那几个，别再当成「没有二进制」：跳表的在 `skiplist/` 叫 `testSkipList`，
写时复制的在 `copyonwrite/` 叫 `testCopyOnWrite`，`CLinkedBlockingQueue` 的在 `blockingqueue/`
叫 `testBlockingQueue`。此前按目录名去找，白找了一轮。）

**soak 也要过门禁（2026-10-24 第一次）**：`comoConcurrentSoak` 不在 `runAllTests.sh` 里，也一直
没在 TSan 下跑过。第一次跑（120 秒、8 线程、种子 20261024）就抓到 `BlockingQueue::TakeOut` 那一族
（见 known-issues B108）：`mElements` 的 `empty()`/`pop_front()` 与持锁的 `push_back` 撞。
计数器全 0（`nothing was lost`）—— **计数器干净不等于没有并发问题**，结构性的坏内存不一定当场丢数据。
配方与门禁一样，只是把二进制换成 `comoConcurrentSoak --duration 120 --threads 8 --seed <n>`。

**「稳定重现」比「读代码猜」值钱得多（B101 的教训）**：那条丢键原来是「见过一次、再也复现不出」，
靠 TSan 的栈猜是表发布；加了序号之后**仍然 9/20 红**，假设当场被证伪；把同一个用例加厚到
100 轮之后基线是 13/20 红，于是每次改一行都能立刻量出效果 —— 真正的因（`Transfer` 锁住桶头后
没再确认这一桶）补上后 **50/50 绿**。**做法**：先用一个「随机但可重复」的形状把失败率打到
50% 上下，再动手；改完必须量同一个形状的失败率，而不是只跑一次。门禁第一次扫就值回了
成本：它在 ConcurrentHashMap 上抓到过一次「put 过的键取不到」（同一次 `GetSize` 仍是 1000，形状是一个 put
覆盖了另一个），并且把怀疑精确指到了 `PutTableIn` / `ReadTheTable` 这一对。同时修掉一处**测试
自身**的竞态：`WakupTestThread::mDone` 是普通 `Boolean`，线程写、测试体读（TSan 直接报出来，
而且读不到就是挂住），改成 `std::atomic<Boolean>`。EasyLogger 的 `elog_output_lock` 只是
**为了先把门禁建起来**而抑制，**还没定性**，是后面单独一轮的线索。

**ASan 交叉验证怎么做（vptr 那一族就是这么定性的）**：

```text
建树：source build/envsetup.sh; export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
      como_linux_x64_aubsan; cd $OUT_PATH; cmake .
      make -j16 libcore && make -j16 comort && make -j16 <那个二进制>
跑：  ASAN_OPTIONS="detect_leaks=0:halt_on_error=0:detect_odr_violation=0:log_path=<空目录>/r" \
      UBSAN_OPTIONS="print_stacktrace=1" ./<那个二进制>

detect_odr_violation=0 是必须的：同一份 generated libcore.cpp 既编进构件又编进每个测试目录，
ASan 会把几百个 CID_* / soMetadataHandle 报成 odr-violation，把真正的报告淹掉。
判据看 `grep -c 'use-after-free\|heap-buffer-overflow\|SEGV' r.*`，不是看退出码。
```
实测：`testThreadCli` 11/11、`testExecutor` 51/51，两边都**一条内存错误都没有** ⇒ TSan 那族
`~Thread` 的 vptr 报法是「它看不见 `DecStrong` 的 release 与归零侧 acquire 围栏这条边」，
不是提前释放。

**已知的偶发（2026-10-24 记）**：`test/bug_hunting/zeromq` 的
`ASocketThatAskedAndWasNeverAnsweredGivesEverythingBack`（`main.cpp:486`）偶尔红：
`afterEventfds <= beforeEventfds + 1`，实测 7 vs 6 —— 它数的是**整个进程的 eventfd**，而运行时的
几组线程自己也在开合 socket，所以这不是「这个 socket 漏了」，是「数的时候别人也在动」。
单独重跑一律绿；全套连跑时十次里约一次。**要修就把它改成「只数这个 socket 自己的」**（或者在同一
线程里先等运行时安静下来），在那之前别把它当成一次真回归。

**别把 `Thread::Sleep` 当同步（2026-10-24 又踩一次）**：断言「它确实等了一会儿，然后被
打断」——先 Sleep 250 ms 再 Interrupt——在空载机器上绿，一整套跑（机器更忙）就红：被打断的
线程还没进到自己的调用里，中断落在门口，`waited` 是 0。**要判「它等了」就得有握手**（队列里
有没有人在等、计数、future），没有握手就不要断言「等了多久」，只断言「结束得不算离谱、而且
没留下东西」。

**写 soak 的断言之前，先量 java 的语义**（本轮踩到）：`Future.cancel(false)` 对**正在跑**的 body
答 **true**（OpenJDK 17 实测：`isCancelled`/`isDone` 都 true、body 照旧跑完、`get()` 抛
`CancellationException`）。所以「取消答 yes 就等于不会跑」是错的，`ran <= 交进去的 - 取消答 yes 的`
这条断言会在慢机（ASan）上偶发红；改成「不能跑两遍」（`ran <= 交进去的`）。COMO 的
`FutureTask::Cancel` 与 java 一致，**不是实现的问题**。

**给 soak 的计数结构加字段时，别忘了写进构造函数的初始化列表**：`WhatWasFound` 的计数器是
`std::atomic<Long>`、默认构造不初始化，新增两个字段忘了写，打印出来是
`threads left 128028969936064` —— 差点被当成「叫停之后还剩线程」。

**一条踩过的教训（B99）**：把静态量改成 `std::atomic` **不一定**就消掉报告 —— 如果它的初始化
仍然是**动态初始化**（`std::atomic<int> X(某个非 constexpr 的东西)`），那 TSan 会立刻换成另一条：
「Atomic read ... Previous write of size 4 ... `std::atomic<int>::atomic(int)`」，也就是**这次
初始化自己就是那个没同步的写**。要么常量初始化（`X(0)`）再由别处回退，要么让它 `constexpr`。
```

### 5.17 「位置就是身份」：从清单里摘东西给别人时，编号要一并给出（2026-10-26）

一个 coclass 的「造它的办法」在元数据里**全都叫 `constructor`**，把它们彼此分开的只有
**它在清单里站的位置** —— 运行时 `IMetaConstructor::CreateObject` 收到的就是那个编号。所以
凡是把这类清单（构造器、重载、同名方法）转述给别人（MCP 桥、脚本、另一个进程），**名字与
签名都不够，位置必须一起说**。

漏掉它不会报错，只会**静默地把每一个都变成第一个**：`test/llm_device/agent` 的桥原来只报
名字/签名/出参个数，agent 侧解析出来的编号一律是 0，于是「问第 2 个构造器」实际问的是第 1 个
（515 个构造器只有第一个能被问到），而造出来的对象照样能应答，**其余 15 条用例全绿**。
判据要专门写一条：每个构造器自述的编号必须等于它在清单里的下标，再把一个非首个的真问一次。

同一个形状的纪律还有一条：**「错」只能按元数据说得准的那种算**。判断一次随机调用是不是
「明知故犯」时，枚举值不在集合里、名字背后没有东西、少给一个参数都算得准；**数字越界不算**
—— 元数据只说那是数字，边界只有设备自己知道（101 越过音量上限 100，却在亮度上限 255 之内）。
把猜出来的错算进「错调用被照办」里，量出来的是自己的猜法，不是设备的行为。

## 6. 探针（instrument）规则

```text
Invariant:  会被 Report 的二进制不能登记进套件 —— runAllTests.sh 把「有 Asan 报告」当成 FAILED。
Rule:       一个 ~30% 概率报 Asan 的探针必须保持未登记状态（试试 test/bug_hunting/{dbusconn,zmqpool,stubleak} 的状态：
            源码在树里、故意没有 add_subdirectory）。
Rule:       探针把 Runtime 的 .cpp 编译进自己时，那份源要单独加 -fvisibility=hidden：
            无 hidden 的树里，可执行文件那份静态量进了动态符号表并被动态链接器也给库
            → 同一个静态量被登记销毁两次 → 退出期 SEGV（提交 a2e38b7b，cov 树 5/5 → 0/5）。
Rule:       这类二进制只能用导出的东西或纯 pthread（Mutex 不是 COM_PUBLIC，release 树链接不到）。
```

## 7. 假红 / 假绿清单（先排除这些再怀疑自己）

| 现象 | 先怀疑 |
|---|---|
| 用例总数下降、某些二进制 `(0 cases)` | ZMQ 的 DEBUG 日志插进了 gtest 汇总行（`context.md` §6） |
| libcore TIMEOUT(900 s) | 负载 / 有人手起了一个 servicemanager 在抢 CPU；先手跑确认（往往 0.04 s） |
| 手跑 ZMQ/dbus 客户端全红 | 没起服务端（套件 rpc 段才起）；或有陈旧进程占端口 |
| 退出期 Asan 报告但用例全绿 | 两个以上原因：进程里加载了两份 libcore.so（bin/target 与 out/target）导致的双重析构；teardown 时还在跑的 feeder 线程 |
| 两个 placement-new 的 UUID 放在同一个缓冲区，哈希对不上 | 第二个 memcpy 覆盖了第一个的字节（测试自己的 bug，不是产品 bug） |
| `String` 是空的 | 没有 `String(Integer, Char)` 这个构造函数，写法会静默匹配到别的重载 |

## 8. 每个 Bug 提交应该带什么

```text
1. 「改之前是什么样」的具体输出（报错行、Asan 报告、错的数字），不要只说「会失败」
2. 一个走到错误分支的最小复现（最好不依赖随机种子）
3. 修完之后同一个复现的输出
4. 至少一条进永久回归套件的用例
5. 全树搜过同一个模式（`ai-engineering-rules.md`）
```
