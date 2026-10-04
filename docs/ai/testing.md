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

脚本（双进程现场，10~20 轮）：`/tmp/teardown_probe.sh`。判据是**服务进程自己的退出码与它输出里的
Asan 报告条数**，不是崩溃率。两个坑：(1) 客户端循环一次都没进是因为停止标志文件写在循环前面了
（`until [ -f flag ]` 才对）——先确认服务端日志里有 `Invoke Me`，否则量的是空现场；
(2) 服务进程要用同一棵树的 `servicemanager`，且它是另一个进程，改完 `libservicemanager.so` 之后要重起。

这台探针的价值在于「退出时还在跑的是运行时自己」：`test/bug_hunting/zmqpool` 那台已被证明量的是
它自己的 feeder 线程（feeder 在退出时停掉后 0/12）。用它量出来的是 B21（10/10 确定，不是率）。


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
