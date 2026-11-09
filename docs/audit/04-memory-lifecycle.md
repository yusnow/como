# 内存安全及生命周期检查报告

## 本审计系列直接相关的内存发现

- **B251（最重的一处）**：`Append(ICharSequence*)` 丢 `GetLength` 回答后，
  垃圾长度走进 `Append(s, 0, len)` 把 builder 内容真实写坏——改前对照实测
  `"kept"` → `"nnullkept"`。已修（四处 FAIL_RETURN），判据钉「内容原样」。
- **B253**：`Reverse` 迭代分支丢回答后 `Set(垃圾)` 把表写坏（改前 walksets=18
  次垃圾写入）。已修，判据钉「拒答后一字不写」。
- **B255**：`Start/End(group)` 组号越界读 `mMatchOffsets`（release 下无 CHECK、
  静默交垃圾值）。已补守卫。
- **B241**：cdlc 生成的 deleted 构造器 `CreateObject` 答 NOERROR 却不造物——
  「答成功即有物」契约被生成代码打破。修于生成器源头，A/B 证明元数据字节未动。

## 走查后确认安全的

- `Arrays` 的 Sort 家族：`stable_sort` 在同一数组内搬移裸指针值（不碰引用计数、
  总持不变）；`Copy` 用 `Set`（AddRef 正确）；重叠搬移已由既有「只读一次」系列
  （37fc08dd 等）覆盖。
- io 打开路径：FileInputStream/FileOutputStream 构造失败无 fd 泄漏（open 是最后
  一步可失败操作）；RandomAccessFile 的 Close 幂等/SetLength 守卫；ServerSocketChannel
  的 Accept→Adopt 失败路径为死路径。
- 生成代码的构造失败路径：`delete _obj` 与 calloc 分配族的搭配是工程既有惯用法，
  ASan（aubsan 全套与各批抽查）未见 alloc-dealloc 报告。

## 轮次更新（2026-11-10，第二十四～二十七批）

- **B260**：TimeUnit::Sleep 的毫秒以下余数经饱和转换算出垃圾（≥ms
  单位的大值）——修照 java 的 excessNanos 逐单位（≥ms 恒 0）。
- **B261**：security 的 Permission 族占位实现全家（构造丢参/Implies
  恒 true/IsReadOnly 恒 true/不存储）四层全修，testPermissions 新
  目录 4 例（client 模式生成 + 11 行 JDK 通配差分表）。
- **「待注入路径」清单清零**：五类私有成员 GetHashCode 的被哈希对象
  全部不可拒（String 盒/纯算术/基类身份哈希），查后不改。

## 工具证据

- aubsan（ASan+UBSan）：本系列每个触及的二进制单跑零报告；release 全套 3965 例零失败。
- **aubsan 全套（2026-11-08，显式 -t）**：245 二进制 / 244 passed / 0 failed /
  3965 例零失败、零 Asan 报告（与 release 246 之差为该树既有的 testCompiler
  gtest.a 缺口，testTimer 已计入）。
- 并发 soak：5 种子 ×300s 全 rc=0、`lost from maps 0`（CHM/CLQ 引用计数与生命周期
  的长跑证据）。
- TSan：B236/B239 系列的两例判据在 TSan 树绿（历史批次）。

## 模型限制（无法在本签名模型内修复，均已记档）

返回值无 ECode 通道的静态工具（Objects::Equals/GetHashCode/ToString、
Arrays::BinarySearch0(Object[]) 对 null 元素、FieldPosition::MatchesField、
Arrays::GetHashCode(Object[])）——详见 known-issues B234 清单与 B247/B252 记档。
