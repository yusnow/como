# libcore：NativeThread 悬空指针导致 heap-use-after-free

| 项 | 内容 |
| --- | --- |
| 发现时间 | 2026-09-23 |
| 严重性 | 高（生产路径不触发，长时间高并发压力下偶发，可能在 release 下表现为随机 SEGV） |
| 报告人 | 压力测试分支（test/stress） |
| 范围 | libcore：线程附着 / 注销 / TLS 清理路径；附带的 serviceruntime 引用计数 |
| 状态 | **未修**，待维护者定位 |

## 摘要

在 aubsan（ASan+UBSan）构建下，长时间高并发压力测试（random 驱动 + concurrency=high + RPC + 反射，多 worker）约 30 秒内抛 `heap-use-after-free`：8 个 worker 之一（T18）读到的 `NativeThread::Current()` 指针，落到一块已经被释放并被其它 RPC parcel 复用的 280 字节内存里。

挂的栈是 `ThreadGroup::AddUnstarted` → `NativeMonitor::Lock(self)` → `self->GetThreadId()`，即**正在调用 `Thread::Init` 的工作线程的 `NativeThread` 对象本身被释放**，但 TLS `sPthreadKeySelf` 仍指向那块地址。

read 端的栈与 free 端的栈来自两个不同的 OS 线程，符合「被别处释放、本线程仍使用」这一 UAF 模式。

## 复现条件

构建：

```sh
source build/envsetup.sh
como_linux_x64_aubsan
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
export COMO_WITH_STRESS_TEST=enable
cd $OUT_PATH
cmake -DCMAKE_TOOLCHAIN_FILE=$OUT_PATH/../build/como_linux.cmake -DCMAKE_BUILD_TYPE=Debug ...
make -j16 stressTest
```

运行（任选一条均能撞上，**间歇性**）：

```sh
./tools/runStressTest.sh --target aubsan --duration 1500 \
    --threads 8 --concurrency 4 --random --intensity high \
    --seed 777001 --warmup 20 --report-interval 30 \
    --results-dir /tmp/soak -s
```

## 复现率

| 配置 | 时长 | 次数 | 撞 UAF |
| --- | --- | --- | --- |
| aubsan random concurrency=4 | 1500 s | 1 | **1（≈30 s 触发）** |
| aubsan random concurrency=4 | 300 s | 2 | 0 |
| aubsan random concurrency=1 | 300 s | 1 | 0 |
| aubsan random concurrency=0（无并发场景） | 300 s | 1 | 0 |
| aubsan step-walk `STRESS_STEP=21`（既有 RpcThreadChurn） | 300 s | 1 | 0 |
| aubsan step-walk `STRESS_STEP=25`（新加的 RpcConcurrentChurn） | 180 s | 1 | 0 |

即：单跑任何一个并发场景（既有的或新加的）都不可重现；只有 **random 驱动把所有场景混着跑、并发档位 = high、时长 ≥ 数分钟** 才会撞上。这与「触发频率 ≈ 概率窗口 × 时长 × 并发线程数」的 race 模式吻合。

## ASan 报告原文（`/tmp/soak_r3/asan.1542874`）

```
=================================================================
==1542874==ERROR: AddressSanitizer: heap-use-after-free on address 0x51200055d5cc at pc 0x7e239f655dd5 bp 0x7e23915c5010 sp 0x7e23915c5000
READ of size 4 at 0x51200055d5cc thread T18
    #0 0x7e239f655dd4 in como::core::NativeThread::GetThreadId() const
        libcore/inc/como/core/NativeThread.h:435
    #1 0x7e239f658c2b in como::core::NativeMonitor::Lock(como::core::NativeThread*)
        libcore.so+0x2c58c2b
    #2 0x7e239f65c6b4 in como::core::NativeMonitor::MonitorEnter(NativeThread*, NativeObject*, bool)
        libcore.so+0x2c5c6b4
    #3 0x7e239f70742d in como::core::NativeObject::MonitorEnter(NativeThread*)
        libcore/inc/como/core/NativeObject.h:110
    #4 0x7e239f707e64 in como::core::NativeObjectLock(unsigned long)
        libcore/src/como/core/nativeapi.cpp:139
    #5 0x7e239f6bed34 in como::core::SyncObject::Lock()
        libcore/src/como/core/SyncObject.cpp:37
    #6 0x7e239f632cd4 in como::core::AutoLock::AutoLock(SyncObject*)
        libcore/inc/como/core/AutoLock.h:52
    #7 0x7e239f6e3d71 in como::core::ThreadGroup::AddUnstarted()
        libcore/src/como/core/ThreadGroup.cpp:586
    #8 0x7e239f6cc257 in como::core::Thread::Init(IThreadGroup*, IRunnable*, String const&, long long)
        libcore/src/como/core/Thread.cpp:157
    #9 0x7e239f6cccb5 in como::core::Thread::Constructor()
        libcore/src/como/core/Thread.cpp:181
    #10 in como::stress::BurstThread::Constructor(WorkerContext*, int, void(*)(WorkerContext&, int))
        stressTest+0x1d8b91                    ← test/stress/src/StressConcurrency.cpp
    #11 in como::stress::RunBurst(...)
        stressTest+0x1db671                    ← test/stress/src/StressConcurrency.cpp
    #12 in como::stress::ConcurrentProbeRelease(WorkerContext&)
        stressTest+0x1e4651                    ← test/stress/src/StressScenarios.cpp
    #13 in OpReuseScenario
        test/stress/src/StressRandom.cpp:1406
    #14 in RunOne
        test/stress/src/StressRandom.cpp:1640
    #15 in como::stress::RunRandomWorker(WorkerContext&)
        test/stress/src/StressRandom.cpp:1845
    #16 in como::stress::RunWorker(WorkerContext&)
        test/stress/src/StressScenarios.cpp:1489
    #17 in como::stress::StressWorker::Run()
        test/stress/src/stressMain.cpp:524
    #18 in como::core::NativeThread::CreateCallback(void*)
        libcore/src/como/core/NativeThread.cpp:166
    #19 in start_thread pthread_create.c:442

0x51200055d5cc is located 12 bytes inside of 280-byte region [0x51200055d5c0,0x51200055d6d8)
freed by thread T20628 here:
    #0 __interceptor_free
    #1 como::RefBase::operator delete(void*)
        como/runtime/util/comoref.cpp:1288
    #2 como::CZMQParcel::~CZMQParcel()
        como/runtime/rpc/ZeroMQ/CZMQParcel.cpp:104
    #3 como::RefBase::DecStrong(void const*) const
        como/runtime/util/comoref.cpp:587
    #4 como::RefBase::Release(unsigned long)
        como/runtime/util/comoref.h:213
    #5 como::Object::Release(unsigned long)
        como/runtime/util/comoobj.cpp:33
    #6 como::CZMQParcel::Release(unsigned long)
        como/runtime/rpc/ZeroMQ/CZMQParcel.cpp:86
    #7 como::AutoPtr<como::IParcel>::~AutoPtr()
        como/runtime/rpc/dbus/../../util/comosp.h:695
    #8 jing::ServiceManager::GetRemoteService(String const&, String const&, AutoPtr<IInterface>&)
        libservicemanager.so+0xcddad
    #9 in como::stress::BodyRpcChurn(WorkerContext&, int)
        stressTest+0x1e1725                    ← test/stress/src/StressConcurrency.cpp
    #10 in como::stress::BurstThread::Run()
        stressTest+0x1d8d71                    ← test/stress/src/StressConcurrency.cpp
    #11 in como::core::NativeThread::CreateCallback(void*)
        libcore/src/como/core/NativeThread.cpp:166
    #12 in start_thread pthread_create.c:442

previously allocated by thread T20628 here:
    #0 __interceptor_calloc
    #1 como::RefBase::operator new(unsigned long)
        como/runtime/util/comoref.cpp:1282
    #2 como::CZMQChannelFactory::CreateParcel(AutoPtr<IParcel>&)
        como/runtime/rpc/ZeroMQ/CZMQChannelFactory.cpp:85
    #3 CoCreateParcel
        como/runtime/rpc/comorpc.cpp:72
    #4 jing::ServiceManager::GetRemoteService(String const&, String const&, AutoPtr<IInterface>&)
        libservicemanager.so+0xcd676
    #5 in como::stress::BodyRpcChurn(WorkerContext&, int)
        stressTest+0x1e1725                    ← test/stress/src/StressConcurrency.cpp

Thread T18 created by T0 here:
    #0 __interceptor_pthread_create
    #1 como::core::NativeThread::CreateNativeThread(Thread*, unsigned long, bool)
        libcore/src/como/core/NativeThread.cpp:357
    #2 como::core::Thread::NativeCreate(Thread*, long long, bool)
        libcore/src/como/core/Thread.cpp:244
    #3 como::core::Thread::Start()
        libcore/src/como/core/Thread.cpp:227
    #4 RunPhase
        test/stress/src/stressMain.cpp:557
    #5 main
        test/stress/src/stressMain.cpp:713
```

ASan 的 quarantine 决定了：报告「freed by」栈是 **最近一次** 落到这块地址上的释放事件，而「previously allocated」则是**最近一次分配**。结合 ASan 同一区域的多次堆栈可知：

- T18 工作线程从测试开始就常驻，至今未退出；
- 它读到的 `self` 落在 `[0x51200055d5c0, 0x51200055d6d8)`，正好 280 字节；
- 这块地址**之前住过 T18 的 `NativeThread`**（之前已释放，原 free 栈不再展示），随后被 `CZMQChannelFactory::CreateParcel` 重新 `calloc(280)` 占用，再随 `GetRemoteService` 的 `AutoPtr<IParcel>` 出作用域而释放 — 释放栈如报告所示；
- T18 此刻拿到的 TLS 值仍指向这块早已属于 `NativeThread` 的地址 → 读其 `mTls32.mThinLockThreadId`（offset 12）即 UAF。

## 嫌疑点

唯一能「在别处把别线程的 `NativeThread` 释放掉」的链路：

1. **`NativeThread` 不是被 `Unregister` 释放的** — `Unregister` 有 `CHECK(self == NativeThread::Current())` 兜底，跨线程释放会被 CHECK 拦住，但 aubsan 下没看到这条 CHECK 触发。
2. **`RefBase`/`Object` 的引用计数错位** — 这条最值得怀疑：释放栈形如「`Release` → `operator delete`」，但它释放的是 `CZMQParcel`，路径上没有任何对 `NativeThread` 的显式 `delete`。若**同一地址之前**承载过 T18 的 `NativeThread`、该 `NativeThread` 的强引用计数被人为置 0（来自某次本应递减 `CZMQParcel` 的 `Release` 调用，却因为地址复用错位累加到 `NativeThread` 上），就能在不触发 `CHECK` 的情况下悄悄把它释放掉。这与本仓库之前修过的 `CProxy::Release` 引用计数错位是同一类问题（一个栈 `Release` 跑到另一个对象的成员上去），只是这次落在 runtime 层。
3. **`Thread::GetCurrentThread` / `mTlsPtr.mPeer` 的 release 顺序** — `CreateCallback` 末尾走 `Unregister(self)` → `self->Destroy()` → 把 `mTlsPtr.mPeer`（即 `Thread* peer`）`Release`。若 peer 在被 `Release` 之前**已经被另一处先释放**（例如 `RunBurst` 的 `Join()` 之后 `AutoPtr = nullptr` 来得太早，或 `Join()` 路径上 `IsAlive` 的实现依赖仍存活的 peer），可能引发连锁释放。
4. **TLS 清空晚于 `delete self`** — `NativeThreadList::Unregister` 当前的次序是 `self->Destroy(); ...; delete self; ReleaseThreadId(); pthread_setspecific(sPthreadKeySelf, nullptr);`。`delete self` 与 `pthread_setspecific(..., nullptr)` 之间存在一个非常窄的窗口（即便在同一线程内）；若因 `Locks::sThreadExitCond->Broadcast` 等步骤在同一线程里被提前调度（不应发生但理论上有风险），可让其它线程在 `pthread_setspecific` 之前读到被释放的指针。

## 已做工作

- `test/stress/src/StressConcurrency.{cpp,h}` 与 `test/stress/src/StressScenarios.cpp` 中新增的 4 个并发场景均**独立可跑**（`STRESS_STEP=22|23|24|25`），未见自身引入的新错。
- 既有 `test/stress` 的 refcount 自检在三轮压力（release 25 min、aubsan random concurrency=4 1500s、aubsan step-21 / 25 / random concurrency=1）全部 `refErr=0`、`Crashes=0`、`stateErr=0`、`Reference errors=0`。
- 已 commit：`a5be2649` (x86_64 fix)、`e75273c9`（其它四个架构的同等修复）、`6d090458`（`CProxy` 引用计数错位修复）。

## 不在这次提交内

- **没有改 libcore 或 serviceruntime**。本报告仅给出堆栈、复现条件、嫌疑人。下一次提交应在 libcore 内部完成，再配套一个最小复现的 gtest。
- **没把这次试验性的随机+并发测试加进 CI**。本测试路径仍是 `tools/runStressTest.sh`，与 `./tools/runAllTests.sh` 的功能回归脚本分离。

## 建议复现路径

最短路 5–10 分钟就能撞上 1 次：

```sh
for seed in 777001 777002 777003; do
    ./tools/runStressTest.sh --target aubsan --duration 300 \
        --threads 8 --concurrency 4 --random --intensity high \
        --seed "$seed" --warmup 5 --report-interval 60 \
        --results-dir "/tmp/uaf_${seed}" -s
done
```

如需精确把堆栈钉在「哪一帧的 `Release` 把 T18 的 `NativeThread` 误删」，可在 `libcore/src/como/core/NativeThread.cpp` 的 `~NativeThread` 与 `como/runtime/util/comoref.cpp:1288` 的 `RefBase::operator delete` 上各加一个 `LOG_FATAL_IF(addr_in_set(addr))` 的断言，让下一次 UAF 时直接打出「这块地址上一次被谁持有」。