# COMO Libcore 全面质量审计（2026-11）

任务：代码走查、语义一致性验证、白盒测试、内存安全、并发与随机测试、长期压力。

- 01 代码审计报告
- 02 Android 语义一致性报告
- 03 白盒测试覆盖情况
- 04 内存安全与生命周期
- 05 并发正确性
- 06 缺陷清单及修复记录
- 07 尚存风险及后续建议

底账：`docs/ai/known-issues.md`（B241–B255 及更早）、
`docs/libcore/jsr166_tests_migration.md` 编年（逐批事实与判据）。
基线：release 全套 248 二进制 / 246 passed / 0 failed / 8 skipped / 3989 例零失败（未纳入 RPC 的 5 例，见 07 第 4 条）；
soak 5 种子 ×300s 全 rc=0、lost from maps 0。
