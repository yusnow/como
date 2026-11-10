# Android Libcore 语义一致性报告

方法：对每个候选分歧，先在 Android 源码（/media/.../Android8_0/libcore/ojluni）确认 java 行为，
桌面 JDK 17 探针取数值真值（javac/java 于 /home/xilong/hd8t/tmp/jprobe），COMO 侧以同形状判据差分。
「COMO 与 Android 一致、与桌面 JDK 不同」的既有结论（URI 批等）继续有效。

## 已验证一致（抽样列举）

- Objects 全方法面（hash/equality/checks 的边界与数值）、StringJoiner（null 元素、Merge 剥离前缀、
  ToString 幂等）、Observable（逆序通知/快照/clearChanged 时点）、Timer 的边界与节奏
  （fixed-rate 从上一次起算、fixed-delay 从结束起算、Cancel 后不跑、Purge）。
- regex 替换形状八行（$x/$结尾/\结尾/${x 四 IAE；\q、$12 组-数字边界、${name}、$0 文本）。
- Formatter %h（B235）与 %s（B248）的传播语义；%b 不调 toString（真值确认后不改）。
- Collections utility：Reverse 的 REVERSE_THRESHOLD 分支、Rotate 的环走法、Copy 的短源拒绝、
  Disjoint 的小表优先、Shuffle 的 Fisher–Yates。

## 已知且接受的语义分歧（记档，非缺陷）

| 项 | java | COMO | 记录 |
|---|---|---|---|
| TieBreakOrder 定序 | System.identityHashCode | 用户哈希（自洽；运行时无身份哈希原语） | B249 判不修 |
| 任务异常杀死 Timer | RuntimeException 杀死 TimerThread | TimerTask::Run 为 void、无通道 | 本系列记档 |
| 静态工具的异常传播 | equals/hashCode/toString 抛则传播 | Boolean/String 返回无 ECode 通道（Objects/MatchesField/BinarySearch0(Object) 等） | B234 清单 + B247/B252 |
| 数组越界异常名 | ArrayIndexOutOfBoundsException 是 IndexOutOfBoundsException 的子类 | 一律 IndexOutOfBoundsException 族 | B33 起既有记录 |

## 轮次更新（2026-11-09，第十六～二十三批）

- **新增一致面**：Timer 合同九问、Scanner 的替换/组号/closed 语义、
  Exchanger 的会面时序（B257 修复后与 java 的「先完成者定局」对齐）、
  DelayQueue 的「可用性先于 deadline」循环序（B259 修复后与 ojluni
  的 peek→delay→nanos 对齐）、TimeUnit 的溢出饱和（与 Android8
  TimeUnit.java 195–203 行逐行同构）、SynchronousQueue/LTQ/COW 族
  的「永不持有/快照/缺席即拒」语义、ThreadPoolExecutor 的
  Android-changed（setCorePoolSize 不拒超过 max）。
- **新增已接受分歧**：Timer 的任务异常语义（TimerTask::Run 为 void）、
  ListIterator 的 set/add（COMO IIterator 接口面缺）、timed Offer 的
  null unit（本库 IBlockingQueue 契约，java 不理会）、TieBreakOrder
  （B249 定案）。

## 已修正的迁移错误（详见缺陷清单）

B241–B255 与更早 B226–B240 各行，其中「与 java 语义相反/缺检查」的：
B242（toArray 拒答应传播）、B243（lastIndexOf 应从尾走）、B244/B245（元素级相等应传播）、
B246/B248/B250（toString 拒答应穿出）、B251（垃圾长度不应写入）、B252（null 替换应 NPE）、
B255（组号越界应 IOOBE、reset(null) 应 NPE）。

B262（`java.io.SequenceInputStream`，三处 + 一处吞回答）：java 的 `nextStream()` 每跑完一个流就
`close()` 它（第二个也在内），`close()` 把 `in` 置空所以此后 `read()` 答 **-1**、`available()` 答 **0**，
而 `read(byte[],off,len)` 拿到组成流的空程（0）时**跳到下一个流**；`close()` 与流转场时 `in.close()`
的回答会被抛出去并停在那个流上。COMO 原来「第二个永不关、关闭后答 IOE、空程原样交回、Close 回答全丢」。
B266（`java.lang.Math.toRadians/toDegrees`）：java 的 `Math` 是 `angdeg * (PI/180)` / `angrad * (180/PI)`，
而 `StrictMath` 才是 `angdeg / 180.0 * PI`。本库没有 StrictMath，照 StrictMath 的写法实现，于是
随机 300 个 double 里有 132 个（弧度与角度合计 600 个答案）差 1 ulp；改成「先算比率再乘」后逐字相同。

B265（`java.lang.Math.round(double)`）：java 不是「加半个再取整」，而是取指数、把尾数右移再
`(r+1)>>1`——因为 `0.49999999999999994 + 0.5` 在 double 里会被舍成 1.0，加半的实现答 1，java 答 0
（它的 javadoc 说的「最接近的 long」也正是 0）。**探针自己的坑**：真值里 NaN 的位要用
`doubleToRawLongBits`，`doubleToLongBits` 会把 NaN 规范化成 0x7ff8…，而 `copySign(NaN,-1.0)` 与
`IEEEremainder(5.0,0.0)` 的原始位是 0xfff8…。

B264（`java.math.BigInteger.isProbablePrime`）：java 先把数取绝对值再问（`if (certainty <= 0) return true;
BigInteger w = this.abs(); ...`），所以 `-97` 答 true；本库把带符号的数直接交给素性测试，所有负数一律 false。
同族的 `NextProbablePrime` 这一边是明写拒绝负数的，两处口径本来就不一致。**保留的一处差异**：`341`
（11×31）在 certainty = 1 时 java 答 true（只做一轮 Miller-Rabin），本库答 false —— 更严格，保留。

B263（`java.math.BigInteger` / `java.math.BigDecimal` 的 `hashCode`）：java 的
BigInteger 是 `h = 31*h + mag[i]` 且 **`mag[0]` 是最高位 limb**，本库原来乘数 33、从低位 limb 起折；
java 的 BigDecimal 是 `31 * unscaledValue().hashCode() + scale`，本库原来是 Harmony 的
`33/17` 两次折叠。两边 `equals ⇒ 同哈希` 的契约都成立，**差别只在那个数本身**（`1.0`：311 对 5611；
`4294967296`：31 对 1）。探针 `/home/xilong/hd8t/tmp/jprobe/hashes.java` ↔
`/home/xilong/hd8t/tmp/hashes.cpp`（17 个整数 + 15 个小数，改前 32 行里 28 行不同、改后逐字相同）；
大数算术另有 6800 行差分（`BG1.java` ↔ `bg1.cpp`，200 组随机大数、25 个操作）**全净**；
小数的算术面也有 **1427 行**差分（`BD1.java` ↔ `bd1.cpp`，36 个字面值 ×
toString/plainString/engineeringString/scale/precision/unscaled/hash/negate/abs/plus/
stripTrailingZeros/movePoint±2/setScale 四式/divide 六位/ulp/toBigInteger，再加第二操作数的
add/subtract/multiply/remainder/divideToIntegralValue、scaleByPowerOfTen、setScale 不带舍入的
成败），再加 **MathContext 一族**（`round` 用 precision 3/HALF_EVEN、1/HALF_UP、5/DOWN 三档，
`add(mc)`/`multiply(mc)`/`divide(mc)`/`pow(2,mc)` 与非终止除法的 ArithmeticException），
**除上面那三行零的 stripTrailingZeros 外逐字相同**——舍入那一侧（半偶、半上、向下、precision 截断）
没有找到缺陷。素性一族 217 行见 B264。
BigDecimal 的 `stripTrailingZeros` 对零保留标度是**已定案的有意偏离**（既有用例
`AZeroKeepsWhatItStandsAsWhenTrimmedHere` 与编年在案），本轮不动。

**探针**：`/home/xilong/hd8t/tmp/jprobe/SIS1.java`（三个自写流：记关闭的 Traced、只答空程的 ZeroStream、
分别观测「关到底」「空程跳过」「先关后读」）。这一处按 java 对齐的后果是**与 `IInputStream.cdl` 里
「关闭后再读答 E_IO_EXCEPTION」的一般说法不同**，已在 B262 行记档。
