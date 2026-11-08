# 白盒测试覆盖情况报告

原则：不追求数量，追求「同一断言在改前必红、改后必绿」的检出能力；每批判据均配改前对照
（回退重编实测红）与恢复后全绿。

## 本审计系列新增判据（3948 → 3965，+17）

| 模块 | 二进制 | 新增 | 形状 |
|---|---|---|---|
| Objects | testObjects | 2→3 | int 边界差分（0/MAX/MAX 通过、MAX/1/MAX 拒） |
| StringBuilder | testStringBuilder | 33→34 | 拒答序列三处传播 CME 且内容原样（改前内容写坏） |
| regex | testRegex | 54→58 | null 替换 NPE、八行替换形状差分、组号三处 IOOBE、Reset(null) NPE |
| Collections | testCollections | 103→105 | 拒答走法 19 元素 Reverse 不写、拒答元素 ReplaceAll/IndexOfSubList 传播 |
| Writer | （B250 前批）| testPrintWriter 20→21 | print/println 拒答传播且一字不写 |
| Timer | testTimer（新目录） | 0→9 | 合同全覆盖（见编年） |
| 全构件反射 | testClass（B241 系列） | +2 | 全构件构造门扫描 + deleted 构造器拒答 |

## 差分测试方法

- 桌面 JDK 17 探针（/home/xilong/hd8t/tmp/jprobe/Obj9、Re9 等）取数值真值；
  COMO 的 Integer 盒子哈希=值本身，使 Objects::Hash 可做数值级差分（hash(null)=31、
  hash(null,null)=961、hash(-1,1000000)=1000930）。
- 无法直接差分的（TimerTask::Run 无失败通道等）逐一记档于语义一致性报告。

## 覆盖缺口（诚实记录）

- Timer 此前整体无测试（本系列补 9 例；fixed-rate 的节奏精度只做了宽松区间断言）。
- NativeDecimalFormat/ICU 深处、Scanner、BigInteger（native 依赖）未做差分。
- Collections 包装类族有 103 例既有覆盖 + 35 处 UOE 白盒核验，未逐一差分。
