# context.md —— 一个 AI 上手 COMO 需要的全部机器语境

只读但不验证的是猜测；本文里的命令都是在本机（Linux x86_64 / Ubuntu 系）验证过的。

---

## 1. 构建目标与配置

`build/envsetup.sh` 里的每个 `como_*` 函数是一个目标；**它们会改动当前工作目录**，所以顺序必须是：

```sh
cd /home/xilong/como/como
source build/envsetup.sh
como_linux_x64              # 或下面的某一个；这会 export OUT_PATH / LIB_PATH / ...
echo "$OUT_PATH"            # out/target/...
```

| 目标函数 | VERSION | 树目录 | 说明 |
|---|---|---|---|
| `como_linux_x64` | **rls**（默认！） | `out/target/como.linux.x64.rls` | 出货形态：O2 + `-fvisibility=hidden` |
| `como_linux_x64_asan` | dbg | `…x64.dbg.address` | ASan |
| `como_linux_x64_aubsan` | dbg | `…x64.dbg.address-undefined` | ASan+UBSan，**日常首选** |
| `como_linux_x64_tsan` | dbg | `…x64.dbg.thread` | TSan，`setarch x86_64 -R` 才能跑 |
| `como_linux_x64_cov` | dbg | `…x64.dbg.cov` | 覆盖率 |
| `como_linux_x64_aubsan_fs` | dbg | `…x64.dbg.address-undefined.fs` | 开 `COMO_FUNCTION_SAFETY` |
| `comotools` | 宿主 | `$HOST_OUT_PATH` | 构建 cdlc 本身 |

> **默认目标是 release**：不调用任何 `como_*()` 直接构建，得到的是 `VERSION=rls` 树。
> 而这棵树 `-fvisibility=hidden`，任何跨库用的类必须 `class COM_PUBLIC X`。

### 标准构建

```sh
source build/envsetup.sh
como_linux_x64_aubsan                       # 先定树
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable    # ZeroMQ 源码；别漏
export COMO_WITH_STRESS_TEST=enable             # 压力/soak
cd "$OUT_PATH"
cmake .                                     # 首次要用带 -DCMAKE_TOOLCHAIN_FILE 的完整命令；增量 cmake . 即可
make -j16 -k
```

**`RPC_OVER_ZeroMQ_SUPPORT_Enable` 是 `$ENV{}` 在 configure 时读的，不入缓存。**
在没带它的树里 `make` 会把 ZeroMQ 源码从构建里摘掉，`comort.so` 丢掉 `CZMQUtils::CzmqProxy`，
症状是 `servicemanager` 起不来报 `undefined symbol: zmq_getsockopt`、rpc 段全红。
修法：`export` 之后重新 `cmake .` 再 `make`（**必须重跑 cmake，不是只 make**）。

## 2. 跑测试

```sh
# 全量回归（务必从仓库根目录跑，脚本内有相对路径）
./tools/runAllTests.sh -t como_linux_x64_aubsan -s -o /tmp/regr$$
```

* `-t` **默认是 `como_linux_x64`（release）**；给了别的树名才能扫到别的树。
* `-s` = 跳过构建（只跑），`-f <grep>` = 只跑匹配的一段（`-f "rpc|monitor"` 很好用），`-x <grep>` = 排除，`-R` = 不带 rpc 段，`-T` 超时（默认 900 s）。
* rpc 段会**自己**起 servicemanager → service → client；所以**手跑** ZMQ/dbus 客户端全红是正常的（没有服务端），不要当成回归。

### 手跑单个二进制

```sh
source build/envsetup.sh; como_linux_x64_aubsan; cd "$OUT_PATH"
export LD_LIBRARY_PATH="$PWD:$PWD/system:$PWD/como/runtime"
export ASAN_OPTIONS=detect_odr_violation=0:detect_leaks=0
./test/runtime/util/testCircleBuffer
./test/bug_hunting/soak/testBugHuntSoak --duration 240     # 有的测试读 argv
```

* `source envsetup.sh` 不是可选步骤：它 export `LIB_PATH=$BIN_PATH`。
  没有它，`CBootClassLoader::InitComponentPath` 退回 `getcwd()`，于是每条都
  `Cannot find "libcore.so" component`，第一条 como 线程会在
  `Thread::Init → parent->GetThreadGroup` SEGV。**看起来极像自己改坏了，其实与改动无关。**
* 需要 servicemanager 的测试：`setsid nohup ./servicemanager/exe/linux/servicemanager &`（务必带上面的 `ASAN_OPTIONS`，否则它死于 odr-violation）。
  跑套件之前把它杀掉：不受脚本控制的 servicemanager 会抢负载，让 libcore 那批慢测试 TIMEOUT，还会泄漏 CPU（有过吃 7 小时 CPU 的）。
* **陈旧进程会占端口**：手工测量留下的 `testRPCZmqSrvSpeed` / `testRPCSrv` 会让整套 rpc 段失败，
  错误信息伪装成「服务解析失败 `ASSERT_EQ(NOERROR, ec)`」。跑套件前 `pkill -f` 一遍。

## 3. TSan 树

TSan 二进制在 ASLR 下起不来（`FATAL: ThreadSanitizer: unexpected memory mapping`）：

```sh
setarch x86_64 -R ./tools/runAllTests.sh -t como_linux_x64_tsan -s -o /tmp/tsan$$
```

脚本导出 `TSAN_OPTIONS=halt_on_error=0:log_path=/tmp/como_tsan`：**用例全绿也会被记 `[FAILED]`（rc=66）**。
要看「N passed / M failed」的行，不要看 PASS/FAIL 判定；竞争报告在 `/tmp/como_tsan.<pid>`，里面有几十条既存竞争。

## 4. cdlc 变更

改了 `como/tools/cdlc/codegen/CodeGenerator.cpp` 必须重建宿主编译器，否则生成出来的代码不会变：

```sh
source build/envsetup.sh; comotools; cd "$HOST_OUT_PATH" && make -j16 cdlc
cp "$HOST_OUT_PATH"/.../cdlc tools/x64/cdlc    # 覆盖预编译产物
touch test/.../*.cdl */*.cdl; cd "$OUT_PATH" && cmake . && make -j16 -k
```

`cmake` 在 configure 时展开 `$ENV{CDLC}`；另外 `cdlc` 的 `add_custom_command` 多半缺 `DEPENDS`，
改了 `.cdl` 常常不重新生成元数据（已修过一处，别处多半同样）——测不出来的时候先怀疑这个。

元数据里凡是「索引」的地方（`MetaCoclass::mInterfaceIndexes`、`MetaNamespace::mInterfaceIndexes`、
`MetaInterface::mNestedInterfaceIndexes`）都是 `Module::IndexOf` 写的，它对「不是本模块的」答 **-1** ——
不是 0，也不是「没有」。取接口一律走 `CodeGenerator::Emitter::InterfaceAt()` / `ClassObjectInterfaceOf()`，
不要自己写 `mInterfaces[...]`（known-issues B20：cdlc 曾因此崩）。

## 5. 观测手段（比 gdb 更常用）

| 想问的事 | 办法 |
|---|---|
| 进程还留了多少线程 | `ls /proc/self/task \| wc -l`（比数日志好：日志那句往往在循环外） |
| FD 有没有泄漏 | `ls /proc/self/fd \| wc -l`，前后对比 |
| 每线程 CPU | `/proc/<pid>/task/<tid>/stat` 的 utime+stime 前后差 |
| 本进程内存 | `/proc/self/status` 的 `VmRSS:` / `VmSize:`（**按名字找**，别按行号：本机第 13/17 行是 `NStgid`/`Kthread`，曾经的内存統計 bug 就是这么来的） |
| 退出期还剩什么在跑 | 在静态量析构之后才跑的地方数上面的数：放在同一 TU 内、声明在被测静态量之后的守卫对象的析构函数（`atexit` 处理器不行，它在库静态析构之前就跑完了） |

**量什么之前先确认被测进程真的建了那个东西**：`servicemanager` 从来不建 ZMQ 池，拿它量「池线程闲时是否空转」必定读到 0；要量请用 `testRPCSrv`（且必须从 COMO_ROOT 起，否则 `Cannot find RPCTestUnit.so`）。

## 6. 常见故障 → 原因对照

| 症状 | 真正的原因 |
|---|---|
| `Cannot find "libcore.so" component` / 线程在 `Thread::Init` SEGV | 没 `source envsetup.sh` → 没有 `LIB_PATH` |
| `undefined symbol: zmq_getsockopt` / `<srv> did not come up` | cmake 时没 export ZMQ 开关 |
| 手跑 ZMQ 客户端一堆 `ASSERT_EQ(NOERROR, ec)` | servicemanager/服务没起，或旧进程占端口 |
| libcore 一批测试失败（`Cannot find "libcore.so"` 之外的） | release 树既存：疑似 ICU 数据问题，测试加载的是 `bin/target` 下的 libcore.so |
| 某个 libcore 测试 TIMEOUT(900 s) | 负载；手跑往往 0.04 s。先确认有没有残留 servicemanager |
| 退出期 `Context was terminated` teardown ERROR | ZMQ 退出期既存噪声 |
| 套件报 `(0 cases)`、总用例数忽然变少 | 见下条 |

### 用例总数会被 ZMQ 的 DEBUG 日志弄虚

ZMQ 启用的树里，运行时工作线程往 stdout 写 DEBUG 日志，会插进 gtest 的汇总行
（`[==========] D/[S ... CzmqRecvMsg timed out`），脚本的正则匹配不到 `[  PASSED  ] N tests`。
跨轮对比用例总数时先确认两棵树 ZMQ 配置一致；`binaries / passed / failed` 三数不受影响。

## 7. 怎么算「回归通过」

本机近期基线（aubsan 树、ZMQ 开）：**177 二进制 / 174 passed / 0 failed / 2 skipped**，
TIMEOUT 与 libcore 偶发失败要与基线逐字对照，不要看见红就以为是自己改坏了。
release 树另有一份既有失败清单（`known-issues.md`），也以「改前改后失败集合相同」为准。
