# libcore: a dangling NativeThread pointer causes heap-use-after-free

| Item | Content |
| --- | --- |
| Found | 2026-09-23 |
| Severity | High (the production path does not trigger it; it happens occasionally under long high-concurrency stress, and under release it may show up as a random SEGV) |
| Reporter | Stress-test branch (test/stress) |
| Scope | libcore: the thread attach / unregister / TLS cleanup path; the accompanying serviceruntime reference count |
| Status | **Not fixed**, waiting for a maintainer to locate it |

## Summary

Under an aubsan (ASan+UBSan) build, a long high-concurrency stress test (random driver + concurrency=high + RPC + reflection, multiple workers) throws `heap-use-after-free` within about 30 seconds: the `NativeThread::Current()` pointer read by one of 8 workers (T18) lands in a 280-byte region that has already been freed and reused by another RPC parcel.

The stack at the fault is `ThreadGroup::AddUnstarted` → `NativeMonitor::Lock(self)` → `self->GetThreadId()`. That is, **the `NativeThread` object of the worker thread that is calling `Thread::Init` has itself been freed**, while the TLS `sPthreadKeySelf` still points at that address.

The read-side stack and the free-side stack come from two different OS threads, which matches the UAF pattern "freed somewhere else, still used by this thread".

## Reproduction conditions

Build:

```sh
source build/envsetup.sh
como_linux_x64_aubsan
export RPC_OVER_ZeroMQ_SUPPORT_Enable=enable
export COMO_WITH_STRESS_TEST=enable
cd $OUT_PATH
cmake -DCMAKE_TOOLCHAIN_FILE=$OUT_PATH/../build/como_linux.cmake -DCMAKE_BUILD_TYPE=Debug ...
make -j16 stressTest
```

Run (either line can hit it; **intermittent**):

```sh
./tools/runStressTest.sh --target aubsan --duration 1500 \
    --threads 8 --concurrency 4 --random --intensity high \
    --seed 777001 --warmup 20 --report-interval 30 \
    --results-dir /tmp/soak -s
```

## Reproduction rate

| Configuration | Duration | Runs | Hit UAF |
| --- | --- | --- | --- |
| aubsan random concurrency=4 | 1500 s | 1 | **1 (triggers at ≈30 s)** |
| aubsan random concurrency=4 | 300 s | 2 | 0 |
| aubsan random concurrency=1 | 300 s | 1 | 0 |
| aubsan random concurrency=0 (no concurrent scenario) | 300 s | 1 | 0 |
| aubsan step-walk `STRESS_STEP=21` (the existing RpcThreadChurn) | 300 s | 1 | 0 |
| aubsan step-walk `STRESS_STEP=25` (the newly added RpcConcurrentChurn) | 180 s | 1 | 0 |

That is: running any one concurrent scenario alone (existing or newly added) cannot reproduce it. It is hit only when **the random driver mixes every scenario, the concurrency level is high, and the duration is at least several minutes**. This matches a race whose "trigger rate ≈ probability window × duration × concurrent thread count".

## ASan report, original text (`/tmp/soak_r3/asan.1542874`)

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

ASan's quarantine decides this: the "freed by" stack in the report is the **most recent** free that landed on this address, and "previously allocated" is the **most recent allocation**. Combined with several stacks ASan has for the same region:

- Worker thread T18 has been resident since the test started and has not exited yet;
- the `self` it reads falls in `[0x51200055d5c0, 0x51200055d6d8)`, exactly 280 bytes;
- this address **used to hold T18's `NativeThread`** (already freed earlier; the original free stack is no longer shown), was then reoccupied by `calloc(280)` from `CZMQChannelFactory::CreateParcel`, and was freed again when the `AutoPtr<IParcel>` of `GetRemoteService` left scope — the free stack is as the report shows;
- the TLS value T18 holds at this moment still points at this address, which long ago belonged to the `NativeThread` → reading its `mTls32.mThinLockThreadId` (offset 12) is the UAF.

## Suspects

The only chain that can "free another thread's `NativeThread` from somewhere else":

1. **`NativeThread` is not freed by `Unregister`** — `Unregister` has a `CHECK(self == NativeThread::Current())` backstop. A cross-thread free would be stopped by the CHECK, but under aubsan this CHECK was not seen to fire.
2. **A reference-count misalignment of `RefBase`/`Object`** — this is the one most worth suspecting. The free stack has the shape "`Release` → `operator delete`", but what it frees is a `CZMQParcel`, and the path has no explicit `delete` of a `NativeThread`. If **the same address previously** held T18's `NativeThread`, and that `NativeThread`'s strong reference count was forced to 0 (a `Release` that should have decremented a `CZMQParcel` was, because of address-reuse misalignment, applied onto the `NativeThread`), it can be freed quietly without tripping the `CHECK`. This is the same class of problem as the `CProxy::Release` reference-count misalignment fixed earlier in this repository (one stack's `Release` runs onto a member of another object), except this time it lands in the runtime layer.
3. **The release order of `Thread::GetCurrentThread` / `mTlsPtr.mPeer`** — the end of `CreateCallback` goes `Unregister(self)` → `self->Destroy()` → `Release` of `mTlsPtr.mPeer` (that is, `Thread* peer`). If the peer **has already been released somewhere else before this `Release`** (for example `AutoPtr = nullptr` after `Join()` in `RunBurst` comes too early, or the `IsAlive` implementation on the `Join()` path depends on a peer that is still alive), a chain of releases can follow.
4. **TLS is cleared later than `delete self`** — the current order in `NativeThreadList::Unregister` is `self->Destroy(); ...; delete self; ReleaseThreadId(); pthread_setspecific(sPthreadKeySelf, nullptr);`. There is a very narrow window between `delete self` and `pthread_setspecific(..., nullptr)` (even on the same thread). If steps such as `Locks::sThreadExitCond->Broadcast` get scheduled early on the same thread (this should not happen, but it is a theoretical risk), another thread can read the freed pointer before `pthread_setspecific`.

## Work already done

- The 4 new concurrent scenarios in `test/stress/src/StressConcurrency.{cpp,h}` and `test/stress/src/StressScenarios.cpp` can each **run on their own** (`STRESS_STEP=22|23|24|25`), and no new fault introduced by them was seen.
- The existing refcount self-check of `test/stress` is `refErr=0`, `Crashes=0`, `stateErr=0`, `Reference errors=0` across three stress rounds (release 25 min, aubsan random concurrency=4 for 1500s, and aubsan step-21 / 25 / random concurrency=1).
- Already committed: `a06608d3` (x86_64 fix), `ffca76e2` (the equivalent fix on the other four architectures), `6d090458` (the `CProxy` reference-count misalignment fix).

## Not in this commit

- **libcore and serviceruntime were not changed**. This report only gives the stack, the reproduction conditions, and the suspects. The next commit should be completed inside libcore, together with a minimal-reproduction gtest.
- **This experimental random-plus-concurrency test was not added to CI**. This test path is still `tools/runStressTest.sh`, separate from the functional-regression script `./tools/runAllTests.sh`.

## Suggested reproduction path

The shortest path hits it 1 time within 5–10 minutes:

```sh
for seed in 777001 777002 777003; do
    ./tools/runStressTest.sh --target aubsan --duration 300 \
        --threads 8 --concurrency 4 --random --intensity high \
        --seed "$seed" --warmup 5 --report-interval 60 \
        --results-dir "/tmp/uaf_${seed}" -s
done
```

To pin the stack exactly on "which frame's `Release` wrongly deletes T18's `NativeThread`", add one `LOG_FATAL_IF(addr_in_set(addr))` assertion each on `~NativeThread` in `libcore/src/como/core/NativeThread.cpp` and on `RefBase::operator delete` at `como/runtime/util/comoref.cpp:1288`, so the next UAF prints directly "who last held this address".
