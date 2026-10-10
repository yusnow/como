# Android libcore 测试迁移清单

本文件记录把 Android libcore 的两个测试树迁移到 COMO libcore 的进度。

- Android 测试源：
  - `/home/xilong/Android80/libcore/harmony-tests/src/test/java/org/apache`
  - `/home/xilong/Android80/libcore/jsr166-tests/src/test/java/jsr166`
- 迁移到的位置：COMO `test/libcore/` 下与构件同名的目录，以及
  `test/bug_hunting/` 下的针对性二进制。
- 每个迁移用例都在其源文件里注明对应的 Android 测试类与测试方法。

**本文件是进度记录，不是完成声明。**「已迁移」不等于「已通过」；只有标
「已迁移并通过」的才是既迁移过、也实际跑过且通过的。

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

| COMO 构件 | Android 测试类 | Android 方法数 | COMO 现有测试数 | 状态 | 说明 |
|---|---|---:|---:|---|---|
| CTreeMap | TreeMapTest | 99 | 26 | 部分迁移 | 前几轮：空键 14 例（发现并修 headMap/tailMap 缺陷）；jsr166 的 44 例未迁 |
| CLinkedList | LinkedListTest | 94 | 21 | 尚未迁移 |  |
| CDecimalFormat | DecimalFormatTest | 75 | 12 | 尚未迁移 |  |
| CCharacter | CharacterTest | 70 | 8 | 尚未迁移 |  |
| CTreeSet | TreeSetTest | 62 | 17 | 尚未迁移 |  |
| CVector | VectorTest | 61 | 14 | 尚未迁移 |  |
| CMath | MathTest | 60 | 12 | 已迁移并通过 | 本轮：abs/min/max/signum/round/floorDiv/copySign/rint，8 例 |
| CFile | FileTest | 59 | 6 | 尚未迁移 |  |
| CConcurrentHashMap | ConcurrentHashMapTest | 54 | 30 | 尚未迁移 |  |
| CStringBuilder | StringBuilderTest | 52 | 8 | 尚未迁移 |  |
| CInteger | IntegerTest | 51 | 8 | 尚未迁移 |  |
| CArrayList | ArrayListTest | 50 | 16 | 尚未迁移 |  |
| CSimpleDateFormat | SimpleDateFormatTest | 48 | 24 | 尚未迁移 |  |
| CURI | URITest | 45 | 13 | 尚未迁移 |  |
| CLong | LongTest | 44 | 7 | 尚未迁移 |  |
| CProperties | PropertiesTest | 42 | 21 | 尚未迁移 |  |
| CThread | ThreadTest | 39 | 0 | 尚未迁移 |  |
| CFloat | FloatTest | 38 | 7 | 已迁移并通过 | 本轮：equals/compareTo 位语义，4 例（改前 4/4 红） |
| CDouble | DoubleTest | 38 | 8 | 已迁移并通过 | 本轮：equals/compareTo 位语义，4 例（改前 4/4 红） |
| CBigDecimal | BigDecimalTest | 38 | 48 | 尚未迁移 |  |
| CConcurrentLinkedQueue | ConcurrentLinkedQueueTest | 38 | 12 | 尚未迁移 |  |
| CByte | ByteTest | 37 | 7 | 尚未迁移 |  |
| CDecimalFormatSymbols | DecimalFormatSymbolsTest | 37 | 7 | 尚未迁移 |  |
| CHashtable | HashtableTest | 37 | 29 | 尚未迁移 |  |
| CPrintWriter | PrintWriterTest | 35 | 12 | 尚未迁移 |  |
| CLinkedHashMap | LinkedHashMapTest | 33 | 18 | 尚未迁移 |  |
| CBigInteger | BigIntegerTest | 32 | 66 | 部分迁移 | 前几轮：构造器边界 13 例 + 转换 5 例；Android 32 例的方法仍多数未迁（静态方法未暴露） |
| CBitSet | BitSetTest | 32 | 17 | 部分迁移 | 前几轮：空区间与扫描 3 例；TreeSet/TreeMap 同族未迁 |
| CDate | DateTest | 32 | 9 | 尚未迁移 |  |
| CClass | ClassTest | 31 | 7 | 尚未迁移 |  |
| CField | FieldTest | 31 | 4 | 尚未迁移 |  |
| CHashMap | HashMapTest | 31 | 51 | 尚未迁移 |  |
| CPrintStream | PrintStreamTest | 30 | 16 | 尚未迁移 |  |
| CShort | ShortTest | 28 | 7 | 尚未迁移 |  |
| CLocale | LocaleTest | 27 | 19 | 尚未迁移 |  |
| CMessageFormat | MessageFormatTest | 24 | 22 | 尚未迁移 |  |
| CSimpleTimeZone | SimpleTimeZoneTest | 24 | 6 | 尚未迁移 |  |
| CGregorianCalendar | GregorianCalendarTest | 24 | 19 | 尚未迁移 |  |
| CFormatter | FormatterTest | 24 | 16 | 尚未迁移 |  |
| CInetAddress | InetAddressTest | 21 | 9 | 尚未迁移 |  |
| COutputStreamWriter | OutputStreamWriterTest | 21 | 14 | 尚未迁移 |  |
| CString | StringTest | 20 | 8 | 尚未迁移 |  |
| CArray | ArrayTest | 20 | 6 | 尚未迁移 |  |
| CMethod | MethodTest | 20 | 4 | 尚未迁移 |  |
| CAtomicLong | AtomicLongTest | 20 | 13 | 尚未迁移 |  |
| CAtomicInteger | AtomicIntegerTest | 20 | 14 | 尚未迁移 |  |
| CSystem | SystemTest | 19 | 4 | 尚未迁移 |  |
| CDataInputStream | DataInputStreamTest | 19 | 0 | 尚未迁移 |  |
| CThreadGroup | ThreadGroupTest | 18 | 5 | 尚未迁移 |  |
| CStringBuffer | StringBufferTest | 18 | 10 | 尚未迁移 |  |
| CDateFormatSymbols | DateFormatSymbolsTest | 18 | 6 | 尚未迁移 |  |
| CUUID | UUIDTest | 18 | 12 | 尚未迁移 |  |
| CHashSet | HashSetTest | 18 | 18 | 尚未迁移 |  |
| CModifier | ModifierTest | 17 | 5 | 尚未迁移 |  |
| CChoiceFormat | ChoiceFormatTest | 16 | 11 | 尚未迁移 |  |
| CConstructor | ConstructorTest | 15 | 4 | 尚未迁移 |  |
| CDataOutputStream | DataOutputStreamTest | 15 | 0 | 尚未迁移 |  |
| CFileOutputStream | FileOutputStreamTest | 15 | 14 | 尚未迁移 |  |
| CLinkedHashSet | LinkedHashSetTest | 15 | 15 | 尚未迁移 |  |
| CBufferedReader | BufferedReaderTest | 14 | 0 | 尚未迁移 |  |
| CStringTokenizer | StringTokenizerTest | 14 | 7 | 尚未迁移 |  |
| CFileInputStream | FileInputStreamTest | 13 | 10 | 尚未迁移 |  |
| CBufferedInputStream | BufferedInputStreamTest | 13 | 17 | 尚未迁移 |  |
| CRandom | RandomTest | 13 | 7 | 尚未迁移 |  |
| CBoolean | BooleanTest | 12 | 4 | 尚未迁移 |  |
| CStringWriter | StringWriterTest | 11 | 9 | 尚未迁移 |  |
| CFieldPosition | FieldPositionTest | 10 | 12 | 尚未迁移 |  |
| CBufferedOutputStream | BufferedOutputStreamTest | 10 | 14 | 尚未迁移 |  |
| CInputStreamReader | InputStreamReaderTest | 10 | 7 | 尚未迁移 |  |
| CPushbackInputStream | PushbackInputStreamTest | 10 | 22 | 尚未迁移 |  |
| CSimpleEntry | SimpleEntryTest | 10 | 7 | 尚未迁移 |  |
| CObservable | ObservableTest | 10 | 2 | 尚未迁移 |  |
| CSimpleImmutableEntry | SimpleImmutableEntryTest | 10 | 10 | 尚未迁移 |  |
| CAtomicBoolean | AtomicBooleanTest | 10 | 7 | 尚未迁移 |  |
| CStringReader | StringReaderTest | 9 | 0 | 尚未迁移 |  |
| CBufferedWriter | BufferedWriterTest | 9 | 12 | 尚未迁移 |  |
| CThreadLocal | ThreadLocalTest | 8 | 5 | 尚未迁移 |  |
| CParsePosition | ParsePositionTest | 8 | 9 | 尚未迁移 |  |
| CCharArrayReader | CharArrayReaderTest | 8 | 0 | 尚未迁移 |  |
| CByteArrayInputStream | ByteArrayInputStreamTest | 7 | 13 | 尚未迁移 |  |
| CStack | StackTest | 7 | 11 | 尚未迁移 |  |
| CDirectByteBuffer | DirectByteBufferTest | 6 | 16 | 尚未迁移 |  |
| CRuntime | RuntimeTest | 5 | 6 | 尚未迁移 |  |
| CInetSocketAddress | InetSocketAddressTest | 5 | 8 | 尚未迁移 |  |
| CAttributedCharacterIteratorAttribute | AttributedCharacterIteratorAttributeTest | 4 | 4 | 尚未迁移 |  |
| CAttributedString | AttributedStringTest | 3 | 12 | 尚未迁移 |  |
| CFileDescriptor | FileDescriptorTest | 2 | 10 | 尚未迁移 |  |
| CMathContext | MathContextTest | 1 | 16 | 尚未迁移 |  |

## 4. 本轮修复的缺陷

### 4.1 `CDouble` / `CFloat` 的 `equals` 与自己的 `hashCode` 矛盾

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
`doubleToLongBits`）与 `equals`（`doubleToLongBits` 相等）；
harmony-tests `DoubleTest.test_equalsLjava_lang_Object` 的 Assert 3、5；
`test_compareToLjava_lang_Double` 给出的升序序列（NaN 最大、`-0.0` 在
`0.0` 之前）。

修法：`Equals` 改比位；`CompareTo` 改成先比大小、比不出时按位比较。

回归：`testDouble` 12/12、`testFloat` 11/11。修复前这两个二进制里新增的
4 个用例 **各 4/4 红**。

## 5. 尚未迁移的原因（按大类）

1. **静态方法未暴露。** COMO 的 `IInteger`/`ILong`/`IByte`/`IShort` 只有
   实例方法，`parseInt`、`valueOf`、`decode`、`bitCount`、`highestOneBit`、
   `reverse`、`signum`、`toString(radix)` 这些 Java 静态方法在 CDL 里没有
   对应声明（class object 只有 `CreateObject`）。Android 的
   `IntegerTest`（51 例）、`LongTest`（44）、`ByteTest`（37）、
   `ShortTest`（28）大量依赖它们，这部分**无法迁移**，不是没做。
2. **COMO 未实现。** `javax.net.ssl`、`org.xml.sax`、`java.util.zip`、
   `java.nio.channels` 等包，COMO libcore 没有对应构件。
3. **依赖 Android 平台行为。** 文件路径、`System.getProperty`、时区数据、
   ICU 行为等，需逐一甄别，尚未开始。
4. **jsr166 并发测试**需要 COMO 的线程/并发原语与 Java 语义一致，
   3408 个方法目前只做了 `ConcurrentHashMap` 的少量观察，尚未批量迁移。

## 6. 发现但本轮未改（需项目层面决定）

**七个包装类的 `CompareTo` 对 null 或类型不符的参数答 `NOERROR` 且
`result = -1`**：`CInteger`、`CLong`、`CByte`、`CShort`、`CFloat`、
`CDouble`、`CBoolean` 全部如此。Java 该抛 `NullPointerException`，而 COMO
自己的 `BigInteger::CompareTo` 答的是 `E_NULL_POINTER_EXCEPTION`。这是
项目内部就不一致的地方，改动面跨七个类，本轮只记录、未改。

