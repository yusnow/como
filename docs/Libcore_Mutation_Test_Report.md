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

## 5. 结论与下一步

- 变异测试在这份代码上是**有产出的**：12 组里抓出两个真实的判据缺口，而且补的都是
  「拒绝路径」——与第一阶段 §11 的判断一致（现有判据强在正常路径）；
- 驱动与清单都进了仓库，下一批不用重写；
- 下一批建议（按风险）：`util/concurrent/ConcurrentHashMap.cpp`（20 组，判据
  `testConcurrentHashMap` + soak）、`io/BlockingQueue.cpp`（20 组，判据 `testArrayBlockingQueue`
  + `testLinkedBlockingQueue`）、`io/StreamDecoder.cpp` 或 `CharsetDecoder.cpp`（20 组）。
- 读结果的三条纪律（历史教训，见总体评估 §6.3）：先想「这一处有没有可观察差别」，
  再想「这一族问到了没有」，最后想「换个形状问同一件事」。
