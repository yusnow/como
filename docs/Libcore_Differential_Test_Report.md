# COMO Libcore 差分测试报告（第二阶段 · 优先级 1）

State: **Current**（第一批：Charset 逐步解码 196 行真值；一行未差）

- 对象：HEAD `64ecbd26` + 本轮修复（工作区，未提交）
- 方法：仓库内写 Java 探针（`test/libcore/probes/`）→ 跑出真值 → 把它变成 C++ 的表驱动用例 →
  逐行比对「结果 + 产出的字符」
- 判据：先让改前的实现跑一遍（能红才说明表是真的），再修；修不了的要写成「已记档的偏离」

---

## 1. 为什么从 Charset 开始

第一阶段的清点里，`io` 是缺陷最集中的目录（历史 5 条，且都是「一处修完、同族的其它类漏掉」），
而 `io/charset/coder` 这 46 个用例里**一行 java 真值都没有**，全靠人手写的期望。
字符集解码又恰好是「照 java 移植最容易走样」的地方：坏字节的长度、代理对、
截断序列该答 underflow 还是 malformed，每一条都能差一格。

## 2. 探针与真值

`test/libcore/probes/io/coder/CoderDiff.java`：七个字符集（UTF-8 / UTF-16 / UTF-16LE /
UTF-16BE / GB18030 / ISO-8859-1 / US-ASCII）× 28 个字节序列（空、单独一个续字节、
过长编码 2/3/4 字节、三个截断序列、两个代理半区、超出 U+10FFFF、非法字节 0xFF/0xF8、
两种 BOM、NUL、GB18030 的两字节与四字节合法/截断/非法尾、以及「好字节夹坏字节」）。

每个组合问一次 java 的 `CharsetDecoder.decode(bb, cb, true)`，写下：

- 这一步的结果种类（underflow / malformed / unmappable / overflow）；
- 写出的字符（按码点十六进制，逗号分隔）。

共 **196 行**。

## 3. 用例

`test/libcore/como/io/charset/coder/main.cpp` 新增
`CharsetCoderDiff.WhatJavaAnswersForBytesThatAreNotText`，表驱动、每行问两件事：
结果种类与写出的字符。表就是探针的输出，逐行贴在用例里。

## 4. 结果

| 列 | 196 行里不同的行数 |
|---|---:|
| 结果种类（malformed / unmappable / underflow） | **0** |
| 写出的字符 | **0** |
| 输入的 position（不比较，见 §5） | 113 |

也就是说：七个字符集在 28 个刁钻输入上，**「答什么」与「写出什么」与 java 逐行相同**。
这一批**没有找到缺陷**。

## 4.1 一处**模型差异**（不是缺陷）：一个码点要两位的时候

`CharsetDecoderTest.WhatWasDecodedButDidNotFitWaitsForRoom` 的第一版想用「一个代理对
放进一位的输出缓冲」来造「已解出但装不下」的情形，结果与 java 不同：

| | java（`Char` 是 16 位码元） | COMO（`Char` 是 32 位码点） |
|---|---|---|
| `f09f9880` 解码进 1 位缓冲 | `OVERFLOW`，输入一个字节都不读 | `UNDERFLOW`，整条读掉，写出 1 个字符 |

两边都没有丢字：java 要求调用方再给地方，COMO 的一位就能装下整个码点。差别来自
`Char` 的宽度（这是 COMO 的模型），不是实现缺陷。**写这类用例时不能用 java 的
`CharBuffer` 容量当口径** —— 本树一位等于 java 的两位，凡是「代理对」的用例都要
按码点算。这也解释了为什么解码器里 `mPending` 的容量按「一位 = 至多两位码元」算。


## 6. 第二批：FileChannel 的十五问（全部相同）

`test/libcore/como/io/filechannel` 有 23 个用例、**没有一句 java 对照**，而它守的正是
窗口与文件尾这一类历史高发点。补一组十五问，真值取自 java 探针
（`/home/xilong/hd8t/tmp/jprobe/fc/F.java`，JDK 17），一问一行比：

| # | 问 | java 的答案 | COMO |
|---|---|---|---|
| 1-2 | 新通道的 size / position | `11` / `0` | 同 |
| 3-4 | 读 8 字节，读后的位置 | `8:hello wo` / `8` | 同 |
| 5 | 在文件尾读 | `-1` | 同 |
| 6 | 缓冲没有余量时读 | `0` | 同 |
| 7 | 在位置 6 读 5 字节 | `5:world`，位置仍是 `1` | 同 |
| 8 | 从 0 写 3 字节 | `3`，size `11`，位置 `3` | 同 |
| 9 | 在位置 5 写一字节 | size `6`，字节 `61620000005a`（中间补零） | 同 |
| 10 | `truncate(5)` | size `5`，字节 `68656c6c6f` | 同 |
| 11 | `truncate(10)`（比文件大） | size `3`（不动） | 同 |
| 12 | 在位置 0 写一字节（定位写） | 位置仍 `2`，字节 `51626364` | 同 |
| 13 | `transferTo(0, 5)` | 交出 `5`，位置不动，对端 size `5` | 同 |
| 14 | `position(-1)` | `IllegalArgumentException` | 同（`E_ILLEGAL_ARGUMENT_EXCEPTION`） |
| 15 | 关闭之后读 | `ClosedChannelException` | `E_ILLEGAL_STATE_EXCEPTION` |

十五问**逐字相同**（第 15 问的差别只是错误码的名字：本树里没有「通道已关闭」这个码，
`E_ILLEGAL_STATE_EXCEPTION` 是它唯一能说的话，与「`ArrayIndexOutOfBounds` 与
`IndexOutOfBounds` 之别」同一类，记档不算缺陷）。

**一处测试自己的问题顺带修掉**：`filechannel` 与 `mappedbytebuffer` 两个用例把临时
文件名写死成 `/home/xilong/hd8t/tmp/gb140/...`，换一台机器就跑不起来。改成按
`TMPDIR` 找、没有就用当前目录（套件是在 `OUT_PATH` 里跑的），两个二进制各自重跑
都过（24 / 3 例）。
## 5. 一行「看起来是缺陷、其实不是」的差别（重要）

`consumed`（这一步走掉了几个字节）有 113 行不同：桌面 JDK 在拒绝时把 position 停在
**坏序列的第一个字节**，而 COMO 停在**坏序列的末尾**。

一开始我把它当成缺陷（把 COMO 的实现改成「不吃掉」），改完发现**既有的
`CharsetDecoderTest.AMalformedByteIsBehindThePositionThatIsAnswered` 立刻转红** ——
那条用例的注释（B292）写得很清楚：这一族解码器是 ICU 支撑的，
**Android 的 `CharsetDecoderICU.decodeLoop` 在 `finally` 里按 ICU 的消耗量回写 position**，
所以 Android 也停在末尾。去 `/home/xilong/Android80/libcore/luni/src/main/java/java/nio/charset/CharsetDecoderICU.java`
核对过，确实如此（`setPosition(in)` 在 finally 里，`data[INPUT_OFFSET]` 是 ICU 走过的字节数）。

结论：**这里不能拿桌面 JDK 当参考**。于是：

- 回退了那次「修复」；
- 用例里不比较 position，并在注释里写明两种行为各自的依据；
- position 的 Android 行为仍由既有用例守着。

这条经验值得记住：`java.nio.charset` 这一族在 Android 上是**换过实现**的
（`CharsetDecoderICU`），差分时必须用 Android 的源码当参考，否则会把一个「与 Android 一致」
的地方改成「与桌面 JDK 一致」，反而是回退。

## 6. 这一批留下了什么

1. **196 行真值**进套件：以后改任何解码器（尤其是错误分支）都会被它抓住；
2. 一个**可复用的差分流程**：Java 探针在仓库里（`probes/`），真值可以由任何人重跑；
3. 一条**参考实现的纪律**：Android 换过实现的类，真值必须取 Android 源码（见 §5）。

## 7. 下一批的目标（按风险排序）

| 目标 | 理由 |
|---|---|
| `io/socketchannel` + `io/channels`（42 + 5 例，无 java 对照） | 窗口/边界族的历史高发区；`Pipe`/`ServerSocketChannel` 单机可测 |
| `util/dataview`（49 例，无对照） | ECMAScript 语义，java 侧要用 `ByteBuffer` 且只比对数值转换 |
| `libcore/io`（61 例，无对照） | `Memory`/`Os`/`IoBridge`，可对 `/proc` 与 errno 做对照 |
| `util/stdvector` / `util/stdstring`（75 例） | 没有 java 对应物，只能做「性质判据」（长度、边界、迭代器失效） |

每批的产出方式与这一批相同：先写探针、再生成表、先验证改前能红（如果期望能红），
最后把真值贴进用例。

## 7. 第三批：Scanner 的二十三问（全部相同）

`util/scanner` 只有 7 个用例，而 `Scanner` 是词法 + 数字解析 + 行语义三合一，
历史上出过 B267/B271 两条。补一组二十三问，真值取自 java 探针
（`/home/xilong/hd8t/tmp/jprobe/sc/S.java` 与 `S2.java`，JDK 17）。

一次连续的问与答（输入 `"1 22 foo 3.5\nbar 0x10"`）：

| # | 问 | java 与 COMO |
|---|---|---|
| 1-4 | hasNext / next / nextInt / hasNextInt | `true` / `[1]` / `22` / `false` |
| 5-7 | next / nextDouble / nextLine | `[foo]` / `3.5` / `[]`（空行） |
| 8-11 | next / next / hasNext / next | `[bar]` / `[0x10]` / `false` / 拒答 |
| 12 | 关闭之后再问 | 拒答 |

各自一台 scanner 的七问：

| 问 | java 与 COMO |
|---|---|
| `"+5"` 的 nextInt | `5` |
| `"a\tb"` 的 next | `[a]`（制表符是分隔符） |
| 取走一个 token 之后的 nextLine（`"x 1 2\n3"`） | `[ 1 2]` |
| 只有空白与换行的输入 hasNext | `false` |
| `" 5 "` 的 nextInt | `5` |
| `"99999999999"` 的 nextInt | 拒答（超出 Integer） |
| `"1.5f"` 的 nextDouble | 拒答（不接受后缀） |

**二十三问逐字相同。** 三处拒答的名字与 java 不同，按本树的码记：

| java | 本树 |
|---|---|
| `NoSuchElementException` | `E_NO_SUCH_ELEMENT_EXCEPTION` |
| `IllegalStateException` | `E_ILLEGAL_STATE_EXCEPTION` |
| `InputMismatchException` | `E_NUMBER_FORMAT_EXCEPTION` |

最后一条是**模型缺口**：本树没有「输入不匹配」这个错误码，`nextInt` 对不是数的 token
只能答「数字格式不对」。java 里这两个是不同的类（`InputMismatchException` 与
`NumberFormatException`），调用方分别捕获；移植的调用方按 java 捕获会落空。
不动实现（要改就得先加错误码），记档。

**一处问不出来**：不换行空格（U+00A0，java 不把它当分隔符）—— 这个测试的 reader
按字节当字符交给 scanner（文件里自己写着「这些文本都是 ASCII」），两字节的字符会
变成两个字符，问不到。要问得先把 reader 换成按 UTF-8 解码的那一种。

## 8. 第四批：SocketChannel 的二十问（19 同、1 处真偏离）

`io/socketchannel` 的 42 个用例都是照 java 语义写的，但没有一句「java 这么答」的对照。
补二十问，只挑最容易偏的两块：**socket 选项的默认值**与**通道自称的状态**。真值取自
JDK 17 探针（`/home/xilong/hd8t/tmp/jprobe/sc2/K.java`，回环 + java 自己的
`ServerSocketChannel`）。

| # | 问 | java 与 COMO |
|---|---|---|
| 1-2 | 刚 open 的 isOpen / isConnected | `true` / `false` |
| 3 | 还没绑定的本端地址 | java `null`，**COMO 给了一个地址（B324，已修）** |
| 4-5 | TCP_NODELAY 默认 / 设过之后 | `false` / `true` |
| 6-7 | SO_KEEPALIVE 默认 / 设过之后 | `false` / `true` |
| 8-10 | 收缓冲默认、设 8192 后、发缓冲设 8192 后 | 都至少是请求的那个数 |
| 11-13 | 连上之后 isConnected / isConnectionPending / 本端端口 > 0 | `true` / `false` / `true` |
| 14-16 | 写 5 字节 / 对端读到什么 / 非阻塞读空的 | `5` / `5:hello` / `0` |
| 17 | 本端 shutdownOutput 之后对端读 | java 的通道答 `-1`；这里用 POSIX 的 `read`，答 `0`（同一件事的两种约定） |
| 18-19 | 关闭后 isOpen / 关闭后读 | `false` / 拒答（`E_ILLEGAL_STATE_EXCEPTION`，java 是 `ClosedChannelException`） |
| 20 | 连一个没人听的端口 | 拒答（`E_CONNECT_EXCEPTION`，java 是 `ConnectException`） |

**唯一真偏离是第 3 问（B324）**：`SocketChannel.open().getLocalAddress()` 在 java
（以及 Android 的实现）里答 null，本树答 `0.0.0.0:0` —— 因为实现直接交回
`getsockname` 的答案，没有先问「绑定了没有」。修法是加一句 `!mConnected && !mPending`
就把出参留空；判据是这条二十问用例（去掉守卫，第 3 问立刻红）。

**问不出来的一问**：java 的 `getRemoteAddress()`。本树的 `ISocketChannel` 只有
`GetLocalSocketAddress`，所以「对端端口就是被连的那个」这一问没有对应物（记档）。

**两个名字差别**（不算缺陷，与前面的「子类与父类」同类）：`ClosedChannelException` →
`E_ILLEGAL_STATE_EXCEPTION`，`ConnectException` → `E_CONNECT_EXCEPTION`。

## 9. 第五批：IStdString 的二十九问（与 node 相同），三处不符记档

`util/stdstring` 的 33 个用例没有一句「脚本那边怎么答」。它的 CDL 逐个方法写着
「Corresponds to JavaScript's String.prototype.x」，所以对照物不是 java，而是 **node**。

二十九问（`len`、`indexOf`/`lastIndexOf`（含找不到）、`substring` 三个界内窗口、
`repeat` 0 与 3、`replace` 两问、`padStart` 三问与 `padEnd`、`trim` 四问、
大小写、`contains` 两问、`startsWith` 三问与 `endsWith`、`charAt`/`charCodeAt`）
**全部相同**，已写成 `testStdString` 的
`WhatTheScriptLanguageAnswersForTheSameCalls`（34 例全过）。

三处**不符**没有写进用例，记在 `known-issues` 的 B326 里等一句确认：

| 调用 | node 18 | 本树 |
|---|---|---|
| `substring(-2, 3)` / `(3, 1)` / `(2, 99)` | 钳位与交换（`abc` / `bc` / `cdef`） | `E_STRING_INDEX_OUT_OF_BOUNDS` |
| `replaceAll('', '-')` | `-a-b-c-` | `E_ILLEGAL_ARGUMENT` |
| `padStart(5, '')` / `padEnd(5, '')` | 原样返回 | `E_ILLEGAL_ARGUMENT` |

两条纪律在这里体现：**对照物要先问清楚是谁**（这一族是脚本语义，不是 java），
**契约与实现打架时先取证、不擅自改哪一边**（上一轮 B321 就是急着「照 java 改」，
改完与真值表冲突又回退）。
