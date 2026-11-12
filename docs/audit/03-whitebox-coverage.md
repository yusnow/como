# 白盒测试覆盖情况报告

原则：不追求数量，追求「同一断言在改前必红、改后必绿」的检出能力；每批判据均配改前对照
（回退重编实测红）与恢复后全绿。

## 本审计系列新增判据（3948 → 4000，+52；其中 B263~B267、B271 各批与 Scalb 一族逐条见下表）

| 模块 | 二进制 | 新增 | 形状 |
|---|---|---|---|
| Objects | testObjects | 2→3 | int 边界差分（0/MAX/MAX 通过、MAX/1/MAX 拒） |
| StringBuilder | testStringBuilder | 33→34 | 拒答序列三处传播 CME 且内容原样（改前内容写坏） |
| regex | testRegex | 54→58 | null 替换 NPE、八行替换形状差分、组号三处 IOOBE、Reset(null) NPE |
| Collections | testCollections | 103→105 | 拒答走法 19 元素 Reverse 不写、拒答元素 ReplaceAll/IndexOfSubList 传播 |
| Writer | （B250 前批）| testPrintWriter 20→21 | print/println 拒答传播且一字不写 |
| Timer | testTimer（新目录） | 0→9 | 合同全覆盖（见编年） |
| Scanner | testScanner（新目录） | 0→5 | token 往返、数字问、nextLine 前导空格（JDK 探针）、closed 五问 ISE |
| 全构件反射 | testClass（B241 系列） | +2 | 全构件构造门扫描 + deleted 构造器拒答 |
| Exchanger | testExchanger | 10→11 | deadline 竞速的双向线性化对账（改前 3 跑 1 红） |
| DelayQueue | testDelayQueue | 19→20 | deadline 同刻到期的不变式锁 |
| SequenceInputStream（B262） | testSequenceInputStream | 5→8 | 三个自写流桩（记关闭 / 只答空程 / 拒关）：读到底关闭第二个、关闭后 -1/-1/0、空程跳到下一个、拒关停在那里且仍可读（改前 4 红） |
| BigInteger/BigDecimal 哈希（B263） | testBigInteger / testBigDecimal | 69→70 / 52→53 | 17 + 15 行 java 真值（±2^32、2^63、30 位、1/1.0/1.00、1E+400）+ 同值同哈希与 1≠1.0 的反向对照（改前两条各红） |
| BigInteger 素性（B264） | testBigInteger | 70→71 | 22 值 × certainty 0/1/10/100 的 java 真值（含 ±2、±97、341/561、2^31/2^63/2^127 附近的素数）+ −97/−99 正反对照（改前 −2/−97 六行红） |
| Math 角度换算（B266） | testMath | 29→30 | 24 行位级真值（±0.0、45/90/180/360、1e300、1e-300、两个次正规、NaN、±∞）（改前 7 行红） |
| Integer 的基数转换与解析（查净，无缺陷） | testInteger | 31→32 | 8 行 `toString(x, radix)`（含 `MIN_VALUE` 的 `-80000000`、radix 1/37 退化成 10）+ 三个具名基数 + 11 行 `parseInt`（`+5`、`-0`、`7fffffff`、`-80000000`、溢出、`0x10` 在 radix 16/10 下都抛 NFE、radix 1、空串、null） |
| Character 的 unicode 判定（查净，无缺陷） | testCharacter | 19→20 | 21 个码点 × 8 个判定 + 大小写映射：ASCII、空格与「是空白不是空格」（`\u00A0`）与「是空格不是空白」（`\t`/`\n`）、`ß`→`df`（char 版不能展成 `SS`）、`İ`→`i`、`ı`→`I`、`ς`→`Σ`、阿拉伯/波斯/天城文数字、全角、汉字、`$`、`\0`；外加一行**有意差异**：`😀` 在 java 的 16 位 `char` 里被截成 `0xF600`，本库 32 位 `Char` 保持整码点 |
| InetAddress 的哈希（B275） | testInetAddress | 9→10 | 6 行：`127.0.0.1`→2130706433、`255.255.255.255`→-1、`128.0.0.1`→-2147483647、`::1`→1、两组十六字节（167772160 / 471868456）（改前两条 IPv6 行红） |
| URI 的分量（查净，无缺陷） | testURI | 21→22 | 20 个写法（带 authority/端口/userinfo、`/a/./b/../c` 的 normalize、`HTTP://Example.COM/A` 原样、`mailto:` 与 `a:b` 的 opaque、`file:/a/b` 与 `file:///a/b`、`?q`/`#f`/`""` 的空 path、`//example.com/a` 的无 scheme authority、`%41`→`A` 与 `a%2fb` 的解码、`[::1]:8080` 的 IPv6）+ 4 个非法写法（空格、`http:`、`http://`、host 带空格） |
| readLine 的行尾（查净，无缺陷） | testReader | 15→16 | 15 种文本：`\r` 单独结尾、`\r\n` 算一个结尾、空行是行、EOF 不是行（`""`→N、`"\n"`→`[]N`、`"a\r"`→`[a]N`、`"\r\r"`→`[][]N`、`"a\r\n\r\nb"`→`[a][][b]N` …） |
| StringReader 的 ready 与 skip（查净，无缺陷） | testReader | 16→17 | `ready` 在开头与**末尾**都是 true（java 的 StringReader 恒真）、`skip(-3)`→0、读尽后 `skip(100)`→0 |
| CharArrayReader 的边界（查净，无缺陷） | testReader | 14→15 | 长度 0 的 span 在 EOF 仍答 0、非 0 长度在 EOF 答 -1、越界两端口（`off+len` 超长 / `off<0` / `off>len`）→ IOOBE、`skip(-5)`→0、`skip(100)`→剩余、EOF 处 `ready` 为 false、`mark/reset` 回到开头、关闭后读 → IOE、`close` 两次无妨 |
| DecimalFormat 的解析与特殊值（B274） | testDecimalFormat | 16→19 | 22 行与 java 一致（半截数、`.5`/`5.`、`-0`、`00.5`、`NaN`、括号负号、`0%`、`0.00;(0.00)`）+ 10 行写入（±0.0/NaN/±∞/次正规）+ 4 行已知偏离（逐条注明 java 答案） |
| SimpleDateFormat 的宽松解析（查净，无缺陷） | testSimpleDateFormat | 29→30 | 10 个时间 × 宽松/严格：13 月→次年 1 月、2 月 30 日→3 月 1 日、24:00→次日零点、00:60→01:00、前导空格、尾随垃圾、`2024-01-01` 缺时刻（idx 0 / err 10）、`x`（idx 0 / err 0），答案取「解析后再写回」以免受时区影响 |
| MessageFormat 的边角（B273） | testMessageFormat | 35→36 | 引号/孤引号/越界号/缺参 7 行、choice 的 0/1/2/NaN 4 行、嵌套 choice、4 种坏模式、4 条 toPattern（改前 4 行 choice 红） |
| ChoiceFormat 的拒绝种类（B272） | testChoiceFormat | 19→20 | 5 个「限额不是数字」→ NFE、3 个「形状错」→ IAE、7 个「不是拒绝」（改前 3 个用例红） |
| Scanner 的行边界（B271） | testScanner | 6→7 | 空输入 ×2、无结尾换行、`"\n"` 空行、整行无换行、`\r\n`/`\r`/`\n` 三种行尾（改前该用例红） |
| Scanner 的接受面（B267） | testScanner | 5→6 | 13 个 token 的 java 真值（hex 浮点带点才收、`1d` 拒、`.5`/`5.`/`+7`/`2147483648` 收）+ NaN 行只断言是 NaN（B268）（改前 2 行红） |
| Arrays 的 run、复制与哈希（巡查，无缺陷） | testArrays | 55→56 | 70 余条断言，期望取自本机 java 17：Fill 的 run（反向 IAE 与越界 AIOOBE 分开）、CopyOf（-1 → NegativeArraySize）、CopyOfRange（末尾可越过数组、起点不可以）、AsList、八种 GetHashCode 的定值、ToString 的三种、Sort 的区间与比较器、BinarySearch |
| Collections 的小行为（B286） | testCollections | 105→107 | 40 余条断言，期望值全部取自本机 java 17：rotate 九距离、binarySearch 六插入点、两个 subList 查找（空目标）、frequency/disjoint/addAll/min/nCopies/copy/swap/reverse/fill、asLifoQueue 五步、unmodifiable/singleton/empty 的拒绝、**shuffle 与 java 同种子逐位相同** |
| URI 的读写（巡查，无缺陷） | testBugHuntParse | 18→19 | 固定种子 3000 条（三成随机垃圾 + 七成模板拼接）；接受 1321/拒绝 1679；`ToString → 重新构造 → ToString` 必须逐字相同；扫 3000 个种子≈900 万条，零崩溃 |
| 选择格式的模式（巡查，无缺陷） | testBugHuntParse | 19→20 | 固定种子 3000 个模式 + 每 100 轮一个 250..310 长段；扫 2000 个种子≈600 万个模式，零崩溃 |
| 小数格式模式的小语言（巡查，无缺陷） | testBugHuntParse | 17→18 | 固定种子 3000 个随机模式（`DECIMAL_PATTERN_SEED` 可覆盖）+ 每 100 轮一个 250..310 的长段；扫 2000 个种子≈600 万个模式，零崩溃零挂起 |
| 正则表达式的编译与运行（B285） | testBugHuntParse | 16→17 | 固定种子 3000 个随机模式（`REGEX_SEED` 可覆盖）：编译→ToString→Matcher→8×Find(Group/Start/End)→ReplaceAll→Split；扫 1500 个种子≈450 万个模式；**对零宽断言加量词的族按 B285 跳过** |
| 日期格式模式的小语言（巡查，无缺陷） | testBugHuntParse | 15→16 | 边界表 40 个模式（1/2/254/255/256/257/300/1000 个 y，含未闭合引号与后缀）+ 固定种子随机 3000 个模式（可用 DATE_PATTERN_SEED 覆盖）；扫 2000 个种子共 600 万个模式，零崩溃；两个方向都走到（accepted>0 且 refused>0） |
| 元数据的类型链（B284） | testBugHuntReflect | 42→43 | `AnArrayTypeWhoseElementTypeIsItself`：把每个 Array 的 mIndex 改成就地自指，期望被拒；改前 SIGSEGV（栈溢出）、改后 1/1；另加 `METAFUZZ_SEED` 覆盖，900 个种子全过 |
| 缓冲区收到「没有数组」（B283） | testNullArray | 3→4 | IByteBuffer/ICharBuffer 各问 get/put 的整段与窗口（8 条）+ 正面对照「八个字节仍能写入并读回」；改前 8 条全红（全答 NOERROR 0），改后 4/4 |
| 流收到「没有数组」（B282） | testNullArray（新建） | 0→3 | 12 个具体类 + 四个基类的读/写入口各问一次 null 数组，并断言被拒之后原来的字节/字符还在；改前 20 条断言全红（全答 NOERROR 0），改后 3/3 |
| 通道与桥接流的窗口（B280） | testChannels / testSocketChannel | 4→5 / 补 6 条 | 四个入口各问「`offset+length` 溢出的窗口」与「null 数组」：改前六条全红（答 0，且越界那一次真的写进了调用方数组的另一格），改后全绿；`testPiped` 16/16 |
| CHM 的可选出参（B279） | testConcurrentHashMap | 51→52 | 三参 `Replace(k, old, new)`（不问答案）：改前 `exit=139` 无汇总行，改后换掉了那一对且问得到新值 |
| Math 缩放（查净，无缺陷） | testMath | 30→31 | Scalb 双 132 行 + 单 99 行位级真值（NaN、±0、±∞、MAX/MIN_VALUE、次正规、scaleFactor 0/±1/±512/±2099/±1074/Integer.MIN/MAX） |
| Math 取整与位级（B265） | testMath | 24→29 | round(double/float) 30 行、floorDiv/Mod 整数与长整数各 8 对（含 MIN/−1）、abs/max/min/copySign/nextAfter/nextUp/nextDown/ulp/IEEEremainder/ceil/floor/rint/signum/getExponent 三十余条位级对照（改前 0.49999999999999994 那行红） |

## 差分测试方法

- 桌面 JDK 17 探针（/home/xilong/hd8t/tmp/jprobe/Obj9、Re9 等）取数值真值；
  COMO 的 Integer 盒子哈希=值本身，使 Objects::Hash 可做数值级差分（hash(null)=31、
  hash(null,null)=961、hash(-1,1000000)=1000930）。
- 无法直接差分的（TimerTask::Run 无失败通道等）逐一记档于语义一致性报告。

## 覆盖缺口（诚实记录）

- Timer 的节奏精度只做了宽松区间断言；fixed-rate 的多任务竞争未深测。
- NativeDecimalFormat/ICU 深处、Scanner、BigInteger（native 依赖）未做差分。
- Collections 包装类族有 103 例既有覆盖 + 35 处 UOE 白盒核验，未逐一差分。
