# Android libcore 测试迁移清单

本文件记录把 Android libcore 的两个测试树迁移到 COMO libcore 的进度。

- Android 测试源：
  - `/home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache`
  - `/home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166`
- 迁移到的位置：COMO `test/libcore/` 下与构件同名的目录，以及
  `test/bug_hunting/` 下的针对性二进制。
- 每个迁移用例都在其源文件里注明对应的 Android 测试类与测试方法。

**本文件是进度记录，不是完成声明。**「已迁移」不等于「已通过」。只有标
「已迁移并通过」的才是既迁移过、也实际跑过且通过的。

**行尾约定**：本仓库源码一律用 UNIX 的 LF 换行（2026-11-02 已把仅有的 36 个 CRLF
文件统一过来，见提交「仓库：源码行尾统一为 UNIX 的 LF」）；此后写入的文件也一律 LF。

---

## 1. 盘点结果

| 测试树 | 包 | 文件 | 测试方法 |
|---|---:|---:|---:|
| harmony-tests | 36 | 647 | 7331 |
| jsr166-tests | 1 | 93 | 3408 |
| **合计** | **37** | **740** | **10739** |

按包分（harmony-tests 前 12）：

| 包 | 文件 | 方法 |
|---|---:|---:|
| java.util | 78 | 1461 |
| java.lang | 85 | 929 |
| java.io | 70 | 824 |
| java.math | 25 | 747 |
| java.nio.channels | 36 | 514 |
| java.net | 38 | 445 |
| java.text | 31 | 417 |
| java.nio | 64 | 381 |
| java.nio.charset | 34 | 239 |
| javax.net.ssl | 35 | 228 |
| java.lang.reflect | 20 | 167 |
| java.util.zip | 17 | 165 |

COMO libcore 侧：222 个接口、121 个构件，现有 libcore 测试 115 个目录。

## 2. 映射关系

把 Android 测试类名去掉 `Test`/`Tests` 后缀后与 COMO 构件名比对：

| | 测试类 | 测试方法 |
|---|---:|---:|
| 按名字直接命中 COMO 构件 | 94 | 2321 |
| 未命中（需人工判定） | 646 | 8418 |

未命中的 646 个里，大部分是 COMO 没有对应实现的（如 `javax.net.ssl`、
`org.xml.sax`、Android 专有 API），也有一部分是实现存在而测试类名不同、
需要按行为而非按名字去对应的 —— 这一类尚未逐个排查。

## 3. 逐构件状态

> 这一张表是手写的，会过期（下面那段口径说明自己就在刷数）。**按测试类与方法数的对齐
> 以 `docs/libcore/migration_status.md` 为准** —— 那一页由 `tools/libcore_migration_status.py`
> 从两棵 Android 测试树与本仓库的 `TEST(…)` 现数出来，每次全套之后重跑一遍即可；
> 它只报「有多少、对得上几个」，为什么没迁仍看本文件、`jsr166_tests_migration.md`
> 与 `libcore_gap.md`。

| COMO 构件 | Android 测试类 | Android 方法数 | COMO 现有测试数 | 状态 | 说明 |
|---|---|---:|---:|---|---|

> 「COMO 现有测试数」是快照，会过期。刷新口径：**同名测试目录（
> `test/libcore/**/<构件名去掉首字母 C 的小写>`）下全部 .cpp** 里 `^TEST(` 的行数
> —— 只数 libcore 那一份，不要带上 `test/bug_hunting/` 下同名的目录，否则会把探针
> 的用例算进来（CCollections 会多出 30、CArray 与 CUUID 各多出一截）。本轮按这个
> 口径刷了 10 行（CVector 16→19、CInteger 8→22、CLong 7→17、CFloat 11→18、
> CDouble 12→18、CByte 7→14、CHashtable 21→35、CHashMap 29→60、CShort 7→13、
> CBoolean 4→9），它们都是前几轮加完用例之后没回来改数。
> 口径没变，2026-10-26 又刷了 28 行（CClass 7→40、CLinkedList 27→64、CConcurrentLinkedQueue 12→36、CConcurrentHashMap 30→48、CStringBuilder 13→25、CVector 26→27、CInteger 25→27、CLong 20→22、CString 8→13、CStringBuffer 10→13、CHashMap 62→63、CLinkedHashMap 23→24、CProperties 44→45、CBitSet 27→29、CDate 15→16、CBigInteger 66→67、CLocale 19→21、CFormatter 16→18、CSimpleTimeZone 8→9、CAtomicInteger 14→20、CAtomicLong 13→19、CAtomicBoolean 7→11、CBufferedWriter 12→13、CCollections 10→11、CField 4→5、CMethod 4→5、CConstructor 4→5、CSimpleEntry 7→8），都是前几轮加完用例之后没回来改数。
>
> 另有六行按这个口径**查不到同名目录**，数字没有动：`CThread` 的 16 例散在
> `threadgroup` 与 `runtime` 两个目录里；`CDataInputStream` 与 `CDataOutputStream`
> 的 28 例都在 `io/datastream` 一个目录里；`CRandom` 的 13 例在 `util/random`
> （`util/concurrent/random` 的 4 例是另一个类）；`CStringReader` 与 `CCharArrayReader`
> 的用例在 `io/reader` 里（4 例与 2 例），按口径它们各自的同名目录是 0。
> **这几行照目录名硬套就会数错，别拿同一个脚本套它们。**
| CCollections | CollectionsTest | 53 | 11 | 部分迁移 | 本轮：2 例（unmodifiableSortedMap 全族拒绝改写、HARMONY-552 的 toString）；
                     1 例改前红：`CreateUnmodifiableSortedMap` 是个**返回空的桩**（Collections.h
                     原来写着 `{ return nullptr; }`），已实现 `UnmodifiableSortedMap`（见 §5.7）。
                     COMO 没有 binarySearch/sort/shuffle/rotate/max/min/frequency 等静态方法，
                     能迁的只是不可改包装与同步包装那一族，见 §3.5 |
| CTreeMap | TreeMapTest | 99 | 43 | 部分迁移 | 前几轮：空键缺陷已修；subMap(from>to) 应当拒绝却照答 NOERROR（已修，见 §5.4）。
                     本轮 1 例：`test_subMap_NullTolerableComparator` —— **窗口的端点是不是一个能问的键，该由比较器说了算**，
                     COMO 原来一律拒空端点，连「比较器认得空」的那种也不许（已修，见 §5.8）。本轮又 8 例（comparator/containsValue/两端是否含在内/降序窗口的区间/equals/空窗口的两端/entrySet 的 contains/走过了头），都通过；`test_remove_throwsWhenNotComparable` 不迁，原因写在测试文件末尾与 §8.1。剩 58 个方法未迁，见 §3.6。第三十五批又搭了一台 java.util.TreeMap 真值机（§6.16），8578 行逐值对照，42→43 例，**没有抓到缺陷** |
| CLinkedList | LinkedListTest | 94 | 64 | 部分迁移 | 前几轮 5 例（空表两族、元素下标 vs 位置下标边界、双端队列往返）；本轮 1 例补 addAll 自己加自己（实现先 ToArray 拍照，与 Java 同）；jsr166 的 46 例未迁 |
| CDecimalFormat | DecimalFormatTest | 75 | 13 | 部分迁移 | 本轮 1 例钉住四个数位计数的联动规则（负值夹 0、高低限互顶、上界即 Integer.MAX_VALUE）；格式化与解析仍委托 ICU，见 §6 |
| CCharacter | CharacterTest | 70 | 15 | 部分迁移 | 本轮：7 例（getNumericValue 含全角字母、digit/forDigit 全表往返、大小写、码点边界、isMirrored）；48 个方法另有 _I 系列与代理相关未迁 |
| CTreeSet | TreeSetTest | 62 | 20 | 部分迁移 | 本轮：equals/hashCode 契约 1 例；查出并修 headSet/tailSet/subSet 丢弃 map 回答 1 例。第三十四批又搭了一台 java.util.TreeSet 真值机（§6.15），5251 行逐值对照，19→20 例，并修掉两处（§5.29） |
| CVector | VectorTest | 61 | 27 | 部分迁移 | 本轮（第二十五批）：7 例，逐值对照 Android 那份 java.util.Vector；修掉 AddAll 漏记的改动、作废窗口被问文字时的崩、SubList 与 IndexOf 答错的两族（§5.18 到 §5.20），见 §6.6。前几轮：equals/hashCode 契约 2 例。本轮：3 例（`test_toString` 的
                     自引用、「[]」、含 null 元素），**全部通过** —— `AbstractCollection::ToString`
                     照 java/util/AbstractCollection.java 写了 `(this Collection)`，实测拿得到。
                     其余老 API（addElement/elementAt/setElementAt/removeElement(At)/first(Last)Element/
                     capacity/setSize/trimToSize/ensureCapacity/copyInto/clone）本轮逐条读源码对过
                     Java，都对；用例早已有。剩 `Clear`、`ContainsAll`/`RetainAll` 等未逐条核 |
| CMath | MathTest | 60 | 20 | 已迁移并通过 | 本轮：8 例边界；实现正确 |
| CFile | FileTest | 59 | 17 | 部分迁移 | 前几轮：既有用例的路径形状表从六补到十一（尾斜杠、双斜杠、空路径）。2026-10-24 又加了一条「同一串问法逐条对 java」的对照（55 行，见 §6.19）：建两次、目录、列举、删除、改名、时间、隐藏、权限位、剩余空间、canonical，全部与 java 相同（这一列此前写的 15 落后两条：本轮之前实际已有 16 例）
                     本轮：4 例（getAbsolutePath 的双斜杠归并、list 的三种回答、hashCode/equals/toString、
                     File((File)null, child) 就等于 File(child)），**全部通过** —— 这一层是逐行照
                     java/io/UnixFileSystem.java 搬的，逐条对过。另自己写的 1 例改前红：每次 `List()`
                     都 malloc 一块 `dirent64 + PATH_MAX` 的缓冲区，**没人用也没人归还**（每例 4400
                     字节），已删，见 §5.9。剩 54 个方法未迁，见 §3.7 |
| CConcurrentHashMap | ConcurrentHashMapTest | 54 | 48 | 尚未迁移 | 本轮（第六十二批）：另用 4268 行 java 真值（本机 JDK 的 java.util.concurrent.ConcurrentHashMap）逐条对过一遍，抓到并修掉一处（负载因子不是个数时不拒），见 `docs/libcore/jsr166_tests_migration.md` §6.29 |
| CStringBuilder | StringBuilderTest | 52 | 26 | 部分迁移 | 本轮：5 例。改前 5/5 红：追加/插入一个浮点数用的是 `"%f"`
                     （`sb.append(1F)` 写出 "1.000000"、NaN 写出 "nan"），而 java/lang/StringBuilder
                     交给 Float.toString/Double.toString —— 已改为 StringUtils::ToString，见 §5.10。
                     顺带：同一处低头还带出 CFloat/CDouble 实例 ToString 的两个红（同一个毛病），
                     以及 GetCharAt/GetChars 停在 NUL 上、因为 NOERROR 却不写出参的两个红，
                     见 §5.10。剩 47 个方法未迁，见 §3.8 |
| CInteger | IntegerTest | 51 | 27 | 部分迁移 | 静态那批在前几轮（16→22）；本轮补实例侧 3 例：整张转换表（11 个值 × 六
                     种转换 × 文本，Float/Double 按位比）、哈希就是它装的那个数、另一种盒子不等于它。见 §6.2 |
| CArrayList | ArrayListTest | 50 | 34 | 部分迁移 | 本轮：迁移 18 个方法（addAll 六族、自加、HashSet 源、克隆、toString 自引用、
                     trimToSize 与 fail-fast、三个迭代器 limit 契约、ensureCapacity、
                     lastIndexOf、按对象删除），16→33 例；另加 1 例不是迁来的，是按
                     §5.6 查出的 RemoveRange 越界读自己写的回归。剩 32 个方法未迁（12 个
                     不适用，见 §7.5） |
                    §5.6 查出的 RemoveRange 越界读自己写的回归。第三十三批又搭了一台
                    java.util.ArrayList 真值机（§6.14），4860 行逐条对照，33→34 例，
                    并修掉两处（§5.28）。剩 32 个方法未迁（12 个
| CSimpleDateFormat | SimpleDateFormatTest | 48 | 24 | 尚未迁移 |  |
| CURI | URITest | 45 | 21 | 部分迁移 | 本轮补 8 例（成分表、拒收清单、normalize、
                     resolve、relativize、比较矩阵、equals、hashCode），见 §6.3 |
| CLong | LongTest | 44 | 22 | 部分迁移 | 同 CInteger：本轮实例侧 3 例。哈希那一条是「高半折进低半」，所以 Long(-1)
                     答 0 而 Long(1<<32) 答 1。见 §6.2 |
| CProperties | PropertiesTest | 42 | 45 | 部分迁移 | 本轮 13 例（§6.8），并修掉三处（§5.24）| 本轮两批共 10 例（XML 5 + 命名/默认值/save/注释/null 5），见 §5.12 | 本轮 5 例（storeToXML/loadFromXML，此前 0 例），见 §5.12 | 既有 21 例已覆盖构造器、默认值链、propertyNames（含默认值）、
                     stringPropertyNames、load/store/save/list、转义与续行（本轮只核对了「用例名 → 实现」
                     这一层，未逐条复核断言，也未跑）。剩 loadFromXML/storeToXML（COMO 有实现，
                     harmony-tests 无用例）与 store 的 12 个转义场景未迁。
                     本轮另核对过两处：SaveConvert 的转义与 java/util/Properties.java 逐条一致；
                     LineReader::ReadLine 的续行处理与 Java 同（不是没实现） |
| CArrayDeque | ArrayDequeTest | 41 | 15 | 部分迁移 | 本轮（第六十六批）：2 例 + 77 行 java 真值（`n`/`nr`/`nc` 三种造法、两端进出的十四个入口、按值删、size/isEmpty/contains/clear/toArray/toString、addAll 四式、两个方向的走法与其上的取删、扩容绕圈、把自身当元素）。修掉一处：空 deque 把自己加进来不该答 ConcurrentModificationException，见 §5.36、§6.24 |
| CThread | ThreadTest | 39 | 16 | 部分迁移 | 16 例散在 threadgroup/runtime/client 等目录里，按类名计数会漏掉它 |  |
| CFloat | FloatTest | 38 | 19 | 已迁移并通过 | 前几轮：4 例（equals/compareTo 位语义，改前 4/4 红）。
                     本轮 1 例：实例的 ToString 原先走 `"%f"`（1.5f 写出 "1.500000"，Java 写 "1.5"），
                     与本 coclass 自己的静态方法答的不是同一个东西 —— 已改，见 §5.10。
                     既有的 TestToString 三条断言原先锁的就是那个 `%f`，随之改成 Java 的答案，
                     这一改动见 §5.10 末尾那条「改了既有测试」 |
| CDouble | DoubleTest | 38 | 19 | 已迁移并通过 | 前几轮：4 例（equals/compareTo 位语义，改前 4/4 红）。
                     本轮 1 例：Double 版同一回事（1.5 原写 "1.500000"），既有 TestToString 三条断言同改 |
| CBigDecimal | BigDecimalTest | 38 | 48 | 尚未迁移 |  |
| CConcurrentLinkedQueue | ConcurrentLinkedQueueTest | 38 | 36 | 尚未迁移 |  |
| CByte | ByteTest | 37 | 17 | 部分迁移 | 同 CInteger：本轮实例侧 3 例，转换表是拓宽那一头（-128 拓宽到 int 仍是
                     -128，不能丢符号）。见 §6.2 |
| CDecimalFormatSymbols | DecimalFormatSymbolsTest | 37 | 7 | 尚未迁移 |  |
| CHashtable | HashtableTest | 37 | 36 | 部分迁移 | 本轮（第六十一批）：1 例 2880 行 java 真值（第十七台 `and16` 底座），走一遍的次序、两个枚举、以及键与值都不许「没有」；实现全部正确，见 `docs/libcore/jsr166_tests_migration.md` §6.28 |
                     values 视图删除透传、keySet 删除与二次删除、keySet 迭代器 ISE/NSEE）；
                     实现全部正确，见 §6；另加 1 例 3718 行 java 真值（走一遍的次序与最老的那一对，见 §6 末）。剩 29 个方法未迁（5 个不适用，见 §7.8） |
| CPrintWriter | PrintWriterTest | 35 | 19 | 部分迁移 | 本轮 7 例，见 §5.26、§6.10 |
                     （print/println 逐值、autoFlush、建在流上、关闭之后、append、
                     被拒的那一族） |
| CLinkedHashMap | LinkedHashMapTest | 33 | 24 | 部分迁移 | 本轮：4 例（null 键与 Integer(0) 同桶、entrySet 按值删除含 null 键、100 项访问序
                     重排、访问序表的克隆各自保留顺序）；实现全部正确，见 §6。剩 29 个方法未迁
                     （11 个不适用，见 §7.8） |
| CBigInteger | BigIntegerTest | 32 | 67 | 部分迁移 | 前几轮：构造器边界 13 例 + 转换 5 例 |
| CBitSet | BitSetTest | 32 | 29 | 部分迁移 | 前几轮 3 例；本轮 10 例（见 §6），与 JDK 逐字一致，无缺陷 |
| CDate | DateTest | 32 | 16 | 部分迁移 | 本轮 6 例（137 行真值），见 §6.11；两处差别不
                     在日期这一层（时区的数据），见 §8.6、§8.7 |
| CClass | ClassTest | 31 | 43 | 尚未迁移 |  |
| CField | FieldTest | 31 | 5 | 尚未迁移 |  |
| CHashMap | HashMapTest | 31 | 63 | 部分迁移 | 本轮：9 例（自引用 toString、hashCode 等于各对之和、删除交回旧值与「没有这个键」、
                     null 键与 Integer(0)、values 视图、两个表的 entrySet 相等、从视图删除值为 null 的
                     一对、putAll 30000 对的扩容、由另一张表建表含 null 键与 null 值）；实现全部正确，
                     见 §6。另做了一次变异验证（把 Remove 交回的旧值改成空，3 例立刻变红）。
                     剩 23 个方法未迁（10 个不适用，见 §7.9） |
| CPrintStream | PrintStreamTest | 30 | 21 | 尚未迁移 | 本轮 5 例（print/println 逐值、autoFlush、关闭之后、append），见 §6.9；修掉一处，见 §5.25 |  |
| CShort | ShortTest | 28 | 16 | 部分迁移 | 同 CInteger：本轮实例侧 3 例。见 §6.2 |
| CLocale | LocaleTest | 27 | 21 | 尚未迁移 |  |
| CMessageFormat | MessageFormatTest | 24 | 31 | 部分迁移 | 本轮（第二十三批）：9 例，逐值对照 Android 那份 java.text.MessageFormat；修掉 GetHashCode（§5.16），见 §6.4 |
| CSimpleTimeZone | SimpleTimeZoneTest | 24 | 9 | 部分迁移 | 本轮 2 例（766 行真值：十七个区各自的说法、十二个时刻、转换那一瞬与它前一毫秒、被拒的规则）；修掉一处，见 §5.27，逐值对照见 §6.12 |
| CGregorianCalendar | GregorianCalendarTest | 24 | 20 | 部分迁移 | 本轮 1 例（4076 行真值：七种构造器、十七个字段逐个问、add/roll 全字段 × 七种量、闰年与改革那天的两侧、各字段的宽窄边界、克隆与相互比较、被拒的写法）；没抓到缺陷，见 §6.13 |
| CFormatter | FormatterTest | 24 | 18 | 尚未迁移 |  |
| CInetAddress | InetAddressTest | 21 | 9 | 尚未迁移 |  |
| COutputStreamWriter | OutputStreamWriterTest | 21 | 14 | 尚未迁移 |  |
| CString | StringTest | 20 | 13 | 尚未迁移 |  |
| CArray | ArrayTest | 20 | 6 | 尚未迁移 |  |
| CMethod | MethodTest | 20 | 6 | 尚未迁移 |  |
| CAtomicLong | AtomicLongTest | 20 | 19 | 尚未迁移 | 本轮（第六十四批）：另用 1311 行 java 真值（本机 JDK 的 java.util.concurrent.atomic.AtomicLong）逐条对过一遍，逐条相同、没抓到缺陷，见 `docs/libcore/jsr166_tests_migration.md` §6.31 |
| CAtomicInteger | AtomicIntegerTest | 20 | 20 | 尚未迁移 | 本轮（第六十三批）：另用 1311 行 java 真值（本机 JDK 的 java.util.concurrent.atomic.AtomicInteger）逐条对过一遍，逐条相同、没抓到缺陷，见 `docs/libcore/jsr166_tests_migration.md` §6.30 |
| CSystem | SystemTest | 19 | 4 | 尚未迁移 |  |
| CDataInputStream | DataInputStreamTest | 19 | 28 | 部分迁移 | 28 例在 datastream 目录里，与 DataOutputStream 共用 —— 按类名计数会漏掉它 |  |
| CThreadGroup | ThreadGroupTest | 18 | 5 | 尚未迁移 |  |
| CStringBuffer | StringBufferTest | 18 | 14 | 尚未迁移 |  |
| CDateFormatSymbols | DateFormatSymbolsTest | 18 | 6 | 尚未迁移 |  |
| CUUID | UUIDTest | 18 | 19 | 部分迁移 | 本轮（第二十四批）：7 例，逐值对照 Android 那份 java.util.UUID；修掉 FromString（§5.17），见 §6.5 |
| CHashSet | HashSetTest | 18 | 19 | 部分迁移 | 第三十六批搭了同台真值机（§6.17）下对 java.util.HashSet 的逐值对照，2686 行，18→19 例，**没抓到缺陷** |
| CModifier | ModifierTest | 17 | 5 | 尚未迁移 |  |
| CChoiceFormat | ChoiceFormatTest | 16 | 19 | 部分迁移 | 本轮（第二十六批）：8 例，逐值对照 Android 那份 java.text.ChoiceFormat；顺带把它的三个静态方法（nextDouble/previousDouble）补到 `ChoiceFormatStatic::Class` 上；修掉不是数字的那个数取错段、比没有还小的那个无穷既读不进也写不出、以及哈希用的不是 java 那套（§5.21、§5.22、§5.23），见 §6.7。 |
| CConstructor | ConstructorTest | 15 | 6 | 尚未迁移 |  |
| CDataOutputStream | DataOutputStreamTest | 15 | 28 | 部分迁移 | 同上，与 DataInputStream 共用 datastream 目录 |  |
| CFileOutputStream | FileOutputStreamTest | 15 | 14 | 尚未迁移 |  |
| CLinkedHashSet | LinkedHashSetTest | 15 | 16 | 部分迁移 | 本轮：1 例 3170 行 java 真值（走一遍与交出数组的次序）；实现全部正确，见 `docs/libcore/jsr166_tests_migration.md` §6.27 |
| CBufferedReader | BufferedReaderTest | 14 | 8 | 部分迁移 | 本轮 8 例（见 §6），与 JDK 逐字一致，无缺陷 |  |
| CStringTokenizer | StringTokenizerTest | 14 | 12 | 已迁移并通过 | 本轮 12 例，期望值都在本机 JDK 上读过（见 §5.15）。1 例改前红：`NextToken` 收到一个空的分隔符集不拒绝，还把剩下的整个串当一个部分交出去（已修，见 §5.15） |
| CFileInputStream | FileInputStreamTest | 13 | 10 | 尚未迁移 |  |
| CBufferedInputStream | BufferedInputStreamTest | 13 | 17 | 尚未迁移 |  |
| CRandom | RandomTest | 13 | 13 | 已迁移并通过 | 本轮 13 例，每一条期望都是本机 JDK 逐值读出来的（见 §6）；顺带修掉 `NextDouble` 两半的求值顺序与 `NextInteger` 的 Logger::E（见 §5.14） |
| CBoolean | BooleanTest | 12 | 11 | 部分迁移 | 本轮实例侧 2 例：哈希是 1231/1237 两个数而不是它装的值、另一种盒子
                     不等于它。布尔没有 Number 那一族转换，实例侧到此齐了。见 §6.2 |
| CStringWriter | StringWriterTest | 11 | 9 | 尚未迁移 |  |
| CFieldPosition | FieldPositionTest | 10 | 12 | 尚未迁移 |  |
| CBufferedOutputStream | BufferedOutputStreamTest | 10 | 14 | 尚未迁移 |  |
| CInputStreamReader | InputStreamReaderTest | 10 | 7 | 尚未迁移 |  |
| CPushbackInputStream | PushbackInputStreamTest | 10 | 22 | 尚未迁移 |  |
| CSimpleEntry | SimpleEntryTest | 10 | 8 | 尚未迁移 |  |
| CObservable | ObservableTest | 10 | 2 | 尚未迁移 |  |
| CSimpleImmutableEntry | SimpleImmutableEntryTest | 10 | 10 | 尚未迁移 |  |
| CAtomicBoolean | AtomicBooleanTest | 10 | 11 | 尚未迁移 |  |
| CStringReader | StringReaderTest | 9 | 0 | 尚未迁移 |  |
| CBufferedWriter | BufferedWriterTest | 9 | 13 | 尚未迁移 |  |
| CThreadLocal | ThreadLocalTest | 8 | 5 | 尚未迁移 |  |
| CParsePosition | ParsePositionTest | 8 | 9 | 尚未迁移 |  |
| CCharArrayReader | CharArrayReaderTest | 8 | 0 | 尚未迁移 |  |
| CByteArrayInputStream | ByteArrayInputStreamTest | 7 | 13 | 尚未迁移 |  |
| CStack | StackTest | 7 | 12 | 已覆盖 | 本轮 +1：真值机 and10，14 段一问一答，没抓到缺
                     陷，见 §6.11 | 本轮核实：既有 11 例把 Android StackTest 的 7 个方法全盖住了
                     （empty/peek/pop/push/search/size/构造器）。实现与 java/util/Stack.java 逐条一致：
                     `search` 答 `size - lastIndexOf`（从顶数起，1 起头）、空栈 peek/pop 答
                     EmptyStackException。此前这行写「尚未迁移」，是过期的 |
| CDirectByteBuffer | DirectByteBufferTest | 6 | 16 | 尚未迁移 |  |
| CRuntime | RuntimeTest | 5 | 6 | 尚未迁移 |  |
| CInetSocketAddress | InetSocketAddressTest | 5 | 8 | 尚未迁移 |  |
| CAttributedCharacterIteratorAttribute | AttributedCharacterIteratorAttributeTest | 4 | 4 | 尚未迁移 |  |
| CAttributedString | AttributedStringTest | 3 | 12 | 尚未迁移 |  |
| CFileDescriptor | FileDescriptorTest | 2 | 10 | 尚未迁移 |  |
| CMathContext | MathContextTest | 1 | 16 | 尚未迁移 |  |

### 3.1 `ArrayListTest` 逐方法映射（本轮）

`ArrayListTest.java` 共 50 个测试方法（第 354 行那个 Android 自己注释掉了，
不计）。判定依据逐个查过 COMO 侧的实现：`libcore/src/como/util/ArrayList.cpp`、
`libcore/inc/como/util/ArrayList.h`、`libcore/cdl/como/util/IArrayList.cdl`。

| 行 | 方法 | 状态 | 说明 |
|---:|---|---|---|
| 46 | test_Constructor | 部分 | `subList(50,150)` 已由既有用例覆盖；`Support_ListTest` 这个 harness 不存在，通用契约只能手写展开 |
| 59 | test_ConstructorI | 已迁移并通过 | 已被既有用例覆盖（含 `-1` → `E_ILLEGAL_ARGUMENT_EXCEPTION`） |
| 77 | test_ConstructorLjava_util_Collection | 部分 | 逐元素引用相同那半已覆盖；`Arrays.asList` 无对应 |
| 95 | testConstructorWithConcurrentCollection | 不适用 | 缺「测试端匿名派生并覆写 size()」；且 COMO 的 `Constructor(ICollection*)` 只读 `ToArray()`，该竞态分支不可构造 |
| 104 | test_addILjava_lang_Object | 已迁移并通过 | 头/中/尾插入与 `-1`/`size+1` |
| 165 | test_addILjava_lang_Object_2 | 已迁移并通过 | 本轮新增 |
| 185 | test_addLjava_lang_Object | 已迁移并通过 | 既有用例 |
| 197 | test_addAllILjava_util_Collection | 已迁移并通过 | 本轮新增（自加翻倍、含 null 的集合插到中间与末尾） |
| 235 | test_addAllILjava_util_Collection_2 | 已迁移并通过 | 本轮新增（HARMONY-5705 清/refill、Harmony-5799 插入位置；`(-1,null)` 那半按 COMO 语义改断言，见下） |
| 303 | test_addAllILjava_util_Collection_3 | 已迁移并通过 | 本轮新增（六种入参；其中两种 COMO 答 NPE 而 Java 答 IOOBE，见下） |
| 368 | test_addAllLjava_util_Collection | 已迁移并通过 | 本轮新增（含 Harmony-3481 容量回归） |
| 425 | test_ArrayList_addAll_scenario1 | 已迁移并通过 | 本轮新增 |
| 438 | test_ArrayList_addAll_scenario2 | 已迁移并通过 | 本轮新增 |
| 450 | testaddAllHarmony5839 | 已迁移并通过 | 本轮新增（头部连插 8 次后在第 6 位 addAll，不得出现 null） |
| 472 | test_clear | 已迁移并通过 | 既有用例 |
| 492 | test_clone | 已迁移并通过 | 本轮新增（走 `ICloneable`，含 null 元素时逐元素同一） |
| 514 | test_containsLjava_lang_Object | 已迁移并通过 | 既有用例 |
| 533 | test_ensureCapacityI | 已迁移并通过 | 本轮新增（扩容不得搬动元素） |
| 566 | test_getI | 已迁移并通过 | 既有用例 |
| 581 | test_indexOfLjava_lang_Object | 已迁移并通过 | 既有用例 |
| 596 | test_isEmpty | 已迁移并通过 | 既有用例 |
| 607 | test_lastIndexOfLjava_lang_Object | 已迁移并通过 | 本轮新增（含 null 的最后一个） |
| 623 | test_removeRange | 不适用 | `RemoveRange` 是 protected，不在 `IArrayList`/`IList` 契约里；但它的实现缺陷经 `SubList(...)->Clear()` 走到了，见 §5.6 |
| 680 | test_removeI | 部分 | 按下标删除与越界已覆盖；`clone()` 那半随 492 覆盖 |
| 733 | test_setILjava_lang_Object | 已迁移并通过 | 既有用例 |
| 784 | test_size | 已迁移并通过 | 既有用例 |
| 795 | test_toString | 已迁移并通过 | 本轮新增（自引用渲染成 `(this Collection)`，不得无限递归；跑完 `Clear()` 解开自引用环） |
| 805 | test_toArray | 已迁移并通过 | 既有用例 |
| 827 | test_toArray$Ljava_lang_Object | 部分 | 只有「类型不兼容 → `E_INTERFACE_NOT_FOUND_EXCEPTION`」那半可迁，已覆盖；「复用入参数组」「在 `[size]` 补 null」在 COMO 无对应（恒新建数组） |
| 860 | test_trimToSize | 已迁移并通过 | 本轮新增（含 trim 之后已取出的迭代器必须 fail-fast） |
| 883 | test_trimToSize_02 | 已迁移并通过 | 本轮新增 |
| 891 | test_addAll | 部分 | remove/addAll 交替的增长率回归，语义已由 197/368 覆盖 |
| 929 | test_removeLjava_lang_Object | 已迁移并通过 | 本轮新增（首尾各删一个后剩下五个的次序） |
| 940 | testAddAllWithConcurrentCollection | 不适用 | 同 95 |
| 946 | testAddAllAtPositionWithConcurrentCollection | 不适用 | 同 95 |
| 954 | test_override_size | 不适用 | 缺测试端子类化 + `size()` 虚分派 |
| 976 | test_removeRangeII | 不适用 | 同 623 |
| 1013 | test_subclassing | 不适用 | 同 954 |
| 1025 | testIteratorAddAfterCompleteIteration | 已迁移并通过 | 本轮新增（Android 为 b/25867131 加的 limit 契约） |
| 1038 | testHasNextAfterRemoval | 已迁移并通过 | 本轮新增 |
| 1057 | testRemoveAllDuringIteration | 已迁移并通过 | 本轮新增（b/27430229） |
| 1066 | test_forEach | 不适用 | COMO 无 `forEach`，也无 `Consumer` |
| 1078 | test_forEach_NPE | 不适用 | 同上 |
| 1086 | test_forEach_CME | 部分 | 弱近似（迭代中改表 → `Next` 答 CME）既有用例已有 |
| 1098 | test_forEach_CME_onLastElement | 不适用 | 无 forEach |
| 1111 | test_forEachRemaining_iterator | 不适用 | `IIterator` 只有 `HasNext/Next/Remove` |
| 1116 | test_spliterator | 不适用 | 无 Spliterator（gap 文档 G-11） |
| 1135 | test_spliterator_CME | 不适用 | 同上 |
| 1155 | test_removeIf | 不适用 | 无 `Predicate`/`RemoveIf` |
| 1163 | test_sublist_spliterator | 不适用 | 同上 |

**已迁移 33 / 未迁 17**（其中 12 个不适用、5 个部分覆盖）。

**一处记下来的语义差异（不是缺陷，也不是我改写的预期）**：`AddAll(index, c)`
把判空放在判下标之前（ArrayList.cpp:456 判空、:459 判下标），而 Java 先
`rangeCheckForAdd`。于是 `addAll(-1, null)` 与 `addAll(size+1, null)`：Java 答
`IndexOutOfBoundsException`，COMO 答 `E_NULL_POINTER_EXCEPTION`。两次都被拒绝、
列表都不动，只是用的词不同。用例里照 COMO 现在的话写，并在注释里把差别写明 ——
没有为了「跟 Java 一致」去改实现，也没有为了迁过去而改断言。

**第三十三批补的一层（不是按方法迁的）**：另搭了一台 `java.util.ArrayList`
真值机，4860 行逐条比对（§6.14），33 → 34 例。它问的不是某个方法的边界，
而是「一串操作之后这一整只表说了什么」—— 上面这 50 个方法里任何一处的
不同都会在某几行上露出来。抓到并修掉两处，见 §5.28。

### 3.2 `HashtableTest` 逐方法映射（本轮）

37 个 `public void test*` 行，其中 2 处在 Android 自己的 `BEGIN/END
Android-removed` 注释块里（行 257、556），实际生效 35 个。判定依据：
`libcore/src/como/util/Hashtable.cpp`、`libcore/inc/como/util/Hashtable.h`、
`libcore/cdl/como/util/IHashtable.cdl`。既有 15 例 + 负载测试 14 例已覆盖的不重复计。

| 行 | 方法 | 状态 |
|---:|---|---|
| 53 | test_Constructor | 部分（size 段已覆盖；`Support_MapTest2` harness 无对应） |
| 65 | test_ConstructorI | 已覆盖（TestEveryConstructor） |
| 80 | test_ConstructorIF | 已覆盖（负容量/零加载因子 → `E_ILLEGAL_ARGUMENT_EXCEPTION`） |
| 108 | test_ConstructorLjava_util_Map | 部分（null Map → NPE 已覆盖；由 TreeMap 建表后值引用不变未单列） |
| 129 | test_HashTable_Constructor | **本轮迁移** |
| 138 | test_clear | 已覆盖 |
| 152 | test_clone | 已覆盖 |
| 175/192/210 | test_contains / containsKey / containsValue | 已覆盖（含 null → NPE） |
| 231 | test_elements | 已覆盖 |
| ~~257~~ | test_elements_subtest0 | 不适用（Android 源码已注释） |
| 293 | test_entrySet | 已覆盖 |
| 324 | test_equalsLjava_lang_Object | 已覆盖 |
| 334 | test_getLjava_lang_Object | 已覆盖 |
| 367 | test_hashCode | **本轮迁移**（COMO 的 `GetHashCode` 出参是 `Long&`，Java 是 int，求和恒等式仍然成立） |
| 382 | test_isEmpty | 部分（空/非空已覆盖；10000 次 `synchronized(ht)` 并发段不迁，见 §7.8） |
| 419 | test_keys | 已覆盖 |
| 444 | test_keys_subtest0 | 未迁（枚举不校验 modCount 的 RI 语义，与既有 `TestTheWalkIsBrokenByAChangeOfTheTable` 相反，需先定语义） |
| 464 | test_keySet | 已覆盖 |
| 517 | test_keySet_subtest0 | 部分（二次删除答 false 已迁；10000 次并发段不迁） |
| ~~556~~ | test_keySet_subtest1 | 不适用（Android 源码已注释） |
| 600 | test_putLjava_lang_ObjectLjava_lang_Object | 已覆盖 |
| 632 | test_putAllLjava_util_Map | 已覆盖 |
| 654 | test_removeLjava_lang_Object | 已覆盖 |
| 670/677/684 | test_HashTable_remove_scenario1/2/3 | **本轮迁移** |
| 695 | test_size | 部分（size 已覆盖；并发段不迁） |
| 730 | test_toString | **本轮迁移**（自引用那半；`{}` 那半已覆盖） |
| 747 | test_values | **本轮迁移**（`values.remove(o)` 透传删表；`Support_Unmodifiable*` 段删） |
| 776 | test_entrySet_remove | 已覆盖 |
| 810 | test_rehash | 不适用（`Rehash()` 是 `protected void` 且**非 virtual**，无从覆写观测；也没有公开的 capacity/threshold 访问器。降级成「扩容后全部可取回」，已被 `TestTheTableIsFilledBeyondItsRoom` 覆盖） |
| 825 | test_keys_elements_keySet_Exceptions | **本轮迁移**（keySet 迭代器的 ISE/NSEE；枚举那半已覆盖） |
| 898/909/917 | test_forEach / _NPE / _CME | 不适用（`IMap.cdl` 里没有 ForEach，也没有 `BiConsumer`） |

**本轮新迁 6 例，覆盖 7 个方法。**

### 3.3 `LinkedHashMapTest` 逐方法映射（本轮）

33 个方法全部生效。判定依据：`libcore/src/como/util/LinkedHashMap.cpp`、
同名 .h、`libcore/cdl/como/util/ILinkedHashMap.cdl`、`HashMap.cpp`。

| 行 | 方法 | 状态 |
|---:|---|---|
| 73 | test_Constructor | 部分（`Support_MapTest2` 段删；空表 size 已覆盖） |
| 84 | test_ConstructorI | 已覆盖 |
| 105 | test_ConstructorIF | 已覆盖 |
| 126 | test_ConstructorLjava_util_Map | 已覆盖 |
| 140 | test_getLjava_lang_Object | **本轮迁移**（null 键与 `Integer(0)` 同桶那半） |
| 159 | test_putLjava_lang_ObjectLjava_lang_Object | **本轮迁移**（同上组合） |
| 177 | test_putPresent | 已覆盖（TestAccessOrderMovesEntriesToTheEnd / TestThePairsAreAskedForAndWalkedInThatOrder） |
| 193 | test_putAllLjava_util_Map | 已覆盖 |
| 205 | test_putAll_Ljava_util_Map_Null | 未迁（`entrySet()` 答 null 的桩 `IMap` 要手写；`PutMapEntries` 不检查 `GetEntrySet` 出参，很可能一发命中空指针解引用 —— 列为本批最该试的一发，见 §8） |
| 225 | test_entrySet | 已覆盖 |
| 238 | test_entrySetRemove | **本轮迁移**（含 null 键 + matchValue 那半） |
| 255 | test_keySet | 已覆盖 |
| 308 | test_values | 部分（`Support_Unmodifiable*` 段删） |
| 334 | test_removeLjava_lang_Object | **本轮迁移**（null 键与 `Integer(0)` 区分那半） |
| 356 | test_clear | 已覆盖 |
| 369 | test_clone | 已覆盖 |
| 405 | test_clone_ordered | **本轮迁移** |
| 428/458/695 | test_clone_Mock / removeEldestFromSameBucketAsNewEntry / remove_eldest | 不适用（`RemoveEldestEntry` 只是 `protected virtual`，经 CDL 生成的 `CLinkedHashMap` 无从覆写；淘汰路径因此 0% 覆盖，见 §8） |
| 474 | test_containsKeyLjava_lang_Object | **本轮迁移**（null 键那半） |
| 491 | test_containsValueLjava_lang_Object | 已覆盖 |
| 503 | test_isEmpty | 已覆盖 |
| 512 | test_size | 已覆盖 |
| 521/583/639 | test_ordered_entrySet / keySet / values | **本轮迁移**（100 项规模 + 读出偶数项后的重排；keySet/values 两条同路径，未单列） |
| 714/738/761 | test_forEach / _NPE / _CME | 不适用（无 ForEach，无 `java.util.function`） |
| 824/855/886 | test_spliterator_keySet / valueSet / entrySet | 不适用（util 侧没有 Spliterator 类型） |

**本轮新迁 4 例，覆盖 8 个方法。**

### 3.4 `HashMapTest` 逐方法映射（本轮）

31 个方法全部生效。判定依据：`libcore/src/como/util/HashMap.cpp`、
`libcore/inc/como/util/HashMap.h`、`AbstractMap.cpp`、
`libcore/cdl/como/util/IHashMap.cdl`、`IMap.cdl`。

| 行 | 方法 | 状态 |
|---:|---|---|
| 106 | test_Constructor | 部分（`Support_MapTest2` 段删；空表已覆盖） |
| 117 | test_ConstructorI | 已覆盖 |
| 137 | test_ConstructorIF | 已覆盖 |
| 157 | test_ConstructorLjava_util_Map | **本轮迁移**（含 null 键与 null 值那半） |
| 175 | test_clear | 已覆盖 |
| 197 | test_clone | 已覆盖 |
| 243 | test_containsKeyLjava_lang_Object | 已覆盖 |
| 260 | test_containsValueLjava_lang_Object | 部分（本轮 values 视图那条顺带验了） |
| 272 | test_entrySet | 已覆盖（视图即表、迭代器删除） |
| 292 | test_entrySetEquals | **本轮迁移** |
| 301 | test_removeFromViews | **本轮迁移** |
| 315 | test_getLjava_lang_Object | **本轮迁移**（null 键 vs `Integer(0)` 那半；HARMONY-206 的 `ReusableKey` 需要自定义可变键，不迁） |
| 346 | test_isEmpty | 已覆盖 |
| 355 | test_keySet | 已覆盖 |
| 408 | test_putLjava_lang_ObjectLjava_lang_Object | 已覆盖 |
| 479 | test_putAllLjava_util_Map | 已覆盖（`MockMap` 桩那半不迁，见 §7.9） |
| 496 | test_putAllLjava_util_Map_Null | 未迁（要一个「`GetEntrySet` 答错误」的桩 `IMap`；已确认 `PutMapEntries` 对「答空」有防，对「答错误」没有防，见 §8.3） |
| 513 | test_putAllLjava_util_Map_Resize | **本轮迁移**（10000 + 20000 对；键改成确定的 0..29999 而不是 `Random(666)`，免得撞键让 size 断言不稳） |
| 542 | test_removeLjava_lang_Object | **本轮迁移**（交回旧值、没有这个键、null 键 vs `Integer(0)`；32768 项的树化/反树化那段见下） |
| 586 | test_size | 已覆盖 |
| 595 | test_values | **本轮迁移**（`Support_Unmodifiable*` 段删） |
| 621 | test_toString | **本轮迁移**（`m.put(m, m)` 自引用） |
| 651 | test_Map_Entry_hashCode | **本轮迁移** |
| 682 | test_EntrySet | 未迁（`MockEntry` 是测试端内部类；等价的「用相等的一对去 contains/remove」本轮用 `CSimpleEntry` 已在 LinkedHashMap 那批验过） |
| 697/720/743 | test_forEach / _NPE / _CME | 不适用（无 `ForEach`、无 `BiConsumer`） |
| 821/854/886 | test_spliterator_keySet / valueSet / entrySet | 不适用（无 Spliterator 类型） |
| 960 | testSerializationSelf | 不适用（COMO 没有 Java 序列化） |

**本轮新迁 9 例，覆盖 10 个方法。**

两点说明：

- Android 那条 `test_removeLjava_lang_Object` 里 32768 项的树化/反树化（同桶成树再从
  树里删）迁不过来：要在测试端造一个「哈希相同但不相等」的键类，COMO 测试侧没有
  这种机制。COMO 的 `TreeifyBin`/`RemoveTreeNode` 是实现了的（`HashMap.cpp:449`、
  `TreeNode.cpp`），但这条路径**没有任何测试覆盖**，记在这里待定。
- `test_putAllLjava_util_Map_Resize` 原本用 `Random(666)` 产生 30000 个随机键；随机键
  会有重复，size 断言就不稳。改成确定的 `0..29999`，扩容一样发生，断言才钉得住 ——
  这是把用例改写得更稳，不是把断言改弱。

### 3.5 `CollectionsTest` 逐方法映射（本轮）

53 个方法。判定依据：`libcore/inc/como/util/Collections.h` 里 `Collections`
到底有哪些静态方法 —— 这一族是按 COMO 有什么来判的，不是按类名猜的。

**COMO 没有的（26 个，不适用）**：`binarySearch` ×3、`copy` ×2、`fill`、`max` ×2、
`min` ×2、`nCopies`、`shuffle` ×3、`sort` ×2、`replaceAll`、`rotate` ×2、
`indexOfSubList` ×2、`lastIndexOfSubList` ×2、`list(Enumeration)`、
`checkType`、`newSetFromMap`、`asLifoQueue`、两个 `testSerializationSelf_*`
（无序列化）。`Collections` 里只有 `Reverse`、`Swap` 两个改表的动作，以及
`CreateUnmodifiableSet/List/SortedMap`、`CreateSynchronizedCollection/Set/List`、
`CreateSingletonMap`、`EmptyXxx`、`ReverseOrder` 这些做包装的。

**已有 8 例覆盖的**：`test_reverse`（115）、`test_swap`（172）、
`test_unmodifiableSet`（219）、`test_unmodifiableList`（278）、
`test_synchronizedCollection/List/Set`（343）、`test_emptyList/Set/Map`（429）、
`test_singletonMap`（507）、`test_reverseOrder`（551）。

| 行 | 方法 | 状态 |
|---:|---|---|
| test_unmodifiableSortedMapLjava_util_SortedMap | **本轮迁移**（改前红，见 §5.7） |
| test_unmodifiable_toString_methods | **本轮迁移**（只迁集合那半；map 那半要 `unmodifiableMap`，COMO 没有） |
| test_unmodifiableCollectionLjava_util_Collection | 部分（没有 `CreateUnmodifiableCollection` 工厂；`set`/`list` 那两条已覆盖） |
| test_unmodifiableMap_LinkedHashMap / test_unmodifiableMap | 不适用（无 `unmodifiableMap` 工厂） |
| test_unmodifiableSortedSet / test_synchronizedSortedMap / test_synchronizedSortedSet | 不适用（无对应工厂） |
| test_singleton / test_singletonList | 不适用（只有 `CreateSingletonMap`） |
| test_emptyList | 已覆盖 |
| test_checkType_* | 不适用（无 checked 包装） |

**本轮新迁 2 例，覆盖 2 个方法。**

### 3.6 `TreeMapTest` 逐方法映射（本轮）

99 个方法。判定依据：`libcore/src/como/util/TreeMap.cpp`、
`libcore/inc/como/util/TreeMap.h`。覆盖是按「现有 33 例各自断言了什么」判的。

**不适用（4）**：`test_forEach`、`test_forEach_NPE`、`test_forEach_CME`（无
`ForEach`）、`test_SubMap_Serializable`（无 Java 序列化）。

**本轮新迁（1）**：`test_subMap_NullTolerableComparator`（见 §5.8）。

**已被现有 33 例覆盖的（按 Android 方法名）**：`test_Constructor`、
`test_ConstructorLjava_util_Comparator`、`test_ConstructorLjava_util_Map`、
`test_ConstructorLjava_util_SortedMap`、`test_clear`、`test_clone`、
`test_comparator`、`test_containsKeyLjava_lang_Object`、
`test_firstKey`、`test_lastKey`、`test_firstEntry`、`test_lastEntry`、
`test_pollFirstEntry`、`test_pollLastEntry`、`test_lowerEntry`、
`test_lowerKey`、`test_floorEntry`、`test_floorKey`、`test_ceilingEntry`、
`test_ceilingKey`、`test_higherEntry`、`test_higherKey`、
`test_navigableKeySet`、`test_keySet`、`test_values`、`test_entrySet`、
`test_entrySet_contains`、`test_equals`、`test_size`、
`test_putAllLjava_util_Map`、`test_subMapLjava_lang_ObjectLjava_lang_Object`、
`test_subMapLjava_lang_ObjectZLjava_lang_ObjectZ`、
`test_subMap_Iterator`、`test_headMapLjava_lang_Object`、
`test_headMapLjava_lang_ObjectZL`、`test_tailMapLjava_lang_Object`、
`test_tailMapLjava_lang_ObjectZL`、`test_descendingMap_subMap`、
`test_empty_subMap`、`test_invalidKeys`、`test_remove_throwsWhenNotComparable`、
`test_remove_from_iterator`。

**仍未覆盖（51）**：`test_containsValueLjava_lang_Object`、`test_getLjava_lang_Object`、
`test_removeLjava_lang_Object`、`test_lastKey_after_subMap`、
`test_subMap_Iterator2`、`test_subMap_values_size`、`test_values_1`、
`test_31036`-类的边界组合，以及一大批「同一方法换一组数据」的重复条目。它们大多
是已有用例的同形重复（数据不同、语义相同），本轮不重复迁，也不声称已覆盖。

### 3.7 `FileTest` 逐方法映射（本轮）

59 个方法。判定依据：`libcore/src/como/io/File.cpp`、
`libcore/src/como/io/UnixFileSystem.cpp`、`como.io.IFile.h` 的方法清单，
以及 `/home/xilong/Android80/libcore/ojluni/src/main/java/java/io/UnixFileSystem.java`
（`normalize`/`prefixLength`/`resolve`/`getDefaultParent`/`hashCode` **逐行照搬**，本轮逐条对过）。

**本轮新迁（4 个方法，全部通过）**：

| 方法 | 迁移到 |
|---|---|
| `test_getAbsolutePath` | `TheWholePathAskedBackOfWhatWasPutTogether` |
| `test_list` | `WhatAPlaceHoldsIsAnsweredAndWhatIsNotAPlaceIsNot` |
| `test_hashCode` + `test_toString` | `TwoFilesAskedWhetherTheyAreTheSameFile` |
| `test_ConstructorLjava_io_FileLjava_lang_String2` / `_3` | `AChildAskedForWithNoDirectoryAtAllIsAskedForAsItStands` |

外加一条**自己写的** `AskingAgainAndAgainDoesNotTakeMoreRoomEachTime`（改前红，见 §5.9）。

**又一轮新迁（4 例）**：`test_toURI`、`test_toURI2` 迁成
`TheUriOfAPlaceIsThePlaceWrittenOutAsOne` 与 `TheUriAskedOfAPathIsThePathItStandsAt`，
转义那一半单列 `WhatCannotStandInAUriIsWrittenAsTheBytesOfIt`（期望值由本机 JDK 的
`java.io.File.toURI()` 打出，不是猜的），加上自己写的
`AUrlAskedOfAPlaceIsRefusedAndNotHandedOverEmpty`。**改前 3/3 红**：`toURI()` 与
`toURL()` 的函数体是空的，答 NOERROR 而出参一个字都没写 —— 详见 §5.11。

**已被既有 6 例覆盖的**：`test_createNewFile`、`test_exists`、`test_delete`、
`test_getParent`/`test_getName`（十一形状的对照表）、`test_equalsLjava_lang_Object`
的一部分、`test_ConstructorLjava_lang_String`（各种路径形状）、
`test_ConstructorLjava_lang_StringLjava_lang_String`（在 getAbsolutePath 那条里）。

**做不了（4）**：`test_serialization_self`、`test_serialization_compatibility`、
`test_objectStreamClass_getFields`（ Java 对象序列化），
`test_ConstructorLjava_net_URI` 需要 `java.net.URI` 那一套
（COMO 有 `IURI` 与 `File(IURI*)`，但用例要 URI 的语法异常分类，本轮未核）。

**能迁但本轮没做（51）**，两类：
- 需要测试端实现东西的：`test_listLjava_io_FilenameFilter`、
  `test_listFilesLjava_io_FileFilter`、`test_listFilesLjava_io_FilenameFilter`
  （要自己实现 `IFilenameFilter`/`IFileFilter`；过滤器进 RPC/回调的路径本轮没核）、
  `test_createTempFile` ×2（静态方法，`IFile` 上没有）。
- 剩下的是「一个方法一条断言」的读类：`getPath`、`getParentFile`、`getAbsoluteFile`、
  `getCanonicalPath`、`getCanonicalFile`、`isAbsolute`、`isFile`、`isDirectory`、
  `isHidden`、`length`、`lastModified`、`renameTo`、`mkdir`、`mkdirs`、
  `deleteOnExit`、`canRead`、`canWrite`、`canExecute`、`setReadOnly`、
  `setLastModified`、`getFreeSpace`/`getTotalSpace`/`getUsableSpace`、
  `listRoots`、`compareTo`、`listFiles`（`toURI` 与 `toURL` 本轮已迁，见上），以及七条
  `test_ConstructorLjava_io_FileLjava_lang_StringN`（NPE 那几条要 null
  child —— COMO 的 `String` 不能是空引用，所以那一半做不了，见 §7）。

### 3.8 `StringBuilderTest` 逐方法映射（本轮）

52 个方法。判定依据：`libcore/src/como/core/AbstractStringBuilder.cpp`
（944 行，`java/lang/AbstractStringBuilder.java` 的一份 UTF-8 版改写：内部是字节数
`mByteCount` 与字符数 `mCount` 两个计数），以及
`/home/xilong/Android80/libcore/ojluni/src/main/java/java/lang/AbstractStringBuilder.java`。

**本轮新迁（5 个方法，改前 5/5 红）**：

| 方法 | 迁移到 |
|---|---|
| `test_appendF` | `WhatIsAppendedOfAFloatIsTheNumberWrittenOut` |
| `test_appendD` | `WhatIsAppendedOfADoubleIsTheNumberWrittenOut` |
| `test_insertIF` | `AFloatPushedInTheMiddleIsTheSameText` |
| `test_insertID` | `ADoublePushedInTheMiddleIsTheSameText` |
| `test_setLengthI` | `ALengthAskedForBeyondTheTextIsFilledOutWithNothing` |

**已被既有 8 例覆盖的**：`test_appendZ`、`test_appendC`、`test_appendI`、`test_appendL`、
`test_appendLjava_lang_String`、`test_appendLjava_lang_CharSequence`、
`test_insertILjava_lang_String`、`test_insertIC`、`test_deleteCharAtI`、`test_capacity`、
`test_indexOfLjava_lang_String`。

**我一度疑错的一条（记录）**：`test_insertIF` 断言 `"-1.00000"`，看着像 `%f` 的答案，
我差点当成 Android 自相矛盾 —— 其实那个夹具是 `"0000"`，`"-1.0"` 插在最前面就是
`"-1.00000"`（长度 8 也对得上）。**对一个看着像错的值，先把两边的字符串拼起来。**

**能迁但本轮没做（39 个，多半是一方法一断言）**：`test_reverse`（多字节字符也按整个
字符倒而不是按字节，读过代码是对的，没写用例）、`test_getCharsII$CI`、
`test_subSequenceII`、`test_trimToSize`、`test_deleteII`、`test_replaceIILjava_lang_String`、
`test_indexOfLjava_lang_String` 的另一半、`test_appendLjava_lang_Object`（null 参数 ——
COMO 的 `String` 没有可传递的空引用，那一半做不了，见 §7）、
`test_appendCodePointI`、`test_append$CII`、`test_appendLjava_lang_CharSequenceII`、
`test_insertI$CII`、`test_insertILjava_lang_CharSequenceII`、`test_insertILjava_lang_Object`，
以及几个 `StringBuilder(CharSequence)` / `readObject` 之类的构造器用例。


### 6.19 CFile 的一整串问法与 java 逐条相同（2026-10-24，55 行）

真值机 `/home/xilong/hd8t/tmp/jprobe/F67.java` → `f67.txt`，在一台临时目录里问同一串问题：
建一个新文件两次、写进五个字节、`mkdir` 在已存在的目录上/在缺父亲的深路径上、`mkdirs`
两次、往一个文件上 `mkdir`、列举（`list` / `listFiles`，以及**问一个文件、问一个不存在的
名字**）、删一个不空的目录/删文件两次/删空目录/删不存在的、改到空名上/改到已占用的名字上/
改到缺目录的地方、`setLastModified` 与 `lastModified`（含不存在的）、`.hidden` 与普通名字的
`isHidden`、四个权限位（`setReadOnly` 之后 `canWrite` 为假、`setWritable(true)` 回来、
`setExecutable(true)` 之后 `canExecute` 为真）、`getFreeSpace`/`getTotalSpace`/
`getUsableSpace` 的三个正数与两条大小关系、`getAbsoluteFile().isAbsolute()` 与
`getCanonicalPath()` 里没有 `..`。

**55 行逐条相同，没有抓到答错的。** 两处是**说法不同、意思一样**，一并记下来：

1. **java 的「没有」在这一边是「交回一支装着空的数组」**：问一个文件、或一个不存在的名字
   「你装着什么」，java 答 `null`，这一边答一个 `Array` 且 `IsNull()` 为真。既有用例
   `WhatAPlaceHoldsIsAnsweredAndWhatIsNotAPlaceIsNot` 早就把这条契约写下了（「有那个地方
   但里面是空的」与「没有那个地方」是两种回答），新用例按 `IsNull()` 折算成 `~` 再比。
2. **`Delete` 收 `[out] Boolean* = nullptr`，但实现拒绝空出参**（`VALIDATE_NOT_NULL`）。
   契约注释原写「答 `E_ILLEGAL_ARGUMENT_EXCEPTION`」，实测是 `VALIDATE_NOT_NULL` 给的
   `E_POINTER_NULL_EXCEPTION`，已把那句注释改成实测的那个（`IFile.cdl`）。教训与前面几批
   一样：**注释里的错误码要按宏实际给的写**，不要按语义猜。

变异 3 组全部转红（`/home/xilong/hd8t/tmp/mut68.py`）：`isHidden` 一律答假（第 37 行）、
改到已占用的名字上拒掉（第 29、30 行）、问文件「你装着什么」答一支空数组而不是「没有」
（第 18、19、20 行）。

## 4. 迁移执行情况汇总

| 轮次 | 目标 | 新增用例 | 执行结果 |
|---|---|---:|---|
| 前几轮 | CTreeMap / CBitSet / CBigInteger | 35 | TreeMap 的 headMap/tailMap 缺陷已修 |
| 上一轮 | CDouble / CFloat / CMath | 16 | Double 4/4、Float 4/4 改前红；全部通过 |
| 本轮 | CCharacter | 7 | 7/7 通过；实现正确，见下方「写错的预期」 |
| 本轮 | CLinkedList | 5 | 5/5 通过；实现正确 |
| 本轮 | CVector | 2 | 2/2 通过；实现正确（equals/hashCode 此前零覆盖） |
| 本轮 | CTreeSet | 2 | 1 例改前红（已修，见 §5.3）；equals/hashCode 1 例通过 |
| 本轮 | CTreeMap | 2 | 1 例改前红（已修，见 §5.4）；1 例通过 |
| 本轮 | CTreeMap | 1 | 视图托住父图的契约（见 §5.5；改前改后都通过） |
| 本轮 | CTreeMap | 4 | 4/4 通过；实现正确，含 1 例我先把次序断言反了（见 §6.1） |
| 本轮 | CLinkedList | 1 | 通过；addAll 自己加自己，实现正确（此前是唯一没覆盖到的 addAll 情形） |
| 本轮 | CDecimalFormat | 1 | 通过；四个数位计数的联动规则，实现正确（见 §6.1 我漏算的那步连带） |
| 本轮 | CFile | 0 | **本轮没加用例，只扩充既有用例的路径形状表（+5 种）**，故总数不动；实现正确（见 §6.1 第四次） |
| 本轮 | CArrayList | 17 | 16 例迁自 ArrayListTest 的 18 个方法 + 1 例自己写的回归；17/17 通过，其中 1 例改前红（RemoveRange 越界读，已修，见 §5.6）；**有 2 例是我先把预期写错了**（末尾是 null 时仍按 3 个元素断言、addAll 之后仍按 8 断言） |
| 本轮 | CHashtable | 6 | 6/6 通过；实现全部正确，见 §6。**其中 1 例我先写错了顺序**（先拿另一张表当键、再往那张表里放东西，哈希随之变了），改回 Android 的顺序后通过 —— 表当键时它的哈希取决于它装着什么 |
| 本轮 | CLinkedHashMap | 4 | 4/4 通过；实现全部正确，见 §6。**其中 1 例我先把意图写错了**（边读边走迭代器，Java 也一样会炸 —— `afterNodeAccess` 里同样 `++modCount`），按 Android 原本的次序（先走完、再读偶数项、再取新迭代器）重写后通过 |

| 本轮 | CHashMap | 9 | 9/9 通过；实现全部正确，见 §6。另做了一次变异验证：把 `HashMap::Remove`
                     交回的旧值改成空（`HashMap.cpp:501` 的 `*prevValue`），本轮 3 例立刻变红
                     —— 说明这几例确实钉在实现的回答上；随即 `git checkout` 还原并重新编译部署 |
| 本轮 | CCollections | 2 | 1 例改前红（`CreateUnmodifiableSortedMap` 是空桩，已实现，见 §5.7）；1 例通过。
                     两例都做了变异验证：把工厂改回 `return nullptr`，那例立刻在
                     `ASSERT_NE(nullptr, frozen.Get())` 上变红 |
| 本轮 | CTreeMap | 1 | 改前红（`SubMap` 一律拒空端点，连比较器认得空的那种也不许），已修，见 §5.8 |
| 本轮 | CFile | 5 | 4 例全部通过（这一层是逐行照 java/io/UnixFileSystem.java 搬的）；自己写的 1 例
                     改前红（每次 `List()` 漏 4400 字节），已删那段 malloc/free，见 §5.9 |
| 本轮 | CVector | 3 | 3 例全部通过 —— 迁自 `VectorTest.test_toString` 的自引用
                     （`AbstractCollection::ToString` 照 Java 写了 `(this Collection)`，实测拿得到，
                     此前 `ToString` 在 vector 测试里是零覆盖），另两条是 `[]` 与含 null 元素 |
| 本轮 | CStringBuilder | 5 | 改前 **5/5 红**（追加/插入一个浮点数走 `"%f"`：`sb.append(1F)` 写出
                     "1.000000"、NaN 写出 "nan"），已改走 `StringUtils::ToString`，见 §5.10。
                     同一处低头还带出 `GetCharAt`/`GetChars` 停在 NUL 上却答 NOERROR 不写出参
                     的两个红，一并修 |
| 本轮 | CFile | 4 | 3 例迁自 `FileTest` 的 `test_toURI`/`test_toURI2`（改前 **3/3 红**：
                     `toURI()` 是空函数体，答 NOERROR 而一样东西都没交），已按 java/io/File.java
                     实现（转义的期望值取自本机 JDK）；另 1 例自己写的：`toURL()` 必须拒绝
                     而不是空答办成。详见 §5.11 |
| 本轮 | CBitSet | 10 | 9 例迁自 `BitSetTest` 的 `test_toString`/`test_hashCode`/`test_getII`/
                     `test_flipII`/`test_and`/`test_or`/`test_xor`/`test_andNot`/`test_intersects...`/
                     `test_length`/`test_size`/`test_toByteArray`/`test_setIZ`/`test_setIIZ`（与 Java 的
                     `toLongArray` 一处一并写上），1 例自己写的区间校验。**改前改后都绿** ——
                     BitSet 与 JDK 逐字一致，本轮没有缺陷；期望值全部由本机 JDK 的
                     `java.util.BitSet` 打出，不是推出来的。详见 §6 |
| 本轮 | CBufferedReader | 8 | 迁自 `BufferedReaderTest`（`readLine` 的三种行尾与缓冲区边界、
                     `mark`/`reset`、`skip`、`ready`、一次读一个字符、读进数组）。**改前改后
                     都绿** —— 期望值全部由本机 JDK 的 `java.io.BufferedReader` 打出。
                     新建 `test/libcore/como/io/bufferedreader` 目录（此前一个用例都没有）。详见 §6 |
| 本轮 | CConcurrentLinkedQueue | 5 | **迁自 jsr166-tests**（首次）：`ConcurrentLinkedQueueTest` 的
                     `testConstructor1`/`testEmpty`/`testSize`/`testContainsAll`/`testRemoveAll`/
                     `testRetainAll`/`testNeverContainsNull`/`testIteratorRemove`。期望值由本机
                     JDK 打出。**改前 SEGV（进程直接死）**，改后 17/17。详见 §5.13 |
| 本轮 | CProperties | 5 | 迁自 `PropertiesTest` 的 `test_stringPropertyNames_scenario1/2`、
                     `test_propertyNames`、`test_getProperty...Ljava_lang_String2`、`test_save...`、
                     `test_load...NPE`（`test_list` 那两处的 null 一并带上）。期望值同样由本机
                     JDK 打出。**改前改后都绿，本轮没抓到缺陷** —— `Enumerate`/`EnumerateStringProperties`
                     与 `Save` 都照搬 java/util/Properties.java。真值要点：`stringPropertyNames()`
                     含 defaults、**排除值不是字符串的那个**，而 `propertyNames()` 含它；`getProperty`
                     对「有这个设置但它说空」答空串而不答回退值；`!` 开头与 `#` 开头同样是注释；
                     `save()` 在注释与设置之间写一行**当时的日期**，所以用例只断言前后两部分 |
| 本轮 | CProperties | 5 | 迁自 `PropertiesTest` 的 `test_storeToXML...`/`test_loadFromXML...`（此前
                     **一个用例都没有**）。**改前 5/5 红**：`XMLUtils::Save` 与 `XMLUtils::Load`
                     都是空函数体 —— `storeToXML()` 答「办成了」而一个字节都没写。Save 已照
                     java/util/XMLUtils.java 实现（逐字与本机 JDK 对过）；Load 改成拒绝，因为
                     树里没有 XML 解析器。详见 §5.12 |
| 本轮 | CFloat / CDouble | 2 | 各 1 例（迁自 `FloatTest`/`DoubleTest` 的 `test_toString`）：实例的
                     ToString 走 `"%f"`，与本 coclass 自己的静态方法答的不是同一个东西，已修。
                     既有的 `TestToString` 三条断言原先把 `%f` 锁住了，随之改成 Java 的答案 |
| 本轮 | CInteger / CLong / CByte / CShort / CBoolean | 14 | 五个盒子的**实例侧**：每类 3 例
                     （整张转换表、哈希的精确规则、另一种盒子不等于它），布尔无 Number 转换故 2 例。
                     **改前改后都绿，本轮没抓到缺陷** —— 与 JDK 逐值相同。全部期望由本机 JDK 打出
                     （`/home/xilong/hd8t/tmp/jprobe/St14.java`），Float/Double 以位图给出。七组变异
                     各自把对应用例转红（见 §6.2）。另修掉六处既有用例里的一句弱断言。详见 §6.2 |
| 本轮 | CURI | 8 | **相等与哈希此前完全没有**：`CURI` 没有 `Equals`/`GetHashCode`，
                     用的是 `Object` 那份（指针相等 + 地址的哈希），而 `java.net.URI` 是
                     按值比较与按值哈希的。本轮照 Android 的源码补上。另外逐个组件、
                     逐条路径与逐个引用地，把「成分 / normalize / resolve / relativize /
                     比较」五项压成与 Android 那份逐值相同的表（共 373 个期望）。真值不是
                     桌面 JDK 给的 —— Android 与它对不上 21 条，COMO 与 Android 逐条对得上。
                     详见 §6.3 |
累计新增 189 个用例，全部实际执行。

（这一行只数到写下它的时候；此后每一轮又有新增，逐个往上加容易漏。**现在的实数
以实测为准**：整树 `make -j16 -k` 之后 `runAllTests.sh` 是 223 个二进制 / 221 passed /
0 failed / 2 skipped / 3161 个用例（本轮往上加了 5 例之前是 3156）。另记一条本轮的核实
结论：上一次改完源码之后**没有重编**就跑了 `-s`（skip build）的套件，`testFormatter`
因此红了一例 —— gtest 报的行号与当前源码对不上就是这个的信号。重编后该二进制 18/18，
那一处不是缺陷。）

| 本轮 | CFile | 1 | 1 例自己写的 55 行对照（`WhatTheSameRunOfQuestionsIsAnsweredAsItIsByJava`），逐条与 java 相同；见 §6.19 |

| 本轮 | CInteger / CLong | 2 | 新加 5 个「按无符号读」的静态方法（`CompareUnsigned`/`DivideUnsigned`/`RemainderUnsigned` 与两个 `ParseUnsigned*`），49 行逐条与 java 相同；见 §6.20 |

| 本轮 | CInteger / CLong | 2 | 又加 `GetInteger`/`GetLong`（读系统属性 + Decode），23 行逐条与 java 相同；见 §6.21 |

## 5. 已修复的缺陷

### 5.1 `CDouble` / `CFloat` 的 `equals` 与自己的 `hashCode` 矛盾（上一轮）

`GetHashCode` 是按 Java 写对的：`Math::DoubleToLongBits` /
`Math::FloatToIntegerBits` 取位再折叠。但 `Equals` 用的是 `mValue == dv`，
`CompareTo` 用的是 `mValue == dv ? 0 : (mValue > dv ? 1 : -1)`。于是：

| 两个值 | Java（位比较） | 修复前 COMO |
|---|---|---|
| NaN 与 NaN | `equals` true、`compare` 0 | false、-1 |
| `0.0` 与 `-0.0` | `equals` false、`compare` 1 | true、0 |
| NaN 与 1.0 | `compare` 1（NaN 最大） | -1 |

前两行**同时违反 equals/hashCode 契约**：两个 NaN 的 hash 相同却答不等，
两个零的 hash 不同却答相等。

依据：`java/lang/Double.java` 的 `compare`（`<` / `>` 之后比
`doubleToLongBits`）与 `equals`；harmony-tests
`DoubleTest.test_equalsLjava_lang_Object` 的 Assert 3、5；
`test_compareToLjava_lang_Double` 给出的升序序列（NaN 最大、`-0.0` 在
`0.0` 之前）。修法：`Equals` 改比位；`CompareTo` 改成先比大小、比不出时
按位比较。回归：`testDouble` 12/12、`testFloat` 11/11。

### 5.2 `CTreeMap` 的 `headMap` / `tailMap` 空键（前几轮）

详见该轮的提交说明。

### 5.3 `CTreeSet` 的三个视图丢弃了 map 的回答（本轮）

`TreeSet::HeadSet` / `TailSet` / `SubSet` 把请求直接交给 `TreeMap`，**却不问
带回来的 ECode**：

```cpp
AutoPtr<INavigableMap> m;
mMap->SubMap(fromElement, fromInclusive, toElement, toInclusive, m);
subset = nullptr;
return CTreeSet::New(m, IID_INavigableSet, (IInterface**)&subset);
```

而 `TreeMap::SubMap/HeadMap/TailMap` 的第一句正是「端点为空 → 拒绝」：

```cpp
if ((nullptr == fromKey) || (nullptr == toKey)) {
    return como::core::E_NULL_POINTER_EXCEPTION;   // 内部的 m 从没被填上
}
```

「空」在 **map 内部**是表示「无界」的（`m->Constructor(this, true, nullptr, ...)`
里 `lo = nullptr` 配 `fromStart = true`），所以公开入口必须把它挡在外面 —— 这是
外部视图与内部表示的界限，Java 画的也是这条线（`TreeMap.headMap(null)` 抛
NullPointerException）。

丢掉回答之后，`TreeSet` 答 **NOERROR**，交出来的东西是一个 `CTreeSet`，而它的
`Constructor(INavigableMap* m)` 只有一句 `mMap = m;` —— 也就是一个**内部没有表的
TreeSet**，之后再问它任何事都在用空指针。

判据（本轮新用例 `APartOfTheSetAskedForWithOneEndMissingIsRefused`）：
null 端点八问覆盖三参/四参两套 —— `HeadSet/TailSet` 各二、`SubSet` 各四 ——
改前第一问就答 `0`（NOERROR）而非 `E_NULL_POINTER_EXCEPTION`；改后 19/19。

改法：该文件里 11 处同类调用（含 3 层转调）一并包进 `FAIL_RETURN`。其中
**`GetIterator` / `GetDescendingIterator` / `DescendingSet` / `PollFirst` /
`PollLast` 这 5 处是同一种写法但抓不到 —— `PollFirstEntry` 恒答 NOERROR、
空表由 `nullptr == entry` 兜住，前三个只在 OOM 时才可能失败。一并修是对的，
但别把它们当成各自的证据**。

### 5.4 `CTreeMap` 丢掉了子区间自己的回答（本轮）

`TreeMap::NavigableSubMap::Constructor` 在两端都给了的时候会问远近：

```cpp
if (!fromStart && !toEnd) {
    if (m->Compare(lo, hi) > 0) {
        Logger::E("TreeMap::NavigableSubMap", "fromKey > toKey");
        return E_ILLEGAL_ARGUMENT_EXCEPTION;      // 一个成员都还没写就走了
    }
}
```

Java 的 `TreeMap.SubMap` 构造函数画的是同一条线（`"fromKey > toKey"` 抛
IllegalArgumentException）。而 `TreeMap::SubMap` 那四参版把请求交过去却**不问带
回来的 ECode**：

```cpp
m->Constructor(this, false, fromKey, fromInclusive, false, toKey, toInclusive, true);
submap = (INavigableMap*)m.Get();
return NOERROR;
```

于是「起始端在结束端之后」的区间被答 NOERROR，交出去的是一个成员还没填就被拒
了一半的子图。**最锋利的一条对照是：同一个区间问两遍会有两个回答** —— 两参版
`SubMap(fromKey, toKey)` 用了 `FAIL_RETURN`，早就正确拒绝；四参版不拒。

判据（本轮新用例，`testTreeMap` 26→28）：

- `ARangeAskedForBackToFrontIsRefused`：四参版必须拒；同一个区间用两参版问也
  必须拒（这一问改前就过，是判据的「另一半」，把两个回答必然相同钉住）；两端
  含不含都不救 -- 错的是两端的先后，不是端点的取舍；**两端相等不算颠倒**（判据
  是「大于」不是「不等」）；被拒之后原图没被动过，顺序正确的区间照做。
  改前第一问就答 `0`(NOERROR)，改后 28/28。
- `ARangeAskedForBackToFrontThroughAWindowIsRefused`：同一个区间透过一个已经打
  开的窗口再问一遍。**这一例改前改后都通过** —— 说明「窗口」这条路本来就对，漏
  的恰好是直接向全图问的那条，正好把两者不一致的地方照出来。

连带：因为 `TreeSet::SubSet` 就是转发给 `TreeMap::SubMap`，上一轮给 TreeSet 加的
那层 `FAIL_RETURN` 此刻把这条新回答一并传了下去 —— `testTreeSet` 19/19 不变。

改法：该文件里 4 处同形态的 `m->Constructor(...)` 一并包进 `FAIL_RETURN`。
**诚实边界**：其中只有 `SubMap` 这处抓得到 —— `HeadMap` / `TailMap` /
`DescendingMap` 传的 `fromStart` 或 `toEnd` 为真，那个「两端非零」的检查根本进
不去，它们从来在所查验的情形下拒不了。一并修是对的，但不要把它们各算作证据。

### 5.5 视图要不要托住父图，原本取决于它落在哪块内存上（本轮）

这是 §5.4 那位 `NavigableSubMap::Constructor` 的另一半。

`headMap` / `tailMap` / `subMap` 交给它的最后一个实参是 `true`（托住父图 —— 窗口
要能在别人都放手之后照样答话）；而 `TreeMap::DescendingMap` 传的是 `false`（它把
这个视图缓存进 `mDescendingMap` 成员，再托住父图就是一个走不出来的环）。构造者画
这条线画得很清楚。

可是 Constructor 照的是**成员** `mHoldRef`：

```cpp
if (mHoldRef) {                 // 成员，不是形参 holdRef
    REFCOUNT_ADD(mMap);
}
```

而**全树没有任何一处给 `mHoldRef` 赋过值**（`grep "mHoldRef *="` 零命中），同一批
成员 `mFromStart` / `mToEnd` / `mLoInclusive` / `mHiInclusive` 也都没有默认初值 ——
它们只由 Constructor 填。**读未初始化的成员本身就是未定义行为**，只是恰好常见读到
的那个非零值让临时视图看着是对的。

当时的两种后果都不能算对：

- 读到的恰好非零 → `DescendingMap` 也托住了父图 → **成环，图与视图谁也不会被放
  走**；而 `false` 正是为了避免这个环才传的。
- 读到的恰好为零 → 临时视图不托住父图 → 调用方一放手，窗口就指着一块已被放掉的
  地方。

改法：Constructor 里补一句 `mHoldRef = holdRef;`，让「要不要托住」回到调用方那儿
—— 它是唯一知道这件事的人。

**证据的边界（要说清）**：这一处**没有改红变绿的对照**。本轮加的用例
`AViewKeepsTheMapItLooksOnAlive`（放开 owner、只用窗口、再问窗口的大小）**改前改
后都通过** —— 说明这台机器上那块废料恰好读到非零，临时视图意外地是对的。所以这条
用例**不能算这条修复的红证据**，它守的是那份契约：窗口答得出话来，不该取决于它落
在哪块内存上。真正能定量的一半（`DescendingMap` 的环造成的泄漏）在这棵 release 树
里量不了 —— 套件设了 `detect_leaks=0`，LeakSanitizer 不跑，也没有别的法子问「它到
底被放掉了没有」。所以此处按「读未初始化成员、先前的正确是巧合」来修，不冒充证据。

### 5.6 `ArrayList::RemoveRange` 多搬一个元素，且两端都不检查（本轮）

`ArrayList::RemoveRange(fromIndex, toIndex)` 原来只有一句 `toIndex < fromIndex`
的检查，然后：

```cpp
Integer numMoved = mSize - toIndex;
for (Integer i = 0; i <= numMoved; i++) {           // <= ：多走一步
    mElementData.Set(fromIndex + i, mElementData[toIndex + i]);
}
```

`i == numMoved` 那一步读的是 `mElementData[toIndex + numMoved]` =
`mElementData[mSize]` —— **最后一个元素之后的那一个**，而它写的
`fromIndex + numMoved` 正好等于 `newSize`。也就是说：

- 每清空一段区间，都要**读一次数组以外的元素**。上一轮给 `Array<T>::operator[]`
  加的兜底让它不至于读到别人的内存（答 `Nowhere<T>()` 并记一行 ERROR），所以
  结果是碰巧对的：多写的那个位置紧接着就被「把尾巴清成 null」的循环盖掉。
- 空区间（`from == to`）时 `newSize == mSize`，那一步是往**下标 mSize** 写 ——
  `Set` 一样把它挡了，同样是记一行 ERROR 了事。
- `fromIndex < 0` 与 `toIndex > mSize` 两种入参没有任何检查：`numMoved` 会算成
  负数或过大，越界的方向随之反过来。

**它是怎么被够到的**：`RemoveRange` 在 COMO 里是 protected，不在
`IArrayList`/`IList` 契约上，所以 Android 那两个用例（`test_removeRange`、
`test_removeRangeII`）迁不过来。但 `AbstractList::Clear()` 是
`RemoveRange(0, size)`，而 `ArrayList::Sublist` 把它交给父表 —— 于是
`list->SubList(2, 5)->Clear()` 就走到了这里。本轮因此自己写了一条例
`AWindowThatIsEmptiedTakesOutOnlyWhatItCovers`（不是迁来的）：

- 修之前：这一例**断言全绿**，但 stderr 上多一行
  `ERROR Array<T>::operator[]]: E_ILLEGAL_ARGUMENT_EXCEPTION, index: 10` ——
  十个元素，问第十个，正是那多走的一步。
- 修之后：同一例仍全绿，那行 ERROR 没有了（`grep -c` 从 1 变 0）。

**改法**（`ArrayList.cpp`）：补上 `fromIndex < 0` / `toIndex > mSize` 两个端点
检查（与同文件 `Add`/`Get`/`Set`/`SubList` 的用法一致），循环改成 `i < numMoved`
—— Java 也是搬 `numMoved` 个（`System.arraycopy(elementData, toIndex,
elementData, fromIndex, numMoved)`）。

**同一处根因的另外两处**（都是「下面那个人说的话被丢掉」）：

- `ArrayList::Sublist::RemoveRange`：调 `mParent->RemoveRange(...)` 却**不问带
  回来的 ECode**，然后照样把自己的 `mSize` 减掉 —— 与 §5.3 TreeSet 那处是同一
  个错。改 `FAIL_RETURN`。
- `AbstractList::Sublist::RemoveRange`（`AbstractList.cpp:669`，链表等走这条）：
  同样丢掉 `mL->RemoveRange(...)` 的回答。改 `FAIL_RETURN`。
- `Vector::RemoveRange`（顺带补的守卫，不是本轮测出来的）：原来三个条件一个都
  不查。它末尾的 `while (mElementCount != newElementCount)` 是**按自己算出来的
  数**往下走，区间一旦越到最后一个之外，那个数永远走不到 —— 只会一直往下数。
  现在从公开接口够不到这种入参（窗口给的区间总在范围内），这一条是守卫，不是
  修一个能复现的错。

### 5.7 `Collections::CreateUnmodifiableSortedMap` 是个返回空的桩（本轮）

`libcore/inc/como/util/Collections.h` 里原来写着：

```cpp
static AutoPtr<ISortedMap> CreateUnmodifiableSortedMap(
    /* [in] */ ISortedMap* m) {
    return nullptr;
}
```

问它要一张「改不动的有序表」，它**什么也不给**，而且装作问过了 —— 没有 ECode
可查，调用方拿到的是一张空的 `AutoPtr`。它是 `Charset::AvailableCharsets()`
（`Charset.cpp:527`）在用的，那条路走到 `map = ISortedMap::Probe(result)` 就是空。
（`AvailableCharsets` 目前没有别处调用，所以这是个**潜伏**的缺陷，不是正在犯的。）

**它是怎么被够到的**：Android 的 `test_unmodifiableSortedMapLjava_util_SortedMap`
正好问这件事。本轮把它迁过来（`ASortedMapThatIsAskedAboutItCannotBeChanged`），
第一句 `ASSERT_NE(nullptr, frozen.Get())` 就红。变异验证：把工厂改回
`return nullptr`，这例照样在那一句上红；改回实现，绿。

**改法**：照 `UnmodifiableSet`/`UnmodifiableList` 的样子补上
`Collections::UnmodifiableSortedMap`（`Collections.h`/`Collections.cpp`），
读的问题都转给底下那张表，写的问题（`Put`/`PutAll`/`PutIfAbsent`/`Remove`/`Clear`）
一律答 `E_UNSUPPORTED_OPERATION_EXCEPTION`；它的 `keySet`/`entrySet` 转成改不动的
集合、`values` 转成改不动的集合、`SubMap`/`HeadMap`/`TailMap` 再包一层同类。

**顺带修的一处不全**：`UnmodifiableCollection` 原来没有 `Equals`/`GetHashCode`
（只有 `UnmodifiableSet`/`UnmodifiableList` 自己有），所以它是个抽象类，**单独立不
起来** —— `values` 视图要包它的时候 `new` 不出来。补上这两个转发方法（都转给底下
那个集合），与 `UnmodifiableSet` 的写法一致。

### 5.8 `TreeMap` 的窗口一律拒绝空端点，连比较器认得「空」的那种也不许（本轮）

**是怎么被够到的**：Android 的 `test_subMap_NullTolerableComparator` —— 给 TreeMap
一个**认得空键**的比较器（Android 的 `MockComparatorNullTolerable`：空排在一切之前），
放进去一对以空为键的东西，然后开一个以空为端点的窗口。Java 那边做得到：
`java/util/TreeMap.java` 的 `subMap` 把端点交给 `NavigableSubMap` 的构造器，里面是
`compare(lo, hi)` —— **能不能比，是比较器说了算**（`headMap`/`tailMap` 则是
`typeCheck`，同样是 `compare(x, x)`）。COMO 原来在公开的六个入口（`SubMap` 两版、
`HeadMap` 两版、`TailMap` 两版）第一句就写死「端点为空 → E_NULL_POINTER_EXCEPTION」，
不问比较器。

**这不只是与 Java 不同，是 COMO 自己前后不一致**：`TreeMap::Put` 对空键的做法正是
「交给比较器裁决」（空树时叫一次 `compare(k, k)`，非空树时一路比下去），所以这个
比较器**放得进**以空为键的一对，却开不出以空为端点的窗口。

**改法**：六个入口的条件从「端点为空」改成「**没有比较器**且端点为空」——没有比较器
就真的没有可比的东西，仍然拒（这一半由新用例后半段守着：自然序的 `SubMap`/
`HeadMap`/`TailMap` 问空端点仍答 `E_NULL_POINTER_EXCEPTION`）；有比较器就让它判，
它要是拒绝，`Constructor` 里的 `Compare` 会把那个回答传出来。

**同一形态一并修的（7 处）**：`NavigableSubMap` 的 `Get`/`ContainsKey`/`Put`/
`Remove` 与它的 `EntrySetView::Contains`/`Remove` 也是写死拒空键的，同一个理由，
同样改成「没有比较器才拒」——否则窗口开得出来，往里问这个键又被拒（这条正是本轮
用例先撞到的第二个红：`window->Get(nullptr)` 答 `E_NULL_POINTER_EXCEPTION`）。

**顺带修的一处（无红绿对照，如实记）**：`TreeMap::Compare` 的 `Integer cmp` 没有
初值，比较器或 `CompareTo` 拒绝时它原样返回栈上的东西，树的走向就由那个数决定。
改成 `Integer cmp = 0`。没有对应的红证据：比较被拒本来就没有可观察的回答。

**证据**：新用例改前在 `ASSERT_NE(nullptr, window.Get())` 上红（`SubMap` 答
`E_NULL_POINTER_EXCEPTION`），修完六个入口之后又在 `Get(nullptr)` 上红（子表那四处），
两处都修完 34/34 通过（既有 33 例一例没动）。

### 5.9 `File` 每次 listing 都拿一块没人用也没人归还的缓冲区（本轮）

`UnixFileSystem::List0`（`libcore/src/como/io/UnixFileSystem.cpp`）原先这样写：

```cpp
struct dirent64* ptr = (struct dirent64*)malloc(sizeof(struct dirent64) + (PATH_MAX + 1));
if (nullptr == ptr) { closedir(dir); ... return E_OUT_OF_MEMORY_ERROR; }
...
while (nullptr != (ptr = readdir64(dir))) { ... }
closedir(dir);
free(ptr);
```

三件事凑在一起：

1. **`readdir64` 回答的是它自己那块地方的指针**，不是给它一个缓冲区让它装。那句
   `ptr = readdir64(dir)` 把 malloc 来的地址**盖掉**了 —— 那份缓冲区从头到尾没有任何人读过。
2. 循环退出时 `ptr` 必然是 `nullptr`，所以末尾的 `free(ptr)` 是 `free(NULL)` —— 谁也没
   注意到那块早就挤不回来的内存。
3. 于是每问一次 listing 就丢一块 `sizeof(dirent64) + PATH_MAX + 1` = **4400 字节**。

**改法**：把那段 malloc/free 整个删掉，`ptr` 只留给循环自己接住 `readdir64` 的回答。
（COMO 里只有这一处用了 `readdir64`，已确认没有别的地方同形态。）

**为什么以前没人发现**：一次 4400 字节，进程活不长就看不见；套件是 `detect_leaks=0`
跑的；而这块内存既没有释放后再用（`free` 的是 NULL）也没有别的可观察症状 —— 它只是
慢慢变胖。

**证据（红绿对照）**：不去实话工具，直接量。`testFile` 的
`AskingAgainAndAgainDoesNotTakeMoreRoomEachTime` 在一个空目录上先问 200 次热身，
用 `mallinfo2().uordblks` 量一次，问 1000 次，再量一次。**改前：涨了 4 400 000 字节**
（每次 4400，正好是那块）；改后同一条通过（阈值 200 KB）。这条是我自己写的，不是从
Android 迁的 —— Android 那边量不出这种东西。

**本轮查过、实现正确的（这一层是逐行照 Java 搬的）**：`normalize`（重复分隔符合一次、
末尾斜杠除了单独的 "/" 都去掉）、`prefixLength`、`resolve`（含 `child == "/"` 那条、
`parent == "/"` 那条）、`getDefaultParent`、`File(File,String)` 里的**空 parent 那个怪**（空的
`File` 当 parent 时走 `getDefaultParent()`，与 `File("", child)` 走 `normalize(child)` 不是
一条路）、`hashCode` 的 `path.hashCode() ^ 1234321`。

### 5.10 一个浮点数进入 StringBuilder 之后不是那个数了（本轮，四处同一个毛病）

`libcore/src/como/core/AbstractStringBuilder.cpp` 的 `Append(Float)` / `Append(Double)` /
`Insert(offset, Float)` / `Insert(offset, Double)` 四处，以及 `CFloat.cpp`、
`CDouble.cpp` 各自的**实例** `ToString`，一共六处写的都是：

```cpp
str = String::Format("%f", f);
```

而 Java 这里要的不是 `%f`，是 `Float.toString` / `Double.toString`：

- `sb.append(1F)` 应当是 `"1.0"`，写出来的却是 `"1.000000"`；
- NaN 应当是 `"NaN"`，写出来的却是 `"nan"`；
- 无穷应当是 `"Infinity"` / `"-Infinity"`，写出来的却是 `"inf"` / `"-inf"`。

这不是「格式不同」这么小的事 —— `sb.append(f)` 与 `"" + f` 在 Java 里答同一个东西，
是一个写死的契约。`StringBuilder` 自己是这样答 Java 的
（`java/lang/AbstractStringBuilder.java`：`append(float)` 交给 `Float.toString`），
`String.valueOf(1F)` 也是，Android 的 `StringBuilderTest.test_appendF` 断言的正是
`"NaN"` 与 `"Infinity"`。

**修法**：六处一律改走 `StringUtils::ToString(f)` —— 它调
`RealToString::FloatToString` / `DoubleToString`，就是照 Java 的
`FloatingDecimal` 搬的那份（NaN 与 正负 Infinity 在里面单独成分支）。

**CFloat / CDouble 那两处为什么一定是错的**：同一个文件里，`CFloat::ToString(Float, String&)`
（**静态**）答的就是 `StringUtils::ToString(value)`，而实例那个在 250 行之外自己用
`%f`。`java/lang/Float.java` 里这两者是同一个方法的两面 —— `toString()` 调
`toString(value)`。所以不必引用 Java 就能判定：这两个 coclass 自己就前后不一致。

**红绿对照**：

| 目标 | 改前 | 改后 |
|---|---|---|
| `testStringBuilder` 新的 4 例 | **4/4 红**，28 条断言（"1.0" vs "1.000000"、"NaN" vs "nan"） | 通过 |
| `testFloat` 新的 1 例（迁自 `FloatTest.test_toString`） | 红 | 通过，"12.90898" / "1.7014118E38" / "1.0E19" / "1.0E-36" / "1.0E-38" 都对 |
| `testDouble` 新的 1 例 | 红 | 通过 |
| 既有的 `FloatTest.TestToString` / `DoubleTest.TestToString` | 本来锁着 `%f` | 见下 |

**改了既有测试（要披露）**：`test/libcore/como/core/float/main.cpp` 与
`double/main.cpp` 的 `TestToString` 三条断言原本断言的就 `"1.500000"`、
`"-2.250000"`、`"0.000000"` —— 它们守护的是那个 `%f`。已改成 Java 的答案
`"1.5"`、`"-2.25"`、`"0.0"`，并把这份理由写在这里。

**顺带修的两个（低头看同一处时看到的）**：`GetCharAt` 与 `GetChars` 的遍历条件
是 `while ((p < end) && *p)`，把 NUL 当成文本的尽头（`mValue` 是从来不补 NUL
的一块 malloc）。于是 `sb.SetLength(6)` 之后问第 6 个字符：

- 改前：`GetCharAt(5, c)` 遍历在 NUL 处停下，**答 NOERROR 而 `c` 一个字都没写**
  （实测：调用方手上拿回的是它自己写进去的那个哨兵值）；`GetChars(0, 6, dst, 0)`
  同样答 NOERROR 而 `dst[5]` 一个字都没写。
- 改后：走完 `mByteCount` 的每一个字节（原有的那个判断
  `(0 == byteSize) || (p + byteSize > end)`），而 `GetCharInternal` 把 NUL 读成一个
  一字节的字符，所以这两个现在答 `U'\0'` —— 与 Java 一致。

为什么 **NUL 从这里出不来** 是另一件事，见 §8 第 3 条。


### 5.11 `File` 的 `toURI()` 与 `toURL()` 答「办成了」而一样东西都没交（本轮）

`libcore/src/como/io/File.cpp` 里这两个方法的函数体是空的：

```cpp
ECode File::ToURL(
    /* [out] */ AutoPtr<IURL>& url)
{
    return NOERROR;
}

ECode File::ToURI(
    /* [out] */ AutoPtr<IURI>& id)
{
    return NOERROR;
}
```

即：**答 NOERROR，而出参一个字都没写**。调用方手上那支 `AutoPtr` 还是它自己
原来的空值，而它被告知事情办成了 —— 这正是本项目反复修的那一类：「办成」与
「什么也没交」是同一个回答，调用方无从分辨。

**`toURI()` 已修**，照 `java/io/File.java` 的写法：取绝对路径（路径里的 `.` 与
`..` 不归并，也不问这个路径在不在），分隔符换成 `/`，是目录就在末尾补一个 `/`，
然后把站不住的字符按 UTF-8 字节一个个写成 `%XX`。**期望值不是猜的**，是本机
JDK 17 的 `java.io.File.toURI()` 打出来的：

| 问的是什么 | JDK 答 |
|---|---|
| 一个目录 `/home/xilong/hd8t/tmp/uriprobe` | `file:/home/xilong/hd8t/tmp/uriprobe/` |
| 名字含 `%` 与空格的文件 | `file:/.../te%25%20st.tst` |
| 路径里的 `.` 与 `..` | 原样保留：`file:/.../a/b/c/../d/e/./f` |
| `a:b@c;d=e&f+g,h$i!j'k(l)m*n~o` | 一个字都不转义 |
| `x[y]z{q}|w^s`v"u<t>u#r?s` | 全部转义：`x%5By%5Dz%7Bq%7D%7Cw%5Es%60v%22u%3Ct%3Eu%23r%3Fs` |

也就是说：字母、数字与 `-._~!$&'()*+,;=:@/` 照写，其余（空格、`%`、其余标点、
所有非 ASCII）写成字节。顺带一提：`Slashify` 早就写在同一个文件里而一直没人调
用 —— 它是为这个写的。

**`toURL()` 修不了**：COMO 没有任何 coclass 服务 `IURL`
（`como/net/IURL.cdl` 自己就写着那些方法需要 `IURLConnection` 与
`URLStreamHandler`，两者都没有），所以没有东西可交。已把它改成**拒绝** ——
答 `E_UNSUPPORTED_OPERATION_EXCEPTION`，而不是继续空答办成。

**红绿对照**：

| 目标 | 改前 | 改后 |
|---|---|---|
| 迁来的 3 例（`test_toURI`、`test_toURI2`、转义） | **3/3 红**：全部 `(nothing was handed over)` | 通过 |
| 自己写的 1 例（`toURL` 必须拒绝而不是空交） | —— | 通过，守着「不许再空答办成」 |


### 5.12 `storeToXML()` 答「办成了」而一个字节都没写（已修）

`libcore/src/como/util/XMLUtils.cpp` 里两个方法的函数体都是空的：

```cpp
ECode XMLUtils::Load(...)  { return NOERROR; }
ECode XMLUtils::Save(...)  { return NOERROR; }
```

于是 `Properties::storeToXML()` 答 NOERROR 而**一个字节都没写**，调用方拿到一支空流还
以为写过了；`loadFromXML()` 反过来：随便喂一段不是 XML 的东西，它照样答 NOERROR，
什么也没读，而调用方以为读到了。与上一批 `File::ToURI`/`ToURL`（§5.11）是同一类病。

**改法**：`Save` 照 java/util/XMLUtils.java 写出来，`Load` 改成拒绝
（`E_UNSUPPORTED_OPERATION_EXCEPTION`）—— 读 XML 要有解析器，COMO 树里没有
（`external/` 下没有 expat，也没有别的 XML 读法），交不出东西就该说交不出，
而不是空答办成。

**期望值由本机 JDK 打出，不是猜的**（`java.util.Properties.storeToXML`）：

- 头三行固定：`<?xml version="1.0" encoding="UTF-8"?>` / `<!DOCTYPE properties SYSTEM
  "http://java.sun.com/dtd/properties.dtd">` / `<properties>`；
- **注释不写就没有 `<comment>` 元素** —— 给 `null` 或空串都一样，给 "hi" 才有
  `<comment>hi</comment>`；
- `<`、`>`、`&` 在注释、键、值里都写成实体；**`"` 在键里写成 `&quot;`（键站在属性里），
  在值里原样不动**；撇号两边都不动；
- 换行、制表、回车**原样写成那个字符本身**，不写成 `&#xa;` 那类实体；
- 只写本表自己的条目（defaults 不写），键与值都得是字符串。

**改前 5/5 红**，改后 26/26（含原有 21 例）。`test_loadFromXML` 那一半迁不过来，
已写进 §7。

### 5.13 用空集合构造 ConcurrentLinkedQueue 会让进程崩掉（已修）

`ConcurrentLinkedQueue::Constructor(ICollection* c)`（`libcore/src/como/util/concurrent/
ConcurrentLinkedQueue.cpp:87`）**不查 `c` 是不是空**，紧接着的 `FOR_EACH(... , c)` 直接在空
指针上调 `GetIterator` → SEGV，整个测试进程死掉。而 java/util/concurrent/
ConcurrentLinkedQueue.java 在那里答的是 `NullPointerException`。

改法：构造器开头加一句空检查，答 `como::core::E_NULL_POINTER_EXCEPTION`。

**证据**：新用例 `NothingWhereAGatheringIsWantedIsRefused` 改前 rc=139（Segmentation fault），
改后与其它 4 例一起通过，整个二进制 17/17（原有 12 + 本轮 5）。同一例里另外四处
`AddAll(nullptr)`/`ContainsAll(nullptr)`/`RemoveAll(nullptr)`/`RetainAll(nullptr)` 改前改后
都正确答 NPE —— 崩的只有构造器这一处。

**同一批取到的 JDK 真值（写测试会再用）**：`contains(null)` 与 `remove(null)` 答 **false
而**不是**抛异常**（队列从不持有「无」，问「无」和交「无」不是一回事）；而 `addAll(null)`、
`containsAll(null)`、`toArray(null)`、构造器给 null 都是 NPE；`toArray(正好大的数组)` 填回
同一支、`toArray(偏小)` 另开一支、`toArray(偏大)` 填回同一支并把第 size 位置空 —— 最后这一族
COMO 没有 `ToArray(a)` 这个重载，迁不了（§7 第 12 条）。

### 5.14 `Random::NextDouble` 两半的求值顺序没有说定（已修）

`libcore/src/como/util/Random.cpp` 原来写着
`(((Long)(Next(26)) << 27) + Next(27)) * DOUBLE_UNIT`。这两次 `Next` 各自把种子往前推一步，
而 C++ 对「一个 `+` 两边的两次调用谁先发生」**没有规定**。编译器若先做右边那次，出来的就是
另一串数 —— 既不是这个种子的那一串，也不是任何种子的那一串，而且从外面看不出哪里不对：
数字照旧落在 [0,1) 里，分布照旧均匀。JDK 的 `nextDouble()` 是先左后右，写死的。

改法：两半各取一次，写完这一半再取下一半。

同一处顺带：`NextInteger` 的 `bound <= 0` 分支原来在回答 `E_ILLEGAL_ARGUMENT_EXCEPTION`
之前先 `Logger::E("Random", "bound must be positive")`。这是一个调用方问错了、已经用 ECode
答回去了的边界条件，不该再当「内部出了事」写一条错误日志（与 §8.2 记的 LinkedList/Vector
是同一类）；日志去掉，回答不变。

**证据**：本轮 13 例里有一整例是「一个种子答的数就是 JDK 为它答的那几个数」
（种子 0 / 1 / -1 / 123456789 各六个），另有 double/float/long/gaussian/bytes/带界的整数
全部逐值对照。改前改后这 13 例都通过 —— 也就是说**这一处目前还没走岔**，修的是「它凭什么
不走岔」而不是「它已经走岔了」，如实说明，不夸大。

### 5.15 `StringTokenizer::NextToken` 收到空的分隔符集不拒绝（已修）

java/util/StringTokenizer.java 的 `nextToken(String delim)` 在 `delimiters` 是空的时候，
下一次走串会去问这个空的分隔符集「你里面有没有这个字符」，`NullPointerException` 就是这么
来的（JDK 17 在 `skipDelimiters` 开头明写了一句 `if (delimiters == null) throw new
NullPointerException()`；本机实测 `nextToken(null)`、`hasMoreTokens()`、`hasMoreElements()`、
`nextElement()` 在分隔符集为空时全都 NPE）。

COMO 的 `NextToken(delim, token)` 原来**不查**，照直 `mDelimiters = delim` 往下走。于是没有
一个字符算分隔符 → 剩下的整个串当一个部分交出去，走串被一口气吞掉，而调用方拿到的是
`NOERROR` 加一个看起来挺像样子的部分。同一个类的构造器对空的分隔符集是拒绝的
（`Constructor` 里 `if (str.IsNull() || delim.IsNull()) return E_NULL_POINTER_EXCEPTION;`），
只有这一处睁一只眼闭一只眼。

改法：开头查一次 `delim.IsNull()`，答 `como::core::E_NULL_POINTER_EXCEPTION`，且**先查后赋值** ——
走串不动，原来那套分隔符集还在。

**证据**：`TheMarksMayBeStatedAgainInTheMiddleOfTheWalk` 里
`EXPECT_EQ(E_NULL_POINTER_EXCEPTION, tokenizer->NextToken(String(), token))` 改前是
`Which is: 0`（答 NOERROR），且 `token` 被写成 `"This is a test String"`（整个串），再往后问
就没有部分了；改后答 NPE、`token` 还是原来那句、走串仍在最前面。

**与 JDK 的一处差别（记录，不抹平）**：Android 那四条 `*_NPE`
（`test_hasMoreElements_NPE` 等）是「先用一个空的分隔符集造出来，等走串时才被拒」。
JDK 正是这样；COMO 的构造器当时就拒了，所以那四条没有「后来」可以拒 —— 测试里把拒绝断言在
它真正发生的那一刻（造的时候），并把差别写在用例上方的注释里。


### 5.16 `MessageFormat::GetHashCode` 答的不是 java 答的那个数（已修）

java.text.MessageFormat 的 `hashCode()` 就是 `pattern.hashCode()`，而 pattern 是
「把占位符拿掉之后剩下的那段文本」—— 所以 `{0}` 与 `{1}` 的哈希都是 0，`noargs` 是
-1040247266，`a''b` 是 94524（见 §6.4 那台真值机打出的表）。

COMO 原来写的是 `hash = mPattern.GetHashCode();`，而 COMO 的 `String::GetHashCode()`
是 64 位 BKDR、**不按 32 位回绕**：同一个 `noargs` 答 3254720030，与 java 的
-1040247266 不是同一个数（低 32 位也不相同）。任何按 java 的哈希去找 MessageFormat
的哈希表都会找空。

改法：文件内 static 的 `HashAsJavaDoesOf(text)` 按 java 的 `31*h + c` 算，全程按
`unsigned` 算（C++ 里有符号整数的回绕没有定义，java 的 int 溢出是定义的），最后转成
java 那个 signed int；非 BMP 的字符按 java 的代理对算两个码元。

**证据**：`TheNumberOfAWorkingIsTheOneTheJavaOneAnswers` 七条 —— 改前 `noargs`
期望 -1040247266、实得 3254720030，改后七条逐字相同。变异：把
`hash = HashAsJavaDoesOf(mPattern)` 换回 `hash = mPattern.GetHashCode()`，该例立刻红。


### 5.17 `UUID::FromString` 读的文本比 java 少一大半（已修）

java.util.UUID 的 `fromString` 是「按破折号切成五段，每段当十六进制数读」：段**没有宽度
要求**，短一点长一点都读，长到越过前一段也照读（`384000008-cf0-11bd-b23e-10b96e4ef00d`
的第一段是九位，读出来的最高位就溢出到前半之外，写回来是
`84000008-0cf0-11bd-b23e-10b96e4ef00d`）；末尾的空段按 `String.split` 的规矩不算，所以
`0-0-0-0-0-` 与 `0-0-0-0-0` 是同一个。它拒的是两件事：**切不出五段**，与**某一段不是
数** —— 空段、带符号或自带 0x、以及位数多到超出 Long 能装的
（`ffffffffffffffff-0-0-0-0`）。

COMO 原来只认 8-4-4-4-12、整好 36 个字符的那一种，其余一律
`E_ILLEGAL_ARGUMENT_EXCEPTION`。harmony 的 `test_fromString_LString_Exception` 里明写着
`UUID.fromString("0-0-0-0-0")` 是**可以**的（它拿这句当后面几条的前置），这里却拒了；
既有的 `TestFromStringOfInvalidForms` 还把这一个形状当「无效写法」断言着。

改法：`Parse` 先按破折号切段、末尾的空段不计，段数不是 5 就拒；每段逐字符
`Character::Digit(c, 16)`（java 的 `Long.parseLong` 也是按 Unicode 数字认的，所以全角的
`０` 照样算 0），空段拒，「再挪四位就超出 Long」拒；拼装时不加掩码，越宽的段就照 java
那样挤进前一段。另补一句：文本本身不在（`String()`）答 `E_NULL_POINTER_EXCEPTION`
（java 答 NullPointerException，原来会落到「长度不是 36」那条路上去）。

**证据**：`WhatATextIsReadAsIsWhatTheJavaOneReadsItAs` 36 条文本 —— 改前第一条
`0-0-0-0-0` 就答 `E_ILLEGAL_ARGUMENT_EXCEPTION`（java 收下，写回
`00000000-0000-0000-0000-000000000000`），改后 36 条逐条与 Android 那份相同。


### 5.18 `Vector::AddAll` 没有把自己做的改动记进数里（已修）

java 的 `Vector.addAll(Collection)` 一进门就 `modCount++`（Android 的
`libcore/ojluni/src/main/java/java/util/Vector.java:882`），COMO 的那一份漏了：往线尾追加完
一个集合，之前开在这条线上的窗口（`subList`）不知道线已经变了，java 答
ConcurrentModificationException 的地方，这里照旧把窗口里的东西交出来。

改法：`AddAll(ICollection*, Boolean*)` 开头补一句 `mModCount++`。带下标的那个
`AddAll(Integer, ICollection*, Boolean*)` 本来就有。

**证据**：`WhatBreaksTheWindowOnTheLine` 19 条改动 —— 连只问房间的 `trimToSize` 与
`ensureCapacity` 都把窗口打破（java 的 `Vector` 里这两个也 `modCount++`），改前只有
`addAll` 这一条不破。

### 5.19 一个已经作废的窗口被问到它的文字时，整个进程崩了（已修）

`Vector::SubList` 交回的是 `Collections::CreateSynchronizedList` 包在外面的一层。问这一层要
它的文字：`SynchronizedCollection::ToString` 写的是 `desc = Object::ToString(mC);` —— 而
`Object::ToString(IInterface*)`（`como/runtime/util/comoobj.cpp:372`）**把被调用者的返回码
丢掉了**，只把字符串交回来。再往里一层，`AbstractCollection::ToString` 用的是
`if (it->HasNext(hasNext), !hasNext)` 这种逗号写法：调用的成败被丢掉，只看那个没赋初值的
Boolean；而 `GetIterator` 这会儿正因为改动计数对不上而失败、把迭代器留在 nullptr，于是下一行
对着 nullptr 问 `HasNext` —— **段错误**。java 那边是 `AbstractCollection.toString()` 把
ConcurrentModificationException 一路抛出来，由窗口的 `toString()` 交回给问的人。

改法两处：`AbstractCollection::ToString` 逐个听 `GetIterator` / `HasNext` / `Next` 说的话，
一听不是 NOERROR 就把这句话原样交回去，一个字也不写；`SynchronizedCollection::ToString`
改成转发背后那一个的返回码，只在背后那个根本不是对象时才退回原来的写法。

**证据**：`WhatBreaksTheWindowOnTheLine` 改前是真崩（`rc=139`，转储了 core），改后 26/26。
七组变异里这两处各自单独改回去，两次也都崩 —— 说明两处都得有，缺一处就还是崩。

### 5.20 窗口两端写反、以及从前头之前找起，这两处答的不是 java 那一族（已修）

- `subList(from, to)` 的 from > to：java 的 `AbstractList.subListRangeCheck` 答
  **IllegalArgumentException**（「fromIndex(x) > toIndex(y)」），COMO 一路答
  `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`。改成 `Vector::SubList` 在两端本身都是位置
  （from 不小于 0、to 不大于现在的长度）而 from > to 时答 `E_ILLEGAL_ARGUMENT_EXCEPTION`；
  两端不是位置的那两种（from < 0、to > 长度）仍旧答越界 —— 与 java 检查的先后一致。
- `indexOf(o, fromIndex)` 的 fromIndex < 0：java 是在 `elementData[i]` 上越界，答
  **ArrayIndexOutOfBoundsException**，而且**无论线上有没有东西都答**（空向量也答，因为
  `i < elementCount` 这头是先看的）；COMO 答 `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`。改成
  `E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION`。

改了两条既有的断言，都记在 §6.6：`TestASubListIsAViewOfTheList` 里的 `SubList(3, 2)`、
`TestAnElementIsFoundFromAPlaceTheCallerStates` 里的 `IndexOf(BoxInt(0), -1, index)`。


### 5.21 一个不是数字的数被写成最后一段而不是第一段（已修）

`format(double)` 找的是「数没有够到哪一个 limit」，java 写成
`if (!(number >= choiceLimits[i])) break;`（Android 源码那句注释原话：*same as
number < choiceLimits, except catchs NaN*），COMO 写成 `number < mChoiceLimits[i]`。
对一个不是数字的数，两种问法都答「否」，但**问法不同结果相反**：java 认为它没够到第一个
limit（于是取第一段），COMO 认为它够到了每一个（于是取最后一段）。

改法：照 java 那一句写。`0#none|1#one|2#many` 答 `none`，改前答 `many`。

**证据**：`WhatANumberWithAPointInItIsWrittenAs` 里每一个 pattern 的第一个数（就是那个
不是数字的数），改前全部取最后一段。

### 5.22 比没有还小的那个无穷既读不进也写不出（已修）

`ChoiceFormat` 的文本里，U+221E 那个字符（java 写的「无穷」）和它前面带一个减号的那个是有专门位置的：`applyPattern` 认这两个
写法（Android 源码 209 到 215 行），`toPattern` 遇到 `POSITIVE_INFINITY` /
`NEGATIVE_INFINITY` 也写这两个（283 到 285 行）。COMO 两边都写了，但**负的那个写错了一个字**：

    String::ValueOf(-0x221E)

`String::ValueOf` 收的是一个字符（一个码点），而 `-0x221E` 是 **-8734**，不是任何码点。
于是 `applyPattern` 认不出带减号的那个无穷，退回 `ParseDouble` 去读那个带减号的字符也失败，整个 pattern 被拒；
`toPattern` 写出来的那个带减号的无穷也不是它。

改法：两处都改成 `String("-") + String::ValueOf((Char)0x221E)`。
减号加 U+221E 那一段开头的 pattern（`-\u221E#ninf|0#zero`）现在读得进、写得出，与 java 逐字相同。

**顺带记一笔（未查、未修）**：把这处改回旧写法之后，`testChoiceFormat` 不是红而是
**段错误**（rc=139）—— `String::ValueOf` 拿到一个不是码点的字符时会把进程带走。
入口是公共的（`String::ValueOf(Char)`），谁传一个负的或超范围的 Char 进来都会撞上，
值得单独查一次。

### 5.23 一个 working 的哈希答的不是 java 答的那个数（已修）

java 的 `ChoiceFormat.hashCode()` 是「有几个 limit，异或上最后一段文本自己的哈希」，
而文本自己的哈希是 java 那套 `31*h + 码元`、按 int 回绕。COMO 那句
`hash ^= mChoiceFormats[last].GetHashCode()` 调的是本库 `String::GetHashCode()`，
那是 64 位 BKDR、不按 32 位回绕 —— 与 §5.16 的 `MessageFormat` 是同一族的错。

改法同 §5.16：文件内 static `HashAsJavaDoesOf(text)`，按 unsigned 算再转回 java 的
signed int，非 BMP 按代理对两个码元算。

### 5.24 名字或值不是字符串时，写出去与列出来都不拒绝（已修，三处）

java 的 `store()` / `save()` / `list()` 明说：表里有哪个名字或哪个值不是 `String`，
就把整张表答 `ClassCastException`（`store0` 里是 `String val = (String)vo`，`list` 里是
`String key = e.nextElement()`）。COMO 三处都是照 `ICharSequence::Probe` 取值的：一个
`Integer` 拿不到这一面，`CoreUtils::Unbox(nullptr)` 便交回一个空串，写出来的一行是
`a=` —— 一个读得出来、却不是这张表说过的那个值，而调用方拿到的是 NOERROR。

改法：`Store0` 与两个 `List` 在写下、列出一对之前先问 `IString::Probe`（与既有的
`EnumerateStringProperties` 同一问法），拿不到就答 `como::core::E_CLASS_CAST_EXCEPTION`，
一个字节都不再写。

**同一族的另一处**：`SetProperty(key, value)` 收下「值不在那里」的那次调用（java 的
`Hashtable.put` 对空值答 `NullPointerException`），照旧把它装箱成空串存进去 —— 存下的
是一个再也问不出它原本是「没有」的值。现在名字或值有一个不在那里就答
`como::core::E_NULL_POINTER_EXCEPTION`。

改前对照（同一台机器，新用例）：把 `Properties.cpp` 换成 HEAD 版重编 libcore，
13 例里 6 例红 —— `WhatStoreWritesOutToAWriter` / `ToAStream`、`WhatSaveWritesOut` 里
「一个值是数字 7」那一条（期望 `ClassCastException`，改前 ec=NOERROR），
`WhatSettingAPairAnswersWith` 里 `setProperty("a", 什么都没有)`（期望
`NullPointerException`，改前 ec=NOERROR），以及 listing 的那两条。改后 44/44。

### 5.25 叫它自己冲的那个开关，写文字这一路从来没被问过（已修）

`PrintStream` 的 `autoFlush` 只管字节那两条路：`Write(Integer)` 见到换行那个字节才冲，
`Write(Array<Byte>, off, size)` 每一次都冲。写文字这一路 —— `print`、`println`、`append`，
也就是 `WriteString` / `WriteChars` / `WriteChar` / `NewLine` —— 走的是 `mTextOut` 那串
writer，而那串 writer 底下接的就是**调用方给的那个流**；原实现每写完一次都要一次完整的
`Flush()`，把底下那个流一并冲了，与 autoFlush 是开是关毫无关系。于是「给一个
`BufferedOutputStream` 再要一个不自己冲的 PrintStream」这种调用拿不到它要的东西：
每一次 print 都穿过那层缓冲直抵底下，而 java 是留着不动的。

java 那边为什么两样：它的 `charOut` 建在 **this** 上（`new OutputStreamWriter(this, charset)`），
文字编成的字节是从 `PrintStream.write(byte[], off, len)` 回到底下那个流的，而 `write(byte[])`
自己就按 autoFlush 冲 —— 所以 java 写文字时是「autoFlush 开着就每一次都冲、关着就一次也不冲」。

改法：`OutputStreamWriter::FlushBuffer()`（把已收下的字符编成字节交给底下的流，不动那个流）
从 protected 挪到 public；`PrintStream` 新增 `HandOver()`：先 `FlushBuffer()`，再**只在
mAutoFlush 时** `mOut->Flush()`。四条写文字的路都改走它。`Close()` 里那一次仍是完整的
flush（关之前要把东西都交出去）。`System.out` 与 `System.err` 是 `autoFlush=true` 建起来的
（`System.cpp`），不受影响。

改前对照（同一台机器，新用例）：把 `PrintStream.cpp` 换成 HEAD 版重编 libcore，
`WhenAStreamThatIsToldToFlushItselfDoes` 26 行里 10 行红 —— autoFlush 关着的那几行期望
「一个字节都没到 sink」，改前答的是 `5`、`3`、`2,6,8` 这样（每一次 print 都穿过去了）。
改后 21/21。

**改了一条既有断言（已披露）**：`TextReachesTheStreamWithoutAnExplicitFlush` 的注释原文
明写这是「与 java 的一处不同」，并断言 `print("abc")` 之后 sink 里就有 3 个字节 ——
那正是这个缺陷的形状。用例改名为
`TextStaysInTheStreamItIsHandedToUntilThatOneIsFlushed` 并按 java 断言：print 之后 sink
是 0，`Flush()` 之后才是 3。

### 5.26 一个不在那里的数组或文本、以及一段不在它里头的部分，写的时候不拒绝（已修，三处）

java 的 `PrintWriter` 写字符数组是先**问那个数组自己要长度**的
（`write(buf, 0, buf.length)`），所以数组不在那里时它抛 `NullPointerException`；
写文本的一段时长度由 `String.getChars` 那一头验，不在文本里就抛
`StringIndexOutOfBoundsException`（字符数组那两参版本是 `IndexOutOfBoundsException`）。
两个都是 unchecked，一路穿出 `PrintWriter` —— 调用方拿到的是「被拒了」，不是「写好了」。

COMO 三处都不问：`Write(Array<Char>&, off, len)` 与 `Write(String, off, len)` 照直把东西
交给底下那个 writer，而底下那个 writer 对「不在那里」的文本取 `Substring(0,0)`、对长度 0
的那一段一个字符也不写，回答仍是 NOERROR —— 调用方问不出它什么都没写。
（早先这一路看上去是对的，只是因为 `StringBuffer::Append` 接到一个不在那里的文本时会写下
`null` 四个字符：`print(一个装了空文本的对象)` 因此交出过 `null`。那不是这一层写对的，
改完之后这条就成了被拒。）
`Println(Array<Char>)` 还把 `Print` 的回答丢了：数组不在那里时行尾那个分隔符照写，
于是「一行」留下了一半。

改法：两处写之前先问 —— 数组或文本不在那里答 `como::core::E_NULL_POINTER_EXCEPTION`；
`off` / `len` 有一头为负、起点落在长度之后、或者要的那段比剩下的长，答
`como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION`；一个字符都不写，也不记 trouble
（java 抛的是 unchecked，`trouble` 不设）。`Println(Array<Char>)` 现在把 `Print` 的回答
交回去 —— 被拒时连分隔符都不写。

改前对照（同一台机器，新用例）：把 `PrintWriter.cpp` 换成 HEAD 版重编 libcore，
`WhatIsRefusedRatherThanWritten` 14 行里 7 行红（期望
`NullPointerException` / `IndexOutOfBoundsException`，改前 ec=NOERROR）：写一个不在那里的
文本、写一个不在那里的字符数组、`print` 与 `println` 一个不在那里的字符数组、
`write("abcdef", 1, 9)`、`write("abcdef", -1, 2)`、`write("abcdef", 3, 20)`。改后 19/19。


### 5.27 算夏时制转换时刻的那张日期带着机器自己的时区（已修）

java 的 `SimpleTimeZone.getOffsets` 先要一张**没有时区**的日期
（`cal.newCalendarDate(TimeZone.NO_TIMEZONE)`，而 `NO_TIMEZONE` 就是 null），再把
「时刻 + rawOffset」填进去问它是哪一年；`getTransition` 就在这张日期上数第几个星期几，
最后 `cal.getTime(cdate)` 把这张日期换回毫秒 —— 因为日期上没有时区，`getTime` 里那句
`ms - zoneOffset` 减的是 0，换回来正是那一瞬的 UTC 毫秒。

COMO 这一句写的是 `cal->GetCalendarDate(date + mRawOffset, cdate)`，而 `ICalendarSystem` 上
**同时**有 `GetCalendarDate(Long, ICalendarDate*)`（往给定的那张日期里填）与
`GetCalendarDate(Long, AutoPtr<ICalendarDate>&&)`（另交一张新日期）。`cdate` 是 `AutoPtr`，
C++ 挑的是后面那个 —— 于是刚要来的那张没有时区的日期被丢掉，换回一张**机器默认时区**
（本机 Asia/Shanghai，+8h）的新日期，此后每次 `GetTime` 都减 28800000。

症状：带夏时制规则的区，两个转换时刻整体早了那台机器的时区偏移。US 那条规则
（`MAR,2,SUNDAY,2:00` / `NOV,1,SUNDAY,2:00`）在 2000-03-12 03:00Z 该答标准时
`-18000000`，COMO 答夏时制 `-14400000`；在 2000-11-05 03:00Z 该答夏时制，COMO 答标准时。
**换一台机器，错的量就跟着那个时区变 —— 默认时区恰好是 +00:00 时这个缺陷会被完全掩住。**

改法：把 `cdate.Get()` 交给那一句，走的就还是「往给定的日期里填」。

改前对照（同一台机器，新用例）：`WhatAZoneSaysAboutItselfAndAboutMoments` 22 行红 ——
六个带规则的区 × 两个转换时刻 ×（`getOffset(long)` 与 `inDaylightTime`），改后 8/8。
变异 12 组全部转红（含「两处边界一起改」那两组，见 §6.12）。
### 5.28 一个窗口把它底下那只手的回答丢掉，以及两端写反时答错了族（已修）

两处都在 `libcore/src/como/util/ArrayList.cpp`，是第三十三批那台
`java.util.ArrayList` 真值机（§6.14）的 4860 行逐条对照翻出来的。

**(a) `Sublist` 有三个方法把底下那只手的回答丢掉。** `GetIterator` 写的是
`GetListIterator(lit); it = std::move(lit); return NOERROR;` —— 底下拒绝的
时候（最常见的是「这窗口背后的表在它背后被改过」，走法因此答
`E_CONCURRENT_MODIFICATION_EXCEPTION`）`lit` 留在空，而这一句照样答
「办成了」，交回去的是一个没有的走法；用例紧接着问它 `HasNext` →
**整个进程段错误**（rc=139，没有 gtest 汇总行）。定位是在用例里逐行
`fprintf(stderr, ...)`，崩之前最后一行是
`spec=col:1,2,3;mk:0,2;a:9 ask=vstr`。同一文件的 `Sublist::Remove` 与
`Sublist::RemoveRange` **早就是 `FAIL_RETURN` 的写法**（ArrayList.cpp:939、
:957），`Add` / `AddAll` / `GetIterator` 三处没跟上 —— 「自己人不一致」是
找这一类洞最快的线索。改法：三处都 `FAIL_RETURN`。

**(b) `subList(from, to)` 起点晚于终点时答的是 IndexOutOfBoundsException。**
java 的 `ArrayList.subListRangeCheck` 分三句：前两句（`fromIndex < 0`、
`toIndex > size`）答 `IndexOutOfBoundsException`，第三句
`fromIndex > toIndex` 答 **`IllegalArgumentException`** —— `subList(0,-1)`
与 `subList(3,2)` 都落在这一支。COMO 的 `SubListRangeCheck` 把三句并成
一个 `if`，一律答 `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`。改法：拆成先后两句、
顺序照 java（先问两端有没有伸出去，再问起点是不是晚于终点）。

改前对照（同一台机器、同一个新用例）：(a) 是进程崩、没有汇总行；(b) 是
`mk:0,-1` 那一行期望 `!IllegalArgumentException` 而拿到
`!IndexOutOfBoundsException`。改后 34/34。变异 12 组全部转红（脚本
`/home/xilong/hd8t/tmp/mut33.py`），其中第 2 组守的就是 (a) 那一处；
`Add` / `AddAll` 那两处**没有单独的判据** —— 窗口自己先查过下标与改动
之后，底下那只手几乎不再有拒绝的理由，所以它们只是同一处毛病的收尾，
不宣称有判据。

**改了既有的一条断言（披露）**：`main.cpp` 的
`TestASubListIsAViewOfTheList` 原本断言 `SubList(3, 2, noView)` 答
`como::core::E_INDEX_OUT_OF_BOUNDS_EXCEPTION` —— 那正是 (b) 的形状，而
java 答的是 `IllegalArgumentException`。已改成
`E_ILLEGAL_ARGUMENT_EXCEPTION`，并在用例里写明为什么。

**另外四处同形状、本轮没有改（留档，见 §8.10）**：
`AbstractSequentialList::GetIterator`（AbstractSequentialList.cpp:129）、
`Collections::Reverse` 的两句 `GetListIterator`（Collections.cpp:62-63）、
`Collections::UnmodifiableList::ListIterator`（Collections.cpp:709）、
`HashSet::GetIterator`（HashSet.cpp:83）。

### 5.29 放进来的那一个被拒时这一批照答办成，以及空表上的空键（已修）

两处都是第三十四批那台 `java.util.TreeSet` 真值机（§6.15）的 5251 行翻出来的。

**(a) `AbstractCollection::AddAll` 丢掉 `Add` 的回答，并且读一个没人写过的
Boolean。** 原来写的是

        Boolean result;
        if (Add(e, &result), result) { ... }

逗号写法只留下 `Add` 的第二个效果，`Add` 说「不收」就被当成「收了但没改动」；
而 `result` 在 `Add` 失败时根本没人写，读到的是上一圈留下的那个值（第一圈
则是未初始化）。可见的后果在窗口上：java 的 `AbstractCollection.addAll` 也
是逐个 `add()` 走过去的，所以「往 `subSet(2,5)` 里 addAll 一个 3」是
`IllegalArgumentException`；而这里答 `false`、什么都不说，调用方以为 3 被
拒了，其实它连被问都没被问。改法（`AbstractCollection.cpp`）：

        Boolean result = false;
        FAIL_RETURN(Add(e, &result));

—— 放进来的那一个说什么，放进来的这一批就说什么。证据：
`col:1,2,3,4,5;mk:ss:2,5` 那一族 24 行，改前 expected
`!IllegalArgumentException` / got `false`；改后 5251 行全过。

**(b) 一只空表被问 `ceiling(null)` 答的是 NullPointerException。** 四个
`TreeMap::Get*Entry` 把 `KeyThatCanBeCompared` 放在走进去**之前**，于是连
「什么都没装」的表也先拒；而 Android 那份 `TreeMap.getCeilingEntry` 是在
**走的过程中**才 `compare()` 的 —— 表是空的时候循环一步都不走，
`compare()` 根本没被调用，答的是「没有」。同一个类里的 `Contains` 不接受
空键，但那是 Android 在 `getEntry` 里明写的一句
`if (key == null) throw new NullPointerException()`，与比较无关，所以空表上
`containsKey(null)` 两边**都**答 NPE（这一条因此不在差别里）。改法：把
`KeyThatCanBeCompared` 挪进循环 —— 被拒的是「比」这一件事，不是这一问。
证据（Android 那份 TreeMap 实测）：空表上 `ceilingKey(null)` /
`floorKey(null)` / `higherKey(null)` / `lowerKey(null)` 与四个 `*Entry` 全是
`~`；装了一个元素之后同一个调用全是 NPE，栈是
`compare(TreeMap.java:1323)` ← `getCeilingEntry(TreeMap.java:400)`。

**改了既有的 8 条断言（披露）**：`test/bug_hunting/nullprobe/main.cpp` 的
`TreeMapNullKey.LowerEntry` / `LowerKey` / `FloorEntry` / `FloorKey` /
`CeilingEntry` / `CeilingKey` / `HigherEntry` / `HigherKey` 八例断言「空表问
空键答 NPE」，而它们用的 `ANavigableMap()` 造的正是空表 —— 那八例上方那段
注释自己写的是「Each of these compares the key it was given against the keys
it holds」，空表恰恰一次都没比。改法不是把期望改成「不拒」，而是让它们问
一张**装了一个元素**的表（新增 `ANavigableMapHoldingOne()`），这样「空键被
拒」这条断言照旧成立，也与 Android 一致。改后 89/89。

变异 12 组全部转红（脚本 `/home/xilong/hd8t/tmp/mut34.py`），没有等价变异。

### 5.32 `AbstractMap` 自己那九个「走一遍」的地方跟着空表往下走（已修，2026-10-24）

§5.31 那个桩顺带把基类也照出来了：`AbstractMap` 的 `GetSize`、`ContainsKey`、
`ContainsValue`、`Get`、`Remove`、`PutAll`、`Clear`、`Equals`、`GetHashCode`、`ToString`
以及两个视图的 `GetIterator`，十处都是「拿到 `entrySet()` 就往下走」，交回空就解引用
空指针 —— java 在同样的情形答 `NullPointerException`。这一族里**回答被丢掉**的地方也
一并收了口（`GetEntrySet`/`GetIterator` 的码现在都交回去）。

改法：文件内加两个小助手

```cpp
static ECode EntrySetToWalk(IMap* m, AutoPtr<ISet>& entries)   // m 为空 → NPE；交回空 → NPE
static ECode IteratorToWalk(ISet* entries, AutoPtr<IIterator>& it)  // 交回空 → NPE
```

把那十处换成 `FAIL_RETURN(EntrySetToWalk(...))` / `FAIL_RETURN(IteratorToWalk(...))`，
一处也不留。

判据（`test/libcore/como/util/hashmap/main.cpp` 再加 1 例，62 → 63）：
`WhatTheBaseClassDoesWithAMapThatHandsOverNothing` 拿同一个桩问 `GetHashCode`、`ToString`、
`ContainsKey`、`ContainsValue`、`Get`、`Equals`（两边对数相同时才走一遍）、`Clear`，
改前是**段错误**（rc=139），改后八处一律 `E_NULL_POINTER_EXCEPTION`。
`PutAll` 与「对数不同的 `Equals`」两处**照旧答 NOERROR**：前者走的是被拿来的那张表的
`entrySet`（给的是空表），后者在比完了对数就返回 —— 这两条是写测试时自己先写错的
期望，记在这里免得后来人重犯。

变异 2 组：把 `EntrySetToWalk` 的交回空改成答 NOERROR → **段错误**（rc=-11，正是改前的
形状）；把 `IteratorToWalk` 的交回空改成答 NOERROR → **绿**，这一处**没有用例**：
要问到得再写一个「`entrySet()` 交得出一张空表、但那表 `GetIterator` 答空」的 `ISet` 桩，
本轮没写，按「防着」留着，如实记在这里。

### 5.33 集合那一族也照 §5.32 收了口（已修，2026-10-24）

同一族：`AbstractCollection`（九个走法：`Contains`、两个 `ToArray`、`Remove`、
`ContainsAll`、`AddAll`、`RemoveAll`、`RetainAll`、`Clear`）、`AbstractSet`
（`GetHashCode`、`RemoveAll` 两处）、`AbstractList`（`AddAll`），拿到迭代器就往下走，
交回空就解引用空指针 —— java 在同样的情形答 `NullPointerException`。改法同 §5.32：
每个文件一个文件内的 `IteratorToWalk(ICollection* c, AutoPtr<IIterator>& it)`（同文件
各自一份、匿名 namespace，不会互相撞名），把那一处回答收起来并判空。

判据（`test/libcore/como/util/collections/main.cpp` 新增 1 例）：`SetWithoutAnIterator`
（`GetIterator` 答空、`GetSize` 答 1）被问 `Contains`（有值/`nullptr` 各一次）、`ToArray`、
`Remove`、`Clear`、`ContainsAll`、`AddAll`、`RemoveAll`、`RetainAll`、`GetHashCode` ——
改前**段错误**（rc=139），改后九处一律 `E_NULL_POINTER_EXCEPTION`。
变异 2 组全红（`/home/xilong/hd8t/tmp/mut75.py`）：`AbstractCollection` 与 `AbstractSet`
各自把「交回空」改回答 NOERROR，两条都变成段错误（rc=-11）。

**`AbstractList::AddAll` 那一处没有用例**：要问到得有一个真的从 `AbstractList` 派生的
`IList`（`CArrayList` 是自己实现 `IList` 的，不经过这里），本轮没造，按同一形状改、如实记着。

**还有一处同一族、同样没有用例的**：`TreeMap::AddAllForTreeSet`（`TreeSet::AddAll` 在
「拿来的也是一个同比较器的 `ISortedSet`」时走它）把 `GetSize` 与 `GetIterator` 的回答都丢掉，
交回空就交给 `BuildFromSorted` 去走。已按同一形状加上判空（答 `E_NULL_POINTER_EXCEPTION`），
**没有用例**：要问到得手写一个 `ISortedSet` 桩（除了菱形，还要 `Comparator` 与对方相等、
`GetSize` 答非零、`GetIterator` 答空），本轮没造。

**其余约二十处「丢掉 `GetIterator` 的回答」都是走自己的表**（`TreeMap` 自己的 EntrySet、
`Hashtable` 自己的 entries、`Locale` 自己的 `HashSet`、`AttributedString` 自己的 map），
外部输入进不来，除到自身实现坏掉之外问不到，没有跟着改。

**同一轮还修了 `Collections::UnmodifiableCollection::GetIterator`**：它把一个
**调用方给的**集合的迭代器包进自己的 `_Iterator`，交回空那一支没有判 ——
`CreateUnmodifiableSet(这样的集合)` 之后问迭代器，改前答 NOERROR 并把 `nullptr` 包进去
（用它就崩），改后答 `E_NULL_POINTER_EXCEPTION`。断言加在同一例里；变异一组（把判空改回
NOERROR）转红（`/home/xilong/hd8t/tmp/mut76.py`）。`UnmodifiableSet`/`List`/`Map` 都走
这一个方法，一处修全族。

**两处踩到的坑**：
1. 从 `AbstractSet` 派生的桩会撞上**菱形**：`AbstractCollection` 与 `ISet` 各带一份
   `ICollection`，`Contains` 在两边各有一个虚槽，编译器把「`ISet::Contains` 仍是纯虚」
   报出来。桩里显式写一句 `ECode Contains(...) override { return AbstractCollection::Contains(...); }`
   就够了（`GetSize`/`GetIterator` 一并显式写）。
2. `walked->AddAll(walked, &changed)` 这种「把 `AutoPtr<ISet>` 交给要 `ICollection*` 的
   形参」编不过，要 `(ICollection*)walked.Get()` —— `AutoPtr` 的用户转换只走到 `ISet*`
   为止。

### 5.46 `floorDiv` / `floorMod` 把乘积原样写出来，在类型边上是有符号溢出（已修，2026-10-28）

java 的这两问都是这么写的（`Math.java`）：

```java
long r = x / y;
if ((x ^ y) < 0 && (r * y != x)) r--;      // floorDiv
return x - floorDiv(x, y) * y;             // floorMod
```

本库逐字照抄，**答案一直是对的**，因为 C++ 的有符号溢出在这台机器上按补码回绕，回绕之后
正好是 java 的答案。问题在于「回绕」这件事在 C++ 里是**未定义行为**：编译器有权当它没有发生，
也有权据此推出一条根本不成立的边界。fuzz 不到、断言也看不见 —— 它是**跑 sanitizer 才现形**的：

```
libcore/inc/como/core/Math.h:754:31: runtime error: signed integer overflow: -2 * -1073741824 cannot be represented in type 'int'
libcore/inc/como/core/Math.h:754:33: runtime error: signed integer overflow: 2147483647 - -2147483648 cannot be represented in type 'int'
libcore/inc/como/core/Math.h:765:31: runtime error: signed integer overflow: -2 * -4611686018427387904 cannot be represented in type 'long long int'
libcore/inc/como/core/Math.h:765:33: runtime error: signed integer overflow: 9223372036854775807 - -9223372036854775808 cannot be represented in type 'long long int'
```

四条来自同一个新用例 `TheWholeNumberDivisionsAtTheEdgesOfTheType`（`floorDiv`/`floorMod` 在
`INT_MAX` 与 `LONG_MAX` 上、除数为 `-2`；以及最小整数除 `-1`）。这几个答案 java 都是定的
（`floorDiv(2147483647, -2) = -1073741824`、`floorMod(2147483647, -2) = -1`、
`floorDiv(Long.MAX_VALUE, -2) = -4611686018427387904`、两个最小整数除 `-1` 就是它自己 / 0），
所以**判据不是「答案变了」，而是「答案不变、报告没了」**。

改法两处，都是把「乘积」换成不必算出乘积的问法：

- `FloorDiv`：`r * y != x` 改成 `x % y != 0`（截断除法下 `x = r * y + rem`，两者问的是同一件事，
  而余数永远在类型内）；
- `FloorMod`：`x - FloorDiv(x, y) * y` 改成「先取余数，余数与除数异号时再加一个除数」
  （`floorMod` 的定义本身，全程不越界；最小整数除 `-1` 那一条仍单独答 0，因为那里的
  `%` 自己就是未定义的）。

改后 aubsan 树同一个用例：**只剩 `external/fdlibm/src/s_rint.c:60` 那一条**（第三方代码里
`1 << 31`，既有，不在本库）。release 树 `testMath` **23/23**（21 → 22 → 23：这一轮加了
两个用例，`nextUp/nextDown/nextAfter(float, double)` 一条、这一条）。

**教训**：凡是从 java 逐字抄来的 `r * y`、`x - q * y` 这类写法，都要问一句「这个中间结果装得下吗」。
`r * y` 在 `long` 上尤其危险（它约等于 `x`，而 `x` 本来就在类型的边上）。

### 5.45 `ByteArrayOutputStream.toString(charset)` 先解了一遍 UTF-8，再按字符集读（已修，2026-10-27）

§5.44 末尾记下「`BA106` 那三行放回表里仍红、答案为空」。这一批顺着看，根因在字节流这一侧：

```cpp
return StringUtils::ToString(String(mBuf, 0, mCount), charsetName, desc);
```

`String(mBuf, 0, mCount)` **已经把字节按 UTF-8 解成字符了** —— `e4 b8 ad` 变成 U+4E2D 一个
字符；交给 `StringUtils` 之后，那边再把字符截成字节（`U+4E2D & 0xff = 0x2D`），读出来正是
一个 `-`。**两次解码，中间把原始字节丢了一次。**

改法：在这一层直接按字节读，不经过「先变成文本」：

```cpp
Charset::ForNameUEE(charsetName, charset);
StringFactory::NewStringFromBytes(mBuf, 0, mCount, charset, &desc);
```

判据是 `BA106` 那张表：三行放回去，**改后 27 行逐条相同**（改前那三行答 `-` 或答空），
原有 24 行不受影响。

变异 2 组全部转红（`/home/xilong/tmp/mut_125.py`）：不看你说的字符集（一律按 ascii 读）、
写出去的最后那个字节不交给解码。

**教训**：`String(Array<Byte>, off, len)` 是**解码**，不是「把字节塞进字符」。凡是要拿原始
字节的地方，都得从字节数组本身取，不能从已经解成文本的 `String` 里再取。

### 5.44 `StringUtils::ToString` 的字符集那一条从桩变成了实现（2026-10-27）

`StringUtils::ToString(str, charsetName, decodedStr)` 原来只有一句
`return E_UNSUPPORTED_OPERATION_EXCEPTION;` —— 一处**空实现**，不是「还没轮到」。这一批把它
做出来：按名字取字符集（`Charset::ForNameUEE`）、把入参里「一个字符一个字节」还原成字节
数组、交给 `StringFactory::NewStringFromBytes`。

三条规矩照 java，**判据不是从实现倒推的**，而是从 `BA106` 那批的 java 真值里搬过来的：

| 输入 | 按 | java 答 | 本库改后 |
|---|---|---|---|
| `e4 b8 ad` | `utf-8` | U+4E2D（一个字符） | 同 |
| `e4 b8 ad` | `ascii` | 三个 U+FFFD | 同 |
| 任意 | 不存在的名字 | `UnsupportedEncodingException` | `E_UNSUPPORTED_ENCODING_EXCEPTION` |

这三条落在 `testStringUtils`（15 → 16 例，`ReadsBytesAsTextInANamedCharset`）。

**一处没做到底，如实记**：`ByteArrayOutputStream::ToString(charset)` 走的是另一条路 —— 它
自己把缓冲交给这个方法。把 `BA106` 那三行「带字符集」放回表里**仍然红**：第三列答的是空而
不是文本，说明那一条链上还有一处没接好（多半在
`ByteArrayOutputStream::ToString(const String&, String&)` 里，或它构造出的那个
`String(mBuf, 0, mCount)` 上）。这一批没继续追（那是字节流那一侧的事），`BA106` 因此维持
原样、三行仍在表外，留给下一批从这里顺着看。

**这一批的做法值得留一份**：本轮三十多批都是「先取 java 真值，再看实现」，这一批反过来 ——
从一个已知的空实现出发，**用别处已经验过的 java 真值当判据**去验它。判据仍然是 java 的，
只是来源不是新探针。

### 5.43 StringReader 关掉之后还有三扇门没关（已修，2026-10-27）

补 StringReader 那张 23 段跑动的表时撞出来的。java 的 `StringReader` 在 `close()` 之后
**每一扇门都关**：`read`、`ready`、`reset`、`mark`、`skip` 都先过 `ensureOpen()`，答
`IOException("Stream closed")`。本库只有 `Read` 与 `Skip` 过了 `EnsureOpen()`：

```
c;rd      java !IOException     本库 0（说还没就绪）
c;c;rs    java !IOException     本库 -（照样复位成功）
c;mk:1    java !IOException     本库 -（照样记下标记）
```

**「关掉」这件事只要有一处漏了就等于没关**：调用方以为自己在问一条死流，却拿到答案。
这一类缺陷在第六十六、六十七批（BufferedInputStream 关掉之后再写、FloatingDecimal 的例外值）
已经各出现过一次，都是「自己人里有的查了、有的没查」。

顺带一处：`mark(-1)` 在 java 里是 `IllegalArgumentException`（先看读者关没关，再看限额的
正负），本库原来照收。两处一并补上：`IsReady`/`Reset`/`Mark` 各加 `FAIL_RETURN(EnsureOpen())`，
`Mark` 再加负限额的拒绝。

判据是这一批新加的 23 段表：改前三段红（`c;rd`、`c;c;rs`、`c;mk:1`），另加 `mk:-1;r` 一行。

### 5.42 MathContext 的 toString 把舍入模式印成数字（已修，2026-10-27）

补 MathContext 那张 28 行表时撞出来的：凡是能造出来的行，第三列（`toString`）都不同。

```
java   precision=9 roundingMode=HALF_UP
本库   precision=9 roundingMode=4
```

不是「两种写法都对」那种差别：java 的 `MathContext(String)` **只收它自己 `toString`
印出来的那个形**（`precision=N roundingMode=X`，模式必须是**名字**），所以本库印数字之后
在 java 那边读不回来 —— 一个本该往返回来的圈断了，而 `MathContext` 的文本形存在的意义
就是这一来一回。

改法：`MathContext::ToString` 改用枚举的名字（文件内新增 `NameOfTheRoundingMode`，
八个名字照 java 的 `RoundingMode`；认不出的值退回数字，防御用）。

**既有那条用例把错误行为写成了期望**：`MathContextTest.ToString` 原来断言
`precision=7 roundingMode=6` 之类，一并改成 `precision=7 roundingMode=HALF_EVEN`。
这是本批唯一动到既有断言的地方。

**一处不进口径的说明**：`hashCode` 没进表。java 的 `MathContext.hashCode()` 是
`precision + roundingMode.hashCode() * 59`，而枚举常量的 `hashCode()` 是**身份哈希** ——
本机连着两次跑碰巧同值，但那取决于 JVM 里对象的身份，换台机器或换次启动就可能变，
写进表里不成立。

### 5.41 Byte 的比较也答差值（已修，2026-10-27）

§5.40 把 Short 改掉时记下「`Byte.compare` 与 `Character.compare` 是同一个形状，但它们
各自还没有表，先不改」。这一批给 Byte 配了表，于是带着判据把它一并改掉。

改前对照是这一批最干净的一次：57 行里只有 24 个值那一段的**第 4 列**（compare）不同 ——

```
Byte.compare((byte)2, (byte)0)     java 答 2   本库答 1
Byte.compare((byte)-2, (byte)0)    java 答 -2  本库答 -1
Byte.compare((byte)-128, (byte)0)  java 答 -128 本库答 -1
```

改法同 Short：`CByte::Compare` 改成 `(Integer)value - (Integer)anotherValue`，
`core/ByteClass.cdl` 里那句「otherwise -1 or 1」改成「answer the difference itself」。
既有 `TestByteCompareAndHashCode` 只问差为 ±1 的对，改前改后都是绿的。

`Character.compare` 仍在 §8 第 15 条里等着它自己那张表。

### 5.40 Short 的比较答的是符号，java 答的是差值（已修，2026-10-27）

补 Short 那张真值表时撞出来的。`Short.compare` 在 java 里是

```java
public static int compare(short x, short y) { return x - y; }   // 差值本身
```

`Byte.compare` 与 `Character.compare` 同样；只有 `Integer.compare` 与 `Long.compare`
才是 `(x < y) ? -1 : ((x == y) ? 0 : 1)`。本库四者一律 -1/0/1，于是

```
Short.compare((short)2, (short)0)      java 答 2      本库答 1
Short.compare((short)-32768, (short)0) java 答 -32768 本库答 -1
```

把答案当**距离**用的调用方能看出来（`if (compare(a,b) > 5)` 之类）。

改法：`CShort::Compare` 改成 `(Integer)value - (Integer)anotherValue`；
`core/ShortClass.cdl` 那句「otherwise -1 or 1 to say which of them is the lesser」也一起改成
「answer the difference itself: this - anotherValue」，并写明这不是 Integer/Long 的写法。

**既有用例为什么一直绿**：`TestShortCompareAndHashCode` 只问了三对差为 ±1 的值
（(1,2)、(2,1)、(2,2)），两种写法在那三对上同值。判据是这一批新加的那张 57 行真值表。

`Byte.compare` 与 `Character.compare` 是同一个形状，**这一批没有改**（它们各自还没有表，
改了没有判据）—— 记在 §8 第 15 条，等它们各自的批次带上表再改。

### 5.39 只读单子：问一个不存在的窗口答「办成了」，问它的走法一律被拒（已修，2026-10-26）

`Collections.unmodifiableList(...)` 交出的那张单子上有两处，都与「把底下那个的回答丢了」同族：

1. **问一个不存在的窗口**（`subList(2,1)`、`subList(-1,2)`、`subList(0,9)`）：
   `UnmodifiableList::SubList` 与 `UnmodifiableRandomAccessList::SubList` 都是
   `mList->SubList(...); subList = new Unmodifiable...List(sub); return NOERROR;` —— 底下拒绝时
   `sub` 留在空，于是**答 NOERROR 并把「空」包成一张只读窗口交出去**。改前实测：`subList(2,1)`
   答 NOERROR，接着问这张窗口的大小就**段错误**（`mList` 是空指针）。java 答 IllegalArgumentException /
   IndexOutOfBoundsException，不会有窗口。改法：`FAIL_RETURN(mList->SubList(...))`。

2. **问它的 listIterator 一律被拒**：`UnmodifiableList::GetListIterator(index, it)` 开头有一句
   `VALIDATE_NOT_NULL(it)`，而 `it` 是 `AutoPtr<IListIterator>&`（出参引用，进来时里面本来就是空）——
   那句问的是「这个 AutoPtr 里有没有指针」，于是**每一次调用都答 E_POINTER_NULL_EXCEPTION**，
   只读单子的 listIterator 从来没能造出来过。那句对出参引用不适用，删掉即可。

这两处是同一次真值表跑出来的：第一版表里 20 行，`sub:2,1` 那几行与被包成空窗口之后的一问直接
把进程带走（rc=139，崩溃前的最后一行是 `STEP lin` / `STEP ssz`），改成「造不出窗口就交出拒绝」之后
才轮到断言说话。

变异九组全部非绿（`/home/xilong/hd8t/tmp/mut_uc.py`，八组转红、一组段错误）：两处 SubList 各改回
「丢掉回答」、`VALIDATE_NOT_NULL(it)` 加回去、走法的 Remove / Set / Add 各自放行、`Set` / `Get` 直通
底下的单子、`Clear` 直通。**其中「UnmodifiableList::SubList 丢掉回答」第一次是绿的** —— 表里只用
`ArrayList` 造单子，它带 IRandomAccess，于是包出来的是 `UnmodifiableRandomAccessList`，那个重载
根本没走到；补了七行用 `LinkedList` 造的单子（不带随机访问）之后转红。**变异不转红先想「这一处走到了没有」，
与第五十九、六十、六十一、六十七批那条同一个形状，这已经是第五次。**

### 5.38 `Arrays.asList` 的那张单子：删不掉的东西说删掉了，清空答「办成了」（已修，2026-10-26）

`Arrays::AsList` 交出的是一张定长单子（java 的 `Arrays$ArrayList`）：`set` 写穿到数组上，
`add`/`remove`/`clear` 一律 UnsupportedOperationException。这一边四处答错了：

| 问的是什么 | java | 这一边改前 |
|---|---|---|
| `remove(2)` | UOE | **答 true**，一个都没删（数组仍是 1.2.3） |
| `clear()` | UOE | **答 NOERROR**，什么都没删 |
| `iterator().remove()`（先 next 过） | UOE | **答 ConcurrentModificationException** |
| `iterator().remove()`（还没 next） | UOE | 答 IllegalStateException |
| `subList(2, 1)` | IllegalArgumentException | 答 IndexOutOfBoundsException |

四处根子都在「丢掉底下那个的回答」：

1. `AbstractCollection::Remove` 里两个循环都是 `it->Remove(); *changed = true; return NOERROR;` ——
   走法拒绝的时候照样答「删掉了」。改成 `FAIL_RETURN(it->Remove())`，只有真删掉了才答 changed；
2. `AbstractList::Clear` 是 `RemoveRange(0, size); return NOERROR;` —— 改成把 RemoveRange 的回答交回去
   （`AbstractList::RemoveRange` 自己也在丢 `it->Remove()` 的回答，一并改成 FAIL_RETURN）；
3. `AbstractList::Itr::Remove` 把 `mOwner->Remove(mLastRet)` 的**任何**失败都翻成 CME。java 只翻一种：
   `IndexOutOfBoundsException`（那是「单子在走法背后被改过」的记号），别的原样交出去 —— 定长单子给的
   UOE 因此被吞成了 CME。改成只翻 E_INDEX_OUT_OF_BOUNDS / E_ARRAY_INDEX_OUT_OF_BOUNDS；
4. `AbstractList::Sublist` 把「起点在终点之后」也答成 IndexOutOfBoundsException，java 是 IAE
   （与第三十三批 ArrayList 那一处同一个形状，那边改过，这一处没跟上）。

还补了一处不是「丢回答」的：定长单子的走法在 java 里是**自己的**一个类（`Arrays$ArrayItr`），
`remove()` 无论走没走过都答 UOE；这一边用的是 `AbstractList::Itr`（先答 ISE）。于是 `ArraysArrayList`
自己也给了一个走法（`ArraysArrayIterator`：交元素、`Remove` 一律 UOE）。

改前对照：新加的 20 行规格里 5 行红（正是上表那五处），改后 20/20。

**一个会反复踩的坑（这次差点把它当成修好了）**：`FAIL_RETURN(ec)` 里的宏是
`do { ECode ec = expr; if (FAILED(ec)) return ec; } while (0)` —— **它自己声明一个叫 `ec` 的变量**。
把手上这个变量原样交给它（`FAIL_RETURN(ec)`）时，那个初始化式指的就是**新声明的这个还没赋值的** `ec`，
于是它读了一个没有意义的值、什么也不返回，函数顺着成功那条路走到底。表现是「改完照样答 NOERROR」，
而源码看上去完全正确。改成 `if (FAILED(ec)) { return ec; }` 才对。

变异九组，八组转红（`/home/xilong/hd8t/tmp/mut_asl.py`）：四处「丢回答」各改回去、Itr::Remove 又一律翻成
CME、`FAIL_RETURN(ec)` 那一句摘掉、窗口两端写反又答回 IOOBE、`ArraysArrayList` 用回 `AbstractList` 的走法、
新走法的 remove 答成功。**绿的那一组是 `AbstractCollection::Clear`** —— 单子的 `Clear` 走的是
`AbstractList::Clear`，所以这一处在本轮的表里问不到；它按 java 的契约改了（集合的 clear 就是逐个
`it.remove()`，拒绝就交出去），但没有判据，如实记在这里。

### 5.37 一个不是正数的长度被 `checkFromIndexSize` 收下了（已修，2026-10-26）

`Objects::CheckFromIndexSize(fromIndex, size, length)` 原来照这样一个式子拒：

```
(fromIndex < 0) || (size < 0) ||
    (((length - size) < fromIndex) && ((length - fromIndex) < size))
```

java 的式子是 `(length | fromIndex | size) < 0 || size > length - fromIndex`。两者的区别只在两处减法会
回绕的时候露出来：`length = Integer.MIN_VALUE`、`fromIndex = 1`、`size = 0` 时，`length - fromIndex`
回绕成 `Integer.MAX_VALUE`，于是第二个合取项答假，整个式子答假 —— **一个根本没有的长度被收下了**，
还答出 `fromIndex`。实测 java 与这一边（改前）：

```
Objects.checkFromIndexSize(1, 0, Integer.MIN_VALUE)   java: IndexOutOfBoundsException
                                                      这一边改前: 答 NOERROR，结果是 1
```

改法照 java 的式子写：先看三个各自是不是负数（`length` 也单独看），再问 `size > length - fromIndex`；
两个都不为负时那个减法不会再回绕。

顺带两件事，都是这一批才发现的：**`Objects.cpp` 从来没被编进 libcore**（`como_util` 的源码表里没有它，
`libcore.so` 里也就没有这个类），以及**它没有 `COM_PUBLIC`**（即便编进去，release 树也导不出来）。
两件都补上了，`Objects.h` 也加进了部署头文件的那张表。改前对照：新加的 `testObjects` 两条用例都红，
真值表里红的正是 `cfs:1,0,-2147483648` 那一行。

变异十四组，全部转红（`/home/xilong/hd8t/tmp/mut_obj.py`）：把式子换回旧的那一个、不再单独看 `length`、
`checkIndex` 的边界从 `>=` 改成 `>`、`checkFromToIndex` 不再看 `toIndex > length`、`from > to` 改成
`from >= to`、`equals` 退化成「同一个指针」、深度相等只比长度不看元素、不再看两个数组是否一样长、
两个数哈希时第二个不参与、把「没有」的哈希答成 1、`toString` 对「没有」答空串、`toString(o, d)` 不理 d、
比较器为空也照调（段错误）、`requireNonNull(o, message)` 不拒。

### 5.39 无参造出来的 BitSet 一个字的位置都没有（已修，2026-10-27）

补 BitSet 那张 34 段跑动的真值表时撞出来的。java 的无参造法是

```java
public BitSet() {
    initWords(BITS_PER_WORD);   // 先给一个字的位置
    sizeIsSticky = false;      // 但随时可以长大
}
```

于是 `new BitSet().size()` 答 **64**，`new BitSet().set(0, size())` 会把 0..63 都设上。
本库的 `BitSet::Constructor()` 只写了两句：

```c
mWordsInUse = 0;
mSizeIsSticky = false;
```

`mWords` 一个字都不留，而 `Size()` 是 `mWords.GetLength() * 64` —— 于是答 0，
「全设」一个都不设。真值表里红的就是那两段（`n;size;…` 与 `n;s;…`）。

改法：照 java 补一句 `InitWords(BITS_PER_WORD)`（`mSizeIsSticky` 仍是 false）。
注意 `new BitSet(0)` 与无参不是一回事：前者是「零个字的位置」，`size()` 答 0 是对的，
本库的 `Constructor(nbits)` 本来就对。

变异 9 组全部转红（`/home/xilong/tmp/mut_95.py`），其中一组就是把这次修复改回去。
**一组第一版写错了**：往 `Intersects` 的 `return NOERROR;` 前面塞 `result = true;` 是绿的
—— 那一处 `return` 紧跟在 `result = true;` 之后，等于什么都没改；改成「进门就答真」
立刻红。**变异锚点落在「本来就这么写」的位置上，不转红是自然的。**

### 5.38 装箱的窄化用了 C++ 的强转（已修，2026-10-27）

补 `CDouble` / `CFloat` 的真值表时撞出来的。四个窄化方法都是直接强转：

```c
// libcore/src/como/core/CDouble.cpp
ECode CDouble::IntegerValue(Integer& value)
{
    value = static_cast<Integer>(mValue);   // 装不下时 C++ 不保证任何结果
}
ECode CDouble::ShortValue(Short& value)
{
    value = mValue;                         // 连 static_cast 都省了
}
```

实测（x86）：`1.797e308` 与 `Infinity` 的 `intValue` 答 `-2147483648`、`longValue` 答
`-9223372036854775808`、`byteValue`/`shortValue` 答 0；`NaN` 也一样。java 的规矩在
JLS 5.1.3：**不是数的答 0，装不下的答该种数的 MAX / MIN**，其余向零取整；而
`byte` / `short` 是**先按 int 转换再截断**，所以 `(byte)1.797e308` 是 `-1`（`int` 饱和到
`0x7fffffff` 再截断出一个 `0xff`），不是 0。真值表里红的正是 7 行：`1.797e308`、
`Infinity`、`-Infinity`、三种 `NaN`、`2^53`、`2^53+2`。

改法：两个文件各加一对文件内 helper `NarrowToInteger94` / `NarrowToLong94`（NaN → 0、
两端饱和、其余强转），`ByteValue`/`ShortValue` 走整数那一个再截断。float 那一份同理
（float 先提到 double 再判，值不丢）。

变异 10 组全部转红（`/home/xilong/tmp/mut_94.py`）。**一组是等价变异**：把 int 的
**下界**那一句摘掉在本机看不出差别 —— x86 的 `cvttsd2si` 对负数越界本来就给 `MIN`，
与 java 的饱和同值。这一句留着是因为别的机器上不保证（与第六十三、六十四批
「无符号相加改有符号」那组同一个道理）。

### 5.37 例外值的两问答了「办成了」却一个字都没写（已修，2026-10-27）

补 `FloatingDecimal` 的「写出去的数字面」那张真值表时撞出来的。对正负无穷与 `NaN`
（这一类叫 exceptional，没有任何数字可言）：

```c
// libcore/src/como/misc/FloatingDecimal.cpp，ExceptionalBinaryToASCIIBuffer
ECode ...::DigitsRoundedUp(Boolean& roundedUp)
{
    Logger::E("FloatingDecimal", "Exceptional value is not rounded");
    return NOERROR;          // roundedUp 一个字都没写
}
```

`DecimalDigitsExact` 一模一样。调用方拿到的是**它自己那个变量的残留值**，而回答是「办成了」。
java 四个问法在这里一律抛 `IllegalArgumentException`（`getDigits` 那句原文是
`Exceptional value does not have digits`），而同一个类里读同一批数字的
`GetDecimalExponent` 与 `GetDigits` 早就是拒绝的 —— **自己人不一致**又一次是最快的线索。

改法：两处答 `E_ILLEGAL_ARGUMENT_EXCEPTION`（日志留着，与另外两问同形）。

`IFloatingDecimal.cdl` 里这四问的契约文字原来都写着「Always answers NOERROR」，
与实现（前两问拒绝）和 java（四问都拒绝）都不符，一并改成

```
 * Returns E_ILLEGAL_ARGUMENT_EXCEPTION when this number is one of the
 * exceptional ones, which have no figures to ask about.
```

只动注释，元数据逐字节不变（生成物无需比对）。

改前对照：真值表里红的正是三行 —— `Infinity`、`-Infinity`、`NaN`，且只有最后两列不同
（`…|1|0|0|1|1|**1**|**1**` 对 java 的 `…|1|0|0|1|1|**!IllegalArgumentException**|**!IllegalArgumentException**`）。
改后 483 行逐条相同。

九组变异全部转红（`/home/xilong/hd8t/tmp/mut_fd93.py`），没有等价变异，其中两组就是
把这次的修复改回去。**一处变异第一版写错了**：`IsExceptional` 改成
`(mNDigits == 0)` 是绿的 —— 非例外值的 `mNDigits` 恒不小于 1，那个式子在它们身上恒假，
与被改掉的 `false` 同义；改成 `true` 立刻红。**变异不转红先看「改出来的东西在这一族
输入上到底能不能取到那个值」。**

### 5.36 一个空 deque 把它自己加进来，被拒了（已修，2026-10-26）

`ArrayDeque::AddAll(c)` 对「容器就是它自己」另走一支：先把它装的抄一份，再逐个放到尾上，最后答
`E_CONCURRENT_MODIFICATION_EXCEPTION` —— java 17 确实是这么答的，抄出来的那份在放的过程中被它自己的
改动作废，`next()` 抛出 `ConcurrentModificationException`，而放进去的东西**留在了里面**（[1,2,3] 变成
[1,2,3,1,2,3]）。

错的是**空的那一支**：一份空的抄本一步也走不到，也就永远看不到那个改动。实测 java：

```
new ArrayDeque<>().addAll(self)               -> false, size 0, 不抛
new ArrayDeque<>(List.of(1)).addAll(self)     -> CME,  size 2, [1, 1]
```

改法：自己加自己时先看 `0 == mSize`，是就答 `NOERROR` 且 `changed` 为假，什么都不放。其余照旧。
改前对照：把这一处换回 HEAD 重编 libcore，新加的两条用例（`AnEmptyDequeThatTakesItselfInIsToldNothingChanged`
与真值表）都红，真值表里红的正是那两行（`n;aas;…` 与 `n;al:1;cl;aas;…`）。

十二组变异全部转红（`/home/xilong/hd8t/tmp/mut_adq.py`）：把这一处的空判断摘掉、SlotOf 的掩码少一位、
TakeOutLast 读 `mSize` 而不是 `mSize - 1`、AddFirst 的 head 反着走、RemoveAt 的近距离搬移少搬一格、
WhereIs 不再分方向、contains(null) 答真、Clear 不记改动、降序走法记的位置算错、扩容后不把 head 归零、
空着也照取、按值删什么都不删。**没有等价变异。**

### 5.35 `Class::GetCanonicalName` 交的还是短名字（已修，2026-10-25）

补 `CClass` 的用例时撞出来的：`new CClass()` 造的空类对象拿 `ForName(canonicalName)` 去查
自己在元数据里描述的那个 coclass，结果

```
GetName(CString coclass)        = "CString"
GetCanonicalName(...)           = "CString"      ← 与 GetName 一字不差
ForName("CString")              = E_ILLEGAL_ARGUMENT_EXCEPTION (0x8000000b)
ForName("como::core::CString")  = 成功
```

`GetCanonicalName` 的实现就是 `name = mName;` —— 与 `GetName` 同一句，**没有带上命名空间**。
java 的 `getCanonicalName()` 是**完全限定**名（`java.lang.Integer`），而本库 `ForName` 收的
正是完全限定名，所以「类答出的名字查不回这个类」。

改法：`mNamespace` 非空时答 `mNamespace + "::" + mName`，否则答 `mName`（内建类型与数组类型
没有命名空间，名字不变）。全树没有别处调用 `GetCanonicalName`（`grep` 过），改动面只有这一处。

判据：`testClass` 里 `TestANameIsWhatAnswersAndWhatIsLookedUp`（`GetCanonicalName` 必须等于
`como::core::CString`、`ForName(它)` 查回同一个类、不认识的名字被拒）；变异把实现改回
`name = mName;` 立刻红（`/home/xilong/hd8t/tmp/mut80.py`）。

**改`GetName` 还是改 `GetCanonicalName`**：`GetName` 答短名是**本库既定的约定**（元数据
`IMetaCoclass::GetName` 也答 "CClass"，既有 7 个用例与元数据用例都这么断言），所以保留；
错的是 `GetCanonicalName` 抄了 `GetName` 的那一句。`IClass.cdl` 里 `GetName` 的注释写着
「the full CDL name of a coclass」—— **那句话与实现不符**，一处纯注释的错，留给下次动 cdl
时顺手改（改它要重生成整个 libcore 的元数据，本轮没为一句注释付这个代价）。

### 5.34 `IOs::Readlink` 收「没有文本」的路径时把进程带走（已修，2026-10-25）

`testBugHuntLibcoreArgs`（把 libcore 每个方法都拿「调用方没法被拦住不给的东西」问一遍、
每次调用在子进程里跑）在 aubsan 树上报 4 处不答，其中一处是

```
FAULT COs IOs::Readlink argument 0 (String) given no text at all: left the process
```

栈（ASan）：`Linux::Readlink` → `__interceptor_readlink` → libc 里对路径做 `strlen` 时读到 0。
`Linux::Readlink` 直接把 `path.string()` 交给 `readlink(2)`，**没有判空**。release 树上看不出来
（glibc 对空路径答 `EFAULT`，只算「回答了」），ASan 的拦截器自己先 `strlen` 就崩了。

改法：进门判 `path.IsNull()`，答 `E_POINTER_NULL_EXCEPTION`（与同文件 `getpwnam` 那条同一
写法）。改后 `LIBCOREARGS_ONLY=COs` 在**两棵树**都是 1176 次调用 0 处不答；改前 aubsan 是 1 处。

**同一族一并收了（2026-10-25 当晚）**：`Linux.cpp` 里另外 20 个「自己读名字」的函数也
加了判空 —— `Access`、`Chmod`、`Chown`、`Lchown`、`Link`、`Rename`、`Symlink`（这两个名字都判）、
`Lstat`、`Stat`、`StatVfs`、`Mkdir`、`Mkfifo`、`Remove`、`Open`、`Realpath`、`Unlink`、
`Listxattr`、`Getxattr`、`Setxattr`、`Removexattr`（后三个 `path` 与 `name` 都判），
一律答 `E_POINTER_NULL_EXCEPTION`。它们本来不会崩（glibc 答 `EFAULT`），改的是「回答了但没有
拒绝」与 java 的 `NullPointerException` 之间的差别。

**故意没判的（这些参数在 java 里本来就可以是「没有」）**：`Pisces_Getaddrinfo` 的
`node`/`service`（null 是回环）、`IoctlInetAddress`/`IoctlMTU` 的 `interfaceName`（null 是任意
接口）、`Inet_pton` 的 `address`、`SetsockoptIfreq` 的 `value`，以及已经各有处理方式的
`Getenv`/`Setenv`/`Unsetenv`/`Getpwnam`/`If_nametoindex`。**这一档不能一刀切**：把
`getaddrinfo` 的 null 也拒掉就把「任意地址」这个意思改掉了。

**ASan 树上那 4 处里的另外 3 处不是缺陷，是量具的时间预算**：`IReporter::AddText` 收到
72 万字符的文本时，子进程的预算是 **2 秒**（`kTimeoutSec`），而带 ASan 的打印要十几秒
（实测：把预算放到 120 秒，同一组 18 次调用 19 秒跑完、0 处不答；release 树 1.06 秒）。
改法：预算按构建选（`__SANITIZE_ADDRESS__` 下 30 秒，否则 2 秒），并加
`LIBCOREARGS_TIMEOUT_SEC` 环境变量覆盖。**预算是判「答没答」不是判「快不快」**，
放宽它不会掩盖真挂住（真挂住永远不答）。

### 5.31 一张说得出自己有几对、却交不出对来的表被当成「没有可拷的」（已修，2026-10-24）

`HashMap::PutMapEntries` 是 `void`，`m->GetEntrySet(entries)` 与
`entries->GetIterator(it)` 的回答都被丢掉，只在「交回空」时静默返回。于是
`new HashMap(oddMap)` 与 `putAll(oddMap)`（`oddMap` 说自己有 2 对、但 `entrySet()`
交回空）答 **NOERROR 且一个不拷**，甚至造得出一个空表。java 的 `putMapEntries`
是 `m.size()` 之后直接 `for (Map.Entry e : m.entrySet())`，同样的表答
`NullPointerException` —— 「办成了」与「没什么可交」不该是同一个回答。

改法：`PutMapEntries` 改成答 `ECode`，`GetSize`/`GetEntrySet`/`GetIterator` 三个回答
都 `FAIL_RETURN`，两个「交回空」的位置答 `como::core::E_NULL_POINTER_EXCEPTION`；
四处调用点（`HashMap::Constructor(IMap*)`、`PutAll`、`CloneImpl`、
`LinkedHashMap::Constructor(IMap*)`）改成把那个码交回去。

判据（`test/libcore/como/util/hashmap/main.cpp` 新增 1 例，61 → 62）：
- `MapWithoutAnEntrySet`（派生自 `AbstractMap`，`GetSize` 答 2、`GetEntrySet` 答空）：
  改前 `PutAll` 与 `New` 都答 NOERROR、且 `New` 交回一个空表；改后都答
  `E_NULL_POINTER_EXCEPTION`、`New` 什么也不交；
- `MapThatCannotHandOverItsPairs`（`GetEntrySet` 答 `E_UNSUPPORTED_OPERATION_EXCEPTION`）：
  改前那个码被吞掉，改后原样交回（这一条守的是 `FAIL_RETURN` 本身）。

变异 2 组全红（`/home/xilong/hd8t/tmp/mut73.py`）：把「交回空」改回答 NOERROR、
把 `FAIL_RETURN(m->GetEntrySet(entries))` 改回丢弃。`testLinkedHashMap` 23/23。

**两处踩到的坑（都会白跑一轮）**：
1. **`AbstractMap.h` 原先没有部署到 `bin/target/<配置>/inc/como/util/`** —— 测试里
   `#include <como/util/AbstractMap.h>` 直接编不过。已在
   `libcore/inc/como/util/CMakeLists.txt` 加一行 `COPY(deploy_libcore_util_headers ...)`
   （18 个头里原来只部署了 13 个）。另外派生类除了 `COMO_INTERFACE_IMPL_1(...)`
   还要写 `COMO_INTERFACE_DECL()`，而宏展开里的 `IID_IMap` 要在**文件作用域**看得见
   （`using como::util::IID_IMap;`），否则报的是 `comodef.h:225` 里的
   `'IID_IMap' was not declared`。
2. **`AutoPtr<IMap> p; CHashMap::New(IID_IHashMap, (IInterface**)&p);` 是错的**：
   交回的是 **IHashMap 脸**，被当成 `IMap*` 存下来，之后每个虚调用都落到错的地方
   （第一版就这么写，症状是 `PutAll` 走到 `AbstractMap::PutAll` 上、拿 `GetIterator`
   解引用空表而段错误，看起来像实现崩了）。正确写法是
   `AutoPtr<IHashMap> hash; New(...); AutoPtr<IMap> p = IMap::Probe(hash);` ——
   **换脸要问 `Probe`，不要从 `(IInterface**)` 硬塞。**

### 5.30 十二个类拿「没有」来比的时候不拒绝或答错了码（已修，2026-10-24）

`CInteger`、`CLong`、`CByte`、`CShort`、`CFloat`、`CDouble`、`CBoolean`、`CChar`、
`CString` 的 `CompareTo` 开头都是「`Probe(other)` 拿不到就 `result = -1; return NOERROR;`」，
于是 `Integer(3)->CompareTo(nullptr, r)` 答 NOERROR 且 `r = -1`。java 每个 `compareTo`
对 null 都抛 `NullPointerException`，而本库自己的 `BigInteger::CompareTo`、
`File::CompareTo`（`File.cpp:1033`，注释里就写着这一条）、`URI::CompareTo` 早就答
`E_NULL_POINTER_EXCEPTION`。

改法：九个 `CompareTo` 在 `Probe` 之前各加一句

```cpp
if (nullptr == other) {
    return E_NULL_POINTER_EXCEPTION;
}
```

**只加 null 那一条**：拿「另一种东西」来比照旧答一个比较结果（`Integer` 比 `Byte`、
`String` 比任意 `ICharSequence`），那是 jsr166 那份文档 §8.1 记下的 **契约差别**，
按项目层面的决定保留，不顺手改。

**改了既有断言（披露）**：九个测试里原本都有一对
`EXPECT_EQ(NOERROR, x->CompareTo(nullptr, result)); EXPECT_EQ(-1, result);` ——
它们锁的正是被改掉的行为，已改成断言 `E_NULL_POINTER_EXCEPTION`
（`test/libcore/como/core/{boolean,byte,char,double,float,integer,long,short,string}/main.cpp`）。

**同一轮顺着这个线索又查出三个（`Date`、`Calendar`、`UUID`）**：它们的 `CompareTo`
对 null 答的是 `E_ILLEGAL_ARGUMENT_EXCEPTION`（`UUID` 还顺手写一条 ERROR 日志），
java 一律是 `NullPointerException`。改法与上面一样（null 先答
`E_NULL_POINTER_EXCEPTION`，「另一种东西」仍按老规矩答 IAE，日志只在那种情形写），
断言加在既有的三个 CompareTo 用例里（`testDate` 16/16、`testCalendar` 37/37、
`testUUID` 19/19）。加上最初的九个，一共 **12 个类**。

变异 6 组全红（`/home/xilong/hd8t/tmp/mut71.py` 三组 + `mut72.py` 三组）：去掉
`CInteger` 的 null 检查（回到 NOERROR）、把「另一种东西」也改成拒（`Integer` 比 `Byte`
那一族立刻红）、去掉 `CString` 的 null 检查、以及分别去掉 `Date`/`Calendar`/`UUID`
的 null 检查。

**这一轮踩到一个「跑错了二进制」的坑（值得记住）**：libcore 的 `CString` 与 `CChar`
测试目标叫 **`testCString` / `testCChar`**，而 `testString` / `testChar` 是
`test/runtime/comostring` 等另外的二进制 —— 我照目录名跑 `testString`，那一组变异
一直绿，直到全套回归报 `libcore/como/core/char/testCChar (3 passed / 2 failed)`
才露出来（源码改了、编出来的却是另一个目标，跑的还是上一版二进制）。
**判据：`grep -oE "add_executable\(test[A-Za-z0-9]+" 该目录/CMakeLists.txt` 核一遍目标名，
别按目录名猜。**

## 6. 本轮查过但没有缺陷的

**这两批的实现都是对的，如实记录，不因为没红色就略过：**

- **`CRandom`（本轮 13 例，7 → 13，改前改后都绿）**：从种子到数的这一整条链与 JDK 的
  `java.util.Random` 逐值相同 —— 取 31 位出来的整数、`NextBoolean`（取一位）、
  `NextDouble`（26 位与 27 位两次）、`NextFloat`（24 位）、`NextLong`（32 位两次）、
  `NextGaussian`（两回一对，第二回用的是第一回留下的那个）、`NextBytes`（一个整数拆成四个
  字节）、`NextInteger(bound)`（2 的幂走移位、其余走取余再判一次，与 JDK 同一写法）、
  `SetSeed` 之后从头开始。数组里每个字节、gaussian 的小数点后十几位都是照 JDK 打印下来的
  原值比对，不是「看着像」。`NextDouble` 那两半的求值顺序是唯一一处隐患，见 §5.14。
- **`CStringTokenizer`（本轮 12 例，7 → 12）**：跳分隔符、走一段、带分隔符交回、走到头答
  `NoSuchElementException` 且不动调用方那个出参、`CountTokens` 问了不走串、走串中途换一套
  分隔符（换完按新的走）。与 JDK 逐字一致，只有 `NextToken` 收空分隔符集那一处红了，见 §5.15。
- **`CTreeMap` 的本轮 8 例（34 → 42，改前改后都绿）**：自然序的 `Comparator` 交回空、
  `ContainsValue`（含问「无」答 false 而不拒绝）、区间两端各有「含在内 / 不含」四种组合、
  **降序窗口的区间是照降序那一头算的**（降序里 `subMap(C, false, E, false)` 是反的，照
  `IllegalArgumentException` 拒）、`Equals` 只看装了什么（跟一个装同样东西的 `HashMap` 也相等）、
  空窗口的两端答 `NoSuchElementException`、`EntrySet` 的 `Contains` 认一对键值、
  迭代器走过头答 `NoSuchElementException`。
  **我第一版期望写错了两处**：`subMap(B,false,D,false)` 我写 `BC`（JDK 是 `{C}` —— 两端都不含，
  只剩中间那个），降序 `subMap(E,false,C,false)` 我写 `ED`（JDK 是 `{D}`）。是期望错，不是
  实现错，两次都是拿 JDK 打印的原值改回来的。

- **`CBufferedReader`（本轮 8 例，0 → 8，改前改后都绿）**：`ReadLine` 认 `\n`、
  `\r\n` 与光杆 `\r` 三种行尾且不把行尾交回去、空行是行、文末没有行尾的那一行也是行；
  **行尾跨在缓冲区边上**（缓冲区 4 个字符而文本里 `\r` 落在这一口的末尾、`\n` 落在下一口的
  开头）也接得上 —— Java 是靠 `skipLF` 记着这件事的，COMO 记着；`Mark`/`Reset`（连
  `fill()` 里「越过 readAheadLimit 就把标记作废」都照搬了）、`Skip`（要跳的比有的多，
  就跳掉剩下的）、`Ready`、一次读一个字符、读进一个数组。
  **我第一版期望写错了**：缓冲区 4、mark 在第 2 位之后又读了 3 个字符，我断言还能 reset
  回来，而 `delta(2) >= readAheadLimit(2)` —— Java 在这一步同样把标记作废（JDK 的
  `fill()` 白纸黑字）。是期望错了，不是实现错了。
- **`CBitSet`（本轮 10 例，改前改后都绿）**：`ToString`（`{0, 1, 2, 3, 4}`、
  `{0, 64, 128}` 这类跨词的）、`GetHashCode`（从 1234 起，每个词乘上它的位置再异或 ——
  所以 `{64}` 是 1232 而 `{0, 64, 128}` 又回到 1234）、`Get(from,to)`（交回的那一份
  从 0 重新数起）、`Flip(from,to)`、`And`/`Or`/`Xor`/`AndNot`、`Intersects`、
  `Length`/`Size`（清掉最高位之后长度归 0 而**给出去的空间不退**）、`ToByteArray`/
  `ToLongArray`、`Set(index,value)` 与 `Set(from,to,value)`（要清一个从没置过的位，
  集合连地方都不给自己腾），以及区间校验（反着给的区间、负的下标，一律
  `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`）。**一个容易写错的地方**：COMO 的 `NewBitSet()`
  是 Java 的 `BitSet(0)`（出生时 size 0），不是 `BitSet()`（出生就带 64 位的余地）——
  两者的 `size()` 不同，真值是分开取的。
- **`CCharacter`**：`Digit`、`ForDigit`、`GetNumericValue`
  （含 `GetNumericValueImpl` 里「非整数数值答 -2」这条）、三种大小写转换、
  `Compare`、`HashCode`、码点分类三问、`IsMirrored`，全部与 Java 一致。
- **`CVector` 的 `ToString`（本轮 3 例全绿）**：自引用渲染成 `(this Collection)`
  不递归、`[]`、含 null 元素 —— 与 java/util/AbstractCollection.java 一致。顺带把
  `AbstractMap::ToString` 也读了一遍，键与值两处都有 `(this Map)`，同样是对的。
- **`CVector` 的老 API（本轮读源码对过 Java，未另写用例）**：`CopyInto`（数组太窄妥
  `E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION`）、`EnsureCapacity`（>0 才 `mModCount++`，
  与 Java 同）、`Grow`（`capacityIncrement > 0` 用它、否则翻倍）、`SetSize`（长大归
  零填 null、缩小把尾巴清掉、负数拒绝）、`Get/Set/InsertElementAt/RemoveElementAt`
  的下标分界、`IndexOf`/`LastIndexOf` 的 `fromIndex` 检查、`CloneImpl`（拷到
  `mElementCount` 且 `mModCount = 0`）、`SubList`（`Collections::CreateSynchronizedList`），
  逐条与 java/util/Vector.java 相同 —— 这一层是照 Java 搬的。
- **`CStack`**（本轮核实）：7 个 Android 方法全部被既有 11 例盖住；`search` 答
  `size - lastIndexOf`，空栈 `peek`/`pop` 答 `E_EMPTY_STACK_EXCEPTION`，与 Java 同。
- **`CLinkedList` 的迭代器（本轮读源码对过）**：`ListItr::Set` 未 `Next`/`Previous`
  就调用答 `E_ILLEGAL_STATE_EXCEPTION`（且先查它再查并发修改，与 Java 同序）、
  `Previous` 到头答 `E_NO_SUCH_ELEMENT_EXCEPTION`、`Add` 在 `mNext` 为空时
  `LinkLast` 否则 `LinkBefore`（并 `mExpectedModCount++`）、`Remove` 后 `mNext` 的
  两种走法、`DescendingIterator` 用 `ListItr(size)` 且 `HasNext`=`HasPrevious`、
  `Next`=`Previous`、`Remove` 透传 —— 与 java/util/LinkedList.java 逐行相同。

- **`CLinkedList`**：空表十二问答对了 —— `getFirst`/`getLast`/`element`/
  `removeFirst`/`removeLast`/`pop` 答 `E_NO_SUCH_ELEMENT_EXCEPTION`，
  `peek*`/`poll*` 答 NOERROR 且给出「无」；元素下标（`Get`/`Set`/
  `Remove(index)`，0..size-1）与位置下标（`Add(index,obj)`，0..size）的分界
  也正确。

- **`CHashtable`**（本轮 6 例全绿，逐条记下来）：自引用 `ToString` 渲染成
  `(this Map)` 不递归；`GetHashCode` 等于各对哈希之和（出参是 `Long&`，与 Java 的
  int 不同，但恒等式一样成立）；表自己当键、键集合当值、两表互为键值之后再删除，
  都答得出来（**注意：一张表当键时，它哈希成什么取决于它装着什么** —— 先拿它当键、
  再往里放东西，就找不到了，Java 同理）；`values.remove(o)` 真的把那一对从表里删掉
  （`ValueCollection` 没有 `Remove` 覆写，落到 `AbstractCollection::Remove` 的迭代器
  默认实现，实测语义一致）；`keySet.remove` 透传且二次答 false；`keySet` 迭代器
  未 `Next` 就 `Remove` → `E_ILLEGAL_STATE_EXCEPTION`、走完再 `Next` →
  `E_NO_SUCH_ELEMENT_EXCEPTION`、连续两次 `Remove` → ISE。
- **`CHashMap`**（本轮 9 例全绿，并做过变异验证）：自引用 `ToString` 渲染成
  `(this Map)` 不递归；`GetHashCode` 等于各对「键的哈希 ∧ 值的哈希」之和（HARMONY-403
  的那个定义，`Node::GetHashCode` 在 `HashMap.cpp:788`）；`Remove` 交回旧值、没有这个
  键时交回空且不算错；null 键与 `Integer(0)` 同桶互不干扰；`values()` 视图的
  `Contains`/`Remove` 透传到表（`Values` 没有 `Remove` 覆写，走 `AbstractCollection`
  的默认实现，实测一致）；两个同内容表的 `entrySet` 相等、多一对就不等；值为 null 的
  一对也能按「键与值一起」从 `entrySet` 删掉（`RemoveNode` 的 matchValue 分支对
  null 值的判断与 Java 一致）；`PutAll` 三万对后全部可取回；由另一张表建表时 null
  键与 null 值都在。
- **`CLinkedHashMap`**（本轮 4 例全绿）：null 键与 `Integer(0)` 同桶时互不干扰
  （此前这块零覆盖）；`entrySet.remove(一对)` 在**键是 null 且按值匹配**时删得掉、
  值不匹配时不动；100 项访问序表读出偶数项后，新的遍历确实是先奇数后偶数；访问序
  表的克隆保留自己的顺序，之后在任一张里读都不牵动另一张。
- **`CLinkedHashMap`，3718 行 java 真值，逐条相同（本轮新加 1 例）**：真值机是
  第十四台那一份底座（`and15`），一个字都不用改 —— 第三十六批为 `CHashSet` 拷进去的
  九个 java.util 类里本来就有 `LinkedHashMap.java`（`HashMap` 的树化节点长在
  `LinkedHashMap` 的条目上）。与 `HashMap` 那台相比只多两样东西：**「最老的那一对」
  这一问**（java 是走一遍的第一项，这一边是 `ILinkedHashMap::GetEldest`）与 **`get`
  这一步操作**（在「按问到的次序」排的那一种表上，读一次就是访问一次，会把那一对挪到
  末尾）。**「哈希不折高半」这一组在 `HashMap` 那台转红、在这一台是等价变异** ——
  折高半只改桶位，而这张表问的每一样都按链表走或按对求和，与桶位无关。变异 12 组，
  9 转红 + 2 段错误 + 1 等价（`/home/xilong/hd8t/tmp/mut59.py`）。详见
  `docs/libcore/jsr166_tests_migration.md` §6.26。
- **`CTreeSet`**：`Equals`/`GetHashCode` 继承 `AbstractSet`，与 Java 一致 —— 集合
  相等只问**大小相同**且**含有对方每一个元素**，不问存放顺序（这与链表相反，
  链表的顺序是全部）；哈希是各元素哈希之**和**、起于 0，空集答 0 —— 注意这与
  链表的「起于 1、空表答 1」不同，两种容器各自的数都对。
- **`CTreeMap`**：子图的 Constructor 曾去读从未被赋值的成员 `mHoldRef`
  （形参 `holdRef` 一路未被使用）来决定要不要托住父图 —— **已在 §5.5 修
  好**，补上 `mHoldRef = holdRef;`。同一批成员也都没有默认初值，所以这个构造函数
  一旦中途拒掉就一个都不会被写上 —— 那正是上一轮 §5.4 把它看紧之后才不再危险的。
- **`CVector`**：`Equals` 与 `AbstractList.equals`（Android 第 512-527 行）逐行一致
  —— 按元素逐个比、只要求对方是一个 List；`GetHashCode` 在 32 位里按
  `31*hash + e.hashCode()` 累积再扩到 `Long`，与 `AbstractList.hashCode` 同。
  用例里含「装同样元素的 Vector 与 ArrayList 相等且哈希相同」这条跨类别检验，
  那正是能抓住「比成了类而不是元素」的一条。仍未覆盖：`Clone` 与 `ToString`
  —— 它们的签名不在 `IVector` 上（要走 `IObject`），本轮未做。

- **`CTreeMap` 的窗口（视图）**：四个 `Abs*` 的取法与 Java 逐行一致 -- 近端点含
  则用 `GetCeilingEntry`、不含则用 `GetHigherEntry`；远端点含则用 `GetFloorEntry`、
  不含则用 `GetLowerEntry`。取首末走的是 `SubLowest` / `SubHighest`（**区间内**的那
  一版，不是全图的），所以从窗口里 `Poll` 出来的是范围内那一对，不会误删范围外的。
  `NextEntry` 判断的先后也照 Java：先看有没有下一个、再看并发改动。本轮据此补了四例
  行为用例走它：四种「含不含端点」组合的走序、无界那一侧的开放路径（此处没有区间端点
  可停，全靠内部的无界哨兵）、空区间的十七问、以及从窗口取出时对父图的影响。

- **`CLinkedList`：整份 port 逐个方法对过 Android 的 49 例，均已覆盖且都对。**
  `addAll` 是先 `c->ToArray()` 拍一份快照再挂节点的（与 Java 的
  `Object[] a = c.toArray()` 同一个决定），所以**把自己加给自己**才是安全的：
  边读边加的话，每挂上去一个就成了下一个要抄走的，没有尽头。本轮补的正是这一例
  （一个元素进去、一个元素加进来、总共两个），原先覆盖到了追加、插到指定下标、
  空集合与 null，独独漏了自加。列表迭代器三家 `Remove` / `Set` / `Add` 的判定次序
  也与 Java 一致（`Remove` 先查并发再查有没有上一步；`Set` 反过来）。
  `DescendingIterator` 的构造函数里 `Integer index;` 没给初值又丢掉了 `GetSize` 的
  回答 —— 但构造函数无处可报 错码，且 `GetSize` 只是取 `mSize`、恒答 NOERROR，
  **没有抓得到它的情形，不冒充缺陷**。

- **`CDecimalFormat`：四个数位计数的规则逐句对过 `java/text/DecimalFormat`，都对。**
  对过的是这三件事：`Math.min(Math.max(0, 值), MAXIMUM)` 的夹取、低限高于高限时
  **抬高高限**（而不是拒绝或忽略）、高限低于低限时**压低低限**，这三个规则在这里和
  Java 第 1243 至 1290 行一句一句对应；`MAXIMUM_INTEGER_DIGITS` 与
  `MAXIMUM_FRACTION_DIGITS` 照 `java/text/DecimalFormat:1717` 就是 `Integer.MAX_VALUE`,
  **不是**三百零九与三百四十 —— 后者是传给底下 `NumberFormat` 的另一对常量
  （`DOUBLE_INTEGER_DIGITS` / `DOUBLE_FRACTION_DIGITS`），两组常量在该文件里相隔三行，
  只有其中一组会往下走。本轮补的一例正是钉住这三条连带与那个上界，免得日后被人
  "顺手改小"。
  格式与解析本身大量委托 ICU（`NativeDecimalFormat`），结构化余地不大，剩下的主要靠
  Android 那 75 例的编排。

- **`CFile`：路径那几问逐句对过 `java/io/File.java` 与 `java/io/UnixFileSystem.java`**
  -- `getName` / `getParent` 借 `lastIndexOf` 与 `prefixLength` 的那几层分支、`PrefixLength`
  （空路径 0、首字符是分隔符则 1）、以及最要紧的 `Normalize`，都是逐行照搬。而问之前
  `File(String)` 会先过一遍 `fs.normalize`，它的规则只有两条：连续分隔符只留一个、
  末尾那个去掉（整条路径就剩一个分隔符时不去掉）。所以 `/tmp/a/` 在有人问它的父目录
  之前，早已被截成了 `/tmp/a`。本轮把既有用例的路径形状表由六补到十一，补的正是
  尾斜杠、双斜杠与空路径这三种需要那两条归一化规则才答得对的形状。
  磁盘那一侧（创建、删除、列目录）几乎没覆盖，仍是这个构件最大的一块空白。

### 6.1 本轮我一度写错的一条预期（记录以免重犯）

断言 `getNumericValue('T') == -1`，COMO 答 29。**是预期错了，不是实现对错。**
`java/lang/Character.java` 的条文：字母 A-Z 的大写、小写与**全角**形式取值
10 到 35，并且明说「这独立于 Unicode 规范」（Unicode 并不给这些字符赋数值）。
同一张表里我自己还断言了 `z`→35、`F`→15，前后矛盾。已改正为 29，并顺手把
全角字母（`U+FF2A`/`U+FF4A` → 19）补进去 —— 那正好检验 COMO 那段全角特判。


本轮同类的第二次：我给 `headMap(9, true).NavigableKeySet()` 断言了**逆序**，COMO 答
的却是顺序 0 到 9，差点就要去改实现。好在这次先去对了源头，`java/util/TreeMap` 明写：

    public NavigableSet<K> descendingKeySet() {
        return descendingMap().navigableKeySet();
    }

若 `navigableKeySet()` 本身就是逆序，这个方法就没有存在的必要。**所以错的是我的预
期**：顺序问 `NavigableKeySet`、逆序问 `DescendingKeySet`。现已把两者成对断言。

四次都栽在同一个毛病上：**先假设、再动手改实现**。规矩写死如下 -- 凡是要断言「某
个东西该有什么次序、是个什么值」，**先在 `java/util`、`java/text`、`java/io` 的源头读
一遍那条规则，再动笔**；并且要从构造函数往下整条路读：构造有没有加工、连着打两个
setter 时前一个的连带是什么。四次都是这样拦下来的，四次拦的都是我自己，而不是拦住
了实现 -- 这本身已经说明这批 port 的成色。


本轮同类第三次。我断言「最高整数位设成 1 时，最低整数位也该跟着降成 1」，COMO 答 0。
顺着 `java/text/DecimalFormat:1243-1249` 推一遍就知道是**自己漏算了一步连带**：用例
前面那句 `SetMaximumIntegerDigits(-5)` 已经把高限夹到 0，并顺势把式样带回的低限从 1
拽到了 0；等再把高限设成 1 时，`0 > 1` 不成立，压根不必再拽。**实现的 0 才是对的。**

同一批险些误判的还有上面那两个上限常量。截至目前三次都栽在同一个毛病上，下文那条
规矩因此须写得比先前更死一点。


本轮第四次，而且比前三次都值得写下来：我把 `getParent` / `getName` 的规则读得很准，
给 `/tmp/a/` 断言了 `/tmp/a`，COMO 答 `/tmp`。**错的还是我** —— 我把那条规则本身读
对了，却漏掉了它**上一步**：`File(String)` 构造时先调用 `fs.normalize`，路径在那儿
已经被截短了。前三次是漏算 setter 之间的连带，这一次是漏算构造时的加工，同一个根子。

规矩因此要再收一层：**只读要断言的那一个方法是靠不住的，得从构造函数往下整条路读起**
（构造 → 归一 → 取值），再动笔写期望。

### 6.2 五个包装类的实例侧（本轮）

静态那批（ParseXxx/ToString/BitCount/Decode/ValueOf 等）前几轮已迁，实例一侧到本轮为止只
有「装进 42 再取出来仍是 42」这种松断言。本轮把 harmony 的 `IntegerTest`/`LongTest`/`ByteTest`/
`ShortTest`/`BooleanTest` 里那几条实例方法（`test_byteValue`、`test_shortValue`、`test_intValue`、
`test_longValue`、`test_floatValue`、`test_doubleValue`、`test_toString`、`test_hashCode`、
`test_equalsLjava_lang_Object`、`test_compareTo`）迁过来，每类 3 例（布尔无 Number 转换，2 例）：

- **`EveryConversionOfEveryValue`**：一张 JDK 打的表 —— 11 个整数 / 8 个长整数 / 5 个字节 / 7 个短整数，
  每个值问六种转换 + 文本。`Float`/`Double` 用**位图**比（`Float.floatToRawIntBits`/
  `Double.doubleToRawLongBits`），因为十进制近似说不准。表里既有能保住数的拓宽，也有保不住的窄化：
  65535 窄成 byte 是 -1、2147483647 窄成 short 也是 -1、`Long.MIN_VALUE` 取 int 是 0。
- **`TheHashItAnswersIsTheOneJavaAnswers`**：哈希不是「随便一个数」。Integer/Byte/Short 是它装的
  那个数本身；Long 是**高半折进低半**（所以 `Long(-1)` 答 **0**、`Long(1<<32)` 答 **1**）；
  Boolean 是 1231（true）/1237（false）两个数，不是它装的值。既有用例只断言过「同值同哈希」，
  从没钉住具体是哪个数。
- **`ABoxOfAnotherKindIsNotTheSameBox`**：`Integer(1)` 不等于 `Long(1)` —— JDK 对这七种组合的
  每一对都答 false。比较那半是 §8.1 已登记的契约差异（java 答 ClassCastException，这里的契约
  答「小」），**照契约断言并写明，不按 java 改期望**。

**结论：改前改后都绿，本轮没抓到缺陷**，五个盒子的实例侧与 JDK 逐值相同。查过仍不迁的：
`test_ConstructorLjava_lang_String`（`new Integer("0x1")`/`"9.2"`/`""`/null 都要
NumberFormatException）—— COMO 的盒子没有「从字符串建」的构造器，无从迁；`getInteger` 三例读系统
属性，不适用。

**七组变异（证明这些新断言咬得住）**，每组改一处实现、重编 libcore、跑五个二进制：

| 变异 | 转红的用例 |
|---|---|
| `CInteger::GetHashCode` 多给 1 | `IntegerTest.TheHashItAnswersIsTheOneJavaAnswers` |
| `CLong::GetHashCode` 不折高半 | `LongTest.TheHashItAnswersIsTheOneJavaAnswers`、`TestEqualsAndHashCode` |
| `CInteger::ByteValue` 夹断而不是按位截断 | `IntegerTest.EveryConversionOfEveryValue`、`TestValueAndConversions` |
| `CBoolean::GetHashCode` 两个值对调 | `BooleanTest.TheHashItAnswersIsTheOneJavaAnswers` |
| `CInteger::Equals` 对另一种盒子也答相等 | `IntegerTest.ABoxOfAnotherKindIsNotTheSameBox`、`TestEqualsAndHashCode` |
| `CByte::IntegerValue` 丢掉符号（-128 变 128） | `ByteTest.EveryConversionOfEveryValue`、`TestBoundaryValues` |
| `CShort::GetHashCode` 一律答 0 | `ShortTest.TheHashItAnswersIsTheOneJavaAnswers`、`TestEqualsAndHashCode` |

**顺带改的一处既有用例（要披露）**：`TestEqualsAndHashCode` 里连着两句 `object->GetHashCode(...)`，
第二句本该问同值的另一个盒子（`twinObject`），问的还是自己 —— 「同值同哈希」这条断言因此是空的。
六个文件（integer/long/byte/short/float/double）同一处抄写错误，本轮一并改成问 `twinObject`。


### 6.3 CURI 的相等、哈希与逐值对照（本轮）

迁自 harmony 的 `URITest`：`test_getAuthority`、`test_getFragment`、`test_getHost`、
`test_getPath`、`test_getPort`、`test_getQuery`、`test_getScheme`、
`test_getSchemeSpecificPart`、`test_getUserInfo`、`test_isAbsolute`、`test_isOpaque`、
`test_toString`、`test_normalize`、`test_resolve`、`test_relativize`、`test_compareTo`、
`test_equalsLjava_lang_Object`、`test_hashCode`。8 例（13 → 21）：

- **`EveryComponentOfEveryKindOfIdentifier`**：52 个合法标识符 × 11 个成分，一条不差。
  表里特意分了「这个成分不在（JDK 答 null）」与「这个成分在但是空的」—— `String`
  分不清，所以表用 `nullptr` 记前者。另有 21 条 JDK 拒收的写法（`"//"`、`"foo:"`、
  `"foo:#f"` 看着合法其实不合法）。
- **`TheNormalFormOfEveryPath`** 29 条：**被转义的点不是点**（`%2E%2E` 原样留着），
  而 `..` 前面没有东西可抵时就留在那儿。
- **`ResolveAgainstEveryKindOfBase`** 75 条：base 分「有路径的 / 带 fragment 的 /
  没有路径的 / 相对的 / opaque 的」五种，opaque 的那种什么也不解析。
- **`RelativizeAgainstEveryKindOfBase`** 20 条。
- **`TheOrderOfEveryPair`** 13×13 = 169 对的比较符号（矩阵整张写下来）。
- **`TwoIdentifiersWrittenTheSameWayAreTheSameIdentifier`** 35 对：scheme 与机器名不
  分大小写，path / query / fragment 照原样，端口不在与任何端口都不同，**百分号转义
  的两个十六进制位不分大小写**（`%2f` 与 `%2F` 是同一个）。比较的是**原始形态**，
  不是解码出来的那个。
- **`TheHashItAnswersIsTheOneJavaAnswers`** 23 个数，逐字是 Android 答的那个数。

**真值取的是 Android 那一份 `java.net.URI`，不是桌面 JDK 的**（关键，别照桌面 JDK
改）：`/home/xilong/hd8t/tmp/jprobe/and/java/net/URI.java` 是从 Android 8 的 libcore
拷贝出来的，配一个 20 行的 `sun.nio.cs.ThreadLocalCoders` 替身就能单独编译运行，由
`A16.java` 驱动打出上面这些表。两者在 94 条 resolve/relativize 里有 **21 条答得不
一样**，而 COMO 与 Android 逐条相同：

| 场景 | Android（= COMO） | 桌面 JDK 17 |
|---|---|---|
| 引用没有路径（`""` / `"?y"` / `"?q#f"` / `"?"`） | 沿用 base 的整条路径，孩子没
带 question 时沿用 base 的 | 去掉 base 路径最后一段（`http://a/b/c/`） |
| 引用的路径是绝对的（`"/./g"` / `"/../g"`） | 照样去点（`http://a/g`） | 原样不动
（`http://a/./g`） |
| base 没有路径（`"http://a" + "g"`） | `http://ag`（`resolvePath` 没有「补一个 /」
那一支） | `http://a/g` |
| relativize（`"http://host/a/b"` 对 `"http://host/a/bc"`） | `bc`（base 路径截到最后
一个 / 之前） | 整个孩子（`http://host/a/bc`） |

这四条在 Android 源码里都带 `Android-changed` / `additional path from the RFC 3986
RI` 的注释，是它**故意**与 OpenJDK 不同的地方，COMO 逐字移植了这些注释。表里凡两者
不一致的地方写的是 Android 的答案，并在测试文件的开头写明。

**本轮修掉的两处**

1. **`Relativize` 拿空路径当 base 时答错**：`cp.StartsWith(bp)` 里 `bp` 是空串时，
   COMO 的 `StartsWith` 是 `IndexOf(prefix) == 0`，而 `IndexOf("")` 答 -1 —— 空前缀
   永远不被当成前缀，于是 `http://host` 相对化 `http://host/a` 交回整个孩子，而
   Android 答 `/a`。改成空前缀放行（一个什么都没有的路径是每个路径的前缀）。
2. **`CURI` 根本没有 `Equals` / `GetHashCode`**：`Object` 那份是**指针相等**与**地
   址的哈希**，而 `java.net.URI` 两者都是按值算的。照 Android 的源码补上：成分用
   原始形态比，百分号转义按固定大小写比与哈希，scheme 与机器名不分大小写，端口以
   `1949 × port` 计入，字符串哈希按 java 那个 `31*h + c` 算（非 BMP 字符按 java 的
   代理对拆成两个）。

**七组变异（证明这些新断言咬得住）**，每组改一处实现、重编 libcore、跑 `testURI`：

| 变异 | 转红的用例 |
|---|---|
| relativize 回到「空路径不算前缀」 | `RelativizeAgainstEveryKindOfBase` |
| `Equals` 退化成指针相等 | `TwoIdentifiersWrittenTheSameWayAreTheSameIdentifier` |
| 哈希里端口的乘数少一 | `TheHashItAnswersIsTheOneJavaAnswers` |
| 端口不在时答 0 而不是 -1 | `EveryComponentOfEveryKindOfIdentifier`、`TestAuthorityVariants`、`TestIPv4Address` |
| `Normalize` 什么也不做 | `TheNormalFormOfEveryPath`、`TestNormalize` |
| resolve 丢掉 RFC 3986 那一条 | `ResolveAgainstEveryKindOfBase`、`TestResolve` |
| 比较时机器名改成区分大小写 | `TheOrderOfEveryPair`、`TestCompareTo` |

**仍迁不了的（接口里没有对应）**：`getRawXxx`（七个取原始形态的成分）、
`toASCIIString`、`parseServerAuthority`、`toURL`、三个 `create(...)`、`Serializable`
—— `IURI` 一个都没有，无从迁。



### 6.4 CMessageFormat 与 Android 那份 MessageFormat 的逐值对照（本轮）

迁自 harmony 的 `MessageFormatTest`：`test_applyPattern`、`test_format`、
`test_parse`、`test_parseObject`、`test_setFormat`、
`test_setFormatByArgumentIndex`、`test_getFormats`、
`test_getFormatsByArgumentIndex`、`test_toPattern`、`test_equals`、
`test_hashCode`、三个 `test_Constructor`。**9 例（22 → 31）**：

- **`EveryPatternWritesWhatTheJavaOneWrites`** 33 条：数字 / 长整数 / 双精度 / 文本 /
  空、同一个占位符出现三次、日期与时间（`yyyy-MM-dd` 上的 1234567890000 是
  2009-02-14）、choice 的三种落点、百分号与货币、**单引号的四种写法**（`a''b` →
  `a'b`、`'{'{0}'}'` → `{1}`、`Don't` → `Dont`（孤立的单引号被吃掉）、`'{0}'` 原样）。
- **`ThePatternAndWhatIsHeldForEachPlaceComeBackAsJavaPutsThem`** 16 个模式 ×
  `toPattern` / `getFormats` / `getFormatsByArgumentIndex`：后两者**不是同一件事** ——
  `{0}; {0}; {0}` 有三个位置而只有一个值，所以 `getFormats` 答 3 个、
  `getFormatsByArgumentIndex` 答 1 个；`a''b` 与 `noargs` 两个都答 0 个。
- **`WhatIsReadOutOfATextIsWhatTheJavaOneReads`** 12 条：穿过普通占位符读出来的是
  **文本**，穿过 number 占位符的是 `Long`，穿过 choice 的是**紧挨着那条线之上的那个
  数**（`many` 读回来是 1.0000000000000002，不是 1）；读不出的文本由不带 position 的
  那次 `Parse` 答 `E_PARSE_EXCEPTION`。
- **`TheReadingStopsAndStartsWhereTheJavaOneStopsAndStarts`** 12 条：读完停在第几个
  字符、读不出时 `errorIndex` 落在哪，以及**读不出时交回的是「不在的那个数组」**
  （`IMessageFormat.cdl` 写明的契约，不是靠错误码说的）。
- **`APlaceIsGivenItsWayOfWritingByItsPlace`** 4 条 /
  **`APlaceIsGivenItsWayOfWritingByTheThingItIsGiven`** 3 条：把 choice 塞给某个位置
  / 某个值之后写出来的文本。
- **`TwoWorkingsOfOnePatternAreTheSameWorking`** 7 对 `equals`；
  **`TheNumberOfAWorkingIsTheOneTheJavaOneAnswers`** 7 个哈希（含 §5.16 那个缺陷）。
- **`WhatIsNoPatternAtAllIsRefused`** 9 条：开了没合的 `{0`、没有的那种写法
  `{0,foobar}`、编号在第一个之前的 `{-1}` 都被拒；**一个孤立的右花括号与只有一个
  数字的 choice（`{0,choice,1}`）反而收下** —— 这是 java 的行为，不是 COMO 的。

**真值机（第二台，照 §6.3 那套做法）**：
`/home/xilong/hd8t/tmp/jprobe/and2/java/text/MessageFormat.java` 从 Android 8 的
libcore 拷出来，改四处就能被 `javac` 单独编译（比 URI 那台还好编，`MessageFormat`
零非 JDK 依赖）：`package` 换成 `and.java.text` 并补三个 import；Android 独有的
`new ArrayIndexOutOfBoundsException(int,int)` 换成单参；`Format` 的四个
`createAttributedCharacterIterator` 助手是 JDK 看不见的私有方法，从 Android 的
`Format.java` 抄进来（数组版那个构造不公开，用反射 `setAccessible(true)`）；
`ParsePosition` 的 `index` / `errorIndex` 是包私有字段，改成四个 getter/setter。跑的
时候要 `--add-opens java.base/java.text=ALL-UNNAMED`。由 `M23.java` 驱动打出
`m23.txt`，`append_mf.py` 读它生成上面这些表。

**三个坑（本轮都踩过）**：

1. `CChoiceFormat::New` **要问 `IID_IFormat`**：问 `IID_IChoiceFormat` 却把结果放进
   `AutoPtr<IFormat>`，拿到的是另一张脸，`mChoiceLimits` / `mChoiceFormats` 是空的
   （写出来的东西不对，而且每条要白等 15 秒的 `CzmqRecvMsg timed out`）。COMO 自己
   `MessageFormat.cpp` 里用的就是 `IID_IFormat`。
2. **「读不出」以带 position 的那次 `Parse` 说的话为准**，不是以不带的那次为准：
   `{0}` 读 `""` 时 `parse(text)` 抛 `ParseException`（位置还留在 0），而
   `parse(text, pos)` **交得出东西** —— 一个装着空串的数组，位置也留在 0。COMO 与
   java 一致；我第一版把这两件事当成一件，写出的期望是错的。
3. `{0,number,#.##}` / `{0,number,#,##}` 这类模式的 `toPattern` 是 **DecimalFormat
   自己**答的，与 MessageFormat 无关（COMO 的 DecimalFormat 与 Android 的在这两条上
   答得不一样） —— 真值表里删掉了这两条模式，别把它记在 MessageFormat 头上。

**七组变异（证明这些新断言咬得住）**，每组改一处实现、重编 libcore、跑
`testMessageFormat`（脚本 `/home/xilong/hd8t/tmp/mut23.sh`，全部转红）：

| 变异 | 转红的用例 |
|---|---|
| 哈希换回 `String` 自己的那个数 | `TheNumberOfAWorkingIsTheOneTheJavaOneAnswers` |
| `SetFormat` 什么也不放进去 | `APlaceIsGivenItsWayOfWritingByItsPlace` |
| `SetFormatByArgumentIndex` 什么也不放进去 | `APlaceIsGivenItsWayOfWritingByTheThingItIsGiven`（另 1 例连带） |
| `GetFormatsByArgumentIndex` 按位置数而不是按值数 | `ThePatternAndWhatIsHeldForEachPlaceComeBackAsJavaPutsThem` |
| `Parse` 读不出时交回一个「在的」数组 | `TheReadingStopsAndStartsWhereTheJavaOneStopsAndStarts` |
| `Equals` 不问编号 | `TwoWorkingsOfOnePatternAreTheSameWorking` |
| `ToPattern` 的占位符开了不闭 | `ThePatternAndWhatIsHeldForEachPlaceComeBackAsJavaPutsThem`（另 5 例连带） |

**仍未迁的**：静态的 `MessageFormat.format(String, Object...)`（COMO 的 CDL 接口没有
静态成员）、`clone` 与序列化（`ICloneable` / `ISerializable` 在这一类上还没接）、
`formatToCharacterIterator` 那一组对属性表的断言（COMO 的
`IAttributedCharacterIterator` 面比 java 小）。


### 6.5 CUUID 与 Android 那份 java.util.UUID 的逐值对照（本轮）

迁自 harmony 的 `UUIDTest`：`test_fromString`、
`test_fromString_LString_Exception`、`test_nameUUIDFromBytes`、`test_randomUUID`、
`test_toString`、`test_version`、`test_variant`、`test_timestamp`、
`test_clockSequence`、`test_node`、`test_compareTo`、`test_hashCode`、
`test_equalsObject`。**7 例（12 → 19）**：

- **`WhatATextIsReadAsIsWhatTheJavaOneReadsItAs`** 36 条文本：收下的答出写回去什么样、
  两半各是多少；拒掉的答 `E_ILLEGAL_ARGUMENT_EXCEPTION`。另有一条：文本本身不在答
  `E_NULL_POINTER_EXCEPTION`（java 答 NullPointerException）。见 §5.17。
- **`TheNumberMadeOfANameIsTheOneTheJavaOneMakes`** 12 个名字（没有字节的、一个字节的、
  长到跨过一块的、中文的、harmony 那十六个字节）→ MD5 之后钉成的那个 UUID（版本 3、
  Leach-Salz），两半逐位相同 —— COMO 的 MD5 是 `UUID.cpp` 自己写的那一份，值得逐值
  守着。
- **`WhatEveryNumberHoldsOfTheMomentItWasMade`** 31 个数：时刻 / 时钟序列 / 节点；不是
  时间基（版本不是 1）的那 20 个三个都答 `E_UNSUPPORTED_OPERATION_EXCEPTION`（java 抛
  UnsupportedOperationException）。
- **`TheTextOfEveryNumberOfEveryKind`** 31 个：写出来是那 36 个字符，且读回来还是同一个
  数。
- **`TheNumberOfEveryNumberIsTheOneTheJavaOneAnswers`** 31 个哈希：两半折起来、按 java
  的 int 回绕，所以是负数和是正数一样常见。
- **`TheOrderOfEveryPairOfNumbers`** 12×12 = 144 对：先比高半，平了才比低半，两半都当
  **可能是负数**的数比。
- **`WhichOfTheseNumbersAreTheSameNumber`** 144 对 `equals`，外加「与不存在的东西比」
  与「与不是 UUID 的东西比」两条。

**第三台 Android 真值机**：`libcore/ojluni/src/main/java/java/util/UUID.java` **只
import 了 `java.security.*`**，换个 package 名 `javac` 直接就能编（比 §6.4 那台还省事，
一行适配都不用），由 `/home/xilong/hd8t/tmp/jprobe/U24.java` 打出 `u24.txt`，
`append_uuid.py` 读它生成上面这些表。

**改了既有的一条断言（记录在此）**：`TestFromStringOfInvalidForms` 原来断言
`"1-1-1-1-1"`、`38400000-8cf0-11bd-b23e-10b96e4ef00`（35 字符）、
`38400000-8cf0-11bd-b23e-10b96e4ef00d0`（37 字符）、`384000008-cf0-11bd-b23e-10b96e4ef00d`
四条都是「无效写法」，那正是 §5.17 那个缺陷的形状；这四条随实现改成 java 的答案（收下，
写回 `00000001-0001-0001-0001-000000000001` 等），注释也一并改了。

**八组变异（证明这些新断言咬得住）**，每组改一处实现、重编 libcore、跑 `testUUID`
（脚本 `/home/xilong/hd8t/tmp/mut24.sh`，全部转红）：

| 变异 | 转红的用例 |
|---|---|
| 段里的数超出 Long 也能读 | `WhatATextIsReadAsIsWhatTheJavaOneReadsItAs` |
| 末尾的空段算进去 | 同上 |
| 第二段往左挪一个位 | 同上（连带 `TestFromString`、`TestFromStringOfInvalidForms`） |
| 末段放进前一段的位置 | 同上 |
| `ToString` 第四组切错位 | `TheTextOfEveryNumberOfEveryKind`（连带 5 例） |
| 哈希只折低半 | `TheNumberOfEveryNumberIsTheOneTheJavaOneAnswers` |
| `Variant` 的位数多数一位 | `WhatEveryNumberHoldsOfTheMomentItWasMade`（连带 3 例） |
| MD5 的起始字改一个 | `TheNumberMadeOfANameIsTheOneTheJavaOneMakes`（连带 2 例） |

第九组「把拼段的 `|` 改成 `+`」**不转红**：表里没有一段宽到与前一段有重叠的位，这两个
算符在这些数上答同一个结果。所以换成了上面第三条（往左挪一个位）。**变异不转红要先想
是不是这一处本来就无可观察的差别**，不要直接当成用例没写够。

**仍未迁的**：两条序列化（`ISerializable` 在这一类上还没接）。`CompareTo` 收到不是 UUID
的东西这里答 `E_ILLEGAL_ARGUMENT_EXCEPTION`，而 java 的签名只收 `UUID`（编译期就挡住
了），这一条没有对应的 java 答案可比。


### 6.6 CVector 与 Android 那份 java.util.Vector 的逐值对照（本轮）

迁自 harmony 的 `VectorTest`（61 个方法）里的：`test_add*`、`test_addElement*`、
`test_capacity`、`test_clear`、`test_contains*`、`test_copyInto`、`test_elementAtI`、
`test_ensureCapacityI`、`test_equals*`、`test_firstElement`、`test_lastElement`、`test_getI`、
`test_hashCode`、`test_indexOf*`、`test_insertElementAt*`、`test_isEmpty`、
`test_lastIndexOf*`、`test_remove*`、`test_removeAll*`、`test_removeElement*`、`test_set*`、
`test_setElementAt*`、`test_setSizeI`、`test_size`、`test_subListII`、`test_toArray`、
`test_toString`、`test_trimToSize`、`test_clone`。**7 例（19 → 26）**：

- **`TheRoomBehindTheLineIsTheOneTheJavaOneMakes`** 143 条：造的时候带的房间与步长、没有
  步长时的翻倍、被告知要造的房间、还回去的房间、被指定要有的长度。
- **`WhatEveryOperationLeavesBehindIsWhatTheJavaOneLeaves`** 530 条：106 个操作 × 5 条线
  （空的、一个元素的、三个的、三个中间有个洞的、五个的），每条都对 java 给出的
  「交回什么 / 之后多长 / 之后写成什么」；被拒的那几条对着 `!` 后面那个名字。
- **`WhatEveryLineIsWrittenAsAndHashedInto`** 8 条：文字与哈希（`31*h +` 元素自己的哈希，
  按 java 的 int 回绕）。
- **`WhichLinesAreTheSameLine`** 49 对：与另一个 vector、与另一个不是 vector 的 list，
  外加「与不在的东西」「与不是线的东西」两条。
- **`WhatTheWindowOnTheLineHolds`** 9 条：窗口里是什么，以及两端不是位置、或写反了时答什么。
- **`WhatBreaksTheWindowOnTheLine`** 19 条：哪一种改动把窗口打破（含 `trimToSize` 与
  `ensureCapacity` 这两个只问房间的），哪一种不打破（改写已经在的元素）。
- **`WhatIsCopiedOutOfTheLine`** 20 条：`toArray()` 的长度与内容，以及 `copyInto` 到四种
  宽窄的数组（太窄的不填进一部分，直接拒）。

**第四台 Android 真值机**：`libcore/ojluni/src/main/java/java/util/Vector.java` 只 import 了
`java.util.function.*`，换个 package 名就编过了 —— 只有一处要动：`Collections.synchronizedList(
subList, this)` 那个两参的形式不对外，换成一参的（外面看不出差别）。
`V25.java` 与 `append_vector.py` 在 /home/xilong/hd8t/tmp/jprobe/ 与 /home/xilong/hd8t/tmp/。

**两个坑（本轮踩到的，都浪费过时间）**：(1) 造出来交给 `addAll` 之类的那个集合**得用
AutoPtr 接住** —— `CollectionOf` 原来写 `return ICollection::Probe(list);`，那个 ArrayList
随函数返回就没了，里面的元素跟着没了，线上留下的是野指针（打印出来是 0）。
(2) 表里的字母要**整段**换成数字：`addAll` 那一列装的是一段规格（"x,y"）不是一个元素，
按元素换就成了 `atoi("x") = 0`，全线答 0。

**改了两条既有的断言（记录在此）**：`TestASubListIsAViewOfTheList` 的 `SubList(3, 2)` 从
`E_INDEX_OUT_OF_BOUNDS_EXCEPTION` 改成 `E_ILLEGAL_ARGUMENT_EXCEPTION`；
`TestAnElementIsFoundFromAPlaceTheCallerStates` 的 `IndexOf(BoxInt(0), -1, index)` 从
`E_INDEX_OUT_OF_BOUNDS_EXCEPTION` 改成 `E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION`。这两条原来
断言的正是 §5.20 那两个缺陷的形状。

**七组变异**（脚本 `/home/xilong/hd8t/tmp/mut25.sh`，每组改一处实现、重编 libcore、跑
`testVector`，全部转红）：

| 变异 | 转红的用例 |
|---|---|
| `AddAll` 不记自己做的改动 | `WhatBreaksTheWindowOnTheLine`（连带 2 例） |
| `Grow` 没有步长时不再翻倍 | `TheRoomBehindTheLineIsTheOneTheJavaOneMakes`（连带 4 例） |
| `SubList` 收下写反的两端 | `WhatTheWindowOnTheLineHolds`（连带 4 例） |
| `IndexOf` 答线的越界而不是表的越界 | `WhatEveryOperationLeavesBehind...`（连带 4 例） |
| `InsertElementAt` 少挪一个 | 同上（连带 4 例） |
| `AbstractCollection::ToString` 又去问不存在的迭代器 | 真崩（rc=139） |
| 同步包装又不管背后那个说什么 | 真崩（rc=139） |

**仍未迁的**：`setSize(-1)` —— harmony 的 `test_setSizeI` 断言它抛
ArrayIndexOutOfBoundsException，COMO 也拒（既有的 `TestTheRoomBehindTheList` 断言着），
**可 Android 8 自己那份实现（ojluni 的 `Vector.setSize`）根本不看负数**，会把长度留成 -1。
Android 自己的测试与自己当前的实现在这条上是矛盾的，没有单一真值可照抄，表里不收。
`toArray(T[])` 那一条（填进调用者给的数组、多出来的位置写 null）在 COMO 的接口面上没有
对应物 —— `IVector::ToArray` 只有「交出一个数组」和「按接口交出一个数组」两种 —— 也不收。


### 6.7 CChoiceFormat 与 Android 那份 java.text.ChoiceFormat 的逐值对照（本轮）

迁自 harmony 的 `ChoiceFormatTest`（16 个方法）里的 `test_applyPattern`、
`test_toPattern`、`test_formatD`、`test_formatL`、`test_parse`、`test_nextDoubleD`、
`test_nextDoubleDZ`、`test_previousDoubleD`、`test_equals`、`test_hashCode`、`test_clone`、
`test_setChoices`、`test_getLimits`、`test_getFormats` 那一部分。**8 例（11 → 19）**：

- **`WhatEveryPatternIsReadAsAndWrittenBackAs`** 31 条：读成哪几个 limit、哪几段文本，
  写回来又是哪一段文本（含 33 段那一条 —— `applyPattern` 起步只给三十个位置，多了要
  自己长大）。
- **`WhatANumberWithAPointInItIsWrittenAs`** 520 条：26 个 pattern × 20 个数（不是数字
  的那个、正负无穷、正负零、最小的那个正数、最大的那个、边界那一档的开头……）。
- **`WhatAWholeNumberIsWrittenAs`** 234 条：26 个 pattern × 9 个整数。
- **`WhatATextIsReadBackAs`** 342 条：读回哪个 limit、读完之后位置停在哪、读不出来时
  错在哪一位（起点 0 与 1 各一遍）。
- **`TheNumbersThatStandNextToTheOneGiven`** 25 条：`nextDouble` / `previousDouble` /
  以及让走哪边就走哪边的那个两参版本。
- **`WhichWorkingsAreTheSameWorking`** 676 对：26 个 pattern 两两相比。
- **`TheNumberOfAWorking`** 26 条：哈希。
- **`ACopyOfAWorkingIsTheSameWorking`** 26 条：副本是不是同一个 working、写回来一样不一样。

**第五台 Android 真值机**：`libcore/ojluni/src/main/java/java/text/ChoiceFormat.java`
只 import 了 `java.io.*` 与 `java.util.Arrays`，换个 package 名就编过 —— 只有
`ParsePosition` 的 `index` / `errorIndex` 是包私有字段，换成 `get/set` 那四个调用
（与 MessageFormat 那台同一个坑）。`C26.java` 与 `and5/` 在
/home/xilong/hd8t/tmp/jprobe/，`append_cf.py` 读 `c26.txt` 生成这八例。

**数一律按位写**（`Double.doubleToLongBits` 的十六进制，两边都是小写无前导零），比的是
同一个数而不是同一段文字 —— `Double.toString` 两边若有一丝不同就会把整张表染红。

**顺带补上的接口面**：`nextDouble` / `previousDouble` 是 java 的静态方法，COMO 的接口
没有静态成员（见 §7 第 6 条），本轮照那个做法在 `como::text::ChoiceFormatStatic` 下
新建了 `Class` 接口，由 `CChoiceFormat` 一并服务：`NextDouble(d)`、
`NextDouble(d, positive)`、`PreviousDouble(d)`。三个方法的实现本来就在
`ChoiceFormat.cpp` 里（`toPattern` 一直在用它们），只是外面够不着。

**九组变异**（脚本 `/home/xilong/hd8t/tmp/mut26.sh`，每组改一处实现、重编 libcore、
跑 `testChoiceFormat`，全部转红）：

| 变异 | 转红的用例 |
|---|---|
| `Format` 把数问成另一面 | `WhatANumberWithAPointInItIsWrittenAs`（连带 2 例） |
| `ApplyPattern` 不认带减号的那个无穷 | 真崩（rc=139），见 §5.22 那笔 |
| `ToPattern` 写不出带减号的那个无穷 | `WhatEveryPatternIsReadAsAndWrittenBackAs`（连带 4 例） |
| 哈希改回本库那份 | `TheNumberOfAWorking`（连带 2 例） |
| `NextDouble` 不问给的数的符号 | 25 条那例（连带 6 例） |
| `NextDouble` 不管「什么都没有」 | 同上（连带 12 例） |
| `ApplyPattern` 收下不升的 limits | `WhatEveryPatternIsReadAsAndWrittenBackAs`（连带 4 例） |
| `ToPattern` 把「更整的那一个」反过来挑 | 同上（连带 8 例） |
| `Parse` 不再记走得最远的那一处 | `WhatATextIsReadBackAs`（连带 4 例） |

**仍未迁的**：`setChoices` 之后 `format` 对「limit 不升」那种乱序的宽容（java 明说
*results of formatting will be incorrect*，不是可断言的真值）；`ChoiceFormat` 的序列化
（`readObject` 那条 `InvalidObjectException`）；`format(Object, ...)` 那一支里
`NumberFormat` / `Date` 被转调的那一半（`IFormat` 面上的 `Format(Object)` 本轮没碰）。

### 6.8 CProperties 与 Android 那份 java.util.Properties 的逐值对照（本轮）

**第六台真值机**：`libcore/ojluni/src/main/java/java/util/Properties.java` 只有
`loadFromXML` / `storeToXML` 依赖同包的 `XMLUtils`，把这两个方法删掉、换个 package 名，
`javac` 就编过（`/home/xilong/hd8t/tmp/jprobe/and6/`；探针 `P27.java` → `p27.txt`，
256 行）。COMO 那两个方法走的是 `XMLUtils::Save` / `Load` 另一条路，本轮没碰。

13 例（testProperties 31 → 44），全是表驱动：`WhatEveryTextIsReadAs` 与
`WhatEveryTextOfAReaderIsReadAs`（字节流与字符流各 40 条文本：注释行、续行、
`\uXXXX`、`=` `:` 空格三种分隔、行首行尾的空白）、`WhatStoreWritesOutToAWriter` /
`ToAStream`、`WhatSaveWritesOut`、`WhatAHeadingIsWrittenAs`（13 种注释）、
`WhatIsAnsweredForAKey` 与 `...WhenACallerAsksForItsOwn`（含默认值链与「默认值为空」）、
`WhatSettingAPairAnswersWith`、`WhatTheNamesOfTheSettingsAre`、
`WhatTheNamesOfTheSettingsWhoseValuesAreStringsAre`、
`WhatAListingWritesOutToAPrintStream` / `...PrintWriter`。

**逐条对过的 java 事实**（写同类测试会再用）：

- 写到 Writer 时字符原样写（中文就是中文），写到 OutputStream 时按 ISO-8859-1 写 ——
  `escapeUnicode` 只在写字节那一支打开，于是中文变成 `\u4E2D\u6587`，两边共 20 条。
  `save` 与 `store(OutputStream)` 逐字节相同。
- 写出去的文本**一定以换行结尾**，所以 java 的 `split("\n", -1)` 比「按换行切开」多切出
  一个空串来；期望里排在第一个的那个空串不是笔误。
- 日期行在注释之后写（注释为 null 时也有），形状是 `#` + 三个字母 + 空格 + 三个字母 +
  空格 + 两位的日子；两边都按这个形状换成 `#<date>` 再比。
- 注释里的 `\n` 与 `\r` 是**真的换行**（并给接下来的那一行补一个 `#`），`\t` 是真的
  制表符，反斜杠不转义；只有 > U+00FF 的字符才写成 `\uXXXX`。
- `getProperty` 找不到就答 null；带默认值那支连「默认值本身是 null」也照样答 null。
- `propertyNames` 把默认值链上的名字一并交回，`stringPropertyNames` 只交回名字与值
  都是字符串的那些 —— 值不是字符串的那一对两个都不算。
- 值不是字符串的 `store` / `save` / `list`，以及 `setProperty(k, null)`，见 §5.24。

**本轮踩到的三个坑**：(1) `String::Substring(charStart, charEnd)` 的第二个参数是
**到哪儿为止**（不含那一个），不是「要几个」—— 按长度写会静默拿到空串，症状是键都在
而值全空。(2) `CStringWriter` 要按 `IID_IStringWriter` 造出来、再 `IWriter::Probe`
交给 `Store`；按别的接口造出来却当 `IWriter` 用，会调到另一张表上去，进程当场没。
(3) 真值表里「没有」写作 `~`，而 java 的 `String.valueOf(null)` 写的是 `null` —— 那一列
要过一遍 `ans()`，否则一整列期望都错位。

### 6.9 CPrintStream 与 Android 那份 java.io.PrintStream 的逐值对照（本轮）

**第七台真值机**：`libcore/ojluni/src/main/java/java/io/PrintStream.java` 只 import
`java.util.Formatter`、`java.util.Locale` 与 `java.nio.charset.*`，换个 package 名就能编 ——
只有两处要动：`BufferedWriter` 里取 `line.separator` 那句用了
`sun.security.action.GetPropertyAction`（换成 `System.getProperty`），以及它要一个同包的
`OutputStreamWriter`（真身靠 `sun.nio.cs.StreamEncoder`，拖不出来）—— 写了个 40 行的替身：
把收到的字符攒着，`flushBuffer()` 时按 charset 编成字节交给底下的流，`flush()` 才连那个流
一起冲，这正是编码器的形状。目录 `/home/xilong/hd8t/tmp/jprobe/and8/`，探针 `PS28.java` →
`ps28.txt`（172 行：58 个 print、58 个 println、26 行 autoFlush、15 行 charset、
6 行关闭之后、7 行 append）。

5 例（testPrintStream 16 → 21，另有一例改名不改数）：`WhatEveryValueIsPrintedAs` 与
`WhatEveryValueIsPrintedOnALineOfItsOwnAs`（58 个值：布尔、字符含中文与制表符与换行、
整数与长整数的两端、浮点与双精度的 0/NaN/正负 Infinity/-0.0/1.0E10、字符串、空串、
不在那里的 String 与不在那里的 Object、字符数组）、
`WhenAStreamThatIsToldToFlushItselfDoes`（26 行：一个带 64 字节缓冲的流站在 sink 前面，
每做一件事就记一次 sink 有多大 —— 除了被冲出来的东西，没有别的能到 sink）、
`WhatIsWrittenAfterTheStreamIsClosed`、`WhatAppendingAdds`。

**逐条对过的 java 事实**（写同类测试会再用）：
- `print` 与 `println` 的每一个值都与 java 逐字相同，浮点是 `Float.toString` /
  `Double.toString` 那一套（含 `NaN`、`Infinity`、`-Infinity`、`-0.0`、`1.0E10`）。
- autoFlush 开着时**每一次写文字都冲**，不是「字符串里有换行才冲」：文字的字节是从
  `write(byte[], off, len)` 回到底下那个流的，而它按 autoFlush 冲。`write(int)` 只在那个
  字节是换行时冲 —— 两条不一样，表里两种都有。
- 关闭之后再写：一个字节也不写，且从此 `checkError()` 答 true（`flush()` 也算一次写）。
- `append(什么都没有)` 写的是 `null` 四个字符，不是什么都不写。

**Android 那份自己的一个洞（不在 COMO 这边，别照它改）**：它的私有构造器
`private PrintStream(boolean autoFlush, OutputStream out, Charset charset)` 收下了 charset
却没把它放进字段，于是 `new PrintStream(sink, false, "ISO-8859-1")` 写出来的仍是进程默认
那套编码 —— 真值表里 15 行 charset 全是这个形状（三个名字答同一串字节）。桌面 java 与
COMO 都按名字来（ISO-8859-1 装不下的字符答 `3f`），所以这 15 行没进用例，只记在这里。

**没迁的一条**：`printf` / `format`。真值要过 `java.util.Formatter`，而 Android 那份
Formatter 拖不出 `libcore.icu.*` 与 `sun.misc.*`；拿桌面 JDK 的 Formatter 当真值，又与
COMO 的 `CFormatter` 不是同一个东西，混在一起分不清某个差是 PrintStream 的还是
Formatter 的。

**变异 10 组全部转红**（脚本 `/home/xilong/hd8t/tmp/mut28.sh`）：autoFlush 那一段摘掉、
改成一律冲、改成完整 flush、`write(int)` 见换行不冲、`write(byte[])` 不冲、
append 遇到不在那里的什么也不写、true 与 false 换位置、行尾写成别样、
写失败不记住、关了还当开着。

### 6.10 CPrintWriter 与 Android 那份 java.io.PrintWriter 的逐值对照（本轮）

**第八台真值机**：`libcore/ojluni/src/main/java/java/io/PrintWriter.java` 的 import 全是
`java.*`（`java.util.*`、`java.nio.charset.*`），换个 package 名再补上 `java.io.*` 里它自己
那一族（`Writer`、`PrintStream`、`OutputStream`、`OutputStreamWriter`、`BufferedWriter`、
`IOException`、`InterruptedIOException`）就能编 —— 只有一处要动：取 `line.separator` 那句
用了 `sun.security.action.GetPropertyAction`（换成 `System.getProperty`）。目录
`/home/xilong/hd8t/tmp/jprobe/and9/`，探针 `PS29.java` → `ps29.txt`（181 行：71 个 print、
71 个 println、2 行 autoFlush、2 行建在流上的、9 行关闭之后、12 行 append、14 行被拒的）。

7 例（testPrintWriter 12 → 19）：`WhatEveryValueIsPrintedAs` 与
`WhatEveryValueIsPrintedOnALineOfItsOwnAs`（71 个值：布尔、字符含中文与制表符与换行、
整数与长整数的两端、浮点与双精度的 0/NaN/正负 Infinity/-0.0/1.0E10、字符串、空串、
不在那里的 String 与不在那里的 Object、字符数组）、
`WhenAWriterThatIsToldToFlushItselfDoes`（一个带缓冲的 writer 站在 sink 前面，每做一件事
记一次 sink 有多大）、`WhatAWriterBuiltOnAStreamPushesThrough`（建在流上的那个 writer：
文字要先从缓冲出来、再从那个把文字变字节的 writer 出来，才有一个字节站在流里）、
`WhatIsWrittenAfterTheWriterIsClosed`、`WhatAppendingAdds`、
`WhatIsRefusedRatherThanWritten`（见 §5.26）。

**逐条对过的 java 事实**（写同类测试会再用）：
- **autoFlush 只管「它印出来的那一行」**：`println` 在行尾冲，`print`、`write`、`append`
  一律不冲 —— 连写进去的是一个换行也不冲。这与 `PrintStream` 正好相反（§5.25 那一族：
  那边是每一次写文字都冲，`write(int)` 见换行才冲）。
- `checkError()` 自己会冲一次：autoFlush 关着的时候，问它有没有错就把攒着的东西推出去了。
- 关闭之后再写：一个字符也不写，且从此 `checkError()` 答 true（`flush()` 也算一次写）。
- `append(什么都没有)` 写的是 `null` 四个字符；`append(csq, start, end)` 里 csq 不在那里时
  拿 `null` 当那个序列再去截（`(1, 4)` 交回 `ull`）。
- 建在流上的那个 writer：autoFlush 开着时一行到流里、其余都不到；关着时连
  `checkError()` 之前的都还在缓冲里。
- `print` / `println` 的每一个值都与 java 逐字相同，浮点是 `Float.toString` /
  `Double.toString` 那一套（含 `NaN`、`Infinity`、`-Infinity`、`-0.0`、`1.0E10`）。

**没迁的一条**：`printf` / `format`，原因同 §6.9 的 PrintStream —— 真值要过
`java.util.Formatter`，而 Android 那份拖不出 `libcore.icu.*`；拿桌面 JDK 的 Formatter 当
真值，又与 COMO 的 `CFormatter` 不是同一个东西。

**变异 10 组全部转红**（脚本 `/home/xilong/hd8t/tmp/mut29.py`）：不在那里的数组不拒绝、
不在那里的文本不拒绝、数组与文本各自「不在里头的那一段」不拒绝、一行的数组不在那里时连
分隔符照写、最后一段算长一个、行尾不冲、数组照 0 个要、问错误时不冲、
不在那里的文本写成什么都没有。

### 6.11 CDate 与 CStack 与 Android 那份源码的逐值对照（本轮）

**第九台真值机**：`libcore/ojluni/src/main/java/java/util/Date.java` 换 package 名之后只
差三处 —— 补 `import java.util.{Locale,TimeZone,Calendar,GregorianCalendar}`（原先同包不用
写）、`TimeZone.getDefaultRef()` 是包私有的换成 `getDefault()`、以及两处 Android 独有的
`GregorianCalendar`：`new GregorianCalendar(long)` 换成「造出来再 `setTimeInMillis`」，
`DEFAULT_GREGORIAN_CUTOVER` 换成它那个字面值 `-12219292800000`。**它依赖的
`sun.util.calendar` 整套（7 个文件）一并拷过来换 package 名就行**，不用改别的。目录
`/home/xilong/hd8t/tmp/jprobe/and11/`，探针 `D30.java` → `d30.txt`（174 行：FIELDS 36 /
SETTERS 72 / TOSTRING 36 / TOGMT 12 / COMPARE 6 / HASH 12）。`toLocaleString()` 拿不到 ——
它调 `DateFormat` 去格式化，而 JDK 的 `DateFormat` 只认自己的 `java.util.Date`，不认换过
package 的那一个。

**第十台（最小的一台）**：`java/util/Stack.java` 与它 extends 的 `Vector.java` 一起换
package 名就编过（Vector 那份是第二十五批搭好的）。目录 `and10/`，探针 `S30.java` →
`s30.txt`（14 段一问一答）。

**两个类都没抓到缺陷**（testDate 9→15 例、testStack 11→12 例，全绿；变异 12 组与 10 组
全部转红）。逐条对过的 java 事实（写同类测试会再用）：
- `Date` 那八个「过时」的字段：`getYear` 从 1900 数、`getMonth` 从 0 数、`getDay` 从周日
  数、`getTimezoneOffset` 是「往东为负」的分钟数 —— 三个时区 × 十二个时刻全对得上。
- 改一个字段（`setYear` 等）是先按**当时那个时区**把各字段解成时刻再改，所以落在闰日之类
  边界上的结果也是确定的；`setMonth(12)` 会进一年，`setMonth(-1)` 会退一年。
- `toString` 是 `EEE MMM dd HH:mm:ss zzz yyyy`，`toGMTString` 是
  `d MMM yyyy HH:mm:ss GMT`（不带星期、不带时区名）；两者都按**当时那个时区**写
  （`toGMTString` 先换到格林尼治）。
- 哈希就是那个时刻的高低两半相异或；`before` / `after` / `equals` 只看时刻。
- `Stack`：`push` 交回压进去的那个；`peek` 看栈顶且不动它；`pop` 取栈顶并拿走；`search`
  从栈顶数起、1 起头、不在栈里答 -1；空栈的 `peek` / `pop` 抛 `EmptyStackException`；
  **`null` 可以压进去**（`toString` 写 `[null]`，`search(null)` 也照常算）。

**两处差别不在日期这一层**（真值机照出来的，见 §8.6 与 §8.7）：亚洲/上海在 1901 年之前的
老当地时间，以及 `toString` 里那个时区短名。表里相应的那些行没进来，原因写在测试文件的
注释里。

**没迁的**：`Date.UTC` 与静态 `Date.parse` —— COMO 的接口上没有静态成员（同 §7 那一类）；
`compareTo` —— `IDate` 不涉 `IComparable`（表里 `COMPARE` 那一行只比 before/after/equals/
哈希）；`toLocaleString` —— 真值机自己拿不到（见上）。


### 6.12 CSimpleTimeZone 与 Android 那份 java.util.SimpleTimeZone 的逐值对照（本轮）

**第十一台真值机（本轮最值钱的一条：把 `sun.util.calendar` 整套带上就能搭）**：
`libcore/ojluni/src/main/java/java/util/{SimpleTimeZone,TimeZone}.java` 与整套
`sun.util.calendar`（7 个文件）换 package 名（`and13.java.util` / `and13.sun.util.calendar`，
因为 `java.base` 占着原名）。`TimeZone.java` 引的四个外部依赖 —— `libcore.icu.TimeZoneNames`、
`libcore.io.IoUtils`、`libcore.util.ZoneInfoDB`、`org.apache.harmony...TimezoneGetter` ——
各写一个「方法体 `throw new UnsupportedOperationException`」的桩就够了：它们只被
`getDisplayName` / `getTimeZone` / `getAvailableIDs` / `getDefault` 走到，而探针不问这些。
源码另四处：`GregorianCalendar.DEFAULT_GREGORIAN_CUTOVER` 换字面值 `-12219292800000`、
`TimeZone.NO_TIMEZONE` 换 `(java.util.TimeZone) null`、`GregorianCalendar.AD/BC/CE` 换
`1/0/1`、删掉 `android.icu.util.TimeZone.clearCachedDefault()`。目录
`/home/xilong/hd8t/tmp/jprobe/and13/`，探针 `Z31.java` → `z31.txt`（806 行：ZONE 17 / Q 766 / X 23）。

**怎么问的**：十七个区（没有规则的；八参数、九参数、十一参数三种构造器；`DOW_GE_DOM`、
`DOW_LE_DOM`、当月最后一个星期几；起始时间按标准时与按 UTC 给的；南半球那种「开始晚于
结束」的；用 `SetStartRule` 后补的；`setStartYear` 还没到的），每个区问：自己的说法
（`useDaylightTime` / `observesDaylightTime` / `getRawOffset` / `getDSTSavings` / `getID`）、
十二个时刻的 `getOffset(long)` 与 `inDaylightTime(Date)`、同样十二个时刻改用
`getOffset(era,year,month,day,dow,ms)` 问一遍、**两个转换时刻本身与它前一毫秒**（在真值机
那一侧按小时扫过 2000 年再二分到毫秒找出来，不依赖 COMO 那一侧怎么算），另有两两
`hasSameRules` 24 行；外加 23 条「这不是规则」（月份 12 与 -1、日 32 与 -32、时间 -1 与
86400001、`dstSavings` 0 与 -1、星期 8、月中第 32 个…）问它答不答 `IllegalArgumentException`。

**逐条对过的 java 事实（写同类测试会再用）**：
- `DOW_IN_MONTH` 的 day 是「第几个」（2 = 第二周日），负数是当月最后一个；`DOW_GE_DOM` 与
  `DOW_LE_DOM` 的 dayOfWeek 传的是负数。
- 起始时间的三种说法：`WALL_TIME`（默认）在 `getStart` 减 rawOffset、在 `getEnd` 减 rawOffset
  **再减 dstSavings**；`STANDARD_TIME` 只减 rawOffset；`UTC_TIME` 一个都不减。
- `getOffset(era,year,month,day,dow,ms)` 里的 `ms` 是**墙上时间**，而 `getOffset(long)` 那个
  数是 UTC —— 所以「2000-03-12 03:00」两种问法答的不是同一个（墙上答夏时制、UTC 答标准时）。
- 转换过去的那一瞬**算**夏时制（`time >= start`），转回来的那一瞬**不算**（`time < end`）。
  本库这两条各由 `GetOffsets` 的缓存与 `GetOffset(cal,cdate,year,time)` 自己那句同样的话守着，
  **变异时只改一处会被另一处补上（那是等价变异，不是用例没写够）**，两处一起改才转红。
- 「有没有夏时制」与「这一刻在不在夏时制里」是两件事：`useDaylightTime` 与
  `observesDaylightTime` 只看有没有规则（本库两个答的是同一个布尔），`getDSTSavings` 在
  没有规则时答 0。
- `startYear` 之前一律没有夏时制（连 `getOffset(long)` 也是），`InDaylightTime` 因此恒答 false。

**没迁的**：`SimpleTimeZoneTest` 里那几条靠 `GregorianCalendar` 反推的（要
`CGregorianCalendar` 与 `SimpleTimeZone` 联调，属另一个类）；`clone` 与序列化
（`ICloneable` / `ISerializable` 未接）。

### 6.13 CGregorianCalendar 与 Android 那份 java.util.GregorianCalendar 的逐值对照（本轮）

**第十二台真值机（第十一台那台扩出来的）**：在 `and13` 里再加两个类 ——
`java/util/Calendar.java`（`GregorianCalendar` 的父类）与
`java/util/GregorianCalendar.java` —— 换 package 名，另加三个桩与两处删改：
- `libcore.icu.LocaleData`：只有 `setWeekCountData` 走得到（每个 Calendar 一进门就问
  一周从哪天起、第一周最少几天），所以它**必须给出数而不是抛异常**。桩按 CLDR 给：
  US/CA/JP/KR/CN/TW/BR/MX/IN 是周日 + 1 天，其余是周一 + 4 天。本库的
  `Calendar::SetWeekCountData` 走的是 icu4c（`ICU.cpp:1156` 的
  `cal->getFirstDayOfWeek()`），五个 locale（en_US / fr_FR / zh_CN / ja_JP / en_GB）
  逐个问过，两边一致。
- `sun.util.locale.provider.CalendarDataUtility`：改写成 `and13.stub` 下同名类（JDK 里
  有这个包，自己建会撞模块）。只被 `getDisplayName(s)` 走到，而那些名字在 ICU 里，
  桩一律抛异常，探针也从不问。
- `libcore.util.ZoneInfo`：`GregorianCalendar` 有两处 `if (tz instanceof ZoneInfo)`。
  桩要 `extends and13.java.util.TimeZone`（拷过来的那一份，否则类型对不上），它从来
  不被实例化，所以那两处的 instanceof 恒为假、走的是普通 `TimeZone` 那一支。
- `sun.util.calendar` 那十个文件里的 `java.util.TimeZone` 要一并换成
  `and13.java.util.TimeZone` —— 第十一台只用到 `NO_TIMEZONE`（就是 null）所以没露出来，
  这里要把真的时区交给日历才撞上。`SimpleTimeZone` 里那两处
  `(java.util.TimeZone) null` 跟着改。
- 删掉 `toZonedDateTime()`、`from(ZonedDateTime)`（要 JDK 的 `ZoneId`/`Instant`，而这台
  机器的 `TimeZone` 是拷过来的那一份）与 `Calendar.toInstant()`。
- `IoUtils.readFileAsString` 从「抛异常」改成答 `"GMT"`：`TimeZone.getDefaultRef()` 读
  的就是它，于是**这台机器的默认时区恒为 GMT**，不随主机变；探针要用哪个时区都自己
  交给日历（`TimeZone.getTimeZone` 会去查主机的时区数据库，那里两边不一样）。

**怎么问的（4076 行）**：七种构造器（只给时区 / 时区+locale / 年月日 / 年月日时分 /
年月日时分秒 / 默认时区 / 默认时区+locale）搭出 15 个基础日历，每个问十七个字段、
时刻、以及每个字段的 `getActualMaximum` / `getActualMinimum` / `getGreatestMinimum` /
`getLeastMaximum` / `getMaximum` / `getMinimum`（含 1582 年改革那天的两侧与把改革日
挪到 1600 年之后）；`add` 与 `roll` 对十五个字段各七种量（`roll(field, up)` 两种），
另有在改革那一瞬前后的同一套；二十个年份的闰年（改革前后各问一遍）；九个字段在八个
基点上的宽窄边界；`before` / `after` 五个时刻、`getWeekYear` / `getWeeksInWeekYear`、
`clone` 之后逐字段、`equals` 与 `compareTo` 五对；`clear` 与 `isSet`；以及越界字段
（`-1`、`17`、`20`）在宽松与严格两种语气下的拒答。

**两个坑**：(1) **只给时区（或什么都不给）的构造器，日历停在「现在」** —— 先 `set(y,m,d)`
  再问分秒，答案里就混进这台主机的挂钟。探针在构造之后先说一句 `setTimeInMillis(0)`，
  并且**这句话要写进 spec**（被测那一侧也照说），否则真值与实现的时刻各差一个挂钟。
(2) `getActualMaximum` 在越界字段上的那句范围检查**不在 `GregorianCalendar.cpp:1045**
  —— 拒答来自 `Calendar::Get` / `Calendar::GetLeastMaximum` 那一层，改前一处是等价
  变异，改 `Calendar.cpp` 才转红。

**没抓到缺陷**：4076 行逐条相同。13 组变异里 12 组转红；剩下一组是
「`Clear(field)` 不清 `mFields[field]`」—— 那一位随后会被重算，本来就看不出来。

**没迁的（不是缺陷，是这一层判不了）**：`hashCode`（两边都是对象自己的哈希，没有
  按值算过的东西可比）、`toString`（格式本来就不是同一个）、只给默认时区的那两个
  构造器的**时刻**（真值机那一侧恒为 GMT，本库取主机的时区，只问字段不问时刻）。
  见 §8.9。
### 6.14 CArrayList 与 Android 那份 java.util.ArrayList 的逐值对照（本轮）

**第十三台真值机**：`libcore/ojluni/src/main/java/java/util/ArrayList.java`
换 package 名（`and14.java.util`）+ 补 `import java.util.*;` 就能编；但
`ArrayList` 的 `Sublist` 内部类要碰 `AbstractList` 的 protected `modCount`
与 `removeRange`，所以 `AbstractList.java` 与 `AbstractCollection.java`
一并拷进来换 package 名。目录 `/home/xilong/hd8t/tmp/jprobe/and14/`，
探针 `A33.java` → `a33.txt`。

**怎么问的（4860 行）**：三种构造（无参 / 给容量 / 从集合来）之后走一串
操作（`add(i,v)`、`set`、`remove(i)`、`remove(o)`、`addAll(i,c)`、
`addAll(c)`、`clear`、`trimToSize`、`ensureCapacity`、`retainAll`、
`removeAll`），再开一个 `subList` 窗口并在窗口上做同样的一串，另开迭代器
与列表迭代器各走一遍（`next` / `previous` / `add` / `set` / `remove`）。
每一串之后问：文本、大小、是否为空、哈希、按位取、正查与反查、是否含有、
`toArray`、`clone` 之后逐项、`equals` 的三种比法，以及窗口自己那一套。
值一律按字符串比，`~` 表示 null，`!Xxx` 表示被拒时说的话。

**落到用例里 4794 行**：`toArray(T[])` 那 66 行（`ta2:`）整族丢掉 ——
`IList` 上没有「往我给你的这支数组里填」这个重载（COMO 恒新建一支），
不是差别而是没有对应物。生成器 `/home/xilong/hd8t/tmp/append_al.py` 把
整张表编成 `AL_ROWS`，一个表驱动用例
`WhatEveryLineSaysAndDoesIsWhatTheJavaOneSaysAndDoes` 逐行重放。

**一处记下来的名字差别（不是缺陷，见 §8.10）**：java 在越界上答的是
`ArrayIndexOutOfBoundsException`，COMO 答 `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`
（`IndexOutOfBoundsException`）。前者是后者的子类，拒的是同一件事，所以
比对时把这两个名字当同一个看 —— 用例里 `alike` 那几行写明，不为了「跟
java 用词一致」去改实现。

**抓到的缺陷**：两处，见 §5.28（(a) 窗口丢掉底下那只手的回答并因此崩掉
进程；(b) 两端写反答错了族）。

**三个坑**：(1) 探针里 `say(ArrayList<Object>)` 收不下 `subList` 交回的
那个视图（它是内部类），参数要改成 `List<Object>`；`remove(Object)` 与
`remove(int)` 在 `List<Object>` 上仍有歧义，得写 `remove((Object) v)`。
(2) 别发明 `indexOf(o, from)` 这一族 —— java 的 `List` 上没有，探针自己
会先抛 `ArrayIndexOutOfBoundsException`（我第一版加的 `idx2:` / `lidx2:`
两列就是这么来的，已删）。(3) 生成器里 `aai:0,7,8` 要按**第一个逗号**
切（下标 0，集合 7,8），按逗号整段 split 会只放进第一个元素。

**变异 12 组全部转红**（`/home/xilong/hd8t/tmp/mut33.py`）：起始晚于结束
也算伸得太远、窗口交不出走法也答交得出、插进来的只挪一个位 / 只放进去
第一个、走的时候与窗口都不再问有没有被改动过、迭代子在没走过之前也准
改、找的时候从第二个找起、交出去的数组少一个、拿走一个之后后面的不挪
下来、窗口的大小按底下那只手算、留出地方不再算是一次改动。没有等价
变异。

### 6.15 CTreeSet 与 Android 那份 java.util.TreeSet 的逐值对照（本轮）

**第十四台真值机**：`libcore/ojluni/src/main/java/java/util/TreeSet.java`
换 package 名（`and15.java.util`）+ 补 `import java.util.*;` 就能编；但它底
下是 `TreeMap`，而 `TreeMap` 要 `AbstractMap`、`TreeSet` 要 `AbstractSet` 与
`AbstractCollection`，所以这五个文件一并拷进来换 package 名 —— 改完
`javac` 一次过，没有一个非 `java.` 的 import 要替。目录
`/home/xilong/hd8t/tmp/jprobe/and15/`，探针 `TS34.java` → `ts34.txt`
（**5251** 行 Q，全部落进用例）。

**怎么问的**：三种开局（空表、逐个 add、从集合来）之后走一串操作（add /
addAll / remove / removeAll / retainAll / clear / pollFirst / pollLast），再
开一个窗口（`headSet` 两种、`tailSet` 两种、`subSet` 两种、`descendingSet`，
以及窗口再开窗），并在窗口上做同样的一串。每一串之后问文本、大小、是否为
空、哈希、`first` / `last`、`toArray`、顺着与逆着各走一遍、`equals` 自己，
以及按 0/1/2/3/5/9 六个值各问 `contains` / `ceiling` / `floor` / `higher` /
`lower`；开了窗口的那一串再把这些在窗口上问一遍。另有一族「再做一个操作」
（`do:`）记下它交回的话或被拒的名字，含空键那几种。

**抓到的缺陷**：两处，见 §5.29 —— (a) `AbstractCollection::AddAll` 丢掉
`Add` 的回答（于是窗口放进来的那批越界也不说）；(b) 空表上问空键答 NPE。

**三个坑**：(1) 操作**交回的 `true` / `false` 不是失败** —— `add` 与
`remove` 都交回一个 Boolean；把它们当成「被拒」会让整串操作在第一步就停
（我第一版 55 个 spec 全被截成一步，症状是「每张表都只有开头那点东西」）。
只有 `!Xxx` 才是被拒。(2) **`String::ValueOf` 只认 `Char` 与 `Array<Char>`**，
把一个 `Integer` 交给它会静默当成码点 —— 0 出来是空串、3 出来是一个看不见
的控制字符，症状是「整张表全红、`got=` 后面什么都没有」。数字一律走
`String::Format("%d", ...)`（Long 走 `"%lld"`）。(3) 生成器里
`st.view = out;` 写在 if/else **外面**会把两参 `subSet` 那一支交回的
view 覆盖成空 —— 症状是 `vstr` 答 `!UnknownAsk`、而 `do:pf` 拿到的
是整张表的第一个（不是窗口的第一个），一眼看上去像实现的窗口算错了。

**变异 12 组全部转红**（`/home/xilong/hd8t/tmp/mut34.py`）：放进来的那一个
被拒这一批也照答办成、空键的那一问在走之前就拒、窗口的起点不含在内 / 终点
含在内、headSet 的终点含在内、tailSet 的起点不含在内、反过来的那只不再是
反过来的、ceiling 答成 strictly greater / floor 答成 strictly less、交出最小
的改成交出最大的（及反向）、最小的答成最大的。没有等价变异。

### 6.16 CTreeMap 与 Android 那份 java.util.TreeMap 的逐值对照（本轮）

**第十五台真值机：与第十四台（§6.15 的 TreeSet）同一份底座** ——
`and15/java/util/` 下已经有 `TreeMap.java`、`AbstractMap.java`、
`AbstractSet.java`、`AbstractCollection.java` 四个换过 package 名的文件，
`TreeSet` 就是长在 `TreeMap` 上的，所以这一台**一个字都不用改**，探针
`TM35.java` → `tm35.txt`（**9542** 行 Q）。

**怎么问的**：三种开局（空表、逐个 put、从另一张表 putAll）之后走一串操作
（put / putIfAbsent / remove / clear / putAll / pollFirstEntry / pollLastEntry，
含把一个键的值改成「不在那里」），再开一个窗口（`headMap` 两种、`tailMap`
两种、`subMap` 两种、`descendingMap`，以及窗口再开窗），并在窗口上做同样
的一串。每一串之后问文本、大小、是否为空、哈希、`firstKey` / `lastKey` /
`firstEntry` / `lastEntry`、`keySet` / `values` / `entrySet` 各自的文字、
`entrySet` 走一遍逐对问键与值、`descendingKeySet`、`equals` 自己，以及按
0/1/2/3/5/9 六个值各问 `get` / `containsKey` / `ceilingEntry` / `ceilingKey` /
`floorEntry` / `floorKey` / `higherEntry` / `higherKey` / `lowerEntry` /
`lowerKey` / `containsValue`；开了窗口的那一串再把这些在窗口上问一遍。另有
一族「再做一个操作」（`do:`）记下它交回的话或被拒的名字，含空键那几种。

**落到用例 8578 行**（丢掉 964：`IMap` 上没有 `GetOrDefault` / `Replace` /
`Remove(key, value)`，所以 `god:` 那 434 问与含 `rp` / `rp2` / `rm2` 操作的
5 个 spec（530 行）整族没有对应物 —— 不是差别，是没有可问的东西）。

**结果：8578 行逐条相同，没有抓到缺陷。**

**一处顺手确认的同族（值得记一笔）**：第三十四批修的是
`AbstractCollection::AddAll` 丢掉 `Add` 的回答（于是窗口放进来的那批越界
也不说）。表这边对应的 `AbstractMap::PutAll` **本来就是**
`FAIL_RETURN(Put(key, value))`（`AbstractMap.cpp`），所以「往 `headMap(3)`
里 putAll 一个 3」是 `IllegalArgumentException`，两边一致 —— 真值表里
`col:1,2,3,4,5;mk:hm:3;do:pal:2,3` 那一族就是守它的。

**三个坑**：(1) **`String(op, colon - op)` 取的是冒号「之前」的那一段**，
不是「到冒号为止」，所以 `get:0` 的 tag 是 `get` 而拿不到 `get:`；第三十四
批那一台的 ask 都不带冒号所以没露出来。第一版 6136 行假红全是这个。
(2) 真值里 entry 写成 `k=v`，而 java 的 `Map.Entry.toString()` 是字符串拼接、
`null` 值会被写成 `null` —— 探针自己那一处 `sayEntry` 要跟 `esit` 一样走
`say()`（写 `~`），否则同一张表里两种写法，四条假红。
(3) **以 `v` 开头的基础问题会被当成「问窗口」**（我在这一台用 `v` 前缀表示
窗口），`values` 那一问第一次叫 `vs`，被当成 `v` + `s` → 未知；改名 `allv`。

**变异 14 组全部转红**（`/home/xilong/hd8t/tmp/mut35.py`）：窗口的起点不含
在内 / 终点含在内、headMap 的终点含在内、tailMap 的起点不含在内、反过来的
那张表不再是反过来的、ceilingKey 答成 strictly greater / floorKey 答成
strictly less / higherKey 答成大于等于 / lowerKey 答成小于等于、交出最小的
那一对改成交出最大的（及反向）、最小的那个键答成最大的、问有没有这个值比的
是键、问一个键交回的是那个键。

**两组「等价变异」记下来**（改了不红，但不是用例没写够）：`TreeMap::DescendingMap`
里 `new DescendingSubMap()` 的构造参数最后一个是 `holdRef`（要不要握一份引用），
不是「是否反向」；反向由 `AscendingSubMap` / `DescendingSubMap` 两类各自的
走法定死，而 `DescendingSubMap` 的 `mReverseComparator` **只喂给 `Comparator()`
那一问**。所以改这两处都不红，改「新建的是 AscendingSubMap」才红。

### 6.17 CHashSet 与 Android 那份 java.util.HashSet 的逐值对照（本轮）

**第十六台真值机（与第十四、十五台同台，复用那份底座）** —— `and15/java/util/`
在 TreeMap / AbstractMap / AbstractSet / AbstractCollection 之上又加了
HashSet / HashMap / LinkedHashMap / LinkedHashSet 这四个换过 package 名的
文件，**九个类一次 javac 过**（HashMap 的 `TreeNode` 长在
`LinkedHashMap.LinkedHashMapEntry` 上，所以这两个也要一起带进来；HashSet
的 `readObject` 提到 `LinkedHashSet`，所以这第四个也跟着带上）。目录
`/home/xilong/hd8t/tmp/jprobe/and15/`，探针 `HS36.java` → `hs36.txt`
**2686** 行 Q。

**怎么问的**：四种开局（空表、只给容量、给容量与装得太满才挪窝的数、
从另一只 collection 装；包含五种装得太满才挪窝的数：默认 0.75、0、负数、
NaN、正数）之后一串操作（add / addAll / remove / removeAll / retainAll /
clear，含空元素那几种与空 collection 那几种），每一串之后问文本、
大小、是否为空、哈希、顺着走一遍、toArray 走一遍、equals 自己、以及按
0/1/2/3/4/5/9/16/17/-1/-2/1000000/21/37/64/128/30/40 十八个值各问
contains，并对六组 collection 问 containsAll；另有一族「再做一个操作」
（`do:`）记下它交回的话或被拒的名字。落到用例 **2686** 行（不丢）。

**结果：2686 行逐条相同，没有抓到缺陷。**

**最有意思的发现是次序 —— COMO 的 `HashMap` 也实现了树化**。
java 的 HashMap 在单个桶里挂到 8 个且表够大时（默认 TREEIFY_THRESHOLD=8、
MIN_TREEIFY_CAPACITY=64）把那条链换成红黑树，从此那一桶按 hash 排序；COMO
那份 `libcore/src/como/util/HashMap.cpp` 用了 `TreeNode.h`、守了
`TREEIFY_THRESHOLD` 与 `MIN_TREEIFY_CAPACITY`，是真照 java 来的。探针用
0/64/128/192/.../1280 这一组「同桶」（全都散到桶 0）连同填充值一起
装到 26 个元素（超过默认 24 的挪窝门槛 → 表长到 64 → 桶 0 挂 21 >= 8
→ 树化），真值给出 `[448, 192, 0, 64, 128, 256, 320, 384, 512, 576,
640, 704, 768, 832, 896, 960, 1024, 1088, 1152, 1216, 1280, 1, 2, 3, 4, 5]`
（448 与 192 移到最前就是树化那一次的记号）—— COMO 与之一字不差。**这一步
若不实现，单这一组就会全红；本批因此也顺便核实了 java HashMap 的「桶满
改树」语义在 COMO 那一侧是守着的**。

**两处「不在这一层」的差别（记在清单 §8.10，未改）**：(1)
`[-1, 0, -2, 1, 2]` 这种非平凡次序是 java 把负数 hash 散到同一个桶时
的产物（-1 / -2 / 0 三者都散到桶 0），COMO 一字不差地答出同一段次序。
(2) `newc:100,0.1;a:1,2,3`（初始容量 100、装得太满才挪窝 0.1）在两种
实现下都答 `[1, 2, 3]` —— 桶号只与 `h & (n-1)` 有关（`n` 在两种实现下
都是 128 或 256、但 `1 & 127` 与 `1 & 255` 一样），次序恰好不变，是本批
五条「同答案」之中的两条。

**变异 13 组，10 红 3 等价**（`/home/xilong/hd8t/tmp/mut36.py`）：
放进来的那一个已经在了也说「改动了」、拿走一个不在那里的也说「拿走了」、
问有没有这个元素改成问有没有这个值、开局给的那批不查「不在那里」、大小
答成零、说清空却不清、默认那一只的起始容量不是 java 的那个（`CHashMap::New`
的默认 16 改成 4）、哈希不把高半折进低半、装得太满才挪窝那个数不再
检查「不是个正数」、起始容量是负数也不拒。**三组等价变异都记下来**：
开局那张底表的容量公式 `Math::Max((size/.75)+1, 16)` 改写成
`Math::Max(size, 16)` —— 两式经 `TableSizeFor` 向上取 2 的幂后对所有
常见 size 答案相同（17 的表大小都收敛到 32），是真等价；`TableSizeFor`
少扩一位（`n |= n>>16` 那一句）只对 capacity >= 65536 有影响，本表没造
那么大的；`if (n < MIN_TREEIFY_CAPACITY)` 改成 `if (n < MIN_TREEIFY_CAPACITY / 4)`
把树化的门槛放低 —— 但本批唯一的「同桶撑到 21」那族经一次 resize 后
表大小是 32 < MIN(=64)，两边都走 resize 而不走树化，行为一致。**三组
全不是用例没写够，是写在那里只是要补一种规模才看得出**。
### 6.18 CHashMap 与 Android 那份 java.util.HashMap 的逐值对照（本轮）

**第十五台真值机（与第十四、十五、十六台同台，复用那份底座）** ——
`and15/java/util/` 在 HashMap / HashSet / LinkedHashMap / LinkedHashSet /
TreeMap / AbstractMap / AbstractSet / AbstractCollection 之上就是同一套，
**一个字都不用改**（第三十六批为 HashSet 带进来的那四个正是这一台要用的）。
目录 `/home/xilong/hd8t/tmp/jprobe/and15/`，探针 `HM37.java` → `hm37.txt`
**3640** 行 Q。

**怎么问的**：四种开局（空表、只给容量、给容量与装得太满才挪窝的数、从
另一张表装；五种装得太满才挪窝的数覆盖默认 0.75、0、负数、NaN、正数）
之后一串操作（put / putIfAbsent / remove / putAll / 在 values 视图上
removeAll 与 retainAll / clear，含空键那几种、空值那几种与空 collection
那几种），每一串之后问文本、大小、是否为空、哈希、entrySet 走一遍、
keySet 走一遍、values 走一遍、三个视图各自的文字、equals 自己，以及按
0/1/2/3/4/5/9/16/17/-1/-2/1000000/21/37/64/128/30 十七个键各问
containsKey 与 get，按十个值各问 containsValue，对五组 collection 问
containsAll；另有一族「再做一个操作」（`do:`）记下它交回的旧值或被拒的
名字。落到用例 **3640** 行（不丢）。

**结果：3640 行逐条相同，没有抓到缺陷。** testHashMap 60 → 61 例。

**最要紧的那一处真值：桶号**。`HashMap::Hash` 是
`h ^ (static_cast<UInteger>(h) >> 16)`（java 的 `h ^ (h >>> 16)`），
`Object::GetHashCode` 对装起来的 Integer 答它装的那个数，所以桶号就是
`(值 ^ 值>>>16) & (表长-1)`。真值里 0/64/128/…/1280 这一组「同桶」（全都
散到桶 0）连同填充值装到 26 个元素时把表撑到 64、桶 0 挂 21 个 ≥ 8 →
java 把那条链改成树，答案 `[448=548, 192=292, 0=100, 64=164, …]`（448 与
192 挪到最前就是树化那一次的记号）—— COMO 与之一字不差。**这一处单独做了
变异（`return h ^ (h>>>16)` 改成 `return h`）确认转红**，所以它不是「碰巧
对上」，是被真值钉住的：去掉折高半，3640 行里凡涉及次序与桶号的全红。

**一个探针自己的坑（白跑一轮）**：spec 用 `;` 分隔的是「不同的操作」，每个
操作要有自己那一个前缀（`a:` / `rm:` / `pia:` / `ar:` …）。我第一版把
`cal:`（那是**问**不是操作）写进了 spec，于是 build 抛 RuntimeException，
染红整整两条 spec 的 120 行；另一处 `new;a:1=10;a:rm:1` 里第二个 `a:` 是
多余的，得写成 `new;a:1=10;rm:1`。**症状是「一整批 spec 全答
!RuntimeException」，一看就是编码写错而不是实现错。**

**两个 COMO 侧的签名坑（都编不过）**：(1) `IMap::Get` 的第二个参数是
`[out] IInterface&& value`，出来是 `AutoPtr<IInterface>&`，要交**左值**
`m->Get(k, v)`，写成 `&v`（那是 `AutoPtr<IInterface>*`）编不过 —— 而
`Remove` 的是 `[out] IInterface** prevValue`，那个才要 `&pv`。(2)
`ICollection::Probe(某个 AutoPtr<ICollection>)` 会挑错重载，直接传
`.Get()` 出来的裸指针更稳。

**变异 15 组，12 转红 3 锚点没写对**（`/home/xilong/hd8t/tmp/mut37.py`）：
哈希不折高半、Get 答成空、ContainsKey 永远答假、Put 不真放、Remove 不真删、
Clear 是空话、ContainsValue 永远答假、PutIfAbsent 走成 Put、构造器不查
装得太满才挪窝的数不是正数、构造器不查初始容量是负数、PutAll 真的不调
PutMapEntries、TableSizeFor 少扩一位。**三组（GetKeySet / GetValues /
GetEntrySet 各交回错的那个视图）锚点写错了没应用上**，是本批没验到的地方。
**一个脚本自身的坑**：第一版 `subprocess.run(...).text` 在 Python 3.7 上
没有那个属性，第一次跑当场崩在头一组上、**没还原就把 `HashMap::Hash` 留在
变异态**，于是第二版报它 NOT APPLIED（其实已经变异过了）—— 幸好那次带变异
跑测试的 FAILED 反而成了它转红的证据。**变异脚本必须保证任何一条路径都还原。**

**两处单行 if 的大括号（同一条风格）**：第三十五（treemap 54 处）、
三十六（hashset 32 处）、三十四（treeset 25 处）三批的生成器里
`if (cond) action;` 全部改成 `if (cond) { action; }`（提交 213e3cbb、
156e1e25，脚本 `/home/xilong/hd8t/tmp/brace_if.py` 按行处理、保留原换行）。
### 6.20 新加的「按无符号读」那五个：49 行逐条与 java 相同（2026-10-24）

真值机 `/home/xilong/hd8t/tmp/jprobe/U67.java` → `u67.txt`，28 行问
`Integer`、21 行问 `Long`：`compareUnsigned` 的五种组合（含 `(-1, 1)` 与
`(MIN, MAX)`，它们正是「按无符号读」与「按有符号读」相反的地方）、
`divideUnsigned`/`remainderUnsigned`（含 `(-1, 2)`、`(MIN, 2)` 与除数为 0）、
`parseUnsignedInt`/`parseUnsignedLong`（`4294967295` → -1、
`18446744073709551615` → -1、前导 `+`、前导 `-`、越界一位、`0x10`、空串、
两个 radix 边界与 `" "` 前导空格）。

**49 行逐条相同，没有抓到答错的**（实现是本轮新写的）。两处「java 有而本库没有」
的换算是：除数为 0 时 java 抛 `ArithmeticException`，本库答
`E_ILLEGAL_ARGUMENT_EXCEPTION`（真值表里写成 `!IllegalArgumentException`）；
其余拒绝都是 `E_NUMBER_FORMAT_EXCEPTION`。

变异 5 组全红（`/home/xilong/hd8t/tmp/mut69.py`）：`CompareUnsigned` 按有符号比、
`DivideUnsigned` 用有符号除、除数为 0 不拒、`ParseUnsignedLong` 的上界取成
`0x7FFF…`（于是 `18446744073709551615` 被拒）、以及**把除数为 0 的码换回
`E_ILLEGAL_ARGUMENT_EXCEPTION`**。

**一处自我更正（值得记住）**：第一版把「除数为 0」答成
`E_ILLEGAL_ARGUMENT_EXCEPTION`，理由是「java 的 ArithmeticException 本库没有对应码」——
**根本没查**。本库有 `E_ARITHMETIC_EXCEPTION`（`core/Exceptions.cdl:29`），
`BigDecimal::Divide`、`BigInteger`、`CMath::FloorDiv` 都用它。改成它之后又把用例里
「不是 NumberFormat 就写成 !ArithmeticException」的写法收紧成「按码分别写名字，其它
写出 ECode 数值」，否则答错成 IAE 照样绿 —— 补的那一组变异正是「换回 IAE」，
现在会红。**「自己人不一致」这条线索这次是被我自己漏掉的：加新 API 之前先 grep
一遍同族已有的码。**

### 6.21 Integer.getInteger / Long.getLong：23 行逐条与 java 相同（2026-10-24）

真值机 `/home/xilong/hd8t/tmp/jprobe/G67.java` → `g67.txt`。探针先往属性表里放十二个
名字，再问：`42`、`0x10`、`010`、`#11`、`+7`、`-7`、`abc`、`" 42"`（前导空格）、空串、
`4294967296`（过 Integer）、`0xFFFFFFFFFFFFFFFF`（过 Long）、一个不在表里的名字、
一个 null 名字，以及四个带默认值的形态。

**23 行逐条相同**。几条 java 事实记下来：`getInteger` 读的是 `Integer.decode`（所以
`"0x10"` 是 16、`"010"` 是 8、`"#11"` 是 17），**前导空格不认**（`" 42"` 是「没有」），
**过界的也是「没有」**（`"0xFFFFFFFFFFFFFFFF"` 给 Long 会溢出 decode，于是 null），
**null 名字不报错**（java 把 NPE 一起吞了，答案还是 null）；带默认值的那一支只在
「没有读到」时用默认值。

变异 4 组全红（`/home/xilong/hd8t/tmp/mut70.py`）：不调 `Decode`（于是问什么都「没有」）、
带默认值的不给默认值、null 名字报错、Long 的默认值不给。

**一处流程上的坑（这次真的踩到了，记下来）**：跑变异脚本时它把「上一轮就存在的备份」
还原回来，**覆盖了我刚手工改好的代码**，而我随后提交的是被覆盖后的版本 —— 于是上一个
提交说「CInteger 的除数为 0 改成了 E_ARITHMETIC_EXCEPTION」，实际那一半没进去
（`git show 112d6ab9:libcore/src/como/core/CInteger.cpp` 能看到还是旧版），本轮的
提交（be5eaf13）把它补上。两条规矩：**变异脚本的备份目录每次新建**（不要复用上一轮
的），**提交前用 `git show HEAD:文件` / `git diff` 核一眼关键行**。

### 6.22 CClass：可赋值、转型、种类、交出的接口（2026-10-25，四条新用例）

`testClass` 7 → 11 例。原来那 7 例只问「怎么造出来、名字与元数据对不对」，没问过
`IsAssignableFrom` / `Cast` / `IsInterface` / `GetInterfaces`：

| 用例 | 问的是什么 |
|---|---|
| `TestWhatIsAssignableFromWhat` | 自反（coclass 与 interface 各自对自己答真）、`IInteger` 对 `CInteger` 答真、`CInteger` 对 `IInteger` 答假、`IInteger` 与 `CInteger` 对 `ILong` 都答假 |
| `TestCastAnswersWhatBelongsAndRefusesWhatDoesNot` | 转型交出**同一个指针**（不是副本）；一个文本用在整数的 `Cast` 上被拒且不交东西 |
| `TestWhatAKindOfClassIs` | coclass 与 interface 各自 `IsInterface`（一假一真），两者 `IsArray`/`IsPrimitive` 都假 |
| `TestTheInterfacesOfAClassAreAllInterfaces` | `CInteger` 交出的每个接口都自称是接口，且 `IInteger` 在其中 |

**没抓到缺陷**（四条全绿）。判据靠变异（`/home/xilong/hd8t/tmp/mut79.py`，三组全红）：
`Class::IsAssignableFrom` 一律答真 → 第一条红；`Cast` 的 coclass 一支不再问 `IsInstance`
→ 第二条红；`IsInterface` 一律答假 → 第三、四条红。

真值说明：这一批的「真值」不是 JDK —— `IClass` 描述的是 COMO 自己的 coclass/interface，
比的只能是契约里写死的代数（自反、子类型方向、转型交同一个对象、接口的接口性），所以
没有逐值对照表。

### 6.23 CClass 的第二批：内建类型、数组、包装类、按名字查（又四条，抓到 §5.35 那处）

`testClass` 11 → 15 例：

| 用例 | 问的是什么 |
|---|---|
| `TestABuiltInTypeIsReachedByName` | `GetPrimitiveClass("Integer")`：`IsPrimitive` 真、`IsArray`/`IsInterface` 假、`GetKind` 是 `PRIMITIVE`；名字**不分大小写**（"integer" 查回同一个类）；不是内建类型的名字被拒 |
| `TestAnArrayTypeKnowsItsElement` | `GetArrayClass(元素)`：`IsArray` 真、`IsPrimitive` 假、`GetComponentType` 就是那个元素、数组的数组的元素是那个数组；**内建类型的 `GetComponentType` 答 NOERROR + null**（java 也是 null，不是异常 —— 我第一版写成「应该被拒」，是期望错） |
| `TestAWrapperAnswersTheTypeItWraps` | `class(CInteger)->GetWrapperClass()` 就是 `GetPrimitiveClass("Integer")`；不是包装类的类对象（`IInteger` 的）被拒 |
| `TestANameIsWhatAnswersAndWhatIsLookedUp` | `GetCanonicalName` 是完全限定名、`ForName(它)` 查回同一个类、不认识的名字被拒 —— 这一条抓到 §5.35 |

变异 4 组（`mut80.py`）：`GetCanonicalName` 改回 `name = mName` → 红；`GetComponentType` 答
自己 → 红；`GetWrapperClass` 的 `CInteger` 分支改写 → 红；**把「不是 coclass 就拒」那句
摘掉 → 绿**，是等价变异（名字链对 `IInteger` 本来就不匹配，落到同一个拒答上）。

**第三批又三条（15 → 18 例）**：

| 用例 | 问的是什么 |
|---|---|
| `TestAnInterfaceKnowsItsObjects` | 接口类对象对实现它的对象答真是实例；对文本答假；**对 `nullptr` 答假** |
| `TestAsSubclassAnswersWhatIsOneAndRefusesWhatIsNot` | `CInteger` 的类 `AsSubclass(IInteger 的类)` 答自己（同一个类对象）；反过来被拒（`E_CLASS_CAST_EXCEPTION`） |
| `TestTheModifiersOfAKindOfClass` | coclass 的 `PUBLIC` 位亮、`INTERFACE`/`ABSTRACT` 位暗；interface 三个位都亮 |

**两条 java 事实（我第一版写错、被实现纠正的，记下来免得再犯）**：
1. **`Class.isInstance(null)` 答 `false`** —— 只有**转型**允许 null 穿过（`Cast(null)` 答 NOERROR），
   「是不是实例」问 null 答假。我第一版写成「null 是一切类型的实例」，错。
2. **`asSubclass` 的方向**：java 的签名是 `this.asSubclass(supertype)`，要求**被调用的这个类
   是参数类的子类型**，答回自己。所以 `CInteger 的类 .asSubclass(IInteger 的类)` 成功、
   反过来 `ClassCastException`。我第一版把方向写反了。

变异 3 组全红（`mut80.py`）：`AsSubclass` 不再问可赋值、`IsInstance` 一律答真、
coclass 的 `GetModifiers` 答 0。**`GetModifiers` 那一组第一版没抓住** —— 我的断言只查
「`INTERFACE`/`ABSTRACT` 位为 0」，0 也满足；补上「`PUBLIC` 位必须亮」之后才红
（也是「用例只断言了一面」的老毛病）。

### 6.24 CArrayDeque 与 JDK 的 java.util.ArrayDeque 逐条对照（2026-10-26，77 行）

`testArrayDeque` 13 → 15 例。真值机是本机 JDK 17 的 `java.util.ArrayDeque`（这一类里没有 Android 的改动，
照第四十一批以来的老规矩直接当真值）：探针 `/home/xilong/hd8t/tmp/jprobe/ADQ66.java` → `adq66.txt`，
**77 行全部进表**。每一行是一串步骤，每一步一个回答：

```
n / nr:K / nc:1,2      三种造法（无参、带 room、由集合造）
af al a of ol o pu     六个入口（AddFirst/AddLast/Add/OfferFirst/OfferLast/Offer/Push）
gf gl pf pl pe el      GetFirst/GetLast/PeekFirst/PeekLast/Peek/Element
rf rl rm pop           RemoveFirst/RemoveLast/Remove/Pop
pof pol po             PollFirst/PollLast/Poll
rfo rlo rb             RemoveFirstOccurrence/RemoveLastOccurrence/Remove(obj)
sz ie ct cl ta str     Size/IsEmpty/Contains/Clear/ToArray/ToString
aa / aas               AddAll(集合) / AddAll(自己)
ifk idk in ih ir       两个方向的走法，以及 Next/HasNext/Remove
```

**75 行逐条相同，只有「空 deque 自己加自己」那两行不同**（§5.36），改完 77/77。

几个写表时定死的 java 事实（写同类测试会再用）：

- **往里放「没有」一律 NPE**（af/al/a/of/ol/o/pu/aa 九处），而 **`contains(null)`/`remove(null)`/
  `removeFirstOccurrence(null)` 答 false**（它们只管比，不比空的）——与第四十四批 LinkedBlockingDeque 同一条；
- **由集合造的时候碰上「没有」是 NPE，且先前那些已经放进去了**（`aa:1,~` → NPE 之后 size 1）；
- 空的时候 `getFirst/getLast/element/removeFirst/removeLast/remove/pop` 答 `NoSuchElementException`，
  而 `peek*/poll*` 答「没有」；
- **`toString` 里的自身元素写成 `(this Collection)`**（`ad:d` 那一行：`[1, 2, (this Collection)]`），
  `toArray` 交出的就是那个对象本身；
- 走法上 `remove()` 在没 `next()` 过时答 `IllegalStateException`，同一个位置删两次也是；
- **`nr:` 的负数与 0 都造得出来**（容量只是提示，java 的 `ArrayDeque(int)` 也是照 8 起）；
- 一圈绕回来之后（先进二十个、再进八个、再从头取三个、再从头上进两个）次序照旧 —— 这条钉的是
  `SlotOf` 的掩码与 head 的归零。

**走法被改动之后的行为没有进表**：JDK 17 的 `ArrayDeque` 走法在「造好之后队列被改过」时并不总是抛
`ConcurrentModificationException`（实测 `it.next(); d.add(4); it.next()` 照答下一个），与这一边
「一律答 CME」不同。这是既有的设计差别（既有的 `TestAWalkIsRefusedOnceTheDequeIsChanged` 锁的就是这一边的
契约），本批不改、也不进真值表，记在这里备查。

### 6.25 CBase64 与 JDK 的 java.util.Base64 逐条对照（2026-10-26，127 行）

`testBase64` 16 → 17 例。真值机是本机 JDK 17 的 `java.util.Base64`（harmony-tests 里没有这一类，
这一批的对照不挂在「迁移」上，只借它的机器）：探针 `/home/xilong/hd8t/tmp/jprobe/B64_67.java` →
`b64_67.txt`，**127 行全部进表**。每一行一次完整的运行，答案一律是十六进制字节（编码器的输出、解码器的
输入都这么写，免得换行与空格混进表里）：

```
e / eu / en / em / emN / emb   基本 / URL / 无 padding / MIME / MIME 行长 N / 分隔符含字母（拒）
es                             encodeToString
et:HEX,SIZE                    编进一支给定大小的数组，答用掉几个
d / ds / du / dm               基本 / 基本（字符串）/ URL / MIME 解码
dt:TEXT,SIZE                   解进一支给定大小的数组，答用掉几个
```

`HEX` 里 `41*100` 是一个字节重复，`TEXT` 里 `\r` `\n` `%20` 各代表它们自己。

**127 行逐条相同，没抓到缺陷。** 被钉住的 java 事实（写同类测试会再用）：

- `encode(new byte[0])` 是**空数组**，不是 `==`（`e:` 那几行）；
- **解码器容许末尾缺 padding**：`AA`→1 字节、`AAA`→2、`AB`→1（末四位丢掉，所以是 `00`）、`ABC`→2；
  而 `AAAAA`（4 个一组之后剩 1 个）被拒；
- **padding 之后还有东西一律拒**（基本与 MIME 都是：`AA==AA==`、`AA=A`、`A===`、`====` 全 IAE），
  但 MIME **容许 padding 之后只有被它忽略的字符**（`AA==` 后接空格 → `00`）；
- **MIME 解码器忽略字母表之外的一切**：`!!!!` → 空、`AA!!==` → `00`、只有一个空格 → 空；
  基本解码器一个都不忽略（空格的任何位置都 IAE）；
- 两个字母表互不收：基本解码器拒 `-_8=`，URL 解码器拒 `+/8=`；
- `getMimeEncoder(lineLength, sep)`：**lineLength 先向下取整到 4 的倍数**（6 → 4，所以 `em6` 每 4 个
  字符换一行）；**lineLength 不比 0 大时退回 RFC4648 基本编码器**（0 与 2 都答不换行的基本输出）；
  分隔符里含字母表字符 → IAE；
- 编/解进调用方给的数组：装不下 → IAE（`et:00,3`、`dt:AA==,0`）；装得下 → 答用掉的个数
  （`et:41*100,140` → 136，`et:,1` → 0）。

**变异十二组，十一组立刻转红，剩下一组补了五条规格才红**（`/home/xilong/hd8t/tmp/mut_b64.py`）：
行长不向下取整（这一组的表现是**卡住**，rc=124）、末段永不加 padding、MIME 不再忽略字母表外的字符、
MIME 不再容许 padding 之后的杂字、缺 padding 直接拒、基本解码器改用 URL 表、URL 解码器改用基本表、
编码器一律用基本字母表、不给换行符留位置（rc=134）、编/解进装不下的数组不拒（rc=134）。

绿的那一组是「最后一段整行之后多写一个换行符」：第一版真值表里**没有「最后一段恰好是整行、后面又正好
没有零头」的输入**（`em:41*57` 与 `em:41*114` 是 76 个字符整行、`em4:41*3` 与 `em4:41*6` 是 4 个字符
整行），补上之后转红。**这是第五十九、六十、六十一批那条「变异不转红先想这一族问到了没有」的又一次印证。**

测试侧的一个坑：`String out;` 是**空引用**，`out.string()` 答的是 `NULL` 而不是空串，所以累加器一律从
`String out("")` 起（第一版 8 行「答案为空」全红，就是因为这个）。

### 6.26 CObjects 与 JDK 的 java.util.Objects 逐条对照（2026-10-26，82 行）

新建 `test/libcore/como/util/objects`（`testObjects`，2 例）。真值机是本机 JDK 17 的 `java.util.Objects`：
探针 `/home/xilong/hd8t/tmp/jprobe/Obj68.java` → `obj68.txt`，**82 行全部进表**。

问到的面（一行一问一答）：

```
eq:a,b          equals（没有/没有、一个没有、同值不同盒、跨类型）
dq:a,b          deepEquals（数组、嵌套数组、长度不同、数组与不是数组的）
hc / h / h1 / h2  hashCode、hash()、hash(a)、hash(a, b)（含「没有」）
ts / tsd        toString、toString(o, default)
cmp / cmn       compare（自然序比较器 / 比较器为空）
rn / rnm        requireNonNull（两种）
isn / nn        isNull / nonNull
ci / cft / cfs  checkIndex、checkFromToIndex、checkFromIndexSize（含 Integer 两头的极值）
```

数组用 `A(v,v,...)` 写，可以嵌套；COMO 侧由 `CoreUtils::Box(Array<IInterface*>)` 造 `CArray` —— **空的数组
要自己 `CArray::New`**，因为 `CoreUtils::Box` 对空数组答 nullptr（它要靠第一个元素问出数组的接口），
第一版没有这一支，于是 `dq:A(),A(1)` 变成了「两个空指针」，那组变异因此假绿。

**81 行逐条相同，只有 `cfs:1,0,-2147483648` 那一行不同**（§5.37），改完 82/82。

被钉住的 java 事实（写同类测试会再用）：

- `hash()` 是空数组的哈希，答 **1**；`hash((Object) null)` 是 31；`hash(1, null)` 是 992；
- `hashCode(null)` 答 0，`hashCode(Integer)` 就是它装的那个数；
- `toString(null)` 答 `"null"`，`toString(null, d)` 答 d；
- `deepEquals` 对**同一长度的数组**逐个元素比，可以嵌套；长度不同答假；数组与不是数组的答假；
  （COMO 只有一种数组，java 的「primitive 数组 vs 包装数组」那一层没有对应物，实测 JDK 17 的
  `deepEquals(new int[]{1}, new int[]{1})` 也答真 —— 它自己就按元素比）
- `checkIndex(index, length)`：`0 == length` 时任何下标都拒（`ci:0,0`）；
- `checkFromToIndex` 允许 `from == to`（空窗口），`to == length` 也算在内；
- `checkFromIndexSize` 的 `size` 可以是 0，但 `from == length` 与 `from > length` 有别：前者收下，后者拒；
  三个都是 `Integer.MAX_VALUE` 的组合里，`size` 是 `MAX` 而 `from` 非 0 的一律拒。

**一处记下来、没进表**：`Objects.hashCode("abc")` 两边不是一个数 —— java 是 96354（31 进制），这一边的
`String` 哈希是 BKDR（§8 已记的家族差别），所以表里只问整数。

### 6.27 CStringJoiner 与 JDK 的 java.util.StringJoiner 逐条对照（2026-10-26，52 行）

`testStringJoiner` 4 → 5 例。真值机是本机 JDK 17 的 `java.util.StringJoiner`：探针
`/home/xilong/hd8t/tmp/jprobe/SJ69.java` → `sj69.txt`，**52 行全部进表**。

问到的面：两种构造器（只有分隔符 / 分隔符+前缀+后缀）、`add`（含「没有」与空文本）、
`setEmptyValue`（含再设一次、设成空串）、`toString`、`length`、`merge`（空的对空的对、
带前缀后缀的、合并自己、连着合并两次、被合并的是空的、**合并进来的是别人已经拼好的那一整段**）。

**52 行逐条相同，没抓到缺陷。** 被钉住的 java 事实（写同类测试会再用）：

- 空的 joiner 的 `length` 是 `prefix.length() + suffix.length()`，`toString` 是 `prefix + suffix`；
  设了 `emptyValue` 之后两者都跟着它走；一旦 `add` 过，`emptyValue` 就再也不作数；
- `add(null)` 写的是四个字符 `null`，`add("")` 什么都不写（`length` 仍是 0）；
- **`merge` 拿的是别人拼好的那一整段内容**（去掉它的前缀），所以 `["1","2"]` 被合并进来是一个
  元素 `1,2` 而不是两个：`a:9` 之后合并 `1,2` 得到 `9,1,2`（长度 5），不是 `9,1,2` 的三个元素；
- 合并一个空（`value == null`）的 joiner 什么都不做，哪怕它设了 `emptyValue`；
- **合并自己**把内容再接一遍：`1,2` → `1,2,1,2`（带前缀后缀的是 `[1,1]`）；
- 三种构造参数为「没有」一律 NPE，`setEmptyValue(null)` 也是 NPE。

变异十二组全部转红（`/home/xilong/hd8t/tmp/mut_sj.py`）：`length` 忘了加后缀、空的时候答 0、
空值不带后缀、合并时把别人的前缀也带上、合并空的也照样接、`add` 什么都不做、`emptyValue` 从不用、
空的时候只答前缀、写的时候不带后缀、第一个元素前多一个分隔符、分隔符为空也照调（段错误）、
后缀为空也照调（段错误）。

**一处脚本上的坑（与第三十七、四十一批同族）**：真值文件的字段分隔符不能用 `|` —— 这一批的规格里
`|` 是「形状的三段」的分隔符（`n3:,|[|]`），于是 `Q|spec|answers` 一解析就在第一个 `|` 处断开，
规格被截成 `n3:,`，跑起来段错误。改成 `#` 作外层分隔符、答案内部仍用 `|`，两者各管一头。

### 6.28 `Arrays.asList` 交出的那张单子与 JDK 逐条对照（2026-10-26，20 行）

`testArrays` 43 → 44 例。真值机是本机 JDK 17 的 `java.util.Arrays.asList`（harmony-tests 里没有这一类）：
探针 `/home/xilong/hd8t/tmp/jprobe/ASL70.java` → `asl70.txt`，**20 行全部进表**。每一行是一串步骤，
两边各自留着那支 `Integer[]` 与它上面的单子，答案里有一列是**数组本身**（看单子的改动有没有写穿）。

```
a:1,2,3        造数组与单子（a 是空数组）      arr  数组现在装的是什么
gt / st        Get / Set（Set 答旧值）          sz / ie  大小 / 是否为空
add / adi      Add(e) / Add(index, e)           rm / rmi  Remove(obj) / Remove(index)
cl             Clear                            ct / io   Contains / IndexOf
ta / str       ToArray / ToString               lk in ih ir  走法、Next、HasNext、Remove
sub:f,t        SubList                          sset:i,v      通过窗口 Set
```

**改前 5 行红、改后 20/20**（§5.38 那五处）。被钉住的 java 事实：

- `get`/`set` 越过数组两头都答 ArrayIndexOutOfBoundsException，`set` 写穿到数组上（`arr` 跟着变）；
- `add`/`add(index)`/`remove(obj)`/`remove(index)`/`clear` 一律 UOE；
- **`iterator().remove()` 无论走没走过都是 UOE**（java 给这张单子的是它自己的 `ArrayItr`），而
  一般的 `AbstractList.Itr` 在没走之前是 IllegalStateException —— 两个码不一样，是两件事；
- `contains(null)` / `indexOf(null)` 答 false / -1（不 NPE）；
- `subList(1,3)` 的 `set` 写穿到数组上，`subList(2,1)` 答 IllegalArgumentException，窗口越界答
  IndexOutOfBoundsException；
- `toString` 是 `[1, 2, 3]`，`toArray` 是一份拷贝（改它不动数组）。

**这一批抓到的五处都是「丢掉底下那个的回答」这一族**（第三十四批的 `AddAll`、第四十五/四十九批的走法
也是同一族），值得记下来当下一个批次的线索：凡是 `x->Y(); return NOERROR;` 的地方都要问一句 Y 拒绝了
怎么办。

### 6.29 只读单子（Collections.unmodifiableList）与 JDK 逐条对照（2026-10-26，27 行）

`testCollections` 11 → 12 例。真值机是本机 JDK 17 的 `Collections.unmodifiableList`：探针
`/home/xilong/hd8t/tmp/jprobe/UC71.java` → `uc71.txt`，**27 行全部进表**（20 行用 `ArrayList` 造、
7 行用 `LinkedList` 造 —— 后者才走到 `UnmodifiableList`，前者走到 `UnmodifiableRandomAccessList`）。

```
a:1,2,3 / b:1,2,3   ArrayList / LinkedList 造的单子与它上面的只读视图（a、b 是空的）
arr                 底下那张单子现在装的是什么（看有没有写穿）
gt st sz ie cl      Get / Set / 大小 / 是否为空 / Clear
add adi rm rmi      Add(e) / Add(i,e) / Remove(obj) / Remove(i)
ct io ta str        Contains / IndexOf / ToArray / ToString
lk in ih ir         走法、Next、HasNext、Remove
li lin lir lis lia  列出走法、Next、Remove、Set、Add
sub:f,t             只读视图上的窗口          ssz sget sst sadd srm ssub  那张窗口自己
```

**改前 5 行红（其中两行是段错误）、改后 27/27**（§5.39 那两处）。被钉住的 java 事实：

- 只读视图的 `get`/`contains`/`indexOf`/`toArray`/`toString`/`size` 照常答，越界答
  IndexOutOfBoundsException；
- `set`/`add`/`add(i)`/`remove(obj)`/`remove(i)`/`clear` 一律 UOE，底下的单子一个元素都不变
  （`arr` 那一列守着这一点）；
- 两个走法的 `remove` 都是 UOE（`iterator().remove()` 还没 next 过也是 UOE，与定长单子那条同族），
  而 `listIterator().set()/add()` 也是 UOE；
- 窗口：`subList(1,3)` 的大小是 2、`toString` 是**整张单子**的 `[1, 2, 3]`（java 的
  `unmodifiableList.subList()` 的 toString 走的是底下那张 list 的），窗口的 `set`/`add`/`remove` 也是 UOE，
  窗口上再开窗口可以；
- `subList(2,1)` 答 IAE、`subList(-1,2)` 与 `subList(0,9)` 答 IOOBE、`subList(0,0)` 是空窗口、
  `subList(0,3)` 是整张；被拒之后再去问那张窗口（表里紧接着问 `ssz`）java 答 NPE。

**这一批的教训与上一批同族**：`x->Y(); ...; return NOERROR;` 与「对出参引用用 `VALIDATE_NOT_NULL`」
都会把拒绝吞掉，前者的症状是「答了办成、交出去一个空」，后者是「这个入口从来没能用过」。

### 6.30 CStringTokenizer 与 JDK 的 java.util.StringTokenizer 逐条对照（2026-10-26，24 行）

`testStringTokenizer` 12 → 13 例。真值机是本机 JDK 17 的 `java.util.StringTokenizer`（这一类也没有
Android 的改动）：探针 `/home/xilong/hd8t/tmp/jprobe/ST72.java` → `st72.txt`，**24 行全部进表**。

```
c:text@marks      一个走法（@ 分两段，~ 是「没有」）      cr:text@marks  把标记也当部分交出来
nt                 NextToken                             ntd:marks      换一套标记再取
ne                 NextElement                           hm  hn         还有没有下一个
ct                 CountTokens（不移动走法）
```

**逐条相同，没有抓到缺陷**（第二轮补了两行才把一组变异钉住，见下）。被钉住的 java 事实：

- **标记是「一组字符」而不是「一段文字」**：断开标记与文字里出现的次序无关；
- 开头与结尾的标记不算部分（`" a  b "` 只有 a、b 两个）、连续标记也不产生空部分；
- **`returnDelims` 把每一个标记也当一个部分交出来**（`"a,,b"` 是 a、`,`、`,`、b 四段），
  而全是标记的文字在有这一位时仍交出那些标记、没有这一位时是 0 段；
- **`nextToken(marks)` 换掉的标记是永久的**（下一问接着用新的那一套），而且换之前如果问过
  `hasMoreTokens`，它算出来的位置要作废重算 —— 这一条只有「上一问是 `hm`」才看得出来：
  24 行里的 `c:,a@ ;hm;ntd:,;nt;nt` 一行就是为它加的（少了这一行，`mDelimsChanged` 那组变异是绿的）；
- **`countTokens` 不移动走法**（连问三次都答 2），且只数**剩下的**（取走一个之后答的是剩下的个数）；
- 走完之后 `nextToken`/`nextElement` 答 `NoSuchElementException`，`hasMoreTokens`/`hasMoreElements`
  答 false 而不抛；
- **空文字 0 段**；**空标记集等于「没有标记」**（`"abc"` 配空标记是 1 段 `abc`）；
- `nextElement` 与 `nextToken` 走的是同一个位置（两问一先一后就是两个部分）。

变异七组全部转红（`/home/xilong/hd8t/tmp/mut_st.py`）：跳过该交出来的标记、标记在手边却不交、
换掉的标记立刻作废、counting 从开头数起、永远答「还有下一个」、部分从开头算起、最宽的标记算成最窄。
其中「标记在手边却不交」那一组的症状是**跑不完**（`countTokens` 的循环原地打转，rc=124），
单跑要给 timeout 才报得出来。

**一处记下来不改的差别**（§8 第 11 条）：`new StringTokenizer(text, null)` 两边都答 NPE，但**答在
不同的调用上** —— java 在构造器里收下（`delimiters = null` 就是「没有标记」），要到第一次问
`hasMoreTokens`/`nextToken` 才在 `skipDelimiters` 里 NPE；这一边构造器就拒绝。两边造出来的东西
都不可用，差别只是「什么时候拒」，所以没有改，也没有进表（进表的那一行只能显示这个时机差）。

### 6.31 CObservable 与 JDK 的 java.util.Observable 逐条对照（2026-10-26，15 行）

`testObservable` 2 → 3 例。真值机是本机 JDK 17 的 `java.util.Observable`（deprecated 但行为定得死）：
探针 `/home/xilong/hd8t/tmp/jprobe/OB73.java` → `ob73.txt`，**15 行全部进表**。这一张表问的不是返回值，
而是**观察者被告知了什么、按什么次序被告知**（答案里那一列写成 `3:~,2:~,1:~`），所以两边各写一个
按编号记名字的观察者，把每次 `update` 记进一个共享的日志，`lg` 这一步把日志取走并清空。

```
o:1,2 / do:1 / dos   加 / 逐个删 / 全删（编号是观察者的名字，造一次就一直用）
sc / cc / hc         SetChanged / ClearChanged / HasChanged
no / noa:7           通知（不带参数 / 带 7，~ 是「没有」）
co / lg              有几个 / 取走告知日志
selfdel:1            那个观察者在下次被告知时把自己删掉
addnew:1,3           那个观察者在下次被告知时把 3 加进来
```

**逐条相同，没有抓到缺陷。** 被钉住的 java 事实：

- **告知的次序与登记的次序相反**（`o:1,2,3` 告知时是 3、2、1）—— 这是 java 的 `Observable` 故意反过来走的；
- 没有 `setChanged()` 就什么都不告知，**且 `hasChanged` 在告知之前就被清掉**（所以告知完了问是 false，
  告知途中再来一次也不告知）；
- 同一个观察者加两次只算一个；删一个没加过的什么都不变；全删之后是 0；
- **观察者在被告知时把自己删掉是可以的**（java 先把数组抄一份再走），这一轮它照样收到、下一轮就没有；
- **在被告知时加进来的观察者收不到这一轮**（同上，抄的那份里没有它），下一轮收得到；
- `notifyObservers()` 与 `notifyObservers(null)` 一样（参数是「没有」）；
- 顺序只跟登记次序有关：`o:2,1` 告知时是 1、2。

变异八组全部转红（`/home/xilong/hd8t/tmp/mut_ob.py`）：按登记的次序告知（而不是反过来）、告知后不清
`mChanged`、不检查 `mChanged` 就告知、同一个观察者能加两次、删一个变成全删、全删变成不删、`hasChanged`
永远答 false、`countObservers` 永远答 0。

**这一批没有任何实现改动**：`Observable.cpp` 早就是照 java 写的（连「先抄一份再反过来走、抄完就清
`mChanged`」这条都对），所以只补了表与变异。

### 6.32 补上 `Collections::Sort`（2026-10-26，6 例）

全树原本**没有任何排序**：`Collections` 与 `Arrays` 里都没有 `Sort`（`grep Sort libcore/inc/como/util/*.h`
是空的），需要按大小排的地方只能自己写。这一批补上 java 的 `Collections.sort(list)` 与
`Collections.sort(list, cmp)` 的对应物：

```cpp
static ECode Sort(IList* list, IComparator* comparator);
```

`comparator` 为空时用元素自己的次序（`IComparable::Probe`，拿不到答 `E_CLASS_CAST_EXCEPTION`）。
做法照 java：先把单子抄进一支数组、在数组上排、再逐个写回单子的那些位置 —— 于是

- **一个写不进去的单子（只读视图、定长数组视图之外的）被第一次写拒掉，且什么都没改**；
- `Arrays.asList` 交出来的定长视图**写得进去**（它的 `set` 是允许的），所以排完之后数组跟着变；
- 空单子与只有一个元素的单子不动（连 `get` 都不问）；
- **次序是稳定的**：比较器说两个一样时保持原来的先后（归并排序，两边一样时先取左边那一半）。

判据的期望值全部来自本机 JDK 17 的同一批操作（探针 `/home/xilong/hd8t/tmp/jprobe/SORT74.java`）：

```
[3,1,2]                        -> 1,2,3
[5,3,5,1,3]                    -> 1,3,3,5,5
[21,11,22,12] 按十位比         -> 11,12,21,22   （稳定）
[21,11,22,12] 反序             -> 22,21,12,11
[] / [7]                       -> - / 7
Arrays.asList(new Integer[]{3,1,2}) 排完 -> 数组是 [1, 2, 3]
Collections.unmodifiableList(...)  -> UnsupportedOperationException，内容不变
40 个数 (i*7)%41 倒着放          -> 1..40
```

**一个「变异不转红」查清了是等价**：把归并里「右边剩下的一次抄完」那一句摘掉**看不出来** ——
每一半在递归里已经在 `all` 上排好，右边剩下的那几个的目标位置 `from + |L| + k + j` 正好等于它们
现在待的位置 `mid + k + j`（因为 `|L| = mid - from`），所以那一句是空转。左边剩下的那一句
不是 —— 摘掉立刻红。其余五组变异（并的时候平手先取右边、右边剩下的不抄、最后一个位置不写回、
没有次序的元素直接放行、空单子也去排）全部转红（`/home/xilong/hd8t/tmp/mut_sort.py`）。

### 6.33 两个简单条目与 JDK 的 AbstractMap.SimpleEntry / SimpleImmutableEntry 逐条对照（2026-10-26，17 行）

`testSimpleEntry` 8 → 9 例（一张表把两个类一起问完，因为它们的契约在 `IMapEntry` 上）。真值机是本机
JDK 17 的 `AbstractMap.SimpleEntry` 与 `SimpleImmutableEntry`：探针
`/home/xilong/hd8t/tmp/jprobe/SE75.java` → `se75.txt`，**17 行全部进表**。

```
n:k,v / ni:k,v   造一个可变 / 不可变的条目      ncopy  照现有条目再造一个
gk gv            键 / 值                        str  hc  文本 / 哈希
sv:v             SetValue（答旧值）             eq / eqi / eqn  与可变条目 / 与不可变条目 / 与不是条目的东西比
hm:k,v,..        一张表                          es  en     表的条目视图与下一个条目
get:k            表里这个键现在是什么
```

**逐条相同，没有抓到缺陷。** 被钉住的 java 事实：

- 两个类的 `equals` 都只比键与值（可变与不可变**互相**相等）；与不是条目的东西比是 false；
  键与值都对调（`n:1,2;eq:2,1`）是 false；
- `hashCode` 是 `键的哈希 ^ 值的哈希`（`1,2` → 3，`~,~` → 0，`-1,0` → **-1**）；
- `toString` 是 `键=值`，没有键或值的时候写的是 `null`（java 的字符串拼接），而 `gk`/`gv` 那一列
  交的是「没有」（表里写成 `~`）—— 同一个「没有」在两种回答里写法不同，凑成一行就会看错；
- **`SimpleEntry.setValue` 答的是旧值**，可以设成「没有」（`3=null`，哈希 3）；
- **`SimpleImmutableEntry.setValue` 一律 UOE 且值不变**，但它的 `equals`/`hashCode`/`toString` 与
  可变那个完全一样；
- 表的条目视图交出来的条目**写穿到表上**：`sv:9` 之后 `get:1` 是 9，条目自己的哈希也跟着变成 8；
- 从一张表走出来的是登记次序（`hm:1,2,3,4` 的第二个条目是 `3=4`）。

变异六组全部转红（`/home/xilong/hd8t/tmp/mut_se.py`）：`equals` 只比键、哈希只算键、文本用冒号连、
`setValue` 答新值、不可变的那个允许改、`GetKey` 答成值。

### 6.34 ByteBuffer 的状态机与 JDK 逐条对照（2026-10-26，24 行）

`testByteBufferViews` 15 → 17 例。真值机是本机 JDK 17 的 `java.nio.ByteBuffer`：探针
`/home/xilong/hd8t/tmp/jprobe/BB76.java` → `bb76.txt`，**24 行全部进表**（另加一例专门钉住字符宽度，
见下）。

```
al:n     造一个 n 字节的缓冲                cap pos lim rem hr   它说的那几个数
pos:n  lim:n      设位置 / 设上限           fl rw cl mk rs       翻过来 / 回到头 / 清空 / 记号 / 回记号
p:v  g            Put(byte) / Get()         pi gi pl gl ps gs pc gc   各类数值的写入与读出
cp                把没读的挪到头上           dp  Duplicate         b0  回到被复制的那一个
ro                AsReadOnlyBuffer
```

**23 行逐条相同**（`fl`/`rw`/`cl`/`mk`/`rs`、两种上限拒绝、越界读写、compact、duplicate 共享内容
而位置各自独立、只读缓冲的拒绝都对）。**第 24 行不同，查清是契约文档写错了**（§8 第 12 条）：
`IByteBuffer.cdl` 的 `GetChar`/`PutChar` 写着「两个字节」，而实现取的是**四个字节**、位置也前进四个。
四个才是这一边的用法：COMO 的 `Char` 是一个码点而不是 java 的两字节单元，`AsCharBuffer` 那一边的
`余量 / 4` 早就是既有用例钉着的（`EXPECT_EQ(remaining / 4, CapacityOf(mCharBuffer))`）。所以这一批
**改的是文档**（四处「两个字节」改成四个、并写明为什么），另加一例把「四字节」钉住：
`ACharTakesFourBytesHereBecauseACharIsACodePoint`。

变异六组全部转红（`/home/xilong/hd8t/tmp/mut_bb.py`）：翻过来时上限取容量、回到头时不动、回到记号时
不动、位置越过上限照样收、上限越过容量照样收、compact 之后位置不挪到剩下那些的后面。

### 6.35 一个字节缓冲的几种视图与 JDK 逐条对照（2026-10-26，28 行）

`testByteBufferViews` 16 → 18 例。真值机是本机 JDK 17 的 `ByteBuffer.asIntBuffer()` / `asShortBuffer()`
/ `asLongBuffer()` / `asCharBuffer()` 与它们的只读副本：探针
`/home/xilong/hd8t/tmp/jprobe/BV77.java` → `bv77.txt`，**28 行全部进表**。

```
al:n           造一个 n 字节的缓冲              b0  回到它（离开视图）
vi vs vl vc    它的 int / short / long / char 视图（并转过去）
pv:v  gv       当前缓冲按自己的宽度写 / 读一个值
g gi gl gs gc  字节缓冲自己的几种读法
cap pos pos:n lim lim:n rem hr       状态机说的那几个数
fl rw cl                             翻过来 / 回到头 / 清空
ro             当前缓冲的只读副本（并转过去）
```

**28 行逐条相同，没有抓到缺陷。** 被钉住的 java 事实：

- 视图的容量是「字节缓冲此刻**剩下**的那些」按宽度除下去（`al:8` 的 int 视图容量 2、short 4、
  long 1）；位置 4 上再取 int 视图容量是 1；**除不尽就舍掉**（9 个字节的 int 视图容量还是 2）；
- 视图的位置 / 上限与字节缓冲**各自一份**，内容却是**同一块**：视图写进去的、回到字节缓冲按自己的
  读法读出来是同一个数（int 视图写 7、8 → 字节缓冲 `getInt` 得 7、8；short 视图写 1、2 → `getInt`
  得 65538；long 视图写 4294967296 → `getLong` 得同一个数；char 视图写 65 → `getChar` 得 65）；
- 视图的 `flip`/`clear` 只改自己（`clear` 之后位置 0、上限回到容量，字节缓冲不动）；
- 视图上的越界两种说法：`lim:3`（超过容量）答 IllegalArgumentException，第三个 `put` 答
  BufferOverflowException，`lim:0` 之后 `get` 答 BufferUnderflowException；
- **只读是一路传下去的**：字节缓冲的只读副本上再取 int/short/long 视图，写进去答
  ReadOnlyBufferException（视图自己 `asReadOnlyBuffer()` 之后再写也是）；读还是照常。

变异四组全部转红（`/home/xilong/hd8t/tmp/mut_bv.py`）：int 视图容量按 2 字节算、short 视图按 4 字节算、
long 视图按 4 字节算、视图不照抄底下那个的只读位（于是只读缓冲的视图让人写进去）。

**这一批的「读只读位」那一组值得一提**：`ByteBufferAsIntegerBuffer::Constructor` 里
`bb->IsReadOnly(mIsReadOnly);` 是**丢掉返回值**的一问（与第 70/71 批那一族同形），但 `IsReadOnly`
这一边不会失败，所以行为是对的；把那一句换成 `mIsReadOnly = false` 时，新加的四行只读用例立刻转红，
说明判据真的压在这一位上。

### 6.36 补上 `Collections::BinarySearch`（2026-10-26，2 例）

与 §6.32 的 `Sort` 配套：全树原本也没有对**单子**的二分查找（`Arrays` 那边有，单子这边没有）。补上

```cpp
static ECode BinarySearch(IList* list, IInterface* key, IComparator* comparator, Integer& index);
```

答的是 java 的那个编码：找到了答它在的位置；没找到答 **-(该插的位置) - 1**，所以答案永远不是单子里
的一个位置（这就是 java 用负数区分「没有」的办法）。比较器为空时用元素自己的次序。

判据的期望值来自本机 JDK 17 的同一批操作（探针 `/home/xilong/hd8t/tmp/jprobe/BS78.java`）：

```
[1,3,5,7] 查 0..8   -> -1,0,-2,1,-3,2,-4,3,-5
[7,5,3,1] 反序查 0..8 -> -5,3,-4,2,-3,1,-2,0,-1
空单子查 5          -> -1
[5] 查 5 / 4 / 6    -> 0 / -1 / -2
空指针单子          -> NullPointerException（这一边 E_NULL_POINTER_EXCEPTION）
```

变异三组全部转红（`/home/xilong/hd8t/tmp/mut_bs.py`）：没找到时答 `-low` 而不是 `-low - 1`、
两个半边取反、空单子直接放行。

### 6.37 补上 `Collections` 剩下的七个工具（2026-10-26，5 例）

继 §6.32 的 `Sort` 与 §6.36 的 `BinarySearch` 之后，把 java 那一套里最常用的七个也补上（原本
一个都没有）：

```cpp
static ECode Fill(IList* list, IInterface* obj);
static ECode Copy(IList* destination, IList* source);
static ECode Min(ICollection* c, IComparator* comparator, AutoPtr<IInterface>& result);
static ECode Max(ICollection* c, IComparator* comparator, AutoPtr<IInterface>& result);
static ECode Rotate(IList* list, Integer distance);
static ECode Frequency(ICollection* c, IInterface* obj, Integer& count);
static ECode Disjoint(ICollection* c1, ICollection* c2, Boolean& result);
```

判据的期望值全部来自本机 JDK 17 的同一批操作（探针
`/home/xilong/hd8t/tmp/jprobe/CU79.java`）：

```
fill([1,2,3], 9)        -> 9,9,9        fill(空) -> 空     fill(Arrays.asList) -> 数组跟着变
copy([0,0,0,0], [5,6])  -> 5,6,0,0 且长度仍 4     copy([0,0], [5,6]) -> 5,6
copy([0], [5,6])        -> IndexOutOfBoundsException 且 [0] 一个字不动
copy(自己, 自己)        -> 原样
min/max([3,1,2])        -> 1 / 3     反序比较器 -> 3 / 1     空 -> NoSuchElementException
rotate([1,2,3,4], 1)    -> 4,1,2,3   -1 -> 1,2,3,4   6 -> 3,4,1,2   -9 -> 4,1,2,3   0 -> 不变
frequency([1,2,2,3,2], 2) -> 3   不在里面 -> 0   空 -> 0   「没有」也算一个 -> 1
disjoint({1,2},{3,4}) -> true   disjoint({1,2},{2,3}) -> false   有一个空的 -> true
```

几处按 java 抄下来的细节：`Copy` 只填目的地**前面那几格**、多出来的不动，目的地比源短就整批拒掉
**且一格都不写**；`Rotate` 把距离先按长度折回来再折成正的，然后按 java 的「成环」走法一格一格搬
（每一格恰好被搬一次）；`Frequency` 用 `Object::Equals`（于是「没有」与「没有」算相等）；`Disjoint`
走小的那一头、拿大的那一头问 `Contains`。

变异六组全部转红（`/home/xilong/hd8t/tmp/mut_cu.py`）：`Fill` 漏掉最后一格、`Copy` 不查长短、
`Min`/`Max` 反过来、`Rotate` 把负数当正数、`Frequency` 只认同一个对象、`Disjoint` 把「有一个是空的」
答成 false。

### 6.38 补上 `Collections` 的单元素工厂（2026-10-26，4 例）

与 §6.37 同一天补上的三个（原本只有 `CreateSingletonMap`）：

```cpp
static ECode CreateSingletonList(IInterface* obj, AutoPtr<IList>& list);
static ECode CreateSingletonSet(IInterface* obj, AutoPtr<ISet>& set);
static ECode CreateNCopies(Integer number, IInterface* obj, AutoPtr<IList>& list);
```

做法是把一个只装那一个的 `CArrayList` / `CHashSet` 用 §6.29 的 `CreateUnmodifiable*` 包起来 —— 与 java
那几个类（都长在 `AbstractList` / `AbstractSet` 上、只让读）在可观察面上一致；`CreateNCopies` 是一条
长度为 n 的只读单子（java 那边是**不真的放 n 份**的虚拟单子，这一边真放，n 很大时会占内存，
如实记在这里）。

判据的期望值来自本机 JDK 17 的同一批操作（探针 `/home/xilong/hd8t/tmp/jprobe/SG80.java`）：

```
singletonList(5)  -> 长度 1、get 得 5、contains(5) 真 / contains(null) 假、toString [5]
                     哈希 36（31 + 5）、add/set/remove 一律 UOE、与「另一个只装 5 的单子」相等
singletonList(null) -> 长度 1、contains(null) 真、get 得「没有」、toString [null]
singleton(5)      -> 长度 1、contains(5) 真 / contains(null) 假、toString [5]、哈希 5（集合的哈希是元素和）
                     add/remove 一律 UOE；singleton(null) 长度 1 且 contains(null) 真
nCopies(3, 7)     -> [7, 7, 7]、哈希 36742、set 答 UOE
nCopies(0, 7)     -> 长度 0   nCopies(-1, 7) -> IllegalArgumentException
nCopies(2, null)  -> [null, null]
```

**「没有」也算一个成员**（java 的 singletonList(null)/singleton(null) 都是长度 1、contains(null) 真），
这一边靠 `CArrayList` / `CHashSet` 都收 null 才对得上。

变异四组全部转红（`/home/xilong/hd8t/tmp/mut_sg.py`）：单个单子/集合不包只读就交出去、
`nCopies` 只拒 -2 以下、`nCopies` 少放最后一份。

### 6.39 再补四个：`AddAll`、`ReplaceAll`、`IndexOfSubList`、`LastIndexOfSubList`（2026-10-26，3 例）

```cpp
static ECode AddAll(ICollection* c, Array<IInterface*>& values, Boolean* changed);
static ECode ReplaceAll(IList* list, IInterface* oldValue, IInterface* newValue, Boolean& result);
static ECode IndexOfSubList(IList* source, IList* target, Integer& index);
static ECode LastIndexOfSubList(IList* source, IList* target, Integer& index);
```

判据的期望值来自本机 JDK 17 的同一批操作（探针
`/home/xilong/hd8t/tmp/jprobe/CU81.java`）：

```
addAll([1,2], 3,4) -> true，变成 1,2,3,4          addAll(什么都不给) -> false
addAll({1}, 1,2)   -> true，长度 2（1 已有，2 进去）
replaceAll([1,2,1], 1, 9) -> true -> 9,2,9        replaceAll(..., 5, 0) -> false，一个字不动
replaceAll(9, 9)          -> true（java 照样逐个放回，不因为「一样」就短路）
replaceAll([1,~,1], ~, 7) -> true -> 1,7,1        replaceAll([1,7,1], 1, ~) -> true -> ~,7,~
[1,2,3,1,2] 里找 [1,2] -> 0    找 [2,3] -> 1    找 [9] -> -1    找 [] -> 0    目标比源长 -> -1
找 [1,9] / [1,3]      -> -1（**第一格对上了、后面没对上，就不算站在那儿**）
lastIndexOf：找 [1,2] -> 3    找 [2,3] -> 1    找 [] -> 5（源的长度）    找 [1,9] -> -1
```

**「`replaceAll(old, old)` 答 true」** 值得记：java 不因为新值与旧值一样就短路，照样逐个 `set` 回去
并答「改过」。

变异五组，**第一次有一组是绿的**：把 `StandsAt` 的循环从「比整段」改成「只比第一格」，结果还是全绿 ——
因为表里那几个目标（`[1,2]`、`[2,3]`、`[9]`）都是**第一格就能定胜负**。补了 `[1,9]` 与 `[1,3]` 两行
（第一格对上、后面没对上）之后立刻转红。这是「变异不转红先想这一族问到了没有」的第六次，
记在这里。其余四组：`AddAll` 永远答 false、`ReplaceAll` 只数不写、`IndexOfSubList` 把「空目标」
答成 -1、`LastIndexOfSubList` 把「空目标」答成 0。

### 6.40 补上 `Collections::Shuffle`（2026-10-26，3 例）

```cpp
static ECode Shuffle(IList* list, IRandom* rnd);
```

照 java 的走法：从**最后一格**往下，每一格与「它及它前面那些格」里随机挑一格交换（随机对象说挑哪
一格）。这一条能给出**确定的判据**，是因为 `CRandom` 与 `java.util.Random` 是逐值相同的（第二十一批
那台真值机钉过 `nextInt(bound)`）：同一个种子、同一串调用，两边的置换一字不差。

判据的期望值来自本机 JDK 17 的同一批操作（探针 `/home/xilong/hd8t/tmp/jprobe/SH82.java`）：

```
seed 42  n=1..6 -> 1 / 1,2 / 2,1,3 / 4,2,1,3 / 2,3,4,5,1 / 2,1,5,6,4,3
seed  0  n=3..6 -> 3,2,1 / 4,1,2,3 / 5,3,2,4,1 / 5,2,3,6,4,1
seed  7  n=3..6 -> 1,3,2 / 1,2,4,3 / 5,4,1,3,2 / 4,1,2,3,6,5
seed 123 n=10   -> 7,9,2,5,10,4,1,8,6,3
同一个 Random 连洗两次（seed 42、n=5）-> 1,3,4,5,2（第二次接着第一次的随机序列走）
空单子 / 只有一个的单子 -> 不动     空指针单子或随机对象 -> NullPointerException
```

**「连洗两次」那一行是这一批的要点**：它同时钉住两件事 —— 随机对象的序列是接着走的（不是每次从头），
以及洗牌本身不是幂等的那种假实现（洗一次看不出来，连洗两次就露）。

变异三组全部转红（`/home/xilong/hd8t/tmp/mut_sh.py`）：最后一格不参与交换、随机数的上界少一格、
交换时选错了那一格。

### 6.41 CLinkedList 与 JDK 的 java.util.LinkedList 逐条对照（2026-10-26，77 行）

`testLinkedList` 64 → 65 例。这一类此前只有 jsr166 迁来的用例、**没有 java 真值表**。真值机是本机
JDK 17 的 `java.util.LinkedList`（同时当表、当队列、当双端队列用）：探针
`/home/xilong/hd8t/tmp/jprobe/LL83.java` → `ll83.txt`，**77 行全部进表**。表的骨架与 §6.9（ArrayDeque）
那一张相同（`n`/`nc` 两种造法、两端进出的十四个入口、按值删、`size`/`isEmpty`/`contains`/`clear`/
`toArray`/`toString`、`addAll` 四式、两个方向的走法与走法上的取删），再加**表自己的那几问**：

```
gt:i  st:i,v  adi:i,v  rmi:i     Get / Set / Add(index) / Remove(index)
io:v  lio:v                      IndexOf / LastIndexOf
li lin lir lis lia               列出走法、Next、Remove、Set、Add
sub:f,t 与 ssz sget sset ssadd srm   窗口与它上面的取、写、加、删
```

**77 行逐条相同，没有抓到缺陷。** 值得记的几条：

- **`LinkedList` 收「没有」**：`add(null)`、`addFirst(null)`、`offer(null)` 全部收下（与 ArrayDeque 正相反），
  `size` 跟着涨；`contains(null)`/`remove(null)` 也正常答；
- **`addAll(自己)` 不抛**：`[1]` 自己加自己是 `[1,1]`、`[1,2,3]` 是 `[1,2,3,1,2,3]`（java 17 的
  `LinkedList` 走下来没有 ConcurrentModificationException），这一边的走法是快照，答案一致；
- `addAll` 里装一个「没有」也收（`[1, null]`）；
- 表的下标越界答 IndexOutOfBoundsException（`gt:3` 在三个元素上），而队列那一头的 `remove()`/`getFirst()`
  空的时候答 NoSuchElementException；
- `Set(index)` 答旧值，`Remove(index)` 也答旧值；`Add(index)` 答空；
- 列出走法的 `set`/`add`/`remove` 各按 java 的位置规则走（`lin` 之后 `lir` 删的是刚交出来的那个、
  `lis` 换的也是它）；走到底再 `lin` 答 NoSuchElementException；
- 窗口（`subList`）是**视图**：`sset:0,9` 之后原来那张表的 `str` 跟着变；窗口两端不合法时三种回答与
  java 一致（`2,1` → IllegalArgumentException、`-1,2` 与 `0,9` → IndexOutOfBoundsException）；
- 两边取值的次序、`descendingIterator` 的次序、`toArray` 的次序都相同。

**一处测试侧自己的坑（差点当成缺陷）**：我在移植 ArrayDeque 那张表时把 `aa:~` 照抄成「把整个集合答
成空（null）」，而在 java 探针里 `~` 是**一个装着「没有」的集合**。ArrayDeque 那一台两边都答 NPE
（它不收「没有」），所以当时看不出来；LinkedList 收「没有」，于是 java 答 `true`/长度 1、这一边答
NPE —— 差异出在我的解释器，不在实现。把 `aa:~` 改成「一个装着「没有」的集合」之后 77/77。

变异三组，两组转红（`/home/xilong/hd8t/tmp/mut_ll.py`）：`IsElementIndex` 只要不是负数就算下标
（越界变合法，直接段错误）、从表尾往回走时少走一格；**绿的那一组是等价**：把 `index < (mSize >> 1)`
改成 `index + 1 < (mSize >> 1)` 只改变「从哪一头开始找」，找出来的结点是同一个（那是纯性能上的分岔）。

### 6.42 类型化缓冲自己的状态机与 JDK 逐条对照（2026-10-26，24 行）

`testTypedBuffers` 18 → 19 例。§6.34/§6.35 问的是「字节缓冲」和「字节缓冲上的视图」，这一批问的是
**自己 allocate 出来的** `IntBuffer`/`ShortBuffer`/`CharBuffer`/`LongBuffer`（`java.nio.IntBuffer` 那一族）：
探针 `/home/xilong/hd8t/tmp/jprobe/OTB84.java` → `otb84.txt`，**24 行全部进表**。

```
ai:n as:n ac:n al:n   某种缓冲 allocate n 个                    b0   回到造它的那一个
pv:v  gv              按自己的宽度写 / 读一个                     dp sl ro  duplicate / slice / 只读副本（并转过去）
gt:i  st:i,v          按下标取 / 写下标，都**不动位置**            cp   compact
pos pos:n lim lim:n cap rem hr   fl rw cl mk rs
```

**24 行逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- `gt:i`/`st:i,v` **不动位置**（`pos:1` 之后连取带写，位置还是 1；写进去的那个下标上读得回来）；
- `compact` 把没读的挪到头上、位置挪到剩下那些的后面、上限回到容量（4 格里读过 1 格 → 位置 1、上限 4、剩 3）；
- `duplicate` **内容同一块、位置与上限各自一份**（副本在位置 1 写进去，回到原来那个 flip 之后读得到）；
- `slice` 从**当前位置**开始、容量是剩下的那些，写进 slice 就是写进原来那个的下标（`pos:2` 的 slice 写 3 → 原缓冲 `gt:2` 得 3）；
- 只读副本上写答 ReadOnlyBufferException、读照常；
- 两种越界（满了再写 BufferOverflowException、空了再读 BufferUnderflowException）、`pos:5` 与 `lim:5`/`lim:-1` 答 IAE、没记号 `reset` 答 InvalidMarkException；
- 四种宽度各自成立（int/long/short/char 的 `cap` 与自己写进去的那个数）；空缓冲 `cap/lim/rem` 都是 0、`hr` 假。

变异三组全部转红（`/home/xilong/hd8t/tmp/mut_otb.py`）：compact 之后位置不挪到剩下那些的后面、
slice 不把当前位置算进起点、按下标读越过上限照样读。

### 6.43 按「最后读的排最后」存的 LinkedHashMap 与 JDK 逐条对照（2026-10-26，13 行）

`testLinkedHashMap` 24 → 25 例。这一类原先的用例问的是插入次序那一半，**access order**（
`new LinkedHashMap<>(16, 0.75f, true)`，读一次就把那一对挪到最后）只提过两次。真值机是本机
JDK 17：探针 `/home/xilong/hd8t/tmp/jprobe/LHO85.java` → `lho85.txt`，**13 行全部进表**。这一张表
每行都问**键的次序**（答案写成 `1,2,3`），因为那才是 access order 唯一看得出来的东西。

```
m / p          造一张「按最后读的排最后」的 / 一张普通的          ord   现在的键次序
mp:k,v  put    get:k 读        pia:k,v  putIfAbsent（答旧值 /「没有」）
ck:k  cv:v      containsKey / containsValue                      rm:k  删（答旧值 /「没有」）
```

**13 行逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- `get` 读到一个就把那一对挪到最后（`1,2,3` 读 1 之后是 `2,3,1`）；
- **`get` 一个不在里面的键不动任何东西**（`get:9` 之后次序照旧）；
- **`put` 一个已有的键也挪到最后**（`mp:3,31` 之后还是 `1,2,3`，因为 3 本来就在最后；再 `mp:1,11`
  就变成 `2,3,1`）；
- **`putIfAbsent` 撞上已有的键照样挪**（java 的默认实现先 `get` 一次，那一次就把它挪了），撞上
  不存在的键则新加到最后；
- `containsKey`/`containsValue` **不挪**；`remove` 之后重新 `put` 会加到最后；
- **普通的（按插入次序的）那张表，同样的 `get`/`put` 一步都不挪** —— 这一条是同一张表的第 12 行，
  用来把「开着 access order」与「没开」分开。

变异三组全部转红（`/home/xilong/hd8t/tmp/mut_lho.py`）：读到的那一对不挪到最后、没开 access order
的表也跟着挪、读一个不存在的键时挪了别的一对。

### 6.44 有上限、满了就丢最久没读的那一对的 LinkedHashMap（2026-10-26，10 行）

`testLinkedHashMap` 25 → 26 例。§6.43 问的是 access order 的排法，这一批问它的另一半：**
`removeEldestEntry`**（java 里写「最近最少读」缓存的固定写法 —— 子类答 `size() > cap`）。真值机是
本机 JDK 17：探针 `/home/xilong/hd8t/tmp/jprobe/LRU86T.java` → `lru86.txt`，**10 行全部进表**。

这一边照样用一个子类（`CappedMap : public LinkedHashMap`，覆写 `RemoveEldestEntry` 答 `size() > cap`），
与 java 探针里的匿名子类一一对应。**这里有一处子类化的坑**：`LinkedHashMap` 这一层没有实现
`ICloneable::Clone`（那是 coclass 才有的事），所以子类必须自己补一个（这一批补的是一律答 UOE），
否则 `new CappedMap(...)` 编不过 —— 编译器只说「抽象类不能 new」。

```
c:cap          造一张上限 cap 的表（按最后读的排最后 + 满了丢最老的）
mp:k,v get:k pia:k,v rm:k   同 §6.43       ord  键的次序      sz  有几对
```

**10 行逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- 满了之后每加一对就丢**最久没读的那一对**（`1,2,3` 加 4 → `2,3,4`，`get:1` 答「没有」）；
- 读一次不会触发丢弃（`get:2` 之后还是三对，只是次序变 `3,4,2`）；
- **换一个已有的键不丢**（`mp:5,51` 之后还是三对，`get:5` 得 51）；
- **`putIfAbsent` 撞上已有键也不丢**（只是把它挪到最后）；读一个不在里面的键更不动；
- 删掉一对再加一对，丢的是那时最老的那一对（`rm:4` 之后 `mp:6,60` → `2,5,6`）；
- 上限比实际多时一对都不丢（`c:10` 两对就是两对）。

变异三组全部转红（`/home/xilong/hd8t/tmp/mut_lru.py`）：一律不丢、丢最新那一对而不是最老的、
每张表每插一对就丢一对（把默认的 `RemoveEldestEntry` 改成 `true`）。

### 6.45 一对类型化缓冲的次序、同一与哈希与 JDK 逐条对照（2026-10-27，45 行）

`testTypedBuffers` 19 → 20 例。§6.42 问的是一个缓冲自己的状态机，这一张问**两个**缓冲之间的关系：
`hashCode`、`equals`、`compareTo`，六种类型（`IntBuffer`/`ShortBuffer`/`CharBuffer`/`LongBuffer`/
`FloatBuffer`/`DoubleBuffer`）各几行。真值机是本机 JDK 17：探针
`/home/xilong/hd8t/tmp/jprobe/TBH87.java` → `tbh87.txt`，**45 行全部进表**。

```
one row:  kind|bitsA|bitsB|at      kind 是 i s c l f d 之一，at 是两个缓冲各自的位置
answers:  hashA|hashB|equals|compare     compare 只写符号（-1 / 0 / 1）
```

数字一律**按位写**（十六进制）：float 与 double 只有这样才能把 NaN、以及带符号的零写得两边同一个意思。

**改前 45 行里 19 行红，改后 45/45。四处缺陷：**

1. `IntegerBuffer::CompareTo` 拿**差值**当答案（`Integer cmp = thisiv - otheriv;`）。差值会回转：
   `2147483647` 对 `-1` 差成 `-2147483648`，**符号反了**；`-2147483648` 对 `1` 同样反过来。
2. `LongBuffer::CompareTo` 同样是差值，而且**差值是 Long 却收进 Integer**：
   `4294967296` 对 `0` 截成 0，于是答「**一样**」；`2^48` 对 `0` 也是答 0。
3. `DoubleBuffer::CompareTo` 直接把两个数交给 `Math::Compare`，而那是 `Double.compare` 的语义
   —— **位比较把 `0.0` 与 `-0.0` 分开**。java 的 `DoubleBuffer.compareTo` 是先 `x == y` 就跳过，
   位只在「有一个不是数」时才问，所以 `0.0` 对 `-0.0` 答 **0**（不是 1）。
4. `FloatBuffer`/`DoubleBuffer` 的 `GetHashCode` 用 `static_cast<Integer>(f)` 收窄。C++ 里 NaN
   与超出 int 范围的数是**未定义**，这台机器答 `INT_MIN`；java 的收窄是**规定**的：不是数答 0、
   太宽答两头。于是 NaN 与 `±Infinity`、`2^32`、`2^64` 这些数上哈希差一整个 int。

两处改法都是**只比大小不比差值**（`(a < b) ? -1 : ((a > b) ? 1 : 0)`），与 java 的
`Integer.compare`/`Long.compare` 一字不差；第三处把 `x == y` 放到位比较之前；第四处各加一个
文件内的 `NarrowedToAnInteger`（不是数答 0、`>= 2^31` 答 `MAX_VALUE`、`<= -2^31` 答 `MIN_VALUE`）。

**一条被真值否掉的猜想（别再猜）**：我原以为 `FloatBuffer.hashCode` 用的是 `Float.floatToIntBits`
（`Float.hashCode()` 的写法），于是哈希表里那些小数会与收窄的结果不同 —— **实际 java 用的是朴素收窄
`(int)get(i)`**，`LongBuffer`/`DoubleBuffer` 也一样。测量：`1.5f` 答 32（= 31 + 1）、`1.5` 答 32、
`2^32` 当一个 long 答 31。所以这一族**只该修「收窄的语义」，不能改成按位**。

钉住的 java 事实：

- `compareTo` 只承诺**符号**，尾部答的是 `remaining` 之差（`[1]` 对 `[1,2]` 答 -1）；
- `FloatBuffer.compareTo` 与 `DoubleBuffer.compareTo` 都是 `x == y` 先跳过，于是 **`±0.0` 彼此相等**，
  而 `Float.compare`/`Double.compare` 是把它们分开的 —— **两个类各自该按哪一种**，不能互相照抄；
- NaN 与 NaN 相等（比较答 0、`equals` 答 true），NaN 与数答它更大；
- `equals` 与 `hashCode` 都只看 `position()` 到 `limit()` 那一段（`pos:1` 之后两者都变了）。

变异 15 组全部转红（`/home/xilong/hd8t/tmp/mut_tbh87.py`）：两个 `CompareTo` 改回差值、`LongBuffer`
的哈希折高半、`DoubleBuffer` 的 ±0 那条摘掉、两个 `GetHashCode` 改回 `static_cast` 或改成按位、
`FloatBuffer` 的哈希起点改 2、`equals` 改成位比较、`Compare` 把两个 NaN 答成 1、尾部改答 0。

**同族、这一批没改的一处**：`CFloat::IntegerValue`/`CDouble::IntegerValue`（java 的
`Float.intValue`/`Double.intValue`）也是 `static_cast<Integer>(mValue)`，NaN 与超范围的数同样
落在未定义上。它属于包装类那一批的面（`testFloat`/`testDouble`），这一次没动，记在这里当线索。

### 6.46 两个数据流的读写与 JDK 逐条对照（2026-10-27，79 行）

`testDataStream` 28 → 29 例。这个目录原来全是手写用例，没有真值表；这一批把
`DataOutputStream`/`DataInputStream` 的整个面写成 79 行：写出去的字节、每个读的回答、
哪一个被拒绝。真值机是本机 JDK 17，探针 `/home/xilong/hd8t/tmp/jprobe/DS88.java` → `ds88.txt`。

```
n                     一对新的流，什么都还没写        rs:1a2b      给这些字节开一个输入流
wb wy ws wc wi wl wf:bits wd:bits                    一个数写一次
wys:65,66  wcs:65,66  按码点写                    wu:65,66     按码点写 UTF
wur:n,cp              n 个 cp 写 UTF            sz / hex      写了多少字节 / 写出去的字节
rw                    给已写出去的字节开输入流        rb ruy rsh ruc rch ri rl rf rd rut
rfu:n  sk:n           readFully / skipBytes
compare 只写符号（这一张没有），异常写 !Name
```

**一处真偏离（改前 4 行红，改后 79/79）**：`WriteChars` 与 `WriteBytes` 走的是
`s.GetChar(i)` 加 `s.GetLength()`，而这一边 `Char` 是**码点**、`GetLength()` 是**码点数**，
于是 U+1F600 被当成一个字符写成两个字节；java 的 String 是 UTF-16，同一个文本是两个字符，
`writeChars` 写四个字节（`D800 DC00`）、`writeBytes` 写两个字节（`00 00`）。改法是两处都改走
`s.GetUTF16Chars()`，写多少字节与 `IncCount` 都按 UTF-16 单元算。改前对照：

- `wcs:65536` 答 `0000`（应 `d800dc00`）、`wys:65536` 答 `00`（应 `0000`）；
- `wcs:1114111` 答 `ffff`（应 `dbffdfff`）、`wys:233,65536` 答 `e900`（应 `e90000`）。

钉住的 java 事实（写侧）：

- `writeBoolean` 任何非零都写 `01`；
- `writeBytes` 丢掉高八位（`256` → `00`、`321` → `41`）；
- `writeUTF` 是 modified UTF-8：NUL 写 `C0 80` 两个字节、增补字符是两个三字节序列、
  长度超过 65535 字节时答 `UTFDataFormatException` 且**一个字节都不写**（恰好 65535 可以）；
- `size()` 只算真正写出去的字节。

钉住的（读侧）：

- `readBoolean` 非零即真；`readUnsignedByte`/`readUnsignedShort` 不丢符号；
- `readFully` 不满时答 `EOFException`，但**已经读到的字节留在缓冲里**；
- `skipBytes` 负数答 0、越过末尾只跳剩下的；
- `readUTF` 收 `00` 与 `C0 80` 两种 NUL、收重复编码（`C1 BF` → `7f`）、**拒四字节形式**（`F0…`）、
  拒孤立的续字节（`80`）、拒长度对不上的（`0001 C0 80`）、拒被截断的序列。

**一处记下来的差别（未改，不是这一层的事）**：这一边的 String 是码点序列，`GetByteSize` 对
`U+D800..U+DFFF` 答 0，所以 `readUTF` 读到孤立的代理（`0003 EDA080`）得到**空串**，而 java
留下一个 `d800` 的字符。改它要改 String 的设计（它只装完整的码点），记在这里当线索。

变异 17 组全部转红（`/home/xilong/hd8t/tmp/mut_ds88.py`）：`writeBoolean` 一律写 0、
`writeShort`/`writeInt`/`writeLong` 的字节次序反、`writeFloat` 写成 double 的位、
`writeBytes` 取高字节、`writeChars` 改回按码点、`writeUTF` 的 NUL 写一个字节、
增补字符按三字节算、上限改 65536、`readUnsignedByte`/`Short` 带符号、`readBoolean` 反过来、
`skipBytes` 答调用方要的数、`readFully` 见 EOF 不报、`readUTF` 收前导 10 的字节、
`readUTF` 不再折代理对。

### 6.47 base64 的编码与解码与 JDK 逐条对照（2026-10-27，73 行）

`testBase64` 17 → 18 例。这个目录原来只有手写用例；这一批把三种方案（基本、URL 安全、MIME）的
编码与解码写成 73 行，**每个答案都写成字节的十六进制** —— 这样行分隔符就看得成两个字节，
不必和字符串里的换行较劲。真值机是本机 JDK 17，探针
`/home/xilong/hd8t/tmp/jprobe/B6489.java` → `b6489.txt`。

```
e:kind|hex      把那些字节编码        d:kind|hex      把那些字节当文本解码
kind: b 基本  u URL 安全  m MIME  n 基本去填充  q URL 去填充
      w MIME(8, "\n")  x MIME(76, "\r\n")  y MIME(1, "\n")  z MIME(-1, "\n")
      v MIME(4, "A")  t MIME(7, "\n")
```

**73 行逐条相同，没有抓到缺陷。** 钉住的：

- 编码：空输入答空；一、二、三个余字节的填充分别是 `==`、`=`、无；URL 安全用 `-_` 而不是 `+/`；
  `withoutPadding` 去掉填充但字节数不变；MIME 每 76 个字符断一行、用 CRLF、**最后一行之后不断**；
  恰好 57 字节（76 字符）不断行、58 字节要断、114 字节断一次；
- **MIME 的断行长度按 4 取下界**：`getMimeEncoder(7)` 实际是 4、`getMimeEncoder(1)` 与 `(-1)`
  都不断行（前者 `1 >> 2 << 2 == 0`，后者走 RFC4648），`getMimeEncoder(4, "A")` 造不出来；
- 解码：填充可有可无（`Zg` 与 `Zg==` 都得 `f`），但**一个 `=` 配两个字符**（`Zg=`）是 IAE、
  `=` 之后还有东西是 IAE、只剩一个字符（`Zm9vY`）是 IAE、两个以上 `=` 是 IAE、
  末尾几位不是零也不管（`Zh` 得 `f`）；
- 基本解码**拒**字母表之外的字节（换行、`!`、`-`、`_`），URL 解码**拒** `+` 与 `/`，
  MIME 解码**跳过**任何字母表之外的字节（换行、`\r\n`、`!`、`-`、空格），
  连 `=` 之后尾巴上的那些也跳过（`Zg==!` 得 `f`，同一个串基本解码是 IAE）。

变异 10 组全部非绿（`/home/xilong/hd8t/tmp/mut_b6489.py`）。其中**「断行长度不按 4 取下界」那一组
的表现是跑到永远**（lineMax=1 → 每段 0 个字节装得下，`sp` 不前进），所以那个取下界不只是对齐，
它还是循环能往前走的前提。

### 6.48 BigDecimal 的算术与记法与 JDK 逐条对照（2026-10-27，74 行）

`testBigDecimal` 48 → 49 例、`testBigInteger` 67 → 68 例。BigDecimal 这个目录原来只有手写
用例、没有真值表；这一批把算术、取整、比例、转换与 e 记法写成 74 行，每一步答
「文本 # 比例 # 符号 # 未缩放值」。真值机是本机 JDK 17，探针
`/home/xilong/hd8t/tmp/jprobe/BD90.java` → `bd90.txt`。

```
n:1.5            造一个数（nmc 走 MathContext）        add/sub/mul/div:另一个数（带 mc 的是 addmc:数,精度）
divr:3,HALF_UP   divide(divisor, RoundingMode)         divs:3,2,HALF_UP   divide(divisor, scale, mode)
divi/divimc      除到整数                             rem / divrem       余数 / 商与余
neg/abs/plus     带 mc 的会重舍入                     pow:2（powmc:2,3）
set:2 / sets:2,UP / setu:2 / round:2,UP               比例
strip / mpl:n / mpr:n / sbp:n                        stripTrailingZeros / 挪点 / scaleByPowerOfTen
tointexact / lexact / sexact / tobigint              精确转换
cmp / eq / max / min  prec / ulp / scale / unscaled / signum / plain / eng
```

**四处真偏离。**

**一（最重，进程直接段错误）**：`BigInteger` 有六个方法**先写出口参数、后读 `this`** ——
`ShiftLeft`、`Multiply`、`Pow`、`ModInverse`、`Mod` 与 `BitLevel::ShiftRight`。出口参数可以是
`this` 自己（这份移植里 `p = p.shiftLeft(n)` 就写成 `p->ShiftLeft(n, p)`），一旦别名，
`value = nullptr` 放掉的就是最后一个引用，接下来 `GetBigInt()` 读的是已经放掉的内存。
症状是 `1 / 4` 这条精确除法在 release 树里 rc=139、连汇总行都没有（它走到
`BigDecimal::Divide` 里的 `q->ShiftRight(k, q)`）。改法：先把要交出去的东西算进局部，再让出出口参数。

**二**：`ToEngineeringString` 一个数字都不写 —— 建了一个空 StringBuilder，只往里插小数点、
补零与 `E`，从未 append 未缩放值那串数字。所以比例不为 0 的数都答一个几乎空的串
（`1E+3` 答空串），比例 0 的数走提前返回那一支，既有用例一条也没红。

**三**：`movePointLeft`/`movePointRight` 留着负比例 —— `1.5`.movePointRight(2) 答 `1.5E+2`
（未缩放 15、比例 -1），java 答 `150`（比例 0）。规矩是点只能在已有的数字之间移动，越过去就把
数字乘出来、比例归 0；`scaleByPowerOfTen` 是**唯一**保留负比例的那一个。另有一条：挪 0 位什么
都不改（`1E+3`.movePointLeft(0) 仍是 `1E+3`）。

**四**：`ModInverse` 对不可逆的一对**答 0 并且说办成了**（`BN_mod_inverse` 失败时 `CHECK(0)` 在
出货树里是空操作，交出一个建好却没填过的零）。java 抛 `ArithmeticException`；改法是
`BigInt::ModInverse` 失败答 `nullptr`，`BigInteger::ModInverse` 答 `E_ARITHMETIC_EXCEPTION`。

**改了两处既有断言表（披露）**：`kMovePointLeftCases` 与 `kMovePointRightCases` 共 172 行里
77 行的期望锁的是第三条那个旧行为，已用同一台真值机（探针 `MoveCases.java` 读的就是这两张表
的输入）重新推一遍。

钉住的 java 事实（写同类测试会再用）：

- `toString` 在比例为负时用 E 记法、比例可以是负数（`1e10` 是 `1E+10`、比例 -10）；
- `0.00` 与 `0` 不是同一个数（比例、未缩放值都不同）；
- `add`/`sub` 的比例取较大的那个、`mul` 取两者之和、精确 `div` 取商自己的比例；
- `divide(divisor, roundingMode)` 的比例是**被除数的**（`1/3 HALF_UP` 答 `0`、比例 0）；
- `divideToIntegralValue` 忽略 MathContext；`negate(MC)`/`abs(MC)`/`plus(MC)` 会按精度重舍入；
- `setScale` 不给模式时对需要舍入的答 `ArithmeticException`，`UNNECESSARY` 只在真不需要
  舍入时成功；`ulp` 的比例就是它自己的比例；
- `max`/`min` 两者相等时答 `this`（`1.0 max 1` 仍是 `1.0`），而 `equals` 认为 `1.0` 与 `1`
  不相等、`compareTo` 认为相等。

变异 11 组，10 组非绿（`/home/xilong/hd8t/tmp/mut_bd90.py`）。**第 11 组（BitLevel 先放后读）
在出货树里不转红**：那块内存刚放掉还没被复用，读到的符号仍是老值，只有 ASan 抓得住 ——
它的修法与 ShiftLeft 同形，但没有判据，如实记在这里。

### 6.49 BigInteger 的整个接口面与 JDK 逐条对照（2026-10-27，152 行）

`testBigInteger` 68 → 69 例。这个目录原有 68 例全是手写断言表、没有真值表；这一批把接口面
整个问了一遍。真值机是本机 JDK 17（探针 `/home/xilong/hd8t/tmp/jprobe/BI91.java` → `bi91.txt`），
生成器 `/home/xilong/hd8t/tmp/append_bi91.py`，变异 `/home/xilong/hd8t/tmp/mut_bi91.py`。

```
n:...  nb:hex  nB:sign:hex     三种造法（十进制 / 二补码字节 / 符号+幅值）, n:x,16 按进制
add/sub/mul/div/rem/divrem      算术                          and/or/xor/andnot/gcd
mod/modinv/modpow               模数族                        max/min/cmp/eq
neg/abs/not  pow:n  sl:n/sr:n   一元与位移                    set/clr/flip/test:n
sign/bl/bc/lsb/ivx/bytes        查询                          s:radix 按进制写出来
ipp:certainty / npp             素数两问
```

**152 行逐条相同，没有抓到缺陷** —— 批 90 已把这一族的大头修掉（六个方法先写出口参数
后读 this 的段错误、`ModInverse` 对不可逆的一对答 0）。钉住的 java 事实：

- `toByteArray` 是二补码最小表示：255 答 `ff`（一个字节）、-255 答 `ff00`（两个）、0 答 `00`
  （一个）、幅值 2^128 答 129 个字节；
- 新 `BigInteger("+1")` 收下；空串、前导空格、进制外字符、进制越界（1 或 37）是
  `NumberFormatException`；
- 符号+幅值构造器对「零符号配零幅值」答 0、对「负零」也答 0；
- 除法向零取整、余数跟被除数同号；`mod` 只对正模数有定义（`17 mod -5` 是
  `ArithmeticException`），与 `remainder` 不同（`-17 rem 5 = -2` 而 `-17 mod 5 = 3`）；
- `modpow` 只对正模数有定义；`5 modpow 0 (mod 1) = 0`（模 1 时一律 0）；
- `pow` 负指数是 `ArithmeticException`；`1 pow 1000000` 不用真算（bitLength=1）；
- `shiftLeft` 负数就是 `shiftRight` 反向；负数的 `shiftRight` 按二补码（`-1 sr 100 = -1`）；
- `testBit` 对负数按二补码位（`-1` 的每一位都是 1）；`set/clear/flip` 对负下标是
  `ArithmeticException`；
- `isProbablePrime` 对 `certainty<=0` 一律答 true（0、1、负数也算）；负数没有下一个素数
  （`ArithmeticException`），1 的下一个是 2；
- `getLowestSetBit` 对 0 答 -1；`bitCount` 对负数数的是「与它同长度的 2^k-1 的差」。

**变异 10 组，8 红、2 条查清了的非缺陷**：

- 「`Mod` 对非正模数的检查摘掉后仍绿」—— **防御性检查底下还有一层**（`BigInt::Modulus`
  自身又答了一次 `ArithmeticException`），与第四十八/四十九批同族，第五次遇到；
- 「`ShiftLeft` 的 n==0 早退摘掉」—— 真等价（与 sign==0 早退合并，两边答案相同）。

**签名备忘**：`IBigInteger.cdl` 上出值一律是 `[out] IBigInteger&&`（`AutoPtr<IBigInteger>&`），
只有 `ToByteArray` 是 `[out, callee]`（`Array<Byte>**`，接住后 `delete`）、`DivideAndRemainder`
是 `[out, callee] Array<IBigInteger*>*`、`ToString(radix, String&)` 收引用；`Equals/GetHashCode`
**不在接口上**（在 `Object` 那层，按 java 的对象语义），比较走 `IComparable::Probe`。
`IntegerValueExact` 是批 90 之后唯一还问得到的精确转换（`LongValueExact` 在 `INumber` 上）。

### 6.50 FDBigInteger 的整个接口面与 Android 那份 java 逐条对照（2026-10-27，58 行）

`testFDBigInteger` 29 → 30 例。这个目录原有 29 例是手写断言，没有真值表；这一批把 12 个
方法连同三个造法整个问了一遍。

**真值机（第十八台）**：`libcore/ojluni/src/main/java/sun/misc/FDBigInteger.java`（与
`jdk.internal.math.FDBigInteger` 同一份代码），只 import `java.math.BigInteger` 与
`java.util.Arrays`，**但包名撞 `jdk.unsupported` 模块** —— 直接 `javac` 报
`package exists in another module: jdk.unsupported`，把 `package` 改成 `and17.sun.misc`
就编过（一个字符都不用再动）。目录 `/home/xilong/hd8t/tmp/jprobe/and17/`，探针 `FD92.java`
→ `fd92.txt`（58 行），生成器 `/home/xilong/hd8t/tmp/append_fd92.py`，变异
`/home/xilong/hd8t/tmp/mut_fd92.py`（12 组，全部转红）。

```
mk:seed_digits_first_count   按位构造（种子 + 一串十进制数字，hex 对装 ASCII）
vp:p5_p2 / vm:seed_p5_p2     valueOfPow52 / valueOfMulPow52
sl:n / md / mp:p5_p2         leftShift（十进制的 n）/ multBy10 / multByPow52
lis:made / ris:made          两个原地减        qri:made    quoRemIteration 的一步
cmp:made / cmpv:p5_p2 / cp52:p5_p2 / aac:a/b  四种比法（aac 是 addAndCmp）
nb / hx / tb / dec / mi        归一化偏置 / 十六进制 / 转 BigInteger / 十进制 / 固化
```

**58 行逐条相同，没有抓到缺陷。** 钉住的几处：

- `toHexString` 按字补足八位、**低位在前**；偏移按整字补零（`123` 左移 32 位答
  `0000007b00000000`）；
- `toBigInteger` 的偏移是「整字」，即 `offset*32` 位（把 32 改成 16 立刻红）；
- `getNormalizationBias` 分两支：前导零**少于四个**答 `28 + zeros`，否则 `zeros - 4`。
  前一支只有「顶字接近装满」才走得到（`0xffffffff` 答 28、`0x3fffffff` 答 30、
  `0x0fffffff` 答 0）；**零值答 `IllegalArgumentException`**（日志里那句
  `Zero value cannot be normalized` 是这一支）；
- `cmpPow52` 只有在「字的个数正好相等」那一档才逐位比，多一字少一字直接答 1 / -1
  （`p2=0x20` 与 `0x1f` 才把那一档问出来）；
- **`rightInplaceSub` 把差写进「减数」并交回它，`this` 一个字不动**；`leftInplaceSub`
  写进 `this`。两条都得让运行**停在原处**、靠紧跟的 `dec` 才看得出这个分别 ——
  第一版跟着返回值走，整族假红；
- `makeImmutable` 之后 `leftShift` 一律另造（交回的不是自己），可变时同一对象原样交回
  （表里 `same` 与 `-` 两列就是这一条）；
- 原地左移按「字」推进：`sl:32` 走 `bitcount==0` 那一支（不可变时 `offset + wordcount`），
  `sl:40` 走逐位那一支；
- `mk` 的「第一个数字」「几个数字」两个字段是十六进制写的 —— 十位以上的数字要写 `_0_a`，
  写 `_0_10` 是十六进制的 16，java 直接 `ArrayIndexOutOfBoundsException`。

**变异 12 组全部转红，没有等价变异**：bias 公式、十六进制补位、`toBigInteger` 的位移、
不可变左移丢字、乘十用九、`cmpPow52` 的档位、`addAndCmp` 的空情形、`quoRemIteration`
的小值答案、`makeImmutable` 空转、数字读偏一位、`leftInplaceSub` 的借位符号、
`TrimLeadingZeros` 不剪。

**四个「补一行才问得出来」的教训**（第一版 8 红 4 绿，都是表没问到那一族）：bias 的
`28+zeros` 一支、`cmpPow52` 的「字数相等」一档、不可变的整字左移、跨字的借位 ——
各补一两行 spec 之后立刻转红。**变异不转红时先问「这一族问到了没有」**，与第六十、
六十一批同一句话。

**三个写探针时自己的坑**（都不是实现的缺陷，白跑一轮）：

- **把 `AutoPtr` 里的裸指针存进「当前值」**：`cur = FDBigInteger::ValueOfPow52(...)`
  的那个临时 `AutoPtr` 一析构就把对象放掉了，后面几步读的是已释放的内存（行 0–9 碰巧
  还是对的，行 10 段错误）。解释器的运行值**全程用 `AutoPtr`**；
- **`sl` 的参数 java 侧是十进制、`vp/vm/cmp/…` 那几族是十六进制**：我一开始全按十六进制
  读，`sl:20` 变成移 32 位、`sl:28` 变成移 40 位，整族假红；
- **`vm`（三个字段）不能先走四字段的解析器**：那会答 `!NumberFormatException` 并且把运行值
  清成空，后面每一步都跟着答 NPE。

### 6.51 FloatingDecimal 写出去的数字面与 Android 那份 java 逐条对照（2026-10-27，483 行）

`testFloatingDecimal` 4 → 5 例。这个目录原有 4 例问的是「读进来」（`ParseDouble`/`ParseFloat`
的结果按位）与「写出去」（`ToFormatString` 的文本），**数字面一个都没问过**：数字串、
小数点指数、四个标志。

**真值机（第十九台，与第十八台同底座）**：Android 的 `sun/misc/FloatingDecimal.java`
加 `DoubleConsts.java`、`FloatConsts.java`（这三个都在 `sun/misc` 下，换包名
`and17.sun.misc` 即编过；`FloatingDecimal` 本身只 import `java.util.Arrays` 与
`java.util.regex.*`，但正文用 `DoubleConsts`/`FloatConsts`）。探针
`/home/xilong/hd8t/tmp/jprobe/and17/FD93.java` → `fd93.txt`（793 行：double 483 +
float 310）。生成器 `/home/xilong/hd8t/tmp/append_fd93.py`，变异
`/home/xilong/hd8t/tmp/mut_fd93.py`（9 组，全部转红）。

**值就是目录里已有那两张写出表的 483 个 double**（真值机直接吃那些位的十六进制写法），
每个值问八样：

```
t  toJavaFormatString        e  getDecimalExponent      d  数字串      n  多少位
g  isNegative                x  isExceptional          u  digitsRoundedUp
c  decimalDigitsExact
```

**483 行逐条相同**，改前只有三行不同（见 §5.37：例外值是这一批唯一的缺陷）。钉住的 java 事实：

- 例外值（`Infinity`/`-Infinity`/`NaN`）的四问一律 `IllegalArgumentException`，而
  `toJavaFormatString`、`isNegative`、`isExceptional` 照常答；
- 零与负零的数字串是 `"0"`、个数 1、指数 0，`isNegative` 只有负零为真；
- 最小次正规数（`1` 那一位）答 `4.9E-324`、指数 `-323`、数字 `49`、两位，
  **`digitsRoundedUp` 为假而 `decimalDigitsExact` 也为假**（这是最早的例子：
  文本最短、数字却只是最近的那个数）；
- 数字串里的「几位」由 `getDigits` 填进**调用方给的数组**，返回填了几位 ——
  这一边 `BinaryToASCIIBuffer::GetDigits` 正是 `digits.Copy(...)`，与 java 同一个约定；
  **因此测试必须先给一个够长的数组**（第一版传了空数组，483 行全在「数字串为空但个数
  不小」上假红，一眼像实现没写进去）。

**两处「问不到」如实记下**：

1. **float 的那一半**：java 侧的 `getBinaryToASCIIConverter(float)` 与本库的同名方法
   都是私有的，所以单精度值的数字面两边都够不着，只问 double；
2. **`AppendTo` 那一列**：它要一个 `IAppendable`，而本测试目录按设计没有 cdlc 客户端
   桩（`CMakeLists.txt` 里写着「No cdlc client stub is generated」），拿不到
   `CStringBuilder` 的生成头（它只在 `system/entrypoint` 与各测试自己的生成目录里）。
   少的那一列在 java 侧 483 行里与 `toJavaFormatString` **逐字相同**
   （`toJavaFormatString` 本身就是 `appendTo` 再取文本），所以不影响判断。

### 6.52 double 与 float 两个盒子对 java 的逐条对照（2026-10-27，41 + 32 行）

`testDouble` 19 → 20 例、`testFloat` 19 → 21 例。这两个目录原有 19 例各自是手写断言，
没有真值表；这一批把「值」与「成对的值」两面都问了一遍。

真值机是本机 JDK 17（`java.lang.Double` / `java.lang.Float`，探针
`/home/xilong/tmp/jprobe/D94.java` → `d94.txt`）。每个值问十四样：

```
t  toString                h  toHexString            n/i/f  isNaN / isInfinite / isFinite
b  doubleToLongBits        r  doubleToRawLongBits    c  hashCode
by/sh/i/l  byteValue / shortValue / intValue / longValue
fl/dv      装箱的 floatValue（float 的原始位）/ doubleValue（原始位）
eh         装箱自己的 hashCode
```

每对值问四样：`max` / `min` / `sum` 三个的原始位，与 `compare` 的次序。

**值都是边角**：±0、±1、MAX/MIN、最小正规、最大次正规、最小次正规（带符号）、±inf、
三种 NaN（规范的那个、带符号的 `fff8…`、带负载的 `7ff0000000000001`）、2^53 与 2^53+2、
1e-300、1e300、1e21（E 记法）、1e7、1/3。成对的那些把「NaN 与谁都是 NaN」「±0 的和」
「(+inf) + (-inf) 是 NaN」都问到了。

**41 + 32 行里改后逐条相同**，改前 double 7 行、float 1 行红，都是 §5.38 那处窄化。
钉住的 java 事实：

- 装箱的窄化：`(byte)1.797e308 = -1`、`(short) = -1`、`(int) = MAX`、`(long) = MAX`；
  `NaN` 四个一律 0；`2^53` 的 `intValue` 也饱和到 MAX；
- `Double.hashCode` 是 `bits ^ (bits >>> 32)`（所以 `-0.0` 的是 `-2147483648`、
  `NaN` 的是 `2146959360`）；`Float.hashCode` 就是那 32 位本身；
- `toHexString` 写成 `0x1.0p53` / `-0x1.0p0`（负零带符号！）/ `0x1.fffffffffffffp1023`；
- `max(NaN, x) = NaN`、`min(NaN, x) = NaN`、`sum(+inf, -inf) = NaN`、
  `compare(-0.0, 0.0) = -1` 而 `compare(0.0, -0.0) = 1`。

**一处登记下来的偏离（不是缺陷，单写一例钉住）**：`Float.toString` 对最小正规值
（`0x00800000`）java 写九位 `1.17549435E-38`，本库写八位 `1.1754944E-38`；八位也读得回
同一个值（java 的 `Float.parseFloat` 对 `1.1754944E-38`、`1.1754943E-38`、
`1.17549435E-38` 三个都答 `0x00800000`）。Android 那份 `FloatingDecimal` 也写九位，
说明这是移植里 dtoa 的差别而不是 java 版本差异。该值因此从表里拿出来，另写一例
`TheSmallestNormalIsWrittenWithEightDigits` 断言本库现在的八位并读回来 ——
两边任一变化都会红。**目录里已有的那张 310 个 float 的写出表逐条相同**，说明这个差别
很窄（约三百分之一）。

### 6.53 BitSet 的三十四段跑动与 java 逐条对照（2026-10-27，34 段）

`testBitSet` 29 → 30 例。这个目录原有 29 例是手写断言（其中两例是更早一轮拿一次性探针
对出来的结论），没有常驻的真值表；这一批把整套接口放进「跑动」里问：每段是
「造出来 + 一串操作与问法」，答案逐段对齐。真值机是本机 JDK 17（`java.util.BitSet`，
探针 `/home/xilong/tmp/jprobe/BS95.java` → `bs95.txt`）。

```
n / n:cap            两种造法                s / c / f 后面不带、带位号、带 from-to、带位号=0/1
g:i                  某一位                  nsb / ncb / psb / pcb   四种搜索
len / card / size / empty                     toString / toByteArray（十六进制）/ toLongArray（按字）
h                    哈希                    and / or / xor / andnot / inter / eq  与另一张按位号造的表
```

**34 段里改后逐条相同**，改前两段红（都是 §5.39 那处）。钉住的 java 事实：

- `new BitSet()` 大小 64、`new BitSet(0)` 是 0、`new BitSet(1)` 也是 64（零头算一个字）；
  `set(64)` 之后 128；
- `length()` 是「最高位位号 + 1」，`size()` 是「字数 × 64」——所以 `{63}` 两个都是 64，
  `{64}` 是 65 与 128；
- `toByteArray` 把最高的那个字节写在末尾（大端），`{63}` 答 `0000000000000080`，
  空集合答零个字节；`toLongArray` 只到最高的非零字，`{0,64}` 答 `1,1`；
- `hashCode` = `1234` 起、逐字 `h ^= word * (i+1)`、最后 `(h>>32) ^ h` 取低 32 位；
  `{}` 答 1234、`{0}` 答 1235、`{0,1,2,63,64,130}` 答 -2147482405、`{0,64}` 答 1233；
- `previousSetBit(-1)` 与 `previousClearBit(-1)` 答 -1 而**不拒绝**，`nextSetBit(-1)` 才拒绝；
- 空集合上 `nextClearBit(0)` 答 0、`previousClearBit(0)` 答 0。

**两处解释器自己的坑**（都不是实现的缺陷）：`s:0,2,4,6` 这种「一串位号」的写法要单独
解析（第一版落进了「单个位号」那一支，`atoi("0,2,4,6")` 得 0，整族假红）；「全设」在
java 里是 `set(0, size())`，本库没有不带参数的 `Set()`，要照着 size 写。

### 6.54 PushbackInputStream 的三十段跑动与 java 逐条对照（2026-10-27，30 段）

`testPushbackInputStream` 22 → 23 例。原有 22 例把每一问都问过一遍（读、推回、
跳过、可读、标记、关闭、构造器的拒绝），这一批问的是**交错**：每段是

```
<推回缓冲有几格> | <底下那条流里的字节，逗号分隔的十六进制> | <一串操作>
r 读一个      rb:n 读 n 个       u:hh 推回一个      uv:hh,hh 推回一串
uo:hh,hh,hh:off:len 推回窗口      sk:n 跳过          av 可读     ms 支持标记
mk:n 标记      rs 重置           cl 关闭
```

真值机是本机 JDK 17（`java.io.PushbackInputStream` 套 `ByteArrayInputStream`，探针
`/home/xilong/tmp/jprobe/PB96.java` → `pb96.txt`）。生成器
`/home/xilong/tmp/append_pb96.py`，变异 `/home/xilong/tmp/mut_96.py`（5 组全红）。

**30 段逐条相同，没有抓到缺陷**。钉住的 java 事实：

- 缓冲只有一格时，推回一个之后再推第二个是 `IOException`，而**先读掉一个**就又有地方了
  （`r;u:7a;r;…` 那一段问的就是这个）；
- 推回一串之后读回来的次序与数组里一致；`unread(buf, off, len)` 的**窗口越界**是
  `ArrayIndexOutOfBoundsException`（`off+len` 超出数组、负 `off`、负 `len` 都算），
  而窗口合法但缓冲装不下是 `IOException` —— 两种拒绝分属两处，别混；
- 关掉之后读是 `IOException`，再关一次不报错；空流上读答 -1、`available` 答 0；
  `markSupported` 答假、`reset` 答 `IOException`、`mark` 什么都不做；
- 缓冲大小必须是正数（`new PushbackInputStream(in, 0)` 是 `IllegalArgumentException`）。

**三处解释器自己的坑**（白跑三轮，写这类「跑动」表都会遇到）：行的「头」要单独拆出来
（它的**第二根竖线之后**才是第一步，否则第一步被吞进行头的字节里，整行的答案少一列）；
字节串在 java 侧是逗号分隔的十六进制（`61,62,63`），写成连着的六个字符时 `split(",")`
只切出一段、整条流里就一个字节（症状是「读一次就 -1」）；「推回的一串」同样是逗号分隔，
两处解析要一致。

### 6.55 DataInputStream 的三十段读取与 java 逐条对照（2026-10-27，30 段）

`testDataStream` 29 → 30 例。原有 29 例把每一次写、每一次读都单独问过；这一批问的是
**读的时刻**：每段给一串字节，然后按顺序问下去 —— 「一次读之后再来一次会怎样」正是
流的尽头与畸形文本露头的地方。真值机是本机 JDK 17（`java.io.DataInputStream` 套
`ByteArrayInputStream`，探针 `/home/xilong/tmp/jprobe/DS97.java` → `ds97.txt`），
生成器 `/home/xilong/tmp/append_ds97.py`，变异 `/home/xilong/tmp/mut_97.py`（5 组全红）。

```
b  readBoolean   bb  readByte   ub  readUnsignedByte   sh  readShort  us  readUnsignedShort
ch readChar      i   readInt    ll  readLong           f   readFloat  d   readDouble
utf readUTF      fl:n readFully(n)      sk:n skipBytes(n)      av available
```

**30 段逐条相同，没有抓到缺陷**。钉住的 java 事实：

- 有符号与无符号的分野：`readByte(0xff) = -1` 而 `readUnsignedByte = 255`；
  `readShort(0x8000) = -32768` 而 `readUnsignedShort = 32768`；
- `readBoolean` 只看「不是零」——`0x7f` 也是 true；
- 浮点读回来按位对：`3f800000` 答 1065353216，`7f800000` 是无穷、`7fc00000` 是 NaN；
- `readUTF` 的四种畸形各有各的回答：`ff`、`c2`（两字节只来了一个）、`c2 41`、
  `ed a0 80`（代理对的一半）都是 `UTFDataFormatException`，而**声明三个字节只来两个**
  是 `EOFException`；`e4 b8 ad` 是「中」、`c2 a9` 是「©」；长度为零答空串；
- `readFully(n)` 字节不够是 `EOFException`（不是「读到多少算多少」）；
- `skipBytes` 到头就停，答的是**真跳过的个数**（要 5 个只有 3 个答 3），负数答 0；
- `available` 随读递减，读完是 0。

**两处解释器自己的坑**（都不是实现的缺陷）：`ReadFully(buffer, offset, size)` 虽然
cdl 上写着 `[out]`，实现是**填进调用方给的数组**（与 java 同一约定），所以要先按大小
把数组开好；拼答案时不能用「已经拼出来的串长度」当「是不是第一个答案」——
**第一个答案可能就是空串**（`readUTF` 读长度为零），那样分隔符少一个、整行看起来像
少了一列。另：畸形文本在本库答的是 `como::io::E_UTF_DATA_FORMAT_EXCEPTION`
（0x80010310），不是我一开始猜的 `E_ILLEGAL_ARGUMENT_EXCEPTION`。

### 6.56 BufferedInputStream 的三十段跑动与 java 逐条对照（2026-10-27，30 段）

`testBufferedInputStream` 17 → 18 例。原有 17 例把手写的每一面都问过；这一批问的是
**「标记还能不能用」这个时刻** —— java 只在「标记还站在缓冲里的那些字节上」认它，
而这条线随着读过去多少字节在动，单条断言问不出来。真值机是本机 JDK 17
（`java.io.BufferedInputStream` 套 `ByteArrayInputStream`，探针
`/home/xilong/tmp/jprobe/BI98.java` → `bi98.txt`），生成器
`/home/xilong/tmp/append_bi98.py`，变异 `/home/xilong/tmp/mut_98.py`（6 组全红）。

```
r 读一个      rb:n 读 n 个       sk:n 跳过        av 可读
ms 支持标记   mk:n 标记          rs 重置          cl 关闭
```

**30 段逐条相同，没有抓到缺陷**。钉住的 java 事实：

- 限额限制的是**「标记之后读过多少」**：`mark(2)` 读两个再 `reset` 可以
  （`mk:2;r;r;rs;r;r` 答 97,98,97,98），`mark(1)` 读两个就不行（`!IOException`）；
- **同一个 readlimit、不同的缓冲大小，答案不同**：缓冲 2 格时 `mark(9)` 连读四个之后
  标记已被挤掉（`rs` 答 IOException），缓冲 8 格时同样的读法还能 `reset`
  （答 97,98,99,100,-,97）；
- 没有标记时 `reset` 是 IOException，**关闭之后 `reset` 也是**；
- 关闭之后读是 IOException，再关一次不报错；读完 `available` 是 0；
- `skip` 负数答 0，到头就停（要 5 只有 3 答 3）；`markSupported` 答真。

**写法上与上一批的一处分别（不是缺陷）**：这一批的 `firstAnswer` 初值是 `false`，
因为「造出来」那一步的答案已经先写进串里了，第一个**步骤**前面就该有一个分隔符；
而 PushbackInputStream 那批是先写头再走循环，标记要从 `true` 起。两处的差别只在于
「头是不是已经算一个答案」，不要照抄初值。**分隔符永远不要用「串长度是不是零」来判**
—— `readUTF` 读长度为零时第一个答案就是空串，那样会少一个分隔符（上一批踩过）。

### 6.57 BufferedOutputStream 的二十五段写入与 java 逐条对照（2026-10-27，25 段）

`testBufferedOutputStream` 14 → 16 例。原有 14 例各问一面；这一批问的是**写入落在哪一层**：
每段给缓冲的格数，然后按顺序写、`flush`、关掉，每步之后再看底层流里到底已经有了什么。
真值机是本机 JDK 17（`java.io.BufferedOutputStream` 套 `ByteArrayOutputStream`），探针已收进仓库：
`test/libcore/probes/io/bufferedoutputstream/BO99.java` → `bo99.txt`。

```
b:hh 写一个字节      w:hh,hh 写一串      f flush      c 关掉
n    底层流里现在有什么（按「几个:十六进制」答）
```

**25 段逐条相同**（另有 3 段没有进表，见 §8 第 13 条）。钉住的 java 事实：

- 一格的缓冲：写三个字节时每个都会先把前一个挤出去；
- **正好等于缓冲大小的块直接穿过缓冲**（`8|` 写八个、`2|` 写三个，底层立刻拿到全部），
  而「差一个」的块还是先进缓冲；
- 写 0 个字节什么都不动；`flush` 连做两次答案一样；关掉会把攒着的推出去；
- 缓冲格数不是正数时造不出来（`IllegalArgumentException`）；
- `0xff` 与 `0x80` 按字节原样落下（不做符号处理）。

变异 6 组全部转红（`/home/xilong/tmp/mut_99.py`）：缓冲格数不查正负、单字节写的边界
用 `>`、正好一块的不直通、`FlushBuffer` 空转、`Flush` 不先推、`Close` 不先 flush。

### 6.58 Integer 的整个静态面与 java 逐条对照（2026-10-27，24 个值 + 33 条文本）

`testInteger` 27 → 28 例。原有 27 例各问一面（有的已经按 JDK 对过几行），但没有一张把
「一个值在整个静态面上」问全的表。这一批问两族，真值机是本机 JDK 17
（探针已收进仓库：`test/libcore/probes/core/integer/IN100.java` → `in100.txt`）。

```
24 个值 × 26 列   十进制 / 二进制 / 八进制 / 十六进制   按无符号读（十、十六、toUnsignedLong）
                  bitCount / highestOneBit / lowestOneBit / 前导零 / 尾随零 / signum
                  reverse / reverseBytes / rotateLeft(4) / rotateRight(4) / 与零比 / hashCode
                  装箱的 byte / short / int / long 四个窄化，装箱哈希，装箱的 float / double 位
33 条文本 × 2 列  parseInt(text) 与 parseInt(text, radix)
```

**57 行逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- 负数的四种写法都按位来（-1 的十六进制是 `ffffffff`），无符号读法是 `4294967295`；
- `highestOneBit(0)` 与 `lowestOneBit(0)` 都答 0，`numberOfLeadingZeros(0)` 答 32；
- `rotateLeft(v,4)` 与 `rotateRight(v,4)` 互逆（`-2` 左右转各答 2147483647 与 -17），
  而 `reverse` 与 `reverseBytes` 毫不相干（`-2` 答 2147483647 与 -16777217）；
- `parseInt(" 1")`、`parseInt("1 ")` 都是 `NumberFormatException`（去空白是调用方的事），
  `parseInt("0x10")` 在十进制下拒绝，`parseInt("0x10", 16)` 同样拒绝（`x` 不是数字）；
- `parseInt("zzzzzz", 36)` 答 2176782335；`parseInt("7fffffff", 16)` 答 2147483647。

变异 7 组全部转红（`/home/xilong/tmp/mut_100.py`）。

### 6.59 Long 的整个静态面与 java 逐条对照（2026-10-27，24 个值 + 10 对 + 33 条文本）

`testLong` 22 → 23 例。与上一批（Integer）同形，但 64 位这一边多了三样真正值钱的东西：
**无符号比较、无符号除、无符号余数** —— 同一串位在 java 里要按「两倍大的数」读。真值机是
本机 JDK 17（探针已收进仓库：`test/libcore/probes/core/long/LN101.java` → `ln101.txt`）。

```
24 个值 × 26 列   四种写法 / 两种无符号写法 / bitCount / highestOneBit / lowestOneBit /
                  前导零 / 尾随零 / signum / reverse / reverseBytes / 左右转 / 与零比 /
                  hashCode / 装箱的四个窄化 / 装箱哈希 / 装箱的 float、double 位
10 对值 × 3 列    compareUnsigned / divideUnsigned / remainderUnsigned（含除数为零）
33 条文本 × 4 列  parseLong 与 parseUnsignedLong，各带与不带进制
```

**67 行逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- `parseUnsignedLong("18446744073709551615")` 答 **-1**（那 64 个 1 读成有符号的样子），
  `parseUnsignedLong("9223372036854775808")` 答 `MIN_VALUE`，而 `parseLong` 对这两个都是
  `NumberFormatException`；
- `parseUnsignedLong("-1")` 拒绝 —— 无符号读法不认负号；
- `divideUnsigned(-1, 2)` 答 9223372036854775807、`remainderUnsigned(-1, 2)` 答 1，
  与有符号的 `-1/2 = 0`、`-1%2 = -1` 完全不同；`compareUnsigned(-1, 2)` 答 1
  （负数在这里是最大的数），有符号比较给 -1；
- 除数为零时 `divideUnsigned` 与 `remainderUnsigned` 都答 **`ArithmeticException`**
  （真值表实测；**前一次提交 `c06757cf` 的信息里把这两个异常名写反了，以本节为准**）。

变异 7 组全部转红（`/home/xilong/tmp/mut_101.py`）：无符号除、余、比各自退回有符号、
位数少算、左转丢高位、`reverse` 空转、无符号写法带上符号。

### 6.60 Short 的整个静态面与 java 逐条对照（2026-10-27，24 个值 + 33 条文本）

`testShort` 16 → 17 例，并修了 §5.40。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/core/short/SH102.java` → `sh102.txt`）。

```
24 个值 × 14 列   十进制 / 十六进制 / toUnsignedInt / toUnsignedLong / reverseBytes /
                  compare / hashCode / 装箱的 byte、short、int、long 四个窄化 /
                  装箱哈希 / 装箱的 float、double 位
33 条文本 × 2 列  parseShort(text) 与 parseShort(text, radix)
```

**57 行改后逐条相同。** 钉住的 java 事实：

- `Short.compare(2, 0)` 答 **2**、`Short.compare(-32768, 0)` 答 **-32768**（差值，不是符号）；
- `toUnsignedInt((short)-1)` 答 65535、`toUnsignedLong` 同，而 `hashCode` 答 -1；
- `reverseBytes((short)0x1234)` 答 13330（即 `0x3412`）；
- `parseShort("65535")` 与 `parseShort("65535", 10)` 都是 `NumberFormatException`
  —— 基数不改变宽度，装不下就是装不下；
- `32768` 与 `-32769` 越界拒绝，`" 1"`、`"1 "` 也拒绝；
- 装箱的 `byteValue` 是截低八位（`(byte)0xffff` 答 -1），不是饱和。

变异 5 组全部转红；**一组是等价变异**：`static_cast<Byte>(mValue & 0xff)` 与
`static_cast<Byte>(mValue)` 同值，因为强转到 Byte 本来就截低八位，那个掩码是空操作。

### 6.61 Byte 的整个静态面与 java 逐条对照（2026-10-27，24 个值 + 33 条文本）

`testByte` 17 → 18 例，并修了 §5.41。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/core/byte/BY103.java` → `by103.txt`）。

```
24 个值 × 12 列   十进制 / toUnsignedInt / toUnsignedLong / compare / hashCode /
                  装箱的 byte、short、int、long 四个窄化 / 装箱哈希 / 装箱的 float、double 位
33 条文本 × 2 列  parseByte(text) 与 parseByte(text, radix)
```

**57 行改后逐条相同。** 钉住的 java 事实：

- `toUnsignedInt((byte)-1)` 答 255、`toUnsignedLong` 同，而 `hashCode` 答 -1；
- `Byte.compare(-128, 0)` 答 **-128**（差值，不是符号）；
- `parseByte("255")` 与 `parseByte("255", 10)` 都是 `NumberFormatException` ——
  基数不改变宽度；
- `128` 与 `-129` 越界拒绝，`" 1"`、`"1 "` 也拒绝；`"+127"` 收下；
- 装箱的 `byteValue` 就是原值（八位的那一种），`shortValue`/`intValue`/`longValue`
  都按符号延伸。

变异 4 组全部转红（`/home/xilong/tmp/mut_103.py`）。

### 6.62 Character 的整个静态面与 java 逐条对照（2026-10-27，28 个字符 + 12 个数字）

`testCharacter` 15 → 16 例。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/core/character/CH104.java` → `ch104.txt`）。

```
28 个字符 × 27 列  码点 / compare / hashCode / digit 三种基数 / getNumericValue / getType /
                  toLowerCase、toUpperCase、toTitleCase /
                  十六个 isXxx（Alphabetic、Defined、Digit、Ideographic、
                  IdentifierIgnorable、ISOControl、Letter、LetterOrDigit、LowerCase、
                  Mirrored、SpaceChar、TitleCase、UnicodeIdentifierStart、Part、
                  UpperCase、Whitespace）/ 四位十六进制
12 条 forDigit    含 digit 等于基数、大于基数、radix 1/37、digit -1
```

**40 行逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- `Character.compare` 答的是**差值**（`x - y`），与 Short、Byte 同一个写法；
- `digit('A', 10)` 答 -1 而 `digit('A', 16)` 答 10 —— 基数决定字母算不算数字；
- `getNumericValue('中')` 答 -1、`getType('中')` 答 5（OTHER_LETTER）；
- 全角字母（`ff21` / `ff41`）与半角互不相干，各自转到自己那一半；
- `forDigit` 在 digit 不小于基数、或基数不在 2..36 时答 `'\u0000'`。

**一处「问不到」的如实记录**：码点那一族（`isValidCodePoint` / `isBmpCodePoint` /
`isSupplementaryCodePoint`）两边契约不同 —— java 收 `int`，这一边收 `Char`（十六位）。
于是那三个问法在这里只能问十六位以内，与 java 的 `isValidCodePoint(0x110000)` 之类
对不上，这一批**整族不问**，而不是把两种不同的问法硬凑成一行。

变异 6 组全部转红（`/home/xilong/tmp/mut_104.py`）。**一组是等价变异**：把 `forDigit`
的越界判断搬到调用方写成「越界答 0」，与 java 自己对越界答 `'\u0000'` 同值 ——
那个判断本来就在 `ForDigit` 里面。

### 6.63 Math 里规范上精确的那些与 java 逐条对照（2026-10-27，22 + 11 + 5 行）

`testMath` 20 → 21 例。这一批**有意不问**交给机器库解析的那些（`sin` / `cos` / `exp` /
`log` / `pow` / `cbrt` / `hypot` / `sinh` …）：它们的末位由本机 libm 决定，差一位不是这个
库的错。只问语言钉死了的：

```
22 个数 × 12 列   abs / 装箱的 float 位 / ceil / floor / rint / round 到 long /
                  signum / ulp / nextUp / nextDown / getExponent / sqrt
11 个整数 × 12 列  abs、max、min；floorDiv 与 floorMod 分别对 4、-4、0（0 要
                  ArithmeticException）；同一批在 long 上的 abs / floorDiv / floorMod
5 对 × 2 列       IEEEremainder(x, 3.0) 与 copySign(x, -1.0)
```

真值机是本机 JDK 17（探针已收进仓库：`test/libcore/probes/core/math/MA105.java` →
`ma105.txt`）。

**43 行逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- `abs(Integer.MIN_VALUE)` 仍是 `MIN_VALUE`（溢出是定义的，不是错误）；
- `floorDiv(1, -4)` 答 -1 而 `floorMod(1, -4)` 答 -3 —— 向下取整的余数**跟着除数走**；
- `round(1.5)` 答 2、`round(-1.5)` 答 -1 —— 它是 `floor(x + 0.5)`，不是「四舍五入」；
- `rint(2.5)` 答 2 —— 银行家舍入；
- `sqrt(-3.0)` 答 NaN、`ulp(0.0)` 答 `4.9e-324`、`nextUp(-0.0)` 答 `Double.MIN_VALUE`；
- 除数为 0 时 `floorDiv` 与 `floorMod` 都是 `ArithmeticException`。

变异 6 组全部转红（`/home/xilong/tmp/mut_105.py`）：ceil 换成 floor、ulp 换常数、
nextUp 换成 nextDown、指数 +1、floorMod 换成 `%`、floorDiv 换成 `/`。

### 6.64 ByteArrayOutputStream 的二十四段跑动与 java 逐条对照（2026-10-27，24 段）

`testByteArrayOutputStream` 14 → 15 例。这一类的问题都在「交接」上，所以问的是跑动：
每段给起始容量，然后写、复位、**取快照**、把内容交给另一条流，按顺序来。真值机是本机
JDK 17（探针已收进仓库：`test/libcore/probes/io/bytearrayoutputstream/BA106.java` →
`ba106.txt`）。

```
b:hh 写一个字节   w:hh,hh 写一串   w:hh,hh,hh:off:len 写一个窗口
n 长度与内容（十六进制）            t toString()       r 复位
s 取快照          p 重读快照        o 交给另一条流（看那条流的长度与内容）
c 关掉            f flush
```

**24 段逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- `toByteArray` 交出来的是**副本**：取过快照之后再写、再读快照，快照仍是取的那一刻的内容；
- 复位只把长度归零，**不碰已经交出去的那一份**；
- 起始容量为 0 也能攒；负的容量在造的时候就被拒（`IllegalArgumentException`），
  之后每一步都被问到「没有东西」上；
- 写越界的窗口是 `IndexOutOfBoundsException`，而 `off + len` 正好等于长度是合法的；
- `close` 与 `flush` 都不改变已攒的内容（关掉之后还能写，也能读）；
- `writeTo` 把当前内容**追加**到目标流上 —— 连着两次 `writeTo`，目标流里是两遍。

**一族没有进表，如实说明**：带字符集名的 `toString(charset)` 那三行被拿掉 ——
`StringUtils::ToString` 在这一边还是个桩，答 `E_UNSUPPORTED_OPERATION_EXCEPTION`，
目录里既有的 `ToStringDecodesTheCollectedBytes` 注释里就写着「not implemented yet」。
另有一行（写一个 0x00 字节再 `toString()`）也拿掉：java 的答案里带一个真的 NUL，
写进 C++ 字符串字面量会把源文件变成二进制。

变异 6 组全部转红（`/home/xilong/tmp/mut_106.py`）。

**一处更正的记录**：这一批测试那次提交（`ae080b70`）的信息里有一句
「这一边 `s=与`StringUtils::ToString` 还是个桩」，`s=与` 三个字是笔误，应为
「这一边的 `StringUtils::ToString` 还是个桩」。内容以本节为准。

### 6.65 MathContext 的二十八行真值表（2026-10-27）

`testMathContext` 16 → 17 例，并修了 §5.42。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/math/mathcontext/MC107.java` → `mc107.txt`）。

```
7 条   只给精度：p:0、p:1、p:9、p:34、p:100、p:-1、p:-100
14 条  精度配模式：q:9:0 … q:9:7（八个模式各一）、q:0:0、q:5:3 …
7 条   文本：正确的三种，加上 "9"、"+9"、" 9 "、"9 HALF_UP"、"precision=9"、
       "precision=9 roundingMode=FOO"、小写 half_up
每行四列  精度 / 模式序数 / toString / 与同规格再造一个是否相等
```

**28 行改后逐条相同。** 钉住的 java 事实：

- 精度为 0 合法（`UNLIMITED`），负的精度在造的时候就被拒（`IllegalArgumentException`）；
- 文本形**只收** `precision=N roundingMode=X`：`"9"`、`"+9"`、`" 9 "`、`"9 HALF_UP"`、
  `"precision=9"`、小写 `half_up` 全是 `IllegalArgumentException`；
- 只给精度时模式默认 `HALF_UP`（所以 `p:9` 与 `q:9:4` 的 `toString` 是同一个）；
- 模式在 `toString` 里写的是枚举的**名字**，不是序数（见 §5.42）。

变异 6 组全部转红（`/home/xilong/tmp/mut_107.py`）：模式印回数字、`UNNECESSARY` 印成
`HALF_EVEN`、精度少一、负精度放行、`Equals` 恒真、只给精度的文本也收下。

### 6.66 ByteArrayInputStream 的二十五段跑动与 java 逐条对照（2026-10-27，25 段）

`testByteArrayInputStream` 13 → 15 例。与 BufferedInputStream 那批同形，问的是跑动：每段给
字节、给窗口，然后读、标记、复位、跳过、关闭按顺序来。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/io/bytearrayinputstream/BAI108.java` → `bai108.txt`）。

```
<字节>|<起点>:<长度>|<步骤>      r 读一个   rb:n 读 n 个   sk:n 跳过
                                av 可读    mk:n 标记       rs 复位   c 关掉
```

**25 段逐条相同。** 钉住的 java 事实：

- 这一类上的**标记永远不会失效**：标记之后读多远都能复位（字节本来就都在手上），
  与 BufferedInputStream「读过去多少就失效」**正相反**；
- **没有标记时 `reset` 不是错误**：构造时 mark 就等于起点，所以 `rs;r` 读到的是第一个字节；
  读到尽头之后再 `rs` 也照样落到起点；
- 窗口**伸到字节之外不报错，只是被截短**：四个字节上开 `0:9`，读一个之后 `available` 是 3；
- 窗口正好落在末尾（`4:0`）读答 -1、`available` 答 0；
- `skip` 到头就停并答真跳过的个数，负数答 0；
- **关掉之后还能读、还能问 `available`**（这一类没有「关掉了」这回事），再关一次也不报错；
- 空数组上读 -1、`available` 0、`skip` 答 0。

变异 6 组全部转红（`/home/xilong/tmp/mut_108.py`）：`available` 不算已读、复位多走一格、
标记记晚一格、`skip` 越过末尾、窗口不截短、读越过末尾。

**一处偏离，只记不改**（§8 第 17 条）：窗口**起在字节之前**（`-1:2`）时 java 在造的时候
什么都不看，第一次读才越到数组前面抛 `ArrayIndexOutOfBoundsException`；本库在造的时候就
拒绝。那一行因此没有进表，另写一例 `AWindowBeforeTheBytesIsRefusedAtOnceHere` 钉住本库的选择。

### 6.67 StringReader 的二十三段跑动与 java 逐条对照（2026-10-27，23 段）

`testReader` 13 → 14 例，并修了 §5.43。这个目录原来只有四例问 StringReader，且各问一面；
这一批问跑动。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/io/stringreader/SR109.java` → `sr109.txt`）。

```
<字符的编号，逗号分隔>|<步骤>   r 读一个   rb:n 读 n 个   sk:n 跳过
                               rd 就绪     mk:n 标记       rs 复位    c 关掉
```

**23 段改后逐条相同。** 钉住的 java 事实：

- 标记**永不失效**（字符都在手上），没有标记时 `reset` 落到第一个字符；读到尽头之后再
  `reset` 照样回起点，`read` 再答 -1；
- **`ready` 在正常读的时候恒答真** —— 字符都在手上，不用等；
- `skip` 到头就停并答真跳过的个数，负数答 0；空串上读 -1、`ready` 仍答真；
- 关掉之后 `read`、`ready`、`reset`、`mark`、`skip` **一律 IOException**，再关一次不报错；
- `mark(-1)` 是 `IllegalArgumentException`，而 `mark(9)`（限额比剩下的还大）照收 ——
  限额在这个类上没有意义，只有「负数不是限额」这一条要管。

变异 4 组全部转红（`/home/xilong/tmp/mut_109.py`）：关掉之后照样「就绪」、照样复位、
负限额照收、`skip` 越过末尾。

### 6.68 BufferedWriter 的十七段跑动与 java 逐条对照（2026-10-27，17 段）

`testBufferedWriter` 13 → 14 例。上一批（§5.43）在 `StringReader` 上撞出「关掉之后还有三扇门
没关」，这一批就是顺着那条线来查同族的写入侧 —— 结果是它查得很齐：`EnsureOpen()` 在
`Write`、`FlushBuffer`、`Flush`、`Close` 上都调了，关闭之后写入、`newLine`、`flush`
一律 `IOException`，与 java 一致。

真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/io/bufferedwriter/BW110.java` → `bw110.txt`）。

```
<缓冲格数>|<步骤>   c:hh 写一个字符   s:hh,hh 写一串   w:hh,hh:off:len 写一个窗口
                   n 底层现在有什么（按「几个:编号,…」答）  nl 换行   f flush   cl 关掉
```

**17 段逐条相同。** 钉住的 java 事实：

- 装得下的写**等在缓冲里**（写一个之后底层还是 0 个字符），满了才推下去；
- 块**不小于缓冲**时先推空再直写 —— 所以一格缓冲的 `1|` 每写一个都立刻到底层；
- `newLine()` 走同一个缓冲（两次换行在八格缓冲里也先等着）；
- 关闭会把攒着的推下去；之后写与 `flush` 都是 `IOException`，**而读底层仍然可以**
  （底层是另一条流，关的是缓冲这一层）；
- 缓冲格数不是正数时造不出来（`IllegalArgumentException`），之后每一步都被问到「没有东西」上。

**三行没有进表，各有各的由头**：

1. 窗口越界那两行只差异常的**名字** —— java 是 `StringIndexOutOfBoundsException`，本库对
   数组与文本只有一种 `IndexOutOfBoundsException`（§8 第 8 条那一族）；
2. `append` 那几行没进表：这一批走的是「写」的三条路，字符序列那一条留待 `Writer` 那一批。

变异 3 组全部转红（`/home/xilong/tmp/mut_110.py`）：`EnsureOpen` 恒真、`FlushBuffer` 不推
下去、`newLine` 什么都不写。

### 6.69 StringWriter 的二十段跑动与 java 逐条对照（2026-10-27，20 段）

`testStringWriter` 9 → 10 例。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/io/stringwriter/SW111.java` → `sw111.txt`）。

```
c:hh 写一个字符   s:hh,hh 写一串   s:hh,hh:off:len 写一个窗口
a:hh,hh 追加一串  a:hh,hh:s:e 追加一个窗口   ac:hh 追加一个字符   an 追加 null
n 现在攒了什么（按「几个:编号,…」答）   f flush   cl 关掉
```

**20 段逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- 写的三条路与追加的三条路**落进同一个缓冲**，先后次序就是进来的次序；
- `append(null)` 落下的是四个字母 `null`（不是什么都不落）；
- **`close()` 什么都不做 —— 关掉之后照写**；`flush()` 也是空转（没有下游）。
  这与 §6.68 的 BufferedWriter 正相反（那里关闭之后写是 `IOException`）；
- 窗口越界是 `StringIndexOutOfBoundsException` —— 本库有专用码
  `E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION`，一开始我拿通用的 `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`
  去对，误以为只是异名。

**这一批先被我自己的探针卡住过一次，值得记下来。** 第一版把 `n` 步写成 `said[i]`，
于是「中文」读回来是 `-28,-72`（那是「中」的 utf-8 头两个字节），我一度以为写入器把
非 ASCII 弄坏了、并中止了这一批。最小复现（临时 gtest）给出的是：

```
String s = 中 文      GetLength()=2   GetChar(0)=20013  GetChar(1)=25991
                      s[0]=-28        s[1]=-72
```

**`String` 的 `GetLength()` 数的是字符，而 `operator[]` 索引的是 utf-8 字节** —— 两者
只在纯 ASCII 文本上碰巧一致。改成 `GetChar(i)` 之后 20 段全绿，写入器本身没有问题。
**凡是要逐字符看一个 `String` 的表，都必须用 `GetChar`；此前所有表都是 ASCII，从未踩到。**

变异 3 组全部转红（`/home/xilong/tmp/mut_111.py`）：关闭答失败、读出来的永远是空串、
写进去的文本被截成一半。

### 6.70 FileInputStream 的十五段跑动与 java 逐条对照（2026-10-27，15 段）

`testFileInputStream` 10 → 12 例。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/io/fileinputstream/FI112.java` → `fi112.txt`）。每段先把字节写进 `/tmp`
下的一个文件，再开一条流读回来 —— 所以这些行同时押在「写进去」与「读出来」两头。

**15 段逐条相同。** 钉住的 java 事实：读到头答 -1 而 `available` 答 0；空文件上两者同样；
`skip` 到头就停并答真跳过的个数；**关掉之后读与问 `available` 都是 `IOException`，再关一次
不报错**；`0xff` 与 `0x80` 按 0..255 读出（不做符号延伸）。

变异 2 组：关闭之后仍能读 → 红；关闭之后仍能问 `available` → **绿（等价）** —— 关掉时
文件描述符一并放掉了，`available(fd)` 自己就失败，去掉那句检查看不出差别。

### 6.71 FileOutputStream 的十四段跑动与 java 逐条对照（2026-10-27，14 段）

`testFileOutputStream` 14 → 15 例。每段给「追加还是重来」、给文件里原有的字节，然后写、
`flush`、关掉；`n` 从**流外面**把文件读回来 —— 所以这些行看的是真正落到文件上的字节，
不是流自己以为写了什么。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/io/fileoutputstream/FO113.java` → `fo113.txt`）。

**14 段逐条相同。** 钉住的 java 事实：

- 不追加的流**一打开就把文件清空**（原有 `abc`、写一个字节，文件里只剩那一个字节）；
- 追加的流接着后面写（`abc` + `d` 得到 `abcd`）；
- 一条流里连写两次是接着写，不是覆盖；空写（0 个字节）不改变文件；
- 关掉之后再写是 `IOException`，再关一次不报错；`0xff`、`0x80`、`0x00` 原样落下。

**变异验证（2026-10-27 补做）**：两组转红、三组查清是等价变异。

- 红：`Write(buffer, offset, size)` 少写一个字节；单字节写歪一个（`buf[0] = byte + 1`）；
- 绿（等价）：去掉 `if (closed && size > 0)` 这道检查 —— 下层 `IoBridge::Write` 在描述符
  已被放掉之后自己就失败，抛的是同一个 `E_IO_EXCEPTION`，**外面看不出差别**；
- 绿（等价）：把那道检查收窄成 `size > 1` —— 同上，且空写本来就不落地；
- 绿：把 `mAppend = false` 写死 —— 这一个重载不是测试走到的那一条（`New(name, append, …)`
  走的是另一个构造器）。

所以这一批的成色与其它各批一致；先前记的「变异待补」到此了结。

### 6.72 还没进表的目录，以及各自要付的代价（2026-10-27）

到这一批为止，`test/libcore/como` 下凡是有 java 对应物、又能拿本机 JDK 当真值的目录，
基本都已经有表了；剩下的要么没有 java 对应物，要么有，但代价不同。这份清单是给下一次
接着做的人看的，**每一条都写了「坑在哪」**，因为踩过。

**没有 java 对应物的（永远不会有表，别再找）**：`util/stdvector`(51)、`util/stdstring`(33)、
`util/dataview`(49)、`core/stringutils`(15)、`security/cca`(22，结构专属)、`util/concurrent/*`
里那些按线程走的（时间相关，不是「同输入同输出」）。

**有对应物但要先解决真值机的**：

- `util/calendar`(37) 与 `util/gregoriancalendar`(20)：`Calendar` 的答案依赖默认时区，
  而 §8.5 已经记过两条日历用例依赖机器默认时区。要配表，**先把时区钉死**（java 侧
  `Calendar.getInstance(TimeZone.getTimeZone("GMT"))`，本库侧 `TimeZone::SetDefaultID`），
  否则换台机器就红；
- `text/simpledateformat`(24)、`util/formatter`(18)、`util/locale`(21)、`util/regex`(48)：
  都走 ICU，答案随 ICU 版本变。要用就得先确认本机 ICU 与 android 那份一致，否则表的红
  不代表缺陷；
- `io/outputstreamwriter`(14)：字符集，同上；
- `io/directbytebuffer`(16)：`CDirectByteBuffer::New(cap, address, fd, isReadOnly, …)`
  **要一个裸地址**，测试得自己 mmap 一块再交进去。能做，但不是「顺手」的量，单独一批；
- `math/bigdecimal`(49) 与 `math/biginteger`(69)：已有 java 表（各 9 处、多张），但**方法面
  远没有问全**（`setScale`/`divide` 的十一种舍入、`toPlainString`/`toEngineeringString`、
  `movePointXxx`、`pow` 的边界）。下一块最肥的一块地就在这里。

**三条留给后来人的经验**（都是这一轮踩出来的）：

1. 凡逐字符看一个 `String` 的表，**用 `GetChar(i)`**，不要用 `s[i]` —— 后者是 utf-8 的字节
   （§6.69）；
2. 做「边界检查」类变异之前，**先做一个必然可观察的变异**（例如少写一个字节）确认表有牙，
   否则分不清「表不灵」与「下层本来就有兜底」（§6.71 补做那一段）；
3. 跑全套前**导出 `RPC_OVER_ZeroMQ_SUPPORT_Enable=enable`**，否则 cmake 重配会悄悄把 ZeroMQ
   掉掉、九个 RPC 二进制假红；`bug_hunting/zeromq` 偶尔会因事件计数抖动，单跑复验即可。

### 6.73 BigDecimal 的舍入族与写法族（2026-10-27，71 行）

`testBigDecimal` 49 → 50 例。§6.72 把这一块列为「最肥的一块地」，这一批先收了最要紧的一半：
**舍入**与**写法**。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/math/bigdecimal/BD116.java` → `bd116.txt`）。

```
27 行  setScale：`<值>|<标度>|<模式>`，每行问两遍 —— 带模式与不带模式
10 行  divide 不带标度：`<a>|<b>`
12 行  divide 带标度：`<a>|<b>|<标度>|<模式>`
15 行  三种写法：toPlainString / toEngineeringString / toString
 6 行  movePointLeft 与 movePointRight（含负位数）
```

**71 行逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- **setScale 的两问不是一个问题**：不带模式就是 `UNNECESSARY` —— 要丢数字就
  `ArithmeticException`，不丢数字才答。`1|0|7` 那一行两种问法都答，而 `1.005` 的两问
  一个答一个拒；
- `1E+10` 保留标度 2 是 `10000000000.00`（精度 13），`0.000` 保留标度 -2 是 `0E+2`
  —— **负标度在 toString 里写成指数**；
- `divide` 不带标度只在**整除**时答，`2.5/0.5` 答 `5`（不是 `5.0`）；`1/0` 是
  `ArithmeticException`（不是别的）；
- `1/3` 带标度 5：UP/CEILING/HALF_UP 答 `0.33334`，DOWN/FLOOR/HALF_DOWN/HALF_EVEN
  答 `0.33333`；
- `toPlainString` 与 `toString` 在负标度与大字上分道：`1E+10` 前者 `10000000000`、
  后者 `1E+10`；`toEngineeringString` 的指数是 **3 的倍数**（`1E+10` → `10E+9`）。

变异 4 组全部转红（`/home/xilong/tmp/mut_116.py`）。

**还没问的另一半**（留给下一批）：`stripTrailingZeros`、`scaleByPowerOfTen`、`pow` 的
边界（0^0、负指数、MathContext）、`divideToIntegralValue` 与 `remainder` 的符号、
`xxxValueExact` 的五个拒绝、`ulp`、`round(MathContext)`。

### 6.74 BigDecimal 的幂、精确窄化、整除与余数（2026-10-27，58 行）

`testBigDecimal` 50 → 52 例，接着 §6.73 末尾那份清单把这一块收完。真值机是本机 JDK 17
（探针已收进仓库：`test/libcore/probes/math/bigdecimal/BD117.java` → `bd117.txt`）。

```
14 行  pow：0..10、负底、0^0、0^-1、2^-1、小数底、1^100、0.1^2
16 行  四个精确窄化：每一行同时问 byte / short / int / long
10 行  divideToIntegralValue 与 remainder：±7 对 ±2、7.5/2、1/0.3、0/5、20 位数/7
 8 行  stripTrailingZeros（含 1E+3、0.10、123.4500）
 5 行  scaleByPowerOfTen（正负指数）
 7 行  ulp
```

**57 行逐条相同。** 钉住的 java 事实：

- **精确窄化是「整且装得下」两件事**：`1.5` 与 `1.0` 里只有后者被接受；`1E+2` 四问都答
  `100`；`128` 被 byte 拒、被 short/int/long 收；`0.00` 四问都答 `0`；
- `pow` 的负指数一律 `ArithmeticException`（不是「取倒数」）；`0^0` 答 1、`0^3` 答 0、
  `0^-1` 与 `2^-1` 拒绝；
- **`remainder` 的符号跟着被除数走**：`-7` 余 `2` 答 `-1`，`7` 余 `-2` 答 `1`，
  `7.5` 余 `2` 答 `1.5`；
- **`divideToIntegralValue` 向零取整**（`-7/2` 答 `-3`，不是 -4）—— 与 `floorDiv` 不同，
  这一条最容易照「向下取整」写错；
- `ulp` 是 `10^-scale`：`1` 答 1、`1.0` 答 0.1、`1E+5` 答 1E+5、`0.001` 答 0.001。

变异 4 组全部转红（`/home/xilong/tmp/mut_117.py`）。

**一处偏离，只记不改**（§8 第 19 条）：零的 `stripTrailingZeros()`。

### 6.75 GregorianCalendar 的十八段跑动与 java 逐条对照（2026-10-27，18 段）

`testGregorianCalendar` 20 → 21 例。§6.72 把日历这一块列为「要先钉住时区」的，这一批
先把时区钉死再问：真值机走 `new GregorianCalendar(TimeZone.getTimeZone("GMT"))`，本库走
`CSimpleTimeZone::New(0, "UTC", …)` 再造日历 —— **两边都不看机器的默认时区**，所以这张表
换台机器也一样。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/util/gregoriancalendar/GC118.java` → `gc118.txt`）。

```
t:<millis> 设时刻     l:0|1 严格 or 宽松    c 清空
s:<字段>:<值> 设      a:<字段>:<n> 加       r:<字段>:<n> 滚
m 读时刻             f 读十个字段（年月日时分秒毫秒、星期、年内第几天、年内第几周）
```

**18 段逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- 纪元 0 是 1970-01-01 星期四（`day_of_week` 5、`day_of_year` 1、`week_of_year` 10）；
  `t:-1` 是 1969-12-31 23:59:59.999；
- **宽松日历把 2000-02-29 收下、2000-02-30 顺延成 2000-03-01**；严格日历（`l:0`）下
  `s:2:13` 要到**读时刻那一刻**才抛 `IllegalArgumentException` —— 设在字段时不抛；
- `add(MONTH,1)` 跨年进位，`add(DATE,31)` 到 1970-02-01，`add(DAY_OF_YEAR,365)` 到 1971-01-01；
- **`roll(MONTH,13)` 不进位**（停在 1970 年内）—— 这是 roll 与 add 的分野；
- 清空之后只设年份，其余字段落回 1970-01-01 00:00:00 的默认。

变异 3 组转红（`/home/xilong/tmp/mut_118.py`、`mut_118d.py`）：`SetLenient` 恒真、
读时刻 +1、不先算时间就直接交 `mTime`。**另两组查清是等价变异**：把 `Calendar::Roll(field,
true)` 换成 `Add` —— GregorianCalendar 自己重写了 `Roll(field, amount)`，走的不是那一条；
把清空后的两个「已设」标记置真 —— 字段都是 0 且 `mIsTimeSet` 已假，算出来一样。

**一处写探针时自己的坑**（值得记）：最初有三行以「现在」为起点（`f;m`、只设年月日的两行），
真值两次跑出来不同 —— 时刻里的时分秒跟着机器时钟走。改法是每行先用 `t:0` 或 `c` 把时刻
钉住。**凡表里出现「现在」，它就不是表。**

### 6.76 Calendar 的字段上下限与周年（2026-10-27，29 行）

`testCalendar` 37 → 38 例。§6.75 给了 GregorianCalendar 的跑动表，这一批问的是**一个字段
到底能取什么**：六问一起问（最小值、最大值、最大者中的最小、最小者中的最大、此刻的实际
最大与最小），因为分开问看不出它们的分野。日历同样钉在 Greenwich。真值机是本机 JDK 17
（探针已收进仓库：`test/libcore/probes/util/calendar/CA119.java` → `ca119.txt`）。

```
22 行  某时刻 × 某字段 × 六问：ERA / YEAR / MONTH / DATE / DAY_OF_YEAR / DAY_OF_WEEK /
       WEEK_OF_YEAR / AM_PM / HOUR_OF_DAY / MINUTE / SECOND / MILLISECOND /
       DAY_OF_MONTH / DAY_OF_WEEK_IN_MONTH，时刻取纪元 0、2000-02（闰）、2001-02（平）、
       1999-12-31、2100-01-01
 7 行  周年设定：firstDayOfWeek（周日/周一）× minimalDaysInFirstWeek（1/3/4），
       问 WEEK_OF_YEAR、它的实际最大值、getWeekYear
```

**29 行逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- **闰年二月**：`getActualMaximum(MONTH)` 与 `getActualMaximum(DATE)` 是两件事 ——
  2000-02 时前者答 1（月份从 0 数）、后者答 29；平年后者答 28；
- **`getMaximum(DATE)` 恒答 31，而 `getLeastMaximum(DATE)` 答 28** —— 「最大」与
  「最小者中的最大」不是一回事，这一对分开问才看得见；
- `getActualMaximum(YEAR)` 答 292278994（公元上限），`getActualMinimum(YEAR)` 答 1；
- 字段 17（`ZONE_OFFSET`）六问一律 `ArrayIndexOutOfBoundsException` —— 内部数组只到 16；
  本库答 `E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION`，同义；
- **周年可以跨年**：1999-12-31 在「周日起、第一周至少 3 天」下属于 **2000** 年的第 1 周，
  `getWeekYear()` 答 2000，而 `get(YEAR)` 仍是 1999。

变异 2 组全部转红（`/home/xilong/tmp/mut_119.py`）。

### 6.77 DirectByteBuffer 的十九段跑动与 java 逐条对照（2026-10-27，19 段）

`testDirectByteBuffer` 16 → 17 例。§6.72 把这一块记为「要一个裸地址」——这一批照目录里
既有的 `MemoryBlock` 做法：自己 `malloc` 一块零内存交给 `CDirectByteBuffer::New`，用完释放。
真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/io/directbytebuffer/DB120.java` → `db120.txt`）。问的是**四个数一起**：
`position/limit/capacity/remaining` 一次读出来，因为 `flip` 与 `compact` 各动其中两个，
分开问看不出它们的关系。

**19 段逐条相同，没有抓到缺陷。** 钉住的 java 事实：

- 新缓冲 0/8/8/8；写两个是 2/8/8/6；`flip` 后 0/2/8/2；`rewind` 是 0/8/8/8；
- **`compact` 把没读的搬到前面**：写过 61 62 63、flip 后读掉 61，compact 之后位置 2、
  上限 8，前两个字节是 62 63；
- 读到底再读 `BufferUnderflowException`，写满了再写 `BufferOverflowException`；
- 位置越界、上限越界、负位置都是 `IllegalArgumentException`；
- **没有标记时 `reset` 是 `InvalidMarkException`**；
- **绝对读 `get(i)` 只受上限约束**：flip 到上限 0 之后 `get(0)` 是
  `IndexOutOfBoundsException`，而上限之内、位置之外的读是合法的。

变异 2 组全部转红（`/home/xilong/tmp/mut_120.py`）：`flip` 不把上限挪到位置上、
`clear` 不把上限挪回容量。

**三处没进表，各有由头**：字节序那一行要 `ByteOrder` 的 coclass 头，这个目录的 include
路径里没有；`duplicate` 与 `slice` 两行交回的是**另一条缓冲**，而这张表只问一条缓冲的
四个数。这三处若要问，得各自再起一张表。

### 6.78 ICU 那些类能不能进表：一次试水的结论（2026-10-27，结论是「不能照 JDK 建表」）

§6.72 把 `simpledateformat`、`formatter`、`regex`、`locale`、`outputstreamwriter` 记为
「走 ICU，先要确认真值机成立」。这一批就是去确认，代价很小，结论如下。

**三套数据源，不是一套**：

| 谁 | 用的数据 |
|---|---|
| 本机 JDK 17 | 自带的 CLDR 数据（与 ICU 库无关） |
| 本库 | **系统 ICU 70**（`ldd libcore.so` → `libicuuc.so.70`、`libicui18n.so.70`、`libicudata.so.70`） |
| Android 8（本库移植的那份） | ICU 58 上下 |

所以「同一输入、两边不同」在这几个目录里**首先是数据版本不同，不是实现不同**。拿 JDK 的
答案去判本库，红的是数据源，不是缺陷。

**两处实证**（探针已收进仓库，`test/libcore/probes/util/locale/LC121.java` → `lc121.txt`）：

1. `Locale.forLanguageTag("zz-ZZ").getISO3Language()` 在 JDK 17 答
   `MissingResourceException` —— 语言表里没有 `zz`，取码就抛。这类「查表查不到」的回答
   随数据版本变；
2. 本库的 `ILocale` **根本没有 ISO3 取码的方法**（只有 `GetLanguage` / `GetCountry` /
   `GetDisplayLanguage` / `GetDisplayCountry` / `GetDisplayVariant` / `ToLanguageTag`），
   所以 JDK 那两个方法在这里连对应的问法都没有。

**因此这三件事不做**：不给这几个目录照 JDK 建真值表；不把「显示名不同」当缺陷登记；
不在这些目录上做变异验证（没有真值就没有判据）。**要真做，得先有「本库那一版 ICU 的
java 底座」**——把 Android 8 的 `libcore/luni` 里那几个类连同 ICU 58 一起搭起来，成本远高于
本轮的其它批次。这一条留在这里，供以后决定要不要付这个成本。

~~**仍然可以做的**：正则的语法错误位置。~~ —— **这一条也不成立**，2026-10-27 当日查证：
本库的正则只答一个 `E_PATTERN_SYNTAX_EXCEPTION`（`libcore/cdl/como/util/regex/Exceptions.cdl`
里就那一个常量），**没有 index 这个出口**；`Pattern::Compile` 在拒绝时把它原样交回
（`libcore/src/como/util/regex/Pattern.cpp` 末段的 `return E_PATTERN_SYNTAX_EXCEPTION;`），
调用方拿不到「第几个字符出错」。java 的 `PatternSyntaxException.getIndex()` 在这里没有对应，
所以错误位置这一面连问法都没有。

剩下唯一还能碰的是**接受与拒绝这一位**（`"("`、`"["`、`"*"`、`"a{2,1}"` 这类明显不合法的
模式两边都拒），但这个决定本身出自 ICU 的解析器，边缘情形随版本变 —— 与本条开头的理由同一个，
所以也不建表。**`SimpleDateFormat` 的模式解析**是纯解析、不经 ICU 数据，仍可做，留给下一批。

### 6.79 全表自检：二十六个探针、二十六张表、三处对不对得上（2026-10-27）

这一批不开新表，做的是把事情对一遍：把仓库里二十六个 java 探针**逐个重新编译、重新跑**，
把它们此刻印出的行数与读者在 README / 各节里被告知的行数比一遍，再看「探针 ↔ 表 ↔ 文档
节号」这条链有没有断的。（脚本 `/home/xilong/tmp/audit_123.py`，跑法就是 javac + java，
`TZ=UTC`。）

| 探针 | 行数 | 表在哪 | 节 |
|---|---|---|---|
| `core/byte/BY103.java` | 57 | `test/libcore/como/core/byte` | §6.61 |
| `core/character/CH104.java` | 40 | `core/character` | §6.62 |
| `core/double/D94.java` | 74（double 41 + float 33） | `core/double`、`core/float` | §6.52 |
| `core/integer/IN100.java` | 57 | `core/integer` | §6.58 |
| `core/long/LN101.java` | 67 | `core/long` | §6.59 |
| `core/math/MA105.java` | 43 | `core/math` | §6.63 |
| `core/short/SH102.java` | 57 | `core/short` | §6.60 |
| `io/bufferedinputstream/BI98.java` | 30 | `io/bufferedinputstream` | §6.56 |
| `io/bufferedoutputstream/BO99.java` | 28 | `io/bufferedoutputstream` | §6.57 |
| `io/bufferedwriter/BW110.java` | 21 | `io/bufferedwriter` | §6.68 |
| `io/bytearrayinputstream/BAI108.java` | 26 | `io/bytearrayinputstream` | §6.66 |
| `io/bytearrayoutputstream/BA106.java` | 28 | `io/bytearrayoutputstream` | §6.64 |
| `io/datastream/DS97.java` | 33 | `io/datastream` | §6.55 |
| `io/directbytebuffer/DB120.java` | 22 | `io/directbytebuffer` | §6.77 |
| `io/fileinputstream/FI112.java` | 16 | `io/fileinputstream` | §6.70 |
| `io/fileoutputstream/FO113.java` | 14 | `io/fileoutputstream` | §6.71 |
| `io/pushbackinputstream/PB96.java` | 36 | `io/pushbackinputstream` | §6.54 |
| `io/stringreader/SR109.java` | 23 | `io/reader` | §6.67 |
| `io/stringwriter/SW111.java` | 20 | `io/stringwriter` | §6.69 |
| `math/bigdecimal/BD116.java` | 71 | `math/bigdecimal` | §6.73 |
| `math/bigdecimal/BD117.java` | 60 | `math/bigdecimal` | §6.74 |
| `math/mathcontext/MC107.java` | 28 | `math/mathcontext` | §6.65 |
| `util/bitset/BS95.java` | 39 | `util/bitset` | §6.53 |
| `util/calendar/CA119.java` | 29 | `util/calendar` | §6.76 |
| `util/gregoriancalendar/GC118.java` | 18 | `util/gregoriancalendar` | §6.75 |
| `util/locale/LC121.java` | 31 | 不建表（§6.78） | §6.78 |

**结果：二十六个探针全部编译通过、全部跑出预期形状；二十五处行数与记录一致，一处不一致，
已修**：

- `core/double/D94.java` 印 **74** 行，而 README 里写的是 41 —— 41 只是 double 那一半，
  另 33 行（float 26 个值 + 7 对）喂的是 `core/float` 那张表（§6.52 的后半）。README 改成
  「74（41 for double, 33 for float）」。

**几点值得记的**：

1. 探针与表之间有一条隐含约定：**探针印的行数 ≥ 表里的行数**，差额是那些「登记为偏离、
   特意没有进表」的行（例如 `BO99` 28 印 / 25 进表，`BAI108` 26 / 25，`DB120` 22 / 19）。
   这次自检没有让任何一张表的行数**超过**探针，说明没有凭空写进去的行；
2. 每张表的文件里都留着它自己的**行数宏**（`HOW_MANY_...`），而用例断言的是逐行相等，
   所以「表少一行」不会被静默放过；
3. 自检脚本不进仓库（它只是把探针重跑一遍），但它跑出来的**行数表**进了 README 与本节的
   对照表 —— 下次再跑，比这两个数就知道有没有漂。

### 6.80 一族之内谁规矩、谁不规矩（2026-10-27，跨批汇总）

这一批不开新表，做的是把**散在各批里的同一族事实收拢**。它们各自在当时的表里都验过，
但只有并排看才发现「同一族里谁跟谁不一样」——而这正是写新代码时最容易照错的地方。

#### 一、`compare` 五兄弟，两个归一化、三个答差值（§6.58、§6.59、§5.40、§5.41、§6.62）

| 类 | java 的答法 | 本库 |
|---|---|---|
| `Integer.compare` | `-1 / 0 / 1` | 同 |
| `Long.compare` | `-1 / 0 / 1` | 同 |
| `Short.compare` | **`x - y`（差值）** | 改后同（§5.40） |
| `Byte.compare` | **`x - y`** | 改后同（§5.41） |
| `Character.compare` | **`x - y`** | 本来就同（§6.62） |

**规律**：窄的那三个（`Short` / `Byte` / `Character`）答差值，宽的两个答符号。原文先按
「都归一化」写，两批里各撞了一次（§5.40、§5.41 是修，§6.62 是我记错了、查证后撤回）。

#### 二、无符号读法（§6.59、§6.60、§6.61、§8 第 14 条）

- `parseUnsignedLong("18446744073709551615")` 答 **-1**：那 64 个 1 读成有符号的样子；
  `parseLong` 对同一串是 `NumberFormatException`；
- `parseUnsignedLong("-1")` **拒绝** —— 无符号读法不认负号；
- `divideUnsigned` / `remainderUnsigned` / `compareUnsigned` 把负数当最大的数：
  `divideUnsigned(-1, 2)` 答 9223372036854775807、`compareUnsigned(-1, 2)` 答 1；
- 除数为零时那两个是 **`ArithmeticException`**（不是别的）；
- **一处偏离**：`toUnsignedString(value, radix)` 对界外进制（0、1、37、-1），java 一律
  **落回十进制**、从不抛；本库答 `E_NUMBER_FORMAT_EXCEPTION`（§8 第 14 条，写进契约的选择）。

#### 三、浮点窄化到整数（§5.38）

JLS 5.1.3 三条一起：**NaN → 0**、**越界饱和**到该种数的 MAX / MIN、其余**向零取整**；
而 `byte` / `short` 是**先按 `int` 转换再截断**（所以 `(byte)1.797e308` 是 -1，不是 0）。
本库原来直接用 C++ 强转，x86 上越界给 MIN 或 0，四处（`Byte/Short/Integer/Long` ×
`double/float`）一并改了。

#### 四、「关掉之后」谁拒谁不拒（§5.43、§6.66–§6.71、§8 第 13 条）

| 类 | 关掉之后 | 本库 |
|---|---|---|
| `BufferedOutputStream` | **照收**（只进缓冲，底层容忍就不报错） | 拒（`E_IO_EXCEPTION`，§8 第 13 条） |
| `BufferedWriter` | 拒（写与 `flush` 都 `IOException`） | 同 |
| `StringWriter` | **什么都不做**，照写 | 同 |
| `StringReader` | 五问（读 / 就绪 / 复位 / 标记 / 跳过）**全拒** | 三处原来没查，已补（§5.43） |
| `ByteArrayInputStream` | **没有「关掉」这回事** | 同 |
| `FileInputStream` / `FileOutputStream` | 读 / 写都 `IOException`，再关一次不报错 | 同 |

**教训**：「关掉」这件事只要有一处漏了就等于没关（§5.43），而 java 自己在这一族里也**并不
统一** —— 写缓冲的有两种做法，读缓冲的干脆没有这个概念。

#### 五、标记（`mark`）能撑多久（§6.54、§6.56、§6.66、§6.67）

| 类 | 标记何时失效 |
|---|---|
| `BufferedInputStream` | **读过去多少就失效**：限额是「标记之后读过多少」，同一个限额在不同缓冲大小下答案不同 |
| `ByteArrayInputStream` | **永不失效**（字节都在手上） |
| `StringReader` | **永不失效**，且没有标记时 `reset` 落到起点（不是报错） |
| `PushbackInputStream` | `markSupported` 答假，`reset` 答 `IOException` |

#### 六、`skip` 的负数（§6.55、§6.66–§6.71、§8 第 18 条）

多数答 **0**（`ByteArrayInputStream`、`StringReader`、`InputStream.skip` 的契约）；
`DataInputStream.skipBytes` 答**真跳过的个数**；而 `FileInputStream.skip(-1)` 在 java 里是
**`IOException`**，本库答 **-1** 且不报错（§8 第 18 条，只记不改）。

#### 七、两条「读一个对象」的坑（§6.69）

1. **`String` 的 `GetLength()` 数的是字符，`operator[]` 索引的是 utf-8 字节** —— 只在纯
   ASCII 上碰巧一致；逐字符看一个 `String` 必须用 `GetChar(i)`；
2. 拼答案时**不要用「串长度是不是零」判断是不是第一个答案** —— 第一个答案可能本身就是空串
   （`readUTF` 读长度为零），那样会少一个分隔符。

#### 八、真值机本身的三种「不能」（§8 第 16、19 条、§6.78）

- **版本差**：`toRadians` / `toDegrees`（Android 与 JDK 17 的写法不同，差 1 个 ulp）；
- **身份哈希**：`MathContext.hashCode()` 建在枚举常量的身份哈希上，跨机器不稳；
- **数据源不同**：一切走 ICU 的（`Locale` / 格式化 / 正则的边界），JDK 用自带 CLDR、
  本库用系统 ICU 70、Android 8 是 ICU 58 —— 两边不同首先是**数据版本**不同。

---

**这一节怎么用**：写新代码时先在这里查它属于哪一族；表里的每一格都能顺着节号走回
那一批的探针与真值，不是转述。

### 6.81 空实现的审计：一百二十一减到五十五，再减到「没有该改的」（2026-10-27）

§5.44、§5.45 连着修了两处「java 有行为、本库只有一句 `return
E_UNSUPPORTED_OPERATION_EXCEPTION;`」，于是这一批把这一类整个数一遍，看还有没有。

```
grep -rn "return E_UNSUPPORTED_OPERATION_EXCEPTION;" --include=*.cpp libcore/src | wc -l
121
```

121 处里大部分不是「整个方法是桩」——有的是分支里的一行（例如 `IsSupported` 的一条路）。
按「方法体只有这一句」筛，剩 **55 处**。逐一看过，**没有一处是该改的**，理由分三类：

**一、java 自己也抛（忠实）**：

| 位置 | java 的同一处 |
|---|---|
| `CharsetDecoder::IsCharsetDetected` / `GetDetectedCharset` | `UnsupportedOperationException`（实测本机 JDK 17 就是抛） |
| `Calendar::GetWeekYear` / `SetWeekDate` / `GetWeeksInWeekYear`（基类） | 基类抛 `UnsupportedOperationException`；能答的是子类 |
| `NumberFormat::GetRoundingMode` / `SetRoundingMode` / `GetCurrency` / `SetCurrency`（基类） | 基类同样抛；能答的是 `DecimalFormat` |
| `AbstractList::Set/Add/Remove`、`AbstractCollection::Add`、`AbstractMap::Put`、`Arrays::Remove` | 抽象集合的默认实现就是抛 |
| `Thread::Stop/Destroy/Suspend/Resume` | java 8 起同样抛 |
| `ImmutableGregorianDate` 的十七个 `SetXxx`/`AddXxx` | 名字里就写着不可改，java 同样抛 |
| `ByteBuffer::SetAccessible`、`File::ToURL` | 本库自加的口子，`como/net/IURL.cdl` 里写明没有 IURL 可交 |

**二、具体类补上了（基类桩是对的）**：上文那三族都能在子类里答 ——
`GregorianCalendar::GetWeekYear/SetWeekDate/GetWeeksInWeekYear` 都实现了（§6.75 那张表的
`getWeekYear` 一行就是判据，1999-12-31 答 2000）；`DecimalFormat::GetRoundingMode/GetCurrency`
都实现了（后者走到 `mSymbols->GetCurrency`）。

**三、判定一个桩是不是缺陷的准绳**（这一批最值得留下的东西）：

> **看 java 的同一个方法答不答得出值。** java 自己抛 `UnsupportedOperationException`，
> 这一边答 `E_UNSUPPORTED_OPERATION_EXCEPTION` 就是**忠实**；java 答得出值，这一边还是桩，
> 才是**缺陷**。

按这条准绳回头看：§5.44 的 `StringUtils::ToString(str, charset)` 与 §5.45 的
`ByteArrayOutputStream::toString(charset)` 之所以是缺陷，正是因为 **java 在同样的位置答得出
值**（`new String(bytes, "utf-8")` 与 `baos.toString("utf-8")`）。那两处现在都修好了，
各有一张/一条用例钉住。

**所以这一批的结论是：这一类到此没有该改的了。** 实现侧若还有活，不在「空方法」上，而在
**行为不完整**上 —— 那要靠新的真值表去找，正是前面三十多批在做的事。

### 6.82 八处修复的复盘：它们其实只有四种形状（2026-10-27）

这一轮（第 92–127 批）修了八处。单独看是八个故事，并排看只有四种形状 —— 记下来，比逐个
故事有用。

| # | 出处 | 修的是什么 | 形状 |
|---|---|---|---|
| 1 | §5.37 `FloatingDecimal` | 例外值的两问只写日志、答 `NOERROR`、**出参一个字都没写** | 报了成功却没写结果 |
| 2 | §5.38 `CDouble` / `CFloat` | 四个窄化用 C++ 强转，不是 JLS 5.1.3（NaN→0、越界饱和、先按 int 再截断） | 拿语言的默认当规范 |
| 3 | §5.39 `BitSet` | 无参造法没 `InitWords(64)`，`size()` 答 0 | 造出来但状态没立住 |
| 4 | §5.40 `Short.compare` | 答符号（-1/0/1），java 答**差值** | 抄错了兄弟 |
| 5 | §5.41 `Byte.compare` | 同上 | 抄错了兄弟 |
| 6 | §5.42 `MathContext.toString` | 舍入模式印**序数**，java 印**名字**，于是文本读不回来 | 拿语言的默认当规范 |
| 7 | §5.43 `StringReader` | 关掉之后 `ready` / `reset` / `mark` 三问照答，java 一律拒 | 同一个类里有的查了、有的没查 |
| 8 | §5.45 `ByteArrayOutputStream.toString(charset)` | 先解成文本再取字节，**两次解码**中间丢了原始字节 | 拿语言的默认当规范 |

**四种形状**：

**一、拿语言的默认当规范（2、6、8）** —— 三处，是这一轮最多的一类。C++ 的 `static_cast`
对装不下的数什么也不保证；`String::Format("%d", enum)` 印的是序数；`String(bytes)` 是
**解码**而不是「把字节塞进字符」。三处都是「代码写得通顺、编译通过、在常见输入上也对」，
错在把所用的语言的默认行为当成了 java 的语义。

**二、同一个类里有的查了、有的没查（1、7）** —— `FloatingDecimal` 的四问里两问拒、两问
只写日志；`StringReader` 的五问里两问查了「关掉了没有」、三问没查。**自己人就是判据**：
同类里另一处的写法已经把答案摆在那里了。

**三、抄错了兄弟（4、5）** —— `compare` 五兄弟里 `Integer`/`Long` 归一化、`Short`/`Byte`/
`Character` 答差值。前两处照归一化写，正好抄错了那一个。

**四、造出来但状态没立住（3）** —— 对象造出来了、方法也答得出，只是该在构造时建立的不变量
没建（一个字的空位）。

**为什么原来的用例都没抓到**（这一条最值得记）：

| 修的那处 | 原用例为什么绿 |
|---|---|
| `Short.compare` / `Byte.compare` | 只用了差为 ±1 的对，两种写法在那几对上同值 |
| `CDouble` 窄化 | 用的都是落在 int 范围内的值，强转与饱和同值 |
| `BitSet` 无参 | 只问过「设了之后 `size()` 有没有长大」，没问过刚造出来的 `size()` |
| `MathContext.toString` | 只断言过它印得出东西，从没把印出来的那串**读回去** |
| `StringReader` 关掉之后 | 只问过「关掉之后读」，没问过「关掉之后就绪/复位/标记」 |
| `ByteArrayOutputStream` 字符集 | 那一族本来就没进表（桩），ASCII 输入下两种写法同值 |

**共同点：每一处都在「两种写法恰好同值」的输入上被测过。** 这也是为什么这一轮的做法是
**先取真值表再改**：表的作用不是多测几条，而是把「恰好同值」的那一片挖开 —— 取边角值
（±0、MAX/MIN、次正规、`0x80`）、取成对（±7 对 ±2）、取来回（印出来再读回去）。

**给后来人的三条**：

1. 凡「转换」都问一句**规范怎么写的**，而不是问「代码跑通了吗」——`static_cast`、`%d`、
   字符串构造是三处已经出过事的地方；
2. 凡「同一个类里有一处查了某个条件」，就把其余几处都看一遍 —— 同类之间互相是判据；
3. 凡「有一族兄弟」，先看它们是不是同一个规矩（`compare` 五兄弟分了两种），再动手抄。

### 6.83 不是 ASCII 数字的文本：java 按「这个字符算几」读，本库本来就对（2026-10-27，10 行）

`testInteger` 28 → 29 例。按 §6.82 的「取边角」思路问一件从没问过的事：文本里的数字不是
ASCII 的时候怎样。真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/core/integer/IN129.java` → `in129.txt`）。

**10 行逐条相同，本库本来就对** —— 它走 `Character::Digit`，与 java 同一套规矩：

- 全角（`ff11 ff12 ff13`）、阿拉伯-印度（`0661 0662 0663`）、天城文（`0967 0968 0969`）、
  扩展阿拉伯-印度（`06f1 06f2 06f3`）写的 123，**在 10/16/36 三种进制下都答 123 / 291 / 1371**
  —— java 是按「这个字符在本进制下算几」来读的，与它写在哪个块无关；
- **`U+00B2`（上标二）被拒**：它有数值，但 `Character.digit(c, radix)` 不认它是本进制的数字。
  「有数值」与「是数字」是两件事 —— 这一条最容易在自写解析器里做错；
- **全角加号（`ff0b`）不是正号**：只有 ASCII 的 `+` / `-` 才算符号，全角的不算；
- 数字中间夹一个空格仍然拒；ASCII 一与全角二混写可以（`12` / `18` / `38`）。

变异 2 组全部转红（`/home/xilong/tmp/mut_129.py`）：只认 ASCII 数字、凡有数值就算数字。

**这一批不写「没有抓到缺陷」就完事**：这些行现在钉住了三条容易改错的规矩，其中
「上标二不是数字」与「全角加号不是符号」两条，正是自写解析器最常见的错法。

### 6.84 decode 与 parseInt：两套规矩，本库都对（2026-10-27，34 行）

`testInteger` 29 → 30 例。`decode` 与 `parseInt` 是**两套规矩**，这一对从没并排问过：
`decode` 认 `0x` / `0X` / `#` 三种十六进制写法，也认前导 `0` 的八进制写法，`parseInt` 全都不认。
真值机是本机 JDK 17（探针已收进仓库：
`test/libcore/probes/core/integer/IN130.java` → `in130.txt`）。

**34 行逐条相同，本库本来就对。** 钉住的 java 事实：

- 四种写法并排：`10` 答 10、`010` 答 **8**、`0x10` 答 16、`#10` 答 16、`0X10` 答 16；
- **符号必须在进制前缀外面**：`-0x10` 答 -16、`-010` 答 -8、`+0x10` 答 16；`+-1`、`+`、`-`、
  空串一律拒绝；
- `0x` 后面没有数字是拒；**`0b10` 不收**（java 没有二进制前缀）；`0xg` 拒；前后有空格都拒；
- **越界按位读**：`0xffffffff` 答 **-1**、`077777777777` 答 -1（不是拒绝，也不是 4294967295）；
- `00` 答 0（前导零之后还有一个零，仍按八进制读）。

变异 2 组全部转红（`/home/xilong/tmp/mut_130.py`）：前导零不再算八进制、`#` 不再算十六进制。

**一处解释器的限制，不是本库的缺口**：真值里有「空文本」那一行（答 `NumberFormatException`），
但生成器把每一行的 spec 当作非空来筛，空串被筛掉了，所以表里是 34 行而不是 35 行。要补的话，
得给生成器加一条「spec 可以是空串」的分支。

### 6.85 Short 的 decode：先按宽数读、再按窄宽度查范围（2026-10-27，34 行）

`testShort` 17 → 18 例。`decode` 在窄类型上的规矩与 `parseInt` 不同：它**先按宽的整数读**
（认 `0x`/`0X`/`#`/前导零），**再按目标宽度查范围**。这一批问的就是后一半。真值取自 §6.84
那张表的第五列（与 Integer 那张同一批文本）。

**34 行逐条相同，本库本来就对。** 钉住的事实：

- `0x7fff` 答 32767，而 `0x8000` 答 **`NumberFormatException`**（32768 装不进 short）；
- `0177777`（65535）、`0xffffffff`、`077777777777` 都拒；
- `-0x10` 答 -16、`0x7f` 答 127、`0377` 答 255；
- 语法那一半与 Integer 同：`0b10` 不收、符号必须在前缀外面、空串与空白都拒。

变异 1 组转红：把 `StringUtils::ParseShort` 里的 `i < MIN || i > MAX` 去掉，那六行立刻红。

**一处我自己的错误，如实记**：第一版把真值的列数错了（`part[3]` 是 Long 列，Short 是
`part[4]`），于是「红」出六行，我一度以为本库缺范围检查。核对后本库一直在查，错的只是我取的
列。**表的价值也在这里：它把我的取数错误立刻暴露成六行红，而不是悄悄放过。**

### 6.86 decode 一族四宽度齐了：同一批文本，四处范围（2026-10-27，34 行 ×2）

`testByte` 18 → 19 例、`testLong` 23 → 24 例。真值仍取自 §6.84 那张表（同一批文本、同一批
java 答案的第 3 列与第 5 列），于是 **Integer、Short、Byte、Long 四张 decode 表是同一批文本
在四个宽度上的对照**。

**两张表 34 行逐条相同，本库本来就对。** 钉住的是「按宽度查范围」那一半：

| 文本 | int | long | short | byte |
|---|---|---|---|---|
| `0x7f` | 127 | 127 | 127 | 127 |
| `0x80` | 128 | 128 | 128 | **拒** |
| `0x7fff` | 32767 | 32767 | 32767 | **拒** |
| `0x8000` | 32768 | 32768 | **拒** | 拒 |
| `0x7fffffff` | 2147483647 | 2147483647 | 拒 | 拒 |
| `077777777777` | **-1** | 8589934591 | 拒 | 拒 |

最后一行是这一族最值钱的一格：同一个文本，**int 那一个按位读成 -1**（32 位装不下，
`decode` 走 `parseInt` 的按位那一条），**long 那一个答 8589934591**（装得下），两个窄宽度
一律拒。三套答案，一个文本。

变异 1 组转红（`ParseByte` 的范围检查去掉，Byte 那六行立刻红）。

**这一族到此收口**：四个宽度的 `decode` 都有表，彼此互为判据 —— 以后谁改动其中一处，
另外三张表就是它最直接的对照。

### 6.87 valueOf 与 decode：同一批文本，两个入口正好相反（2026-10-27，10 行）

`testInteger` 30 → 31 例。三个入口三套规矩，其中 `valueOf` 与 `decode` 最容易混：

| 文本 | `valueOf` | `decode` |
|---|---|---|
| `10` | 10 | 10 |
| `010` | **10** | **8** |
| `0x10` | **拒** | **16** |
| `#10` | 拒 | 16 |
| `-0x10` | 拒 | -16 |
| `" 10"` / `"10 "` | 拒 | 拒 |
| 空文本 | 拒 | 拒 |
| `2147483648` | 拒 | 拒 |

**`valueOf` 只收十进制**：`010` 是十、`0x10` 拒；而 `decode` 把 `010` 读成 8、`0x10` 读成 16。
同一批文本，两个入口在「带进制的写法」上**正好相反**。10 行逐条相同，本库本来就对
（真值机本机 JDK 17，探针 `test/libcore/probes/core/integer/IN133.java` → `in133.txt`）。

**`getInteger` 那 11 行没有进这张表**：目录里既有的
`WhatIsReadOfTheSystemPropertiesAsJavaDoes` 已经用手写断言覆盖了它（属性缺失答 null、
超范围答 null、`0x`/`#`/前导零三种写法、`-0x10` 答 -16），这一批不重复。

**顺带补上 §6.84 欠的那一行**：这张表里**有空文本**（答 `NumberFormatException`）——
这一批的生成就地取列、不经过「spec 非空」的判断，空文本因此首次进了表。

### 6.88 Short 的 valueOf：parseShort 加一层箱子，与 decode 并列（2026-10-27，13 行）

`testShort` 18 → 19 例。`valueOf` 是 `parseShort` 加一层箱子：**只收十进制、按本宽度查范围**，
与 `decode` 并列而不是在其之上 —— `decode` 读进制前缀，`valueOf` 一律拒。

| 文本 | `valueOf` | `decode` |
|---|---|---|
| `010` | 10 | 8 |
| `0x10` | 拒 | 16 |
| `32767` | 32767 | 32767 |
| `32768` | **拒** | **拒** |
| `-32769` | 拒 | 拒 |

13 行逐条相同，本库本来就对。变异 1 组转红（去掉 `ParseShort` 的范围检查）。

**这一族的分工记在这里**：`parseXxx` 与 `valueOf` 是**同一条路**（后者只多一层装箱），
`decode` 是另一条（多认三种进制写法），`getInteger`/`getLong` 是第三条（读系统属性，
读不出**答 null 而不抛**）。四个入口四条判据，各自都有表或手写用例。

### 6.89 valueOf 在四个宽度上齐了，一处数字的更正（2026-10-27，13 行 ×2）

`testLong` 24 → 25 例、`testByte` 19 → 20 例。真值与 §6.88 那张 Short 的同一批文本，于是
`valueOf` 在四个宽度上也有了对照：

| 文本 | int | long | short | byte |
|---|---|---|---|---|
| `10` | 10 | 10 | 10 | 10 |
| `010` | 10 | 10 | 10 | 10 |
| `0x10` | 拒 | 拒 | 拒 | 拒 |
| `32767` | 32767 | 32767 | 32767 | **拒** |
| `32768` | 32768 | 32768 | **拒** | 拒 |
| `128` | 128 | 128 | 128 | **拒** |
| `2147483648` | 拒 | 2147483648 | 拒 | 拒 |
| 空文本 | 拒 | 拒 | 拒 | 拒 |

**`010` 在四个宽度上都答 10** —— 与 §6.86 的 decode 表（答 8）正好并排：同一批文本，
`valueOf` 一律十进制、`decode` 一律按前缀读。

两张表 13 行逐条相同，本库本来就对。**变异没有再单跑**：这两张表走的是 §6.88 已验过的那条路
（`ParseShort` / `ParseByte` 的范围检查），去掉那道检查时 Short 那张表已在第 134 批转红。

**一处数字的更正**：这批提交 `83dbb492` 的信息里写「3517 例」，套件实际是 **3518 例**
（testLong +1、testByte +1 = 3516 + 2）。以本节为准。

### 6.90 Long.getLong：第四条入口，文本入口矩阵到此齐了（2026-10-27，12 行）

`testLong` 25 → 26 例。`getLong` 不是 `valueOf`：它按 **decode 的规矩**读系统属性，
**读不出答 null 而不抛**；第二列是「带默认值」的那个形状。

| 属性值 | `getLong(name)` | `getLong(name, 7)` |
|---|---|---|
| `10` | 10 | 10 |
| `0x10` / `#10` | 16 | 16 |
| `010` | **8** | 8 |
| `" 10 "` / `abc` / 空串 / 不存在 | **null** | 7 |
| `0x100000000` | 4294967296 | 4294967296 |
| `9223372036854775808` | **null** | 7 |
| `0x7fffffffffffffff` | 9223372036854775807 | 同 |

12 行逐条相同，本库本来就对。

**文本入口矩阵到此齐了**（四条入口 × 四个宽度）：

| 入口 | 规矩 | 读不出 | 判据在哪 |
|---|---|---|---|
| `parseXxx` | 只十进制 | 抛 | §6.60–§6.62 那三张 parse 表 |
| `valueOf` | 只十进制，再按宽度查范围 | 抛 | §6.88、§6.89 |
| `decode` | 认 `0x`/`0X`/`#`/前导零，再按宽度查范围 | 抛 | §6.84、§6.85、§6.86 |
| `getInteger` / `getLong` | 按 decode 的规矩读属性 | **答 null** | 既有手写用例、§6.90 |

四条入口的差别都在这张表里：**同一条文本 `010`，parse/valueOf 答 10、decode 与 getXxx 答 8**；
同一条 `0x10`，parse/valueOf 拒、decode 与 getXxx 答 16。这是这一族最容易被抄错的两格。

### 6.91 这一轮的结论与下一步（2026-10-27，收尾）

这一节不记新东西，把散在前面几十节里的结论收成一段话，供接手的人十分钟内看完。

#### 一、做到了什么

| | |
|---|---|
| 新起的「java 答什么」真值表 | **35 张**（每张 10–483 行不等） |
| 用例 | 3475 → **3519**（+44） |
| 修掉的真缺陷 | **8 处**（四种形状，见 §6.82） |
| 从桩变成实现 | 1 处（`StringUtils` 的字符集那一支，§5.44） |
| 登记为「不该改 / 改不了」的偏离 | **14 处**（§8 全节） |
| 变异验证 | 150 组转红，14 组查清是同值等价 |
| 可复跑的真值探针 | **31 个**，全在 `test/libcore/probes/`，README 写明每个喂哪张表 |

#### 二、哪些面已经钉死（有表，改动会被立刻发现）

数值类的全部静态面（`Integer` / `Long` / `Short` / `Byte` / `Character` / `Math` 里规范上精确
那些）、浮点的文字与位（`FloatingDecimal`、`Double`、`Float`）、大数与舍入（`BigDecimal` 两族、
`MathContext`）、集合与位图（`BitSet`）、日历（`Calendar` 与 `GregorianCalendar`，钉在
Greenwich）、`io` 里各类流的跑动（缓冲、字节数组、管道回退、文件、数据流、读写字符流、
直接缓冲）、`BigInteger` / `FDBigInteger`。**这些地方的改动，跑一遍套件就有判据。**

#### 三、刻意不碰的（有理由，不是遗漏）

- **走 ICU 的**（`Locale`、`SimpleDateFormat`、`Formatter`、`Regex`、`OutputStreamWriter`）：
  JDK 自带 CLDR、本库链系统 ICU 70、Android 8 是 ICU 58 —— 两边不同首先是**数据版本**不同，
  拿 JDK 当真值会把正确实现判红（§6.78 有实测）；
- **真值机问不了的**：`Math.toRadians` / `toDegrees`（版本差 1 ulp）、`MathContext.hashCode`
  （枚举身份哈希）、`String[ ]` 与 `String.charAt` 的分野（`operator[]` 数字节，§6.69）；
- **两边契约不同的**：码点那一族（一边收 `int` 一边收 `Char`，§6.62）。

#### 四、修过的八处，形状只有四种（§6.82）

**拿语言的默认当规范**（3 处，最多）、**同一个类里有的查了有的没查**（2 处）、**抄错了兄弟**
（2 处）、**造出来没立住不变量**（1 处）。而它们之所以一直没被发现，是因为**每一处都在「两种
写法恰好同值」的输入上被测过**。

#### 五、下一步的三个方向（按代价排）

1. **零成本**：继续按 §6.82 的「取边角」思路给已有表补行 —— 这一轮后半段就是这样做的
   （非 ASCII 数字、`decode` 四宽度、`valueOf` 四宽度），每批都能钉住几条容易改错的规矩；
2. **小成本**：`io` 与 `util` 里还有几处「行为不完整」（不是空方法，是分支没做完）——
   找法是拿同族已钉死的表去比，例如 `BufferedWriter` 与 `BufferedOutputStream` 对
   「关掉之后」的处理就不一致（§8 第 13 条记着一处）；
3. **大成本**：要碰 ICU 那一族，得先搭「本库那一版 ICU 的 java 底座」（把 Android 8 的
   `libcore/luni` 那几个类连同 ICU 58 一起搭起来）。§6.78 估过，代价远高于本轮任何一批。

#### 六、方法上留下的三条

1. **先取真值表，再改实现** —— 表的作用不是多测几条，而是把「恰好同值」的那一片挖开；
2. **变异要有牙**：做「边界检查」类变异之前，先做一个必然可观察的变异（例如少写一个字节）
   确认表不是空的（§6.71 的教训）；
3. **等价变异要查清并写下来** —— 这一轮有 14 组，每一组都记了「为什么在外层看不见」，
   它们比红的那 150 组更能说明代码的分层。

### 6.92 专治抄表的十二个字符（2026-10-27，12 行）

`testCharacter` 16 → 17 例。按 §6.91「零成本」那一栏给已有表补边角：挑的都是**照一张
char 表顺手写就会写错**的那些字符。

| 字符 | `digit(c,10)` / `digit(c,16)` | 大写 | 小写 | type |
|---|---|---|---|---|
| `ß` 00df | -1 / -1 | **00df（不变）** | 00df | 2 |
| `İ` 0130 | -1 / -1 | 0130 | **0069（丢点）** | 1 |
| `ς` 03c2 | -1 / -1 | **03a3** | 03c2 | 2 |
| `Σ` 03a3 | -1 / -1 | 03a3 | **03c3（不是词尾）** | 1 |
| `ǅ` 01c5 | -1 / -1 | 01c4 | 01c6 | 3 |
| `ı` 0131 | -1 / -1 | **0049（不是 İ）** | 0131 | 2 |
| `Ａ` ff41 | **-1 / 10** | ff21 | ff41 | 2 |
| `１` ff11 | 1 / 1 | ff11 | ff11 | 9 |
| `١` 0661 | 1 / 1 | 0661 | 0661 | 9 |
| `²` 00b2 | -1 / -1 | 00b2 | 00b2 | 11 |

**几条为什么会写错的理由**：`ß` 的大写 SS 是**两个字符**，单字符映射给不回来；`İ` 的小写按
语言是 `i` 加一个组合点，java 给的是**只有 `i`**；`ς` 与 `σ` 在多数语言里分不出来，但
「大写再小写」**不会**回到词尾那一形；全角 Ａ 在 16 进制下**算数字 10**，在 10 进制下不算。

12 行逐条相同，本库本来就对（它走 ICU 的分类表，这几条恰好与 java 一致 —— 也说明
「走 ICU」不等于「一定不同」，只是**不同的时候不能当缺陷**，见 §6.78）。

### 6.93 非 ASCII 数字搬到第二个宽度：Short（2026-10-27，11 行）

`testShort` 19 → 20 例。§6.83 在 `int` 上做过的同一件事，搬到 `short` 上再问一遍：
全角、阿拉伯-印度、天城文、扩展阿拉伯-印度写的数字，在 10 与 16 两种进制下怎么读。

**11 行逐条相同，本库本来就对**（走 `Character::Digit`，与 java 同一套规矩）。

这一批新添的一条最值钱：**五个全角数字 `12345` 按 16 进制读成 74565，装不进 short** ——
于是「字符是数字」与「这个数装得下」是**两件事，先后各管一段**：先按进制读成宽数，再按宽度
查范围。§6.85 在 `decode` 上见过的同一道分界，这里是它在 `parseShort` 上的影子。

其余与 §6.83 相同：`U+00B2` 不是数字、全角加号不是符号、数字中间夹空格仍拒、ASCII 与全角
混写可以（`12` / `18`）。

**为什么值得为第二个宽度再问一遍**：这三个类的解析走的是同一套 `StringUtils`，但**范围的
判断在各自的 `ParseXxx` 里**（§6.85 记过那三行 `i < MIN || i > MAX`）。同一批文本、同一个
读法、三个不同的边界 —— 各自都该有判据，不能因为「它们长得一样」就只测一个。

### 6.94 三个宽度上的非 ASCII 数字，答案可以并排看（2026-10-27，11 行）

`testByte` 20 → 21 例。同一批文本在第三个（也是最窄的）宽度上再读一遍，10 与 16 两种进制。
**11 行逐条相同，本库本来就对。**

| 文本（全角 `１２３`） | radix 10 | radix 16 |
|---|---|---|
| `int` | 123 | 291 |
| `short` | 123 | 291 |
| `byte` | 123 | **拒**（291 装不下） |

五个全角数字（`１２３４５`）则三个宽度全都拒（10 进制读成 12345 就装不下）。

**这一族到此齐了**：`parseXxx` 的非 ASCII 数字在 int / short / byte 三个宽度上都有表，且彼此
互为判据。它把 §6.85 在 `decode` 上见过、§6.93 在 `short` 上见过的那道分界推到了底：
**先按进制读成宽数、再按宽度查范围** —— 同一条文本 `１２３`，10 进制三个宽度都收，
16 进制只有 int 与 short 收。

### 6.95 Character.getType：每个类别一个样本（2026-10-27，28 行）

`testCharacter` 17 → 18 例。`getType` 是 `Character` 表里唯一还粗的一列（原先只有 28 个字符的
粗分类），这一批按 Unicode 的每个大类各取样本。

**28 行逐条相同，本库本来就对。** 最容易记错的几处：

| 字符 | 类别 | 为什么容易错 |
|---|---|---|
| `0000` | **15 控制** | 不是 0；0 是「未分配」，`0378` 才是 |
| `00a0` | 12 分隔 | 不换行空格算分隔 |
| `00ad` | **16 格式** | 软连字符不是控制 |
| `005e` | **27 修饰符号** | 脱字符不是标点 |
| `d800` | **19 代理** | 半个字符也有类别 |
| `ff21` / `3000` | 1 大写字母 / 12 分隔 | 全角字母是字母，全角空格是分隔 |

其余按 Unicode 的惯例：`0301` 组合重音 6、`0488` 围合标记 7、`01c5` 标题体 3、`02b0` 修饰字母 4、
`4e2d` 其它字母 5、`0660` 十进制数字 9、`2160` 字母数字 10、`00b2` 其它数字 11、`0024` 货币 26、
`002b` 数学 25、`00a9` 其它符号 28、`005f` 连接标点 23、`2014` 破折 20、`2028`/`2029` 13/14、
`e000` 私用 18。

**这一列不再是粗的**：每个类别都有样本，以后谁改动分类表（本库走 ICU），这 28 行会立刻说话。

### 6.96 一次中止的尝试：round 的四个舍入没做成表（2026-10-27，未提交）

试着给 `Math.round` / `rint` / `floor` / `ceil` 在 ±0.5 与极端值上做一张 16 行的表，**中途撤回了**，
理由写在这里，免得下次重复。

- 真值取到 16 行（`0.5`、`-0.5`、`1.5`、`-1.5`、`2.5`、`-2.5`、`0.9999999999999999`、`1e-6`、
  `±0`、`2^52`、`2^63-1`、`MAX_VALUE`、`±inf`、NaN），java 的答案都清楚；
- 但第一次跑就红了两行，且**红的不是同一个地方**：一版说 `-0.5` 答 1（java 答 0），改过之后
  同一个 `-0.5` 又答 0，改成 `0.9999999999999999` 那一行红（期望 0、得到 1）。**两次红指向
  不同的行，说明我的「期望」与「键」在某一处错位了**，而不是实现有两处问题。

按这一轮的做法（§6.91 第六条），**这种时候不该继续改实现**：判据自己还没立稳。所以把
`test/libcore/como/core/math/main.cpp` 撤回到 HEAD，表不进仓库，只留这段记录。

**下次要做这件事，先做一步我这次省掉了的检查**：把真值表的**第一列（键）与第四列（答案）**
对一遍 —— 十六个键按 `B[]` 的顺序生成，而我删掉一行时用的是字符串匹配（`bfe0...` 那一行），
一旦某行被删错或删重，后面所有行的「期望」就整体错位一行。**表里的键必须唯一且与答案同源**，
这是这次教训。

### 6.171 `Arrays` 的文本与深哈希：`ToString` / `DeepToString` / `DeepHashCode`（2026-11-02，同目录 4 例）

§6.170 补了 `Sort`/`CopyOfRange`，这一批补同族的另三样（`testArrays` 51 → **55 例**）：

- **`ToString`**（九种元素类型）：`"[1, 2, 3]"` 的形状（方括号 + 逗号加空格）；`null` 数组写
  `"null"`（java 如此），**空的**（`Array<T>(0)`，非 null）写 `"[]"`——两者在这一侧必须分开，
  用例各钉一条。元素文本走 `StringUtils::ToString`（浮点因此是 java 的写法：`2.0` 不写成 `2`），
  字符元素写自身，`String` 元素写裸文本、`null` 元素写 `null`。
- **`DeepToString`** / **`DeepHashCode`**：形状与既有的 `DeepEquals(Array<Array<String>>)` 一致
  ——这一侧用 `Array<Array<T>>` 表达嵌套数组，所以深问法就收这个类型。空行写 `null`，
  深哈希用 java 的 1 + 31* 引导，空行算 0，`null` 数组答 0。

**四例**：整数/空/非 null 空/字符/浮点/布尔/字符串（含 null 元素）的文本；两行加一个空行的深文本；
深哈希与「行哈希按 java 引导算出来」的期望值逐位相同（含空行与 null 数组）；其余类型（Long/
Byte/Short/Float/单字符）的文本形状。**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut160.py`）：
逗号后不加空格、`null` 数组写成 `[]`、深哈希引导从 1 改 0。还原基线全绿（55/55）。

### 6.206 `ZoneInfoDB` 的索引与时区块：损坏的 tzdata 让 `GetAvailableIDs(offset)` 段错误（B187，2026-11-03）

B185 把「截断的 TZif 被当成时区」修掉之后，**同一台攻击机的下一层**露了出来：现在坏区块会诚实地
构建失败，而 `ZoneInfoDB` 的另一半没打算接这个失败。

装载路径只看头（`LoadData` → `ReadHeader`，与 Android 的 `loadTzData` 一致，`validate()` 不在
装载路径上），所以一个「头合法、时区块损坏」的文件会**正常装载**。此后：

- `MakeTimeZone(id)` → 缓存未命中 → `Create` → `MakeTimeZoneUncached` → `ReadTimeZone` 失败 →
  ECode 经 `BasicLruCache::Get` 原样上抛（响亮，可接受）；
- **`GetRawUtcOffsets()`**：逐个 id 问缓存，`mCache->Get` 的 ECode **被丢掉**，失败时 `value` 为空，
  接着 `ITimeZone::Probe(value)->GetRawOffset(offset)` —— **对空调方法，段错误**。而它就在
  `TimeZone::GetAvailableIDs(rawOffset)` 这条公开路径上。

**最小复现**（`testZoneInfo` 新用例，23 例里的第 23 个）：用 `TzDataBuilder` 造一份合法 tzdata
（一个区，raw offset 3600 秒），把时区块前四个字节的 "TZif" 魔数清零，写入临时文件后
`TzData::LoadTzData(path)` —— 装载成功（头是好的），随后 `GetAvailableIDs(3600000, &ids)`
**rc=139，core dumped**。改后：不崩，坏区既不是区（`MakeTimeZone`/`HasTimeZone`）、也不匹配任何
偏移（`GetAvailableIDs`），好文件那一半是控件（1 个 id、3600000 匹配）。

**修法**（`GetRawUtcOffsets` 改为返回 ECode）：

- `FAIL_RETURN(mCache->Get(...))`；`nullptr == value` 时记日志并答 `E_IO_EXCEPTION`；
- 失败时**不把半成品写进 `mRawUtcOffsetsCache`**（下次重算，不把毒缓存住）；
- `GetAvailableIDs(rawOffset, ids)` 原样上抛；`TimeZone::GetAvailableIDs(rawOffset)` 那个签名带不出
  错误码的静态，失败时答空数组（与「构建不出的区不匹配任何偏移」同一句话）；
- 顺手补上 `MakeTimeZoneUncached` 里丢掉的 `FAIL_RETURN(GetBufferIterator(...))` —— 关闭后的文件
  此前会答「没有这个区」加 NOERROR。

**Android 对照**：`ZoneInfoDB.java` 的 `create` 把 IOException 包成 IllegalStateException 抛出 ——
同一个失败在那边是响亮的异常，在这边成了对空值的解引用。修法选的是「失败 travels」，不是
「失败时答 0」：答 0 会把坏区伪装成格林尼治，污染按偏移查询的结果。

**测试设施**：`libcore/inc/libcore/util/CMakeLists.txt` 此前不部署 `ZoneInfoDB.h`，补了一行 COPY。

**回归**：全套 243 二进制 / 242 passed / 0 failed / 8 skipped / **3845 例零失败**。

**这轮还没扫到的**：`io/IoUtils` 全文件审完（`FileReader` 的 stat 容量/增长/截断与 Android 一致，
只有 `Boolean valid` 一处「理论上」的未初始化，记低危）；`net` 的地址文本解析走 libc `getaddrinfo`
（与 Android/bionic 同源），COMO 没有手写解析面，`CURI` 已在第二十二批与 Android 源码差分过。

### 6.205 十进制解析的台阶：尾数为零时 `0e1025` 答成了无穷（B186，2026-11-03）

顺着「挑读外部字节/手写解析的组件去攻」这条线，第二处是 `StringToReal`（`Double.parseDouble` /
`Float.parseFloat` 的全部实现，800 多行）。攻击方式是**差分**：拿本机 JDK 当参考，喂一批十进制
边角料（非规格化边界、溢出、超长尾数、负零），逐条比 `doubleToRawLongBits`。

**结果：20 条里 19 条相同，1 条不同 —— 而且它带着一个能一眼看出的台阶。**
`0e1024` 答 0，`0e1025` 答 **Infinity**；`0e2147483647`、`0.0e999999`、`0e999999999999999999`
同样答 Infinity，`-0e999999` 答 `-Infinity`。java 全部答 0（负数答 -0.0）——`0 * 10^n` 对任何 n
都是 0。

根因是 `InitialParse` 里**两条只看指数、不看数字的捷径**：

- 指数装不进 int 时（`ParseInteger` 失败）直接 `pair.mInfinity = true`；
- `pair.mE > 1024` 时直接 `mInfinity`（注释写着这是 HARMONY-6641 的实验性常数）。

两条都在尾数被看清楚之前就下了结论。配套还有一处：`SpecialValue()` 先问 `mInfinity` 再问 `mZero`，
所以只把 `mZero` 置上不够，还得把已经置起来的无穷撤掉。

修法：数字串确定之后、两条捷径之前，逐字符看尾数是不是全为 `'0'` —— 是则 `mZero = true`、
`mInfinity = false` 直接返回。**这是「把判据放在信息齐全的地方」，不是加一层防御。**

判据：`testDouble` 21 → 22 例（12 行 java 真值，比位模式，含 `0e1024`/`0e1025` 这对边界与负零的符号）。
改前对照：12 行里 6 行红。真值机 `/home/xilong/hd8t/tmp/jprobe/DEC.java`（20 条十进制边角料，
其中 19 条本来就对，留作下次的基线）与 `ZERO.java`（零尾数那一族）。

**回归**：全套 243 二进制 / 242 passed / 0 failed / 8 skipped / **3844 例零失败**。

### 6.204 攻击二进制解析器：截断的 `TZif` 被当成了时区（B185，2026-11-03）

这一轮换打法：不再挑「用例少」的类，而是挑**读外部字节**的组件，用截断、越界、未初始化去攻。
第一处是 `ZoneInfo::ReadTimeZone` —— tzdata 里每个时区是一段 TZif 二进制，字段一个接一个，
**每个字段都在前一个字段还没确认存在时就被读了**，而六处 `it->Read*` 的返回码全被丢掉。

`NioBufferIterator::CheckReadBounds` 在读越过末尾时直接返回 `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`
**且不写出参**，于是 `tzh_timecnt` / `offset` / `isDst` 都是栈上的旧值。攻击方式很直接：拿一份合法
TZif（50 字节），逐字节截断成 0..49 字节各投一次。

结果：**截断到 45/46/47 字节的块被当成合法时区收下**，`GetRawOffset` 答 `971331584 ms`。同一输入
第二次跑答 `40448000 ms` —— **同一个输入两次不同答案**，这就是「读的是没人写过的内存」的证据。
（44 字节时恰好被 `isDst` 的 0/1 检查挡住，49 字节时只缺 abbr index 那一字节，而它是 `skip` 不是读，
java 也一样收下。）

修法：六处读改 `FAIL_RETURN`，读不到位答 `E_IO_EXCEPTION`，走「这个 tzdata 文件 invalid」那条路
（与 Android 抛 `IndexOutOfBoundsException` 之后 `ZoneInfoDB` 判 invalid 等价）。

**判据**：`testZoneInfo` 19 → 20 例。攻击用例把每一种截断都投一遍，并写明唯一允许通过的边界
（只缺被 skip 的那一字节），这样实现以后若再退回「不看返回码」，红的是 45..48 这几种。

**两条被否掉的猜想（记下来，省下次的时间）**：

- **十六进制浮点的移位**：`DiscardTrailingBits` 里 `(1LL << num) - 1` 与 `FitMantissaInDesiredWidth`
  里 `mMantissa <<= desiredWidth - bitLength`，`num` 由指数推出，看着能到 10 亿级（负数移位是 UB，
  x86 上按 mod 64 生效 → 会掩出一个非零尾数）。**实际代码有守卫**：`ParseMantissa` 里
  `mExponent <= MIN_EXPONENT`（-1022）提前 `SetZero()`、`>= MAX_EXPONENT` 提前 `SetInfinity()`，
  所以进到那两个函数时移位量只可能是几十。用 9 种尾数 × 64 个极端指数扫过，**没有一个错值**。
  留下的判据是 `testDouble` 20 → 21 例（`AHexadecimalLiteralWithAnExponentAtTheEnds`，6 行 java 真值：
  下溢答 0、上溢答 Infinity、`0x1p-1074` 是最小非规格化数）。
- **tzdata 索引的负偏移**：`mByteOffsets[i] = value + dataOffset` 会溢出/为负，但下游
  `CheckReadBounds` 明确拒绝 `position < 0` 与 `position + byteCount < 0`（溢出回绕到负数也被挡），
  所以读不到映射区外面。**不是缺陷**，只把 `ReadIndex` 里 `idBytes[len]` 的先读后判记成低危。

**回归**：全套 243 二进制 / 242 passed / 0 failed / 8 skipped / **3843 例零失败**。

### 6.203 `RandomAccessFile` 整段对照 java：撞出 `WriteUTF` 的 65535（B184，2026-11-03）

这个类有 640 行实现、此前只有 10 个用例，而且没有一条与 java 逐条对照过。这一批把整段跑法与
边界都取真值来比（`/home/xilong/hd8t/tmp/jprobe/RAF.java` 30 行、`RAF2.java` 15 行），
`testRandomAccessFile` 10 → **13 例**。

**整段跑法**（`WhatJavaAnswersOfARunOverAFileAtAPlace`）覆盖：读文件头位置、`length` 在写之后与
收缩/放大之后、读到末尾答 -1、`read(b,0,0)` 答 0、放大之后读到的 0 字节、`readInt` 在放大部分上
读出 `0x41000000`、七种基本类型的写读往返（大端、二进制补码）、`writeBytes`/`writeChars`/`writeUTF`
与它们的读法、`skipBytes` 过了末尾停在末尾、`readFully` 到末尾答 `EOFException` 且位置停在末尾、
关掉之后再问答 `IOException`。**30 行全部与 java 相同。**

**边界跑法**（`WhatJavaAnswersOfTheEdgesOfAFileAtAPlace`）覆盖：`read` 的四个越界窗口、`write` 的
越界窗口、`readFully` 的越界窗口（一律 `IndexOutOfBoundsException`，**且先于 EOF 判**）、
除零以外任何字节都读作 true 的布尔、在末尾之后写字节时前面补 0、`writeUTF` 超长、二次 `close`。
15 行里 **14 行相同，1 行不同 —— 就是下面这个缺陷**。

**B184：`WriteUTF` 不看 65535**。文本的 modified UTF-8 超过 65535 字节时，长度只往两个字节里塞
`(count >> 8) & 0xFF` 与 `count & 0xFF`，高出的位被截掉，却照写、照答 NOERROR —— 文件头说一个
短得多的长度，读回来的不是写进去的东西。java 抛 `UTFDataFormatException`，而**同一棵树里的
`DataOutputStream::EncodeUTF` 早就判了这一句**，`RandomAccessFile::WriteUTF` 是照它抄的一份却没有。
修法：算出 `count` 之后补同一条判据，超了答 `E_UTF_DATA_FORMAT_EXCEPTION` 且一个字节也不写；
cdl 的注释补上「不写半个」。判据里还钉了长度的边界：**65535 字节照写并原样读回**，拒了之后
`Length` 仍是 0、位置没动。改前对照：只有 `writeUTF.too.long` 一行红（答 `!0`）。

**两处已知差异，如实记着、不进表**（单独问、单独断言，注释里写明 java 的答案）：

- **往回跳**：`SkipBytes(-1)` java 答 0（`DataInput.skipBytes`：负数一个字节也不跳），这一边按
  `IRandomAccessFile.cdl` 答 `E_ILLEGAL_ARGUMENT_EXCEPTION` 且不动。
- **负的位置与负的长度**：`Seek(-1)` 与 `SetLength(-1)` java 都答 `IOException`（"Negative seek offset"），
  这一边按契约答 `E_ILLEGAL_ARGUMENT_EXCEPTION`，并断言「被拒之后位置/长度没变」。

**回归**：全套 243 二进制 / 242 passed / 0 failed / 8 skipped / **3841 例零失败**。

### 6.202 `File.delete` 不问「删了没有」也得删（B183，2026-11-03）

B182 修完 `AbstractMap::Remove` 与 `Hashtable` 的两个视图之后，把「可选出参被当成必填」这条规则
在契约里过了一遍：凡是 `[out] ... = nullptr` 的问法，逐个查实现里有没有 `VALIDATE_NOT_NULL`。
剩下两处都在 `Delete` 上，而且是**同一条链上的两层**：`File::Delete` 与它底下的
`UnixFileSystem::Delete`。

`IFile::Delete([out] Boolean* succeeded = nullptr)` 的默认值就是「可以不问」，实现却一进门
`VALIDATE_NOT_NULL(succeeded)` 答 `E_POINTER_NULL_EXCEPTION`（0x80000012）—— **文件也就没删**。
只想要「删掉」、不想要那个布尔的调用方，得到的是「没删」。

比缺陷本身更值得记的是 cdl 里的那段注释：它当时把这件事写成了契约的一部分 ——
「The declaration gives succeeded a null default, but the implementation refuses a null out
parameter, so the answer must always be collected」。**契约与实现不一致，被写成了实现的说明书**，
于是后来读契约的人看到的是一句「必须收答案」，而不是「这里有个洞」。

**修法**：两处都改成先算进局部 `Boolean removed`、再按需写回；cdl 的注释改成「问不问不影响删除发生」。

**判据**：`testFile` 19 → **20 例**（`AFileIsDeletedWithoutAskingWhetherItWas`：建一个 `getpid()`
命名的临时文件，`Delete(nullptr)` 答 NOERROR，之后 `Exists` 假；再删一次同样答 NOERROR —— 不在了
也是「答了」，不是「拒了」）。**改前对照**：三处红（0x80000012、文件仍在、第二次同样被拒）。

**回归**：全套 243 二进制 / 242 passed / 0 failed / 8 skipped / **3838 例零失败**。这一批动了公共
`.cdl`（只动注释），所以是带整树重建跑的 —— 用来确认注释不会改变元数据与 ABI。

### 6.201 可选的出参被当成必填：`AbstractMap::Remove` 与 `Hashtable` 的两个视图（B182，2026-11-03）

顺着 B181（`AbstractCollection` 里丢掉「拿走被拒」的回答）往同一条线上摸，摸到的是另一种形状：
**契约里写着可选的出参，实现里一进门就要它**。

`IMap::Remove` 声明 `[out] IInterface** prevValue = nullptr`、`ICollection::Remove` 声明
`[out] Boolean* changed = nullptr` —— 默认值就是「可以不问」。三处不这么看：

- `AbstractMap::Remove` 一进门 `VALIDATE_NOT_NULL(prevValue)`，答 `E_POINTER_NULL_EXCEPTION`
  （0x80000012，比 NPE 还低一层）。只想要「删掉」、不想要那个值的调用方被整个拒掉，**而且东西也没删**。
  可这个文件里紧接着就有 `if (nullptr != prevValue)` 的分支，本来就是按可选写的（那句检查是死代码）。
- `Hashtable::KeySet::Remove` 同形（`VALIDATE_NOT_NULL(contained)`），并且把
  `mOwner->Remove(obj, &prevValue)` 的 ECode 丢掉、拿 `prevValue != nullptr` 当答案 —— 空键因此答
  false，而 java 的 `Hashtable.keySet().remove(null)` 答 `NullPointerException`。
- `Hashtable::EntrySet::Remove` 也是 `VALIDATE_NOT_NULL(changed)`，三个分支都无条件写 `*changed`。

树里其余实现都是 `if (nullptr != prevValue)` / `if (nullptr != contained)`
（`HashMap::Remove`、`HashMap::KeySet::Remove` 就是）—— 「自己人不一致」又一次是最快的线索。

**真值机**（本机 JDK 17）：`EM.java` —— `Collections.emptyMap().remove("A")` 答 null 不抛、`clear` 通过、
`put` 答 UOE；`HT.java` —— `keySet().remove(k)` 真、缺失的键 false、`null` 答 NPE；
`entrySet().remove(null)` 答 **false 不抛**、`remove(entry)` 答 true、`remove("k")` 答 false。

**判据**：`testCollections` 71 → **72 例**（`TestRemovingFromTheEmptyMapIsAnswered`）、
`testHashtable` 36 → **37 例**（`WhatTakingAPairOutThroughAViewIsAnswered`，把上面六条 java 事实都钉住）。
**改前对照**：Collections 那条红在 `Remove(key, nullptr)`（答 0x80000012、表没动）；Hashtable 那条
**四处红**（旗子为空被拒、size 仍是 1、空键答的不是 NPE、成对删除同样被拒）。恢复后 72/72 与 37/37。

**同批收掉**：`AbstractMap::Remove` 里 `it->Remove()` 的回答也接住了（与 B181 同族：一条不肯拿走的走法
应当让整个 `remove` 失败，而不是答「删了」）。

**回归**：全套 243 二进制 / 242 passed / 0 failed / 8 skipped / **3837 例零失败**。

### 6.200 `AbstractCollection` 的 `removeAll` / `retainAll`：丢掉「拿走」的回答（B181，2026-11-03）

这一批没有再去挑一个窄类，而是从**共享基类**下手：`AbstractCollection` 撑着十几个集合与队列，
一处偏差会一路传下去。同一个文件里三类方法早就是 `FAIL_RETURN(it->Remove())`（单元素的
`Remove`、`Clear`、`ToString`），只有 `RemoveAll` 与 `RetainAll` 还丢着 —— 「自己人不一致」
又一次是最快的线索。

**病灶**：`RemoveAll` / `RetainAll` 走一遍自己的走法，对每个点名的元素调 `it->Remove()` 却把
它的 ECode 丢掉、直接把 `modified` 置真。一个不交出「拿走」这一面的走法（`Arrays::AsList` 的
定长表就是）于是被答成「你点名的都不在了」，而它们全在原地、`changed` 还是 true。java 的
`AbstractCollection.removeAll/retainAll` 让 `it.remove()` 抛出，定长表因此答
`UnsupportedOperationException`。

**真值机**：`/home/xilong/hd8t/tmp/jprobe/RA2.java`（本机 JDK 17），11 条问法 —— 定长表的
`removeAll(有点名的)`、`removeAll(self)`、四种 `retainAll` 一律 `UnsupportedOperationException`
且内容不动；`removeAll(没有点名的)`、`removeAll(空)`、`retainAll(self)` 答 false
（`retainAll(self)` 不抛，因为每个元素都在 `c` 里，`it.remove()` 一次也没走）。

**判据**：`testArrays` 的 java 真值表（`WhatJavaAnswersToEachOfTheseRunsOverAListMadeOfAnArray`）
从 21 行到 **30 行**，新增 `ra:` / `rt:` 两个动作。**改前对照**：九行里 **6 行红**（旧实现答
true、size 仍 3），恢复后 `testArrays` 55/55。

**同族四处一并收掉**（都不是本次能观察到的那一条，但不该留着）：`ContainsAll` 丢掉 `Contains`
的回答；两个 `ToArray` 与两个 `FinishToArray` 丢掉 `HasNext` / `Next` 的回答（其中
`Boolean hasNext;` 从未写过就被读，读到的是栈上残留）；带 iid 的 `FinishToArray` 对空元素直接
`obj->Probe(iid)`，而另一个重载早就有 `(nullptr == obj) ? nullptr : ...`。

**回归**：全套 243 二进制 / 242 passed / 0 failed / 8 skipped / **3835 例零失败**。
`AbstractCollection` 是共享基类，`HashSet` / `ArrayList` / 各队列的 `removeAll` / `retainAll`
都在这一轮里复跑过。

### 6.199 管道流一族：`PipedInputStream` / `PipedOutputStream` / `PipedReader` / `PipedWriter`（2026-11-03，新目录 16 例）

io 里一直没有管道：一个线程写、另一个线程读、经一个环形缓冲交接。这一批照
libcore/ojluni java/io 的四个管道类补齐——两个接口（每端一个，只加 `Connect`）加四个
coclass，字节与字符两对。

判据全部来自本机 JVM 探针（`/home/xilong/hd8t/tmp/jprobe/PP.java`）量出的真值，几处
不对称都是 java.io 自己的形状，逐条钉住：

- **从没绑过线的管**：读答 E_IO_EXCEPTION（"Pipe not connected"）；写字节那对先看绑没绑
  再看窗口，所以 `write(b, 0, 0)` 也被拒，而读那边**先看窗口**，`read(b, 0, 0)` 答 0；
  字符那对正相反（状态检查在前，`read(c, 0, 0)` 也被拒）。
- **available 不看状态**：从没绑过、关了的管都答 0 且 NOERROR，这是 java.io 的写法。
- **写端关闭**：里面的先读出来，然后一次又一次答「到头了」（-1）；之后写答 "Pipe closed"。
  **读端关闭**：之后写、读都被拒；`read(b, 0, 0)` 仍是 0（窗口检查在前）；
  `Flush` 字节对不拒（它只叫醒人，java.io 没查），**字符对拒**（PipedWriter 的 Flush 查
  closed）——两对在这里不同。
- **绑线的拒绝**：两端中任何一个已经绑了，双向的 Connect 都答 E_IO_EXCEPTION
  （"Already connected"）；**字符对**还拒「读端已关」与「写端已关」（"Pipe closed"），
  **字节对**照绑（关是第一次写时才发现的）——java.io 就是这么写的。
- **死端**：写端线程写了一个字节就走、不关——里面的照常读出来，然后答
  "Write end dead"；读端线程读了一个就走、不关——之后写答 "Read end dead"；等待中的读端
  遇到写端死掉，等满两轮（各一秒）答 "Pipe broken"，**不永远等**。端线程是经
  `IThread::IsAlive` 认的，跟 java 的 `Thread.isAlive()` 同一问法。

两处如实记档的偏离：java 的等待可被 `interrupt` 打断（Android 那份答
InterruptedIOException），这一边的等待不被 `IThread::Interrupt` 叫醒，也没有对应 ECode，
所以等待循环里没有中断那一问；java.io 那六种 IOException 文本在这边都是同一个
E_IO_EXCEPTION，文本写在注释里。

实现照 java 的结构：状态（环形缓冲、in/out、四个旗子、两端线程）全在**读端**，写端握着
读端的接口引用（AutoPtr 保活）走它的内部方法（`Receive` / `ReceivedLast` / `KickWaiters`，
不在 CDL 上）；等待用 `std::condition_variable_any` + 一秒一片，notify_all 对应
java 的 notifyAll；锁是 `std::recursive_mutex`（读窗口要先问 `Read()` 一个）。

16 例（新目录 `test/libcore/como/io/piped`，`PipedTest.*`）：从没绑过的管、构造器拒
0/负数、双向绑线与四个拒绝、字节往返与 EOF、读端关闭的善后、窗口越界、字符对的同一批
形状、三个死端（含「等待旁边死掉」那一条，4 秒）。多线程用例用的都是 `como::core::Thread`
子类（**造完先 `Constructor()` 再 `Start()`**，忘了这个 Start 当场挂住，白跑一轮）。

变异 8 组（`/home/xilong/hd8t/tmp/gb200/mut199.py`）全部转红：不拒没绑的读、写端关闭
不生效、读端关闭不生效、环形缓冲不回绕、重复绑线放行、字符对绑已关的读端放行、
"Pipe broken" 检测摘掉（靠最后那个用例转红，摘掉后是「跑到永远」）、available 数反。
有一组第一版是绿的——「等待中的死端」在入口检查就命中了，等待循环里那句没人走到，
补了 `AReaderWaitingBesideAWriterThatDiesIsLetOut` 才转红（第三十四批「一条 spec 就能把
一组变异从绿变红」的又一次印证）。

### 6.198 分配审计收尾：9 → 0（2026-11-02/03）

§6.197 停在 9 处（数值返回）。这一批把最后 9 处处理完，**审计计数归零**——但「归零」的含义不是「都加了
检查」，而是「**每一处要么查了、要么写明为什么不查**」。做法：给「写明」的站点加一段
`// audited: …` 注释，**审计脚本跳过带这个标记的站点**，所以计数现在的意思是「**还没人看过的**」。

**一处把分配彻底消掉（比加检查更好）**：`SimpleDateFormat::ParseWeekday` 里的 `Array<Integer> styles(2)`
装的是**两个常量**。改成栈上数组 `const Integer styles[2] = { LONG, SHORT };` 之后**根本没有分配**，
也就没有「造不出来」这回事。**这是这一批最干净的一处**。

**一处返回的是数据不是错误码**：`JapaneseImperialCalendar::ComputeFields` 的 `Integer` 返回是**已算出的
字段掩码**，没有哪一位表示「什么都没算出来」——所以它不能答 `E_OUT_OF_MEMORY_ERROR`（那会被当成掩码），
就地写明。

**七处没有失败通道**（`SecureRandom::Next`、`AttributedString::EnsureRunBreak` 的三块数组、两个
`GetFixedDate` 的 `rem(1)`、`FDBigInteger::MultDiffMe` 的 `rd`）：它们的返回值**就是答案本身**（随机数、
运行下标、日数、差）。**编一个数出来比崩更糟**——随机数编成 0 是安全漏洞，日数编成 -1 是一个合法日期。
所以每一处都就地写了注释：*「what it returns is the answer itself, so it has no way to say that nothing
could be made; an allocation failure here is fatal to the process, and answering a number of its own would
be answering a wrong answer.」*

**审计口径的这次改动本身值得记**：一个**永远归零**的审计是没用的审计；加一个「已审」标记、让脚本只报
**没看过的**，计数才对得上事实。同理，之前那几处「为了让计数变小而随便答一个值」的做法是**假的收尾**。

**一处抖动的记档**：这一批第一次跑全套时 `bug_hunting/zeromq/testBugHuntZeroMQ` 报了 10 passed / 2 failed；
**单跑两次都是 11/11**，**重跑全套全绿**——是 ZeroMQ 用例的**时序抖动**，与本批改动无关。**记下来免得
下次把抖动当回归**。

### 6.197 分配审计第三批：42 → 9（2026-11-02）

§6.196 停在 42 处，理由是「返回类型不是 `ECode` 的要先定语义」。这一批把**能定的都定了**，做到 **9 处**：

**按返回类型定的规则（写进脚本 `fix_alloc_types.py`，也是这一批的判断口径）**：

| 函数返回 | 造不出来时答什么 | 依据 |
|---|---|---|
| `ECode` | `E_OUT_OF_MEMORY_ERROR` | 这一侧本来就有这个码 |
| `void` | `return;`（就地停手，不往空数组里写） | `void` 没有答案可给，能做的只有「不写」 |
| `String` | `return String("");` | 空文本是这一侧「没有」的表示 |
| `Array<T>` | `return <那个数组>;`（把没造出来的那个交回去） | 调用方问 `IsNull()` 就知道 |
| `AutoPtr<T>` / 指针 | `return nullptr;` | 同上 |
| `bool` | `return false;` | 「没读成」 |
| `Integer` / `Long` | **不动** | 同一个数在不同函数里含义不同（索引？日数？随机数？），**不能一刀切** |

**两处启发式误判，都是编译器抓出来的**（记档）：
1. `CSelector.cpp` 的 `AKeySet::ToArray` 是**类内联定义**，被当成 `void` 而写了 `return;`，编译器报
   「return-statement with no value, in function returning ECode」——改成 `return E_OUT_OF_MEMORY_ERROR;`；
2. `Date.cpp` 的 `static Array<String> CreateWtb()` 被向上找到的**另一个函数**（`AutoPtr<IBaseCalendar>
   Date::GetGcal`）当成 `AutoPtr` 而写了 `return nullptr;`，编译器报「could not convert nullptr to
   Array<String>」——改成 `return strArr;`。
   同一类还出现在 `Channels.cpp` 的两个内联 `Read`/`Write`（写成 `return nullptr;`）。

**剩 9 处**，全是数值返回，**每一处要先定「这个数在它自己的语境里代表什么」**：

| 文件 | 函数 | 变量 |
|---|---|---|
| `security/SecureRandom.cpp:217` | `SecureRandom::Next` | `b` |
| `text/SimpleDateFormat.cpp:1900` | `ParseWeekday` | `styles` |
| `text/AttributedString.cpp:569/571/572` | `EnsureRunBreak` | 三个 `new…` |
| `util/JapaneseImperialCalendar.cpp:1554` | `ComputeFields` | `mZoneOffsets` |
| `util/GregorianCalendar.cpp:2246` / `util/JapaneseImperialCalendar.cpp:1990` | `GetFixedDate` | `rem` |
| `misc/FDBigInteger.cpp:1100` | `MultDiffMe` | `rd` |

例如 `ParseWeekday` 答的是**下标**（`-1` 是「没这个星期几」，正好可用），而 `GetFixedDate` 的 `-1` 本身
就是一个合法日期值——**这两处不能用同一个答案**。留给下一批。

**验证**：全集 253 二进制 / 3886 例全绿（这一批动的文件多，绿说明正常路径没被碰坏）。**同 §6.193**：
没有变异可做，靠读代码 + 编译 + 全集回归。

### 6.196 分配审计第二批：124 → 42（2026-11-02）

§6.194 记下「还剩 115 处」，这一批用**脚本按所在函数的返回类型**批量补，做到 **42 处为止**（全集
253 二进制 / 3886 例仍全绿，说明改动没碰坏正常路径）。

**两个最密的文件已经清零**：
- **`math/Logical.cpp` 19/19**：每一处都在 `ECode` 函数里、形状一致（`Array<Integer> resDigits(len)`
  之后立刻 `resDigits[i] = …`），补的都是 `if (resDigits.IsNull()) return E_OUT_OF_MEMORY_ERROR;`；
- **`util/Formatter.cpp` 10/10**：同样都在 `ECode` 的 `CheckFloat` 等函数里。

**批量补的规则**（`/home/xilong/hd8t/tmp/gb140/fix_alloc_auto.py`）：找到「造完往里写」的点 →
向上找它所在的**函数定义** → 返回类型是 `ECode` 就插三行检查；不是 `ECode` 的**一律跳过并列出来**，
因为「造不出来时这个函数答什么」是语义决定，不能由脚本猜。

**脚本自己踩的两个坑（都记档）**：
1. **把局部变量声明当成了函数签名**：第一版按「最近的 `类型 名字(`」找，结果 `Array<Integer> resDigits(…)`
   这种**缩进的局部声明**被当成函数头，报出「returns Array<Integer>」而跳过 12 处。**函数定义在列 0 且
   名字带 `::`**，加上这两个条件才对。
2. **嵌套命名空间没算到**：`ECode Formatter::FormatSpecifier::CheckFloat(` 有**两段** `::`，第一版的正则
   只认一段，于是 `Formatter.cpp` 的 10 处全被跳过（报 `None`）。改成 `(?:名字::)+名字` 后 10 处一次过。

**剩 42 处的分布**：`core` 4、`io/ch` 5、`math` 5、`text` 8、`util` 10、`libcore/icu`+`util` 6、其它 4。
它们**全都落在返回类型不是 `ECode` 的函数里**：`void`（`BigInteger`、`DecimalFormatSymbols`、
`ConcurrentHashMap`）、`Integer`/`Long`（`JapaneseImperialCalendar`、`SecureRandom`、`FDBigInteger`）、
`String`（`Helpers`、`LocaleUtils`）、`Array<T>`（`ConcurrentLinkedQueue`、`SecureRandom`）、
`AutoPtr<IConcurrentMap>`（`SimpleDateFormat`）。**每一处要先定「造不出来时答什么」**：答 -1？答空串？
答 null 让调用方查？**这是下一批的事**，不是加一行 `if` 就能定的。

**同 §6.193**：这条路**没有变异可做**（要分配器真失败），靠读代码与编译保证；验证的是「正常路径没被
碰坏」——全集 3886 例 + 受影响单测全绿。

### 6.195 `LineNumberInputStream`：字节流上的行计数（2026-11-02，新目录 6 例）

`io` 里 `LineNumberReader` 有、**字节侧的同一件东西没有**——`LineNumberInputStream` 一直未实现。这一批补上
（新目录 `linenumberinputstream`，**6 例**）。

**判据同样来自 JVM 探针，而它和 `LineNumberReader` 的契约不一样**——这正是为什么要量而不是照抄：

| 文本 | `LineNumberInputStream`（本节） | `LineNumberReader`（§6.188） |
|---|---|---|
| `a\nb\nc` | **2** | **3**（EOF 补最后一行） |
| `a\nb\nc\n` | 3 | 3 |
| `a\r\nb` | **1**（两半算一次） | 1 |
| `a\rb`（孤立 `\r`） | **1**（算一次） | 0（这一侧不算） |

所以两条契约各自钉住、各自写明：**流**是「`\n` 算、`\r` 算、`\r\n` 的 `\n` 不再算、末尾不补」；
**reader** 是「`\n` 算、末尾补、孤立 `\r` 不算」。**同名不同物，谁都不是照抄另一边来的。**

- **`setLineNumber` 替换**：设 100 之后读一个非行尾字节仍是 100、读一个行尾变 101（探针一致）。
- **`mark`/`reset` 带回两个状态**：计数**和**「上一个字节是不是 `\r`」（否则 `\r` 之后 reset 再读
  `\n` 会被重复计一次）。
- **`Skip` 读过去再丢**，所以跳过的行尾照样被数；一次读一段时逐字节过 `OnRead`。
- **一处实现上的记档**：`FilterInputStream` 的构造是**C++ 构造**（`FilterInputStream(IInputStream*)`），
  而 cdl 的 `Constructor` 是**后调的方法**——所以这个类给了一个无参 C++ 构造
  （`FilterInputStream(nullptr)`），在 `Constructor` 里把 `mIn` 赋上；它也没有 `mLock`，用的是自己的
  `std::recursive_mutex`（`Skip` 会调 `Read`，必须可重入）。
- **`Constructor(nullptr)` 答 `E_NULL_POINTER_EXCEPTION`**：站在空流上的计数器不是计数器。

**6 例**：逐字节读完答 2、以行尾结束的文本答 3；`\r\n` 算一次、孤立 `\r` 算一次；一次读一段与逐字节
结果相同、末尾不再加；`setLineNumber` 之后接着数、`mark`/`reset` 带回计数；`Skip` 跨过行尾也被数；
`nullptr` 被拒。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut184.py`）：`\r\n` 两半各算一次、末尾补最后一行、
`reset` 不带回计数。还原基线全绿（6/6）。

### 6.194 全库排查：`Array<T>(n)` 造完就写、却不问成没成（2026-11-02）

§6.193 修了 `RandomAccessFile` 的五处之后，按要求**把 libcore 整个查了一遍**。做法：用脚本扫
`libcore/src` 下所有 `.cpp`/`.h`，抓「`Array<T> name(n)`」与「`name = Array<T>(n)`」两种写法，
再排除三类**不是问题**的：① 函数声明（行尾是 `(`）；② 长度是 `0` 的（没有人往里写）；③ 造完**直接
交出去**的（`return x` / `*out = x`，成没成由调用方问）。剩下的就是「**造完往里写、却没问**」。
最后看它后面 8 行里到底有没有 `x[i]` / `x.Set(` / `x.GetPayload()`。

**结果：330 处构造，其中 124 处是这一类**，分布在 41 个文件：

| 目录 | 处数 | 主要文件 |
|---|---|---|
| `como/core` | 14 | `Class.cpp` 9、`CString.cpp`、`Constructor.cpp`、`Method.cpp`、`ThreadGroup.cpp` 2 |
| `como/io` | 13 | `ch/CFileChannel.cpp` 4、`ch/CPipe.cpp` 3、`Channels.cpp` 2、`File.cpp`、`UnixFileSystem.cpp`、`Writer.cpp`、`ch/CDatagramChannel.cpp` |
| `como/math` | 26 | **`Logical.cpp` 19**、`BigDecimal.cpp` 2、`BigInteger.cpp` 3、`Multiplication.cpp` 2 |
| `como/text` | 13 | `SimpleDateFormat.cpp` 3、`AttributedString.cpp` 3、其余各 1 |
| `como/util` | 30 | **`Formatter.cpp` 10**、`Calendar.cpp` 4、`JapaneseImperialCalendar.cpp` 3、`BitSet.cpp` 2、`Objects.cpp` 2，其余各 1 |
| 其它 | 8 | `net/CURI.cpp`、`security/SecureRandom.cpp` 2、`misc/FDBigInteger.cpp` 4、`util/` 已列 |

**这一批修的是 `como/util` 里判据清楚、返回值明确的九处**（改动最小、风险最低）：

- `ArrayList::ToArray` / `LinkedList::ToArray`（**两个重载都要**）→ `E_OUT_OF_MEMORY_ERROR`；
- `Collections::Sort` 的暂存数组 → 同上（失败时**不动 list**，与它原本「要么全改、要么不改」的纪律一致）；
- `BitSet::ToByteArray` / `BitSet::ValueOf` → 同上；
- `Properties::WriteComments` 的 `uu(6)` → 同上；
- `Arrays::ACharAsText`（返回 `String`）→ 造不出来就**答空文本**；
- `Objects::Hash`（返回 `Integer`，两个重载）→ 造不出来**答 0**（哈希是尽力而为，不抛）。

**验证**：`testArraylist`(34)/`testLinkedList`(65)/`testArrays`(55)/`testBitSet`(30)/
`testCollections`(71)/`testObjects`(2)/`testProperties`(45) 共 **302 例全绿**，再加全套。

**如实记下两件**：
1. **这条路没有变异可做**——要分配器真的失败。所以它靠**读代码**保证，不靠变异；能验证的只是
   「正常路径没被碰坏」。
2. **剩下的 115 处尚未修**（`core` 14、`io` 13、`math` 26、`text` 13、`util` 除已修的 21、其它 8）。
   这一批只挑「返回值明确、一行就能处理」的做；`math/Logical.cpp` 的 19 处与 `util/Formatter.cpp`
   的 10 处要逐个看上下文（有的在 `void` 函数里，得先定「造不出来时这个函数答什么」），**下一批**。

### 6.193 数组分配失败要判断（2026-11-02，一处被指出来的真问题，横扫五处）

`RandomAccessFile::ReadWhole` 里有这么一行：

```cpp
Array<Byte> room(count - got);
```

**`Array<T>(n)` 的构造是会失败的**（返回一个空载荷），后面 `Read(room, …)` 与 `room[i]` 都会踩空。
这一处由使用者指出，不是我自己发现的——**记在这里，也记下为什么值得横扫**：

- **`ReadWhole` 顺带改了写法**：一次分配（`Array<Byte> room(count)`）、按 `got` 往同一块里填，
  而不是每轮循环都向分配器要「剩下的那段」。原来的写法在**每一次**都要处理失败，改一次就只在一处。
- **横扫到的其它四处**：`WriteWhole`、`ReadUTF`（`rest` 与 `whole` 两块）、`WriteUTF`（`made`）、
  `IdentityHashMap::MakeRoom`（`bigger`，顺带把 `void MakeRoom()` 改成 `ECode MakeRoom()`，
  由 `Put` 里的 `FAIL_RETURN` 接住）、`IdentityHashMap::ToArray`（`all`）、
  `CharArrayWriter`（两个构造、`EnsureRoom` 改成答 `ECode`、`ToCharArray`）、
  `PushbackReader` 的构造、`LineNumberReader::Skip` 的缓冲。
- **一律答 `E_OUT_OF_MEMORY_ERROR`**（这一侧本来就有的码）。**扩容失败时容器保持原状**：
  `MakeRoom`/`EnsureRoom` 在分配失败时直接返回，不写 `mTable`/`mBuf`，所以map/writer 站在
  调用前的样子，而不是半新半旧。
- **一处如实记下**：这条路**没有变异可做**——它要的是分配器真的失败，跑不出来。所以它靠**读代码**
  与**编译期**保证，不靠变异；`testRandomAccessFile` 等六个二进制（共 105 例）复跑全绿，只说明
  正常路径没被这次改动碰坏。

**教训（写给下一批）**：这一侧 `Array<T>(n)` / `String(...)` 这类都是**可能失败的构造**，
凡是「新造一个数组再往里写」的地方，都要么判断 `IsNull()`，要么用调用方给的缓冲。

### 6.192 `FileWriter` / `FileReader`：文件上的字符流（2026-11-02，新目录 6 例）

`io` 里一直有「字节流」与「字符流」两套，但**没有一个把文件直接当字符流开的入口**——`FileWriter`/
`FileReader` 都没有实现。这一批补上（新目录 `filetextstreams`，两个 suite 共 **6 例**）。

- **它们是什么**：按 java 的构成，`FileWriter` = `FileOutputStream` + 「转字符为字节」的
  `OutputStreamWriter`，`FileReader` = `FileInputStream` + `InputStreamReader`，字符集都是**进程默认**。
  所以实现只有构造：建流、把流交给基类构造，**没有一行自己的读写逻辑**。
- **`FileWriter` 四个构造**：`(path)`（清空）、`(path, append)`、`(IFile*)`、`(IFile*, append)`；
  **`FileReader` 两个**：`(path)`、`(IFile*)`。
- **没有提供的**（写明在类注释里）：收**裸 `FileDescriptor`** 的构造。这一侧描述符站在流后面，
  要那一条路的人直接用两个流的相应构造。
- **`IMap` 之外的一处小坑（编译期）**：`CFile` 在 **`como/io/CFile.h`**，不在 `como.io.IFile.h` 里；
  用例里要 `#include "como.io.CFile.h"` 才能拿 `CFile::New`。
- **不需要新接口**：两者都没有 `IWriter`/`IReader` 之外的方法，所以 cdl 只加两个 coclass 块，
  没有新增 `.cdl` 接口文件（这与 `PushbackReader` 那批要新接口不同）。

**6 例**（写 3 + 读 3）：写进去的按默认字符集落到文件里、`Flush` 之后就已落盘；不 append 时清空、
append 时接在后面；`IFile*` 两种构造的写与接续；读出的内容与文件一致、读到末尾答 -1；`IFile*` 构造
的读；文件不存在答 `E_FILE_NOT_FOUND_EXCEPTION`。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut183.py` 与 `mut183c.py`）：打开写时改成 append
（清空那一条红）、读时换成 `UTF-16`（内容乱码）、`IFile* + append` 忽略 append。还原基线全绿（6/6）。

**一处过程记档**：`return InputStreamReader::Constructor(in.Get());` 在两个构造里**各出现一次**，
按它做变异锚点时计数是 2——把前两行注释一并纳入锚点才唯一。**「计数不为 1 就不改」这条纪律**已经
救过多次，这次救的是变异而不是用例。

### 6.191 `RandomAccessFile` 的基元类型族（2026-11-02，同目录 10 例）

§6.190 说好「下一批」的那 22 问补齐：`ReadBoolean/Byte/UnsignedByte/Short/UnsignedShort/Char/Int/Long/
Float/Double/UTF` 与 `Write` 的那十一个（含 `WriteBytes`/`WriteChars`）。`testRandomAccessFile` 6 → **10 例**。

- **大端序**：多字节的值按**高位在前**写与读（与 java 的 `DataInput`/`DataOutput` 同）；`Float`/`Double`
  是按**字节**回放的（`memcpy` 到同宽的整数再写），不是按数值转换——这样 `NaN`、`-0.0` 这类也原样往返。
- **`WriteChar` 只写两个字节**（与 java 的 `char` 同）；`Char` 是 `char32_t`，**高于两个字节的部分不写**，
  写在注释里。
- **`WriteUTF` 手写、`ReadUTF` 复用**：这一侧的 `IDataOutputStream` **没有 `WriteUTF`**（它只在
  `DataOutputStream` 类上），所以编码按 java 的 modified UTF-8 自己写（一/二/三字节、`\0` 写两个字节、
  码点高于 `0xFFFF` 的按代理对写六个字节）；解码则**把「长度 + 字节」重新拼成一个内存流交给
  `IDataInputStream::ReadUTF`**——已经写好并有测试的那一段不再重写一遍。
- **整值读不齐就答 `E_EOF_EXCEPTION`**，且**已读到的照样算**（位置停在末尾），与 §6.190 的 `ReadFully`
  一致。

**4 例**（与既有的 6 例合起来 10）：七种值写进去再读回来、并核对 `WriteInt` 落在文件里的四个字节是
`01 02 03 04`；`WriteUTF` 的长度前缀是两个字节且解码往返（含空文本）、截断的文本答 EOF；`WriteBytes`/
`WriteChars` 的字节布局（char 占两个字节、高位在前）；三个字节读不出一个 int，答 EOF 且位置停在末尾。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut182.py`）：int 按小端读、int 按小端写、文本长度
前缀按小端写。还原基线全绿（10/10）。

**一处工具链记档**：**给接口加方法后，测试目录里的生成桩不会自动重生成**——我第一次编译直接报
「`IRandomAccessFile` 没有 `WriteInt`」，而**旧的测试二进制**带着旧桩去跑新库又报 `Close` 失败（`-2147417329`，
其实是我的 `E_EOF_EXCEPTION` 恰好撞上了旧桩的调用错位）。删掉测试目录里的生成文件再编即可（`make` 的
`add_custom_command` 会重生成）。

### 6.190 `RandomAccessFile`：按位置读写一个文件（2026-11-02，新目录 6 例）

单独立项的那个。**这一批只做字节层**（`testRandomAccessFile` 6 例）：`IRandomAccessFile` 13 问——
`Read`×2、`ReadFully`、`Write`×3、`GetFilePointer`、`Seek`、`Length`、`SetLength`、`SkipBytes`、`Close`；
coclass `CRandomAccessFile` 只有 `("r" | "rw")` 两种模式。**基元类型那一族**（`ReadInt`/`ReadUTF`/
`WriteDouble` 等 18 问）是 `IDataInput`/`IDataOutput` 的面，**下一批**，写在类注释与本节里。

- **按位置读写**：用 `pread`/`pwrite` 而**不是**移动进程共享的游标——同一个文件被另一个对象同时打开时
  不会互相打扰；位置只在对象自己的 `mPointer` 里。
- **位置可以越过末尾**：`Seek(10)` 之后读答 **-1**（末尾），写到那里才把文件撑长。
- **`ReadFully` 整段读或整段不答**：末尾先到答 `E_EOF_EXCEPTION`；**它已经读到的那部分照样算数、位置
  停在末尾**（java 同）——这一点我第一版用例写错（以为失败不推进），纠正后把语义写进注释。
- **`SetLength`**：长了截断（位置一并收到末尾）、短了补零。
- **只读模式**：写与改长都答 `E_ILLEGAL_STATE_EXCEPTION`；模式不是那两个之一答
  `E_ILLEGAL_ARGUMENT_EXCEPTION`；关闭后再问一律 `E_IO_EXCEPTION`，重复关不报错。

**6 例**：写进去的东西在位置上、`Length`/`GetFilePointer` 对齐；位置随读写移动、原地改写只动一个字节；
越过末尾读到 -1、`ReadFully` 的 EOF 与"读到一半也算"；截断与补零、负长度被拒；只读模式三种改法全拒、
坏模式被拒；`SkipBytes` 截到末尾、负位置与负字节数被拒、关闭后各问被拒。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut181.py`）：读不推进位置、位置永远答 0、
`SetLength` 只问不做。还原基线全绿（6/6）。

**三处真教训（都是这一批踩出来的，写在这里免得再踩）**：
1. **`String` 的 `==` 不是内容比较**。我写 `mode == String("r")` 判断模式，结果**永远不成立**，
   `New` 直接答 `E_ILLEGAL_ARGUMENT_EXCEPTION`（`0x80000002`）——查了半天才定位到这一行。**这一侧比
   字符串内容一律用 `Equals`**，`==` 只当句柄比较用。
2. **`std::mutex` + 嵌套加锁 = 死锁**。`ReadFully` 持锁又调 `Read`（也加锁）、`SkipBytes` 持锁又调
   `Length`（也加锁），用例**挂死**（`timeout` 才暴露）。改成 `std::recursive_mutex`，并在注释里说明
   为什么必须是可重入的。
3. **cdl 的 `[in] Array<Byte>` 生成到 C++ 是 `const Array<Byte>&`**（与 `Array<Char>` 同），头里写
   `Array<Byte>` 会报 override 不匹配。

### 6.189 `PushbackReader`：能吐回去的 reader（2026-11-02，新目录 5 例）

**先说一件查清后没做的事**：清单上原打算「给 `FilterInputStream`/`FilterOutputStream` 补判据」，查下来
两者**没有 coclass**——它们是抽象基类，harmony 自己的用例也是靠**子类**实例化的（`MyFilterInputStream`）。
这一侧对应的子类是 `BufferedInputStream`/`DataInputStream`/`BufferedOutputStream`，**都已有测试目录**，
所以那两个基类已经被间接钉住了；**再单独建一个目录既没有实例化途径、也是重复**。如实记在本节，
临时建的目录已删除。

**新增的是 `PushbackReader`**（确实缺）：`IPushbackReader`（`Unread` 三个形态）+ 基类 + coclass + 五处登记。

- **吐回去的先出**：`Unread` 把字符放进前面的房间，`Read` 先看房间再看后面的 reader；**最后吐回去的
  先读出来**（单个吐 `1`、`2` 则读出 `2`、`1`）。
- **一段吐回去保持原序**：`Unread(数组)` 从**末尾往头**填房间，所以读出来是 `a`、`b`（不是 `b`、`a`）。
- **房间有限**：满了再吐答 `E_IO_EXCEPTION`，且**已吐回去的不受影响**；构造给 `0` 答
  `E_ILLEGAL_ARGUMENT_EXCEPTION`。
- **读与跳都先走房间**：`Read(数组)` 先搬房间里的、再向后面的 reader 要**剩下的**；`Skip` 同样先跨过
  房间里的。
- **不支持 mark**：`IsMarkSupported` 假，`Mark`/`Reset` 答 `E_IO_EXCEPTION`（java 亦然：前面的房间
  不是 reader 的，标不得）。
- **关闭**：关掉后读与吐回都答 `E_IO_EXCEPTION`，重复关不报错。

**5 例**：读一个吐回去再读、后面仍在；一段吐回去按原序出、单个吐回去按倒序出；房间满被拒且已吐的
不受影响、房间为 0 被拒；`Read(数组)` 先房间后 reader、`Skip` 同样；`Mark`/`Reset` 被拒、
`IsReady` 看得到房间里的、关闭后各问被拒。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut180.py`）：房间里的不被读（永远问后面的）、
吐回去不放进去、一段吐回去**正序**填（读出来就倒了）。还原基线全绿（5/5）。

**一处生成签名记档**：cdl 里写 `[in] Array<Char> buffer`，生成到 C++ 是
**`const Array<Char>&`**（入参数组一律 const 引用），头里写 `Array<Char>` 会报 override 不匹配。

### 6.188 `LineNumberReader`：数行（2026-11-02，新目录 `linenumberreader` 6 例）

§6.187 报告里点名的下一个。**新增**：`ILineNumberReader`（`GetLineNumber`/`SetLineNumber`）+ 继承
`BufferedReader` 的实现 + coclass + 五处登记。

**判据来自 JVM 探针，不是猜的**。用 `LineNumberReader` 逐字符打点，量出三件事：

| 文本 | 逐字符读时的计数 | 读完的终值 |
|---|---|---|
| `a\nb\nc` | 0 →(\n) 1 → 1 →(\n) 2 → 2 | **3** |
| `a\nb\nc\n` | 同上一路到 3 | 3 |
| `a\r\nb` | 0 →(\r) 0 →(\n) 1 → 1 | **2** |
| `a\rb` | 0 →(\r) **1** → 1 | 2 |

由此定下这一侧的契约：**行尾是 `\n`**（`\r\n` 与 `\n` 都只算一次）；**最后一行没有行尾时，读到末尾也
计入**（`a\nb\nc` 答 3，不是 2）；**孤立的 `\r` 不算行尾**——这一条**与 java 不同**（java 把它算一次），
理由写在 cdl 与头文件里：这一侧读的文本，行尾就是 `\n` 与 `\r\n`，孤立的 `\r` 是内容。`SetLineNumber`
之后再读从一个数往下数（探针：设 100 再读一行 → 101）；`Mark`/`Reset` **把计数一并带回**（探针确认）。

- **`Read`/`Read(数组)` 都数**：单个字符读到 `\n` 加一；一次读进的一段里数有几个 `\n`。
- **`ReadLine` 每行加一**；`Skip` **读过去**再丢（所以行尾照样被数）。

**6 例**：逐字符读完答 3、以行尾结束的文本答 3；孤立 `\r` 答 1（与 java 的差异钉住）、`\r\n` 与 `\n`
一样；一次读一段时既数段内的行尾、也在末尾补上最后一行；`ReadLine` 三行答 3、再读答空不增；
`SetLineNumber` 接着数、`Mark`/`Reset` 带回计数、`Skip` 只跳一个字符；关闭后读被拒但**计数仍可问**。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut179.py`）：末尾那行不数、行尾不数、`Reset` 不带回
计数。还原基线全绿（6/6）。

**cdl 的一处坑**：coclass 构造的参数名不能叫 **`in`**——它是 cdl 的关键字，解析器报
`Parameter name is expected`；改成 `source` 一次通过。

### 6.187 `CharArrayWriter`：字符攒在会长的数组里（2026-11-02，新目录 `chararraywriter` 5 例）

§6.186 报告里点名的第二个。**新增**：`ICharArrayWriter`（cdl 接口，`ToCharArray`/`Size`/`Reset`/`ToString`
四问）+ `CharArrayWriter`（基类）+ `CCharArrayWriter`（coclass）+ 实现 + 五处登记（接口 cdl、coclass 块、
源文件、生成源、`COMO_OBJECT_IMPL`）。

- **语义**：写入攒在数组里，`Size` 答已写数、`ToString` 与 `ToCharArray` 都**不消费**；`Reset` 回到开头
  **但保留已长出的空间**；`ToCharArray` 交出的是**副本**（之后写的不改它）。
- **会长的写法**：`EnsureRoom` 按需翻倍（初值 32，或构造时给的），一次一个字符地写 100 个也不会每次都长。
- **`Flush`/`Close` 都是空操作**，且**关掉之后还能写**——java 对「字符全在手」的 writer 就是这样。

**5 例**：单个字符 + 一段一起写、`Size`/`ToCharArray`/`ToString` 三者一致；交出的数组是副本（之后再写
不改它）、`Reset` 之后为空且再写只留新内容；越过初始空间的 100 个字符与 50 个一段都完整；四组越界
（数组与字符串各两处）+ `len==0` 不算写 + 构造空间为负被拒；`Flush`/`Close` 之后内容还在、关后仍可写。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut178.py`）：`ToCharArray` 直接交内部缓冲（不是副本）、
`Reset` 什么都不清、`Write(数组, off, len)` 不看边界。还原基线全绿（5/5）。

**这一批踩到四处，都记档**：
1. **cdl 块插错位置**：我把 `coclass CCharArrayWriter` 连同它的 `[version]` 插在了 `CStringWriter` 的
   **属性块与 `coclass` 行之间**，解析器报 `[ is not expected when ParseDeclarationWithAttributes`。
   后来改成追加到文件末尾两个 namespace 收尾之前，一次通过。**教训：往 cdl 里插块，锚点要取「整个块的
   结尾」，不能取 `coclass` 行本身。**
2. **`COMO_INTERFACE_IMPL_2(CharArrayWriter, Writer, IWriter, ICharArrayWriter)` 是重复槽**：基类
   `Writer` 已经实现了 `IWriter`，改成 `IMPL_1(..., ICharArrayWriter)`（与 `StringWriter` 一致）。
3. **真正的段错误是「没调基类构造」**：`Writer` 的锁 `mLock` 由 `Writer::Constructor()` 设成 `this`，
   我两个构造都漏了它，于是 `AutoLock(mLock)` 解引用空指针——**aubsan 一次就给了精确栈**
   （`AutoLock::AutoLock` ← `CharArrayWriter::Write`），release 下只看到 `non-virtual thunk` 的崩。
   **教训：任何 `Writer`/`Reader` 的子类，构造里第一件事是调基类构造。**
4. **`ToCharArray` 的出参是 `Array<Char>**`**（`[out, callee]` 生成到指针的指针），不是 `Array<Char>*`。

### 6.186 `SequenceInputStream`：两条流当成一条读（2026-11-02，新目录 `sequenceinputstream` 5 例）

§6.185 报告里点名的「实现缺失」第一个。**新增实现**（`como/io/SequenceInputStream.h` +
`CSequenceInputStream.h` + `SequenceInputStream.cpp`）+ cdl coclass + 三处登记。

- **语义**：先读到第一条流答「没有了」为止（**答 -1 的那一刻**就转下一条，并把第一条关掉让掉——
  java 也是这么处理它的），之后读第二条；两条都尽答 -1。
- **`Available`**：答**正在读的那条**还有多少，不是两者的和（java 同）。
- **`Read(buf, off, len)` 会跨界**：第一条给多少先答多少，若第一条已尽则**当次就转下一条继续填**，
  不是先答 -1 让调用方再来一次。
- **关闭**：关掉整条之后它自己各问一律 `E_IO_EXCEPTION`；被joined 的两条**只被要求关闭**，
  关不关得住是它们自己的事——`ByteArrayInputStream` 的 `Close` 按 java 是**空操作**，所以关完仍可读。
  **这一条我第一版写错过**：断言「被 joined 的流关后不可读」，用例当场红，纠正后把理由写进注释。
- **只收两条**：java 另有「一个 Enumeration 的流」那种构造，这一侧**没有**——多条的调用方两两相接，
  java 自己的两流形式本来也是这么做的。

**5 例**：逐字节读完两条再答 -1；一次 `Read(buf,...)` 先取第一条的 3 个、下一次取第二条的 2 个、
再一次 -1；`Available` 随「正在读谁」而变（3 → 2 → 1）；关闭后三问全拒、重复关不报错；两处
`nullptr` 都被拒。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut176.py`、`mut177.py`）：第一条读完不转、
`Read(buf,...)` 不跨界、`Available` 去问**最后**那条而不是正在读的。还原基线全绿（5/5）。

**登记这一批踩到的四处（都记档）**：① coclass 要 `COMO_OBJECT_IMPL` 进 `io.cpp`；② cdlc 生成的
`_como_io_CSequenceInputStream.cpp` 要**手工**登记进 `libcore/src/CMakeLists.txt`（那一份是**列举**
不是 glob，新 coclass 不会被自动收进来）；③ 类声明里**不能再写** `, public IInputStream`（基类
`InputStream` 已经实现了它，会报 ambiguous base）；④ `SequenceInputStream` 的源文件要登记进
`libcore/src/como/io/CMakeLists.txt`。

### 6.185 两个「字符全在手」的 reader：补上判据（2026-11-02，新目录 `inhandreaders` 8 例）

`StringReader` 与 `CharArrayReader` **一直有实现、零测试**（各约 180 行，都是标准 Reader 面：
`Read(单字符)`/`Read(缓冲, off, len)`/`Skip`/`IsReady`/`IsMarkSupported`/`Mark`/`Reset`/`Close`）。
新目录 `test/libcore/como/io/inhandreaders`（一个二进制、两个 suite，因为两者是同一契约的两种来源）。

- **读**：逐个读到末尾答 **-1**；`Read(buf, off, len)` 只填**实际有的**，位置按 `off` 起算；`len == 0`
  答 **0**（不是 -1）；越界的 `off/len` 先被拒（`E_INDEX_OUT_OF_BOUNDS_EXCEPTION`）**再谈读**。
- **跳**：`Skip` 答**实际跳过**的数（越界截断）；**负数答 0**（java 同）。
- **标记**：`IsMarkSupported` 为真；`Mark` 记下位置、`Reset` 回到它；**`Mark(负数)` 答
  `E_ILLEGAL_ARGUMENT_EXCEPTION`**（java 的 IllegalArgumentException）。
- **关闭**：关掉之后 `Read`/`IsReady`/`Reset`/`Skip` 一律 `E_IO_EXCEPTION`，**重复关不报错**。
- **`CharArrayReader` 的两处格外记下**：`Constructor(buf, offset, length)` 的 `length` **超出数组末尾
  不拒**——只读到末尾为止（这是**该实现自己的契约**，构造函数里有一大段注释讲为什么，用例按它断）；
  而 `offset` 为负/超界、`length` 为负答 `E_ILLEGAL_ARGUMENT_EXCEPTION`。

**8 例**（String 5 + CharArray 3）：逐个读、缓冲读与越界、跳过与负跳、标记与负标记、关闭后各问；
数组读、三种区间的构造（含超出末尾）、跳过/标记/关闭。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut175.py` 与 `mut175c.py`）：`Skip` 直接答「被问的
数」、`Mark` 收下负数、`Close` 不清空（关掉还能读）。还原基线全绿（8/8）。

**顺带做的一件一直没做的事：开泄漏检测跑新写的组件**（此前 aubsan 一律 `detect_leaks=0`）。
`testCollections`（71 例）在 `detect_leaks=1` 下**没有一条泄漏来自本会话新写的代码**
（`IdentityHashMap`/`Timer`/`Scanner`/`ResourceBundle`/各包装类），报告里的 6 条全是**既有项**：
ZMQ 线程池的 worker 向量、以及生成代码里 5 个静态 `String`（`_GLOBAL__sub_I_libcorePub.cpp`，
进程退出时不解）。**结论：新代码在引用计数上是对的**；那 6 条要动的是运行时与代码生成，不属于
这一批。

### 6.184 `ResourceBundle` 族：搜索目录由调用方给（2026-11-02，同目录 2 例）

§7.19 把这个族标成「需先定加载策略」。这一批把策略**定下来并写成代码**（`testCollections` 69 → **71 例**）：

- **决定**：java 沿 **class path** 找 bundle，这一侧**没有 class loader**，所以 `GetBundle` 收一个
  **目录**参数，在里面按 java 的顺序找 `basename_lang_COUNTRY.properties` → `basename_lang.properties`
  → `basename.properties`；名字里的 `.` 当路径分隔（与 java 的名字表示包同理）。**这是这一层的决定、
  不是格式的事实**——调用方把 bundle 放在别处就传另一个目录。注释与本节都写明。
- **回退链**：命中的那个是 bundle，它前面（更宽 locale）的一个个是它的**父**；`GetString` 先问自己、
  再逐级问父；都没有答 `E_MISSING_RESOURCE_EXCEPTION`（新加的这个码，见下）。`GetString(key, 默认值)`
  在没有时答默认值。
- **`PropertyResourceBundle`**：从 `.properties` 读（`CProperties::Load` → `GetProperty`），没有自己
  的“读失败”语义：读不了就是 `nullptr`。
- **一处工具链记档**：`E_MISSING_RESOURCE_EXCEPTION` 加在 `como/core/Exceptions.cdl` 里，我手写的值
  是 `0x8001010c`，**生成器按自己的号段给了 `0x8001090e`**，并且落在 **`como::util`** 命名空间里
  （不是 `como::core`）——照生成结果 `using com::util::...` 才编得过。**码值以生成为准，手写的只是
  可读性**。

**两例**：目录里放 `msg.properties`/`msg_zh.properties`/`msg_zh_CN.properties`，取 `zh_CN` 时自己
的键答自己的、`greeting` 答 zh 的、只有 base 有的键沿链答 base、`ContainsKey` 真假、缺失答码、带默认
值答默认值、父链两级；取一个没有专门文件的 locale 时落在 base 上且 `GetParent()` 为空；名字不存在
时答空、直接读一个不存在的文件也答空。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut174.py`）：不走父链、Bundle 之间不连父、
名字只试 base（宽的赢）。还原基线全绿（71/71）。

### 6.183 `Scanner`：按空白分词、按需取数（2026-11-02，同目录 3 例）

§7.19 上「地基齐但方法面宽」的第一个（`testCollections` 66 → **69 例**）。普通 C++ 类
（`como/util/Scanner.h` + `Scanner.cpp`，与 `Timer` 同法，不经 CDL），源是 `IReader`。

- **分词**：两个空白之间的就是 token；`HasNext` 只看不取（先把 token 读进**待取位**），`Next` 取走。
  `NextLine` 从当前位置读到行末（`\n`/`\r\n` 都不算进行），**待取的 token 属于这一行**——所以
  `Next` 之后 `NextLine` 答的是该行剩余部分（可能为空），与 java 一致。
- **取数**：`HasNextInt`/`NextInt`、`HasNextLong`/`NextLong`、`HasNextDouble`/`NextDouble`，
  解析走既有的 `StringUtils::ParseInteger/ParseLong/ParseDouble`（所以进制、符号、精度与别处同源）。
  **不是数就答 `E_NUMBER_FORMAT_EXCEPTION`，且 token 不被取走**——java 答 `InputMismatchException`
  且不消费，这一条一致性保住。
- **如实记下的两处差异**：java 的 `Scanner` 由**正则**驱动（默认分隔符、以及 `hasNext(Pattern)`/
  `useDelimiter` 一整套），这一侧只按空白分词，正则那一半**没有**（要它就得把 regex 引擎接进来）；
  以及**只收 `IReader`**，不从 `IInputStream` 自己套编码——编码选择是调用方的事（`Channels` 那
  一组工厂正是干这个的）。
- **实现细节**：字符按需读一个（`mHeld` 存预读的那个）；文本用 `std::string` 以 UTF-8 逐字符累积
  再转 `String`（`Char` 是 `char32_t`，`String` 没有 `+= Char`）。

**三例**：「1 2.5 hello\nsecond line\n」逐个 token、`Next` 之后 `NextLine` 答空、再一个 `NextLine`
答第二行；「abc 12 7.5」里 `HasNextInt` 为假、`NextInt` 答 `E_NUMBER_FORMAT_EXCEPTION` 且 token
还在（随后 `Next` 拿到 "abc"）、再接 `NextInt`/`NextDouble` 都成立；空源上 `HasNext` 假、
`Next`/`NextInt` 答 `E_NO_SUCH_ELEMENT_EXCEPTION`、`NextLine` 答空行、`Close` 之后不再有 token。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut173.py`）：token 取了不消费、拒绝时把 token
也吃掉、行尾不被当成空白。还原基线全绿（69/69）。

### 6.182 `Timer` / `TimerTask`：到点就跑、按率或按延重跑（2026-11-02，同目录 4 例）

§7.19 说 `Timer` 是唯一「地基齐、一轮能做完」的一个，这一批做完（`testCollections` 62 → **66 例**）。
它们是 java 的**类**而不是接口，所以按 `Collections` 的做法写成**普通 C++ 类**
（`como/util/Timer.h`、`como/util/TimerTask.h`、`como/util/Timer.cpp`），不经过 CDL。

- **调度循环**：一个 `std::thread` 的工作线程 + `mutex`/`condition_variable`；每次挑「最先到点且
  没取消没跑完」的那个，`wait_for` 到点后**放开锁**执行，再按种类决定下一次：
  **按率**（`ScheduleAtFixedRate`）从**这次该跑的时刻**加周期，迟到的不会把后面的往后推；
  **按延**（`Schedule(task, delay, period)`）从**这次跑完的时刻**加周期。
- **取消的两层**：`Task::Cancel()` 取消一个任务并答「它原本是否在队里」；`Timer::Cancel()` 停整个
  计时器、把还没跑的任务一并标记为取消，`Purge()` 把取消的和跑完的**移出队并答数目**。
- **拒绝**：`Schedule(nullptr)` NPE；delay < 0 IAE；period <= 0 IAE；**同一任务放进第二个计时器**
  或放进已取消的计时器答 ISE（java 的 `IllegalStateException`）。
- **一处如实记下**：任务由调用方持有，计时器不保活（java 的队列在任务跑完后丢弃引用，这一侧在
  `Purge` 或下一次看队时丢弃）；工作线程是**进程线程**而非运行时的线程——计时器只承诺「到点会
  跑」，不承诺跑在哪，注释里写明了理由。

**四例**：一次性的任务在 60ms 后跑且只跑一次、跑之前确实没跑、`ScheduledExecutionTime` 在放入之后；
重复任务跑 ≥3 次、`Task::Cancel()` 后不再跑、`Purge()` 至少移走一个；先取消后从不跑、`IsCancelled`
为真、**计时器整体取消后队里的任务也被标记取消并能被 Purge 移走**；五组拒绝。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut172.py`）：不等到点就跑、重复任务跑一次就
算完、计时器取消但队里的任务不标记取消（第三组第一轮**绿**——因为循环本身随 `mCancelled` 退出，
逐任务标记只对 `Purge`/`IsCancelled` 有影响；补上「取消后 Purge 能移走、任务 IsCancelled 为真」
两条断言后才红）。还原基线全绿（66/66）。

### 6.181 `IdentityHashMap`：按身份而不是按相等匹配的 map（2026-11-02，同目录 3 例）

整类缺失的第一个。`libcore/inc/como/util/IdentityHashMap.h` + `libcore/src/como/util/IdentityHashMap.cpp`
（`AbstractMap` 之上，`keySet`/`values` 由 `AbstractMap` 按 `entrySet` 派生，所以只写表 + 入口集）。

- **语义**：两个**相等但不是同一对象**的键是两对；用一个「内容相同的新对象」去查，答空。
  值也一样（`ContainsValue` 按身份）。`Equals` 按对判：两半都必须是同一对象。
- **身份在 C++ 里是什么**：指针（这一侧每个对象只有一个句柄）；**哈希用地址**
  （`(uintptr_t)>>3 ^ >>11`），与 java 的 `System.identityHashCode` 取「对象所在处」同理。
- **表是扁平开放寻址**：键在偶数位、值在下一个奇数位，冲突向后探；**删除后要收拢整条探链**
  （`CloseRun`），否则后面的对会被空位挡住。两处与 java 一致：阈值 2/3 扩容、允许 null 键。

**三例**：两个同内容不同对象各占一对、第三次同内容查询答空、同一对象重复放只占一对并答回旧值；
`Remove` 只认同一个对象、`ContainsValue` 按身份、`Clear`；`entrySet` 走一趟看到全部两对、
`keySet`/`values` 大小一致、两幅「同一批对象」的 map 相等而「同内容不同对象」的不相等。

**写完这批时踩到并修掉的三个真问题（记档）**：
1. **`mTable = bigger;` 是双重释放**：`Array<T>` 的**拷贝赋值会共享载荷**，两个 Array 析构各 Release
   一次 → `malloc(): unaligned tcache chunk detected`。改用**右值赋值** `std::move(bigger)`
   （`Array` 有 `operator=(Array&&)`，转移所有权）。
2. **`IInterface**` 出参必须 `REFCOUNT_ADD`**：`Remove`/`SetValue` 把旧值交出去后槽位随即清空，
   交出去的必须是**新引用**——`HashMap::Remove` 里就有这一行，我第一版漏了，aubsan 报
   `heap-use-after-free`（`ICharSequence::Probe` 处）。
3. **`AnEntry` 里的 `KeyAt(0)`/`ValueAt(0)`** 是笔误（写成成员，实际要问 owner 的
   `KeyAt(mPlace)`/`ValueAt(mPlace)`）——编译期就报出来了。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut170.py`）：任何非空键都当成要找的键、
同一个键放两次成两对、`ContainsValue` 在键里找。还原基线全绿（61/61）。

### 6.180 checked 族的其余四个：Set / SortedSet / Map / SortedMap（2026-11-02，同目录 4 例）

§6.178/§6.179 补了 `Collection` 与 `List`，这一批补完（`testCollections` 54 → **58 例**）：
`CreateCheckedSet`、`CreateCheckedSortedSet`、`CreateCheckedMap`（**键与值各一个类型**）、
`CreateCheckedSortedMap`。

- **`CheckedSet` 必须把 `ISet` 的整个槽显式声明一遍**：`ISet` 的方法与 `ICollection` **同名同签名**，
  但在 C++ 的多重继承里是**两个不同的纯虚槽**，靠基类继承**不能满足**（编译报
  「invalid new-expression of abstract class type」）。这是这一族唯一有坑的地方，已记档。
- **`CheckedMap` 两半各查各的**：键对 `mKeyType`、值对 `mValueType`，任一不合答
  `E_CLASS_CAST_EXCEPTION`；`PutAll` **先全查再加**（与 §6.178 的 `AddAll` 同一纪律），
  一批里有一对坏的则整个 map 不变。
- **交出去的视图同样查过**：`keySet` 是 `CheckedSet`、`values` 是 `CheckedCollection`、
  `headSet`/`subSet`/`tailSet`/`headMap`/`subMap`/`tailMap` 都**再包一层**——
  「查过的容器不能交出查不到的视图」这条在四个类里一致。
- **一处如实记下（写在类注释里）**：`CheckedMap::GetEntrySet` **没有**包一层，
  所以**通过 entry set 的 `SetValue` 不受检查**（java 用一个 checked entry 查这一处）。
  这是这一批**明知而未做**的一处，写明而不是留给人踩。

**四例**：set 拒错类型；sorted set 拒错类型、`First`/`Last` 是集合自己的答案、`headSet` 里加错类型
也被拒；map 的两半各查各的、`PutAll` 整批拒、`keySet`/`values` 的 `Add` 也被拒；sorted map 的
`FirstKey`/`LastKey`、`headMap` 里放错值被拒放对则进、四个工厂的 `nullptr` 都不包。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut169.py`）：只查键不查值、`PutAll` 不预查
（坏的也进）、`headSet` 交出**没包**的那一段。还原基线全绿（58/58）。

### 6.179 `Collections.CheckedList`：list 自己的两个入口也要查（2026-11-02，同目录 3 例）

§6.178 的 `CheckedCollection` 只查 `Add`/`AddAll`；list 还有**两个自己的入口**——`Set(index, e)` 与
`Add(index, e)`——这一批补上（`testCollections` 51 → **54 例**）：`CreateCheckedList(IList*, const InterfaceID&)`。

- **继承 `CheckedCollection` 再实现 `IList`**：问法都转给被包住的 list；`Add`（元素形）转给父类的实现
  （父类已经查过），`Add(index)`/`Set(index)` 自己查。
- **窗口也是查过的**：`SubList` 交回的**不是**被包住的 list 的那一段，而是**再包一层**的
  `CreateCheckedList(cut, mType)`——「改不了的集合交出能改的段」那种漏洞的同族：**查过的集合不能
  交出一个不查的段**。用例专门钉住（往窗口里 `Set` 一个错类型要被拒）。
- **`AddAll(index, c)` 同样先全查再加**，与父类的 `AddAll` 一致。

**三例**：`Set(0, 错类型)`/`Add(1, 错类型)` 各被拒、对类型的两处都进得去、`Set` 答回被替换的元素、
窗口里的 `Set` 也被拒；`IndexOf`/`LastIndexOf`/`Remove(index)`/`Remove(元素)`/`IsEmpty` 都是 list 的
自己的答案（`IndexOf` 一个别的类型答 -1 而不是报错）；`nullptr` 不包。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut168.py`）：`Set(index)` 不查、`Add(index)` 不查、
`SubList` 交出**没包**的那一段。还原基线全绿（54/54）。

### 6.178 `Collections.CheckedCollection`：放进去时就查类型（2026-11-02，同目录 3 例）

`CheckedXxx` 族的第一步（`testCollections` 48 → **51 例**）：`CreateCheckedCollection(ICollection*, const InterfaceID&)`。

- **类型检查用什么**：java 的 `Class.isInstance(e)` 在这一侧是 `obj->Probe(iid) != nullptr`
  （`IInterface::Probe(const InterfaceID&)`，与 `ImmutableGregorianDate`、`Locale` 里判类型的写法一致）。
  不是 `CoreUtils` 里任何转换——那些是**取值**，不是**判型**。
- **答什么**：不在类型之上答 `E_CLASS_CAST_EXCEPTION`（java 的 `ClassCastException`；这个码在
  `como::core` 里**本来就有**，上一批按 `comoerror.h` 搜不到是因为只搜了那个文件）。
- **`AddAll` 先全查再加**：跟 java 的 `checkedCopyOf` 一样——先把来源拷成数组逐个查，全通过才放进去，
  所以「一个有错元素的一批」**一个都不进**，而不是进了半批。用例专门钉这一条。
- **`Remove`/`Contains` 不查**：取出一个别的类型只是「这里没有」，java 如此；用例里 `Remove(box(3))`
  答 NOERROR+false 而不是被拒。

**三例**：放对类型进去、放错的当场被拒且集合不变；问法转给被包住的集合（数目/包含/走一趟）、
一批里有错的整批不进、一批全对整批进、取错的元素答「没有」；`nullptr` 不包。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut167.py`）：什么都不查、一批不预查（错了也进）、
`Remove` 也查（取别的类型被拒而不是「没有」）。还原基线全绿（51/51）。

**仍缺的 checked 视图**（下一批）：`CheckedList`（`Set(index)`/`Add(index)` 两处要查）、`CheckedSet`、
`CheckedSortedSet`、`CheckedMap`（键与值各一个类型）、`CheckedSortedMap`。

### 6.177 `Collections.AsLifoQueue`：把双端队列当后进先出的队用（2026-11-02，同目录 3 例）

清单上最后一个「这一侧没有对应 API」的名字（`testCollections` 45 → **48 例**）：
`Collections::CreateAsLifoQueue(IDeque*)` 交回一个 `IQueue`。

- **六问的落点**：`Offer`→`OfferFirst`、`Poll`→`PollFirst`、`Peek`→`PeekFirst`；
  `Add`/`Remove`/`Element` **不用自己写**——`AbstractQueue` 的三个方法本来就转调
  `Offer`/`Poll`/`Peek`（java 的 `AbstractQueue` 亦然），所以继承下来就对了。
- **只实现五问**：上面三问 + `GetSize`（问 deque 的 `ICollection` 面，不去数一趟）
  + `GetIterator`（deque 自己的走法，从前到后——正是取出的次序）。
- **是视图不是拷贝**：清空视图就清空了 deque（用例钉住）。空队上 `Element`/`Remove` 答
  `E_NO_SUCH_ELEMENT_EXCEPTION`，`Peek`/`Poll` 答空——java 的两种问法各答各的。
- **一处调用面的记档**：`IQueue` 只有自己的六问，`GetSize`/`Contains`/`GetIterator`/`Clear`
  都在 `ICollection` 上（`@Involve` 进来的是**另一个接口槽**），所以用例里要用
  `ICollection::Probe(queue)` 去问——第一版照 `queue->GetSize` 写，编译就报「IQueue 没有这个成员」。

**三例**：三个元素进、`Peek`/`Element` 都答最后一个、`Poll`/`Remove` 依次答 c/b/a、空队两种问法
各答各的；`Offer` 进的元素在 deque 里、数目一致、走法从前到后、清空两边一起空；`nullptr` 不包。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut166.py`）：进去的进到**后**头（成了普通队列）、
出来的从**后**头出、看的看**远**端。还原基线全绿（48/48）。

**清单上的「没有对应 API」到此清零**：`NewSetFromMap`（§6.176）、`AsLifoQueue`（本节）、
包装族（§6.173/§6.174）都已落地；`CheckedXxx` 与整类缺失（`IdentityHashMap`/`WeakHashMap`/
`EnumMap`/`EnumSet`/`Scanner`/`Timer`/`ResourceBundle`/18 个异常类）是**功能面**，另算。

### 6.176 `Collections.NewSetFromMap`：由 map 的键充当的 set（2026-11-02，同目录 3 例）

§6.173/§6.174 把包装族补齐之后，清单上还剩两个「这一侧没有对应 API」的名字。这一批补第一个
（`testCollections` 42 → **45 例**）：`Collections::CreateSetFromMap(IMap*)`。

- **`SetFromMap`**（`ISet` 的实现，握着 map）：`Add` 就是 `Put(key, TRUE)`，**答案是「那个位置
  原本空着」**；`Remove` 就是 `Remove(key)`，答案是「原本有」；`Contains` 问 `ContainsKey`；
  `GetSize`/`IsEmpty` 问 map；`Clear` 清 map；`GetIterator`/`ToArray` 走 map 的键集。
  **所以「set 里有什么」和「map 的键是什么」是同一件事**，不是两份数据。
- **一处照 java 的细节**：放进去的值是**进程里那一个** boxed true（函数内 `static AutoPtr`），
  不是每次新造一个——java 放的也是 `Boolean.TRUE` 这一个对象。
- **一处如实记下**：`SetFromMap` 的迭代器**可以移除**（它走的正是 map 键集的迭代器，java 的
  也是这样），与 §6.175 里 `Selector` 的键集不同——那个不能移除。两处不同的理由都写在注释里。

**三例**：写进 set 的键在 map 里、同一个键第二次不算新的、`Remove` 答「原本有/没有」；map 里
放进的键 set 里就有、`ToArray` 与走一趟都对、**走的时候移除把键从 map 里也带走**、`Clear` 两边
一起空；`CreateSetFromMap(nullptr)` 答空。

**变异两组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut165.py`）：原本就在的键答成「新的」、
`Contains` 不问 map。还原基线全绿（45/45）。

### 6.175 `Selector` 的 Set 从副本换成活视图（2026-11-02，同目录 2 例）

§6.169 给的是一份**副本**，契约里写明「取消之后旧副本仍持该键」。这一批把它换成 java 的
**活视图**（`ISelector` cdl 0.4.0）——判据也一起换了：`testSocketChannel` 41 → **42 例**。

- **`AKeySet`**（`ISet` 的实现，握着选择器）：`GetSize`/`IsEmpty`/`Contains` 每次都**现问**
  选择器（所以取消一个键之后，手里那个 Set 立刻少一个）；`GetIterator` 在**走之前**把当下
  站着的键取成一趟（这一点在契约里写明：view 是活的，walk 是开始走那一刻的）；
  增删一律 `E_UNSUPPORTED_OPERATION_EXCEPTION`（java 的 key set 也不能改）。
- **`selectedKeys` 与 `keys` 的不同**：java 里**就绪集可以移除**，移除会把这个键「解除就绪」
  （dereference），而键本身继续站着。这一侧照做：`AKeySet::Remove` 只在就绪集上收下，
  把该键的 readyOps 清成 0，`IsValid` 仍答真、选择器里仍在——用例逐条钉住。
- **一处实现上的次序**：`GetSize` 这类「现问」必须走选择器的 `CountOf(Holds/KeyAt/Deselect)`
  四个内部问法，不能让视图自己存一份计数——存一份就又是副本了。

**两例**：`WhatTheSelectorAnswersAsASet` 换成活视图的断言（取消之后**旧 Set 也空了**、增删被拒）；
新例 `TheFoundSetCanBeTakenFromAndTheKeySetCannot`（走一趟就绪集答出那把键、移除即解除就绪而键
仍站着、键集不能移除、走它的迭代器也不能移除、字节还在没被读走）。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut164.py`）：`GetSize` 忘了自己只答就绪集、
移除不解除就绪、键集也允许移除。还原基线全绿（42/42）。

### 6.174 包装族的另一半：排序的那三个（2026-11-02，同目录 4 例）

§6.173 补了 `SynchronizedMap`，这一批补**排序**那一半（`testCollections` 38 → **42 例**）：

- **`SynchronizedSortedSet`**（继承 `SynchronizedSet`，多实现 `ISortedSet`）：`Comparator`/`First`/
  `Last`/`HeadSet`/`TailSet`/`SubSet` 都 `AutoLock` 后转给被包住的 set；**交出去的每一段也带上
  同一把锁**（`CreateSynchronizedSortedSet(cut, mMutex)`）——java 交出的也是包起来的那一段，
  不是里面那段。
- **`SynchronizedSortedMap`**：`Comparator`/`FirstKey`/`LastKey`/`HeadMap`/`TailMap`/`SubMap`，
  同样把交出去的段包起来并共用互斥量。
- **`UnmodifiableSortedSet`**（继承 `UnmodifiableSet`）：读的那几问照答；`Add` 拒
  （`E_UNSUPPORTED_OPERATION_EXCEPTION`）；**交出去的段也是不可改的**
  （`CreateUnmodifiableSortedSet(cut)`）——java 如此，这一条正是「改不了的集合交出能改的段」这个
  经典漏洞。
- **一处类声明顺序的坑（编译期就报出来了）**：`SynchronizedSortedMap` 必须写在 `SynchronizedMap`
  **之后**（继承要看到完整定义），第一版插在前面，编译器报「`SynchronizedMap` 不是直接基类」；
  `ISortedSet` 也要在 `Collections.h` 里显式 include。**另外 `ISortedSet` 自带 `Add`/`GetIterator`
  两个槽**（它不继承 `ISet`），三个新类都得实现，否则是抽象类——编译报「invalid new-expression
  of abstract class type」就是这么来的。

**四例**：锁住的排序集合（写入后 `First`/`Last` 是两端、`HeadSet`/`TailSet`/`SubSet` 各是它自己的
那段、往段里加东西整集也跟着变、自然序时 `Comparator` 答空）；锁住的排序映射（`FirstKey`/
`LastKey`、三段的份额）；不可改的排序集合（`Add` 拒、`HeadSet` 里的 `Add` 也拒）；三处 `nullptr`
都不包。**一处期望值算错并改正**：往 `HeadSet("b")` 里加了 `"aa"` 之后，`TailSet("b")` 是 **2**
不是 3——`"aa"` 站在 `"b"` 前面，这正是「问排序集合」的意思（写进用例注释）。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut163.py`）：两端答反、`FirstKey` 不答、
不可改的集合交出**可改**的段。还原基线全绿（42/42）。

### 6.173 `Collections` 的包装族：补上 `SynchronizedMap`（2026-11-02，同目录 3 例）

`CollectionsTest` 53 个方法里，这一侧一直缺一整块**包装**：已有 `UnmodifiableList/Set/SortedMap`
与 `SynchronizedCollection/List/Set`，但**没有 `SynchronizedMap`**（`DatagramChannel` 那类调用里
到处是 map，锁住的 map 是最常用的一种）。这一批补上（`testCollections` 35 → **38 例**）：

- **`Collections::SynchronizedMap`**（类 + 两个工厂 `CreateSynchronizedMap(m[, mutex])`）：
  16 个问法（`GetSize`/`IsEmpty`/`ContainsKey`/`ContainsValue`/`Get`/`Put`/`PutAll`/`PutIfAbsent`/
  `Remove`/`Clear`/`GetKeySet`/`GetValues`/`GetEntrySet`/`Equals`/`GetHashCode`）都 `AutoLock`
  之后原样交给被包住的 map —— 与既有的 `SynchronizedCollection` 同一写法（互斥量缺省就是包装
  自己，不留一个「锁不住」的空洞）。
- **一处如实记下**：`IMap` 这一侧**没有 `ToString` 问法**（同族有 `Equals`/`GetHashCode`），
  所以包装类也没有它——不是漏，是照着接口的实有来。第一版照 java 写了 `ToString` 覆写，
  编译立刻报「IMap 没有这个成员」，删掉即可。
- **`Equals` 这一处要多想一步**：包装问「你是不是我」时直接答真，**不能**转给被包住的 map ——
  那会在同一个互斥量上再锁一次（同一线程重复加锁），是把「相等的对象互相兜圈」写成死锁的经典
  写法。

**三例**：通过包装写进的东西在 map 里、map 里写的东西包装答得出来、size/contains 一致、`Remove`
答回旧值；包装与它包的 map 相等、`keySet`/`values`/`entrySet` 都答得出且大小一致、清空后两边
都空、取不存在的键答空；`CreateSynchronizedMap(nullptr)` 答空而不是包住虚无。

**变异两组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut162.py`）：包装的 `Get` 不交给 map、
`nullptr` 也照包。还原基线全绿（38/38）。

**仍缺的包装**（如实记，下一批）：`SynchronizedSortedMap`、`SynchronizedSortedSet`、
`UnmodifiableSortedSet`、`CheckedXxx`、`NewSetFromMap`、`AsLifoQueue`（后两个这一侧没有对应 API）。

### 6.172 `StringBuilder` 的边界：每个「不是地方的地方」同一个码（2026-11-02，同目录 2 例）

先把话说清：`IStringBuilder` 的 **40 个方法现有 29 例已经全部覆盖**（`Reverse`/`SetLength`/
`Replace`/`Substring`/`LastIndexOf`/`Delete`/`EnsureCapacity` 都已在用），所以「29 对 57」
不是漏，是**方法名粒度**的差别。这一批补的是 harmony 那些方法真正在问的东西——**边界上的回答**
（`testStringBuilder` 29 → **31 例**）：

- 一例钉住「每个不是地方的地方同一个码」：`GetCharAt`/`SetCharAt`/`DeleteCharAt`/`Insert` 的
  起止之外、`Delete`/`Replace` 的倒序区间与越界终点、`Substring` 的负起点与倒序、`SetLength`
  的负数——全部 `E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION`，且**一次都没改动文本**。
- 一例钉住「空文本接受不改变任何东西的那些问法」：`Reverse`/`SetLength(0)`/`TrimToSize`/
  `Insert(0, "")` 都不出错。

**一处按真值纠正（这一批最有价值的一条）**：`Delete(0, 9)` 与 `Replace(0, 9, "x")` 在只有四个
字符的文本上，我起初断言要**拒绝**；实现答的是**截断**（`""` 与 `"x"`）。**先跑 JVM 探针**
（`delete(0,9)` → ok、`replace(0,9,"x")` → ok、`delete(3,1)` → SIOOBE、`insert(5)` → SIOOBE、
`substring(2,1)` → SIOOBE）才确定：**实现是对的，我的记忆是错的**——`AbstractStringBuilder`
对 `end > count` 是**截断**而不是抛。改用例后全绿，并把这个界线写进了用例注释。

**关于码点族**（`appendCodePoint`/`codePointAt`/`codePointCount`/`offsetByCodePoints` 等 harmony
方法）：这一侧的 `Char` 是 **`char32_t`（整码点）**，不是 java 的 UTF-16 单元——`GetCharAt`/
`Append(Char)` **本来就是码点操作**。按 java 的名字再造一套 `CodePointAt` 只会是**换个名字的
重复**，所以**不做**，理由写在这里。这是与 java 的一处**模型差异**，不是缺项。

**变异两组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut161.py`）：`GetCharAt` 收下越界位置、
`Delete` 收下倒序区间。还原基线全绿（31/31）。

### 6.170 `Arrays` 的另一半：`Sort` 与 `CopyOfRange`（2026-11-02，同目录 6 例）

`Arrays` 一直只有 `BinarySearch` 而没有 `Sort` —— 搜索的另一半不在，等于工具缺一条腿；
`CopyOfRange`（`ArraysTest` 里十几个方法）也一直没有。这一批补上（`ArraysTest` 45 → **51 例**）：

- **`Sort`**：七种基本类型的整数组与区间两种形态（`std::sort`，值语义，没有可失败之处），
  以及对象数组的四式（自然序 `IComparable`、给定 `IComparator`、各自带区间）。
  对象那一半用**稳定排序**：java 的 `Arrays.sort(Object[])` 承诺「比较相等的元素保持原有次序」，
  用例里用两个相等的 `Integer` 钉住这一点。
- **`CopyOfRange`**：起点必须落在数组里（否则 `E_ARRAY_INDEX_OUT_OF_BOUNDS_EXCEPTION`），
  终点**可以越过末尾**（越过的部分填 0/null，java 如此），起点大于终点答
  `E_ILLEGAL_ARGUMENT_EXCEPTION`。八种元素类型各一份（模板）。
- **一处如实记下**：java 的 `sort(Object[])` 对不可比较的元素抛 `ClassCastException`，
  这一棵树没有这个异常码，答的是 `E_ILLEGAL_ARGUMENT_EXCEPTION`，注释里写明；
  比较本身失败时，排到一半的数组**不再继续**、把那个失败原样交回（排序器的比较器记下第一个
  失败并让之后的比较都答 false，排完之后把失败交出来）——「排不动」不能答成「排好了」。
- **一处形状说明**：java 的这些方法是 `void`（或抛异常）；这一侧统一答 `ECode`，与
  `Arrays::Fill`/`CopyOf` 既有的写法定齐。

**六例**：三种类型的整数组排序 + 空/单元素；区间排序不动两端、空区间与单元素区间无事；
四种非法区间各自的码且数组**没被改动**；对象按自然序与按给定比较器（反序）排序；相等元素保持
原有次序；`CopyOfRange` 的三种取法与三种拒绝。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut159.py`）：基本类型不排、对象序反过来
（`result < 0` 改 `result > 0`）、越过末尾的部分填最后一个元素而不是零。还原基线全绿（51/51）。

### 6.169 `Selector` 的 Set 视图（2026-11-02，同目录 1 例）

§6.166 把「java 答 Set、这一侧按位置答」写成了差异，这一批把 Set 补上（cdl 0.3.0）：
`GetKeys(ISet&&)` 与 `GetSelectedKeys(ISet&&)`，用这一棵树自己的 `CHashSet` 装。

- **2026-11-02 起是活视图**（§6.175 换掉了第一版的副本）：`keys()`/`selectedKeys()` 与 java
  一样，答的是选择器**此刻**的样子——键取消之后，之前取的那个 Set 里也就没有了。
- 这样定不是偷懒：做一个随选择器变化的活 Set，要一个自己会变的自有集合（`ISet` 的实现里挂着
  选择器的回调），那是另一个组件的活；先给一个语义确定、调用方不会被背后改动惊到的副本，
  比给一个「看起来像活视图」的假象更诚实。

**一例**（`testSocketChannel` 40 → **41 例**）：注册后 `GetKeys` 里有一把键、`Contains` 为真；
看之前 `GetSelectedKeys` 为空；对方写三个字节、`Select` 之后 `GetSelectedKeys` 里正是那把键；
取消之后**旧副本仍有一把**、新副本为零。

**变异两组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut158.py`）：每把键都答成「已就绪」、
失效的键仍算被持有。还原基线全绿（41/41）。

### 6.168 键上的挂件、一个通道一个选择器、不等时的连接（2026-11-02，同目录 4 例）

§6.166/§6.167 之后剩下的三处形状差异，这一批补齐：

- **`ISelectionKey` 的 attachment**（cdl 0.2.0）：`GetAttachment`/`SetAttachment`，
  挂什么都行、挂**空**就是取下来；**键失效之后挂件仍在**（java 如此：`cancel` 之后
  `attachment()` 照答），用例钉住这一条。
- **一个通道只能被一个选择器看着**：选择器里有一张进程级的「谁在看着谁」的表
  （`map<ISelectableChannel*, Selector*>`，加锁）。**另一个选择器**来注册同一个通道答
  `E_ILLEGAL_STATE_EXCEPTION`（java 的 `IllegalSelectorException`）；**同一个选择器**再问一次
  不是第二把键，而是**原来那把键**、interest 改成这次要的（java 的注册语义）；
  键被 `Cancel` 或选择器被 `Close` 之后，通道就**重新可被别家注册**。
- **不等时的连接**（`ISocketChannel` cdl 0.5.0）：`Connect(address, connected)` —— 等着的通道
  连上才答，答 **true**；不等时可能只「起头」，答 **false** 并把 `IsConnectionPending` 置真，
  由 `FinishConnect`（问 `SO_ERROR`）收尾；`Connect` 在已连接或正在连时答
  `E_ILLEGAL_STATE_EXCEPTION`（java 的 AlreadyConnected），`FinishConnect` 在没在连时同样拒
  （java 的 NoConnectionPending）。`Select` 也补上了 `OP_CONNECT` 的事件映射：键求「连接完成」
  时按 `POLLOUT` 等，就绪集答 `OP_CONNECT` —— 这正是 java 里 `finishConnect` 前的标准做法。

**四例**（`testSocketChannel` 35 → **40 例**，其中一条是本轮补的分支用例）：挂件来回、失效后仍在；
第二个选择器被拒、同一选择器再注册拿到同一把键且 interest 更新、取消后别人可注册；不等时起头
连线并由选择器等到 `OP_CONNECT` 再 `FinishConnect`，之后真收发；空地址/已连接/没有在连时的拒绝。
**第五例 `AMadeConnectionSaysSo` 是变异逼出来的**：loopback 上非阻塞连接**总是** `EINPROGRESS`，
那条「已连上就答 true」的分支一直没被执行——补一条**阻塞通道**用布尔式连接的用例才把它钉住。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut157.py`）：挂件不保存、一个通道可被多家
注册、连接已做好却答 false（第三组第一轮是**绿**的，原因即上面那条分支没被覆盖）。还原基线全绿（40/40）。

### 6.167 唤醒：`Wakeup()`（2026-11-02，同目录 1 例）

第三层。一个线程在 `Select(-1)` 里等，另一个线程要把这次等待结束 —— 这就是 java 的 `wakeup`。

- **一道自己的门**：选择器在 `Constructor` 里 `pipe(2)` 出一对描述符，两端都设成**不等**
  （`O_NONBLOCK`），读的那一端在每次 `Select` 里作为一个额外的 `pollfd`（`POLLIN`）与各键
  一起被等；`Wakeup()` 往写的那一端写一个字节。`Select` 返回前**把门排空**，于是「这一次被唤醒」
  不会变成「以后每次都被唤醒」。读端用一个 `IFileDescriptor` 包住（系统等待要的是描述符，
  `CStructPollfd::New` 收的也是它）。
- **关闭与析构都放掉这道门**：`Close` 关两个描述符，析构里再兜一次（对象被丢弃而没关闭时
  不能把描述符带进虚无）。
- **一件事如实记下**：`Wakeup()` 之后**下一次** `Select` 会重新等（这是 java 的语义：唤醒只对
  当前这次或紧接的一次生效）；用例用「第二次 `Select(100)` 必须**用满**至少 60 毫秒」来钉住
  这一条，正是它抓到了「门不排空」的变异。

**一例**（`testSocketChannel` 34 → **35 例**）：另一线程 100 毫秒后唤醒、`Select(-1)`（等到底）
在**三秒内**返回且一个键就绪都没找到（时间下限 50 毫秒、上限 3 秒：既证明它等过，也证明它是
被唤醒的而不是超时）；随后 `Select(100)` 又用满 60 毫秒以上，说明门已被排空。

**变异两组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut156.py`）：`Wakeup` 什么都不写
（以**挂死**被抓）、门不排空（第二次 `Select` 立刻返回，被时限断言抓到）。还原基线全绿（35/35）。

### 6.166 多路复用：`Selector` 与 `SelectionKey`（2026-11-02，同目录 4 例）

第二层。§6.165 让三个通道能不等，这一层让它们**被一起等**：

- **`ISelectionKey`**：`GetChannel`/`GetInterestOps`/`SetInterestOps`/`GetReadyOps`/
  `IsValid`/`Cancel`。**改写 interest** 要在键还站着时（否则 `E_ILLEGAL_STATE_EXCEPTION`），
  且只能是该通道 `ValidOps` 里有的（否则 `E_ILLEGAL_ARGUMENT_EXCEPTION`）。
  **`Cancel` 只让键失效，不清 interest** —— 这一点照 java（`cancel` 之后 `interestOps` 仍答原值），
  第一版顺手清零了，导致「取消后仍被监视」的变异**抓不到**，改回 java 语义后才红（记档）。
- **`ISelector`**：`Register`/`Select(timeout)`/`GetKeyCount`+`GetKey(place)`/
  `GetSelectedKeyCount`+`GetSelectedKey(place)`/`Close`/`IsOpen`。**java 答的是 Set，这一侧按
  位置答**（先答数目，再按位置取）—— 契约里写明，因为这一棵树还没有可以交出去的自有集合。
- **`Select` 是 `poll(2)`**：把每个还站着的键按其 interest 填成 `POLLIN`/`POLLOUT`，
  一次系统调用问完；`revents` 译回 `OP_READ`/`OP_WRITE`（键求 `OP_ACCEPT` 时答 `OP_ACCEPT`），
  挂断/出错也算「可读」——与 java 一样，挂断是读的一方要处理的消息。每次看之前把上次的就绪
  **清零**（不然会答上一次的旧消息）。
- **拒绝**：`Register(null)` → NPE；ops 为 0 或该通道没有的位 → IAE；**通道在等** →
  `E_ILLEGAL_STATE_EXCEPTION`（java 的 `IllegalBlockingModeException`，因为「什么时候问」该由
  多路复用器定，不该由通道自己定）；关闭的选择器 → 各问 ISE；没有键时 `Select` 立刻答 0。
- **给多路复用器的一问**：`ISelectableChannel` 加了 `GetFileDescriptor`（cdl 0.2.0），
  三个通道各自交出 `mFd`；java 的 `SelectorImpl` 也是这么问通道的（`SelChImpl.getFD`）。

**四例**（`testSocketChannel` 30 → **34 例**）：watched 的通道被对方一写就被找到、且找到的
就是 `OP_READ`、随后通道真读到那三个字节；等着的通道不能注册、ops 为 0 或与该通道不符被拒、
取消后的键不能再改 interest、关闭的选择器各问被拒；**取消之后进来的字节不再被找到**
（并且取消后 `GetInterestOps` 仍答原值——java 语义那一条）；两个通道只一个就绪时 `Select` 答 1、
`GetSelectedKey(0)` 就是它、越界按位置取答 IAE、改 interest 后看的结果随之变、关闭选择器把键一并作废。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut155.py`）：等着的通道也能注册、
`Watches()` 不看有效性（取消后仍被监视）、就绪集从不填写。**一处如实记下**：第二组第一轮是
**绿**的，因为 `Cancel` 顺手把 interest 清零，于是「不看有效性」的写法仍然不监视它——改成
java 的语义（只失效不清 interest）并把这条行为写进用例断言后，第三轮才红。

### 6.165 可选择面：`ISelectableChannel` 与三个通道的 `ConfigureBlocking`（2026-11-02，同目录 4 例）

`Selector` 的第一层。多路复用的前提是**通道能不等**：一个等着的通道会把 `select` 的调用者
拖住，所以先让三个通道能回答「现在没有」而不是等。

- **新接口 `ISelectableChannel`**：`ConfigureBlocking`/`IsBlocking`/`ValidOps`，加上 java 的四个
  常量（`OP_READ 1`/`OP_WRITE 4`/`OP_CONNECT 8`/`OP_ACCEPT 16`，数值照抄 java，调用方读到的
  就是同一组数）。三个通道（`SocketChannel` 13、`ServerSocketChannel` 16、`DatagramChannel` 5）
  都实现它 —— 于是多路复用器有一个共同的类型可收。
- **`ConfigureBlocking` 真的去改描述符**：`fcntl(F_GETFL)` 后加/去 `O_NONBLOCK`；`IsBlocking` 照
  java 在关闭后也作答；关闭后 `ConfigureBlocking` 答 `E_ILLEGAL_STATE_EXCEPTION`。
- **「不等」的三种答法**（都在通道层把系统的话译成 java 的话）：
  `Read` 由桥把 `EAGAIN` 译成 **0**（桥里本来就有这一条，§6.156 起就在用）；
  `Write` 在不等时**只试一次**，`EAGAIN` 答 **0**（桥的 `Write` 是等到写完为止，那是「等」的语义）；
  `Accept` 与数据报的 `Receive` 把「没有可接/没有数据报」答成 **空**（java 答 null）；
  数据报的 `Send` 在不等时把「没有房间」答成 **0**。**一处如实记下**：桥把数据报的 `EAGAIN`
  译成 `E_SOCKET_TIMEOUT_EXCEPTION`（java 亦然，那条映射是给 `DatagramSocket.receive` 用的），
  通道层把它接住改成 0/空，注释写明「这是通道的话，不是套接字的话」。

**四例**（`testSocketChannel` 26 → **30 例**）：不等时读到 0 且**千毫秒内作答**（时限断言——
这条才是「不等」的判据，答 0 但仍在等就还是等），随后对端发来的字节立刻读到；等着的服务端
不接到连接就答空、有连接照样接；不等时收不到数据报就答空且无发送方；三个通道各自的 `ValidOps`、
关闭后 `ConfigureBlocking` 被拒而 `IsBlocking` 仍作答。

**变异四组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut154.py`）：不真的改描述符（以**挂死**被抓，
这正是「答 0 但仍在等」的写法的后果）、`ValidOps` 只报可读、可接的连接不存在时答失败、
没有数据报时答失败。还原基线全绿（30/30）。

### 6.164 套接字选项：四个设置的两面（2026-11-01，同目录 3 例）

socket 族第七块，`ISocketChannel` 0.4.0：`GetTcpNoDelay`/`SetTcpNoDelay`（`IPPROTO_TCP`/`TCP_NODELAY`）、
`GetKeepAlive`/`SetKeepAlive`（`SO_KEEPALIVE`）、`GetReceiveBufferSize`/`SetReceiveBufferSize`（`SO_RCVBUF`）、
`GetSendBufferSize`/`SetSendBufferSize`（`SO_SNDBUF`），都走 `IOs::GetsockoptInt`/`SetsockoptInt`。

- 尺寸小于等于 0 答 `E_ILLEGAL_ARGUMENT_EXCEPTION`（java 同）；关闭后八问一律
  `E_ILLEGAL_STATE_EXCEPTION`。
- **一处如实记下**：`SetRecei*BufferSize(4096)` 之后 `Get*` 答的往往**大于** 4096 —— 系统把
  簿记也算进去（Linux 答两倍），不是把请求原样还回来；用例因此断的是 `>= 请求值`，
  而不是相等。
- 八问都只查「开着」，不要求已连接：java 的 `setReceiveBufferSize` 在未连接的通道上也收
  （用例里就有一条在未连接时就问的）。

**三例**（`testSocketChannel` 23 → **26 例**）：`TCP_NODELAY` 的默认假与来回设、`SO_KEEPALIVE`
的来回设；两个缓冲尺寸「不小于请求值」；尺寸 0/负被拒、关闭后八问全拒。

**变异两组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut153.py`）：把 `TCP_NODELAY` 写到
`SO_KEEPALIVE` 上、尺寸为 0 也收下。还原基线全绿（26/26）。

### 6.163 散射与聚集：一次问、多个缓冲（2026-11-01，同目录 3 例）

socket 族第六块，`ISocketChannel` 0.3.0：`Read(Array<IByteBuffer*>, offset, length)` 与
`Write(Array<IByteBuffer*>, offset, length)`，对应 java 的 `ScatteringByteChannel` /
`GatheringByteChannel`。

- **一次问、多个缓冲**：收的那一方从第 `offset` 个开始一个个填，**前一个满了才轮到后一个**；
  一个都读不到时答 -1（第一个缓冲就空），中途读到 0 就以已经收下的作答。发的那一方一个个写，
  各缓冲的位置随写出去的量前进。
- **一处实现选择（记下来）**：系统的 `readv`/`writev`（`IOs` 里有）只收**直接缓冲**，而调用方
  交来的缓冲不一定是——所以这一版是**逐缓冲循环**，走已经问过多次的单缓冲 `Read`/`Write`。
  对阻塞通道语义等价，代价是可能多几次系统调用；等有了「直接缓冲」的公共面再换。
- **一处测试侧的坑（我踩了）**：`Array<IByteBuffer*>` 用 `[]=` 赋值**不会** AddRef，而数组析构
  会 Release —— 直接跑出 double free（`RefBase::DecStrong` 里 `_int_free` 崩）。`IOs` 的
  `Poll` 注释早写过这一条，用例改用 `Set(index, value)`。**同一族的坑第二次**（上一次是
  datagram 的收编）。

**三例**（`testSocketChannel` 20 → **23 例**）：两个缓冲一次发出（对端读到 "abcd"，两个缓冲各走 2）；
两个缓冲一次收下（第一个限 4 字节，于是 "abcd"+"efghij"）；五组拒绝（空元素在前、越界的
offset/length、关闭后）——**拒绝用例的第一槽特意放空元素**，否则第一次读会等对端数据。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut152.py`）：散射只填第一个缓冲、
聚集只写第一个缓冲、run 不校验（越界/空槽，以**挂死**被抓）。还原基线全绿（23/23）。

### 6.162 半关闭：`ShutdownInput` / `ShutdownOutput`（2026-11-01，同目录 3 例）

socket 族的第五块，`ISocketChannel` 0.2.0：**关掉一半、另一半照常**。

- `ShutdownOutput()`：`shutdown(fd, SHUT_WR)` —— 对端把已写的读完后读到 **EOF**，写这一侧
  再 `Send`/`Write` 答 `E_ILLEGAL_STATE_EXCEPTION`（java 对已关通道如此），**读仍然可用**。
- `ShutdownInput()`：`shutdown(fd, SHUT_RD)` —— 这一侧再读答 **-1**（没有内容再来），写仍然可用。
- 重复关同一半无副作用；未连接、已关闭都答 `E_ILLEGAL_STATE_EXCEPTION`（java 的
  NotYetConnected / ClosedChannel）。

**三例**（`testSocketChannel` 17 → **20 例**）：关写端后对端读到 EOF、写被拒而读仍通；
关读端后读答 -1、写仍通；未连接与关闭后的拒绝、重复关无副作用。

**变异三组**（`/home/xilong/hd8t/tmp/gb140/mut151.py`）：不真的 `shutdown(SHUT_WR)`（对端永远等，
以**挂死**被抓）、关写后仍允许写（以 **SIGPIPE** 被抓，rc=141），两组红；
**第三组是等价**（如实记）：把「关读后读答 -1」那条早退摘掉仍然绿——`IoBridge::Read` 本来就把
系统答的 0 译成 -1，所以那条早退只是省一次系统调用，行为不变。

### 6.161 `Channels` 助手：六个工厂，四条通道与流之间的路（2026-11-01，新目录 4 例）

§7.18 记着 `ChannelsTest`（19 个方法）缺地基。上一轮补的
`IReadableByteChannel`/`IWritableByteChannel`（§6.159）正是地基，这一轮把工厂补上：
`libcore/inc/como/io/Channels.h` + `libcore/src/como/io/ch/ch/Channels.cpp`，六个静态工厂 ——
`NewInputStream` / `NewOutputStream` / `NewChannel(IInputStream)` / `NewChannel(IOutputStream)` /
`NewReader` / `NewWriter`，外加四个适配类（`ChannelInputStream`、`ChannelOutputStream`、
`StreamReadableChannel`、`StreamWritableChannel`）。

- **是视图不是拷贝**：关掉流就关掉它背后的通道（用例里钉住：关写端后读端答 -1）。
- `NewReader`/`NewWriter` 转调这一侧既有的 `CInputStreamReader`/`COutputStreamWriter`。
  **一处如实记下**：这一侧的 reader/writer 不收容量参数，`minBufferCapacity` 只作提示
  （`< 0` 照 java 答 `E_ILLEGAL_ARGUMENT_EXCEPTION`，`0` 收下而不拒绝）——与 java 的
  「容量是下限」不完全一样，写进了 cdl 注释。
- **两处实现细节（第一版都踩了）**：`ChannelInputStream::Read` 起初用**相对**的 bulk get 取
  已读的字节，而通道的一次读已经把缓冲位置推到末尾，于是取到空（用例当场红）——改成
  从 0 开始逐字节**绝对**取；`NewReader` 的用例起初架在全双工管道上，读端在没数据时会等，
  改成「写进字节数组流 → 再用它做通道与 reader」，不依赖阻塞时机。

**四例**（新目录 `test/libcore/como/io/channels`）：流是通道的视图（写进去、读出来、关写端后 -1）；
通道是流的视图（读字节数组流、写字节数组流并核对 `ToByteArray`）；reader/writer 跨通道搬运文本；
六个工厂的空参一律 `E_NULL_POINTER_EXCEPTION`、负容量 `E_ILLEGAL_ARGUMENT_EXCEPTION`、
容量 0 收下。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut150.py`）：`NewInputStream` 不拒空、
读到的字节不交出去、通道写流时什么都不写。还原基线全绿（4/4）。

### 6.160b `testCircleBuffer` 的偶发红：一对读数被当成一个时刻（2026-11-01）

跑 B177 之后的全套时，`runtime/util/testCircleBuffer` 偶发红（单独跑 5 次全绿、套件里并发压着时红）。
失败的是 `WhatIsAskedOfItWhileItIsBeingWrittenIntoAndEmptiedAtOnce`，断言是「不能同时说空又说满」。

**查清是断言而不是实现**：watcher 线程分别调 `isEmpty()` 与 `isFull()`，**这两个各自取锁**——
两次读数之间写者/读者可以动过环，所以「空」与「满」来自两个时刻；用例的注释自己也说
「是半途拿到的答案」，但它把这件事当成不变量来断言。环本身没坏（`GetLength` 这类单一取锁的
问法在 11 例里都对）。

**修法是加强、不是弱化**：给 `CircleBuffer` 加一个同一次取锁回答两问的 `GetState(empty, full)`，
watcher 改用它——这样「同时为空且满」才真的是缺陷，而用例的断言原样保留。改后连跑 6 次全绿。
**如实记**：这是运行时的代码（comort），不在 libcore 里；之所以动它，是因为它会让整套
持续偶发红，而把它当成「测试问题」悄悄删掉或放宽才是错的。

### 6.160 空路径上的段错误：coclass 模糊测试抓到的那一处（B177，2026-11-01）

这一批本来是 socket 族的 `Pipe`（§6.159），跑全套时发现 `testLlmDevice` 红了——**它崩了**
（`timeout: the monitored command dumped core`）。gdb 栈：

```
#0 strlen_avx2
#1..#3 libcore.so（FileSystem 一侧）
#4 como::io::File::GetCanonicalPath
#5 como::io::File::GetCanonicalFile
#6 como::io::File::Mkdirs
#7 comort.so（反射调用）
```

即：coclass 模糊测试随机摸到 `CFile.Mkdirs`，走到 `Canonicalize0`，把一条**空路径**交给系统的
`canonicalize(3)`，glibc 拿它当文本 `strlen` 走飞。

**修法（B177）**：`UnixFileSystem::Canonicalize0` 在交给系统之前先拒空（`E_IO_EXCEPTION`，java 同）；
`File::Constructor(child, parent)` 对空 child 或空 parent 答 `E_NULL_POINTER_EXCEPTION`。
**没有给 `File::Constructor(pathname, prefix)` 加 null 检查**：这一侧的空文本（`String("")`）与
「无文本」（`String()`）是同一个东西（`IsNull()` 就是 `mString == nullptr`），而空路径在 java 里
是「当前目录」，`FileTest` 的 HARMONY-3207 用例正钉着这一点——加了检查会把那条用例一起打红
（第一版就是这么被打回来的，已记档）。

**判据**：`testLlmDevice` 由 rc=139 转 **16/16**；`testFile` 18 → **19 例**
（`AFileOfNothingIsRefused`）。**两组变异都是致命信号**（这就是它们该有的样子）：
把 `Canonicalize0` 的守卫摘掉 → fuzz 立刻再崩 rc=139（**改前对照**）；
把父对象的 null 检查摘掉 → testFile 崩 rc=139。还原基线两处全绿。

**同一族还有五处门（aubsan 抓到第一处）**：`testFile` 在 aubsan 下报
`UnixFileSystem.cpp:347 runtime error: null pointer passed as argument 1` —— `StatMode` 把空路径
交给 `stat64`。顺着这条线把这一文件里所有直接喂系统的路径都设了防：`GetBooleanAttributes0`
（空路径答「没有任何属性」）、`Access0`/`DirectoryOrFile`（答假）、`List0`（答空列表，与目录
打不开时同一种回答）、`Rename0`（答假），以及 `StatMode` 自身（null 直接答假，三处调用一并
覆盖）。**这是 aubsan 第二次抓住「release 全绿、aubsan 报红」**——今天是第三次。

**一处如实记下**：`Canonicalize` 不在任何 cdl 接口上（是内部 `FileSystem` 的方法），
测试够不到它，所以「空路径不被 canonicalize」这半**由 fuzz 覆盖**，单测只覆盖构造侧。

### 6.159 `Pipe` 与两个通道抽象：一端写、一端读（2026-11-01，同目录 4 例）

socket 族第四块，也是 `Channels` 助手的地基：**`IReadableByteChannel`**、
**`IWritableByteChannel`**、**`IPipe` + coclass `CPipe`**。

- 两个通道抽象照 java 的 `ReadableByteChannel` / `WritableByteChannel`：读进缓冲剩余的空间、
  缓冲位置随之前进、没有内容而通道又等待时就等、**对端放手答 -1**、没房间答 0；写出来自
  缓冲剩余的部分、位置同样前进、没有剩余写 0。`IsBlocking` 在这一侧恒为真（没有多路复用器，
  与 java 的 `Pipe.open()` 一致），如实写进 cdl 注释。
- `Pipe` 的两端**各答各的面**：`GetSource` 交回的对象只实现 `IReadableByteChannel`、
  `GetSink` 只实现 `IWritableByteChannel`（用例里用 `IWritableByteChannel::Probe(source)` 断言
  为 nullptr 钉住）；关闭写端就是告诉读端「不会再有内容」（读到 -1），关闭读端不影响写端。
- **一处绕开的实现**：`IOs::Pipe2` 交回的是一串描述符数组，元素持有与数组析构的引用关系
  没法在调用方安全接手（第一版照用，测试直接段错误）。改为在本文件里直接 `pipe(2)`，再用
  `CFileDescriptor::New(fd, ...)` 包成两个描述符——一件事只需要对一次，而不是两处。

**四例**（`testSocketChannel` 13 → **17 例**）：两端都在、互相不是同一个对象、各只答自己的面、
`IsBlocking` 为真、关闭幂等；写进去的从另一端读出来（含「没有剩余写 0」「没房间读 0」两个边界）；
关掉写端后读端先读到已有的、再读到 -1；空缓冲/空缓冲/关闭后的拒绝。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut148.py`）：对端放手答 0、`IsBlocking`
答假、**关写端不真的关描述符**（读端于是永远等下去，以挂死的形式被抓到）。还原基线全绿（17/17）。

### 6.158 `DatagramChannel`：一次一个数据报，各带彼此的地址（2026-11-01，同目录 5 例）

socket 族第三块：**`IDatagramChannel` + coclass `CDatagramChannel`**（`Bind`/`Connect`/
`IsConnected`/`Send`/`Receive`/`GetLocalSocketAddress`/`Close`/`IsOpen`）。真值仍是 ojluni
的 `DatagramChannelImpl`：一次一个数据报，收的那一方要拿到**是谁发的**，发的那一方要能指定
发给谁。

**一处必须绕开的实现细节（记下来）**：桥里 `Recvfrom`/`Sendto` 的**缓冲版**只收
**直接缓冲**（`Linux::Sendto` 走 `GetDirectBufferPointer`，堆缓冲给的指针是坏的，syscall 于是
`EFAULT`），而这一侧的通道拿到的缓冲不一定是直接缓冲。java 的通道对堆缓冲是**拷贝一份**再发；
这一批照做——收发都**先经过一段字节数组**，再和缓冲互相搬运（收完 `Put` 进缓冲，它的位置随之
前进；发完 `Get` 出来，它的位置同样前进，与 java 一致）。第一版直接走缓冲版，`Send` 返回
`E_SOCKET_EXCEPTION`，用例当场红。

**五例**（`testSocketChannel` 8 → **13 例**）：环回上先发后收，且**收到的发送方地址**是一个
真端口（不等于接收方端口）；没房间的缓冲答 0 与「没有发送方」，且**数据报还在**（下一次问
仍拿得到）；超过房间的数据报被**截断**（10 字节进 4 字节缓冲，答 4 字节 "0123"）；五种拒绝
（空缓冲/空地址 NPE、端口 0 的地址 IAE、已绑再绑 ISE、关闭后各问 ISE）；未绑定答「哪儿也不在」、
绑定后答真端口、`Connect` 后 `IsConnected` 为真、关闭后为假。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut147.py`）：没房间也照收（**挂死**——
这正是不加那条早退的后果）、发送不推进源缓冲的位置（改成逐字节绝对读）、已绑再绑不拒。
还原基线全绿（13/13）。

**顺带**：`IDatagramPacket` 在这一侧没有 coclass，本文件里给了一个只给桥用的内部实现
（地址/端口/收到的长度），对调用方不可见——java 的 `receive` 答的是地址，不是包。

### 6.157 `ServerSocketChannel`：等待连接的那一端（2026-11-01，同目录两处，共 3 例）

socket 族的第二块：**`IServerSocketChannel` + coclass `CServerSocketChannel`**。

- `Bind(address)`：`IoBridge::Bind` 之后**紧接 `Listen(fd, 50)`** —— java 的
  `ServerSocketChannel.bind` 正是「绑上并开始等」，不是只绑不等（第一版漏了 `Listen`，
  两个用例当场红）；`Accept()` 走 `Os::Accept`，把接到的那条连接**交给 `SocketChannel`
  收编**（新增内部入口 `SocketChannel::Adopt(fd, connected)`），所以接回来的就是一条
  **已连接**的流式通道、能直接读写；`GetLocalSocketAddress` 在未绑定时答**空**
  （java 对一个未绑定的通道也是 null，这里不编造 0.0.0.0:0）。
- 拒绝：`Bind(nullptr)` → NPE；已绑再绑 → ISE（java 的 AlreadyBoundException）；
  未绑就 `Accept` → ISE（NotYetBoundException）；关闭后各问 → ISE。

**三例**（`testSocketChannel` 5 → **8 例**）：服务端绑在环回任意端口、客户端连上、
`Accept` 拿到的通道两端真收发；未绑与关闭后的拒绝；接回来的通道「站在服务端那一侧」
（它的地端端口等于服务端端口，客户端的是另一个）。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut146.py`）：绑了不等、接回来的标成
未连接、未绑也接。还原基线全绿（8/8）。

**工具坑第二次（同一处）**：给测试目录加新接口后，生成头不自动重生成，手工跑
`cdlc -gen -mode-client -split` 后还要**把新的 `como.io.channels.IServerSocketChannel.h`
显式 include 进测试**（coclass 头不会代为包含接口头）。这一条与 §6.155 记的是同一族。

### 6.156 阻塞式 `SocketChannel`：socket 族的第一块（2026-11-01，新目录 5 例）

§7.18 把整个 socket/selector 族记成「这一侧没有任何通道实现」。复核发现**地基比记的厚**：
`libcore::io::IoBridge` 已有 `Socket`/`Bind`/`Connect`/`Read`/`Write`/`Recvfrom`/`Sendto`/
`Poll`/`GetLocalInetSocketAddress`/`GetSocketOption`/`SetSocketOption`，`CSocketOptions` 是注册过的
coclass —— 缺的是**通道这一层**。这一批补第一块：**阻塞式 `SocketChannel`**。

- 新接口 `ISocketChannel` + coclass `CSocketChannel`：`Connect`/`IsConnected`/`GetLocalSocketAddress`/
  `Read`/`Write`/`Close`/`IsOpen`。`Constructor()` 收一个流式 AF_INET 套接字（java 的
  `SocketChannel.open()`），`Connect` 走 `IoBridge::Connect`（阻塞直到连上或失败），读写走
  `IoBridge::Read`/`Write`（**桥里已经带好了 java 的那两条约定**：读到对端放手答 `-1`、非阻塞空读
  答 0），`GetLocalSocketAddress` 走 `IoBridge::GetLocalInetSocketAddress`。
- **一处顺序按真值纠正**：ojluni 的 `SocketChannelImpl.read/write` 是**先判缓冲为 null**（NPE）
  再判关闭/未连接；第一版把状态判在前面，用例当场红（`Read(nullptr)` 得到 ISE 而不是 NPE），
  改成 null 先判后全绿。这一条也写进了 cdl 注释的顺序里。
- 拒绝：`Connect(nullptr)` → NPE；已连接再 `Connect` → ISE（java 的 AlreadyConnectedException）；
  未连接读写 → ISE（NotYetConnectedException）；关闭后各问 → ISE；连接无人监听的地方 →
  `E_CONNECT_EXCEPTION`（java 的 ConnectException，码在 `como::net`）。

**五例**（新目录 `test/libcore/como/io/socketchannel`）：环回上真收发两个方向（测试侧用 POSIX
监听套接字做对端）；已连接与通道自身的地端；对端放手答 -1；五种拒绝；连接无人监听。
**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut145.py`）：状态判在缓冲之前、
「已连接」恒真、对端放手答 0。还原基线全绿（5/5）。

**如实记下还缺的**：非阻塞（要一个多路复用器）、散射聚集、套接字选项与半关闭、
`ServerSocketChannel`/`DatagramChannel`/`Selector`/`Pipe`/`Channels` 助手——这一批只落在
`SocketChannelTest` 的阻塞面上，其余仍是功能缺口，不是测试缺口。

### 6.155 通道间传递：`TransferTo` / `TransferFrom`（23 个 harmony 方法的核，2026-11-01）

§7.18 把 `test_transfer*`（23 个）记成「无对应接口」。这一批按这一侧的形状补两问
（cdl 0.6.0）：`TransferTo(position, count, target)` 与 `TransferFrom(source, position, count)`。

**一处如实的适配**：java 的两问收的是 `WritableByteChannel`/`ReadableByteChannel`——可以是
socket、管道或另一个文件通道；**这一棵树只有一种通道**（文件通道），所以参数就收
`IFileChannel`，契约里写明这一点。除此之外语义照 java 的「文件对文件」那一支：

- `TransferTo(position, count, target)`：从这里的位置 `position` 读，写进 **target 自己的位置**
  （写多少它走多少），**这里的位置不动**；读到文件尾只走有的那些，一点没有答 0。
- `TransferFrom(source, position, count)`：从 **source 自己的位置**读（读多少它走多少），写进
  这里的位置 `position`，**这里的位置不动**。
- 拒绝：target/source 不存在 → NPE；任一侧关闭 → ISE；位置或个数为负 → IAE；这里不能读或
  target 不能写（反向同理）→ UOE；系统拒绝 → IO。
- 实现走 `pread`/`pwrite` 的 64 KiB 分块循环（不依赖 `copy_file_range`，那一个不是所有平台都有）。

**四例**（`testFileChannel` 19 → **23 例**）：文件对文件的整段搬运与两侧位置（源不动、目标走）；
目标位置非 0 时落在那里（`hhelo` 那一处——第一版没有这条断言，**「目标是 0 位置」的变异抓不到**，
补上才红）；从源的位置读（源走、目标不走）；尾部的部分搬运与 0；空个数搬 0；五种拒绝。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut144.py`）：目标位置当成 0、文件尾答 1、
读出后不推进源的位置。还原基线全绿（23/23）。

**一处工具坑记档**：改公共 `.cdl` 之后，**测试目录的生成头不会自动重生成**（`libcore.cpp` 的
自定义命令按 `${BIN_DIR}/libcore.so` 的时戳判，删掉产物也不重跑），编译会在测试里报
「IFileChannel 没有 TransferTo」。手工在该目录跑一次 `cdlc -gen -mode-client -split …` 即好；
跑全套时因为先全量重编 `libcore` 再 `make`，不受影响。

### 6.154 文件锁：`IFileLock` 与通道的四个锁问（29 个 harmony 方法的核，2026-11-01）

§7.18 把 `FileChannelTest` 的 `test_lock*`（15 个）与 `FileLockTest`（8）/`FileChannelLockingTest`（6）
记成「这一侧没有 `IFileLock`」。这一批把它补上：

- **`IFileLock`**（新接口，`libcore/cdl/como/io/channels/IFileLock.cdl`）：`IsValid`/`IsShared`/
  `Overlaps`/`GetPosition`/`GetSize`/**`Unlock`** —— 最后这个在 java 里叫 `release()`，
  这一侧不能叫 `Release`（每个接口上已有一个 `Release(HANDLE)` 的引用计数之问，生成头会撞），
  注释里写明这一点。
- **`IFileChannel` 四个锁问**（cdl 0.5.0）：`Lock()`（整个文件、独占、等）/
  `Lock(position, size, shared)`/`TryLock()`/`TryLock(position, size, shared)`。实现走 `fcntl`
  （`F_SETLK`/`F_SETLKW`，读用 `F_RDLCK`、写用 `F_WRLCK`，跑到文件尾用长度 0）。
- **进程内一张锁表**（键 `(st_dev, st_ino)`，加锁保护，容器不还），这是 java
  `OverlappingFileLockException` 的替身：同一进程对同一文件的重叠锁与「独占 vs 独占/共享」的
  冲突都在这张表里判，答 `E_ILLEGAL_STATE_EXCEPTION`（与关闭态的拒绝同一个码，注释里写明）；
  两把**共享**锁可以并存（java 如此）。`TryLock` 撞到别的进程持有（`EACCES`/`EAGAIN`）时
  答**空**而不是等（java 的 tryLock 返回 null）。
- **关闭通道放掉它的锁**（java 同样）：`Close` 清掉该描述符在表里的条目并 `F_UNLCK` 整个文件；
  `IsValid` 也因此改成「表里还在才算」——第一版只看自己的标志，`Close` 之后仍答真，一例红，
  改好后才绿（这一条写进用例注释）。

**五例**（`testFileChannel` 14 → **19 例**）：整文件锁的位置与大小（0 到 Long 最大值）、`Unlock`
幂等、`Overlaps` 的五种界线（相邻不算重叠——`[2,5)` 与 `[5,6)`）；同一 run 与跨过它的 run 都
拿不到第二把、放掉之后又能拿到；两把共享锁并存而独占锁被拒；负位置/负大小被拒、关闭后
`IsValid` 答假且不再接受新锁。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut143.py`）：不查重叠、共享锁也互斥、
关闭时不清表。还原基线全绿（19/19）。

### 6.153 通道侧的 `Map`：文件的读写映进内存（10 个 harmony 方法的核，2026-11-01）

§7.18 把 `FileChannelTest` 的 `test_map_*`（10 个方法）记成「映射走 `CDirectByteBuffer`，§6.143」
——但 §6.143 问的是**缓冲自己**的三问（force/isLoaded/load），**从通道映射**这一步从来没实现过
（`IFileChannel` 没有 `Map`）。这一批把它补上：

- **`IFileChannel.Map(mode, position, size)`**（cdl 版本 0.4.0），`mode` 是 java `MapMode` 的
  三个常量按它的次序：`0` 只读、`1` 读写（写进文件）、`2` 私有（写只被这一份映射看见）。
  实现走 `mmap`：按页对齐（`alignment = position - position % pageSize`，`offset` 是位置在页内的
  偏移），把映射基址加上 offset 交给 `CDirectByteBuffer` —— 它的三个自有方法本来就从地址本身
  算页内偏移（`mAddress % ps`），所以非零位置与 `Force` 都对得上。
- **拒绝**照 java 与这一侧的既有约定：模式不是三个之一 / 位置或大小为负 / 位置加大小溢出 /
  大小超过一个缓冲能装 → `E_ILLEGAL_ARGUMENT_EXCEPTION`；要写而通道不可写、要读而不可读 →
  `E_UNSUPPORTED_OPERATION_EXCEPTION`；关闭 → `E_ILLEGAL_STATE_EXCEPTION`；`mmap` 失败 → `E_IO_EXCEPTION`。
  `size == 0` 照 java 答一个空缓冲、不向系统要内存。
- **五例**（`testFileChannel` 9 → **14 例**）：映射读到的就是文件、写回的也进文件（`Force` 后从
  盘上读回）；非零位置的第一字节就是文件那一位；只读映射写被拒（`E_READ_ONLY_BUFFER_EXCEPTION`）
  且模式要写要读各按通道的一种能力拒；私有映射写后文件不变；非法模式/负位置/负大小/超大尺寸/
  关闭后各拒。
- **两处如实记下**：读写的字节面在 `IByteBuffer`（`IMappedByteBuffer` 只有三问），用例里明写了
  这一层；**这一侧释放缓冲时不 `munmap`**（`MemoryRef::Free` 只清引用），映射活到进程结束——
  java 靠 cleaner 解映射，这一棵树没有那套机制，注释里写明，只有构造失败那一条路径回退 `munmap`。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut142.py`）：私有映射改成共享、读写的映射
不查通道能不能写、位置不参与对齐（永远从 0 映射）。还原基线全绿（14/14）。

### 6.152 `SecureRandom` 按名取的三式：provider 层落地之后才问得出来（2026-11-01）

§6.145 把 supplier 层补上之后，`SecureRandom` 的 `GetInstance` 三式才第一次有东西可问 ——
它们此前不是「答错」，而是**根本答不出来**（provider 表为空）。这一批照 harmony
`SecureRandomTest` 的 `testGetInstance*` 补三例（`testSecureRandom` 9 → **12 例**）：

- `WhatIsAskedForByNameIsMadeByName`：`GetInstance("SHA1PRNG")` 答出算法与 supplier（`COMO`），
  且**每一次问都是一个新的工作**、各自重新取熵，两串不同（java 探针 SR141 的 `independent=different`）；
- `WhatIsAskedForByItsSupplierIsMadeByIt`：按 supplier 名（`"COMO"`）与按 supplier 对象两式都答，
  按对象那一式**答回来的 provider 就是给进去的那一个**（java 的 `sameProvider=true`）；
- `WhatNobodyOffersIsRefusedTheWayThisTreeDocuments`：没人提供、空名字、不存在的 supplier 名、
  空的 supplier 名、空 supplier 对象 —— 一律 `E_NULL_POINTER_EXCEPTION`。**这不是随手挑的码**：
  `SecureRandomClass.cdl` 的注释早写明「Returns E_NULL_POINTER_EXCEPTION when no supplier offers
  the algorithm / when the name is nothing, when no supplier of that name is on the roll, or when
  that supplier does not offer the algorithm」，并注明 java 那边是 `NoSuchAlgorithmException` /
  `NoSuchProviderException` / `IllegalArgumentException` 三种。**照既有的成文契约断，不按 java 猜**。

**真值**：JDK 17 探针 `/home/xilong/hd8t/tmp/gb140/SR141.java`（三式各答什么、三种拒绝的异常名、
两个按名造的是否同流）——与这一侧不同的是**拒绝的码**，那一点以上面的 cdl 文字为准，已在用例注释里写明。

**部署一处补齐**：`SecureRandom.h` 的静态工厂是 `COM_PUBLIC` 但头从未部署（`bin/inc/como/security`
是空的，也没有 `deploy_libcore_security_headers` 这个目标）。新建 `libcore/inc/como/security/CMakeLists.txt`
（仿 util）把 `SecureRandom.h` 部署出去，并把它依赖的 `como/util/Random.h` 补进 util 的部署清单；
`deploy_libcore_headers` 的依赖里加上新目标。

**变异三组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut141b.py`）：第一式不看算法名（`NoSuchThing`
也答得出来）、第二式不看 supplier 名、第三式不把给进去的 supplier 留下（`sameProvider` 断言红）。
还原基线全绿（12/12）。

### 6.151 通道的位置、大小、受限容量与只读上的 force，并补上 `IsOpen`（2026-11-01）

§6.144 把 `IFileChannel` 从 1 个方法补到 10 个、`testFileChannel` 6 例；这一批照
`FileChannelTest` 里仍能落在那个方法面上的用例再问三组，顺手补上一处真缺口：

- **`IsOpen`**：java 的 `FileChannel.isOpen()` 这一侧**没有**——关闭之后每一问都被拒，调用者
  无法「问一句而不必接异常」。按 java 的语义补进 `IFileChannel`（`Close` 之后答 false，
  **不拒绝**），`cdl` 版本 0.2.0 → 0.3.0。
- **三种通道上的位置与大小**（`test_position_ReadOnly`/`WriteOnly`/`test_size_Init`）：只读与
  只写通道的位置都可设、读/写后推进；`GetSize` 数的是文件不是通道；空文件的新通道答 0。
- **受限容量与越界**（`test_readLByteBuffer_LimitedCapacity`、`test_readLByteBufferJ_Position_
  BeyondFileLimit`）：五字节的文件用两字节的缓冲读，读到的是两个字节、位置推进 2（不是 3 也不是
  5）；用完再要九字节只拿到三个；**定位读越过末尾答 -1 且不动位置**；定位写在末尾之外让文件
  从 5 长到 9、位置仍 5；`SetPosition(11)` 后顺序写一个字节，文件长到 12、位置 12。
- **只读上的 force**（`test_forceJ_ReadOnlyChannel`）：java 的 `force` 不看通道能不能写
  （探针 `FC141.java`：`roForce=ok`），这一侧同样答 NOERROR。

**真值**：JDK 17 探针 `/home/xilong/hd8t/tmp/gb140/FC141{,b}.java` 逐条对上（`isOpen` 前后、
关闭后各问、只读上的 `force` 与位置、只写通道的位置、受限容量 2/5 与 3/9、越界 -1、
定位写增长与位置、顺序写到 12）。**一处语义在测试里写明了**：通道的位置**从描述符当时站的地方
开始**（java 同规则），所以测试用原始 `write()` 播种之后要先 `lseek` 回 0——第一版没回绕，
两例红，是我的测试错不是实现错。

**变异四组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut141.py`）：`IsOpen` 恒答真、
`Force` 加上「必须可写」、`SetPosition` 把位置夹到文件大小、EOF 答 0；还原基线全绿（9/9）。

**改公共 `.cdl` 的流程照老坑**：先删各测试目录的 `libcore.cpp` 与 `_cdlc_generated_all.*`，
再带 `RPC_OVER_ZeroMQ_SUPPORT_Enable`/`COMO_WITH_STRESS_TEST` 重编 `libcore` 并部署。

### 6.150 `ServiceLoader` 自己的契约：新目录五例（2026-11-01）

§6.149 把它从 nullptr 桩做成真装载器，但它自己的契约没有人问过。新目录
`test/libcore/como/util/serviceloader`（**5 例**，`testServiceLoader`），真值是
`java.util.ServiceLoader.java`：装载器是**活视图** —— 装载之后才被提供的实现也找得到、
被收回的找不到了、每一次枚举从头开始。

五例：按提供次序找到、找回来的能以服务接口相问且 `Run` 真跑到那一个；
**装载之前就造好的装载器也看得见后来提供的**（java 如此），收回后看不见，再提供又看得见；
第一个枚举用完、第二个仍是整的，`Reload` 答 NOERROR 且视图照旧；
没人提供的服务答空枚举、`ToString` 答非空文本；**不同服务互不串味**（提供在 `IRunnable`
上的不作为 `IServiceLoader` 的实现答出来）、提供「没有」被拒（NPE）、收回从未提供过的
不报错；**同一实现提供两次只算一个**。

变异三组全部转红（`/home/xilong/hd8t/tmp/gb140/mut140l.py`）：收回不生效、不按服务区分、
「已提供过就不再登记」那一句摘掉（第三组第一版是绿的 —— 因为没有用例提供同一个实现两次，
补一句断言后才转红，记下来）。

### 6.149 字符集 provider 层：`ServiceLoader` 从 nullptr 桩到一个真装载器（B177，2026-11-01）

§7.16 记着「要注册 `CharsetProvider` 的四个」，并判断「为一个用例在生产代码里加全局可替换的
查找不是办法」。这一轮的复核发现判断的两半都要改：**那条查找链早就在**（`Charset::Lookup2` 会
`LookupViaProviders`、`AvailableCharsets` 会合并 provider 给出的字符集、递归用 thread-local 闸门
挡着），**死的只有一处** —— `ServiceLoader::Load()` 是返回 nullptr 的**头文件桩**，于是 provider
表永远是空的。补上装载器之后，四个用例里的两个（`testIsRegistered` 与 `testRegisteredCharsets`
之外的 `*NormalProvider` 一族）都能写，而写的过程中又撞出 **B177**：

- **B177**：`ASCIICaseInsensitiveComparator::GetCASE_INSENSITIVE_ORDER()` 也是返回 nullptr 的桩。
  `AvailableCharsets` 拿它建那张表，于是表按大小写**敏感**读（`containsKey("us-ascii")` 答 false，
  java 答 true），并且一个提供 `us-ascii` 的 provider 会作为**新键**插进去而不是被内置的挡住。
  修法：委托 `StringUtils::GetStringCASE_INSENSITIVE_ORDER()` —— 同一个 java 常量的既有实现，
  算法与 java 逐字相同（原样 → 升 → 降三步）。**没有另写一份**（第一版自己写了一份，后来发现
  `StringUtils` 里早有，按「不重复实现」改回委托）。

**`ServiceLoader` 的实现**（`libcore/src/como/util/ServiceLoader.cpp`，新文件）：一份「谁被提供给了
哪个服务」的登记表（`AddService`/`RemoveService`，进程级、加锁、容器不还），`Load(iid)` 交回一个
**同时实现 `IServiceLoader` 与 `IIterable`** 的装载器，`GetIterator` 每次现取快照。**`IIterable` 是
必需的那一半**：`Charset::GetProviders()` 是 `IIterable::Probe(loader)` 后取迭代器的 —— 第一版只实现
了 `IServiceLoader`，于是 `Probe` 空、provider 永远看不见（症状：注册表里明明有，`ForName` 就是
找不到；靠一个临时探针把「装载器本身工作 / `Charset` 路径不工作」分开才定位到）。java 用
`META-INF/services` 发现实现，这棵树没有那个文件约定，`AddService` 就是它的登记方式。

**四个用例**（`testCharset` 25 → **29 例**，测试侧 `MockProvider : ICharsetProvider` + 一个只装一个
字符集的迭代器 + RAII 的登记守卫）：

- `AProviderOfOnesOwnSuppliesTheLookup`：四种拼写的 `IsSupported`/`ForName` 都答、同一实例、
  它不认识的 `mockCharset99` 仍答 `E_UNSUPPORTED_CHARSET_EXCEPTION`；
- `AProviderOfOnesOwnIsInTheTableOfAll`：表中键存在，且**大小写不敏感地**存在（B177 的那一半）；
- `AProviderCannotShadowWhatThePlatformItselfSupplies`：提供 `us-ascii` 的 provider 挡不住内置的
  （查找与表两处都是「内置赢」）；
- `AProviderThatAsksAgainWhileItIsAskedIsNotAskedAgain`：provider 在自己回答里再问一次同名字符集，
  嵌套那一次**不再问 provider**（java 的 thread-local 闸门），答 `E_UNSUPPORTED_CHARSET_EXCEPTION`。

**变异五组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut140k.py`）：`GetCASE_INSENSITIVE_ORDER` 再答
nullptr（**这就是改前对照**）、比较器的升/降两步都摘掉（大小写敏感）、`AddService` 收下不记、
闸门摘掉（递归到栈溢出，rc=139）、表的 `Put` 改成覆盖（内置被 provider 盖掉）。还原基线全绿（29/29）。

**一处自己踩的坑（记下）**：第一版比较器用「静态裸指针 + 每次返回一个 AutoPtr」，第一个用完它的
map 一析构，引用计数归零、对象被删，静态指针悬空 —— **单跑一个用例绿、连着跑两个就段错误**。
最终版委托 `StringUtils`（它本来就持有一个函数内静态 AutoPtr）。教训同前：**顺序效应要两个用例
一起跑才现形**；globals 持有共享对象时用 `static AutoPtr`（函数内）而不是裸指针。

### 6.148 `isRegistered` 的手造那一半：两条不要 provider 的用例（2026-11-01）

§7.16 记着「要注册 `CharsetProvider` 的四个」。**先把账理清**（这一节的复核当场纠正了我
自己的初稿）：`CharsetTest` 里真正用 `SettableCharsetProvider` 的是四个 `*Provider` 一族 ——
`testIsSupported_And_ForName_NormalProvider`、`testAvailableCharsets_NormalProvider`、
`testForName_DuplicateWithBuiltInCharset`、`testForName_withProviderWithRecursiveCall`；
它们**仍然要一层可替换的 provider 查找**（java 从 `ServiceLoader` 拿，harmony 靠它自己的
`SettableCharsetProvider`）。**而 `testIsRegistered` 与 `testRegisteredCharsets` 不要 provider**：
ojluni 的 `Charset.isRegistered()` 就是 `!name.startsWith("X-") && !name.startsWith("x-")`
（`Charset.java:743`），本库 `Charset::IsRegistered` 本来就照这条实现（`Charset.cpp:652`），
注册表那一半早有 `WhatBeginsWithAnXIsNotRegistered` 逐个名字盖住；这一轮补的只是
「手造的 mock 也按名字答」这一半。

补一例（`testCharset` 24 → **25 例**，`ASupplierBuiltByHandAnswersTheNameRuleToo`）：
`MockCharset("mock")` 答已注册、`"X-mock"` 与 `"x-mock"` 答未注册、`"moxk"`（字母在中间）
答已注册。**没有改实现**（规则本来就在），也**没有引 provider 层**；真正要 provider 的
那四条如实留在 §7.16。
### 6.147 只读输出缓冲：八个 *Exception 变体的核，两个入口各一例（2026-11-01）

§7.17 最后剩下的那一类 —— `testDecodeCharBufferByteBuffer*Exception` 与
`testEncodeCharBufferByteBuffer*Exception` —— harmony 的 helper 只断言「抛一个
RuntimeException」，真正的契约是 java 的 `ReadOnlyBufferException`：**一个工作不许往不接受
写的缓冲里写**。这一侧四个入口（解码/编码的步进与 `Flush`）本来就都查
`IBuffer::IsReadOnly` 并答 `E_READ_ONLY_BUFFER_EXCEPTION`，但**从外面一次都没问过**。

两例（`testCharsetCoder` 39 → **41 例**）：解码器与编码器各一，先问「往只读缓冲里走一步」被拒、
再问「往只读缓冲里 Flush」被拒（Flush 之前先用一个可写缓冲走一步到 ST_END，否则拒绝的理由会
变成状态不对）。**变异四组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut140j.py`，四个入口各摘
一处检查）；其中两组同时打红既有的 `AReadOnlyResultIsRefusedRatherThanWrittenThrough` ——
那条守的是 `CoderResult` 本身，与新两例合起来把「读到了却不许写」这一族钉满。还原基线全绿（41/41）。

### 6.146 编解码器构造器的参数：一处缺了的拒绝（B176，2026-11-01）

§7.17 记着「`testCharsetDecoder(Charset,float,float)` 那几个构造器参数检查」还差一步，地基
（§6.139 的 `RecordingDecoder`/`RecordingEncoder`）已备。这一批把 harmony 的
`testCharsetDecoder` 与 `testCharsetEncoderCharsetfloatfloat` 迁成两例（`testCharsetCoder`
37 → **39 例**），顺手抓到一个真缺口。

**B176**：两边构造器本来都有 `average <= 0`、`max <= 0` 的拒绝，**唯独缺 java 的
「average 大于 max 就拒绝」** —— `new CharsetDecoder(cs, 3, 1)` 在 ojluni 里是
`IllegalArgumentException`（`!Charset.atBugLevel("1.4")` 那一支；默认 bug level 下检查开着），
这一边收下并造出一个 working。修法：两侧各加一条 `average > max → IAE`。

**两例各把五组参数问一遍**（真值 ojluni 原文）：正常值（1/3）答的出 charset 与两个数；
解码器**收下没有 charset 的**（java 如此），编码器**拒绝**（它建的时候要检查替换的合法性，
没有 charset 就没有解码器可用 → NPE，正是 B174 修出来的那条回答）；`0`/`-1` 在两个位置各一路、
以及 `3/1` 一律 `E_ILLEGAL_ARGUMENT_EXCEPTION`。解码器的默认替换是 U+FFFD。

**一处重复的顺手清理**：两个记录类的三参构造器 §6.139 时已经写过（`testImpl*` 那批的
编码器侧用过），第一次插入撞出「cannot be overloaded」，去掉我多写的那一份。

**变异四组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut140i.py`）：两侧各摘一条新检查
（**这就是改前对照**）、解码器改成拒空 charset、编码器改成收空 charset
（后两组同时打红 B174 的 `WhatADecoder/EncoderRefusesToBeBuiltWith`，说明那两条既有用例
也守着同一处语义）。还原基线全绿（39/39）。

### 6.145 `SecureRandom` 的 supplier 层：平台自己的一个工作（2026-11-01，§8.0-1 结案）

§8.0-1 记过：这个树里 `SecureRandom` **一次也造不出来** —— `GetDefaultPRNG` 先问有没有哪个
provider 提供 `CSecureRandom`，而 provider 表一开始是空的、既没有 `IProvider`/`IProviderService`
实现也没有任何 `SecureRandomSpi` 实现。这一批把那一整层补上（**功能开发**），六条一直
`GTEST_SKIP` 的契约从此真跑。

**补的三件（都在 `libcore/src/como/security/cca/DefaultProvider.cpp`）**：

1. **一个 SPI 实现**：`Sha1PrngSpi : SecureRandomSpi`。工作方式是 **SHA-1 的 PRNG**（工作名就叫
   `SHA1PRNG`，与 Android 那个同名）：状态二十字节，`engineNextBytes` 每块 `state = SHA1(state)`
   然后交出；`engineSetSeed` **替换**状态（不是叠加）—— 这是「同一个种子两次跑出同一串、
   重新播种从头开始」的由来；`engineGenerateSeed` 从 `/dev/urandom` 取真熵（取不到时退回
   时钟 + 状态经 SHA-1 混合），**不动流**。SHA-1 的实现写在本文件里（树里没有可链的
   SHA-1；libzmq 自带的不进 libcore），是 FIPS 180-1 的压缩函数。
2. **`IProviderService` 与 `IProvider` 的两个实现**（普通类，不是 coclass）：
   `CryptoProviderService`（type `CSecureRandom`、algorithm `SHA1PRNG`、`NewInstance` 每次造
   一个新的 `Sha1PrngSpi`）与 `CryptoProvider`（名字 `COMO`，服务集里一个 service）。
3. **一处默认注册**：`Providers::CurrentProviderList()` 第一次造出空表时调用
   `RegisterTheDefaultProvider(roll)` —— java 的做法也是「表一出生就带着平台自己的 supplier」。

**顺手补的一处基础**：`SecureRandomSpi` 这个抽象基类从来没有 `COMO_INTERFACE_IMPL`
（从没有子类，链接不到它），补在 `SecureRandom.cpp` 里。

**判据**：`testSecureRandom` 6 → **8 例**（六条一直跳过的**去掉 GTEST_SKIP 改成硬断言** ——
supplier 没了的树要在这里红，而不是悄悄 0 例通过；另加两条：`GenerateSeed` **不动流**
（两个同种子的孪生，一个中间取种子，之后两串必须相同）、`GetProvider`/`GetAlgorithm`
答出 `COMO`/`SHA1PRNG`）。

**fuzz 当场抓到一个真缺陷（B175）**：第一轮全套里 `testBugHuntLibcoreArgs` 报
`FAULT CSecureRandom ISecureRandom::GenerateSeed given INT_MAX: did not answer at all` ——
`EngineGenerateSeed` 对 INT_MAX 直接 `new Array<Byte>(2G)`，进程卡在分配/填充上不回答
（java 对这种行答 OOM）。修法：超过 **16 MiB** 的种子行答 `E_OUT_OF_MEMORY_ERROR`，
分配失败也答同一个码；判据 `ARowThatCannotBeMadeIsRefusedRatherThanAttempted`
（`INT_MAX` 被拒且不写 `seed`、`1 << 20` 照做且长度对），fuzz 由 1 例 FAULT 转 0
（6120 调用）。**变异四组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut140h.py`）：不注册 provider → 八例全红；
`SetSeed` 改成叠加而不是替换 → 同种子/重播种/不动流三例红；`NextBytes` 不推进状态 →
「两次调用不同」红；algorithm 答空串 → 前四例红。还原基线全绿（8/8）。

**一处新代码自己的越界（aubsan 当场抓到）**：`Sha1PrngSpi` 的构造把 20 字节的时钟摘要写进
`material + 20`，而那块缓冲只有 32 字节 —— 越过 8 字节写进相邻栈内存（release 树照常跑、
aubsan 报 `stack-buffer-overflow WRITE of size 1 in Sha1Of`，栈直指 `SeedFromTheClock`）。
缓冲改成 40 字节后两棵树都干净。**这是今天第二次「release 全绿、aubsan 报红」** —— 两棵树
都跑不是形式。

**如实记下的边界**：这个工作**不是密码学上可证的安全源**（状态只靠 SHA-1 迭代，没有
HMAC_DRBG 的证明）；它的契约与 SHA1PRNG 一致，目的是让 `SecureRandom` 这个类能被用、
契约能被守，而不是替代 OpenSSL。同样如实：`engineSetSeed` 在**种子为空**时保持状态
（`SecureRandom` 的无参构造会走一次空种子），这与 java 的 SHA1PRNG 相同。

### 6.144 通道侧补读写：`IFileChannel` 从 1 个方法长到 10 个（2026-11-01）

`IFileChannel` 原先只声明了 `Close`（注释写着「读写在通道侧补齐后加入」），
`FileChannelImpl::Open` 是两个返回 nullptr 的桩 —— 通道这一层从来没被问过。这一批把它补起来：
**新 coclass `CFileChannel`**（`Constructor(fd, readable, writable, append)`），`IFileChannel` 九个新
方法：`Read` / `Read`(定位) / `Write` / `Write`(定位) / `GetPosition` / `SetPosition` / `GetSize` /
`Truncate` / `Force`；`FileChannelImpl::Open` 两式改成真的构造它。锁定、通道间传递与映射仍未声明
（映射走 `CDirectByteBuffer`，§6.143）。新目录 `test/libcore/como/io/filechannel`（**6 例**）。

**真值（JDK 17 探针 `/home/xilong/hd8t/tmp/gb140/FC140{,b}.java`，逐条对上）**：新通道位置是 fd 当时
的位置（新建的随机访问文件是 0）；写 5 个字节答 5、位置 5、大小 5；读满再读（**没有空间**）答 **0**
（不是 -1）；**真 EOF（有空间）答 -1**；定位读/写**不动**通道自己的位置；定位写越界让文件增长；
`truncate` 变小则文件变短且**位置被夹到新末尾**、变大则一个不动；负的 `position`/`truncate` 答
`IllegalArgumentException`；关闭之后每一问答 `ClosedChannelException`、**第二次 Close 无效果**；
只读通道写、只写通道读答 `NonWritable/NonReadableChannelException`（这一侧统一是
`E_UNSUPPORTED_OPERATION_EXCEPTION`，关闭族统一是 `E_ILLEGAL_STATE_EXCEPTION` —— 与 `Close` 的
既有注释一致）；**append 通道每次写在末尾**、写完之后位置 = 末尾 + 写的个数。

**两个实现上的选择（写进注释）**：读写走 `pread`/`pwrite` 而不是 fd 的偏移，所以两个通道可以各自
站在自己的位置；append 不看 `SetPosition` 设的位置，每次先问大小。

**一路踩到的构建坑（都记下来）**：加 coclass 这一步是「CDL → 生成 → 实现类」全链：
(1) `interface IFileChannel;` 写在 `namespace como::io` 的 coclass 里**解析不到** `como::io::channels`
的名字，要在 io.cdl 文件作用域加一句 `interface como::io::channels::IFileChannel;`（`IDirectBuffer`
就是这么做的）；(2) 实现头要 include 生成头 **`como.io.channels.IFileChannel.h`**（按命名空间取名，
不是 `como.io.IFileChannel.h`）；(3) 生成头里 `_CFileChannel` 要 `SyncObject` 与 `IID_IFileChannel`
的 `using`，否则 `Coclass(...)` 宏展开报「expected class-name」；(4) 实现头必须包含
`como.io.IFileDescriptor.h`（生成 cpp 只带我的头，`AutoPtr<IFileDescriptor>` 要完整类型）；
(5) **生成的 `_como_io_CFileChannel.cpp` 要手动加进 `libcore/src/CMakeLists.txt` 的生成源清单**，
否则链接报 `_CFileChannel::New` / `GetCFileChannelClassObject` 未定义（§6.136 那批同一坑）；
(6) **改公共 `.cdl` 之后测试目录的生成物全过期**，跑全套前 `find $OUT_PATH/test -name libcore.cpp
-delete` 与 `-name '_cdlc_generated_all.*' -delete`。

**变异六组全部转红**（`/home/xilong/hd8t/tmp/gb140/mut140g.py`）：读不推进位置 → 位置断言红；
定位读改走自己的位置 → 读到整段而不是那一段；append 不看末尾 → 写在 0 处；truncate 不夹位置；
EOF 答 0 → 红；关闭不查 → 红。还原基线全绿（6/6）。**新加 coclass 之后手跑 testLlmDevice 16/16**
（随机挑 coclass 调方法的用例，每次加 coclass 必查）。

### 6.143 `MappedByteBuffer` 的三问从未被问过：真映射上的 force / isLoaded / load（2026-11-01）

来源：harmony `java/nio/MappedByteBufferTest`（5 个方法：`test_force` / `test_load` /
`test_position` / `testEmptyBuffer` / `testasIntBuffer`）。新目录
`test/libcore/como/io/mappedbytebuffer`（**3 例**，`testMappedByteBuffer`），**没有改实现**
（三例一次全绿——这一类是 Android ojluni 那份的忠实移植，行为本来是对的，只是从来没人问）。

**为什么以前问不了**：`MappedByteBuffer` 的三个自有方法（`Force` / `IsLoaded` / `Load`）
没有 coclass、也从未被任何测试点名；通道那一侧是**有意留下的桩**（`IFileChannel` 只声明了
`Close`），java 靠 `FileChannel.map` 走到的形状这边没有入口。这一批走的是 `CDirectByteBuffer`
（coclass，构造器收 `cap / address / fd / isReadOnly`，注释明说 **fd 可以为 null**）：测试自己
`mmap` 一个两页的临时文件，把地址与描述符交给它——三个方法于是对着**真的映射**跑
（`msync` / `mincore` / `madvise` 全是真的）。

**三例**：

- `ARealMappingIsWalkedForcedAndAskedAbout`：容量就是映射的大小；`Get(0)` 与 `Get(pageSize)`
  答每一页填的那个字节；`Put(0,'x')` 落进映射（测试自己的指针看得到）；`Force()` 之后
  **从文件那侧 `pread` 读回来也是 'x'**；`Load()` 之后 `IsLoaded()` 答**真**（Load 会摸每一页）。
- `TheThreeOwnQuestionsRefuseABufferNoFileStandsBehind`：fd 为 null 的直接缓冲上三问一律
  `E_UNSUPPORTED_OPERATION_EXCEPTION`（Android 的 `checkMapped`），映射原样没动。
- `WithoutAnAddressTheThreeOwnQuestionsAreNoOps`：有 fd、地址为 0 的缓冲三问都是早退的
  成功（`IsLoaded` 答真）——java 对「没有页在后面的映射」同样直答。

**变异四组**（`/home/xilong/hd8t/tmp/gb140/mut140f.py`）：null fd 的拒绝摘掉 → 红；
`IsLoaded0` 一律答假 → 红；无地址的早退摘掉 → 红（`mincore(0)` 被问到）。**一组等价
（如实记档）**：`Force` 里那句 `msync` 摘掉**不红** —— `pread` 走页缓存，而 `MAP_SHARED`
映射的脏页**就是**页缓存那一页，msync 与否在进程内不可见（它影响的是崩溃后磁盘上有没
有，不是读得到读不到）。断言保留：它仍钉住「Put 落进共享映射」这一半（若映射不是
共享的、或写没落进去，`pread` 答的还是 'a'）。

**顺带**：`Buffer.h` / `ByteBuffer.h` / `MappedByteBuffer.h` 三个头补进部署清单
（`libcore/inc/como/io/CMakeLists.txt`），与 charset 那批的 `CharsetDecoder.h` 同一做法。
第一版试图在测试侧直接派生 `MappedByteBuffer`，撞上 `ByteBuffer` 留给具体侧的
**二十六个**纯虚钩子（六个类型 × Unchecked 四件 + `_Get`/`_Put`），改用 coclass 之后
一个钩子都不用写。

### 6.142 非法状态那一族的另半边：门面从任何状态可调（2026-11-01）

来源：`CharsetDecoderTest` 的 `testDecodeFacadeIllegalState` / `testDecodeTrueIllegalState` /
`testDecodeFalseIllegalState` 与 `CharsetEncoderTest` 的三个同名（六个方法）。
`testCharsetCoder` 35 → **37 例**，没有改实现（一次全绿）。

**如实区分**：stepwise 那半边的组合（真步可跟真步/假步、假步只可跟假步、flush 之后两步都拒）
**既有用例 `WhichStepMayFollowWhich` / `WhichEncodeStepMayFollowWhich` 已经盖住**（变异三组里它们
也红）。这一批补的是缺的那半边：

- **门面（一次性 `Decode(bb)` / `Encode(cb)`）从任何状态都能调**：刚造的、刚走完一步真步的、
  刚 flush 过的——门面进门先 `Reset()`（Android 的 `decode(ByteBuffer)` 同一形状：空输入时**不**复位
  就早退，这一边逐字相同，不算偏离）；
- **门面走完之后的状态是 FLUSHED**：再来一步假步（`endOfInput=false`）答
  `E_ILLEGAL_STATE_EXCEPTION` —— harmony `testDecodeFalseIllegalState` 里「just after decode facade」
  那一组正是它。

**变异三组**（`/home/xilong/hd8t/tmp/gb140/mut140e.py`）全部转红：两侧 stepwise 的状态检查各摘一次
（新用例与既有用例同时红）、解码器门面里那句 `Reset()` 摘掉（连 GB18030 的夹具都红——门面在循环里
反复调 stepwise，不复位第二轮就 ISE）。还原基线全绿（37/37）。

### 6.141 stepwise 的 unmappable 三档、malfunction 与「中途断掉」：mock 地基的第三批（2026-11-01）

来源：`CharsetDecoderTest` 的 `testDecodeCharBufferByteBuffer{Unmapped,Malformed,}Exception` 一族
（12 个方法，四个形状 × `endOfInput` 真假 × 只读输入）。`testCharsetCoder` 32 → **35 例**，
没有改实现（这批全部一次全绿）。

三个用例（`AnUnmappableStepIsRefusedSkippedOrReplaced` / `ALoopThatAnswersAnErrorIsAMalfunction` /
`AStepThatRunsOutMidwayWaitsThenAnswersMalformed`）：

- **unmappable 的三档走 stepwise 入口**（既有 `MalformedInputIsRefusedSkippedOrReplaced` 走的是一次性
  门面，malformed 那边早有、unmappable 这边一直没有——六个必备字符集的解码器把一切合法序列都解得开，
  真字符集造不出 unmappable 的解码，只有 mock 造得出）。`RecordingDecoder` 的 `DecodeLoop` 加了
  `mLoopMode`：`"unmap"` 在见 0x01 时**不取它**、答 `UnmappableForLength(1)`（先绝对 `Get(pos)` 看一眼、
  再决定，驱动跳过时才正好落在它身上）；`"malfunction"` 见 0x03 答 `E_ILLEGAL_ARGUMENT_EXCEPTION`；
  `"lazy"` 原地答 underflow。REPORT：答 unmappable 且已写下的保住；IGNORE：跳过、只读输入缓冲上照常
  （输入只读不写，java 也允许）；REPLACE：替换写在那一位上。
- **`DecodeLoop` 答了错误 → `E_CODER_MALFUNCTION_ERROR`**（java 的 `CoderMalfunctionError`）。
- **中途断掉**：UTF-8 的 `61 e0` 在 `endOfInput=false` 时答 underflow 等剩下的（`a` 已写出），
  `endOfInput=true` 时同一个字节答 malformed。**后半段（lazy 的 mock）钉的是驱动自己的兜底**：
  「答 underflow 但输入还剩着、又到头了 → 剩下的就是 malformed」——ICU 解码器自己会把 e0 记成
  pending、到头时自己答 malformed，所以只有 lazy 的 mock 才走到驱动那一支（第一版变异没转红暴露了
  这一点，补了 lazy 半段之后转红）。

**一个测试自己的坑（记下，代价半轮）**：`String` **没有 `operator==`**，却有 `operator const char*` ——
`mLoopMode == "unmap"` 编得过、实际是**指针比较恒假**，症状是两个模式都不触发（输出里 0x01 被当
字符写了出去、malfunction 答 NOERROR）。一律用 `Equals("...")`。

**变异三组**（`/home/xilong/hd8t/tmp/gb140/mut140d.py`）全部转红：unmappable 用错动作那一支
（`action = mUnmappableCharacterAction` 改成拿 malformed 的）、malfunction 被吞（摘掉 `FAILED(ec)`
那道，**红法是 rc=139**——result 没被写就往下解引用，正好说明那道检查不可少）、以及「到头还剩着
不算 malformed」（lazy 半段抓到）。还原基线全绿（35/35）。

### 6.140 两个构造器的参数检查，与一处「问合法性时空指针」的缺陷（B174，2026-11-01）

来源：`CharsetDecoderTest.testCharsetDecoder` 与 `CharsetEncoderTest.testCharsetEncoderCharsetfloatfloat(byteArray)`
（构造器的两套参数检查）。`testCharsetCoder` 30 → **32 例**。这一批**抓到并修掉一处缺陷（B174）**。

**两个用例**（`WhatADecoderRefusesToBeBuiltWith` / `WhatAnEncoderRefusesToBeBuiltWith`）：

- 解码器：给的两个数就是它答的两个数；**没有 charset 也造得出来**（`GetCharset` 答 null —— java 如此，
  只有用到 charset 的地方才拒）；平均与上限四组非正数各拒一次（java 拒同样四个）；
  **平均比上限大不拒**（harmony 里那组被注掉，java 也不拒）。
- 编码器：四参造的替换就是它答的替换；替换不在那里 / 空的 / 比上限长的各拒一次；平均与上限
  同样四组；**没有 charset 的编码器在构造这一步就被拒**（java 在同一条路上答 NPE）。

**B174（改前证据：rc=139 段错误）**：`CharsetEncoder::Constructor(null, …)` 走到
`ReplaceWith → IsLegalReplacement`，那里 `cs->NewDecoder(dec)` 对着 null charset 调虚函数——
**整个进程当场死**。java 的 `isLegalReplacement` 也拿 `charset().newDecoder()`，答的是 NPE。
修两处：

1. `IsLegalReplacement`：charset 不在那里答 `E_NULL_POINTER_EXCEPTION`（并顺手把 `NewDecoder`
   的回答接住，`dec` 为 null 也不再往下走）。
2. `ReplaceWith` 里那句**逗号写法**（`if (IsLegalReplacement(...), !legal)`）把「问合法性」的回答
   整个丢掉、拿一个没初始化的 `legal` 判——修完第 1 处单独跑，构造器答的是
   `como::E_ILLEGAL_ARGUMENT_EXCEPTION`（0x80000002）而不是 NPE，就是这半造成的。改成先接住
   回答、失败照原样交回。**「丢 ECode 的逗号写法」在本项目已是第 N 次遇到**，这次的两半必须
   一起修才对得上 java。

**变异五组**（`/home/xilong/hd8t/tmp/gb140/mut140c.py`）：解码器平均不查 → 红；编码器平均不查 → 红；
null charset 检查摘掉 → **rc=139（原缺陷复现）**；合法性回答再丢掉 → 红（答回 IAE）。
**一组等价（第五次遇到「底下还有一层」）**：编码器上限不查是绿的——`max ≤ 0` 时替换 `'?'`
（长 1）必然被 `ReplaceWith` 的 `len > max` 再拦一次，四参构造器在公共面上永远答 IAE；
真正守着「上限必须为正」这一句的是那层，不是构造器里那句。还原基线全绿（32/32）。

**同族二进制全绿**：testCharset 24/24、testInputStreamReader 8/8、testCodingErrorAction 3/3
（`CharsetEncoder.cpp` 是 ICU 编码器共用的文件，改它必须带上这三个）。

### 6.139 `testImpl*` 一族：测试侧派生解码器与编码器，把六个钩子钉住（2026-11-01）

来源：`CharsetDecoderTest` 与 `CharsetEncoderTest` 的 `testImplFlush` / `testImplOnMalformedInput` /
`testImplOnUnmappableCharacter` / `testImplReplaceWith` / `testImplReset`（两边各五个）。harmony 那十个
方法本身近乎空转（派一个 mock、把钩子调一遍、断言默认 `implFlush` 答 UNDERFLOW）；这一批取其
**有内容的核**：基类在公共面被驱动时，**确实在正确的时机把正确的东西交给钩子**。`testCharsetCoder`
28 → **30 例**。

**测试侧地基**（§6.113 派生 `Charset` 的同一做法）：`RecordingDecoder : CharsetDecoder` 与
`RecordingEncoder : CharsetEncoder`，各自实现纯虚的 `DecodeLoop`/`EncodeLoop`（一个字节 ↔ 一个字符），
六个 `Impl*` 钩子全部改成往一份日志里记下「被谁以什么调了」。为此把 `CharsetDecoder.h`、
`CharsetEncoder.h`、`CoderResult.h` 三个头补进部署清单（`libcore/inc/como/io/CMakeLists.txt` 的
COPY —— 类本来就是 `COM_PUBLIC`，只是头没到 inc）。

**两个用例各把一整条链走一遍**（设置替换与两个动作 → 问回来的就是新设的 → 一步编码/解码 →
Flush → Reset），然后断言整份日志逐字相同（如解码器 `R%;Mi;Ur;l1;f;z;`）。

**一处顺手钉住的不对称（与 java 逐字对过）**：**编码器的构造器会拿默认替换 `?` 走一遍
`ReplaceWith`**（日志多一个开头的 `R3f;`，java 的三参构造器正是转调四参、由 `replaceWith` 落地）；
**解码器的构造器把默认替换 U+FFFD 直接写进字段、不走钩子**（java 同样如此）。两边都写进了用例注释，
免得后来人当不一致修。

**变异五组**（`/home/xilong/hd8t/tmp/gb140/mut140b.py`）全部转红：解码器 `ReplaceWith` 里摘掉
`ImplReplaceWith`、`OnMalformedInput` 里摘掉 `ImplOnMalformedInput`、`Reset` 里摘掉 `ImplReset`、
编码器构造路径里摘掉 `ImplReplaceWith`、`OnUnmappableCharacter` 里摘掉 `ImplOnUnmappableCharacter`
—— 前两组同时把 ICU 解码器的真实用例也带红（`CharsetDecoderICU::ImplReplaceWith` 正是往 ICU 回调
里送新替换的地方），说明钩子不只是通知。还原基线全绿（30/30）。

**§7.17 剩下的**：`testDecodeCharBufferByteBuffer*Exception` 那八个（只读输出缓冲与「半个字符」的
输入）与 `testCharsetDecoder(Charset,float,float)` 那几个构造器参数检查 —— 后者现在有
`RecordingDecoder` 这个地基了，下一批可做。

### 6.138 GB18030 与编码方向的两块缺口：映射表的收尾（2026-11-01）

§6.110 后半迁了各字符集自己的样例，这一批把剩下的三块补齐（`testCharsetCoder` 24 → **28 例**）：

- **GB18030**（harmony 的 `GBCharsetDecoderTest`/`GBCharsetEncoderTest`，此前一处都没问过）：
  `" buffer"` 的字节与单字节族相同；同一样例前面加 `0xD8` 的三档（REPORT 答
  `E_MALFORMED_INPUT_EXCEPTION` / IGNORE 跳过它 / REPLACE 写一个 U+FFFD）；
  `U+611B` 是两字节 `90 db`、`U+9FA6` 是四字节 `82 35 8f 33`，编码与解码两个方向都对上。
  真值取桌面 JDK 17（探针 `/home/xilong/hd8t/tmp/gb140/CS140.java`），GB18030 的映射两边
  都是 ICU 语义，逐字节相同。
- **单字节族的编码方向全表**（`ASCIICharsetEncoderTest.testEncodeMapping`）：解码方向
  0x00–0xFF 在 §6.110 已问过，编码方向没有。现在 US-ASCII 的 0..0x7F、ISO-8859-1 的
  0..0xFF 每个码点都编码成它自己的那一个字节；「第一个装不下的码点」（0x80 / 0x100）按
  REPORT 答 `E_UNMAPPABLE_CHARACTER_EXCEPTION` —— 是 unmappable 不是 malformed，便利编码
  替换成 `?` 的那一半 charset 目录的用例早有。造输入用了新助手 `CharsOfString(String)`：
  `CharsOfText` 只收 `const char*`，码点 0 过不去（C 串在 NUL 处结束）。
- **每个字符集一字符几个字节**（`testSpecificDefaultValue` 一族）：US-ASCII 与 ISO-8859-1
  是 1/1、UTF-16 三家是 2/2 —— 本库一个 `Char` 是整个码点，所以 UTF-16 是 2 而不是 java
  按码元算的 4。UTF-8 的 max=3 §6.110 已钉；GB18030 的 avg/max 来自 ICU 转换器、是实现值
  不是语义值（桌面 JDK 的 GB18030 答 4/4，来自它自己的转换器），只断言 1 ≤ avg ≤ max。

**没有抓到缺陷**：四例一次全绿。变异四组（`/home/xilong/hd8t/tmp/gb140/mut140.py`）全部转红：
一次性 `Encode` 吞掉被拒字符（`return cr->ThrowException()` 改答 NOERROR）由编码全表抓到；
最后那次 `Flip` 摘掉由映射一族抓到；avg 加一由字节数那例精确抓到；
`TranslateCodingErrorAction` 把 IGNORE 翻成 REPLACE 由 GB18030 与 UTF-8 的坏样例同时抓到。
还原基线全绿（28/28）。

**变异脚本自己白跑的两次（照例记下）**：第一版判定用了 `--gtest_brief=1`，它会吞掉 gtest
的汇总行，四组「RED」其实是判定失灵（连还原基线都报 NOT GREEN，靠它暴露）；第二版环境
没设 `LIB_PATH`，运行时按 cwd 找 libcore.so，从脚本目录跑一律 rc=139 —— 与早年间「第一条
como 线程 SEGV 在 Thread::Init」是同一个坑。两处都修正后第三次才拿到可信结果。

**顺带盘点（不新开用例）**：harmony `java/nio/charset` 目录里剩下没提过的六个异常类测试
（`CharacterCodingExceptionTest` 等，各 3–4 个方法）测的是 java 异常类的形状与序列化
（`instanceof`、`getCause`、`testSerialization*`），这一侧对应的是 ECode 值不是类，
`getInputLength` 的那一半已由 §6.110 的 `CoderResult` 用例盖住 —— 记档为不适用，
不迁。

### 6.137 `ByteBuffer` 的工厂有了元数据那一侧（`CByteBufferFactory`，2026-10-31）

§6.136 的字节那一份，照同一套结构补齐（`testTypedBuffers` 22 → **23 例**）：

- `libcore/cdl/como/io/IByteBufferFactory.cdl`：`Allocate`、`AllocateDirect`、`Wrap`×2；
  `io.cdl` 里 `coclass CByteBufferFactory`；
- `ByteBufferFactory`（手写类）改为 `public Object, public IByteBufferFactory`，加四个实例方法，
  `ByteBufferFactory.cpp` 里 `COMO_INTERFACE_IMPL_1`；
- `libcore/inc/como/io/CByteBufferFactory.h`（`CFile.h` 两段式）+ `io.cpp` 的 `COMO_OBJECT_IMPL`；
- `libcore/src/CMakeLists.txt` 的生成源清单补 `_como_io_CByteBufferFactory.cpp`。

**同一批预防性补上的两处**（与 char 那一份同形，`bug_hunting/libcoreargs` 对着 char 时抓到的）：

- `ByteBuffer::Wrap(Array<Byte>, off, len)` 与 `Wrap(Array<Byte>)` 拿到**空数组**时原先一路走到
  `GetLength()`（段错误），现在答 `E_NULL_POINTER_EXCEPTION`。

**判据**（`WhatTheMetadataMakesOfAByteBuffer`，全部对照 JDK 17）：

- `Allocate(4)`：容量/位置/上限 `4/0/4`，`IsDirect` 答 false；
- `AllocateDirect(4)`：`4/0/4`，`IsDirect` 答 **true**（真的分配在堆外）；
- `Wrap(byte[]{1,2,3,4,5}, 1, 2)`：容量 5（整个数组）、位置 1、上限 3，`Get(1)`=2、`Get(2)`=3，
  且 `Put(2, 9)` **写回原数组**；
- `Wrap(byte[]{7,8,9})`：容量 3、位置 0、上限 3，`Get(2)`=9。

`bug_hunting/libcoreargs` 对新入口**零 FAULT**（`Allocate(INT_MAX)`、`AllocateDirect(INT_MAX)` 都能立即作答：
一个字节元素一次两吉字节，在能背得动的范围内）。

### 6.136 `CharBuffer` 的工厂有了元数据那一侧（`CCharBufferFactory`，2026-10-31）

`java.nio.CharBuffer` 的两个静态工厂（`allocate` 与四个 `wrap`）在 C++ 上有（`CharBufferFactory` 门面），
但**一条 cdl 都没有** —— 只有元数据的调用者造不出 `CharBuffer`，也就无法一步步驱动解码器/编码器。
`testTypedBuffers` 21 → **22 例**。

**这一批加的**（照 `File.h` 的两段式，上一批按 `CSystem` 那种写法撞在 `Object`/生成头上，已撤回重来）：

1. `libcore/cdl/como/io/ICharBufferFactory.cdl`：五个方法（`Allocate`、`Wrap`×4），
   `io.cdl` 里加 `coclass CCharBufferFactory`；
2. `CharBufferFactory`（手写类）改为 `public Object, public ICharBufferFactory`，加五个实例方法，
   `CharBufferFactory.cpp` 里 `COMO_INTERFACE_IMPL_1(CharBufferFactory, Object, ICharBufferFactory)`；
3. `libcore/inc/como/io/CCharBufferFactory.h`：`#include "como/io/CharBufferFactory.h"`
   + `#include "_como_io_CCharBufferFactory.h"` + `Coclass(CCharBufferFactory), public CharBufferFactory { COMO_OBJECT_DECL(); };`
   （与 `CFile.h` 同形）；`io.cpp` 里 `COMO_OBJECT_IMPL(CCharBufferFactory);`；
4. `libcore/src/CMakeLists.txt` 的**生成源清单**里补 `_como_io_CCharBufferFactory.cpp`
   （这份清单是逐条列的，不加就链接不上 `GetCCharBufferFactoryClassObject`）。

**顺带修掉三处（都是新入口一暴露就被 `bug_hunting/libcoreargs` 抓到的）**：

- `CharBuffer::Wrap(Array<Char>, …)` 拿到**空数组**时一路走到 `buf.GetLength()` —— **段错误**；改成答
  `E_NULL_POINTER_EXCEPTION`（java 也是 NPE）；
- `CharBuffer::Wrap(ICharSequence*, …)` 两个重载拿到**空文本**同样段错误；同样改成 NPE；
- `CharBuffer::Allocate(Integer.MAX_VALUE)` 交出一个 8 GB 的缓冲、进程随后撑不住（fuzz 用例「不答」）；
  改成**一次分配超过 2 GB−1 字节就答 `E_OUT_OF_MEMORY_ERROR`**（java 对同一请求抛 `OutOfMemoryError`）。

**判据**：`WhatTheMetadataMakesOfACharBuffer` —— 从 `CCharBufferFactory` 造缓冲：`Allocate(4)` 的容量/位置/上限是
`4/0/4`；`Wrap("abc")` 跨三个位置、读到 `a`/`c`；`Wrap("abc",1,3)` 容量仍是 3、位置 1、上限 3（java 的窗口语义，
绝对读仍可读第 0 个）；`Wrap(char[]{x,y,z},1,2)` 容量 3、位置 1、上限 3，且 `Put(2,'Z')` **写回原数组**。
三处修复后 `test/bug_hunting/libcoreargs` 由红转绿。

**字节缓冲的那一份（`CByteBufferFactory`）留给下一批**：结构完全一样，只差 `IByteBufferFactory.cdl`
+ 一个 `CByteBufferFactory.h` + 生成源清单一行。

### 6.135 `formatToCharacterIterator` 从来答不出来：两处死循环与一处比反了的区间（B173，2026-10-31）

上一批把 `formatToCharacterIterator` 的判据写出来时，用例**挂住**（`timeout` 到点）。顺着挂住的地方往回追，
在这个 API 的必经之路上抓到两个真缺陷 —— 都是 **`AttributedString` 的拷贝构造**里的，而且都在**从迭代器拷贝**那一段。

**B173 第一处：读文本的循环从不前进。**

```cpp
    textAlias->SetIndex(beginIndex);
    Integer textIndex;
    while (textAlias->GetIndex(textIndex), textIndex < endIndex) {
        Char c;
        textAlias->Current(c);       // 读一个字，但不移动位置
        textBuffer->Append(c);
    }
```

`Current` 不移动位置、循环体也从不 `SetIndex` —— 于是**同一个字符被读一辈子**。空文本不走这个循环，
所以既有用例（用的是测试替身 `TestAttributedCharacterIterator`）一直是绿的；真的从一个有内容的迭代器
拷贝就永远不返回。改成每个回合都 `SetIndex` 到下一个位置。

**B173 第二处：区间比较反了，标记全都丢掉。**

```cpp
                    if (limit < beginIndex) {      // 应为 >
                        if (start < beginIndex) start = beginIndex;
                        if (limit < endIndex) limit = endIndex;   // 应为 >
```

取「落进这段区间的 run」时两个比较写反了，结果是**覆盖全段的 run 既不被取、也不被截**，一个标记都拷不过去。
改成 `limit > beginIndex` 与 `limit > endIndex`。

**这一批顺带把多值那一侧补上**：`IMessageFormat` 添一个 `FormatToCharacterIterator(Array<IInterface*> arguments, …)`
重载（java 那边收的就是一个 `Object[]`），内部包成 `IArrayHolder` 再走原来的路 —— 上一批记档的「多值够不到」
因此结掉。

**判据**（`testMessageFormat` 34 → **35 例**、`testAttributedString` 13 → **14 例**）：

- `WhatIsWrittenIsMarkedUpPartByPart`：`{0} {1}` 写 (1234, "x")，逐字对照 JDK 17 的标记**个数** ——
  `1,234 x` 的七位是 `2, 3, 2, 2, 2, 0, 1`（分组符那一位比数字多一个）；改前**挂住不返回**，修好第一处后
  这七位是 `1, 1, 1, 1, 1, 0, 1`（数位自己的标记全丢了），修好第二处才与 java 一致；
- `WhatAWorkingOfNumbersMarksUp`：`IFormat` 那一面写 1234.5，`1,234.5` 每位至少一个标记；
- `AValueThatIsNotAnArrayIsRefused`：单个值（不是数组）被拒（java 抛 CCE、本库答 NPE）；
- `ACopyIsMadeWhateverPlaceTheIteratorStandsAt`（`testAttributedString`）：从「已走到末尾」的迭代器拷贝
  文本，答案要整段（0..3）且标记跟着过来 —— 改前**挂住**。


**补一条：截取一段的拷贝。** `ACopyOfAPartKeepsTheRunsThatReachIntoIt`（`testAttributedString` 14 → **15 例**）：
`abcdef` 上 `cd` 一段带标记，从 1 到 5 拷贝，答案要 `bcde`（0..4）且标记落在拷贝里的 1..3 —— 这条把修好的
`start < beginIndex` / `limit > endIndex` 两个截断分支真正走了一遍（改前这条也会挂住，因为同一个构造函数）。
顺带把那段「按 run 往前走」的循环补成**一定前进**的写法（`SetIndex(limit > textIndex ? limit : textIndex + 1)`）：
一个答不出更远位置的 run 只会被跨过去，不会让同一个位置被问一辈子。
### 6.134 `formatToCharacterIterator`：第一个判据，与两处够不到（2026-10-31）

来源：`harmony-tests/.../java/text/MessageFormatTest.java` 的
`test_formatToCharacterIteratorLjava_lang_Object`。**全库此前一条用例都没有**（`grep` 归零）。
`testMessageFormat` 32 → **34 例**。

**问到并钉住的**：

- `IFormat::FormatToCharacterIterator(值, …)` 对一个数字（`NumberFormatFactory` 的 number 形状写 1234.5）
  答出的文本 `1,234.5` **每个字符至少带一个标记**（java 也一样：数字的每一位、分隔符各是一个
  `NumberFormat.Field`）；
- `IMessageFormat::FormatToCharacterIterator` 拿到**单个值**（不是数组）时**拒绝**：java 把它强转成
  `Object[]` 抛 `ClassCastException`，本库答 `E_NULL_POINTER_EXCEPTION`（实现里先 `IArrayHolder::Probe`）。
  两条路都拒，只是错误码不同，用例只断言「被拒」，不把哪个码锁进断言。

**两处够不到、如实记下**：

1. **`MessageFormat` 的「第几个位次」标记问不到**。java 里 `{0} {1}` 写出来的每个字符除了
   `NumberFormat.Field`，还带一个 `MessageFormat$Field(message argument field)=0`；本库的
   `IMessageFormatField` **是个空接口**（cdl 里 `interface IMessageFormatField {}`），没有任何可取的值，
   所以「哪个字符属于第几个位次」这件事现在无从判据。
2. **一次给多个值也够不到**。`FormatToCharacterIterator` 要一个 `IArrayHolder`，而测试能拿到的
   `CArrayHolder::New` 是**客户端存根**，形参是 `Triple`（线上形状），不是 `Array<IInterface*>`；
   要么把 `CArrayHolder.h`/`ArrayHolder.h` 加进部署清单，要么给 `FormatToCharacterIterator` 加一个
   `Array<IInterface*>` 的 cdl 重载 —— 前者会拉进生成头，后者是接口改动，都留给单独一批。

**记一条实现里的小事**：`MessageFormat::FormatToCharacterIterator` 对「不是数组」的入参先打
`Logger::E("MessageFormat", "formatToCharacterIterator must be passed non-null object")` 再答 NPE ——
这是调用者的错、已经用返回值答了，按项目规矩不该按 ERROR 记（本批没动，留在 B 清单里）。

### 6.133 `AttributedString` 的 run 在哪里断开（2026-10-31）

来源：`harmony-tests/.../java/text/AttributedStringTest.java` 的
`test_addAttributeLjava_text_AttributedCharacterIterator$AttributeLjava_lang_ObjectII` 与
`test_addAttribute(...Ljava_lang_Object)` 两条（其余三条此前已迁）。`testAttributedString` 12 → **13 例**。

**这一批纠正了一个想当然的猜想。** 我本来以为「相邻且取值相同就该并成一个 run」，于是拿
`addAttributes(同一个键、同一个值, 1, 3)` 之后 `getRunStart()` 该是 0 来断言 —— 用例红了，
回头问 JDK 17：

```
初：addAttribute(X, "en", 0, 4)        → runStart=0 runLimit=4
再：addAttributes({X:"en"}, 1, 3)      → runStart=0 runLimit=1     ← java 也断开了
换：addAttributes({X:"fr"}, 1, 3)      → 在 1 处 runStart=1 limit=3
```

**java 的 run 断在「值被放下的地方」，不是「值改变的地方」** —— 同一个值再放一次照样断开，只是每个位置
读到的值不变。用例按 java 改成三件事：同值再放之后 `[0,1)` 与 `[1,4)` 两段；每处读数不变（都是 `en`）；
换值之后 1..3 是 `fr`、两端仍是 `en`，`getRunStart/getRunLimit` 逐段对上。

**结果：与 java 一致，没有抓到缺陷。** 记下这条是因为它容易被「显然该合并」带偏 —— 下次写 run 的判据先问
JDK 的形状，不要按直觉。

### 6.132 `DateFormat.Field` 的十八个标记补进接口，`OfCalendarField` 的拒绝（B171 结案、B172，2026-10-31）

上一批记档的 B171（标记够不到）这一批结掉，并且顺带抓到一个**该拒没拒**（B172）。
`testSimpleDateFormat` 28 → **29 例**。

**加的**：`SimpleDateFormatClass.cdl` 里那个 `Class` 接口再添十九个方法 —— `OfCalendarField(Integer, …)`
与十八个常量（`GetERA`/`GetYEAR`/…/`GetTIME_ZONE`，各答一个 `IDateFormatField`）。**没有新开一个
`DateFormatStatic::Class`**：一个类上两个 `Class` 名字分不开（`ChoiceFormat` 那一批已经踩过），所以
`DateFormat` 的静态与 `SimpleDateFormat` 的静态放在同一个 `Class` 里，由 `CSimpleDateFormat` 服务。

**B172（已修）：`OfCalendarField` 答出一个空标记。** 映射表按 `ICalendar::FIELD_COUNT` 开，只有「有标记的
那几格」被填上；`OfCalendarField(ZONE_OFFSET)` 落在空格上，本库**答 NOERROR + 空标记**，而 java 抛
`IllegalArgumentException`（「Unknown Calendar constant 15」）。改成空格也拒（`calendarField` 越界或该格为空
都答 `E_ILLEGAL_ARGUMENT_EXCEPTION`），并去掉那一行 `Logger::E`（调用者的错由返回值答，不该按 ERROR 记）。

**判据**（`WhatEachMarkOfADateStandsFor`，二十九条断言）：

- 十八个标记逐条对照 JDK 17 的 `getCalendarField()`：`HOUR_OF_DAY1`/`HOUR1`/`TIME_ZONE` 答 **-1**，其余答各自的
  日历字段；
- `OfCalendarField(HOUR_OF_DAY)` 的标记其 `GetCalendarField` 也是 `HOUR_OF_DAY`（即从零数的那一个）；
- `OfCalendarField(-1)` 与 `OfCalendarField(ZONE_OFFSET)` **都被拒**（改前 `-1` 已拒、`ZONE_OFFSET` 答空标记）；
- 按**标记**造的 `FieldPosition` 走一遍 `MMMM d, yyyy`：`begin/end` 是 0..7、`GetFieldAttribute` **非空**、
  它的 `GetCalendarField` 是 `MONTH` —— 这是上一批只能记档的那一半。

### 6.131 「这一段文字是哪一部分」：`FieldPosition` 与 `DateFormat.Field`（B171，2026-10-31）

来源：`luni/src/test/java/libcore/java/text/DateFormatTest.java` 里 `format(Date, StringBuffer, FieldPosition)`
那一族。`testSimpleDateFormat` 27 → **28 例**（`testDateFormatField` 仍是 2 例，见下）。

**问到的**：用 `MMMM d, yyyy` 在 UTC 写 2020-01-15T10:30Z，交给它一个按**日历字段号**造的
`FieldPosition(ICalendar::MONTH)`，回来三件事都对（与 JDK 17 一致）：

- 文字是 `January 15, 2020`；
- 月份那一段是 0..7，年那一段是 **12..16**（`15, ` 之后的四个字符）；
- **`GetFieldAttribute()` 答空** —— 这一点第一版用例写错了：java 对「按数字造的 `FieldPosition`」也答
  null（只有按 `DateFormat.Field` 造的才答出一个标记），`GetField()` 才是那个数字。用例已按 java 改。

**B171（记档未改）：`DateFormat.Field` 的常量与 `OfCalendarField` 够不到元数据。**
`DateFormat::Field` 在 C++ 上有 `OfCalendarField(int)` 与十八个常量（`ERA`/`YEAR`/`MONTH`/…），
但 `IDateFormatField.cdl` 只声明了 `GetCalendarField`，常量与 `OfCalendarField` 一条 cdl 都没有 ——
于是一个只有元数据的调用者造不出「按标记造的 `FieldPosition`」，也就问不到另一半语义
（`FieldPosition(DateFormat.Field.MONTH)` 回来带标记、`begin/end` 同样正确）。
补它要动 cdl（`DateFormatClass.cdl` 那种），并且把 `DateFormat.h` 及其依赖头加进部署清单
（它拉进 `AttributedCharacterIteratorAttribute.h` 等一串），是单独一批的体量；本批只记档。
**另外两条对照**（JDK 17，用来记形状）：`DateFormat.Field.HOUR_OF_DAY1`/`HOUR1` 的 `getCalendarField()`
都是 **-1**（只有从零数的那两个答 `HOUR_OF_DAY`/`HOUR`），`TIME_ZONE` 也是 **-1**，
`ofCalendarField(-1)` 抛 `IllegalArgumentException`。

### 6.130 `MessageFormat` 的「每个位次用什么写」（2026-10-31）

来源：`harmony-tests/.../java/text/MessageFormatTest.java` 的 `test_getFormats`、
`test_getFormatsByArgumentIndex`、`test_setFormatByArgumentIndex`、`test_setFormats$` 四族（此前一条都没迁）。
`testMessageFormat` 31 → **32 例**。

**问的六件事**（答案都取自 JDK 17，`Locale.US`）：

1. `GetFormats()` 的**长度就是模式里的位次数**，没给过的位次是空（`null`）；
2. `SetFormatByArgumentIndex(1, percent)` 之后 `GetFormats()[1]` 非空、长度不变；
   同一个模式格式化 `1 / 0.5 / 3` 得到 `1 50% 3`；
3. 位次超出模式的 `SetFormatByArgumentIndex(9, …)` **不拒**（java 是收下就忘掉，不抛）；
4. `SetFormats` 一次给两个：长度 2、第一个非空、第二个空；
5. **给空与「没给」不是一回事**：给空的那个位次仍按原样写（`"x"`），给百分数的写 `25%` —— 合起来 `25% x`；
6. 整段用 `SetFormats` 之后 `Format` 的结果与逐位给的结果一致。

**结果：全部与 java 一致，没有抓到缺陷。** 这一族此前的空白属于「测试没做过」，不是实现有问题。

### 6.129 `DateFormat` 的工厂补进接口（走 `CDecimalFormat` 的对应物，2026-10-31）

来源：`luni/src/test/java/libcore/java/text/DateFormatTest.java` 与 harmony 的同类里
`getInstance`/`getDateInstance`/`getTimeInstance`/`getDateTimeInstance`/`getAvailableLocales` 那一族。
`testSimpleDateFormat` 26 → **27 例**。

**为什么挂在 `CSimpleDateFormat` 上而不是 `IDateFormat` 上**：`IDateFormat` 被**四个** coclass 服务，
`@Involve` 写它就得四个都实现一遍；而 `ISimpleDateFormat` 只对应 `CSimpleDateFormat`（java 的
`getDateInstance` 本来就答一个 `SimpleDateFormat`）。这与 `NumberFormat` 那一批（挂 `CDecimalFormat`）
是同一个取舍，理由写进 cdl 的注释。

**加了什么**：`libcore/cdl/como/text/SimpleDateFormatClass.cdl` → `SimpleDateFormatStatic::Class`，
十个方法（`GetInstance`、`GetDateInstance`/`GetTimeInstance`/`GetDateTimeInstance` 各三个重载、
`GetAvailableLocales`），实现在 `SimpleDateFormat` 上、逐个转发到 `DateFormat` 的同名静态。

**两处与 `NumberFormat` 那一批不同的地方**：

- **没有改名**：`DateFormat` 的静态保持原名，`SimpleDateFormat` 上的同名实例方法把它们**隐藏**起来
  （C++ 的 name hiding 合法），实现里显式写 `DateFormat::GetDateInstance(...)` 调基类那一份。这样
  库内其它调用者（`MessageFormat`、`Formatter`）一行都不用改。
- **宏仍要简单名**：与 `DecimalFormat.cpp` 一样用 `typedef SimpleDateFormatStatic::Class
  SimpleDateFormatStaticClass;` 加一个同名 `IID_` 别名，避开与 `como::core::Class` 的撞名。

**判据**：`testSimpleDateFormat` 26 → **27 例**（`WhatTheShapesOfADateAreThroughTheMetadata`：从一个
`SimpleDateFormat` 实例上 `Probe` 到 `SimpleDateFormatStatic::Class`，经它取 `GetDateInstance(SHORT, en-US)`
格式化 2020-01-15T10:30Z 得 `1/15/20`，再问默认形状与可用 locale 表）。

### 6.128 `DateFormatSymbols` 的十三个月与"给什么收什么"（B170，2026-10-31）

来源：`luni/src/test/java/libcore/java/text/DateFormatSymbolsTest.java` 与 harmony 的同类
`getMonths`/`getWeekdays`/`getAmPmStrings`/`getEras`/`setZoneStrings` 那一族。`testDateFormatSymbols` 6 → **8 例**。

**这一批补的两条**：

1. `TheShapeOfTheWordsAndWhatMayBeStatedInTheirPlace`：把 java 的形状钉住 —— 月份 **13** 个（第十三个是空字，
   给有闰月的历法用），短月名 13 个，星期 **8** 个且第 0 个是空字（星期从第 1 个位置起排）、短星期 8 个、
   上午下午 **2** 个、纪元 2 个。
2. `TheNamesOfTheTimesOfTheWorldMayBeStated`：`setZoneStrings` 给一行（`GMT+05:00` / `Five` / `Five` /
   `Fv` / `Fv`）之后，`getZoneStrings` 原样答回那一行。

**B170：月份只有十二个。** 本库的 `mMonths`/`mShortMonths` 直接拿 ICU/`LocaleData` 的十二个月名，`GetMonths`
于是答 **12**；java 答 **13**（第十三个是空字）。改法：`Initialize` 里取到月名之后补一个空位（
`WithPlaces(13, ...)`），只在**初始数据**这一侧补 —— 两个 setter 保持「给什么收什么」。

**一处走了弯路、如实记下**：第一版给六个 setter 加了「长度不对就拒」（13/13/8/8/2/2），结果既有用例全红
（它们就是拿 2 个、3 个、1 个来试的）。于是回去问 JDK：`setMonths(new String[]{ "a", "b" })` 之后
`getMonths().length` 是 **2**，`setEras(new String[]{"e"})` 之后是 **1** —— java 的 setter **不补位**，
只有**初始数据**是固定长度。所以那六个 setter 的守卫与补位全部撤回，只留初始化那一处。

### 6.127 `SimpleDateFormat` 的地名与周年的字母，与 `ZZZZZ`（B169，2026-10-31）

来源：`luni/src/test/java/libcore/java/text/SimpleDateFormatTest.java` 里 `Z`/`X`/`z`/`Y` 那一族；
`testSimpleDateFormat` 24 → **26 例**。

原有的 `EveryLetterWritesThePartItStandsFor` 列了 28 个字母，**唯独没有地名的字母**（`z`/`Z`/`X`），
也没有周年（`Y`）与本地化模式（`applyLocalizedPattern`）。这一批补两条：

- `WhatTheLettersOfAPlaceWrite`：2020-01-15 10:30 UTC 这一刻，`z` → `UTC`、`zzzz` → `UTC`、`Z` → `+0000`、
  `ZZ` → `+0000`、`X`/`XX`/`XXX` → `Z`、`Y` → `2020`，逐条对照 JDK 17。
  **`zzzz` 答 `UTC` 不是缺陷**：用例里的时区是手工造的 `SimpleTimeZone`，它没有自己的名字，java 的
  `SimpleTimeZone` 同样答 `UTC`（java 输出 `Coordinated Universal Time` 是因为我用的是 `ZoneInfo`）；
  第一版用例拿 `ZoneInfo` 的答案当期望，被这一条纠正。
- `WhatALocalizedPatternIsReadAs`：`applyLocalizedPattern("dd/MM/yyyy")` 之后 `toPattern` 答同一个模式，
  格式化那一刻得到 `15/01/2020`。

**B169（记档未修）：`ZZZZZ` 写成了 `GMT+00:00`。** java 对 `ZZZZZ` 答 `+0000`（这一版 Android 的
`SimpleDateFormat` 把五个 `Z` 与一个 `Z` 当同一件事），本库答 `GMT+00:00` —— 也就是落到了本地化的 GMT
格式上。`Q`/`e`/`g`/`v` 这些 java 7 才有的字母两边都拒（`IllegalArgumentException`），一致，所以没有问。

### 6.126 `DecimalFormat` 的八个取舍规则，与一个「不是平局的平局」（B168，2026-10-31）

来源：`luni/src/test/java/libcore/java/text/DecimalFormatTest.java` 与 harmony 的 `DecimalFormatTest` 里
`setRoundingMode`/`getRoundingMode`、`setDecimalSeparatorAlwaysShown`、`setGroupingSize`、`toPattern` 那一族。
`testDecimalFormat` 13 → **16 例**。

**补的三条**：

1. `HowTheLastDigitKeptIsSettled`：`java.math.RoundingMode` 的八条规则 × 四个**双精度能精确表示**的数
   （2.25、-2.25、2.75、-2.75），逐格对照 JDK 17；`UNNECESSARY` 在四个数上都应当被拒（java 是
   `ArithmeticException`），而 `2.4` 这种正好落在模式里的数在八条规则下都照写。
2. `WhatTheWholeNumberShapeSettlesToOnItsOwn`：`#,##0` 的默认规则是**平局取偶**（2.5→2、3.5→4、-2.5→-2），
   改成 `HALF_UP` 之后变成 2.5→3、-2.5→-3。
3. `TheMarksOfTheShapeThatThePatternDoesNotHold`：`setDecimalSeparatorAlwaysShown`（2 → `"2."`）、
   `setGroupingSize(3)` 与一个七位数（`1,234,567`）、`toPattern` 回读。

**枚举名不能用、用数字顶上**：`como::math::RoundingMode` 在测试的 TU 里只有前向声明（接口头把它当不透明类型带着），
所以规则用 java `BigDecimal` 的编号写（UP 0、DOWN 1、CEILING 2、FLOOR 3、HALF_UP 4、HALF_DOWN 5、HALF_EVEN 6、
UNNECESSARY 7）再 cast，用例注释里写明这是哪一条。

**B168（记档未修）：不是平局的平局。** 2.35 在 double 里是 2.3499999999999996，**不是**一个平局。java 拿它的
最短十进制表示（"2.35"）当平局处理，于是 `HALF_DOWN`/`HALF_EVEN` 都答 `2.4`；本库按双精度的**精确值**处理，
答 `2.3`（`HALF_UP` 也答 2.3，java 答 2.4）。这不是用例写错，而是「把 double 转成十进制数字」那一步两侧不同：
java 用最短表示、本库用精确值。要统一得改格式化路径里 double→digits 的那一段（牵动 `Formatter` 的 `%f` 与
`String::Format`），风险不小，且本库的答案在数学上更贴近原值 —— 因此记为**已知差别**，用例只用能精确表示的
四个数，避免把差别锁进断言。

### 6.125 `java.text.NumberFormat` 的四个工厂补进接口（2026-10-31）

来源：`luni/src/test/java/libcore/java/text/NumberFormatTest.java` 与 harmony 的 `NumberFormatTest` 里
`getInstance`/`getNumberInstance`/`getIntegerInstance`/`getCurrencyInstance`/`getPercentInstance` 那一族。
`testNumberFormat` 4 → **5 例**。

**为什么以前够不到**：这四个工厂是 C++ 的静态（库里有 `NumberFormatFactory` 这个门面，C++ 调用者拿得到），
但**一条 cdl 声明都没有**，所以走元数据的调用者拿不到「java 的四个形状」——与 `System`/`Thread` 那几批同类。

**这一批加的**：`libcore/cdl/como/text/NumberFormatClass.cdl` → `NumberFormatStatic::Class`，十一个方法
（`GetInstance`/`GetNumberInstance`/`GetIntegerInstance`/`GetCurrencyInstance`/`GetPercentInstance` 各两个重载，
外加 `GetAvailableLocales`），由 `CDecimalFormat` 服务，十一个方法转发到 `NumberFormatFactory`。

**两处踩到的坑，记下来**：

1. **不能放在 `NumberFormat` 基类上**。第一版这么写，`ChoiceFormat.cpp` 立刻报
   `reference to 'Class' is ambiguous` —— `ChoiceFormat` 自己已经 `using como::text::ChoiceFormatStatic::Class`，
   而 `como/core/Class.h` 里还有一个 `class Class`（java.lang.Class 的 coclass）；把 `Class` 加到基类上以后，
   子类的 TU 里就有三个同名类型分不开。
2. **也不能同时在 `CChoiceFormat` 上**：`@Involve` 一开始写的是 `INumberFormat`，那会要求两个 coclass 都服务它；
   改成 `IDecimalFormat`，只挂在 `CDecimalFormat` 上。理由写进 cdl 的注释：同一个类上两个 `Class` 名字分不开。
3. **宏要的是简单名**：`COMO_INTERFACE_IMPL_2` 用 `Interface2` 既当类型又拼 `IID_##Interface2`，所以
   `DecimalFormat.cpp` 里先写 `typedef NumberFormatStatic::Class NumberFormatStaticClass;` 和一个同名的
   `IID_NumberFormatStaticClass`，宏用别名 —— 这样既不与 `como::core::Class` 撞名，也不用改宏。

**一处顺带的改名**：`NumberFormat` 的公开静态 `GetInstance`/`GetNumberInstance`/… 改成 `NewInstance`/`NewNumberInstance`/…，
免得与接口方法（同名同参）冲突；私有的 `GetInstance(locale, choice, out)` 是真正的工厂，名字保留。
调用方（`NumberFormatFactory`、`SimpleDateFormat`、`MessageFormat`、`Formatter` 与 `testMessageFormat`）一并改。

**判据**：`testNumberFormat` 4 → **5 例**（`WhatTheMetadataAnswersAboutTheFourShapes`：从一个 `CDecimalFormat`
实例上 `Probe` 到 `NumberFormatStatic::Class`，经它建出 number/integer/currency/percent 四个形状并各问一次
（`1,234.5`、`1,234`（HALF_EVEN）、`$1,234.50`、`50%`），再问可用 locale 表与默认形状）；答案与 C++ 门面那条用例
逐条相同。aubsan 树 `testNumberFormat` 5/5、`testMessageFormat` 31/31，零 sanitizer 报告。

### 6.124 `java.lang.Character` 的九问与两个新方法（B167，2026-10-31）

来源：`harmony-tests/.../java/lang/CharacterTest.java`（76 个方法）里分类那一族：`test_getType`、`test_isDefined`、
`test_isMirrored`、`test_isIdentifierIgnorable`、`test_isJavaIdentifierStart`、`test_isJavaIdentifierPart`、
`test_isUnicodeIdentifierStart`、`test_isUnicodeIdentifierPart`、`test_isSpaceChar`。`testCharacter` 18 → **19 例**。

**做法**：取 39 个码点，覆盖控制字符、三个分隔符、标记、其它文字的数码、数字类（`Nl`：罗马数字 U+2160、表意数字 U+3007、
上标 U+00B2）、标题大小写的二合字母（U+01C4/01C5/01C6）、组合标记、代理项 U+D800、私用区、`U+FFFD`、非字符 `U+FFFF`
与 `U+10FFFF`、以及增补平面的 U+1D7D8 与 U+1F600；每一行的答案由本机 JDK 17 直接生成（`/tmp/como-probe/CH2.java` 打印成
C++ 表的形状），**不是抄输出、也不是手算**。九问逐行比对的结果：**除了下面那两个方法，全部一致**。

**B167：两个方法整个没有。** `isJavaIdentifierStart`/`isJavaIdentifierPart` 在 C++ 头文件、cdl、coclass 三处都不存在 ——
于是「这个名字能不能当标识符」问不出来。补的时候还发现一处坑：ICU 的 `u_isJavaIDStart` **把 Nl 排除在外**
（java 的 `isLetter` 把 `Nl` 算作字母），照搬 ICU 会让罗马数字 U+2160、表意数字 U+3007 答「不能开始」。所以两个方法
按 **java 的规则手写**（Start = 字母含 Nl | 连接标点 | 货币符号；Part = 前者 | 数字 | 组合标记与不占位标记 | 可忽略字符），
没有走 ICU 的那两个函数。

**判据与两轮改前对照**：`testCharacter` 18 → **19 例**；照搬 ICU 的版本在 U+2160/U+3007 上红；只补 Nl 而忘了货币符号时
`U+00A2`/`U+20AC` 红 —— 两轮都实际跑过。

**同一批里的另一件事**：`testFile` 17 → **18 例**（`WhatAPlaceSaysOfItselfWithoutTheDisk`：七种路径形状 × `toString`/
`getPath`/`hashCode`/`isAbsolute`/`getAbsolutePath`，`hashCode` 按 java 的 `path.hashCode() ^ 1234321` 逐值对照），
**没有抓到缺陷**。

### 6.123 `java.lang.System` 的静态成员：属性、环境与安全管理者（2026-10-31）

来源：`harmony-tests/.../java/lang/SystemTest.java`（`test_getProperty`、`test_getPropertyLjava_lang_StringLjava_lang_String`、
`testEnvUnmodifiable`、`test_getSecurityManager` 等）。`testSystem` 4 → **7 例**。真值取本机 JDK 17（`/tmp/como-probe/SYS.java`）。

**为什么以前够不到**：`ISystem` 上只有两个时钟（`GetCurrentTimeMillis`/`GetNanoTime`），而 C++ 的 `System` 上
早就有 `GetProperty`（两个重载）、`GetEnv`、`GetLineSeparator`、`GetOut`、`GetErr`、`GetSecurityManager` ——
一条 `.cdl` 声明都没有，库外的调用者与测试都够不到（与 `Thread` 那五个静态是同一类缺口）。
`ISystem.cdl` 的注释里其实写着「the rest of System (streams, properties, arraycopy, environment) lives in
its own contracts」，只是那些契约一直没写。

**这一批加的**：`libcore/cdl/como/core/SystemClass.cdl`（新）→ `SystemStatic::Class`，四个成员：
`GetProperty`（两个重载）、`GetEnv`、`GetLineSeparator`、`GetSecurityManager`；`CSystem` 增
`public SystemStatic::Class` 并用 `COMO_INTERFACE_IMPL_2(CSystem, Object, ISystem, Class)`，四个方法转发到
`System` 的同名静态。

**`GetOut`/`GetErr` 没有进来，记原因**：`IPrintStream` 在 `como::io` 模块里，而 `core.cdl` 先于 `io.cdl` 解析，
只能用文件级前置声明 `interface como::io::IPrintStream;`；可 `[out] IPrintStream&& out`（`&&` 出参）要求
类型**已完整声明**，前置声明只够 `[in] IPrintStream*`（`IStackTrace.cdl` 就是这么用的）。两条路都不通，
于是这两个方法留给「把 System 的 io 面单独放一个文件」那一批；`System.out`/`err` 目前仍可由 C++ 取到，
`PrintStream` 那一族用例也覆盖了它们的行为。

**顺带修的两处日志**：`System::CheckKey` 原来对空 key 打 `Logger::E`，`System::GetEnv` 对空名字也打 ——
都是预期中的边界条件，按项目规矩不该按 ERROR 输出。

**`CheckKey` 的一处语义修正**：原来是「空或空针都答 `E_ILLEGAL_ARGUMENT_EXCEPTION`」，而 java 分得很清：
`getProperty(null)` 是 `NullPointerException`、`getProperty("")` 是 `IllegalArgumentException`。改成两问两答。

**判据**（三条，都在 `testSystem`）：

- `WhatThePropertiesOfTheSystemSay`：`lineSeparator()` 是 `"\n"` 且等于 `getProperty("line.separator")`；
  `file.separator` 是 `/`、`path.separator` 是 `:`；不存在的属性答 null；带默认值的重载答默认值；
  `getProperty(null)` 与 `getProperty(null, def)` 答 `E_NULL_POINTER_EXCEPTION`（`0x80010102`）、
  空 key 答 `E_ILLEGAL_ARGUMENT_EXCEPTION`。
- `WhatTheEnvironmentOfTheSystemSays`：`getenv("PATH")` 等于进程的 `getenv("PATH")`；不存在的名字答 null；
  `getenv(null)` 答 NPE。
- `ASecurityManagerIsNotThereUnlessOneIsSet`：`getSecurityManager()` 答 null 且 `NOERROR`（java 也是 null）。

**一处如实记下的差别**：本运行时的属性表只有三个分隔符、`como.class.path`、`como.io.tmpdir`、`user.home`
（`HardcodedSystemProperties` 与 `SetDefaultChangeableProperties`），**没有** `java.version`、`os.name`、
`user.dir` 这些 java 一定有的名字 —— 用例没有把它们写成「应当存在」，而是把「`java.version` 答 null」钉住并
写在这里：要补就得真给出一份版本与平台信息，不能编。

**写用例时踩到的坑（记下来）**：`TheSystemClass()` 第一版在函数里建一个局部 `AutoPtr<ISystem>` 再返回
`SystemStatic::Class::Probe(...)` 的裸指针 —— 对象在函数返回时就被释放了，aubsan 立刻报
`heap-use-after-free`（在**用例**里，不在库里）。改成用函数级 `static AutoPtr` 持有。

### 6.122 `ToLowerCase` 的 130 秒：一个字符造一个 String（B166 结案，2026-10-31）

来源：aubsan 树的全套里 `test/bug_hunting/libcoreargs` 的三处 `did not answer at all` ——
`IClass::ForName`、`IClass::GetPrimitiveClass`、`ILocaleBuilder::SetLanguageTag`，输入都是 720000 个字符的文本。

**根因不在那三个方法里。** `String::ToLowerCase`/`ToUpperCase` 用 `AppendOneChar` 逐字符攒结果，
而 `AppendOneChar` 每次 `String::FromBytes`（新分配一个 1 字符的 String）再 `+=`；release 里这只是一份常数
（720000 字符 27 ms），aubsan 里同样一条路径要 **130484 ms** —— 于是那三个方法看起来「不答」。
`Class::FindPrimitiveKind` 又对**整个名字**做一次 `ToLowerCase()`，`ForName`/`GetPrimitiveClass` 就继承了这份代价。

**改法**：两个转换函数改成「一个 buffer 攒完再建一次 `String`」（`std::vector<Char>` + `String(Array<Char>)`），
特殊大小写（`ß` → `ss` 那类）往同一个 buffer 里追加，`changed` 的判断与「没变就返回自己」的语义不变，删掉 `AppendOneChar`。
`FindPrimitiveKind` 另加长度短路：内建类型名最长是 `boolean` 七个字符，长于八个的名字不可能是其中之一，
不必先造一份小写副本。

**判据（改前 → 改后，aubsan 树）**：

| 调用（720000 字符） | 改前 | 改后 |
|---|---|---|
| `String::ToLowerCase` | 130484 ms | **58 ms** |
| `IClass::ForName` | 130484 ms | **76 ms** |
| `IClass::GetPrimitiveClass` | 127647 ms | **0 ms** |
| `ILocaleBuilder::SetLanguageTag` | （被拖住） | 102 ms |

`test/bug_hunting/libcoreargs` 在 aubsan 树下**由红转绿**（1 test passed，无 FAULT 行）。

**语义没有动**：`testCString` 的 `WhatJavaAnswersOfEachCaseThatIsNotOneCharToOneChar`（特殊大小写表）、
`WhatJavaAnswersOfASigmaAtTheEndOfAWord`（词尾 sigma）、含 NUL 的文本那一族照旧全绿；另加
`ATextOfAHundredThousandCharactersIsMadeLowerAndUpperWhole`（100000 字符：不变的一个字都不改、两端与逐位都对），
`testCString` 20 → **21 例**。

**这一条留下的教训**：`String` 的逐字符 `+=` 在 release 里便宜到看不出来，只有 sanitizer 的常数把它放大成「不答」；
写核心字符串操作时按「一个 buffer 攒完再建一次」的方式写，别让每一次追加都造一个 String。

### 6.121 `Thread` 的五个静态成员：把接口补上，并让失败有人接着（2026-10-31）

来源：`harmony-tests/.../java/lang/ThreadTest.java` 的 `test_holdsLock`、`test_activeCount`、
`test_enumerate`、`test_dumpStack`、`test_setUncaughtExceptionHandler`、
`test_getUncaughtExceptionHandler`、`test_setDefaultUncaughtExceptionHandler`、
`test_getDefaultUncaughtExceptionHandler`。`testThreadCli` 15 → **20 例**。

**为什么以前够不到**：`HoldsLock`/`ActiveCount`/`Enumerate`/`DumpStack` 四个在 C++ 的 `Thread` 上
**早就有了**，但一条 `.cdl` 声明都没有 —— 库外的调用者（与测试）够不到，也从来没被问过。
`UncaughtExceptionHandler` 则整个不存在。

**这一批加的**：

- `libcore/cdl/como/core/ThreadClass.cdl`（新）：`ThreadStatic::Class`，六个成员 ——
  `HoldsLock`、`Enumerate`、`ActiveCount`、`DumpStack`、`SetDefaultUncaughtExceptionHandler`、
  `GetDefaultUncaughtExceptionHandler`。照项目既定的规矩（一个 coclass 一个 `Class` 接口，
  `@Involve interface como::core::IThread` 把它挂到 `CThread` 上）。
- `libcore/cdl/como/core/IUncaughtExceptionHandler.cdl`（新）：`UncaughtException([in] IThread* t,
  [in] ECode error)` —— java 交的是 `Throwable`，本库用 `ECode` 答失败，所以第二个参数是那个码。
- `IThread.cdl`：实例的 `SetUncaughtExceptionHandler`/`GetUncaughtExceptionHandler`。
- `Thread.h/.cpp`：`mUncaughtHandler`（每线程一个）+ `sDefaultUncaughtHandler`（静态、加锁）、
  `DispatchUncaughtException(ECode)`；`NativeThread.cpp` 里 `Run()` 的失败不再被丢掉，改成交给
  `DispatchUncaughtException` —— 有本线程的 handler 用本线程的，否则用默认的，都没有就按 java 的做法
  把栈写出来。原来那四个静态改成了 `ThreadStatic::Class` 的实例实现（同名静态删掉，避免与接口方法
  同名同参），`HoldsLock` 的运行时部分收成私有 `HoldsLockOf`。

**顺带修的**：`Thread::NativeHoldsLock` 里 `Logger::E("Thread", "%p is not an object.")` —— **格式串
有一个 `%p` 而没有参数**（打出来是垃圾），而且这是边界条件、不该按 ERROR 输出。改成判空与「不是对象」
都答 false（java 对空答 NPE，接口那一层已按 NPE 答）。

**判据**（五条，都在 `testThreadCli`）：`WhetherTheThreadThatAsksHoldsTheMonitorOfAnObject`
（没拿是假、拿了是真、放开又假、空针答 NPE）、`HowManyThreadsAreGoingAndWhichOnesTheyAre`
（≥1、起一个后台线程后 ≥2、`Enumerate` 找得到它、0 长的数组不写）、
`TheStackOfTheThreadThatAsksCanBeWrittenOut`、`WhatAThreadDoesWithAFailureOfItsWork`
（设/取、别的线程没有、**跑起来的线程失败时 handler 真被调用**，带着那个线程与那个码、置空后没有）、
`WhatEveryThreadDoesWithAFailureOfItsWork`（默认 handler 对没有自己 handler 的线程生效、
有自己 handler 的线程不会走默认、置空后回到没有）。

**代价（与 B157 同一条规矩）**：动了 `.cdl`，所以 `make libcore` 之后删掉每个测试目录的
`libcore.cpp` 与 `_cdlc_generated_all.*`，两棵树各整编一遍（约 25 分钟）。另外踩到一个老坑的变体：
`bin/target/<配置>/inc/como/core/Thread.h` 是 COPY 的副本，`make libcore` 失败时它不会刷新，
于是 `_como_core_CThread.cpp` 一直按旧头文件说「CThread 是抽象类」；`make deploy_libcore_core_headers`
跑一次就好了。

### 6.120 `Thread` 的栈与上下文类加载器：问错了线程（B165，2026-10-31）

来源：`harmony-tests/.../java/lang/ThreadTest.java`（38 个方法）里 `test_getStackTrace`、
`test_getContextClassLoader`、`test_setContextClassLoader`、`test_countStackFrames` 四条。
`testThreadCli` 13 → **15 例**。

**B165：`getStackTrace()` 问哪个线程都答调用者的栈。** 实现里 `this` 从头到尾没用过：直接
`CStackTrace::New()` 抓当前线程的帧。于是没启动过的线程交回调用者的帧（java 是**空数组**）、
结束了的线程同样、问另一个正在跑的线程交回的也是**调用者**的帧 —— 一个关于别的线程的问题被答成了
关于自己的。改法分两层：未存活答空数组；不是调用者答空数组（本运行时的栈走不了别的线程）。

**仍与 java 不同、如实记着**：另一个**存活**线程的栈，java 答它自己的帧，本库答空数组。要真答出来
得给运行时加「暂停别的线程并走它的栈」的本地能力（java 靠 `Thread.suspend`/信号），不在这一批。

**上下文类加载器**：这一族此前一条都没问过。按 java 的语义补上 —— **新线程继承创建者的**
（`new Thread()` 继承），**设置只影响自己**，可以置空，置空不影响别人。写第一版用例时把「各线程
互不影响」写成了「刚创建的线程不该有同一个 loader」，被 java 的继承语义否掉，改成「创建者在改之前
创建的子线程持有它继承的那一个」——这是这一批唯一一条「用例先写错」的记录。

**`CountStackFrames`**：java 与 Android 都抛 `UnsupportedOperationException`（已废弃），本库按
`IThread.cdl` 的契约答「`GetStackTrace` 的长度」；harmony 的 `test_countStackFrames` 也只要求
「不抛」。用例钉的是「两者相等」，并把 java/Android 的差别写在注释里。

### 6.119 `java.util.regex` 的一族：`toString`、组号、替换串（B164，2026-10-31）

来源：`harmony-tests/.../java/util/regex/MatcherTest.java`（42 个方法）与 `PatternTest`；
真值取本机 JDK 17（`/tmp/como-probe/RE.java`、`RE2..4.java`）。`testRegex` 48 → **54 例**，
`testTimeZone` 13 → **14 例**。

**补上的三类判据**（此前一条都没有）：

1. **18 行模式对照表**：量词（`a+?`、`a++`、`a{2,}`、`a{0,2}`）、组（`(a|b)+` 的最后一个捕获、
   `((a)(b))` 的三层、`(?:a)(b)`）、环视（`(?=(a|b)c)`、`(?<=a)b`、`a(?!b)`、`(?<!a)b`）、
   行内旗标 `(?i)`、字符类 `[a-z&&[^bc]]`、`\p{Lu}`/`\p{IsGreek}`/`\p{InBasic_Latin}`。
   **全部与 JDK 17 相同。**
2. **`$` 与 `^` 在多行开与不开时的意思**（`testSEOLsymbols`/`testFindDollar`）。
3. **`quoteReplacement` 与替换串里的 `$`/`\`**（`testQuoteReplacement`、`testAppendSlashes`）、
   **`toString`**（`testToString`）、**组号越界**（`testGroupint`）。

**修掉的（B164，四处）**：

- `Matcher::ToString` 与 `SimpleTimeZone::ToString` 里 `sb->Append("[pattern=")` 传的是**字面量**，
  `IStringBuilder` 的 `Append(Boolean)` 重载赢了 —— 输出成了 `…Matchertruea+b …`、
  `CSimpleTimeZonetrueTest/Zone,…`。18 处全部包成 `String(...)`。
- `Matcher::Group(Integer)` 不检查组号，`group(1)` 在没有组的匹配上**越界读** `mMatchOffsets`。
- `AppendEvaluated` 三处：`$` 停在末尾被当成没写（java IAE）、结尾的 `\` 答越界码并打 ERROR
  日志（java IAE）、`$12` 只读一位（java 读「还成组号的最长数字」，`$12` 在只有一个组时是
  组 1 加一个字面 `2`）。整体按 java 的读法重写，去掉两处 `Logger::E`。

**改前对照**：`SimpleTimeZone` 那条把 `String("[id=")` 换回字面量 → 红（输出 `CSimpleTimeZonetrueTest/Zone,…`）；
`$` 停在末尾那条改前绿（现在红）。**一处如实记下**：组号越界的变异是**绿的** —— 越界读出来的字节碰巧让
`Substring` 自己拒了，答案相同但那是巧合；守卫的意义是「读都不读越界的位置」。

**一处工具坑（写用例时踩到两次）**：C++ 的 `\x` 转义是贪心的，`"a\xce\xb1b"` 里的 `\xb1b` 是**一个**
码点（0xB1B），不是 `\xb1` 加 `b` —— 要写成 `"a\xce\xb1" "b"`。

### 6.118 `Locale.Builder` 的拒绝：31 行逐条（没有抓到缺陷）与 17 处边界错误日志（2026-10-31）

来源：`luni/src/test/java/libcore/java/util/LocaleTest.java` 里 `Locale.Builder` 那一族（Android 自己的
测试，不是 harmony）；真值另取本机 JDK 17（`/tmp/como-probe/LB.java`）。`testLocaleBuilder` 8 → **10 例**。

**这一族此前只有「顺利构建」的用例，一条拒绝都没有**：`SetLanguage`/`SetScript`/`SetRegion`/
`SetVariant`/`SetLanguageTag` 的拒绝路径完全没问过。这一批按 BCP 47 的形状写了 31 行：

- 语言：两个或三个字母，或四到八个（`""`/`en`/`EN`/`abc`/`abcd` 收；`a`/`e1` 拒）；
- 文字（script）：四个字母（`""`/`Latn` 收；`Lat`/`Latin1`/`1234` 拒）；
- 地区：两个字母或三个数字（`""`/`US` 收；`U`/`USA`/`12`/`1`/`ZZZ` 拒）；
- 变体：五到八个字符，或四个以数字开头（`""`/`POSIX`/`1234` 收；`POSIX!`/`A`/`vari` 拒）；
- 整个标签：`en-US`/`zh-Hant-TW`/`en-US-x-foo` 收；`""`/`en_US`/`en-` 拒。

**结果：31 行全部与 JDK 17 相同，没有抓到缺陷。** 另加一条「给了三个部分建出来的 locale，以及
`Clear()` 之后建出来的是空的」—— 那是 java 的 `clear()` 语义。

**顺带清掉 17 处边界错误日志**：`InternalLocaleBuilder` 的每条拒绝路径上都有一句
`Logger::E("InternalLocaleBuilder", "Ill-formed …")`。这些是**预期中的边界条件**，按本项目的规矩不该
按 ERROR 输出（用户要求里也明写「预期中的边界条件不应作为错误日志输出」）。把这 17 句去掉之后，
新用例跑完的日志里 `InternalLocaleBuilder` **0 行**（改前 13 行）。行为不变：10/10 照旧。

### 6.117 `DecimalFormatSymbols`：国际货币代码不只是个字符串（B163，2026-10-31）

来源：`harmony-tests/.../java/text/DecimalFormatSymbolsTest.java`（37 个方法）里
`test_setInternationalCurrencySymbol`、`test_getCurrency`、`test_setCurrency` 三族。
`testDecimalFormatSymbols` 7 → **8 例**。

java 的 `setInternationalCurrencySymbol(code)` 做三件事：记下代码、按代码解析出 `Currency`
（解析不出就**答 null**，不抛）、解析出来时把货币符号换成那个货币在本地化下的符号。本库只做了第一件，
于是 `setInternationalCurrencySymbol("EUR")` 之后 `getCurrency()` 仍答 USD，
`setInternationalCurrencySymbol("XYZ")`（不存在的代码）之后仍答着 USD —— 问出来的货币与代码互相矛盾。

改法：按代码走 `Currency::GetInstance`（B158 之后它已经只认真的货币代码），解析到就更新
`mCurrency` 并更新货币符号。判据见 §6.111 那一族之外的这一条：US 的初始代码与货币、`"EUR"` 之后
货币与符号都变、`"XYZ"` 与 `"bogus"` 之后没有货币、`SetCurrency(nullptr)` 被拒（java NPE）。
改前对照：把实现换回只存文本，四行红。

**顺带说明**：`setZeroDigit('a')`、`setCurrencySymbol(null)`、`setInternationalCurrencySymbol(null)`
在 **JDK 17** 里都不抛（harmony 的老期望是 `IllegalArgumentException`），所以这三条没有写成「应当被拒」。

### 6.116 锁上的同一个毛病（B162）：带超时的问不该占走等待者的号（2026-10-31）

来源：`jsr166-tests/.../jsr166/ReentrantLockTest.java` 与 `ReentrantReadWriteLockTest.java` 的
`testFairness` 一族。`testReentrantLock` 20 → **21 例**，`testReadWriteLock` 19 → **20 例**。

B159（`Semaphore`）与 B160（`BlockingQueue`）修完之后，把同一段代码在树里搜了一遍
（`serving <= ticket` / `serving = ticket + 1`），又找到两处：`ReentrantLock::Take` 的收尾与
`ReentrantReadWriteLock::Take` 的收尾。两处都是

    if (mFair && mServing <= ticket) { mServing = ticket + 1; }

于是公平锁上**任何**一次取用 —— 包括带超时运行完的那次、被中断的那次 —— 退出时都把 `mServing`
推到自己号之后，排在前面的等待者永远轮不到：持锁线程放开之后，等的线程不会被唤到。

**注意 `tryLock()`（不带时间）不在其中**：它自己走 `mMutex.try_lock()` 与 owner 判断，不领号，
按 java 的 javadoc 本就该插队 —— 用例里两半都问，只有带超时的那一半抓到缺陷。

**第一版改错了一处**：把 `LeaveQueue(ticket)` 连同上那两行一起替换掉了，`testReadWriteLock`
立刻三条红（`WhatIsCountedForTheThreadThatAsks`、`AReaderDoesNotGoAheadOfAWriterThatIsWaiting`、
`WhatJavaAnswersToEachOfTheseQuestions`）—— **出队与推进位次是两件事**，前者删不得。改回来之后
20/20。这条记下来：替换一段收尾代码时，先看清它前后各自在做什么。

**判据**：`ARefusedAskDoesNotTakeTheTurnOfAThreadThatWaits`（`ReentrantLock`，两半：不带等待的
`tryLock` 与带 50ms 超时的 `tryLock`）、`ATimedAskThatRunsOutDoesNotTakeTheTurnOfAWriterThatWaits`
（`ReentrantReadWriteLock` 的写锁）。**改前对照**：`ReentrantLock` 那一半改前红（等待者 `Join` 超时）；
`ReentrantReadWriteLock` 用变异验过 —— 换回旧写法后用例**挂住**（300 秒超时），不只是红。

### 6.115 有界队列的公平位次，与 `addAllAbsent` 交出副本的那一步（2026-10-31）

来源：`jsr166-tests/.../jsr166/ArrayBlockingQueueTest.java`（49 个方法）与
`CopyOnWriteArrayListTest.java`。`testArrayBlockingQueue` 11 → **12 例**（`testCopyOnWrite` 的批量那一例是
上一批加的，这一批里它抓到了一个真竞争）。

**B160：公平队列的位次被「一次没成的问」占走。** `CArrayBlockingQueue` 与 `CLinkedBlockingQueue`
共用 `BlockingQueue`（`.h` 的注释就是这么写的），它用两套号子：放入一套、取出各一套，
`CanPutIn`/`CanTakeOut` 在公平时要 `serving == ticket`。问题是**每一次**取用/放入都领号，
包括 `nanos == 0` 的 `offer`/`poll`（立刻 `break` 出来）、超时的那次、被中断的那次 ——
而 `Advance` 是 `if (serving <= ticket) serving = ticket + 1;`，于是这些「来了就走」的调用
把 `serving` 推到自己号之后，**排在前面的等待者的号永远轮不到**，之后 `take`/`put` 让出的
房间或元素也唤不醒它。和 `Semaphore` 那一处（B159）是同一个毛病的两个实现。
改法也同形：`Leave(serving, ticket, departed)` —— 轮到自己才推进并跳过已走的号，
排在后头的把自己的号记进 `mPutDeparted`/`mTakeDeparted`。

判据：`ARefusedAskDoesNotTakeTheTurnOfAThreadThatWaits`，两半（放入侧与取出侧）都带 5 秒的
`Join` 上限；改前两半都红（等待者 `Join` 超时、队列里剩下的不是它的元素）。

**B161：`addAllAbsent` 交出副本的那一步在锁外。** `TakeTheCopy` 的注释已经写明「锁由调用方持有：
复制与交出必须是同一步」，而 `AddAllAbsent` 是**唯一**一个把它放在锁块外面的调用者（其余十二处都在
锁内）。两个线程同时对同一个元素 `addAllAbsent` 时两边都答「放进 1 个」，其中一份改动被覆盖；
元素不同时就是真丢数据。

这个缺陷是**满负载的全套跑出来的**：用例单独跑是绿的（窗口太窄），在 24 路并行的整套里红了一次
（答数之和 = 2）。改法：把交出副本移进锁块。改后连跑 15 遍全绿、全套 0 failed。

这一批也把「先用例、后改代码」的顺序走了一遍：B160 是先红后改；B161 是先有用例、后由整套的并行
把它逼红，再改。

### 6.114 `Semaphore` 的公平：谁先来、谁能插队、谁走了不占位（2026-10-31）

来源：`jsr166-tests/.../jsr166/SemaphoreTest.java` 的 `testFairLocksFifo` 与它那一族
（整个类 88 个方法，其中一半是 `_fair` 变体）。`testSemaphore` 15 → **18 例**。

`Semaphore` 这一族此前已经迁得很全（构造、`tryAcquire` 与它的超时、六种可中断/不可中断的等待、
队列计数、`drainPermits`、`release(n)`、同线程与跨线程的取还、公平的先来后到），这一批补的是
jsr166 那一族里**两条比「先来后到」更细的规矩**，两条都是先写出失败的用例再改代码：

1. **「不等待的 `tryAcquire()` 不认公平」**（java 的 `Semaphore` javadoc 原话：*untimed
   `tryAcquire()` invocations do not honor fairness settings*）。公平的信号量上，一个线程正等着
   三个、只有一个在手上时，另一个线程的 `tryAcquire()` **应当把它拿走**（插队），
   而 `tryAcquire(permits, 0, 单位)` 与 `tryAcquire(permits, 超时, 单位)` **不应当**。
   改前：这一边把两种都按「排队」处理，插队的那个被拒 —— 手上明明有一个却答「没有」。
2. **「一个没成的问，不能把等着的线程的位次占走」**。公平的那一套是用号子（票）实现的：
   进来先领号、`mServing` 指着当前该谁。改前**任何**一次取用（包括注定失败的那次）都会领号并在
   退出时把 `mServing` 推到自己的号之后 —— 于是排在它前面的等待者永远等不到自己的号，
   **释放许可也唤不醒它**。这是这一批抓到的真缺陷（改前新用例在这里挂住，20 秒超时后红）。

**改法**（`Semaphore::Take` 与 `CanTake`）：取用分两种 —— 排队的那种领号、按号服务；插队的那种
（两个 untimed `tryAcquire`）**不领号、也不动 `mServing`**，只在「手上有这么多许可」时取走。
离队时按位置处理：轮到自己就把号推进一格，排在后头就把自己的号记进 `mDeparted`，
`SkipDepartedTickets()` 在推进时把已经走了的号跳过 —— 这样既不会替一个已经走了的线程保留位次，
也不会占走前面那位的位置。

**`toString`（jsr166 的 `testToString`）**：`Semaphore` 原来没有自己的 `ToString`，问出来的是
`Object[0x…], Class[…CLSemaphore]`；java 是 `super.toString() + "[Permits = n]"`。补上之后
（`Object::ToString` 取名、再接 `[Permits = n]`，负数照写），这一族也一并钉住。

**判据**：`testSemaphore` 15 → **18 例**
（`AFairOneLetsAnUntimedAskInAheadOfAWaiter`、`AFairOneKeepsTheTurnOfAWaiterThroughAnAskThatFails`，
都带 20 秒的 `Join` 上限，所以实现退化成挂住时用例是红而不是把测试进程挂死）。
**改前对照**：两条用例都在改前跑过并红了（第一条 `TryAcquire` 答 false 且许可仍是 1；
第二条释放两个之后等待者始终拿不到，`Join` 超时）。

### 6.113 `CharsetTest` 的 mock 族：测试侧派生一个 `Charset`，十二条问得出来了（2026-10-31）

来源：`harmony-tests/.../java/nio/charset/CharsetTest.java` 里那 12 个「自己造 Charset 子类」的方法
（`testConstructor_*` 七个、`testAliases_*` 两个、`testCanEncode`、`testIsRegistered`、
`testDisplayName_Locale_Null`、`testEncode_String_NullEncoder`、`testDecode_NullDecoder`、
`testEquals_Null`、`testEquals_NonCharsetObject`、`testCompareTo_Null`）。`testCharset` 19 → **24 例**。

**为什么以前没有**：本库的六个必备字符集顶不了这几条 —— 它们的名字与别名来自 ICU、编解码器总能
建出来，而这几条问的是「名字与别名由自己说了算、编解码器可能没有」的那种字符集。java 的测试
派生 `MockCharset`；这一批在测试侧做同一件事：`class MockCharset : public Charset`，实现
`Charset` 留给人填的三件（`NewDecoder`、`NewEncoder`、`Contains`），构造器转发到
`Charset::Constructor(name, aliases)`。为此把 `Charset.h` 与它包含的 `StandardCharsets.h`
补进部署清单（`Charset.h` 是 `COM_PUBLIC`，此前只在源码树里，测试进程拿不到）。

**这一族把什么钉住了**（都是 java 的契约，逐条对过 JDK 17 / harmony）：

- 名字与显示名就是构造时给的那个；`displayName(null)` 不改答案（java 也不抛）；
- 别名是**集合**：七个里给重了的去重成四个，且**不含规范名**（除非调用方自己把它写进别名表）；
- 拿到的别名集合**不能被改**（java `UnsupportedOperationException`，这里 `Clear` 答失败且大小不变）；
- 名字不是字符集名字（空串、`-123`、`1%%23`、`a b`、非 ASCII）就拒；别名里任何一个不合法也拒；
- 没有编解码器时 `encode(String)` / `decode(ByteBuffer)` 答 `E_NULL_POINTER_EXCEPTION`
  （java 在这两处是 NPE）；
- `equals(null)` 与 `equals(非字符集)` 答假，`compareTo(null)` 答 NPE、两个同名的是同一个。

**两处「拒绝的种类」与 java 不同、如实记着**：`Charset::Constructor(null)` 在 java 是
`NullPointerException`、这里是 `E_ILLEGAL_CHARSET_NAME_EXCEPTION`（本库对「名字不是名字」只有一种
拒绝码）；别名数组里出现 null 元素同样。要用例区分两者就得给构造器加错误码通道。

**顺带修的一处**：`Charset::CompareTo(nullptr)` 原来答 `E_ILLEGAL_ARGUMENT_EXCEPTION`，而 java 是
NPE、本库别处（`CInteger::CompareTo`）也是 NPE —— 改成空针答 `E_NULL_POINTER_EXCEPTION`。

### 6.112 `java.nio.CharBuffer.read(CharBuffer)`：把够不到的方法补进接口，四问四答（2026-10-31）

来源：`harmony-tests/.../java/nio/CharBufferTest.java` 的 `testReadLCharBuffer` 一族
（java 里 `read` 只有 `CharBuffer` 有，别的 typed buffer 没有）。`testTypedBuffers` 20 → **21 例**。

**这一批动的是 `.cdl`**：`Read` 原本只有 C++ 类上有（`ECode Read(ICharBuffer*, Integer&)`），
`ICharBuffer.cdl` 里没有它，于是**库外一个调用者也够不到**（与 B124 那类空壳一样）。
把它补进接口要付的代价是固定的那一套：`make libcore`（重生成元数据与头）→
`find $OUT_PATH/test -name libcore.cpp -delete`（连带 `_cdlc_generated_all.{h,cpp}`）→
整树重编；release 与 aubsan 两棵树各做一遍（共约 25 分钟）。契约写在 cdl 的注释里：

- 装得下多少交多少，源前移交出去的那些；源空了答 −1；
- 目标是只读缓冲答 `E_READ_ONLY_BUFFER_EXCEPTION`（java `ReadOnlyBufferException`），**源不动**；
- 目标是自己答 `E_ILLEGAL_ARGUMENT_EXCEPTION`（java IAE）；
- 目标不在答 `E_NULL_POINTER_EXCEPTION`（java NPE）。

**改前的样子**：`Read` 把 `target->Put(this)` 的回答丢掉，只读目标那一问照答「读了 n 个」而一个也
没到；空针那一问**段错误**（`IBuffer::Probe(target)->Remaining(...)` 直接读空针）。

**改前对照**：把 `Put` 的回答丢掉 → 只读那一行红（答 0 而不是 `E_READ_ONLY_BUFFER_EXCEPTION`，
即 `0x8001030a`）；摘掉空判 → **rc=139**。**读到自己那一条变异是绿的** —— `CharBuffer::Put`
自己也拒 `src == this`，所以那句早退是「先拒、别动 limit」，不是唯一防线，用例照旧把它钉住
（行为正确，只是不是靠它才正确）。

**一处行为没有变、也写进用例**：源已经空了再问，答 −1 且不读（java 的 `read` 在
`remaining() == 0` 时答 −1）。

### 6.111 `java.util.Currency`：14 个方法的测试类，与三处「该拒的没拒、该判的没判」（2026-10-31）

来源：`harmony-tests/src/test/java/org/apache/harmony/tests/java/util/CurrencyTest.java`
（`public void test*` 共 **14** 个）。新建目录 `test/libcore/como/util/currency`，
目标 `testCurrency`，**5 例**。真值取自本机 JDK 17（`/tmp/como-probe/CUR.java`、`CUR2.java`）。

**迁过来的（按 java 方法名）**：`test_getInstanceLjava_lang_String`、
`test_getInstanceLjava_util_Locale`、`test_getInstance_illegal_currency_code`、`test_getSymbol`、
`test_getSymbolLjava_util_Locale`、`test_getSymbol_38622`、`test_getDisplayName_locale_us`、
`test_getDisplayName_locale_de`、`test_getDisplayName_null`、`test_getDefaultFractionDigits`、
`test_getNumericCode`、`testGetAvailableCurrencies`、`test_nullLocales`。

**没有迁的两条**：`test_getSymbol_fallback`、`test_getDisplayName_noLocaleArgument`/
`test_getSymbol_noLocaleArgument` 这三条依赖 `Locale.setDefault(Locale.US)` 这类**改全局默认**
（用例之间会互相影响），本库有 `Locale::SetDefault` 但测试进程里改默认值会让同批其它用例
（`DecimalFormatSymbols`、`Calendar`）的结果跟着变；`testSerialization` 要 Java 的序列化，
本库的 `ISerializable` 是另一个契约，不适用。

**符号与名称的「多解」写法**：CLDR 数据各版本不同（harmony 自己就写着「java 是 `\uffe5`、
Android 是 `\u00a5`」），所以符号那一例按 harmony 的老办法写成「允许几种形状」的表
（`{ "$" }`、`{ "€", "EUR" }`、`{ "¥", "￥", "JPY" }` 等），而**名称**只断言「含 `US` 与
`Dollar`」以及「两个 locale 的名称不同」—— 不断言 CLDR 的具体措辞。

**修掉的三处（都有改前对照）**：

1. **`GetInstance(String)` 什么码都收**（并入 known-issues **B158**）。java 只认「三个大写字母
   且在 ISO 4217 表里」（`XXX` 这个「无货币」的码也算），`""`、`"bogus"`、`"usd"`、`"US"`、
   `"AAA"`、`"XYZ"` 全部答 `IllegalArgumentException`；本库原来的 `GetInstance` 直接
   `new Currency(code)`，于是 `getInstance("bogus")` 交回一个「名叫 bogus 的货币」，后面每一问
   再去 ICU 问 bogus 拿默认值。改：先判形状（3 个 `A`–`Z`）再判表（`ICU::IsKnownCurrency`，
   表由 `ucurr_openISOCurrencies` 读一次缓存下来，`XXX` 单独放行），不合格答 nullptr。
   **改前对照**：把检查摘掉，`ACodeThatIsNotOneIsNoCurrency` **11 行红**。
2. **`GetInstance(ILocale*)` 不判空 → 段错误**。`locale->GetCountry(...)` 第一句就解引用；
   java 是 NPE。**改前对照：用例一跑到这一句进程就没了（rc=139）**。
3. **`GetDisplayName(ILocale*)` 不判空 → 段错误**。它把空针交给 `ICU::GetCurrencyDisplayName`，
   那边取语言标签时解引用。java 是 NPE。**改前对照：同样 rc=139**。

另外清掉两处 `Logger::E`（`GetSymbol(空针)` 与 `GetInstance` 里 ICU 查不到货币那一条）——
都是边界条件，已经用返回值答了，不该再报 ERROR。

**一处仍然与 java 不同、记档的**：国家码本身不合法时（`Locale("", "ZR")` 这类退役码），
java 抛 `IllegalArgumentException` 而本库答 nullptr；「这个国家没有货币」（`Locale("", "AQ")`）
java 答 null —— 两种回答在本库的 `GetInstance(ILocale*)`（返回 `AutoPtr`、没有错误码通道）里
是同一个 nullptr。要分开得给它加错误码通道，属于接口改动，记在 B158 里没有动。

### 6.110 编解码器的分步接口：先把「造一个字符缓冲」补出来，再问状态机（2026-10-30）

来源：`harmony-tests/.../java/nio/charset/CharsetDecoderTest.java`（28 个方法）与
`CharsetEncoderTest.java`（29 个方法）。这两个类在 Android 那边是**抽象基类**，
每个具体子类（`UTFCharsetDecoderTest`、`ISOCharsetDecoderTest` 等）只交出「哪个字符集」
与「一段样例字节」，问题本身一样；这里按 `UTF-8` 那一个子类问。新建目录
`test/libcore/como/io/charset/coder`，目标 `testCharsetCoder`，**18 例**。

**先补的一层：`CharBufferFactory`（`libcore/inc/como/io/CharBufferFactory.h`）**。
分步的 `Decode(bb, cb, endOfInput, result)` / `Encode(cb, bb, endOfInput, result)` /
`Flush` 都要**调用方自己带来**输出缓冲，而 `CharBuffer` 这个类虽然 `COM_PUBLIC`，它的头
并没有部署到 `inc/`，测试侧一个字符缓冲也造不出来 —— 也就是说这一整族方法从库外
**问不到**（`CharsetDecoderTest` 那 28 个方法此前一个都迁不了，原因就在这里）。补法与
`ByteBufferFactory` 一致：一个只做转发的工厂（`Allocate` 与四个 `Wrap`），头文件进 `COPY`。

**迁过来的（14 条 java 方法名）**：`testDefaultValues`、`testOnMalformedInput`、
`testOnUnmappableCharacter`、`testReplaceWith`、`testDecodeByteBuffer`、
`testDecodeByteBufferException`（畸形输入那一半）、`testDecodeByteBufferCharBuffer`（含
`testDecodeByteBufferCharBufferReadOnly` 的那一问）、`testFlush`、`testFlushIllegalState`、
`testResetIllegalState`、`testDecodeFacadeIllegalState`、`testDecodeTrueIllegalState`、
`testDecodeFalseIllegalState`、`testEncodeCharBuffer`、`testEncodeCharBufferByteBufferboolean`、
`testEncodeFacadeIllegalState`、`testEncodeTrueIllegalState`、`testEncodeFalseIllegalState`、
`testFlushAfterConstructing`、`testSimpleDefaultValue`/`testDefaultValue`、`testReplacement`、
`test_isLegalReplacement_*` 四个。

**没迁的**：`testCharsetDecoder`/`testCharsetEncoderCharsetfloatfloat*` 与所有 `testImpl*`
（要自己派生 `CharsetDecoder`/`CharsetEncoder` 并实现 `DecodeLoop`/`EncodeLoop`，那是
mock 的地基，不是改断言能解决的）；`testDecodeCharBufferByteBuffer*Exception` 那八个
（要造只读输出缓冲与「半个字符」的输入，属于字符集映射本身，留给各字符集自己那一批）。

**修掉的两处（都有改前对照）**：

1. **分步入口不判空 —— 直接段错误**（并入 known-issues **B139**）。`Decode(bb, cb, eoi, r)`、
   `Flush(cb, r)`、`Encode(cb, bb, eoi, r)`、`Encode` 的 `Flush(bb, r)` 一进门就把缓冲交给
   ICU，`nullptr` 照读；java 在这四处都是 `NullPointerException`。**改前对照：新用例第一条
   `Decode(nullptr, ...)` 就把进程带走（rc=139，没有汇总行）**；补上四句之后 13/13。
2. **`CharsetEncoder::IsLegalReplacement(null)` 答「合法」**：空数组与不缺字节的序列都是合法的
   （JDK 17 实测 `isLegalReplacement(new byte[0])` 与 `{'a','b'}` 都答 true，与 harmony 那条
   注释里说的「UTF-8 在 RI 上抛异常」不同，真值按 JDK 取），但**「不是数组」在 java 是 NPE**，
   这一边 `ByteBuffer::Wrap` 把它当成一个空序列、答 true。改成先判 `IsNull()`。

**顺带清掉的一族日志**：`CharsetDecoder`/`CharsetEncoder`/`CoderResult` 里十五处「参数不合法」
的 `Logger::E`（空 action、空 replacement、替换串过长、非正的 average/max、非正的长度）——
这些都已经用错误码答了，是边界条件而不是错误，按项目里那条规矩不该再报 ERROR。

**两处「与桌面 JDK 不同、但与 Android 相同」的数**（写进用例注释，免得后来人当缺陷改）：
`UTF-8` 解码器的 `averageCharsPerByte`/`maxCharsPerByte` 是 **1/3 与 2**（Android 的
`CharsetDecoderICU` 用 ICU 报的平均值与常量 `MAX_CHARS_PER_BYTE = 2`），JDK 的是 1 与 1；
编码器的 `maxBytesPerChar` 是 **3**（JDK 也是 3、`averageBytesPerChar` 是 1.1，ICU 不同一点）。


**同一批的后半：各字符集自己的样例（后 5 例里的 4 例）**。`CharsetDecoderTest` 的每个具体子类
只交出「一段字节 + 它该解成的文本」，把这四段搬过来正好把映射本身也钉住：

- `UTFCharsetDecoderTest`/`UTF8CharsetDecoderTest` 的样例 —— `" buffer "` + `"Маcюля"` + `" "` +
  `U+611B`，解码与编码两个方向都对上（`2062756666657220d09cd0b0d181d18ed0bbd18f20e6849b`）。
- 同一个样例前面加一个 `0xD8`（那边叫 `getMalformedByteBuffer`）：**REPORT 答畸形、IGNORE 跳过它、
  REPLACE 写一个 U+FFFD**。注意「便利解码」`Charset::Decode` 进门就把两个动作设成 REPLACE，
  所以问 REPORT 必须自己 `NewDecoder` 再 `Decode(bb, cb)`，否则永远看不到错误（这一条害我先红了一轮）。
- 两个单字节字符集把 **0x00–0xFF 全部 256 个字节**过一遍：ISO-8859-1 每个字节答 `U+00xx`，
  US-ASCII 把 0x7F 以下原样交出、0x80 以上按 REPLACE 各答一个 U+FFFD、按 REPORT 在第一个
  0x80 上答畸形。
- `UTF-16` / `UTF-16BE` / `UTF-16LE` / `x-UTF-16LE-BOM` 四个做**往返**：编码器写出去的
  字节用同一个字符集的解码器读回来还是那段文本（含四字节的 CJK 与两字节的西里尔字母）。

**一处测出来又修好的缺口（B144）**：**基本平面以外的字符过不了 ICU 这一层** —— 实测
`decode("f09d849e")`（U+1D11E）交出两个**落单的代理**（装着它们的 `CharBuffer` 连 `ToString()`
都是空串），`encode(U+1D11E)` 只写出 `ed849e`（把码点截成低 16 位）。根因是
`NativeConverter::Decode/Encode` 按 **UTF-16 码元**记账、而本库的 `Char` 是**码点**，换算是
「一个 `Char` ↔ 一个码元」。改法四处：解码缓冲按 `2*room` 个码元开再合并代理对、按码点交出码点数；
编码反向拆对并把交回的偏移换算回码点；装不下的码点放进 `CharsetDecoderICU` 的 `pending`
（下一次先交出去，与 java 的 `CharsetDecoderICU` 同一做法）；便利解码循环即使在字节读完时也再走一步。
判据 `ACodePointAboveThePlaneIsOneChar`（解出一个码点、编回四字节、三个连在一起用一次只装一个
字符的缓冲分三步走完）。**两条既有期望跟着改（已披露）**：`inputstreamreader` 的 `kExpected`
原先把 U+1F600 写成两个代理，`SteppingThroughADecode…` 里「装不下的留在输入里」改成
「留在解码器里」。

**变异 5 组全红**（`/tmp/como-probe/mut_coder.py`，把四处空检查与 `IsLegalReplacement` 的空检查
各摘一句）：`decode-step` 与 `encode-step` 两组是 **SIGSEGV（rc=139）**，`encode-flush`、
`legal-replacement`、`decode-flush` 三组是断言红。第一版 `decode-flush` 是绿的 —— 因为用例里
从没拿 `nullptr` 去 flush 过解码器，补了一句才转红（**变异不转红先看那一问写过没有**）。

### 6.109 `java.util.Observable`：剩下的三个问题与一处「问字段而不问问题」（2026-10-30）

来源：`harmony-tests/.../java/util/ObservableTest.java`（`public void test*` 共 **10** 个）。
`testObservable` 3 → **5 例**。

原有的三例（`TestAddAndDeleteObserver`、`TestNotifyObservers` 与那张 15 行的
`WhatJavaAnswersToEachOfTheseTellings`）已经覆盖了构造、增删、计数、通知的次序
（**倒序**，与 java 相同）、通知后清标志、自身删除与中途加入。这一批补的是它没问到的三处：

1. **`test_observableWithOverridenHasChanged`（http://b/28797950）** —— 这一条不是补充，
   是一条**真缺陷**：Android 的 `Observable.notifyObservers` 写的是 `if (!hasChanged()) return;`
   （源码里带 `// Android-changed` 注），为的是「重写了 `hasChanged()` 的子类也照它的答案走」；
   本库读的是字段 `mChanged`，于是这样一个子类一次通知也收不到。改法就是把那一句换成
   `HasChanged(changed)`（那把锁可重入），清标志那一步同样走 `ClearChanged()`。
   **改前对照**：换回 `mChanged`，新用例 `AnObservableThatAnswersItChangedIsNotified` 当场红三处
   （`mCount` 0、`mObservable` NULL、第二次仍是 0）。
2. **`test_addObserverLjava_util_Observer` 的空针那一半** —— java 答 `NullPointerException`，
   本库答 `E_NULL_POINTER_EXCEPTION` 并把观察者集合一个不动；顺带把那条 `Logger::E`
   去掉（调用方递了个空针是边界条件，已经用错误码答了，不该再报一条 ERROR 日志）。
3. **`test_deleteObserverLjava_util_Observer` 的空针那一半** —— `deleteObserver(null)`
   是「删一个不在那里的」，答 `NOERROR` 且计数不变。

**没有迁移的两条**（`test_Constructor`、`test_countObservers`、`test_deleteObservers`、
`test_hasChanged`、`test_clearChanged`、`test_notifyObserversLjava_lang_Object` 这几条其实都在
上面那三例里问过了，只是没有一条一个用例地对齐）：`Observable` 的
`setChanged()`/`clearChanged()` 在 java 里是 **protected**，本库在 C++ 侧也是 protected，
用例靠派生 `TestObservable`/`ToldObservable` 调它们 —— 与 java 的 `TestObservable` 同一做法，
所以这一族没有留下缺口。

### 6.108 `java.nio.charset.Charset`：71 个方法的测试类，与三处「答了却没有东西」（2026-10-30）

来源：`harmony-tests/src/test/java/org/apache/harmony/tests/java/nio/charset/CharsetTest.java`
（`public void test*` 共 **71** 个）。`testCharset` 2 → **18 例**。

**迁移的（按 java 方法名）**：`test_UTF_16`、`test_UTF_16BE`、`test_UTF_16LE`、
`test_x_UTF_16LE_BOM`、`test_UTF_32`、`test_UTF_32BE`、`test_UTF_32LE`、
`test_X_UTF_32BE_BOM`、`test_X_UTF_32LE_BOM`（九张编解码表，共 22 行）、
`test_EUC_JP_replacement_character`、`test_SCSU_replacement_character`、
`test_Shift_JIS_replacement_character`、`testEncode_String_Unmappable`、
`testEncode_CharBuffer_Unmappable`、`test_forNameLjava_lang_String`、
`testRequiredCharsetSupported`、`test_have_canonical_EUC_JP`、
`testIsSupported_*` 五个、`testForName_*` 五个、`test_defaultCharset`、`testToString`、
`testEquals_*` 四个、`testHashCode_DiffCharsetClass`、`testCompareTo_*` 两个、
`test_allAvailableCharsets`、`test_isRegistered`、`test_42769`、
`testDecode_NullByteBuffer`、`testEncode_String_NullString`，另加三条自己写的
（`EveryAliasOfARegisteredCharsetIsThatCharset`、`NothingIsNeitherEncodedNorDecoded`、
`WhatAnEncoderAndACharsetAreAskedAboutEachOther`）。最后那一条是 `CharsetEncoder.canEncode`
（五个码点 × 六个字符集，加空文本与中文文本）与 `Charset.contains`（六对）逐条对照 java 的
JDK 17 答案，**一处也没差**：本库的 `CanEncode` 与 `Contains` 本来就对（`Contains` 走的是 ICU 的
`ucnv_compareNames` 那一套），这一条只是从此把它们钉住。

**没有迁移的（18 个，理由只有两条）**：

- **要自己造一个 `Charset` 子类**：`testConstructor_*` 七个、`testAliases_Multiple`、
  `testAliases_Duplicate`、`testCanEncode`、`testIsRegistered`（这两个 mock 那个）、
  `testDisplayName_Locale_Null`、`testEncode_CharBuffer_Normal`、`testEncode_String_Normal`、
  `testEncode_CharBuffer_NullCharBuffer`、`testEncode_String_NullEncoder`、
  `testDecode_Normal`、`testDecode_Malformed`、`testDecode_NullDecoder`、
  `testCompareTo_Null`、`testEquals_Null`、`testEquals_NonCharsetObject`。java 用
  `MockCharset extends Charset` 造一个「名字自己说了算、编解码器自己给」的字符集；
  COMO 的 `Charset` 是 libcore 里的抽象类（`NewDecoder`/`NewEncoder`/`Contains` 是纯虚、
  `Constructor` 是 protected），测试进程里派生它要把这三件事连同引用计数一起写一遍，
  而这几条要问的（名字合法性的边界、别名的去重与不可变、编码器为 null 时抛 NPE）
  在**现有字符集上问不到**（它们的别名来自 ICU，编码器总能建出来）。留作下一批。
- **要注册 CharsetProvider**：`testIsSupported_And_ForName_NormalProvider`、
  `testAvailableCharsets_NormalProvider`、`testForName_DuplicateWithBuiltInCharset`、
  `testForName_withProviderWithRecursiveCall`。COMO 的 provider 走 `ServiceLoader`
  （`ICharsetProvider`），树里没有任何 provider 服务，测试里也没有注册入口。

**两处「老期望已经过时」**（按本机 JDK 17 取的真值，不照抄 harmony）：
`UTF-16BE` 解 `fffe…`、`UTF-16LE` 解 `feff…` 时，**现在的 java 交回 U+FFFE**
（编码层面它就是 U+FFFE，不是错误），harmony 那份期望写的是 U+FFFD。用例按 JDK 写。

**修掉的三处（改动都带改前对照）**：

1. **B139：`Charset.encode(String)` / `encode(CharBuffer)` / `decode(ByteBuffer)` 是死的。**
   `ThreadLocalCoders::DecoderFor`/`EncoderFor` 是两个 `return nullptr;` 的空桩，
   `Charset::Decode`/`Encode` 拿到空针什么都不做却答 `NOERROR`，出参留在空指针上。
   改：把 `ThreadLocalCoders` 实现成「每线程、每字符集各留一个」的缓存（与 java 同名类
   同一做法），`Charset::Decode`/`Encode` 判空、把编解码器的回答交回去；
   `CharsetDecoder::Decode(bb,cb)` 与 `CharsetEncoder::Encode(cb,bb)` 各加一句空检查
   （它们原来第一句就 `IBuffer::Probe(bb)->Remaining(...)`）。
   **改前对照**：两个桩换回去重编，16 位那张表的 13 行**每一行都红在
   `bb != nullptr`/`cb != nullptr`** 上（26 处）；`Decode(nullptr)` 答 `0` 而不是
   `E_NULL_POINTER_EXCEPTION`。
2. **B140：一个名字两个对象，注册表里还有 forName 自己拒绝的名字。**
   `Cache` 按值收 `ICharset*`，换掉的是它自己的局部变量（`forName("UTF8") != forName("UTF-8")`）；
   `NativeConverter::CharsetForName` 不看 `CharsetICU::Constructor` 的拒绝，于是 ICU 那些
   只给自己用的转换器（`UTF-16,version=1/2`）以**空名字**进了注册表；
   `AvailableCharsets` 绕过 `Lookup` 建表，于是表里有 `KSC_5601`（forName 答 `EUC-KR`）
   与 `TIS-620`（forName 答 `x-TIS-620`）。
   **改前对照**：`ASCII` 与 `ISO8859_1` 两个别名各是两个不同指针；注册表第一项是空名字；
   `KSC_5601`/`TIS-620` 两行「表里的名字 ≠ forName 回来的名字」。
3. **B141（只修了 UTF-16 那一半）**：java 的 `UTF-16` 是大端 + 大端 BOM，ICU 的 `UTF-16`
   是平台字节序（x86 上是小端）。ICU 里 java 要的那一个叫 `UTF-16,version=2`，
   `CharsetICU` 现在按这个开转换器 —— 16 位那张表的 13 行逐条与 java 相同。
   **UTF-32 那一族没有 ICU 对应物**（四字节码点 + BOM 策略），五处仍然与 java 不同，
   连同两个 `X-UTF-32*` 名字根本不存在，一并记在 B141 与下面这张表里。

**这一批的变异对照（`/tmp/como-probe/mut_cs.py`，每组改一处、重编 libcore、跑 `testCharset`）**：
7 组转红、3 组等价（逐条说明），另加两组「把两层防线一起拆掉」的复验。

| 变异 | 结果 |
|---|---|
| `ThreadLocalCoders::DecoderFor` 换回 `return nullptr;` | 红（16 位表 13 行全在 `cb != nullptr` 上） |
| `ThreadLocalCoders::EncoderFor` 换回 `return nullptr;` | 红（同上，`bb != nullptr`） |
| `Charset::Cache` 不把规范名那一份交回 | 红（`TheRequiredNamesAndTheirAliases` 两行「两个不同指针」） |
| `AvailableCharsets` 绕回 `NativeConverter::CharsetForName` | 红（`KSC_5601` 与 `TIS-620` 两行） |
| `CharsetICU` 不把 `UTF-16` 映射到 `UTF-16,version=2` | 红（`encode UTF-16 "a٦"` 答 `fffe61006606`） |
| `Charset::Decode` 去掉空检查 | 绿 —— **等价**：`CharsetDecoder::Decode(bb, cb)` 那一层也判了（两处都摘掉就 `SIGSEGV`，rc=139） |
| `Charset::Encode` 去掉空检查 | 绿 —— 同上（两处都摘掉同样崩） |
| `Charset::Encode` 把编解码器的回答换成 `NOERROR` | 绿 —— **这一批的用例还没抓到它**：表里的编码都成功，没有「编到一半失败」的行能看出来；如实记在这里 |
| `CharsetForName` 不跳过空规范名 | 绿 —— 等价：`CharsetICU::Constructor` 与 `AvailableCharsets` 各自还挡着（三处一起摘掉，`AnIllegalName…` 红：`UTF-16,version=1` 被当成字符集收下） |

**与 java 不同、因此没有进表的 5 行**（真值：本机 JDK 17；本库：ICU 70）：

| 问题 | java | 本库 |
|---|---|---|
| `UTF-32` 编码 `a\u0666` | `0000006100000666`（大端，无 BOM） | `fffe00006100000066060000`（小端 + BOM） |
| `UTF-32BE` 解 `0000feff0000006100000666` | `a\u0666`（吞掉自己的 BOM） | `\ufeffa\u0666`（把 BOM 当 U+FEFF 交出来） |
| `UTF-32LE` 解 `fffe00006100000066060000` | `a\u0666` | `\ufeffa\u0666` |
| `x-UTF-16LE-BOM` 解 `feff61006606` | `\u6100\u6606`（吞掉对方的 BOM 再按小端读） | `\ufffda\u0666`（交一个替换字符再按小端读） |
| `X-UTF-32BE-BOM` / `X-UTF-32LE-BOM` | 存在（编码带 BOM） | 不存在（`forName` 答 `UnsupportedCharsetException`） |

`UTF-32` 那三行的根子是同一件事：本库的字符集一律走 ICU（与 Android 8.0 一样），
而 java 的 UTF-32 是 `java.nio.charset.UTF_32*` 自己按四字节码点写的；要逐条对齐得把这
四个类照 java 实现一遍，那是另一件事，不塞进这一批。

### 6.107 窗口的窗口：`TreeMapExtendTest` 里最厚的那一块（2026-10-30，1583 行）

`testTreeMap` 43 → **45 例**（44 是这张表，45 是随后查出的 B138）。这一批对着的是 harmony 的 `TreeMapExtendTest`（**154 个方法**，
是 §4 里「没有同名测试类」这一档中**实现齐备、又能拿 Android 源码当真值**的最大一块），
以及 jsr166 的 `TreeSubMapTest`(63) / `TreeSubSetTest`(64)。

**先把那一百五十四个方法按它问的东西归类**（名字前缀数出来的）：

| 前缀 | 方法数 | 问的是什么 |
|---|---:|---|
| `AscendingSubMapKeySet*` | 23 | 升序窗口的键集合：走、找、切、取走 |
| `DescendingSubMapEntrySet*` | 22 | 降序窗口的键值集合：contains / remove / 走 |
| `SubMap*` | 20 | 窗口本身 |
| `DescendingSubMapKeySet*` | 20 | 降序窗口的键集合 |
| `AscendingSubMapEntrySet*` | 18 | 升序窗口的键值集合 |
| `DescendingSubMap*` | 13 | 降序窗口 |
| `AscendingSubMap*` | 7 | 升序窗口 |
| `TreeMap*` | 6 | 整张表（构造、clear、clone） |
| `SubMapKeySet*` / `SubMapEntrySet*` | 6 + 6 | 窗口的两套视图 |
| 其余 | 13 | 三个迭代器、`lower`/`contains`/`headMap`、clone 与 readObject |

**已有的 43 例覆盖到哪里**：整张表的那一面（`TestThePairsNextToAKeyAreAskedFor`、
`TestTheMapIsWalkedDownAsWellAsUp`、`TestASubMapIsThePairsOfTheRangeItIsGiven`…）与
§6.35 那张 9542 行的表都在；**「窗口的窗口」只有两句断言**
（`TestBounds*SubrangeOf*Range`，只问「切得进去吗」），而上面七十来个方法是**在窗口上再切
一刀之后**逐问一遍的。这不是「少几个边角」，是那一整档的空白。

**真值机**：Android 的 `java/util/TreeMap.java` 连同 `AbstractMap` / `AbstractSet` /
`AbstractCollection` 换 package 名（`and15.java.util`）编在一起 —— **必须用 Android 那份
而不是桌面 JDK**，因为 `AscendingSubMap.headMap/tailMap` 里那段 `BEGIN Android-changed:
Fix for edge cases` 正是这一批要钉的东西。探针已收进仓库：
`test/libcore/probes/util/treemap/TN147.java`（文件头写着怎么把它搭起来）→ **1583 行**。

**给那个脚本解释器补的三样**（都在 `test/libcore/como/util/treemap/main.cpp` 里）：

| 新增 | 意思 |
|---|---|
| 步骤 `mkv:hm/tm/sm/dm` | 从**当前窗口**再切一刀（`mk:` 仍旧从整张表切） |
| 步骤 `do:…` | 在一行里先做一次改动，再问改完的样子（原来只能把改动放在问里） |
| 步骤/问 `vrm:` | `values().remove(v)`，用来问「从窗口里按值拿掉」会不会动到窗口之外 |

问的一面新增二十来条：`allhas`/`allrm`（values）、`kshas`/`ksrm`（keySet）、
`eshas`/`esrm`（entrySet，键值一对比）、`nks`（navigableKeySet）、`nkshead`/`nkstail`/`nkssub`
（键集合再切一刀，带不含端点的写法）、`nksfirst`/`nkslast`/`nkslower`/`nksfloor`/`nksceiling`/
`nkshigher`/`nkspfirst`/`nksplast`（键集合的六个邻居与取走）、`nksdit`（降序走）、
`nksdesc`（降序集合）、`nkstoa`（交出数组）、`nkscmp`（比较器）、`kshash`/`eshar`（两个视图的哈希）。

**1583 行逐条相同**（改完两处缺陷之后）。顺便钉住的几条 java 事实：

- **窗口之外切一刀，不是「夹住」而是被拒**：`subMap(3,8).headMap(2)` 与 `headMap(9)` 都是
  `IllegalArgumentException`；**只有「端点本身 + 两边都不含」这一个组合是允许的**
  （`subMap(3,false,8,false).headMap(8,false)` 答 `[3..7]`，而 `headMap(8,true)` 被拒）——
  Android 那段 `Android-changed` 就是为这个组合加的，桌面 JDK 也一样；
- **降序窗口的方向是反的**：`subMap(3,8).descendingMap().headMap(6)` 是 `{7}`（降序里 6 之前
  只有 7），`tailMap(6)` 是 `{5,4,3}`；降序再降序回到升序；
- 键集合上的 `first/last/lower/floor/ceiling/higher` 算的是**窗口的端点**，不是整张表的；
- `values().remove(v)` 通过窗口只动窗口里的那一对（`subMap(3,8).values().remove(101)`
  答 false 且整张表一个不少）；
- `navigableKeySet().comparator()` 在自然序上是 **null**；降序窗口上它是一个
  `ReverseComparator` **对象**，`toString` 带身份哈希 —— 这一问不能进表（两次跑不一样）；
- 同一张表的哈希：`{3,4,5}` 的键集合是 `12`、键值集合是 `316`（`3^103 + 4^104 + 5^105`）；
  **而且它按 32 位回绕**：`{2000000000, 1000000000}` 的键集合是 **`-1294967296`**
  （`AbstractSet::GetHashCode` 本来就是按 `unsigned int` 累加再展宽，这一条现在有判据了）。

**两处真缺陷（都修了，判据就在这张表里）**：

1. **B136：窗口的键集合再切一刀 → 整个进程段错误**。`TreeMap::KeySet` 的
   `SubSet`/`HeadSet`/`TailSet`（4 参数三个与 2 参数三个，共六处）把
   `mMap->SubMap/HeadMap/TailMap(...)` 的回答**丢掉了**，紧接着 `new KeySet(submap, true)`；
   被拒时 `submap` 是 nullptr，键集合此后一问就解引用空指针。**改前对照**：这一张表的第一行
   （`subMap(3,false,8,false)` 上问 `navigableKeySet().headSet(8,true)`）当场 `Segmentation
   fault`（rc=139、没有 gtest 汇总行），改后 1583/1583。六处全改 `FAIL_RETURN`
   —— 同一件事在 `TreeSet::SubSet/HeadSet/TailSet` 与 `Collections::UnmodifiableSortedMap`
   那三处**本来就是对**的，又是「自己人不一致」找到的。
2. **B137：`keySet().remove(null)` 答 `false` 而不是拒绝**。`KeySet::Remove` 丢掉
   `IMap::Remove` 的回答、按删除前后的大小差算「删掉了没有」，于是自然序上问不了的空键
   被答成「没有这个键」。改成 `FAIL_RETURN`。**改前对照**：`vksrm:~` 与 `ksrm:~` 两行
   报 `expected=!NullPointerException got=false`，其余 1575 行照旧。

**变异五组**（`/home/xilong/tmp/mut_tn147.py`）：`mkv` 改成从整张表切 → **629 行**红；
`HeadMap` 的边界例外去掉 `&& !inclusive` → 5 行红；`TailMap` 同一处 → 2 行红；
`KeySet::HeadSet` 把 `FAIL_RETURN` 摘掉 → **段错误**（rc=139）；
`KeySet::PollFirst` 改成取最后一个 → 5 行红。**没有等价变异。**

**第三处缺陷（B138，默认参数就能走到的段错误）**：`TreeMap::EntrySet::Remove` 在
「这一对不在表里」那一支里把 `*contained = false;` 与 `return NOERROR;` 都写进了
`if (nullptr != contained)` 里面 —— 而 `contained` 是 `[out] Boolean* contained = nullptr`，
**不问答案正是默认用法**。于是执行流掉到块外继续 `p->GetValue(pv)`，`p` 正是刚判过的空针：
`entrySet().remove(new SimpleEntry<>(表里没有的键, 值))` 且不要那个布尔答案，整个进程当场死。
判据 `TakingOutPairsNobodyAsksAboutLeavesTheMapAsItWas`（44 → **45 例**）：键不在表里、值不对、
根本不是一对、以及 `nullptr` 四种，每次都不问答案。**改前对照**：那一例在「键不在表里」那一步
`Segmentation fault`（rc=139）；改后 45/45。同一个文件的
`NavigableSubMap::EntrySetView::Remove` 是**对的**（返回在那一层括号里）—— 又是「自己人不一致」。

这一轮**没有**把三件事一律加空检查，理由分开记，免得后来人照着加：

| 问题 | 结论 |
|---|---|
| `obj`（键）要不要先判空 | **不要**。java 的 `KeySet.remove` 就是 `int oldSize = size(); m.remove(o); return size() != oldSize;`，空键该不该拒是**表的比较器**说的：自然序答 `NullPointerException`，带比较器的表允许空键。在这一层写一句 `if (nullptr == obj)` 会把后者也拒掉，与 Android 的行为相反（真值表里 `ksrm:~` / `vksrm:~` 两行钉的就是自然序那一半）。 |
| `contained` 要不要判空 | **已经判了**，而且必须判：`[out] Boolean* contained = nullptr` 就是「调用方可以不要这个答案」。真正要修的不是判空，而是**判空之后不许把 `return` 也省进去**（B138 就是这样）。 |
| `IMap::Probe(mMap)` 要不要判空 | **判不出来也不需要**：`mMap` 是 `INavigableMap*`，两个构造点分别是 `TreeMap::NavigableKeySet` 的 `new KeySet(this, false)` 与窗口的 `new KeySet(submap, true)`，都不为空（后者的 `submap` 这两个生成点已经改成 `FAIL_RETURN`，见 B136）；而 `AbstractMap` 就实现了 `IMap`，`TreeMap` 与 `NavigableSubMap` 都从它下来，`Probe` 恒成功。真要防御，正确的位置是**构造时**（两处已经在 `FAIL_RETURN` 之后），不是每次调用。 |

**同一形状的全库排查**（这一问值得记下来，做法比结论有用）：把「`if (nullptr == X) {` 里面
**只有**一个嵌在 `if (nullptr != Y)` 里的 `return`，而块外还解引用 `X`」当成一个模式扫了一遍
`libcore/src`：同族里另有 23 处「可选出参 + 早退」（`TreeMap::Remove`、`AbstractMap::PutIfAbsent`、
`Hashtable::Put`、`ArrayDeque::RemoveFirst/Last`、`LinkedList::Remove*Occurrence`、
`ConcurrentHashMap::EntrySetView::Remove/Add`、`ConcurrentLinkedQueue::AddAll`、
`TreeMap::NavigableSubMap::EntrySetView::Remove` 等），**返回都在那一层的括号里**，没有第二处
会掉到空针上。同一轮顺带把 `KeySet::Remove` 里两个**未初始化**的 `Integer` 与两个被丢掉的
`GetSize` 收了口（`Integer oldSize = 0; FAIL_RETURN(GetSize(oldSize));`）—— 今天的 `GetSize`
不会失败，但「从一个没人写过的变量算答案」正是 B138 的同一个毛病。

**这一档里仍然没迁的，以及为什么**（不是漏）：

- `test_SubMap_readObject` / `test_TreeMap_readObject`：序列化，COMO 不走 `Serializable`；
- `toArray(T[])`（往调用方给的数组里填）：`ICollection::ToArray` 恒新建一支，没有那个重载；
- `EntrySet` 上的 `containsAll`/`removeAll`/`retainAll`：那是 `AbstractCollection` 的实现，
  已由 `testCollections` / `testAbstractQueue` 那几张表守着，窗口这一层只是「走 entrySet」；
- 带比较器的表（`TreeMapTest.MockComparator`）：`CTreeMap` 的比较器构造器与
  `IComparator` 是有的，但**这一批没问**（自然序与比较器序在窗口边界上的差别要另起一档）——
  记在这里作为下一批的入口；
- `clone`：`TestClone` / `TestTheCloneIsAMapOfItsOwn` 已覆盖，且 clone 不产生新问法。

### 6.106 `StringStatic::Class`### 6.106 `StringStatic::Class`：`String2Test` 最后一批「有实现、只缺入口」（2026-10-29）

`String2Test` 里还有十一个方法挂不上，原因是**没有静态入口**：`valueOf` 的九个重载与
`copyValueOf` 的两个，在 java 里都是 `String` 的静态成员，而这一边的 `IString` 只有实例方法
（`valueOf(Char)` / `valueOf(char[])` / `valueOf(char[],int,int)` 在 C++ 的 `String` 里有，
另外六个在 `StringUtils` 里，`valueOf(Object)` 在 `Object::ToString` 里 —— **一个都不缺实现**）。

**做法**：照 `CharacterClass.cdl` 的样子新开一份 `StringClass.cdl`，`namespace StringStatic {
interface Class }`，由 `coclass CString` 一并服务（`interface como::core::StringStatic::Class;`
+ `public StringStatic::Class` + `COMO_INTERFACE_IMPL_4` → `_5`）。十一个成员全部是转发：

| 成员 | 转发到 | java 的答案（用例里钉住的） |
|---|---|---|
| `ValueOf(Boolean)` | `StringUtils::ToString` | `"true"` / `"false"` |
| `ValueOf(Char)` | `String::ValueOf` | 一个字符进、一个字符出（**基本平面 65534 个逐个问**） |
| `ValueOf(Array<Char>)` | `String::ValueOf` | `"World"` |
| `ValueOf(Array<Char>, Integer, Integer)` | `String::ValueOf` | `"World"`；越界答 `E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION` |
| `ValueOf(Double)` | `StringUtils::ToString` | `"1.7976931348623157E308"` |
| `ValueOf(Float)` | `StringUtils::ToString` | `"1.0"`、`"0.9"`、`"109.567"` |
| `ValueOf(Integer)` | `StringUtils::ToString` | `"1"`、`"-2147483648"` |
| `ValueOf(Long)` | `StringUtils::ToString` | `"927654321098"` |
| `ValueOf(IInterface*)` | `Object::ToString` | 对象的文本；`null` → `"null"` |
| `CopyValueOf(Array<Char>)` / `(…, Integer, Integer)` | 同 `ValueOf` | `"HelloWorld"` / `"World"` |

判据：`testCString` **19 → 20 例**，值是 java 的（harmony `test_valueOf*` / `test_copyValueOf*`
那几段的原文）。**变异七组全部转红**：`valueOf(boolean)` 答反、`valueOf(Integer)` 按十六进制、
`valueOf(Char)` 走 C 字符串构造、range 检查去掉、`valueOf(Object)` 答空、`valueOf(Double)` 按
float 印、以及**把 `valueOf(char)` 的 NUL 修法退回**（见下）。

**补测时撞到的一处真缺陷（B134）**：`String::ValueOf(Char)` 先写进 `char buf[5]` 再用
`String(buf)` 造 —— 那是按 **C 字符串**的构造，碰到第一个 NUL 就停，于是
`valueOf('\u0000')` 答的是**空文本**（长度 0，java 是 1）。改成 `FromBytes(buf, byteSize)`，
与 B132「一个 C 字符串不是一个文本」同一个根因。判据就是上面那个 65534 次的循环 —— 它在
0 处当场红。

**代理那一半不修，钉住（B133）**：`valueOf((char)0xD800)` 答空文本，因为一个不成对的代理在
UTF-8 里没有写法（这一边的单位是码点，java 的是 UTF-16 码元）。用例把它写下来并注释指向
B133，改掉它会被发现。

**一处构建上的坑（记下来，代价不小）**：这一批加了**新的接口头**
（`como.core.StringStatic.Class.h`），于是要把测试目录里由 cdlc 生成的 `como.*.h` 清掉重生成。
但 `find test -name "como.*.h" -delete` 会把**测试自己的构件头**（`como.test.IBar.h`、
`como.demo.IFoo.h` 这些）也删掉，而那些 `add_custom_command` **没有 `DEPENDS`** ——
只要 OUTPUT 还在就永不重跑，删掉头之后整树编不过（12 个 `fatal error: … No such file`）。
两个正确的做法：只删 OUTPUT（`_como_*.cpp`、`*Pub.cpp`、`MetadataWrapper.cpp`），
或者把 `build.make` 里那 220 条 cdlc 命令重跑一遍。这一轮是后者（`grep -rh "tools/x64/cdlc"
test --include=build.make` 之后逐条执行），顺带说明：**清生成物要清「输出」，不是清「副产物」**。

### 6.105 数组那一面：`ToCharArray` 与两个「从字符数组造」的构造器（2026-10-29）

`String2Test` 里还有一组方法挂不上去，因为这一边**没有对应的入口**，而不是没有实现：
`test_toCharArray` 要 `toCharArray()`、`test_Constructor$CII`/`test_copyValueOf` 要
`String(char[])` 与 `String(char[], int, int)`。这一批把三个入口补上（都是纯转发，
`String` 里早已有 `GetChars()` 与 `String(const Array<Char>&, Integer, Integer)`）：

| 新增 | java 的对应 | 语义 |
|---|---|---|
| `IString::ToCharArray([out] Array<Char>&)` | `toCharArray()` | 字符数组，基本平面之外一个码点仍是一个元素 |
| `coclass CString` 的 `Constructor(Array<Char>)` | `String(char[])` | — |
| `coclass CString` 的 `Constructor(Array<Char>, Integer, Integer)` | `String(char[], int, int)` | **越界答 `E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION`**（java 也不宽容） |

**判据**：`testCString` **18 → 19 例**（`ATextMadeOutOfAnArrayAndAskedForItsCharsBack`）：
整数组造、带起点与个数的造、三种越界（起点为负、起点加个数超出、个数为负），
以及 `ToCharArray` 在五种文本上的元素数（含 `中文` 与 `a😀b`）和逐元素取值。
**变异三组全部转红**：`ToCharArray` 少给第一个字符、从数组造时少给最后一个、
range 检查整段去掉。

**这一轮又踩到一个测试自己的坑（记下来）**：`"a\xe4\xb8\xadb"` 里的 `\xadb` 会被当成
**一个**十六进制转义（`\x` 吃掉后面所有十六进制数字），于是文本根本不是想的那三个字符，
而表现是「`ToCharArray` 少数了一个」—— 看着像实现的错。改成 `"a\xe4\xb8\xad" "b"`
两个相邻字面量。教训：**十六进制转义后面紧跟 ASCII 字母时，必须断开字面量**。

**仍然挂不上去的（原因更新在 §7 第 14 条）**：`getBytes` 四个（要 charset 这一层，
`CCharset` 不是 coclass）、`getChars(int,int,char[],int)`（要**调用方提供**的数组，
这一边的数组参数是 `[out]` 或 `[in]`，没有 `[in, out]` 的数组）、`intern`
（JVM 概念，这一边的 String 是带计数的值对象）、`format`（在 Formatter 那一族）、
`valueOf` 八个与 `copyValueOf`（要一个 `StringClass` 静态接口，这一边还没有；
`test_copyValueOf` 的内容其实被上面两个构造器覆盖了）。

### 6.104 `compareTo` 与 `hashCode` 改成 java 的数（2026-10-29）

**背景**：`IString::CompareTo` 一直只承诺**符号** —— 实现走的是 `String::Compare`，
那是 `memcmp` 的字节差加一个 ±1 的长度差。java 的 `compareTo` 答的是
**最先不同的两个 UTF-16 码元之差**，相等时答**码元个数之差**；`GetHashCode` 走的是
`String::GetHashCode`（字节哈希），java 的是 `h = 31 * h + 码元` 的 32 位回绕。
两处都「顺序对、数不对」。

**为什么现在能改**：java 的这两问都只跟**码元**有关，而码元可以从码点算出来
（基本平面之外一个码点 = 一对代理）。于是 `CString` 里加一个 `CodeUnitsOf`：
把文本按码点翻成 UTF-16 码元数组，`CompareTo` 与 `GetHashCode` 都在这上面算。
`GetHashCode` 的乘法用**无符号**做（有符号乘法溢出在 C++ 里是未定义的，而 java 的答案
就是它回绕之后的值），最后按 32 位有符号交出去。

**判据**：探针 `test/libcore/probes/core/string/HC146.java` —— **16 条 hashCode**
与这 16 个文本两两之间的 **256 条 compareTo**，其中四个文本在基本平面之外
（`😀`、`a😀b` 等）、还有 `ß` 与 `İ`。进 `testCString`（**17 → 18 例**）。
**变异三组全部转红**：hash 按码点算、order 按码点算、order 只答符号。

**顺带查清并记档的一件事（B133）**：`GetLength` 的注释写着「UTF-16 code units」，
实现数的却是**码点** —— 基本平面之外每字符差一（`"😀".length()` java 答 2、这一边答 1），
`charAt`/`substring` 的下标也跟着是码点。改它等于把 `String` 的整套下标换成码元，
是贯穿全库的重构，这一轮**没有做**（任务要求不做无关的大重构），记进 B133；
`compareTo`/`hashCode` 这两处已经用自己的 `CodeUnitsOf` 绕过去了。

### 6.103 B131 结案：一个字符变两个字符的大小写（2026-10-29）

**为什么这不是「把 `u_toupper` 换个参数」**：java 的 `String.toUpperCase` 不是
`Character.toUpperCase` 逐字符来一遍。Unicode 的 SpecialCasing 里有一百来个码点
答的是**文本**（`ß`→`SS`、`ﬁ`→`FI`），一个答的是**降级**（`İ`→`i`+U+0307），
还有一个要看上下文（希腊大写 sigma 在词尾是 `ς`、在别处是 `σ`）—— 最后这一条
根本不是一个码点的函数。

**表从哪来**：不手抄。探针 `test/libcore/probes/core/string/SC145.java` 把
`U+0000..U+10FFFF` 的每个码点都问一遍（跳过代理区），只打印「`String` 的答案与简单映射
不同」的那些，**103 行**（102 个大写、1 个小写），每行给 java 的完整答案（不省略那半边）。
C++ 里是一张 `{ 码点, 大写字节, 小写字节 }` 的表，二分查找。

**实现**：`ToUpperCase`/`ToLowerCase` 从「原地按字节改」改成「逐字符重建」——
原地改只在「一个字符换一个字符、长度不变」时成立，遇到 `ß`→`SS` 就不成立了。
Final_Sigma 按 SpecialCasing 的原话：往前看穿 case-ignorable 的字符要碰到 cased 的，
往后看穿之后不能再碰到 cased 的。

**判据**：`testCString` **15 → 17 例**（103 行对上下两边都问；另加五条 sigma 语境：
单独、词尾、词首、词中、连续两个），`testRuntimeString` 的
`WhatCaseBeyondAsciiAnswers` 从「把差别写住」改成断 java 的答案。
**变异四组全部转红**：大写不看表、小写不看表、sigma 一律不是词尾形、词尾方向反过来。

**改写时踩到的坑（记下来）**：第一版重建用的是 `text += buf`（C 字符串），
于是**码点为 0 的字符被丢掉**了 —— 既有用例 `ATextWithANulInItIsATextLikeAnyOther`
当场抓住（它是为 §5.x 那批 NUL 工作写的）。改成 `FromBytes(buf, size)` 带长度交过去。
教训：**逐字符重建时，「一个字符」不是「一个 C 字符串」**，NUL 是合法的字符。

**仍然差的一处（写进 B131）**：case-ignorable 只认了撇号、软连字符、几个标点与
U+0300–U+036F，完整的派生属性没搬进来。

### 6.102 `IString` 从 5 个方法长到 22 个：把 `String2Test` 的断言搬回 coclass 面（2026-10-29）

**为什么是这一批**：`String2Test` 有 65 个方法，而 COMO 的 `IString` 只有 5 个
（`CompareTo` / `GetCharAt` / `GetLength` / `SubSequence` / `ToString`）—— 那 65 个方法
**没有地方挂**。C++ 的 `String` 早就有一大半，B130 又把查找族的语义对到了 java，
缺的只是「把它露出来」。

**加了什么（17 个，全部追加在接口末尾，既有方法索引一个不动）**：

| 成员 | java 的对应 | 语义上要注意的 |
|---|---|---|
| `IndexOf(Char, Integer)` / `IndexOf(String, Integer)` | `indexOf(int, int)` / `indexOf(String, int)` | 负数起点读作起点；空针答 `min(from, length)`（B130 的语义） |
| `LastIndexOf(Char, Integer)` / `LastIndexOf(String, Integer)` | 同名 | 负数起点答 -1（没有「开始之前」可往回找） |
| `StartsWith(String, Integer)` / `EndsWith` / `Contains` | 同名 | 位置 `< 0` 或 `> length - prefixLength` 答 false；空针在 `[0, length]` 上都是前缀 |
| `IsEmpty` | `isEmpty()` | — |
| `Trim` / `ToLowerCase` / `ToUpperCase` | 同名 | trim 去的是码点 ≤ 0x20（不是「空白」）；大小写按码点映射（B131 记的 SpecialCasing 差别仍在） |
| `Replace(Char, Char)` / `Replace(String, String)` | `replace(char,char)` / `replace(CharSequence,CharSequence)` | 见 B132：**空目标要在每个字符边界各插一次** |
| `Substring(Integer)` / `Substring(Integer, Integer)` | `substring(...)` | **越界答 `E_STRING_INDEX_OUT_OF_BOUNDS_EXCEPTION`**，与 C++ `String::Substring` 的「夹住」有意分叉（B132 末尾记了理由） |
| `EqualsIgnoreCase` / `CompareIgnoreCase` | 同名 | 只承诺符号（java 答的是差值，这一边答的是字节差，见 B130 的同族说明） |

**第二批（同一天）**：`RegionMatches` / `RegionMatchesIgnoreCase` 两个（java 的
`regionMatches` 与 `regionMatches(true, …)`）。C++ 的 `String` 早就实现了这两问，
规则也和 java 一样（位置为负、位置越过「长度减计数」、计数为负都答 false），
所以是纯转发；判据是同一台真值机加出来的 **8000 行**（8 个文本 × 5 个文本 × 5 个位置 ×
4 个位置 × 5 个计数，含越界与负计数），进 `testCString` 的第二个用例。
变异两组：去掉「两端留不够」的检查、把忽略大小写那一条改成精确比较 —— 都转红。

**判据**：真值机 `test/libcore/probes/core/string/ST144.java`，**3969 行**（12 个文本 ×
15 个针 × 4 个位置 + 每个下标的 `substring`，越界的那一行写 `!`），字段一律
`#<十六进制字节>` 或十进制，**没有一处靠眼睛对**。表进
`testCString`（**13 → 15 例**：两个用例，一个跑 3969 行、一个跑 8000 行，
一行红了不挡住后面）。

**这一轮里最值得记的一件事：真值机自己写错了一行，而实现是对的。**
第一版的探针把 `lastIndexOf(c)`（不带位置）的答案贴在了 `arg2 = 0` 的行上，
于是 `"ab".lastIndexOf('b', 0)` 那一行写着 java 答 **1**（真值是 **-1**）——
跑出来是「实现错」的样子。用 `/tmp/J.java` 直接问 java 才发现是表的错：
`lastIndexOf(c)` **不等于** `lastIndexOf(c, 0)`。改法是把那两行删掉（位置 0 由循环里
带位置的行走），**并且**在探针里写清这条差别。教训：**表也要验**，验的办法是拿
两三行直接问一次 java，不能因为「是探针打出来的」就当它对。

**变异六组全部转红**：`IndexOf(String)` 忽略位置、`LastIndexOf(Char)` 忽略位置、
`StartsWith` 把界放宽、`Substring` 放过越界一位、空目标 `Replace` 退回「原样不动」、
`Trim` 只去左端。

**顺带在 C++ 面补的回归**：`testRuntimeString` 19 → **20 例**
（`StringSearch.ReplacingARunOfText`：`replace` 的十种情形，含空针与多字节字符），
因为它守的是同一个 `ReplaceInternal`。

### 6.101 四个原子类的 `toString`（2026-10-28）

java 里这三个数组类与 `AtomicReference` 都重写了 `toString`，这一边四个都没有 ——
走的是 `IObject` 那份（对象自身的表示）。java 的文本是：

```
new AtomicIntegerArray(new int[]{1,2,3})        -> "[1, 2, 3]"      空的一支 -> "[]"
new AtomicLongArray(new long[]{4,5})            -> "[4, 5]"
new AtomicReferenceArray<>(new Integer[]{6,7})  -> "[6, 7]"         null -> "null"
new AtomicReference<>("hi")                     -> "hi"             null -> "null"
```

三处写法上的讲究：

- **两个数数组**照 `Arrays.toString` 拼 `", "`，元素是 `StringUtils::ToString`，
  所以类型的两个尽头写全（`-9223372036854775808`）；
- **引用数组**的元素交给 `Object::ToString(IInterface*)`（它自己就把「没有」写成
  `null`），并且**把元素在锁内拷一份再拼** —— 这个类的每一处访问都在 `mMutex` 底下，
  边拼边让别人改一样的元素是这一层本来就没有的写法；
- `AtomicReference` 也是 `Object::ToString(get())`，所以拿着一个 `Integer` 就印 `42`，
  拿着别的 coclass 就印它自己的文本。

**`AtomicMarkableReference`/`AtomicStampedReference` 在 java 里没有重写**（打出来是
`AtomicMarkableReference@18b4aac2` 这种），所以那两个**不要动** —— 这一条写在这里，
是因为「同族里谁重写了、谁没有」只能一个个查，不能按族推。

判据：四个二进制各 +1 例（`testAtomicIntegerArray` 8 → 9、`testAtomicLongArray` 8 → 9、
`testAtomicReferenceArray` 7 → 8、`testAtomicReference` 8 → 9），文本按上面的表逐条比，
空的那一支与含 `null` 的那一支都在里面。**变异四组全部转红**：逗号去掉空格、
长整数按 32 位印、方括号换成花括号、「没有」印成空串。

**一个测试侧的坑**：`String::ValueOf("a")` 交回的是 `String` 而不是装箱后的接口指针；
各目录自己的 `NewIntegerObject`/`NewNumber` 才是把值装进 `CInteger` 的那一个。
（这与 §6.34 记的 `String::ValueOf` 只认 `Char`/`Array<Char>` 是同一件事。）

### 6.100 两个 adder 的「它也是一个 Number」这一面（2026-10-28）

`java.util.concurrent.atomic.LongAdder` 与 `DoubleAdder` 在 java 里**都 extends Number**，
所以除了 `sum()` 它们还答应六样东西（`intValue`/`longValue`/`floatValue`/`doubleValue`/
`byteValue`/`shortValue`）与一个 `toString`（就是总和写出来）。这一边：

- `CLongAdder` 只服务 `ILongAdder`，六样一个没有，`toString` 走的是 `IObject` 那份
  （答的是对象地址）；
- `CDoubleAdder` 同样。

也就是说**契约少了一整面**，而不是「实现写错了」。改法是照 `CInteger` 那一套：
cdl 的 coclass 体里加一句 `interface INumber;`，类多继承 `public INumber`，
`COMO_INTERFACE_IMPL_1` 改成 `_2`，再把六样与 `ToString` 补上。

**这里有两处不是「转一下」就完事的，都是 java 的语义：**

1. `DoubleAdder` 的 `intValue()` 是 java 的**双精度到整数的收窄**：朝零取整、
   **不装得下就答类型的两头**（不是 C 转换那种回绕）、NaN 答 0；`byteValue()`/`shortValue()`
   是**再把这个 int 收窄**。所以 `300.0` 的 `byteValue` 是 **44**（300 而不是 127），
   `1.0E10` 的 `byteValue` 是 **-1**（2147483647 收窄，不是 1e10），`-1.0E10` 的是 0。
   **C 的 `(int)` 对装不下的 double 是未定义行为，两者都不能直接用。** 新增两个文件内
   static：`IntegerOfADouble`（饱和 + NaN→0）与 `LongOfADouble`。
2. `LongAdder` 的 `intValue()` 是**截低 32 位**：`2^32` 答 **0**、`Long.MAX_VALUE` 答 **-1**。
   与上面那条方向相反，所以两个类不能共用一份收窄。

`toString`：`LongAdder` 用 `StringUtils::ToString(Long)`，`DoubleAdder` 用
`StringUtils::ToString(Double)`（就是 `Double.toString`，所以 `0.0`、`1.5`、`2.147483648E9`、
`Infinity`、`NaN` 都对得上）。

**判据**：`testLongAdder` **6 → 7 例**、`testDoubleAdder` **5 → 6 例**，各一张表，
值是 java 打出来的（探针 `LV144`、`DA2`、`DB`），浮点的两条**按位**比。

**变异五组全部转红**：`LongAdder` 的整数改成饱和、`LongAdder::ToString` 印收窄后的那个、
`DoubleAdder` 的 `intValue` 改回 C 转换（回绕）、`DoubleAdder` 的 `longValue` 改回 C 转换、
`DoubleAdder::ToString` 印收窄后的那个。

**两个测试自己的坑（记下来）**：

- **`0.0 / 0.0` 在 C++ 里是「负 NaN」（`0xFFF8000000000000`），而 `Double.NaN` 是正的**
  （`0x7FF8000000000000`）—— 按位比就红了，红在「表的错」上。用 `<cmath>` 的 `NAN`。
- `ILongAdder` 上**没有** `ToString`（它在 `IObject` 上），所以要
  `IObject::Probe(adder)->ToString(text)` 来问；`INumber` 那六样因为这次加进了 coclass
  的接口表，`INumber::Probe` 才问得到 —— 改前 Probe 出来是空。
### 6.99 `AtomicBoolean` 的 22 条跑法（2026-10-28）

这个小类只有六个方法（`Get` / `GetAndSet` / `Set` / `LzaySet` / `CompareAndSet` /
`WeakCompareAndSet`），既有 11 例是手写的、逐条问「设了之后读是不是它」，
**没有一处问「没改成的时候留下了什么」** —— 而这六个方法最容易写错的正是那一面：
比较并设置的期望不在时**不许改动**、`Set` **总是**改动、`GetAndSet` 答的是**改之前**的值。

判据：真值机 `test/libcore/probes/util/concurrent/atomic/atomicboolean/AB143.java`，
**22 条跑法**（每条是「初值；步骤；步骤…」，步骤是 `g`/`q:V`/`s:V`/`l:V`/`c:A,B`/`w:A,B`，
最后再问一次 `get`），每条的**每一步的回答**都按顺序比。`testAtomicBoolean`
**11 → 12 例**（一个用例、22 行、逐行 EXPECT，一行红了不挡住后面）。
**22 条逐条相同，没抓到缺陷。**

**一处要写明白的契约差别（不是缺陷，但换机器会变）**：java 文档写着
`weakCompareAndSet` **可以**在期望值就在的时候答 false 且一个不动。这 22 条里
`w:` 那八处的真值都是「和 `compareAndSet` 一样答」，因为本机的
`CompareExchangeWeakRelaxed` 在单线程下不会空失败。**所以这几行钉的是「在这台机器上」，
不是契约**：将来换到一条会空失败的机器上，那几行要按契约放宽（答 false 且不动也接受），
不能反过来当成实现坏了。这一点写进用例的注释里了。

**变异四组全部转红**：`Set` 空转、`LzaySet` 空转、`GetAndSet` 答新值而不是旧值、
`CompareAndSet` 不看期望值一律写入。

**教训**：小类也值得一张表，但表的重点要放在**它最容易错的那一面**
（这里是「没改成时留下了什么」），而不是把六个方法各问一遍就算完了。

### 6.98 `java.lang.Math` 剩下的那一族：两个 `scalb`（2026-10-28）

上一批补完 `nextUp/nextDown/nextAfter` 之后，把 `java.lang.Math` 的公开静态成员逐条对了一遍，
**只差一处既有实现、没有对外**：`scalb`。两个重载里 `Math::Scalb(Double, Integer)` 早就照
java 写好了（`libcore/src/como/core/Math.cpp`，Formatter 在用），`scalb(float, int)` 干脆没有。
java 8 的公开静态里剩下的就是「精确算术」那一族（`addExact`/`multiplyExact`/`toIntExact` 等），
那是**刻意不收**的，理由写在 `MathClass.cdl` 里（本库的整数溢出按 C++ 的语义走，不另立一套
抛异常的算术），所以 `scalb` 是最后一个洞。

**为什么它值得单独一问，而不只是「暴露一下」。** java 把这两个都写在 Java 里而不是交给平台：

- 先**夹住**比例因子 —— double 那条夹到 ±2099（`MAX_EXPONENT + -MIN_EXPONENT +
  SIGNIFICAND_WIDTH + 1`），float 那条夹到 ±278；
- 夹是**分两段**做的（先乘 `2^(scale % 512)`，再一段段乘 `2^±512`），这样缩小时最多只舍入一次；
- float 那条**在 double 里算再收窄**，于是「唯一的一次舍入」是收窄那一下。

这三点没有一条能由 `ldexp` 反推出来（`ldexp` 的比例因子是不夹的），所以照抄语义而不是
换一个 libm 调用。

**改法**（三处，都很小）：

- `MathClass.cdl` 末尾追加 `Scalb(Double, Integer)` 与 `Scalb(Float, Integer)`（既有索引不动）；
- `Math::Scalb(Float, Integer)` 新增在 `Math.cpp`：夹到 ±278，然后
  `(Float)((Double)f * PowerOfTwoD(scaleFactor))`；
- `CMath` 两个转发。

**判据**：真值机 `test/libcore/probes/core/math/SC143.java`，**644 行**
（14 个 double × 23 个比例因子 = 322；14 个 float × 23 = 322），每个参数与每个答案都按
**位**比 —— 这样零的符号与 NaN 的载荷都在里面。比例因子挑的是：0、±1、±2、
两段夹的下标（512 / 513 与 149 / 150）、夹的两端与再往外一格（±2099 / ±2100、±278 / ±279）、
以及 `Integer` 的两头。`testMath` **23 → 24 例**，元数据用例的 `OVERLOAD_NUMBER`
**62 → 64**、方法表里多一行 `{ "Scalb", 2 }`。

**644 行逐条相同，没抓到缺陷** —— 这一处（double 那条）是本库早就照 java 写好、只是没人问过
的那一类，所以判据的价值在「以后谁敢改成 `ldexp` 就会被抓住」，见下面变异表最后一行。

**变异四组，三红一绿：**

| 变异 | 结果 |
|---|---|
| double 那条的比例因子上限改成 512 | **红**（84 行）—— `2100` 那一族从 `+inf` 变成有限值 |
| float 那条的上限改成 127 | **红**（84 行）—— `scalb(1.0f, 149)` 从 `+inf` 变成 1.7e38 |
| float 那条改成 `f * (Float)PowerOfTwoD(n)`（先在 float 里乘） | **红**（41 行）—— 收窄之前就溢出/丢精度了 |
| float 那条改成 `ldexpf(f, n)` | **绿**，而且是**等价**：`ldexpf` 本身就是单次正确舍入，而 java 那条路里 double 乘积是**精确**的（比例因子夹在 ±278，远在 double 指数范围之内），所以两条路都只舍入一次、舍入点相同。JDK 注释里担心的「两次乘法」不是 `ldexpf`，是 `d *= 2^MIN_EXPONENT; d *= 2^(n % MIN_EXPONENT)` 那种写法 |

**教训**：查「Java 有、这边没有」不要只比类名 —— 这一处是**实现早就在、接口上没露**。
`grep -n "^\w* Math::" libcore/src/como/core/Math.cpp` 对着 `MathClass.cdl` 比一遍就出来了。

### 6.97 这一轮：先核实、补上三个 float 邻居、又撞出一处溢出（2026-10-28）

**一、先核实，不能因为代码在就认为它是对的。**

- release 树整树构建后全套：**236 二进制 / 234 passed / 0 failed / 2 skipped / 3523 例**
  （这一批改动之前）。
- **aubsan 树是坏的**：整树 `make` 有 **10 个编译错误**，全部落在
  `test/libcore/como/core/{class,method,constructor}/main.cpp` 上 ——
  「`IClass` 没有 `GetSignature`」「cannot convert `String` to
  `const Array<IClass*>&`」。原因是上一轮给公共 `.cdl` 加了**按签名问方法**
  （B122）：release 树重编过，而 aubsan 树的测试目录里由 cdlc 生成的
  `libcore.cpp` / `_cdlc_generated_all.{h,cpp}` / `como.*.h` 还是旧的，
  与新的 `libcore.so` 配在一起就是 ABI 不一致。修法照既有那条：
  `find $OUT_PATH/test -name libcore.cpp -delete`（连带两个 `_cdlc_generated_all.*`）
  再整树 `make -j16 -k`，**0 error**；随后整树重编一次再跑全套，
  **236 二进制 / 234 passed / 0 failed / 2 skipped / 3530 例**。这一条值得单独写，
  因为「sanitizer 树是绿的」这种结论在树没重编时整个是假的。
- `test/compiler` 的 `cdlcDraftcodeOverAModuleThatNamesAnInterfaceItDoesNotHave`
  在**没有 `source build/envsetup.sh`（`LIB_PATH` 未设）**时必然失败：
  `[ERROR] MetadataUtils : The file path is null or empty` →
  `Load metadata from comort failed` → cdlc 答 255。A/B 过：把
  `MathClass.cdl` 换回 HEAD 版一样失败；带上环境之后
  `[ 83%] Built target comort` + cdlc 正常退出。**不是哪一次改坏的，是构建时少了环境。**

**二、补测：`java.lang.Math` 三个「float 的邻居」此前根本没有。**

`java.lang.Math` 有 `nextUp(float)`、`nextDown(float)`、`nextAfter(float, double)`，
这一边三个都没有（`Math::Scalb(double, int)` 早就实现了，只是没暴露，Formatter 在用）。
这一批补上，做法照本库已有的「静态方法挂在 `MathStatic::Class` 上」，**追加在接口末尾**，
既有的方法索引一个不动：

| 成员 | 这一边为什么不能拿 double 的顶替 | 实现 |
|---|---|---|
| `NextUp(Float)` / `NextDown(Float)` | 1.0f 的邻居是 1.0000001f，这个差是任何 double 收窄回 float 都办不到的；1.0d 的邻居是 2.2e-16，float 连表示都表示不了 | `nextafterf`，零单独答 ±`Float.MIN_VALUE` |
| `NextAfter(Float, Double)` | 方向是 **double**，它可以站在两个 float 之间（`nextAfter(1.0f, 1.0)` 答 1.0f 本身，答的不是"下一个 float"） | 两个数相等时答方向收窄（这样 ±0 的符号才留得住）；否则按大小挑 `nextafterf` 的朝向；任一侧 NaN 答 NaN |

真值机 `test/libcore/probes/core/math/NF142.java`（16 + 16 行），表进
`testMath`（**21 → 22 例**），元数据那条用例的 `OVERLOAD_NUMBER`
**59 → 62**（三个名字各多一个重载，1 → 2）。**32 行逐条相同，没抓到缺陷**
（这几处本来就是照 JDK 的位运算写法移植的）。

**三、变异：两组红、一组查清是等价。**

1. 去掉 `NextAfter(Float, Double)` 里 `(Double)start == direction` 那一支 →
   **3 行红**，正好是 `1.0f→1.0`、`+0→-0`、`-0→+0`；
2. `NextDown(Float)` 的零答成 `+Float.MIN_VALUE` → **2 行红**（两个零）；
3. 去掉 `NextUp(Float)` 里「负数往零走」那一支（只留 `nextafterf(f, +∞)`）→ **绿**，
   而这不是用例没写够：`nextafterf` 对负数朝 `+∞` 走本来就是**往零走**，
   也就是 nextUp 要的方向，两支本来同值。**等价变异，记在这里免得下次当成漏洞。**

**三之二、补测时撞到一处真缺陷（只在 sanitizer 里现形）。**

新加的第二条用例 `TheWholeNumberDivisionsAtTheEdgesOfTheType` 把
`floorDiv` / `floorMod` 问到类型边上（`INT_MAX` 与 `LONG_MAX`、除数 `-2`；最小整数除 `-1`），
aubsan 树立刻报出**四条有符号溢出**（`Math.h` 里 `r * y` 与 `x - q * y`）。答案一直是对的
（补码回绕后正好是 java 的答案），所以任何断言都看不出来 —— 已改用「余数」那一套写法，
详见 §5.46。`testMath` 因此 **22 → 23 例**，改后同一个用例只剩 `external/fdlibm` 里
`1 << 31` 那一条（第三方代码，既有）。

**四、这一轮新增的进度页。**

`docs/libcore/migration_status.md` 由 `tools/libcore_migration_status.py` 生成，
回答「两个 Android 树各有多少测试方法、COMO 有多少用例、哪些类对得上号」：

```
harmony-tests  642 个 .java（584 个 *Test.java）  7596 个测试方法声明  4768 个不同方法名
jsr166-tests    93 个 .java（ 91 个 *Test.java）  3408                    1391
COMO          153 个测试目录  181 个测试类  2594 个 TEST(…)  142 个类与 Android 同名
全套          236 二进制 / 233 passed / 1 failed / 2 skipped / 3524 例
```

「对得上号」只说明这一类有本地判据，**不说明覆盖了几成** —— 一个 COMO 用例常常盖住
Android 的两三条，而 Android 里大量方法这一边没有对应 API。剩下 533 个对不上号的类
按方法数排在那一页第 4 节，逐条原因仍写在本文件 §7 与那两份迁移文档里。

**全套里那一个失败是既存的抖动，不是这一批带来的**：
`bug_hunting/zeromq` 的 `ASocketThatAskedAndWasNeverAnsweredGivesEverythingBack`
在整套负载下报「eventfd 由 5 涨到 7，上限是 +1」，单跑 `--gtest_filter='ZeroMQSocket.*'`
连跑三次都是 2/2 通过。它量的是进程里 eventfd 的条数，另一个用例同时在用的 socket
会让它多算一条 —— 与 `Math` 无关，也与这一批的任何一行无关。

## 7. 尚未迁移的原因（按大类）

1. **静态方法未暴露（已部分解决）。** COMO 的 `IInteger`/`ILong`/`IByte`/
   `IShort` 只有实例方法，class object 接口原本只有 `CreateObject`。本轮
   （2026-10-11）给四个包装类各加了一个 **Class 接口**并由对应 coclass 服务
   它 —— CDL 的接口没有静态成员，所以静态方法声明在 COMO 留出来的那个接口上
   （`IntegerStatic::Class` / `LongStatic::Class` / `ByteStatic::Class` /
   `ShortStatic::Class`），调用方 `Probe` 出它再逐方法调用：

   | 类 | 已暴露的静态方法（`XxxStatic::Class`） |
   |---|---|
   | `CInteger` | `ParseInt`、`ToString`、`BitCount`、`HighestOneBit`、`LowestOneBit`、`NumberOfLeadingZeros`、`NumberOfTrailingZeros`、`Reverse`、`ReverseBytes`、`RotateLeft`、`RotateRight`、`Signum`、`Compare`、`Max`、`Min`、`Sum`、`HashCode`、`ToBinaryString`、`ToOctalString`、`ToHexString`、`ToUnsignedString`、`ToUnsignedLong`、`Decode`、`ValueOf` |
   | `CLong` | `ParseLong`、`ToString`、`BitCount`、`HighestOneBit`、`LowestOneBit`、`NumberOfLeadingZeros`、`NumberOfTrailingZeros`、`Reverse`、`ReverseBytes`、`RotateLeft`、`RotateRight`、`Signum`、`Compare`、`Max`、`Min`、`Sum`、`HashCode`、`ToBinaryString`、`ToOctalString`、`ToHexString`、`ToUnsignedString`、`Decode`、`ValueOf` |
   | `CByte` | `ParseByte`、`ToString`、`ToUnsignedInt`、`ToUnsignedLong`、`Compare`、`HashCode`、`ToHexString`、`Decode`、`ValueOf` |
   | `CShort` | `ParseShort`、`ToString`、`ReverseBytes`、`ToUnsignedInt`、`ToUnsignedLong`、`Compare`、`HashCode`、`Decode`、`ValueOf` |
   | `CBoolean` | `ParseBoolean`、`ToString`、`Compare`、`HashCode`、`LogicalAnd`、`LogicalOr`、`LogicalXor`、`ValueOf` |
   | `CFloat` | `ParseFloat`、`ToString`、`ToHexString`、`IsNaN`、`IsInfinite`、`IsFinite`、`Max`、`Min`、`Sum`、`Compare`、`HashCode`、`FloatToIntBits`、`FloatToRawIntBits`、`IntBitsToFloat`、`ValueOf` |
   | `CDouble` | `ParseDouble`、`ToString`、`ToHexString`、`IsNaN`、`IsInfinite`、`IsFinite`、`Max`、`Min`、`Sum`、`Compare`、`HashCode`、`DoubleToLongBits`、`DoubleToRawLongBits`、`LongBitsToDouble`、`ValueOf` |

   `valueOf` 与 `decode` 交回的是**对象**，声明成 `[out] I<Xxx>&& result`
   即可，与「交回一个值」的那一组是同一套路子。

   **2026-10-24 补上那五个「按无符号读」的**：`Integer`/`Long` 的
   `compareUnsigned`、`divideUnsigned`、`remainderUnsigned` 与两个
   `parseUnsignedInt`/`parseUnsignedLong`（含 radix 与自己按十的那两个形态），
   声明加在 `IntegerStatic::Class`（`core2.cdl`）与 `LongStatic::Class`
   （`core/LongClass.cdl`）上，实现在 `CInteger.cpp`/`CLong.cpp`，解析共用
   `StringUtils::ParseUnsignedInteger/ParseUnsignedLong`，一条 49 行的逐条对照
   见 §6.20（全部与 java 相同）。两处行为要先说清楚：
   - **除数为 0 答 `E_ARITHMETIC_EXCEPTION`**（java 抛 `ArithmeticException`；
     这个码本库本来就有，`BigDecimal::Divide`、`BigInteger` 的三处除法、
     `CMath::FloorDiv` 都用它 —— 我第一版误写成「本库没有这个码」而答了
     `E_ILLEGAL_ARGUMENT_EXCEPTION`，见 §6.20 末尾那条更正）；
   - **只认前导 `+`**：`parseUnsignedInt("-1")` 与 `parseUnsignedInt("4294967296")`
     都是 `E_NUMBER_FORMAT_EXCEPTION`，与 java 一样。
   **2026-10-24 又补上 `getInteger`/`getLong`**（这是这一档最后一项）：属性表是有的
   （`System::GetProperty`/`SetUnchangeableSystemProperty`，`file.separator` 这些
   就是从这里读的），读到的文本交给 `Decode`（所以 `"0x10"` 是 16、`"010"` 是 8）；
   名字为 null、名字不在表里、文本不是这样的数都答「没有对象」（java 是 null，它把
   NPE 与 NumberFormatException 都吞掉），带默认值的那一支没有答案时交回默认值。
   一条 23 行的逐条对照见 §6.21。这一档到此**没有「仍缺」了**。
   注：`ICharacter`（31 个）与 `IMath`（59 个重载）的静态方法本轮后一半
   已一并迁移到各自的 Class 接口（见下面第 6 条），实例接口只留常量。
2. **COMO 未实现。** `javax.net.ssl`、`org.xml.sax`、`java.util.zip`、
   `java.nio.channels` 等包，COMO libcore 没有对应构件。
3. **依赖 Android 平台行为。** 文件路径、`System.getProperty`、时区数据、
   ICU 行为等，需逐一甄别，尚未开始。
4. **代理相关的 Character 方法未迁移。** Android `CharacterTest` 里
   `isHighSurrogate`、`isLowSurrogate`、`isSurrogatePair`、`charCount`、
   `toCodePoint`、`codePointAt`、`toChars`、`codePointCount`、
   `offsetByCodePoints`、`reverseBytes` 等，COMO 的 `ICharacter` 没有对应
   声明，无从迁移 —— 这不是漏。
5. **jsr166 并发测试**需要 COMO 的线程/并发原语与 Java 语义一致，3408 个
   方法目前只做了少量观察，尚未批量迁移。
6. **静态方法的暴露规则（本轮确立，后续新类照此办理）**：CDL 的接口没有静态
   成员，所以 Java 的静态方法一律声明在**该 coclass 自己 namespace 下的
   `Class` 接口**上 —— `como::core::IntegerStatic::Class`、
   `BooleanStatic::Class`、`FloatStatic::Class`、`DoubleStatic::Class`、
   `ByteStatic::Class`、`ShortStatic::Class`、`LongStatic::Class`，由对应
   coclass 一并服务它，调用方 `Probe` 出来再逐方法调用。几条要点：
   (a) `Class` 这个名字一个 namespace 里只能有一份，所以每个 coclass 各自
   开一个 namespace；
   (b) 一个 `Class` 接口只放它自己那个 coclass 的静态方法，不混放；
   (c) 交回对象的方法声明成 `[out] I<Xxx>&& result`（`valueOf`、`decode`
   就是这样），交回值的声明成 `[out] <Type>& result`，两者可以同接口共存。
   两个踩到的坑，其实是同一个根因的两面 —— **cdlc 单遍解析：一个类型名要么此前
   已经声明过，要么在此前被前向声明过**：
   (d) CDL 里 out 参数的接口名要写全限定（`como::core::IBoolean`）—— 嵌套
   namespace 不向上查外层，写短名 cdlc 报 "was not declared in this scope"；
   (e) 新 `Class` 接口的 `include` 要排在**它自己引用的那个接口**之后 —— 同一个
   错，另一种触发方式。`ByteClass.cdl` 挪到 core.cdl 最前面（早于 `IByte.cdl`）
   → rc=255，`ByteClass.cdl [line 143, column 15] Type "como::core::IByte" was
   not declared in this scope`，那一行正是 `Decode` 的
   `[out] como::core::IByte&& result`；紧跟在 `IByte.cdl` 之后、或像树里这样放
   末尾 → rc=0；`MathClass.cdl` 挪到最前面也是 rc=0，因为它一个接口都不引用。
   **这不是死约束**：COMO CDL 支持**接口前向声明**，写一句没有体的
   `interface como::core::IByte;`（文件作用域，全限定），或在该 namespace 里写
   短名 `interface IByte;`，这个名字就算先声明过了，include 放哪里都行 —— 实测
   两种写法配「挪到最前面」都是 rc=0。前向声明本身不改变生成物：只加它、不动
   include 顺序，674 个生成文件与基线**逐字节相同**（它只是声明名字，不产生接
   口、不改元数据）。样例是 docs/sample/ISatellite.cdl:19 与 IPlanet.cdl:25 ——
   两个互相引用的接口正是靠它打破循环（注意 SolarSystem.cdl 里
   `interface ISun;` 是 coclass 体内的接口列表，不是前向声明）。
   **但挪动 include 本身有代价**：接口在元数据里的顺序随之改变、接口索引跟着
   变，生成物有 3 个文件、33482 行不同。所以树里保持「八个 Class 放末尾」不动
   —— 它们一共引用 `IByte` / `IShort` / `IInteger` / `ILong` / `IBoolean` /
   `IDouble` / `IFloat` 好几个，放末尾一定安全。
   另：改完 CDL 之后，测试目录里的生成头不会自己刷新 —— 要删掉该测试目录下的
   `libcore.cpp` 再 make（`GENERATED_SOURCES` 只列了这一个文件，cdlc 靠它
   被触发），否则编的还是旧接口。
   **`ICharacter` 与 `IMath` 已按新规则迁移（2026-10-11 同一轮的后一半）**：
   `ICharacter` 的 31 个静态方法搬到 `como::core::CharacterStatic::Class`，
   `IMath` 的全部方法（59 个重载）搬到 `como::core::MathStatic::Class`，两个
   coclass 各多服务一个接口。常量不动 —— `MIN_RADIX`/`MAX_CODE_POINT`/方向性
   那一批留在 `ICharacter`，`E`/`PI` 留在 `IMath`，与 Byte 那六个类「常量留在
   实例接口」的既有做法一致，实例接口就此只剩常量。调用方改的是取接口的那
   一行（`CharacterStatic::Class::Probe(对象)`），方法调用本身一字未动。
   **仍未做的同类（本轮只做了包装类、Boolean/Float/Double 与 Character/Math）**：
   `ISystem`（两个时钟）、`IModifier`（全部）、`IClass`（`forName` 与内建类型
   查询）—— 这三者仍把静态成员声明在实例接口上，是同一件事的剩余部分，属
   项目层面决定；`CString` 的 `valueOf`、`format`、`join`、`copyValueOf`；
   `CSystem` 的 24 个静态（其中 `getProperty`/`getenv`/`lineSeparator` 依赖
   COMO 没有的属性表与环境）；`CCharacter` 的代理/码点那批（见第 4 条）；
   `addExact`/`multiplyExact` 等「精确算术」（Java 放在包装类里，COMO 刻意
   不收，说明写在 MathClass.cdl）；`StrictMath` 在 COMO 里没有对应 coclass。
7. **`ArrayListTest` 里 12 个方法迁不过来（本轮逐条查过，不是漏）**，分三小类：
   - **Java 8 及以后的默认方法 / 流式 API**：`test_forEach`、`test_forEach_NPE`、
     `test_forEach_CME`、`test_forEach_CME_onLastElement`、
     `test_forEachRemaining_iterator`、`test_spliterator`、
     `test_spliterator_CME`、`test_removeIf`、`test_sublist_spliterator` ——
     COMO 没有 `Consumer` / `Predicate` / `Spliterator`，`IIterator` 只有
     `HasNext/Next/Remove`（gap 文档 G-11 记着）。其中 forEach 的 CME 那两条，
     既有用例里有一个弱近似（迭代中改表 → `Next` 答 CME），语义等价但不是同一个
     API，不算迁移。
   - **靠子类化才能构造的场景**：`test_removeRange` / `test_removeRangeII`
     （`RemoveRange` 是 protected，不在 `IArrayList`/`IList` 契约上）、
     `test_override_size`、`test_subclassing`（要覆写 `size()`/`add()` 并让实现
     走虚分派，而 COMO 的对象由 `CArrayList::New` 反射创建）—— 缺陷本身经
     `SubList(...)->Clear()` 走到了，见 §5.6。
   - **靠「源集合边问边缩」制造竞态**：`testConstructorWithConcurrentCollection`、
     `testAddAllWithConcurrentCollection`、
     `testAddAllAtPositionWithConcurrentCollection` —— 需要在测试端匿名派生
     `HashSet` 并覆写 `size()`；且 COMO 的 `Constructor(ICollection*)` 与
     `AddAll` 只读 `ToArray()`，根本不问 `GetSize()`，这条竞态分支构造不出来。
8. **`HashtableTest` / `LinkedHashMapTest` 里不迁的部分（本轮）**：
   - **Java 8 的默认方法与流式 API**：`Hashtable` 的 `test_forEach` ×3、
     `LinkedHashMap` 的 ×3 与三个 `test_spliterator_*` —— COMO 的 `IMap.cdl`
     没有 `ForEach`，util 侧也没有 `Spliterator` 类型。
   - **要覆写 protected 成员才能观测的**：`Hashtable.test_rehash`（`Rehash()` 是
     `protected void` 且**非 virtual**）、`LinkedHashMap` 的三个
     `removeEldestEntry` 相关（它只是 `protected virtual`，经 CDL 生成的
     `CLinkedHashMap` 无从覆写）。
   - **依赖 Java 监视器语义的并发段**：`Hashtable` 的 `test_isEmpty`、
     `test_size`、`test_keySet_subtest0` 里各有一段「10000 次 `synchronized(ht)`
     下 size 恒为 1」的赛跑 —— COMO 只有逐方法 `AutoLock(this)`，没有 Java 那种
     可重入监视器 + 显式 `synchronized` 块的对应物，这一段没有迁。
   - **依赖测试端匿名子类/桩的**：`LinkedHashMap.test_putAll_Ljava_util_Map_Null`
     需要一个「`size()` 答 10 而 `entrySet()` 答 null」的 `IMap` 桩 —— 判定为
     本批最可能一发命中的（见 §8），本轮没做。
9. **`FileTest` 的 `test_toURL` / `test_toURL2` 迁不过来（本轮）**：COMO 有
   `como::net::IURL` 这个接口，但**没有任何 coclass 服务它** —— `IURL.cdl` 自己就写着
   那些方法需要 `IURLConnection`、`IInputStream` 与 `IURLStreamHandlerFactory`，三者都没有。
   所以 `File::ToURL()` 交不出东西：本轮把它改成**拒绝**
   （`E_UNSUPPORTED_OPERATION_EXCEPTION`），而不是原先那种「答 NOERROR 而出参一个字都没写」。
   `test_toURI` / `test_toURI2` 反过来是能迁的，本轮迁了，见 §3.7 与 §5.11。
10. **`PropertiesTest` 的 `test_loadFromXML` 迁不过来（本轮）**：读 XML 要有解析器，
    COMO 树里没有（`external/` 下没有 expat，全树也没有别的 XML 读法），所以
    `loadFromXML()` 交不出东西。本轮把它从「答 NOERROR 而什么都没读」改成**拒绝**
    （`E_UNSUPPORTED_OPERATION_EXCEPTION`），与 §5.11 的 `File::ToURL` 同一处理。
    `test_storeToXML` 那一半反过来是能迁的，本轮迁了 5 例，见 §5.12。
11. **`HashMapTest` 里不迁的部分（本轮）**：`test_forEach` ×3 与三个
   `test_spliterator_*`（无 `ForEach`、无 Spliterator）；`testSerializationSelf`
   （COMO 没有 Java 序列化）；`test_putAllLjava_util_Map_Null` 与
   `test_putAllLjava_util_Map` 里的 `MockMap`（要测试端桩 `IMap`）；
   `test_removeLjava_lang_Object` 里 32768 项的树化/反树化（要一个「哈希相同但不
   相等」的键类）；`test_getLjava_lang_Object` 里 HARMONY-206 的 `ReusableKey`
   （要可变键）。另：`HashSetTest` 的 18 个方法核对过一遍，`add`/`remove`/
   `contains`/null/迭代器/克隆/equals/批量操作/大规模这九处语义已被现有 18 例覆盖
   （`TestAddContainsAndRemove`、`TestNullIsAnElement`、`TestBulkOperations`、
   `TestEqualsAndHashCode`、`TestTheCloneIsASetOfItsOwn` 等），本轮不重复迁；
   剩下不迁的是 `test_Serialization`（无序列化）、`test_forEach` ×3、
   `test_spliterator`（无对应类型）。
12. **`jsr166` 里迁不过来的那一大部分（本轮按目录推进，逐类状态见
   `docs/libcore/jsr166_tests_migration.md`）**：COMO 只有 7 个并发类
   （AtomicBoolean/AtomicInteger/AtomicLong/ConcurrentHashMap/ConcurrentLinkedQueue/
   LockSupport/ThreadLocalRandom），jsr166-tests 93 个文件里能对上的只有五个。其中
   **`ThreadLocalRandom` 只有接口 `IThreadLocalRandom` 而没有 coclass**（`CThreadLocalRandom`
   在生成物里根本不存在，`ThreadLocalRandom` 那个类也没有注册），**`LockSupport.cpp` 有源码
   但 cdl 里没有 `ILockSupport`**，两者都**无法实例化**，一个用例都写不了。本轮已按目录把
   `ConcurrentLinkedQueueTest`（38 方法）、`ConcurrentHashMapTest`（54）、三个
   `Atomic*Test`（50）、`LinkedListTest`（46）与 `ThreadLocalTest`（3）迁完并跑通，
   修掉 5 个实现缺陷；不适用与未迁的原因逐条记在
   `docs/libcore/jsr166_tests_migration.md`。

9. **本轮（第三十批）逐类查过「真值机搭不搭得起来」（结论写在这里，省得后面几轮
   重头试一遍）**：
   - `CStack` **能**：`java/util/Stack.java` 与它 extends 的 `Vector.java`（第二十五批
     拷过）一起换 package 名就编过。已按真值逐条核过，无缺陷。
   - `CDate` **能**：`java/util/Date.java` 加整套 `sun.util.calendar`（7 个文件）换
     package 名，再补三处（见 §6.11）就编过。已迁 6 例。
   - `CBigInteger` **不能**：`libcore/luni/.../java/math/BigInteger.java` 的算术全在
     `java.math.BigInt` 上，而 `BigInt` 走 `NativeBN`（native，OpenSSL 的 BN），
     `libcore.util.NativeAllocationRegistry` 也是同一回事 —— **拷出来跑不起来**。
     要真值只能退回桌面 JDK 的 `java.math.BigInteger`，而 COMO 这一份是照 harmony
     那一版手写的，两者不是同一份实现；既有 66 例又已经把 `BigIntegerTest` 的 32 个
     方法（含构造器边界、进制、数组、素数、被拒的那一族）都盖住了，所以没做。
   - `CLocale` **只有一半**：`java/util/Locale.java` 加 `sun.util.locale`（ojluni，
     纯 Java）能编，但 `libcore.icu.ICU` 只能留桩；而 ICU 那十个方法
     （`getDisplay{Language,Script,Country,Variant}`、`getISO3{Language,Country}`、
     `getISO{Countries,Languages}`、`getAvailableLocales`、`setDefaultLocale`）
     **正好是 harmony `LocaleTest` 27 个方法里那 14 个要问的**。剩下 13 个（三个
     构造器、clone、equals、getLanguage/getCountry/getVariant、toString、hashCode、
     ROOT、getDefault/setDefault）真值拿得到，但既有 19 例全盖住了。
   - `CSimpleDateFormat` **不能**：`import android.icu.text.*`（它自己那个
     `android.icu.text.SimpleDateFormat` 就是拿来干活的，字段的类型也在那边），而这棵树
     里**根本没有 android.icu** —— 它是独立的
     framework jar，`/home/xilong/Android80` 下只有 libcore 与 ojluni，连源码都没有。
   - `CDecimalFormatSymbols` **不能**：`import libcore.icu.LocaleData` +
     `libcore.icu.ICU`，格式化符号（小数点、分组号、货币号…）最终落在 ICU 的数据上；
     桩出来就是自己编数据，那不是真值。

10. **`CSimpleTimeZone` 的真值机搭得起来（本轮第十一台，见 §6.12）**：
    `java/util/SimpleTimeZone.java` 与 `java/util/TimeZone.java` 换 package 名，再把整套
    `sun.util.calendar`（7 个文件）带上换 package 名，最后给 `TimeZone.java` 那四个外部
    依赖各写一个抛异常的桩就编过。**关键是把 `sun.util.calendar` 整套带上** ——
    `SimpleTimeZone` 数日子全在它上面（`AbstractCalendar.getNthDayOfWeek`、
    `BaseCalendar.getFixedDate`），而它自己是纯 Java、换 package 名就能编。

11. **`CGregorianCalendar` 的真值机搭得起来（本轮第十二台，见 §6.13）**：在第十一台
    那套 `sun.util.calendar` 之上再加 `Calendar.java` 与 `GregorianCalendar.java` 两个
    类（换 package 名），另配三个桩 —— `libcore.icu.LocaleData`（**要给出数**：一周从
    哪天起、第一周最少几天，每个 Calendar 一进门就问）、`libcore.util.ZoneInfo`
    （只为那两处 `instanceof`，从来不实例化）、`CalendarDataUtility`（改放到自己一个
    包里，只为 `getDisplayName` 那种 ICU 名字）。**关键是父类也要拷过来**：
    `GregorianCalendar` 的地基全在 `Calendar.java` 里（字段表、`Complete`、
    `ComputeFields` 的调度）。`sun.util.calendar` 里的 `java.util.TimeZone` 要一并
    换成拷过来的那一份。

12. **`StrictMathTest`（56 个方法）不是「没做」，是「无处可迁」，但函数内容已经被钉住（2026-10-28 查清）**：
    COMO 里没有 `CStrictMath`（`java.lang.StrictMath` 这一边没有对应构件），所以那 56 个
    `test_xxx` 一个也挂不上去。可是逐条看下来，**56 个方法要问的函数，`MathStatic::Class`
    现在一个不缺** —— 那些方法名就是 java 的成员名，`test_nextAfter_FD`、`test_scalb_FI`
    这几条要问的正是 §6.97、§6.98 刚补上的。所以它们的函数内容由 `testMath` 覆盖，
    而且比 harmony 那一批更严：harmony 的断言多半是「取一个看看」，这边按**位**比。

    | `StrictMathTest` 里的方法 | COMO 成员 | 覆盖它的用例（`testMath`） |
    |---|---|---|
    | `absD/F/I/J` | `Abs`（四个重载） | `TestAbs`、`TheLeastIntegerHasNoAbsoluteValueThatFits` |
    | `acosD`、`asinD`、`atanD`、`atan2DD`、`cosD`、`sinD`、`tanD`、`cosh_D`、`sinh_D`、`tanh_D`、`toRadiansD`、`toDegreesD` | 同名 | `TestTrigonometry` |
    | `cbrt_D`、`expD`、`expm1_D`、`logD`、`log10_D`、`log1p_D`、`powDD`、`sqrtD`、`hypot_DD` | 同名 | `TestExponentialAndLogarithm` |
    | `ceilD`、`floorD`、`rintD`、`roundD`、`roundF` | 同名 | `TestRounding`、`RoundingGoesTowardsTheGreaterNumber`、`TiesAreSettledTowardsTheEvenNumber` |
    | `copySign_DD`、`copySign_FF` | `CopySign`（两个重载） | `ASignTakenFromOneNumberAndGivenToAnother` |
    | `getExponent_D`、`getExponent_F`、`IEEEremainderDD`、`ulp_D`、`ulp_f` | 同名 | `TestIeeeRemainderAndBits` |
    | `maxDD`、`maxFF`、`maxII`、`maxJJ`、`min` 那四个 | `Max`/`Min`（各四个重载） | `TestMinMax`、`TheLeastOfTwoNumbersWhereOneIsNotANumber`、`TheLeastAndGreatestOfTheTwoZeros` |
    | `nextAfter_DD`、`nextAfter_FD`、`nextUp_D`、`nextUp_F`、`nextDown_D`、`nextDown_F` | 同名（六个） | `WhatJavaAnswersOfEachNumberAndOfEachWhole`、`TheFloatNextToOneOfThemAndTheOneTowardsADouble` |
    | `scalb_DI`、`scalb_FI` | `Scalb`（两个重载） | `ThePowerOfTwoScalingsOfBothKinds` |
    | `signum_D`、`signum_F` | `Signum`（两个重载） | `TestSignum`、`WhatIsAskedOfTheSignOfANumber` |
    | `random` | `Random` | `TestRandom` |

    所以这一档的处理是**记录而不是迁移**：真要迁，得到的就是上面这十一行已经有的东西，
    逐方法搬过来只会把同一批断言再写一遍，而且写得更松。**若以后有人加 `CStrictMath`，
    这 56 个方法可以整批搬过去**，那时它们就有地方挂了。

13. **从来没在任何测试源码里被点名的 30 个 coclass（2026-10-28 数出来的，逐个定性）**：
    口径是「188 个 coclass 里，`test/libcore`、`test/bug_hunting`、`test/stress` 的 .cpp
    一个都没提到它」。**这只是「没被点名」，不等于「没被走到」** —— 例如
    `CFDBigInteger` 是 `BigDecimal`/`FloatingDecimal` 的用例间接走到的（§6.50 那张 58 行
    的真值就是它），`CAttributedCharacterIteratorAttribute` 由 MessageFormat 的用例走到。
    真正没测的按原因分四组：

    | 组 | 类 | 为什么没测 |
    |---|---|---|
    | 系统调用结构 | `CStructAddrinfo`、`CStructCapUserData`、`CStructCapUserHeader`、`CStructFlock`、`CStructGroupReq`、`CStructGroupSourceReq`、`CStructIfaddrs`、`CStructLinger`、`CStructPasswd`、`CStructPollfd`、`CStructStat`、`CStructStatVfs`、`CStructTimeval`、`CStructUcred`、`CStructUtsname`（15 个） | java 里没有对应类（它直接调 native），本库把它们做成 coclass 是为了跨 RPC 传；**测它们等于测生成的 getter/setter**，没有一条来自 java 的期望可对 |
    | 要真内核/真 socket | `CSocketOptions`、`CSocketTagger` | 前者要一条真 socket 才谈得上选项，后者是 libcore 的 socket 打标（要 iptables/root）；不在单测范围 |
    | 守卫与权限（语义未定） | `CBlockGuard`、`CCloseGuard`、`CPermissions`、`CPropertyPermission`、`CGetPropertyAction` | `CPermissions` 这一边是「一律放行」的草稿（§8 第 3 条），**要测就得先把语义定下来**；`CCloseGuard` 报的是「没关就回收」，需要一个能观察到的出口；`CBlockGuard` 是 libcore 的政策钩子，本库没有接上 |
    | 内部件 | `CICU`、`CLocaleData`、`CTimeZoneNames`、`CLibcore`、`COs`、`CPathClassLoader`、`CReporter` | ICU 数据层（真值在 icu4c 里，要另外搭）、加载器、行缓冲、上报器 —— 它们是别的类的零件，没有自己的契约 |

    这一组**不列入「待迁」**：`java.*` 那一侧没有同名测试类可对（§3 与
    `migration_status.md` 的 533 个里也没有它们的对应物）。真要测，得先写出「本库自己的
    契约」，那是另一件事。

14. **`String2Test`（65 个方法）：C++ 面搬了一部分，coclass 面在 §6.102 之后也补上了（2026-10-29，两批）**：
    COMO 的 `IString` 只有 5 个方法（`CompareTo`/`GetCharAt`/`GetLength`/`SubSequence`/`ToString`），
    所以那 65 个方法挂不到 coclass 上；但 C++ 的 `String`（`como/runtime/type/comostring.h`）
    有其中一大半，于是**把断言整段搬到了 `testRuntimeString`**（那个二进制测的就是 C++ 的 `String`）：

    | 从 `String2Test` 搬来的方法 | 落在 `testRuntimeString` 的哪一例 |
    |---|---|
    | `test_compareToLjava_lang_String` | `StringTheWayJavaHasIt.ComparingTwoOfThem` |
    | `test_compareToIgnoreCaseLjava_lang_String` | `ComparingWithoutCase` |
    | `test_replaceCC` | `ChangingOneCharacterEverywhere` |
    | `test_trim` | `TrimmingWhatIsAtTheEnds` |
    | `test_toLowerCase`、`test_toUpperCase`（ASCII 那半边） | `BothCases`、`WhatCaseBeyondAsciiAnswers` |
    | `test_charAtI`、`test_substringI`、`test_substringII`、`test_length` | `TakingItApartByCharacter` |
    | `test_toCharArray`、`test_Constructor$CII` | `ATextMadeOutOfAnArrayAndAskedForItsCharsBack`（§6.105，coclass 面） |
    | `test_indexOf*` 四个、`test_lastIndexOf*` 四个、`test_startsWith*` 两个、`test_endsWith` | 同一天加的 `StringSearch.*` 三例（见 B130） |

    **第二批（同一天，§6.102）**：把 `IString` 从 5 个方法长到 24 个（indexOf /
    lastIndexOf / startsWith / endsWith / contains / isEmpty / trim / toLowerCase /
    toUpperCase / replace ×2 / substring ×2 / equalsIgnoreCase / compareToIgnoreCase /
    regionMatches ×2），于是 `String2Test` 里那 65 个方法**在 coclass 面也有了落点**，
    判据是 `testCString` 的两张真值表（3969 + 8000 行）。下表「搬到 C++ 面」的那几行，
    现在两边都有判据了。

    剩下的按原因不迁（逐类写明，不是静默丢掉）：

    - **已经补上的**（2026-10-29 之后不再是「没对应物」）：`toCharArray`（§6.105）、
      两个「从字符数组造」的构造器（§6.105）、`valueOf` 九个与 `copyValueOf` 两个
      （§6.106 的 `StringStatic::Class`）、`regionMatches` 两个（§6.102）。
    - **没有对应物**：`intern`、`contentEquals`、`format`（在 `Formatter` 那一族）；
      「从 StringBuffer 造」的构造器（`IStringBuffer` 不是 `ICharSequence`）。
    - **问的是编码**：`getBytes` 四个 —— 那是 Charset 的事。
    - **两边的契约本来就不同**：`hashCode`（java 31 进制按 UTF-16 码元，这一边是字节哈希）；
      `substring`/`charAt` 越界（java 抛，这一边夹住 —— 见 §5.46 与 B111 记的那条）；
      「同一个对象」那几条（`substring(0) == this`、`concat` 总是新建）是优化不是承诺。
    - **没有 locale 参数**：`toLowerCase(Locale)`、`toUpperCase(Locale)`、以及
      `compareToIgnoreCase` 里那段 `tr` 的 locale 用例。
    - **SpecialCasing 没做**：`"\u00df".toUpperCase()` 在 java 是 `"SS"`，这一边答它自己
      —— 记在 known-issues **B131**，用例里只钉住两边一致的那一半。

15. **「实现了却没人能调」这一次是系统查过的（2026-10-29）**：把 57 个 coclass 头文件里的
    `ECode Xxx::Member(` 和它们服务的接口声明逐一对了一遍，**31 个类**头一眼看过去有
    「接口上没有的方法」（`CMath` 43 个、`CInteger` 31 个、`CCharacter` 31 个、
    `CLong` 30 个、`CFloat`/`CDouble` 各 15 个、`CShort`/`CByte` 各 11 个、
    `CBoolean` 10 个……）。逐个查下来，**它们全是「静态成员的 Class 接口」**：
    `MathStatic::Class`、`IIntegerClass`、`ICharacterClass`（`CharacterClass.cdl`，
    31 个方法一个不多一个不少，与 `CCharacter.cpp` 的 31 个正好对上）、
    `IFloatClass` 之类 —— 也就是说这些方法的**唯一入口**就是那个 Class 接口，
    从 coclass 那边看是「接口上没有」，从 `Probe` 那边看一个都不缺。剩下几个
    （`CString::Equals`/`GetHashCode`、`CURI`、`CChar`、`CInetAddress`）挂在
    `IObject`/`IInterface` 上，本来就不该在各自的接口里再声明一次。

    所以**这一族到此为止没有缺口了**：`IString`（§6.102）是最后一个真正
    「实现了、写了注释、就是没露出来」的地方。查法也留在这里：拿头文件里的
    `ECode` 方法名减掉「该 coclass 服务的接口 + 它们的 `*Class` 接口 + `IObject`」
    的成员名，剩下的就是候选，再逐个看它是不是 `IObject` 那一族。
16. **`java.nio.charset` 的两族（2026-10-30，见 §6.108）。**
    `CharsetTest` 的 71 个方法里迁了 53 个（含两张编解码表），剩下的 18 个分成两族：
    **要自己造 `Charset` 子类**的（`testConstructor_*`、`testAliases_*` 与那几个
    「编码器为 null」「解码器为 null」的 mock 用例）与**当时以为要注册 `CharsetProvider`** 的四个。
    **2026-11-01 再核过，账要分成两半**：真正用 `SettableCharsetProvider` 的是四个
    `*Provider` 一族（`testIsSupported_And_ForName_NormalProvider`、
    `testAvailableCharsets_NormalProvider`、`testForName_DuplicateWithBuiltInCharset`、
    `testForName_withProviderWithRecursiveCall`），它们**仍然要一层可替换的 provider 查找**
    （java 从 `ServiceLoader` 拿、harmony 靠它自己的 `SettableCharsetProvider`），
    这一侧没有，为一个用例在生产代码里加一个全局可替换的查找不是办法；
    而当时一并算进这一族的 `testIsRegistered` 与 `testRegisteredCharsets` **不要 provider** ——
    ojluni 的 `isRegistered()` 就是名字规则（`Charset.java:743`），两条的账已结清（§6.148）。
    另：UTF-32 那一族与 java 的字节序/BOM 规则不同（五处），两个 `X-UTF-32*` 名字不存在，
    记在 known-issues **B141**。

17. **`java.nio.charset` 的编解码器类（2026-10-30，见 §6.110）。**
    `CharsetDecoderTest`（28 个方法）与 `CharsetEncoderTest`（29 个）里，能问容器契约的都迁了；
    剩下的三类：`testCharsetDecoder`/`testCharsetEncoderCharsetfloatfloat*` 与 `testImpl*`（要自己派生
    `CharsetDecoder`/`CharsetEncoder` 实现 `DecodeLoop`/`EncodeLoop`，是 mock 地基）；
    `testDecodeCharBufferByteBuffer*Exception` 那八个（要造只读输出缓冲与「半个字符」的输入，
    属于字符集映射本身）；以及各字符集自己的子类（`UTF8CharsetDecoderTest` 之类）里
    「这段字节应该解出这些字符」的映射表。**映射表那一块已于 2026-11-01 补齐**（§6.110
    后半的 UTF-8 样例、单字节解码全表、UTF-16 四家往返，加上 §6.138 的 GB18030、编码方向
    全表与每字符字节数）；**`testImpl*` 那十个（§6.139）、构造器参数那一对（§6.140，顺手修掉
    B174）、stepwise 的 unmappable 三档 / malfunction / 中途断掉（§6.141）、非法状态那族的另半边
    （§6.142）也已于同日补齐**。`java.nio.charset` 的编解码器两个测试类到此问完：29+28 个方法里，
    迁不了的只剩要 `CharsetProvider` 注册的那四个（§7.16）。

18. **`java.nio` 的缓冲族：9 个主类与 51 个变体文件的登记（2026-11-01）。**
    harmony `tests/java/nio` 根下与缓冲有关的 60 个文件此前只以覆盖决定的形式散在 §6.34/§6.35/
    §6.42 里，没有按名字登记。按 jsr166 §4.34 的同一做法补上：

    - **9 个主类**（`AbstractBufferTest` 13、`ByteBufferTest` 54、`CharBufferTest` 41、
      `Double/Float/Long/ShortBufferTest` 各 22–23、`ByteOrderTest` 2，共约 240 个方法）：
      由 `testTypedBuffers`（23 例，**每例 `RUN_EACH_KIND` 跨七种类型各问一遍**共享契约：
      allocate/wrap/相对与绝对 get/put/整段搬运/slice/duplicate/asReadOnly/mark/reset/clear/
      compact/序/相等与哈希/一张对照 java 的 run 表）+ `bytebufferviews`（15 例，字节缓冲上的
      七种视图）+ `directbytebuffer`（9 例）+ `testMappedByteBuffer`（§6.143）盖住。
      `ByteOrderTest` 的两个常量之问由 `WhatJavaAnswersAboutTheOrder…` 那一例盖住。
    - **51 个变体文件**（`Heap`×7、`Direct`×7、`ReadOnly`×22、`Slice`×4、`Duplicate`×3、
      `Wrapped`×8，合计自有方法约 75 个）：**零方法或极少自有方法，构造器里换个供应商复用
      主测试类**——ReadOnly 的 41 个自有方法问的全是「写被拒」，由
      `AsReadOnlyBufferRefusesWriting`（每类型跑一遍）与视图用例盖住；Slice/Duplicate 由
      `SliceIsWhatIsLeftOfIt` / `DuplicateSharesTheContentsButNotThePlace` 盖住；Heap/Direct/Wrapped
      三个族由 `Allocate` / `AllocateDirect` / `Wrap` 三条入口各自的用例盖住。
    - 通道族（`channels/` **36 个文件**——§7.18 初稿写的 21 是漏数）按子族给去向：
      `IFileChannel` 2026-11-01 已从「只有 `Close` 的桩」长到 **18 个方法**
      （`Close`/`IsOpen`/`Read`×2/`Write`×2/`GetPosition`/`SetPosition`/`GetSize`/`Truncate`/`Force`/`Map`/
      `Lock`×2/`TryLock`×2/`TransferTo`/`TransferFrom`，§6.144/§6.151/§6.153/§6.154/§6.155），
      `testFileChannel` **23 例**盖住这 18 个方法的面；`FileChannelTest`
      126 个方法里**能落在这面上的都问了**，仍不迁的按子族列清：
      **锁定** 15 个——**2026-11-01 已迁**：`IFileLock` 与通道四个锁问（§6.154）落地后由
      `testFileChannel` 的五例盖住（整文件锁、run 与重叠界线、两把共享锁、关闭放锁），
      `FileLockTest` 8 与 `FileChannelLockingTest` 6 的核同在这五例里（锁本身的 `IsValid`/
      `IsShared`/`Overlaps`/`GetPosition`/`GetSize`/`Unlock`）；
      **通道间传递** 23 个——**2026-11-01 已迁**：`TransferTo`/`TransferFrom`（§6.155）落地后由
      `testFileChannel` 的四例盖住（两侧位置、非零目标位置、尾部与 0、五种拒绝）；
      参数收 `IFileChannel`（这一棵树只有一种通道），契约里写明这处适配、
      **`map`** 10 个——**2026-11-01 已迁**：`IFileChannel.Map`（§6.153）落地后由
      `testFileChannel` 的五例盖住（读写映射、非零位置、只读、私有、五种拒绝），
      不再是「结构性不迁」；其余约 9 个是构造器之外的杂项与内部夹具；
      **socket 与 selector 族**（`DatagramChannelTest` 132、`SocketChannelTest` 108、
      `ServerSocketChannelTest` 34、`SelectorTest` 20、`PipeTest` 3、`ChannelsTest` 19、
      `SinkChannelTest` 17、`SelectionKeyTest` 16、`SourceChannelTest` 14）：
      **2026-11-01 起不再是零** —— 阻塞式 `SocketChannel` 已实现（§6.156，新目录 5 例盖住
      连接/收发/地端/关闭/五种拒绝），地基 `IoBridge`（Socket/Bind/Connect/Read/Write/
      Recvfrom/Sendto/Poll）本来就在；      **至 2026-11-02 已全部补上**：非阻塞（§6.165 的 `ConfigureBlocking`）与
      多路复用（§6.166 的 `Selector`/`SelectionKey`，poll 之上、键集与就绪集、§6.167 的 `wakeup`）、
      散射聚集（§6.163）、套接字选项（§6.164）、半关闭（§6.162）、`DatagramChannel`（§6.158）、
      `Pipe`（§6.159）、`Channels` 助手（§6.161）；
      套接字选项、半关闭、`DatagramChannel`、`Pipe`、`Channels` 助手——
      **`ServerSocketChannel` 已于同日补上**（§6.157：`Bind` 绑上即等、`Accept` 把连接
      交给 `SocketChannel` 收编，同目录三例）；
      **18 个 `*Exception*Test`**（每个 2–3 个方法）测的是 java 异常类的形状，这一侧是 ECode，不适用；
      另有 3 个 mock 类与 `MapModeTest` 是夹具，不是用例。


### 7.19 整类缺失的清单：按依赖排，以及各自的阻断（2026-11-02）

`java/util` 与 `java/lang` 剩下的都是**这一侧没有实现**的类，不是漏测。逐个探过地基，按「能不能
现在就做」排序：

| 类 | 状态 | 阻断/地基 |
|---|---|---|
| `Timer` / `TimerTask` | **可做**（建议下一批） | 地基齐：`como/core/Thread.h`、`CPriorityQueue`；要做的是调度循环与时序用例 |
| `Scanner` | 可做但工作量大 | `IReader`、`como/util/regex` 都在；java 8 的方法面很宽，需一轮完整投入 |
| `ResourceBundle` 族 | 需先设计 | `IProperties` 有，但 `getBundle` 的**类加载 + locale 回退链**要一并定 |
| `WeakHashMap` | **被阻断** | 这一侧**没有 `java.lang.ref` 子系统**（`Reference`/`ReferenceQueue`/`WeakReference`）；先建引用栈，属独立组件 |
| `EnumMap` / `EnumSet` | **被阻断** | 这一侧**没有 `java.lang.Enum`**（`IEnum` 是 `IDictionary` 的遗留，不是 java 枚举）；要靠反射取枚举常量 |
| 18 个异常类 | **模型差异，不做** | 这一侧用 `ECode` 表达失败（`Exceptions.cdl` 里是一组常量），不建异常对象；迁过来只会是空壳 |

**结论**：`Timer` 是唯一「地基齐、可一轮做完」的一个；`Scanner` 与 `ResourceBundle` 需各占一轮；
`WeakHashMap` 与 `EnumMap`/`EnumSet` 取决于是否要先建引用栈与枚举——**这是项目层面的取舍，不是
测试迁移的缺口**。

## 8. 发现但尚未修改的（需项目层面决定）

0-1. ~~**`SecureRandom` 在这个树里根本构造不出来**~~ —— **2026-11-01 已补上 supplier 层**
   （见 §6.145：`Sha1PrngSpi` + `CryptoProviderService`/`CryptoProvider` + 默认注册；
   `testSecureRandom` 的六条契约去掉 `GTEST_SKIP` 改成硬断言，并加两条，8/8 全绿）。
   `java.security.SecureRandom` 的整个类都在（`GetInstance` 三式、`GetProvider`、
   `SetSeed` 两式、`GenerateSeed`、`NextBytes` 从 `Random` 继承），但**一次也造不出来**：
   `SecureRandom::GetDefaultPRNG` 先问「有没有哪个 provider 提供一种叫 `CSecureRandom` 的
   算法」（`GetPrngAlgorithm`），没有就答 `E_ILLEGAL_STATE_EXCEPTION`。而这个树里：

   - `Providers::GetProviderList()` **一开始是空的**，没有任何地方注册默认 provider；
   - 全树**没有一个 coclass 实现 `IProvider`/`IProviderService`**，也没有任何
     `SecureRandomSpi` 的实现（`libcore/inc/como/security/SecureRandomSpi.h` 只有抽象基类，
     `grep -rn "ISecureRandomSpi" libcore/src` 只命中基类本身）。

   于是 `CSecureRandom::New()` 一律失败，java 里 `new SecureRandom()` 则永远成功（平台自带
   一个 provider）。**这不是「实现写错了」，而是缺一整层**：要让它工作，至少要
   (a) 一个 SPI 实现（`/dev/urandom`／`getrandom(2)`，或 Android 那个 SHA-1 的
   `SHA1PRNG`），(b) 一个 `IProvider` 与它下面的 `IProviderService` coclass，
   (c) 一处默认注册。那是功能开发，不是修 bug，所以**没有动**。

   判据先落下来了：新建 `test/libcore/como/security/securerandom`（6 个用例，
   `testSecureRandom`），把 java 的契约逐条写住 —— 同一个种子两次跑出同一串、另一个种子
   跑出另一串、重新播种会从头开始、`GenerateSeed(n)` 就是 n 个字节、`NextBytes` 写满且两次
   不同、作为 `Random` 的那些答案都在界内。**这六条今天全部 `GTEST_SKIP`**，跳过的原因写在
   用例里，**有一个 provider 的那天它们自己就开始跑**（套件里这个二进制是「PASSED，0 例」）。

   顺手改了一处日志级别：`SecureRandom.cpp` 里那两句 `Logger::E`（「没有实现」「不再支持
   Crypto provider」）改成 `Logger::W` —— 这两种情况调用方都拿得到 ECode，
   属于提示性信息，不该按错误日志打（与清单 §8.2 的同一个规矩）。


0. ~~**四个原子类的 `toString` 与 java 不一样**~~ —— **2026-10-28 已修**（见 §6.101）：
   java 的 `AtomicIntegerArray`/`AtomicLongArray`/`AtomicReferenceArray` 与
   `AtomicReference` 都重写了 `toString`，这一边四个 `ToString` 一个都没有，
   走的是 `IObject` 那份（对象自身的表示）。java 打出来的是：

   ```
   new AtomicIntegerArray(new int[]{1,2,3})        -> "[1, 2, 3]"
   new AtomicLongArray(new long[]{4,5})            -> "[4, 5]"
   new AtomicReferenceArray<>(new Integer[]{6,7})  -> "[6, 7]"
   new AtomicReference<>("hi")                     -> "hi"
   new AtomicReference<>((Object)null)             -> "null"
   new AtomicReference<>(new int[]{1,2})           -> "[I@73d16e93"   （数组不重写，就是对象表示）
   ```

   而 `AtomicMarkableReference`/`AtomicStampedReference` 在 java 里**没有**重写
   （`AtomicMarkableReference@18b4aac2` 这种），所以那两个与这边一致，不要动。
   改法是四个新方法 + 四组文本断言（§6.101 记了行数与变异）。


1. ~~**七个包装类的 `CompareTo` 对 null 答 `NOERROR` 且 `result = -1`**~~ ——
   **2026-10-24 已修**（九个类：七个包装类加上 `CChar` 与 `CString`；见 §5.30）。
   Java 该抛 NPE，而 COMO 自己的 `BigInteger::CompareTo`、`File::CompareTo`、
   `URI::CompareTo` 早就答 `E_NULL_POINTER_EXCEPTION` —— 「自己人不一致」这次
   是照着同族已有的答案改的。
2. ~~**（2026-10-25 重新量过，位置更准）`StringBuilder` 里的 NUL 字符出不来**~~ —— **2026-11-01 复核：整条链已于 2026-10-25 当晚修完，这一条结案**（下面几段是当时的逐步测量，留作历史）：
   `java/lang/StringBuilder.java` 说得很明白：一个 builder 被要求比已经放进去的文字长，
   多出来的每一个字符都填成 U+0000，并且 `charAt(i)` 要答得出来。COMO 也确实把那些
   字节写了进去（本轮 `GetCharAt` 已经能答 U+0000 了），但更深的一层办不到 ——
   **COMO 自己的 `String` 就是停在 NUL 上的**：`String::GetLength()` 的循环条件是
   `while (('\0' != *p) && (p < end))`，所以 builder 说它有 6 个字符，
   `ToString()` 交出来的那一串只答得出 5 个。这是字符串类型的事，不是 builder 的事，
   真要改得先动 `como/runtime/type/comostring.cpp` 那一层，再回来删
   `AbstractStringBuilder` 里剩下那十处 `&& *p`。本轮没动它，只把这个差异留住。

   **2026-10-25 量准了断在哪一环**：`CStringBuilder::ToString` 交的是
   `String(mValue, mByteCount)`（带字节数的那个构造器），而
   `comostring.cpp:99-104` 里它先 `memchr(string, '\0', byteSize)`、然后只取到那个 NUL 之前
   —— 也就是**带字节数的构造器本身按 C 串的规矩截断**，所以 NUL 进不了 String。实测
   （临时用例，跑完已删）：builder 说 6、`ToString()` 出来 `GetLength()` 是 **5**、
   `GetByteLength()` 5、第 6 个字符根本不在。
   **2026-10-25 晚：多了一条进来的路** —— 新增
   `String(const std::string& string, Integer byteSize)`：照 `byteSize` 把字节**原样**收进来
   （`AllocFromUTF8` + `SetCharCount(CountCharsOf(...))`），NUL 不再被截断，`GetLength()`
   也因此答得出全部字符（实测 `std::string("ab\0cd", 5)` → `GetByteLength()==5`、
   `GetLength()==5`、`bytes` 逐字节相同；`byteSize` 为负或超过长度表示「整串」，0 表示空；
   `"a\0\xC3\xA9"` 4 字节 3 字符）。**仍有的两处边界**：文本**以 NUL 开头**时
   `IsEmpty()`/`GetByteLength()` 按首字节仍答空；`GetChar` 的两条走法仍以 NUL 当结尾
   （`GetChar(index)` 走到 NUL 处答 `INVALID_CHAR`）。用例
   `testCString` 的 `ATextThatHoldsANulIsTakenWholeFromAStdString`（8 → 9 例），
   变异两组（截断到第一个 NUL、不记字符数）都红（`/home/xilong/hd8t/tmp/mut81.py`）。

   **2026-11-01 结案：那一晚后来把整条链改完了，只是这一条没来得及改成「已修」。**
   实测复核（`testCString` 21/21、`testStringBuilder` 29/29，本轮重跑）：`GetLength`/
   `GetUTF16Length` 都按 `p < end` 走（`end = mString + GetByteLength()`）、`GetByteLength`
   就是「缓冲大小 − 1」、`IsEmpty` 是「首字节是 NUL **且** 一个字节也没有」、`GetChar` 两条
   走法都按 `p < end`、`HashCode`/`Compare`/`Equals`/`IndexOf`/`LastIndexOf` 按两边各自的
   字节数走、`Substring`/`ToUpper`/`Replace` 走 `FromBytes`；`CStringBuilder::ToString` 也已经是
   `String::FromBytes(mValue, mByteCount)`。**钉住它的用例**（都在仓库里）：`testCString` 的
   `ATextThatHoldsANulIsTakenWholeFromAStdString`（构造与长度、**以 NUL 开头**的边界、GetChar）、
   `ATextWithANulInItIsATextLikeAnyOther`（GetChar/Substring/IndexOf/LastIndexOf/StartsWith/
   EndsWith/Equals/GetHashCode/Compare/ToUpperCase/Replace 跨 NUL）、
   `ATextHandedToASearchIsReadByWhatItHolds`（针里带 NUL），以及 `testStringBuilder` 的
   `SetLength` 那一例（builder 长出来的 NUL 在 ToString 里仍是第 6 个字符）。
   相关提交：`0b67d2a1`（std::string 构造）、`df5c9793`、`e6f224c4`、`2b7f410d`（2026-10-25）。

2. ~~**`LinkedList` 与 `Vector` 的边界检查往 stderr 写 ERROR**~~ —— **2026-10-25 已改**。
   `LinkedList::CheckElementIndex`/`CheckPositionIndex`（各一条，连带 `OutOfBoundsMsg`
   这个只给它们用的私有函数一起删掉）与 `Vector.cpp` 里 **14 条** `Logger::E`
   （`Constructor(initialCapacity)`、`ToArray` 的窄数组、扩容上限、`SetSize` 的负数、
   枚举走完、`GetElementAt`/`InsertElementAt`/`RemoveElementAt`/`IndexOf`/`LastIndexOf`
   的越界）全部删掉：越界与容量不是正数都是契约里定义好的回答，调用方从 ECode 就拿到了，
   再写一条 ERROR 只是噪声（本项目的规矩：预期内的边界条件不进错误日志）。
   没有用例，也不需要：删的是日志，返回值一个没动 —— `testLinkedList` 64/64、
   `testVector` 27/27、`testArrayList` 34/34、`testCollections` 11/11 与全套照旧。
   **同一轮顺着这条规矩又扫了两个文件**：`ArrayList.cpp` 的 17 条与 `TreeMap.cpp` 的 29 条
   （容量不是正数、下标越界、`fromKey > toKey`、`key == nullptr`、键不可比 —— 全是契约里
   定义好的回答）一并删掉，`testArrayList` 34/34、`testTreeMap` 43/43、`testTreeSet` 20/20、
   `testLinkedHashMap` 24/24。**没动 `AbstractStringBuilder.cpp` 那 17 条**：其中一半是
   `malloc` 失败（真正的环境错误，留着有用），一半是下标与字符的契约拒绝，混在一起、
   一刀切不合适。
3. ~~**`HashMap::PutMapEntries` 不检查 `GetEntrySet` 的回答**~~ —— **2026-10-24 已修**
   （§5.31）。手写一个 `IMap` 桩（`GetSize` 答 2、`GetEntrySet` 答 null，正是上面
   猜的那种形状）一问就出来了：**不是解引用空指针，是答 NOERROR 且一个不拷**
   （`AbstractMap` 之外还有一层 `nullptr == entries` 的判断）。同一个桩还试出了
   `GetEntrySet` 答失败码时那个码被吞掉。
4. ~~**`LinkedHashMap` 的淘汰最老项路径 0% 覆盖**~~ —— **2026-10-24 已覆盖**。
   上一版说「只能从 C++ 侧派生，属项目层面决定」，其实派生一次就够了：测试里
   `class MapThatKeepsOnlyTwo : public LinkedHashMap` 覆写
   `Boolean RemoveEldestEntry(IMapEntry*)`（`size() > 2`，与 Android 那三条的做法一致），
   再 `COMO_INTERFACE_IMPL_1(MapThatKeepsOnlyTwo, LinkedHashMap, ILinkedHashMap)`；
   `Clone` 是纯虚（`IHashMap` 与 `ICloneable` 各一个槽），桩里补一句答
   `E_UNSUPPORTED_OPERATION_EXCEPTION` 只是为了让类不是抽象 —— 这条路径不问它。
   用例 `TheEldestIsLetGoOfWhenTheTableSaysTo`（`testLinkedHashMap` 23 → 24）：
   放四对之后只剩最后两对、走一遍的次序是它们、`Get(1)` 答「没有」；**已存在的键再放一次
   既不淘汰也不改次序**（java 实测如此：`{k3=33, k4=4}`）。
   判据：把 `AfterNodeInsertion` 里那句 `RemoveNode(...)` 摘掉，该用例立刻红
   （`/home/xilong/hd8t/tmp/mut77.py`）。`test_removeEldestFromSameBucketAsNewEntry`
   那一半仍没迁（要同桶的新条目与最老条目撞在一起，桩里得控制哈希，成本高）。
5. ~~**`HashMap` 的树化/反树化路径 0% 覆盖**~~ —— **这条是错的，2026-10-24 实测推翻**。
   树化不是「哈希相同」才会走：桶号是 `(哈希 ^ 哈希>>>16) & (表长-1)`，所以
   `0、64、128、…` 这一族整数在表长 64 时**全落桶 0**，一样把那条链撑到八个。第三十七、
   五十九批的 `testHashMap` / `testLinkedHashMap` 真值表里就有这样的用例（真值里那一对
   挪到最前，正是树化那一次的记号）。**判据**：把 `HashMap.h` 的 `TREEIFY_THRESHOLD`
   从 8 改成 1000000（等于关掉树化），`testHashMap` 立刻红；改回重编 61/61。

6. **`Date` 的时刻都对上了，时区的**数据**有一处对不上（本轮查到，未改）**：亚洲/上海在
   1901 年之前，IANA 的时区数据给的是老当地时间 +08:05:43 ——
   `new Date(-2208988800000L)`（1900-01-01）的 `getTimezoneOffset()` 答 -485，
   `getHours/getMinutes/getSeconds` 答 8/5/43；本库一律答 +08:00（`-480`），
   即 `TimeZone.getOffset` 在那个时刻给的是 28800000 而不是 29143000。同样的差在
   亚洲/加尔各答（+05:21:10）也有，美国/纽约（1900 年已经是 -05:00）与欧洲/柏林没有。
   这是时区数据本身，不是 `Date` 的算法，改它要动时区那一层，本轮没动。

7. **`toString` 里的时区短名只有美国那几个答得出（本轮查到，未改）**：实测
   `TimeZone.getDisplayName(false, SHORT, US)` —— America/New_York 答 `EST`，而
   GMT 答 `GMT+00:00`、Asia/Shanghai 答 `GMT+08:00`、Asia/Tokyo 答 `GMT+09:00`、
   Europe/Berlin 答 `GMT+01:00`（长名 `China Standard Time` 之类都在）。根子在
   `libcore/src/libcore/icu/TimeZoneNames.cpp` 的 `SetStringArrayElement`：它照 Android
   原文注释**故意丢掉以 GMT 开头的名字**（说 icu4c 自带的时区转移数据是旧的），丢掉之后
   `TimeZone::GetDisplayName` 自己按偏移拼一个 `GMT+HH:MM`。**这一条真值机判不了谁对** ——
   真值机那一侧是桌面 JDK 的时区数据（`CST`、`GMT`），而 Android 那份走的是 icu，两边
   不一定同一个；所以只记差别。受影响的是所有把时区写进文本的地方（`Date.toString`、
   `SimpleDateFormat` 的 `z`）。

8. ~~**`Date::Normalize` 里有同一形状的那一句**~~ —— **已经改过了，2026-10-24 核过**：
   `Date.cpp:812` 现在是
   `ICalendarSystem::Probe(cal)->GetCalendarDate(mFastTime, cdate.Get());`（交裸指针，
   于是走「就地重算」那一支），上面还留着一段注释说明为什么。仍是同一个「没有覆盖」的
   事实：只有「默认时区在运行中被改过」才走到那个分支（`tz != cdate.getZone()`），
   既有 testDate 一次都没进去过。

9. **`CGregorianCalendar` 有三处不是缺陷但真值机判不了（本轮，都只记）**：
   (1) `hashCode` —— Android 的 `Calendar` 与 `GregorianCalendar` 都没有按值重写它
   （交回对象自己的哈希），本库同理，没有可比的东西；(2) `toString` —— 两边格式本来
   就不是同一个，照它比对没有意义；(3) **`new GregorianCalendar()` 与
   `new GregorianCalendar(Locale)` 这两个用默认时区的构造器，它们的「时刻」** ——
   真值机那一侧把默认时区钉成 GMT（否则真值随主机变），而本库取的是主机的时区
   （这台机上是 Asia/Shanghai），同一个挂钟在两边是不同的毫秒。所以那两个构造器只
   问字段（字段两边一样），不问时刻。

10. **一处名字差别与四处同形状的丢回答（本轮查到，都只记）**：
   (1) java 在越界上答 `ArrayIndexOutOfBoundsException`，COMO 答
   `E_INDEX_OUT_OF_BOUNDS_EXCEPTION`（`IndexOutOfBoundsException`）；前者
   是后者的子类，拒的是同一件事，所以 §6.14 的逐值比对把这两个名字当
   同一个看，没有为了用词一致去改实现。
   (2) `AbstractSequentialList::GetIterator`（AbstractSequentialList.cpp:129）、
   `Collections::Reverse` 的两句 `GetListIterator`、`Collections::UnmodifiableList`
   的 `GetListIterator`、`HashSet::GetIterator`（HashSet.cpp:83）都是「丢掉底下那只手的
   回答、把可能是空的走法交出去」，与 §5.28(a) 同形状。
   **2026-10-25：`Collections::Reverse` 与 `UnmodifiableList::GetListIterator` 两处已改**
   —— 前者是两个走法都判失败/为空就原样返回（它返回 `void`，能做的只有「不往下走」），
   后者 `FAIL_RETURN` 并把「交回空」答成 `E_NULL_POINTER_EXCEPTION`。**两处都没有用例**：
   想拿一个「答得出空走法的 `IList` 桩」去问，试过一遍 —— 桩从 `AbstractList` 派生时，
   它覆写的 `GetSize`/`GetListIterator` **拿不到接口表**（`COMO_INTERFACE_IMPL_1(桩, AbstractList,
   IList)` 把 `IList` 的那几个方法绑到 `AbstractList` 上），于是量到的是 `AbstractList` 的
   行为、改前改后一个样（变异两组都是绿的），用例不判别任何东西，已撤掉。剩下三处
   （`AbstractSequentialList`、`HashSet`）底下那只手是类自己的，外部输入进不来，仍不改。
11. **`new StringTokenizer(text, null)` 的 NPE 时机不同（2026-10-26 查清，只记不改）**：
   java 的构造器收下 null（在那里 `delimiters == null` 就是「一个标记也没有」，
   `setMaxDelimCodePoint` 把最大标记码点留 0），第一次问 `hasMoreTokens`/`nextToken` 才在
   `skipDelimiters` 里 NPE；这一边 `StringTokenizer::Constructor` 一进门就答
   `E_NULL_POINTER_EXCEPTION`。两边交出来的 tokenizer 都不可用（java 那个一问就炸），
   差别只在「哪一次调用挨这一下」，所以不改实现、也不把这一问写进 §6.30 的表。
12. **`ByteBuffer.getChar()` 这一边取四个字节，java 取两个（2026-10-26 查清，只改文档）**：
   `libcore/cdl/como/io/IByteBuffer.cdl` 原先写着 GetChar/PutChar「取两个字节、位置前进两个」，
   而实现（`HeapByteBuffer::GetChar`/`PutChar` → `Bits::GetChar/GetCharB/GetCharL`）取四个、
   `NextGetIndex(4, …)`，`CheckIndex(index, 4)`。四个才是这一边的用法：`Char` 在 COMO 里是一个
   **码点**而不是 java 的两字节 UTF-16 单元，所以「缓冲看成字符缓冲」那边每个字符也是四字节
   （`testByteBufferViews` 既有断言 `remaining / 4 == capacity` 钉的就是这个）。实测对照：
   4 字节里放一个 `putInt(1)`（大端是 00 00 00 01）再 `getChar()`，java 答 0（前两个字节），
   这一边答 1（四个字节一起读，是个码点 1）。**改的是文档，不是实现**：把四处「两个字节」改成
   四个并写明原因，另加一例 `ACharTakesFourBytesHereBecauseACharIsACodePoint` 钉住这一边的宽度。
   凡是把 java 的 `ByteBuffer` 逐字节移植过来、又用 `getChar`/`putChar` 的地方，都要按四字节重算。



13. **关掉之后还写、还 flush，java 照收，这一边拒绝（2026-10-27 查清，只记不改）**：
    `BufferedOutputStream` 在 java 里**自己不记「关掉了」**（`FilterOutputStream` 有
    `closed` 与 `ensureOpen`，但 `BufferedOutputStream` 的 `write` 不调它），所以关掉之后
    `write` 只是把字节写进缓冲、答成功，`flush` 只去问底层那一条（底层是
    `ByteArrayOutputStream` 就什么都不介意）—— 真值机实测 `b:61;c;b:62` 与 `c;f` 都答成功。
    本库把关闭做成「缓冲置空、底层放掉」，`EnsureOpen` 认得出，于是这两处答
    `E_IO_EXCEPTION`。这是更严的选择，且目录里原有的一条
    `ClosedStreamRejectsFurtherWrites` 正是这么写的，所以**不改实现**：那张表的 25 行里
    删掉会露头的三行，另加一例 `AWriteAfterClosingIsRefusedHereThoughJavaTakesIt`
    断言本库的拒绝。要改的话得连那条既有用例与 CDL 的契约文字一起改。

14. **`toUnsignedString(i, radix)` 对界外进制：java 落回十进制，这一边拒绝（2026-10-27 查清，只记不改）**：
    真值机实测 `Integer.toUnsignedString(-1, 0/1/37/-1)` 全都答 `4294967295`（java 的
    `Long.toString(long, radix)` 对 `radix < 2 || radix > 36` 一律当十进制），**从不抛**。
    本库答 `E_NUMBER_FORMAT_EXCEPTION`，而 `core2.cdl` 里这处契约定写作
    「A radix outside MIN_RADIX to MAX_RADIX is refused with E_NUMBER_FORMAT_EXCEPTION」，
    目录里的 `TestIntegerToUnsigned` 也正是这么断言的 —— 是**写进契约的选择**，不是漏改，
    所以只记不改。要改的话得连 CDL 那句话与那条既有用例一起改。

15. ~~**`Byte.compare` 与 `Character.compare` 也是「答差值」**~~ —— **全部收清，2026-10-27**：
    java 里 `Short.compare`、`Byte.compare`、`Character.compare` 都是 `return x - y`，
    只有 `Integer.compare` 与 `Long.compare` 归一化成 -1/0/1。Short 与 Byte 原来答符号，
    已分别按新配的 57 行真值表改掉（§5.40、§5.41）；**`Character.compare` 原来就没错**
    —— `Character::Compare` 在 `libcore/inc/como/core/Character.h` 里本来就是 `return x - y`，
    这一条先前把它与 Byte 并列是记错了，§6.62 那张 40 行表可以作证（改前改后都绿）。

16. **`toRadians` 与 `toDegrees` 不能拿本机 JDK 当真值（2026-10-27 查清，只记不改）**：
    Android 8 的 `java.lang.Math` 写的是 `angdeg / 180.0 * PI` 与 `angrad * 180.0 / PI`
    （`libcore/inc/como/core/Math.h` 里就是这两句），而本机 JDK 17 换成了乘一个预算好的
    常量，于是同一批输入差 1 个 ulp：

    ```
    toRadians(3.0)     JDK 17 3faacee9f37bebd6    Android/本库 3faacee9f37bebd5
    toDegrees(1e100)   JDK 17 55105f412f4733f4    Android/本库 55105f412f4733f5
    ```

    本库与它移植的那份源码一致，所以这不是缺陷，而是**真值机版本不同**：拿 JDK 当真值
    会把正确的实现判红。§6.63 那张表因此把这两列拿掉，其余十二列照问。以后要给这两问
    配真值，得先把 Android 那份 `Math.java` 改包名编译出来当机器。

17. **窗口起在字节之前：java 造得出来、第一次读才抛，本库造的时候就拒（2026-10-27 查清，只记不改）**：
    `new ByteArrayInputStream(buf, -1, 2)` 在 java 里**不报错** —— 构造器只记下起点与终点
    （`pos = offset; count = min(offset+length, buf.length)`），第一次 `read()` 才越到数组
    前面，抛的是 `ArrayIndexOutOfBoundsException`。本库在构造器里就校验
    `offset < 0 || offset > length || length < 0`，答 `IllegalArgumentException`。
    两种都是拒绝，但**异常种类与出错时机都不同**（一个在造的时候，一个在第一次读的时候）。
    本库的写法更早更明确，改回 java 的写法要在每次读里做边界检查，代价与收益不成比例，
    所以 §6.66 那张表把这一行拿出、另写一例钉住本库的选择。窗口**伸到末尾之外**两边的
    行为倒是一致的（截短，不报错）。

18. **`skip(-1)`：java 的 FileInputStream 抛 IOException，本库答 -1 且不报错（2026-10-27 查清，只记不改）**：
    java 答 `IOException`（Negative seek offset）；`InputStream` 的契约只说「不大于零的数
    答 0」，所以三种做法（抛、答 0、答 -1）里 java 选了抛，本库选了答 -1 且 ECode 是
    `NOERROR`（日志里有一句 Seek error）。§6.70 那张表因此把这一行拿出来，另写一例
    `ASkipOfANegativeNumberAnswersMinusOneHere` 钉住本库的做法。要改的话改的是「负数的
    skip 到底算不算出错」这条判断，不是某个算错。

19. **零调 `stripTrailingZeros()`：java 答 ZERO，本库答原样（2026-10-27 查清，只记不改）**：
    java 的 `BigDecimal("0.000").stripTrailingZeros()` 答 `0`（标度 0、精度 1）—— javadoc
    明写「If this BigDecimal is numerically equal to zero, then BigDecimal.ZERO is returned」。
    本库答 `0.000`（标度 3），因为它是照着 Android（Harmony）那份源码移植的，那份在
    `StripTrailingZeros` 开头有一句注释：「Preserve RI compatibility, so BigDecimal.equals
    (which checks value *and* scale) continues to work」。本库把那句行为一并保留了。
    §6.74 那张表因此把「零的 strip」两行拿出来，另写一例
    `AZeroKeepsWhatItStandsAsWhenTrimmedHere` 钉住本库的做法；两边任一处变了都会红。

## 8.5 那两条日历用例依赖机器的默认时区（2026-10-24 查清、已修）

先前记的「aubsan 树上 `testCalendar` 有两处不一致」查清了：**是测试的问题，不是实现的**
—— `TestTheMomentThatIsCompared` 与 `TestTheZoneThatIsKeptAndChanged` 都拿「这台机器的
默认时区」当格林威治用（后者还直接与 `ZoneOfGmt()` 比），于是

- release 树上 `TZ=America/New_York ./testCalendar` **同样红**（两条都红）—— 这是决定性
  的一条：不设 TZ 时全绿只是因为这机器恰好在 `Asia/Shanghai`；
- aubsan 那个二进制单独跑一条会红、整跑会绿，也是同一件事在不同「默认区」下的表现。

改法：加一个 `MakeTheDefaultZoneGreenwich()`（`GetTimeZone("GMT")` 之后 `SetDefault`），
在那两条用例开头各调一次、结尾 `SetDefault(nullptr)` 收回（`nullptr` 的意思是「又按机器的
来」）。改后 release 树在 `<unset>` / `America/New_York` / `UTC` / `Asia/Tokyo` 四种下各
**37/37**。

**更正（同一天晚些时候查清）：上面「aubsan 那棵树把 `GetTimeZone` 落回 GMT」是假的，
是我自己的环境没设全。** 真实原因在日志里写着：

```
E ERROR ZoneInfoDB: Couldn't find any tzdata file!
```

时区数据是**按环境变量找文件的**（`libcore/src/libcore/util/TimeZoneDataFiles.cpp`）：
`DATA_PATH` + `/misc/zoneinfo/current/tzdata`（本机那份 499 KB 在
`/home/xilong/como/como/data/...`）与 `COMO_ROOT` + `/usr/share/zoneinfo/tzdata` 两个位置，
两个都找不到就全体落回 GMT。我为了排除「是不是 libcore 的改动」而手工跑二进制时只给了
`LIB_PATH`/`LD_LIBRARY_PATH`，**没有 `DATA_PATH`**，于是 aubsan 的 `testTimeZone` 从 13/13
变成 0/10 —— 把 release 的 `libcore.so` 塞进 aubsan 的 bin 再跑当然也一样红（同一个原因），
当时误判成「那棵树的二进制与头不同步」。

**教训（手工跑测试二进制时每次都适用）**：`LIB_PATH`、`LD_LIBRARY_PATH`、`COMO_ROOT`、
`DATA_PATH` 四个都要有，最省事的还是 `source build/envsetup.sh` + 对应目标函数，不要只给
其中一两个。补齐之后 aubsan 树上 `testTimeZone` 13/13、`testCalendar` 37/37、
`testDate` 16/16，与 release 一致。

## 9. 回归基线

**2026-10-31（`ByteBuffer` 的工厂进接口：`CByteBufferFactory`，`testTypedBuffers` 22 → 23 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3675 例**（上一次 3674，**+1**）；aubsan 树 `testTypedBuffers` **23/23**、零 sanitizer 报告。照 char 那一份的结构补齐：`IByteBufferFactory` + `CByteBufferFactory` + 生成源清单一行；并预防性给 `ByteBuffer::Wrap` 的空数组补 NPE（char 那份被 fuzz 抓到过同类段错误）。判据对照 JDK 17：`Allocate(4)` 的 `4/0/4` 且非 direct、`AllocateDirect(4)` 的 `IsDirect` 为真、`Wrap(byte[5],1,2)` 的容量 5/位置 1/上限 3 且 `Put(2,9)` 写回原数组。fuzz 对新入口零 FAULT。见 §6.137。

**2026-10-31（`CharBuffer` 的工厂进接口：`CCharBufferFactory`，`testTypedBuffers` 21 → 22 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3674 例**（上一次 3673，**+1**）；aubsan 树 `testTypedBuffers` **22/22**、零 sanitizer 报告。照 `File.h` 的两段式加了 `ICharBufferFactory` + `CCharBufferFactory`（生成源清单也要补一行）；新入口一暴露，`bug_hunting/libcoreargs` 就抓到三处：`Wrap` 拿到空数组/空文本**段错误**（改成 NPE）、`Allocate(INT_MAX)` 交出 8 GB 缓冲后进程撑不住（改成超过 2 GB−1 字节答 `E_OUT_OF_MEMORY_ERROR`）。三处修完后 fuzz 用例由红转绿。见 §6.136。

**2026-10-31（B173 补一条：截取一段的拷贝，`testAttributedString` 14 → 15 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3673 例**（上一次 3672，**+1**）。`abcdef` 上 `cd` 带标记、从 1 到 5 拷贝，答案 `bcde` 且标记落在 1..3 —— 把修好的两个截断分支真正走了一遍；另把「按 run 往前走」的循环补成一定前进的写法。见 §6.135 末尾。

**2026-10-31（`formatToCharacterIterator` 的死循环与丢标记 B173；`testMessageFormat` 34 → 35、`testAttributedString` 13 → 14 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3672 例**（上一次 3670，**+2**）；aubsan 树两个二进制全绿，零 sanitizer 报告。上一批的用例把这条路走挂住了，追下去抓到两处：`AttributedString` 从迭代器拷贝时**读文本的循环从不前进**（同一字符读一辈子），以及取 run 时**两个区间比较写反**（覆盖全段的 run 一个标记都拷不过来）。两处都在 `MessageFormat.formatToCharacterIterator` 的必经之路上 —— 那个 API 因此**从来不返回**。修好后 `1,234 x` 的标记个数逐字与 JDK 17 一致（`2,3,2,2,2,0,1`）。顺带添了 `FormatToCharacterIterator(Array<IInterface*>)` 重载，上一批记档的「多值够不到」结掉。见 §6.135。

**2026-10-31（`formatToCharacterIterator` 的第一个判据，`testMessageFormat` 32 → 34 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3670 例**（上一次 3668，**+2**）。这一族此前全库零用例：一个数字经 `IFormat::FormatToCharacterIterator` 写出来，`1,234.5` 每个字符至少带一个标记（与 java 一致）；`IMessageFormat` 的同一调用对**单个值**拒绝（java 抛 CCE、本库答 NPE）。**两处够不到并记档**：`IMessageFormatField` 是空接口，问不到「第几个位次」；多值要 `IArrayHolder` 而测试只拿得到 `Triple` 形参的存根。见 §6.134。

**2026-10-31（`AttributedString` 的 run 断在哪里，`testAttributedString` 12 → 13 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3668 例**（上一次 3667，**+1**）。迁 harmony 的两条 `addAttribute`（带区间/不带区间）：同一个值在同一段再放一次，java **照样断开** run（`[0,1)`+`[1,4)`），换值才变成三段、两端不变。第一版用例按「相邻同值该合并」写，红了之后问 JDK 才纠正过来；**与 java 一致，没有抓到缺陷**。见 §6.133。

**2026-10-31（`DateFormat.Field` 的十八个标记进接口（B171 结案）、`OfCalendarField` 的空标记（B172）；`testSimpleDateFormat` 28 → 29 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3667 例**（上一次 3666，**+1**）；aubsan 树 `testSimpleDateFormat` **29/29**、`testDateFormatField` 2/2，零 sanitizer 报告。标记与 `OfCalendarField` 添进 `SimpleDateFormatClass` 的那个 `Class`（不开第二个 `Class`，避开同名的坑）；顺带修 **B172**：`OfCalendarField(ZONE_OFFSET)` 原来答 NOERROR + 空标记，java 抛 IAE —— 改成越界与空格都拒，并去掉那一行 `Logger::E`。按标记造的 `FieldPosition` 现在也能问到了（回来带标记、0..7、`MONTH`）。见 §6.132。

**2026-10-31（`FieldPosition` 与 `DateFormat.Field`：`testSimpleDateFormat` 27 → 28 例，记档 B171）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3666 例**（上一次 3665，**+1**）。`MMMM d, yyyy` 在 UTC 写 2020-01-15T10:30Z、交给它按日历字段号造的 `FieldPosition(MONTH)`：文字 `January 15, 2020`、月份 0..7、年份 12..16、`GetField` 是那个字段号、`GetFieldAttribute` 答空（java 对按数字造的位置也答空 —— 第一版用例写错，已改）。**记档 B171**：`DateFormat.Field` 的十八个常量与 `OfCalendarField` 没有 cdl 暴露，按标记造的位置与`OfCalendarField(-1)` 该被拒这两件事问不到；补它要动 cdl 与部署清单，单独一批。见 §6.131。

**2026-10-31（`MessageFormat` 的每个位次用什么写，`testMessageFormat` 31 → 32 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3665 例**（上一次 3664，**+1**）。迁 harmony 的 `getFormats`/`getFormatsByArgumentIndex`/`setFormatByArgumentIndex`/`setFormats` 四族（此前零覆盖）：位次数与模式一致、没给过的是空、逐位给与整段给的结果一致、超范围的位次不拒（java 收下就忘）、「给空」不等于「没给」。**全部一致，没有抓到缺陷**。见 §6.130。

**2026-10-31（`DateFormat` 的工厂补进接口，`testSimpleDateFormat` 26 → 27 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3664 例**（上一次 3663，**+1**）；aubsan 树 `testSimpleDateFormat` **27/27**、零 sanitizer 报告。新增 `SimpleDateFormatClass.cdl`（`SimpleDateFormatStatic::Class` 十个方法），挂在 `CSimpleDateFormat` 上而不是 `IDateFormat` 上（后者被四个 coclass 服务）；`DateFormat` 的静态保持原名，靠 C++ 的 name hiding + 显式 `DateFormat::` 调用，库内调用者一行未改。见 §6.129。

**2026-10-31（`DateFormatSymbols` 的十三个月 B170，`testDateFormatSymbols` 6 → 8 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3663 例**（上一次 3661，**+2**）。把 java 的六个形状钉住（月份 13、短月名 13、星期 8 且第 0 个空、短星期 8、上下午 2、纪元 2），并补 `setZoneStrings` 一行的原样答回。修掉 **B170**：`GetMonths()` 原来答 12 个（直接拿 LocaleData 的十二个月名），java 答 13 个（第十三个空）；只在初始化那一侧补位 —— 回头问过 JDK，六个 setter **不补位**（`setMonths` 给两个就答两个），第一版加的守卫全部撤回。见 §6.128。

**2026-10-31（`SimpleDateFormat` 的地名/周年字母与本地化模式，`testSimpleDateFormat` 24 → 26 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3661 例**（上一次 3659，**+2**）。补上原表里缺的地名字母：`z`/`zzzz`/`Z`/`ZZ`/`X`/`XX`/`XXX`/`Y` 逐条对照 JDK 17（2020-01-15 10:30 UTC），另有 `applyLocalizedPattern` ↔ `toPattern` 互读。**记档 B169**：`ZZZZZ` 本库写 `GMT+00:00`、java 写 `+0000`；未修，用例只问一个和两个 `Z`。见 §6.127。

**2026-10-31（`DecimalFormat` 的八个取舍规则，`testDecimalFormat` 13 → 16 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3659 例**（上一次 3656，**+3**）。八条 `RoundingMode` × 四个能精确表示的数逐格对照 JDK 17、`UNNECESSARY` 该拒的都拒、整数形状默认平局取偶、`setDecimalSeparatorAlwaysShown`/`setGroupingSize`/`toPattern` 三条都一致。**记档 B168**：2.35 这类「十进制是平局而二进制不是」的数，java 按最短表示当平局、本库按精确值，`HALF_DOWN` 因此一边 2.4 一边 2.3；未修，用例只用能精确表示的数，避免把差别锁进断言。见 §6.126。

**2026-10-31（`NumberFormat` 的四个工厂补进接口，`testNumberFormat` 4 → 5 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3656 例**（上一次 3655，**+1**）；aubsan 树 `testNumberFormat` **5/5**、`testMessageFormat` **31/31**，零 sanitizer 报告。新增 `NumberFormatClass.cdl`（`NumberFormatStatic::Class`：`GetInstance`/`GetNumberInstance`/`GetIntegerInstance`/`GetCurrencyInstance`/`GetPercentInstance` 各两个重载 + `GetAvailableLocales`），由 `CDecimalFormat` 服务、转发到库里的 `NumberFormatFactory`；`NumberFormat` 的 C++ 静态改成 `New*` 名字（`GetInstance` 是私有工厂，保留）。**没有放在 `CChoiceFormat` 上**：它自己已经有一个 `ChoiceFormatStatic::Class`，同一个 TU 里两个 `Class` 名字分不开（先是试过放在 `NumberFormat` 基类上，`ChoiceFormat.cpp` 立刻报 `reference to 'Class' is ambiguous`）。新用例从元数据那一侧要四个形状与可用 locale 表，答案与 `NumberFormatFactory` 那条一致。

**2026-10-31（`NumberFormat` 的四个形状改走 `NumberFormatFactory`，`testNumberFormat` 3 → 4 例）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3655 例**（上一次 3654，**+1**）。上一批用等价格式拼出来的四个形状，这一批发现库里本来就有 `NumberFormatFactory`（C++ 门面，头文件在部署清单里），于是改成走它 —— 问的是**工厂的默认值**而不是我自己拼的 pattern：number/integer/percent/currency 的格式化、分组、HALF_EVEN 取整、最小/最大小数位、读回都与 JDK 17 一致；另加「可用 locale 表非空、不带地方的工厂也能建」。

**2026-10-31（`Character` 的九问与两个新方法 B167；`testCharacter` 18 → 19、`testFile` 17 → 18 例）**：release 全套 **239 二进制 / 237 passed / 0 failed / 2 skipped / 3651 例**（上一次 3649，**+2**）；aubsan 树 `testCharacter` **19/19**、`testFile` **18/18**，零 sanitizer 报告。39 个码点 × 9 问逐行取自 JDK 17：除了新补的两个方法全部一致；`isJavaIdentifierStart`/`isJavaIdentifierPart` 此前**整个没有**，补时还发现 ICU 的 `u_isJavaIDStart` 把 Nl 排除在外（java 算作字母），所以按 java 的规则手写而不是照搬。另加 `File` 的自述四问（七种路径形状 × toString/getPath/hashCode/isAbsolute/getAbsolutePath），没有抓到缺陷。

**2026-10-31（`System` 的属性/环境/安全管理者补进接口，`testSystem` 4 → 7 例）**：release 全套 **239 二进制 / 237 passed / 0 failed / 2 skipped / 3649 例**（上一次 3646，**+3**）；aubsan 树 `testSystem` **7/7**、零 sanitizer 报告。新增 `SystemClass.cdl`（`SystemStatic::Class`：`GetProperty` 两个重载、`GetEnv`、`GetLineSeparator`、`GetSecurityManager`），`CSystem` 增这个基接口并转发到 `System` 的静态；顺带把 `CheckKey` 的「空针/空串」拆成 NPE/IAE 两答，并去掉两处边界条件的 `Logger::E`。`GetOut`/`GetErr` 没有进来（`IPrintStream` 在另一个 cdl 模块、`&&` 出参要求完整声明），原因与退路写在 §6.123。本运行时的属性表没有 `java.version` 等 java 一定有的名字，用例把这一点钉住并记档。

**2026-10-31（B166 结案：`ToLowerCase`/`ToUpperCase` 一个字符造一个 String；`testCString` 20 → 21 例）**：release 全套 **239 二进制 / 237 passed / 0 failed / 2 skipped / 3646 例**（上一次 3645，**+1**）；aubsan 树 `testCString` **21/21**、**`test/bug_hunting/libcoreargs` 由红转绿**，零 sanitizer 报告。上一轮记档的「720k 字符的名字不答」根因不在那三个方法里，而在 `String::ToLowerCase`/`ToUpperCase` 的逐字符 `+=`：aubsan 下 720000 字符要 130 秒（release 27 ms，所以只有 aubsan 暴露）。改成「一个 buffer 攒完再建一次 `String`」，并给 `FindPrimitiveKind` 加长度短路；同一输入 **130484 ms → 58 ms**（`ForName` 76 ms、`GetPrimitiveClass` 0 ms）。语义不变（特殊大小写、词尾 sigma、含 NUL 的文本全绿）。见 §6.122。

**2026-10-30（`CharBuffer.read` 的静默丢字：记档 B157，未改代码）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3608 例**（与上一轮相同 —— 这一轮只加了一条记录）。`CharBuffer::Read(ICharBuffer*, Integer&)` 把 `target->Put(this)` 的回答丢掉，读到只读缓冲里时照答「读了 n 个」，而 java 是 `ReadOnlyBufferException`；它也不拒「读到自己身上」。**但 `Read` 不在 `ICharBuffer.cdl` 上**，库外一个调用者也够不到（与 B124 的空壳同类），所以修了既没有判据也没有使用者 —— 把 `Read` 补进 cdl 的那一版写好了又撤下来（加一个接口方法要重生成元数据与每个测试目录的生成物，整树重编，是单独一批的体量，而且要先定这个 java 方法要不要对外）。改好后按原样撤回了代码，树与上一轮一致。

**2026-10-30（格式化错误之后各处的回答 + 列表的 addIfAbsent 原子性，`testFormatter` 18 → 19、`testCopyOnWrite` 12 → 13）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3608 例**（上一次 3606，**+2**）；aubsan 树 `testFormatter` 19/19、`testCopyOnWrite` 13/13，零报告。两批都**没有抓到缺陷**，是把契约钉住：①`AFormatErrorIsAnsweredAndIsNotAnIoFailure` —— 格式错之后 `GetIoException` 仍为 0（B156 分家的另一半语义），且 formatter 之后照常工作；②`OnlyOneOfManyThreadsAskingForTheSameThingIsToldItWentIn` —— 8 条线程各 100 次 `AddIfAbsent` 同一个数，**恰有一次**被告知放进去、列表恰有 1 个元素（这是列表被当集合用时存在的理由，此前只有 `CCopyOnWriteArraySet` 那一层有这条判据）。

**2026-10-30（解码器的小缓冲端到端，`testCharsetCoder` 23 → 24 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3606 例**（上一次 3605，**+1**）。三个 U+1D11E 用「一次只装一个字符」的缓冲逐段解出来，每段都要吗交出一个码点、吗报 OVERFLOW，接起来必须是三个码点、输入读空 —— 这条把 B144 的「装不下的码点交给解码器留到下一次」从外面看了一遍（实测每一步正好交出一个码点，pending 那一路没有触发，如实写在用例注释里）。

**2026-10-30（B156 结案：格式错该抛不该留，`testPrintWriter` 19 → 20 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3605 例**（上一次 3604，**+1**）；aubsan 树 `testPrintWriter` 20/20、`testPrintStream` 22/22，零 sanitizer 报告。`Formatter::Format` 现在按错误码分家：io 族（`0x800103xx`）照旧记进 `mLastException`，格式族（`0x800109xx`）原样交回；`PrintStream::Format` 与 `PrintWriter::Format` 的各两个重载据此「io 记 trouble、格式交回」。判据在 `testPrintStream` 与 `testPrintWriter` 各一条（`format("%d", "x")` 答`E_ILLEGAL_FORMAT_CONVERSION_EXCEPTION` 且 `checkError()` 为 false，之后流还能用）。**写用例时踩到的坑**：`args[0] = CoreUtils::Box(...)` 会双重释放（`operator[]` 不 AddRef 而 `~Array` 会 Release），ASan 报在`AutoPtr::~AutoPtr`；改成 `args.Set(0, ...)` 或自己握住那个 `AutoPtr`。

**2026-10-30（B154 只读结果缓冲、B155 PrintStream 的空数组；`testCharsetCoder` 21 → 23、`testPrintStream` 21 → 22）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3604 例**（上一次 3603，**+1**；另两例在上一批里）。B154：`AsReadOnlyBuffer()` 当结果交进 `Decode`/`Encode`/两个 `Flush` 时本库答 `NOERROR` 而东西一个没落地，四处先问 `IsReadOnly` 并答 `E_READ_ONLY_BUFFER_EXCEPTION`。B155：`PrintStream::Print(Array<Char>)` 与 `Write(Array<Byte>)` 把空数组当成「什么也不写的空文本」答 `NOERROR`（java 是 NPE），`Println(Array<Char>)` 还丢掉 `Print` 的回答照写换行。另记 **B156**（格式错被 Formatter 留在 `mLastException` 里而不是抛出去，`PrintStream::Format` 因此答 NOERROR）为已定位未修。

**2026-10-30（B154：只读结果缓冲被当成写进去了；另加 Writer 的增补平面端到端，`testCharsetCoder` 21 → 23、`testOutputStreamWriter` 14 → 15）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3603 例**（上一次 3600，**+3**）；aubsan 树 `testCharsetCoder` **23/23**、零报告。修掉 **B154**：`AsReadOnlyBuffer()` 交出来的缓冲当结果交进 `Decode`/`Encode`/两个 `Flush` 时，本库答 `NOERROR` 而一个字节也没落地（java 是 `ReadOnlyBufferException`），四处入口先问 `IsReadOnly` 并答 `E_READ_ONLY_BUFFER_EXCEPTION`。另补 `OutputStreamWriter` 的增补平面端到端（String 里一个码点、逐字符 `Write(Integer)`、连写八次）。

**2026-10-30（`ArrayDeque` 的空、拒绝与两端走法，`testArrayDeque` 15 → 16 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3600 例**（上一次 3599，**+1**）。把 harmony`ArrayDequeTest` 里那些**脚本表问不到**的（空队列上四个「看一眼」答没有、五个「拿一个」答`NoSuchElementException`；五种放进去的方式都拒 null；`contains(null)` 答假；两个走法各从一端走；`removeFirstOccurrence`/`removeLastOccurrence` 的按值删与答「没删掉」）逐条对照 JDK 17，**一处也没差**。

**2026-10-30（`Thread` 的十七问与 B153，`testThreadCli` 12 → 13 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3599 例**（上一次 3598，**+1**）；aubsan 树 testThreadCli**13/13**、零报告。把 harmony `ThreadTest` 里那些能问的逐条对照 JDK 17（优先级范围与两种拒绝、daemon 起前起后、`join(-1)`/`sleep(-1)`、未启动时的 `isAlive`/`getState`/`interrupt`+`isInterrupted`、线程组与编号、`toString` 含名字、跑起来之后的 alive/TERMINATED）。**抓到 B153**：还没开始的线程被 `interrupt()` 之后标志不见了（java 把标志设在 Thread 对象上），`mInterruptedPending` + 启动时交给 native 线程修掉。

**2026-10-30（B152：编码器把分次交出的字符剩下的那半截丢了，`testCharsetCoder` 20 → 21 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3598 例**（上一次 3597，**+1**）。`EncodeLoop` 也补上`endOfInput`（与 B149 的解码侧同一个形状），早退只在「不是输入末尾」时生效、`flush` 按 `endOfInput` 传；判据用「1/3/2 字节缓冲轮流用，接起来必须正好是整个编码」加「1 字节缓冲把 U+1D11E 写完」，改前后半条只交出 `f0`。

**2026-10-30（`Arrays` 的哈希/fill/copyOf 那一族，`testArrays` 44 → 45 例，修掉 B151）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3597 例**（上一次 3596，**+1**）。十行哈希（含 31*h+元素按 32 位回绕、Long 的高半折进低半、NaN 与 -0.0、布尔 1231/1237）、`fill` 的窗口与两种拒绝、`copyOf` 的长/短/零/负数逐条对照 JDK 17；**负数那一行抓到一个真缺陷**：`CopyOf` 答 `E_ILLEGAL_ARGUMENT_EXCEPTION`而 java 是 `NegativeArraySizeException`（`copyOfRange` 才是 IAE），六处一起改；另有一条既有用例锁着旧行为，已按 java 改掉并写明。

**2026-10-30（`StringBuilder` 的插入/替换/删除/查找/容量 43 行真值，`testStringBuilder` 28 → 29 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3596 例**（上一次 3595，**+1**）。把 harmony `StringBuilderTest`/`StringBufferTest` 里那几族（`insert` 十一种重载、`replace`、`setCharAt`、`delete`/`deleteCharAt`、`indexOf`/`lastIndexOf` 带与不带起点、`reverse`（含增补平面）、`ensureCapacity`、`trimToSize`、`capacity`）逐行对照本机 JDK 17 的答案，**一处也没差** —— 这一族本来就对，这一例把它们钉住。

**2026-10-30（B150：结尾半截字符被读者悄悄丢掉，`testInputStreamReader` 7 → 8 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3595 例**（上一次 3594，**+1**：`testInputStreamReader` 7 → 8）。`DecodeLoop` 的早退只在「不是输入末尾」时生效，`endOfInput` 时照样问 ICU，让它把上一次收下的半截交成畸形、由 REPLACE 写成 U+FFFD。判据 `AHalfCharAtTheEndIsReplaced`（`abc` + `e4 b8` 必须读出 `abc\uFFFD`），改前只读出 3 个字符。`testCharsetCoder` 也从 19 加到 20，那一条算在 B149 那一行。

**2026-10-30（B149：结尾的半截字符被当成「等着」，`testCharsetCoder` 19 → 20 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3594 例**（上一次 3593，**+1**）。`endOfInput` 从基类传进 `DecodeLoop`、ICU 按 `flush` 收下，`U_TRUNCATED_CHAR_FOUND` 答畸形；`ShouldCodecThrow` 一并改成「四种结果都不抛」，否则「输入结束」那一趟会把畸形字节当异常抛出来。判据 `WhatAResultSaysAboutItself`（CoderResult 的十个问题一次问完，含结尾半截三字节答 `MALFORMED[2]`）。

**2026-10-30（B144 结案：增补平面在 ICU 层被截成 16 位，`testCharsetCoder` 18 → 19 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3593 例**（上一次 3592，**+1**）；aubsan 树`testCharsetCoder` **19/19**、`testInputStreamReader` **7/7**、`testCString` **20/20**、`testCharset` **18/18**，零 sanitizer 报告。解码与编码两个方向都改（码元↔码点），另外把装不下的码点交给解码器留到下一次、并让便利解码循环在字节读完时再走一步。**改了既有两条期望**（`inputstreamreader` 的 U+1F600 从两个代理改成一个码点、`SteppingThroughADecode…` 的「装不下的留在输入里」改成「留在解码器里」），已披露。

**2026-10-30（`Thread::SetName("")`：空名字被当成没有名字，`testThreadCli` 11 → 12 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3592 例**（上一次 3591，**+1**）。修掉 **B148**：`SetName` 的判据是 `name.IsEmpty()`，把空串与空针一起拦了 —— java 收下空名字、`getName()` 原样答回，只有 `setName(null)` 是 NPE；顺带去掉了那条把边界条件报成 ERROR 的日志。判据 `AnEmptyNameIsANameAndNothingIsNot`，改前第一句红。

**2026-10-30（`StringBuilder` 的容量：问的没人理，`testStringBuilder` 27 → 28 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3591 例**（上一次 3590，**+1**）。修掉 **B147**：两个 coclass 的带容量构造器一律按 16 开、把调用方给的数丢掉（`new StringBuilder(1000).capacity()` 答 16），负数也不拒。判据 `WhatIsAskedForAsRoomIsWhatIsAnswered`（0/5/1000 三档都要答回原数、文本仍空且还能长、负数答 `E_NEGATIVE_ARRAY_SIZE_EXCEPTION`），改前三档都答 16。

**2026-10-30（`AbstractStringBuilder::SubSequence`：越界被当成空，`testStringBuilder` 27 → 27 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3590 例**（上一次 3589，**+1**）。修掉 **B146**：`SubSequence` 丢掉 `Substring` 的回答，`start > end`、负起点、终点越过文本都答「空序列」而不是 `StringIndexOutOfBoundsException`（`CString` 那一份本来就是对的，是「自己人不一致」）。判据 `ASubSequenceIsTheTailThatWasAskedForOrIsRefused`（三段正常 + 三种空区间 + 四种越界），改前同一条四行红。

**2026-10-30（`CharsetEncoder::CanEncode` 那一处，`testCharsetCoder` 17 → 18 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3589 例**（上一次 3588，**+1**）。修掉 **B145**：私有 `CanEncode` 把「编码进行中」的错误码当布尔用，`canEncode` 因此答「能」；空指针序列也不判空。真值取 Android 的 ojluni（JDK 17 的 `canEncode` 在任何状态都答 true，与 Android 不同）。判据与变异见 §6.110。

**2026-10-30（`testCharsetCoder` 的后半：各字符集自己的样例，13 → 17 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3588 例**（上一次 3584，**+4**）。四个用例搬的是 harmony 那些具体子类交出的样例：UTF-8 的西里尔+CJK 样例（编码与解码两个方向）、同一个样例前面加 `0xD8` 的畸形样例（REPORT/IGNORE/REPLACE 三答）、ISO-8859-1 与 US-ASCII 的**全 256 个字节**、四个 UTF-16 的往返。顺带测出一处没修的缺口（**B144**：基本平面以外的字符在 ICU 这一层被截成 16 位，编解码都不对，且不报错），改法与判据写在 known-issues，用例先撤下来、不把缺陷锁进断言。

**2026-10-30（编解码器的分步接口：新目录 `testCharsetCoder`，13 例）**：release 全套 **238 二进制 / 236 passed / 0 failed / 2 skipped / 3584 例**（上一次 3571，**+13**，多出来的那个二进制就是新目录）。新增 `CharBufferFactory`（`COM_PUBLIC`，与 `ByteBufferFactory` 同一做法）—— 没有它，`Decode(bb, cb, eoi, r)` / `Encode(cb, bb, eoi, r)` / `Flush` 这一族从库外一个字符缓冲也造不出来。修掉 B143：四个分步入口不判空（传空缓冲进来**段错误**）、`IsLegalReplacement(空数组)` 答合法；另去掉 `CharsetDecoder`/`CharsetEncoder`/`CoderResult` 里十五处边界条件的 `Logger::E`。改前对照与变异 5 组见 §6.110。

**2026-10-30（`java.util.Observable`：剩下的三个问题与 B142）**：release 全套 **237 二进制 / 235 passed / 0 failed / 2 skipped / 3571 例**（上一次 3569，**+2**：`testObservable` 3 → **5 例**）；`testObservable` 单跑 **5/5**。修掉一处真偏离 —— `NotifyObservers` 读字段而不是问 `HasChanged()`，重写了 `hasChanged()` 的子类一次通知也收不到（Android 的 `// Android-changed` 就是为这个）；顺带把 `AddObserver(nullptr)` 上那条 `Logger::E` 去掉（边界条件已经用错误码答了）。改前对照：换回 `mChanged`，新用例当场红三处。见 §6.109 与 known-issues B142。

**2026-10-30（`java.nio.charset.Charset` 那一批：`testCharset` 2 → 18 例）**：release 全套 **237 二进制 / 235 passed / 0 failed / 2 skipped / 3569 例**（上一次 3553，**+16**）；`testCharset` 单跑 **18/18**，aubsan 树重编后 **17/17**（最后加的那一例 `canEncode`/`contains` 是在那一次 aubsan 之后补的，aubsan 树没重跑）、零 sanitizer 报告。修掉三处（B139 便利编解码是死的、B140 一个名字两个对象与注册表自相矛盾、B141 的 UTF-16 那一半），UTF-32 那一族与 java 的五处不同记档未改；三处改动的改前对照与 7 组变异见 §6.108。这一批改了两个**会被别处包含的头**（`CharsetFactory.h` 多了三个静态方法、`ThreadLocalCoders.h` 换成声明），没有动 `.cdl`，所以是不清理生成物的一次整树构建；`CharsetFactory.h` 的 `COPY` 在 `bin/target/<配置>/inc` 里，测试包含的是那一份（老坑），改完头文件**必须整树编**才作数。

**2026-10-30（接着查 B138：`entrySet().remove` 不问答案时读到空针）**：release 全套 **237 二进制 / 235 passed / 0 failed / 2 skipped / 3553 例**（上一次 3552，**+1**：`testTreeMap` 44 → **45 例**）。三处改动都在 `TreeMap.cpp` 的视图类里，判据是那一例与既有 45 例；同一轮把「可选出参 + 早退」这个形状在 `libcore/src` 里扫了一遍（23 处同族，只有这一处会掉到空针上），做法与结论见 §6.107 的「第三处缺陷」那一节。

**2026-10-30（B136/B137：窗口的键集合再切一刀，以及 `keySet().remove(null)`）**：release 全套 **237 二进制 / 235 passed / 0 failed / 2 skipped / 3552 例**（上一轮 3551，**+1**：`testTreeMap` 43 → **44 例**，新增的那一例是 §6.107 的 1583 行）；`testTreeMap` 单跑 **44/44**，`testTreeSet` 20/20、`testHashMap` 63/63、`testLinkedHashMap` 26/26、`testCollections` 35/35（这几处都走 `TreeMap` 的视图）。这两处修的是 `TreeMap.cpp` 里的 `KeySet`，改的只是 ECode 的传递，`testTreeMap` 之外的判据就是「`KeySet` 被别处用着」那几条。这一批没动 `.cdl`，所以是不清理生成物的一次整树构建。

**2026-10-29 第六轮（`StringStatic::Class`：`valueOf` 九个与 `copyValueOf` 两个）**：release 全套
**237 二进制 / 235 passed / 0 failed / 2 skipped / 3551 例**；`testCString` **20/20**
（19 → 20），aubsan 树同样 20/20、零报告。这一批加了**新接口**（`StringStatic::Class`），
两棵树的测试目录都要重生成 `como.*.h`，做法与代价见 §6.106 最后一段。

**2026-10-29 第五轮（数组那一面：`ToCharArray` 与两个构造器）**：release 全套
**237 二进制 / 235 passed / 0 failed / 2 skipped / 3550 例**；`testCString` **19/19**
（18 → 19），aubsan 树下同样 19/19、零报告。这一批改了 `.cdl`（`IString` 追加一个成员、
`CString` 追加两个构造器），所以两棵树都先删掉测试目录里由 cdlc 生成的文件再整树编。

**2026-10-29 第四轮（`compareTo` 与 `hashCode` 改成 java 的数）**：release 全套
**237 二进制 / 235 passed / 0 failed / 2 skipped / 3549 例**；`testCString` **18/18**
（17 → 18），aubsan 树下同样 18/18、零报告。`GetHashCode` 是**全库都在用**的一处
（`CHashMap`/`CHashSet` 的桶），所以这一轮的全套是必跑的：**0 failed**。

**2026-10-29 第三轮（B131 结案：SpecialCasing 与 Final_Sigma）**：release 全套
**237 二进制 / 235 passed / 0 failed / 2 skipped / 3548 例**；单项目标 `testCString`
**17/17**（15 → 17）、`testRuntimeString` **20/20**；aubsan 树重编后两者都是满的、
零 sanitizer 报告。这一批只改了运行时的 `comostring.cpp`（表 + 两个函数），
没动 `.cdl`，所以是不带生成物清理的一次整树构建。

**2026-10-29 第二轮（`IString` 从 5 个方法长到 24 个）**：release 全套
**237 二进制 / 235 passed / 0 failed / 2 skipped / 3546 例**；单项目标 `testCString`
**15/15**（13 → 15：3969 行 + 8000 行两张真值表）、`testRuntimeString` **20/20**（19 → 20）；
aubsan 树重编后 `testCString` **14/14**、零 sanitizer 报告。这一批改了公共 `.cdl`
（`IString.cdl` 追加 17 个成员）与 `String::Replace` 的语义，所以是**带构建**跑的全套，
并且测试目录里由 cdlc 生成的 `libcore.cpp` / `_cdlc_generated_all.*` 都先删掉再编。

**2026-10-29（`String` 的查找族按 java 对齐，并把 `String2Test` 的断言搬过来）**：release 全套
**237 二进制 / 235 passed / 0 failed / 2 skipped / 3543 例**（上一轮 3533，+10：`testRuntimeString`
12 → **19 例**，`testBugHuntCore` 的一条断言改写不算新增）；aubsan 树整树重编之后
**237 / 235 / 0 / 2 / 3541 例** —— 那一轮跑在最后七个搬运用例之前，所以 `testRuntimeString`
（19/19）与 `testBugHuntCore`（52/52）是两个二进制单跑复核的，零 sanitizer 报告。
这一轮改的是运行时的 `String`（`como/runtime/type/comostring.*`），所以两棵树都是**带构建**跑的。

**2026-10-28 第五轮（`SecureRandom` 的判据与缺的那一整层）**：release 全套
**237 二进制**（新增 `testSecureRandom`）/ 235 passed / 0 failed / 2 skipped / 3533 例 ——
新二进制是「PASSED，0 例」，六条用例全部 `GTEST_SKIP`（树里没有 SecureRandom 的供应商，
见 §8 第 0-1 条）。aubsan 树同样编过、同样六条跳过、零 sanitizer 报告。

**2026-10-28 第四轮（四个原子类的 `toString`）**：release 树
**236 二进制 / 234 passed / 0 failed / 2 skipped / 3533 例**（上一轮 3529，+4）；
aubsan 树整树重编之后 **236 / 234 / 0 / 2 / 3538 例**。单项目标：
`testAtomicIntegerArray` 9/9、`testAtomicLongArray` 9/9、`testAtomicReferenceArray` 8/8、
`testAtomicReference` 9/9，两棵树各一遍、aubsan 下零报告。

**2026-10-28 第三轮（两个 adder 的 Number 面）**：release 树
**236 二进制 / 234 passed / 0 failed / 2 skipped / 3529 例**（上一轮 3527，+2 即
`testLongAdder` 6 → 7 与 `testDoubleAdder` 5 → 6）；aubsan 树整树重编之后
**236 / 234 / 0 / 2 / 3534 例**。这一批改了公共 `.cdl`（`CLongAdder`/`CDoubleAdder`
各多服务一个 `INumber`），所以是**带构建**跑的全套。

**2026-10-28 第二轮（`scalb` 两个重载 + `AtomicBoolean` 的 22 条跑法）**：release 树
**236 二进制 / 234 passed / 0 failed / 2 skipped / 3527 例**；aubsan 树同样
**236 / 234 / 0 / 2 / 3532 例**。单项目标：`testMath` **24/24**（23 → 24，§6.98）、
`testAtomicBoolean` **12/12**（11 → 12，§6.99），两棵树各跑一遍、aubsan 下零报告。
两批都改了公共 `.cdl`（`MathClass.cdl` 追加两个 `Scalb`），所以都是**带构建**跑的全套。

**2026-10-28（这一轮：先核实、再补 `Math` 的三个 float 邻居，并修掉一处溢出）**：

| 跑法 | 结果 |
|---|---|
| release 全套（改动前） | 236 二进制 / 234 passed / 0 failed / 2 skipped / **3523** 例 |
| release 全套（改动后） | 236 二进制 / 233 passed / **1 failed** / 2 skipped / 3524 例 |
| aubsan 全套（整树重编之后、最终代码） | 236 二进制 / 234 passed / **0 failed** / 2 skipped / **3530** 例 |
| 单项目标 | `testMath` **23/23**（21 → 22 → 23） |

那一个 failed 是 `bug_hunting/zeromq` 的 eventfd 计数抖动（10 passed / 2 failed，
单跑 `--gtest_filter='ZeroMQSocket.*'` 三次都 2/2 通过），与这一批无关。

改动涉及公共 `.cdl`（`MathClass.cdl` 末尾追加三个成员）与公共头 `Math.h`，
所以**都是带构建跑的全套**，不是 `-s`。改完 `.cdl` 之后 release 与 aubsan 两棵树
都要把用到它的测试目录里由 cdlc 生成的 `libcore.cpp` / `_cdlc_generated_all.*` 删掉
再编，否则就是 ABI 不一致 —— 这一轮 aubsan 树就是这么坏的，见 §6.97 第一段。

**§3 的「COMO 用例」那一列以这里的数字为准，它本身滞后。** 2026-10-24 核过几处：
`CFile` 写 15、实际 17；`CStringBuilder` 写 13、实际 25（`stringbuilder` 目录下
`grep -c '^TEST('`）；`CDate` 写 15、实际 16；`CGregorianCalendar` 写 19、实际
`testCalendar` 37（后者那个目录同时放着 `Calendar` 与 `GregorianCalendar` 两族的用例，
按类名切不开）。逐目录数一遍最快，别相信那张表里的数字：
`for d in $(find test/libcore -name main.cpp); do …` 加上目标名（见 §5.30 末尾那条坑 ——
目录名不等于目标名）。

**2026-10-25（同一批之后：日历的时区、`IOs::Readlink`、fuzzer 预算）**：
release 228 二进制 / 226 passed / 0 failed / 2 skipped / **3297 例**；
aubsan 228 / 226 / 0 / 2 / **3302 例**（两棵树都 0 failed）。
单项目标：testCalendar 37/37（`TZ` 四种取值下都是）、testTimeZone 13/13、testHashMap 63/63。

**2026-10-24（信号量、相位、文件、包装类无符号/getInteger、九个 CompareTo 那几批）**：
228 二进制 / 226 passed / 0 failed / 2 skipped / **3297** 例。
单项目标：testSemaphore 15/15、testPhaser 17/17、testFile 17/17、testInteger 27/27、
testLong 22/22、testCChar 4/4、testCString 8/8、testBoolean 11/11、testByte 17/17、
testShort 16/16、testFloat 19/19、testDouble 19/19、testHashMap 63/63。
**压测（release 树，300 s，8 线程，含 RPC）PASS**：iter 4.87M、local 1493 万 fail 0、
rpc 2244 万 fail 0、reflection 1.68 亿 fail 0、component create/release 2437396/2437388、
core 2681 万 fail 0、rpc 对象 2780068/2780066、svcRecycle 15.2 万、crashes/timeouts/errors 全 0；
client RSS 38728→43636 KB（+12.7%，既存的分配器碎片，Possible memory leak 判 NO）、
threads 6→6、fd 27→27、socket 2→2；server RSS 11252→11416 KB、threads 6→6、fd 30→30。
压测途中出现过一次 `NativeMonitor: waited 3000 ms ... held by thread 5 (waiters 3)` 与
`NativeThreadList: No such thread id for suspend: 10`，之后照常跑完（既存的孤儿检查日志，
不是这一批引入的）。

**2026-10-13（本轮，jsr166 按目录推进那批）**：194 二进制 / 192 passed /
0 failed / 2 skipped / **2701** 例（本轮 +19：random 7→13、stringtokenizer 7→12、treemap 34→42。上一轮是 2682，再上一轮 2600）

**2026-10-13（jsr166 那批，更早一轮）**：194 二进制 / 192 passed /
0 failed / 2 skipped / **2682** 例（那一轮 +82：concurrentlinkedqueue 17→34 ——
17 例迁自 jsr166 `ConcurrentLinkedQueueTest`；concurrenthashmap 30→45 ——
13 例迁自 jsr166 `ConcurrentHashMapTest`、2 例本轮缺陷回归；
atomicinteger 14→19、atomiclong 13→18、atomicboolean 7→10 —— 各迁自
jsr166 的 `AtomicIntegerTest` / `AtomicLongTest` / `AtomicBooleanTest`；
linkedlist 27→64 —— 37 例迁自 jsr166 `LinkedListTest`。
逐类状态见 `docs/libcore/jsr166_tests_migration.md`。
修掉的 5 个缺陷全在 `libcore/src/como/util/concurrent/ConcurrentHashMap.cpp`，
改前对照见 `jsr166_tests_migration.md` §6。

上一轮：193 二进制 / 191 passed / 0 failed / 2 skipped / **2600** 例（+92：arraylist 16→33 —— 16 例迁自 ArrayListTest、1 例自己写的
RemoveRange 回归；hashtable 15→21；linkedhashmap 18→22；hashmap 20→29；
collections 8→10；treemap 33→34；file 6→11 —— 4 例迁自 FileTest、1 例自己写的
泄漏回归；vector 16→19 —— 3 例迁自 VectorTest 的 toString；stringbuilder 8→13、
float 与 double 各 18→19 —— 上一轮 7 例在这三处；file 11→15 —— 本轮 4 例；
bitset 17→27 —— 本轮 10 例，全部绿；bufferedreader 0→8 —— 本轮 8 例；properties 21→31 —— 本轮两批共 10 例；concurrentlinkedqueue 12→17 —— 本轮 5 例，jsr166 首次）。
单项目标另跑过：
testVector 19/19（含前几轮 3 例）、
testStringBuilder 13/13（含上一轮 5 例）、testFloat 19/19、testDouble 19/19、
testFile 15/15（含前几轮 5 例与上一轮 4 例）、
testBitSet 27/27（含本轮 10 例）、testBufferedReader 8/8（本轮新建目录）、testProperties 26/26（含本轮 5 例）
（各含前几轮 1 例）、testStringBuffer 10/10、
testArrayList 33/33、testHashtable 35/35、
testTreeMap 42/42（再一轮 +8 例）、testTreeSet 19/19、testFile 11/11（含本轮 5 例）、
testLinkedHashMap 22/22、testHashMap 60/60（含本轮 9 例）、
testLinkedHashMap 22/22、testHashMap 60/60（含本轮 9 例）、
testCollections 10/10（含本轮 2 例）、testCharset 1/1（用了那个工厂）、
testTreeMap 42/42、testVector 16/16、testRandom 13/13、testStringTokenizer 12/12、testLinkedList 64/64（含本轮 37 例）、testConcurrentLinkedQueue 34/34、testConcurrentHashMap 45/45、testAtomicInteger 19/19、testAtomicLong 18/18、testAtomicBoolean 10/10、testThreadLocal 5/5、
testBugHuntCollections 25/25、testBugHuntStateful 7/7。

上一轮（本轮 ArrayList 那批之前）：193 二进制 / 191 passed / 0 failed /
2 skipped / **2526** 例；再上一轮 **2509** 例
（再上一轮 2504，+31 例：boolean 4→9、float 11→18、double 12→18、
integer 18→22、long 13→17、byte 11→14、short 11→13）。

**数用例时的一个坑（本轮踩到）**：ZMQ 启用的树里，运行时的工作线程往 stdout 写
DEBUG 日志，会把 gtest 的 `[==========] Running N tests` 那一行插断 —— 本轮
`testBugHuntRpcProto` 的汇总行因此匹配不到，按日志抽总数会得出 2426，比真实少
13。**该项实际是 13 RUN / 13 OK / 0 失败**（`grep -c '\[ RUN'`、`'\[ *OK *\]'`）。
比较总数时若发现某个 ZMQ 相关二进制掉了，先按这两种计数核一遍，别当回归。

**2026-10-15（第二十二批，CURI）**：223 二进制 / 221 passed / 0 failed /
2 skipped / **2989** 例（本轮 +8：uri 13→21。上一轮是 2981，再上一轮 2967）。
testURI 21/21。
**2026-10-15（第二十三批，CMessageFormat）**：223 二进制 / 221 passed / 0 failed / 2 skipped / **2998** 例（本轮 +9：messageformat 22→31。上一轮是 2989）。testMessageFormat 31/31（上一轮 22）。
**2026-10-15（第二十四批，CUUID）**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3006** 例（本轮 +8：uuid 12→19、testBugHuntUUID 7→8。上一轮是 2998）。testUUID 19/19（上一轮 12）。
**2026-10-15（第二十五批，CVector）**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3013** 例（本轮 +7：vector 19→26。上一轮是 3006）。testVector 26/26（上一轮 19）。
**2026-10-15（第二十六批，CChoiceFormat）**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3021** 例（本轮 +8：choiceformat 11→19。上一轮是 3013）。testChoiceFormat 19/19（上一轮 11）。
**2026-10-15（第二十七批，CProperties）**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3034** 例（本轮 +13：properties 31→44。上一轮是 3021）。testProperties 44/44（上一轮 31）。
**2026-10-15（第二十八批，CPrintStream）**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3039** 例（本轮 +5：printstream 16→21。上一轮是 3034）。testPrintStream 21/21（上一轮 16）。
**2026-10-15（第二十九批，CPrintWriter）**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3046** 例（本轮 +7：printwriter 12→19。上一轮是 3039）。testPrintWriter 19/19（上一轮 12）
**2026-10-15（第三十批，CDate 与 CStack）**：223 二进制 / 221 passed / 0 failed / 2 skipped / **3053** 例（本轮 +7：date 9→15、stack 11→12。上一轮是 3046）。testDate 15/15（上一轮 9）、testStack 12/12（上一轮 11）
**2026-10-16（第三十一批，CSimpleTimeZone）**：223 二进制 / 221 passed / 0 failed /
**2026-10-16（第三十二批，CGregorianCalendar）**：223 二进制 / 221 passed /
0 failed / 2 skipped / **3056** 例（本轮 +1：gregoriancalendar 19→20。上一轮是 3055）。
testGregorianCalendar 20/20（上一轮 19）。本轮没抓到缺陷。
2 skipped / **3055** 例（本轮 +2：simpletimezone 6→8。上一轮是 3053）。
testSimpleTimeZone 8/8（上一轮 6）

**2026-10-16（第三十三批，CArrayList）**：223 二进制 / 221 passed /
0 failed / 2 skipped / **3057** 例（本轮 +1：arraylist 33→34。上一轮是 3056）。
testArrayList 34/34（上一轮 33）。修掉两处，见 §5.28；12 组变异全部转红。

**2026-10-16（第三十四批，CTreeSet）**：223 二进制 / 221 passed /
0 failed / 2 skipped / **3058** 例（本轮 +1：treeset 19→20。上一轮 3057）。
testTreeSet 20/20（上一轮 19）。修掉两处，见 §5.29；改了既有的 8 条断言
（nullprobe 的 TreeMapNullKey 八例），原因已披露。

**2026-10-16（第三十五批，CTreeMap）**：223 二进制 / 221 passed /
0 failed / 2 skipped / **3059** 例（本轮 +1：treemap 42→43。上一轮 3058）。
testTreeMap 43/43（上一轮 42）。**没有抓到缺陷**：8578 行真值逐条相同，
见 §6.16；14 组变异全部转红。

**2026-10-16（第三十六批，CHashSet）**：223 二进制 / 221 passed /
0 failed / 2 skipped / **3060** 例（本轮 +1：hashset 18→19。上一轮 3059）。
testHashSet 19/19（上一轮 18）。**没有抓到缺陷**：2686 行真值逐条相同，
见 §6.17；13 组变异 10 转红、3 等价（已逐条说明）。

**2026-10-16（第三十七批，CHashMap）**：223 二进制 / 221 passed /
0 failed / 2 skipped / **3061** 例（本轮 +1：hashmap 60→61。上一轮 3060）。
testHashMap 61/61（上一轮 60）。**没有抓到缺陷**：3640 行真值逐条相同，
见 §6.18；15 组变异 12 转红、3 锚点没写对（已说明）。
另：第三十四 / 三十五 / 三十六批的三处单行 if 一并加上大括号（213e3cbb、156e1e25）。
**2026-11-01（GB18030 与编码方向的映射表收尾，`testCharsetCoder` 24 → 28 例，见 §6.138）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3679 例**（本批之前的同日基线 3675 例，+4 正是这四例；那次跑也核实了 HEAD 全绿）。没有抓到缺陷；变异四组全部转红、还原基线全绿。单项目标：testCharsetCoder 28/28、testCharset 24/24、testInputStreamReader 8/8、testCodingErrorAction 3/3。

**2026-11-01（`testImpl*` 一族：钩子钉住，`testCharsetCoder` 28 → 30 例，见 §6.139）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3681 例**（+2 即新例）。变异五组全部转红、还原基线全绿。**中间有一次全套假红要记档**：改了 `libcore/inc/como/io/CMakeLists.txt`（部署三个头）之后，在**没带 `RPC_OVER_ZeroMQ_SUPPORT_Enable` 的 shell** 里跑了 `make testCharsetCoder`，cmake 重新配置时把 ZeroMQ 从构建里摘掉，comort.so 丢了 `CzmqProxy`，那一轮全套 rpc/zeromq 段 10 个二进制全红（症状：`testRPCZmqSrv did not come up` + `undefined symbol: CzmqProxy`，构建目标数 245 → 231）。带环境重新 `cmake .` + `make comort` 后重跑全绿。**改了任何 CMakeLists 之后的手工 make，一律先 export 那两个环境变量**（老坑第三次踩到）。
**2026-11-01（构造器参数检查与 B174，`testCharsetCoder` 30 → 32 例，见 §6.140）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3683 例**（+2 即新例）。修掉 B174（null charset 的编码器构造段错误 + ReplaceWith 丢回答的逗号写法）；变异四组红、一组等价（编码器上限：ReplaceWith 的 len>max 那层兜住，「底下还有一层」第五次）。同族 testCharset 24/24、testInputStreamReader 8/8、testCodingErrorAction 3/3。
**2026-11-01（stepwise 的 unmappable 三档、malfunction 与中途断掉，`testCharsetCoder` 32 → 35 例，见 §6.141）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3686 例**（+3 即新例）。没有改实现；变异三组全部转红（一组先绿后补 lazy 半段才红，教训记在 §6.141）。测试自己的坑：String 没有 operator==，隐式转 const char* 后是指针比较恒假，一律用 Equals。
**2026-11-01（非法状态那族的另半边：门面从任何状态可调，`testCharsetCoder` 35 → 37 例，见 §6.142）**：release 全套 **240 二进制 / 238 passed / 0 failed / 2 skipped / 3688 例**（+2 即新例）。没有改实现；stepwise 那半边既有用例已盖（如实记档），本批补门面与门面之后。变异三组全部转红、还原基线全绿。
**2026-11-01（MappedByteBuffer 的三问从未被问过，新目录 `testMappedByteBuffer` 3 例，见 §6.143）**：release 全套 **241 二进制 / 239 passed / 0 failed / 2 skipped / 3691 例**（+1 二进制 +3 例）。没有改实现；变异三组红、一组等价（msync 摘掉在进程内不可见——pread 走的页缓存与MAP_SHARED 的脏页是同一页，如实记档）。Buffer.h / ByteBuffer.h / MappedByteBuffer.h三个头补进部署清单。
**2026-11-01（缓冲族与通道族按名字登记，主清单 §7.18）**：纯文档。java/nio 根下 60 个缓冲相关文件（9 主类 + 51 变体）与 channels/ 21 个文件逐一给出去向；此前只有覆盖决定散在 §6.34/§6.35/§6.42，没有按名字登记。核对过 testTypedBuffers 的每一例都RUN_EACH_KIND 跨七种类型各问一遍。
**2026-11-01（aubsan 全套复核）**：aubsan 树 **241 二进制 / 239 passed / 0 failed / 2 skipped / 3696 例**，零 sanitizer 报告；testCharsetCoder 37/37、testMappedByteBuffer 3/3、testNumberFormat 5、testCurrency 5、testSecureRandom 0 例（设计如此，六条 GTEST_SKIP）。**第一轮 aubsan 只收集到236 个二进制**（漏了五个新目录的）——收集时 cmake 还拿着旧状态，重跑自愈；以后在 aubsan 树上首跑出现「新目录没进套件」，先重跑一遍再查。
**2026-11-01（通道侧补读写：IFileChannel 从 1 个方法长到 10 个，新目录 testFileChannel 6 例，见 §6.144）**：release 全套 **242 二进制 / 240 passed / 0 failed / 2 skipped / 3697 例**（+1 二进制 +6 例）；aubsan testFileChannel 6/6 零报告；新加 coclass 后 testLlmDevice 16/16。变异六组全部转红、还原基线全绿。真值为 JDK 17 探针（FC140/FC140b），十二问逐条对上（EOF 答 -1、无空间答 0、定位读写不动位置、truncate 夹位置、append 写末尾、关闭后 ISE、只读/只写 UOE）。
**2026-11-01（SecureRandom 的 supplier 层，§8.0-1 结案，testSecureRandom 0 → 9 例，见 §6.145）**：release 全套 **242 二进制 / 240 passed / 0 failed / 2 skipped / 3706 例**（六条一直 GTEST_SKIP 的契约转硬断言、加三条，+9）；aubsan testSecureRandom 9/9 零报告。**fuzz 当场抓到 B175**（GenerateSeed(INT_MAX) 分配 2 GB 卡死 → 16 MiB 上限答 E_OUT_OF_MEMORY_ERROR），testBugHuntLibcoreArgs 6120 调用 0 FAULT；**aubsan 又抓到一处新代码自己的栈越界**（构造里 32 字节缓冲写 20 字节摘要，改 40 字节）。变异四组全部转红。
**2026-11-01（§8.2 结案：String 的内嵌 NUL 已在 2026-10-25 当晚修完，本轮复核）**：纯文档。`testCString` 21/21、`testStringBuilder` 29/29 重跑确认；清单里「仍有的两处边界」（首字节 NUL、GetChar 停在 NUL）实测都已不存在 —— 十处判定按 `p < end`、`IsEmpty` 是「首字节 NUL 且零字节」，`GetChar`/`Substring`/`IndexOf`/`Equals`/`HashCode`/`Replace` 全按字节数走；钉住它的三个 `testCString` 用例与 builder 的 `SetLength` 用例都列进了 §8.2。
**2026-11-01（收口：aubsan 全套复核）**：aubsan 树 **241 二进制 / 239 passed / 0 failed / 2 skipped / 3705 例**，零 sanitizer 报告（套件的判据把 Asan 报告算作失败，0 failed 即干净）；testFileChannel 6/6、testSecureRandom 9/9、testBugHuntLibcoreArgs 6120 调用 0 FAULT。两棵树差 1 个二进制是既有的 aubsan 差异（test/compiler 一族在 assay 树里缺 lib/gtest.a）。
**2026-11-01（编解码器构造器的参数与 B176，testCharsetCoder 37 → 39 例，见 §6.146）**：release 全套 **242 二进制 / 240 passed / 0 failed / 2 skipped / 3708 例**（+2）；aubsan testCharsetCoder 39/39 零报告。**B176**：两侧构造器都缺 java 的「average 大于 max 就拒」（`new CharsetDecoder(cs,3,1)` java 答 IAE，这一边收下），各补一条；变异四组红（两组即改前对照）。解码器收空 charset、编码器拒空 charset（B174 那条路）与五组参数都进了用例。
**2026-11-01（只读输出缓冲两例，testCharsetCoder 39 → 41 例，见 §6.147）**：release 全套 **242 二进制 / 240 passed / 0 failed / 2 skipped / 3710 例**（+2）；aubsan testCharsetCoder 41/41 零报告。§7.17 的两类剩余项至此清完（映射表 §6.138/§6.143、testImpl* §6.139、构造器参数 §6.146、只读输出缓冲 §6.147）；只剩要 CharsetProvider 注册的那四个（§7.16）与「半个字符的输入」（已由 malformed 一族盖住）。变异四组红。
**2026-11-01（isRegistered 的手造那一半，testCharset 24 → 25 例，见 §6.148）**：release 全套 **242 二进制 / 240 passed / 0 failed / 2 skipped / 3711 例**（+1）；aubsan testCharset 25/25 零报告。**§7.16 的账分成两半**：真正用 SettableCharsetProvider 的四条（`*NormalProvider` 一族）仍要可替换的 provider 查找，如实留着；当时一并算进去的 testIsRegistered 与 testRegisteredCharsets **不要 provider**（ojluni 的 isRegistered 就是 X-/x- 前缀规则，Charset.java:743），注册表那一半早由 WhatBeginsWithAnXIsNotRegistered 盖住，本轮补手造的那一半。没有改实现、没有引 provider 层。
**2026-11-01（收尾：5 分钟压测 PASS + 一次审计教训）**：release 树 `runStressTest.sh --duration 300`→ **PASS**：iter 285 万、local/rpc/refl/core/rt 全部 fail 0（rpc 743 万 + 后续累计）、对象两两配平、线程 14–22、fd 42–50（不单调）、RSS 34.1→36.0 MB（预热，之后平）、server RSS +72 KB。**审计教训（重要，避免重复劳动）**：本轮把「coclass 从未被测试点名」的审计重跑了一遍，`CFDBigInteger` 被列为「无测试」，于是我按 195 行的更大真值表重做了一遍 —— 落地时发现 **`test/libcore/como/misc/fdbiginteger` 早就存在**（`a9ac949e`，30 例 + 58 行 run 表，`git ls-files` 一眼可见），审计漏判的原因是测试里写的是 `FDBigInteger::` 而不是 `CFDBigInteger`。**教训：点名审计要按「实现的类名」与「测试里的写法」两种形式各扫一遍，并且落地前先 `git ls-files` 看目录是否已存在；不要只信一次 grep。** 那一批没有落地任何改动（文件已还原干净）。
**2026-11-01（字符集 provider 层与 B177，testCharset 25 → 29 例，见 §6.149）**：release 全套 **242 二进制 / 240 passed / 0 failed / 2 skipped / 3715 例**（+4）；aubsan testCharset 29/29 零报告。**两处 nullptr 桩被补上**：`ServiceLoader::Load`（新实现：登记表 + 装载器 + 迭代器，且必须同时实现 `IIterable` —— `Charset` 是按 `IIterable::Probe` 取迭代器的）与 **B177** `ASCIICaseInsensitiveComparator::GetCASE_INSENSITIVE_ORDER`（表因此大小写敏感，已改成委托 `StringUtils` 的既有实现，没有另写一份）。变异五组红（含改前对照）。**一处自有 bug 记档**：第一版比较器用静态裸指针，第一个 map 析构后悬空——单跑绿、两个用例连跑段错误。§7.16 的四个 `*NormalProvider` 用例至此全部落地。
**2026-11-01（ServiceLoader 自己的契约，新目录 testServiceLoader 5 例，见 §6.150）**：release 全套 **243 二进制 / 241 passed / 0 failed / 2 skipped / 3720 例**（+1 二进制 +5 例）；aubsan testServiceLoader 5/5 零报告。变异三组红（第三组第一版绿——没有用例提供同一实现两次，补一句断言后转红）。**套件脚本修了一处过宽的排除**：`*/service*` 会把 `serviceloader` 目录下的普通测试当服务端跳过（第一轮 242 个二进制里没有它），收紧成 `*/service*/test*Srv*`。
**2026-11-01（通道的位置/大小/受限容量/只读 force，并补 IsOpen；testFileChannel 6 → 9 例，见 §6.151）**：release 全套 **243 二进制 / 241 passed / 0 failed / 2 skipped / 3723 例**（+3）；aubsan testFileChannel 9/9 零报告。**补上 java 的 `isOpen` 契约**（`IFileChannel` 第 11 个方法，关闭后答 false 而不是拒绝；cdl 0.2.0 → 0.3.0）。真值 JDK 17 探针 FC141/FC141b 逐条对上。一处测试语义写进注释：通道位置从描述符当时站的地方开始（原始 write 播种后要先 lseek 回 0）。变异四组红。**§7.18 的通道段一并改准**：通道族实为 36 个文件（原写 21 是漏数），按子族列清锁定/传递/map/socket/selector/异常形状各自不迁的原因。
**2026-11-01（SecureRandom 按名取的三式，testSecureRandom 9 → 12 例，见 §6.152）**：release 全套 **243 二进制 / 241 passed / 0 failed / 2 skipped / 3726 例**（+3）；aubsan testSecureRandom 12/12 零报告。三式在 provider 层落地前根本答不出来，这一批第一次问：按名造（每次都是新的、两串不同）、按 supplier 名与对象（答回来的 provider 就是给进去的那一个）、五种拒绝一律 `E_NULL_POINTER_EXCEPTION`（**按 `SecureRandomClass.cdl` 既有的成文契约断，不按 java 的异常名猜**）。**部署补齐**：`SecureRandom.h` 从未部署、也没有 security 的部署目标，新建 `libcore/inc/como/security/CMakeLists.txt` 并把它依赖的 `como/util/Random.h` 补进 util 清单。变异三组红。
**2026-11-01（通道侧 Map：文件的读写映进内存；testFileChannel 9 → 14 例，见 §6.153）**：release 全套 **243 二进制 / 241 passed / 0 failed / 2 skipped / 3731 例**（+5）；aubsan testFileChannel 14/14 零报告。`FileChannelTest` 的 `test_map_*` 10 个方法此前被记成「映射走 CDirectByteBuffer」，实际**从通道映射这一步从未实现**（IFileChannel 没有 Map）。新增 `Map(mode, position, size)`（cdl 0.4.0，三模式按 java MapMode 次序），mmap 按页对齐、非零位置交给 CDirectByteBuffer（它自己从地址算页内偏移），五种拒绝照 java 与既有约定。变异三组红。两处如实记：读写字节面在 IByteBuffer；这一侧释放缓冲时不 munmap（无 cleaner）。`FileChannelTest` 能落在已实现面上的部分到此问完，余下锁定 15 / 传递 23 / socket 与 selector 族。
**2026-11-01（文件锁：IFileLock 与通道四个锁问；testFileChannel 14 → 19 例，见 §6.154）**：release 全套 **243 二进制 / 241 passed / 0 failed / 2 skipped / 3736 例**（+5）；aubsan testFileChannel 19/19 零报告。新接口 `IFileLock`（`Unlock` 对应 java 的 release——这一侧 `Release` 已被引用计数占用，注释写明）与 `Lock`/`Lock(pos,size,shared)`/`TryLock` 两式；实现走 fcntl + 进程内锁表（`(st_dev,st_ino)` 键），重叠与独占冲突破答 `E_ILLEGAL_STATE_EXCEPTION`，两把共享锁可并存，TryLock 撞别的进程答空；关闭通道放掉它自己的锁（`IsValid` 改成查表——第一版只看标志，关闭后仍答真，一例红）。变异三组红。§7.18 的锁定一行同步改为已迁（`IFileChannel` 计 16 个方法）。
**2026-11-01（通道间传递 TransferTo/TransferFrom；testFileChannel 19 → 23 例，见 §6.155）**：release 全套 **243 二进制 / 241 passed / 0 failed / 2 skipped / 3740 例**（+4）；aubsan testFileChannel 23/23 零报告。java 的两问收 WritableByteChannel/ReadableByteChannel，这一棵树只有一种通道，参数改收 `IFileChannel`（契约写明这处适配）；语义照 java 的文件对文件：源/目标位置谁走谁不走、尾部部分搬运与 0、五种拒绝。变异三组红（第一组第一轮绿——测试缺「目标位置非 0」的断言，补上才红）。**工具坑记档**：改公共 .cdl 后测试目录的生成头不会自动重生成，手工跑一次 cdlc 即好；跑全套不受影响。`FileChannelTest` 能落在这 18 个方法面上的部分至此全部迁完，余下只有 socket/selector 族与异常形状类。
**2026-11-01（阻塞式 SocketChannel：socket 族第一块；新目录 testSocketChannel 5 例，见 §6.156）**：release 全套 **244 二进制 / 242 passed / 0 failed / 2 skipped / 3745 例**（+1 二进制 +5 例）；aubsan testSocketChannel 5/5 零报告。地基（IoBridge 的 Socket/Bind/Connect/Read/Write/GetLocalInetSocketAddress）本来就在，缺的是通道层；这一批补 `ISocketChannel` + coclass （Connect/IsConnected/GetLocalSocketAddress/Read/Write/Close/IsOpen）。**一处按真值纠正顺序**：ojluni 的 read/write 先判缓冲为 null 再判状态，第一版反了，用例当场红。变异三组红。**老坑第四次（记档）**：某个不带 `RPC_OVER_ZeroMQ_SUPPORT_Enable` 的 shell 里改了 CMakeLists （登记 `_como_io_CSocketChannel.cpp`），cmake 重配摘掉 ZeroMQ，一轮全套 rpc/zeromq 段 10 个二进制假红；带环境重新 `cmake .` + `make comort` 后重跑全绿。**改任何 CMakeLists 后的第一条 make，必须先在带那两个环境变量的 shell 里跑。**
**2026-11-01（ServerSocketChannel；testSocketChannel 5 → 8 例，见 §6.157）**：release 全套 **244 二进制 / 242 passed / 0 failed / 2 skipped / 3748 例**（+3）；aubsan testSocketChannel 8/8 零报告。`Bind` 走「绑上并 Listen」（java 如此，第一版漏 Listen，两例红）；`Accept` 走 `Os::Accept`，把连接交给 `SocketChannel` 收编（新增内部入口 Adopt）——接回来的就是一条已连接的流式通道，能直接收发；未绑定时 `GetLocalSocketAddress` 答空。未绑就接 → ISE（NotYetBoundException）、已绑再绑 → ISE（AlreadyBoundException）。变异三组红。**工具坑第二次**：给测试目录加新接口后生成头不自动重生成，手工跑 cdlc 后还要把新的接口头显式 include 进测试（coclass 头不代为包含）。
**2026-11-01（DatagramChannel；testSocketChannel 8 → 13 例，见 §6.158）**：release 全套 **244 二进制 / 242 passed / 0 failed / 2 skipped / 3753 例**（+5）；aubsan testSocketChannel 13/13 零报告。socket 族第三块落地：Bind/Connect/IsConnected/Send/Receive/GetLocalSocketAddress/Close/IsOpen。**一处必须绕开的实现细节**：桥里 Recvfrom/Sendto 的缓冲版只收直接缓冲（堆缓冲会让 syscall 拿到坏指针），收发改为先经过字节数组再与缓冲互搬（java 对堆缓冲也是拷贝），第一版直接走缓冲版时 Send 返回 E_SOCKET_EXCEPTION。IDatagramPacket 这一侧没有 coclass，用了一个只给桥用的内部实现。变异三组红（其中一组以挂死的形式被抓到——那正是漏掉「没房间早退」的后果）。
**2026-11-01（Pipe 与两个通道抽象；B177 空路径段错误；CircleBuffer 偶发红修法；见 §6.159/§6.160/§6.160b）**：release 全套 **244 二进制 / 242 passed / 0 failed / 2 skipped / 3758 例**（+5：Pipe 四例、testFile 一例）；aubsan testSocketChannel 17/17、testFile 19/19、均零 sanitizer 报告。三件事：① `IReadableByteChannel`/`IWritableByteChannel`/`IPipe` + coclass `CPipe` 落地（收发改经字节数组；`IOs::Pipe2` 的数组引用接手不安全，改为直接 `pipe(2)`）；② **B177**：coclass 模糊测试摸到`CFile.Mkdirs` → `Canonicalize0` → `strlen(nullptr)` 段错误（改前对照 rc=139），修 `Canonicalize0`与 `File::Constructor(child,parent)`，并把 `StatMode`/`GetBooleanAttributes0`/`Access0`/`DirectoryOrFile`/`List0`/`Rename0` 六处同族门一起设防（aubsan 抓到第一处）；③ `testCircleBuffer` 偶发红查明是「分别取锁的两次读数被当成一个时刻」，加 `GetState` 让断言成为真不变量（加强而非弱化），连跑 6 次全绿。变异共五组：Pipe 三组 + B177 两组，全部红（其中三组是致命信号，正是它们该有的样子）。
**2026-11-01（Channels 助手六工厂；新目录 testChannels 4 例，见 §6.161）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3762 例**（+1 二进制 +4 例）；aubsan testChannels 4/4 零报告。六个静态工厂（NewInputStream/NewOutputStream/NewChannel×2/NewReader/NewWriter）+ 四个适配类；是视图不是拷贝（关流即关通道）。两处第一版踩的：`ChannelInputStream::Read` 用相对 bulk get（通道已把位置推到末尾）→ 改逐字节绝对取；reader 用例架在全双工管道上会等 → 改字节数组流。`minBufferCapacity` 只作提示（这一侧 reader不收容量），差异写进 cdl 注释。变异三组红。**老坑第五次**：改 CMakeLists 后在不带 `RPC_OVER_ZeroMQ_SUPPORT_Enable` 的 shell 里 `make` → cmake 重配摘掉 ZeroMQ，一轮全套 10 个二进制假红；带环境重配重编 comort 后全绿。
**2026-11-01（半关闭 ShutdownInput/ShutdownOutput；testSocketChannel 17 → 20 例，见 §6.162）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3765 例**（+3）；aubsan testSocketChannel 20/20 零报告。`shutdown(SHUT_WR)` 后对端读到 EOF、写被拒而读仍通；`SHUT_RD` 后读答 -1、写仍通；未连接/已关闭各拒、重复关无副作用。变异三组：两组红（不真的 shutdown → 挂死；关写后仍允许写 → SIGPIPE rc=141），**一组等价**（摘掉「关读后答 -1」的早退仍绿——`IoBridge::Read` 本就把系统的 0 译成 -1，那条只是省一次系统调用）。
**2026-11-01（散射/聚集：一次问、多个缓冲；testSocketChannel 20 → 23 例，见 §6.163）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3768 例**（+3）；aubsan testSocketChannel 23/23 零报告。`Read`/`Write` 的数组形参（java 的 Scattering/Gathering），前一个缓冲满了才轮到后一个、位置各自前进。系统的 `readv`/`writev` 只收直接缓冲，这一版是逐缓冲循环（语义等价，已写明）。**测试侧踩坑记档**：`Array<IByteBuffer*>` 用 `[]=` 不 AddRef、析构却 Release → double free（`RefBase::DecStrong` 崩），改用 `Set`——`IOs::Poll` 的注释早写过同一族。变异三组红。
**2026-11-01（套接字选项：四个设置的两面；testSocketChannel 23 → 26 例，见 §6.164）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3771 例**（+3）；aubsan testSocketChannel 26/26 零报告。`TCP_NODELAY`/`SO_KEEPALIVE`/`SO_RCVBUF`/`SO_SNDBUF` 八问，尺寸 <=0 答 IAE、关闭后八问全拒；**如实记**：设 4096 后 Get 往往答更大（Linux 把簿记算进去），用例断的是 `>=` 而不是相等。变异两组红。至此 socket 族只剩 **Selector/SelectionKey**（最大的一块）。
**2026-11-02（可选择面第一层：ISelectableChannel 与三通道 ConfigureBlocking；testSocketChannel 26 → 30 例，见 §6.165）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3775 例**（+4）；aubsan testSocketChannel 30/30 零报告。新接口 `ISelectableChannel`（ConfigureBlocking/IsBlocking/ValidOps + java 的四个 OP 常量），三个通道各自实现（13/16/5）；ConfigureBlocking 真改描述符（fcntl O_NONBLOCK）；不等时 Read 答 0、Write 只试一次答 0、Accept/Receive 答空、Send 答 0。一处如实记：桥把数据报的 EAGAIN 译成超时码（java 亦然，给 DatagramSocket 用），通道层接住改空。四例含**千毫秒时限**断言——「答 0 但仍在等」与「不等」的判据就在这里。变异四组红（第一组挂死）。这是 Selector 的第一层，第二层（poll + 键集）与第三层（wakeup）随后。
**2026-11-02（多路复用第二、三层：Selector/SelectionKey 与 Wakeup；testSocketChannel 30 → 35 例，见 §6.166/§6.167）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3780 例**（+5）；aubsan testSocketChannel 35/35 零报告。`ISelectionKey`（interest/ready/valid/cancel）与 `ISelector`（Register/Select(poll)/按位置取键与就绪集/Close）落地，`ISelectableChannel` 加 `GetFileDescriptor`（java 的 SelChImpl.getFD 同法）；`Wakeup` 用一对非阻塞描述符作门、每次看前把门排空。**一处按真值纠正**：`Cancel` 只失效、不清 interest（java 如此）——第一版清零，导致「取消后仍被监视」的变异抓不到；改回后红。变异五组红（阻塞通道可注册、取消仍监视、就绪集不填、唤醒不写（挂死）、门不排空）。**行尾**：本批触及的文件统一为 UNIX 的 LF（按用户要求）。
**2026-11-02（行尾统一为 LF：36 个文件，纯机械）**：按「源码行统一用 UNIX 行尾」的要求，把本次会话里逐字写出的 36 个 CRLF 文件统一成 LF（项目本来就是 LF：8251 个源码文件 vs 36 个）。逐文件用「去掉 \r 后 md5 相同」核对过，内容未变；顺带清出两处 `\r\r\n` 残留。统一之后重跑全套：**245 二进制 / 243 passed / 0 failed / 2 skipped / 3780 例**，与统一前一致。约定已写进本文件头部：此后写入的文件一律 LF。
**2026-11-02（键上的挂件、一个通道一个选择器、不等时的连接；testSocketChannel 35 → 40 例，见 §6.168）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3785 例**（+5）；aubsan testSocketChannel 40/40 零报告。`ISelectionKey` 加 attachment（失效后仍在，java 如此）；进程级「谁在看着谁」表：换一家选择器注册答 ISE（java 的 IllegalSelectorException）、同一家再注册拿到同一把键并更新 interest、取消/关闭后别人可注册；`ISocketChannel` 加 `Connect(addr, connected)`/`FinishConnect`/`IsConnectionPending`（不等时起头答 false，`SO_ERROR` 收尾），`Select` 补 `OP_CONNECT`的 `POLLOUT` 映射。**第五例是变异逼出来的**：loopback 上非阻塞连接总是 EINPROGRESS，「已连上答 true」那条分支没人走过——补一条阻塞通道的布尔式连接用例才钉住。变异三组红（第三组第一轮绿，原因即此）。
**2026-11-02（Selector 的 Set 视图；testSocketChannel 40 → 41 例，见 §6.169）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3786 例**（+1）；aubsan testSocketChannel 41/41 零报告。`GetKeys`/`GetSelectedKeys` 用这一侧自己的 `CHashSet` 装，**契约里写明一处不同**：java 是活视图，这一侧是取那一刻的副本（取消后旧副本仍在，用例钉住）。变异两组红。至此 §6.166 记下的四处形状差异（Set 视图、attachment、非阻塞 connect、IllegalSelectorException）**全部落地**；socket/selector 族能落在已实现面上的部分已清空，再往外是 `java/util`、`java/lang/String` 的剩余面。
**2026-11-02（Arrays 的另一半：Sort 与 CopyOfRange；testArrays 45 → 51 例，见 §6.170）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3792 例**（+6）；aubsan testArrays 51/51 零报告。`Arrays` 一直只有 `BinarySearch` 没有 `Sort`（工具缺一条腿），`CopyOfRange` 也没有——这一批补齐：七种基本类型的整数组/区间排序、对象四式（自然序/比较器，**稳定排序**，java 对相等元素的承诺）；`CopyOfRange` 八种类型（越界部分填 0/null、起点越界答AIOOBE、起点大于终点答 IAE）。两处如实记：无 `ClassCastException` 码，答 IAE；比较失败时排到一半即停并把失败原样交回。变异三组红。**一处过程教训**：这次插用例的脚本漏了断言，锚点写成 `char** argv` 而文件是 `char **argv`，于是「静默没插进去」还打印了成功——之后每次插入都要回读文件核对 TEST 计数。
**2026-11-02（Arrays 的文本/深哈希 与 StringBuilder 的边界；testArrays 51 → 55、testStringBuilder 29 → 31，见 §6.171/§6.172）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3798 例**（+6）；aubsan testArrays 55/55、testStringBuilder 31/31 零报告。`Arrays::ToString`（九种元素类型，`null` 与「非 null 的空」分开钉）、`DeepToString`/`DeepHashCode`（与既有 `DeepEquals` 同形，用 `Array<Array<T>>`）；StringBuilder 补一条「每个不是地方的地方同一个码」与一条「空文本接受不改变任何东西的问法」。**一处按真值纠正**：`Delete(0,9)`/`Replace(0,9,"x")` 我以为该拒，JVM 探针证明 java 是**截断**——实现对、我的记忆错。**一处模型差异记档**：`Char` 是 `char32_t`（整码点），码点族在这里就是字符族，按 java 名字另造一套会是重复，故不做。变异五组红（Arrays 三组 + StringBuilder 两组）。
**2026-11-02（Collections 的包装族：补上 SynchronizedMap；testCollections 35 → 38 例，见 §6.173）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3801 例**（+3）；aubsan testCollections 38/38 零报告。`CollectionsTest` 53 个方法里这一侧一直缺整块包装：已有`UnmodifiableList/Set/SortedMap` 与 `SynchronizedCollection/List/Set`，**没有 `SynchronizedMap`**；这一批补上（类 + 两个工厂，16 个问法都 `AutoLock` 后原样交给被包住的 map）。两处如实记：`IMap` 这一侧没有 `ToString` 问法（照接口实有来，不凭空加）；`Equals` 问「你是不是我」时直接答真——转给被包住的 map 会在同一互斥量上再锁一次。变异两组红。仍缺：`SynchronizedSortedMap`/`SortedSet`、`UnmodifiableSortedSet`、`CheckedXxx`、`NewSetFromMap`/`AsLifoQueue`（后两个无对应 API）。
**2026-11-02（包装族另一半：SynchronizedSortedMap/SortedSet 与 UnmodifiableSortedSet；testCollections 38 → 42 例，见 §6.174）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3805 例**（+4）；aubsan testCollections 42/42 零报告。三个排序包装都实现：读的那一半 `AutoLock` 后转给被包住的容器，**交出去的每一段也带上同一把锁**（java 如此）；不可改的排序集合的 `Add` 拒、**交出去的段也不可改**（「改不了的集合交出能改的段」这个经典漏洞）。三处编译期教训记档：`SynchronizedSortedMap`必须写在 `SynchronizedMap` 之后、`ISortedSet` 要显式 include、`ISortedSet` 自带 `Add`/`GetIterator`两个槽（不继承 `ISet`）三个新类都要实现。一处期望值算错并改正（`TailSet("b")` 在加了 `"aa"` 后是 2不是 3）。变异三组红。
**2026-11-02（Selector 的 Set 从副本换成活视图；testSocketChannel 41 → 42 例，见 §6.175）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3806 例**（+1）；aubsan testSocketChannel 42/42 零报告。`GetKeys`/`GetSelectedKeys` 现在答的是随选择器变化的**活视图**（`GetSize`/`IsEmpty`/`Contains` 每次现问、增删一律 UOE、walk 取开始走那一刻的），与 java 对齐；**就绪集可移除且移除即解除就绪**（java 的 dereference 语义），键本身仍站着。§6.169 里「副本」那段随之改掉。变异三组红。**这一件做完，用户清单上的四项全部落地**；`java/util` 与 `java/lang` 的其余类在这一侧**没有实现**（Enum*/Identity*/Weak*/Scanner/Timer/ResourceBundle/18 个异常类），属功能面缺失而非测试缺口。
**2026-11-02（Collections.NewSetFromMap：由 map 的键充当的 set；testCollections 42 → 45 例，见 §6.176）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3809 例**（+3）；aubsan testCollections 45/45 零报告。`CreateSetFromMap(IMap*)` 落地：Add 就是 `Put(key, TRUE)` 并答「原本空着」、Remove 答「原本有」、Contains 问 `ContainsKey`、走一趟与 `ToArray` 走 map 的键集——「set 里有什么」和「map 的键是什么」是同一件事。放进去的值是**进程里那一个** boxed true（java 放的也是 `Boolean.TRUE` 这一个）。一处如实记：它的迭代器**可以移除**（走的是 map 键集的迭代器，java 亦然），与 §6.175 里 `Selector` 的键集不同。变异两组红。清单上「这一侧没有对应 API」的名字只剩 `AsLifoQueue`。
**2026-11-02（Collections.AsLifoQueue：双端队列当后进先出的队用；testCollections 45 → 48 例，见 §6.177）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3812 例**（+3）；aubsan testCollections 48/48 零报告。`CreateAsLifoQueue(IDeque*)` 交回一个 `IQueue`：`Offer`→`OfferFirst`、`Poll`→`PollFirst`、`Peek`→`PeekFirst`，`Add`/`Remove`/`Element` 由 `AbstractQueue` 转调（java 亦然，只实现五问）；是视图不是拷贝。一处调用面记档：`GetSize`/`Contains`/`GetIterator`/`Clear` 在 `ICollection`槽上，用例要 `ICollection::Probe(queue)` 去问。变异三组红。**清单上「没有对应 API」到此清零**；剩下 `CheckedXxx` 与整类缺失（Identity/Weak/Enum/Scanner/Timer/ResourceBundle/18 个异常类）属功能面。
**2026-11-02（CheckedCollection：放进去时就查类型；testCollections 48 → 51 例，见 §6.178）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3815 例**（+3）；aubsan testCollections 51/51 零报告。`CreateCheckedCollection(ICollection*, const InterfaceID&)`：判型用 `obj->Probe(iid) != nullptr`（`Class.isInstance` 的对应物）、错的答 `E_CLASS_CAST_EXCEPTION`（该码在 `como::core` 里本来就有）；**`AddAll` 先全查再加**（与 java `checkedCopyOf` 一致，一批有错则一个都不进）；`Remove`/`Contains` 不查。变异三组红。仍缺：`CheckedList`/`CheckedSet`/`CheckedMap` 等。
**2026-11-02（CheckedList：list 自己的两个入口也要查；testCollections 51 → 54 例，见 §6.179）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3818 例**（+3）；aubsan testCollections 54/54 零报告。`CreateCheckedList(IList*, const InterfaceID&)` 继承`CheckedCollection` 再实现 `IList`：`Set(index)`/`Add(index)` 两处自己查，`SubList` **再包一层**（查过的集合不交出查不到的段，与「改不了的集合不能交出能改的段」同族），`AddAll(index, c)` 先全查再加。变异三组红。仍缺：`CheckedSet`/`CheckedSortedSet`/`CheckedMap`/`CheckedSortedMap`，以及整类缺失（Identity/Weak/Enum/Scanner/Timer/ResourceBundle/18 个异常类）。
**2026-11-02（checked 族补完：Set/SortedSet/Map/SortedMap；testCollections 54 → 58 例，见 §6.180）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3822 例**（+4）；aubsan testCollections 58/58 零报告。`CreateCheckedSet`/`CreateCheckedSortedSet`/`CreateCheckedMap`（键与值各一个类型）/`CreateCheckedSortedMap`：两半各查各的、`PutAll` 先全查再加、交出去的视图（keySet/values/各段）**都再包一层**。**一处 C++ 记档**：`ISet` 的方法与 `ICollection` 同名同签名却是**两个纯虚槽**，靠继承不能满足，`CheckedSet` 必须把整个 `ISet` 槽显式声明（编译报 abstract 就是这么来的）。**一处明知未做并写明**：`GetEntrySet` 没包，所以经 entry set 的 `SetValue` 不受检查（java 用 checked entry）。变异三组红。checked 族到此完整；剩余是整类缺失（Identity/Weak/Enum/Scanner/Timer/ResourceBundle/异常类）。
**2026-11-02（IdentityHashMap：按身份匹配的 map；testCollections 58 → 61 例，见 §6.181）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3825 例**（+3）；aubsan testCollections 61/61 零报告。`AbstractMap` 之上自写扁平开放寻址表（键偶数位、值奇数位、删除后收拢探链、2/3 扩容、允许 null 键），入口集与迭代器自带（`keySet`/`values` 由 `AbstractMap` 派生）。语义：相等但不同对象的键是两对、值也按身份比、`Equals` 按同一批对象判。**三个真 bug 记档**：① `mTable = bigger` 是双重释放（`Array` 拷贝赋值共享载荷）→ 改 `std::move`；② `IInterface**` 出参必须 `REFCOUNT_ADD`（`HashMap::Remove` 有这一行，我漏了，aubsan 报 heap-use-after-free）；③ `AnEntry` 里误写 `KeyAt(0)`（编译期抓到）。变异三组红。**老坑第六次**：一批 release 的 `make` 没带`RPC_OVER_ZeroMQ_SUPPORT_Enable`/`COMO_WITH_STRESS_TEST`，cmake 重配摘掉 ZeroMQ，10 个二进制假红；带环境重编 comort 后全绿。剩余整类缺失：WeakHashMap/EnumMap/EnumSet/Scanner/Timer/ResourceBundle/异常类。
**2026-11-02（补上缺的 unmodifiableCollection 工厂；§7.19 整理缺失类依赖清单；testCollections 61 → 62 例）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3826 例**（+1）；aubsan testCollections 62/62 零报告。`UnmodifiableCollection` 一直是**私有基类、没有工厂**——java 的`Collections.unmodifiableCollection` 确实缺，这一批补上（读的问法转给被包的集合、改的一律 UOE、被包的集合不被改动），变异一组红。**§7.19**：把剩下的「整类缺失」按依赖与阻断排成清单——`Timer` 地基齐（`Thread`+`CPriorityQueue`）建议下一批；`Scanner`/`ResourceBundle` 各需一轮；`WeakHashMap` 被「没有 java.lang.ref」阻断、`EnumMap`/`EnumSet` 被「没有 java.lang.Enum」阻断；18 个异常类记为**模型差异**（这一侧用 `ECode`），不做。
**2026-11-02（Timer/TimerTask：到点就跑、按率或按延重跑；testCollections 62 → 66 例，见 §6.182）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3830 例**（+4）；aubsan testCollections 66/66 零报告。普通 C++ 类（不经 CDL，与 `Collections` 同法）：`std::thread` 工作线程 + `mutex`/`condition_variable`，挑最先到点的任务、放开锁执行；按率从**该跑的时刻**加周期（迟到不推后），按延从**跑完的时刻**加周期。取消两层（任务级/计时器级）+ `Purge` 移出并计数；拒绝五组（NPE/IAE×3/ISE）。变异三组红——第三组第一轮**等价**（循环随 `mCancelled` 退出，逐任务标记只影响`Purge`/`IsCancelled`），补断言后才红。**§7.19 清单上的 Timer 已清**；剩余 Scanner/ResourceBundle 各需一轮，WeakHashMap/EnumMap 被引用栈与枚举阻断。
**2026-11-02（Scanner：按空白分词、按需取数；testCollections 66 → 69 例，见 §6.183）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3833 例**（+3）；aubsan testCollections 69/69 零报告。普通 C++ 类（与 Timer 同法，源是 `IReader`）：token 按空白切、`HasNext` 只看不取（待取位）、`NextLine` 把待取 token 算进当前行；三种数走 `StringUtils::Parse*`，**不是数答 `E_NUMBER_FORMAT_EXCEPTION` 且 token 不消费**（java 答 InputMismatch 且不消费）。**两处差异写明**：java 由正则驱动（`useDelimiter`/`hasNext(Pattern)`），这一侧只按空白分词；只收`IReader`，不从流自己套编码（那是 `Channels` 的活）。实现细节：`Char` 是 `char32_t` 且 `String` 没有`+= Char`，文本用 `std::string` 按 UTF-8 逐字符累积再转 `String`。变异三组红。**§7.19 上 Scanner 已清**；
剩 ResourceBundle 族（需先定加载与 locale 回退链）与两个被阻断项。
**2026-11-02（ResourceBundle 族：搜索目录由调用方给；testCollections 69 → 71 例，见 §6.184）**：release 全套 **245 二进制 / 243 passed / 0 failed / 2 skipped / 3835 例**（+2）；aubsan testCollections 71/71 零报告。§7.19 的「需先定加载策略」这一批**定下来并写成代码**：`GetBundle`收一个**目录**（java 走 class path，这一侧无 class loader），按 `name_lang_COUNTRY`→`name_lang`→`name`的顺序找 `.properties`，`. ` 当路径分隔；命中者为其后（更宽 locale）的**父**，`GetString` 逐级回退，都没有答 `E_MISSING_RESOURCE_EXCEPTION`（新加的码）。**工具链记档**：该码加在 `Exceptions.cdl`，我手写`0x8001010c`，生成器给了 `0x8001090e` 且落在 **`como::util`**——**码值以生成为准**。变异三组红。**§7.19 上只剩两个被阻断项**（WeakHashMap 的引用栈、EnumMap/EnumSet 的枚举）与记为模型差异的异常类。
**2026-11-02（两个「字符全在手」的 reader 补判据；新目录 inhandreaders 8 例；顺带开泄漏检测，见 §6.185）**：release 全套 **246 二进制（+1）/ 244 passed / 0 failed / 2 skipped / 3843 例（+8）**；aubsan testInHandReaders 8/8 零报告。`StringReader`/`CharArrayReader` 一直**有实现零测试**，这一批补上（读/缓冲读/跳/标记/关闭五组判据，含 `Mark(负数)` 与「关闭后各问一律 E_IO_EXCEPTION、重复关不报错」）；`CharArrayReader` 的「length 超出数组末尾不拒、只读到末尾」按其构造函数的注释如实钉住。变异三组红。**顺带做的一件一直没做的事**：开 `detect_leaks=1` 跑 testCollections（71 例）——**没有一条泄漏来自本会话新写的代码**（IdentityHashMap/Timer/Scanner/ResourceBundle/各包装类），6 条全是既有项（ZMQ 线程池、生成代码里 5 个静态 String），要动的是运行时与代码生成，不属本批。**结论：新代码在引用计数上是对的**。
**2026-11-02（SequenceInputStream：两条流当成一条读；新目录 5 例，见 §6.186）**：release 全套 **247 二进制（+1）/ 245 passed / 0 failed / 2 skipped / 3848 例（+5）**；aubsan testSequenceInputStream 5/5 零报告。**新增实现**（基类 + coclass + cpp + cdl + 三处登记）：先读到第一条答 -1 为止（并把第一条关掉让掉），之后读第二条；`Available` 答**正在读的那条**；`Read(buf,off,len)` **会跨界**（第一条尽了当次就转下一条继续填）；关掉整条后它自己各问 `E_IO_EXCEPTION`，被 joined 的两条**只被要求关闭**（`ByteArrayInputStream` 的 Close 按 java 是空操作——我第一版断言错、用例当场红，纠正并把理由写进注释）。只收两条（java 的 Enumeration 形式这一侧没有，多条两两相接）。**四处登记踩点记档**：coclass 要`COMO_OBJECT_IMPL` 进 `io.cpp`；cdlc 生成的 `_como_io_CXxx.cpp` 要**手工**登记进 `libcore/src/CMakeLists.txt`（列举而非 glob）；类声明**不能**再写 `, public IInputStream`（基类已实现，ambiguous base）；源文件要登记进`como/io/CMakeLists.txt`。变异三组红。
**2026-11-03（LineNumberInputStream 的另一半契约：读出来的字节要翻译；testLineNumberInputStream 6 → 12 例，B188，见 §6.195）**：release 全套 **243 二进制 / 242 passed / 0 failed / 8 skipped / 3851 例（+6）**；aubsan testLineNumberInputStream 12/12 零报告。
**2026-11-03（全库「指针参数与指针返回值不判空」审计；testBugHuntNullProbe 89 → 99 例，B189）**：release 全套 **243 二进制 / 242 passed / 0 failed / 8 skipped / 3861 例（+11）**；aubsan testBugHuntNullProbe 98/98 零报告（ChoiceFormat 用例加入前）。扫描器（`/home/xilong/hd8t/tmp/nullcheck/scan_nullparam.py`：函数定义 → `[in] X* p` → 首次 `p->` 之前有没有判空，白名单 `VALIDATE_NOT_NULL`/`this==p`/静态 `Probe`）扫出 310 条；`BigDecimal::From`/`BigInteger::From` 是裸强转、null 直接穿透，是第二类模式（getter/强转结果不判空就当对象用）。java 语义逐一对照 JVM：`add(null)`、`add(null,mc)`、`add(x,null mc)`、`new File((URI)null)`、`new TreeSet((SortedSet)null)`、`new String(b,(Charset)null)`、`inDaylightTime(null)`、`parse(text,null)` 一律 NPE，`equals(null)` 一律 false。修复 13 处（BigDecimal 两式 `Add` + `AddAndMult10` 含 `GetUnscaledValue()` 返回值、File、TreeSet、StringFactory、ZoneInfo、ChoiceFormat、六处 `Equals`）；**改前 8 处公开入口全部段错误**。判据进 `test/bug_hunting/nullprobe`（`PublicEntryNullArgument*` 十例，含「真和仍是 4.0」的反向对照）。186 条内部 helper（harmony 直译件）未逐个加 guard：java 在公开入口已逐个判空，内部约定非空，扫描器留档当工具。§6.195 只钉了**计数**，这一批用 JVM 探针（`test/libcore/probes/io/linenumberinputstream/LNB.java`）对出另一半：java 的 `LineNumberInputStream` **把 `\r` 和 `\r\n` 都交成一个 `\n`**（`a\rb` 读出 `97 10 98`，不是 `97 13 98`），`available()` 答**底下一半**（4 原始字节答 2），`mark` 带回的还有那个被 `\r` 探看过的字节（Android 源码里的 `pushBack` 寄存器）。实现照 Android 逐字重写：状态从「上一个是不是 `\r`」换成单字节 `mPushBack` 寄存器，单读按 Android 的 switch 翻译，批量读**就是逐个调单读**（Android 原文如此，顺带根除一个跨界 peek 的越界写），新增 `Available` 覆盖；`mark`/`reset` 带回寄存器。**变异 8 组，7 红 + 1 真等价**（`reset` 不带回 `mPushBack`：寄存器里的字节已被消费出底层、mark 位置就在它之后，两路取回的是同一个字节——java 的 `markPushBack` 与底层 mark 位置冗余，照 Android 保留）。

**2026-11-02（CharArrayWriter：字符攒在会长的数组里；新目录 5 例，见 §6.187）**：release 全套 **248 二进制（+1）/ 246 passed / 0 failed / 2 skipped / 3853 例（+5）**；aubsan testCharArrayWriter 5/5 零报告。**新增 `ICharArrayWriter` 接口 + `CharArrayWriter` + coclass**：写入攒在会长的数组（初值 32 或构造给定，按需翻倍）、`ToCharArray`/`ToString` **不消费**、`ToCharArray` 是**副本**、`Reset` 清空但保留空间、`Flush`/`Close` 空操作且**关后仍可写**。变异三组红。**四处踩点记档**：① 往 cdl 插块时锚点要取「整块结尾」，我插在 `CStringWriter` 的 `[version]` 与 `coclass` 之间，解析器报`[ is not expected`；② `COMO_INTERFACE_IMPL_2(..., IWriter, ICharArrayWriter)` 是**重复槽**（基类已实现`IWriter`），改 `IMPL_1`；③ **真正的段错误是没调基类构造**——`Writer::Constructor()` 才把 `mLock` 设成`this`，漏了它 `AutoLock` 就解空指针，**aubsan 一次给出精确栈**（release 下只看到 non-virtual thunk 崩）；④ `ToCharArray` 出参是 `Array<Char>**`。**教训：`Writer`/`Reader` 的子类，构造第一件事是调基类构造。**
**2026-11-02（LineNumberReader：数行；新目录 6 例；并修掉 testLlmDevice 的取样脆弱，见 §6.188）**：release 全套 **249 二进制（+1）/ 247 passed / 0 failed / 2 skipped / 3859 例（+6）**；aubsan testLineNumberReader 6/6 零报告。**判据来自 JVM 探针**（逐字符打点）：`a\nb\nc` 读完答 **3**（最后一行无行尾也要在 EOF 计入）、`a\r\nb` 答 2、孤立 `\r` java 算一次而这一侧**不算**（写明差异）；`SetLineNumber`后接着数、`Mark`/`Reset` 带回计数。变异三组红。**cdl 坑**：coclass 构造参数名不能叫 `in`（关键字）。**另一件事**：加一个 coclass 后 `testLlmDevice` 的「至少造出 30 个」失败了——查明是它**按随机下标重复取样**，`ofReal.size()` 一变取样整体偏移（用上一提交复测 16/16 绿，确认与实现无关）。按**加强**修：取样改为**不重复**（部分 Fisher–Yates），下界改为**「取样的四分之三」**而非写死的 30。修后连跑三次 16/16 绿。
**2026-11-02（PushbackReader：能吐回去的 reader；新目录 5 例；Filter* 无 coclass 的结论，见 §6.189）**：release 全套 **250 二进制（+1）/ 248 passed / 0 failed / 2 skipped / 3864 例（+5）**；aubsan testPushbackReader 5/5 零报告。**查清后没做的一件事**：`FilterInputStream`/`FilterOutputStream`**没有 coclass**（抽象基类，harmony 也靠子类实例化），而对应的子类 `BufferedInputStream`/`DataInputStream`/`BufferedOutputStream` **都已有测试目录**，再单独建目录既无实例化途径也是重复——临时目录已删，如实记档。**做的是 `PushbackReader`**：`IPushbackReader` + 基类 + coclass + 五处登记；吐回去的先出、**最后吐的先读**、一段保持原序、房间有限（满则 UOE、0 则 IAE）、读与跳都先走房间、**不支持 mark**、关闭后各问被拒。变异三组红。**生成签名记档**：cdl 的 `[in] Array<Char>` 生成到 C++ 是 `const Array<Char>&`。
**2026-11-02（RandomAccessFile：按位置读写一个文件；新目录 6 例，见 §6.190）**：release 全套 **251 二进制（+1）/ 249 passed / 0 failed / 2 skipped / 3870 例（+6）**；aubsan testRandomAccessFile 6/6 零报告。**这一批做字节层 13 问**（Read×2/ReadFully/Write×3/GetFilePointer/Seek/Length/SetLength/SkipBytes/Close + 模式 "r"/"rw"），基元类型的 18 问是 IDataInput/IDataOutput 面、留给下一批（写明）。用 **pread/pwrite** 而不动进程共享游标；位置可越过末尾（读到 -1、写到那里才撑长）；`ReadFully` 整段或不答且**失败时已读到的照样算、位置停在末尾**；`SetLength` 截断/补零；只读模式三种改法全拒。变异三组红。**三处真教训**：① **`String` 的 `==` 不是内容比较**——`mode == String("r")` 永不成立，`New` 直接答 `0x80000002`（IAE），查了半天；这一侧比字符串一律 `Equals`。② **`std::mutex` + 嵌套加锁 = 死锁**（`ReadFully`→`Read`、`SkipBytes`→`Length`），用例挂死，改 `recursive_mutex` 并注明理由。③ `[in] Array<Byte>`生成到 C++ 是 `const Array<Byte>&`。
**2026-11-02（RandomAccessFile 的基元类型族：22 问补齐；testRandomAccessFile 6 → 10 例，见 §6.191）**：release 全套 **251 二进制 / 249 passed / 0 failed / 2 skipped / 3874 例（+4）**；aubsan testRandomAccessFile 10/10 零报告。大端序读写；`Float`/`Double` 按**字节**回放（NaN/-0.0 也原样）；`WriteChar` 只写两字节（与 java 的 char 同，写明）；**`WriteUTF` 手写**（这一侧的 `IDataOutputStream` 没有`WriteUTF`，它只在 `DataOutputStream` 类上）、**`ReadUTF` 复用**既有的 `IDataInputStream`（把长度+字节重拼成内存流交过去）；整值读不齐答 `E_EOF_EXCEPTION` 且已读到的照样算。变异三组红。**工具链记档**：给接口加方法后**测试目录的生成桩不自动重生成**——先报「没有 WriteInt」，旧二进制配新库又报看不懂的 `Close` 失败；删掉测试目录的生成文件再 make 即可。
**2026-11-02（FileWriter/FileReader；并按指出的一处真问题把 libcore 的数组分配全查了一遍；全集 252 二进制 / 3880 例）**：release 全套 **252 二进制（+1）/ 250 passed / 0 failed / 2 skipped / 3880 例（+6）**；aubsan 七个受影响二进制**111 例全绿**（randomaccessfile 10、collections 71、filetextstreams 6、inhandreaders 8、pushbackreader 5、linenumberreader 6、chararraywriter 5）。**新增 `FileWriter`/`FileReader`**（§6.192）：按 java 的构成 —— 文件流 + 默认字符集的转码器，**没有一行自己的读写逻辑**；四个/两个构造，不收裸 `FileDescriptor`（写明）。**`Array<T>(n)` 的致命点被指出后横扫全库**（§6.193/§6.194）：全库 **330 处数组构造，其中 124 处「造完往里写、却没问成没成」**（41 个文件，`math/Logical.cpp` 19、`util/Formatter.cpp` 10 最密）。这一批修了 **`como/util` 的九处**（ArrayList/LinkedList 的 ToArray、Collections::Sort、BitSet 两处、Properties、Objects 两处、Arrays 的`ACharAsText`）+ **`RandomAccessFile` 五处**（`ReadWhole` 顺带改成「分配一次、逐段填」，不再每轮向分配器要一段）+ `IdentityHashMap`/`CharArrayWriter`/`PushbackReader`/`LineNumberReader` 各自的分配点；扩容失败时**容器保持原状**。**如实记**：这条路**没有变异可做**（要分配器真失败），靠读代码保证；**剩下 115 处**（core 14、io 13、math 26、text 13、util 21、其它 8）留作下一批，其中 `math/Logical.cpp` 与 `util/Formatter.cpp` 要逐个看上下文。
**2026-11-02（LineNumberInputStream：字节流上的行计数；新目录 6 例，见 §6.195）**：release 全套 **253 二进制（+1）/ 251 passed / 0 failed / 2 skipped / 3886 例（+6）**；aubsan testLineNumberInputStream 6/6 零报告。**判据同样来自 JVM 探针，而它与 `LineNumberReader` 不同**：`a\nb\nc` 在这一侧答 **2**（末尾不补）、`\r` 算一次、`\r\n` 两半只算一次；而 §6.188 的 reader 对同一文本答 **3**（末尾补最后一行）、孤立 `\r` 不算。**同名不同物，两条契约各自钉住、各自写明**。`setLineNumber` 替换、`mark`/`reset` 带回「计数 + 上一个字节是不是 `\r`」两个状态（否则 `\r` 之后 reset 再读 `\n` 会重复计）。**实现记档**：`FilterInputStream` 的构造是 C++ 构造而后调的 `Constructor` 是方法，所以给了无参 C++ 构造（`FilterInputStream(nullptr)`）+ 在 `Constructor` 里赋 `mIn`；它没有 `mLock`，用自己的 `recursive_mutex`（`Skip` 会调 `Read`）。`Constructor(nullptr)` 答 NPE。变异三组红。
### 6.207 真值探针已收进 test/libcore/probes（2026-11-03）

历批真值表的来源探针已按 `probes/<区域>/<测试主体>/Probe.java` 的惯例收进仓库（提交 60ccd172），README 的登记表逐一列了「探针 / 问什么 / 喂哪个测试 / 行数 / 写在哪一节」。此后新写真值机时直接放进该目录并登记，不要再留在临时目录；本文件早前各节里写的 /home/xilong/hd8t/tmp/jprobe/ 路径，以 `test/libcore/probes/` 下的同名文件为准。
