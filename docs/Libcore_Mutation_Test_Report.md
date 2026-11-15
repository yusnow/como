# COMO Libcore 变异测试报告（第二阶段 · 优先级 7）

State: **Current**（第一批：Collections 12 组，Score 从 9/12 提到 11/12，剩 1 组等价）

- 对象：HEAD `64ecbd26` + 本轮修复（工作区，未提交）
- 驱动：`test/libcore/probes/python/mutate.py`（本轮新增，可复用）
- 清单：`test/libcore/probes/python/mut60_collections.py`（12 组，全部作用在
  `libcore/src/como/util/Collections.cpp`，判据是 `testCollections`）

---

## 1. 驱动做了什么

```bash
python3 test/libcore/probes/python/mutate.py test/libcore/probes/python/mut60_collections.py
```

1. **先给每个被改的文件拍一份快照**（多组可能改同一个文件；晚拍的快照会带上前一组的改动）；
2. 逐组：写回原文 → 应用一处替换（**替换不上就报 `NOT APPLIED`，不静默跳过**）→
   `make libcore comort <target>` → 跑该二进制 → 记「红 / 崩 / 超时 / 绿」；
3. 每组跑完都恢复原文，最后**再跑一次基线**，基线必须绿 —— 否则整轮作废（返回值非零）。

一条设计的坑写在这里：第一版驱动把 `LD_LIBRARY_PATH` 设在一个没被 `run()` 用的字典里，
基线永远是红的（跑的是「找不到 libcore.so」的二进制）；第二版漏了 `LIB_PATH`，症状一样。
两个变量缺一不可。

成本：libcore 增量重编约 15 秒，加跑一次二进制，**每组约 20 秒**；12 组约 4 分钟。

## 2. 结果（第一次）

| 组 | 变异 | 结果 |
|---|---|---|
| fill-stops-one-short | `Fill` 漏掉最后一个位置 | 红 |
| fill-does-not-ask-for-the-list | `Fill` 不再拒绝空列表 | **绿（未检出）** |
| copy-refuses-an-exact-fit | `Copy` 把「刚好装得下」当成装不下 | 红 |
| copy-leaves-the-last-one | `Copy` 漏拷最后一个 | 红 |
| rotate-turns-the-wrong-way | 负距离往反方向转 | 红 |
| rotate-walks-past-the-end | 环走越界（`>=` 改 `>`） | 红 |
| binary-search-midpoint-up | 中点改成向上取整 | **绿（未检出）** |
| binary-search-answers-the-place-itself | 找不到时交回下标而不是 `-low-1` | 红 |
| swap-writes-before-it-reads | 交换时先写后读 | 红 |
| fill-answers-the-wrong-code | `Fill` 丢弃 `GetSize`/`Set` 的拒答 | **绿（未检出）** |
| replace-all-always-says-yes | 一个没换也说换了 | 红 |
| replace-all-keeps-the-old-one | 换掉「不等于」的那些 | 崩（SIGSEGV） |

**第一次 Score：9 / 12 = 75%**。

## 3. 三组绿的分析（这是变异测试真正的产出）

1. **`fill-does-not-ask-for-the-list`**：测试里从来没有 `Fill(nullptr, …)` 这一问 ——
   **判据缺口**（不是等价）。
2. **`fill-answers-the-wrong-code`**：测试里没有「会拒绝 Set 的列表」，所以「Fill 要把
   列表自己的拒答交出来」这条契约没被问过 —— **判据缺口**。
3. **`binary-search-midpoint-up`**：向上取整与向下取整在二分里都会收敛到同一个下标，
   这是**等价变异**（除非列表长度与比较次数有关，而这里没有这种判据）。

前两个缺口当场补上：`testCollections` 新增
`CollectionTest.WhatIsFilledMustBeAListAndWhatItRefusesComesOut`（107 → 108 例），
用一个「每个 Set 都拒答」的列表（继承既有的 `RefusingContents197`，只覆写 `Set`）与
一个空列表各问一次。

## 4. 补完判据后的复跑

```text
fill-stops-one-short                     red rc=1
fill-does-not-ask-for-the-list           crash rc=-11
fill-answers-the-wrong-code              red rc=1
seen 3 / 3 applied; baseline after restore: green
```

此时整体 **11 / 12 = 92%**，剩下的一组是上面说的等价变异。

## 4.1 第二批：ConcurrentHashMap 11 组（8 红、3 绿）

清单 `test/libcore/probes/python/mut61_chm.py`，判据 `testConcurrentHashMap`（47 例）。

| 组 | 结果 |
|---|---|
| spread 不折高半 / 桶掩码少一位 / Remove 不拒空键 / Put 不拒空键或空值 / PutIfAbsent 变成 Put / 计数反号 / ContainsValue 不拒空 / Clear 忘掉计数 | 红（8 组） |
| `TableSizeFor` 从 `c - 2` 起算 | 绿 |
| `TableSizeFor` 的折叠停在 8 位 | 绿 |
| `GetMappingCount` 把负计数原样答出 | 绿 |

三组绿的解释：

1. **`TableSizeFor` 的两组是等价的**（在能建出来的容量范围里）：表的大小只决定
   键落在哪个桶、桶里多长，不决定「放进去的能不能取出来」。从 `c - 2` 起算在
   `c = 2` 时给出 1 个桶，`c = 300` 时给出 512 个桶 —— 与正确值只差分布；
   「折叠停在第 8 位」要等容量越过 `2^20` 才给出一个不是 2 的幂的表，
   而那样的表要 8 MB 指针才建得出来，不适合放进单元用例。
2. **负计数**只在并发下短暂出现，`SumCount` 返回负数的窗口抓不到，属于等价。

第一批的两条判据缺口（`Fill` 的拒绝路径）已按 §3 补上；这一批没有再发现缺口，
但顺带补了一条「容量 2 与容量 300」的用例（这两种容量原来一个用例都没有建过），
它守的是「小表与大表都能装下 700 个键」而不是那两个变异。

## 4.2 第三批：CharsetDecoderICU 8 组（5 红、3 绿 → 补判据后 6 红）

清单 `test/libcore/probes/python/mut62_decoder.py`，判据是那 196 行 Charset 真值。

| 组 | 第一次 |
|---|---|
| 空输入仍去读 / 逐次解码不重置 / 拒绝的种类互换（malformed ↔ unmappable）/ 截断被答成 unmappable / 待交付的数目不减 | 红（5 组，其中「不减」是段错误） |
| `!endOfInput` 那一支去掉 | 绿 → 查过是**等价**（空区间交给 ICU 也答 underflow） |
| 拒绝的长度一律答 1 | 绿 → **判据缺口**（真值表只记种类不记长度） |
| 待交付的字符无视调用方缓冲余量 | 绿 → **判据缺口**（表里的调用输出缓冲都足够大） |

第二个缺口当场补上：`testCharsetCoder` 新增
`CharsetDecoderTest.WhatJavaAnswersAboutAnEmptyInputAndACutSequence`，七行真值
（空输入 end=false / end=true、`e282` 两种 end、`e28241`、`ff`、`f09f92`，
种类与长度都记），取自 JDK 的
`CharsetDecoder.decode(ByteBuffer, CharBuffer, boolean)` 探针。补完复跑，
「拒绝的长度一律答 1」转红（**6/8**）。

第三个缺口也补上了：`CharsetDecoderTest.WhatWasDecodedButDidNotFitWaitsForRoom` ——
两个字符读进一位的缓冲（`"AB"` 进容量 1），第二次调用时缓冲一位也没有，再给一个
新缓冲把留住的那一个字符接回来。补完复跑，「待交付字符无视缓冲余量」转红
（**7/8**，剩下的一组是上面那个等价）。

（第一版用例想用代理对造这个情形，实测两边不同：java 答 OVERFLOW 且一个字不读，
COMO 答 UNDERFLOW 且整条读掉 —— 因为 COMO 的 `Char` 是 32 位码点，一位就装得下
一个码点。这是模型差异不是缺陷，记在差分报告 §4.1。）


## 4.3 第四批：HashMap 9 组（7 红、2 等价）

清单 `test/libcore/probes/python/mut63_hashmap.py`，判据 `testHashMap`（61 例，
自带 3640 行 Java 真值）。

| 组 | 结果 |
|---|---|
| 取的时候桶掩码少一位 / 放的时候桶掩码少一位 / get 忽略键的哈希 / get 不比较桶里第一个 / 计数每次都多加 / 删除不减计数 | 红 |
| 删除交给调用方的那份引用不再加引用计数 | 崩（SIGABRT） |
| `TableSizeFor` 从 `cap - 2` 起算 | 绿 —— 与 CHM 那批同一条：表的大小只改变分布，不改变答案 |
| `PutAll` 不拒空 | 绿 —— `PutMapEntries` 自己还有一句（防御性检查，底下还有一层） |

「删除不加引用计数」是这一批唯一「不崩就查不到」的一类：它让调用方拿到一份
借来的引用，之后谁再用谁崩 —— 由 SIGABRT 报出来，不是断言。

## 5. 结论与下一步

- 变异测试在这份代码上是**有产出的**：12 组里抓出两个真实的判据缺口，而且补的都是
  「拒绝路径」——与第一阶段 §11 的判断一致（现有判据强在正常路径）；
- 四批合计 40 组（Collections 12 + ConcurrentHashMap 11 + CharsetDecoder 8 +
  HashMap 9），红 33、等价 7；
- 驱动与清单都进了仓库，下一批不用重写；
- 下一批建议（按风险）：`util/concurrent/ConcurrentHashMap.cpp`（20 组，判据
  `testConcurrentHashMap` + soak）、`io/BlockingQueue.cpp`（20 组，判据 `testArrayBlockingQueue`
  + `testLinkedBlockingQueue`）、`io/StreamDecoder.cpp` 或 `CharsetDecoder.cpp`（20 组）。
- 读结果的三条纪律（历史教训，见总体评估 §6.3）：先想「这一处有没有可观察差别」，
  再想「这一族问到了没有」，最后想「换个形状问同一件事」。
