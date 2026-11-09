# 并发正确性测试报告

## 长跑基线（当前 HEAD，2026-11-08）

- `comoConcurrentSoak`（release 树）：5 种子（20261099/20261018/424242/555001/90210）
  ×300s——全部 rc=0、`lost from maps 0`、零崩溃、零 Asan 报告。
- 该 soak 的语义判据是 `lost from maps`（put 成功却 get 不到即计数），与 Asan 报告并列。

## 本审计系列的并发面结论

- CHM/CLQ 的静默点回收谱系（7817ebd7、c8779d31、37fc08dd、b97620df、2c328d16、
  08474ea9、8352b88d）之上未见回归；本轮审计未触及并发数据结构的加锁路径。
- 引用计数并发判据（AutoPtr 拷贝/释放交叉、REFCOUNT_ADD/RELEASE 交叉）在 TSan 双树绿
  （B236 系列）；**并发判据也须先问「这操作契约上允许吗」**——B236 第二例判据
  曾以未持有的引用做 Release 随机游走，修正后才可作数。
- Observable/Timer 的锁面走查：AutoLock 覆盖全部状态读写、通知在快照+锁外进行，
  与 java 一致。

## 既有已知并发形状（未在本系列重开）

- TSan 树的既存 singleton 竞争集（几十条，halt_on_error=0 下逐二进制看用例数）。
- 定时类「会等」方法被随机探针抽中挂起——探针侧已有 WaitsForAnotherThread 跳过。

## 长期压力（30 分钟，runStressTest.sh，2026-11-09）

- Result PASS：客户端/service/servicemanager 的 RSS 平坦（34→37MB）、
  threads 6→6、fds/sockets 回到原值、零崩溃零错误。
- **过程中修掉工具的一处隐患**：压测脚本重配置 cmake 时靠
  `make help` 找子目录目标来回填 ZeroMQ 开关（永不命中）——环境不带
  开关时静默剥掉 comort 的 ZMQ、servicemanager 无法应答。守卫改读
  `comort.dir/build.make` 的 ZeroMQ 痕迹，修复后无开关环境重跑一次
  通过（tools/runStressTest.sh，编年同日条目）。

## 观察到的环境事实（判读套件红时先看这些）

- dbus 独有名在负载下可被总线回收（testBugHuntRPC 偶发三例红，单跑全绿）。
- 复用 shell 的 LD_PRELOAD=libasan 残留会让 release servicemanager 死于
  "ASan runtime does not come first"，连带 5 个二进制 0/0。
- 套件 `-t` 缺省树依赖启动 shell 环境——跨树操作后务必看日志头 `Build dir` 行。
