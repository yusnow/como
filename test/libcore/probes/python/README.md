# 探针 Python 工具（Bug Hunting 会话沉淀）

这些是 B188–B202 各批 Bug 挖掘中使用的扫描、变异与修复脚本，随探针目录一起入库，
供复现与复核。脚本写于会话当时，其中的绝对路径（仓库根、输出树、备份目录）需按
本机调整；每个脚本的用途、对应 Bug 编号与判据见 `docs/ai/known-issues.md` 的
B 表与 `docs/libcore/jsr166_tests_migration.md` 的编年。

## 扫描器

| 脚本 | 用途 | 对应 |
|---|---|---|
| `scan_nullparam.py` | 扫「接口指针参数不判空、getter 返回值当对象用」——输出候选清单（310 条，修 13 处即 B189） | B189 |
| `misra_scan.py` | MISRA「一行一条语句」扫描（字符串/注释空白化、括号深度、逐行独立判定） | 格式批 |
| `fix_comod_all.py` | 全库扫 `while (X->HasNext(v), v)` 逗号 walk（B194/B195 同族定位器） | B194/B195 |

## 变异脚本（判据有效性验证）

每个脚本的模式：备份源文件 → 摘掉守卫（或重新引入缺陷）→ 重编 → 跑判据 → 恢复 →
基线核对。**恢复一律用 cp 备份（不能用 git checkout，会连带回退未提交的修复）**；
build 必须走 `source build/envsetup.sh`（cdlc 需要）。

| 脚本 | 摘掉的守卫 | 判据 |
|---|---|---|
| `mut189.py` | 判空三式（Add/ContainsValue/ChoiceFormat） | nullprobe 8 用例 |
| `mut190.py` | LTQ 的两半修复 | 家族清尾用例 |
| `mut192.py` | StringFactory 的 Decode 回答与空缓冲守卫 | testCharsetCoder |
| `mut193.py` | Append/ToString 的传播链 | testVector |
| `mut194.py` | AbstractCollection 的 walk 守卫 | testCollections |

## 修复器（机械批量应用）

| 脚本 | 用途 |
|---|---|
| `misra_fix.py` | 按扫描清单拆「一行多语句」（183 处；注意先备份、分号补回） |
| `fix_comod.py` | 单文件的逗号 walk 改写（体首重问模式） |
| `fix_comod_all.py` | 全库 57 处逗号 walk 改写（B195；头行必须真替换，B195 批的第一版只插了体首重问、条件还在——靠 grep 复扫兜住） |

## soak 构建辅助

| 脚本 | 用途 |
|---|---|
| `add_rounds.py` | 向 `comoConcurrentSoak` 插入三类轮次的注入脚本（B201 批的构建过程存档） |
| `move_rounds.py` | 轮次函数从函数体挪到顶层的作用域修复（同批） |

## 位置约定

脚本默认引用：
- 仓库根：`/home/xilong/como/como`
- 构建输出：`out/target/como.linux.x64.rls`（或 `.dbg.address-undefined`）
- 备份/清单：`/home/xilong/hd8t/tmp/nullcheck/`（会话临时目录，已随仓库入库存档的
  只有本目录内的脚本本体）

C++ 侧的最小复现程序（`ltq_repro.cpp`、`sq_repro.cpp` 等）是 C++ 源，留在会话目录；
其构造要点已写进编年条目。
